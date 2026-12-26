#requires -Version 5.1
# OGD RetroShell - OGD Start (menu Start a categorie) e Impostazioni OGD (1.5.0.0).
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   -Action Install   copies OGD-Start.exe (from Patch\Start, built by COMPILA-TUTTO.cmd) and the icon pack
#                     to %LOCALAPPDATA%\OGD\RetroShell\Start\bin, starts it with every logon (HKCU Run), adds the
#                     "Impostazioni OGD" shortcut to the Start menu and starts it now, ALWAYS with normal rights.
#   -Action Rollback  closes it, removes the Run entry, the shortcut and the program (your categories are kept
#                     unless -Purge).
#   -Action Inspect   only reports: installed, running, .NET runtime present, package built.
# Nothing in Windows is replaced: the native Start menu stays; OGD Start simply opens in its place.
[CmdletBinding()]
param(
    [ValidateSet('Install', 'Rollback', 'Inspect')][string]$Action = 'Inspect',
    [switch]$Purge,
    [switch]$NoStart,
    [string]$ReportPath
)
$ErrorActionPreference = 'Stop'
$version = '2.0.1.10 DEV'
$root = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Start'
$bin = Join-Path $root 'bin'
$exe = Join-Path $bin 'OGD-Start.exe'
$src = Join-Path $PSScriptRoot 'Start'
$srcExe = Join-Path $src 'OGD-Start.exe'
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$runName = 'OGD RetroShell - OGD Start'
$programs = [Environment]::GetFolderPath('Programs')
$lnkDir = Join-Path $programs 'OGD Modern Retro Theme'
$oldLnkDir = Join-Path $programs 'OGD RetroShell'   # name used up to 2.0.0.5: removed at Install and Rollback
$lnkSettings = Join-Path $lnkDir 'Impostazioni OGD.lnk'
$lnkStart = Join-Path $lnkDir 'OGD Start.lnk'
# Built with a code: Windows PowerShell 5.1 reads this file without its accents.
$pcName = 'Propriet' + [char]0xE0 + ' del computer'
$lnkComputer = Join-Path $lnkDir ($pcName + '.lnk')
# 2.0.1.6: one more entry in the right-click menu of This PC. The Properties entry of Windows is not touched.
$pcKey = 'HKCU:\Software\Classes\CLSID\{20D04FE0-3AEA-1069-A2D8-08002B30309D}'
$pcVerb = Join-Path $pcKey 'shell\OGD.Proprieta'
$report = [ordered]@{ Version = $version; Action = $Action; Messages = @() }
function V([string]$m) { [Console]::Out.WriteLine('[OGD Start] ' + $m); $script:report.Messages += $m }

# .NET 11 Desktop Runtime (OGD-Start.exe is framework-dependent: small download, updated by Windows Update).
function Test-DesktopRuntime {
    foreach ($base in @("$env:ProgramFiles\dotnet\shared\Microsoft.WindowsDesktop.App", "${env:ProgramFiles(x86)}\dotnet\shared\Microsoft.WindowsDesktop.App")) {
        if (-not (Test-Path -LiteralPath $base)) { continue }
        $v = @(Get-ChildItem -LiteralPath $base -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^(\d+)\.\d+\.\d+$' -and [int]$Matches[1] -ge 11 } | Sort-Object Name -Descending)
        if ($v.Count) { return $v[0].Name }
    }
    return $null
}
# 1.7.3.0: only this copy (the drive bars run the same exe from %LOCALAPPDATA%\OGD\RetroShell\DriveBars\bin).
function Get-Running { @(Get-Process -Name 'OGD-Start' -ErrorAction SilentlyContinue | Where-Object { $_.SessionId -eq (Get-Process -Id $PID).SessionId -and -not ($_.Path -and $_.Path -like '*\DriveBars\bin\*') }) }

# Start with the user's normal rights even when the app runs as administrator (same method as File Explorer).
function Start-AsUser([string]$file, [string]$arguments) {
    $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    if (-not $admin) {
        if ($arguments) { Start-Process -FilePath $file -ArgumentList $arguments } else { Start-Process -FilePath $file }
        return
    }
    $task = 'OGD RetroShell - Avvio OGD Start'
    try {
        $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        $act = if ($arguments) { New-ScheduledTaskAction -Execute $file -Argument $arguments } else { New-ScheduledTaskAction -Execute $file }
        $pri = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Limited
        # 2.0.1.4: without these settings Windows does not start a task on battery power, and says nothing.
        $set = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero)
        Register-ScheduledTask -TaskName $task -Action $act -Principal $pri -Settings $set -Force | Out-Null
        Start-ScheduledTask -TaskName $task
        Start-Sleep -Seconds 2
    } finally { Unregister-ScheduledTask -TaskName $task -Confirm:$false -ErrorAction SilentlyContinue }
}

