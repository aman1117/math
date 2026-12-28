/// Draw the pictures used in signals/README.md (saved to signals/images/). Every number in them is computed here.
///
///     ./run signals/make_figures
#include <cmath>

#include "common/plot.hpp"
#include "common/random.hpp"
#include "signals/picture.hpp"
#include "signals/signals.hpp"
#include "signals/traffic.hpp"

using namespace lab;
using namespace lab::plot;
using namespace signals;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  LINE = "#cccccc";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  PALE_GREY = "#efefef";

void save(Figure& fig, const std::string& name) { fig.save("signals/images/" + name + ".svg"); }

/// "−6" with a real minus sign, "+6" if a plus is wanted.
std::string signed_number(double x, bool plus = false) {
    return (x < 0 ? "−" : plus && x > 0 ? "+" : "") + f("{:g}", std::abs(x));
}

/// 0, 1, 2, ..., n - 1, each moved by `from`.
List places(std::size_t n, double from = 0) {
    List v;
    for (std::size_t i = 0; i < n; ++i) v.push_back(from + static_cast<double>(i));
    return v;
}

template <class F>
void curve_of(Axes& a, double from, double to, F fn, const std::string& c, double width = 2.2,
              const std::string& dash = "-") {
    List t, y;
    for (int i = 0; i <= 400; ++i) {
        t.push_back(from + (to - from) * i / 400);
        y.push_back(fn(t.back()));
    }
    a.plot(t, y, color(c), lw(width), ls(dash));
}

/// The end of an arrow of this length at this angle (radians, counter-clockwise from the right).
Point tip(double length, double angle, Point from = {0, 0}) {
    return {from.first + length * std::cos(angle), from.second + length * std::sin(angle)};
}

const List PIXELS = {2, 2, 2, 8, 8, 8, 2}, EDGE = {-1, 0, 1}, SMOOTH = {1 / 3.0, 1 / 3.0, 1 / 3.0};

// ---------------------------------------------------------------- 1. a filter slides over seven pixels

void fig_sliding() {
    Figure fig(12.5, 4.9);
    fig.grid(2, 2, {.width_ratios = {2.05, 1}});
    Axes& a = fig.cell(0, 0, 2, 1);
    a.axis_off();
    a.set_xlim(-0.1, 14.3);
    a.set_ylim(-6.75, 1.75);
    const auto cell = [&](double x, double y, const std::string& text, const std::string& face, const std::string& edge,
                          const std::string& ink) {
        a.rect(x + 0.04, y, 0.92, 0.82, fc(face), ec(edge), lw(1.2));
        a.text(x + 0.5, y + 0.41, text, ha("center"), va("center"), fontsize(12.5), color(ink), bold());
    };
    for (std::size_t i = 0; i < PIXELS.size(); ++i) {
        const double x = static_cast<double>(i);
        a.plot({x + 0.5, x + 0.5}, {0.1, -6.3}, color("#dddddd"), lw(1), ls(":"), zorder(0.5));
        cell(x, 0.2, f("{:g}", PIXELS[i]), PIXELS[i] > 5 ? "#e3e8f0" : "#4c5666", "#4c5666",
             PIXELS[i] > 5 ? "#222222" : "white");
    }
    a.text(3.5, 1.35, "seven pixels, dark (2) or bright (8)", ha("center"), va("center"), fontsize(11));
    a.text(9.4, 0.61, "multiply in pairs, add", ha("center"), va("center"), fontsize(11));
    a.text(13.2, 0.61, "result", ha("center"), va("center"), fontsize(11), bold());
    const List y = slide(PIXELS, EDGE);
    for (std::size_t i = 0; i < y.size(); ++i) {
        const double row = -1.05 - 1.2 * static_cast<double>(i);
        std::string sum;
        for (std::size_t u = 0; u < 3; ++u) {
            cell(static_cast<double>(i + u), row, signed_number(EDGE[u]), PALE_ORANGE, ORANGE, "#222222");
            const double part = EDGE[u] * PIXELS[i + u];
            sum += u == 0 ? signed_number(part) : (part < 0 ? " − " : " + ") + f("{:g}", std::abs(part));
        }
        a.text(9.4, row + 0.41, sum + "  =", ha("center"), va("center"), fontsize(12.5));
        cell(12.7, row, signed_number(y[i]),
             y[i] > 0   ? PALE_GREEN
             : y[i] < 0 ? PALE_RED
                        : PALE_GREY,
             y[i] > 0   ? GREEN
             : y[i] < 0 ? RED
                        : GREY,
             "#222222");
    }
    a.set_title("The same three numbers at every place");

    Axes& b = fig.cell(0, 1);
    b.bar(places(7), PIXELS, 0.9, color("#c9d0db"));
    b.plot(places(5, 1), slide(PIXELS, SMOOTH), "o-", color(BLUE), lw(2.2), ms(6));
    b.text(1.1, 5.9, "smoothed", fontsize(10.5), color(BLUE), bold(), ha("center"));
    b.set_ylim(0, 9.5);
    b.set_xticks(places(7));
    b.set_ylabel("brightness");
    b.set_title("⅓, ⅓, ⅓: the average of three", fontsize(12));
    Axes& c = fig.cell(1, 1);
    std::vector<std::string> ink;
    for (const double v : y) ink.push_back(v > 0 ? GREEN : RED);
    c.bar(places(5, 1), y, 0.7, colors(ink));
    c.axhline(0, color(GREY), lw(1));
    c.text(2.5, 6.9, "brighter", ha("center"), fontsize(10.5), color(GREEN), bold());
    c.text(4.45, -5.4, "darker", ha("right"), fontsize(10.5), color(RED), bold());
    c.set_xlim(-0.75, 6.75);
    c.set_ylim(-8, 9.5);
    c.set_xticks(places(7));
    c.set_xlabel("place in the middle of the filter");
    c.set_title("−1, 0, 1: where does it change?", fontsize(12));
    save(fig, "sliding");
}

