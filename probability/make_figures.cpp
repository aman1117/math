/// Draw the pictures used in probability/README.md (saved to probability/images/). Every number in
/// them is computed here.
///
///     ./run probability/make_figures
#include <cmath>
#include <numbers>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "probability/chance.hpp"

using namespace lab;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  TRACK = "#eeeeee";

void save(Figure& fig, const std::string& name) { fig.save("probability/images/" + name + ".svg"); }

/// Numbers from lo to hi with equal steps on a log axis.
Vec log_steps(double lo, double hi, int n) {
    Vec v;
    for (int i = 0; i < n; ++i) v.push_back(lo * std::pow(hi / lo, i / (n - 1.0)));
    return v;
}
std::string percent(double v) { return f("{:.0f}%", 100 * v); }

// ---------------------------------------------------------------- 1. favourable over total

void fig_mod_n() {
    Figure fig(11.5, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.15, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-1.75, 5.1);
    a.set_ylim(-0.75, 5.0);
    a.axis_off();
    int stay = 0;
    for (int h = 0; h < 20; ++h) {
        const int before = h % 4, after = h % 5;
        const bool same = before == after;
        stay += same;
        a.rect(after, 3 - before, 1, 1, fc(same ? PALE_GREEN : "#fafafa"), ec("#bbbbbb"), lw(1));
        a.text(after + 0.5, 3.5 - before, f("{}", h), ha("center"), va("center"), fontsize(13),
               color(same ? GREEN : "#555555"), same ? bold() : alpha(1));
    }
    for (int s = 0; s < 4; ++s) a.text(-0.12, 3.5 - s, f("server {}", s), ha("right"), va("center"), fontsize(10.5));
    for (int s = 0; s < 5; ++s) a.text(s + 0.5, 4.1, f("server {}", s), ha("center"), fontsize(10.5));
    a.text(2.5, 4.55, "after: h mod 5", ha("center"), fontsize(11.5), bold());
    a.text(-1.45, 2, "before: h mod 4", ha("center"), va("center"), rotation(90), fontsize(11.5), bold());
    a.text(2.5, -0.45, f("{} of 20 hash values keep their server", stay), ha("center"), va("center"), fontsize(12),
           color(GREEN), bold());
    a.set_title("20 equally likely cases");

    Axes& b = *ax[1];
    const std::vector<std::string> cs = {BLUE, ORANGE, "#7b4fb0"};
    const Vec at = log_steps(1, 100000, 90);
    for (int run = 0; run < 3; ++run) {
        Random rng(run + 5);
        Vec share;
        i64 n = 0, kept = 0;
        for (const double upto : at) {
            for (; n < static_cast<i64>(std::llround(upto)); ++n) {
                const std::uint64_t h = rng.getrandbits(64);
                kept += h % 4 == h % 5;
            }
            share.push_back(static_cast<double>(kept) / static_cast<double>(n));
        }
        b.plot(at, share, color(cs[static_cast<std::size_t>(run)]), lw(1.8));
    }
    b.axhline(0.2, color(GREEN), ls("--"), lw(1.8));
    b.text(90000, 0.225, "4/20 = 20%", ha("right"), fontsize(11), color(GREEN), bold());
    b.set_xscale("log");
    b.set_ylim(0, 0.45);
    b.yformat(percent);
    b.set_xlabel("number of keys counted");
    b.set_ylabel("share that kept its server");
    b.set_title("Measured: three long counts settle at 20%");
    save(fig, "mod_n");
}

// ---------------------------------------------------------------- 2. or = both sums minus the overlap

