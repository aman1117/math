/// Checks every formula and every number of counting/README.md. A counting formula is the length of a
/// list, so most checks write down the whole list for small numbers and compare.
///
///     ./run counting/counting_check
#include <cmath>
#include <map>
#include <set>
#include <string>

#include "common/check.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "counting/ways.hpp"

using namespace lab;
using namespace counting;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

/// Whole-number division, rounded up.
i64 round_up(i64 a, i64 b) { return (a + b - 1) / b; }

i64 length(const std::vector<Way>& list) { return static_cast<i64>(list.size()); }

i64 power(i64 base, int exponent) {
    i64 r = 1;
    for (int i = 0; i < exponent; ++i) r *= base;
    return r;
}

// ---------------------------------------------------------------- 1. multiply choices, add cases

/// A comparison that stops at the first difference: how many characters did it look at?
int characters_compared(const std::string& a, const std::string& b) {
    int n = 0;
    while (n < static_cast<int>(a.size()) && a[static_cast<std::size_t>(n)] == b[static_cast<std::size_t>(n)]) ++n;
    return std::min(n + 1, static_cast<int>(a.size()) + 1);
}

void multiply_and_add(Checks& checks, Random& rng) {
    checks.section("1. Multiply choices, add cases");
    std::set<std::string> series;
    for (const char* service : {"A", "B"})
        for (const char* code : {"200", "404", "500"})
            for (const char* region : {"eu", "us"}) series.insert(f("{}/{}/{}", service, code, region));
    checks.report("2 services, 3 codes, 2 regions: 12 series, with 4 disks 16",
                  series.size() == 12 && series.size() + 4 == 16);
    const i64 before = 14 * 50 * 20 * 30 * 8, after = before * 6;
    checks.report("3,360,000 series become 20,160,000: almost 17 million more",
                  before == 3360000 && after == 20160000 && after - before == 16800000);
    std::set<int> written;
    for (const Way& bits : picks(2, 8, true, true)) {
        int number = 0;
        for (const int bit : bits) number = 2 * number + bit;
        written.insert(number);
    }
    checks.report("8 bits: 2^8 = 256 strings, which write the numbers 0 to 255",
                  written.size() == 256 && *written.begin() == 0 && *written.rbegin() == 255);
    bool any = true;
    for (int n = 1; n <= 6; ++n)
        for (int k = 0; k <= 5; ++k) any &= length(picks(n, k, true, true)) == power(n, k);
    checks.report("k choices with n options: n^k, for all n ≤ 6 and k ≤ 5", any);
    i64 numbers = 0;
    int input = 256;
    for (const int neurons : {128, 6}) {
        numbers += input * neurons + neurons;
        input = neurons;
    }
    checks.report("the network 256 → 128 → 6 has 32,896 + 774 = 33,670 parameters",
                  numbers == 33670 && 256 * 128 + 128 == 32896 && 128 * 6 + 6 == 774);

    const std::string hex = "0123456789abcdef";
    std::string secret, guess(64, '0');
    for (int i = 0; i < 64; ++i) secret += rng.choice(hex);
    int tries = 0;
    for (std::size_t at = 0; at < 64; ++at) {
        char best = '0';
        int longest = -1;
        for (const char c : hex) {
            guess[at] = c;
            const int time = characters_compared(secret, guess);
            ++tries;
            if (time > longest) {
                longest = time;
                best = c;
            }
        }
        guess[at] = best;
    }
    checks.report("a comparison that stops early gives away the signature after 64 · 16 = 1,024 tries",
                  guess == secret && tries == 1024);
    checks.report("16^64 has 78 digits", static_cast<int>(64 * std::log10(16.0)) + 1 == 78);
    const auto objects = [](i64 n) {
        i64 count = 0;
        for (i64 user = 0; user < n; ++user) {
            ++count;
            for (i64 post = 0; post < n; ++post) {
                ++count;
                for (i64 comment = 0; comment < n; ++comment) count += 2;  // the comment and its author
            }
        }
        return count;
    };
    checks.report("one GraphQL request: 100 + 100² + 2 · 100³ = 2,010,100 objects",
                  objects(100) == 2010100 && objects(7) == 7 + 49 + 2 * 343);
    checks.report("three factors: 1.44 · 1.37 · 1.02 = 2.01", near(1.44 * 1.37 * 1.02, 2.01, 5e-3));
    i64 compared = 0, touched = 0;
    for (int left = 0; left < 2000; ++left)
        for (int right = 0; right < 500; ++right) ++compared;
    for (int left = 0; left < 2000; ++left) ++touched;
    for (int right = 0; right < 500; ++right) ++touched;
    checks.report("a join of 2,000 and 500 rows: every pair 1,000,000, every row once 2,500",
                  compared == 1000000 && touched == 2500);
}

