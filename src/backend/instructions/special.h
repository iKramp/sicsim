#pragma once
#include "backend/register.h"
#include "instruction.h"

namespace SicSimBackend {
    //operation to break execution flow and allow the application to render the current state
    //useful when using the display
    class OpRender : public InstructionHandler {
        ModificationList handle(std::array<uint8_t, 4> instruction,
                            uint24_t instruction_address, MachineState &machine_state) override;
        std::string display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) override;
        uint8_t n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) override;
    };
}
