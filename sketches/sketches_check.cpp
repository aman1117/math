/// Checks every formula and every number of sketches/README.md: by hand, by listing all cases, or by
/// simulation with the small structures of tiny.hpp. If the text says it, this program computes it.
#include <functional>
#include <numbers>
#include <numeric>
#include <set>

#include "common/check.hpp"
#include "common/stats.hpp"
#include "sketches/tiny.hpp"

using namespace sketches;
using Names = std::vector<std::string>;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// Equal up to a relative error.
bool close(double a, double b, double relative) { return std::abs(a - b) <= relative * std::abs(b); }

const Names NAMES = {"ana",  "ben",  "cleo", "dan",  "eva",  "finn", "gita", "hugo", "ivan",
                     "jana", "kai",  "lena", "mia",  "noah", "olga", "paul", "quin", "rosa",
                     "sam",  "tina", "uma",  "vera", "will", "xena", "yuri", "zoe"};
const Names FIRST(NAMES.begin(), NAMES.begin() + 8);

std::vector<u64> seeds_from(u64 first, int count) {
    std::vector<u64> s(static_cast<std::size_t>(count));
    std::iota(s.begin(), s.end(), first);
    return s;
}

/// Root of the average squared relative error.
double typical_error(const std::vector<double>& estimates, double truth) {
    double s = 0;
    for (const double e : estimates) s += (e / truth - 1) * (e / truth - 1);
    return std::sqrt(s / static_cast<double>(estimates.size()));
}

// ------------------------------------------------------------------------------------------------

void hashing(Checks& checks, Generator& rng) {
    checks.section("1. Hashing as fair throwing");
    const std::vector<double> shown = {0.145, 0.600, 0.883, 0.063, 0.420, 0.167, 0.962, 0.771};
    const std::vector<int> buckets = {1, 4, 7, 0, 3, 1, 7, 6};
    bool table = true;
    std::vector<int> held(8);
    for (std::size_t i = 0; i < FIRST.size(); ++i) {
        table &= near(spot(FIRST[i]), shown[i], 5e-4) && bucket(spot(FIRST[i]), 8) == buckets[i];
        ++held[static_cast<std::size_t>(buckets[i])];
    }
    checks.report("the table of eight names, and zoe's bucket 0 with only dan in it",
                  table && near(spot("zoe"), 0.105, 5e-4) && bucket(spot("zoe"), 8) == 0 && held[0] == 1);
    checks.report("buckets 2 and 5 are empty, 1 and 7 hold two names",
                  held[2] == 0 && held[5] == 0 && held[1] == 2 && held[7] == 2);
    checks.report("hash join: 2,000 · 500 = 1,000,000 comparisons against 2,000 + 500 steps",
                  2000 * 500 == 1000000 && 2000 + 500 == 2500);

    // 20,000 random functions: average and spread of one bucket with n = 40 keys, m = 8 buckets.
    std::vector<double> count;
    for (u64 seed = 0; seed < 20000; ++seed) {
        int c = 0;
        for (u64 k = 0; k < 40; ++k) c += bucket(spot(k, seed), 8) == 3;
        count.push_back(c);
    }
    checks.report("40 keys in 8 buckets: 5 ± √(5 · 7/8) per bucket",
                  near(average(count), 5, 0.06) && close(std_dev(count), std::sqrt(5 * 7 / 8.0), 0.02),
                  f("{:.2f} ± {:.2f}", average(count), std_dev(count)));
    checks.report("5 million devices on 600 partitions: 8,333 ± 91, that is 1.1%",
                  near(5e6 / 600, 8333, 0.5) && near(std::sqrt(5e6 / 600 * (599.0 / 600)), 91, 0.5) &&
                      near(91 / 8333.0, 0.011, 1e-4));
    checks.report("the spread: 100% at 1 key per bucket, 10% at 100, 0.3% at 100,000",
                  near(1 / std::sqrt(100.0), 0.1) && near(1 / std::sqrt(1e5), 0.003, 2e-4));

    double tries = 0;
    for (int i = 0; i < 100000; ++i) {
        do ++tries;
        while (rng.random() < 0.9);
    }
    checks.report("a table that is 90% full: 1/(1 − 0.9) = 10 tries, half full: 2, 99% full: 100",
                  close(tries / 100000, 10, 0.02) && near(1 / (1 - 0.5), 2) && near(1 / (1 - 0.99), 100),
                  f("{:.2f}", tries / 100000));
    // The same table, but a taken slot sends the key to the NEXT slot. A search costs 1 + (length of the taken run from
    // here on).
    const std::size_t slots = 200000;
    std::vector<bool> taken(slots);
    for (std::size_t key = 0; key < slots * 9 / 10; ++key) {
        auto at = static_cast<std::size_t>(rng.integers(static_cast<i64>(slots)));
        while (taken[at]) at = (at + 1) % slots;
        taken[at] = true;
    }
    double steps = 0;
    for (std::size_t start = 0; start < slots; ++start) {
        std::size_t at = start;
        for (++steps; taken[at]; at = (at + 1) % slots) ++steps;
    }
    checks.report("trying the next slot instead: about 50 tries at 90%",
                  close(steps / static_cast<double>(slots), 50, 0.12), f("{:.1f}", steps / static_cast<double>(slots)));
    checks.report("ten billion 8-byte numbers in a half-full table: 160 GB", near(1e10 * 8 / 0.5, 160e9));

    int kept = 0, both = 0, a = 0, b = 0;
    for (u64 id = 0; id < 200000; ++id) {
        kept += spot(id) < 0.01;
        const bool x = spot(id, 7) < 0.5, y = spot(id, 8) < 0.5;
        a += x;
        b += y;
        both += x && y;
    }
    checks.report("\"keep it if the number is below 0.01\" keeps 1%", close(kept / 200000.0, 0.01, 0.07),
                  f("{:.2%}", kept / 200000.0));
    checks.report(
        "two salts split independently: a quarter of the users is in both halves",
        near(both / 200000.0, 0.25, 0.005) && near(a / 200000.0, 0.5, 0.005) && near(b / 200000.0, 0.5, 0.005));
}

