#include "encoder.hpp"
#include "ir.hpp"
#include "vm.hpp"

#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <algorithm>

namespace {

std::string read_text_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Cannot open file: " + path);
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string content = ss.str();
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());
    return content;
}

void test_stage1_ir_parsing() {
    const std::string json = read_text_file("tests/spec_tests.json");
    const uvm::ProgramIR ir = uvm::parse_assembly_json(json);

    assert(ir.size() == 4);
    assert(ir[0].opcode_a == uvm::OP_LOAD_CONST && ir[0].operand_b == 255u && ir[0].size_bytes == 3);
    assert(ir[1].opcode_a == uvm::OP_READ_MEM && !ir[1].operand_b.has_value() && ir[1].size_bytes == 1);
    assert(ir[2].opcode_a == uvm::OP_WRITE_MEM && !ir[2].operand_b.has_value() && ir[2].size_bytes == 1);
    assert(ir[3].opcode_a == uvm::OP_LESS_THAN && ir[3].operand_b == 611u && ir[3].size_bytes == 3);

    bool threw_out_of_range = false;
    try {
        (void)uvm::parse_assembly_json(R"([{"op": "load_const", "b": 4096}])");
    } catch (const std::exception&) {
        threw_out_of_range = true;
    }
    assert(threw_out_of_range);

    std::cout << "[PASS] Stage 1: IR parsing & operand validation\n";
}

void test_stage2_spec_encoding() {
    const std::string json = read_text_file("tests/spec_tests.json");
    const uvm::ProgramIR ir = uvm::parse_assembly_json(json);
    const uvm::ByteBuffer bytes = uvm::encode_program(ir);

    const uvm::ByteBuffer expected = {
        0xBB, 0x7F, 0x00,  // A=59, B=255
        0x31,              // A=49
        0x55,              // A=85
        0x8A, 0x31, 0x01   // A=10, B=611
    };
    assert(bytes == expected);

    std::cout << "[PASS] Stage 2: Exact specification byte sequences (8 bytes)\n";
}

void test_stage3_memory_and_array_copy() {
    const std::string json = read_text_file("tests/copy_array.json");
    const uvm::ProgramIR ir = uvm::parse_assembly_json(json);
    const uvm::ByteBuffer code = uvm::encode_program(ir);

    uvm::VirtualMachine vm;
    vm.load_program(code);
    vm.run();

    assert(vm.read_data_word(10) == 11 && vm.read_data_word(20) == 11);
    assert(vm.read_data_word(11) == 22 && vm.read_data_word(21) == 22);
    assert(vm.read_data_word(12) == 33 && vm.read_data_word(22) == 33);
    assert(vm.read_data_word(13) == 44 && vm.read_data_word(23) == 44);

    const std::string csv_path = "build/test_stage3_dump.csv";
    vm.dump_memory_csv(csv_path, {20, 23});
    const std::string csv = read_text_file(csv_path);
    const std::string expected_csv =
        "address,value\n"
        "20,11\n"
        "21,22\n"
        "22,33\n"
        "23,44\n";
    assert(csv == expected_csv);
    std::remove(csv_path.c_str());

    // Verify stack underflow protection
    bool threw_underflow = false;
    try {
        uvm::VirtualMachine bad_vm;
        bad_vm.load_program({0x31});  // read_mem on empty stack
        bad_vm.run();
    } catch (const std::exception&) {
        threw_underflow = true;
    }
    assert(threw_underflow);

    std::cout << "[PASS] Stage 3: Memory read/write, array copy & CSV dump\n";
}

void test_stage4_alu_less_than() {
    const std::string json = read_text_file("tests/lt_alu_test.json");
    const uvm::ProgramIR ir = uvm::parse_assembly_json(json);
    const uvm::ByteBuffer code = uvm::encode_program(ir);

    uvm::VirtualMachine vm;
    vm.load_program(code);
    vm.run();

    assert(vm.read_data_word(110) == 1);
    assert(vm.read_data_word(111) == 0);
    assert(vm.read_data_word(112) == 0);

    const std::string csv_path = "build/test_stage4_dump.csv";
    vm.dump_memory_csv(csv_path, {110, 112});
    const std::string csv = read_text_file(csv_path);
    const std::string expected_csv =
        "address,value\n"
        "110,1\n"
        "111,0\n"
        "112,0\n";
    assert(csv == expected_csv);
    std::remove(csv_path.c_str());

    std::cout << "[PASS] Stage 4: ALU '<' comparison and memory verification\n";
}

void run_and_check_vector(const std::string& json_path,
                          std::size_t base_addr,
                          const std::vector<int64_t>& expected_vec,
                          const std::string& csv_path) {
    const std::string json = read_text_file(json_path);
    const uvm::ProgramIR ir = uvm::parse_assembly_json(json);
    const uvm::ByteBuffer code = uvm::encode_program(ir);

    uvm::VirtualMachine vm;
    vm.load_program(code);
    vm.run();

    const std::size_t end_addr = base_addr + expected_vec.size() - 1;
    for (std::size_t i = 0; i < expected_vec.size(); ++i) {
        assert(vm.read_data_word(base_addr + i) == expected_vec[i]);
    }

    vm.dump_memory_csv(csv_path, {base_addr, end_addr});
    std::string expected_csv = "address,value\n";
    for (std::size_t i = 0; i < expected_vec.size(); ++i) {
        expected_csv += std::to_string(base_addr + i) + "," +
                        std::to_string(expected_vec[i]) + "\n";
    }
    const std::string actual_csv = read_text_file(csv_path);
    assert(actual_csv == expected_csv);
    std::remove(csv_path.c_str());
}

void test_stage5_vector5_and_examples() {
    run_and_check_vector("tests/vec5_lt_task.json", 200,
                         {1, 0, 0, 0, 1}, "build/test_vec5.csv");
    run_and_check_vector("tests/example1_ascending.json", 300,
                         {1, 1, 1, 1, 1}, "build/test_ex1.csv");
    run_and_check_vector("tests/example2_descending.json", 400,
                         {0, 1, 0, 0, 0}, "build/test_ex2.csv");
    run_and_check_vector("tests/example3_alternating.json", 500,
                         {1, 0, 1, 0, 0}, "build/test_ex3.csv");

    std::cout << "[PASS] Stage 5: 5-element vector '<' task & 3 examples\n";
}

}  // namespace

int main() {
    try {
        test_stage1_ir_parsing();
        test_stage2_spec_encoding();
        test_stage3_memory_and_array_copy();
        test_stage4_alu_less_than();
        test_stage5_vector5_and_examples();
        std::cout << "All Stages 1-5 tests passed!\n";
    } catch (const std::exception& ex) {
        std::cerr << "[FAIL] Unexpected exception: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}