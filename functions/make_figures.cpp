/// Draw the pictures used in functions/README.md (saved to functions/images/). Every curve and every
/// number in them is computed here, with the functions of shapes.hpp.
///
///     ./run functions/make_figures
#include <cmath>
#include <numbers>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "functions/shapes.hpp"

using namespace lab;
using namespace lab::plot;
using namespace functions;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1";

void save(Figure& fig, const std::string& name) { fig.save("functions/images/" + name + ".svg"); }

/// A real minus sign in front of negative numbers.
std::string number(double x, const std::string& spec = "{:g}") { return (x < 0 ? "−" : "") + f(spec, std::abs(x)); }

/// y = fn(x) at 300 points from lo to hi.
template <class F>
std::pair<Vec, Vec> curve(double lo, double hi, F fn) {
    const Vec x = linspace(lo, hi, 300).vec();
    Vec y;
    for (const double v : x) y.push_back(fn(v));
    return {x, y};
}

// ---------------------------------------------------------------- the nine shapes

struct Panel {
    std::string title, sentence, left, right;
    double lo, hi, bottom, top;
    double (*fn)(double);
    Point left_at, right_at;  // where the two notes stand, in fractions of the panel
};

void fig_gallery() {
    const std::vector<Panel> panels = {
        {"straight line: a + bx",
         "“a fixed start, then the\nsame for each one”",
         "starts at\na fixed cost",
         "never stops, always\nat the same pace",
         0,
         10,
         0,
         10,
         [](double x) { return line(2, 0.7, x); },
         {0.03, 0.47},
         {0.42, 0.88}},
        {"inverse proportion: k / x",
         "“a fixed amount of work\nis shared”",
         "explodes",
         "gets close to 0,\nnever reaches it",
         0.4,
         10,
         0,
         10,
         [](double x) { return shared_work(5, x); },
         {0.17, 0.9},
         {0.52, 0.3}},
        {"power: x²",
         "“everybody with\neverybody”",
         "almost nothing",
         "faster and faster",
         0,
         10,
         0,
         10,
         [](double x) { return power(0.1, 2, x); },
         {0.03, 0.2},
         {0.3, 0.88}},
        {"staircase: ⌈x⌉",
         "“only whole ones”",
         "1, even for a\ntiny piece",
         "climbs in jumps",
         0,
         5,
         0,
         6.2,
         nullptr,
         {0.03, 0.42},
         {0.28, 0.9}},
        {"minimum: min(bx, c)",
         "“the slowest part\ndecides”",
         "a line",
         "flat: another part\nis the limit now",
         0,
         10,
         0,
         10,
         [](double x) { return std::min(1.5 * x, 6.5); },
         {0.05, 0.42},
         {0.45, 0.83}},
        {"saturation: x / (x + k)",
         "“the tenth one\nhardly helps”",
         "almost a line",
         "a ceiling",
         0,
         10,
         0,
         1.25,
         [](double x) { return saturating(1.2, x); },
         {0.2, 0.3},
         {0.62, 0.9}},
        {"blow-up: 1 / (1 − x)",
         "“almost full”",
         "almost nothing\nhappens",
         "explodes at\na wall",
         0,
         0.93,
         0,
         14,
         [](double x) { return blow_up(x); },
         {0.05, 0.24},
         {0.5, 0.75}},
        {"S-curve: sigmoid, tanh",
         "“a soft yes or no”",
         "flat: no",
         "flat: yes",
         -6,
         6,
         -0.25,
         1.25,
         [](double x) { return sigmoid(x); },
         {0.05, 0.3},
         {0.72, 0.93}},
        {"weighted average: a + t(b − a)",
         "“a mix of two”",
         "all a",
         "all b",
         0,
         1,
         0,
         10,
         [](double x) { return mix(2, 8, x); },
         {0.05, 0.36},
         {0.8, 0.92}},
    };
    Figure fig(12, 10.6);
    auto ax = fig.subplots(3, 3);
    for (std::size_t i = 0; i < panels.size(); ++i) {
        const Panel& p = panels[i];
        Axes& a = *ax[i];
        a.set_xlim(p.lo > 0 ? 0 : p.lo, p.hi);
        if (p.title.starts_with("blow-up")) {
            a.axvline(1, color(RED), ls("--"), lw(1.3));
            a.set_xlim(0, 1.03);
        }
        if (p.title.starts_with("saturation")) a.axhline(1, color(RED), ls("--"), lw(1.3));
        if (p.title.starts_with("S-curve")) {
            a.axhline(0, color(RED), ls("--"), lw(1.1));
            a.axhline(1, color(RED), ls("--"), lw(1.1));
        }
        if (p.title.starts_with("weighted")) {
            a.plot({0, 1}, {2, 8}, "o", color(BLUE), ms(8), ls("none"), zorder(3));
            a.set_xlim(-0.04, 1.04);
        }
        if (p.fn) {
            const auto [x, y] = curve(p.lo, p.hi, p.fn);
            a.plot(x, y, color(BLUE), lw(2.8));
        } else {
            a.step(Vec{0, 1, 2, 3, 4, 5}, Vec{1, 2, 3, 4, 5, 5}, where("post"), color(BLUE), lw(2.8));
        }
        a.text(p.left_at.first, p.left_at.second, p.left, axes_coords(), fontsize(10), color(ORANGE), va("center"));
        a.text(p.right_at.first, p.right_at.second, p.right, axes_coords(), fontsize(10), color(GREEN), va("center"));
        a.set_ylim(p.bottom, p.top);
        a.set_xticks({});
        a.set_yticks({});
        a.set_title(p.title, bold(), fontsize(12.5));
        a.set_xlabel(p.sentence, fontsize(10.5));
    }
    save(fig, "gallery");
}