void consistent_hashing(Checks& checks) {
    checks.section("2. Consistent hashing");
    int stay = 0;
    for (int h = 0; h < 12; ++h) stay += h % 3 == h % 4;
    bool rule = stay == 3;
    for (int n = 2; n <= 30; ++n) {
        int same = 0;
        for (int h = 0; h < n * (n + 1); ++h) same += h % n == h % (n + 1);
        rule &= same == n;
    }
    checks.report("hash mod N: only N of N(N + 1) numbers stay (N = 2 ... 30), 3 of 12 for 3 → 4 servers", rule);
    checks.report("10 → 11 servers: 91% of the keys move", near(10 / 11.0, 0.91, 1e-3));

    Ring ring;
    ring.points = {{0.20, 0}, {0.50, 1}, {0.80, 2}};
    std::string before, after;
    for (const std::string& n : FIRST) before += static_cast<char>('A' + ring.owner(spot(n)));
    ring.points[0.65] = 3;
    for (const std::string& n : FIRST) after += static_cast<char>('A' + ring.owner(spot(n)));
    checks.report("the ring of the text: only ben moves, from C to D", before == "ACAABAAC" && after == "ADAABAAC",
                  before + " → " + after);

    // The share that moves, the spread of the shares and the fullest server, on random rings.
    double moved = 0, square = 0, fullest_share = 0;
    const int rings = 20000;
    for (u64 seed = 0; seed < rings; ++seed) {
        Ring r;
        for (int s = 0; s < 10; ++s) r.add(s, 1, seed);
        const std::vector<double> share = r.shares(10);
        square += share[0] * share[0] / rings;
        fullest_share += *std::max_element(share.begin(), share.end()) * 10 / rings;
        r.add(10, 1, seed);
        moved += r.shares(11)[10] / rings;
    }
    checks.report("a new server takes 1/(N + 1) of the ring on average", close(moved, 1 / 11.0, 0.03),
                  f("{:.4f} against {:.4f}", moved, 1 / 11.0));
    checks.report("two keys meet on a given server with probability 1/N · (v + 1)/(Nv + 1)",
                  close(square, 0.1 * 2 / 11, 0.05), f("{:.4f} against {:.4f}", square, 0.1 * 2 / 11));
    checks.report("the fullest of 10 servers with one point each has 1 + 1/2 + ... + 1/10 = 2.9 times the fair share",
                  close(fullest_share, 2.929, 0.02), f("{:.2f}", fullest_share));
    const auto spread = [](double n, double v) { return std::sqrt((n - 1) / (n * v + 1)); };
    checks.report(
        "spread for 10 servers: 90%, 9.5%, 3.0% with 1, 100, 1,000 points",
        near(spread(10, 1), 0.90, 5e-3) && near(spread(10, 100), 0.095, 5e-4) && near(spread(10, 1000), 0.030, 5e-4));
    checks.report("3 servers with 12 points: 23%", near(spread(3, 12), 0.23, 5e-3));
    double measured = 0;
    for (u64 seed = 0; seed < 400; ++seed) {
        Ring r;
        for (int s = 0; s < 10; ++s) r.add(s, 100, seed);
        for (const double x : r.shares(10)) measured += (10 * x - 1) * (10 * x - 1) / 4000;
    }
    checks.report("measured with 100 points", close(std::sqrt(measured), spread(10, 100), 0.05),
                  f("{:.1%}", std::sqrt(measured)));
    Ring picture;
    for (int s = 0; s < 3; ++s) picture.add(s, 12, 13);
    const std::vector<double> p = picture.shares(3);
    checks.report("the ring in the picture: 28%, 40%, 32%",
                  near(p[0], 0.28, 5e-3) && near(p[1], 0.40, 5e-3) && near(p[2], 0.32, 5e-3));

    // Rendezvous: the highest h(key, server) wins. Jump: at the n-th server a key moves with probability 1/n.
    int to_new = 0, elsewhere = 0;
    std::vector<int> jump(10);
    double jumps = 0;
    const int keys = 60000;
    for (u64 key = 0; key < keys; ++key) {
        int best = 0;
        double high = -1;
        for (int s = 0; s < 10; ++s)
            if (const double u = spot(key, 1000 + static_cast<u64>(s)); u > high) {
                high = u;
                best = s;
            }
        const int now = spot(key, 1010) > high ? 10 : best;
        to_new += now == 10;
        elsewhere += now != 10 && now != best;
        int at = 0;
        for (int n = 2; n <= 10; ++n)
            if (spot(key, 2000 + static_cast<u64>(n)) < 1.0 / n) {
                at = n - 1;
                ++jumps;
            }
        ++jump[static_cast<std::size_t>(at)];
    }
    checks.report("rendezvous: 1/11 of the keys move, all of them to the new server",
                  close(to_new / static_cast<double>(keys), 1 / 11.0, 0.04) && elsewhere == 0);
    bool fair = true;
    for (const int c : jump) fair &= close(c, keys / 10.0, 0.05);
    checks.report("jump: all ten servers get a tenth, after 1/2 + 1/3 + ... + 1/10 = 1.9 jumps",
                  fair && close(jumps / keys, 1.929, 0.02),
                  f("{:.2f} jumps, ln 10 = {:.2f}", jumps / keys, std::log(10)));
    checks.report("40 servers, one dies: 2.5% move, 97.5% with the remainder; 100 points: spread 9.9%",
                  near(1 / 40.0, 0.025) && near(1 - 1 / 40.0, 0.975) && near(spread(40, 100), 0.099, 5e-4));
}

