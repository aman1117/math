/// Draw the pictures used in matrices/README.md (saved to matrices/images/). Every number in them is
/// computed here.
///
///     ./run matrices/make_figures
#include <cmath>
#include <set>

#include "common/linalg.hpp"
#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "common/text.hpp"

using namespace lab;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#d6ecd6", MID_BLUE = "#9dc0f0",
                  MID_ORANGE = "#f7bd86", LINE = "#8a8a8a";

/// The matrices of the running example: traffic -> operations -> resources.
const ArrD A = ArrD::of({{3, 1, 0}, {1, 4, 2}}), B = ArrD::of({{1, 0}, {2, 3}, {1, 1}});

void save(Figure& fig, const std::string& name) { fig.save("matrices/images/" + name + ".svg"); }

/// "-2" with a real minus sign.
std::string number(double x) { return (x < 0 ? "−" : "") + f("{:g}", std::abs(x)); }

/// A panel without axes in which one unit is equally long in both directions.
Axes& canvas(Axes& a, double x0, double x1, double y0, double y1) {
    a.set_xlim(x0, x1);
    a.set_ylim(y0, y1);
    a.set_aspect_equal();
    a.axis_off();
    return a;
}

/// One square of a table, with its lower-left corner at (x, y).
void cell(Axes& a, double x, double y, const std::string& text, const std::string& face,
          const std::string& style = "-") {
    a.rect(x, y, 1, 1, fc(face), ec(LINE), lw(1), ls(style));
    a.text(x + 0.5, y + 0.5, text, ha("center"), va("center"), fontsize(11.5), color(style == "-" ? "#1a1a1a" : GREY));
}

/// A table with its TOP-left corner at (x, y). face(row, column) gives the colour of a cell.
template <class F>
void draw_table(Axes& a, double x, double y, const ArrD& t, F face, const std::string& style = "-") {
    for (i64 i = 0; i < t.dim(0); ++i)
        for (i64 j = 0; j < t.dim(1); ++j)
            cell(a, x + static_cast<double>(j), y - 1 - static_cast<double>(i), number(t(i, j)), face(i, j), style);
}
auto plain(const std::string& c) {
    return [c](i64, i64) { return c; };
}

Point image_of(double u, double v, const ArrD& W) {
    const ArrD y = matmul(ArrD::of({u, v}), W);
    return {y[0], y[1]};
}

// ---------------------------------------------------------------- 1. two arrows decide everything

void fig_basis() {
    const ArrD W = ArrD::of({{2, 1}, {-1, 1}});
    Figure fig(12, 4.9);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        const auto go = [&](double u, double v) { return k == 0 ? Point{u, v} : image_of(u, v, W); };
        const auto line = [&](Point p, Point q) {
            a.plot({p.first, q.first}, {p.second, q.second}, color("#b9b9b9"), lw(1), zorder(1));
        };
        for (int i = -1; i <= 3; ++i) line(go(i, -1), go(i, 2));
        for (int j = -1; j <= 2; ++j) line(go(-1, j), go(3, j));
        a.polygon({go(0, 0), go(1, 0), go(1, 1), go(0, 1)}, fc("#eeeeee"), ec("none"), zorder(0.5));
        a.arrow(go(1, 0), go(2, 0), color(BLUE), lw(1.6), ls("--"), shrink(0));
        a.arrow(go(2, 0), go(2, 1), color(ORANGE), lw(1.6), ls("--"), shrink(0));
        a.arrow(go(0, 0), go(1, 0), color(BLUE), lw(3), shrink(0));
        a.arrow(go(0, 0), go(0, 1), color(ORANGE), lw(3), shrink(0));
        const Point p = go(2, 1), e1 = go(1, 0), e2 = go(0, 1);
        a.plot({p.first}, {p.second}, "o", color(GREEN), ms(10), zorder(4));
        a.plot({0}, {0}, "o", color("black"), ms(5), zorder(4));
        if (k == 0) {
            a.text(0.55, -0.55, "(1, 0)", ha("center"), fontsize(11), color(BLUE), bold(), bbox("white", "none", 0.12));
            a.text(-0.12, 1.12, "(0, 1)", ha("right"), fontsize(11), color(ORANGE), bold(),
                   bbox("white", "none", 0.12));
            a.text(p.first + 0.2, p.second + 0.2, "input (2, 1)", fontsize(11), color(GREEN), bold(),
                   bbox("white", "none", 0.12));
            a.set_title("Input: 2 blue arrows and 1 orange arrow");
        } else {
            a.text(e1.first - 0.75, e1.second - 1.0, "(2, 1) = row 1", fontsize(11), color(BLUE), bold(),
                   bbox("white", "none", 0.12));
            a.text(e2.first - 0.2, e2.second + 0.05, "(−1, 1) = row 2", ha("right"), fontsize(11), color(ORANGE),
                   bold(), bbox("white", "none", 0.12));
            a.text(p.first - 0.3, p.second + 0.25, "output (3, 3)", ha("right"), fontsize(11), color(GREEN), bold(),
                   bbox("white", "none", 0.12));
            a.set_title("Output: still 2 blue arrows and 1 orange arrow");
        }
        a.set_xlim(-5, 7.6);
        a.set_ylim(-2.4, 5.4);
        a.set_aspect_equal();
        a.set_xticks({-4, -2, 0, 2, 4, 6});
        a.set_yticks({-2, 0, 2, 4});
        a.set_xlabel("first number");
        if (k == 0) a.set_ylabel("second number");
    }
    save(fig, "basis");
}

