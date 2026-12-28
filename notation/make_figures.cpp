/// Draw the pictures used in notation/README.md (saved to notation/images/). Every number in them is
/// computed here.
///
///     ./run notation/make_figures
#include <cmath>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/text.hpp"

using namespace lab;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#c75b00", GREEN = "#2e7d32", RED = "#c62828", PURPLE = "#7b1fa2",
                  GREY = "#777777", BLACK = "#1a1a1a";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", SKY = "#8fb8ee", PAPER = "#f6f6f6", EDGE = "#bbbbbb";

void save(Figure& fig, const std::string& name) { fig.save("notation/images/" + name + ".svg"); }

/// An empty drawing area in which one unit is one point (1/72 inch).
Axes& canvas(Figure& fig, double width, double height) {
    Axes& a = fig.add_axes(0, 0, 1, 1);
    a.set_xlim(0, width);
    a.set_ylim(0, height);
    a.axis_off();
    return a;
}

/// One line of code in several colours. Returns the middle of each piece, for the number tags.
std::vector<double> code(Axes& a, double x, double y, const std::vector<std::pair<std::string, std::string>>& pieces,
                         double size) {
    std::vector<double> middle;
    const double w = 0.602 * size;  // every character of a mono font has the same width
    double column = 0;
    for (const auto& [text, c] : pieces) {
        const double lead = static_cast<double>(text.size() - lstrip(text).size()),
                     n = static_cast<double>(utf8_len(text));
        a.text(x + (column + lead) * w, y, strip(text), mono(), fontsize(size), color(c), va("center"));
        middle.push_back(x + (column + (lead + n) / 2) * w);
        column += n;
    }
    return middle;
}

/// A small numbered circle: the same number marks the same thing in the formula and in the code.
void tag(Axes& a, double x, double y, int number, const std::string& c) {
    a.circle(x, y, 8, fc(c), ec("none"), zorder(4));
    a.text(x, y, std::to_string(number), ha("center"), va("center"), fontsize(10.5), color("white"), bold(), zorder(5));
}

// ---------------------------------------------------------------- 1. the small signs around a letter

void fig_anatomy() {
    const double W = 800, H = 290;
    Figure fig(W / 72, H / 72);
    Axes& a = canvas(fig, W, H);
    // The symbol: x hat, index i j, squared.
    const double x = 196, y = 142;
    a.text(x, y, "x", fontsize(120), italic(), ha("center"), va("center"));
    a.plot({x - 17, x + 2, x + 21}, {y + 48, y + 66, y + 48}, color(ORANGE), lw(5));
    a.text(x + 36, y - 38, "ij", fontsize(46), italic(), va("center"), color(GREEN));
    a.text(x + 36, y + 52, "2", fontsize(46), va("center"), color(PURPLE));
    a.text(92, 262, "a mark: a new name\n\"x hat\", an estimate of x", ha("center"), va("center"), fontsize(11),
           color(ORANGE));
    a.arrow({140, 243}, {x - 14, y + 66}, color(ORANGE), lw(1.3), arrowstyle("->"));
    a.text(62, 142, "the name", ha("center"), va("center"), fontsize(11));
    a.arrow({92, 142}, {x - 42, y - 4}, color(BLACK), lw(1.3), arrowstyle("->"));
    a.text(292, y + 62, "above: a power\n\"squared\", x times x", va("center"), fontsize(11), color(PURPLE));
    a.text(292, y - 42, "below: an index\nwhich one? row i, column j", va("center"), fontsize(11), color(GREEN));
    a.text(20, 40, "in C++", va("center"), fontsize(11), color(GREY));
    code(a, 72, 40, {{"x_hat", ORANGE}, {"[i][j]", GREEN}, {" * x_hat[i][j]", PURPLE}}, 15);

    // The table W, with the cell in row 2 and column 3.
    const std::vector<std::vector<int>> table = {{4, 0, 9, 1}, {3, 8, 7, 5}, {6, 2, 0, 4}};
    const double left = 545, top = 205, s = 44;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c) {
            const bool hit = r == 1 && c == 2;
            a.rect(left + c * s, top - (r + 1) * s, s, s,
                   fc(hit                ? "#8fd18f"
                      : r == 1 || c == 2 ? "#e6f4e6"
                                         : "white"),
                   ec(EDGE), lw(1));
            a.text(left + (c + 0.5) * s, top - (r + 0.5) * s,
                   std::to_string(table[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)]), ha("center"),
                   va("center"), fontsize(hit ? 17 : 13), hit ? bold() : color(GREY));
        }
    for (int c = 0; c < 4; ++c)
        a.text(left + (c + 0.5) * s, top + 12, std::to_string(c + 1), ha("center"), va("center"), fontsize(11),
               color(c == 2 ? GREEN : GREY));
    for (int r = 0; r < 3; ++r)
        a.text(left - 12, top - (r + 0.5) * s, std::to_string(r + 1), ha("center"), va("center"), fontsize(11),
               color(r == 1 ? GREEN : GREY));
    a.text(left + 2 * s, top + 32, "column j", ha("center"), va("center"), fontsize(11), color(GREEN));
    a.text(left - 30, top - 1.5 * s, "row i", ha("center"), va("center"), fontsize(11), color(GREEN), rotation(90));
    a.text(left + 2 * s, 268, "$W_{23} = 7$", ha("center"), va("center"), fontsize(18));
    a.text(left + 2 * s, 40, "row 2, column 3, in C++", ha("center"), va("center"), fontsize(11), color(GREY));
    a.text(left + 2 * s, 20, "W[1][2]", ha("center"), va("center"), fontsize(14), mono(), color(GREEN));
    save(fig, "anatomy");
}

