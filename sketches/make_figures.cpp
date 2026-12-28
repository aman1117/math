/// Draw the pictures used in sketches/README.md (saved to sketches/images/). Every number in them is
/// computed here with the small structures of tiny.hpp.
///
///     ./run sketches/make_figures
#include <numbers>

#include "common/parallel.hpp"
#include "common/plot.hpp"
#include "sketches/tiny.hpp"

using namespace sketches;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  BLACK = "#222222";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  EMPTY = "#f1f1f1";

void save(Figure& fig, const std::string& name) { fig.save("sketches/images/" + name + ".svg"); }

/// Seeds first, first + 1, ...: a family of hash functions.
std::vector<u64> seeds_from(u64 first, int count) {
    std::vector<u64> s;
    for (int i = 0; i < count; ++i) s.push_back(first + static_cast<u64>(i));
    return s;
}

/// The typical relative distance of some estimates from the truth.
double typical_error(const Vec& estimates, double truth) {
    double s = 0;
    for (const double e : estimates) s += (e / truth - 1) * (e / truth - 1);
    return std::sqrt(s / static_cast<double>(estimates.size()));
}

// ---------------------------------------------------------------- 1. fair does not mean equal

void fig_fair() {
    Figure fig(11.5, 3.9);
    auto ax = fig.subplots(1, 2);
    const int buckets = 32;
    int panel = 0;
    for (const int keys : {32, 3200}) {
        Vec count(buckets), at;
        for (int i = 0; i < keys; ++i) ++count[static_cast<std::size_t>(bucket(spot(f("key {}", i)), buckets))];
        for (int b = 0; b < buckets; ++b) at.push_back(b);
        const double mean = keys / static_cast<double>(buckets), sd = std::sqrt(mean * (1 - 1.0 / buckets));
        Axes& a = *ax[static_cast<std::size_t>(panel++)];
        a.axhspan(std::max(0.0, mean - sd), mean + sd, fc(PALE_ORANGE), zorder(0.5));
        a.bar(at, count, 0.75, color(BLUE), zorder(2));
        a.axhline(mean, color(ORANGE), ls("--"), lw(1.8), zorder(3));
        a.set_xlim(-0.8, buckets - 0.2);
        a.set_ylim(0, keys == 32 ? 5.4 : 146);
        a.set_xticks({0, 8, 16, 24, 31});
        a.set_xlabel("bucket");
        a.set_ylabel("keys in the bucket");
        a.set_title(f("{:,} keys: {:g} ± {:.0f} per bucket", keys, mean, sd));
        const auto empty = std::count(count.begin(), count.end(), 0.0);
        a.text(buckets / 2.0 - 0.5, keys == 32 ? 4.75 : 131,
               keys == 32
                   ? f("{} buckets are empty, the fullest holds {:g}", empty,
                       *std::max_element(count.begin(), count.end()))
                   : f("the emptiest bucket holds {:g}, the fullest {:g}",
                       *std::min_element(count.begin(), count.end()), *std::max_element(count.begin(), count.end())),
               ha("center"), va("center"), fontsize(11), color(BLACK));
    }
    save(fig, "fair_not_equal");
}

// ---------------------------------------------------------------- 2. the ring

/// A spot u as a point on a circle: 0 is at the top, and we walk clockwise.
Point on_circle(double u, double radius, double cx) {
    const double angle = std::numbers::pi / 2 - 2 * std::numbers::pi * u;
    return {cx + radius * std::cos(angle), radius * std::sin(angle)};
}
void arc(Axes& ax, double cx, double from, double to, const std::string& c, double width = 9) {
    Vec x, y;
    const int steps = std::max(2, static_cast<int>((to - from) * 200));
    for (int i = 0; i <= steps; ++i) {
        const Point p = on_circle(from + (to - from) * i / steps, 1, cx);
        x.push_back(p.first);
        y.push_back(p.second);
    }
    ax.plot(x, y, color(c), lw(width), zorder(1));
}

void fig_ring() {
    const std::vector<std::string> names = {"ana", "ben", "cleo", "dan", "eva", "finn", "gita", "hugo"};
    const std::vector<std::string> c = {BLUE, ORANGE, GREEN, RED}, pale = {"#a9c5f0", "#f8c591", "#a5d3a7", "#ee9a9a"};
    Figure fig(12.5, 4.5);
    Axes& ax = fig.axes();
    ax.set_aspect_equal();
    ax.axis_off();
    ax.set_xlim(-1.45, 7.85);
    ax.set_ylim(-1.38, 1.72);
    for (int k = 0; k < 2; ++k) {
        const double cx = 3.2 * k;
        std::vector<std::pair<double, int>> servers = {{0.20, 0}, {0.50, 1}, {0.80, 2}};
        if (k == 1) servers.insert(servers.begin() + 2, {0.65, 3});
        double before = servers.back().first - 1;
        for (const auto& [at, s] : servers) {
            arc(ax, cx, before, at, pale[static_cast<std::size_t>(s)]);
            before = at;
        }
        for (const auto& [at, s] : servers) {
            const Point p = on_circle(at, 1, cx), t = on_circle(at, 1.27, cx);
            ax.plot({p.first}, {p.second}, "o", color(c[static_cast<std::size_t>(s)]), ms(15), zorder(3));
            ax.text(t.first, t.second, std::string(1, "ABCD"[s]), ha("center"), va("center"), fontsize(14),
                    color(c[static_cast<std::size_t>(s)]), bold());
        }
        for (const std::string& n : names) {
            const double u = spot(n), label_at = n == "ana"    ? u - 0.02
                                                 : n == "finn" ? u + 0.008
                                                               : u;  // two names are close together
            const bool moves = k == 1 && n == "ben";
            const Point p = on_circle(u, 1, cx), t = on_circle(label_at, 0.77, cx);
            ax.plot({p.first}, {p.second}, "o", color(moves ? RED : BLACK), ms(moves ? 8 : 6), zorder(4));
            const Opt weight = moves ? bold() : color(BLACK);
            ax.text(t.first, t.second, n, ha("center"), va("center"), fontsize(10.5), color(moves ? RED : BLACK),
                    weight);
        }
        ax.text(cx, 1.62, k == 0 ? "three servers" : "D joins: only ben moves", ha("center"), va("center"),
                fontsize(12.5), bold());
    }
    // Many points per server: every server gets many short arcs from all around the ring.
    const double cx = 6.4;
    Ring ring;
    for (int s = 0; s < 3; ++s) ring.add(s, 12, 13);
    double before = ring.points.rbegin()->first - 1;
    for (const auto& [at, s] : ring.points) {
        arc(ax, cx, before, at, pale[static_cast<std::size_t>(s)]);
        const Point p = on_circle(at, 1, cx);
        ax.plot({p.first}, {p.second}, "o", color(c[static_cast<std::size_t>(s)]), ms(6.5), zorder(3));
        before = at;
    }
    const Vec share = ring.shares(3);
    ax.text(cx, 1.62, "12 points per server", ha("center"), va("center"), fontsize(12.5), bold());
    for (int s = 0; s < 3; ++s)
        ax.text(cx, 0.28 - 0.28 * s,
                f("{}: {:.0%} of the ring", std::string(1, "ABC"[s]), share[static_cast<std::size_t>(s)]), ha("center"),
                va("center"), fontsize(11), color(c[static_cast<std::size_t>(s)]), bold());
    save(fig, "ring");
}

