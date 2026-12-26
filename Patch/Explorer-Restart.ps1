#requires -Version 5.1
# OGD RetroShell - clean File Explorer restart (1.3.6).
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Replaces the plain "kill and start explorer.exe". With File Explorer CLOSED (otherwise it rewrites
# its data while closing) it can:
#   -ResetViews        speed up File Explorer, like the user's "velocizza_explorer.bat":
#                      deletes the saved folder views (Shell\Bags and Shell\BagMRU) and sets
#                      Bags\AllFolders\Shell\FolderType = NotSpecified (no slow per-folder type detection).
#                      The first time, both keys are exported to %LOCALAPPDATA%\OGD\RetroShell\FolderViews.
#   -RestoreViews      puts the exported folder views back (used by "Rimuovi tutto").
#   -RebuildIconCache  deletes iconcache_*.db / thumbcache_*.db / IconCache.db, so Windows redraws every icon
#                      (needed for the Shell Icons folder/drive overrides). Windows rebuilds them by itself.
#   -Action Start      (2.0.1.5) starts File Explorer only if it is missing, never as administrator.
#   -Action Inspect    only reports whether a folder-view backup exists.
[CmdletBinding()]
param(
    [ValidateSet('Restart', 'Start', 'Inspect')][string]$Action = 'Restart',
    [switch]$ResetViews,
    [switch]$RestoreViews,
    [switch]$RebuildIconCache,
    [string]$ReportPath
)
$ErrorActionPreference = 'Stop'
$version = '2.0.1.10 DEV'
$shellKey = 'HKCU\SOFTWARE\Classes\Local Settings\Software\Microsoft\Windows\Shell'
$psShell = 'HKCU:\SOFTWARE\Classes\Local Settings\Software\Microsoft\Windows\Shell'
$backupDir = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\FolderViews'
$backupInfo = Join-Path $backupDir 'original-state.json'
$report = [ordered]@{ Version = $version; Action = $Action; Messages = @() }
function V([string]$m) { [Console]::Out.WriteLine('[Esplora] ' + $m) }
function Reg([string[]]$a) {
    # reg.exe import prints its success message on stderr: with ErrorActionPreference=Stop, Windows PowerShell 5.1
    # turned it into an error and the folder views were never restored. Only the exit code decides.
    $old = $ErrorActionPreference; $ErrorActionPreference = 'Continue'
    try { $out = & "$env:WINDIR\System32\reg.exe" @a 2>&1 | ForEach-Object { "$_" }; $code = $LASTEXITCODE } finally { $ErrorActionPreference = $old }
    if ($code -ne 0) { throw ("reg " + ($a -join ' ') + " (codice $code): " + ($out -join ' ')) }
}

if ($Action -eq 'Inspect') {
    $report.ViewsBackupPresent = Test-Path -LiteralPath $backupInfo
    $j = $report | ConvertTo-Json -Depth 4
    if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
    $j; exit 0
}

$session = (Get-Process -Id $PID).SessionId
# 1.4.5.0: the app may run as administrator. File Explorer must NEVER start elevated (every program opened
# from it would be elevated too): from an elevated process it is started through a one-shot scheduled task
# with the user's normal (limited) rights.
function Start-ExplorerAsUser {
    $exe = Join-Path $env:WINDIR 'explorer.exe'
    $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    if (-not $admin) { Start-Process $exe; V 'explorer.exe riavviato'; return }
    # Windows (Winlogon) usually restarts the shell by itself, as the user: give it time first (2.0.1.5: 8 seconds, it was 4).
    $deadline = (Get-Date).AddSeconds(8)
    while (-not (Get-Explorers).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 250 }
    if ((Get-Explorers).Count) { V 'explorer.exe riavviato da Windows (con i permessi normali)'; return }
    $task = 'OGD RetroShell - Esplora risorse'
    try {
        $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        $act = New-ScheduledTaskAction -Execute $exe
        $pri = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Limited
        # 2.0.1.4: without these settings Windows does not start a task on battery power, and says nothing.
        $set = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero)
        Register-ScheduledTask -TaskName $task -Action $act -Principal $pri -Settings $set -Force | Out-Null
        Start-ScheduledTask -TaskName $task
        $deadline = (Get-Date).AddSeconds(6)
        while (-not (Get-Explorers).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 250 }
        if ((Get-Explorers).Count) { V 'explorer.exe riavviato con i permessi normali (non amministratore)' }
        else { V 'ATTENZIONE: explorer.exe non e ancora ripartito' }
    } catch {
        # 2.0.1.5: no direct start any more. An elevated shell crashes in twinui.pcshell.dll (0x80270233) within seconds.
        V ("avvio con i permessi normali non riuscito: {0}" -f $_.Exception.Message)
    } finally { Unregister-ScheduledTask -TaskName $task -Confirm:$false -ErrorAction SilentlyContinue }
}
function Get-Explorers { @(Get-Process explorer -ErrorAction SilentlyContinue | Where-Object { $_.SessionId -eq $session }) }
# 2.0.1.5: is a File Explorer of this session running with full administrator rights? Token elevation type 2 = started
# "as administrator"; 3 = normal rights; 1 = an account without the two tokens (UAC off): there it is the normal state.
function Get-ElevatedExplorers {
    if (-not ('OGDShell.Token' -as [type])) {
        Add-Type -Namespace OGDShell -Name Token -MemberDefinition @'
[DllImport("kernel32.dll")] static extern System.IntPtr OpenProcess(uint a, bool i, int p);
[DllImport("kernel32.dll")] static extern bool CloseHandle(System.IntPtr h);
[DllImport("advapi32.dll")] static extern bool OpenProcessToken(System.IntPtr h, uint a, out System.IntPtr t);
[DllImport("advapi32.dll")] static extern bool GetTokenInformation(System.IntPtr t, int c, out int v, int n, out int r);
public static int ElevationType(int pid) {
    System.IntPtr p = OpenProcess(0x1000, false, pid), t; int v = 0, r;
    if (p == System.IntPtr.Zero) return 0;
    if (OpenProcessToken(p, 8, out t)) { if (!GetTokenInformation(t, 18, out v, 4, out r)) v = 0; CloseHandle(t); }
    CloseHandle(p); return v;
}
'@
    }
    @(Get-Explorers | Where-Object { [OGDShell.Token]::ElevationType($_.Id) -eq 2 })
}
# An elevated one is closed, so Windows opens it again with the normal rights. True = all right.
function Repair-ElevatedExplorer {
    for ($i = 0; $i -lt 2; $i++) {
        $bad = @(Get-ElevatedExplorers)
        if (-not $bad.Count) { return $true }
        V ('explorer.exe gira come amministratore (PID {0}): lo chiudo e lo faccio riaprire con i permessi normali' -f (($bad | ForEach-Object { $_.Id }) -join ', ')) | Out-Null
        $bad | Stop-Process -Force -ErrorAction SilentlyContinue
        Start-Sleep -Milliseconds 500
        if (-not (Get-Explorers).Count) { Start-ExplorerAsUser | Out-Null }
    }
    return -not @(Get-ElevatedExplorers).Count
}
function Confirm-Explorer {
    if (-not (Get-Explorers).Count) { Start-ExplorerAsUser } else { V 'explorer.exe riavviato da Windows' }
    if (-not (Repair-ElevatedExplorer)) { $script:errors += 'explorer.exe gira ancora come amministratore: esci e rientra in Windows'; V ('ERRORE: ' + $script:errors[-1]) }
    if (-not (Get-Explorers).Count) { $script:errors += 'explorer.exe non e ripartito'; V ('ERRORE: ' + $script:errors[-1]) }
}
$errors = @()
if ($Action -eq 'Start') {
    Confirm-Explorer
    if ($errors.Count) { $report.Errors = $errors }
    $j = $report | ConvertTo-Json -Depth 4
    if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
    $j
    if ($errors.Count) { exit 2 }
    exit 0
}
# A deliberate restart is not a crash: the DLL counts every start that does not stay up a few seconds.
function Reset-DllCrashCount { $k = 'HKCU:\Software\OGD\RetroShell\Shell'; if (Test-Path -LiteralPath $k) { New-ItemProperty -LiteralPath $k -Name CrashCount -Value 0 -PropertyType DWord -Force -ErrorAction SilentlyContinue | Out-Null } }
Reset-DllCrashCount

