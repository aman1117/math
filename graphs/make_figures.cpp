/// Draw the pictures used in graphs/README.md (saved to graphs/images/). The searches of graph.hpp really
/// run here, and every panel shows their state after one step.
///
///     ./run graphs/make_figures
#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>

#include "common/hash.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "graphs/graph.hpp"
#include "graphs/machines.hpp"
#include "graphs/trees.hpp"

using namespace lab;
using namespace lab::plot;
using namespace graphs;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  BLACK = "#1a1a1a";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  PALE_GREY = "#e4e4e4", EDGE = "#a8a8a8";

void save(Figure& fig, const std::string& name) { fig.save("graphs/images/" + name + ".svg"); }

/// Axes used as a drawing board: no scales, one unit is equally long in both directions.
void board(Axes& ax, double x0, double x1, double y0, double y1) {
    ax.set_xlim(x0, x1);
    ax.set_ylim(y0, y1);
    ax.set_aspect_equal();
    ax.axis_off();
}

/// How a node looks: its colours and a second line of text under the name.
struct Skin {
    std::string fill = "white", edge = EDGE, text = "", ink = BLACK;
    double width = 1.5;
};
const Skin UNKNOWN{}, WAITS{PALE_ORANGE, ORANGE, "", BLACK, 1.8}, NOW{PALE_GREEN, GREEN, "", BLACK, 3},
    DONE{PALE, BLUE, "", BLACK, 1.8}, OUT{PALE_GREY, GREY, "", GREY, 1.5}, BAD{PALE_RED, RED, "", BLACK, 2.6};
Skin with(Skin s, const std::string& text) { return s.text = text, s; }

/// How an edge looks.
struct Line {
    std::string colour = EDGE;
    double width = 1.5, bend = 0;
};

using Spots = std::vector<Point>;

/// The part of the way from p to q that lies between the two discs.
std::pair<Point, Point> between(Point p, Point q, double r) {
    const double dx = q.first - p.first, dy = q.second - p.second, d = std::hypot(dx, dy);
    return {{p.first + dx / d * r, p.second + dy / d * r}, {q.first - dx / d * r, q.second - dy / d * r}};
}

void disc(Axes& ax, Point at, double r, const std::string& name, const Skin& s, double size) {
    ax.circle(at.first, at.second, r, fc(s.fill), ec(s.edge), lw(s.width), zorder(3));
    if (s.text.empty()) {
        ax.text(at.first, at.second, name, ha("center"), va("center"), fontsize(size), bold(), color(s.ink), zorder(4));
    } else {
        ax.text(at.first, at.second + 0.38 * r, name, ha("center"), va("center"), fontsize(size), bold(), color(s.ink),
                zorder(4));
        ax.text(at.first, at.second - 0.4 * r, s.text, ha("center"), va("center"), fontsize(size), color(s.ink),
                zorder(4));
    }
}

/// Draws a directed graph with arrows from rim to rim.
void draw_arrows(Axes& ax, const Graph& g, const Spots& at, double r, double size, const std::function<Skin(int)>& skin,
                 const std::function<Line(int, int)>& line) {
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v)) {
            const Line l = line(v, a.to);
            const auto [p, q] = between(at[v], at[a.to], r);
            ax.arrow(p, q, color(l.colour), lw(l.width), curve(l.bend), shrink(1), ms(13),
                     zorder(l.colour == EDGE ? 1.5 : 2));
        }
    for (int v = 0; v < g.size(); ++v) disc(ax, at[v], r, g.name(v), skin(v), size);
}

/// Draws roads as lines with their minutes.
void draw_roads(Axes& ax, const Graph& g, const Spots& at, double r, double size, const std::function<Skin(int)>& skin,
                const std::function<Line(int, int)>& line, bool minutes = true) {
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v)) {
            if (a.to < v) continue;
            const Line l = line(v, a.to);
            const auto [p, q] = between(at[v], at[a.to], r);
            ax.plot({p.first, q.first}, {p.second, q.second}, color(l.colour), lw(l.width),
                    zorder(l.colour == EDGE ? 1.5 : 2));
            if (minutes)
                ax.text((p.first + q.first) / 2, (p.second + q.second) / 2, f("{:g}", a.cost), ha("center"),
                        va("center"), fontsize(size - 0.5), color(l.colour == EDGE ? GREY : l.colour),
                        bbox("white", "none", 0.12), zorder(2.5));
        }
    for (int v = 0; v < g.size(); ++v) disc(ax, at[v], r, g.name(v), skin(v), size);
}

bool on(const std::vector<int>& way, int a, int b, bool both = false) {
    for (std::size_t i = 0; i + 1 < way.size(); ++i)
        if ((way[i] == a && way[i + 1] == b) || (both && way[i] == b && way[i + 1] == a)) return true;
    return false;
}
bool has(const std::vector<int>& list, int v) { return std::find(list.begin(), list.end(), v) != list.end(); }

/// The road map is a sketch: S A B C D E T.
const Spots MAP = {{0, 0}, {2.0, 1.45}, {1.6, -1.45}, {4.8, 1.45}, {4.8, -1.45}, {-2.1, 0}, {6.9, 0}};
std::string minutes_text(double m) { return m == NO_WAY ? "∞" : f("{:g}", m); }

