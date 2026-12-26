@echo off
rem OGD RetroShell - COMPILA TUTTO con un doppio clic:
rem strumenti, DLL (compila + firma + manifest), OGD Start, motore C#, interfaccia #OGD, setup, cartella di rilascio.
rem Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
rem Setup e zip dell'SDK arrivano anche sul Desktop.
rem Opzioni (anche da riga di comando):  -SenzaDll  -SenzaSetup  -SenzaRilascio  -Rilasci "cartella"
setlocal
cd /d "%~dp0"
set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
rem 2.0.1.3: la PowerShell 7 piu recente che parte davvero (una impostata su "esegui come amministratore" viene saltata).
for /f "usebackq delims=" %%P in (`"%PS%" -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Trova-PowerShell.ps1"`) do set "PS=%%P"
"%PS%" -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Build-All.ps1" -SulDesktop %*
set "RC=%ERRORLEVEL%"
echo.
pause
exit /b %RC%