# 2.0.1.4: a slow PC needs a moment; if the program is still not there the app must say so.
function Wait-Running([int]$seconds = 10) {
    $deadline = (Get-Date).AddSeconds($seconds)
    while (-not (Get-Running).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 250 }
    return [bool](Get-Running).Count
}

function New-Shortcut([string]$path, [string]$target, [string]$arguments, [string]$icon, [string]$desc) {
    $sh = New-Object -ComObject WScript.Shell
    $l = $sh.CreateShortcut($path)
    $l.TargetPath = $target; $l.Arguments = $arguments; $l.WorkingDirectory = Split-Path $target
    if ($icon -and (Test-Path -LiteralPath $icon)) { $l.IconLocation = $icon + ',0' }
    $l.Description = $desc
    $l.Save()
    [void][Runtime.InteropServices.Marshal]::ReleaseComObject($sh)
}

function Stop-OgdStart {
    # 2.0.1.3: never the copy in the profile with administrator rights (any program of the user can write there).
    if ((Test-Path -LiteralPath $exe) -and (Test-Path -LiteralPath $srcExe)) { try { Start-Process -FilePath $srcExe -ArgumentList '--exit' -Wait -WindowStyle Hidden } catch { } }
    $deadline = (Get-Date).AddSeconds(4)
    while ((Get-Running).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 200 }
    Get-Running | Stop-Process -Force -ErrorAction SilentlyContinue
}

$runtime = Test-DesktopRuntime
$report.RuntimeVersion = $runtime
$report.PackageBuilt = Test-Path -LiteralPath $srcExe

