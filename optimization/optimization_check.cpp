/// Checks every formula and every number of optimization/README.md: by hand, by listing all cases, or by
/// simulation. If the text says it, this program computes it.
#include <algorithm>
#include <cmath>
#include <functional>

#include "common/check.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "optimization/examples.hpp"
#include "optimization/nets.hpp"
#include "optimization/optimizers.hpp"

using namespace lab;
using namespace optimization;

namespace {

using Curve = std::function<double(double)>;

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// Equal up to a relative error.
bool close(double a, double b, double relative) { return std::abs(a - b) <= relative * std::abs(b); }
double slope(const Curve& f, double x, double h = 1e-5) { return (f(x + h) - f(x - h)) / (2 * h); }
double curvature(const Curve& f, double x, double h = 1e-4) { return (f(x + h) - 2 * f(x) + f(x - h)) / (h * h); }

/// The x between lo and hi with the smallest f(x), by a grid search that is repeated on a finer grid.
double argmin(const Curve& f, double lo, double hi) {
    double best = lo;
    for (int round = 0; round < 12; ++round) {
        const double step = (hi - lo) / 200;
        for (int i = 0; i <= 200; ++i)
            if (f(lo + i * step) < f(best)) best = lo + i * step;
        lo = std::max(lo, best - step);
        hi = std::min(hi, best + step);
    }
    return best;
}

/// w after each step of gradient descent on ½ a w².
Numbers descend(double a, double eta, double w, int steps) {
    Numbers path = {w};
    for (int t = 0; t < steps; ++t) path.push_back(w -= eta * a * w);
    return path;
}
bool same(const Numbers& a, const Numbers& b, double tolerance = 1e-9) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!near(a[i], b[i], tolerance)) return false;
    return true;
}

void finding_a_minimum(Checks& checks) {
    checks.section("1. Finding a minimum");
    const Curve groups = [](double x) { return 10000 / x + x; };
    checks.report("10, 100 and 1,000 groups: 1,010, 200 and 1,010 comparisons",
                  near(groups(10), 1010) && near(groups(100), 200) && near(groups(1000), 1010));
    int best = 1;
    for (int x = 1; x <= 10000; ++x)
        if (groups(x) < groups(best)) best = x;
    checks.report("trying all numbers of groups finds 100 too", best == 100);
    bool rule = true, identity = true;
    Generator rng(0);
    for (int i = 0; i < 200; ++i) {
        const double a = rng.uniform(0.1, 50), b = rng.uniform(0.1, 50), x = std::sqrt(a / b), u = rng.uniform(0, 9),
                     v = rng.uniform(0, 9);
        const Curve f = [&](double z) { return a / z + b * z; };
        rule &= near(argmin(f, 0.01, 100), x, 1e-4) && near(f(x), 2 * std::sqrt(a * b), 1e-9) &&
                near(a / x, b * x, 1e-9) && near(slope(f, x), 0, 1e-4);
        identity &= near((u + v) * (u + v), (u - v) * (u - v) + 4 * u * v, 1e-9) && (u + v) / 2 >= std::sqrt(u * v);
    }
    checks.report("the square-root rule for 200 random a and b: place, cost 2√(ab), equal parts, slope 0", rule);
    checks.report("(u + v)² = (u − v)² + 4uv, and the average is at least √(uv)", identity);
    const auto saves = [](double x) { return 10000 / (x * x); };
    checks.report("one more group saves 4, 1 and a quarter at 50, 100 and 200 groups",
                  near(saves(50), 4) && near(saves(100), 1) && near(saves(200), 0.25) &&
                      near(10000.0 / 50 - 10000.0 / 51, 4, 0.1));
    checks.report("with at most 64 groups, 64 is best", near(argmin(groups, 1, 64), 64, 1e-6));
    const auto bloom = [](double k) { return std::pow(1 - std::exp(-k / 10), k); };
    int k = 1;
    for (int i = 1; i <= 40; ++i)
        if (bloom(i) < bloom(k)) k = i;
    checks.report("Bloom filter with 10 bits per key: 7 hash functions, 0.82%", k == 7 && near(bloom(7), 0.0082, 5e-5));
    checks.report("the other values of the table", near(bloom(1), 0.095, 5e-4) && near(bloom(4), 0.0118, 5e-5) &&
                                                       near(bloom(6), 0.0084, 5e-5) && near(bloom(8), 0.0085, 5e-5) &&
                                                       near(bloom(10), 0.0102, 5e-5) && near(bloom(15), 0.0227, 5e-5));
    const Curve worst = [](double guess) { return std::max((guess - 40) / 40, (60 - guess) / 60); };
    checks.report("one answer for 40 to 60 ms: 48, wrong by 20% at both ends",
                  near(argmin(worst, 40, 60), 48, 1e-4) && near(worst(48), 0.2) && near(8 / 40.0, 12 / 60.0));
    const Curve snapshots = [](double n) { return 50 / n + n / 2; };
    checks.report("snapshots: every 10 events, cost 10; every 20 events: 12.5",
                  near(argmin(snapshots, 1, 100), 10, 1e-4) && near(snapshots(10), 10) && near(snapshots(20), 12.5));
}

void gradient_descent(Checks& checks) {
    checks.section("2. Gradient descent and the step size");
    checks.report("loss w², rate 0.25: 4, 2, 1, 0.5", same(descend(2, 0.25, 4, 3), {4, 2, 1, 0.5}));
    checks.report("rate 0.5: one step; rate 0.75: 4, −2, 1, −0.5",
                  same(descend(2, 0.5, 4, 3), {4, 0, 0, 0}) && same(descend(2, 0.75, 4, 3), {4, -2, 1, -0.5}));
    checks.report("rate 1: 4, −4, 4, −4; rate 1.25: 4, −6, 9, −13.5",
                  same(descend(2, 1, 4, 3), {4, -4, 4, -4}) && same(descend(2, 1.25, 4, 3), {4, -6, 9, -13.5}));
    bool limit = true, power = true;
    for (double a = 0.5; a < 20; a *= 1.7)
        for (double part = 0.05; part < 2.6; part += 0.1) {
            const double end = std::abs(descend(a, part / a, 1, 400).back());
            limit &= part < 2 ? end < 1e-6 : end > 1e3;
            power &= close(descend(a, part / a, 3, 20).back(), std::pow(1 - part, 20) * 3, 1e-9) ||
                     std::abs(1 - part) < 1e-9;
        }
    checks.report("it arrives exactly when η < 2/a (6 curvatures, 26 rates each)", limit);
    checks.report("after t steps: (1 − ηa)^t · w₀", power);

    // Three losses that are not parabolas; `a` is the largest curvature.
    const std::vector<std::pair<Curve, double>> shapes = {{[](double w) { return std::log(std::cosh(w)); }, 1.0},
                                                          {[](double w) { return std::sqrt(1 + w * w); }, 1.0},
                                                          {[](double w) { return w * w / 2 + std::cos(w); }, 2.0}};
    bool falls = true, flat = true;
    for (const auto& [f, a] : shapes)
        for (double part = 0.1; part < 1.95; part += 0.2)
            for (const double start : {-5.0, -0.7, 0.4, 3.0}) {
                double w = start;
                const double eta = part / a;
                for (int t = 0; t < 4000; ++t) {
                    const double g = slope(f, w), next = w - eta * g;
                    falls &= f(w) - f(next) >= eta * g * g * (1 - eta * a / 2) - 1e-9;
                    w = next;
                }
                flat &= std::abs(slope(f, w)) < 1e-3;
            }
    checks.report("other shapes: each step lowers the loss by at least ηg²(1 − ηa/2)", falls);
    checks.report("and gradient descent ends in a flat place", flat);
    double far = 0, after_1000 = 0;
    for (int t = 1; t <= 100000; ++t) {
        far += std::exp(-far);  // the loss e^(−w) with η = 1
        if (t == 1000) after_1000 = far;
    }
    checks.report("e^(−w): the slope goes to 0, but the weight moves on for ever",
                  after_1000 > 6.9 && far > 11.5 && std::exp(-far) < 1e-5);
    checks.report("the test in the text: g = 8, d = 2, the loss falls by 12, from 16 to 4",
                  near(2 * (8 - 2), 12) && near(4 * 4 - 2 * 2, 12));
    const auto mlp = [](double lr) {
        const double a = descend(1, lr, -4.5, 25).back(), b = descend(10, lr, 1.2, 25).back();
        return 0.5 * (a * a + 10 * b * b);
    };
    const double start = 0.5 * (4.5 * 4.5 + 10 * 1.2 * 1.2);
    checks.report(
        "the mlp picture: from 17 to 83 with 0.205, to almost 0 with 0.15, slowly with 0.02",
        near(start, 17.3, 0.05) && near(mlp(0.205), 82.6, 0.05) && mlp(0.15) < 0.01 && near(mlp(0.02), 3.7, 0.05),
        f("{:.1f} {:.4f} {:.1f}", mlp(0.205), mlp(0.15), mlp(0.02)));
    checks.report("condition number 1,000: the flat weight needs thousands of steps",
                  std::log(100) / -std::log(1 - 0.002) > 2000);
    checks.report("Newton: slope / curvature arrives in one step", near(3.7 - (5 * 3.7) / 5, 0));
    const double jump = std::tanh(1.2) * std::cosh(1.2) * std::cosh(1.2);  // slope / curvature of ln cosh w at 1.2
    checks.report("on ln cosh the full step from 1.2 jumps across the valley and lands higher; half of it lands lower",
                  1.2 - jump < -1.2 && std::abs(1.2 - jump / 2) < 1.2);
    checks.report("your turn: 3w² with 0.3 gives 2, −1.6, 1.28, and the limit is 0.33",
                  same(descend(6, 0.3, 2, 2), {2, -1.6, 1.28}) && near(2 / 6.0, 0.33, 5e-3));
}

