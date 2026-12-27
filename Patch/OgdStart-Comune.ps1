# OGD Modern Retro Theme - the one OGD-Start.exe of the user (27/12/2026), shared by OgdStart.ps1 and DriveBars.ps1.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
#
# One program, one process, one Run entry: %LOCALAPPDATA%\OGD\RetroShell\Start\bin\OGD-Start.exe. What it does is in
# HKCU\Software\OGD\RetroShell\Start: Menu (missing = on) and DriveBars (missing = off). Up to 2.0.1.10 the drive bars were a
# second copy of the program in DriveBars\bin with its own Run entry: Remove-OldBars takes it away.
# Loaded with a dot by the two modules, after their param() block; they define V (the verbose line).
$startRoot = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\Start'
$bin = Join-Path $startRoot 'bin'
$exe = Join-Path $bin 'OGD-Start.exe'
$src = Join-Path $PSScriptRoot 'Start'
$srcExe = Join-Path $src 'OGD-Start.exe'
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$runName = 'OGD RetroShell - OGD Start'
$featureKey = 'HKCU:\Software\OGD\RetroShell\Start'
$barsRoot = Join-Path $env:LOCALAPPDATA 'OGD\RetroShell\DriveBars'
$oldBarsBin = Join-Path $barsRoot 'bin'
$oldBarsRun = 'OGD RetroShell - Barre dischi'

# .NET 11 Desktop Runtime (OGD-Start.exe is framework-dependent: small download, updated by Windows Update).
function Test-DesktopRuntime {
    foreach ($base in @("$env:ProgramFiles\dotnet\shared\Microsoft.WindowsDesktop.App", "${env:ProgramFiles(x86)}\dotnet\shared\Microsoft.WindowsDesktop.App")) {
        if (-not (Test-Path -LiteralPath $base)) { continue }
        $v = @(Get-ChildItem -LiteralPath $base -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '^(\d+)\.\d+\.\d+$' -and [int]$Matches[1] -ge 11 } | Sort-Object Name -Descending)
        if ($v.Count) { return $v[0].Name }
    }
    return $null
}

function Get-Feature([string]$name) { (Get-ItemProperty -LiteralPath $featureKey -Name $name -ErrorAction SilentlyContinue).$name }
function Set-Feature([string]$name, [int]$value) {
    if (-not (Test-Path -LiteralPath $featureKey)) { New-Item -Path $featureKey -Force | Out-Null }
    New-ItemProperty -LiteralPath $featureKey -Name $name -Value $value -PropertyType DWord -Force | Out-Null
}
function Clear-Feature([string]$name) { Remove-ItemProperty -LiteralPath $featureKey -Name $name -ErrorAction SilentlyContinue }
function Test-MenuOn { (Test-Path -LiteralPath $exe) -and (Get-Feature 'Menu') -ne 0 }
function Test-OldBars { Test-Path -LiteralPath (Join-Path $oldBarsBin 'OGD-Start.exe') }
function Test-BarsOn { ((Test-Path -LiteralPath $exe) -and (Get-Feature 'DriveBars') -eq 1) -or (Test-OldBars) }

function Get-AllRunning { $sid = (Get-Process -Id $PID).SessionId; @(Get-Process -Name 'OGD-Start' -ErrorAction SilentlyContinue | Where-Object { $_.SessionId -eq $sid }) }
function Get-Running { @(Get-AllRunning | Where-Object { -not ($_.Path -and $_.Path -like ($oldBarsBin + '\*')) }) }

# 2.0.1.3: as administrator never the copy in the profile (any program of the user can write there): the one in the program
# folder works on the same data.
function Invoke-SrcExe([string]$arguments) {
    if (-not (Test-Path -LiteralPath $srcExe)) { return $false }
    try { Start-Process -FilePath $srcExe -ArgumentList $arguments -Wait -WindowStyle Hidden; return $true } catch { V ('comando non riuscito: ' + $_.Exception.Message); return $false }
}

