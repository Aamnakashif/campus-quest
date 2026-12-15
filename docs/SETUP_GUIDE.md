# Windows setup guide (VS Code + g++ + SFML 2.6.2)

IMPORTANT: use SFML **2.6.2**, not 3.x. Do NOT install SFML with MSYS2/pacman or vcpkg defaults: they now give SFML 3.x and this code will not compile.

## 1. Install the tools
1. VS Code (you have it). Install the extension **C/C++** (Microsoft) and optionally **CMake Tools**.
2. Git: https://git-scm.com/download/win  (accept defaults)
3. GitHub Desktop: https://desktop.github.com/
4. SFML 2.6.2: open https://www.sfml-dev.org/download/sfml/2.6.2/ and download **GCC 13.1.0 MinGW (SEH) - 64-bit**.
   Extract it so you get `C:\SFML-2.6.2` and inside it the folders `include`, `lib`, `bin`.
5. The compiler: on the SAME SFML download page, under the MinGW row, click the **WinLibs** link
   (the 64-bit, SEH, GCC 13.1.0 build). Download the .zip (or .7z) and extract it to `C:\mingw64`
   so that `C:\mingw64\bin\g++.exe` exists. The compiler version must match SFML's (13.1.0).

## 2. Add the compiler to PATH
Windows search > "Edit the system environment variables" > Environment Variables > select `Path` (User) > Edit > New > `C:\mingw64\bin` > OK.
Close and reopen VS Code. Check in the VS Code terminal:
```
g++ --version      (must say 13.1.0)
```

## 3. Build and run
Open the CampusQuest folder in VS Code (File > Open Folder). Then either press **Ctrl+Shift+B**, or in the terminal run:
```
.\build.bat
.\build\CampusQuest.exe
.\build\logic_tests.exe
```
`build.bat` assumes SFML is in `C:\SFML-2.6.2`. If you put it elsewhere, edit the `set SFML=` line at the top.
Expected: "BUILD OK", a game window opens, and the tests print `147 / 147 checks passed`.

## 4. If something goes wrong
| Problem | Fix |
|---|---|
| `g++ is not recognized` | PATH step not done, or VS Code not restarted. |
| `undefined reference to sf::...` or odd linker errors | Compiler version does not match SFML (must be GCC 13.1.0 SEH 64-bit). Use the CMake route below. |
| "sfml-graphics-2.dll was not found" | Run build.bat again (it copies the DLLs into `build`), and run the exe from the `build` folder. |
| "libstdc++-6.dll / libgcc_s_seh-1.dll not found" | `C:\mingw64\bin` is not on PATH. |
| Window opens then closes with a font error | Make sure `assets\fonts\font.ttf` exists in the project. |

### Fallback: let CMake build SFML with YOUR compiler (no version matching needed)
Install CMake (https://cmake.org/download/, tick "Add to PATH"), then in the project folder:
```
cmake -S . -B build-cmake -G "MinGW Makefiles"
cmake --build build-cmake
.\build-cmake\CampusQuest.exe
```
The first run downloads and builds SFML 2.6.2 (needs internet and Git, takes a few minutes).

## 5. GitHub (required by the brief)
1. github.com > New repository > name `campus-quest` > Public or Private (add your instructor if private) > Create.
2. In GitHub Desktop: File > Clone repository (or Add local repository for the CampusQuest folder), publish to GitHub.
3. **Each member commits their own work from their own GitHub account**, in small commits with clear messages
   ("Add PointItem class", "Add unit tests for ScoreManager"). The instructor checks individual contributions.
4. Commit the docs: report, UML image (docs/ folder), README. Never commit the `build` folder (already in .gitignore).
5. Put the repository link on the report title page.
Official 5-minute guide from your brief: https://docs.github.com/en/repositories/creating-and-managing-repositories/quickstart-for-repositories
