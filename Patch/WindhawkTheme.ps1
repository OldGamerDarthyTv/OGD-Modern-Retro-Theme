#requires -Version 5.1
# OGD RetroShell - "Tema OGD Windows 10" through Windhawk (2.0.0.0 ALPHA)
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The app drives, Windhawk is the engine (Docs/PROGETTO-TEMA-WIN10-WINDHAWK.md). This module only configures mods the
# user installed in Windhawk: it never installs Windhawk or a mod.
#   -Action Install   OGD Completo on; Start Menu Styler theme "Windows10"; Taskbar Styler with the OGD bar styles;
#                     File Explorer Styler with "OGD Piatto"; taskbar on the left (TaskbarAl = 0); the mods that clash
#                     with these off; Windhawk restarted so it reads the new settings.
#   -Action Rollback  every value put back exactly as it was (name, kind, value); only what we created is deleted.
#   -Action Inspect   Windhawk present, state of each mod, applied or not.
# Windhawk keeps mod settings in HKLM\SOFTWARE\Windhawk\Engine\Mods\<id>\Settings, one value per setting, lists as
# name[0].field. The [ ] in those names are wildcards for the PowerShell registry cmdlets: values are read, written
# and deleted only through the .NET registry API, by exact name. Needs administrator rights (HKLM).
[CmdletBinding()]
param(
    [ValidateSet('Install', 'Rollback', 'Inspect')][string]$Action = 'Inspect',
    [ValidateSet('OGD', 'scuro', 'chiaro')][string]$Variante = 'OGD',
    [string]$ReportPath,
    # For tests only: other registry places and backup folder, and no Windhawk restart.
    [string]$ModsRoot = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods',
    [string]$AdvancedKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced',
    [string]$StateDir = (Join-Path $env:ProgramData 'OGD\RetroShell\Windhawk'),
    [switch]$NoRestart
)
$ErrorActionPreference = 'Stop'
$version = '2.0.0.0 ALPHA'
$assets = Join-Path $PSScriptRoot 'Assets\Windhawk'
$backupFile = Join-Path $StateDir 'backup.json'
$report = [ordered]@{ Version = $version; Action = $Action; Messages = @() }
function V([string]$m) { [Console]::Out.WriteLine('[Windhawk] ' + $m); $script:report.Messages += $m }

$OgdMod = 'ogd-completo'
$StartMod = 'windows-11-start-menu-styler'
$BarMod = 'windows-11-taskbar-styler'
$ExplorerMod = 'windows-11-file-explorer-styler'
# Doubles of OGD Completo, and the two that broke taskbar and Start on Luis's PC (17/12/2026).
$Conflicts = @('disk-pie-chart', 'mond-desktop-clock', 'invisible-borders', 'win10-colored-borders', 'taskbar-system-info',
    'micrographics-taskbar-clock', 'win81-taskbar-recreation', 'win10-taskbar-on-win11')

# ---------------- registry through .NET (exact names) ----------------
function Split-RegPath([string]$path) {
    if ($path -notmatch '^(HKLM|HKCU):\\(.+)$') { throw "percorso del registro non valido: $path" }
    $base = if ($Matches[1] -eq 'HKLM') { [Microsoft.Win32.Registry]::LocalMachine } else { [Microsoft.Win32.Registry]::CurrentUser }
    @($base, $Matches[2])
}
function Open-Key([string]$path, [switch]$Write, [switch]$Create) {
    $base, $sub = Split-RegPath $path
    if ($Create) { return $base.CreateSubKey($sub) }
    $base.OpenSubKey($sub, [bool]$Write)
}
function Test-Key([string]$path) { $k = Open-Key $path; if ($k) { $k.Close(); return $true }; $false }

# All values of a key (or only the names listed), with their kind.
function Get-Snapshot([string]$path, [string[]]$only) {
    $snap = [ordered]@{ path = $path; only = $only; existed = $false; values = [ordered]@{} }
    $k = Open-Key $path
    if (-not $k) { return $snap }
    try {
        $snap.existed = $true
        foreach ($n in $k.GetValueNames()) {
            if ($only -and ($only -cnotcontains $n)) { continue }
            $kind = $k.GetValueKind($n)
            $val = $k.GetValue($n, $null, [Microsoft.Win32.RegistryValueOptions]::DoNotExpandEnvironmentNames)
            if ($kind -eq [Microsoft.Win32.RegistryValueKind]::Binary) { $val = @([int[]]$val) }
            $snap.values[$n] = [ordered]@{ kind = $kind.ToString(); value = $val }
        }
    } finally { $k.Close() }
    $snap
}