// ---------------------------------------------------------------- 1. the road map: a picture and a table

void fig_road_map() {
    const Graph g = road_map();
    Figure fig(11.5, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    board(a, -2.9, 7.7, -2.7, 2.6);
    draw_roads(
        a, g, MAP, 0.62, 11, [&](int v) { return with(DONE, f("{}", g.from(v).size())); },
        [](int, int) { return Line{GREY, 1.8, 0}; }, false);
    a.set_title(f("{} places, {} roads. The numbers are the degrees", g.size(), g.arrows() / 2));
    Axes& b = *ax[1];
    board(b, -1.2, 9.6, -0.9, 7.9);
    for (int v = 0; v < g.size(); ++v) {
        const double y = 6 - v;
        b.text(-0.35, y + 0.5, g.name(v), ha("center"), va("center"), fontsize(11), bold());
        b.text(v + 0.5, 7.35, g.name(v), ha("center"), va("center"), fontsize(11), bold());
        for (int u = 0; u < g.size(); ++u) {
            const bool road =
                std::any_of(g.from(v).begin(), g.from(v).end(), [&](const Arrow& e) { return e.to == u; });
            b.rect(u, y, 1, 1, fc(road ? "#8fb5ea" : "white"), ec(EDGE), lw(0.8));
        }
        b.text(7.5, y + 0.5, f("{}", g.from(v).size()), ha("center"), va("center"), fontsize(11));
    }
    b.text(7.5, 7.35, "sum", ha("center"), va("center"), fontsize(10), color(GREY));
    b.text(7.5, -0.45, f("{}", g.arrows()), ha("center"), va("center"), fontsize(12), bold(), color(BLUE));
    b.text(3.5, -0.45, f("{} blue cells of {}", g.arrows(), g.size() * g.size()), ha("center"), va("center"),
           fontsize(11), color(BLUE));
    b.set_title("The same map as a table");
    save(fig, "road_map");
}

// ---------------------------------------------------------------- 2. a few long links make the world small

void fig_small_world() {
    Figure fig(13, 4.4);
    fig.grid(1, 3, {.width_ratios = {1, 1, 1.25}});
    const int n = 24;
    const std::vector<std::pair<int, int>> links = {{1, 9}, {4, 17}, {7, 21}, {10, 14}, {2, 19}};
    for (int k = 0; k < 2; ++k) {
        Graph g(n);
        for (int v = 0; v < n; ++v) g.road(v, (v + 1) % n);
        if (k == 1)
            for (const auto& [a, b] : links) g.road(a, b);
        Axes& ax = fig.cell(0, k);
        board(ax, -1.45, 1.45, -1.35, 1.35);
        const auto spot = [&](int v) {
            return Point{std::sin(2 * std::numbers::pi * v / n), std::cos(2 * std::numbers::pi * v / n)};
        };
        const int from = 0, to = n / 2;
        const Waves w = breadth_first(g, {from});
        std::vector<int> way;
        for (int v = to; v >= 0; v = w.parent[v]) way.push_back(v);
        for (int v = 0; v < n; ++v)
            for (const Arrow& a : g.from(v)) {
                if (a.to < v) continue;
                const Point p = spot(v), q = spot(a.to);
                const bool used = on(way, v, a.to, true);
                ax.plot({p.first, q.first}, {p.second, q.second}, color(used ? RED : EDGE), lw(used ? 3 : 1.4),
                        zorder(used ? 2 : 1));
            }
        for (int v = 0; v < n; ++v)
            ax.plot({spot(v).first}, {spot(v).second}, "o", color(v == from || v == to ? RED : BLUE),
                    ms(v == from || v == to ? 11 : 6.5), zorder(3));
        ax.text(0, 1.2, "start", ha("center"), va("center"), fontsize(10.5), color(RED), bold());
        ax.text(0, -1.2, "goal", ha("center"), va("center"), fontsize(10.5), color(RED), bold());
        ax.set_title(
            f("{}: {} steps", k == 0 ? "Only neighbours" : f("{} long links more", links.size()), w.steps[to]));
    }
    Axes& c = fig.cell(0, 2);
    std::vector<double> x, mean_steps, farthest;
    const int big = 1000;
    for (const int extra : {1, 2, 5, 10, 20, 50, 100, 200, 500, 1000}) {
        double sum = 0, far_away = 0;
        const int runs = 5;
        for (int run = 0; run < runs; ++run) {
            Random rng(run);
            const Graph g = ring(big, 2, extra, rng);
            int most = 0;
            for (int v = 0; v < big; ++v)
                for (const int s : breadth_first(g, {v}).steps) {
                    sum += s;
                    most = std::max(most, s);
                }
            far_away += most;
        }
        x.push_back(extra);
        mean_steps.push_back(sum / runs / big / (big - 1));
        farthest.push_back(far_away / runs);
    }
    c.plot(x, farthest, "o-", color(ORANGE), lw(2), ms(6), label("the two farthest nodes"));
    c.plot(x, mean_steps, "o-", color(BLUE), lw(2), ms(6), label("average of all pairs"));
    c.set_xscale("log");
    c.set_ylim(0, 270);
    c.grid(true, "y");
    c.set_xlabel("long links added to a ring with 2,000 short ones");
    c.set_ylabel("steps");
    c.annotate(f("100 long links:\n{:.0f} steps on average", mean_steps[6]), {100, mean_steps[6]}, {250, 78},
               fontsize(10), color(BLUE));
    c.set_title("1,000 nodes");
    c.legend(loc("upper right"));
    save(fig, "small_world");
}

// ---------------------------------------------------------------- 3. two trees of hashes

void fig_merkle() {
    const std::vector<std::string> names = {"ana", "ben", "cem", "dia", "eva", "fay", "gil", "hal"};
    std::vector<std::string> mine, yours;
    for (int i = 0; i < 8; ++i) mine.push_back(names[i] + " has " + std::to_string(10 * (i + 1)));
    yours = mine;
    yours[5] = "fay has 61";
    const HashTree a(mine), b(yours);
    const Comparison c = compare(a, b);
    Figure fig(13.5, 4.9);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        const HashTree& t = k ? b : a;
        const auto& values = k ? yours : mine;
        Axes& p = *ax[k];
        p.set_xlim(-0.7, 7.7);
        p.set_ylim(-1.35, 3.45);
        p.axis_off();
        const auto x_of = [](int level, int i) { return (i + 0.5) * (8 >> level) - 0.5; };
        for (int level = 0; level <= 3; ++level)
            for (int i = 0; i < (1 << level); ++i) {
                const double x = x_of(level, i), y = 3 - level;
                const bool sent = has(c.sent[level], i), same = a.at(level, i) == b.at(level, i);
                if (level > 0)
                    p.plot({x_of(level - 1, i / 2), x}, {y + 1 - 0.23, y + 0.23}, color(sent ? GREY : EDGE),
                           lw(sent ? 1.8 : 1), zorder(1));
                const Skin s = !sent ? UNKNOWN : same ? Skin{PALE_GREEN, GREEN, "", BLACK, 2} : BAD;
                p.box(x, y, level == 3 ? 0.82 : 0.95, 0.46, hex(t.at(level, i)).substr(0, 4), fc(s.fill), ec(s.edge),
                      lw(s.width), fontsize(10.5), mono(), color(sent ? BLACK : GREY));
            }
        for (int i = 0; i < 8; ++i) {
            const bool wrong = has(c.leaves, i);
            p.plot({static_cast<double>(i), static_cast<double>(i)}, {-0.23, -0.5}, color(EDGE), lw(1));
            p.text(i, -0.85, replace_all(values[i], " has ", "\nhas "), ha("center"), va("center"), fontsize(10),
                   color(wrong ? RED : BLACK), wrong ? bold() : fontsize(10));
        }
        p.set_title(k ? "Copy 2" : "Copy 1", bold());
    }
    fig.text(0.5, 0.03,
             f("green or red: the {} hashes that copy 1 sends.   green: equal, so everything below is equal.   white: "
               "never sent",
               c.hashes),
             ha("center"), fontsize(11));
    save(fig, "merkle");
}

