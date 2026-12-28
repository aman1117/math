/// Draw the pictures used in geometry/README.md (saved to geometry/images/). Every number in them is
/// computed here.
///
///     ./run geometry/make_figures
#include <cmath>
#include <complex>

#include "common/plot.hpp"
#include "common/random.hpp"
#include "geometry/examples.hpp"
#include "geometry/geo.hpp"

using namespace lab;
using namespace lab::plot;
using namespace geometry;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  DARK = "#333333", PURPLE = "#7b3fa0";
const std::string PALE_BLUE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#dcefdc", PALE_RED = "#f9dcdc",
                  LINE = "#cccccc";

void save(Figure& fig, const std::string& name) { fig.save("geometry/images/" + name + ".svg"); }

Point P(Vec2 v) { return {v.x, v.y}; }
/// -0.5 -> "−0.5" (with a real minus sign).
std::string number(double x, int decimals = 2) {
    const double r = round_to(x, decimals);
    return (r < 0 ? "−" : "") + f("{:g}", std::abs(r));
}
/// Points on a circle from one angle to another (degrees).
std::pair<Vec, Vec> arc(double from, double to, double radius, Vec2 centre = {}) {
    std::pair<Vec, Vec> out;
    const int steps = std::max(2, static_cast<int>(std::abs(to - from) / 2));
    for (int k = 0; k <= steps; ++k) {
        const Vec2 p = centre + at_angle(radians(from + (to - from) * k / steps), radius);
        out.first.push_back(p.x);
        out.second.push_back(p.y);
    }
    return out;
}
template <class... O>
void draw_arc(Axes& ax, double from, double to, double radius, Vec2 centre, const O&... o) {
    const auto [x, y] = arc(from, to, radius, centre);
    ax.plot(x, y, o...);
}
/// An arrow whose tip ends exactly at the point.
template <class... O>
void vector_arrow(Axes& ax, Vec2 from, Vec2 to, const std::string& c, const O&... o) {
    ax.arrow(P(from), P(to), color(c), shrink(0), o...);
}
/// A straight piece of line.
template <class... O>
void line(Axes& ax, Vec2 a, Vec2 b, const O&... o) {
    ax.plot({a.x, b.x}, {a.y, b.y}, o...);
}
/// A small square that marks a right angle at p, with sides along the directions u and v.
void right_angle(Axes& ax, Vec2 p, Vec2 u, Vec2 v, double size) {
    const Vec2 a = (size / length(u)) * u, b = (size / length(v)) * v;
    ax.plot({p.x + a.x, p.x + a.x + b.x, p.x + b.x}, {p.y + a.y, p.y + a.y + b.y, p.y + b.y}, color(GREY), lw(1.2));
}
std::vector<Point> shape(const Polygon& p) {
    std::vector<Point> out;
    for (const Vec2 v : p) out.push_back(P(v));
    return out;
}
void clean(Axes& ax, double x0, double x1, double y0, double y1) {
    ax.set_xlim(x0, x1);
    ax.set_ylim(y0, y1);
    ax.axis_off();
    ax.set_aspect_equal();
}

// ---------------------------------------------------------------- 1. sine and cosine

void fig_circle() {
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1, 1.55}});
    Axes& a = *ax[0];
    line(a, {0, 0}, {1.18, 0}, color(LINE), lw(1.2));
    line(a, {0, 0}, {0, 1.15}, color(LINE), lw(1.2));
    draw_arc(a, 0, 90, 1, {}, color(GREY), lw(1.4));
    draw_arc(a, 0, 30, 1, {}, color(GREEN), lw(4));
    const Vec2 tip = at_angle(radians(30));
    vector_arrow(a, {0, 0}, at_angle(radians(60)), "#bbbbbb", lw(1.8));
    vector_arrow(a, {0, 0}, {0, 1}, "#bbbbbb", lw(1.8));
    line(a, {0, 0}, {tip.x, 0}, color(BLUE), lw(4.5));
    line(a, {tip.x, 0}, tip, color(ORANGE), lw(4.5));
    vector_arrow(a, {0, 0}, tip, DARK, lw(2.4));
    right_angle(a, {tip.x, 0}, {-1, 0}, {0, 1}, 0.05);
    draw_arc(a, 0, 30, 0.22, {}, color(DARK), lw(1.2));
    a.text(0.24, 0.04, "30°", fontsize(11));
    a.text(0.4, -0.05, f("cos 30° = {:.2f} to the right", tip.x), ha("center"), va("top"), fontsize(11.5), color(BLUE),
           bold());
    a.text(tip.x - 0.03, 0.13, f("sin 30° = {:g} up", tip.y), ha("right"), va("center"), fontsize(11.5), color(ORANGE),
           bold());
    a.text(0.37, 0.3, "length 1", ha("center"), rotation(30), fontsize(10.5));
    a.text(1.02, 0.28, f("arc: {:.2f} long,\nthe angle in radians", radians(30)), va("center"), fontsize(10.5),
           color(GREEN), bold());
    a.text(0.53, 0.9, "60°", fontsize(10.5), color(GREY));
    a.text(0.03, 1.04, "90°", fontsize(10.5), color(GREY));
    clean(a, -0.08, 1.62, -0.18, 1.16);
    a.set_title("A step of length 1 in the direction 30°", bold());

    Axes& b = *ax[1];
    Vec t, s, c;
    for (double d = 0; d <= 720; d += 3) {
        t.push_back(d);
        s.push_back(std::sin(radians(d)));
        c.push_back(std::cos(radians(d)));
    }
    b.axhline(0, color(LINE), lw(1.2));
    b.axvspan(360, 720, fc("#f7f7f7"), ec("none"), zorder(0.1));
    b.plot(t, c, color(BLUE), lw(2.2));
    b.plot(t, s, color(ORANGE), lw(2.2));
    b.plot({30.0}, {tip.x}, "o", color(BLUE), ms(8), zorder(4));
    b.plot({30.0}, {tip.y}, "o", color(ORANGE), ms(8), zorder(4));
    b.text(4, 1.4, "cosine: how far to the right", fontsize(11), color(BLUE), bold(), va("center"));
    b.text(74, 1.15, "sine: how far up", fontsize(11), color(ORANGE), bold(), va("center"));
    b.text(540, 1.4, "second time around: the same again", ha("center"), fontsize(10.5), color(GREY), va("center"));
    b.set_xlim(0, 720);
    b.set_ylim(-1.15, 1.55);
    b.set_xticks({0, 90, 180, 270, 360, 450, 540, 630, 720},
                 {"0°\n0", "90°\nπ/2", "180°\nπ", "270°\n3π/2", "360°\n2π", "450°", "540°\n3π", "630°", "720°\n4π"});
    b.set_yticks({-1, -0.5, 0, 0.5, 1}, {"−1", "−0.5", "0", "0.5", "1"});
    b.set_xlabel("angle (degrees, and radians below)");
    b.set_title("The tip of the arrow, while the angle grows", bold());
    save(fig, "circle");
}

// ---------------------------------------------------------------- 2. positions as the hands of clocks

const std::vector<double> SPEEDS = {40, 10, 2};  // degrees per position

/// The point (sin, cos): like the hand of a real clock, it starts at the top and turns to the right.
void clock_face(Axes& ax, Vec2 centre, double speed, int p, int q) {
    draw_arc(ax, 0, 360, 1, centre, color(GREY), lw(1.2));
    for (int hour = 0; hour < 12; ++hour)
        line(ax, centre + at_angle(radians(30 * hour), 0.92), centre + at_angle(radians(30 * hour), 1), color(GREY),
             lw(hour % 3 ? 1 : 2));
    const auto hand = [&](int position, const std::string& c) {
        vector_arrow(ax, centre, centre + at_angle(radians(90 - speed * position), 0.9), c, lw(2.4));
    };
    draw_arc(ax, 90 - speed * p, 90 - speed * q, 0.45, centre, color(RED), lw(2.4));
    hand(p, BLUE);
    hand(q, ORANGE);
}

