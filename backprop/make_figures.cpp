/// Draw the pictures used in backprop/README.md (saved to backprop/images/). Every number in them is
/// computed here, most of them by the tiny network of backward.hpp.
///
///     ./run backprop/make_figures
#include "backprop/backward.hpp"
#include "common/plot.hpp"

using namespace backprop;
using namespace lab::plot;

namespace {

// Blue is computed forwards, red is computed backwards, in every picture.
const std::string BLUE = "#1f5fbf", RED = "#c62828", ORANGE = "#b85c00", GREEN = "#2e7d32", GREY = "#666666",
                  BLACK = "#1a1a1a";
const std::string PALE_BLUE = "#e3edfb", PALE_RED = "#fde4e4", MARK_BLUE = "#a9c8f5", MARK_RED = "#f6a9a9",
                  YELLOW = "#ffe08a";

void save(Figure& fig, const std::string& name) { fig.save("backprop/images/" + name + ".svg"); }

/// "−3", with a real minus sign and no unnecessary digits.
std::string num(double x, const std::string& spec = "{:g}") { return (x < 0 ? "−" : "") + f(spec, std::abs(x)); }
std::string signed_num(double x, const std::string& spec = "{:g}") {
    return (x < 0 ? "−" : "+") + f(spec, std::abs(x));
}
/// A factor inside a product: negative numbers in brackets.
std::string factor(double x) { return x < 0 ? "(" + num(x) + ")" : num(x); }

void blank(Axes& ax, Point x, Point y) {
    ax.set_xlim(x.first, x.second);
    ax.set_ylim(y.first, y.second);
    ax.set_aspect_equal();
    ax.axis_off();
}

struct Look {
    std::string face = PALE_BLUE, ink = BLUE, mark = MARK_BLUE;
    i64 row = -1, col = -1;  // which row, column or (with both) cell to mark
    double size = 12.5;
};
const Look VALUE, GRADIENT{PALE_RED, RED, MARK_RED};
Look marked(Look l, i64 row, i64 col) { return l.row = row, l.col = col, l; }

/// A matrix as cells of size 1 x 1 with its top left corner at (x, y), and its name above.
void matrix(Axes& ax, double x, double y, const ArrD& m, const std::string& name, const Look& look) {
    const ArrD t = m.ndim() == 1 ? m.reshape({1, m.size()}) : m;
    for (i64 r = 0; r < t.dim(0); ++r)
        for (i64 c = 0; c < t.dim(1); ++c) {
            const bool hit =
                look.row >= 0 && look.col >= 0 ? look.row == r && look.col == c : look.row == r || look.col == c;
            const double left = x + static_cast<double>(c), top = y - static_cast<double>(r);
            ax.rect(left, top - 1, 1, 1, fc(hit ? look.mark : look.face), ec("#8a8a8a"), lw(0.9));
            ax.text(left + 0.5, top - 0.5, num(t(r, c)), ha("center"), va("center"), fontsize(look.size),
                    color(look.ink));
        }
    if (!name.empty())
        ax.text(x + static_cast<double>(t.dim(1)) / 2, y + 0.22, name, ha("center"), va("bottom"), fontsize(12.5),
                color(look.ink), plot::bold());
}
void sign(Axes& ax, double x, double y, const std::string& s) {
    ax.text(x, y, s, ha("center"), va("center"), fontsize(14), color(BLACK));
}

struct Pass {
    Net net;
    Values v;
    Grads g;
};
/// The tiny network, forwards and backwards, for the examples lo ... hi-1.
Pass run(i64 lo = 0, i64 hi = 3) {
    Pass p;
    const ArrD x = X.slice(lo, hi);
    p.v = forward(p.net, x);
    p.g = backward(p.net, x, p.v, squared_error_grad(p.v.S, Y.slice(lo, hi)));
    return p;
}

// ---------------------------------------------------------------- 0. the whole network on one page

void fig_whole_network() {
    const Pass p = run();
    Figure fig(12.6, 5.2);
    Axes& ax = fig.axes();
    blank(ax, {-0.4, 30.2}, {-6.2, 5.9});
    const auto row = [&](double y, const std::vector<std::pair<double, std::pair<const ArrD*, std::string>>>& ms,
                         const Look& look) {
        for (const auto& [x, m] : ms) matrix(ax, x, y, *m.first, m.second, look);
    };
    row(3.4,
        {{0, {&X, "X"}},
         {3.4, {&p.net.W, "W"}},
         {6.8, {&p.net.b, "b"}},
         {10.2, {&p.v.Z, "Z"}},
         {14, {&p.v.H, "H"}},
         {17.4, {&p.net.V, "V"}},
         {20.8, {&p.net.c, "c"}},
         {24.2, {&p.v.S, "S"}}},
        VALUE);
    matrix(ax, 27.4, 3.4, Y, "Y", {"#eeeeee", GREY, "#eeeeee"});
    for (const auto& [x, s] : std::vector<std::pair<double, std::string>>{
             {2.7, "·"}, {6.1, "+"}, {9.5, "="}, {16.7, "·"}, {20.1, "+"}, {23.5, "="}})
        sign(ax, x, 1.9, s);
    ax.arrow({12.4, 1.9}, {13.8, 1.9}, color(BLUE), lw(1.8), shrink(0));
    ax.text(13.1, 2.2, "ReLU", ha("center"), fontsize(10.5), color(BLUE));
    ax.arrow({0, 5.2}, {26.2, 5.2}, color(BLUE), lw(2.4), shrink(0));
    ax.text(13.1, 5.45, "forwards: every value needs the values on its left", ha("center"), va("bottom"),
            fontsize(12.5), color(BLUE), plot::bold());

    row(-1.6,
        {{0, {&p.g.X, "dX"}},
         {3.4, {&p.g.W, "dW"}},
         {6.8, {&p.g.b, "db"}},
         {10.2, {&p.g.Z, "dZ"}},
         {14, {&p.g.H, "dH"}},
         {17.4, {&p.g.V, "dV"}},
         {20.8, {&p.g.c, "dc"}},
         {24.2, {&p.g.S, "dS"}}},
        GRADIENT);
    ax.text(27.6, -3.1, "= S − Y", ha("center"), va("center"), fontsize(12.5), color(RED));
    ax.arrow({26.2, -5.3}, {0, -5.3}, color(RED), lw(2.4), shrink(0));
    ax.text(13.1, -5.55, "backwards: every gradient needs the gradients on its right", ha("center"), va("top"),
            fontsize(12.5), color(RED), plot::bold());
    save(fig, "whole_network");
}

// ---------------------------------------------------------------- 1. the steepest direction

void fig_steepest() {
    const auto L = [](double a, double b) { return 0.5 * a * a + 2 * b * b; };
    const double a = 3, b = 1, ga = a, gb = 4 * b, length = std::hypot(ga, gb);
    Figure fig(12.4, 5);
    fig.grid(1, 2, {{1.25, 1}, {}, 0.12, -1});
    Axes& m = fig.cell(0, 0);
    const std::vector<double> xs = linspace(-1.2, 5.3, 131).vec(), ys = linspace(-1.3, 2.7, 81).vec();
    ArrD z({static_cast<i64>(ys.size()), static_cast<i64>(xs.size())});
    for (std::size_t r = 0; r < ys.size(); ++r)
        for (std::size_t c = 0; c < xs.size(); ++c) z(static_cast<i64>(r), static_cast<i64>(c)) = L(xs[c], ys[r]);
    m.contour(xs, ys, z, levels({0.5, 2, 4, L(a, b), 10, 14, 18, 22}), color("#b9c4d4"), lw(1.2));
    m.contour(xs, ys, z, levels({L(a, b)}), color(GREY), lw(2));
    const double k = 0.3;  // one unit of slope is drawn this long
    m.plot({a + k * ga, a + k * ga}, {b, b + k * gb}, color(GREY), ls(":"), lw(1.3));
    m.plot({a, a + k * ga}, {b + k * gb, b + k * gb}, color(GREY), ls(":"), lw(1.3));
    m.arrow({a, b}, {a + k * ga, b}, color(ORANGE), lw(2.2), shrink(0));
    m.arrow({a, b}, {a, b + k * gb}, color(ORANGE), lw(2.2), shrink(0));
    m.arrow({a, b}, {a + k * ga, b + k * gb}, color(RED), lw(3), shrink(0));
    m.arrow({a, b}, {a - k * ga, b - k * gb}, color(GREEN), lw(2.4), shrink(0));
    m.plot({a}, {b}, "o", color(BLACK), ms(8), zorder(4));
    m.plot({0}, {0}, "*", color(GREEN), ms(13), zorder(4));
    const auto say = [&](double x, double y, const std::string& t, const std::string& c, const std::string& side) {
        m.text(x, y, t, ha(side), va("center"), fontsize(10.5), color(c), bbox("white", "none", 0.12), zorder(5));
    };
    say(a + k * ga + 0.1, b, "only w₁:\nslope 3", ORANGE, "left");
    say(a - 0.1, b + k * gb - 0.12, "only w₂:\nslope 4", ORANGE, "right");
    say(a + k * ga + 0.1, b + k * gb, f("gradient (3, 4):\nslope {:g}", length), RED, "left");
    say(a - k * ga - 0.1, b - k * gb - 0.12, "steepest way down", GREEN, "right");
    say(0, 0.27, "lowest loss", GREEN, "center");
    say(a - 0.24, b - 0.13, "we are here", BLACK, "right");
    m.set_aspect_equal();
    m.set_xlim(-1.2, 5.3);
    m.set_ylim(-1.3, 2.7);
    m.set_xlabel("weight w₁");
    m.set_ylabel("weight w₂");
    m.set_title("A map of the loss: every line has one height");

    Axes& s = fig.cell(0, 1);
    std::vector<double> deg, slope;
    for (double d = 0; d <= 360; d += 1) {
        deg.push_back(d);
        slope.push_back(ga * std::cos(d * std::numbers::pi / 180) + gb * std::sin(d * std::numbers::pi / 180));
    }
    const double best = std::atan2(gb, ga) * 180 / std::numbers::pi;
    s.axhline(0, color("#bbbbbb"), lw(1));
    s.plot(deg, slope, color(BLUE), lw(2.4));
    const auto dot_at = [&](double d, const std::string& c, const std::string& t, double dx, double dy,
                            const std::string& side) {
        const double y = ga * std::cos(d * std::numbers::pi / 180) + gb * std::sin(d * std::numbers::pi / 180);
        s.plot({d}, {y}, "o", color(c), ms(8), zorder(4));
        s.text(d + dx, y + dy, t, ha(side), va("center"), fontsize(10.5), color(c));
    };
    dot_at(0, ORANGE, "only w₁: 3", 9, -0.5, "left");
    dot_at(90, ORANGE, "only w₂: 4", 10, 0.25, "left");
    dot_at(best, RED, "along the gradient: 5", 8, 0.55, "left");
    dot_at(best + 90, GREY, "along the line of equal height: 0", 9, 0.35, "left");
    dot_at(best + 180, GREEN, "against the gradient: −5", 0, -0.6, "center");
    s.set_xlim(-4, 364);
    s.set_ylim(-6.4, 6.2);
    s.set_xticks({0, 90, 180, 270, 360}, {"0°\nright", "90°\nup", "180°\nleft", "270°\ndown", "360°"});
    s.set_xlabel("direction of the step on the map");
    s.set_ylabel("slope of the loss in that direction");
    s.set_title("Try every direction");
    save(fig, "steepest");
}

// ---------------------------------------------------------------- 2. four paths, or one walk back

void fig_paths() {
    const Pass p = run(0, 1);
    const ArrD &W = p.net.W, &V = p.net.V;
    const Point x{0, 0}, h[2] = {{3.1, 1.6}, {3.1, -1.6}}, s[2] = {{6.6, 1.6}, {6.6, -1.6}}, loss{9.7, 0};
    Figure fig(13, 5.4);
    const auto panels = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        Axes& ax = *panels[static_cast<std::size_t>(k)];
        blank(ax, {-1, 10.7}, {-5.2, 2.7});
        const bool back = k == 1;
        const std::string ink = back ? RED : BLUE;
        const double r = 0.62;
        // An arrow between the borders of two circles; its label sits at the share t of the way.
        const auto edge = [&](Point from, Point to, const std::string& label, double t) {
            const double dx = to.first - from.first, dy = to.second - from.second, d = std::hypot(dx, dy);
            const Point a{from.first + dx / d * r, from.second + dy / d * r},
                b{to.first - dx / d * r, to.second - dy / d * r};
            if (back)
                ax.arrow(b, a, color(RED), lw(2), shrink(1));
            else
                ax.arrow(a, b, color("#555555"), lw(1.6), shrink(1));
            ax.text(from.first + t * dx, from.second + t * dy, label, ha("center"), va("center"), fontsize(12),
                    color(ink), bbox("white", "none", 0.14));
        };
        const auto node = [&](Point at, const std::string& name, const std::string& below, const std::string& face) {
            ax.circle(at.first, at.second, r, fc(face), ec("#444444"), lw(1.5), zorder(3));
            ax.text(at.first, at.second, name + "\n" + below, ha("center"), va("center"), fontsize(12), zorder(4));
        };
        for (int j = 0; j < 2; ++j) {
            const double dh = p.g.H(0, j), ds = p.g.S(0, j);
            edge(x, h[j], back ? num(W(0, j) * dh) : num(W(0, j)), 0.5);
            for (int i = 0; i < 2; ++i)
                edge(h[j], s[i], back ? num(V(j, i) * p.g.S(0, i)) : num(V(j, i)), i == j ? 0.5 : 0.31);
            edge(s[j], loss, num(ds), 0.5);
        }
        const std::string face = back ? PALE_RED : PALE_BLUE;
        node(x, "x₁", back ? num(p.g.X(0, 0)) : num(X(0, 0)), back ? MARK_RED : MARK_BLUE);
        for (int j = 0; j < 2; ++j) {
            node(h[j], j ? "h₂" : "h₁", num(back ? p.g.H(0, j) : p.v.H(0, j)), face);
            node(s[j], j ? "s₂" : "s₁", num(back ? p.g.S(0, j) : p.v.S(0, j)), face);
        }
        node(loss, "loss", num(squared_error(p.v.S, Y.slice(0, 1))), "#eeeeee");
        ax.set_title(back ? "Backwards: add up what arrives, then pass on one number"
                          : "Forwards: four paths from x₁ to the loss",
                     plot::bold());
    }
    Axes& left = *panels[0];
    double total = 0;
    int line = 0;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i, ++line) {
            const double effect = W(0, j) * V(j, i) * p.g.S(0, i), y = -2.95 - 0.52 * line;
            total += effect;
            left.text(1.5, y, f("over h{} and s{}:", j ? "₂" : "₁", i ? "₂" : "₁"), va("center"), fontsize(11.5));
            left.text(4.35, y, f("{} · {} · {}", factor(W(0, j)), factor(V(j, i)), factor(p.g.S(0, i))), va("center"),
                      fontsize(11.5));
            left.text(8.1, y, "= " + num(effect), va("center"), fontsize(11.5));
        }
    left.text(8.1, -2.95 - 0.52 * 4, "sum " + num(total), va("center"), fontsize(12.5), color(RED), plot::bold());
    Axes& right = *panels[1];
    right.text(
        4.85, -3.1,
        f("h₁ gets {} + {} = {}      h₂ gets {} + {} = {}", num(V(0, 0) * p.g.S(0, 0)), num(V(0, 1) * p.g.S(0, 1)),
          num(p.g.H(0, 0)), num(V(1, 0) * p.g.S(0, 0)), factor(V(1, 1) * p.g.S(0, 1)), num(p.g.H(0, 1))),
        ha("center"), va("center"), fontsize(11.5));
    right.text(4.85, -3.75,
               f("x₁ gets {} + {} = {}", num(W(0, 0) * p.g.H(0, 0)), num(W(0, 1) * p.g.H(0, 1)), num(p.g.X(0, 0))),
               ha("center"), va("center"), fontsize(12.5), color(RED), plot::bold());
    right.text(4.85, -4.5, "The same answer. Every arrow is used once.", ha("center"), va("center"), fontsize(11.5));
    save(fig, "paths");
}

