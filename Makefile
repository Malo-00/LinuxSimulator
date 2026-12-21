CXX ?= g++
CXXFLAGS ?= -std=c++14 -Wall -Wextra -Wpedantic -Iinclude

COMMON = src/Node.cpp src/FileSystem.cpp src/Command.cpp src/BasicCommands.cpp src/FileCommands.cpp src/BigDashStats.cpp src/BigDashTree.cpp src/Shell.cpp

.PHONY: all test clean

all: linux_simulator

linux_simulator: $(COMMON) src/main.cpp
	$(CXX) $(CXXFLAGS) $(COMMON) src/main.cpp -o linux_simulator

project_tests: $(COMMON) tests/tests.cpp
	$(CXX) $(CXXFLAGS) $(COMMON) tests/tests.cpp -o project_tests

test: project_tests
	./project_tests

clean:
	rm -f linux_simulator project_tests linux_simulator.exe project_tests.exe
