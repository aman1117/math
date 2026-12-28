/// You change the number of servers. How many keys move with `hash % n`, and how many of these moves
/// were necessary?
///
/// First by counting: the pair of remainders (h % from, h % to) starts again after lcm(from, to) hash
/// values (the least common multiple: the smallest number that both divide). So one such block shows
/// the exact shares. Then with real keys, to see that nothing is missing in the argument.
///
///     ./run number_theory/moved_keys
///     ./run number_theory/moved_keys --from 12 --to 16 --keys 100000
#include <algorithm>
#include <cstdlib>

#include "common/args.hpp"
#include "common/hash.hpp"
#include "number_theory/integers.hpp"

using namespace lab;

namespace {

struct Moves {
    i64 total = 0, stay = 0,
        useful = 0;  // useful: moves to a server that did not exist before (or away from one that is gone)

    void add(u64 hash, i64 from, i64 to) {
        const i64 before = static_cast<i64>(hash % static_cast<u64>(from)),
                  after = static_cast<i64>(hash % static_cast<u64>(to));
        ++total;
        if (before == after)
            ++stay;
        else if (after >= from || before >= to)
            ++useful;
    }
    double share(i64 n) const { return static_cast<double>(n) / static_cast<double>(total); }
};

Moves count_one_block(i64 from, i64 to) {
    Moves m;
    for (i64 h = 0; h < std::lcm(from, to); ++h) m.add(static_cast<u64>(h), from, to);
    return m;
}

Moves count_real_keys(i64 from, i64 to, i64 keys) {
    Moves m;
    for (i64 k = 0; k < keys; ++k) m.add(from_be(blake2b("user:" + std::to_string(k), 8)), from, to);
    return m;
}

/// Shares can only stay equal if the new servers fill up, or the old ones are emptied.
double least_possible(i64 from, i64 to) {
    return static_cast<double>(std::abs(to - from)) / static_cast<double>(std::max(from, to));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "How many keys change their server when hash % n gets another n.");
    const i64 from = args.integer("--from", 10, "number of servers before");
    const i64 to = args.integer("--to", 11, "number of servers after");
    const i64 keys = args.integer("--keys", 20000, "how many real keys are hashed");
    args.done();
    if (from < 1 || to < 1 || from > 2000 || to > 2000 || keys < 1 || keys > 10000000) {
        eprint("Use 1 to 2,000 servers and 1 to 10,000,000 keys.");
        return 2;
    }

    print("server = hash % n, and n changes from {} to {}.\n", from, to);
    const Moves block = count_one_block(from, to), real = count_real_keys(from, to, keys);
    const i64 waste = block.total - block.stay - block.useful;
    print("1. One block of {:,} hash values. ({:,} is the smallest number that {} and {} both divide.)", block.total,
          block.total, from, to);
    print("     stay on their server           {:>9,}   {:>6.1%}", block.stay, block.share(block.stay));
    print("     move, and it was necessary     {:>9,}   {:>6.1%}   to a new server, or away from one that is gone",
          block.useful, block.share(block.useful));
    print("     move between two old servers   {:>9,}   {:>6.1%}   for nothing", waste, block.share(waste));
    print("\n2. {:,} real keys (user:0, user:1, ...): {:,} move, {:.1%}.\n", keys, real.total - real.stay,
          1 - real.share(real.stay));

    print("3. Other changes:\n");
    print("     {:>12s} {:>8s} {:>8s} {:>8s} {:>10s} {:>16s}", "servers", "block", "stay", "move", "measured",
          "necessary moves");
    const std::vector<std::pair<i64, i64>> changes = {{1, 2},     {2, 3},   {3, 4},  {9, 10},  {12, 13},
                                                      {100, 101}, {12, 24}, {8, 12}, {12, 16}, {10, 9}};
    for (const auto& [a, b] : changes) {
        const Moves one = count_one_block(a, b), many = count_real_keys(a, b, keys);
        print("     {:>4d} -> {:>4d} {:>8,} {:>8.1%} {:>8.1%} {:>10.1%} {:>16.1%}", a, b, one.total,
              one.share(one.stay), 1 - one.share(one.stay), 1 - many.share(many.stay), least_possible(a, b));
    }
    print("\nOne server more moves n/(n+1) of the keys: the bigger the system, the worse. Doubling moves half.");
    print("Consistent hashing moves only what is necessary: see sketches/README.md.");
}
