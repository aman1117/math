/// Draw the pictures used in optimization/README.md (saved to optimization/images/). Every number in
/// them is computed here.
///
///     ./run optimization/make_figures
#include <cmath>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "optimization/examples.hpp"
#include "optimization/nets.hpp"
#include "optimization/optimizers.hpp"

using namespace lab;
using namespace lab::plot;
using namespace optimization;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#d5ecd5", PALE_RED = "#fbe0e0";

void save(Figure& fig, const std::string& name) { fig.save("optimization/images/" + name + ".svg"); }

std::vector<double> range(double lo, double hi, double step) { return arange(lo, hi + step / 2, step).vec(); }
/// The height of a curve at every x.
template <class F>
std::vector<double> heights(const std::vector<double>& x, F fn) {
    std::vector<double> y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}
/// Numbers such as 1,000 on an axis.
std::string plain(double v) { return f("{:,.0f}", v); }

// ---------------------------------------------------------------- 1. the square-root rule

void fig_square_root_rule() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> x = geomspace(8, 1250, 200).vec();
    a.plot(x, heights(x, [](double g) { return 10000 / g; }), color(BLUE), lw(2));
    a.plot(x, x, color(ORANGE), lw(2));
    a.plot(x, heights(x, [](double g) { return 10000 / g + g; }), color("black"), lw(2.6));
    a.plot({10, 100, 1000}, {1010, 200, 1010}, "o", color("black"), ms(8), zorder(3));
    a.text(12.5, 1010, "10 groups: 1,010", va("center"), fontsize(10));
    a.text(100, 262, "100 groups: 200", ha("center"), fontsize(11), bold(), color(GREEN));
    a.text(800, 1010, "1,000 groups: 1,010", ha("right"), va("center"), fontsize(10));
    a.text(1250, 62, "one group: 10,000 / x", ha("right"), fontsize(10), color(BLUE));
    a.text(9, 62, "centres: x", fontsize(10), color(ORANGE));
    a.set_xscale("log");
    a.set_xlim(7, 1500);
    a.set_ylim(0, 1200);
    a.set_xticks({10, 30, 100, 300, 1000}, {"10", "30", "100", "300", "1,000"});
    a.yformat(plain);
    a.set_xlabel("number of groups x");
    a.set_ylabel("comparisons per query");
    a.set_title("One cost falls, one grows");
    Axes& b = *ax[1];
    const std::vector<double> z = range(45, 250, 1);
    const auto saving = [](double g) { return 10000 / (g * g); };
    std::vector<double> left, right;
    for (const double g : z) (g <= 100 ? left : right).push_back(g);
    b.fill_between(left, heights(left, saving), std::vector<double>(left.size(), 1.0), fc(PALE_GREEN), ec("none"),
                   zorder(0.5));
    b.fill_between(right, heights(right, saving), std::vector<double>(right.size(), 1.0), fc(PALE_RED), ec("none"),
                   zorder(0.5));
    b.plot(z, heights(z, saving), color(BLUE), lw(2.2));
    b.axhline(1, color(ORANGE), lw(2.2));
    b.plot({100}, {1}, "o", color("black"), ms(8), zorder(3));
    b.text(80, 3.1, "what one more group saves", fontsize(10.5), color(BLUE));
    b.text(248, 1.12, "what it costs: 1 comparison", ha("right"), fontsize(10.5), color(ORANGE));
    b.text(72, 1.35, "go on", ha("center"), fontsize(11), color(GREEN), bold());
    b.text(195, 0.62, "stop", ha("center"), va("center"), fontsize(11), color(RED), bold());
    b.text(104, 0.42, "x = 100", fontsize(10));
    b.set_xlim(45, 250);
    b.set_ylim(0, 5);
    b.set_xlabel("number of groups x");
    b.set_ylabel("comparisons");
    b.set_title("The best point: saving = cost");
    save(fig, "square_root_rule");
}

// ---------------------------------------------------------------- 2. the step size

