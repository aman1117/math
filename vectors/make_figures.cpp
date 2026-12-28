/// Draw the pictures used in vectors/README.md (saved to vectors/images/). Every number in them is
/// computed here. Most pictures show the two views next to each other: on the left the list of
/// numbers (what the code sees), on the right the arrow (what we picture).
///
///     ./run vectors/make_figures
#include <cmath>
#include <numbers>

#include "common/plot.hpp"
#include "common/text.hpp"
#include "vectors/random_vectors.hpp"

using namespace lab;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  DARK = "#333333";
const std::string PALE_BLUE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#dcefdc", PALE_RED = "#f9dcdc",
                  PALE_GREY = "#f0f0f0";
const std::string LIST = "The list: what the code sees", ARROW = "The arrow: what we picture";

void save(Figure& fig, const std::string& name) { fig.save("vectors/images/" + name + ".svg"); }

/// 3 -> "3", -0.5 -> "−0.5" (with a real minus sign).
std::string number(double x) { return (x < 0 ? "−" : "") + f("{:g}", std::abs(round_to(x, 6))); }

double length(Point p) { return std::hypot(p.first, p.second); }
Point operator*(double c, Point p) { return {c * p.first, c * p.second}; }
Point plus(Point a, Point b) { return {a.first + b.first, a.second + b.second}; }
Point minus(Point a, Point b) { return {a.first - b.first, a.second - b.second}; }
double product(Point a, Point b) { return a.first * b.first + a.second * b.second; }
Point at_angle(double degrees, double radius) {
    return {radius * std::cos(degrees * std::numbers::pi / 180), radius * std::sin(degrees * std::numbers::pi / 180)};
}

/// A vector as the code sees it: one cell per number, the first entry on top.
void column(Axes& ax, double x, double top, const std::vector<double>& v, const std::string& edge,
            const std::string& fill, double w = 1.15, double h = 0.9) {
    for (std::size_t i = 0; i < v.size(); ++i) {
        const double y = top - h * static_cast<double>(i + 1);
        ax.rect(x - w / 2, y, w, h, fc(fill), ec(edge), lw(1.4));
        ax.text(x, y + h / 2, number(v[i]), ha("center"), va("center"), fontsize(12.5), bold());
    }
}
void sign(Axes& ax, double x, double y, const std::string& s) {
    ax.text(x, y, s, ha("center"), va("center"), fontsize(14));
}

/// An arrow from one point to another whose tip ends exactly at the point.
template <class... O>
void vector_arrow(Axes& ax, Point from, Point to, const std::string& c, const O&... o) {
    ax.arrow(from, to, color(c), lw(2.2), shrink(0), o...);
}

/// A small square that marks a right angle at p, with sides along the directions u and v.
void right_angle(Axes& ax, Point p, Point u, Point v, double size) {
    const Point a = (size / length(u)) * u, b = (size / length(v)) * v;
    const Point p1 = plus(p, a), p2 = plus(p1, b), p3 = plus(p, b);
    ax.plot({p1.first, p2.first, p3.first}, {p1.second, p2.second, p3.second}, color(GREY), lw(1.2));
}

// ---------------------------------------------------------------- 1. adding and scaling: fill a machine

void fig_fill_the_machine() {
    const Point web{2, 2}, cache{1, 8}, all = plus(4 * web, 2 * cache);
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.05, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-1.5, 11.6);
    a.set_ylim(-2.3, 3.4);
    a.axis_off();
    const double top = 1.9, mid = 1.0;
    a.text(-0.35, top - 0.45, "CPUs", ha("right"), va("center"), fontsize(11), color(GREY));
    a.text(-0.35, top - 1.35, "GiB", ha("right"), va("center"), fontsize(11), color(GREY));
    sign(a, 0.25, mid, "4 ·");
    column(a, 1.35, top, {web.first, web.second}, BLUE, PALE_BLUE);
    sign(a, 2.75, mid, "+ 2 ·");
    column(a, 4.1, top, {cache.first, cache.second}, ORANGE, PALE_ORANGE);
    sign(a, 5.2, mid, "=");
    column(a, 6.3, top, {4 * web.first, 4 * web.second}, BLUE, PALE_BLUE);
    sign(a, 7.35, mid, "+");
    column(a, 8.4, top, {2 * cache.first, 2 * cache.second}, ORANGE, PALE_ORANGE);
    sign(a, 9.5, mid, "=");
    column(a, 10.6, top, {all.first, all.second}, GREEN, PALE_GREEN);
    a.text(1.35, 2.15, "web task", ha("center"), fontsize(10.5), color(BLUE));
    a.text(4.1, 2.15, "cache task", ha("center"), fontsize(10.5), color(ORANGE));
    a.text(10.6, 2.15, "the machine", ha("center"), fontsize(10.5), color(GREEN));
    a.text(5.6, -0.75, "Each row is calculated on its own:", ha("center"), fontsize(11));
    a.text(5.6, -1.45, "CPUs  4 · 2 + 2 · 1 = 10          GiB  4 · 2 + 2 · 8 = 24", ha("center"), fontsize(11));
    a.set_title(LIST, bold());

    Axes& b = *ax[1];
    b.rect(0, 0, all.first, all.second, fc(PALE_GREY), ec(GREEN), lw(1.8));
    b.text(9.8, 1.0, "free: 10 CPUs, 24 GiB", ha("right"), va("center"), fontsize(10.5), color(GREEN));
    Point at{0, 0};
    const auto place = [&](int count, Point task, const std::string& c, double width) {
        for (int k = 0; k < count; ++k) {
            const Point next = plus(at, task);
            b.arrow(at, next, color(c), lw(width), shrink(0), ms(width > 2 ? 16 : 11));
            at = next;
        }
    };
    place(3, cache, "#eab27c", 1.4);
    b.text(3.2, 21.6, "3 cache tasks:\n7 CPUs left over", fontsize(10), va("center"), color(GREY));
    at = 4 * web;
    place(1, web, "#8fb0e3", 1.4);
    b.text(9.85, 6.4, "5 web tasks:\n14 GiB left over", fontsize(10), va("center"), ha("right"), color(GREY));
    at = {0, 0};
    place(4, web, BLUE, 2.4);
    place(2, cache, ORANGE, 2.4);
    b.plot({all.first}, {all.second}, "o", color(GREEN), ms(9), zorder(4));
    b.text(8.2, 17.6, "4 web + 2 cache:\nnothing left", fontsize(10.5), ha("right"), va("center"), bold());
    b.set_xlim(0, 11.2);
    b.set_ylim(0, 26);
    b.set_xticks({0, 2, 4, 6, 8, 10});
    b.set_yticks({0, 8, 16, 24});
    b.set_xlabel("CPUs");
    b.set_ylabel("memory (GiB)");
    b.set_title(ARROW, bold());
    save(fig, "fill_the_machine");
}