// ---------------------------------------------------------------- 3. tables of slopes, from both ends

void fig_tables() {
    const Pass p = run(0, 1);
    const ArrD row = p.g.S, toS = p.net.V.t(), toH = p.net.W.t(), both = matmul(toS, toH), half = matmul(row, toS),
               all = matmul(row, both);
    Figure fig(13, 5.6);
    fig.grid(1, 2, {{1.5, 1}, {}, 0.1, -1});
    Axes& ax = fig.cell(0, 0);
    blank(ax, {-0.3, 16.8}, {-10.2, 3.4});
    const Look table{"#f3f3f3", BLACK, "#f3f3f3"};
    matrix(ax, 0, 1.5, row, "row for\nthe loss", GRADIENT);
    sign(ax, 2.6, 1, "·");
    matrix(ax, 3.2, 2, toS, "h → s", table);
    sign(ax, 5.8, 1, "·");
    matrix(ax, 6.4, 2, toH, "x → h", table);
    sign(ax, 9.0, 1, "=");
    matrix(ax, 9.6, 1.5, all, "row for x", GRADIENT);
    ax.text(12.2, 1, "every table: one row per output,\none column per input", va("center"), fontsize(10.5),
            color(GREY));

    ax.text(0, -1.5, "Start at the loss: a row stays a row", va("center"), fontsize(12.5), color(GREEN), plot::bold());
    matrix(ax, 0, -2.6, row, "", GRADIENT);
    ax.arrow({2.2, -3.1}, {4.2, -3.1}, color(BLACK), lw(1.6), shrink(0));
    ax.text(3.2, -2.75, "4 mult.", ha("center"), fontsize(10.5));
    matrix(ax, 4.4, -2.6, half, "", GRADIENT);
    ax.arrow({6.6, -3.1}, {8.6, -3.1}, color(BLACK), lw(1.6), shrink(0));
    ax.text(7.6, -2.75, "4 mult.", ha("center"), fontsize(10.5));
    matrix(ax, 8.8, -2.6, matmul(half, toH), "", GRADIENT);
    ax.text(11.4, -3.1, "8 multiplications", va("center"), fontsize(12), color(GREEN), plot::bold());

    ax.text(0, -5.5, "Start at the inputs: table times table", va("center"), fontsize(12.5), color(ORANGE),
            plot::bold());
    matrix(ax, 0, -6.6, toH, "", table);
    ax.arrow({2.2, -7.6}, {4.2, -7.6}, color(BLACK), lw(1.6), shrink(0));
    ax.text(3.2, -7.25, "8 mult.", ha("center"), fontsize(10.5));
    matrix(ax, 4.4, -6.6, both, "", table);
    ax.arrow({6.6, -7.6}, {8.6, -7.6}, color(BLACK), lw(1.6), shrink(0));
    ax.text(7.6, -7.25, "4 mult.", ha("center"), fontsize(10.5));
    matrix(ax, 8.8, -7.1, all, "", GRADIENT);
    ax.text(11.4, -7.6, "12 multiplications", va("center"), fontsize(12), color(ORANGE), plot::bold());
    ax.set_title("The tiny network: the same answer from both ends", plot::bold());

    Axes& c = fig.cell(0, 1);
    std::vector<double> n, reverse, forwards;
    for (double w = 2; w <= 10000.1; w *= 1.25) {
        n.push_back(w);
        reverse.push_back(10 * w * w);
        forwards.push_back(9 * w * w * w + w * w);
    }
    c.plot(n, forwards, color(ORANGE), lw(2.6));
    c.plot(n, reverse, color(GREEN), lw(2.6));
    c.plot({1000, 1000}, {10 * 1e6, 9 * 1e9 + 1e6}, color(GREY), ls("--"), lw(1.4));
    c.set_xscale("log");
    c.set_yscale("log");
    c.text(60, 9 * std::pow(60.0, 3) * 4, "start at the inputs", ha("right"), va("center"), fontsize(11), color(ORANGE),
           plot::bold());
    c.text(300, 10 * 300.0 * 300 / 9, "start at the loss", ha("left"), va("center"), fontsize(11), color(GREEN),
           plot::bold());
    c.text(1200, 1.3e9, f("{:.0f} times\nless work", (9 * 1e9 + 1e6) / (10 * 1e6)), ha("left"), va("center"),
           fontsize(11));
    c.set_xlabel("width of the layers");
    c.set_ylabel("multiplications");
    c.set_title("A chain of 10 tables", plot::bold());
    save(fig, "tables");
}

