CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc

BUILD_DIR := build
ASM_TARGET := $(BUILD_DIR)/assembler.exe
VM_TARGET := $(BUILD_DIR)/interpreter.exe
TEST_TARGET := $(BUILD_DIR)/test_runner.exe

CORE_SRCS := src/ir.cpp src/encoder.cpp src/vm.cpp
CORE_OBJS := $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SRCS))

ASM_OBJS := $(BUILD_DIR)/assembler_main.o $(CORE_OBJS)
VM_OBJS := $(BUILD_DIR)/interpreter_main.o $(CORE_OBJS)
TEST_OBJS := $(BUILD_DIR)/test_runner.o $(CORE_OBJS)

.PHONY: all clean test test-cli test-alu test-stage5

all: $(ASM_TARGET) $(VM_TARGET)

$(BUILD_DIR):
	if not exist "$(BUILD_DIR)" mkdir "$(BUILD_DIR)"

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/test_runner.o: tests/test_runner.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(ASM_TARGET): $(ASM_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(VM_TARGET): $(VM_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(TEST_TARGET): $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

test: $(TEST_TARGET) $(ASM_TARGET) $(VM_TARGET)
	$(TEST_TARGET)

test-cli: $(ASM_TARGET) $(VM_TARGET)
	$(ASM_TARGET) tests/spec_tests.json $(BUILD_DIR)/spec_test.bin --test
	$(ASM_TARGET) tests/copy_array.json $(BUILD_DIR)/copy_array.bin
	$(VM_TARGET) $(BUILD_DIR)/copy_array.bin $(BUILD_DIR)/copy_dump.csv 10 23
	type "$(BUILD_DIR)\copy_dump.csv"

test-alu: $(ASM_TARGET) $(VM_TARGET)
	$(ASM_TARGET) tests/lt_alu_test.json $(BUILD_DIR)/lt_alu_test.bin
	$(VM_TARGET) $(BUILD_DIR)/lt_alu_test.bin $(BUILD_DIR)/lt_alu_dump.csv 110 112
	type "$(BUILD_DIR)\lt_alu_dump.csv"

test-stage5: $(ASM_TARGET) $(VM_TARGET)
	$(ASM_TARGET) tests/vec5_lt_task.json $(BUILD_DIR)/vec5.bin
	$(VM_TARGET) $(BUILD_DIR)/vec5.bin $(BUILD_DIR)/vec5_dump.csv 200 204
	type "$(BUILD_DIR)\vec5_dump.csv"
	$(ASM_TARGET) tests/example1_ascending.json $(BUILD_DIR)/ex1.bin
	$(VM_TARGET) $(BUILD_DIR)/ex1.bin $(BUILD_DIR)/ex1_dump.csv 300 304
	type "$(BUILD_DIR)\ex1_dump.csv"
	$(ASM_TARGET) tests/example2_descending.json $(BUILD_DIR)/ex2.bin
	$(VM_TARGET) $(BUILD_DIR)/ex2.bin $(BUILD_DIR)/ex2_dump.csv 400 404
	type "$(BUILD_DIR)\ex2_dump.csv"
	$(ASM_TARGET) tests/example3_alternating.json $(BUILD_DIR)/ex3.bin
	$(VM_TARGET) $(BUILD_DIR)/ex3.bin $(BUILD_DIR)/ex3_dump.csv 500 504
	type "$(BUILD_DIR)\ex3_dump.csv"

clean:
	if exist "$(BUILD_DIR)" rmdir /s /q "$(BUILD_DIR)"