// ---------------------------------------------------------------- 3. how uneven are the shares?

void fig_shares() {
    Figure fig(12.5, 4.2);
    fig.grid(1, 2, {.width_ratios = {1.2, 1}});
    Axes& a = fig.cell(0, 0);
    a.axis_off();
    a.set_xlim(-0.3, 10.3);
    a.set_ylim(-1.9, 2.5);
    // The ring cut open. Three servers with two points each, and one key that belongs to blue.
    struct Mark {
        double x;
        int who;  // 0, 1, 2 = server, -1 = the first key
    };
    const std::vector<Mark> marks = {{1.0, 1}, {2.6, 0}, {4.0, 2}, {5.3, 1}, {6.6, -1}, {7.9, 0}, {9.2, 2}};
    const std::vector<std::string> c = {BLUE, ORANGE, GREEN};
    double left = 0;
    for (std::size_t i = 0; i < marks.size(); ++i) {
        const bool blue = marks[i].who == 0 || marks[i].who == -1;  // walking right from this gap leads to blue
        a.rect(left, -0.28, marks[i].x - left, 0.56, fc(blue ? PALE : EMPTY), ec("none"), zorder(1));
        a.text((left + marks[i].x) / 2, -0.62, "1/7", ha("center"), va("center"), fontsize(11),
               color(blue ? BLUE : GREY), blue ? bold() : color(GREY));
        left = marks[i].x;
    }
    a.rect(left, -0.28, 10 - left, 0.56, fc(EMPTY), ec("none"),
           zorder(1));  // the end of the line is the start of the first gap
    a.plot({0, 10}, {0, 0}, color(GREY), lw(1.6), zorder(2));
    for (const Mark& m : marks) {
        if (m.who >= 0)
            a.plot({m.x}, {0}, "o", color(c[static_cast<std::size_t>(m.who)]), ms(14), zorder(3));
        else
            a.plot({m.x}, {0}, "D", color(BLACK), ms(9), zorder(3));
    }
    a.annotate("first key: it walks right\nto the blue server", {6.6, 0.18}, {6.6, 1.35}, ha("center"), va("center"),
               fontsize(10.5), color(BLACK));
    a.text(1.9, 1.35, "6 server points and 1 key\nmake 7 gaps", ha("center"), va("center"), fontsize(10.5));
    a.text(5, -1.35,
           "The second key is equally likely to fall into each gap.\nFrom 3 of the 7 gaps it also reaches the blue "
           "server.",
           ha("center"), va("center"), fontsize(11));
    a.set_title("Do two random keys meet on the blue server?");

    Axes& b = fig.cell(0, 1);
    const int servers = 10;
    Vec tokens, rule, measured;
    for (int v = 1; v <= 1024; v *= 2) {
        double squares = 0;
        const int rings = std::max(12, 3000 / v);
        for (int r = 0; r < rings; ++r) {
            Ring ring;
            for (int s = 0; s < servers; ++s) ring.add(s, v, static_cast<u64>(r));
            for (const double x : ring.shares(servers))
                squares += (x * servers - 1) * (x * servers - 1) / (servers * static_cast<double>(rings));
        }
        tokens.push_back(v);
        measured.push_back(std::sqrt(squares));
        rule.push_back(std::sqrt((servers - 1.0) / (servers * v + 1.0)));
    }
    b.plot(tokens, rule, color(ORANGE), lw(2.4), label("formula"));
    b.plot(tokens, measured, "o", color(BLUE), ms(6.5), label("measured on random rings"));
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
    b.set_yticks({0.03, 0.1, 0.3, 1}, {"3%", "10%", "30%", "100%"});
    b.set_ylim(0.022, 1.4);
    b.set_xlabel("points per server (10 servers)");
    b.set_ylabel("typical deviation from the fair share");
    b.set_title("100 times the points, a tenth of the spread");
    b.legend(loc("lower left"));
    b.grid();
    save(fig, "shares");
}

// ---------------------------------------------------------------- 4. a Bloom filter with ten bits

