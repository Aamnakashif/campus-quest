@echo off
rem Builds Campus Quest and the unit tests with g++ (WinLibs MinGW-w64) and SFML 2.6.2.
rem If SFML is installed somewhere else, run:  set SFML_DIR=D:\path\to\SFML-2.6.2   before this script.
setlocal
if "%SFML_DIR%"=="" set SFML_DIR=C:\SFML-2.6.2
if not exist build mkdir build

set CORE=src\Area.cpp src\AssetManager.cpp src\Camera.cpp src\CampusMap.cpp src\Collectible.cpp src\Door.cpp src\LevelData.cpp src\Player.cpp src\PointItem.cpp src\ScoreManager.cpp src\TimeBonus.cpp
set FLAGS=-std=c++17 -O2 -Wall -Wextra -Iinclude -I"%SFML_DIR%\include"
set LIBS=-L"%SFML_DIR%\lib" -lsfml-graphics -lsfml-window -lsfml-system

g++ %FLAGS% %CORE% src\Game.cpp src\main.cpp -o build\CampusQuest.exe %LIBS%
if errorlevel 1 goto :fail
g++ %FLAGS% %CORE% tests\test_logic.cpp -o build\logic_tests.exe %LIBS%
if errorlevel 1 goto :fail

copy /Y "%SFML_DIR%\bin\sfml-graphics-2.dll" build\ >nul
copy /Y "%SFML_DIR%\bin\sfml-window-2.dll" build\ >nul
copy /Y "%SFML_DIR%\bin\sfml-system-2.dll" build\ >nul
rem The SFML DLLs and the game need the MinGW runtime DLLs; copy them from the compiler folder
rem so the game also starts on a PC that has no MinGW on its PATH.
for /f "delims=" %%i in ('where g++') do set "GPPDIR=%%~dpi" & goto :copyruntime
:copyruntime
for %%d in (libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll) do if exist "%GPPDIR%%%d" copy /Y "%GPPDIR%%%d" build\ >nul
echo Build OK. Run build\CampusQuest.exe or build\logic_tests.exe
exit /b 0

:fail
echo Build FAILED.
exit /b 1