void bloom(Checks& checks) {
    checks.section("3. Bloom filters");
    checks.report("50 billion pages: 400 GB with 8 bytes each, 60 GB with 9.6 bits each",
                  near(5e10 * 8, 400e9) && near(5e10 * 9.6 / 8, 60e9));
    Bloom tiny(10, {1, 9});
    for (const char* n : {"ana", "ben", "cleo"}) tiny.add(std::string(n));
    const auto places = [&](const std::string& n) {
        return std::vector<std::size_t>{tiny.place(n, 1), tiny.place(n, 9)};
    };
    using P = std::vector<std::size_t>;
    checks.report("ana 4 and 0, ben 1 and 6, cleo 7 and 4, dan 1 and 8, eva 7 and 1",
                  places("ana") == P{4, 0} && places("ben") == P{1, 6} && places("cleo") == P{7, 4} &&
                      places("dan") == P{1, 8} && places("eva") == P{7, 1});
    checks.report("five of ten bits are 1; dan: certainly not, eva: maybe (wrong)",
                  near(tiny.share_of_ones(), 0.5) && !tiny.maybe(std::string("dan")) && tiny.maybe(std::string("eva")));

    // Exact rate of the tiny filter: follow the number of ones through 6 throws at 10 bits.
    std::vector<double> ones(11);
    ones[0] = 1;
    for (int t = 0; t < 6; ++t) {
        std::vector<double> next(11);
        for (std::size_t x = 0; x <= 10; ++x) {
            next[x] += ones[x] * static_cast<double>(x) / 10;
            if (x < 10) next[x + 1] += ones[x] * static_cast<double>(10 - x) / 10;
        }
        ones = next;
    }
    double exact = 0;
    for (std::size_t x = 0; x <= 10; ++x) exact += ones[x] * static_cast<double>(x * x) / 100;
    const auto rate = [](double bits_per_key, double k) { return std::pow(1 - std::exp(-k / bits_per_key), k); };
    checks.report("tiny filters: 22.6% exactly, 22.0% with (1 − 1/m)^kn, 20.4% by the formula",
                  near(exact, 0.226, 5e-4) && near(std::pow(1 - std::pow(0.9, 6), 2), 0.220, 5e-4) &&
                      near(rate(10 / 3.0, 2), 0.204, 5e-4));

    const u64 keys = 5000, asked = 100000;
    Bloom filter(static_cast<int>(10 * keys), seeds_from(50, 7));
    for (u64 k = 0; k < keys; ++k) filter.add(k);
    u64 missing = 0, maybe = 0;
    for (u64 k = 0; k < keys; ++k) missing += !filter.maybe(k);
    for (u64 k = 0; k < asked; ++k) maybe += filter.maybe(keys + k);
    checks.report("an added key always gets a \"maybe\"", missing == 0);
    checks.report("10 bits per key, 7 functions: 0.8% of the strangers",
                  near(rate(10, 7), 0.0082, 5e-5) && close(static_cast<double>(maybe) / asked, rate(10, 7), 0.15),
                  f("{:.2%} against {:.2%}", static_cast<double>(maybe) / asked, rate(10, 7)));
    checks.report("half of its bits are 1", near(filter.share_of_ones(), 0.5, 0.01),
                  f("{:.1%}", filter.share_of_ones()));

    bool symmetric = true, rises = true;
    const auto g = [](double z) { return std::log(z) * std::log(1 - z); };
    const auto q = [](double z) { return (1 - z) * std::log(1 - z) - z * std::log(z); };
    for (double z = 0.001; z < 0.4995; z += 0.001) {
        symmetric &= near(g(z), g(1 - z));
        rises &= g(z + 0.0005) > g(z) && q(z) > 0;
    }
    checks.report("ln z · ln(1 − z) is symmetric and rises up to the middle (0.48)",
                  symmetric && rises && near(g(0.5), 0.48, 5e-4) && near(q(0.5), 0));
    bool best = true;
    for (const double b : {5.0, 8.0, 10.0, 16.0}) {
        const double k = b * std::log(2);
        for (double other = 0.5; other < 3 * k; other += 0.1) best &= rate(b, k) <= rate(b, other) + 1e-15;
        best &= close(rate(b, k), std::exp2(-k), 1e-9);
    }
    checks.report("k = m/n · ln 2 beats every other k, and gives (1/2)^k", best && near(10 * std::log(2), 6.9, 0.05));
    checks.report("1%: 6.6 halvings, 9.6 bits per key. 0.1%: 10 halvings, 14.4 bits",
                  near(std::log2(100), 6.6, 0.05) && near(std::log2(100) / std::log(2), 9.6, 0.02) &&
                      near(std::log2(1000), 9.97, 5e-3) && near(std::log2(1000) / std::log(2), 14.4, 0.03) &&
                      near(1 / std::log(2), 1.44, 3e-3));
    checks.report("with 1, 7 and 15 functions: 9.5%, 0.8%, 2.3%",
                  near(rate(10, 1), 0.095, 5e-4) && near(rate(10, 15), 0.023, 5e-4));
    checks.report("1,000 questions, 10 about added pages: 10 right and 9.9 wrong \"maybe\" answers",
                  near(990 * 0.01, 9.9));
    checks.report("twice the planned keys: 14% instead of 0.8%", near(rate(5, 7), 0.14, 3e-3), f("{:.1%}", rate(5, 7)));
    checks.report("10 million keys at 0.1%: 18 MB", near(1e7 * 14.4 / 8, 18e6));
    checks.report("cuckoo filter: 8 comparisons of 12-bit fingerprints, at most 0.2%", near(8 / 4096.0, 0.002, 5e-5));
}