void bowls_and_saddles(Checks& checks) {
    checks.section("3. Bowls, saddles and flat regions");
    const auto L = [](double a, double b) { return 0.5 * (a * b - 1) * (a * b - 1); };
    const auto dA = [&](double a, double b) { return slope([&](double x) { return L(x, b); }, a); };
    const auto dB = [&](double a, double b) { return slope([&](double x) { return L(a, x); }, b); };
    bool formula = true;
    for (double a = -2; a <= 2; a += 0.5)
        for (double b = -2; b <= 2; b += 0.5)
            formula &= near(dA(a, b), (a * b - 1) * b, 1e-6) && near(dB(a, b), (a * b - 1) * a, 1e-6);
    checks.report("dA = (AB − 1)B and dB = (AB − 1)A", formula);
    checks.report("the table: losses 0.5, 0.5, 0 and slopes (0, 0), (0, −1), (0, 0)",
                  near(L(0, 0), 0.5) && near(L(1, 0), 0.5) && near(L(1, 1), 0) && near(dA(0, 0), 0, 1e-9) &&
                      near(dB(0, 0), 0, 1e-9) && near(dA(1, 0), 0, 1e-9) && near(dB(1, 0), -1, 1e-6));
    checks.report("around (0, 0): 0.28 in one direction, 0.78 in the other",
                  near(L(0.5, 0.5), 0.28, 2e-3) && near(L(0.5, -0.5), 0.78, 2e-3));
    checks.report("the curvature is −1 along A = B and +1 along A = −B, so it is a saddle",
                  near(curvature([&](double t) { return L(t / std::sqrt(2), t / std::sqrt(2)); }, 0), -1, 1e-3) &&
                      near(curvature([&](double t) { return L(t / std::sqrt(2), -t / std::sqrt(2)); }, 0), 1, 1e-3));
    const auto first_below = [&](double a, double b, double goal) {
        for (int t = 0; t <= 5000; ++t) {
            if (L(a, b) < goal) return t;
            const double e = a * b - 1, da = e * b, db = e * a;
            a -= 0.1 * da;
            b -= 0.1 * db;
        }
        return -1;
    };
    checks.report("from (0, 0) nothing moves; from (1, 0) the loss is below 0.01 after 13 steps",
                  first_below(0, 0, 0.4999) == -1 && first_below(1, 0, 0.01) == 13);
    checks.report("from (0.001, 0.001): below 0.45 after 58 steps, below 0.01 after 81",
                  first_below(0.001, 0.001, 0.45) == 58 && first_below(0.001, 0.001, 0.01) == 81);
    checks.report("a start on the line A = −B runs into the saddle and stays there",
                  first_below(0.5, -0.5, 0.501) > 0 && first_below(0.5, -0.5, 0.4999) == -1);
    checks.report("not convex: halfway between (1, 1) and (−1, −1) the loss is 0.5, not 0",
                  L(0, 0) > (L(1, 1) + L(-1, -1)) / 2);
    bool convex = true;
    for (double u = -3; u <= 3; u += 0.25)
        for (double v = -3; v <= 3; v += 0.25)
            convex &= std::pow((u + v) / 2, 2) <= (u * u + v * v) / 2 + 1e-12 &&
                      std::exp((u + v) / 2) <= (std::exp(u) + std::exp(v)) / 2 + 1e-12;
    checks.report("w² and e^w are convex: halfway is never above the average", convex);
    bool flat = true;
    for (const double c : {0.3, 0.5, 1.2, 2.0, 5.0})
        flat &= near((7 / (c * std::sqrt(7 / 3.0)) + 3 * c * std::sqrt(7 / 3.0)) / (2 * std::sqrt(21.0)),
                     (c + 1 / c) / 2, 1e-12);
    checks.report("c times the best x costs (c + 1/c)/2 times the lowest cost: 2 → 25% more, 1.2 → 1.7% more",
                  flat && near((2 + 0.5) / 2, 1.25) && near((1.2 + 1 / 1.2) / 2, 1.017, 5e-4));
    const Curve bloom = [](double k) { return std::pow(1 - std::exp(-k / 10), k); };
    checks.report("5, 7 and 9 hash functions: 0.94%, 0.82%, 0.91%",
                  near(bloom(5), 0.0094, 5e-5) && near(bloom(7), 0.0082, 5e-5) && near(bloom(9), 0.0091, 5e-5));
    const double best = argmin(bloom, 1, 20);
    checks.report("near the minimum: f(x* + Δ) ≈ f(x*) + ½ f''(x*) Δ²",
                  near(bloom(best + 0.5), bloom(best) + 0.5 * curvature(bloom, best) * 0.25, 1e-5));
    const Curve w4 = [](double w) { return std::pow(w, 4) - 2 * w * w; };
    const auto end = [&](double w) {
        for (int t = 0; t < 2000; ++t) w -= 0.05 * (4 * w * w * w - 4 * w);
        return w;
    };
    checks.report("your turn: slope 0 at −1, 0 and 1, loss −1, 0, −1; 0.1 ends at 1 and −0.1 at −1",
                  near(slope(w4, -1), 0, 1e-6) && near(slope(w4, 0), 0, 1e-6) && near(slope(w4, 1), 0, 1e-6) &&
                      near(w4(1), -1) && near(w4(-1), -1) && near(slope(w4, 0.1), -0.4, 5e-3) && near(end(0.1), 1) &&
                      near(end(-0.1), -1));
}