void fig_bloom_bits() {
    const std::vector<u64> seeds = {1, 9};
    Bloom filter(10, seeds);
    const std::vector<std::string> members = {"ana", "ben", "cleo"};
    for (const std::string& n : members) filter.add(n);
    Figure fig(10.5, 4.6);
    Axes& ax = fig.axes();
    ax.axis_off();
    ax.set_xlim(-2.4, 12.4);
    ax.set_ylim(-3.0, 3.1);
    const auto center = [](std::size_t bit) { return static_cast<double>(bit) + 0.5; };
    for (std::size_t i = 0; i < 10; ++i) {
        ax.rect(static_cast<double>(i), -0.5, 1, 1, fc(filter.bits[i] ? PALE : "white"), ec(BLACK), lw(1.3));
        ax.text(center(i), 0, filter.bits[i] ? "1" : "0", ha("center"), va("center"), fontsize(15), bold(),
                color(filter.bits[i] ? BLUE : GREY));
        ax.text(static_cast<double>(i) + 0.13, -0.33, f("{}", i), ha("center"), va("center"), fontsize(9), color(GREY));
    }
    const std::vector<double> top = {2.6, 5.2, 7.8};
    for (std::size_t k = 0; k < members.size(); ++k) {
        ax.box(top[k], 2.45, 1.5, 0.66, members[k], fc(PALE), ec(BLUE), fontsize(12.5), bold(), rounding(0.15));
        for (const u64 s : seeds)
            ax.arrow({top[k], 2.12}, {center(filter.place(members[k], s)), 0.56}, color(BLUE), lw(1.6), shrink(0));
    }
    ax.text(-0.35, 2.45, "added", ha("right"), va("center"), fontsize(12), color(BLUE));
    const std::vector<std::pair<std::string, double>> strangers = {{"dan", 2.6}, {"eva", 7.6}};
    for (const auto& [n, x] : strangers) {
        const bool maybe = filter.maybe(n);
        const std::string c = maybe ? RED : GREEN;
        ax.box(x, -2.1, 1.5, 0.66, n, fc(maybe ? "#fbe3e3" : "#e4f2e4"), ec(c), fontsize(12.5), bold(), rounding(0.15));
        for (const u64 s : seeds) {
            const std::size_t bit = filter.place(n, s);
            ax.arrow({x, -1.77}, {center(bit) + (maybe ? 0.12 : -0.12), -0.56}, color(c), lw(1.6),
                     ls(filter.bits[bit] ? "-" : "--"), shrink(0));
        }
        ax.text(x, -2.72, maybe ? "both bits are 1: \"maybe\" (wrong!)" : "one bit is 0: \"certainly not\"",
                ha("center"), va("center"), fontsize(11), color(c));
    }
    ax.text(-0.35, -2.1, "asked", ha("right"), va("center"), fontsize(12), color(BLACK));
    save(fig, "bloom_bits");
}

// ---------------------------------------------------------------- 5. the best number of hash functions

void fig_bloom_best() {
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const int keys = 20000, bits = 10 * keys, asked = 200000;
    Vec ks, formula, measured, ones;
    for (int k = 1; k <= 15; ++k) {
        Bloom filter(bits, seeds_from(100, k));
        for (int i = 0; i < keys; ++i) filter.add(static_cast<u64>(i));
        int maybe = 0;
        for (int i = 0; i < asked; ++i) maybe += filter.maybe(static_cast<u64>(keys + i));
        ks.push_back(k);
        measured.push_back(100.0 * maybe / asked);
        ones.push_back(filter.share_of_ones());
        formula.push_back(100 * std::pow(1 - std::exp(-k / 10.0), k));
    }
    a.plot(ks, formula, color(ORANGE), lw(2.4), label("formula"));
    a.plot(ks, measured, "o", color(BLUE), ms(6.5), label("measured"));
    for (const std::size_t i : {std::size_t{0}, std::size_t{6}, std::size_t{14}})
        a.text(ks[i] + (i == 0 ? 0.35 : 0), formula[i] + (i == 0 ? 0.1 : 0.55), f("{:.0%} of the bits are 1", ones[i]),
               ha(i == 0   ? "left"
                  : i == 6 ? "center"
                           : "right"),
               va("center"), fontsize(10.5), color(i == 6 ? GREEN : BLACK), i == 6 ? bold() : color(BLACK));
    a.set_ylim(0, 10.6);
    a.set_xticks({1, 3, 5, 7, 9, 11, 13, 15});
    a.set_xlabel("number of hash functions k (10 bits per key)");
    a.set_ylabel("strangers that get a \"maybe\" (%)");
    a.set_title("Too few tests, or too many ones");
    a.legend(loc("upper right"));
    Axes& b = *ax[1];
    Vec z, g;
    for (double x = 0.0005; x < 0.99951; x += 0.0005) {
        z.push_back(x);
        g.push_back(std::log(x) * std::log(1 - x));
    }
    b.plot(z, g, color(BLUE), lw(2.4));
    b.axvline(0.5, color(GREEN), ls("--"), lw(1.6));
    const double left = std::log(0.2) * std::log(0.8);
    b.plot({0.2, 0.8}, {left, left}, color(GREY), ls(":"), lw(1.6));
    b.plot({0.2, 0.8}, {left, left}, "o", color(ORANGE), ms(8), zorder(3));
    b.plot({0.5}, {std::log(2) * std::log(2)}, "o", color(GREEN), ms(9), zorder(3));
    b.text(0.5, 0.18, "z and 1 − z\ngive the same value", ha("center"), va("center"), fontsize(10.5),
           bbox("white", "none", 0.25), zorder(4));
    b.text(0.515, 0.515, "highest in the middle: 0.48", fontsize(10.5), color(GREEN), bold());
    b.set_ylim(0, 0.56);
    b.set_xlim(0, 1);
    b.set_xlabel("z: share of the bits that are still 0");
    b.set_ylabel("ln z · ln(1 − z)");
    b.set_title("The filter is best when it is half full");
    save(fig, "bloom_best");
}