// ---------------------------------------------------------------- 4. one weight, three examples

void fig_one_weight() {
    const Pass p = run();
    Figure fig(13, 5.2);
    fig.grid(1, 2, {{1, 1}, {}, 0.04, -1});
    Axes& a = fig.cell(0, 0);
    blank(a, {-1.1, 10.9}, {-4.2, 3.6});
    const Point w{0, 0}, loss{9.6, 0};
    const double ys[3] = {2.6, 0, -2.6};
    for (int n = 0; n < 3; ++n) {
        const double in = X(n, 1), g = p.g.Z(n, 0);
        const bool off = p.v.Z(n, 0) <= 0;
        const Point z{4.8, ys[n]};
        const double tilt = ys[n] / 4.8;
        a.arrow({0.85, 0.85 * tilt * 0.9}, {z.first - 1.25, z.second - 0.35 * tilt}, color(BLUE), lw(1.8), shrink(0));
        a.arrow({loss.first - 0.75, ys[n] * 0.16}, {z.first + 1.25, z.second - 0.3 * tilt},
                color(off ? "#bbbbbb" : RED), lw(1.8), ls(off ? "--" : "-"), shrink(0));
        a.box(z.first, z.second, 2.4, 1.15,
              f("example {}\nz{}₁ = {}", n + 1,
                n == 0   ? "₁"
                : n == 1 ? "₂"
                         : "₃",
                num(p.v.Z(n, 0))),
              fc(PALE_BLUE), ec("#666666"), lw(1.2), fontsize(11));
        a.text(n == 2 ? 1.7 : 1.95,
               ys[n] * 0.4 + (n == 2   ? -0.75
                              : n == 0 ? 0.62
                                       : 0.32),
               "× " + factor(in), ha("center"), va("center"), fontsize(12), color(BLUE));
        a.text(7.6,
               ys[n] * 0.5 + (n == 2   ? -0.5
                              : n == 0 ? 0.5
                                       : 0.32),
               num(g), ha("center"), va("center"), fontsize(12), color(off ? GREY : RED));
    }
    a.box(w.first, w.second, 1.6, 1.3, f("w₂₁\n{}", num(p.net.W(1, 0))), fc(YELLOW), ec("#666666"), lw(1.4),
          fontsize(13));
    a.box(loss.first, loss.second, 1.4, 1.2, "loss", fc("#eeeeee"), ec("#666666"), lw(1.4), fontsize(12.5));
    a.text(4.8, -3.75,
           f("{}·{} + {}·{} + {}·{} = {}", factor(X(0, 1)), factor(p.g.Z(0, 0)), factor(X(1, 1)), factor(p.g.Z(1, 0)),
             factor(X(2, 1)), factor(p.g.Z(2, 0)), num(p.g.W(1, 0))),
           ha("center"), va("center"), fontsize(13), color(RED), plot::bold());
    a.set_title("One weight has one path per example", plot::bold());

    Axes& b = fig.cell(0, 1);
    blank(b, {-1.1, 10.9}, {-4.2, 3.6});
    matrix(b, 0, 2.2, X.t(), "Xᵀ", marked(VALUE, 1, -1));
    sign(b, 3.65, 1.2, "·");
    matrix(b, 4.3, 2.7, p.g.Z, "dZ", marked(GRADIENT, -1, 0));
    sign(b, 7.0, 1.2, "=");
    matrix(b, 7.7, 2.2, p.g.W, "dW", {PALE_RED, RED, YELLOW, 1, 0});
    b.text(4.9, -1.45, "row 2 of Xᵀ: what w₂₁ was multiplied by", ha("center"), va("center"), fontsize(11.5),
           color(BLUE));
    b.text(4.9, -2.2, "column 1 of dZ: what arrived where its products went", ha("center"), va("center"),
           fontsize(11.5), color(RED));
    b.text(4.9, -2.95, "row · column = the sum on the left", ha("center"), va("center"), fontsize(11.5));
    b.set_title("The same sum, read as a matrix product", plot::bold());
    save(fig, "one_weight");
}

