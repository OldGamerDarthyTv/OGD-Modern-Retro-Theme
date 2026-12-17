#requires -Version 5.1
# OGD RetroShell - test of the experimental "OGD Retro 8/10" style in a VM or in Windows Sandbox (phase 4)
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Runs from the test package made by Crea-Pacchetto-Prova.ps1 (never from the project folder):
#   -Action Inspect | Apply -Mode Light|Dark | Rollback | Uninstall
# - Uses the style built on the host when the base aero.msstyles is the same file (same hash); otherwise it
#   rebuilds it here from this Windows' own style with tool\OgdStyleTool.exe and the numeric recipe.
# - Installs it in %WINDIR%\Resources\Themes\OGD-Retro810 (our folder; the only place where DWM loaded a
#   custom style in the earlier tests), with the .mui of this Windows. Windows files are never changed.
# - Unsigned styles need UltraUXThemePatcher, or (1.7.3.0) Windhawk with the "UXTheme hook" mod (uxtheme-hook):
#   both installed by the user, never downloaded or run by this script. The style we build carries the
#   16-byte signature trailer that the Windhawk mod needs (OgdStyleTool adds it).
# - Saves the current theme, applies ours, checks dwm/explorer/opening a folder, rolls back automatically on
#   problems, then shows a test window (push buttons, check boxes, radio buttons) and saves a screenshot.
[CmdletBinding()]
param(
    [ValidateSet('Inspect', 'Install', 'Apply', 'Rollback', 'Uninstall')][string]$Action = 'Inspect',
    [ValidateSet('Light', 'Dark')][string]$Mode = 'Light',
    [string]$Risultati,
    [switch]$Elevated,
    [string]$DetailLog
)
$ErrorActionPreference = 'Stop'
$version = '1.7.3.0 ALPHA DEV'
$pkg = $PSScriptRoot
if (-not $Risultati) { $Risultati = Join-Path $pkg 'Risultati' }
$baseStyle = Join-Path $env:WINDIR 'Resources\Themes\aero\aero.msstyles'
$baseDir = Split-Path $baseStyle
$target = Join-Path $env:WINDIR 'Resources\Themes\OGD-Retro810'
$msstyles = Join-Path $target 'aero.msstyles'
$themeDir = Join-Path $env:LOCALAPPDATA 'Microsoft\Windows\Themes'
$stateFile = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Retro810\original-state.json'
$work = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Retro810\costruito'
$themesKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes'
$managerKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\ThemeManager'