// ---------------------------------------------------------------- 2. a product adds over all paths

void fig_paths() {
    const ArrD P = matmul(A, B);
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2, {{1.55, 1}, {}, 0.02, 0});
    Axes& a = canvas(*ax[0], -1.6, 11.2, -1.25, 4.1);
    const std::vector<std::string> in = {"page view", "order"}, mid = {"cache read", "database read", "message"},
                                   last = {"CPU time (ms)", "disk access"};
    const auto y_in = [](i64 i) { return 2.5 - 1.7 * static_cast<double>(i); };
    const auto y_mid = [](i64 k) { return 3.3 - 1.65 * static_cast<double>(k); };
    const auto edge = [&](double x0, double y0, double x1, double y1, double w, bool hot, double at) {
        a.plot({x0, x1}, {y0, y1}, color(hot ? ORANGE : "#b5b5b5"), lw(hot ? 3.2 : 1.6), zorder(1));
        a.text(x0 + (x1 - x0) * at, y0 + (y1 - y0) * at, number(w), ha("center"), va("center"), fontsize(12),
               color(hot ? ORANGE : GREY), bold(), bbox("white", "none", 0.16), zorder(3));
    };
    for (i64 i = 0; i < 2; ++i)
        for (i64 k = 0; k < 3; ++k)
            if (A(i, k) != 0) edge(1.1, y_in(i), 3.65, y_mid(k), A(i, k), i == 1, i == 0 ? 0.3 : k == 0 ? 0.78 : 0.5);
    for (i64 k = 0; k < 3; ++k)
        for (i64 j = 0; j < 2; ++j)
            if (B(k, j) != 0) edge(6.15, y_mid(k), 8.45, y_in(j), B(k, j), j == 0, j == 1 ? 0.3 : k == 2 ? 0.78 : 0.5);
    for (i64 i = 0; i < 2; ++i)
        a.box(0, y_in(i), 2.2, 0.75, in[static_cast<std::size_t>(i)], fc(i == 1 ? PALE_ORANGE : "#f4f4f4"),
              ec(i == 1 ? ORANGE : LINE), fontsize(11), zorder(4));
    for (i64 k = 0; k < 3; ++k)
        a.box(4.9, y_mid(k), 2.5, 0.75, mid[static_cast<std::size_t>(k)], fc("#f4f4f4"), ec(LINE), fontsize(11),
              zorder(4));
    for (i64 j = 0; j < 2; ++j)
        a.box(9.75, y_in(j), 2.6, 0.75, last[static_cast<std::size_t>(j)], fc(j == 0 ? PALE_ORANGE : "#f4f4f4"),
              ec(j == 0 ? ORANGE : LINE), fontsize(11), zorder(4));
    a.text(4.9, -0.95,
           f("order → CPU time: {:g}·{:g} + {:g}·{:g} + {:g}·{:g} = {:g} ms", A(1, 0), B(0, 0), A(1, 1), B(1, 0),
             A(1, 2), B(2, 0), P(1, 0)),
           ha("center"), fontsize(12), color(ORANGE), bold());
    fig.text(0.31, 0.97, "Follow every path, multiply along it, add the paths", ha("center"), fontsize(13));

    Axes& t = canvas(*ax[1], -0.9, 6.4, -0.9, 6.3);
    draw_table(t, 0, 2, A, [](i64 i, i64) { return i == 1 ? MID_ORANGE : std::string("#ffffff"); });
    draw_table(t, 3.5, 5.5, B, [](i64, i64 j) { return j == 0 ? MID_ORANGE : std::string("#ffffff"); });
    draw_table(t, 3.5, 2, P, [](i64 i, i64 j) { return i == 1 && j == 0 ? ORANGE : PALE; });
    t.text(-0.2, 1, "A", ha("right"), va("center"), fontsize(13), bold());
    t.text(5.7, 4, "B", va("center"), fontsize(13), bold());
    t.text(5.7, 1, "AB", va("center"), fontsize(13), bold());
    fig.text(0.82, 0.97, "Row 2 of A meets column 1 of B", ha("center"), fontsize(13));
    save(fig, "paths");
}

// ---------------------------------------------------------------- 3. the order matters

