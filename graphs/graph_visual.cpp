/// Seven small graphs, solved by hand, one step at a time. Before each answer you can guess.
///
///   step 1  a road map as numbers: how much do you have to store?
///   step 2  a tree of hashes finds one wrong value among eight
///   step 3  breadth first: which blocks of memory can nobody reach?
///   step 4  depth first: which transactions wait for ever?
///   step 5  an order for the jobs of a build, and the shortest time it can take
///   step 6  Dijkstra finds the fastest way, and A* looks in the right direction
///   step 7  a machine that finds two words at once
///
///     ./run graphs/graph_visual                                  (press Enter to go on)
///     ./run graphs/graph_visual --changed 3 --text "abcabcab"
///     ./run graphs/graph_visual --map "S-A:7 S-B:2 B-A:3 A-T:1 B-T:9"        your own road map from S to T
#include <algorithm>

#include "common/args.hpp"
#include "common/term.hpp"
#include "graphs/graph.hpp"
#include "graphs/machines.hpp"
#include "graphs/trees.hpp"

using namespace lab;
using namespace graphs;

namespace {

void guess(const std::string& question) {
    print("\n  {} {}", bold("Guess:"), question);
    pause("  [Enter] show me ");
    print();
}

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 80));
}

// ---------------------------------------------------------------- step 1

void roads(const Graph& g) {
    print("STEP 1: a road map with {} places and {} roads. A computer stores one list per place:\n", g.size(),
          g.arrows() / 2);
    i64 sum = 0;
    for (int v = 0; v < g.size(); ++v) {
        std::string line = f("    {}: ", g.name(v));
        for (const Arrow& a : g.from(v)) line += f(" {} ({:g} min)", g.name(a.to), a.cost);
        const i64 degree = static_cast<i64>(g.from(v).size());
        sum += degree;
        print("{} {}", ljust(line, 48), cyan(f("{} road{}", degree, degree == 1 ? "" : "s")));
    }
    guess("add up the numbers on the right. What do you get, and why?");
    print("  {}, which is 2 × {}. Every road has two ends, so it is in two lists.", green(f("{}", sum)),
          g.arrows() / 2);
    print("  A table with a row and a column for every place would have {} × {} = {} cells.", g.size(), g.size(),
          g.size() * g.size());
    print("  For the road map of the world (500 million crossings, 1.1 billion one-way roads):");
    print("    lists: 1.1 billion entries.    table: 250,000,000 billion cells.");
}

// ---------------------------------------------------------------- step 2

void hashes(int changed) {
    const std::vector<std::string> names = {"ana", "ben", "cem", "dia", "eva", "fay", "gil", "hal"};
    std::vector<std::string> mine, yours;
    for (int i = 0; i < 8; ++i) mine.push_back(names[i] + " has " + std::to_string(10 * (i + 1)));
    yours = mine;
    yours[changed - 1] = names[changed - 1] + " has " + std::to_string(10 * changed + 1);
    const HashTree a(mine), b(yours);
    print("STEP 2: two computers have a copy of the same 8 values. One write got lost, so ONE value differs:");
    print("    copy 1: \"{}\"     copy 2: \"{}\"\n", mine[changed - 1], yours[changed - 1]);
    print("  Copy 1 builds a tree. Every leaf is the hash of a value, and every other node is the hash of its");
    print("  two children (here only the first 4 hexadecimal digits):\n");
    const auto draw = [&](const HashTree& t, const Comparison* c) {
        for (int level = 0; level <= 3; ++level) {
            const int width = 72 >> level;
            std::string line = "  ";
            for (int i = 0; i < (1 << level); ++i) {
                const std::string word = hex(t.at(level, i)).substr(0, 4);
                const bool sent =
                    c && std::find(c->sent[level].begin(), c->sent[level].end(), i) != c->sent[level].end();
                const bool same = a.at(level, i) == b.at(level, i);
                const int left = (width - 4) / 2;
                line += repeat(" ", left) +
                        (!c      ? word
                         : !sent ? dim("····")
                         : same  ? green(word)
                                 : red(word)) +
                        repeat(" ", width - 4 - left);
            }
            print("{}", rstrip(line));
        }
    };
    draw(a, nullptr);
    guess("copy 1 sends hashes, and copy 2 compares them with its own. How many must it send?");
    const Comparison c = compare(a, b);
    draw(a, &c);
    print("\n  {} different   {} equal: everything below is equal too   {} never sent", red("red"), green("green"),
          dim("····"));
    print("  1 + 2 + 2 + 2 = {} hashes, and value {} is found. With a billion values it would be 61 hashes.",
          green(f("{}", c.hashes)), c.leaves[0] + 1);
}