// ---------------------------------------------------------------- 2. how far a stack of filters sees

struct Row {
    std::size_t n;            // results in this row
    double first, apart;      // where they stand
    std::size_t width, step;  // which results of the row below they read
    std::string name;
};

void stack_of_layers(Axes& a, const std::vector<Row>& rows, const std::vector<std::string>& gains) {
    a.axis_off();
    const auto at = [&](std::size_t r, std::size_t i) {
        return Point{rows[r].first + rows[r].apart * static_cast<double>(i), 1.35 * static_cast<double>(r)};
    };
    for (std::size_t r = 1; r < rows.size(); ++r)
        for (std::size_t i = 0; i < rows[r].n; ++i)
            for (std::size_t u = 0; u < rows[r].width; ++u) {
                const Point p = at(r, i), q = at(r - 1, i * rows[r].step + u);
                a.plot({p.first, q.first}, {p.second, q.second}, color(r + 1 == rows.size() ? ORANGE : "#b9c2cf"),
                       lw(r + 1 == rows.size() ? 2.2 : 1.3), zorder(1));
            }
    for (std::size_t r = 0; r < rows.size(); ++r) {
        for (std::size_t i = 0; i < rows[r].n; ++i) {
            const Point p = at(r, i);
            a.plot({p.first}, {p.second}, "o",
                   color(r + 1 == rows.size() ? ORANGE
                         : r == 0             ? BLUE
                                              : "#8fa3bd"),
                   ms(15), zorder(2));
        }
        a.text(-0.75, 1.35 * static_cast<double>(r), rows[r].name, ha("right"), va("center"), fontsize(11));
        if (r > 0)
            a.text(rows[0].first + rows[0].apart * static_cast<double>(rows[0].n - 1) + 0.75,
                   1.35 * static_cast<double>(r) - 0.67, gains[r - 1], ha("left"), va("center"), fontsize(11),
                   color(ORANGE), bold());
    }
}

void fig_receptive_field() {
    Figure fig(13, 4.6);
    auto ax = fig.subplots(1, 2);
    stack_of_layers(*ax[0],
                    {{7, 0, 1, 0, 0, "inputs"},
                     {5, 1, 1, 3, 1, "filter of 3"},
                     {3, 2, 1, 3, 1, "filter of 3"},
                     {1, 3, 1, 3, 1, "filter of 3"}},
                    {"+ 2", "+ 2", "+ 2"});
    const List paths = combine(combine({1, 1, 1}, {1, 1, 1}), {1, 1, 1});
    for (std::size_t i = 0; i < paths.size(); ++i)
        ax[0]->text(static_cast<double>(i), -0.72, f("{:g}", paths[i]), ha("center"), va("center"), fontsize(12),
                    bold(), color(BLUE));
    ax[0]->text(-0.75, -0.72, "ways to the top", ha("right"), va("center"), fontsize(11), color(BLUE));
    ax[0]->set_xlim(-3.6, 7.8);
    ax[0]->set_ylim(-1.1, 4.5);
    ax[0]->set_title(f("One result sees 1 + 2 + 2 + 2 = {} inputs", receptive_field({{3, 1}, {3, 1}, {3, 1}})));
    stack_of_layers(*ax[1],
                    {{8, 0, 1, 0, 0, "inputs"},
                     {6, 1, 1, 3, 1, "filter of 3"},
                     {3, 1.5, 2, 2, 2, "pooling of 2"},
                     {1, 3.5, 1, 3, 1, "filter of 3"}},
                    {"+ 2", "+ 1", "+ 2 · 2"});
    ax[1]->set_xlim(-3.6, 9.6);
    ax[1]->set_ylim(-1.1, 4.5);
    ax[1]->text(3.5, -0.72, "after the step of 2, neighbours are 2 inputs apart", ha("center"), va("center"),
                fontsize(11));
    ax[1]->set_title(f("A step of 2 widens the view: 1 + 2 + 1 + 4 = {}", receptive_field({{3, 1}, {2, 2}, {3, 1}})));
    save(fig, "receptive_field");
}

