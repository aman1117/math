/// Draw the pictures used in counting/README.md (saved to counting/images/). What can be listed is
/// listed here with the functions of ways.hpp, so the pictures show real lists, not sketches.
///
///     ./run counting/make_figures
#include <cmath>
#include <numbers>

#include "common/plot.hpp"
#include "counting/ways.hpp"

using namespace lab;
using namespace lab::plot;
using namespace counting;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7d4d4",
                  LIGHT = "#f4f4f4", EDGE = "#bbbbbb";

void save(Figure& fig, const std::string& name) { fig.save("counting/images/" + name + ".svg"); }

/// Axes used as a drawing board: no scales, one unit is equally long in both directions.
void board(Axes& ax, double x0, double x1, double y0, double y1, bool equal = true) {
    ax.set_xlim(x0, x1);
    ax.set_ylim(y0, y1);
    ax.axis_off();
    if (equal) ax.set_aspect_equal();
}

/// The angle of the i-th of n points on a circle.
double turn(int i, int n) { return 2 * std::numbers::pi * i / n; }

std::string letters(const Way& way) {
    std::string s;
    for (const int thing : way) s += static_cast<char>('A' + thing);
    return s;
}

// ---------------------------------------------------------------- 1. multiply along a tree, add trees

void fig_choices_tree() {
    const std::vector<std::vector<std::string>> levels = {{"A", "B"}, {"200", "404", "500"}, {"eu", "us"}};
    const std::vector<std::string> colours = {BLUE, ORANGE, GREEN};
    const std::vector<double> at = {0, 2.3, 4.6, 6.9};
    Figure fig(10.5, 5.6);
    Axes& ax = fig.axes();
    board(ax, -0.9, 11.2, -0.9, 18.6, false);
    const double w = 1.05, h = 0.84;
    int leaves = 0;
    // Returns the height of the node, so that a parent sits in the middle of its children.
    const std::function<double(std::size_t, double)> grow = [&](std::size_t level, double x) -> double {
        if (level == levels.size()) return 16.4 - leaves++;
        double lo = 0, hi = 0;
        std::vector<double> ys;
        for (std::size_t i = 0; i < levels[level].size(); ++i) {
            const double y = grow(level + 1, at[level + 1]);
            ys.push_back(y);
            if (i == 0) hi = y;
            lo = y;
        }
        const double y = (lo + hi) / 2;
        for (std::size_t i = 0; i < ys.size(); ++i) {
            ax.plot({x + (level ? w / 2 : 0.12), at[level + 1] - w / 2}, {y, ys[i]}, color(colours[level]), lw(1.3),
                    zorder(1));
            ax.box(at[level + 1], ys[i], w, h, levels[level][i], ec(colours[level]), fc("white"), lw(1.3),
                   fontsize(10));
        }
        return y;
    };
    const double root = grow(0, 0);
    ax.plot({0}, {root}, "o", color("black"), ms(8), zorder(3));
    ax.text(at[1], 17.7, "service:\n2 options", ha("center"), va("center"), fontsize(10.5), color(BLUE), bold());
    ax.text(at[2], 17.7, "status code:\n3 options", ha("center"), va("center"), fontsize(10.5), color(ORANGE), bold());
    ax.text(at[3], 17.7, "region:\n2 options", ha("center"), va("center"), fontsize(10.5), color(GREEN), bold());
    ax.text(-0.25, root + 1.2, "metric 1", ha("center"), fontsize(10.5), bold());
    ax.text(7.75, root, f("2 · 3 · 2 = {} ends", leaves), va("center"), fontsize(13), bold());
    // The second metric: a tree of its own.
    const double middle = 1.5;
    for (int d = 0; d < 4; ++d) {
        const double y = 3.0 - d;
        ax.plot({0.12, at[1] - w / 2}, {middle, y}, color(GREY), lw(1.3), zorder(1));
        ax.box(at[1], y, w, h, f("disk {}", d + 1), ec(GREY), fc("white"), lw(1.3), fontsize(10));
    }
    ax.plot({0}, {middle}, "o", color("black"), ms(8), zorder(3));
    ax.text(-0.25, middle + 1.2, "metric 2", ha("center"), fontsize(10.5), bold());
    ax.text(3.1, middle, "4 ends", va("center"), fontsize(13), bold());
    ax.text(7.75, middle, f("together {} + 4 = {} series", leaves, leaves + 4), va("center"), fontsize(13), bold(),
            color(RED));
    ax.plot({-0.8, 11.1}, {4.25, 4.25}, color(EDGE), ls("--"), lw(1.1));
    save(fig, "choices_tree");
}

