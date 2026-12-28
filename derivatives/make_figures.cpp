/// Draw the pictures used in derivatives/README.md (saved to derivatives/images/). Every number in
/// them is computed here.
///
///     ./run derivatives/make_figures
#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include "common/plot.hpp"
#include "common/text.hpp"
#include "derivatives/slopes.hpp"

using namespace lab;
using namespace lab::plot;
using derivatives::Checkpoint;
using derivatives::curve;
using derivatives::Fn;
using derivatives::TinyNet;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1";

void save(Figure& fig, const std::string& name) { fig.save("derivatives/images/" + name + ".svg"); }

/// n + 1 points from lo to hi.
Vec points(double lo, double hi, int n) {
    Vec x;
    for (int i = 0; i <= n; ++i) x.push_back(lo + (hi - lo) * i / n);
    return x;
}
/// The same, evenly spaced on a log axis.
Vec log_points(double lo, double hi, int n) {
    Vec x;
    for (int i = 0; i <= n; ++i) x.push_back(lo * std::pow(hi / lo, static_cast<double>(i) / n));
    return x;
}
Vec at_each(const Vec& x, const Fn& fn) {
    Vec y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}
/// "−4" with a real minus sign.
std::string number(double x, const std::string& spec = "{:g}") { return replace_all(f(spec, x), "-", "−"); }

/// The straight line through (x, y) with this slope, drawn from x − left to x + right.
void slope_line(Axes& a, double x, double y, double slope, double left, double right, const std::string& c,
                double width = 2, const std::string& style = "-") {
    a.plot({x - left, x + right}, {y - slope * left, y + slope * right}, color(c), lw(width), ls(style), zorder(2.4));
}
void dot(Axes& a, double x, double y, const std::string& c, double size = 8) {
    a.plot({x}, {y}, "o", color(c), ms(size), zorder(3));
}
/// A hole in a curve: the place where the formula has no value.
void hole(Axes& a, double x, double y, const std::string& c, double size = 10) {
    a.plot({x}, {y}, "o", color(c), mfc("white"), mec(c), mew(2), ms(size), zorder(3.5));
}

// ---------------------------------------------------------------- 1. three kinds of limits

void fig_limits() {
    Figure fig(13, 4.5);
    auto ax = fig.subplots(1, 3);

    Axes& a = *ax[0];
    const Fn tries = [](double p) { return (1 - p * p * p) / (1 - p); };
    a.rect(0.4, 2.7, 0.7, 0.6, fc(PALE_GREEN), ec("none"), zorder(0.5));
    a.rect(0.9, 1.4, 0.1, 1.9, fc(PALE), ec("none"), zorder(0.6), alpha(0.8));
    const Vec p = points(0.4, 0.997, 200);
    a.plot(p, at_each(p, tries), color(BLUE), lw(2.4));
    dot(a, 0.9, tries(0.9), BLUE);
    hole(a, 1, 3, BLUE);
    a.text(0.42, 3.05, "your tolerance: 3 ± 0.3", fontsize(10), color(GREEN));
    a.text(0.885, 1.62, "p closer than 0.1\nis good enough", ha("right"), va("center"), fontsize(10), color(BLUE));
    a.arrow({0.888, 1.62}, {0.945, 1.75}, color(BLUE), lw(1.2), shrink(0));
    a.annotate("0/0 here: a hole, but\nonly 3 can fill it", {1, 3}, {0.74, 3.56}, fontsize(10.5));
    a.set_xlim(0.4, 1.1);
    a.set_ylim(1.4, 3.8);
    a.set_xlabel("p: probability that a try fails");
    a.set_ylabel("average number of tries (at most 3)");
    a.set_title("Towards a point: p → 1");

    Axes& b = *ax[1];
    const Fn speed = [](double mb) { return mb / (0.001 + mb / 100); };  // 1 ms per request, 100 MB/s on the wire
    const double from = 1.9;
    b.rect(0.01, 95, 1000, 10, fc(PALE_GREEN), ec("none"), zorder(0.5));
    b.rect(from, 0, 1000, 95, fc(PALE), ec("none"), zorder(0.4), alpha(0.8));
    const Vec mb = log_points(0.01, 1000, 200);
    b.plot(mb, at_each(mb, speed), color(BLUE), lw(2.4));
    b.axhline(100, color(GREEN), ls("--"), lw(1.5));
    for (const double v : {0.1, 1.0, 10.0}) {
        dot(b, v, speed(v), BLUE);
        b.text(v * 1.35, speed(v) - 6.5, f("{:.{}f}", speed(v), v < 0.5 ? 0 : 1), fontsize(10));
    }
    b.text(0.013, 109, "your tolerance: 100 ± 5", fontsize(10), color(GREEN), va("center"));
    b.text(3, 30, "from 1.9 MB on:\ninside, for ever", fontsize(10), color(BLUE));
    b.set_xscale("log");
    b.set_xlim(0.01, 1000);
    b.set_ylim(0, 116);
    b.set_xticks({0.01, 0.1, 1, 10, 100, 1000}, {"0.01", "0.1", "1", "10", "100", "1,000"});
    b.set_xlabel("size of one request (MB)");
    b.set_ylabel("throughput (MB/s)");
    b.set_title("Towards infinity: size → ∞");

    Axes& c = *ax[2];
    const Fn missed = [](double n) { return std::pow(1 - 1 / n, n); };
    Vec n;
    for (const double v : {2, 3, 4, 5, 7, 10, 15, 20, 30, 50, 100, 200, 500, 1000}) n.push_back(v);
    c.axhline(1 / std::numbers::e, color(GREEN), ls("--"), lw(1.5));
    c.plot(n, at_each(n, missed), "o-", color(BLUE), lw(1.6), ms(6));
    for (const double v : {2.0, 10.0, 100.0}) c.text(v * 1.2, missed(v) - 0.013, f("{:.3g}", missed(v)), fontsize(10));
    c.text(2, 0.378, "1/e = 0.368", fontsize(10.5), color(GREEN), bold());
    c.set_xscale("log");
    c.set_ylim(0.2, 0.42);
    c.set_yticks({0.2, 0.25, 0.3, 0.35, 0.4});
    c.set_xticks({2, 10, 100, 1000}, {"2", "10", "100", "1,000"});
    c.set_xlabel("n: servers that each ping one other server");
    c.set_ylabel("chance that nobody pings the dead one");
    c.set_title("Two forces: (1 − 1/n) to the power n");
    save(fig, "limits");
}

