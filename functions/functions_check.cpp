/// Checks every formula and every number of functions/README.md: by hand, by listing all cases, or by
/// simulation. If the text says it, this program computes it.
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <list>
#include <map>
#include <numbers>
#include <set>

#include "common/check.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "functions/shapes.hpp"

using namespace lab;
using namespace functions;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

/// Every value of `got` is within `tolerance` of the value in the README.
bool all_near(const std::vector<double>& got, const std::vector<double>& text, double tolerance = 1e-9) {
    bool ok = got.size() == text.size();
    for (std::size_t i = 0; ok && i < got.size(); ++i) ok = near(got[i], text[i], tolerance);
    return ok;
}
std::vector<double> at(const std::vector<double>& xs, const std::function<double(double)>& fn) {
    std::vector<double> y;
    for (const double x : xs) y.push_back(fn(x));
    return y;
}

/// Hits of an LRU cache with room for `size` keys.
int lru_hits(const std::vector<i64>& requests, std::size_t size) {
    std::list<i64> cache;  // most recently used key first
    int hits = 0;
    for (const i64 key : requests) {
        const auto it = std::find(cache.begin(), cache.end(), key);
        if (it != cache.end()) {
            ++hits;
            cache.erase(it);
        }
        cache.push_front(key);
        if (cache.size() > size) cache.pop_back();
    }
    return hits;
}

/// Seconds until a consumer has caught up: `outage` seconds of messages wait, new ones keep arriving.
int seconds_to_catch_up(double outage, double spare) {
    const double arrive = 1000, process = arrive * (1 + spare);
    double waiting = outage * arrive;
    int seconds = 0;
    while (waiting > 1e-6) {
        waiting += arrive - process;
        ++seconds;
    }
    return seconds;
}

/// How often a backtracking engine looks for "=" while it matches .*.*=.* against "x=" and n letters.
int attempts(int n) {
    const std::string text = "x=" + std::string(static_cast<std::size_t>(n), 'x');
    int tries = 0;
    for (std::size_t first = text.size() + 1; first-- > 0;)  // the first .* takes as much as it can, then gives back
        for (std::size_t second = text.size() - first + 1; second-- > 0;) {  // so does the second .*
            ++tries;
            if (first + second < text.size() && text[first + second] == '=') return tries;
        }
    return tries;
}

/// Minutes until all tasks are done: in every minute each worker takes one task.
int minutes_of_work(int tasks, int workers) {
    int minutes = 0;
    for (; tasks > 0; ++minutes) tasks -= workers;
    return minutes;
}

/// Mean time until all three copies are lost, exactly: `fail` and `repair` are mean times in hours.
double years_to_loss(double fail, double repair) {
    double before = fail / 3, total = before;  // from 0 to 1 lost copies
    for (const int k : {1, 2}) {
        before = (1 / repair * k * before + 1) * fail / (3 - k);
        total += before;
    }
    return total / 8760;
}

/// Reads per second that a cache with a time-to-live of 1 s lets through, simulated.
double misses_per_second(double rate, Random& rng) {
    double now = 0, fresh_until = -1;
    int misses = 0;
    const int requests = 200000;
    for (int i = 0; i < requests; ++i) {
        now += rng.expovariate(rate);
        if (now > fresh_until) {
            ++misses;
            fresh_until = now + 1;
        }
    }
    return misses / now;
}

/// The largest distance between one wave of a sine and its copy with n ReLUs.
double worst_copy(int n) {
    const auto wave = [](double x) { return std::sin(2 * std::numbers::pi * x); };
    std::vector<double> weight;
    double slope = 0, worst = 0;
    for (int i = 0; i < n; ++i) {
        const double next = (wave((i + 1.0) / n) - wave(static_cast<double>(i) / n)) * n;
        weight.push_back(next - slope);
        slope = next;
    }
    for (double x = 0; x <= 1; x += 1e-4) {
        double y = 0;
        for (int i = 0; i < n; ++i) y += weight[i] * relu(x - static_cast<double>(i) / n);
        worst = worse(worst, std::abs(y - wave(x)));
    }
    return worst;
}

using Votes = std::array<double, 4>;  // the answers for the votes (0,0), (1,0), (0,1), (1,1)
Votes answers(const std::function<double(double, double)>& fn) { return {fn(0, 0), fn(1, 0), fn(0, 1), fn(1, 1)}; }
int right_answers(const Votes& y) { return (y[0] <= 0) + (y[1] > 0) + (y[2] > 0) + (y[3] <= 0); }

}  // namespace

