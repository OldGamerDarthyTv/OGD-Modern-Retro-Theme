# OGD RetroShell - CI: OGD Start (built just before in Patch\Start) - self-test, Install, Rollback.
# Only on a throw-away GitHub Windows runner.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Solo per GitHub Actions.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$patch = Join-Path $root 'Patch'
$out = Join-Path $root 'ci-out'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$fails = 0
function Check([string]$t, [bool]$ok, [string]$d = '') { if ($ok) { Write-Host "OK      $t $d" } else { Write-Host "::error::$t $d"; $script:fails++ } }

$exe = Join-Path $patch 'Start\OGD-Start.exe'
Check 'Programma compilato in Patch\Start' (Test-Path $exe)

# 1. Self-test of the program: categories, settings links, real app list from shell:AppsFolder, windows built.
$st = Join-Path $out 'ogd-start-selftest.json'
$env:OGD_START_LIVE = '1'   # 22/12/2026: a real click outside the menu must close it (CI only: it moves the mouse)
$p = Start-Process -FilePath $exe -ArgumentList @('--selftest', ('"' + $st + '"')) -PassThru -Wait
$env:OGD_START_LIVE = $null
Check 'Self-test OGD Start' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"
if (Test-Path $st) { Get-Content $st -Raw | Write-Host }