void frequencies(Checks& checks, Generator& rng) {
    checks.section("4. Count-Min and heavy hitters");
    const Names stream = {"ana", "ben", "ana", "cleo", "ana", "ben", "dan", "ana", "ben", "ana"};
    CountMin table(4, {1, 8});
    Survivors<std::string> two{3};
    std::string states;
    for (const std::string& n : stream) {
        table.add(n);
        two.see(n);
        for (const auto& [name, c] : two.counters) states += f("{}{}", name[0], c);
        states += " ";
    }
    checks.report("the table: 4 5 1 0 and 6 1 3 0",
                  table.rows == std::vector<std::vector<i64>>{{4, 5, 1, 0}, {6, 1, 3, 0}});
    checks.report("answers: ana 5, ben 3, cleo 1 are right, dan is 4 instead of 1",
                  table.estimate(std::string("ana")) == 5 && table.estimate(std::string("ben")) == 3 &&
                      table.estimate(std::string("cleo")) == 1 && table.estimate(std::string("dan")) == 4);
    checks.report("ε = 0.1%, δ = 1%: 2,719 counters · 5 rows = 13,595, 54 KB",
                  std::ceil(std::numbers::e / 0.001) == 2719 && std::ceil(std::log(100)) == 5 && 2719 * 5 == 13595 &&
                      near(13595 * 4 / 1000.0, 54, 0.5));
    const auto cost = [](double c) { return c / std::log(c); };
    bool smallest = true;
    for (double c = 1.1; c < 10; c += 0.01) smallest &= cost(c) >= std::numbers::e - 1e-12;
    checks.report("c / ln c: 2.89 for 2, 2.73 for 3, smallest for e",
                  near(cost(2), 2.89, 6e-3) && near(cost(3), 2.73, 5e-3) && smallest);

    // A Zipf-like stream: item i comes with a probability proportional to 1/i.
    const int items = 3000, events = 60000, w = 100, rows = 4;
    std::vector<double> weight;
    for (int i = 1; i <= items; ++i) weight.push_back(1.0 / i + (weight.empty() ? 0 : weight.back()));
    std::vector<i64> truth(items);
    CountMin sketch(w, seeds_from(70, rows));
    Survivors<int> heavy{50};
    for (int e = 0; e < events; ++e) {
        const auto item =
            std::upper_bound(weight.begin(), weight.end() - 1, rng.random() * weight.back()) - weight.begin();
        ++truth[static_cast<std::size_t>(item)];
        sketch.add(static_cast<u64>(item));
        heavy.see(static_cast<int>(item));
    }
    double row_error = 0;
    int too_low = 0, too_high = 0, row_above = 0;
    const double limit = std::numbers::e * events / w;
    for (int i = 0; i < items; ++i) {
        const i64 t = truth[static_cast<std::size_t>(i)], x = sketch.estimate(static_cast<u64>(i));
        too_low += x < t;
        too_high += static_cast<double>(x - t) > limit;
        const double first = static_cast<double>(sketch.counter(static_cast<u64>(i), 0) - t);
        row_error += first / items;
        row_above += first > limit;
    }
    checks.report("never too low (3,000 items, 60,000 events)", too_low == 0);
    checks.report("the average error of one row is at most N/w (up to chance)", row_error < 1.25 * events / w,
                  f("{:.0f}, limit {}", row_error, events / w));
    checks.report(
        "one row is more than e·N/w off in fewer than 1/e of the cases, all 4 in fewer than e^−4",
        row_above < items / std::numbers::e && too_high <= items * std::exp(-4),
        f("{:.1%} and {:.2%}", row_above / static_cast<double>(items), too_high / static_cast<double>(items)));

    checks.report("Misra-Gries by hand ends with ana 3 and ben 1 after 2 cancellations",
                  states == "a1 a1b1 a2b1 a1 a2 a2b1 a1 a2 a2b1 a3b1 " && two.cancellations == 2, states);
    bool found = true, bounded = true;
    for (int i = 0; i < items; ++i) {
        const i64 t = truth[static_cast<std::size_t>(i)], c = heavy.counters.contains(i) ? heavy.counters.at(i) : 0;
        found &= t * 50 <= events || c > 0;
        bounded &= c <= t && (t - c) * 50 <= events;
    }
    checks.report("49 counters keep every item above 1/50 of the stream, and no count is more than N/50 too low",
                  found && bounded && heavy.cancellations * 50 <= events,
                  f("{} cancellations, limit {}", heavy.cancellations, events / 50));
    checks.report("20 million requests, k = 100: at most 200,000 too low", near(20e6 / 100, 200000));
}