// ---------------------------------------------------------------- 2. the six orders of two requests

void fig_interleavings() {
    std::vector<Way> orders = mixed_orders({2, 2});
    std::stable_sort(orders.begin(), orders.end(),
                     [](const Way& a, const Way& b) { return counter_after(a) > counter_after(b); });
    Figure fig(10.5, 4.4);
    Axes& ax = fig.axes();
    board(ax, 0, 12.6, 0.2, 7.3, false);
    ax.arrow({0.75, 6.95}, {8.1, 6.95}, color(GREY), lw(1.4), shrink(0));
    ax.text(8.25, 6.95, "time", va("center"), fontsize(10.5), color(GREY));
    for (std::size_t r = 0; r < orders.size(); ++r) {
        const double y = 6 - static_cast<double>(r);
        ax.text(0.45, y, f("{}", r + 1), ha("center"), va("center"), fontsize(11), color(GREY));
        int counter = 0, has_read[2] = {-1, -1};
        for (std::size_t s = 0; s < 4; ++s) {
            const int who = orders[r][s];
            const bool reads = has_read[who] < 0;
            if (reads)
                has_read[who] = counter;
            else
                counter = has_read[who] + 1;
            ax.box(1.65 + 1.85 * static_cast<double>(s), y, 1.7, 0.74,
                   f("{} {} {}", who ? "B" : "A", reads ? "reads" : "writes", counter), fc(who ? PALE_ORANGE : PALE),
                   ec(who ? ORANGE : BLUE), fontsize(10.5));
        }
        const bool right = counter == 2;
        ax.text(8.4, y, right ? "counter = 2, right" : "counter = 1, one update is lost", va("center"), fontsize(11),
                bold(), color(right ? GREEN : RED));
    }
    ax.set_title("Two requests add 1 to the same counter: 6 possible orders, 4 of them wrong", bold());
    save(fig, "interleavings");
}

// ---------------------------------------------------------------- 3. pick two of three letters, four ways to count

void fig_four_ways() {
    Figure fig(8.2, 6.4);
    Axes& ax = fig.axes();
    board(ax, -3.4, 8.3, -0.8, 8.9);
    for (const bool order : {true, false})
        for (const bool repeat : {true, false}) {
            const std::vector<Way> ways = picks(3, 2, order, repeat);
            const double x0 = repeat ? 0 : 5.0, y0 = order ? 4.5 : 0;
            for (int first = 0; first < 3; ++first)
                for (int second = 0; second < 3; ++second) {
                    const Way cell = {first, second};
                    const bool counts = std::find(ways.begin(), ways.end(), cell) != ways.end();
                    const double x = x0 + second, y = y0 + 2 - first;
                    ax.rect(x, y, 1, 1, fc(counts ? PALE : "white"), ec(counts ? BLUE : EDGE), lw(counts ? 1.6 : 0.8),
                            zorder(counts ? 2 : 1));
                    ax.text(x + 0.5, y + 0.5, letters(cell), ha("center"), va("center"), fontsize(12.5),
                            color(counts ? "black" : "#b5b5b5"));
                }
            const std::string formula = order ? (repeat ? "3 · 3" : "3 · 2") : (repeat ? "4 choose 2" : "3 choose 2");
            ax.text(x0 + 1.5, y0 - 0.45, f("{} = {}", formula, ways.size()), ha("center"), va("center"), fontsize(13),
                    bold(), color(BLUE));
        }
    ax.text(1.5, 8.25, "the same letter\nmay come twice", ha("center"), va("center"), fontsize(11.5), bold());
    ax.text(6.5, 8.25, "every letter\nonly once", ha("center"), va("center"), fontsize(11.5), bold());
    ax.text(-0.35, 6.0, "order matters:\nAB and BA are\ntwo ways", ha("right"), va("center"), fontsize(11.5), bold());
    ax.text(-0.35, 1.5, "order makes\nno difference:\nAB and BA are\none way", ha("right"), va("center"),
            fontsize(11.5), bold());
    save(fig, "four_ways");
}

