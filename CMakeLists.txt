cmake_minimum_required(VERSION 3.10)
project(LinuxSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PROJECT_SOURCES
    src/Node.cpp
    src/FileSystem.cpp
    src/Command.cpp
    src/BasicCommands.cpp
    src/FileCommands.cpp
    src/BigDashStats.cpp
    src/BigDashTree.cpp
    src/Shell.cpp
)

add_executable(linux_simulator ${PROJECT_SOURCES} src/main.cpp)
target_include_directories(linux_simulator PRIVATE include)

add_executable(project_tests ${PROJECT_SOURCES} tests/tests.cpp)
target_include_directories(project_tests PRIVATE include)

enable_testing()
add_test(NAME simulator_tests COMMAND project_tests)
