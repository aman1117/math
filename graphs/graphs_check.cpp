/// Checks every formula and every number of graphs/README.md: by hand, by trying all cases of a small
/// graph, or against a slow method that is easy to trust.
///
///     ./run graphs/graphs_check
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <numeric>
#include <regex>
#include <set>

#include "common/check.hpp"
#include "common/hash.hpp"
#include "common/random.hpp"
#include "graphs/graph.hpp"
#include "graphs/machines.hpp"
#include "graphs/problems.hpp"
#include "graphs/trees.hpp"

using namespace lab;
using namespace graphs;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool has(const std::vector<int>& list, int v) { return std::find(list.begin(), list.end(), v) != list.end(); }
int integer(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }

/// n nodes; each of the possible arrows exists with the given probability and costs 1 to 9.
Graph random_graph(int n, double chance, Random& rng) {
    Graph g(n);
    for (int a = 0; a < n; ++a)
        for (int b = 0; b < n; ++b)
            if (a != b && rng.random() < chance) g.arrow(a, b, integer(rng, 1, 9));
    return g;
}

using Table = std::vector<std::vector<double>>;

/// The cheapest way between all pairs by trying every node as a stop in between (Floyd and Warshall): slow
/// and hard to get wrong. closed = true counts only ways with at least one arrow, so t[v][v] is a circle.
Table all_pairs(const Graph& g, bool count_steps, bool closed) {
    const auto n = static_cast<std::size_t>(g.size());
    Table t(n, std::vector<double>(n, NO_WAY));
    for (std::size_t v = 0; v < n; ++v) {
        if (!closed) t[v][v] = 0;
        for (const Arrow& a : g.from(static_cast<int>(v))) t[v][a.to] = std::min(t[v][a.to], count_steps ? 1 : a.cost);
    }
    for (std::size_t k = 0; k < n; ++k)
        for (std::size_t a = 0; a < n; ++a)
            for (std::size_t b = 0; b < n; ++b) t[a][b] = std::min(t[a][b], t[a][k] + t[k][b]);
    return t;
}
bool has_circle(const Graph& g) {
    const Table t = all_pairs(g, true, true);
    for (std::size_t v = 0; v < t.size(); ++v)
        if (t[v][v] < NO_WAY) return true;
    return false;
}

/// Every way from a to b that visits no node twice, with its cost.
std::vector<std::pair<std::vector<int>, double>> all_ways(const Graph& g, int a, int b) {
    std::vector<std::pair<std::vector<int>, double>> out;
    std::vector<int> path = {a};
    const std::function<void(double)> walk = [&](double cost) {
        if (path.back() == b) {
            out.push_back({path, cost});
            return;
        }
        for (const Arrow& e : g.from(path.back())) {
            if (has(path, e.to)) continue;
            path.push_back(e.to);
            walk(cost + e.cost);
            path.pop_back();
        }
    };
    walk(0);
    return out;
}

/// Everybody who can finish: again and again somebody who waits for nobody is done and disappears.
std::vector<int> finishers(const Graph& waits_for) { return topological_order(turned_around(waits_for)); }
std::string stuck(const Graph& g) {
    const std::vector<int> done = finishers(g);
    std::vector<int> rest;
    for (int v = 0; v < g.size(); ++v)
        if (!has(done, v)) rest.push_back(v);
    return g.name(rest);
}
Graph without(const Graph& g, const std::vector<int>& gone) {
    Graph r;
    for (int v = 0; v < g.size(); ++v) r.node(g.name(v));
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v))
            if (!has(gone, v) && !has(gone, a.to)) r.arrow(v, a.to, a.cost);
    return r;
}

// ---------------------------------------------------------------- 1. nodes, edges and degrees

void degrees(Checks& checks, Random& rng) {
    checks.section("1. Nodes, edges and degrees");
    const Graph g = road_map();
    std::vector<int> degree;
    for (int v = 0; v < g.size(); ++v) degree.push_back(static_cast<int>(g.from(v).size()));
    checks.report(
        "the map: 7 places, 9 roads, degrees 3 3 3 3 3 1 2 with the sum 18; 31 of 49 cells are empty",
        g.size() == 7 && g.arrows() == 18 && degree == std::vector<int>{3, 3, 3, 3, 3, 1, 2} && 49 - 18 == 31);
    bool sums = true;
    for (int run = 0; run < 200; ++run) {
        const Graph r = random_graph(12, 0.3, rng);
        const std::vector<int> in = arriving(r);
        i64 out = 0;
        for (int v = 0; v < r.size(); ++v) out += static_cast<i64>(r.from(v).size());
        sums &= out == r.arrows() && std::accumulate(in.begin(), in.end(), i64{0}) == r.arrows();
    }
    checks.report("arrows that leave = arrows that arrive = all arrows (200 random graphs)", sums);
    const double lists = 1.1e9 * 12 + 500e6 * 12, cells = 500e6 * 500e6;
    checks.report("the world: 2.2 roads per crossing, 13.2 + 6 = 19 GB as lists",
                  near(1.1e9 / 500e6, 2.2) && near(lists / 1e9, 19.2) && near(1.1e9 * 12 / 1e9, 13.2));
    checks.report("as a table: 2.5 · 10^17 cells, 31 million GB with one bit per cell",
                  near(cells, 2.5e17) && near(cells / 8 / 1e9 / 1e6, 31.25));

    const Table steps = all_pairs(g, true, false);
    double most = 0;
    std::string who;
    for (int a = 0; a < 7; ++a)
        for (int b = 0; b < 7; ++b)
            if (steps[a][b] > most) {
                most = steps[a][b];
                who = g.name(a) + g.name(b);
            }
    checks.report("S to T: 3 steps; the diameter is 4, between E and T",
                  steps[0][6] == 3 && most == 4 && (who == "ET" || who == "TE"));
    int components = 0;
    std::vector<bool> known(7, false);
    const Graph cut_off = read_graph("S A B C D E T S-A S-B A-B A-C B-D C-D C-T D-T");
    for (int v = 0; v < 7; ++v) {
        if (known[v]) continue;
        ++components;
        for (const int u : breadth_first(cut_off, {v}).order) known[u] = true;
    }
    checks.report("without the road S–E the map has 2 components; a complete map has 21 roads",
                  components == 2 && 7 * 6 / 2 == 21);
    std::string between;
    const std::set<std::string> left = {"S", "E", "A", "B"};
    for (int v = 0; v < 7; ++v)
        for (const Arrow& a : g.from(v))
            if (left.count(g.name(v)) && !left.count(g.name(a.to))) between += g.name(v) + g.name(a.to) + " ";
    checks.report("only A–C and B–D join the left and the right part", between == "AC BD ");
    int sorted_cut = 0, mixed_cut = 0;
    for (int i = 0; i < 128; ++i) {
        sorted_cut += (i < 64) != ((i + 1) % 128 < 64);
        mixed_cut += (i % 2) != ((i + 1) % 128 % 2);
    }
    checks.report("a ring of 128 machines in 2 data centres: 2 links cross if sorted, 128 if they alternate",
                  sorted_cut == 2 && mixed_cut == 128);

    Graph small(24);
    for (int v = 0; v < 24; ++v) small.road(v, (v + 1) % 24);
    const int before = breadth_first(small, {0}).steps[12];
    for (const auto& [a, b] : std::vector<std::pair<int, int>>{{1, 9}, {4, 17}, {7, 21}, {10, 14}, {2, 19}})
        small.road(a, b);
    checks.report("the ring of 24: 12 steps, with five long links 5 steps",
                  before == 12 && breadth_first(small, {0}).steps[12] == 5);
    const auto average = [&](int links) {
        double sum = 0;
        for (int run = 0; run < 5; ++run) {
            Random r(run);
            const Graph big = ring(1000, 2, links, r);
            for (int v = 0; v < 1000; ++v)
                for (const int s : breadth_first(big, {v}).steps) sum += s;
        }
        return sum / 5 / 1000 / 999;
    };
    const double none = average(0), hundred = average(100);
    checks.report("1,000 nodes: 125 steps on average, with 100 long links (5% more) 11",
                  near(none, 125, 1) && near(hundred, 11, 0.5) && near(100 / 2000.0, 0.05),
                  f("{:.1f} and {:.1f}", none, hundred));
    i64 reach = 0, power = 1;
    for (int h = 0; h <= 5; ++h) {
        reach += power;
        power *= 32;
    }
    checks.report("32 links per node: 5 steps reach at most 34.6 million nodes",
                  reach == 34636833 && reach < 100000000);
    const int nodes = 50000;
    Graph wild(nodes);
    std::vector<int> order(nodes);
    std::iota(order.begin(), order.end(), 0);
    for (int k = 0; k < 8; ++k) {  // eight random rings through all nodes: 16 links for everybody
        rng.shuffle(order);
        for (int i = 0; i < nodes; ++i) wild.road(order[i], order[(i + 1) % nodes]);
    }
    const std::vector<int> away = breadth_first(wild, {0}).steps;
    const int farthest = *std::max_element(away.begin(), away.end());
    checks.report("50,000 nodes with 16 random links: at least 4 steps, and the farthest node is 5 away",
                  1 + 16 + 256 + 4096 < nodes && farthest == 5, f("{}", farthest));

    Graph one_way(100);
    for (int v = 1; v < 100; ++v)
        for (int k = 0; k < 4; ++k) one_way.arrow(v, integer(rng, 0, v - 1));
    const Waves w = breadth_first(one_way, {30});
    checks.report("links only to older nodes: from node 30 no newer node can be reached",
                  std::all_of(w.order.begin(), w.order.end(), [](int v) { return v <= 30; }));
    const auto regular = [](int n, int k) {  // is there a graph with n nodes that all have the degree k? Try all graphs
        std::vector<std::pair<int, int>> pairs;
        for (int a = 0; a < n; ++a)
            for (int b = a + 1; b < n; ++b) pairs.push_back({a, b});
        for (unsigned set = 0; set < (1u << pairs.size()); ++set) {
            std::vector<int> d(n, 0);
            for (std::size_t i = 0; i < pairs.size(); ++i)
                if (set >> i & 1u) {
                    ++d[pairs[i].first];
                    ++d[pairs[i].second];
                }
            if (std::all_of(d.begin(), d.end(), [k](int x) { return x == k; })) return true;
        }
        return false;
    };
    checks.report(
        "3 cables for everybody: impossible with 5 servers, possible with 6 (all graphs tried); 9 · 3 = 27 is odd",
        !regular(5, 3) && regular(6, 3) && 9 * 3 % 2 == 1);
    Graph ten(10);
    for (int v = 0; v < 10; ++v) ten.road(v, (v + 1) % 10);
    for (int v = 0; v < 5; ++v) ten.road(v, v + 5);
    checks.report("10 servers with 3 cables each: 15 cables",
                  ten.arrows() == 30 && ten.from(0).size() == 3 && ten.from(9).size() == 3);
    checks.report("100 million lists of 32 numbers with 4 bytes: 12.8 GB", near(1e8 * 32 * 4 / 1e9, 12.8));
}