void fig_step_size() {
    Figure fig(12, 7.2);
    fig.grid(2, 3, {.height_ratios = {3.2, 2.2}});
    const std::vector<double> w = range(-7.2, 7.2, 0.1);
    const auto loss = [](double v) { return v * v; };
    const std::vector<std::tuple<double, std::string, std::string>> runs = {
        {0.25, "η = 0.25: arrives", GREEN},
        {0.75, "η = 0.75: jumps, but arrives", ORANGE},
        {1.25, "η = 1.25: explodes", RED}};
    int k = 0;
    for (const auto& [eta, name, tone] : runs) {
        Axes& a = fig.cell(0, k++);
        a.plot(w, heights(w, loss), color(GREY), lw(1.6));
        double at = 4;
        const int steps = eta > 1 ? 2 : 4;
        for (int t = 0; t <= steps; ++t) {
            a.plot({at}, {loss(at)}, "o", color(tone), ms(8), zorder(3));
            const double next = at - eta * 2 * at;
            if (t < 3 && (eta < 1 || t < 1)) {
                const double dx = at > 0 ? 0.35 : -0.35;
                a.text(at + dx, loss(at), f("{}", t), ha(at > 0 ? "left" : "right"), va(eta > 1 ? "center" : "top"),
                       fontsize(10.5), color(tone), bold());
            }
            if (t < steps && std::abs(next) < 7.2)
                a.arrow({at, loss(at)}, {next, loss(next)}, color(tone), lw(1.6), shrink(5));
            if (std::abs(next) >= 7.2) {
                a.arrow({at, loss(at)}, {4.2, 47}, color(tone), lw(1.6), shrink(5));
                a.text(at - 0.35, loss(at), "1", ha("right"), va("center"), fontsize(10.5), color(tone), bold());
                a.text(4.3, 41.5, "to w = 9", ha("right"), va("center"), fontsize(10), color(tone));
                break;
            }
            at = next;
        }
        a.set_xlim(-7.2, 7.2);
        a.set_ylim(-1.5, 50);
        a.set_xlabel("weight w");
        if (k == 1) a.set_ylabel("loss w²");
        a.set_title(name, color(tone), bold());
    }
    Axes& b = fig.cell(1, 0, 1, 3);
    const std::vector<double> e = range(0, 1.4, 0.005);
    b.axvspan(0, 0.5, fc(PALE_GREEN), ec("none"), zorder(0.2));
    b.axvspan(0.5, 1, fc(PALE_ORANGE), ec("none"), zorder(0.2));
    b.axvspan(1, 1.4, fc(PALE_RED), ec("none"), zorder(0.2));
    b.axhline(1, color(GREY), ls("--"), lw(1.3));
    b.plot(e, heights(e, [](double v) { return std::abs(1 - 2 * v); }), color("black"), lw(2.4));
    for (const auto& [eta, name, tone] : runs)
        b.plot({eta}, {std::abs(1 - 2 * eta)}, "o", color(tone), ms(10), zorder(3));
    b.text(0.13, 1.25, "same side", ha("center"), fontsize(10.5), color(GREEN));
    b.text(0.75, 1.25, "jumps over the minimum", ha("center"), fontsize(10.5), color(ORANGE));
    b.text(1.12, 1.55, "explodes", ha("center"), fontsize(10.5), color(RED));
    b.text(0.5, 0.36, "one step", ha("center"), fontsize(10.5));
    b.text(0.012, 1.05, "above this line w grows", fontsize(9.5), color(GREY));
    b.set_xlim(0, 1.4);
    b.set_ylim(0, 1.8);
    b.set_xticks({0, 0.25, 0.5, 0.75, 1, 1.25}, {"0", "0.25", "1/a = 0.5", "0.75", "2/a = 1", "1.25"});
    b.set_xlabel("learning rate η");
    b.set_ylabel("|1 − ηa|");
    b.set_title("By how much one step multiplies the distance to the minimum (curvature a = 2)");
    save(fig, "step_size");
}

// ---------------------------------------------------------------- 3. a saddle

