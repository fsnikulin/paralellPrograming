CXXFLAGS ?= -O3 -std=c++11 -Wall -Wextra
CPPFLAGS += -Icommon
SOURCES = main.cpp mandelbrotSerial.cpp mandelbrotThread.cpp common/ppm.cpp

.PHONY: all
all: build/mandelbrot

build/mandelbrot: $(SOURCES) common/CycleTimer.h
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -pthread $(SOURCES) -o $@
