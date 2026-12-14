CXX ?= g++
WIN_CXX ?= x86_64-w64-mingw32-g++
CXXFLAGS = -O2 -std=c++17 -Wall -Wextra

.PHONY: all run windows clean

all: bowditch_sim

bowditch_sim: main.cpp pendulum.hpp svg_writer.hpp html_report.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o bowditch_sim

run: bowditch_sim
	./bowditch_sim

windows: main.cpp pendulum.hpp svg_writer.hpp html_report.hpp
	$(WIN_CXX) $(CXXFLAGS) -static main.cpp -o bowditch_sim.exe

clean:
	rm -f bowditch_sim bowditch_sim.exe
	rm -rf data