# 2. Install without starting it (no desktop session to show a menu on the runner).
$ps = if ($env:OGD_TEST_PS -eq '7') { (Get-Command pwsh.exe).Source } else { Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe' }
$rep = Join-Path $out 'start-install.json'
& $ps -NoProfile -ExecutionPolicy Bypass -File (Join-Path $patch 'OgdStart.ps1') -Action Install -NoStart -ReportPath $rep | Write-Host
Check 'Install: uscita 0' ($LASTEXITCODE -eq 0) "(exit $LASTEXITCODE)"
$j = Get-Content $rep -Raw | ConvertFrom-Json
Check 'Install: nessun errore' (-not $j.Error) ([string]$j.Error)
$bin = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Start\bin'
Check 'Install: programma copiato' (Test-Path (Join-Path $bin 'OGD-Start.exe'))
Check 'Install: icone copiate' (Test-Path (Join-Path $bin 'icons\Modern\Comandi\Impostazioni.ico'))
$run = (Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -ErrorAction SilentlyContinue).'OGD RetroShell - OGD Start'
Check 'Install: avvio automatico (Run)' ([bool]$run) ([string]$run)
$lnk = Join-Path ([Environment]::GetFolderPath('Programs')) 'OGD Modern Retro Theme\Impostazioni OGD.lnk'
Check 'Install: collegamento Impostazioni OGD' (Test-Path $lnk)

$pcVerb = 'HKCU:\Software\Classes\CLSID\{20D04FE0-3AEA-1069-A2D8-08002B30309D}\shell\OGD.Proprieta'
Check 'Install: voce Proprieta del computer su Questo PC' (Test-Path (Join-Path $pcVerb 'command'))

# 3. The installed copy finds its icons (self-test again from the installed folder).
$st2 = Join-Path $out 'ogd-start-selftest-installato.json'
$p = Start-Process -FilePath (Join-Path $bin 'OGD-Start.exe') -ArgumentList @('--selftest', ('"' + $st2 + '"')) -PassThru -Wait
Check 'Self-test della copia installata' ($p.ExitCode -eq 0) "(exit $($p.ExitCode))"

# 4. Rollback: everything gone, categories kept.
& $ps -NoProfile -ExecutionPolicy Bypass -File (Join-Path $patch 'OgdStart.ps1') -Action Rollback -ReportPath (Join-Path $out 'start-rollback.json') | Write-Host
Check 'Rollback: uscita 0' ($LASTEXITCODE -eq 0)
Check 'Rollback: programma tolto' (-not (Test-Path $bin))
$run = (Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -ErrorAction SilentlyContinue).'OGD RetroShell - OGD Start'
Check 'Rollback: avvio automatico tolto' (-not $run)
Check 'Rollback: collegamenti tolti' (-not (Test-Path $lnk))
Check 'Rollback: voce su Questo PC tolta' (-not (Test-Path $pcVerb))

# 5. One OGD-Start.exe for everything (27/12/2026): menu, drive bars and the two windows in one process. Here it really runs.
$feat = 'HKCU:\Software\OGD\RetroShell\Start'; $runK = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$exeIn = Join-Path $bin 'OGD-Start.exe'; $bars = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\DriveBars'
function Mod([string]$script, [string]$action) {
    $f = Join-Path $out 'uno.json'
    & $ps -NoProfile -ExecutionPolicy Bypass -File (Join-Path $patch $script) -Action $action -ReportPath $f | Write-Host
    $r = Get-Content $f -Raw | ConvertFrom-Json; Check "$script ${action}: nessun errore" ($LASTEXITCODE -eq 0 -and -not $r.Error) ([string]$r.Error); $r
}
function Procs { @(Get-CimInstance Win32_Process -Filter "Name='OGD-Start.exe'") }
function One([string]$when) { Start-Sleep 2; $p = Procs; Check "${when}: un solo OGD-Start.exe" ($p.Count -eq 1 -and $p[0].ExecutablePath -eq $exeIn) "($($p.Count): $(($p | ForEach-Object CommandLine) -join ' | '))" }
function Ev([string]$n) { $h = $null; $ok = [Threading.EventWaitHandle]::TryOpenExisting("Local\OGD.RetroShell.Start.$n", [ref]$h); if ($ok) { $h.Dispose() }; $ok }
function Drawn { for ($i = 0; $i -lt 30 -and -not (Test-Path (Join-Path $bars 'stato.json')); $i++) { Start-Sleep 1 }; Test-Path (Join-Path $bars 'stato.json') }
Add-Type 'using System; using System.Text; using System.Runtime.InteropServices; public static class W { delegate bool P(IntPtr h, IntPtr l); [DllImport("user32.dll")] static extern bool EnumWindows(P p, IntPtr l); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h); [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint p); public static int Count(uint pid) { int n = 0; EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid && IsWindowVisible(h)) n++; return true; }, IntPtr.Zero); return n; } }'

# A PC of the versions before: second copy in DriveBars\bin with its own Run entry.
$null = Mod 'OgdStart.ps1' 'Install'
New-Item -ItemType Directory -Path (Join-Path $bars 'bin') -Force | Out-Null
Copy-Item (Join-Path $patch 'Start\*') (Join-Path $bars 'bin') -Recurse -Force
Set-ItemProperty $runK -Name 'OGD RetroShell - Barre dischi' -Value ('"' + (Join-Path $bars 'bin\OGD-Start.exe') + '" --barre-dischi')
$r = Mod 'DriveBars.ps1' 'Inspect'; Check 'Vecchia seconda copia: riconosciuta' ($r.Installed -eq $true)
$null = Mod 'OgdStart.ps1' 'Update'   # 2.0.1.11: what the setup does by itself
Check 'Aggiornamento: seconda copia tolta' (-not (Test-Path (Join-Path $bars 'bin')))
Check 'Aggiornamento: un solo avvio automatico' (-not (Get-ItemProperty $runK -Name 'OGD RetroShell - Barre dischi' -ErrorAction SilentlyContinue))
Check 'Aggiornamento: barre ancora accese' ((Get-ItemProperty $feat).DriveBars -eq 1)
One 'Dopo l aggiornamento'; Check 'Aggiornamento: barre disegnate' (Drawn)

$null = Mod 'DriveBars.ps1' 'Install'; One 'Menu e barre'; Check 'Menu e barre: barre disegnate' (Drawn); Check 'Menu e barre: menu attivo' (Ev 'Show')
$id = (Procs)[0].ProcessId; $w0 = [W]::Count($id)
foreach ($a in '--impostazioni', '--proprieta') { $p = Start-Process $exeIn -ArgumentList $a -PassThru; Check "${a}: passa la richiesta e si chiude" ($p.WaitForExit(15000)); Start-Sleep 3 }
One 'Con le due finestre aperte'; Check 'Le due finestre sono del programma residente' ((Procs)[0].ProcessId -eq $id -and [W]::Count($id) -eq $w0 + 2) "(finestre: $w0 -> $([W]::Count($id)))"
$null = Mod 'DriveBars.ps1' 'Rollback'; One 'Barre tolte'; Check 'Barre tolte: il menu resta, stesso processo' ((Ev 'Show') -and (Procs)[0].ProcessId -eq $id)
Check 'Barre tolte: icone originali rimesse' (-not (Test-Path (Join-Path $bars 'stato.json')))
# 2.0.1.12: after "Usa lo Start di Windows" there must be a way back: the shortcut, Applica, and the engine (Test-Engine). The setup keeps the choice.
function Choice { (Get-ItemProperty $feat).StartWindows }
Set-ItemProperty $feat StartWindows 1 -Type DWord; $null = Mod 'OgdStart.ps1' 'Update'; One 'Scelto lo Start di Windows, aggiornato dal setup'
Check 'Start di Windows: il setup rispetta la scelta' ((Choice) -eq 1); $r = Mod 'OgdStart.ps1' 'Inspect'; Check 'Start di Windows: lo stato lo dice' ($r.WindowsChosen -eq $true)
$l = (New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path (Split-Path $lnk) 'OGD Start.lnk'))
$p = Start-Process $l.TargetPath -ArgumentList $l.Arguments -PassThru; Check 'Collegamento OGD Start: passa la richiesta e si chiude' ($p.WaitForExit(15000)); One 'Tornati a OGD Start'
Check 'Collegamento OGD Start: torna il nostro' ((Choice) -eq 0)
Check 'Collegamento OGD Start: lo sa anche il programma gia aperto' ([bool]((Get-Content (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Start\ogd-start.log') -Tail 20) -match 'scelto di nuovo OGD Start'))
Set-ItemProperty $feat StartWindows 1 -Type DWord; Start-Sleep 1
# The resident program must know of the choice as if made in its own menu: start it again, then the event of Shift+click.
$null = Mod 'OgdStart.ps1' 'Update'; One 'Di nuovo lo Start di Windows'; Check 'Maiusc+clic: la scelta di partenza e Windows' ((Choice) -eq 1)
$h = [Threading.EventWaitHandle]::OpenExisting('Local\OGD.RetroShell.Start.Show'); [void]$h.Set(); $h.Dispose(); Start-Sleep 3; Check 'Maiusc+clic sul pulsante Start: resta il nostro' ((Choice) -eq 0)
Set-ItemProperty $feat StartWindows 1 -Type DWord; $null = Mod 'OgdStart.ps1' 'Install'; Check 'Applica con OGD Start: torna il nostro' ((Choice) -eq 0)

$null = Mod 'DriveBars.ps1' 'Install'; $null = Mod 'OgdStart.ps1' 'Rollback'; One 'Menu tolto'
Check 'Menu tolto: le barre restano' (Drawn); Check 'Menu tolto: il clic su Start resta a Windows' (-not (Ev 'Show'))
$r = Mod 'OgdStart.ps1' 'Inspect'; Check 'Menu tolto: Inspect lo dice' ($r.Installed -eq $false)
$null = Mod 'DriveBars.ps1' 'Rollback'; Start-Sleep 2
Check 'Tolto tutto: nessun processo' ((Procs).Count -eq 0); Check 'Tolto tutto: programma tolto' (-not (Test-Path $bin))
$null = Mod 'DriveBars.ps1' 'Install'; One 'Solo barre'; Check 'Solo barre: niente menu' (-not (Ev 'Show'))
$null = Mod 'OgdStart.ps1' 'Update'; One 'Solo barre, aggiornato dal setup'; Check 'Solo barre, aggiornato: niente menu' (-not (Ev 'Show'))
$null = Mod 'DriveBars.ps1' 'Rollback'; Check 'Solo barre tolte: programma tolto' (-not (Test-Path $bin))
$null = Mod 'OgdStart.ps1' 'Update'; Check 'Niente acceso: il setup non accende niente' (-not (Test-Path $bin) -and (Procs).Count -eq 0)
$log = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Start\ogd-start.log'; if (Test-Path $log) { Get-Content $log -Tail 80 | Write-Host }

Write-Host ("errori: {0}" -f $fails)
if ($fails) { exit 1 }
