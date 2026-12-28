/// In how many orders can the steps of a few processes mix, and how many of these orders lose data?
///
/// 1. Some requests add 1 to the same counter. Each one reads the number, then writes it back plus 1.
/// 2. The same with more and more requests: right orders become very rare.
/// 3. A reader fills a cache while a writer changes the database: one order out of ten leaves the
///    old value in the cache (system-design explains the bug and its fixes in caching/).
///
///     ./run counting/interleavings
///     ./run counting/interleavings --requests 3
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "counting/ways.hpp"

using namespace lab;
using namespace counting;

namespace {

/// "read A   read B   write A  write B" for the order 0 1 0 1; steps[p][i] names step i of process p.
std::string in_words(const Way& order, const std::vector<std::vector<std::string>>& steps, std::size_t width) {
    std::vector<std::size_t> next(steps.size(), 0);
    std::string line;
    for (const int p : order) {
        const auto who = static_cast<std::size_t>(p);
        const std::string word = ljust(steps[who][next[who]++], width);
        line += who == 0 ? cyan(word) : who == 1 ? yellow(word) : magenta(word);
    }
    return line;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Every order in which the steps of a few processes can mix.");
    const i64 wanted = args.integer("--requests", 2, "how many requests add 1 to the counter (1 to 5)");
    args.done();
    if (wanted < 1 || wanted > 5) {
        eprint("--requests must be between 1 and 5: 6 requests already have {:,} orders", factorial(12) / 64);
        return 2;
    }
    const int requests = static_cast<int>(wanted);

    print("1. {} 1 to a counter: first READ the number, then WRITE it back plus 1.\n",
          requests == 1 ? std::string("One request adds") : f("{} requests each add", requests));
    std::vector<std::vector<std::string>> names;
    for (int r = 0; r < requests; ++r)
        names.push_back({f("read {}", static_cast<char>('A' + r)), f("write {}", static_cast<char>('A' + r))});
    const std::vector<Way> orders = mixed_orders(std::vector<int>(static_cast<std::size_t>(requests), 2));
    const std::size_t shown = std::min<std::size_t>(orders.size(), 12);
    for (std::size_t i = 0; i < shown; ++i) {
        const int end = counter_after(orders[i]);
        print("   {}  counter = {}   {}", in_words(orders[i], names, 9), end,
              end == requests ? green("right") : red(f("{} lost", requests - end)));
    }
    if (shown < orders.size()) print("   ... and {:,} more orders", orders.size() - shown);

    print("\n2. More requests. \"All orders\" ignores that a request reads before it writes. Swapping its two");
    print("   steps makes 2 orders out of each possible one, so we divide by 2 once per request.\n");
    print("   {:>8s} {:>14s} {:>17s} {:>14s} {:>10s}", "requests", "all orders", "possible orders", "right orders",
          "share");
    for (int n = 1; n <= 5; ++n) {
        i64 possible = 0, right = 0;
        for (const Way& order : mixed_orders(std::vector<int>(static_cast<std::size_t>(n), 2))) {
            ++possible;
            right += counter_after(order) == n;
        }
        print("   {:>8d} {:>14,} {:>17,} {:>14,} {:>10.2%}", n, factorial(2 * n), possible, right,
              static_cast<double>(right) / static_cast<double>(possible));
    }
    print("\n   Only the orders in which the requests run one after the other are right: n! of them.");
    print("   This does not mean that most real runs fail. The orders are not equally likely: two requests");
    print("   rarely overlap. So a test almost never shows the bug, and heavy traffic does.");

    print("\n3. A reader takes 3 steps, a writer 2: 5! / (3! · 2!) = {} orders.\n", binomial(5, 3));
    const std::vector<std::vector<std::string>> cache = {{"look in cache", "read database", "fill cache"},
                                                         {"write database", "delete cached"}};
    for (const Way& order : mixed_orders({3, 2}))
        print("   {} {}", in_words(order, cache, 16),
              ends_stale(order) ? red("the old value stays in the cache") : green("ok"));
    print("\n   The bad one: the reader takes the old value, the writer finishes, and only then the reader");
    print("   fills the cache.");
}