// ---------------------------------------------------------------- 2. a sum is a loop

void fig_formula_to_loop() {
    const double W = 800, H = 262;
    Figure fig(W / 72, H / 72);
    Axes& a = canvas(fig, W, H);
    // The formula.
    const double y = 142;
    a.text(20, y, "z  =", fontsize(30), va("center"));
    a.text(119, y + 2, "Σ", fontsize(58), ha("center"), va("center"), color(BLUE));
    a.text(119, y + 48, "n", fontsize(19), italic(), ha("center"), va("center"), color(GREEN));
    a.text(119, y - 46, "i = 1", fontsize(19), italic(), ha("center"), va("center"), color(ORANGE));
    a.text(155, y, "$w_i\\,x_i$", fontsize(32), va("center"), color(PURPLE));
    a.text(238, y, "+  b", fontsize(30), va("center"), color(RED));
    tag(a, 88, y + 22, 1, BLUE);
    tag(a, 84, y - 46, 2, ORANGE);
    tag(a, 97, y + 49, 3, GREEN);
    tag(a, 186, y + 32, 4, PURPLE);
    tag(a, 268, y + 32, 5, RED);
    a.arrow({312, y}, {352, y}, color(GREY), lw(2), shrink(0));
    // The loop, with the same numbers.
    a.box(576, 130, 420, 244, "", fc(PAPER), ec(EDGE), lw(1), rounding(8), zorder(0.5));
    const double x = 384, size = 14.5;
    auto m = code(a, x, 214, {{"double z = 0;", BLUE}}, size);
    tag(a, m[0], 233, 1, BLUE);
    a.text(x + 160, 214, "start with nothing", va("center"), fontsize(10.5), color(GREY));
    m = code(a, x, 160, {{"for (", BLACK}, {"int i = 1", ORANGE}, {"; ", BLACK}, {"i <= n", GREEN}, {"; ++i)", BLACK}},
             size);
    tag(a, m[1], 179, 2, ORANGE);
    tag(a, m[3], 179, 3, GREEN);
    a.text(x + 258, 160, "the last i is n", va("center"), fontsize(10.5), color(GREY));
    m = code(a, x, 106, {{"    z +=", BLUE}, {" w[i - 1] * x[i - 1]", PURPLE}, {";", BLACK}}, size);
    tag(a, m[0], 125, 1, BLUE);
    tag(a, m[1], 125, 4, PURPLE);
    a.text(x + 273, 106, "$x_1$ is x[0]", va("center"), fontsize(10.5), color(GREY));
    m = code(a, x, 52, {{"z += b;", RED}}, size);
    tag(a, m[0], 71, 5, RED);
    a.text(x + 160, 52, "after the loop: added once", va("center"), fontsize(10.5), color(GREY));
    // The numbers of the neuron.
    const std::vector<double> in = {1, 2, 3}, weight = {2, 0.5, -1};
    double z = 0;
    std::string steps = "z = 0";
    for (std::size_t i = 0; i < 3; ++i) {
        z += weight[i] * in[i];
        steps += f("  →  {:g}", z);
    }
    a.text(20, 42, f("With the neuron of lesson 1:\n{}  →  {:g}", steps, z + 4), va("center"), fontsize(11.5),
           linespacing(1.5));
    save(fig, "formula_to_loop");
}

