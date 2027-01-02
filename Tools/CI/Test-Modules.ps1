# OGD RetroShell - CI: runs the modules for real on a throw-away GitHub Windows runner (administrator),
# Apply then Rollback, and checks the registry after each step. Never run this on a personal PC.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Solo per GitHub Actions: questo script cambia davvero le impostazioni di Windows.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$patch = Join-Path $root 'Patch'
$out = Join-Path $root 'ci-out'; New-Item -ItemType Directory -Path $out -Force | Out-Null
# 1.4.5.0: OGD_TEST_PS=7 runs every module (and the launcher self-test) with PowerShell 7, as the app does
# when PowerShell 7 is installed; otherwise Windows PowerShell 5.1.
$ps = if ($env:OGD_TEST_PS -eq '7') { (Get-Command pwsh.exe -ErrorAction Stop).Source } else { Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe' }
Write-Host "Moduli eseguiti con: $ps"
$results = New-Object System.Collections.ArrayList

function Run([string]$script, [string[]]$arguments = @(), [int]$timeoutSec = 180) {
    $name = [IO.Path]::GetFileNameWithoutExtension($script) + '-' + (($arguments | Where-Object { $_ -notmatch '[\\:]' }) -join '_') -replace '[^\w-]', ''
    $log = Join-Path $out ($name + '.log')
    $argLine = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + (Join-Path $patch $script) + '"')) + ($arguments | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } })
    $p = Start-Process -FilePath $ps -ArgumentList $argLine -PassThru -NoNewWindow -RedirectStandardOutput $log -RedirectStandardError ($log + '.err')
    $null = $p.Handle   # keeps the handle open: without it ExitCode stays empty after redirection
    if (-not $p.WaitForExit($timeoutSec * 1000)) { try { $p.Kill() } catch { }; return [pscustomobject]@{ Code = 'TIMEOUT'; Log = $log } }
    $p.WaitForExit()
    return [pscustomobject]@{ Code = $p.ExitCode; Log = $log }
}
function Check([string]$test, [bool]$ok, [string]$detail = '') {
    [void]$results.Add([pscustomobject]@{ Test = $test; Esito = $(if ($ok) { 'OK' } else { 'ERRORE' }); Dettaglio = $detail })
    if ($ok) { Write-Host "OK      $test $detail" } else { Write-Host "::error::$test $detail" }
}
function Code([string]$test, $r, [int[]]$allowed = @(0)) {
    $ok = ($r.Code -ne 'TIMEOUT') -and ($null -ne $r.Code) -and ("$($r.Code)" -ne '') -and ($allowed -contains [int]$r.Code)
    $detail = "(exit $($r.Code))"
    if (-not $ok -and (Test-Path ($r.Log + '.err'))) { $e = (Get-Content ($r.Log + '.err') -Raw); if ($e) { $detail += ' ' + $e.Trim().Substring(0, [Math]::Min(400, $e.Trim().Length)) } }
    Check $test $ok $detail
}
function Reg([string]$path, [string]$name) {
    if (-not (Test-Path -LiteralPath $path)) { return $null }
    $k = Get-Item -LiteralPath $path
    $n = if ($name -eq '(default)') { '' } else { $name }
    if ($k.GetValueNames() -contains $n) { return $k.GetValue($n, $null, 'DoNotExpandEnvironmentNames') }
    return $null
}
function Rep([string]$name) { Join-Path $out ($name + '.json') }
function JsonOk([string]$file) { try { $null = Get-Content -LiteralPath $file -Raw | ConvertFrom-Json; return $true } catch { return $false } }

Write-Host ("Windows {0}, PowerShell {1}, admin: {2}" -f [Environment]::OSVersion.Version, $PSVersionTable.PSVersion,
    ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator))

# --- Inspect of every module: read only, must always work -----------------------------------
foreach ($m in 'FlatLook', 'ClassicMenu', 'Win10Icons', 'Performance-Patch', 'Shell-Patch', 'Win10Style', 'Install-FlatTheme', 'Remove-RecallWidgets', 'UxTheme-Compat', 'OgdStart') {
    $r = Run "$m.ps1" @('-Action', 'Inspect', '-ReportPath', (Rep "inspect-$m"))
    Code "Inspect $m" $r
    Check "Inspect $m report JSON" (JsonOk (Rep "inspect-$m"))
}
$r = Run 'Explorer-Restart.ps1' @('-Action', 'Inspect', '-ReportPath', (Rep 'inspect-Explorer-Restart')); Code 'Inspect Explorer-Restart' $r
$r = Run 'Set-PowerShellPolicy.ps1' @('-Action', 'Inspect', '-ReportPath', (Rep 'inspect-policy')); Code 'Inspect Set-PowerShellPolicy' $r

# --- FlatLook: Apply Dark -> values -> Rollback -> originals -------------------------------
$pers = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
$adv = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'
$before = @{ T = (Reg $pers 'EnableTransparency'); A = (Reg $pers 'AppsUseLightTheme'); S = (Reg $adv 'ListviewShadow'); C = (Reg $adv 'UseCompactMode') }
$r = Run 'FlatLook.ps1' @('-Action', 'Apply', '-Mode', 'Dark', '-ReportPath', (Rep 'flat-apply')); Code 'FlatLook Apply Dark' $r
Check 'FlatLook trasparenze spente' ((Reg $pers 'EnableTransparency') -eq 0)
Check 'FlatLook app scure' ((Reg $pers 'AppsUseLightTheme') -eq 0)
Check 'FlatLook 3D minimo: Esplora file compatto' ((Reg $adv 'UseCompactMode') -eq 1)
$r = Run 'FlatLook.ps1' @('-Action', 'Rollback', '-ReportPath', (Rep 'flat-rollback')); Code 'FlatLook Rollback' $r
Check 'FlatLook ripristino trasparenze' ((Reg $pers 'EnableTransparency') -eq $before.T) "(prima $($before.T), ora $(Reg $pers 'EnableTransparency'))"
Check 'FlatLook ripristino modo app' ((Reg $pers 'AppsUseLightTheme') -eq $before.A) "(prima $($before.A), ora $(Reg $pers 'AppsUseLightTheme'))"
Check 'FlatLook ripristino ombra etichette' ((Reg $adv 'ListviewShadow') -eq $before.S) "(prima $($before.S), ora $(Reg $adv 'ListviewShadow'))"
Check 'FlatLook ripristino vista compatta' ((Reg $adv 'UseCompactMode') -eq $before.C) "(prima $($before.C), ora $(Reg $adv 'UseCompactMode'))"

