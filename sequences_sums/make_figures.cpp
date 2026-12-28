/// Draw the pictures used in sequences_sums/README.md (saved to sequences_sums/images/). Every number in
/// them is computed here.
///
///     ./run sequences_sums/make_figures
#include <cmath>

#include "common/plot.hpp"
#include "sequences_sums/sums.hpp"

using namespace lab;
using namespace lab::plot;
using namespace sequences_sums;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_GREY = "#efefef";

void save(Figure& fig, const std::string& name) { fig.save("sequences_sums/images/" + name + ".svg"); }

/// 0, 1, 2, ..., n.
List count_to(int n) {
    List v;
    for (int i = 0; i <= n; ++i) v.push_back(i);
    return v;
}

// ---------------------------------------------------------------- 1. two staircases

void fig_staircase() {
    const int n = 5;
    Figure fig(11, 4.2);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1, 1.1}});
    Axes& a = *ax[0];
    a.set_aspect_equal();
    a.axis_off();
    a.set_xlim(-2.2, 6.2);
    a.set_ylim(-0.9, 6.9);
    for (int k = 1; k <= n; ++k) {
        for (int row = 0; row < n + 1; ++row)
            a.rect(k - 1, row, 1, 1, fc(row < k ? PALE : PALE_ORANGE), ec(row < k ? BLUE : ORANGE), lw(1.2));
        a.text(k - 0.5, -0.45, f("{}", k), ha("center"), va("center"), fontsize(12), color(BLUE), bold());
        a.text(k - 0.5, 6.4, f("{}", n + 1 - k), ha("center"), va("center"), fontsize(12), color(ORANGE), bold());
    }
    a.arrow({-0.35, 0}, {-0.35, n + 1}, color("black"), arrowstyle("<->"), lw(1.3), shrink(0));
    a.text(-0.6, 3, "5 + 1", ha("right"), va("center"), fontsize(11.5));
    a.set_title(f("5 columns of 6 = {}: the sum, counted twice", n * (n + 1)));
    Axes& b = *ax[1];
    const List steps = {10, 20, 40};
    List work;
    for (const double m : steps) work.push_back(arithmetic_sum(1, m, m));
    b.bar({"10 steps", "20 steps", "40 steps"}, work, 0.62, color(BLUE));
    for (std::size_t i = 0; i < work.size(); ++i)
        b.text(static_cast<double>(i), work[i] + 18,
               i ? f("{:g}\n({:.1f} times as much)", work[i], work[i] / work[i - 1]) : f("{:g}", work[i]), ha("center"),
               va("bottom"), fontsize(11));
    b.set_ylim(0, 980);
    b.set_ylabel("1 + 2 + ... + n");
    b.set_title("Twice the steps, almost four times the work");
    save(fig, "staircase");
}

// ---------------------------------------------------------------- 2. multiply, subtract, cancel

void fig_cancel() {
    const double r = 0.2;
    const int n = 4;
    List term;
    for (int k = 0; k <= n; ++k) term.push_back(1000 * std::pow(r, k));
    Figure fig(11, 4.4);
    Axes& a = fig.axes();
    a.axis_off();
    a.set_xlim(-1.5, 7.6);
    a.set_ylim(-0.75, 3.6);
    const auto cell = [&](int k, double y, const std::string& sign, const std::string& face, const std::string& edge) {
        a.rect(k * 1.15, y - 0.27, 0.85, 0.54, fc(face), ec(edge), lw(1.5), rounding(0.08));
        a.text(k * 1.15 + 0.425, y, f("{:g}", term[static_cast<std::size_t>(k)]), ha("center"), va("center"),
               fontsize(12.5), bold());
        if (!sign.empty()) a.text(k * 1.15 - 0.15, y, sign, ha("center"), va("center"), fontsize(13));
    };
    for (int k = 0; k < n; ++k) {
        cell(k, 3, k ? "+" : "", k ? PALE_GREY : PALE, k ? GREY : BLUE);
        cell(k + 1, 1.8, k ? "+" : "", k == n - 1 ? PALE_ORANGE : PALE_GREY, k == n - 1 ? ORANGE : GREY);
        a.arrow({k * 1.15 + 0.6, 2.7}, {k * 1.15 + 1.4, 2.1}, color(GREY), lw(1.2), shrink(1));
        a.text(k * 1.15 + 1.12, 2.46, "× 0.2", ha("left"), va("center"), fontsize(9.5), color(GREY));
    }
    a.text(-0.2, 3, "S  =", ha("right"), va("center"), fontsize(13), bold());
    a.text(-0.2, 1.8, "0.2 · S  =", ha("right"), va("center"), fontsize(13), bold());
    a.text(-0.2, 0.3, "0.8 · S  =", ha("right"), va("center"), fontsize(13), bold());
    a.plot({-1.4, 5.6}, {1.05, 1.05}, color("black"), lw(1.3));
    a.text(5.75, 1.05, "subtract", va("center"), fontsize(11));
    cell(0, 0.3, "", PALE, BLUE);
    cell(n, 0.3, "−", PALE_ORANGE, ORANGE);
    a.text(1.15 * 2 + 0.42, 0.3, "the same numbers in both lines:\nthey cancel", ha("center"), va("center"),
           fontsize(11), color(GREY));
    a.text(0.425, -0.35, "first term", ha("center"), va("center"), fontsize(10.5), color(BLUE));
    a.text(1.15 * n + 0.425, -0.35, "first missing term", ha("center"), va("center"), fontsize(10.5), color(ORANGE));
    a.text(5.75, 0.3,
           f("=  {:g}\nS = {:g} / 0.8 = {:g}", term[0] - term[4], term[0] - term[4], geometric_sum(1000, r, n)),
           va("center"), fontsize(12), color(GREEN), bold());
    a.set_title("Multiply, subtract, and only the two ends are left", bold());
    save(fig, "cancel");
}