// ---------------------------------------------------------------- 4. a full mesh, its table, its growth

void fig_links() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 3);
    const int n = 5;
    // The mesh.
    Axes& a = *ax[0];
    board(a, -1.35, 1.35, -1.3, 1.35);
    std::vector<Point> at;
    for (int i = 0; i < n; ++i) at.push_back({std::sin(turn(i, n)), std::cos(turn(i, n))});
    int links = 0;
    for (const Way& pair : picks(n, 2, false, false)) {
        const Point p = at[static_cast<std::size_t>(pair[0])], q = at[static_cast<std::size_t>(pair[1])];
        a.plot({p.first, q.first}, {p.second, q.second}, color(BLUE), lw(1.6), zorder(1));
        ++links;
    }
    for (int i = 0; i < n; ++i) {
        a.circle(at[static_cast<std::size_t>(i)].first, at[static_cast<std::size_t>(i)].second, 0.17, fc("white"),
                 ec("black"), lw(1.5), zorder(2));
        a.text(at[static_cast<std::size_t>(i)].first, at[static_cast<std::size_t>(i)].second, f("{}", i + 1),
               ha("center"), va("center"), fontsize(12), bold());
    }
    a.set_title(f("{} servers, each linked to 4 others: {} links", n, links), fontsize(11.5));
    // The table.
    Axes& b = *ax[1];
    board(b, -1.0, 5.2, -1.15, 6.0);
    for (int r = 0; r < n; ++r)
        for (int c = 0; c < n; ++c) {
            b.rect(c, 4 - r, 1, 1,
                   fc(r == c  ? "#dddddd"
                      : c > r ? PALE
                              : "white"),
                   ec(r == c  ? EDGE
                      : c > r ? BLUE
                              : EDGE),
                   lw(1), zorder(c > r ? 2 : 1));
            if (r != c)
                b.text(c + 0.5, 4.5 - r, f("{}–{}", r + 1, c + 1), ha("center"), va("center"), fontsize(10),
                       color(c > r ? "black" : "#999999"));
        }
    for (int i = 0; i < n; ++i) {
        b.text(i + 0.5, 5.25, f("{}", i + 1), ha("center"), va("center"), fontsize(10.5), bold());
        b.text(-0.3, 4.5 - i, f("{}", i + 1), ha("center"), va("center"), fontsize(10.5), bold());
    }
    b.text(2.5, -0.35, "blue: every link once, 5 · 4 / 2 = 10", ha("center"), va("center"), fontsize(10.5), color(BLUE),
           bold());
    b.text(2.5, -0.85, "white: the same 10 links again", ha("center"), va("center"), fontsize(10.5), color(GREY));
    b.set_title("The same links in a table", fontsize(11.5));
    // The growth.
    Axes& c = *ax[2];
    std::vector<double> servers, threads;
    for (int k = 0; k <= 220; k += 2) {
        servers.push_back(k);
        threads.push_back(std::max(0, k * (k - 1)));
    }
    c.plot(servers, threads, color(BLUE), lw(2.4));
    for (const int k : {100, 200}) {
        const double t = k * (k - 1);
        c.plot({0, static_cast<double>(k)}, {t, t}, color(GREY), ls("--"), lw(1.1));
        c.plot({static_cast<double>(k), static_cast<double>(k)}, {0, t}, color(GREY), ls("--"), lw(1.1));
        c.plot({static_cast<double>(k)}, {t}, "o", color(ORANGE), ms(9), zorder(3));
        c.text(k - 6, t + 1300, f("{:,}", k * (k - 1)), ha("right"), fontsize(11), bold());
    }
    c.set_xlim(0, 220);
    c.set_ylim(0, 48000);
    c.set_xticks({0, 50, 100, 150, 200});
    c.yformat([](double v) { return f("{:,.0f}", v); });
    c.set_xlabel("servers n");
    c.set_ylabel("threads in the whole fleet, n(n − 1)");
    c.set_title("2 times the servers, 4 times the threads", fontsize(11.5));
    save(fig, "links");
}