// ---------------------------------------------------------------- 2. nudge one weight

void fig_nudge() {
    const TinyNet net;
    const Fn loss = [&](double w) { return net.loss(w); };
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2, {{1.15, 1}});

    Axes& a = *ax[0];
    const Vec w = points(1.9, 6.6, 200);
    a.plot(w, at_each(w, loss), color(BLUE), lw(2.6));
    const double at = 3, value = loss(at);
    const std::vector<std::pair<double, std::string>> steps = {{2.0, "#e9b27c"}, {1.0, ORANGE}};
    for (const auto& [h, c] : steps) {
        const double s = derivatives::one_sided(loss, at, h);
        slope_line(a, at, value, s, 0.55, h == 1 ? 1.56 : h + 0.12, c, 1.8);
        dot(a, at + h, loss(at + h), c, 7);
    }
    slope_line(a, at, value, net.slope(at), 0.75, 1.0, RED, 2.6);
    dot(a, at, value, "black", 9);
    a.text(3.12, 17.2, "now: w = 3, loss 16", fontsize(11), bold());
    a.text(4.22, 7.9, "h = 2: slope −8", fontsize(10.5), color("#b9741f"));
    a.text(4.64, -3.0, "h = 1: slope −12", fontsize(10.5), color(ORANGE));
    a.text(3.78, 0.6, "h → 0:\nslope −16", fontsize(11), color(RED), bold(), ha("right"));
    a.set_xlim(1.9, 6.6);
    a.set_ylim(-4, 30);
    a.set_xlabel("weight w");
    a.set_ylabel("loss (2w − 10)²");
    a.set_title("Lines through the point and a second point");

    Axes& b = *ax[1];
    const Fn quotient = [&](double h) { return derivatives::one_sided(loss, at, h); };
    b.plot({-1.1, 1.1}, {quotient(-1.1), quotient(1.1)}, color(ORANGE), lw(2));
    for (const double h : {-1.0, -0.5, -0.1, 0.1, 0.5, 1.0}) dot(b, h, quotient(h), ORANGE, 7);
    b.axhline(-16, color(GREY), ls(":"), lw(1.3));
    hole(b, 0, -16, RED, 11);
    b.text(0.92, quotient(1) + 0.1, "h = 1: −12", ha("right"), fontsize(10.5), color("#a5570a"));
    b.text(0.14, -16.6, "h = 0.1: −15.6", fontsize(10.5), color("#a5570a"));
    b.text(-0.2, -15.75, "h = −0.1: −16.4", ha("right"), fontsize(10.5), color("#a5570a"));
    b.annotate("h = 0 gives 0/0, a hole.\nOnly −16 can fill it.", {0, -16}, {-0.3, -13.1}, fontsize(10.5), color(RED));
    b.set_xlim(-1.15, 1.15);
    b.set_ylim(-20.8, -11.2);
    b.set_xticks({-1, -0.5, 0, 0.5, 1});
    b.yformat([](double v) { return number(v); });
    b.set_xlabel("h: how far you move the weight");
    b.set_ylabel("change of the loss / h");
    b.set_title("The quotient settles at one number");
    save(fig, "nudge");
}

// ---------------------------------------------------------------- 3. what a slope looks like under a microscope

void fig_zoom() {
    Figure fig(12.5, 6.2);
    auto ax = fig.subplots(2, 3);
    const Fn smooth = [](double x) { return std::sin(1.3 * x) + 0.15 * x * x; };
    const Fn relu = curve("relu").value;
    const double at = 0.6, slope = derivatives::two_sided(smooth, at, 1e-5);
    const std::vector<double> half = {3, 0.3, 0.03};
    for (int row = 0; row < 2; ++row)
        for (int k = 0; k < 3; ++k) {
            Axes& a = *ax[static_cast<std::size_t>(3 * row + k)];
            const Fn& fn = row == 0 ? smooth : relu;
            const double x0 = row == 0 ? at : 0, r = half[static_cast<std::size_t>(k)];
            if (k < 2) {
                const double q = r / 10;
                a.rect(x0 - q, fn(x0) - q, 2 * q, 2 * q, fc(PALE_ORANGE), ec(ORANGE), lw(1.3), zorder(1));
            }
            if (row == 0) slope_line(a, x0, fn(x0), slope, r, r, ORANGE, 1.4, "--");
            const Vec x = points(x0 - r, x0 + r, 300);
            a.plot(x, at_each(x, fn), color(BLUE), lw(2.4), zorder(2.2));
            dot(a, x0, fn(x0), "black", 7);
            a.set_xlim(x0 - r, x0 + r);
            a.set_ylim(fn(x0) - r, fn(x0) + r);
            a.set_xticks({x0 - r / 2, x0, x0 + r / 2}, {number(x0 - r / 2), number(x0), number(x0 + r / 2)});
            a.set_yticks({});
            const std::vector<std::string> top = {"a smooth curve", "10 times closer",
                                                  f("100 times closer: a line, slope {:.2f}", slope)},
                                           bottom = {"ReLU: max(0, x)", "10 times closer",
                                                     "100 times closer: still a corner"};
            a.set_title((row == 0 ? top : bottom)[static_cast<std::size_t>(k)], fontsize(12));
            if (row == 1) {
                a.text(-0.55 * r, 0.14 * r, "slope 0", ha("center"), fontsize(10.5), color(GREY));
                a.text(0.42 * r, 0.62 * r, "slope 1", ha("center"), fontsize(10.5), color(GREY));
            }
        }
    save(fig, "zoom");
}

