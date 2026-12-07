#ifndef UVM_ENCODER_HPP
#define UVM_ENCODER_HPP

#include "ir.hpp"

#include <cstdint>
#include <vector>

namespace uvm {

using ByteBuffer = std::vector<uint8_t>;

ByteBuffer encode_instruction(const InstructionIR& inst);
ByteBuffer encode_program(const ProgramIR& program);
void print_bytes_test_output(const ByteBuffer& bytes);

}  // namespace uvm

#endif