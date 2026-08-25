CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g
SRCS := $(wildcard src/*.cpp)
TARGET := build/shell

.PHONY: all debug clean

all: $(TARGET)

$(TARGET): $(SRCS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

debug: CXXFLAGS += -fsanitize=address,undefined
debug: $(TARGET)

clean:
	rm -rf build
