/// "A bigger cache never has more misses." True or false? Try every sequence of requests, short ones
/// first, on a cache and on the same cache with one slot more, until one of them says no.
///
/// FIFO throws out the key that came in first. LRU throws out the key that has not been used for the
/// longest time. Predict what each of them does before you run it.
///
///     ./run logic_proof/more_memory
///     ./run logic_proof/more_memory --policy lru
///     ./run logic_proof/more_memory --slots 2 --requests 13
#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "logic_proof/small_systems.hpp"

using namespace lab;
using namespace logic_proof;

namespace {

/// The content of a cache after every request, one request per column. The first row is the key that
/// goes next.
void show(Policy policy, int slots, const std::vector<int>& trace) {
    std::vector<std::string> rows(static_cast<std::size_t>(slots) + 2, repeat(" ", 14));
    rows[0] = "    request   ";
    rows[1] = "    hit?      ";
    rows[2] = "    goes next ";
    Cache c{policy, slots};
    for (const int k : trace) {
        const bool hit = c.access(k);
        rows[0] += f("{:>5d}", k);
        rows[1] += hit ? green("  hit") : red(" miss");
        for (int s = 0; s < slots; ++s)
            rows[static_cast<std::size_t>(s) + 2] +=
                s < c.used ? f("{:>5d}", c.key[static_cast<std::size_t>(s)]) : "    .";
    }
    print("  {} slots: {} misses", slots, bold(f("{}", c.misses)));
    for (const std::string& r : rows) print("{}", std::string_view(r));
    print();
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Is a bigger cache ever worse? Try every sequence of requests.");
    const std::string name =
        args.choice("--policy", "fifo", {"fifo", "lru"}, "which key has to go when the cache is full");
    const int slots = static_cast<int>(args.integer("--slots", 3, "slots of the smaller cache (1 to 7)"));
    const int requests = static_cast<int>(args.integer("--requests", 12, "the longest sequence to try (1 to 14)"));
    args.done();
    if (slots < 1 || slots > 7 || requests < 1 || requests > 14) {
        print("--slots must be from 1 to 7 and --requests from 1 to 14");
        return 2;
    }
    const Policy policy = name == "fifo" ? Policy::fifo : Policy::lru;

    print("{} with {} slots against {} slots. Renaming the keys changes nothing, so 1 2 1 and 7 9 7", upper(name),
          slots, slots + 1);
    print("count as the same sequence.\n");
    print("{:>10s} {:>16s} {:>28s}", "requests", "sequences", "bigger cache is worse in");
    Search last;
    for (int n = 1; n <= requests; ++n) {
        last = search_all_traces(policy, slots, n);
        print("{:>10d} {:>16,d} {:>28,d}", n, last.traces, last.worse);
        if (last.worse) break;
    }
    if (!last.worse) {
        print("\nNo counterexample with up to {} requests. Is the claim proved? Only for these lengths.", requests);
        print("{}", policy == Policy::lru
                        ? "For LRU there is a proof for all lengths: see \"Invariants\" in logic_proof/README.md."
                        : "Try --slots 3 --requests 12.");
        return 0;
    }
    print("\n{} The first one:\n", red("The claim is false."));
    show(policy, slots, last.examples[0]);
    show(policy, slots + 1, last.examples[0]);

    // Would a random test have found it?
    Random rng(0);
    const int tests = 20000, length = 1000, keys = slots + 2;
    int found = 0;
    for (int t = 0; t < tests; ++t) {
        Cache small{policy, slots}, large{policy, slots + 1};
        for (int i = 0; i < length; ++i) {
            const int k = static_cast<int>(rng.randint(1, keys));
            small.access(k);
            large.access(k);
        }
        found += large.misses > small.misses;
    }
    print("A random test with {:,} sequences of {:,} requests ({} keys) finds it {} times. The", tests, length, keys,
          found);
    print("counterexample is short and special. More of the same tests would not help.");
}
