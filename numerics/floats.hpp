#pragma once
/// @file
/// Floating-point formats of any size, with the rules of IEEE 754 (the standard that every CPU and
/// GPU follows): how a number becomes a sign, a power of two and a few digits, and how a result is
/// rounded back into the format. TINY has 6 bits, so that you can write down all of its numbers.
///
/// A number of a format with e exponent bits and m mantissa bits is
///     (-1)^sign · 1.mantissa · 2^(code - bias)        bias = 2^(e-1) - 1
/// except for two codes: the smallest one drops the leading 1 (the evenly spaced numbers next to 0),
/// and the largest one means infinity or "not a number".

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include "common/fmt.hpp"

namespace numerics {

using namespace lab;

struct Format {
    std::string name;
    int exponent_bits, mantissa_bits;

    int bits() const { return 1 + exponent_bits + mantissa_bits; }
    int bias() const { return (1 << (exponent_bits - 1)) - 1; }
    int smallest_exponent() const { return 1 - bias(); }
    /// The gap between 1 and the next number.
    double epsilon() const { return std::ldexp(1.0, -mantissa_bits); }
    double largest() const { return (2 - epsilon()) * std::ldexp(1.0, bias()); }
    double smallest_normal() const { return std::ldexp(1.0, smallest_exponent()); }
    /// The smallest number above 0.
    double smallest() const { return std::ldexp(1.0, smallest_exponent() - mantissa_bits); }

    /// Distance from x to the next number of the format (x between 2^e and 2^(e+1): 2^(e - m)).
    double gap(double x) const {
        const int e = x == 0 ? smallest_exponent() : std::max(std::ilogb(x), smallest_exponent());
        return std::ldexp(1.0, e - mantissa_bits);
    }
    /// The nearest number of the format. Exactly in the middle between two of them, the one whose
    /// last bit is 0 wins ("ties to even"). Too large numbers become infinity.
    double round(double x) const {
        if (x == 0 || !std::isfinite(x)) return x;
        const double step = gap(x);                        // a power of 2, so x / step loses nothing
        const double y = std::nearbyint(x / step) * step;  // nearbyint: ties to even
        return std::abs(y) > largest() ? std::copysign(std::numeric_limits<double>::infinity(), x) : y;
    }
    /// Every number of the format that is not negative and not infinite, in increasing order.
    std::vector<double> numbers() const {
        std::vector<double> v;
        const int fractions = 1 << mantissa_bits, codes = (1 << exponent_bits) - 1;
        for (int code = 0; code < codes; ++code)
            for (int k = 0; k < fractions; ++k)
                v.push_back(code == 0 ? k * smallest() : std::ldexp(1.0 + k * epsilon(), code - bias()));
        return v;
    }
};

inline const Format TINY{"tiny", 3, 2}, FP16{"fp16", 5, 10}, BF16{"bf16", 8, 7}, FP32{"fp32", 8, 23},
    FP64{"fp64", 11, 52};

/// The bits of a number that the format can hold, as text.
struct Bits {
    std::string sign, exponent, mantissa;
};
inline std::string binary(std::uint64_t v, int width) {
    std::string s;
    for (int i = width - 1; i >= 0; --i) s += v >> i & 1 ? '1' : '0';
    return s;
}
inline Bits bits_of(const Format& f, double x) {
    const double a = std::abs(x);
    std::uint64_t code = 0, k = 0;
    if (std::isinf(x) || std::isnan(x)) {
        code = (1u << f.exponent_bits) - 1;
        k = std::isnan(x) ? 1ull << (f.mantissa_bits - 1) : 0;
    } else if (a < f.smallest_normal()) {
        k = static_cast<std::uint64_t>(a / f.smallest());
    } else {
        const int e = std::ilogb(a);
        code = static_cast<std::uint64_t>(e + f.bias());
        k = static_cast<std::uint64_t>((std::ldexp(a, -e) - 1) * std::ldexp(1.0, f.mantissa_bits));
    }
    return {std::signbit(x) ? "1" : "0", binary(code, f.exponent_bits), binary(k, f.mantissa_bits)};
}

/// A grid with equal steps: the whole numbers -levels ... levels times one shared step. int8 uses 127
/// levels, 4 bits use 7.
struct EvenGrid {
    double step;
    int levels;

    /// The step that puts the largest absolute value on the last level.
    static EvenGrid for_values(const std::vector<double>& v, int levels) {
        double top = 0;
        for (const double x : v) top = std::max(top, std::abs(x));
        return {top / levels, levels};
    }
    int code(double x) const { return static_cast<int>(std::nearbyint(x / step)); }
    double round(double x) const { return code(x) * step; }
};

}  // namespace numerics