// ---------------------------------------------------------------- 6. Count-Min and Misra-Gries

const std::vector<std::string> STREAM = {"ana", "ben", "ana", "cleo", "ana", "ben", "dan", "ana", "ben", "ana"};
const std::map<std::string, std::string> INK = {{"ana", BLUE}, {"ben", ORANGE}, {"cleo", GREEN}, {"dan", RED}};

void fig_count_min() {
    const std::vector<u64> seeds = {1, 8};
    CountMin table(4, seeds);
    for (const std::string& n : STREAM) table.add(n);
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.axis_off();
    a.set_xlim(-1.5, 8.8);
    a.set_ylim(-1.75, 4.9);
    const std::vector<std::pair<std::string, int>> counts = {{"ana", 5}, {"ben", 3}, {"cleo", 1}, {"dan", 1}};
    for (std::size_t row = 0; row < 2; ++row) {
        const double y = row == 0 ? 2.5 : 0;
        a.text(-0.2, y + 0.95, f("row {}", row + 1), ha("right"), va("center"), fontsize(11.5));
        for (int col = 0; col < 4; ++col) {
            const bool dan = bucket(spot("dan", seeds[row]), 4) == col;
            a.rect(2.1 * col, y, 2.0, 1.9, fc("white"), ec(dan ? RED : "#bbbbbb"), lw(dan ? 2.6 : 1.2));
            int k = 0;  // one small square per event, in the colour of its name
            for (const auto& [n, times] : counts)
                if (bucket(spot(n, seeds[row]), 4) == col)
                    for (int t = 0; t < times; ++t, ++k)
                        a.rect(2.1 * col + 0.14 + 0.36 * (k % 5), y + 0.12 + 0.36 * (k / 5), 0.31, 0.31, fc(INK.at(n)),
                               ec("none"), zorder(3));
            a.text(2.1 * col + 1.0, y + 1.32, f("{}", table.rows[row][static_cast<std::size_t>(col)]), ha("center"),
                   va("center"), fontsize(16), bold(), color(dan ? RED : BLACK));
        }
    }
    double x = 0.3;
    for (const auto& [n, times] : counts) {
        a.rect(x, 4.62, 0.31, 0.31, fc(INK.at(n)), ec("none"));
        a.text(x + 0.45, 4.77, f("{} × {}", n, times), va("center"), fontsize(11));
        x += 2.05;
    }
    a.text(4.15, -0.85,
           f("dan came once. His two counters say 4 and 6.\nThe answer is the smaller one: {}. Never too low, "
             "sometimes too high.",
             table.estimate("dan")),
           ha("center"), va("center"), fontsize(11), color(RED));
    a.set_title("Count-Min: two rows of four counters");

    Axes& b = *ax[1];
    b.axis_off();
    b.set_xlim(-0.3, 10.3);
    b.set_ylim(-2.4, 2.9);
    // Which events disappear in each cancellation: always three different names.
    std::vector<int> group(STREAM.size(), 0);
    int cancelled = 0;
    std::map<std::string, std::vector<std::size_t>> waiting;
    for (std::size_t i = 0; i < STREAM.size(); ++i) {
        if (waiting.contains(STREAM[i]) || waiting.size() < 2) {
            waiting[STREAM[i]].push_back(i);
            continue;
        }
        group[i] = ++cancelled;
        for (auto it = waiting.begin(); it != waiting.end();) {
            group[it->second.front()] = cancelled;
            it->second.erase(it->second.begin());
            it = it->second.empty() ? waiting.erase(it) : std::next(it);
        }
    }
    for (std::size_t i = 0; i < STREAM.size(); ++i) {
        const double at = static_cast<double>(i);
        b.rect(at + 0.05, 0.6, 0.9, 0.9, fc(INK.at(STREAM[i])), ec("none"), alpha(group[i] ? 0.35 : 1));
        b.text(at + 0.5, 1.05, STREAM[i], ha("center"), va("center"), fontsize(10.5), color(group[i] ? BLACK : "white"),
               bold());
        if (group[i]) {
            const double y = group[i] == 1 ? 1.95 : 0.15;
            b.plot({at + 0.5, at + 0.5}, {group[i] == 1 ? 1.55 : 0.55, y}, color(GREY), lw(1.3));
            b.plot({at + 0.5}, {y}, "o", color(GREY), ms(5));
        }
    }
    for (int g = 1; g <= cancelled; ++g) {
        double lo = 100, hi = 0;
        for (std::size_t i = 0; i < group.size(); ++i)
            if (group[i] == g) {
                lo = std::min(lo, static_cast<double>(i) + 0.5);
                hi = std::max(hi, static_cast<double>(i) + 0.5);
            }
        const double y = g == 1 ? 1.95 : 0.15;
        b.plot({lo, hi}, {y, y}, color(GREY), lw(1.3));
        b.text(hi + 0.25, y, g == 1 ? "cleo cancels one ana and one ben" : "dan cancels one of each", va("center"),
               fontsize(10.5), color("#555555"));
    }
    b.text(5, -1.2,
           "Every cancellation removes 3 different names.\n10 events have room for at most 3 cancellations,\nso ana (5 "
           "times) must survive.",
           ha("center"), va("center"), fontsize(11));
    b.set_title("Misra-Gries: two counters for 10 events");
    save(fig, "count_min");
}

// ---------------------------------------------------------------- 7. the smallest of n numbers