int main() {
    Checks checks("Functions");
    Random rng(0);

    checks.section("1. What a function is");
    std::vector<int> moved, moved_by_table;
    std::array<int, 3> users{};
    const std::array<int, 6> before = {0, 1, 0, 1, 0, 1}, after = {0, 1, 0, 1, 2, 2};
    for (int k = 0; k < 12; ++k) {
        if (k % 2 != k % 3) moved.push_back(k);
        if (before[k % 6] != after[k % 6]) moved_by_table.push_back(k);
        ++users[after[k % 6]];
    }
    checks.report("k mod 2 → k mod 3 moves 8 of 12 users", moved == std::vector<int>{2, 3, 4, 5, 8, 9, 10, 11});
    checks.report("with fixed partitions only 4, 5, 10, 11 move, and every server has 4 users",
                  moved_by_table == std::vector<int>{4, 5, 10, 11} && users == std::array<int, 3>{4, 4, 4});
    checks.report("user 7: partition 1, server 1, before and after", 7 % 6 == 1 && before[1] == 1 && after[1] == 1);
    int invertible = 0, one_to_one = 0;
    bool same = true;
    for (int code = 0; code < 256; ++code) {  // every function from {0, 1, 2, 3} to itself
        std::array<int, 4> f{}, back = {-1, -1, -1, -1};
        for (int i = 0, c = code; i < 4; ++i, c /= 4) f[i] = c % 4;
        for (int i = 0; i < 4; ++i) back[f[i]] = i;
        bool undone = true;
        for (int i = 0; i < 4; ++i) undone &= back[f[i]] == i;
        const bool different = std::set<int>(f.begin(), f.end()).size() == 4;
        invertible += undone;
        one_to_one += different;
        same &= undone == different;
    }
    checks.report("of all 256 functions on 4 things exactly the one-to-one ones can be undone",
                  same && invertible == 24, f("{} of them", one_to_one));
    const auto add3 = [](double x) { return x + 3; };
    const auto twice = [](double x) { return 2 * x; };
    bool undone = true;
    for (double x = -10; x <= 10; ++x) undone &= twice(add3(x)) / 2 - 3 == x;
    checks.report("undo a chain backwards: 5 → 8 → 16 → 8 → 5", undone && add3(5) == 8 && twice(8) == 16);
    checks.report("the inverse of 2x at 6 is 3, but 1/(2 · 6) is 1/12", twice(3) == 6 && near(1 / twice(6), 1.0 / 12));
    const auto f1 = [](double x) { return 2 * x + 3; };
    const auto g1 = [](double x) { return x * x; };
    checks.report("your turn: 25, 5, 4, and x² is not one-to-one",
                  g1(f1(1)) == 25 && f1(g1(1)) == 5 && f1(4) == 11 && g1(2) == g1(-2));
    bool never_worse = true;
    for (int trace = 0; trace < 40; ++trace) {
        std::vector<i64> requests;
        for (int i = 0; i < 400; ++i) requests.push_back(rng.below(3 + rng.below(30)));
        for (std::size_t size = 1; size < 30; ++size)
            never_worse &= lru_hits(requests, size) <= lru_hits(requests, size + 1);
    }
    checks.report("a larger LRU cache never has fewer hits (40 random traces, 30 sizes)", never_worse);
    std::vector<std::pair<int, int>> log;
    for (int i = 0; i < 2000; ++i) log.push_back({static_cast<int>(rng.below(50)), static_cast<int>(rng.below(1000))});
    std::map<int, int> all, last;
    for (const auto& [key, value] : log) all[key] = value;
    for (std::size_t i = log.size(); i-- > 0;)
        last.insert(log[i]);  // keeps the first it sees: the last record of each key
    checks.report("the last record of each key gives the same table as the whole log", all == last);
    checks.report("quick test: 600 tasks, 20 workers, 2 per minute: 15 minutes", 600 / (20 * 2) == 15);

    checks.section("2. Straight lines");
    const auto page = [](double x) { return line(20, 5, x); };
    checks.report("70 and 1,520 ms; faster server 60 and 1,510; four trips 60 and 1,220",
                  all_near({page(10), page(300), line(10, 5, 10), line(10, 5, 300), line(20, 4, 10), line(20, 4, 300)},
                           {70, 1520, 60, 1510, 60, 1220}));
    checks.report("10 ms are 14% for the near user and 0.7% for the far one",
                  near(10 / page(10), 0.14, 5e-3) && near(10 / page(300), 0.007, 5e-4));
    bool one_slope = true;
    for (double a = 0; a < 300; a += 7)
        for (double b = a + 1; b < 300; b += 11) one_slope &= near((page(b) - page(a)) / (b - a), 5);
    checks.report("any two points give the slope 5", one_slope && near((1520.0 - 70) / (300 - 10), 5));
    int reach = 0, days = 0;
    while (page(reach + 1) <= 250) ++reach;
    while (500 - 8 * (days + 1) >= 100) ++days;
    checks.report("within 250 ms up to a round trip of 46 ms; 100 GB free for 50 days", reach == 46 && days == 50);
    const auto price = [](double gb) { return 2 * relu(gb - 100); };
    checks.report("the first 100 GB free, then 2 cents: slope 0, then 2",
                  price(100) - price(99) == 0 && price(101) - price(100) == 2 && price(500) - price(499) == 2);
    checks.report("twice the distance: 70 → 120 ms, not 140; 66 TB in three years",
                  page(20) == 120 && 30 + 36 * 1 == 66);
    int tokens = 1;
    while (200 + 20 * tokens <= 5000) ++tokens;  // token n + 1 comes after 200 + 20 n ms
    checks.report("your turn: 101 tokens in 2,200 ms, 241 tokens in 5 s", 200 + 20 * 100 == 2200 && tokens == 241);

    checks.section("3. Inverse proportion");
    const auto servers = [](double each) { return shared_work(150e6, each); };
    checks.report("servers: 1,500, 750, 500, 375, 300",
                  all_near(at({1e5, 2e5, 3e5, 4e5, 5e5}, servers), {1500, 750, 500, 375, 300}));
    checks.report("saved: 750, 250, 125, 75", all_near({servers(1e5) - servers(2e5), servers(2e5) - servers(3e5),
                                                        servers(3e5) - servers(4e5), servers(4e5) - servers(5e5)},
                                                       {750, 250, 125, 75}));
    bool constant = true;
    for (double x = 1; x < 1e9; x *= 3)
        constant &= near(x * servers(x) / 150e6, 1) && near(servers(2 * x) / servers(x), 0.5);
    checks.report("the product stays 150 million, and doubling halves everywhere", constant);
    checks.report("7 ms per token: 143 per second; 50% faster: 33% less time",
                  near(1 / 0.007, 143, 0.2) && near(1 - 1 / 1.5, 0.33, 5e-3));
    checks.report("k/x²: a quarter, 1.41 times; k/√x: 0.71, 4 times",
                  near(power(1, -2, 2), 0.25) && near(power(1, -2, std::sqrt(2)), 0.5) &&
                      near(std::sqrt(2), 1.41, 5e-3) && near(power(1, -0.5, 2), 0.71, 5e-3) &&
                      near(power(1, -0.5, 4), 0.5));
    const double rarer = years_to_loss(438000, 1) / years_to_loss(438000, 24);
    checks.report("3 copies, repair in 1 h instead of 24 h: losses 576 times rarer (exact chain of failures)",
                  near(rarer, 576, 1) && 24 * 24 == 576, f("{:.1f}", rarer));
    checks.report("10 million tokens: 166,667 renewals per s at 1 minute, 116 at 1 day",
                  near(1e7 / 60, 166667, 1) && near(1e7 / 86400, 116, 0.5));
    checks.report("catching up after 60 s, second by second: 600, 300, 150 and 60 s",
                  seconds_to_catch_up(60, 0.1) == 600 && seconds_to_catch_up(60, 0.2) == 300 &&
                      seconds_to_catch_up(60, 0.4) == 150 && seconds_to_catch_up(60, 1) == 60);

    checks.section("4. Quadratic and power-law growth");
    std::vector<double> streams;
    for (const int n : {5, 10, 20, 40, 80}) {
        int count = 0;
        for (int from = 0; from < n; ++from)
            for (int to = 0; to < n; ++to) count += from != to;
        streams.push_back(count);
    }
    checks.report("streams, counted one by one: 20, 90, 380, 1,560, 6,320",
                  all_near(streams, {20, 90, 380, 1560, 6320}));
    checks.report(
        "each doubling: 4.50, 4.22, 4.11, 4.05 times",
        all_near({streams[1] / streams[0], streams[2] / streams[1], streams[3] / streams[2], streams[4] / streams[3]},
                 {4.5, 4.22, 4.11, 4.05}, 6e-3));
    bool same_factor = true;
    for (const double p : {-2.0, -1.0, -0.5, 0.5, 1.0, 2.0, 3.0})
        for (double x = 0.1; x < 1e4; x *= 3)
            same_factor &= near(power(7, p, 2 * x) / power(7, p, x) / std::pow(2, p), 1);
    checks.report("doubling multiplies c·x^p by 2^p, at every x", same_factor && near(std::log2(24.0 / 3), 3));
    const auto steps = [](double n) { return n * n + 7 * n + 15; };
    checks.report("Cloudflare: 23, 33, 45 and 555 steps fit n² + 7n + 15",
                  all_near(at({1, 2, 3, 20}, steps), {23, 33, 45, 555}) && steps(1000) == 1007015);
    bool quadratic = true;
    for (int n = 1; n < 60; ++n)
        quadratic &= attempts(n) == (n + 2) * (n + 3) / 2 && 2 * attempts(n) + 2 * n + 9 == static_cast<int>(steps(n));
    checks.report("a small backtracking matcher also needs a quadratic number of attempts", quadratic,
                  f("{} for n = 20", attempts(20)));
    checks.report("share of n²: 4%, 72%, 99.3%", near(1 / steps(1), 0.04, 5e-3) && near(400 / steps(20), 0.72, 5e-3) &&
                                                     near(1e6 / steps(1000), 0.993, 5e-4));
    const auto rnn = [](int h) {
        return 44 * h + h * h + h + h * 44 + 44;
    };  // input, memory, bias, output, bias for 44 characters
    bool same_count = true;
    for (int h = 1; h < 500; ++h) same_count &= rnn(h) == h * h + 89 * h + 44;
    const double root = (-89 + std::sqrt(89.0 * 89 + 4 * 62400)) / 2;
    checks.report("an RNN with 44 characters has H² + 89H + 44 parameters; 62,444 of them give H = 209",
                  same_count && near(root, 209, 0.5) && near(std::sqrt(64380.25), 253.7, 0.05) &&
                      near(62400 + 44.5 * 44.5, 64380.25),
                  f("{:.2f}", root));
    bool solves = true, hill = true;
    for (int i = 0; i < 1000; ++i) {
        const double a = rng.uniform(0.1, 5), b = rng.uniform(-9, 9), c = rng.uniform(-9, 9), under = b * b - 4 * a * c;
        for (const double s : {-1.0, 1.0})
            if (under >= 0) {
                const double x = (-b + s * std::sqrt(under)) / (2 * a);
                solves &= near(a * x * x + b * x + c, 0, 1e-6);
            }
        const double t = rng.random();
        hill &= t * (1 - t) <= 0.25 && near(t * (1 - t), 0.25 - (t - 0.5) * (t - 0.5));
    }
    checks.report("the school formula solves 1,000 random equations; a(1 − a) is at most 1/4", solves && hill);
    checks.report(
        "n² against 100n: 100 and 1,000 at n = 10, equal at n = 100; 2^20 is over a million",
        10 * 10 == 100 && 100 * 10 == 1000 && 100 * 100 == 100 * 100 && 20 * 20 == 400 && std::pow(2, 20) > 1e6);
    const auto exported = [](i64 rows) {
        i64 read = 0;
        for (i64 skipped = 0; skipped < rows; skipped += 20) read += skipped + 20;  // the database reads what it skips
        return static_cast<double>(read);
    };
    checks.report("export of 10,000, 30,000 and 100,000 rows: about 2.5, 22.5 and 250 million rows read",
                  near(exported(10000) / 2.5e6, 1, 3e-3) && near(exported(30000) / 22.5e6, 1, 3e-3) &&
                      near(exported(100000) / 250e6, 1, 3e-3),
                  f("{:,.0f} for 10,000", exported(10000)));

    checks.section("5. Floor, ceiling and rounding");
    std::vector<double> minutes;
    for (const int w : {100, 334, 400, 499, 500, 999, 1000, 5000}) minutes.push_back(minutes_of_work(1000, w));
    checks.report("minutes, minute by minute: 10, 3, 3, 3, 2, 2, 1, 1",
                  all_near(minutes, {10, 3, 3, 3, 2, 2, 1, 1}) && minutes_of_work(1000, 333) == 4);
    checks.report("1,000 / workers: 2.99, 2.5, 2.004, 1.001",
                  all_near({1000.0 / 334, 1000.0 / 400, 1000.0 / 499, 1000.0 / 999}, {2.99, 2.5, 2.004, 1.001}, 5e-3) &&
                      499 - 334 == 165);
    checks.report("ceiling and floor of 2.5, 2 and −1.5", std::ceil(2.5) == 3 && std::floor(2.5) == 2 &&
                                                              std::ceil(2.0) == 2 && std::floor(2.0) == 2 &&
                                                              std::floor(-1.5) == -2);
    bool integer_ceiling = true, less_than_one = true;
    for (int a = 0; a <= 600; ++a)
        for (int b = 1; b <= 60; ++b) {
            int smallest = 0;
            while (smallest * b < a) ++smallest;
            integer_ceiling &= (a + b - 1) / b == smallest;
            less_than_one &= std::ceil(static_cast<double>(a) / b) - static_cast<double>(a) / b < 1;
        }
    checks.report("(a + b − 1) / b rounds up, for a up to 600 and b up to 60; rounding up adds less than 1",
                  integer_ceiling && less_than_one);
    checks.report("0.2 servers become 1 (5 times), 83.3 become 84 (less than 1% more)",
                  std::ceil(0.2) / 0.2 == 5 && std::ceil(83.3) == 84 && 84 / 83.3 < 1.01);
    std::array<int, 5> owned{};
    for (std::size_t p = 0; p < 24; ++p) ++owned[p % 5];
    checks.report("24 partitions dealt to 5 consumers: 5, 5, 5, 5, 4", owned == std::array<int, 5>{5, 5, 5, 5, 4});
    checks.report("10,922 up to a multiple of 256: 11,008; second 754: minute 12",
                  256 * ((10922 + 255) / 256) == 11008 && (10922 + 255) / 256 == 43 && 754 / 60 == 12);
    bool majority = true;
    for (int n = 1; n < 50; ++n) majority &= 2 * (n / 2 + 1) > n && 2 * (n / 2) <= n;
    checks.report("⌊n/2⌋ + 1 is the smallest majority: 3 of 4, 3 of 5", majority && 4 / 2 + 1 == 3 && 5 / 2 + 1 == 3);
    const std::vector<int> versions = {3, 7, 12};
    checks.report(
        "a reader at 10 sees version 7; 2.75 leaves 0.75",
        *(std::upper_bound(versions.begin(), versions.end(), 10) - 1) == 7 && 2.75 - std::floor(2.75) == 0.75);
    double exact = 0, up = 0, even = 0;
    for (const double x : {0.5, 1.5, 2.5, 3.5}) {
        exact += x;
        up += std::floor(x + 0.5);
        even += std::nearbyint(x);
    }
    checks.report("four halves: 8, always up 10, to even 8", exact == 8 && up == 10 && even == 8);
    checks.report("nearbyint(2.5) = 2, round(2.5) = 3", std::nearbyint(2.5) == 2 && std::round(2.5) == 3);
    volatile double tenth = 0.1;  // volatile: the program computes it, not the compiler
    volatile int minus_three = -3;
    checks.report("ten services: 10 servers or 2; −3 / 2 is −1 in C++; ceil(0.1 · 3 · 10) is 4",
                  10 * std::ceil(0.2) == 10 && std::ceil(10 * 0.2) == 2 && minus_three / 2 == -1 &&
                      std::ceil(tenth * 3 * 10) == 4);
    int most_waste = 0;
    for (int n = 1; n <= 5000; ++n) most_waste = std::max(most_waste, (n + 15) / 16 * 16 - n);
    checks.report("your turn: 63 blocks, 8 places empty, never more than 15",
                  (1000 + 15) / 16 == 63 && 63 * 16 - 1000 == 8 && most_waste == 15);

    checks.section("6. Minimum, maximum and clamping");
    double a_waits = 0, b_waits = 0;
    for (int second = 0; second < 60; ++second) {
        a_waits = relu(a_waits + 4000 - 2500);
        b_waits = relu(b_waits + 1000 - 2500);
    }
    checks.report("two queues, second by second: +1,500 per second",
                  near((a_waits + b_waits) / 60, 1500) && relu(4000 - 2500) + relu(1000 - 2500) == 1500);
    bool holds = true, exactly_when = true, peaks = true, sizes = true;
    for (int i = 0; i < 100000; ++i) {
        const double x = static_cast<double>(rng.randint(-9, 9)), y = static_cast<double>(rng.randint(-9, 9)),
                     u = rng.uniform(-9, 9), v = rng.uniform(-9, 9);
        holds &= relu(x + y) <= relu(x) + relu(y);
        exactly_when &= (relu(x + y) < relu(x) + relu(y)) == (x * y < 0);
        peaks &= std::max(x + u, y + v) <= std::max(x, y) + std::max(u, v);
        sizes &= std::abs(x) == std::max(x, -x) && std::clamp(u, 0.0, 1.0) == std::min(1.0, std::max(0.0, u));
    }
    checks.report("max(0, x + y) ≤ max(0, x) + max(0, y), and they differ exactly for opposite signs",
                  holds && exactly_when);
    checks.report("the maximum of a sum is at most the sum of the maxima; |x| = max(x, −x)", peaks && sizes);
    checks.report("clamp to 0..1: 1, 0, 0.4; cap 9,000 → 2,500",
                  std::clamp(1.7, 0.0, 1.0) == 1 && std::clamp(-0.2, 0.0, 1.0) == 0 &&
                      std::clamp(0.4, 0.0, 1.0) == 0.4 && std::min(9000, 2500) == 2500);
    std::vector<double> running;
    for (const double x : {10, 50, 20, 30}) running.push_back(running.empty() ? x : std::max(running.back(), x));
    double grown = 0;
    const std::vector<double> samples = {100, 130, 20, 50};
    for (std::size_t i = 1; i < samples.size(); ++i)
        grown += samples[i] >= samples[i - 1] ? samples[i] - samples[i - 1] : samples[i];
    checks.report("running maximum 10, 50, 50, 50; the restarted counter grew by 80",
                  all_near(running, {10, 50, 50, 50}) && grown == 80);
    double to_cpu = 0, to_network = 0, arrived = 0;  // a pipeline, second by second, with buffers between the stages
    for (int second = 0; second < 10000; ++second) {
        const double sent = std::min(to_network, 125.0);
        to_network -= sent;
        arrived += sent;
        const double packed = std::min(to_cpu, 300.0);
        to_cpu -= packed;
        to_network += packed;
        to_cpu += 500;
    }
    checks.report("disk 500, CPU 300, network 125: a simulated pipeline delivers 125 MB/s",
                  near(arrived / 10000, 125, 0.05), f("{:.2f}", arrived / 10000));
    checks.report("your turn: 170 servers apart, 110 together",
                  std::max(80, 20) + std::max(30, 90) == 170 && std::max(80 + 30, 20 + 90) == 110);

    checks.section("7. Curves that saturate or blow up");
    checks.report("misses of 1,000: 1,000 ... 10; factors 1, 2, 5, 10, 20, 100",
                  all_near(at({0, 0.5, 0.8, 0.9, 0.95, 0.99}, [](double h) { return 1000 * (1 - h); }),
                           {1000, 500, 200, 100, 50, 10}, 1e-6) &&
                      all_near(at({0, 0.5, 0.8, 0.9, 0.95, 0.99}, blow_up), {1, 2, 5, 10, 20, 100}, 1e-6));
    checks.report("95% → 99%: 5 times less load", near((1 - 0.95) / (1 - 0.99), 5, 1e-6));
    const auto credit = [](double x) { return saturating(1.2, x); };
    checks.report("credit: 0, 0.45, 0.63, 0.81, 0.89, 0.94, 0.99",
                  all_near(at({0, 1, 2, 5, 10, 20, 100}, credit), {0, 0.45, 0.63, 0.81, 0.89, 0.94, 0.99}, 5.1e-3) &&
                      near(credit(20) - credit(10), 0.05, 5e-3));
    bool gaps = true, shrinking = true;
    for (double x = 0; x < 200; x += 0.7) {
        gaps &= near(1 - credit(x), 1.2 / (x + 1.2)) && near(credit(x + 1) - credit(x), 1.2 / ((x + 1.2) * (x + 2.2)));
        shrinking &= credit(x + 2) - credit(x + 1) < credit(x + 1) - credit(x);
    }
    checks.report("the gap is k/(x + k), one more unit brings k/((x + k)(x + k + 1)), less each time",
                  gaps && shrinking && credit(1.2) == 0.5);
    checks.report("quiet ends: 1/(1 − 0.1) = 1.11 ≈ 1 + 0.1; x/(x + k) ≈ x/k for small x",
                  near(blow_up(0.1), 1.11, 5e-3) && near(credit(0.001) / (0.001 / 1.2), 1, 1e-3));
    checks.report(
        "50%, 80%, 90%, 99% need k, 4k, 9k, 99k; the last step costs ten times as much",
        all_near({saturating(3, 3), saturating(3, 12), saturating(3, 27), saturating(3, 297)}, {0.5, 0.8, 0.9, 0.99}) &&
            (99 - 9) / 9 == 10);
    const double one_cache = misses_per_second(5, rng), two_caches = 2 * misses_per_second(2.5, rng);
    checks.report(
        "S(5) + S(5) = 1.61, S(10) = 0.89; two simulated caches with half the traffic let more through than one",
        near(2 * credit(5), 1.61, 5e-3) && near(credit(10), 0.89, 5e-3) && two_caches > 1.5 * one_cache &&
            near(one_cache, 5 / 6.0, 0.02),
        f("{:.2f} against {:.2f} reads/s", two_caches, one_cache));
    checks.report("4 + 12/N bytes: 16 for one GPU, 7 for four, always above 4; 1/(1 − 0.46) = 1.85",
                  4 + 12 / 1.0 == 16 && 4 + 12 / 4.0 == 7 && 4 + 12 / 1e9 > 4 && near(blow_up(0.46), 1.85, 5e-3));
    checks.report("load 80% → 90%: 5 → 10", near(blow_up(0.8), 5) && near(blow_up(0.9), 10));
    const auto batch = [](double b) { return b / (1 + 0.01 * b); };
    checks.report("batches of 1, 100, 1,000: 0.99, 50, 90.9 per ms, below 100, half of it at 100",
                  all_near(at({1, 100, 1000}, batch), {0.99, 50, 90.9}, 0.02) && batch(1e9) < 100 &&
                      near(batch(37), 100 * saturating(100, 37)));

    checks.section("8. S-curves and non-linearity");
    checks.report("3(2x + 1) − 4 = 6x − 1: −1, 5, 11, 17",
                  all_near(at({0, 1, 2, 3}, [](double x) { return 3 * (2 * x + 1) - 4; }), {-1, 5, 11, 17}) &&
                      all_near(at({0, 1, 2, 3}, [](double x) { return 6 * x - 1; }), {-1, 5, 11, 17}));
    double slope = 1, start = 0, worst = 0;
    std::vector<std::pair<double, double>> layers;
    for (int i = 0; i < 100; ++i) {
        layers.push_back({rng.uniform(-1.4, 1.4), rng.uniform(-1, 1)});
        slope *= layers.back().first;
        start = layers.back().first * start + layers.back().second;
    }
    for (double x = -5; x <= 5; x += 0.5) {
        double y = x;
        for (const auto& [a, b] : layers) y = a * y + b;
        worst = worse(worst, std::abs(y - (slope * x + start)));
    }
    checks.report("100 random straight layers are one straight layer", worst < 1e-12);
    int best = 0;
    double least = 1e9, w1_best = 9, b_best = 9;
    for (double w1 = -4; w1 <= 4; w1 += 0.25)
        for (double w2 = -4; w2 <= 4; w2 += 0.25)
            for (double b = -4; b <= 4; b += 0.25) {
                const Votes y = answers([&](double x1, double x2) { return w1 * x1 + w2 * x2 + b; });
                best = std::max(best, right_answers(y));
                const double squares = y[0] * y[0] + (y[1] - 1) * (y[1] - 1) + (y[2] - 1) * (y[2] - 1) + y[3] * y[3];
                if (squares < least) {
                    least = squares;
                    w1_best = std::abs(w1) + std::abs(w2);
                    b_best = b;
                }
            }
    checks.report("35,937 straight layers: never more than 3 of 4 votes right; the closest one always answers 0.5",
                  best == 3 && w1_best == 0 && b_best == 0.5);
    int deep = 0;
    for (int i = 0; i < 100000; ++i) {
        std::array<double, 9> w{};
        for (double& v : w) v = rng.gauss(0, 2);
        deep = std::max(deep, right_answers(answers([&](double x1, double x2) {
                            return w[6] * (w[0] * x1 + w[1] * x2 + w[2]) + w[7] * (w[3] * x1 + w[4] * x2 + w[5]) + w[8];
                        })));
    }
    checks.report("100,000 random networks with two straight layers don't get all four either", deep == 3);
    const auto alarm = [](double x1, double x2) { return x1 + x2 - 2 * relu(x1 + x2 - 1); };
    checks.report("one bend gives the alarm exactly: 0, 1, 1, 0; so does (x1 − x2)²",
                  answers(alarm) == Votes{0, 1, 1, 0} &&
                      answers([](double x1, double x2) { return (x1 - x2) * (x1 - x2); }) == Votes{0, 1, 1, 0});
    checks.report("the alarm region is the strip between x1 + x2 = 1/2 and 3/2",
                  alarm(0.25, 0.25) == 0.5 && alarm(0.75, 0.75) == 0.5 && alarm(0.5, 0.5) == 1 &&
                      alarm(0.2, 0.2) < 0.5 && alarm(0.8, 0.8) < 0.5);
    checks.report("with a bend: −4, −4, −1, 5",
                  all_near(at({-2, -1, 0, 1}, [](double x) { return 3 * relu(2 * x + 1) - 4; }), {-4, -4, -1, 5}));
    const std::vector<double> xs = {-4, -2, -1, 0, 1, 2, 4};
    checks.report("sigmoid: 0.02, 0.12, 0.27, 0.5, 0.73, 0.88, 0.98",
                  all_near(at(xs, sigmoid), {0.02, 0.12, 0.27, 0.5, 0.73, 0.88, 0.98}, 5e-3));
    const auto hyper = [](double x) { return std::tanh(x); };
    checks.report("tanh: ±0.999, ±0.96, ±0.76, 0",
                  all_near(at(xs, hyper), {-0.999, -0.96, -0.76, 0, 0.76, 0.96, 0.999}, 5e-3));
    checks.report("far left and far right", near(sigmoid(-50), 0) && near(sigmoid(50), 1) && near(std::tanh(-50), -1) &&
                                                near(std::tanh(50), 1) && relu(-50) == 0 && near(gelu(-50), 0) &&
                                                near(silu(-50), 0) && near(gelu(50), 50) && near(silu(50), 50));
    double low_gelu = 0, low_silu = 0, imitation = 0;
    for (double x = -8; x <= 8; x += 1e-3) {
        low_gelu = std::min(low_gelu, gelu(x));
        low_silu = std::min(low_silu, silu(x));
        imitation =
            worse(imitation,
                  std::abs(gelu(x) -
                           0.5 * x * (1 + std::tanh(std::sqrt(2 / std::numbers::pi) * (x + 0.044715 * x * x * x)))));
    }
    checks.report("GELU and SiLU dip to −0.17 and −0.28; the tanh formula imitates GELU",
                  near(low_gelu, -0.17, 5e-3) && near(low_silu, -0.28, 5e-3) && imitation < 1e-3,
                  f("at most {:.4f} away", imitation));
    const auto corners = [](double x) { return 2 * relu(x) - 3 * relu(x - 1) + relu(x - 2); };
    checks.report("three ReLUs go through (0,0), (1,2), (2,1), (3,1)",
                  all_near(at({0, 1, 2, 3}, corners), {0, 2, 1, 1}));
    checks.report("copying a wave with 4, 8, 16 ReLUs: 0.21, 0.070, 0.019 away", near(worst_copy(4), 0.21, 5e-3) &&
                                                                                     near(worst_copy(8), 0.070, 5e-4) &&
                                                                                     near(worst_copy(16), 0.019, 5e-4));
    double free = 0.1, squashed = 0.1, highest = 0, after20 = 0;
    for (int i = 1; i <= 50; ++i) {
        free *= 1.5;
        squashed = std::tanh(1.5 * squashed);
        highest = std::max(highest, squashed);
        if (i == 20) after20 = free;
    }
    checks.report("in a loop: 333 after 20 steps, 64 million after 50; with tanh 0.86, never above 1",
                  near(after20, 333, 0.6) && near(free / 1e6, 64, 0.3) && near(squashed, 0.86, 5e-3) && highest < 1);
    checks.report("near 0: tanh(0.1) = 0.0997, the sigmoid moves by 0.025",
                  near(std::tanh(0.1), 0.0997, 5e-5) && near(sigmoid(0.1) - sigmoid(0), 0.025, 1e-4));
    bool stretched = true;
    for (double x = -20; x <= 20; x += 0.1)
        stretched &= near(std::tanh(x), 2 * sigmoid(2 * x) - 1) &&
                     near(std::tanh(x), (1 - std::exp(-2 * x)) / (1 + std::exp(-2 * x)));
    checks.report("tanh(x) = 2σ(2x) − 1", stretched);
    checks.report("one more unit: 0.76 from 0 to 1, 0.004 from 3 to 4; tanh(3) = 0.995, tanh(4) = 0.9993",
                  near(std::tanh(1.0), 0.76, 5e-3) && near(std::tanh(4.0) - std::tanh(3.0), 0.004, 5e-4) &&
                      near(std::tanh(3.0), 0.995, 5e-4) && near(std::tanh(4.0), 0.9993, 5e-5));
    std::vector<std::pair<double, double>> neurons;
    for (int i = 0; i < 50; ++i) neurons.push_back({rng.uniform(-2, 2), rng.uniform(-2, 2)});
    const auto parabola = [&](double x) {
        double y = 0;
        for (std::size_t i = 0; i < neurons.size(); ++i)
            y += (i % 2 ? 1 : -1) * std::pow(neurons[i].first * x + neurons[i].second, 2);
        return y;
    };
    bool third = true;  // the third difference of a parabola is 0
    for (double x = -3; x <= 3; x += 0.5)
        third &= near(parabola(x + 3) - 3 * parabola(x + 2) + 3 * parabola(x + 1) - parabola(x), 0, 1e-9);
    checks.report("50 neurons with x² are still one parabola", third);
    checks.report("your turn: 2x + 2, and with a ReLU 3, 4, 6",
                  all_near(at({0, 1, 2}, [](double x) { return 0.5 * (4 * x - 2) + 3; }), {2, 4, 6}) &&
                      all_near(at({0, 1, 2}, [](double x) { return 0.5 * relu(4 * x - 2) + 3; }), {3, 4, 6}));

    checks.section("9. Weighted averages and interpolation");
    checks.report("46 of 192, 16 of 24, together 62 of 216: 24.0%, 66.7%, 28.7%; the middle is 45%",
                  near(46 / 192.0, 0.240, 5e-4) && near(16 / 24.0, 0.667, 5e-4) && near(62 / 216.0, 0.287, 5e-4) &&
                      46 + 16 == 62 && near(mix(24.0, 66.7, 0.5), 45, 0.5));
    checks.report("weights 0.889 and 0.111: 0.213 + 0.074 = 0.287, and 0.240 + 0.111 · 0.427 = 0.287",
                  near(192 / 216.0, 0.889, 5e-4) && near(24 / 216.0, 0.111, 5e-4) && near(0.889 * 0.240, 0.213, 5e-4) &&
                      near(0.111 * 0.667, 0.074, 5e-4) && near(mix(0.240, 0.667, 24 / 216.0), 0.287, 5e-4) &&
                      near(0.240 + 0.111 * 0.427, 0.287, 5e-4));
    const double middle = mix(0.240, 0.667, 24 / 216.0);
    checks.report("the light group is 8 times as far from the average",
                  near((0.667 - middle) / (middle - 0.240), 8, 1e-6) && 192 / 24 == 8);
    bool inside = true, lerp = true;
    for (int run = 0; run < 2000; ++run) {
        std::vector<double> x, w;
        double sum = 0, mean = 0;
        for (int i = 0; i < 5; ++i) {
            x.push_back(rng.uniform(-10, 10));
            w.push_back(rng.random());
            sum += w.back();
        }
        for (int i = 0; i < 5; ++i) mean += w[i] / sum * x[i];
        inside &= mean >= *std::min_element(x.begin(), x.end()) - 1e-12 &&
                  mean <= *std::max_element(x.begin(), x.end()) + 1e-12;
        const double t = rng.random();
        lerp &=
            near(mix(x[0], x[1], t), std::lerp(x[0], x[1], t)) && near(mix(x[0], x[1], t), (1 - t) * x[0] + t * x[1]);
    }
    checks.report("2,000 random weighted averages stay between the smallest and the largest value",
                  inside && mix(0, 1, 1.5) > 1);
    checks.report("a + t(b − a) = (1 − t)a + tb = std::lerp(a, b, t)", lerp);
    const double total = std::exp(2) + std::exp(1) + 1;
    checks.report("softmax of 2, 1, 0: 0.67, 0.24, 0.09",
                  all_near({std::exp(2) / total, std::exp(1) / total, 1 / total}, {0.67, 0.24, 0.09}, 6e-3));
    checks.report("between 10 → 3 and 20 → 5: 3.8 at 14; 14 is 0.4 of the way",
                  near(mix(3, 5, 0.4), 3.8) && near((14 - 10) / (20 - 10.0), 0.4));
    checks.report("sliding window: 0.75 · 84 + 36 = 99", 0.75 * 84 + 36 == 99 && near(1 - 15 / 60.0, 0.75));
    checks.report("fast errors: 70.6 ms; two shards: 38 ms",
                  near(0.7 * 100 + 0.3 * 2, 70.6) && (1000 * 20 + 9000 * 40) / 10000 == 38);

    checks.section("Practice and interview");
    checks.report("1, 2: 150 and 270 ms; 10x + 1",
                  30 + 3 * 40 == 150 && 30 + 3 * 80 == 270 &&
                      all_near(at({-1, 0, 1}, [](double x) { return 2 * (5 * x - 1) + 3; }), {-9, 1, 11}));
    const std::vector<double> doubles = {1, 2, 4, 8};
    checks.report("3: 12/x, 3 + 2x, 3x², x/(x + 1)",
                  all_near(at(doubles, [](double x) { return shared_work(12, x); }), {12, 6, 3, 1.5}) &&
                      all_near(at(doubles, [](double x) { return line(3, 2, x); }), {5, 7, 11, 19}) &&
                      all_near(at(doubles, [](double x) { return power(3, 2, x); }), {3, 12, 48, 192}) &&
                      all_near(at(doubles, [](double x) { return saturating(1, x); }), {0.5, 0.667, 0.8, 0.889}, 5e-4));
    checks.report("5: 90% → 98%: 5 times less load, that is 80% less",
                  near((1 - 0.9) / (1 - 0.98), 5, 1e-6) && near(1 - 0.02 / 0.1, 0.8));
    checks.report("6: 1 MB over 100 Mbit/s: 180 ms; half waiting at 1.25 MB",
                  near(2 * 50 + 8 / 100.0 * 1000, 180) && near(1.25 * 8 / 100 * 1000, 100));
    checks.report("7: 58 servers in 3 zones: 87, and 59: 90", 3 * ((58 + 1) / 2) == 87 && 3 * ((59 + 1) / 2) == 90);
    checks.report("8: 1 Gbit/s = 125 MB/s is the smallest", std::min({400, 900, 1000 / 8}) == 125);
    checks.report("9: p^20 for 0.90, 0.95, 0.99: 0.12, 0.36, 0.82",
                  all_near(at({0.9, 0.95, 0.99}, [](double p) { return power(1, 20, p); }), {0.12, 0.36, 0.82}, 5e-3));
    checks.report("10: 59 ms, and half of the traffic for 65 ms",
                  near(mix(50, 80, 0.3), 59) && near((65 - 50) / (80 - 50.0), 0.5));
    checks.report("interview: 1,500 → 750 → 375 servers; the gap from 99% to 99.9% shrinks 10 times",
                  1500 / 2 == 750 && 750 / 2 == 375 && near((1 - 0.99) / (1 - 0.999), 10, 1e-6));
    return checks.finish();
}
