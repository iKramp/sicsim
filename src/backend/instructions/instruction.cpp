#include "instruction.h"
#include "arithmetic.h"
#include "backend/instructions/compare.h"
#include "backend/instructions/device.h"
#include "backend/instructions/float.h"
#include "backend/instructions/jump.h"
#include "backend/instructions/memory.h"
#include "backend/instructions/special.h"
#include "backend/machine_state.h"
#include "backend/number_util.h"
#include "backend/register.h"
#include <cstdio>
#include <iostream>
#include <stdexcept>

static SicSimBackend::InstructionHandler *instruction_handler_table[64];

namespace SicSimBackend {

    InstructionHandler *get_instruction_handler(uint8_t opcode) {
        return instruction_handler_table[opcode >> 2];
    }

    Format2Instruction decode_format2(uint8_t *instruction,
                                      MachineState &machine_state) {
        Format2Instruction decoded;
        uint8_t reg1 = (instruction[1] >> 4) & 0x0F;
        uint8_t reg2 = instruction[1] & 0x0F;
        decoded.reg1_val = machine_state.get_register_value(reg1);
        decoded.reg2_val = machine_state.get_register_value(reg2);
        Register reg1_enum = static_cast<Register>(reg1);
        Register reg2_enum = static_cast<Register>(reg2);

        decoded.reg2_target = reg_into_modification_target(reg2_enum);
        //stupid spec, only for clear
        decoded.reg1_target = reg_into_modification_target(reg1_enum);
        decoded.reg1 = reg1;
        decoded.reg2 = reg2;
        return decoded;
    }

    Format34Instruction decode_format34(uint8_t *instruction,
                                       uint24_t instruction_address,
                                       MachineState &machine_state) {
        Format34Instruction decoded;

        bool n = (instruction[0] & 0x02) != 0;
        bool i = (instruction[0] & 0x01) != 0;
        bool x = (instruction[1] & 0x80) != 0;
        bool b = (instruction[1] & 0x40) != 0;
        bool p = (instruction[1] & 0x20) != 0;
        bool e = (instruction[1] & 0x10) != 0;

        //offset is used in:
        //base relative (unsigned, p = 0)
        //pc relative (signed, p = 1)
        //direct (unsigned, p = 0)
        bool offset_signed = p == 1;

        bool x_used = n == i && x;

        uint24_t offset;
        if (e) {
            // Format 4
            offset.set_value(((instruction[1] & 0x0F) << 16) | (instruction[2] << 8) |
                     instruction[3], 20, offset_signed);
        } else {
            // Format 3
            offset.set_value(((instruction[1] & 0x0F) << 8) | instruction[2], 12, offset_signed);
            if (n == 0 && i == 0) { // SIC format
                offset.set_value(((instruction[1] & 0x7F) << 8) | instruction[2], 15, false);
            }
        }

        uint8_t ni;
        ni = ((uint8_t)n << 1) | (uint8_t)i;

        if (ni == 0) {
            b = 0;
            p = 0;
        }

        int32_t offset_before_pcbx = offset_signed ? offset.get_signed() : offset.get_unsigned();

        if (x_used) {
            offset = offset.add(machine_state.rX);
        }

        if (p == 1) {
            offset = offset.add(instruction_address).add(3);
        }
        if (b == 1) {
            offset = offset.add(machine_state.rB);
        }

        uint24_t address;
        uint24_t int_value;
        float48_t float_value;
        bool immediate = false;
        switch (ni) {
        case 0: // SIC
            address = offset;
            break;
        case 1:
            address = offset;
            immediate = true;
            break;
        case 2:
            address = read_memory(offset);
            break;
        case 3:
            address = offset;
            break;
        default:
            throw std::runtime_error("Invalid instruction: invalid addressing mode");
            break;
        }

        if (immediate) {
            int_value = address;
        } else {
            int_value = read_memory(address);
        }
        float_value = read_memory_float(address);

        decoded.value = int_value;
        decoded.float_value = float_value;
        decoded.addr = address;
        decoded.extended = e;
        decoded.immediate = immediate;
        decoded.base_relative = b;
        decoded.pc_relative = p;
        decoded.indexed = x_used;
        decoded.indirect = n == 1 && i == 0;
        decoded.offset = offset_before_pcbx;
        return decoded;
    }

    Format2Display display_format2(uint8_t *instruction, MachineState &machine_state) {
        Format2Display display;
        uint8_t reg1 = (instruction[1] >> 4) & 0x0F;
        uint8_t reg2 = instruction[1] & 0x0F;
        display.reg1_name = get_register_name(static_cast<Register>(reg1));
        display.reg2_name = get_register_name(static_cast<Register>(reg2));
        display.reg1_index = reg1;
        display.reg2_index = reg2;
        return display;
    }