// ---------------------------------------------------------------- 2. one-hot vectors and embeddings

void fig_one_hot() {
    const std::vector<std::string> words = {"cat", "dog", "fish"};
    const std::vector<Point> embedding = {{0.9, 0.3}, {0.8, 0.5}, {-0.6, 0.7}};
    const std::vector<std::string> cs = {BLUE, ORANGE, GREEN}, fill = {PALE_BLUE, PALE_ORANGE, PALE_GREEN};
    Figure fig(12, 3.9);
    auto ax = fig.subplots(1, 3, {.width_ratios = {1.35, 0.9, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-1.4, 7.4);
    a.set_ylim(-2.1, 4.1);
    a.axis_off();
    for (std::size_t i = 0; i < 3; ++i) {
        const double y = 2.4 - static_cast<double>(i);
        const bool on = i == 1;
        a.text(-0.95, y, words[i], ha("center"), va("center"), fontsize(12), color(cs[i]), bold());
        a.rect(-0.2, y - 0.4, 0.8, 0.8, fc(on ? PALE_ORANGE : "white"), ec(on ? ORANGE : GREY), lw(1.4));
        a.text(0.2, y, on ? "1" : "0", ha("center"), va("center"), fontsize(12.5), bold());
        a.text(1.05, y, "×", ha("center"), va("center"), fontsize(13));
        for (int k = 0; k < 2; ++k) {
            a.rect(1.5 + 1.1 * k, y - 0.4, 1.1, 0.8, fc(on ? PALE_ORANGE : "white"), ec(on ? ORANGE : GREY), lw(1.4),
                   zorder(on ? 2 : 1));
            a.text(2.05 + 1.1 * k, y, number(k ? embedding[i].second : embedding[i].first), ha("center"), va("center"),
                   fontsize(12));
        }
    }
    a.arrow({3.95, 1.4}, {4.85, 1.4}, color(DARK), lw(1.6), shrink(0));
    for (int k = 0; k < 2; ++k) {
        a.rect(5.05 + 1.1 * k, 1.0, 1.1, 0.8, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
        a.text(5.6 + 1.1 * k, 1.4, number(k ? embedding[1].second : embedding[1].first), ha("center"), va("center"),
               fontsize(12), bold());
    }
    a.text(0.2, 3.1, "one-hot", ha("center"), fontsize(10.5), color(GREY));
    a.text(2.6, 3.1, "the table", ha("center"), fontsize(10.5), color(GREY));
    a.text(6.15, 2.05, "row \"dog\"", ha("center"), fontsize(10.5), color(GREY));
    a.text(3.0, -0.75, "0 · cat + 1 · dog + 0 · fish = dog", ha("center"), fontsize(11.5));
    a.text(3.0, -1.5, "the same as looking up one row", ha("center"), fontsize(11), color(GREY));
    a.set_title("The list: a one-hot\nvector picks a row", bold());

    // Three axes at right angles, drawn in perspective: each word has its own axis.
    Axes& b = *ax[1];
    const std::vector<Point> axis = {{0.95, -0.32}, {-0.8, -0.45}, {0, 1}};
    for (std::size_t i = 0; i < 3; ++i) {
        vector_arrow(b, {0, 0}, axis[i], cs[i]);
        const Point& q = axis[(i + 1) % 3];
        b.plot({axis[i].first, q.first}, {axis[i].second, q.second}, color(GREY), ls("--"), lw(1.1));
    }
    b.text(0.98, -0.5, "cat (1, 0, 0)", ha("center"), va("top"), fontsize(10.5), color(BLUE), bold());
    b.text(-0.78, -0.6, "dog (0, 1, 0)", ha("center"), va("top"), fontsize(10.5), color(ORANGE), bold());
    b.text(0, 1.08, "fish (0, 0, 1)", ha("center"), fontsize(10.5), color(GREEN), bold());
    b.text(0.62, 0.42, "√2", fontsize(11), color(DARK));
    b.text(-0.62, 0.36, "√2", fontsize(11), color(DARK));
    b.text(0.03, -0.56, "√2", fontsize(11), color(DARK));
    b.text(0.1, -1.2, "distance √2 between any two", ha("center"), fontsize(10.5), color(GREY));
    b.set_xlim(-1.5, 1.7);
    b.set_ylim(-1.95, 1.4);
    b.axis_off();
    b.set_aspect_equal();
    b.set_title("The arrow: every word\nhas its own direction", bold());

    Axes& c = *ax[2];
    c.plot({-1.1, 1.7}, {0, 0}, color("#cccccc"), lw(1));
    c.plot({0, 0}, {-0.55, 1.05}, color("#cccccc"), lw(1));
    for (std::size_t i = 0; i < 3; ++i) vector_arrow(c, {0, 0}, embedding[i], cs[i]);
    c.text(0.95, 0.26, "cat (0.9, 0.3)", fontsize(10.5), va("center"), color(BLUE), bold());
    c.text(0.84, 0.56, "dog (0.8, 0.5)", fontsize(10.5), va("center"), color(ORANGE), bold());
    c.text(-0.6, 0.8, "fish (−0.6, 0.7)", ha("center"), fontsize(10.5), color(GREEN), bold());
    c.text(0.3, -0.85, "the numbers are learned", ha("center"), fontsize(10.5), color(GREY));
    c.set_xlim(-1.15, 1.75);
    c.set_ylim(-1.45, 1.3);
    c.axis_off();
    c.set_aspect_equal();
    c.set_title("After the look-up: similar\nwords have similar arrows", bold());
    save(fig, "one_hot");
}

// ---------------------------------------------------------------- 3. Pythagoras, twice

void fig_pythagoras() {
    Figure fig(11, 4.9);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1, 0.95}});
    Axes& a = *ax[0];
    const std::vector<Point> hole = {{3, 0}, {7, 3}, {4, 7}, {0, 4}}, corner = {{0, 0}, {7, 0}, {7, 7}, {0, 7}};
    for (std::size_t i = 0; i < 4; ++i) {
        const Point& before = hole[(i + 3) % 4];
        a.polygon({corner[i], hole[i], before}, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
        a.text((corner[i].first + hole[i].first + before.first) / 3,
               (corner[i].second + hole[i].second + before.second) / 3, "6", ha("center"), va("center"), fontsize(12),
               color(ORANGE), bold());
    }
    a.polygon(hole, fc(PALE_BLUE), ec(BLUE), lw(2.2), zorder(2));
    a.text(3.5, 3.5, "c² = 25", ha("center"), va("center"), fontsize(15), color(BLUE), bold());
    a.text(1.5, -0.3, "3", ha("center"), va("top"), fontsize(12));
    a.text(5, -0.3, "4", ha("center"), va("top"), fontsize(12));
    a.text(7.25, 1.5, "3", va("center"), fontsize(12));
    a.text(7.25, 5, "4", va("center"), fontsize(12));
    a.text(5.5, 7.25, "3", ha("center"), fontsize(12));
    a.text(2, 7.25, "4", ha("center"), fontsize(12));
    a.text(-0.25, 5.5, "3", ha("right"), va("center"), fontsize(12));
    a.text(-0.25, 2, "4", ha("right"), va("center"), fontsize(12));
    a.text(3.5, -1.15, "7 · 7 = 49 = 4 · 6 + 25", ha("center"), va("top"), fontsize(12.5));
    a.set_xlim(-1, 8);
    a.set_ylim(-2, 7.9);
    a.axis_off();
    a.set_aspect_equal();
    a.set_title("Two numbers: four triangles in a square", bold());

    // A tall box, 3 x 4 on the floor and 12 high, in an oblique projection.
    Axes& b = *ax[1];
    const auto p = [](double x, double y, double z) { return Point{x + 0.62 * y, z + 0.42 * y}; };
    const auto line = [&](Point u, Point v, const std::string& c, double width, const std::string& style = "-") {
        b.plot({u.first, v.first}, {u.second, v.second}, color(c), lw(width), ls(style), zorder(2));
    };
    b.polygon({p(0, 0, 0), p(3, 0, 0), p(3, 4, 0), p(0, 4, 0)}, fc(PALE_GREY), ec(GREY), lw(1));
    for (const auto& [x, y] : std::vector<Point>{{0, 0}, {3, 0}, {0, 4}}) line(p(x, y, 0), p(x, y, 12), "#cccccc", 1);
    b.polygon({p(0, 0, 12), p(3, 0, 12), p(3, 4, 12), p(0, 4, 12)}, ec("#cccccc"), lw(1));
    b.polygon({p(0, 0, 0), p(3, 4, 0), p(3, 4, 12)}, fc(PALE_BLUE), ec("none"), alpha(0.75), zorder(1.5));
    line(p(0, 0, 0), p(3, 0, 0), ORANGE, 2.6);
    line(p(3, 0, 0), p(3, 4, 0), ORANGE, 2.6);
    line(p(0, 0, 0), p(3, 4, 0), GREEN, 2.6);
    line(p(3, 4, 0), p(3, 4, 12), GREEN, 2.6);
    vector_arrow(b, p(0, 0, 0), p(3, 4, 12), BLUE);
    right_angle(b, p(3, 4, 0), {-5.48, -1.68}, {0, 1}, 0.7);
    b.text(1.5, -0.35, "3", ha("center"), va("top"), fontsize(12), color(ORANGE), bold());
    b.text(4.55, 0.55, "4", ha("left"), va("center"), fontsize(12), color(ORANGE), bold());
    b.annotate("on the floor:\n√(3² + 4²) = 5", p(1.2, 1.6, 0), {-3.4, 2.2}, fontsize(11), color(GREEN));
    b.text(5.75, 7.5, "straight up: 12", va("center"), fontsize(11), color(GREEN));
    b.text(-0.45, 9.2, "the arrow:\n√(5² + 12²) = 13", ha("right"), va("center"), fontsize(11), color(BLUE), bold());
    b.set_xlim(-5.6, 9.2);
    b.set_ylim(-1.4, 14.4);
    b.axis_off();
    b.set_aspect_equal();
    b.set_title("Three numbers: the same step again", bold());
    save(fig, "pythagoras");
}

// ---------------------------------------------------------------- 4. three ways to measure (3, 4)

void fig_norms() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 3, {.width_ratios = {1.02, 1, 1.05}});
    Axes& l = *ax[0];
    l.set_xlim(-0.8, 8);
    l.set_ylim(-4.3, 3.4);
    l.axis_off();
    column(l, 4, 2.9, {3, 4}, BLUE, PALE_BLUE);
    const std::vector<std::tuple<std::string, std::string, std::string, std::string>> rows = {
        {"total", "3 + 4", "7", ORANGE},
        {"length", "√(3² + 4²) = √25", "5", BLUE},
        {"largest entry", "max(3, 4)", "4", GREEN}};
    double y = -0.2;
    for (const auto& [name, how, result, c] : rows) {
        l.text(-0.6, y, name, va("center"), fontsize(11.5), color(c), bold());
        l.text(6.45, y, how + " =", ha("right"), va("center"), fontsize(11.5));
        l.text(6.95, y, result, ha("center"), va("center"), fontsize(16), color(c), bold());
        y -= 1.45;
    }
    l.set_title(LIST, bold());

    Axes& a = *ax[1];
    for (double k = 0; k <= 5; ++k) {
        a.plot({k, k}, {0, 5}, color("#dddddd"), lw(1));
        a.plot({0, 5}, {k, k}, color("#dddddd"), lw(1));
    }
    a.plot({0, 3, 3}, {0, 0, 4}, color(ORANGE), lw(3.2));
    vector_arrow(a, {0, 0}, {3, 4}, BLUE);
    a.arrow({3.35, 0}, {3.35, 4}, color(GREEN), arrowstyle("<->"), lw(1.8), shrink(0));
    a.text(1.15, 2.1, "length 5", rotation(53), ha("center"), va("center"), fontsize(12), color(BLUE), bold());
    a.text(1.5, -0.45, "the way of a taxi: 7", ha("center"), va("center"), fontsize(11.5), color(ORANGE), bold());
    a.text(3.55, 2, "largest\nentry 4", va("center"), fontsize(11.5), color(GREEN), bold());
    a.set_xlim(-0.2, 5.2);
    a.set_ylim(-0.9, 5.2);
    a.axis_off();
    a.set_aspect_equal();
    a.set_title(ARROW, bold());

    Axes& b = *ax[2];
    b.plot({-1.35, 1.6}, {0, 0}, color("#cccccc"), lw(1));
    b.plot({0, 0}, {-1.35, 1.4}, color("#cccccc"), lw(1));
    b.polygon({{1, 1}, {-1, 1}, {-1, -1}, {1, -1}}, ec(GREEN), lw(2.2));
    b.circle(0, 0, 1, ec(BLUE), lw(2.2));
    b.polygon({{1, 0}, {0, 1}, {-1, 0}, {0, -1}}, ec(ORANGE), lw(2.2));
    const Point v{3, 4};
    b.plot({0, 0.99}, {0, 1.32}, color(GREY), ls("--"), lw(1.2));
    b.text(1.02, 1.36, "(3, 4)", fontsize(10.5), color(GREY), va("center"));
    for (const auto& [size, c] : std::vector<std::pair<double, std::string>>{{7, ORANGE}, {5, BLUE}, {4, GREEN}})
        b.plot({v.first / size}, {v.second / size}, "o", color(c), ms(8), zorder(4));
    b.text(0, -0.36, "total 1", ha("center"), va("center"), fontsize(10.5), color(ORANGE), bold(),
           bbox("white", "none", 0.15));
    b.text(-1.06, 0.98, "largest\nentry 1", ha("right"), va("top"), fontsize(10.5), color(GREEN), bold());
    b.text(-1.06, -0.62, "length 1", ha("right"), va("center"), fontsize(10.5), color(BLUE), bold());
    b.plot({-1.03, -0.8}, {-0.62, -0.6}, color(BLUE), lw(1));
    b.set_xlim(-1.95, 1.75);
    b.set_ylim(-1.9, 1.95);
    b.axis_off();
    b.set_aspect_equal();
    b.set_title("All arrows of size 1", bold());
    save(fig, "norms");
}

