/// Checks every formula and every number of numerics/README.md: by hand, by listing all numbers of a
/// small format, with exact fractions, or by experiment. If the text says it, this program computes it.
///
/// The training runs give other numbers on other machines, so for those the check tests the claim, not
/// the digits.
#include <bit>
#include <cmath>
#include <limits>

#include "common/check.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "numerics/exact.hpp"
#include "numerics/floats.hpp"
#include "numerics/lost_digits.hpp"
#include "numerics/search.hpp"
#include "numerics/tiny_rnn.hpp"

using namespace numerics;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool close(double a, double b, double relative) { return std::abs(a - b) <= relative * std::abs(b); }

/// The equations of the disks, solved by elimination with exchanged lines, as solve() in common/linalg
/// does it. z - x · y is calculated with one rounding (fused) or with two, whatever the compiler likes.
double exchanged(const Group& g, bool fused) {
    const auto minus_product = [fused](double z, double x, double y) {
        const volatile double product = x * y;  // volatile: the compiler must not fuse it on its own
        return fused ? std::fma(-x, y, z) : z - product;
    };
    const std::size_t m = static_cast<std::size_t>(g.lost) + 1;
    std::vector<std::vector<double>> A(m, std::vector<double>(m + 1, 0));  // the last column is the right side
    for (std::size_t i = 0; i < m; ++i) {
        const double a = g.deaths(static_cast<int>(i)), b = g.repairs(static_cast<int>(i));
        A[i][i] = a + b;
        A[i][m] = 1;
        if (i + 1 < m) A[i][i + 1] = -a;
        if (i > 0) A[i][i - 1] = -b;
    }
    for (std::size_t c = 0; c < m; ++c) {
        std::size_t top = c;
        for (std::size_t r = c + 1; r < m; ++r)
            if (std::abs(A[r][c]) > std::abs(A[top][c])) top = r;
        std::swap(A[top], A[c]);
        for (std::size_t r = c + 1; r < m; ++r) {
            const double k = A[r][c] / A[c][c];
            for (std::size_t j = c; j <= m && k != 0; ++j) A[r][j] = minus_product(A[r][j], k, A[c][j]);
        }
    }
    std::vector<double> x(m);
    for (std::size_t r = m; r-- > 0;) {
        double s = A[r][m];
        for (std::size_t k = r + 1; k < m; ++k) s = minus_product(s, A[r][k], x[k]);
        x[r] = s / A[r][r];
    }
    return x[0];
}

