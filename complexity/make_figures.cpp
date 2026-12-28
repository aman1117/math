/// Draw the pictures used in complexity/README.md (saved to complexity/images/). Every count and every
/// curve in them is computed here, with the counting algorithms of counted.hpp.
///
///     ./run complexity/make_figures
#include <cmath>

#include "common/plot.hpp"
#include "common/random.hpp"
#include "complexity/counted.hpp"

using namespace lab;
using namespace lab::plot;
using namespace complexity;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  PALE_GREY = "#eeeeee", EDGE_GREY = "#c4c4c4";

void save(Figure& fig, const std::string& name) { fig.save("complexity/images/" + name + ".svg"); }

/// One small square with an optional number in it. A coloured border lies above the grey ones of its neighbours.
void cell(Axes& a, double x, double y, const std::string& fill, const std::string& edge, const std::string& text = "",
          double size = 11) {
    a.rect(x, y, 1, 1, fc(fill), ec(edge), lw(1.2), zorder(edge == EDGE_GREY ? 2 : 2.5));
    if (!text.empty()) a.text(x + 0.5, y + 0.5, text, ha("center"), va("center"), fontsize(size), zorder(3));
}

/// A panel without axes in which one unit is equally long in both directions.
void canvas(Axes& a, double x0, double x1, double y0, double y1) {
    a.set_xlim(x0, x1);
    a.set_ylim(y0, y1);
    a.set_aspect_equal();
    a.axis_off();
}

// ---------------------------------------------------------------- 1. loops as squares

void fig_loops() {
    Figure fig(12, 3.7);
    Axes& a = fig.axes();
    canvas(a, -0.6, 23.2, -1.7, 5.4);
    for (int i = 0; i < 7; ++i) cell(a, i, 1.5, i < 3 ? PALE_ORANGE : PALE, i < 3 ? ORANGE : BLUE);
    a.text(3.5, 4.75, "one after the other: add", ha("center"), fontsize(12.5), bold());
    a.text(1.5, 2.75, "3 clicks", ha("center"), fontsize(11), color(ORANGE));
    a.text(5, 2.75, "4 users", ha("center"), fontsize(11), color(BLUE));
    a.text(3.5, -1.2, "3 + 4 = 7 steps", ha("center"), fontsize(12), bold());
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 4; ++c) cell(a, 10 + c, r + 0.4, PALE, BLUE);
        a.text(9.8, r + 0.9, f("click {}", 3 - r), ha("right"), va("center"), fontsize(10.5), color(ORANGE));
    }
    for (int c = 0; c < 4; ++c) a.text(10.5 + c, 3.65, f("user {}", c + 1), ha("center"), fontsize(9.5), color(BLUE));
    a.text(12, 4.75, "one inside the other: multiply", ha("center"), fontsize(12.5), bold());
    a.text(12, -1.2, "3 × 4 = 12 steps", ha("center"), fontsize(12), bold());
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 5; ++c) cell(a, 17.2 + c, 3 - r, c <= r ? PALE : "white", c <= r ? BLUE : EDGE_GREY);
    a.text(19.7, 4.75, "the inner loop grows: half", ha("center"), fontsize(12.5), bold());
    for (int r = 0; r < 4; ++r)
        a.text(17, 3.5 - r, f("{}", r + 1), ha("right"), va("center"), fontsize(10.5), color(BLUE));
    a.text(19.7, -1.2, "1 + 2 + 3 + 4 = 4 × 5 / 2 = 10 steps", ha("center"), fontsize(12), bold());
    save(fig, "loops");
}

// ---------------------------------------------------------------- 2. Big-O

