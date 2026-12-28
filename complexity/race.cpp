/// Two races between a simple method and a clever one, on YOUR machine.
///
/// Counting steps says how the time grows. A stopwatch says what one step costs. You need both:
///   1. Join two tables: compare all pairs (n² cheap steps) or use a hash table (2n expensive steps).
///   2. Find a number in a sorted list: read it from the front, or halve it again and again. For long
///      lists watch the last column: the number of looks hardly grows, but one look gets slower and
///      slower, because the list no longer fits into the caches of the processor.
///
///     ./run complexity/race
///     ./run complexity/race --rows 16384 --longest 27      (27 doublings: a list of 512 MB)
#include <chrono>
#include <unordered_map>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "complexity/counted.hpp"

using namespace lab;
using namespace complexity;

namespace {

volatile i64 keep_result = 0;  // somebody reads the results, so the compiler may not drop the work
volatile int zero = 0;         // the compiler does not know that this is 0

double nanoseconds_since(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
}

/// Time of one call of work(i), i = 0, 1, ..., count - 1. The best of five rounds: other programs can
/// only make a round slower.
template <class F>
double time_each(int count, F work) {
    double best = 1e300;
    for (int round = 0; round < 5; ++round) {
        const auto start = std::chrono::steady_clock::now();
        i64 sum = 0;
        for (int i = 0; i < count; ++i) sum += work(i);
        best = std::min(best, nanoseconds_since(start) / count);
        keep_result = sum;
    }
    return best;
}

using Keys = std::vector<int>;

i64 all_pairs(const Keys& a, const Keys& b) {
    i64 matches = 0;
    for (const int x : a)
        for (const int y : b) matches += x == y;
    return matches;
}
i64 with_hash_table(const Keys& a, const Keys& b) {
    std::unordered_map<int, int> table;
    table.reserve(b.size());
    for (const int y : b) table.emplace(y, y);
    i64 matches = 0;
    for (const int x : a) matches += table.count(x) > 0;
    return matches;
}

void join_race(int most_rows, Random& rng) {
    print("1. Join two tables with n rows each. Times in nanoseconds (billionths of a second).\n");
    print("  {:>8s} {:>14s} {:>12s} {:>16s} {:>16s}", "n", "all pairs", "hash table", "one comparison",
          "one hash step");
    int first_win = 0;
    for (int n = 4; n <= most_rows; n *= 2) {
        const int joins = std::clamp(200000 / n, 1, 2000);  // different tables, or the compiler would join only once
        std::vector<Keys> a(static_cast<std::size_t>(joins)), b(a.size());
        for (auto* tables : {&a, &b})
            for (Keys& t : *tables)
                for (int i = 0; i < n; ++i) t.push_back(static_cast<int>(rng.below(4 * n)));
        const double pairs = time_each(
            joins, [&](int i) { return all_pairs(a[static_cast<std::size_t>(i)], b[static_cast<std::size_t>(i)]); });
        const double hash = time_each(joins, [&](int i) {
            return with_hash_table(a[static_cast<std::size_t>(i)], b[static_cast<std::size_t>(i)]);
        });
        if (hash < pairs && first_win == 0) first_win = n;
        if (hash >= pairs) first_win = 0;
        print("  {:>8,d} {:>14,.0f} {:>12,.0f} {:>16.2f} {:>16.1f}   {}", n, pairs, hash, pairs / n / n, hash / 2 / n,
              hash < pairs ? green("the hash table wins") : blue("all pairs win"));
    }
    if (first_win)
        print("\n   The clever plan wins from about n = {} on. Below that its expensive steps don't pay.\n", first_win);
    else
        print("\n   Even at the last size the simple plan wins. Try more rows: --rows 16384\n");
}

void search_race(int longest, Random& rng) {
    print("2. Find a number in a sorted list of n numbers (4 bytes each). Times in nanoseconds.\n");
    print("  {:>12s} {:>10s} {:>10s} {:>8s} {:>10s} {:>10s}", "n", "KB", "from front", "looks", "halving", "one look");
    double at_8k = 0, last = 0;
    for (int k = 2; k <= longest; ++k) {
        const int n = static_cast<int>((i64{1} << k) - 1);
        std::vector<int> list(static_cast<std::size_t>(n)), wanted(1 << 17);
        for (int i = 0; i < n; ++i) list[static_cast<std::size_t>(i)] = i;
        for (int& x : wanted) x = static_cast<int>(rng.below(n));
        // Each search needs the result of the one before it (times 0). So they can't overlap.
        const int none = zero;
        i64 found = 0;
        const double halving = time_each(static_cast<int>(wanted.size()), [&](int i) {
            return found = first_at_least(list, wanted[static_cast<std::size_t>(i)] + static_cast<int>(found) * none);
        });
        std::string front = "-";
        double scan = 1e300;
        if (n < 10000) {
            const int searches = std::min(static_cast<int>(wanted.size()), 20000000 / n);
            scan = time_each(searches, [&](int i) {
                const int x = wanted[static_cast<std::size_t>(i)] + static_cast<int>(found) * none;
                std::size_t at = 0;
                while (list[at] < x) ++at;
                return found = static_cast<i64>(at);
            });
            front = f("{:.1f}", scan);
        }
        if (n == 8191) at_8k = halving;
        last = halving;
        print("  {:>12,d} {:>10,.0f} {:>10s} {:>8d} {:>10.1f} {:>10.1f}{}", n, n * 4 / 1024.0, front, looks_needed(n),
              halving, halving / looks_needed(n), scan < halving ? blue("   the front wins") : "");
    }
    if (last > 3 * at_8k && at_8k > 0)
        print("\n   From 8,191 numbers to the last line: {} looks instead of 13, but {:.0f} times the time.", longest,
              last / at_8k);
    print("   O(log n) counts the looks. It says nothing about how long the memory needs for one of them.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Simple method against clever method, with a stopwatch.");
    const int rows = static_cast<int>(
        std::clamp<i64>(args.integer("--rows", 4096, "largest table of the join (4 to 65,536)"), 4, 65536));
    const int longest = static_cast<int>(
        std::clamp<i64>(args.integer("--longest", 25, "the longest list has 2^this numbers (2 to 28)"), 2, 28));
    args.done();
    Random rng(1);
    join_race(rows, rng);
    search_race(longest, rng);
}