void fig_order() {
    const ArrD stretch = ArrD::of({{2, 0}, {0, 1}}), turn = ArrD::of({{0, 1}, {-1, 0}});
    const std::vector<Point> F = {{0, 0},     {0.6, 0},   {0.6, 1.2}, {1.5, 1.2}, {1.5, 1.8},
                                  {0.6, 1.8}, {0.6, 2.4}, {2, 2.4},   {2, 3},     {0, 3}};
    const std::vector<std::pair<std::string, ArrD>> panels = {{"Before", eye(2)},
                                                              {"First stretch, then turn: ST", matmul(stretch, turn)},
                                                              {"First turn, then stretch: TS", matmul(turn, stretch)}};
    Figure fig(12.5, 3.3);
    auto ax = fig.subplots(1, 3);
    for (std::size_t k = 0; k < 3; ++k) {
        Axes& a = *ax[k];
        std::vector<Point> q;
        for (const auto& [x, y] : F) q.push_back(image_of(x, y, panels[k].second));
        if (k > 0) a.polygon(F, fc("none"), ec("#b5b5b5"), lw(1.2), ls("--"));
        a.polygon(q,
                  fc(k == 0   ? "#cfcfcf"
                     : k == 1 ? MID_BLUE
                              : MID_ORANGE),
                  ec(k == 0   ? GREY
                     : k == 1 ? BLUE
                              : ORANGE),
                  lw(1.6), zorder(2));
        a.axhline(0, color("#d5d5d5"), lw(1), zorder(0.5));
        a.axvline(0, color("#d5d5d5"), lw(1), zorder(0.5));
        a.set_xlim(-6.6, 3.4);
        a.set_ylim(-0.7, 4.7);
        a.set_aspect_equal();
        a.set_xticks({-6, -4, -2, 0, 2});
        a.set_yticks({0, 2, 4});
        a.set_title(panels[k].first);
    }
    save(fig, "order");
}

// ---------------------------------------------------------------- 4. reshape and transpose

/// The four quarters of a (2 tokens, 4 numbers) table: token by colour, half by shade.
std::string quarter(double n) {
    const int k = static_cast<int>(n) - 1;
    return k < 2 ? MID_BLUE : k < 4 ? PALE : k < 6 ? MID_ORANGE : PALE_ORANGE;
}

void fig_heads() {
    const ArrD x = arange(1, 9).reshape({2, 4});
    const ArrD wrong = x.reshape({2, 2, 2}), right = x.reshape({2, 2, 2}).swapaxes(0, 1);  // (heads, tokens, 2)
    Figure fig(12, 5.8);
    Axes& a = canvas(fig.axes(), -0.3, 22.3, -3.9, 8.4);
    const auto shade = [](const ArrD& t) { return [&t](i64 i, i64 j) { return quarter(t(i, j)); }; };
    draw_table(a, 9, 7.4, x, shade(x));
    a.text(8.7, 6.9, "token 0", ha("right"), va("center"), fontsize(11));
    a.text(8.7, 5.9, "token 1", ha("right"), va("center"), fontsize(11));
    a.text(11, 7.75, "2 tokens, 4 numbers each", ha("center"), fontsize(11.5), bold());
    for (int side = 0; side < 2; ++side) {
        const ArrD& h = side == 0 ? wrong : right;
        const ArrD memory = h.reshape({1, 8});
        const double x0 = side == 0 ? 1 : 13;
        const std::string tone = side == 0 ? RED : GREEN;
        a.text(x0 + 4, 4.35,
               side == 0 ? "reshape to (heads, tokens, 2) at once" : "reshape to (tokens, heads, 2), then swap",
               ha("center"), fontsize(12), bold(), color(tone));
        draw_table(a, x0, 3.7, memory, shade(memory));
        a.text(x0 + 4, 2.1, side == 0 ? "read row by row: the old order" : "read row by row: a new order", ha("center"),
               fontsize(10.5), color(GREY));
        for (i64 k = 0; k < 2; ++k) {
            const ArrD head = h.row(k);
            const double hx = x0 + 0.5 + 5 * static_cast<double>(k);
            draw_table(a, hx, 0.6, head, shade(head));
            a.text(hx + 1, 0.9, f("head {}", k), ha("center"), fontsize(11));
        }
        a.text(x0 + 4, -2.3, side == 0 ? "head 0 sees token 0 only: wrong" : "every head sees a piece of every token",
               ha("center"), va("top"), fontsize(12), bold(), color(tone));
    }
    a.text(11, -3.75, "Both results have the shape (heads, tokens, 2) = (2, 2, 2).", ha("center"), fontsize(11));
    save(fig, "heads");
}

// ---------------------------------------------------------------- 5. broadcasting and stacks

