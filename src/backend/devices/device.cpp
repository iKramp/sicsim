#include "device.h"
#include "backend/machine_state.h"
#include "backend/number_util.h"
#include <cstdio>

static SicSimBackend::Device *devices[256] = {nullptr};

class TestDevice : public SicSimBackend::Device {
    bool saved = false;
    uint8_t saved_value = 0;

public:
    uint8_t read() override {
        if (saved) {
            saved = false;
            return saved_value;
        } else {
            return getchar();
        }
    }
    uint8_t peek() override {
        if (saved) {
            return saved_value;
        } else {
            int value = getchar();
            if (value == EOF) {
                return 0;
            }
            saved = true;
            saved_value = static_cast<uint8_t>(value);
            return saved_value;
        }
    }
    void write(uint8_t value) override {
        putchar(value);
        fflush(stdout);
    }
    bool is_ready() override { return true; }
};

class DmaDevice : public SicSimBackend::Device {
    uint8_t state;
    uint8_t addr_high;
    uint8_t addr_mid;
    uint8_t addr_low;

public:
    uint8_t read() override { return 0; }
    uint8_t peek() override { return 0; }
    void write(uint8_t value) override {
        if (state == 0) {
            addr_high = value;
            state = 1;
        } else if (state == 1) {
            addr_mid = value;
            state = 2;
        } else if (state == 2) {
            addr_low = value;
            uint32_t u32_address = (static_cast<uint32_t>(addr_high) << 16) | (static_cast<uint32_t>(addr_mid) << 8) | static_cast<uint32_t>(addr_low);
            SicSimBackend::uint24_t source = SicSimBackend::read_memory(SicSimBackend::uint24_t(u32_address));
            SicSimBackend::uint24_t dest = SicSimBackend::read_memory(SicSimBackend::uint24_t(u32_address + 3));
            SicSimBackend::uint24_t cnt = SicSimBackend::read_memory(SicSimBackend::uint24_t(u32_address + 6));

            uint8_t *source_ptr = SicSimBackend::get_memory_pointer(source.get_unsigned());
            uint8_t *dest_ptr = SicSimBackend::get_memory_pointer(dest.get_unsigned());
            if (source_ptr != nullptr && dest_ptr != nullptr) {
                for (uint32_t i = 0; i < cnt.get_unsigned(); i++) {
                    dest_ptr[i] = source_ptr[i];
                }
            }
            state = 0;
        }
    }
    bool is_ready() override { return true; }
};

namespace SicSimBackend {
    Device *get_device(uint8_t device_id) { return devices[device_id]; }

    void init_devices() {
        for (int i = 0; i < 256; ++i) {
            devices[i] = new TestDevice();
        }
        delete devices[3];
        devices[3] = new DmaDevice();

    }
} // namespace SicSimBackend
