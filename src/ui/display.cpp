#include "display.h"
#include "imgui.h"

namespace SicSimUi {
    void render_display(uint8_t *memory, RenderState &render_state) {
        static int display_width = 256;
        static int display_height = 256;
        static int display_addr_start = 0xA000;
        static float display_scale = 1.0f;

        render_state.display_memory = memory + display_addr_start;
        render_state.display_width = display_width;
        render_state.display_height = display_height;

        ImGui::InputInt("DisplayWidth", &display_width, 0, 0);
        ImGui::InputInt("DisplayHeight", &display_height, 0, 0);
        ImGui::InputInt("DisplayAddrStart", &display_addr_start, 0, 0);
        ImGui::SliderFloat("DisplayScale", &display_scale, 0.1f, 20.0f);

        float window_width = display_width * display_scale;
        float window_height = display_height * display_scale;

        ImGui::BeginChild("Framebuffer", ImVec2(window_width, window_height));

        if (render_state.display_texture == nullptr) {
            ImGui::Text("Display texture not initialized.");
        } else {
            // // Render the display texture
            // ImGui::Image((ImTextureID)render_state.display_texture, ImVec2(window_width, window_height));
            ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest);
            ImGui::GetWindowDrawList()->AddImage((ImTextureID)render_state.display_texture, ImGui::GetCursorScreenPos(),
                                                 ImVec2(ImGui::GetCursorScreenPos().x + window_width, ImGui::GetCursorScreenPos().y + window_height));
        }

        ImGui::EndChild();
    }

} // namespace SicSimUi
