#pragma once
/// @file
/// A graph, and the searches of this module.
///
/// A graph is stored as one list of arrows per node. That takes one entry per arrow. A table with a row and
/// a column for every node would take n × n cells, and almost all of them would be empty.
///
/// Breadth-first search, depth-first search, Dijkstra and A* are the same loop: take a waiting node, follow
/// its arrows, let new nodes wait. They differ only in WHICH node they take next: the oldest one, the newest
/// one, the nearest one, or the one with the smallest "way so far + the least that is still missing".

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"
#include "common/text.hpp"

namespace graphs {

using lab::i64;

constexpr double NO_WAY = std::numeric_limits<double>::infinity();

struct Arrow {
    int to = 0;
    double cost = 1;
};

class Graph {
  public:
    Graph() = default;
    /// n nodes without names; they are shown as numbers.
    explicit Graph(int n) : out_(static_cast<std::size_t>(n)) {}

    int size() const { return static_cast<int>(out_.size()); }
    const std::vector<Arrow>& from(int v) const { return out_[v]; }
    void arrow(int a, int b, double cost = 1) { out_[a].push_back({b, cost}); }
    /// A road can be used in both directions, so it is two arrows.
    void road(int a, int b, double cost = 1) {
        arrow(a, b, cost);
        arrow(b, a, cost);
    }
    i64 arrows() const {
        i64 n = 0;
        for (const auto& list : out_) n += static_cast<i64>(list.size());
        return n;
    }

    /// The number of a node with this name. A new name gets the next free number.
    int node(const std::string& name) {
        const auto [it, is_new] = numbers_.try_emplace(name, size());
        if (is_new) {
            names_.push_back(name);
            out_.emplace_back();
        }
        return it->second;
    }
    std::string name(int v) const { return v < static_cast<int>(names_.size()) ? names_[v] : std::to_string(v); }
    /// Several nodes as text: "S B A C".
    std::string name(const std::vector<int>& nodes, const std::string& between = " ") const {
        std::vector<std::string> words;
        for (const int v : nodes) words.push_back(name(v));
        return lab::join(words, between);
    }

  private:
    std::vector<std::vector<Arrow>> out_;
    std::vector<std::string> names_;
    std::map<std::string, int> numbers_;
};

/// A graph from a line of text: "A>B" is an arrow, "A-B" a road in both directions, "A-B:4" costs 4, and a
/// name alone only says that this node exists. Nodes are numbered in the order in which they are named.
inline Graph read_graph(const std::string& text) {
    Graph g;
    for (const std::string& word : lab::split(text)) {
        const auto sign = word.find_first_of(">-"), colon = word.find(':');
        if (sign == std::string::npos) {
            g.node(word);
            continue;
        }
        if (sign == 0 || sign + 1 >= std::min(word.size(), colon)) throw std::invalid_argument("not an edge: " + word);
        const int a = g.node(word.substr(0, sign)),
                  b = g.node(word.substr(sign + 1, colon == std::string::npos ? colon : colon - sign - 1));
        const std::string number = colon == std::string::npos ? "1" : word.substr(colon + 1);
        std::size_t used = 0;
        const double cost = std::stod(number, &used);
        if (used != number.size()) throw std::invalid_argument("not a number: " + number);
        if (word[sign] == '>')
            g.arrow(a, b, cost);
        else
            g.road(a, b, cost);
    }
    return g;
}

/// The road map of the README: 7 places, 9 roads, and the minutes for each road.
inline Graph road_map() { return read_graph("S A B C D E T S-A:4 S-B:1 S-E:2 A-B:2 A-C:3 B-D:7 C-D:1 C-T:6 D-T:3"); }
/// The straight-line distance from each place of the road map to T in km. No road is faster than 1 km per
/// minute, so this is also a number of minutes that is never too large.
inline std::vector<double> straight_line_to_t() { return {8, 6, 7, 3, 3, 10, 0}; }

/// Seven blocks of memory. An arrow means "holds a pointer to". Only A is used by the program itself.
inline Graph memory_blocks() { return read_graph("A B C D E F G A>B A>C B>D C>D D>E E>B F>G G>F"); }
/// Seven transactions. An arrow means "waits for a lock of".
inline Graph waiting_transactions() {
    return read_graph("T1 T2 T3 T4 T5 T6 T7 T1>T2 T1>T3 T2>T4 T3>T4 T3>T5 T5>T6 T6>T3 T7>T6");
}

/// The same nodes, with every arrow turned around.
inline Graph turned_around(const Graph& g) {
    Graph r;
    for (int v = 0; v < g.size(); ++v) r.node(g.name(v));
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v)) r.arrow(a.to, v, a.cost);
    return r;
}

// ---------------------------------------------------------------- breadth first: the oldest node next

