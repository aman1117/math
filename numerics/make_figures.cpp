/// Draw the pictures used in numerics/README.md (saved to numerics/images/). Every number in them is
/// computed here.
///
///     ./run numerics/make_figures
#include <cmath>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "numerics/floats.hpp"
#include "numerics/lost_digits.hpp"
#include "numerics/search.hpp"
#include "numerics/tiny_rnn.hpp"

using namespace numerics;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE_BLUE = "#dbe8fb", PALE_ORANGE = "#fde5cc";

void save(Figure& fig, const std::string& name) { fig.save("numerics/images/" + name + ".svg"); }

// ---------------------------------------------------------------- 1. all numbers of the 6-bit format

void fig_tiny_format() {
    Figure fig(12, 3.6);
    Axes& ax = fig.axes();
    ax.set_xlim(-0.35, 14.6);
    ax.set_ylim(-1.05, 1.0);
    ax.spines("left", false);
    ax.plot({0, 14.4}, {0, 0}, color("black"), lw(1.2));
    for (const double x : TINY.numbers()) ax.plot({x, x}, {-0.16, 0.16}, color(x < 0.25 ? GREY : BLUE), lw(1.8));
    // One bracket per power of two, with the gap inside it.
    for (const auto& [from, to] : {std::pair{1.0, 2.0}, {2.0, 4.0}, {4.0, 8.0}, {8.0, 14.0}}) {
        ax.arrow({from, 0.36}, {to, 0.36}, color(BLUE), arrowstyle("<->"), lw(1.4), shrink(1));
        ax.text((from + to) / 2, 0.44, f("gap {:g}", TINY.gap(from)), ha("center"), va("bottom"), fontsize(10.5),
                color(BLUE));
    }
    ax.text(0.5, 0.44, "gaps 1/16\nand 1/8", ha("center"), va("bottom"), fontsize(10.5), color(BLUE));
    for (const auto& [text, x] : {std::pair<std::string, double>{"1.1", 1.1}, {"2.2", 2.2}, {"3.3", 3.3}}) {
        const double to = TINY.round(x);
        ax.plot({x}, {-0.62}, "o", color(ORANGE), ms(7));
        ax.arrow({x, -0.62}, {to, -0.2}, color(ORANGE), lw(1.8), shrink(4));
        ax.text(x, -0.72, text, ha("center"), va("top"), fontsize(11), color(ORANGE), bold());
    }
    ax.text(3.75, -0.62, "3.3 is stored as 3.5, 1.1 as 1 and 2.2 as 2:\nin this format 1.1 + 2.2 = 3", va("center"),
            fontsize(10.5), color(ORANGE));
    ax.set_yticks({});
    ax.set_xticks({0, 1, 2, 4, 8, 14});
    ax.set_title("All numbers from 0 to 14 that 6 bits can hold (1 sign, 3 exponent and 2 mantissa bits)", bold(),
                 fontsize(12.5));
    save(fig, "tiny_format");
}

// ---------------------------------------------------------------- 2. the doubles next to 0.3