// ---------------------------------------------------------------- 5. p minus y

void fig_softmax_push() {
    const ArrD S = forward(Net{}, X).S, P = softmax(S);
    Figure fig(12.4, 4.6);
    const auto ax = fig.subplots(1, 3);
    const std::vector<std::string> titles = {"Example 1: sure and wrong", "Example 2: undecided",
                                             "Example 3: sure and right"};
    for (int n = 0; n < 3; ++n) {
        Axes& a = *ax[static_cast<std::size_t>(n)];
        for (int k = 0; k < 2; ++k) {
            const double p = P(n, k), y = Y(n, k), at = 1.45 * k;
            const bool clear = std::abs(p - y) > 0.1;  // is there a gap to draw an arrow into?
            a.rect(at - 0.3, 0, 0.6, p, fc(MARK_BLUE), ec(BLUE), lw(1.4));
            a.plot({at - 0.4, at + 0.4}, {y, y}, color(GREEN), lw(3.2), zorder(3));
            if (clear) a.arrow({at, p}, {at, y}, color(RED), lw(2.6), shrink(1), zorder(4));
            a.text(at + (clear ? 0.35 : 0), clear ? (p + y) / 2 : p + (y > 0.5 ? 0.09 : 0.045),
                   "p − y =\n" + signed_num(p - y, "{:.2f}"), ha(clear ? "left" : "center"),
                   va(clear ? "center" : "bottom"), fontsize(11), color(RED), plot::bold());
        }
        a.set_xlim(-0.6, 2.4);
        a.set_ylim(-0.04, 1.2);
        a.set_yticks({0, 0.25, 0.5, 0.75, 1});
        a.set_xticks({0, 1.45}, {f("class 1\nscore {}", num(S(n, 0))), f("class 2\nscore {}", num(S(n, 1)))});
        a.set_title(titles[static_cast<std::size_t>(n)]);
        if (n == 0) a.set_ylabel("probability");
    }
    ax[2]->legend(
        {patch_handle("the model says p", fc(MARK_BLUE), ec(BLUE)), line_handle("the truth y", color(GREEN), lw(3.2))},
        loc("upper left"), anchor(0.03, 0.78));
    save(fig, "softmax_push");
}

