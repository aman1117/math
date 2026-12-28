#pragma once
/// @file
/// The calculations of this module as small functions. The walkthrough, the experiments, the figures
/// and the check use the same ones; README.md explains why each of them works.
///
/// For learning only: real keys, hashes and signatures belong in an audited library.

#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "common/fmt.hpp"
#include "common/hash.hpp"

namespace number_theory {

using namespace lab;

// ---------------------------------------------------------------- powers and inverses modulo m

/// a * b mod m, for any m below 2^63. The product may not fit into 64 bits, so for a large m it is built
/// by doubling and adding. Taking the remainder after every step does not change the result.
constexpr u64 mul_mod(u64 a, u64 b, u64 m) {
    a %= m;
    b %= m;
    if (m <= u64{1} << 32) return a * b % m;
    u64 result = 0;
    for (; b > 0; b >>= 1) {
        if (b & 1) result = (result + a) % m;
        a = (a + a) % m;
    }
    return result;
}

/// base^exponent mod m by repeated squaring: x^13 = x^8 * x^4 * x. It needs one squaring per BIT of the
/// exponent, so even an exponent with 2048 bits is no problem.
constexpr u64 pow_mod(u64 base, u64 exponent, u64 m) {
    u64 result = 1 % m;
    for (; exponent > 0; exponent >>= 1) {
        if (exponent & 1) result = mul_mod(result, base, m);
        base = mul_mod(base, base, m);
    }
    return result;
}

/// gcd(a, b), and whole numbers x and y with a * x + b * y = gcd.
struct Combination {
    i64 gcd, x, y;
};
/// Euclid's algorithm. On the way back, each step replaces the remainder a mod b by a - (a / b) * b.
constexpr Combination euclid(i64 a, i64 b) {
    if (b == 0) return {a, 1, 0};
    const Combination c = euclid(b, a % b);
    return {c.gcd, c.y, c.x - a / b * c.y};
}

/// The number that undoes "times a" modulo m: a * inverse = 1 (mod m).
constexpr i64 inverse_mod(i64 a, i64 m) {
    const Combination c = euclid(a, m);
    if (c.gcd != 1) throw std::invalid_argument("no inverse: the two numbers have a common factor");
    return floormod(c.x, m);
}

/// Prime by trying every divisor up to the square root. Fine for small numbers.
constexpr bool is_prime(u64 n) {
    for (u64 d = 2; d * d <= n; ++d)
        if (n % d == 0) return false;
    return n >= 2;
}

/// One round of the Miller-Rabin test for an odd n. A prime passes for every a. A composite number
/// passes for at most a quarter of them.
constexpr bool passes_miller_rabin(u64 n, u64 a) {
    u64 d = n - 1;
    int halvings = 0;
    for (; d % 2 == 0; d /= 2) ++halvings;
    u64 x = pow_mod(a, d, n);  // now square it again and again until the exponent is n - 1
    if (x == 1 || x == n - 1) return true;
    for (int i = 1; i < halvings; ++i) {
        x = mul_mod(x, x, n);
        if (x == n - 1) return true;
    }
    return false;  // either a^(n-1) is not 1, or we met a square root of 1 that is neither 1 nor -1
}

// ---------------------------------------------------------------- walks around a table

/// The slots of a table with m slots that you visit with jumps of `skip`, until you are back at 0.
inline std::vector<i64> walk(i64 m, i64 skip) {
    std::vector<i64> slots;
    i64 at = 0;
    do {
        slots.push_back(at);
        at = (at + skip) % m;
    } while (at != 0);
    return slots;
}

// ---------------------------------------------------------------- hashes

/// A word as a number in base `base`, modulo m, with a = 1, b = 2, c = 3 and so on.
constexpr u64 word_hash(std::string_view word, u64 base, u64 m) {
    u64 h = 0;
    for (const char c : word) h = (h * base + static_cast<u64>(c - 'a' + 1)) % m;
    return h;
}

/// The mixer of SplitMix64. Every output bit depends on every input bit, and two inputs never
/// collide, because each step can be undone.
constexpr u64 splitmix64(u64 x) {
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

/// The first `bits` bits of SHA-256: a toy hash that is short enough to be broken by trying.
inline u64 short_hash(const std::string& text, int bits) { return from_be(sha256(text).substr(0, 8)) >> (64 - bits); }

/// Hash prefix + "0", prefix + "1", ... until two of them agree. Returns the numbers of the two texts.
inline std::pair<int, int> first_collision(const std::string& prefix, int bits) {
    std::vector<int> seen(std::size_t{1} << bits, -1);
    for (int i = 0;; ++i) {
        int& other = seen[short_hash(prefix + std::to_string(i), bits)];
        if (other >= 0) return {other, i};
        other = i;
    }
}
/// Hash prefix + "0", prefix + "1", ... until one of them has the given hash. Returns its number.
inline int first_match(const std::string& prefix, u64 wanted, int bits) {
    int i = 0;
    while (short_hash(prefix + std::to_string(i), bits) != wanted) ++i;
    return i;
}

// ---------------------------------------------------------------- check digits

/// Luhn's sum: from the right, double every second digit (minus 9 if that is more than 9), add up all.
constexpr int luhn_sum(std::string_view digits) {
    int sum = 0;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        const int d = digits[digits.size() - 1 - i] - '0';
        sum += i % 2 == 0 ? d : d > 4 ? 2 * d - 9 : 2 * d;
    }
    return sum;
}
constexpr bool luhn_ok(std::string_view digits) { return luhn_sum(digits) % 10 == 0; }

/// Remainder of a division in which subtracting is XOR. `width` is the number of bits of `bits`, and
/// the generator has r + 1 bits; the remainder has r.
constexpr u64 xor_remainder(u64 bits, int width, u64 generator) {
    int r = 0;
    while (generator >> (r + 1)) ++r;
    for (int i = width - 1; i >= r; --i)
        if (bits >> i & 1) bits ^= generator << (i - r);
    return bits;
}

/// A number written with `width` binary digits.
inline std::string binary(u64 x, int width) {
    std::string s;
    for (int i = width - 1; i >= 0; --i) s += x >> i & 1 ? '1' : '0';
    return s;
}

}  // namespace number_theory
