/// Checks every formula and every number of derivatives/README.md: by hand, by measuring slopes with
/// small nudges, or by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include "common/check.hpp"
#include "common/random.hpp"
#include "derivatives/slopes.hpp"

using namespace lab;
using namespace derivatives;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// Relative error, for numbers that are quoted with a few digits.
bool close(double a, double b, double share = 0.005) { return std::abs(a - b) <= share * std::abs(b); }
/// The slope of fn at x, good to about 9 digits.
double slope(const Fn& fn, double x) { return two_sided(fn, x, 1e-5 * std::max(1.0, std::abs(x))); }
/// The second derivative: the change of the slope.
double bend(const Fn& fn, double x) { return (fn(x + 1e-4) - 2 * fn(x) + fn(x - 1e-4)) / 1e-8; }
double power(double base, double times) { return std::exp(times * std::log(base)); }

// ---------------------------------------------------------------- the lessons

void limits(Checks& c) {
    c.section("1. Limits");
    const Fn tries = [](double p) { return (1 - p * p * p) / (1 - p); };
    c.report("average tries at p = 0.9, 0.99, 0.999, 0.9999", near(tries(0.9), 2.71) && near(tries(0.99), 2.9701) &&
                                                                  near(tries(0.999), 2.9970, 5e-5) &&
                                                                  near(tries(0.9999), 2.9997, 5e-5));
    c.report("the tops of the table: 0.271, 0.0297, 0.002997, 0.00029997",
             near(1 - std::pow(0.9, 3), 0.271) && near(1 - std::pow(0.99, 3), 0.0297, 5e-6) &&
                 near(1 - std::pow(0.999, 3), 0.002997, 5e-8) && near(1 - std::pow(0.9999, 3), 0.00029997, 5e-10));
    bool same = true, inside = true, k_tries = true;
    for (double p = 0; p < 0.999; p += 0.001) same &= near(tries(p), 1 + p + p * p, 1e-10);
    for (double p = 0.9001; p < 0.9999; p += 0.0001) inside &= std::abs(tries(p) - 3) < 0.3;
    for (int k = 1; k <= 30; ++k) k_tries &= near((1 - std::pow(1 - 1e-7, k)) / 1e-7, k, 1e-4);
    c.report("cancelled: 1 + p + p² for every p except 1", same);
    c.report("tolerance 3 ± 0.3: every p closer than 0.1 is good enough", inside);
    c.report("with at most k tries the limit is k", k_tries);
    Random rng(1);
    double total = 0;
    for (int i = 0; i < 200000; ++i) {
        int n = 1;
        while (n < 3 && rng.random() < 0.9) ++n;
        total += n;
    }
    c.report("200,000 simulated clients at p = 0.9: 2.71 tries", near(total / 200000, 2.71, 0.01),
             f("{:.3f}", total / 200000));

    const Fn speed = [](double mb) { return mb / (0.001 + mb / 100); };
    bool below = true, stays = true;
    for (double mb = 0.001; mb < 1e6; mb *= 1.1) {
        below &= speed(mb) < 100;
        stays &= mb < 1.9 || 100 - speed(mb) <= 5 + 1e-9;
    }
    c.report("throughput: always below 100 MB/s, and from 1.9 MB on within 5", below && stays && 100 - speed(1.89) > 5);
    c.report("throughput gets as close to 100 as you like", 100 - speed(1e9) < 1e-6);

    const auto missed = [](double n) { return std::pow(1 - 1 / n, n); };
    c.report("(1 − 1/n)^n: 0.25, 0.349, 0.366, then 0.368 = 1/e",
             near(missed(2), 0.25) && near(missed(10), 0.349, 5e-4) && near(missed(100), 0.366, 5e-4) &&
                 near(missed(1e6), 1 / std::numbers::e, 1e-6) && near(1 / std::numbers::e, 0.368, 5e-4));
    bool turned = true;
    for (double n = 2; n < 1000; ++n)
        turned &= near(missed(n), 1 / (std::pow(1 + 1 / (n - 1), n - 1) * (1 + 1 / (n - 1))), 1e-11);
    c.report("the same as 1 / ((1 + 1/m)^m · (1 + 1/m)) with m = n − 1", turned);
    c.report("found with probability 63% per second: 1.58 seconds",
             near(1 - 1 / std::numbers::e, 0.632, 5e-4) && near(1 / 0.632, 1.58, 5e-3));
    c.report("with 10 others 1.54 seconds, with a million 1.58",
             near(1 / (1 - missed(10)), 1.54, 5e-3) && near(1 / (1 - missed(1e6)), 1.58, 5e-3));
    double seconds = 0;
    const int others = 60;
    for (int run = 0; run < 20000; ++run) {
        bool found = false;
        while (!found) {
            ++seconds;
            for (int i = 0; i < others; ++i) found |= rng.below(others) == 0;  // neighbour 0 is the dead one
        }
    }
    c.report("20,000 simulated crashes with 60 servers left", near(seconds / 20000, 1.58, 0.03),
             f("{:.3f} seconds", seconds / 20000));

    c.report("one more server in a large cluster moves almost all keys",
             near(1e6 / (1e6 + 1), 1, 1e-5) && near(10 / 11.0, 0.909, 5e-4));
    const Fn bm25 = [](double t) { return 2.2 * t / (t + 1.2); };
    c.report("BM25: 1 for the first occurrence, never more than 2.2",
             near(bm25(1), 1) && bm25(1e6) < 2.2 && near(bm25(1e6), 2.2, 1e-5));
    c.report("tanh goes to −1", std::tanh(-5) > -1 && near(std::tanh(-12), -1, 1e-9));
    // How many data shards can go with m parity shards, if three zones hold them evenly and a zone plus one disk may
    // fail?
    bool code = true;
    for (int m = 3; m <= 60; ++m) {
        int best = 0;
        for (int k = 1; k <= 4 * m; ++k)
            if ((k + m + 2) / 3 + 1 <= m) best = k;
        code &= best == 2 * m - 3 && (3.0 * m - 3) / (2 * m - 3) > 1.5 &&
                near(static_cast<double>(best + m) / best, (3.0 * m - 3) / (2 * m - 3));
    }
    c.report("parity shards: overhead (3m − 3) / (2m − 3), always above 1.5", code);
    c.report("m = 3: 2, m = 6: 1.67, m = 100: 1.508",
             near(6 / 3.0, 2) && near(15 / 9.0, 1.67, 5e-3) && near(297 / 197.0, 1.508, 5e-4));
    // A write goes to three replicas and is done after the first answer. A read asks all three and takes the first
    // answer.
    std::vector<double> seen;
    for (const double wait : {0.0, 1.0, 2.0, 4.0}) {
        int ok = 0;
        const int runs = 60000;
        for (int r = 0; r < runs; ++r) {
            std::array<double, 3> arrives{};
            double done = 1e9, first = 1e9;
            bool fresh = false;
            for (double& w : arrives) {
                w = rng.expovariate(1);
                done = std::min(done, w + rng.expovariate(1));
            }
            for (const double w : arrives) {
                const double asked = rng.expovariate(1), back = asked + rng.expovariate(1);
                if (back < first) {
                    first = back;
                    fresh = w <= done + wait + asked;
                }
            }
            ok += fresh;
        }
        seen.push_back(static_cast<double>(ok) / runs);
    }
    c.report("a read sees the write: 75%, 91%, 97%, more than 99% after 0, 1, 2, 4 ms",
             near(seen[0], 0.75, 0.01) && near(seen[1], 0.91, 0.01) && near(seen[2], 0.97, 0.01) && seen[3] > 0.99,
             f("simulated {:.3f}, {:.3f}, {:.3f}, {:.3f}", seen[0], seen[1], seen[2], seen[3]));
}

