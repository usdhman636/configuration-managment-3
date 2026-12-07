#include "encoder.hpp"

#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace uvm {

namespace {

constexpr uint32_t OPCODE_MASK_7BIT = 0x7Fu;
constexpr uint32_t OPERAND_MASK_12BIT = 0xFFFu;
constexpr uint32_t OPERAND_B_SHIFT = 7u;
constexpr uint32_t BYTE_MASK_8BIT = 0xFFu;
constexpr uint32_t BYTE_0_SHIFT = 0u;
constexpr uint32_t BYTE_1_SHIFT = 8u;
constexpr uint32_t BYTE_2_SHIFT = 16u;
constexpr std::size_t SIZE_ONE_BYTE = 1;
constexpr std::size_t SIZE_THREE_BYTES = 3;

}  // namespace

ByteBuffer encode_instruction(const InstructionIR& inst) {
    ByteBuffer out;
    if (inst.size_bytes == SIZE_ONE_BYTE) {
        out.push_back(static_cast<uint8_t>(inst.opcode_a & OPCODE_MASK_7BIT));
        return out;
    }

    if (inst.size_bytes == SIZE_THREE_BYTES) {
        if (!inst.operand_b.has_value() || *inst.operand_b > MAX_B_OPERAND) {
            throw std::runtime_error("Encoder error: invalid operand B for 3-byte instruction");
        }
        const uint32_t b_masked = (*inst.operand_b) & OPERAND_MASK_12BIT;
        const uint32_t a_masked = static_cast<uint32_t>(inst.opcode_a) & OPCODE_MASK_7BIT;
        const uint32_t word = a_masked | (b_masked << OPERAND_B_SHIFT);

        out.push_back(static_cast<uint8_t>((word >> BYTE_0_SHIFT) & BYTE_MASK_8BIT));
        out.push_back(static_cast<uint8_t>((word >> BYTE_1_SHIFT) & BYTE_MASK_8BIT));
        out.push_back(static_cast<uint8_t>((word >> BYTE_2_SHIFT) & BYTE_MASK_8BIT));
        return out;
    }

    throw std::runtime_error("Encoder error: unsupported instruction byte size");
}

ByteBuffer encode_program(const ProgramIR& program) {
    ByteBuffer machine_code;
    for (const auto& inst : program) {
        ByteBuffer encoded = encode_instruction(inst);
        machine_code.insert(machine_code.end(), encoded.begin(), encoded.end());
    }
    return machine_code;
}

void print_bytes_test_output(const ByteBuffer& bytes) {
    std::cout << std::uppercase << std::hex << std::setfill('0');
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i > 0) {
            std::cout << ' ';
        }
        std::cout << "0x" << std::setw(2) << static_cast<unsigned int>(bytes[i]);
    }
    std::cout << std::dec << std::nouppercase << '\n';
}

}  // namespace uvm