// ---------------------------------------------------------------- 5. the dot product: which machine fits?

void fig_dot_product() {
    const Point task{2, 1}, A{6, 2}, B{2, 6};
    Figure fig(12, 4.9);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.1, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-1.6, 10.6);
    a.set_ylim(-2.9, 4.7);
    a.axis_off();
    const auto calculation = [&](double top, const std::string& name, Point m, const std::string& edge,
                                 const std::string& fill) {
        const double mid = top - 0.9;
        column(a, 1.2, top, {task.first, task.second}, DARK, PALE_GREY);
        sign(a, 2.3, mid, "·");
        column(a, 3.4, top, {m.first, m.second}, edge, fill);
        sign(a, 4.6, mid, "→");
        column(a, 5.8, top, {task.first * m.first, task.second * m.second}, GREY, "white");
        sign(a, 7.2, mid, "→");
        a.text(8.0, mid, f("sum: {:g}", product(task, m)), va("center"), fontsize(15), color(edge), bold());
        a.text(0.35, top - 0.45, "CPU", ha("right"), va("center"), fontsize(10.5), color(GREY));
        a.text(0.35, top - 1.35, "memory", ha("right"), va("center"), fontsize(10.5), color(GREY));
        a.text(3.4, top + 0.18, name, ha("center"), fontsize(10.5), color(edge), bold());
        a.text(1.2, top + 0.18, "task", ha("center"), fontsize(10.5), color(DARK), bold());
        a.text(5.8, top + 0.18, "multiply in pairs", ha("center"), fontsize(10.5), color(GREY));
    };
    calculation(3.4, "machine A", A, BLUE, PALE_BLUE);
    calculation(0.1, "machine B", B, ORANGE, PALE_ORANGE);
    a.text(4.6, -2.55, "14 > 10: the task goes to machine A", ha("center"), fontsize(12), bold());
    a.set_title(LIST, bold());

    Axes& b = *ax[1];
    b.axhline(0, color("#cccccc"), lw(1));
    b.axvline(0, color("#cccccc"), lw(1));
    vector_arrow(b, {0, 0}, A, BLUE);
    vector_arrow(b, {0, 0}, B, ORANGE);
    b.arrow({0, 0}, task, color(DARK), lw(3), shrink(0));
    b.plot({task.first, A.first}, {task.second, A.second}, color(BLUE), ls("--"), lw(1.4));
    b.plot({task.first, B.first}, {task.second, B.second}, color(ORANGE), ls("--"), lw(1.4));
    b.text(6.15, 2.05, "A (6, 2)", fontsize(12), color(BLUE), bold(), va("center"));
    b.text(2.0, 6.25, "B (2, 6)", ha("center"), fontsize(12), color(ORANGE), bold());
    b.text(1.72, 0.12, "task (2, 1)", fontsize(12), color(DARK), bold());
    b.text(4.1, 1.88, f("tips √{:g} = {:.1f} apart", product(minus(A, task), minus(A, task)), length(minus(A, task))),
           ha("center"), fontsize(10.5), color(BLUE), rotation(14));
    b.text(2.2, 3.7, f("tips √{:g} = {:g} apart", product(minus(B, task), minus(B, task)), length(minus(B, task))),
           va("center"), fontsize(10.5), color(ORANGE));
    b.set_xlim(-0.6, 7.9);
    b.set_ylim(-0.6, 6.9);
    b.set_xticks({0, 2, 4, 6});
    b.set_yticks({0, 2, 4, 6});
    b.set_xlabel("free CPU (tenths of a machine)");
    b.set_ylabel("free memory (tenths)");
    b.set_aspect_equal();
    b.set_title(ARROW, bold());
    save(fig, "dot_product");
}

