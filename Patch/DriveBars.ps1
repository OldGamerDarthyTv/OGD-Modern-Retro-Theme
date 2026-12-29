#requires -Version 5.1
# OGD RetroShell - space bar on the drive icons (2.0.1.11 DEV)
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Windows shows the used-space bar only in the Tiles/Content views. OGD-Start.exe draws it inside every drive icon, so it
# is there at any icon size, measuring the real space (Start\OGD.Start\DriveBars.cs).
# 27/12/2026: the same OGD-Start.exe of the Start menu does it, no second copy and no second process.
#   -Action Install   turns the bars on in OGD-Start.exe (installed if it is not there, without the Start menu) and restarts it
#   -Action Rollback  turns them off and puts back every original drive icon exactly; the program goes away too if the Start
#                     menu is not in use
#   -Action Inspect   on / running / drives with the bar
# No administrator rights needed: everything is in the user's profile and HKCU.
[CmdletBinding()]
param(
    [ValidateSet('Install', 'Rollback', 'Inspect')][string]$Action = 'Inspect',
    [string]$ReportPath
)
$ErrorActionPreference = 'Stop'
$version = '2.0.1.11 DEV'
. (Join-Path $PSScriptRoot 'OgdStart-Comune.ps1')
$state = Join-Path $barsRoot 'stato.json'
$report = [ordered]@{ Version = $version; Action = $Action; Messages = @() }
function V([string]$m) { [Console]::Out.WriteLine('[Barre dischi] ' + $m); $script:report.Messages += $m }

function Restore-Icons {
    if (Invoke-SrcExe '--barre-dischi-ripristina') { return }
    if (Test-Path -LiteralPath $exe) { Start-AsUser $exe '--barre-dischi-ripristina'; Start-Sleep -Seconds 5 }
}
function Get-Drives {
    if (-not (Test-Path -LiteralPath $state)) { return @() }
    try { $j = Get-Content -LiteralPath $state -Raw -Encoding UTF8 | ConvertFrom-Json; return @($j.PSObject.Properties | ForEach-Object { '{0}: {1}%' -f $_.Name, $_.Value.Pct }) } catch { return @() }
}

$code = 0
switch ($Action) {
    'Inspect' {
        $report.Installed = [bool](Test-BarsOn)
        $running = if (Test-OldBars) { Get-AllRunning } else { Get-Running }
        $report.Running = $report.Installed -and [bool]@($running).Count
        $report.AutoStart = [bool](@($runName, $oldBarsRun) | Where-Object { Get-ItemProperty -LiteralPath $runKey -Name $_ -ErrorAction SilentlyContinue })
        $report.Drives = Get-Drives
        V ("installato: {0} - in esecuzione: {1} - avvio automatico: {2} - dischi: {3}" -f $report.Installed, $report.Running, $report.AutoStart, $(if ($report.Drives.Count) { $report.Drives -join ', ' } else { 'nessuno' }))
    }
    'Install' {
        if (-not (Test-Path -LiteralPath $srcExe)) {
            V 'OGD-Start.exe non trovato in Patch\Start: va prima compilato (COMPILA-TUTTO.cmd) o installato il setup.'
            $report.Error = 'PackageMissing'; break
        }
        # Original icons back first: the drive images are captured again (e.g. after an icon style change).
        $menu = Test-MenuOn
        Restore-Icons
        Stop-Program
        Remove-OldBars
        Set-Feature 'Menu' ([int]$menu)
        Set-Feature 'DriveBars' 1
        Install-Program
        $report.Running = Start-Program
        if ($report.Running) { Start-Sleep -Seconds 3; $report.Running = [bool](Get-Running).Count }   # still there after the first drawing
        if (-not $report.Running) { V 'ATTENZIONE: installato, ma il programma non e partito'; $report.Error = 'NotStarted' }
        $report.Drives = Get-Drives
        V ("avviato: {0}; dischi con la barra: {1}" -f $report.Running, $(if ($report.Drives.Count) { $report.Drives -join ', ' } else { 'in preparazione' }))
        $report.Installed = $true
    }
    'Rollback' {
        if ((Test-BarsOn) -or (Test-Path -LiteralPath $state)) { Restore-Icons }
        Remove-OldBars
        Clear-Feature 'DriveBars'   # the running program has already stopped the bars: the Start menu goes on
        if (-not (Test-MenuOn)) { Uninstall-Program }
        # The saved original icons stay until they have been put back (stato.json is deleted only after that).
        if (Test-Path -LiteralPath $state) { V ('ATTENZIONE: icone originali non rimesse, stato conservato in ' + $state); $report.Error = 'NotRestored'; $code = 3 }
        elseif (Test-Path -LiteralPath $barsRoot) { Remove-Item -LiteralPath $barsRoot -Recurse -Force -ErrorAction SilentlyContinue }
        if (-not $code) { V 'barre sulle icone dei dischi tolte, icone originali rimesse' }
        $report.Installed = [bool](Test-BarsOn)
    }
}

$j = $report | ConvertTo-Json -Depth 4
if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
$j
exit $code