function Convert-Value($kind, $value) {
    switch ($kind) {
        'DWord' { return [int]$value }
        'QWord' { return [long]$value }
        'Binary' { return [byte[]]@($value) }
        'MultiString' { return [string[]]@($value) }
        default { return [string]$value }
    }
}

# A mod the user uninstalled after our Install: its key must not come back (Windhawk would list a broken mod).
function Get-GoneMod([string]$path) {
    if (-not $path.StartsWith($ModsRoot.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) { return $null }
    $id = $path.Substring($ModsRoot.TrimEnd('\').Length + 1).Split('\')[0]
    if (Test-Mod $id) { return $null }
    $id
}
function Restore-Snapshot($snap) {
    $gone = Get-GoneMod $snap.path
    if ($gone) { V "$gone non e piu installato in Windhawk: lasciato com'e"; return }
    $names = @($snap.values.PSObject.Properties.Name)
    if (-not $snap.existed) {
        # The key was created by us: its values go, then the key if nothing else is in it.
        $k = Open-Key $snap.path -Write
        if (-not $k) { return }
        try {
            foreach ($n in $k.GetValueNames()) { if (-not $snap.only -or $snap.only -ccontains $n) { $k.DeleteValue($n) } }
            $empty = $k.ValueCount -eq 0 -and $k.SubKeyCount -eq 0
        } finally { $k.Close() }
        if ($empty) { $base, $sub = Split-RegPath $snap.path; $base.DeleteSubKey($sub, $false) }
        return
    }
    $k = Open-Key $snap.path -Create
    try {
        foreach ($n in $k.GetValueNames()) {
            if ($snap.only -and ($snap.only -cnotcontains $n)) { continue }
            if ($names -cnotcontains $n) { $k.DeleteValue($n) }
        }
        foreach ($p in $snap.values.PSObject.Properties) {
            $k.SetValue($p.Name, (Convert-Value $p.Value.kind $p.Value.value), [Microsoft.Win32.RegistryValueKind]$p.Value.kind)
        }
    } finally { $k.Close() }
}

# ---------------- backup ----------------
$script:backup = $null
function Get-Backup {
    if ($script:backup) { return $script:backup }
    if (Test-Path -LiteralPath $backupFile) { $script:backup = Get-Content -LiteralPath $backupFile -Raw -Encoding UTF8 | ConvertFrom-Json }
    $script:backup
}
# Saved once per place: a second Install must never overwrite the user's original values with ours.
function Save-Before([string]$path, [string[]]$only) {
    $b = Get-Backup
    $items = @(); if ($b) { $items = @($b.items) }
    if ($items | Where-Object { $_.path -ceq $path -and (($_.only -join '|') -ceq ($only -join '|')) }) { return }
    $snap = Get-Snapshot $path $only
    $obj = [ordered]@{ created = $(if ($b) { $b.created } else { (Get-Date).ToString('s') }); items = @($items) + @($snap) }
    New-Item -ItemType Directory -Path $StateDir -Force | Out-Null
    [IO.File]::WriteAllText($backupFile, ($obj | ConvertTo-Json -Depth 8), (New-Object Text.UTF8Encoding($false)))
    $script:backup = Get-Content -LiteralPath $backupFile -Raw -Encoding UTF8 | ConvertFrom-Json
}

# ---------------- Windhawk settings ----------------
function Test-Mod([string]$id) { Test-Key (Join-Path $ModsRoot $id) }
# A mod created in the Windhawk editor (as OGD Completo is, until it is in the catalog) is registered as local@<id>.
function Resolve-Mod([string]$id) {
    if (Test-Mod ('local@' + $id)) { return 'local@' + $id }
    if (Test-Mod $id) { return $id }
    $null
}
function Get-ModEnabled([string]$id) {
    $k = Open-Key (Join-Path $ModsRoot $id); if (-not $k) { return $false }
    try { return -not [int]$k.GetValue('Disabled', 0) } finally { $k.Close() }
}
function Set-ModEnabled([string]$id, [bool]$on) {
    $path = Join-Path $ModsRoot $id
    Save-Before $path @('Disabled')
    $k = Open-Key $path -Write
    try { $k.SetValue('Disabled', [int](-not $on), [Microsoft.Win32.RegistryValueKind]::DWord) } finally { $k.Close() }
}
# Writes plain settings and, if given, replaces the controlStyles list (old entries first removed, or the tail of a
# longer list would stay active).
function Set-ModSettings([string]$id, $plain, $styles) {
    $path = Join-Path (Join-Path $ModsRoot $id) 'Settings'
    Save-Before $path $null
    $k = Open-Key $path -Create
    try {
        foreach ($p in $plain.GetEnumerator()) {
            $v = $p.Value
            if ($v -is [int] -or $v -is [long]) { $k.SetValue($p.Key, [int]$v, [Microsoft.Win32.RegistryValueKind]::DWord) }
            else { $k.SetValue($p.Key, [string]$v, [Microsoft.Win32.RegistryValueKind]::String) }
        }
        if ($null -ne $styles) {
            foreach ($n in $k.GetValueNames()) { if ($n.StartsWith('controlStyles[')) { $k.DeleteValue($n) } }
            $i = 0
            foreach ($cs in $styles) {
                $k.SetValue("controlStyles[$i].target", [string]$cs.target, [Microsoft.Win32.RegistryValueKind]::String)
                $j = 0
                foreach ($s in $cs.styles) { $k.SetValue("controlStyles[$i].styles[$j]", [string]$s, [Microsoft.Win32.RegistryValueKind]::String); $j++ }
                $i++
            }
        }
    } finally { $k.Close() }
}

# OGD-Barra-*.txt: the "controlStyles:" text written for pasting in the mod (- target: X / styles: / - Style=Value).
function Read-StyleText([string]$file) {
    $list = @(); $cur = $null
    foreach ($line in (Get-Content -LiteralPath $file -Encoding UTF8)) {
        if ($line -match '^\s*-\s*target:\s*(.+?)\s*$') { if ($cur) { $list += $cur }; $cur = [ordered]@{ target = $Matches[1]; styles = @() } }
        elseif ($cur -and $line -match '^\s*-\s*(.+?)\s*$') { $cur.styles += $Matches[1] }
    }
    if ($cur) { $list += $cur }
    if (-not $list.Count) { throw "nessuno stile in $file" }
    $list
}

function Send-TraySettings {
    if (-not ('OgdWh.Native' -as [type])) {
        Add-Type -Namespace OgdWh -Name Native -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern IntPtr SendMessageTimeout(IntPtr h, uint m, UIntPtr w, string l, uint f, uint t, out UIntPtr r);'
    }
    $r = [UIntPtr]::Zero
    [void][OgdWh.Native]::SendMessageTimeout([IntPtr]0xffff, 0x1A, [UIntPtr]::Zero, 'TraySettings', 2, 3000, [ref]$r)
}

function Restart-Windhawk {
    if ($NoRestart) { V 'riavvio di Windhawk saltato (prova)'; return }
    $exe = Join-Path $env:ProgramFiles 'Windhawk\windhawk.exe'
    if (-not (Test-Path -LiteralPath $exe)) { return }
    if (-not (Get-Process -Name windhawk -ErrorAction SilentlyContinue)) { V 'Windhawk non e in esecuzione: le impostazioni entrano al prossimo avvio'; return }
    Start-Process -FilePath $exe -ArgumentList '-restart', '-tray-only'
    V 'Windhawk riavviato'
}

function Test-Admin {
    if ($ModsRoot -notlike 'HKLM:*') { return $true }
    ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

# ---------------- actions ----------------
$code = 0
try {
    $report.WindhawkInstalled = Test-Key $ModsRoot
    switch ($Action) {
        'Inspect' {
            $mods = [ordered]@{}
            foreach ($id in @($OgdMod, $StartMod, $BarMod, $ExplorerMod) + $Conflicts) {
                $real = Resolve-Mod $id
                $mods[$id] = [ordered]@{ Installed = [bool]$real; Enabled = [bool]$real -and (Get-ModEnabled $real); Key = $real }
            }
            $report.Mods = $mods
            $report.Missing = @(@($OgdMod, $StartMod, $ExplorerMod) | Where-Object { -not $mods[$_].Installed })
            $report.ConflictsOn = @($Conflicts | Where-Object { $mods[$_].Enabled })
            $report.Applied = Test-Path -LiteralPath $backupFile
        }
        'Install' {
            if (-not $report.WindhawkInstalled) { $report.Error = 'WindhawkMissing'; V 'Windhawk non e installato: installalo tu da windhawk.net'; $code = 2; break }
            if (-not (Test-Admin)) { throw 'servono i diritti di amministratore (impostazioni di Windhawk in HKLM)' }
            $applied = @(); $missing = @()
            foreach ($id in $Conflicts) {
                if ((Test-Mod $id) -and (Get-ModEnabled $id)) { Set-ModEnabled $id $false; V "spento $id (fa le stesse cose o rompe la barra)" }
            }
            $ogd = Resolve-Mod $OgdMod
            if ($ogd) {
                # CPU and RAM go under the desktop clock; the taskbar part stays off (its text covered the taskbar buttons).
                # 2.0.0.0: the taskbar style comes from the OGD engine (part "stile"), not from Windows 11 Taskbar Styler.
                Set-ModSettings $ogd ([ordered]@{ 'barra.attivo' = 0; 'desktop.cpu' = 1; 'desktop.ram' = 1; 'dischi.stile' = 'quadrante'; 'dischi.colore' = 'semaforo'; 'stile.attivo' = 1; 'stile.variante' = $Variante.ToLowerInvariant() }) $null
                Set-ModEnabled $ogd $true; $applied += $ogd
                # 2.0.0.0: the #OGD logo for the Start button. The mod reads it from the user's folder (no admin rights needed there).
                try {
                    $logoDir = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Stile'
                    New-Item -ItemType Directory -Force -Path $logoDir | Out-Null
                    Copy-Item -LiteralPath (Join-Path $assets 'ogd-start-logo.png') -Destination (Join-Path $logoDir 'ogd-start-logo.png') -Force
                    V 'logo #OGD per il pulsante Start copiato'
                } catch { V "logo #OGD non copiato: $($_.Exception.Message)" }
            } else { $missing += $OgdMod }
            if (Test-Mod $StartMod) {
                Set-ModSettings $StartMod ([ordered]@{ theme = 'Windows10' }) $null
                Set-ModEnabled $StartMod $true; $applied += $StartMod
            } else { $missing += $StartMod }
            # The OGD engine and Taskbar Styler would change the same elements: Taskbar Styler goes off (Rollback turns it on again).
            if ((Test-Mod $BarMod) -and (Get-ModEnabled $BarMod)) {
                if ($ogd) { Set-ModEnabled $BarMod $false; V "spento ${BarMod}: la barra ora la disegna il motore OGD" }
                else { Set-ModSettings $BarMod ([ordered]@{ theme = '' }) (Read-StyleText (Join-Path $assets "OGD-Barra-$Variante.txt")); $applied += $BarMod }
            }
            if (Test-Mod $ExplorerMod) {
                $t = Get-Content -LiteralPath (Join-Path $assets 'ogd-esplora.json') -Raw -Encoding UTF8 | ConvertFrom-Json
                $plain = [ordered]@{}; foreach ($p in $t.impostazioni.PSObject.Properties) { $plain[$p.Name] = $p.Value }
                Set-ModSettings $ExplorerMod $plain @($t.controlStyles)
                Set-ModEnabled $ExplorerMod $true; $applied += $ExplorerMod
            } else { $missing += $ExplorerMod }
            # Taskbar on the left, as in Windows 10.
            Save-Before $AdvancedKey @('TaskbarAl')
            $k = Open-Key $AdvancedKey -Create
            try { $k.SetValue('TaskbarAl', 0, [Microsoft.Win32.RegistryValueKind]::DWord) } finally { $k.Close() }
            if (-not $NoRestart) { Send-TraySettings }
            $report.Applied = $applied; $report.Missing = $missing
            foreach ($m in $missing) { V "mod non installato, parte saltata: $m (installalo tu da Windhawk)" }
            Restart-Windhawk
        }
        'Rollback' {
            $b = Get-Backup
            if (-not $b) { $report.Nothing = $true; V 'niente da ripristinare'; break }
            if (-not (Test-Admin)) { throw 'servono i diritti di amministratore (impostazioni di Windhawk in HKLM)' }
            $items = @($b.items); [array]::Reverse($items)
            foreach ($it in $items) { Restore-Snapshot $it }
            Remove-Item -LiteralPath $backupFile
            $script:backup = $null
            V ('ripristinati {0} gruppi di valori, com erano' -f $items.Count)
            if (-not $NoRestart) { Send-TraySettings }
            Restart-Windhawk
        }
    }
} catch {
    $report.Error = $_.Exception.Message
    V ('ERRORE: ' + $_.Exception.Message + ' (riga ' + $_.InvocationInfo.ScriptLineNumber + ')')
    $code = 1
}
$j = $report | ConvertTo-Json -Depth 6
if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
exit $code
