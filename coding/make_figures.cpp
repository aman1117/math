/// Draw the pictures used in coding/README.md (saved to coding/images/). Every number in them comes from
/// the functions in codes.hpp.
///
///     ./run coding/make_figures
#include <cmath>

#include "coding/codes.hpp"
#include "common/plot.hpp"
#include "common/text.hpp"

using namespace lab;
using namespace lab::plot;
using namespace coding;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  INK = "#1a1a1a";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  PALE_GREY = "#f1f1f1", EDGE = "#bbbbbb";

void save(Figure& fig, const std::string& name) { fig.save("coding/images/" + name + ".svg"); }

/// Axes used as a drawing board: no scales.
Axes& board(Axes& a, double x0, double x1, double y0, double y1) {
    a.set_xlim(x0, x1);
    a.set_ylim(y0, y1);
    a.axis_off();
    return a;
}

void centred(Axes& a, double x, double y, const std::string& text, double size, const std::string& ink = INK,
             bool strong = false) {
    if (strong)
        a.text(x, y, text, ha("center"), va("center"), fontsize(size), color(ink), bold());
    else
        a.text(x, y, text, ha("center"), va("center"), fontsize(size), color(ink));
}

/// A cell of a table: a filled square with a text in the middle.
void cell(Axes& a, double x, double y, double w, double h, const std::string& text, const std::string& face,
          double size = 11, const std::string& ink = INK, bool strong = false) {
    a.rect(x, y, w, h, fc(face), ec("white"), lw(1.5), zorder(1));
    centred(a, x + w / 2, y + h / 2, text, size, ink, strong);
}

std::vector<double> steps(double from, double to, int n) {
    std::vector<double> v;
    for (int i = 0; i <= n; ++i) v.push_back(from + (to - from) * i / n);
    return v;
}

// ---------------------------------------------------------------- 1. distance = steps along edges

void fig_corners() {
    Figure fig(12.5, 4.5);
    auto ax = fig.subplots(1, 2, {{1, 1.45}});
    Axes& a = board(*ax[0], -1.15, 2.8, -0.62, 2.4);
    const std::vector<u64> words = {0b000, 0b111};
    const auto at = [](u64 bits) {  // first bit: to the right, second: up, third: to the back
        const double right = static_cast<double>(bits >> 2 & 1), up = static_cast<double>(bits >> 1 & 1),
                     back = static_cast<double>(bits & 1);
        return Point{right * 1.35 + back * 0.62, up * 1.35 + back * 0.5};
    };
    for (u64 p = 0; p < 8; ++p)
        for (u64 q = p + 1; q < 8; ++q)
            if (distance(p, q) == 1)
                a.plot({at(p).first, at(q).first}, {at(p).second, at(q).second}, color("#9a9a9a"), lw(1.6), zorder(1));
    for (u64 p = 0; p < 8; ++p) {
        const bool blue = nearest(words, p)[0] == 0, stored = p == 0 || p == 7;
        a.plot({at(p).first}, {at(p).second}, "o", color(stored ? (blue ? BLUE : ORANGE) : (blue ? PALE : PALE_ORANGE)),
               mec(blue ? BLUE : ORANGE), mew(1.8), ms(33), zorder(2));
        a.text(at(p).first, at(p).second, binary(static_cast<int>(p), 3), ha("center"), va("center"), fontsize(11),
               color(stored ? "white" : INK), bold(), zorder(3));
    }
    a.set_title("Three bits are the corners of a cube", fontsize(12.5), bold());
    a.text(-0.3, 0.0, "code word", ha("right"), va("center"), fontsize(10.5), color(BLUE));
    a.text(1.97, 2.22, "code word", ha("center"), va("center"), fontsize(10.5), color(ORANGE));

    Axes& b = board(*ax[1], -1.45, 10.4, -0.75, 6.0);
    int row = 0;
    for (const int d : {3, 4, 5}) {
        const double y = 4.6 - 2.05 * row++;
        const int repair = (d - 1) / 2;
        const double gap = 1.12;
        b.plot({0, d * gap}, {y, y}, color("#9a9a9a"), lw(1.6), zorder(1));
        for (const bool right : {false, true}) {
            const double x0 = right ? (d - repair) * gap - 0.45 : -0.45;
            b.rect(x0, y - 0.62, repair * gap + 0.9, 1.24, fc(right ? PALE_ORANGE : PALE), ec("none"), rounding(0.3),
                   zorder(0.5));
        }
        for (int s = 0; s <= d; ++s) {
            const bool stored = s == 0 || s == d, blue = s <= repair, orange = s >= d - repair;
            b.plot({s * gap}, {y}, "o", color(blue ? BLUE : orange ? ORANGE : GREY), ms(stored ? 17 : 9), zorder(2));
            if (stored) centred(b, s * gap, y, s == 0 ? "A" : "B", 10.5, "white", true);
        }
        b.text(-0.75, y, f("d = {}", d), ha("right"), va("center"), fontsize(11.5), bold());
        b.text(6.55, y + 0.22, f("repairs {} flip{}", repair, repair == 1 ? "" : "s"), va("center"), fontsize(11),
               color(GREEN), bold());
        b.text(6.55, y - 0.24, f("notices {}, fills in {} missing bits", d - 1, d - 1), va("center"), fontsize(10.5));
    }
    b.text(2 * 1.12, 4.6 - 2.05 + 0.42, "the middle", ha("center"), va("center"), fontsize(10), color(GREY));
    b.set_title("The way from code word A to code word B, one flip per step", fontsize(12.5), bold());
    save(fig, "corners");
}

