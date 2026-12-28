/// Draw the pictures used in exponents_logs/README.md (saved to exponents_logs/images/). Every
/// number in them is computed here.
///
///     ./run exponents_logs/make_figures
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numbers>

#include "common/plot.hpp"

using namespace lab;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf";
constexpr double E = std::numbers::e;

void save(Figure& fig, const std::string& name) { fig.save("exponents_logs/images/" + name + ".svg"); }

/// n + 1 points from lo to hi.
Vec points(double lo, double hi, int n) {
    Vec x;
    for (int i = 0; i <= n; ++i) x.push_back(lo + (hi - lo) * i / n);
    return x;
}
Vec at_each(const Vec& x, const std::function<double(double)>& fn) {
    Vec y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}

// ---------------------------------------------------------------- 1. what an exponent does

void fig_powers() {
    Figure fig(11.5, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec x = points(-3.3, 4.1, 200);
    a.plot(x, at_each(x, [](double v) { return std::exp2(v); }), color(BLUE), lw(2.2));
    const std::vector<std::string> names = {"1/8", "1/4", "1/2", "1", "2", "4", "8", "16"};
    for (int k = -3; k <= 4; ++k) {
        a.plot({double(k)}, {std::exp2(k)}, "o", color(BLUE), ms(8), zorder(3));
        a.text(k - 0.12, std::exp2(k) + 0.45, names[static_cast<std::size_t>(k + 3)], ha(k < 1 ? "center" : "right"),
               fontsize(11), bold());
    }
    for (int k = 2; k <= 3; ++k) {
        const double from = std::exp2(k), to = std::exp2(k + 1);
        a.plot({double(k), k + 1.0}, {from, from}, color(GREY), ls(":"), lw(1.3));
        a.arrow({k + 1.0, from}, {k + 1.0, to - 0.25}, color(ORANGE), lw(1.8), shrink(0));
        a.text(k + 1.08, (from + to) / 2, "×2", fontsize(11.5), color(ORANGE), va("center"), bold());
    }
    a.plot({0.5}, {std::sqrt(2)}, "o", color(GREEN), ms(7), zorder(3));
    a.annotate(f("half a step: √2 = {:.2f}", std::sqrt(2)), {0.5, std::sqrt(2)}, {-1.6, 6.3}, color(GREEN),
               fontsize(10.5), ha("center"));
    a.set_xlim(-3.5, 4.6);
    a.set_ylim(0, 17.5);
    a.set_xticks({-3, -2, -1, 0, 1, 2, 3, 4});
    a.set_xlabel("exponent x");
    a.set_ylabel("2 to the power x");
    a.set_title("Every step to the right doubles the value");
    Axes& b = *ax[1];
    Vec rank, share;
    for (int r = 1; r <= 20; ++r) {
        rank.push_back(r);
        share.push_back(std::pow(r, -0.8));
    }
    b.bar(rank, share, 0.75, color(BLUE));
    for (const int r : {1, 2, 3, 10})
        b.text(r, share[static_cast<std::size_t>(r - 1)] + 0.02, f("{:.2g}", share[static_cast<std::size_t>(r - 1)]),
               ha("center"), fontsize(10));
    b.set_ylim(0, 1.12);
    b.set_xticks({1, 5, 10, 15, 20});
    b.set_xlabel("popularity rank r of the key");
    b.set_ylabel("requests, compared with rank 1");
    b.set_title("r to the power −0.8: smaller, but never negative");
    save(fig, "powers");
}

// ---------------------------------------------------------------- 2. adding against multiplying, and a retry tree

void fig_growth() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2, {{1, 1.15}});
    Axes& a = *ax[0];
    const Vec t = points(0, 37, 200);
    a.plot(t, at_each(t, [](double m) { return 100 + 4 * m; }), color(GREY), lw(2), ls("--"));
    a.plot(t, at_each(t, [](double m) { return 100 * std::pow(1.04, m); }), color(BLUE), lw(2.6));
    const double d = std::log(2) / std::log(1.04);
    for (int k = 1; k <= 2; ++k) {
        a.plot({k * d}, {100 * std::exp2(k)}, "o", color(BLUE), ms(8), zorder(3));
        a.plot({k * d, k * d}, {60, 100 * std::exp2(k)}, color(ORANGE), ls(":"), lw(1.3));
        a.arrow({(k - 1) * d, 72}, {k * d, 72}, color(ORANGE), arrowstyle("<->"), lw(1.6), shrink(0));
        a.text((k - 0.5) * d, 79, f("{:.1f} months", d), ha("center"), fontsize(10.5), color(ORANGE), bold());
        a.text(k * d - 0.8, 100 * std::exp2(k) + 6, f("{:.0f}", 100 * std::exp2(k)), ha("right"), fontsize(11.5),
               color(BLUE), bold());
    }
    a.text(26.3, 318, "× 1.04 every month", ha("right"), fontsize(11), color(BLUE), bold());
    a.text(20.4, 158, "+ 4 every month", fontsize(11), color("#555555"));
    const double year = 100 * std::pow(1.04, 12);
    a.plot({12}, {year}, "o", color(BLUE), ms(6), zorder(3));
    a.annotate(f("after a year: {:.0f}, not 148", year), {12, year}, {9.6, 262}, fontsize(10.5), ha("center"),
               color(BLUE));
    a.set_xlim(0, 38);
    a.set_ylim(60, 440);
    a.set_xticks({0, 6, 12, 18, 24, 30, 36});
    a.set_xlabel("month");
    a.set_ylabel("traffic (start = 100)");
    a.set_title("Growth of 4% a month doubles again and again");
    Axes& b = *ax[1];
    b.axis_off();
    b.set_xlim(-0.24, 1.01);
    b.set_ylim(-0.5, 5.4);
    for (int level = 0; level <= 5; ++level) {
        const int n = static_cast<int>(std::lround(std::pow(3, level)));
        const double y = 5 - level;
        Vec xs;
        for (int i = 0; i < n; ++i) {
            const double x = (i + 0.5) / n;
            xs.push_back(x);
            if (level)
                b.plot({(i / 3 + 0.5) / (n / 3), x}, {y + 1, y}, color("#b9c6da"), lw(level < 4 ? 1.0 : 0.5),
                       zorder(1));
        }
        b.plot(xs, Vec(xs.size(), y), "o", color(level == 5 ? RED : BLUE),
               ms(level < 3    ? 7
                  : level == 3 ? 5
                  : level == 4 ? 3.2
                               : 1.35),
               zorder(3));
        b.text(-0.03, y,
               level == 0   ? "1 click"
               : level == 5 ? f("{} calls to\nthe database", n)
                            : f("{} calls", n),
               ha("right"), va("center"), fontsize(10.5), color(level == 5 ? RED : "#1a1a1a"));
    }
    b.set_title("Five layers, and each one tries three times");
    save(fig, "growth");
}