// ---------------------------------------------------------------- 1. what a function is

void fig_function() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 3);
    const auto frame = [](Axes& a, const std::string& title, const std::string& from, const std::string& to) {
        a.set_xlim(0, 10);
        a.set_ylim(-1.5, 9.6);
        a.axis_off();
        a.set_title(title, bold(), fontsize(12));
        a.text(1.6, 8.7, from, ha("center"), fontsize(10.5), color(GREY));
        a.text(8.4, 8.7, to, ha("center"), fontsize(10.5), color(GREY));
    };
    const auto left = [](Axes& a, double y, const std::string& s) {
        a.box(1.6, y, 2.7, 1.2, s, fc(PALE), ec(BLUE), fontsize(11));
    };
    const auto right = [](Axes& a, double y, const std::string& s) {
        a.box(8.4, y, 2.7, 1.2, s, fc(PALE_ORANGE), ec(ORANGE), fontsize(11));
    };
    const auto link = [](Axes& a, double y0, double y1, const std::string& c) {
        a.arrow({3.0, y0}, {7.0, y1}, color(c), lw(1.7), shrink(1));
    };

    Axes& a = *ax[0];
    frame(a, "Many-to-one: k mod 6", "user", "partition");
    const std::vector<int> users = {1, 7, 4, 10};
    for (std::size_t i = 0; i < users.size(); ++i) {
        const double y = 7.4 - 1.75 * static_cast<double>(i);
        left(a, y, f("{}", users[i]));
        link(a, y, users[i] % 6 == 1 ? 6.6 : 3.0, BLUE);
    }
    right(a, 6.6, "1");
    right(a, 3.0, "4");
    a.text(5, -0.6, "can't be undone:\npartition 1 has two users", ha("center"), va("center"), fontsize(10.5),
           color(RED));

    Axes& b = *ax[1];
    frame(b, "One-to-one and onto: a bijection", "token", "id");
    const std::vector<std::string> tokens = {"the", "cat", "sat"};
    const std::vector<int> ids = {5, 2, 9};
    const std::vector<double> at = {4.6, 6.9, 2.3};  // the box of id i on the right
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const double y = 6.9 - 2.3 * static_cast<double>(i);
        left(b, y, tokens[i]);
        right(b, at[i], f("{}", ids[i]));
        b.arrow({3.0, y}, {7.0, at[i]}, color(GREEN), lw(1.7), shrink(1), arrowstyle("<->"));
    }
    b.text(5, -0.6, "can be undone: every arrow\nalso works backwards", ha("center"), va("center"), fontsize(10.5),
           color(GREEN));

    Axes& c = *ax[2];
    frame(c, "Not a function of its input", "call", "result");
    left(c, 4.6, "now()");
    right(c, 6.4, "09:00");
    right(c, 2.8, "09:01");
    link(c, 4.6, 6.4, RED);
    link(c, 4.6, 2.8, RED);
    c.text(5, -0.6, "the same call, two results:\nthe clock is a hidden input", ha("center"), va("center"),
           fontsize(10.5), color(RED));
    save(fig, "function");
}

// ---------------------------------------------------------------- 2. straight lines

void fig_lines() {
    const double server = 20, trips = 5;
    const auto total = [&](double rtt) { return line(server, trips, rtt); };
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.plot({0, 60}, {total(0), total(60)}, color(BLUE), lw(2.6));
    a.plot({10, 30, 30}, {total(10), total(10), total(30)}, color(ORANGE), lw(1.6));
    a.text(20, total(10) - 8, "+20 ms", ha("center"), va("top"), fontsize(10.5), color(ORANGE));
    a.text(31, (total(10) + total(30)) / 2, "+100 ms\nslope 100 / 20 = 5", va("center"), fontsize(10.5), color(ORANGE),
           bold());
    a.plot({0}, {total(0)}, "o", color(GREEN), ms(9), zorder(3), no_clip());
    a.text(3, 14, "intercept 20 ms", va("center"), fontsize(10.5), color(GREEN), bold());
    const double limit = 250, at = (limit - server) / trips;
    a.plot({0, at}, {limit, limit}, color(GREY), ls("--"), lw(1.3));
    a.plot({at, at}, {0, limit}, color(GREY), ls("--"), lw(1.3));
    a.plot({at}, {total(at)}, "o", color(GREY), ms(8), zorder(3));
    a.text(1, limit + 6, "limit: 250 ms", fontsize(10), color(GREY));
    a.text(at + 0.8, 12, f("{:g} ms", at), va("center"), fontsize(10), color(GREY));
    a.set_xlim(0, 60);
    a.set_ylim(0, 340);
    a.set_xlabel("round-trip time x (ms)");
    a.set_ylabel("time until the page is ready y (ms)");
    a.set_title("y = 20 + 5x");
    Axes& b = *ax[1];
    const std::vector<std::tuple<std::string, double, double>> plans = {{BLUE, 20, 5}, {ORANGE, 10, 5}, {GREEN, 20, 4}};
    for (const auto& [c, start, slope] : plans) b.plot({0, 300}, {start, line(start, slope, 300)}, color(c), lw(2.4));
    b.text(287, 1560, f("before: {:,.0f} ms", line(20, 5, 300)), ha("right"), va("bottom"), fontsize(10.5), color(BLUE),
           bold());
    b.annotate(f("server twice as fast: {:,.0f} ms", line(10, 5, 300)), {262, line(10, 5, 262)}, {150, 1330},
               fontsize(10.5), color(ORANGE), bold());
    b.text(300, 830, f("one round trip less:\n{:,.0f} ms", line(20, 4, 300)), ha("right"), va("top"), fontsize(10.5),
           color(GREEN), bold());
    b.set_xlim(0, 305);
    b.set_ylim(0, 1750);
    b.yformat([](double v) { return f("{:,.0f}", v); });
    b.set_xlabel("round-trip time x (ms)");
    b.set_title("Far away, only the slope matters");
    save(fig, "lines");
}

