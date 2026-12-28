/// Two choices: look at TWO random servers and take the emptier one. Why does one extra look help so
/// much, and why is looking at ALL servers a bad idea?
///
/// Part 1 counts the servers with at least k requests. With one choice this share falls by a factor
///        of about k per level. With two choices it is SQUARED at every level.
/// Part 2 shows the fullest server for growing n.
/// Part 3 uses old information about the load, as every real load balancer does.
///
///     ./run sketches/two_choices
///     ./run sketches/two_choices --servers 100000 --choices 3
///     ./run sketches/two_choices --refresh 200            the load table is refreshed even less often
#include "common/args.hpp"
#include "common/term.hpp"
#include "sketches/tiny.hpp"

using namespace sketches;

namespace {

std::string choices_text(int n) { return n == 1 ? "1 choice" : f("{} choices", n); }

/// share[k]: the part of the servers that have at least k requests, averaged over some runs.
std::vector<double> shares_at_least(i64 servers, int choices, int runs, Generator& rng) {
    std::vector<double> share(12);
    for (int run = 0; run < runs; ++run)
        for (const int load : spread_requests(servers, servers, choices, rng))
            for (int k = 0; k <= std::min(load, 11); ++k)
                share[static_cast<std::size_t>(k)] += 1.0 / static_cast<double>(servers) / runs;
    return share;
}

void levels(i64 servers, int choices, Generator& rng) {
    const int runs = static_cast<int>(std::max<i64>(3, 2000000 / servers));
    print("1. {:,} requests on {:,} servers. Which share of the servers gets at least k requests?\n", servers, servers);
    print("  {:>2s} | {:>12s} {:>16s} | {:>12s} {:>26s}", "k", "one choice", "at most 1/k!", choices_text(choices),
          f("at most (share before)^{}", choices));
    const std::vector<double> one = shares_at_least(servers, 1, runs, rng),
                              more = shares_at_least(servers, choices, runs, rng);
    double factorial = 1;
    for (std::size_t k = 1; k <= 7; ++k) {
        factorial *= static_cast<double>(k);
        out("  {:>2d} | {:>12.3g} {:>16.3g} |", k, one[k], 1 / factorial);
        // The first two limits come from counting: n requests can fill at most n/2 servers twice.
        if (k <= 2)
            print(" {:>12.3g} {:>26.2g}", more[k], 1.0 / static_cast<double>(k));
        else if (more[k - 1] > 0)
            print(" {:>12.3g} {:>26.2g}", more[k], std::pow(more[k - 1], choices));
        else
            print(" {:>12s}", "never seen");
    }
    print("\n  A request is number k + 1 on its server only if ALL the servers it looked at had k already.");
    print("  That is why the share is raised to the power {} at every level.\n", choices);
}

void growing(int choices, Generator& rng) {
    print("2. The fullest server when n requests go to n servers (average of several runs)\n");
    print("  {:>10s} {:>12s} {:>12s}", "n", "one choice", choices_text(choices));
    for (const i64 n : {100, 1000, 10000, 100000, 1000000}) {
        const int runs = static_cast<int>(std::max<i64>(3, 2000000 / n));
        double one = 0, more = 0;
        for (int r = 0; r < runs; ++r) {
            one += fullest(spread_requests(n, n, 1, rng));
            more += fullest(spread_requests(n, n, choices, rng));
        }
        print("  {:>10,} {:>12.1f} {:>12.1f}", n, one / runs, more / runs);
    }
}

/// Everybody sees the same table of loads, and the table is refreshed after every `refresh` requests.
int fullest_with_old_table(int servers, int requests, int refresh, const std::string& rule, Generator& rng) {
    std::vector<int> load(static_cast<std::size_t>(servers)), table = load;
    for (int r = 0; r < requests; ++r) {
        if (r % refresh == 0) table = load;
        auto pick = static_cast<std::size_t>(rng.integers(servers));
        if (rule == "emptiest of all")
            pick = static_cast<std::size_t>(std::min_element(table.begin(), table.end()) - table.begin());
        if (rule == "emptier of two")
            if (const auto other = static_cast<std::size_t>(rng.integers(servers)); table[other] < table[pick])
                pick = other;
        ++load[pick];
    }
    return fullest(load);
}

void old_information(int refresh, Generator& rng) {
    const int servers = 50, requests = 50 * 25, runs = 200;
    print("\n3. Old information: {} servers, {:,} requests (25 per server on average).", servers, requests);
    print("   The table with the loads is refreshed after every B requests. The fullest server gets:\n");
    print("  {:>8s} {:>14s} {:>18s} {:>18s}", "B", "random", "emptier of two", "emptiest of all");
    for (const int b : {1, 10, refresh}) {
        out("  {:>8d}", b);
        for (const std::string rule : {"random", "emptier of two", "emptiest of all"}) {
            double total = 0;
            for (int r = 0; r < runs; ++r) total += fullest_with_old_table(servers, requests, b, rule, rng);
            const std::string cell = f("{:.1f}", total / runs);
            out(rule == "random" ? " {:>14s}" : " {:>18s}", cell);
        }
        print();
    }
    print("\n  With a fresh table the emptiest of all is best. With an old one, all B requests run to the");
    print("  same server. Of two random servers, a given one is among them with probability 2/{} only,", servers);
    print("  so it gets at most about 2B/{} of the B requests: twice its fair share.", servers);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "The power of two choices, level by level.");
    const i64 servers = args.integer("--servers", 10000, "servers in part 1 (and as many requests)");
    const i64 choices = args.integer("--choices", 2, "random servers that each request looks at");
    const i64 refresh = args.integer("--refresh", 50, "requests between two updates of the load table in part 3");
    args.done();
    if (servers < 1 || servers > 10000000 || choices < 1 || choices > 20 || refresh < 1 || refresh > 1000000) {
        eprint("Use 1 to 10,000,000 servers, 1 to 20 choices, and a refresh after 1 to 1,000,000 requests.");
        return 2;
    }
    Generator rng(1);
    levels(servers, static_cast<int>(choices), rng);
    growing(static_cast<int>(choices), rng);
    old_information(static_cast<int>(refresh), rng);
}