// ---------------------------------------------------------------- 5. count one picture in two ways

void fig_two_ways() {
    // Three customers in a shop: from which minute to which minute was each one inside?
    const std::vector<std::pair<int, int>> stay = {{0, 4}, {1, 3}, {2, 6}};
    Figure fig(9.6, 3.9);
    Axes& ax = fig.axes();
    board(ax, -2.6, 9.6, -1.55, 4.1);
    int total = 0;
    std::vector<int> inside(6, 0);
    for (std::size_t c = 0; c < stay.size(); ++c) {
        const double y = 2 - static_cast<double>(c);
        for (int m = 0; m < 6; ++m) {
            const bool here = m >= stay[c].first && m < stay[c].second;
            ax.rect(m, y, 1, 1, fc(here ? PALE : "white"), ec(here ? BLUE : "#dddddd"), lw(here ? 1.4 : 0.7),
                    zorder(here ? 2 : 1));
            inside[static_cast<std::size_t>(m)] += here;
        }
        ax.text(-0.25, y + 0.5, f("customer {}", c + 1), ha("right"), va("center"), fontsize(11));
        ax.text(6.35, y + 0.5, f("{} minutes", stay[c].second - stay[c].first), va("center"), fontsize(11.5),
                color(ORANGE), bold());
        total += stay[c].second - stay[c].first;
    }
    int columns = 0;
    for (int m = 0; m < 6; ++m) {
        ax.text(m + 0.5, 3.3, f("minute {}", m + 1), ha("center"), va("center"), fontsize(9.5), color(GREY));
        ax.text(m + 0.5, -0.4, f("{}", inside[static_cast<std::size_t>(m)]), ha("center"), va("center"), fontsize(12),
                color(GREEN), bold());
        columns += inside[static_cast<std::size_t>(m)];
    }
    ax.text(-0.25, -0.4, "people inside", ha("right"), va("center"), fontsize(11), color(GREEN), bold());
    ax.text(3, -1.15, f("columns: 1 + 2 + 3 + 2 + 1 + 1 = {}", columns), ha("center"), va("center"), fontsize(12),
            color(GREEN), bold());
    ax.text(6.35, -0.4, f("rows: 4 + 2 + 4 = {}", total), va("center"), fontsize(12), color(ORANGE), bold());
    save(fig, "two_ways");
}

// ---------------------------------------------------------------- 6. tickets: groups that must meet