// ---------------------------------------------------------------- 2. orders

void orders(Checks& checks) {
    checks.section("2. Orders");
    const std::vector<Way> three = picks(3, 3, true, false);
    checks.report("A, B, C: 6 orders, from ABC to CBA",
                  length(three) == 6 && three.front() == Way{0, 1, 2} && three.back() == Way{2, 1, 0});
    bool all = true, places = true;
    for (int n = 0; n <= 7; ++n) {
        all &= length(picks(n, n, true, false)) == factorial(n);
        for (int k = 0; k <= std::min(n, 5); ++k)
            places &= length(picks(n, k, true, false)) == factorial(n) / factorial(n - k);
    }
    checks.report("n things have n! orders, for n = 0 to 7 (0! = 1)", all && factorial(0) == 1);
    checks.report("the first k places: n! / (n − k)!, for n ≤ 7", places);
    checks.report("3 of 14 pieces lost in order: 14 · 13 · 12 = 2,184",
                  length(picks(14, 3, true, false)) == 2184 && 14 * 13 * 12 == 2184);

    // Steps 0 and 1 are "A reads", "A writes"; 2 and 3 are "B reads", "B writes".
    int possible = 0;
    std::map<std::string, std::vector<int>> group;  // who moves when, without saying which step it is
    for (const Way& o : picks(4, 4, true, false)) {
        const auto at = [&](int step) { return std::find(o.begin(), o.end(), step) - o.begin(); };
        const bool ok = at(0) < at(1) && at(2) < at(3);
        std::string who;
        for (const int step : o) who += step < 2 ? 'A' : 'B';
        group[who].push_back(ok);
        possible += ok;
    }
    bool one_each = group.size() == 6;
    for (const auto& [who, members] : group)
        one_each &= members.size() == 4 && std::count(members.begin(), members.end(), 1) == 1;
    checks.report("24 orders of four steps: 6 groups of 4, one possible order in each", possible == 6 && one_each);
    int right = 0;
    bool after = true;
    for (const Way& o : mixed_orders({2, 2})) {
        const bool ok = counter_after(o) == 2, one_after_the_other = o[0] == o[1];
        right += ok;
        after &= ok == one_after_the_other && (ok || counter_after(o) == 1);
    }
    checks.report("2 of 6 orders are right, exactly those without mixing; the other 4 lose one update",
                  right == 2 && after);
    bool mix = true;
    for (int a = 0; a <= 7; ++a)
        for (int b = 0; b <= 6; ++b)
            mix &= length(mixed_orders({a, b})) == factorial(a + b) / (factorial(a) * factorial(b));
    checks.report("two processes mix in (a + b)! / (a! · b!) ways, for all a ≤ 7 and b ≤ 6", mix);

    double cards = 1;
    for (int i = 2; i <= 52; ++i) cards *= i;
    checks.report(
        "4! = 24, 10! = 3,628,800, 15! is more than a trillion, 52! is about 8 · 10^67",
        factorial(4) == 24 && factorial(10) == 3628800 && factorial(15) > 1000000000000 && near(cards / 1e67, 8, 0.1));
    bool taxi = true;
    for (int stops = 0; stops <= 8; ++stops) {
        int routes = 0;
        for (int pickup = 0; pickup <= stops; ++pickup)            // how many old stops come before the pickup?
            for (int off = pickup; off <= stops; ++off) ++routes;  // and before the drop-off
        taxi &= routes == (stops + 2) * (stops + 1) / 2 && (stops != 3 || routes == 10);
    }
    checks.report("taxi: a pickup and a later drop-off fit into 3 stops in 10 ways, into n stops in (n + 2)(n + 1)/2",
                  taxi);
    int stale = 0;
    Way bad;
    for (const Way& o : mixed_orders({3, 2}))
        if (ends_stale(o)) {
            ++stale;
            bad = o;
        }
    checks.report("cache: 1 of 10 orders keeps the old value (read, write, delete, fill)",
                  stale == 1 && bad == Way{0, 0, 1, 1, 0});
}