void stochastic_gradients(Checks& checks) {
    checks.section("4. Stochastic gradients");
    const Numbers g = {7, 5, 3, 1};  // w − x at w = 8
    Numbers batches;
    for (int i = 0; i < 4; ++i)
        for (int j = i + 1; j < 4; ++j)
            batches.push_back((g[static_cast<std::size_t>(i)] + g[static_cast<std::size_t>(j)]) / 2);
    checks.report("the six batches: 6, 5, 4, 4, 3, 2, on average 4",
                  same(batches, {6, 5, 4, 4, 3, 2}) && near(average(batches), average(g)) && near(average(g), 4));
    checks.report("variance 5 for one, 5/2 with putting back, 10/6 without",
                  near(variance(g), 5) && near(variance(batches), 10 / 6.0) &&
                      near(variance(batches), 5.0 / 2 * (4 - 2) / (4 - 1)));
    Numbers with_repeats;
    for (const double a : g)
        for (const double b : g) with_repeats.push_back((a + b) / 2);
    checks.report("all 16 batches with putting back: average 4, variance 2.5",
                  near(average(with_repeats), 4) && near(variance(with_repeats), 2.5));

    const Regression data;
    const ArrD start({Regression::INPUTS, 1}), exact = data.gradient(start);
    Generator rng(3);
    ArrD mean_of_batches({Regression::INPUTS, 1});
    std::vector<Numbers> error(3);
    const int runs = 4000;
    const std::vector<i64> sizes = {8, 32, 128};
    for (int r = 0; r < runs; ++r)
        for (std::size_t s = 0; s < 3; ++s) {
            const ArrD b =
                data.batch_gradient(start, rng.integers(0, Regression::EXAMPLES, static_cast<std::size_t>(sizes[s])));
            if (s == 1) mean_of_batches += b / static_cast<double>(runs);
            error[s].push_back(b[0] - exact[0]);
        }
    checks.report("10,000 examples: the average of 4,000 batches of 32 is the exact gradient",
                  max_abs_diff(mean_of_batches, exact) < 0.03,
                  f("largest difference {:.3f}", max_abs_diff(mean_of_batches, exact)));
    checks.report(
        "4 times the batch, half the noise",
        close(std_dev(error[0]) / std_dev(error[1]), 2, 0.06) && close(std_dev(error[1]) / std_dev(error[2]), 2, 0.06),
        f("{:.3f} {:.3f} {:.3f}", std_dev(error[0]), std_dev(error[1]), std_dev(error[2])));
    ArrD small = start, large = start;
    const double lowest = data.loss(data.best), first = data.loss(start) - lowest;
    for (int t = 0; t < 312; ++t) small -= data.batch_gradient(small, rng.integers(0, Regression::EXAMPLES, 32)) * 0.1;
    large -= data.gradient(large);
    checks.report("after 10,000 examples: one exact step leaves 32% of the excess loss, 312 small batches less than 1%",
                  near((data.loss(large) - lowest) / first, 0.32, 0.01) && data.loss(small) - lowest < 0.01 * first,
                  f("{:.2f} and {:.4f}", (data.loss(large) - lowest) / first, (data.loss(small) - lowest) / first));
    checks.report("a million examples are 31,250 batches of 32", 1000000 / 32 == 31250);
    checks.report("adding the gradients of 4 parts gives 4 times the average", near((6 + 5 + 4 + 3) / 4.0 * 4, 18));

    // Policy gradient: the slope of the average reward p·r1 + (1−p)·r2, listed and sampled.
    const auto by_logs = [](double p, double r1, double r2) {
        return p * r1 * (1 / p) + (1 - p) * r2 * (-1 / (1 - p));
    };
    checks.report("policy gradient: Σ π r (ln π)' is the slope of the average reward",
                  near(by_logs(0.25, 1, 0), 1) &&
                      near(by_logs(0.6, 5, 2), slope([](double p) { return p * 5 + (1 - p) * 2; }, 0.6), 1e-6) &&
                      near(0.25 * (1 / 0.25), 1));
    double sampled = 0;
    for (int i = 0; i < 200000; ++i) sampled += rng.random() < 0.25 ? 4.0 / 200000 : 0;
    checks.report("200,000 random answers estimate it", near(sampled, 1, 0.03), f("{:.3f}", sampled));
    checks.report("your turn: 8/√64 = 1, and 256 examples for half of it",
                  near(8 / std::sqrt(64), 1) && near(8 / std::sqrt(256), 0.5));
}