void fig_smallest() {
    Figure fig(11.5, 4.5);
    Axes& ax = fig.axes();
    const std::vector<int> sizes = {4, 16, 64, 256, 1024};
    for (int k = 1; k <= 12; ++k) ax.axvline(std::exp2(-k), color("#dddddd"), lw(1));
    for (std::size_t row = 0; row < sizes.size(); ++row) {
        const double y = static_cast<double>(sizes.size() - row);
        Vec x;
        for (int i = 0; i < sizes[row]; ++i) x.push_back(spot(f("visitor {}", i), 35 + row));
        const double least = *std::min_element(x.begin(), x.end());
        ax.plot(x, Vec(x.size(), y), "o", color("#9bb8e4"), ms(5));
        ax.plot({1.0 / sizes[row]}, {y}, "D", mfc("white"), mec(ORANGE), mew(2), ms(11), zorder(3));
        ax.plot({least}, {y}, "o", color(BLUE), ms(9), zorder(4));
        ax.text(1.22, y, f("{:,} visitors", sizes[row]), va("center"), fontsize(11), no_clip());
    }
    ax.set_xscale("log", 2);
    ax.set_xlim(std::exp2(-12.6), 1.05);
    ax.set_ylim(0.4, 6.1);
    ax.set_yticks({});
    Vec ticks;
    std::vector<std::string> names;
    for (int k = 12; k >= 0; k -= 2) {
        ticks.push_back(std::exp2(-k));
        names.push_back(k == 0 ? "1" : f("1/{:,}", static_cast<i64>(1) << k));
    }
    ax.set_xticks(ticks, names);
    for (int k = 1; k <= 12; ++k)
        ax.text(std::exp2(-k + 0.5), 5.75, f("{}", k), ha("center"), va("center"), fontsize(10.5), color(GREEN),
                bold());
    ax.text(1.22, 5.75, "place of the first 1", va("center"), fontsize(11), color(GREEN), no_clip());
    ax.set_xlabel("hash number (each step to the left is half as large)");
    ax.legend({line_handle("the smallest number", "o", color(BLUE), ms(9), ls("")),
               line_handle("1/n", "D", mfc("white"), mec(ORANGE), mew(2), ms(10), ls("")),
               line_handle("the other visitors", "o", color("#9bb8e4"), ms(5), ls(""))},
              loc("center left"));
    ax.set_title("Four times the visitors: the smallest number has about two more zeros", bold());
    save(fig, "smallest");
}

// ---------------------------------------------------------------- 8. where 1.04 comes from

void fig_error() {
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Vec place, chance;
    std::vector<std::string> names;
    for (int k = 3; k >= -5; --k) {
        const double t = std::exp2(k);
        place.push_back(-k);
        chance.push_back(100 * (std::exp(-t) - std::exp(-2 * t)));
        names.push_back(k > 0 ? f("{:g}/n", t) : k == 0 ? "1/n" : f("1/({:g}n)", 1 / t));
    }
    a.bar(place, chance, 0.8, color(BLUE));
    for (std::size_t i = 0; i < place.size(); ++i)
        if (chance[i] >= 0.05) a.text(place[i], chance[i] + 0.8, f("{:.1f}%", chance[i]), ha("center"), fontsize(10));
    a.set_xticks(place, names);
    a.set_ylim(0, 27.5);
    a.set_xlabel("the power of two just below the smallest number");
    a.set_ylabel("probability (%)");
    a.set_title("What HyperLogLog remembers of one group");
    Axes& b = *ax[1];
    Vec ms_, exact, zeros;
    for (int m = 16; m <= 512; m *= 2) {
        const i64 runs = 10000, visitors = 100 * m;
        Vec e(static_cast<std::size_t>(runs)), z = e;
        parallel_for(runs, 100, [&](i64 lo, i64 hi) {
            for (i64 run = lo; run < hi; ++run) {
                Distinct d(m);
                for (i64 v = 0; v < visitors; ++v) d.see(spot(static_cast<u64>(v), static_cast<u64>(run)));
                e[static_cast<std::size_t>(run)] = d.from_exact() / static_cast<double>(visitors);
                z[static_cast<std::size_t>(run)] = d.from_zeros() / static_cast<double>(visitors);
            }
        });
        const double root = std::sqrt(static_cast<double>(m));
        ms_.push_back(m);
        exact.push_back(typical_error(e, 1) * root);
        zeros.push_back(typical_error(z, 1) * root);
    }
    b.axhline(1, color(BLUE), ls("--"), lw(1.8));
    b.axhline(std::sqrt(3 * std::log(2) - 1), color(ORANGE), ls("--"), lw(1.8));
    b.plot(ms_, zeros, "s", color(ORANGE), ms(8), label("only the leading zeros"));
    b.plot(ms_, exact, "o", color(BLUE), ms(8), label("the exact smallest numbers"));
    b.text(745, 1.039, "1.04", fontsize(11.5), color(ORANGE), bold(), va("center"), no_clip());
    b.text(745, 1, "1", fontsize(11.5), color(BLUE), bold(), va("center"), no_clip());
    b.set_xscale("log", 2);
    b.set_xlim(12, 690);
    b.set_xticks({16, 32, 64, 128, 256, 512}, {"16", "32", "64", "128", "256", "512"});
    b.set_ylim(0.95, 1.2);
    b.set_xlabel("number of groups m");
    b.set_ylabel("typical error × √m");
    b.set_title("Forgetting all but the zeros costs 4%");
    b.legend(loc("upper right"));
    save(fig, "hll_error");
}

// ---------------------------------------------------------------- 9. MinHash

