/// Draw the pictures used in randomness/README.md (saved to randomness/images/). Every number in them is
/// computed here.
///
///     ./run randomness/make_figures
#include <cmath>
#include <numbers>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "randomness/events.hpp"
#include "randomness/samplers.hpp"

using namespace randomness;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  LIGHT = "#d0d0d0";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf";
const std::vector<std::string> ITEM = {BLUE, ORANGE, GREEN}, PALE_ITEM = {PALE, PALE_ORANGE, PALE_GREEN};
const std::vector<std::string> NAME = {"A", "B", "C"};
constexpr double PI = std::numbers::pi;

void save(Figure& fig, const std::string& name) { fig.save("randomness/images/" + name + ".svg"); }

// ---------------------------------------------------------------- 1. a seed is a place on a circle

Point on_circle(double step, double r) {  // step 0 is at the top, clockwise
    const double a = PI / 2 - 2 * PI * step / 16;
    return {r * std::cos(a), r * std::sin(a)};
}
/// An arc outside the circle with an arrow at its end: the walk of one seed.
void walk(Axes& a, double from, double to, double r, const std::string& c) {
    std::vector<double> x, y;
    for (double s = from; s <= to; s += 0.05) {
        const auto [px, py] = on_circle(s, r);
        x.push_back(px);
        y.push_back(py);
    }
    a.plot(x, y, color(c), lw(2.4));
    a.arrow({x[x.size() - 4], y[y.size() - 4]}, on_circle(to + 0.22, r), color(c), lw(2.4), arrowstyle("-|>"),
            shrink(0));
}

void fig_seed_circle() {
    Figure fig(13, 4.9);
    fig.grid(1, 3, {.width_ratios = {1.25, 1, 1}});
    Axes& a = fig.cell(0, 0);
    a.set_aspect_equal();
    a.axis_off();
    a.set_xlim(-1.75, 1.75);
    a.set_ylim(-1.45, 1.75);
    std::vector<i64> order = {7};
    for (TinyRng rng(7); order.size() < 16;) order.push_back(rng.next());
    for (int i = 0; i < 16; ++i) {
        a.arrow(on_circle(i, 1), on_circle(i + 1, 1), color(GREY), lw(1.2), shrink(12), zorder(1));
        const auto [x, y] = on_circle(i, 1);
        const i64 v = order[static_cast<std::size_t>(i)];
        const std::string c = v == 7 ? BLUE : v == 2 ? ORANGE : "";
        a.circle(x, y, 0.135, fc(c.empty() ? "white" : c), ec(c.empty() ? GREY : c), lw(1.3), zorder(2));
        a.text(x, y, std::to_string(v), ha("center"), va("center"), fontsize(11), bold(),
               color(c.empty() ? "black" : "white"), zorder(3));
    }
    walk(a, 0.15, 4.9, 1.24, BLUE);
    walk(a, -2.85, 1.9, 1.4, ORANGE);
    a.text(1.27, 0.82, "seed 7:\n6, 1, 8, 11, 10", ha("left"), va("center"), fontsize(10.5), color(BLUE), bold());
    a.text(-1.05, 1.36, "seed 2:\n13, 4, 7, 6, 1", ha("right"), va("center"), fontsize(10.5), color(ORANGE), bold());
    a.text(0, 0, "next = remainder of\n(5 × last + 3) / 16", ha("center"), va("center"), fontsize(11));
    a.set_title("A seed is a place on the circle");

    const auto pairs = [](Axes& ax, auto rng, int n, double size, const std::string& c) {
        std::vector<double> x, y;
        double last = rng.random();
        for (int i = 0; i < n; ++i) {
            const double next = rng.random();
            x.push_back(last);
            y.push_back(next);
            last = next;
        }
        ax.plot(x, y, "o", color(c), ms(size));
        ax.set_xlim(-0.03, 1.03);
        ax.set_ylim(-0.03, 1.03);
        ax.set_xticks({0, 0.5, 1});
        ax.set_yticks({0, 0.5, 1});
        ax.set_aspect_equal();
        ax.set_xlabel("a random number");
    };
    Axes& b = fig.cell(0, 1);
    pairs(b, TinyRng(7), 16, 7, BLUE);
    b.set_ylabel("the next one");
    b.set_title("Tiny generator: all 16 pairs");
    Axes& c = fig.cell(0, 2);
    pairs(c, Random(7), 900, 2.6, GREEN);
    c.set_title("Random(7): 900 pairs");
    save(fig, "seed_circle");
}