void fig_broadcast() {
    const ArrD x = ArrD::of({{1, 2, 3}, {4, 5, 6}}), bias = ArrD::of({{10, 20, 30}}), centre = mean(x, 1, true);
    Figure fig(12.5, 5.4);
    Axes& a = canvas(fig.axes(), -0.4, 26.4, -6.3, 4.5);
    const auto sign = [&](double at, double y, const std::string& s) {
        a.text(at, y, s, ha("center"), va("center"), fontsize(15));
    };
    const auto name = [&](double at, double y, const std::string& s) {
        a.text(at, y, s, ha("center"), fontsize(11), color(GREY));
    };
    // One row for every row.
    draw_table(a, 0, 3, x, plain(PALE));
    sign(3.6, 2, "+");
    draw_table(a, 4.2, 3, bias, plain(MID_ORANGE));
    draw_table(a, 4.2, 2, bias, plain("#fff6ec"), "--");
    sign(7.8, 2, "=");
    draw_table(a, 8.4, 3, x + bias, plain(PALE_GREEN));
    name(1.5, 0.35, "(2, 3)");
    name(5.7, 0.35, "(3,)");
    name(9.9, 0.35, "(2, 3)");
    a.text(5.7, 3.6, "a bias: one row, used for every row", ha("center"), fontsize(12), bold());
    // One number per row.
    draw_table(a, 14.6, 3, x, plain(PALE));
    sign(18.2, 2, "−");
    draw_table(a, 18.8, 3, centre, plain(MID_ORANGE));
    draw_table(a, 19.8, 3, concat<double>({centre, centre}, 1), plain("#fff6ec"), "--");
    sign(22.4, 2, "=");
    draw_table(a, 23, 3, x - centre, plain(PALE_GREEN));
    name(16.1, 0.35, "(2, 3)");
    name(20.3, 0.35, "(2, 1)");
    name(24.5, 0.35, "(2, 3)");
    a.text(20.3, 3.6, "the mean of each row: one number per row", ha("center"), fontsize(12), bold());
    // A stack of tables times one matrix.
    const auto sheets = [&](double x0, int cols, const std::string& face) {
        for (int s = 1; s >= 0; --s) {
            const double dx = 0.55 * s, dy = 0.45 * s;
            a.rect(x0 + dx, -4.6 + dy, cols, 2, fc(face), ec(LINE), lw(1.2), zorder(2 - s));
            for (int j = 1; j < cols; ++j)
                a.plot({x0 + dx + j, x0 + dx + j}, {-4.6 + dy, -2.6 + dy}, color(LINE), lw(0.7), zorder(2.1 - s));
            a.plot({x0 + dx, x0 + dx + cols}, {-3.6 + dy, -3.6 + dy}, color(LINE), lw(0.7), zorder(2.1 - s));
        }
    };
    sheets(5.4, 3, PALE);
    sign(9.8, -3.4, "@");
    a.rect(10.7, -5.1, 4, 3, fc(MID_ORANGE), ec(LINE), lw(1.2));
    for (int j = 1; j < 4; ++j) a.plot({10.7 + j, 10.7 + j}, {-5.1, -2.1}, color(LINE), lw(0.7));
    for (int i = 1; i < 3; ++i) a.plot({10.7, 14.7}, {-5.1 + i, -5.1 + i}, color(LINE), lw(0.7));
    sign(15.6, -3.4, "=");
    sheets(16.6, 4, PALE_GREEN);
    name(7.2, -5.9, "(B, 2, 3)");
    name(12.7, -5.9, "(3, 4)");
    name(18.9, -5.9, "(B, 2, 4)");
    a.text(13, -1.35, "a stack of B tables, all multiplied by the same matrix", ha("center"), fontsize(12), bold());
    save(fig, "broadcasting");
}

// ---------------------------------------------------------------- 6. special matrices