// ---------------------------------------------------------------- 3. two sums, and what stands below

void fig_nested_sum() {
    const std::vector<std::vector<int>> t = {{1, 2, 3, 4}, {2, 0, 1, 3}, {5, 1, 0, 2}};
    const double W = 820, H = 300;
    Figure fig(W / 72, H / 72);
    Axes& a = canvas(fig, W, H);
    const double left = 40, top = 232, s = 44;
    std::vector<int> rows(3, 0), cols(4, 0);
    int total = 0;
    for (std::size_t r = 0; r < 3; ++r)
        for (std::size_t c = 0; c < 4; ++c) {
            rows[r] += t[r][c];
            cols[c] += t[r][c];
            total += t[r][c];
            a.rect(left + static_cast<double>(c) * s, top - static_cast<double>(r + 1) * s, s, s, fc("white"), ec(EDGE),
                   lw(1));
            a.text(left + (static_cast<double>(c) + 0.5) * s, top - (static_cast<double>(r) + 0.5) * s,
                   std::to_string(t[r][c]), ha("center"), va("center"), fontsize(14));
        }
    std::string by_rows, by_cols;
    for (std::size_t r = 0; r < 3; ++r) {
        a.rect(left + 4 * s + 8, top - static_cast<double>(r + 1) * s + 5, s, s - 10, fc(PALE), ec("none"));
        a.text(left + 4.5 * s + 8, top - (static_cast<double>(r) + 0.5) * s, std::to_string(rows[r]), ha("center"),
               va("center"), fontsize(14), bold(), color(BLUE));
        by_rows += (r ? " + " : "") + std::to_string(rows[r]);
    }
    for (std::size_t c = 0; c < 4; ++c) {
        a.rect(left + static_cast<double>(c) * s + 5, top - 4 * s - 8, s - 10, s, fc(PALE_ORANGE), ec("none"));
        a.text(left + (static_cast<double>(c) + 0.5) * s, top - 3.5 * s - 8, std::to_string(cols[c]), ha("center"),
               va("center"), fontsize(14), bold(), color(ORANGE));
        by_cols += (c ? " + " : "") + std::to_string(cols[c]);
    }
    a.text(left + 4.5 * s + 8, top - 3.5 * s - 8, std::to_string(total), ha("center"), va("center"), fontsize(18),
           bold(), color(GREEN));
    a.text(left + 2 * s, top + 40, "Rows first or columns first: the same 12 numbers", ha("center"), va("center"),
           fontsize(12), bold());
    a.text(left + 5 * s + 22, top - 1.5 * s, f("each row, then all rows:\n{} = {}", by_rows, total), va("center"),
           fontsize(11), color(BLUE), linespacing(1.4));
    a.text(left, 22, f("each column, then all columns: {} = {}", by_cols, total), va("center"), fontsize(11),
           color(ORANGE));

    // Which cells does the sign visit?
    struct Mini {
        std::string head, note;
        bool (*in)(int i, int j);
    };
    const std::vector<Mini> minis = {{"$\\sum_i$  $\\sum_j$", "every cell", [](int, int) { return true; }},
                                     {"$\\sum_{i < j}$", "every pair once", [](int i, int j) { return i < j; }},
                                     {"$\\sum_j$  for i = 2", "one row", [](int i, int) { return i == 1; }},
                                     {"$\\delta_{ij}$", "is 1 where i = j", [](int i, int j) { return i == j; }}};
    a.text(645, top + 40, "What stands below the sign chooses the cells", ha("center"), va("center"), fontsize(12),
           bold());
    const double q = 17;
    for (std::size_t k = 0; k < minis.size(); ++k) {
        const double x = 500 + 165 * static_cast<double>(k % 2), y = top - 6 - 122 * static_cast<double>(k / 2);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                a.rect(x + j * q, y - (i + 1) * q, q, q, fc(minis[k].in(i, j) ? SKY : "white"), ec(EDGE), lw(0.8));
        a.text(x + 4 * q + 10, y - 1.5 * q, minis[k].head, va("center"), fontsize(15));
        a.text(x + 4 * q + 10, y - 3 * q, minis[k].note, va("center"), fontsize(10.5), color(GREY));
    }
    save(fig, "nested_sum");
}