void fig_overlap() {
    Figure fig(11.5, 4.6);
    Axes& ax = fig.axes();
    ax.set_xlim(-23, 152);
    ax.set_ylim(-0.9, 11.1);
    ax.axis_off();
    struct Case {
        double from, to;
        std::string text;
    };
    const double p0 = 20, p1 = 25;  // payment is down for 5 hours, stock for 8 hours
    const std::vector<Case> cases = {{55, 63, "nothing in common"},
                                     {23, 31, "2 hours in common"},
                                     {18, 26, "payment fails only\nwhile stock is down"}};
    for (std::size_t k = 0; k < cases.size(); ++k) {
        const double y = 8.2 - 3.9 * static_cast<double>(k), s0 = cases[k].from, s1 = cases[k].to;
        const double both = std::max(0.0, std::min(p1, s1) - std::max(p0, s0)), broken = (p1 - p0) + (s1 - s0) - both;
        const std::vector<std::string> names = {"payment", "stock", "checkout"};
        for (int r = 0; r < 3; ++r) {
            ax.rect(0, y + 2 - r, 100, 0.72, fc(TRACK), ec("none"));
            ax.text(-1.5, y + 2.36 - r, names[static_cast<std::size_t>(r)], ha("right"), va("center"), fontsize(10.5));
        }
        ax.rect(p0, y + 2, p1 - p0, 0.72, fc(ORANGE), ec("none"));
        ax.rect(s0, y + 1, s1 - s0, 0.72, fc(BLUE), ec("none"));
        if (both > 0) {
            ax.rect(std::min(p0, s0), y, broken, 0.72, fc(RED), ec("none"));
        } else {
            ax.rect(p0, y, p1 - p0, 0.72, fc(RED), ec("none"));
            ax.rect(s0, y, s1 - s0, 0.72, fc(RED), ec("none"));
        }
        ax.text(103, y + 2.36, cases[k].text, va("center"), fontsize(10.5), color(GREY));
        ax.text(103, y + 0.36,
                both > 0 ? f("5 + 8 − {:g} = {:g} hours broken", both, broken) : f("5 + 8 = {:g} hours broken", broken),
                va("center"), fontsize(11.5), color(RED), bold());
    }
    for (int t = 0; t <= 100; t += 20) ax.text(t, 0.1, f("{}", t), ha("center"), va("top"), fontsize(9.5), color(GREY));
    ax.text(50, -0.45, "hour", ha("center"), va("top"), fontsize(10.5), color(GREY));
    ax.set_title("Payment is down for 5 hours, stock for 8. How long is the checkout broken?", bold());
    save(fig, "overlap");
}

// ---------------------------------------------------------------- 3. at least one

void fig_at_least_one() {
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec x = {0, 1, 2, 3};
    Vec fine, hit;
    for (const double n : x) {
        hit.push_back(1000 * probability::at_least_one(n, 0.1));
        fine.push_back(1000 - hit.back());
    }
    a.bar(x, fine, 0.68, color(GREEN));
    a.bar(x, hit, 0.68, base(fine), color(ORANGE));
    for (std::size_t i = 0; i < x.size(); ++i) {
        a.text(x[i], fine[i] / 2, f("{:,.0f}", fine[i]), ha("center"), va("center"), fontsize(12.5), color("white"),
               bold());
        if (i > 0)
            a.text(x[i], fine[i] + hit[i] / 2, f("{:.0f}", hit[i]), ha("center"), va("center"), fontsize(11.5),
                   color("white"), bold());
    }
    a.text(0, 1035, "all pages", ha("center"), fontsize(10.5));
    a.set_xticks(x, {"at the start", "server 1", "server 2", "server 3"});
    a.set_ylim(0, 1130);
    a.set_ylabel("pages");
    a.text(3.4, 1035, "at least one slow answer", ha("right"), fontsize(10.5), color(ORANGE), bold());
    a.text(3.42, 300, "no slow\nanswer\nso far", fontsize(10.5), color(GREEN), bold());
    a.set_xlim(-0.5, 4.05);
    a.set_title("Every server lets 90% of the rest pass");

    Axes& b = *ax[1];
    const Vec n = log_steps(1, 3000, 160);
    for (const auto& [p, c] : {std::pair{0.01, BLUE}, std::pair{0.001, ORANGE}}) {
        Vec exact, shortcut;
        for (const double k : n) {
            exact.push_back(probability::at_least_one(k, p));
            shortcut.push_back(k * p);
        }
        b.plot(n, shortcut, color(c), lw(1.4), ls("--"));
        b.plot(n, exact, color(c), lw(2.4));
        b.plot({1 / p}, {probability::at_least_one(1 / p, p)}, "o", color(c), ms(8), zorder(4));
    }
    b.text(50, 0.70, "100 servers, 1% slow:\n63% of the pages", ha("right"), va("center"), fontsize(10.5), color(BLUE),
           bold());
    b.text(1180, 0.585, "0.1% slow:\nthe same 63%\nat 1,000 servers", va("top"), fontsize(10.5), color(ORANGE), bold());
    b.text(97, 1.045, "shortcut np", ha("right"), fontsize(10), color(BLUE));
    b.set_xscale("log");
    b.set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
    b.set_ylim(0, 1.13);
    b.set_xlim(1, 6000);
    b.yformat(percent);
    b.set_xlabel("servers asked at the same time (n)");
    b.set_ylabel("pages with at least one slow answer");
    b.set_title("Rare for one server, normal for a page");
    save(fig, "at_least_one");
}