// ---------------------------------------------------------------- 3. the input moves, the output moves

void fig_shift() {
    const List before = {0, 0, 5, 0, 0, 0, 0}, after = shifted(before, 2), own = {0, 1, 2, 1, 0, 0, 0}, w = {1, 2, 1};
    Figure fig(12, 5.4);
    auto ax = fig.subplots(2, 2);
    for (int k = 0; k < 2; ++k) {
        const List& x = k ? after : before;
        Axes& a = *ax[static_cast<std::size_t>(k)];
        a.bar(places(7), x, 0.8, color(BLUE), alpha(0.85));
        a.step(List{-0.5, 0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5},
               List{own[0], own[0], own[1], own[2], own[3], own[4], own[5], own[6]}, color(ORANGE), lw(2.6));
        const double answer = std::inner_product(x.begin(), x.end(), own.begin(), 0.0);
        a.text(k ? 0.05 : 3.0, k ? 3.3 : 4.0, f("own weights: {:g} · 5 = {:g}", own[k ? 4 : 2], answer), fontsize(12),
               color(ORANGE), bold());
        if (k == 0) a.text(3.65, 1.05, "one weight for each place", fontsize(10.5), color(ORANGE));
        a.set_ylim(0, 6);
        a.set_xticks(places(7));
        a.set_title(k ? "The bright pixel moves to place 4" : "A bright pixel at place 2");
        if (k == 0) a.set_ylabel("input");
        Axes& b = *ax[static_cast<std::size_t>(k + 2)];
        const List y = slide(x, w);
        b.bar(places(5), y, 0.8, color(GREEN), alpha(0.85));
        b.text(k ? 0.05 : 3.0, 8.6, f("largest result: {:g}", largest(y)), fontsize(12), color(GREEN), bold());
        b.set_xlim(-0.75, 6.75);
        b.set_ylim(0, 12);
        b.set_xticks(places(5));
        b.set_xlabel("place");
        if (k == 0) b.set_ylabel("filter 1, 2, 1");
    }
    save(fig, "shift");
}

// ---------------------------------------------------------------- 4. blocks of a file

void fig_blocks() {
    const std::string text = "bcadefghijkl", longer = "x" + text;
    Figure fig(12, 4);
    Axes& a = fig.axes();
    a.axis_off();
    a.set_xlim(-5.2, 19.6);
    a.set_ylim(-4.35, 2.4);
    const auto draw = [&](double y, const std::vector<std::string>& blocks, const std::vector<std::string>& known,
                          bool first) {
        double x = 0;
        int kept = 0;
        for (const std::string& b : blocks) {
            const bool old = std::find(known.begin(), known.end(), b) != known.end();
            kept += old;
            const double wide = 0.78 * static_cast<double>(b.size()) + 0.2;
            a.rect(x, y - 0.42, wide, 0.84,
                   fc(first ? PALE_GREY
                      : old ? PALE_GREEN
                            : PALE_RED),
                   ec(first ? GREY
                      : old ? GREEN
                            : RED),
                   lw(1.6));
            for (std::size_t i = 0; i < b.size(); ++i)
                a.text(x + 0.1 + 0.78 * (static_cast<double>(i) + 0.5), y, std::string(1, b[i]), ha("center"),
                       va("center"), fontsize(13), mono(), b[i] == 'x' ? color(RED) : color("#222222"));
            x += wide + 0.35;
        }
        a.text(-0.4, y, first ? "before" : "after", ha("right"), va("center"), fontsize(11.5));
        if (!first)
            a.text(13.3, y, f("{} of {} old blocks are still there", kept, known.size()), ha("left"), va("center"),
                   fontsize(11.5), color(kept ? GREEN : RED), bold());
    };
    const auto rule = [&](double y, const std::string& name) {
        a.text(-5.1, y, name, ha("left"), va("center"), fontsize(12), bold());
    };
    rule(1.95, "cut after every 4 letters");
    draw(1.05, fixed_blocks(text, 4), {}, true);
    draw(0, fixed_blocks(longer, 4), fixed_blocks(text, 4), false);
    rule(-1.45, "cut after every vowel");
    draw(-2.35, cut_after_vowels(text), {}, true);
    draw(-3.4, cut_after_vowels(longer), cut_after_vowels(text), false);
    save(fig, "blocks");
}

// ---------------------------------------------------------------- 5. two regions with the same rhythm