// ---------------------------------------------------------------- step 3

void reachable() {
    const Graph g = memory_blocks();
    print("STEP 3: seven blocks of memory. A > B means: A holds a pointer to B. The program uses only A.\n");
    print("    A > B, C     B > D     C > D     D > E     E > B     F > G     G > F");
    guess("which blocks can be freed? How many pointers point to each of them?");
    print("  Breadth-first search: start with A. Always take the node that has waited longest.\n");
    print("    {:12s} {:16s} {}", "taken", "new", "waiting after that");
    std::vector<bool> known(g.size(), false);
    std::vector<int> queue = {0};
    known[0] = true;
    while (!queue.empty()) {
        const int v = queue.front();
        queue.erase(queue.begin());
        std::string fresh;
        for (const Arrow& a : g.from(v))
            if (!known[a.to]) {
                known[a.to] = true;
                queue.push_back(a.to);
                fresh += g.name(a.to) + " ";
            }
        print("    {:12s} {:16s} {}", g.name(v), fresh.empty() ? "nothing" : fresh,
              queue.empty() ? "nobody: finished" : g.name(queue));
    }
    std::string garbage;
    for (int v = 0; v < g.size(); ++v)
        if (!known[v]) garbage += g.name(v) + " ";
    print("\n  Never reached: {}. Nobody can use them any more, so they are garbage.", red(rstrip(garbage)));
    print("  But one pointer points to each of them (they hold each other). A counter of pointers, like in");
    print("  std::shared_ptr, never becomes 0. Searching finds what counting misses.");
}

// ---------------------------------------------------------------- step 4

void circles() {
    const Graph g = waiting_transactions();
    print("STEP 4: seven transactions of a database. T1 > T2 means: T1 waits for a lock of T2.\n");
    print("    T1 > T2, T3     T2 > T4     T3 > T4, T5     T5 > T6     T6 > T3     T7 > T6     T4 waits for nobody");
    guess("which of them will never finish?");
    print("  Depth-first search: follow an arrow, then an arrow from there, as deep as possible. Go back only");
    print("  when nothing is left. Watch the current path:\n");
    std::vector<int> path;
    const Dive d = depth_first(g);
    for (const Move& m : d.moves) {
        if (m.kind == Move::Enter) path.push_back(m.to);
        const std::string way = g.name(path, " > ");
        if (m.kind == Move::Enter) print("    {:30s} {}", way, "go deeper");
        if (m.kind == Move::Leave) {
            path.pop_back();
            print("    {:30s} {} has no more arrows: finished, go back", way, g.name(m.from));
        }
        if (m.kind == Move::Finished) print("    {:30s} arrow to {}: finished before, so no circle", way, g.name(m.to));
        if (m.kind == Move::Circle)
            print("    {:30s} {}", way, red(f("arrow to {}: it is on the path!", g.name(m.to))));
    }
    print("\n  The circle: {} > {}. These three wait for each other for ever.", red(g.name(d.circle, " > ")),
          g.name(d.circle[0]));
    const std::vector<int> ends = topological_order(turned_around(g));
    std::vector<int> stuck;
    for (int v = 0; v < g.size(); ++v)
        if (std::find(ends.begin(), ends.end(), v) == ends.end()) stuck.push_back(v);
    print("  Whoever waits for the circle is stuck as well. Never finished: {}.", red(g.name(stuck)));
    print("  The database cancels ONE transaction of the circle, and all others can go on.");
}

// ---------------------------------------------------------------- step 5