void the_derivative(Checks& c) {
    c.section("2. The derivative");
    const TinyNet net;
    const Fn loss = [&](double w) { return net.loss(w); };
    bool table = true;
    for (const auto& [w, l, change, quotient] :
         std::vector<std::array<double, 4>>{{3.1, 14.44, -1.56, -15.6},
                                            {3.01, 15.8404, -0.1596, -15.96},
                                            {3.001, 15.984004, -0.015996, -15.996},
                                            {2.999, 16.016004, 0.016004, -16.004},
                                            {2.99, 16.1604, 0.1604, -16.04}})
        table &=
            near(loss(w), l) && near(loss(w) - loss(3), change) && near((loss(w) - loss(3)) / (w - 3), quotient, 1e-8);
    c.report("the table of nudges: −15.6, −15.96, −15.996, −16.004, −16.04",
             table && near(loss(3), 16) && near(net.predict(3), 6));
    bool steps = true;
    for (double h = -2; h <= 2; h += 0.13) steps &= near(one_sided(loss, 3, h), -16 + 4 * h, 1e-9);
    c.report("the five steps: the quotient is −16 + 4h for every h", steps);
    bool everywhere = true;
    for (double w = -5; w < 12; w += 0.37)
        everywhere &= near(slope(loss, w), 8 * w - 40, 1e-6) && near(net.slope(w), 8 * w - 40);
    c.report("the slope is 8w − 40: −16 at 3, 0 at 5, +8 at 6",
             everywhere && near(net.slope(3), -16) && near(net.slope(5), 0) && near(net.slope(6), 8));
    c.report("a whole step from 3 to 4 lowers the loss by 12, not 16", near(loss(3) - loss(4), 12));

    const Fn smooth = [](double x) { return std::sin(1.3 * x) + 0.15 * x * x; }, relu = curve("relu").value;
    const auto off_the_line = [](const Fn& fn, double x,
                                 double width) {  // largest gap to the tangent, compared with the width of the picture
        const double s = slope(fn, x + (x == 0 ? 1e-3 : 0));
        double worst = 0;
        for (double t = -1; t <= 1; t += 0.01)
            worst = worse(worst, std::abs(fn(x + t * width) - fn(x) - s * t * width));
        return worst / width;
    };
    c.report("ten times closer, a smooth curve is ten times straighter; ReLU is not",
             off_the_line(smooth, 0.6, 0.03) < 0.12 * off_the_line(smooth, 0.6, 0.3) &&
                 near(off_the_line(relu, 0, 0.03), off_the_line(relu, 0, 0.3), 1e-6));
    c.report("ReLU at 0: slope 1 from the right, 0 from the left",
             near(one_sided(relu, 0, 1e-6), 1) && near(one_sided(relu, 0, -1e-6), 0));
    const Fn hard = [](double x) { return x > 0 ? 1.0 : 0.0; };
    c.report("a hard switch: slope 0 beside the jump, no limit at it",
             slope(hard, 0.5) == 0 && slope(hard, -0.5) == 0 && one_sided(hard, 0, 1e-6) > 9e5);

    const Fn cube = curve("cube").value;
    bool one = true, both = true;
    for (double h = 0.01; h < 1; h += 0.01) {
        one &= near(one_sided(cube, 1, h), 3 + 3 * h + h * h, 1e-11);
        both &= near(two_sided(cube, 1, h), 3 + h * h, 1e-11);
    }
    c.report("w³ at 1: one side 3 + 3h + h², both sides 3 + h²",
             one && both && near(one_sided(cube, 1, 0.1), 3.31) && near(two_sided(cube, 1, 0.1), 3.01));
    const auto digits = [&](double measured) { return -std::log10(std::abs(measured / 3 - 1)); };
    c.report("both sides, h = 1e-5: 10 right digits", digits(two_sided(cube, 1, 1e-5)) > 10,
             f("{:.12f}", two_sided(cube, 1, 1e-5)));
    c.report("h = 1e-12: only about 4 right digits; h = 1e-17: the slope is 0",
             digits(one_sided(cube, 1, 1e-12)) < 5.5 && digits(one_sided(cube, 1, 1e-12)) > 3 &&
                 one_sided(cube, 1, 1e-17) == 0);
    const auto typical = [&](bool two,
                             double h) {  // average error for many steps near h, because rounding is irregular
        double e = 0;
        for (int i = 0; i < 40; ++i)
            e += std::abs((two ? two_sided(cube, 1, h * (1 + i / 40.0)) : one_sided(cube, 1, h * (1 + i / 40.0))) - 3) /
                 40;
        return e;
    };
    double best_two = 0, best_one = 0, low_two = 1, low_one = 1;
    for (int k = 1; k <= 15; ++k) {
        const double h = std::pow(10, -k);
        if (typical(true, h) < low_two) {
            low_two = typical(true, h);
            best_two = h;
        }
        if (typical(false, h) < low_one) {
            low_one = typical(false, h);
            best_one = h;
        }
    }
    c.report("the best step is 1e-5 or 1e-6 for both sides, about 1e-8 for one side",
             best_two < 2e-5 && best_two > 5e-7 && best_one < 2e-8 && best_one > 5e-10,
             f("{:.0e} and {:.0e}, errors {:.0e} and {:.0e}", best_two, best_one, low_two, low_one));

    const Fn backlog = [](double t) { return t * t / 4; };
    c.report("backlog: 15 per second on average, 30 per second at t = 60",
             near(backlog(60), 900) && near(backlog(60) / 60, 15) && near(slope(backlog, 60), 30, 1e-6) &&
                 near(one_sided(backlog, 60, 2), 30.5));
}