// ---------------------------------------------------------------- 2. the ruler and the curve

void fig_ruler() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Weights p = {0.5, 0.3, 0.2};
    double from = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        a.rect(static_cast<double>(i) + 0.62, from, 0.76, p[i], fc(PALE_ITEM[i]), ec(ITEM[i]), lw(1.5), zorder(1));
        a.text(static_cast<double>(i) + 1, from + p[i] / 2, f("{:g}", p[i]), ha("center"), va("center"), fontsize(12),
               bold(), color(ITEM[i]), zorder(4));
        from += p[i];
    }
    TinyRng rng(7);
    for (int k = 0; k < 5; ++k) {
        const double u = rng.random();
        const std::size_t i = on_the_ruler(p, u);
        a.arrow({0.08, u}, {static_cast<double>(i) + 0.62, u}, color(ITEM[i]), lw(1.4), shrink(0), zorder(3));
        a.plot({0.05}, {u}, "o", color(ITEM[i]), ms(6), zorder(3));
        a.text(0.34, u + 0.008, f("{:g}", u), ha("center"), va("bottom"), fontsize(9.5), color(ITEM[i]), zorder(3));
    }
    for (const double end : {0.5, 0.8, 1.0}) a.hline(end, 0, 3.6, color(GREY), ls(":"), lw(1), zorder(0.5));
    a.set_xlim(0, 3.6);
    a.set_ylim(0, 1.04);
    a.set_xticks({1, 2, 3}, {"page A", "page B", "page C"});
    a.set_yticks({0, 0.5, 0.8, 1});
    a.set_ylabel("random number u");
    a.set_title("Five numbers choose five pages");

    Axes& b = *ax[1];
    std::vector<double> t, F;
    for (double x = 0; x <= 40; x += 0.25) {
        t.push_back(x);
        F.push_back(1 - std::exp(-x / 10));
    }
    b.plot(t, F, color("black"), lw(2.2), zorder(3));
    for (int k = 0; k < 20; ++k) {
        const double u = (k + 0.5) / 20, x = waiting_time(1 - u, 10);
        b.plot({0, x, x}, {u, u, 0}, color(BLUE), lw(0.9), alpha(0.75), zorder(1));
        b.plot({0}, {u}, "o", color(BLUE), ms(4.5), zorder(4), no_clip());
        b.plot({x}, {0}, "o", color(ORANGE), ms(5.5), zorder(4), no_clip());
    }
    b.text(23.5, 0.62, "equal steps on the left,\nunequal steps at the bottom:\nmany short waits, a few long ones",
           ha("left"), va("center"), fontsize(10.5), bbox("white", "none", 0.3));
    b.set_xlim(0, 40);
    b.set_ylim(0, 1.04);
    b.set_xlabel("waiting time (ms), mean 10 ms");
    b.set_ylabel("random number u");
    b.set_title("The same with a curve: 20 waiting times");
    save(fig, "ruler");
}

// ---------------------------------------------------------------- 3. rejection

