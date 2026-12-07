#ifndef UVM_VM_HPP
#define UVM_VM_HPP

#include "encoder.hpp"
#include "ir.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace uvm {

constexpr std::size_t DEFAULT_DATA_MEMORY_WORDS = 4096;

struct MemoryRange {
    std::size_t start = 0;
    std::size_t end = 0;  // Inclusive
};

class VirtualMachine {
public:
    explicit VirtualMachine(std::size_t data_memory_size = DEFAULT_DATA_MEMORY_WORDS);

    void load_program(const ByteBuffer& code);
    void run();
    void dump_memory_csv(const std::string& csv_path, const MemoryRange& range) const;

    int64_t read_data_word(std::size_t address) const;
    void write_data_word(std::size_t address, int64_t value);

private:
    InstructionIR decode_at(std::size_t& pc) const;
    int64_t pop_stack();
    void push_stack(int64_t value);
    void execute_instruction(const InstructionIR& inst);

    ByteBuffer code_memory_;
    std::vector<int64_t> data_memory_;
    std::vector<int64_t> stack_;
};

}  // namespace uvm

#endif