void fig_tickets() {
    struct Case {
        int nodes, write, read;
        std::string note;
    };
    const std::vector<Case> cases = {
        {5, 3, 3, "two majorities"}, {6, 4, 3, "4 of 6 write, 3 of 6 read"}, {5, 3, 2, "a read of only 2"}};
    Figure fig(11, 5.4);
    Axes& ax = fig.axes();
    board(ax, -3.3, 12.4, -0.5, 7.7);
    for (std::size_t k = 0; k < cases.size(); ++k) {
        const auto& [n, w, r, note] = cases[k];
        const double y = 5.7 - 2.7 * static_cast<double>(k);
        const int meet = std::max(0, w + r - n);
        ax.text(-0.35, y + 0.95, note, ha("right"), va("center"), fontsize(11.5), bold());
        ax.text(-0.35, y + 0.4, f("N = {}, W = {}, R = {}", n, w, r), ha("right"), va("center"), fontsize(11),
                color(GREY));
        for (int i = 0; i < n; ++i) {
            const bool writes = i < w, reads = i >= n - r;
            const double x = i * 1.18;
            ax.rect(x, y, 1.05, 1.45, fc(writes && reads ? PALE_GREEN : LIGHT), ec(writes && reads ? GREEN : EDGE),
                    lw(writes && reads ? 2.2 : 1.1), rounding(0.12));
            ax.text(x + 0.52, y - 0.24, f("node {}", i + 1), ha("center"), va("center"), fontsize(9.5), color(GREY));
            if (writes)
                ax.box(x + 0.52, y + 1.05, 0.72, 0.52, "W", fc(BLUE), ec(BLUE), color("white"), fontsize(11), bold());
            if (reads)
                ax.box(x + 0.52, y + 0.4, 0.72, 0.52, "R", fc(ORANGE), ec(ORANGE), color("white"), fontsize(11),
                       bold());
        }
        const double tx = 6 * 1.18 + 0.35;
        ax.text(tx, y + 1.0, f("{} + {} = {} tickets, {} nodes", w, r, w + r, n), va("center"), fontsize(11.5));
        ax.text(tx, y + 0.42,
                meet ? f("at least {} node{} two tickets", meet, meet == 1 ? " has" : "s have")
                     : "all fit on different nodes: a miss",
                va("center"), fontsize(11.5), color(meet ? GREEN : RED), bold());
    }
    save(fig, "tickets");
}

// ---------------------------------------------------------------- 7. liars

void fig_liars() {
    Figure fig(12, 3.8);
    auto ax = fig.subplots(1, 2);
    const auto node = [](Axes& a, double x, const std::string& name, bool liar) {
        a.circle(x, 0, 0.36, fc(liar ? PALE_RED : "white"), ec(liar ? RED : "black"), lw(liar ? 2.4 : 1.6), zorder(4));
        a.text(x, 0, name, ha("center"), va("center"), fontsize(13), bold(), color(liar ? RED : "black"), zorder(5));
    };
    Axes& a = *ax[0];
    board(a, -2.5, 6.1, -2.35, 2.1);
    a.ellipse(0.9, 0, 1.75, 0.95, fc(PALE), ec(BLUE), lw(1.6), alpha(0.55));
    a.ellipse(2.7, 0, 1.75, 0.95, fc(PALE_ORANGE), ec(ORANGE), lw(1.6), alpha(0.55));
    node(a, 0, "1", false);
    node(a, 1.8, "2", true);
    node(a, 3.6, "3", false);
    a.text(0.2, 1.3, "group 1, 2 decides “yes”", ha("center"), va("center"), fontsize(11), color(BLUE), bold());
    a.text(3.5, 1.3, "group 2, 3 decides “no”", ha("center"), va("center"), fontsize(11), color(ORANGE), bold());
    a.text(1.8, -1.35, "The only common node is the liar.", ha("center"), va("center"), fontsize(11), color(RED),
           bold());
    a.text(1.8, -1.85, "It says “yes” to 1 and “no” to 3.", ha("center"), va("center"), fontsize(11), color(RED));
    a.set_title("3 nodes, groups of 2: a liar can split them", fontsize(12));
    Axes& b = *ax[1];
    board(b, -1.6, 7.0, -2.35, 2.1);
    b.ellipse(1.8, 0, 2.65, 1.05, fc(PALE), ec(BLUE), lw(1.6), alpha(0.55));
    b.ellipse(3.6, 0, 2.65, 1.05, fc(PALE_ORANGE), ec(ORANGE), lw(1.6), alpha(0.55));
    node(b, 0, "1", false);
    node(b, 1.8, "2", true);
    node(b, 3.6, "3", false);
    node(b, 5.4, "4", false);
    b.text(0.9, 1.4, "group 1, 2, 3", ha("center"), va("center"), fontsize(11), color(BLUE), bold());
    b.text(4.6, 1.4, "group 2, 3, 4", ha("center"), va("center"), fontsize(11), color(ORANGE), bold());
    b.text(2.7, -1.45, "Two common nodes, at most one liar:", ha("center"), va("center"), fontsize(11), color(GREEN),
           bold());
    b.text(2.7, -1.95, "the honest one gives both groups the same answer.", ha("center"), va("center"), fontsize(11),
           color(GREEN));
    b.set_title("4 nodes, groups of 3: an honest node is in both", fontsize(12));
    save(fig, "liars");
}