void fig_clock_hands() {
    Figure fig(12, 5.2);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.5, 1}});
    Axes& a = *ax[0];
    const std::vector<std::pair<int, int>> rows = {{3, 5}, {103, 105}};
    for (std::size_t r = 0; r < rows.size(); ++r)
        for (std::size_t k = 0; k < SPEEDS.size(); ++k) {
            const Vec2 centre{2.6 * static_cast<double>(k), -2.75 * static_cast<double>(r)};
            clock_face(a, centre, SPEEDS[k], rows[r].first, rows[r].second);
            a.text(centre.x, centre.y - 1.22, f("{:g}° apart", SPEEDS[k] * 2), ha("center"), va("center"), fontsize(11),
                   color(RED), bold());
        }
    for (std::size_t k = 0; k < SPEEDS.size(); ++k)
        a.text(2.6 * static_cast<double>(k), 1.3, f("{:g}° per position", SPEEDS[k]), ha("center"), va("center"),
               fontsize(11), bold());
    for (std::size_t r = 0; r < rows.size(); ++r) {
        const double y = -2.75 * static_cast<double>(r);
        a.text(-1.35, y + 0.2, f("position {}", rows[r].first), ha("right"), va("center"), fontsize(11.5), color(BLUE),
               bold());
        a.text(-1.35, y - 0.2, f("position {}", rows[r].second), ha("right"), va("center"), fontsize(11.5),
               color(ORANGE), bold());
    }
    clean(a, -3.3, 6.4, -4.2, 1.5);
    a.set_title("Every pair of numbers is the hand of a clock", bold());

    Axes& b = *ax[1];
    const i64 n = 48;
    ArrD m({n, n});
    for (i64 i = 0; i < n; ++i)
        for (i64 j = 0; j < n; ++j)
            for (const double speed : SPEEDS) m(i, j) += std::cos(radians(speed * static_cast<double>(i - j)));
    b.imshow(m, cmap("RdBu_r"), vmin(-3), vmax(3));
    b.colorbar("dot product");
    b.set_xticks({0, 10, 20, 30, 40});
    b.set_yticks({0, 10, 20, 30, 40});
    b.set_xlabel("position q");
    b.set_ylabel("position p");
    b.set_title("Dot product of two positions", bold());
    save(fig, "clock_hands");
}

// ---------------------------------------------------------------- 3. quarter turns: the RoPE score

const Vec2 QUERY{2, 1}, KEY{1, 4};

void fig_quarter_turns() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 4, {.width_ratios = {1, 1, 1, 1.12}});
    const std::vector<std::pair<int, int>> places = {{1, 2}, {2, 3}, {1, 3}};
    for (std::size_t k = 0; k < places.size(); ++k) {
        Axes& a = *ax[k];
        const auto [m, n] = places[k];
        const Vec2 q = turned(QUERY, m * PI / 2), v = turned(KEY, n * PI / 2);
        line(a, {-4.6, 0}, {4.6, 0}, color(LINE), lw(1));
        line(a, {0, -4.6}, {0, 4.6}, color(LINE), lw(1));
        vector_arrow(a, {0, 0}, QUERY, "#b9cdec", lw(1.8));
        vector_arrow(a, {0, 0}, KEY, "#f0cfa9", lw(1.8));
        vector_arrow(a, {0, 0}, q, BLUE, lw(2.6));
        vector_arrow(a, {0, 0}, v, ORANGE, lw(2.6));
        if (k == 0) {
            a.text(QUERY.x + 0.2, QUERY.y + 0.3, "q", fontsize(12), color("#8fa9d4"), bold());
            a.text(KEY.x + 0.35, KEY.y - 0.4, "k", fontsize(12), color("#dba765"), bold());
        }
        a.text(0, -5.5, f("query at {}, key at {}", m, n), ha("center"), va("center"), fontsize(11.5), bold());
        a.text(0, -6.5, f("score {}", number(dot(q, v))), ha("center"), va("center"), fontsize(13),
               color(k == 2 ? PURPLE : GREEN), bold());
        clean(a, -4.7, 4.7, -7, 4.7);
        a.set_title(f("{} apart", n - m), bold());
    }
    Axes& b = *ax[3];
    ArrD score({6, 6});
    for (i64 m = 0; m < 6; ++m)
        for (i64 n = 0; n < 6; ++n)
            score(m, n) = std::round(
                dot(turned(QUERY, static_cast<double>(m) * PI / 2), turned(KEY, static_cast<double>(n) * PI / 2)));
    b.imshow(score, cmap("RdBu_r"), vmin(-9), vmax(9), cell_text(0), fontsize(11));
    b.set_xlabel("position of the key");
    b.set_ylabel("position of the query");
    b.set_title("All scores", bold());
    save(fig, "quarter_turns");
}

// ---------------------------------------------------------------- 4. where the turning formula comes from

void fig_turn() {
    const double angle = radians(35);
    const Vec2 ex = at_angle(angle), ey = turned({0, 1}, angle), p{2, 1}, q = turned(p, angle);
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[k];
        const Vec2 u = k ? ex : Vec2{1, 0}, v = k ? ey : Vec2{0, 1}, end = k ? q : p;
        for (int i = 0; i <= 2; ++i) {  // the squared paper turns with the arrow
            line(a, static_cast<double>(i) * u + -0.4 * v, static_cast<double>(i) * u + 1.4 * v, color("#dddddd"),
                 lw(1));
            if (i <= 1)
                line(a, static_cast<double>(i) * v + -0.4 * u, static_cast<double>(i) * v + 2.4 * u, color("#dddddd"),
                     lw(1));
        }
        line(a, 2.0 * u, end, color(ORANGE), lw(1.6), ls("--"));
        line(a, v, end, color(BLUE), lw(1.6), ls("--"));
        vector_arrow(a, {0, 0}, 2.0 * u, "#8fb0e3", lw(2));
        vector_arrow(a, {0, 0}, u, BLUE, lw(3.4));
        vector_arrow(a, {0, 0}, v, ORANGE, lw(3.4));
        vector_arrow(a, {0, 0}, end, DARK, lw(2.4));
        if (k == 0) {
            a.text(0.5, -0.12, "(1, 0)", ha("center"), va("top"), fontsize(11.5), color(BLUE), bold());
            a.text(-0.08, 0.6, "(0, 1)", ha("right"), va("center"), fontsize(11.5), color(ORANGE), bold());
            a.text(2.08, 1.05, "(2, 1)", va("center"), fontsize(12), bold());
        } else {
            draw_arc(a, 0, 35, 0.55, {}, color(DARK), lw(1.3));
            line(a, {0, 0}, {1.2, 0}, color(GREY), lw(1), ls(":"));
            a.text(0.62, 0.15, "θ", fontsize(13));
            a.text(1.02, 0.42, "(cos θ, sin θ)", fontsize(11.5), va("center"), color(BLUE), bold());
            a.text(-0.66, 0.9, "(−sin θ, cos θ)", ha("right"), va("center"), fontsize(11.5), color(ORANGE), bold());
            a.text(q.x + 0.08, q.y + 0.06, "2 · blue + 1 · orange", va("center"), fontsize(12), bold());
        }
        clean(a, k ? -1.9 : -1.3, k ? 2.9 : 3.5, k ? -0.55 : -0.8, k ? 2.35 : 2.1);
        a.set_title(k ? "after the turn: the same recipe" : "before: 2 · blue + 1 · orange", bold());
    }
    save(fig, "turn");
}

// ---------------------------------------------------------------- 5. Euler: many small steps at a right angle

