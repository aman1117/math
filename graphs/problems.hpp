#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules. The graphs are random and small
/// enough to draw: take paper and pencil.

#include <algorithm>
#include <cmath>
#include <numeric>

#include "graphs/graph.hpp"
#include "graphs/machines.hpp"
#include "review/problem.hpp"

namespace graphs {

using namespace lab;
using review::Problem;

/// Small whole numbers must be exact: an error of 1 is the typical mistake.
constexpr double EXACT = 2e-5;

namespace practice {

inline int from_to(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }
inline bool has(const std::vector<int>& list, int v) { return std::find(list.begin(), list.end(), v) != list.end(); }

/// n nodes with the names A, B, C, ...
inline Graph letters(int n) {
    Graph g;
    for (int v = 0; v < n; ++v) g.node(std::string(1, static_cast<char>('A' + v)));
    return g;
}
/// "A → B, A → C, B → D"
inline std::string arrows(const Graph& g) {
    std::vector<std::string> list;
    for (int v = 0; v < g.size(); ++v)
        for (const Arrow& a : g.from(v)) list.push_back(g.name(v) + " → " + g.name(a.to));
    return join(list, ", ");
}
inline bool linked(const Graph& g, int a, int b) {
    return std::any_of(g.from(a).begin(), g.from(a).end(), [b](const Arrow& e) { return e.to == b; });
}

/// Jobs in a random order; each of them needs one or two jobs that come before it in this order.
inline Graph random_jobs(Random& rng, int n) {
    std::vector<int> order(static_cast<std::size_t>(n));
    std::iota(order.begin(), order.end(), 0);
    rng.shuffle(order);
    Graph g = letters(n);
    for (int i = 1; i < n; ++i)
        for (int k = from_to(rng, 1, 2); k > 0; --k) {
            const int input = order[rng.below(i)];
            if (!linked(g, input, order[i])) g.arrow(input, order[i]);
        }
    return g;
}
/// "C (4 min) needs nothing. A (2 min) needs C. ..."
inline std::string job_list(const Graph& g, const std::vector<double>& minutes) {
    const Graph needs = turned_around(g);
    std::string text;
    for (int v = 0; v < g.size(); ++v) {
        std::vector<int> inputs;
        for (const Arrow& a : needs.from(v)) inputs.push_back(a.to);
        text += f("\n  {} takes {:g} min and needs {}", g.name(v), minutes[v],
                  inputs.empty() ? "nothing" : g.name(inputs, " and "));
    }
    return text;
}
inline std::string end_times(const Graph& g, const Plan& p) {
    std::string text;
    for (const int v : topological_order(g))
        text += f("{}{} {:g}–{:g}", text.empty() ? "" : ", ", g.name(v), p.start[v], p.finish[v]);
    return text;
}

}  // namespace practice

// ---------------------------------------------------------------- nodes, edges and degrees

inline Problem cables(Random& rng) {
    int n = practice::from_to(rng, 8, 60), k = practice::from_to(rng, 3, 7);
    if (n * k % 2) ++n;
    const double x = n * k / 2.0;
    return {f("{} servers are connected by cables. Every server has a cable to exactly {} other servers. How many "
              "cables are there?",
              n, k),
            x, "cables",
            f("Count the ends of the cables: {} × {} = {}.\nEvery cable has two ends: {} / 2 = {:g}", n, k, n * k,
              n * k, x),
            EXACT};
}

inline Problem memory_for_links(Random& rng) {
    const int millions = practice::from_to(rng, 2, 60) * 10, links = 8 * practice::from_to(rng, 1, 8),
              bytes = rng.below(2) ? 4 : 8;
    const double x = millions * 1e6 * links * bytes / 1e9;
    return {f("An index holds {} million vectors. Each one stores the numbers of {} neighbours, {} bytes per number. "
              "How many GB do these lists need?",
              millions, links, bytes),
            x, "GB",
            f("Nodes × links per node × bytes: {} · 10^6 × {} × {} = {:.4g} · 10^9 bytes = {:.4g} GB", millions, links,
              bytes, x, x)};
}

inline Problem fewest_hops(Random& rng) {
    const int k = practice::from_to(rng, 3, 30), n = practice::from_to(rng, 2, 90) * 1000;
    i64 reach = 1, level = 1;
    int h = 0;
    std::string sum = "1";
    while (reach < n) {
        level *= k;
        reach += level;
        ++h;
        sum += f(" + {:,}", level);
    }
    return {f("{:,} servers pass news on. Every server has a list of {} others. In each step, everybody who knows the "
              "news tells it to the servers on the list. One server starts. At least how many steps does it "
              "take until all servers know it, however clever the lists are?",
              n, k),
            static_cast<double>(h), "steps",
            f("After h steps at most 1 + {} + {}² + ... + {}^h servers know it.\n{} = {:,} is the first sum that "
              "reaches {:,}, so at least {} steps.",
              k, k, k, sum, reach, n, h),
            0.02};
}

// ---------------------------------------------------------------- trees

inline Problem index_pages(Random& rng) {
    const int b = std::vector<int>{50, 100, 200, 300, 400, 500, 1000}[rng.below(7)],
              millions = practice::from_to(rng, 1, 400);
    int above = 0;
    double leaves = 1;
    std::string powers;
    while (leaves < millions * 1e6) {
        leaves *= b;
        ++above;
        powers += f("{}{}^{} = {:,.0f}", above > 1 ? ", " : "", b, above, leaves);
    }
    return {f("A database index is a tree. An inner page has {} pointers, and there are {} million leaf pages. How "
              "many pages does a look-up read from the root to the leaf (both included)?",
              b, millions),
            static_cast<double>(above + 1), "pages",
            f("How many levels above the leaves? {}: the first one that reaches {} million.\n{} levels above the "
              "leaves, and the leaf itself: {} pages",
              powers, millions, above, above + 1),
            0.02};
}

inline Problem one_wrong_value(Random& rng) {
    const int depth = practice::from_to(rng, 5, 40);
    const double x = 1 + 2 * depth;
    return {f("Two copies of 2^{} values differ in exactly one value. Copy 1 sends the hash of its root. For every "
              "hash that differs it sends the two hashes below. How many hashes does it send until the wrong "
              "value is found?",
              depth),
            x, "hashes",
            f("1 for the root. The wrong value makes one node per level different, so two hashes are sent on each of "
              "the {} levels below.\n1 + 2 × {} = {:g}",
              depth, depth, x),
            EXACT};
}

inline Problem nodes_of_a_tree(Random& rng) {
    const int n = practice::from_to(rng, 5, 500);
    const double x = 2.0 * n - 1;
    return {f("In a tree every inner node has exactly 2 children, and there are {} leaves. How many nodes does the "
              "tree have?",
              n),
            x, "nodes",
            f("With m inner nodes there are 2m children, and these are all nodes except the root: 2m = m + {} − 1, so "
              "m = {}.\nTogether {} + {} = {:g}",
              n, n - 1, n, n - 1, x),
            EXACT};
}

// ---------------------------------------------------------------- reachability and cycles

inline Problem free_blocks(Random& rng) {
    while (true) {
        Graph g = practice::letters(8);
        for (int k = practice::from_to(rng, 8, 11); k > 0; --k) {
            const int a = practice::from_to(rng, 0, 7), b = practice::from_to(rng, 0, 7);
            if (a != b && !practice::linked(g, a, b)) g.arrow(a, b);
        }
        const Waves w = breadth_first(g, {0});
        const int reached = static_cast<int>(w.order.size()), x = 8 - reached;
        if (reached < 4 || x < 2) continue;
        std::vector<int> rest;
        for (int v = 0; v < 8; ++v)
            if (w.steps[v] < 0) rest.push_back(v);
        return {f("Eight blocks of memory, A to H, hold pointers to each other: {}. The program itself only uses A. "
                  "How many blocks can be freed?",
                  practice::arrows(g)),
                static_cast<double>(x), "blocks",
                f("Start at A and follow the arrows, always from the node that has waited longest.\nReached, in this "
                  "order: {}.\nNot reached: {}. It does not matter whether other blocks point to them.",
                  g.name(w.order), g.name(rest)),
                0.02};
    }
}

inline Problem stuck_for_ever(Random& rng) {
    while (true) {
        Graph g;
        for (int v = 1; v <= 8; ++v) g.node("T" + std::to_string(v));
        for (int v = 0; v < 8; ++v) {
            const int other = practice::from_to(rng, 0, 7);
            if (other != v && rng.below(6) != 0) g.arrow(v, other);
        }
        const std::vector<int> circle = depth_first(g).circle, done = topological_order(turned_around(g));
        const int x = 8 - static_cast<int>(done.size());
        if (circle.size() < 2 || x < 3 || done.empty()) continue;
        return {f("Eight transactions wait for locks. An arrow means \"waits for\": {}. How many of them will never "
                  "finish, if nobody helps?",
                  practice::arrows(g)),
                static_cast<double>(x), "transactions",
                f("Who waits for nobody finishes, then those who waited only for them, and so on: {}.\nA circle: {}. "
                  "Everybody on a circle, and everybody who waits for it, is stuck: 8 − {} = {}.",
                  g.name(done, ", "), g.name(circle, " → ") + " → " + g.name(circle[0]), done.size(), x),
                0.02};
    }
}

inline Problem is_it_a_deadlock(Random& rng) {
    switch (rng.below(4)) {
        case 0:
            return {
                "T1 waits for T2 and T3. T2 waits for T4. T3 waits for T4. T4 waits for nobody. Is this a deadlock?",
                0,
                "",
                "Two ways lead to T4, but no arrow leads back. T4 finishes, then T2 and T3, then T1.\nA circle needs "
                "an arrow back to a node of the current path.",
                0.02,
                {"No: T4 finishes, and then the others can.", "Yes: T4 is reached twice.",
                 "Yes: T1 waits for two others.", "Only if T1 started first."}};
        case 1:
            return {
                "All programs take their locks in the order of the lock numbers. Program X holds lock 3 and waits for "
                "lock 7. What do you know about the program that holds lock 7?",
                0,
                "",
                "It can only wait for a lock with a number above 7. So along the arrows the numbers grow, and nobody "
                "can wait for X in a circle.",
                0.02,
                {"If it waits at all, it waits for a lock with a number above 7.", "It may wait for lock 3.",
                 "It waits for X.", "It holds no other lock."}};
        case 2:
            return {"Two objects hold a std::shared_ptr to each other. Nobody else points to them. What happens?",
                    0,
                    "",
                    "Each count is 1 for ever, because the other object holds the pointer. A search from the variables "
                    "of the program would not reach them: they are garbage, but counting does not see it.",
                    0.02,
                    {"They are never freed.", "They are freed at the next allocation.",
                     "They are freed as soon as the last other pointer is gone.", "The program crashes."}};
        default:
            return {
                "A depth-first search follows an arrow to a node that it has already seen. When does this prove a "
                "circle?",
                0,
                "",
                "The nodes of the current path are connected by arrows, so an arrow back to one of them closes a "
                "circle.\nA finished node is only reached a second time.",
                0.02,
                {"Only if the node is on the current path.", "Always.", "Only if the node is finished.",
                 "Never: you need a second search."}};
    }
}

// ---------------------------------------------------------------- DAGs, topological order and the critical path

inline Problem a_right_order(Random& rng) {
    while (true) {
        const Graph g = practice::random_jobs(rng, 5);
        const auto fine = [&](const std::vector<int>& order) {
            std::vector<int> place(5);
            for (int i = 0; i < 5; ++i) place[order[i]] = i;
            for (int v = 0; v < 5; ++v)
                for (const Arrow& a : g.from(v))
                    if (place[v] > place[a.to]) return false;
            return true;
        };
        std::vector<int> order = topological_order(g);
        std::vector<std::string> choices = {g.name(order, ", ")};
        std::string why;
        for (int tries = 0; tries < 200 && choices.size() < 4; ++tries) {
            std::vector<int> other = order;
            std::swap(other[rng.below(5)], other[rng.below(5)]);
            const std::string text = g.name(other, ", ");
            if (!fine(other) && std::find(choices.begin(), choices.end(), text) == choices.end())
                choices.push_back(text);
        }
        if (choices.size() < 4) continue;
        return {f("Five jobs. An arrow means \"must be finished before\": {}. Which order is allowed?",
                  practice::arrows(g)),
                0,
                "",
                f("Again and again take a job that waits for nobody any more: {}.\nIn each of the other lists some "
                  "arrow points backwards.",
                  g.name(order, ", ")),
                0.02,
                choices};
    }
}

inline Problem time_of_a_build(Random& rng) {
    const Graph g = practice::random_jobs(rng, 6);
    std::vector<double> minutes(6);
    for (double& m : minutes) m = practice::from_to(rng, 1, 12);
    const Plan p = earliest(g, minutes);
    return {f("Six jobs:{}\nYou have as many machines as you like. How many minutes does it take until all jobs are "
              "finished?",
              practice::job_list(g, minutes)),
            p.total, "min",
            f("Every job starts when its last input is ready (start–end): {}.\nThe critical path is {}: {:g} minutes.",
              practice::end_times(g, p), g.name(p.critical, " → "), p.total),
            EXACT};
}

inline Problem gain_of_a_faster_job(Random& rng) {
    while (true) {
        const Graph g = practice::random_jobs(rng, 5);
        std::vector<double> minutes(5);
        for (double& m : minutes) m = practice::from_to(rng, 2, 12);
        const Plan before = earliest(g, minutes);
        const int job = practice::from_to(rng, 0, 4);
        const double cut = std::floor(minutes[job] / 2);
        std::vector<double> faster = minutes;
        faster[job] -= cut;
        const Plan after = earliest(g, faster);
        const double x = before.total - after.total;
        if (cut < 2 || (x == 0 && rng.below(3))) continue;  // "nothing" is a good answer, but not always
        return {
            f("Five jobs, and as many machines as you like:{}\nYou make {} faster by {:g} minutes. How many minutes "
              "earlier is everything finished?",
              practice::job_list(g, minutes), g.name(job), cut),
            x, "min",
            f("Before: {:g} minutes, critical path {}.\nAfterwards: {:g} minutes, critical path {}.\nGain: {:g}. {}",
              before.total, g.name(before.critical, " → "), after.total, g.name(after.critical, " → "), x,
              practice::has(before.critical, job)
                  ? (x < cut ? "Another path is the longest one now."
                             : "The job was on the critical path all the time.")
                  : f("{} is not on this path, so the path is as long as before.", g.name(job))),
            EXACT};
    }
}

inline Problem idle_gpus(Random& rng) {
    const int p = practice::from_to(rng, 2, 16), m = practice::from_to(rng, 2, 64);
    const double x = 100.0 * (p - 1) / (m + p - 1);
    return {f("A model is cut into {} stages on {} GPUs, and the data into {} pieces. Every piece goes through all "
              "stages, and every stage takes one step per piece. What part of the time is a GPU idle, in %?",
              p, p, m),
            x, "%",
            f("The longest path goes {} steps through the pieces and {} through the stages: {} + {} − 1 = {} steps.\nA "
              "GPU works in {} of them, so it is idle in {}: {} / {} = {:.4g}%",
              m - 1, p - 1, m, p, m + p - 1, m, p - 1, p - 1, m + p - 1, x)};
}

// ---------------------------------------------------------------- shortest paths

inline Problem fastest_route(Random& rng) {
    while (true) {
        Graph g;
        for (const char* name : {"S", "A", "B", "C", "D", "T"}) g.node(name);
        std::vector<std::string> roads;
        for (int v = 0; v < 6; ++v)
            for (int u = v + 1; u < 6; ++u) {
                if (rng.random() > 0.6 || (v == 0 && u == 5)) continue;
                const int minutes = practice::from_to(rng, 1, 9) + (u - v > 2 ? 5 : 0);
                g.road(v, u, minutes);
                roads.push_back(f("{}–{} {}", g.name(v), g.name(u), minutes));
            }
        const Route r = fastest(g, 0, 5);
        if (r.path.size() < 4 || r.taken.size() < 5 || roads.size() > 10) continue;
        RouteSearch s(g, 0);
        std::string steps;
        for (int v = s.step(); v != 5; v = s.step()) steps += f("{} {:g}, ", g.name(v), s.best(v));
        return {
            f("A road map with the minutes for every road: {}. How many minutes does the fastest way from S to T take?",
              join(roads, ", ")),
            r.cost, "min",
            f("Dijkstra: always take the place with the smallest time. The final times, in this order: {}T {:g}.\nThe "
              "way: {}",
              steps, r.cost, g.name(r.path, "–")),
            EXACT};
    }
}

inline Problem next_place(Random& rng) {
    while (true) {
        std::vector<int> d(4), h(4);
        for (int i = 0; i < 4; ++i) {
            d[i] = practice::from_to(rng, 2, 20);
            h[i] = practice::from_to(rng, 1, 20);
        }
        std::vector<int> order = {0, 1, 2, 3};
        std::sort(order.begin(), order.end(), [&](int a, int b) { return d[a] + h[a] < d[b] + h[b]; });
        const int best = order[0], nearest = static_cast<int>(std::min_element(d.begin(), d.end()) - d.begin());
        if (d[order[0]] + h[order[0]] == d[order[1]] + h[order[1]] || best == nearest)
            continue;  // A* and Dijkstra must differ
        std::string rows, sums;
        std::vector<std::string> choices;
        for (int i = 0; i < 4; ++i) {
            const std::string name(1, static_cast<char>('A' + i));
            rows += f("{}{}: {} min so far, {} km left", i ? "; " : "", name, d[i], h[i]);
            sums += f("{}{} {} + {} = {}", i ? ", " : "", name, d[i], h[i], d[i] + h[i]);
        }
        for (const int i : order) choices.push_back(std::string(1, static_cast<char>('A' + i)));
        return {f("A* searches a route. No road is faster than 1 km per minute. Four places are waiting. {} (in a "
                  "straight line to the goal). Which place does A* take next?",
                  rows),
                0,
                "",
                f("Time so far plus the least that is still missing: {}.\nThe smallest sum wins. (Dijkstra would take "
                  "{}, the smallest time so far.)",
                  sums, std::string(1, static_cast<char>('A' + nearest))),
                0.02,
                choices};
    }
}

inline Problem allowed_guess(Random& rng) {
    const int top = practice::from_to(rng, 10, 14) * 10, usual = practice::from_to(rng, 4, 8) * 10,
              km = practice::from_to(rng, 2, 20) * 10;
    return {f("You search the fastest route with A*. The goal is {} km away in a straight line. On good roads you "
              "drive at most {} km/h, on average {} km/h. Which guess for the rest of the time keeps the answer right "
              "and saves the most work?",
              km, top, usual),
            0,
            "",
            f("The guess must never be larger than the truth. Nobody can be faster than {} km in a straight line at {} "
              "km/h.\nWith the average speed the guess can be too large, and then A* may miss the best route. 0 is "
              "allowed, but it is only "
              "Dijkstra.",
              km, top),
            0.02,
            {f("{} km / {} km/h = {:.3g} min", km, top, 60.0 * km / top),
             f("{} km / {} km/h = {:.3g} min", km, usual, 60.0 * km / usual), "0 min",
             f("{} km / 1 km/h = {:,} min", km, 60 * km)}};
}

// ---------------------------------------------------------------- state machines

inline Problem breaker_state(Random& rng) {
    const StepTable m = breaker();
    std::string state = "closed", steps;
    std::vector<std::string> shown;
    for (int k = practice::from_to(rng, 5, 8); k > 0; --k) {
        const std::string event = state == "open" ? "time over" : rng.below(5) < 3 ? "fail" : "ok";
        state = m.after(state, event);
        shown.push_back(event == "time over" ? "the time is over" : event == "ok" ? "call works" : "call fails");
        steps += f("{}{} → {}", steps.empty() ? "" : ", ", event, state);
    }
    std::vector<std::string> choices = {state};
    for (const char* s : {"closed", "one failure", "open", "half-open"})
        if (state != s) choices.push_back(s);
    return {
        f("A circuit breaker has four states: closed, one failure, open and half-open. A failure takes it from closed "
          "to \"one failure\", and a second one in a row opens it. When its waiting time is over, it is half-open: "
          "one call may try. If a call works, the breaker is closed. If the try fails, it opens again. It starts "
          "closed. Then: {}. In which state is it now?",
          join(shown, ", ")),
        0,
        "",
        f("Follow the arrows one by one: {}.", steps),
        0.02,
        choices};
}

/// A pattern, a text that fits, three texts that do not, and the reason. graphs_check.cpp tries them all.
inline std::vector<std::vector<std::string>> pattern_cases() {
    return {{"ab*c", "ac", "abab", "bc", "abbbd", "b* means: any number of b's, also none."},
            {"a+b?", "aa", "b", "abb", "ba", "At least one a, then one b or none."},
            {"(ab)+", "abab", "aab", "abba", "ba", "The group ab, at least once."},
            {"a.c", "a7c", "ac", "abbc", "bac", "The dot stands for exactly one character."},
            {"[0-9]+(,[0-9]+)*", "7,12,3", "7,", ",3", "7,,3",
             "A number, and then any number of times a comma with a number."},
            {"x|yz*", "yzz", "xz", "xy", "zz",
             "Either x, or a y with any number of z's. The bar splits the whole pattern."}};
}
inline Problem which_text_fits(Random& rng) {
    const auto cases = pattern_cases();
    const auto& c = cases[rng.below(static_cast<i64>(cases.size()))];
    return {f("A regular expression: \"{}\". Which text fits completely?", c[0]), 0,    "",
            c[5] + "\nRead the text letter by letter and follow the pattern.",    0.02, {c[1], c[2], c[3], c[4]}};
}

inline Problem exploding_pattern(Random& rng) {
    const int more = practice::from_to(rng, 3, 12), n = practice::from_to(rng, 16, 24),
              ms_before = practice::from_to(rng, 1, 9);
    const double x = ms_before * std::pow(2, more) / 1000;
    return {f("A program tries every way to cut the letters into groups. The pattern (a+)+b against {} times the "
              "letter a takes {} ms. How many seconds does it take against {} letters?",
              n, ms_before, n + more),
            x, "s",
            f("Between the letters there are gaps, and each gap is cut or not. One more letter means one more gap: "
              "twice as many ways.\n{} more letters: 2^{} = {:g} times as long. {} ms × {:g} = {:.4g} s",
              more, more, std::pow(2, more), ms_before, std::pow(2, more), x)};
}

inline std::vector<review::Kind> problems() {
    return {{"graphs#nodes-edges-and-degrees", "cables", cables},
            {"graphs#nodes-edges-and-degrees", "memory-for-links", memory_for_links},
            {"graphs#nodes-edges-and-degrees", "fewest-hops", fewest_hops},
            {"graphs#trees", "index-pages", index_pages},
            {"graphs#trees", "one-wrong-value", one_wrong_value},
            {"graphs#trees", "nodes-of-a-tree", nodes_of_a_tree},
            {"graphs#reachability-and-cycles", "free-blocks", free_blocks},
            {"graphs#reachability-and-cycles", "stuck-for-ever", stuck_for_ever},
            {"graphs#reachability-and-cycles", "is-it-a-deadlock", is_it_a_deadlock},
            {"graphs#dags-topological-order-and-the-critical-path", "a-right-order", a_right_order},
            {"graphs#dags-topological-order-and-the-critical-path", "time-of-a-build", time_of_a_build},
            {"graphs#dags-topological-order-and-the-critical-path", "gain-of-a-faster-job", gain_of_a_faster_job},
            {"graphs#dags-topological-order-and-the-critical-path", "idle-gpus", idle_gpus},
            {"graphs#shortest-paths", "fastest-route", fastest_route},
            {"graphs#shortest-paths", "next-place", next_place},
            {"graphs#shortest-paths", "allowed-guess", allowed_guess},
            {"graphs#state-machines", "breaker-state", breaker_state},
            {"graphs#state-machines", "which-text-fits", which_text_fits},
            {"graphs#state-machines", "exploding-pattern", exploding_pattern}};
}

}  // namespace graphs
