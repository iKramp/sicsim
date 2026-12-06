#include "disassembly.h"
#include "array"
#include "backend/instructions/instruction.h"
#include "backend/machine_state.h"
#include "imgui.h"
#include <algorithm>
#include <iostream>

static const int DISASSEMBLY_NUM_ROWS = 20;

uint32_t snap_up_instruction(uint32_t address, const std::vector<SicSimBackend::uint24_t> &visited_addresses, SicSimBackend::MachineState &machine_state) {
    //get instruction length, default to 1 if invalid instruction
    std::pair<std::array<uint8_t, 4>, bool> instruction = SicSimBackend::read_memory_instruction(address);
    SicSimBackend::InstructionHandler *handler = SicSimBackend::get_instruction_handler(instruction.first[0]);
    uint8_t instruction_length = 1;
    if (handler != nullptr) {
        instruction_length = handler->n_bytes(instruction.first, address, machine_state);
    }

    //get first visited address that is greater than or equal to address
    auto it = std::lower_bound(
        visited_addresses.begin(), visited_addresses.end(), SicSimBackend::uint24_t(address),
        [](const SicSimBackend::uint24_t &a, const SicSimBackend::uint24_t &b) { return a.get_unsigned() < b.get_unsigned(); });
    if (it != visited_addresses.end() && it->get_unsigned() < address + instruction_length) {
        return it->get_unsigned();
    }
    return address;
}

uint32_t next_instruction_address(uint32_t address, const std::vector<SicSimBackend::uint24_t> &visited_addresses, SicSimBackend::MachineState &machine_state) {
    std::pair<std::array<uint8_t, 4>, bool> instruction = SicSimBackend::read_memory_instruction(address);
    SicSimBackend::InstructionHandler *handler = SicSimBackend::get_instruction_handler(instruction.first[0]);
    uint8_t instruction_length = 1;
    if (handler != nullptr) {
        instruction_length = handler->n_bytes(instruction.first, address, machine_state);
    }
    return snap_up_instruction(address + instruction_length, visited_addresses, machine_state);
}

uint32_t find_last_instruction_before(uint32_t address, const std::vector<SicSimBackend::uint24_t> &visited_addresses, SicSimBackend::MachineState &machine_state) {
    uint32_t last_instruction_address = 0;
    auto it = std::lower_bound(
        visited_addresses.begin(), visited_addresses.end(), SicSimBackend::uint24_t(address),
        [](const SicSimBackend::uint24_t &a, const SicSimBackend::uint24_t &b) { return a.get_unsigned() < b.get_unsigned(); });
    if (it == visited_addresses.begin()) {
        last_instruction_address = 0;
    } else {
        --it;
        last_instruction_address = it->get_unsigned();
    }

    if (last_instruction_address >= address && last_instruction_address != 0) {
        return find_last_instruction_before(address - 1, visited_addresses, machine_state);
    }

    //iterate from last_instruction_address to address, and find the last instruction that is less than address
    while (last_instruction_address < address) {
        std::pair<std::array<uint8_t, 4>, bool> instruction = SicSimBackend::read_memory_instruction(last_instruction_address);
        SicSimBackend::InstructionHandler *handler = SicSimBackend::get_instruction_handler(instruction.first[0]);
        uint8_t instruction_length = 1;
        if (handler != nullptr) {
            instruction_length = handler->n_bytes(instruction.first, last_instruction_address, machine_state);
        }
        if (snap_up_instruction(last_instruction_address + instruction_length, visited_addresses, machine_state) >= address) {
            break;
        }
        last_instruction_address += instruction_length;
    }
    return last_instruction_address;
}