// ---------------------------------------------------------------- 3. inverse proportion

void fig_inverse() {
    const double work = 150e6;
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const auto [x, y] = curve(75, 680, [&](double v) { return shared_work(work, v * 1000); });
    const std::vector<std::tuple<double, std::string, std::string>> rects = {
        {100, PALE, BLUE}, {200, PALE_ORANGE, ORANGE}, {500, PALE_GREEN, GREEN}};
    for (const auto& [w, fill, edge] : rects)
        a.rect(0, 0, w, shared_work(work, w * 1000), fc(fill), ec(edge), lw(1.6), alpha(0.55), zorder(1));
    a.plot(x, y, color(BLUE), lw(2.6), zorder(2));
    for (const auto& [w, fill, edge] : rects) {
        const double h = shared_work(work, w * 1000);
        a.plot({w}, {h}, "o", color(edge), ms(8), zorder(3));
        a.text(w + 10, h + 30, f("{:g},000 × {:,.0f}", w, h), fontsize(10.5), color(edge), bold());
    }
    a.set_xlim(0, 680);
    a.set_ylim(0, 2000);
    a.set_xlabel("connections per server (thousands)");
    a.set_ylabel("servers");
    a.yformat([](double v) { return f("{:,.0f}", v); });
    a.set_title("Every rectangle has the area 150 million");
    Axes& b = *ax[1];
    Vec step, saved;
    std::vector<std::string> names;
    for (int i = 1; i <= 5; ++i) {
        step.push_back(i);
        saved.push_back(shared_work(work, i * 1e5) - shared_work(work, (i + 1) * 1e5));
        names.push_back(f("{}→{}", i * 100, (i + 1) * 100));
        b.text(i, saved.back() + 14, f("{:,.0f}", saved.back()), ha("center"), fontsize(11), bold());
    }
    b.bar(step, saved, 0.7, color(ORANGE));
    b.set_xticks(step, names);
    b.set_ylim(0, 840);
    b.set_xlabel("each step: 100,000 more connections per server");
    b.set_ylabel("servers saved by this step");
    b.set_title("The same step saves less and less");
    save(fig, "inverse");
}

// ---------------------------------------------------------------- 4. squares and the largest term

void fig_powers() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.set_aspect_equal();
    a.axis_off();
    a.set_xlim(-0.4, 9.4);
    a.set_ylim(-1.1, 5.3);
    const auto squares = [&](double x0, int n, double unit, const std::string& note) {
        const double side = n * unit;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) {
                const bool first = i < 4 && j < 4;
                a.rect(x0 + i * unit, j * unit, unit, unit, fc(first ? PALE_ORANGE : PALE), ec(first ? ORANGE : BLUE),
                       lw(0.8));
            }
        a.text(x0 + side / 2, -0.35, note, ha("center"), va("top"), fontsize(11), bold());
    };
    squares(0.4, 4, 0.55, "side 4: 16 cells");
    squares(4.6, 8, 0.55, "side 8: 64 cells = 4 × 16");
    a.arrow({2.95, 1.1}, {4.3, 1.1}, color("black"), lw(1.8));
    a.text(3.6, 1.3, "side × 2", ha("center"), fontsize(10.5));
    a.set_title("Twice the side, four times the area");
    Axes& b = *ax[1];
    Vec n, square, linear, constant, zero;
    for (double v = 1; v <= 1001; v *= 1.04) {
        const double total = v * v + 7 * v + 15;
        n.push_back(v);
        zero.push_back(0);
        constant.push_back(100 * 15 / total);
        linear.push_back(100 * (15 + 7 * v) / total);
        square.push_back(100);
    }
    b.fill_between(n, zero, constant, color(GREEN), alpha(0.45));
    b.fill_between(n, constant, linear, color(ORANGE), alpha(0.45));
    b.fill_between(n, linear, square, color(BLUE), alpha(0.35));
    b.set_xscale("log");
    b.set_xlim(1, 1000);
    b.set_ylim(0, 100);
    b.set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
    b.text(1.15, 25, "15", fontsize(13), bold(), color(GREEN));
    b.text(3.6, 45, "7n", fontsize(13), bold(), color(ORANGE));
    b.text(80, 60, "n²", fontsize(15), bold(), color(BLUE));
    b.set_xlabel("n (each mark is ten times the one before)");
    b.set_ylabel("share of the total (%)");
    b.set_title("n² + 7n + 15: the largest power takes over");
    save(fig, "powers");
}