void fig_minhash() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.axis_off();
    a.set_xlim(0, 10);
    a.set_ylim(-1.9, 5.3);
    a.ellipse(4.1, 2.3, 3.5, 2.0, fc(PALE), ec(BLUE), lw(2), alpha(0.55), zorder(1));
    a.ellipse(5.9, 2.3, 3.5, 2.0, fc(PALE_ORANGE), ec(ORANGE), lw(2), alpha(0.55), zorder(1.1));
    const auto word = [&](double x, double y, const std::string& w, bool both) {
        a.box(x, y, 1.15, 0.62, w, fc(both ? PALE_GREEN : "white"), ec(both ? GREEN : GREY), fontsize(12), bold(),
              rounding(0.12), zorder(3));
    };
    word(4.35, 2.8, "the", true);
    word(5.65, 2.8, "cat", true);
    word(4.35, 1.8, "sat", true);
    word(5.65, 1.8, "on", true);
    word(1.55, 2.3, "mat", false);
    word(8.45, 2.3, "sofa", false);
    a.text(2.0, 4.6, "text A", ha("center"), fontsize(12), color(BLUE), bold());
    a.text(8.0, 4.6, "text B", ha("center"), fontsize(12), color(ORANGE), bold());
    a.text(5, -0.45, "One of the 6 words has the smallest number, each with probability 1/6.", ha("center"),
           va("center"), fontsize(11));
    a.text(5, -1.1, "If it is one of the 4 green words, both texts find the same one.", ha("center"), va("center"),
           fontsize(11), color(GREEN), bold());
    a.set_title("P(the smallest numbers are equal) = 4/6");
    Axes& b = *ax[1];
    // Pairs of sets with a known similarity: `common` shared elements and `own` elements each.
    Generator rng(3);
    Vec truth, estimate;
    const int k = 128;
    for (int pair = 0; pair < 250; ++pair) {
        const i64 common = rng.integers(0, 101), own = (100 - common + 1) / 2, base = 1000 * pair;
        std::vector<u64> s, t;
        for (i64 i = 0; i < common; ++i) {
            s.push_back(static_cast<u64>(base + i));
            t.push_back(static_cast<u64>(base + i));
        }
        for (i64 i = 0; i < own; ++i) {
            s.push_back(static_cast<u64>(base + 300 + i));
            t.push_back(static_cast<u64>(base + 600 + i));
        }
        int equal = 0;
        for (int h = 0; h < k; ++h) equal += min_hash(s, static_cast<u64>(h)) == min_hash(t, static_cast<u64>(h));
        truth.push_back(static_cast<double>(common) / static_cast<double>(common + 2 * own));
        estimate.push_back(static_cast<double>(equal) / k);
    }
    Vec j, lo, hi;
    for (double x = 0; x <= 1.0001; x += 0.01) {
        const double e = 2 * std::sqrt(std::max(0.0, x * (1 - x)) / k);
        j.push_back(x);
        lo.push_back(x - e);
        hi.push_back(x + e);
    }
    b.fill_between(j, lo, hi, color(PALE_ORANGE), label("± 2 standard errors"));
    b.plot({0, 1}, {0, 1}, color(ORANGE), lw(1.6), label("exact"));
    b.plot(truth, estimate, "o", color(BLUE), ms(4.2), alpha(0.75), label("250 pairs of sets"));
    b.set_xlim(-0.02, 1.02);
    b.set_ylim(-0.03, 1.05);
    b.set_xlabel("true similarity");
    b.set_ylabel("share of equal smallest numbers");
    b.set_title("128 hash functions measure the similarity");
    b.legend(loc("upper left"));
    save(fig, "minhash");
}

// ---------------------------------------------------------------- 10. bands, and angles between vectors

void fig_s_curve() {
    Figure fig(12, 4.4);
    fig.grid(1, 2, {.width_ratios = {1.35, 1}});
    Axes& a = fig.cell(0, 0);
    struct Choice {
        int b, r;
        std::string ink;
    };
    for (const Choice& c : {Choice{50, 2, GREY}, Choice{20, 5, BLUE}, Choice{5, 20, ORANGE}}) {
        Vec s, p;
        for (double x = 0; x <= 1.0001; x += 0.005) {
            s.push_back(x);
            p.push_back(1 - std::pow(1 - std::pow(std::min(x, 1.0), c.r), c.b));
        }
        a.plot(s, p, color(c.ink), lw(2.4));
    }
    a.text(0.175, 0.62, "50 bands of 2", fontsize(11), color("#555555"), bold(), bbox("white", "none", 0.2));
    a.text(0.565, 0.5, "20 bands of 5\n(dots: measured)", va("center"), fontsize(11), color(BLUE), bold(),
           bbox("white", "none", 0.2));
    a.text(0.835, 0.25, "5 bands of 20", ha("right"), va("center"), fontsize(11), color(ORANGE), bold(),
           bbox("white", "none", 0.2));
    // Measured for 20 bands of 5: two sets with 200 elements in total.
    Vec at, met;
    for (int common = 20; common <= 180; common += 20) {
        int hits = 0;
        const int pairs = 400;
        for (int q = 0; q < pairs; ++q) {
            const u64 base = static_cast<u64>(common) * 1000000 + static_cast<u64>(q) * 1000;
            const int own = (200 - common) / 2;
            std::vector<u64> s, t;
            for (int i = 0; i < common; ++i) {
                s.push_back(base + static_cast<u64>(i));
                t.push_back(base + static_cast<u64>(i));
            }
            for (int i = 0; i < own; ++i) {
                s.push_back(base + 300 + static_cast<u64>(i));
                t.push_back(base + 600 + static_cast<u64>(i));
            }
            bool any = false;
            for (int band = 0; band < 20 && !any; ++band) {
                bool all = true;
                for (int row = 0; row < 5 && all; ++row)
                    all =
                        min_hash(s, static_cast<u64>(band * 5 + row)) == min_hash(t, static_cast<u64>(band * 5 + row));
                any = all;
            }
            hits += any;
        }
        at.push_back(common / 200.0);
        met.push_back(static_cast<double>(hits) / pairs);
    }
    a.plot(at, met, "o", color(BLUE), ms(7));
    a.set_xlabel("similarity s of two sets");
    a.set_ylabel("probability that they are compared");
    a.set_xlim(0, 1);
    a.set_ylim(-0.02, 1.05);
    a.set_title("100 smallest numbers, cut into bands");
    a.grid();
    Axes& b = fig.cell(0, 1);
    b.axis_off();
    b.set_aspect_equal();
    b.set_xlim(-1.45, 1.45);
    b.set_ylim(-1.5, 1.35);
    const double from = 25, to = 65, rad = std::numbers::pi / 180;
    for (const double turn : {0.0, 180.0}) {  // the lines that pass between the two arrows
        std::vector<Point> wedge = {{0, 0}};
        for (double d = from; d <= to; d += 1)
            wedge.emplace_back(std::cos((d + turn) * rad), std::sin((d + turn) * rad));
        b.polygon(wedge, fc(PALE_RED), ec("none"), zorder(1));
    }
    b.circle(0, 0, 1, fc("none"), ec("#bbbbbb"), lw(1.2));
    b.plot({-1.12 * std::cos(140 * rad), 1.12 * std::cos(140 * rad)},
           {-1.12 * std::sin(140 * rad), 1.12 * std::sin(140 * rad)}, color(GREEN), ls("--"), lw(1.8));
    b.plot({-1.12 * std::cos(47 * rad), 1.12 * std::cos(47 * rad)},
           {-1.12 * std::sin(47 * rad), 1.12 * std::sin(47 * rad)}, color(RED), ls("--"), lw(1.8));
    for (const double d : {from, to})
        b.arrow({0, 0}, {std::cos(d * rad), std::sin(d * rad)}, color(BLUE), lw(2.6), shrink(0));
    b.text(0.36 * std::cos(36 * rad), 0.36 * std::sin(36 * rad), "θ", ha("center"), va("center"), fontsize(14), bold(),
           zorder(5));
    b.text(1.2 * std::cos(47 * rad), 1.17 * std::sin(47 * rad), "separates", ha("left"), va("bottom"), fontsize(10.5),
           color(RED));
    b.text(1.0 * std::cos(140 * rad) - 0.1, 1.17 * std::sin(140 * rad), "does not", ha("right"), va("bottom"),
           fontsize(10.5), color(GREEN));
    b.text(0, -1.38, "a random line separates the arrows\nin θ out of 180 degrees", ha("center"), va("center"),
           fontsize(10.5));
    b.set_title("SimHash: one bit per random line");
    save(fig, "s_curve");
}