// ---------------------------------------------------------------- 3. choices

void choices(Checks& checks, Generator& rng) {
    checks.section("3. Choices");
    checks.report("2 of 4 workers: 12 ordered picks, 6 groups", length(picks(4, 2, true, false)) == 12 &&
                                                                    length(picks(4, 2, false, false)) == 6 &&
                                                                    binomial(4, 2) == 6);
    checks.report("5 of 100 workers: 75,287,520 groups", binomial(100, 5) == 75287520);
    bool two_ways = true, mirror = true, all = true, whole = true;
    for (int n = 0; n <= 8; ++n)
        for (int k = 0; k <= n; ++k)
            two_ways &= n > 7 || length(picks(n, k, true, false)) == length(picks(n, k, false, false)) * factorial(k);
    for (int n = 0; n <= 60; ++n) {
        i64 sum = 0, r = 1;
        for (int k = 0; k <= n; ++k) {
            mirror &= binomial(n, k) == binomial(n, n - k);
            sum += binomial(n, k);
        }
        all &= sum == i64{1} << n;
        for (int i = 1, k = n / 2; i <= k; ++i) {
            whole &= r * (n - k + i) % i == 0;
            r = r * (n - k + i) / i;
        }
    }
    checks.report("ordered picks = groups · k!, for all n ≤ 7", two_ways);
    checks.report("n choose k = n choose n − k, and all groups together are 2^n, for n ≤ 60", mirror && all);
    checks.report("multiplying and dividing in turn never leaves a remainder (n ≤ 60)", whole);
    checks.report("21! does not fit into 64 bits, 20! does",
                  21.0 * static_cast<double>(factorial(20)) > std::pow(2.0, 64) &&
                      static_cast<double>(factorial(20)) < std::pow(2.0, 63));

    checks.report("two of three letters: 9, 6, 6 and 3 ways",
                  length(picks(3, 2, true, true)) == 9 && length(picks(3, 2, true, false)) == 6 &&
                      length(picks(3, 2, false, true)) == 6 && length(picks(3, 2, false, false)) == 3);
    bool table = true, stars = true;
    for (int n = 1; n <= 6; ++n)
        for (int k = 0; k <= 5; ++k) {
            const std::vector<Way> multisets = picks(n, k, false, true);
            table &= length(multisets) == binomial(n + k - 1, k) && length(picks(n, k, false, false)) == binomial(n, k);
            std::set<std::string> rows;  // k stars and n − 1 bars
            for (const Way& m : multisets) {
                std::string row;
                for (int letter = 0; letter < n; ++letter)
                    row += std::string(static_cast<std::size_t>(std::count(m.begin(), m.end(), letter)), '*') +
                           (letter + 1 < n ? "|" : "");
                rows.insert(row);
                stars &= static_cast<int>(row.size()) == n + k - 1;
            }
            stars &= rows.size() == multisets.size();
        }
    checks.report("groups with repetition: n + k − 1 choose k, for all n ≤ 6 and k ≤ 5", table);
    checks.report("every multiset is one row of stars and bars, and all rows are different", stars);
    checks.report("two readers and two writers mix in 25,200 orders",
                  length(mixed_orders({3, 3, 2, 2})) == 25200 && factorial(10) / (6 * 6 * 2 * 2) == 25200);

    checks.report("95 choose 5 = 57,940,519: 77% of all groups avoid your 5 workers",
                  binomial(95, 5) == 57940519 && near(static_cast<double>(binomial(95, 5)) / 75287520, 0.77, 5e-3));
    int shared = 0;
    for (int i = 0; i < 100000; ++i) {
        bool meets = false;
        for (const i64 w : rng.choice(100, 5, false)) meets |= w < 5;
        shared += meets;
    }
    checks.report("100,000 random customers: 23% share a worker with you", near(shared / 100000.0, 0.23, 5e-3),
                  f("{:.1%}", shared / 100000.0));
    int exactly = 0, down = 0;
    for (unsigned state = 0; state < 32; ++state) {
        exactly += std::popcount(state) == 3;
        down += std::popcount(state) >= 3;
    }
    checks.report("5 servers: 10 ways to lose exactly 3, 16 of 32 states without a majority",
                  exactly == 10 && down == 16 && binomial(5, 3) + binomial(5, 4) + binomial(5, 5) == 16);
}

