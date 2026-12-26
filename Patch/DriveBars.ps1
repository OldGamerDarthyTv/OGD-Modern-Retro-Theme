#requires -Version 5.1
# OGD RetroShell - space bar on the drive icons (2.0.1.10 DEV)
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Windows shows the used-space bar only in the Tiles/Content views. OGD-Start.exe --barre-dischi draws it
# inside every drive icon, so it is there at any icon size, measuring the real space (Start\OGD.Start\DriveBars.cs).
#   -Action Install   copies the program to %LOCALAPPDATA%\OGD\RetroShell\DriveBars\bin (its own copy: OGD Start can
#                     be removed without touching it), starts it with every logon (HKCU Run), starts it now
#   -Action Rollback  closes it, puts back every original drive icon exactly, removes Run entry and program
#   -Action Inspect   installed / running / drives with the bar
# No administrator rights needed: everything is in the user's profile and HKCU.
[CmdletBinding()]
param(
    [ValidateSet('Install', 'Rollback', 'Inspect')][string]$Action = 'Inspect',
    [string]$ReportPath
)
$ErrorActionPreference = 'Stop'
$version = '2.0.1.10 DEV'
$root = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\DriveBars'
$bin = Join-Path $root 'bin'
$exe = Join-Path $bin 'OGD-Start.exe'
$state = Join-Path $root 'stato.json'
$src = Join-Path $PSScriptRoot 'Start'
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$runName = 'OGD RetroShell - Barre dischi'
$report = [ordered]@{ Version = $version; Action = $Action; Messages = @() }
function V([string]$m) { [Console]::Out.WriteLine('[Barre dischi] ' + $m); $script:report.Messages += $m }

# Only our copy (OGD Start runs the same exe from another folder).
function Get-Running {
    $sid = (Get-Process -Id $PID).SessionId
    @(Get-Process -Name 'OGD-Start' -ErrorAction SilentlyContinue | Where-Object { $_.SessionId -eq $sid -and $_.Path -and $_.Path -like ($bin + '\*') })
}
# 2.0.1.3: as administrator only the copy in the program folder is started (the one in the profile can be written by any
# program of the user); it works on the same data.
function Invoke-Exe([string]$arguments) {
    $srcExe = Join-Path $src 'OGD-Start.exe'
    try {
        if (Test-Path -LiteralPath $srcExe) { Start-Process -FilePath $srcExe -ArgumentList $arguments -Wait -WindowStyle Hidden }
        elseif (Test-Path -LiteralPath $exe) { Start-AsUser $exe $arguments; Start-Sleep -Seconds 5 }
    } catch { V ('comando non riuscito: ' + $_.Exception.Message) }
}
# Start with the user's normal rights even when the app runs as administrator (same method as OgdStart.ps1).
function Start-AsUser([string]$file, [string]$arguments) {
    $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    if (-not $admin) { Start-Process -FilePath $file -ArgumentList $arguments; return }
    $task = 'OGD RetroShell - Avvio Barre dischi'
    try {
        $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        $act = New-ScheduledTaskAction -Execute $file -Argument $arguments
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
function Get-Drives {
    if (-not (Test-Path -LiteralPath $state)) { return @() }
    try { $j = Get-Content -LiteralPath $state -Raw -Encoding UTF8 | ConvertFrom-Json; return @($j.PSObject.Properties | ForEach-Object { '{0}: {1}%' -f $_.Name, $_.Value.Pct }) } catch { return @() }
}

$code = 0
switch ($Action) {
    'Inspect' {
        $report.Installed = Test-Path -LiteralPath $exe
        $report.Running = [bool](Get-Running).Count
        $report.AutoStart = [bool](Get-ItemProperty -LiteralPath $runKey -Name $runName -ErrorAction SilentlyContinue)
        $report.Drives = Get-Drives
        V ("installato: {0} - in esecuzione: {1} - avvio automatico: {2} - dischi: {3}" -f $report.Installed, $report.Running, $report.AutoStart, $(if ($report.Drives.Count) { $report.Drives -join ', ' } else { 'nessuno' }))
    }
    'Install' {
        if (-not (Test-Path -LiteralPath (Join-Path $src 'OGD-Start.exe'))) {
            V 'OGD-Start.exe non trovato in Patch\Start: va prima compilato (COMPILA-TUTTO.cmd) o installato il setup.'
            $report.Error = 'PackageMissing'; break
        }
        # Original icons back first: the drive images are captured again (e.g. after an icon style change).
        Invoke-Exe '--barre-dischi-ripristina'
        Get-Running | Stop-Process -Force -ErrorAction SilentlyContinue
        New-Item -ItemType Directory -Path $bin -Force | Out-Null
        Copy-Item -Path (Join-Path $src '*') -Destination $bin -Recurse -Force
        V ("programma copiato in {0}" -f $bin)
        if (-not (Test-Path -LiteralPath $runKey)) { New-Item -Path $runKey -Force | Out-Null }
        New-ItemProperty -LiteralPath $runKey -Name $runName -Value ('"' + $exe + '" --barre-dischi') -PropertyType String -Force | Out-Null
        V 'parte da solo a ogni accesso (chiave Run dell''utente, senza UAC)'
        try { Start-AsUser $exe '--barre-dischi' } catch { V ('avvio non riuscito: ' + $_.Exception.Message) }
        $report.Running = Wait-Running
        if ($report.Running) { Start-Sleep -Seconds 3; $report.Running = [bool](Get-Running).Count }   # still there after the first drawing
        if (-not $report.Running) { V 'ATTENZIONE: installato, ma il programma non e partito'; $report.Error = 'NotStarted' }
        $report.Drives = Get-Drives
        V ("avviato: {0}; dischi con la barra: {1}" -f $report.Running, $(if ($report.Drives.Count) { $report.Drives -join ', ' } else { 'in preparazione' }))
        $report.Installed = $true
    }
    'Rollback' {
        if ((Test-Path -LiteralPath $exe) -or (Test-Path -LiteralPath $state)) { Invoke-Exe '--barre-dischi-ripristina' }
        Get-Running | Stop-Process -Force -ErrorAction SilentlyContinue
        Remove-ItemProperty -LiteralPath $runKey -Name $runName -ErrorAction SilentlyContinue
        if (Test-Path -LiteralPath $bin) { Remove-Item -LiteralPath $bin -Recurse -Force -ErrorAction SilentlyContinue }
        # The saved original icons stay until they have been put back (stato.json is deleted only after that).
        if (Test-Path -LiteralPath $state) { V ('ATTENZIONE: icone originali non rimesse, stato conservato in ' + $state); $report.Error = 'NotRestored'; $code = 3 }
        elseif (Test-Path -LiteralPath $root) { Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue }
        if (-not $code) { V 'barre sulle icone dei dischi tolte, icone originali rimesse' }
        $report.Installed = Test-Path -LiteralPath $exe
    }
}

$j = $report | ConvertTo-Json -Depth 4
if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
$j
exit $code