// ---------------------------------------------------------------- 4. independence as an area

void fig_independence() {
    Figure fig(10, 4.7);
    auto ax = fig.subplots(1, 2, {.width_ratios = {14, 10.6}});
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        a.set_xlim(-0.3, k == 0 ? 13.7 : 10.3);
        a.set_ylim(-1.6, 10.3);
        a.set_aspect_equal();
        a.axis_off();
        int both = 0;
        for (int x = 0; x < 10; ++x)
            for (int y = 0; y < 10; ++y) {
                const bool one = x == 0,
                           two = k == 0 ? y == 0 : x == 0;  // the hours in which copy 1 and copy 2 are down
                both += one && two;
                a.rect(x + 0.05, y + 0.05, 0.9, 0.9,
                       fc(one && two ? RED
                          : one      ? ORANGE
                          : two      ? BLUE
                                     : TRACK),
                       ec("none"));
            }
        if (k == 0) {
            a.text(1.3, 6, "copy 1 down: 10 hours", va("center"), fontsize(10.5), color(ORANGE), bold(),
                   bbox("white", "none", 0.25));
            a.text(10.4, 0.5, "copy 2 down:\n10 hours", va("center"), fontsize(10.5), color(BLUE), bold());
            a.text(0, -0.75, "both down: 1 hour = 10% of 10%", va("center"), fontsize(11.5), color(RED), bold());
        } else {
            a.text(1.3, 6, "copy 1 down: 10 hours\ncopy 2 down: the same 10 hours", va("center"), fontsize(10.5),
                   color(RED), bold(), bbox("white", "none", 0.25));
            a.text(0, -0.75, f("both down: {} hours", both), va("center"), fontsize(11.5), color(RED), bold());
        }
        a.set_title(k == 0 ? "Independent failures" : "One common cause");
    }
    save(fig, "independence");
}

