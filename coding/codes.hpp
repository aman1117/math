#pragma once
/// @file
/// The small tools of this module. The walkthrough, the experiments, the figures and the check all use
/// them; README.md explains why each of them works.
///
/// The main idea: an ARITHMETIC is an object with add, sub, mul and div. The function that puts a curve
/// through some points gets the arithmetic as an argument. So the same few lines run with ordinary
/// numbers, with remainders modulo 7 and with bytes, and you can see where dividing goes wrong.

#include <algorithm>
#include <array>
#include <bit>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/fmt.hpp"

namespace coding {

using namespace lab;

// ---------------------------------------------------------------- Hamming distance

/// In how many bits do a and b differ? XOR writes a 1 at exactly these places.
constexpr int distance(u64 a, u64 b) { return std::popcount(a ^ b); }

/// The distance of a code: the smallest distance between two different code words.
inline int smallest_distance(const std::vector<u64>& words) {
    int best = 64;
    for (std::size_t i = 0; i < words.size(); ++i)
        for (std::size_t j = i + 1; j < words.size(); ++j) best = std::min(best, distance(words[i], words[j]));
    return best;
}

/// The code words with the smallest distance to what was read. One word: that is the repair. Several
/// words: something is wrong, but nobody can say what was stored.
inline std::vector<u64> nearest(const std::vector<u64>& words, u64 read) {
    std::vector<u64> best;
    for (const u64 w : words) {
        if (!best.empty() && distance(w, read) > distance(best[0], read)) continue;
        if (!best.empty() && distance(w, read) < distance(best[0], read)) best.clear();
        best.push_back(w);
    }
    return best;
}

/// The code words that agree with `read` in all places that are not marked as unknown.
inline std::vector<u64> fitting(const std::vector<u64>& words, u64 read, u64 unknown) {
    std::vector<u64> out;
    for (const u64 w : words)
        if (((w ^ read) & ~unknown) == 0) out.push_back(w);
    return out;
}

/// Places are numbered from 1; place p is bit p - 1. XOR the numbers of all places that hold a 1.
constexpr int xor_of_places(u64 word) {
    int x = 0;
    for (int p = 1; word; ++p, word >>= 1)
        if (word & 1) x ^= p;
    return x;
}

/// Hamming's code with 7 places: the 4 data bits (first one first) go to the places 3, 5, 6 and 7. The
/// check bits at the places 1, 2 and 4 are chosen so that xor_of_places is 0. If one bit flips later,
/// xor_of_places is the number of its place.
constexpr u64 hamming_word(int data) {
    u64 word = 0;
    const int places[] = {3, 5, 6, 7};
    for (int i = 0; i < 4; ++i)
        if (data >> (3 - i) & 1) word |= u64{1} << (places[i] - 1);
    const int missing = xor_of_places(word);
    for (const int p : {1, 2, 4})
        if (missing & p) word |= u64{1} << (p - 1);
    return word;
}
/// With an eighth bit that makes the number of ones even.
constexpr u64 hamming_word_with_parity(int data) {
    const u64 word = hamming_word(data);
    return word | static_cast<u64>(std::popcount(word) & 1) << 7;
}

/// The places of a word as text, place 1 first: "0110011".
inline std::string places_text(u64 word, int length) {
    std::string s;
    for (int p = 0; p < length; ++p) s += word >> p & 1 ? '1' : '0';
    return s;
}
/// A number in base 2 with a fixed number of digits: binary(6, 4) == "0110".
inline std::string binary(int x, int digits) {
    std::string s;
    for (int i = digits - 1; i >= 0; --i) s += x >> i & 1 ? '1' : '0';
    return s;
}

// ---------------------------------------------------------------- four arithmetics

struct Ordinary {
    using Number = double;
    constexpr double add(double a, double b) const { return a + b; }
    constexpr double sub(double a, double b) const { return a - b; }
    constexpr double mul(double a, double b) const { return a * b; }
    constexpr double div(double a, double b) const { return a / b; }
};

/// Remainders modulo m, the numbers 0 to m - 1.
struct Modulo {
    using Number = int;
    int m;
    constexpr int add(int a, int b) const { return (a + b) % m; }
    constexpr int sub(int a, int b) const { return (a - b + m) % m; }
    constexpr int mul(int a, int b) const { return a * b % m; }
    /// "a divided by b" is a number s with b * s = a. Every such s: there may be none or several.
    std::vector<int> quotients(int a, int b) const {
        std::vector<int> all;
        for (int s = 0; s < m; ++s)
            if (mul(b, s) == a) all.push_back(s);
        return all;
    }
    int div(int a, int b) const {
        const std::vector<int> all = quotients(a, b);
        if (all.size() != 1) throw std::domain_error(f("modulo {}, {} / {} has {} answers", m, a, b, all.size()));
        return all[0];
    }
};

/// The numbers with `bits` bits. Adding is XOR. Multiplying keeps the remainder modulo a polynomial,
/// which is written as a number with one bit more: 0b1011 is x^3 + x + 1.
struct Bits {
    using Number = int;
    int bits, polynomial;
    constexpr int size() const { return 1 << bits; }
    constexpr int add(int a, int b) const { return a ^ b; }
    constexpr int sub(int a, int b) const { return a ^ b; }
    /// b is a sum of powers of 2, so a * b is a sum of some of the numbers a, 2a, 4a, ... "Times 2" is a
    /// shift. If the result has one bit too many, the polynomial goes into it once: XOR takes it away.
    constexpr int mul(int a, int b) const {
        int sum = 0;
        for (; b > 0; b >>= 1) {
            if (b & 1) sum ^= a;
            a <<= 1;
            if (a & size()) a ^= polynomial;
        }
        return sum;
    }
    constexpr int power(int a, int n) const {
        int r = 1;
        for (; n > 0; n >>= 1, a = mul(a, a))
            if (n & 1) r = mul(r, a);
        return r;
    }
    /// a^(size - 1) is 1 for every a except 0. So a^(size - 2) is the number that undoes "times a".
    constexpr int inverse(int a) const {
        if (a == 0) throw std::domain_error("nothing undoes \"times 0\"");
        return power(a, size() - 2);
    }
    constexpr int div(int a, int b) const { return mul(a, inverse(b)); }
};

inline constexpr Bits TINY{3, 0b1011};      // x^3 + x + 1, the divisor of the CRC example in number_theory
inline constexpr Bits BYTES{8, 0x11D};      // x^8 + x^4 + x^3 + x^2 + 1: storage systems, RAID 6, QR codes
inline constexpr Bits AES_BYTES{8, 0x11B};  // x^8 + x^4 + x^3 + x + 1: the cipher AES

/// How many factors a, a, a, ... until the product is 1 again? Only for a field and a != 0.
constexpr int order(const Bits& f, int a) {
    int n = 1;
    for (int x = a; x != 1; x = f.mul(x, a)) ++n;
    return n;
}

/// The same bytes, but multiplied with two tables: every byte except 0 is a power of 2, and exponents
/// add up. This is how blob_storage does it.
struct Tables {
    using Number = int;
    std::array<int, 512> power{};  ///< power[i] = 2^i, written twice, so that a sum of two exponents needs no "mod 255"
    std::array<int, 256> log{};    ///< log[a] = the i with 2^i = a (log[0] is never used)
    constexpr explicit Tables(const Bits& f) {
        int x = 1;
        for (std::size_t i = 0; i < 510; ++i, x = f.mul(x, 2)) {
            power[i] = x;
            if (i < 255) log[static_cast<std::size_t>(x)] = static_cast<int>(i);
        }
    }
    constexpr int add(int a, int b) const { return a ^ b; }
    constexpr int sub(int a, int b) const { return a ^ b; }
    constexpr int mul(int a, int b) const {
        return a == 0 || b == 0 ? 0 : power[static_cast<std::size_t>(exponent(a) + exponent(b))];
    }
    constexpr int div(int a, int b) const {
        if (b == 0) throw std::domain_error("division by 0");
        return a == 0 ? 0 : power[static_cast<std::size_t>(exponent(a) + 255 - exponent(b))];
    }
    constexpr int exponent(int a) const { return log[static_cast<std::size_t>(a)]; }
};
inline constexpr Tables FAST{BYTES};

// ---------------------------------------------------------------- the curve through some points

/// The height at x of the curve through given points is a weighted sum of their heights. The weights
/// depend only on the places of the points. Weight i is the value at x of a small curve that is 1 at
/// place i and 0 at all other places (Lagrange's formula).
template <class A>
std::vector<typename A::Number> weights(const A& f, const std::vector<typename A::Number>& places,
                                        typename A::Number x) {
    using Number = typename A::Number;
    std::vector<Number> w;
    for (std::size_t i = 0; i < places.size(); ++i) {
        Number top = 1, bottom = 1;
        for (std::size_t j = 0; j < places.size(); ++j) {
            if (j == i) continue;
            top = f.mul(top, f.sub(x, places[j]));
            bottom = f.mul(bottom, f.sub(places[i], places[j]));
        }
        w.push_back(f.div(top, bottom));
    }
    return w;
}

template <class A>
typename A::Number weighted_sum(const A& f, const std::vector<typename A::Number>& w,
                                const std::vector<typename A::Number>& heights) {
    typename A::Number sum = 0;
    for (std::size_t i = 0; i < w.size(); ++i) sum = f.add(sum, f.mul(w[i], heights[i]));
    return sum;
}

/// The height at x of the one curve of degree below k through k points.
template <class A>
typename A::Number height(const A& f, const std::vector<typename A::Number>& places,
                          const std::vector<typename A::Number>& heights, typename A::Number x) {
    return weighted_sum(f, weights(f, places, x), heights);
}

// ---------------------------------------------------------------- tables of coefficients

using Matrix = std::vector<std::vector<int>>;

inline Matrix identity(int n) {
    Matrix m(static_cast<std::size_t>(n), std::vector<int>(static_cast<std::size_t>(n), 0));
    for (std::size_t i = 0; i < m.size(); ++i) m[i][i] = 1;
    return m;
}

/// Gauss-Jordan elimination on the first `columns` columns; returns the number of pivots.
template <class A>
int eliminate(const A& f, Matrix& rows, std::size_t columns) {
    std::size_t done = 0;
    for (std::size_t c = 0; c < columns && done < rows.size(); ++c) {
        std::size_t p = done;
        while (p < rows.size() && rows[p][c] == 0) ++p;
        if (p == rows.size()) continue;
        std::swap(rows[done], rows[p]);
        const int scale = f.div(1, rows[done][c]);
        for (int& x : rows[done]) x = f.mul(scale, x);
        for (std::size_t r = 0; r < rows.size(); ++r) {
            const int factor = rows[r][c];
            if (r == done || factor == 0) continue;
            for (std::size_t j = 0; j < rows[r].size(); ++j)
                rows[r][j] = f.sub(rows[r][j], f.mul(factor, rows[done][j]));
        }
        ++done;
    }
    return static_cast<int>(done);
}

/// How many of the rows are independent?
template <class A>
int rank(const A& f, Matrix rows) {
    return eliminate(f, rows, rows.at(0).size());
}

template <class A>
Matrix inverse(const A& f, Matrix m) {
    const std::size_t n = m.size();
    for (std::size_t i = 0; i < n; ++i) {
        m[i].resize(2 * n, 0);
        m[i][n + i] = 1;
    }
    if (eliminate(f, m, n) < static_cast<int>(n)) throw std::invalid_argument("this table can't be undone");
    for (auto& row : m) row.erase(row.begin(), row.begin() + static_cast<std::ptrdiff_t>(n));
    return m;
}

// ---------------------------------------------------------------- codes for lost shards

/// Row i says how shard i is made from the k data shards. The first k rows are the identity: the data
/// shards are stored as they are.
///
/// "curve": the data are the heights at x = 0, ..., k - 1 of one curve, the others are heights further on.
inline Matrix curve_code(int k, int m) {
    std::vector<int> places(static_cast<std::size_t>(k));
    std::iota(places.begin(), places.end(), 0);
    Matrix g = identity(k);
    for (int x = k; x < k + m; ++x) g.push_back(weights(FAST, places, x));
    return g;
}
/// The same code without the fixed factors that every shard would carry: coefficient 1 / (x + y). This
/// is the "cauchy" code of blob_storage.
inline Matrix cauchy_code(int k, int m) {
    Matrix g = identity(k);
    for (int x = k; x < k + m; ++x) {
        g.emplace_back();
        for (int y = 0; y < k; ++y) g.back().push_back(FAST.div(1, x ^ y));
    }
    return g;
}
/// A famous mistake: the data are the COEFFICIENTS of the curve, the other shards are heights.
inline Matrix careless_code(int k, int m) {
    Matrix g = identity(k);
    for (int x = k; x < k + m; ++x) {
        g.emplace_back();
        for (int j = 0; j < k; ++j) g.back().push_back(BYTES.power(x, j));
    }
    return g;
}
/// 12 data shards in two groups of 6, one XOR per group, two shards over all 12 (Azure's design).
inline Matrix local_groups_code() {
    Matrix g = identity(12);
    std::vector<int> first(12, 0), second(12, 0), a, squares;
    for (std::size_t j = 0; j < 12; ++j) (j < 6 ? first : second)[j] = 1;
    for (int j = 1; j <= 6; ++j) a.push_back(j);       // coefficients that use only the low 4 bits
    for (int j = 1; j <= 6; ++j) a.push_back(16 * j);  // and only the high 4 bits
    for (const int c : a) squares.push_back(FAST.mul(c, c));
    for (const auto& row : {first, second, a, squares}) g.push_back(row);
    return g;
}

/// Every way to choose r of the numbers 0, ..., n - 1, each in increasing order.
inline std::vector<std::vector<int>> choices(int n, int r) {
    std::vector<std::vector<int>> out;
    std::vector<int> c(static_cast<std::size_t>(r));
    std::iota(c.begin(), c.end(), 0);
    if (r > n) return out;
    while (true) {
        out.push_back(c);
        int i = r - 1;
        while (i >= 0 && c[static_cast<std::size_t>(i)] == n - r + i) --i;
        if (i < 0) return out;
        ++c[static_cast<std::size_t>(i)];
        for (auto j = static_cast<std::size_t>(i) + 1; j < c.size(); ++j) c[j] = c[j - 1] + 1;
    }
}

/// The rows that are left when the shards in `lost` are gone.
inline Matrix without(const Matrix& rows, const std::vector<int>& lost) {
    Matrix left;
    for (int i = 0; i < static_cast<int>(rows.size()); ++i)
        if (std::find(lost.begin(), lost.end(), i) == lost.end()) left.push_back(rows[static_cast<std::size_t>(i)]);
    return left;
}

/// All sets of `losses` lost shards after which the data can't be rebuilt.
template <class A>
std::vector<std::vector<int>> fatal_losses(const A& f, const Matrix& code, int losses) {
    std::vector<std::vector<int>> out;
    for (const auto& lost : choices(static_cast<int>(code.size()), losses))
        if (rank(f, without(code, lost)) < static_cast<int>(code[0].size())) out.push_back(lost);
    return out;
}

/// A text cut into k rows of equal length, filled up with zeros. (The programs here cut "Erasure codes
/// save $$$!" into 4 rows, as rs_visual in blob_storage does.)
inline std::vector<std::vector<int>> cut(const std::string& text, int k) {
    const auto rows = static_cast<std::size_t>(k), width = std::max<std::size_t>(1, (text.size() + rows - 1) / rows);
    std::vector<std::vector<int>> shards(rows, std::vector<int>(width, 0));
    for (std::size_t i = 0; i < text.size(); ++i) shards[i / width][i % width] = static_cast<u8>(text[i]);
    return shards;
}

}  // namespace coding