// ---------------------------------------------------------------- 5. staircases

void fig_staircase() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double tasks = 1000;
    const auto [x, y] = curve(230, 1150, [&](double w) { return tasks / w; });
    a.plot(x, y, color(GREY), ls("--"), lw(1.5));
    a.text(640, 1.3, "1,000 / workers", fontsize(10.5), color(GREY), ha("right"), va("center"));
    const Vec edge = {230, 250, 334, 500, 1000, 1150};  // the first number of workers that needs one wave less
    for (std::size_t i = 0; i + 1 < edge.size(); ++i) {
        const double waves = std::ceil(tasks / edge[i]);
        a.plot({edge[i], edge[i + 1]}, {waves, waves}, color(BLUE), lw(3));
        if (i > 0) a.plot({edge[i]}, {waves}, "o", color(BLUE), ms(6), zorder(3));
    }
    a.annotate("400 workers: 3 minutes", {400, 3}, {520, 3.9}, fontsize(10.5), color(ORANGE), bold());
    a.annotate("499: still 3", {497, 3}, {640, 3.3}, fontsize(10.5), color(ORANGE), bold());
    a.annotate("500: 2", {500, 2}, {560, 2.45}, fontsize(10.5), color(GREEN), bold());
    a.set_xlim(230, 1150);
    a.set_ylim(0, 5.3);
    a.set_xticks({250, 334, 500, 750, 1000}, {"250", "334", "500", "750", "1,000"});
    a.set_xlabel("workers");
    a.set_ylabel("minutes");
    a.set_title("1,000 tasks of one minute each");
    Axes& b = *ax[1];
    for (int k = -2; k <= 3; ++k) {
        // The floor is k from k on, up to but not including k + 1.
        b.plot({k + 0.0, k + 1.0}, {k + 0.0, k + 0.0}, color(ORANGE), lw(2.6));
        b.plot({k + 0.0}, {k + 0.0}, "o", color(ORANGE), ms(7), zorder(3.2));
        b.plot({k + 1.0}, {k + 0.0}, "o", color(ORANGE), mfc("white"), ms(7), mew(1.6), zorder(3.1));
        // The ceiling is k above k - 1, up to and including k.
        b.plot({k - 1.0, k + 0.0}, {k + 0.0, k + 0.0}, color(BLUE), lw(2.6));
        b.plot({k - 1.0}, {k + 0.0}, "o", color(BLUE), mfc("white"), ms(7), mew(1.6), zorder(3.1));
    }
    for (int k = -2; k <= 3; ++k) b.plot({k + 0.0}, {k + 0.0}, "o", color("black"), ms(7), zorder(3.4));
    b.plot({2.5, 2.5}, {-2.6, 3}, color(GREY), ls(":"), lw(1.4));
    b.plot({-1.5, -1.5}, {-2.6, -1}, color(GREY), ls(":"), lw(1.4));
    b.text(-0.55, 2.2, "ceiling ⌈x⌉", fontsize(12), color(BLUE), bold(), ha("center"));
    b.text(1.95, -0.6, "floor ⌊x⌋", fontsize(12), color(ORANGE), bold(), ha("center"));
    b.set_xlim(-2.4, 3.4);
    b.set_ylim(-2.6, 3.6);
    b.set_xticks({-2, -1.5, -1, 0, 1, 2, 2.5, 3}, {"−2", "−1.5", "−1", "0", "1", "2", "2.5", "3"});
    b.set_yticks({-2, -1, 0, 1, 2, 3}, {"−2", "−1", "0", "1", "2", "3"});
    b.set_xlabel("x");
    b.set_title("Whole numbers (black) stay, everything else moves");
    save(fig, "staircase");
}

// ---------------------------------------------------------------- 6. minimum, maximum, clamp