// ---------------------------------------------------------------- 3. the endless sum

void fig_geometric_sum() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    for (int n = 1; n <= 6; ++n) {
        const double y = 6 - n;
        double x = 0;
        for (int k = 0; k < n; ++k) {
            const double piece = std::pow(0.5, k);
            const bool newest = k == n - 1;
            a.rect(x, y + 0.14, piece, 0.72, fc(newest ? BLUE : PALE), ec(BLUE), lw(1));
            x += piece;
        }
        a.rect(x, y + 0.14, 2 - x, 0.72, fc("white"), ec(GREY), ls(":"), lw(1.2));
        a.text(2.05, y + 0.5, f("sum {:g}, gap {:g}", x, 2 - x), va("center"), fontsize(10.5));
    }
    a.set_xlim(0, 2.95);
    a.set_ylim(0, 6.1);
    a.set_yticks({});
    a.set_xticks({0, 0.5, 1, 1.5, 2});
    a.set_title("1 + 1/2 + 1/4 + ...: each piece fills half of the gap");
    Axes& b = *ax[1];
    const std::vector<std::pair<double, std::string>> ratios = {{0.9, RED}, {0.8, ORANGE}, {0.5, BLUE}, {0.2, GREEN}};
    const List n = count_to(40);
    for (const auto& [r, c] : ratios) {
        List s;
        for (const double k : n) s.push_back(geometric_sum(1, r, static_cast<int>(k)));
        b.hline(endless_sum(1, r), 0, 40, color(c), ls(":"), lw(1.2));
        b.plot(n, s, color(c), lw(2.2));
        b.text(41, endless_sum(1, r), f("ratio {:g}: limit {:g}", r, endless_sum(1, r)), va("center"), fontsize(10.5),
               color(c));
    }
    b.plot({0, 12}, {0, 12}, color(GREY), lw(1.8), ls("--"));
    b.text(12.6, 11.6, "ratio 1: no limit", va("center"), fontsize(10.5), color(GREY));
    b.set_xlim(0, 58);
    b.set_ylim(0, 12.4);
    b.set_xticks({0, 10, 20, 30, 40});
    b.set_xlabel("number of terms");
    b.set_ylabel("sum so far");
    b.set_title("The closer the ratio is to 1, the higher the limit");
    save(fig, "geometric_sum");
}

// ---------------------------------------------------------------- 4. the last term decides