void fig_common_cause() {
    Figure fig(10, 4.8);
    Axes& ax = fig.axes();
    const Vec copies = {1, 2, 3, 4, 5, 6};
    const double p = 0.01;
    const auto line = [&](double c, const std::string& col) {
        Vec y;
        for (const double n : copies) y.push_back(probability::all_down(static_cast<int>(n), (p - c) / (1 - c), c));
        ax.plot(copies, y, "o-", color(col), lw(2.4), ms(8));
        return y.back();
    };
    line(0, BLUE);
    line(1e-4, ORANGE);
    line(1e-3, RED);
    ax.text(6.15, 1e-3, "common cause\n0.1% of the time", va("center"), fontsize(10.5), color(RED), bold());
    ax.text(6.15, 1e-4, "common cause\n0.01% of the time", va("top"), fontsize(10.5), color(ORANGE), bold());
    ax.text(4.75, 2e-10, "independent: each new\ncopy makes it 100\ntimes rarer", ha("right"), va("top"),
            fontsize(10.5), color(BLUE), bold());
    ax.set_yscale("log");
    ax.set_ylim(3e-13, 0.1);
    ax.set_xlim(0.7, 7.6);
    ax.set_xticks(copies);
    ax.set_yticks({1e-2, 1e-3, 1e-4, 1e-6, 1e-8, 1e-10, 1e-12},
                  {"88 hours", "8.8 hours", "53 minutes", "32 seconds", "0.3 seconds", "3 ms", "0.03 ms"});
    ax.grid(true, "y");
    ax.set_xlabel("number of copies (each one is down 1% of the time)");
    ax.set_ylabel("time per year with all copies down");
    ax.set_title("A small common cause sets a limit that no further copy can pass", bold());
    save(fig, "common_cause");
}

// ---------------------------------------------------------------- 5. conditional probability

void fig_two_caches() {
    Figure fig(11.5, 4.8);
    auto ax = fig.subplots(1, 2);
    for (auto* a : ax) {
        a->set_xlim(-0.06, 1.36);
        a->set_ylim(-0.2, 1.06);
        a->axis_off();
    }
    Axes& a = *ax[0];
    a.rect(0, 0.1, 1, 0.9, fc(PALE), ec(BLUE), lw(1.6));
    a.rect(0, 0, 1, 0.1, fc(PALE_ORANGE), ec(ORANGE), lw(1.6));
    a.text(0.5, 0.55, "shared cache\n900 reads", ha("center"), va("center"), fontsize(12), color(BLUE), bold());
    a.text(0.5, 0.05, "database: 100 reads", ha("center"), va("center"), fontsize(10.5), color(ORANGE), bold());
    a.text(1.03, 0.55, "90% of\nall reads", va("center"), fontsize(11), color(BLUE));
    a.text(1.03, 0.05, "10%", va("center"), fontsize(11), color(ORANGE));
    a.set_title("Before: 1,000 reads");
    Axes& b = *ax[1];
    b.rect(0, 0, 0.5, 1, fc(PALE_GREEN), ec(GREEN), lw(1.6));
    b.rect(0.5, 0.2, 0.5, 0.8, fc(PALE), ec(BLUE), lw(1.6));
    b.rect(0.5, 0, 0.5, 0.2, fc(PALE_ORANGE), ec(ORANGE), lw(1.6));
    b.text(0.25, 0.5, "small cache\n500 reads", ha("center"), va("center"), fontsize(12), color(GREEN), bold());
    b.text(0.75, 0.6, "shared cache\n400 reads", ha("center"), va("center"), fontsize(12), color(BLUE), bold());
    b.text(0.75, 0.1, "database\n100 reads", ha("center"), va("center"), fontsize(10.5), color(ORANGE), bold());
    b.text(1.03, 0.6, "80% of\nthis column", va("center"), fontsize(11), color(BLUE));
    b.text(1.03, 0.1, "20% of\nthis column", va("center"), fontsize(11), color(ORANGE));
    b.text(0.75, -0.06, "reads that missed\nthe small cache", ha("center"), va("top"), fontsize(10.5), color(GREY));
    b.set_title("After: a small cache takes half of the reads");
    save(fig, "two_caches");
}

// ---------------------------------------------------------------- 6. Bayes with counts