void rules(Checks& c) {
    c.section("3. Rules for derivatives");
    c.report("d² at 3: quotient 6.01; half of it: 3.005",
             near((3.01 * 3.01 - 9) / 0.01, 6.01, 1e-9) && near((3.01 * 3.01 / 2 - 4.5) / 0.01, 3.005, 1e-9) &&
                 near(3.01 * 3.01, 9.0601) && near(3.01 * 3.01 / 2, 4.53005));
    const Fn u = [](double x) { return std::sin(x) + 0.3 * x; }, v = [](double x) { return 2 + std::cos(1.7 * x); };
    bool factor = true, sum = true, product = true, quotient = true, powers = true;
    for (double x = 0.3; x < 4; x += 0.17) {
        const double du = slope(u, x), dv = slope(v, x);
        factor &= near(slope([&](double t) { return 5 * u(t); }, x), 5 * du, 1e-7);
        sum &= near(slope([&](double t) { return u(t) + v(t); }, x), du + dv, 1e-7);
        product &= near(slope([&](double t) { return u(t) * v(t); }, x), du * v(x) + u(x) * dv, 1e-7);
        quotient &=
            near(slope([&](double t) { return u(t) / v(t); }, x), (du * v(x) - u(x) * dv) / (v(x) * v(x)), 1e-7);
        for (const double n : {-2.0, -1.0, -0.5, 0.5, 0.7, 1.0, 2.0, 3.0, 5.0})
            powers &= close(slope([&](double t) { return std::pow(t, n); }, x), n * std::pow(x, n - 1), 1e-7);
    }
    c.report("factor, sum, product, quotient, measured at 22 points", factor && sum && product && quotient);
    c.report("power rule for −2, −1, −1/2, 1/2, 0.7, 1, 2, 3, 5", powers);
    c.report("x / (x + 1) has the slope 1 / (x + 1)²",
             near(slope([](double x) { return x / (x + 1); }, 1.5), 1 / 6.25, 1e-9));
    const Fn gelu = [](double x) {
        return 0.5 * x * (1 + std::tanh(std::sqrt(2 / std::numbers::pi) * (x + 0.044715 * x * x * x)));
    };
    bool transformer = true;
    for (double x = -3; x <= 3; x += 0.25) {
        const double t = std::tanh(std::sqrt(2 / std::numbers::pi) * (x + 0.044715 * x * x * x));
        transformer &= near(
            slope(gelu, x),
            0.5 * (1 + t) + 0.5 * x * (1 - t * t) * std::sqrt(2 / std::numbers::pi) * (1 + 3 * 0.044715 * x * x), 1e-8);
    }
    c.report("the GELU gradient of the transformer module", transformer);
    c.report("RMSNorm: u^(−1/2) has the slope −r³/2",
             near(slope([](double q) { return 1 / std::sqrt(q); }, 6.25), -0.5 * std::pow(0.4, 3), 1e-9));
    c.report("4.1 · 3.2 = 13.12 = 12 + 0.3 + 0.8 + 0.02",
             near(4.1 * 3.2, 13.12) && near(0.1 * 3 + 4 * 0.2 + 0.1 * 0.2, 1.12));
    bool slabs = true;
    for (double h = 0.01; h < 1; h += 0.05)
        slabs &= near(std::pow(2 + h, 3) - 8, 3 * 4 * h + 3 * 2 * h * h + h * h * h, 1e-10);
    c.report("a cube grows by three slabs x²h, three edges xh² and a corner h³", slabs);

    bool common = true, root = true;
    for (double h = 0.01; h < 1; h += 0.05) {
        const double du = 0.7 * h, dv = -0.4 * h, x = 2.3;
        common &= near((4 + du) / (3 + dv) - 4 / 3.0, (du * 3 - 4 * dv) / (3 * (3 + dv)), 1e-12);
        root &= near((std::sqrt(x + h) - std::sqrt(x)) / h, 1 / (std::sqrt(x + h) + std::sqrt(x)), 1e-12);
    }
    c.report("the change of a quotient, and the difference quotient of a root", common && root);

    const auto pooled = [](std::array<double, 4> x, std::size_t i, double nudge) {
        return x[i] += nudge, *std::max_element(x.begin(), x.end());
    };
    const std::array<double, 4> block = {0.1, 0.52, 0.3, 0.2};
    bool winner = true;
    for (std::size_t i = 0; i < 4; ++i)
        winner &= near((pooled(block, i, 1e-6) - pooled(block, i, -1e-6)) / 2e-6, i == 1 ? 1 : 0, 1e-9);
    c.report("max pooling: slope 1 for the winner, 0 for the others", winner);
    Random rng(2);
    std::vector<TinyNet> batch(64);
    for (TinyNet& e : batch) {
        e.x = rng.gauss(0, 1);
        e.y = rng.gauss(0, 3);
    }
    double whole = 0, gpus = 0;
    for (const TinyNet& e : batch) whole += e.slope(0.7) / 64;
    for (int g = 0; g < 8; ++g) {
        double part = 0;
        for (int i = 0; i < 8; ++i) part += batch[static_cast<std::size_t>(8 * g + i)].slope(0.7) / 8;
        gpus += part / 8;
    }
    c.report("eight GPUs with an eighth of the batch each: the same gradient", near(whole, gpus, 1e-12));
    const TinyNet net;
    c.report("a loss times 65,536 has a slope times 65,536",
             near(slope([&](double w) { return 65536 * net.loss(w); }, 3) / 65536, -16, 1e-6));
    c.report("x + F(x) has the slope 1 + F'(x), and x / 0.1 has the slope 10",
             near(slope([&](double x) { return x + u(x); }, 1), 1 + slope(u, 1), 1e-8) &&
                 near(slope([](double x) { return x / 0.1; }, 2), 10, 1e-8));
    const Fn work = [](double n) { return n / 2 + 50 / n; };
    c.report("snapshots: slope −1.5 at 5, 0 at 10, +0.375 at 20",
             near(slope(work, 5), -1.5, 1e-7) && near(slope(work, 10), 0, 1e-7) && near(slope(work, 20), 0.375, 1e-7));
}