void fig_point_three() {
    // Positions are distances from the true 0.3, in units of 10^-17. The exact differences are fractions,
    // so nothing is lost in the drawing.
    const Fraction true_value = Fraction(3) / Fraction(10);
    const auto place = [&](const Fraction& x) { return ((x - true_value) * Fraction(100000000000000000)).value(); };
    const double low = 0.3, high = std::nextafter(0.3, 1.0), lower = std::nextafter(0.3, 0.0),
                 higher = std::nextafter(high, 1.0);
    const Fraction sum = Fraction::of(0.1) + Fraction::of(0.2);
    Figure fig(12, 3.7);
    Axes& ax = fig.axes();
    ax.set_xlim(-8.2, 11.4);
    ax.set_ylim(-1.35, 1.25);
    ax.spines("left", false);
    ax.plot({-8, 11.2}, {0, 0}, color("black"), lw(1.2));
    for (const double x : {lower, low, high, higher})
        ax.plot({place(Fraction::of(x))}, {0}, "o", color(BLUE), ms(9), zorder(3));
    ax.text(place(Fraction::of(lower)), 0.22, "a double", ha("center"), va("bottom"), fontsize(10), color(BLUE));
    ax.text(place(Fraction::of(higher)), 0.22, "a double", ha("center"), va("bottom"), fontsize(10), color(BLUE));
    ax.text(place(Fraction::of(low)) - 0.1, 0.22, "0.3 is stored here:\n0.29999999999999998890", ha("center"),
            va("bottom"), fontsize(10.5), color(BLUE), bold());
    ax.text(place(Fraction::of(high)) + 0.1, 0.22, "0.1 + 0.2 is stored here:\n0.30000000000000004441", ha("center"),
            va("bottom"), fontsize(10.5), color(BLUE), bold());
    ax.plot({0}, {0}, "D", color(GREEN), ms(8), zorder(4));
    ax.arrow({0, -0.55}, {0, -0.12}, color(GREEN), lw(1.6), shrink(0));
    ax.text(0, -0.62, "the true 0.3", ha("center"), va("top"), fontsize(10.5), color(GREEN));
    const double middle = place(sum);
    ax.plot({middle}, {0}, "D", color(ORANGE), ms(8), zorder(4));
    ax.arrow({middle, -0.55}, {middle, -0.12}, color(ORANGE), lw(1.6), shrink(0));
    ax.text(middle + 0.1, -0.62, "the stored 0.1 plus the stored 0.2, exactly:\nin the middle, so the last bit decides",
            ha("left"), va("top"), fontsize(10.5), color(ORANGE));
    ax.arrow({middle, 0.12}, {place(Fraction::of(high)) - 0.1, 0.12}, color(ORANGE), lw(1.8), shrink(2));
    ax.arrow({0, 0.12}, {place(Fraction::of(low)) + 0.1, 0.12}, color(GREEN), lw(1.8), shrink(2));
    ax.set_yticks({});
    ax.set_xticks({-5, 0, 5, 10}, {"−5", "0", "+5", "+10"});
    ax.set_xlabel("distance from the true 0.3, in units of 0.00000000000000001");
    ax.set_title("Around 0.3 the doubles are 5.55 · 10⁻¹⁷ apart", bold(), fontsize(12.5));
    save(fig, "point_three");
}

// ---------------------------------------------------------------- 3. adding many numbers

/// The sum of n copies of 0.1f in float, with a second float that carries the lost digits (Kahan).
float careful_sum(i64 n) {
    float s = 0, lost = 0;
    for (i64 i = 0; i < n; ++i) {
        const float y = 0.1f - lost;
        const float t = s + y;
        lost = (t - s) - y;  // what was too much in t; the compiler must not simplify this to 0
        s = t;
    }
    return s;
}

void fig_adding() {
    Figure fig(9, 4.6);
    Axes& ax = fig.axes();
    std::vector<double> ns, plain_error, pair_error, careful_error, limit;
    const std::vector<float> tenth(100000000, 0.1f);
    const double one = static_cast<double>(0.1f);
    float s = 0;
    i64 added = 0;
    for (double k = 1; k <= 8.001; k += 0.25) {
        const i64 n = static_cast<i64>(std::llround(std::pow(10, k)));
        for (; added < n; ++added) s += tenth[static_cast<std::size_t>(added)];
        const double truth = one * static_cast<double>(n);  // exact: 24 + 27 binary digits fit in a double
        const auto relative = [&](double x) { return std::max(std::abs(x / truth - 1), 1e-9); };
        ns.push_back(static_cast<double>(n));
        plain_error.push_back(relative(static_cast<double>(s)));
        pair_error.push_back(relative(static_cast<double>(pairwise_sum(tenth.data(), n))));
        careful_error.push_back(relative(static_cast<double>(careful_sum(n))));
        limit.push_back(static_cast<double>(n) * std::ldexp(1.0, -24));
    }
    ax.plot(ns, limit, color(GREY), ls("--"), lw(1.5));
    ax.plot(ns, plain_error, "o-", color(RED), lw(2), ms(5), label("one after the other"));
    ax.plot(ns, pair_error, "o-", color(GREEN), lw(2), ms(5), label("in pairs, then pairs of pairs"));
    ax.plot(ns, careful_error, "o-", color(BLUE), lw(2), ms(5), label("carrying the lost digits along"));
    ax.set_xscale("log");
    ax.set_yscale("log");
    ax.set_ylim(5e-10, 9);
    ax.text(2.2e4, 4e-3, "limit for one after\nthe other: n · 6 · 10⁻⁸", ha("right"), va("bottom"), fontsize(10.5),
            color(GREY));
    ax.text(1.35e7, 3e-2, "9% too much\nat 10 million", ha("left"), va("top"), fontsize(10.5), color(RED));
    ax.set_xlabel("how many times 0.1 is added in float");
    ax.set_ylabel("relative error of the sum");
    ax.set_title("The same sum, calculated in three ways", bold());
    ax.legend(loc("upper left"));
    save(fig, "adding");
}

// ---------------------------------------------------------------- 4. digits lost line by line

