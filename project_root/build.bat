@echo off
REM ============================================
REM  gameEngine one-click build script (v2)
REM  Usage: build.bat            (double-click / cmd)
REM         build.bat nopause    (CI / 不想按任意键)
REM
REM  Toolchain: MinGW-w64 g++ (C++17) + SDL3
REM  SDL3 is vendored at ../third_party/SDL3, so the project
REM  builds on any machine that has g++ -- no hard-coded E:\ paths.
REM  Override the SDK location with:  set SDL3_DIR=D:\SDL3
REM
REM  NOTE: keep every comment in this file ENGLISH. cmd reads .bat as GBK,
REM        UTF-8 Chinese turns into garbage and gets executed as commands.
REM ============================================
setlocal
cd /d "%~dp0"

if "%SDL3_DIR%"=="" set SDL3_DIR=%~dp0..\third_party\SDL3

echo.
echo === Building gameEngine ===
echo   SDL3: %SDL3_DIR%
echo.

where g++ >nul 2>nul
if errorlevel 1 (
    echo [X] g++ not found. Install MinGW-w64 and add its bin to PATH.
    goto :fail
)
if not exist "%SDL3_DIR%\include\SDL3\SDL.h" (
    echo [X] SDL3 SDK not found: %SDL3_DIR%\include\SDL3\SDL.h
    echo     Put SDL3 there or set SDL3_DIR first.
    goto :fail
)

g++ -std=c++17 -O2 ^
 ..\main.cpp ^
 ..\engine\GameApp.cpp ..\engine\Scene.cpp ..\engine\SceneRegistry.cpp ^
 ..\engine\UI\Button.cpp ..\engine\UI\TextRenderer.cpp ..\engine\UI\HealthBar.cpp ^
 ..\engine\audio\Audio.cpp ..\engine\fx\ParticleSystem.cpp ^
 ..\game\TowerDefenseApp.cpp ^
 ..\game\UI\MainMenuScene.cpp ..\game\UI\GameScene.cpp ..\game\UI\GameSceneRender.cpp ^
 ..\game\UI\ResultScene.cpp ..\game\UI\SettingsScene.cpp ..\game\UI\HUD.cpp ^
 ..\game\gameplay\GameData.cpp ^
 ..\game\gameplay\Map\Map.cpp ..\game\gameplay\World\World.cpp ^
 ..\game\gameplay\Player\Player.cpp ..\game\gameplay\Wave\WaveManager.cpp ^
 ..\game\gameplay\Bullet\Bullet.cpp ..\game\gameplay\Command\PlaceTowerCommand.cpp ^
 ..\game\gameplay\Tower\Tower.cpp ..\game\gameplay\Tower\ArrowTower.cpp ^
 ..\game\gameplay\Tower\CannonTower.cpp ..\game\gameplay\Tower\MagicTower.cpp ^
 ..\game\gameplay\Tower\IceTower.cpp ..\game\gameplay\Tower\TarTower.cpp ^
 ..\game\gameplay\Tower\GoldTower.cpp ..\game\gameplay\Tower\TowerFactory.cpp ^
 ..\game\gameplay\Monster\Monster.cpp ..\game\gameplay\Monster\MonsterFactory.cpp ^
 ..\game\gameplay\Monster\OrdinaryMonster.cpp ..\game\gameplay\Monster\TankMonster.cpp ^
 ..\game\gameplay\Monster\FastMonster.cpp ..\game\gameplay\Monster\SplitMonster.cpp ^
 ..\game\gameplay\Monster\BomMonster.cpp ..\game\gameplay\Monster\PoisonMonster.cpp ^
 ..\game\gameplay\Monster\BossMonster.cpp ^
 -I "%SDL3_DIR%\include" -L "%SDL3_DIR%\lib" ^
 -lSDL3 -lgdi32 -luser32 ^
 -static-libgcc -static-libstdc++ ^
 -mwindows ^
 -o game.exe

if errorlevel 1 goto :fail

REM runtime data + DLL must sit next to the exe
if not exist data mkdir data
xcopy /E /I /Y "..\game\data" "data" >nul
copy /Y "%SDL3_DIR%\bin\SDL3.dll" "SDL3.dll" >nul

REM MinGW runtime DLLs: -static-libstdc++ still imports winpthread on this toolchain.
REM Copy them next to the exe so the game runs on machines without MinGW in PATH.
for /f "delims=" %%i in ('where g++') do set "GCCDIR=%%~dpi"
for %%D in (libwinpthread-1.dll libstdc++-6.dll libgcc_s_seh-1.dll) do (
    if exist "%GCCDIR%%%D" copy /Y "%GCCDIR%%%D" . >nul
)

echo.
echo [OK] Build success!  Run: game.exe   (or run.bat)
echo.
if /I not "%~1"=="nopause" pause
exit /b 0

:fail
echo.
echo [X] Build failed. See errors above.
if /I not "%~1"=="nopause" pause
exit /b 1