// ---------------------------------------------------------------- 4. a prefix tree, and the same tree without chains

void fig_prefix_tree() {
    const std::vector<std::string> words = {"car", "card", "care", "cat", "data", "date"};
    const PrefixTree t(words);
    const auto& nodes = t.nodes();
    Figure fig(12.5, 4.9);
    auto ax = fig.subplots(1, 2);
    // Leaves stand next to each other; every other node stands above the middle of its children.
    std::vector<double> x(nodes.size(), 0);
    int leaves = 0;
    const std::function<void(int)> place = [&](int v) {
        double lo = 1e9, hi = -1e9;
        for (const auto& [c, child] : nodes[v].children) {
            place(child);
            lo = std::min(lo, x[child]);
            hi = std::max(hi, x[child]);
        }
        x[v] = nodes[v].children.empty() ? 1.35 * leaves++ : (lo + hi) / 2;
    };
    place(0);
    const std::string typed = "car";
    for (int k = 0; k < 2; ++k) {
        Axes& p = *ax[k];
        board(p, -0.9, 6.3, -4.75, 0.6);
        const std::function<void(int, Point, const std::string&)> walk = [&](int v, Point above,
                                                                             const std::string& letters) {
            const Point here = {x[v], -static_cast<double>(nodes[v].text.size())};
            const bool keep = k == 0 || v == 0 || nodes[v].is_word || nodes[v].children.size() > 1;
            const bool visited = typed.starts_with(nodes[v].text);
            if (keep && v != 0) {
                const auto [a, b] = between(above, here, 0.3);
                p.plot({a.first, b.first}, {a.second, b.second}, color(visited ? RED : GREY), lw(visited ? 2.6 : 1.5),
                       zorder(1));
                p.text((a.first + b.first) / 2, (a.second + b.second) / 2, letters, ha("center"), va("center"),
                       fontsize(12), bold(), color(visited ? RED : BLACK), bbox("white", "none", 0.15), zorder(2));
            }
            if (keep) {
                p.circle(here.first, here.second, 0.3, fc(nodes[v].is_word ? PALE_GREEN : "white"),
                         ec(visited            ? RED
                            : nodes[v].is_word ? GREEN
                                               : GREY),
                         lw(visited ? 2.6 : 1.6), zorder(3));
                if (nodes[v].is_word)
                    p.text(here.first + 0.4, here.second - 0.05, nodes[v].text, va("center"), fontsize(11),
                           color(GREEN), zorder(4));
            }
            for (const auto& [c, child] : nodes[v].children)
                walk(child, keep ? here : above, (keep ? "" : letters) + std::string(1, c));
        };
        walk(0, {0, 0}, "");
        p.text(x[0] + 0.45, 0.05, "root", va("center"), fontsize(10.5), color(GREY));
        p.set_title(k == 0 ? f("One letter per step: {} nodes", nodes.size())
                           : f("Chains without a fork as one step: {} nodes", t.compressed_size()));
    }
    save(fig, "prefix_tree");
}

