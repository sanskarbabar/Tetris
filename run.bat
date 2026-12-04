@echo off
cd /d "%~dp0"
if not exist build mkdir build
where clang++ >nul 2>&1
if not errorlevel 1 (
  clang++ -std=c++17 -mwindows cpp/gui.cpp -o build/tetris-gui.exe -lgdi32 -luser32
  goto :check
)
where g++ >nul 2>&1
if not errorlevel 1 (
  g++ -std=c++17 -mwindows cpp/gui.cpp -o build/tetris-gui.exe -lgdi32 -luser32
  goto :check
)
echo Neither clang++ nor g++ was found on PATH.
pause
exit /b 1
:check
if errorlevel 1 (
  echo Build failed.
  pause
  exit /b 1
)
start "" "%~dp0build\tetris-gui.exe"