// ---------------------------------------------------------------- 4. links and pairs

/// Misra-Gries: k - 1 counters; when they are all taken, one step cancels k items.
i64 cancelling_steps(const std::vector<i64>& items, std::size_t k) {
    std::map<i64, i64> counter;
    i64 steps = 0;
    for (const i64 x : items) {
        if (counter.contains(x) || counter.size() < k - 1) {
            ++counter[x];
            continue;
        }
        ++steps;
        for (auto it = counter.begin(); it != counter.end();)
            it = --it->second == 0 ? counter.erase(it) : std::next(it);
    }
    return steps;
}

void links(Checks& checks, Generator& rng) {
    checks.section("4. Links and pairs");
    bool pairs = true;
    for (int n = 0; n <= 30; ++n)
        pairs &=
            length(picks(n, 2, true, false)) == n * (n - 1) && length(picks(n, 2, false, false)) == n * (n - 1) / 2;
    checks.report("n(n − 1) ordered pairs and half as many links, for n ≤ 30 (5 servers: 20 and 10)",
                  pairs && length(picks(5, 2, false, false)) == 10);
    checks.report("100 servers: 9,900 threads; 200 servers: 39,800, that is 4 times",
                  100 * 99 == 9900 && 200 * 199 == 39800 && near(39800.0 / 9900, 4, 0.03));
    checks.report("10 cells of 20 servers: 3,800 threads", 10 * 20 * 19 == 3800);
    checks.report("1,000 ids make 499,500 pairs, 20 videos make 190",
                  binomial(1000, 2) == 499500 && binomial(20, 2) == 190);

    const int people = 200;
    std::vector<i64> follows(people, 0), followers(people, 0), degree(people, 0);
    i64 arrows = 0;
    for (std::size_t a = 0; a < people; ++a)
        for (std::size_t b = 0; b < people; ++b)
            if (a != b && rng.random() < (b == 0 ? 0.9 : 0.05)) {
                ++follows[a];
                ++followers[b];
                ++degree[a];
                ++degree[b];
                ++arrows;
            }  // person 0 is famous
    checks.report("a random network: as many \"I follow\" as \"follows me\", although one person is famous",
                  total(follows) == total(followers) && followers[0] > 10 * arrows / people,
                  f("{} follows, {} of them to one person", arrows, followers[0]));
    checks.report("handshake lemma: the degrees add up to twice the number of links",
                  total(degree) == 2.0 * static_cast<double>(arrows));

    const std::vector<std::pair<int, int>> stay = {{0, 4}, {1, 3}, {2, 6}};
    int rows = 0, columns = 0;
    std::vector<int> inside;
    for (const auto& [from, to] : stay) rows += to - from;
    for (int minute = 0; minute < 6; ++minute) {
        inside.push_back(0);
        for (const auto& [from, to] : stay) inside.back() += minute >= from && minute < to;
        columns += inside.back();
    }
    checks.report("three customers: 4 + 2 + 4 = 1 + 2 + 3 + 2 + 1 + 1 = 10",
                  rows == 10 && columns == 10 && inside == std::vector<int>{1, 2, 3, 2, 1, 1});
    bool few = true;
    i64 most = 0;
    for (const i64 kinds : {3, 10, 100, 1000})
        for (const std::size_t k : {2, 3, 5, 20}) {
            const i64 steps = cancelling_steps(rng.integers(0, kinds, 5000), k);
            few &= steps * static_cast<i64>(k) <= 5000;
            most = std::max(most, steps * static_cast<i64>(k));
        }
    checks.report("at most N/k cancelling steps in 16 random streams of 5,000 items", few,
                  f("at most {} of 5,000 items cancelled", most));
    checks.report("video call: 90 streams, 13.5 Mb/s up for each, 135 Mb/s for a server",
                  10 * 9 == 90 && near(9 * 1.5, 13.5) && near(90 * 1.5, 135));
}

