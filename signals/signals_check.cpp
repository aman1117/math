/// Checks every formula and every number of signals/README.md: by hand, by trying all cases, or by simulation. If the
/// text says it, this program computes it.
#include <cmath>
#include <functional>

#include "common/check.hpp"
#include "common/linalg.hpp"
#include "common/random.hpp"
#include "signals/picture.hpp"
#include "signals/signals.hpp"
#include "signals/traffic.hpp"

using namespace lab;
using namespace signals;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool near(const List& a, const List& b, double tolerance = 1e-9) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!near(a[i], b[i], tolerance)) return false;
    return true;
}
double dot(const List& a, const List& b) { return std::inner_product(a.begin(), a.end(), b.begin(), 0.0); }
double lowest(const List& x) { return *std::min_element(x.begin(), x.end()); }

/// A pure wave with this angle per step has x[t+1] + x[t-1] = 2 cos(angle) x[t] at every place, and nothing else has.
bool is_wave(const List& x, double angle, double tolerance = 1e-9) {
    for (std::size_t t = 1; t + 1 < x.size(); ++t)
        if (!near(x[t + 1] + x[t - 1], 2 * std::cos(angle) * x[t], tolerance)) return false;
    return true;
}

/// The results of a stack of layers with random positive weights.
List run_stack(List x, const std::vector<Layer>& layers, const std::vector<List>& weights) {
    for (std::size_t l = 0; l < layers.size(); ++l) x = slide(x, weights[l], static_cast<std::size_t>(layers[l].step));
    return x;
}

/// The root of z^(d+1) = z^d - g with the largest size: the gap of a loop is multiplied by it in the long run.
double long_run_factor(double gain, int delay) {
    ArrD step({delay + 1, delay + 1});
    step(0, 0) = 1;
    step(0, delay) += -gain;
    for (int i = 1; i <= delay; ++i) step(i, i - 1) = 1;
    double size = 0;
    for (const auto& z : eigvals(step)) size = std::max(size, std::abs(z));
    return size;
}