# Start with the user's normal rights even when the app runs as administrator (same method as File Explorer).
function Start-AsUser([string]$file, [string]$arguments) {
    $admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    if (-not $admin) {
        if ($arguments) { Start-Process -FilePath $file -ArgumentList $arguments } else { Start-Process -FilePath $file }
        return
    }
    $task = 'OGD RetroShell - Avvio OGD Start'
    try {
        $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        $act = if ($arguments) { New-ScheduledTaskAction -Execute $file -Argument $arguments } else { New-ScheduledTaskAction -Execute $file }
        $pri = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Limited
        # 2.0.1.4: without these settings Windows does not start a task on battery power, and says nothing.
        $set = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero)
        Register-ScheduledTask -TaskName $task -Action $act -Principal $pri -Settings $set -Force | Out-Null
        Start-ScheduledTask -TaskName $task
        Start-Sleep -Seconds 2
    } finally { Unregister-ScheduledTask -TaskName $task -Confirm:$false -ErrorAction SilentlyContinue }
}

# 2.0.1.4: a slow PC needs a moment; if the program is still not there the app must say so.
function Wait-Running([int]$seconds = 10) {
    $deadline = (Get-Date).AddSeconds($seconds)
    while (-not (Get-Running).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 250 }
    return [bool](Get-Running).Count
}

# Asks the program to close (it finishes the drawing in progress), then makes sure.
function Stop-Program {
    if (-not (Get-Running).Count) { return }
    [void](Invoke-SrcExe '--exit')
    $deadline = (Get-Date).AddSeconds(8)
    while ((Get-Running).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 200 }
    Get-Running | Stop-Process -Force -ErrorAction SilentlyContinue
}

# The second copy of the versions before: closed and removed. The drives keep their bars (same data, same registry values).
function Remove-OldBars {
    Remove-ItemProperty -LiteralPath $runKey -Name $oldBarsRun -ErrorAction SilentlyContinue
    if (-not (Test-Path -LiteralPath $oldBarsBin)) { return }
    [void](Invoke-SrcExe '--barre-dischi-stop')
    $old = { @(Get-AllRunning | Where-Object { $_.Path -and $_.Path -like ($oldBarsBin + '\*') }) }
    & $old | Stop-Process -Force -ErrorAction SilentlyContinue
    $deadline = (Get-Date).AddSeconds(5)
    while ((& $old).Count -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 200 }
    Remove-Item -LiteralPath $oldBarsBin -Recurse -Force -ErrorAction SilentlyContinue
    V 'tolta la vecchia seconda copia del programma (barre dei dischi): ora un solo OGD-Start.exe fa tutto'
}

# Program and icon pack (Modern always, Light for the light style), and the Run entry. The program must be closed.
function Install-Program {
    New-Item -ItemType Directory -Path $bin -Force | Out-Null
    Copy-Item -Path (Join-Path $src '*') -Destination $bin -Recurse -Force
    foreach ($p in @(@{ From = 'Win10Modern'; To = 'Modern' }, @{ From = 'Win10Light'; To = 'Light' })) {
        $from = Join-Path $PSScriptRoot ('Assets\' + $p.From)
        if (Test-Path -LiteralPath $from) {
            $to = Join-Path $bin ('icons\' + $p.To)
            New-Item -ItemType Directory -Path $to -Force | Out-Null
            Copy-Item -Path (Join-Path $from '*') -Destination $to -Recurse -Force
        }
    }
    V ("programma copiato in {0}" -f $bin)
    if (-not (Test-Path -LiteralPath $runKey)) { New-Item -Path $runKey -Force | Out-Null }
    New-ItemProperty -LiteralPath $runKey -Name $runName -Value ('"' + $exe + '"') -PropertyType String -Force | Out-Null
    V 'parte da solo a ogni accesso (chiave Run dell''utente, senza UAC)'
}

function Start-Program {
    try { Start-AsUser $exe '' } catch { V ('avvio non riuscito: ' + $_.Exception.Message) }
    return (Wait-Running)
}

# Nothing left to do: program, Run entry and choices away (the categories stay).
function Uninstall-Program {
    Stop-Program
    Remove-ItemProperty -LiteralPath $runKey -Name $runName -ErrorAction SilentlyContinue
    if (Test-Path -LiteralPath $bin) { Remove-Item -LiteralPath $bin -Recurse -Force -ErrorAction SilentlyContinue }
    Clear-Feature 'Menu'; Clear-Feature 'DriveBars'
}