    Format34Display display_format34(uint8_t *instruction, uint24_t instruction_address, MachineState &machine_state) {
        Format34Instruction decoded = decode_format34(instruction, instruction_address, machine_state);

        Format34Display display;
        unsigned char buffer[20];

        unsigned char off_buffer[15];
        if (decoded.offset < 0) {
            sprintf((char *)off_buffer, "-0x%X", -decoded.offset);
        } else {
            sprintf((char *)off_buffer, "0x%X", decoded.offset);
        }

        if (decoded.immediate) {
            sprintf((char *)buffer, "#%X", decoded.value.get_unsigned());
            display.address_str = std::string((char *)buffer);
        } else if (decoded.indirect) {
            sprintf((char *)buffer, "@%s", off_buffer);
            display.address_str = std::string((char *)buffer);
        } else { //simple
            sprintf((char *)buffer, "%s", off_buffer);
            display.address_str = std::string((char *)buffer);
        }

        if (decoded.pc_relative) {
            display.address_str += "+(PC)";
        } else if (decoded.base_relative) {
            display.address_str += "+(B)";
        }
        display.extended = decoded.extended;
        if (decoded.indexed) {
            display.address_str += ",X";
        }

        return display;
    }

    void init_instruction_handler_table() {
        instruction_handler_table[0x00] = new OpLdReg(Register::A);
        instruction_handler_table[0x01] = new OpLdReg(Register::X);
        instruction_handler_table[0x02] = new OpLdReg(Register::L);
        instruction_handler_table[0x03] = new OpStReg(Register::A);
        instruction_handler_table[0x04] = new OpStReg(Register::X);
        instruction_handler_table[0x05] = new OpStReg(Register::L);
        instruction_handler_table[0x06] = new OpAdd();
        instruction_handler_table[0x07] = new OpSub();
        instruction_handler_table[0x08] = new OpMul();
        instruction_handler_table[0x09] = new OpDiv();
        instruction_handler_table[0x0A] = new OpComp();
        instruction_handler_table[0x0B] = new OpTix();
        instruction_handler_table[0x0C] = new OpConditionalJump(CCState::EQ);
        instruction_handler_table[0x0D] = new OpConditionalJump(CCState::GT);
        instruction_handler_table[0x0E] = new OpConditionalJump(CCState::LT);
        instruction_handler_table[0x0F] = new OpJump();
        instruction_handler_table[0x10] = new OpAnd();
        instruction_handler_table[0x11] = new OpOr();
        instruction_handler_table[0x12] = new OpJSub();
        instruction_handler_table[0x13] = new OpRSub();
        instruction_handler_table[0x14] = new OpLdCh();
        instruction_handler_table[0x15] = new OpStCh();
        instruction_handler_table[0x16] = new OpAddFlt();
        instruction_handler_table[0x17] = new OpSubFlt();
        instruction_handler_table[0x18] = new OpMulFlt();
        instruction_handler_table[0x19] = new OpDivFlt();
        instruction_handler_table[0x1A] = new OpLdReg(Register::B);
        instruction_handler_table[0x1B] = new OpLdReg(Register::S);
        instruction_handler_table[0x1C] = new OpLdFlt();
        instruction_handler_table[0x1D] = new OpLdReg(Register::T);
        instruction_handler_table[0x1E] = new OpStReg(Register::B);
        instruction_handler_table[0x1F] = new OpStReg(Register::S);
        instruction_handler_table[0x20] = new OpStFlt();
        instruction_handler_table[0x21] = new OpStReg(Register::T);
        instruction_handler_table[0x22] = new OpCompFlt();
        instruction_handler_table[0x23] = nullptr;
        instruction_handler_table[0x24] = new OpAddr();
        instruction_handler_table[0x25] = new OpSubr();
        instruction_handler_table[0x26] = new OpMulr();
        instruction_handler_table[0x27] = new OpDivr();
        instruction_handler_table[0x28] = new OpCompr();
        instruction_handler_table[0x29] = new OpShiftL();
        instruction_handler_table[0x2A] = new OpShiftR();
        instruction_handler_table[0x2B] = new OpRmo();
        instruction_handler_table[0x2C] = nullptr;
        instruction_handler_table[0x2D] = new OpClear();
        instruction_handler_table[0x2E] = new OpTixr();
        instruction_handler_table[0x2F] = nullptr;
        instruction_handler_table[0x30] = new OpFloat();
        instruction_handler_table[0x31] = new OpFix();
        instruction_handler_table[0x32] = new OpNorm();
        instruction_handler_table[0x33] = nullptr;
        instruction_handler_table[0x34] = new OpLdReg(Register::SW);
        instruction_handler_table[0x35] = nullptr;
        instruction_handler_table[0x36] = new OpReadDevice();
        instruction_handler_table[0x37] = new OpWriteDevice();
        instruction_handler_table[0x38] = new OpTestDevice();
        instruction_handler_table[0x39] = nullptr;
        instruction_handler_table[0x3A] = new OpStReg(Register::SW);
        instruction_handler_table[0x3B] = nullptr;
        instruction_handler_table[0x3C] = nullptr;
        instruction_handler_table[0x3D] = nullptr;
        instruction_handler_table[0x3E] = nullptr;
        instruction_handler_table[0x3F] = new OpRender();
    }
} // namespace SicSimBackend