void fig_min_max() {
    Figure fig(13, 4.4);
    auto ax = fig.subplots(1, 3);
    Axes& a = *ax[0];
    const double capacity = 2500;
    const Vec load = {4000, 1000};
    for (int i = 0; i < 2; ++i) {
        const double x = i + 1, served = std::min(load[i], capacity);
        a.rect(x - 0.33, 0, 0.66, served, fc(PALE), ec(BLUE), lw(1.4));
        if (load[i] > capacity)
            a.rect(x - 0.33, capacity, 0.66, load[i] - capacity, fc(PALE_RED), ec(RED), lw(1.4));
        else
            a.rect(x - 0.33, load[i], 0.66, capacity - load[i], fc("white"), ec(GREY), lw(1.2), ls("--"));
    }
    a.axhline(capacity, color("black"), lw(1.5));
    a.text(2, capacity + 70, "each can do 2,500", ha("center"), fontsize(10.5));
    a.text(1, 3250, f("{:,.0f} too\nmany", relu(load[0] - capacity)), ha("center"), va("center"), fontsize(11),
           color(RED), bold());
    a.text(2, 1750, f("{:,.0f} spare:\ncan't help A", relu(capacity - load[1])), ha("center"), va("center"),
           fontsize(10.5), color(GREY));
    a.text(1, 1250, "4,000 arrive", ha("center"), va("center"), fontsize(10.5), color(BLUE));
    a.text(2, 500, "1,000 arrive", ha("center"), va("center"), fontsize(10.5), color(BLUE));
    a.set_xlim(0.45, 2.55);
    a.set_ylim(0, 4400);
    a.set_xticks({1, 2}, {"consumer A", "consumer B"});
    a.yformat([](double v) { return f("{:,.0f}", v); });
    a.set_ylabel("messages per second");
    a.set_title("The backlog grows by 1,500 per second");
    Axes& b = *ax[1];
    const double per_trip = 1.5,
                 cap = 125000.0 / (100 * 2);  // ms per round, and entries per ms that fit through the network card
    const double corner = cap * per_trip;
    b.plot({0, 1400}, {0, 1400 / per_trip}, color(GREY), ls("--"), lw(1.4));
    b.plot({0, 2400}, {cap, cap}, color(GREY), ls("--"), lw(1.4));
    b.plot({0, corner, 2400}, {0, cap, cap}, color(BLUE), lw(3));
    b.plot({corner}, {cap}, "o", color(BLUE), ms(8), zorder(3));
    b.text(560, 235, "waiting for\nround trips\ndecides", fontsize(10.5), color(ORANGE), bold());
    b.text(1690, cap - 40, "the network\ndecides", ha("center"), va("top"), fontsize(10.5), color(GREEN), bold());
    b.set_xlim(0, 2400);
    b.set_ylim(0, 950);
    b.set_xlabel("writes sent together (batch size)");
    b.set_ylabel("writes per ms");
    b.set_title("Minimum: two limits, one corner");
    Axes& c = *ax[2];
    const auto [x1, y1] = curve(-2, 3, relu);
    const auto [x2, y2] = curve(-2, 3, [](double v) { return std::clamp(v, 0.0, 1.0); });
    c.plot(x1, y1, color(BLUE), lw(2.8));
    c.plot(x2, y2, color(ORANGE), lw(2.8), ls("--"));
    c.text(1.55, 2.25, "max(0, x)\nReLU", ha("right"), va("center"), fontsize(11), color(BLUE), bold());
    c.text(2.05, 0.8, "clamp to [0, 1]", ha("center"), va("top"), fontsize(11), color(ORANGE), bold());
    c.set_xlim(-2, 3);
    c.set_ylim(-0.4, 3);
    c.set_xticks({-2, -1, 0, 1, 2, 3}, {"−2", "−1", "0", "1", "2", "3"});
    c.set_xlabel("x");
    c.set_title("Straight pieces with corners");
    save(fig, "min_max");
}

// ---------------------------------------------------------------- 7. saturate or blow up

void fig_saturate() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec hits = {0, 0.5, 0.8, 0.9, 0.95};
    const auto [x, y] = curve(0, 0.957, blow_up);
    a.axvline(1, color(RED), ls("--"), lw(1.6));
    a.plot(x, y, color(BLUE), lw(2.6));
    for (const double h : hits) {
        a.plot({h}, {blow_up(h)}, "o", color(BLUE), ms(8), zorder(3));
        a.text(h - 0.02, blow_up(h) + 0.5, f("{:.0f}%: {:.0f}", h * 100, blow_up(h)), ha(h == 0 ? "left" : "right"),
               fontsize(10.5), bold(), offset(h == 0 ? 8 : 0, h == 0 ? 6 : 0));
    }
    a.text(0.985, 12, "the wall at 100%", ha("right"), va("center"), rotation(90), fontsize(10.5), color(RED));
    a.set_xlim(-0.03, 1.04);
    a.set_ylim(0, 24);
    a.set_xticks({0, 0.2, 0.4, 0.6, 0.8, 1}, {"0%", "20%", "40%", "60%", "80%", "100%"});
    a.set_xlabel("hit ratio x of the cache");
    a.set_ylabel("load without the cache / load with it");
    a.set_title("Blow-up: 1 / (1 − x)");
    Axes& b = *ax[1];
    const double k = 1.2;
    const auto [u, v] = curve(0, 20.5, [&](double t) { return saturating(k, t); });
    b.axhline(1, color(RED), ls("--"), lw(1.6));
    b.text(20.3, 1.03, "the ceiling: 1", ha("right"), fontsize(10.5), color(RED));
    b.plot(u, v, color(BLUE), lw(2.6));
    b.plot({0, 1, 1}, {0, 0, saturating(k, 1)}, color(ORANGE), lw(1.6));
    b.text(1.35, 0.2, f("the first one: +{:.2f}", saturating(k, 1)), va("center"), fontsize(10.5), color(ORANGE),
           bold());
    b.plot({10, 20, 20}, {saturating(k, 10), saturating(k, 10), saturating(k, 20)}, color(ORANGE), lw(1.6));
    b.text(15, saturating(k, 10) - 0.03, f("ten more: +{:.2f}", saturating(k, 20) - saturating(k, 10)), ha("center"),
           va("top"), fontsize(10.5), color(ORANGE), bold());
    b.plot({k}, {0.5}, "o", color(GREEN), ms(9), zorder(3));
    b.text(2.1, 0.49, "half of the ceiling at x = k = 1.2", va("center"), fontsize(10.5), color(GREEN), bold());
    b.set_xlim(0, 20.5);
    b.set_ylim(0, 1.13);
    b.set_xlabel("how often the word occurs on the page, x");
    b.set_ylabel("credit");
    b.set_title("Saturation: x / (x + 1.2)");
    save(fig, "saturate");
}

