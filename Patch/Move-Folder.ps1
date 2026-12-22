# OGD Modern Retro Theme - 2.0.1.2: the program folder has a new name. Wallpaper, recent wallpapers, saved themes, saved
# originals and pinned shortcuts of THIS user that point into the old folder are changed to the new one. Nothing else is touched.
# Run by the setup as the user, after the folder has been renamed. Windows PowerShell 5.1.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
param([Parameter(Mandatory)][string]$Old, [Parameter(Mandatory)][string]$New)
$ErrorActionPreference = 'Stop'
$Old = $Old.TrimEnd('\'); $New = $New.TrimEnd('\')
if ($Old.Length -lt 8 -or $New.Length -lt 8 -or $Old -eq $New) { exit 2 }
$logDir = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell'
[void](New-Item -ItemType Directory -Path $logDir -Force)
$log = Join-Path $logDir 'cambio-cartella.log'
$script:bad = 0
function Say([string]$t) { Add-Content -LiteralPath $log -Value ('{0:yyyy-MM-dd HH:mm:ss} {1}' -f (Get-Date), $t) -Encoding UTF8 }
function Try-Do([string]$what, [scriptblock]$do) { try { & $do } catch { $script:bad++; Say "ERRORE $what : $($_.Exception.Message)" } }
function Test-Old([string]$p) { $p -and $p.StartsWith($Old + '\', [StringComparison]::OrdinalIgnoreCase) }
function Get-New([string]$p) { $New + $p.Substring($Old.Length) }
Say "== $Old -> $New"

# Wallpaper on screen, monitor by monitor: read it before changing the registry.
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
namespace OgdMove {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
  [ComImport, Guid("B92B56A9-8B55-4E14-9A89-0199BBB6F93B"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
  public interface IDesktopWallpaper {
    void SetWallpaper([MarshalAs(UnmanagedType.LPWStr)] string monitor, [MarshalAs(UnmanagedType.LPWStr)] string file);
    [return: MarshalAs(UnmanagedType.LPWStr)] string GetWallpaper([MarshalAs(UnmanagedType.LPWStr)] string monitor);
    [return: MarshalAs(UnmanagedType.LPWStr)] string GetMonitorDevicePathAt(uint index);
    uint GetMonitorDevicePathCount();
  }
  public static class Desk {
    public static IDesktopWallpaper New() { return (IDesktopWallpaper)Activator.CreateInstance(Type.GetTypeFromCLSID(new Guid("C2CF3110-460E-4FC1-B9D0-8A1C0C9CC4BD"))); }
    public static string[] Read() {
      var d = New(); uint n = d.GetMonitorDevicePathCount(); var r = new string[n * 2];
      for (uint i = 0; i < n; i++) { r[i * 2] = d.GetMonitorDevicePathAt(i); r[i * 2 + 1] = r[i * 2] == "" ? "" : d.GetWallpaper(r[i * 2]); }
      return r;
    }
    public static void Write(string monitor, string file) { New().SetWallpaper(monitor, file); }
  }
}
'@
$screens = @()
Try-Do 'lettura dello sfondo' { $script:screens = @([OgdMove.Desk]::Read()) }

# The recent wallpapers as copied by the setup before renaming the folder (Explorer drops the files it no longer finds).
$histKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Wallpapers'
$copyKey = 'HKCU:\Software\OGD\RetroShell\SfondiRecentiPrima'
$recent = [ordered]@{}
$from = if (Test-Path $copyKey) { $copyKey } else { $histKey }
if (Test-Path $from) {
    $h = Get-Item $from
    foreach ($n in $h.GetValueNames() | Where-Object { $_ -like 'BackgroundHistoryPath*' }) { $v = [string]$h.GetValue($n); $recent[$n] = if (Test-Old $v) { Get-New $v } else { $v } }
}
# Registry: only string values that start with the old folder.
$keys = @('HKCU:\Control Panel\Desktop', 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Wallpapers')
$desks = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\VirtualDesktops\Desktops'
if (Test-Path $desks) { $keys += @(Get-ChildItem $desks | ForEach-Object { $_.PSPath }) }
foreach ($k in $keys) {
    if (-not (Test-Path $k)) { continue }
    $item = Get-Item $k
    foreach ($n in $item.GetValueNames()) {
        $v = $item.GetValue($n)
        if ($v -is [string] -and (Test-Old $v)) { Try-Do "$k $n" { Set-ItemProperty -Path $k -Name $n -Value (Get-New $v); Say "registro: $($item.Name) [$n] $v" } }
    }
}

# Themes and saved originals: text files, the rest of each file stays byte for byte.
$files = @(Get-ChildItem (Join-Path $env:LOCALAPPDATA 'Microsoft\Windows\Themes') -Recurse -File -Filter *.theme -ErrorAction SilentlyContinue) +
         @(Get-ChildItem (Join-Path $env:LOCALAPPDATA 'OGD\RetroShell') -Recurse -File -Filter *.json -ErrorAction SilentlyContinue | Where-Object { $_.Length -lt 5MB })
$pairs = @(@("$Old\", "$New\"), @("$Old\".Replace('\', '\\'), "$New\".Replace('\', '\\')))
foreach ($f in $files) {
    Try-Do $f.FullName {
        $b = [IO.File]::ReadAllBytes($f.FullName)
        $utf16 = $b.Length -ge 2 -and $b[0] -eq 0xFF -and $b[1] -eq 0xFE
        $enc = if ($utf16) { [Text.Encoding]::Unicode } else { [Text.Encoding]::GetEncoding(28591) }
        $s = $enc.GetString($b); $t = $s
        foreach ($p in $pairs) { $t = [regex]::Replace($t, [regex]::Escape($p[0]), $p[1].Replace('$', '$$'), 'IgnoreCase') }
        if ($t -cne $s) { [IO.File]::WriteAllBytes($f.FullName, $enc.GetBytes($t)); Say "file: $($f.FullName)" }
    }
}

# Shortcuts the user pinned or copied on the desktop.
$sh = New-Object -ComObject WScript.Shell
$links = @(Get-ChildItem (Join-Path $env:APPDATA 'Microsoft\Internet Explorer\Quick Launch\User Pinned') -Recurse -File -Filter *.lnk -ErrorAction SilentlyContinue) +
         @(Get-ChildItem ([Environment]::GetFolderPath('Desktop')) -File -Filter *.lnk -ErrorAction SilentlyContinue)
foreach ($l in $links) {
    Try-Do $l.FullName {
        $c = $sh.CreateShortcut($l.FullName)
        if (Test-Old $c.TargetPath) {
            $c.TargetPath = (Get-New $c.TargetPath) -replace '\\OGD-RetroShell\.exe$', '\OGD-Modern-Retro-Theme.exe'
            if (Test-Old $c.WorkingDirectory) { $c.WorkingDirectory = Get-New $c.WorkingDirectory }
            if (Test-Old $c.IconLocation) { $c.IconLocation = (Get-New $c.IconLocation) -replace '\\OGD-RetroShell\.exe', '\OGD-Modern-Retro-Theme.exe' }
            $c.Save(); Say "collegamento: $($l.FullName)"
        }
    }
}

# Same picture, new path: Windows is told, so it does not look for the old file at the next sign-in.
$mine = @(); $all = @()
for ($i = 0; $i + 1 -lt $screens.Count; $i += 2) {
    if (-not $screens[$i]) { continue }
    $all += $screens[$i + 1]
    if ((Test-Old $screens[$i + 1]) -and (Test-Path -LiteralPath (Get-New $screens[$i + 1]))) { $mine += , @($screens[$i], (Get-New $screens[$i + 1])) }
}
if ($mine.Count) {
    Try-Do 'sfondo' {
        if (@($all | Sort-Object -Unique).Count -eq 1) { [OgdMove.Desk]::Write($null, $mine[0][1]) }
        else { foreach ($m in $mine) { [OgdMove.Desk]::Write($m[0], $m[1]) } }
        Say "sfondo: $($mine[0][1])"
    }
}
if ($recent.Count) {
    Try-Do 'sfondi recenti' {
        if ($mine.Count) { Start-Sleep -Milliseconds 2500 }   # Explorer writes its own list a moment after the wallpaper is set
        foreach ($n in $recent.Keys) { Set-ItemProperty -Path $histKey -Name $n -Value $recent[$n] }
        Say "sfondi recenti: $($recent.Values -join ' | ')"
    }
}
if (Test-Path $copyKey) { Try-Do 'copia della lista' { Remove-Item $copyKey -Recurse } }
Say "== fine, errori: $($script:bad)"
if ($script:bad) { exit 1 }
exit 0