// ---------------------------------------------------------------- 5. breadth-first search, step by step

void fig_bfs_steps() {
    const Graph g = memory_blocks();
    const Spots at = {{0, 0}, {1.7, 1.15}, {1.7, -1.15}, {3.4, 0}, {5.2, 0}, {3.5, -2.35}, {5.3, -2.35}};
    Figure fig(13, 6.6);
    auto ax = fig.subplots(2, 3);
    std::vector<int> queue = {0}, done;
    std::vector<bool> known(g.size(), false);
    known[0] = true;
    for (int panel = 0; panel < 6; ++panel) {
        int now = -1;
        std::vector<int> fresh;
        if (panel > 0) {
            now = queue.front();
            queue.erase(queue.begin());
            for (const Arrow& a : g.from(now))
                if (!known[a.to]) {
                    known[a.to] = true;
                    queue.push_back(a.to);
                    fresh.push_back(a.to);
                }
        }
        Axes& a = *ax[panel];
        board(a, -0.8, 6.1, -3.9, 2.0);
        draw_arrows(
            a, g, at, 0.5, 12,
            [&](int v) {
                return v == now ? NOW : has(done, v) ? DONE : has(queue, v) ? WAITS : UNKNOWN;
            },
            [&](int v, int to) {
                const double bend = v >= 5 ? 0.28 : v == 4 ? 0.3 : 0;
                return v == now ? Line{has(fresh, to) ? ORANGE : GREEN, 2.4, bend} : Line{EDGE, 1.5, bend};
            });
        a.text(2.65, -3.5, queue.empty() ? "nobody waits: finished" : "waiting: " + g.name(queue, ", "), ha("center"),
               va("center"), fontsize(11), color(queue.empty() ? BLACK : ORANGE), bold());
        a.set_title(panel == 0
                        ? "Start: only A is known"
                        : f("{}. Take {}: {}", panel, g.name(now),
                            fresh.empty() ? "nothing new"
                                          : g.name(fresh, " and ") + (fresh.size() > 1 ? " are new" : " is new")));
        if (now >= 0) done.push_back(now);
    }
    save(fig, "bfs_steps");
}

// ---------------------------------------------------------------- 6. depth-first search, step by step

const Spots WAITING = {{0, 1.0}, {1.9, 2.0}, {1.9, 0}, {3.8, 1.55}, {3.3, -1.7}, {5.2, -0.5}, {7.0, 0.5}};

void fig_dfs_steps() {
    const Graph g = waiting_transactions();
    const Dive d = depth_first(g);
    Figure fig(13, 6.6);
    auto ax = fig.subplots(2, 3);
    std::vector<int> path, finished;
    // Which moves make up one panel.
    const std::vector<std::pair<std::size_t, std::string>> panels = {{3, "1. Go deeper: T1, T2, T4"},
                                                                     {5, "2. T4 is finished, then T2: go back"},
                                                                     {7, "3. Go to T3. Its arrow to T4: no circle"},
                                                                     {8, "4. Go deeper: T5"},
                                                                     {9, "5. Go deeper: T6"},
                                                                     {10, "6. The arrow to T3: T3 is on the path!"}};
    std::size_t move = 0;
    for (std::size_t panel = 0; panel < panels.size(); ++panel) {
        std::pair<int, int> known = {-1, -1};
        bool circle = false;
        for (; move < panels[panel].first; ++move) {
            const Move& m = d.moves[move];
            if (m.kind == Move::Enter) path.push_back(m.to);
            if (m.kind == Move::Leave) {
                finished.push_back(m.from);
                path.pop_back();
            }
            if (m.kind == Move::Finished) known = {m.from, m.to};
            if (m.kind == Move::Circle) circle = true;
        }
        Axes& a = *ax[panel];
        board(a, -0.8, 7.8, -3.2, 2.8);
        const auto in_circle = [&](int v, int to) { return circle && has(d.circle, v) && has(d.circle, to); };
        draw_arrows(
            a, g, WAITING, 0.56, 11,
            [&](int v) {
                return circle && has(d.circle, v) ? BAD
                       : has(path, v)             ? (v == path.back() ? NOW : WAITS)
                       : has(finished, v)         ? OUT
                                                  : UNKNOWN;
            },
            [&](int v, int to) {
                return in_circle(v, to)            ? Line{RED, 3, 0}
                       : on(path, v, to)           ? Line{ORANGE, 2.6, 0}
                       : known == std::pair(v, to) ? Line{GREY, 2.6, 0}
                                                   : Line{};
            });
        a.text(3.5, -2.85, "path: " + g.name(path, " → ") + (circle ? " → T3" : ""), ha("center"), va("center"),
               fontsize(11), color(circle ? RED : ORANGE), bold());
        a.set_title(panels[panel].second);
    }
    save(fig, "dfs_steps");
}

