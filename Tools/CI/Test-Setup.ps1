# OGD RetroShell - CI: silent install of the setup, checks, silent uninstall (which runs Remove-All.ps1).
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Solo per GitHub Actions.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$out = Join-Path $root 'ci-out'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$fails = 0
function Check([string]$t, [bool]$ok, [string]$d = '') { if ($ok) { Write-Host "OK      $t $d" } else { Write-Host "::error::$t $d"; $script:fails++ } }
$setup = Get-ChildItem (Join-Path $root 'Installer\Output') -Filter 'OGD-Modern-Retro-Theme-Setup-*.exe' | Select-Object -First 1
Check 'Setup creato' ([bool]$setup) "($($setup.Name), $([Math]::Round($setup.Length / 1MB, 1)) MB)"
$app = Join-Path $env:ProgramFiles 'OGD PRODUCTIONS\OGD RetroShell'
$p = Start-Process $setup.FullName -ArgumentList @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/LANG=it', ('/LOG=' + (Join-Path $out 'setup.log'))) -Wait -PassThru
Check 'Installazione silenziosa' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"
foreach ($f in 'App\OGD-Modern-Retro-Theme.exe', 'LEGGIMI-PRIMA.txt', 'Remove-All.ps1', 'Win10Icons.ps1', 'App\OGD-Modern-Retro-Theme.exe', 'App\resources\engine\OGD-RetroShell-Engine.exe', 'Start\OGD-Start.exe', 'Assets\Win10Modern\Comandi\Start.ico', 'OGD-RetroShell.ico', 'LICENSE') {
    Check "Installato: $f" (Test-Path (Join-Path $app $f))
}
Check 'Nessun asset Microsoft nel setup pubblico' (-not (Test-Path (Join-Path $app 'Assets\Win10')))
$menu = Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\OGD Modern Retro Theme'
Check 'Collegamento nel menu Start' (Test-Path (Join-Path $menu 'OGD Modern Retro Theme.lnk'))
$lnkTarget = (New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $menu 'OGD Modern Retro Theme.lnk')).TargetPath
Check 'Il collegamento apre l app unica' ($lnkTarget -like '*\App\OGD-Modern-Retro-Theme.exe') "($lnkTarget)"
Check 'Nessun vecchio launcher installato' (-not (Test-Path (Join-Path $app 'OGD-RetroShell-Launcher.ps1')) -and -not (Test-Path (Join-Path $app 'AVVIA.cmd')))
# The installed engine finds the modules next to the app and reads the PC state.
$eng = Join-Path $app 'App\resources\engine\OGD-RetroShell-Engine.exe'
$sf = Join-Path $out 'setup-patch-stato.txt'
$pp = Start-Process -FilePath $eng -ArgumentList 'patch-stato' -RedirectStandardOutput $sf -NoNewWindow -Wait -PassThru
$st = (Get-Content $sf | Where-Object { $_ -like '{*' } | ForEach-Object { $_ | ConvertFrom-Json } | Where-Object type -eq 'stato' | Select-Object -Last 1).data
Check 'Motore installato: stato letto, nessun modulo mancante' ($st -and @($st.missing).Count -eq 0 -and $st.flat) "(moduli: $($st.modules))"

$un = Get-ChildItem 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall' | Where-Object { (Get-ItemProperty $_.PSPath).DisplayName -like 'OGD Modern Retro Theme*' } | Select-Object -First 1
Check 'Voce in App installate' ([bool]$un) "($((Get-ItemProperty $un.PSPath).DisplayName))"

# 2.0.0.8: installing over an older version deletes its program files first; wallpapers stay.
$oldFiles = 'Modulo-Vecchio.ps1', 'App\vecchio.dll', 'Start\vecchio.dll', 'Shell\vecchio.dll', 'Assets\Win10Modern\vecchio.ico'
$keepFiles = 'Assets\OGD-Wallpapers-4K\mio-sfondo.jpg', 'Reports\mio-report.json'
$oldMenu = Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\OGD RetroShell'   # the app's name up to 2.0.0.5
New-Item -ItemType File -Path (Join-Path $oldMenu 'OGD RetroShell.lnk') -Force | Out-Null
foreach ($f in $oldFiles + $keepFiles) { New-Item -ItemType File -Path (Join-Path $app $f) -Force | Out-Null }
$p = Start-Process $setup.FullName -ArgumentList @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/LANG=it', ('/LOG=' + (Join-Path $out 'setup-update.log'))) -Wait -PassThru
Check 'Aggiornamento sopra una versione vecchia' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"
foreach ($f in $oldFiles) { Check "Aggiornamento: tolto $f" (-not (Test-Path (Join-Path $app $f))) }
Check 'Aggiornamento: tolti i collegamenti col vecchio nome' (-not (Test-Path $oldMenu))
foreach ($f in $keepFiles) { Check "Aggiornamento: tenuto $f" (Test-Path (Join-Path $app $f)) }
foreach ($f in 'App\OGD-Modern-Retro-Theme.exe', 'Win10Icons.ps1', 'unins000.exe') { Check "Aggiornamento: presente $f" (Test-Path (Join-Path $app $f)) }

# Apply something real with the installed modules, so the uninstall has something to undo.
$adv = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'
& (Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe') -NoProfile -ExecutionPolicy Bypass -File (Join-Path $app 'Win10Icons.ps1') -Action Apply -Scope User -SystemWide -NoGuardian -ReportPath (Join-Path $out 'setup-icons.json') | Out-Null
$homeKey = 'HKCU:\Software\Classes\CLSID\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}\DefaultIcon'
Check 'Icone applicate dalla copia installata' ([string](Get-ItemProperty $homeKey -ErrorAction SilentlyContinue).'(default)' -like '*OGD\RetroShell\Icons*')

# Silent uninstall: runs Remove-All.ps1 (RetroShell changes undone), removes files and shortcuts.
$unexe = ((Get-ItemProperty $un.PSPath).UninstallString).Trim('"')
$p = Start-Process $unexe -ArgumentList @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART') -Wait -PassThru
Start-Sleep -Seconds 5
Check 'Disinstallazione silenziosa' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"
Check 'Disinstallazione: modifiche annullate (icona Home originale)' (-not ([string](Get-ItemProperty $homeKey -ErrorAction SilentlyContinue).'(default)' -like '*OGD\RetroShell\Icons*'))
$log = Join-Path $env:ProgramData 'OGD\RetroShell\disinstallazione.log'
Check 'Disinstallazione: registro di Remove-All' (Test-Path $log)
Check 'Disinstallazione: Remove-All ha eseguito i ripristini' ((Test-Path $log) -and ((Get-Content $log -Raw) -match 'Win10Icons\.ps1 -Action Rollback[^:]*: uscita 0') -and ((Get-Content $log -Raw) -match 'FlatLook\.ps1 -Action Rollback[^:]*: uscita'))
if (Test-Path $log) { Get-Content $log -Tail 25 | Write-Host; Copy-Item $log $out }
Check 'Disinstallazione: cartella del programma tolta' (-not (Test-Path (Join-Path $app 'Win10Icons.ps1')) -and -not (Test-Path (Join-Path $app 'App\OGD-Modern-Retro-Theme.exe')))
Check 'Disinstallazione: collegamenti tolti' (-not (Test-Path (Join-Path $menu 'OGD Modern Retro Theme.lnk')))
Write-Host ("errori: {0}" -f $fails)
if ($fails) { exit 1 }
