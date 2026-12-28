/// Draw the pictures used in inference/README.md (saved to inference/images/). Every number in them is
/// computed here, most of them by playing worlds in which the truth is known.
///
///     ./run inference/make_figures
#include "common/nd.hpp"
#include "common/plot.hpp"
#include "inference/worlds.hpp"

using namespace lab;
using namespace lab::plot;
using namespace inference;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_GREY = "#e4e4e4";

void save(Figure& fig, const std::string& name) { fig.save("inference/images/" + name + ".svg"); }

double bell(double x, double middle, double sd) {
    return std::exp(-std::pow((x - middle) / sd, 2) / 2) / (sd * std::sqrt(2 * std::numbers::pi));
}

/// n + 1 points from lo to hi.
Values grid(double lo, double hi, int n) {
    Values x;
    for (int i = 0; i <= n; ++i) x.push_back(lo + (hi - lo) * i / n);
    return x;
}
template <class F>
Values map(const Values& x, F fn) {
    Values y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}
std::string percent(double v) { return f("{:.0f}%", 100 * v); }

// ---------------------------------------------------------------- 1. the world in which nothing happened

void fig_null_world() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Values k, ways;
    std::vector<std::string> cs, names;
    for (int i = 0; i <= 10; ++i) {
        k.push_back(i);
        ways.push_back(choose(10, i));
        cs.push_back(i <= 1 || i >= 9 ? RED : BLUE);
        names.push_back(f("{}", i));
    }
    a.bar(k, ways, 0.8, colors(cs));
    for (int i = 0; i <= 10; ++i)
        a.text(i, ways[static_cast<std::size_t>(i)] + 5, f("{:g}", ways[static_cast<std::size_t>(i)]), ha("center"),
               fontsize(10), color(cs[static_cast<std::size_t>(i)]));
    a.annotate("9 of 10, or even\nmore extreme:\n10 + 1", {9.4, 24}, {9.2, 150}, ha("center"), fontsize(10),
               color(RED));
    a.annotate("the same on the\nother side: 1 + 10", {0.6, 24}, {0.9, 150}, ha("center"), fontsize(10), color(RED));
    a.set_xticks(k, names);
    a.set_ylim(0, 285);
    a.set_xlabel("seeds in which the new version is better");
    a.set_ylabel("how many of the 1,024 results");
    a.set_title("Nothing happened: 22 of 1,024 results are red, p = 2.1%");

    Axes& b = *ax[1];
    Generator rng(0);
    Values none, real;
    for (int i = 0; i < 10000; ++i) {
        none.push_back(two_sided(rng.standard_normal()));
        real.push_back(two_sided(rng.standard_normal() + 1.5));
    }
    const Histogram h = histogram(none, 20, 0, 1), g = histogram(real, 20, 0, 1);
    Values middle;
    std::vector<std::string> bars(20, BLUE);
    bars[0] = RED;
    for (int i = 0; i < 20; ++i) middle.push_back(0.025 + 0.05 * i);
    b.bar(middle, h.counts, 0.044, colors(bars), zorder(1));
    Values xs = {0}, ys = {g.counts[0]};
    for (std::size_t i = 0; i < 20; ++i) {
        xs.push_back(g.edges[i + 1]);
        ys.push_back(g.counts[i]);
    }
    b.step(xs, ys, where("pre"), color(ORANGE), lw(2.2), zorder(2));
    b.text(0.16, 1500, "a real effect: small p-values are common", fontsize(10.5), color(ORANGE), bold());
    b.text(0.33, 640, "no effect: every p-value is equally likely", fontsize(10.5), color(BLUE), bold());
    b.annotate(f("false alarms: {:.0f} of 10,000", h.counts[0]), {0.045, 330}, {0.14, 950}, ha("left"), fontsize(10),
               color(RED));
    b.set_xticks({0, 0.05, 0.2, 0.4, 0.6, 0.8, 1});
    b.set_xlim(0, 1);
    b.set_ylim(0, 3500);
    b.set_xlabel("p-value");
    b.set_ylabel("tests");
    b.set_title("The p-values of 10,000 tests");
    save(fig, "null_world");
}

// ---------------------------------------------------------------- 2. power and sample size