void the_chain_rule(Checks& c) {
    c.section("4. The chain rule");
    const TinyNet net;
    c.report("the nudge of 0.01: +0.02, +0.02, −0.1596", near(net.predict(3.01) - net.predict(3), 0.02) &&
                                                             near(net.loss(3.01) - net.loss(3), -0.1596) &&
                                                             near(-0.1596 / 0.02, -7.98));
    c.report("2 · 1 · (−8) = −16, the measured slope",
             near(2.0 * 1 * -8, slope([&](double w) { return net.loss(w); }, 3), 1e-6));
    const auto with_bias = [](double w, double b) { return std::pow(2 * w + b - 10, 2); };
    c.report("the gradient for weight and bias is (−16, −8)",
             near(slope([&](double w) { return with_bias(w, 0); }, 3), -16, 1e-6) &&
                 near(slope([&](double b) { return with_bias(3, b); }, 0), -8, 1e-6));
    bool chains = true;
    for (const Curve& outer : curves())
        for (const Curve& inner : curves()) {
            if (outer.name == "relu" || inner.name == "relu") continue;
            for (double x = 0.4; x < 2; x += 0.31) {
                const double middle = inner.value(x);
                if (middle <= 0.05 || middle > 5) continue;  // roots and logarithms need a positive number
                chains &= close(slope([&](double t) { return outer.value(inner.value(t)); }, x),
                                outer.slope(middle) * inner.slope(x), 1e-6);
            }
        }
    c.report("outer slope at the inner value, times inner slope: 100 pairs of curves", chains);
    const auto two_layers = [](double a, double b) { return 0.5 * std::pow(b * 3 * a - 1, 2); };
    c.report("two layers: loss 2, slopes 3 for the second and 12 for the first weight",
             near(two_layers(0.5, 2), 2) && near(slope([&](double b) { return two_layers(0.5, b); }, 2), 3, 1e-7) &&
                 near(slope([&](double a) { return two_layers(a, 2); }, 0.5), 12, 1e-6));
    double h = 0.8, factors = 1;
    const auto run = [](double start) {
        for (int k = 0; k < 20; ++k) start = std::tanh(0.9 * start);
        return start;
    };
    for (int k = 0; k < 20; ++k) {
        h = std::tanh(0.9 * h);
        factors *= (1 - h * h) * 0.9;
    }
    c.report("a recurrent unit, 20 steps: one factor for each step, at most 0.9^20 = 0.12",
             near(slope(run, 0.8), factors, 1e-9) && factors < std::pow(0.9, 20) && near(std::pow(0.9, 20), 0.12, 5e-3),
             f("{:.4f} of a nudge is left", factors));
}

