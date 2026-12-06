#pragma once

#include <cstdint>

namespace SicSimBackend {
    // 24B numbers

    class uint24_t {
        uint32_t value;

    public:
        uint24_t() : value(0) {}
        uint24_t(uint64_t v) : value(v & 0xFFFFFF) {}

        int32_t get_signed();
        uint32_t get_unsigned() const;

        uint24_t add(uint24_t other);
        uint24_t sub(uint24_t other);
        uint24_t mul(uint24_t other);
        uint24_t div(uint24_t other);
        uint24_t mod(uint24_t other);
        uint24_t bit_and(uint24_t other);
        uint24_t bit_or(uint24_t other);
        uint24_t shl(uint8_t n);
        uint24_t shr(uint8_t other, bool is_signed);

        void set_value(uint32_t bits, uint8_t n_bits, bool is_signed);

        bool operator==(const uint24_t &other) const {
            return get_unsigned() == other.get_unsigned();
        }
    };

    class float48_t {
        uint64_t value;

    public:
        //1 bit sign, 11 bits exponent, 36 bits mantissa
        float48_t() : value(0) {}
        float48_t(uint64_t v) : value(v & 0xFFFFFFFFFFFF) {}
        float48_t(double d) {
            set_double(d);
        }

        double get_double() const;
        void set_double(double d);
        float48_t add(float48_t other);
        float48_t sub(float48_t other);
        float48_t mul(float48_t other);
        float48_t div(float48_t other);
        float48_t norm();

        uint64_t get_u64();
        void set_u64(uint64_t v) { value = v & 0xFFFFFFFFFFFF; }
    };
} // namespace SicSimBackend