void fig_saddle() {
    const auto loss = [](double a, double b) { return 0.5 * (a * b - 1) * (a * b - 1); };
    const auto walk = [&](double a, double b, int steps) {
        std::vector<double> as = {a}, bs = {b}, ls = {loss(a, b)};
        for (int t = 0; t < steps; ++t) {
            const double e = a * b - 1, da = e * b, db = e * a;
            a -= 0.1 * da;
            b -= 0.1 * db;
            as.push_back(a);
            bs.push_back(b);
            ls.push_back(loss(a, b));
        }
        return std::tuple(as, bs, ls);
    };
    Figure fig(12, 5);
    auto ax = fig.subplots(1, 2);
    Axes& c = *ax[0];
    const i64 cells = 51;  // an odd number, so that the axes A = 0 and B = 0 are grid lines
    const ArrD g = linspace(-1.9, 1.9, cells);
    ArrD z({cells, cells});
    for (i64 r = 0; r < cells; ++r)
        for (i64 k = 0; k < cells; ++k) z(r, k) = loss(g[k], g[r]);
    c.contourf(g.vec(), g.vec(), z, levels({0, 0.02, 0.08, 0.18, 0.32, 0.5, 0.75, 1.1, 1.7, 2.6, 4, 7, 11}),
               colors({"#e6f2e6", "#d8ead8", "#cbe1cf", "#c0d9cc", "#b7d0cf", "#d9dbe6", "#d0d2e0", "#c6c8d9",
                       "#bcbfd2", "#b2b5cb", "#a8abc4", "#9ea1bd"}));
    c.contour(g.vec(), g.vec(), z, levels({0.5}), color("white"), lw(2));
    const std::vector<double> h = range(0.55, 1.9, 0.02);
    c.plot(h, heights(h, [](double a) { return 1 / a; }), color(GREEN), lw(2.4), ls("--"));
    const std::vector<double> hm = range(-1.9, -0.55, 0.02);
    c.plot(hm, heights(hm, [](double a) { return 1 / a; }), color(GREEN), lw(2.4), ls("--"));
    const auto [a1, b1, l1] = walk(0.001, 0.001, 140);
    const auto [a2, b2, l2] = walk(1, 0, 140);
    c.plot(a1, b1, color(ORANGE), lw(2.6), zorder(3));
    c.plot(a2, b2, color(BLUE), lw(2.6), zorder(3));
    c.plot({0}, {0}, "o", color(RED), ms(10), zorder(4));
    c.plot({1}, {0}, "o", color(BLUE), ms(9), zorder(4));
    c.plot({a1.back(), a2.back()}, {b1.back(), b2.back()}, "*", color(GREEN), ms(15), zorder(4));
    c.text(-0.08, -0.12, "saddle\n(0, 0)", ha("right"), va("top"), fontsize(10.5), color(RED), bold());
    c.text(1.08, -0.05, "A random, B = 0", va("top"), ha("center"), fontsize(10.5), color(BLUE), bold());
    c.text(-0.95, 1.2, "higher", ha("center"), fontsize(11), color("#444444"));
    c.text(0.95, -1.3, "higher", ha("center"), fontsize(11), color("#444444"));
    c.text(1.32, 1.02, "A·B = 1:\nloss 0", fontsize(10.5), color(GREEN), bold());
    c.text(-1.32, -1.02, "A·B = 1:\nloss 0", ha("right"), va("top"), fontsize(10.5), color(GREEN), bold());
    c.set_xlabel("A");
    c.set_ylabel("B");
    c.set_aspect_equal();
    c.set_title("The loss ½ (A·B − 1)² from above");
    Axes& d = *ax[1];
    const std::vector<double> t = range(0, 140, 1);
    d.plot(t, std::vector<double>(141, 0.5), color(RED), lw(2.4));
    d.plot(t, l1, color(ORANGE), lw(2.4));
    d.plot(t, l2, color(BLUE), lw(2.4));
    d.text(138, 0.512, "start (0, 0): stays for ever", ha("right"), fontsize(10.5), color(RED));
    d.text(83, 0.2, "start (0.001, 0.001):\na long flat part,\nthen a sudden fall", fontsize(10.5), color(ORANGE));
    d.text(14, 0.045, "start (1, 0):\nlearns at once", fontsize(10.5), color(BLUE));
    d.set_ylim(0, 0.6);
    d.set_xlim(0, 140);
    d.set_xlabel("step");
    d.set_ylabel("loss");
    d.set_title("Three starts with nearly the same loss");
    save(fig, "saddle");
}

// ---------------------------------------------------------------- 4. small batches

