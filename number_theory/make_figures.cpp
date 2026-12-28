/// Draw the pictures used in number_theory/README.md (saved to number_theory/images/). Every number in
/// them is computed here.
///
///     ./run number_theory/make_figures
#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>

#include "common/plot.hpp"
#include "common/random.hpp"
#include "common/text.hpp"
#include "number_theory/integers.hpp"

using namespace lab;
using namespace lab::plot;
using namespace number_theory;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  PALE_PURPLE = "#e6dcf3", PALE_GREY = "#f1f1f1";

void save(Figure& fig, const std::string& name) { fig.save("number_theory/images/" + name + ".svg"); }

/// An empty canvas with the given limits: for diagrams made of boxes, bits and arrows.
Axes& canvas(Axes& a, double x0, double x1, double y0, double y1) {
    a.set_xlim(x0, x1);
    a.set_ylim(y0, y1);
    a.axis_off();
    return a;
}

/// One square cell with a text in the middle.
void cell(Axes& a, double x, double y, double w, double h, const std::string& text, const std::string& face,
          double size = 11, const std::string& ink = "#1a1a1a", bool strong = false) {
    a.rect(x, y, w, h, fc(face), ec("white"), lw(1.5), zorder(1));
    if (strong)
        a.text(x + w / 2, y + h / 2, text, ha("center"), va("center"), fontsize(size), color(ink), bold());
    else
        a.text(x + w / 2, y + h / 2, text, ha("center"), va("center"), fontsize(size), color(ink));
}

/// Hour `h` of a clock with `hours` hours, at distance r from the centre; hour 0 is at the top.
Point on_clock(double h, double hours, double r) {
    const double angle = std::numbers::pi / 2 - 2 * std::numbers::pi * h / hours;
    return {r * std::cos(angle), r * std::sin(angle)};
}

// ---------------------------------------------------------------- 1. hash % n when n grows

void fig_mod_n_moves() {
    Figure fig(12.5, 4.2);
    fig.grid(1, 5);
    Axes& a = canvas(fig.cell(0, 0, 1, 3), -2.6, 12.2, -1.35, 3.3);
    const std::vector<std::string> face = {PALE, PALE_ORANGE, PALE_PURPLE, "#d3ecec"};
    a.text(-0.2, 2.75, "hash h", ha("right"), va("center"), fontsize(11));
    a.text(-0.2, 1.75, "h % 3", ha("right"), va("center"), fontsize(11));
    a.text(-0.2, 0.5, "h % 4", ha("right"), va("center"), fontsize(11));
    int stay = 0;
    for (int h = 0; h < 12; ++h) {
        const bool same = h % 3 == h % 4;
        stay += same;
        a.text(h + 0.5, 2.75, std::to_string(h), ha("center"), va("center"), fontsize(11), color(GREY));
        cell(a, h, 1.3, 1, 0.9, std::to_string(h % 3), face[static_cast<std::size_t>(h % 3)], 13, "#1a1a1a", true);
        cell(a, h, 0.05, 1, 0.9, std::to_string(h % 4), face[static_cast<std::size_t>(h % 4)], 13, "#1a1a1a", true);
        a.text(h + 0.5, -0.4, same ? "stays" : "moves", ha("center"), va("center"), fontsize(9.5),
               color(same ? GREEN : RED));
        if (same) a.rect(h + 0.03, 0, 0.94, 2.25, fc("none"), ec(GREEN), lw(2.4), zorder(4));
    }
    a.text(6, -1.1, f("{} of 12 keys keep their server. From 12 on, everything repeats.", stay), ha("center"),
           va("center"), fontsize(11));
    a.set_title("From 3 to 4 servers: which hash values change their server?");

    Axes& b = fig.cell(0, 3, 1, 2);
    std::vector<double> n, theory, least, at, measured;
    for (int k = 1; k <= 30; ++k) {
        n.push_back(k);
        theory.push_back(100.0 * k / (k + 1));
        least.push_back(100.0 / (k + 1));
    }
    for (const int k : {1, 2, 3, 5, 8, 12, 16, 20, 25, 30}) {
        int moved = 0;
        for (int key = 0; key < 20000; ++key) {
            const u64 h = splitmix64(static_cast<u64>(key));
            moved += h % static_cast<u64>(k) != h % static_cast<u64>(k + 1);
        }
        at.push_back(k);
        measured.push_back(moved / 200.0);
    }
    b.plot(n, theory, color(RED), lw(2.2));
    b.plot(at, measured, "o", color(RED), ms(6));
    b.plot(n, least, color(GREEN), lw(2.2), ls("--"));
    b.text(13, 80, "keys that move with h % n", color(RED), fontsize(10.5), bold());
    b.text(9, 14, "keys that had to move", color(GREEN), fontsize(10.5), bold());
    b.set_ylim(0, 105);
    b.set_xlim(0, 31);
    b.set_xlabel("servers before one is added");
    b.set_ylabel("% of all keys");
    b.set_title("One server more, for any size");
    save(fig, "mod_n_moves");
}

