#pragma once
#include "machine_state.h"

namespace SicSimBackend {
    enum class StepResult {
        CONTINUE,
        HALT,
        RENDER,
        INVALID_INSTRUCTION,
    };

    void init_execution_loop();
    int64_t step_sim(uint32_t n_steps, uint32_t step_to_addr, std::vector<uint24_t> &visited_addresses, std::vector<uint24_t> &breakpoints, MachineState &machine_state);
} // namespace SicSimBackend