/// The nodes in the order in which they were taken, the number of steps to each node (-1: not reachable),
/// and the node from which it was found.
struct Waves {
    std::vector<int> order, steps, parent;
};
inline Waves breadth_first(const Graph& g, const std::vector<int>& starts) {
    Waves w{{}, std::vector<int>(g.size(), -1), std::vector<int>(g.size(), -1)};
    for (const int s : starts) {
        w.steps[s] = 0;
        w.order.push_back(s);
    }
    for (std::size_t i = 0; i < w.order.size(); ++i) {  // the list grows while we walk along it: it is the queue
        const int v = w.order[i];
        for (const Arrow& a : g.from(v))
            if (w.steps[a.to] < 0) {
                w.steps[a.to] = w.steps[v] + 1;
                w.parent[a.to] = v;
                w.order.push_back(a.to);
            }
    }
    return w;
}

// ---------------------------------------------------------------- depth first: the newest node next

/// One move of a depth-first search.
struct Move {
    enum Kind { Enter, Leave, Finished, Circle } kind;
    int from, to;  ///< Enter: `to` is new. Leave: go back from `from` to `to`. Finished, Circle: what the arrow found.
};
struct Dive {
    std::vector<Move> moves;
    std::vector<int> circle;  ///< the nodes of the first circle in walking order, empty if there is none
};

/// Looks for a circle and stops at the first one. A node is grey while it lies on the current path and black
/// when it is finished. An arrow to a grey node closes a circle. An arrow to a black node does not: it is
/// only a second way to a place that is known already.
inline Dive depth_first(const Graph& g) {
    enum Colour { White, Grey, Black };
    std::vector<Colour> colour(g.size(), White);
    std::vector<int> path;
    Dive d;
    const std::function<bool(int, int)> visit = [&](int v, int from) {
        colour[v] = Grey;
        path.push_back(v);
        d.moves.push_back({Move::Enter, from, v});
        for (const Arrow& a : g.from(v)) {
            if (colour[a.to] == Grey) {
                d.moves.push_back({Move::Circle, v, a.to});
                d.circle.assign(std::find(path.begin(), path.end(), a.to), path.end());
                return true;
            }
            if (colour[a.to] == Black)
                d.moves.push_back({Move::Finished, v, a.to});
            else if (visit(a.to, v))
                return true;
        }
        colour[v] = Black;
        path.pop_back();
        d.moves.push_back({Move::Leave, v, from});
        return false;
    };
    for (int v = 0; v < g.size(); ++v)
        if (colour[v] == White && visit(v, -1)) break;
    return d;
}

// ---------------------------------------------------------------- order: a node that waits for nobody next

/// How many arrows end in each node.
inline std::vector<int> arriving(const Graph& g) {
    std::vector<int> n(g.size(), 0);
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v)) ++n[a.to];
    return n;
}

/// An order in which every arrow points forward (Kahn's method): again and again take a node that waits for
/// nobody. If some nodes are missing in the result, there is a circle, and they are on it or behind it.
inline std::vector<int> topological_order(const Graph& g) {
    std::vector<int> waits = arriving(g), order;
    for (int v = 0; v < g.size(); ++v)
        if (waits[v] == 0) order.push_back(v);
    for (std::size_t i = 0; i < order.size(); ++i)
        for (const Arrow& a : g.from(order[i]))
            if (--waits[a.to] == 0) order.push_back(a.to);
    return order;
}

/// The plan in which every job starts as soon as its last input is ready.
struct Plan {
    std::vector<double> start, finish;
    std::vector<int> last_input;  ///< the input that was ready last, -1 if the job has none
    double total = 0;
    std::vector<int> critical;  ///< the critical path, from the first job to the last
};
inline Plan earliest(const Graph& g, const std::vector<double>& minutes) {
    const auto n = static_cast<std::size_t>(g.size());
    Plan p{std::vector<double>(n, 0), std::vector<double>(n, 0), std::vector<int>(n, -1), 0, {}};
    int last = -1;
    const std::vector<int> order = topological_order(g);
    if (order.size() != n) throw std::invalid_argument("jobs that wait for each other in a circle can't be planned");
    for (const int v : order) {
        p.finish[v] = p.start[v] + minutes[v];
        if (last < 0 || p.finish[v] > p.total) {
            last = v;
            p.total = p.finish[v];
        }
        for (const Arrow& a : g.from(v))
            if (p.last_input[a.to] < 0 || p.finish[v] > p.start[a.to]) {
                p.start[a.to] = p.finish[v];
                p.last_input[a.to] = v;
            }
    }
    for (int v = last; v >= 0; v = p.last_input[v]) p.critical.push_back(v);
    std::reverse(p.critical.begin(), p.critical.end());
    return p;
}

/// The jobs of the README (a build on a CI server) and their minutes.
inline Graph build_jobs() {
    return read_graph(
        "checkout lint compile test package deploy checkout>lint checkout>compile compile>test compile>package "
        "lint>deploy test>deploy package>deploy");
}
inline std::vector<double> build_minutes() { return {2, 3, 5, 6, 4, 1}; }

// ---------------------------------------------------------------- shortest: the nearest node next

