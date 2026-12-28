/// Draw the pictures used in eigen_svd/README.md (saved to eigen_svd/images/). Every number in them is
/// computed here.
///
///     ./run eigen_svd/make_figures
#include "common/plot.hpp"
#include "common/random.hpp"
#include "common/text.hpp"
#include "eigen_svd/by_hand.hpp"
#include "eigen_svd/fine_tune.hpp"

using namespace eigen_svd;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  BLACK = "#1a1a1a";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#d6ecd6", LINE = "#d5d5d5";

/// The matrices of the lessons: the crawler, the memory, the spread and the bowl, the stretch.
const ArrD M = ArrD::of({{2, 2}, {1, 3}}), W = ArrD::of({{0.9, 1}, {0, 0.5}}), S = ArrD::of({{5, 2}, {2, 2}}),
           A = ArrD::of({{1.2, 0.4}, {1.1, 1.2}});
/// Traffic of four months, in thousand requests per second.
const std::vector<double> MONTH = {0, 1, 2, 3}, PEAK = {11, 10, 15, 16};

void save(Figure& fig, const std::string& name) { fig.save("eigen_svd/images/" + name + ".svg"); }

/// "-2" with a real minus sign.
std::string number(double x, const std::string& spec = "{:.4g}") {
    if (std::abs(x) < 1e-9) x = 0;
    return (x < 0 ? "−" : "") + f(spec, std::abs(x));
}
std::string shown(const ArrD& v, const std::string& spec = "{:.4g}") {
    return "(" + number(v[0], spec) + ", " + number(v[1], spec) + ")";
}

Point at(const ArrD& v) { return {v[0], v[1]}; }
const ArrD ZERO = ArrD::of({0, 0});

/// A panel with equal units and light axes through zero.
Axes& plane(Axes& a, double x0, double x1, double y0, double y1) {
    a.set_xlim(x0, x1);
    a.set_ylim(y0, y1);
    a.set_aspect_equal();
    a.axhline(0, color(LINE), lw(1), zorder(0.2));
    a.axvline(0, color(LINE), lw(1), zorder(0.2));
    return a;
}
template <class... O>
void arrow(Axes& a, const ArrD& from, const ArrD& to, const std::string& c, double width, const O&... o) {
    a.arrow(at(from), at(to), color(c), lw(width), shrink(0), arrowstyle("-|>"), o...);
}
/// A long thin line through zero in the direction v.
template <class... O>
void through_zero(Axes& a, const ArrD& v, double length, const std::string& c, const O&... o) {
    const ArrD u = v / norm(v) * length;
    a.plot({-u[0], u[0]}, {-u[1], u[1]}, color(c), lw(1.2), zorder(0.6), o...);
}
/// The curve that the tips of all arrows of length 1 form after the matrix T.
std::pair<Vec, Vec> image_of_circle(const ArrD& T) {
    std::pair<Vec, Vec> out;
    for (int k = 0; k <= 180; ++k) {
        const ArrD p = matmul(T, arrow_at(2 * k));
        out.first.push_back(p[0]);
        out.second.push_back(p[1]);
    }
    return out;
}

// ---------------------------------------------------------------- 1. which arrows are not turned?