void fig_lost_digits() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2, {{1.15, 1}});
    const Group g = ten_plus_four(6);
    const std::vector<Fraction> truth = ladder<Fraction>(g, as_fraction);
    const std::vector<double> plain = ladder<double>(g, as_double);
    const Eliminated e = eliminate(g);
    const double unit = std::ldexp(1.0, -53);  // errors of 0 are drawn here, at the size of one rounding
    std::vector<double> state, wrong, right;
    for (std::size_t i = 0; i < truth.size(); ++i) {
        const double t = truth[i].value();
        state.push_back(static_cast<double>(i));
        wrong.push_back(std::max(std::abs(e.climb[i] / t - 1), unit));
        right.push_back(std::max(std::abs(plain[i] / t - 1), unit));
    }
    Axes& a = *ax[0];
    a.plot(state, wrong, "o-", color(RED), lw(2.2), ms(8));
    a.plot(state, right, "o-", color(GREEN), lw(2.2), ms(8));
    for (int i = 1; i <= 4; ++i) {
        const double x = i - 0.5,
                     y = std::sqrt(wrong[static_cast<std::size_t>(i)] * wrong[static_cast<std::size_t>(i) - 1]);
        a.text(x - 0.08, y * 3, f("× {:,.0f}", g.repairs(i) / g.deaths(i)), ha("right"), va("bottom"), fontsize(10.5),
               color(RED));
    }
    a.text(3.6, 3e-16, "ladder: only + × ÷", ha("center"), va("bottom"), fontsize(11), color(GREEN), bold());
    a.text(2.35, 2e-2, "elimination", ha("right"), va("bottom"), fontsize(11), color(RED), bold());
    a.set_yscale("log");
    a.set_ylim(2e-17, 30);
    a.set_xlim(-0.3, 4.35);
    a.set_xticks({0, 1, 2, 3, 4});
    a.set_xlabel("missing pieces");
    a.set_ylabel("relative error of the time to lose one more");
    a.set_title("Each line multiplies the error", bold());
    Axes& b = *ax[1];
    std::vector<double> hours, by_elimination, by_ladder;
    for (double h = 1; h <= 100; h *= 1.05) {
        const Group other = ten_plus_four(h);
        const double x = exact_total(other);
        hours.push_back(h);
        by_elimination.push_back(std::max(std::abs(eliminate(other).total / x - 1), unit));
        by_ladder.push_back(std::max(std::abs(ladder_total(other) / x - 1), unit));
    }
    b.plot(hours, by_elimination, "o", color(RED), ms(4), label("elimination"));
    b.plot(hours, by_ladder, "o", color(GREEN), ms(4), label("ladder"));
    b.axhline(1, color(GREY), ls(":"), lw(1.4));
    b.text(98, 1.8, "100% wrong", ha("right"), fontsize(10), color(GREY));
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_ylim(2e-17, 1e3);
    b.set_xticks({1, 3, 6, 12, 24, 48, 100}, {"1", "3", "6", "12", "24", "48", "100"});
    b.set_xlabel("hours for one repair");
    b.set_ylabel("relative error of the final answer");
    b.set_title("The faster the repair, the worse", bold());
    b.legend(loc("center left"));
    save(fig, "lost_digits");
}

// ---------------------------------------------------------------- 5. two training runs

void fig_butterfly() {
    const int steps = 2000;
    TinyRnn a(NIGHT_SHIFT, 32, 0), b(NIGHT_SHIFT, 32, 0);
    b.w[static_cast<std::size_t>(32 * a.V)] += std::ldexp(1.0, -52);
    std::vector<double> step, first, second, apart;
    double sum_a = 0, sum_b = 0;
    for (int s = 1; s <= steps; ++s) {
        sum_a += a.step() / 25;
        sum_b += b.step() / 25;
        if (s % 10 == 0) {
            step.push_back(s);
            first.push_back(sum_a / 10);
            second.push_back(sum_b / 10);
            sum_a = sum_b = 0;
        }
        if (s <= 20 || s % 10 == 0) apart.push_back(TinyRnn::distance(a, b));
    }
    std::vector<double> at;
    for (int s = 1; s <= steps; ++s)
        if (s <= 20 || s % 10 == 0) at.push_back(s);
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& l = *ax[0];
    l.plot(step, first, color(BLUE), lw(1.8), label("run A"));
    l.plot(step, second, color(ORANGE), lw(1.4), label("run B: one weight + 0.0000000000000002"));
    l.set_ylim(0, 3.6);
    l.set_xlabel("training step");
    l.set_ylabel("loss per character (average of 10 steps)");
    l.set_title("At first one line, then two", bold());
    l.legend(loc("upper right"));
    Axes& r = *ax[1];
    r.plot(at, apart, color(RED), lw(2));
    r.set_yscale("log");
    r.set_ylim(1e-17, 10);
    r.set_xlabel("training step");
    r.set_ylabel("largest difference between two weights");
    r.set_title("The difference grows by a factor of 10¹⁵", bold());
    r.text(900, 6e-2, "from here on it\ngrows only slowly", va("top"), fontsize(10.5), color(GREY));
    save(fig, "butterfly");
}

