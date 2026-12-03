@echo off
setlocal
where g++ >nul 2>&1
if %errorlevel%==0 (
  g++ -std=c++17 -O2 -Wall -Wextra -mwindows -static src/main.cpp src/renderer.cpp src/audio.cpp src/data.cpp src/sprites.cpp src/battle.cpp src/game.cpp -lgdi32 -luser32 -lwinmm -o underfall.exe
  if %errorlevel%==0 echo Built underfall.exe successfully!
  exit /b %errorlevel%
)
echo g++ not found in PATH. Please install MinGW-w64 or use CMake with MSVC.
exit /b 1