void distinct(Checks& checks, Generator& rng) {
    checks.section("5. HyperLogLog");
    const auto least_of = [](std::size_t from, std::size_t to) {
        double least = 1;
        for (std::size_t i = from; i < to; ++i) least = std::min(least, spot(NAMES[i]));
        return least;
    };
    const double dan = least_of(0, 16), vera = least_of(16, 26);
    checks.report("16 people: dan's 0.063 is the smallest, 1/0.063 = 15.9, first 1 at place 4",
                  dan == spot("dan") && near(dan, 0.063, 5e-4) && near(1 / 0.063, 15.9, 0.05) &&
                      near(Distinct::power_of_two_below(dan), 1 / 16.0));
    checks.report("10 others: vera's 0.027 is the smallest, 1/0.027 = 37",
                  vera == spot("vera") && near(vera, 0.027, 5e-4) && near(1 / 0.027, 37, 0.1));
    checks.report("0.063 in binary starts with 0.0001000, and 16 numbers are 1/16 = 0.0625 apart",
                  static_cast<int>(dan * 128) == 0b0001000 && near(1 / 16.0, 0.0625));
    checks.report("16,384 groups of 6 bits: 12 KB, 0.81%", 16384 * 6 / 8 == 12288 && near(1.04 / 128, 0.0081, 5e-5));

    int wrong = 0;
    for (int r = 0; r < 100000;
         ++r) {  // 1/smallest for 1,000 visitors; the smallest is drawn directly: P(all above x) = (1 − x)^1000
        const double answer = 1 / (1 - std::pow(1 - rng.random(), 0.001));
        wrong += answer > 3000 || answer < 1000 / 3.0;
    }
    checks.report("one group is wrong by more than a factor of 3 in one third of all cases",
                  near(wrong / 1e5, 1.0 / 3, 0.01) && near(1 - std::exp(-1 / 3.0) + std::exp(-3), 1.0 / 3, 1e-3),
                  f("{:.1%}", wrong / 1e5));
    double first = 0, second = 0;
    const int runs = 200000, n = 20;
    for (int r = 0; r < runs; ++r) {
        double s = 1;
        for (int i = 0; i < n; ++i) s = std::min(s, rng.random());
        first += s / runs;
        second += s * s / runs;
    }
    checks.report("the smallest of n = 20: average 1/(n + 1), average square 2/((n + 1)(n + 2))",
                  close(first, 1 / 21.0, 0.01) && close(second, 2 / (21.0 * 22), 0.02),
                  f("{:.4f}, {:.5f}", first, second));
    checks.report("so its standard deviation is about as large as its average",
                  close(std::sqrt(second - first * first), 1 / 21.0, 0.06),
                  f("{:.4f}", std::sqrt(second - first * first)));

    // The table of the text, and the same sums for other positions of 1/n between two powers of two.
    double p_sum = 0, mean = 0, square = 0;
    for (int k = 6; k >= -40; --k) {
        const double t = std::exp2(k), p = std::exp(-t) - std::exp(-2 * t);
        p_sum += p;
        mean += t * p;
        square += t * t * p;
    }
    const std::vector<std::vector<double>> shown = {{0.000, 0.018, 0.117, 0.233, 0.239, 0.172, 0.104, 0.057, 0.061},
                                                    {0.003, 0.072, 0.234, 0.233, 0.119, 0.043, 0.013, 0.004, 0.001},
                                                    {0.021, 0.288, 0.468, 0.233, 0.060, 0.011, 0.002, 0.000, 0.000}};
    bool rows = true;
    std::vector<double> rest = {p_sum, mean, square};  // what is left for the column "less"
    for (int k = 3; k >= -4; --k) {
        const double t = std::exp2(k), p = std::exp(-t) - std::exp(-2 * t);
        const std::vector<double> cell = {p, t * p, t * t * p};
        for (std::size_t i = 0; i < 3; ++i) {
            rows &= near(cell[i], shown[i][static_cast<std::size_t>(3 - k)], 5.1e-4);
            rest[i] -= cell[i];
        }
    }
    for (std::size_t i = 0; i < 3; ++i) rows &= near(rest[i], shown[i][8], 5.1e-4);
    checks.report("the table: all cells, and the sums 1, 0.721 and 1.082",
                  rows && near(p_sum, 1, 1e-9) && near(mean, 0.721, 5e-4) && near(square, 1.082, 5e-4),
                  f("{:.4f} {:.4f}", mean, square));
    const double sd = std::sqrt(square - mean * mean);
    checks.report("variance 0.562, standard deviation 0.750, relative 1.04 = √(3 ln 2 − 1)",
                  near(sd * sd, 0.562, 5e-4) && near(sd, 0.750, 5e-4) && near(sd / mean, 1.04, 2e-3) &&
                      near(sd / mean, std::sqrt(3 * std::log(2) - 1), 2e-4),
                  f("{:.4f}", sd / mean));
    double lo1 = 9, hi1 = 0, lo2 = 9, hi2 = 0;
    for (double shift = 0; shift < 1; shift += 0.01) {
        double m1 = 0, m2 = 0;
        for (int k = 6; k >= -40; --k) {
            const double t = std::exp2(k + shift), p = std::exp(-t) - std::exp(-2 * t);
            m1 += t * p;
            m2 += t * t * p;
        }
        lo1 = std::min(lo1, m1);
        hi1 = std::max(hi1, m1);
        lo2 = std::min(lo2, m2);
        hi2 = std::max(hi2, m2);
    }
    checks.report("for other n the sums change by less than 0.02%, around 1/(2 ln 2) and 3/(4 ln 2)",
                  hi1 / lo1 - 1 < 2e-4 && hi2 / lo2 - 1 < 2e-4 && near((hi1 + lo1) / 2, 1 / (2 * std::log(2)), 1e-5) &&
                      near((hi2 + lo2) / 2, 3 / (4 * std::log(2)), 1e-5),
                  f("{:.5f} to {:.5f}, {:.5f} to {:.5f}", lo1, hi1, lo2, hi2));

    std::vector<double> exact, zeros;
    const int m = 128, visitors = 100 * m;
    for (u64 seed = 0; seed < 1500; ++seed) {
        Distinct d(m);
        for (u64 v = 0; v < static_cast<u64>(visitors); ++v) d.see(spot(v, seed));
        exact.push_back(d.from_exact());
        zeros.push_back(d.from_zeros());
    }
    const double e1 = typical_error(exact, visitors) * std::sqrt(m), e2 = typical_error(zeros, visitors) * std::sqrt(m);
    checks.report("128 groups, 1,500 runs: error · √m is about 1.01 with exact numbers and 1.05 with zeros only",
                  close(e1, 1.008, 0.06) && close(e2, 1.046, 0.06) && e2 > e1, f("{:.3f} and {:.3f}", e1, e2));

    checks.report("linear counting: 1,024 groups, 512 empty, 710 visitors", near(1024 * std::log(2), 710, 0.5));
    std::vector<double> small;
    for (u64 seed = 0; seed < 3000; ++seed) {
        Distinct d(256);
        for (u64 v = 0; v < 256; ++v) d.see(spot(v, seed));
        small.push_back(d.from_empty_groups());
    }
    checks.report("its error at one visitor per group: 0.85/√m",
                  near(std::sqrt(std::numbers::e - 2), 0.85, 3e-3) && close(typical_error(small, 256) * 16, 0.85, 0.05),
                  f("{:.3f}", typical_error(small, 256) * 16));

    Distinct a(64), b(64), together(64);
    for (u64 v = 0; v < 6000; ++v) {
        if (v < 4000) a.see(spot(v));
        if (v >= 2000) b.see(spot(v));
        together.see(spot(v));
        together.see(spot(v));  // everybody comes twice
    }
    for (std::size_t j = 0; j < a.smallest.size(); ++j) a.smallest[j] = std::min(a.smallest[j], b.smallest[j]);
    checks.report("merging two sketches gives exactly the sketch of all visitors, also if everybody comes twice",
                  a.smallest == together.smallest);

    std::vector<double> overlap;
    for (u64 seed = 0; seed < 600; ++seed) {  // 100,000 visitors each, 2,000 of them common, 2^14 groups
        Distinct x(16384), y(16384);
        for (u64 v = 0; v < 100000; ++v) {
            x.see(spot(v, seed));
            y.see(spot(v + 98000, seed));
        }
        const double nx = x.from_zeros(), ny = y.from_zeros();
        for (std::size_t j = 0; j < x.smallest.size(); ++j) x.smallest[j] = std::min(x.smallest[j], y.smallest[j]);
        overlap.push_back(nx + ny - x.from_zeros());
    }
    checks.report("2,000 common visitors of two pages with 100,000 each: typically about 1,200 off",
                  near(typical_error(overlap, 2000) * 2000, 1160, 120),
                  f("{:,.0f} off", typical_error(overlap, 2000) * 2000));
    checks.report("1,024 groups: 768 bytes, 3.25%. 0.5% needs 43,264, so 65,536 groups: 48 KB",
                  1024 * 6 / 8 == 768 && near(1.04 / 32, 0.0325) && near(std::pow(1.04 / 0.005, 2), 43264, 0.5) &&
                      65536 * 6 / 8 == 48 * 1024);
}