void fig_directions() {
    Figure fig(12, 4.9);
    auto ax = fig.subplots(1, 2);
    Axes& a = plane(*ax[0], -1.2, 7.4, -1.7, 4.8);
    const ArrD v1 = ArrD::of({1, 1}), v2 = ArrD::of({2, -1});
    through_zero(a, v1, 20, "#9dc0f0");
    through_zero(a, v2, 20, "#f7bd86");
    for (const ArrD& x : {ArrD::of({3, 0}), ArrD::of({0, 1})}) {
        arrow(a, ZERO, matmul(M, x), GREY, 3);
        arrow(a, ZERO, x, BLACK, 1.8, zorder(3));
    }
    arrow(a, ZERO, matmul(M, v1), BLUE, 3);
    arrow(a, ZERO, v1, BLACK, 1.8, zorder(3));
    arrow(a, ZERO, matmul(M, v2), ORANGE, 4.5);
    arrow(a, ZERO, v2, BLACK, 1.8, zorder(3));
    a.text(3.1, 0.12, "(3, 0)", fontsize(10.5));
    a.text(6.1, 3.0, "becomes\n(6, 3)", va("center"), fontsize(10.5), color(GREY));
    a.text(-0.12, 0.85, "(0, 1)", ha("right"), fontsize(10.5));
    a.text(1.85, 3.25, "becomes\n(2, 3)", ha("right"), va("center"), fontsize(10.5), color(GREY));
    a.text(1.36, 1.09, "(1, 1)", va("center"), fontsize(10.5));
    a.text(4.5, 3.95, "becomes (4, 4):\nthe same line,\n4 times as long", va("center"), fontsize(10.5), color(BLUE),
           bold());
    a.text(2.25, -1.3, "(2, −1) stays (2, −1): factor 1", va("center"), fontsize(10.5), color(ORANGE), bold(),
           bbox("white", "none", 0.1));
    a.set_xlabel("list pages");
    a.set_ylabel("articles");
    a.set_xticks({0, 2, 4, 6});
    a.set_yticks({0, 2, 4});
    a.set_title("Four arrows before (black) and after the matrix");

    Axes& b = *ax[1];
    Vec angle, turn;
    for (double g = -90; g <= 90.001; g += 1) {
        angle.push_back(g);
        turn.push_back(turned_by(M, arrow_at(g)));
    }
    b.axhline(0, color(GREY), lw(1.2));
    b.plot(angle, turn, color(BLACK), lw(2.2));
    const double a1 = 45, a2 = -std::atan2(1, 2) * 180 / std::numbers::pi;
    b.plot({a1}, {turned_by(M, arrow_at(a1))}, "o", color(BLUE), ms(11), zorder(4));
    b.plot({a2}, {turned_by(M, arrow_at(a2))}, "o", color(ORANGE), ms(11), zorder(4));
    b.text(a1 + 4, 7, "direction of (1, 1):\nnot turned", color(BLUE), fontsize(10.5), bold());
    b.text(a2 - 5, 7, "direction of (2, −1):\nnot turned", ha("right"), color(ORANGE), fontsize(10.5), bold());
    for (const double g : {0.0, 90.0}) b.plot({g}, {turned_by(M, arrow_at(g))}, "o", color(GREY), ms(8), zorder(4));
    b.text(1, turned_by(M, arrow_at(0)) + 3.5, f("(3, 0): {:.0f}° to the left", turned_by(M, arrow_at(0))),
           fontsize(10), color(GREY));
    b.text(86, turned_by(M, arrow_at(90)) - 4, f("(0, 1): {:.0f}° to the right", -turned_by(M, arrow_at(90))),
           ha("right"), va("top"), fontsize(10), color(GREY));
    b.set_xlim(-92, 94);
    b.set_ylim(-58, 42);
    b.set_xticks({-90, -45, 0, 45, 90}, {"−90°", "−45°", "0°", "45°", "90°"});
    b.set_yticks({-40, -20, 0, 20, 40}, {"−40°", "−20°", "0°", "20°", "40°"});
    b.set_xlabel("direction of the arrow that goes in");
    b.set_ylabel("how far the matrix turns it");
    b.set_title("The turn is 0 in exactly two directions");
    save(fig, "directions");
}

// ---------------------------------------------------------------- 2. split, stretch, put together

void fig_split() {
    Figure fig(12.5, 4.3);
    auto ax = fig.subplots(1, 3);
    const ArrD v1 = ArrD::of({1, 1}), v2 = ArrD::of({2, -1});
    const std::vector<double> size = {3.6, 7.4, 23};
    const std::vector<Vec> tick = {{0, 1, 2, 3}, {0, 2, 4, 6}, {0, 5, 10, 15, 20}};
    for (int n = 0; n < 3; ++n) {
        Axes& a = plane(*ax[static_cast<std::size_t>(n)], -0.06 * size[n], size[n], -0.12 * size[n], 0.9 * size[n]);
        const double grown = std::pow(4, n);
        const ArrD first = v1 * grown, total = first + v2;
        arrow(a, ZERO, total, BLACK, 3.2);
        arrow(a, ZERO, first, BLUE, 3.2);
        arrow(a, first, total, ORANGE, 3.2);
        a.text(first[0] * 0.5 - 0.02 * size[n], first[1] * 0.5 + 0.05 * size[n],
               n == 0 ? "(1, 1)" : f("{:g} · (1, 1)", grown), ha("right"), fontsize(11), color(BLUE), bold());
        a.text(first[0] + (n == 2 ? 1.6 : 1.15), first[1] - (n == 2 ? 0.0 : 0.3), "(2, −1)", fontsize(11),
               color(ORANGE), bold(), va("center"));
        a.text(total[0] - (n == 0 ? 0.6 : -0.012 * size[n]), total[1] - (n == 0 ? 0.05 : 0.025) * size[n], shown(total),
               va("top"), ha(n == 0 ? "center" : "left"), fontsize(11), bold());
        a.set_xticks(tick[n]);
        a.set_yticks(tick[n]);
        a.set_title(n == 0 ? "Start" : n == 1 ? "One level later" : "Two levels later");
        a.set_xlabel("list pages");
        if (n == 0) a.set_ylabel("articles");
    }
    save(fig, "split");
}

// ---------------------------------------------------------------- 3. the long run