// ---------------------------------------------------------------- 2. how far apart are unrelated fingerprints?

void fig_fingerprints() {
    Figure fig(10.5, 3.9);
    Axes& ax = fig.axes();
    std::vector<double> n, share;
    double ways = 1;  // n choose k, divided by 2^256
    for (int k = 0; k < 256; ++k) ways /= 2;
    double inside = 0;
    for (int k = 0; k <= 256; ++k) {
        n.push_back(k);
        share.push_back(100 * ways);
        if (std::abs(k - 128) <= 16) inside += ways;
        ways = ways * (256 - k) / (k + 1);
    }
    ax.axvspan(0, 31, fc(PALE_GREEN), ec("none"));
    ax.bar(n, share, 1.0, color(BLUE), ec("none"));
    ax.set_xlim(0, 256);
    ax.set_ylim(0, 5.9);
    ax.set_xticks({0, 31, 64, 96, 128, 160, 192, 224, 256});
    ax.set_xlabel("how many of the 256 bits differ");
    ax.set_ylabel("% of all unrelated pairs");
    ax.text(15.5, 4.6, "\"the same\npicture\":\nat most 31", ha("center"), va("center"), fontsize(11), color(GREEN),
            bold());
    ax.text(158, 4.4, f("two unrelated pictures: 128 ± 8\n({:.0f}% lie between 112 and 144)", 100 * inside), ha("left"),
            va("center"), fontsize(11), color(BLUE), bold());
    ax.set_title("Fingerprints of unrelated pictures practically never come close to each other", bold(),
                 fontsize(12.5));
    save(fig, "fingerprints");
}

// ---------------------------------------------------------------- 3. one line, three arithmetics

/// The line start + climb * x on a cylinder of the given height: it leaves at the top and comes back at the bottom.
void wrapped_line(Axes& a, double start, double climb, double around, const std::string& c) {
    double x = 0, y = start;
    while (x < 3 - 1e-9) {
        const double end = std::min(3.0, climb > 0 ? x + (around - y) / climb : 3.0);
        a.plot({x, end}, {y, y + climb * (end - x)}, color(c), lw(1.8), alpha(0.55), zorder(1));
        x = end;
        y = 0;
    }
}