void fig_small_batches() {
    const Regression data;
    const ArrD start({Regression::INPUTS, 1});
    Generator rng(1);
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    // The weight with the largest gradient, example by example, at the start of the training.
    const ArrD residual = matmul(data.X, start) - data.y;
    const i64 weight = argmax(abs(data.gradient(start)));
    ArrD single({Regression::EXAMPLES});
    for (i64 i = 0; i < Regression::EXAMPLES; ++i) single[i] = data.X(i, weight) * residual[i];
    const double exact = mean(single), sigma = stddev(single);
    const std::vector<i64> sizes = {1, 4, 16, 64, 256, 1024};
    std::vector<double> at, low, high;
    for (double x = -0.45; x <= 5.46; x += 0.05) {
        const double B = std::pow(4.0, x);
        at.push_back(x);
        low.push_back(exact - 2 * sigma / std::sqrt(B));
        high.push_back(exact + 2 * sigma / std::sqrt(B));
    }
    a.fill_between(at, low, high, fc(PALE), ec("none"), zorder(0.5));
    double farthest = 0;
    for (std::size_t s = 0; s < sizes.size(); ++s) {
        std::vector<double> x, y;
        for (int r = 0; r < 150; ++r) {
            double g = 0;
            for (i64 b = 0; b < sizes[s]; ++b)
                g += single[rng.integers(Regression::EXAMPLES)] / static_cast<double>(sizes[s]);
            x.push_back(static_cast<double>(s) + rng.uniform(-0.28, 0.28));
            y.push_back(g);
            farthest = worse(farthest, std::abs(g - exact));
        }
        a.plot(x, y, "o", color(BLUE), ms(2.6), alpha(0.65), zorder(2));
    }
    a.axhline(exact, color(GREEN), lw(2.2), zorder(3));
    a.set_xlim(-0.5, 5.5);
    a.set_ylim(exact - 1.05 * farthest, exact + 1.05 * farthest);
    a.set_xticks({0, 1, 2, 3, 4, 5}, {"1", "4", "16", "64", "256", "1,024"});
    a.axhline(0, color(GREY), ls(":"), lw(1.2), zorder(0.6));
    a.text(5.4, exact + 0.25 * farthest, "exact gradient\n(all 10,000 examples)", ha("right"), fontsize(10.5),
           color(GREEN), bold());
    a.text(5.4, exact - 0.72 * farthest, "each dot: one random batch\nband: ±2σ/√B", ha("right"), fontsize(10),
           color(BLUE));
    a.set_xlabel("batch size B");
    a.set_ylabel("gradient of one weight");
    a.set_title("Right on average, and less noisy with √B");

    Axes& b = *ax[1];
    const double lowest = data.loss(data.best);
    const auto excess = [&](const ArrD& w) { return data.loss(w) - lowest; };
    std::vector<double> read_full = {1}, loss_full = {excess(start)};
    ArrD w = start;
    for (int t = 1; t <= 100; ++t) {
        read_full.push_back(static_cast<double>(t - 1) * 10000 + 9999.9);
        loss_full.push_back(loss_full.back());  // nothing moves while the gradient is being calculated
        w -= data.gradient(w) * 1.0;
        read_full.push_back(static_cast<double>(t) * 10000);
        loss_full.push_back(excess(w));
    }
    std::vector<double> read_small = {1, 31.9}, loss_small = {excess(start), excess(start)};
    w = start;
    for (int t = 1, next = 1; t <= 31250; ++t) {
        w -= data.batch_gradient(w, rng.integers(0, Regression::EXAMPLES, 32)) * 0.1;
        if (t < next) continue;
        read_small.push_back(32.0 * t);
        loss_small.push_back(excess(w));
        next = std::max(t + 1, static_cast<int>(t * 1.04));
    }
    b.plot(read_full, loss_full, color(GREY), lw(2.4));
    b.plot(read_small, loss_small, color(ORANGE), lw(2.2));
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_xlim(20, 1.05e6);
    b.set_ylim(1e-4, 30);
    b.set_xticks({100, 1000, 10000, 100000, 1000000}, {"100", "1,000", "10,000", "100,000", "1 million"});
    b.text(9000, 13, "all 10,000 examples per step", ha("right"), fontsize(10.5), color("#444444"));
    b.text(900, 0.02, "32 examples\nper step", ha("right"), fontsize(10.5), color(ORANGE), bold());
    b.text(1.0e6, 0.03, "small batches\nkeep jumping", ha("right"), fontsize(10), color(ORANGE));
    b.set_xlabel("examples read");
    b.set_ylabel("loss above the lowest possible");
    b.set_title("The same work, two ways to spend it");
    save(fig, "small_batches");
}

// ---------------------------------------------------------------- 5. momentum and Adam in a valley

void fig_valley() {
    const Valley valley;
    const Numbers start = valley.point(-10, 1);
    const std::vector<Optimizer> all = optimizers();
    const std::vector<std::tuple<int, std::string, std::string>> shown = {
        {0, "SGD", GREY}, {1, "SGD + momentum", ORANGE}, {3, "Adam", BLUE}};
    Figure fig(12, 5);
    fig.grid(1, 2, {.width_ratios = {1.25, 1}});
    Axes& a = fig.cell(0, 0);
    const ArrD gx = linspace(-11, 3.4, 150), gy = linspace(-7.2, 2.8, 110);
    ArrD z({110, 150});
    for (i64 r = 0; r < 110; ++r)
        for (i64 k = 0; k < 150; ++k) z(r, k) = valley.loss({gx[k], gy[r]});
    a.contour(gx.vec(), gy.vec(), z, levels({2, 10, 30, 80, 200, 500, 1000}), color("#c9c9c9"), lw(1));
    Axes& b = fig.cell(0, 1);
    for (const auto& [index, name, tone] : shown) {
        const Optimizer& o = all[static_cast<std::size_t>(index)];
        const Best best = best_rate(o, valley, start);
        const std::vector<Numbers> points = path(o, valley, start, best.lr, 220);
        std::vector<double> x, y, t, loss;
        for (std::size_t i = 0; i < points.size(); ++i) {
            if (i <= 60) {
                x.push_back(points[i][0]);
                y.push_back(points[i][1]);
            }
            t.push_back(static_cast<double>(i));
            loss.push_back(valley.loss(points[i]) / valley.loss(start));
        }
        a.plot(x, y, "o-", color(tone), ms(3), lw(1.5), zorder(name == "SGD" ? 2 : 2.5));
        a.plot({x.back()}, {y.back()}, "o", color(tone), ms(9), zorder(3));
        b.plot(t, loss, color(tone), lw(2.2), label(f("{}: {} steps", name, best.steps)));
    }
    a.plot({start[0]}, {start[1]}, "s", color("black"), ms(8), zorder(4));
    a.plot({0}, {0}, "*", color(GREEN), ms(16), zorder(4));
    a.text(start[0] - 0.2, start[1] + 0.45, "start", ha("center"), fontsize(10.5));
    a.text(0.4, -0.75, "lowest\nloss", fontsize(10.5), color(GREEN), va("top"));
    a.set_xlim(-11, 3.4);
    a.set_ylim(-7.2, 2.8);
    a.set_aspect_equal();
    a.set_xlabel("weight w1");
    a.set_ylabel("weight w2");
    a.set_title("60 steps in the same valley");
    b.axhline(1e-3, color(GREEN), ls("--"), lw(1.4));
    b.text(72, 1.25e-3, "a thousandth of the first loss", fontsize(10), color(GREEN));
    b.set_yscale("log");
    b.set_ylim(1e-6, 2);
    b.set_xlim(0, 220);
    b.set_xlabel("step");
    b.set_ylabel("loss compared with the start");
    b.set_title("How fast the loss falls");
    b.legend(loc("lower left"));
    save(fig, "valley");
}