// ---------------------------------------------------------------- 6. the table of slopes of a softmax

void fig_softmax_table() {
    const ArrD small = log(ArrD::of({5, 3, 2}));
    Figure fig(10.6, 4.7);
    const auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        const ArrD p = softmax(k ? small * 8.0 : small);
        ArrD J = -outer(p, p);
        for (i64 i = 0; i < 3; ++i) J(i, i) += p[i];
        Axes& a = *ax[static_cast<std::size_t>(k)];
        a.imshow(J, cmap("RdBu_r"), vmin(-0.3), vmax(0.3), cell_text(k ? 3 : 2), fontsize(13));
        a.set_xticks({0, 1, 2}, {"score 1", "score 2", "score 3"});
        a.set_yticks({0, 1, 2}, {f("p₁ = {:.{}f}", p[0], k ? 3 : 1), f("p₂ = {:.{}f}", p[1], k ? 3 : 1),
                                 f("p₃ = {:.{}f}", p[2], k ? 3 : 1)});
        a.set_xlabel("nudge this score");
        if (k == 0) a.set_ylabel("and see this output change");
        a.set_title(k ? "The same scores, 8 times as large" : "Scores 1.61, 1.10, 0.69");
    }
    save(fig, "softmax_table");
}

// ---------------------------------------------------------------- 7. normalisation