void momentum_and_adam(Checks& checks) {
    checks.section("5. Momentum and Adam");
    const auto velocity = [](const std::function<double(int)>& g, int steps) {
        Numbers w = {0}, all;
        Memory s;
        for (int t = 0; t < steps; ++t) {
            momentum(w, {g(t)}, s, 0.1);
            all.push_back(s.v[0]);
        }
        return all;
    };
    const Numbers steady = velocity([](int) { return 1.0; }, 200),
                  zigzag = velocity([](int t) { return t % 2 ? -1.0 : 1.0; }, 200);
    checks.report("velocity with equal gradients: 1, 1.9, 2.71, 3.44, … 10",
                  same({steady[0], steady[1], steady[2], steady[3], steady.back()}, {1, 1.9, 2.71, 3.439, 10}, 1e-6));
    checks.report("velocity with a zig-zag: 1, −0.1, 0.91, −0.18, … ±0.53",
                  same({zigzag[0], zigzag[1], zigzag[2], zigzag[3], std::abs(zigzag.back())},
                       {1, -0.1, 0.91, -0.181, 1 / 1.9}, 1e-6) &&
                      near(1 / 1.9, 0.53, 5e-3));

    Numbers w = {0, 0};
    Memory s;
    adam(w, {2, 0.002}, s, 1);
    checks.report("Adam, step 1: m = 0.2, v = 0.004, step 1",
                  near(s.m[0], 0.2) && near(s.v[0], 0.004) && near(w[0], -1, 1e-6));
    checks.report("a gradient 1,000 times smaller makes the same step", near(w[1], w[0], 1e-5));
    const Numbers before = w;
    adam(w, {4, 0.004}, s, 1);
    const double m_hat = s.m[0] / (1 - 0.81), v_hat = s.v[0] / (1 - 0.999 * 0.999);
    checks.report("step 2: m = 0.58, m̂ = 3.053, v = 0.02, v̂ = 10, step 0.965",
                  near(s.m[0], 0.58) && near(m_hat, 3.053, 5e-4) && near(s.v[0], 0.02, 5e-5) && near(v_hat, 10, 0.05) &&
                      near(before[0] - w[0], 0.965, 5e-4) && near(3.053 / std::sqrt(10), 0.965, 5e-4) &&
                      near(before[1] - w[1], 0.965, 5e-4));
    checks.report("without the hats the first step would be 3.2 learning rates",
                  near(0.2 / std::sqrt(0.004), 3.2, 0.05));

    // autograd/optim.hpp moves both corrections into the step size; the result is the same.
    Generator rng(2);
    Numbers a = {1, -2, 0.5}, b = a;
    Memory ma;
    Numbers M(3), V(3);
    double farthest = 0, weights_m = 0, weights_v = 0, direct = 0;
    Numbers history;
    for (int t = 1; t <= 300; ++t) {
        const Numbers g = {rng.normal(0, 5), rng.normal(0.01, 0.01), rng.normal(-1, 3)};
        adamw(a, g, ma, 0.01, 0.1);
        const double c1 = 1 - std::pow(0.9, t), c2 = 1 - std::pow(0.999, t);
        for (std::size_t i = 0; i < 3; ++i) {
            b[i] *= 1 - 0.01 * 0.1;
            M[i] = 0.9 * M[i] + 0.1 * g[i];
            V[i] = 0.999 * V[i] + 0.001 * g[i] * g[i];
            b[i] -= 0.01 / c1 * M[i] / (std::sqrt(V[i]) / std::sqrt(c2) + 1e-8);
            farthest = worse(farthest, std::abs(a[i] - b[i]));
        }
        history.push_back(g[0]);
    }
    checks.report("our AdamW and the form of autograd/optim.hpp give the same weights for 300 steps", farthest < 1e-12,
                  f("{:.1e}", farthest));
    for (std::size_t k = 0; k < history.size(); ++k) {
        const double old = static_cast<double>(history.size() - 1 - k), am = 0.1 * std::pow(0.9, old);
        weights_m += am;
        weights_v += 0.001 * std::pow(0.999, old);
        direct += am * history[k];
    }
    checks.report("m written out: weights 0.1 · 0.9^k that add up to 1 − 0.9^t",
                  near(direct, ma.m[0], 1e-12) && near(weights_m, 1 - std::pow(0.9, 300), 1e-12) &&
                      near(weights_v, 1 - std::pow(0.999, 300), 1e-12));
    checks.report("m needs about 30 steps, v thousands",
                  1 - std::pow(0.9, 30) > 0.95 && 1 - std::pow(0.999, 1000) < 0.65 && 1 - std::pow(0.999, 5000) > 0.99);

    Numbers scaled = {0}, plain = {0};
    Memory m1, m2;
    bool cancels = true;
    for (int t = 0; t < 100; ++t) {
        const double g = rng.normal(0.3, 1), x = plain[0], y = scaled[0];
        adam(plain, {g}, m1, 0.01);
        adam(scaled, {1000 * g}, m2, 0.01);
        cancels &= near(plain[0] - x, scaled[0] - y, 1e-8);
    }
    checks.report("1,000 times larger gradients, the same steps", cancels);

    const auto after_silence = [](int k) { return (1 - std::pow(0.9, k)) / std::sqrt(1 - std::pow(0.999, k)); };
    int longest = 1;
    for (int k = 1; k < 1000; ++k)
        if (after_silence(k) > after_silence(longest)) longest = k;
    Numbers quiet = {0};
    Memory mq;
    for (int t = 0; t < 40000; ++t) adam(quiet, {0}, mq, 1);
    double step = 0;
    for (int t = 0; t < 12; ++t) {
        const double x = quiet[0];
        adam(quiet, {1}, mq, 1);
        step = x - quiet[0];
    }
    checks.report("after a long silence the 12th step is 6.6 learning rates long, and that is the longest",
                  longest == 12 && near(after_silence(12), 6.6, 0.05) && near(step, after_silence(12), 1e-3),
                  f("{:.2f}", step));
    checks.report("too long for the first 1,000 steps", after_silence(1000) > 1.2 && after_silence(5000) < 1.01);

    Numbers ada = {0}, cnn = {3}, ours = {3};
    Memory mg, mo;
    Numbers steps;
    double v = 0;
    bool same_momentum = true;
    for (int t = 0; t < 3; ++t) {
        const double x = ada[0];
        adagrad(ada, {4}, mg, 1);
        steps.push_back(x - ada[0]);
    }
    for (int t = 0; t < 50; ++t) {
        const double g = rng.normal(0, 1);
        momentum(ours, {g}, mo, 0.05);
        v = 0.9 * v - 0.05 * g;
        cnn[0] += v;
        same_momentum &= near(ours[0], cnn[0], 1e-12);
    }
    checks.report("AdaGrad with equal gradients: 1, 0.71, 0.58", same(steps, {1, 0.71, 0.58}, 5e-3));
    checks.report("the two ways to write momentum make the same steps", same_momentum);

    const std::vector<Optimizer> all = optimizers();
    const auto steps_in = [&](double ratio, std::size_t which) {
        Valley valley;
        valley.ratio = ratio;
        return best_rate(all[which], valley, valley.point(-10, 1)).steps;
    };
    checks.report("the valley with ratio 100: SGD 195 steps, momentum 59, Adam 57",
                  std::abs(steps_in(100, 0) - 195) <= 2 && std::abs(steps_in(100, 1) - 59) <= 2 &&
                      std::abs(steps_in(100, 3) - 57) <= 2,
                  f("{} {} {}", steps_in(100, 0), steps_in(100, 1), steps_in(100, 3)));
    checks.report("ratio 1,000: SGD 1,134, momentum 81",
                  std::abs(steps_in(1000, 0) - 1134) <= 5 && std::abs(steps_in(1000, 1) - 81) <= 3,
                  f("{} {}", steps_in(1000, 0), steps_in(1000, 1)));

    const auto finer = [&](std::size_t which, int from, int to) {
        const Valley valley;
        int best = 1000;
        for (int k = from; k <= to; ++k)
            best = std::min(
                best, steps_needed(all[which], valley, valley.point(-10, 1), std::pow(10.0, k / 1000.0), 1e-3, 300));
        return best;
    };
    const int sgd_steps = finer(0, -1720, -1700), momentum_steps = finer(1, -2400, -2340),
              adam_steps = finer(3, -70, -20);
    checks.report(
        "a finer search near the best rates: 157, 56 and 54 steps",
        std::abs(sgd_steps - 157) <= 1 && std::abs(momentum_steps - 56) <= 1 && std::abs(adam_steps - 54) <= 1,
        f("{} {} {}", sgd_steps, momentum_steps, adam_steps));

    // The proof about momentum: inside the band every direction shrinks by √μ per step.
    const double mu = 0.9, low = std::pow(1 - std::sqrt(mu), 2), high = std::pow(1 + std::sqrt(mu), 2);
    bool band = true;
    for (double x = low * 1.05; x < high * 0.99; x *= 1.3) {
        double older = 1, old = 1 - x;  // w0 and w1 for η = 1 and the curvature x
        Numbers p = {1};
        Memory mm;
        momentum(p, {x * p[0]}, mm, 1, mu);
        band &= near(p[0], old, 1e-12);
        for (int t = 2; t <= 400; ++t) {
            const double next = (1 + mu - x) * old - mu * older;
            older = old;
            old = next;
            momentum(p, {x * p[0]}, mm, 1, mu);
            band &= near(p[0], next, 1e-9);
        }
        // w² − (sum) w w' + μ w'² is multiplied by exactly μ in every step, so the size falls like √μ
        const double left = old * old - (1 + mu - x) * old * older + mu * older * older,
                     first = (1 - x) * (1 - x) - (1 + mu - x) * (1 - x) + mu;
        band &= close(left, first * std::pow(mu, 399), 1e-6);
    }
    checks.report("momentum: every curvature in the band shrinks by √0.9 = 0.95 per step",
                  band && near(std::sqrt(mu), 0.95, 5e-3));
    checks.report("the band goes from 0.0026 to 3.8, a ratio of 1,400",
                  near(low, 0.0026, 5e-5) && near(high, 3.8, 5e-3) && near(high / low, 1400, 50));
    checks.report("plain gradient descent would manage 0.999 there", near((1400.0 - 1) / (1400 + 1), 0.999, 5e-4));
    Numbers first = {1};
    Memory mf;
    adam(first, {-0.5}, mf, 0.01);
    checks.report("your turn: the weight grows by 0.01; momentum 0.99 gives 100 times",
                  near(first[0], 1.01, 1e-8) && near(1 / (1 - 0.99), 100));
}

