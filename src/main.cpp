#include "backend/devices/device.h"
#include "backend/execution_loop.h"
#include "backend/instructions/instruction.h"
#include "backend/loader.h"
#include "backend/machine_state.h"
#include "ui/gpu.h"
#include "ui/mod.h"
#include <chrono>
#include <iostream>

void print_stats(std::chrono::system_clock::time_point start_time, std::chrono::system_clock::time_point end_time, int num_instructions) {
    // print elapsed miliseconds, steps, steps per second
    std::chrono::duration<double, std::milli> elapsed = end_time - start_time;
    double elapsed_ms = elapsed.count();
    double steps_per_second = (double)num_instructions / (elapsed_ms / 1000.0);
    std::cout << "Elapsed time: " << elapsed_ms << " ms" << std::endl;
    std::cout << "Number of instructions executed: " << num_instructions << std::endl;
    std::cout << "Steps per second: " << steps_per_second << std::endl;
}

int main(int argc, char *argv[]) {
    std::cout << "Initing UI..." << std::endl;
    SicSimBackend::init_instruction_handler_table();
    SicSimBackend::init_devices();
    int ret = SicSimUi::init_ui();
    if (ret != 0) {
        SicSimUi::cleanup_ui();
        return ret;
    }

    std::cout << "Initing execution loop..." << std::endl;
    SicSimBackend::init_execution_loop();
    SicSimBackend::MachineState machine_state_ = SicSimBackend::MachineState();
    SicSimUi::RenderState render_state = SicSimUi::RenderState(machine_state_);

    if (argc == 2) {
        render_state.filename = argv[1];
        std::cout << "Loading program: " << render_state.filename << std::endl;
        SicSimBackend::load_program(render_state.filename, render_state.machine_state);
    }

    std::chrono::system_clock::time_point last_time = std::chrono::system_clock::now();
    uint32_t steps = 0;

    std::cout << "Starting main loop..." << std::endl;
    std::string last_filename = render_state.filename;
    while (!SicSimUi::should_close_ui()) {
        SicSimUi::update_ui(render_state, SicSimUi::main_render_view);

        bool step = false;

        if (render_state.control_panel_action == SicSimUi::ControlPanelAction::Step) {
            render_state.control_panel_action = SicSimUi::ControlPanelAction::None;
            step = true;
        } else if (render_state.control_panel_action == SicSimUi::ControlPanelAction::Run) {
            render_state.control_panel_state = SicSimUi::MachineRunningState::Running;
            last_time = std::chrono::system_clock::now();
            steps = 0;
        } else if (render_state.control_panel_action == SicSimUi::ControlPanelAction::Pause) {
            render_state.control_panel_state = SicSimUi::MachineRunningState::Paused;
            print_stats(last_time, std::chrono::system_clock::now(), steps);
        } else if (render_state.control_panel_action == SicSimUi::ControlPanelAction::RunTo) {
            render_state.control_panel_state = SicSimUi::MachineRunningState::RunningTo;
            last_time = std::chrono::system_clock::now();
            steps = 0;
        } else if (render_state.control_panel_action == SicSimUi::ControlPanelAction::LoadFile) {
            render_state.control_panel_action = SicSimUi::ControlPanelAction::None;
            std::cout << "Loading program: " << render_state.filename << std::endl;
            SicSimBackend::load_program(render_state.filename, render_state.machine_state);
            render_state.machine_state_changed = true;
            if (last_filename != render_state.filename) {
                last_filename = render_state.filename;
                render_state.visited_addresses.clear();
                render_state.breakpoints.clear();
            }
        }

        if (step || render_state.control_panel_state == SicSimUi::MachineRunningState::Running ||
            render_state.control_panel_state == SicSimUi::MachineRunningState::RunningTo) {
            render_state.machine_state_changed = true;

            SicSimUi::set_framerate_limit(0);

            uint32_t step_size = render_state.update_frequency / 100;

            if (render_state.update_frequency < 100) {
                step_size = 1;
                SicSimUi::set_framerate_limit(render_state.update_frequency);
            }

            int64_t step_cnt = SicSimBackend::step_sim(step ? 1 : step_size, render_state.run_to_address.get_unsigned(), render_state.visited_addresses, render_state.breakpoints,
                                                       render_state.machine_state);
            SicSimBackend::StepResult step_result;
            if (step_cnt >= 0) {
                step_result = SicSimBackend::StepResult::CONTINUE;
            } else if (step_cnt % 2 == 0) {
                step_result = SicSimBackend::StepResult::HALT;
                step_cnt = -step_cnt / 2;
            } else {
                step_result = SicSimBackend::StepResult::INVALID_INSTRUCTION;
                step_cnt = (-step_cnt - 1) / 2;
            }

            steps += step_cnt;
            if (step_result == SicSimBackend::StepResult::HALT) {
                std::cout << "Execution stopped" << std::endl;
                render_state.control_panel_state = SicSimUi::MachineRunningState::Paused;
                print_stats(last_time, std::chrono::system_clock::now(), steps);
            } else if (step_result == SicSimBackend::StepResult::INVALID_INSTRUCTION) {
                std::cout << "Invalid instruction encountered." << std::endl;
                render_state.control_panel_state = SicSimUi::MachineRunningState::Paused;
                print_stats(last_time, std::chrono::system_clock::now(), steps);
            }
        } else {
            SicSimUi::set_framerate_limit(100);
        }
    }
    SicSimUi::cleanup_ui();
    return 0;
}
