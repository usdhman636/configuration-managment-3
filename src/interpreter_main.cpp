#include "encoder.hpp"
#include "vm.hpp"

#include <cstddef>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

uvm::ByteBuffer read_binary_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        throw std::runtime_error("Failed to open binary file: " + path);
    }
    const std::streamsize size = in.tellg();
    if (size < 0) {
        throw std::runtime_error("Failed to determine binary file size: " + path);
    }
    in.seekg(0, std::ios::beg);

    uvm::ByteBuffer buffer(static_cast<std::size_t>(size));
    if (size > 0) {
        in.read(reinterpret_cast<char*>(buffer.data()), size);
        if (!in) {
            throw std::runtime_error("Failed reading binary file: " + path);
        }
    }
    return buffer;
}

std::size_t parse_address(const std::string& text) {
    std::size_t idx = 0;
    const unsigned long long val = std::stoull(text, &idx, 10);
    if (idx != text.size()) {
        throw std::runtime_error("Invalid address argument: " + text);
    }
    return static_cast<std::size_t>(val);
}

void print_usage() {
    std::cerr << "Usage: interpreter <program.bin> <dump.csv> <start_addr> <end_addr>\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 5) {
        print_usage();
        return 1;
    }

    try {
        const std::string bin_path = argv[1];
        const std::string csv_path = argv[2];
        uvm::MemoryRange range;
        range.start = parse_address(argv[3]);
        range.end = parse_address(argv[4]);

        const uvm::ByteBuffer code = read_binary_file(bin_path);
        uvm::VirtualMachine vm;
        vm.load_program(code);
        vm.run();
        vm.dump_memory_csv(csv_path, range);

        std::cout << "Executed " << code.size()
                  << " bytes of code; dumped memory [" << range.start
                  << ".." << range.end << "] to " << csv_path << "\n";
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}