// ---------------------------------------------------------------- 2. three numbers in one

void fig_packed_id() {
    Figure fig(12, 4.7);
    fig.grid(2, 1, {.height_ratios = {1.25, 1}});
    const std::vector<std::string> face = {PALE, PALE_ORANGE, PALE_GREEN}, ink = {BLUE, ORANGE, GREEN};

    Axes& a = canvas(fig.cell(0, 0), -5, 21, -1.4, 2.3);
    const std::string bits = binary(91, 8);
    const std::vector<int> width = {4, 2, 2}, value = {5, 2, 3}, place = {16, 4, 1};
    const std::vector<std::string> name = {"time", "shard", "counter"};
    int x = 0;
    for (std::size_t k = 0; k < 3; ++k) {
        for (int i = 0; i < width[k]; ++i, ++x) {
            cell(a, x, 0, 1, 0.9, bits.substr(static_cast<std::size_t>(x), 1), face[k], 14, "#1a1a1a", true);
            a.text(x + 0.5, -0.35, std::to_string(128 >> x), ha("center"), va("center"), fontsize(9.5), color(GREY));
        }
        a.text(x - width[k] / 2.0, 1.25, f("{} {}", name[k], value[k]), ha("center"), va("center"), fontsize(11),
               color(ink[k]), bold());
    }
    a.text(-0.3, 0.45, "91 =", ha("right"), va("center"), fontsize(13), bold());
    a.text(-0.3, -0.35, "worth", ha("right"), va("center"), fontsize(9.5), color(GREY));
    a.text(9, 0.45, f("{} · {} + {} · {} + {} = 91", value[0], place[0], value[1], place[1], value[2]), va("center"),
           fontsize(13));
    a.set_title("Three small numbers in one byte: every field gets its own places");

    Axes& b = canvas(fig.cell(1, 0), -1, 65, -2.3, 3.4);
    constexpr u64 time = 1387263000, shard = 1341, counter = 905, id = (time << 23) + (shard << 10) + counter;
    const std::string all = binary(id, 64);
    for (int i = 0; i < 64; ++i) {
        const std::size_t k = i < 41 ? 0 : i < 54 ? 1 : 2;
        cell(b, i, 0, 1, 1.5, all.substr(static_cast<std::size_t>(i), 1), face[k], 9.5);
    }
    b.text(20.5, 2.25, f("41 bits: milliseconds since a chosen day = {:,}", time), ha("center"), va("center"),
           fontsize(10.5), color(BLUE), bold());
    b.text(47.5, 2.25, f("13 bits: shard {}", shard), ha("center"), va("center"), fontsize(10.5), color(ORANGE),
           bold());
    b.text(59, 2.25, f("10 bits: {}", counter), ha("center"), va("center"), fontsize(10.5), color(GREEN), bold());
    b.text(20.5, -0.8, f("enough for {:.1f} years", std::pow(2.0, 41) / 1000 / 86400 / 365.25), ha("center"),
           va("center"), fontsize(10), color(GREY));
    b.text(47.5, -0.8, f("up to {:,} shards", 1 << 13), ha("center"), va("center"), fontsize(10), color(GREY));
    b.text(59, -0.8, f("up to {:,} per ms", 1 << 10), ha("center"), va("center"), fontsize(10), color(GREY));
    b.text(32, -1.9, f("id = {:,}", id), ha("center"), va("center"), fontsize(12), bold());
    b.set_title("The same idea with 64 bits: an Instagram id");
    save(fig, "packed_id");
}

