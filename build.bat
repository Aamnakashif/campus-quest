@echo off
REM Builds Campus Quest with g++ (MinGW 13.1.0) and SFML 2.6.2.
REM Change SFML below if you extracted SFML somewhere else.
set SFML=C:\SFML-2.6.2
if exist "C:\Qt\Tools\mingw1310_64\bin\g++.exe" set "PATH=C:\Qt\Tools\mingw1310_64\bin;%PATH%"

if not exist build mkdir build

g++ -std=c++17 -Wall -Wextra -Iinclude -I%SFML%\include ^
    src\main.cpp src\Game.cpp src\AssetManager.cpp src\Camera.cpp ^
    src\Collectible.cpp src\PointItem.cpp src\TimeBonus.cpp ^
    src\QuestItem.cpp src\QuestManager.cpp src\NPC.cpp src\RandomSpawnManager.cpp ^
    src\ScoreManager.cpp src\CampusMap.cpp src\Player.cpp src\LevelData.cpp ^
    -o build\CampusQuest.exe -L%SFML%\lib -lsfml-graphics -lsfml-window -lsfml-system -mwindows
if errorlevel 1 (echo BUILD FAILED & exit /b 1)

g++ -std=c++17 -Wall -Wextra -Iinclude -I%SFML%\include ^
    tests\test_logic.cpp src\AssetManager.cpp src\Camera.cpp ^
    src\Collectible.cpp src\PointItem.cpp src\TimeBonus.cpp ^
    src\QuestItem.cpp src\QuestManager.cpp src\NPC.cpp src\RandomSpawnManager.cpp ^
    src\ScoreManager.cpp src\CampusMap.cpp src\Player.cpp src\LevelData.cpp ^
    -o build\logic_tests.exe -L%SFML%\lib -lsfml-graphics -lsfml-window -lsfml-system
if errorlevel 1 (echo TEST BUILD FAILED & exit /b 1)

copy /Y %SFML%\bin\sfml-graphics-2.dll build\ >nul
copy /Y %SFML%\bin\sfml-window-2.dll   build\ >nul
copy /Y %SFML%\bin\sfml-system-2.dll   build\ >nul

REM Copy the MinGW C++ runtime next to the exe so it also runs outside a dev shell.
if exist "C:\Qt\Tools\mingw1310_64\bin\libstdc++-6.dll" (
    copy /Y "C:\Qt\Tools\mingw1310_64\bin\libstdc++-6.dll" build\ >nul
    copy /Y "C:\Qt\Tools\mingw1310_64\bin\libgcc_s_seh-1.dll" build\ >nul
    copy /Y "C:\Qt\Tools\mingw1310_64\bin\libwinpthread-1.dll" build\ >nul
) else (
    for %%D in (libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll) do (
        for /f "delims=" %%P in ('g++ --print-file-name=%%D') do (
            if not "%%P"=="%%D" copy /Y "%%P" build\ >nul
        )
    )
)

echo BUILD OK
echo   Run the game : build\CampusQuest.exe
echo   Run the tests: build\logic_tests.exe