void fig_regions() {
    Figure fig(13, 4.6);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.2, 1}});
    const Wave A{600, 400, 24, 0}, B{600, 400, 24, 8};
    Axes& a = *ax[0];
    a.plot({0, 50.5}, {600, 600}, color(GREY), ls("--"), lw(1.2));
    curve_of(a, 0, 48, [&](double t) { return A.at(t); }, BLUE, 2.6);
    curve_of(a, 0, 48, [&](double t) { return B.at(t); }, ORANGE, 2.2);
    a.arrow({24, 1065}, {48, 1065}, color(BLUE), arrowstyle("<->"), lw(1.6), shrink(0));
    a.text(36, 1125, "period 24 hours", ha("center"), va("center"), fontsize(10.5), color(BLUE));
    a.plot({24, 24}, {110, 990}, color(LINE), ls(":"), lw(1.2));
    a.plot({32, 32}, {110, 990}, color(LINE), ls(":"), lw(1.2));
    a.arrow({24, 125}, {32, 125}, color(ORANGE), arrowstyle("<->"), lw(1.6), shrink(0));
    a.text(28, 60, "8 hours later", ha("center"), va("center"), fontsize(10.5), color(ORANGE));
    a.text(12, 125, "region A", ha("center"), va("center"), fontsize(11), color(BLUE), bold());
    a.text(20, 125, "region B", ha("center"), va("center"), fontsize(11), color(ORANGE), bold());
    a.arrow({49.5, 600}, {49.5, 1000}, color(BLUE), arrowstyle("<->"), lw(1.6), shrink(0));
    a.text(50.6, 800, "amplitude\n400", ha("left"), va("center"), fontsize(10.5), color(BLUE));
    a.text(51.2, 600, "mean\n600", ha("left"), va("center"), fontsize(10.5), color(GREY));
    a.set_xlim(0, 57.5);
    a.set_ylim(0, 1200);
    a.set_xticks({0, 6, 12, 18, 24, 30, 36, 42, 48});
    a.set_xlabel("hours after a peak of region A");
    a.set_ylabel("requests per second");
    a.set_title("One wave has four numbers");
    Axes& b = *ax[1];
    const std::vector<std::tuple<double, std::string, std::string, double>> cases = {
        {0, RED, "same time:\n400 to 2,000", 1990},
        {8, ORANGE, "8 hours apart:\n800 to 1,600", 1475},
        {12, GREEN, "12 hours apart:\nalways 1,200", 1135}};
    for (const auto& [later, c, name, y] : cases) {
        const Wave other{600, 400, 24, later};
        curve_of(b, 0, 48, [&](double t) { return A.at(t) + other.at(t); }, c, 2.4);
        b.text(48.8, y, name, ha("left"), va("center"), fontsize(10.5), color(c), bold());
    }
    b.set_xlim(0, 48);
    b.set_ylim(0, 2200);
    b.set_xticks({0, 6, 12, 18, 24, 30, 36, 42, 48});
    b.set_xlabel("hours after a peak of region A");
    b.set_title("Both regions together");
    save(fig, "regions");
}

// ---------------------------------------------------------------- 6. waves are shadows of turning arrows

