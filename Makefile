CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc

BUILD_DIR := build
ASM_TARGET := $(BUILD_DIR)/assembler.exe

ASM_SRCS := src/assembler_main.cpp src/ir.cpp src/encoder.cpp
ASM_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(ASM_SRCS))

.PHONY: all clean test

all: $(ASM_TARGET)

$(BUILD_DIR):
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ASM_TARGET): $(ASM_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(ASM_TARGET)
	$(ASM_TARGET) tests/spec_tests.json $(BUILD_DIR)/spec_test.bin --test

clean:
	if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"