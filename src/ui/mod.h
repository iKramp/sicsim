#pragma once
#include "backend/machine_state.h"
#include "backend/number_util.h"
#include <vector>

#define default_window_flags (ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse)
#define default_floating_flags (ImGuiWindowFlags_NoDocking)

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

    struct DataLabel {
        SicSimBackend::uint24_t address;
        std::string label;
        uint8_t field_width; //1, 3 or 6 bytes
        uint32_t count;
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
        std::vector<std::pair<SicSimBackend::uint24_t, std::string>> code_labels;
        std::vector<DataLabel> data_labels;

        //display
        bool show_display;
        uint32_t display_width;
        uint32_t display_height;
        uint8_t *display_memory;
        void *display_texture;
        RenderState(SicSimBackend::MachineState machine_state) : 
            control_panel_action(ControlPanelAction::None),
            control_panel_state(MachineRunningState::Paused), 
            machine_state(machine_state),
            run_to_address(0),
            update_frequency(100),
            machine_state_changed(true),
            filename(""),
            visited_addresses(),
            breakpoints(),
            code_labels(),
            data_labels(),

            show_display(false),
            display_width(256),
            display_height(256),
            display_memory(nullptr),
            display_texture(nullptr)
        {}
    };

    void main_render_view(RenderState &render_state);
} // namespace SicSimUi
