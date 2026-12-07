#include "vm.hpp"

#include <fstream>
#include <stdexcept>

namespace uvm {

namespace {

constexpr uint32_t OPCODE_MASK_7BIT = 0x7Fu;
constexpr uint32_t OPERAND_MASK_12BIT = 0xFFFu;
constexpr uint32_t OPERAND_B_SHIFT = 7u;
constexpr std::size_t SIZE_ONE_BYTE = 1;
constexpr std::size_t SIZE_THREE_BYTES = 3;

}  // namespace

VirtualMachine::VirtualMachine(std::size_t data_memory_size)
    : data_memory_(data_memory_size, 0) {}

void VirtualMachine::load_program(const ByteBuffer& code) {
    code_memory_ = code;
    stack_.clear();
}

int64_t VirtualMachine::pop_stack() {
    if (stack_.empty()) {
        throw std::runtime_error("VM runtime error: stack underflow");
    }
    int64_t top = stack_.back();
    stack_.pop_back();
    return top;
}

void VirtualMachine::push_stack(int64_t value) {
    stack_.push_back(value);
}

int64_t VirtualMachine::read_data_word(std::size_t address) const {
    if (address >= data_memory_.size()) {
        throw std::runtime_error("VM runtime error: data read out of bounds");
    }
    return data_memory_[address];
}

void VirtualMachine::write_data_word(std::size_t address, int64_t value) {
    if (address >= data_memory_.size()) {
        throw std::runtime_error("VM runtime error: data write out of bounds");
    }
    data_memory_[address] = value;
}

InstructionIR VirtualMachine::decode_at(std::size_t& pc) const {
    if (pc >= code_memory_.size()) {
        throw std::runtime_error("VM decode error: program counter out of bounds");
    }

    const uint8_t b0 = code_memory_[pc];
    const uint8_t opcode_a = static_cast<uint8_t>(b0 & OPCODE_MASK_7BIT);

    InstructionIR inst;
    inst.opcode_a = opcode_a;

    if (opcode_a == OP_READ_MEM) {
        inst.mnemonic = "read_mem";
        inst.size_bytes = SIZE_ONE_BYTE;
        pc += SIZE_ONE_BYTE;
        return inst;
    }

    if (opcode_a == OP_WRITE_MEM) {
        inst.mnemonic = "write_mem";
        inst.size_bytes = SIZE_ONE_BYTE;
        pc += SIZE_ONE_BYTE;
        return inst;
    }

    if (opcode_a == OP_LOAD_CONST || opcode_a == OP_LESS_THAN) {
        if (pc + SIZE_THREE_BYTES > code_memory_.size()) {
            throw std::runtime_error("VM decode error: truncated 3-byte instruction");
        }
        const uint32_t b1 = code_memory_[pc + 1];
        const uint32_t b2 = code_memory_[pc + 2];
        const uint32_t word = static_cast<uint32_t>(b0) | (b1 << 8u) | (b2 << 16u);
        const uint32_t operand_b = (word >> OPERAND_B_SHIFT) & OPERAND_MASK_12BIT;

        inst.mnemonic = (opcode_a == OP_LOAD_CONST) ? "load_const" : "lt";
        inst.operand_b = operand_b;
        inst.size_bytes = SIZE_THREE_BYTES;
        pc += SIZE_THREE_BYTES;
        return inst;
    }

    throw std::runtime_error("VM decode error: unknown opcode A");
}

void VirtualMachine::execute_instruction(const InstructionIR& inst) {
    if (inst.opcode_a == OP_LOAD_CONST) {
        if (!inst.operand_b.has_value()) {
            throw std::runtime_error("VM exec error: missing operand B for load_const");
        }
        push_stack(static_cast<int64_t>(*inst.operand_b));
        return;
    }

    if (inst.opcode_a == OP_READ_MEM) {
        const int64_t addr_raw = pop_stack();
        if (addr_raw < 0) {
            throw std::runtime_error("VM exec error: negative memory address");
        }
        const int64_t value = read_data_word(static_cast<std::size_t>(addr_raw));
        push_stack(value);
        return;
    }

    if (inst.opcode_a == OP_WRITE_MEM) {
        const int64_t addr_raw = pop_stack();
        const int64_t value = pop_stack();
        if (addr_raw < 0) {
            throw std::runtime_error("VM exec error: negative memory address");
        }
        write_data_word(static_cast<std::size_t>(addr_raw), value);
        return;
    }

    if (inst.opcode_a == OP_LESS_THAN) {
        if (!inst.operand_b.has_value()) {
            throw std::runtime_error("VM exec error: missing operand B for '<'");
        }
        const int64_t lhs = read_data_word(static_cast<std::size_t>(*inst.operand_b));
        const int64_t rhs = pop_stack();
        const int64_t cmp_result = (lhs < rhs) ? 1 : 0;
        push_stack(cmp_result);
        return;
    }

    throw std::runtime_error("VM exec error: unsupported opcode");
}

void VirtualMachine::run() {
    std::size_t pc = 0;
    while (pc < code_memory_.size()) {
        InstructionIR inst = decode_at(pc);
        execute_instruction(inst);
    }
}

void VirtualMachine::dump_memory_csv(const std::string& csv_path,
                                   const MemoryRange& range) const {
    if (range.start > range.end || range.end >= data_memory_.size()) {
        throw std::runtime_error("VM dump error: invalid memory address range");
    }

    std::ofstream out(csv_path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("VM dump error: failed to open CSV output file");
    }

    out << "address,value\n";
    for (std::size_t addr = range.start; addr <= range.end; ++addr) {
        out << addr << "," << data_memory_[addr] << "\n";
    }
    if (!out) {
        throw std::runtime_error("VM dump error: failed writing CSV data");
    }
}

}  // namespace uvm