void fig_three_lines() {
    Figure fig(13, 4.9);
    auto ax = fig.subplots(1, 3);
    const auto show = [&](Axes& a, const std::vector<int>& y, const std::vector<int>& lost, const std::string& c) {
        for (int x = 0; x < 4; ++x) {
            const double h = y[static_cast<std::size_t>(x)];
            const bool gone = std::find(lost.begin(), lost.end(), x) != lost.end();
            a.plot({static_cast<double>(x)}, {h}, "o", color(gone ? "white" : INK), mec(gone ? c : INK), mew(1.8),
                   ms(gone ? 11 : 13), zorder(3));
            a.text(x + 0.14, h, std::to_string(static_cast<int>(h)), ha("left"), va("center"), fontsize(11.5),
                   color(gone ? c : INK), bold(), zorder(4));
        }
    };
    const std::vector<std::string> titles = {"Ordinary numbers", "Remainders modulo 7", "Remainders modulo 8"};
    for (std::size_t p = 0; p < 3; ++p) {
        Axes& a = *ax[p];
        a.set_xlim(-0.35, 3.6);
        a.set_xticks({0, 1, 2, 3});
        a.set_xlabel("disk (x)");
        a.set_title(titles[p], bold(), fontsize(12.5));
    }
    ax[0]->set_ylabel("stored number");
    wrapped_line(*ax[0], 3, 3, 1000, BLUE);
    show(*ax[0], {3, 6, 9, 12}, {1, 2}, BLUE);
    ax[0]->set_ylim(-0.7, 14.6);
    ax[0]->text(1.6, 13.6, "one line fits", ha("center"), fontsize(11), color(GREEN), bold());
    wrapped_line(*ax[1], 3, 3, 7, BLUE);
    show(*ax[1], {3, 6, 2, 5}, {1, 2}, BLUE);
    ax[1]->set_ylim(-0.4, 8.4);
    ax[1]->set_yticks({0, 1, 2, 3, 4, 5, 6});
    ax[1]->axhline(7, color(GREY), ls("--"), lw(1.1));
    ax[1]->text(3.55, 7.1, "7 is 0 again", ha("right"), va("bottom"), fontsize(10), color(GREY));
    ax[1]->text(1.6, 7.85, "one line fits", ha("center"), fontsize(11), color(GREEN), bold());
    wrapped_line(*ax[2], 7, -1, 8, ORANGE);
    wrapped_line(*ax[2], 3, 3, 8, BLUE);
    show(*ax[2], {7, 6, 5, 4}, {0, 2}, ORANGE);
    show(*ax[2], {3, 6, 1, 4}, {0, 2}, BLUE);
    ax[2]->set_ylim(-0.45, 9.6);
    ax[2]->set_yticks({0, 1, 2, 3, 4, 5, 6, 7});
    ax[2]->axhline(8, color(GREY), ls("--"), lw(1.1));
    ax[2]->text(3.55, 8.12, "8 is 0 again", ha("right"), va("bottom"), fontsize(10), color(GREY));
    ax[2]->text(1.6, 8.97, "two lines fit: which one was stored?", ha("center"), fontsize(11), color(RED), bold());
    save(fig, "three_lines");
}

// ---------------------------------------------------------------- 4. two times tables

void fig_times_tables() {
    Figure fig(11.5, 5.2);
    auto ax = fig.subplots(1, 2);
    for (std::size_t p = 0; p < 2; ++p) {
        Axes& a = board(*ax[p], -0.25, 8.15, -0.2, 8.6);
        a.set_aspect_equal();
        for (int i = 1; i < 8; ++i) {
            centred(a, i + 0.5, 7.45, std::to_string(i), 11.5, GREY, true);
            centred(a, 0.5, 7.5 - i, std::to_string(i), 11.5, GREY, true);
            for (int j = 1; j < 8; ++j) {
                const int v = p == 0 ? i * j % 8 : TINY.mul(i, j);
                cell(a, j, 7 - i, 1, 1, std::to_string(v),
                     v == 0   ? PALE_RED
                     : v == 1 ? PALE_GREEN
                              : PALE_GREY,
                     13,
                     v == 0   ? RED
                     : v == 1 ? GREEN
                              : INK,
                     v < 2);
            }
        }
        centred(a, 0.5, 7.45, "·", 14, GREY, true);
        centred(a, 4.5, 8.3, p == 0 ? "Remainders modulo 8" : "New \"times\": shift, XOR, take away 1011", 12.5, INK,
                true);
    }
    save(fig, "times_tables");
}