// ---------------------------------------------------------------- 5. the pigeonhole principle

int smallest_overlap(int nodes, int w, int r) {
    int least = nodes;
    for (const unsigned a : groups(nodes, w))
        for (const unsigned b : groups(nodes, r)) least = std::min(least, std::popcount(a & b));
    return least;
}

/// The smallest number of nodes that can go on without f of them and never disagree (tries all groups).
int nodes_needed(int f, bool may_lie) {
    for (int n = f + 1;; ++n) {
        bool safe = true;
        for (const unsigned a : groups(n, n - f))
            for (const unsigned b : groups(n, n - f))
                safe &= std::popcount(a & b) > (may_lie ? f : 0);  // all f liars may sit in the overlap
        if (safe) return n;
    }
}

void pigeonholes(Checks& checks, Generator& rng) {
    checks.section("5. The pigeonhole principle");
    bool boxes = true;
    for (int m = 1; m <= 4; ++m)
        for (int n = 0; n <= 7; ++n)
            for (const Way& box_of : picks(m, n, true, true)) {
                std::vector<int> held(static_cast<std::size_t>(m), 0);
                for (const int b : box_of) ++held[static_cast<std::size_t>(b)];
                boxes &= *std::max_element(held.begin(), held.end()) >= round_up(n, m) &&
                         *std::min_element(held.begin(), held.end()) <= n / m;
            }
    checks.report("every way to put up to 7 things into up to 4 boxes: one box has ≥ ⌈n/m⌉, one has ≤ ⌊n/m⌋", boxes);
    checks.report("majorities: 2 of 3, 3 of 4, 3 of 5, 4 of 7",
                  3 / 2 + 1 == 2 && 4 / 2 + 1 == 3 && 5 / 2 + 1 == 3 && 7 / 2 + 1 == 4);
    bool meet = true, exact = true;
    for (int n = 1; n <= 9; ++n) meet &= smallest_overlap(n, n / 2 + 1, n / 2 + 1) >= 1;
    for (int n = 1; n <= 8; ++n)
        for (int w = 1; w <= n; ++w)
            for (int r = 1; r <= n; ++r) exact &= smallest_overlap(n, w, r) == std::max(0, r + w - n);
    checks.report("all pairs of majorities share a node, for up to 9 nodes", meet);
    checks.report("the smallest overlap is exactly R + W − N, or 0 if R + W ≤ N (all N ≤ 8)", exact);

    int missed_enough = 0, missed_few = 0;
    for (int run = 0; run < 20000; ++run) {
        std::vector<int> version(5, 1);
        for (const i64 node : rng.choice(5, 3, false)) version[static_cast<std::size_t>(node)] = 2;
        const std::vector<i64> asked = rng.choice(5, 3, false);
        int best3 = 0, best2 = 0;
        for (std::size_t i = 0; i < 3; ++i) {
            const int v = version[static_cast<std::size_t>(asked[i])];
            best3 = std::max(best3, v);
            if (i < 2) best2 = std::max(best2, v);
        }
        missed_enough += best3 < 2;
        missed_few += best2 < 2;
    }
    checks.report("20,000 random reads: asking 3 of 5 never misses a write on 3, asking 2 does",
                  missed_enough == 0 && near(missed_few / 20000.0, 0.1, 0.01),
                  f("{} and {} misses", missed_enough, missed_few));
    checks.report("f = 1, 2, 3 crashes need 3, 5, 7 nodes",
                  nodes_needed(1, false) == 3 && nodes_needed(2, false) == 5 && nodes_needed(3, false) == 7);
    checks.report("f = 1, 2, 3 liars need 4, 7, 10 nodes",
                  nodes_needed(1, true) == 4 && nodes_needed(2, true) == 7 && nodes_needed(3, true) == 10);

    checks.report("14 pieces in 3 zones: one has ≥ 5; 24 partitions, 5 consumers: ≥ 5 and ≤ 4",
                  round_up(14, 3) == 5 && round_up(24, 5) == 5 && 24 / 5 == 4);
    bool block = true;
    for (const unsigned changed : groups(16, 3)) {
        bool same = false;
        for (int b = 0; b < 4; ++b) same |= (changed >> (4 * b) & 15u) == 0;
        block &= same;
    }
    checks.report("any 3 changed bits of 16 leave one of 4 blocks unchanged (all 560 cases)",
                  block && binomial(16, 3) == 560);
    checks.report("60,000 attempts from 20,000 addresses: 3 each; 100,000 events, 100 counters: 1,000",
                  60000 / 20000 == 3 && 100000 / 100 == 1000 && 4097 > 4096 && round_up(5, 2) == 3);
    bool never = true;
    for (int places = 1; places <= 20; ++places) {  // a cache that removes the key unused for the longest time
        std::vector<int> cache;                     // oldest first
        for (int step = 0; step < 10 * places; ++step) {
            const int key = step % (places + 1);
            const auto at = std::find(cache.begin(), cache.end(), key);
            never &= at == cache.end();
            if (at != cache.end())
                cache.erase(at);
            else if (static_cast<int>(cache.size()) == places)
                cache.erase(cache.begin());
            cache.push_back(key);
        }
    }
    checks.report("C + 1 keys in a loop through C places: never a hit (C = 1 to 20)", never);
    const double digits = 4096 * std::log10(2.0);
    checks.report("2^4096 states: enough for 1,233 digits, not for 1,234", digits > 1233 && digits < 1234,
                  f("10^{:.2f}", digits));
    checks.report("Aurora: a read asks 3 of 6, two writes share 2, and 2 copies may be lost",
                  smallest_overlap(6, 4, 3) == 1 && smallest_overlap(6, 4, 2) == 0 && smallest_overlap(6, 4, 4) == 2 &&
                      6 - 2 >= 4);
}