void fig_zoo() {
    const i64 n = 8;
    Generator rng(5);
    ArrD any({n, n}), diagonal({n, n}), permutation({n, n}), rotation({n, n}), band({n, n}), chats({n, n}),
        toeplitz({n, n}), sparse({n, n});
    for (double& v : any) v = rng.uniform(-1, 1);
    const std::vector<i64> to = {3, 0, 6, 1, 7, 4, 2, 5};
    for (i64 i = 0; i < n; ++i) {
        diagonal(i, i) = 0.25 + 0.75 * rng.random();
        permutation(i, to[static_cast<std::size_t>(i)]) = 1;
        for (i64 j = 0; j < n; ++j) {
            band(i, j) = j <= i && i - j < 3;
            chats(i, j) = j <= i && (i < 5) == (j < 5);
            toeplitz(i, j) = std::cos(0.8 * static_cast<double>(i - j));
        }
    }
    for (i64 k = 0; k < n / 2; ++k) {  // RoPE: every pair of numbers turns by its own angle
        const double t = 1.1 / std::pow(1.6, static_cast<double>(k));
        rotation(2 * k, 2 * k) = rotation(2 * k + 1, 2 * k + 1) = std::cos(t);
        rotation(2 * k, 2 * k + 1) = std::sin(t);
        rotation(2 * k + 1, 2 * k) = -std::sin(t);
    }
    for (int k = 0; k < 6; ++k) sparse(rng.integers(0, n), rng.integers(0, n)) = rng.uniform(0.4, 1);
    add_cmap("signed", {ORANGE, "#ffffff", BLUE});
    const std::vector<std::pair<std::string, ArrD>> zoo = {{"any matrix", any},
                                                           {"identity", eye(n)},
                                                           {"diagonal", diagonal},
                                                           {"permutation", permutation},
                                                           {"rotations of pairs", rotation},
                                                           {"triangular\n(causal mask)", tril(ones({n, n}))},
                                                           {"band\n(sliding window)", band},
                                                           {"block-diagonal\n(two packed chats)", chats},
                                                           {"Toeplitz\n(only i − j counts)", toeplitz},
                                                           {"sparse", sparse}};
    Figure fig(12.5, 5.9);
    auto ax = fig.subplots(2, 5);
    for (std::size_t k = 0; k < zoo.size(); ++k) {
        Axes& a = *ax[k];
        a.imshow(zoo[k].second, cmap("signed"), vmin(-1), vmax(1));
        for (i64 g = 0; g <= n; ++g) {
            const double at = static_cast<double>(g) - 0.5, end = static_cast<double>(n) - 0.5;
            a.plot({at, at}, {-0.5, end}, color("#cccccc"), lw(0.6));
            a.plot({-0.5, end}, {at, at}, color("#cccccc"), lw(0.6));
        }
        a.set_xticks({});
        a.set_yticks({});
        a.spines("top right bottom left", false);
        a.set_title(zoo[k].first, fontsize(12));
    }
    save(fig, "zoo");
}

// ---------------------------------------------------------------- 7. one product on two GPUs

void fig_split() {
    const ArrD x = ArrD::of({{1, 2}}), W = ArrD::of({{1, 2}, {3, 4}});
    Figure fig(12.5, 4.5);
    Axes& a = canvas(fig.axes(), -2.6, 24, -4.9, 5.1);
    const auto sign = [&](double at, double y, const std::string& s) {
        a.text(at, y, s, ha("center"), va("center"), fontsize(15));
    };
    const auto gpu = [&](double at, double y, int k) {
        a.text(at, y, f("GPU {}", k), ha("right"), va("center"), fontsize(11.5), bold(), color(k == 0 ? BLUE : ORANGE));
    };
    const std::vector<std::string> face = {MID_BLUE, MID_ORANGE};
    // By columns: every GPU needs the whole input and finishes one part.
    a.text(3.6, 4.4, "Split by columns: finished parts", ha("center"), fontsize(12.5), bold());
    for (i64 k = 0; k < 2; ++k) {
        const double y = 3.2 - 3.2 * static_cast<double>(k);
        gpu(-0.4, y - 1, static_cast<int>(k));
        draw_table(a, 0, y - 0.5, x, plain("#ffffff"));
        sign(2.6, y - 1, "×");
        draw_table(a, 3.2, y, W.slice(k, k + 1, 1), plain(face[static_cast<std::size_t>(k)]));
        sign(4.8, y - 1, "=");
        draw_table(a, 5.4, y - 0.5, matmul(x, W.slice(k, k + 1, 1)), plain(face[static_cast<std::size_t>(k)]));
    }
    a.text(0, -4.25, "side by side:", va("center"), fontsize(11.5));
    draw_table(a, 5.4, -3.75, matmul(x, W), [&](i64, i64 j) { return face[static_cast<std::size_t>(j)]; });
    // By rows: every GPU needs a part of the input and computes a part of every sum.
    a.text(19, 4.4, "Split by rows: partial sums", ha("center"), fontsize(12.5), bold());
    for (i64 k = 0; k < 2; ++k) {
        const double y = 2.7 - 3.2 * static_cast<double>(k);
        gpu(15, y - 0.5, static_cast<int>(k));
        draw_table(a, 15.4, y, x.slice(k, k + 1, 1), plain(face[static_cast<std::size_t>(k)]));
        sign(17, y - 0.5, "×");
        draw_table(a, 17.6, y, W.slice(k, k + 1, 0), plain(face[static_cast<std::size_t>(k)]));
        sign(20.2, y - 0.5, "=");
        draw_table(a, 20.8, y, matmul(x.slice(k, k + 1, 1), W.slice(k, k + 1, 0)),
                   plain(face[static_cast<std::size_t>(k)]));
    }
    a.text(15.4, -4.25, "added (all-reduce):", va("center"), fontsize(11.5));
    draw_table(a, 20.8, -3.75, matmul(x, W), plain(PALE_GREEN));
    a.plot({11.2, 11.2}, {-4.8, 4.8}, color("#cccccc"), lw(1));
    save(fig, "split");
}

// ---------------------------------------------------------------- 8. equations and the determinant