// ---------------------------------------------------------------- 8a. one bend

/// The alarm of the README: 1 exactly when the two votes differ.
double alarm(double x1, double x2) { return x1 + x2 - 2 * relu(x1 + x2 - 1); }

void votes(Axes& a) {
    for (const double x1 : {0.0, 1.0})
        for (const double x2 : {0.0, 1.0}) {
            const bool on = alarm(x1, x2) > 0.5;
            a.plot({x1}, {x2}, on ? "s" : "o", color(on ? ORANGE : BLUE), ms(13), zorder(4));
            a.text(x1, x2 + 0.13, on ? "alarm" : "quiet", ha("center"), fontsize(10.5), color(on ? ORANGE : BLUE),
                   bold(), zorder(5));
        }
    a.set_xlim(-0.45, 1.5);
    a.set_ylim(-0.45, 1.5);
    a.set_xticks({0, 1}, {"0: no", "1: yes"});
    a.set_yticks({0, 1}, {"0: no", "1: yes"});
    a.set_xlabel("vote of replica 1");
}

void fig_one_bend() {
    Figure fig(13, 4.7);
    auto ax = fig.subplots(1, 3);
    Axes& a = *ax[0];
    a.plot({-0.45, 0.95}, {0.95, -0.45}, color(GREY), lw(1.8), ls("--"));
    a.plot({0.05, 1.5}, {1.5, 0.05}, color(GREY), lw(1.8), ls("--"));
    a.plot({0.5, 0.5}, {-0.45, 1.5}, color(GREY), lw(1.8), ls("--"));
    votes(a);
    a.set_ylabel("vote of replica 2");
    a.set_title("Straight layers: one straight cut");
    Axes& b = *ax[1];
    b.plot({-0.25, 2.25}, {0.5, 0.5}, color(GREY), lw(1.8), ls("--"));
    b.plot({-0.25, 1, 2.25}, {alarm(-0.25, 0), alarm(1, 0), alarm(1.25, 1)}, color(GREEN), lw(2.8));
    b.plot({1}, {1}, "s", color(ORANGE), ms(13), zorder(4));
    b.plot({0, 2}, {0, 0}, "o", color(BLUE), ms(13), zorder(4), ls("none"));
    b.text(1, 0.44, "best straight line:\nalways 0.5", fontsize(10.5), color(GREY), ha("center"), va("top"));
    b.text(2.42, 1.2, "one bend:\ny = s − 2·max(0, s − 1)", fontsize(10.5), color(GREEN), bold(), ha("right"),
           va("center"));
    b.set_xlim(-0.35, 2.45);
    b.set_ylim(-0.35, 1.35);
    b.set_xticks({0, 1, 2});
    b.set_yticks({0, 1});
    b.set_xlabel("yes-votes together: s = x₁ + x₂");
    b.set_ylabel("alarm");
    b.set_title("Up and down again needs a bend");
    Axes& c = *ax[2];
    c.polygon({{-0.45, 0.95}, {-0.45, 1.5}, {0, 1.5}, {1.5, 0}, {1.5, -0.45}, {0.95, -0.45}}, fc(PALE_ORANGE),
              ec("none"), zorder(1));
    c.plot({-0.45, 0.95}, {0.95, -0.45}, color(GREEN), lw(2.4));
    c.plot({0, 1.5}, {1.5, 0}, color(GREEN), lw(2.4));
    votes(c);
    c.set_title("With the bend: a strip between two cuts");
    save(fig, "one_bend");
}

// ---------------------------------------------------------------- 8b. the curves