void fig_alerts() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.35, 1}});
    Axes& a = *ax[0];
    a.set_xlim(0, 100);
    a.set_ylim(0, 64);
    a.axis_off();
    const auto node = [&](double x, double y, double w, const std::string& s, const std::string& face,
                          const std::string& edge, const std::string& ink = "#1a1a1a") {
        a.box(x, y, w, 11, s, fc(face), ec(edge), color(ink), lw(1.6), fontsize(11.5));
    };
    const auto edge = [&](Point from, Point to, const std::string& s, double dx, const std::string& side) {
        a.arrow(from, to, color(GREY), lw(1.4), shrink(1));
        a.text((from.first + to.first) / 2 + dx, (from.second + to.second) / 2 + 0.5, s, ha(side), va("center"),
               fontsize(10.5), color("#333333"));
    };
    node(50, 57, 34, "100,000 minutes", "#f4f4f4", "#999999");
    edge({42, 51.5}, {25, 39.5}, "0.1%", -3, "right");
    edge({58, 51.5}, {75, 39.5}, "99.9%", 3, "left");
    node(24, 33, 30, "100 broken", PALE_RED, RED);
    node(76, 33, 34, "99,900 healthy", PALE_GREEN, GREEN);
    edge({20, 27.5}, {13, 15.5}, "90%", -1.8, "right");
    edge({28, 27.5}, {35, 15.5}, "10%", 1.8, "left");
    edge({72, 27.5}, {62, 15.5}, "1%", -2, "right");
    edge({80, 27.5}, {87.5, 15.5}, "99%", 2, "left");
    node(12, 9, 19, "90\nalerts", RED, RED, "white");
    node(36, 9, 19, "10\nmissed", "white", RED);
    node(61, 9, 21, "999\nalerts", "#f2c14e", "#b8860b");
    node(88, 9, 22, "98,901\nquiet", "white", GREEN);
    a.set_title("Count first: where do the alerts come from?");
    Axes& b = *ax[1];
    const int side = 33;  // 33 x 33 = 1,089: one dot per alert
    b.set_xlim(-1, side);
    b.set_ylim(-1, side);
    b.set_aspect_equal();
    b.axis_off();
    Vec rx, ry, gx, gy;
    for (int i = 0; i < side * side; ++i) {
        const double x = i % side, y = side - 1 - i / side;
        (i < 90 ? rx : gx).push_back(x);
        (i < 90 ? ry : gy).push_back(y);
    }
    b.plot(gx, gy, "o", color("#f2c14e"), ms(4.6));
    b.plot(rx, ry, "o", color(RED), ms(4.6));
    b.set_title(f("All 1,089 alerts: 90 real (red), 999 false → {:.1f}%", 100 * probability::bayes(0.001, 0.9, 0.01)));
    save(fig, "alerts");
}

void fig_base_rate() {
    Figure fig(9.6, 4.8);
    Axes& ax = fig.axes();
    const Vec base = log_steps(1e-5, 0.5, 200);
    const std::vector<std::tuple<double, std::string, std::string>> lines = {
        {0.01, BLUE, "1% false alarms"}, {0.001, GREEN, "0.1%"}, {0.0001, ORANGE, "0.01%"}};
    ax.axvline(0.001, color(GREY), ls(":"), lw(1.4));
    ax.text(0.00093, 1.035, "broken 0.1% of the time", ha("right"), fontsize(10.5), color(GREY));
    for (const auto& [wrong, c, name] : lines) {
        Vec y;
        for (const double b : base) y.push_back(probability::bayes(b, 0.9, wrong));
        ax.plot(base, y, color(c), lw(2.4));
        const double at = probability::bayes(0.001, 0.9, wrong);
        ax.plot({0.001}, {at}, "o", color(c), ms(8), zorder(4));
        ax.text(0.00118, at - 0.012, f("{:.0f}%", 100 * at), va("top"), fontsize(11), color(c), bold());
    }
    ax.text(0.024, 0.60, "false alarms in 1%\nof the healthy minutes", va("center"), fontsize(10.5), color(BLUE),
            bold());
    ax.text(0.00042, 0.40, "in 0.1%", ha("right"), va("center"), fontsize(10.5), color(GREEN), bold());
    ax.text(0.000052, 0.45, "in 0.01%", ha("right"), va("center"), fontsize(10.5), color(ORANGE), bold());
    ax.set_xscale("log");
    ax.set_xticks({1e-5, 1e-4, 1e-3, 1e-2, 1e-1}, {"0.001%", "0.01%", "0.1%", "1%", "10%"});
    ax.set_ylim(0, 1.1);
    ax.yformat(percent);
    ax.set_xlabel("base rate: how often the service is really broken");
    ax.set_ylabel("share of the alerts that are real");
    ax.set_title("The same alert is useless or excellent. The base rate decides", bold());
    save(fig, "base_rate");
}