void similar(Checks& checks, Generator& rng) {
    checks.section("6. MinHash and LSH");
    checks.report("a billion pages: 5 · 10^17 pairs, 16 years at a billion per second",
                  near(1e9 * (1e9 - 1) / 2, 5e17, 1e9) && near(5e17 / 1e9 / (365.25 * 86400), 16, 0.2));
    const std::set<std::string> a = {"the", "cat", "sat", "on", "mat"}, b = {"the", "cat", "sat", "on", "sofa"};
    const auto first = [](const std::set<std::string>& s, u64 seed) {
        return *std::min_element(s.begin(), s.end(),
                                 [&](const auto& x, const auto& y) { return spot(x, seed) < spot(y, seed); });
    };
    Names in_a, in_b;
    for (u64 seed = 1; seed <= 6; ++seed) {
        in_a.push_back(first(a, seed));
        in_b.push_back(first(b, seed));
    }
    checks.report("the six smallest words of both texts", in_a == Names{"cat", "on", "mat", "the", "cat", "mat"} &&
                                                              in_b == Names{"cat", "on", "sofa", "the", "cat", "sofa"});
    // All 720 orders of the six words: in how many is the first word of A also the first word of B?
    Names words = {"cat", "mat", "on", "sat", "sofa", "the"};
    int equal = 0, orders = 0;
    do {
        const auto head = [&](const std::set<std::string>& s) {
            return *std::find_if(words.begin(), words.end(), [&](const auto& x) { return s.contains(x); });
        };
        equal += head(a) == head(b);
        ++orders;
    } while (std::next_permutation(words.begin(), words.end()));
    checks.report("listing all 720 orders: equal in exactly 4/6 of them", orders == 720 && equal * 6 == orders * 4);
    checks.report("typical error for J = 0.5 and 128 functions: 0.044", near(std::sqrt(0.25 / 128), 0.044, 5e-4));

    const auto curve = [](double s, double bands, double r) { return 1 - std::pow(1 - std::pow(s, r), bands); };
    checks.report("20 bands of 5: 0.2%, 3%, 33% per band; 5%, 47%, 99.96% in total",
                  near(std::pow(0.3, 5), 0.002, 5e-4) && near(std::pow(0.5, 5), 0.03, 2e-3) &&
                      near(std::pow(0.8, 5), 0.33, 3e-3) && near(curve(0.3, 20, 5), 0.05, 3e-3) &&
                      near(curve(0.5, 20, 5), 0.47, 1e-3) && near(curve(0.8, 20, 5), 0.9996, 5e-5));
    checks.report("the switch: (1/20)^(1/5) = 0.55, where one agreeing band is expected (64%)",
                  near(std::pow(1 / 20.0, 0.2), 0.55, 1e-3) && near(20 * std::pow(std::pow(1 / 20.0, 0.2), 5), 1) &&
                      near(curve(std::pow(1 / 20.0, 0.2), 20, 5), 0.64, 3e-3));
    int met = 0;
    const int pairs = 1500;
    for (u64 q = 0; q < pairs; ++q) {  // 40 common elements, 20 more in each set: similarity 0.5
        std::vector<u64> s, t;
        for (u64 i = 0; i < 40; ++i) {
            s.push_back(q * 1000 + i);
            t.push_back(q * 1000 + i);
        }
        for (u64 i = 0; i < 20; ++i) {
            s.push_back(q * 1000 + 100 + i);
            t.push_back(q * 1000 + 200 + i);
        }
        bool any = false;
        for (u64 band = 0; band < 20 && !any; ++band) {
            bool all = true;
            for (u64 r = 0; r < 5 && all; ++r) all = min_hash(s, band * 5 + r) == min_hash(t, band * 5 + r);
            any = all;
        }
        met += any;
    }
    checks.report("1,500 pairs with similarity 0.5 are compared in 47% of the cases",
                  near(met / static_cast<double>(pairs), 0.47, 0.045), f("{:.1%}", met / static_cast<double>(pairs)));

    // SimHash in 20 dimensions: random directions separate two arrows that are 40 degrees apart.
    const double angle = 40 * std::numbers::pi / 180;
    int apart = 0;
    const int planes = 40000;
    for (int i = 0; i < planes; ++i) {
        std::vector<double> d = rng.standard_normal(20);
        const double x = d[0], y = std::cos(angle) * d[0] + std::sin(angle) * d[1];
        apart += (x > 0) != (y > 0);
    }
    checks.report("a random plane separates two arrows with probability θ/180",
                  near(apart / static_cast<double>(planes), 40 / 180.0, 0.01),
                  f("{:.3f} against {:.3f}", apart / static_cast<double>(planes), 40 / 180.0));
    checks.report("64 bits: 8° apart differ in about 3 bits, 90° in 32",
                  near(64 * 8 / 180.0, 3, 0.2) && near(64 * 90 / 180.0, 32));
    checks.report("300 and 300 word groups, 200 common: similarity 0.5, compared in 47%",
                  near(200.0 / (300 + 300 - 200), 0.5) && near(1 - std::pow(31 / 32.0, 20), 0.47, 1e-3));
}

