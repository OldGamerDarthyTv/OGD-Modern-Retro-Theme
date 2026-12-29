#requires -Version 5.1
# OGD RetroShell - "Rimuovi tutto" without a window (1.6.1.0, 1.7.0.0): used by the uninstaller, same order as the app button.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   -IncludeDebloater   also puts back what "#OGD Retro Debloater" changed (every backup, newest first).
#                       Removed apps cannot come back from a backup: reinstall them from the Microsoft Store.
#   -LogPath            where to write the log (default %ProgramData%\OGD\RetroShell\disinstallazione.log)
#   -AeroLiteLegacyOnly only undo what Aero Lite (1.7.1.0-1.7.2.1, removed) left behind, then stop: used by the
#                       app engine when it finds those leftovers on a PC updated from those versions.
# Function names: never one-letter names such as R (alias of Invoke-History) or M: aliases win over functions.
# Run as administrator (the uninstaller is). Never stops halfway: every step is tried and logged.
[CmdletBinding()]
param([switch]$IncludeDebloater, [switch]$AeroLiteLegacyOnly, [string]$LogPath)
$ErrorActionPreference = 'Continue'
# 22/12/2026: the uninstaller is a 32-bit program: its PowerShell saw the 32-bit registry and SysWOW64, so icons, the
# Windhawk mod and the old DLL were not undone. Start again as 64-bit and give back the same exit code.
if ([Environment]::Is64BitOperatingSystem -and -not [Environment]::Is64BitProcess) {
    $again = @('-NoProfile', '-NonInteractive', '-ExecutionPolicy', 'Bypass', '-File', $PSCommandPath)
    if ($IncludeDebloater) { $again += '-IncludeDebloater' }
    if ($AeroLiteLegacyOnly) { $again += '-AeroLiteLegacyOnly' }
    if ($LogPath) { $again += @('-LogPath', $LogPath) }
    & (Join-Path $env:WINDIR 'Sysnative\WindowsPowerShell\v1.0\powershell.exe') @again
    exit $LASTEXITCODE
}
$script:failed = @()
$version = '2.0.1.11 DEV'
$here = $PSScriptRoot
if (-not $LogPath) { $LogPath = Join-Path $env:ProgramData 'OGD\RetroShell\disinstallazione.log' }
New-Item -ItemType Directory -Path (Split-Path $LogPath) -Force | Out-Null
$ps = Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'
$reports = Join-Path $env:ProgramData 'OGD\RetroShell\Disinstallazione'
if (-not $AeroLiteLegacyOnly) { New-Item -ItemType Directory -Path $reports -Force | Out-Null }
function Write-Step([string]$m) { $line = (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + '  ' + $m; Add-Content -LiteralPath $LogPath -Value $line -Encoding UTF8; [Console]::Out.WriteLine($line) }
function Invoke-Step([string]$script, [string[]]$a) {
    $file = Join-Path $here $script
    if (-not (Test-Path -LiteralPath $file)) { Write-Step "manca ${script}: saltato"; return 99 }
    $out = & $ps -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $file @a 2>&1 | ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    foreach ($o in $out) { if ($o -and $o -notmatch '^\s*[\{\}\[\]"]') { Add-Content -LiteralPath $LogPath -Value ('    ' + $o) -Encoding UTF8 } }
    $shown = ($a | Where-Object { $_ -notmatch '[\\:]' }) -join ' '
    Write-Step ("{0} {1}: uscita {2}" -f $script, $shown, $code)
    if ($code -ne 0) { $script:failed += $script }
    return $code
}
function Get-ReportFile([string]$n) { Join-Path $reports ($n + '.json') }

# Aero Lite (1.7.1.0-1.7.2.1) has been removed: AeroLite.ps1 is gone, only its undo part is kept here, so a PC
# updated from those versions is left clean. What AeroLite.ps1 Apply had changed (originals saved once in
# %LOCALAPPDATA%\OGD\RetroShell\AeroLite\original-state.json as { Exists, Value } pairs):
#   HKCU ...\Themes\Personalize          EnableTransparency = 1
#   HKCU Software\OGD\RetroShell\Shell    AeroLite = 1, AeroTint, AeroAlpha (read by the old DLL only)
#   HKLM ...\Explorer\Advanced            UseOLEDTaskbarTransparency = 1 (only if run as administrator: MachineSaved)
# Transparency and the taskbar value go back to the saved originals; the three AeroLite values are always deleted
# (the DLL no longer reads them), with or without a backup.
function Undo-AeroLiteLegacy {
    $stateFile = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\AeroLite\original-state.json'
    $shellKey = 'HKCU:\Software\OGD\RetroShell\Shell'
    $found = $false
    if (Test-Path -LiteralPath $stateFile) {
        $found = $true
        try {
            $s = Get-Content -LiteralPath $stateFile -Raw | ConvertFrom-Json
            $targets = @(@{ Path = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'; Name = 'EnableTransparency'; Saved = $s.EnableTransparency })
            if ($s.MachineSaved) { $targets += @{ Path = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Advanced'; Name = 'UseOLEDTaskbarTransparency'; Saved = $s.UseOLEDTaskbarTransparency } }
            foreach ($t in $targets) {
                try {
                    if ($null -eq $t.Saved) { continue }
                    if ($t.Saved.Exists) {
                        if (-not (Test-Path -LiteralPath $t.Path)) { New-Item -Path $t.Path -Force | Out-Null }
                        New-ItemProperty -LiteralPath $t.Path -Name $t.Name -Value ([int]$t.Saved.Value) -PropertyType DWord -Force | Out-Null
                        Write-Step ("Aero Lite (vecchia versione): {0} rimesso a {1}" -f $t.Name, $t.Saved.Value)
                    } elseif ($null -ne (Get-ItemProperty -LiteralPath $t.Path -Name $t.Name -ErrorAction SilentlyContinue)) {
                        Remove-ItemProperty -LiteralPath $t.Path -Name $t.Name -Force
                        Write-Step ("Aero Lite (vecchia versione): {0} tolto (non esisteva prima)" -f $t.Name)
                    }
                } catch { Write-Step ("Aero Lite (vecchia versione): NON ripristinato {0}: {1}" -f $t.Name, $_.Exception.Message) }
            }
            Remove-Item -LiteralPath $stateFile -Force
            $dir = Split-Path $stateFile
            if (-not (Get-ChildItem -LiteralPath $dir -Force -ErrorAction SilentlyContinue)) { Remove-Item -LiteralPath $dir -Force -ErrorAction SilentlyContinue }
        } catch { Write-Step ("Aero Lite (vecchia versione): backup illeggibile, lasciato al suo posto: {0}" -f $_.Exception.Message) }
    }
    foreach ($n in 'AeroLite', 'AeroTint', 'AeroAlpha') {
        if ($null -ne (Get-ItemProperty -LiteralPath $shellKey -Name $n -ErrorAction SilentlyContinue)) {
            Remove-ItemProperty -LiteralPath $shellKey -Name $n -Force -ErrorAction SilentlyContinue
            $found = $true
        }
    }
    if ($found) { Write-Step 'Aero Lite (vecchia versione): residui tolti' }
}
if ($AeroLiteLegacyOnly) {
    Undo-AeroLiteLegacy
    exit 0
}

Write-Step "== OGD Modern Retro Theme $version - rimozione di tutte le modifiche (utente: $env:USERNAME)"
[void](Invoke-Step 'Win10Style.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'style')))
[void](Invoke-Step 'ExplorerPatcherProfile.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'explorerpatcher')))
[void](Invoke-Step 'Install-FlatTheme.ps1' @('-Action', 'Remove', '-ReportPath', (Get-ReportFile 'theme')))
[void](Invoke-Step 'Win10Icons.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'icons')))
Undo-AeroLiteLegacy
[void](Invoke-Step 'ClassicMenu.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'menu')))
[void](Invoke-Step 'DriveBars.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'drivebars')))
[void](Invoke-Step 'OgdStart.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'start')))
[void](Invoke-Step 'WindhawkTheme.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'windhawk')))
if (Test-Path (Join-Path $env:ProgramData 'OGD\RetroShell\RecallWidgets\original-state.json')) { [void](Invoke-Step 'Remove-RecallWidgets.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'recallwidgets'))) }
[void](Invoke-Step 'Performance-Patch.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'performance')))
[void](Invoke-Step 'FlatLook.ps1' @('-Action', 'Rollback', '-ReportPath', (Get-ReportFile 'flat')))

# The Shell layer (C:\Windows\dxgi.dll): only if it is ours.
$dll = Join-Path $env:WINDIR 'dxgi.dll'
if ((Test-Path -LiteralPath $dll) -and ((Get-Item -LiteralPath $dll).VersionInfo.ProductName -eq 'OGD RetroShell')) {
    [void](Invoke-Step 'Shell-Patch.ps1' @('-Action', 'Configure', '-Profile', 'Windows11'))
    [void](Invoke-Step 'Shell-Patch.ps1' @('-Action', 'Uninstall', '-ReportPath', (Get-ReportFile 'shell')))
}

if ($IncludeDebloater) {
    $eng = Get-ChildItem -Path (Join-Path $here 'App') -Recurse -Filter 'OGD-RetroShell-Engine.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
    $dir = Join-Path $env:ProgramData 'OGD\RetroShell\Debloater'
    if ($eng -and (Test-Path $dir)) {
        foreach ($b in (Get-ChildItem -LiteralPath $dir -Filter 'backup-*.json' | Sort-Object Name -Descending)) {
            $o = & $eng.FullName ripristina --file $b.FullName 2>&1 | Out-String
            Add-Content -LiteralPath $LogPath -Value $o -Encoding UTF8
            $debloatCode = $LASTEXITCODE
            Write-Step ("Retro Debloater: ripristinato {0} (uscita {1})" -f $b.Name, $debloatCode)
            if ($debloatCode -ne 0) { $script:failed += 'Retro Debloater' }
        }
    } else { Write-Step 'Retro Debloater: nessun backup o motore non trovato' }
}

# The chosen theme (HKCU\Software\OGD\RetroShell\Skin), as the app button does.
Remove-Item -LiteralPath 'HKCU:\Software\OGD\RetroShell\Skin' -Recurse -Force -ErrorAction SilentlyContinue
Remove-ItemProperty -LiteralPath 'HKCU:\Software\OGD\RetroShell' -Name SlowPC -ErrorAction SilentlyContinue

# Never leave the user without a desktop: folder views and icon cache back, File Explorer restarted.
[void](Invoke-Step 'Explorer-Restart.ps1' @('-Action', 'Restart', '-RestoreViews', '-RebuildIconCache', '-ReportPath', (Get-ReportFile 'explorer')))
# 2.0.1.5: never a direct start here: the uninstaller runs as administrator.
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { [void](Invoke-Step 'Explorer-Restart.ps1' @('-Action', 'Start')) }
# Exit 3: something did not go back. The backups are still there and the uninstaller tells the user.
if ($script:failed.Count) { Write-Step ('== fine: NON completo: ' + (($script:failed | Select-Object -Unique) -join ', ')); exit 3 }
Write-Step '== fine: tutto ripristinato'
exit 0