void fig_big_o() {
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    std::vector<double> n, pairs, hash;
    for (double x = 0; x <= 200; x += 2) {
        n.push_back(x);
        pairs.push_back(compare_all(x));
        hash.push_back(hash_and_look_up(x));
    }
    a.axvspan(0, 100, fc("#eef4fd"), ec("none"), zorder(0));
    a.axvspan(100, 200, fc("#edf6ed"), ec("none"), zorder(0));
    a.plot(n, pairs, color(BLUE), lw(2.6));
    a.plot(n, hash, color(GREEN), lw(2.6));
    a.plot({100}, {10000}, "o", color("black"), ms(8), zorder(4));
    a.text(171, 33800, "A: n²", ha("right"), fontsize(12), color(BLUE), bold());
    a.text(186, 15600, "B: 100 n", ha("right"), va("top"), fontsize(12), color(GREEN), bold());
    a.text(50, 36500, "small n: the price\nof a step decides", ha("center"), va("top"), fontsize(11), color(BLUE));
    a.text(150, 5600, "large n: the\ngrowth decides", ha("center"), va("top"), fontsize(11), color(GREEN));
    a.set_xlim(0, 200);
    a.set_ylim(0, 40000);
    a.yformat([](double v) { return f("{:,.0f}", v); });
    a.set_xlabel("n: rows in each table");
    a.set_ylabel("cost (1 = one comparison)");
    a.set_title("Two plans for the same join");
    Axes& b = *ax[1];
    std::vector<double> m, work, limit;
    for (double x = 0; x <= 16; x += 0.25) {
        m.push_back(x);
        work.push_back(x * x + 7 * x + 15);
        limit.push_back(2 * x * x);
    }
    b.axvspan(9, 16, fc("#edf6ed"), ec("none"), zorder(0));
    b.plot(m, limit, color(RED), lw(2.6), ls("--"));
    b.plot(m, work, color(BLUE), lw(2.6));
    b.plot({9, 9}, {0, 2 * 81}, color(GREY), ls(":"), lw(1.6));
    b.text(13.6, 415, "2 · n²", ha("right"), fontsize(12), color(RED), bold());
    b.text(14.2, 262, "n² + 7n + 15", ha("center"), va("top"), fontsize(12), color(BLUE), bold());
    b.text(9.25, 22, "from n = 9 on, always below", fontsize(11), color(GREEN));
    b.set_xlim(0, 16);
    b.set_ylim(0, 520);
    b.set_xticks({0, 3, 6, 9, 12, 15});
    b.set_xlabel("n");
    b.set_ylabel("steps");
    b.set_title("What \"n² + 7n + 15 = O(n²)\" means");
    save(fig, "big_o");
}

// ---------------------------------------------------------------- 3. halving

void fig_halving() {
    const std::vector<int> sorted = {2, 3, 5, 8, 12, 17, 21, 23, 30, 34, 41, 47, 53, 60, 71};
    std::vector<Look> looks;
    const int at = first_at_least(sorted, 34, &looks);
    Figure fig(12, 3.9);
    Axes& a = fig.axes();
    canvas(a, -3.0, 24.6, -1.75, 6.5);
    a.text(7.5, 6.0, "find the first number that is at least 34", ha("center"), fontsize(12.5), bold());
    a.text(20.4, 6.0, "places where it can still be", ha("center"), fontsize(11), color(GREY));
    for (std::size_t k = 0; k < looks.size(); ++k) {
        const Look& l = looks[k];
        const double y = 4.5 - 1.35 * static_cast<double>(k);
        a.text(-0.35, y + 0.5, f("look {}", k + 1), ha("right"), va("center"), fontsize(11));
        for (int i = 0; i < 15; ++i) {
            const bool open = i >= l.from && i < l.to, middle = i == l.middle;
            cell(a, i, y,
                 middle ? PALE_ORANGE
                 : open ? PALE
                        : PALE_GREY,
                 middle ? ORANGE
                 : open ? BLUE
                        : EDGE_GREY,
                 open ? f("{}", sorted[static_cast<std::size_t>(i)]) : "");
        }
        a.text(15.4, y + 0.5,
               f("{} is {}", sorted[static_cast<std::size_t>(l.middle)], l.too_small ? "too small" : "large enough"),
               va("center"), fontsize(11), color(ORANGE));
        a.text(22.6, y + 0.5, f("{}", l.possible()), ha("center"), va("center"), fontsize(13), bold());
    }
    const double y = 4.5 - 1.35 * 4;
    a.text(-0.35, y + 0.5, "found", ha("right"), va("center"), fontsize(11));
    for (int i = 0; i < 15; ++i)
        cell(a, i, y, i == at ? PALE_GREEN : PALE_GREY, i == at ? GREEN : EDGE_GREY,
             i == at ? f("{}", sorted[static_cast<std::size_t>(i)]) : "");
    a.text(22.6, y + 0.5, "1", ha("center"), va("center"), fontsize(13), bold());
    save(fig, "halving");
}

// ---------------------------------------------------------------- 4. jumps on a hard disk