// ---------------------------------------------------------------- 3. how many times must I multiply by 200?

void fig_tree_levels() {
    Figure fig(10.5, 3.9);
    Axes& ax = fig.axes();
    ax.axis_off();
    ax.set_xlim(-0.9, 9.6);
    ax.set_ylim(-0.35, 4.1);
    const Vec pages = {1, 200, 200.0 * 200, 200.0 * 200 * 200};
    const Vec half = {0.42, 1.05, 2.0, 3.4};
    const std::vector<std::string> names = {"the root", "one step down", "two steps", "three steps"};
    for (int k = 0; k < 4; ++k) {
        const std::size_t i = static_cast<std::size_t>(k);
        const double y = 3.4 - k;
        const bool enough = pages[i] >= 5e6;
        ax.rect(3.6 - half[i], y - 0.24, 2 * half[i], 0.48, fc(enough ? PALE_GREEN : PALE), ec(enough ? GREEN : BLUE),
                lw(1.5));
        ax.text(3.6, y, f("{:,.0f} {}", pages[i], k ? "pages" : "page"), ha("center"), va("center"), fontsize(11),
                bold());
        ax.text(-0.75, y, names[i], va("center"), fontsize(11));
        if (k < 3) {
            ax.arrow({3.6, y - 0.26}, {3.6, y - 0.74}, color(ORANGE), lw(1.8), shrink(0));
            ax.text(3.75, y - 0.5, "×200", va("center"), fontsize(11), color(ORANGE), bold());
        }
        ax.text(7.35, y,
                k == 3   ? "enough for 5,000,000 pages of rows"
                : k == 0 ? ""
                         : "not enough yet",
                va("center"), fontsize(10.5), color(enough ? GREEN : GREY));
    }
    ax.set_title("How many times must I multiply by 200 to reach 5,000,000? Three times", bold(), fontsize(12.5));
    save(fig, "tree_levels");
}