// ---------------------------------------------------------------- 3. parity brings back a disk

void fig_parity() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    const std::vector<std::string> disk = {"disk A", "disk B", "disk C", "parity"};
    const std::vector<u64> data = {0b1010, 0b0110, 0b0111, 0b1010 ^ 0b0110 ^ 0b0111};
    for (int panel = 0; panel < 2; ++panel) {
        Axes& a = canvas(*ax[static_cast<std::size_t>(panel)], -0.3, panel == 0 ? 7.2 : 8.3, -0.3, 5.3);
        for (int row = 0; row < 4; ++row) {
            const double y = 3 - row;
            int ones = 0;
            for (std::size_t d = 0; d < 4; ++d) {
                const int bit = static_cast<int>(data[d] >> (3 - row) & 1);
                const bool lost = panel == 1 && d == 1;
                if (!lost) ones += bit;
                cell(a, static_cast<double>(d) * 1.1, y, 1, 0.9, lost ? "?" : std::to_string(bit),
                     lost     ? PALE_RED
                     : d == 3 ? PALE_ORANGE
                              : PALE,
                     14, lost ? RED : "#1a1a1a", bit == 1 || lost);
            }
            const std::string count = f("{} one{}", ones, ones == 1 ? "" : "s");
            if (panel == 0)
                a.text(4.75, y + 0.45, count + ": even", va("center"), fontsize(11), color(GREEN));
            else
                a.text(4.75, y + 0.45,
                       count + (ones % 2 ? ": odd, so B is " : ": even, so B is ") + std::to_string(ones % 2),
                       va("center"), fontsize(11), color(ones % 2 ? RED : GREEN));
        }
        for (std::size_t d = 0; d < 4; ++d)
            a.text(static_cast<double>(d) * 1.1 + 0.5, 4.25, disk[d], ha("center"), va("center"), fontsize(10.5),
                   color(panel == 1 && d == 1 ? RED : "#1a1a1a"), bold());
        if (panel == 1) a.text(1.6, 4.75, "lost", ha("center"), va("center"), fontsize(10.5), color(RED));
        a.set_title(panel == 0 ? "Write: the parity bit makes every row even"
                               : "Repair: put in what makes every row even again");
    }
    save(fig, "parity");
}

// ---------------------------------------------------------------- 4. XOR of similar numbers

void fig_xor_floats() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(2, 1);
    const std::vector<std::pair<double, double>> pairs = {{120, 121}, {40.3, 40.4}};
    for (std::size_t p = 0; p < 2; ++p) {
        Axes& a = canvas(*ax[p], -5.5, 82, -0.2, p == 0 ? 4.4 : 3.3);
        const u64 one = std::bit_cast<u64>(pairs[p].first), two = std::bit_cast<u64>(pairs[p].second), diff = one ^ two;
        const std::vector<std::pair<std::string, u64>> rows = {
            {f("{:g}", pairs[p].first), one}, {f("{:g}", pairs[p].second), two}, {"XOR", diff}};
        for (std::size_t r = 0; r < 3; ++r) {
            const double y = 2.1 - static_cast<double>(r) * 1.05;
            a.text(-0.6, y + 0.45, rows[r].first, ha("right"), va("center"), fontsize(11), bold());
            for (int i = 0; i < 64; ++i) {
                const bool bit = rows[r].second >> (63 - i) & 1;
                a.rect(i, y, 1, 0.9, fc(bit ? (r == 2 ? RED : BLUE) : PALE_GREY), ec("white"), lw(0.8));
            }
        }
        for (const double x : {1.0, 12.0}) a.vline(x, -0.1, 3.1, color("#1a1a1a"), lw(1.6));
        const int lead = std::countl_zero(diff), trail = std::countr_zero(diff), span = 64 - lead - trail;
        const int ones = std::popcount(diff);
        a.text(65.5, 0.45, ones == 1 ? "1 bit differs" : f("{} bits differ,\nspread over {} places", ones, span),
               va("center"), fontsize(11), color(RED), bold());
        if (p == 0) {
            a.text(6.5, 3.55, "exponent", ha("center"), va("center"), fontsize(10), color(GREY));
            a.text(38, 3.55, "digits of the number (mantissa)", ha("center"), va("center"), fontsize(10), color(GREY));
            a.text(0.4, 3.55, "sign", ha("center"), va("center"), fontsize(10), color(GREY));
        }
    }
    ax[0]->set_title("Two measurements, one after the other, as 64-bit numbers. Blue is a 1.");
    save(fig, "xor_floats");
}