void fig_jumps() {
    const double jump_ms = 10, bytes_per_ms = 200e6 / 1000, page = 8192, per_page = 200;
    std::vector<double> size, scan, halves, tree;
    for (double e = 4; e <= 12.001; e += 0.01) {
        const double bytes = std::pow(10, e), pages = std::ceil(bytes / page), one = jump_ms + page / bytes_per_ms;
        size.push_back(bytes);
        scan.push_back(jump_ms + bytes / bytes_per_ms);
        halves.push_back(one * looks_needed(pages));
        tree.push_back(one * (1 + levels(pages, per_page)));
    }
    Figure fig(9.6, 4.9);
    Axes& a = fig.axes();
    a.plot(size, scan, color(ORANGE), lw(2.6));
    a.plot(size, halves, color(BLUE), lw(2.2));
    a.plot(size, tree, color(GREEN), lw(2.6));
    a.set_xscale("log");
    a.set_yscale("log");
    a.set_xlim(1e4, 1e12);
    a.set_ylim(6, 4e4);
    a.set_xticks({1e4, 1e6, 1e8, 1e10, 1e12}, {"10 KB", "1 MB", "100 MB", "10 GB", "1 TB"});
    a.set_yticks({10, 100, 1000, 10000}, {"10 ms", "0.1 s", "1 s", "10 s"});
    a.grid();
    a.text(1.05e9, 1.25e4, "read everything", ha("right"), fontsize(12), color(ORANGE), bold());
    a.text(9e11, 420, "halving: a jump for every look", ha("right"), fontsize(12), color(BLUE), bold());
    a.text(9e11, 25, "tree with 200 children per page", ha("right"), va("top"), fontsize(12), color(GREEN), bold());
    a.annotate("below about 4 MB, reading\neverything is the fastest", {4.5e5, 12.8}, {1.7e4, 330}, fontsize(10.5),
               color(GREY), ha("left"), va("bottom"));
    a.set_xlabel("size of the sorted file");
    a.set_ylabel("time to find one record");
    a.set_title("One record on a hard disk: a jump takes 10 ms", bold());
    save(fig, "jumps");
}

// ---------------------------------------------------------------- 5. an array that doubles

void fig_doubling() {
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    std::vector<i64> steps;
    append_all(34, twice, &steps);
    std::vector<double> n, cost, average;
    std::vector<std::string> cs;
    double total = 0;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        total += static_cast<double>(steps[i]);
        n.push_back(static_cast<double>(i + 1));
        cost.push_back(static_cast<double>(steps[i]));
        average.push_back(total / static_cast<double>(i + 1));
        cs.push_back(steps[i] > 1 ? ORANGE : BLUE);
    }
    Axes& a = *ax[0];
    a.bar(n, cost, 0.75, colors(cs));
    a.axhline(3, color(RED), ls("--"), lw(1.8));
    a.plot(n, average, "o-", color(GREEN), lw(1.8), ms(3.5), zorder(4));
    a.text(25, 4.2, "average so far:\nnever above 3", ha("center"), fontsize(10.5), color(GREEN), bold());
    a.text(31.4, 30.5, "33 steps: 32 copies\nand 1 new record", ha("right"), va("center"), fontsize(10.5),
           color(ORANGE));
    a.text(16, 18.2, "17 steps", ha("center"), fontsize(10.5), color(ORANGE));
    a.set_xlim(0, 35);
    a.set_ylim(0, 35);
    a.set_xticks({1, 5, 9, 17, 25, 33});
    a.set_xlabel("number of the append");
    a.set_ylabel("steps");
    a.set_title("Twice the size when full: rare tall bars");
    Axes& b = *ax[1];
    std::vector<double> m, fixed, twofold;
    for (i64 k = 0; k <= 20000; k += 50) {
        m.push_back(static_cast<double>(k));
        fixed.push_back(static_cast<double>(append_all(k, [](i64 room) { return room + 1000; }).copied));
        twofold.push_back(static_cast<double>(append_all(k, twice).copied));
    }
    b.plot(m, fixed, color(RED), lw(2.4));
    b.plot(m, twofold, color(GREEN), lw(2.4));
    b.text(13400, 112000, "1,000 places more\neach time", ha("right"), fontsize(11), color(RED), bold());
    b.text(19800, 41000, "twice the size each time", ha("right"), fontsize(11), color(GREEN), bold());
    b.set_xlim(0, 20000);
    b.set_ylim(0, 200000);
    b.set_xticks({0, 5000, 10000, 15000, 20000});
    b.xformat([](double v) { return f("{:,.0f}", v); });
    b.yformat([](double v) { return f("{:,.0f}", v); });
    b.set_xlabel("records appended");
    b.set_ylabel("copies so far");
    b.set_title("One rule makes a parabola, the other a line");
    save(fig, "doubling");
}

// ---------------------------------------------------------------- 6. cleaning a log

