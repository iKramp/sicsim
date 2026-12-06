#include "special.h"
#include "array"

namespace SicSimBackend {
    ModificationList OpRender::handle(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        // No modifications to the machine state
        return {make_pair(std::make_pair(ModificationTarget::RENDER, 0), 0)};
    }

    std::string OpRender::display_instruction(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        return "RENDER";
    }

    uint8_t OpRender::n_bytes(std::array<uint8_t, 4> instruction, uint24_t instruction_address, MachineState &machine_state) {
        return 1;
    }
} // namespace SicSimBackend