void quantiles(Checks& checks, Generator& rng) {
    checks.section("7. Quantile sketches");
    LogBuckets coarse(0.2);
    const std::vector<double> ms = {2, 3, 3, 4, 5, 6, 8, 12, 20, 100};
    for (const double x : ms) coarse.add(x);
    checks.report("20%: the borders grow by 1.5", near(coarse.gamma, 1.5));
    checks.report("counts 1 2 2 1 1 1 1 in buckets 2 to 8, and 1 in bucket 12",
                  coarse.count == std::map<int, i64>{{2, 1}, {3, 2}, {4, 2}, {5, 1}, {6, 1}, {7, 1}, {8, 1}, {12, 1}});
    const std::vector<std::pair<int, double>> answers = {{2, 1.8}, {3, 2.7},  {4, 4.1},  {5, 6.1},
                                                         {6, 9.1}, {7, 13.7}, {8, 20.5}, {12, 103.8}};
    bool ok = true;
    for (const auto& [i, x] : answers) ok &= near(coarse.answer(i), x, 0.051);
    checks.report("the answers of the buckets", ok);
    checks.report(
        "the 9th value: 20.5 instead of 20; the 5th: 4.05 instead of 5, 19% too low",
        near(coarse.at_rank(9), 20.5, 0.01) && near(coarse.at_rank(5), 4.05, 1e-9) && near(1 - 4.05 / 5, 0.19));

    LogBuckets fine(0.01), part1(0.01), part2(0.01);
    std::vector<double> values;
    for (int i = 0; i < 50000; ++i) {
        const double x = rng.lognormal(std::log(50), 0.8);
        values.push_back(x);
        fine.add(x);
        (i % 3 ? part1 : part2).add(x);
    }
    std::sort(values.begin(), values.end());
    double worst = 0;
    for (i64 rank = 1; rank <= 50000; rank += 7)
        worst = worse(worst, std::abs(fine.at_rank(rank) / values[static_cast<std::size_t>(rank - 1)] - 1));
    checks.report("with α = 1% no percentile of 50,000 values is more than 1% off", worst <= 0.01 + 1e-12,
                  f("worst {:.3%}, {} buckets used", worst, fine.count.size()));
    part1.merge(part2);
    checks.report("adding the counters of two servers gives exactly the counters of all requests",
                  part1.count == fine.count);
    const auto buckets = [](double alpha, double ratio) {
        return std::ceil(std::log(ratio) / std::log((1 + alpha) / (1 - alpha)));
    };
    checks.report("1 microsecond to 1 hour with 1%: factor 1.0202, 1,101 buckets",
                  near(1.01 / 0.99, 1.0202, 5e-5) && buckets(0.01, 3.6e9) == 1101);
    checks.report("1 ms to 100 s with 2%: factor 1.0408, 288 buckets",
                  near(1.02 / 0.98, 1.0408, 5e-5) && buckets(0.02, 1e5) == 288);
    checks.report("equal buckets of 10 ms up to 1 hour: 360,000 counters, and 5 ms for a request of 3 ms",
                  3600 * 100 == 360000 && near(5 / 3.0 - 1, 0.67, 5e-3));
    const auto quantile = [](double p) { return 50 * std::exp(0.8 * normal_quantile(p)); };
    checks.report(
        "median 50 ms, p99 about 320 ms: place 9,800 of 10,000 is 259 ms, the last one about 1,000 ms",
        near(quantile(0.99), 320, 3) && near(quantile(0.98), 259, 1) && near(quantile(std::pow(0.5, 1e-4)), 1050, 30),
        f("{:.0f}, {:.0f}, {:.0f} ms", quantile(0.98), quantile(0.99), quantile(std::pow(0.5, 1e-4))));
    // t-digest: how much of the list one unit of k covers, starting at place q.
    const auto k1 = [](double q) { return 100 / (2 * std::numbers::pi) * std::asin(2 * q - 1); };
    const auto covered = [&](double middle) {
        double width = 1e-6;
        while (k1(std::min(1.0, middle + width / 2)) - k1(middle - width / 2) < 1) width += 1e-6;
        return width;
    };
    checks.report("t-digest with δ = 100: clusters of 3.1% in the middle, 0.6% at the p99",
                  near(covered(0.5), 0.031, 1e-3) && near(covered(0.99), 0.006, 5e-4),
                  f("{:.2%} and {:.2%}", covered(0.5), covered(0.99)));
}