// ---------------------------------------------------------------- 4. one length, three rulers

void fig_rulers() {
    const double top = 1e6, full = std::log(top);
    Figure fig(12, 4.3);
    Axes& ax = fig.axes();
    ax.axis_off();
    ax.set_xlim(-0.6, 19.7);
    ax.set_ylim(-0.55, 4.6);
    ax.rect(0, 3.75, full, 0.34, fc(PALE_ORANGE), ec(ORANGE), lw(1.2));
    ax.text(full / 2, 3.92, "from 1 to 1,000,000", ha("center"), va("center"), fontsize(11), bold());
    const auto ruler = [&](double y, double base, const std::string& c, const std::string& result,
                           const std::string& question, const std::function<std::string(int)>& name) {
        const double unit = std::log(base);
        ax.plot({0, full}, {y, y}, color(c), lw(2));
        const int last = static_cast<int>(std::floor(full / unit + 1e-9));
        for (int k = 0; k <= last; ++k) {
            ax.plot({k * unit, k * unit}, {y - 0.13, y + 0.13}, color(c), lw(1.6));
            ax.text(k * unit, y - 0.2, name(k), ha("center"), va("top"), fontsize(9.5));
        }
        ax.text(full + 1.0, y + 0.13, result, va("center"), fontsize(11.5), color(c), bold());
        ax.text(full + 1.0, y - 0.22, question, va("center"), fontsize(10));
    };
    ruler(2.75, 2, BLUE, f("log$_{{2}}$ = {:.2f}", std::log2(top)), "how many doublings?", [](int k) {
        return k <= 9 ? f("{:.0f}", std::exp2(k)) : k % 2 == 0 ? k == 10 ? "1,024" : f("$2^{{{}}}$", k) : "";
    });
    ruler(1.45, E, GREEN, f("ln = {:.2f}", full), "how many factors of e = 2.718?", [](int k) {
        return k == 0 ? "1" : k == 1 ? "e" : f("$e^{{{}}}$", k);
    });
    ruler(0.15, 10, RED, f("log$_{{10}}$ = {:.0f}", std::log10(top)), "how many factors of ten?",
          [](int k) { return f("{:,.0f}", std::pow(10, k)); });
    ax.set_title("One length, three rulers: changing the base only changes the unit", bold(), fontsize(12.5));
    save(fig, "rulers");
}

// ---------------------------------------------------------------- 5. adding lengths multiplies numbers

void fig_slide_rule() {
    Figure fig(10.5, 3.8);
    Axes& ax = fig.axes();
    ax.axis_off();
    ax.set_xlim(-0.7, 8.9);
    ax.set_ylim(-1.15, 2.75);
    const auto ruler = [&](double shift, double y, int count, const std::string& face, const std::string& edge,
                           bool below, const std::map<int, std::string>& marked) {
        ax.rect(shift - 0.35, y, count + 0.7, 0.62, fc(face), ec(edge), lw(1.4));
        for (int k = 0; k <= count; ++k) {
            const double x = shift + k, tick = below ? y + 0.62 : y;
            ax.plot({x, x}, {tick, tick + (below ? -0.17 : 0.17)}, color("#333333"), lw(1.5));
            const auto it = marked.find(1 << k);
            ax.text(x, y + (below ? 0.23 : 0.39), f("{}", 1 << k), ha("center"), va("center"),
                    fontsize(it == marked.end() ? 12 : 14), color(it == marked.end() ? "#555555" : it->second), bold());
        }
    };
    ruler(0, 0, 7, PALE, BLUE, true, {{8, BLUE}, {32, GREEN}});
    ruler(3, 0.64, 5, PALE_ORANGE, ORANGE, false, {{4, ORANGE}});
    for (const auto& [x, from, to] :
         {std::array<double, 3>{0, 0.62, 1.6}, {3, 1.26, 1.6}, {5, 1.26, 1.6}, {0, -0.4, 0}, {5, -0.4, 0}})
        ax.plot({x, x}, {from, to}, color(GREY), ls(":"), lw(1.4));
    ax.arrow({0, 1.6}, {3, 1.6}, color(BLUE), arrowstyle("<->"), lw(1.8), shrink(0));
    ax.text(1.5, 1.72, "3 doublings: 8", ha("center"), fontsize(11), color(BLUE), bold());
    ax.arrow({3, 1.6}, {5, 1.6}, color(ORANGE), arrowstyle("<->"), lw(1.8), shrink(0));
    ax.text(4, 1.72, "2 doublings: 4", ha("center"), fontsize(11), color(ORANGE), bold());
    ax.arrow({0, -0.4}, {5, -0.4}, color(GREEN), arrowstyle("<->"), lw(1.8), shrink(0));
    ax.text(2.5, -0.53, "3 + 2 = 5 doublings: 8 · 4 = 32", ha("center"), va("top"), fontsize(11.5), color(GREEN),
            bold());
    ax.set_title("Two rulers with doublings at equal distances: add the lengths, multiply the numbers", bold(),
                 fontsize(12.5));
    save(fig, "slide_rule");
}