// ---------------------------------------------------------------- 5. the powers of 2

void fig_powers() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 2);
    const std::vector<Bits> fields = {BYTES, AES_BYTES};
    for (std::size_t p = 0; p < 2; ++p) {
        std::vector<double> i, v;
        for (int n = 0; n < 255; ++n) {
            i.push_back(n);
            v.push_back(fields[p].power(2, n));
        }
        Axes& a = *ax[p];
        const int again = order(fields[p], 2);
        a.plot(i, v, "o", color(p == 0 ? BLUE : ORANGE), ms(3.6));
        if (p == 1)
            for (int n = again; n < 255; n += again) a.axvline(n - 0.5, color(GREY), ls("--"), lw(1.1));
        a.set_xlim(-3, 257);
        a.set_ylim(-4, 262);
        a.set_xticks(p == 0 ? std::vector<double>{0, 50, 100, 150, 200, 254}
                            : std::vector<double>{0, 51, 102, 153, 204, 254});
        a.set_yticks({1, 64, 128, 192, 255});
        a.set_xlabel("i: how often 1 was multiplied by 2");
        if (p == 0) a.set_ylabel("the byte that comes out");
        a.set_title(p == 0 ? "0x11D (storage, QR codes): all 255 bytes, each one once"
                           : f("0x11B (AES): the same {} bytes, again and again", again),
                    bold(), fontsize(12));
    }
    save(fig, "powers");
}

// ---------------------------------------------------------------- 6. three points and one parabola

void fig_curves() {
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2);
    const std::vector<double> xs = steps(-0.25, 3.6, 120);
    Axes& a = *ax[0];
    for (const double bend : {-1.4, -0.8, -0.2, 0.4, 1.7, 2.4}) {
        std::vector<double> y;
        for (const double x : xs) y.push_back(x + 1 + bend * (x - 1) * (x - 2));
        a.plot(xs, y, color("#b9b9b9"), lw(1.4), zorder(1));
    }
    const std::vector<double> places = {1, 2, 3}, heights = {2, 3, 6};
    std::vector<double> right;
    for (const double x : xs) right.push_back(height(Ordinary{}, places, heights, x));
    a.plot(xs, right, color(BLUE), lw(2.6), zorder(2));
    a.plot({1, 2}, {2, 3}, "o", color(INK), ms(10), zorder(3));
    a.plot({3}, {6}, "o", color(GREEN), ms(12), zorder(3));
    a.plot({0}, {height(Ordinary{}, places, heights, 0)}, "o", color("white"), mec(BLUE), mew(2), ms(11), zorder(3));
    a.text(0.14, 3.15, "3", va("center"), fontsize(12), color(BLUE), bold());
    a.text(2.82, 6.95, "the third point\npicks one", ha("right"), va("center"), fontsize(10.5), color(GREEN), bold(),
           bbox("white", "none", 0.15), zorder(2.5));
    a.text(1.0, 1.2, "2", ha("center"), va("center"), fontsize(12), bold());
    a.text(2.0, 2.2, "3", ha("center"), va("center"), fontsize(12), bold());
    a.text(3.16, 5.9, "6", va("center"), fontsize(12), bold(), color(GREEN));
    a.set_ylim(-2.4, 8.4);
    a.set_xlim(-0.35, 3.7);
    a.set_xticks({0, 1, 2, 3});
    a.set_xlabel("x");
    a.set_ylabel("height");
    a.set_title("Two points: many parabolas. Three points: one", bold(), fontsize(12.5));
    Axes& b = *ax[1];
    const std::vector<std::string> cs = {BLUE, ORANGE, GREEN};
    b.axhline(0, color(EDGE), lw(1));
    b.axhline(1, color(EDGE), lw(1), ls(":"));
    for (std::size_t i = 0; i < 3; ++i) {
        std::vector<double> y;
        for (const double x : xs) y.push_back(weights(Ordinary{}, places, x)[i]);
        b.plot(xs, y, color(cs[i]), lw(2.2), zorder(2));
        for (std::size_t j = 0; j < 3; ++j)
            b.plot({places[j]}, {i == j ? 1.0 : 0.0}, "o", color(i == j ? cs[i] : "white"), mec(cs[i]), mew(1.6),
                   ms(i == j ? 10 : 6.5), zorder(3));
        const double at_0 = weights(Ordinary{}, places, 0.0)[i];
        b.plot({0}, {at_0}, "s", color(cs[i]), ms(8), zorder(3));
        b.text(-0.13, at_0, (at_0 < 0 ? "−" : "") + f("{:g}", std::abs(at_0)), ha("right"), va("center"), fontsize(12),
               color(cs[i]), bold());
        b.text(places[i], 1.5, f("switch {}", i + 1), ha("center"), va("center"), fontsize(10.5), color(cs[i]), bold());
    }
    b.text(0.72, -2.7, "weights at x = 0:  3, −3, 1\nheight there: 3 · 2 − 3 · 3 + 1 · 6 = 3", va("center"),
           fontsize(11));
    b.set_xlim(-0.55, 3.7);
    b.set_ylim(-3.7, 4.0);
    b.set_xticks({0, 1, 2, 3});
    b.set_yticks({-3, -2, -1, 0, 1, 2, 3});
    b.set_xlabel("x");
    b.set_title("Three switches: 1 at one point, 0 at the others", bold(), fontsize(12.5));
    save(fig, "curves");
}