void fig_last_level() {
    Figure fig(11, 4);
    auto ax = fig.subplots(1, 2);
    for (int p = 0; p < 2; ++p) {
        Axes& a = *ax[static_cast<std::size_t>(p)];
        const double ratio = p ? 10 : 2;
        const int levels = p ? 4 : 6;
        double y = 0;
        const double last = std::pow(ratio, levels - 1);
        for (int k = 0; k < levels - 1; ++k) {
            const double t = std::pow(ratio, k);
            a.rect(0, y, 1, t, fc(PALE_ORANGE), ec(ORANGE), lw(1.1));
            if (t / last > 0.09) a.text(0.5, y + t / 2, f("{:g}", t), ha("center"), va("center"), fontsize(10.5));
            y += t;
        }
        a.rect(1.5, 0, 1, last, fc(PALE), ec(BLUE), lw(1.4));
        a.text(2, last / 2, f("the last one:\n{:g}", last), ha("center"), va("center"), fontsize(11.5), color(BLUE),
               bold());
        a.text(0.5, y + last * 0.02, f("all before it: {:g}", y), ha("center"), va("bottom"), fontsize(11),
               color(ORANGE), bold());
        a.set_xlim(-0.4, 2.9);
        a.set_ylim(0, last * 1.12);
        a.set_xticks({});
        a.set_yticks({});
        a.spines("left bottom", false);
        a.hline(0, -0.3, 2.8, color("#444444"), lw(1));
        a.set_title(p ? f("Every level 10 times larger: the last one has {:.0f}%", last / (last + y) * 100)
                      : f("Doubling: the last one has {:.0f}%", last / (last + y) * 100));
    }
    save(fig, "last_level");
}

// ---------------------------------------------------------------- 5. harmonic sums

void fig_harmonic() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const int bars = 9;
    List xs, ys;
    for (double x = 1; x <= bars + 1.001; x += 0.05) {
        xs.push_back(x);
        ys.push_back(1 / x);
    }
    for (int k = 1; k <= bars; ++k) {
        a.rect(k, 0, 1, 1.0 / k, fc(PALE), ec(BLUE), lw(0.9), zorder(1));
        std::vector<Point> corner = {{k + 1.0, 1.0 / k}}, moved = {{1.0, 1.0 / k}};
        for (double u = 1; u >= -1e-9; u -= 0.05) {
            corner.push_back({k + u, 1 / (k + u)});
            moved.push_back({u, 1 / (k + u)});
        }
        a.polygon(corner, fc(ORANGE), ec("none"), zorder(2));
        a.polygon(moved, fc(ORANGE), ec("white"), lw(0.6), zorder(2));
    }
    a.rect(0, 0, 1, 1, fc("none"), ec(GREY), ls(":"), lw(1.2), zorder(3));
    a.plot(xs, ys, color("black"), lw(1.8), zorder(4));
    a.text(4.2, 0.36, "curve 1/x: the area below\nit is the logarithm", fontsize(10.5), va("bottom"));
    a.text(2.25, 0.9,
           "the orange corners, moved to the left:\nwith more and more bars they fill\n0.577 of the first square",
           fontsize(10.5), color(ORANGE), va("center"));
    for (const int k : {1, 2, 3, 4})
        a.text(k + 0.5, 0.04, k == 1 ? std::string("1") : f("1/{}", k), ha("center"), fontsize(10), color(BLUE),
               zorder(5));
    a.set_xlim(0, bars + 1.0);
    a.set_ylim(0, 1.05);
    a.set_xticks(count_to(bars + 1));
    a.set_title("1 + 1/2 + 1/3 + ... as areas");
    Axes& b = *ax[1];
    const i64 n = 100000;
    const double all = harmonic(n);
    List ks, share;
    for (double e = 0; e <= 5.0001; e += 0.1) {
        const i64 k = std::lround(std::pow(10, e));
        ks.push_back(static_cast<double>(k));
        share.push_back(harmonic(k) / all * 100);
    }
    b.plot(ks, share, color(BLUE), lw(2.4));
    for (const i64 k : {1, 10, 100, 1000, 10000}) {
        const double s = harmonic(k) / all * 100;
        b.plot(List{static_cast<double>(k)}, List{s}, "o", color(k == 1000 ? ORANGE : BLUE), ms(k == 1000 ? 9 : 7),
               zorder(3));
        b.text(static_cast<double>(k) * 1.35, s - 1.5, f("{:.0f}%", s), va("top"), fontsize(11),
               color(k == 1000 ? ORANGE : BLUE), bold());
    }
    b.set_xscale("log");
    b.set_xticks({1, 10, 100, 1000, 10000, 100000}, {"1", "10", "100", "1,000", "10,000", "100,000"});
    b.set_ylim(0, 105);
    b.set_xlabel("products in the cache (of 100,000)");
    b.set_ylabel("requests answered (%)");
    b.set_title(f("10 times the cache: about {:.0f} points more", std::log(10) / all * 100));
    save(fig, "harmonic");
}