New-Item -ItemType Directory -Path $Risultati -Force | Out-Null
$logFile = Join-Path $Risultati ('prova-tema-810-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + $Action + '.log')
function V([string]$msg) {
    $line = '[Retro810' + $(if ($Elevated) { '/admin' } else { '' }) + '] ' + $msg
    [Console]::Out.WriteLine($line)
    $dest = $(if ($DetailLog) { $DetailLog } else { $logFile })
    Add-Content -LiteralPath $dest -Value $line -Encoding UTF8
}
trap { V ('ERRORE: ' + $_.Exception.Message + ' (riga ' + $_.InvocationInfo.ScriptLineNumber + ')'); exit 1 }

function Get-Sha([string]$p) {
    $s = [IO.File]::OpenRead($p); $h = [Security.Cryptography.SHA256]::Create()
    try { [BitConverter]::ToString($h.ComputeHash($s)).Replace('-', '') } finally { $s.Dispose(); $h.Dispose() }
}
function Test-AppPackageReadable([string]$Path) {
    try {
        $rules = (Get-Acl -LiteralPath $Path).GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier])
        $need = [Security.AccessControl.FileSystemRights]::ReadAndExecute
        foreach ($sid in @('S-1-15-2-1', 'S-1-15-2-2')) {
            $e = @($rules | Where-Object { $_.IdentityReference.Value -eq $sid })
            if (@($e | Where-Object { $_.AccessControlType -eq 'Deny' -and ($_.FileSystemRights -band $need) }).Count) { return $false }
            if (-not @($e | Where-Object { $_.AccessControlType -eq 'Allow' -and ($_.FileSystemRights -band $need) -eq $need }).Count) { return $false }
        }
        return $true
    } catch { return $false }
}
function Get-WinBuild {
    $k = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    return ('{0}.{1}' -f $k.CurrentBuild, $k.UBR)
}
function Get-Uxtp {
    $keys = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*', 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*'
    $hit = @(Get-ItemProperty $keys -ErrorAction SilentlyContinue | Where-Object { $_.DisplayName -match 'UltraUXThemePatcher' } | Select-Object -First 1)
    if ($hit.Count) { return ('{0} {1}' -f $hit[0].DisplayName, $hit[0].DisplayVersion) }
    return $null
}
# 1.7.3.0: Windhawk + "UXTheme hook" mod. Where Windhawk keeps its mods is not documented: we look for the
# mod id in its registry key and in its data folder, and say so when we cannot tell.
function Get-WindhawkUx {
    $exe = Join-Path $env:ProgramFiles 'Windhawk\windhawk.exe'
    if (-not (Test-Path -LiteralPath $exe) -and -not (Test-Path 'HKLM:\SOFTWARE\Windhawk')) { return $null }
    $mod = (Test-Path 'HKLM:\SOFTWARE\Windhawk\Engine\Mods\uxtheme-hook') -or
        @(Get-ChildItem -LiteralPath (Join-Path $env:ProgramData 'Windhawk\Engine\Mods') -Recurse -Filter '*uxtheme-hook*' -ErrorAction SilentlyContinue).Count -gt 0
    return [pscustomobject]@{ Installed = $true; UxThemeHook = $mod }
}
function Get-Manifest {
    $m = Join-Path $pkg 'costruito\manifest.json'
    if (Test-Path -LiteralPath $m) { return (Get-Content -LiteralPath $m -Raw | ConvertFrom-Json) }
    return $null
}
function Get-MuiLanguages {
    @(Get-ChildItem -LiteralPath $baseDir -Directory -ErrorAction SilentlyContinue | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'aero.msstyles.mui') } | ForEach-Object { $_.Name })
}
# The style to install: the one built on the host if the base file is identical, otherwise rebuilt here.
function Get-StyleSource {
    $m = Get-Manifest
    $baseSha = Get-Sha $baseStyle
    $pre = Join-Path $pkg 'costruito\aero.msstyles'
    if ($m -and $m.BaseSha256 -eq $baseSha -and (Test-Path -LiteralPath $pre) -and (Get-Sha $pre) -eq $m.StyleSha256) {
        V ("stile di base identico a quello del PC ({0}): uso lo stile gia costruito" -f $m.BaseBuild)
        return $pre
    }
    V ("stile di base diverso da quello del pacchetto (qui build {0}): lo ricostruisco da questo Windows" -f (Get-WinBuild))
    $tool = Join-Path $pkg 'tool\OgdStyleTool.exe'
    $recipe = Join-Path $pkg 'OGD-Retro-810-numerica.json'
    foreach ($f in $tool, $recipe) { if (-not (Test-Path -LiteralPath $f)) { throw "manca nel pacchetto: $f" } }
    New-Item -ItemType Directory -Path $work -Force | Out-Null
    $out = Join-Path $work 'aero.msstyles'
    $text = & $tool ricetta $baseStyle $recipe $out 2>&1
    $code = $LASTEXITCODE
    foreach ($l in $text) { V ('  ' + $l) }
    if ($code -ne 0 -or -not (Test-Path -LiteralPath $out)) { throw "costruzione dello stile fallita (codice $code)" }
    return $out
}
function Test-Installed {
    if (-not (Test-Path -LiteralPath $msstyles)) { return $false }
    if (-not (Test-AppPackageReadable $msstyles)) { return $false }
    foreach ($l in Get-MuiLanguages) { if (-not (Test-Path -LiteralPath (Join-Path $target ($l + '\aero.msstyles.mui')))) { return $false } }
    return $true
}
function Get-ActiveStyle { (Get-ItemProperty -LiteralPath $managerKey -ErrorAction SilentlyContinue).DllName }
function Get-CurrentTheme { (Get-ItemProperty -LiteralPath $themesKey -ErrorAction SilentlyContinue).CurrentTheme }
function Test-OurStyleActive { [Environment]::ExpandEnvironmentVariables([string](Get-ActiveStyle)) -ieq $msstyles }
function Invoke-Theme([string]$file, [string]$expectStyle) {
    V ("applico il tema: {0}" -f $file)
    Start-Process -FilePath $file
    $t0 = Get-Date; $ok = $false
    while (((Get-Date) - $t0).TotalSeconds -lt 25) {
        Start-Sleep -Milliseconds 500
        $now = [Environment]::ExpandEnvironmentVariables([string](Get-ActiveStyle))
        if (-not $expectStyle -or $now -ieq $expectStyle) { $ok = $true; break }
    }
    Start-Sleep -Seconds 2
    Get-Process -Name SystemSettings -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
    V ("stile attivo ora: {0} -> {1}" -f (Get-ActiveStyle), $(if ($ok) { 'OK' } else { 'NON confermato' }))
    return $ok
}