void fig_euler() {
    using C = std::complex<double>;
    const double angle = PI / 2;
    Figure fig(11, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec2 z = at_angle(radians(25)), step = 0.35 * Vec2{-z.y, z.x};
    draw_arc(a, -8, 100, 1, {}, color(LINE), lw(1.4));
    line(a, {-0.1, 0}, {1.2, 0}, color(LINE), lw(1));
    line(a, {0, -0.1}, {0, 1.2}, color(LINE), lw(1));
    vector_arrow(a, {0, 0}, z, BLUE, lw(2.6));
    vector_arrow(a, z, z + step, RED, lw(2.6));
    vector_arrow(a, {0, 0}, z + step, DARK, lw(1.8));
    right_angle(a, z, -1.0 * z, step, 0.06);
    a.text(0.5, 0.12, "z", fontsize(14), color(BLUE), bold());
    a.text(0.9, 0.62, "j · t · z:\na small step at\na right angle", fontsize(11.5), va("center"), color(RED), bold());
    a.text(0.3, 0.42, "(1 + j · t) · z", ha("center"), rotation(44), fontsize(11.5));
    clean(a, -0.15, 1.5, -0.12, 1.2);
    a.set_title("Multiplying by 1 + j · t is almost a turn by t", bold());

    Axes& b = *ax[1];
    draw_arc(b, 0, 90, 1, {}, color("#dddddd"), lw(7));
    line(b, {0, 0}, {1.3, 0}, color(LINE), lw(1));
    line(b, {0, 0}, {0, 1.75}, color(LINE), lw(1));
    const std::vector<std::tuple<int, std::string, Vec2>> runs = {
        {2, ORANGE, {0.06, 0.02}}, {4, PURPLE, {0.07, 0.03}}, {16, GREEN, {0.07, 0.05}}, {200, BLUE, {0.07, -0.17}}};
    for (const auto& [n, c, move] : runs) {
        Vec x = {1}, y = {0};
        C w = 1;
        for (int k = 0; k < n; ++k) {
            w *= C(1, angle / n);
            x.push_back(w.real());
            y.push_back(w.imag());
        }
        b.plot(x, y, color(c), lw(2));
        if (n <= 16) b.plot(x, y, "o", color(c), ms(n < 10 ? 6 : 4));
        b.plot({w.real()}, {w.imag()}, "o", color(c), ms(8), zorder(4));
        b.text(w.real() + move.x, w.imag() + move.y, f("{} steps", n), va("center"), fontsize(11), color(c), bold());
    }
    b.text(0.4, 0.45, "the circle\nwith radius 1", ha("center"), va("center"), fontsize(10.5), color(GREY));
    clean(b, -0.75, 1.4, -0.08, 1.85);
    b.set_title("A quarter turn in n steps: (1 + j · θ/n)ⁿ", bold());
    save(fig, "euler");
}

// ---------------------------------------------------------------- 6. two mirrors make a half turn

void fig_mirrors() {
    Figure fig(11.5, 3.2);
    Axes& ax = fig.axes();
    const auto grid = [&](double left, const std::function<int(int, int)>& value, const std::string& text,
                          const std::string& edge, const std::string& fill) {
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) {
                ax.rect(left + c, 2 - r, 1, 1, fc(value(r, c) % 4 == 1 && value(r, c) != 5 ? fill : "white"), ec(edge),
                        lw(1.5));
                ax.text(left + c + 0.5, 2.5 - r, f("{}", value(r, c)), ha("center"), va("center"), fontsize(13),
                        bold());
            }
        ax.text(left + 1.5, -0.45, text, ha("center"), va("top"), fontsize(11.5), color(edge), bold());
    };
    grid(0, [](int r, int c) { return 3 * r + c + 1; }, "the kernel", BLUE, PALE_BLUE);
    grid(5.2, [](int r, int c) { return 3 * r + (2 - c) + 1; }, "mirrored: left ↔ right", ORANGE, PALE_ORANGE);
    grid(10.4, [](int r, int c) { return 3 * (2 - r) + (2 - c) + 1; }, "and top ↔ bottom", GREEN, PALE_GREEN);
    for (const double x : {3.35, 8.55}) ax.arrow({x, 1.5}, {x + 1.5, 1.5}, color(DARK), lw(1.8), shrink(0));
    ax.arrow({1.5, 3.2}, {11.9, 3.2}, color(GREEN), lw(1.8), shrink(0), curve(-0.16));
    ax.text(6.7, 4.35, "the same as one turn by 180°", ha("center"), va("center"), fontsize(11.5), color(GREEN),
            bold());
    for (int k = 0; k < 3; ++k) {  // a stroke, seen through the same mirrors
        const double x = 15.6 + 2.3 * k;
        const std::string c = k == 0 ? BLUE : k == 1 ? ORANGE : GREEN;
        ax.rect(x - 0.75, 0.75, 1.5, 1.5, fc("white"), ec(LINE), lw(1.2));
        line(ax, {x - 0.5, k == 1 ? 2.0 : 1.0}, {x + 0.5, k == 1 ? 1.0 : 2.0}, color(c), lw(6));
        ax.text(x, 0.45,
                k == 0   ? "a stroke"
                : k == 1 ? "one mirror"
                         : "two mirrors",
                ha("center"), va("top"), fontsize(11), color(c), bold());
    }
    ax.set_xlim(-0.3, 21.3);
    ax.set_ylim(-1.2, 4.7);
    ax.axis_off();
    ax.set_aspect_equal();
    save(fig, "mirrors");
}

// ---------------------------------------------------------------- 7. latitude

void fig_latitude() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1, 1.45}});
    Axes& a = *ax[0];
    const double phi = radians(city("Paris").lat);
    const Vec2 paris = at_angle(phi);
    draw_arc(a, 0, 360, 1, {}, color(DARK), lw(1.6));
    line(a, {0, -1.12}, {0, 1.18}, color(GREY), lw(1.2), ls("--"));
    line(a, {-1, 0}, {1, 0}, color(GREY), lw(1.4));
    line(a, {-paris.x, paris.y}, {0, paris.y}, color("#f0cfa9"), lw(2.4));
    draw_arc(a, 0, degrees(phi), 0.24, {}, color(DARK), lw(1.3));
    vector_arrow(a, {0, 0}, paris, BLUE, lw(2.4));
    line(a, {0, paris.y}, paris, color(ORANGE), lw(4));
    right_angle(a, {0, paris.y}, {1, 0}, {0, -1}, 0.07);
    a.plot({paris.x}, {paris.y}, "o", color(RED), ms(9), zorder(4));
    a.text(paris.x + 0.06, paris.y + 0.08, "Paris", fontsize(12), color(RED), bold());
    a.text(0.27, 0.1, "φ = 48.86°", fontsize(11), va("center"));
    a.text(0.44, 0.34, "R", fontsize(13), color(BLUE), bold(), ha("center"));
    a.text(0.09, paris.y - 0.09, "R · cos φ", va("center"), fontsize(12), color(ORANGE), bold());
    a.text(-0.5, -0.05, "equator", ha("center"), va("top"), fontsize(10.5), color(GREY));
    a.text(0.03, 1.2, "north pole", fontsize(10.5), color(GREY), va("center"));
    clean(a, -1.08, 1.3, -1.12, 1.28);
    a.set_title("The Earth, cut from pole to pole", bold());

    Axes& b = *ax[1];
    const double height = 180 / std::pow(2, 15) * EQUATOR_KM / 360 * 1000;  // metres; a geohash cell with 6 characters
    double x = 0;
    for (const char* name : {"Singapore", "Cairo", "Paris", "Helsinki", "Tromso"}) {
        const City& c = city(name);
        const double width = 2 * height * std::cos(radians(c.lat));
        const bool here = c.name == "Paris";
        b.rect(x, 0, width, height, fc(here ? PALE_RED : PALE_BLUE), ec(here ? RED : BLUE), lw(1.8));
        b.text(x + width / 2, height + 60, f("{:,.0f} m", width), ha("center"), fontsize(12), color(here ? RED : BLUE),
               bold());
        b.text(x + width / 2, -60, f("{}\n{:.1f}°", c.name == "Tromso" ? "Tromsø" : c.name, c.lat), ha("center"),
               va("top"), fontsize(11), color(here ? RED : DARK));
        x += width + 170;
    }
    b.arrow({-90, 0}, {-90, height}, color(GREY), arrowstyle("<->"), lw(1.4), shrink(0));
    b.text(-130, height / 2, f("{:,.0f} m", height), ha("right"), va("center"), fontsize(11), color(GREY));
    b.set_xlim(-560, x - 100);
    b.set_ylim(-420, height + 200);
    b.axis_off();
    b.set_aspect_equal();
    b.set_title("The same map cell (0.011° by 0.0055°) in five cities, drawn to scale", bold());
    save(fig, "latitude");
}

// ---------------------------------------------------------------- 8. the globe and the flat map

struct Vec3 {
    double x = 0, y = 0, z = 0;
};
Vec3 on_globe(double lat, double lng) {
    return {std::cos(radians(lat)) * std::cos(radians(lng)), std::cos(radians(lat)) * std::sin(radians(lng)),
            std::sin(radians(lat))};
}

/// The globe as seen from far away, with one place in the middle.
class View {
  public:
    View(double lat, double lng) : lat_(radians(lat)), lng_(radians(lng)) {}
    bool visible(double lat, double lng) const {
        return std::sin(lat_) * std::sin(radians(lat)) +
                   std::cos(lat_) * std::cos(radians(lat)) * std::cos(radians(lng) - lng_) >
               0;
    }
    Vec2 at(double lat, double lng) const {
        const double p = radians(lat), l = radians(lng) - lng_;
        return {std::cos(p) * std::sin(l), std::cos(lat_) * std::sin(p) - std::sin(lat_) * std::cos(p) * std::cos(l)};
    }
    /// A path on the globe, only where it is on the front side.
    template <class... O>
    void path(Axes& ax, const std::vector<std::pair<double, double>>& places, const O&... o) const {
        Vec x, y;
        const auto flush = [&] {
            if (x.size() > 1) ax.plot(x, y, o...);
            x.clear();
            y.clear();
        };
        for (const auto& [lat, lng] : places) {
            if (!visible(lat, lng)) {
                flush();
                continue;
            }
            const Vec2 p = at(lat, lng);
            x.push_back(p.x);
            y.push_back(p.y);
        }
        flush();
    }

  private:
    double lat_, lng_;
};