// ---------------------------------------------------------------- 7. the birthday problem

void fig_birthday() {
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 3, {.width_ratios = {0.92, 1, 1.05}});
    Axes& a = *ax[0];
    a.set_xlim(-1.15, 1.15);
    a.set_ylim(-1.15, 1.15);
    a.set_aspect_equal();
    a.axis_off();
    const int people = 23;
    Vec px, py;
    for (int i = 0; i < people; ++i) {
        const double t = 2 * std::numbers::pi * i / people;
        px.push_back(std::cos(t));
        py.push_back(std::sin(t));
    }
    int pairs = 0;
    for (std::size_t i = 0; i < px.size(); ++i)
        for (std::size_t j = i + 1; j < px.size(); ++j) {
            a.plot({px[i], px[j]}, {py[i], py[j]}, color(BLUE), lw(0.6), alpha(0.55), zorder(1));
            ++pairs;
        }
    a.plot(px, py, "o", color(ORANGE), ms(9), zorder(3));
    a.set_title(f("{} people are {} pairs", people, pairs));

    Axes& b = *ax[1];
    Vec n, any, mine;
    for (int k = 1; k <= 70; ++k) {
        n.push_back(k);
        any.push_back(1 - probability::all_different(k, 365));
        mine.push_back(probability::at_least_one(k - 1, 1.0 / 365));
    }
    b.plot(n, any, color(BLUE), lw(2.4));
    b.plot(n, mine, color(GREY), lw(2), ls("--"));
    b.plot({23}, {any[22]}, "o", color(ORANGE), ms(9), zorder(4));
    b.text(25.5, any[22] - 0.02, f("23 people: {:.0f}%", 100 * any[22]), va("top"), fontsize(10.5), color(ORANGE),
           bold());
    b.text(16.5, 0.78, "two of them\nshare a birthday", ha("center"), fontsize(10.5), color(BLUE), bold());
    b.text(69, 0.235, "someone shares\nMY birthday", ha("right"), fontsize(10.5), color(GREY), bold());
    b.set_ylim(0, 1.03);
    b.set_xlim(0, 71);
    b.yformat(percent);
    b.set_xlabel("people in the room");
    b.set_title("50% long before the year is full");

    Axes& c = *ax[2];
    const std::vector<std::tuple<int, std::string, double>> kinds = {
        {32, RED, 1.2e3}, {64, BLUE, 8e7}, {122, GREEN, 4e16}};
    for (const auto& [bits, col, x] : kinds) {
        const double N = std::pow(2.0, bits), half = std::sqrt(2 * N * std::log(2.0));
        const Vec ids = log_steps(half * 2e-5, half * 30, 160);
        Vec y;
        for (const double k : ids) y.push_back(probability::collision(k, N));
        c.plot(ids, y, color(col), lw(2.4));
        c.plot({half}, {0.5}, "o", color(col), ms(7), zorder(4));
        c.text(x, 2e-5, bits == 122 ? "122 bits\n(UUIDv4)" : f("{} bits", bits), va("center"), fontsize(10.5),
               color(col), bold());
    }
    c.axhline(0.5, color(GREY), ls(":"), lw(1.4));
    c.text(1.6, 0.36, "50%", va("top"), fontsize(10), color(GREY));
    c.set_xscale("log");
    c.set_yscale("log");
    c.set_ylim(1e-9, 3);
    c.set_xlim(1, 1e20);
    c.set_xticks({1e0, 1e5, 1e10, 1e15, 1e20}, {"1", "$10^5$", "$10^{10}$", "$10^{15}$", "$10^{20}$"});
    c.set_yticks({1e-9, 1e-6, 1e-3, 1}, {"1 in a billion", "1 in a million", "1 in 1,000", "1"});
    c.set_xlabel("number of random ids");
    c.set_title("Chance of two equal random ids");
    save(fig, "birthday");
}