void convolution(Checks& checks, Generator& rng) {
    checks.section("1. Convolution");
    const List x = {2, 2, 2, 8, 8, 8, 2}, edge = {-1, 0, 1}, third(3, 1 / 3.0);
    checks.report("−1, 0, 1 on seven pixels: 0, 6, 6, 0, −6", near(slide(x, edge), {0, 6, 6, 0, -6}));
    checks.report("the average of three: 2, 4, 6, 8, 6", near(slide(x, third), {2, 4, 6, 8, 6}));
    checks.report("padding: 2, 0, 6, 6, 0, −6, −8, as long as the input",
                  near(slide(padded(x, 1), edge), {2, 0, 6, 6, 0, -6, -8}));
    checks.report("a step of 2: 0, 6, −6", near(slide(x, edge, 2), {0, 6, -6}));
    checks.report(
        "max pooling 2, 8, 8 and average pooling 2, 5, 8",
        near(pool(x, 2, largest), {2, 8, 8}) && near(pool(x, 2, [](const List& b) { return average(b); }), {2, 5, 8}));
    bool size = true;
    for (std::size_t n = 1; n <= 16; ++n)
        for (std::size_t p = 0; p <= 3; ++p)
            for (std::size_t k = 1; k <= n + 2 * p; ++k)
                for (std::size_t s = 1; s <= 5; ++s)
                    size &= slide(padded(List(n, 1.0), p), List(k, 1.0), s).size() == (n + 2 * p - k) / s + 1;
    checks.report("number of places: (n + 2p − k) / s, rounded down, + 1, for all small cases", size);
    List raw(30, 20.0);
    raw[7] = 500;
    checks.report("30 samples → 4 numbers: 7.5 times fewer; one peak: average 36 ms, maximum 500 ms",
                  near(30 / 4.0, 7.5) && near(average(raw), 36) && near(largest(raw), 500));

    checks.report("(1, 1) twice is (1, 2, 1)", near(combine({1, 1}, {1, 1}), {1, 2, 1}) &&
                                                   near(slide(slide(x, {1, 1}), {1, 1}), slide(x, {1, 2, 1})));
    bool one_filter = true, backwards = true, either_order = true;
    for (int run = 0; run < 300; ++run) {
        const List a = rng.standard_normal(static_cast<std::size_t>(rng.integers(1, 7))),
                   b = rng.standard_normal(static_cast<std::size_t>(rng.integers(1, 7))), v = rng.standard_normal(30);
        const List c = combine(a, b);
        one_filter &= c.size() == a.size() + b.size() - 1 && near(slide(slide(v, a), b), slide(v, c), 1e-12);
        either_order &= near(c, combine(b, a), 1e-12);
        for (std::size_t r = 0; r < c.size(); ++r) {  // the same sum, written with r − u
            double sum = 0;
            for (std::size_t u = 0; u < a.size(); ++u)
                if (r >= u && r - u < b.size()) sum += a[u] * b[r - u];
            backwards &= near(sum, c[r], 1e-12);
        }
    }
    checks.report("any two filters in a row are one filter with k + m − 1 weights (300 random pairs)", one_filter);
    checks.report("its weights: one list read backwards; the order of the two does not matter",
                  backwards && either_order);
    checks.report("123 × 11: digits 1, 3, 5, 3", near(combine({1, 2, 3}, {1, 1}), {1, 3, 5, 3}) && 123 * 11 == 1353);
    List full = combine(x, {1, 0, -1});  // the true convolution, without the ends where the filter hangs over
    checks.report("a true convolution with (1, 0, −1) gives the same as sliding (−1, 0, 1)",
                  near(List(full.begin() + 2, full.end() - 2), slide(x, edge)));
    const auto two_sums = [](const ArrD& p, const ArrD& w) {
        const i64 k = w.dim(0), n = p.dim(0) - k + 1;
        ArrD y({n, n});
        for (i64 i = 0; i < n; ++i)
            for (i64 j = 0; j < n; ++j)
                for (i64 u = 0; u < k; ++u)
                    for (i64 v = 0; v < k; ++v) y(i, j) += w(u, v) * p(i + u, j + v);
        return y;
    };
    const ArrD photo = randn(rng, {12, 12}), a = randn(rng, {3, 3}), b = randn(rng, {3, 3});
    ArrD both({5, 5});
    for (i64 i = 0; i < 81; ++i)
        both(i / 27 + i / 3 % 3, i / 9 % 3 + i % 3) += a(i / 27, i / 9 % 3) * b(i / 3 % 3, i % 3);
    checks.report("pictures: two 3 × 3 filters in a row are one 5 × 5 filter",
                  max_abs_diff(two_sums(two_sums(photo, a), b), two_sums(photo, both)) < 1e-12);

    bool view = true;
    for (int run = 0; run < 200; ++run) {  // change one input at a time and look whether the first result changes
        std::vector<Layer> layers;
        std::vector<List> weights;
        for (i64 l = rng.integers(1, 5); l > 0; --l) {
            layers.push_back({static_cast<int>(rng.integers(1, 5)), static_cast<int>(rng.integers(1, 4))});
            weights.push_back(rng.uniform(0.5, 1, static_cast<std::size_t>(layers.back().width)));
        }
        const List v(400, 1.0);
        const double before = run_stack(v, layers, weights)[0];
        int last = 0;
        for (std::size_t i = 0; i < v.size(); ++i) {
            List w = v;
            w[i] += 1;
            if (std::abs(run_stack(w, layers, weights)[0] - before) > 1e-12) last = static_cast<int>(i);
        }
        view &= last + 1 == receptive_field(layers);
    }
    checks.report("receptive field: the counting rule agrees with trying every input (200 random stacks)", view);
    checks.report("three filters of 3 see 7; ways to the top 1, 3, 6, 7, 6, 3, 1; 27 weights against 49",
                  receptive_field({{3, 1}, {3, 1}, {3, 1}}) == 7 &&
                      near(combine(combine({1, 1, 1}, {1, 1, 1}), {1, 1, 1}), {1, 3, 6, 7, 6, 3, 1}) && 3 * 9 == 27 &&
                      7 * 7 == 49);
    checks.report("filter 3, pooling 2, filter 3: 8 inputs; two layers that look 31 back: 62 tokens",
                  receptive_field({{3, 1}, {2, 2}, {3, 1}}) == 8 && receptive_field({{32, 1}, {32, 1}}) - 1 == 62);
    checks.report("Careful: (1, 2, 1) gives 10 for the bright pixel and 32 for flat grey; (−1, 2, −1) gives 10 and 0",
                  dot({1, 2, 1}, {0, 5, 0}) == 10 && dot({1, 2, 1}, {8, 8, 8}) == 32 &&
                      dot({-1, 2, -1}, {0, 5, 0}) == 10 && dot({-1, 2, -1}, {8, 8, 8}) == 0);
    const List slope = {1, 2, 3, 4, 4, 4, 1};
    checks.report("Your turn: 0, 0, −1, 0, −3, a difference of differences; 14 inputs",
                  near(slide(slope, {1, -2, 1}), {0, 0, -1, 0, -3}) &&
                      near(slide(slide(slope, {-1, 1}), {-1, 1}), slide(slope, {1, -2, 1})) &&
                      receptive_field({{5, 1}, {5, 1}, {2, 2}, {3, 1}}) == 14);
}