void floating_point(Checks& checks) {
    checks.section("1. Floating-point numbers");
    checks.report("0.1 + 0.2 = 0.30000000000000004, not 0.3; 1.1 + 2.2 = 3.3000000000000003, not 3.3",
                  0.1 + 0.2 != 0.3 && f("{}", 0.1 + 0.2) == "0.30000000000000004" &&
                      f("{}", 1.1 + 2.2) == "3.3000000000000003" && 1.1 + 2.2 != 3.3);
    checks.report(
        "9007199254740993 becomes 9007199254740992 = 2^53 in a double",
        static_cast<double>(9007199254740993LL) == 9007199254740992.0 && std::ldexp(1.0, 53) == 9007199254740992.0);

    const std::vector<double> expected = {0,    0.0625, 0.125, 0.1875, 0.25, 0.3125, 0.375, 0.4375, 0.5, 0.625,
                                          0.75, 0.875,  1,     1.25,   1.5,  1.75,   2,     2.5,    3,   3.5,
                                          4,    5,      6,     7,      8,    10,     12,    14};
    checks.report("the 28 numbers of the 6-bit format are those of the table", TINY.numbers() == expected);
    checks.report("the gap does not change at 0.25; in the special row a number is 0.f times 2^(1 - b)",
                  TINY.gap(0.1) == 0.0625 && TINY.gap(0.25) == 0.0625 && TINY.gap(0.5) == 0.125 &&
                      bits_of(TINY, 0.1875).exponent == "000" && bits_of(TINY, 0.1875).mantissa == "11" &&
                      0.1875 == 0.75 * std::ldexp(1.0, 1 - TINY.bias()));
    checks.report("its bias is 3; 3.5 = 1.11 (binary) times 2^1 has sign 0, code 100, mantissa 11",
                  TINY.bias() == 3 && bits_of(TINY, 3.5).sign == "0" && bits_of(TINY, 3.5).exponent == "100" &&
                      bits_of(TINY, 3.5).mantissa == "11");
    bool nearest = true;
    for (double x = 0; x < 15; x += 1 / 1024.0) {
        double best = 0;
        for (const double y : expected)
            if (std::abs(y - x) < std::abs(best - x) ||
                (std::abs(y - x) == std::abs(best - x) && bits_of(TINY, y).mantissa.back() == '0'))
                best = y;
        nearest &= TINY.round(x) == best;
    }
    checks.report("rounding gives the nearest number of the list, ties to the last bit 0 (15,360 numbers)", nearest);
    bool normal_row = true;
    for (double x = 0.25; x <= 14; x += 1 / 1024.0) normal_row &= std::abs(TINY.round(x) - x) <= x / 8;
    checks.report(
        "its relative error is at most 12.5% from 0.25 to 14 (2.2: 9%), but 0.1 is 25% off",
        normal_row && near((2.2 - TINY.round(2.2)) / 2.2, 0.09, 1e-3) && near(TINY.round(0.1) / 0.1 - 1, 0.25));
    checks.report("1.1 → 1, 2.2 → 2, 3.3 → 3.5, so 1.1 + 2.2 = 3",
                  TINY.round(1.1) == 1 && TINY.round(2.2) == 2 && TINY.round(3.3) == 3.5 &&
                      TINY.round(TINY.round(1.1) + TINY.round(2.2)) == 3);
    checks.report("your turn: 5.4 → 5, 0.1 → 0.125, and 256 + 0.5 = 256 in bf16",
                  TINY.round(5.4) == 5 && TINY.round(0.1) == 0.125 && BF16.round(256.5) == 256 && BF16.gap(256) == 2);

    bool limits = true;
    for (const auto& [format, largest, gap, digits] : {std::tuple<Format, double, double, double>{TINY, 14, 0.25, 0.9},
                                                       {FP16, 65504, 0.00098, 3.3},
                                                       {BF16, 3.4e38, 0.0078, 2.4},
                                                       {FP32, 3.4e38, 1.2e-7, 7.2},
                                                       {FP64, 1.797e308, 2.2e-16, 16}})
        limits &= std::isfinite(format.largest()) && close(format.largest(), largest, 0.01) &&
                  close(format.epsilon(), gap, 0.01) &&
                  near((format.mantissa_bits + 1) * std::log10(2.0), digits, 0.06);
    checks.report("the table of formats: largest number, gap above 1, decimal digits", limits);
    checks.report("float and double of this machine are fp32 and fp64",
                  FP32.largest() == static_cast<double>(std::numeric_limits<float>::max()) &&
                      FP32.epsilon() == static_cast<double>(std::numeric_limits<float>::epsilon()) &&
                      FP64.largest() == std::numeric_limits<double>::max() &&
                      FP64.epsilon() == std::numeric_limits<double>::epsilon());
    Generator rng(0);
    bool same = true, bound = true;
    for (int i = 0; i < 2000000; ++i) {
        const double x =
            std::ldexp(rng.uniform(1, 2), static_cast<int>(rng.integers(-140, 128))) * (rng.random() < 0.5 ? -1 : 1);
        same &= FP32.round(x) == static_cast<double>(static_cast<float>(x));
        for (const Format* format : {&FP16, &BF16, &FP32}) {
            const double y = format->round(x);
            if (std::abs(x) >= format->smallest_normal() && std::isfinite(y))
                bound &= std::abs(y - x) <= std::ldexp(std::abs(x), -format->mantissa_bits - 1);
        }
    }
    checks.report("the rounding rule = the conversion from double to float of the CPU (2,000,000 numbers)", same);
    checks.report("the relative error is at most half of epsilon (normal numbers of fp16, bf16, fp32)", bound);
    bool trick = true;
    for (int i = 0; i < 1000000; ++i) {
        const float x = std::bit_cast<float>(rng.next_u32());
        if (!std::isfinite(x)) continue;
        const std::uint32_t u = std::bit_cast<std::uint32_t>(x);
        const float r =
            std::bit_cast<float>((u + 0x7FFF + (u >> 16 & 1)) & 0xFFFF0000u);  // the bit trick of ml/distributed
        trick &= BF16.round(static_cast<double>(x)) == static_cast<double>(r);
    }
    checks.report("bf16 is the upper half of a float, rounded (1,000,000 random bit patterns)", trick);

    const Fraction tenth = Fraction(1) / Fraction(10), a = Fraction::of(0.1), b = Fraction::of(0.2),
                   c = Fraction::of(0.3);
    checks.report("the stored 0.1 and 0.2 are too large, the stored 0.3 is too small",
                  tenth < a && Fraction(2) * tenth < b && c < Fraction(3) * tenth);
    const double above = std::nextafter(0.3, 1.0);
    checks.report("the exact sum of the stored 0.1 and 0.2 lies exactly in the middle between two doubles",
                  a + b == (c + Fraction::of(above)) / Fraction(2) && 0.1 + 0.2 == above);
    checks.report("the tie goes to the double whose last bit is 0",
                  bits_of(FP64, above).mantissa.back() == '0' && bits_of(FP64, 0.3).mantissa.back() == '1');
    checks.report("the gap near 0.3 is 5.55e-17",
                  near((Fraction::of(above) - c).value(), 5.55e-17, 1e-19) && FP64.gap(0.3) == std::ldexp(1.0, -54));
    bool never = true;
    for (int j = 1; j <= 60; ++j)
        never &= !(tenth * Fraction(BigInt(1).shifted_left(j)) ==
                   Fraction(BigInt((BigInt(1).shifted_left(j)).divided_by(10))));
    checks.report("1/10 is not n / 2^j for j up to 60; its binary digits repeat 0011",
                  never && bits_of(FP64, 0.1).mantissa.substr(0, 16) == "1001100110011001");
    const auto changed = [](double x, double y) {
        return std::bit_cast<std::uint64_t>(x) ^ std::bit_cast<std::uint64_t>(y);
    };
    checks.report("40.3 and 40.4 differ down to the last bit, 120 and 121 in one bit near the front",
                  std::countr_zero(changed(40.3, 40.4)) == 0 && std::countr_zero(changed(120, 121)) == 46 &&
                      std::popcount(changed(120, 121)) == 1);
    checks.report("exact in a double: 0.75, 2^60; not 0.6, not 2^60 + 1",
                  Fraction::of(0.75) == Fraction(3) / Fraction(4) &&
                      !(Fraction::of(0.6) == Fraction(3) / Fraction(5)) &&
                      static_cast<double>((1LL << 60) + 1) == std::ldexp(1.0, 60));
    checks.report("a float counts only to 2^24 = 16,777,216",
                  16777216.0f + 1.0f == 16777216.0f && 16777215.0f + 1.0f == 16777216.0f);
    checks.report("a 64-bit hash divided by 2^64 can become exactly 1, a 53-bit hash divided by 2^53 cannot",
                  static_cast<double>(~0ull) / std::ldexp(1.0, 64) == 1 &&
                      static_cast<double>((1ull << 53) - 1) / std::ldexp(1.0, 53) < 1);
    checks.report("near 10^10 two doubles are 2e-6 apart", near(std::nextafter(1e10, 1e11) - 1e10, 2e-6, 1e-7));
}