/// Dijkstra and A*, one step at a time. at_least[v] is a promise: from v to the goal it costs at least this
/// much. Without promises (all 0) this is Dijkstra.
class RouteSearch {
  public:
    RouteSearch(const Graph& g, int from, std::vector<double> at_least = {})
        : g_(g),
          at_least_(std::move(at_least)),
          best_(g.size(), NO_WAY),
          parent_(g.size(), -1),
          done_(g.size(), false) {
        if (at_least_.empty()) at_least_.assign(best_.size(), 0);
        best_[from] = 0;
        queue_.push({at_least_[from], from});
    }

    /// Takes the most promising node out of the queue and shortens the ways to its neighbours. Returns the
    /// node, or -1 when nothing waits any more.
    int step() {
        while (!queue_.empty()) {
            const auto [promise, v] = queue_.top();
            queue_.pop();
            if (promise > best_[v] + at_least_[v]) continue;  // an old entry: a better way to v came later
            done_[v] = true;
            for (const Arrow& a : g_.from(v)) {
                const double way = best_[v] + a.cost;
                if (way >= best_[a.to]) continue;
                best_[a.to] = way;
                parent_[a.to] = v;
                done_[a.to] = false;
                queue_.push({way + at_least_[a.to], a.to});
            }
            return v;
        }
        return -1;
    }

    double best(int v) const { return best_[v]; }
    double promise(int v) const { return best_[v] + at_least_[v]; }
    bool done(int v) const { return done_[v]; }
    std::vector<int> path(int to) const {
        std::vector<int> p;
        for (int v = to; v >= 0; v = parent_[v]) p.push_back(v);
        std::reverse(p.begin(), p.end());
        return p;
    }

  private:
    using Entry = std::pair<double, int>;
    const Graph& g_;
    std::vector<double> at_least_, best_;
    std::vector<int> parent_;
    std::vector<bool> done_;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue_;  // the smallest first
};

struct Route {
    double cost = NO_WAY;
    std::vector<int> path, taken;  ///< taken: the nodes in the order in which they left the queue
};
inline Route fastest(const Graph& g, int from, int to, const std::vector<double>& at_least = {}) {
    RouteSearch search(g, from, at_least);
    Route r;
    for (int v = search.step(); v >= 0; v = search.step()) {
        r.taken.push_back(v);
        if (v == to) {
            r.cost = search.best(to);
            r.path = search.path(to);
            break;
        }
    }
    return r;
}

// ---------------------------------------------------------------- two larger graphs to play with

/// n nodes in a ring, each linked with its `near_links` nearest nodes on both sides, plus some long links
/// between random nodes.
inline Graph ring(int n, int near_links, int long_links, lab::Random& rng) {
    Graph g(n);
    for (int v = 0; v < n; ++v)
        for (int k = 1; k <= near_links; ++k) g.road(v, (v + k) % n);
    for (int k = 0; k < long_links; ++k) {
        const int a = static_cast<int>(rng.below(n)), b = static_cast<int>(rng.below(n - 1));
        g.road(a, b < a ? b : b + 1);
    }
    return g;
}

/// A made-up city: width × height crossings, every road takes between 1 and `slowest` minutes, and a river
/// flows from the top to the bottom. It can only be crossed on the bridges.
struct City {
    int width = 0, height = 0;
    Graph roads;
    std::vector<bool> water;

    int at(int x, int y) const { return y * width + x; }
    /// Every road takes at least 1 minute, so |dx| + |dy| minutes are never too much. The factor makes the
    /// guess worse (below 1) or too bold (above 1).
    std::vector<double> guess(int to, double factor) const {
        std::vector<double> h(roads.size(), 0);
        for (int v = 0; v < roads.size(); ++v)
            h[v] = factor * (std::abs(v % width - to % width) + std::abs(v / width - to / width));
        return h;
    }
};
inline City made_up_city(int width, int height, int bridges, double slowest, i64 seed) {
    City c{width, height, Graph(width * height), std::vector<bool>(static_cast<std::size_t>(width) * height, false)};
    lab::Random rng(seed);
    std::vector<int> rows(height);
    std::iota(rows.begin(), rows.end(), 0);
    rng.shuffle(rows);
    int x = width / 2;
    for (int y = 0; y < height; ++y) {
        const bool bridge = std::find(rows.begin(), rows.begin() + std::min(bridges, height), y) !=
                            rows.begin() + std::min(bridges, height);
        for (int k = 0; k < 2; ++k) c.water[c.at(x + k, y)] = !bridge;
        x = std::clamp(x + static_cast<int>(rng.randint(-1, 1)), 2, width - 4);
    }
    for (int y = 0; y < height; ++y)
        for (int i = 0; i < width; ++i) {
            const int v = c.at(i, y);
            if (i + 1 < width && !c.water[v] && !c.water[v + 1]) c.roads.road(v, v + 1, rng.uniform(1, slowest));
            if (y + 1 < height && !c.water[v] && !c.water[v + width])
                c.roads.road(v, v + width, rng.uniform(1, slowest));
        }
    return c;
}

}  // namespace graphs
