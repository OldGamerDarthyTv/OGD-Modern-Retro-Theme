#requires -Version 5.1
# OGD Modern Retro Theme - the themes (Windows 10, 8, 7, XP) through Windhawk (2.0.1.11 DEV)
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The app drives, Windhawk is the engine (Docs/PROGETTO-TEMA-WIN10-WINDHAWK.md).
# 2.0.0.0 (22/12/2026, Luis: "rileva windhawk e la installa", "si deve auto attivare dopo aver rilevato windhawk
# installato e funzionante"): with -InstallWindhawk a missing Windhawk is installed with winget (official package
# RamenSoftware.Windhawk), and OGD Completo is compiled with Windhawk's own compiler and registered as a local mod,
# exactly as the Windhawk editor does. A copy of OGD Completo from the Windhawk catalog, if there is one, is used instead.
#   -Action Install   Windhawk checked (installed if asked and missing, started if not running); OGD Completo installed
#                     or updated, then on; Start Menu Styler theme "Windows10"; Taskbar Styler with the OGD bar styles;
#                     File Explorer Styler with "OGD Piatto"; taskbar on the left (TaskbarAl = 0); the mods that clash
#                     with these off; Windhawk restarted so it reads the new settings.
#   -Action Rollback  every value put back exactly as it was (name, kind, value); only what we created is deleted.
#   -Action Inspect   Windhawk present, state of each mod, applied or not.
# The theme itself is not chosen here: the mod reads it from HKCU\Software\OGD\RetroShell\Skin (written by the engine and
# by OGD Start) and changes on the fly; Install only makes the mod follow that choice (setting "tema" = app).
# Windhawk 1.7.3 and 2.0 (beta and stable) are told apart by the files that are there, never by version number: 2.0 has
# no compiler unless the user adds the development tools, so without it (or if it fails) the ready-made copy
# Assets\Windhawk\ogd-completo.dll is installed, after checking that it was built from this very source.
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
    [switch]$NoRestart,
    # Install Windhawk with winget when it is missing (the user ticked the Windhawk item in the app).
    [switch]$InstallWindhawk,
    # 2.0.1.3: free space of the drive at the bottom of the File Explorer windows: 1 on, 0 off, empty = as it is.
    [ValidateSet('', '0', '1')][string]$SpazioFinestre = '',
    # 2.0.1.8: classic right-click menu from our mod: 1 on, 0 off, empty = as it is. Unlike the registry switch of
    # ClassicMenu.ps1, ExplorerPatcher cannot delete it when File Explorer starts.
    [ValidateSet('', '0', '1')][string]$MenuClassico = '',
    # Windhawk's program folder and data folder (other values for tests only).
    [string]$WindhawkDir = (Join-Path $env:ProgramFiles 'Windhawk'),
    [string]$WhDataDir = (Join-Path $env:ProgramData 'Windhawk')
)
$ErrorActionPreference = 'Stop'
# 22/12/2026: a 32-bit PowerShell sees another registry (WOW6432Node) and SysWOW64: it would undo nothing and say it did.
if ([Environment]::Is64BitOperatingSystem -and -not [Environment]::Is64BitProcess) { throw 'serve PowerShell a 64 bit (questo e a 32 bit): niente e stato toccato' }
$version = '2.0.1.11 DEV'
$assets = Join-Path $PSScriptRoot 'Assets\Windhawk'
$backupFile = Join-Path $StateDir 'backup.json'
$report = [ordered]@{ Version = $version; Action = $Action; Messages = @() }
function V([string]$m) { [Console]::Out.WriteLine('[Windhawk] ' + $m); $script:report.Messages += $m }

$OgdMod = 'ogd-completo'
$LocalId = 'local@' + $OgdMod
$modStateFile = Join-Path $StateDir 'mod-installed.json'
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
    # 2.0.1.3: only the places this module saves: Windhawk's mods and the taskbar alignment.
    $inMods = ([string]$snap.path).StartsWith($ModsRoot.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)
    if (-not $inMods -and [string]$snap.path -ne $AdvancedKey) { throw "backup non valido, voce estranea: $($snap.path)" }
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
    $exe = Join-Path $WindhawkDir 'windhawk.exe'
    if (-not (Test-Path -LiteralPath $exe)) { return }
    if (-not (Get-Process -Name windhawk -ErrorAction SilentlyContinue)) { V 'Windhawk non e in esecuzione: le impostazioni entrano al prossimo avvio'; return }
    Start-Process -FilePath $exe -ArgumentList '-restart', '-tray-only'
    V 'Windhawk riavviato'
}