void fig_equations() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 3);
    const std::vector<double> t = {0, 10};
    const auto lines = [&](Axes& a) {
        a.set_xlim(0, 10.6);
        a.set_ylim(0, 10.6);
        a.set_xticks({0, 2, 4, 6, 8, 10});
        a.set_xlabel("a");
        a.set_ylabel("b");
    };
    Axes& one = *ax[0];
    const ArrD d = solve(ArrD::of({{1, 1}, {1, 2}}), ArrD::of({10, 17}));
    one.plot(t, std::vector<double>{10, 0}, color(BLUE), lw(2.4));
    one.plot(t, std::vector<double>{8.5, 3.5}, color(ORANGE), lw(2.4));
    one.plot({d[0]}, {d[1]}, "o", color(GREEN), ms(11), zorder(4));
    one.text(5.8, 2.6, "a + b = 10", ha("right"), fontsize(11.5), color(BLUE), bold());
    one.text(6.3, 6, "a + 2b = 17", fontsize(11.5), color(ORANGE), bold());
    one.text(d[0] + 0.45, d[1] + 0.35, f("a = {:g}, b = {:g}", d[0], d[1]), fontsize(11.5), color(GREEN), bold());
    lines(one);
    one.set_title("Determinant 1: one solution");
    Axes& many = *ax[1];
    many.plot(t, std::vector<double>{10, 0}, color(BLUE), lw(5));
    many.plot(t, std::vector<double>{10, 0}, color(ORANGE), lw(2), ls("--"));
    for (int k = 1; k < 10; k += 2)
        many.plot({static_cast<double>(k)}, {10.0 - k}, "o", color(GREEN), ms(7), zorder(4));
    many.text(4.1, 7.6, "a + b = 10", fontsize(11.5), color(BLUE), bold());
    many.text(4.9, 6.6, "2a + 2b = 20", fontsize(11.5), color(ORANGE), bold());
    many.text(0.4, 0.7, "every point of\nthe line fits", fontsize(11.5), color(GREEN), bold());
    lines(many);
    many.set_title("Determinant 0: the same line twice");
    Axes& area = *ax[2];
    const Point p = {3, 1}, q = {1, 2};
    const double k = q.first / p.first;
    const Point r = {0, q.second - k * p.second};
    const double det_ = det(ArrD::of({{p.first, p.second}, {q.first, q.second}}));
    area.polygon({{0, 0}, p, {p.first + q.first, p.second + q.second}, q}, fc(PALE), ec(BLUE), lw(2), alpha(0.9));
    area.polygon({{0, 0}, p, {p.first + r.first, p.second + r.second}, r}, fc("none"), ec(ORANGE), lw(2), ls("--"));
    area.polygon({{0, 0}, {p.first, 0}, {p.first, r.second}, r}, fc("none"), ec(GREEN), lw(2.4), zorder(1.5));
    area.arrow({2.4, 2.85}, {1.2, 2.45}, color(ORANGE), lw(1.8), shrink(0));
    area.text(1.75, 2.85, "1. slides", ha("right"), fontsize(11), color(ORANGE));
    area.arrow({3.12, 2.45}, {3.12, 1.45}, color(GREEN), lw(1.8), shrink(0));
    area.text(3.6, 1.75, "2. slides", va("center"), fontsize(11), color(GREEN));
    area.text(1.75, 1.2, f("area {:g}\neach time", det_), ha("center"), va("center"), fontsize(12), bold());
    area.text(3.12, 0.85, "(3, 1)", fontsize(11), color(BLUE), bbox("white", "none", 0.1));
    area.text(1.0, 2.12, "(1, 2)", ha("right"), fontsize(11), color(BLUE), bbox("white", "none", 0.05));
    area.text(-0.12, 1.45, "(0, 5/3)", ha("right"), fontsize(11), color(ORANGE));
    area.text(3.0, -0.35, "(3, 0)", ha("center"), fontsize(11), color(GREEN));
    area.set_xlim(-1.3, 4.6);
    area.set_ylim(-1.2, 4.7);
    area.set_aspect_equal();
    area.set_xticks({0, 1, 2, 3, 4});
    area.set_yticks({0, 1, 2, 3, 4});
    area.set_title("Sliding a side keeps the area");
    save(fig, "equations");
}

// ---------------------------------------------------------------- 9. rank