void fig_arrows() {
    Figure fig(12.5, 4.5);
    auto ax = fig.subplots(1, 3);
    const double later = TURN / 6;  // the second wave is a sixth of a turn behind
    Axes& a = *ax[0];
    a.set_aspect_equal();
    a.axis_off();
    a.set_xlim(-1.5, 2.3);
    a.set_ylim(-0.75, 2.45);
    a.plot({-1.4, 2.2}, {0, 0}, color(GREY), lw(1));
    for (const bool now : {false, true}) {
        const double angle = now ? TURN * 0.13 : TURN * 0.315;
        const Point one = tip(1, angle), two = tip(1, angle - later, one);
        const auto shade = [&](const std::string& strong, const std::string& weak) { return now ? strong : weak; };
        a.arrow({0, 0}, one, color(shade(BLUE, "#a9c3ea")), lw(2.6), shrink(0));
        a.arrow(one, two, color(shade(ORANGE, "#f0c79d")), lw(2.6), shrink(0));
        a.arrow({0, 0}, two, color(shade(GREEN, "#a9d0ab")), lw(2.6), shrink(0));
        a.plot({two.first, two.first}, {0, two.second}, color(shade(GREEN, "#a9d0ab")), ls(":"), lw(1.6));
        a.plot({0, two.first}, {-0.06, -0.06}, color(shade(GREEN, "#a9d0ab")), lw(4));
        if (now)
            a.text(two.first + 0.08, two.second + 0.12, "now", fontsize(11), bold(), ha("center"));
        else
            a.text(two.first - 0.1, two.second + 0.12, "a little later", fontsize(11), color(GREY), ha("center"));
    }
    a.text(0.55, -0.32, "shadow = value of the wave", ha("center"), va("center"), fontsize(10.5), color(GREEN));
    a.set_title("The figure turns in one piece", fontsize(12.5));

    Axes& b = *ax[1];
    b.set_aspect_equal();
    b.axis_off();
    b.set_xlim(-0.75, 3.05);
    b.set_ylim(-1.6, 1.6);
    const double half = TURN / 12 * 1.35;
    const Point up = tip(1.4, half), down = tip(1.4, -half);
    b.plot({up.first, 2 * up.first, down.first}, {up.second, 0, down.second}, color(LINE), lw(1.6), ls("--"));
    b.arrow({0, 0}, {2 * up.first, 0}, color(GREEN), lw(2.8), shrink(0));
    b.arrow({0, 0}, up, color(BLUE), lw(2.6), shrink(0));
    b.arrow({0, 0}, down, color(ORANGE), lw(2.6), shrink(0));
    b.plot({up.first, up.first}, {up.second, 0}, color(GREY), ls(":"), lw(1.5));
    List px, py;
    for (int i = 0; i <= 20; ++i) {
        px.push_back(0.45 * std::cos(half * i / 20));
        py.push_back(0.45 * std::sin(half * i / 20));
    }
    b.plot(px, py, color("black"), lw(1.3));
    b.text(0.62, 0.2, "δ/2", fontsize(12), ha("center"), va("center"));
    b.text(up.first / 2 - 0.16, up.second / 2 + 0.16, "a", fontsize(13.5), color(BLUE), bold(), ha("center"),
           va("center"));
    b.text(down.first / 2 - 0.16, down.second / 2 - 0.16, "a", fontsize(13.5), color(ORANGE), bold(), ha("center"),
           va("center"));
    b.arrow({0, -1.18}, {up.first, -1.18}, color("black"), arrowstyle("<->"), lw(1.2), shrink(0));
    b.text(up.first / 2, -1.4, "a cos(δ/2)", ha("center"), va("center"), fontsize(11));
    b.arrow({up.first, -1.18}, {2 * up.first, -1.18}, color("black"), arrowstyle("<->"), lw(1.2), shrink(0));
    b.text(1.5 * up.first, -1.4, "a cos(δ/2)", ha("center"), va("center"), fontsize(11));
    b.set_title("The sum points into the middle", fontsize(12.5));

    Axes& c = *ax[2];
    c.set_aspect_equal();
    c.axis_off();
    c.set_xlim(-1.9, 1.9);
    c.set_ylim(-1.55, 1.65);
    const std::vector<std::string> ink = {BLUE, ORANGE, "#6a3fb5"};
    for (int k = 0; k < 3; ++k) {
        const double angle = TURN / 4 + TURN * k / 3;
        c.arrow({0, 0}, tip(1.05, angle), color(ink[static_cast<std::size_t>(k)]), lw(2.8), shrink(0));
        c.arrow(tip(1.22, angle + 0.35), tip(1.22, angle + TURN / 3 - 0.35), color(GREY), lw(1.4), curve(0.28),
                shrink(0));
    }
    c.text(0, -1.42, "turn by one step: the same picture", ha("center"), va("center"), fontsize(10.5), color(GREY));
    c.set_title("Evenly around the clock: the sum is 0", fontsize(12.5));
    save(fig, "arrows");
}

// ---------------------------------------------------------------- 7. three wavelengths over the positions of a text

void fig_wavelengths() {
    Figure fig(12, 5);
    auto ax = fig.subplots(3, 1);
    const std::vector<std::tuple<double, std::string, std::string>> speeds = {
        {1, "1 radian per position", "10 and 11 differ, 10 and 73 look alike"},
        {0.1, "0.1 radians per position", "63 positions per turn: 10 and 73 look alike"},
        {0.01, "0.01 radians per position", "10 and 11 look alike, 73 differs"}};
    const List marked = {10, 11, 73};
    for (std::size_t k = 0; k < speeds.size(); ++k) {
        const auto& [speed, name, note] = speeds[k];
        Axes& a = *ax[k];
        const double w = speed;
        curve_of(a, 0, 120, [w](double m) { return std::cos(w * m); }, "#9fb6d9", 1.8);
        for (const double m : marked) a.plot({m, m}, {-1.25, 1.25}, color(LINE), ls(":"), lw(1.1), zorder(0.5));
        a.plot(marked, List{std::cos(w * 10), std::cos(w * 11), std::cos(w * 73)}, "o", color(ORANGE), ms(8),
               zorder(3));
        a.text(121.5, 0.35, name, ha("left"), va("center"), fontsize(11), bold());
        a.text(121.5, -0.4, note, ha("left"), va("center"), fontsize(10.5), color(ORANGE));
        a.set_xlim(0, 120);
        a.set_ylim(-1.3, 1.3);
        a.set_yticks({-1, 0, 1});
        a.set_xticks({0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120});
        if (k == 2) a.set_xlabel("position in the text");
        if (k == 1) a.set_ylabel("cosine");
    }
    save(fig, "wavelengths");
}