# --- Classic menu ------------------------------------------------------------------------------
$inproc = 'HKCU:\Software\Classes\CLSID\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}\InprocServer32'
# Aero Lite (1.7.1.0-1.7.2.1) has been removed: the leftovers of a PC updated from those versions must go away.
# Simulates what AeroLite.ps1 Apply left (backup + values), then Remove-All.ps1 -AeroLiteLegacyOnly.
$shk = 'HKCU:\Software\OGD\RetroShell\Shell'
$aeroState = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\AeroLite\original-state.json'
$t0 = Reg $pers 'EnableTransparency'
$legacy = [ordered]@{ Version = '1.7.2.1 PRE-ALPHA'; EnableTransparency = [ordered]@{ Exists = ($null -ne $t0); Value = $t0 }
    AeroLite = [ordered]@{ Exists = $false; Value = $null }; AeroTint = [ordered]@{ Exists = $false; Value = $null }; AeroAlpha = [ordered]@{ Exists = $false; Value = $null }
    UseOLEDTaskbarTransparency = [ordered]@{ Exists = $false; Value = $null }; MachineSaved = $false }
New-Item -ItemType Directory -Path (Split-Path $aeroState) -Force | Out-Null
[IO.File]::WriteAllText($aeroState, ($legacy | ConvertTo-Json -Depth 4), (New-Object Text.UTF8Encoding($false)))
if (-not (Test-Path -LiteralPath $shk)) { New-Item -Path $shk -Force | Out-Null }
New-ItemProperty -LiteralPath $pers -Name EnableTransparency -Value 1 -PropertyType DWord -Force | Out-Null
foreach ($v in @(@('AeroLite', 1), @('AeroTint', 2), @('AeroAlpha', 64))) { New-ItemProperty -LiteralPath $shk -Name $v[0] -Value $v[1] -PropertyType DWord -Force | Out-Null }
$r = Run 'Remove-All.ps1' @('-AeroLiteLegacyOnly', '-LogPath', (Join-Path $out 'aero-legacy.log')); Code 'Aero Lite residui: Remove-All -AeroLiteLegacyOnly' $r
Check 'Aero Lite residui: trasparenze come prima' ((Reg $pers 'EnableTransparency') -eq $t0) "(prima $t0, ora $(Reg $pers 'EnableTransparency'))"
Check 'Aero Lite residui: valori DLL tolti' (($null -eq (Reg $shk 'AeroLite')) -and ($null -eq (Reg $shk 'AeroTint')) -and ($null -eq (Reg $shk 'AeroAlpha')))
Check 'Aero Lite residui: backup tolto' (-not (Test-Path -LiteralPath $aeroState))
$r = Run 'ClassicMenu.ps1' @('-Action', 'Apply', '-ReportPath', (Rep 'menu-apply')); Code 'ClassicMenu Apply' $r
Check 'Menu classico: chiave presente' (Test-Path -LiteralPath $inproc)
$r = Run 'ClassicMenu.ps1' @('-Action', 'Rollback', '-ReportPath', (Rep 'menu-rollback')); Code 'ClassicMenu Rollback' $r
Check 'Menu classico: chiave tolta' (-not (Test-Path -LiteralPath $inproc))

# --- Icons: user part, OGD icons only on request -------------------------------------------
$docs = 'HKCU:\Software\Classes\CLSID\{d3162b92-9365-467a-956b-92703aca08af}\DefaultIcon'
$thisPc = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\CLSID\{20D04FE0-3AEA-1069-A2D8-08002B30309D}\DefaultIcon'
$pcBefore = Reg $thisPc '(default)'
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-ReportPath', (Rep 'icons-apply-user')); Code 'Icone Apply (senza OGD)' $r
Check 'Icone: Documenti cambiata' ([string](Reg $docs '(default)') -like '*OGD\RetroShell\Icons\Documenti.ico*') "($(Reg $docs '(default)'))"
Check 'Icone: Questo PC NON cambiata senza spunta' ((Reg $thisPc '(default)') -eq $pcBefore) "($(Reg $thisPc '(default)'))"
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-IncludeOgdBranded', '-ReportPath', (Rep 'icons-apply-ogd')); Code 'Icone Apply (con OGD)' $r
Check 'Icone: Questo PC OGD con spunta' ([string](Reg $thisPc '(default)') -like '*Questo-PC.ico*') "($(Reg $thisPc '(default)'))"
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-ReportPath', (Rep 'icons-apply-user2')); Code 'Icone Apply di nuovo senza OGD' $r
Check 'Icone: Questo PC tornata originale togliendo la spunta' ((Reg $thisPc '(default)') -eq $pcBefore) "($(Reg $thisPc '(default)'))"
$r = Run 'Win10Icons.ps1' @('-Action', 'Rollback', '-Scope', 'User', '-ReportPath', (Rep 'icons-rollback-user')); Code 'Icone Rollback utente' $r
Check 'Icone: Documenti tornata predefinita' (-not (Reg $docs '(default)')) "($(Reg $docs '(default)'))"
Check 'Icone: Questo PC originale dopo Rollback' ((Reg $thisPc '(default)') -eq $pcBefore)

# --- Icons: a nested backup written by 1.3.6-1.3.9 must be repaired, not misread ---------------
$st = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\original-state.json'
$bad = '[[{"Path":"HKCU:\\Software\\Classes\\CLSID\\{d3162b92-9365-467a-956b-92703aca08af}\\DefaultIcon","Name":"(default)","KeyExisted":false,"Exists":false,"Value":null,"Kind":null}],{"Path":"HKCU:\\Software\\OgdCiTest","Name":"x","KeyExisted":false,"Exists":false,"Value":null,"Kind":null}]'
New-Item -ItemType Directory -Path (Split-Path $st) -Force | Out-Null; [IO.File]::WriteAllText($st, $bad)
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-ReportPath', (Rep 'icons-apply-nested')); Code 'Icone: Apply con backup annidato' $r
Check 'Icone: backup annidato riparato' ((Get-Content $st -Raw) -notmatch '^\s*\[\s*\[')
$r = Run 'Win10Icons.ps1' @('-Action', 'Rollback', '-Scope', 'User', '-ReportPath', (Rep 'icons-rollback-nested')); Code 'Icone: Rollback dopo backup annidato' $r
Check 'Icone: Documenti predefinita dopo riparazione' (-not (Reg $docs '(default)')) "($(Reg $docs '(default)'))"

