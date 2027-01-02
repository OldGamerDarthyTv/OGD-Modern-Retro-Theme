#requires -Version 5.1
# OGD RetroShell - "modernized Windows 10" icons (Assets\Win10Modern), applied only through documented,
# reversible registry overrides. No system file is modified.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   User part (no UAC)   desktop icons: This PC, user folder, Network, Recycle Bin empty/full
#                        (HKCU\...\Explorer\CLSID\{...}\DefaultIcon, the same place "Desktop icon settings" writes);
#                        special folders in This PC / navigation pane: Desktop, Documents, Downloads,
#                        Pictures, Music, Videos, OneDrive (HKCU\Software\Classes\CLSID\{...}\DefaultIcon).
#   Machine part (UAC)   generic folder and drive types: HKLM\...\Explorer\Shell Icons
#                        (3 folder, 7 removable drive, 8 local disk, 11 optical drive).
#   Icons are copied to %LOCALAPPDATA%\OGD\RetroShell\Icons (user) and %ProgramData%\OGD\RetroShell\Icons (machine).
#   -Action Inspect | Apply | Rollback   -Scope User | Machine | Both
#   -Style Modern | Light   1.4.3.5: Light = flat icons (Assets\Win10Light) where a light version exists, Modern elsewhere
#   -SystemWide             1.4.3.5: also file types (on the ProgID of each extension's default app), more Control
#                           Panel items, Home/Gallery/Libraries/Quick access/Recent, system drive, network drives,
#                           generic file, shortcut arrow. Without it, places set by an earlier run get the original back.
# Not covered (drawn by XAML or inside system files): notification area, Start, Settings, app icons.
[CmdletBinding()]
param(
    [ValidateSet('Inspect', 'Apply', 'Rollback', 'Repair')][string]$Action = 'Inspect',
    [switch]$NoGuardian,   # 1.4.5.3: do not install the icon guardian (scheduled task that repairs lost icons)
    [ValidateSet('User', 'Machine', 'Both')][string]$Scope = 'Both',
    [switch]$IncludeOgdBranded,
    [ValidateSet('Modern', 'Light', 'Prisma', 'Metro', 'Aurora', 'Orizzonte')][string]$Style = 'Modern',
    [switch]$SystemWide,
    [switch]$Elevated,
    [string]$DetailLog,
    [string]$ReportPath
)
$ErrorActionPreference = 'Stop'
# 22/12/2026: a 32-bit PowerShell sees another registry (WOW6432Node) and SysWOW64: it would undo nothing and say it did.
if ([Environment]::Is64BitOperatingSystem -and -not [Environment]::Is64BitProcess) { throw 'serve PowerShell a 64 bit (questo e a 32 bit): niente e stato toccato' }
$version = '2.0.1.13 DEV'
$src = Join-Path $PSScriptRoot 'Assets\Win10Modern'
$srcLight = Join-Path $PSScriptRoot 'Assets\Win10Light'
# 22/12/2026: the icon sets of the themes (Prisma, Metro, Aurora, Orizzonte), made by Tools\Crea-Icone-Temi.py.
$srcThemes = Join-Path $PSScriptRoot 'Assets\OGD-Icone-Temi'
# The folder with the chosen style's own icons ('' for Modern, which is the base of every style).
function Get-StyleSource { if ($Style -eq 'Light') { $srcLight } elseif ($Style -ne 'Modern') { Join-Path $srcThemes $Style } else { '' } }
# Packs to keep next to the guardian: source folder -> name under Assets.
function Get-SparePacks {
    @{ From = $src; To = 'Win10Modern' }
    @{ From = $srcLight; To = 'Win10Light' }
    if ($Style -notin @('Modern', 'Light')) { @{ From = (Join-Path $srcThemes $Style); To = "OGD-Icone-Temi\$Style" } }
}
$userDir = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons'
$machineDir = Join-Path $env:ProgramData 'OGD\RetroShell\Icons'
$userState = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Icons\original-state.json'
# 1.4.5.3: icon guardian. Store apps (Notepad, Photos, Media Player, PowerShell...) rewrite their registration when
# they update and drop our icon; a new default app has no icon either. A hidden per-user scheduled task (no UAC)
# runs "-Action Repair" at sign-in and every hour (2.0.1.11: with "PC legacy" only at sign-in): it puts back only what Windows removed, and logs it.
$guardDir = Join-Path $userDir 'Guardiano'
$guardConfig = Join-Path $userDir 'guardiano.json'
$guardLog = Join-Path $userDir 'riparazioni.log'
$guardTask = 'OGD RetroShell - Guardiano icone'
# 2.0.1.11: what the last check found right (values, icon files, default apps). While nothing of it changes, Repair ends at once:
# the whole check took 9-13 seconds on a slow PC, every 15 minutes and at every start of the app.
$guardSeen = Join-Path $userDir 'guardiano-visto.txt'
$slowPc = (Get-ItemProperty -LiteralPath 'HKCU:\Software\OGD\RetroShell' -Name SlowPC -ErrorAction SilentlyContinue).SlowPC -eq 1
$guardEvery = if ($slowPc) { 0 } else { 60 }   # minutes, 0 = only at sign-in
$machineState = Join-Path $env:ProgramData 'OGD\RetroShell\Icons\original-state-machine.json'
$script:itemErrors = @()
# 1.3.9: icons carrying the OGD mark. Installed ONLY with -IncludeOgdBranded (explicit tick in the launcher);
# without it those places keep (or get back) the Windows icon.
$ogdBranded = @('Cartelle\Applicazione.ico', 'Cartelle\Desktop.ico', 'Cartelle\OneDrive.ico', 'Comandi\Start.ico',
    'Comandi\Sicurezza-di-Windows.ico', 'Dispositivi\Questo-PC.ico', 'Dispositivi\Rete.ico')
$script:machineExit = 0
$script:applied = @()
$script:written = @()
$script:programs = @()

function V([string]$m) {
    $line = $(if ($Elevated) { '[Icone/admin] ' } else { '[Icone] ' }) + $m
    if ($DetailLog) { Add-Content -LiteralPath $DetailLog -Value $line -Encoding UTF8 } else { [Console]::Out.WriteLine($line) }
}