// ---------------------------------------------------------------- 6. turn an arrow

void fig_turning() {
    Figure fig(11.5, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.05, 1}});
    Axes& a = *ax[0];
    const Point fixed{5, 0};
    const auto shade = [](double value) { return value > 0.5 ? GREEN : value < -0.5 ? RED : GREY; };
    for (int angle = 30; angle <= 180; angle += 30) {
        const Point b = at_angle(angle, 5);
        const double v = product(fixed, b);
        a.arrow({0, 0}, b, color(shade(v)), lw(1.8), shrink(0));
        const Point t = at_angle(angle, 5.35);
        a.text(t.first, t.second, number(round_to(v, 1)),
               ha(angle < 80    ? "left"
                  : angle > 100 ? "right"
                                : "center"),
               va(angle == 180 ? "center" : "bottom"), fontsize(12), color(shade(v)), bold());
    }
    a.arrow({0, 0}, fixed, color(BLUE), lw(3), shrink(0));
    a.text(5.3, 0, "a, fixed\n(25 with itself)", va("center"), fontsize(11), color(BLUE), bold());
    a.text(0, -0.75, "b has the length 5 and turns; the number is a · b", ha("center"), va("center"), fontsize(11));
    a.set_xlim(-7, 8.6);
    a.set_ylim(-2.7, 7.9);
    a.axis_off();
    a.set_aspect_equal();
    a.set_title("Turn b away from a", bold());

    Axes& c = *ax[1];
    std::vector<double> x, y;
    for (double t = 0; t <= 180.01; t += 1) {
        x.push_back(t);
        y.push_back(product(fixed, at_angle(t, 5)));
    }
    c.axhline(0, color(GREY), lw(1));
    c.plot({0, 180}, {25, -25}, color("#bbbbbb"), ls(":"), lw(1.6));
    c.plot(x, y, color(BLUE), lw(2.4));
    for (int angle = 0; angle <= 180; angle += 30) {
        const double v = product(fixed, at_angle(angle, 5));
        c.plot({static_cast<double>(angle)}, {v}, "o", color(angle ? shade(v) : BLUE), ms(8), zorder(4));
    }
    c.annotate("60° is already two thirds\nof the way to 90°, but the\nvalue is still half of 25", {60, 12.5},
               {128, 19}, fontsize(10.5));
    c.text(93, 1.6, "right angle: 0", fontsize(10.5));
    c.set_xlim(-4, 184);
    c.set_ylim(-29, 29);
    c.set_xticks({0, 30, 60, 90, 120, 150, 180});
    c.set_yticks({-25, -12.5, 0, 12.5, 25});
    c.xformat([](double v) { return f("{:g}°", v); });
    c.yformat([](double v) { return number(v); });
    c.set_xlabel("angle between a and b");
    c.set_ylabel("a · b");
    c.set_title("The curve is 25 · cos θ", bold());
    save(fig, "turning");
}