void jobs() {
    const Graph g = build_jobs();
    std::vector<double> minutes = build_minutes();
    print("STEP 5: a build has six jobs. Some of them need the result of others:\n");
    std::vector<int> waits = arriving(g);
    const Graph needs = turned_around(g);
    for (int v = 0; v < g.size(); ++v) {
        std::vector<int> inputs;
        for (const Arrow& a : needs.from(v)) inputs.push_back(a.to);
        print("    {:9s} {:g} min   {}", g.name(v), minutes[v],
              inputs.empty() ? "needs nothing" : "needs " + g.name(inputs, ", "));
    }
    print("\n  First an order. Count for every job how many inputs are missing. Take a job with 0, again and again:\n");
    std::string line = f("    {:14s}", "take");
    for (int v = 0; v < g.size(); ++v) line += f(" {:>8s}", g.name(v));
    print("{}", line);
    const auto show = [&](const std::string& taken, const std::vector<bool>& done) {
        std::string l = f("    {:14s}", taken);
        for (int v = 0; v < g.size(); ++v)
            l += done[v] ? dim(f(" {:>8s}", "·")) : waits[v] == 0 ? green(f(" {:>8d}", 0)) : f(" {:>8d}", waits[v]);
        print("{}", l);
    };
    std::vector<bool> done(g.size(), false);
    show("(start)", done);
    for (const int v : topological_order(g)) {
        done[v] = true;
        for (const Arrow& a : g.from(v)) --waits[a.to];
        show(g.name(v), done);
    }
    guess("you have as many machines as you like. How long does the build take? All jobs together need 21 minutes.");
    const auto chart = [&](const std::vector<double>& m) {
        const Plan p = earliest(g, m);
        for (int v = 0; v < g.size(); ++v) {
            const bool critical = std::find(p.critical.begin(), p.critical.end(), v) != p.critical.end();
            const std::string bar_text = repeat("█", static_cast<long long>(4 * m[v]));
            print("    {:9s} {}{}  {:g} to {:g}", g.name(v), repeat(" ", static_cast<long long>(4 * p.start[v])),
                  critical ? red(bar_text) : blue(bar_text), p.start[v], p.finish[v]);
        }
        return p;
    };
    const Plan p = chart(minutes);
    print("\n  {} minutes. The red jobs form a chain in which nobody can start earlier: the critical path.",
          green(f("{:g}", p.total)));
    print("  A faster lint job changes nothing. And a faster test job?\n");
    minutes[3] = 2;
    const Plan q = chart(minutes);
    print("\n  4 minutes less for the tests, but only {:g} minutes less for the build: now another chain is critical.",
          p.total - q.total);
}

// ---------------------------------------------------------------- step 6

void ways(const Graph& g, bool own_map) {
    const int from = 0;
    int to = -1;
    for (int v = 0; v < g.size(); ++v)
        if (g.name(v) == "T") to = v;
    const auto search = [&](const std::vector<double>& at_least) {
        RouteSearch s(g, from, at_least);
        std::string head = f("    {:7s}", "take");
        for (int v = 0; v < g.size(); ++v) head += f("{:>7s}", g.name(v));
        print("{}", head);
        int taken = 0;
        for (int v = s.step(); v >= 0; v = s.step()) {
            ++taken;
            std::string line = f("    {:7s}", g.name(v));
            for (int u = 0; u < g.size(); ++u) {
                const std::string word = s.best(u) == NO_WAY ? "-" : f("{:g}", s.best(u));
                line += u == v      ? green(f("{:>7s}", word + "!"))
                        : s.done(u) ? dim(f("{:>7s}", word))
                                    : f("{:>7s}", word);
            }
            print("{}", line);
            if (v == to) break;
        }
        print("\n    way: {}   {:g} minutes, {} places looked at", green(g.name(s.path(to), " > ")), s.best(to), taken);
        return s.best(to);
    };
    print("STEP 6: {} again, now with minutes. What is the fastest way from {} to T?\n",
          own_map ? "your road map" : "the road map", g.name(from));
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v)) {
            const auto& back = g.from(a.to);
            const bool both_ways =
                std::any_of(back.begin(), back.end(), [&](const Arrow& b) { return b.to == v && b.cost == a.cost; });
            if (!both_ways || v < a.to)
                out("    {}{}{} {:g} min", g.name(v), both_ways ? "-" : ">", g.name(a.to), a.cost);
        }
    print();
    guess("find a way with your eyes and add up its minutes.");
    print("  Dijkstra: write down the best time that is known for each place. Take the smallest one that is not");
    print("  final yet. It is final now (\"!\"). Then see if its neighbours can be reached faster through it.\n");
    const double best = search({});
    if (own_map) return;
    const Waves w = breadth_first(g, {from});
    std::vector<int> fewest;
    double cost = 0;
    for (int v = to; v >= 0; v = w.parent[v]) fewest.insert(fewest.begin(), v);
    for (std::size_t i = 0; i + 1 < fewest.size(); ++i)
        for (const Arrow& a : g.from(fewest[i]))
            if (a.to == fewest[i + 1]) cost += a.cost;
    print("    A way with the fewest roads, {}, takes {:g} minutes, not {:g}.", g.name(fewest, " > "), cost, best);
    guess("E lies in the wrong direction. How could the search know that?");
    const std::vector<double> h = straight_line_to_t();
    std::string line = "    kilometres to T in a straight line:";
    for (int v = 0; v < g.size(); ++v) line += f("  {} {:g}", g.name(v), h[v]);
    print("  A*: no road is faster than 1 km per minute, so the straight line tells how long it takes AT LEAST.\n{}",
          line);
    print("  Take the place with the smallest \"minutes so far + kilometres left\":\n");
    search(h);
    print("    E was never taken: 2 minutes so far + 10 km left = 12, and the whole way takes only 10.");
}

