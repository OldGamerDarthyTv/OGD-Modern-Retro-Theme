#requires -Version 5.1
# OGD Modern Retro Theme - prints the newest PowerShell 7 that really starts, or Windows PowerShell 5.1 (used by COMPILA-TUTTO.cmd).
# A pwsh.exe set to "run as administrator" is refused by Windows when started from a normal window: it is skipped.
# Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio)
# SPDX-License-Identifier: GPL-3.0-or-later
$best = $null; $bestVer = [version]'0.0'
$list = @(Get-Command pwsh.exe -All -ErrorAction SilentlyContinue | ForEach-Object { $_.Source }) + "$env:ProgramFiles\PowerShell\7\pwsh.exe" + "$env:LOCALAPPDATA\Microsoft\WindowsApps\pwsh.exe"
foreach ($f in ($list | Select-Object -Unique)) {
    try {
        $si = New-Object Diagnostics.ProcessStartInfo $f, '-NoProfile -NoLogo -Command "$PSVersionTable.PSVersion.ToString()"'
        $si.UseShellExecute = $false; $si.RedirectStandardOutput = $true; $si.CreateNoWindow = $true
        $p = [Diagnostics.Process]::Start($si)
        $text = $p.StandardOutput.ReadToEnd(); $p.WaitForExit()
        if ($p.ExitCode -eq 0 -and $text -match '^\s*(\d+\.\d+\.\d+)' -and [version]$Matches[1] -gt $bestVer) { $best = $f; $bestVer = [version]$Matches[1] }
    } catch { }   # not there, or it does not start
}
if ($best) { $best } else { "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" }
