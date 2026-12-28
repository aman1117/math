/// Throw keys into slots at random and look at the result: do two keys meet, how many slots stay
/// empty, how full is the fullest one, and how many keys does it take until every slot was hit?
///
/// People and birthdays, random ids and collisions, rows and pages, requests and servers: it is
/// always the same experiment with other numbers.
///
///     ./run probability/buckets                               23 people, 365 birthdays
///     ./run probability/buckets --keys 1000 --slots 1000      1,000 rows on 1,000 pages
///     ./run probability/buckets --keys 3000 --slots 1024      3,000 changed keys in 1,024 groups
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "probability/chance.hpp"

using namespace lab;

namespace {

/// 4 digits, but no 1e+06: from 10,000 on the number is written out as long as it fits.
std::string number(double x) { return f(x < 9999.5 || x > 1e9 ? "{:.4g}" : "{:,.0f}", x); }

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Keys thrown into slots at random: collisions, empty slots, crowded slots.");
    const i64 many_keys = args.integer("--keys", 23, "how many keys (people, rows, requests)");
    const i64 many_slots = args.integer("--slots", 365, "how many slots (birthdays, pages, servers)");
    const i64 many_trials = args.integer("--trials", 4000, "how often the whole experiment is repeated");
    const i64 seed = args.integer("--seed", 1, "another seed gives other throws");
    args.done();
    if (std::min({many_keys, many_slots, many_trials}) < 1 || many_keys > 100000000 || many_slots > 1000000 ||
        many_trials > 100000000) {
        eprint(
            "All numbers must be at least 1. There is room for 1,000,000 slots, 100,000,000 keys and 100,000,000 "
            "trials.");
        return 2;
    }
    const int keys = static_cast<int>(many_keys), slots = static_cast<int>(many_slots),
              trials = static_cast<int>(many_trials);
    Random rng(seed);

    std::vector<int> filled(static_cast<std::size_t>(slots));
    std::vector<double> slots_with(8);  // average number of slots that hold 0, 1, ..., 6, more keys
    double collided = 0, pairs = 0, fullest = 0, until_full = 0;
    std::vector<int> fullest_count;
    for (int t = 0; t < trials; ++t) {
        std::fill(filled.begin(), filled.end(), 0);
        double here = 0;
        for (int k = 0; k < keys; ++k)
            here +=
                filled[static_cast<std::size_t>(rng.below(slots))]++;  // a new pair with everyone who is there already
        pairs += here / trials;
        collided += (here > 0) / static_cast<double>(trials);
        const int most = *std::max_element(filled.begin(), filled.end());
        fullest += static_cast<double>(most) / trials;
        if (most >= static_cast<int>(fullest_count.size())) fullest_count.resize(static_cast<std::size_t>(most) + 1);
        ++fullest_count[static_cast<std::size_t>(most)];
        for (const int n : filled) slots_with[static_cast<std::size_t>(std::min(n, 7))] += 1.0 / trials;
    }
    const int rounds = slots <= 5000 ? std::min(trials, 1000) : 0;  // filling every slot takes long: about m ln m keys
    for (int t = 0; t < rounds; ++t) {
        std::fill(filled.begin(), filled.end(), 0);
        for (int missing = slots; missing > 0; until_full += 1.0 / rounds)
            if (filled[static_cast<std::size_t>(rng.below(slots))]++ == 0) --missing;
    }

    const double n = keys, m = slots, empty = probability::empty_bins(n, m);
    print("{:,} keys, {:,} slots, every slot equally likely. {:,} repetitions.\n", keys, slots, trials);
    print("{:46s} {:>12s} {:>12s}", "", "formula", "simulated");
    print("{:46s} {:>12s} {:>12s}", "pairs of keys in the same slot, on average", number(n * (n - 1) / 2 / m),
          number(pairs));
    print("{:46s} {:>12.1%} {:>12.1%}", "chance that at least two keys share a slot",
          1 - probability::all_different(keys, m), collided);
    print("{:46s} {:>12s} {:>12s}", "slots that stay empty, on average", number(empty), number(slots_with[0]));
    print("{:46s} {:>12s} {:>12s}", "slots that are used, on average", number(m - empty), number(m - slots_with[0]));
    if (rounds > 0)
        print("{:46s} {:>12,.4g} {:>12,.4g}", "keys until every slot was hit, on average",
              probability::balls_until_full(slots), until_full);

    print("\nHow many slots hold how many keys (the average is {} keys per slot):\n",
          n < 1000 * m ? f("{:.3g}", n / m) : number(n / m));
    const double top = *std::max_element(slots_with.begin(), slots_with.end());
    for (std::size_t k = 0; k < slots_with.size(); ++k)
        if (slots_with[k] >= 0.0005)
            print("  {:>9s} {:>10s}  {}", k == 7 ? "7 or more" : f("{}", k), number(slots_with[k]),
                  bar(slots_with[k], top, 48));
    print("\nThe fullest slot holds {:,.2f} keys on average:", fullest);
    for (std::size_t k = 0; k < fullest_count.size(); ++k)
        if (const double share = static_cast<double>(fullest_count[k]) / trials; share >= 0.005)
            print("  {:>4d} key{} in {:>5.1%} of the repetitions", k, k == 1 ? " " : "s", share);
    print("\n\"Random\" is not the same as \"even\": some slots get nothing, others get several.");
}