// ---------------------------------------------------------------- 6. bias correction

void fig_bias_correction() {
    const std::vector<double> t = geomspace(1, 5000, 300).vec();
    const auto m = [](double k) { return 1 - std::pow(0.9, k); };
    const auto v = [](double k) { return 1 - std::pow(0.999, k); };
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.axhline(1, color(GREEN), lw(2.6));
    a.plot(t, heights(t, m), color(ORANGE), lw(2.2));
    a.plot(t, heights(t, v), color(BLUE), lw(2.2));
    a.text(1.15, 1.035, "corrected: right from the first step", fontsize(10.5), color(GREEN), bold());
    a.text(9, 0.56, "m without\ncorrection", fontsize(10.5), color(ORANGE), va("top"));
    a.text(230, 0.42, "v without\ncorrection", fontsize(10.5), color(BLUE), ha("right"));
    a.set_ylim(0, 1.18);
    a.set_ylabel("running average");
    a.set_title("The gradient is 1 in every step");
    Axes& b = *ax[1];
    b.axhline(1, color(GREEN), lw(2.6));
    b.plot(t, heights(t, [&](double k) { return m(k) / std::sqrt(v(k)); }), color(RED), lw(2.4));
    b.plot({1, 12}, {m(1) / std::sqrt(v(1)), m(12) / std::sqrt(v(12))}, "o", color(RED), ms(8), zorder(3));
    b.text(1.25, m(1) / std::sqrt(v(1)) - 0.15, "step 1: 3.2 times", fontsize(10.5), color(RED), va("top"));
    b.text(18, 6.72, "step 12: 6.6 times", fontsize(10.5), color(RED), va("center"));
    b.text(1.15, 1.2, "with correction: exactly η", fontsize(10.5), color(GREEN), bold());
    b.set_ylim(0, 7.4);
    b.set_ylabel("length of the step, in units of η");
    b.set_title("What Adam would do without the hats");
    for (Axes* p : ax) {
        p->set_xscale("log");
        p->set_xlim(1, 5000);
        p->set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
        p->set_xlabel("step t");
    }
    save(fig, "bias_correction");
}

// ---------------------------------------------------------------- 7. learning-rate schedules

void fig_schedule() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> t = range(0, 1999, 1);
    a.axvspan(0, 100, fc(PALE_ORANGE), ec("none"), zorder(0.2));
    a.plot(t, heights(t, [](double s) { return 1000 * lr_at(static_cast<int>(s), 0.003, 100, 2000); }), color(BLUE),
           lw(2.6));
    a.plot({100, 1050, 1999}, {3, 1.65, 0.3}, "o", color(BLUE), ms(7), zorder(3));
    a.text(140, 3.06, "highest rate 0.003", fontsize(10.5), color(BLUE));
    a.text(1090, 1.7, "halfway: 0.00165", fontsize(10.5), color(BLUE));
    a.text(1990, 0.09, "end: 0.0003", ha("right"), fontsize(10.5), color(BLUE));
    a.text(120, 0.3, "warmup:\n100 steps", fontsize(10), color(ORANGE));
    a.set_xlim(0, 2020);
    a.set_ylim(0, 3.4);
    a.set_xticks({0, 500, 1000, 1500, 2000}, {"0", "500", "1,000", "1,500", "2,000"});
    a.set_xlabel("training step");
    a.set_ylabel("learning rate (thousandths)");
    a.set_title("The schedule of the mini-GPT");
    Axes& b = *ax[1];
    const int steps = 200, runs = 20000;
    const std::vector<double> s = range(0, steps, 1);
    const Numbers large = typical_distance([](int) { return 0.1; }, 20, steps, runs, 0),
                  small = typical_distance([](int) { return 0.02; }, 20, steps, runs, 1),
                  both = typical_distance([](int k) { return lr_at(k, 0.1, 10, 200); }, 20, steps, runs, 2);
    b.plot(s, large, color(ORANGE), lw(2.2));
    b.plot(s, small, color(GREY), lw(2.2));
    b.plot(s, both, color(BLUE), lw(2.6));
    b.text(56, 0.57, f("constant 0.1: stays at {:.2f}", large.back()), fontsize(10.5), color(ORANGE));
    b.text(76, 5.2, f("constant 0.02: {:.2f} at the end", small.back()), fontsize(10.5), color("#555555"));
    b.text(100, 0.215, f("schedule: {:.2f} at the end", both.back()), ha("center"), fontsize(10.5), color(BLUE),
           bold());
    b.set_yscale("log");
    b.set_ylim(0.13, 25);
    b.set_xlim(0, 200);
    b.set_yticks({0.2, 0.5, 1, 2, 5, 10, 20}, {"0.2", "0.5", "1", "2", "5", "10", "20"});
    b.set_xlabel("step (one random example each)");
    b.set_ylabel("typical distance from the best w");
    b.set_title("First fast, then quiet");
    save(fig, "schedule");
}

