#pragma once
#include "backend/machine_state.h"
#include "backend/number_util.h"
#include <vector>

#define default_window_flags (ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse)

namespace SicSimUi {
    enum class MachineRunningState {
        Running,
        RunningTo,
        Paused,
    };

    enum class ControlPanelAction {
        None,
        Step,
        Run,
        RunTo,
        Pause,
        LoadFile,
    };


    class RenderState {
    public:
        ControlPanelAction control_panel_action;
        MachineRunningState control_panel_state;
        SicSimBackend::MachineState machine_state;
        SicSimBackend::uint24_t run_to_address;
        uint32_t update_frequency;
        bool machine_state_changed;
        std::string filename;
        std::vector<SicSimBackend::uint24_t> visited_addresses;
        std::vector<SicSimBackend::uint24_t> breakpoints;
        RenderState(SicSimBackend::MachineState machine_state) : 
            control_panel_action(ControlPanelAction::None),
            control_panel_state(MachineRunningState::Paused), 
            machine_state(machine_state),
            run_to_address(0),
            update_frequency(100),
            machine_state_changed(true),
            filename("")
        {}
    };

    void main_render_view(RenderState &render_state);
} // namespace SicSimUi