void shifting(Checks& checks, Generator& rng) {
    checks.section("2. Shift the input, shift the output");
    const List x = {0, 0, 5, 0, 0, 0, 0}, moved = shifted(x, 2), own = {0, 1, 2, 1, 0, 0, 0}, w = {1, 2, 1};
    checks.report("the neuron: 10, then 0", dot(own, x) == 10 && dot(own, moved) == 0);
    checks.report("the filter: 5, 10, 5, 0, 0, then 0, 0, 5, 10, 5; largest result 10 both times",
                  near(slide(x, w), {5, 10, 5, 0, 0}) && near(slide(moved, w), {0, 0, 5, 10, 5}) &&
                      largest(slide(x, w)) == 10 && largest(slide(moved, w)) == 10);
    checks.report("33,670 against 1,350 weights: 25 times fewer; chance with six shapes 17%",
                  near(33670 / 1350.0, 25, 0.1) && near(1 / 6.0, 0.17, 0.004));
    bool moves = true, forgets = true;
    for (int run = 0; run < 300; ++run) {
        const auto d = static_cast<std::size_t>(rng.integers(0, 8));
        const List f = rng.standard_normal(static_cast<std::size_t>(rng.integers(1, 6)));
        List s(40, 0.0);
        for (std::size_t i = 10; i < 25; ++i)
            s[i] = rng.standard_normal();  // zeros around it, so nothing falls off the end
        const List y = slide(s, f), z = slide(shifted(s, d), f);
        moves &= near(z, shifted(y, d), 1e-12);
        forgets &= near(largest(y), largest(z), 1e-12) && near(total(y), total(z), 1e-9);
    }
    checks.report("filter(move(x)) = move(filter(x)) for 300 random filters; largest value and sum do not change",
                  moves && forgets);
    checks.report("but not at the border: at place 0 and at place 6 the largest result is 5, not 10",
                  largest(slide({5, 0, 0, 0, 0, 0, 0}, w)) == 5 && largest(slide(shifted(x, 4), w)) == 5);
    // A linear rule on a ring of 8 places is a table M. Averaging it over all shifts makes it equivariant.
    const i64 n = 8;
    const ArrD any = randn(rng, {n, n});
    ArrD M({n, n});
    for (i64 d = 0; d < n; ++d)
        for (i64 i = 0; i < n; ++i)
            for (i64 j = 0; j < n; ++j) M(i, j) += any((i + d) % n, (j + d) % n) / static_cast<double>(n);
    const ArrD signal = randn(rng, {n}), out = matmul(M, signal);
    bool convolution = true;
    for (i64 i = 0; i < n; ++i) {
        double sum = 0;
        for (i64 j = 0; j < n; ++j)
            sum += signal[j] * M(floormod(i - j, n), 0);  // h = the answer to a single 1 at place 0
        convolution &= near(sum, out[i], 1e-12);
    }
    checks.report("a linear rule that treats all places alike is the convolution with h, its answer to a single 1",
                  convolution);
    const std::string text = "bcadefghijkl", longer = "x" + text;
    const auto kept = [](const std::vector<std::string>& old, const std::vector<std::string>& now) {
        return std::count_if(old.begin(), old.end(),
                             [&](const std::string& b) { return std::find(now.begin(), now.end(), b) != now.end(); });
    };
    checks.report("blocks: 0 of 3 survive a letter at the front with fixed blocks, 3 of 4 with cuts after vowels",
                  kept(fixed_blocks(text, 4), fixed_blocks(longer, 4)) == 0 && fixed_blocks(text, 4).size() == 3 &&
                      kept(cut_after_vowels(text), cut_after_vowels(longer)) == 3 &&
                      cut_after_vowels(text).size() == 4);
    checks.report("a step of 2: 5, 5, 0 for place 2 and 0, 10, 0 for place 3; a move by 2 is safe",
                  near(slide(x, w, 2), {5, 5, 0}) && near(slide(shifted(x, 1), w, 2), {0, 10, 0}) &&
                      near(slide(moved, w, 2), shifted(slide(x, w, 2), 1)));
    List s(20, 0.0);
    for (std::size_t i = 0; i < 9; ++i) s[i] = rng.uniform(1, 2);
    const List t = shifted(s, 3);
    const auto place = [](const List& v) { return std::max_element(v.begin(), v.end()) - v.begin(); };
    const auto doubled = [](List v) {
        for (double& e : v) e *= 2;
        return v;
    };
    const auto reversed = [](List v) {
        std::reverse(v.begin(), v.end());
        return v;
    };
    List left = reversed(s);
    left.erase(left.begin(), left.begin() + 3);
    left.insert(left.end(), 3, 0.0);
    checks.report(
        "Your turn: doubling moves along, the sum stays, place 3 changes, the place of the largest grows by 3, "
        "backwards moves to the left",
        near(doubled(t), shifted(doubled(s), 3)) && near(total(t), total(s)) && t[3] != s[3] && t[3] != 0 &&
            place(t) == place(s) + 3 && near(reversed(t), left) && !near(reversed(t), shifted(reversed(s), 3)));
}