// ---------------------------------------------------------------- 7. an order for the jobs, step by step

const Spots JOBS = {{0, 0.1}, {3.9, 1.6}, {2.6, -0.85}, {5.3, -0.2}, {5.3, -1.75}, {8.2, 0.1}};

void job_box(Axes& ax, Point at, const std::string& name, const std::string& text, const Skin& s) {
    ax.box(at.first, at.second, 1.75, 0.98, "", fc(s.fill), ec(s.edge), lw(s.width), zorder(3));
    ax.text(at.first, at.second + 0.2, name, ha("center"), va("center"), fontsize(10), bold(), color(s.ink), zorder(4));
    ax.text(at.first, at.second - 0.22, text, ha("center"), va("center"), fontsize(10), color(s.ink), zorder(4));
}

void fig_order_steps() {
    const Graph g = build_jobs();
    const std::vector<int> order = topological_order(g);
    Figure fig(13.5, 6.0);
    auto ax = fig.subplots(2, 3);
    std::vector<int> waits = arriving(g), taken;
    for (int panel = 0; panel < 6; ++panel) {
        if (panel > 0) {
            taken.push_back(order[panel - 1]);
            for (const Arrow& a : g.from(taken.back())) --waits[a.to];
        }
        Axes& a = *ax[panel];
        board(a, -1.0, 9.2, -3.0, 2.3);
        for (int v = 0; v < g.size(); ++v)
            for (const Arrow& e : g.from(v)) {
                const bool gone = has(taken, v), now = panel > 0 && v == taken.back();
                const Point p = {JOBS[v].first + 0.9, JOBS[v].second}, q = {JOBS[e.to].first - 0.9, JOBS[e.to].second};
                a.arrow(p, q,
                        color(now    ? GREEN
                              : gone ? "#dddddd"
                                     : GREY),
                        lw(now ? 2.6 : 1.5), ls(gone && !now ? "--" : "-"), shrink(0), ms(12), zorder(1.5));
            }
        for (int v = 0; v < g.size(); ++v) {
            const bool gone = has(taken, v);
            const Skin s = gone ? (panel > 0 && v == taken.back() ? NOW : OUT) : waits[v] == 0 ? WAITS : UNKNOWN;
            job_box(a, JOBS[v], g.name(v), gone ? "taken" : waits[v] == 0 ? "0 missing" : f("{} missing", waits[v]), s);
        }
        a.text(4.1, -2.75, "order: " + (taken.empty() ? "nothing yet" : g.name(taken, ", ")), ha("center"),
               va("center"), fontsize(10.5), bold(), color(BLUE));
        a.set_title(panel == 0 ? "Start: only checkout has all its inputs"
                               : f("{}. Take {}", panel, g.name(taken.back())));
    }
    save(fig, "order_steps");
}

// ---------------------------------------------------------------- 8. the critical path

void fig_critical_path() {
    const Graph g = build_jobs();
    Figure fig(13, 4.3);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        std::vector<double> minutes = build_minutes();
        if (k == 1) minutes[3] = 2;
        const Plan p = earliest(g, minutes);
        Axes& a = *ax[k];
        std::vector<double> ticks;
        std::vector<std::string> names;
        for (int v = 0; v < g.size(); ++v) {
            const double y = g.size() - 1 - v;
            double latest = p.total;
            for (const Arrow& e : g.from(v)) latest = std::min(latest, p.start[e.to]);
            const bool critical = has(p.critical, v);
            if (latest > p.finish[v])
                a.rect(p.finish[v], y - 0.3, latest - p.finish[v], 0.6, fc("#f1f1f1"), ec(EDGE), lw(1), hatch("///"));
            a.rect(p.start[v], y - 0.34, minutes[v], 0.68, fc(critical ? PALE_RED : PALE), ec(critical ? RED : BLUE),
                   lw(critical ? 2.4 : 1.6), zorder(2));
            a.text(p.start[v] + minutes[v] / 2, y, f("{:g}", minutes[v]), ha("center"), va("center"), fontsize(11),
                   bold(), zorder(3));
            ticks.push_back(y);
            names.push_back(g.name(v));
        }
        for (std::size_t i = 0; i + 1 < p.critical.size(); ++i) {
            const int from = p.critical[i], to = p.critical[i + 1];
            a.plot({p.finish[from], p.finish[from]}, {g.size() - 1 - from - 0.34, g.size() - 1 - to + 0.34}, color(RED),
                   lw(2.4), zorder(2.5));
        }
        a.set_xlim(0, 15);
        a.set_ylim(-0.6, 5.6);
        a.set_yticks(ticks, names, fontsize(11));
        a.set_xticks({0, 2, 4, 6, 8, 10, 12, 14});
        a.set_xlabel("minutes");
        a.axvline(p.total, color(RED), ls("--"), lw(1.3), zorder(0.5));
        a.set_title(k == 0 ? f("The build takes {:g} minutes", p.total)
                           : f("Tests 4 minutes faster: the build takes {:g} minutes", p.total),
                    bold());
    }
    save(fig, "critical_path");
}