void fig_s_curves() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    for (const double level : {-1.0, 0.0, 1.0}) a.axhline(level, color(GREY), ls(":"), lw(1.2));
    a.plot({-1.15, 1.15}, {-1.15, 1.15}, color(GREY), ls("--"), lw(1.3));
    const auto [x, s] = curve(-5, 5, functions::sigmoid);
    const auto [u, t] = curve(-5, 5, [](double v) { return std::tanh(v); });
    a.plot(x, s, color(ORANGE), lw(2.8));
    a.plot(u, t, color(BLUE), lw(2.8));
    a.text(-3.2, 0.2, "sigmoid: from 0 to 1", fontsize(11), color(ORANGE), bold(), ha("center"));
    a.text(-3.2, -0.87, "tanh: from −1 to 1", fontsize(11), color(BLUE), bold(), ha("center"));
    a.text(1.2, -0.42, "near 0, tanh is\nalmost y = x", fontsize(10.5), color(GREY), va("center"));
    a.set_xlim(-5, 5);
    a.set_ylim(-1.2, 1.2);
    a.set_yticks({-1, 0, 0.5, 1}, {"−1", "0", "0.5", "1"});
    a.xformat([](double v) { return number(v); });
    a.set_xlabel("x");
    a.set_title("Flat at both ends");
    Axes& b = *ax[1];
    b.axhline(0, color(GREY), ls(":"), lw(1.2));
    const std::vector<std::tuple<double (*)(double), std::string, std::string>> bends = {
        {relu, "black", "-"}, {functions::gelu, GREEN, "-"}, {functions::silu, RED, "--"}};
    for (const auto& [fn, c, style] : bends) {
        const auto [p, q] = curve(-4, 3, fn);
        b.plot(p, q, color(c), lw(2.4), ls(style));
    }
    b.annotate("ReLU: a sharp corner", {-0.03, 0.0}, {-2.2, 1.15}, fontsize(11), bold());
    b.annotate("GELU", {-0.75, functions::gelu(-0.75)}, {-0.55, -0.62}, fontsize(11), color(GREEN), bold());
    b.annotate("SiLU", {-2.2, functions::silu(-2.2)}, {-2.6, -0.62}, fontsize(11), color(RED), bold());
    b.text(1.55, 2.35, "like y = x", fontsize(10.5), color(GREY), ha("right"));
    b.set_xlim(-4, 3);
    b.set_ylim(-0.8, 3);
    b.xformat([](double v) { return number(v); });
    b.yformat([](double v) { return number(v); });
    b.set_xlabel("x");
    b.set_title("Flat at the left end only");
    save(fig, "s_curves");
}

// ---------------------------------------------------------------- 8c. why tanh

void fig_why_tanh() {
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Vec step, free, squashed;
    double h = 0.1, g = 0.1;
    for (int i = 0; i <= 50; ++i) {
        step.push_back(i);
        free.push_back(h);
        squashed.push_back(g);
        h = 1.5 * h;
        g = std::tanh(1.5 * g);
    }
    a.plot(step, free, color(RED), lw(2.6));
    a.plot(step, squashed, color(BLUE), lw(2.6));
    a.set_yscale("log");
    a.set_xlim(0, 50);
    a.set_ylim(0.05, 3e8);
    a.text(27, 2e6, "h ← 1.5 h", ha("right"), fontsize(12), color(RED), bold());
    a.text(49.5, free.back() * 1.6, f("{:.0f} million", free.back() / 1e6), ha("right"), va("bottom"), fontsize(10.5),
           color(RED));
    a.text(27, 2.2, f("h ← tanh(1.5 h): stays at {:.2f}", squashed.back()), ha("center"), fontsize(12), color(BLUE),
           bold());
    a.set_xlabel("how often the same step was applied");
    a.set_ylabel("size of h (log scale)");
    a.set_title("In a loop: tanh keeps the numbers small");
    Axes& b = *ax[1];
    Vec at, change;
    std::vector<std::string> names;
    for (int k = -4; k < 4; ++k) {
        at.push_back(k + 0.5);
        change.push_back(std::tanh(k + 1.0) - std::tanh(k + 0.0));
        names.push_back(number(k) + "→" + number(k + 1));
        b.text(k + 0.5, change.back() + 0.02, f(change.back() < 0.01 ? "{:.3f}" : "{:.2f}", change.back()),
               ha("center"), fontsize(10.5), bold(), color(change.back() < 0.05 ? RED : BLUE));
    }
    b.bar(at, change, 0.8, color(BLUE));
    b.set_xticks(at, names);
    b.set_ylim(0, 0.95);
    b.set_xlabel("one more unit of input");
    b.set_ylabel("change of tanh(x)");
    b.set_title("At the ends it hardly reacts");
    save(fig, "why_tanh");
}

// ---------------------------------------------------------------- 8d. copying a curve with straight pieces

double wave(double x) { return std::sin(2 * std::numbers::pi * x); }