/// Places on the shortest way between two cities (latitude, longitude).
std::vector<std::pair<double, double>> shortest_way(const City& a, const City& b) {
    const Vec3 u = on_globe(a.lat, a.lng), v = on_globe(b.lat, b.lng);
    const double angle = great_circle_km(a, b) / EARTH_KM;
    std::vector<std::pair<double, double>> out;
    for (int k = 0; k <= 60; ++k) {
        const double t = k / 60.0, s = std::sin((1 - t) * angle) / std::sin(angle),
                     w = std::sin(t * angle) / std::sin(angle);
        const Vec3 p{s * u.x + w * v.x, s * u.y + w * v.y, s * u.z + w * v.z};
        out.push_back({degrees(std::asin(p.z)), degrees(std::atan2(p.y, p.x))});
    }
    return out;
}

void fig_globe() {
    const City paris = city("Paris"), vancouver = city("Vancouver");
    const auto blue = shortest_way(paris, vancouver);
    std::vector<std::pair<double, double>> orange;
    for (int k = 0; k <= 60; ++k)
        orange.push_back(
            {paris.lat + (vancouver.lat - paris.lat) * k / 60, paris.lng + (vancouver.lng - paris.lng) * k / 60});
    Figure fig(12, 4.9);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.5, 1}});
    Axes& a = *ax[0];
    const auto draw = [&](const std::vector<std::pair<double, double>>& way, const std::string& c, double width) {
        Vec x, y;
        for (const auto& [lat, lng] : way) {
            x.push_back(lng);
            y.push_back(lat);
        }
        a.plot(x, y, color(c), lw(width));
    };
    a.grid(true);
    draw(orange, ORANGE, 2.6);
    draw(blue, BLUE, 2.6);
    for (const City& c : {paris, vancouver}) a.plot({c.lng}, {c.lat}, "o", color(RED), ms(9), zorder(4));
    a.text(paris.lng + 3, paris.lat - 1, "Paris", fontsize(12), color(RED), bold(), va("center"));
    a.text(vancouver.lng - 3, vancouver.lat - 1, "Vancouver", ha("right"), fontsize(12), color(RED), bold(),
           va("center"));
    a.text(-60, 45.6, f("straight on the map: {:,.0f} km", flat_km(paris, vancouver)), ha("center"), va("center"),
           fontsize(11.5), color(ORANGE), bold());
    a.text(-60, 71.6, f("shortest way: {:,.0f} km", great_circle_km(paris, vancouver)), ha("center"), va("center"),
           fontsize(11.5), color(BLUE), bold());
    a.set_xlim(-160, 30);
    a.set_ylim(30, 80);
    a.set_xticks({-150, -120, -90, -60, -30, 0, 30}, {"150° W", "120° W", "90° W", "60° W", "30° W", "0°", "30° E"});
    a.set_yticks({30, 45, 60, 75}, {"30° N", "45° N", "60° N", "75° N"});
    a.set_title("On a flat map", bold());

    Axes& b = *ax[1];
    const View view(52, -60);
    b.circle(0, 0, 1, fc("#f4f8fd"), ec(DARK), lw(1.5), zorder(0.2));
    for (int lat = -60; lat <= 75; lat += 15) {
        std::vector<std::pair<double, double>> ring;
        for (int lng = -180; lng <= 180; lng += 3) ring.push_back({lat, lng});
        view.path(b, ring, color(lat == 0 ? GREY : LINE), lw(lat == 0 ? 1.4 : 0.8));
    }
    for (int lng = -180; lng < 180; lng += 30) {
        std::vector<std::pair<double, double>> half;
        for (int lat = -90; lat <= 90; lat += 3) half.push_back({lat, lng});
        view.path(b, half, color(LINE), lw(0.8));
    }
    view.path(b, orange, color(ORANGE), lw(2.6));
    view.path(b, blue, color(BLUE), lw(2.6));
    for (const City& c : {paris, vancouver}) {
        const Vec2 p = view.at(c.lat, c.lng);
        b.plot({p.x}, {p.y}, "o", color(RED), ms(9), zorder(4));
        b.text(p.x + (c.name == "Paris" ? 0.06 : 0.03), p.y + 0.1, c.name, ha("center"), va("center"), fontsize(12),
               color(RED), bold());
    }
    const Vec2 pole = view.at(90, 0);
    b.plot({pole.x}, {pole.y}, "o", color(DARK), ms(5), zorder(4));
    b.text(pole.x, pole.y + 0.07, "north pole", ha("center"), fontsize(10.5), bbox("#f4f8fd", "none", 0.1));
    clean(b, -1.15, 1.25, -1.05, 1.1);
    b.set_title("On the globe", bold());
    save(fig, "globe");
}

// ---------------------------------------------------------------- 9. every two bits choose a quarter

std::string bits_of(i64 key, int count) {
    std::string s;
    for (int b = count - 1; b >= 0; --b) s += key >> b & 1 ? '1' : '0';
    return s;
}

void fig_quadrants() {
    const Cell target{5, 3};
    const i64 key = z_key(target, 3);
    Figure fig(12, 5);
    auto ax = fig.subplots(1, 3);
    for (int level = 1; level <= 3; ++level) {
        Axes& a = *ax[static_cast<std::size_t>(level - 1)];
        const int cells = 1 << level;
        const double side = 8.0 / cells;
        const i64 prefix = key >> (2 * (3 - level)), first = prefix << (2 * (3 - level)),
                  last = first + (i64{1} << (2 * (3 - level))) - 1;
        for (int y = 0; y < cells; ++y)
            for (int x = 0; x < cells; ++x) {
                const i64 k = z_key({x, y}, level);
                const bool on = k == prefix, family = level > 1 && k >> 2 == prefix >> 2;
                a.rect(x * side, y * side, side, side,
                       fc(on       ? PALE_ORANGE
                          : family ? "#fdf6ee"
                                   : "white"),
                       ec(on ? ORANGE : GREY), lw(on ? 2.4 : 0.9), zorder(on ? 2 : 1));
                if (level < 3)
                    a.text((x + 0.5) * side, (y + 0.5) * side, bits_of(k, 2 * level), ha("center"), va("center"),
                           fontsize(level == 1 ? 15 : 11.5), color(on ? ORANGE : GREY), bold());
            }
        if (level == 3)
            a.text(target.x + 0.5, target.y + 1.5, bits_of(key, 6), ha("center"), va("center"), fontsize(12),
                   color(ORANGE), bold(), bbox("white", "none", 0.2));
        if (level > 1) a.rect(4, 0, 4, 4, fc("none"), ec(ORANGE), lw(1.4), ls("--"), zorder(2.5));
        // The list of all 64 keys, as one strip.
        a.rect(0, -1.9, 8, 0.7, fc("white"), ec(GREY), lw(1));
        a.rect(static_cast<double>(first) / 8, -1.9, static_cast<double>(last - first + 1) / 8, 0.7, fc(ORANGE),
               ec(ORANGE), lw(1));
        a.text(0, -2.45, "0", ha("center"), va("center"), fontsize(10), color(GREY));
        a.text(8, -2.45, "63", ha("center"), va("center"), fontsize(10), color(GREY));
        a.text(static_cast<double>(first + last + 1) / 16, -2.45,
               first == last ? f("{}", first) : f("{} to {}", first, last), ha("center"), va("center"), fontsize(11.5),
               color(ORANGE), bold());
        clean(a, -0.3, 8.3, -2.9, 8.2);
        a.set_title(level == 1   ? "2 bits: which quarter?"
                    : level == 2 ? "2 more: which quarter of it?"
                                 : "2 more: one cell",
                    bold());
    }
    save(fig, "quadrants");
}

// ---------------------------------------------------------------- 10. the two curves and a query