// ---------------------------------------------------------------- 2. trees

/// The smallest B-tree that shows the idea: at most 4 children per node, and a full node is split.
struct BTree {
    struct Node {
        std::vector<int> keys;
        std::vector<std::unique_ptr<Node>> children;
    };
    std::unique_ptr<Node> root = std::make_unique<Node>();

    static void split(Node& parent, std::size_t i) {
        Node& full = *parent.children[i];
        auto right = std::make_unique<Node>();
        const int middle = full.keys[1];
        right->keys.assign(full.keys.begin() + 2, full.keys.end());
        full.keys.resize(1);
        if (!full.children.empty()) {
            for (std::size_t k = 2; k < 4; ++k) right->children.push_back(std::move(full.children[k]));
            full.children.resize(2);
        }
        parent.keys.insert(parent.keys.begin() + static_cast<std::ptrdiff_t>(i), middle);
        parent.children.insert(parent.children.begin() + static_cast<std::ptrdiff_t>(i) + 1, std::move(right));
    }
    void add(int key) {
        if (root->keys.size() == 3) {  // the root is full: a new root on top
            auto top = std::make_unique<Node>();
            top->children.push_back(std::move(root));
            root = std::move(top);
            split(*root, 0);
        }
        Node* v = root.get();
        while (!v->children.empty()) {
            auto i = static_cast<std::size_t>(std::upper_bound(v->keys.begin(), v->keys.end(), key) - v->keys.begin());
            if (v->children[i]->keys.size() == 3) {
                split(*v, i);
                i += key > v->keys[i];
            }
            v = v->children[i].get();
        }
        v->keys.insert(std::upper_bound(v->keys.begin(), v->keys.end(), key), key);
    }
    std::set<int> leaf_depths() const {
        std::set<int> depths;
        const std::function<void(const Node&, int)> walk = [&](const Node& v, int depth) {
            if (v.children.empty()) depths.insert(depth);
            for (const auto& c : v.children) walk(*c, depth + 1);
        };
        walk(*root, 0);
        return depths;
    }
};

/// Depth of the deepest key in a simple search tree without any balancing.
int search_tree_depth(const std::vector<int>& keys) {
    std::vector<std::array<int, 2>> child;
    std::vector<int> value;
    int deepest = 0;
    for (const int key : keys) {
        child.push_back({-1, -1});
        value.push_back(key);
        const int fresh = static_cast<int>(value.size()) - 1;
        for (int v = 0, depth = 0; v != fresh;) {
            int& next = child[v][key > value[v]];
            if (next < 0) next = fresh;
            v = next;
            deepest = std::max(deepest, ++depth);
        }
    }
    return deepest;
}

int levels(double n, double b) {  // the smallest D with b^D ≥ n, without a logarithm
    int d = 0;
    for (double leaves = 1; leaves < n; leaves *= b) ++d;
    return d;
}