// ---------------------------------------------------------------- 5. the circle of fixed-width numbers

void fig_number_circle() {
    Figure fig(12, 5.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = canvas(*ax[0], -1.75, 1.75, -1.6, 1.7);
    a.set_aspect_equal();
    a.circle(0, 0, 1, fc("none"), ec("#bbbbbb"), lw(1.5));
    for (int u = 0; u < 16; ++u) {
        const int s = u < 8 ? u : u - 16;
        const Point dot = on_clock(u, 16, 1), out = on_clock(u, 16, 1.27), in = on_clock(u, 16, 0.78);
        a.circle(dot.first, dot.second, 0.05, fc(s < 0 ? RED : BLUE), ec("none"), zorder(3));
        a.text(out.first, out.second, f("{}\n{}", u, binary(static_cast<u64>(u), 4)), ha("center"), va("center"),
               fontsize(10));
        a.text(in.first, in.second, (s < 0 ? "−" : "") + std::to_string(std::abs(s)), ha("center"), va("center"),
               fontsize(12), color(s < 0 ? RED : BLUE), bold());
    }
    a.text(0, 0.18, "inside: signed", ha("center"), va("center"), fontsize(10.5));
    a.text(0, -0.02, "outside: unsigned", ha("center"), va("center"), fontsize(10.5));
    a.text(0, -0.22, "+1 is one step clockwise", ha("center"), va("center"), fontsize(10.5), color(GREY));
    a.set_title("4 bits: one circle, two ways to name the points");

    Axes& b = canvas(*ax[1], -1.75, 1.75, -1.6, 1.7);
    b.set_aspect_equal();
    const int now = 2;
    for (int u = 0; u < 16; ++u) {
        const int ahead = (u - now + 16) % 16;  // steps from `now` to u, clockwise
        const std::string c = ahead == 0 ? "#1a1a1a" : ahead == 8 ? GREY : ahead < 8 ? ORANGE : BLUE;
        const Point dot = on_clock(u, 16, 1), out = on_clock(u, 16, 1.2);
        b.circle(dot.first, dot.second, ahead == 0 ? 0.09 : 0.06, fc(c), ec("none"), zorder(3));
        b.text(out.first, out.second, std::to_string(u), ha("center"), va("center"), fontsize(ahead == 0 ? 15 : 12),
               color(c), bold());
    }
    b.circle(0, 0, 1, fc("none"), ec("#bbbbbb"), lw(1.5));
    const Point from = on_clock(now, 16, 0.93), to = on_clock(15, 16, 0.93);
    b.arrow(from, to, color(BLUE), curve(0.35), lw(1.6));
    b.text(0.02, 0.46, "15 is 3 steps back,\nso it is OLDER than 2", ha("center"), va("center"), fontsize(10.5),
           color(BLUE), bold());
    b.text(0.4, -0.35, "newer than 2", ha("center"), va("center"), fontsize(11), color(ORANGE), bold());
    b.text(-0.5, -0.02, "older than 2", ha("center"), va("center"), fontsize(11), color(BLUE), bold());
    b.set_title("A counter that wraps: seen from 2, half is past, half is future");
    save(fig, "number_circle");
}

// ---------------------------------------------------------------- 6. walks with a fixed jump

void fig_jumps() {
    Figure fig(12.5, 3.7);
    auto ax = fig.subplots(1, 4);
    const std::vector<std::pair<i64, i64>> tables = {{12, 3}, {12, 4}, {12, 5}, {13, 4}};
    for (std::size_t k = 0; k < 4; ++k) {
        const auto [m, skip] = tables[k];
        Axes& a = canvas(*ax[k], -1.4, 1.4, -1.4, 1.4);
        a.set_aspect_equal();
        const std::vector<i64> seen = walk(m, skip);
        for (std::size_t i = 0; i < seen.size(); ++i)
            a.arrow(on_clock(static_cast<double>(seen[i]), static_cast<double>(m), 0.92),
                    on_clock(static_cast<double>(seen[(i + 1) % seen.size()]), static_cast<double>(m), 0.92),
                    color("#7fa3d9"), lw(1.3), ms(10));
        for (i64 h = 0; h < m; ++h) {
            const bool hit = std::find(seen.begin(), seen.end(), h) != seen.end();
            const Point dot = on_clock(static_cast<double>(h), static_cast<double>(m), 1),
                        out = on_clock(static_cast<double>(h), static_cast<double>(m), 1.24);
            a.circle(dot.first, dot.second, 0.075, fc(hit ? GREEN : "white"), ec(hit ? GREEN : "#aaaaaa"), lw(1.4),
                     zorder(3));
            a.text(out.first, out.second, std::to_string(h), ha("center"), va("center"), fontsize(10),
                   color(hit ? "#1a1a1a" : "#999999"));
        }
        a.set_title(f("{} slots, jump {}\n{} of {} visited", m, skip, seen.size(), m), fontsize(12));
    }
    save(fig, "jumps");
}

// ---------------------------------------------------------------- 7. pairs of remainders

void fig_remainder_grid() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    const std::vector<std::pair<int, int>> sizes = {{3, 4}, {4, 6}};
    for (std::size_t k = 0; k < 2; ++k) {
        const auto [m, n] = sizes[k];
        Axes& a = canvas(*ax[k], -1.7, n + 0.2, -0.3, m + 1.25);
        const int block = std::lcm(m, n);
        for (int r = 0; r < m; ++r)
            for (int c = 0; c < n; ++c) {
                std::string number;
                for (int h = 0; h < block; ++h)
                    if (h % m == r && h % n == c) number = std::to_string(h);
                const std::string face = number.empty() ? PALE_GREY : r == c && k == 0 ? PALE_GREEN : PALE;
                cell(a, c, m - 1 - r, 1, 1, number, face, 14, r == c && k == 0 ? GREEN : "#1a1a1a", r == c && k == 0);
            }
        for (int r = 0; r < m; ++r)
            a.text(-0.15, m - 0.5 - r, f("% {} = {}", m, r), ha("right"), va("center"), fontsize(10), color(GREY));
        for (int c = 0; c < n; ++c)
            a.text(c + 0.5, m + 0.25, f("% {} = {}", n, c), ha("center"), va("center"), fontsize(10), color(GREY));
        a.set_title(k == 0 ? "3 and 4: every pair of remainders occurs once"
                           : "4 and 6 share the factor 2: half of the pairs never occur");
    }
    save(fig, "remainder_grid");
}