// ---------------------------------------------------------------- 4. measuring a slope with two calls

void fig_finite_difference() {
    const Fn cube = curve("cube").value;
    Figure fig(13, 5);
    auto ax = fig.subplots(1, 2, {{1, 1.35}});

    Axes& a = *ax[0];
    const double h = 0.5;
    const Vec x = points(0.3, 1.62, 100);
    a.plot(x, at_each(x, cube), color(BLUE), lw(2.4));
    slope_line(a, 1, 1, 3, 0.36, 0.62, RED, 2.2, "--");
    slope_line(a, 1, 1, derivatives::one_sided(cube, 1, h), 0, h, ORANGE, 2.2);
    a.plot({1 - h, 1 + h}, {cube(1 - h), cube(1 + h)}, color(GREEN), lw(2.2));
    for (const double v : {1 - h, 1.0, 1 + h}) dot(a, v, cube(v), v == 1 ? "black" : BLUE, 8);
    a.text(0.36, 3.65, f("one side: slope {:.2f}", derivatives::one_sided(cube, 1, h)), fontsize(11), color(ORANGE),
           bold());
    a.text(0.36, 3.33, f("both sides: slope {:.2f}", derivatives::two_sided(cube, 1, h)), fontsize(11), color(GREEN),
           bold());
    a.text(0.36, 3.01, "the truth: slope 3 (dashed)", fontsize(11), color(RED), bold());
    a.set_xticks({0.5, 1, 1.5}, {"1 − h", "1", "1 + h"});
    a.set_xlim(0.3, 1.68);
    a.set_ylim(-0.25, 4);
    a.set_ylabel("w³");
    a.set_xlabel("weight w (h = 0.5)");
    a.set_title("Three lines with almost the same direction");

    Axes& b = *ax[1];
    Vec step, one, two;
    for (int k = 0; k <= 16 * 12; ++k) {
        const double e = -16 + k / 12.0;
        step.push_back(std::pow(10, e));
        one.push_back(std::max(std::abs(derivatives::one_sided(cube, 1, step.back()) - 3), 1e-13));
        two.push_back(std::max(std::abs(derivatives::two_sided(cube, 1, step.back()) - 3), 1e-13));
    }
    b.rect(1e-16, 1e-13, std::pow(10, -5.4) - 1e-16, 1e3, fc(PALE_ORANGE), ec("none"), alpha(0.55), zorder(0.3));
    b.rect(std::pow(10, -5.4), 1e-13, 1, 1e3, fc(PALE), ec("none"), alpha(0.6), zorder(0.3));
    b.plot(step, one, color(ORANGE), lw(1.7), label("one side"));
    b.plot(step, two, color(GREEN), lw(1.7), label("both sides"));
    b.axvline(1e-5, color(GREY), ls("--"), lw(1.4));
    dot(b, 0.1, 0.31, ORANGE, 7);
    dot(b, 0.1, 0.01, GREEN, 7);
    b.text(0.075, 0.85, "0.31", ha("right"), fontsize(10.5), color(ORANGE), bold());
    b.text(0.16, 0.0032, "0.01", fontsize(10.5), color(GREEN), bold());
    b.text(3e-16, 3e-9, "too small:\nrounding, about 10⁻¹⁶ / h", fontsize(11), color("#a5570a"), bold(), va("center"));
    b.text(4e-4, 3e-12, "too large:\nthe curve bends", fontsize(11), color(BLUE), bold(), va("center"));
    b.text(6e-6, 80, "10⁻⁵: the usual step in the ml repo", ha("right"), va("center"), fontsize(10.5),
           color("#444444"));
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_xlim(1e-16, 1);
    b.set_ylim(1e-13, 1e3);
    Vec ticks;
    std::vector<std::string> names;
    for (const auto& [e, s] : std::vector<std::pair<int, std::string>>{
             {-15, "10⁻¹⁵"}, {-12, "10⁻¹²"}, {-9, "10⁻⁹"}, {-6, "10⁻⁶"}, {-3, "10⁻³"}, {0, "1"}}) {
        ticks.push_back(std::pow(10, e));
        names.push_back(s);
    }
    b.set_xticks(ticks, names);
    b.set_yticks({1e-12, 1e-9, 1e-6, 1e-3, 1}, {"10⁻¹²", "10⁻⁹", "10⁻⁶", "10⁻³", "1"});
    b.set_xlabel("step h");
    b.set_ylabel("error of the measured slope");
    b.set_title("Two errors: the step can be too large and too small");
    b.legend(loc("lower left"));
    save(fig, "finite_difference");
}

// ---------------------------------------------------------------- 5. the rules as areas

/// A point of a box seen from above and in front: x goes to the lower left, y to the lower right.
Point iso(double x, double y, double z) { return {(y - x) * std::cos(std::numbers::pi / 6), z - (x + y) * 0.5}; }

/// A box with its three visible sides.
void iso_box(Axes& a, double x, double y, double z, double dx, double dy, double dz, const std::string& top,
             const std::string& left, const std::string& right, const std::string& edge) {
    const double X = x + dx, Y = y + dy, Z = z + dz;
    a.polygon({iso(X, y, z), iso(X, Y, z), iso(X, Y, Z), iso(X, y, Z)}, fc(left), ec(edge), lw(1.2));
    a.polygon({iso(x, Y, z), iso(X, Y, z), iso(X, Y, Z), iso(x, Y, Z)}, fc(right), ec(edge), lw(1.2));
    a.polygon({iso(x, y, Z), iso(X, y, Z), iso(X, Y, Z), iso(x, Y, Z)}, fc(top), ec(edge), lw(1.2));
}