void trees(Checks& checks, Random& rng) {
    checks.section("2. Trees");
    const std::vector<std::string> names = {"ana", "ben", "cem", "dia", "eva", "fay", "gil", "hal"};
    std::vector<std::string> mine, yours;
    for (int i = 0; i < 8; ++i) mine.push_back(names[i] + " has " + std::to_string(10 * (i + 1)));
    yours = mine;
    yours[5] = "fay has 61";
    const HashTree a(mine), b(yours);
    const Comparison c = compare(a, b);
    checks.report("8 values, one is wrong: 1 + 2 + 2 + 2 = 7 hashes find it",
                  c.hashes == 7 && c.leaves == std::vector<int>{5});
    const auto digits = [](const std::string& h) { return hex(h).substr(0, 4); };
    const std::vector<std::string> siblings = a.proof(5);
    checks.report("the root is 5881; the siblings of \"fay has 60\" are 2f0c, a1af and 0164",
                  digits(a.root()) == "5881" && siblings.size() == 3 && digits(siblings[0]) == "2f0c" &&
                      digits(siblings[1]) == "a1af" && digits(siblings[2]) == "0164");
    bool proofs = true;
    for (int i = 0; i < 8; ++i)
        proofs &= root_from(mine[i], i, a.proof(i)) == a.root() && root_from(mine[i] + "0", i, a.proof(i)) != a.root();
    checks.report("three siblings lead from a value to the root, and from a wrong value to another one", proofs);
    checks.report("a billion values: 2^30 leaves, 61 hashes, 2 KB",
                  std::pow(2, 29) < 1e9 && std::pow(2, 30) > 1e9 && 1 + 2 * 30 == 61 && near(61 * 32 / 1000.0, 1.952));
    bool exact = true, bound = true;
    for (int run = 0; run < 150; ++run) {
        const int depth = integer(rng, 0, 7), n = 1 << depth, d = integer(rng, 0, std::min(n, 12));
        std::vector<std::string> x(n), y;
        for (std::string& v : x) v = std::to_string(rng.below(1000));
        y = x;
        std::vector<int> wrong;
        for (const i64 i : rng.sample_indices(n, d)) {
            y[i] += "!";
            wrong.push_back(static_cast<int>(i));
        }
        std::sort(wrong.begin(), wrong.end());
        const Comparison r = compare(HashTree(x), HashTree(y));
        exact &= r.leaves == wrong;
        bound &= r.hashes <= 1 + 2 * d * depth;
    }
    checks.report("two copies: exactly the wrong values are found, with at most 1 + 2dD hashes (150 random pairs)",
                  exact && bound);

    bool full = true;
    for (int base = 2; base <= 5; ++base)
        for (int depth = 0; depth <= 5; ++depth) {
            i64 level = 1;
            for (int k = 0; k < depth; ++k) level *= base;
            full &= near(static_cast<double>(level), std::pow(base, depth)) &&
                    levels(static_cast<double>(level), base) == depth &&
                    (depth == 0 || levels(static_cast<double>(level) + 1, base) == depth + 1);
        }
    checks.report("b children and depth D: b^D leaves; one leaf more needs one level more", full);
    bool forks = true, block = true, edges = true;
    for (int run = 0; run < 300; ++run) {  // grow a tree in which every inner node has 2 to 4 children
        std::vector<std::vector<int>> children(1);
        for (int grow = integer(rng, 0, 12); grow > 0; --grow) {
            std::vector<int> leaves;
            for (std::size_t v = 0; v < children.size(); ++v)
                if (children[v].empty()) leaves.push_back(static_cast<int>(v));
            const int v = rng.choice(leaves);
            for (int k = integer(rng, 2, 4); k > 0; --k) {
                children[v].push_back(static_cast<int>(children.size()));
                children.emplace_back();
            }
        }
        std::size_t n = 0, e = 0;
        for (const auto& list : children) {
            n += list.empty();
            e += list.size();
        }
        forks &= children.size() <= 2 * n - 1;
        edges &= e == children.size() - 1;
        std::vector<int> order, size(children.size(), 1);  // parent first: everything below v follows directly after v
        const std::function<void(int)> walk = [&](int v) {
            const std::size_t at = order.size();
            order.push_back(v);
            for (const int k : children[v]) {
                walk(k);
                size[v] += size[k];
            }
            block &= order.size() - at == static_cast<std::size_t>(size[v]);
        };
        walk(0);
    }
    checks.report(
        "inner nodes with at least 2 children: at most 2n − 1 nodes for n leaves, and nodes − 1 edges (300 random "
        "trees)",
        forks && edges);
    checks.report("parent first: everything below a node stands in one block directly after it", block);
    checks.report("10 million leaves: 24, 6, 4 and 3 levels above them for 2, 16, 100 and 500 pointers",
                  levels(1e7, 2) == 24 && levels(1e7, 16) == 6 && levels(1e7, 100) == 4 && levels(1e7, 500) == 3);
    bool same_depth = true;
    for (const bool in_order : {true, false}) {
        std::vector<int> keys(1000);
        std::iota(keys.begin(), keys.end(), 1);
        if (!in_order) rng.shuffle(keys);
        BTree t;
        for (const int k : keys) {
            t.add(k);
            same_depth &= t.leaf_depths().size() == 1;
        }
        same_depth &= *t.leaf_depths().begin() <= 9;  // at least two children per node: 2^9 < 1000 keys
    }
    checks.report("a B-tree has all leaves at one depth after each of 1,000 insertions, sorted or not", same_depth);
    std::vector<int> keys(1000);
    std::iota(keys.begin(), keys.end(), 1);
    const int chain = search_tree_depth(keys);
    double total = 0;
    for (int run = 0; run < 100; ++run) {
        rng.shuffle(keys);
        total += search_tree_depth(keys);
    }
    checks.report("a simple search tree: depth 999 for sorted input, about 21 in random order",
                  chain == 999 && near(total / 100, 21, 1), f("{:.1f}", total / 100));

    const std::vector<std::string> words = {"car", "card", "care", "cat", "data", "date"};
    const PrefixTree t(words);
    int visited = 0;
    t.find("car", &visited);
    checks.report("six words: 12 nodes, 9 after merging the chains; \"car\" visits 3 nodes and finds 3 words",
                  t.nodes().size() == 12 && t.compressed_size() == 9 && visited == 3 &&
                      t.words("car") == std::vector<std::string>{"car", "card", "care"});
    bool small = true, found = true, best = true;
    for (int run = 0; run < 150; ++run) {
        std::set<std::string> set;
        for (int k = integer(rng, 1, 40); k > 0; --k) {
            std::string w;
            for (int len = integer(rng, 1, 7); len > 0; --len) w += rng.choice("abc");
            set.insert(w);
        }
        const std::vector<std::string> list(set.begin(), set.end());
        const PrefixTree p(list);
        small &= p.compressed_size() <= 2 * static_cast<int>(list.size());
        std::vector<std::string> expected;
        const std::string start = list[0].substr(0, 1);
        for (const std::string& w : list)
            if (w.starts_with(start)) expected.push_back(w);
        found &= p.words(start) == expected;
        // The two best words below every node, computed from the children; the score of a word is its hash.
        const std::function<std::vector<std::pair<u32, std::string>>(int)> top = [&](int v) {
            std::vector<std::pair<u32, std::string>> all;
            const auto& node = p.nodes()[v];
            if (node.is_word) all.push_back({crc32(node.text), node.text});
            for (const auto& [letter, child] : node.children)
                for (const auto& entry : top(child)) all.push_back(entry);
            std::sort(all.rbegin(), all.rend());
            if (all.size() > 2) all.resize(2);
            return all;
        };
        std::vector<std::pair<u32, std::string>> brute;
        for (const std::string& w : list) brute.push_back({crc32(w), w});
        std::sort(brute.rbegin(), brute.rend());
        if (brute.size() > 2) brute.resize(2);
        best &= top(0) == brute;
    }
    checks.report("n words: at most 2n nodes after merging, and a look-up finds all words with this beginning",
                  small && found);
    checks.report("children first: the best words of a node come from the lists of its children", best);
    bool log2 = true;
    for (int n = 1; n <= 300; ++n) {
        int longest = 0;
        for (int i = 0; i < n; ++i) longest = std::max(longest, proof_length(i, n));
        log2 &= longest == levels(n, 2);
    }
    checks.report("the longest proof in a list of n values has ⌈log2 n⌉ hashes (all n up to 300), 20 for a million",
                  log2 && proof_length(0, 1000000) == 20 && levels(1e6, 2) == 20);
    double hit = 0;
    for (int run = 0; run < 20; ++run) {
        std::set<i64> leaves;
        for (int k = 0; k < 3000; ++k) leaves.insert(rng.below(1024));
        hit += static_cast<double>(leaves.size()) / 1024 / 20;
    }
    checks.report("3,000 random changes in 1,024 leaves: almost every leaf is red", hit > 0.93, f("{:.0%}", hit));
    checks.report("100,000 viewers, 50 streams per server: 3 steps, 2,000 + 40 + 1 = 2,041 servers",
                  levels(100000, 50) == 3 && 100000 / 50 == 2000 && 2000 / 50 == 40 && 2000 + 40 + 1 == 2041);
}

// ---------------------------------------------------------------- 3. reachability and cycles

/// Transactions take their locks one by one in the given order, in random turns. Returns true if some of
/// them end up waiting for each other.
bool runs_into_deadlock(const std::vector<std::vector<int>>& wanted, int locks, Random& rng) {
    std::vector<int> owner(locks, -1), at(wanted.size(), 0);
    while (true) {
        std::vector<int> ready;
        bool all_done = true;
        for (std::size_t x = 0; x < wanted.size(); ++x) {
            if (at[x] > static_cast<int>(wanted[x].size())) continue;  // committed
            all_done = false;
            if (at[x] == static_cast<int>(wanted[x].size()) || owner[wanted[x][at[x]]] < 0)
                ready.push_back(static_cast<int>(x));
        }
        if (all_done) return false;
        if (ready.empty()) return true;
        const int x = rng.choice(ready);
        if (at[x] == static_cast<int>(wanted[x].size())) {  // it has everything: commit and release
            for (const int lock : wanted[x]) owner[lock] = -1;
        } else {
            owner[wanted[x][at[x]]] = x;
        }
        ++at[x];
    }
}

