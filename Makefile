CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc

BUILD_DIR := build
ASM_TARGET := $(BUILD_DIR)/assembler.exe
VM_TARGET := $(BUILD_DIR)/interpreter.exe

ASM_SRCS := src/assembler_main.cpp src/ir.cpp src/encoder.cpp
ASM_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(ASM_SRCS))

VM_SRCS := src/interpreter_main.cpp src/vm.cpp
VM_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(VM_SRCS))

.PHONY: all clean test test-copy

all: $(ASM_TARGET) $(VM_TARGET)

$(BUILD_DIR):
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ASM_TARGET): $(ASM_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(VM_TARGET): $(VM_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(ASM_TARGET)
	$(ASM_TARGET) tests/spec_tests.json $(BUILD_DIR)/spec_test.bin --test

test-copy: $(ASM_TARGET) $(VM_TARGET)
	$(ASM_TARGET) tests/copy_array.json $(BUILD_DIR)/copy_array.bin
	$(VM_TARGET) $(BUILD_DIR)/copy_array.bin $(BUILD_DIR)/copy_dump.csv 10 23
	type "$(BUILD_DIR)\copy_dump.csv"

clean:
	if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"