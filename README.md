# Campus Quest - A COMSATS Scavenger Hunt

Single-player top-down 2D campus scavenger hunt. C++17, SFML 2.6.2.

## Build (Windows, WinLibs MinGW-w64 g++ and SFML 2.6.2)
1. Install the compiler and SFML 2.6.2 (matching GCC 13 MinGW 64-bit build).
2. If SFML is not in `C:\SFML-2.6.2`, run `set SFML_DIR=<your SFML folder>`.
3. Run `build.bat`, then `build\CampusQuest.exe` (game) or `build\logic_tests.exe` (unit tests).

CMake also works: `cmake -S . -B build -DSFML_DIR=<SFML>/lib/cmake/SFML` then `cmake --build build`.

## Controls
WASD / arrows: move. P or Esc: pause. F3: debug overlay. Enter: start.

## Folders
`include/`, `src/` code; `tests/` window-free unit tests; `assets/` game art (see `docs/ASSET_LICENSES.md`);
the game finds `assets/` relative to the executable, so it can be started from any folder.
Keep the install path free of non-English characters (SFML 2.6 opens files by narrow path).
