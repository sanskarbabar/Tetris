# Tetris C++

A C++17 Tetris game with a native Windows graphical interface. The game includes a 10 by 20 board, colored tetrominoes, ghost piece, seven-bag randomization, SRS wall kicks, hold, undo, scoring, and increasing gravity. The graphical interface uses the Windows API and needs no third-party graphics libraries.

## Run on Windows

Install LLVM/Clang with `clang++` on your PATH, then double-click [run-cpp.bat](run-cpp.bat). It builds and starts the graphical game. Or build it from PowerShell:

```powershell
mkdir build -ErrorAction SilentlyContinue
clang++ -std=c++17 -municode -mwindows cpp/gui.cpp -o build/tetris-gui.exe -lgdi32 -luser32
.\build\tetris-gui.exe
```

The graphical interface is Windows-only. A portable terminal version is available in `cpp/main.cpp`.

## CMake

With CMake and a working C++17 compiler and build tool:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

On Windows, `tetris` is the graphical game and `tetris_terminal` is the terminal version. Executables are in the build directory or its configuration subdirectory.

## Controls

- Left/right arrows or A/D: move
- Down arrow or S: soft drop
- Up arrow or X: rotate clockwise; Z: rotate counterclockwise
- Space: hard drop; C or Shift: hold
- U: undo the last hard drop or hold
- P or Escape: pause; R: restart

The graphical window also has pause and restart buttons. Undo restores the board, score, piece queue, and random generator to the snapshot before a hard drop or hold. Gravity and soft drops can also lock a piece; these do not create an undo snapshot, matching the original game.

This standalone game does not include accounts or an online leaderboard.