void schedules(Checks& checks) {
    checks.section("6. Learning-rate schedules");
    Numbers constant, falling;
    double a = 0, b = 0;
    for (int t = 1; t <= 8; ++t) {
        const double x = Numbers{7, 1, 5, 3}[static_cast<std::size_t>((t - 1) % 4)];
        constant.push_back(a -= 0.5 * (a - x));
        falling.push_back(b -= (b - x) / t);
    }
    checks.report("constant 0.5: 3.5, 2.25, 3.63, 3.31, 5.16, 3.08, 4.04, 3.52",
                  same(constant, {3.5, 2.25, 3.63, 3.31, 5.16, 3.08, 4.04, 3.52}, 5.1e-3));
    checks.report("1/t: 7, 4, 4.33, 4, 4.6, 4, 4.14, 4, the average so far",
                  same(falling, {7, 4, 4.33, 4, 4.6, 4, 4.14, 4}, 5e-3));
    checks.report("mini-GPT: 0.0015 in step 50, 0.003 in step 100, 0.00165 halfway, 0.0003 at the end",
                  near(lr_at(49, 0.003, 100, 2000), 0.0015) && near(lr_at(99, 0.003, 100, 2000), 0.003) &&
                      near(lr_at(1050, 0.003, 100, 2000), 0.00165, 1e-9) &&
                      near(lr_at(2000, 0.003, 100, 2000), 0.0003, 1e-9));
    bool formula = true;
    for (int s = 100; s <= 2000; s += 7) {
        const double p = (s - 100) / 1900.0;
        formula &= near(lr_at(s, 1, 100, 2000), 0.1 + 0.9 * (1 + std::cos(std::numbers::pi * p)) / 2, 1e-12) &&
                   near(lr_at(s, 1, 100, 2000, 0), 0.5 * (1 + std::cos(std::numbers::pi * p)), 1e-12);
    }
    checks.report("the cosine formulas", formula);
    bool noise = true;
    for (const double eta : {0.05, 0.1, 0.5})
        noise &= close(typical_distance([&](int) { return eta; }, 4, 600, 6000, 1).back(),
                       std::sqrt(eta / (2 - eta) * 5), 0.03);
    checks.report("the noise that stays: V = η/(2 − η) · σ² (rates 0.05, 0.1, 0.5)", noise);
    checks.report("η = 0.1 and σ² = 5: a typical distance of 0.51",
                  near(std::sqrt(0.1 / 1.9 * 5), 0.51, 5e-3) && near(variance(DATA), 5));
    const double large = typical_distance([](int) { return 0.1; }, 20, 200, 6000, 0).back(),
                 small = typical_distance([](int) { return 0.02; }, 20, 200, 6000, 1).back(),
                 both = typical_distance([](int t) { return lr_at(t, 0.1, 10, 200); }, 20, 200, 6000, 2).back();
    checks.report("after 200 steps: constant 0.1 → 0.51, constant 0.02 → 0.36, schedule → 0.22",
                  close(large, 0.51, 0.04) && close(small, 0.36, 0.04) && close(both, 0.22, 0.04),
                  f("{:.2f} {:.2f} {:.2f}", large, small, both));

    // A weight whose gradient is only noise: Adam's first step is a full one, later ones are short.
    Generator rng(4);
    double first = 0, later = 0;
    const int runs = 4000;
    for (int r = 0; r < runs; ++r) {
        Numbers w = {0};
        Memory s;
        for (int t = 1; t <= 300; ++t) {
            const double x = w[0];
            adam(w, {rng.standard_normal()}, s, 1);
            if (t == 1) first += std::pow(w[0] - x, 2) / runs;
            if (t == 300) later += std::pow(w[0] - x, 2) / runs;
        }
    }
    checks.report(
        "Adam on pure noise: the first step is 1 learning rate, later ones 0.23",
        near(std::sqrt(first), 1, 1e-5) && near(std::sqrt(later), 0.23, 0.01) && near(std::sqrt(0.1 / 1.9), 0.23, 5e-3),
        f("{:.3f}", std::sqrt(later)));
    // Linear scaling on ½(w − x)²: k small steps against one step with k times the batch and rate.
    double many = 8, one = 8;
    for (const double x : DATA) many -= 0.01 * (many - x);
    one -= 4 * 0.01 * (one - 4);
    checks.report("linear scaling: 4 steps with rate 0.01 ≈ 1 step with 4 times the batch and rate",
                  near(many, one, 0.01) && !near(8 - 0.01 * 4, many, 0.05), f("{:.3f} and {:.3f}", many, one));
    const auto turn = [](int step) { return lr_at(step - 1, 0.004, 100, 1100, 0); };
    checks.report("your turn: 0.001, 0.004, 0.002 and 0", near(turn(25), 0.001) && near(turn(100), 0.004) &&
                                                              near(turn(601), 0.002, 1e-9) &&
                                                              near(turn(1101), 0, 1e-12));
}

void regularisation(Checks& checks) {
    checks.section("7. Regularisation");
    const auto error = [](double c) { return ((c * 1 - 2) * (c * 1 - 2) + (c * 3 - 2) * (c * 3 - 2)) / 2; };
    checks.report("the table: errors 1, 0.8 and 1.25",
                  near(error(1), 1) && near(error(0.8), 0.8) && near(error(0.5), 1.25) && near(0.8 * 2, 1.6));
    bool parts = true, always = true;
    for (const double theta : {-3.0, 0.2, 1.0, 2.0, 10.0})
        for (const double s : {0.1, 1.0, 4.0}) {
            const auto E = [&](double c) {
                return (std::pow(c * (theta + s) - theta, 2) + std::pow(c * (theta - s) - theta, 2)) / 2;
            };  // noise ±s
            for (double c = 0; c <= 1.2; c += 0.1)
                parts &= near(E(c), (1 - c) * (1 - c) * theta * theta + c * c * s * s, 1e-9);
            const double best = theta * theta / (theta * theta + s * s);
            always &=
                near(slope(E, 1), 2 * s * s, 1e-4) && best < 1 && near(argmin(E, 0, 1.5), best, 1e-3) && E(best) < E(1);
        }
    checks.report("error = bias² + variance for 15 pairs of truth and noise", parts);
    checks.report("the slope at c = 1 is 2s², so a little shrinking always helps; best c = θ²/(θ² + s²)", always);
    const Curve total = [](double w) { return 0.5 * 9 * (w - 2) * (w - 2) + 0.5 * 1 * w * w; };
    checks.report("the best weight is a/(a + λ) · ŵ: 90% for a = 9, 9% for a = 0.1",
                  near(argmin(total, -5, 5), 0.9 * 2, 1e-4) && near(9 / 10.0, 0.9) && near(0.1 / 1.1, 0.09, 1e-3));
    checks.report("the slope of ½λw² is λw", near(slope([](double w) { return 0.5 * 0.3 * w * w; }, 5), 1.5, 1e-6));
    const auto stopped = [](double a) {
        return 1 - descend(a, 0.1, 1, 10).back();
    };  // the share of the way from 0 to ŵ
    checks.report("early stopping after 10 steps: 100%, 65%, 10%",
                  near(stopped(9), 1, 5e-3) && near(stopped(1), 0.65, 5e-3) && near(stopped(0.1), 0.10, 5e-3));

    Generator rng(5);
    const double p = 0.25;
    checks.report("dropout with p = 0.25 turns 3 into 0 or 4: average 3, variance 3",
                  near(0.75 * 4, 3) && near(0.75 * 16 - 9, 3) && near(p / (1 - p) * 9, 3));
    const Numbers w = {0.5, -1.2, 2}, x = {1, 2, -0.7};
    double exact = 0, sum = 0, price = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        sum += w[i] * x[i];
        price += p / (1 - p) * w[i] * w[i] * x[i] * x[i];
    }
    for (int mask = 0; mask < 8; ++mask) {
        double q = 1, out = 0;
        for (int i = 0; i < 3; ++i) {
            const bool keep = mask >> i & 1;
            q *= keep ? 1 - p : p;
            out += keep ? w[static_cast<std::size_t>(i)] * x[static_cast<std::size_t>(i)] / (1 - p) : 0;
        }
        exact += q * (out - 1) * (out - 1);
    }
    checks.report("the average squared loss with dropout = the loss + p/(1 − p) Σ w²x² (all 8 masks)",
                  near(exact, (sum - 1) * (sum - 1) + price, 1e-12));

    Numbers decoupled = {10, 1}, coupled = {10, 1};
    Memory m1, m2;
    adamw(decoupled, {0, 0}, m1, 0.1, 0.1);
    adam(coupled, {0.1 * 10, 0.1 * 1}, m2, 0.1);
    checks.report("AdamW: 9.9 and 0.99; Adam with L2: 9.9 and 0.9",
                  same(decoupled, {9.9, 0.99}, 1e-9) && same(coupled, {9.9, 0.9}, 1e-6));

    const NoisyCurve sample(4);
    const ArrD wild = sample.fit(0), calm = sample.fit(0.01);
    checks.report("ten weights through ten points: no error there, but 0.87 on new points; λ = 0.01: 0.21 and 0.19",
                  sample.training_error(wild) < 1e-6 && near(NoisyCurve::new_error(wild), 0.87, 5e-3) &&
                      near(sample.training_error(calm), 0.21, 5e-3) && near(NoisyCurve::new_error(calm), 0.19, 5e-3));
    checks.report("the largest weight: 345 without the penalty", near(max(abs(wild)), 345, 0.5) && max(abs(calm)) < 3,
                  f("{:.1f} and {:.1f}", max(abs(wild)), max(abs(calm))));
    int better = 0;
    double grows = 0;
    for (u64 seed = 1; seed <= 200; ++seed) {
        const NoisyCurve c(seed);
        better += NoisyCurve::new_error(c.fit(0.01)) < NoisyCurve::new_error(c.fit(1e-9));
        grows += c.training_error(c.fit(0.01)) > c.training_error(c.fit(1e-9)) &&
                 NoisyCurve::new_error(c.fit(100)) > NoisyCurve::new_error(c.fit(0.01));
    }
    checks.report("the penalty helps on new points in at least 95% of 200 samples", better >= 190,
                  f("{} of 200", better));
    checks.report("the error on the ten points always grows, and too much penalty is worse again", grows >= 198,
                  f("{:.0f} of 200", grows));
    Numbers decay = {5};
    sgd(decay, {2 + 0.5 * 5}, 0.1);
    checks.report("your turn: 5 → 4.55, in one formula or in two",
                  near(decay[0], 4.55) && near(5 * (1 - 0.1 * 0.5) - 0.1 * 2, 4.55));
}

