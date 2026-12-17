#requires -Version 5.1
# OGD RetroShell - builds the test package of the experimental "OGD Retro 8/10" style (phase 4), on the host
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The package contains a style built from this PC's aero.msstyles (Microsoft resources): it goes OUTSIDE the
# project folder, so it never ends up in a release zip, and it is for local tests only.
#   -Destinazione <folder>   default: <folder of the project>\..\Prova-Tema-810
#   -Accento auto|#RRGGBB    default: the Windows accent colour of this PC
# Needs: .NET 11 SDK and the Windows SDK headers (names of the recipe). It does not change Windows.
[CmdletBinding()]
param(
    [string]$Destinazione,
    [string]$Accento = 'auto'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
if (-not $Destinazione) { $Destinazione = Join-Path (Split-Path $root) 'Prova-Tema-810' }
$dest = [IO.Path]::GetFullPath($Destinazione)
if ($dest.StartsWith($root.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase) -or $dest -ieq $root) { throw "Il pacchetto contiene risorse Microsoft: non va dentro la cartella del progetto ($root)." }
if ($dest.StartsWith($env:WINDIR + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Non scrivo nella cartella di Windows.' }
function Ok([string]$m) { Write-Host ('  OK   ' + $m) -ForegroundColor Green }
function Info([string]$m) { Write-Host ('  ..   ' + $m) }
function Get-Sha([string]$p) {
    $s = [IO.File]::OpenRead($p); $h = [Security.Cryptography.SHA256]::Create()
    try { [BitConverter]::ToString($h.ComputeHash($s)).Replace('-', '') } finally { $s.Dispose(); $h.Dispose() }
}
$dotnet = (Get-Command dotnet -ErrorAction SilentlyContinue).Source
if (-not $dotnet) { $dotnet = Join-Path $env:ProgramFiles 'dotnet\dotnet.exe' }
if (-not (Test-Path -LiteralPath $dotnet)) { throw '.NET SDK non trovato.' }

Write-Host "OGD Retro 8/10 - pacchetto di prova -> $dest"
New-Item -ItemType Directory -Path (Join-Path $dest 'tool'), (Join-Path $dest 'costruito'), (Join-Path $dest 'Risultati') -Force | Out-Null

# 1) tool as a single self-contained exe (the VM/Sandbox has no .NET 11)
$proj = Join-Path $root 'Tools\Theme\OgdStyleTool\OgdStyleTool.csproj'
Info 'dotnet publish OgdStyleTool (win-x64, self-contained, file unico)'
& $dotnet publish $proj -c Release -r win-x64 --self-contained true -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true --nologo -o (Join-Path $dest 'tool') | Out-Host
if ($LASTEXITCODE -ne 0) { throw "dotnet publish fallito ($LASTEXITCODE)" }
Get-ChildItem -LiteralPath (Join-Path $dest 'tool') -Filter '*.pdb' | Remove-Item -Force
$tool = Join-Path $dest 'tool\OgdStyleTool.exe'
Ok ("strumento: {0} ({1:N1} MB)" -f $tool, ((Get-Item $tool).Length / 1MB))

# 2) numeric recipe (no SDK needed in the VM)
$recipe = Join-Path $root 'Tools\Theme\Ricette\OGD-Retro-810.json'
$numeric = Join-Path $dest 'OGD-Retro-810-numerica.json'
& $tool ricetta-numerica $recipe $numeric | Out-Host
if ($LASTEXITCODE -ne 0) { throw 'ricetta-numerica fallita' }

# 3) style built from this PC's style, with the numeric recipe (same path the VM uses)
$base = Join-Path $env:WINDIR 'Resources\Themes\aero\aero.msstyles'
$style = Join-Path $dest 'costruito\aero.msstyles'
& $tool ricetta $base $numeric $style --accento $Accento | Out-Host
if ($LASTEXITCODE -ne 0) { throw 'costruzione dello stile fallita' }
# the same recipe with names must give the same file (checks the numeric translation)
$check = Join-Path $env:TEMP ('ogd810-controllo-' + [Guid]::NewGuid().ToString('N') + '.msstyles')
& $tool ricetta $base $recipe $check --accento $Accento | Out-Null
$same = (Get-Sha $check) -eq (Get-Sha $style)
Remove-Item -LiteralPath $check -Force -ErrorAction SilentlyContinue
if (-not $same) { throw 'la ricetta numerica non da lo stesso file della ricetta con i nomi' }
Ok 'ricetta numerica e ricetta con i nomi danno lo stesso file'

$k = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
$manifest = [ordered]@{
    Creato = (Get-Date).ToString('yyyy-MM-dd HH:mm:ss')
    BaseBuild = ('{0}.{1}' -f $k.CurrentBuild, $k.UBR)
    BaseSha256 = (Get-Sha $base)
    StyleSha256 = (Get-Sha $style)
    Accento = $Accento
    Nota = 'Contiene risorse Microsoft costruite da questo PC: solo prove locali, non pubblicare.'
}
[IO.File]::WriteAllText((Join-Path $dest 'costruito\manifest.json'), ($manifest | ConvertTo-Json), (New-Object Text.UTF8Encoding($false)))
Ok ("stile costruito: build {0}, {1:N0} byte" -f $manifest.BaseBuild, (Get-Item $style).Length)

# 4) scripts
foreach ($f in 'Prova-Tema-810.ps1', 'PROVA-TEMA-810.cmd') { Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $dest -Force }
# 1.7.3.0: OGD themes for the Windhawk taskbar and Start styler mods (text to paste in the mod settings)
New-Item -ItemType Directory -Path (Join-Path $dest 'Windhawk') -Force | Out-Null
Copy-Item -Path (Join-Path $PSScriptRoot '..\..\..\Patch\Assets\Windhawk\OGD-*.txt') -Destination (Join-Path $dest 'Windhawk') -Force

# 5) Windows Sandbox: same build as the host, package folder mapped, no virtual GPU (software rendering)
$wsb = @"
<Configuration>
  <VGpu>Disable</VGpu>
  <MappedFolders>
    <MappedFolder>
      <HostFolder>$dest</HostFolder>
      <SandboxFolder>C:\OGD-Prova</SandboxFolder>
      <ReadOnly>false</ReadOnly>
    </MappedFolder>
  </MappedFolders>
  <LogonCommand>
    <Command>explorer.exe C:\OGD-Prova</Command>
  </LogonCommand>
</Configuration>
"@
[IO.File]::WriteAllText((Join-Path $dest 'OGD-Retro-810-Sandbox.wsb'), $wsb, (New-Object Text.UTF8Encoding($false)))
$readme = @"
OGD Retro 8/10 - pacchetto di prova (fase 4)  -  #OGD Productions
Creato il $($manifest.Creato) dallo stile di Windows build $($manifest.BaseBuild).
CONTIENE RISORSE MICROSOFT COSTRUITE DA QUESTO PC: solo prove locali, non pubblicare, non mettere negli zip.

Solo in una VM o in Windows Sandbox, mai sul PC principale.
1. Avvia la VM (oppure doppio clic su OGD-Retro-810-Sandbox.wsb: nella Sandbox la cartella e C:\OGD-Prova).
2. Nella VM installa Windhawk (windhawk.net, lo fai tu). Poi, in Windhawk:
   a. Esplora > cerca "UXTheme hook" > Installa.
   b. Impostazioni > Impostazioni avanzate > includi i processi winlogon.exe e logonui.exe (lo chiede il mod).
   c. Riavvia la VM.
   (In alternativa funziona ancora UltraUXThemePatcher.)
3. Apri PROVA-TEMA-810.cmd: [1] controlla, [2] chiaro, [3] scuro, [4] torna indietro, [5] togli i file.
4. Barra e Start: in Windhawk installa "Windows 11 Taskbar Styler" e "Windows 11 Start Menu Styler".
   In ognuno: Impostazioni > modalita testo (o scheda Avanzate) > sostituisci TUTTO con il contenuto di
   Windhawk\OGD-Barra-<variante>.txt / Windhawk\OGD-Start-<variante>.txt (scuro, chiaro, OGD) > Salva.
   Per tornare indietro basta disattivare il mod in Windhawk.
5. Risultati (registro, json, foto della finestra di prova) nella cartella Risultati: Claude li legge da qui.
   Fai anche una foto di barra e Start aperto e mettila in Risultati.
Se la build della VM e diversa, lo stile viene ricostruito nella VM con tool\OgdStyleTool.exe.
"@
[IO.File]::WriteAllText((Join-Path $dest 'LEGGIMI.txt'), $readme, (New-Object Text.UTF8Encoding($true)))
Ok "pacchetto pronto: $dest"
