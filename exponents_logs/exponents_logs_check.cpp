/// Checks every formula and every number of exponents_logs/README.md: by hand, by listing all cases,
/// or by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <numbers>

#include "common/check.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"

using namespace lab;

namespace {

constexpr double E = std::numbers::e;
using Vec = std::vector<double>;

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// The same to a relative precision, for very large and very small numbers.
bool close(double a, double b, double relative = 1e-9) {
    return std::abs(a - b) <= relative * std::max(std::abs(a), std::abs(b));
}

/// How many times must I multiply by b, starting at 1, until I reach at least x?
int steps_up(double b, double x) {
    int n = 0;
    for (double v = 1; v < x; v *= b) ++n;
    return n;
}

/// How many times can n things be halved (the larger half is kept) until one is left?
int halvings(long long n) {
    int k = 0;
    for (; n > 1; n = (n + 1) / 2) ++k;
    return k;
}

double logsumexp(const Vec& z) {
    const double m = *std::max_element(z.begin(), z.end());
    double s = 0;
    for (const double v : z) s += std::exp(v - m);
    return m + std::log(s);
}
/// The formula as written: exponentials first, then divide. It overflows for large scores.
Vec naive_softmax(const Vec& z) {
    double s = 0;
    for (const double v : z) s += std::exp(v);
    Vec p;
    for (const double v : z) p.push_back(std::exp(v) / s);
    return p;
}
Vec softmax(Vec z, double T = 1) {
    for (double& v : z) v /= T;
    const double all = logsumexp(z);
    for (double& v : z) v = std::exp(v - all);
    return z;
}
bool same(const Vec& a, const Vec& b, double tolerance = 1e-12) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!near(a[i], b[i], tolerance)) return false;
    return true;
}

double slope(const std::function<double(double)>& fn, double x) { return (fn(x + 1e-5) - fn(x - 1e-5)) / 2e-5; }
/// Slope between two points on log-log axes.
double log_slope(double x1, double y1, double x2, double y2) { return std::log10(y2 / y1) / std::log10(x2 / x1); }

/// Every layer calls the next one and tries again when the call fails; the last layer always fails.
int calls_to_the_database(int layers, int tries) {
    if (layers == 0) return 1;
    int calls = 0;
    for (int i = 0; i < tries; ++i) calls += calls_to_the_database(layers - 1, tries);
    return calls;
}

}  // namespace