// ---------------------------------------------------------------- step 7

void words(const std::string& text) {
    const WordMachine m({"cab", "abc"});
    print("STEP 7: find the words \"cab\" and \"abc\" in \"{}\", and read every letter only once.\n", text);
    print("  The machine remembers one thing: the longest end of the text so far that is the beginning of a word.");
    std::vector<std::string> states;
    for (int s = 0; s < m.states(); ++s) states.push_back("\"" + m.text(s) + "\"");
    print("  These are its {} states:  {}", m.states(), join(states, "  "));
    guess("the machine is in the state \"cab\" and reads a c. What does it remember now?");
    print("    {:8s} {:10s} {:10s} {}", "letter", "state", "", "found");
    int s = 0;
    for (const char c : text) {
        const bool tree = m.is_tree_step(s, c);
        s = m.next(s, c);
        std::string found;
        for (const std::string& w : m.found(s)) found += w + " ";
        const std::string letter(1, c);
        const bool plain = static_cast<unsigned char>(c) < 128;  // é is two bytes, and the machine reads bytes
        print("    {:8s} {:10s} {:10s} {}", plain ? letter : "byte " + hex(letter), "\"" + m.text(s) + "\"",
              tree ? "" : "jumped", green(found));
    }
    print(
        "\n  \"cab\" + c: no word begins with \"cabc\", but \"abc\" is a word. So the machine jumps to the state "
        "\"abc\"");
    print("  and has found it. It never goes back in the text, even with 20,000 words.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Seven small graphs, solved step by step.");
    const int changed = static_cast<int>(args.integer("--changed", 6, "step 2: which of the 8 values is different"));
    const std::string map = args.str("--map", "", "step 6: your own roads from S to T, like \"S-A:4 A-T:2 S>T:9\"");
    const std::string text = args.str("--text", "cabcab", "step 7: the text to read");
    args.done();
    if (changed < 1 || changed > 8) {
        eprint("--changed must be from 1 to 8");
        return 2;
    }
    Graph own;
    if (!map.empty()) {
        try {
            own = read_graph("S " + map + " T");
        } catch (const std::exception&) {
            eprint("can't read the map. Write roads like S-A:4 (both directions) or S>A:4 (one way)");
            return 2;
        }
        for (int v = 0; v < own.size(); ++v)
            for (const Arrow& a : own.from(v))
                if (!(a.cost >= 0)) {
                    eprint("the minutes of a road must be 0 or more: with a negative cost Dijkstra can be wrong");
                    return 2;
                }
        if (fastest(own, 0, own.node("T")).path.empty()) {
            eprint("there is no way from S to T on this map");
            return 2;
        }
    }
    roads(road_map());
    next_step();
    hashes(changed);
    next_step();
    reachable();
    next_step();
    circles();
    next_step();
    jobs();
    next_step();
    ways(map.empty() ? road_map() : own, !map.empty());
    next_step();
    words(text);
    print("\nNow take pen and paper and do the mixed practice in graphs/README.md.");
}