void fig_power() {
    const double se = std::sqrt(2 * 25 / needed_per_group(5, 2)), limit = 1.959964 * se;
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2, {{1.25, 1}});
    Axes& a = *ax[0];
    const auto curve = [&](double lo, double hi, double middle) {
        const Values x = grid(lo, hi, 200);
        return std::pair(x, map(x, [&](double v) { return bell(v, middle, se); }));
    };
    const auto [x0, y0] = curve(-2.6, 2.6, 0);
    const auto [x1, y1] = curve(-0.6, 4.6, 2);
    const auto area = [&](double lo, double hi, double middle, const std::string& c, double opacity) {
        const auto [x, y] = curve(lo, hi, middle);
        a.fill_between(x, y, 0, fc(c), ec("none"), alpha(opacity), zorder(1));
    };
    area(-0.6, limit, 2, PALE_ORANGE, 0.9);
    area(limit, 4.6, 2, PALE_GREEN, 0.95);
    area(limit, 2.6, 0, RED, 0.85);
    area(-2.6, -limit, 0, RED, 0.85);
    a.plot(x0, y0, color(BLUE), lw(2.2), zorder(3));
    a.plot(x1, y1, color(GREEN), lw(2.2), zorder(3));
    a.plot({limit, limit}, {0, 0.80}, color("black"), ls("--"), lw(1.4), zorder(4));
    a.text(-0.15, 0.585, "nothing changed", ha("center"), fontsize(11), color(BLUE), bold());
    a.text(2.2, 0.585, "it saves 2 ms", ha("center"), fontsize(11), color(GREEN), bold());
    a.text(limit, 0.82, f("limit: {:.1f} ms", limit), ha("center"), fontsize(10.5));
    a.text(2.45, 0.24, "found:\n80%", ha("center"), va("center"), fontsize(11), color(GREEN), bold());
    a.text(0.98, 0.052, "missed:\n20%", ha("center"), va("center"), fontsize(9.5), color(ORANGE), bold());
    a.annotate("false alarm: 2.5%", {-1.62, 0.02}, {-2.0, 0.17}, ha("center"), fontsize(10), color(RED));
    a.annotate("2.5%", {1.75, 0.02}, {3.6, 0.13}, ha("center"), fontsize(10), color(RED));
    a.arrow({0, 0.70}, {limit, 0.70}, arrowstyle("<->"), color("black"), lw(1.5), shrink(0));
    a.text(limit / 2, 0.715, "1.96 SE", ha("center"), va("bottom"), fontsize(10.5));
    a.arrow({limit, 0.70}, {2, 0.70}, arrowstyle("<->"), color("black"), lw(1.5), shrink(0));
    a.text(1.74, 0.715, "0.84 SE", ha("left"), va("bottom"), fontsize(10.5));
    a.set_xlim(-2.7, 4.7);
    a.set_ylim(0, 0.88);
    a.set_yticks({});
    a.set_xlabel("measured difference between the two averages (ms)");
    a.set_title("98 runs per version, one run varies by 5 ms");

    Axes& b = *ax[1];
    const Values n = [] {
        Values v;
        for (double e = 3; e <= 10; e += 0.05) v.push_back(std::pow(2, e));
        return v;
    }();
    const auto power = [&](double effect) {
        return map(n, [&](double runs) { return power_of(effect / std::sqrt(50 / runs)); });
    };
    b.axhline(0.8, color(GREY), ls(":"), lw(1.4));
    b.plot(n, power(2), color(GREEN), lw(2.4));
    b.plot(n, power(1), color(ORANGE), lw(2.4));
    b.plot({needed_per_group(5, 2)}, {0.8}, "o", color(GREEN), ms(9), zorder(3));
    b.plot({needed_per_group(5, 1)}, {0.8}, "o", color(ORANGE), ms(9), zorder(3));
    b.text(82, 0.83, "98 runs", ha("right"), fontsize(10.5), color(GREEN), bold());
    b.text(330, 0.83, "392 runs", ha("right"), fontsize(10.5), color(ORANGE), bold());
    b.text(27, 0.42, "effect 2 ms", ha("right"), fontsize(10.5), color(GREEN));
    b.text(210, 0.42, "effect 1 ms", ha("left"), fontsize(10.5), color(ORANGE));
    b.set_xscale("log", 2);
    b.set_xticks({8, 16, 32, 64, 128, 256, 512, 1024}, {"8", "16", "32", "64", "128", "256", "512", "1024"});
    b.set_xlim(8, 1024);
    b.set_ylim(0, 1.04);
    b.yformat(percent);
    b.set_xlabel("runs per version (every step doubles)");
    b.set_ylabel("power: share of the tests that find it");
    b.set_title("Half the effect needs four times the runs");
    save(fig, "power");
}

// ---------------------------------------------------------------- 3. the same questions for both models

