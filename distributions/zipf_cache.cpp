/// How much can a small cache answer when a few items are much more popular than the rest? The item
/// of rank r is read in proportion to 1/r^s (Zipf). The larger s, the more the top items dominate.
///
/// 1. The share of the reads that go to the most popular items, for several exponents s.
/// 2. The same by drawing reads at random.
/// 3. The cache stays the same and the number of items grows.
///
///     ./run distributions/zipf_cache
///     ./run distributions/zipf_cache --exponent 0.7
///     ./run distributions/zipf_cache --items 100000 --cache 100
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "distributions/formulas.hpp"

using namespace lab;
using namespace distributions;

int main(int argc, char** argv) {
    Args args(argc, argv, "What share of the reads goes to the most popular items?");
    const i64 items = args.integer("--items", 1000000, "number of different items");
    const i64 cache = args.integer("--cache", 10000, "items that fit into the cache");
    const double s = args.real("--exponent", 1.0, "the item of rank r is read in proportion to 1/r^s");
    const i64 reads = args.integer("--reads", 500000, "how many reads are simulated");
    args.done();
    if (cache < 1 || items < cache || items > 20000000 || !(s >= 0) || reads < 1) {
        eprint("need 1 <= --cache <= --items <= 20,000,000, --exponent >= 0 and --reads >= 1");
        return 2;
    }
    const double n = static_cast<double>(items), k = static_cast<double>(cache);
    const auto top = [](double k, double n, double s) { return harmonic(k, s) / harmonic(n, s); };

    print("1. {:,} items. The share of all reads that goes to the most popular ones:\n", items);
    std::vector<double> exponents = {0, 0.6, 0.8, 1.0, 1.2, s};
    std::sort(exponents.begin(), exponents.end());
    exponents.erase(std::unique(exponents.begin(), exponents.end()), exponents.end());
    out("  {:<16s}", "items in cache");
    for (const double e : exponents) out(" {:>9s}", f("s = {:g}", e));
    print();
    for (const double part : {1e-4, 1e-3, 1e-2, 0.1, 0.2}) {
        if (part * n < 1) continue;
        out("  top {:<12s}", f("{:g}%", 100 * part));
        for (const double e : exponents) out(" {:>9.1%}", top(part * n, n, e));
        print();
    }
    print("\n  s = 0 means that all items are equally popular: then 1% of the items answer 1% of the reads.\n");

    print("2. {:,} reads drawn at random with s = {:g}, and a cache that holds the {}.\n", reads, s,
          cache == 1 ? "most popular item" : f("{:,} most popular items", cache));
    std::vector<double> upto(static_cast<std::size_t>(items));
    double sum = 0;
    for (std::size_t r = 0; r < upto.size(); ++r) upto[r] = sum += std::pow(static_cast<double>(r + 1), -s);
    Generator rng(1);
    i64 hits = 0, first = 0;
    for (i64 i = 0; i < reads; ++i) {
        const auto rank = std::upper_bound(upto.begin(), upto.end(), rng.random() * sum) -
                          upto.begin();  // read the cumulative curve backwards
        hits += rank < cache;
        first += rank == 0;
    }
    const double all = static_cast<double>(reads);
    print("  answered by the cache: {:>6.1%}   (formula {:.1%})", static_cast<double>(hits) / all, top(k, n, s));
    print("  the single hottest item: {:>4.1%}   (formula {:.1%}). It lives on ONE machine, however many you have.\n",
          static_cast<double>(first) / all, 1 / harmonic(n, s));

    print("3. The cache stays at {:,} item{} and the catalogue grows (s = {:g}):\n", cache, cache == 1 ? "" : "s", s);
    for (double many = std::max(k, 1e4); many <= 1.1e9; many *= 10)
        print("  {:>13,.0f} items  {:>6.1%}  {}", many, top(k, many, s), bar(top(k, many, s), 1, 40));
    print("\n  With s ≤ 1 the hit ratio falls and falls, with no change in the code. With s > 1 it settles.");
}