void fig_rejection() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.axis_off();
    a.set_xlim(-0.3, 8.3);
    a.set_ylim(-1.5, 2.75);
    for (int i = 0; i < 8; ++i) {
        const bool keep = i < 6;
        a.rect(i + 0.06, 0, 0.88, 0.88, fc(keep ? PALE_GREEN : "#eeeeee"), ec(keep ? GREEN : GREY), lw(1.5),
               rounding(0.08));
        a.text(i + 0.5, 0.44, std::to_string(i), ha("center"), va("center"), fontsize(15), bold(),
               color(keep ? GREEN : GREY));
        a.arrow({4, 1.85}, {i + 0.5, 0.95}, color(keep ? GREEN : GREY), lw(1.1), shrink(2));
    }
    a.box(4, 2.15, 3, 0.56, "draw three random bits", fc("white"), ec("black"), fontsize(11));
    a.arrow({7.98, 0.75}, {5.55, 2.2}, color(RED), lw(1.8), curve(0.55), shrink(1));
    a.text(7, -0.35, "too large:\ndraw again", ha("center"), va("top"), fontsize(11), color(RED), bold());
    a.text(3, -0.35, "keep: six results,\nall with the same chance", ha("center"), va("top"), fontsize(11),
           color(GREEN), bold());
    a.set_title("A fair die from random bits");

    Axes& b = *ax[1];
    const auto wanted = [](double x) { return 6 * x * (1 - x); };
    Random rng(3);
    std::vector<double> kx, ky, rx, ry;
    for (int i = 0; i < 700; ++i) {
        const double x = rng.random(), y = rng.uniform(0, 1.5);
        (y < wanted(x) ? kx : rx).push_back(x);
        (y < wanted(x) ? ky : ry).push_back(y);
    }
    b.plot(rx, ry, "o", color("#bdbdbd"), ms(3.2));
    b.plot(kx, ky, "o", color(GREEN), ms(3.2));
    std::vector<double> x, y;
    for (double v = 0; v <= 1.0001; v += 0.01) {
        x.push_back(v);
        y.push_back(wanted(std::min(v, 1.0)));
    }
    b.plot(x, y, color("black"), lw(2.4));
    b.axhline(1.5, color(GREY), ls("--"), lw(1.4));
    b.text(0.5, 1.55, "the cover: M times what we can draw", ha("center"), va("bottom"), fontsize(10.5), color(GREY));
    b.text(0.5, 0.45, "keep", ha("center"), va("center"), fontsize(13), bold(), color(GREEN),
           bbox("white", "none", 0.45));
    b.text(0.045, 1.22, "throw\naway", ha("left"), va("center"), fontsize(11), bold(), color("#555555"),
           bbox("white", "none", 0.45));
    b.set_xlim(0, 1);
    b.set_ylim(0, 1.75);
    b.set_xlabel("result x");
    b.set_ylabel("height");
    b.set_title("Any shape: keep the points under the curve");
    save(fig, "rejection");
}

// ---------------------------------------------------------------- 4. the tree of a fair shuffle

void fig_shuffle() {
    Figure fig(13, 4.9);
    fig.grid(1, 2, {.width_ratios = {1.55, 1}});
    Axes& a = fig.cell(0, 0);
    a.axis_off();
    a.set_xlim(0, 12);
    a.set_ylim(-0.3, 7.2);
    const std::string abc = "ABC";
    a.box(6, 6.5, 2.6, 0.75, "A  B  C", fc("white"), ec("black"), fontsize(13));
    a.text(0, 5.35, "last place:\n1 of 3", ha("left"), va("center"), fontsize(10.5), color(GREY));
    a.text(0, 2.95, "middle:\n1 of 2", ha("left"), va("center"), fontsize(10.5), color(GREY));
    for (int last = 0; last < 3; ++last) {
        const double x = 2.75 + 3.6 * last;
        a.arrow({6, 6.08}, {x, 4.78}, color(BLUE), lw(1.5), shrink(2));
        a.text((6 + x) / 2 + (last == 1   ? 0.42
                              : last == 0 ? -0.55
                                          : 0.55),
               5.52, "1/3", ha("center"), va("center"), fontsize(10.5), color(BLUE));
        std::string rest;
        for (int i = 0; i < 3; ++i)
            if (i != last) rest += abc[static_cast<std::size_t>(i)];
        a.box(x, 4.35, 2.3, 0.75, f("?  ?  {}", abc[static_cast<std::size_t>(last)]), fc(PALE), ec(BLUE), fontsize(13));
        for (int m = 0; m < 2; ++m) {
            const double lx = x - 0.86 + 1.72 * m;
            a.arrow({x, 3.93}, {lx, 1.95}, color(GREEN), lw(1.5), shrink(2));
            a.text((x + lx) / 2 + (m ? 0.4 : -0.4), 3.0, "1/2", ha("center"), va("center"), fontsize(10.5),
                   color(GREEN));
            a.box(lx, 1.5, 1.5, 0.75,
                  f("{}  {}  {}", rest[static_cast<std::size_t>(1 - m)], rest[static_cast<std::size_t>(m)],
                    abc[static_cast<std::size_t>(last)]),
                  fc(PALE_GREEN), ec(GREEN), fontsize(12));
            a.text(lx, 0.72, "1/6", ha("center"), va("center"), fontsize(11), bold());
        }
    }
    a.set_title("Choose among those that are left: six runs, six orders");

    Axes& b = fig.cell(0, 1);
    const Chances c = every_path([](auto& rng) { return swapped_with_anyone("ABC", rng); });
    std::vector<std::string> names;
    std::vector<double> runs;
    std::vector<std::string> tone;
    for (const auto& [order, n] : c.ways) {
        names.push_back(order);
        runs.push_back(static_cast<double>(n));
        tone.push_back(n > 4 ? ORANGE : "#f0b67f");
    }
    b.bar(names, runs, 0.72, colors(tone));
    for (std::size_t i = 0; i < runs.size(); ++i)
        b.text(static_cast<double>(i), 2, f("{:g}", runs[i]), ha("center"), va("center"), fontsize(12), bold(),
               color("white"));
    b.axhline(4.5, color("black"), ls("--"), lw(1.5));
    b.text(2.5, 5.35, "fair would be 27 / 6 = 4.5 runs each", ha("center"), va("center"), fontsize(10.5));
    b.set_ylim(0, 6);
    b.set_ylabel("runs that end in this order (of 27)");
    b.set_title("Swap with anyone: not fair");
    save(fig, "shuffle");
}