void growing_errors(Checks& checks) {
    checks.section("2. Rounding errors that grow");
    checks.report("6-bit format: (8 + 1) + 1 = 8, but 8 + (1 + 1) = 10",
                  TINY.round(TINY.round(8 + 1) + 1) == 8 && TINY.round(8 + TINY.round(1 + 1)) == 10);
    checks.report("1.1 - 1 = 0 there: the stored 1.1 is 9% wrong, the difference 100%",
                  TINY.round(TINY.round(1.1) - 1) == 0 && near(0.1 / 1.1, 0.09, 1e-3));
    Generator rng(1);
    bool rounded_once = true, weighted = true;
    for (int i = 0; i < 5000; ++i) {
        const double x = rng.normal(0, 1) * std::pow(10, rng.uniform(-3, 3)),
                     y = rng.normal(0, 1) * std::pow(10, rng.uniform(-3, 3));
        for (const double s : {x + y, x * y, x / y}) {
            const Fraction exact = s == x + y   ? Fraction::of(x) + Fraction::of(y)
                                   : s == x * y ? Fraction::of(x) * Fraction::of(y)
                                                : Fraction::of(x) / Fraction::of(y);
            if (std::abs(s) > 1e-300)
                rounded_once &= std::abs((Fraction::of(s) / exact - Fraction(1)).value()) <= std::ldexp(1.0, -53);
        }
        // Positive numbers with relative errors d1 and d2: the sum has a relative error between them.
        const double p = std::abs(x), q = std::abs(y), d1 = rng.normal(0, 0.1), d2 = rng.normal(0, 0.1);
        const double err = (p * (1 + d1) + q * (1 + d2)) / (p + q) - 1;
        weighted &= err <= std::max(d1, d2) + 1e-12 && err >= std::min(d1, d2) - 1e-12;
    }
    checks.report(
        "+, ×, ÷ give the exact result with an error of at most u = 2^-53 (15,000 results, checked with fractions)",
        rounded_once && near(std::ldexp(1.0, -53), 1.1e-16, 2e-18));
    checks.report("the error of a sum of positive numbers lies between the two errors", weighted);
    bool each_adds_one = true;
    for (int run = 0; run < 400; ++run) {
        // Combine positive numbers in a random order with +, × and ÷. Every intermediate result is used once.
        std::vector<std::pair<double, Fraction>> pool;
        const int operations = static_cast<int>(rng.integers(1, 16));
        for (int i = 0; i <= operations; ++i) {
            const double v = std::pow(10, rng.uniform(-2, 2));
            pool.emplace_back(v, Fraction::of(v));
        }
        while (pool.size() > 1) {
            rng.shuffle(pool);
            const auto [x, exact_x] = pool.back();
            pool.pop_back();
            auto& [y, exact_y] = pool.back();
            const i64 kind = rng.integers(0, 3);
            y = kind == 0 ? x + y : kind == 1 ? x * y : x / y;
            exact_y = kind == 0 ? exact_x + exact_y : kind == 1 ? exact_x * exact_y : exact_x / exact_y;
        }
        each_adds_one &= std::abs((Fraction::of(pool[0].first) / pool[0].second - Fraction(1)).value()) <=
                         operations * std::ldexp(1.0, -53) * (1 + 1e-12);
    }
    checks.report(
        "n operations +, ×, ÷ on positive numbers, each result used once: error at most n · u (400 random formulas)",
        each_adds_one && near(100 * std::ldexp(1.0, -53), 1e-14, 2e-15));
    double square = 1 + 1e-12;
    for (int i = 0; i < 10; ++i) square *= square;
    checks.report("squaring ten times makes an error 2^10 times larger", close((square - 1) / 1e-12, 1024, 2e-3));
    checks.report("1.0001 - 1: the factor is about 20,000", close((1.0001 + 1) / (1.0001 - 1), 20000, 1e-3));
    std::vector<float> tenths(10000000, 0.1f);
    float plain = 0;
    for (const float x : tenths) plain += x;
    const double truth = 1e7 * static_cast<double>(0.1f),
                 pairs = static_cast<double>(pairwise_sum(tenths.data(), static_cast<i64>(tenths.size())));
    checks.report("0.1 ten million times in float: 1,087,937, 9% too much; the limit is 60%",
                  plain == 1087937.0f && near(static_cast<double>(plain) / truth - 1, 0.088, 5e-4) &&
                      near(1e7 * std::ldexp(1.0, -24), 0.6, 0.01));
    checks.report("in pairs: right to 6 digits; log2(10^7) = 23.3 levels",
                  std::abs(pairs / truth - 1) < 1e-6 && near(std::log2(1e7), 23.25, 0.01));

    const Group g = ten_plus_four(6);
    const double days = exact_total(g), safe = ladder_total(g);
    checks.report("the disks: the exact answer is 1.185822e21 hours, and the ladder in double gives the same digits",
                  f("{:.6e}", days) == "1.185822e+21" && f("{:.6e}", safe) == "1.185822e+21" &&
                      std::abs(safe / days - 1) < 1e-14);
    const Eliminated e = eliminate(g);
    const std::vector<Fraction> climbs = ladder<Fraction>(g, as_fraction);
    std::vector<double> wrong, factor;
    for (int i = 1; i <= 4; ++i) {
        const auto k = static_cast<std::size_t>(i);
        wrong.push_back(std::abs(e.climb[k] / climbs[k].value() - 1));
        factor.push_back(g.repairs(i) / g.deaths(i));
    }
    bool ladder_fine = true;
    const std::vector<double> plain_climbs = ladder<double>(g, as_double);
    for (std::size_t k = 0; k < climbs.size(); ++k)
        ladder_fine &= std::abs(plain_climbs[k] / climbs[k].value() - 1) < 1e-15;
    checks.report("b / a: 5,563, 12,053, 19,723, 28,927", near(factor[0], 5563, 0.5) && near(factor[1], 12053, 0.5) &&
                                                              near(factor[2], 19723, 0.5) &&
                                                              near(factor[3], 28927, 0.5));
    checks.report("the error of the elimination grows by about b / a per line: 3e-13, 3e-9, 7e-5, 66%",
                  f("{:.0e} {:.0e} {:.0e} {:.0%}", wrong[0], wrong[1], wrong[2], wrong[3]) == "3e-13 3e-09 7e-05 66%");
    bool always_one = true;
    Fraction back = 0;
    for (int i = 0; i <= g.lost; ++i) {
        const Fraction die = Fraction::of(g.deaths(i)), repair = Fraction::of(g.repairs(i)),
                       rest = die + repair - repair * back;
        always_one &= rest == die;
        back = die / rest;
        always_one &= back == Fraction(1);
    }
    checks.report("without rounding, c is exactly 1 in every line, and (a + b) - b · c is exactly a", always_one);
    checks.report("in the last line c is 0.99993, the result is 2.94 times too large, and 66% of the time are missing",
                  near(e.back[3], 0.99993, 5e-6) && near(0.6666897133 - 0.6666218568, 0.0000678565, 1e-12) &&
                      near(0.0000678565 / 0.0000230467, 2.94, 0.01) && near(1 - 1 / 2.94, 0.66, 5e-3));
    checks.report("its last line: 0.6666897133 - 0.6666218568 instead of 0.0000230467",
                  near(g.deaths(4) + g.repairs(4), 0.6666897133, 1e-10) && near(g.deaths(4), 0.0000230467, 1e-10) &&
                      std::abs(g.repairs(4) * e.back[3] - 0.6666218568) < 1e-9,
                  f("{:.10f}", g.repairs(4) * e.back[3]));
    checks.report("all errors of the ladder are below 1e-15", ladder_fine);
    const double product = factor[0] * factor[1] * factor[2] * factor[3] * std::ldexp(1.0, -53);
    checks.report("the factors together: 3.8e16, times u: 4.2",
                  close(factor[0] * factor[1] * factor[2] * factor[3], 3.8e16, 0.01) && near(product, 4.2, 0.06));
    bool solved = true;
    for (int i = 0; i <= g.lost; ++i) {
        Fraction here = 0, worse = 0, better = 0;  // the time that is left is the sum of all climbs from here on
        for (int k = 0; k <= g.lost; ++k) {
            const Fraction& climb = climbs[static_cast<std::size_t>(k)];
            if (k >= i) here = here + climb;
            if (k > i) worse = worse + climb;
            if (i > 0 && k >= i - 1) better = better + climb;
        }
        const Fraction die = Fraction::of(g.deaths(i)), repair = Fraction::of(g.repairs(i));
        solved &= (die + repair) * here == Fraction(1) + die * worse + repair * better;
    }
    checks.report("the ladder solves (a + b) · T = 1 + a · T(worse) + b · T(better) in every line, exactly", solved);
    checks.report("with one piece missing: a = 13 · 2.3e-6 = 0.00003 and b = 1/6",
                  near(g.die, 2.3e-6, 5e-8) && near(g.deaths(1), 0.00003, 5e-7) && near(g.repairs(1), 1 / 6.0));
    checks.report("66% are missing after the elimination", near(e.total / days - 1, -0.66, 5e-3),
                  f("{:+.1%}", e.total / days - 1));
    checks.report("another order of the steps: 85% are missing if z - x · y has two roundings, 71% if it has one",
                  near(exchanged(g, false) / days - 1, -0.85, 5e-3) && near(exchanged(g, true) / days - 1, -0.71, 5e-3),
                  f("solve() on this machine: {:+.1%}", by_solver(g) / days - 1));
    const Group fast = ten_plus_four(3);
    checks.report("a repair in 3 hours: a negative time in all three",
                  eliminate(fast).total < 0 && exchanged(fast, false) < 0 && exchanged(fast, true) < 0,
                  f("{:.2e} hours", eliminate(fast).total));
    Group nudged = g;
    nudged.die = -std::log(1 - 0.02000000001) / 8766;
    const double moved = exact_total(nudged);
    checks.report("2% changed in the 10th digit: the right result changes in its 10th digit, too",
                  f("{:.6e}", moved) == f("{:.6e}", days) && std::abs(moved / days - 1) > 1e-9 &&
                      std::abs(moved / days - 1) < 1e-8,
                  f("{:.10e} and {:.10e}", days, moved));
    checks.report("but the elimination changes from 66% to 37% too little",
                  near(eliminate(nudged).total / moved - 1, -0.37, 5e-3),
                  f("{:+.1%}", eliminate(nudged).total / moved - 1));
    Fraction sum = 0;
    for (const Fraction& c : climbs) sum = sum + c;
    checks.report("the exact fraction has about 800 digits at the top and at the bottom",
                  sum.n.str().size() > 700 && sum.d.str().size() > 700,
                  f("{} and {}", sum.n.str().size(), sum.d.str().size()));
    checks.report("a third added three times is exactly 1 with fractions",
                  Fraction(1) / Fraction(3) + Fraction(1) / Fraction(3) + Fraction(1) / Fraction(3) == Fraction(1) &&
                      0.1 * 3 != 0.3);

    // The smallest chaotic loop: the angle doubles, so x = sin²(angle) follows x → 4x(1 − x).
    double angle = 0.3, x = std::sin(angle) * std::sin(angle);
    bool doubles = true;
    for (int i = 0; i < 20; ++i) {
        angle *= 2;
        x = 4 * x * (1 - x);
        doubles &= x >= 0 && x <= 1 && near(x, std::sin(angle) * std::sin(angle), 1e-9 * std::ldexp(1.0, i));
    }
    checks.report("x → 4x(1 − x) doubles the angle in x = sin²(angle), and x stays between 0 and 1", doubles);
    double one = 0.3, other = 0.3 + 1e-16 * 2;
    int apart = 0;
    for (int i = 1; i <= 100 && apart == 0; ++i) {
        one = 4 * one * (1 - one);
        other = 4 * other * (1 - other);
        apart = std::abs(one - other) > 0.1 ? i : 0;
    }
    checks.report("two starts 2e-16 apart are far apart after about 53 steps",
                  apart >= 45 && apart <= 65 && near(std::log2(1e16), 53, 0.2), f("step {}", apart));

    const int steps = 2000;
    TinyRnn a(NIGHT_SHIFT, 32, 0), again(NIGHT_SHIFT, 32, 0), b(NIGHT_SHIFT, 32, 0);
    b.w[static_cast<std::size_t>(32 * a.V)] += std::ldexp(1.0, -52);
    std::vector<double> loss_a, loss_b, distance;
    bool repeatable = true;
    for (int s = 0; s < steps; ++s) {
        loss_a.push_back(a.step());
        loss_b.push_back(b.step());
        distance.push_back(TinyRnn::distance(a, b));
        repeatable &= again.step() == loss_a.back();
    }
    checks.report("the same start gives the same losses to the last bit (2,000 steps)", repeatable);
    checks.report("one weight 2e-16 larger: the first step agrees to 14 digits",
                  std::abs(loss_a[0] / loss_b[0] - 1) < 1e-13 && f("{:.5f}", loss_a[0]) == "83.30793",
                  f("{:.5f}", loss_a[0]));
    const double end = *std::max_element(distance.begin(), distance.end());
    TinyRnn faster(NIGHT_SHIFT, 32, 0, 25, 0.2);  // a wrong update: every weight moves twice as far
    const double loss_1 = faster.step(), loss_2 = faster.step();
    checks.report("the loss of step 1 can't show a wrong update of the weights, the loss of step 2 does",
                  loss_1 == loss_a[0] && std::abs(loss_2 / loss_a[1] - 1) > 1e-3,
                  f("{:.4f} instead of {:.4f}", loss_2, loss_a[1]));
    checks.report("later the weights differ by more than 0.05", end > 0.05,
                  f("{:.0e} after step 1, at most {:.2f}", distance[0], end));
    const auto learned = [](const std::vector<double>& l) {
        return average(std::vector<double>(l.end() - 500, l.end())) / 25;
    };
    std::vector<double> others;
    double nearest = 1e300;
    for (u64 seed = 1; seed <= 6; ++seed) {
        TinyRnn net(NIGHT_SHIFT, 32, seed);
        std::vector<double> l;
        for (int s = 0; s < steps; ++s) l.push_back(net.step());
        others.push_back(learned(l));
        nearest = std::min(nearest, TinyRnn::distance(a, net));
    }
    checks.report("still relatives: runs from other random weights are much farther away (3.5 or more)",
                  nearest > 2.5 && nearest > 3 * end, f("{:.1f} against {:.2f}", nearest, end));
    const auto [lo, hi] = std::minmax_element(others.begin(), others.end());
    checks.report("both runs learned as well as runs from other weights",
                  learned(loss_a) > *lo * 0.7 && learned(loss_a) < *hi * 1.3 && learned(loss_b) > *lo * 0.7 &&
                      learned(loss_b) < *hi * 1.3,
                  f("{:.3f} and {:.3f}, others {:.3f} to {:.3f}", learned(loss_a), learned(loss_b), *lo, *hi));
    TinyRnn small_a(NIGHT_SHIFT, 8, 0), small_b(NIGHT_SHIFT, 8, 0);
    small_b.w[static_cast<std::size_t>(8 * small_a.V)] += std::ldexp(1.0, -52);
    double farthest = 0;
    for (int s = 0; s < steps; ++s) {
        small_a.step();
        small_b.step();
        farthest = worse(farthest, TinyRnn::distance(small_a, small_b));
    }
    checks.report("with 8 memory cells the two runs stay together (closer than 1e-11 on our machine)", farthest < 1e-8,
                  f("{:.0e}", farthest));
    checks.report("a million roundings explain about 1e-10", near(1e6 * std::ldexp(1.0, -53), 1e-10, 2e-11));
    LineFit p(0), q(0);
    q.slope += 2e-16;
    for (int s = 0; s < 200; ++s) {
        p.step();
        q.step();
    }
    checks.report("a line fit with one valley: the same difference disappears", std::abs(p.slope - q.slope) < 1e-15);

    const double chopped = std::floor(0.1 * std::ldexp(1.0, 23)) / std::ldexp(1.0, 23);
    checks.report("Patriot: 0.1 cut off after 23 binary places is 9.5e-8 too small, 0.34 s in 100 hours",
                  near(0.1 - chopped, 9.5e-8, 1e-9) && near((0.1 - chopped) * 100 * 3600 * 10, 0.34, 5e-3) &&
                      (0.1 - chopped) * 100 * 3600 * 10 * 1676 > 500);
}

