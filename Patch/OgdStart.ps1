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
#   -Action Update    2.0.1.11, run by the setup: if this user has the menu or the drive bars, the program is replaced with the
#                     new one (and the second copy of the versions before goes away with its Run entry). Otherwise nothing.
#   -Action Inspect   only reports: installed, running, .NET runtime present, package built.
# 27/12/2026: the same program also draws the space bars of the drives (DriveBars.ps1): one OGD-Start.exe for everything.
# Rollback leaves it running for them if they are on. The common part is in OgdStart-Comune.ps1.
# Nothing in Windows is replaced: the native Start menu stays; OGD Start simply opens in its place.
[CmdletBinding()]
param(
    [ValidateSet('Install', 'Rollback', 'Update', 'Inspect')][string]$Action = 'Inspect',
    [switch]$Purge,
    [switch]$NoStart,
    [string]$ReportPath
)
$ErrorActionPreference = 'Stop'
$keepChoice = $false
$version = '2.0.1.12 DEV'
. (Join-Path $PSScriptRoot 'OgdStart-Comune.ps1')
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

function New-Shortcut([string]$path, [string]$target, [string]$arguments, [string]$icon, [string]$desc) {
    $sh = New-Object -ComObject WScript.Shell
    $l = $sh.CreateShortcut($path)
    $l.TargetPath = $target; $l.Arguments = $arguments; $l.WorkingDirectory = Split-Path $target
    if ($icon -and (Test-Path -LiteralPath $icon)) { $l.IconLocation = $icon + ',0' }
    $l.Description = $desc
    $l.Save()
    [void][Runtime.InteropServices.Marshal]::ReleaseComObject($sh)
}

$runtime = Test-DesktopRuntime
$report.RuntimeVersion = $runtime
$report.PackageBuilt = Test-Path -LiteralPath $srcExe

if ($Action -eq 'Update') {
    $menuOn = Test-MenuOn; $barsOn = Test-BarsOn; $keepChoice = $true   # the setup does not change which Start menu opens
    if ($menuOn) { $Action = 'Install' }
    elseif (-not $barsOn) { V 'ne menu ne barre dei dischi: niente da aggiornare' }
    elseif (-not $report.PackageBuilt -or -not $runtime) { $report.Error = 'PackageOrRuntimeMissing'; V 'programma nuovo o .NET 11 mancante: resta quello di prima' }
    else {
        Stop-Program; Remove-OldBars
        Set-Feature 'Menu' 0; Set-Feature 'DriveBars' 1
        Install-Program
        if (-not (Start-Program)) { $report.Error = 'NotStarted'; V 'ATTENZIONE: aggiornato, ma il programma non e partito' }
    }
}
switch ($Action) {
    'Inspect' {
        $report.Installed = [bool](Test-MenuOn)
        $report.Running = $report.Installed -and [bool](Get-Running).Count
        $report.AutoStart = [bool](Get-ItemProperty -LiteralPath $runKey -Name $runName -ErrorAction SilentlyContinue)
        $report.WindowsChosen = $report.Installed -and (Get-Feature 'StartWindows') -eq 1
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
        $bars = Test-BarsOn
        Stop-Program
        Remove-OldBars
        if ($bars) { Set-Feature 'DriveBars' 1 }
        Set-Feature 'Menu' 1
        # 2.0.1.12: OGD Start asked for in the app: the Start button opens it again.
        if (-not $keepChoice) { Set-Feature 'StartWindows' 0 }
        Install-Program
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
            $report.Running = Start-Program
            if ($report.Running) { V ("avviato con i permessi normali: premi il tasto Windows ({0} processo/i)" -f (Get-Running).Count) }
            else { V 'ATTENZIONE: installato, ma il programma non e partito'; $report.Error = 'NotStarted' }
        }
        $report.Installed = $true
    }
    'Rollback' {
        $bars = (Test-Path -LiteralPath $exe) -and (Get-Feature 'DriveBars') -eq 1
        if ($bars) {
            Stop-Program
            Set-Feature 'Menu' 0   # before the restart: the program reads it when it starts
            if (-not (Start-Program)) { V 'ATTENZIONE: le barre dei dischi non sono ripartite'; $report.Error = 'BarsNotStarted' }
            else { V 'il programma resta solo per le barre dei dischi' }
        } else { Uninstall-Program }
        if (Test-Path -LiteralPath $pcVerb) { Remove-Item -LiteralPath $pcVerb -Recurse -Force -ErrorAction SilentlyContinue }
        foreach ($k in (Join-Path $pcKey 'shell'), $pcKey) {   # only if nothing else is in there
            $x = Get-Item -LiteralPath $k -ErrorAction SilentlyContinue
            if ($x -and -not $x.SubKeyCount -and -not $x.ValueCount) { Remove-Item -LiteralPath $k -Force -ErrorAction SilentlyContinue }
        }
        if (Test-Path -LiteralPath $oldLnkDir) { Remove-Item -LiteralPath $oldLnkDir -Recurse -Force -ErrorAction SilentlyContinue }
        if (Test-Path -LiteralPath $lnkDir) { Remove-Item -LiteralPath $lnkDir -Recurse -Force -ErrorAction SilentlyContinue }
        if ($Purge -and -not $bars -and (Test-Path -LiteralPath $startRoot)) { Remove-Item -LiteralPath $startRoot -Recurse -Force -ErrorAction SilentlyContinue; V 'tolte anche le tue categorie personalizzate' }
        V 'OGD Start tolto: torna il menu Start di Windows'
        $report.Installed = [bool](Test-MenuOn)
    }
}

$j = $report | ConvertTo-Json -Depth 4
if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $j, (New-Object Text.UTF8Encoding($false))) }
$j
