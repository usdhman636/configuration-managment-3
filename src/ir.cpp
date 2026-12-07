#include "ir.hpp"

#include <cctype>
#include <iostream>
#include <stdexcept>

namespace uvm {

namespace {

constexpr std::size_t SIZE_THREE_BYTES = 3;
constexpr std::size_t SIZE_ONE_BYTE = 1;

void skip_ws(const std::string& s, std::size_t& pos) {
    while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) {
        ++pos;
    }
}

void expect_char(const std::string& s, std::size_t& pos, char expected) {
    skip_ws(s, pos);
    if (pos >= s.size() || s[pos] != expected) {
        throw std::runtime_error(std::string("JSON parse error: expected '") + expected + "'");
    }
    ++pos;
}

std::string parse_string(const std::string& s, std::size_t& pos) {
    expect_char(s, pos, '"');
    std::string out;
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') {
            return out;
        }
        if (c == '\\') {
            if (pos >= s.size()) {
                throw std::runtime_error("JSON parse error: incomplete escape sequence");
            }
            char esc = s[pos++];
            switch (esc) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case 'n': out.push_back('\n'); break;
                case 't': out.push_back('\t'); break;
                default: out.push_back(esc); break;
            }
        } else {
            out.push_back(c);
        }
    }
    throw std::runtime_error("JSON parse error: unterminated string");
}

uint32_t parse_uint32(const std::string& s, std::size_t& pos) {
    skip_ws(s, pos);
    if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) {
        throw std::runtime_error("JSON parse error: expected unsigned integer");
    }
    uint64_t val = 0;
    while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
        val = val * 10u + static_cast<uint64_t>(s[pos] - '0');
        if (val > UINT32_MAX) {
            throw std::runtime_error("JSON parse error: integer out of range");
        }
        ++pos;
    }
    return static_cast<uint32_t>(val);
}

InstructionIR build_instruction(const std::string& op, bool has_b, uint32_t b_val) {
    InstructionIR inst;
    if (op == "load_const" || op == "const") {
        if (!has_b || b_val > MAX_B_OPERAND) {
            throw std::runtime_error("load_const requires operand B in range 0..4095");
        }
        inst.mnemonic = "load_const";
        inst.opcode_a = OP_LOAD_CONST;
        inst.operand_b = b_val;
        inst.size_bytes = SIZE_THREE_BYTES;
    } else if (op == "read_mem" || op == "load") {
        inst.mnemonic = "read_mem";
        inst.opcode_a = OP_READ_MEM;
        inst.size_bytes = SIZE_ONE_BYTE;
    } else if (op == "write_mem" || op == "store") {
        inst.mnemonic = "write_mem";
        inst.opcode_a = OP_WRITE_MEM;
        inst.size_bytes = SIZE_ONE_BYTE;
    } else if (op == "lt" || op == "less_than") {
        if (!has_b || b_val > MAX_B_OPERAND) {
            throw std::runtime_error("lt requires operand B in range 0..4095");
        }
        inst.mnemonic = "lt";
        inst.opcode_a = OP_LESS_THAN;
        inst.operand_b = b_val;
        inst.size_bytes = SIZE_THREE_BYTES;
    } else {
        throw std::runtime_error("Unknown instruction op: " + op);
    }
    return inst;
}

InstructionIR parse_instruction_object(const std::string& s, std::size_t& pos) {
    expect_char(s, pos, '{');
    std::string op;
    bool has_b = false;
    uint32_t b_val = 0;

    skip_ws(s, pos);
    if (pos < s.size() && s[pos] == '}') {
        ++pos;
        return build_instruction(op, has_b, b_val);
    }

    while (true) {
        std::string key = parse_string(s, pos);
        expect_char(s, pos, ':');
        if (key == "op") {
            op = parse_string(s, pos);
        } else if (key == "b") {
            b_val = parse_uint32(s, pos);
            has_b = true;
        } else {
            throw std::runtime_error("Unknown key in instruction object: " + key);
        }
        skip_ws(s, pos);
        if (pos < s.size() && s[pos] == ',') {
            ++pos;
            continue;
        }
        expect_char(s, pos, '}');
        break;
    }
    return build_instruction(op, has_b, b_val);
}

}  // namespace

ProgramIR parse_assembly_json(const std::string& json_text) {
    std::size_t pos = 0;
    ProgramIR program;
    expect_char(json_text, pos, '[');
    skip_ws(json_text, pos);
    if (pos < json_text.size() && json_text[pos] == ']') {
        ++pos;
        return program;
    }
    while (true) {
        program.push_back(parse_instruction_object(json_text, pos));
        skip_ws(json_text, pos);
        if (pos < json_text.size() && json_text[pos] == ',') {
            ++pos;
            continue;
        }
        expect_char(json_text, pos, ']');
        break;
    }
    skip_ws(json_text, pos);
    if (pos != json_text.size()) {
        throw std::runtime_error("JSON parse error: trailing characters");
    }
    return program;
}

void print_ir_test_output(const ProgramIR& program) {
    for (std::size_t i = 0; i < program.size(); ++i) {
        const auto& inst = program[i];
        std::cout << "[" << i << "] op=" << inst.mnemonic
                  << " | A=" << static_cast<int>(inst.opcode_a);
        if (inst.operand_b.has_value()) {
            std::cout << ", B=" << *inst.operand_b;
        }
        std::cout << " (" << inst.size_bytes << " B)\n";
    }
}

}  // namespace uvm