void s_curves(Checks& c) {
    c.section("5. Slopes of sigmoid, tanh, exp and log");
    const Curve &s = curve("sigmoid"), &t = curve("tanh");
    c.report("sigmoid at 0, 2, 6: 0.5, 0.881, 0.9975",
             near(s.value(0), 0.5) && near(s.value(2), 0.881, 5e-4) && near(s.value(6), 0.9975, 5e-5));
    c.report("a nudge of 0.01 comes out as 0.0025, 0.00105, 0.0000245",
             near(s.value(0.01) - 0.5, 0.0025, 1e-7) && near(s.value(2.01) - s.value(2), 0.00105, 5e-6) &&
                 near(s.value(6.01) - s.value(6), 0.0000245, 5e-8));
    c.report("a(1 − a): 0.250, 0.105, 0.00247",
             near(s.slope(0), 0.25) && near(s.slope(2), 0.105, 5e-4) && near(s.slope(6), 0.00247, 5e-6));
    c.report("tanh at 0.5: output 0.4621, slope 0.786", near(t.value(0.5), 0.4621, 5e-5) &&
                                                            near(1 - 0.4621 * 0.4621, 0.786, 5e-4) &&
                                                            near(t.slope(0.5), 0.786, 5e-4));
    bool all = true;
    int points = 0;
    for (const Curve& k : curves())
        for (double x = -4.05; x <= 4.05; x += 0.3) {
            if ((k.name == "root" || k.name == "log" || k.name == "reciprocal") && x < 0.1) continue;
            all &= near(slope(k.value, x), k.slope(x), 1e-7 * std::max(1.0, std::abs(k.slope(x))));
            ++points;
        }
    c.report("every curve of slopes.hpp: formula and measurement agree", all,
             f("{} curves, {} points", curves().size(), points));
    bool fences = true, limits = true;
    for (double h = 1e-4; h < 0.99; h += 0.01) {
        const double q = std::expm1(h) / h, back = std::expm1(-h) / -h;
        fences &= 1 <= q && q <= 1 / (1 - h) && back <= 1 && back >= 1 / (1 + h);
    }
    for (double z = -30; z <= 30; z += 0.1)
        limits &= s.slope(z) <= 0.25 + 1e-15 && t.slope(z) <= 1 &&
                  near(s.slope(z), 0.25 - std::pow(s.value(z) - 0.5, 2), 1e-14) &&
                  near(1 - s.value(z), s.value(-z), 1e-15);
    c.report("(e^h − 1) / h stands between 1 and 1 / (1 − h)",
             fences && near(1 / (1 - 0.01), 1.0101, 5e-5) && std::expm1(0.01) / 0.01 < 1.0101);
    c.report("the sigmoid passes on at most 1/4, tanh at most 1, and 1 − σ(z) = σ(−z)", limits);
    c.report("ten sigmoids: at most one part in a million", std::pow(0.25, 10) < 1e-6 && std::pow(0.25, 10) > 9e-7);
    c.report("2^x has the slope 0.693 · 2^x",
             near(slope([](double x) { return std::exp2(x); }, 1.3), 0.693147 * std::exp2(1.3), 1e-5));
    c.report("a tanh unit with the output 0.99 passes on 0.02", near(1 - 0.99 * 0.99, 0.02, 2e-4));
    const Fn log_loss = [](double z) { return -log_sigmoid(z); },
             squared = [](double z) { return 0.5 * std::pow(1 - sigmoid(z), 2); };
    const double pull = std::abs(slope(log_loss, -6)), weak = std::abs(slope(squared, -6));
    c.report("sure of the wrong answer: pull 0.998 with the logarithm, 400 times less without",
             near(pull, 0.998, 5e-4) && near(weak, 0.002, 5e-4) && close(pull / weak, 400, 0.02),
             f("{:.0f} times", pull / weak));
    c.report("the slope of −ln σ(z) is −σ(−z)", near(slope(log_loss, 1.7), -sigmoid(-1.7), 1e-9));

    // The worked example of the mlp module, behind z1: yhat = 0.8·a + 0.1, target 0.5.
    const auto behind = [](const Fn& act) {
        return [act](double z) { return 0.5 * std::pow(0.8 * act(z) + 0.1 - 0.5, 2); };
    };
    const double a = sigmoid(0.5), error = 0.8 * a + 0.1 - 0.5;
    c.report("mlp exercise 1: with tanh the slope for z1 is −0.0191", near(slope(behind(t.value), 0.5), -0.0191, 5e-5));
    c.report("with a sigmoid: 0.622, 0.598, error 0.098, 0.0784, 0.235, and +0.0184",
             near(a, 0.622, 5e-4) && near(0.8 * a + 0.1, 0.598, 5e-4) && near(error, 0.098, 5e-4) &&
                 near(0.8 * error, 0.0784, 5e-5) && near(a * (1 - a), 0.235, 5e-4) &&
                 near(error * 0.8 * a * (1 - a), 0.0184, 5e-5) && near(slope(behind(sigmoid), 0.5), 0.0184, 5e-5));
}