// ---------------------------------------------------------------- 8. avalanche

void fig_avalanche() {
    add_cmap("chance", {"#ffffff", "#bcd3f2", "#5b8fd6", "#1f4f9e", "#0c2348"});
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 3);
    const std::vector<std::pair<std::string, u64 (*)(u64)>> hashes = {
        {"The key itself: nothing is mixed", [](u64 x) { return x; }},
        {"Times a large odd number:\nonly higher bits change", [](u64 x) -> u64 { return x * 0x9e3779b97f4a7c15ULL; }},
        {"SplitMix64: every bit changes\nwith chance 1/2", [](u64 x) -> u64 { return splitmix64(x); }}};
    const int keys = 3000;
    for (std::size_t k = 0; k < 3; ++k) {
        ArrD chance({64, 64});
        Random rng(7);
        for (int t = 0; t < keys; ++t) {
            const u64 x = rng.getrandbits(64), hx = hashes[k].second(x);
            for (i64 in = 0; in < 64; ++in) {
                const u64 diff = hx ^ hashes[k].second(x ^ u64{1} << in);
                for (i64 bit = 0; bit < 64; ++bit) chance(in, bit) += static_cast<double>(diff >> bit & 1) / keys;
            }
        }
        for (double& v : chance) v = std::round(v * 10) / 10;  // ten shades are enough, and keep the file small
        Axes& a = *ax[k];
        a.imshow(chance, cmap("chance"), vmin(0), vmax(1), lower_origin());
        a.set_xticks({0, 16, 32, 48, 63});
        a.set_yticks({0, 16, 32, 48, 63});
        a.set_xlabel("output bit (0 = lowest)");
        if (k == 0) a.set_ylabel("input bit that is flipped");
        if (k == 2) a.colorbar("chance that the output bit changes");
        a.set_title(hashes[k].first, fontsize(12));
    }
    save(fig, "avalanche");
}