// ---------------------------------------------------------------- 6. fixed points

void fig_fixed_point() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const auto rule = [](double keep) { return [keep](double x) { return keep * x + 0.2; }; };
    a.axhline(2, color(GREEN), ls("--"), lw(1.5));
    for (const auto& [start, c] : {std::pair<double, std::string>{5, ORANGE}, {2, GREEN}, {0, BLUE}}) {
        a.plot(count_to(40), iterate(start, 40, rule(0.9)), "o-", color(c), ms(3.5), lw(1.4));
        a.text(1.6,
               start == 5   ? 5.02
               : start == 2 ? 2.22
                            : 0.02,
               f("starts at {:g}", start), fontsize(11), color(c), va("center"));
    }
    a.set_ylim(-0.4, 5.6);
    a.set_xlabel("step");
    a.set_ylabel("memory");
    a.set_title("x = 0.9 · x + 0.2: every start ends at 2");
    Axes& b = *ax[1];
    for (const auto& [keep, c, name] : {std::tuple<double, std::string, std::string>{1.1, RED, "times 1.1: runs away"},
                                        {1, GREY, "times 1: grows by 0.2 per step"},
                                        {0.9, BLUE, "times 0.9: settles at 2"}}) {
        const List x = iterate(1, 20, rule(keep));
        b.plot(count_to(20), x, "o-", color(c), ms(3.5), lw(1.6));
        b.text(20.6, x.back(), name, fontsize(11), color(c), va("center"));
    }
    b.set_xlim(0, 34);
    b.set_ylim(0, 20);
    b.set_xticks({0, 5, 10, 15, 20});
    b.set_yticks({0, 5, 10, 15, 20});
    b.set_xlabel("step");
    b.set_title("The same start, the same + 0.2, another factor");
    save(fig, "fixed_point");
}

// ---------------------------------------------------------------- 7. running totals

void fig_running_total() {
    const List x = {3, 1, 4, 1, 5, 9, 2, 6}, p = running_total(x);
    Figure fig(9, 5.4);
    auto ax = fig.subplots(2, 1, {.height_ratios = {1, 1.5}});
    Axes& a = *ax[0];
    for (std::size_t i = 0; i < x.size(); ++i) {
        const bool in = i >= 3 && i <= 5;
        const double left = static_cast<double>(i);
        a.rect(left + 0.05, 0, 0.9, x[i], fc(in ? ORANGE : PALE), ec(in ? ORANGE : BLUE), lw(1));
        a.text(left + 0.5, x[i] + 0.4, f("{:g}", x[i]), ha("center"), va("bottom"), fontsize(11),
               color(in ? ORANGE : BLUE), bold());
    }
    a.set_xlim(0, 8.6);
    a.set_ylim(0, 11.5);
    a.set_xticks({0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5}, {"1", "2", "3", "4", "5", "6", "7", "8"});
    a.set_ylabel("requests");
    a.set_title("Requests per minute: minutes 4 to 6 have 1 + 5 + 9 = 15");
    Axes& b = *ax[1];
    b.step(count_to(8), p, where("post"), color(BLUE), lw(2));
    for (std::size_t j = 0; j < p.size(); ++j) {
        b.plot(List{static_cast<double>(j)}, List{p[j]}, "o", color(BLUE), ms(6), zorder(3));
        if (j != 3 && j != 6)
            b.text(static_cast<double>(j) - 0.08, p[j] + 1, f("{:g}", p[j]), ha("right"), va("bottom"), fontsize(10.5),
                   color(BLUE));
    }
    b.plot({3, 6.55}, {p[3], p[3]}, color(ORANGE), ls(":"), lw(1.3));
    b.plot({6, 6.55}, {p[6], p[6]}, color(ORANGE), ls(":"), lw(1.3));
    b.arrow({6.5, p[3]}, {6.5, p[6]}, color(ORANGE), arrowstyle("<->"), lw(2), shrink(0));
    b.text(6.62, 15.5, "23 − 8 = 15", va("center"), fontsize(12), color(ORANGE), bold());
    b.text(2.92, p[3] + 1, "8", ha("right"), va("bottom"), fontsize(11.5), color(ORANGE), bold());
    b.text(5.92, p[6] + 1, "23", ha("right"), va("bottom"), fontsize(11.5), color(ORANGE), bold());
    b.set_xlim(0, 8.6);
    b.set_ylim(0, 35);
    b.set_xlabel("after minute");
    b.set_ylabel("running total");
    save(fig, "running_total");
}