void overflow(Checks& checks) {
    checks.section("3. Overflow, underflow and safe formulas");
    const double inf = std::numeric_limits<double>::infinity();
    checks.report(
        "6-bit format: 10 + 6 = infinity, 0.25³ = 0, half of 0.0625 is 0",
        TINY.round(10 + 6) == inf && TINY.round(TINY.round(0.25 * 0.25) * 0.25) == 0 && TINY.round(0.03125) == 0);
    checks.report("if the code 111 were a normal one, the format would go up to 28",
                  (2 - TINY.epsilon()) * std::ldexp(1.0, 7 - TINY.bias()) == 28);
    checks.report("double: 5e-324 to 1.8e308; e^x overflows above 709.8",
                  close(std::numeric_limits<double>::denorm_min(), 5e-324, 0.05) && std::isfinite(std::exp(709.78)) &&
                      std::isinf(std::exp(709.8)));
    const ArrD z = ArrD::of({1000, 1001, 1002});
    const ArrD e = exp(z), unsafe = e / sum(e);
    checks.report("the naive softmax of 1000, 1001, 1002 is NaN", std::isnan(unsafe[0]) && std::isnan(unsafe[2]));
    const ArrD s = exp(z - max(z)), safe = s / sum(s);
    checks.report("after subtracting 1002: 0.135, 0.368, 1, sum 1.503; shares 0.090, 0.245, 0.665",
                  near(s[0], 0.135, 5e-4) && near(s[1], 0.368, 5e-4) && near(sum(s), 1.503, 5e-4) &&
                      near(safe[0], 0.090, 5e-4) && near(safe[1], 0.245, 5e-4) && near(safe[2], 0.665, 5e-4) &&
                      allclose(safe, softmax(z)));
    Generator rng(2);
    bool safe_always = true;
    for (int i = 0; i < 20000; ++i) {
        ArrD w({8});
        for (double& v : w) v = rng.normal(0, 1000);
        const ArrD t = exp(w - max(w));
        safe_always &= max(t) == 1 && sum(t) >= 1 && std::isfinite(sum(t));
        const double m = max(w);
        safe_always &= near(m + std::log(sum(exp(w - m))), std::log(fsum(exp(w - m))) + m, 1e-9);
    }
    checks.report("for any scores: largest exponential 1, sum at least 1, nothing overflows", safe_always);
    const ArrD far = ArrD::of({0, 800}), share = softmax(far);
    checks.report("the loss of a class with a tiny share: -ln(share) is inf, the safe form gives 800",
                  std::isinf(-std::log(share[0])) && near(800 + std::log(sum(exp(far - 800.0))) - far[0], 800));
    checks.report("0.05^400 is 0 in a double, its logarithm is -1198.3; 10^-520",
                  std::pow(0.05, 400) == 0 && near(400 * std::log(0.05), -1198.3, 0.05) &&
                      near(400 * std::log10(0.05), -520.4, 0.05));
    checks.report("your turn: the text with -1150 is e^48.3 = 10^21 times more probable",
                  near(1198.3 - 1150, 48.3, 0.01) && close(std::exp(48.3), 1e21, 0.1));
    const BigInt ways = choose_exact(3000, 300);
    const double logarithm = std::lgamma(3001) - std::lgamma(301) - std::lgamma(2701);
    checks.report("choosing 300 of 3,000: 422 digits, logarithm 971.5",
                  ways.str().size() == 422 && near(logarithm, 971.5, 0.05) &&
                      near(std::log(Fraction(ways, BigInt(1).shifted_left(1000)).value()) + 1000 * std::log(2.0),
                           logarithm, 1e-6) &&
                      std::isinf(choose(3000, 300)));
    BigInt factorial = 1;
    for (int i = 2; i <= 1000; ++i) factorial = factorial * BigInt(i);
    checks.report(
        "1000! has 2,568 digits; 170! fits into a double, 171! does not",
        factorial.str().size() == 2568 && std::isfinite(std::tgamma(171.0)) && std::isinf(std::tgamma(172.0)));
    bool servers = true;
    double block = 1;  // the share of refused requests with 0, 1, 2, ... servers, for a load of 950 (Erlang B)
    for (int c = 1; c <= 1000; ++c) {
        block = 950 * block / (c + 950 * block);
        servers &= block > 0 && block < 1;
    }
    double direct = 0, small = 1;
    for (int c = 1; c <= 20; ++c) small = 15 * small / (c + 15 * small);
    for (int c = 0; c <= 20; ++c) direct += std::pow(15, c) / std::tgamma(c + 1.0);
    checks.report(
        "one server at a time: all numbers between 0 and 1, and the same value as the formula with factorials",
        servers && close(small, std::pow(15, 20) / std::tgamma(21.0) / direct, 1e-12),
        f("20 servers, load 15: {:.4f}", small));
    const double zero = std::abs(std::sin(0.0)),
                 minus = -1;  // not constants, so that the compiler calculates them at run time
    checks.report("0/0, inf - inf, 0 * inf, inf / inf, sqrt(-1), ln(-1) are NaN",
                  std::isnan(zero / zero) && std::isnan(inf - inf) && std::isnan(zero * inf) && std::isnan(inf / inf) &&
                      std::isnan(std::sqrt(minus)) && std::isnan(std::log(minus)));
    checks.report("1/0 is inf, ln 0 is -inf", std::isinf(1 / zero) && std::log(zero) == -inf);
    const double nan = zero / zero;
    checks.report("NaN spreads, and <, >, == with it are false",
                  std::isnan(nan + 1) && std::isnan(1 - nan) && std::isnan(nan * 0) && std::isnan(nan / 2) &&
                      !(nan > 100) && !(nan < 100) && !(nan == nan) && nan != nan);
    checks.report("log1p and expm1 for 1e-17: 1 + 1e-17 is stored as 1", 1 + 1e-17 == 1 && std::log(1 + 1e-17) == 0 &&
                                                                             close(std::log1p(1e-17), 1e-17, 1e-12) &&
                                                                             close(std::expm1(1e-17), 1e-17, 1e-12));
    checks.report("1 - (1 - p)^n for p = 1e-17, n = 1e10: 0 without the trick, 1e-7 with it",
                  1 - std::pow(1 - 1e-17, 1e10) == 0 && close(-std::expm1(1e10 * std::log1p(-1e-17)), 1e-7, 1e-3));
    checks.report(
        "fp16: 1e-8 is 0, 70,000 is infinity, 65,519 is not, 65,520 is",
        FP16.round(1e-8) == 0 && FP16.round(70000) == inf && FP16.round(65519) == 65504 && FP16.round(65520) == inf);
    const ArrD masked = softmax(ArrD::of({-inf, -inf}));
    checks.report("a softmax row in which everything is masked is NaN; -1e9 works because e^-1e9 is 0",
                  std::isnan(masked[0]) && std::exp(-1e9) == 0);
}