// ---------------------------------------------------------------- 7. the law of cosines

void fig_law_of_cosines() {
    const Point A{6, 0}, B{4, 3};
    Figure fig(8.8, 4.4);
    Axes& ax = fig.axes();
    ax.polygon({{0, 0}, {4, 0}, {4, 3}}, fc(PALE_ORANGE), ec("none"), zorder(0.5));
    ax.polygon({{4, 0}, {6, 0}, {4, 3}}, fc(PALE_BLUE), ec("none"), zorder(0.5));
    vector_arrow(ax, {0, 0}, A, BLUE);
    vector_arrow(ax, {0, 0}, B, ORANGE);
    ax.plot({4, 4}, {0, 3}, color(DARK), ls("--"), lw(1.5));
    ax.plot({6, 4}, {0, 3}, color(RED), lw(2.4));
    right_angle(ax, {4, 0}, {1, 0}, {0, 1}, 0.25);
    std::vector<double> x, y;
    for (double t = 0; t <= 36.87; t += 1) {
        x.push_back(at_angle(t, 0.95).first);
        y.push_back(at_angle(t, 0.95).second);
    }
    ax.plot(x, y, color(DARK), lw(1.4));
    ax.text(1.12, 0.26, "θ", fontsize(14));
    ax.text(1.75, 1.72, f("b, length {:g}", length(B)), ha("center"), rotation(37), fontsize(12), color(ORANGE),
            bold());
    ax.text(3.88, 1.3, "h = 3", ha("right"), fontsize(12));
    ax.text(5.2, 1.65, f("distance of the tips:\n√(2² + 3²) = √13 = {:.1f}", length(minus(A, B))), fontsize(12),
            va("center"), color(RED), bold());
    ax.arrow({0, -0.32}, {4, -0.32}, color(ORANGE), arrowstyle("<->"), lw(1.6), shrink(0));
    ax.text(2, -0.5, "length of b × cos θ = 4", ha("center"), va("top"), fontsize(11.5), color(ORANGE));
    ax.arrow({4, -0.32}, {6, -0.32}, color(BLUE), arrowstyle("<->"), lw(1.6), shrink(0));
    ax.text(5, -0.5, "the rest: 2", ha("center"), va("top"), fontsize(11.5), color(BLUE));
    ax.text(6.12, 0, "a, length 6", va("center"), fontsize(12), color(BLUE), bold());
    ax.set_xlim(-0.3, 8.2);
    ax.set_ylim(-1, 3.4);
    ax.axis_off();
    ax.set_aspect_equal();
    ax.set_title("One height makes two right-angled triangles", bold());
    save(fig, "law_of_cosines");
}

// ---------------------------------------------------------------- 8. cosine similarity: divide by the length