void fig_pairs() {
    Figure fig(12.5, 4.5);
    auto ax = fig.subplots(1, 2, {{1.15, 1}});
    Axes& a = *ax[0];
    a.axis_off();
    a.set_aspect_equal();
    const auto cells = [&](int from, int count, const std::string& face, const std::string& edge,
                           const std::string& mark) {
        for (int i = from; i < from + count; ++i) {
            const double x = i % 10, y = 4 - i / 10;
            a.rect(x + 0.06, y + 0.06, 0.88, 0.88, fc(face), ec(edge), lw(1));
            if (!mark.empty())
                a.text(x + 0.5, y + 0.48, mark, ha("center"), va("center"), fontsize(12), color("white"), bold());
        }
    };
    cells(0, 30, PALE_GREY, "#bbbbbb", "");
    cells(30, 10, "#f7f7f7", "#bbbbbb", "");
    cells(40, 9, GREEN, GREEN, "B");
    cells(49, 1, ORANGE, ORANGE, "A");
    a.text(10.3, 3.5, "both right: 30", va("center"), fontsize(11), color(GREY));
    a.text(10.3, 1.5, "both wrong: 10", va("center"), fontsize(11), color(GREY));
    a.text(10.3, 0.72, "only B right: 9", va("center"), fontsize(11), color(GREEN), bold());
    a.text(10.3, 0.25, "only A right: 1", va("center"), fontsize(11), color(ORANGE), bold());
    a.text(5, -0.35, "only this row can tell which model is better", ha("center"), va("center"), fontsize(10.5));
    a.set_xlim(-0.1, 14.6);
    a.set_ylim(-0.7, 5.3);
    a.set_title("50 questions, answered by both models");

    Axes& b = *ax[1];
    Generator rng(0);
    const Pair truth;
    Values n, pairs, groups;
    for (const int q : {60, 100, 150, 225, 340, 470, 700, 950, 1250, 1700}) {
        const Found found = how_often_found(truth, q, 4000, rng);
        n.push_back(q);
        pairs.push_back(found.as_pairs);
        groups.push_back(found.as_groups);
    }
    b.axhline(0.8, color(GREY), ls(":"), lw(1.4));
    b.plot(n, pairs, "o-", color(GREEN), lw(2.2), ms(6));
    b.plot(n, groups, "o-", color(RED), lw(2.2), ms(6));
    b.text(560, 0.90, "question by question", ha("right"), fontsize(11), color(GREEN), bold());
    b.text(780, 0.45, "two scores", ha("left"), fontsize(11), color(RED), bold());
    b.set_xlim(0, 1750);
    b.set_ylim(0, 1.04);
    b.yformat(percent);
    b.set_xlabel("questions");
    b.set_ylabel("share of 4,000 tests with p < 5%");
    b.set_title("B is 5 points better. How often is it noticed?");
    save(fig, "pairs");
}

// ---------------------------------------------------------------- 4. one user, many page views

void fig_clusters() {
    const Values views = {2, 2, 10, 10}, clicks = {0, 0, 1, 5};
    Figure fig(12, 3.7);
    auto ax = fig.subplots(1, 2, {{1.45, 1}});
    Axes& a = *ax[0];
    a.axis_off();
    for (std::size_t u = 0; u < 4; ++u) {
        const double y = 3 - static_cast<double>(u);
        a.text(-0.2, y + 0.42, f("user {}", u + 1), ha("right"), va("center"), fontsize(11));
        for (int v = 0; v < static_cast<int>(views[u]); ++v) {
            const bool click = v < static_cast<int>(clicks[u]);
            a.rect(v + 0.05, y + 0.08, 0.86, 0.7, fc(click ? GREEN : PALE_GREY), ec(click ? GREEN : "#bbbbbb"), lw(1));
        }
        const double off = clicks[u] - 0.25 * views[u];
        a.text(10.5, y + 0.42,
               f("{:g} − 25% of {:g} = {}{:g}", clicks[u], views[u], off < 0 ? "−" : "+", std::abs(off)), va("center"),
               fontsize(11), color(off < 0 ? RED : GREEN));
    }
    a.set_xlim(-2, 16.4);
    a.set_ylim(-0.1, 4.1);
    a.set_title("24 page views (green = click), but only 4 users");

    Axes& b = *ax[1];
    const double honest = ratio_se(clicks, views), naive = std::sqrt(0.25 * 0.75 / 24);
    const auto bar = [&](double y, double se, const std::string& c, const std::string& text) {
        b.plot({25 - 100 * se, 25 + 100 * se}, {y, y}, color(c), lw(5));
        b.plot({25}, {y}, "o", color(c), ms(10), zorder(3));
        b.text(25, y + 0.19, text, ha("center"), va("bottom"), fontsize(10.5), color(c), bold());
    };
    bar(1, naive, RED, f("as 24 independent views: ± {:.1f} points", 100 * naive));
    bar(0, honest, GREEN, f("as 4 independent users: ± {:.1f} points", 100 * honest));
    b.set_yticks({});
    b.set_xlim(8, 42);
    b.set_ylim(-0.4, 1.7);
    b.set_xticks({10, 15, 20, 25, 30, 35, 40});
    b.xformat([](double v) { return f("{:g}%", v); });
    b.set_xlabel("click rate, ± one standard error");
    b.set_title("The honest error bar is longer");
    save(fig, "clusters");
}