void fig_long_run() {
    Figure fig(12.5, 4.7);
    auto ax = fig.subplots(1, 2, {{1.05, 1}, {}, 0.12, 0});
    Axes& a = plane(*ax[0], -0.25, 2.75, -0.55, 1.35);
    arrow(a, ZERO, ArrD::of({2.5, 0}), BLUE, 3);
    arrow(a, ArrD::of({2.5, 0}), ArrD::of({0, 1}), ORANGE, 3);
    ArrD x = ArrD::of({0, 1});
    Vec px, py, length = {1}, bound = {1}, radius = {1}, steps = {0};
    px.push_back(x[0]);
    py.push_back(x[1]);
    const double most = svd(W).S[0];
    for (int n = 1; n <= 59; ++n) {
        x = matmul(W, x);
        px.push_back(x[0]);
        py.push_back(x[1]);
        length.push_back(norm(x));
        steps.push_back(n);
        bound.push_back(std::pow(most, n));
        radius.push_back(std::pow(0.9, n));
    }
    a.plot(px, py, "o-", color(BLACK), lw(1.4), ms(6), zorder(4));
    a.text(0.07, 1.045, "start (0, 1)", fontsize(10.5));
    for (const int n : {1, 2, 3})
        a.text(px[n] - 0.07, py[n] - (n == 3 ? 0.005 : 0.03), f("step {}", n), ha("right"), va("center"),
               fontsize(10.5));
    a.annotate("step 59", {px[59], py[59]}, {0.12, -0.3}, fontsize(10.5), color(GREY), va("center"));
    a.text(1.75, -0.14, "first part: 2.5 · (1, 0)", ha("center"), va("center"), fontsize(10.5), color(BLUE), bold());
    a.text(1.62, 0.62, "second part: −2.5 · (1, −0.4)", ha("left"), va("center"), fontsize(10.5), color(ORANGE),
           bold());
    a.set_xticks({0, 0.5, 1, 1.5, 2, 2.5});
    a.set_yticks({0, 0.5, 1});
    a.set_title("Two long parts cancel at the start");

    Axes& b = *ax[1];
    b.plot(steps, bound, color(RED), lw(1.8), ls("--"));
    b.plot(steps, radius, color(GREEN), lw(1.8), ls(":"));
    b.plot(steps, length, color(BLACK), lw(2.6));
    b.set_yscale("log");
    b.set_ylim(1e-3, 1e3);
    b.set_xlim(0, 60);
    b.text(19.5, 60, f("{:.2f}ⁿ: the largest stretch\nin every single step", most), fontsize(10.5), color(RED),
           ha("left"));
    b.text(30, 0.2, "length of the memory", fontsize(10.5), bold());
    b.text(27, 0.0125, "0.9ⁿ: the largest\neigenvalue", fontsize(10.5), color(GREEN), ha("right"));
    b.set_xlabel("steps n");
    b.set_ylabel("length (log scale)");
    b.set_title("The eigenvalue decides the long run");
    save(fig, "long_run");
}

// ---------------------------------------------------------------- 4. PageRank

void fig_pagerank() {
    const ArrD P = ArrD::of({{0, 0, 1}, {0.5, 0, 0}, {0.5, 1, 0}});
    ArrD x = full({3}, 1.0 / 3);
    std::vector<Vec> share(3);
    Vec click;
    for (int n = 0; n <= 14; ++n) {
        click.push_back(n);
        for (i64 i = 0; i < 3; ++i) share[static_cast<std::size_t>(i)].push_back(x[i]);
        x = pagerank_step(P, x, 0.85);
    }
    for (int n = 0; n < 300; ++n) x = pagerank_step(P, x, 0.85);
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {{1, 1.35}, {}, 0.1, 0});
    Axes& a = *ax[0];
    a.set_xlim(-1.3, 5.3);
    a.set_ylim(-1.35, 3.85);
    a.set_aspect_equal();
    a.axis_off();
    const std::vector<Point> where = {{0, 2.6}, {4, 2.6}, {2, 0}};
    const std::vector<std::string> tone = {BLUE, ORANGE, GREEN}, pale = {PALE, PALE_ORANGE, PALE_GREEN},
                                   name = {"A", "B", "C"};
    const auto radius_of = [&](i64 i) { return 1.55 * std::sqrt(x[i]); };  // area in proportion to the rank
    const auto link = [&](i64 from, i64 to, double bend, const std::string& text, Point label_at) {
        const Point p = where[static_cast<std::size_t>(from)], q = where[static_cast<std::size_t>(to)];
        const double dx = q.first - p.first, dy = q.second - p.second, d = std::hypot(dx, dy);
        const double r0 = radius_of(from) + 0.08, r1 = radius_of(to) + 0.12;
        a.arrow({p.first + dx / d * r0, p.second + dy / d * r0}, {q.first - dx / d * r1, q.second - dy / d * r1},
                color(tone[static_cast<std::size_t>(from)]), lw(2.4), shrink(0), curve(bend), arrowstyle("-|>"));
        a.text(label_at.first, label_at.second, text, ha("center"), va("center"), fontsize(11),
               color(tone[static_cast<std::size_t>(from)]), bold());
    };
    link(0, 1, 0, "½ of A", {2.05, 2.88});
    link(0, 2, 0.28, "½ of A", {0.05, 0.95});
    link(1, 2, 0, "all of B", {3.75, 1.2});
    link(2, 0, 0.28, "all of C", {1.95, 1.75});
    for (i64 i = 0; i < 3; ++i) {
        const auto k = static_cast<std::size_t>(i);
        a.circle(where[k].first, where[k].second, radius_of(i), fc(pale[k]), ec(tone[k]), lw(2), zorder(3));
        a.text(where[k].first, where[k].second, f("{}\n{:.1%}", name[k], x[i]), ha("center"), va("center"),
               fontsize(12), bold(), zorder(4));
    }
    a.set_title("Every click passes the shares along the links");
    Axes& b = *ax[1];
    for (std::size_t k = 0; k < 3; ++k) {
        b.plot(click, share[k], "o-", color(tone[k]), lw(2), ms(5));
        b.text(14.4,
               x[static_cast<i64>(k)] + (k == 0   ? -0.012
                                         : k == 2 ? 0.012
                                                  : 0),
               name[k], va("center"), fontsize(12), bold(), color(tone[k]));
    }
    b.set_xlim(0, 15);
    b.set_ylim(0.1, 0.55);
    b.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    b.set_xlabel("clicks");
    b.set_ylabel("share of the surfer's time");
    b.set_title("After ten clicks the shares hardly change");
    save(fig, "pagerank");
}

