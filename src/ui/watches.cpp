#include "watches.h"
#include "backend/machine_state.h"
#include "imgui.h"

namespace SicSimUi {
    void render_watches(RenderState &render_state) {
        static uint64_t curr_row = 0;
        static float scroll_progress = 0.0f;

        ImGuiIO &io = ImGui::GetIO();
        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_RootWindow)) {
            scroll_progress += io.MouseWheel;
        }

        while (scroll_progress <= -1.0f) {
            curr_row++;
            scroll_progress += 1.0f;
        }
        while (scroll_progress >= -1.0f) {
            if (curr_row > 0) {
                curr_row--;
            }
            scroll_progress -= 1.0f;
        }

        ImGui::BeginTable("Data", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg);
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 20.0f);
        ImGui::TableSetupColumn("Address", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        // max row to render
        uint64_t max_row = curr_row + 10;
        // all rows processed, either rendered or skipped
        uint64_t rows_done = 0;
        uint64_t max_renderable_row = 0;
        for (auto &label : render_state.data_labels) {
            uint64_t num_rows = label.count;
            bool expanded = label.address.get_unsigned() & 0x800000;
            uint64_t num_rows_rendered = expanded ? num_rows : 1;

            max_renderable_row = rows_done + num_rows_rendered - 1;

            uint64_t start_row;
            uint64_t end_row;
            if (curr_row < rows_done) {
                start_row = 0;
                if (max_row < rows_done) {
                    break;
                }
                end_row = rows_done + num_rows_rendered > max_row ? max_row - rows_done : num_rows_rendered;
            } else if (curr_row < rows_done + num_rows_rendered) {
                start_row = curr_row - rows_done;
                end_row = rows_done + num_rows_rendered > max_row ? max_row - rows_done : num_rows_rendered;
            } else {
                rows_done += num_rows_rendered;
                continue;
            }


            for (uint64_t i = start_row; i < end_row; ++i) {
                ImGui::TableNextRow();

                uint32_t address = (label.address.get_unsigned() & 0x7FFFFF) + i * label.field_width;

                // render expand checkbox
                ImGui::TableNextColumn();
                if (i == 0 && label.count > 1) {
                    if (ImGui::Checkbox(("##expand" + std::to_string(address)).c_str(), &expanded)) {
                        if (expanded) {
                            label.address.set_value(address | 0x800000, 24, false);
                        } else {
                            label.address.set_value(address & 0x7FFFFF, 24, false);
                        }
                    }
                } else {
                    //empty element with pushed height
                    ImGui::Dummy(ImVec2(0.0f, ImGui::GetFrameHeight()));
                }

                ImGui::TableNextColumn();
                ImGui::Text("%06X", address);

                //label
                ImGui::TableNextColumn();
                if (num_rows_rendered == 1) {
                    ImGui::Text("%s", label.label.c_str());
                } else {
                    ImGui::Text("%s[%d]", label.label.c_str(), i);
                }
                
                //data
                ImGui::TableNextColumn();
                if (label.field_width == 1) {
                    ImGui::Text("%02X", SicSimBackend::read_memory_byte(address));
                } else if (label.field_width == 3) {
                    SicSimBackend::uint24_t value = SicSimBackend::read_memory(address);
                    ImGui::Text("%06X", value.get_unsigned());
                } else if (label.field_width == 6) {
                    SicSimBackend::float48_t value = SicSimBackend::read_memory_float(address);
                    ImGui::Text("%f", value.get_double());
                } else {
                    ImGui::Text("Invalid field width");
                }
            }
            rows_done += num_rows_rendered;
        }

        if (curr_row > max_renderable_row) {
            curr_row = max_renderable_row;
        }

        ImGui::EndTable();
    }
} // namespace SicSimUi