// ---------------------------------------------------------------- 9. how much work is a collision?

void fig_hash_work() {
    Figure fig(9.5, 4.9);
    Axes& a = fig.axes();
    std::vector<double> b, any, given;
    for (double k = 8; k <= 40; k += 0.5) {
        b.push_back(k);
        any.push_back(1.2533 * std::pow(2.0, k / 2));
        given.push_back(std::pow(2.0, k));
    }
    a.plot(b, given, color(RED), lw(2.2));
    a.plot(b, any, color(BLUE), lw(2.2));
    std::vector<double> x1, y1, x2, y2;
    for (int bits = 8; bits <= 22; bits += 2) {
        double tries = 0;
        for (int run = 0; run < 40; ++run)
            tries += (first_collision("run " + std::to_string(run) + " text ", bits).second + 1) / 40.0;
        x1.push_back(bits);
        y1.push_back(tries);
    }
    for (int bits = 8; bits <= 16; bits += 2) {
        double tries = 0;
        for (int run = 0; run < 40; ++run)
            tries += (first_match("text ", short_hash("target " + std::to_string(run), bits), bits) + 1) / 40.0;
        x2.push_back(bits);
        y2.push_back(tries);
    }
    a.plot(x1, y1, "o", color(BLUE), ms(7));
    a.plot(x2, y2, "o", color(RED), ms(7));
    a.set_yscale("log");
    a.set_ylim(10, 3e12);
    a.set_xlim(7, 41);
    a.set_xticks({8, 16, 24, 32, 40});
    a.set_xlabel("length of the hash in bits");
    a.set_ylabel("texts to try (average)");
    a.text(24.5, 3e9, "a text with a GIVEN hash:", ha("right"), va("center"), fontsize(11), color(RED), bold());
    a.text(24.5, 5e8, "about $2^b$ texts", ha("right"), va("center"), fontsize(12.5), color(RED));
    a.text(28.5, 7e3, "ANY two texts with the same hash:", va("center"), fontsize(11), color(BLUE), bold());
    a.text(28.5, 1.2e3, "about $1.25 · 2^{b/2}$ texts", va("center"), fontsize(12.5), color(BLUE));
    a.set_title("SHA-256 cut to b bits: measured (dots) and calculated (lines)", bold());
    save(fig, "hash_work");
}

// ---------------------------------------------------------------- 10. Fermat: multiplying shuffles