// ---------------------------------------------------------------- 6. where e comes from

void fig_number_e() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<int> steps = {1, 2, 4, 12, 52, 365, 8760};
    Vec at, up, down;
    std::vector<std::string> names;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const double n = steps[i];
        at.push_back(double(i));
        names.push_back(f("{:,}", steps[i]));
        up.push_back(std::pow(1 + 1 / n, n));
        down.push_back(std::pow(1 - 1 / n, n));
    }
    a.axhline(E, color(BLUE), ls("--"), lw(1.2));
    a.axhline(1 / E, color(ORANGE), ls("--"), lw(1.2));
    a.plot(at, up, "o-", color(BLUE), lw(2), ms(7));
    a.plot(at, down, "o-", color(ORANGE), lw(2), ms(7));
    a.text(0, E + 0.07, f("e = {:.5f}", E), fontsize(11), color(BLUE), bold());
    a.text(0, 1 / E + 0.07, f("1/e = {:.5f}", 1 / E), fontsize(11), color(ORANGE), bold());
    a.text(2.2, 2.17, "+100% in n equal steps:\n(1 + 1/n) to the power n", fontsize(10.5), color(BLUE), va("top"));
    a.text(2.2, 0.97, "−100% in n equal steps:\n(1 − 1/n) to the power n", fontsize(10.5), color(ORANGE), va("center"));
    a.set_xticks(at, names);
    a.set_ylim(-0.12, 3.1);
    a.set_xlabel("number of steps n");
    a.set_ylabel("result (start = 1)");
    a.set_title("Many small steps settle at e and at 1/e");
    Axes& b = *ax[1];
    const Vec x = points(-0.62, 0.62, 160);
    b.plot(x, at_each(x, [](double v) { return 1 + v; }), color(GREY), ls("--"), lw(1.8));
    b.plot(x, at_each(x, [](double v) { return std::exp2(v); }), color(ORANGE), lw(2));
    b.plot(x, at_each(x, [](double v) { return std::pow(4, v); }), color(GREEN), lw(2));
    b.plot(x, at_each(x, [](double v) { return std::exp(v); }), color(BLUE), lw(2.8));
    b.plot({0}, {1}, "o", color("black"), ms(6), zorder(4));
    b.text(0.44, 2.03, f("4 to the power x\nslope at 0: {:.2f}", std::log(4)), fontsize(10), color(GREEN), ha("right"),
           va("center"));
    b.text(0.645, std::exp(0.62), "e to the power x\nslope at 0: 1", fontsize(10), color(BLUE), va("center"), bold());
    b.text(0.645, 1.62 + 0.01, "1 + x", fontsize(10), color(GREY), va("center"));
    b.text(0.645, std::exp2(0.62) - 0.05, f("2 to the power x\nslope at 0: {:.2f}", std::log(2)), fontsize(10),
           color(ORANGE), va("center"));
    b.set_xlim(-0.62, 1.0);
    b.set_ylim(0.3, 2.3);
    b.set_xticks({-0.5, 0, 0.5});
    b.set_xlabel("x");
    b.set_title("Only the base e touches the line 1 + x at 0");
    save(fig, "number_e");
}

// ---------------------------------------------------------------- 7. half-life, and one number that remembers

