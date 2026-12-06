#include "execution_loop.h"
#include "backend/instructions/instruction.h"
#include "backend/machine_state.h"
#include "chrono"
#include <algorithm>
#include <array>

namespace SicSimBackend {
    void init_execution_loop() {
        init_memory();
    }

    StepResult single_step(std::vector<uint24_t> &breakpoints, MachineState &machine_state) {
        uint32_t instruction_address = machine_state.PC.get_unsigned();
        std::pair<std::array<uint8_t, 4>, bool> instruction = read_memory_instruction(instruction_address);

        if (!instruction.second) {
            return StepResult::HALT;
        }

        InstructionHandler *handler = get_instruction_handler(instruction.first[0]);
        if (handler == nullptr) {
            return StepResult::INVALID_INSTRUCTION;
        }
        ModificationList modifications = handler->handle(instruction.first, instruction_address, machine_state);
        uint8_t instruction_length = handler->n_bytes(instruction.first, instruction_address, machine_state);
        Modification pc_modification = {{ModificationTarget::PC, 0}, instruction_address + instruction_length};
        modifications.push_back(pc_modification);

        machine_state.apply_modifications(modifications);

        // search for breakpoint
        Modification dummy_modification = {{ModificationTarget::A, 0}, instruction_address + instruction_length};
        for (const auto &modification : modifications) {
            if (modification.first.first == ModificationTarget::PC) {
                dummy_modification = modification;
                break;
            }
        }
        bool is_breakpoint = std::find(breakpoints.begin(), breakpoints.end(), dummy_modification.second) != breakpoints.end();
        if (is_breakpoint) {
            return StepResult::HALT;
        }

        for (const auto &modification : modifications) {
            if (modification.first.first == ModificationTarget::HALT) {
                return StepResult::HALT;
            }
            if (modification.first.first == ModificationTarget::RENDER) {
                return StepResult::RENDER;
            }
        }
        return StepResult::CONTINUE;
    }

    int64_t step_sim(uint32_t n_steps, uint32_t step_to_addr, std::vector<uint24_t> &visited_addresses, std::vector<uint24_t> &breakpoints, MachineState &machine_state) {
        uint64_t original_steps = n_steps;
        uint24_t current_address = machine_state.PC;

        std::chrono::system_clock::time_point start_time = std::chrono::system_clock::now();

        while (n_steps > 0) {
            n_steps--;
            StepResult result = single_step(breakpoints, machine_state);
            int64_t steps_taken = original_steps - n_steps;
            uint32_t addr = machine_state.PC.get_unsigned();
            if (addr != current_address.get_unsigned() + 3) {
                bool found = std::find(visited_addresses.begin(), visited_addresses.end(), addr) != visited_addresses.end();
                if (!found) {
                    visited_addresses.push_back(addr);
                    std::sort(visited_addresses.begin(), visited_addresses.end(),
                              [](const uint24_t &a, const uint24_t &b) { return a.get_unsigned() < b.get_unsigned(); });
                }
            }
            switch (result) {
            case StepResult::CONTINUE:
                break;
            case StepResult::HALT:
                return (-steps_taken) * 2;
                break;
            case StepResult::RENDER:
                return steps_taken;
                break;
            case StepResult::INVALID_INSTRUCTION:
                return (-steps_taken) * 2 - 1;
                break;
            }

            //at least 10 fps
            std::chrono::system_clock::time_point current_time = std::chrono::system_clock::now();
            std::chrono::duration<double> elapsed_seconds = current_time - start_time;
            if (elapsed_seconds.count() > 0.1) {
                return steps_taken;
            }

            if (addr == step_to_addr) {
                // halt
                return (-steps_taken) * 2;
            }
        }
        return original_steps;
    }
} // namespace SicSimBackend