function Test-Admin {
    if ($ModsRoot -notlike 'HKLM:*') { return $true }
    ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

# ---------------- Windhawk itself ----------------
function Get-WindhawkExe { $e = Join-Path $WindhawkDir 'windhawk.exe'; if (Test-Path -LiteralPath $e) { $e } else { $null } }
function Test-WindhawkRunning { [bool](Get-Process -Name windhawk -ErrorAction SilentlyContinue) }

# A file of the 64-bit engine in use (EnginePath in windhawk.ini, else the newest engine folder).
function Get-EngineFile([string]$name) {
    $cands = @()
    $ini = Join-Path $WindhawkDir 'windhawk.ini'
    if (Test-Path -LiteralPath $ini) {
        $m = Select-String -LiteralPath $ini -Pattern '^\s*EnginePath\s*=\s*(.+?)\s*$' | Select-Object -First 1
        if ($m) { $cands += Join-Path (Join-Path $WindhawkDir $m.Matches[0].Groups[1].Value) (Join-Path '64' $name) }
    }
    $cands += @(Get-ChildItem -LiteralPath (Join-Path $WindhawkDir 'Engine') -Recurse -Filter $name -ErrorAction SilentlyContinue |
        Where-Object { $_.Directory.Name -eq '64' } | Sort-Object FullName -Descending | ForEach-Object { $_.FullName })
    $cands | Where-Object { $_ -and (Test-Path -LiteralPath $_) } | Select-Object -First 1
}

function Get-WindhawkLib { Get-EngineFile 'windhawk.lib' }
function Test-Compiler { (Test-Path -LiteralPath (Join-Path $WindhawkDir 'Compiler\bin\clang++.exe')) -and [bool](Get-WindhawkLib) }

# Installed and working: program and engine are there, and it runs (started in the tray if it does not).
function Test-WindhawkWorking {
    $exe = Get-WindhawkExe
    if (-not $exe) { return $false }
    $script:report.WindhawkVersion = [string](Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
    $script:report.Compiler = Test-Compiler
    if (-not (Get-EngineFile 'windhawk.dll')) { V 'Windhawk e installato senza motore: installazione incompleta'; return $false }
    if ($NoRestart -or (Test-WindhawkRunning)) { return $true }
    Start-Process -FilePath $exe -ArgumentList '-tray-only'
    for ($i = 0; $i -lt 30 -and -not (Test-WindhawkRunning); $i++) { Start-Sleep -Milliseconds 500 }
    if (-not (Test-WindhawkRunning)) { V 'Windhawk non parte'; return $false }
    V 'Windhawk avviato (icona vicino all orologio)'
    $true
}

# winget, the Windows package manager: official Windhawk package, silent install.
function Install-Windhawk {
    $wg = Get-Command winget.exe -ErrorAction SilentlyContinue
    if (-not $wg) { V 'winget non c e su questo PC: installa Windhawk da windhawk.net'; return $false }
    V 'installo Windhawk con winget (pacchetto ufficiale RamenSoftware.Windhawk)...'
    $out = & $wg.Source install --id RamenSoftware.Windhawk --exact --silent --accept-package-agreements --accept-source-agreements --disable-interactivity 2>&1
    $script:report.WingetExitCode = $LASTEXITCODE
    @($out | ForEach-Object { ([string]$_).Trim() } | Where-Object { $_ -match '[A-Za-z]{3}' -and $_ -notmatch '[\u2580-\u259F]' }) | Select-Object -Last 4 | ForEach-Object { V ('winget: ' + $_) }
    for ($i = 0; $i -lt 20 -and -not (Get-WindhawkExe); $i++) { Start-Sleep -Milliseconds 500 }
    if (-not (Get-WindhawkExe)) { V 'installazione di Windhawk non riuscita'; return $false }
    $script:report.WindhawkInstalledNow = $true
    V 'Windhawk installato'
    $true
}

# ---------------- OGD Completo as a local mod ----------------
function Get-Meta([string]$src, [string]$name) {
    $m = [regex]::Matches($src, '(?m)^//[ \t]+@' + $name + '[ \t]+(.+?)[ \t]*\r?$')
    @($m | ForEach-Object { $_.Groups[1].Value })
}
function Get-RegValue([string]$path, [string]$name) {
    $k = Open-Key $path; if (-not $k) { return $null }
    try { $k.GetValue($name, $null) } finally { $k.Close() }
}
# The defaults of the mod's settings (the ==WindhawkModSettings== block), as the Windhawk editor writes them when a mod
# is installed: group.key = value; true/false -> 1/0, whole numbers -> number, the rest text. Without them every
# setting reads 0 or empty: "Attiva questa parte" off, clock at 40%... (found 22/12/2026, 2.0.0.5).
function Get-InitialSettings([string]$src) {
    $out = [ordered]@{}
    $m = [regex]::Match($src, '(?s)//\s*==WindhawkModSettings==\s*/\*(.*?)\*/')
    if (-not $m.Success) { return $out }
    $group = $null
    foreach ($line in ($m.Groups[1].Value -split "\r?\n")) {
        if ($line -match '^- ([A-Za-z0-9_]+):\s*$') { $group = $Matches[1]; continue }
        if ($line -match '^- ([A-Za-z0-9_]+):\s*(.+?)\s*$') { $group = $null; $name = $Matches[1]; $raw = $Matches[2] }
        elseif ($group -and $line -match '^  - ([A-Za-z0-9_]+):\s*(.+?)\s*$') { $name = "$group.$($Matches[1])"; $raw = $Matches[2] }
        else { continue }
        if ($raw -eq 'true') { $v = 1 } elseif ($raw -eq 'false') { $v = 0 }
        elseif ($raw -match '^-?\d+$') { $v = [int]$raw }
        elseif ($raw -match '^"(.*)"$' -or $raw -match "^'(.*)'$") { $v = $Matches[1] }
        else { $v = $raw }
        $out[$name] = $v
    }
    $out
}
# Writes the defaults that are not there yet: a value the user (or a previous install) set stays as it is.
function Set-InitialSettings([string]$id, $defaults) {
    $path = Join-Path (Join-Path $ModsRoot $id) 'Settings'
    Save-Before $path $null
    $k = Open-Key $path -Create
    $n = 0
    try {
        $have = @($k.GetValueNames())
        foreach ($p in $defaults.GetEnumerator()) {
            if ($have -ccontains $p.Key) { continue }
            if ($p.Value -is [int]) { $k.SetValue($p.Key, [int]$p.Value, [Microsoft.Win32.RegistryValueKind]::DWord) }
            else { $k.SetValue($p.Key, [string]$p.Value, [Microsoft.Win32.RegistryValueKind]::String) }
            $n++
        }
    } finally { $k.Close() }
    $n
}

# One argument for a Windows command line (CommandLineToArgvW rules): PowerShell 5.1 does not quote inner quotes.
function ConvertTo-Arg([string]$a) {
    if ($a -notmatch '[\s"]') { return $a }
    '"' + ([regex]::Replace($a, '(\\*)"', { param($m) $m.Groups[1].Value * 2 + '\"' }) -replace '(\\+)$', '$1$1') + '"'
}

# The ready-made copy of the mod, only if it was built from this source and is intact. $null otherwise.
function Get-ReadyDll([string]$src) {
    $ready = Join-Path $assets 'ogd-completo.dll'
    if (-not (Test-Path -LiteralPath $ready) -or -not (Test-Path -LiteralPath ($ready + '.json'))) { V 'nel pacchetto manca la copia pronta del mod'; return $null }
    $info = Get-Content -LiteralPath ($ready + '.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $sha = [Security.Cryptography.SHA256]::Create()
    $hash = [BitConverter]::ToString($sha.ComputeHash((New-Object Text.UTF8Encoding($false)).GetBytes($src))).Replace('-', '')
    if ($info.sourceSha256 -ne $hash -or $info.dllSha256 -ne (Get-FileHash -LiteralPath $ready).Hash) { V 'la copia pronta del mod non corrisponde al sorgente: non usata'; return $null }
    $ready
}

# Compiles the mod the way the Windhawk editor does (or takes the ready-made copy) and registers it as local@ogd-completo. A copy that is
# already the same is left alone. Returns the mod id, or $null.
function Install-OgdMod {
    $srcFile = Join-Path $assets 'ogd-completo.wh.cpp'
    if (-not (Test-Path -LiteralPath $srcFile)) { V 'nel pacchetto manca ogd-completo.wh.cpp'; return $null }
    $src = [IO.File]::ReadAllText($srcFile) -replace "`r`n", "`n"
    $version = @(Get-Meta $src 'version')[0]
    $key = Join-Path $ModsRoot $LocalId
    $modsDir = Join-Path $WhDataDir 'Engine\Mods\64'
    $sourceDir = Join-Path $WhDataDir 'ModsSource'
    $sourceFile = Join-Path $sourceDir ($LocalId + '.wh.cpp')
    $existed = Test-Mod $LocalId
    if ($existed -and (Test-Path -LiteralPath $sourceFile)) {
        $lib = Get-RegValue $key 'LibraryFileName'
        $same = ([IO.File]::ReadAllText($sourceFile) -replace "`r`n", "`n") -ceq $src
        if ($same -and $lib -and (Test-Path -LiteralPath (Join-Path $modsDir $lib))) {
            V 'OGD Modern Retro Theme e gia installato in Windhawk, stessa versione'
            $added = Set-InitialSettings $LocalId (Get-InitialSettings $src)
            if ($added) { V "impostazioni di partenza mancanti aggiunte: $added" }
            return $LocalId
        }
    }
    $cc = Join-Path $WindhawkDir 'Compiler'
    New-Item -ItemType Directory -Force -Path $modsDir, $sourceDir, $StateDir | Out-Null
    $dllName = '{0}_{1}_{2}.dll' -f $LocalId, $version, (Get-Random -Minimum 100000 -Maximum 999999)
    $dll = Join-Path $modsDir $dllName
    $built = $false
    if (Test-Compiler) {
    $whLib = Get-WindhawkLib
    $tmp = Join-Path $StateDir 'ogd-completo-build.wh.cpp'
    [IO.File]::WriteAllText($tmp, $src, (New-Object Text.UTF8Encoding($false)))
    $args = @('-std=c++23', '-O2', '-shared', '-DUNICODE', '-D_UNICODE', '-DWINVER=0x0A00', '-D_WIN32_WINNT=0x0A00', '-D_WIN32_IE=0x0A00',
        '-DNTDDI_VERSION=0x0A000008', '-D__USE_MINGW_ANSI_STDIO=0', '-DWH_MOD', ('-DWH_MOD_ID=L"' + $LocalId + '"'), ('-DWH_MOD_VERSION=L"' + $version + '"'),
        $whLib, '-x', 'c++', $tmp, '-include', 'windhawk_api.h', '-target', 'x86_64-w64-mingw32', '-Wl,--export-all-symbols', '-o', $dll) +
        @((@(Get-Meta $src 'compilerOptions')[0] -split '\s+') | Where-Object { $_ })
    V "compilo OGD Modern Retro Theme $version con il compilatore di Windhawk..."
    $psi = New-Object Diagnostics.ProcessStartInfo
    $psi.FileName = Join-Path $cc 'bin\clang++.exe'; $psi.WorkingDirectory = $cc
    $psi.Arguments = ($args | ForEach-Object { ConvertTo-Arg $_ }) -join ' '
    $psi.UseShellExecute = $false; $psi.CreateNoWindow = $true; $psi.RedirectStandardError = $true; $psi.RedirectStandardOutput = $true
    $proc = [Diagnostics.Process]::Start($psi)
    $errTask = $proc.StandardError.ReadToEndAsync(); [void]$proc.StandardOutput.ReadToEnd(); $proc.WaitForExit()
    Remove-Item -LiteralPath $tmp -ErrorAction SilentlyContinue
    $built = $proc.ExitCode -eq 0 -and (Test-Path -LiteralPath $dll)
    if (-not $built) {
        $script:report.CompileErrors = @(($errTask.Result -split "`n") | Where-Object { $_ -match 'error' } | Select-Object -First 5)
        V 'compilazione di OGD Modern Retro Theme non riuscita: provo la copia pronta'
        Remove-Item -LiteralPath $dll -ErrorAction SilentlyContinue
    }
    } else { V 'Windhawk senza compilatore (normale nella 2.0): uso la copia pronta del mod' }
    if (-not $built) {
        $ready = Get-ReadyDll $src
        if (-not $ready) { return $null }
        Copy-Item -LiteralPath $ready -Destination $dll -Force
        $script:report.Remove('CompileErrors')
    }
    $script:report.ModFrom = if ($built) { 'compilatore' } else { 'copia pronta' }
    # The runtime the mods use, copied as the editor does (libc++ and libunwind with a .whl extension).
    # Only for a mod compiled here: the ready-made copy has it inside. (Windhawk 2.0 also keeps it in ModsRuntime\64.)
    $rt = Join-Path $cc 'x86_64-w64-mingw32\bin'
    if ($built) {
    foreach ($pair in @(@('libc++.dll', 'libc++.whl'), @('libunwind.dll', 'libunwind.whl'), @('windhawk-mod-shim.dll', 'windhawk-mod-shim.dll'))) {
        $from = Join-Path $rt $pair[0]; $to = Join-Path $modsDir $pair[1]
        if ((Test-Path -LiteralPath $from) -and (-not (Test-Path -LiteralPath $to) -or (Get-Item -LiteralPath $from).Length -ne (Get-Item -LiteralPath $to).Length)) {
            try { Copy-Item -LiteralPath $from -Destination $to -Force } catch { V "non copiato $($pair[1]): $($_.Exception.Message)" }
        }
    }
    }
    # What was there before, for Rollback (once: a second Install keeps the first record).
    if (-not (Test-Path -LiteralPath $modStateFile)) {
        $rec = [ordered]@{ id = $LocalId; existed = $existed; dlls = @(); oldSource = $null }
        if ($existed -and (Test-Path -LiteralPath $sourceFile)) {
            $rec.oldSource = Join-Path $StateDir 'ogd-completo-prima.wh.cpp'
            Copy-Item -LiteralPath $sourceFile -Destination $rec.oldSource -Force
        }
        if ($existed) { Save-Before $key @('LibraryFileName', 'Version', 'Include', 'Exclude', 'Architecture', 'Disabled', 'SettingsChangeTime') }
    } else { $rec = Get-Content -LiteralPath $modStateFile -Raw -Encoding UTF8 | ConvertFrom-Json }
    $rec.dlls = @($rec.dlls) + @($dllName)
    [IO.File]::WriteAllText($modStateFile, ($rec | ConvertTo-Json -Depth 4), (New-Object Text.UTF8Encoding($false)))
    [IO.File]::WriteAllText($sourceFile, $src, (New-Object Text.UTF8Encoding($false)))
    $k = Open-Key $key -Create
    try {
        $k.SetValue('LibraryFileName', $dllName, [Microsoft.Win32.RegistryValueKind]::String)
        $k.SetValue('Disabled', 0, [Microsoft.Win32.RegistryValueKind]::DWord)
        if ($null -eq $k.GetValue('LoggingEnabled', $null)) { $k.SetValue('LoggingEnabled', 0, [Microsoft.Win32.RegistryValueKind]::DWord) }
        $k.SetValue('Include', ((Get-Meta $src 'include') -join '|'), [Microsoft.Win32.RegistryValueKind]::String)
        $k.SetValue('Exclude', ((Get-Meta $src 'exclude') -join '|'), [Microsoft.Win32.RegistryValueKind]::String)
        $k.SetValue('Architecture', ((Get-Meta $src 'architecture') -join '|'), [Microsoft.Win32.RegistryValueKind]::String)
        $k.SetValue('Version', $version, [Microsoft.Win32.RegistryValueKind]::String)
        if ($null -eq $k.GetValue('PatternsMatchCriticalSystemProcesses', $null)) { $k.SetValue('PatternsMatchCriticalSystemProcesses', 0, [Microsoft.Win32.RegistryValueKind]::DWord) }
        $k.SetValue('SettingsChangeTime', [int]([DateTimeOffset]::UtcNow.ToUnixTimeSeconds() -band 0x7FFFFFFF), [Microsoft.Win32.RegistryValueKind]::DWord)
    } finally { $k.Close() }
    $added = Set-InitialSettings $LocalId (Get-InitialSettings $src)
    if ($added) { V "impostazioni di partenza del mod scritte: $added" }
    $script:report.OgdModInstalled = $version
    V ("OGD Modern Retro Theme {0} {1} in Windhawk" -f $version, $(if ($existed) { 'aggiornato' } else { 'installato' }))
    $LocalId
}

# Rollback of Install-OgdMod: a mod we added goes away whole; one we updated gets its old source back (its registry
# values come back from the backup snapshot).
function Undo-OgdMod {
    if (-not (Test-Path -LiteralPath $modStateFile)) { return }
    $rec = Get-Content -LiteralPath $modStateFile -Raw -Encoding UTF8 | ConvertFrom-Json
    $sourceFile = Join-Path (Join-Path $WhDataDir 'ModsSource') ($LocalId + '.wh.cpp')
    if (-not $rec.existed) {
        $base, $sub = Split-RegPath (Join-Path $ModsRoot $LocalId)
        $base.DeleteSubKeyTree($sub, $false)
        Remove-Item -LiteralPath $sourceFile -ErrorAction SilentlyContinue
        V 'OGD Modern Retro Theme tolto da Windhawk (lo aveva installato l app)'
    } elseif ($rec.oldSource -and (Test-Path -LiteralPath $rec.oldSource)) {
        Copy-Item -LiteralPath $rec.oldSource -Destination $sourceFile -Force
        Remove-Item -LiteralPath $rec.oldSource
        V 'OGD Modern Retro Theme rimesso alla versione di prima'
    }
    # Our DLLs: removed when Windhawk has let them go; one still loaded stays (harmless, not referenced any more).
    foreach ($d in @($rec.dlls)) { if ($d) { Remove-Item -LiteralPath (Join-Path (Join-Path $WhDataDir 'Engine\Mods\64') $d) -ErrorAction SilentlyContinue } }
    Remove-Item -LiteralPath $modStateFile
}

# ---------------- actions ----------------
$code = 0
try {
    $report.WindhawkInstalled = [bool](Get-WindhawkExe) -or (Test-Key $ModsRoot)
    switch ($Action) {
        'Inspect' {
            $mods = [ordered]@{}
            foreach ($id in @($OgdMod, $StartMod, $BarMod, $ExplorerMod) + $Conflicts) {
                $real = Resolve-Mod $id
                $mods[$id] = [ordered]@{ Installed = [bool]$real; Enabled = [bool]$real -and (Get-ModEnabled $real); Key = $real }
            }
            $report.Mods = $mods
            # 2.0.0.0: only OGD Completo is needed (the app installs it); the stylers are optional.
            $report.Missing = @(@($OgdMod) | Where-Object { -not $mods[$_].Installed })
            $report.CanInstallWindhawk = [bool](Get-Command winget.exe -ErrorAction SilentlyContinue)
            $report.ConflictsOn = @($Conflicts | Where-Object { $mods[$_].Enabled })
            $report.Applied = Test-Path -LiteralPath $backupFile
            $report.SpaceInWindows = $true   # the default of the mod
            $report.ClassicMenu = $false     # true only if the mod really gives it: mod on, its part on, Windhawk running
            if ($mods[$OgdMod].Key) {
                $sk = Open-Key (Join-Path (Join-Path $ModsRoot $mods[$OgdMod].Key) 'Settings')
                if ($sk) {
                    try {
                        $report.SpaceInWindows = [int]$sk.GetValue('spazio.attivo', 1) -ne 0
                        $report.ClassicMenu = $mods[$OgdMod].Enabled -and [int]$sk.GetValue('menu.attivo', 1) -ne 0 -and [int]$sk.GetValue('menu.menuClassico', 0) -ne 0 -and (Test-WindhawkRunning)
                    } finally { $sk.Close() }
                }
            }
        }
        'Install' {
            if (-not (Test-Admin)) { throw 'servono i diritti di amministratore (impostazioni di Windhawk in HKLM)' }
            if (-not (Get-WindhawkExe)) {
                if (-not $InstallWindhawk) { $report.Error = 'WindhawkMissing'; V 'Windhawk non e installato'; $code = 2; break }
                if (-not (Install-Windhawk)) { $report.Error = 'WindhawkInstallFailed'; $code = 2; break }
            }
            if (-not (Test-WindhawkWorking)) { $report.Error = 'WindhawkNotWorking'; $code = 2; break }
            $report.WindhawkInstalled = $true
            $mk = Open-Key $ModsRoot -Create; $mk.Close()
            $applied = @(); $missing = @()
            foreach ($id in $Conflicts) {
                if ((Test-Mod $id) -and (Get-ModEnabled $id)) { Set-ModEnabled $id $false; V "spento $id (fa le stesse cose o rompe la barra)" }
            }
            # The catalog copy of OGD Completo, if the user installed it from Windhawk; else ours, installed or updated now.
            $ogd = if (Test-Mod $OgdMod) { $OgdMod } else { Install-OgdMod }
            if ($ogd) {
                # CPU and RAM go under the desktop clock; the taskbar part stays off (its text covered the taskbar buttons).
                # 2.0.0.0: the taskbar style comes from the OGD engine (part "stile"), not from Windows 11 Taskbar Styler.
                # 2.0.1.11: with "PC lento" they are off: without them the desktop clock wakes up once a minute, not every 2 seconds.
                $live = [int]((Get-ItemProperty -LiteralPath 'HKCU:\Software\OGD\RetroShell' -Name SlowPC -ErrorAction SilentlyContinue).SlowPC -ne 1)
                Set-ModSettings $ogd ([ordered]@{ 'tema' = 'app'; 'barra.attivo' = 0; 'desktop.cpu' = $live; 'desktop.ram' = $live; 'dischi.stile' = 'quadrante'; 'dischi.colore' = 'semaforo'; 'stile.attivo' = 1; 'stile.variante' = $Variante.ToLowerInvariant() }) $null
                if ($SpazioFinestre) { Set-ModSettings $ogd ([ordered]@{ 'spazio.attivo' = [int]$SpazioFinestre }) $null; V ('spazio del disco nelle finestre: ' + $(if ($SpazioFinestre -eq '1') { 'acceso' } else { 'spento' })) }
                if ($MenuClassico) {
                    $menu = [ordered]@{ 'menu.menuClassico' = [int]$MenuClassico }
                    if ($MenuClassico -eq '1') { $menu['menu.attivo'] = 1 }   # the part of the mod that holds it
                    Set-ModSettings $ogd $menu $null
                    V ('menu classico del mod: ' + $(if ($MenuClassico -eq '1') { 'acceso' } else { 'spento' }))
                }
                Set-ModEnabled $ogd $true; $applied += $ogd
                # 2.0.1.6: the Start button is back to the Windows logo: away the #OGD one left by the versions before.
                Remove-Item -LiteralPath (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Stile\ogd-start-logo.png') -Force -ErrorAction SilentlyContinue
            } else { $missing += $OgdMod }
            if (Test-Mod $StartMod) {
                Set-ModSettings $StartMod ([ordered]@{ theme = 'Windows10' }) $null
                Set-ModEnabled $StartMod $true; $applied += $StartMod
            }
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
            }
            # Taskbar on the left, as in Windows 10.
            Save-Before $AdvancedKey @('TaskbarAl')
            $k = Open-Key $AdvancedKey -Create
            try { $k.SetValue('TaskbarAl', 0, [Microsoft.Win32.RegistryValueKind]::DWord) } finally { $k.Close() }
            if (-not $NoRestart) { Send-TraySettings }
            $report.Applied = $applied; $report.Missing = $missing
            foreach ($m in $missing) { V "mod non installato, parte saltata: $m" }
            Restart-Windhawk
        }
        'Rollback' {
            $b = Get-Backup
            if (-not $b -and -not (Test-Path -LiteralPath $modStateFile)) { $report.Nothing = $true; V 'niente da ripristinare'; break }
            if (-not (Test-Admin)) { throw 'servono i diritti di amministratore (impostazioni di Windhawk in HKLM)' }
            $items = @(); if ($b) { $items = @($b.items); [array]::Reverse($items) }
            foreach ($it in $items) { Restore-Snapshot $it }
            Undo-OgdMod
            if (Test-Path -LiteralPath $backupFile) { Remove-Item -LiteralPath $backupFile }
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