// ---------------------------------------------------------------- 9. the grid of jobs of a pipeline

void fig_pipeline() {
    const int p = 3, m = 4;
    const std::vector<std::string> fill = {"#bcd3f2", "#fbd0a3", "#bfe0bf", "#e3c7ee"},
                                   edge = {BLUE, ORANGE, GREEN, "#7b3fa0"};
    Figure fig(12.5, 3.9);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    board(a, -1.6, 7.9, -0.8, 5.6);
    // Left: which job needs which. Every way from the top left to the bottom right has the same length.
    for (int s = 0; s < p; ++s) {
        a.text(-0.95, 4.2 - 1.8 * s, f("stage {}", s + 1), ha("center"), va("center"), fontsize(10.5));
        for (int i = 0; i < m; ++i) {
            const double x = 0.6 + 2.0 * i, y = 4.2 - 1.8 * s;
            const bool way =
                (s == 0 && i <= 1) || (i == 1 && s <= 1) || (s == 1 && i <= 3 && i >= 1) || (i == 3 && s >= 1);
            if (i + 1 < m)
                a.arrow({x + 0.58, y}, {x + 1.42, y}, color(way && ((s == 0 && i == 0) || s == 1) ? RED : EDGE),
                        lw(way && ((s == 0 && i == 0) || s == 1) ? 2.8 : 1.4), shrink(0), ms(12));
            if (s + 1 < p)
                a.arrow({x, y - 0.42}, {x, y - 1.38}, color((i == 1 && s == 0) || (i == 3 && s == 1) ? RED : EDGE),
                        lw((i == 1 && s == 0) || (i == 3 && s == 1) ? 2.8 : 1.4), shrink(0), ms(12));
            a.box(x, y, 1.1, 0.8, f("piece {}", i + 1), fc(fill[i]), ec(way ? RED : edge[i]), lw(way ? 2.4 : 1.4),
                  fontsize(10));
        }
    }
    a.set_title(f("Every way takes {} steps right and {} down: {} jobs", m - 1, p - 1, m + p - 1));
    Axes& b = *ax[1];
    for (int s = 0; s < p; ++s)
        for (int t = 0; t < m + p - 1; ++t) {
            const int i = t - s;
            const double y = p - 1 - s;
            if (i >= 0 && i < m) {
                b.rect(t, y + 0.06, 1, 0.88, fc(fill[i]), ec(edge[i]), lw(1.4), zorder(2));
                b.text(t + 0.5, y + 0.5, f("piece {}", i + 1), ha("center"), va("center"), fontsize(10), zorder(3));
            } else {
                b.rect(t, y + 0.06, 1, 0.88, fc("#f4f4f4"), ec(EDGE), lw(0.8), hatch("///"), zorder(1));
                b.text(t + 0.5, y + 0.5, "idle", ha("center"), va("center"), fontsize(10), color(GREY),
                       bbox("#f4f4f4", "none", 0.15), zorder(3));
            }
        }
    b.set_xlim(0, m + p - 1);
    b.set_ylim(-0.05, p + 0.05);
    b.set_yticks({2.5, 1.5, 0.5}, {"GPU 1", "GPU 2", "GPU 3"}, fontsize(11));
    b.set_xticks({0, 1, 2, 3, 4, 5, 6});
    b.set_xlabel("time steps");
    b.set_title(f("{} steps, and every GPU is idle in {} of them", m + p - 1, p - 1));
    save(fig, "pipeline");
}

// ---------------------------------------------------------------- 10 and 11. Dijkstra and A*, step by step