void fig_rank() {
    const ArrD full = ArrD::of({{2, 1}, {-1, 1}}), flat = ArrD::of({{2, 1}, {-1, -0.5}});
    const auto places = [](const ArrD& W) {  // how many different points the 25 grid points become
        std::set<Point> p;
        for (int x = -2; x <= 2; ++x)
            for (int y = -2; y <= 2; ++y) p.insert(image_of(x, y, W));
        return p.size();
    };
    const std::vector<std::pair<std::string, ArrD>> panels = {
        {"Input: 25 points", eye(2)},
        {f("Rank {}: still {} points", matrix_rank(full), places(full)), full},
        {f("Rank {}: {} points, all on one line", matrix_rank(flat), places(flat)), flat}};
    Figure fig(12.5, 4.1);
    auto ax = fig.subplots(1, 3);
    for (std::size_t k = 0; k < 3; ++k) {
        Axes& a = *ax[k];
        const ArrD& W = panels[k].second;
        const auto line = [&](Point p, Point q) {
            a.plot({p.first, q.first}, {p.second, q.second}, color("#c4c4c4"), lw(1), zorder(1));
        };
        for (int i = -2; i <= 2; ++i) {
            line(image_of(i, -2, W), image_of(i, 2, W));
            line(image_of(-2, i, W), image_of(2, i, W));
        }
        for (int x = -2; x <= 2; ++x)
            for (int y = -2; y <= 2; ++y) {  // the colour is the place where the flat function sends the point
                const Point p = image_of(x, y, W);
                a.plot({p.first}, {p.second}, "o", color(cmap_color("plasma", 0.05 + 0.85 * (2.0 * x - y + 6) / 12)),
                       ms(8), zorder(3));
            }
        a.set_xlim(-6.8, 6.8);
        a.set_ylim(-4.6, 4.6);
        a.set_aspect_equal();
        a.set_xticks({-6, -3, 0, 3, 6});
        a.set_yticks({-3, 0, 3});
        a.set_title(panels[k].first);
    }
    save(fig, "rank");
}

// ---------------------------------------------------------------- 10. outer products

void fig_outer() {
    const ArrD u1 = ArrD::of({1, 2, 3}), v1 = ArrD::of({4, 5}), u2 = ArrD::of({1, 0, 1}), v2 = ArrD::of({1, -1});
    const ArrD first = outer(u1, v1), second = outer(u2, v2);
    Figure fig(12, 4.2);
    Axes& a = canvas(fig.axes(), -0.4, 19.4, -1.1, 5.6);
    const auto piece = [&](double x, const ArrD& u, const ArrD& v, const ArrD& t, const std::string& strong,
                           const std::string& pale) {
        draw_table(a, x, 3, u.reshape({3, 1}), plain(strong));
        draw_table(a, x + 1.4, 4.4, v.reshape({1, 2}), plain(strong));
        draw_table(a, x + 1.4, 3, t, plain(pale));
    };
    piece(0, u1, v1, first, MID_BLUE, PALE);
    piece(6.4, u2, v2, second, MID_ORANGE, PALE_ORANGE);
    a.text(5, 1.5, "+", ha("center"), va("center"), fontsize(18));
    a.text(11.6, 1.5, "=", ha("center"), va("center"), fontsize(18));
    const ArrD left = stack<double>({u1, u2}, 1), top = stack<double>({v1, v2}, 0), total = matmul(left, top);
    draw_table(a, 13.4, 3, left, [](i64, i64 j) { return j == 0 ? MID_BLUE : MID_ORANGE; });
    draw_table(a, 15.8, 5.4, top, [](i64 i, i64) { return i == 0 ? MID_BLUE : MID_ORANGE; });
    draw_table(a, 15.8, 3, total, plain(PALE_GREEN));
    a.text(1.7, -0.75, "rank 1", ha("center"), fontsize(12), bold(), color(BLUE));
    a.text(8.1, -0.75, "rank 1", ha("center"), fontsize(12), bold(), color(ORANGE));
    a.text(15.7, -0.75, f("rank {}: a product with 2 in the middle", matrix_rank(total)), ha("center"), fontsize(12),
           bold(), color(GREEN));
    a.text(13.2, 1.5, "A", ha("right"), va("center"), fontsize(13), bold());
    a.text(18.05, 4.4, "B", va("center"), fontsize(13), bold());
    a.text(18.05, 1.5, "AB", va("center"), fontsize(13), bold());
    save(fig, "outer");
}

// ---------------------------------------------------------------- 11. LoRA to scale