void fig_curves() {
    const Cell corner{2, 1};
    const int side = 3, bits = 3;
    Figure fig(11.5, 6.3);
    fig.grid(2, 2, {.height_ratios = {6.5, 1}});
    const std::vector<std::tuple<std::string, Curve, Cell (*)(i64, int), std::string>> curves = {
        {"Z-order", z_key, z_cell, ORANGE}, {"Hilbert", hilbert_key, hilbert_cell, BLUE}};
    for (int k = 0; k < 2; ++k) {
        const auto& [name, key, cell_of, c] = curves[static_cast<std::size_t>(k)];
        Axes& a = fig.cell(0, k);
        Vec x, y;
        for (i64 i = 0; i < 64; ++i) {
            const Cell at = cell_of(i, bits);
            x.push_back(at.x + 0.5);
            y.push_back(at.y + 0.5);
        }
        for (int row = 0; row < 8; ++row)
            for (int col = 0; col < 8; ++col) {
                const bool in = col >= corner.x && col < corner.x + side && row >= corner.y && row < corner.y + side;
                a.rect(col, row, 1, 1, fc(in ? "#fbdcdc" : "white"), ec("#dddddd"), lw(0.8), zorder(0.5));
                a.text(col + 0.07, row + 0.08, f("{}", key({col, row}, bits)), fontsize(9),
                       color(in ? RED : "#999999"));
            }
        a.plot(x, y, color(c), lw(2.2));
        a.plot({x[0]}, {y[0]}, "o", color(GREEN), ms(9), zorder(4));
        a.plot({x[63]}, {y[63]}, "s", color(DARK), ms(8), zorder(4));
        a.rect(corner.x, corner.y, side, side, fc("none"), ec(RED), lw(2.6), zorder(3));
        clean(a, -0.1, 8.1, -0.1, 8.1);
        const auto ranges = key_ranges(key, corner, side, side, bits);
        a.set_title(f("{}: the square needs {} ranges", name, ranges.size()), bold());
        Axes& s = fig.cell(1, k);
        s.rect(0, 0, 64, 1, fc("white"), ec(GREY), lw(1));
        std::vector<std::string> names;
        for (const auto& [lo, hi] : ranges) {
            s.rect(static_cast<double>(lo), 0, static_cast<double>(hi - lo + 1), 1, fc(RED), ec("none"));
            names.push_back(lo == hi ? f("{}", lo) : f("{}–{}", lo, hi));
        }
        s.text(32, -0.45, join(names, "   |   "), ha("center"), va("top"), fontsize(11.5), color(RED), bold());
        s.set_xlim(-0.8, 64.8);
        s.set_ylim(-1.5, 1.3);
        s.axis_off();
        s.set_title("all 64 keys in order", fontsize(10.5));
    }
    save(fig, "curves");
}

// ---------------------------------------------------------------- 11. how many ranges?

void fig_ranges() {
    const int bits = 8;
    Figure fig(11.5, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    // The steps of the Z-order curve, by length (counted along the columns and rows).
    std::vector<int> count(9, 0);  // the exponent j of the length 2^j
    Cell before;
    for (i64 key = 1; key < i64{1} << (2 * bits); ++key) {
        const Cell c = z_cell(key, bits);
        ++count[static_cast<std::size_t>(std::lround(std::log2(std::abs(c.x - before.x) + std::abs(c.y - before.y))))];
        before = c;
    }
    std::vector<std::string> names;
    Vec share, part;
    double average_step = 0;
    for (std::size_t j = 0; j < 6; ++j) {
        const double s = static_cast<double>(count[j]) / static_cast<double>((1 << (2 * bits)) - 1),
                     long_ = std::pow(2, static_cast<double>(j));
        names.push_back(f("{:g}", long_));
        share.push_back(100 * s);
        part.push_back(s * long_);
    }
    for (std::size_t j = 0; j < count.size(); ++j)
        average_step += static_cast<double>(count[j]) / static_cast<double>((1 << (2 * bits)) - 1) *
                        std::pow(2, static_cast<double>(j));
    a.bar(names, share, 0.7, color(ORANGE));
    for (std::size_t j = 0; j < 6; ++j)
        a.text(static_cast<double>(j), share[j] + 1.5, share[j] < 1 ? f("{:.1f}%", share[j]) : f("{:.0f}%", share[j]),
               ha("center"), fontsize(11));
    a.set_ylim(0, 60);
    a.set_yticks({0, 20, 40, 60}, {"0", "20%", "40%", "60%"});
    a.set_xlabel("length of a step, counted along columns and rows");
    a.set_ylabel("share of all steps");
    a.text(5.45, 50, f("average step: {:.2f}\n(Hilbert: always 1)", average_step), ha("right"), va("center"),
           fontsize(12), bold());
    a.set_title("Z-order: half of the steps are jumps", bold());

    Axes& b = *ax[1];
    Vec q, z, h, one, two;
    for (const int side : {1, 2, 3, 4, 6, 8, 12, 16, 20, 24, 28, 32}) {
        q.push_back(side);
        one.push_back(side);
        two.push_back(2 * side);
        z.push_back(average_ranges(z_cell, side, bits));
        h.push_back(average_ranges(hilbert_cell, side, bits));
    }
    b.plot(q, two, color(GREY), ls("--"), lw(1.3));
    b.plot(q, one, color(GREY), ls("--"), lw(1.3));
    b.plot(q, z, "o-", color(ORANGE), lw(2), ms(6));
    b.plot(q, h, "o-", color(BLUE), lw(2), ms(6));
    b.text(21, 48, "Z-order: almost 2q", ha("right"), fontsize(12), color(ORANGE), bold());
    b.text(23, 14, "Hilbert: q", fontsize(12), color(BLUE), bold());
    b.set_xlim(0, 33);
    b.set_ylim(0, 66);
    b.set_xticks({0, 8, 16, 24, 32});
    b.set_xlabel("side q of the square, in cells");
    b.set_ylabel("key ranges, on average");
    b.set_title("Key ranges for a q × q square", bold());
    save(fig, "ranges");
}

// ---------------------------------------------------------------- 12. a fixed grid and a quadtree

void fig_quadtree() {
    const std::vector<Vec2> points = three_towns();
    Vec x, y;
    for (const Vec2 p : points) {
        x.push_back(p.x);
        y.push_back(p.y);
    }
    Figure fig(11, 5.4);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        const std::vector<Box> boxes = k ? quadtree(points, {0, 0, 100, 100}, 16) : equal_squares(12);
        i64 fullest = 0, empty = 0;
        for (const Box& b : boxes) {
            const i64 n = points_in(points, b);
            fullest = std::max(fullest, n);
            empty += n == 0;
            a.rect(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0, fc(n > 16 ? "#fbdcdc" : "white"), ec(GREY), lw(0.8),
                   zorder(0.5));
        }
        a.scatter(x, y, color(k ? GREEN : BLUE), ms(2.6));
        clean(a, -1, 101, -1, 101);
        a.set_title(k ? f("Quadtree: {} cells, none has more than 16 points", boxes.size())
                      : f("Fixed grid: {} cells, the fullest has {} points", boxes.size(), fullest),
                    bold(), fontsize(12));
        a.text(50, -5,
               k ? "small cells in town, large cells in the country"
                 : f("red: more than 16 points; {} cells are empty", empty),
               ha("center"), va("top"), fontsize(11), color(DARK));
    }
    save(fig, "quadtree");
}

// ---------------------------------------------------------------- 13. inside or outside?

const Polygon ZONE = {{0, 0}, {6, 0}, {6, 2}, {2, 2}, {2, 5}, {0, 5}};  // kilometres, the L-shaped zone of the README

void fig_inside() {
    Figure fig(12.4, 4.7);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.75, 1}});
    Axes& a = *ax[0];
    a.polygon(shape(ZONE), fc(PALE_BLUE), ec(BLUE), lw(2.2), zorder(1));
    a.rect(0, 0, 6, 5, fc("none"), ec(GREY), lw(1.5), ls("--"), zorder(1.5));
    const std::vector<std::tuple<std::string, Vec2, std::string>> places = {
        {"A", {1, 4}, GREEN}, {"B", {4, 3}, RED}, {"C", {7, 1.75}, RED}, {"D", {-1, 0.8}, RED}};
    for (const auto& [name, p, c] : places) {
        const int n = crossings(ZONE, p);
        if (name != "C") {
            a.arrow(P(p), {7.9, p.y}, color(c), lw(1.6), shrink(0));
            for (std::size_t i = 0; i < ZONE.size(); ++i) {
                const Vec2 u = ZONE[i], v = ZONE[(i + 1) % ZONE.size()];
                if (u.x == v.x && u.x > p.x && std::min(u.y, v.y) < p.y && p.y < std::max(u.y, v.y))
                    a.plot({u.x}, {p.y}, "x", color(DARK), ms(9), mew(2.4), zorder(4));
            }
        }
        a.plot({p.x}, {p.y}, "o", color(c), ms(10), zorder(5));
        a.text(p.x, p.y + 0.3, name, ha("center"), fontsize(13), color(c), bold());
        a.text(8.1, p.y,
               name == "C" ? "outside the box: no walk needed"
                           : f("{} crossing{}: {}", n, n == 1 ? "" : "s", n % 2 ? "inside" : "outside"),
               va("center"), fontsize(11), color(c), bold());
    }
    a.text(3, 5.18, "the box around the zone", ha("center"), fontsize(10.5), color(GREY));
    clean(a, -1.5, 13, -0.4, 5.7);
    a.set_title("Walk to the right and count the borders you cross", bold());

    Axes& b = *ax[1];
    const Polygon town = {{0.7, 1.1}, {3.6, 0.4}, {6.4, 1.5}, {7.4, 4.4},
                          {5.2, 4.1}, {4.6, 6.6}, {2.3, 7.3}, {1.6, 4.4}};
    std::vector<std::vector<int>> cell(8, std::vector<int>(8, 0));  // 0 outside, 1 on the border, 2 inside
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            cell[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = inside(town, {c + 0.5, r + 0.5}) ? 2 : 0;
    for (std::size_t i = 0; i < town.size(); ++i)
        for (int k = 0; k < 4000; ++k) {
            const Vec2 p = town[i] + (k / 4000.0) * (town[(i + 1) % town.size()] - town[i]);
            cell[static_cast<std::size_t>(p.y)][static_cast<std::size_t>(p.x)] = 1;
        }
    int whole = 0, border = 0;
    for (std::size_t r = 0; r < 8; ++r)
        for (std::size_t c = 0; c < 8; ++c) {
            const int kind = cell[r][c];
            whole += kind == 2;
            border += kind == 1;
            b.rect(static_cast<double>(c), static_cast<double>(r), 1, 1,
                   fc(kind == 2   ? "#bfe0bf"
                      : kind == 1 ? "#fbe7b8"
                                  : "white"),
                   ec("#c4c4c4"), lw(0.9), zorder(0.5));
        }
    b.polygon(shape(town), fc("none"), ec(BLUE), lw(2.4), zorder(2));
    b.text(4, -0.35, f("green: {} cells, certainly inside", whole), ha("center"), va("top"), fontsize(11), color(GREEN),
           bold());
    b.text(4, -0.95, f("yellow: {} cells, here the exact test decides", border), ha("center"), va("top"), fontsize(11),
           color("#a87400"), bold());
    clean(b, -0.2, 8.2, -1.6, 8.1);
    b.set_title("Cells of a map as a first filter", bold());
    save(fig, "inside");
}