void starting_weights(Checks& checks) {
    checks.section("8. Starting weights");
    TinyNet equal = TinyNet::all_equal(0.5), zeros = TinyNet::all_equal(0), random = TinyNet::random(0);
    bool twins = true, still = true;
    for (int t = 0; t < 3000; ++t) {
        equal.step(0.2);
        zeros.step(0.2);
        twins &= equal.twins();
        for (const auto& neuron : zeros.w)
            for (const double a : neuron) still &= a == 0;
    }
    random.train(3000);
    checks.report(
        "equal weights stay equal for 3,000 steps: 1.75, 1.75, loss 0.335",
        twins && near(equal.w[0][0], 1.75, 5e-3) && near(equal.w[1][1], 1.75, 5e-3) && near(equal.loss(), 0.335, 5e-4));
    TinyNet apart = TinyNet::all_equal(0.5);
    apart.v[1] = -0.3;
    apart.train(3000);
    checks.report("equal input weights but different output weights: the neurons separate and learn XOR",
                  !apart.twins() && apart.loss() < 1e-12);
    checks.report("zeros never move: loss 0.5", still && near(zeros.loss(), 0.5));
    checks.report("random weights learn XOR: 1.28, 1.28 and 1.00, 1.00, loss 0",
                  near(random.w[0][0], 1.28, 6e-3) && near(random.w[0][1], 1.28, 6e-3) &&
                      near(random.w[1][0], 1, 5e-3) && near(random.w[1][1], 1, 5e-3) && random.loss() < 1e-12 &&
                      !random.twins());

    int ways[9] = {}, squares = 0, positive = 0, total = 0;
    for (int coins = 0; coins < 16; ++coins) {
        const int x[4] = {1, -1, 1, 1};
        int z = 0;
        for (int i = 0; i < 4; ++i) z += (coins >> i & 1 ? 1 : -1) * x[i];
        ++ways[z + 4];
        squares += z * z;
        total += z;
        positive += z > 0 ? z * z : 0;
    }
    checks.report("all 16 ways: 1, 4, 6, 4, 1",
                  ways[0] == 1 && ways[2] == 4 && ways[4] == 6 && ways[6] == 4 && ways[8] == 1);
    checks.report("average 0, squares 64, variance 4, typical size 2",
                  total == 0 && squares == 64 && near(std::sqrt(squares / 16.0), 2));
    checks.report("ReLU keeps 32 of the 64: exactly half", positive == 32);
    checks.report("weights ±1, ±½ and ±¼ with 4 inputs: 2^10 = 1,024, 1 and 0.001 after 10 layers; 10^±15 after 50",
                  std::pow(2, 10) == 1024 && near(std::pow(0.5, 10), 0.001, 5e-5) &&
                      close(std::pow(2.0, 50), 1e15, 0.13) && close(std::pow(0.5, 50), 1e-15, 0.13));

    // Var(z) = n Var(w) E[x²], for inputs that depend on each other and are not centred.
    Generator rng(6);
    bool formula = true;
    for (const std::string shape : {"coin", "flat", "bell"})
        for (const int n : {3, 30}) {
            Numbers z;
            double mean_square = 0;
            for (int r = 0; r < 40000; ++r) {
                const double common = rng.uniform(0, 2);
                double sum = 0;
                for (int i = 0; i < n; ++i) {
                    const double x = common + 0.1 * i;
                    sum += 0.7 * draw(rng, shape) * x;
                    mean_square += x * x / n / 40000;
                }
                z.push_back(sum);
            }
            formula &= close(variance(z), n * 0.49 * mean_square, 0.04);
        }
    checks.report("Var(z) = n · Var(w) · E[x²], even for inputs that depend on each other (3 shapes)", formula);

    struct Way {
        std::string shape;
        double scale, largest, size, sd, output;
    };
    bool table = true;
    for (const Way& way : {Way{"coin", 1, 1, 1, 1, 10}, Way{"flat", 1 / std::sqrt(3.0), 1, 0.5, 0.58, 5.8},
                           Way{"flat", 1, 1.73, 0.87, 1, 10}, Way{"bell", 1, 99, 0.8, 1, 10}}) {
        double largest = 0, size = 0, square = 0;
        Numbers z;
        for (int r = 0; r < 10000; ++r) {
            double sum = 0;
            for (int i = 0; i < 100; ++i) {
                const double w = way.scale * draw(rng, way.shape);
                largest = std::max(largest, std::abs(w));
                size += std::abs(w) / 1e6;
                square += w * w / 1e6;
                sum += i % 2 ? w : -w;
            }
            z.push_back(sum);
        }
        table &= largest <= way.largest + 5e-3 && near(size, way.size, 6e-3) && near(std::sqrt(square), way.sd, 6e-3) &&
                 close(std::sqrt(variance(z)), way.output, 0.03);
    }
    checks.report("four ways to draw 100 weights: only the standard deviation decides the size of z", table);
    checks.report("evenly between −1 and 1: 1/√3 = 0.58, average size 0.5; bell curve: average size √(2/π) = 0.8",
                  near(1 / std::sqrt(3), 0.58, 5e-3) && near(std::sqrt(2 / std::numbers::pi), 0.8, 5e-3) &&
                      near(std::sqrt(3), 1.73, 5e-3));

    // Deep networks, averaged over a few seeds because one random network is itself random.
    const auto growth = [](const std::vector<i64>& sizes, const Rule& sd, const std::string& act) {
        double forward = 0, backward = 0;
        for (u64 seed = 0; seed < 5; ++seed) {
            const Signal s = pass(sizes, sd, activation(act), seed);
            forward += std::log(s.forward.back() / s.forward.front()) / 5;
            backward += std::log(s.backward.front() / s.backward.back()) / 5;
        }
        return std::pair(std::exp(forward), std::exp(backward));
    };
    const std::vector<i64> ten(11, 256), fifty(51, 256);
    const auto he = growth(fifty, rule("he"), "relu"), xavier = growth(fifty, rule("xavier"), "relu"),
               linear = growth(ten, rule("xavier"), "linear"),
               twice = growth(
                   ten, [](double n, double) { return 2 / std::sqrt(n); }, "linear"),
               third = growth(fifty, rule("default"), "relu"),
               large = growth(fifty, [](double n, double) { return std::sqrt(3 / n); }, "relu");
    checks.report("10 straight layers: 1/√n keeps the size, 2/√n multiplies it by 1,024",
                  close(linear.first, 1, 0.1) && close(twice.first, 1024, 0.1),
                  f("{:.2f} and {:.0f}", linear.first, twice.first));
    checks.report("50 ReLU layers with √(2/n): signal and gradient keep their size",
                  close(he.first, 1, 0.35) && close(he.second, 1, 0.35), f("{:.2f} and {:.2f}", he.first, he.second));
    checks.report("with √(1/n) both shrink by √½ = 0.71 per layer: 0.00003 after 30",
                  close(std::pow(xavier.first, 1 / 50.0), std::sqrt(0.5), 0.01) &&
                      close(std::pow(xavier.second, 1 / 50.0), std::sqrt(0.5), 0.01) &&
                      near(std::pow(0.5, 15), 0.00003, 1e-6));
    checks.report(
        "with √(1/3n) they shrink by 0.41 per layer",
        close(std::pow(third.first, 1 / 50.0), std::sqrt(1 / 6.0), 0.015) && near(std::sqrt(1 / 6.0), 0.41, 5e-3));
    checks.report("with √(3/n) they are 25,000 times too large after 50 layers",
                  close(std::pow(1.5, 25), 25000, 0.02) && close(large.first, 25000, 0.35), f("{:,.0f}", large.first));
    const std::vector<i64> uneven = {100, 400, 50, 300, 80, 500, 200};
    const auto mixed = growth(uneven, rule("he"), "relu");
    checks.report("uneven widths: the signal keeps its size, the gradient is wrong by one factor √(200/100)",
                  close(mixed.first, 1, 0.12) && close(mixed.second, std::sqrt(2), 0.12),
                  f("{:.2f} and {:.2f}", mixed.first, mixed.second));
    const auto backward = growth({200, 200, 200, 200, 200}, rule("glorot"), "linear");
    checks.report("equal widths: Glorot's 2/(n_in + n_out) is 1/n and keeps both",
                  close(backward.first, 1, 0.1) && close(backward.second, 1, 0.1) &&
                      near(rule("glorot")(200, 200), rule("xavier")(200, 200)));
    ArrD flat({200000});
    for (double& u : flat) u = rng.uniform(-0.1, 0.1);  // Linear with 100 inputs: ±1/√100
    checks.report("evenly between ±1/√n: standard deviation √(1/3n)", close(stddev(flat), std::sqrt(1 / 300.0), 0.01));
    const Signal grey = pass(10, 200, fixed(0.5 / std::sqrt(200)), activation("tanh"), 0, 100),
                 green = pass(10, 200, rule("xavier"), activation("tanh"), 0, 100),
                 red = pass(10, 200, fixed(4 / std::sqrt(200)), activation("tanh"), 0, 100);
    checks.report("tanh: half the size fades to 0, the right size stays spread out, 4 times the size sticks to ±1",
                  grey.forward.back() < 0.001 && green.forward.back() > 0.2 && red.forward.back() > 0.85,
                  f("{:.4f} {:.2f} {:.2f}", grey.forward.back(), green.forward.back(), red.forward.back()));
    double outside = 0;
    for (const double a : red.numbers.back()) outside += std::abs(a) > 0.9;
    const double back = growth(std::vector<i64>(11, 200), fixed(4 / std::sqrt(200)), "tanh").second;
    checks.report(
        "4 times the size: most numbers are beyond ±0.9, but the gradient grows about 1.5 times per layer, 70 times in "
        "all",
        outside / (100 * 200) > 0.6 && near(back, 70, 10) && near(std::pow(back, 0.1), 1.5, 0.05),
        f("{:.0f}% and {:.0f}", outside / 200, back));
    checks.report("std 0.01 with 100 inputs: 0.1 per layer, a ten-billionth after 10",
                  near(0.01 * std::sqrt(100), 0.1) && near(std::pow(0.1, 10), 1e-10, 1e-15));
    checks.report(
        "your turn: 27 inputs → 0.27; 0.1 · √256 = 1.6, after 10 layers 110",
        near(std::sqrt(2 / 27.0), 0.27, 5e-3) && near(0.1 * std::sqrt(256), 1.6) && near(std::pow(1.6, 10), 110, 0.5));
}