void small_changes(Checks& c) {
    c.section("6. Small changes");
    c.report("two services with 99%: 0.9801; ten with 99.99%: 0.99900045",
             near(0.99 * 0.99, 0.9801) && near(std::pow(0.9999, 10), 0.99900045, 5e-9));
    c.report("the shortcut 99.9% misses it by less than one part in a million",
             std::pow(0.9999, 10) - 0.999 < 1e-6 && std::pow(0.9999, 10) > 0.999);
    struct Row {
        std::string name;
        Fn exact, shortcut, error;
        double at_tenth;
    };
    const std::vector<Row> rows = {{"e^x", [](double x) { return std::exp(x); }, [](double x) { return 1 + x; },
                                    [](double x) { return x * x / 2; }, 1.1052},
                                   {"1 − e^(−x)", [](double x) { return -std::expm1(-x); }, [](double x) { return x; },
                                    [](double x) { return -x * x / 2; }, 0.0952},
                                   {"ln(1 + x)", [](double x) { return std::log1p(x); }, [](double x) { return x; },
                                    [](double x) { return -x * x / 2; }, 0.0953},
                                   {"1 / (1 + x)", [](double x) { return 1 / (1 + x); }, [](double x) { return 1 - x; },
                                    [](double x) { return x * x; }, 0.9091},
                                   {"√(1 + x)", [](double x) { return std::sqrt(1 + x); },
                                    [](double x) { return 1 + x / 2; }, [](double x) { return -x * x / 8; }, 1.0488},
                                   {"(1 + x)³", [](double x) { return std::pow(1 + x, 3); },
                                    [](double x) { return 1 + 3 * x; }, [](double x) { return 3 * x * x; }, 1.331}};
    for (const Row& r : rows) {
        const double e3 = r.exact(1e-3) - r.shortcut(1e-3), e4 = r.exact(1e-4) - r.shortcut(1e-4);
        c.report(f("{}: value at 0.1, main part of the error, 100 times less for a 10 times smaller x", r.name),
                 near(r.exact(0.1), r.at_tenth, 5e-5) && close(e4, r.error(1e-4), 1e-3) && close(e3 / e4, 100, 0.01));
    }
    bool binomial = true;
    for (const double n : {-1.0, 0.5, 3.0})
        binomial &= close(std::pow(1 + 1e-4, n) - (1 + n * 1e-4), n * (n - 1) / 2 * 1e-8, 1e-3);
    c.report("the last row with n = −1 and n = 1/2 gives the two rows above it",
             binomial && near(-1.0 * -2 / 2, 1) && near(0.5 * -0.5 / 2, -1 / 8.0));
    bool bound = true, fences = true, apart = true;
    for (double x = 0; x < 5; x += 0.01)
        bound &= std::exp(-x) - (1 - x) >= 0 && std::exp(-x) - (1 - x) <= x * x / 2 + 1e-16;
    for (double p = 1e-5; p < 0.5; p *= 1.7)
        for (double n = 1; n < 3000; n = std::ceil(n * 1.5)) {
            const double truth = power(1 - p, n);
            fences &= 1 - n * p <= truth + 1e-12 && truth <= std::exp(-n * p) + 1e-12;
            apart &= std::exp(-n * p) - (1 - n * p) <= n * p * n * p / 2 + 1e-12;
        }
    c.report("1 − x is wrong by at most x²/2 for e^(−x)", bound);
    c.report("1 − np ≤ (1 − p)^n ≤ e^(−np), and the ends are at most (np)²/2 apart", fences && apart);
    bool any_n = true;
    for (const double p : {1e-4, 0.001, 0.01, 0.1})
        for (double n = 1; n < 50 / p; n = std::ceil(n * 1.01)) any_n &= std::exp(-n * p) - power(1 - p, n) <= 0.2 * p;
    c.report("for p up to 0.1, e^(−np) is too high by at most 0.2p, whatever n is", any_n);
    c.report("each step fails with 1%: at n = 100 the shortcut says 0, the truth is 0.366",
             near(1 - 100 * 0.01, 0) && near(std::pow(0.99, 100), 0.366, 5e-4));
    c.report("factors that differ: the exponents add up",
             close((1 - 0.001) * (1 - 0.002) * (1 - 0.003), std::exp(-0.006), 1e-4));
    bool share = true;
    for (const auto& [x, value, high] : std::vector<std::array<double, 3>>{
             {0.01, 0.00995, 0.5}, {0.1, 0.0952, 5}, {0.5, 0.393, 27}, {1, 0.632, 58}, {2, 0.865, 131}})
        share &=
            near(-std::expm1(-x), value, value < 0.1 ? 5e-5 : 5e-4) && near(100 * (x / -std::expm1(-x) - 1), high, 0.5);
    c.report("the shortcut x is too high by 0.5%, 5%, 27%, 58%, 131%", share);
    c.report("lost writes: 0.8 · 2 / 6 = 27%", near(0.8 * 2 / 6, 0.27, 5e-3));
    const auto pays = [](double r) {
        return 0.3 * (1 / r + 0.1) * std::expm1(r);
    };  // price share times hours per useful hour
    c.report("cheap machines: break-even 1.81, the shortcut says 1.17",
             pays(1.80) < 1 && pays(1.82) > 1 && near(0.7 / 0.6, 1.17, 5e-3));

    const auto copies = [](double g) { return 330 * (1 - power(1 - 0.3 / 330, g)); };
    c.report("chat: 197 copies for 1,000 members, not 300; 28.4 for 99; 330 for 100,000",
             near(copies(1000), 197, 0.5) && near(copies(99), 28.4, 0.05) && near(copies(1e5), 330, 0.01));
    c.report("ln((1 + α) / (1 − α)) is almost 2α", near(std::log(1.01 / 0.99), 0.02, 1e-6));
    c.report("busy resolver: 1 / T, wrong by 1 part in 300,000", close(1000 / (1 + 300000.0), 1 / 300.0, 4e-6));
    c.report("paging: 2,505,000 rows, the shortcut says 2,500,000",
             near(5000.0 * 501, 2505000) && near(1e8 / 40, 2500000));
    const auto entropy = [](double q) { return -q * std::log2(q) - (1 - q) * std::log2(1 - q); };
    c.report("a rare word: 11.41 bits for each entry, log2(1/q) + 1.44",
             near(entropy(0.001) / 0.001, 11.41, 5e-3) && near(std::log2(1000) + 1.44, 11.41, 5e-3) &&
                 near(std::log2(std::numbers::e), 1.44, 5e-3));
    c.report("checkpoints: √(2MC) − C and √(2MC) differ by 1%",
             close(std::sqrt(2 * 11135 * 2.0), std::sqrt(2 * 11135 * 2.0) - 2, 0.01));
    Random rng(3);
    int changed = 0;
    const int walks = 400000;
    for (int i = 0; i < walks; ++i) {
        const double angle = rng.uniform(0, 2 * std::numbers::pi), x = rng.random() + 0.3 * std::cos(angle),
                     y = rng.random() + 0.3 * std::sin(angle);
        changed += x < 0 || x > 1 || y < 0 || y > 1;
    }
    const double cell = 4 * 0.3 / std::numbers::pi - 0.09 / std::numbers::pi;
    c.report("a step of 0.3 cells leaves the cell with probability 4s/πc − s²/πc²",
             near(static_cast<double>(changed) / walks, cell, 0.003),
             f("{:.4f}, simulated {:.4f}", cell, static_cast<double>(changed) / walks));
    double fullest = 0;
    for (int run = 0; run < 40; ++run) {
        std::vector<int> bins(10000);
        for (int ball = 0; ball < 10000; ++ball) ++bins[static_cast<std::size_t>(rng.below(10000))];
        fullest += *std::max_element(bins.begin(), bins.end()) / 40.0;
    }
    c.report("fullest of 10,000 bins: the formula says 4.1, thrown balls almost 7",
             near(std::log(1e4) / std::log(std::log(1e4)), 4.1, 0.05) && near(fullest, 6.7, 0.35),
             f("{:.2f}", fullest));

    bool taylor = true, series = true;
    for (double h = 1e-3; h < 0.05; h *= 1.5)
        taylor &= std::abs(std::sin(1 + h) - std::sin(1) - std::cos(1) * h + 0.5 * std::sin(1) * h * h) < h * h * h / 6;
    for (double x = -4; x <= 4; x += 0.1) {
        double term = 1, sum = 1;
        for (int k = 1; k < 25; ++k) {
            term *= x / k;
            const double next = std::abs(term) * std::max(1.0, std::exp(x));
            series &= std::abs(std::exp(x) - sum) <= next + 1e-13;  // the sum so far, against the next term
            sum += term;
        }
        series &= near(sum, std::exp(x), 1e-7);
    }
    c.report("Taylor with the second slope: the error is at most h³/6 for a sine", taylor);
    c.report("the power series of e^x: the error is at most the next term (times e^x for x > 0)", series);
    c.report("1 + 1 + 0.5 + 0.1667 + 0.0417 + 0.0083 = 2.7167",
             near(1 + 1 + 0.5 + 1 / 6.0 + 1 / 24.0 + 1 / 120.0, 2.7167, 5e-5));
    c.report(
        "the error of both sides is f'''h²/6: sine at 1",
        close(std::cos(1) - two_sided([](double x) { return std::sin(x); }, 1, 1e-2), std::cos(1) * 1e-4 / 6, 1e-3));

    int untouched = 0;
    for (int run = 0; run < 100; ++run) {
        std::vector<bool> written(1000);
        for (int w = 0; w < 2000; ++w) written[static_cast<std::size_t>(rng.below(1000))] = true;
        untouched += static_cast<int>(std::count(written.begin(), written.end(), false));
    }
    c.report("2,000 random writes to 1,000 keys leave 13.5% untouched",
             near(std::pow(0.999, 2000), 0.135, 5e-4) && near(std::exp(-2), 0.135, 5e-4) &&
                 near(untouched / 1e5, 0.135, 0.005),
             f("simulated {:.3f}", untouched / 1e5));
    const double ids = std::exp2(65), million = 1e12 / ids, billion = 1e18 / ids;
    c.report("64-bit ids: 2.7e-8 for a million, 0.0271 (exactly 0.0267) for a billion",
             close(million, 2.7e-8, 0.01) && near(billion, 0.0271, 5e-5) && near(-std::expm1(-billion), 0.0267, 5e-5) &&
                 close(ids, 3.69e19, 1e-3) && near(billion / million, 1e6, 1e-3));
    c.report("the shortcut is 1.4% too high there", near(100 * (billion / -std::expm1(-billion) - 1), 1.4, 0.05));
}