// ---------------------------------------------------------------- 5. the reservoir

void fig_reservoir() {
    const int n = 8, k = 2;
    const auto kept = [&](const Chances& c) {
        std::vector<double> p(n);
        for (const auto& [seats, chance] : c.of)
            for (int i = 1; i <= n; ++i)
                if (seats.find(static_cast<char>('0' + i)) != std::string::npos)
                    p[static_cast<std::size_t>(i - 1)] += chance;
        return p;
    };
    const std::vector<double> fair = kept(every_path([&](auto& rng) { return reservoir(n, k, rng); }));
    const std::vector<double> coin = kept(every_path([&](auto& rng) { return coin_reservoir(n, k, rng); }));
    Figure fig(11.5, 3.9);
    auto ax = fig.subplots(1, 2);
    std::vector<double> x;
    for (int i = 1; i <= n; ++i) x.push_back(i);
    for (int side = 0; side < 2; ++side) {
        Axes& a = *ax[static_cast<std::size_t>(side)];
        const auto& p = side ? coin : fair;
        a.bar(x, p, 0.75, color(side ? ORANGE : GREEN));
        for (int i = 0; i < n; ++i)
            a.text(i + 1, 0.045, f("{:.0f}%", 100 * p[static_cast<std::size_t>(i)]), ha("center"), va("center"),
                   fontsize(10.5), color("white"), bold());
        a.axhline(static_cast<double>(k) / n, color("black"), ls("--"), lw(1.3));
        a.set_ylim(0, 0.6);
        a.set_yticks({0, 0.25, 0.5}, {"0%", "25%", "50%"});
        a.set_xticks(x);
        a.set_xlabel("request number, in order of arrival");
    }
    ax[0]->set_ylabel("chance to have a seat at the end");
    ax[0]->set_title("Request i gets a seat with chance 2/i: fair");
    ax[1]->set_title("Every new request with chance 1/2: not fair");
    save(fig, "reservoir");
}

// ---------------------------------------------------------------- 6. the race

