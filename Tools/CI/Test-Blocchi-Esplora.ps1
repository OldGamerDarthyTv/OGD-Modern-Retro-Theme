# OGD Modern Retro Theme - CI: the two crashes of File Explorer found on 27/12/2026 must not come back.
#  1. an error inside the click on the Start button closed explorer.exe (0xc000027b in Windows.UI.Xaml.dll);
#  2. the mod turned off or updated while the taskbar was busy for more than 5 seconds used memory already freed (0xc0000005).
# Before the fix: 1 crash out of 1, and 4 out of 5. Only on a throw-away GitHub Windows runner.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
param([int]$Giri = 5)
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Solo per GitHub Actions.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$out = Join-Path $root 'ci-out'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$fails = 0
function Check([string]$t, [bool]$ok, [string]$d = '') { if ($ok) { Write-Host "OK      $t $d" } else { Write-Host "::error::$t $d"; $script:fails++ } }
Add-Type @'
using System; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Text; using System.Threading;
public static class U {
  [DllImport("user32.dll")] static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
  [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindowW(string c, string t);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w, out uint p);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w, out R r);
  [DllImport("kernel32.dll")] static extern IntPtr OpenThread(uint a, bool i, uint t);
  [DllImport("kernel32.dll")] static extern uint SuspendThread(IntPtr t);
  [DllImport("kernel32.dll")] static extern uint ResumeThread(IntPtr t);
  delegate bool EP(IntPtr w, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr p, EP f, IntPtr l);
  [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Ri, B; }
  public static void Keys(params byte[] k) { foreach (var x in k) keybd_event(x,0,0,UIntPtr.Zero); Array.Reverse(k); Thread.Sleep(60); foreach (var x in k) keybd_event(x,0,2,UIntPtr.Zero); }
  public static R Bar() { R r; GetWindowRect(FindWindowW("Shell_TrayWnd", null), out r); return r; }
  public static void Click(int x, int y, bool right) { SetCursorPos(x,y); Thread.Sleep(150); mouse_event(right?8u:2u,0,0,0,UIntPtr.Zero); Thread.Sleep(80); mouse_event(right?16u:4u,0,0,0,UIntPtr.Zero); }
  public static uint[] BarThreads() { var s = new HashSet<uint>(); uint p; var bar = FindWindowW("Shell_TrayWnd", null); s.Add(GetWindowThreadProcessId(bar, out p)); EnumChildWindows(bar, (w,l)=>{ uint q; s.Add(GetWindowThreadProcessId(w, out q)); return true; }, IntPtr.Zero); var a = new uint[s.Count]; s.CopyTo(a); return a; }
  public static void Freeze(uint[] ids, bool on) { foreach (var i in ids) { var h = OpenThread(2,false,i); if (on) SuspendThread(h); else ResumeThread(h); } }
}
'@