// ---------------------------------------------------------------- 5. the direction with the largest spread

void fig_main_axes() {
    const ArrD X = ArrD::of({{-3, -2}, {-1, 0}, {1, 2}, {3, 0}}), v1 = ArrD::of({2, 1}) / std::sqrt(5.0),
               v2 = ArrD::of({1, -2}) / std::sqrt(5.0);
    Figure fig(12, 4.9);
    auto ax = fig.subplots(1, 2, {{1.15, 1}, {}, 0.1, 0});
    Axes& a = plane(*ax[0], -4.3, 4.3, -3, 3);
    through_zero(a, v1, 12, BLUE, lw(2));
    through_zero(a, v2, 12, ORANGE, lw(2));
    for (i64 i = 0; i < 4; ++i) {
        const ArrD p = X.row(i), foot = v1 * dot(p, v1);
        a.plot({p[0], foot[0]}, {p[1], foot[1]}, color(GREY), lw(1.3), ls("--"), zorder(2));
        a.plot({foot[0]}, {foot[1]}, "o", color(BLUE), ms(8), zorder(3));
        a.plot({p[0]}, {p[1]}, "o", color(BLACK), ms(9), zorder(4));
        const bool above = i == 1 || i == 2;
        a.text(p[0] + (i == 0   ? -0.15
                       : i == 1 ? 0.1
                                : 0.15),
               p[1] + (above ? 0.32 : -0.36), shown(p),
               ha(i == 0   ? "center"
                  : i == 1 ? "right"
                           : "left"),
               va("center"), fontsize(10.5), zorder(5));
    }
    a.text(2.55, 1.95, "2x + y\nspread 6", color(BLUE), fontsize(11), bold(), ha("left"));
    a.text(-1.55, 2.3, "x − 2y\nspread 1", color(ORANGE), fontsize(11), bold(), ha("right"));
    a.set_xlabel("first number x");
    a.set_ylabel("second number y");
    a.set_title("Four texts and their shadows on the best direction");
    Axes& b = *ax[1];
    Vec angle, spread;
    for (double g = 0; g <= 180.001; g += 1.5) {
        angle.push_back(g);
        spread.push_back(dot(arrow_at(g), matmul(S, arrow_at(g))));
    }
    b.plot(angle, spread, color(BLACK), lw(2.2));
    const double best = std::atan2(1, 2) * 180 / std::numbers::pi;
    b.plot({best}, {6}, "o", color(BLUE), ms(11), zorder(4));
    b.plot({best + 90}, {1}, "o", color(ORANGE), ms(11), zorder(4));
    b.plot({0, 90}, {5, 2}, "o", color(GREY), ms(8), zorder(4));
    b.text(best + 6, 6.15, "main direction (2, 1): 6", fontsize(10.5), color(BLUE), bold(), va("center"));
    b.text(best + 90, 0.45, "(1, −2): 1", fontsize(10.5), color(ORANGE), bold(), ha("center"), va("center"));
    b.text(5, 4.65, "only x: 5", fontsize(10.5), color(GREY), va("center"));
    b.text(86, 1.75, "only y: 2", fontsize(10.5), color(GREY), ha("right"), va("center"));
    b.arrow({best, 3.2}, {best + 90, 3.2}, color(GREY), arrowstyle("<->"), lw(1.3), shrink(0));
    b.text(best + 45, 3.5, "90°", ha("center"), fontsize(10.5), color(GREY), bbox("white", "none", 0.12));
    b.set_xlim(-4, 184);
    b.set_ylim(0, 7);
    b.set_xticks({0, 45, 90, 135, 180}, {"0°", "45°", "90°", "135°", "180°"});
    b.set_xlabel("direction");
    b.set_ylabel("spread of the four shadows");
    b.set_title("The best and the worst direction are 90° apart");
    save(fig, "main_axes");
}

// ---------------------------------------------------------------- 6. a bowl and a saddle

