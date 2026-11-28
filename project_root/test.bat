@echo off
REM ============================================
REM  gameplay logic tests (no window, no rendering)
REM  Usage: test.bat
REM  Exit code 0 = all checks passed.
REM ============================================
setlocal
cd /d "%~dp0"

if "%SDL3_DIR%"=="" set SDL3_DIR=%~dp0..\third_party\SDL3

echo.
echo === Building gameplay tests ===
echo.

g++ -std=c++17 -O2 ^
 ..\test\gameplay_tests.cpp ^
 ..\game\gameplay\Map\Map.cpp ..\game\gameplay\World\World.cpp ^
 ..\game\gameplay\Player\Player.cpp ..\game\gameplay\Wave\WaveManager.cpp ^
 ..\game\gameplay\Bullet\Bullet.cpp ^
 ..\game\gameplay\Command\PlaceTowerCommand.cpp ^
 ..\game\gameplay\Tower\Tower.cpp ..\game\gameplay\Tower\ArrowTower.cpp ^
 ..\game\gameplay\Tower\CannonTower.cpp ..\game\gameplay\Tower\MagicTower.cpp ^
 ..\game\gameplay\Tower\IceTower.cpp ..\game\gameplay\Tower\TarTower.cpp ^
 ..\game\gameplay\Tower\GoldTower.cpp ..\game\gameplay\Tower\TowerFactory.cpp ^
 ..\game\gameplay\Monster\Monster.cpp ..\game\gameplay\Monster\MonsterFactory.cpp ^
 ..\game\gameplay\Monster\OrdinaryMonster.cpp ..\game\gameplay\Monster\TankMonster.cpp ^
 ..\game\gameplay\Monster\FastMonster.cpp ..\game\gameplay\Monster\SplitMonster.cpp ^
 ..\game\gameplay\Monster\BomMonster.cpp ..\game\gameplay\Monster\PoisonMonster.cpp ^
 ..\game\gameplay\Monster\BossMonster.cpp ^
 -I "%SDL3_DIR%\include" -L "%SDL3_DIR%\lib" -lSDL3 ^
 -static-libgcc -static-libstdc++ ^
 -o tests.exe

if errorlevel 1 (
    echo [X] Test build failed.
    exit /b 1
)

REM runtime DLLs for the test exe (same story as build.bat)
copy /Y "%SDL3_DIR%\bin\SDL3.dll" . >nul
for /f "delims=" %%i in ('where g++') do set "GCCDIR=%%~dpi"
for %%D in (libwinpthread-1.dll libstdc++-6.dll libgcc_s_seh-1.dll) do (
    if exist "%GCCDIR%%%D" copy /Y "%GCCDIR%%%D" . >nul
)

tests.exe
set TEST_ERR=%errorlevel%
if not %TEST_ERR% == 0 (
    echo.
    echo [X] Tests failed.
) else (
    echo.
    echo [OK] All tests passed.
)
exit /b %TEST_ERR%