void fig_cleaning() {
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double live = 100;
    std::vector<double> t = {0}, mb = {live};
    for (double now = 0; now < 380;) {
        now += live;
        t.push_back(now);
        mb.push_back(2 * live);  // as much new data as there is living data
        t.push_back(now);
        mb.push_back(live);
    }
    a.fill_between(t, std::vector<double>(t.size(), live), mb, color(PALE_RED));
    a.rect(0, 0, 400, live, fc(PALE), ec("none"));
    a.plot(t, mb, color("black"), lw(2));
    a.text(200, 50, "living data: 100 MB", ha("center"), va("center"), fontsize(11), color(BLUE), bold());
    a.text(72, 118, "garbage", ha("center"), va("center"), fontsize(10.5), color(RED), bold());
    a.annotate("half is garbage:\ncopy the 100 MB that live", {200, 197}, {262, 236}, fontsize(10.5), ha("left"),
               va("center"), color(GREY));
    a.set_xlim(0, 400);
    a.set_ylim(0, 260);
    a.set_xticks({0, 100, 200, 300, 400});
    a.set_xlabel("new data written (MB)");
    a.set_ylabel("size of the files (MB)");
    a.set_title("Clean when half is garbage: 100 MB new, 100 MB copied");
    Axes& b = *ax[1];
    std::vector<double> d, writes, space;
    for (double x = 0.08; x <= 0.921; x += 0.01) {
        d.push_back(x);
        writes.push_back(1 / x);
        space.push_back(1 / (1 - x));
    }
    b.plot(d, writes, color(ORANGE), lw(2.6));
    b.plot(d, space, color(BLUE), lw(2.6));
    b.plot({0.5}, {2}, "o", color("black"), ms(8), zorder(4));
    b.text(0.5, 2.5, "2 and 2", ha("center"), fontsize(11));
    b.text(0.155, 8.3, "bytes written\nper new byte: 1 / d", fontsize(11), color(ORANGE), bold());
    b.text(0.845, 8.3, "size of the files compared\nwith living data: 1 / (1 − d)", ha("right"), fontsize(11),
           color(BLUE), bold());
    b.set_xlim(0, 1);
    b.set_ylim(0, 11);
    b.xformat([](double v) { return f("{:.0%}", v); });
    b.set_xlabel("d: share of garbage that starts a cleaning");
    b.set_title("You pay with writes or with space");
    save(fig, "cleaning");
}

// ---------------------------------------------------------------- 7. merge sort

void fig_merge_sort() {
    const auto s = merge_sort(std::vector<int>{6, 3, 8, 1, 7, 2, 5, 4});
    Figure fig(11.5, 4.4);
    Axes& a = fig.axes();
    canvas(a, -1.0, 23, -0.3, 8.6);
    for (std::size_t r = 0; r < s.rounds.size(); ++r) {
        const double y = 7.2 - 2.3 * static_cast<double>(r);
        const double wide = std::pow(2, static_cast<double>(r));
        for (std::size_t k = 0; k < s.rounds[r].size(); ++k) {
            const double block = 14.0 / static_cast<double>(s.rounds[r].size());  // room for one list in this row
            const double x0 = block * (static_cast<double>(k) + 0.5) - wide / 2;
            for (std::size_t i = 0; i < s.rounds[r][k].size(); ++i)
                cell(a, x0 + static_cast<double>(i), y, r + 1 == s.rounds.size() ? PALE_GREEN : PALE,
                     r + 1 == s.rounds.size() ? GREEN : BLUE, f("{}", s.rounds[r][k][i]), 12);
            if (r + 1 < s.rounds.size()) {
                const double next = 2 * block * (std::floor(static_cast<double>(k) / 2) + 0.5);
                a.arrow({x0 + wide / 2, y - 0.08}, {next + (k % 2 ? 0.35 : -0.35), y - 1.2}, color(GREY), lw(1.4),
                        shrink(0));
            }
        }
        if (r > 0) a.text(15.2, y + 0.5, f("{} comparisons", s.comparisons[r - 1]), va("center"), fontsize(12), bold());
        if (r == 0) a.text(15.2, y + 0.5, "8 lists with one number each", va("center"), fontsize(11), color(GREY));
    }
    a.text(20.3, 2.75, f("together {},\nnever more than\n3 rounds × 8 = 24", s.total), va("center"), fontsize(11),
           color(GREY));
    save(fig, "merge_sort");
}

// ---------------------------------------------------------------- 8. heaps