void curvature(Checks& c) {
    c.section("7. Curvature, minima and convexity");
    const Checkpoint job;
    const Fn waste = [&](double t) { return job.waste(t); };
    bool table = true;
    for (const auto& [t, save, repeat, both, s] : std::vector<std::array<double, 5>>{{10, 20, 5, 25, -1.5},
                                                                                     {15, 13.3, 7.5, 20.8, -0.39},
                                                                                     {20, 10, 10, 20, 0},
                                                                                     {30, 6.7, 15, 21.7, 0.28},
                                                                                     {40, 5, 20, 25, 0.38}})
        table &= near(200 / t, save, 0.05) && near(t / 2, repeat, 0.05) && near(100 * waste(t), both, 0.05) &&
                 near(100 * slope(waste, t), s, 0.0051) && near(slope(waste, t), job.slope(t), 1e-9);
    c.report("the table of intervals, with measured slopes", table);
    Random rng(4);
    double lost = 0, clock = 0;
    for (int crash = 0; crash < 200000; ++crash) {
        lost += rng.uniform(0, 20);
        clock += 100;
    }
    c.report("a crash at a random moment repeats half an interval on average", near(lost / clock, 0.10, 0.001));
    c.report("15 minutes: 4% more; 30 minutes: 8% more",
             near(waste(15) / waste(20) - 1, 0.04, 0.003) && near(waste(30) / waste(20) - 1, 0.08, 0.004));
    c.report("second derivative 4/t³, 0.0005 at 20; missing by 2 minutes costs 0.1 points",
             close(bend(waste, 20), 0.0005, 1e-3) && near(job.curvature(20), 0.0005) && near(0.5 * 0.0005 * 4, 0.001) &&
                 near(100 * (waste(22) - waste(20)), 0.1, 0.02));
    bool rule = true;
    for (const double a : {0.3, 2.0, 700.0})
        for (const double b : {0.01, 4.0}) {
            const Fn cost = [&](double t) { return a / t + b * t; };
            const double best = std::sqrt(a / b);
            const auto more = [&](double miss) { return cost(best * (1 + miss)) / cost(best) - 1; };
            rule &= near(slope(cost, best), 0, 1e-6 * b) && near(more(0.1), 0.005, 0.0007) &&
                    near(more(-0.1), 0.005, 0.0007) && near(more(0.2), 0.02, 0.0051) && near(more(-0.2), 0.02, 0.0051);
        }
    c.report("a/t + bt: a miss of 10% costs about 0.5%, a miss of 20% about 2%", rule);
    const auto bloom = [](double k) { return 100 * std::pow(1 - std::exp(-k / 10), k); };
    int best_k = 1;
    for (int k = 1; k <= 30; ++k)
        if (bloom(k) < bloom(best_k)) best_k = k;
    c.report("Bloom filter, 10 bits per key: 7 is best with 0.82%, 5 gives 0.94%, 9 gives 0.91%",
             best_k == 7 && near(bloom(7), 0.82, 5e-3) && near(bloom(5), 0.94, 5e-3) && near(bloom(9), 0.91, 5e-3));

    const Fn valley = [](double x) { return x * x; }, hill = [](double x) { return -x * x; },
             step = [](double x) { return x * x * x; };
    c.report("slope 0 three times: valley, hill, step", near(slope(valley, 0), 0) && near(slope(hill, 0), 0) &&
                                                            near(slope(step, 0), 0, 1e-9) && bend(valley, 0) > 1.9 &&
                                                            bend(hill, 0) < -1.9 && near(bend(step, 0), 0, 1e-6));
    const Fn yes_no = [](double p) { return p * (1 - p); };
    bool worst = near(slope(yes_no, 0.5), 0) && near(slope(yes_no, 0.2), 1 - 2 * 0.2, 1e-9);
    for (double p = 0; p <= 1; p += 0.01) worst &= yes_no(p) <= yes_no(0.5);
    c.report("p(1 − p): slope 1 − 2p, which is 0 at 1/2, its largest value: concave, bend −2",
             worst && close(bend(yes_no, 0.3), -2, 1e-5));
    bool under = true, exp_line = true;
    for (double at = -3; at <= 3; at += 0.5)
        for (double x = -4; x <= 4; x += 0.1) {
            under &= std::exp(x) >= std::exp(at) + std::exp(at) * (x - at) - 1e-12;
            exp_line &= std::exp(x) >= 1 + x;
        }
    c.report("a convex curve lies above all its tangents; e^x ≥ 1 + x", under && exp_line);
    // The loss of a temperature setting: the second derivative is the average variance of the scores.
    std::vector<std::array<double, 4>> scores(50);
    for (auto& row : scores)
        for (double& z : row) z = rng.gauss(0, 2);
    const auto nll = [&](double beta) {
        double total = 0;
        for (const auto& z : scores) {
            double sum = 0;
            for (const double v : z) sum += std::exp(beta * v);
            total += -beta * z[0] + std::log(sum);
        }
        return total / 50;
    };
    double variance = 0, mean_minus_right = 0;
    for (const auto& z : scores) {
        double sum = 0, m = 0, sq = 0;
        for (const double v : z) sum += std::exp(0.6 * v);
        for (const double v : z) {
            m += v * std::exp(0.6 * v) / sum;
            sq += v * v * std::exp(0.6 * v) / sum;
        }
        variance += (sq - m * m) / 50;
        mean_minus_right += (m - z[0]) / 50;
    }
    c.report("temperature loss: slope = mean of (average score − right score), bend = average variance",
             near(slope(nll, 0.6), mean_minus_right, 1e-7) && close(bend(nll, 0.6), variance, 1e-4) && variance > 0);
    const Fn parabola = [](double x) { return 3 * (x - 2) * (x - 2) + 1; };
    c.report("Newton's step lands at the bottom of a parabola",
             near(7 - slope(parabola, 7) / bend(parabola, 7), 2, 1e-5));
    double squares = 0;
    std::vector<double> inputs(20);
    for (double& x : inputs) {
        x = rng.gauss(0, 1);
        squares += x * x;
    }
    const auto output_change = [&](double delta) {
        double s = 0;
        for (const double x : inputs) s += delta * x * (delta * x);
        return s;
    };
    c.report("a rounding error in one weight: slope 0, cost exactly half the bend times its square",
             near(slope(output_change, 0), 0, 1e-9) && near(output_change(0.03), 0.5 * 2 * squares * 0.0009, 1e-12));
    const Fn g = [](double n) { return 0.95 / n + 0.001 * n; };
    const auto speedup = [&](double n) { return 1 / (0.049 + g(n)); };
    int best_n = 1;
    for (int n = 1; n <= 300; ++n)
        if (speedup(n) > speedup(best_n)) best_n = n;
    c.report("cluster: best at √950 = 30.8, so 31 servers: 9.04 times; 25 servers: 8.93 times",
             near(std::sqrt(950), 30.8, 0.05) && near(slope(g, std::sqrt(950)), 0, 1e-9) && best_n == 31 &&
                 near(speedup(31), 9.04, 5e-3) && near(speedup(25), 8.93, 5e-3) && near(speedup(1), 1));
    c.report("that is 1% slower, and the bend 1.9/n³ is always positive",
             near(1 - speedup(25) / speedup(31), 0.01, 0.003) && close(bend(g, 5), 1.9 / 125, 1e-4));
}