// ---------------------------------------------------------------- 14. covering a circle with cells

void fig_cover() {
    Figure fig(12, 4.7);
    auto ax = fig.subplots(1, 3);
    const Vec2 user{0.62,
                    0.35};  // in the middle cell of the first picture, whose cells are as wide as the circle's radius
    for (int k = 0; k < 3; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        const int fine = 1 << k;  // cells per radius
        const double c = 1.0 / fine;
        int used = 0;
        for (int r = -fine; r < 2 * fine; ++r)
            for (int s = -fine; s < 2 * fine; ++s) {
                const Box cell{s * c, r * c, (s + 1) * c, (r + 1) * c};
                const bool on = k == 0 || distance(cell, user) < 1;
                used += on;
                a.rect(cell.x0, cell.y0, c, c, fc(on ? PALE_ORANGE : "white"), ec(on ? ORANGE : LINE),
                       lw(on ? 1.2 : 0.8), zorder(on ? 1 : 0.5));
            }
        a.circle(user.x, user.y, 1, fc("none"), ec(BLUE), lw(2.4), zorder(3));
        a.plot({user.x}, {user.y}, "o", color(BLUE), ms(7), zorder(4));
        if (k == 0) {
            line(a, user, user + at_angle(radians(150)), color(BLUE), lw(1.6), zorder(3));
            a.text(0.17, 0.66, "r", fontsize(13), color(BLUE), bold());
        }
        a.text(0.5, -1.15, f("{} cells to read, {:.1f} × the area of the circle", used, used * c * c / PI),
               ha("center"), va("top"), fontsize(11), bold());
        clean(a, -1.08, 2.08, -1.5, 2.05);
        a.set_title(k == 0 ? "cells of side r: always 3 × 3" : k == 1 ? "side r/2" : "side r/4", bold());
    }
    save(fig, "cover");
}

// ---------------------------------------------------------------- 15. hexagons

Polygon hexagon(Vec2 centre, double side) {
    Polygon p;
    for (int k = 0; k < 6; ++k) p.push_back(centre + at_angle(radians(30 + 60 * k), side));
    return p;
}

void fig_hexagons() {
    Figure fig(12.4, 4.2);
    auto ax = fig.subplots(1, 4, {.width_ratios = {1, 1, 1.15, 1.05}});
    Axes& a = *ax[0];
    for (int r = -1; r <= 1; ++r)
        for (int c = -1; c <= 1; ++c)
            a.rect(c - 0.5, r - 0.5, 1, 1, fc(r == 0 && c == 0 ? PALE_BLUE : "white"), ec(GREY), lw(1.1));
    for (int r = -1; r <= 1; ++r)
        for (int c = -1; c <= 1; ++c)
            if (r != 0 || c != 0) vector_arrow(a, {0, 0}, {0.92 * c, 0.92 * r}, r * c == 0 ? BLUE : ORANGE, lw(1.8));
    a.text(0, -1.78, "4 neighbours at 1, 4 at √2 = 1.41", ha("center"), va("center"), fontsize(10.5), bold());
    clean(a, -1.6, 1.6, -1.95, 1.6);
    a.set_title("Squares", bold());

    Axes& b = *ax[1];
    const double side = 1 / std::sqrt(3.0);  // then the centres are 1 apart
    b.polygon(shape(hexagon({0, 0}, side)), fc(PALE_BLUE), ec(GREY), lw(1.1));
    for (int k = 0; k < 6; ++k)
        b.polygon(shape(hexagon(at_angle(radians(60 * k)), side)), fc("white"), ec(GREY), lw(1.1));
    for (int k = 0; k < 6; ++k) vector_arrow(b, {0, 0}, at_angle(radians(60 * k), 0.92), BLUE, lw(1.8));
    b.text(0, -1.78, "6 neighbours, all at 1", ha("center"), va("center"), fontsize(10.5), bold());
    clean(b, -1.6, 1.6, -1.95, 1.6);
    b.set_title("Hexagons", bold());

    Axes& c = *ax[2];
    const std::vector<std::string> fill = {"#8fb0e3", "#c4d7f3", "#e8f0fb"};
    for (int i = -2; i <= 2; ++i)
        for (int j = -2; j <= 2; ++j) {
            const int ring = std::max({std::abs(i), std::abs(j), std::abs(i + j)});
            if (ring > 2) continue;
            const Vec2 at = static_cast<double>(i) * Vec2{1, 0} + static_cast<double>(j) * at_angle(radians(60));
            c.polygon(shape(hexagon(at, side)), fc(fill[static_cast<std::size_t>(ring)]), ec(GREY), lw(1.1));
            c.text(at.x, at.y, f("{}", ring), ha("center"), va("center"), fontsize(11));
        }
    c.text(0, -2.75, "1 + 6 + 12 = 19 cells", ha("center"), va("center"), fontsize(10.5), bold());
    clean(c, -2.7, 2.7, -3, 2.6);
    c.set_title("Rings 0, 1 and 2", bold());

    Axes& d = *ax[3];
    const auto corner = [&](int sides, double left, const std::string& colour,
                            const std::string& pale) {  // three regular shapes around one corner
        const double inner = 180.0 - 360.0 / sides;
        for (int k = 0; k < 3; ++k) {
            Polygon p = {{left, 0}};
            double way = 90 + k * inner;  // direction of the first edge
            for (int e = 0; e < sides - 1; ++e, way += 360.0 / sides)
                p.push_back(p.back() + at_angle(radians(way), 0.62));
            d.polygon(shape(p), fc(pale), ec(colour), lw(1.6));
        }
    };
    corner(6, 0, BLUE, PALE_BLUE);
    corner(5, 2.55, RED, PALE_RED);
    d.text(0, -1.75, "3 · 120° = 360°", ha("center"), va("center"), fontsize(10.5), color(BLUE), bold());
    d.text(2.55, -1.75, "3 · 108° = 324°", ha("center"), va("center"), fontsize(10.5), color(RED), bold());
    clean(d, -1.3, 3.85, -2, 1.5);
    d.set_title("Pentagons leave a gap", bold());
    save(fig, "hexagons");
}

// ---------------------------------------------------------------- 16. Voronoi cells

/// Random places that are not too close to each other.
std::vector<Vec2> spread_out(Generator& rng, std::size_t count, const Box& frame, double gap) {
    std::vector<Vec2> out;
    while (out.size() < count) {
        const Vec2 p{rng.uniform(frame.x0 + gap / 3, frame.x1 - gap / 3),
                     rng.uniform(frame.y0 + gap / 3, frame.y1 - gap / 3)};
        if (std::all_of(out.begin(), out.end(), [&](Vec2 s) { return length(s - p) > gap; })) out.push_back(p);
    }
    return out;
}
std::size_t nearest_of(const std::vector<Vec2>& v, Vec2 q) {
    return static_cast<std::size_t>(
        std::min_element(v.begin(), v.end(), [&](Vec2 a, Vec2 b) { return length(a - q) < length(b - q); }) -
        v.begin());
}