void waves(Checks& checks, Generator& rng) {
    checks.section("3. Waves");
    const Wave A{600, 400, 24, 0};
    const auto sum_range = [&](double later) {
        const Wave B{600, 400, 24, later};
        List s;
        for (int i = 0; i <= 24000; ++i) s.push_back(A.at(i / 1000.0) + B.at(i / 1000.0));
        return std::pair{lowest(s), largest(s)};
    };
    bool flat = true;
    for (const auto& [hour, a, b] : std::vector<std::tuple<double, double, double>>{
             {0, 1000, 200}, {6, 600, 600}, {12, 200, 1000}, {18, 600, 600}, {24, 1000, 200}})
        flat &= near(A.at(hour), a) && near(Wave{600, 400, 24, 12}.at(hour), b);
    checks.report("the table: 1000, 600, 200, 600, 1000 and the mirror image", flat);
    const auto same = sum_range(0), six = sum_range(6), eight = sum_range(8), twelve = sum_range(12);
    checks.report("together: 400 to 2,000 | 634 to 1,766 | 800 to 1,600 | always 1,200",
                  near(same.first, 400) && near(same.second, 2000) && near(six.first, 634.3, 0.1) &&
                      near(six.second, 1765.7, 0.1) && near(eight.first, 800, 1e-3) && near(eight.second, 1600, 1e-3) &&
                      near(twelve.first, 1200) && near(twelve.second, 1200));
    checks.report("2 cos(δ/2): 2, 1.41, 1, 0; swing ± 566 for 6 hours",
                  near(height_of_sum(0), 2) && near(height_of_sum(TURN / 4), 1.41, 5e-3) &&
                      near(height_of_sum(TURN / 3), 1) && near(height_of_sum(TURN / 2), 0) &&
                      near(400 * height_of_sum(TURN / 4), 566, 0.5));
    bool wave = true, rule = true;
    for (int run = 0; run < 300; ++run) {
        const double angle = rng.uniform(0.01, 3), h1 = rng.uniform(0, 5), h2 = rng.uniform(0, 5),
                     p1 = rng.uniform(0, 7), p2 = rng.uniform(0, 7), alpha = rng.uniform(-9, 9),
                     beta = rng.uniform(-9, 9);
        List s;
        for (int t = 0; t < 50; ++t) s.push_back(h1 * std::cos(angle * t - p1) + h2 * std::cos(angle * t - p2));
        wave &= is_wave(s, angle);
        rule &= near(std::cos(alpha + beta) + std::cos(alpha - beta), 2 * std::cos(alpha) * std::cos(beta), 1e-12);
    }
    checks.report("two waves with the same period, any heights and phases: again one wave with this period", wave);
    checks.report("cos(α + β) + cos(α − β) = 2 cos α cos β", rule);
    bool zero = true;
    for (int N = 2; N <= 60; ++N)
        for (int j = 1; j < N; ++j)
            for (const double phase : {0.0, 0.7}) {
                double s = 0;
                for (int t = 0; t < N; ++t) s += std::cos(TURN * j * t / N + phase);
                zero &= near(s, 0, 1e-10);
            }
    checks.report("j whole turns on N places add up to 0, for all N up to 60 and all j below N", zero);
    bool weeks = true;
    List ten;
    for (int start = 0; start < 7; ++start) {
        double in10 = 0, in14 = 0;
        for (int d = 0; d < 14; ++d) {
            const double orders = (start + d) % 7 >= 5 ? 200 : 100;
            in14 += orders;
            in10 += d < 10 ? orders : 0;
        }
        ten.push_back(in10 / 10);
        weeks &= near(in14 / 14, 128.57, 0.01);
    }
    checks.report("a 10-day test: 120 from Monday, 140 from Saturday; 14 days: 128.6 from every day",
                  near(ten[0], 120) && near(ten[5], 140) && lowest(ten) == 120 && largest(ten) == 140 && weeks);
    checks.report("wavelengths 2π/θ: 6.3, 63, 628 and 62,832 positions",
                  near(TURN / 1, 6.3, 0.05) && near(TURN / 0.1, 63, 0.5) && near(TURN / 0.01, 628, 0.5) &&
                      near(TURN / 0.0001, 62832, 0.5));
    const auto apart = [](double speed, double a, double b) {
        return std::abs(std::cos(speed * a) - std::cos(speed * b));
    };
    checks.report("positions 10, 11, 73: the fast wave separates 10 and 11 only, the slow one 10 and 73 only",
                  apart(1, 10, 11) > 0.8 && apart(1, 10, 73) < 0.11 && apart(0.1, 10, 73) < 0.02 &&
                      apart(0.01, 10, 11) < 0.002 && apart(0.01, 10, 73) > 0.2);
    checks.report("cos 1000 = 0.56, cos 1002 = −0.99",
                  near(std::cos(1000.0), 0.56, 5e-3) && near(std::cos(1002.0), -0.99, 5e-3));
    const double grid = std::ldexp(1.0, 9 - 7);  // bf16 keeps 7 bits after the leading one, and 512 ≤ 1000 < 1024
    checks.report("bf16: numbers near 1,000 are 4 apart, and 1,002 becomes 1,000",
                  grid == 4 && grid * static_cast<double>(round_even(1002 / grid)) == 1000);
    bool three = true;
    for (double t = 0; t < 24; t += 0.1)
        three &= near(A.at(t) + Wave{600, 400, 24, 8}.at(t) + Wave{600, 400, 24, 16}.at(t), 1800);
    checks.report(
        "Your turn: three regions 8 hours apart give 1,800 at every moment (1000 + 400 + 400 and 200 + 800 + 800)",
        three && near(Wave{600, 400, 24, 8}.at(0), 400) && near(Wave{600, 400, 24, 8}.at(12), 800));
    const std::string loop = "ten steps, ten steps, ten steps, ";
    std::size_t period = 1;
    while (loop.substr(period) != loop.substr(0, loop.size() - period)) ++period;
    checks.report("the text \"ten steps, ten steps, ...\" repeats with the period 11", period == 11);
}