void fig_decay() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    const double H = 7;
    Axes& a = *ax[0];
    const Vec t = points(0, 30, 200);
    a.plot({0, 14, 30}, {1000, 0, 0}, color(RED), ls("--"), lw(1.8));
    a.plot(t, at_each(t, [&](double d) { return 1000 * std::exp2(-d / H); }), color(BLUE), lw(2.6));
    for (int k = 0; k <= 4; ++k) {
        const double left = 1000 * std::exp2(-k);
        a.plot({k * H}, {left}, "o", color(BLUE), ms(8), zorder(3), no_clip());
        a.text(k * H + 0.6, left + 22, f("{:,.4g}", left), fontsize(11), color(BLUE), bold());
    }
    a.text(1.0, 170, "wrong: a straight\nline to zero", fontsize(10.5), color(RED), va("center"));
    a.set_xticks({0, 7, 14, 21, 28});
    a.set_xlim(0, 31);
    a.set_ylim(0, 1100);
    a.set_xlabel("age in days");
    a.set_ylabel("what 1,000 searches still count");
    a.yformat([](double v) { return f("{:,.0f}", v); });
    a.set_title("Half-life 7 days: every week halves what is left");
    Axes& b = *ax[1];
    const std::vector<std::pair<double, double>> events = {{0, 1000}, {7, 300}, {14, 100}};
    const std::vector<std::string> face = {PALE, PALE_ORANGE, PALE_GREEN};
    const Vec day = points(0, 21, 2100);
    Vec below(day.size(), 0.0);
    for (std::size_t e = 0; e < events.size(); ++e) {
        Vec from, lo, hi;
        for (std::size_t i = 0; i < day.size(); ++i) {
            if (day[i] < events[e].first - 1e-9) continue;
            const double w = events[e].second * std::exp2(-(day[i] - events[e].first) / H);
            from.push_back(day[i]);
            lo.push_back(below[i]);
            hi.push_back(below[i] + w);
            below[i] += w;
        }
        b.fill_between(from, lo, hi, color(face[e]));
    }
    b.plot(day, below, color("black"), lw(2));
    double score = 0, last = 0;
    for (const auto& [when, count] : events) {
        score = score * std::exp2(-(when - last) / H) + count;
        last = when;
        b.plot({when}, {score}, "o", color("black"), ms(7), zorder(4), no_clip());
        b.text(when + 0.5, score + 18, f("{:,.0f}", score), fontsize(11.5), bold());
    }
    b.text(4.2, 270, "1,000 searches\nof day 0", ha("center"), va("center"), fontsize(10), color(BLUE));
    b.annotate("300 of day 7", {8.8, 540}, {12.0, 860}, fontsize(10), color(ORANGE), ha("left"));
    b.annotate("100 of day 14", {15.6, 375}, {17.0, 640}, fontsize(10), color(GREEN), ha("left"));
    b.set_xlim(0, 22);
    b.set_ylim(0, 1100);
    b.set_xticks({0, 7, 14, 21});
    b.set_xlabel("day");
    b.set_ylabel("score of the search text");
    b.yformat([](double v) { return f("{:,.0f}", v); });
    b.set_title("One number is enough: all layers shrink together");
    save(fig, "decay");
}

// ---------------------------------------------------------------- 8. the same latencies on two axes