void fig_voronoi() {
    Generator rng(12);
    const Box frame{0, 0, 10, 7};
    Figure fig(12, 4.9);
    auto ax = fig.subplots(1, 2);

    Axes& a = *ax[0];
    const std::vector<Vec2> sites = spread_out(rng, 11, frame, 1.8), points = spread_out(rng, 130, frame, 0.42);
    // A query whose nearest point lies in another cell, and clearly nearer than the best point of its own cell.
    Vec2 q;
    std::size_t own = 0, true_nearest = 0, best_inside = 0;
    for (int tries = 0; tries < 100000; ++tries) {
        q = {rng.uniform(3, 7), rng.uniform(2, 5)};
        own = nearest_of(sites, q);
        true_nearest = nearest_of(points, q);
        if (nearest_of(sites, points[true_nearest]) == own) continue;
        double least = 1e9;
        for (std::size_t i = 0; i < points.size(); ++i)
            if (nearest_of(sites, points[i]) == own && length(points[i] - q) < least) {
                least = length(points[i] - q);
                best_inside = i;
            }
        if (const double d = length(points[true_nearest] - q); d > 0.42 && least > 1.6 * d) break;
    }
    for (std::size_t i = 0; i < sites.size(); ++i)
        a.polygon(shape(voronoi_cell(sites, i, frame).border), fc(i == own ? PALE_BLUE : "white"), ec(GREY), lw(1.2),
                  zorder(0.5));
    Vec x, y;
    for (const Vec2 p : points) {
        x.push_back(p.x);
        y.push_back(p.y);
    }
    a.scatter(x, y, color("#8a8a8a"), ms(3.6), zorder(1));
    for (const Vec2 s : sites) a.plot({s.x}, {s.y}, "s", color(DARK), ms(7), zorder(2));
    a.circle(q.x, q.y, length(points[true_nearest] - q), fc("none"), ec(GREEN), lw(1.4), ls("--"), zorder(2));
    a.plot({points[true_nearest].x}, {points[true_nearest].y}, "o", color(GREEN), ms(9), zorder(3));
    a.plot({points[best_inside].x}, {points[best_inside].y}, "o", color(BLUE), ms(9), zorder(3));
    a.plot({q.x}, {q.y}, "*", color(RED), ms(14), zorder(4));
    a.text(0, -0.45, "★ query", fontsize(11), color(RED), bold(), va("center"));
    a.text(1.9, -0.45, "● best in its own cell", fontsize(11), color(BLUE), bold(), va("center"));
    a.text(5.7, -0.45, "● the true nearest", fontsize(11), color(GREEN), bold(), va("center"));
    a.text(8.7, -0.45, "■ centre", fontsize(11), color(DARK), bold(), va("center"));
    clean(a, -0.1, 10.1, -0.75, 7.1);
    a.set_title("The nearest point can lie across the border", bold());

    Axes& b = *ax[1];
    const std::vector<Vec2> many = spread_out(rng, 90, frame, 0.6);
    std::vector<VoronoiCell> cells;
    std::vector<std::vector<std::size_t>> neighbours;
    for (std::size_t i = 0; i < many.size(); ++i) {
        cells.push_back(voronoi_cell(many, i, frame));
        neighbours.push_back(cells.back().neighbours);
    }
    const Vec2 goal{8.62, 1.8};
    const std::size_t start = nearest_of(many, {0.4, 6.4});
    const std::vector<std::size_t> path = walk(many, neighbours, start, goal);
    std::vector<bool> seen(many.size(), false);
    seen[start] = true;
    for (const std::size_t i : path)
        for (const std::size_t j : neighbours[i]) seen[j] = true;
    for (std::size_t i = 0; i < many.size(); ++i) {
        b.polygon(shape(cells[i].border), fc(seen[i] ? PALE_BLUE : "white"), ec("#b5b5b5"), lw(0.9), zorder(0.5));
        b.plot({many[i].x}, {many[i].y}, "s", color(seen[i] ? DARK : "#a5a5a5"), ms(4.5), zorder(2));
    }
    for (std::size_t i = 0; i + 1 < path.size(); ++i)
        b.arrow(P(many[path[i]]), P(many[path[i + 1]]), color(BLUE), lw(2.4), ms(12), shrink(3), zorder(3));
    b.plot({goal.x}, {goal.y}, "*", color(RED), ms(14), zorder(4));
    b.text(many[start].x, many[start].y + 0.2, "start", ha("center"), fontsize(11.5), color(BLUE), bold(),
           bbox("white", "none", 0.1, 0.8));
    b.text(0, -0.45, "★ query", fontsize(11), color(RED), bold(), va("center"));
    b.text(1.9, -0.45,
           f("{} steps; it measured only the {} blue cells of {}", path.size() - 1,
             std::count(seen.begin(), seen.end(), true), many.size()),
           fontsize(11), va("center"), color(BLUE), bold());
    clean(b, -0.1, 10.1, -0.75, 7.1);
    b.set_title("Walk to the neighbour that is closest to the query", bold());
    save(fig, "voronoi");
}

// ---------------------------------------------------------------- 17. k-means

void fig_k_means() {
    Generator rng(5);
    Points points;
    for (const Vec2 c : {Vec2{2.2, 2.1}, Vec2{7.4, 2.4}, Vec2{5, 6.2}})
        for (int i = 0; i < 45; ++i)
            points.push_back({c.x + 0.95 * rng.standard_normal(), c.y + 0.85 * rng.standard_normal()});
    Points centres = {{4.4, 7.6}, {5.6, 6.6}, {6.6, 5.4}};  // a bad start: all three in the same corner
    const std::vector<std::string> cs = {BLUE, ORANGE, GREEN};
    std::vector<Groups> rounds = {assign(points, centres)};
    while (rounds.size() < 40) {
        rounds.push_back(assign(points, average_of_each(points, rounds.back())));
        if (rounds.back().owner == rounds[rounds.size() - 2].owner) break;
    }
    const std::size_t last = rounds.size() - 1;
    Figure fig(12.4, 3.9);
    auto ax = fig.subplots(1, 4);
    const std::vector<std::size_t> shown = {0, 1, 2, last};
    for (std::size_t k = 0; k < 4; ++k) {
        Axes& a = *ax[k];
        const Groups& g = rounds[shown[k]];
        for (std::size_t c = 0; c < 3; ++c) {
            Vec x, y;
            for (std::size_t i = 0; i < points.size(); ++i)
                if (g.owner[i] == c) {
                    x.push_back(points[i][0]);
                    y.push_back(points[i][1]);
                }
            a.scatter(x, y, color(cs[c]), ms(3.6), alpha(0.75));
            if (k > 0)
                line(a, {rounds[shown[k] - 1].centres[c][0], rounds[shown[k] - 1].centres[c][1]},
                     {g.centres[c][0], g.centres[c][1]}, color(cs[c]), lw(1.6), ls(":"), zorder(3));
            a.plot({g.centres[c][0]}, {g.centres[c][1]}, "s", color(cs[c]), mec("black"), mew(1.4), ms(10), zorder(4));
        }
        a.text(5, -1.15, f("total: {:,.0f}", g.total), ha("center"), va("center"), fontsize(12.5), bold());
        a.rect(-0.7, -0.6, 11.4, 9.4, fc("none"), ec(LINE), lw(1));
        clean(a, -0.8, 10.8, -1.7, 8.9);
        a.set_title(k == 0 ? "start" : k == 3 ? f("round {}: nothing moves", last) : f("round {}", shown[k]), bold());
    }
    save(fig, "k_means");
}

// ---------------------------------------------------------------- 18. product quantisation