void fig_route_steps(bool guess) {
    const Graph g = road_map();
    const std::vector<double> h = guess ? straight_line_to_t() : std::vector<double>(7, 0);
    const int goal = 6;
    RouteSearch s(g, 0, h);
    Figure fig(13.5, guess ? 6.0 : 8.6);
    auto ax = fig.subplots(guess ? 2 : 3, 3);
    const int panels = guess ? 6 : 9;
    std::vector<double> before(7, NO_WAY);
    before[0] = 0;
    std::vector<int> taken;
    for (int panel = 0; panel < panels; ++panel) {
        Axes& a = *ax[panel];
        if (!guess && panel == 8) {  // the empty corner: how to read the picture
            a.set_xlim(0, 10);
            a.set_ylim(0, 6);
            a.axis_off();
            const std::vector<std::pair<Skin, std::string>> key = {{NOW, "taken now: this time is final"},
                                                                   {DONE, "taken before: final"},
                                                                   {WAITS, "a way is known, maybe not the best"},
                                                                   {UNKNOWN, "no way known yet"}};
            for (std::size_t i = 0; i < key.size(); ++i) {
                const double y = 5.0 - 1.25 * static_cast<double>(i);
                a.box(1.1, y, 1.1, 0.75, "", fc(key[i].first.fill), ec(key[i].first.edge), lw(key[i].first.width),
                      rounding(0.35));
                a.text(2.1, y, key[i].second, va("center"), fontsize(11));
            }
            break;
        }
        const bool start = !guess && panel == 0;
        const int now = start ? -1 : s.step();
        if (now >= 0) taken.push_back(now);
        std::string better;
        for (int v = 0; v < g.size() && !start; ++v)
            if (s.best(v) < before[v])
                better += (better.empty() ? "" : ", ") + g.name(v) +
                          (before[v] == NO_WAY ? f(" {:g}", s.best(v)) : f(" {:g} → {:g}", before[v], s.best(v)));
        const std::vector<int> way = now == goal ? s.path(goal) : std::vector<int>{};
        board(a, -3.0, 7.9, -2.95, 2.4);
        draw_roads(
            a, g, MAP, 0.72, 10,
            [&](int v) {
                const std::string text =
                    guess && s.best(v) != NO_WAY ? f("{:g}+{:g}", s.best(v), h[v]) : minutes_text(s.best(v));
                return with(v == now ? NOW : s.done(v) ? DONE : s.best(v) != NO_WAY ? WAITS : UNKNOWN, text);
            },
            [&](int v, int to) {
                return on(way, v, to, true)                     ? Line{GREEN, 3.4, 0}
                       : (now == v || now == to) && now != goal ? Line{GREY, 2.2, 0}
                                                                : Line{};
            });
        a.text(2.4, -2.65,
               start            ? "nothing is final yet"
               : now == goal    ? f("final: {} in {:g} minutes", g.name(way, "–"), s.best(goal))
               : better.empty() ? "nothing gets better"
                                : "better: " + better,
               ha("center"), va("center"), fontsize(10.5), bold(),
               color(now == goal               ? GREEN
                     : start || better.empty() ? GREY
                                               : ORANGE));
        a.set_title(start   ? "Start: 0 minutes to S"
                    : guess ? f("{}. Take {}: {:g} + {:g} = {:g} is the smallest", panel + 1, g.name(now), s.best(now),
                                h[now], s.promise(now))
                            : f("{}. Take {}: {:g} is the smallest", panel, g.name(now), s.best(now)));
        for (int v = 0; v < g.size(); ++v) before[v] = s.best(v);
    }
    save(fig, guess ? "a_star_steps" : "dijkstra_steps");
}

// ---------------------------------------------------------------- 12. the same search in a whole city

void fig_city() {
    const City c = made_up_city(66, 48, 3, 1.5, 9);
    const int from = c.at(20, 27), to = c.at(60, 20);
    add_cmap("city", {"#f6f6f6", "#fbd9b0", "#a9c8f0", GREEN}, true);
    Figure fig(13.5, 4.2);
    auto ax = fig.subplots(1, 3);
    const double right = fastest(c.roads, from, to).cost;
    const std::vector<std::pair<double, std::string>> guesses = {{0, "No guess (Dijkstra)"},
                                                                 {1, "A guess that is never too large (A*)"},
                                                                 {2, "A guess that is often too large"}};
    for (std::size_t k = 0; k < 3; ++k) {
        const Route r = fastest(c.roads, from, to, c.guess(to, guesses[k].first));
        ArrD m({c.height, c.width});
        for (int v = 0; v < c.roads.size(); ++v) m(v / c.width, v % c.width) = c.water[v] ? 2 : 0;
        for (const int v : r.taken) m(v / c.width, v % c.width) = 1;
        for (const int v : r.path) m(v / c.width, v % c.width) = 3;
        Axes& a = *ax[k];
        a.imshow(m, cmap("city"), vmin(0), vmax(3));
        a.plot({static_cast<double>(from % c.width)}, {static_cast<double>(from / c.width)}, "o", color(BLACK), ms(8));
        a.plot({static_cast<double>(to % c.width)}, {static_cast<double>(to / c.width)}, "o", color(BLACK), ms(8));
        a.text(from % c.width - 1.6, from / c.width - 0.4, "S", ha("right"), va("center"), fontsize(12), bold());
        a.text(to % c.width + 1.6, to / c.width - 0.4, "T", ha("left"), va("center"), fontsize(12), bold());
        a.set_xticks({});
        a.set_yticks({});
        a.set_xlabel(f("{:,} crossings, {:.1f} minutes{}", r.taken.size(), r.cost,
                       r.cost > right + 1e-9 ? f(": {:.1%} too slow", r.cost / right - 1) : ""),
                     fontsize(11), r.cost > right + 1e-9 ? color(RED) : color(BLACK));
        a.set_title(guesses[k].second);
    }
    save(fig, "city");
}

// ---------------------------------------------------------------- 13. a machine that finds two words