void fig_cosine() {
    const Point A{4, 3}, B{8, 6}, C{0, 5};
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 3, {.width_ratios = {1.05, 1.1, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-2.3, 5.6);
    a.set_ylim(-3.6, 3.5);
    a.axis_off();
    const std::vector<std::tuple<std::string, Point, std::string, std::string>> texts = {
        {"A", A, BLUE, PALE_BLUE}, {"B", B, ORANGE, PALE_ORANGE}, {"C", C, GREEN, PALE_GREEN}};
    double x = 0;
    for (const auto& [name, v, c, fill] : texts) {
        column(a, x + 0.4, 2.2, {v.first, v.second}, c, fill);
        a.text(x + 0.4, 2.4, name, ha("center"), fontsize(12.5), color(c), bold());
        a.text(x + 0.4, -0.35, number(product(A, v)), ha("center"), va("center"), fontsize(13));
        a.text(x + 0.4, -1.35, number(length(v)), ha("center"), va("center"), fontsize(13));
        a.text(x + 0.4, -2.55, number(product(A, v) / length(A) / length(v)), ha("center"), va("center"), fontsize(14),
               color(c), bold());
        x += 1.9;
    }
    a.text(-0.4, 1.75, "\"cache\"", ha("right"), va("center"), fontsize(11), color(GREY));
    a.text(-0.4, 0.85, "\"queue\"", ha("right"), va("center"), fontsize(11), color(GREY));
    a.text(-0.4, -0.35, "dot with A", ha("right"), va("center"), fontsize(11));
    a.text(-0.4, -1.35, "length", ha("right"), va("center"), fontsize(11));
    a.text(-0.4, -2.55, "cosine", ha("right"), va("center"), fontsize(11), bold());
    a.plot({-2.2, 5.2}, {-1.95, -1.95}, color(GREY), lw(1));
    a.set_title("The lists: word counts", bold());

    Axes& b = *ax[1];
    b.axhline(0, color("#cccccc"), lw(1));
    b.axvline(0, color("#cccccc"), lw(1));
    vector_arrow(b, {0, 0}, B, ORANGE);
    vector_arrow(b, {0, 0}, C, GREEN);
    b.arrow({0, 0}, A, color(BLUE), lw(3.4), shrink(0));
    b.text(8.1, 6.25, "B (8, 6)", ha("center"), fontsize(11.5), color(ORANGE), bold());
    b.text(4.3, 2.7, "A (4, 3)", va("center"), fontsize(11.5), color(BLUE), bold());
    b.text(0.25, 5.25, "C (0, 5)", ha("left"), fontsize(11.5), color(GREEN), bold());
    b.set_xlim(-1.3, 9.6);
    b.set_ylim(-2.2, 8.9);
    b.axis_off();
    b.set_aspect_equal();
    b.set_title("The arrows: B is only longer", bold());

    Axes& c = *ax[2];
    std::vector<double> cx, cy;
    for (double t = -8; t <= 98; t += 2) {
        cx.push_back(at_angle(t, 1).first);
        cy.push_back(at_angle(t, 1).second);
    }
    c.axhline(0, color("#cccccc"), lw(1));
    c.axvline(0, color("#cccccc"), lw(1));
    c.plot(cx, cy, color(GREY), ls("--"), lw(1.3));
    const Point ua = (1 / length(A)) * A, uc = (1 / length(C)) * C;
    vector_arrow(c, {0, 0}, uc, GREEN);
    c.arrow({0, 0}, ua, color(ORANGE), lw(5), shrink(0));
    vector_arrow(c, {0, 0}, ua, BLUE);
    c.plot({ua.first, uc.first}, {ua.second, uc.second}, color(RED), lw(1.8));
    c.text(0.86, 0.62, "A and B", fontsize(11.5), color(BLUE), bold(), va("center"));
    c.text(0.04, 1.07, "C", ha("center"), fontsize(11.5), color(GREEN), bold());
    c.text(0.34, 0.68, f("{:.2f}", length(minus(ua, uc))), ha("center"), fontsize(11), color(RED), va("center"));
    std::vector<double> ax_, ay_;
    for (double t = 36.87; t <= 90; t += 1) {
        ax_.push_back(at_angle(t, 0.3).first);
        ay_.push_back(at_angle(t, 0.3).second);
    }
    c.plot(ax_, ay_, color(DARK), lw(1.3));
    c.text(0.16, 0.38, "53°", ha("center"), va("center"), fontsize(11));
    c.set_xlim(-0.25, 1.35);
    c.set_ylim(-0.42, 1.38);
    c.axis_off();
    c.set_aspect_equal();
    c.set_title("All scaled to length 1", bold());
    save(fig, "cosine");
}

// ---------------------------------------------------------------- 9. projection

void fig_projection() {
    const Point e{0.6, 0.8}, g{5, 0}, along = product(g, e) * e, across = minus(g, along);
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.08, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-0.6, 11.4);
    a.set_ylim(-3.6, 4.4);
    a.axis_off();
    a.text(0, 3.3, "How much of e is in g?", fontsize(11.5), va("center"));
    a.text(5.2, 3.3, f("g · e = 5 · 0.6 + 0 · 0.8 = {:g}", product(g, e)), fontsize(12.5), va("center"), color(BLUE),
           bold());
    const double top = 1.3, mid = 0.4;
    column(a, 1.0, top, {g.first, g.second}, DARK, PALE_GREY);
    a.text(1.0, top + 0.2, "g", ha("center"), fontsize(12), bold());
    sign(a, 2.4, mid, "=");
    column(a, 3.8, top, {along.first, along.second}, BLUE, PALE_BLUE);
    a.text(3.8, top + 0.2, "3 · e", ha("center"), fontsize(12), color(BLUE), bold());
    sign(a, 5.2, mid, "+");
    column(a, 6.6, top, {across.first, across.second}, RED, PALE_RED);
    a.text(6.6, top + 0.2, "the rest", ha("center"), fontsize(12), color(RED), bold());
    a.text(1.0, -1.0, f("length {:g}", length(g)), ha("center"), fontsize(11.5));
    a.text(3.8, -1.0, f("length {:g}", length(along)), ha("center"), fontsize(11.5), color(BLUE));
    a.text(6.6, -1.0, f("length {:g}", length(across)), ha("center"), fontsize(11.5), color(RED));
    a.text(0, -2.2, "Right angle?  (3.2, −2.4) · e = 1.92 − 1.92 = 0", fontsize(11.5), va("center"));
    a.text(0, -3.1, "Pythagoras:  3² + 4² = 5²", fontsize(11.5), va("center"));
    a.set_title(LIST, bold());

    Axes& b = *ax[1];
    b.axhline(0, color("#dddddd"), lw(1));
    b.axvline(0, color("#dddddd"), lw(1));
    b.plot({-0.6, 3.42}, {-0.8, 4.56}, color(GREY), lw(1.2));
    for (const double t : {1.0, 5.0}) {
        const Point q = t * e;
        b.plot({q.first, g.first}, {q.second, g.second}, color("#bbbbbb"), ls("--"), lw(1.4));
        b.plot({q.first}, {q.second}, "o", color("#999999"), ms(7), zorder(3));
    }
    b.text(2.45, 0.24, f("{:.2f}", length(minus(g, 1.0 * e))), ha("center"), va("center"), fontsize(11), color(GREY),
           bbox("white", "none", 0.15));
    b.text(4.35, 1.95, f("{:.2f}", length(minus(g, 5.0 * e))), ha("center"), va("center"), fontsize(11), color(GREY),
           bbox("white", "none", 0.15));
    b.arrow({0, 0}, g, color(DARK), lw(2.6), shrink(0));
    vector_arrow(b, {0, 0}, along, BLUE);
    vector_arrow(b, along, g, RED);
    right_angle(b, along, -1.0 * e, across, 0.28);
    b.arrow({0, 0}, e, color("black"), lw(4), shrink(0), ms(13), zorder(3));
    b.text(0.28, 0.95, "e", ha("center"), fontsize(13), bold());
    b.text(1.0, 2.1, "3 along e", ha("right"), fontsize(12), color(BLUE), bold());
    b.text(3.62, 1.32, "4 across", ha("center"), fontsize(12), color(RED), bold(), rotation(-37));
    b.text(5.1, 0, "g", va("center"), fontsize(13), bold());
    b.text(3.5, 4.35, "the line of e", fontsize(10.5), color(GREY), va("center"));
    b.set_xlim(-0.9, 5.9);
    b.set_ylim(-0.95, 4.7);
    b.axis_off();
    b.set_aspect_equal();
    b.set_title(ARROW, bold());
    save(fig, "projection");
}

