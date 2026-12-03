@echo off
cd /d "%~dp0"
where clang++ >nul 2>&1
if errorlevel 1 (
  echo clang++ was not found. Install LLVM/Clang and add it to PATH.
  pause
  exit /b 1
)
if not exist build mkdir build
clang++ -std=c++17 -municode -mwindows cpp/gui.cpp -o build/tetris-gui.exe -lgdi32 -luser32
if errorlevel 1 (
  echo Build failed.
  pause
  exit /b 1
)
start "" "%~dp0build\tetris-gui.exe"