void fig_bowl() {
    Figure fig(12, 5.2);
    auto ax = fig.subplots(1, 2);
    Vec grid;
    for (double g = -3.6; g <= 3.601; g += 0.1) grid.push_back(g);
    const i64 n = static_cast<i64>(grid.size());
    const ArrD T = ArrD::of({{1, 2}, {2, 1}});  // x² + 4xy + y² = (x, y) T (x, y)
    ArrD bowl({n, n}), saddle({n, n});
    for (i64 i = 0; i < n; ++i)
        for (i64 j = 0; j < n; ++j) {
            const ArrD w = ArrD::of({grid[static_cast<std::size_t>(j)], grid[static_cast<std::size_t>(i)]});
            bowl(i, j) = dot(w, matmul(S, w)) / 2;
            saddle(i, j) = dot(w, matmul(T, w));
        }
    Axes& a = plane(*ax[0], -3.6, 3.6, -3.1, 3.1);
    a.contour(grid, grid, bowl, levels({0.5, 2, 4.5, 8, 12.5, 18, 24.5}), colors({"#b8b8b8"}), lw(1.1));
    through_zero(a, ArrD::of({2, 1}), 12, BLUE, lw(1.8));
    through_zero(a, ArrD::of({1, -2}), 12, ORANGE, lw(1.8));
    ArrD w = ArrD::of({3, -1});
    Vec px = {w[0]}, py = {w[1]};
    for (int k = 0; k < 12; ++k) {
        w -= matmul(S, w) * 0.3;
        px.push_back(w[0]);
        py.push_back(w[1]);
    }
    a.plot(px, py, "o-", color(RED), lw(1.6), ms(5), zorder(4));
    a.text(3.1, -1.35, "start", ha("center"), va("center"), fontsize(10.5), color(RED), bold(),
           bbox("white", "none", 0.08));
    a.text(3.45, 2.2, "steep: 6", ha("right"), va("center"), fontsize(11), color(BLUE), bold(),
           bbox("white", "none", 0.1));
    a.text(-1.62, 2.75, "flat: 1", ha("left"), va("center"), fontsize(11), color(ORANGE), bold(),
           bbox("white", "none", 0.1));
    a.set_xlabel("weight 1");
    a.set_ylabel("weight 2");
    a.set_title("A bowl, and gradient descent with step size 0.3");
    Axes& b = plane(*ax[1], -3.6, 3.6, -3.1, 3.1);
    b.contour(grid, grid, saddle, levels({2, 6, 12, 20, 30}), colors({GREEN}), lw(1.2));
    b.contour(grid, grid, saddle, levels({-20, -12, -6, -2}), colors({RED}), lw(1.2));
    for (const double slope : {-2 + std::sqrt(3.0), -2 - std::sqrt(3.0)})
        b.plot({-4, 4}, {-4 * slope, 4 * slope}, color("#9a9a9a"), lw(1.3), ls("--"));  // height 0: 1 + 4s + s² = 0
    b.text(1.75, 1.75, "up", ha("center"), va("center"), fontsize(12), color(GREEN), bold(),
           bbox("white", "none", 0.15));
    b.text(-1.75, -1.75, "up", ha("center"), va("center"), fontsize(12), color(GREEN), bold(),
           bbox("white", "none", 0.15));
    b.text(1.75, -1.75, "down", ha("center"), va("center"), fontsize(12), color(RED), bold(),
           bbox("white", "none", 0.15));
    b.text(-1.75, 1.75, "down", ha("center"), va("center"), fontsize(12), color(RED), bold(),
           bbox("white", "none", 0.15));
    b.set_xlabel("x");
    b.set_ylabel("y");
    b.set_title("A saddle: x² + 4xy + y²");
    save(fig, "bowl");
}

// ---------------------------------------------------------------- 7. rotate, stretch, rotate

void fig_circle() {
    const SVD s = svd(A);
    const ArrD v1 = ArrD::of({0.8, 0.6}), v2 = ArrD::of({-0.6, 0.8});
    const ArrD Vt = ArrD::of({{0.8, 0.6}, {-0.6, 0.8}}), stretch = ArrD::of({{s.S[0], 0}, {0, s.S[1]}});
    const std::vector<std::pair<std::string, ArrD>> panels = {
        {"All arrows of length 1", eye(2)},
        {"After $V^T$: turned", Vt},
        {"After $\\Sigma$: stretched by 2 and 0.5", matmul(stretch, Vt)},
        {"After $U$: turned again", A}};
    Figure fig(13, 3.9);
    auto ax = fig.subplots(1, 4);
    for (std::size_t k = 0; k < panels.size(); ++k) {
        const ArrD& T = panels[k].second;
        Axes& a = plane(*ax[k], -2.15, 2.15, -2.05, 2.05);
        const auto [px, py] = image_of_circle(T);
        std::vector<Point> shape;
        for (std::size_t i = 0; i < px.size(); ++i) shape.push_back({px[i], py[i]});
        a.polygon(shape, fc("#f1f1f1"), ec(GREY), lw(1.6), zorder(0.5));
        const ArrD p = matmul(T, v1), q = matmul(T, v2);
        arrow(a, ZERO, p, BLUE, 3);
        arrow(a, ZERO, q, ORANGE, 3);
        const std::vector<Point> blue_at = {{1.05, 0.75}, {1.12, 0.22}, {1.3, 0.66}, {1.12, 1.78}},
                                 orange_at = {{-0.98, 1.08}, {0, 1.2}, {0, 0.75}, {-0.6, 0.5}};
        a.text(blue_at[k].first, blue_at[k].second, shown(p), ha(k == 3 ? "right" : "left"), va("center"), fontsize(10),
               color(BLUE), bold(), offset(k == 3 ? -4 : 0, 0));
        a.text(orange_at[k].first, orange_at[k].second, shown(q),
               ha(k == 0   ? "center"
                  : k == 3 ? "right"
                           : "center"),
               va("center"), fontsize(10), color(ORANGE), bold());
        a.set_xticks({-2, -1, 0, 1, 2});
        a.set_yticks({-2, -1, 0, 1, 2});
        a.set_title(panels[k].first, fontsize(12.5));
    }
    save(fig, "circle");
}

// ---------------------------------------------------------------- 8. a week of traffic