// ---------------------------------------------------------------- 4. intervals

void fig_intervals() {
    const double W = 820, H = 268;
    Figure fig(W / 72, H / 72);
    Axes& a = canvas(fig, W, H);
    // Left: four kinds of ends between 3 and 6.
    const auto at = [](double v) { return 110 + (v - 2) * 46; };
    struct Kind {
        std::string name;
        bool lo, hi;
    };
    const std::vector<Kind> kinds = {
        {"[3, 6]", true, true}, {"[3, 6)", true, false}, {"(3, 6]", false, true}, {"(3, 6)", false, false}};
    a.text(190, 250, "A square bracket keeps the end, a round one leaves it out", ha("center"), va("center"),
           fontsize(12), bold());
    for (int v = 2; v <= 7; ++v) {
        a.vline(at(v), 36, 218, color("#e2e2e2"), lw(1), zorder(0.5));
        a.text(at(v), 24, std::to_string(v), ha("center"), va("center"), fontsize(11), color(GREY));
    }
    for (std::size_t k = 0; k < kinds.size(); ++k) {
        const double y = 200 - 44 * static_cast<double>(k);
        const bool best = k == 1;
        const std::string c = best ? GREEN : BLUE;
        int count = 0;
        for (int v = 2; v <= 7; ++v) count += (v > 3 || (v == 3 && kinds[k].lo)) && (v < 6 || (v == 6 && kinds[k].hi));
        a.plot({at(3), at(6)}, {y, y}, color(c), lw(4));
        a.plot({at(3)}, {y}, "o", color(c), ms(11), mfc(kinds[k].lo ? c : "white"), mew(2.2), zorder(3));
        a.plot({at(6)}, {y}, "o", color(c), ms(11), mfc(kinds[k].hi ? c : "white"), mew(2.2), zorder(3));
        a.text(36, y, kinds[k].name, va("center"), fontsize(14), best ? bold() : color(BLACK));
        a.text(at(7) + 14, y, f("{} whole numbers", count), va("center"), fontsize(11), color(best ? GREEN : GREY));
    }
    // Right: the nights of a hotel room. One row for each guest.
    const auto night = [](double v) { return 545 + (v - 3) * 46; };
    a.text(655, 250, "Anna leaves on day 6, Ben arrives on day 6", ha("center"), va("center"), fontsize(12), bold());
    a.text(night(3) - 12, 215, "night", ha("right"), va("center"), fontsize(10.5), color(GREY));
    for (int v = 3; v <= 8; ++v)
        a.text(night(v) + 23, 215, std::to_string(v), ha("center"), va("center"), fontsize(11), color(GREY));
    const auto guest = [&](double y, int from, int to, const std::string& face, const std::string& edge,
                           const std::string& who) {
        for (int v = from; v < to; ++v) a.rect(night(v) + 2, y - 11, 42, 22, fc(face), ec(edge), lw(1.2));
        a.text(night(3) - 12, y, who, ha("right"), va("center"), fontsize(12), color(edge));
    };
    guest(188, 3, 6, PALE, BLUE, "Anna [3, 6)");
    guest(162, 6, 8, PALE_ORANGE, ORANGE, "Ben [6, 8)");
    a.text(night(6), 139, "every night has exactly one guest", ha("center"), va("center"), fontsize(11), color(GREEN));
    guest(97, 3, 7, PALE, BLUE, "Anna [3, 6]");
    guest(71, 6, 9, PALE_ORANGE, ORANGE, "Ben [6, 8]");
    a.rect(night(6) - 2, 55, 50, 58, fc("none"), ec(RED), lw(2.2));
    a.text(night(6), 36, "with both ends included, night 6 is booked twice", ha("center"), va("center"), fontsize(11),
           color(RED));
    save(fig, "intervals");
}

// ---------------------------------------------------------------- 5. max and argmax

