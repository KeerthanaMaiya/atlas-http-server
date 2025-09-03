# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic -pthread

# Source files
SRCS = src/main.cpp src/Server.cpp src/ThreadPool.cpp
OBJS = $(SRCS:.cpp=.o)
TARGET = httpserver

# Default target
all: $(TARGET)

# Link the final executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

# Clean build artifacts
clean:
	rm -f $(TARGET) src/*.o

.PHONY: all clean