// ---------------------------------------------------------------- 8. overlaps

void fig_overlap() {
    Figure fig(12.5, 4.3);
    fig.grid(1, 4, {.width_ratios = {1.75, 1, 1, 1}});
    Axes& a = fig.cell(0, 0);
    const int code = 86, job = 37, both = 22;
    board(a, -3.35, 4.35, -2.5, 2.7);
    a.circle(-0.6, 0, 1.75, fc(PALE), ec(BLUE), lw(1.8), alpha(0.7));
    a.circle(1.5, 0, 1.35, fc(PALE_ORANGE), ec(ORANGE), lw(1.8), alpha(0.7));
    a.text(-1.25, 0, f("{}", code - both), ha("center"), va("center"), fontsize(16), bold());
    a.text(0.65, 0, f("{}", both), ha("center"), va("center"), fontsize(16), bold());
    a.text(2.0, 0, f("{}", job - both), ha("center"), va("center"), fontsize(16), bold());
    a.text(-1.0, 2.15, f("{} rows with code", code), ha("center"), va("center"), fontsize(11), color(BLUE), bold());
    a.text(2.35, 1.75, f("{} rows with a job", job), ha("center"), va("center"), fontsize(11), color(ORANGE), bold());
    a.text(0.4, -2.2,
           f("{} + {} + {} = {} = {} + {} − {}", code - both, both, job - both, code + job - both, code, job, both),
           ha("center"), va("center"), fontsize(12), bold());
    a.set_title("Two sets", fontsize(12));
    // How often is each part of the picture counted? One panel per step of the formula.
    const std::vector<std::string> titles = {"1. add the three sets", "2. subtract the pairs", "3. add the middle"};
    const std::vector<std::vector<int>> times = {{1, 2, 3}, {1, 1, 0}, {1, 1, 1}};  // in one set, in two, in all three
    for (int p = 0; p < 3; ++p) {
        Axes& b = fig.cell(0, p + 1);
        board(b, -2.2, 2.2, -2.5, 2.7);
        const double d = 0.78, r = 1.2;
        std::vector<Point> centre;
        for (int i = 0; i < 3; ++i) centre.push_back({d * std::sin(turn(i, 3)), 0.05 + d * std::cos(turn(i, 3))});
        for (const auto& [x, y] : centre) b.circle(x, y, r, fc(PALE), ec(BLUE), lw(1.4), alpha(0.45));
        const auto number = [&](double x, double y, int t) {
            b.text(x, y, f("{}×", t), ha("center"), va("center"), fontsize(13), bold(), color(t == 1 ? GREEN : RED));
        };
        for (int i = 0; i < 3; ++i) {
            const double s = std::sin(turn(i, 3)), c = std::cos(turn(i, 3));
            number(1.35 * s, 0.05 + 1.35 * c, times[static_cast<std::size_t>(p)][0]);
            number(-0.78 * s, 0.05 - 0.78 * c,
                   times[static_cast<std::size_t>(p)][1]);  // opposite of circle i lies the pair of the other two
        }
        number(0, 0.05, times[static_cast<std::size_t>(p)][2]);
        b.set_title(titles[static_cast<std::size_t>(p)], fontsize(12));
        b.text(0, -2.2,
               p == 0   ? "the overlaps count too often"
               : p == 1 ? "now the middle is missing"
                        : "everything counts once",
               ha("center"), va("center"), fontsize(10.5), color(p == 2 ? GREEN : RED), bold());
    }
    save(fig, "overlap");
}