// ---------------------------------------------------------------- 5. subtract what you knew before

void fig_cuped() {
    const Values x = {1, 3, 5, 7}, y = {2, 3, 6, 7};
    const double theta = best_theta(x, y), mx = average(x), my = average(y);
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.axhline(my, color(GREY), ls("--"), lw(1.2));
    a.text(0.15, my + 0.12, "average 4.5", fontsize(10), color(GREY));
    const auto line = [&](double v) { return my + theta * (v - mx); };
    a.plot({0.2, 7.8}, {line(0.2), line(7.8)}, color(ORANGE), lw(2));
    for (std::size_t i = 0; i < 4; ++i) a.plot({x[i], x[i]}, {line(x[i]), y[i]}, color(GREEN), lw(5), zorder(2.5));
    a.plot(x, y, "o", color(BLUE), ms(10), zorder(3));
    a.text(4.15, 3.55, "what last month\npredicts: slope 0.9", ha("left"), va("top"), fontsize(10.5), color(ORANGE),
           bold());
    a.annotate("what is left\n(green)", {5.06, 5.65}, {3.1, 6.6}, ha("center"), fontsize(10.5), color(GREEN));
    a.set_xlim(0, 8);
    a.set_ylim(0.5, 8);
    a.set_xlabel("orders last month (X)");
    a.set_ylabel("orders this month (Y)");
    a.set_title("Most of the spread was known before");

    Axes& b = *ax[1];
    const Values t = grid(-0.15, 1.95, 100);
    const auto left = [&](double v) { return variance(y) - 2 * v * covariance(x, y) + v * v * variance(x); };
    b.plot(t, map(t, left), color(BLUE), lw(2.4));
    const auto dot = [&](double at, const std::string& c) {
        b.plot({at}, {left(at)}, "o", color(c), ms(10), zorder(3));
    };
    dot(0, RED);
    dot(1, ORANGE);
    dot(theta, GREEN);
    b.text(0.1, 4.3, "subtract nothing: 4.25", fontsize(10.5), color(RED), va("center"), bold());
    b.text(1.22, 0.25, "subtract X: 0.25", ha("left"), va("center"), fontsize(10.5), color(ORANGE), bold());
    b.text(0.70, 0.20, "subtract 0.9 X: 0.20", ha("right"), va("center"), fontsize(10.5), color(GREEN), bold());
    b.set_xlim(-0.2, 2);
    b.set_ylim(0, 5.6);
    b.set_xticks({0, 0.5, 0.9, 1.5, 2});
    b.set_xlabel("θ: how much of X is subtracted");
    b.set_ylabel("variance that is left");
    b.set_title("The best θ is the bottom of a parabola");
    save(fig, "cuped");
}

// ---------------------------------------------------------------- 6. fixed shares instead of luck

void fig_strata() {
    Figure fig(9.5, 3.9);
    Axes& ax = fig.axes();
    Generator rng(0);
    const auto read = [&] { return rng.normal(10, 2); };
    const auto write = [&] { return rng.normal(60, 5); };
    Values luck, fixed;
    for (int s = 0; s < 20000; ++s) {
        double a = 0, b = 0;
        for (int i = 0; i < 20; ++i) {
            a += (rng.random() < 0.5 ? read() : write()) / 20;
            b += (i % 2 ? read() : write()) / 20;
        }
        luck.push_back(a);
        fixed.push_back(b);
    }
    const Values edges = grid(10, 60, 100);
    ax.hist(luck, edges, color(BLUE), alpha(0.85));
    ax.hist(fixed, edges, color(GREEN), alpha(0.85));
    ax.text(37.6, 4150, f("always 10 reads and 10 writes: 35 ± {:.2f} ms", std_dev(fixed)), fontsize(11), color(GREEN),
            bold());
    ax.text(42.5, 900, f("20 random requests: 35 ± {:.2f} ms", std_dev(luck)), fontsize(11), color(BLUE), bold());
    ax.set_xlim(12, 62);
    ax.set_ylim(0, 4900);
    ax.set_xlabel("average time of 20 requests (ms)");
    ax.set_ylabel("samples (of 20,000)");
    ax.set_title("Half reads (10 ms), half writes (60 ms): the same answer, less luck", bold());
    save(fig, "strata");
}

// ---------------------------------------------------------------- 7. chi-square