void fig_heap() {
    Figure fig(12, 4.7);
    auto ax = fig.subplots(1, 2, {{1.15, 1}, {}});
    Axes& a = *ax[0];
    a.set_xlim(-0.6, 13.4);
    a.set_ylim(-1.9, 7.3);
    a.axis_off();
    const Runs<int> lists = {{3, 9, 14}, {1, 8, 20}, {5, 6, 12}, {2, 11, 13}};
    Heap<std::pair<int, std::size_t>> heads;
    for (std::size_t r = 0; r < lists.size(); ++r) heads.push({lists[r][0], r});
    for (std::size_t r = 0; r < lists.size(); ++r) {
        const double y = 5 - 1.45 * static_cast<double>(r);
        a.text(-0.45, y + 0.5, f("list {}", r + 1), va("center"), fontsize(10.5));
        for (std::size_t i = 0; i < 3; ++i)
            cell(a, 1.5 + static_cast<double>(i), y, i == 0 ? PALE_ORANGE : PALE, i == 0 ? ORANGE : BLUE,
                 f("{}", lists[r][i]));
    }
    a.text(3, 6.75, "4 sorted lists", ha("center"), fontsize(12), bold());
    a.text(9.6, 6.75, "a heap of their first entries", ha("center"), fontsize(12), bold());
    const std::vector<Point> at = {{9.6, 5.0}, {8.0, 3.2}, {11.2, 3.2}, {7.0, 1.4}};
    for (std::size_t i = 1; i < 4; ++i)
        a.plot({at[i].first, at[(i - 1) / 2].first}, {at[i].second, at[(i - 1) / 2].second}, color(GREY), lw(1.6),
               zorder(1));
    for (std::size_t i = 0; i < 4; ++i) {
        a.circle(at[i].first, at[i].second, 0.62, fc(i ? PALE_ORANGE : PALE_GREEN), ec(i ? ORANGE : GREEN), lw(1.8),
                 zorder(2));
        a.text(at[i].first, at[i].second, f("{}", heads.entries()[i].first), ha("center"), va("center"), fontsize(12),
               bold(), zorder(3));
    }
    a.text(10.5, 5.0, "smallest on top:\ntake it", va("center"), fontsize(10.5), color(GREEN), bold());
    a.text(8.0, 1.15, "then put in the next entry\nof the same list (8):\nit sinks at most 2 levels", va("center"),
           fontsize(10.5), color(GREY));
    a.text(6.4, -1.35, "result:  1, then 2, 3, 5, 6, 8, ...", ha("center"), va("center"), fontsize(12), color(GREEN),
           bold());
    Axes& b = *ax[1];
    Random rng(1);
    std::vector<double> ns, all, best;
    for (const int n : {100, 300, 1000, 3000, 10000, 30000, 100000, 300000, 1000000}) {
        std::vector<double> scores(static_cast<std::size_t>(n));
        for (double& x : scores) x = rng.random();
        ns.push_back(n);
        all.push_back(static_cast<double>(merge_sort(scores, false).total) / n);
        best.push_back(static_cast<double>(best_k(scores, 10).comparisons) / n);
    }
    b.plot(ns, all, "o-", color(RED), lw(2.4), ms(5));
    b.plot(ns, best, "o-", color(GREEN), lw(2.4), ms(5));
    b.set_xscale("log");
    b.set_xlim(80, 1.4e6);
    b.set_ylim(0, 21);
    b.set_yticks({0, 5, 10, 15, 20});
    b.set_xticks({100, 1000, 10000, 100000, 1000000}, {"100", "1,000", "10,000", "100,000", "1 million"});
    b.grid(true, "y");
    b.text(1.5e4, 14.2, "sort everything", ha("right"), fontsize(11.5), color(RED), bold());
    b.text(1e6, 2.0, "only the best 10, with a heap", ha("right"), fontsize(11.5), color(GREEN), bold());
    b.set_xlabel("number of scores");
    b.set_ylabel("comparisons per score");
    b.set_title("The best 10 need about one look at each score");
    save(fig, "heap");
}

// ---------------------------------------------------------------- 9. remembering the old tokens

void fig_cache() {
    const int n = 8;
    Figure fig(11.5, 4.5);
    Axes& a = fig.axes();
    canvas(a, -3.4, 22.6, -1.6, 9.9);
    for (int side = 0; side < 2; ++side) {
        const double x0 = side * 12.6;
        int work = 0;
        for (int t = 1; t <= n; ++t)
            for (int k = 1; k <= t; ++k) {
                const bool now = side == 0 || k == t;
                work += now;
                cell(a, x0 + k - 1, n - t,
                     k == t ? PALE
                     : now  ? PALE_ORANGE
                            : PALE_GREY,
                     k == t ? BLUE
                     : now  ? ORANGE
                            : EDGE_GREY);
            }
        a.text(x0 + 4, 9.1, side ? "with a cache" : "without a cache", ha("center"), fontsize(13), bold());
        a.text(x0 + 4, -1.1, f("{} tokens go through the model", work), ha("center"), va("center"), fontsize(12),
               bold(), color(side ? BLUE : ORANGE));
    }
    for (const int t : {1, 2, 8})
        a.text(-0.3, n - t + 0.5, f("token {}", t), ha("right"), va("center"), fontsize(10.5));
    a.text(5.1, 6.6, "computed again\nand again", va("center"), fontsize(11), color(ORANGE), bold());
    a.text(17.7, 6.6, "remembered: their keys\nand values never change", va("center"), fontsize(11), color(GREY),
           bold());
    save(fig, "cache");
}