void fig_rules() {
    Figure fig(13, 4.7);
    auto ax = fig.subplots(1, 3);
    for (Axes* a : ax) {
        a->axis_off();
        a->set_aspect_equal();
    }

    Axes& a = *ax[0];  // a growing square
    const double x = 3, h = 0.55;
    a.rect(0, 0, x, x, fc(PALE), ec(BLUE), lw(1.4));
    a.rect(x, 0, h, x, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
    a.rect(0, x, x, h, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
    a.rect(x, x, h, h, fc(PALE_RED), ec(RED), lw(1.4));
    a.text(x / 2, x / 2, "x²", ha("center"), va("center"), fontsize(17), color(BLUE), bold());
    a.text(x + h / 2, x / 2, "x·h", ha("center"), va("center"), fontsize(12), color("#a5570a"), bold());
    a.text(x / 2, x + h / 2, "x·h", ha("center"), va("center"), fontsize(12), color("#a5570a"), bold());
    a.annotate("corner h²", {x + h * 0.6, x + h * 0.6}, {x + 0.9, x + 1.0}, fontsize(11), color(RED));
    a.text(x / 2, -0.12, "x", ha("center"), va("top"), fontsize(12));
    a.text(x + h / 2, -0.12, "h", ha("center"), va("top"), fontsize(12));
    a.text(x / 2 + 0.3, -0.75, "grows by 2·x·h + h²", ha("center"), va("top"), fontsize(12), bold());
    a.set_xlim(-0.6, 4.9);
    a.set_ylim(-1.3, 4.4);
    a.set_title("x²: two strips, so the slope is 2x");

    Axes& b = *ax[1];  // a growing cube, its three new slabs pulled away
    const double s = 2, t = 0.32, gap = 0.42;
    iso_box(b, 0, 0, 0, s, s, s, "#eaf2fd", "#c4d9f6", "#aecbf2", BLUE);
    iso_box(b, 0, 0, s + gap, s, s, t, "#fdeedd", "#f9cf9f", "#f5bd80", ORANGE);
    iso_box(b, s + gap, 0, 0, t, s, s, "#fdeedd", "#f9cf9f", "#f5bd80", ORANGE);
    iso_box(b, 0, s + gap, 0, s, t, s, "#fdeedd", "#f9cf9f", "#f5bd80", ORANGE);
    const auto label = [&](const Point& p, const std::string& text, double size, const std::string& c) {
        b.text(p.first, p.second, text, ha("center"), va("center"), fontsize(size), color(c), bold());
    };
    label(iso(s / 2, s / 2, s + gap + t), "x²·h", 12, "#a5570a");
    label(iso(s + gap + t, s / 2, s / 2), "x²·h", 12, "#a5570a");
    label(iso(s / 2, s + gap + t, s / 2), "x²·h", 12, "#a5570a");
    b.text(0, -3.35, "grows by 3·x²·h + small edges", ha("center"), va("top"), fontsize(12), bold());
    b.set_xlim(-3.3, 3.3);
    b.set_ylim(-3.85, 2.99);
    b.set_title("x³: three slabs, so the slope is 3x²");

    Axes& c = *ax[2];  // a rectangle whose sides both grow
    const double u = 4, v = 3, du = 0.45, dv = 0.62;
    c.rect(0, 0, u, v, fc(PALE), ec(BLUE), lw(1.4));
    c.rect(u, 0, du, v, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
    c.rect(0, v, u, dv, fc(PALE_GREEN), ec(GREEN), lw(1.4));
    c.rect(u, v, du, dv, fc(PALE_RED), ec(RED), lw(1.4));
    c.text(u / 2, v / 2, "u·v = 4·3", ha("center"), va("center"), fontsize(14), color(BLUE), bold());
    c.text(u + du + 0.12, v / 2, "0.1·3\n= 0.3", va("center"), fontsize(11), color("#a5570a"), bold());
    c.text(u / 2, v + dv / 2, "4·0.2 = 0.8", ha("center"), va("center"), fontsize(11), color(GREEN), bold());
    c.annotate("0.1·0.2\n= 0.02", {u + du * 0.6, v + dv * 0.6}, {u + 1.15, v + 1.1}, fontsize(10.5), color(RED));
    c.text(u / 2, -0.12, "u = 4", ha("center"), va("top"), fontsize(12));
    c.text(u + du / 2, -0.12, "+0.1", ha("center"), va("top"), fontsize(10.5));
    c.text(-0.12, v / 2, "v = 3", ha("right"), va("center"), fontsize(12));
    c.text(-0.12, v + dv / 2, "+0.2", ha("right"), va("center"), fontsize(10.5));
    c.text(u / 2 + 0.2, -0.75, "grows by 0.3 + 0.8 + a corner of 0.02", ha("center"), va("top"), fontsize(12), bold());
    c.set_xlim(-1, 5.7);
    c.set_ylim(-1.75, 5.19);
    c.set_title("u·v: one strip for each side");
    save(fig, "rules");
}

// ---------------------------------------------------------------- 6. a chain of steps

void fig_chain() {
    const TinyNet net;
    const double w = 3, nudge = 0.01, yhat = net.predict(w), e = yhat - net.y, L = net.loss(w);
    const double e2 = net.predict(w + nudge) - net.y, L2 = net.loss(w + nudge);
    Figure fig(13, 5);
    Axes& a = fig.axes();
    a.axis_off();
    a.set_xlim(-0.2, 13.2);
    a.set_ylim(-0.4, 5);
    const std::vector<double> at = {2.2, 5.4, 8.6, 11.8};
    const std::vector<std::string> value = {number(w, "w = {:g}"), number(yhat, "prediction = {:g}"),
                                            number(e, "error = {:g}"), number(L, "loss = {:g}")};
    const std::vector<std::string> moved = {"+0.01", f("+{:.2f}", net.predict(w + nudge) - yhat), f("+{:.2f}", e2 - e),
                                            number(L2 - L, "{:.2f}")};
    const std::vector<std::string> back = {number(net.slope(w)), number(2 * e), number(2 * e), "1"};
    const std::vector<std::string> step = {"times 2", "minus 10", "squared"}, local = {"2", "1", number(2 * e)};
    a.text(0.95, 3.6, "values", ha("right"), va("center"), fontsize(11), bold());
    a.text(0.95, 2.2, "nudge\nforwards", ha("right"), va("center"), fontsize(11), color(BLUE), bold());
    a.text(0.95, 0.6, "slope of\nthe loss,\nbackwards", ha("right"), va("center"), fontsize(11), color(RED), bold());
    for (std::size_t i = 0; i < 4; ++i) {
        a.box(at[i], 3.6, 1.9, 0.8, value[i], fc("#f4f4f4"), ec("#555555"), fontsize(12), bold());
        a.box(at[i], 2.2, 1.3, 0.62, moved[i], fc(PALE), ec(BLUE), fontsize(12), color(BLUE), bold());
        a.box(at[i], 0.6, 1.3, 0.62, back[i], fc(PALE_RED), ec(RED), fontsize(12), color(RED), bold());
    }
    for (std::size_t i = 0; i < 3; ++i) {
        const double l = at[i], r = at[i + 1], m = (l + r) / 2;
        a.arrow({l + 0.95, 3.6}, {r - 0.95, 3.6}, color("#555555"), lw(1.8));
        a.text(m, 4.12, step[i], ha("center"), fontsize(11), color("#333333"));
        a.arrow({l + 0.68, 2.2}, {r - 0.68, 2.2}, color(BLUE), lw(1.8));
        a.arrow({r - 0.68, 0.6}, {l + 0.68, 0.6}, color(RED), lw(1.8));
        a.box(m, 1.4, 0.95, 0.52, "× " + (local[i][0] == '2' || local[i][0] == '1' ? local[i] : "(" + local[i] + ")"),
              fc(PALE_ORANGE), ec(ORANGE), fontsize(12), color("#a5570a"), bold());
        a.plot({m, m}, {1.68, 2.13}, color(ORANGE), lw(1.2), ls(":"));
        a.plot({m, m}, {1.12, 0.67}, color(ORANGE), lw(1.2), ls(":"));
    }
    a.text(at[0], 1.4, "local slopes:", ha("center"), va("center"), fontsize(11), color("#a5570a"), bold());
    a.text(7, 4.75, "Both directions use the same three local slopes", ha("center"), fontsize(13), bold());
    save(fig, "chain");
}

// ---------------------------------------------------------------- 7. e^x and ln x

void fig_exp_log() {
    Figure fig(12.5, 4.9);
    auto ax = fig.subplots(1, 2);

    Axes& a = *ax[0];
    const Vec x = points(-2.4, 1.75, 200);
    a.plot(x, at_each(x, curve("exp").value), color(BLUE), lw(2.6));
    for (const double p : {-1.2, 0.4, 1.6}) {
        const double y = std::exp(p);
        a.polygon({{p - 1, 0}, {p, 0}, {p, y}}, fc(PALE_ORANGE), ec("none"), alpha(0.75), zorder(1));
        a.plot({p - 1, p + 0.12}, {0, 1.12 * y}, color(ORANGE), lw(2));
        a.plot({p, p}, {0, y}, color(GREEN), lw(2.4));
        dot(a, p, y, "black", 7);
        if (y < 1)
            a.text(p + 0.07, y / 2, f("{:.2f}", y), va("center"), fontsize(10.5), color(GREEN), bold());
        else
            a.text(p - 0.06, 0.28 * y, f("{:.2f}", y), ha("right"), va("center"), fontsize(10.5), color(GREEN), bold());
        a.text(p - 0.5, -0.12, "1", ha("center"), va("top"), fontsize(10.5), color("#a5570a"), bold());
        a.plot({p - 1, p}, {0, 0}, color(ORANGE), lw(3));
    }
    a.text(-2.3, 4.6, "the tangent goes 1 to the side\nand the whole height up:\nslope = height / 1 = height",
           va("center"), fontsize(11));
    a.set_xlim(-2.4, 2);
    a.set_ylim(-0.55, 5.6);
    a.set_xticks({-2, -1, 0, 1, 2});
    a.set_xlabel("x");
    a.set_title("e to the power x: the slope is the height");

    Axes& b = *ax[1];
    const Vec t = points(0.13, 6.2, 300);
    b.plot(t, at_each(t, curve("log").value), color(BLUE), lw(2.6));
    for (const auto& [p, reach] :
         std::vector<std::pair<double, double>>{{0.5, 0.24}, {1, 0.42}, {2, 0.75}, {5, 0.95}}) {
        slope_line(b, p, std::log(p), 1 / p, reach, reach, ORANGE, 2.2);
        dot(b, p, std::log(p), "black", 7);
    }
    b.text(0.66, -0.88, "x = 0.5: slope 2", fontsize(10.5), color("#a5570a"), bold());
    b.text(1.2, -0.24, "x = 1: slope 1", fontsize(10.5), color("#a5570a"), bold());
    b.text(2.15, 0.45, "x = 2: slope 1/2", fontsize(10.5), color("#a5570a"), bold());
    b.text(5, 1.27, "x = 5: slope 1/5", ha("center"), fontsize(10.5), color("#a5570a"), bold());
    b.axhline(0, color(GREY), ls(":"), lw(1.1));
    b.set_xlim(0, 6.3);
    b.set_ylim(-2, 2.2);
    b.set_xticks({0, 0.5, 1, 2, 3, 4, 5, 6});
    b.set_xlabel("x");
    b.set_title("ln x: the slope is 1/x");
    save(fig, "exp_log");
}

// ---------------------------------------------------------------- 8. S-curves and their slopes

void fig_s_slopes() {
    const derivatives::Curve &s = curve("sigmoid"), &t = curve("tanh");
    Figure fig(13, 4.6);
    auto ax = fig.subplots(1, 3);
    const Vec z = points(-6, 6, 300);

    Axes& a = *ax[0];
    a.plot(z, at_each(z, t.value), color(ORANGE), lw(2.4));
    a.plot(z, at_each(z, s.value), color(BLUE), lw(2.4));
    for (const double p : {-4.0, 0.0, 4.0}) {
        slope_line(a, p, s.value(p), s.slope(p), 1.1, 1.1, "black", 1.5);
        dot(a, p, s.value(p), BLUE, 6);
    }
    for (const double p : {-3.0, 0.0}) {
        slope_line(a, p, t.value(p), t.slope(p), p == 0 ? 0.75 : 1.1, p == 0 ? 0.75 : 1.1, "black", 1.5);
        dot(a, p, t.value(p), ORANGE, 6);
    }
    a.text(1.7, 0.6, "sigmoid", fontsize(11), color(BLUE), bold());
    a.text(-1.2, -0.62, "tanh", ha("right"), fontsize(11), color(ORANGE), bold());
    a.set_ylim(-1.15, 1.15);
    a.set_xlabel("input z");
    a.set_title("The curves are flat at both ends");

    Axes& b = *ax[1];
    b.plot(z, at_each(z, t.slope), color(ORANGE), lw(2.4));
    b.plot(z, at_each(z, s.slope), color(BLUE), lw(2.4));
    b.text(0.75, 0.88, "tanh: at most 1", fontsize(11), color(ORANGE), bold());
    b.text(1.5, 0.24, "sigmoid: at most 1/4", fontsize(11), color(BLUE), bold());
    b.set_ylim(0, 1.1);
    b.set_xlabel("input z");
    b.set_ylabel("slope");
    b.set_title("Their slopes");

    Axes& c = *ax[2];
    const Vec out_t = points(-1, 1, 200), out_s = points(0, 1, 200);
    c.plot(out_t, at_each(out_t, [](double v) { return 1 - v * v; }), color(ORANGE), lw(2.4));
    c.plot(out_s, at_each(out_s, [](double v) { return v * (1 - v); }), color(BLUE), lw(2.4));
    c.text(-0.62, 0.79, "1 − a²", ha("right"), fontsize(12), color(ORANGE), bold());
    c.text(0.5, 0.1, "a(1 − a)", ha("center"), fontsize(12), color(BLUE), bold());
    const double out = std::tanh(2.0);
    dot(c, out, 1 - out * out, ORANGE, 7);
    c.annotate(f("tanh, z = 2: output {:.2f},\nslope {:.2f}", out, 1 - out * out), {out, 1 - out * out}, {0.12, 0.58},
               fontsize(10.5), color("#a5570a"));
    c.set_ylim(0, 1.1);
    c.set_xlabel("a: the unit's own output");
    c.set_ylabel("slope");
    c.set_title("You can read the slope off the output");
    save(fig, "s_slopes");
}

// ---------------------------------------------------------------- 9. how strongly a wrong answer pulls

void fig_pull() {
    Figure fig(9.6, 4.3);
    Axes& a = fig.axes();
    const Vec z = points(-8, 8, 300);
    const Fn log_loss = [](double v) { return derivatives::sigmoid(-v); };
    const Fn squared = [](double v) {
        return (1 - derivatives::sigmoid(v)) * derivatives::sigmoid(v) * (1 - derivatives::sigmoid(v));
    };
    a.axvspan(-8, 0, color(PALE_RED), alpha(0.35));
    a.axvspan(0, 8, color(PALE_GREEN), alpha(0.4));
    a.plot(z, at_each(z, log_loss), color(BLUE), lw(2.6));
    a.plot(z, at_each(z, squared), color(ORANGE), lw(2.6));
    dot(a, -6, log_loss(-6), BLUE);
    dot(a, -6, squared(-6), ORANGE);
    a.text(-7.8, 0.89, "very wrong: full pull, 0.998", fontsize(11), color(BLUE), bold());
    a.text(-7.8, 0.06, "very wrong, but no pull: 0.002", fontsize(11), color("#a5570a"), bold());
    a.text(1.2, 0.36, "loss −ln σ(z):\npull σ(−z)", fontsize(11), color(BLUE), va("center"));
    a.text(3.1, 0.1, "loss ½(1 − σ(z))²", fontsize(11), color("#a5570a"), va("center"));
    a.text(-4, 1.05, "the model prefers the wrong answer", ha("center"), fontsize(10.5), color("#8e1f1f"));
    a.text(4, 1.05, "the model prefers the right answer", ha("center"), fontsize(10.5), color(GREEN));
    a.set_xlim(-8, 8);
    a.set_ylim(-0.04, 1.13);
    a.set_yticks({0, 0.25, 0.5, 0.75, 1});
    a.set_xlabel("score z of the right answer");
    a.set_ylabel("size of the slope (the pull)");
    a.set_title("With the logarithm, wrong answers pull hard", bold());
    save(fig, "pull");
}

// ---------------------------------------------------------------- 10. shortcuts for small changes

void fig_small_changes() {
    Figure fig(13.2, 4.7);
    auto ax = fig.subplots(1, 3);

    Axes& a = *ax[0];
    const Vec x = points(-2.2, 2, 200);
    a.plot(x, at_each(x, [](double v) { return 1 + v + v * v / 2 + v * v * v / 6; }), color("#8e63b5"), lw(1.8),
           ls("--"));
    a.plot(x, at_each(x, [](double v) { return 1 + v + v * v / 2; }), color(GREEN), lw(1.8), ls("--"));
    a.plot(x, at_each(x, [](double v) { return 1 + v; }), color(ORANGE), lw(2.2));
    a.plot(x, at_each(x, curve("exp").value), color(BLUE), lw(2.8));
    dot(a, 0, 1, "black", 7);
    a.text(1.95, 2.12, "1 + x", ha("right"), fontsize(11), color(ORANGE), bold());
    a.text(-2.15, 1.55, "1 + x + x²/2", fontsize(11), color(GREEN), bold());
    a.text(-0.72, -0.8, "1 + x + x²/2 + x³/6", va("center"), fontsize(11), color("#8e63b5"), bold());
    a.text(1.25, 4.9, "e to the\npower x", ha("right"), va("center"), fontsize(11), color(BLUE), bold());
    a.set_xlim(-2.2, 2);
    a.set_ylim(-1.3, 6);
    a.set_xticks({-2, -1, 0, 1, 2});
    a.set_xlabel("x");
    a.set_title("A line, then better and better curves");

    Axes& b = *ax[1];
    const double p = 0.01;
    const Vec n = points(0, 250, 250);
    b.plot(n, at_each(n, [&](double k) { return 1 - k * p; }), color(ORANGE), lw(2.2));
    b.plot(n, at_each(n, [&](double k) { return std::exp(-k * p); }), color(GREEN), lw(4.5), alpha(0.45));
    b.plot(n, at_each(n, [&](double k) { return std::pow(1 - p, k); }), color(BLUE), lw(2));
    b.axhline(0, color(GREY), lw(1), ls(":"));
    b.text(112, 0.52, "0.99 to the power n,\nand under it, in green,\ne to the power −n/100", va("center"),
           fontsize(10.5), color(BLUE), bold());
    b.text(149, -0.24, "1 − n/100: a negative\nprobability!", va("center"), fontsize(10.5), color("#a5570a"), bold());
    b.annotate("good up to\nabout n = 20", {20, 0.81}, {34, 0.22}, fontsize(10.5));
    b.set_xlim(0, 250);
    b.set_ylim(-0.42, 1.05);
    b.set_xlabel("n: steps that each fail with probability 1%");
    b.set_ylabel("chance that nothing fails");
    b.set_title("The shortcut needs a small n·p, not a small p");

    Axes& c = *ax[2];
    const Vec q = log_points(1e-3, 1, 60);
    c.plot(q, at_each(q, [](double v) { return std::expm1(v) - v; }), color(ORANGE), lw(2.4));
    c.plot(q,
           at_each(q, [](double v) { return v < 0.02 ? v * v * v / 6 * (1 + v / 4) : std::expm1(v) - v - v * v / 2; }),
           color(GREEN), lw(2.4));
    c.set_xscale("log");
    c.set_yscale("log");
    for (const double v : {0.01, 0.1}) {
        dot(c, v, std::expm1(v) - v, ORANGE, 7);
        dot(c, v, v * v * v / 6 * (1 + v / 4), GREEN, 7);
    }
    c.text(0.085, 8e-3, "error of 1 + x", ha("right"), fontsize(11), color("#a5570a"), bold());
    c.text(0.13, 1.1e-5, "error of\n1 + x + x²/2", fontsize(11), color(GREEN), bold(), va("center"));
    c.text(0.0088, 9e-5, "0.00005", ha("right"), fontsize(10.5), color("#a5570a"));
    c.text(0.125, 0.0038, "0.005", fontsize(10.5), color("#a5570a"), va("center"));
    c.set_xlim(1e-3, 1);
    c.set_ylim(1e-10, 2);
    c.set_xticks({0.001, 0.01, 0.1, 1}, {"0.001", "0.01", "0.1", "1"});
    c.set_yticks({1e-9, 1e-6, 1e-3, 1}, {"10⁻⁹", "10⁻⁶", "10⁻³", "1"});
    c.set_xlabel("x");
    c.set_title("How fast the error disappears");
    save(fig, "small_changes");
}

// ---------------------------------------------------------------- 11. the bottom of a valley

void fig_minimum() {
    const Checkpoint job;
    Figure fig(13.2, 4.7);
    auto ax = fig.subplots(1, 3);
    const auto percent = [](double v) { return f("{:.0f}%", v); };

    Axes& a = *ax[0];
    const Vec t = points(5, 52, 200);
    a.plot(t, at_each(t, [&](double v) { return 100 * job.save / v; }), color("#6d9ad6"), lw(1.6), ls("--"));
    a.plot(t, at_each(t, [&](double v) { return 100 * v / (2 * job.between_failures); }), color("#79b37c"), lw(1.6),
           ls("--"));
    a.plot(t, at_each(t, [&](double v) { return 100 * job.waste(v); }), color(BLUE), lw(2.8));
    for (const auto& [v, reach, c] :
         std::vector<std::tuple<double, double, std::string>>{{10, 3.2, RED}, {20, 6.5, "black"}, {40, 7, GREEN}}) {
        slope_line(a, v, 100 * job.waste(v), 100 * job.slope(v), reach, reach, c, 2.4);
        dot(a, v, 100 * job.waste(v), c);
    }
    a.text(11.4, 26.4, "slope −1.5", fontsize(10.5), color(RED), bold());
    a.text(20, 16.7, "slope 0", ha("center"), fontsize(10.5), bold());
    a.text(40, 28.6, "slope +0.4", ha("right"), fontsize(10.5), color(GREEN), bold());
    a.text(51, 1.5, "saving: 2/t", ha("right"), fontsize(10.5), color("#4a7fc4"));
    a.text(51, 17.6, "repeating\nlost work: t/200", ha("right"), va("center"), fontsize(10.5), color("#4b8f4f"));
    a.set_xlim(0, 52);
    a.set_ylim(0, 40);
    a.yformat(percent);
    a.set_xlabel("t: minutes between two saves");
    a.set_ylabel("lost time");
    a.set_title("Falling, flat, rising");

    Axes& b = *ax[1];
    const Vec q = points(8, 52, 200);
    b.axhline(0, color(GREY), lw(1.2), ls(":"));
    b.plot(q, at_each(q, [&](double v) { return 100 * job.slope(v); }), color(BLUE), lw(2.8));
    dot(b, 10, 100 * job.slope(10), RED);
    dot(b, 20, 0, "black");
    dot(b, 40, 100 * job.slope(40), GREEN);
    b.annotate("0 at the best value", {20, 0}, {25, -0.75}, fontsize(10.5), ha("left"));
    b.text(24, -1.6, "The slope only grows.\nThat is what \"bends upward\"\nmeans: second derivative > 0", va("center"),
           fontsize(10.5), color(BLUE));
    b.set_xlim(0, 52);
    b.set_ylim(-2.7, 0.9);
    b.yformat([](double v) { return number(v); });
    b.set_xlabel("t: minutes between two saves");
    b.set_ylabel("slope (points per minute)");
    b.set_title("The slope of the curve on the left");

    Axes& c = *ax[2];
    const Vec off = points(-40, 60, 200);
    const double best = job.best();
    c.plot(off, at_each(off, [](double v) { return 100 * 0.5 * (v / 100) * (v / 100); }), color(ORANGE), lw(2),
           ls("--"));
    c.plot(off, at_each(off, [&](double v) { return 100 * (job.waste(best * (1 + v / 100)) / job.waste(best) - 1); }),
           color(BLUE), lw(2.6));
    for (const double v : {-25.0, 10.0, 50.0})
        dot(c, v, 100 * (job.waste(best * (1 + v / 100)) / job.waste(best) - 1), BLUE, 7);
    c.annotate("22 min: 0.45% more", {10, 100 * (job.waste(1.1 * best) / job.waste(best) - 1)}, {41, 0.5},
               fontsize(10.5));
    c.text(-22.5, 4.6, "15 min:\n4.2% more", fontsize(10.5), va("center"));
    c.text(59, 5.2, "30 min:\n8.3% more", ha("right"), fontsize(10.5), va("center"));
    c.text(47, 14.6, "shortcut:\n½·(share off)²", ha("right"), fontsize(10.5), color("#a5570a"), va("center"));
    c.set_yticks({0, 5, 10, 15});
    c.set_xlim(-40, 60);
    c.set_ylim(-0.4, 18);
    c.xformat([](double v) { return (v > 0 ? "+" : "") + number(v) + "%"; });
    c.yformat(percent);
    c.set_xlabel("how far you are from the best interval");
    c.set_ylabel("extra cost");
    c.set_title("Near the bottom, mistakes are cheap");
    save(fig, "minimum");
}

// ---------------------------------------------------------------- 12. slope 0 is not enough

void fig_slope_zero() {
    Figure fig(13, 3.9);
    auto ax = fig.subplots(1, 4);
    struct Case {
        std::string title, note;
        Fn fn;
        std::vector<double> flat;
        double top, bottom;
    };
    const std::vector<Case> cases = {
        {"valley", "slope − 0 +\nsecond derivative > 0", [](double x) { return 0.5 * x * x; }, {0}, 2.2, -1.3},
        {"hill", "slope + 0 −\nsecond derivative < 0", [](double x) { return 1.2 - 0.5 * x * x; }, {0}, 1.9, -1.6},
        {"step", "slope + 0 +\nsecond derivative = 0", [](double x) { return 0.2 * x * x * x; }, {0}, 1.75, -1.75},
        {"two valleys",
         "slope 0 three times,\nonly one is the best",
         [](double x) { return 0.42 * (x * x - 1) * (x * x - 1) + 0.18 * x; },
         {},
         2.0,
         -1.5}};
    for (std::size_t i = 0; i < cases.size(); ++i) {
        Axes& a = *ax[i];
        const Case& k = cases[i];
        const Vec x = points(-1.75, 1.75, 200);
        a.plot(x, at_each(x, k.fn), color(BLUE), lw(2.6));
        std::vector<double> flat = k.flat;
        if (flat.empty())  // find the places with slope 0 by walking along the curve
            for (double v = -1.7; v < 1.7; v += 1e-4)
                if (derivatives::two_sided(k.fn, v, 1e-5) * derivatives::two_sided(k.fn, v + 1e-4, 1e-5) <= 0)
                    flat.push_back(v);
        for (const double v : flat) {
            slope_line(a, v, k.fn(v), 0, 0.42, 0.42, ORANGE, 3);
            dot(a, v, k.fn(v), "black", 7);
        }
        a.text(0.5, 0.05, k.note, axes_coords(), ha("center"), va("bottom"), fontsize(10.5));
        a.set_xlim(-1.75, 1.75);
        a.set_ylim(k.bottom - 0.35, k.top);
        a.set_xticks({});
        a.set_yticks({});
        a.set_title(k.title, bold());
    }
    save(fig, "slope_zero");
}

}  // namespace

int main() {
    fig_limits();
    fig_nudge();
    fig_zoom();
    fig_finite_difference();
    fig_rules();
    fig_chain();
    fig_exp_log();
    fig_s_slopes();
    fig_pull();
    fig_small_changes();
    fig_minimum();
    fig_slope_zero();
    print("12 figures saved to derivatives/images/");
}