void fig_race() {
    const Weights weight = {5, 3, 2};
    Figure fig(12, 4.6);
    fig.grid(1, 2, {.width_ratios = {1.7, 1}});
    Axes& a = fig.cell(0, 0);
    Random rng(1161);  // chosen to be typical and easy to read: 5, 3 and 2 wins, and no dot behind another
    const int rows = 10;
    std::vector<int> won(3);
    for (int r = 0; r < rows; ++r) {
        const Weights u = {1 - rng.random(), 1 - rng.random(), 1 - rng.random()}, t = ring_times(weight, u);
        const std::size_t first = first_to_ring(weight, u);
        ++won[first];
        const double y = rows - r;
        a.hline(y, 0, 1.0, color("#e3e3e3"), lw(1), zorder(0.5));
        a.hline(y, 0, t[first], color(ITEM[first]), lw(3), zorder(1));
        for (std::size_t i = 0; i < 3; ++i)
            if (t[i] <= 1)
                a.plot({t[i]}, {y}, "o", color(i == first ? ITEM[i] : "white"), mec(ITEM[i]), mew(1.8),
                       ms(i == first ? 10 : 7), zorder(3));
        a.text(1.07, y, NAME[first], ha("center"), va("center"), fontsize(12.5), bold(), color(ITEM[first]));
    }
    a.text(1.07, rows + 0.85, "winner", ha("center"), va("center"), fontsize(10), color(GREY));
    a.set_xlim(0, 1.15);
    a.set_xticks({0, 0.2, 0.4, 0.6, 0.8, 1});
    a.set_ylim(0.3, rows + 1.2);
    a.set_yticks({});
    a.set_ylabel("ten races");
    a.set_xlabel("time at which the clock rings");
    a.set_title("The first clock to ring wins");
    Axes& b = fig.cell(0, 1);
    const int races = 200000;
    std::vector<double> share(3);
    for (int r = 0; r < races; ++r)
        share[first_to_ring(weight, {1 - rng.random(), 1 - rng.random(), 1 - rng.random()})] += 1.0 / races;
    b.bar({"A, weight 5", "B, weight 3", "C, weight 2"}, share, 0.68, colors(ITEM));
    for (std::size_t i = 0; i < 3; ++i)
        b.text(static_cast<double>(i), share[i] + 0.015, f("{:.1f}%", 100 * share[i]), ha("center"), va("bottom"),
               fontsize(11), bold(), color(ITEM[i]));
    b.set_ylim(0, 0.62);
    b.set_yticks({0, 0.2, 0.3, 0.5}, {"0%", "20%", "30%", "50%"});
    b.grid(true, "y");
    b.set_title(f("Winners of {:,} races", races));
    save(fig, "race");
}

// ---------------------------------------------------------------- 7. Monte Carlo: cars in squares

constexpr double SQUARE = 500, DRIVE = 40;
struct Car {
    double x, y, to_x, to_y;
    bool moved_out() const { return to_x < 0 || to_x >= SQUARE || to_y < 0 || to_y >= SQUARE; }
};
Car random_car(Random& rng) {
    const double x = rng.uniform(0, SQUARE), y = rng.uniform(0, SQUARE), angle = rng.uniform(0, 2 * PI);
    return {x, y, x + DRIVE * std::cos(angle), y + DRIVE * std::sin(angle)};
}