// ---------------------------------------------------------------- 6. inclusion and exclusion

void overlaps(Checks& checks, Generator& rng) {
    checks.section("6. Inclusion and exclusion");
    std::set<std::string> visitors = {"Ana", "Ben", "Cem", "Dana"};
    for (const char* name : {"Cem", "Dana", "Eva"}) visitors.insert(name);
    checks.report("4 + 3 − 2 = 5 visitors", visitors.size() == 5);
    checks.report("the reading list: 86 + 37 − 22 = 101 = 64 + 22 + 15",
                  86 + 37 - 22 == 101 && 86 - 22 == 64 && 37 - 22 == 15 && 64 + 22 + 15 == 101);
    bool holds = true, between = true;
    for (int run = 0; run < 300; ++run) {
        const int sets = 1 + run % 5;
        std::vector<unsigned> in(200, 0);  // bit s: this thing is in set s
        for (unsigned& m : in)
            for (int s = 0; s < sets; ++s) m |= (rng.random() < 0.3 ? 1u : 0u) << s;
        i64 formula = 0, single = 0, largest = 0;
        for (unsigned which = 1; which < 1u << sets; ++which) {
            const i64 common = std::count_if(in.begin(), in.end(), [&](unsigned m) { return (m & which) == which; });
            formula += std::popcount(which) % 2 ? common : -common;
            if (std::popcount(which) == 1) {
                single += common;
                largest = std::max(largest, common);
            }
        }
        const i64 any = std::count_if(in.begin(), in.end(), [](unsigned m) { return m != 0; });
        holds &= formula == any;
        between &= any >= largest && any <= single;
    }
    checks.report("300 random collections of 1 to 5 sets: the formula finds the size of the union", holds);
    checks.report("the union lies between the largest set and the plain sum", between);
    bool once = true;
    for (int m = 1; m <= 30; ++m) {
        i64 times = 0;
        for (int k = 1; k <= m; ++k) times += k % 2 ? binomial(m, k) : -binomial(m, k);
        once &= times == 1;
    }
    checks.report("a thing in m sets is counted exactly once, for m = 1 to 30", once);

    // 1,000 nodes in 333 groups of 3 (one node is left over); 10 random nodes die.
    const double one = choose(997, 7) / choose(1000, 10);
    double exact = 0;
    for (int j = 1; j <= 3; ++j)
        exact += (j % 2 ? 1 : -1) * choose(333, j) * choose(1000 - 3 * j, 10 - 3 * j) / choose(1000, 10);
    checks.report("the chance to lose one of 333 groups: the plain sum 333p is close and not too small",
                  333 * one >= exact && 333 * one - exact < 1e-4 * exact && near(exact, 0.00024, 5e-6),
                  f("{:.3e} and {:.3e}", 333 * one, exact));
    checks.report("two sets of 1,000,000 with 5,000 in both: 1% errors are 10,000 and about 20,000",
                  0.01 * 1000000 == 10000 && near(0.01 * (2000000 - 5000), 20000, 100));
    checks.report("requests: 300 + 500 − 120 = 680 with a problem, 9,320 fine",
                  300 + 500 - 120 == 680 && 10000 - 680 == 9320);
}

