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
$app = Join-Path $env:ProgramFiles 'OGD PRODUCTIONS\OGD Modern Retro Theme'
$oldApp = Join-Path $env:ProgramFiles 'OGD PRODUCTIONS\OGD RetroShell'   # the folder up to 2.0.1.1
$p = Start-Process $setup.FullName -ArgumentList @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/LANG=it', ('/LOG=' + (Join-Path $out 'setup.log'))) -Wait -PassThru
Check 'Installazione silenziosa' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"
foreach ($f in 'App\OGD-Modern-Retro-Theme.exe', 'LEGGIMI-PRIMA.txt', 'Remove-All.ps1', 'Win10Icons.ps1', 'App\OGD-Modern-Retro-Theme.exe', 'App\resources\engine\OGD-RetroShell-Engine.exe', 'Start\OGD-Start.exe', 'Assets\Win10Modern\Comandi\Start.ico', 'OGD-RetroShell.ico', 'LICENSE') {
    Check "Installato: $f" (Test-Path (Join-Path $app $f))
}
Check 'Nessun asset Microsoft nel setup pubblico' (-not (Test-Path (Join-Path $app 'Assets\Win10')))
$menu = Join-Path $env:ProgramData 'Microsoft\Windows\Start Menu\Programs\OGD Modern Retro Theme'
# 22/12/2026: PowerShell 7 and Windhawk are requirements installed by the setup (winget), like .NET.
$whExe = Join-Path $env:ProgramFiles 'Windhawk\windhawk.exe'
$hasWinget = Test-Path (Join-Path $env:LOCALAPPDATA 'Microsoft\WindowsApps\winget.exe')
Write-Host "winget sul runner: $hasWinget; Windhawk: $(Test-Path $whExe)"
if ($hasWinget) { Check 'Requisiti: Windhawk installato dal setup' (Test-Path $whExe) }
Check 'Requisiti: PowerShell 7 presente' ((Test-Path (Join-Path $env:ProgramFiles 'PowerShell\7\pwsh.exe')) -or (Test-Path (Join-Path $env:LOCALAPPDATA 'Microsoft\WindowsApps\pwsh.exe')))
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