// ---------------------------------------------------------------- 7. one share tells nothing

void fig_secret() {
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    const Modulo m{7};
    for (std::size_t p = 0; p < 2; ++p) {
        Axes& a = *ax[p];
        for (int secret = 0; secret < 7; ++secret) {
            const int climb = m.sub(6, secret);
            std::vector<double> x, y;
            for (int i = 0; i < 4; ++i) {
                x.push_back(i);
                y.push_back(m.add(secret, m.mul(climb, i)));
            }
            const bool truth = secret == 3;
            if (p == 1 && !truth) {
                a.plot(x, y, color("#dcdcdc"), lw(1.2), zorder(1));
                continue;
            }
            a.plot(x, y, color(truth && p == 1 ? GREEN : "#8fb0e0"), lw(truth && p == 1 ? 2.8 : 1.8), zorder(2));
            a.plot({0}, {static_cast<double>(secret)}, "o", color("white"), mec(p == 1 ? GREEN : BLUE), mew(1.8),
                   ms(10), zorder(3));
        }
        a.plot({1}, {6}, "o", color(INK), ms(12), zorder(4));
        a.text(1.12, 6.32, "Ana: 6", ha("left"), va("center"), fontsize(11), bold());
        if (p == 1) {
            a.plot({2}, {2}, "o", color(INK), ms(12), zorder(4));
            a.text(2.12, 1.62, "Ben: 2", ha("left"), va("center"), fontsize(11), bold(), bbox("white", "none", 0.15));
            a.text(-0.12, 3.0, "3", ha("right"), va("center"), fontsize(12.5), color(GREEN), bold());
        }
        a.set_xlim(-0.35, 3.25);
        a.set_ylim(-0.5, 6.9);
        a.set_xticks({0, 1, 2, 3}, {"secret\n(x = 0)", "Ana\n(x = 1)", "Ben\n(x = 2)", "Cem\n(x = 3)"});
        a.set_yticks({0, 1, 2, 3, 4, 5, 6});
        a.set_title(p == 0 ? "One share: every secret is still possible" : "Two shares: only one secret is left",
                    bold(), fontsize(12.5));
    }
    ax[0]->set_ylabel("height modulo 7");
    save(fig, "secret");
}

// ---------------------------------------------------------------- 8. shards are rows, curves are columns