void fig_argmax() {
    const std::vector<double> s = {2, 5, 1, 4};
    double total = 0;
    for (const double v : s) total += std::exp(v);
    std::vector<double> half, share;
    for (const double v : s) {
        half.push_back(v / 2);
        share.push_back(std::exp(v) / total);
    }
    const std::vector<std::pair<std::string, std::vector<double>>> panels = {
        {"four scores", s}, {"the same, divided by 2", half}, {"the same, after the softmax", share}};
    Figure fig(11, 3.7);
    auto ax = fig.subplots(1, 3);
    for (std::size_t k = 0; k < 3; ++k) {
        Axes& a = *ax[k];
        const std::vector<double>& v = panels[k].second;
        const auto best = static_cast<std::size_t>(std::max_element(v.begin(), v.end()) - v.begin());
        const double m = v[best];
        std::vector<std::string> cs;
        for (std::size_t i = 0; i < 4; ++i) cs.push_back(i == best ? ORANGE : "#b9cdeb");
        a.bar(std::vector<double>{1, 2, 3, 4}, v, 0.84, colors(cs));
        a.plot({0.45, 4.6}, {m, m}, color(GREEN), ls("--"), lw(1.6));
        a.text(4.6, m * 1.035, f("max = {:.3g}", m), ha("right"), va("bottom"), fontsize(12), color(GREEN), bold());
        a.set_xlim(0.4, 4.7);
        a.set_ylim(0, m * 1.22);
        a.set_xticks({1, 2, 3, 4});
        a.set_xlabel("i");
        a.set_title(panels[k].first);
        a.text(static_cast<double>(best + 1), m * 0.5, "argmax\n= " + std::to_string(best + 1), ha("center"),
               va("center"), fontsize(10.5), color("white"), bold());
    }
    save(fig, "argmax");
}

// ---------------------------------------------------------------- 6. much less, proportional