/// A made-up week, 7 days × 24 hours: a working-day shape, a weekend shape, a size for every day, and
/// noise.
ArrD week_of_traffic() {
    Generator rng(2);
    const std::vector<double> size = {1.0, 1.05, 1.1, 1.04, 0.95, 0.62, 0.55};
    ArrD week({7, 24});
    for (i64 d = 0; d < 7; ++d)
        for (i64 h = 0; h < 24; ++h) {
            const double t = static_cast<double>(h);
            const auto hump = [&](double centre, double width) {
                return std::exp(-(t - centre) * (t - centre) / (2 * width * width));
            };
            const double working = 0.08 + 0.95 * hump(10.5, 2.4) + 0.8 * hump(15.5, 2.6),
                         weekend = 0.12 + 0.35 * hump(13, 3) + 1.1 * hump(20.5, 2.6);
            week(d, h) = 100 * std::max(0.0, size[static_cast<std::size_t>(d)] * (d < 5 ? working : weekend) +
                                                 0.035 * rng.standard_normal());
        }
    return week;
}

void fig_week() {
    const ArrD week = week_of_traffic(), one = best_copy(week, 1), two = best_copy(week, 2), S7 = svd(week).S;
    const auto left = [&](const ArrD& copy) { return norm(week - copy) / norm(week); };
    const std::vector<std::pair<std::string, ArrD>> panels = {
        {"A week of traffic: 7 days × 24 hours = 168 numbers", week},
        {f("1 direction (31 numbers): {:.0%} of the squares", share_kept(S7, 1)), one},
        {f("2 directions (62 numbers): {:.1%} of the squares", share_kept(S7, 2)), two},
        {f("What 2 directions miss: only noise ({:.0%} of the length)", left(two)), abs(week - two)}};
    Figure fig(12.5, 5.3);
    auto ax = fig.subplots(2, 2);
    const std::vector<std::string> days = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    for (std::size_t k = 0; k < 4; ++k) {
        Axes& a = *ax[k];
        a.imshow(panels[k].second, cmap("Blues"), vmin(0), vmax(135), auto_aspect());
        a.set_yticks({0, 1, 2, 3, 4, 5, 6}, days);
        a.set_xticks({0, 6, 12, 18, 23}, {"0h", "6h", "12h", "18h", "23h"});
        a.set_title(panels[k].first, fontsize(11.5));
    }
    save(fig, "week");
}

// ---------------------------------------------------------------- 9. the rank of an update

void fig_spectrum() {
    const Task task;
    const FineTune tune(task);
    const ArrD update = tune.full_update(), full_S = svd(update).S, needed_S = svd(tune.needed()).S;
    Generator rng(1);
    const ArrD random_S = svd(randn(rng, update.shape())).S;
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Vec index;
    for (i64 i = 1; i <= full_S.size(); ++i) index.push_back(static_cast<double>(i));
    a.plot(index, (random_S / random_S[0]).vec(), color(GREY), lw(2), ls("--"));
    a.plot(index, (full_S / full_S[0]).vec(), "o-", color(BLUE), lw(1.6), ms(4.5));
    a.plot(index, (needed_S / needed_S[0]).vec(), "o-", color(GREEN), lw(1.6), ms(4.5));
    a.text(20, 0.72, "random numbers", fontsize(10.5), color(GREY));
    a.text(9, 0.33, "full update: 4 large ones,\nthen a long tail", fontsize(10.5), color(BLUE), bold());
    a.text(6.2, 0.025, "the change that the task needs: rank 4", fontsize(10.5), color(GREEN), bold());
    a.set_xlabel("singular value number");
    a.set_ylabel("size, compared with the largest");
    a.set_ylim(-0.03, 1.05);
    a.set_xlim(0, 49);
    a.set_title("Singular values of an update of 64 × 48 weights");
    Axes& b = *ax[1];
    const std::vector<i64> ranks = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 40, 48};
    Vec r_at, copy, lora, lora_at;
    for (const i64 r : ranks) {
        r_at.push_back(static_cast<double>(r));
        copy.push_back(tune.error_on_new_data(best_copy(update, r)));
        if (r < 48) {
            lora_at.push_back(static_cast<double>(r));
            lora.push_back(tune.error_on_new_data(tune.lora_update(r)));
        }
    }
    b.axhline(1, color(GREY), ls(":"), lw(1.5));
    b.plot(r_at, copy, "o-", color(BLUE), lw(2), ms(5));
    b.plot(lora_at, lora, "s--", color(ORANGE), lw(1.8), ms(4.5));
    b.plot({4}, {copy[3]}, "o", color(GREEN), ms(12), zorder(2.1));
    b.text(48, 1.035, "nobody can predict the noise: 1.00", ha("right"), fontsize(10.5), color(GREY));
    b.text(5.5, 1.075, "rank 4 is best", fontsize(10.5), color(GREEN), bold(), va("center"));
    b.text(47.5, copy.back() + 0.04, f("full update: {:.2f}", copy.back()), ha("right"), fontsize(10.5), color(BLUE),
           bold());
    b.text(2.3, 1.52, "too few directions", fontsize(10.5), color(GREY));
    b.text(21, 1.3, "LoRA, trained with rank r", fontsize(10.5), color(ORANGE), bold());
    b.text(14, 1.45, "copy of the full update", fontsize(10.5), color(BLUE), ha("center"));
    b.set_xlim(0, 49);
    b.set_ylim(0.95, 1.72);
    b.set_xlabel("rank r");
    b.set_ylabel("error on new examples");
    b.set_title("More directions also learn the noise");
    save(fig, "spectrum");
}