void fig_normalise() {
    const ArrD z = ArrD::of({3, 4}), de = ArrD::of({2, 1}), e = unit(z), along = e * dot(de, e), rest = de - along;
    Figure fig(13, 5);
    fig.grid(1, 2, {{1, 1.35}, {}, 0.12, -1});
    Axes& a = fig.cell(0, 0);
    std::vector<double> cx, cy;
    for (int i = 0; i <= 200; ++i) {
        cx.push_back(std::cos(i * std::numbers::pi / 100));
        cy.push_back(std::sin(i * std::numbers::pi / 100));
    }
    a.plot(cx, cy, color("#b9c4d4"), lw(1.6));
    a.plot({0, z[0] * 1.1}, {0, z[1] * 1.1}, color("#b9c4d4"), ls("--"), lw(1.3));
    a.plot({z[0]}, {z[1]}, "o", color(BLUE), ms(8), zorder(4));
    a.text(z[0] - 0.12, z[1] + 0.02, "z = (3, 4)", ha("right"), va("center"), fontsize(11.5), color(BLUE));
    a.arrow({0, 0}, {e[0], e[1]}, color(BLUE), lw(2.6), shrink(0));
    a.text(e[0] - 0.05, e[1] + 0.42, "e = z / 5", ha("right"), va("bottom"), fontsize(11.5), color(BLUE));
    const auto from_e = [&](const ArrD& d, const std::string& c, double w, const std::string& style) {
        a.arrow({e[0], e[1]}, {e[0] + d[0], e[1] + d[1]}, color(c), lw(w), ls(style), shrink(0));
    };
    from_e(along, GREY, 2, "-");
    from_e(rest, RED, 3, "-");
    from_e(de, ORANGE, 2.2, "-");
    a.plot({e[0] + de[0], e[0] + along[0]}, {e[1] + de[1], e[1] + along[1]}, color(GREY), ls(":"), lw(1.3));
    a.plot({e[0] + de[0], e[0] + rest[0]}, {e[1] + de[1], e[1] + rest[1]}, color(GREY), ls(":"), lw(1.3));
    a.text(e[0] + de[0] + 0.08, e[1] + de[1] + 0.05, "arrives:\n(2, 1)", ha("left"), va("center"), fontsize(11),
           color(ORANGE));
    a.text(e[0] + along[0] - 0.15, e[1] + along[1] + 0.05, "the part along e\nis removed", ha("right"), va("center"),
           fontsize(11), color(GREY));
    a.text(e[0] + rest[0] + 0.2, e[1] + rest[1] - 0.12,
           f("this part stays:\n({:g}, {})", round_to(rest[0], 3), num(round_to(rest[1], 3))), ha("left"), va("center"),
           fontsize(11), color(RED), plot::bold());
    a.set_aspect_equal();
    a.set_xlim(-1.15, 4.1);
    a.set_ylim(-1.15, 4.5);
    a.set_xticks({0, 1, 2, 3, 4});
    a.set_yticks({0, 1, 2, 3, 4});
    a.set_title("Unit vector: only turning z changes e", plot::bold());

    const ArrD x = ArrD::of({1, 1, 5, 5}), d = ArrD::of({0, 0, 0, 4}), n = layer_norm(x);
    const std::vector<std::pair<std::string, ArrD>> steps = {{"arrives", d},
                                                             {"− mean", d - mean(d)},
                                                             {"− stretch part", d - mean(d) - n * mean(d * n)},
                                                             {"÷ σ = result", layer_norm_backward(x, d)}};
    Axes& b = fig.cell(0, 1);
    b.axhline(0, color("#888888"), lw(1));
    for (std::size_t s = 0; s < steps.size(); ++s)
        for (i64 i = 0; i < 4; ++i) {
            const double at = static_cast<double>(s) * 5 + static_cast<double>(i), v = steps[s].second[i];
            const std::string c = s == 0 ? ORANGE : s == 3 ? RED : "#9a9a9a";
            b.rect(at - 0.4, std::min(0.0, v), 0.8, std::abs(v), fc(c), ec("none"));
            b.text(at, v + (v < 0 ? -0.12 : 0.12), num(v), ha("center"), va(v < 0 ? "top" : "bottom"), fontsize(11),
                   color(s == 0   ? ORANGE
                         : s == 3 ? RED
                                  : GREY));
        }
    for (const double cut : {4.0, 9.0, 14.0}) b.axvline(cut, color("#dddddd"), lw(1));
    b.set_xlim(-1, 19);
    b.set_ylim(-2.7, 4.9);
    b.set_xticks({1.5, 6.5, 11.5, 16.5}, {"4 arrives at the\nlast output", "minus the part that\nonly shifts",
                                          "minus the part that\nonly stretches", "divided by σ = 2:\nthe result"});
    b.set_ylabel("gradient of each of the 4 numbers");
    b.set_title("LayerNorm of 1, 1, 5, 5: two parts are removed", plot::bold());
    save(fig, "normalise");
}

