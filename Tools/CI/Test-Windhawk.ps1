# OGD Modern Retro Theme - CI: the mod with a real Windhawk, on a throw-away GitHub Windows runner.
# Installs the official Windhawk of the given release tag, then the app's module: Install -> check -> theme switch -> Rollback.
# 2.0 comes without a compiler: there the ready-made copy of the mod must be used.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
param([Parameter(Mandatory)][string]$Tag)
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Solo per GitHub Actions: installa davvero Windhawk.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$out = Join-Path $root 'ci-out'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$fails = 0
function Check([string]$t, [bool]$ok, [string]$d = '') { if ($ok) { Write-Host "OK      $t $d" } else { Write-Host "::error::$t $d"; $script:fails++ } }

# The ready-made copy must come from the source in the repository.
$assets = Join-Path $root 'Patch\Assets\Windhawk'
$src = [IO.File]::ReadAllText((Join-Path $assets 'ogd-completo.wh.cpp')) -replace "`r`n", "`n"
$hash = [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash((New-Object Text.UTF8Encoding($false)).GetBytes($src))).Replace('-', '')
$info = Get-Content (Join-Path $assets 'ogd-completo.dll.json') -Raw | ConvertFrom-Json
Check 'Copia pronta: dal sorgente attuale (altrimenti: Tools\Windhawk\Compila-Mod.ps1)' ($info.sourceSha256 -eq $hash)
Check 'Copia pronta: file intatto' ($info.dllSha256 -eq (Get-FileHash (Join-Path $assets 'ogd-completo.dll')).Hash)

$setup = Join-Path $env:RUNNER_TEMP 'windhawk_setup.exe'
Invoke-WebRequest "https://github.com/ramensoftware/windhawk/releases/download/$Tag/windhawk_setup.exe" -OutFile $setup
$p = Start-Process $setup -ArgumentList '/S' -PassThru
if (-not $p.WaitForExit(300000)) { throw 'il setup di Windhawk non finisce' }
$dir = Join-Path $env:ProgramFiles 'Windhawk'
for ($i = 0; $i -lt 60 -and -not (Test-Path (Join-Path $dir 'windhawk.exe')); $i++) { Start-Sleep 1 }
Check "Windhawk $Tag installato" (Test-Path (Join-Path $dir 'windhawk.exe')) "(setup $($p.ExitCode))"
$compiler = Test-Path (Join-Path $dir 'Compiler\bin\clang++.exe')
Write-Host "versione $((Get-Item (Join-Path $dir 'windhawk.exe')).VersionInfo.ProductVersion), compilatore: $compiler"
Get-ChildItem $dir | ForEach-Object { Write-Host "  $($_.Name)" }
if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) { Start-Process explorer.exe; Start-Sleep 5 }

$ps = Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'
$mod = Join-Path $root 'Patch\WindhawkTheme.ps1'; $rep = Join-Path $out "windhawk-$Tag.json"
& $ps -NoProfile -ExecutionPolicy Bypass -File $mod -Action Install -ReportPath $rep | Write-Host
Check 'Install: uscita 0' ($LASTEXITCODE -eq 0) "(exit $LASTEXITCODE)"
$j = Get-Content $rep -Raw | ConvertFrom-Json
Check 'Install: nessun errore' (-not $j.Error) ([string]$j.Error)
Check 'Install: provenienza giusta del mod' ($j.ModFrom -eq $(if ($compiler) { 'compilatore' } else { 'copia pronta' })) ([string]$j.ModFrom)
$key = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\local@ogd-completo'
Check 'Mod registrato e acceso' ((Test-Path $key) -and (Get-ItemProperty $key).Disabled -eq 0)

# Really loaded by Windhawk in File Explorer.
function Loaded { @(Get-Process explorer -ErrorAction SilentlyContinue | Where-Object { $_.Modules.ModuleName -like 'local@ogd-completo*' }).Count -gt 0 }
for ($i = 0; $i -lt 60 -and -not (Loaded); $i++) { Start-Sleep 1 }
Check 'Mod caricato in explorer.exe' (Loaded)
$cli = Join-Path $dir 'windhawk-cli.exe'
if (Test-Path $cli) { & $cli mod list 2>&1 | Out-String | Write-Host }

# Theme switch with the mod loaded: File Explorer must stay alive.
$ids = @(Get-Process explorer | ForEach-Object Id)
$sk = 'HKCU:\Software\OGD\RetroShell\Skin'; if (-not (Test-Path $sk)) { New-Item $sk -Force | Out-Null }
foreach ($t in 'win8', 'win7', 'winxp', 'win10', 'winxp') { Set-ItemProperty $sk -Name Skin -Value $t; Start-Sleep 2 }
Check 'Cambio tema: explorer.exe ancora vivo' (@($ids | Where-Object { Get-Process -Id $_ -ErrorAction SilentlyContinue }).Count -eq $ids.Count)
Remove-ItemProperty $sk -Name Skin

& $ps -NoProfile -ExecutionPolicy Bypass -File $mod -Action Rollback -ReportPath (Join-Path $out "windhawk-$Tag-rollback.json") | Write-Host
Check 'Rollback: uscita 0' ($LASTEXITCODE -eq 0)
Check 'Rollback: mod tolto' (-not (Test-Path $key))
# The DLL may stay in memory, idle, until explorer.exe restarts: on purpose (see TapFactory in ogd-stile.wh.cpp, crash of
# 17/12/2026). What matters is that explorer.exe survives the mod being taken away.
Start-Sleep 15
Check 'Rollback: explorer.exe ancora vivo' (@($ids | Where-Object { Get-Process -Id $_ -ErrorAction SilentlyContinue }).Count -eq $ids.Count) "(DLL ancora in memoria, ferma: $(Loaded))"
Write-Host "errori: $fails"
if ($fails) { exit 1 }
