#include "number_util.h"
#include <iostream>

namespace SicSimBackend {
    int32_t uint24_t::get_signed() {
        if (this->value & 0x800000) {
            return static_cast<int32_t>(this->value & 0xFFFFFF) | 0xFF000000;
        } else {
            return static_cast<int32_t>(this->value);
        }
    }

    uint32_t uint24_t::get_unsigned() const {
        return value & 0xFFFFFF;
    }

    void uint24_t::set_value(uint32_t bits, uint8_t n_bits, bool is_signed) {
        if (is_signed) {
            bool is_negative = (bits & (1 << (n_bits - 1))) != 0;
            if (is_negative) {
                bits |= ~((1 << n_bits) - 1);
            } else {
                bits &= (1 << n_bits) - 1;
            }
        }
        value = bits & 0xFFFFFF;
    }

    uint24_t uint24_t::add(uint24_t other) {
        return uint24_t((get_signed() + other.get_signed()) & 0xFFFFFF);
    }

    uint24_t uint24_t::sub(uint24_t other) {
        return uint24_t((get_signed() - other.get_signed()) & 0xFFFFFF);
    }

    uint24_t uint24_t::mul(uint24_t other) {
        return uint24_t((get_signed() * other.get_signed()) & 0xFFFFFF);
    }

    uint24_t uint24_t::div(uint24_t other) {
        if (other.get_signed() == 0) {
            return uint24_t(0); // Handle division by zero gracefully
        }
        return uint24_t((get_signed() / other.get_signed()) & 0xFFFFFF);
    }

    uint24_t uint24_t::mod(uint24_t other) {
        return uint24_t((get_signed() % other.get_signed()) & 0xFFFFFF);
    }

    uint24_t uint24_t::bit_and(uint24_t other) {
        return uint24_t(get_unsigned() & other.get_unsigned());
    }

    uint24_t uint24_t::bit_or(uint24_t other) {
        return uint24_t(get_unsigned() | other.get_unsigned());
    }

    uint24_t uint24_t::shl(uint8_t n) {
        return uint24_t((get_unsigned() << n) & 0xFFFFFF);
    }

    uint24_t uint24_t::shr(uint8_t n, bool is_signed) {
        if (n >= 24) {
            return uint24_t(0);
        }

        bool is_negative = (get_signed() & 0x800000) != 0;
        uint32_t shifted = get_unsigned() >> n;
        if (is_signed && is_negative) {
            shifted |= ~((1 << (24 - n)) - 1);
        }
        return uint24_t(shifted & 0xFFFFFF);
    }

    uint64_t float48_t::get_u64() {
        return value & 0xFFFFFFFFFFFF;
    }

    //same format as double, except 36 bit mantissa instead of 52 bit
    //use reinterpret cast and extend the mantissa
    double float48_t::get_double() const {
        uint64_t extended_value = (value & 0xFFFFFFFFFFFF) << 16; // Extend mantissa to 52 bits
        double result = *reinterpret_cast<double*>(&extended_value);
        return result;
    }

    void float48_t::set_double(double d) {
        uint64_t double_bits = *reinterpret_cast<uint64_t*>(&d);
        value = (double_bits >> 16) & 0xFFFFFFFFFFFF; // Truncate mantissa to 36 bits
    }

    float48_t float48_t::add(float48_t other) {
        double result = this->get_double() + other.get_double();
        float48_t result_float;
        result_float.set_double(result);
        return result_float;
    }

    float48_t float48_t::sub(float48_t other) {
        double result = this->get_double() - other.get_double();
        float48_t result_float;
        result_float.set_double(result);
        return result_float;
    }

    float48_t float48_t::mul(float48_t other) {
        double result = this->get_double() * other.get_double();
        float48_t result_float;
        result_float.set_double(result);
        return result_float;
    }

    float48_t float48_t::div(float48_t other) {
        double result = this->get_double() / other.get_double();
        float48_t result_float;
        result_float.set_double(result);
        return result_float;
    }

    //mostly a no-op
    float48_t float48_t::norm() {
        double result = this->get_double();
        float48_t result_float;
        result_float.set_double(result);
        return result_float;
    }
}
