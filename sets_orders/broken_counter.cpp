/// A tiny counter behind a bad network. One worker counts likes and sends a report after each one.
/// The network delivers some reports twice and some of them late. Four ways to count:
///
///   add       the report says "+1", and the server adds it
///   newest    the report says "my total is k", and the server stores what arrived last
///   larger    the same report, but the server keeps the larger total
///   ids       the report says "+1, this is report k", and the server counts the different k
///
/// Then two traps of larger systems: several workers, and averages of averages.
///
///     ./run sets_orders/broken_counter
///     ./run sets_orders/broken_counter --likes 200 --twice 0.5 --late 0
#include <algorithm>
#include <set>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"

using namespace lab;

namespace {

/// The reports 1..n in the order in which they arrive. A late report arrives up to `delay` reports
/// after its turn.
std::vector<int> deliver(int n, double twice, double late, int delay, Random& rng) {
    std::vector<std::pair<i64, int>> arrivals;  // (time, report): sorting puts them in order of arrival
    const auto send = [&](int k) { arrivals.push_back({k + (rng.random() < late ? rng.randint(1, delay) : 0), k}); };
    for (int k = 1; k <= n; ++k) {
        send(k);
        if (rng.random() < twice) send(k);
    }
    std::sort(arrivals.begin(), arrivals.end());
    std::vector<int> reports;
    for (const auto& [time, k] : arrivals) reports.push_back(k);
    return reports;
}

int add(const std::vector<int>& reports) { return static_cast<int>(reports.size()); }  // +1 for every arrival
int newest(const std::vector<int>& reports) {
    int total = 0;
    for (const int k : reports) total = k;
    return total;
}
int larger(const std::vector<int>& reports) {
    int total = 0;
    for (const int k : reports) total = std::max(total, k);
    return total;
}
int ids(const std::vector<int>& reports) {
    return static_cast<int>(std::set<int>(reports.begin(), reports.end()).size());
}

std::string verdict(int got, int truth) {
    const std::string s = f("{:>8,} {:<6s}", got, got == truth ? "right" : "wrong");
    return got == truth ? green(s) : red(s);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Which ways of counting survive repeated and late messages?");
    const i64 n_likes = args.integer("--likes", 1000, "how many likes the worker counts");
    const double twice = args.real("--twice", 0.1, "share of reports that are delivered twice (0 to 1)");
    const double late = args.real("--late", 0.3, "share of deliveries that are late (0 to 1)");
    const i64 longest = args.integer("--delay", 20, "a late report arrives up to this many reports after its turn");
    const i64 seed = args.integer("--seed", 1, "another seed gives other accidents");
    args.done();
    if (n_likes < 1 || n_likes > 2000000 || !(twice >= 0 && twice <= 1) || !(late >= 0 && late <= 1) || longest < 1 ||
        longest > 1000000) {
        print("--likes must be from 1 to 2,000,000, --twice and --late from 0 to 1, and --delay from 1 to 1,000,000");
        return 2;
    }
    const int likes = static_cast<int>(n_likes), delay = static_cast<int>(longest);

    print("1. One worker counts {:,} likes. {:.0%} of the reports arrive twice, {:.0%} arrive late.\n", likes, twice,
          late);
    print("  {:<8s} {:>12s}  {:>14s} {:>14s} {:>14s}", "", "perfect", "some twice", "some late", "both");
    const std::vector<std::pair<const char*, int (*)(const std::vector<int>&)>> ways = {
        {"add", add}, {"newest", newest}, {"larger", larger}, {"ids", ids}};
    for (const auto& [name, count] : ways) {
        out("  {:<8s}", name);
        for (const auto& [t, l] : {std::pair(0.0, 0.0), {twice, 0.0}, {0.0, late}, {twice, late}}) {
            Random rng(seed);  // the same accidents for every way of counting
            out("{}", verdict(count(deliver(likes, t, l, delay, rng)), likes));
        }
        print("");
    }
    print("\n   add      does not care about the order, but a report that comes twice counts twice.");
    print("   newest   does not mind a direct repeat, but a late report turns the counter back.");
    print("   larger   does not care about either: order, repeats and late repeats all disappear.");
    print("   ids      neither: adding a number to a set a second time changes nothing.\n");

    print("2. Three workers, all with the same bad network. The server keeps the larger total.\n");
    const std::vector<int> per_worker = {likes / 2, likes / 3, likes - likes / 2 - likes / 3};
    Random rng(seed);
    int one_number = 0, slots = 0;
    for (const int n : per_worker) {
        const int total = larger(deliver(n, twice, late, delay, rng));
        one_number = std::max(one_number, total);
        slots += total;
    }
    print("   the workers counted {}, together {:,}", repr(per_worker), likes);
    print("   one number for all of them    {}   it only knows the busiest worker", verdict(one_number, likes));
    print("   one number per worker, added  {}   this is the grow-only counter of the next lesson\n",
          verdict(slots, likes));

    print("3. The average of 4, 8 and 3 seconds, computed in two steps by a tree of machines.\n");
    const auto mean = [](double x, double y) { return (x + y) / 2; };
    print("   averages of averages:   (4, 8) first: {}     (8, 3) first: {}     truth: {}",
          red(f("{}", mean(mean(4, 8), 3))), red(f("{}", mean(4, mean(8, 3)))), green("5.0"));
    using Part = std::pair<double, int>;  // (sum, count)
    const auto join = [](Part x, Part y) { return Part{x.first + y.first, x.second + y.second}; };
    const Part left = join(join({4, 1}, {8, 1}), {3, 1}), right = join({4, 1}, join({8, 1}, {3, 1}));
    print("   (sum, count) pairs:     {} → {}         {} → {}", repr(left), green(f("{}", left.first / left.second)),
          repr(right), green(f("{}", right.first / right.second)));
    print("\n   The average of two numbers is commutative, but not associative: the groups change the");
    print("   result. Sum and count are both associative, so carry them and divide at the very end.");
}