// ---------------------------------------------------------------- 10. the trend line

void fig_trend() {
    const Line best = trend_line(MONTH, PEAK), ends{11, 5.0 / 3}, recent{13, 1};
    Figure fig(12, 5.4);
    auto ax = fig.subplots(1, 2, {{1, 1.5}, {}, 0.1, 0});
    Axes& a = *ax[0];
    const std::vector<double> miss = residuals(best, MONTH, PEAK);
    for (std::size_t i = 0; i < MONTH.size(); ++i) {
        const double r = miss[i], side = std::abs(r), y0 = std::min(PEAK[i], best.at(MONTH[i]));
        if (side < 1e-9) continue;
        a.rect(MONTH[i], y0, side, side, fc(r > 0 ? PALE_GREEN : "#f9d3d3"), ec(r > 0 ? GREEN : RED), lw(1.3),
               alpha(0.85));
        a.text(MONTH[i] + side / 2, y0 + side / 2, f("{:g}", side * side), ha("center"), va("center"), fontsize(12),
               bold(), color(r > 0 ? GREEN : RED), zorder(5));
    }
    a.plot({-0.5, 4}, {best.at(-0.5), best.at(4)}, color(BLUE), lw(2.4), zorder(3));
    a.plot(MONTH, PEAK, "o", color(BLACK), ms(9), zorder(4));
    a.set_aspect_equal();
    a.set_xlim(-0.6, 4.4);
    a.set_ylim(8.4, 18.2);
    a.set_xticks({0, 1, 2, 3, 4});
    a.set_xlabel("month");
    a.set_ylabel("peak (thousand requests/s)");
    a.set_title("Squares of the misses: 6");
    Axes& b = *ax[1];
    b.axhline(30, color(RED), ls("--"), lw(1.6));
    b.text(0.2, 30.7, "the cluster can take 30", fontsize(10.5), color(RED), bold());
    const std::vector<std::tuple<Line, std::string, std::string, std::string>> lines = {
        {best, BLUE, "-", "least squares"},
        {ends, ORANGE, "--", "first and last point"},
        {recent, GREY, "--", "last two points"}};
    for (const auto& [line, tone, style, name] : lines) {
        const double month = line.reaches(30);
        b.plot({0, month}, {line.start, 30}, color(tone), ls(style), lw(style == "-" ? 2.6 : 1.8));
        b.plot({month}, {30}, "o", color(tone), ms(8), zorder(4));
        b.plot({month, month}, {8, 30}, color(tone), ls(":"), lw(1.2));
    }
    b.plot(MONTH, PEAK, "o", color(BLACK), ms(8), zorder(4));
    b.text(8.2, 26.6, "least squares:\nmonth 10", ha("right"), fontsize(10.5), color(BLUE), bold());
    b.text(11.6, 21.5, "first and last\npoint: 11.4", fontsize(10.5), color(ORANGE), bold(),
           bbox("white", "none", 0.1));
    b.text(16.8, 24, "last two\npoints: 17", ha("right"), fontsize(10.5), color(GREY), bold(),
           bbox("white", "none", 0.1));
    b.set_xlim(-0.4, 18);
    b.set_ylim(8, 33);
    b.set_xticks({0, 1, 2, 3, 5, 10, 15});
    b.set_xlabel("month");
    b.set_title("Three lines, three dates");
    save(fig, "trend");
}

// ---------------------------------------------------------------- 11. the closest point of a sheet