# --- Icons: machine part (runner is administrator) -----------------------------------------
$shellIcons = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons'
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'Machine', '-ReportPath', (Rep 'icons-apply-machine')); Code 'Icone Apply macchina' $r
Check 'Icone: cartella (Shell Icons 3)' ([string](Reg $shellIcons '3') -like '*Cartella.ico*') "($(Reg $shellIcons '3'))"
Check 'Icone: cartella aperta (Shell Icons 4)' ([string](Reg $shellIcons '4') -like '*Cartella-aperta.ico*')
Check 'Icone: freccia collegamenti NON cambiata senza "tutto il sistema"' (-not (Reg $shellIcons '29'))
$r = Run 'Win10Icons.ps1' @('-Action', 'Rollback', '-Scope', 'Machine', '-ReportPath', (Rep 'icons-rollback-machine')); Code 'Icone Rollback macchina' $r
Check 'Icone: Shell Icons ripristinate' (-not (Reg $shellIcons '3'))

# --- Icons 22/12/2026: a half-done restore (backup archived, our icons still there) is recovered -----------
foreach ($c in @(@{ S = 'User'; F = $st; K = $docs; N = '(default)' }, @{ S = 'Machine'; F = (Join-Path $env:ProgramData 'OGD\RetroShell\Icons\original-state-machine.json'); K = $shellIcons; N = '3' })) {
    foreach ($next in 'Rollback', 'Apply') {
        $r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', $c.S, '-NoGuardian', '-ReportPath', (Rep 'icons-half-apply')); Code "Icone a meta ($($c.S), $next): Apply" $r
        Move-Item -LiteralPath $c.F -Destination (Join-Path (Split-Path $c.F) 'original-state.restored-29991231-235959.json') -Force
        $r = Run 'Win10Icons.ps1' @('-Action', $next, '-Scope', $c.S, '-NoGuardian', '-ReportPath', (Rep "icons-half-$($c.S)-$next")); Code "Icone a meta ($($c.S)): $next" $r
        if ($next -eq 'Apply') {
            Check "Icone a meta ($($c.S)): le icone OGD non diventano gli originali" ((Test-Path $c.F) -and (Get-Content $c.F -Raw) -notmatch 'RetroShell')
            $r = Run 'Win10Icons.ps1' @('-Action', 'Rollback', '-Scope', $c.S, '-ReportPath', (Rep 'icons-half-back')); Code "Icone a meta ($($c.S)): Rollback finale" $r
        }
        Check "Icone a meta ($($c.S), $next): originale tornato" (-not (Reg $c.K $c.N)) "($(Reg $c.K $c.N))"
        Remove-Item -LiteralPath (Join-Path (Split-Path $c.F) 'original-state.restored-29991231-235959.json') -Force -ErrorAction SilentlyContinue
    }
}
# The Apply of an older version after such a restore: our icon saved as the original. Rollback must not trust it.
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-NoGuardian', '-ReportPath', (Rep 'icons-dirty-apply')); Code 'Icone, backup sporco: Apply' $r
$dirty = @(Get-Content $st -Raw | ConvertFrom-Json | ForEach-Object { $_ }); foreach ($o in $dirty) { if ($o.Path -eq $docs) { $o.Exists = $true; $o.Kind = 'String'; $o.Value = [string](Reg $docs '(default)') } }
[IO.File]::WriteAllText($st, (ConvertTo-Json -InputObject $dirty -Depth 4))
$r = Run 'Win10Icons.ps1' @('-Action', 'Rollback', '-Scope', 'User', '-ReportPath', (Rep 'icons-dirty-rollback')); Code 'Icone, backup sporco: Rollback' $r
Check 'Icone, backup sporco: Documenti tornata predefinita' (-not (Reg $docs '(default)')) "($(Reg $docs '(default)'))"
# --- A 32-bit PowerShell must refuse instead of pretending ----------------------------------
$ps32 = Join-Path $env:WINDIR 'SysWOW64\WindowsPowerShell\v1.0\powershell.exe'
foreach ($m in 'Win10Icons', 'ClassicMenu', 'WindhawkTheme', 'Performance-Patch', 'Shell-Patch') {
    $p = Start-Process $ps32 -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + (Join-Path $patch "$m.ps1") + '"'), '-Action', 'Inspect') -Wait -PassThru -NoNewWindow -RedirectStandardError (Join-Path $out "$m-32.err") -RedirectStandardOutput (Join-Path $out "$m-32.log")
    Check "$m a 32 bit: si rifiuta" ($p.ExitCode -ne 0) "(exit $($p.ExitCode))"
}