// ---------------------------------------------------------------- 8. regularisation

void fig_regularisation() {
    const NoisyCurve sample(4);
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> x = range(-1, 1, 0.005);
    const ArrD wild = sample.fit(0), calm = sample.fit(0.01);
    a.plot(x, heights(x, NoisyCurve::truth), color(GREY), lw(1.8), ls("--"), label("the truth"));
    a.plot(x, heights(x, [&](double v) { return NoisyCurve::predict(wild, v); }), color(RED), lw(2.2),
           label("λ = 0: through every point"));
    a.plot(x, heights(x, [&](double v) { return NoisyCurve::predict(calm, v); }), color(GREEN), lw(2.4),
           label("λ = 0.01"));
    a.plot(sample.x, sample.y, "o", color("black"), ms(8), zorder(4), label("ten noisy points"));
    a.set_ylim(-3.2, 3.6);
    a.set_xlim(-1.03, 1.03);
    a.set_xlabel("input x");
    a.set_ylabel("output y");
    a.set_title("A polynomial with 10 weights");
    a.legend(loc("upper left"));
    Axes& b = *ax[1];
    const std::vector<double> lambdas = geomspace(1e-7, 100, 46).vec();
    std::vector<double> training(lambdas.size()), fresh(lambdas.size());
    const int samples = 200;
    for (int s = 0; s < samples; ++s) {
        const NoisyCurve c(static_cast<u64>(1000 + s));
        for (std::size_t k = 0; k < lambdas.size(); ++k) {
            const ArrD w = c.fit(lambdas[k]);
            training[k] += c.training_error(w) / samples;
            fresh[k] += NoisyCurve::new_error(w) / samples;
        }
    }
    const std::size_t best = static_cast<std::size_t>(std::min_element(fresh.begin(), fresh.end()) - fresh.begin());
    b.plot(lambdas, training, color(BLUE), lw(2.2));
    b.plot(lambdas, fresh, color(ORANGE), lw(2.4));
    b.plot({lambdas[best]}, {fresh[best]}, "o", color(GREEN), ms(9), zorder(3));
    b.set_xscale("log");
    b.set_ylim(0, 0.8);
    b.set_xlim(1e-7, 100);
    b.text(lambdas[best], fresh[best] + 0.03, "best", ha("center"), fontsize(10.5), color(GREEN), bold());
    b.text(2.2e-7, 0.66, "error on new points", fontsize(10.5), color(ORANGE), bold());
    b.text(2.2e-7, 0.13, "error on the ten points", fontsize(10.5), color(BLUE), bold());
    b.text(3e-5, 0.02, "too free", ha("center"), fontsize(10.5), color(GREY));
    b.text(12, 0.02, "too stiff", ha("center"), fontsize(10.5), color(GREY));
    b.set_xlabel("strength of the penalty λ");
    b.set_ylabel("typical error");
    b.set_title("Average over 200 samples");
    save(fig, "regularisation");
}

// ---------------------------------------------------------------- 9. a sum of random weights