void fig_chi_square() {
    Figure fig(13, 4.3);
    auto ax = fig.subplots(1, 3, {{1, 1, 1.75}});
    const auto counts = [&](Axes& a, const Values& seen, const std::string& c, const std::string& title) {
        a.bar(Values{1, 2, 3, 4}, seen, 0.7, color(c));
        a.axhline(10, color("black"), ls("--"), lw(1.4));
        for (std::size_t i = 0; i < 4; ++i)
            a.text(static_cast<double>(i + 1), seen[i] == 9 ? 10.5 : seen[i] + 0.5, f("{:g}", seen[i]), ha("center"),
                   fontsize(10.5));  // not on the dashed line
        for (std::size_t i = 0; i < 4; ++i)
            a.text(static_cast<double>(i + 1), 1.2, f("{:g}", std::pow(seen[i] - 10, 2) / 10), ha("center"),
                   fontsize(10), color("white"), bold());
        a.set_ylim(0, 29);
        a.set_xticks({1, 2, 3, 4});
        a.set_xlabel("server");
        a.set_title(title);
    };
    counts(*ax[0], {12, 8, 9, 11}, BLUE, "0.4 + 0.4 + 0.1 + 0.1 = 1.0");
    counts(*ax[1], {25, 5, 5, 5}, RED, "22.5 + 2.5 + 2.5 + 2.5 = 30");
    ax[0]->set_ylabel("keys (10 expected, dashed)");

    Axes& c = *ax[2];
    Generator rng(5);  // a typical seed: exactly 4.5% of all fair results are above 7.8
    const int throws = 100000;
    Values sums, quiet, loud;
    for (int t = 0; t < throws; ++t) {
        Values seen(4, 0.0);
        for (int key = 0; key < 40; ++key) ++seen[static_cast<std::size_t>(rng.integers(4))];
        sums.push_back(chi_square(seen));
    }
    const double limit = chi_square_limit(3, 0.05);
    int above = 0;
    for (const double v : sums) {
        (v > limit ? loud : quiet).push_back(v);
        above += v > limit;
    }
    const Values edges = grid(-0.1, 19.9, 25);  // the sums are 0, 0.2, 0.4, ...: four of them in each bar
    c.hist(quiet, edges, color(PALE), ec(BLUE), lw(0.6));
    c.hist(loud, edges, color(RED), ec(RED), lw(0.6));
    const Values x = grid(0.02, 20, 300);
    c.plot(x,
           map(x,
               [&](double v) {
                   return 0.8 * throws * std::sqrt(v) * std::exp(-v / 2) / (std::sqrt(2 * std::numbers::pi));
               }),
           color(ORANGE), lw(2.2));
    c.text(3.7, 17600, "chi-square curve, 3 degrees of freedom", fontsize(10.5), color(ORANGE), bold());
    c.annotate("this hash: 1.0", {1.0, 18900}, {5.2, 21200}, ha("center"), fontsize(10.5), color(BLUE));
    c.annotate(f("above 7.8: {:.1f}% of the fair hashes", 100.0 * above / throws), {8.8, 1400}, {12.6, 6000},
               ha("center"), fontsize(10.5), color(RED));
    c.text(19.6, 3400, "30 is far outside →", ha("right"), fontsize(10.5), color(RED));
    c.set_xlim(0, 20);
    c.set_ylim(0, 23000);
    c.set_yticks({});
    c.set_xlabel("chi-square of 40 keys thrown at random");
    c.set_title(f("{:,} fair hashes: {:.1f} on average", throws, average(sums)));
    save(fig, "chi_square");
}

// ---------------------------------------------------------------- 8. many tests

