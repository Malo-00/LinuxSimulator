@echo off
setlocal
cd /d "%~dp0"

if not exist build mkdir build

g++ -std=c++14 -Wall -Wextra -Wpedantic -Iinclude src\Node.cpp src\FileSystem.cpp src\Command.cpp src\BasicCommands.cpp src\FileCommands.cpp src\BigDashStats.cpp src\BigDashTree.cpp src\Shell.cpp src\main.cpp -o build\linux_simulator.exe
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)

echo Build successful: build\linux_simulator.exe
endlocal