void fig_sum_of_weights() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> z = {-4, -2, 0, 2, 4}, ways = {1, 4, 6, 4, 1};
    a.axvspan(-2, 2, fc(PALE), ec("none"), zorder(0.3));
    a.bar(z, ways, 1.1, color(BLUE), zorder(1.5));
    for (std::size_t i = 0; i < z.size(); ++i)
        a.text(z[i], ways[i] + 0.12, f("{:g} of 16", ways[i]), ha("center"), fontsize(10.5));
    a.arrow({0, 7.35}, {2, 7.35}, color(ORANGE), arrowstyle("<->"), lw(2), shrink(0));
    a.text(2.12, 7.35, "typical size: √4 = 2", va("center"), fontsize(11), color(ORANGE), bold());
    a.set_xlim(-5, 5.6);
    a.set_ylim(0, 8.2);
    a.set_xticks(z);
    a.set_xlabel("z = w1·x1 + w2·x2 + w3·x3 + w4·x4");
    a.set_ylabel("how many of the 16 ways");
    a.set_title("4 inputs of ±1, 4 weights of ±1");
    Axes& b = *ax[1];
    Generator rng(5);
    std::vector<double> n, size, scaled;
    for (const int k : {1, 4, 9, 16, 25, 36, 49, 64, 81, 100, 144, 196, 256}) {
        double squares = 0;
        for (int r = 0; r < 4000; ++r) {
            double s = 0;
            for (int i = 0; i < k; ++i) s += draw(rng, "coin");
            squares += s * s / 4000;
        }
        n.push_back(k);
        size.push_back(std::sqrt(squares));
        scaled.push_back(std::sqrt(squares / k));
    }
    const std::vector<double> t = range(0, 262, 1);
    b.plot(t, heights(t, [](double k) { return std::sqrt(k); }), color(ORANGE), lw(2.2));
    b.plot(n, size, "o", color(ORANGE), ms(7), zorder(3));
    b.plot(t, std::vector<double>(t.size(), 1.0), color(GREEN), lw(2.2));
    b.plot(n, scaled, "o", color(GREEN), ms(7), zorder(3));
    b.text(118, 11.9, "weights with std 1:\nz grows like √n", ha("right"), fontsize(10.5), color(ORANGE), bold());
    b.text(255, 1.6, "weights with std 1/√n: z stays at 1", ha("right"), fontsize(10.5), color(GREEN), bold());
    b.set_xlim(0, 265);
    b.set_ylim(0, 17.5);
    b.set_xlabel("number of inputs n");
    b.set_ylabel("typical size of z");
    b.set_title("More inputs need smaller weights");
    save(fig, "sum_of_weights");
}

// ---------------------------------------------------------------- 10. what happens layer by layer

void fig_layers() {
    const i64 width = 200;
    const double right = 1 / std::sqrt(static_cast<double>(width));
    const std::vector<std::tuple<std::string, double, std::string>> rows = {
        {"half of 1/√n", right / 2, GREY}, {"1/√n", right, GREEN}, {"4 times 1/√n", 4 * right, RED}};
    const std::vector<int> layers = {1, 3, 6, 10};
    Figure fig(12, 6.6);
    auto ax = fig.subplots(3, 4);
    std::vector<double> edges;
    for (int i = 0; i <= 50; ++i) edges.push_back(-1 + 0.04 * i);
    for (int r = 0; r < 3; ++r) {
        const auto& [name, sd, tone] = rows[static_cast<std::size_t>(r)];
        const Signal s = pass(10, width, fixed(sd), activation("tanh"), 0, 100);
        for (int k = 0; k < 4; ++k) {
            Axes& a = *ax[static_cast<std::size_t>(4 * r + k)];
            const std::size_t l = static_cast<std::size_t>(layers[static_cast<std::size_t>(k)]);
            a.hist(s.numbers[l].vec(), edges, color(tone));
            a.set_xlim(-1.02, 1.02);
            a.set_yticks({});
            a.set_xticks({-1, 0, 1}, {"−1", "0", "1"});
            a.set_title(f("{}size {:.2g}", r == 0 ? f("layer {}\n", l) : "", s.forward[l]), fontsize(r == 0 ? 12 : 11));
            if (k == 0) a.set_ylabel(f("std = {}", name), fontsize(11), color(tone), bold());
        }
    }
    save(fig, "layers");
}

// ---------------------------------------------------------------- 11. deep ReLU networks

void fig_depth() {
    const int layers = 50;
    const i64 width = 256;
    const std::vector<std::tuple<std::string, Rule, std::string>> rules = {
        {"√(3/n): a little too large", [](double in, double) { return std::sqrt(3 / in); }, RED},
        {"√(2/n): He", rule("he"), GREEN},
        {"√(1/n): Xavier", rule("xavier"), ORANGE},
        {"√(1/3n): evenly between ±1/√n", rule("default"), GREY}};
    Figure fig(12, 5);
    auto ax = fig.subplots(1, 2);
    const std::vector<double> l = range(0, layers, 1);
    for (const auto& [name, sd, tone] : rules) {
        const Signal s = pass(layers, width, sd, activation("relu"), 1);
        ax[0]->plot(l, s.forward, color(tone), lw(2.4), label(name));
        ax[1]->plot(l, s.backward, color(tone), lw(2.4));
    }
    for (Axes* a : ax) {
        a->axhline(1, color("black"), ls(":"), lw(1.2), zorder(0.5));
        a->set_yscale("log");
        a->set_ylim(1e-20, 1e7);
        a->set_yticks({1e-20, 1e-15, 1e-10, 1e-5, 1, 1e5}, {"10⁻²⁰", "10⁻¹⁵", "10⁻¹⁰", "10⁻⁵", "1", "10⁵"});
        a->set_xlim(0, layers);
        a->set_xlabel("layer");
    }
    ax[0]->legend(loc("lower left"));
    ax[0]->set_ylabel("typical size of the numbers");
    ax[1]->set_ylabel("typical size of the gradient");
    ax[0]->arrow({14, 1e6}, {36, 1e6}, color(GREY), lw(1.6), shrink(0));
    ax[1]->arrow({36, 1e6}, {14, 1e6}, color(GREY), lw(1.6), shrink(0));
    ax[0]->set_title("Forward: the signal, from left to right");
    ax[1]->set_title("Backward: the gradient, from right to left");
    save(fig, "depth");
}