void reachability(Checks& checks, Random& rng) {
    checks.section("3. Reachability and cycles");
    const Graph blocks = memory_blocks();
    const Waves w = breadth_first(blocks, {0});
    const std::vector<int> count = arriving(blocks);
    checks.report("from A: A, B, C, D, E in 0, 1, 1, 2, 3 steps; F and G are not reached, but each has one pointer",
                  blocks.name(w.order) == "A B C D E" && w.steps == std::vector<int>{0, 1, 1, 2, 3, -1, -1} &&
                      count[5] == 1 && count[6] == 1);
    bool same = true, once = true, in_line = true;
    for (int run = 0; run < 200; ++run) {
        const Graph g = random_graph(integer(rng, 1, 14), rng.uniform(0.02, 0.3), rng);
        const Table t = all_pairs(g, true, false);
        for (int s = 0; s < g.size(); ++s) {
            const Waves r = breadth_first(g, {s});
            for (int v = 0; v < g.size(); ++v) same &= r.steps[v] < 0 ? t[s][v] == NO_WAY : t[s][v] == r.steps[v];
            once &= std::set<int>(r.order.begin(), r.order.end()).size() == r.order.size();
            for (std::size_t i = 1; i < r.order.size(); ++i) in_line &= r.steps[r.order[i - 1]] <= r.steps[r.order[i]];
        }
    }
    checks.report(
        "breadth first finds exactly what can be reached, with the smallest number of steps, and every node once (200 "
        "random graphs)",
        same && once);
    checks.report("the waiting line is always sorted: near nodes are taken before far ones", in_line);

    const Graph waits = waiting_transactions();
    const Dive d = depth_first(waits);
    checks.report("the deadlock: T3, T5, T6; T1 and T7 are stuck behind it; T2 and T4 finish",
                  waits.name(d.circle) == "T3 T5 T6" && stuck(waits) == "T1 T3 T5 T6 T7");
    bool one_is_enough = true;
    for (const int victim : d.circle) one_is_enough &= stuck(without(waits, {victim})).empty();
    checks.report("cancel any one of the three, and all others finish; cancelling T1 or T7 does not help",
                  one_is_enough && !stuck(without(waits, {0})).empty() && !stuck(without(waits, {6})).empty());
    int with_circle = 0;
    bool right = true;
    for (int run = 0; run < 400; ++run) {
        const Graph g = random_graph(integer(rng, 1, 10), rng.uniform(0.02, 0.25), rng);
        const std::vector<int> circle = depth_first(g).circle;
        const bool truth = has_circle(g);
        with_circle += truth;
        right &= circle.empty() != truth;
        for (std::size_t i = 0; i < circle.size(); ++i) {  // is it really a circle of arrows?
            const auto& out = g.from(circle[i]);
            right &= std::any_of(out.begin(), out.end(),
                                 [&](const Arrow& a) { return a.to == circle[(i + 1) % circle.size()]; });
        }
    }
    checks.report("depth first finds a circle exactly when there is one (400 random graphs)",
                  right && with_circle > 50 && with_circle < 350, f("{} with a circle", with_circle));
    const Graph two_ways = read_graph("T1>T2 T1>T3 T2>T4 T3>T4");
    std::set<int> seen;
    bool false_alarm = false;
    const std::function<void(int)> naive = [&](int v) {  // one mark only: "seen"
        if (!seen.insert(v).second) {
            false_alarm = true;
            return;
        }
        for (const Arrow& a : two_ways.from(v)) naive(a.to);
    };
    naive(0);
    checks.report("two ways to T4 are no circle, but a search with a single mark reports one",
                  false_alarm && depth_first(two_ways).circle.empty());
    int sorted_order = 0, any_order = 0;
    for (int run = 0; run < 1500; ++run) {
        std::vector<std::vector<int>> wanted(5);
        for (auto& list : wanted)
            for (const i64 lock : rng.sample_indices(6, 3)) list.push_back(static_cast<int>(lock));
        any_order += runs_into_deadlock(wanted, 6, rng);
        for (auto& list : wanted) std::sort(list.begin(), list.end());
        sorted_order += runs_into_deadlock(wanted, 6, rng);
    }
    checks.report("5 transactions with 3 of 6 locks, 1,500 runs: no deadlock in increasing order",
                  sorted_order == 0 && any_order > 100, f("{} deadlocks in any order", any_order));
    const Graph exercise = read_graph("P Q R S U V P>Q Q>R Q>S S>U U>Q V>R");
    checks.report("Your turn: the circle Q, S, U; R and V finish; P is stuck, and cancelling P does not help",
                  exercise.name(depth_first(exercise).circle) == "Q S U" && stuck(exercise) == "P Q S U" &&
                      exercise.name(finishers(exercise)) == "R V" && stuck(without(exercise, {1})).empty() &&
                      stuck(without(exercise, {0})) == "Q S U");
}

// ---------------------------------------------------------------- 4. DAGs, topological order, critical path

bool respects(const Graph& g, const std::vector<int>& order) {
    std::vector<int> place(g.size(), -1);
    for (std::size_t i = 0; i < order.size(); ++i) place[order[i]] = static_cast<int>(i);
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v))
            if (place[v] >= place[a.to]) return false;
    return true;
}