if (-not ('OGD810.Win' -as [type])) {
Add-Type -Namespace OGD810 -Name Win -MemberDefinition @'
public delegate bool EnumProc(System.IntPtr h, System.IntPtr l);
[DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc f, System.IntPtr l);
[DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassNameW(System.IntPtr h, System.Text.StringBuilder s, int n);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(System.IntPtr h);
[DllImport("user32.dll")] public static extern bool PostMessageW(System.IntPtr h, uint m, System.IntPtr w, System.IntPtr l);
[DllImport("uxtheme.dll")] public static extern bool IsThemeActive();
public struct RECT { public int Left, Top, Right, Bottom; }
[DllImport("user32.dll")] public static extern bool GetWindowRect(System.IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool SetForegroundWindow(System.IntPtr h);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[DllImport("user32.dll")] public static extern bool PrintWindow(System.IntPtr h, System.IntPtr hdc, uint flags);
'@
}
# real pixel coordinates for window rectangles and screenshots (otherwise scaled on screens above 100%)
[void][OGD810.Win]::SetProcessDPIAware()
function Get-FolderWindows {
    $list = New-Object System.Collections.Generic.List[IntPtr]
    $cb = [OGD810.Win+EnumProc]{ param($h, $l)
        $sb = New-Object Text.StringBuilder 64
        [void][OGD810.Win]::GetClassNameW($h, $sb, 64)
        if ($sb.ToString() -eq 'CabinetWClass' -and [OGD810.Win]::IsWindowVisible($h)) { $list.Add($h) }
        $true }
    [void][OGD810.Win]::EnumWindows($cb, [IntPtr]::Zero)
    return , $list
}
function Test-FolderWindow {
    $before = Get-FolderWindows
    Start-Process explorer.exe -ArgumentList $env:WINDIR
    $t0 = Get-Date; $new = $null
    while (((Get-Date) - $t0).TotalSeconds -lt 12 -and -not $new) {
        Start-Sleep -Milliseconds 250
        foreach ($h in (Get-FolderWindows)) { if (-not $before.Contains($h)) { $new = $h } }
    }
    if ($new) { [void][OGD810.Win]::PostMessageW($new, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero); return $true }
    return $false
}
function Test-Health([datetime]$since) {
    V 'controllo di salute: 15 secondi su dwm.exe ed explorer.exe...'
    Start-Sleep -Seconds 15
    $dwm = [bool](Get-Process dwm -ErrorAction SilentlyContinue)
    $exp = [bool](Get-Process explorer -ErrorAction SilentlyContinue)
    $crashes = @(Get-WinEvent -FilterHashtable @{ LogName = 'Application'; Id = 1000, 1001, 1002; StartTime = $since } -ErrorAction SilentlyContinue |
        Where-Object { $_.Message -match '(?i)dwm\.exe|explorer\.exe|uxtheme|dwmcore|udwm|dwmredir' })
    V ("dwm attivo={0}, explorer attivo={1}, errori dwm/explorer/uxtheme dal cambio={2}" -f $dwm, $exp, $crashes.Count)
    foreach ($c in $crashes | Select-Object -First 3) { V ('  evento: ' + (($c.Message -split "`n")[0]).Trim()) }
    $opened = Test-FolderWindow
    V ("apertura di una cartella di prova: {0}" -f $(if ($opened) { 'OK' } else { 'FALLITA (finestra non comparsa entro 12 s)' }))
    return ($dwm -and $exp -and $crashes.Count -eq 0 -and $opened)
}

# Screenshot of a window by handle: PrintWindow(PW_RENDERFULLCONTENT) draws the window itself into the
# picture, so it works even when another window covers it or Windows refuses to bring it to the front.
function Save-WindowShot([IntPtr]$h, [string]$png) {
    Add-Type -AssemblyName System.Drawing
    $r = New-Object OGD810.Win+RECT
    [void][OGD810.Win]::GetWindowRect($h, [ref]$r)
    $w = $r.Right - $r.Left; $hh = $r.Bottom - $r.Top
    if ($w -le 0 -or $hh -le 0) { return $false }
    $bmp = New-Object Drawing.Bitmap $w, $hh
    $g = [Drawing.Graphics]::FromImage($bmp)
    $hdc = $g.GetHdc()
    $ok = [OGD810.Win]::PrintWindow($h, $hdc, 2)
    $g.ReleaseHdc($hdc)
    if (-not $ok) { $g.CopyFromScreen($r.Left, $r.Top, 0, 0, (New-Object Drawing.Size $w, $hh)) }
    $g.Dispose(); $bmp.Save($png, [Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
    return $true
}
# A real Windows dialog with push buttons, check boxes and radio buttons (Folder Options): in dark mode
# Windows itself chooses the dark classes, which a plain test program cannot do with documented APIs.
function Get-DialogWindows {
    $list = New-Object System.Collections.Generic.List[IntPtr]
    $cb = [OGD810.Win+EnumProc]{ param($h, $l)
        $sb = New-Object Text.StringBuilder 64
        [void][OGD810.Win]::GetClassNameW($h, $sb, 64)
        if ($sb.ToString() -eq '#32770' -and [OGD810.Win]::IsWindowVisible($h)) { $list.Add($h) }
        $true }
    [void][OGD810.Win]::EnumWindows($cb, [IntPtr]::Zero)
    return , $list
}
function Save-SystemDialog([string]$png) {
    # "control folders" hands the dialog to explorer.exe: the new dialog window is looked up, not the process
    $before = Get-DialogWindows
    Start-Process -FilePath (Join-Path $env:WINDIR 'System32\control.exe') -ArgumentList 'folders'
    $t0 = Get-Date; $h = [IntPtr]::Zero
    while (((Get-Date) - $t0).TotalSeconds -lt 10 -and $h -eq [IntPtr]::Zero) {
        Start-Sleep -Milliseconds 300
        foreach ($w in (Get-DialogWindows)) { if (-not $before.Contains($w)) { $h = $w } }
    }
    if ($h -eq [IntPtr]::Zero) { V 'finestra Opzioni Esplora file non comparsa: nessuna foto'; return }
    [void][OGD810.Win]::SetForegroundWindow($h)
    Start-Sleep -Milliseconds 1500
    $ok = Save-WindowShot $h $png
    [void][OGD810.Win]::PostMessageW($h, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)   # WM_CLOSE = Annulla, nothing saved
    V ("finestra di Windows Opzioni Esplora file fotografata: {0}" -f $(if ($ok) { $png } else { 'NON riuscita' }))
}

# Test window: push buttons, check boxes and radio buttons in every state, then a screenshot.
# Plain Win32 controls: they use the light classes in both modes, like most desktop programs.
function Show-TestWindow([string]$modeName, [string]$png) {
    Add-Type -AssemblyName System.Windows.Forms, System.Drawing
    [Windows.Forms.Application]::EnableVisualStyles()
    $dark = $false   # see above: the dark classes are checked on the Windows dialog
    $f = New-Object Windows.Forms.Form
    $f.Text = 'OGD Retro 8/10 - finestra di prova (tema ' + $(if ($modeName -eq 'Dark') { 'scuro' } else { 'chiaro' }) + ')'
    $f.ClientSize = New-Object Drawing.Size 560, 300
    $f.StartPosition = 'CenterScreen'; $f.TopMost = $true
    $f.Font = New-Object Drawing.Font 'Segoe UI', 9
    if ($dark) { $f.BackColor = [Drawing.Color]::FromArgb(32, 32, 32); $f.ForeColor = [Drawing.Color]::White }
    $controls = @()
    $y = 16
    foreach ($b in @(@('Normale', $true, $false), @('Predefinito', $true, $true), @('Spento', $false, $false))) {
        $c = New-Object Windows.Forms.Button; $c.Text = $b[0]; $c.Enabled = $b[1]; $c.FlatStyle = 'System'
        $c.SetBounds(16, $y, 150, 30); $f.Controls.Add($c); $controls += $c
        if ($b[2]) { $f.AcceptButton = $c }
        $y += 40
    }
    $y = 16
    foreach ($b in @(@('Non spuntata', 'Unchecked', $true), @('Spuntata', 'Checked', $true), @('Mista', 'Indeterminate', $true), @('Spuntata spenta', 'Checked', $false), @('Non spuntata spenta', 'Unchecked', $false))) {
        $c = New-Object Windows.Forms.CheckBox; $c.Text = $b[0]; $c.CheckState = $b[1]; $c.Enabled = $b[2]; $c.FlatStyle = 'System'
        $c.SetBounds(196, $y, 170, 26); $f.Controls.Add($c); $controls += $c; $y += 34
    }
    # two panels = two radio groups, so that an enabled and a disabled radio button can both be checked
    $y = 16
    foreach ($group in @(@(@('Scelta 1', $false, $true), @('Scelta 2 (scelta)', $true, $true)), @(@('Spenta', $false, $false), @('Spenta scelta', $true, $false)))) {
        $p = New-Object Windows.Forms.Panel; $p.SetBounds(386, $y - 8, 170, 68); $f.Controls.Add($p)
        if ($dark) { $p.BackColor = $f.BackColor }
        $py = 0
        foreach ($b in $group) {
            $c = New-Object Windows.Forms.RadioButton; $c.Text = $b[0]; $c.Enabled = $b[2]; $c.FlatStyle = 'System'
            $c.SetBounds(0, $py, 165, 26); $p.Controls.Add($c); $c.Checked = $b[1]; $controls += $c; $py += 34
        }
        $y += 68
    }
    $note = New-Object Windows.Forms.Label
    $note.Text = 'Passa il mouse sui controlli e premili: i colori di Sopra e Premuto sono quelli dell''accento. La finestra si chiude da sola tra 20 secondi.'
    $note.SetBounds(16, 230, 530, 60); $f.Controls.Add($note)
    $f.Add_Shown({
        $f.ActiveControl = $controls[3]   # focus on a check box, not on a push button: "Predefinito" shows the default state
        $f.Refresh()
    })
    $timer = New-Object Windows.Forms.Timer; $timer.Interval = 2500
    $state = @{ Shot = $false }   # function variable, read by the timer while ShowDialog runs
    $timer.Add_Tick({
        if (-not $state.Shot) {
            $state.Shot = $true
            [void](Save-WindowShot $f.Handle $png)
            $timer.Interval = 17500
        } else { $timer.Stop(); $f.Close() }
    })
    $timer.Start()
    [void]$f.ShowDialog()
    V ("finestra di prova mostrata, foto salvata: {0}" -f $png)
}

$report = [ordered]@{ Version = $version; Action = $Action; Mode = $Mode; AtLocal = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss'); Build = (Get-WinBuild); Messages = @() }

switch ($Action) {
    'Inspect' {
        $m = Get-Manifest
        V ("Windows build {0}; temi attivi (uxtheme): {1}" -f (Get-WinBuild), [OGD810.Win]::IsThemeActive())
        V ("UltraUXThemePatcher: {0}" -f $(if (Get-Uxtp) { Get-Uxtp } else { 'non installato' }))
        $wh = Get-WindhawkUx
        V ("Windhawk: {0}" -f $(if (-not $wh) { 'non installato' } elseif ($wh.UxThemeHook) { 'installato, mod UXTheme hook trovato' } else { 'installato, mod UXTheme hook NON trovato' }))
        if (-not (Get-Uxtp) -and -not ($wh -and $wh.UxThemeHook)) { V 'per caricare lo stile serve uno dei due: UltraUXThemePatcher oppure Windhawk col mod UXTheme hook' }
        V ("stile di base: {0}" -f $(if ($m -and $m.BaseSha256 -eq (Get-Sha $baseStyle)) { 'uguale a quello del pacchetto (' + $m.BaseBuild + ')' } else { 'diverso: verra ricostruito qui' }))
        V ("lingue .mui trovate: {0}" -f ((Get-MuiLanguages) -join ', '))
        V ("tema OGD Retro 8/10 installato: {0}; attivo: {1}" -f (Test-Installed), (Test-OurStyleActive))
        V ("tema attuale: {0}" -f (Get-CurrentTheme))
    }
    'Install' {
        $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
        if (-not $admin) {
            if ($Elevated) { throw 'Token amministratore non disponibile.' }
            V 'copia in C:\Windows\Resources\Themes\OGD-Retro810: richiesta UAC...'
            $detail = Join-Path $env:TEMP ('ogd-810-admin-' + [Guid]::NewGuid().ToString('N') + '.log')
            $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $PSCommandPath + '"'), '-Action', 'Install', '-Elevated', '-Risultati', ('"' + $Risultati + '"'), '-DetailLog', ('"' + $detail + '"'))
            try { $p = Start-Process -FilePath ([Diagnostics.Process]::GetCurrentProcess().MainModule.FileName) -Verb RunAs -ArgumentList $argList -Wait -PassThru; $code = $p.ExitCode }
            catch { V ('UAC rifiutato o fallito: ' + $_.Exception.Message); $code = 3 }
            if (Test-Path -LiteralPath $detail) { Get-Content -LiteralPath $detail -Encoding UTF8 | ForEach-Object { V $_ }; Remove-Item -LiteralPath $detail -Force -ErrorAction SilentlyContinue }
            $report.Installed = Test-Installed
            break
        }
        if (Test-OurStyleActive) { throw 'Lo stile OGD Retro 8/10 e attivo: prima torna al tema precedente (voce Rollback), poi reinstalla.' }
        $src = Get-StyleSource
        New-Item -ItemType Directory -Path $target -Force | Out-Null
        Copy-Item -LiteralPath $src -Destination $msstyles -Force
        if ((Get-Sha $msstyles) -ne (Get-Sha $src)) { throw "copia non verificata: $msstyles" }
        V ("stile copiato e verificato (SHA256 {0}): {1}" -f (Get-Sha $msstyles).Substring(0, 16), $msstyles)
        # UxTheme looks for <UI language>\aero.msstyles.mui next to the style: the .mui of this Windows is copied.
        foreach ($l in Get-MuiLanguages) {
            $s = Join-Path $baseDir ($l + '\aero.msstyles.mui'); $d = Join-Path $target ($l + '\aero.msstyles.mui')
            New-Item -ItemType Directory -Path (Split-Path $d) -Force | Out-Null
            Copy-Item -LiteralPath $s -Destination $d -Force
            V ("lingua copiata: {0}" -f $d)
        }
        $readable = Test-AppPackageReadable $msstyles
        V ("permessi di lettura per le app (S-1-15-2-1/2): {0}" -f $(if ($readable) { 'OK' } else { 'MANCANTI' }))
        if (-not $readable) { throw 'Permessi ereditati per le app assenti: non applicare lo stile.' }
        $report.Installed = $true
    }
    'Apply' {
        $ux = Get-Uxtp; $wh = Get-WindhawkUx
        if ($ux) { V ("UltraUXThemePatcher: {0}" -f $ux) }
        elseif ($wh -and $wh.UxThemeHook) { V 'Windhawk con il mod UXTheme hook: lo uso per caricare lo stile (in Windhawk > Impostazioni avanzate devono essere inclusi winlogon.exe e logonui.exe)' }
        elseif ($wh) { throw 'Windhawk c''e ma non trovo il mod "UXTheme hook" (uxtheme-hook): installalo da Windhawk > Esplora, includi winlogon.exe e logonui.exe nelle Impostazioni avanzate, riavvia, poi riprova.' }
        else { throw 'Ne UltraUXThemePatcher ne Windhawk col mod UXTheme hook: Windows rifiuterebbe lo stile non firmato. Installa Windhawk e il mod nella VM, riavvia, poi riprova.' }
        if (-not (Test-Installed) -or -not (Test-OurStyleActive)) {
            & $PSCommandPath -Action Install -Risultati $Risultati | Out-Null
            if (-not (Test-Installed)) { throw 'Stile OGD Retro 8/10 non installato: nessuna modifica.' }
        }
        if (-not (Test-Path -LiteralPath $stateFile)) {
            $state = [ordered]@{ Version = $version; SavedLocal = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss'); CurrentTheme = (Get-CurrentTheme); ActiveStyle = (Get-ActiveStyle) }
            New-Item -ItemType Directory -Path (Split-Path $stateFile) -Force | Out-Null
            [IO.File]::WriteAllText($stateFile, ($state | ConvertTo-Json), (New-Object Text.UTF8Encoding($false)))
            V ("tema attuale salvato per il ripristino: {0}" -f $state.CurrentTheme)
        } else { V 'tema originale gia salvato in precedenza: non sovrascritto' }
        $isDark = $Mode -eq 'Dark'
        $name = 'OGD Retro 8/10 - ' + $(if ($isDark) { 'scuro' } else { 'chiaro' }) + ' (sperimentale)'
        $file = Join-Path $themeDir ('OGD-Retro810-' + $Mode + '.theme')
        $content = @"
; OGD RetroShell $version - $name
[Theme]
DisplayName=$name
SetLogonBackground=0

[Control Panel\Desktop]
Wallpaper=%SystemRoot%\Web\Wallpaper\Windows\img0.jpg
TileWallpaper=0
WallpaperStyle=10
Pattern=

[VisualStyles]
Path=$msstyles
ColorStyle=NormalColor
Size=NormalSize
AutoColorization=0
SystemMode=$Mode
AppMode=$Mode
Transparency=0

[MasterThemeSelector]
MTSM=RJSPBS
"@
        New-Item -ItemType Directory -Path $themeDir -Force | Out-Null
        [IO.File]::WriteAllText($file, $content, [Text.Encoding]::Unicode)
        V ("file tema creato: {0}" -f $file)
        $since = Get-Date
        $ok = Invoke-Theme $file $msstyles
        $healthy = Test-Health $since
        if (-not $ok -or -not $healthy) {
            V 'PROBLEMA: stile non confermato o errori -> ripristino automatico del tema precedente'
            $s = Get-Content -LiteralPath $stateFile -Raw | ConvertFrom-Json
            $prev = [Environment]::ExpandEnvironmentVariables([string]$s.CurrentTheme)
            if ($prev -and (Test-Path -LiteralPath $prev)) { [void](Invoke-Theme $prev $null) } else { [void](Invoke-Theme (Join-Path $env:WINDIR 'Resources\Themes\aero.theme') $null) }
            $report.AutoRolledBack = $true
            throw 'Stile OGD Retro 8/10 non applicato in sicurezza: ripristinato il tema precedente.'
        }
        $stamp = $Mode.ToLower() + '-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.png'
        Save-SystemDialog (Join-Path $Risultati ('opzioni-esplora-file-' + $stamp))
        Show-TestWindow $Mode (Join-Path $Risultati ('finestra-prova-' + $stamp))
        $report.Messages += 'Stile OGD Retro 8/10 applicato e verificato'
    }
    'Rollback' {
        if (-not (Test-Path -LiteralPath $stateFile)) { V 'nessun tema salvato: niente da ripristinare'; break }
        $s = Get-Content -LiteralPath $stateFile -Raw | ConvertFrom-Json
        $prev = [Environment]::ExpandEnvironmentVariables([string]$s.CurrentTheme)
        if ($prev -and (Test-Path -LiteralPath $prev)) { [void](Invoke-Theme $prev $null) }
        else { V ("tema precedente non trovato ({0}): applico quello predefinito di Windows" -f $s.CurrentTheme); [void](Invoke-Theme (Join-Path $env:WINDIR 'Resources\Themes\aero.theme') $null) }
        Rename-Item -LiteralPath $stateFile -NewName ('original-state.restored-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.json')
        $report.Messages += 'Tema precedente ripristinato'
    }
    'Uninstall' {
        if (Test-OurStyleActive) { throw 'Lo stile OGD Retro 8/10 e attivo: prima torna al tema precedente.' }
        if (-not (Test-Path -LiteralPath $target)) { V 'cartella del tema assente: niente da togliere'; break }
        $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
        if (-not $admin) {
            V 'rimozione da C:\Windows\Resources\Themes\OGD-Retro810: richiesta UAC...'
            $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"' + $PSCommandPath + '"'), '-Action', 'Uninstall', '-Elevated', '-Risultati', ('"' + $Risultati + '"'))
            try { [void](Start-Process -FilePath ([Diagnostics.Process]::GetCurrentProcess().MainModule.FileName) -Verb RunAs -ArgumentList $argList -Wait -PassThru) } catch { V ('UAC rifiutato o fallito: ' + $_.Exception.Message) }
            break
        }
        # only our own folder, and only the files we put there
        Get-ChildItem -LiteralPath $target -Recurse -File | Where-Object { $_.Name -in 'aero.msstyles', 'aero.msstyles.mui' } | Remove-Item -Force
        Get-ChildItem -LiteralPath $target -Recurse -Directory | Sort-Object FullName -Descending | Where-Object { -not (Get-ChildItem -LiteralPath $_.FullName -Force) } | Remove-Item -Force
        if (-not (Get-ChildItem -LiteralPath $target -Force)) { Remove-Item -LiteralPath $target -Force }
        Get-ChildItem -LiteralPath $themeDir -Filter 'OGD-Retro810-*.theme' -ErrorAction SilentlyContinue | Remove-Item -Force
        V 'file del tema tolti'
    }
}
$report.Uxtp = Get-Uxtp
$report.Installed = Test-Installed
$report.Active = Test-OurStyleActive
$report.ActiveStyle = Get-ActiveStyle
$report.CurrentTheme = Get-CurrentTheme
$report.BackupPresent = Test-Path -LiteralPath $stateFile
$json = $report | ConvertTo-Json -Depth 4
[IO.File]::WriteAllText(($logFile -replace '\.log$', '.json'), $json, (New-Object Text.UTF8Encoding($false)))
$json