void fig_log_axis() {
    const std::vector<std::pair<std::string, double>> ns = {{"L1 cache\n0.5 ns", 0.5},
                                                            {"main memory\n100 ns", 100},
                                                            {"SSD read\n150 µs", 150e3},
                                                            {"disk seek\n10 ms", 10e6},
                                                            {"to Europe and\nback, 150 ms", 150e6}};
    Figure fig(11.5, 4.6);
    auto ax = fig.subplots(2, 1);
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        a.spines("left", false);
        a.set_yticks({});
        a.set_ylim(-0.12, 1.25);
        for (std::size_t i = 0; i < ns.size(); ++i) {
            const double x = ns[i].second;
            a.plot({x, x}, {0, 0.28}, color(i < 2 ? BLUE : ORANGE), lw(2));
            a.plot({x}, {0.28}, "o", color(i < 2 ? BLUE : ORANGE), ms(8), zorder(3));
            if (k == 1 || i >= 3) a.text(x, 0.45, ns[i].first, ha("center"), fontsize(10.5));
        }
    }
    Axes& a = *ax[0];
    a.text(-1.6e6, 1.07, "the other three sit here, on top of each other", fontsize(10.5), color(RED));
    a.arrow({0.1e6, 1.03}, {0.1e6, 0.42}, color(RED), lw(1.6), shrink(0));
    a.set_xlim(-2e6, 160e6);
    a.set_xticks({0, 50e6, 100e6, 150e6}, {"0", "50 ms", "100 ms", "150 ms"});
    a.set_title("Ordinary axis: equal distances are equal differences");
    Axes& b = *ax[1];
    b.set_xscale("log");
    b.set_xlim(0.1, 1e9);
    b.set_xticks({1, 1e3, 1e6, 1e9}, {"1 ns", "1 µs", "1 ms", "1 s"});
    b.set_title("Log axis: equal distances are equal factors (here each label is 1,000 times the one before)");
    save(fig, "log_axis");
}

// ---------------------------------------------------------------- 9. which curve is straight on which paper?

void fig_three_axes() {
    Figure fig(12.5, 4.2);
    auto ax = fig.subplots(1, 3);
    const Vec x = points(1, 20, 190);
    struct Curve {
        std::string name, color;
        std::function<double(double)> fn;
        std::vector<int> straight;  // on which panels
    };
    const std::vector<Curve> curves = {{"10 · x", GREEN, [](double v) { return 10 * v; }, {0, 2}},
                                       {"x squared", ORANGE, [](double v) { return v * v; }, {2}},
                                       {"2 to the power x", BLUE, [](double v) { return std::exp2(v); }, {1}}};
    const std::vector<std::string> titles = {"both axes ordinary", "only the y axis logarithmic",
                                             "both axes logarithmic"};
    for (int k = 0; k < 3; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        for (const Curve& c : curves) {
            const bool on = std::find(c.straight.begin(), c.straight.end(), k) != c.straight.end();
            a.plot(x, at_each(x, c.fn), color(c.color), lw(on ? 3.4 : 1.6), ls(on ? "-" : "--"));
        }
        if (k) a.set_yscale("log");
        if (k == 2) a.set_xscale("log");
        a.set_xlim(1, 20);
        a.set_ylim(k ? 1.0 : 0.0, k ? 1.2e6 : 420);
        a.set_title(titles[static_cast<std::size_t>(k)]);
        a.set_xlabel("x");
    }
    ax[0]->set_xticks({1, 5, 10, 15, 20});
    ax[1]->set_xticks({1, 5, 10, 15, 20});
    ax[2]->set_xticks({1, 2, 5, 10, 20});
    ax[0]->text(8.2, 330, "2 to the\npower x", ha("right"), fontsize(10.5), color(BLUE));
    ax[0]->text(15.2, 262, "x squared", ha("right"), fontsize(10.5), color(ORANGE));
    ax[0]->text(15.5, 120, "10 · x", fontsize(10.5), color(GREEN), bold());
    ax[1]->text(10.6, 6.0e3, "2 to the power x", ha("right"), fontsize(10.5), color(BLUE), bold());
    ax[1]->text(19.6, 620, "x squared", ha("right"), fontsize(10.5), color(ORANGE));
    ax[1]->text(19.6, 72, "10 · x", ha("right"), fontsize(10.5), color(GREEN), va("center"));
    ax[2]->text(9.0, 5.0e3, "2 to the power x", ha("right"), fontsize(10.5), color(BLUE));
    ax[2]->text(4.2, 5.4, "x squared:\nslope 2", fontsize(10.5), color(ORANGE), bold(), va("center"));
    ax[2]->text(1.15, 60, "10 · x:\nslope 1", fontsize(10.5), color(GREEN), bold(), va("center"));
    save(fig, "three_axes");
}

// ---------------------------------------------------------------- 10. softmax in two steps

Vec softmax(Vec z, double T = 1) {
    const double m = *std::max_element(z.begin(), z.end());
    double s = 0;
    for (double& v : z) {
        v = std::exp((v - m) / T);
        s += v;
    }
    for (double& v : z) v /= s;
    return z;
}