void fig_pieces() {
    Figure fig(13, 4);
    auto ax = fig.subplots(1, 3);
    const auto [x, y] = curve(0, 1, wave);
    int panel = 0;
    for (const int n : {4, 8, 16}) {
        // One ReLU per corner: its weight is the change of the slope there.
        Vec corner, weight;
        double before = 0;
        for (int i = 0; i < n; ++i) {
            const double c = static_cast<double>(i) / n, slope = (wave(c + 1.0 / n) - wave(c)) * n;
            corner.push_back(c);
            weight.push_back(slope - before);
            before = slope;
        }
        const auto network = [&](double v) {
            double s = wave(0);
            for (int i = 0; i < n; ++i) s += weight[i] * relu(v - corner[i]);
            return s;
        };
        double worst = 0;
        for (double v = 0; v <= 1; v += 1e-4) worst = worse(worst, std::abs(network(v) - wave(v)));
        Axes& a = *ax[panel++];
        const auto [u, v] = curve(0, 1, network);
        a.plot(x, y, color(ORANGE), lw(5), alpha(0.45));
        a.plot(u, v, color(BLUE), lw(1.9));
        Vec at, height;
        for (int i = 0; i <= n; ++i) {
            at.push_back(static_cast<double>(i) / n);
            height.push_back(network(at.back()));
        }
        a.plot(at, height, "o", color(BLUE), ms(5), ls("none"), zorder(3));
        a.set_xlim(-0.02, 1.02);
        a.set_ylim(-1.2, 1.2);
        a.set_xticks({0, 0.5, 1});
        a.set_yticks({-1, 0, 1}, {"−1", "0", "1"});
        a.set_xlabel("x");
        a.set_title(f("{} ReLUs: at most {} away", n, f(worst < 0.1 ? "{:.3f}" : "{:.2f}", worst)));
    }
    ax[0]->text(0.56, 0.75, "the curve\nto copy", color(ORANGE), fontsize(10.5), bold(), va("center"));
    save(fig, "pieces");
}

// ---------------------------------------------------------------- 9. weighted averages

void fig_weighted() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.25, 1}});
    Axes& a = *ax[0];
    const double clean = 0.240, copied = 0.667, n1 = 192, n2 = 24, t = n2 / (n1 + n2), m = mix(clean, copied, t);
    a.set_xlim(0.17, 0.75);
    a.set_ylim(-1.35, 1.9);
    a.set_yticks({});
    a.plot({0.185, 0.72}, {0, 0}, color("black"), lw(4));
    const double side = 0.0062;  // width of a square that stands for one question, in score units
    const auto weight = [&](double x, double n, const std::string& c, const std::string& edge,
                            const std::string& note) {
        const double w = side * std::sqrt(n), h = 0.095 * std::sqrt(n);  // the area is proportional to n
        a.rect(x - w / 2, 0.05, w, h, fc(c), ec(edge), lw(1.6));
        a.text(x, 0.05 + h + 0.08, note, ha("center"), va("bottom"), fontsize(10.5), color(edge), bold());
    };
    weight(clean, n1, PALE, BLUE, "192 questions: 24.0%");
    weight(copied, n2, PALE_ORANGE, ORANGE, "24 questions: 66.7%");
    a.polygon({{m, -0.05}, {m - 0.018, -0.45}, {m + 0.018, -0.45}}, fc(GREEN), ec(GREEN), zorder(3));
    a.text(m, -0.55, f("{:.1f}%", 100 * m), ha("center"), va("top"), fontsize(12), color(GREEN), bold());
    a.arrow({clean, -0.2}, {m - 0.008, -0.2}, color(BLUE), arrowstyle("<->"), lw(1.4), shrink(0));
    a.arrow({m + 0.008, -0.2}, {copied, -0.2}, color(ORANGE), arrowstyle("<->"), lw(1.4), shrink(0));
    a.text((m + copied) / 2, -0.3,
           f("{:.0f} times as far away, 1/{:.0f} of the weight", (copied - m) / (m - clean), n1 / n2), ha("center"),
           va("top"), fontsize(10.5), color(ORANGE));
    a.spines("left", false);
    a.set_xticks({0.2, 0.3, 0.4, 0.5, 0.6, 0.7}, {"20%", "30%", "40%", "50%", "60%", "70%"});
    a.set_xlabel("score");
    a.set_title("The average is where a seesaw is in balance");
    Axes& b = *ax[1];
    const Vec x = {0, 10, 20, 30, 40}, y = {2, 3, 5, 9, 10};
    b.plot(x, y, color(BLUE), lw(1.8));
    b.plot(x, y, "o", color(BLUE), ms(8), zorder(3), ls("none"), no_clip());
    const double at = 14, value = mix(3, 5, (at - 10) / 10);
    b.plot({at, at}, {0, value}, color(ORANGE), ls("--"), lw(1.5));
    b.plot({0, at}, {value, value}, color(ORANGE), ls("--"), lw(1.5));
    b.plot({at}, {value}, "o", color(ORANGE), ms(9), zorder(4));
    b.text(15.2, value - 0.15, f("4/10 of the way from 3 to 5: {:g}", value), fontsize(10.5), color(ORANGE), bold(),
           va("top"));
    b.annotate("known points", {29.2, 9.0}, {8, 9.3}, fontsize(10.5), color(BLUE), bold());
    b.set_xlim(0, 42);
    b.set_ylim(0, 11);
    b.set_xticks({0, 10, 14, 20, 30, 40});
    b.set_yticks({0, 2, value, 6, 8, 10}, {"0", "2", f("{:g}", value), "6", "8", "10"});
    b.set_xlabel("x");
    b.set_title("Reading between two entries of a table");
    save(fig, "weighted");
}

}  // namespace

int main() {
    fig_gallery();
    fig_function();
    fig_lines();
    fig_inverse();
    fig_powers();
    fig_staircase();
    fig_min_max();
    fig_saturate();
    fig_one_bend();
    fig_s_curves();
    fig_why_tanh();
    fig_pieces();
    fig_weighted();
    print("13 figures saved to functions/images/");
}