void fourier_idea(Checks& checks, Generator& rng) {
    checks.section("4. The Fourier idea");
    const List x = {3, 3, 11, 7};
    const Recipe r = recipe(x);
    checks.report("3, 3, 11, 7 is 6 flat, −4 and −2 of the slow wave (height 4.5), 1 of the fastest",
                  near(r.a, {6, -4, 1}) && near(r.b, {0, -2, 0}) && near(r.height(1), 4.5, 0.05));
    checks.report("without the fastest wave: 2, 4, 10, 8", near(r.only({0, 1}).rebuild(), {2, 4, 10, 8}));
    const auto X = fourier({3, 3, 11, 7});
    checks.report("libraries: 24, −8 + 4j, 4, −8 − 4j",
                  std::abs(X[0] - Complex(24, 0)) < 1e-12 && std::abs(X[1] - Complex(-8, 4)) < 1e-12 &&
                      std::abs(X[2] - Complex(4, 0)) < 1e-12 && std::abs(X[3] - Complex(-8, -4)) < 1e-12);
    bool right_angles = true, rebuilt = true, fast = true, pythagoras = true;
    for (std::size_t n = 2; n <= 33; ++n) {
        std::vector<List> patterns;
        for (std::size_t k = 0; k <= n / 2; ++k) {
            List c, s;
            for (std::size_t t = 0; t < n; ++t) {
                c.push_back(Recipe::cosine(k, static_cast<double>(t), n));
                s.push_back(Recipe::sine(k, static_cast<double>(t), n));
            }
            patterns.push_back(c);
            if (k > 0 && 2 * k < n) patterns.push_back(s);
        }
        right_angles &= patterns.size() == n;
        for (std::size_t p = 0; p < patterns.size(); ++p)
            for (std::size_t q = 0; q < p; ++q) right_angles &= near(dot(patterns[p], patterns[q]), 0, 1e-10);
        for (int run = 0; run < 10; ++run) {
            const List v = rng.standard_normal(n);
            const Recipe w = recipe(v);
            rebuilt &= near(w.rebuild(), v, 1e-10);
            List left_out(n);
            const List part = w.only({0, n / 2}).rebuild();
            for (std::size_t t = 0; t < n; ++t) left_out[t] = v[t] - part[t];
            double own_size = 0;  // the mean square of a wave is half of its height squared
            for (std::size_t k = 1; k < n / 2; ++k) own_size += w.height(k) * w.height(k) / 2;
            pythagoras &= near(mean_square_error(v, part), own_size, 1e-10) && near(dot(left_out, part), 0, 1e-9);
        }
    }
    checks.report("there are N patterns, and any two of them are at a right angle (N = 2, 3, ..., 33)", right_angles);
    checks.report("random lists are exactly the sum of their waves", rebuilt);
    checks.report("leaving out waves costs exactly their mean squares; 1, 2 and 1 + 2 = 3 in the example",
                  pythagoras && near(mean_square_error(x, {2, 4, 10, 8}), 1) &&
                      near(mean_square_error(x, {3, 5, 11, 5}), 2) && near(mean_square_error(x, {2, 6, 10, 6}), 3));
    checks.report("PSNR: 48, 38 and 28 dB for an MSE of 1, 10 and 100",
                  near(psnr(1), 48, 0.2) && near(psnr(10), 38, 0.2) && near(psnr(100), 28, 0.2));
    const ArrD picture = draw_picture(landscape, 128);
    i64 zeros = 0;
    const ArrD copy = saved_roughly(resized(picture, 80), 12, &zeros);
    const int again = different_bits(fingerprint(picture), fingerprint(copy)),
              other = different_bits(fingerprint(picture), fingerprint(draw_picture(street, 128)));
    checks.report("the rough copy: 94% of the weights are 0, 8 of 256 bits differ; another picture: 138",
                  near(static_cast<double>(zeros) / 6400, 0.94, 5e-3) && again == 8 && other == 138,
                  f("{} and {}", again, other));
    const List ramp = {0, 1, 2, 3, 4, 5, 6, 7}, half_turns = cosine_weights(ramp, 8);
    const Recipe rr = recipe(ramp);
    checks.report("0, 1, ..., 7: Fourier heights 2.6, 1.4, 1.1, 0.5; half-turn cosines 3.2, 0.3, 0.1",
                  near(rr.height(1), 2.6, 0.05) && near(rr.height(2), 1.4, 0.05) && near(rr.height(3), 1.1, 0.05) &&
                      near(rr.height(4), 0.5) && near(std::abs(half_turns[1]), 3.2, 0.05) && near(half_turns[2], 0) &&
                      near(std::abs(half_turns[3]), 0.3, 0.05) && near(std::abs(half_turns[5]), 0.1, 0.05));
    List ramp_again(8, 0.0);
    for (std::size_t t = 0; t < 8; ++t)
        for (std::size_t k = 0; k < 8; ++k) ramp_again[t] += half_turns[k] * cosine_pattern(k, t, 8);
    checks.report("the half-turn cosines rebuild the list, too", near(ramp_again, ramp));
    int apart =
        0;  // additions if every pattern is asked on its own: one less than the numbers that it does not multiply by 0
    for (const List& pattern : std::vector<List>{{1, 1, 1, 1}, {1, 0, -1, 0}, {0, 1, 0, -1}, {1, -1, 1, -1}})
        apart += 3 - static_cast<int>(std::count(pattern.begin(), pattern.end(), 0.0));
    checks.report("six additions, 14, 10, −8, −4, then 24 and 4, instead of eight",
                  3 + 11 == 14 && 3 + 7 == 10 && 14 + 10 == 24 && 14 - 10 == 4 && 24 / 4 == 6 && -8 / 2 == -4 &&
                      -4 / 2 == -2 && apart == 8);
    for (std::size_t n = 2; n <= 256; n *= 2) {
        const List v = rng.standard_normal(n);
        const Recipe w = recipe(v);
        const auto F = fourier(std::vector<Complex>(v.begin(), v.end()));
        for (std::size_t k = 0; k <= n / 2; ++k) {
            const double scale = (k == 0 || 2 * k == n ? 1 : 2) / static_cast<double>(n);
            fast &= near(F[k].real() * scale, w.a[k], 1e-10) && near(-F[k].imag() * scale, w.b[k], 1e-10);
        }
    }
    checks.report("the fast transform gives the same weights (sine with the opposite sign)", fast);
    checks.report(
        "steps for about a million numbers: N log2 N = 21 million, three transforms 63 million, 3 products per place 3 "
        "million",
        near(std::ldexp(1.0, 20) * 20 / 1e6, 21, 0.1) && near(3 * std::ldexp(1.0, 20) * 20 / 1e6, 63, 0.1));
    bool by_waves = true, stays_wave = true, one_number = true, four_products = true;
    for (int run = 0; run < 100; ++run) {
        const List v = rng.standard_normal(static_cast<std::size_t>(rng.integers(1, 80))),
                   w = rng.standard_normal(static_cast<std::size_t>(rng.integers(1, 40)));
        by_waves &= near(combine_with_waves(v, w), combine(v, w), 1e-10);
        const double angle = rng.uniform(0.05, 3);
        List pure;
        for (int t = 0; t < 80; ++t) pure.push_back(std::cos(angle * t + 1));
        stays_wave &= is_wave(slide(pure, w), angle, 1e-8);
        std::vector<Complex> filter(
            64);  // the library's number for wave k: how much the filter stretches it and how far it turns it
        std::copy(w.begin(), w.end(), filter.begin());
        const auto k = static_cast<std::size_t>(rng.integers(0, 33));
        const Complex number = fourier(filter)[k];
        List wave_k;
        for (std::size_t t = 0; t < 128; ++t) wave_k.push_back(Recipe::cosine(k, static_cast<double>(t), 64));
        const List out = combine(wave_k, w);
        for (std::size_t t = 40; t < 128; ++t)
            one_number &= near(
                out[t], std::abs(number) * std::cos(TURN * static_cast<double>(k * t) / 64 + std::arg(number)), 1e-9);
        const List d = rng.standard_normal(4),
                   g = rng.standard_normal(3);  // Winograd: two results of a filter of width 3
        const double m1 = (d[0] - d[2]) * g[0], m2 = (d[1] + d[2]) * ((g[0] + g[1] + g[2]) / 2),
                     m3 = (d[2] - d[1]) * ((g[0] - g[1] + g[2]) / 2), m4 = (d[1] - d[3]) * g[2];
        four_products &= near(slide(d, g), {m1 + m2 + m3, m2 - m3 - m4}, 1e-12);
    }
    checks.report("multiply wave by wave = convolution (100 random pairs)", by_waves);
    checks.report("a wave that goes into a random filter comes out as a wave with the same period", stays_wave);
    checks.report("the complex number of the filter says how much it stretches a wave and how far it moves it",
                  one_number);
    checks.report(
        "¼, ½, ¼: the flat pattern stays, the fastest wave becomes 0",
        near(slide({1, 1, 1, 1}, {0.25, 0.5, 0.25}), {1, 1}) && near(slide({1, -1, 1, -1}, {0.25, 0.5, 0.25}), {0, 0}));
    checks.report("Winograd: two results of a filter of width 3 with 4 products", four_products);
    const auto top = recipe(noisy_traffic(28, 150, 1)).strongest();
    checks.report("the noisy traffic: the highest waves have 28, 4 and 8 turns in 28 days (a day, a week, half a week)",
                  top[0] == 28 && top[1] == 4 && top[2] == 8);
    const auto hidden = recipe(noisy_traffic(28, 800, 1)).strongest();
    checks.report("with noise 800 the day is still the highest wave", hidden[0] == 28);
    const Recipe spike = recipe({5, 1, 1, 1});
    checks.report("Your turn: 2, 2, 0, 1; without the fastest wave 4, 2, 0, 2 and 48 dB",
                  near(spike.a, {2, 2, 1}) && near(spike.b, {0, 0, 0}) &&
                      near(spike.only({0, 1}).rebuild(), {4, 2, 0, 2}) &&
                      near(psnr(mean_square_error({5, 1, 1, 1}, {4, 2, 0, 2})), 48, 0.2));
}

