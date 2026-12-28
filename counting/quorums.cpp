/// Do two groups of nodes always meet? Instead of trusting a formula, this program tries every pair of
/// groups and looks for two that miss each other.
///
/// 1. A write is stored on W of N nodes, a read asks R of them. Is there a read that sees only old data?
/// 2. The smallest overlap for every W and R.
/// 3. How many bad nodes can N nodes survive, if bad nodes only stop, and if they may also lie?
///
///     ./run counting/quorums                                  5 nodes, W = 3, R = 3
///     ./run counting/quorums --nodes 6 --write 4 --read 2     find the read that misses the write
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "counting/ways.hpp"

using namespace lab;
using namespace counting;

namespace {

struct Pair {
    unsigned write = 0, read = 0;
    int shared = 0;
};

/// The pair of a write group and a read group that shares the fewest nodes, found by trying all pairs.
Pair worst_pair(int nodes, int w, int r) {
    Pair worst{0, 0, nodes + 1};
    for (const unsigned a : groups(nodes, w))
        for (const unsigned b : groups(nodes, r))
            if (std::popcount(a & b) < worst.shared) worst = {a, b, std::popcount(a & b)};
    return worst;
}

std::string row(unsigned group, int nodes, const std::string& mark) {
    std::string s;
    for (int i = 0; i < nodes; ++i) s += (group >> i & 1u) ? mark + " " : dim("· ");
    return s;
}

/// Can the system go on with f silent nodes, so that two groups of N - f nodes still always share a
/// node that can be trusted? If the bad nodes may lie, try every choice of the f liars.
bool survives(int nodes, int f, bool may_lie) {
    const std::vector<unsigned> answers = groups(nodes, nodes - f),
                                bad = may_lie ? groups(nodes, f) : std::vector<unsigned>{0};
    for (const unsigned a : answers)
        for (const unsigned b : answers)
            for (const unsigned liars : bad)
                if ((a & b & ~liars) == 0) return false;
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Look for a write group and a read group that miss each other.");
    const i64 n_copies = args.integer("--nodes", 5, "how many nodes hold a copy (1 to 10)");
    const i64 majority = std::clamp<i64>(n_copies, 1, 10) / 2 + 1;
    const i64 n_write = args.integer("--write", majority, "how many nodes must store a write; without it, a majority");
    const i64 n_read = args.integer("--read", majority, "how many nodes a read asks; without it, a majority");
    args.done();
    if (n_copies < 1 || n_copies > 10 || n_write < 1 || n_write > n_copies || n_read < 1 || n_read > n_copies) {
        eprint("need 1 to 10 nodes, and --write and --read between 1 and the number of nodes");
        return 2;
    }
    const int nodes = static_cast<int>(n_copies), w = static_cast<int>(n_write), r = static_cast<int>(n_read);

    const Pair worst = worst_pair(nodes, w, r);
    print("1. {} node{}. A write is stored on W = {}, a read asks R = {}.\n", nodes, nodes == 1 ? "" : "s", w, r);
    print("   Write groups × read groups = {:,} × {:,} = {:,} pairs. The pair with the smallest overlap:\n",
          binomial(nodes, w), binomial(nodes, r), binomial(nodes, w) * binomial(nodes, r));
    std::string head;
    for (int i = 1; i <= nodes; ++i) head += f("{} ", i % 10);
    print("      node    {}", head);
    print("      write   {}", row(worst.write, nodes, cyan("W")));
    print("      read    {}", row(worst.read, nodes, yellow("R")));
    print("      both    {}", row(worst.write & worst.read, nodes, green("●")));
    print("\n   Tickets: {} + {} = {} on {} node{}.", w, r, w + r, nodes, nodes == 1 ? "" : "s");
    if (w + r > nodes)
        print("   {} At least {} - {} = {} node{} must hold two tickets.", green("Every read meets every write."),
              w + r, nodes, w + r - nodes, w + r - nodes == 1 ? "" : "s");
    else
        print("   {} There is room for all tickets on different nodes.", red("This read sees only old data."));

    print("\n2. The smallest overlap for every W and R (N = {}), found by trying all pairs:\n", nodes);
    std::string line = "          ";
    for (int b = 1; b <= nodes; ++b) line += f("R={:<4d}", b);
    print("{}", line);
    for (int a = 1; a <= nodes; ++a) {
        line = f("   W={:<4d} ", a);
        for (int b = 1; b <= nodes; ++b) {
            const int shared = worst_pair(nodes, a, b).shared;
            line += shared ? green(f("{:<6d}", shared)) : red(f("{:<6d}", shared));
        }
        print("{}", line);
    }
    print("\n   Green begins exactly where R + W > N, and the number is R + W - N.");

    print("\n3. How many bad nodes f can N nodes survive? A step may not wait for more than N - f answers,");
    print("   because f nodes may stay silent. Two such groups must share a node that can be trusted.\n");
    print("   {:>3s} | {:>18s} {:>12s} | {:>22s} {:>12s}", "N", "bad nodes stop", "⌊(N-1) / 2⌋", "bad nodes may lie",
          "⌊(N-1) / 3⌋");
    for (int n = 1; n <= 10; ++n) {
        int stop = 0, lie = 0;
        while (stop + 1 < n && survives(n, stop + 1, false)) ++stop;
        while (lie + 1 < n && survives(n, lie + 1, true)) ++lie;
        print("   {:>3d} | {:>18d} {:>12d} | {:>22d} {:>12d}", n, stop, (n - 1) / 2, lie, (n - 1) / 3);
    }
    print("\n   So f = 1 needs 3 nodes if bad nodes only stop, and 4 if they may lie. An even number of nodes");
    print("   does not help against crashes: 4 nodes survive one, like 3.");
}