// ---------------------------------------------------------------- 7. fenceposts and windows

void fenceposts(Checks& checks, Generator& rng) {
    checks.section("7. Fenceposts and windows");
    int ports = 0;
    for (int p = 32768; p <= 60999; ++p) ++ports;
    checks.report("ports 32768 to 60999: 28,232", ports == 28232 && 60999 - 32768 + 1 == 28232);
    bool windows = true, multiples = true, inside = true;
    for (int n = 1; n <= 40; ++n)
        for (int k = 1; k <= n; ++k)
            for (int s = 1; s <= 6; ++s) {
                int places = 0;
                for (int start = 0; start + k <= n; start += s) ++places;
                windows &= places == (n - k) / s + 1;
            }
    checks.report("places of a window: ⌊(n − k)/s⌋ + 1, for all n ≤ 40 and s ≤ 6 (10, 4, 2: 4 places)",
                  windows && (10 - 4) / 2 + 1 == 4);
    const int too_long = 5, row = 3;
    checks.report("a window that does not fit: C++ says (3 - 5) / 4 + 1 = 1, but there is no place",
                  (row - too_long) / 4 + 1 == 1);
    for (int m = 1; m <= 12; ++m) {
        int found = 0;
        for (int n = 1; n <= 60; ++n) {
            found += n % m == 0;
            multiples &= found == n / m;
        }
        for (int L = 1; L <= 40; ++L) {
            int most = 0, least = L;
            for (int from = 0; from < m; ++from) {
                int hits = 0;
                for (int t = from; t < from + L; ++t) hits += t % m == 0;
                most = std::max(most, hits);
                least = std::min(least, hits);
            }
            inside &= most == round_up(L, m) && least == L / m;
        }
    }
    checks.report("multiples of m up to n: ⌊n/m⌋ (5 up to 23: 4)", multiples && 23 / 5 == 4);
    checks.report("an interval of length L has at most ⌈L/m⌉ multiples; 12 s and a job every 60 s: 1",
                  inside && round_up(12, 60) == 1);
    const std::vector<int> cells = {4, 5, 6, 9, 10, 14};
    int jumps = 0;
    for (std::size_t i = 1; i < cells.size(); ++i) jumps += cells[i] != cells[i - 1] + 1;
    checks.report("4 5 6, 9 10, 14: 2 jumps, 3 runs", jumps == 2);
    checks.report("224 pixels, window 7, step 2, padding 3: 111 + 1 = 112",
                  (224 + 6 - 7) / 2 == 111 && (224 + 6 - 7) / 2 + 1 == 112);

    const auto chunks = [](int length_of_text) {
        int count = 1;
        for (int start = 0; start + 1000 < length_of_text; start += 800) ++count;
        return count;
    };
    bool chunking = chunks(3641) == 5;
    for (int n = 201; n <= 12000; ++n) chunking &= chunks(n) == round_up(n - 200, 800);
    checks.report("chunks of 1,000 with 200 repeated: ⌈(length − 200)/800⌉; 3,641 characters: 5", chunking);
    bool twice = true;
    for (int t = 10; t < 200; ++t) {
        int in = 0;
        for (int start = 0; start <= t; start += 5) in += t < start + 10;
        twice &= in == 2;
    }
    checks.report("windows of 10 s every 5 s: every event is in 2 of them", twice);

    std::vector<double> times = rng.uniform(0, 60, 400);
    std::sort(times.begin(), times.end());
    std::size_t oldest = 0, busiest = 0, slow = 0;
    for (std::size_t j = 0; j < times.size(); ++j) {
        while (times[oldest] <= times[j] - 1) ++oldest;
        busiest = std::max(busiest, j - oldest + 1);
        slow = std::max(slow, static_cast<std::size_t>(std::count_if(times.begin(), times.end(), [&](double t) {
                            return t > times[j] - 1 && t <= times[j];
                        })));
    }
    checks.report("the busiest second: j − i + 1 agrees with counting every second", busiest == slow,
                  f("{} requests", busiest));
    checks.report("101 words in 5 s: 0.05 s for each of the 100 waits", near(5.0 / (101 - 1), 0.05));
    int waits = 10;
    for (int minutes = 1; minutes <= 256; minutes *= 2) ++waits;
    checks.report("9 + 10 = 19 waits, 20 tries", waits == 19 && waits + 1 == 20);
    checks.report("records 1000 to 1009: the next one is 1010, and 1010 − 1000 = 10",
                  1009 - 1000 + 1 == 10 && 1010 - 1000 == 10);
}