void quantisation(Checks& checks) {
    checks.section("4. Few bits: quantisation");
    const std::vector<double> w = {0.31, -0.87, 0.02, 1.00};
    const EvenGrid g = EvenGrid::for_values(w, 127);
    const std::vector<int> bytes = {39, -110, 3, 127};
    const std::vector<double> back = {0.3071, -0.8661, 0.0236, 1.0}, error = {0.0029, 0.0039, 0.0036, 0},
                              relative = {0.009, 0.004, 0.18, 0};
    bool table = near(g.step, 0.00787, 5e-6);
    for (std::size_t i = 0; i < 4; ++i) {
        const double r = g.round(w[i]);
        table &= g.code(w[i]) == bytes[i] && near(r, back[i], 5e-5) && near(std::abs(r - w[i]), error[i], 5e-5) &&
                 near(std::abs(r - w[i]) / std::abs(w[i]), relative[i], 0.0055);
    }
    checks.report("the four weights: bytes 39, -110, 3, 127, their errors and relative errors",
                  table && near(0.31 / g.step, 39.37, 5e-3) && near(-0.87 / g.step, -110.49, 5e-3) &&
                      near(0.02 / g.step, 2.54, 5e-3));
    checks.report("with 4 bits: 7 steps, 18 times larger, and 0.02 becomes 0",
                  EvenGrid::for_values(w, 7).code(0.02) == 0 && near(127 / 7.0, 18, 0.2));
    Generator rng(3);
    bool half = true;
    double squares = 0;
    const int n = 400000;
    std::vector<double> many;
    for (int i = 0; i < n; ++i) many.push_back(rng.uniform(-1, 1));
    many[0] = 1;
    const EvenGrid fine = EvenGrid::for_values(many, 127);
    for (const double v : many) {
        const double d = fine.round(v) - v;
        half &= std::abs(d) <= fine.step / 2 * (1 + 1e-12);
        squares += d * d / n;
    }
    checks.report(
        "no error is larger than half a step; the typical one is step/√12 = 0.29 steps",
        half && close(std::sqrt(squares), fine.step / std::sqrt(12.0), 0.01) && near(1 / std::sqrt(12.0), 0.29, 2e-3),
        f("{:.3f} steps", std::sqrt(squares) / fine.step));
    checks.report(
        "half a step is 1/254 = 0.39% of the largest weight, bf16: 2^-8 = 0.39%; 39% for a weight 100 times smaller",
        near(100 / 254.0, 0.39, 5e-3) && near(100 * std::ldexp(1.0, -8), 0.39, 5e-3) &&
            near(100 / 254.0 * 100, 39, 0.5));
    checks.report("limits: float 0.000006%, fp16 0.05%, 4 bits 7% (1/14) of the largest weight",
                  near(100 * std::ldexp(1.0, -24), 6e-6, 1e-7) && near(100 * std::ldexp(1.0, -11), 0.05, 2e-3) &&
                      near(100 / 14.0, 7, 0.15));
    checks.report("7 billion weights: 28, 14, 7 and 3.5 GB; 70 billion: 70 and 35 GB",
                  near(7 * 4, 28) && near(7 * 2, 14) && near(7 * 0.5, 3.5) && near(70 * 0.5, 35));
    double weight = 1;
    for (int i = 0; i < 10000; ++i) weight = BF16.round(weight + 1e-4);
    std::vector<double> ends;
    for (int run = 0; run < 1000; ++run) {
        double v = 1;
        for (int i = 0; i < 10000; ++i) {
            const double x = v + 1e-4, gap = BF16.gap(x), lower = std::floor(x / gap) * gap;
            v = rng.random() < (x - lower) / gap ? lower + gap : lower;
        }
        ends.push_back(v);
    }
    checks.report("bf16: 10,000 updates of 0.0001 leave 1 at 1; with stochastic rounding the average is 2.00",
                  weight == 1 && near(BF16.gap(1), 0.0078, 5e-5) && near(average(ends), 2, 0.01),
                  f("{:.3f}", average(ends)));
    double spread = 0;
    for (const double v : ends) spread += (v - 2) * (v - 2) / static_cast<double>(ends.size());
    checks.report("a single weight ends about 0.09 above or below 2", near(std::sqrt(spread), 0.09, 0.01),
                  f("{:.3f}", std::sqrt(spread)));
    checks.report("maps: 1.1 billion × 672 bytes = 740 GB, × 3 bytes = 3.3 GB; 64 codes for 1,024 numbers",
                  near(1.1 * 672, 740, 1) && near(1.1 * 3, 3.3) && 1024 / 64 == 16);
    const EvenGrid layer = EvenGrid::for_values({-0.6, 0.4}, 127);
    checks.report("your turn: step 0.0047, largest error 0.0024, and 0.001 becomes 0",
                  near(layer.step, 0.0047, 5e-5) && near(layer.step / 2, 0.0024, 5e-5) &&
                      near(0.001 / layer.step, 0.21, 5e-3) && layer.code(0.001) == 0);
}