// ---------------------------------------------------------------- 8. balls into bins

void fig_bins() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.1, 1}});
    Axes& a = *ax[0];
    const int m = 50;
    Random rng(5);
    std::vector<int> count(m, 0);
    Vec bx, by;
    for (int i = 0; i < m; ++i) {
        const auto k = static_cast<std::size_t>(rng.below(m));
        bx.push_back(static_cast<double>(k) + 1);
        by.push_back(++count[k] - 0.5);
    }
    int empty = 0;
    for (int k = 0; k < m; ++k)
        if (count[static_cast<std::size_t>(k)] == 0) {
            a.rect(k + 0.55, 0, 0.9, 4.4, fc(PALE_RED), ec("none"), alpha(0.75), zorder(0));
            ++empty;
        }
    a.plot(bx, by, "o", color(BLUE), ms(8.4), zorder(3));
    a.set_xlim(0, m + 1);
    a.set_ylim(0, 5.3);
    a.set_yticks({0, 1, 2, 3, 4, 5});
    a.set_xlabel("bin");
    a.set_ylabel("balls in the bin");
    a.text(25.5, 4.75, f("{} bins stay empty (on average {:.0f})", empty, probability::empty_bins(m, m)), ha("center"),
           va("center"), fontsize(11), color(RED), bold());
    a.set_title("50 balls thrown at random into 50 bins");

    Axes& b = *ax[1];
    const int servers = 100;
    Vec at;
    for (int r = 0; r <= 700; r += 2) at.push_back(r);
    for (int run = 0; run < 5; ++run) {
        Random other(run + 20);
        std::vector<int> hit(servers, 0);
        Vec used;
        int distinct = 0, r = 0;
        for (const double upto : at) {
            for (; r < static_cast<int>(upto); ++r)
                distinct += hit[static_cast<std::size_t>(other.below(servers))]++ == 0;
            used.push_back(distinct);
        }
        b.plot(at, used, color("#9db9e3"), lw(1.1));
    }
    Vec mean;
    for (const double r : at) mean.push_back(servers - probability::empty_bins(r, servers));
    b.plot(at, mean, color(BLUE), lw(2.4));
    const double all = probability::balls_until_full(servers),
                 first = servers - probability::empty_bins(servers, servers);
    b.plot({100}, {first}, "o", color(ORANGE), ms(9), zorder(4));
    b.text(122, first - 1, f("after 100 requests\nonly {:.0f} servers were hit", first), va("top"), fontsize(10.5),
           color(ORANGE), bold());
    b.axvline(all, color(RED), ls("--"), lw(1.6));
    b.text(all - 10, 30, f("the last server is hit\nafter {:.0f} requests\non average", all), ha("right"), va("top"),
           fontsize(10.5), color(RED), bold());
    b.set_ylim(0, 107);
    b.set_xlim(0, 700);
    b.set_xlabel("requests sent to random servers");
    b.set_ylabel("servers hit at least once (of 100)");
    b.set_title("Quick at first, very slow at the end");
    save(fig, "bins");
}

}  // namespace

int main() {
    fig_mod_n();
    fig_overlap();
    fig_at_least_one();
    fig_independence();
    fig_common_cause();
    fig_two_caches();
    fig_alerts();
    fig_base_rate();
    fig_birthday();
    fig_bins();
    print("10 figures saved to probability/images/");
}
