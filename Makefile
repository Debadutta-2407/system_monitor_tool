# Makefile for System Monitor Tool

CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra
LDFLAGS = -lpthread
TARGET = sysmonitor
SOURCE = system_monitor.cpp

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	sudo ./$(TARGET)

.PHONY: all clean run
