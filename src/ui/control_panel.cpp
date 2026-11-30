#include "control_panel.h"
#include "imgui.h"
#include "ui/extensions/ImGuiFileDialog/ImGuiFileDialog.h"
#include "ui/extensions/ImGuiFileDialog/ImGuiFileDialogConfig.h"
#include "ui/mod.h"
#include <iostream>

static char *runnnig_to_string = nullptr;

namespace SicSimUi {
    ControlPanelAction render_control_panel(RenderState &render_state) {
        if (runnnig_to_string == nullptr) {
            runnnig_to_string = new char[7];
            strcpy(runnnig_to_string, "000000");
        }

        bool step_enabled = true;
        bool running = false;

        bool start_pause_pressed;
        bool step_pressed;
        bool reload_file_pressed;
        bool show_display_pressed;

        switch (render_state.control_panel_state) {
        case MachineRunningState::Running:
            step_enabled = false;
            running = true;
            break;
        case MachineRunningState::Paused:
            step_enabled = true;
            running = false;
            break;
        case MachineRunningState::RunningTo:
            step_enabled = false;
            running = true;
            break;
        }

        unsigned char *start_pause_label = running ? (unsigned char *)"Pause" : (unsigned char *)"Start";

        start_pause_pressed = ImGui::Button((const char *)start_pause_label);

        if (!step_enabled) {
            ImGui::BeginDisabled();
        }
        step_pressed = ImGui::Button("Step");

        ImVec2 text_size = ImGui::CalcTextSize("000000");
        ImGui::PushItemWidth(text_size.x * 1.05);

        ImGuiInputTextFlags flags =
            ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_CharsUppercase | ImGuiInputTextFlags_NoHorizontalScroll;
        bool running_to_edited = ImGui::InputText("##running_to_input", runnnig_to_string, strlen("000000") + 1, flags);
        ImGui::PopItemWidth();
        ImGui::SameLine();
        bool run_to = ImGui::Button("Run To");

        ImGui::Text("Current file: %s", render_state.filename.c_str());
        reload_file_pressed = ImGui::Button("Reload");
        ImGui::SameLine();
        if (ImGui::Button("Open new file")) {
            IGFD::FileDialogConfig config;
            config.flags = ImGuiFileDialogFlags_NoDialog | ImGuiFileDialogFlags_DisablePlaceMode | ImGuiFileDialogFlags_DisableCreateDirectoryButton |
                           ImGuiFileDialogFlags_ReadOnlyFileNameField;
            config.path = render_state.filename;
            ImGuiFileDialog::Instance()->OpenDialog("ChooseFileDlgKey", "Choose File", ".obj", config);
        }
        if (!step_enabled) {
            ImGui::EndDisabled();
        }
        show_display_pressed = ImGui::Button("Show Display");

        ImGui::PushItemWidth(text_size.x * 1.02 * 2);
        ImGui::InputInt("Frequency (Hz)", (int *)&render_state.update_frequency, 0, 0);
        ImGui::PopItemWidth();

        // display file chooser
        if (ImGuiFileDialog::Instance()->IsOpened("ChooseFileDlgKey")) {
            ImGui::SetNextWindowSize(ImVec2(700, 400), ImGuiCond_FirstUseEver);
            ImGui::Begin("FileDialog");
            if (ImGuiFileDialog::Instance()->Display("ChooseFileDlgKey", ImGuiWindowFlags_NoCollapse)) {
                if (ImGuiFileDialog::Instance()->IsOk()) { // action if OK
                    std::string filePathName = ImGuiFileDialog::Instance()->GetFilePathName();
                    std::string filePath = ImGuiFileDialog::Instance()->GetCurrentPath();
                    std::cout << "Selected file: " << filePathName << std::endl;
                    render_state.filename = filePathName;
                    reload_file_pressed = true;
                }

                // close
                ImGuiFileDialog::Instance()->Close();
            }
            ImGui::End();
        }

        if (running_to_edited) {
            uint32_t new_val = strtoul(runnnig_to_string, nullptr, 16);
            render_state.run_to_address.set_value(new_val, 24, false);
        }

        if (show_display_pressed) {
            render_state.show_display = !render_state.show_display;
        }

        if (start_pause_pressed) {
            if (running) {
                return ControlPanelAction::Pause;
            } else {
                return ControlPanelAction::Run;
            }
        } else if (step_pressed && step_enabled) {
            return ControlPanelAction::Step;
        } else if (run_to) {
            return ControlPanelAction::RunTo;
        } else if (reload_file_pressed) {
            return ControlPanelAction::LoadFile;
        } else {
            return ControlPanelAction::None;
        }
    }
} // namespace SicSimUi