void fig_softmax() {
    const Vec z = {2, 1, 0}, at = {0, 1, 2};
    const Vec up = at_each(z, [](double v) { return std::exp(v); }), p = softmax(z);
    const std::vector<std::string> cs = {BLUE, ORANGE, GREEN}, names = {"class A", "class B", "class C"};
    Figure fig(12, 4);
    const std::vector<Axes*> ax = {&fig.add_axes(0.02, 0.1, 0.24, 0.76), &fig.add_axes(0.385, 0.1, 0.24, 0.76),
                                   &fig.add_axes(0.75, 0.1, 0.24, 0.76)};
    const std::vector<Vec> rows = {z, up, p};
    const std::vector<std::string> titles = {"1. any scores", "2. e to the score: all positive",
                                             "3. shares of the sum"};
    for (int k = 0; k < 3; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        const Vec& v = rows[static_cast<std::size_t>(k)];
        const double top = *std::max_element(v.begin(), v.end());
        a.bar(at, v, 0.62, colors(cs));
        for (std::size_t i = 0; i < 3; ++i)
            a.text(double(i), v[i] + 0.03 * top,
                   k == 0   ? f("{:.0f}", v[i])
                   : k == 1 ? f("{:.2f}", v[i])
                            : f("{:.1f}%", 100 * v[i]),
                   ha("center"), fontsize(11.5), bold());
        a.set_xticks(at, names);
        a.set_yticks({});
        a.spines("left", false);
        a.set_ylim(0, 1.18 * top);
        a.set_title(titles[static_cast<std::size_t>(k)]);
    }
    fig.text(0.322, 0.5, "e to the\npower\nof each\n→", ha("center"), va("center"), fontsize(11), color(GREY));
    fig.text(0.688, 0.5, f("divide by\nthe sum\n{:.2f}\n→", up[0] + up[1] + up[2]), ha("center"), va("center"),
             fontsize(11), color(GREY));
    save(fig, "softmax");
}

// ---------------------------------------------------------------- 11. temperature

void fig_temperature() {
    Figure fig(9.5, 4.6);
    Axes& ax = fig.axes();
    const std::vector<std::string> cs = {BLUE, ORANGE, GREEN};
    Vec T;
    for (int i = 0; i <= 160; ++i) T.push_back(std::pow(10, -1 + 2.0 * i / 160));
    ax.axhline(1.0 / 3, color(GREY), ls(":"), lw(1.4));
    for (std::size_t k = 0; k < 3; ++k) {
        ax.plot(T, at_each(T, [&](double t) { return softmax({2, 1, 0}, t)[k]; }), color(cs[k]), lw(2.6));
        for (const double t : {0.5, 1.0, 2.0}) {
            const double p = softmax({2, 1, 0}, t)[k];
            ax.plot({t}, {p}, "o", color(cs[k]), ms(7), zorder(3));
            const bool above = k == 0 || t < 2, left = k > 0 && above;  // next to the curve, not on it
            ax.text(t * (left ? 0.95 : 1.05), p + (above ? 0.018 : -0.055), f("{:.2f}", p), ha(left ? "right" : "left"),
                    fontsize(10), color(cs[k]), bold());
        }
    }
    ax.text(0.105, 0.94, "score 2", fontsize(11), color(BLUE), bold());
    ax.text(0.2, 0.075, "score 1", fontsize(11), color(ORANGE), bold());
    ax.text(1.32, 0.06, "score 0", fontsize(11), color(GREEN), bold());
    ax.text(9.8, 1.0 / 3 + 0.085, "all equal: 1/3", fontsize(10.5), color(GREY), ha("right"));
    ax.set_xscale("log");
    ax.set_xlim(0.1, 10);
    ax.set_ylim(0, 1.05);
    ax.set_xticks({0.1, 0.2, 0.5, 1, 2, 5, 10});
    ax.set_xlabel("temperature T (log axis)");
    ax.set_ylabel("share");
    ax.set_title("Cold: the best score takes everything. Hot: all become equal", bold());
    save(fig, "temperature");
}

}  // namespace

int main() {
    fig_powers();
    fig_growth();
    fig_tree_levels();
    fig_rulers();
    fig_slide_rule();
    fig_number_e();
    fig_decay();
    fig_log_axis();
    fig_three_axes();
    fig_softmax();
    fig_temperature();
    print("11 figures saved to exponents_logs/images/");
}