// ---------------------------------------------------------------- 10. edit distance

void fig_edit_distance() {
    const std::string from = "sytem", to = "system";
    const auto d = edit_table(from, to);
    const auto path = edit_path(d, from, to);
    Figure fig(11, 4.6);
    Axes& a = fig.axes();
    canvas(a, -2.4, 17.6, -0.4, 8.0);
    const auto y_of = [&](int i) { return 5.0 - i; };
    for (int i = 0; i <= static_cast<int>(from.size()); ++i)
        for (int j = 0; j <= static_cast<int>(to.size()); ++j) {
            const bool on_path = std::find(path.begin(), path.end(), std::pair{i, j}) != path.end();
            cell(a, j, y_of(i), on_path ? PALE_GREEN : "white", on_path ? GREEN : EDGE_GREY,
                 f("{}", d[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]), 13);
        }
    for (std::size_t j = 0; j < to.size(); ++j)
        a.text(1.5 + static_cast<double>(j), 6.35, std::string(1, to[j]), ha("center"), fontsize(14), bold(),
               color(BLUE));
    for (std::size_t i = 0; i < from.size(); ++i)
        a.text(-0.35, y_of(static_cast<int>(i) + 1) + 0.5, std::string(1, from[i]), ha("right"), va("center"),
               fontsize(14), bold(), color(ORANGE));
    a.text(4, 7.35, "to: system", ha("center"), fontsize(12), color(BLUE));
    a.text(-1.55, 2.5, "from: sytem", ha("center"), va("center"), rotation(90), fontsize(12), color(ORANGE));
    a.text(9.2, 6.75, "each cell takes the cheapest of three ways:", fontsize(12), bold());
    cell(a, 10.2, 3.4, "white", EDGE_GREY);
    cell(a, 12.2, 3.4, "white", EDGE_GREY);
    cell(a, 10.2, 1.4, "white", EDGE_GREY);
    cell(a, 12.2, 1.4, PALE, BLUE);
    a.arrow({11.2, 3.4}, {12.15, 2.45}, color(GREEN), lw(2.2), shrink(0));
    a.arrow({12.7, 3.35}, {12.7, 2.45}, color(ORANGE), lw(2.2), shrink(0));
    a.arrow({11.25, 1.9}, {12.15, 1.9}, color(BLUE), lw(2.2), shrink(0));
    a.text(9.2, 4.95, "diagonal: keep the letter (+0)\nor replace it (+1)", fontsize(11), color(GREEN));
    a.text(13.6, 3.9, "from above: delete\na letter (+1)", va("center"), fontsize(11), color(ORANGE));
    a.text(9.2, 0.75, "from the left: insert a letter (+1)", va("center"), fontsize(11), color(BLUE));
    save(fig, "edit_distance");
}

// ---------------------------------------------------------------- 11. the swap argument

void fig_swap() {
    const Post A{"A", 6, 10}, B{"B", 4, 2};
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    const auto draw = [&](Axes& a, const Post& first, const Post& second) {
        // Lower band: the post that goes first. Upper band: the one that has to wait for it.
        const bool a_first = first.name == "A";
        const std::string c1 = a_first ? PALE_ORANGE : PALE, e1 = a_first ? ORANGE : BLUE,
                          c2 = a_first ? PALE : PALE_ORANGE, e2 = a_first ? BLUE : ORANGE;
        a.rect(0, 0, first.minutes, first.views, fc(c1), ec(e1), lw(1.8));
        a.rect(first.minutes, first.views, second.minutes, second.views, fc(c2), ec(e2), lw(1.8));
        a.rect(0, first.views, first.minutes, second.views, fc(PALE_RED), ec(RED), lw(1.8));
        const auto put = [&](double x, double y, const std::string& s, const std::string& c, const char* h = "center") {
            a.text(x, y, s, ha(h), va("center"), fontsize(11), color(c), bold());
        };
        if (a_first) {
            put(5, 3, "A: 6 · 10 = 60", ORANGE);
            put(5, 8, "B waits for A: 4 · 10 = 40", RED);
            put(12.2, 8, "B: 4 · 2 = 8", BLUE, "left");
        } else {
            put(2.2, 2, "B: 4 · 2 = 8", BLUE, "left");
            put(7, 7, "A: 6 · 10 = 60", ORANGE);
            put(2.3, 10.75, "A waits for B: 6 · 2 = 12", RED, "left");
            a.arrow({2.2, 10.6}, {1.05, 9.3}, color(RED), lw(1.5), shrink(0));
        }
        a.set_xlim(0, 16.4);
        a.set_ylim(0, 11.8);
        a.set_xticks({0, 2, 10, 12});
        a.set_yticks({0, first.views, 10});
        a.set_xlabel("minutes");
        a.set_title(f("{} first: {:g} people see a bad post", first.name, people_reached({first, second})));
    };
    draw(*ax[0], A, B);
    draw(*ax[1], B, A);
    ax[0]->set_ylabel("people per minute who see a bad post");
    save(fig, "swap");
}