void search(Checks& checks) {
    checks.section("5. Solving equations by search");
    const auto too_many = [](double T) { return objects_cached(T) - 2; };
    checks.report("the table: 2.13, 1.42, 1.83, 1.99, 2.06 objects, 2.71 at T = 2",
                  near(objects_cached(1), 2.13, 5e-3) && near(objects_cached(0.5), 1.42, 5e-3) &&
                      near(objects_cached(0.75), 1.83, 5e-3) && near(objects_cached(0.875), 1.99, 5e-3) &&
                      near(objects_cached(0.9375), 2.06, 5e-3) && near(objects_cached(2), 2.71, 5e-3));
    const double root = std::log(1 + std::sqrt(2.0));
    const auto [lo, hi] = bisect(too_many, 0, 2);
    checks.report("halving finds T = 0.881374 = ln(1 + √2), up to neighbouring doubles",
                  near(lo, root, 1e-15) && near(root, 0.881374, 5e-7) && std::nextafter(lo, 1e9) == hi);
    checks.report(
        "after 10 steps the interval is 0.002 wide, after 20 steps 2e-6",
        near(2 * std::ldexp(1.0, -10), 0.002, 1e-4) && near(2 * std::ldexp(1.0, -20), 2e-6, 1e-7) &&
            near(bisect(too_many, 0, 2, 10).second - bisect(too_many, 0, 2, 10).first, 2 * std::ldexp(1.0, -10)));
    checks.report("about 54 halvings until the ends are neighbours", near(std::log2(2 / (hi - lo)), 54, 0.6));
    const double y = std::exp(-root);
    checks.report("with y = e^-T the equation is y² + 2y - 1 = 0",
                  near(y * y + 2 * y - 1, 0, 1e-15) && near((1 - y * y) + 2 * (1 - y), 2));
    // A real cache with two places holds the last requested object and the one before it that was different.
    const std::vector<double> asked = {0.5, 0.25, 0.25};
    std::vector<double> held = asked;
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j)
            if (j != i)
                held[i] += asked[j] * asked[i] / (1 - asked[j]);  // j was the last one, i the last different one
    checks.report("the first object is in the cache for 82.8% of the time, in a real cache 83.3%",
                  near(1 - std::exp(-2 * root), 0.828, 5e-4) && near(held[0], 0.833, 5e-4) &&
                      near(held[0] + held[1] + held[2], 2));
    Random requests(5);
    std::size_t last = 0, before = 1;
    int hits = 0, asked_for_first = 0;
    for (int i = 0; i < 400000; ++i) {
        const double u = requests.random();
        const std::size_t object = u < 0.5 ? 0 : u < 0.75 ? 1 : 2;
        if (object == 0) {
            ++asked_for_first;
            hits += object == last || object == before;
        }
        if (object != last) {
            before = last;
            last = object;
        }
    }
    checks.report("the same in a simulated cache with 400,000 requests",
                  near(hits / static_cast<double>(asked_for_first), held[0], 0.005),
                  f("{:.1%}", hits / static_cast<double>(asked_for_first)));
    // Check the equation with a simulation: which objects were requested in the last T seconds?
    Random rng(4);
    double present = 0;
    const int moments = 200000;
    for (int i = 0; i < moments; ++i)
        for (const double rate : {2.0, 1.0, 1.0})
            present += rng.expovariate(rate) < root;  // the time back to the last request is exponential
    checks.report("simulated: about 2 of the 3 objects were requested in the last 0.88 s",
                  near(present / moments, 2, 0.02), f("{:.3f}", present / moments));

    std::vector<double> guesses;
    double x = 1;
    for (int i = 0; i < 6; ++i) guesses.push_back(x = (x + 2 / x) / 2);
    checks.report("Newton for x² = 2: 1.5, 1.41667, 1.4142157, 1.4142135623747",
                  guesses[0] == 1.5 && near(guesses[1], 1.41667, 5e-6) && near(guesses[2], 1.4142157, 5e-8) &&
                      near(guesses[3], 1.4142135623747, 5e-14) &&
                      f("{:.12f}", guesses[3]).substr(0, 12) == f("{:.12f}", std::sqrt(2.0)).substr(0, 12));
    checks.report(
        "newton() with f and its slope gives the same",
        near(newton([](double v) { return v * v - 2; }, [](double v) { return 2 * v; }, 1, 4), guesses[3], 1e-15) &&
            near(newton(too_many, objects_slope, 1, 6), root, 1e-15));
    bool squared = true;
    for (int i = 0; i < 100000; ++i) {
        const double a = rng.uniform(0.1, 100), r = std::sqrt(a), start = r * rng.uniform(0.3, 3),
                     next = (start + a / start) / 2;
        squared &= near(next - r, (start - r) * (start - r) / (2 * start), 1e-9 * (1 + r));
    }
    checks.report("the error of Newton's root is squared and divided by 2x (100,000 starts)", squared);
    checks.report("an error of 0.01 becomes 0.00004, then 4e-10",
                  near(1e-4 / (2 * (std::sqrt(2.0) + 0.01)), 0.00004, 5e-6) &&
                      near(std::pow(1e-4 / (2 * (std::sqrt(2.0) + 0.01)), 2) / (2 * std::sqrt(2.0)), 4e-10, 1e-10));
    double flat = 1;
    for (int i = 0; i < 10; ++i) flat -= flat * flat / (2 * flat);
    checks.report("x² = 0 has the slope 0 at its root: there Newton only halves the error",
                  near(flat, std::ldexp(1.0, -10), 1e-15));
    checks.report("Newton on the slope of a parabola lands at its lowest point in one step",
                  near(newton([](double w) { return 6 * (w - 1.5); }, [](double) { return 6.0; }, 20, 1), 1.5, 1e-14));
    const double cube =
        bisect([](double v) { return ((v - 3) * v + 3) * v - 1; }, 0, 2.7).first;  // (v - 1)^3, multiplied out
    checks.report(
        "rounding errors in f limit the answer: (x - 1)^3 = 0, multiplied out, is right only to about 5 digits",
        std::abs(cube - 1) > 1e-9 && std::abs(cube - 1) < 1e-4, f("{:.10f}", cube));
    double jump = 0;
    std::string path = "0";
    for (int i = 0; i < 3; ++i) {
        jump -= (jump * jump * jump - 2 * jump + 2) / (3 * jump * jump - 2);
        path += f(" {:g}", jump);
    }
    checks.report("Newton for x³ − 2x + 2 from 0 goes 0, 1, 0, 1", path == "0 1 0 1", path);
    const auto pole = bisect([](double v) { return 1 / v; }, -1, 2);
    checks.report("halving 1/x finds the jump at 0, not a solution",
                  near(pole.first, 0, 1e-15) && near(pole.second, 0, 1e-15));
    checks.report(
        "your turn: 10 halvings (2^10 = 1024); Newton for √5 from 2: 2.25, root 2.236",
        std::ldexp(1.0, 10) == 1024 && 1024 > 1000 && near((2 + 2.5) / 2, 2.25) && near(std::sqrt(5.0), 2.236, 5e-4));
}