void constraints(Checks& checks) {
    checks.section("9. Optimising under a constraint");
    const auto cost = [](double x, double load) { return x * x + 2 * (load - x) * (load - x); };
    checks.report("the splits of 6: 36, 27, 24, 27, 36", near(cost(6, 6), 36) && near(cost(5, 6), 27) &&
                                                             near(cost(4, 6), 24) && near(cost(3, 6), 27) &&
                                                             near(cost(2, 6), 36));
    const double x = argmin([&](double v) { return cost(v, 6); }, 0, 6);
    checks.report("best at 4 and 2, where both slopes are 8", near(x, 4, 1e-4) && near(2 * 4, 8) && near(4 * 2, 8));
    const auto lowest = [&](double load) {
        return cost(argmin([&](double v) { return cost(v, load); }, 0, load), load);
    };
    checks.report("the price: 6.1 units cost 24.8, 0.8 more for 0.1",
                  near(lowest(6.1), 24.8, 0.01) && near(slope(lowest, 6, 1e-2), 8, 1e-3));

    const auto fresh = [](double v) { return (freshness(9, v) + freshness(1, 10 - v)) / 2; };
    checks.report("crawler: 0.632 for 9 to 1, 0.685 for 5 to 5, 0.707 for 7 to 3",
                  near(fresh(9), 0.632, 5e-4) && near(fresh(5), 0.685, 5e-4) && near(fresh(7), 0.707, 5e-4));
    const auto worth = [](double changes, double v) {
        return slope([=](double u) { return freshness(changes, u); }, v);
    };
    checks.report(
        "at 9 to 1 one more visit is worth 0.029 and 0.264, nine times as much",
        near(worth(9, 9), 0.029, 5e-4) && near(worth(1, 1), 0.264, 5e-4) && close(worth(1, 1) / worth(9, 9), 9, 1e-4));
    const double best = argmin([&](double v) { return -fresh(v); }, 0.1, 9.9);
    checks.report("the best split is 6.9 to 3.1, and there both visits are worth the same",
                  near(best, 6.9, 0.05) && close(worth(9, best), worth(1, 10 - best), 1e-3), f("{:.2f}", best));
    Random rng(7);
    double up_to_date = 0;
    const int days = 20000;
    for (int d = 0; d < days; ++d) {  // page 1: changes 9 times a day at random, visited every 1/7 day
        for (int v = 0; v < 7; ++v) up_to_date += std::min(1 / 7.0, rng.expovariate(9)) / days;
    }
    checks.report("a simulation of 20,000 days agrees with the freshness formula",
                  near(up_to_date, freshness(9, 7), 0.004), f("{:.3f} and {:.3f}", up_to_date, freshness(9, 7)));

    // KL-regularised rewards: the formula against a search over all probabilities.
    const auto objective = [](double p, double old, double r1, double r2, double beta) {
        return p * r1 + (1 - p) * r2 - beta * (p * std::log(p / old) + (1 - p) * std::log((1 - p) / (1 - old)));
    };
    bool softmax_rule = true, ratio = true;
    for (const double old : {0.5, 0.2, 0.9})
        for (const double beta : {0.5, 1.0, 3.0}) {
            const double a = old * std::exp(1 / beta), b = (1 - old) * std::exp(0.0), p = a / (a + b);
            softmax_rule &=
                near(argmin([&](double q) { return -objective(q, old, 1, 0, beta); }, 1e-6, 1 - 1e-6), p, 1e-3);
            ratio &= close(p / (1 - p), old / (1 - old) * std::exp(1 / beta), 1e-9);
        }
    checks.report("the best new probabilities are π₀ e^(r/β) / Z (9 cases, by search), and Z cancels in a ratio",
                  softmax_rule && ratio);
    checks.report("rewards 1 and 0, β = 1: 73% and 27%",
                  near(std::exp(1) / (std::exp(1) + 1), 0.73, 5e-3) && near(std::exp(1), 2.72, 5e-3));

    // Equal error rate per key on three levels with 1, 10 and 100 (million) keys, at the memory of 1% each.
    const auto memory = [](double p) { return -std::log(p) / std::pow(std::log(2), 2); };
    const double budget = 111 * memory(0.01);
    double low = 1e-9, high = 1e-2;
    for (int i = 0; i < 200; ++i) {
        const double c = std::sqrt(low * high);
        (memory(c) + 10 * memory(10 * c) + 100 * memory(100 * c) > budget ? low : high) = c;
    }
    checks.report(
        "Bloom filters: 0.013%, 0.13% and 1.28% use the memory of 1% each; 0.014 instead of 0.03 wasted reads",
        near(low, 0.00013, 5e-6) && near(100 * low, 0.0128, 5e-5) && near(111 * low, 0.014, 5e-4));
    bool worse = true;
    for (int i = 0; i < 2000; ++i) {  // any other split of the same memory
        const double p1 = std::exp(-rng.uniform(1, 14)), p2 = std::exp(-rng.uniform(1, 14)),
                     rest = budget - memory(p1) - 10 * memory(p2);
        if (rest > 0) worse &= p1 + p2 + std::exp(-rest / 100 * std::pow(std::log(2), 2)) >= 111 * low - 1e-9;
    }
    checks.report("2,000 random splits of the same memory are not better", worse);
    checks.report("200 TB in 10 s with 1 GB/s per core: 20,000 cores", near(200000.0 / (10 * 1), 20000));
    double users = 0;  // tasks of user A; user B gets y = 2x/3, which makes the largest shares 2x/9 and y/3 equal
    while (users + 3 * (2 * users / 3) < 9 - 1e-9 && 4 * users + 2 * users / 3 < 18 - 1e-9) users += 1e-4;
    checks.report("equal shares of 9 CPUs and 18 GB: 3 and 2 tasks, when the CPUs are used up",
                  near(users, 3, 2e-4) && 4 * 3 + 2 < 18 && near(2 * 3 / 9.0, 2 / 3.0));
    checks.report("your turn: 6 and 2, cost 48, price 12",
                  near(argmin([](double v) { return v * v + 3 * (8 - v) * (8 - v); }, 0, 8), 6, 1e-4) &&
                      near(36 + 3 * 4, 48) && near(2 * 6, 12) && near(6 * 2, 12));
}

