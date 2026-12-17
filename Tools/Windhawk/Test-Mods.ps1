#requires -Version 5.1
# OGD RetroShell - compiles every OGD Windhawk mod with Windhawk's own compiler (syntax and types only,
# nothing is installed or loaded). Copyright (C) 2026 #OGD Productions - GPL-3.0-or-later
param([string]$Mods = (Join-Path $PSScriptRoot '..\..\Windhawk\mods'), [string]$LinkDir)
# -LinkDir <folder>: also builds each mod into a DLL there (full link against windhawk.lib), never installed.
$ErrorActionPreference = 'Stop'
$cc = Join-Path $env:ProgramFiles 'Windhawk\Compiler'
if (-not (Test-Path (Join-Path $cc 'bin\clang++.exe'))) { throw "Compilatore di Windhawk non trovato in $cc (installa Windhawk)." }
$flags = @(Get-Content (Join-Path $cc 'compile_flags.txt') | Where-Object { $_ })
$fail = 0
foreach ($f in Get-ChildItem -LiteralPath $Mods -Filter '*.wh.cpp') {
    $text = Get-Content -LiteralPath $f.FullName -Raw
    $opts = @(); if ($text -match '(?m)^//\s*@compilerOptions\s+(.+)$') { $opts = $Matches[1].Trim() -split '\s+' | Where-Object { $_ -notlike '-l*' } }
    $out = & (Join-Path $cc 'bin\clang++.exe') @flags -I (Join-Path $cc 'include') @opts -fsyntax-only -Wall $f.FullName 2>&1
    $err = @($out | Where-Object { $_ -match ' error: ' })
    $warn = @($out | Where-Object { $_ -match ' warning: ' })
    if ($LASTEXITCODE -ne 0 -or $err.Count) { $fail++; Write-Host ("  !!   {0}: {1} errori" -f $f.Name, $err.Count) -ForegroundColor Red; $out | Select-Object -First 30 | ForEach-Object { Write-Host "       $_" } }
    else { Write-Host ("  OK   {0} ({1} avvisi)" -f $f.Name, $warn.Count) -ForegroundColor Green; $warn | Select-Object -First 10 | ForEach-Object { Write-Host "       $_" } }
    if ($LinkDir -and $err.Count -eq 0) {
        $lib = @(Get-ChildItem (Join-Path $env:ProgramFiles 'Windhawk\Engine') -Recurse -Filter 'windhawk.lib' | Where-Object { $_.DirectoryName -like '*\64' })[0].FullName
        $id = $f.Name -replace '\.wh\.cpp$', ''
        $libs = @(); if ($text -match '(?m)^//\s*@compilerOptions\s+(.+)$') { $libs = $Matches[1].Trim() -split '\s+' }
        $lflags = $flags | Where-Object { $_ -ne '-DWH_EDITING' }
        New-Item -ItemType Directory -Path $LinkDir -Force | Out-Null
        $dll = Join-Path $LinkDir ($id + '.dll')
        $out = & (Join-Path $cc 'bin\clang++.exe') @lflags -I (Join-Path $cc 'include') ('-DWH_MOD_ID=L"' + $id + '"') '-DWH_MOD_VERSION=L"1.0.0"' -O2 -shared -o $dll $f.FullName -x none $lib @libs 2>&1
        if ($LASTEXITCODE -ne 0) { $fail++; Write-Host ("  !!   {0}: collegamento fallito" -f $f.Name) -ForegroundColor Red; $out | Select-Object -First 8 | ForEach-Object { Write-Host ("       " + ([string]$_).Substring(0, [Math]::Min(300, ([string]$_).Length))) } }
        else { Write-Host ("  OK   {0} -> DLL di {1:N0} KB" -f $f.Name, ((Get-Item $dll).Length / 1KB)) -ForegroundColor Green }
    }
}
exit $fail