void fig_closest() {
    // Three measurements 1, 5, 3 at t = 0, 1, 2 are ONE arrow in space. The lines a + bt form a flat
    // sheet through (1, 1, 1) and (0, 1, 2). We look at it from the side and a little from above.
    const ArrD y = ArrD::of({1, 5, 3}), ones = ArrD::of({1, 1, 1}), t = ArrD::of({0, 1, 2});
    const Line line = trend_line(t.vec(), y.vec());
    const ArrD p = ones * line.start + t * line.slope, r = y - p;
    const ArrD e1 = p / norm(p), up = r / norm(r);
    const ArrD e2 = ArrD::of({up[1] * e1[2] - up[2] * e1[1], up[2] * e1[0] - up[0] * e1[2],
                              up[0] * e1[1] - up[1] * e1[0]});  // at a right angle to both
    const double tilt = 0.42;  // sine of the angle from which we look down on the sheet
    const auto screen = [&](const ArrD& v) {
        const double along = dot(v, e1), across = dot(v, e2), high = dot(v, up);
        return ArrD::of({along + 0.55 * across, tilt * across * 0.95 + std::sqrt(1 - tilt * tilt) * high});
    };
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2, {{1.25, 1}, {}, 0.1, 0});
    Axes& a = *ax[0];
    a.set_xlim(-2, 7.9);
    a.set_ylim(-1.25, 2.75);
    a.set_aspect_equal();
    a.axis_off();
    std::vector<Point> sheet;
    for (const auto& [u, v] : std::vector<std::pair<double, double>>{{-0.6, -2.7}, {7, -2.7}, {7, 2}, {-0.6, 2}})
        sheet.push_back(at(screen(e1 * u + e2 * v)));
    a.polygon(sheet, fc(PALE), ec("#9dc0f0"), lw(1.2), alpha(0.75), zorder(0.5));
    const auto put = [&](const ArrD& from, const ArrD& to, const std::string& c, double width) {
        arrow(a, screen(from), screen(to), c, width, zorder(3));
    };
    const ArrD origin = zeros({3});
    put(origin, ones, GREY, 2.4);
    put(origin, t, GREY, 2.4);
    put(origin, p, BLUE, 3.2);
    put(origin, y, BLACK, 3.2);
    put(p, y, RED, 3.2);
    const ArrD other = e1 * 4.4 - e2 * 1.5;  // every point of the sheet is some line
    a.plot({screen(y)[0], screen(other)[0]}, {screen(y)[1], screen(other)[1]}, color(GREY), ls("--"), lw(1.5),
           zorder(2));
    a.plot({screen(other)[0]}, {screen(other)[1]}, "o", color(GREY), ms(7), zorder(3));
    // The little square that marks a right angle at p.
    const ArrD c1 = p - e1 * 0.35, c2 = c1 + up * 0.35, c3 = p + up * 0.35;
    a.plot({screen(c1)[0], screen(c2)[0], screen(c3)[0]}, {screen(c1)[1], screen(c2)[1], screen(c3)[1]}, color(RED),
           lw(1.3), zorder(3));
    a.text(screen(y)[0] - 0.15, screen(y)[1] + 0.12, "measured: (1, 5, 3)", ha("right"), fontsize(11), bold());
    a.text(screen(p)[0] + 0.12, screen(p)[1] - 0.12, "best line: (2, 3, 4)", ha("left"), va("top"), fontsize(11),
           bold(), color(BLUE));
    a.text(screen(p + r * 0.55)[0] + 0.14, screen(p + r * 0.55)[1], "misses:\n(−1, 2, −1)", ha("left"), va("center"),
           fontsize(11), bold(), color(RED));
    for (const auto& [v, name] : {std::pair<ArrD, std::string>{ones, "(1, 1, 1)"}, {t, "(0, 1, 2)"}}) {
        const bool above = screen(v)[1] > 0;
        a.text(screen(v)[0] + 0.08, screen(v)[1] + (above ? 0.08 : -0.08), name, ha("left"),
               va(above ? "bottom" : "top"), fontsize(10.5), color(GREY), bold());
    }
    a.text(screen(other)[0] + 0.18, screen(other)[1], "another line: farther", ha("left"), va("center"), fontsize(10.5),
           color(GREY));
    a.text(screen(e1 * -0.3 - e2 * 2.55)[0], screen(e1 * -0.3 - e2 * 2.55)[1], "the sheet of all lines a + b·t",
           ha("left"), va("bottom"), fontsize(10.5), color("#5b84bd"));
    a.set_title("The shortest way to the sheet meets it at a right angle");

    Axes& b = *ax[1];
    Vec starts, slopes;
    for (double s = 5; s <= 16.501; s += 0.0625) starts.push_back(s);  // fine enough for the narrow tips of the rings
    for (double s = -1; s <= 5.001; s += 0.0375) slopes.push_back(s);
    ArrD z({static_cast<i64>(slopes.size()), static_cast<i64>(starts.size())});
    for (std::size_t i = 0; i < slopes.size(); ++i)
        for (std::size_t j = 0; j < starts.size(); ++j)
            z(static_cast<i64>(i), static_cast<i64>(j)) =
                sum_of_squares(residuals({starts[j], slopes[i]}, MONTH, PEAK));
    b.contour(starts, slopes, z, levels({6.5, 8, 11, 16, 26, 41, 61, 86, 120}), colors({"#a9a9a9"}), lw(1.1));
    const std::vector<std::tuple<double, double, std::string, std::string>> marks = {
        {10, 2, BLUE, "10 + 2t: 6"},
        {11, 5.0 / 3, ORANGE, "first and last: 7.6"},
        {13, 1, GREY, "last two: 20"},
        {13, 0, GREY, "flat: 26"}};
    for (const auto& [s, m, tone, name] : marks) {
        b.plot({s}, {m}, "o", color(tone), ms(tone == BLUE ? 11 : 8), zorder(4));
        b.text(s + (tone == BLUE ? -0.3 : 0.3), m + (tone == BLUE ? -0.05 : 0.05), name, fontsize(10.5), color(tone),
               bold(), ha(tone == BLUE ? "right" : "left"), va(tone == BLUE ? "top" : "bottom"),
               bbox("white", "none", 0.08), zorder(5));
    }
    b.set_xlim(5, 16.5);
    b.set_ylim(-1, 5);
    b.set_xlabel("start a");
    b.set_ylabel("slope b");
    b.set_title("The sum of the squares is a bowl");
    save(fig, "closest");
}

}  // namespace

int main() {
    fig_directions();
    fig_split();
    fig_long_run();
    fig_pagerank();
    fig_main_axes();
    fig_bowl();
    fig_circle();
    fig_week();
    fig_spectrum();
    fig_trend();
    fig_closest();
    print("11 figures saved to eigen_svd/images/");
}