# 2.0.1.2: the program folder changes name. Twice: folder free (renamed) and a file in use (copied, then deleted).
$unKey = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\{6F0D6A52-3C1B-4E5A-9B7E-0D6E52A1C7F3}_is1'
$wall = 'Assets\OGD-Wallpapers-4K\' + (Get-ChildItem (Join-Path $app 'Assets\OGD-Wallpapers-4K') -Filter 'OGD-*.jpg' | Select-Object -First 1).Name
$themes = Join-Path $env:LOCALAPPDATA 'Microsoft\Windows\Themes\OGD RetroShell'; New-Item -ItemType Directory -Path $themes -Force | Out-Null
$theme = Join-Path $themes 'prova.theme'; $hist = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Wallpapers'
if (-not (Test-Path $hist)) { New-Item $hist -Force | Out-Null }
$other = 'C:\Windows\Web\Wallpaper\Windows\img0.jpg'
foreach ($case in 'libera', 'in uso') {
    Move-Item $app $oldApp
    Set-ItemProperty $unKey InstallLocation "$oldApp\"; Set-ItemProperty $unKey DisplayName 'OGD Modern Retro Theme 2.0.1.1 DEV'
    Set-ItemProperty 'HKCU:\Control Panel\Desktop' WallPaper (Join-Path $oldApp $wall)
    Set-ItemProperty $hist BackgroundHistoryPath0 (Join-Path $oldApp $wall).ToLower(); Set-ItemProperty $hist BackgroundHistoryPath1 $other
    [IO.File]::WriteAllText($theme, "[Control Panel\Desktop]`r`nWallpaper=$(Join-Path $oldApp $wall)`r`n", [Text.Encoding]::Unicode)
    foreach ($f in $oldFiles) { New-Item -ItemType File -Path (Join-Path $oldApp $f) -Force | Out-Null }
    $lock = if ($case -eq 'in uso') { [IO.File]::Open((Join-Path $oldApp $wall), 'Open', 'Read', 'ReadWrite') }
    # Explorer may still be writing its own list: the case starts only when the old wallpaper has stayed in it for 2 seconds.
    foreach ($try in 1..6) {
        Start-Sleep -Seconds 2; $h = Get-ItemProperty $hist
        if ($h.BackgroundHistoryPath0 -like "$oldApp*" -and $h.BackgroundHistoryPath1 -eq $other) { break }
        Write-Host "sfondi recenti riscritti da Esplora risorse, li rimetto ($try)"
        Set-ItemProperty $hist BackgroundHistoryPath0 (Join-Path $oldApp $wall).ToLower(); Set-ItemProperty $hist BackgroundHistoryPath1 $other
    }
    Write-Host "sfondi recenti prima del setup: $(@(0..4 | ForEach-Object { $h."BackgroundHistoryPath$_" }) -join ' | ')"
    $n = "cambio-$($case -replace ' ')"; $before = Get-Date
    $p = Start-Process $setup.FullName -ArgumentList @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/LANG=it', ('/LOG=' + (Join-Path $out "$n.log"))) -PassThru
    if ($lock) { while (-not $p.HasExited -and -not ((Test-Path (Join-Path $out "$n.log")) -and (Select-String -Path (Join-Path $out "$n.log") -SimpleMatch 'copio sfondi' -Quiet -ErrorAction SilentlyContinue)) -and ((Get-Date) - $before).TotalSeconds -lt 120) { Start-Sleep -Milliseconds 300 }; $lock.Close() }
    $p.WaitForExit()
    Get-Content (Join-Path $out "$n.log") | Where-Object { $_ -match 'Cartella|Move-Folder|Non copiato' } | Write-Host
    Check "Cartella $case`: installazione" ($p.ExitCode -eq 0)
    Check "Cartella $case`: quella vecchia non c'e piu" (-not (Test-Path $oldApp))
    foreach ($f in $oldFiles) { Check "Cartella $case`: tolto $f" (-not (Test-Path (Join-Path $app $f))) }
    foreach ($f in $keepFiles + $wall + 'App\OGD-Modern-Retro-Theme.exe' + 'unins000.exe') { Check "Cartella $case`: presente $f" (Test-Path (Join-Path $app $f)) }
    Check "Cartella $case`: sfondo in uso aggiornato" ((Get-ItemProperty 'HKCU:\Control Panel\Desktop').WallPaper -eq (Join-Path $app $wall)) "($((Get-ItemProperty 'HKCU:\Control Panel\Desktop').WallPaper))"
    Start-Sleep -Seconds 3   # Explorer could still rewrite the list
    $h = Get-ItemProperty $hist
    $hv = @(0..4 | ForEach-Object { $h."BackgroundHistoryPath$_" })
    Check "Cartella $case`: sfondi recenti aggiornati, gli altri intatti" (($hv -contains (Join-Path $app $wall)) -and ($hv -contains $other) -and -not ($hv -like "$oldApp*")) "($($hv -join ' | '))"
    Check "Cartella $case`: tema salvato aggiornato" ([IO.File]::ReadAllText($theme) -eq "[Control Panel\Desktop]`r`nWallpaper=$(Join-Path $app $wall)`r`n")
    Check "Cartella $case`: una sola voce in App installate, nella cartella nuova" ((Get-ItemProperty $unKey).InstallLocation.TrimEnd('\') -eq $app)
}
# 2.0.1.11: an OGD RetroShell still there BESIDE the new version, in both folders it ever had.
foreach ($old in $oldApp, (Join-Path $env:ProgramFiles 'OGD RetroShell')) {
    New-Item -ItemType Directory -Path (Join-Path $old 'Reports') -Force | Out-Null
    foreach ($f in 'Remove-All.ps1', 'unins000.exe', 'Reports\report-vecchio.json') { [IO.File]::WriteAllText((Join-Path $old $f), 'vecchio') }
    $p = Start-Process $setup.FullName -ArgumentList @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/LANG=it', ('/LOG=' + (Join-Path $out 'setup-accanto.log'))) -Wait -PassThru
    Check "RetroShell accanto alla versione nuova: tolto ($old)" ($p.ExitCode -eq 0 -and -not (Test-Path $old))
    Check 'RetroShell accanto: i suoi report sono tenuti' (Test-Path (Join-Path $app 'Reports\report-vecchio.json'))
    Check 'RetroShell accanto: la versione nuova e intera' ((Get-Item (Join-Path $app 'unins000.exe')).Length -gt 100KB -and (Get-Content (Join-Path $app 'Remove-All.ps1') -Raw) -ne 'vecchio')
    Remove-Item (Join-Path $app 'Reports\report-vecchio.json') -ErrorAction SilentlyContinue
}
Get-Content (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\cambio-cartella.log') | Write-Host
Remove-Item $theme

# Apply something real with the installed modules, so the uninstall has something to undo.
$adv = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'
& (Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe') -NoProfile -ExecutionPolicy Bypass -File (Join-Path $app 'Win10Icons.ps1') -Action Apply -Scope Both -SystemWide -NoGuardian -ReportPath (Join-Path $out 'setup-icons.json') | Out-Null
$homeKey = 'HKCU:\Software\Classes\CLSID\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}\DefaultIcon'
Check 'Icone applicate dalla copia installata' ([string](Get-ItemProperty $homeKey -ErrorAction SilentlyContinue).'(default)' -like '*OGD\RetroShell\Icons*')

$shellIcons = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons'
Check 'Icone di sistema applicate' ([string](Get-ItemProperty $shellIcons -ErrorAction SilentlyContinue).'3' -like '*OGD\RetroShell\Icons*')
$ps51 = Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'
& $ps51 -NoProfile -ExecutionPolicy Bypass -File (Join-Path $app 'ClassicMenu.ps1') -Action Apply -ReportPath (Join-Path $out 'setup-menu.json') | Out-Null
$modKey = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\local@ogd-completo'
$withMod = Test-Path $whExe
if ($withMod) {
    & $ps51 -NoProfile -ExecutionPolicy Bypass -File (Join-Path $app 'WindhawkTheme.ps1') -Action Install -ReportPath (Join-Path $out 'setup-windhawk.json') | Write-Host
    Check 'Mod installato in Windhawk' (Test-Path $modKey)
}

# Silent uninstall: runs Remove-All.ps1 (RetroShell changes undone), removes files and shortcuts.
$unexe = ((Get-ItemProperty $un.PSPath).UninstallString).Trim('"')
$p = Start-Process $unexe -ArgumentList @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART') -Wait -PassThru
Start-Sleep -Seconds 5
Check 'Disinstallazione silenziosa' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"
Check 'Disinstallazione: modifiche annullate (icona Home originale)' (-not ([string](Get-ItemProperty $homeKey -ErrorAction SilentlyContinue).'(default)' -like '*OGD\RetroShell\Icons*'))
$left = @(Get-ChildItem 'HKCU:\Software\Classes\CLSID' -ErrorAction SilentlyContinue | Where-Object { [string](Get-ItemProperty (Join-Path $_.PSPath 'DefaultIcon') -ErrorAction SilentlyContinue).'(default)' -like '*OGD\RetroShell*' })
Check 'Ripristino completo: nessuna icona OGD rimasta (utente)' ($left.Count -eq 0) "($($left.Count))"
$si = Get-Item $shellIcons -ErrorAction SilentlyContinue
Check 'Ripristino completo: nessuna icona OGD rimasta (sistema)' (-not $si -or -not ($si.GetValueNames() | Where-Object { [string]$si.GetValue($_) -like '*OGD\RetroShell*' }))
Check 'Ripristino completo: menu di Windows 11 tornato' (-not (Test-Path 'HKCU:\Software\Classes\CLSID\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}'))
if ($withMod) { Check 'Ripristino completo: mod tolto da Windhawk' (-not (Test-Path $modKey)) }
$log = Join-Path $env:ProgramData 'OGD\RetroShell\disinstallazione.log'
Check 'Disinstallazione: registro di Remove-All' (Test-Path $log)
Check 'Ripristino completo: nessun passo fallito' ((Test-Path $log) -and ((Get-Content $log -Raw) -match '== fine: tutto ripristinato'))
Check 'Disinstallazione: Remove-All ha eseguito i ripristini' ((Test-Path $log) -and ((Get-Content $log -Raw) -match 'Win10Icons\.ps1 -Action Rollback[^:]*: uscita 0') -and ((Get-Content $log -Raw) -match 'FlatLook\.ps1 -Action Rollback[^:]*: uscita'))
if (Test-Path $log) { Get-Content $log -Tail 25 | Write-Host; Copy-Item $log $out }
Check 'Disinstallazione: cartella del programma tolta' (-not (Test-Path (Join-Path $app 'Win10Icons.ps1')) -and -not (Test-Path (Join-Path $app 'App\OGD-Modern-Retro-Theme.exe')))
Check 'Disinstallazione: collegamenti tolti' (-not (Test-Path (Join-Path $menu 'OGD Modern Retro Theme.lnk')))
Write-Host ("errori: {0}" -f $fails)
if ($fails) { exit 1 }