// ---------------------------------------------------------------- 9. posts, gaps and windows

void fig_fenceposts() {
    Figure fig(12, 4.4);
    fig.grid(1, 2, {.width_ratios = {1, 1.35}});
    Axes& a = fig.cell(0, 0);
    board(a, 2.3, 7.7, -1.75, 2.75);
    for (int x = 3; x <= 7; ++x) {
        a.rect(x - 0.09, 0, 0.18, 1.3, fc(BLUE), ec("none"), zorder(2));
        a.text(x, -0.3, f("{}", x), ha("center"), va("center"), fontsize(13), bold());
        a.text(x, 1.62, f("{}", x - 2), ha("center"), va("center"), fontsize(12), color(BLUE), bold());
        if (x < 7) {
            a.arrow({x + 0.13, 0.65}, {x + 0.87, 0.65}, color(ORANGE), arrowstyle("<->"), lw(1.5), shrink(0));
            a.text(x + 0.5, 0.95, f("{}", x - 2), ha("center"), va("center"), fontsize(11), color(ORANGE), bold());
        }
    }
    a.text(5, 2.2, "5 numbers: 7 − 3 + 1", ha("center"), va("center"), fontsize(12), color(BLUE), bold());
    a.text(5, -0.95, "4 gaps: 7 − 3", ha("center"), va("center"), fontsize(12), color(ORANGE), bold());
    a.set_title("The numbers from 3 to 7", fontsize(12));
    Axes& b = fig.cell(0, 1);
    const int cells = 10, size = 4, step = 2;
    board(b, -2.4, 11.6, -2.0, 6.4);
    for (int c = 0; c < cells; ++c) {
        b.rect(c, 5, 1, 0.8, fc(LIGHT), ec(EDGE), lw(1));
        b.text(c + 0.5, 5.4, f("{}", c), ha("center"), va("center"), fontsize(11));
    }
    int places = 0;
    for (int start = 0, k = 0; start < cells && k < 5; start += step, ++k) {
        const double y = 3.85 - 1.05 * k;
        const bool fits = start + size <= cells;
        places += fits;
        for (int c = start; c < start + size; ++c)
            b.rect(c, y, 1, 0.75, fc(!fits ? PALE_RED : PALE), ec(fits ? BLUE : RED), lw(1.4), ls(fits ? "-" : "--"),
                   zorder(2));
        b.text(-0.3, y + 0.38, f("start {}", start), ha("right"), va("center"), fontsize(11),
               color(fits ? "black" : RED));
        if (!fits) b.text(start - 0.3, y + 0.38, "over the end", ha("right"), va("center"), fontsize(10.5), color(RED));
    }
    b.text(5, -1.35, f("(10 − 4) / 2 + 1 = {} places", places), ha("center"), va("center"), fontsize(12), color(BLUE),
           bold());
    b.set_title("A window of 4 cells moves 2 cells at a time", fontsize(12));
    save(fig, "fenceposts");
}

// ---------------------------------------------------------------- 10. which tool?