// ---------------------------------------------------------------- 8. a counter that restarts

void fig_counter() {
    const List t = {0, 15, 30, 45, 60}, c = {100, 130, 170, 20, 50};
    List grown = {0};
    for (std::size_t i = 1; i < c.size(); ++i)
        grown.push_back(increase(List(c.begin(), c.begin() + static_cast<std::ptrdiff_t>(i) + 1)));
    Figure fig(9.5, 4);
    Axes& a = fig.axes();
    a.plot(List(t.begin(), t.begin() + 3), List(c.begin(), c.begin() + 3), "o-", color(BLUE), lw(2), ms(8));
    a.plot(List(t.begin() + 3, t.end()), List(c.begin() + 3, c.end()), "o-", color(BLUE), lw(2), ms(8));
    a.plot({t[2], t[3]}, {c[2], c[3]}, color(RED), ls("--"), lw(1.5));
    a.plot(t, grown, "o-", color(GREEN), lw(2), ms(8));
    for (std::size_t i = 0; i < t.size(); ++i) {
        a.text(t[i] + (i == 3 ? -1.2 : 0), c[i] + (i == 3 ? -1 : 8), f("{:g}", c[i]), ha(i == 3 ? "right" : "center"),
               va(i == 3 ? "center" : "bottom"), fontsize(11.5), color(BLUE), bold());
        if (i)
            a.text(t[i], grown[i] + (i == 1 ? -9 : 8), f("{:g}", grown[i]), ha("center"), va(i == 1 ? "top" : "bottom"),
                   fontsize(11.5), color(GREEN), bold());
    }
    a.text(36.3, 128, "restart: the counter\nbegins again at 0", fontsize(11), color(RED), va("bottom"));
    a.text(63, c.back(), "the counter:\nlast − first = −50", fontsize(11), color(BLUE), va("center"));
    a.text(63, grown.back(), "the added differences:\n+30 +40 +20 +30 = 120", fontsize(11), color(GREEN), va("center"));
    a.set_xlim(-2, 86);
    a.set_ylim(-12, 205);
    a.set_xticks(t);
    a.set_xlabel("seconds");
    a.set_ylabel("requests");
    a.set_title("Add up the differences, and a restart does no harm", bold());
    save(fig, "counter");
}

// ---------------------------------------------------------------- 9. a moving sum forgets suddenly

void fig_moving_sum() {
    List bad(70, 0.0);
    bad[10] = 30;  // one outage of 30 minutes on day 10
    const std::size_t w = 28;
    const List moving = moving_sum(bad, w);
    Figure fig(9.5, 3.7);
    Axes& a = fig.axes();
    List day = count_to(69);
    a.rect(10, 0, static_cast<double>(w), 30, fc(PALE), ec("none"), zorder(0.5));
    a.step(day, moving, where("post"), color(BLUE), lw(2.2));
    a.bar(List{10.0}, List{30.0}, 1.0, color(ORANGE), zorder(3));
    a.text(8.9, 24, "the bad day:\n30 minutes down", ha("right"), va("center"), fontsize(11), color(ORANGE));
    a.text(24.5, 15, "the sum of the last 28 days\nstays at 30 minutes", ha("center"), va("center"), fontsize(11),
           color(BLUE));
    a.text(39, 24, "28 days later it is\nforgotten in one step", va("center"), fontsize(11), color(BLUE));
    a.set_xlim(-6, 62);
    a.set_ylim(0, 36);
    a.set_xticks({0, 10, 20, 30, 38, 50, 60});
    a.set_xlabel("day");
    a.set_ylabel("minutes down");
    a.set_title("One bad day in a moving sum of 28 days", bold());
    save(fig, "moving_sum");
}

// ---------------------------------------------------------------- 10. a watermark