void practice(Checks& c) {
    c.section("8. Mixed practice");
    c.report("1: slope 48; the cost grows by 0.4824",
             near(slope([](double x) { return 4 * x * x * x; }, 2), 48, 1e-6) &&
                 near(4 * std::pow(2.01, 3) - 32, 0.4824, 5e-5));
    const auto neuron = [](double w, double b) { return 0.5 * std::pow(3 * w + b - 5, 2); };
    c.report("2: slopes 2 for the bias and 6 for the weight",
             near(slope([&](double b) { return neuron(2, b); }, 1), 2, 1e-7) &&
                 near(slope([&](double w) { return neuron(w, 1); }, 2), 6, 1e-7));
    c.report("3: 26.2 hours, the shortcut says 26.3",
             near(8760 * (1 - std::pow(0.9999, 30)), 26.2, 0.05) && near(8760 * 0.003, 26.3, 0.05));
    c.report("4: one side with h = 1e-12 measures 3.0003",
             near(one_sided(curve("cube").value, 1, 1e-12), 3.0003, 5e-5));
    c.report("5: 40-bit ids for 100,000 objects: 0.45%",
             near(-std::expm1(-5e9 / std::exp2(40)), 0.0045, 5e-5) && close(std::exp2(40), 1.1e12, 1e-3));
    c.report("6: bandwidth +1,300 KB/s per month, 6.5% = 4% + 2.5%",
             near(slope([](double t) { return (500 + 20 * t) * (40 + t); }, 0), 1300, 1e-4) &&
                 near(1300 / 20000.0, 20 / 500.0 + 1 / 40.0));
    const Fn cache = [](double gb) { return 3 * gb + 1200 / gb; };
    c.report("7: 20 GB cost 120; 16 GB cost 123 (2.5% more), 32 GB cost 133.5 (11% more)",
             near(slope(cache, 20), 0, 1e-7) && near(cache(20), 120) && near(cache(16), 123) &&
                 near(cache(32), 133.5) && near(123 / 120.0, 1.025) && near(133.5 / 120, 1.11, 5e-3));
    c.report("8: 0.19^5 = 0.00025", near(1 - 0.81, 0.19) && near(std::pow(0.19, 5), 0.00025, 5e-6));
    c.report("10: 100 times smaller step, 10,000 times smaller error: slope 2",
             near(std::log10(1e-2 / 1e-6) / std::log10(1e-1 / 1e-3), 2));
}

}  // namespace

int main() {
    Checks checks("Derivatives");
    limits(checks);
    the_derivative(checks);
    rules(checks);
    the_chain_rule(checks);
    s_curves(checks);
    small_changes(checks);
    curvature(checks);
    practice(checks);
    return checks.finish();
}