void fig_stripe() {
    const std::string text = "Erasure codes save $$$!";
    const std::vector<std::vector<int>> data = cut(text, 4);
    const Matrix code = curve_code(4, 2);
    Figure fig(11.8, 5.0);
    Axes& a = board(fig.axes(), -3.1, 13.4, -0.45, 7.5);
    const double w = 1.25, h = 0.95;
    for (int r = 0; r < 6; ++r) {
        const double y = 5.4 - r * 1.05 - (r > 3 ? 0.35 : 0);
        a.text(-0.2, y + h / 2, r < 4 ? f("disk {}  (x = {})", r, r) : f("extra disk  (x = {})", r), ha("right"),
               va("center"), fontsize(10.5), color(r < 4 ? BLUE : ORANGE), bold());
        for (std::size_t c = 0; c < data[0].size(); ++c) {
            int v = 0;
            for (std::size_t j = 0; j < 4; ++j)
                v = FAST.add(v, FAST.mul(code[static_cast<std::size_t>(r)][j], data[j][c]));
            const double x = static_cast<double>(c) * w;
            a.rect(x, y, w, h, fc(r < 4 ? PALE : PALE_ORANGE), ec("white"), lw(1.6), zorder(1));
            const std::string letter = r > 3     ? ""
                                       : v == 0  ? "(empty)"
                                       : v == 32 ? "(space)"
                                                 : std::string(1, static_cast<char>(v));
            if (r < 4) centred(a, x + w / 2, y + 0.65, letter, letter.size() > 1 ? 9 : 12, INK, letter.size() == 1);
            centred(a, x + w / 2, y + (r < 4 ? 0.26 : h / 2), std::to_string(v), r < 4 ? 10 : 11, r < 4 ? GREY : INK);
        }
    }
    a.rect(-0.03, -0.27, w + 0.06, 6.75, fc("none"), ec(GREEN), lw(2.4), rounding(0.12), zorder(3));
    a.text(8.0, 5.9, "One column = one curve", va("center"), fontsize(12.5), color(GREEN), bold());
    a.text(8.0, 4.75, "69, 101, 115 and 32 are its heights\nat x = 0, 1, 2 and 3.", va("center"), fontsize(11));
    a.text(8.0, 3.2, "These 4 points fix the curve\nc0 + c1·x + c2·x² + c3·x³.", va("center"), fontsize(11));
    a.text(8.0, 0.8,
           "Its heights at x = 4 and x = 5 are\n94 and 73. Any 4 of the 6 numbers\ngive the same curve again.",
           va("center"), fontsize(11));
    a.text(3 * w, 7.0, "\"Erasure codes save $$$!\", cut into 4 rows", ha("center"), va("center"), fontsize(12.5),
           bold());
    save(fig, "stripe");
}

// ---------------------------------------------------------------- 9. what protection costs

void fig_overhead() {
    Figure fig(8.8, 4.9);
    Axes& a = fig.axes();
    a.plot({1, 2, 3, 4}, {2, 3, 4, 5}, "o-", color(ORANGE), lw(2), ms(9));
    for (int c = 2; c <= 5; ++c)
        a.text(c - 1 - 0.18, c + 0.05, f("{} copies", c), ha("right"), va("bottom"), fontsize(10.5), color(ORANGE),
               bold());
    std::vector<double> m = steps(0, 8.6, 60), cost;
    for (const double x : m) cost.push_back((10 + x) / 10);
    a.plot(m, cost, color(BLUE), lw(1.6), ls("--"));
    a.text(6.2, 1.36, "10 data shards", ha("left"), va("center"), fontsize(10), color(BLUE));
    struct Named {
        int k, m;
        double dx, dy;
        std::string align;
    };
    for (const Named& c : {Named{4, 2, 0, 0.2, "center"},
                           {6, 3, 0.05, 0.2, "center"},
                           {10, 4, 0.12, 0.13, "left"},
                           {17, 3, 0.15, -0.02, "left"},
                           {10, 8, 0, 0.22, "center"}}) {
        const double y = static_cast<double>(c.k + c.m) / c.k;
        a.plot({static_cast<double>(c.m)}, {y}, "o", color(BLUE), ms(9), zorder(3));
        a.text(c.m + c.dx, y + c.dy, f("{} + {}", c.k, c.m), ha(c.align), va("center"), fontsize(10.5), color(BLUE),
               bold());
    }
    a.axhline(1, color(GREY), ls(":"), lw(1.3));
    a.text(8.75, 0.93, "the data itself", ha("right"), va("top"), fontsize(10), color(GREY));
    a.set_xlim(0, 8.9);
    a.set_ylim(0.6, 5.5);
    a.set_xlabel("how many lost disks the data survives, whichever they are");
    a.set_ylabel("bytes on disk per byte of data");
    a.set_title("Copies pay a whole byte for every extra loss, shards only a small part", bold(), fontsize(12.5));
    save(fig, "overhead");
}