void fig_watermark() {
    const List time = {2, 5, 4, 9, 7, 3, 12, 10}, top = largest_so_far(time);
    const double wait = 3;
    Figure fig(10.5, 5);
    Axes& a = fig.axes();
    List n, mark;
    for (std::size_t i = 0; i < time.size(); ++i) {
        n.push_back(static_cast<double>(i) + 1);
        mark.push_back(top[i] - wait);
    }
    List nx = n, tx = top, mx = mark;
    nx.push_back(9);
    tx.push_back(top.back());
    mx.push_back(mark.back());
    a.rect(0.4, 0, 8.6, 5, fc("#f3f3f3"), ec("none"), zorder(0.2));
    a.hline(5, 0.4, 9, color(GREY), lw(1), ls(":"));
    a.step(nx, tx, where("post"), color(BLUE), lw(2.2), zorder(2));
    a.step(nx, mx, where("post"), color(GREEN), lw(2.2), zorder(2));
    for (std::size_t i = 0; i < time.size(); ++i) {
        const bool late = i > 0 && time[i] < mark[i - 1];
        a.plot(List{n[i]}, List{time[i]}, "o", color(late ? RED : "black"), ms(9), zorder(4));
        a.text(n[i] + 0.13, time[i] - 0.25,
               late ? f("{:g} s: too late,\nthe window is closed", time[i]) : f("{:g} s", time[i]), va("top"),
               fontsize(10.5), color(late ? RED : "black"));
    }
    a.text(9.1, top.back(), "newest so far:\nonly up", va("center"), fontsize(11), color(BLUE), bold());
    a.text(9.1, mark.back(), "watermark:\n3 s behind it", va("center"), fontsize(11), color(GREEN), bold());
    a.text(9.1, 2.5, "window from\n0 to 5 s", va("center"), fontsize(11), color(GREY));
    a.annotate("the watermark passes 5:\nthe window closes", {4, 5}, {2.6, 10.6}, color(GREEN), fontsize(11),
               ha("center"), lw(1.2));
    a.set_xlim(0.4, 10.9);
    a.set_ylim(-1.6, 13.4);
    a.set_xticks(n);
    a.set_xlabel("clicks in the order in which they arrive");
    a.set_ylabel("time of the click (s)");
    a.set_title("The dots jump up and down, the two lines only go up", bold());
    save(fig, "watermark");
}

// ---------------------------------------------------------------- 11. limits

void fig_limits() {
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    List w, sent;
    for (int k = 2; k <= 64; ++k) {
        w.push_back(k);
        sent.push_back(2.0 * (k - 1) / k);
    }
    a.axhspan(1.9, 2.1, color(PALE_GREEN), alpha(0.9));
    a.axhline(2, color(GREEN), ls("--"), lw(1.5));
    a.plot(w, sent, "o", color(BLUE), ms(4.5), zorder(3));
    a.axvline(20, color(GREY), ls(":"), lw(1.2));
    a.text(21, 1.2, "after W = 20 all dots\nstay inside the band", fontsize(11), va("center"));
    a.text(63.5, 2.125, "closer than 0.1 to the limit 2", ha("right"), va("bottom"), fontsize(10.5), color(GREEN));
    a.set_ylim(0.95, 2.25);
    a.set_xlim(0, 65);
    a.set_xlabel("number of GPUs in the ring, W");
    a.set_ylabel("data sent per GPU (times its own data)");
    a.set_title("2 (W − 1) / W comes as close to 2 as you like");
    Axes& b = *ax[1];
    List n = count_to(40), half, harm;
    for (const double k : n) {
        half.push_back(geometric_sum(1, 0.5, static_cast<int>(k)));
        harm.push_back(harmonic(static_cast<i64>(k)));
    }
    b.axhline(2, color(GREEN), ls("--"), lw(1.5));
    b.plot(n, harm, color(RED), lw(2.4));
    b.plot(n, half, color(BLUE), lw(2.4));
    b.text(39.5, 1.86, "1 + 1/2 + 1/4 + 1/8 + ...: a ceiling at 2", ha("right"), va("top"), fontsize(11), color(BLUE));
    b.text(39.5, 3.55, "1 + 1/2 + 1/3 + 1/4 + ...:\npasses every number", ha("right"), va("top"), fontsize(11),
           color(RED));
    b.set_xlim(0, 41);
    b.set_ylim(0, 4.6);
    b.set_xlabel("number of terms");
    b.set_ylabel("sum so far");
    b.set_title("Both only go up, in smaller and smaller steps");
    save(fig, "limits");
}

}  // namespace

int main() {
    fig_staircase();
    fig_cancel();
    fig_geometric_sum();
    fig_last_level();
    fig_harmonic();
    fig_fixed_point();
    fig_running_total();
    fig_counter();
    fig_moving_sum();
    fig_watermark();
    fig_limits();
    print("11 figures saved to sequences_sums/images/");
}