// ---------------------------------------------------------------- 8. a long way back

void fig_depth() {
    const int layers = 50;
    std::vector<double> back;
    for (int i = 0; i <= layers; ++i) back.push_back(i);
    const std::vector<double> small = lengths_going_back(0.8, layers, 64, false),
                              large = lengths_going_back(3, layers, 64, false),
                              small_r = lengths_going_back(0.8, layers, 64, true),
                              large_r = lengths_going_back(3, layers, 64, true);
    Figure fig(9.6, 5);
    Axes& a = fig.axes();
    a.hline(1, 0, layers, color("#bbbbbb"), ls(":"), lw(1.5));
    a.plot(back, large, color(ORANGE), lw(2.4));
    a.plot(back, small, color(BLUE), lw(2.4));
    a.plot(back, large_r, color(ORANGE), lw(2.4), ls("--"));
    a.plot(back, small_r, color(BLUE), lw(2.4), ls("--"));
    a.set_yscale("log");
    a.set_ylim(1e-7, 1e8);
    a.set_xlim(0, 66);
    a.set_xticks({0, 10, 20, 30, 40, 50});
    a.text(51, large.back(), f("large weights:\n× {:.1f} per layer", std::pow(large.back(), 1.0 / layers)),
           va("center"), fontsize(11), color(ORANGE));
    a.text(51, small.back(), f("small weights:\n× {:.1f} per layer", std::pow(small.back(), 1.0 / layers)),
           va("center"), fontsize(11), color(BLUE));
    a.text(51, 1.6, "both, with residual\nconnections", va("center"), fontsize(11), color(GREEN), plot::bold());
    a.set_xlabel("layers on the way back");
    a.set_ylabel("length of the gradient");
    a.set_title("A gradient of length 1 walks back through 50 random tanh layers", plot::bold());
    save(fig, "depth");
}

// ---------------------------------------------------------------- 9. clipping

