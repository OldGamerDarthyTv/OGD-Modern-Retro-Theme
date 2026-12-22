#requires -Version 5.1
# OGD Modern Retro Theme - builds the ready-made copy of the mod (Patch\Assets\Windhawk\ogd-completo.dll).
# Windhawk 2.0 comes without a compiler unless the user adds the development tools: there the app installs this copy.
# The C++ runtime is linked inside, so the DLL does not depend on the libc++ of a given Windhawk version.
# ogd-completo.dll.json records the hash of the source it was built from: the app and the CI refuse a stale copy.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
param([string]$WindhawkDir = (Join-Path $env:ProgramFiles 'Windhawk'))
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$dir = Join-Path $root 'Patch\Assets\Windhawk'
$srcFile = Join-Path $dir 'ogd-completo.wh.cpp'
$cc = Join-Path $WindhawkDir 'Compiler'
$clang = Join-Path $cc 'bin\clang++.exe'
if (-not (Test-Path -LiteralPath $clang)) { throw "compilatore di Windhawk non trovato in $cc" }
$lib = Get-ChildItem -LiteralPath (Join-Path $WindhawkDir 'Engine') -Recurse -Filter 'windhawk.lib' | Where-Object { $_.Directory.Name -eq '64' } | Sort-Object FullName -Descending | Select-Object -First 1
$src = [IO.File]::ReadAllText($srcFile) -replace "`r`n", "`n"
$version = [regex]::Match($src, '(?m)^// @version\s+(\S+)').Groups[1].Value
$opts = [regex]::Match($src, '(?m)^// @compilerOptions\s+(.+?)\s*$').Groups[1].Value -split '\s+'
$tmp = Join-Path ([IO.Path]::GetTempPath()) ('ogd-mod-' + [guid]::NewGuid().ToString('N')); New-Item -ItemType Directory -Path $tmp | Out-Null
try {
    # The macros go in a header: quotes on a command line differ between PowerShell 5.1 and 7.
    $utf8 = New-Object Text.UTF8Encoding($false)
    [IO.File]::WriteAllText((Join-Path $tmp 'id.h'), "#define WH_MOD_ID L`"local@ogd-completo`"`n#define WH_MOD_VERSION L`"$version`"`n", $utf8)
    [IO.File]::WriteAllText((Join-Path $tmp 'mod.wh.cpp'), $src, $utf8)
    $dll = Join-Path $dir 'ogd-completo.dll'
    $a = @('-std=c++23', '-O2', '-shared', '-s', '-static', '-DUNICODE', '-D_UNICODE', '-DWINVER=0x0A00', '-D_WIN32_WINNT=0x0A00', '-D_WIN32_IE=0x0A00',
        '-DNTDDI_VERSION=0x0A000008', '-D__USE_MINGW_ANSI_STDIO=0', '-DWH_MOD', '-include', (Join-Path $tmp 'id.h'), '-include', 'windhawk_api.h',
        '-target', 'x86_64-w64-mingw32', $lib.FullName, '-x', 'c++', (Join-Path $tmp 'mod.wh.cpp'), '-x', 'none', '-Wl,--export-all-symbols', '-o', $dll) + $opts
    $ErrorActionPreference = 'Continue'
    $out = & $clang @a 2>&1; $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ($code -ne 0) { $out | Select-Object -First 30 | ForEach-Object { [string]$_ }; throw "compilazione non riuscita ($code)" }
    $sha = [Security.Cryptography.SHA256]::Create()
    $hash = [BitConverter]::ToString($sha.ComputeHash($utf8.GetBytes($src))).Replace('-', '')
    $info = [ordered]@{ version = $version; sourceSha256 = $hash; dllSha256 = (Get-FileHash -LiteralPath $dll).Hash; engine = $lib.Directory.Parent.Name }
    [IO.File]::WriteAllText($dll + '.json', ($info | ConvertTo-Json) + "`n", $utf8)
    "ogd-completo.dll {0}: {1:N0} KB, compilata con Windhawk {2}" -f $version, ((Get-Item -LiteralPath $dll).Length / 1KB), $info.engine
} finally { Remove-Item -LiteralPath $tmp -Recurse -Force }
