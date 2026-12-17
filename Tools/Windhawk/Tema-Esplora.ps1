<#
.SYNOPSIS
  Applies or removes the #OGD File Explorer theme in the "Windows 11 File Explorer Styler" Windhawk mod.
.DESCRIPTION
  Windhawk keeps each mod's settings in HKLM\SOFTWARE\Windhawk\Engine\Mods\<id>\Settings
  (one value per setting, lists as name[0], name[0].field). This script:
    - saves every existing value of that key to a backup file before touching it;
    - writes the theme from Windhawk\temi\ogd-esplora.json;
    - on Ripristina, puts the saved values back identical and removes only the values it added.
  It never installs Windhawk or the mod: the user does that. Needs administrator rights (HKLM).
.PARAMETER Azione
  Applica | Ripristina | Mostra. Without it, a numbered menu is shown.
#>
param([ValidateSet('Applica', 'Ripristina', 'Mostra')][string]$Azione,
      # For tests only: another registry root and backup folder instead of Windhawk's.
      [string]$Radice = 'HKLM:\SOFTWARE\Windhawk\Engine\Mods', [string]$Cartella)

$ErrorActionPreference = 'Stop'
$ModId = 'windows-11-file-explorer-styler'
$ModKey = Join-Path $Radice $ModId
$SetKey = "$ModKey\Settings"
$Theme = Join-Path $PSScriptRoot '..\..\Windhawk\temi\ogd-esplora.json'
$Store = if ($Cartella) { $Cartella } else { Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Windhawk' }
$Backup = Join-Path $Store 'tema-esplora-backup.json'

function Test-Admin {
    if ($Radice -notlike 'HKLM:*') { return $true }
    ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

function Get-Values {
    $out = [ordered]@{}
    if (-not (Test-Path $SetKey)) { return $out }
    $k = Get-Item $SetKey
    foreach ($n in $k.GetValueNames()) {
        $out[$n] = [ordered]@{ kind = $k.GetValueKind($n).ToString(); value = $k.GetValue($n, $null, 'DoNotExpandEnvironmentNames') }
    }
    $out
}

# Value names contain [ ] (controlStyles[0].target): the registry cmdlets read them as wildcards,
# so values are written and deleted through the .NET key, by exact name.
function Open-Settings {
    # New-Item -Force would recreate an existing key empty: create it only when it is missing.
    if (-not (Test-Path $SetKey)) { New-Item -Path $SetKey | Out-Null }
    $hive, $rest = ($SetKey -replace '^(HKLM|HKCU):\\', '$1|') -split '\|', 2
    $base = if ($hive -eq 'HKLM') { [Microsoft.Win32.Registry]::LocalMachine } else { [Microsoft.Win32.Registry]::CurrentUser }
    $base.OpenSubKey($rest, $true)
}

function Set-Value($Key, [string]$Name, $Value, [string]$Kind) {
    if (-not $Kind) { $Kind = if ($Value -is [int] -or $Value -is [long]) { 'DWord' } else { 'String' } }
    if ($Kind -eq 'DWord') { $Value = [int]$Value }
    $Key.SetValue($Name, $Value, [Microsoft.Win32.RegistryValueKind]$Kind)
}

function Invoke-Applica {
    if (-not (Test-Path $ModKey)) { throw "Il mod '$ModId' non e installato in Windhawk: installalo prima da Windhawk." }
    if (-not (Test-Admin)) { throw 'Serve PowerShell come amministratore (le impostazioni di Windhawk sono in HKLM).' }
    $t = Get-Content $Theme -Raw -Encoding UTF8 | ConvertFrom-Json
    New-Item -ItemType Directory -Path $Store -Force | Out-Null
    if (-not (Test-Path $Backup)) {
        # Only the first time: a second Applica must not overwrite the user's original values with ours.
        [ordered]@{ keyExisted = (Test-Path $SetKey); values = (Get-Values) } | ConvertTo-Json -Depth 5 | Set-Content $Backup -Encoding UTF8
        Write-Host "Impostazioni precedenti salvate in $Backup"
    }
    $key = Open-Settings
    try {
        # Old list entries are removed first, or leftovers of a longer list would stay active.
        foreach ($n in $key.GetValueNames()) { if ($n.StartsWith('controlStyles[')) { $key.DeleteValue($n) } }
        foreach ($p in $t.impostazioni.PSObject.Properties) { Set-Value $key $p.Name $p.Value }
        $i = 0
        foreach ($cs in $t.controlStyles) {
            Set-Value $key "controlStyles[$i].target" ([string]$cs.target)
            $j = 0
            foreach ($s in $cs.styles) { Set-Value $key "controlStyles[$i].styles[$j]" ([string]$s); $j++ }
            $i++
        }
    } finally { $key.Close() }
    Write-Host ("Tema '{0}' scritto: {1} regole." -f $t.nome, $i) -ForegroundColor Green
    Write-Host 'Per vederlo: in Windhawk disattiva e riattiva il mod, oppure riapri Esplora file.'
}

function Invoke-Ripristina {
    if (-not (Test-Path $Backup)) { Write-Host 'Nessun backup: il tema OGD non e stato applicato da questo script.'; return }
    if (-not (Test-Admin)) { throw 'Serve PowerShell come amministratore (le impostazioni di Windhawk sono in HKLM).' }
    $b = Get-Content $Backup -Raw -Encoding UTF8 | ConvertFrom-Json
    $old = @($b.values.PSObject.Properties.Name)
    $key = Open-Settings
    try {
        foreach ($n in $key.GetValueNames()) { if ($old -cnotcontains $n) { $key.DeleteValue($n) } }
        foreach ($p in $b.values.PSObject.Properties) { Set-Value $key $p.Name $p.Value.value $p.Value.kind }
        $empty = $key.ValueCount -eq 0 -and $key.SubKeyCount -eq 0
    } finally { $key.Close() }
    # The key is deleted only if we created it (it did not exist before Applica).
    if (-not $b.keyExisted -and $empty) { Remove-Item $SetKey }
    Remove-Item $Backup
    Write-Host 'Impostazioni del mod rimesse com erano.' -ForegroundColor Green
}

function Invoke-Mostra {
    Write-Host "Mod installato: $(Test-Path $ModKey)"
    Write-Host "Backup OGD presente: $(Test-Path $Backup)"
    $v = Get-Values
    $n = @($v.Keys | Where-Object { $_ -like 'controlStyles`[*].target' -and $v[$_].value }).Count
    Write-Host "Regole attive nel mod: $n"
}

if ($Azione) {
    switch ($Azione) { 'Applica' { Invoke-Applica } 'Ripristina' { Invoke-Ripristina } 'Mostra' { Invoke-Mostra } }
    return
}
while ($true) {
    Write-Host ''
    Write-Host 'Tema #OGD per Esplora file (Windhawk)'
    Write-Host '[1] Applica il tema OGD Piatto'
    Write-Host '[2] Ripristina le impostazioni di prima'
    Write-Host '[3] Mostra lo stato'
    Write-Host '[0] Esci'
    $c = Read-Host 'Scelta'
    try {
        switch ($c) { '1' { Invoke-Applica } '2' { Invoke-Ripristina } '3' { Invoke-Mostra } '0' { return } default { Write-Host 'Scelta non valida.' } }
    } catch { Write-Host $_.Exception.Message -ForegroundColor Red }
}
