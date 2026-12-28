#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules. The solutions name the
/// step of the decision path that leads to the formula, because choosing the tool is the hard part.

#include "counting/ways.hpp"
#include "review/problem.hpp"

namespace counting {

using namespace lab;
using review::Problem;

/// Counts below 10,000 must be exact: here an error of 1 is the typical mistake.
constexpr double EXACT = 2e-5;

inline int pick_from(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }

// ---------------------------------------------------------------- multiply choices, add cases

inline Problem one_more_label(Random& rng) {
    const int services = pick_from(rng, 5, 40), codes = pick_from(rng, 3, 9), regions = pick_from(rng, 2, 8),
              series = pick_from(rng, 8, 16);
    const double before = static_cast<double>(series) * services * codes, x = before * regions;
    return {f("A histogram costs {} time series for every combination of its labels. The labels are {} services and {} "
              "status codes. You add a label \"region\" with {} values. How many series can there "
              "be now?",
              series, services, codes, regions),
            x, "series",
            f("One service AND one code AND one region: the choices multiply.\nBefore: {} × {} × {} = {:,.0f}. The new "
              "label multiplies everything by {}: {:,.0f}.",
              series, services, codes, before, regions, x)};
}

inline Problem layer_parameters(Random& rng) {
    const int in = pick_from(rng, 4, 64) * 8, hidden = pick_from(rng, 2, 32) * 8, out = pick_from(rng, 2, 20);
    const double first = in * hidden + hidden, second = hidden * out + out, x = first + second;
    return {f("A neural network has {} inputs, one hidden layer with {} neurons, and {} outputs. Every neuron has one "
              "weight for each of its inputs and one bias. How many parameters does the network have?",
              in, hidden, out),
            x, "parameters",
            f("A parameter is in the first OR in the second layer: add. A weight is one input AND one neuron: "
              "multiply.\n{} × {} + {} = {:,.0f}\n{} × {} + {} = {:,.0f}\ntogether {:,.0f}",
              in, hidden, hidden, first, hidden, out, out, second, x),
            0.001};  // tight enough to notice forgotten biases
}

inline Problem nested_request(Random& rng) {
    const int users = pick_from(rng, 5, 50), posts = pick_from(rng, 3, 30), comments = pick_from(rng, 2, 20);
    const double x = users + users * posts + static_cast<double>(users) * posts * comments;
    return {f("One API request asks for {} users, for each user {} posts, and for each post {} comments. How many "
              "objects does it ask for in total?",
              users, posts, comments),
            x, "objects",
            f("An object is a user OR a post OR a comment, never two of them: count each case and add.\nusers {}, "
              "posts {} × {} = {:,}, comments {} × {} × {} = {:,}\ntogether {:,.0f}",
              users, users, posts, users * posts, users, posts, comments, users * posts * comments, x),
            0.001};  // notices forgotten users
}

// ---------------------------------------------------------------- orders

inline Problem mixed_steps(Random& rng) {
    const int a = pick_from(rng, 2, 7), b = pick_from(rng, 2, 6);
    const double x = static_cast<double>(binomial(a + b, a));
    return {f("Two threads run at the same time. One takes {} steps and the other takes {}. Each thread keeps its own "
              "order. In how many different orders can all the steps happen?",
              a, b),
            x, "orders",
            f("All orders of {} steps: {}! = {:,}.\nEach possible order was counted {}! · {}! = {:,} times, because "
              "the steps inside a thread have only one right order.\n{:,} / {:,} = {:,.0f}",
              a + b, a + b, factorial(a + b), a, b, factorial(a) * factorial(b), factorial(a + b),
              factorial(a) * factorial(b), x)};
}

inline Problem lost_in_order(Random& rng) {
    const int n = pick_from(rng, 6, 24), k = pick_from(rng, 2, 4);
    double x = 1;
    std::string product;
    for (int i = 0; i < k; ++i) {
        x *= n - i;
        product += (i ? " × " : "") + f("{}", n - i);
    }
    return {
        f("A file is stored as {} pieces. {} of them are lost, one after the other. In how many ways can this happen, "
          "if you write down which piece was lost first, second and so on?",
          n, k),
        x, "ways",
        f("Another order is another way, and a piece can't be lost twice. One option fewer each time:\n{} = {:,.0f}",
          product, x)};
}

// ---------------------------------------------------------------- choices

inline Problem customer_shards(Random& rng) {
    const int n = pick_from(rng, 6, 40), k = pick_from(rng, 2, 4);
    const double x = static_cast<double>(binomial(n, k));
    std::string top, bottom;
    for (int i = 0; i < k; ++i) {
        top += (i ? " × " : "") + f("{}", n - i);
        bottom += (i ? " × " : "") + f("{}", k - i);
    }
    return {
        f("Every customer of a service gets {} of its {} workers. How many different groups of {} workers are there?",
          k, n, k),
        x, "groups",
        f("Swap two workers: still the same group, so the order makes no difference. No worker twice.\n({}) / ({}) = "
          "{:,.0f}",
          top, bottom, x)};
}

inline Problem which_tool(Random& rng) {
    const int n = pick_from(rng, 7, 20), k = pick_from(rng, 3, 5);
    const std::string power = f("{}^{}", n, k), choose = f("{} choose {}", n, k),
                      multi = f("{} choose {}", n + k - 1, k);
    std::string ordered = f("{}", n);
    for (int i = 1; i < k; ++i) ordered += f(" · {}", n - i);
    switch (rng.below(5)) {
        case 0:
            return {f("{} engineers work in a team. {} of them go to a conference together. How many different groups "
                      "can go? Choose the tool.",
                      n, k),
                    0,
                    "",
                    "Swap two people: still the same group, so the order makes no difference.\nNobody can go twice. "
                    "That is \"n choose k\".",
                    0.02,
                    {choose, ordered, power, multi}};
        case 1:
            return {f("A code has {} places. In each place stands one of {} symbols. How many codes are there? Choose "
                      "the tool.",
                      k, n),
                    0,
                    "",
                    "Swap two symbols: another code, so the order matters.\nThe same symbol may come twice. Every "
                    "place has all options: n · n · … · n.",
                    0.02,
                    {power, ordered, choose, multi}};
        case 2:
            return {f("{} jobs wait. The scheduler starts {} of them now, one after the other. In how many ways can it "
                      "choose who is first, second and so on? Choose the tool.",
                      n, k),
                    0,
                    "",
                    "Swap two jobs: another plan, so the order matters.\nNo job starts twice, so one option fewer is "
                    "left each time.",
                    0.02,
                    {ordered, power, choose, multi}};
        case 3:
            return {f("A bucket holds {} small numbers, each from 1 to {}. They are stored in sorted order, and equal "
                      "numbers are allowed. How many different buckets are there? Choose the tool.",
                      k, n),
                    0,
                    "",
                    "The numbers are sorted, so another order is not another bucket.\nThe same number may come twice: "
                    "stars and bars, \"n + k − 1 choose k\".",
                    0.02,
                    {multi, choose, power, ordered}};
        default: {
            const int a = pick_from(rng, 20, 90), b = pick_from(rng, 20, 90), both = pick_from(rng, 5, 15);
            return {
                f("{} machines have a full disk, {} machines have a full memory, and {} machines have both problems. "
                  "How many machines have at least one problem? Choose the tool.",
                  a, b, both),
                0,
                "",
                f("\"This or that\", and a machine can belong to both cases: add, then subtract what was counted "
                  "twice.\n{} + {} − {} = {}",
                  a, b, both, a + b - both),
                0.02,
                {f("{} + {} − {}", a, b, both), f("{} + {}", a, b), f("{} · {}", a, b), f("{} + {} + {}", a, b, both)}};
        }
    }
}

// ---------------------------------------------------------------- links and pairs

inline Problem full_mesh(Random& rng) {
    const int n = pick_from(rng, 5, 80);
    const double x = n * (n - 1) / 2.0;
    return {f("{} servers are all connected with each other. One connection serves both directions. How many "
              "connections are there?",
              n),
            x, "connections",
            f("Every server has {} connections: {} × {} = {:,} ends.\nEvery connection has two ends, so it was counted "
              "twice: {:,} / 2 = {:,.0f}",
              n - 1, n, n - 1, n * (n - 1), n * (n - 1), x),
            0.004};
}

inline Problem growing_fleet(Random& rng) {
    const int n = pick_from(rng, 2, 20) * 10, times = pick_from(rng, 2, 5), m = n * times;
    const double x = static_cast<double>(m) * (m - 1) / (static_cast<double>(n) * (n - 1));
    return {f("Every server of a fleet keeps one thread for every other server. The fleet grows from {} to {} servers. "
              "How many times as many threads are there in the whole fleet?",
              n, m),
            x, "times",
            f("Threads go from one server to another one: n(n − 1).\nBefore {} × {} = {:,}, after {} × {} = "
              "{:,}.\n{:,} / {:,} = {:.3g}, about {}² = {}",
              n, n - 1, n * (n - 1), m, m - 1, m * (m - 1), m * (m - 1), n * (n - 1), x, times, times * times),
            0.05};
}

// ---------------------------------------------------------------- the pigeonhole principle

inline Problem smallest_read_group(Random& rng) {
    const int n = pick_from(rng, 3, 15), w = pick_from(rng, 2, n - 1);
    const double x = n - w + 1;
    return {f("A value is stored on {} nodes. A write is finished when {} of them have it. How many nodes must a read "
              "ask, at least, so that it always meets a node with the newest finished write?",
              n, w),
            x, "nodes",
            f("{} node{} may still have the old value. If you ask one node more, {}, one of them must have the new "
              "one.\nCheck: R + W = {} + {} = {} is more than N = {}.",
              n - w, n - w == 1 ? "" : "s", n - w + 1, n - w + 1, w, n + 1, n),
            EXACT};
}

inline Problem nodes_for_failures(Random& rng) {
    const int bad = pick_from(rng, 1, 15);
    const bool lie = rng.below(2) == 1;
    const double x = (lie ? 3 : 2) * bad + 1;
    return {f("A system must go on and never decide two different things, although {} of its nodes {}. How many nodes "
              "does it need at least?",
              bad, lie ? "may send wrong and contradictory answers" : "may stop (but nobody sends a wrong answer)"),
            x, "nodes",
            lie ? f("You can wait for N − {} answers. Two such groups share at least N − {} nodes, and {} of these may "
                    "lie.\nOne honest node must be left: N − {} ≥ {}, so N ≥ 3 × {} + 1 = {:.0f}",
                    bad, 2 * bad, bad, 2 * bad, bad + 1, bad, x)
                : f("You can wait for N − {} answers. Two such groups share at least N − {} nodes, and that must be at "
                    "least 1.\nSo N ≥ 2 × {} + 1 = {:.0f}",
                    bad, 2 * bad, bad, x),
            EXACT};
}

inline Problem fullest_zone(Random& rng) {
    const int shards = pick_from(rng, 5, 40), zones = pick_from(rng, 2, 7);
    const double x = (shards + zones - 1) / zones;
    return {f("{} pieces of a file are spread over {} zones as evenly as possible. How many pieces are in the fullest "
              "zone?",
              shards, zones),
            x, "pieces",
            f("The average is {} / {} = {:.3g}. Some zone has at least the average, and pieces are whole: round up to "
              "{:.0f}.\nSo the code must survive the loss of {:.0f} pieces, or you lose the file with that "
              "zone.",
              shards, zones, static_cast<double>(shards) / zones, x, x),
            EXACT};
}

// ---------------------------------------------------------------- inclusion and exclusion

inline Problem counted_twice(Random& rng) {
    const int both = pick_from(rng, 2, 40) * 5, a = both + pick_from(rng, 2, 80) * 5,
              b = both + pick_from(rng, 2, 80) * 5, either = a + b - both;
    if (rng.below(2))
        return {f("In one hour {} requests failed and {} requests were slow. {} of them were both. How many requests "
                  "had at least one of the two problems?",
                  a, b, both),
                static_cast<double>(either), "requests",
                f("The cases overlap: {} + {} counts {} requests twice.\n{} + {} − {} = {}", a, b, both, a, b, both,
                  either),
                EXACT};
    return {f("{} users visited page A and {} users visited page B. Together there were {} different users. How many "
              "visited both pages?",
              a, b, either),
            static_cast<double>(both), "users",
            f("Turn the formula around: both = A + B − (A or B).\n{} + {} − {} = {}", a, b, either, both), EXACT};
}

// ---------------------------------------------------------------- fenceposts and windows

inline Problem numbers_from_to(Random& rng) {
    const int from = pick_from(rng, 1024, 56000), count = pick_from(rng, 20, 9000), to = from + count - 1;
    return {f("A program may use the port numbers from {} to {}, both included. How many ports are that?", from, to),
            static_cast<double>(count), "ports",
            f("The difference counts the gaps, not the numbers. One more:\n{} − {} + 1 = {}", to, from, count), EXACT};
}

inline Problem window_places(Random& rng) {
    const int n = pick_from(rng, 20, 256), k = pick_from(rng, 2, 11), s = pick_from(rng, 1, 4);
    const int steps = (n - k) / s;
    return {f("A window of {} pixels moves over a row of {} pixels, {} pixel{} at a time. It must stay inside the row. "
              "How many places are there for the window?",
              k, n, s, s == 1 ? "" : "s"),
            static_cast<double>(steps + 1), "places",
            f("The last possible start is {} − {} = {}.\nFrom 0 to {} there are {} / {} = {} steps (rounded down), and "
              "{} steps connect {} places.",
              n, k, n - k, n - k, n - k, s, steps, steps, steps + 1),
            EXACT};
}

inline Problem time_per_word(Random& rng) {
    const int gaps = pick_from(rng, 4, 30), ms = pick_from(rng, 2, 30) * 5;
    return {f("A language model streams {} words. The last word appears {:,} ms after the first one. How long is the "
              "time between two words, on average?",
              gaps + 1, gaps * ms),
            static_cast<double>(ms), "ms",
            f("Between {} words there are only {} waits: {:,} / {} = {} ms", gaps + 1, gaps, gaps * ms, gaps, ms),
            0.005};
}

inline std::vector<review::Kind> problems() {
    return {{"counting#multiply-choices-add-cases", "one-more-label", one_more_label},
            {"counting#multiply-choices-add-cases", "layer-parameters", layer_parameters},
            {"counting#multiply-choices-add-cases", "nested-request", nested_request},
            {"counting#orders-permutations-and-factorials", "mixed-steps", mixed_steps},
            {"counting#orders-permutations-and-factorials", "lost-in-order", lost_in_order},
            {"counting#choices-combinations", "customer-shards", customer_shards},
            {"counting#choices-combinations", "which-tool", which_tool},
            {"counting#counting-links-and-pairs", "full-mesh", full_mesh},
            {"counting#counting-links-and-pairs", "growing-fleet", growing_fleet},
            {"counting#the-pigeonhole-principle", "smallest-read-group", smallest_read_group},
            {"counting#the-pigeonhole-principle", "nodes-for-failures", nodes_for_failures},
            {"counting#the-pigeonhole-principle", "fullest-zone", fullest_zone},
            {"counting#inclusion-and-exclusion", "counted-twice", counted_twice},
            {"counting#fenceposts-and-windows", "numbers-from-to", numbers_from_to},
            {"counting#fenceposts-and-windows", "window-places", window_places},
            {"counting#fenceposts-and-windows", "time-per-word", time_per_word}};
}

}  // namespace counting