void orders_and_critical_path(Checks& checks, Random& rng) {
    checks.section("4. DAGs, topological order and the critical path");
    const Graph g = build_jobs();
    const std::vector<double> minutes = build_minutes();
    checks.report("the jobs: checkout, lint, compile, test, package, deploy is a right order; together 21 minutes",
                  g.name(topological_order(g)) == "checkout lint compile test package deploy" &&
                      respects(g, topological_order(g)) &&
                      near(std::accumulate(minutes.begin(), minutes.end(), 0.0), 21));
    int right_orders = 0;
    std::vector<int> order(6);
    std::iota(order.begin(), order.end(), 0);
    do right_orders += respects(g, order);
    while (std::next_permutation(order.begin(), order.end()));
    checks.report("there are several right orders", right_orders > 1, f("{} of 720", right_orders));
    const Plan p = earliest(g, minutes);
    checks.report("start 0 2 2 7 7 13, end 2 5 7 13 11 14: the build takes 14 minutes",
                  p.start == std::vector<double>{0, 2, 2, 7, 7, 13} &&
                      p.finish == std::vector<double>{2, 5, 7, 13, 11, 14} && p.total == 14);
    checks.report("the critical path is checkout, compile, test, deploy",
                  g.name(p.critical) == "checkout compile test deploy");
    const auto total_with = [&](int job, double time) {
        std::vector<double> m = minutes;
        m[job] = time;
        return earliest(g, m).total;
    };
    checks.report("lint may take 8 minutes longer, not 9; a faster lint gains nothing",
                  total_with(1, 11) == 14 && total_with(1, 12) == 15 && total_with(1, 0) == 14);
    checks.report("tests in 2 minutes instead of 6: the build takes 12 minutes", total_with(3, 2) == 12);
    bool iff = true, longest = true;
    int acyclic = 0;
    for (int run = 0; run < 300; ++run) {
        const Graph r = random_graph(integer(rng, 1, 6), rng.uniform(0.05, 0.5), rng);
        std::vector<int> all(r.size());
        std::iota(all.begin(), all.end(), 0);
        bool exists = false;
        do exists |= respects(r, all);
        while (!exists && std::next_permutation(all.begin(), all.end()));
        const std::vector<int> found = topological_order(r);
        const bool complete = found.size() == static_cast<std::size_t>(r.size());
        iff &= exists == !has_circle(r) && complete == exists && (!complete || respects(r, found));
        if (!exists) continue;
        ++acyclic;
        std::vector<double> times(r.size());
        for (double& t : times) t = integer(rng, 1, 9);
        double most = 0;  // the longest path, by walking along every path
        const std::function<void(int, double)> walk = [&](int v, double sum) {
            most = std::max(most, sum + times[v]);
            for (const Arrow& a : r.from(v)) walk(a.to, sum + times[v]);
        };
        for (int v = 0; v < r.size(); ++v) walk(v, 0);
        longest &= earliest(r, times).total == most;
    }
    checks.report(
        "an order exists exactly when there is no circle, and the counting method finds it (300 graphs, all orders "
        "tried)",
        iff && acyclic > 60 && acyclic < 280, f("{} without a circle", acyclic));
    checks.report("the plan takes exactly as long as the longest path (all paths tried)", longest);

    const double wt = 2, x = 3, b = 1, a = wt * x, c = a + b, L = a * c;
    const auto loss = [&](double w) { return (w * x) * (w * x + b); };
    const double grad_a = c + a, right_w = grad_a * x, early_w = c * x;
    checks.report("the network: a = 6, c = 7, L = 42; a gets 7 + 6 = 13 and w gets 39, not 21",
                  a == 6 && c == 7 && L == 42 && grad_a == 13 && right_w == 39 && early_w == 21 &&
                      near((loss(wt + 1e-5) - loss(wt - 1e-5)) / 2e-5, 39, 1e-5));
    bool sheets = true;
    for (int run = 0; run < 200; ++run) {  // a cell is its own number plus the sum of the cells that it uses
        const int n = integer(rng, 2, 12);
        std::vector<int> cell(n);
        std::iota(cell.begin(), cell.end(), 0);
        rng.shuffle(cell);
        Graph used_by(n);
        for (int i = 0; i < n; ++i)
            for (int k = i + 1; k < n; ++k)
                if (rng.random() < 0.25) used_by.arrow(cell[i], cell[k]);
        const Graph uses = turned_around(used_by);
        std::vector<int> own(n);
        for (int& number : own) number = integer(rng, 1, 9);
        const auto compute = [&](std::vector<int> value, const std::vector<bool>& again) {
            for (const int v : topological_order(used_by)) {
                if (!again[v]) continue;
                value[v] = own[v];
                for (const Arrow& e : uses.from(v)) value[v] += value[e.to];
            }
            return value;
        };
        const std::vector<bool> all(n, true);
        const std::vector<int> before = compute(own, all);
        const int edited = integer(rng, 0, n - 1);
        own[edited] += 5;
        std::vector<bool> reached(n, false);
        for (const int v : breadth_first(used_by, {edited}).order) reached[v] = true;
        sheets &= compute(before, reached) == compute(before, all);
    }
    checks.report(
        "a spreadsheet: it is enough to compute the cells again that can be reached from the edited one (200 random "
        "sheets)",
        sheets);
    bool pipeline = true;
    for (int stages = 1; stages <= 6; ++stages)
        for (int pieces = 1; pieces <= 9; ++pieces) {
            Graph grid(stages * pieces);
            for (int s = 0; s < stages; ++s)
                for (int i = 0; i < pieces; ++i) {
                    if (s + 1 < stages) grid.arrow(s * pieces + i, (s + 1) * pieces + i);
                    if (i + 1 < pieces) grid.arrow(s * pieces + i, s * pieces + i + 1);
                }
            pipeline &= earliest(grid, std::vector<double>(grid.size(), 1)).total == pieces + stages - 1;
        }
    checks.report("m pieces and p stages take m + p − 1 steps", pipeline);
    checks.report("the idle part: 2/6 for 3 stages and 4 pieces, 3/11 = 27% for 4 and 8",
                  near((3 - 1) / (4 + 3 - 1.0), 2 / 6.0) && near((4 - 1) / (8 + 4 - 1.0), 0.27, 5e-3));
    const Graph page = read_graph(
        "login recommendations catalogue cart prices build login>recommendations login>catalogue login>cart "
        "recommendations>prices catalogue>prices cart>prices prices>build");
    checks.report("the web page: 62 ms, still 62 with a faster catalogue, 40.5 with faster recommendations",
                  earliest(page, {4, 43, 12, 9, 12, 3}).total == 62 &&
                      earliest(page, {4, 43, 6, 9, 12, 3}).total == 62 &&
                      earliest(page, {4, 21.5, 12, 9, 12, 3}).total == 40.5);
}

// ---------------------------------------------------------------- 5. shortest paths

/// Cheapest cost of giving every row a column of its own: one shortest-path search per row. The arrows
/// back from a column to its row have a negative cost ("undo this pair"), so the method of Bellman and Ford
/// is used.
double assignment(const std::vector<std::vector<double>>& cost) {
    const int n = static_cast<int>(cost.size());
    std::vector<int> row_of(n, -1), column_of(n, -1);
    for (int start = 0; start < n; ++start) {
        std::vector<double> best(2 * n, NO_WAY);
        std::vector<int> parent(2 * n, -1);
        best[start] = 0;
        for (int round = 0; round < 2 * n; ++round)
            for (int r = 0; r < n; ++r)
                for (int c = 0; c < n; ++c) {
                    if (column_of[r] != c && best[r] + cost[r][c] < best[n + c] - 1e-12) {
                        best[n + c] = best[r] + cost[r][c];
                        parent[n + c] = r;
                    }
                    if (column_of[r] == c && best[n + c] - cost[r][c] < best[r] - 1e-12) {
                        best[r] = best[n + c] - cost[r][c];
                        parent[r] = n + c;
                    }
                }
        int end = -1;
        for (int c = 0; c < n; ++c)
            if (row_of[c] < 0 && (end < 0 || best[n + c] < best[end])) end = n + c;
        for (int c = end; c >= 0;) {  // walk back and change the pairs along the way
            const int r = parent[c], before = parent[r];
            row_of[c - n] = r;
            column_of[r] = c - n;
            c = before;
        }
    }
    double sum = 0;
    for (int r = 0; r < n; ++r) sum += cost[r][column_of[r]];
    return sum;
}