// ---------------------------------------------------------------- 10. what a repair costs

void fig_repair() {
    Figure fig(9.2, 5.0);
    Axes& a = fig.axes();
    struct Named {
        std::string name;
        double overhead, reads, dx, dy;
        std::string align, colour;
    };
    const double local = (14 * 6 + 2 * 12) / 16.0;
    const std::vector<Named> all = {{"3 copies", 3, 1, -0.045, 0, "right", ORANGE},
                                    {"4 + 2", 1.5, 4, 0.035, 0, "left", BLUE},
                                    {"6 + 3", 1.5, 6, 0.035, 0, "left", BLUE},
                                    {"10 + 4", 1.4, 10, 0.035, 0.2, "left", BLUE},
                                    {"12 + 4", 16 / 12.0, 12, 0.035, 0.3, "left", BLUE},
                                    {"17 + 3", 20 / 17.0, 17, 0.035, 0.1, "left", BLUE},
                                    {"12 + 4 in\nlocal groups", 16 / 12.0, local, -0.03, -0.1, "right", GREEN},
                                    {"10 + 4, regenerating", 1.4, 3.25, 0, -1.0, "center", GREEN}};
    a.arrow({16 / 12.0, 11.4}, {16 / 12.0, local + 0.6}, color(GREEN), lw(1.8), shrink(0));
    a.arrow({1.4, 9.4}, {1.4, 3.85}, color(GREEN), lw(1.8), shrink(0));
    for (const Named& c : all) {
        a.plot({c.overhead}, {c.reads}, "o", color(c.colour), ms(9.5), zorder(3));
        a.text(c.overhead + c.dx, c.reads + c.dy, c.name, ha(c.align), va("center"), fontsize(10.5), color(c.colour),
               bold(), bbox("white", "none", 0.12), zorder(2.5));
    }
    a.set_xlim(1, 3.2);
    a.set_ylim(0, 18.6);
    a.set_xticks({1, 1.5, 2, 2.5, 3});
    a.set_yticks({0, 2, 4, 6, 8, 10, 12, 14, 16, 18});
    a.grid(true, "y");
    a.set_xlabel("bytes on disk per byte of data");
    a.set_ylabel("shards sent to rebuild one lost shard");
    a.set_title("Fewer disks mean more traffic. Two ideas help", bold(), fontsize(12.5));
    save(fig, "repair");
}

// ---------------------------------------------------------------- 11. local groups

void fig_groups() {
    Figure fig(12.5, 4.3);
    Axes& a = board(fig.axes(), -0.4, 18.1, -0.2, 5.5);
    const double w = 1.02, y = 2.4;
    const auto box = [&](double x, const std::string& name, const std::string& face, const std::string& edge,
                         const std::string& ink) {
        a.box(x + 0.45, y, 0.9, 0.95, name, fc(face), ec(edge), color(ink), lw(1.5), fontsize(11), bold(), zorder(3));
    };
    for (int g = 0; g < 2; ++g) {
        const double x0 = g * 7.7;
        a.rect(x0 - 0.22, y - 0.82, 7 * w + 0.32, 1.64, fc(PALE_GREY), ec(EDGE), lw(1.1), rounding(0.2), zorder(0.5));
        for (int j = 0; j < 6; ++j) {
            const bool lost = g == 0 && j == 2;
            box(x0 + j * w, lost ? "✗" : f("d{}", 6 * g + j), lost ? PALE_RED : PALE, lost ? RED : BLUE,
                lost ? RED : INK);
        }
        box(x0 + 6 * w, f("L{}", g), PALE_GREEN, GREEN, INK);
        centred(a, x0 + 3.5 * w - 0.05, y - 1.25, f("group {}: L{} is the XOR of its 6 data shards", g, g), 10.5, GREY);
    }
    for (int j = 0; j < 2; ++j) box(15.65 + j * w, f("G{}", j), PALE_ORANGE, ORANGE, INK);
    centred(a, 15.65 + w - 0.05, y - 1.25, "over all 12", 10.5, GREY);
    const double tx = 2 * w + 0.45;
    a.box(tx, 4.75, 1.5, 0.95, "new d2", fc(PALE), ec(BLUE), lw(1.8), fontsize(11), bold(), zorder(3));
    for (const int j : {0, 1, 3, 4, 5, 6})
        a.arrow({j * w + 0.45, y + 0.55}, {tx + (j - 2) * 0.13, 4.2}, color(GREEN), lw(1.5), shrink(0));
    a.text(4.3, 4.95, "XOR of the 6 others in its group: 6 shards travel.", va("center"), fontsize(11.5), color(GREEN),
           bold());
    a.text(4.3, 4.3, "A 12 + 4 Reed-Solomon code needs 12.", va("center"), fontsize(11));
    a.text(9.1, 0.15, "16 disks for the data of 12 in both cases: 1.33 bytes per byte", ha("center"), va("center"),
           fontsize(11));
    save(fig, "groups");
}