void feedback(Checks& checks, Generator& rng) {
    checks.section("5. Feedback control");
    const auto gaps_of = [](const List& x) {
        List e;
        for (const double v : x) e.push_back(100 - v);
        return e;
    };
    const List full = delayed_loop(50, 100, 1, 1, 60), half = delayed_loop(50, 100, 0.5, 1, 60),
               quarter = delayed_loop(50, 100, 0.25, 1, 60);
    checks.report("full correction: 50, 100, 150, 150, 100, 50, 50, 100",
                  near(List(full.begin(), full.begin() + 8), {50, 100, 150, 150, 100, 50, 50, 100}));
    checks.report("half: 50, 75, 100, 112.5, 112.5, 106, 100, 97",
                  near(List(half.begin(), half.begin() + 8), {50, 75, 100, 112.5, 112.5, 106.25, 100, 96.875}) &&
                      near(half.back(), 100, 1e-6));
    checks.report("a quarter: 50, 62.5, 75, 84, 91, 95, 97, never above 100",
                  near(List(quarter.begin(), quarter.begin() + 7), {50, 62.5, 75, 84, 91, 95, 97}, 0.5) &&
                      largest(quarter) <= 100 && near(quarter.back(), 100, 1e-6));
    const List e = gaps_of(full);
    bool mirror = true, energy = true, squares = true;
    for (std::size_t t = 1; t + 2 < e.size(); ++t)
        mirror &= near(e[t + 2], -e[t - 1]) && near(e[t] * e[t] - e[t] * e[t - 1] + e[t - 1] * e[t - 1], 2500);
    checks.report("full correction: after 3 steps the opposite gap, after 6 the same; Q = 2,500 in every minute",
                  mirror);
    for (int run = 0; run < 300; ++run) {
        const double g = rng.uniform(0.01, 1.6), before = rng.uniform(-9, 9), now = rng.uniform(-9, 9),
                     next = now - g * before;
        const auto Q = [&](double b, double a) { return b * b - b * a + g * a * a; };
        energy &= near(Q(next, now), g * Q(now, before), 1e-9);
        squares &= near(Q(now, before), std::pow(now - before / 2, 2) + (g - 0.25) * before * before, 1e-9);
    }
    checks.report("every step multiplies Q by the gain; Q is a sum of two squares", energy && squares);
    bool small = true;
    for (double g = 0.01; g <= 0.25; g += 0.01) {
        const List gap = gaps_of(delayed_loop(50, 100, g, 1, 200));
        for (std::size_t t = 1; t < gap.size() && gap[t - 1] > 1e-9; ++t)
            small &= gap[t] >= gap[t - 1] / 2 - 1e-12 &&
                     gap[t] <= (1 - g) * gap[t - 1] + 1e-12;  // later only rounding is left
    }
    checks.report("a gain up to 1/4: every gap is at least half of the one before, and at least the share g smaller",
                  small);
    bool keeps_share = true;
    for (int d = 1; d <= 10; ++d)
        for (const double part : {0.3, 1.0}) {
            const List gap = gaps_of(delayed_loop(50, 100, part * calm_limit(d), d, 600));
            for (std::size_t t = 1; t < gap.size() && gap[t - 1] > 1e-9; ++t)
                keeps_share &= gap[t] >= gap[t - 1] * d / (d + 1) - 1e-12;
        }
    checks.report("up to the first limit every gap is at least d / (d + 1) of the one before (d = 1 to 10)",
                  keeps_share);
    bool calm = true, settle = true, roots = true, period = true;
    for (int d = 0; d <= 10; ++d) {
        const double c = calm_limit(d), s = settle_limit(d);
        calm &= largest(delayed_loop(50, 100, 0.999 * c, d, 3000)) <= 100 &&
                largest(delayed_loop(50, 100, 1.05 * c, d, 3000)) > 100;
        const int long_time = 3000 * (d + 1);  // with a long delay the swings grow or shrink slowly
        settle &= near(delayed_loop(50, 100, 0.98 * s, d, long_time).back(), 100, 1e-3) &&
                  largest(delayed_loop(50, 100, 1.02 * s, d, long_time)) > 1e6;
        roots &= long_run_factor(s, d) < 1 + 1e-6 && long_run_factor(s, d) > 1 - 1e-6 &&
                 long_run_factor(0.98 * s, d) < 1 && long_run_factor(1.02 * s, d) > 1;
        const List at = delayed_loop(50, 100, s, d, 4000);
        for (std::size_t t = 3000; t + 50 < at.size(); ++t)
            period &= near(at[t], at[t + static_cast<std::size_t>(4 * d + 2)], 1e-6);
    }
    for (int d = 1; d <= 20; ++d) calm &= near(calm_limit(d) * std::pow(d + 1, d + 1) / std::pow(d, d), 1);
    checks.report("limits for the delays 0 to 10: calm up to d^d / (d+1)^(d+1), by simulation", calm);
    checks.report("settles below 2 cos(πd / (2d + 1)), by simulation and by the roots of the recurrence",
                  settle && roots);
    checks.report("at that limit the loop swings once in 4d + 2 steps", period);
    checks.report("the table: 1, 0.25, 0.15, 0.067, 0.035 and 2, 1, 0.62, 0.28, 0.15",
                  near(calm_limit(0), 1) && near(calm_limit(1), 0.25) && near(calm_limit(2), 0.15, 5e-3) &&
                      near(calm_limit(5), 0.067, 5e-4) && near(calm_limit(10), 0.035, 5e-4) &&
                      near(settle_limit(0), 2) && near(settle_limit(1), 1) && near(settle_limit(2), 0.62, 5e-3) &&
                      near(settle_limit(5), 0.28, 5e-3) && near(settle_limit(10), 0.15, 5e-3));
    bool safe = true;
    for (int d = 1; d <= 100; ++d)
        safe &= d * calm_limit(d) >= 0.25 - 1e-12 && near(d * calm_limit(d), std::pow(1 - 1.0 / (d + 1), d + 1)) &&
                d * calm_limit(d) < 1 / std::numbers::e;
    checks.report(
        "gain × delay of at most 1/4 is below the calm limit for every delay from 1 to 100: the limit is (1 − 1/n)^n / "
        "d with n = d + 1 (without a delay it says nothing)",
        safe && largest(delayed_loop(50, 100, 1.5, 0, 20)) > 100);
    checks.report(
        "cures: with a cool-down, or when orders are counted, a full correction works",
        near(delayed_loop(50, 100, 1, 1, 20, 2).back(), 100) && largest(delayed_loop(50, 100, 1, 1, 20, 2)) == 100 &&
            largest(delayed_loop(50, 100, 1, 5, 40, 6)) == 100 && largest(delayed_loop(50, 100, 1, 0, 20)) == 100);
    const List followers = {990, 1003, 996, 1001, 998, 1004, 985};
    checks.report("hysteresis: 6 switches with one limit, 1 with two",
                  flips(followers, 1000, 1000) == 6 && flips(followers, 1000, 800) == 1);
    const auto within = [&](const List& run,
                            double distance) {  // the first minute from which it stays this close to the target
        std::size_t t = run.size();
        while (t > 0 && std::abs(run[t - 1] - 100) <= distance) --t;
        return t;
    };
    checks.report("the smallest correction is the first to stay near the target (closer than 2, 1 or 0.5 servers)",
                  within(quarter, 2) < within(half, 2) && within(quarter, 1) < within(half, 1) &&
                      within(quarter, 0.5) < within(half, 0.5) && within(full, 2) == full.size());
    bool travels = true;
    for (int run = 0; run < 200;
         ++run) {  // between two switches the signal travels at least the distance of the limits
        List v{0};
        double way = 0;
        for (int t = 0; t < 400; ++t) {
            v.push_back(v.back() + rng.normal(0, 1));
            way += std::abs(v.back() - v[v.size() - 2]);
        }
        travels &= flips(v, 1, -1) <= way / 2 + 1;
    }
    checks.report("the number of switches is at most the whole way divided by the distance of the limits, + 1",
                  travels);

    std::vector<List> after{{80, 20}};
    const auto h = share_a_line({80, 20}, 100, 10, 0.5, 40);
    for (std::size_t t = 1; t < h.size(); ++t)
        if (h[t][0] < h[t - 1][0]) after.push_back(h[t]);
    bool halves = after.size() > 6;
    for (std::size_t c = 0; c < after.size(); ++c)
        halves &= near(after[c][0] - after[c][1], 60 / std::pow(2, static_cast<double>(c)));
    checks.report("AIMD: 45 and 15, 37.5 and 22.5, 33.75 and 26.25, 31.9 and 28.1",
                  near(after[1], {45, 15}) && near(after[2], {37.5, 22.5}) && near(after[3], {33.75, 26.25}) &&
                      near(after[4], {31.875, 28.125}));
    checks.report("the difference is 60 / 2^n after n cuts", halves);
    double a = 80, b = 20, slow = 20, quick = 80, slow_sum = 0, quick_sum = 0;
    for (int t = 0; t < 1000; ++t) {
        const double up = a + b > 100 ? 0.5 : 1.1;
        a *= up;
        b *= up;
        if (slow + quick > 100) {
            slow /= 2;
            quick /= 2;
        } else {
            quick += 10;
            slow += t % 2 ? 10 : 0;
        }  // the slow one has round trips that are twice as long
        slow_sum += slow;
        quick_sum += quick;
    }
    checks.report("speeds that are multiplied stay 4 to 1 for ever", near(a / b, 4));
    checks.report("a sender that adds half as often gets much less", slow_sum < 0.7 * quick_sum,
                  f("on average {:.0f} against {:.0f}", slow_sum / 1000, quick_sum / 1000));
    const List weak = leaking_loop(100, 100, 10, 0.5, 0, 200), both = leaking_loop(100, 100, 10, 0.5, 0.1, 200);
    checks.report("10 crashes per step: half of the gap alone stays at 80", near(weak.back(), 80));
    checks.report("with a tenth of the running total: 100, 90, 86, 85, 87, 88, 91, 93 and back to 100",
                  near(List(both.begin(), both.begin() + 8), {100, 90, 86, 85, 87, 88, 91, 93}, 0.5) &&
                      near(both.back(), 100, 1e-6));
    checks.report("Careful: a delay of 6 steps has the limit 0.24, and a gain of 0.5 explodes",
                  near(settle_limit(6), 0.24, 5e-3) && largest(delayed_loop(50, 100, 0.5, 6, 200)) > 1e4 &&
                      near(delayed_loop(50, 100, 0.5, 1, 200).back(), 100));
    int servers = 4, changes = 0;
    for (int look = 0; look < 20; ++look) {
        const double load = 288.0 / servers;
        const int now = load > 70 ? servers + 1 : load < 60 ? servers - 1 : servers;
        changes += now != servers;
        servers = now;
    }
    int calm_changes = 0;
    servers = 4;
    for (int look = 0; look < 20; ++look) {
        const double load = 288.0 / servers;
        const int now = load > 70 ? servers + 1 : load < 50 ? servers - 1 : servers;
        calm_changes += now != servers;
        servers = now;
    }
    checks.report("Your turn: 288 / 5 = 57.6%, a change at every look; with the lower limit 50% only one change",
                  near(288 / 5.0, 57.6) && near(70 * 4 / 5.0, 56) && changes == 20 && calm_changes == 1);
}