void fig_monte_carlo() {
    const double truth = 4 * DRIVE / (PI * SQUARE) - DRIVE * DRIVE / (PI * SQUARE * SQUARE);
    Figure fig(12.5, 5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Random rng(8);
    a.rect(0, 0, SQUARE, SQUARE, fc("#fafafa"), ec("black"), lw(1.8), zorder(0.5));
    int out = 0;
    const int cars = 150;
    for (int i = 0; i < cars; ++i) {
        const Car c = random_car(rng);
        const std::string tone = c.moved_out() ? ORANGE : "#8aa7d6";
        out += c.moved_out();
        a.arrow({c.x, c.y}, {c.to_x, c.to_y}, color(tone), lw(c.moved_out() ? 2 : 1.3), shrink(0),
                zorder(c.moved_out() ? 3 : 2));
    }
    a.set_xlim(-55, SQUARE + 55);
    a.set_ylim(-55, SQUARE + 55);
    a.set_aspect_equal();
    a.set_xticks({0, 250, 500});
    a.set_yticks({0, 250, 500});
    a.set_xlabel("metres");
    a.set_ylabel("metres");
    a.set_title(f("{} cars drive 40 m, {} leave the square", cars, out));

    Axes& b = *ax[1];
    std::vector<double> stops;
    for (double n = 100; n < 1.01e6; n *= std::sqrt(10.0)) stops.push_back(std::round(n));
    const int runs = 40;
    std::vector<double> square(stops.size());
    for (int r = 0; r < runs; ++r) {
        Random own(100 + r);
        double hits = 0, n = 0;
        std::vector<double> error;
        for (std::size_t s = 0; s < stops.size(); ++s) {
            for (; n < stops[s]; ++n) hits += random_car(own).moved_out();
            error.push_back(std::max(std::abs(hits / n - truth), 2e-6));
            square[s] += error.back() * error.back() / runs;
        }
        b.plot(stops, error, color("#bcd0ee"), lw(1), zorder(1));
    }
    std::vector<double> rms, line;
    for (std::size_t s = 0; s < stops.size(); ++s) {
        rms.push_back(std::sqrt(square[s]));
        line.push_back(std::sqrt(truth * (1 - truth) / stops[s]));
    }
    b.plot(stops, line, color(RED), lw(2.4), zorder(3), label("formula: typical error"));
    b.plot(stops, rms, "o", color("black"), ms(6.5), zorder(4), label(f("typical error of the {} runs", runs)));
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_xlim(80, 1.3e6);
    b.set_ylim(1e-5, 0.12);
    b.set_xticks({100, 1000, 10000, 100000, 1000000}, {"100", "1,000", "10,000", "100,000", "1 million"});
    b.set_yticks({1e-5, 1e-4, 1e-3, 1e-2, 1e-1}, {"0.001", "0.01", "0.1", "1", "10"});
    b.set_xlabel("number of cars");
    b.set_ylabel("error of the estimate (percentage points)");
    b.set_title("100 times the cars: one more correct digit");
    b.legend(loc("lower left"));
    save(fig, "monte_carlo");
}

// ---------------------------------------------------------------- 8. a clock that jumps

void fig_events() {
    const ServerRun run = one_server({{0, 4}, {2, 3}, {3, 1}, {10, 2}}, true);
    Figure fig(12, 4.7);
    Axes& ax = fig.axes();
    std::vector<double> t, inside;
    for (const Moment& m : run.log) {
        t.push_back(m.time);
        inside.push_back(m.inside);
    }
    for (std::size_t i = 0; i + 1 < t.size(); ++i)
        if (inside[i] > 0) ax.rect(t[i], 0, t[i + 1] - t[i], inside[i], fc(PALE), ec("none"), zorder(0.5));
    ax.step(t, inside, where("post"), color(BLUE), lw(2.4), zorder(2));
    for (std::size_t i = 0; i < run.log.size(); ++i) {
        const Moment& m = run.log[i];
        const std::string c = m.arrival ? GREEN : ORANGE;
        ax.plot({m.time}, {-0.55}, "o", color(c), ms(9), zorder(4));
        ax.text(m.time, -0.82, f("{} {}", m.request, m.arrival ? "arrives" : "done"), ha("center"), va("top"),
                fontsize(10), color(c), bold());
        if (i + 1 < run.log.size())
            ax.arrow({m.time, 3.75}, {run.log[i + 1].time, 3.75}, color(RED), lw(1.6), curve(-0.45), shrink(3));
        ax.text(m.time, 3.62, f("{:g}", m.time), ha("center"), va("top"), fontsize(11), color(RED), bold());
        ax.vline(m.time, -0.45, 3.2, color(LIGHT), ls(":"), lw(1.1), zorder(0.4));
    }
    ax.text(5.5, 1.0, f("area = {:g}", run.area), ha("center"), va("center"), fontsize(11), color(BLUE));
    ax.text(12.5, 3.75, "the clock\njumps", ha("left"), va("center"), fontsize(10.5), color(RED), bold());
    ax.text(12.5, 1.4, "requests\ninside", ha("left"), va("center"), fontsize(10.5), color(BLUE), bold());
    ax.text(12.5, -0.75, "events", ha("left"), va("center"), fontsize(10.5), color(GREY), bold());
    ax.set_xlim(-0.6, 14.1);
    ax.set_ylim(-1.35, 4.75);
    ax.set_yticks({0, 1, 2, 3});
    ax.set_xticks({0, 2, 4, 6, 8, 10, 12});
    ax.set_xlabel("time (s)");
    ax.set_title("Eight events are the whole story of twelve seconds", bold());
    save(fig, "events");
}

// ---------------------------------------------------------------- 9. the next word

void fig_next_word() {
    const Weights p = {0.50, 0.25, 0.17, 0.05, 0.03};
    const std::vector<std::string> words = {"mat", "sofa", "roof", "moon", "spoon"};
    const std::vector<std::pair<std::string, Weights>> ways = {{"the model", p},
                                                               {"temperature 0.5", with_temperature(p, 0.5)},
                                                               {"temperature 2", with_temperature(p, 2)},
                                                               {"top-k, k = 2", top_k(p, 2)},
                                                               {"top-p, p = 0.9", top_p(p, 0.9)}};
    Figure fig(13.5, 3.7);
    auto ax = fig.subplots(1, 5);
    for (std::size_t w = 0; w < ways.size(); ++w) {
        Axes& a = *ax[w];
        const auto& q = ways[w].second;
        const std::vector<double> y = {4, 3, 2, 1, 0};
        a.barh(y, q, 0.7, color(w == 0 ? GREY : BLUE));
        for (std::size_t i = 0; i < 5; ++i) {
            a.rect(0, y[i] - 0.44, 1, 0.88, fc("#f2f2f2"), ec("none"), zorder(0.2));  // ties the number to its bar
            if (w > 0) a.vline(p[i], y[i] - 0.44, y[i] + 0.44, color("black"), lw(1.8));
            a.text(0.97, y[i], q[i] == 0 ? "0" : f("{:.{}f}%", 100 * q[i], q[i] < 0.01 ? 1 : 0), ha("right"),
                   va("center"), fontsize(10.5), color(q[i] == 0 ? RED : "black"), bold());
        }
        a.set_xlim(0, 1.04);
        a.set_ylim(-0.6, 4.6);
        a.set_xticks({});
        a.set_yticks(y, w == 0 ? words : std::vector<std::string>(5, ""));
        a.tick_size(11);
        a.spines("bottom", false);
        a.set_title(ways[w].first);
    }
    save(fig, "next_word");
}

// ---------------------------------------------------------------- 10. accept or replace

void fig_speculative() {
    const Weights p = {0.5, 0.3, 0.2}, q = {0.3, 0.6, 0.1};
    Figure fig(11.5, 4.9);
    Axes& ax = fig.axes();
    for (std::size_t i = 0; i < 3; ++i) {
        const double x = 1.6 * static_cast<double>(i), both = std::min(p[i], q[i]);
        ax.rect(x - 0.45, 0, 0.9, both, fc(PALE_GREEN), ec(GREEN), lw(1.5), zorder(2));
        ax.text(x, both / 2, f("accepted\n{:g}", both), ha("center"), va("center"), fontsize(10.5), color(GREEN),
                bold(), zorder(4));
        if (q[i] > p[i]) {
            ax.rect(x - 0.45, both, 0.9, q[i] - both, fc(PALE_ORANGE), ec(ORANGE), lw(1.5), hatch("///"), zorder(2));
            ax.text(x, both + (q[i] - both) / 2, f("rejected\n{:g}", round_to(q[i] - both, 3)), ha("center"),
                    va("center"), fontsize(10.5), color(ORANGE), bold(), zorder(4), bbox("white", "none", 0.2, 0.9));
        } else {
            ax.rect(x - 0.45, both, 0.9, p[i] - both, fc(PALE), ec(BLUE), lw(1.5), ls("--"), zorder(2));
            ax.text(x, both + (p[i] - both) / 2, f("missing {:g}", round_to(p[i] - both, 3)), ha("center"),
                    va("center"), fontsize(10.5), color(BLUE), bold(), zorder(4));
        }
        ax.hline(p[i], x - 0.55, x + 0.55, color("black"), lw(2.6), zorder(5));
        ax.text(x + 0.58, p[i], f("p = {:g}", p[i]), ha("left"), va("center"), fontsize(10.5), bold());
        ax.text(x + 0.58, q[i] + (std::abs(q[i] - p[i]) < 0.12 ? -0.01 : 0), f("q = {:g}", q[i]), ha("left"),
                va("center"), fontsize(10.5), color(GREY));
    }
    ax.arrow({1.12, 0.47}, {0.5, 0.42}, color(ORANGE), lw(2), curve(0.25), shrink(1));
    ax.arrow({2.08, 0.5}, {3.1, 0.22}, color(ORANGE), lw(2), curve(-0.3), shrink(1));
    ax.text(0.8, 0.535, "0.2 goes here", ha("center"), va("center"), fontsize(10), color(ORANGE), bold());
    ax.text(3.02, 0.425, "0.1 goes here", ha("center"), va("center"), fontsize(10), color(ORANGE), bold());
    ax.set_xlim(-0.7, 4.35);
    ax.set_ylim(0, 0.68);
    ax.set_xticks({0, 1.6, 3.2}, {"word A", "word B", "word C"});
    ax.tick_size(11.5);
    ax.set_ylabel("probability");
    ax.set_title("What is rejected is exactly what is missing elsewhere", bold());
    save(fig, "speculative");
}

// ---------------------------------------------------------------- 11. jitter

void fig_jitter() {
    Figure fig(13, 5.2);
    fig.grid(2, 2, {.width_ratios = {1.25, 1}});
    const Crowd c;
    const double seconds = 16;
    const std::vector<std::tuple<Rule, std::string, std::string>> two = {
        {Rule::Fixed, "everybody waits exactly 1 s", RED},
        {Rule::Full, "everybody waits a random time (full jitter)", BLUE}};
    for (int row = 0; row < 2; ++row) {
        const auto& [rule, name, tone] = two[static_cast<std::size_t>(row)];
        Random rng(1);
        const CrowdRun run = crowd(c, rule, rng);
        Axes& a = fig.cell(row, 0);
        for (std::size_t i = 0; i < run.per_tick.size() && static_cast<double>(i) * c.tick < seconds; ++i)
            if (run.per_tick[i] > 0)
                a.vline((static_cast<double>(i) + 0.5) * c.tick, 0.6, run.per_tick[i], color(tone),
                        lw(row == 0 ? 2.6 : 2.2));
        a.axhline(c.per_tick, color("black"), ls("--"), lw(1.5));
        a.text(seconds + 0.25, 10, "the server\nlets in 10", ha("left"), va("center"), fontsize(10),
               bbox("white", "none", 0.2), zorder(6));
        a.set_yscale("log");
        a.set_ylim(0.6, 2500);
        a.set_xlim(-0.2, seconds + 2.7);
        a.set_xticks({0, 2, 4, 6, 8, 10, 12, 14, 16});
        a.set_yticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
        a.set_ylabel("tries per 0.1 s");
        a.set_title(name);
        if (row == 1) a.set_xlabel("seconds after the crash");
    }
    Axes& b = fig.cell(0, 1, 2, 1);
    const std::vector<std::tuple<Rule, std::string, std::string>> all = {
        {Rule::Full, "full jitter", BLUE},
        {Rule::Equal, "equal jitter", GREEN},
        {Rule::Percent, "doubling ± 10%", "#7b4fb3"},
        {Rule::Fixed, "always 1 s", RED},
        {Rule::Doubling, "doubling, no jitter", ORANGE}};
    for (const auto& [rule, name, tone] : all) {
        Random rng(1);
        const CrowdRun run = crowd(c, rule, rng);
        std::vector<double> t, share;
        for (std::size_t i = 0; i < run.in_at.size(); ++i) {
            t.push_back(std::max(run.in_at[i], 0.1));
            share.push_back(static_cast<double>(i + 1) / static_cast<double>(run.in_at.size()));
        }
        b.step(t, share, where("post"), color(tone), lw(2.2), label(name));
    }
    b.axvline(10, color("black"), ls(":"), lw(1.4));
    b.set_xscale("log");
    b.set_xlim(0.1, 8000);
    b.set_ylim(0, 1.04);
    b.set_xticks({1, 10, 60, 600, 6000}, {"1 s", "10 s\n(possible)", "1 min", "10 min", "100 min"});
    b.set_yticks({0, 0.5, 1}, {"0", "500", "1,000"});
    b.set_ylabel("clients that are back");
    b.set_xlabel("time after the crash (log scale)");
    b.set_title("When are they back?");
    b.legend(loc("upper left"));
    save(fig, "jitter");
}

}  // namespace

int main() {
    fig_seed_circle();
    fig_ruler();
    fig_rejection();
    fig_shuffle();
    fig_reservoir();
    fig_race();
    fig_monte_carlo();
    fig_events();
    fig_next_word();
    fig_speculative();
    fig_jitter();
    print("11 figures saved to randomness/images/");
}