void fig_fermat() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = canvas(*ax[0], -1.6, 6.7, -0.75, 3.35);
    for (int x = 1; x <= 6; ++x) {
        const int y = 3 * x % 7;
        a.arrow({x - 0.5, 2.22}, {y - 0.5, 0.78}, color("#7fa3d9"), lw(1.6));
        a.circle(x - 0.5, 2.5, 0.27, fc(PALE), ec(BLUE), lw(1.4));
        a.text(x - 0.5, 2.5, std::to_string(x), ha("center"), va("center"), fontsize(13), bold());
        a.circle(x - 0.5, 0.5, 0.27, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
        a.text(x - 0.5, 0.5, std::to_string(x), ha("center"), va("center"), fontsize(13), bold());
    }
    a.text(-0.3, 2.5, "x", ha("right"), va("center"), fontsize(12), color(BLUE), bold());
    a.text(-0.3, 0.5, "3x mod 7", ha("right"), va("center"), fontsize(12), color(ORANGE), bold());
    a.text(3, -0.4, "every number is hit exactly once: the product stays the same", ha("center"), va("center"),
           fontsize(10.5));
    a.set_title("Multiplying by 3 only shuffles 1 to 6");

    Axes& b = canvas(*ax[1], -2.3, 2.3, -1.45, 1.45);
    b.set_aspect_equal();
    int power = 1;
    for (int k = 0; k < 6; ++k) {
        const Point at = on_clock(k, 6, 1), next = on_clock(k + 1, 6, 1), label = on_clock(k, 6, 1.42);
        const double dx = next.first - at.first, dy = next.second - at.second;
        b.arrow({at.first + 0.25 * dx, at.second + 0.25 * dy}, {at.first + 0.75 * dx, at.second + 0.75 * dy},
                color(GREY), lw(1.6), shrink(0));
        b.circle(at.first, at.second, 0.2, fc(k == 0 ? PALE_GREEN : PALE), ec(k == 0 ? GREEN : BLUE), lw(1.4));
        b.text(at.first, at.second, std::to_string(power), ha("center"), va("center"), fontsize(13), bold());
        b.text(label.first * (k % 3 == 0 ? 0.95 : 1.12), label.second * (k % 3 == 0 ? 0.92 : 1),
               k == 0 ? "$3^0 = 3^6 = 1$" : f("$3^{}$", k), ha("center"), va("center"), fontsize(12.5),
               color(k == 0 ? GREEN : GREY));
        power = power * 3 % 7;
    }
    b.text(0, 0, "times 3,\nmod 7", ha("center"), va("center"), fontsize(11), color(GREY));
    b.set_title("The powers of 3: after 6 steps you are back at 1");
    save(fig, "fermat");
}

// ---------------------------------------------------------------- 11. Diffie-Hellman

void fig_diffie_hellman() {
    Figure fig(12.5, 4.8);
    fig.grid(1, 5);
    constexpr u64 p = 23, g = 5, sa = 6, sb = 15, A = pow_mod(g, sa, p), B = pow_mod(g, sb, p), key = pow_mod(B, sa, p);
    Axes& a = canvas(fig.cell(0, 0, 1, 3), -0.2, 12.2, -0.4, 6.1);
    a.box(1.7, 4.9, 3.2, 1.1, f("Alice\nsecret a = {}", sa), fc(PALE_RED), ec(RED), fontsize(11));
    a.box(10.3, 4.9, 3.2, 1.1, f("Bob\nsecret b = {}", sb), fc(PALE_RED), ec(RED), fontsize(11));
    a.box(6, 4.9, 2.9, 1.1, f("everybody knows\np = {}, g = {}", p, g), fc(PALE_GREY), ec(GREY), fontsize(11));
    a.arrow({1.7, 3.35}, {10.3, 3.35}, color(BLUE), lw(2));
    a.text(6, 3.72, f("A = $5^{}{}{}$ mod 23 = {}", "{", sa, "}", A), ha("center"), va("center"), fontsize(12.5),
           color(BLUE));
    a.arrow({10.3, 2.35}, {1.7, 2.35}, color(BLUE), lw(2));
    a.text(6, 2.72, f("B = $5^{}{}{}$ mod 23 = {}", "{", sb, "}", B), ha("center"), va("center"), fontsize(12.5),
           color(BLUE));
    a.box(1.7, 0.75, 3.5, 1.2, f("$B^a$ mod p\n$19^6$ mod 23 = {}", key), fc(PALE_GREEN), ec(GREEN), fontsize(12.5));
    a.box(10.3, 0.75, 3.5, 1.2, f("$A^b$ mod p\n$8^{}{}{}$ mod 23 = {}", "{", sb, "}", pow_mod(A, sb, p)),
          fc(PALE_GREEN), ec(GREEN), fontsize(12.5));
    a.text(6, 0.75, "the same secret:\n$g^{ab}$ mod p", ha("center"), va("center"), fontsize(12.5), color(GREEN),
           bold());
    a.set_title(f("A listener sees 23, 5, {} and {}, but never the key {}", A, B, key));

    Axes& b = fig.cell(0, 3, 1, 2);
    std::vector<double> x, y;
    for (u64 e = 1; e <= 96; ++e) {
        x.push_back(static_cast<double>(e));
        y.push_back(static_cast<double>(pow_mod(5, e, 97)));
    }
    b.plot(x, y, "o", color(BLUE), ms(4.5));
    b.set_xlim(0, 97);
    b.set_ylim(0, 97);
    b.set_xlabel("secret exponent x");
    b.set_ylabel("$5^x$ mod 97", fontsize(12.5));
    b.set_title("Easy from x to the dot,\nno pattern for the way back", fontsize(12));
    save(fig, "diffie_hellman");
}