namespace SicSimUi {
    void render_disassembly_view(RenderState &render_state) {
        static SicSimBackend::uint24_t dissass_start_address = 0;
        static float scroll_progress = 0.0f;

        float scrollY = 0.0;
        ImGuiIO &io = ImGui::GetIO();
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_RootWindow)) {
            scrollY = io.MouseWheel;
        }
        scroll_progress += scrollY;

        while (scroll_progress >= 1.0f) {
            dissass_start_address = SicSimBackend::uint24_t(find_last_instruction_before(dissass_start_address.get_unsigned(), render_state.visited_addresses, render_state.machine_state));
            scroll_progress -= 1.0f;
        }
        while (scroll_progress <= -1.0f) {
            dissass_start_address = SicSimBackend::uint24_t(next_instruction_address(dissass_start_address.get_unsigned(), render_state.visited_addresses, render_state.machine_state));
            scroll_progress += 1.0f;
        }

        uint32_t machine_state_pc = render_state.machine_state.PC.get_unsigned();


        // imgui begin in main renderer
        // begin table with columns: breakpoint toggle (empty for now), address, instr bytes, instruction
        ImGui::BeginTable("Disassembly Table", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
        ImGui::TableSetupColumn("BP", ImGuiTableColumnFlags_WidthFixed, 20.0f);
        ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Bytes", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Instruction", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        SicSimBackend::uint24_t current_address = dissass_start_address;
        for (int i = 0; i < DISASSEMBLY_NUM_ROWS; ++i) {
            std::vector<SicSimBackend::uint24_t> &visited_addresses = render_state.visited_addresses;
            std::vector<SicSimBackend::uint24_t> &breakpoints = render_state.breakpoints; // unused for now

            uint32_t instruction_address = current_address.get_unsigned();
            instruction_address = snap_up_instruction(instruction_address, visited_addresses, render_state.machine_state);
            if (current_address == dissass_start_address) {
                dissass_start_address = SicSimBackend::uint24_t(instruction_address);
            }
            current_address = SicSimBackend::uint24_t(instruction_address);


            // find breakpoint toggle state
            bool is_breakpoint = std::find(breakpoints.begin(), breakpoints.end(), current_address) != breakpoints.end();

            // read instruction at current_address
            std::pair<std::array<uint8_t, 4>, bool> instruction = SicSimBackend::read_memory_instruction(instruction_address);
            SicSimBackend::InstructionHandler *handler = SicSimBackend::get_instruction_handler(instruction.first[0]);

            std::string instruction_string = "INVALID";
            uint8_t instruction_length = 1;
            SicSimBackend::ModificationList modifications;

            if (handler != nullptr) {
                modifications = handler->handle(instruction.first, instruction_address, render_state.machine_state);
                instruction_length = handler->n_bytes(instruction.first, instruction_address, render_state.machine_state);
                modifications.push_back({{SicSimBackend::ModificationTarget::PC, 0}, instruction_address + instruction_length});
                instruction_string = handler->display_instruction(instruction.first, instruction_address, render_state.machine_state);
            }

            // render row
            ImGui::TableNextRow();
            ImGui::TableNextColumn();

            // render breakpoint toggle
            if (ImGui::Checkbox(("##breakpoint" + std::to_string(i)).c_str(), &is_breakpoint)) {
                if (is_breakpoint) {
                    breakpoints.push_back(current_address);
                } else {
                    breakpoints.erase(std::remove(breakpoints.begin(), breakpoints.end(), current_address), breakpoints.end());
                }
            }

            // render address
            ImGui::TableNextColumn();
            
            uint32_t base_color = ImGui::GetColorU32(ImGuiCol_TableRowBg);
            uint32_t highlight_color = ImGui::GetColorU32(ImGuiCol_TableRowBgAlt);

            if (current_address.get_unsigned() == machine_state_pc) {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, highlight_color);
            } else {
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, base_color);
            }

            ImGui::Text("%06X", instruction_address);

            // render label
            ImGui::TableNextColumn();

            //print number of labels
            for (const auto &label : render_state.code_labels) {
                if (label.first.get_unsigned() == current_address.get_unsigned()) {
                    ImGui::Text("%s", label.second.c_str());
                    break;
                }
            }

            // render instruction bytes
            ImGui::TableNextColumn();
            std::string instruction_bytes_string = "";
            // fixed length, XX XX XX XX
            for (int j = 0; j < instruction_length; ++j) {
                uint8_t buffer[32];
                snprintf((char *)buffer, sizeof(buffer), "%02X", instruction.first[j]);
                instruction_bytes_string += (char *)buffer;
                if (j < instruction_length - 1) {
                    instruction_bytes_string += " ";
                }
            }

            ImGui::Text("%s", instruction_bytes_string.c_str());

            // render instruction
            ImGui::TableNextColumn();
            ImGui::Text("%s", instruction_string.c_str());

            current_address = SicSimBackend::uint24_t(instruction_address + instruction_length);
        }
        ImGui::EndTable();
    }
} // namespace SicSimUi