# ---------------- 2.0.1.11: quick check (plain registry and file reads: no modules, no compiler) ----------------
function Test-FromPackage { return (-not [string]::Equals($PSScriptRoot.TrimEnd('\'), $guardDir, [StringComparison]::OrdinalIgnoreCase)) }
function Get-PackageStamp { $f = New-Object IO.FileInfo $PSCommandPath; return ('{0}|{1}|{2}' -f $f.FullName, $f.Length, $f.LastWriteTimeUtc.Ticks) }
function Get-StateStamp { $f = New-Object IO.FileInfo $userState; if ($f.Exists) { return ('{0}|{1}' -f $f.Length, $f.LastWriteTimeUtc.Ticks) }; return '' }
function Get-RawProgId([string]$ext) {
    $k = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey("Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\$ext\UserChoice")
    if ($k) { try { $v = [string]$k.GetValue('ProgId') } finally { $k.Close() }; if ($v) { return $v } }
    $k = [Microsoft.Win32.Registry]::ClassesRoot.OpenSubKey($ext)
    if ($k) { try { return [string]$k.GetValue('') } finally { $k.Close() } }
    return ''
}
# Same version, same package, less than a day old, and every value, file and default app still as written there?
function Test-Seen {
    foreach ($f in $guardSeen, $userState, $guardConfig) { if (-not [IO.File]::Exists($f)) { return $false } }
    try {
        $lines = [IO.File]::ReadAllLines($guardSeen)
        $h = $lines[0] -split "`t"
        if ($h.Count -lt 5 -or $h[0] -ne $version -or $h[1] -ne [string]$guardEvery) { return $false }
        $hours = ([DateTime]::UtcNow - (New-Object DateTime ([long]$h[2]))).TotalHours
        if ($hours -lt 0 -or $hours -ge 24) { return $false }
        if ($h[4] -ne (Get-StateStamp)) { return $false }
        if ((Test-FromPackage) -and $h[3] -ne (Get-PackageStamp)) { return $false }
        $files = @{}
        for ($n = 1; $n -lt $lines.Count; $n++) {
            $p = $lines[$n] -split "`t"
            if ($p[0] -eq 'E') { if ((Get-RawProgId $p[1]) -ne $p[2]) { return $false }; continue }
            $k = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($p[1])
            if (-not $k) { return $false }
            try { $v = [string]$k.GetValue($p[2], $null, 'DoNotExpandEnvironmentNames') } finally { $k.Close() }
            # B = Recycle Bin: Windows itself swaps our full and empty icons there.
            if ($p[0] -eq 'B') { if (-not $v.StartsWith($userDir + '\', [StringComparison]::OrdinalIgnoreCase)) { return $false } }
            elseif ($v -ne $p[3]) { return $false }
            $file = $v -replace ',\-?\d+$', ''
            if (-not $files.ContainsKey($file)) { if (-not [IO.File]::Exists($file)) { return $false }; $files[$file] = $true }
        }
        return $true
    } catch { return $false }
}
# $items: Path, Name, Value (and Bin). The system drive is left out: the drive bars may take it over at any time.
function Write-Seen($items, [string]$package) {
    try {
        $out = New-Object System.Collections.Generic.List[string]
        $out.Add(($version, $guardEvery, [DateTime]::UtcNow.Ticks, $package, (Get-StateStamp)) -join "`t")
        foreach ($i in $items) {
            if ($i.DriveBars -or $i.Path -notlike 'HKCU:\*') { continue }
            $out.Add(($(if ($i.Bin) { 'B' } else { 'V' }), $i.Path.Substring(6), $(if ($i.Name -eq '(default)') { '' } else { $i.Name }), $i.Value) -join "`t")
        }
        if ($SystemWide) { foreach ($icon in $fileTypes.Keys) { foreach ($ext in ($fileTypes[$icon] -split ' ')) { $out.Add(('E', $ext, (Get-RawProgId $ext)) -join "`t") } } }
        [IO.File]::WriteAllLines($guardSeen, $out, (New-Object Text.UTF8Encoding($false)))
    } catch { V ('controllo rapido non preparato: ' + $_.Exception.Message) }
}
if ($Action -eq 'Repair' -and (Test-Seen)) {
    V 'tutte le icone sono al loro posto (controllo rapido)'
    $json = [ordered]@{ Version = $version; Action = $Action; Quick = $true; Repaired = @(); Refreshed = @(); UserApplied = $true } | ConvertTo-Json
    if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $json, (New-Object Text.UTF8Encoding($false))) }
    $json
    exit 0
}

$desk = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\CLSID'
$cls = 'HKCU:\Software\Classes\CLSID'
# Path, value name ('(default)' = default value), icon file under Assets\Win10Modern.
$userItems = @(
    @{ Path = "$desk\{20D04FE0-3AEA-1069-A2D8-08002B30309D}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Questo-PC.ico'; Why = 'Questo PC' }
    @{ Path = "$desk\{59031a47-3f72-44a7-89c5-5595fe6b30ee}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Profilo-utente.ico'; Why = 'Cartella utente' }
    @{ Path = "$desk\{F02C1A0D-BE21-4350-88B0-7367FC96EF3C}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Rete.ico'; Why = 'Rete' }
    @{ Path = "$desk\{645FF040-5081-101B-9F08-00AA002F954E}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Cestino-vuoto.ico'; Why = 'Cestino (attuale)'; Bin = $true }
    @{ Path = "$desk\{645FF040-5081-101B-9F08-00AA002F954E}\DefaultIcon"; Name = 'empty'; Icon = 'Dispositivi\Cestino-vuoto.ico'; Why = 'Cestino vuoto' }
    @{ Path = "$desk\{645FF040-5081-101B-9F08-00AA002F954E}\DefaultIcon"; Name = 'full'; Icon = 'Dispositivi\Cestino-pieno.ico'; Why = 'Cestino pieno' }
    @{ Path = "$cls\{B4BFCC3A-DB2C-424C-B029-7FE99A87C641}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Desktop.ico'; Why = 'Desktop (Questo PC)' }
    @{ Path = "$cls\{d3162b92-9365-467a-956b-92703aca08af}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Documenti.ico'; Why = 'Documenti' }
    @{ Path = "$cls\{088e3905-0323-4b02-9826-5d99428e115f}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Download.ico'; Why = 'Download' }
    @{ Path = "$cls\{24ad3ad4-a569-4530-98e1-ab02f9417aa8}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Immagini.ico'; Why = 'Immagini' }
    @{ Path = "$cls\{3dfdf296-dbec-4fb4-81d1-6a3438bcf4de}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Musica.ico'; Why = 'Musica' }
    @{ Path = "$cls\{f86fa3ab-70d2-4fc7-9c99-fcbf05467f3a}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Video.ico'; Why = 'Video' }
    @{ Path = "$cls\{018D5C66-4533-4307-9B53-224DE2ED1FE6}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\OneDrive.ico'; Why = 'OneDrive (riquadro di spostamento)' }
    # 1.3.6: Control Panel items (per-user override of the same CLSID DefaultIcon; the big category
    # pictures of the "Category" view are drawn inside Windows and stay as they are).
    @{ Path = "$cls\{26EE0668-A00A-44D7-9371-BEB064C98683}\DefaultIcon"; Name = '(default)'; Icon = 'Comandi\Pannello-di-controllo.ico'; Why = 'Pannello di controllo (categorie)' }
    @{ Path = "$cls\{21EC2020-3AEA-1069-A2DD-08002B30309D}\DefaultIcon"; Name = '(default)'; Icon = 'Comandi\Pannello-di-controllo.ico'; Why = 'Pannello di controllo (tutti gli elementi)' }
    @{ Path = "$cls\{5399E694-6CE5-4D6C-8FCE-1D8870FDCBA0}\DefaultIcon"; Name = '(default)'; Icon = 'Comandi\Pannello-di-controllo.ico'; Why = 'Pannello di controllo (desktop)' }
    @{ Path = "$cls\{A8A91A66-3A7D-4424-8D24-04E180695C7A}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Stampante.ico'; Why = 'Dispositivi e stampanti' }
    @{ Path = "$cls\{2227A280-3AEA-1069-A2DE-08002B30309D}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Stampante.ico'; Why = 'Stampanti' }
    @{ Path = "$cls\{8E908FC9-BECC-40f6-915B-F4CA0E70D03D}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Rete.ico'; Why = 'Centro connessioni di rete' }
    @{ Path = "$cls\{7007ACC7-3202-11D1-AAD2-00805FC1270E}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Ethernet.ico'; Why = 'Connessioni di rete' }
    @{ Path = "$cls\{6C8EEC18-8D75-41B2-A177-8831D59D2D50}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Mouse.ico'; Why = 'Mouse' }
    @{ Path = "$cls\{725BE8F7-668E-4C7B-8F90-46BDB0936430}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Tastiera.ico'; Why = 'Tastiera' }
    @{ Path = "$cls\{28803F59-3A75-4058-995F-4EE5503B023C}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Bluetooth.ico'; Why = 'Dispositivi Bluetooth' }
    @{ Path = "$cls\{F2DDFC82-8F12-4CDD-B7DC-D4FE1425AA4D}\DefaultIcon"; Name = '(default)'; Icon = 'Stati\Audio-alto.ico'; Why = 'Audio' }
    @{ Path = "$cls\{025A5937-A6BE-4686-A844-36FE4BEC8B6D}\DefaultIcon"; Name = '(default)'; Icon = 'Comandi\Alimentazione.ico'; Why = 'Opzioni risparmio energia' }
    @{ Path = "$cls\{7b81be6a-ce2b-4676-a29e-eb907a5126c5}\DefaultIcon"; Name = '(default)'; Icon = 'Cartelle\Applicazione.ico'; Why = 'Programmi e funzionalita' }
    @{ Path = "$cls\{6DFD7C5C-2451-11d3-A299-00C04F8EE28C}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Esplora-file.ico'; Why = 'Opzioni Esplora file' }
    @{ Path = "$cls\{4026492F-2F69-46B8-B9BF-5654FC07E423}\DefaultIcon"; Name = '(default)'; Icon = 'Comandi\Sicurezza-di-Windows.ico'; Why = 'Windows Defender Firewall' }
)
$shellIcons = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\Shell Icons'
$machineItems = @(
    @{ Path = $shellIcons; Name = '3'; Icon = 'Cartelle\Cartella.ico'; Why = 'Cartella (chiusa)' }
    @{ Path = $shellIcons; Name = '4'; Icon = 'Esplora-file\Cartella-aperta.ico'; Why = 'Cartella (aperta, riquadro di spostamento)' }
    @{ Path = $shellIcons; Name = '7'; Icon = 'Dispositivi\Chiavetta-USB.ico'; Why = 'Unita rimovibile' }
    @{ Path = $shellIcons; Name = '8'; Icon = 'Dispositivi\Disco-locale.ico'; Why = 'Disco locale' }
    @{ Path = $shellIcons; Name = '11'; Icon = 'Dispositivi\Unita-ottica.ico'; Why = 'Unita ottica' }
)

# ---------------------------------------------------------------------------
# 1.4.3.5: "whole system" items (only with -SystemWide). Each one goes to the place that really matches it.
# ---------------------------------------------------------------------------
$extUserItems = @(
    @{ Path = "$cls\{f874310e-b6b7-47dc-bc84-b9e6b38f5903}\DefaultIcon"; Name = '(default)'; Icon = 'Esplora-file\Home.ico'; Why = 'Home' }
    @{ Path = "$cls\{e88865ea-0e1c-4e20-9aa6-edcd0212c87c}\DefaultIcon"; Name = '(default)'; Icon = 'Esplora-file\Galleria.ico'; Why = 'Galleria' }
    @{ Path = "$cls\{031E4825-7B94-4dc3-B131-E946B44C8DD5}\DefaultIcon"; Name = '(default)'; Icon = 'Esplora-file\Raccolte.ico'; Why = 'Raccolte' }
    @{ Path = "$cls\{679f85cb-0220-4080-b29b-5540cc05aab6}\DefaultIcon"; Name = '(default)'; Icon = 'Esplora-file\Accesso-rapido.ico'; Why = 'Accesso rapido' }
    @{ Path = "$cls\{22877a6d-37a1-461a-91b0-dbda5aaebc99}\DefaultIcon"; Name = '(default)'; Icon = 'Esplora-file\Recenti.ico'; Why = 'Cartelle recenti' }
    @{ Path = "$cls\{4564b25e-30cd-4787-82ba-39e73a750b14}\DefaultIcon"; Name = '(default)'; Icon = 'Esplora-file\Recenti.ico'; Why = 'Elementi recenti' }
    @{ Path = "$cls\{D555645E-D4F8-4c29-A827-D93C859C4F2A}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Accessibilita.ico'; Why = 'Centro accessibilita' }
    @{ Path = "$cls\{62D8ED13-C9D0-4CE8-A914-47DD628FB1B0}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Area-geografica.ico'; Why = 'Area geografica' }
    @{ Path = "$cls\{BD84B380-8CA2-1069-AB1D-08000948F534}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Caratteri.ico'; Why = 'Caratteri' }
    @{ Path = "$cls\{F6B6E965-E9B2-444B-9286-10C9152EDBC5}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Cronologia-file.ico'; Why = 'Cronologia file' }
    @{ Path = "$cls\{E2E7934B-DCE5-43C4-9576-7FE4F75E7480}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Data-e-ora.ico'; Why = 'Data e ora' }
    @{ Path = "$cls\{1206F5F1-0569-412C-8FEC-3204630DFB70}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Gestione-credenziali.ico'; Why = 'Gestione credenziali' }
    @{ Path = "$cls\{74246bfc-4c96-11d0-abef-0020af6b0b7a}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Gestione-dispositivi.ico'; Why = 'Gestione dispositivi' }
    @{ Path = "$cls\{A3DD4F92-658A-410F-84FD-6FBBBEF2FFFE}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Opzioni-Internet.ico'; Why = 'Opzioni Internet' }
    @{ Path = "$cls\{17cd9488-1228-4b2f-88ce-4298e93e0966}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Programmi-predefiniti.ico'; Why = 'Programmi predefiniti' }
    @{ Path = "$cls\{9FE63AFD-59CF-4419-9775-ABCC3849F861}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Ripristino.ico'; Why = 'Ripristino' }
    @{ Path = "$cls\{BB06C0E4-D293-4f75-8A90-CB05B6477EEE}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Sistema.ico'; Why = 'Sistema' }
    @{ Path = "$cls\{D20EA4E1-3957-11d2-A40B-0C5020524153}\DefaultIcon"; Name = '(default)'; Icon = 'Pannello\Strumenti-di-Windows.ico'; Why = 'Strumenti di Windows' }
    @{ Path = "$cls\{ED834ED6-4B5A-4bfe-8F11-A626DCB6A921}\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Schermo.ico'; Why = 'Personalizzazione' }
)
$sysLetter = ($env:SystemDrive).TrimEnd(':', '\')
$extMachineItems = @(
    @{ Path = $shellIcons; Name = '0'; Icon = 'Cartelle\File-generico.ico'; Why = 'File senza programma associato' }
    @{ Path = $shellIcons; Name = '2'; Icon = 'Cartelle\Applicazione.ico'; Why = 'Programma senza icona propria' }
    @{ Path = $shellIcons; Name = '9'; Icon = 'Dispositivi\Unita-di-rete.ico'; Why = 'Unita di rete' }
    @{ Path = $shellIcons; Name = '10'; Icon = 'Dispositivi\Unita-di-rete-scollegata.ico'; Why = 'Unita di rete scollegata' }
    @{ Path = $shellIcons; Name = '29'; Icon = 'Esplora-file\Freccia-collegamento.ico'; Why = 'Freccia dei collegamenti' }
    # 2.0.0.5: no longer set here (Legacy = an earlier run's value is put back). For the whole PC this value wins
    # over the per-user one, so the drive space bars (DriveBars) could not draw on the system drive: big icon, no
    # bar (reported 22/12/2026). The system drive icon is now a per-user item, below.
    @{ Path = "HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Explorer\DriveIcons\$sysLetter\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Disco-di-sistema.ico'; Why = "Disco di sistema ($sysLetter`:)"; Legacy = $true }
)
# 2.0.0.5: the system drive icon, per user, in the same place DriveBars uses (it wins over the generic drive icons).
# When the drive bars hold it (their icon is drawn from this one), it is left to them.
$extUserItems += @(
    @{ Path = "HKCU:\Software\Classes\Applications\Explorer.exe\Drives\$sysLetter\DefaultIcon"; Name = '(default)'; Icon = 'Dispositivi\Disco-di-sistema.ico'; Why = "Disco di sistema ($sysLetter`:)"; DriveBars = $true }
)
$driveBarsDir = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\DriveBars'
function Test-DriveBarsValue($path, $name) {
    $v = [string](Get-RegValue $path $name).Value
    return [bool]($v -and $v.StartsWith($driveBarsDir + '\', [StringComparison]::OrdinalIgnoreCase))
}
# File types: extension -> icon. The icon goes on the ProgID that really opens the extension (the user's choice
# first, then the system default), as a per-user override; programs and shortcuts (exe, lnk, url...) are never touched.
# Order matters: when two extensions open with the same program, the first one decides its icon, so the most
# typical associations (.txt, .pdf, .zip) come first.
# 27/12/2026: only types opened by Windows itself. A type of another program (WinRAR, 7-Zip, Office...) keeps the icon of
# that program, so one can see who opens it: see Test-ProgramIcon.
$fileTypes = [ordered]@{
    'Cartelle\File-di-testo.ico' = '.txt'
    'Cartelle\PDF.ico' = '.pdf'
    'Cartelle\Archivio-ZIP.ico' = '.zip'
    'Tipi-di-file\Documento.ico' = '.doc .docx .odt .rtf'
    'Tipi-di-file\Foglio-di-calcolo.ico' = '.xls .xlsx .ods .csv'
    'Tipi-di-file\Presentazione.ico' = '.ppt .pptx .odp'
    'Tipi-di-file\Log.ico' = '.log'
    # .xml/.html usually open in the browser and .ts is also MPEG-TS video: left alone on purpose.
    'Tipi-di-file\Configurazione.ico' = '.ini .cfg .conf .json .yaml .yml .toml'
    'Tipi-di-file\Codice.ico' = '.c .cpp .h .hpp .cs .py .js .java .css'
    'Tipi-di-file\Script.ico' = '.bat .cmd .ps1 .psm1 .vbs .sh'
    'Tipi-di-file\File-di-registro.ico' = '.reg'
    'Tipi-di-file\File-di-sistema.ico' = '.sys .dll .drv .ocx'
    'Tipi-di-file\Installazione.ico' = '.msi .msp'
    'Tipi-di-file\Immagine-disco.ico' = '.iso .img .vhd .vhdx'
    'Tipi-di-file\Font.ico' = '.ttf .otf .ttc .fon'
    'Tipi-di-file\Immagine.ico' = '.png .jpg .jpeg .bmp .gif .webp .tif .tiff .ico'
    'Tipi-di-file\File-audio.ico' = '.mp3 .wav .flac .ogg .m4a .aac .wma .opus'
    'Tipi-di-file\File-video.ico' = '.mp4 .mkv .avi .mov .wmv .webm .m4v'
    'Tipi-di-file\Archivio.ico' = '.7z .rar .tar .gz .tgz .bz2 .xz .cab'
}
$neverTouch = @('exefile', 'lnkfile', 'piffile', 'comfile', 'scrfile', 'InternetShortcut', 'Folder', 'Directory', 'Drive', '*')
function Get-ProgId([string]$ext) {
    $uc = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\$ext\UserChoice"
    $p = (Get-ItemProperty -LiteralPath $uc -Name ProgId -ErrorAction SilentlyContinue).ProgId
    if (-not $p) { $k = Get-Item -LiteralPath "Registry::HKEY_CLASSES_ROOT\$ext" -ErrorAction SilentlyContinue; if ($k) { $p = [string]$k.GetValue('') } }
    if ($p -and $p -notmatch '[\*\?]' -and $neverTouch -notcontains $p) { return $p }
}
# Does this icon, command or package belong to Windows? $true, $false, or $null when there is nothing to judge.
function Test-WindowsOwned([string]$text) {
    $t = [Environment]::ExpandEnvironmentVariables($text).Trim()
    if (-not $t) { return $null }
    if ($t -match '^@\{([^_}?]+)') { return (Test-WindowsPackage $Matches[1]) }
    if ($t -match '^"?%1') { return $false }   # the file is its own icon (.ico, .cur)
    $t = $t.TrimStart('@')
    $file = if ($t -match '^"([^"]+)"') { $Matches[1] } elseif ($t -match '^(.+?\.(exe|dll|ico|icl|cpl|com|cmd|bat|msc|mun))(?=$|[\s,"])') { $Matches[1] } else { $t }
    if ($file -notmatch '[\\/]') {   # a bare name (shell32.dll): looked for where Windows keeps its files
        $bare = $file
        $file = @("$env:windir\System32\$bare", "$env:windir\$bare") | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
        if (-not $file) { return $true }
    }
    if ($file.StartsWith($env:windir + '\', [StringComparison]::OrdinalIgnoreCase)) {
        # 2.0.1.13: programs put files there too: Python its py.exe, the installers their icons in Windows\Installer.
        if ($file.StartsWith($env:windir + '\Installer\', [StringComparison]::OrdinalIgnoreCase)) { return $false }
        $maker = ''
        try { if (Test-Path -LiteralPath $file -PathType Leaf) { $maker = [string][Diagnostics.FileVersionInfo]::GetVersionInfo($file).CompanyName } } catch { }
        return [bool](-not $maker.Trim() -or $maker -match 'Microsoft')
    }
    return [bool]($file -match '\\Program Files( \(x86\))?\\(Windows NT|Windows Media Player|Windows Photo Viewer|Windows Mail)\\')
}
function Test-WindowsPackage([string]$name) { return [bool]($name -match '^(MicrosoftWindows\.|Microsoft\.(Windows|Paint|MSPaint|ScreenSketch|Zune|MediaPlayer))') }
# The icon the type has without us: the value of the user, the saved original, or the one for the whole PC.
function Get-TypeOwnIcon([string]$prog, $state) {
    $p = "HKCU:\Software\Classes\$prog\DefaultIcon"
    $v = [string](Get-RegValue $p '(default)').Value
    if ($v -and -not (Test-OurIcon $v)) { return $v }
    $o = $state | Where-Object { $_.Path -eq $p -and $_.Name -eq '(default)' } | Select-Object -First 1
    if ($o -and $o.Exists -and -not (Test-OurIcon $o.Value)) { return [string]$o.Value }
    return [string](Get-RegValue "HKLM:\SOFTWARE\Classes\$prog\DefaultIcon" '(default)').Value
}
# Opened by a program that is not part of Windows and shows its own icon? By its icon first; a type without one shows the
# logo of the program that opens it, so then the program decides.
function Test-ProgramIcon([string]$prog, $state) {
    $root = "Registry::HKEY_CLASSES_ROOT\$prog"
    $icon = Test-WindowsOwned (Get-TypeOwnIcon $prog $state)
    if ($null -ne $icon) { return (-not $icon) }
    $verb = ''; $k = Get-Item -LiteralPath "$root\shell" -ErrorAction SilentlyContinue
    if ($k) { $verb = ([string]$k.GetValue('') -split '[ ,]')[0] }
    foreach ($a in @($verb, 'open') | Where-Object { $_ }) {
        $k = Get-Item -LiteralPath "$root\shell\$a" -ErrorAction SilentlyContinue
        if ($k -and $k.GetValue('PackageId')) { return (-not (Test-WindowsPackage (([string]$k.GetValue('PackageId') -split '_')[0]))) }
        $c = Get-Item -LiteralPath "$root\shell\$a\command" -ErrorAction SilentlyContinue
        if ($c) { $own = Test-WindowsOwned ([string]$c.GetValue('')); if ($null -ne $own) { return (-not $own) } }
    }
    return $false
}
function Get-FileTypeItems {
    $seen = @{}; $state = @(Read-State $userState)
    foreach ($icon in $fileTypes.Keys) {
        foreach ($ext in ($fileTypes[$icon] -split ' ')) {
            $prog = Get-ProgId $ext
            if (-not $prog -or $seen.ContainsKey($prog.ToLowerInvariant())) { continue }
            $seen[$prog.ToLowerInvariant()] = $true
            @{ Path = "HKCU:\Software\Classes\$prog\DefaultIcon"; Name = '(default)'; Icon = $icon; Why = "Tipo file $ext ($prog)"; Ext = $true; Program = (Test-ProgramIcon $prog $state) }
        }
    }
}
foreach ($i in $extUserItems + $extMachineItems) { $i.Ext = $true }


function Get-RegValue($path, $name) {
    if (-not (Test-Path -LiteralPath $path)) { return [ordered]@{ KeyExisted = $false; Exists = $false; Value = $null; Kind = $null } }
    $k = Get-Item -LiteralPath $path
    $n = if ($name -eq '(default)') { '' } else { $name }
    if ($k.GetValueNames() -contains $n) {
        return [ordered]@{ KeyExisted = $true; Exists = $true; Value = $k.GetValue($n, $null, 'DoNotExpandEnvironmentNames'); Kind = [string]$k.GetValueKind($n) }
    }
    return [ordered]@{ KeyExisted = $true; Exists = $false; Value = $null; Kind = $null }
}
function Set-RegString($path, $name, $value) {
    if (-not (Test-Path -LiteralPath $path)) { New-Item -Path $path -Force | Out-Null }
    if ($name -eq '(default)') { Set-Item -LiteralPath $path -Value $value } else { New-ItemProperty -LiteralPath $path -Name $name -Value $value -PropertyType String -Force | Out-Null }
}
function Remove-RegValue($path, $name) {
    if (-not (Test-Path -LiteralPath $path)) { return }
    if ($name -ne '(default)') { Remove-ItemProperty -LiteralPath $path -Name $name -ErrorAction SilentlyContinue; return }
    # Remove-ItemProperty cannot delete a key's default value: go through the .NET registry API.
    $p = [string]$path
    $hive = if ($p -like 'HKCU:*') { [Microsoft.Win32.Registry]::CurrentUser } elseif ($p -like 'HKLM:*') { [Microsoft.Win32.Registry]::LocalMachine } else { $null }
    if (-not $hive) { return }
    $sub = $p.Substring(6).TrimStart('\')
    $k = $hive.OpenSubKey($sub, $true)
    if ($k) { try { $k.DeleteValue('', $false) } finally { $k.Close() } }
}
# Windows PowerShell 5.1 returns a JSON array from ConvertFrom-Json as ONE object: iterating it gave the whole
# list as a single entry (wrong values written on rollback), and 1.3.6-1.3.9 saved the backup nested
# ([[...], {...}]). This reads both the correct and the nested format, one entry per value, first one wins
# (the first one saved is the real original).
function Expand-StateItems($x) {
    if ($null -eq $x) { return }
    if ($x -is [System.Array]) { foreach ($e in $x) { Expand-StateItems $e } } else { $x }
}
function Read-State([string]$file) {
    if (-not (Test-Path -LiteralPath $file)) { return @() }
    $parsed = Get-Content -LiteralPath $file -Raw | ConvertFrom-Json
    $seen = @{}; $list = New-Object System.Collections.ArrayList
    foreach ($o in @(Expand-StateItems $parsed)) {
        if (-not $o.PSObject.Properties['Path']) { continue }
        $key = ([string]$o.Path + '|' + [string]$o.Name).ToLowerInvariant()
        if ($seen.ContainsKey($key)) { continue }
        $seen[$key] = $true; [void]$list.Add($o)
    }
    return $list.ToArray()   # enumerated on purpose: callers collect it with @()
}
function Write-State([string]$file, $items) {
    New-Item -ItemType Directory -Path (Split-Path $file) -Force | Out-Null
    $json = ConvertTo-Json -InputObject @($items) -Depth 4
    [IO.File]::WriteAllText($file, $json, (New-Object Text.UTF8Encoding($false)))
}
# 1.4.3.5: where an icon comes from and where it is copied. Light and theme styles: their own version when it
# exists, the modern one otherwise; their copies live in a sub-folder named like the style, so switching
# style always rewrites the registry value.
function Resolve-Icon([string]$rel, [string]$dir) {
    $leaf = Split-Path $rel -Leaf
    $own = Get-StyleSource
    if ($own) {
        $l = Join-Path $own $rel
        if (Test-Path -LiteralPath $l) { return @{ Src = $l; Dest = (Join-Path (Join-Path $dir $Style) $leaf) } }
    }
    @{ Src = (Join-Path $src $rel); Dest = (Join-Path $dir $leaf) }
}
function Copy-Icons($items, $dir) {
    New-Item -ItemType Directory -Path $dir -Force | Out-Null
    foreach ($i in $items) {
        $r = Resolve-Icon $i.Icon $dir
        # Icons with Microsoft logos are not in the public repository: missing ones are skipped, not fatal.
        if (-not (Test-Path -LiteralPath $r.Src)) { continue }
        New-Item -ItemType Directory -Path (Split-Path $r.Dest) -Force | Out-Null
        Copy-Item -LiteralPath $r.Src -Destination $r.Dest -Force
    }
}
# 1.7.1.1: the Recycle Bin "current" icon ((default) of DefaultIcon) is the one Windows itself swaps with the
# "full"/"empty" values when the bin fills or empties. It must follow the real state of the bin, and Repair must
# accept both of our icons there: forcing the empty one made a full bin look empty (reported 10/12/2026).
function Test-RecycleBinFull {
    try {
        $sh = New-Object -ComObject Shell.Application
        $bin = $sh.Namespace(10)   # ssfBITBUCKET
        return ($null -ne $bin -and $bin.Items().Count -gt 0)
    } catch { return $false }
}
function Get-ItemIconRel($i) {
    if ($i.Bin -and (Test-RecycleBinFull)) { return 'Dispositivi\Cestino-pieno.ico' }
    return $i.Icon
}
function Test-Wanted($i) {
    if ($i.Legacy) { return 'legacy' }
    # The theme sets draw some of those places without the mark (This PC, Network, Desktop): no tick needed there.
    if (($ogdBranded -contains $i.Icon) -and -not $IncludeOgdBranded) {
        if ($Style -in @('Modern', 'Light') -or -not (Test-Path -LiteralPath (Join-Path (Get-StyleSource) $i.Icon))) { return 'ogd' }
    }
    if ($i.Ext -and -not $SystemWide) { return 'ext' }
    if ($i.Program) { return 'program' }
    return ''
}
# 22/12/2026: is this value one of our own icons? Never to be saved as "the original".
function Test-OurIcon($value) {
    foreach ($d in $userDir, $machineDir) { if ($value -and ([string]$value).StartsWith($d + '\', [StringComparison]::OrdinalIgnoreCase)) { return $true } }
    return $false
}
# 22/12/2026: up to 2.0.0.8 the uninstaller ran as a 32-bit process: it put nothing back in the real registry, yet
# archived the backup as "restored"; the next Apply then saved our own icons as "the originals". Both are mended here
# from the archived backups (newest first): originals missing while our icon is in place, and originals that are ours
# (Windows default when no archive knows better). Used before every Apply and Rollback; a clean state is not touched.
function Restore-LostState($stateFile) {
    $archive = [ordered]@{}
    foreach ($f in @(Get-ChildItem -LiteralPath (Split-Path $stateFile) -Filter 'original-state.restored-*.json' -ErrorAction SilentlyContinue | Sort-Object Name -Descending)) {
        foreach ($o in @(Read-State $f.FullName)) {
            $key = ([string]$o.Path + '|' + [string]$o.Name).ToLowerInvariant()
            if (-not $archive.Contains($key) -and -not (Test-OurIcon $o.Value)) { $archive[$key] = $o }
        }
    }
    $fixed = 0; $known = @{}; $state = @()
    foreach ($o in @(Read-State $stateFile)) {
        $key = ([string]$o.Path + '|' + [string]$o.Name).ToLowerInvariant(); $known[$key] = $true
        if (Test-OurIcon $o.Value) {
            $fixed++
            if ($archive.Contains($key)) { $o = $archive[$key] } else { $o.Exists = $false; $o.Value = $null; $o.Kind = $null }
        }
        $state += $o
    }
    foreach ($key in @($archive.Keys)) {
        if ($known.ContainsKey($key)) { continue }
        $o = $archive[$key]
        if (Test-OurIcon (Get-RegValue $o.Path $o.Name).Value) { $state += $o; $fixed++ }
    }
    if ($fixed) {
        Write-State $stateFile $state
        V ("un ripristino precedente era rimasto a meta: recuperati {0} valori originali" -f $fixed)
        $report.Recovered = [int]$report.Recovered + $fixed
    }
}
function Apply-Items($items, $dir, $stateFile) {
    Restore-LostState $stateFile
    Copy-Icons @($items | Where-Object { -not (Test-Wanted $_) }) $dir
    # Original values are saved once, only for places this run really changes; items added by a newer version
    # are appended to the existing backup (taken before this script touches them), so the real originals survive.
    $state = @(Read-State $stateFile)
    $wasNested = (Test-Path -LiteralPath $stateFile) -and ((Get-Content -LiteralPath $stateFile -Raw) -match '^\s*\[\s*\[')
    $added = 0
    foreach ($i in $items) {
        if (Test-Wanted $i) { continue }
        if ($i.DriveBars -and (Test-DriveBarsValue $i.Path $i.Name)) { continue }
        if ($state | Where-Object { $_.Path -eq $i.Path -and $_.Name -eq $i.Name }) { continue }
        $o = Get-RegValue $i.Path $i.Name
        if (Test-OurIcon $o.Value) { $o.Exists = $false; $o.Value = $null; $o.Kind = $null }   # ours, original unknown: Windows default
        $state += [pscustomobject][ordered]@{ Path = $i.Path; Name = $i.Name; KeyExisted = $o.KeyExisted; Exists = $o.Exists; Value = $o.Value; Kind = $o.Kind }
        $added++
    }
    if ($wasNested) { V 'backup in formato annidato (1.3.6-1.3.9): riscritto in formato corretto, valori originali conservati' }
    if ($added -or $wasNested) {
        Write-State $stateFile $state
        V ("stato originale salvato ({0} voci nuove): {1}" -f $added, $stateFile)
    } else { V 'stato originale gia salvato: non sovrascritto' }
    V ("stile icone: {0}; tutto il sistema: {1}" -f $Style, $(if ($SystemWide) { 'si' } else { 'no' }))
    $count = $state.Count; $state = @(Restore-ProgramIcons $state)
    if ($state.Count -ne $count) { Write-State $stateFile $state }
    foreach ($i in $items) {
        $why = Test-Wanted $i
        if ($why) {
            # Not requested: if an earlier run had set our icon here, give the original back.
            $cur = (Get-RegValue $i.Path $i.Name).Value
            $o = $state | Where-Object { $_.Path -eq $i.Path -and $_.Name -eq $i.Name } | Select-Object -First 1
            $what = if ($why -eq 'program') { 'aperto da un programma con la sua icona' } elseif ($why -eq 'ogd') { 'icona con marchio OGD non richiesta (spunta spenta)' } elseif ($why -eq 'legacy') { "ora e' impostata per utente (cosi' le barre dei dischi la possono disegnare)" } else { '"tutto il sistema" non richiesto' }
            if ($cur -and ([string]$cur).StartsWith($dir, [StringComparison]::OrdinalIgnoreCase) -and $o) {
                if ($o.Exists) { Set-RegString $i.Path $i.Name ([string]$o.Value) } else { Remove-RegValue $i.Path $i.Name }
                V ("{0}: {1}, ripristinata quella di Windows" -f $i.Why, $what)
            } elseif ($why -eq 'program') { V ("{0}: {1}, lasciata" -f $i.Why, $what)
            } elseif ($why -eq 'ogd') { V ("{0}: {1}, lasciata quella di Windows" -f $i.Why, $what) }
            continue
        }
        if ($i.DriveBars -and (Test-DriveBarsValue $i.Path $i.Name)) { V ("{0}: lasciata alle barre dei dischi (la loro icona parte da questa)" -f $i.Why); continue }
        $r = Resolve-Icon (Get-ItemIconRel $i) $dir
        if (-not (Test-Path -LiteralPath $r.Src)) { V ("saltato {0}: icona {1} non presente in questo pacchetto" -f $i.Why, $i.Icon); continue }
        $icon = $r.Dest + ',0'
        try {
            $before = (Get-RegValue $i.Path $i.Name).Value; Set-RegString $i.Path $i.Name $icon
            # 1.4.3.5: read back, so the log never claims a value Windows did not keep.
            $now = (Get-RegValue $i.Path $i.Name).Value
            if ([string]$now -ne $icon) { throw ("Windows non ha mantenuto il valore (letto: {0})" -f $(if ($now) { $now } else { 'niente' })) }
            V ("{0}: {1} -> {2}" -f $i.Why, $(if ($before) { $before } else { '(predefinita)' }), $icon); $script:applied += $i.Why
            $script:written += @{ Path = $i.Path; Name = $i.Name; Value = $icon; Why = $i.Why; Bin = $i.Bin; DriveBars = $i.DriveBars }
        }
        catch { $script:itemErrors += "$($i.Why): $($_.Exception.Message)"; V ("NON applicato {0}: {1}" -f $i.Why, $_.Exception.Message) }
    }
}
function Restore-Original($o) {
    if ($o.Exists) { Set-RegString $o.Path $o.Name ([string]$o.Value) }
    else {
        Remove-RegValue $o.Path $o.Name
        if (-not $o.KeyExisted -and (Test-Path -LiteralPath $o.Path)) {
            $k = Get-Item -LiteralPath $o.Path
            if ($k.ValueCount -eq 0 -and $k.SubKeyCount -eq 0) { Remove-Item -LiteralPath $o.Path -Force }
            # Also drop the empty {CLSID} key this script created above DefaultIcon.
            $parent = Split-Path $o.Path
            if ((Test-Path -LiteralPath $parent) -and (Get-Item -LiteralPath $parent).ValueCount -eq 0 -and (Get-Item -LiteralPath $parent).SubKeyCount -eq 0) { Remove-Item -LiteralPath $parent -Force }
        }
    }
}
# 27/12/2026: file types of other programs (WinRAR...) covered by our icon up to 2.0.1.10: their own icon comes back, also for
# types that no longer open with that program. Returns the backup without them.
function Restore-ProgramIcons($state) {
    $keep = @()
    foreach ($o in $state) {
        if ([string]$o.Path -match '^HKCU:\\Software\\Classes\\(?!CLSID\\)(.+)\\DefaultIcon$' -and $o.Name -eq '(default)' -and -not ($o.Path -like '*\Explorer.exe\Drives\*')) {
            $prog = $Matches[1]
            if (Test-ProgramIcon $prog $state) {
                try {
                    if (Test-OurIcon (Get-RegValue $o.Path $o.Name).Value) { Restore-Original $o; $script:programs += $prog; V ("{0}: rimessa l'icona del suo programma" -f $prog) }
                    continue
                } catch { V ("NON rimessa l'icona del programma in {0}: {1}" -f $prog, $_.Exception.Message) }
            }
        }
        $keep += $o
    }
    return $keep
}
function Rollback-Items($stateFile) {
    Restore-LostState $stateFile
    if (-not (Test-Path -LiteralPath $stateFile)) { V 'nessun backup: niente da ripristinare'; return }
    $failed = 0
    $state = @(Read-State $stateFile)
    V ("backup letto: {0} valori originali" -f $state.Count)
    foreach ($o in $state) {
        try {
            if (Test-DriveBarsValue $o.Path $o.Name) { V ("{0}\{1}: lasciato alle barre dei dischi" -f $o.Path, $o.Name); continue }
            Restore-Original $o
            V ("ripristino {0}\{1} = {2}" -f $o.Path, $o.Name, $(if ($o.Exists) { $o.Value } else { '(predefinita di Windows)' }))
            # Read back: the backup is archived only when every original is really in place.
            if (Test-OurIcon (Get-RegValue $o.Path $o.Name).Value) { throw 'Windows non ha accettato il valore originale' }
        } catch { $failed++; $script:itemErrors += "$($o.Path)\$($o.Name): $($_.Exception.Message)"; V ("NON ripristinato {0}\{1}: {2}" -f $o.Path, $o.Name, $_.Exception.Message) }
    }
    if ($failed) { V ("{0} valori non ripristinati: il backup resta, si puo riprovare" -f $failed); return }
    Rename-Item -LiteralPath $stateFile -NewName ('original-state.restored-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.json')
}
# Read only: machine icons of ours still in place without a backup (no UAC prompt otherwise).
function Test-LostMachine {
    foreach ($i in $machineItems + $extMachineItems) { if (Test-OurIcon (Get-RegValue $i.Path $i.Name).Value) { return $true } }
    return $false
}
function Refresh-Icons {
    # 2.0.1.11: compiled only when it is really needed (it is slow, and most runs change nothing).
    if (-not ('OGDIcons.Shell' -as [type])) {
        Add-Type -Namespace OGDIcons -Name Shell -MemberDefinition '[DllImport("shell32.dll")] public static extern void SHChangeNotify(int e, uint f, System.IntPtr a, System.IntPtr b);'
    }
    [OGDIcons.Shell]::SHChangeNotify(0x08000000, 0, [IntPtr]::Zero, [IntPtr]::Zero)   # SHCNE_ASSOCCHANGED
    # 1.4.3.5: no ie4uinit.exe here any more - the icon cache is rebuilt by the clean File Explorer restart
    # (Explorer-Restart.ps1 -RebuildIconCache) that the launcher runs right after.
    V 'cache delle icone notificata; la ricostruzione completa avviene al riavvio pulito di Esplora risorse'
}
function Test-Admin { ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator) }
function Invoke-ElevatedMachine([string]$what) {
    if (Test-Admin) { return $false }
    $detail = Join-Path $env:TEMP ('ogd-icons-admin-' + [Guid]::NewGuid().ToString('N') + '.log')
    $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $PSCommandPath + '"'), '-Action', $what, '-Scope', 'Machine', '-Elevated', '-DetailLog', ('"' + $detail + '"'))
    if ($IncludeOgdBranded) { $argList += '-IncludeOgdBranded' }
    if ($SystemWide) { $argList += '-SystemWide' }
    $argList += @('-Style', $Style)
    V ("parte amministratore ({0}): richiesta UAC..." -f $what)
    try {
        $p = Start-Process -FilePath ([Diagnostics.Process]::GetCurrentProcess().MainModule.FileName) -Verb RunAs -ArgumentList $argList -Wait -PassThru
        $script:machineExit = $p.ExitCode
    } catch { $script:machineExit = -1; V ("parte amministratore NON eseguita: {0}" -f $_.Exception.Message) }
    if (Test-Path -LiteralPath $detail) { Get-Content -LiteralPath $detail -Encoding UTF8 | ForEach-Object { [Console]::Out.WriteLine($_) }; Remove-Item -LiteralPath $detail -Force -ErrorAction SilentlyContinue }
    return $true
}

function Register-Guardian {
    $ps = Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'
    $psArgs = '-NoProfile -NonInteractive -WindowStyle Hidden -ExecutionPolicy Bypass -File "' + (Join-Path $guardDir 'Win10Icons.ps1') + '" -Action Repair'
    # conhost --headless: no console window flashing every hour.
    $act = New-ScheduledTaskAction -Execute (Join-Path $env:WINDIR 'System32\conhost.exe') -Argument ('--headless "' + $ps + '" ' + $psArgs)
    $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
    $atLogon = New-ScheduledTaskTrigger -AtLogOn -User $user
    $atLogon.Delay = 'PT1M'   # 2.0.1.11: not while Windows is still loading everything else
    $when = @($atLogon)
    if ($guardEvery) { $when += New-ScheduledTaskTrigger -Once -At (Get-Date).AddMinutes($guardEvery) -RepetitionInterval (New-TimeSpan -Minutes $guardEvery) }
    $set = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable -ExecutionTimeLimit (New-TimeSpan -Minutes 5) -MultipleInstances IgnoreNew
    $pri = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Limited
    Register-ScheduledTask -TaskName $guardTask -Action $act -Trigger $when -Settings $set -Principal $pri -Description 'OGD RetroShell: rimette le icone che Windows toglie (aggiornamenti delle app dello Store, nuove app predefinite). Si toglie con "Rimuovi tutto".' -Force | Out-Null
    V ("guardiano delle icone attivo: attivita pianificata '{0}' ({1}, nascosta, senza UAC); registro: {2}" -f $guardTask, $(if ($guardEvery) { "all'accesso e ogni $guardEvery minuti" } else { "solo all'accesso, PC legacy" }), $guardLog)
    [IO.File]::WriteAllText($guardConfig, ([ordered]@{ Version = $version; Style = $Style; SystemWide = [bool]$SystemWide; IncludeOgdBranded = [bool]$IncludeOgdBranded; Every = $guardEvery; SavedUtc = [DateTime]::UtcNow.ToString('o') } | ConvertTo-Json), (New-Object Text.UTF8Encoding($false)))
}
function Install-Guardian {
    try {
        New-Item -ItemType Directory -Path $guardDir -Force | Out-Null
        Copy-Item -LiteralPath $PSCommandPath -Destination (Join-Path $guardDir 'Win10Icons.ps1') -Force
        # 1.5.0.1: a spare copy of the icon pack next to the guardian (about 11 MB). If an icon file disappears,
        # Repair copies it back from here instead of leaving a blank page or a yellow folder.
        if ((Resolve-Path -LiteralPath $PSScriptRoot).Path -ne (Resolve-Path -LiteralPath $guardDir).Path) {
            # Only the theme set in use is kept.
            $oldThemes = Join-Path $guardDir 'Assets\OGD-Icone-Temi'
            if (Test-Path -LiteralPath $oldThemes) { Remove-Item -LiteralPath $oldThemes -Recurse -Force }
            foreach ($pack in @(Get-SparePacks)) {
                $a = $pack.From
                if (-not (Test-Path -LiteralPath $a)) { continue }
                $to = Join-Path $guardDir ('Assets\' + $pack.To)
                New-Item -ItemType Directory -Path $to -Force | Out-Null
                Copy-Item -Path (Join-Path $a '*') -Destination $to -Recurse -Force
            }
            V ("scorta delle icone per il guardiano: {0}" -f (Join-Path $guardDir 'Assets'))
        }
        Register-Guardian
    } catch { V ("guardiano delle icone NON installato: {0}" -f $_.Exception.Message) }
}
function Remove-Guardian {
    Unregister-ScheduledTask -TaskName $guardTask -Confirm:$false -ErrorAction SilentlyContinue
    if (Test-Path -LiteralPath $guardDir) { Remove-Item -LiteralPath $guardDir -Recurse -Force -ErrorAction SilentlyContinue }
    foreach ($f in $guardConfig, $guardSeen) { if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f -Force -ErrorAction SilentlyContinue } }
    V 'guardiano delle icone tolto'
}
function GLog([string]$m) { try { Add-Content -LiteralPath $guardLog -Value ((Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + '  ' + $m) -Encoding UTF8 } catch { } }
# Repair: user part only, no copy from the package (the icons are already in the user's folder), only places
# whose value is not ours any more. Options come from guardiano.json (the last Apply).
function Invoke-Repair {
    if (-not (Test-Path -LiteralPath $userState) -or -not (Test-Path -LiteralPath $guardConfig)) { V 'icone non applicate: niente da riparare'; return }
    $cfg = Get-Content -LiteralPath $guardConfig -Raw | ConvertFrom-Json
    $script:Style = [string]$cfg.Style; $script:SystemWide = [bool]$cfg.SystemWide; $script:IncludeOgdBranded = [bool]$cfg.IncludeOgdBranded
    Set-Variable -Name Style -Value $script:Style -Scope Script; Set-Variable -Name SystemWide -Value ([switch]$script:SystemWide) -Scope Script; Set-Variable -Name IncludeOgdBranded -Value ([switch]$script:IncludeOgdBranded) -Scope Script
    $state = @(Read-State $userState)
    $added = 0; $fixed = @(); $refreshed = @(); $seen = @(); $allRight = $true
    $package = ''; if ([IO.File]::Exists($guardSeen)) { $package = ([string](Get-Content -LiteralPath $guardSeen -TotalCount 1) -split "`t")[3] }
    $count = $state.Count; $state = @(Restore-ProgramIcons $state)
    if ($state.Count -ne $count) { Write-State $userState $state }
    foreach ($p in $script:programs) { $fixed += "$p (icona del suo programma)"; GLog ("rimessa l'icona del programma: {0}" -f $p) }
    # 1.7.0.0: run from the package (the app), not from the guardian's copy: files that differ from the package
    # (e.g. icons rebuilt in the Windows format: small frames as bitmaps) are replaced, and the guardian's spare
    # copy and script are refreshed too, so the guardian never puts the old files back.
    $fromPackage = (Resolve-Path -LiteralPath $PSScriptRoot).Path -ne (Resolve-Path -LiteralPath $guardDir -ErrorAction SilentlyContinue).Path
    if ($fromPackage -and (Test-Path -LiteralPath $guardDir)) {
        $package = Get-PackageStamp
        # 2.0.1.11: an older version (every 15 minutes) or another choice of "PC legacy".
        if ([string]$cfg.Every -ne [string]$guardEvery) { try { Register-Guardian } catch { $allRight = $false; V ('orario del guardiano non cambiato: ' + $_.Exception.Message) } }
        try {
            Copy-Item -LiteralPath $PSCommandPath -Destination (Join-Path $guardDir 'Win10Icons.ps1') -Force
            foreach ($pack in @(Get-SparePacks)) {
                $a = $pack.From
                if (-not (Test-Path -LiteralPath $a)) { continue }
                $to = Join-Path $guardDir ('Assets\' + $pack.To)
                foreach ($f in Get-ChildItem -LiteralPath $a -Recurse -File) {
                    $t = Join-Path $to $f.FullName.Substring($a.Length).TrimStart('\')
                    if (-not (Test-Path -LiteralPath $t) -or (Get-Item -LiteralPath $t).Length -ne $f.Length) { New-Item -ItemType Directory -Path (Split-Path $t) -Force | Out-Null; Copy-Item -LiteralPath $f.FullName -Destination $t -Force }
                }
            }
        } catch { $allRight = $false; GLog ("scorta del guardiano non aggiornata: " + $_.Exception.Message) }
    }
    foreach ($i in @($userItems + $extUserItems + @(Get-FileTypeItems))) {
        if (Test-Wanted $i) { continue }
        if ($i.DriveBars -and (Test-DriveBarsValue $i.Path $i.Name)) { continue }
        $r = Resolve-Icon $i.Icon $userDir
        $dest = $r.Dest
        if (-not (Test-Path -LiteralPath $dest)) {
            # 1.5.0.1: the icon file disappeared: copy it back from the pack (the guardian's spare copy or the package).
            if (-not (Test-Path -LiteralPath $r.Src)) { continue }
            try {
                New-Item -ItemType Directory -Path (Split-Path $dest) -Force | Out-Null
                Copy-Item -LiteralPath $r.Src -Destination $dest -Force
                $fixed += ("file {0}" -f (Split-Path $dest -Leaf)); GLog ("file icona mancante ricopiato: {0}" -f $dest)
            } catch { $allRight = $false; GLog ("file icona NON ricopiato: {0}: {1}" -f $dest, $_.Exception.Message); continue }
        }
        elseif ($fromPackage -and (Test-Path -LiteralPath $r.Src) -and (Get-Item -LiteralPath $r.Src).Length -ne (Get-Item -LiteralPath $dest).Length) {
            try { Copy-Item -LiteralPath $r.Src -Destination $dest -Force; $refreshed += (Split-Path $dest -Leaf); GLog ("file icona aggiornato: {0}" -f $dest) }
            catch { $allRight = $false; GLog ("file icona NON aggiornato: {0}: {1}" -f $dest, $_.Exception.Message) }
        }
        $want = $dest + ',0'
        $o = Get-RegValue $i.Path $i.Name
        $seen += @{ Path = $i.Path; Name = $i.Name; Value = $want; Bin = $i.Bin; DriveBars = $i.DriveBars }
        if ([string]$o.Value -eq $want) { continue }
        if ($i.Bin) {
            # 1.7.1.1: full or empty, whichever of our two icons Windows put there is right: leave it.
            $full = (Resolve-Icon 'Dispositivi\Cestino-pieno.ico' $userDir).Dest
            if ([string]$o.Value -eq ($full + ',0')) { continue }
            if (Test-RecycleBinFull) { $want = $full + ',0' }
        }
        if (-not ($state | Where-Object { $_.Path -eq $i.Path -and $_.Name -eq $i.Name })) {
            # A new place (e.g. a new default app): save its original first, so "Remove all" can restore it.
            $state += [pscustomobject][ordered]@{ Path = $i.Path; Name = $i.Name; KeyExisted = $o.KeyExisted; Exists = $o.Exists; Value = $o.Value; Kind = $o.Kind }; $added++
        }
        try { Set-RegString $i.Path $i.Name $want; $fixed += $i.Why; GLog ("riparata: {0}  (Windows aveva messo: {1})" -f $i.Why, $(if ($o.Value) { $o.Value } else { 'niente' })) }
        catch { $allRight = $false; GLog ("NON riparata: {0}: {1}" -f $i.Why, $_.Exception.Message) }
    }
    # 1.4.5.3: never leave broken icons. A place that points to one of OUR files that no longer exists (folder
    # cleaned, other account...) shows a blank page or a yellow folder: give it the original Windows icon back.
    foreach ($e in @($state)) {
        $cur = [string](Get-RegValue $e.Path $e.Name).Value
        if (-not $cur -or -not $cur.StartsWith($userDir, [StringComparison]::OrdinalIgnoreCase)) { continue }
        $file = ($cur -replace ',\-?\d+$', '')
        if (Test-Path -LiteralPath $file) { continue }
        try {
            if ($e.Exists) { Set-RegString $e.Path $e.Name ([string]$e.Value) } else { Remove-RegValue $e.Path $e.Name }
            $fixed += "$($e.Path) (icona mancante)"
            GLog ("icona mancante ({0}): rimessa quella di Windows in {1}" -f $file, $e.Path)
        } catch { GLog ("icona mancante NON sistemata: {0}: {1}" -f $e.Path, $_.Exception.Message) }
    }
    if ($added) { Write-State $userState $state }
    if ($fixed.Count) { Refresh-Icons; V ("riparate {0} icone: {1}" -f $fixed.Count, ($fixed -join '; ')) } else { V 'tutte le icone sono al loro posto' }
    if ($allRight) { Write-Seen $seen $package } elseif (Test-Path -LiteralPath $guardSeen) { Remove-Item -LiteralPath $guardSeen -Force }
    $script:report.Repaired = $fixed
    $script:report.Refreshed = $refreshed
    if ($refreshed.Count) { Refresh-Icons; V ("aggiornati {0} file di icone al formato di Windows" -f $refreshed.Count) }
}

$report = [ordered]@{ Version = $version; Action = $Action; Scope = $Scope; Style = $Style; SystemWide = [bool]$SystemWide; Items = @(); Messages = @() }
$doUser = $Scope -in @('User', 'Both') -and -not $Elevated
$doMachine = $Scope -in @('Machine', 'Both')
try {
    switch ($Action) {
        'Inspect' {
            foreach ($i in @($userItems + $extUserItems + @(Get-FileTypeItems) + $machineItems + $extMachineItems)) { $report.Items += [ordered]@{ Item = $i.Why; Current = (Get-RegValue $i.Path $i.Name).Value } }
        }
        'Apply' {
            if ($doUser) {
                Apply-Items @($userItems + $extUserItems + @(Get-FileTypeItems)) $userDir $userState
                if ($NoGuardian) { Remove-Guardian } else { Install-Guardian }
            }
            if ($doMachine) { if (-not (Invoke-ElevatedMachine 'Apply')) { Apply-Items @($machineItems + $extMachineItems) $machineDir $machineState } }
            if (-not $Elevated) {
                Refresh-Icons
                # 1.4.3.5: final check after the refresh - list anything Windows did not keep.
                Start-Sleep -Seconds 2
                $lost = @($script:written | Where-Object { [string](Get-RegValue $_.Path $_.Name).Value -ne $_.Value })
                $mine = @($script:written | Where-Object { $_.Path -like 'HKCU:\*' })
                if ($doUser -and -not $NoGuardian -and -not $lost.Count -and -not $script:itemErrors.Count -and $mine.Count) { Write-Seen $mine (Get-PackageStamp) }
                if ($lost.Count) { foreach ($l in $lost) { V ("NON mantenuto da Windows dopo l'aggiornamento: {0} ({1})" -f $l.Why, $l.Path) }; $report.NotKept = @($lost | ForEach-Object { $_.Why }) }
                else { V ("controllo finale: {0} valori scritti, tutti ancora presenti" -f $script:written.Count) }
            }
        }
        'Repair' { Invoke-Repair }
        'Rollback' {
            if ($doUser) { Remove-Guardian; Rollback-Items $userState }
            # No UAC prompt when the machine part was never applied.
            if ($doMachine -and ((Test-Path -LiteralPath $machineState) -or (Test-LostMachine))) { if (-not (Invoke-ElevatedMachine 'Rollback')) { Rollback-Items $machineState } }
            if (-not $Elevated) { Refresh-Icons }
        }
    }
} catch {
    V ('ERRORE: ' + $_.Exception.Message)
    if ($Elevated) { exit 1 }
    throw
}
if ($script:applied.Count) { $report.Items = $script:applied }
$report.UserApplied = Test-Path -LiteralPath $userState
if ($Action -ne 'Repair') { $report.Guardian = [bool](Get-ScheduledTask -TaskName $guardTask -ErrorAction SilentlyContinue) }
$report.MachineApplied = Test-Path -LiteralPath $machineState
if ($script:itemErrors.Count) { $report.ItemErrors = $script:itemErrors }
$json = $report | ConvertTo-Json -Depth 5
if ($ReportPath) { [IO.File]::WriteAllText($ReportPath, $json, (New-Object Text.UTF8Encoding($false))) }
if (-not $Elevated) { $json }
if ($script:itemErrors.Count -or ($script:machineExit -and $script:machineExit -ne 0)) { exit 2 }
