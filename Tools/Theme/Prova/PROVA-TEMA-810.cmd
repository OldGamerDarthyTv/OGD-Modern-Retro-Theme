@echo off
rem OGD RetroShell - prova del tema sperimentale OGD Retro 8/10 (solo VM o Windows Sandbox)
rem Copyright (C) 2026 #OGD Productions (Luigi Sestili Spurio) - GPL-3.0-or-later
setlocal
chcp 65001 >nul
title OGD Retro 8/10 - prova (VM / Sandbox)
set "PSModulePath="
set "PS1=%~dp0Prova-Tema-810.ps1"
:menu
cls
echo.
echo   OGD Retro 8/10 - prova del tema sperimentale
echo   Da usare SOLO in una VM o in Windows Sandbox. Serve UltraUXThemePatcher.
echo.
echo   [1] Controlla (build, UltraUXThemePatcher, stato)
echo   [2] Applica il tema CHIARO e apri la finestra di prova
echo   [3] Applica il tema SCURO e apri la finestra di prova
echo   [4] Torna al tema precedente
echo   [5] Togli i file del tema (dopo la voce 4)
echo   [0] Esci
echo.
set "S="
set /p "S=  Scelta: "
if "%S%"=="1" set "A=-Action Inspect" & goto run
if "%S%"=="2" set "A=-Action Apply -Mode Light" & goto run
if "%S%"=="3" set "A=-Action Apply -Mode Dark" & goto run
if "%S%"=="4" set "A=-Action Rollback" & goto run
if "%S%"=="5" set "A=-Action Uninstall" & goto run
if "%S%"=="0" goto :eof
goto menu
:run
echo.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%PS1%" %A%
echo.
echo   I risultati sono nella cartella Risultati del pacchetto.
pause
goto menu
