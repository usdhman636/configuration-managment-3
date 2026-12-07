#ifndef UVM_IR_HPP
#define UVM_IR_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace uvm {

constexpr uint8_t OP_LOAD_CONST = 59;
constexpr uint8_t OP_READ_MEM = 49;
constexpr uint8_t OP_WRITE_MEM = 85;
constexpr uint8_t OP_LESS_THAN = 10;

constexpr uint32_t MAX_B_OPERAND = (1u << 12) - 1u;  // Bits 7..18 -> 12 bits (0..4095)

struct InstructionIR {
    std::string mnemonic;
    uint8_t opcode_a = 0;
    std::optional<uint32_t> operand_b;
    std::size_t size_bytes = 1;
};

using ProgramIR = std::vector<InstructionIR>;

ProgramIR parse_assembly_json(const std::string& json_text);
void print_ir_test_output(const ProgramIR& program);

}  // namespace uvm

#endif