void fig_decision_path() {
    Figure fig(12.5, 7.6);
    Axes& ax = fig.axes();
    board(ax, -0.2, 20.2, 0.2, 12.1, false);
    const auto question = [&](double x, double y, double w, const std::string& s) {
        ax.box(x, y, w, 1.35, s, fc("#fff8e1"), ec("#b8860b"), fontsize(11), bold());
    };
    const auto tool = [&](double x, double y, double w, double h, const std::string& s, const std::string& c,
                          const std::string& face) {
        ax.box(x, y, w, h, s, fc(face), ec(c), fontsize(11), linespacing(1.35));
    };
    const auto go = [&](Point p, Point q, const std::string& word, double tx, double ty, const std::string& side) {
        ax.arrow(p, q, color("#444444"), lw(1.5), shrink(0), ms(13));
        if (!word.empty()) ax.text(tx, ty, word, ha(side), va("center"), fontsize(10.5), italic(), color("#444444"));
    };
    ax.box(7.3, 11.4, 9.6, 1.05, "Write down one example of the thing you count.", fc("white"), ec("black"),
           fontsize(11.5), bold());
    go({7.3, 10.87}, {7.3, 10.13}, "", 0, 0, "left");
    question(7.3, 9.45, 7.6, "1. Are there several cases\n(“this or that”)?");
    // cases
    go({11.1, 9.45}, {13.0, 9.45}, "yes", 12.05, 9.75, "center");
    question(16.4, 9.45, 6.7, "Can one thing belong\nto two cases?");
    go({14.6, 8.77}, {14.6, 7.72}, "no", 14.45, 8.25, "right");
    tool(14.6, 7.0, 3.1, 1.4, "count each case,\nadd", BLUE, PALE);
    go({18.3, 8.77}, {18.3, 7.72}, "yes", 18.45, 8.25, "left");
    tool(18.3, 7.0, 3.6, 1.4, "inclusion and\nexclusion", BLUE, PALE);
    // one case
    go({7.3, 8.77}, {7.3, 7.73}, "no, or one case at a time", 7.5, 8.25, "left");
    question(6.4, 7.05, 9.4, "2. Swap two parts of your example.\nIs it a different thing now?");
    go({3.4, 6.37}, {3.4, 5.23}, "yes, order matters", 3.55, 5.8, "left");
    go({9.6, 6.37}, {9.6, 5.23}, "no, still the same", 9.75, 5.8, "left");
    question(3.0, 4.55, 5.6, "3. May the same part\ncome twice?");
    question(9.6, 4.55, 5.6, "3. May the same part\ncome twice?");
    const double y = 1.95, w = 2.95, h = 2.3;
    go({1.45, 3.87}, {1.45, 3.12}, "yes", 1.3, 3.5, "right");
    go({4.65, 3.87}, {4.65, 3.12}, "no", 4.8, 3.5, "left");
    go({8.0, 3.87}, {8.0, 3.12}, "no", 7.85, 3.5, "right");
    go({11.2, 3.87}, {11.2, 3.12}, "yes", 11.35, 3.5, "left");
    tool(1.45, y, w, h, "$n^k$\nor $n_1 · n_2 ⋯$\n(PIN codes)", GREEN, PALE_GREEN);
    tool(4.65, y, w, h, "$n! / (n − k)!$\nall of them: $n!$\n(first, second,\nthird place)", GREEN, PALE_GREEN);
    tool(8.0, y, w, h, "n choose k\npairs: $n(n − 1)/2$\n(5 of 100\nworkers)", GREEN, PALE_GREEN);
    tool(11.2, y, w, h, "n + k − 1\nchoose k\n(4 sorted\nnumbers)", GREEN, PALE_GREEN);
    // special questions
    ax.rect(13.15, 0.35, 6.9, 5.1, fc(LIGHT), ec(EDGE), lw(1), rounding(0.2), zorder(0.5));
    ax.text(16.6, 4.95, "Two questions with their own tool", ha("center"), va("center"), fontsize(11), bold());
    tool(16.6, 3.6, 6.3, 1.75, "“Must it happen?” “Do two groups\nalways meet?” → pigeonhole principle", ORANGE,
         PALE_ORANGE);
    tool(16.6, 1.5, 6.3, 1.75, "“From … to …”, gaps, windows\n→ fenceposts", ORANGE, PALE_ORANGE);
    save(fig, "decision_path");
}

}  // namespace

int main() {
    fig_choices_tree();
    fig_interleavings();
    fig_four_ways();
    fig_links();
    fig_two_ways();
    fig_tickets();
    fig_liars();
    fig_overlap();
    fig_fenceposts();
    fig_decision_path();
    print("10 figures saved to counting/images/");
}
