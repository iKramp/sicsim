#include "float.h"
#include "array"

namespace SicSimBackend {
    ModificationList OpAddFlt::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        float48_t reg_val = machine_state.rF;
        float48_t result = reg_val.add(decoded.float_value);
        modifications.push_back(std::make_pair(std::make_pair(reg_into_modification_target(Register::F), 0), result.get_u64()));
        return modifications;
    }
    std::string OpAddFlt::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "ADDF " + display_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state).address_str;
        return out;
    }
    uint8_t OpAddFlt::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        return decoded.extended ? 4 : 3;
    }

    ModificationList OpSubFlt::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        float48_t reg_val = machine_state.rF;
        float48_t result = reg_val.sub(decoded.float_value);
        modifications.push_back(std::make_pair(std::make_pair(reg_into_modification_target(Register::F), 0), result.get_u64()));
        return modifications;
    }
    std::string OpSubFlt::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "SUBF " + display_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state).address_str;
        return out;
    }
    uint8_t OpSubFlt::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        return decoded.extended ? 4 : 3;
    }

    ModificationList OpCompFlt::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        float48_t reg_val = machine_state.rF;
        float48_t other_val = decoded.float_value;
        uint8_t cc_state;
        if (reg_val.get_double() < other_val.get_double()) {
            cc_state = static_cast<uint8_t>(CCState::LT);
        } else if (reg_val.get_double() > other_val.get_double()) {
            cc_state = static_cast<uint8_t>(CCState::GT);
        } else {
            cc_state = static_cast<uint8_t>(CCState::EQ);
        }
        uint32_t newSW = (machine_state.rSW.get_unsigned() & 0xFCFFFF) | (cc_state << 16);
        modifications.push_back(std::make_pair(std::make_pair(ModificationTarget::SW, 0), newSW));
        return modifications;
    }
    std::string OpCompFlt::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "COMPF " + display_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state).address_str;
        return out;
    }
    uint8_t OpCompFlt::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        return decoded.extended ? 4 : 3;
    }

    ModificationList OpDivFlt::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        float48_t reg_val = machine_state.rF;
        float48_t result = reg_val.div(decoded.float_value);
        modifications.push_back(std::make_pair(std::make_pair(reg_into_modification_target(Register::F), 0), result.get_u64()));
        return modifications;
    }
    std::string OpDivFlt::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "DIVF " + display_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state).address_str;
        return out;
    }
    uint8_t OpDivFlt::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        return decoded.extended ? 4 : 3;
    }

    ModificationList OpMulFlt::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        float48_t reg_val = machine_state.rF;
        float48_t result = reg_val.mul(decoded.float_value);
        modifications.push_back(std::make_pair(std::make_pair(reg_into_modification_target(Register::F), 0), result.get_u64()));
        return modifications;
    }
    std::string OpMulFlt::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "MULF " + display_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state).address_str;
        return out;
    }
    uint8_t OpMulFlt::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        return decoded.extended ? 4 : 3;
    }

    ModificationList OpFix::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        float48_t reg_val = machine_state.rF;
        uint24_t result = uint24_t((uint64_t)reg_val.get_double());
        modifications.push_back(std::make_pair(std::make_pair(reg_into_modification_target(Register::A), 0), result.get_unsigned()));
        return modifications;
    }
    std::string OpFix::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "FIX";
        return out;
    }
    uint8_t OpFix::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        return 1;
    }

    ModificationList OpFloat::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        uint24_t reg_val = machine_state.rA;
        float48_t result = float48_t((double)reg_val.get_signed());
        modifications.push_back(std::make_pair(std::make_pair(reg_into_modification_target(Register::F), 0), result.get_u64()));
        return modifications;
    }
    std::string OpFloat::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "FLOAT";
        return out;
    }
    uint8_t OpFloat::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        return 1;
    }

    ModificationList OpNorm::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(reinterpret_cast<uint8_t *>(&instruction), instruction_address, machine_state);
        ModificationList modifications;
        float48_t reg_val = machine_state.rF;
        float48_t result = reg_val.norm();
        modifications.push_back(std::make_pair(std::make_pair(reg_into_modification_target(Register::F), 0), result.get_u64()));
        return modifications;
    }
    std::string OpNorm::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        std::string out = "NORM";
        return out;
    }
    uint8_t OpNorm::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        return 1;
    }
}
