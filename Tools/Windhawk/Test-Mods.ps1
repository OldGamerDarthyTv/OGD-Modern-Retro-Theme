#requires -Version 5.1
# OGD RetroShell - compiles every OGD Windhawk mod with Windhawk's own compiler (syntax and types only,
# nothing is installed or loaded). Copyright (C) 2026 #OGD Productions - GPL-3.0-or-later
param([string]$Mods = (Join-Path $PSScriptRoot '..\..\Windhawk\mods'))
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
}
exit $fail