// ---------------------------------------------------------------- 8. four numbers are a sum of four patterns

void fig_recipe() {
    const List x = {3, 3, 11, 7};
    const Recipe r = recipe(x);
    Figure fig(13, 3.7);
    auto ax = fig.subplots(1, 5);
    const std::vector<std::string> title = {"flat", "a slow wave", "a quarter later", "the fastest wave"};
    const std::vector<double> amount = {r.a[0], r.a[1], r.b[1], r.a[2]};
    const std::vector<double (*)(double)> pattern = {
        [](double) { return 1.0; }, [](double t) { return std::cos(TURN * t / 4); },
        [](double t) { return std::sin(TURN * t / 4); }, [](double t) { return std::cos(TURN * t / 2); }};
    for (std::size_t k = 0; k < 5; ++k) {
        Axes& a = *ax[k];
        List h;
        std::vector<std::string> ink;
        for (std::size_t t = 0; t < 4; ++t) {
            h.push_back(k < 4 ? round_to(amount[k] * pattern[k](static_cast<double>(t)), 9) : x[t]);
            ink.push_back(k == 4 ? GREEN : h.back() < 0 ? ORANGE : BLUE);
        }
        if (k < 4) curve_of(a, -0.4, 3.4, [&](double t) { return amount[k] * pattern[k](t); }, "#c3c9d3", 1.6);
        a.bar(places(4), h, 0.62, colors(ink));
        for (std::size_t t = 0; t < 4; ++t)
            a.text(static_cast<double>(t), h[t] + (h[t] < 0 ? -0.5 : 0.35), signed_number(h[t]), ha("center"),
                   va(h[t] < 0 ? "top" : "bottom"), fontsize(11), bold());
        a.axhline(0, color(GREY), lw(1));
        a.set_ylim(-6, 13);
        a.set_xlim(-0.6, 3.6);
        a.set_xticks({});
        a.set_yticks({});
        a.spines("left bottom", false);
        a.set_title(k < 4 ? title[k] : "= the four pixels", fontsize(12.5));
        a.text(1.5, 10.9, k < 4 ? signed_number(round_to(amount[k], 9)) + " times" : "", ha("center"), fontsize(12),
               color(GREY), bold());
        if (k < 3) a.text(3.95, 3, "+", ha("center"), va("center"), fontsize(18), no_clip());
    }
    save(fig, "recipe");
}

// ---------------------------------------------------------------- 9. a picture and its fingerprint

void fig_fingerprint() {
    const ArrD picture = draw_picture(landscape, 128), again = saved_roughly(resized(picture, 80), 12),
               other = draw_picture(street, 128);
    const auto f0 = fingerprint(picture), f1 = fingerprint(again), f2 = fingerprint(other);
    add_cmap("bits", {"#ffffff", "#7f93b2", "#f3a6a6", "#c62828"}, true);
    // 0 and 1 as in the first picture; the red pair marks bits that differ from it.
    const auto grid_of = [&](const std::vector<bool>& bits) {
        ArrD g({16, 16});
        for (i64 i = 0; i < 256; ++i) {
            const auto b = static_cast<std::size_t>(i);
            g[i] = (bits[b] ? 1 : 0) + (bits[b] != f0[b] ? 2 : 0);
        }
        return g;
    };
    Figure fig(10, 6);
    auto ax = fig.subplots(2, 3);
    const std::vector<const ArrD*> shown = {&picture, &again, &other};
    const std::vector<std::string> names = {"the picture, 128 × 128", "uploaded again, 80 × 80, rough",
                                            "another picture"};
    const std::vector<std::vector<bool>> prints = {f0, f1, f2};
    for (std::size_t k = 0; k < 3; ++k) {
        const ArrD greys =
            shown[k]->map([](double v) { return 10 * std::round(v / 10); });  // fewer greys make a much smaller file
        ax[k]->imshow(greys, cmap("gray"), vmin(0), vmax(255));
        ax[k + 3]->imshow(grid_of(prints[k]), cmap("bits"), vmin(0), vmax(3));
        for (Axes* a : {ax[k], ax[k + 3]}) {
            a->set_xticks({});
            a->set_yticks({});
        }
        ax[k]->set_title(names[k], fontsize(11.5));
        ax[k + 3]->set_xlabel(k ? f("{} of 256 bits differ (red)", different_bits(f0, prints[k])) : "its 256 bits",
                              fontsize(11.5));
    }
    save(fig, "fingerprint");
}

// ---------------------------------------------------------------- 10. the rhythm of noisy traffic

