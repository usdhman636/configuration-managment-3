#include "encoder.hpp"
#include "ir.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Failed to open input file: " + path);
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void write_binary_file(const std::string& path, const uvm::ByteBuffer& data) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("Failed to open output file: " + path);
    }
    if (!data.empty()) {
        out.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size()));
    }
    if (!out) {
        throw std::runtime_error("Failed to write binary output: " + path);
    }
}

void print_usage() {
    std::cerr << "Usage: assembler <input.json> <output.bin> [--test|-t]\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 3 || argc > 4) {
        print_usage();
        return 1;
    }

    std::string input_path = argv[1];
    std::string output_path = argv[2];
    bool test_mode = false;

    if (argc == 4) {
        std::string flag = argv[3];
        if (flag == "--test" || flag == "-t") {
            test_mode = true;
        } else {
            print_usage();
            return 1;
        }
    }

    try {
        std::string source = read_file(input_path);
        uvm::ProgramIR ir = uvm::parse_assembly_json(source);
        uvm::ByteBuffer machine_code = uvm::encode_program(ir);
        write_binary_file(output_path, machine_code);

        std::cout << "Binary output size: " << machine_code.size() << " bytes\n";
        if (test_mode) {
            uvm::print_ir_test_output(ir);
            uvm::print_bytes_test_output(machine_code);
        }
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}