void fig_pieces() {
    const Quantised v = quantised_example();
    const auto point = [](const List& p) { return Vec2{p[0], p[1]}; };
    Figure fig(12.4, 4.3);
    auto ax = fig.subplots(1, 4);
    double table = 0;
    std::vector<std::string> codes;
    for (std::size_t m = 0; m < 4; ++m) {
        const std::size_t id = v.codes[m];
        const Vec2 s = point(v.part(v.stored, m)), q = point(v.part(v.query, m)), c = point(v.typical[m][id]);
        table += dot(q - c, q - c);
        codes.push_back(f("{}", id));
        Axes& a = *ax[m];
        std::vector<Vec2> sites;
        for (const List& p : v.typical[m]) sites.push_back(point(p));
        for (std::size_t i = 0; i < sites.size(); ++i) {
            a.polygon(shape(voronoi_cell(sites, i, {0, 0, 10, 10}).border), fc(i == id ? PALE_ORANGE : "white"),
                      ec("#bdbdbd"), lw(1), zorder(0.5));
            if (i != id)
                a.text(sites[i].x, sites[i].y, f("{}", i), ha("center"), va("center"), fontsize(11), color("#9a9a9a"),
                       bold());
        }
        line(a, q, c, color(RED), lw(2), zorder(1.5));
        a.plot({c.x}, {c.y}, "s", color(ORANGE), ms(9), zorder(3));
        a.plot({s.x}, {s.y}, "o", color(BLUE), ms(8), zorder(4));
        a.plot({q.x}, {q.y}, "*", color(RED), ms(13), zorder(4));
        a.text(5, -0.55, f("code {}", id), ha("center"), va("top"), fontsize(11.5), color(ORANGE), bold());
        a.text(5, -1.6, f("distance² {:.2f}", dot(q - c, q - c)), ha("center"), va("top"), fontsize(11.5), color(RED),
               bold());
        clean(a, -0.2, 10.2, -2.7, 10.1);
        a.set_title(f("numbers {} and {}", 2 * m + 1, 2 * m + 2), bold(), fontsize(12));
    }
    fig.text(0.03, 0.01, f("● stored vector, kept as the codes ({})", join(codes, ", ")), fontsize(12), color(BLUE),
             bold());
    fig.text(0.38, 0.01, "■ typical piece with this code", fontsize(12), color(ORANGE), bold());
    fig.text(0.62, 0.01, "★ query", fontsize(12), color(RED), bold());
    fig.text(0.7, 0.01, f("the four together: {:.1f}, exact: {:.1f}", table, squared_distance(v.stored, v.query)),
             fontsize(12), bold());
    save(fig, "pieces");
}

// ---------------------------------------------------------------- 19. a k-d tree

void fig_k_d_tree() {
    const Points all = cafes();
    const Tree tree = tree_of_cafes(all);
    // A place whose nearest café is not in its own box.
    Generator rng(5);
    List q;
    Found found;
    do {
        q = {rng.uniform(4.5, 8.5), rng.uniform(1.5, 5.5)};
        found = nearest_in(tree, all, q);
    } while (found.opened.size() != 3 || found.squared < 0.36 || found.squared > 1 ||
             std::count(found.opened[0]->points.begin(), found.opened[0]->points.end(), found.best));
    Figure fig(12, 5);
    auto ax = fig.subplots(1, 2);
    std::vector<const Tree*> leaves;
    const std::function<void(const Tree&, int)> cuts = [&](const Tree& t,
                                                           int depth) {  // first cut thick, later cuts thin
        if (t.halves.empty()) return leaves.push_back(&t);
        const Tree& right = t.halves[1];
        const bool upright = right.lo[0] > t.lo[0];
        const Vec2 from{right.lo[0], right.lo[1]},
            to = upright ? Vec2{right.lo[0], right.hi[1]} : Vec2{right.hi[0], right.lo[1]};
        line(*ax[0], from, to,
             color(depth == 0   ? RED
                   : depth == 1 ? ORANGE
                                : GREY),
             lw(depth == 0   ? 4
                : depth == 1 ? 2.8
                             : 1),
             zorder(3 - 0.1 * depth));
        for (const Tree& half : t.halves) cuts(half, depth + 1);
    };
    cuts(tree, 0);
    Vec x, y;
    for (const List& p : all) {
        x.push_back(p[0]);
        y.push_back(p[1]);
    }
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        for (const Tree* leaf : leaves) {
            const bool opened = std::find(found.opened.begin(), found.opened.end(), leaf) != found.opened.end();
            a.rect(leaf->lo[0], leaf->lo[1], leaf->hi[0] - leaf->lo[0], leaf->hi[1] - leaf->lo[1],
                   fc(k && opened ? PALE_BLUE : "white"), ec(k ? "#b5b5b5" : "none"), lw(1), zorder(0.5));
        }
        a.rect(0, 0, 10, 7, fc("none"), ec(GREY), lw(1.2), zorder(1));
        a.scatter(x, y, color(k ? "#8a8a8a" : DARK), ms(3.8), zorder(1.5));
        clean(a, -0.1, 10.1, -0.8, 7.1);
    }
    Axes& a = *ax[0];
    a.text(0, -0.5, "first cut", fontsize(11), color(RED), bold(), va("center"));
    a.text(1.7, -0.5, "second cuts", fontsize(11), color(ORANGE), bold(), va("center"));
    a.text(4, -0.5, f("… until each of the {} boxes holds 4 points", leaves.size()), fontsize(11), va("center"));
    a.set_title("Cut at the middle point: x, then y, then x …", bold());
    Axes& b = *ax[1];
    b.circle(q[0], q[1], std::sqrt(found.squared), fc("none"), ec(GREEN), lw(1.6), ls("--"), zorder(2));
    b.plot({all[found.best][0]}, {all[found.best][1]}, "o", color(GREEN), ms(9), zorder(3));
    b.plot({q[0]}, {q[1]}, "*", color(RED), ms(14), zorder(4));
    b.text(0, -0.5, "★ you", fontsize(11), color(RED), bold(), va("center"));
    b.text(1.3, -0.5, "● nearest café", fontsize(11), color(GREEN), bold(), va("center"));
    b.text(4, -0.5, f("{} boxes opened, {} of {} cafés measured", found.opened.size(), found.compared, all.size()),
           fontsize(11), color(BLUE), bold(), va("center"));
    b.set_title("Open only the boxes that the circle touches", bold());
    save(fig, "k_d_tree");
}

// ---------------------------------------------------------------- 20. rings of cells around you

void fig_rings() {
    Figure fig(10.2, 4.9);
    Axes& a = fig.axes();
    const Vec2 you{0.95, 0.5}, corner{-0.95, 1.95}, ring3{3.1, 0.35};
    const std::vector<std::string> fill = {"#a9c3ec", "#d3e1f6", "#eef3fb", "white"};
    for (int r = -3; r <= 3; ++r)
        for (int c = -3; c <= 3; ++c) {
            const int ring = std::max(std::abs(r), std::abs(c));
            a.rect(c, r, 1, 1, fc(fill[static_cast<std::size_t>(ring)]), ec("#c4c4c4"), lw(0.9), zorder(0.5));
            if (r == -3 || (r == 0 && c == 0) || (std::abs(c) == ring && r == -ring))
                a.text(c + 0.5, r + 0.12, f("{}", ring), ha("center"), fontsize(9.5), color(GREY));
        }
    a.rect(-1, -1, 3, 3, fc("none"), ec(BLUE), lw(2.4), zorder(2));
    a.circle(you.x, you.y, length(corner - you), fc("none"), ec(ORANGE), lw(1.6), ls("--"), zorder(2));
    line(a, you, corner, color(ORANGE), lw(2), zorder(2.5));
    line(a, you, ring3, color(GREEN), lw(2), zorder(2.5));
    a.plot({you.x}, {you.y}, "*", color(RED), ms(16), zorder(4));
    a.plot({corner.x}, {corner.y}, "o", color(ORANGE), ms(10), zorder(4));
    a.plot({ring3.x}, {ring3.y}, "o", color(GREEN), ms(10), zorder(4));
    const double x = 4.4;
    a.text(x, 3.1, "★ you", fontsize(12), color(RED), bold(), va("center"));
    a.text(x, 2.45, f("● found first, in ring 1: {:.2f} cells away", length(corner - you)), fontsize(12), color(ORANGE),
           bold(), va("center"));
    a.text(x, 1.8, f("● nearer, but in ring 3: {:.2f} cells away", length(ring3 - you)), fontsize(12), color(GREEN),
           bold(), va("center"));
    a.text(x, 0.75,
           f("blue frame: rings 0 and 1 are searched.\nIts nearest side is {:.2f} cells away from you,\nso only points "
             "closer than that are certain.",
             2 - you.x),
           fontsize(11.5), color(BLUE), va("center"));
    a.text(x, -0.9,
           "dashed circle: everything inside it is nearer\nthan the orange point. Search on until the\nframe contains "
           "the whole circle.",
           fontsize(11.5), va("center"));
    clean(a, -3.1, 10.4, -3.1, 4.1);
    a.set_title("\"Found one\" is not a reason to stop", bold());
    save(fig, "rings");
}

}  // namespace

int main() {
    fig_circle();
    fig_clock_hands();
    fig_quarter_turns();
    fig_turn();
    fig_euler();
    fig_mirrors();
    fig_latitude();
    fig_globe();
    fig_quadrants();
    fig_curves();
    fig_ranges();
    fig_quadtree();
    fig_inside();
    fig_cover();
    fig_hexagons();
    fig_voronoi();
    fig_k_means();
    fig_pieces();
    fig_k_d_tree();
    fig_rings();
}