// ---------------------------------------------------------------- 12. where greedy fails

void fig_greedy_fails() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {{1.15, 1}, {}});
    Axes& a = *ax[0];
    a.set_xlim(-0.4, 14.6);
    a.set_ylim(-1.7, 6.6);
    a.axis_off();
    const double minutes[2][2] = {{1, 2}, {2, 10}};  // rider, driver
    for (int side = 0; side < 2; ++side) {
        const double x0 = side * 7.8;
        double sum = 0;
        for (int r = 0; r < 2; ++r)
            for (int d = 0; d < 2; ++d) {
                const bool chosen = side == 0 ? r == d : r != d;
                const double y0 = 3.9 - 2.8 * r, y1 = 3.9 - 2.8 * d;
                sum += chosen ? minutes[r][d] : 0;
                a.plot({x0 + 1.0, x0 + 5.0}, {y0, y1}, color(chosen ? (side ? GREEN : RED) : "#cfcfcf"),
                       lw(chosen ? 3 : 1.4), zorder(1));
                const double at = r == d ? 0.5 : 0.27;
                a.text(x0 + 1.0 + 4 * at, y0 + (y1 - y0) * at, f("{:g}", minutes[r][d]), ha("center"), va("center"),
                       fontsize(11), bold(), color(chosen ? (side ? GREEN : RED) : GREY), bbox("white", "none", 0.2),
                       zorder(3));
            }
        for (int k = 0; k < 2; ++k) {
            a.box(x0 + 0.75, 3.9 - 2.8 * k, 1.5, 0.95, f("rider {}", k + 1), fc(PALE_ORANGE), ec(ORANGE),
                  fontsize(10.5), zorder(4));
            a.box(x0 + 5.35, 3.9 - 2.8 * k, 1.6, 0.95, f("driver {}", k + 1), fc(PALE), ec(BLUE), fontsize(10.5),
                  zorder(4));
        }
        a.text(x0 + 3.0, 5.75, side ? "best pairs" : "each rider takes the nearest", ha("center"), fontsize(12),
               bold());
        a.text(x0 + 3.0, -0.8, f("{:g} minutes together", sum), ha("center"), va("center"), fontsize(12), bold(),
               color(side ? GREEN : RED));
    }
    Axes& b = *ax[1];
    b.set_xlim(-0.3, 12.6);
    b.set_ylim(-2.9, 12.6);
    b.axis_off();
    const auto boxes = [&](double x0, const std::vector<int>& sizes, const std::string& name, const std::string& c) {
        const auto packed = first_fit(sizes, 10);
        for (std::size_t k = 0; k < packed.size(); ++k) {
            const double x = x0 + 1.9 * static_cast<double>(k);
            double y = 0;
            for (const int s : packed[k]) {
                b.rect(x, y, 1.5, s, fc(PALE), ec(BLUE), lw(1.4));
                b.text(x + 0.75, y + s / 2.0, f("{}", s), ha("center"), va("center"), fontsize(12));
                y += s;
            }
            b.rect(x, 0, 1.5, 10, fc("none"), ec("black"), lw(2));
        }
        const double mid = x0 + 0.95 * static_cast<double>(packed.size()) - 0.2;
        b.text(mid, 11.1, name, ha("center"), fontsize(12), bold());
        b.text(mid, -1.5, f("{} boxes", packed.size()), ha("center"), va("center"), fontsize(12), bold(), color(c));
    };
    boxes(0.2, {4, 5, 5, 6}, "in the order 4, 5, 5, 6", RED);
    boxes(8.4, {6, 5, 5, 4}, "largest first", GREEN);
    save(fig, "greedy_fails");
}

// ---------------------------------------------------------------- 13. many workers