void fig_rhythm() {
    const List load = noisy_traffic(28, 150, 1);
    const Recipe r = recipe(load);
    auto keep = r.strongest();
    keep.resize(3);
    keep.push_back(0);
    const List clean = r.only(keep).rebuild();
    Figure fig(13, 4.3);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.25, 1}});
    Axes& a = *ax[0];
    List day;
    for (std::size_t t = 0; t < 24 * 14; ++t) day.push_back(static_cast<double>(t) / 24);
    a.plot(day, List(load.begin(), load.begin() + 24 * 14), color("#b9bfc9"), lw(1.1), label("measured"));
    a.plot(day, List(clean.begin(), clean.begin() + 24 * 14), color(ORANGE), lw(2.4),
           label("mean + the 3 highest waves"));
    a.set_xlim(0, 14);
    a.set_ylim(0, 2100);
    a.set_xticks({0, 2, 4, 6, 8, 10, 12, 14});
    a.set_xlabel("day (day 0 is a Monday)");
    a.set_ylabel("requests per second");
    a.legend(loc("upper right"), ncol(2));
    a.set_title("Two of the four weeks");
    Axes& b = *ax[1];
    List turns, height;
    for (std::size_t k = 1; k <= 70; ++k) {
        turns.push_back(static_cast<double>(k));
        height.push_back(r.height(k));
    }
    std::vector<std::string> ink;
    for (std::size_t k = 1; k <= 70; ++k)
        ink.push_back(std::find(keep.begin(), keep.end(), k) != keep.end() ? ORANGE : "#b9bfc9");
    b.bar(turns, height, 0.8, colors(ink));
    b.text(30, r.height(28) - 4, "28 turns in 28 days:\none day", ha("left"), va("top"), fontsize(11), color(ORANGE),
           bold());
    b.text(5.6, r.height(4) + 6, "4 turns: one week\n8 turns: half a week", ha("left"), va("center"), fontsize(10),
           color(ORANGE), bold());
    b.text(50, 45, "noise: a little of every wave", ha("center"), fontsize(11), color(GREY));
    b.set_xlim(0, 71);
    b.set_ylim(0, 370);
    b.set_xlabel("turns in four weeks");
    b.set_ylabel("height of the wave");
    b.set_title("How much of each wave is in it");
    save(fig, "rhythm");
}

// ---------------------------------------------------------------- 11. a loop with a delay

void fig_delay() {
    Figure fig(13, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1, 1.55}});
    Axes& a = *ax[0];
    a.axis_off();
    a.set_xlim(-0.2, 10.2);
    a.set_ylim(-0.4, 7.4);
    const auto part = [&](double x, double y, double w, const std::string& s, const std::string& face,
                          const std::string& edge) {
        a.box(x, y, w, 1.35, s, fc(face), ec(edge), lw(1.6), fontsize(11.5), rounding(0.25));
    };
    part(5, 6.2, 5.4, "autoscaler: compare\nwith the target 100", PALE, BLUE);
    part(8, 3.1, 3.7, "servers\n(start slowly)", PALE_ORANGE, ORANGE);
    part(5, 0.3, 5.4, "dashboard:\n1 minute old", PALE_RED, RED);
    a.arrow({7.4, 5.45}, {8.0, 3.85}, color("black"), lw(1.8), shrink(0));
    a.arrow({8.0, 2.35}, {7.2, 1.05}, color("black"), lw(1.8), shrink(0));
    a.arrow({2.8, 1.05}, {2.8, 5.45}, color("black"), lw(1.8), shrink(0));
    a.text(8.15, 4.85, "order", fontsize(11), ha("left"), va("center"));
    a.text(2.5, 3.2, "an old\nnumber", fontsize(11), ha("right"), va("center"), color(RED), bold());
    a.set_title("The loop");
    Axes& b = *ax[1];
    b.axhline(100, color(GREY), ls("--"), lw(1.3));
    const std::vector<std::tuple<double, std::string, std::string>> gains = {
        {1, RED, "correct everything: never settles"},
        {0.5, ORANGE, "correct half: overshoots, then settles"},
        {0.25, GREEN, "correct a quarter: calm"}};
    for (const auto& [g, c, name] : gains)
        b.plot(places(19), delayed_loop(50, 100, g, 1, 18), "o-", color(c), lw(2.2), ms(5), label(name));
    b.set_xlim(-0.3, 18.3);
    b.set_ylim(40, 192);
    b.set_xticks({0, 2, 4, 6, 8, 10, 12, 14, 16, 18});
    b.set_xlabel("minute");
    b.set_ylabel("servers");
    b.text(18.5, 100, "target", ha("left"), va("center"), fontsize(10.5), color(GREY));
    b.legend(loc("upper right"));
    b.set_title("The same delay, three gains");
    save(fig, "delay");
}

// ---------------------------------------------------------------- 12. one limit or two