$setup = Join-Path $env:RUNNER_TEMP 'windhawk_setup.exe'
Invoke-WebRequest 'https://github.com/ramensoftware/windhawk/releases/download/v1.7.3/windhawk_setup.exe' -OutFile $setup
Start-Process $setup -ArgumentList '/S' -Wait
$ps = Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe'
$mod = Join-Path $root 'Patch\WindhawkTheme.ps1'
$key = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\local@ogd-completo'
$wh = Join-Path $root 'Patch\Assets\Windhawk\ogd-completo.wh.cpp'; $js = "$root\Patch\Assets\Windhawk\ogd-completo.dll.json"
function Install([scriptblock]$edit) {
    $t = [IO.File]::ReadAllText($wh) -replace "`r`n", "`n"
    if ($edit) { $n = & $edit $t; if ($n -eq $t) { throw 'modifica di prova non applicata' }; $t = $n }
    [IO.File]::WriteAllText($wh, $t, (New-Object Text.UTF8Encoding($false)))
    $h = [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash((New-Object Text.UTF8Encoding($false)).GetBytes($t))).Replace('-', '')
    $o = Get-Content $js -Raw | ConvertFrom-Json; $o.sourceSha256 = $h; [IO.File]::WriteAllText($js, ($o | ConvertTo-Json))
    & $ps -NoProfile -ExecutionPolicy Bypass -File $mod -Action Install -ReportPath (Join-Path $out 'install.json') | Write-Host
    if ($LASTEXITCODE) { throw 'installazione non riuscita' }
    Write-Host "mod da: $((Get-Content (Join-Path $out 'install.json') -Raw | ConvertFrom-Json).ModFrom)"
}
function Mod([bool]$on) { Set-ItemProperty $key -Name Disabled -Value ([int](-not $on)) -Type DWord }
function Wait-Loaded { for ($i = 0; $i -lt 45 -and -not (Loaded); $i++) { Start-Sleep 1 }; Start-Sleep 12; Loaded }
function Loaded { @(Get-Process explorer -EA 0 | Where-Object { $_.Modules.ModuleName -like 'local@ogd-completo*' }).Count -gt 0 }
function Shell-Pid { @(Get-CimInstance Win32_Process -Filter "Name='explorer.exe'" | Where-Object { $_.CommandLine -notmatch 'factory' } | ForEach-Object ProcessId)[0] }
function Fresh([int]$wait = 12) { Get-Process explorer -EA 0 | Stop-Process -Force; for ($i = 0; $i -lt 20 -and -not (Shell-Pid); $i++) { Start-Sleep 1 }; if (-not (Shell-Pid)) { Start-Process explorer.exe }; Start-Sleep $wait }
$t0 = Get-Date
function Crashes { @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; Id = 1000; StartTime = $t0 } -EA 0 | Where-Object { $_.Properties[0].Value -match '^explorer' }) }
function Click-Start { $b = [U]::Bar(); [U]::Click(24, $b.B - 24, $false); Start-Sleep 5; [U]::Keys(0x1B) }
$original = [IO.File]::ReadAllText($wh)

# OGD Start waits on this event: here the test takes its place.
$show = New-Object Threading.EventWaitHandle($false, 'AutoReset', 'Local\OGD.RetroShell.Start.Show')

# 0. The click on Start is still taken by the mod.
Install $null; Fresh; Check 'Mod caricato' (Wait-Loaded)
Click-Start
Check 'Clic su Start: arriva a OGD Start' ($show.WaitOne(0))

# 1. An error on purpose inside the click.
Install { param($t) $t.Replace('if (!g_startOgd || !OgdStartRunning()) return;', 'throw winrt::hresult_invalid_argument();') }
Fresh; [void](Wait-Loaded); $c = (Crashes).Count; $id = Shell-Pid
1..3 | ForEach-Object { Click-Start }
Check 'Errore dentro il clic su Start: explorer.exe non cade' ((Crashes).Count -eq $c -and (Shell-Pid) -eq $id) "(cadute $((Crashes).Count - $c))"

# 2. Mod turned off with the taskbar frozen. Full page heap: memory used after it was freed is a crash at once.
[IO.File]::WriteAllText($wh, $original, (New-Object Text.UTF8Encoding($false)))
$ifeo = 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\explorer.exe'
Install $null; New-Item $ifeo -Force | Out-Null
Set-ItemProperty $ifeo GlobalFlag 0x02000000 -Type DWord; Set-ItemProperty $ifeo PageHeapFlags 3 -Type DWord
$c = (Crashes).Count; $tried = 0
1..$Giri | ForEach-Object {
    Mod $true; Start-Sleep 3; Fresh 5; if (Wait-Loaded) { $tried++ }
    $th = [U]::BarThreads(); [U]::Freeze($th, $true); Mod $false; Start-Sleep 20; [U]::Freeze($th, $false); Start-Sleep 8
    Write-Host "giro ${_}: cadute finora $((Crashes).Count - $c)"
}
Check 'Mod spento con la barra occupata: prova valida' ($tried -eq $Giri) "($tried giri su $Giri con il mod caricato)"
Check 'Mod spento con la barra occupata: explorer.exe non cade' ((Crashes).Count -eq $c) "(cadute $((Crashes).Count - $c) su $Giri)"
Crashes | ForEach-Object { Write-Host "CADUTA $($_.TimeCreated): modulo $($_.Properties[3].Value) codice $($_.Properties[6].Value)" }
Write-Host "errori: $fails"
if ($fails) { exit 1 }