void fig_lora() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2, {{1.2, 1}, {}, 0.12, 0});
    const double d = 128, r = 8;
    Axes& a = canvas(*ax[0], -8, 330, -40, 150);
    a.rect(0, 0, d, d, fc(PALE), ec(BLUE), lw(1.6));
    a.text(d / 2, d / 2, f("ΔW\n{:g} × {:g}\n= {:,.0f} numbers", d, d, d * d), ha("center"), va("center"), fontsize(12),
           bold());
    a.text(d + 17, d / 2, "=", ha("center"), va("center"), fontsize(18));
    a.rect(d + 34, 0, r, d, fc(MID_ORANGE), ec(ORANGE), lw(1.6));
    a.rect(d + 34 + r + 8, d - r, d, r, fc(MID_ORANGE), ec(ORANGE), lw(1.6));
    a.text(d + 34 + r / 2, d + 6, "A", ha("center"), fontsize(12.5), bold());
    a.text(d + 34 + r + 8 + d / 2, d + 6, "B", ha("center"), fontsize(12.5), bold());
    a.text(d + 34 + r + 8 + d / 2, d / 2, f("{:g} × {:g}  and  {:g} × {:g}\n= {:,.0f} numbers", d, r, r, d, 2 * d * r),
           ha("center"), va("center"), fontsize(12), bold());
    a.text(160, -26, "drawn to scale", ha("center"), fontsize(10.5), color(GREY));
    a.set_title(f("Two thin tables make a big one (r = {:g})", r));
    Axes& b = *ax[1];
    std::vector<double> width, share;
    for (double w = 64; w <= 16384; w *= 2) {
        width.push_back(w);
        share.push_back(100 * 2 * r * w / (w * w));
    }
    b.plot(width, share, "o-", color(ORANGE), lw(2.2), ms(5));
    for (const double w : {128.0, 4096.0}) {
        const double s = 100 * 2 * r / w;
        b.plot({w}, {s}, "o", color(BLUE), ms(9), zorder(4));
        b.text(w * 1.18, s * 1.12, f("d = {:,.0f}: {:.3g}%", w, s), fontsize(11), color(BLUE), bold());
    }
    b.set_xscale("log", 2);
    b.set_yscale("log");
    b.set_xticks({64, 256, 1024, 4096, 16384}, {"64", "256", "1024", "4096", "16384"});
    b.set_yticks({0.1, 1, 10}, {"0.1%", "1%", "10%"});
    b.set_xlabel("width d of the layer");
    b.set_ylabel("numbers in A and B, in % of d²");
    b.set_title("The wider the layer, the smaller the share (r = 8)");
    save(fig, "lora");
}

// ---------------------------------------------------------------- 12. the shapes of attention

void fig_shapes() {
    Figure fig(12.5, 5);
    Axes& a = canvas(fig.axes(), -0.2, 26.2, -5.9, 4.1);
    const auto box = [&](double x, double y, double w, const std::string& what, const std::string& shape,
                         const std::string& face) {
        a.box(x + w / 2, y, w, 1.7, "", fc(face), ec(LINE), rounding(0.18));
        a.text(x + w / 2, y + 0.32, what, ha("center"), va("center"), fontsize(11), zorder(4));
        a.text(x + w / 2, y - 0.36, shape, ha("center"), va("center"), fontsize(12), bold(), zorder(4));
    };
    const auto step = [&](double x0, double x1, double y, const std::string& above, const std::string& below) {
        a.arrow({x0, y}, {x1, y}, color("#444444"), lw(1.6), shrink(0));
        a.text((x0 + x1) / 2, y + 0.3, above, ha("center"), fontsize(10.5));
        a.text((x0 + x1) / 2, y - 0.3, below, ha("center"), va("top"), fontsize(10.5), color(RED));
    };
    const double top = 2.9, mid = -0.9, low = -4.7;
    box(0, top, 4.2, "tokens x", "(B, T, C)", PALE);
    step(4.4, 9.2, top, "@ W_qkv (C, 3C)", "C and C disappear");
    box(9.4, top, 4.2, "q, k, v in one table", "(B, T, 3C)", PALE);
    step(13.8, 19.8, top, "cut into 3, reshape, swap", "C = nh · hs");
    box(20, top, 6, "q, k and v, each", "(B, nh, T, hs)", PALE_GREEN);
    a.arrow({23, top - 0.95}, {23, mid + 0.95}, color("#444444"), lw(1.6), shrink(0));
    box(20, mid, 6, "q and k flipped", "(B, nh, T, hs) @ (B, nh, hs, T)", PALE_GREEN);
    step(19.8, 15.8, mid, "q @ kᵀ", "hs and hs disappear");
    box(9.6, mid, 6, "scores, plus mask (T, T)", "(B, nh, T, T)", PALE_ORANGE);
    step(9.4, 6.2, mid, "@ v", "T and T disappear");
    box(0, mid, 6, "one row per head and token", "(B, nh, T, hs)", PALE_GREEN);
    a.arrow({3, mid - 0.95}, {3, low + 0.95}, color("#444444"), lw(1.6), shrink(0));
    a.text(3.3, (mid + low) / 2, "swap back, reshape", va("center"), fontsize(10.5));
    box(0, low, 6, "heads side by side", "(B, T, nh · hs) = (B, T, C)", PALE);
    step(6.2, 11.2, low, "@ W_o (C, C)", "C and C disappear");
    box(11.4, low, 4.2, "output", "(B, T, C)", PALE);
    a.text(16.2, low, "the same shape as x, so blocks can be stacked", va("center"), fontsize(11), color(GREY));
    save(fig, "shapes");
}

}  // namespace

int main() {
    fig_basis();
    fig_paths();
    fig_order();
    fig_heads();
    fig_broadcast();
    fig_zoo();
    fig_split();
    fig_equations();
    fig_rank();
    fig_outer();
    fig_lora();
    fig_shapes();
    print("12 figures saved to matrices/images/");
}