// ---------------------------------------------------------------- 10. the border of a neuron

void fig_border() {
    const Point w{3, 4}, p{4, 2};
    const double bias = -10, left = -1.5, right = 7.2, low = -1.5, high = 4.8;
    Figure fig(8.6, 5);
    Axes& ax = fig.axes();
    const auto y_on = [&](double x, double score) { return (score - bias - w.first * x) / w.second; };
    const auto x_on = [&](double y, double score) { return (score - bias - w.second * y) / w.first; };
    /// The part of the line "score = s" inside the picture, from its left end to its right end.
    const auto ends = [&](double s) {
        const Point a = y_on(left, s) > high ? Point{x_on(high, s), high} : Point{left, y_on(left, s)},
                    b = y_on(right, s) < low ? Point{x_on(low, s), low} : Point{right, y_on(right, s)};
        return std::pair(a, b);
    };
    const auto [a, b] = ends(0);
    ax.polygon({a, b, {right, low}, {right, high}, {left, high}}, fc("#eef7ee"), ec("none"), zorder(0.3));
    ax.polygon({a, b, {left, low}}, fc("#fdf0f0"), ec("none"), zorder(0.3));
    ax.plot({left, right}, {0, 0}, color("#cccccc"), lw(1));
    ax.plot({0, 0}, {low, high}, color("#cccccc"), lw(1));
    for (const auto& [score, c, width] :
         std::vector<std::tuple<double, std::string, double>>{{-10, RED, 1.3}, {0, DARK, 2.6}, {10, GREEN, 1.3}}) {
        const auto [from, to] = ends(score);
        ax.plot({from.first, to.first}, {from.second, to.second}, color(c), lw(width), ls(score == 0 ? "-" : "--"));
    }
    vector_arrow(ax, {0, 0}, w, BLUE);
    ax.text(3.12, 4.1, "w = (3, 4)", fontsize(12), color(BLUE), bold());
    const Point foot = minus(p, 2 * Point{0.6, 0.8});
    ax.plot({foot.first, p.first}, {foot.second, p.second}, color(ORANGE), lw(2.6));
    ax.plot({p.first}, {p.second}, "o", color(ORANGE), ms(9), zorder(4));
    right_angle(ax, foot, {0.6, 0.8}, {-0.8, 0.6}, 0.22);
    ax.text(4.1, 2.5,
            f("(4, 2): score {:g},\ndistance {:g} / {:g} = {:g}", product(w, p) + bias, product(w, p) + bias, length(w),
              (product(w, p) + bias) / length(w)),
            va("center"), fontsize(11), color(ORANGE), bold());
    ax.text(6.05, 0.75, "score 10", fontsize(10.5), color(GREEN));
    ax.text(4.55, -0.75, "score 0: the border", fontsize(10.5), bold());
    ax.text(2.1, low + 0.12, "score −10", fontsize(10.5), color(RED));
    ax.text(-1.4, 4.45, "+ side", fontsize(11), color(GREEN));
    ax.text(-1.4, low + 0.12, "− side", fontsize(11), color(RED));
    ax.set_xlim(left, right);
    ax.set_ylim(low, high);
    ax.set_aspect_equal();
    ax.axis_off();
    ax.set_title("A neuron draws one straight border, at a right angle to its weights", bold());
    save(fig, "border");
}

// ---------------------------------------------------------------- 11. random angles

void fig_random_angles() {
    Figure fig(12, 3.1);
    auto ax = fig.subplots(1, 4);
    int k = 0;
    for (const i64 n : {2, 10, 100, 1000}) {
        Axes& a = *ax[k++];
        const std::vector<double> cosines = vectors::random_cosines(1, n, 200000);
        std::vector<double> x, y;
        for (double t = 0; t <= 180; t += 2) {
            x.push_back(at_angle(t, 1).first);
            y.push_back(at_angle(t, 1).second);
        }
        a.plot(x, y, color("#cccccc"), lw(1));
        for (std::size_t i = 0; i < 120; ++i) {
            const Point tip = at_angle(vectors::degrees(cosines[i]), 1);
            a.plot({0, tip.first}, {0, tip.second}, color(BLUE), lw(1), alpha(0.45));
        }
        a.arrow({0, 0}, {1.12, 0}, color(ORANGE), lw(2.6), shrink(0));
        a.text(-1.02, -0.13, "180°", ha("center"), fontsize(10), color(GREY));
        a.text(0, 1.06, "90°", ha("center"), fontsize(10), color(GREY));
        a.text(0.62, -0.17, "your arrow", ha("center"), fontsize(10), color(ORANGE));
        const double most = vectors::angle_range(cosines);
        a.text(0, -0.42, f("90% between {:.0f}° and {:.0f}°", 90 - most, 90 + most), ha("center"), fontsize(11.5),
               bold());
        a.set_xlim(-1.2, 1.2);
        a.set_ylim(-0.5, 1.2);
        a.axis_off();
        a.set_aspect_equal();
        a.set_title(f("{:,} dimensions", n), bold());
    }
    save(fig, "random_angles");
}