// ---------------------------------------------------------------- 12. three numbers instead of four

void fig_three_numbers() {
    Figure fig(12, 4.6);
    Axes& a = board(fig.axes(), -0.3, 17.6, -0.3, 6.6);
    const int a1 = 3, a2 = 1, b1 = 4, b2 = 2;
    const std::vector<std::vector<std::pair<std::string, int>>> disks = {
        {{"a1", a1}, {"a2", a2}},
        {{"b1", b1}, {"b2", b2}},
        {{"a1 + b1", a1 + b1}, {"a2 + b2", a2 + b2}},
        {{"a2 + b1", a2 + b1}, {"a1 + a2 + b2", a1 + a2 + b2}}};
    const double w = 3.5;
    for (std::size_t d = 0; d < 4; ++d) {
        const double x = 0.1 + static_cast<double>(d) * 4.45;
        const bool lost = d == 0;
        a.rect(x, 3.1, w, 2.75, fc(lost ? "#fbe9e9" : PALE_GREY), ec(lost ? RED : EDGE), lw(1.4), rounding(0.2),
               zorder(0.5));
        centred(a, x + w / 2, 6.25, lost ? "disk 1: dead" : f("disk {}", d + 1), 11, lost ? RED : INK, true);
        for (std::size_t i = 0; i < 2; ++i) {
            const bool sent = !lost && i == 1;
            a.box(x + w / 2, 5.15 - 1.25 * static_cast<double>(i), w - 0.5, 0.95,
                  f("{} = {}", disks[d][i].first, disks[d][i].second),
                  fc(lost   ? "white"
                     : sent ? PALE_GREEN
                            : "white"),
                  ec(lost   ? RED
                     : sent ? GREEN
                            : EDGE),
                  color(lost ? "#c98b8b" : INK), lw(sent ? 2 : 1.1), fontsize(11), zorder(2));
        }
        if (!lost) a.arrow({x + w / 2, 3.35}, {x + w / 2, 1.75}, color(GREEN), lw(2), shrink(0));
    }
    a.text(8.95, 1.15, f("a2 = {} − {} = {}          a1 = {} − {} = {}", a2 + b2, b2, a2, a1 + a2 + b2, a2 + b2, a1),
           ha("center"), va("center"), fontsize(12.5), bold());
    a.text(8.95, 0.25, "3 numbers travel. Rebuilding everything from two whole disks would need 4.", ha("center"),
           va("center"), fontsize(11), color(GREEN));
    save(fig, "three_numbers");
}

}  // namespace

int main() {
    fig_corners();
    fig_fingerprints();
    fig_three_lines();
    fig_times_tables();
    fig_powers();
    fig_curves();
    fig_secret();
    fig_stripe();
    fig_overhead();
    fig_repair();
    fig_groups();
    fig_three_numbers();
    print("12 figures saved to coding/images/");
}