// ---------------------------------------------------------------- 12. CRC

void fig_crc() {
    Figure fig(12.5, 4.6);
    fig.grid(1, 2);
    constexpr u64 g = 0b1011;
    Axes& a = canvas(fig.cell(0, 0), -2.9, 11.6, -0.4, 8.7);
    u64 rest = 0b1101000;
    double y = 7;
    const auto write = [&](const std::string& bits, int from, double at, const std::string& face,
                           const std::string& ink) {
        for (std::size_t i = 0; i < bits.size(); ++i)
            cell(a, from + static_cast<double>(i), at, 1, 0.85, bits.substr(i, 1), face, 13, ink, true);
    };
    write(binary(rest, 7), 0, y, PALE, "#1a1a1a");
    a.text(-0.2, y + 0.42, "message 1101", ha("right"), va("center"), fontsize(10));
    a.text(7.3, y + 0.42, "and 3 places for the CRC", va("center"), fontsize(10));
    for (int i = 6; i >= 3; --i) {
        if (!(rest >> i & 1)) continue;
        write(binary(g, 4), 6 - i, y - 0.95, PALE_ORANGE, ORANGE);
        a.text(-0.2, y - 0.53, "XOR", ha("right"), va("center"), fontsize(10), color(ORANGE));
        rest ^= g << (i - 3);
        y -= 1.9;
        const bool last = !(rest >> 3);
        const int width = last ? 3 : std::bit_width(rest);
        write(binary(rest, width), 7 - width, y, last ? PALE_GREEN : PALE, last ? GREEN : "#1a1a1a");
        if (last) a.text(7.3, y + 0.42, "remainder: the CRC", va("center"), fontsize(10.5), color(GREEN), bold());
    }
    a.set_title("Division without carries: put 1011 under the first 1 and XOR");

    Axes& b = fig.cell(0, 1);
    std::vector<double> length, missed;
    std::vector<std::string> paint;
    for (int n = 1; n <= 14; ++n) {  // every burst of n bits: the first and the last bit are wrong
        const u64 patterns = n <= 2 ? 1 : u64{1} << (n - 2), ends = n == 1 ? 1 : (u64{1} << (n - 1)) | 1;
        u64 bad = 0;
        for (u64 inner = 0; inner < patterns; ++inner) bad += xor_remainder(ends | inner << 1, n, 0b100000111) == 0;
        length.push_back(n);
        missed.push_back(100.0 * static_cast<double>(bad) / static_cast<double>(patterns));
    }
    b.bar(length, missed, 0.7, color(RED));
    b.axhline(100.0 / 256, color(GREY), ls("--"), lw(1.4));
    b.text(1, 100.0 / 256 + 0.025, "1 in 256", fontsize(10.5), color(GREY));
    b.text(4.5, 0.06, "never missed", ha("center"), fontsize(12), color(GREEN), bold());
    b.set_xticks({1, 2, 4, 6, 8, 10, 12, 14});
    b.set_ylim(0, 0.95);
    b.set_xlabel("length of the damaged piece in bits (first to last wrong bit)");
    b.set_ylabel("errors that are not noticed (%)");
    b.set_title("An 8-bit CRC notices every damaged piece of up to 8 bits");
    save(fig, "crc");
}

}  // namespace

int main() {
    fig_mod_n_moves();
    fig_packed_id();
    fig_parity();
    fig_xor_floats();
    fig_number_circle();
    fig_jumps();
    fig_remainder_grid();
    fig_avalanche();
    fig_hash_work();
    fig_fermat();
    fig_diffie_hellman();
    fig_crc();
    print("12 figures saved to number_theory/images/");
}