void two_choices(Checks& checks, Generator& rng) {
    checks.section("8. Two choices");
    Generator draws(6);
    std::vector<int> one(9), two(9);
    std::string pairs, went;
    for (int r = 0; r < 8; ++r) {
        const auto a = static_cast<std::size_t>(draws.integers(8)) + 1,
                   b = static_cast<std::size_t>(draws.integers(8)) + 1;
        const std::size_t to = two[b] < two[a] ? b : a;
        ++one[a];
        ++two[to];
        pairs += f("{},{} ", a, b);
        went += f("{} ", to);
    }
    checks.report("the eight requests: 3 on server 4 with one choice, nobody above 2 with two",
                  pairs == "4,5 5,3 8,3 6,3 4,8 2,6 4,6 7,3 " && went == "4 5 8 6 4 2 6 7 " && one[4] == 3 &&
                      fullest(one) == 3 && fullest(two) == 2,
                  pairs + "→ " + went);
    checks.report("ln ln n: 2.2 for 10,000 and 2.6 for a million; ln n / ln ln n = 4.1",
                  near(std::log(std::log(1e4)), 2.2, 0.03) && near(std::log(std::log(1e6)), 2.6, 0.03) &&
                      near(std::log(1e4) / std::log(std::log(1e4)), 4.1, 0.06));

    const i64 n = 10000;
    const int runs = 60;
    std::vector<double> share1(12), share2(12);
    double full1 = 0, full2 = 0, full3 = 0;
    for (int r = 0; r < runs; ++r) {
        const auto x = spread_requests(n, n, 1, rng), y = spread_requests(n, n, 2, rng);
        full1 += fullest(x) / static_cast<double>(runs);
        full2 += fullest(y) / static_cast<double>(runs);
        full3 += fullest(spread_requests(n, n, 3, rng)) / static_cast<double>(runs);
        for (const int load : x)
            for (int k = 0; k <= std::min(load, 11); ++k)
                share1[static_cast<std::size_t>(k)] += 1.0 / static_cast<double>(n) / runs;
        for (const int load : y)
            for (int k = 0; k <= std::min(load, 11); ++k)
                share2[static_cast<std::size_t>(k)] += 1.0 / static_cast<double>(n) / runs;
    }
    checks.report("10,000 servers: the fullest has about 7, 3 and 3 with one, two and three choices",
                  near(full1, 6.7, 0.4) && near(full2, 3.05, 0.2) && near(full3, 3, 0.1),
                  f("{:.1f}, {:.1f}, {:.1f}", full1, full2, full3));
    double factorial = 1;
    bool limit1 = true;
    for (std::size_t k = 1; k <= 8; ++k) {
        factorial *= static_cast<double>(k);
        limit1 &= share1[k] <= 1 / factorial;
    }
    checks.report("one choice: at most 1/k! of the servers have k or more", limit1);
    checks.report("10,000 / 7! = 2.0 and 10,000 / 8! = 0.25 servers",
                  near(1e4 / 5040, 2.0, 0.02) && near(1e4 / 40320, 0.25, 3e-3));
    checks.report("two choices: 23% have 2 or more, 0.9% have 3, less than 0.23² = 5.3%",
                  near(share2[2], 0.23, 5e-3) && near(share2[3], 0.009, 5e-4) && near(0.23 * 0.23, 0.053, 5e-4),
                  f("{:.1%}, {:.2%}, {:.4%}", share2[2], share2[3], share2[4]));
    checks.report(
        "every share is at most the square of the one before",
        share2[3] <= share2[2] * share2[2] && share2[4] <= share2[3] * share2[3] * 1.5 + 1e-5 && share2[2] <= 0.5);
    checks.report("1/2, 1/4, 1/16, 1/256, 1/65,536: squares of each other", near(std::pow(0.5, 2), 1 / 4.0) &&
                                                                                near(std::pow(0.25, 2), 1 / 16.0) &&
                                                                                near(1 / 256.0 / 256, 1 / 65536.0));
    const i64 million = 1000000;
    const int big1 = fullest(spread_requests(million, million, 1, rng)),
              big2 = fullest(spread_requests(million, million, 2, rng));
    checks.report("a million servers: about 9 against 4", big1 >= 8 && big1 <= 11 && big2 == 4,
                  f("{} against {}", big1, big2));

    // Old information: 50 requests see the same table. Server 0 looks emptiest.
    const int servers = 50, batch = 50;
    double got = 0;
    for (int r = 0; r < 20000; ++r)
        for (int q = 0; q < batch; ++q) got += rng.integers(servers) == 0 || rng.integers(servers) == 0;
    checks.report("the emptiest of 50 servers gets at most 2B/n = 2 of 50 requests, not all 50",
                  close(got / 20000, 2, 0.03), f("{:.2f}", got / 20000));
    checks.report("30% busy servers: one choice 30%, two 9%, three 2.7%",
                  near(0.3 * 0.3, 0.09) && near(0.3 * 0.3 * 0.3, 0.027));
}

void practice(Checks& checks) {
    checks.section("9. Mixed practice");
    checks.report("half-full filter with 7 functions: 0.8%", near(std::pow(0.5, 7), 0.008, 2e-4));
    checks.report("4,096 groups: 1.6% and 3 KB", near(1.04 / 64, 0.016, 3e-4) && 4096 * 6 / 8 == 3 * 1024);
    checks.report("24 → 25 servers: 4% move; 200 points: 7% spread",
                  near(1 / 25.0, 0.04) && near(std::sqrt(23 / (24.0 * 200 + 1)), 0.07, 1e-3));
    checks.report("50 million events, 20,000 counters per row: 2,500 on average", near(50e6 / 20000, 2500));
    checks.report("1,000 questions, 2% real, 1% filter: 30 reach the database, 67% of them find something",
                  near(20 + 980 * 0.01, 29.8) && near(20 / 29.8, 0.67, 2e-3));
    checks.report(
        "32-bit numbers for 100,000 addresses collide with probability 69%, 64-bit: 3 in ten billion",
        near(1 - std::exp(-1e10 / 2 / 4294967296.0), 0.69, 3e-3) && near(1e10 / 2 / std::exp2(64), 2.7e-10, 2e-12));
    checks.report("500 and 500 word groups, 400 common: similarity 0.67, found in 94%",
                  near(400.0 / 600, 0.67, 4e-3) && near(1 - std::pow(1 - std::pow(2 / 3.0, 5), 20), 0.94, 1e-3));
    checks.report("75% full: 4 tries, after doubling 1.6", near(1 / 0.25, 4) && near(1 / (1 - 0.375), 1.6));
    checks.report("ten times too many keys: (1/2)^10 of the bits are 0, 99% false positives",
                  near(std::pow(0.5, 10), 0.001, 3e-5) && near(std::pow(1 - std::pow(0.5, 10), 7), 0.99, 4e-3));
    checks.report("a Count-Min sketch per user: 136 counters · 5 rows = 680 bytes against 240 exact",
                  std::ceil(std::numbers::e * 50) == 136 && 136 * 5 == 680 && 30 * 8 == 240);
}

}  // namespace

int main() {
    Checks checks("Sketches");
    Generator rng(0);
    hashing(checks, rng);
    consistent_hashing(checks);
    bloom(checks);
    frequencies(checks, rng);
    distinct(checks, rng);
    similar(checks, rng);
    quantiles(checks, rng);
    two_choices(checks, rng);
    practice(checks);
    return checks.finish();
}