# --- Icons 1.4.3.5: whole system + light style, then back -------------------------------------
$homeKey = 'HKCU:\Software\Classes\CLSID\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}\DefaultIcon'
$sysPanel = 'HKCU:\Software\Classes\CLSID\{BB06C0E4-D293-4f75-8A90-CB05B6477EEE}\DefaultIcon'
# Same rule as the module: the user's choice first, then the system default.
$txtProg = (Get-ItemProperty -LiteralPath 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.txt\UserChoice' -Name ProgId -ErrorAction SilentlyContinue).ProgId
if (-not $txtProg) { $txtProg = (Get-Item -LiteralPath 'Registry::HKEY_CLASSES_ROOT\.txt').GetValue('') }
$txtIcon = "HKCU:\Software\Classes\$txtProg\DefaultIcon"
$txtBefore = Reg $txtIcon '(default)'
# 22/12/2026: the icon sets of the themes. Aurora first, then Light below: this also tests the switch between sets.
$pcKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\CLSID\{20D04FE0-3AEA-1069-A2D8-08002B30309D}\DefaultIcon'
$guardThemes = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Guardiano\Assets\OGD-Icone-Temi'
foreach ($st in 'Metro', 'Aurora') {
    $r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-SystemWide', '-Style', $st, '-ReportPath', (Rep "icons-apply-$st")); Code "Icone Apply, set $st" $r
    foreach ($k in @(@{ N = 'Documenti'; K = $docs }, @{ N = 'Home'; K = $homeKey }, @{ N = 'Questo-PC'; K = $pcKey })) {
        $v = [string](Reg $k.K '(default)')
        Check "Icone $st`: $($k.N)" (($v -like "*\Icons\$st\$($k.N).ico*") -and (Test-Path ($v -replace ',\-?\d+$', ''))) "($v)"
    }
    Check "Icone $st`: scorta del guardiano solo di questo set" ((@(Get-ChildItem -LiteralPath $guardThemes -Directory).Name -join ',') -eq $st)
}
Remove-Item -LiteralPath (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Aurora\Home.ico') -Force
$p = Start-Process -FilePath $ps -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Guardiano\Win10Icons.ps1') + '"'), '-Action', 'Repair') -Wait -PassThru -WindowStyle Hidden
Check 'Icone Aurora: file sparito rimesso dal guardiano' (($p.ExitCode -eq 0) -and (Test-Path (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Aurora\Home.ico')))
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-SystemWide', '-Style', 'Light', '-ReportPath', (Rep 'icons-apply-all-light')); Code 'Icone Apply tutto il sistema, stile Light' $r
$userDrive = 'HKCU:\Software\Classes\Applications\Explorer.exe\Drives\' + $env:SystemDrive.TrimEnd(':') + '\DefaultIcon'
Check 'Icone: disco di sistema per utente (2.0.0.5)' (([string](Reg $userDrive '(default)') -like '*Disco-di-sistema.ico*') -or ([string](Reg $userDrive '(default)') -like '*\DriveBars\*')) "($(Reg $userDrive '(default)'))"
Check 'Icone: Home in versione light' ([string](Reg $homeKey '(default)') -like '*\Icons\Light\Home.ico*') "($(Reg $homeKey '(default)'))"
Check 'Icone: Sistema (Pannello) applicata' ([string](Reg $sysPanel '(default)') -like '*Sistema.ico*') "($(Reg $sysPanel '(default)'))"
Check 'Icone: Documenti resta moderna (nessuna versione light)' ([string](Reg $docs '(default)') -like '*\Icons\Documenti.ico*') "($(Reg $docs '(default)'))"
Check "Icone: tipo file .txt ($txtProg)" ([string](Reg $txtIcon '(default)') -like '*File-di-testo.ico*') "($(Reg $txtIcon '(default)'))"
Check 'Icone: tipi di file non scritti sotto CLSID' (-not (Test-Path ('HKCU:\Software\Classes\CLSID\' + $txtProg)))
# 27/12/2026: a type opened by another program (WinRAR, WinMerge...) keeps the icon of that program.
# Four made-up types: icon of the program, no icon but command of a program, icon of Windows, and one covered by us up to 2.0.1.10.
$tipi = @(
    @{ Ext = '.7z'; Prog = 'OgdProva.Archivio'; Icon = 'C:\Program Files\OgdProva\Prova.exe,0'; Cmd = '"C:\Program Files\OgdProva\Prova.exe" "%1"'; Ours = $false }
    @{ Ext = '.conf'; Prog = 'OgdProva.Comando'; Icon = ''; Cmd = '"C:\Program Files\OgdProva\Prova.exe" "%1"'; Ours = $false }
    @{ Ext = '.toml'; Prog = 'OgdProva.Windows'; Icon = '%SystemRoot%\system32\imageres.dll,-102'; Cmd = '%SystemRoot%\system32\NOTEPAD.EXE %1'; Ours = $true }
    # 2.0.1.13: files of other programs inside the Windows folder (Python puts py.exe there, the installers their icons).
    @{ Ext = '.yaml'; Prog = 'OgdProva.InWindows'; Icon = "$env:windir\OgdProva.exe,1"; Cmd = ('"' + $env:windir + '\OgdProva.exe" "%1"'); Ours = $false }
    @{ Ext = '.yml'; Prog = 'OgdProva.Installer'; Icon = "$env:windir\Installer\{11111111-2222-3333-4444-555555555555}\icona.exe,0"; Cmd = '%SystemRoot%\system32\NOTEPAD.EXE %1'; Ours = $false }
    @{ Ext = '.cfg'; Prog = 'OgdProva.Nome'; Icon = 'shell32.dll,-152'; Cmd = 'notepad.exe %1'; Ours = $true }
)
$altrui = (Get-Command git.exe -ErrorAction SilentlyContinue | Select-Object -First 1).Source
if ($altrui) { Copy-Item -LiteralPath $altrui -Destination "$env:windir\OgdProva.exe" -Force }
$ditta = [string](Get-Item -LiteralPath "$env:windir\OgdProva.exe" -ErrorAction SilentlyContinue).VersionInfo.CompanyName
Check 'Icone: programma di prova non Microsoft nella cartella di Windows' ($ditta -and $ditta -notmatch 'Microsoft') "($ditta)"
foreach ($t in $tipi) {
    New-Item -Path "HKLM:\SOFTWARE\Classes\$($t.Prog)\shell\open\command" -Force -Value $t.Cmd | Out-Null
    if ($t.Icon) { New-Item -Path "HKLM:\SOFTWARE\Classes\$($t.Prog)\DefaultIcon" -Force -Value $t.Icon | Out-Null }
    New-Item -Path "HKCU:\Software\Classes\$($t.Ext)" -Force -Value $t.Prog | Out-Null
    Remove-Item -LiteralPath "HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\$($t.Ext)\UserChoice" -Force -ErrorAction SilentlyContinue
}
# What 2.0.1.10 left behind: our icon on the archive type, with the original (none) in the backup.
$rarKey = 'HKCU:\Software\Classes\OgdProva.Archivio\DefaultIcon'
$stFile = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\original-state.json'
function Cover-Archive {
    New-Item -Path $rarKey -Force -Value ((Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Archivio.ico') + ',0') | Out-Null
    $st = @(Get-Content -LiteralPath $stFile -Raw | ConvertFrom-Json | ForEach-Object { $_ }) + [pscustomobject]@{ Path = $rarKey; Name = '(default)'; KeyExisted = $false; Exists = $false; Value = $null; Kind = $null }
    [IO.File]::WriteAllText($stFile, (ConvertTo-Json -InputObject $st -Depth 4), (New-Object Text.UTF8Encoding($false)))
}
Cover-Archive
$p = Start-Process -FilePath $ps -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Guardiano\Win10Icons.ps1') + '"'), '-Action', 'Repair') -Wait -PassThru -WindowStyle Hidden
Check 'Icone: archivio di un programma, coperto dalla 2.0.1.10: il guardiano rimette la sua icona' (($p.ExitCode -eq 0) -and -not (Reg $rarKey '(default)')) "($(Reg $rarKey '(default)'))"
Cover-Archive
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-SystemWide', '-Style', 'Light', '-ReportPath', (Rep 'icons-apply-programmi')); Code 'Icone Apply con tipi di altri programmi' $r
foreach ($t in $tipi) {
    $v = [string](Reg "HKCU:\Software\Classes\$($t.Prog)\DefaultIcon" '(default)')
    Check "Icone: tipo $($t.Ext) ($($t.Prog)), icona nostra: $($t.Ours)" (($v -like '*\OGD\RetroShell\Icons\*') -eq $t.Ours) "($v)"
}
Check 'Icone: .zip di Windows resta con la nostra icona' ([string](Reg 'HKCU:\Software\Classes\CompressedFolder\DefaultIcon' '(default)') -like '*Archivio-ZIP.ico*') "($(Reg 'HKCU:\Software\Classes\CompressedFolder\DefaultIcon' '(default)'))"
# 1.4.5.3: icon guardian - a lost icon comes back with -Action Repair (what the hourly task runs)
Check 'Icone: guardiano installato (attivita pianificata)' ([bool](Get-ScheduledTask -TaskName 'OGD RetroShell - Guardiano icone' -ErrorAction SilentlyContinue))
$hk = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey('Software\Classes\CLSID\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}\DefaultIcon', $true); if ($hk) { $hk.DeleteValue('', $false); $hk.Close() }
Check 'Icone: simulata la perdita dell''icona Home' (-not (Reg $homeKey '(default)'))
$guardScript = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Guardiano\Win10Icons.ps1'
# 2.0.1.11: nothing changed -> the check ends at once. Every hour; with "PC legacy" only at sign-in.
function Every { @((Get-ScheduledTask -TaskName 'OGD RetroShell - Guardiano icone').Triggers | ForEach-Object { $_.Repetition.Interval } | Where-Object { $_ }) -join ',' }
function Guard([string]$file, [string]$name) {
    $sw = [Diagnostics.Stopwatch]::StartNew()
    & $ps -NoProfile -ExecutionPolicy Bypass -File $file -Action Repair -ReportPath (Rep $name) | Out-Null
    $j = Get-Content (Rep $name) -Raw | ConvertFrom-Json; Write-Host "$name`: $([Math]::Round($sw.Elapsed.TotalSeconds, 1)) s, rapido: $($j.Quick)"; $j
}
Check 'Guardiano: ogni 60 minuti' ((Every) -eq 'PT60M' -or (Every) -eq 'PT1H') "($(Every))"
$null = Guard $guardScript 'guardia-1'
Check 'Guardiano: controllo rapido se niente e cambiato' ((Guard $guardScript 'guardia-2').Quick -eq $true)
$pkg = Join-Path $patch 'Win10Icons.ps1'
$null = Guard $pkg 'guardia-app-1'
Check 'Guardiano: rapido anche all apertura dell app' ((Guard $pkg 'guardia-app-2').Quick -eq $true)
$wasHome = Reg $homeKey '(default)'
$hk = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($homeKey.Substring(6), $true); $hk.DeleteValue(''); $hk.Close()
$g = Guard $guardScript 'guardia-3'
Check 'Guardiano: icona tolta, rimessa' (-not $g.Quick -and (Reg $homeKey '(default)') -eq $wasHome)
$skin = 'HKCU:\Software\OGD\RetroShell'; if (-not (Test-Path $skin)) { New-Item $skin -Force | Out-Null }
Set-ItemProperty $skin -Name SlowPC -Value 1 -Type DWord; $null = Guard $pkg 'guardia-lento'
Check 'PC legacy: guardiano solo all accesso' (-not (Every)) "($(Every))"
Remove-ItemProperty $skin -Name SlowPC; $null = Guard $pkg 'guardia-normale'
Check 'PC legacy spento: di nuovo ogni ora' ([bool](Every)) "($(Every))"
Check 'Icone: copia del modulo per il guardiano' (Test-Path $guardScript)
$p = Start-Process -FilePath $ps -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $guardScript + '"'), '-Action', 'Repair', '-ReportPath', ('"' + (Rep 'icons-repair') + '"')) -Wait -PassThru -WindowStyle Hidden
Check 'Icone: Repair eseguito' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"
Check 'Icone: Home rimessa dal guardiano (stile Light)' ([string](Reg $homeKey '(default)') -like '*\Icons\Light\Home.ico*') "($(Reg $homeKey '(default)'))"
Check 'Icone: riparazione registrata nel log' ((Get-Content (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\riparazioni.log') -Raw -ErrorAction SilentlyContinue) -match 'riparata: Home')
# 1.4.5.3: an icon file that disappeared must not leave a blank icon: Repair puts the Windows one back
$sysPanelVal = [string](Reg $sysPanel '(default)')
$sysFile = $sysPanelVal -replace ',\-?\d+$', ''
if ($sysFile -and (Test-Path $sysFile)) { Remove-Item -LiteralPath $sysFile -Force }
$p = Start-Process -FilePath $ps -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $guardScript + '"'), '-Action', 'Repair') -Wait -PassThru -WindowStyle Hidden
$sysNow = [string](Reg $sysPanel '(default)')
Check 'Icone: file dell''icona sparito -> nessuna icona rotta' ((-not $sysNow) -or (Test-Path ($sysNow -replace ',\-?\d+$', ''))) "(prima $sysPanelVal, ora $sysNow)"
# 1.5.0.1: the guardian keeps a spare copy of the pack, so OUR icon comes back (not the Windows one)
Check 'Icone: scorta delle icone per il guardiano' (Test-Path (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\Guardiano\Assets\Win10Modern'))
Check 'Icone: file sparito ricopiato, icona RetroShell rimessa' (($sysNow -eq $sysPanelVal) -and (Test-Path $sysFile)) "(prima $sysPanelVal, ora $sysNow)"
# every .ico of the user part deleted (folder cleaned): all copied back
$icoDir = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons'
Get-ChildItem -LiteralPath $icoDir -Filter *.ico -File | Remove-Item -Force
Get-ChildItem -LiteralPath (Join-Path $icoDir 'Light') -Filter *.ico -File -ErrorAction SilentlyContinue | Remove-Item -Force
$p = Start-Process -FilePath $ps -ArgumentList @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $guardScript + '"'), '-Action', 'Repair') -Wait -PassThru -WindowStyle Hidden
$state = Get-Content -LiteralPath (Join-Path $icoDir 'original-state.json') -Raw | ConvertFrom-Json
$used = @($state | ForEach-Object { [string](Reg $_.Path $_.Name) } | Where-Object { $_ -like "$icoDir*" })
$missing = @($used | Where-Object { -not (Test-Path ($_ -replace ',\-?\d+$', '')) })
Check 'Icone: tutte le icone cancellate -> ricopiate dal guardiano' ($used.Count -gt 0 -and $missing.Count -eq 0) "(in uso $($used.Count), mancanti $($missing.Count): $($missing -join '; '))"
Check 'Icone: Home ancora valida dopo la pulizia' (Test-Path (([string](Reg $homeKey '(default)')) -replace ',\-?\d+$', '')) "($(Reg $homeKey '(default)'))"
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'User', '-ReportPath', (Rep 'icons-apply-base-again')); Code 'Icone Apply senza tutto il sistema' $r
Check 'Icone: Home ripristinata togliendo la spunta' (-not (Reg $homeKey '(default)')) "($(Reg $homeKey '(default)'))"
Check 'Icone: .txt ripristinato togliendo la spunta' ((Reg $txtIcon '(default)') -eq $txtBefore) "($(Reg $txtIcon '(default)'))"
Check 'Icone: Documenti tornata moderna' ([string](Reg $docs '(default)') -notlike '*\Light\*')
$r = Run 'Win10Icons.ps1' @('-Action', 'Rollback', '-Scope', 'User', '-ReportPath', (Rep 'icons-rollback-all')); Code 'Icone Rollback dopo tutto il sistema' $r
Check 'Icone: Sistema (Pannello) predefinita dopo Rollback' (-not (Reg $sysPanel '(default)'))
Check 'Icone: guardiano tolto con il ripristino' (-not (Get-ScheduledTask -TaskName 'OGD RetroShell - Guardiano icone' -ErrorAction SilentlyContinue))
$drive = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\DriveIcons\' + $env:SystemDrive.TrimEnd(':') + '\DefaultIcon'
$r = Run 'Win10Icons.ps1' @('-Action', 'Apply', '-Scope', 'Machine', '-SystemWide', '-ReportPath', (Rep 'icons-apply-machine-all')); Code 'Icone Apply macchina tutto il sistema' $r
Check 'Icone: freccia dei collegamenti (Shell Icons 29)' ([string](Reg $shellIcons '29') -like '*Freccia-collegamento.ico*') "($(Reg $shellIcons '29'))"
Check 'Icone: disco di sistema non piu per tutto il PC (2.0.0.5)' (-not (Reg $drive '(default)')) "($(Reg $drive '(default)'))"
Check 'Icone: Applicazione OGD non messa senza spunta' (-not (Reg $shellIcons '2'))
$r = Run 'Win10Icons.ps1' @('-Action', 'Rollback', '-Scope', 'Machine', '-ReportPath', (Rep 'icons-rollback-machine-all')); Code 'Icone Rollback macchina tutto il sistema' $r
Check 'Icone: freccia e disco ripristinati' ((-not (Reg $shellIcons '29')) -and (-not (Reg $drive '(default)')))

# --- Widgets / Recall (1.4.3.5): on the runner usually absent, must not fail -------------------
$r = Run 'Remove-RecallWidgets.ps1' @('-Action', 'Apply', '-ReportPath', (Rep 'recallwidgets-apply')) 600; Code 'Widget/Recall Apply' $r @(0, 2)
Check 'Widget/Recall: backup salvato' (Test-Path (Join-Path $env:ProgramData 'OGD\RetroShell\RecallWidgets\original-state.json'))
$r = Run 'Remove-RecallWidgets.ps1' @('-Action', 'Rollback', '-ReportPath', (Rep 'recallwidgets-rollback')) 600; Code 'Widget/Recall Rollback' $r @(0, 2)
Check 'Widget/Recall: report valido' (JsonOk (Rep 'recallwidgets-rollback'))

# --- Themes ------------------------------------------------------------------------------
$themeDir = Join-Path $env:LOCALAPPDATA 'Microsoft\Windows\Themes\OGD RetroShell'
$r = Run 'Install-FlatTheme.ps1' @('-Action', 'Install', '-ReportPath', (Rep 'theme-install')); Code 'Temi Install' $r
$themes = @(Get-ChildItem -LiteralPath $themeDir -Filter *.theme -ErrorAction SilentlyContinue)
Check 'Temi: 8 file .theme' ($themes.Count -eq 8) "($($themes.Count))"
foreach ($t in $themes) {
    $txt = [IO.File]::ReadAllText($t.FullName)
    $wall = if ($txt -match '(?m)^Wallpaper=(.+)$') { $Matches[1].Trim() } else { '' }
    Check "Tema $($t.BaseName): sfondo esistente" ((Test-Path -LiteralPath ([Environment]::ExpandEnvironmentVariables($wall)))) "($wall)"
    Check "Tema $($t.BaseName): niente suoni/screensaver" ($txt -notmatch '\[Sounds\]' -and $txt -notmatch 'SCRNSAVE')
}
# 1.4.4.0: UltraUXThemePatcher compatibility - a third-party .msstyles is kept in the theme files.
$fakeDir = Join-Path $env:TEMP 'OGD-FakeStyle'; New-Item -ItemType Directory -Path $fakeDir -Force | Out-Null
$fake = Join-Path $fakeDir 'FakeThirdParty.msstyles'; [IO.File]::WriteAllBytes($fake, [byte[]](1, 2, 3))
$r = Run 'Install-FlatTheme.ps1' @('-Action', 'Install', '-StylePath', $fake, '-ReportPath', (Rep 'theme-install-3rd')); Code 'Temi Install con stile di terze parti' $r
$t3 = [IO.File]::ReadAllText((Get-ChildItem -LiteralPath $themeDir -Filter *.theme | Select-Object -First 1).FullName)
Check 'Temi: stile di terze parti mantenuto' ($t3 -match [regex]::Escape("Path=$fake")) "($(([regex]::Match($t3, '(?m)^Path=.*$')).Value))"
$r = Run 'Install-FlatTheme.ps1' @('-Action', 'Install', '-StylePath', $fake, '-VisualStyle', 'Windows', '-ReportPath', (Rep 'theme-install-win')); Code 'Temi Install stile Windows forzato' $r
$tw = [IO.File]::ReadAllText((Get-ChildItem -LiteralPath $themeDir -Filter *.theme | Select-Object -First 1).FullName)
Check 'Temi: -VisualStyle Windows usa aero.msstyles' ($tw -match '(?mi)^Path=%SystemRoot%\\resources\\themes\\Aero\\Aero\.msstyles')
Remove-Item -LiteralPath $fakeDir -Recurse -Force -ErrorAction SilentlyContinue
# 1.4.5.2: OGD Themes Pack
$r = Run 'Install-FlatTheme.ps1' @('-Action', 'Install', '-ThemesPack', '-ReportPath', (Rep 'theme-install-pack')); Code 'Temi Install con OGD Themes Pack' $r
Check 'OGD Themes Pack: 8 temi extra' (@(Get-ChildItem -LiteralPath $themeDir -Filter 'OGD Themes Pack - *.theme').Count -eq 8) "($(@(Get-ChildItem -LiteralPath $themeDir -Filter 'OGD Themes Pack - *.theme').Count))"
Check 'OGD Themes Pack: sfondo Prisma copiato' (Test-Path (Join-Path $themeDir 'Pack-OGD-Prisma-scuro.jpg'))
$r = Run 'UxTheme-Compat.ps1' @('-ReportPath', (Rep 'uxtheme')); Code 'UltraUXThemePatcher: controllo' $r
Check 'UltraUXThemePatcher: report valido' (JsonOk (Rep 'uxtheme'))
foreach ($w in 'Prisma', 'Metro', 'Aurora', 'Orizzonte') {
    $r = Run 'Install-FlatTheme.ps1' @('-Action', 'Install', '-Wallpaper', "Stile$w", '-ReportPath', (Rep "theme-install-$w")); Code "Temi Install, sfondo $w" $r
    foreach ($m in 'chiaro', 'scuro') {
        $tf = Join-Path $env:LOCALAPPDATA "Microsoft\Windows\Themes\OGD RetroShell\OGD Stile - $w $m.theme"
        $wf = if (Test-Path -LiteralPath $tf) { ((Get-Content -LiteralPath $tf) -match '^Wallpaper=')[0] -replace '^Wallpaper=', '' } else { '' }
        Check "Temi: $w $m con il suo sfondo" ($wf -like "*OGD-Stile-$w-$m.jpg" -and (Test-Path -LiteralPath $wf)) "($wf)"
    }
}
# 2.0.1.11: sounds turned off by the user stay off after the theme.
$snd = 'HKCU:\AppEvents\Schemes'; $ding = "$snd\Apps\.Default\.Default\.Current"
if (-not (Test-Path $ding)) { New-Item $ding -Force | Out-Null }
Set-Item -LiteralPath $snd -Value '.None'; Set-Item -LiteralPath $ding -Value ''
$r = Run 'Install-FlatTheme.ps1' @('-Action', 'Apply', '-Mode', 'Light', '-ReportPath', (Rep 'theme-apply-suoni')) 180; Code 'Temi Apply con i suoni spenti' $r @(0, 2); Write-Host (@($r.Out) -join ' ')
Check 'Temi: suoni di Windows ancora spenti' ((Get-Item $snd).GetValue('') -eq '.None' -and -not (Get-Item $ding).GetValue('')) "($((Get-Item $snd).GetValue('')) / $((Get-Item $ding).GetValue('')))"
# As if Windows had put its own back: only that is undone.
$src = Get-Content (Join-Path $patch 'Install-FlatTheme.ps1') -Raw
$fn = [regex]::Match($src, '(?s)function Get-Sounds.*?(?=function Invoke-Theme)').Value
& { function V($m) { Write-Host $m }; . ([scriptblock]::Create($fn)); $b = Get-Sounds; Set-Item -LiteralPath $snd -Value '.Default'; Set-Item -LiteralPath $ding -Value 'C:\Windows\media\ding.wav'; Restore-Sounds $b }
Check 'Temi: suoni riaccesi da Windows, rimessi spenti' ((Get-Item $snd).GetValue('') -eq '.None' -and -not (Get-Item $ding).GetValue(''))
$r = Run 'Install-FlatTheme.ps1' @('-Action', 'Remove', '-ReportPath', (Rep 'theme-remove')) 120; Code 'Temi Remove' $r @(0, 2)

# --- Explorer clean restart: views reset and restored ---------------------------------------
$bags = 'HKCU:\SOFTWARE\Classes\Local Settings\Software\Microsoft\Windows\Shell\Bags'
New-Item -Path "$bags\999\Shell" -Force | Out-Null; New-ItemProperty -LiteralPath "$bags\999\Shell" -Name 'OgdTest' -Value 1 -PropertyType DWord -Force | Out-Null
$r = Run 'Explorer-Restart.ps1' @('-Action', 'Restart', '-ResetViews', '-RebuildIconCache', '-ReportPath', (Rep 'explorer-reset')); Code 'Riavvio pulito con azzeramento viste' $r
Check 'Viste: FolderType NotSpecified' ((Reg "$bags\AllFolders\Shell" 'FolderType') -eq 'NotSpecified')
Check 'Viste: vista di prova cancellata' (-not (Test-Path -LiteralPath "$bags\999"))
Check 'Viste: backup presente' (Test-Path (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\FolderViews\original-state.json'))
$r = Run 'Explorer-Restart.ps1' @('-Action', 'Restart', '-RestoreViews', '-ReportPath', (Rep 'explorer-restore')); Code 'Riavvio pulito con ripristino viste' $r
Check 'Viste: vista di prova ripristinata' ((Reg "$bags\999\Shell" 'OgdTest') -eq 1)
Get-Process explorer -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue

# --- Performance, user part --------------------------------------------------------------------
$track = Reg $adv 'Start_TrackDocs'
$r = Run 'Performance-Patch.ps1' @('-Action', 'Apply', '-Scope', 'User', '-ReportPath', (Rep 'perf-apply')); Code 'Prestazioni Apply utente' $r @(0, 2)
Check 'Prestazioni: file recenti nello Start spenti' ((Reg $adv 'Start_TrackDocs') -eq 0)
# 2.0.1.13: the recent files are a choice, and the check reads it back.
function Recenti([string]$n) { [void](Run 'Performance-Patch.ps1' @('-Action', 'Inspect', '-ReportPath', (Rep $n))); Get-Content -LiteralPath (Rep $n) -Raw | ConvertFrom-Json }
$j = Recenti 'perf-recenti-no'
Check 'Prestazioni: recenti spenti, letti dal controllo' ($j.RecentFiles -eq $false)
$r = Run 'Performance-Patch.ps1' @('-Action', 'Apply', '-Scope', 'User', '-KeepRecent', '-ReportPath', (Rep 'perf-recenti')); Code 'Prestazioni Apply con file recenti' $r @(0, 2)
$j = Recenti 'perf-recenti-si'
Check 'Prestazioni: recenti tenuti' (((Reg $adv 'Start_TrackDocs') -eq 1) -and ($j.RecentFiles -eq $true) -and @($j.Items | Where-Object { $_.Setting -like '*Start_TrackDocs' -and $_.Ok }).Count -eq 1)
$r = Run 'Performance-Patch.ps1' @('-Action', 'Rollback', '-Scope', 'User', '-ReportPath', (Rep 'perf-rollback')); Code 'Prestazioni Rollback utente' $r @(0, 2)
Check 'Prestazioni: valore originale' ((Reg $adv 'Start_TrackDocs') -eq $track) "(prima $track, ora $(Reg $adv 'Start_TrackDocs'))"
# 1.4.4.0: new items and an OLD backup without them (backup completed with the real original value).
$ser = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Serialize'
New-Item -Path $ser -Force | Out-Null; New-ItemProperty -LiteralPath $ser -Name 'StartupDelayInMSec' -Value 77 -PropertyType DWord -Force | Out-Null
$r = Run 'Performance-Patch.ps1' @('-Action', 'Apply', '-Scope', 'User', '-ReportPath', (Rep 'perf-apply2')); Code 'Prestazioni Apply utente (1.4.4.0)' $r @(0, 2)
Check 'Prestazioni: avvio senza ritardo' ((Reg $ser 'StartupDelayInMSec') -eq 0)
$pf = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Performance\original-state.json'
$pj = Get-Content $pf -Raw | ConvertFrom-Json
$pj.Registry = @($pj.Registry | Where-Object { $_.Name -ne 'StartupDelayInMSec' })
[IO.File]::WriteAllText($pf, ($pj | ConvertTo-Json -Depth 6), (New-Object Text.UTF8Encoding($false)))
New-ItemProperty -LiteralPath $ser -Name 'StartupDelayInMSec' -Value 55 -PropertyType DWord -Force | Out-Null
$r = Run 'Performance-Patch.ps1' @('-Action', 'Apply', '-Scope', 'User', '-ReportPath', (Rep 'perf-apply3')); Code 'Prestazioni Apply con backup vecchio' $r @(0, 2)
$r = Run 'Performance-Patch.ps1' @('-Action', 'Rollback', '-Scope', 'User', '-ReportPath', (Rep 'perf-rollback2')); Code 'Prestazioni Rollback (backup completato)' $r @(0, 2)
Check 'Prestazioni: voce nuova ripristinata dal backup completato' ((Reg $ser 'StartupDelayInMSec') -eq 55) "($(Reg $ser 'StartupDelayInMSec'))"
Remove-ItemProperty -LiteralPath $ser -Name 'StartupDelayInMSec' -ErrorAction SilentlyContinue

# --- DLL settings (1.4.2): power-ups written only when asked, all reset by the Windows11 profile ---
$shellKey = 'HKCU:\Software\OGD\RetroShell\Shell'
$r = Run 'Shell-Patch.ps1' @('-Action', 'Configure', '-Profile', 'Flat', '-InstantWindows', '-FlatEverywhere', '-ReportPath', (Rep 'shell-configure')); Code 'DLL Configure con potenziamenti' $r
Check 'DLL: finestre istantanee = 1' ((Reg $shellKey 'InstantWindows') -eq 1)
Check 'DLL: piatto ovunque = 1' ((Reg $shellKey 'FlatEverywhere') -eq 1)
Check 'DLL: barra titolo accento = 0 (non chiesta)' ((Reg $shellKey 'AccentTitleBar') -eq 0)
$r = Run 'Shell-Patch.ps1' @('-Action', 'Configure', '-Profile', 'Windows11', '-ReportPath', (Rep 'shell-configure-off')); Code 'DLL Configure Windows11' $r
Check 'DLL: potenziamenti spenti dal profilo Windows11' ((Reg $shellKey 'InstantWindows') -eq 0 -and (Reg $shellKey 'FlatEverywhere') -eq 0 -and (Reg $shellKey 'Enabled') -eq 0)

# --- 1.7.0.0: the old PowerShell launcher (and Startup-UI.ps1) is gone: the Electron + C# app replaces it.
# Disclaimer texts are still read by the engine from the modules folder.
Check 'Liberatoria: testi presenti' ((Test-Path (Join-Path $patch 'LEGGIMI-PRIMA.txt')) -and (Test-Path (Join-Path $patch 'README-FIRST.txt')))
Check 'Vecchio launcher tolto' (-not (Test-Path (Join-Path $patch 'OGD-RetroShell-Launcher.ps1')) -and -not (Test-Path (Join-Path $patch 'AVVIA.cmd')))

# --- Compare with invalid values -----------------------------------------------------------
$mdir = Join-Path $out 'misure'; New-Item -ItemType Directory -Path $mdir -Force | Out-Null
$m = [ordered]@{ Label = 'prima'; OpenFolderMedianMs = 400; OpenDefaultMedianMs = 350; ShellVerbsMedianMs = 90; IdleCpuMs_dwm_20s = 500; IdleCpuMs_explorer_20s = -1; WindowsTestCpuMs_dwm = 2000; WindowsTestCpuMs_explorer = 18000; Memory = @{ dwm_WorkingSetMB = 130; explorer_WorkingSetMB = 1200; System_UsedMB = 18000; StartMenuHost_WorkingSetMB = 100; SearchHost_WorkingSetMB = 100; Widgets_WorkingSetMB = 0 }; ProcessCount = 300 }
$m | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $mdir 'misura-prima-1.json')
$m.Label = 'dopo'; $m.IdleCpuMs_explorer_20s = 700; $m | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $mdir 'misura-dopo-1.json')
$r = Run 'Compare-Measurements.ps1' @('-Folder', $mdir, '-Before', 'prima', '-After', 'dopo'); Code 'Confronto misure con valori non validi' $r

# --- Summary ----------------------------------------------------------------------------------
$results | Format-Table -AutoSize -Wrap | Out-String -Width 300 | Tee-Object -FilePath (Join-Path $out 'riepilogo.txt') | Write-Host
$failed = @($results | Where-Object Esito -ne 'OK').Count
Write-Host ("{0} prove, {1} errori" -f $results.Count, $failed)
if ($failed) { exit 1 }