void fig_speed_up() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> workers = {1, 2, 4, 8, 16, 64, 1000};
    std::vector<double> at, alone, rest;
    std::vector<std::string> names;
    for (std::size_t i = 0; i < workers.size(); ++i) {
        at.push_back(static_cast<double>(i));
        alone.push_back(5);
        rest.push_back(95 / workers[i]);
        names.push_back(f("{:,.0f}", workers[i]));
    }
    a.bar(at, alone, 0.7, color(RED), label("5 minutes: one worker, the others wait"));
    a.bar(at, rest, 0.7, base(alone), color(BLUE), label("95 minutes, divided"));
    for (std::size_t i = 0; i < workers.size(); ++i)
        a.text(at[i], 5 + rest[i] + 1.8, f("{:g}", round_to(5 + rest[i], 1)), ha("center"), fontsize(10.5));
    a.set_xticks(at, names);
    a.set_ylim(0, 112);
    a.set_xlabel("workers");
    a.set_ylabel("minutes");
    a.set_title("The red part never shrinks");
    a.legend(loc("upper right"));
    Axes& b = *ax[1];
    std::vector<double> n, ideal, amdahl, talk;
    for (double e = 0; e <= 10.001; e += 0.05) {
        const double w = std::pow(2, e);
        n.push_back(w);
        ideal.push_back(w);
        amdahl.push_back(speed_up(w, 0.05));
        talk.push_back(speed_up_with_talk(w, 0.05, 0.001));
    }
    b.axhline(20, color(RED), ls("--"), lw(1.6));
    b.plot(n, ideal, color(GREY), lw(1.6), ls(":"));
    b.plot(n, amdahl, color(BLUE), lw(2.6));
    b.plot(n, talk, color(ORANGE), lw(2.6));
    const double top = std::sqrt(0.95 / 0.001);
    b.plot({top}, {speed_up_with_talk(top, 0.05, 0.001)}, "o", color(ORANGE), ms(8), zorder(4));
    b.set_xscale("log", 2);
    b.set_xlim(1, 1024);
    b.set_ylim(0, 24);
    b.set_xticks({1, 4, 16, 64, 256, 1024}, {"1", "4", "16", "64", "256", "1,024"});
    b.text(1.2, 20.5, "limit: 1 / 5% = 20 times", fontsize(11), color(RED), bold());
    b.text(12.6, 15.6, "if everything\ncould be divided", ha("right"), va("center"), fontsize(10.5), color(GREY));
    b.text(960, 16.0, "5% alone", ha("right"), fontsize(11.5), color(BLUE), bold());
    b.text(1000, 10.4, "5% alone, and 0.1% to talk\nto each other worker: best at 31", ha("right"), va("center"),
           fontsize(11), color(ORANGE), bold());
    b.set_xlabel("workers");
    b.set_ylabel("times faster than one worker");
    b.set_title("More workers help less and less, then they hurt");
    save(fig, "speed_up");
}

// ---------------------------------------------------------------- 14. two limits

void fig_two_limits() {
    const double read_ms = 14e9 / 2e12 * 1000,
                 per_token_ms = 14e9 / 312e12 * 1000;  // 7 billion weights, 2 bytes each, on an A100
    std::vector<double> b, arithmetic, step;
    for (double t = 0; t <= 400; t += 2) {
        b.push_back(t);
        arithmetic.push_back(per_token_ms * t);
        step.push_back(std::max(read_ms, per_token_ms * t));
    }
    const double meet = read_ms / per_token_ms;
    Figure fig(9.4, 4.5);
    Axes& a = fig.axes();
    a.axvspan(0, meet, fc("#edf6ed"), ec("none"), zorder(0));
    a.plot({0, 400}, {read_ms, read_ms}, color(BLUE), ls("--"), lw(1.8));
    a.plot(b, arithmetic, color(ORANGE), ls("--"), lw(1.8));
    a.plot(b, step, color("black"), lw(3));
    a.plot({meet}, {read_ms}, "o", color("black"), ms(8), zorder(4));
    a.text(396, read_ms - 0.35, f("reading 14 GB of weights: {:g} ms", read_ms), ha("right"), va("top"), fontsize(11),
           color(BLUE), bold());
    a.text(268, 13.2, "arithmetic: 0.045 ms per token", ha("right"), fontsize(11), color(ORANGE), bold());
    a.text(78, 9.3, "more tokens,\nsame time", ha("center"), va("center"), fontsize(11), color(GREEN), bold());
    a.text(meet + 4, 5.4, f("{:.0f} tokens", meet), va("center"), fontsize(11), bold());
    a.set_xlim(0, 400);
    a.set_ylim(0, 18.5);
    a.set_xticks({0, 100, 200, 300, 400});
    a.set_yticks({0, 5, 10, 15});
    a.set_xlabel("tokens in one step (one for each user)");
    a.set_ylabel("time of the step (ms)");
    a.set_title("The slower of two limits decides", bold());
    save(fig, "two_limits");
}

}  // namespace

int main() {
    fig_loops();
    fig_big_o();
    fig_halving();
    fig_jumps();
    fig_doubling();
    fig_cleaning();
    fig_merge_sort();
    fig_heap();
    fig_cache();
    fig_edit_distance();
    fig_swap();
    fig_greedy_fails();
    fig_speed_up();
    fig_two_limits();
    print("14 figures saved to complexity/images/");
}