void fig_hysteresis() {
    Generator rng(5);
    List x, t;
    for (int i = 0; i <= 240; ++i) {
        const double s = i / 240.0;
        t.push_back(30 * s);
        x.push_back(860 + 330 * std::sin(s * 3.05) - 130 * s + rng.normal(0, 14));
    }
    Figure fig(12.5, 5);
    fig.grid(2, 1, {.height_ratios = {2.6, 1}});
    Axes& a = fig.cell(0, 0);
    a.axhspan(800, 1000, fc("#fff3e0"), ec("none"), zorder(0.2));
    a.axhline(1000, color(RED), lw(1.5), ls("--"));
    a.axhline(800, color(BLUE), lw(1.5), ls("--"));
    a.plot(t, x, color("#444444"), lw(1.5));
    a.text(30.3, 1000, "on at 1,000", ha("left"), va("center"), fontsize(11), color(RED), bold());
    a.text(30.3, 800, "off at 800", ha("left"), va("center"), fontsize(11), color(BLUE), bold());
    a.set_xlim(0, 30);
    a.set_ylim(680, 1160);
    a.set_ylabel("followers (thousands)");
    a.set_xticks({});
    a.set_title("A number that crosses a limit again and again");
    Axes& b = fig.cell(1, 0);
    const auto strip = [&](double y, double up, double down, const std::string& name) {
        TwoLimits s{up, down};
        double from = 0;
        bool on = false;
        const auto fill = [&](double to) { b.rect(from, y, to - from, 0.72, fc(on ? ORANGE : PALE_GREY), ec("none")); };
        for (std::size_t i = 0; i < x.size(); ++i)
            if (s.see(x[i]) != on) {
                fill(t[i]);
                from = t[i];
                on = !on;
            }
        fill(30);
        const int n = flips(x, up, down);
        b.text(30.3, y + 0.36, f("{}: {} {}", name, n, n == 1 ? "switch" : "switches"), ha("left"), va("center"),
               fontsize(11), bold());
    };
    strip(1, 1000, 1000, "one limit");
    strip(0, 1000, 800, "two limits");
    b.set_xlim(0, 30);
    b.set_ylim(-0.1, 1.85);
    b.set_yticks({});
    b.set_xticks({0, 5, 10, 15, 20, 25, 30});
    b.set_xlabel("day");
    b.spines("left", false);
    save(fig, "hysteresis");
}

// ---------------------------------------------------------------- 13. two senders share a line

void fig_share() {
    const auto h = share_a_line({80, 20}, 100, 10, 0.5, 24);
    List one, two;
    for (const List& r : h) {
        one.push_back(r[0]);
        two.push_back(r[1]);
    }
    Figure fig(13, 4.8);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.35, 1}});
    Axes& a = *ax[0];
    a.plot(places(h.size()), one, "o-", color(BLUE), lw(2), ms(4.5));
    a.plot(places(h.size()), two, "o-", color(ORANGE), lw(2), ms(4.5));
    a.text(1.35, 90, "sender 1", fontsize(11.5), color(BLUE), bold());
    a.text(0.15, 4, "sender 2", fontsize(11.5), color(ORANGE), bold());
    a.text(20, 70, "now both have almost\nthe same share", ha("center"), va("center"), fontsize(11), color(GREY));
    a.set_ylim(0, 100);
    a.set_xlim(-0.4, 24.4);
    a.set_xlabel("step");
    a.set_ylabel("speed");
    a.set_title("Add 10 each; above 100 in total, halve");
    Axes& b = *ax[1];
    b.set_aspect_equal();
    b.plot({0, 100}, {100, 0}, color(RED), lw(1.6), ls("--"));
    b.plot({0, 100}, {0, 100}, color(GREEN), lw(1.6), ls("--"));
    b.plot(one, two, color("#8d99ad"), lw(1.4));
    b.plot(one, two, "o", color("#444f61"), ms(4.5));
    b.plot({one[0]}, {two[0]}, "o", color(BLUE), ms(9), zorder(4));
    b.text(77, 13, "start", fontsize(11), color(BLUE), bold(), ha("right"), va("center"));
    b.text(5, 101, "the line is full", fontsize(11), color(RED), bold(), ha("left"), va("center"));
    b.text(69, 78, "fair: both equal", fontsize(11), color(GREEN), bold(), ha("right"), va("center"));
    b.set_xlim(0, 105);
    b.set_ylim(0, 105);
    b.set_xlabel("speed of sender 1");
    b.set_ylabel("speed of sender 2");
    b.set_title("Every cut halves the distance to the fair line");
    save(fig, "share");
}

}  // namespace

int main() {
    fig_sliding();
    fig_receptive_field();
    fig_shift();
    fig_blocks();
    fig_regions();
    fig_arrows();
    fig_wavelengths();
    fig_recipe();
    fig_fingerprint();
    fig_rhythm();
    fig_delay();
    fig_hysteresis();
    fig_share();
    print("13 figures saved to signals/images/");
}