// ---------------------------------------------------------------- 12. distances

void fig_random_distances() {
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 2);
    Generator rng(0);
    const std::vector<i64> dims = {2, 10, 100, 1000};
    for (int panel = 0; panel < 2; ++panel) {
        Axes& a = *ax[panel];
        a.plot({1, 1}, {-0.5, 3.4}, color("#cccccc"), lw(1));
        for (std::size_t r = 0; r < dims.size(); ++r) {
            const std::vector<double> d = vectors::typical_distances(1, dims[r], 1000, panel ? 20 : 0, 0.3);
            const auto [lo, hi] = std::minmax_element(d.begin(), d.end());
            const double mid = average(d), y = 3 - static_cast<double>(r);
            std::vector<double> x, h;
            for (std::size_t i = 0; i < 200; ++i) {
                x.push_back(d[i] / mid);
                h.push_back(y + rng.uniform(-0.24, 0.24));
            }  // 200 of the 1,000 are enough to see it
            a.scatter(x, h, color(BLUE), ms(3.5), alpha(0.45));
            a.plot({*lo / mid}, {y}, "o", color(GREEN), ms(9), zorder(4));
            a.plot({*hi / mid}, {y}, "o", color(RED), ms(9), zorder(4));
            a.text(3.52, y, f("{:.1f} ×", *hi / *lo), ha("right"), va("center"), fontsize(12), bold());
        }
        a.plot({0}, {3.75}, "o", color(GREEN), ms(8));
        a.text(0.07, 3.75, "nearest", va("center"), fontsize(10.5), color(GREEN));
        a.plot({0.72}, {3.75}, "o", color(RED), ms(8));
        a.text(0.79, 3.75, "farthest", va("center"), fontsize(10.5), color(RED));
        a.text(3.52, 3.75, "farthest : nearest", ha("right"), va("center"), fontsize(10.5));
        a.set_yticks({3, 2, 1, 0}, {"n = 2", "n = 10", "n = 100", "n = 1,000"});
        a.set_xlim(-0.08, 3.6);
        a.set_ylim(-0.5, 4.05);
        a.set_xticks({0, 0.5, 1, 1.5, 2, 2.5, 3});
        a.set_xlabel("distance from the query (the average distance is 1)");
        a.set_title(panel ? "Points in 20 groups" : "Random points without groups", bold());
    }
    save(fig, "random_distances");
}

// ---------------------------------------------------------------- 13. random projection

void fig_random_projection() {
    Figure fig(11.5, 4.5);
    auto ax = fig.subplots(1, 2);
    Generator rng(1);
    const i64 n = 10000, points = 28;
    ArrD X = randn(rng, {points, n});
    for (i64 i = 0; i < points; ++i)
        X.set_row(
            i, X.row(i) * (0.4 + 1.2 * static_cast<double>(i) / static_cast<double>(points)));  // some near, some far
    Axes& a = *ax[0];
    a.plot({0, 260}, {0, 260}, color(DARK), lw(1.2), ls("--"));
    for (const auto& [k, c] : std::vector<std::pair<i64, std::string>>{{20, ORANGE}, {1000, BLUE}}) {
        const ArrD Y = vectors::random_projection(rng, X, k);
        std::vector<double> before, after;
        for (i64 i = 0; i < points; ++i)
            for (i64 j = 0; j < i; ++j) {
                before.push_back(norm(X.row(i) - X.row(j)));
                after.push_back(norm(Y.row(i) - Y.row(j)));
            }
        a.scatter(before, after, color(c), ms(4), alpha(0.5), label(f("k = {:,} numbers kept", k)));
    }
    a.set_xlim(40, 240);
    a.set_ylim(0, 300);
    a.set_xlabel("true distance (10,000 numbers per point)");
    a.set_ylabel("distance after the projection");
    a.set_title("Distances survive if k is large enough", bold());
    a.legend(loc("upper left"));

    Axes& b = *ax[1];
    std::vector<double> ks, rule;
    for (double k = 5; k <= 1300; k *= 1.2) {
        ks.push_back(k);
        rule.push_back(100 / std::sqrt(2 * k));
    }
    b.plot(ks, rule, color(DARK), ls("--"), lw(1.4), label("rule: 1/√(2k)"));
    // Different sizes, because the three markers lie on top of each other: that is the message.
    for (const auto& [size, c, style, width] : std::vector<std::tuple<i64, std::string, std::string, double>>{
             {100, GREEN, "o", 14}, {1000, ORANGE, "s", 9}, {10000, "#0b2f66", "^", 5}}) {
        const ArrD Z = randn(rng, {30, size});
        std::vector<double> kept, error;
        for (const i64 k : {5, 10, 30, 100, 300, 1000}) {
            if (k > size) continue;
            double e = 0;
            for (int repeat = 0; repeat < 8; ++repeat)
                e += vectors::distance_error(Z, vectors::random_projection(rng, Z, k)) / 8;
            kept.push_back(static_cast<double>(k));
            error.push_back(100 * e);
        }
        b.plot(kept, error, style, color(c), ms(width), label(f("from {:,} numbers", size)));
    }
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_ylim(1.5, 60);
    b.set_xticks({5, 10, 30, 100, 300, 1000}, {"5", "10", "30", "100", "300", "1,000"});
    b.set_yticks({2, 5, 10, 20, 50}, {"2%", "5%", "10%", "20%", "50%"});
    b.set_xlabel("k: numbers kept");
    b.set_ylabel("typical error of a distance");
    b.set_title("The error depends on k, not on n", bold());
    b.legend(loc("lower left"));
    save(fig, "random_projection");
}

}  // namespace

int main() {
    fig_fill_the_machine();
    fig_one_hot();
    fig_pythagoras();
    fig_norms();
    fig_dot_product();
    fig_turning();
    fig_law_of_cosines();
    fig_cosine();
    fig_projection();
    fig_border();
    fig_random_angles();
    fig_random_distances();
    fig_random_projection();
    print("13 figures saved to vectors/images/");
}
