# Build with:  mingw32-make      (Windows MinGW)   or   make   (Linux/macOS)
CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -Iinclude
SRC      = $(wildcard src/*.cpp)

wms.exe: $(SRC) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o wms.exe

run: wms.exe
	./wms.exe

test: wms.exe
	./wms.exe < tests/dry_run_input.txt