void fig_much_less() {
    Figure fig(11, 4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> small = {100, 10, 1};
    for (std::size_t k = 0; k < 3; ++k) {
        const double y = 2 - static_cast<double>(k), s = small[k];
        a.rect(0, y - 0.27, 100, 0.54, fc("#b9cdeb"), ec("none"));
        a.rect(100, y - 0.27, s, 0.54, fc(ORANGE), ec("none"));
        a.text(50, y, "b = 100", ha("center"), va("center"), fontsize(11));
        a.text(100 + s + 4, y, f("a = {:g}: without it {:.2g}% is missing", s, s / (100 + s) * 100), va("center"),
               fontsize(11), color(ORANGE));
    }
    a.set_xlim(0, 360);
    a.set_ylim(-0.6, 2.6);
    a.axis_off();
    a.set_title("a + b ≈ b if a ≪ b");
    Axes& b = *ax[1];
    const std::vector<double> effect = {4, 2, 1, 0.5};
    std::vector<double> users;
    for (const double d : effect) users.push_back(40000 / (d * d));
    b.bar({"δ = 4", "δ = 2", "δ = 1", "δ = 0.5"}, users, 0.6, color(SKY));
    for (std::size_t i = 0; i < 4; ++i) {
        b.text(static_cast<double>(i), users[i] + 4000, f("{:,.0f}", users[i]), ha("center"), va("bottom"),
               fontsize(11));
        if (i)
            b.text(static_cast<double>(i) - 0.5, users[i] * 0.55 + 9000, "× 4", ha("center"), va("center"),
                   fontsize(12), color(ORANGE), bold());
    }
    b.set_ylim(0, 185000);
    b.set_ylabel("users per group");
    b.yformat([](double v) { return f("{:,.0f}", v); });
    b.set_xlabel("smallest effect to see (percentage points)");
    b.set_title("$n \\propto 1/\\delta^2$: half the effect, four times the users");
    save(fig, "much_less");
}

// ---------------------------------------------------------------- 7. percent

void fig_percent() {
    const double W = 820, H = 290;
    Figure fig(W / 72, H / 72);
    Axes& a = canvas(fig, W, H);
    const double q = 17;
    const auto grid = [&](double x, int misses, const std::string& title, const std::string& below) {
        for (int k = 0; k < 100; ++k) {
            const bool miss = k >= 100 - misses;
            a.rect(x + k % 10 * q, 216 - (k / 10 + 1) * q, q, q, fc(miss ? ORANGE : "#cfe0f7"), ec("white"), lw(1.2));
        }
        a.text(x + 5 * q, 230, title, ha("center"), va("center"), fontsize(12));
        a.text(x + 5 * q, 24, below, ha("center"), va("center"), fontsize(11), linespacing(1.4));
    };
    a.text(222, 268, "100 requests before and after: one point, twice the misses", ha("center"), va("center"),
           fontsize(12.5), bold());
    grid(20, 1, "hit ratio 99%", "99 hits (blue)\n1 miss (orange)");
    grid(254, 2, "hit ratio 98%", "98 hits: −1%\n2 misses: +100%");
    a.arrow({198, 131}, {246, 131}, color(GREY), lw(2), shrink(0));
    // Right: up 50%, down 50%.
    a.text(655, 268, "+50% and then −50%", ha("center"), va("center"), fontsize(12.5), bold());
    const std::vector<double> value = {100, 150, 75};
    const std::vector<std::string> note = {"start", "+50% of 100", "−50% of 150"};
    for (std::size_t k = 0; k < 3; ++k) {
        const double x = 520 + 100 * static_cast<double>(k), h = value[k] * 1.15;
        a.rect(x, 46, 62, h, fc(k == 2 ? ORANGE : SKY), ec("none"));
        a.text(x + 31, 46 + h + 11, f("{:g}", value[k]), ha("center"), va("center"), fontsize(13), bold());
        a.text(x + 31, 30, note[k], ha("center"), va("center"), fontsize(11));
    }
    a.plot({505, 800}, {46 + 115, 46 + 115}, color(GREY), ls("--"), lw(1.2));
    a.hline(46, 505, 800, color(BLACK), lw(1));
    save(fig, "percent");
}

// ---------------------------------------------------------------- 8. powers of ten and of two

void fig_powers() {
    Figure fig(11.6, 4.2);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.75, 1}});
    Axes& a = *ax[0];
    struct Thing {
        double seconds, height;
        std::string name, align;
    };
    const std::vector<Thing> things = {{0.5e-9, 0.75, "a read from\nthe L1 cache\n0.5 ns", "center"},
                                       {100e-9, 1.75, "from memory\n100 ns", "center"},
                                       {150e-6, 0.75, "from an SSD\n150 µs", "center"},
                                       {10e-3, 1.75, "a disk seek\n10 ms", "center"},
                                       {150e-3, 0.75, "California to the\nNetherlands\nand back\n150 ms", "left"},
                                       {86400, 1.75, "one day\n86,400 s", "center"},
                                       {31536000, 0.75, "one year\n$3.2 \\cdot 10^7$ s", "center"}};
    a.set_xscale("log");
    a.set_xlim(1e-10, 1e9);
    a.set_ylim(0, 2.6);
    for (const Thing& t : things) {
        a.plot({t.seconds, t.seconds}, {0, t.height}, color(SKY), lw(1.6));
        a.plot({t.seconds}, {0}, "o", color(BLUE), ms(8), no_clip(), zorder(4));
        a.text(t.seconds, t.height + 0.06, t.name, ha(t.align), va("bottom"), offset(t.align == "left" ? -3 : 0, 0),
               fontsize(10.5), linespacing(1.25));
    }
    a.set_yticks({});
    a.spines("left", false);
    a.set_xticks({1e-9, 1e-6, 1e-3, 1, 1e3, 1e6}, {"$10^{-9}$\n1 ns", "$10^{-6}$\n1 µs", "$10^{-3}$\n1 ms",
                                                   "$10^{0}$\n1 s", "$10^{3}$\n17 min", "$10^{6}$\n12 days"});
    a.set_xlabel("seconds: from one mark to the next, 1,000 times longer");
    a.set_title(f("From a cache read to a year: about {:.0f} powers of ten",
                  std::log10(things.back().seconds / things.front().seconds)));
    Axes& b = *ax[1];
    std::vector<double> gap;
    for (int k = 1; k <= 6; ++k) gap.push_back((std::pow(1.024, k) - 1) * 100);
    b.bar({"KiB", "MiB", "GiB", "TiB", "PiB", "EiB"}, gap, 0.62, color(ORANGE));
    for (std::size_t k = 0; k < 6; ++k)
        b.text(static_cast<double>(k), gap[k] + 0.3, f("{:.1f}%", gap[k]), ha("center"), va("bottom"), fontsize(10.5));
    b.set_ylim(0, 17.5);
    b.set_ylabel("larger than kB, MB, GB, ... by (%)");
    b.set_title("The gap between the prefixes grows");
    save(fig, "powers");
}

}  // namespace

int main() {
    fig_anatomy();
    fig_formula_to_loop();
    fig_nested_sum();
    fig_intervals();
    fig_argmax();
    fig_much_less();
    fig_percent();
    fig_powers();
    print("8 figures saved to notation/images/");
}
