@echo off
REM Build (if needed) then launch the game.
setlocal
cd /d "%~dp0"

if not exist game.exe (
    call build.bat nopause
    if errorlevel 1 exit /b 1
)
start "" game.exe