try {
    # 1. The first backup of the folder views takes a moment: before closing, so the cleaning below starts at once.
    #    Without a backup the views stay as they are, but File Explorer restarts anyway.
    if ($ResetViews) {
        try { if (-not (Test-Path -LiteralPath $backupInfo)) {
            New-Item -ItemType Directory -Path $backupDir -Force | Out-Null
            $info = [ordered]@{ SavedLocal = (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'); Keys = @() }
            foreach ($k in 'BagMRU', 'Bags') {
                $exists = Test-Path -LiteralPath "$psShell\$k"
                if ($exists) { Reg @('export', "$shellKey\$k", (Join-Path $backupDir "$k.reg"), '/y') }
                $info.Keys += [ordered]@{ Name = $k; Existed = $exists }
            }
            [IO.File]::WriteAllText($backupInfo, (ConvertTo-Json $info -Depth 4), (New-Object Text.UTF8Encoding($false)))
            V "viste delle cartelle originali salvate in $backupDir"
        } else { V 'backup delle viste originali gia presente: non sovrascritto' }
        } catch { $ResetViews = $false; $errors += $_.Exception.Message; V ('ERRORE nel backup delle viste, non le tocco: ' + $_.Exception.Message) }
    }
    # 2. Close File Explorer (this session only) ONCE and wait until those processes are gone.
    # 2.0.1.10: Windows opens a new one within milliseconds. Waiting for "no explorer.exe at all" always ran out of time,
    # and then closed the new one too: the desktop went away twice. Only the old processes count.
    $old = @(Get-Explorers | ForEach-Object { $_.Id })
    V ("chiudo explorer.exe (sessione {0}): PID {1}" -f $session, ($old -join ', '))
    Get-Explorers | Where-Object { $old -contains $_.Id } | Stop-Process -Force -ErrorAction SilentlyContinue
    $t0 = Get-Date
    while (@(Get-Explorers | Where-Object { $old -contains $_.Id }).Count -and ((Get-Date) - $t0).TotalSeconds -lt 5) { Start-Sleep -Milliseconds 50 }
    if (@(Get-Explorers | Where-Object { $old -contains $_.Id }).Count) { throw 'explorer.exe non si e chiuso: viste e icone lasciate come sono' }
    # 3. Folder views, right away: the new File Explorer has not used them yet.
    if ($ResetViews) {
        foreach ($k in 'BagMRU', 'Bags') { if (Test-Path -LiteralPath "$psShell\$k") { Remove-Item -LiteralPath "$psShell\$k" -Recurse -Force } }
        New-Item -Path "$psShell\BagMRU" -Force | Out-Null
        New-Item -Path "$psShell\Bags\AllFolders\Shell" -Force | Out-Null
        New-ItemProperty -LiteralPath "$psShell\Bags\AllFolders\Shell" -Name FolderType -Value 'NotSpecified' -PropertyType String -Force | Out-Null
        V 'viste delle cartelle azzerate, tipo cartella generico (FolderType = NotSpecified): Esplora file non analizza piu il contenuto per scegliere la vista'
        $report.Messages += 'Viste delle cartelle azzerate (backup salvato)'
    }
    if ($RestoreViews) {
        if (Test-Path -LiteralPath $backupInfo) {
            $info = Get-Content -LiteralPath $backupInfo -Raw | ConvertFrom-Json
            foreach ($k in 'BagMRU', 'Bags') { if (Test-Path -LiteralPath "$psShell\$k") { Remove-Item -LiteralPath "$psShell\$k" -Recurse -Force } }
            foreach ($k in $info.Keys) {
                $file = Join-Path $backupDir ($k.Name + '.reg')
                if ($k.Existed -and (Test-Path -LiteralPath $file)) { Reg @('import', $file); V ("ripristinate le viste originali: {0}" -f $k.Name) }
            }
            $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
            Rename-Item -LiteralPath $backupDir -NewName ("FolderViews.restored-$stamp")
            $report.Messages += 'Viste delle cartelle originali ripristinate'
        } else { V 'nessun backup delle viste: niente da ripristinare' }
    }
    # 4. Icon and thumbnail caches (Windows recreates them at the next start of File Explorer).
    if ($RebuildIconCache) {
        $files = @(Join-Path $env:LOCALAPPDATA 'IconCache.db') + @(Get-ChildItem -Path (Join-Path $env:LOCALAPPDATA 'Microsoft\Windows\Explorer') -Include 'iconcache_*.db', 'thumbcache_*.db' -File -Recurse -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })
        $deleted = 0; $locked = 0
        foreach ($f in $files) {
            if (-not (Test-Path -LiteralPath $f)) { continue }
            try { Remove-Item -LiteralPath $f -Force; $deleted++ } catch { $locked++ }
        }
        V ("cache icone/miniature: {0} file cancellati, {1} in uso (lasciati)" -f $deleted, $locked)
        $report.IconCacheDeleted = $deleted; $report.IconCacheLocked = $locked
        $report.Messages += "Cache delle icone ricostruita ($deleted file)"
    }
} catch { $errors += $_.Exception.Message; V ('ERRORE: ' + $_.Exception.Message) }
finally {
    # 5. Always start File Explorer again, whatever happened above.
    Reset-DllCrashCount
    Confirm-Explorer
}
$report.ViewsBackupPresent = Test-Path -LiteralPath $backupInfo
if ($errors.Count) { $report.Errors = $errors }
$j = $report | ConvertTo-Json -Depth 4
if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
$j
if ($errors.Count) { exit 2 }