void practice(Checks& checks) {
    checks.section("6. Mixed practice and interview check");
    checks.report("1: 2,049 becomes 2,048 in fp16", FP16.round(2049) == 2048 && FP16.gap(2049) == 2);
    checks.report("2: step 0.00394, largest error 0.00197, 0.1 → 25 → 0.0984",
                  near(0.5 / 127, 0.00394, 5e-6) && near(0.25 / 127, 0.00197, 5e-6) &&
                      near(0.1 / (0.5 / 127), 25.4, 0.01) && near(25 * 0.5 / 127, 0.0984, 5e-5));
    const double price = 19.99;
    checks.report("3: 19.99 * 100 = 1998.9999999999998, cut off to 1998",
                  f("{}", price * 100) == "1998.9999999999998" && static_cast<int>(price * 100) == 1998 &&
                      Fraction::of(price) < Fraction(1999) / Fraction(100));
    checks.report("4: 1.8e15 is below 2^53 = 9e15; 14 digits: multiples of 100",
                  1.8e15 < std::ldexp(1.0, 53) && near(std::ldexp(1.0, 53), 9e15, 1e13) &&
                      f("{:.13e}", 1800000000000049.0) == "1.8000000000000e+15");
    checks.report("5: 10 billion files, 1e-17 per year: 1e-7",
                  close(-std::expm1(1e10 * std::log1p(-1e-17)), 1e-7, 1e-6));
    checks.report("6: ln(e^5 + e^3) = 5.127",
                  near(std::log(std::exp(5.0) + std::exp(3.0)), 5.127, 5e-4) && near(1 + std::exp(-2.0), 1.135, 5e-4));
    double lo = 1, hi = 2;
    int halvings = 0;
    while (true) {
        const double m = (lo + hi) / 2;
        if (m == lo || m == hi) break;
        (m * m < 2 ? lo : hi) = m;
        ++halvings;
    }
    checks.report("7: after 52 halvings from 1 to 2 the ends are 2.2e-16 apart",
                  halvings == 52 && near(hi - lo, 2.2e-16, 1e-17));
    checks.report("9: 6.5 + 0.81 = 7.3 GB, 4.5 bits per weight",
                  near(13 * 0.5, 6.5) && near(13.0 / 32 * 2, 0.81, 5e-3) && near(6.5 + 13.0 / 16, 7.3, 0.02) &&
                      near(4 + 16 / 32.0, 4.5));
    checks.report("fp16: from 65,520 on infinity, below about 3e-8 zero",
                  FP16.round(65519.9) == 65504 && FP16.round(65520) == std::numeric_limits<double>::infinity() &&
                      FP16.round(2.9e-8) == 0 && FP16.round(3.1e-8) > 0);
    checks.report("above 2^54 only every fourth whole number exists", FP64.gap(std::ldexp(1.0, 54)) == 4);
}

}  // namespace

int main() {
    Checks checks("Numbers in a computer");
    floating_point(checks);
    growing_errors(checks);
    overflow(checks);
    quantisation(checks);
    search(checks);
    practice(checks);
    return checks.finish();
}