void fig_clipping() {
    const ArrD g = ArrD::of({24, 7}), by_length = clip_by_length(g, 5), by_value = clip(g, -5.0, 5.0);
    Figure fig(10.4, 4.6);
    Axes& a = fig.axes();
    std::vector<double> cx, cy;
    for (int i = 0; i <= 200; ++i) {
        cx.push_back(5 * std::cos(i * std::numbers::pi / 100));
        cy.push_back(5 * std::sin(i * std::numbers::pi / 100));
    }
    a.plot(cx, cy, color(GREEN), lw(1.6), ls("--"));
    a.rect(-5, -5, 10, 10, fc("none"), ec(ORANGE), lw(1.6), ls("--"));
    a.plot({0, g[0]}, {0, g[1]}, color("#cccccc"), lw(1.2));
    a.arrow({0, 0}, {g[0], g[1]}, color(GREY), lw(2), shrink(0));
    a.arrow({0, 0}, {by_value[0], by_value[1]}, color(ORANGE), lw(3), shrink(0));
    a.arrow({0, 0}, {by_length[0], by_length[1]}, color(GREEN), lw(3), shrink(0));
    a.text(g[0] + 0.3, g[1], "gradient (24, 7)\nlength 25", va("center"), fontsize(11.5), color(GREY));
    a.text(5.4, 5.4, "every number cut to ±5: (5, 5)\nlength 7.1, another direction", va("bottom"), fontsize(11.5),
           color(ORANGE));
    a.text(5.4, 0.2, "whole vector × 5/25: (4.8, 1.4)\nlength 5, same direction", va("top"), fontsize(11.5),
           color(GREEN));
    a.set_aspect_equal();
    a.set_xlim(-6, 32);
    a.set_ylim(-6, 9);
    a.set_xlabel("gradient of weight 1");
    a.set_ylabel("gradient of weight 2");
    a.set_title("Two ways to clip at 5", plot::bold());
    save(fig, "clipping");
}

// ---------------------------------------------------------------- 10. how large should the nudge be?

void fig_step_size() {
    const Net net;
    const Values v = forward(net, X);
    const double exact = backward(net, X, v, cross_entropy_grad(v.S, Y)).W(1, 0);
    std::vector<double> steps, one, two, fsteps, single;
    for (double k = -0.3; k >= -12; k -= 0.1) {
        const double e = std::pow(10.0, k), up = 1 + e, down = 1 - e;  // divide by the step that was really made
        steps.push_back(e);
        one.push_back(std::max(std::abs((loss_of_w21(up) - loss_of_w21(1.0)) / (up - 1) - exact), 1e-13));
        two.push_back(std::max(std::abs((loss_of_w21(up) - loss_of_w21(down)) / (up - down) - exact), 1e-13));
        const float fu = 1.0f + static_cast<float>(e), fd = 1.0f - static_cast<float>(e);
        if (e < 3e-7) continue;
        fsteps.push_back(e);
        single.push_back(std::max(
            std::abs(static_cast<double>(loss_of_w21(fu) - loss_of_w21(fd)) / static_cast<double>(fu - fd) - exact),
            1e-13));
    }
    Figure fig(10.4, 5.2);
    Axes& a = fig.axes();
    a.plot(fsteps, single, color("#8d6cab"), lw(1.6));
    a.plot(steps, one, color(ORANGE), lw(2));
    a.plot(steps, two, color(BLUE), lw(2.4));
    a.set_xscale("log");
    a.set_yscale("log");
    a.set_xlim(1e-12, 1);
    a.set_ylim(3e-13, 3);
    a.set_xticks({1e-12, 1e-10, 1e-8, 1e-6, 1e-4, 1e-2, 1},
                 {"$10^{-12}$", "$10^{-10}$", "$10^{-8}$", "$10^{-6}$", "$10^{-4}$", "$10^{-2}$", "1"});
    a.text(1.4e-3, 4e-9, "both sides:\nerror like ε²", va("center"), fontsize(11), color(BLUE));
    a.text(1.2e-7, 1.2e-5, "one side:\nerror like ε", ha("center"), va("center"), fontsize(11), color(ORANGE));
    a.text(3e-7, 0.45, "both sides, in float", ha("right"), va("center"), fontsize(11), color("#8d6cab"));
    a.text(2.5e-11, 3e-10, "rounding: the smaller\nthe step, the worse", ha("center"), va("center"), fontsize(11),
           color(GREY));
    a.text(3e-5, 3e-12, "best step in double: about $10^{-5}$", va("center"), fontsize(11), color(BLUE));
    a.set_xlabel("size of the nudge ε");
    a.set_ylabel("error of the measured gradient");
    a.set_title("Too large: the curve bends. Too small: the computer rounds", plot::bold());
    save(fig, "step_size");
}

}  // namespace

int main() {
    fig_whole_network();
    fig_steepest();
    fig_paths();
    fig_tables();
    fig_one_weight();
    fig_softmax_push();
    fig_softmax_table();
    fig_normalise();
    fig_depth();
    fig_clipping();
    fig_step_size();
    print("11 figures saved to backprop/images/");
}