void shortest_paths(Checks& checks, Random& rng) {
    checks.section("5. Shortest paths");
    const Graph g = road_map();
    const int S = 0, T = 6;
    const std::vector<double> h = straight_line_to_t();
    const auto ways = all_ways(g, S, T);
    double best = NO_WAY;
    std::multiset<double> short_ones;
    for (const auto& [way, cost] : ways) {
        best = std::min(best, cost);
        if (way.size() == 4) short_ones.insert(cost);
    }
    const Route d = fastest(g, S, T);
    checks.report(
        "the fastest way is S B A C D T with 10 minutes (all ways tried); the ways with 3 roads take 11 and 13",
        best == 10 && d.cost == 10 && g.name(d.path) == "S B A C D T" && short_ones == std::multiset<double>{11, 13},
        f("{} ways", ways.size()));
    checks.report("Dijkstra takes S B E A C D T", g.name(d.taken) == "S B E A C D T");
    RouteSearch steps(g, S);
    std::vector<std::string> history;
    for (int k = 0; k < 7; ++k) {
        steps.step();
        std::string line;
        for (int v = 0; v < 7; ++v) line += steps.best(v) == NO_WAY ? "- " : f("{:g} ", steps.best(v));
        history.push_back(line);
    }
    checks.report(
        "the numbers of every step (order S A B C D E T)",
        history == std::vector<std::string>{"0 4 1 - - 2 - ", "0 3 1 - 8 2 - ", "0 3 1 - 8 2 - ", "0 3 1 6 8 2 - ",
                                            "0 3 1 6 7 2 12 ", "0 3 1 6 7 2 10 ", "0 3 1 6 7 2 10 "});
    const Route a = fastest(g, S, T, h);
    checks.report("A* takes S B A C D T and never E, and finds the same 10 minutes",
                  g.name(a.taken) == "S B A C D T" && a.cost == 10);
    const Table true_cost = all_pairs(g, false, false);
    bool allowed = true, never_negative = true, shifted = true;
    Graph changed(7);
    for (int v = 0; v < 7; ++v) {
        allowed &= h[v] <= true_cost[v][T];
        for (const Arrow& e : g.from(v)) {
            never_negative &= e.cost - (h[v] - h[e.to]) >= 0;
            changed.arrow(v, e.to, e.cost - (h[v] - h[e.to]));
        }
    }
    for (const auto& [way, cost] : ways) {
        double sum = 0;
        for (std::size_t i = 0; i + 1 < way.size(); ++i)
            for (const Arrow& e : changed.from(way[i]))
                if (e.to == way[i + 1]) sum += e.cost;
        shifted &= near(sum, cost - 8);
    }
    checks.report("the straight line is never too large; no new cost is negative; every way changes by −8",
                  allowed && never_negative && shifted);
    checks.report("the new costs: S–B 0, S–E 4; Dijkstra with them takes the places in the order of A*",
                  near(1 - (8 - 7), 0) && near(2 - (8 - 10), 4) && fastest(changed, S, T).taken == a.taken);
    // The places could really lie like this (km), with no road faster than 1 km per minute.
    const std::vector<std::pair<double, double>> at = {{0, 0}, {2, 1}, {0.8, -0.6}, {5, 1}, {5, 0}, {-2, 0}, {8, 0}};
    bool possible = true;
    const auto km = [&](int v, int u) { return std::hypot(at[v].first - at[u].first, at[v].second - at[u].second); };
    for (int v = 0; v < 7; ++v) {
        possible &= std::floor(km(v, T)) == h[v];
        for (const Arrow& e : g.from(v)) possible &= km(v, e.to) <= e.cost + 1e-9;
    }
    checks.report(
        "such a map can exist: every road is long enough, and the straight lines are the table (rounded down)",
        possible);

    bool equal = true, less_work = true, twice_is_fine = true;
    int wrong = 0, taken_twice = 0;
    for (int run = 0; run < 300; ++run) {
        const Graph r = random_graph(12, 0.25, rng);
        const Table t = all_pairs(r, false, false);
        std::vector<double> rest(12), loose(12), bold_guess(12);
        for (int v = 0; v < 12; ++v) {
            rest[v] =
                t[v][11] == NO_WAY ? 1000 : 0.6 * t[v][11];  // consistent, because it is a fixed part of the truth
            loose[v] = t[v][11] == NO_WAY ? 0 : rng.random() * t[v][11];  // never too large, but not consistent
            bold_guess[v] = t[v][11] == NO_WAY ? 0 : 3 * rng.random() * t[v][11];
        }
        const Route plain = fastest(r, 0, 11), star = fastest(r, 0, 11, rest), again = fastest(r, 0, 11, loose),
                    risky = fastest(r, 0, 11, bold_guess);
        equal &= plain.cost == t[0][11] && star.cost == t[0][11];
        less_work &= star.taken.size() <= plain.taken.size();
        twice_is_fine &= again.cost == t[0][11];
        taken_twice += std::set<int>(again.taken.begin(), again.taken.end()).size() < again.taken.size();
        wrong += risky.cost > t[0][11] + 1e-9;
    }
    checks.report("Dijkstra and A* agree with the slow method, and A* never takes more places (300 random graphs)",
                  equal && less_work);
    checks.report("a guess that is never too large, but jumps: always right, although places may be taken twice",
                  twice_is_fine && taken_twice > 0, f("{} runs with a repeat", taken_twice));
    checks.report("a guess that can be too large gives wrong answers", wrong > 10, f("{} of 300", wrong));
    const City city = made_up_city(66, 48, 3, 1.5, 9);
    const int from = city.at(20, 27), to = city.at(60, 20);
    const Route no_guess = fastest(city.roads, from, to), honest = fastest(city.roads, from, to, city.guess(to, 1)),
                bold_one = fastest(city.roads, from, to, city.guess(to, 2));
    checks.report("the city: 2,570 crossings without a guess, 382 with an honest one, the same way",
                  no_guess.taken.size() == 2570 && honest.taken.size() == 382 && near(no_guess.cost, honest.cost),
                  f("{} and {}", no_guess.taken.size(), honest.taken.size()));
    checks.report("with a guess that is twice as large: 114 crossings, but the way is 2.7% too slow",
                  bold_one.taken.size() == 114 && near(bold_one.cost / no_guess.cost - 1, 0.027, 5e-4));

    bool nearest = true;
    for (int run = 0; run < 100; ++run) {  // boxes of 10 × 10 km on a map of 50 × 50 km
        std::vector<std::pair<double, double>> places;
        for (int k = 0; k < 60; ++k) places.push_back({rng.uniform(0, 50), rng.uniform(0, 50)});
        const double x = rng.uniform(0, 50), y = rng.uniform(0, 50);
        using Entry = std::pair<double, int>;  // 0 to 24: a box, from 100 on: a place
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
        for (int box = 0; box < 25; ++box) {
            const double x0 = 10 * (box % 5), y0 = 10 * (box / 5);
            queue.push({std::hypot(std::max({x0 - x, 0.0, x - x0 - 10}), std::max({y0 - y, 0.0, y - y0 - 10})), box});
        }
        std::vector<int> found, truth(60);
        while (found.size() < 5) {
            const auto [distance, what] = queue.top();
            queue.pop();
            if (what >= 100)
                found.push_back(what - 100);
            else
                for (int k = 0; k < 60; ++k)
                    if (static_cast<int>(places[k].first / 10) + 5 * static_cast<int>(places[k].second / 10) == what)
                        queue.push({std::hypot(places[k].first - x, places[k].second - y), 100 + k});
        }
        std::iota(truth.begin(), truth.end(), 0);
        std::sort(truth.begin(), truth.end(), [&](int p, int q) {
            return std::hypot(places[p].first - x, places[p].second - y) <
                   std::hypot(places[q].first - x, places[q].second - y);
        });
        nearest &= std::equal(found.begin(), found.end(), truth.begin());
    }
    checks.report("boxes and places in one queue: the places come out in the order of their distance (100 maps)",
                  nearest);
    checks.report("two words: always the best word 0.30, keeping two beginnings 0.36",
                  near(0.6 * 0.5, 0.30) && near(0.4 * 0.9, 0.36));
    Graph with_shortcut = road_map();
    with_shortcut.road(3, T, 4);
    checks.report(
        "a shortcut C–T with 4 minutes changes no distance, and S to T needs 4 roads instead of 5",
        all_pairs(with_shortcut, false, false) == true_cost && [&] {
            for (const auto& [way, cost] : all_ways(with_shortcut, S, T))
                if (cost == 10 && way.size() == 5) return true;
            return false;
        }());
    bool pairs = true;
    for (int run = 0; run < 200; ++run) {
        const int n = integer(rng, 1, 5);
        std::vector<std::vector<double>> cost(n, std::vector<double>(n));
        for (auto& row : cost)
            for (double& v : row) v = integer(rng, 1, 20);
        std::vector<int> who(n);
        std::iota(who.begin(), who.end(), 0);
        double least = NO_WAY;
        do {
            double sum = 0;
            for (int r = 0; r < n; ++r) sum += cost[r][who[r]];
            least = std::min(least, sum);
        } while (std::next_permutation(who.begin(), who.end()));
        pairs &= near(assignment(cost), least);
    }
    checks.report(
        "Ana and Ben: 1 + 10 = 11, the best pairs 2 + 2 = 4; one shortest path per person finds the best (200 random "
        "tables)",
        near(assignment({{1, 2}, {2, 10}}), 4) && pairs);
    const Graph downhill = read_graph("S A B S>A:2 S>B:3 B>A:-2");
    RouteSearch s(downhill, 0);
    s.step();
    const int second = s.step();
    checks.report("a negative cost: A is taken with 2, but S B A costs 1",
                  downhill.name(second) == "A" && s.best(second) == 2 && all_pairs(downhill, false, false)[0][1] == 1);
    const Graph closed = read_graph("S A B C D E T S-A:4 S-B:1 S-E:2 A-B:2 A-C:3 B-D:7 C-T:6 D-T:3");
    RouteSearch again(closed, 0);
    std::vector<double> final_times(7, 0), t_values;
    for (int v = again.step(); v >= 0; v = again.step()) {
        final_times[v] = again.best(v);
        if (again.best(T) != NO_WAY && (t_values.empty() || t_values.back() != again.best(T)))
            t_values.push_back(again.best(T));
    }
    checks.report("Your turn: S 0, A 3, B 1, C 6, D 8, E 2, and T gets 12 and then 11 through S B D T",
                  final_times == std::vector<double>{0, 3, 1, 6, 8, 2, 11} && t_values == std::vector<double>{12, 11} &&
                      closed.name(again.path(T)) == "S B D T" && fastest(closed, 0, T, h).cost == 11);
}