// ---------------------------------------------------------------- 6. the range of the formats

void fig_ranges() {
    Figure fig(12, 3.9);
    Axes& ax = fig.axes();
    const double left = -47, right = 42;
    int row = 3;
    for (const Format& format : {FP16, BF16, FP32, FP64}) {
        const double lo = std::max(std::log10(format.smallest()), left),
                     normal = std::max(std::log10(format.smallest_normal()), left),
                     hi = std::min(std::log10(format.largest()), right);
        const std::string c = format.name == "fp16" ? ORANGE : BLUE;
        ax.rect(normal, row - 0.26, hi - normal, 0.52, fc(format.name == "fp16" ? PALE_ORANGE : PALE_BLUE), ec(c),
                lw(1.4));
        if (normal > lo) ax.rect(lo, row - 0.26, normal - lo, 0.52, fc("white"), ec(c), lw(1.2), hatch("///"));
        ax.text(left - 1, row,
                format.name == "fp32"   ? "float (fp32)"
                : format.name == "fp64" ? "double (fp64)"
                                        : format.name,
                ha("right"), va("center"), fontsize(11), bold());
        if (format.name == "fp64") {
            ax.text(left + 0.6, row, "← down to 10⁻³²⁴", va("center"), fontsize(10.5), color(BLUE));
            ax.text(right - 0.6, row, "up to 10³⁰⁸ →", ha("right"), va("center"), fontsize(10.5), color(BLUE));
        } else {
            const bool small = format.name == "fp16";
            ax.text(small ? hi + 1 : (normal + hi) / 2, row,
                    small ? "0.00006 to 65,504 (hatched: down to 0.00000006)" : "10⁻³⁸ to 3 · 10³⁸",
                    ha(small ? "left" : "center"), va("center"), fontsize(10.5));
        }
        --row;
    }
    for (const auto& [text, x, c] : {std::tuple<std::string, double, std::string>{"0.00000001\nis 0 in fp16", -8, RED},
                                     {"70,000 is\ninfinity in fp16", std::log10(70000), RED}}) {
        ax.plot({x, x}, {3.32, 3.62}, color(c), lw(1.8));
        ax.text(x, 3.68, text, ha("center"), va("bottom"), fontsize(10.5), color(c));
    }
    ax.set_xlim(left, right);
    ax.set_ylim(-0.6, 4.55);
    ax.spines("left", false);
    ax.set_yticks({});
    ax.set_xticks({-45, -30, -15, 0, 15, 30}, {"10⁻⁴⁵", "10⁻³⁰", "10⁻¹⁵", "1", "10¹⁵", "10³⁰"});
    ax.set_xlabel("size of the number");
    ax.set_title("What fits into each format (hatched: close to 0, with fewer and fewer digits)", bold(),
                 fontsize(12.5));
    save(fig, "ranges");
}

// ---------------------------------------------------------------- 7. a grid against floating point