void practice(Checks& checks) {
    checks.section("10. Mixed practice and interview check");
    checks.report(
        "1: 200/x + 2x has the minimum 40 at 10",
        near(argmin([](double x) { return 200 / x + 2 * x; }, 1, 100), 10, 1e-4) && near(2 * std::sqrt(400), 40));
    checks.report("2: 400 inputs with ReLU: 0.071; with 0.1 a factor of 1.41, 1,000 after 20 layers",
                  near(std::sqrt(2 / 400.0), 0.071, 5e-4) && near(std::sqrt(400 * 0.01 / 2), 1.41, 5e-3) &&
                      near(std::pow(2, 10), 1000, 25));
    checks.report("3: 5w² with 0.25: −1.5, 2.25, −3.375; with 0.1 one step",
                  same(descend(10, 0.25, 1, 3), {1, -1.5, 2.25, -3.375}) && near(descend(10, 0.1, 1, 1).back(), 0));
    checks.report("4: 2/√100 = 0.2, and 2/√4 = 1", near(2 / std::sqrt(100), 0.2) && near(2 / std::sqrt(4), 1));
    const double sd = 0.25 / std::sqrt(3);
    checks.report("6: 0.144, 1.15 per layer, 4.2 after ten; the right limit is 0.22",
                  near(sd, 0.144, 5e-4) && near(sd * 8, 1.15, 5e-3) && near(std::pow(sd * 8, 10), 4.2, 0.05) &&
                      near(std::sqrt(3.0 / 64), 0.22, 5e-3));
    checks.report("7: dropout 0.2 on 10: 0 or 12.5, mean 10, standard deviation 5",
                  near(10 / 0.8, 12.5) && near(0.8 * 12.5, 10) && near(std::sqrt(0.2 * 100 + 0.8 * 6.25), 5));
    const Curve width = [](double c) { return c / std::log(c); };
    checks.report("8: c/ln c is smallest at e with 2.718; c = 2 gives 2.885, 6% more",
                  near(argmin(width, 1.05, 20), std::exp(1), 1e-3) && near(width(std::exp(1)), 2.718, 5e-4) &&
                      near(width(2), 2.885, 5e-4) && near(width(2) / width(std::exp(1)), 1.06, 5e-3) &&
                      near(slope(width, 5), (std::log(5) - 1) / std::pow(std::log(5), 2), 1e-6));
    const Curve silu = [](double a) { return a / (1 + std::exp(-a)); };
    const double low = argmin(silu, -5, 0);
    checks.report("9: the lowest point of a·σ(a) is −0.278 at −1.278: always a + 1",
                  near(low, -1.278, 1e-3) && near(silu(low), -0.278, 1e-3) && near(silu(low), low + 1, 1e-4));
    checks.report(
        "interview 8: N = √(2C/r), checked for three pairs",
        near(argmin([](double n) { return 50 / n + n / 2; }, 1, 100), std::sqrt(100), 1e-3) &&
            near(argmin([](double n) { return 500 / n + 0.005 * n / 2; }, 1, 5000), std::sqrt(2 * 500 / 0.005), 0.1) &&
            near(argmin([](double n) { return 8 / n + 4 * n / 2; }, 0.1, 100), 2, 1e-3));
}

}  // namespace

int main() {
    Checks checks("Optimization");
    finding_a_minimum(checks);
    gradient_descent(checks);
    bowls_and_saddles(checks);
    stochastic_gradients(checks);
    momentum_and_adam(checks);
    schedules(checks);
    regularisation(checks);
    starting_weights(checks);
    constraints(checks);
    practice(checks);
    return checks.finish();
}