switch ($Action) {
    'Inspect' {
        $report.Installed = Test-Path -LiteralPath $exe
        $report.Running = [bool](Get-Running).Count
        $report.AutoStart = [bool](Get-ItemProperty -LiteralPath $runKey -Name $runName -ErrorAction SilentlyContinue)
        V ("installato: {0} - in esecuzione: {1} - avvio automatico: {2} - .NET Desktop Runtime 11+: {3}" -f $report.Installed, $report.Running, $report.AutoStart, $(if ($runtime) { $runtime } else { 'NO' }))
    }
    'Install' {
        if (-not $report.PackageBuilt) {
            V 'OGD-Start.exe non trovato in Patch\Start: va prima compilato con COMPILA-TUTTO.cmd (o installato il setup, o scaricato il pacchetto completo).'
            $report.Error = 'PackageMissing'; break
        }
        if (-not $runtime) {
            V 'Manca il .NET 11 Desktop Runtime (gratuito, Microsoft). Installalo con:  winget install Microsoft.DotNet.DesktopRuntime.11  e poi riprova.'
            $report.Error = 'RuntimeMissing'; break
        }
        Stop-OgdStart
        New-Item -ItemType Directory -Path $bin -Force | Out-Null
        Copy-Item -Path (Join-Path $src '*') -Destination $bin -Recurse -Force
        # The icon pack next to the program (Modern always, Light for the light style).
        foreach ($p in @(@{ From = 'Win10Modern'; To = 'Modern' }, @{ From = 'Win10Light'; To = 'Light' })) {
            $from = Join-Path $PSScriptRoot ('Assets\' + $p.From)
            if (Test-Path -LiteralPath $from) {
                $to = Join-Path $bin ('icons\' + $p.To)
                New-Item -ItemType Directory -Path $to -Force | Out-Null
                Copy-Item -Path (Join-Path $from '*') -Destination $to -Recurse -Force
            }
        }
        V ("programma copiato in {0}" -f $bin)
        if (-not (Test-Path -LiteralPath $runKey)) { New-Item -Path $runKey -Force | Out-Null }
        New-ItemProperty -LiteralPath $runKey -Name $runName -Value ('"' + $exe + '"') -PropertyType String -Force | Out-Null
        V 'parte da solo a ogni accesso (chiave Run dell''utente, senza UAC)'
        New-Item -ItemType Directory -Path $lnkDir -Force | Out-Null
        if (Test-Path -LiteralPath $oldLnkDir) { Remove-Item -LiteralPath $oldLnkDir -Recurse -Force -ErrorAction SilentlyContinue }
        $icoSet = Join-Path $bin 'icons\Modern\Comandi\Impostazioni.ico'
        $icoStart = Join-Path $bin 'icons\Modern\Comandi\Start.ico'
        New-Shortcut $lnkSettings $exe '--impostazioni' $icoSet 'Impostazioni OGD: pannello piatto che apre le pagine di Windows'
        New-Shortcut $lnkStart $exe '--mostra' $icoStart 'OGD Start: menu Start a categorie'
        $icoPc = Join-Path $bin 'icons\Modern\Pannello\Sistema.ico'
        New-Shortcut $lnkComputer $exe '--proprieta' $icoPc ($pcName + ': dati del PC e logo #OGD')
        New-Item -Path (Join-Path $pcVerb 'command') -Force | Out-Null
        Set-ItemProperty -LiteralPath $pcVerb -Name MUIVerb -Value ($pcName + ' (OGD)')
        Set-ItemProperty -LiteralPath $pcVerb -Name Icon -Value $icoPc
        Set-Item -LiteralPath (Join-Path $pcVerb 'command') -Value ('"' + $exe + '" --proprieta')
        V 'Proprieta del computer: nel menu Start e nel tasto destro su Questo PC'
        V 'collegamenti "Impostazioni OGD" e "OGD Start" aggiunti al menu Start (cartella OGD Modern Retro Theme)'
        if (-not $NoStart) {
            try { Start-AsUser $exe '' } catch { V ('avvio non riuscito: ' + $_.Exception.Message) }
            $report.Running = Wait-Running
            if ($report.Running) { V ("avviato con i permessi normali: premi il tasto Windows ({0} processo/i)" -f (Get-Running).Count) }
            else { V 'ATTENZIONE: installato, ma il programma non e partito'; $report.Error = 'NotStarted' }
        }
        $report.Installed = $true
    }
    'Rollback' {
        Stop-OgdStart
        Remove-ItemProperty -LiteralPath $runKey -Name $runName -ErrorAction SilentlyContinue
        if (Test-Path -LiteralPath $pcVerb) { Remove-Item -LiteralPath $pcVerb -Recurse -Force -ErrorAction SilentlyContinue }
        foreach ($k in (Join-Path $pcKey 'shell'), $pcKey) {   # only if nothing else is in there
            $x = Get-Item -LiteralPath $k -ErrorAction SilentlyContinue
            if ($x -and -not $x.SubKeyCount -and -not $x.ValueCount) { Remove-Item -LiteralPath $k -Force -ErrorAction SilentlyContinue }
        }
        if (Test-Path -LiteralPath $oldLnkDir) { Remove-Item -LiteralPath $oldLnkDir -Recurse -Force -ErrorAction SilentlyContinue }
        if (Test-Path -LiteralPath $lnkDir) { Remove-Item -LiteralPath $lnkDir -Recurse -Force -ErrorAction SilentlyContinue }
        if (Test-Path -LiteralPath $bin) { Remove-Item -LiteralPath $bin -Recurse -Force -ErrorAction SilentlyContinue }
        if ($Purge -and (Test-Path -LiteralPath $root)) { Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue; V 'tolte anche le tue categorie personalizzate' }
        V 'OGD Start tolto: torna il menu Start di Windows'
        $report.Installed = Test-Path -LiteralPath $exe
    }
}

$j = $report | ConvertTo-Json -Depth 4
if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
$j
