#include "memory_view.h"
#include "array"
#include "backend/instructions/instruction.h"
#include "backend/machine_state.h"
#include "extensions/imgui_hex_editor/imgui_hex.h"
#include "ui/mod.h"

static ImGuiHexEditorState hex_state;

namespace SicSimUi {
    int write_callback(ImGuiHexEditorState *state, int offset, void *data, int size) {
        uint8_t *start_ptr = (uint8_t *)state->Bytes + offset;
        memcpy(start_ptr, data, size);
        SicSimBackend::set_max_written_address(offset + size, false);
        return size;
    }

    void render_memory_view(uint8_t *data, RenderState &render_state) {
        hex_state.Bytes = data;
        hex_state.MaxBytes = 1 << 19; //20 bit addresses
        hex_state.WriteCallback = write_callback;
        int instruction_length = 1;
        uint32_t instruction_address = render_state.machine_state.PC.get_unsigned();
        std::pair<std::array<uint8_t, 4>, bool> instruction = SicSimBackend::read_memory_instruction(instruction_address);

        SicSimBackend::InstructionHandler *handler = SicSimBackend::get_instruction_handler(instruction.first[0]);
        SicSimBackend::ModificationList modifications;
        if (handler != nullptr) {
            modifications = handler->handle(instruction.first, instruction_address, render_state.machine_state);
            instruction_length = handler->n_bytes(instruction.first, instruction_address, render_state.machine_state);
        }

        hex_state.HighlightRanges.clear();

        {
            ImGuiHexEditorHighlightRange pc_range;
            pc_range.From = instruction_address;
            pc_range.To = instruction_address + instruction_length - 1;
            pc_range.Color = IM_COL32(100, 100, 255, 75);
            pc_range.Flags = ImGuiHexEditorHighlightFlags_FullSized | ImGuiHexEditorHighlightFlags_Border;
            hex_state.HighlightRanges.push_back(pc_range);
        }

        ImGui::BeginHexEditor("##Hex editor", &hex_state);
        ImGui::EndHexEditor();
    }
} // namespace SicSimUi