int main() {
    Checks checks("Exponents and logarithms");
    Generator rng(0);

    checks.section("1. Exponents");
    checks.report("counting factors: 2³·2² = 32, 2⁵/2² = 8, (2³)² = 64",
                  8 * 4 == 32 && 32 / 4 == 8 && 8 * 8 == 64 && near(std::pow(2, 5), 32) && near(std::pow(2, 6), 64));
    bool stairs = true;
    for (int k = 3; k > -3; --k) stairs &= near(std::exp2(k) / 2, std::exp2(k - 1));
    checks.report("every step down divides by 2: 1, 1/2, 1/4, 1/8",
                  stairs && near(std::exp2(0), 1) && near(std::exp2(-3), 1.0 / 8));
    checks.report("half a step: √2 = 1.41, and 1.41² is about 2",
                  near(std::sqrt(2), 1.41, 5e-3) && near(1.41 * 1.41, 2, 0.02) && near(std::pow(2, 0.5), std::sqrt(2)));
    checks.report("100^0.8 = 10 · 3.98 = 39.8 and 100^−0.8 = 0.025", near(std::pow(10, 0.6), 3.98, 5e-3) &&
                                                                         near(std::pow(100, 0.8), 39.8, 0.05) &&
                                                                         near(std::pow(100, -0.8), 0.025, 5e-4));
    checks.report("rank 2 gets 57% and rank 10 gets 16% of the requests of rank 1",
                  near(std::pow(2, -0.8), 0.57, 5e-3) && near(std::pow(10, -0.8), 0.16, 5e-3));
    bool rules = true;
    for (int i = 0; i < 20000; ++i) {
        const double a = rng.uniform(0.1, 20), b = rng.uniform(0.1, 20), m = rng.uniform(-6, 6), n = rng.uniform(-6, 6);
        rules &= close(std::pow(a, m) * std::pow(a, n), std::pow(a, m + n)) &&
                 close(std::pow(a, m) / std::pow(a, n), std::pow(a, m - n));
        rules &= close(std::pow(std::pow(a, m), n), std::pow(a, m * n)) &&
                 close(std::pow(a * b, n), std::pow(a, n) * std::pow(b, n)) &&
                 close(std::pow(a, -n), 1 / std::pow(a, n));
    }
    checks.report("the rules hold for 20,000 random bases and exponents, whole or not", rules);
    checks.report("sixths: 2^(1/2) · 2^(1/3) = 2^(5/6), and ∛8 = 2",
                  near(std::sqrt(2) * std::cbrt(2), std::pow(2, 5.0 / 6)) &&
                      near(std::pow(2, 1.0 / 6) * std::pow(2, 2.0 / 6), std::sqrt(2)) && near(std::cbrt(8), 2));
    checks.report("the table of powers of two", (1 << 4) == 16 && (1 << 7) == 128 && (1 << 8) == 256 &&
                                                    (1 << 10) == 1024 && (1 << 16) == 65536 && (1 << 17) == 131072 &&
                                                    128 * 1024 == 131072 && near(std::exp2(32) / 1e9, 4.3, 0.05) &&
                                                    near(std::exp2(64) / 1e19, 1.8, 0.05));
    checks.report("a 4-bit counter stops at 15", (1 << 4) - 1 == 15);
    checks.report("2⁶⁴ ≈ 16·10¹⁸, and the exact value is 15% larger",
                  near(std::exp2(64) / 16e18, 1.15, 5e-3) && near(std::pow(1.024, 6), 1.15, 5e-3));
    checks.report("16⁶⁴ = 2²⁵⁶, and 62⁷ is between 2⁴¹ and 2⁴²", std::pow(16, 64) == std::exp2(256) &&
                                                                     std::pow(62, 7) < std::exp2(42) &&
                                                                     std::pow(62, 7) > std::exp2(41));
    int off_two = 0, off_other = 0;
    for (int i = 0; i < 100000; ++i) {
        const float g = static_cast<float>(rng.standard_normal() * 1e-3);
        off_two += (g * 65536.0f) / 65536.0f != g;
        off_other += (g * 60000.0f) / 60000.0f != g;
    }
    checks.report("times 2¹⁶ and back is exact for 100,000 numbers; times 60,000 and back is not",
                  off_two == 0 && off_other > 0, f("{} and {} changed", off_two, off_other));
    checks.report("a sum has no such rule: 2³ + 2² = 12", 8 + 4 == 12);
    checks.report("upload: 0.98^(1/3) = 0.9933, squared 0.9866, so 1.3% fail",
                  near(std::cbrt(0.98), 0.9933, 5e-5) && near(std::pow(0.98, 2.0 / 3), 0.9866, 5e-5) &&
                      near(1 - std::pow(0.98, 40.0 / 60), 0.013, 5e-4));
    int broken = 0;
    for (int i = 0; i < 400000; ++i) {
        bool alive = true;
        for (int second = 0; second < 40 && alive; ++second) alive = rng.random() < std::pow(0.98, 1.0 / 60);
        broken += !alive;
    }
    checks.report("400,000 simulated uploads of 40 s with the same risk in every second agree",
                  near(broken / 400000.0, 0.0134, 6e-4), f("{:.2%}", broken / 400000.0));

    checks.section("2. Exponential growth");
    double traffic = 100;
    Vec month = {100};
    for (int t = 1; t <= 40; ++t) month.push_back(traffic += 0.04 * traffic);
    checks.report("4% a month: 104, 108.16, and 160 after a year, not 148",
                  near(month[1], 104) && near(month[2], 108.16) && near(month[12], 160, 0.5) && 100 + 12 * 4 == 148);
    checks.report("squaring: 1.082, 1.170, 1.369, and 1.369 · 1.170 = 1.60",
                  near(std::pow(1.04, 2), 1.082, 5e-4) && near(std::pow(1.04, 4), 1.170, 5e-4) &&
                      near(std::pow(1.04, 8), 1.369, 5e-4) && near(1.369 * 1.170, 1.60, 5e-3));
    checks.report("100 times in 4 years is 3.2 a year; 10 times in 36 months is 6.6% a month",
                  near(std::pow(100, 0.25), 3.2, 0.05) && near(std::pow(10, 1.0 / 36), 1.066, 5e-4));
    const double doubling = std::log(2) / std::log(1.04);
    checks.report("month 17: 1.95, month 18: 2.03, doubling after 17.7 months, rule of 70: 17.5",
                  near(month[17] / 100, 1.95, 5e-3) && near(month[18] / 100, 2.03, 5e-3) &&
                      near(doubling, 17.7, 0.05) && near(70.0 / 4, 17.5));
    checks.report(
        "the second doubling takes as long as the first",
        near(100 * std::pow(1.04, doubling), 200, 1e-9) && near(100 * std::pow(1.04, 2 * doubling), 400, 1e-9));
    bool bernoulli = true;
    for (double r = -1; r <= 3; r += 0.01)
        for (int t = 1; t <= 60; ++t) bernoulli &= std::pow(1 + r, t) >= 1 + r * t - 1e-9;
    checks.report("Bernoulli: (1 + r)^t ≥ 1 + r·t for r from −1 to 3 and t up to 60", bernoulli);
    checks.report("five layers with three tries: 243 calls; 200³ = 8 million",
                  calls_to_the_database(5, 3) == 243 && 200 * 200 * 200 == 8000000);
    double waited = 0;
    for (int n = 0; n < 10; ++n) waited += std::exp2(n);
    checks.report("ten doubling waits: 1,023 s = 17 minutes; the 20th wait would be 6 days",
                  near(waited, 1023) && near(waited / 60, 17, 0.5) && near(std::exp2(19) / 86400, 6, 0.1));
    checks.report("0.1% a day doubles in 1.9 years", near(std::log(2) / std::log(1.001) / 365, 1.9, 0.05));
    checks.report("9⁹ = 387,420,489, and 9 to that power has 370 million digits",
                  near(std::pow(9, 9), 387420489) && near((387420489 * std::log10(9.0) + 1) / 1e6, 370, 0.5));
    checks.report("10 TB, five years of 60%: 105 TB, not 40 TB",
                  near(1.6 * 1.6, 2.56) && near(2.56 * 2.56, 6.55, 5e-3) && near(std::pow(1.6, 5), 10.5, 0.05) &&
                      near(10 * (1 + 5 * 0.6), 40));

    checks.section("3. Logarithms");
    checks.report("a billion rows: 5 million pages, 3 steps of 200, 4 pages read",
                  1000000000 / 200 == 5000000 && steps_up(200, 5e6) == 3 && 200 * 200 < 5000000);
    checks.report("a trillion rows: 5 billion pages, 1.6 billion are not enough, 320 billion are, 6 pages read",
                  near(std::pow(200, 4), 1.6e9) && near(std::pow(200, 5), 320e9) && steps_up(200, 5e9) == 5);
    checks.report("the table: 3, 10, 6, −3, 3.32 (0.32 of a step is a factor of 1.25), 0",
                  steps_up(2, 8) == 3 && halvings(1024) == 10 && near(std::log10(1e6), 6) &&
                      near(std::log10(0.001), -3) && near(std::log2(10), 3.32, 5e-3) &&
                      near(std::exp2(0.32), 1.25, 5e-3) && 8 * 1.25 == 10 && std::log(1.0) == 0);
    bool whole = true;
    for (long long n = 1; n <= 100000; ++n)
        whole &= halvings(n) == static_cast<int>(std::ceil(std::log2(static_cast<double>(n)) - 1e-12));
    checks.report("halvings until one is left = log₂ n rounded up, for every n up to 100,000", whole);
    checks.report("4,998 brands: 13 bits; 1,000 entries: 10 hashes; 10 billion: 34",
                  steps_up(2, 4998) == 13 && (1 << 12) == 4096 && (1 << 13) == 8192 && halvings(1000) == 10 &&
                      halvings(10000000000LL) == 34);
    checks.report("log₂₀₀ 5,000,000 = 15.42 / 5.30 = 2.91", near(std::log(5e6), 15.42, 5e-3) &&
                                                                near(std::log(200), 5.30, 5e-3) &&
                                                                near(std::log(5e6) / std::log(200), 2.91, 5e-3));
    checks.report("in doublings: 22.25 / 7.64 = 2.91", near(std::log2(5e6), 22.25, 5e-3) &&
                                                           near(std::log2(200), 7.64, 5e-3) &&
                                                           near(22.25 / 7.64, 2.91, 5e-3));
    bool change = true, undo = true;
    for (int i = 0; i < 20000; ++i) {
        const double b = rng.uniform(1.01, 300), x = std::exp(rng.uniform(-20, 20)), y = std::log(x) / std::log(b);
        change &= near(y, std::log2(x) / std::log2(b), 1e-9 * std::max(1.0, std::abs(y))) &&
                  near(y, std::log10(x) / std::log10(b), 1e-9 * std::max(1.0, std::abs(y)));
        undo &= close(std::pow(b, y), x);
    }
    for (const double b : {0.2, 0.5, 0.99})
        undo &= close(std::pow(b, std::log(0.03) / std::log(b)), 0.03) && std::pow(b, 2.5) < std::pow(b, 2.4);
    checks.report(
        "change of base through ln, log₂ and log₁₀ agrees, and b^(log_b x) = x (20,000 random pairs, and bases below "
        "1)",
        change && undo);
    checks.report("three rulers for a million: 19.93, 13.82, 6; ten is 3.32 doublings",
                  near(std::log2(1e6), 19.93, 5e-3) && near(std::log(1e6), 13.82, 5e-3) && near(std::log10(1e6), 6));
    checks.report("8 binary digits are 2.4 decimal digits", near(8 / std::log2(10), 2.4, 0.05));
    checks.report("1.04^t = 2: 0.693 / 0.0392 = 17.7; 0.99^n = 0.5: n = 69",
                  near(std::log(2), 0.693, 5e-4) && near(std::log(1.04), 0.0392, 5e-5) &&
                      near(std::log(0.5) / std::log(0.99), 69, 0.5) && near(1 - std::pow(0.99, 69), 0.5, 2e-3));
    checks.report("nines: 0.001 is 3, and level 8 is a chance of 10⁻⁸",
                  near(-std::log10(1 - 0.999), 3) && near(-std::log10(1e-8), 8));
    checks.report(
        "ln ln 10⁹ = ln 20.7 = 3.0, and it stays below 4 up to 10²³",
        near(std::log(1e9), 20.7, 0.05) && near(std::log(std::log(1e9)), 3.0, 0.05) && std::log(std::log(1e23)) < 4);
    checks.report("std::log(1024) is 6.93", near(std::log(1024.0), 6.93, 5e-3) && near(std::log2(1024.0), 10));
    double arrived = 0, window = 14600;
    int rounds = 0;
    for (; arrived < 1e6; window *= 2) {
        arrived += window;
        ++rounds;
    }
    checks.report("TCP: 68.5 portions need 7 round trips",
                  near(1e6 / 14600, 68.5, 0.05) && rounds == 7 && near(std::log2(69.5), 6.12, 5e-3));

    checks.section("4. Rules of logarithms");
    double product = 1, halved = 0;
    for (int i = 0; i < 1000; ++i) {
        product *= 0.25;
        halved += -std::log2(0.25);
    }
    checks.report("1,000 probabilities of 1/4 multiply to 0, but add up to 2,000 halvings",
                  product == 0 && near(halved, 2000));
    const double smallest = std::numeric_limits<double>::denorm_min();
    checks.report("the smallest double is about 5·10⁻³²⁴, and half of it is 0",
                  near(std::log10(smallest), std::log10(5) - 324, 0.01) && smallest / 2 == 0);
    checks.report("1 + 2 = 3 halvings; 32/4, 8² and 1/8 in doublings",
                  near(-std::log2(0.5 * 0.25), 3) && near(std::log2(32) - std::log2(4), 3) &&
                      near(2 * std::log2(8), std::log2(64)) && near(std::log2(1 / 8.0), -3));
    bool logs = true;
    for (int i = 0; i < 20000; ++i) {
        const double x = std::exp(rng.uniform(-9, 9)), y = std::exp(rng.uniform(-9, 9)), k = rng.uniform(-9, 9);
        for (double (*log)(double) :
             {static_cast<double (*)(double)>(std::log), static_cast<double (*)(double)>(std::log2),
              static_cast<double (*)(double)>(std::log10)})
            logs &= near(log(x * y), log(x) + log(y)) && near(log(x / y), log(x) - log(y)) &&
                    near(log(std::pow(x, k)), k * log(x), 1e-8) && near(log(1 / x), -log(x));
    }
    checks.report("the four rules for 20,000 random numbers and the bases e, 2 and 10", logs);
    checks.report("26 letters: 4.7 bits each, 8 of them 37.6",
                  near(std::log2(26), 4.70, 5e-3) && near(std::log2(std::pow(26, 8)), 37.6, 0.05));
    bool table = true;
    for (int i = 0; i < 2000; ++i) {
        const double C = rng.uniform(2, 1000), k = rng.uniform(1, 1e6), p = rng.random() + 1e-9,
                     q = rng.random() + 1e-9, s = rng.uniform(-9, 9), g = rng.uniform(0.5, 2), t = rng.uniform(0, 30),
                     u = rng.uniform(-5, 5);
        table &= near(-std::log(1 / C), std::log(C)) && near(std::log(10 * k), std::log(k) + 2.302585093) &&
                 near(std::log(p) - std::log(q), std::log(p / q));
        table &= near(std::log(k * std::pow(g, t)), std::log(k) + t * std::log(g)) &&
                 close(std::exp(s) / q, std::exp(s - std::log(q))) && close(k * std::exp(u), std::exp(std::log(k) + u));
    }
    checks.report("every row of the table \"What you can now read\"", table);
    const auto weights = [](int n) {
        double h = 0;
        for (int r = 1; r <= n; ++r) h += 1.0 / r;
        return h;
    };
    checks.report(
        "α = 1: ten times more cached keys add 2.30 to the weight, whatever the size",
        near(weights(10000) - weights(1000), 2.30, 5e-3) && near(weights(1000000) - weights(100000), 2.30, 5e-3));
    checks.report("twice is +0.69, half is −0.69", near(std::log(2), 0.69, 5e-3) && near(std::log(0.5), -0.69, 5e-3));
    checks.report("the log of a sum: log₂(8 + 8) = 4, not 6",
                  near(std::log2(16), 4) && near(std::log2(8) + std::log2(8), 6));
    const double letters = 8 * std::log2(26), words = 4 * std::log2(7776);
    checks.report("8 letters 37.6 bits, 4 words 51.7 bits: 14.1 bits more, 17,500 times harder",
                  near(std::log2(7776), 12.92, 5e-3) && near(words, 51.7, 0.05) && near(words - letters, 14.1, 0.05) &&
                      near(std::exp2(words - letters), 17500, 50));

    checks.section("5. The number e");
    checks.report("0.999^1000 = 0.368", near(std::pow(0.999, 1000), 0.368, 5e-4));
    double zeros = 0, zeros700 = 0;
    for (int run = 0; run < 2000; ++run) {
        std::vector<bool> bit(1000, false);
        for (int pick = 0; pick < 1000; ++pick) {
            if (pick == 700) zeros700 += static_cast<double>(std::count(bit.begin(), bit.end(), false)) / 1000 / 2000;
            bit[static_cast<std::size_t>(rng.integers(1000))] = true;
        }
        zeros += static_cast<double>(std::count(bit.begin(), bit.end(), false)) / 1000 / 2000;
    }
    checks.report("2,000 simulated filters: 0.368 of the bits are 0 after 1,000 picks, 0.50 after 700",
                  near(zeros, 0.368, 2e-3) && near(zeros700, 0.50, 6e-3), f("{:.4f} and {:.4f}", zeros, zeros700));
    const Vec n = {1, 2, 4, 10, 100, 1000, 1e6}, shrink = {0, 0.25, 0.316, 0.349, 0.366, 0.3677, 0.36788},
              grow = {2, 2.25, 2.441, 2.594, 2.705, 2.7169, 2.71828},
              digits = {1e-9, 1e-9, 5e-4, 5e-4, 5e-4, 5e-5, 5.1e-6};
    bool rows = true;
    for (std::size_t i = 0; i < n.size(); ++i)
        rows &= near(std::pow(1 - 1 / n[i], n[i]), shrink[i], digits[i]) &&
                near(std::pow(1 + 1 / n[i], n[i]), grow[i], digits[i]);
    checks.report("both rows of the table", rows);
    bool any_x = true;
    for (const double x : {-3.0, -1.0, -0.7, 0.5, 1.0, 2.0, 5.0})
        any_x &= close(std::pow(1 + x / 1e8, 1e8), std::exp(x), 1e-5);
    checks.report("(1 + x/n)^n reaches e^x for seven values of x", any_x);
    checks.report("slopes at 0: 0.69 for 2^x, 1 for e^x, 1.39 for 4^x",
                  near(slope([](double x) { return std::exp2(x); }, 0), 0.69, 5e-3) &&
                      near(slope([](double x) { return std::exp(x); }, 0), 1, 1e-6) &&
                      near(slope([](double x) { return std::pow(4, x); }, 0), 1.39, 5e-3));
    bool own = true;
    for (double x = -3; x <= 3; x += 0.25)
        own &= close(slope([](double v) { return std::exp(v); }, x), std::exp(x), 1e-6);
    checks.report("at every point the slope of e^x is its value", own);
    bool up = true, below = true, identity = true, half = true;
    const auto a = [](double k) { return std::pow(1 + 1 / k, k); };
    for (int k = 1; k <= 3000; ++k) {
        up &= a(k + 1) >= a(k);
        below &= a(k) < 4;
        const double last = std::pow(1 - 1 / ((k + 1.0) * (k + 1.0)), k + 1);
        identity &= close(a(k + 1) / a(k), (k + 1.0) / k * last, 1e-9) && last >= k / (k + 1.0) - 1e-12;
        half &= std::pow(1 - 1 / (2.0 * k + 1), k) >= 1 - k / (2.0 * k + 1) - 1e-12 && 1 - k / (2.0 * k + 1) > 0.5;
    }
    checks.report("the proof: the numbers only go up and stay below 4, and each step of it holds (n up to 3,000)",
                  up && below && identity && half);
    bool distance = true;  // 1/n steps up and down together: (1 − 1/n²)^n is at most 1/n away from 1
    for (const double k : {1.0, 2.0, 10.0, 1000.0, 1e6}) distance &= std::pow(1 - 1 / (k * k), k) >= 1 - 1 / k - 1e-12;
    checks.report("1.001^2000 is almost e²; 0.999 · 1.001 = 0.999999, and to the power 1,000 that is at least 0.999",
                  close(std::pow(1.001, 2000), E * E, 2e-3) && near(0.999 * 1.001, 0.999999) && distance);
    bool fences = true;
    for (double x = -5; x < 0.995; x += 0.005)
        fences &= 1 + x <= std::exp(x) + 1e-12 && std::exp(x) <= 1 / (1 - x) + 1e-12;
    checks.report("1 + x ≤ e^x ≤ 1/(1 − x) for x < 1; at 0.01 the fences are 1.0100 and 1.0101",
                  fences && near(1 / 0.99, 1.0101, 5e-5));
    checks.report("ln 1.04 = 0.039, log₂ 1.04 = 0.057",
                  near(std::log(1.04), 0.039, 5e-4) && near(std::log2(1.04), 0.057, 5e-4));
    bool seventy = true;
    for (int p = 2; p <= 10; ++p)
        seventy &= std::abs(70.0 / p - std::log(2) / std::log(1 + p / 100.0)) <
                   std::abs(69.3 / p - std::log(2) / std::log(1 + p / 100.0));
    checks.report("for 2% to 10% growth, 70 is closer than 69.3", seventy);
    checks.report("many small risks: (1 − p)^n ≈ e^(−pn), e^−0.7 = 0.50",
                  near(std::exp(-0.7), 0.50, 5e-3) && near(std::pow(0.999, 700), std::exp(-0.7), 1e-3));
    checks.report("the values: 0.69, 2.30, 4.61, 0.37, 0.14, 0.05, ln 44 = 3.78",
                  near(std::log(10), 2.30, 5e-3) && near(std::log(100), 4.61, 5e-3) && near(std::exp(-1), 0.37, 5e-3) &&
                      near(std::exp(-2), 0.14, 5e-3) && near(std::exp(-3), 0.05, 5e-3) &&
                      near(std::log(44), 3.78, 5e-3));
    checks.report("a loss of 19.4 stands for the probability 4·10⁻⁹", close(std::exp(-19.4), 4e-9, 0.07));
    checks.report("only 10% left after 2,300 picks",
                  near(std::pow(0.999, 2300), 0.100, 5e-4) && near(std::log(10) * 1000, 2300, 5));

    checks.section("6. Decay and half-life");
    checks.report("the long way: 250 + 150 + 100 = 500; the short way: 800, then 500",
                  1000 / 4 + 300 / 2 + 100 == 500 && 1000 / 2 + 300 == 800 && 800 / 2 + 100 == 500);
    const double H = 7, tau = H / std::log(2);
    Vec when, count;
    double score = 0, now_is = 0;
    for (int i = 0; i < 3000; ++i) {
        const double gap = rng.exponential(0.05), c = static_cast<double>(rng.integers(1, 100));
        now_is += gap;
        score = score * std::exp2(-gap / H) + c;
        when.push_back(now_is);
        count.push_back(c);
    }
    double long_way = 0;
    for (std::size_t i = 0; i < when.size(); ++i) long_way += count[i] * std::exp2(-(now_is - when[i]) / H);
    checks.report("3,000 random events at irregular times: one number equals the full list", close(score, long_way),
                  f("{:.3f} and {:.3f}", score, long_way));
    checks.report("two ways to write it: τ = 10.1 days for H = 7",
                  near(tau, 10.1, 0.05) && near(std::exp2(-5 / H), std::exp(-5 / tau)));
    checks.report("what is left after H, 2H, 3H, 10H and τ, 2τ, 3τ, 5τ",
                  near(std::exp2(-3), 0.125) && near(std::exp2(-10), 0.001, 5e-5) && near(std::exp(-1), 0.37, 5e-3) &&
                      near(std::exp(-2), 0.14, 5e-3) && near(std::exp(-3), 0.05, 5e-4) &&
                      near(std::exp(-5), 0.007, 5e-4));
    checks.report("1% is left after 6.6 half-lives or 4.6 time constants",
                  near(std::log2(100), 6.6, 0.05) && near(std::log(100), 4.6, 0.05));
    checks.report("an hourly factor of 0.9959, 168 times, halves",
                  near(std::exp2(-1.0 / 168), 0.9959, 5e-5) && near(std::pow(std::exp2(-1.0 / 168), 168), 0.5));
    checks.report("weights 1, 1/2, 1/3, 1/4 have no common factor per day",
                  !near((1.0 / 2) / 1, (1.0 / 3) / (1.0 / 2), 0.1));
    double avg = 0;
    const double beta = 0.9;
    for (int k = 0; k <= 12; ++k) avg = beta * avg + (1 - beta) * (k == 0 ? 1 : 0);  // one value of 1, then zeros
    checks.report("moving average: a value from 12 steps ago has the weight (1 − β) β¹²",
                  near(avg, 0.1 * std::pow(0.9, 12)));
    checks.report("β = 0.9, 0.99, 0.999 remember about 10, 100, 1,000 steps",
                  near(-1 / std::log(0.9), 10, 0.6) && near(-1 / std::log(0.99), 100, 0.6) &&
                      near(-1 / std::log(0.999), 1000, 0.6));
    checks.report("0.54⁸⁰ = 4·10⁻²², 0.999⁵⁰ = 0.95, 4.8 bits per key are a factor of 10",
                  close(std::pow(0.54, 80), 4e-22, 0.03) && near(std::pow(0.999, 50), 0.95, 5e-3) &&
                      near(std::pow(std::exp2(-std::log(2)), 4.8), 0.1, 1e-3));
    checks.report("fraud counter: 8 → 1.08 + 1 = 2.08, half-life 6.9 minutes",
                  near(8 * std::exp(-2), 1.08, 5e-3) && near(8 * std::exp(-2) + 1, 2.08, 5e-3) &&
                      near(10 * std::log(2), 6.9, 0.05));

    checks.section("7. Log scales");
    checks.report("150 ms = 1,500,000 × 100 ns; 15 cm becomes 0.0001 mm",
                  near(150e6 / 100, 1.5e6) && near(150.0 / 1.5e6, 1e-4));
    checks.report("2 sits at 0.30, 5 at 0.70, the middle is 3.2",
                  near(std::log10(2), 0.30, 5e-3) && near(std::log10(5), 0.70, 5e-3) && near(std::sqrt(10), 3.2, 0.05));
    checks.report("the middle between a and b is √(ab)",
                  near((std::log10(20) + std::log10(500)) / 2, std::log10(std::sqrt(20.0 * 500))));
    checks.report("1 → 2 is as far as 500 → 1,000",
                  near(std::log10(2) - std::log10(1), std::log10(1000) - std::log10(500)));
    checks.report("main memory to SSD: 3.2 factors of ten", near(std::log10(150e3 / 100), 3.2, 0.05));
    checks.report("y = 3x²: logs 0.48, 2.48, 4.48", near(std::log10(3), 0.48, 5e-3) &&
                                                        near(std::log10(300), 2.48, 5e-3) &&
                                                        near(std::log10(30000), 4.48, 5e-3));
    bool straight = true;
    for (int i = 0; i < 2000; ++i) {
        const double c = std::exp(rng.uniform(-3, 3)), k = rng.uniform(-3, 3), b = rng.uniform(0.3, 3),
                     x = rng.uniform(0.1, 50), y = x + rng.uniform(1, 50);
        straight &= near(log_slope(x, c * std::pow(x, k), y, c * std::pow(y, k)), k, 1e-9);
        straight &= near((std::log(c * std::pow(b, y)) - std::log(c * std::pow(b, x))) / (y - x), std::log(b), 1e-9);
    }
    checks.report("the slope is k on log-log axes and log b on semi-log axes, between any two points", straight);
    checks.report("slope −0.95: ten times the rank, 8.9 times fewer", near(std::pow(10, 0.95), 8.9, 0.05));
    const auto rows_read = [](double d) { return 20 + d; };
    checks.report("20 + d: slope 0.07 between d = 1 and 2, slope 1.00 between 10⁵ and 10⁶",
                  near(log_slope(1, rows_read(1), 2, rows_read(2)), 0.07, 5e-3) &&
                      near(log_slope(1e5, rows_read(1e5), 1e6, rows_read(1e6)), 1, 1e-3));
    bool buckets = true;
    for (double edge = 1; edge < 3.6e9; edge *= 1.02) buckets &= close((edge * 1.02 - edge) / edge, 0.02, 1e-9);
    checks.report("buckets of 2% are 2% wide from 1 µs to 1 hour; the edges start 1, 1.02, 1.0404, 1.0612",
                  buckets && near(1.02 * 1.02, 1.0404) && near(std::pow(1.02, 3), 1.0612, 5e-5));
    checks.report("only the x axis logarithmic: ten times more x always adds the same to 7 + 3 · log₁₀ x",
                  near((7 + 3 * std::log10(50)) - (7 + 3 * std::log10(5)), 3) &&
                      near((7 + 3 * std::log10(9000)) - (7 + 3 * std::log10(900)), 3));
    checks.report("a third of the way to the next ten is a factor of 2", near(std::pow(10, 1.0 / 3), 2, 0.2));
    checks.report("repair time: slope 2, so 10⁻⁸ at 100 hours",
                  near(log_slope(1, 1e-12, 10, 1e-10), 2) && close(1e-10 * std::pow(10, 2), 1e-8));

    checks.section("8. Softmax");
    const Vec z = {2, 1, 0}, p = softmax(z);
    checks.report("e² = 7.39, e¹ = 2.72, sum 11.11, shares 0.665, 0.245, 0.090",
                  near(E * E, 7.39, 5e-3) && near(E, 2.72, 5e-3) && near(E * E + E + 1, 11.11, 5e-3) &&
                      same(p, {0.665, 0.245, 0.090}, 5e-4) && same(p, naive_softmax(z)));
    checks.report("one point is a factor of e", near(p[0] / p[1], E) && near(p[1] / p[2], E));
    checks.report("adding 3 multiplies every exponential by 20.1 and changes no share",
                  near(std::exp(3), 20.1, 0.05) && same(naive_softmax({5, 4, 3}), p));
    checks.report("dividing by the sum fails: 2, 0, −2 add up to 0", 2 + 0 - 2 == 0);
    const Vec large = naive_softmax({1002, 1001, 1000});
    checks.report("1002, 1001, 1000: the simple formula gives NaN, the safe one 0.665, 0.245, 0.090",
                  std::isnan(large[0]) && same(softmax({1002, 1001, 1000}), p));
    checks.report("after subtracting the maximum: 1, 0.368, 0.135",
                  near(std::exp(-1), 0.368, 5e-4) && near(std::exp(-2), 0.135, 5e-4));
    checks.report("the largest double is e^709.8, the largest float e^88.7",
                  near(std::log(std::numeric_limits<double>::max()), 709.8, 0.05) &&
                      near(std::log(std::numeric_limits<float>::max()), 88.7, 0.05));
    checks.report("T = 0.5: 0.867, 0.117, 0.016; T = 2: 0.506, 0.307, 0.186",
                  same(softmax(z, 0.5), {0.867, 0.117, 0.016}, 5e-4) &&
                      same(softmax(z, 2), {0.506, 0.307, 0.186}, 5.1e-4) && near(std::exp(4), 54.6, 0.05) &&
                      near(std::exp(0.5), 1.65, 5e-3));
    double squares = 0;
    for (const double v : p) squares += v * v;
    checks.report("T = 0.5 from the shares: squares 0.443, 0.060, 0.008, sum 0.511",
                  near(p[0] * p[0], 0.443, 5e-4) && near(p[1] * p[1], 0.060, 5e-4) && near(p[2] * p[2], 0.008, 5e-4) &&
                      near(squares, 0.511, 5e-4) &&
                      same(softmax(z, 0.5), {p[0] * p[0] / squares, p[1] * p[1] / squares, p[2] * p[2] / squares}));
    bool shift = true, order = true, power = true, bounds = true, pieces = true, loss = true;
    for (int i = 0; i < 5000; ++i) {
        Vec s(6), moved;
        for (double& v : s) v = rng.normal(0, 3);
        const double c = rng.uniform(-50, 50), T = std::exp(rng.uniform(-1.5, 1.5)),
                     m = *std::max_element(s.begin(), s.end());
        for (const double v : s) moved.push_back(v + c);
        const Vec q = softmax(s), qT = softmax(s, T);
        shift &= same(q, softmax(moved), 1e-9);
        order &=
            std::max_element(q.begin(), q.end()) - q.begin() == std::max_element(qT.begin(), qT.end()) - qT.begin();
        double total = 0;
        Vec raised;
        for (const double v : q) {
            raised.push_back(std::pow(v, 1 / T));
            total += raised.back();
        }
        for (double& v : raised) v /= total;
        power &= same(raised, qT, 1e-9);
        const double all = logsumexp(s);
        bounds &= all >= m && all <= m + std::log(6) + 1e-12;
        pieces &= near(all, logsumexp({logsumexp({s[0], s[1], s[2]}), logsumexp({s[3], s[4], s[5]})}), 1e-9);
        loss &= near(-std::log(q[2]), all - s[2], 1e-9);
    }
    checks.report("5,000 random score lists: a shift changes nothing, T keeps the winner, T is the power 1/T",
                  shift && order && power);
    checks.report("log-sum-exp lies between m and m + ln n, can be joined from pieces, and gives the loss",
                  bounds && pieces && loss);
    checks.report("for 2, 1, 0: ln 11.11 = 2.41, loss 0.41, pieces 2.31 and 0",
                  near(logsumexp(z), 2.41, 5e-3) && near(-std::log(p[0]), 0.41, 5e-3) &&
                      near(logsumexp({2, 1}), 2.31, 5e-3) && near(std::log(std::exp(2.31) + 1), 2.41, 6e-3));
    checks.report("base 2 is the temperature 1.44: 2^z = e^(z/1.44)",
                  near(1 / std::log(2), 1.44, 5e-3) && near(std::exp2(3), std::exp(3 * std::log(2))) &&
                      same(softmax(z, 1 / std::log(2)), {4.0 / 7, 2.0 / 7, 1.0 / 7}));
    checks.report("cold is argmax, hot is 1/3 each",
                  same(softmax(z, 0.01), {1, 0, 0}, 1e-9) && same(softmax(z, 1e6), {1.0 / 3, 1.0 / 3, 1.0 / 3}, 1e-5));
    bool sigmoid = true, evidence = true;
    for (double x = -8; x <= 8; x += 0.1) {
        const double s = 1 / (1 + std::exp(-x)), odds = s / (1 - s);
        sigmoid &= near(softmax({x, 0})[0], s) && near(softmax({x + 5, 5})[0], s) && near(std::log(odds), x, 1e-9);
        evidence &= near(std::log(odds * 4 * 2.5), x + std::log(4) + std::log(2.5), 1e-9);
    }
    checks.report("two classes are the sigmoid, the log-odds undo it, and factors of the odds add up",
                  sigmoid && evidence && near(std::log(0.9 / 0.1), 2.2, 5e-3));
    const ArrD x = ArrD::of({1, -2, 3}), rms_x = x / std::sqrt(mean(x * x)),
               rms_7x = (x * 7.0) / std::sqrt(mean(square(x * 7.0))),
               rms_shift = (x + 7.0) / std::sqrt(mean(square(x + 7.0)));
    checks.report("x / rms(x) ignores a factor but not a shift; softmax the other way round",
                  max(abs(rms_x - rms_7x)) < 1e-12 && max(abs(rms_x - rms_shift)) > 0.1 &&
                      !same(softmax({7, -14, 21}), softmax({1, -2, 3}), 0.01));
    const double inf = std::numeric_limits<double>::infinity();
    const Vec masked = softmax({2, 1, -inf});
    checks.report("a score of −∞ gets exactly 0, the others share the rest",
                  masked[2] == 0 && near(masked[0] + masked[1], 1) && near(masked[0] / masked[1], E));
    checks.report("scores 2 and 0: 0.88, 0.98, 0.73, and the same with 102 and 100",
                  near(softmax({2, 0})[0], 0.88, 5e-3) && near(softmax({2, 0}, 0.5)[0], 0.98, 5e-3) &&
                      near(softmax({2, 0}, 2)[0], 0.73, 5e-3) && same(softmax({102, 100}), softmax({2, 0})));

    checks.section("9. Mixed practice and interview check");
    checks.report("1: 2.08 nats are 3.0 bits", near(2.08 / std::log(2), 3.0, 5e-3));
    checks.report("2: scores 1 and 0 give 0.73 and 0.27", same(softmax({1, 0}), {0.73, 0.27}, 5e-3));
    checks.report("3: 5% a month doubles after 14.2 months, rule of 70: 14",
                  near(std::log(2) / std::log(1.05), 14.2, 0.05));
    checks.report("4: 5 characters of base 62 and 29 bits",
                  near(std::log(5e8), 20.03, 5e-3) && near(std::log(62), 4.13, 5e-3) &&
                      near(20.03 / 4.13, 4.85, 5e-3) && steps_up(62, 5e8) == 5 &&
                      near(std::pow(62, 5) / 1e6, 916, 0.5) && near(std::log2(5e8), 28.9, 0.05) &&
                      steps_up(2, 5e8) == 29);
    double eight = 0;
    for (int k = 0; k < 8; ++k) eight += std::min(30.0, 0.5 * std::exp2(k));
    checks.report("5: the first eight waits take 91.5 s", near(eight, 91.5));
    checks.report("6: slope −1/2, y = 5 at x = 100,000",
                  near(log_slope(10, 500, 1000, 50), -0.5) && near(50 * std::pow(100000 / 1000.0, -0.5), 5));
    checks.report("7: 100 layers that lose 3%: 5% (exactly 4.8%)",
                  near(std::exp(-3), 0.05, 5e-4) && near(std::pow(0.97, 100), 0.048, 5e-4));
    checks.report("8: 0.6, 0.3, 0.1 at T = 0.5: 0.78, 0.20, 0.02",
                  near(0.36 + 0.09 + 0.01, 0.46) && near(0.36 / 0.46, 0.78, 5e-3) && near(0.09 / 0.46, 0.20, 5e-3) &&
                      near(0.01 / 0.46, 0.02, 5e-3));
    double monitor = 100;
    for (int k = 0; k < 10; ++k) monitor = 0.9 * monitor + 0.1 * 200;
    checks.report("9: the monitor shows 165 ms after 10 values",
                  near(std::pow(0.9, 10), 0.35, 5e-3) && near(monitor, 165, 0.5));
    checks.report("10: a gate of 0.99 needs the bias 4.6",
                  near(std::log(0.99 / 0.01), 4.6, 5e-3) && near(1 / (1 + std::exp(-4.6)), 0.99, 5e-4));
    checks.report("11: about 20 doublings to a million", steps_up(2, 1e6) == 20);
    return checks.finish();
}
