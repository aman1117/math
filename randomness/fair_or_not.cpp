/// Is a sampler fair? Don't draw a million times and hope. Go through every possible run and count.
///
/// 1. A shuffle: Fisher-Yates against "swap every item with a random one of the whole list".
/// 2. A sample of a stream: the reservoir against "every new item gets a seat with probability 1/2".
/// 3. A number below n from random bits: the remainder against throwing away what is too large.
///
///     ./run randomness/fair_or_not
///     ./run randomness/fair_or_not --items 4                   256 runs for 24 orders
///     ./run randomness/fair_or_not --stream 7 --seats 3
///     ./run randomness/fair_or_not --bits 8 --below 100        a short hash for 100 groups
#include <algorithm>
#include <set>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "randomness/samplers.hpp"

using namespace randomness;

namespace {

void verdict(double unfair) {
    if (unfair < 1 + 1e-9)
        print("  → {}: every result has exactly the same chance.\n", green("fair"));
    else
        print("  → {}: the most likely result comes {:.2f} times as often as the least likely one.\n", red("not fair"),
              unfair);
}

/// One line per result, both samplers side by side. With many results: only the first and the last.
void compare(const Chances& good, const Chances& bad, const std::string& what) {
    print("  {:>12s} {:>16s} {:>16s}", what, "runs, method 1", "runs, method 2");
    double most = 0;
    for (const auto& [result, p] : bad.of) most = std::max(most, p);
    int line = 0;
    const int lines = static_cast<int>(good.ways.size());
    for (const auto& [result, ways] : good.ways) {
        ++line;
        if (lines > 24 && line > 6 && line <= lines - 6) {
            if (line == 7) print("  {:>12s}", "...");
            continue;
        }
        const i64 other = bad.ways.count(result) ? bad.ways.at(result) : 0;
        const double p = bad.of.count(result) ? bad.of.at(result) : 0;
        print("  {:>12s} {:>16,} {:>16,}   {}", result, ways, other, bar(p, most, 30));
    }
    print("  {:>12s} {:>16,} {:>16,}", "all", good.paths, bad.paths);
}

void shuffles(int items) {
    const std::string names = std::string("ABCDEFG").substr(0, static_cast<std::size_t>(items));
    print("1. SHUFFLE {} items. Method 1: choose among those that are left. Method 2: swap with any place.\n", items);
    const Chances good = every_path([&](auto& rng) { return shuffled(names, rng); });
    const Chances bad = every_path([&](auto& rng) { return swapped_with_anyone(names, rng); });
    compare(good, bad, "order");
    out("  Method 1");
    verdict(unfairness(good));
    out("  Method 2");
    verdict(unfairness(bad));
}

/// The chance of each single item, from the chances of the groups.
std::vector<double> single_items(const Chances& c, int items) {
    std::vector<double> p(static_cast<std::size_t>(items));
    for (const auto& [group, chance] : c.of)
        for (const std::string& item : split(group)) p[static_cast<std::size_t>(std::stoi(item) - 1)] += chance;
    return p;
}

void streams(int items, int seats) {
    print("2. KEEP {} of {} items that arrive one by one. Method 1: item i takes a random one of i seats, but", seats,
          items);
    print("   only {} exist (the reservoir). Method 2: every new item gets in with probability 1/2.\n", seats);
    const Chances good = every_path([&](auto& rng) { return reservoir(items, seats, rng); });
    const Chances bad = every_path([&](auto& rng) { return coin_reservoir(items, seats, rng); });
    const std::vector<double> a = single_items(good, items), b = single_items(bad, items);
    print("  {:>12s} {:>16s} {:>16s}", "item", "kept, method 1", "kept, method 2");
    for (int i = 0; i < items; ++i)
        print("  {:>12d} {:>16.1%} {:>16.1%}   {}", i + 1, a[static_cast<std::size_t>(i)],
              b[static_cast<std::size_t>(i)], bar(b[static_cast<std::size_t>(i)], 0.6, 30));
    print("\n  Fair for single items is not enough: every GROUP of {} must be equally likely.", seats);
    print("  There are {} groups. {:,} runs of method 1:", good.of.size(), good.paths);
    out("  Method 1");
    verdict(unfairness(good));
    out("  Method 2");
    verdict(unfairness(bad));
}

void remainders(int bits, i64 below) {
    const i64 size = i64{1} << bits, whole = size / below, extra = size % below;
    int enough = 1;  // the fewest bits that reach every result
    while ((i64{1} << enough) < below) ++enough;
    const auto draws = [&](int b) { return static_cast<double>(i64{1} << b) / static_cast<double>(below); };
    print("3. A NUMBER BELOW {} from {} random bit{}, that is from 0 to {:,}.\n", below, bits, bits > 1 ? "s" : "",
          size - 1);
    print("  Method 2, x % {}: {:,} = {:,} × {} + {}.", below, size, whole, below, extra);
    if (extra)
        print("  The results 0 to {} come from {:,} numbers each, the others from {:,}.", extra - 1, whole + 1, whole);
    out("  Method 2");
    if (extra && whole > 1000000)
        print("  → {}, but the difference is only 1 in {:,}. Nobody can measure that.\n", red("not exactly fair"),
              whole);
    else
        verdict(static_cast<double>(extra ? whole + 1 : whole) / static_cast<double>(whole));
    print("  Method 1, draw again if x is {} or more: every result comes from exactly one number.", below);
    print("  Price: {:,.2f} draws per result on average.", draws(bits));
    if (bits > enough)
        print("  (Never draw more bits than you need. With {} it is only {:.2f} draws.)", enough, draws(enough));
    out("  Method 1");
    verdict(1);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Go through every possible run of a sampler and count the results.");
    const i64 items = args.integer("--items", 3, "items to shuffle, 2 to 7");
    const i64 stream = args.integer("--stream", 5, "items in the stream, up to 9");
    const i64 seats = args.integer("--seats", 2, "how many of them are kept");
    const i64 bits = args.integer("--bits", 3, "random bits for a number, 1 to 40");
    const i64 below = args.integer("--below", 6, "numbers from 0 to one less than this");
    args.done();
    if (items < 2 || items > 7 || stream > 9 || seats < 1 || seats >= stream || bits < 1 || bits > 40 || below < 1 ||
        below > (i64{1} << bits)) {
        eprint("--items 2 to 7, --stream up to 9 with fewer --seats, --bits 1 to 40, --below at most 2^bits");
        return 2;
    }
    shuffles(static_cast<int>(items));
    streams(static_cast<int>(stream), static_cast<int>(seats));
    remainders(static_cast<int>(bits), below);
}