void fig_two_words() {
    const WordMachine m({"cab", "abc"});
    const std::string text = "cabc";
    const Spots at = {{0, 0},       {1.9, 0.95},  {3.8, 0.95}, {5.7, 0.95},
                      {1.9, -0.95}, {3.8, -0.95}, {5.7, -0.95}};  // "", c, ca, cab, a, ab, abc
    Figure fig(11.5, 5.8);
    auto ax = fig.subplots(2, 2);
    int state = 0;
    for (int panel = 0; panel < 4; ++panel) {
        const int before = state;
        state = m.next(before, text[panel]);
        const bool jump = !m.is_tree_step(before, text[panel]);
        Axes& a = *ax[panel];
        board(a, -0.75, 7.9, -2.35, 1.75);
        for (int s = 1; s < m.states(); ++s) {  // the tree of beginnings
            const std::string parent = m.text(s).substr(0, m.text(s).size() - 1);
            int p = 0;
            while (m.text(p) != parent) ++p;
            const auto [from, to] = between(at[p], at[s], 0.55);
            const bool used = !jump && p == before && s == state;
            a.arrow(from, to, color(used ? GREEN : GREY), lw(used ? 3 : 1.5), shrink(1), ms(13), zorder(1.5));
            a.text((from.first + to.first) / 2,
                   (from.second + to.second) / 2 + (s == 1   ? 0.3
                                                    : s == 4 ? -0.3
                                                             : 0.28),
                   std::string(1, m.text(s).back()), ha("center"), va("center"), fontsize(11), bold(),
                   color(used ? GREEN : BLACK), zorder(3));
        }
        if (jump) {
            const auto [from, to] = between(at[before], at[state], 0.55);
            a.arrow(from, to, color(RED), lw(3), shrink(1), ms(14), zorder(2));
            a.text(6.35, 0, f("reads {}\nand jumps", text[panel]), va("center"), fontsize(10.5), color(RED), bold());
        }
        for (int s = 0; s < m.states(); ++s) {
            const bool word = !m.found(s).empty();
            const Skin look = s == state ? NOW : UNKNOWN;
            a.circle(at[s].first, at[s].second, 0.55, fc(look.fill), ec(s == state ? GREEN : GREY), lw(look.width),
                     zorder(3));
            if (word)
                a.circle(at[s].first, at[s].second, 0.46, fc("none"), ec(s == state ? GREEN : GREY), lw(1.2),
                         zorder(3.2));
            a.text(at[s].first, at[s].second, s == 0 ? "start" : m.text(s), ha("center"), va("center"), fontsize(11),
                   bold(), zorder(4));
        }
        std::string found;
        for (const std::string& w : m.found(state)) found += (found.empty() ? "" : ", ") + w;
        a.text(3.2, -2.05,
               found.empty() ? f("read so far: {}", text.substr(0, panel + 1))
                             : f("read so far: {}, found: {}", text.substr(0, panel + 1), found),
               ha("center"), va("center"), fontsize(11), bold(), color(found.empty() ? GREY : GREEN));
        a.set_title(f("{}. Read {}", panel + 1, text[panel]));
    }
    save(fig, "two_words");
}

// ---------------------------------------------------------------- 14. a pattern that explodes

void fig_pattern_steps() {
    const TextPattern p("(a+)+b"), q(".*.*=.*");
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    std::vector<double> n, forgets, remembers;
    for (int k = 1; k <= 24; ++k) {
        const std::string text(static_cast<std::size_t>(k), 'a');
        n.push_back(k);
        forgets.push_back(static_cast<double>(p.one_way_after_the_other(text, false).steps));
        remembers.push_back(static_cast<double>(p.one_way_after_the_other(text, true).steps));
    }
    a.plot(n, forgets, color(RED), lw(2.6), label("forgets what it has tried"));
    a.plot(n, remembers, color(GREEN), lw(2.6), label("remembers it"));
    a.set_yscale("log");
    a.set_ylim(1, 1e9);
    a.set_xlim(0, 25);
    a.grid(true, "y");
    a.set_xlabel("letters in the text a a a ... a");
    a.set_ylabel("steps");
    a.set_title("(a+)+b: one more letter, twice the work");
    a.legend(loc("upper left"));
    Axes& b = *ax[1];
    n.clear();
    forgets.clear();
    remembers.clear();
    for (int k = 0; k <= 200; k += 5) {
        const std::string text(static_cast<std::size_t>(k), 'x');
        n.push_back(k);
        forgets.push_back(static_cast<double>(q.one_way_after_the_other(text, false).steps));
        remembers.push_back(static_cast<double>(q.one_way_after_the_other(text, true).steps));
    }
    b.plot(n, forgets, color(RED), lw(2.6), label("forgets what it has tried"));
    b.plot(n, remembers, color(GREEN), lw(2.6), label("remembers it"));
    b.set_xlim(0, 205);
    b.set_ylim(0, 90000);
    b.yformat([](double v) { return f("{:,.0f}", v); });
    b.grid(true, "y");
    b.set_xlabel("letters in the text x x x ... x");
    b.set_ylabel("steps");
    b.set_title(".*.*=.*: twice the letters, 4 times the work");
    b.legend(loc("upper left"));
    save(fig, "pattern_steps");
}

}  // namespace

int main() {
    fig_road_map();
    fig_small_world();
    fig_merkle();
    fig_prefix_tree();
    fig_bfs_steps();
    fig_dfs_steps();
    fig_order_steps();
    fig_critical_path();
    fig_pipeline();
    fig_route_steps(false);
    fig_route_steps(true);
    fig_city();
    fig_two_words();
    fig_pattern_steps();
    print("14 figures saved to graphs/images/");
}