void practice(Checks& checks) {
    checks.section("6. Mixed practice and interview check");
    checks.report("1: (−1, 1) on 3, 3, 10, 10 gives 0, 7, 0", near(slide({3, 3, 10, 10}, {-1, 1}), {0, 7, 0}));
    checks.report("2: 126 tokens per turn, 8 turns in 1,000 tokens",
                  near(TURN / 0.05, 126, 0.5) && near(1000 * 0.05 / TURN, 8, 0.05));
    checks.report("3: 18 weights instead of 25, 28% fewer, view 5",
                  near(1 - 18 / 25.0, 0.28) && receptive_field({{3, 1}, {3, 1}}) == 5);
    checks.report("4: 55 of 60 are 11/12 or 92%, 30 of 60 are 50%",
                  near(55 / 60.0, 11 / 12.0) && near(55 / 60.0, 0.92, 5e-3));
    checks.report("5: 1/6, 2/6, 2/6, 1/6",
                  near(combine({0.5, 0.5}, {1 / 3.0, 1 / 3.0, 1 / 3.0}), {1 / 6.0, 2 / 6.0, 2 / 6.0, 1 / 6.0}));
    const auto left = [](double hours) {
        List x;
        for (int t = 0; t < 2000; ++t) x.push_back(std::cos(TURN * t / hours));
        return largest(slide(x, List(24, 1 / 24.0)));
    };
    checks.report("6: a window of 24 hours removes the periods 24 and 8, and leaves 41% of the period 36",
                  near(left(24), 0) && near(left(8), 0) && near(left(36), 0.41, 5e-3));
    checks.report(
        "7: 3 dB less are 2 times the squared error and 1.4 times the error",
        near(std::pow(10, 0.3), 2, 5e-3) && near(std::sqrt(2.0), 1.4, 0.02) && near(psnr(1) - psnr(2), 3, 0.02));
    checks.report("8: 2 minutes are 4 steps of 30 s; the limit is 0.35, and 0.08 is calm",
                  near(settle_limit(4), 0.35, 5e-3) && calm_limit(4) > 0.08);
    const auto h = share_a_line({90, 10}, 100, 5, 0.5, 200), quick = share_a_line({90, 10}, 100, 20, 0.5, 200);
    const auto cuts_and_steps = [](const std::vector<List>& run) {
        int cuts = 0;
        for (std::size_t t = 1; t < run.size(); ++t) {
            cuts += run[t][0] < run[t - 1][0];
            if (run[t][0] - run[t][1] < 1) return std::pair{cuts, static_cast<int>(t)};
        }
        return std::pair{-1, -1};
    };
    checks.report("9: log2 80 = 6.3, so 7 cuts; adding faster needs as many cuts but fewer steps",
                  near(std::log2(80.0), 6.3, 0.05) && cuts_and_steps(h).first == 7 &&
                      cuts_and_steps(quick).first == 7 && cuts_and_steps(quick).second < cuts_and_steps(h).second);
}

}  // namespace

int main() {
    Checks checks("Signals");
    Generator rng(0);
    convolution(checks, rng);
    shifting(checks, rng);
    waves(checks, rng);
    fourier_idea(checks, rng);
    feedback(checks, rng);
    practice(checks);
    return checks.finish();
}