void fig_grid_or_float() {
    Generator rng(0);
    std::vector<double> size, grid, fp;
    const EvenGrid g{1.0 / 127, 127};
    for (int i = 0; i < 700; ++i) {
        const double w = std::pow(10, rng.uniform(-3, 0)) * 0.9999;
        size.push_back(w);
        grid.push_back(std::max(std::abs(g.round(w) - w) / w, 1e-5) * 100);
        fp.push_back(std::max(std::abs(BF16.round(w) - w) / w, 1e-5) * 100);
    }
    std::vector<double> xs, limit;
    for (double x = 1e-3; x <= 1.0001; x *= 1.02) {
        xs.push_back(x);
        limit.push_back(std::min(g.step / 2 / x, 1.0) * 100);
    }
    Figure fig(9.5, 4.8);
    Axes& ax = fig.axes();
    ax.plot(size, grid, "o", color(ORANGE), ms(3.5), alpha(0.7), label("int8: 255 values on a grid"));
    ax.plot(size, fp, "o", color(BLUE), ms(3.5), alpha(0.7), label("bf16: 7 mantissa bits"));
    ax.plot(xs, limit, color(ORANGE), lw(2.2), ls("--"));
    ax.axhline(100 * std::ldexp(1.0, -8), color(BLUE), lw(2.2), ls("--"));
    ax.text(0.0013, 100 * std::ldexp(1.0, -8) * 1.25, "bf16 is never more than 0.39% off", fontsize(10.5), color(BLUE));
    ax.text(0.05, 11, "int8: at most half a step (0.0039),\nhowever small the weight is", fontsize(10.5),
            color(ORANGE));
    ax.set_xscale("log");
    ax.set_yscale("log");
    ax.set_xlim(1e-3, 1.1);
    ax.set_ylim(1.2e-3, 300);
    ax.set_xticks({0.001, 0.01, 0.1, 1}, {"0.001", "0.01", "0.1", "1"});
    ax.set_yticks({0.01, 0.1, 1, 10, 100}, {"0.01%", "0.1%", "1%", "10%", "100%"});
    ax.set_xlabel("size of the weight (the largest weight is 1)");
    ax.set_ylabel("error in percent of the weight");
    ax.set_title("A grid treats all weights alike, floating point treats all sizes alike", bold(), fontsize(12.5));
    ax.legend(loc("upper right"));
    save(fig, "grid_or_float");
}

// ---------------------------------------------------------------- 8. halving and Newton

void fig_search() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2, {{1.15, 1}});
    Axes& a = *ax[0];
    std::vector<double> xs, ys;
    for (double t = 0; t <= 2.0001; t += 0.01) {
        xs.push_back(t);
        ys.push_back(objects_cached(t));
    }
    a.plot(xs, ys, color(BLUE), lw(2.4));
    a.axhline(2, color(GREY), ls(":"), lw(1.4));
    a.text(0.03, 2.05, "room for 2 objects", fontsize(10.5), color(GREY));
    double lo = 0, hi = 2;
    for (int s = 0; s < 6; ++s) {
        const double y = -0.35 - 0.27 * s, mid = (lo + hi) / 2;
        a.plot({lo, hi}, {y, y}, color(ORANGE), lw(5));
        a.plot({mid}, {y}, "|", color("black"), ms(9), mew(2));
        a.text(2.05, y, f("{:g} to {:g}", lo, hi), va("center"), fontsize(10));
        (objects_cached(mid) < 2 ? lo : hi) = mid;
    }
    const double root = std::log(1 + std::sqrt(2.0));
    a.plot({root, root}, {-1.95, 2}, color(RED), lw(1.4), ls("--"));
    a.plot({root}, {2}, "o", color(RED), ms(8), zorder(4));
    a.text(root + 0.04, 0.55, f("T = {:.3f} s", root), fontsize(11), color(RED), bold());
    a.set_xlim(0, 2.75);
    a.set_ylim(-2.05, 2.95);
    a.set_yticks({0, 1, 2});
    a.set_xticks({0, 0.5, 1, 1.5, 2});
    a.set_xlabel("T: seconds since the last request");
    a.set_ylabel("average number of objects in the cache");
    a.set_title("Halve the interval that contains the answer", bold());
    Axes& b = *ax[1];
    const auto digits = [&](double x) {
        return std::min(16.0, -std::log10(std::max(std::abs(x - root) / root, 1e-17)));
    };
    std::vector<double> steps, halving, slopes;
    double left = 0, right = 2, x = 1;
    for (int s = 1; s <= 50; ++s) {
        const double mid = (left + right) / 2;
        (objects_cached(mid) < 2 ? left : right) = mid;
        steps.push_back(s);
        halving.push_back(digits((left + right) / 2));
        x -= (objects_cached(x) - 2) / objects_slope(x);
        if (s <= 4) slopes.push_back(digits(x));
    }
    b.plot(steps, halving, "o-", color(ORANGE), lw(1.8), ms(4), label("halving: 3 digits per 10 steps"));
    b.plot(std::vector<double>{1, 2, 3, 4}, slopes, "o-", color(BLUE), lw(2.2), ms(7),
           label("Newton: twice as many digits\nin every step"));
    b.set_ylim(0, 17.5);
    b.set_xlim(0, 51);
    b.set_xlabel("steps");
    b.set_ylabel("right digits");
    b.set_title("Newton is much faster once it is close", bold());
    b.legend(loc("lower right"));
    save(fig, "search");
}

}  // namespace

int main() {
    fig_tiny_format();
    fig_point_three();
    fig_adding();
    fig_lost_digits();
    fig_butterfly();
    fig_ranges();
    fig_grid_or_float();
    fig_search();
    print("8 figures saved to numerics/images/");
}