// ---------------------------------------------------------------- 6. state machines

void state_machines(Checks& checks, Random& rng) {
    checks.section("6. State machines");
    const StepTable m = breaker();
    std::string state = "closed", seen;
    for (const char* e : {"ok", "fail", "ok", "fail", "fail", "time over", "fail", "time over", "ok"}) {
        state = m.after(state, e);
        seen += state + ", ";
    }
    checks.report("the circuit breaker walks through the states of the table",
                  seen == "closed, one failure, closed, one failure, open, half-open, open, half-open, closed, ");
    checks.report("an event without an arrow is refused", !m.allows("open", "ok") && m.after("open", "ok") == "open");
    bool same_future = true;
    for (int run = 0; run < 2000; ++run) {
        const std::vector<std::string> events = {"ok", "fail", "time over"};
        std::vector<std::string> first, second, later;
        for (int k = integer(rng, 0, 8); k > 0; --k) first.push_back(rng.choice(events));
        for (int k = integer(rng, 0, 8); k > 0; --k) second.push_back(rng.choice(events));
        for (int k = integer(rng, 0, 8); k > 0; --k) later.push_back(rng.choice(events));
        if (m.after("closed", first) == m.after("closed", second))
            same_future &= m.after(m.after("closed", first), later) == m.after(m.after("closed", second), later);
    }
    checks.report("same state, same future (2,000 random pairs of histories)", same_future);
    const Graph ladder = read_graph(
        "good warned limited suspended terminated good>warned warned>limited limited>suspended suspended>terminated "
        "good>terminated warned>good limited>warned suspended>limited terminated>good");
    bool way_back = true;
    for (int v = 0; v < ladder.size(); ++v) way_back &= breadth_first(ladder, {v}).steps[0] >= 0;
    checks.report("the steps of punishment: a way back to good from every state", way_back);

    const auto fits = [](const std::string& pattern, const std::string& text) {
        return TextPattern(pattern).all_ways_at_once(text).fits;
    };
    checks.report("the table of signs", fits("a*", "") && fits("a*", "a") && fits("a*", "aaa") && !fits("a*", "b") &&
                                            fits("a+", "aaa") && !fits("a+", "") && fits("a?", "") && fits("a?", "a") &&
                                            !fits("a?", "aa") && fits("a|b", "a") && fits("a|b", "b") &&
                                            !fits("a|b", "ab") && fits(".", "7") && fits(".", "=") &&
                                            !fits(".", "ab") && fits("[a-z]", "k") && !fits("[a-z]", "K"));
    bool machine = true;
    for (int run = 0; run < 2000; ++run) {
        std::string text;
        for (int k = integer(rng, 0, 5); k > 0; --k) text += rng.choice(" ab7");
        std::string at = "Start";  // the diagram "perhaps a space, then at least one letter"
        for (const char c : text)
            at = c >= 'a' && c <= 'z' && at != "Trap" ? "Word" : c == ' ' && at == "Start" ? "Space" : "Trap";
        machine &= (at == "Word") == fits(" ?[a-z]+", text);
    }
    checks.report("the machine for \" ?[a-z]+\" with one step per character is right (2,000 random texts)", machine);
    const std::function<std::string(int)> make = [&](int depth) -> std::string {
        switch (depth <= 0 ? rng.below(2) : rng.below(7)) {
            case 0:
                return "a";
            case 1:
                return rng.below(3) ? "b" : ".";
            case 2:
                return make(depth - 1) + make(depth - 1);
            case 3:
                return "(" + make(depth - 1) + "|" + make(depth - 1) + ")";
            case 4:
                return "(" + make(depth - 1) + ")*";
            case 5:
                return "(" + make(depth - 1) + ")+";
            default:
                return "(" + make(depth - 1) + ")?";
        }
    };
    /// The pattern as a real table: every set of places that can occur is a state with a number.
    struct SetMachine {
        std::vector<std::vector<int>> sets;
        std::vector<std::map<char, int>> next;
        SetMachine(const TextPattern& p, const std::string& letters) : sets{p.start()} {
            std::map<std::vector<int>, int> number = {{p.start(), 0}};
            for (std::size_t i = 0; i < sets.size(); ++i) {
                next.emplace_back();
                for (const char c : letters) {
                    const std::vector<int> to = p.next(sets[i], c);
                    const auto [it, is_new] = number.try_emplace(to, static_cast<int>(sets.size()));
                    if (is_new) sets.push_back(to);
                    next[i][c] = it->second;
                }
            }
        }
    };
    bool agree = true, limit = true, tables = true;
    std::size_t most_sets = 0;
    for (int run = 0; run < 150; ++run) {
        const std::string pattern = make(3);
        const TextPattern p(pattern);
        const std::regex reference(pattern);
        const SetMachine table(p, "ab");
        tables &= static_cast<double>(table.sets.size()) <= std::pow(2, p.size());
        most_sets = std::max(most_sets, table.sets.size());
        for (int k = 0; k < 10; ++k) {
            std::string text;
            for (int n = integer(rng, 0, 7); n > 0; --n) text += rng.choice("ab");
            const auto slow = p.one_way_after_the_other(text, false), marked = p.one_way_after_the_other(text, true),
                       wave = p.all_ways_at_once(text);
            const bool truth = std::regex_match(text, reference);
            agree &= slow.fits == truth && marked.fits == truth && wave.fits == truth;
            int state_now = 0;
            for (const char c : text) state_now = table.next[state_now].at(c);
            tables &= p.accepts(table.sets[state_now]) == truth;
            limit &= marked.steps <= p.size() * static_cast<i64>(text.size() + 1) &&
                     wave.steps <= p.size() * static_cast<i64>(text.size() + 1);
        }
    }
    checks.report("our engine agrees with std::regex in all three ways of searching (1,500 random cases)", agree);
    checks.report("with a memory: at most places × (length + 1) steps", limit);
    checks.report("the sets of places are the states of a machine that answers every question with one step per letter",
                  tables, f("at most {} states", most_sets));
    checks.report("(a+)+b has 5 places, so at most 32 sets, and 4 of them occur",
                  TextPattern("(a+)+b").size() == 5 && SetMachine(TextPattern("(a+)+b"), "abx").sets.size() == 4);

    const WordMachine two({"cab", "abc"});
    int s = 0;
    std::string found;
    for (const char c : std::string("cabc")) {
        s = two.next(s, c);
        for (const std::string& w : two.found(s)) found += w + " ";
    }
    checks.report("\"cab\" and \"abc\": 7 states, both words are found in \"cabc\"",
                  two.states() == 7 && found == "cab abc ");
    bool complete = true;
    for (int run = 0; run < 200; ++run) {
        std::set<std::string> words;
        for (int k = integer(rng, 1, 5); k > 0; --k) {
            std::string w;
            for (int len = integer(rng, 1, 4); len > 0; --len) w += rng.choice("ab");
            words.insert(w);
        }
        std::string text;
        for (int len = 0; len < 30; ++len) text += rng.choice("ab");
        const WordMachine wm(std::vector<std::string>(words.begin(), words.end()));
        std::set<std::pair<std::size_t, std::string>> by_machine, by_hand;
        int at = 0;
        for (std::size_t i = 0; i < text.size(); ++i) {
            at = wm.next(at, text[i]);
            for (const std::string& w : wm.found(at)) by_machine.insert({i, w});
            for (const std::string& w : words)
                if (i + 1 >= w.size() && text.compare(i + 1 - w.size(), w.size(), w) == 0) by_hand.insert({i, w});
        }
        complete &= by_machine == by_hand;
    }
    checks.report("the machine finds every place of every word, like a search word by word (200 random cases)",
                  complete);
    // Every machine with up to 3 states over "(" and ")": does any of them recognise balanced brackets?
    std::vector<std::string> texts = {""};
    for (std::size_t i = 0; i < texts.size() && texts[i].size() < 8; ++i)
        for (const char c : {'(', ')'}) texts.push_back(texts[i] + c);
    const auto balanced = [](const std::string& t) {
        int depth = 0;
        for (const char c : t)
            if ((depth += c == '(' ? 1 : -1) < 0) return false;
        return depth == 0;
    };
    bool impossible = true;
    int machines = 0;
    for (int k = 1; k <= 3; ++k) {
        int tables = 1;
        for (int i = 0; i < 2 * k; ++i) tables *= k;
        for (int code = 0; code < tables; ++code) {
            std::array<int, 6> next{};
            for (int i = 0, rest = code; i < 2 * k; ++i, rest /= k) next[i] = rest % k;
            for (int accept = 0; accept < (1 << k); ++accept) {
                ++machines;
                impossible &= !std::all_of(texts.begin(), texts.end(), [&](const std::string& t) {
                    int q = 0;
                    for (const char c : t) q = next[2 * q + (c == ')')];
                    return ((accept >> q) & 1) == balanced(t);
                });
            }
        }
    }
    checks.report("no machine with up to 3 states can check brackets (all machines tried)", impossible,
                  f("{:,} machines", machines));

    const TextPattern p("(a+)+b");
    const auto steps = [&](int n, bool remember) {
        return p.one_way_after_the_other(std::string(static_cast<std::size_t>(n), 'a'), remember).steps;
    };
    bool doubling = true;
    for (int n = 1; n <= 16; ++n) doubling &= steps(n, false) == 5 * (i64{1} << n) - 4 && steps(n, true) == 4 * n + 1;
    checks.report("(a+)+b against n a's: 5 · 2^n − 4 steps without a memory, 4n + 1 with one (n = 1 to 16)",
                  doubling && p.size() == 5);
    checks.report("10, 20 and 30 letters: 5,116, 5.2 million and 5.4 billion steps, against 41, 81 and 121",
                  steps(10, false) == 5116 && steps(20, false) == 5242876 && 5 * (i64{1} << 30) - 4 == 5368709116 &&
                      steps(10, true) == 41 && steps(20, true) == 81 && steps(30, true) == 121);
    bool cuts = true;
    for (int n = 1; n <= 12; ++n) {
        const std::function<i64(int)> groups = [&](int left) {
            if (left == 0) return i64{1};
            i64 sum = 0;
            for (int first = 1; first <= left; ++first) sum += groups(left - first);
            return sum;
        };
        cuts &= groups(n) == i64{1} << (n - 1);
    }
    checks.report("n letters can be cut into groups in 2^(n−1) ways (listed up to n = 12)", cuts);
    const TextPattern q(".*.*=.*");
    const auto long_text = [&](int n) {
        return static_cast<double>(
            q.one_way_after_the_other(std::string(static_cast<std::size_t>(n), 'x'), false).steps);
    };
    checks.report(".*.*=.*: twice the letters, about 4 times the work", near(long_text(400) / long_text(200), 4, 0.05),
                  f("{:.2f}", long_text(400) / long_text(200)));
    const auto growth = [](const std::string& pattern) {
        const TextPattern t(pattern);
        return static_cast<double>(t.one_way_after_the_other(std::string(16, 'k'), false).steps) /
               static_cast<double>(t.one_way_after_the_other(std::string(15, 'k'), false).steps);
    };
    checks.report("([a-z]+)*@ explodes; [a-z]+@ and ([a-z]|[0-9])+@ do not",
                  near(growth("([a-z]+)*@"), 2, 0.01) && growth("[a-z]+@") < 1.1 && growth("([a-z]|[0-9])+@") < 1.1);
    checks.report(
        "([a-z]*)*@ and ([a-z]*)+@ explode as well (as in Python and JavaScript), ([a-z]?)*@ does not",
        near(growth("([a-z]*)*@"), 2, 0.01) && near(growth("([a-z]*)+@"), 2, 0.01) && growth("([a-z]?)*@") < 1.1);
    const auto refused = [](const std::string& pattern) {
        try {
            return TextPattern(pattern), false;
        } catch (const std::invalid_argument&) {
            return true;
        }
    };
    checks.report("signs that our small engine does not know are refused, not read as letters",
                  refused("\\d+") && refused("a{3}") && refused("^a") && refused("a$") && refused("[\\w]") &&
                      !refused("[^a{}$]"));
    const StepTable key = {{{{"new", "request"}, "running"},
                            {{"running", "same request"}, "running"},
                            {{"running", "finished"}, "done"},
                            {{"done", "same request"}, "done"},
                            {{"done", "other request"}, "done"}}};
    checks.report("Your turn: new, running, running, done, done, done",
                  key.after("new", std::vector<std::string>{"request", "same request", "finished", "same request",
                                                            "other request"}) == "done" &&
                      key.after("new", std::vector<std::string>{"request", "same request"}) == "running");
}

