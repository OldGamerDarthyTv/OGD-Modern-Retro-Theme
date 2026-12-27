# TEMPORARY (branch claude/blocchi-esplora-risorse): tries to reproduce the crashes of explorer.exe on a GitHub runner.
param([Parameter(Mandatory)][string]$Prova, [int]$Giri = 5)
$ErrorActionPreference = 'Stop'
if (-not $env:GITHUB_ACTIONS) { throw 'Solo per GitHub Actions.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$out = Join-Path $root 'ci-out'; New-Item -ItemType Directory -Path $out -Force | Out-Null
$dumps = Join-Path $out 'dump'; New-Item -ItemType Directory -Path $dumps -Force | Out-Null
$wer = 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting\LocalDumps\explorer.exe'
New-Item $wer -Force | Out-Null
Set-ItemProperty $wer DumpFolder $dumps -Type ExpandString; Set-ItemProperty $wer DumpType 1 -Type DWord; Set-ItemProperty $wer DumpCount 10 -Type DWord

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
    Set-ItemProperty "$key\Settings" -Name 'stile.albero' -Value 1 -Type DWord
}
function Mod([bool]$on) { Set-ItemProperty $key -Name Disabled -Value ([int](-not $on)) -Type DWord }
function Loaded { @(Get-Process explorer -EA 0 | Where-Object { $_.Modules.ModuleName -like 'local@ogd-completo*' }).Count -gt 0 }
function Shell-Pid { @(Get-CimInstance Win32_Process -Filter "Name='explorer.exe'" | Where-Object { $_.CommandLine -notmatch 'factory' } | ForEach-Object ProcessId)[0] }
function Fresh([int]$wait = 12) { Get-Process explorer -EA 0 | Stop-Process -Force; for ($i = 0; $i -lt 20 -and -not (Shell-Pid); $i++) { Start-Sleep 1 }; if (-not (Shell-Pid)) { Start-Process explorer.exe }; Start-Sleep $wait }
function Notes([int]$id) { $f = Join-Path $env:LOCALAPPDATA "OGD\RetroShell\Stile\albero-explorer-$id.txt"; if (Test-Path $f) { (@(Get-Content $f | Where-Object { $_ -like '#*' }) -join ' | ') } else { 'nessun collegamento' } }
$t0 = Get-Date
function Crashes { @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; Id = 1000; StartTime = $t0 } -EA 0 | Where-Object { $_.Properties[0].Value -match '^explorer' }) }
function Use-Desktop {
    [U]::Keys(0x5B); Start-Sleep -m 900; [U]::Keys(0x1B); Start-Sleep -m 300                 # Start
    [U]::Keys(0x5B, 0x41); Start-Sleep -m 900; [U]::Keys(0x1B); Start-Sleep -m 300           # quick settings
    [U]::Keys(0x5B, 0x4E); Start-Sleep -m 900; [U]::Keys(0x1B); Start-Sleep -m 300           # notifications
    [U]::Keys(0x5B, 0x42); Start-Sleep -m 300; [U]::Keys(0x0D); Start-Sleep -m 700; [U]::Keys(0x1B)  # hidden icons
    [U]::Keys(0x5B, 0x09); Start-Sleep -m 1200; [U]::Keys(0x1B); Start-Sleep -m 300          # task view
    $b = [U]::Bar(); [U]::Click([int](($b.L + $b.Ri) / 2), $b.B - 20, $true); Start-Sleep -m 700; [U]::Keys(0x1B)  # taskbar menu
    1..2 | ForEach-Object { Start-Process explorer.exe 'C:\Windows'; Start-Sleep -m 1500 }
    [U]::Click([int](($b.L + $b.Ri) / 2), $b.B - 20, $false); Start-Sleep -m 500
    $s = New-Object -ComObject Shell.Application; @($s.Windows()) | ForEach-Object { try { $_.Quit() } catch { } }; Start-Sleep -m 700
}
$script:n = 0
function Round([string]$what, [scriptblock]$body) {
    $c = (Crashes).Count; & $body; Start-Sleep 5; $new = (Crashes).Count - $c; $script:n += $new
    Write-Host ("RISULTATO {0}: cadute {1} | pid {2} | {3}" -f $what, $new, (Shell-Pid), (Notes (Shell-Pid)))
}
switch ($Prova) {
    'senza-mod' { Install $null; Mod $false; Fresh; 1..$Giri | ForEach-Object { Round "senza mod, giro $_" { Use-Desktop } } }
    'primo-collegamento' { Install $null; 1..$Giri | ForEach-Object { Mod $false; Start-Sleep 6; Fresh; Round "Esplora risorse usato e poi mod acceso, giro $_" { Use-Desktop; Use-Desktop; Mod $true; Start-Sleep 15; Write-Host "  caricato: $(Loaded)" } } }
    'collegamento-durante' { Install $null; 1..$Giri | ForEach-Object { Mod $false; Start-Sleep 6; Fresh; Round "mod acceso mentre si usa il desktop, giro $_" { Use-Desktop; Mod $true; Use-Desktop; Start-Sleep 5 } } }
    'avvio' { Install $null; 1..($Giri * 2) | ForEach-Object { Round "avvio con il mod, giro $_" { Fresh 3; Use-Desktop } } }
    'uso-e-temi' {
        Install $null; Fresh
        $sk = 'HKCU:\Software\OGD\RetroShell\Skin'; if (-not (Test-Path $sk)) { New-Item $sk -Force | Out-Null }
        1..$Giri | ForEach-Object { Round "uso con cambi di tema, giro $_" { foreach ($t in 'win8', 'win7', 'winxp', 'win10') { Set-ItemProperty $sk Skin $t; Use-Desktop } } }
    }
    'errore-nel-clic' {
        Install { param($t) $t.Replace('if (!g_startOgd || !OgdStartRunning()) return;', 'throw winrt::hresult_invalid_argument();') }
        Fresh; Round 'errore dentro il gestore del clic su Start' { $b = [U]::Bar(); [U]::Click(24, $b.B - 24, $false); Start-Sleep 8 }
    }
    'spento-con-barra-occupata' {
        $ifeo = 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\explorer.exe'
        Install $null; New-Item $ifeo -Force | Out-Null
        Set-ItemProperty $ifeo GlobalFlag 0x02000000 -Type DWord; Set-ItemProperty $ifeo PageHeapFlags 3 -Type DWord   # full page heap: use after free = crash at once
        1..$Giri | ForEach-Object {
            Mod $true; Start-Sleep 5; Fresh 30
            Round "mod spento con la barra ferma 20 secondi, giro $_" { $th = [U]::BarThreads(); [U]::Freeze($th, $true); Mod $false; Start-Sleep 20; [U]::Freeze($th, $false); Start-Sleep 10 }
        }
    }
}
$cdb = 'C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe'
Crashes | Select-Object -First 4 | ForEach-Object { Write-Host "CADUTA $($_.TimeCreated): modulo $($_.Properties[3].Value) codice $($_.Properties[6].Value) offset $($_.Properties[7].Value)" }
Get-ChildItem $dumps -Filter *.dmp | Select-Object -First 3 | ForEach-Object {
    Write-Host "=== $($_.Name) $([int]($_.Length / 1KB)) KB"
    if (Test-Path $cdb) { & $cdb -y 'srv*C:\sym*https://msdl.microsoft.com/download/symbols' -z $_.FullName -c '.ecxr;kc 30;!analyze -v;q' 2>&1 | Select-Object -Last 220 | ForEach-Object { "$_" } | Write-Host }
    else { Write-Host 'cdb non presente' }
}
Write-Host "TOTALE CADUTE $Prova = $script:n"