// ---------------------------------------------------------------- 8. practice and interview

void practice(Checks& checks) {
    checks.section("8. Practice and interview check");
    checks.report("1: 336 / 6 = 56 groups of 3 of 8", 8 * 7 * 6 == 336 && binomial(8, 3) == 56);
    checks.report("2: window 4 on 20 samples, step 3: 5 steps, 6 places", 16 / 3 == 5 && (20 - 4) / 3 + 1 == 6);
    checks.report("3: from 10:00 to 11:00 every 5 minutes: 13 runs", 60 / 5 + 1 == 13);
    checks.report("4: 7 copies, W = 5: R = 3; 2 may be down for writes, 4 for reads",
                  smallest_overlap(7, 5, 3) == 1 && smallest_overlap(7, 5, 2) == 0 && 7 - 5 == 2 && 7 - 3 == 4);
    const i64 buckets = length(picks(16, 4, false, true));
    checks.report("5: 3,876 sorted buckets: 12 bits instead of 16", buckets == 3876 && binomial(19, 4) == 3876 &&
                                                                        near(std::log2(3876.0), 11.9, 0.05) &&
                                                                        buckets <= 1 << 12 && buckets > 1 << 11);
    checks.report("6: 435 connections become 135", binomial(30, 2) == 435 && 3 * binomial(10, 2) == 135);
    checks.report("7: 10! orders take 3.6 s, 15! orders 15 days",
                  near(static_cast<double>(factorial(10)) / 1e6, 3.6, 0.05) &&
                      near(static_cast<double>(factorial(15)) / 1e6 / 86400, 15, 0.2),
                  f("{:.1f} days", static_cast<double>(factorial(15)) / 1e6 / 86400));
    checks.report("8: 30,000 + 20,000 − 45,000 = 5,000", 30000 + 20000 - 45000 == 5000);
    const auto cuts = [](int digits) {  // all lists of piece lengths that add up to the number of digits
        const std::function<int(int)> count = [&](int left) {
            int n = left == 0;
            for (int piece = 1; piece <= left; ++piece) n += count(left - piece);
            return n;
        };
        return count(digits);
    };
    checks.report("9: 6 digits can be cut in 32 ways, 4 digits in 8", cuts(6) == 32 && cuts(4) == 8);
    double cards = 1;
    for (int i = 2; i <= 25; ++i) cards *= i;
    const double seeds = std::pow(2.0, 64);
    checks.report("10: 1.8e19 seeds, 1.6e25 orders: fewer than 1 in 800,000 can appear",
                  near(seeds / 1e19, 1.8, 0.05) && near(cards / 1e25, 1.6, 0.05) && cards / seeds > 800000,
                  f("1 in {:,.0f}", cards / seeds));
    checks.report("11: 14 pieces need 4 zones", round_up(14, 3) == 5 && round_up(14, 4) == 4);
    checks.report("12: 4 servers survive one failure, 5 survive two", 4 - (4 / 2 + 1) == 1 && 5 - (5 / 2 + 1) == 2);
    checks.report("interview 9: two processes with 10 steps: 184,756 orders", binomial(20, 10) == 184756);
}

}  // namespace

int main() {
    Checks checks("Counting");
    Generator rng(0);
    Random digits(0);
    multiply_and_add(checks, digits);
    orders(checks);
    choices(checks, rng);
    links(checks, rng);
    pigeonholes(checks, rng);
    overlaps(checks, rng);
    fenceposts(checks, rng);
    practice(checks);
    return checks.finish();
}