// ---------------------------------------------------------------- 11. buckets that grow

void fig_log_buckets() {
    const LogBuckets sketch(0.2);
    const Vec latencies = {2, 3, 3, 4, 5, 6, 8, 12, 20, 100};
    Figure fig(12.5, 4.0);
    fig.grid(1, 2, {.width_ratios = {1.45, 1}});
    Axes& a = fig.cell(0, 0);
    for (int i = 1; i <= 8; ++i) {
        const double lo = std::pow(sketch.gamma, i - 1), hi = std::pow(sketch.gamma, i);
        a.rect(lo, 0, hi - lo, 1, fc(i % 2 ? PALE : "white"), ec(BLUE), lw(1.2));
        if (i >= 3)
            a.text((lo + hi) / 2, 0.86, f("{}", i), ha("center"), va("center"), fontsize(10.5), color(BLUE), bold());
        a.plot({sketch.answer(i)}, {0.2}, "D", color(ORANGE), ms(6), zorder(3));
    }
    std::map<double, int> stacked;
    for (const double x : latencies)
        if (x < 26) a.plot({x}, {0.42 + 0.13 * stacked[x]++}, "o", color(BLACK), ms(7), zorder(4));
    a.set_xlim(0.5, 26.5);
    a.set_ylim(0, 1.3);
    a.set_yticks({});
    a.set_xlabel("response time (ms)");
    a.text(13.5, 1.13, "every bucket is 1.5 times as wide as the one before", ha("center"), va("center"), fontsize(11));
    a.text(20.5, 0.42, "measured: 20 ms", va("center"), fontsize(10.5));
    a.text(21.0, 0.2, "answer: 20.5 ms", va("center"), fontsize(10.5), color(ORANGE));
    a.set_title("Buckets for an error of at most 20%");
    Axes& b = fig.cell(0, 1);
    b.axis_off();
    const double lo = std::pow(1.5, 7), hi = std::pow(1.5, 8), mid = sketch.answer(8);
    b.set_xlim(lo - 2.2, hi + 2.2);
    b.set_ylim(-0.9, 1.75);
    b.rect(lo, 0, hi - lo, 0.62, fc(PALE), ec(BLUE), lw(1.6));
    b.plot({mid, mid}, {-0.05, 1.05}, color(ORANGE), lw(2.4), zorder(3));
    b.text(mid, 1.24, f("answer {:.1f} ms", mid), ha("center"), va("center"), fontsize(11.5), color(ORANGE), bold());
    b.arrow({lo, 0.82}, {mid, 0.82}, color(GREEN), arrowstyle("<->"), lw(1.8), shrink(0));
    b.arrow({mid, 0.82}, {hi, 0.82}, color(GREEN), arrowstyle("<->"), lw(1.8), shrink(0));
    b.text(lo - 0.1, 0.82, "+20%", ha("right"), va("center"), fontsize(11), color(GREEN), bold());
    b.text(hi + 0.1, 0.82, "−20%", ha("left"), va("center"), fontsize(11), color(GREEN), bold());
    b.text(lo, -0.2, f("{:.1f} ms", lo), ha("center"), va("center"), fontsize(11));
    b.text(hi, -0.2, f("{:.1f} ms", hi), ha("center"), va("center"), fontsize(11));
    b.text((mid + hi) / 2, 0.3, "bucket 8", ha("center"), va("center"), fontsize(11.5), color(BLUE), bold(), zorder(4));
    b.text((lo + hi) / 2, -0.68, f("1.2 × {:.1f} = {:.1f} = 0.8 × {:.1f}", lo, mid, hi), ha("center"), va("center"),
           fontsize(11.5));
    b.set_title("The answer is 20% off at both ends");
    save(fig, "log_buckets");
}