// ---------------------------------------------------------------- the practice problems

void mixed_practice(Checks& checks) {
    checks.section("Mixed practice");
    checks.report("1. min(9, 6 + 1) = 7", std::min(9, 6 + 1) == 7);
    checks.report("2. 50 million leaves with 400 pointers: 3 levels",
                  levels(5e7, 400) == 3 && 400 * 400 == 160000 && 400 * 400 * 400 == 64000000);
    const Graph packages = read_graph("app web net log web>app log>app net>web log>web log>net");
    int orders = 0;
    std::string only;
    std::vector<int> order = {0, 1, 2, 3};
    do
        if (respects(packages, order)) {
            ++orders;
            only = packages.name(order);
        }
    while (std::next_permutation(order.begin(), order.end()));
    const Graph broken = read_graph("app web net log web>app log>app net>web log>web log>net net>log");
    checks.report("3. log, net, web, app is the only order; with log → net back there is none",
                  orders == 1 && only == "log net web app" && topological_order(broken).empty());
    checks.report("5. 79,800 and 1,600 connections; 73 servers after 2 steps, 585 after 3; 457 without the way back",
                  400 * 399 / 2 == 79800 && 400 * 8 / 2 == 1600 && 1 + 8 + 64 == 73 && 73 + 512 == 585 &&
                      1 + 8 + 8 * 7 + 8 * 7 * 7 == 457);
    checks.report("6. 420 s, then 120 s",
                  std::max(100, 400) + 20 == 420 && 100 + 20 == 120 && 59 * 100 + 400 == 63 * 100);
    int most_hashes = 1;
    for (int level = 0; level < 20; ++level) most_hashes += 2 * std::min(1 << level, 100);
    checks.report("7. 4,001 hashes, 128 KB, against 34 MB: 260 times; never more than 2,855",
                  1 + 2 * 100 * 20 == 4001 && most_hashes == 2855 && near(4001 * 32 / 1000.0, 128, 0.1) &&
                      near(std::pow(2, 25) / 1e6, 33.6, 0.05) && near(std::pow(2, 25) / (4001 * 32), 262, 0.5));
    bool thirds = true;
    for (int n = 0; n < 4096; ++n) {
        int r = 0;
        for (int bit = 11; bit >= 0; --bit) r = (2 * r + (n >> bit & 1)) % 3;
        thirds &= r == n % 3;
    }
    checks.report("10. three states know the remainder of every number up to 4,095; 1101 has the remainder 1",
                  thirds && 13 % 3 == 1);
    checks.report("11. 2 + 9 = 11, the best is 3 + 3 = 6", near(assignment({{2, 3}, {3, 9}}), 6));
    bool only_first = true;
    for (const auto& c : pattern_cases())
        for (std::size_t k = 1; k <= 4; ++k) only_first &= TextPattern(c[0]).all_ways_at_once(c[k]).fits == (k == 1);
    checks.report("review: in every pattern problem exactly the first text fits", only_first);
}

}  // namespace

int main() {
    Checks checks("Graphs");
    Random rng(1);
    degrees(checks, rng);
    trees(checks, rng);
    reachability(checks, rng);
    orders_and_critical_path(checks, rng);
    shortest_paths(checks, rng);
    state_machines(checks, rng);
    mixed_practice(checks);
    return checks.finish();
}
