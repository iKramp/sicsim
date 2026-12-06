#pragma once
#include "backend/machine_state.h"
#include "string"
#include "ui/mod.h"

namespace SicSimBackend {
    bool load_program(const std::string &filename, SicSimUi::RenderState &render_state);
    bool load_program_bytes(const std::vector<uint8_t> &program_bytes, SicSimUi::RenderState &render_state);
}