void fig_many_tests() {
    Figure fig(12.5, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Values m = grid(0, 100, 100);
    a.plot(m, map(m, [](double v) { return 1 - std::pow(0.95, v); }), color(RED), lw(2.4));
    a.axhline(0.05, color(GREY), ls(":"), lw(1.4));
    a.text(99, 0.07, "the 5% you had in mind", ha("right"), fontsize(10), color(GREY));
    for (const auto& [tests, text] : {std::pair{1, "1 test: 5%"}, {20, "20 tests: 64%"}, {66, "66 tests: 97%"}}) {
        const double y = 1 - std::pow(0.95, tests);
        a.plot({static_cast<double>(tests)}, {y}, "o", color(RED), ms(9), zorder(3));
        a.text(tests + (tests == 1 ? 5 : 2.5), tests == 1 ? 0.145 : y - 0.035, text, va("top"), fontsize(10.5));
    }
    a.set_xlim(0, 100);
    a.set_ylim(0, 1.04);
    a.yformat(percent);
    a.set_xlabel("independent tests of things that do nothing");
    a.set_ylabel("chance of at least one false alarm");
    a.set_title("One false win is almost certain");

    Axes& b = *ax[1];
    Generator rng(193);  // the example of ./run inference/many_metrics
    const Scorecard world;
    const Values p = world.draw(rng);
    std::vector<std::pair<double, bool>> sorted;
    for (std::size_t i = 0; i < p.size(); ++i) sorted.push_back({p[i], i < static_cast<std::size_t>(world.moved)});
    std::sort(sorted.begin(), sorted.end());
    const Values place = grid(1, 8, 7);
    b.plot(place, Values(8, 0.05), color(GREY), ls(":"), lw(1.6));
    b.plot(place, map(place, [](double k) { return 0.05 * k / 20; }), color(ORANGE), lw(2.2));
    b.plot(place, map(place, [](double k) { return 0.05 / (21 - k); }), color(BLUE), lw(2.2));
    b.plot(place, Values(8, 0.0025), color(BLUE), ls("--"), lw(1.4));
    for (std::size_t i = 0; i < 8; ++i)
        b.plot({static_cast<double>(i + 1)}, {sorted[i].first}, sorted[i].second ? "o" : "X",
               color(sorted[i].second ? GREEN : RED), ms(11), zorder(3));
    b.text(1, 0.058, "5% for everybody", fontsize(10.5), color(GREY));
    b.text(8, 0.0245, "Benjamini–Hochberg", ha("right"), fontsize(10.5), color(ORANGE), bold());
    b.text(8, 0.0043, "Holm", ha("right"), fontsize(10.5), color(BLUE), bold());
    b.text(8, 0.0021, "Bonferroni", ha("right"), va("top"), fontsize(10.5), color(BLUE));
    b.text(4.5, 0.00042, "● really changed", fontsize(10.5), color(GREEN));
    b.text(4.5, 0.00024, "✕ did not change", fontsize(10.5), color(RED));
    b.set_yscale("log");
    b.set_xlim(0.6, 8.4);
    b.set_ylim(0.00012, 0.6);
    b.set_yticks({0.0001, 0.001, 0.0025, 0.01, 0.05, 0.5}, {"0.0001", "0.001", "0.0025", "0.01", "0.05", "0.5"});
    b.set_xticks({1, 2, 3, 4, 5, 6, 7, 8});
    b.set_xlabel("place in the sorted list (20 metrics)");
    b.set_ylabel("p-value");
    b.set_title("One scorecard: which p-values count?");
    save(fig, "many_tests");
}

// ---------------------------------------------------------------- 9. peeking

void fig_peeking() {
    Figure fig(12.5, 4.7);
    auto ax = fig.subplots(1, 2, {{1.15, 1}, {}, 0.16});
    Axes& a = *ax[0];
    Generator rng(27);
    const Values days = grid(1, 20, 19), usual = same_limit(20);
    int crossed = 0, at_the_end = 0;
    const int shown = 40;
    for (int t = 0; t < shown; ++t) {
        const Values z = watch(20, 0, rng);
        const int stop = first_stop(z, usual);
        crossed += stop > 0;
        at_the_end += std::abs(z.back()) > usual.back();
        if (!stop) {
            a.plot(days, z, color("#9db8de"), lw(0.9), zorder(1));
            continue;
        }
        const auto cut = static_cast<std::ptrdiff_t>(stop);
        a.plot(Values(days.begin() + cut - 1, days.end()), Values(z.begin() + cut - 1, z.end()), color("#e9a9a9"),
               lw(1), zorder(1.5));  // nobody looks any more
        a.plot(Values(days.begin(), days.begin() + cut), Values(z.begin(), z.begin() + cut), color(RED), lw(1.7),
               zorder(2));
        a.plot({static_cast<double>(stop)}, {z[static_cast<std::size_t>(stop - 1)]}, "o", color(RED), ms(7), zorder(3));
    }
    a.axhline(1.96, color("black"), ls("--"), lw(1.3));
    a.axhline(-1.96, color("black"), ls("--"), lw(1.3));
    a.text(20.1, 1.96, "1.96", va("center"), fontsize(10));
    a.text(20.1, -1.96, "−1.96", va("center"), fontsize(10));
    a.set_xlim(1, 20);
    a.set_ylim(-4, 4);
    a.set_xticks({1, 5, 10, 15, 20});
    a.set_xlabel("day");
    a.set_ylabel("z on this day");
    a.set_title(f("{} useless changes: {} pass the limit on some day, {} on the last", shown, crossed, at_the_end));

    Axes& b = *ax[1];
    const Values looks = grid(1, 100, 99), exact = stopped_by(same_limit(100));
    Values honest, simulated;
    const Values some = {1, 2, 3, 5, 10, 20, 50, 100};
    for (const double k : some) {
        int alarms = 0;
        for (int t = 0; t < 4000; ++t)
            alarms += first_stop(watch(static_cast<int>(k), 0, rng), same_limit(static_cast<int>(k))) > 0;
        simulated.push_back(alarms / 4000.0);
        honest.push_back(stopped_by(pocock(static_cast<int>(k))).back());
    }
    b.plot(looks, exact, color(RED), lw(2.4));
    b.plot(some, simulated, "o", color(RED), ms(7), zorder(3));
    b.plot(some, honest, "o-", color(GREEN), lw(2.2), ms(6));
    b.text(9.2, 0.225, "the same limit\n1.96 at every look", ha("right"), fontsize(10.5), color(RED), bold());
    b.text(12, 0.065, "a stricter limit for all looks (Pocock)", ha("center"), fontsize(10.5), color(GREEN), bold());
    b.set_xscale("log");
    b.set_xticks({1, 2, 5, 10, 20, 50, 100}, {"1", "2", "5", "10", "20", "50", "100"});
    b.set_xlim(0.93, 108);
    b.set_ylim(0, 0.42);
    b.yformat(percent);
    b.set_xlabel("how often you look");
    b.set_ylabel("false alarms");
    b.set_title("Every look is one more chance to be fooled");
    save(fig, "peeking");
}

// ---------------------------------------------------------------- 10. who chooses the groups?

void fig_random_groups() {
    Figure fig(12.5, 4.5);
    auto ax = fig.subplots(1, 2, {{1.2, 1}});
    Axes& a = *ax[0];
    a.axis_off();
    a.set_aspect_equal();
    const auto user = [&](double x, double y, double orders, bool heavy) {
        a.circle(x, y, heavy ? 0.46 : 0.3, fc(heavy ? ORANGE : PALE_ORANGE), ec(ORANGE), lw(1.4));
        a.text(x, y - 0.02, f("{:g}", orders), ha("center"), va("center"), fontsize(heavy ? 12 : 10.5),
               color(heavy ? "white" : "black"), bold());
    };
    const auto group = [&](double x, const std::string& name, const std::string& mean) {
        a.rect(x, 0, 4.4, 1.35, fc("#f7f7f7"), ec("#bbbbbb"), lw(1.2), rounding(0.15));
        a.text(x + 2.2, 1.55, name, ha("center"), fontsize(11));
        a.text(x + 2.2, -0.42, mean, ha("center"), fontsize(12), bold());
    };
    group(0, "switched the feature on", "9 orders on average");
    group(5.2, "did not", "4 orders on average");
    for (int i = 0; i < 3; ++i) user(0.65 + 1.03 * i, 0.68, 11, true);
    user(3.75, 0.68, 3, false);
    user(5.85, 0.68, 10, true);
    for (int i = 0; i < 3; ++i) user(6.9 + 0.98 * i, 0.68, 2, false);
    a.text(4.8, 2.35, "Every user gains exactly 1 order. The comparison says 5.", ha("center"), fontsize(11),
           color(RED), bold());
    a.text(4.8, -1.15,
           "dark: heavy users (10 orders, 11 with the feature)\nlight: light users (2 orders, 3 with the feature)",
           ha("center"), va("center"), fontsize(10.5), color(GREY));
    a.set_xlim(-0.2, 9.8);
    a.set_ylim(-1.7, 2.8);
    a.set_title("The users choose their group");

    Axes& b = *ax[1];
    const Values difference = {-7, -3, 1, 5, 9}, splits = {1, 16, 36, 16, 1};
    b.bar(difference, splits, 3, colors({BLUE, BLUE, GREEN, BLUE, BLUE}));
    for (std::size_t i = 0; i < 5; ++i)
        b.text(difference[i], splits[i] + 0.8, f("{:g}", splits[i]), ha("center"), fontsize(10.5));
    b.text(1, 41.2, "average of all 70 splits: +1, the truth", fontsize(10.5), color(GREEN), bold(), ha("center"));
    b.set_ylim(0, 45);
    b.set_xticks(difference, {"−7", "−3", "+1", "+5", "+9"});
    b.set_xlabel("measured effect (orders)");
    b.set_ylabel("splits into two groups of four");
    b.set_title("Chance chooses the groups");
    save(fig, "random_groups");
}

// ---------------------------------------------------------------- 11. groups that touch each other

void fig_interference() {
    Figure fig(10.5, 3.9);
    Axes& ax = fig.axes();
    const auto pair = [&](double x, double old_app, double new_app) {
        const auto one = [&](double at, double share, const std::string& c, const std::string& name) {
            if (share < 0) return;
            ax.bar(Values{at}, Values{share}, 0.8, color(c));
            ax.text(at, share + 0.02, percent(share), ha("center"), fontsize(11), bold());
            ax.text(at, 0.03, name, ha("center"), fontsize(10), color("white"));
        };
        one(old_app >= 0 && new_app >= 0 ? x - 0.45 : x, old_app, GREY, "old app");
        one(old_app >= 0 && new_app >= 0 ? x + 0.45 : x, new_app, BLUE, "new app");
    };
    pair(0, 0.5, -1);
    pair(2.6, 0.2, 0.8);
    pair(5.2, -1, 0.5);
    ax.set_xticks({0, 2.6, 5.2}, {"before: everybody\nhas the old app",
                                  "the test: 10 riders with the old app,\n10 riders with the new one",
                                  "after: everybody\nhas the new app"});
    ax.set_xlim(-1.1, 6.3);
    ax.set_ylim(0, 0.98);
    ax.yformat(percent);
    ax.set_ylabel("riders who get a car");
    ax.set_title("10 cars for 20 riders: the test measures who takes the cars from whom", bold());
    save(fig, "interference");
}

// ---------------------------------------------------------------- 12. beliefs

void fig_beliefs() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Values x = grid(0.001, 0.999, 400);
    const auto curve = [&](const Beta& b, const std::string& c) {
        const Values y = map(x, [&](double v) { return b.density(v); });
        a.fill_between(x, y, 0, fc(c), ec("none"), alpha(0.12));
        a.plot(x, y, color(c), lw(2.3));
    };
    const Beta flat, few = flat.after(3, 1), many = flat.after(30, 10);
    curve(flat, GREY);
    curve(few, ORANGE);
    curve(many, BLUE);
    a.text(0.02, 1.12, "before: every rate is possible", fontsize(10.5), color(GREY), bold());
    a.text(0.40, 2.25, f("after 3 of 4:\n{:.0f}% ± {:.0f}", 100 * few.mean(), 100 * few.sd()), ha("center"),
           fontsize(10.5), color(ORANGE), bold());
    a.text(0.55, 5.1, f("after 30 of 40:\n{:.0f}% ± {:.0f}", 100 * many.mean(), 100 * many.sd()), ha("center"),
           fontsize(10.5), color(BLUE), bold());
    a.set_xlim(0, 1);
    a.set_ylim(0, 6.6);
    a.set_yticks({});
    a.xformat(percent);
    a.set_xlabel("click rate of the button");
    a.set_ylabel("how plausible");
    a.set_title("Data make the belief narrower");

    Axes& b = *ax[1];
    Generator rng(0);
    const Restaurants town(2000, rng);
    const std::vector<std::size_t> by_raw = town.ranking(false), by_pulled = town.ranking(true);
    const auto dots = [&](std::vector<std::size_t>::const_iterator from, std::vector<std::size_t>::const_iterator to,
                          const std::string& c, double size, double z) {
        Values n, y;
        for (; from != to; ++from) {
            n.push_back(town.reviews[*from] * std::exp(rng.uniform(-0.12, 0.12)));
            y.push_back(town.raw[*from]);
        }  // spread equal dots a little
        b.scatter(n, y, color(c), ms(size), alpha(size > 4 ? 0.95 : 0.6), zorder(z));
    };
    dots(by_raw.begin() + 20, by_raw.end(), "#9db8de", 3.5, 1);
    dots(by_raw.begin(), by_raw.begin() + 20, RED, 6, 3);
    dots(by_pulled.begin(), by_pulled.begin() + 20, GREEN, 6, 3);
    b.axhline(3.8, color("black"), ls("--"), lw(1.2));
    b.text(13, 4.93, "red: the 20 best averages", fontsize(10.5), color(RED), bold(), va("center"));
    b.text(13, 4.70, "green: the 20 best with 20 reviews of 3.8 added", fontsize(10.5), color(GREEN), bold(),
           va("center"));
    b.text(480, 3.0, "dashed: average of the town, 3.8", ha("right"), fontsize(10.5), va("center"));
    b.set_xscale("log");
    b.set_xlim(1.6, 620);
    b.set_ylim(2.2, 5.15);
    b.set_xticks({2, 5, 10, 20, 50, 100, 200, 500}, {"2", "5", "10", "20", "50", "100", "200", "500"});
    b.set_xlabel("number of reviews");
    b.set_ylabel("average stars");
    b.set_title("2,000 restaurants: few reviews, extreme averages");
    save(fig, "beliefs");
}

}  // namespace

int main() {
    fig_null_world();
    fig_power();
    fig_pairs();
    fig_clusters();
    fig_cuped();
    fig_strata();
    fig_chi_square();
    fig_many_tests();
    fig_peeking();
    fig_random_groups();
    fig_interference();
    fig_beliefs();
    print("12 figures saved to inference/images/");
}