/// t-digest: equal steps on a half circle are small steps at both ends of the line below it.
void fig_half_circle() {
    Figure fig(8.6, 4.4);
    Axes& ax = fig.axes();
    ax.set_aspect_equal();
    ax.axis_off();
    ax.set_xlim(-0.08, 1.08);
    ax.set_ylim(-0.17, 0.56);
    Vec x, y;
    for (double d = 0; d <= 180; d += 1) {
        x.push_back(0.5 - 0.5 * std::cos(d * std::numbers::pi / 180));
        y.push_back(0.5 * std::sin(d * std::numbers::pi / 180));
    }
    ax.plot(x, y, color(BLUE), lw(2));
    const int pieces = 12;
    double before = 0;
    for (int i = 0; i <= pieces; ++i) {
        const double angle = std::numbers::pi * i / pieces, q = 0.5 - 0.5 * std::cos(angle), h = 0.5 * std::sin(angle);
        ax.plot({q, q}, {0, h}, color("#c9d8f0"), lw(1.2), zorder(0.5));
        ax.plot({q}, {h}, "o", color(BLUE), ms(6), zorder(3));
        if (i > 0) ax.rect(before, -0.045, q - before, 0.045, fc(i % 2 ? PALE_ORANGE : "#f6b26b"), ec(ORANGE), lw(0.9));
        before = q;
    }
    ax.text(0, -0.085, "fastest", ha("center"), va("center"), fontsize(10.5));
    ax.text(0.5, -0.085, "median", ha("center"), va("center"), fontsize(10.5));
    ax.text(1, -0.085, "slowest", ha("center"), va("center"), fontsize(10.5));
    ax.text(0.5, -0.145, "all values in sorted order: each piece becomes one cluster", ha("center"), va("center"),
            fontsize(10.5), color(ORANGE));
    ax.text(0.5, 0.31, "12 equal steps\non the half circle", ha("center"), va("center"), fontsize(11), color(BLUE),
            bbox("white", "none", 0.25), zorder(4));
    save(fig, "half_circle");
}

// ---------------------------------------------------------------- 12. two choices

void fig_two_choices() {
    Figure fig(12, 4.5);
    fig.grid(1, 2, {.width_ratios = {1, 1.35}});
    Generator rng(1);
    const i64 servers = 100000;
    const int runs = 20;
    std::vector<Vec> share(3, Vec(10));
    for (const int choices : {1, 2})
        for (int r = 0; r < runs; ++r)
            for (const int load : spread_requests(servers, servers, choices, rng))
                for (int k = 0; k <= std::min(load, 9); ++k)
                    share[static_cast<std::size_t>(choices)][static_cast<std::size_t>(k)] +=
                        1.0 / static_cast<double>(servers) / runs;
    Axes& a = fig.cell(0, 0);
    const double s = share[2][2];
    a.set_aspect_equal();
    a.set_xlim(-0.02, 1.02);
    a.set_ylim(-0.02, 1.02);
    a.rect(0, 0, 1, 1, fc("white"), ec(BLACK), lw(1.4));
    a.rect(0, 0, s, 1, fc(PALE), ec("none"));
    a.rect(0, 0, 1, s, fc(PALE), ec("none"));
    a.rect(0, 0, s, s, fc(RED), ec("none"), alpha(0.8));
    a.annotate(f("both have 2 or more:\n{:.2f} × {:.2f} = {:.3f}", s, s, s * s), {s * 0.75, s * 0.75}, {0.62, 0.62},
               ha("center"), va("center"), fontsize(11), color(RED));
    a.set_xticks({0, s, 1}, {"0", f("{:.2f}", s), "1"});
    a.set_yticks({0, s, 1}, {"0", f("{:.2f}", s), "1"});
    a.set_xlabel("first random server");
    a.set_ylabel("second random server");
    a.set_title("Blue: this server has 2 or more");
    Axes& b = fig.cell(0, 1);
    Vec k1, one, limit1, k2, two, limit2;
    double factorial = 1;
    for (int k = 1; k <= 8; ++k) {
        factorial *= k;
        k1.push_back(k);
        limit1.push_back(1 / factorial);
        one.push_back(share[1][static_cast<std::size_t>(k)]);
        if (k <= 6) {
            k2.push_back(k);
            limit2.push_back(k == 1 ? 1 : std::pow(0.5, std::exp2(k - 2)));
        }
        if (k <= 4) two.push_back(share[2][static_cast<std::size_t>(k)]);
    }
    b.plot(k1, limit1, "--", color(BLUE), lw(1.6), label("one choice: limit 1/k!"));
    b.plot(k1, one, "o-", color(BLUE), lw(1.4), ms(7), label("one choice: measured"));
    b.plot(k2, limit2, "--", color(ORANGE), lw(1.6), label("two choices: limit, squared each time"));
    b.plot(Vec{1, 2, 3, 4}, two, "s-", color(ORANGE), lw(1.4), ms(7), label("two choices: measured"));
    b.set_yscale("log");
    b.set_ylim(3e-7, 3);
    b.set_xlim(0.7, 8.4);
    b.set_xticks({1, 2, 3, 4, 5, 6, 7, 8});
    b.set_xlabel("k requests or more");
    b.set_ylabel("share of the servers");
    b.set_title("n requests on n servers");
    b.legend(loc("upper right"));
    b.grid();
    save(fig, "two_choices");
}

}  // namespace

int main() {
    fig_fair();
    fig_ring();
    fig_shares();
    fig_bloom_bits();
    fig_bloom_best();
    fig_count_min();
    fig_smallest();
    fig_error();
    fig_minhash();
    fig_s_curve();
    fig_log_buckets();
    fig_half_circle();
    fig_two_choices();
    print("13 figures saved to sketches/images/");
}
