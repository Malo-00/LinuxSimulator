@echo off
setlocal
cd /d "%~dp0"

if not exist build mkdir build

g++ -std=c++14 -Wall -Wextra -Wpedantic -Iinclude src\Node.cpp src\FileSystem.cpp src\Command.cpp src\BasicCommands.cpp src\FileCommands.cpp src\BigDashStats.cpp src\BigDashTree.cpp src\Shell.cpp tests\tests.cpp -o build\project_tests.exe
if errorlevel 1 (
    echo Test build failed.
    exit /b 1
)

build\project_tests.exe
if errorlevel 1 (
    echo One or more tests failed.
    exit /b 1
)

echo All tests passed.
endlocal