// ---------------------------------------------------------------- 12. a budget

void fig_budget() {
    Figure fig(12, 5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const ArrD g = linspace(0, 7.5, 120);
    ArrD z({120, 120});
    for (i64 r = 0; r < 120; ++r)
        for (i64 k = 0; k < 120; ++k) z(r, k) = g[k] * g[k] + 2 * g[r] * g[r];
    a.contour(g.vec(), g.vec(), z, levels({6, 12, 36, 54, 80}), color("#c4c4c4"), lw(1.2));
    a.contour(g.vec(), g.vec(), z, levels({24}), color(GREEN), lw(2.6));
    a.plot({0, 6}, {6, 0}, color(BLUE), lw(2.6));
    a.plot({0, 1, 2, 3, 5, 6}, {6, 5, 4, 3, 1, 0}, "o", color(BLUE), ms(6), zorder(3));
    a.plot({4}, {2}, "o", color(GREEN), ms(12), zorder(4));
    a.text(4.3, 2.2, "best split: 4 and 2\ncost 24", fontsize(11), color(GREEN), bold(), bbox("white", "none", 0.15));
    a.text(0.75, 5.75, "budget: x + y = 6", fontsize(10.5), color(BLUE), bold());
    a.text(3.1, 3.12, "27", fontsize(10.5), color(BLUE));
    a.text(5.1, 1.12, "27", fontsize(10.5), color(BLUE));
    a.text(2.1, 4.12, "36", fontsize(10.5), color(BLUE));
    a.text(0.25, 3.38, "cost 24", fontsize(10), color(GREEN), va("top"));
    a.text(0.25, 2.38, "cost 12", fontsize(10), color(GREY), va("top"));
    a.text(0.25, 4.17, "cost 36", fontsize(10), color(GREY), va("top"));
    a.set_xlim(0, 7.5);
    a.set_ylim(0, 7);
    a.set_aspect_equal();
    a.set_xlabel("load on server 1: x (cost x²)");
    a.set_ylabel("load on server 2: y (cost 2y²)");
    a.set_title("The budget line touches the cheapest curve");
    Axes& b = *ax[1];
    const std::vector<double> v = range(0.2, 9.8, 0.02);
    const auto average = [](double visits) { return (freshness(9, visits) + freshness(1, 10 - visits)) / 2; };
    const std::vector<double> y = heights(v, average);
    const std::size_t best = static_cast<std::size_t>(std::max_element(y.begin(), y.end()) - y.begin());
    b.plot(v, y, color(BLUE), lw(2.6));
    b.plot({9}, {average(9)}, "o", color(RED), ms(10), zorder(3));
    b.plot({5}, {average(5)}, "o", color(GREY), ms(10), zorder(3));
    b.plot({v[best]}, {y[best]}, "o", color(GREEN), ms(11), zorder(3));
    b.text(8.85, average(9) - 0.012, "9 to 1, like the changes:\n0.632", ha("right"), va("top"), fontsize(10.5),
           color(RED), bold());
    b.text(4.85, average(5) + 0.006, "5 to 5: 0.685", ha("right"), fontsize(10.5), color("#555555"));
    b.text(v[best], y[best] + 0.008, f("best: {:.1f} to {:.1f}, {:.3f}", v[best], 10 - v[best], y[best]), ha("center"),
           fontsize(10.5), color(GREEN), bold());
    b.set_xlim(0, 10);
    b.set_ylim(0.48, 0.75);
    b.set_xlabel("visits per day to page 1 (page 2 gets the rest of 10)");
    b.set_ylabel("average freshness");
    b.set_title("Page 1 changes 9 times a day, page 2 once");
    save(fig, "budget");
}

}  // namespace

int main() {
    fig_square_root_rule();
    fig_step_size();
    fig_saddle();
    fig_small_batches();
    fig_valley();
    fig_bias_correction();
    fig_schedule();
    fig_regularisation();
    fig_sum_of_weights();
    fig_layers();
    fig_depth();
    fig_budget();
    print("12 figures saved to optimization/images/");
}
