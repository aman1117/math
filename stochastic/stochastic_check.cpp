/// Checks every formula and every number of stochastic/README.md: by hand, by listing all cases, or by
/// simulation. If the text says it, this program computes it.
#include <cmath>
#include <numeric>

#include "common/check.hpp"
#include "stochastic/processes.hpp"

using namespace stochastic;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// The same up to a relative error.
bool about(double a, double b, double relative) { return std::abs(a - b) <= relative * std::abs(b); }
double count_of(const std::vector<double>& v) { return static_cast<double>(v.size()); }

/// How many arrivals fall into each of `windows` neighbouring windows of the given length?
std::vector<double> per_window(const std::vector<double>& moments, double length, int windows) {
    std::vector<double> n(static_cast<std::size_t>(windows), 0);
    for (const double t : moments)
        if (t < length * windows) ++n[static_cast<std::size_t>(t / length)];
    return n;
}
std::vector<double> gaps_of(const std::vector<double>& moments) {
    std::vector<double> g;
    for (std::size_t i = 1; i < moments.size(); ++i) g.push_back(moments[i] - moments[i - 1]);
    return g;
}
std::vector<double> merged(std::vector<double> a, const std::vector<double>& b) {
    a.insert(a.end(), b.begin(), b.end());
    std::sort(a.begin(), a.end());
    return a;
}
template <class F>
double share_of(const std::vector<double>& v, F wanted) {
    return static_cast<double>(std::count_if(v.begin(), v.end(), wanted)) / count_of(v);
}

// ---------------------------------------------------------------- 1

void poisson_process(Checks& checks) {
    checks.section("1. The Poisson process");
    Random rng(1);
    checks.report("before you start: e^-0.2 = 0.82, and 4 tries at 1/4",
                  near(std::exp(-0.2), 0.82, 5e-3) && near(1 / 0.25, 4));
    checks.report("slots of 1, 0.1 and 0.01 s: 0.490, 0.544, 0.548, in the end 0.549",
                  near(std::pow(0.7, 2), 0.490, 5e-4) && near(std::pow(0.97, 20), 0.544, 5e-4) &&
                      near(std::pow(0.997, 200), 0.548, 5e-4) && near(nothing_comes(0.3, 2), 0.549, 5e-4));
    checks.report("the average is 3 in 10 s for every slot, and 0.6 in 2 s",
                  near(10 * 0.3, 3) && near(100 * 0.03, 3) && near(1000 * 0.003, 3) && near(0.3 * 2, 0.6));
    std::vector<double> queries, rare;
    for (int i = 0; i < 20000; ++i) queries.push_back(1 + count_of(arrivals(rng, 2000, 0.2)));
    for (int i = 0; i < 200000; ++i) rare.push_back(count_of(arrivals(rng, 1, 0.2)));
    checks.report("20,000 expiries: 1 + 2,000 × 0.2 = 401 queries, ± 20",
                  near(average(queries), 401, 0.6) && near(std_dev(queries), 20, 0.4),
                  f("{:.1f} ± {:.1f}", average(queries), std_dev(queries)));
    checks.report("a rare key: a second query with probability 0.18",
                  near(1 - nothing_comes(1, 0.2), 0.18, 2e-3) &&
                      near(share_of(rare, [](double n) { return n > 0; }), 0.1813, 0.004));

    const std::vector<double> moments = arrivals(rng, 2, 100000), n = per_window(moments, 1.5, 66000);
    bool poisson = true;
    double chance = std::exp(-3.0);
    for (int k = 0; k < 9; ++k) {
        poisson &= near(share_of(n, [k](double x) { return x == k; }), chance, 0.006);
        chance *= 3.0 / (k + 1);
    }
    checks.report("the count in a window is Poisson with mean λt = 3, and mean = variance",
                  poisson && near(average(n), 3, 0.03) && near(variance(n), 3, 0.08));
    const std::vector<double> odd(n.begin(), n.end() - 1), next(n.begin() + 1, n.end());
    checks.report("neighbouring windows are independent (correlation 0)", near(correlation(odd, next), 0, 0.015));
    const std::vector<double> gap = gaps_of(moments);
    checks.report("the gaps are exponential: mean 1/λ, standard deviation the same",
                  about(average(gap), 0.5, 0.01) && about(std_dev(gap), 0.5, 0.01) &&
                      near(correlation(std::vector<double>(gap.begin(), gap.end() - 1),
                                       std::vector<double>(gap.begin() + 1, gap.end())),
                           0, 0.01));
    checks.report("39% of the gaps are below half of the mean, 5% above three times the mean",
                  near(1 - std::exp(-0.5), 0.39, 5e-3) && near(std::exp(-3.0), 0.05, 5e-4) &&
                      near(share_of(gap, [](double g) { return g < 0.25; }), 0.393, 0.005) &&
                      near(share_of(gap, [](double g) { return g > 1.5; }), 0.0498, 0.003));
    Random day(11);
    const std::vector<double> quiet = gaps_of(arrivals(day, 3, 24 * 10000));  // hours between two errors, 10,000 days
    const double soon = share_of(quiet, [](double g) { return g < 1 / 60.0; }) * 72,
                 late = share_of(quiet, [](double g) { return g > 1; }) * 72;
    checks.report(
        "3 errors per hour: 3.5 times a day the next one comes within a minute, 3.6 times there is none for an hour",
        near(72 * (1 - nothing_comes(3, 1 / 60.0)), 3.5, 0.05) && near(72 * nothing_comes(3, 1), 3.6, 0.05) &&
            near(soon, 3.5, 0.1) && near(late, 3.6, 0.1),
        f("simulated {:.2f} and {:.2f}", soon, late));
    std::vector<double> place;
    for (int i = 0; i < 200000; ++i)
        if (const auto t = arrivals(rng, 5, 1); t.size() == 5) place.insert(place.end(), t.begin(), t.end());
    checks.report("if exactly 5 came, they lie like 5 darts: mean 1/2, variance 1/12",
                  near(average(place), 0.5, 0.003) && near(variance(place), 1.0 / 12, 0.001));

    const std::vector<double> a = arrivals(rng, 0.5, 100000), b = arrivals(rng, 1.5, 100000),
                              both = gaps_of(merged(a, b));
    checks.report("merge: rates 0.5 and 1.5 make a Poisson process with rate 2",
                  about(average(both), 0.5, 0.01) && about(std_dev(both), 0.5, 0.01) &&
                      near(share_of(both, [](double g) { return g > 0.7; }), nothing_comes(2, 0.7), 0.004));
    checks.report("both in one slot of 0.001 s: one millionth against two thousandths",
                  near(0.001 * 0.001, 1e-6) && near(2 * 0.001, 0.002));
    double first = 0;
    for (int i = 0; i < 40000; ++i) {
        double t = 1e300;
        for (int d = 0; d < 8; ++d) t = std::min(t, rng.expovariate(0.1));
        first += t / 40000;
    }
    checks.report("8 disks lose the first one 8 times as soon", about(first, 10 / 8.0, 0.02),
                  f("{:.3f} instead of 10", first));
    const auto split = deal_out(rng, moments, 4);
    const std::vector<double> one = gaps_of(split[0]);
    checks.report("split by a die with 4 sides: a Poisson process with a quarter of the rate",
                  about(average(one), 2, 0.02) && about(std_dev(one), 2, 0.02));
    checks.report("what one server gets says nothing about the others",
                  near(correlation(per_window(split[0], 1.5, 66000), per_window(split[1], 1.5, 66000)), 0, 0.012));
    bool product = true;  // P(j here, k there) = P(j) P(k), exactly
    for (int j = 0; j < 6; ++j)
        for (int k = 0; k < 6; ++k) {
            const auto p = [](double m, int c) { return std::exp(c * std::log(m) - m - log_factorial(c)); };
            product &= near(p(4, j + k) * choose(j + k, j) * std::pow(0.3, j) * std::pow(0.7, k), p(1.2, j) * p(2.8, k),
                            1e-12);
        }
    checks.report("exactly: the chances of the two parts multiply", product);

    std::vector<double> window;
    for (int run = 0; run < 400; ++run) {  // new starting times in each run; one period of 1,000 s has 500 windows
        std::vector<double> users;
        for (int u = 0; u < 1000; ++u) users.push_back(rng.uniform(0, 1000));
        const std::vector<double> count = per_window(users, 2, 500);
        window.insert(window.end(), count.begin(), count.end());
    }
    chance = std::exp(-2.0);
    poisson = true;
    for (int k = 0; k < 7; ++k) {
        poisson &= near(share_of(window, [k](double x) { return x == k; }), chance, 0.005);
        chance *= 2.0 / (k + 1);
    }
    checks.report("1,000 users like clocks: the count in 2 s is almost Poisson with mean 2",
                  poisson && near(average(window), 2, 1e-9), f("variance {:.2f}", variance(window)));

    checks.report("day and night: 4,800 + 48,000 = 52,800 orders",
                  near(8 * 60 * 10, 4800) && near(16 * 60 * 50, 48000));
    std::vector<double> kept;
    for (int day = 0; day < 4000; ++day) {  // rate 3 for 8 hours, then 15 for 16 hours; draw at 15 and thin out
        double orders = 0;
        for (const double t : arrivals(rng, 15, 24)) orders += rng.random() < (t < 8 ? 3 / 15.0 : 1);
        kept.push_back(orders);
    }
    checks.report("thinning: the count is Poisson with the area under the rate, 24 + 240 = 264",
                  near(average(kept), 264, 1) && about(variance(kept), 264, 0.08),
                  f("mean {:.1f}, variance {:.1f}", average(kept), variance(kept)));
    checks.report("your turn: 75 per hour, 1.25 per minute, 29% of the minutes are silent",
                  near(0.05 * 1500 / 60, 1.25) && near(nothing_comes(1.25, 1), 0.29, 5e-3));
}

// ---------------------------------------------------------------- 2

/// The average wait of somebody who comes at a random moment, if the gaps are drawn from this list.
double simulated_wait(Random& rng, const std::vector<double>& gaps) {
    std::vector<double> bus = {0};
    for (int i = 0; i < 200000; ++i) bus.push_back(bus.back() + rng.choice(gaps));
    double wait = 0;
    const int people = 200000;
    for (int i = 0; i < people; ++i) {
        const double t = rng.uniform(0, bus.back());
        wait += *std::upper_bound(bus.begin(), bus.end(), t) - t;
    }
    return wait / people;
}

void inspection(Checks& checks) {
    checks.section("2. The inspection paradox");
    Random rng(2);
    const std::vector<double> chunks = {2, 2, 2, 10};
    checks.report("chunks of 2, 2, 2, 10 KB: 4 on average, 7 for a random byte",
                  near(average(chunks), 4) && near(10 / 16.0 * 10 + 6 / 16.0 * 2, 7) &&
                      near(seen_from_inside(chunks), 7) && near(112 / 16.0, 7));
    checks.report("the average square is 28, the variance 12, and 4 + 12/4 = 7",
                  near(variance(chunks) + 16, 28) && near(variance(chunks), 12) && near(4 + 12 / 4.0, 7));
    checks.report("4.8 ± 3.6 KB → 7.5 KB, 4.5 ± 1.4 KB → 4.9 KB, a third less",
                  near(4.8 + 3.6 * 3.6 / 4.8, 7.5) && near(4.5 + 1.4 * 1.4 / 4.5, 4.9, 0.05) &&
                      near(1 - (4.5 + 1.4 * 1.4 / 4.5) / 7.5, 1 / 3.0, 0.02));
    checks.report("(measured in bytes by blob_storage: 4,835 ± 3,634 and 4,463 ± 1,377)",
                  near(4835 + 3634.0 * 3634 / 4835, 7566, 1) && near(4463 + 1377.0 * 1377 / 4463, 4888, 1));
    bool rule = true;
    for (int run = 0; run < 2000; ++run) {
        std::vector<double> s;
        for (int i = 0; i < 6; ++i) s.push_back(static_cast<double>(rng.randint(1, 30)));
        rule &= near(seen_from_inside(s), average(s) + variance(s) / average(s), 1e-9) &&
                seen_from_inside(s) >= average(s) - 1e-12;
    }
    checks.report("always: mean + variance / mean, and never below the mean",
                  rule && near(seen_from_inside({5, 5, 5}), 5));

    std::vector<double> random_gaps, nine_and_one(9, 1.0);
    for (int i = 0; i < 400000; ++i) random_gaps.push_back(rng.expovariate(0.1));
    nine_and_one.push_back(91);
    checks.report("buses like clockwork: gap 10, wait 5",
                  near(seen_from_inside({10}), 10) && near(simulated_wait(rng, {10}), 5, 0.05));
    checks.report("random buses: average square 200, gap 20, wait 10",
                  near(10 * 10 + 10 * 10, 200) && about(seen_from_inside(random_gaps), 20, 0.01) &&
                      near(simulated_wait(rng, random_gaps), 10, 0.15));
    checks.report("nine gaps of 1 and one of 91: average square 829, gap 83, wait 41",
                  near(average(nine_and_one), 10) && near((9 + 91.0 * 91) / 10, 829) &&
                      near(seen_from_inside(nine_and_one), 83, 0.2) && near(829 / 20.0, 41, 0.5) &&
                      near(simulated_wait(rng, nine_and_one), 41.45, 0.5));
    checks.report("30% of the meetings, 12% of the people", near(0.3 * 2 / 5, 0.12));
    checks.report("1.3 editors, an edit is seen by 0.6 others, not by 0.3",
                  near(0.8 * 1 + 0.1 * 2 + 0.1 * 3, 1.3) && near((0.1 * 2 * 1 + 0.1 * 3 * 2) / 1.3, 0.6, 0.02) &&
                      near((0.8 * 1 + 0.1 * 4 + 0.1 * 9) / 1.3 - 1, 0.8 / 1.3));
    std::vector<double> blocks(32, 0.125);
    blocks.push_back(4);
    checks.report("blocks: 0.24 MiB on average, 2.1 MiB around a byte; 33 blocks, not 4",
                  near(average(blocks), 0.24, 5e-3) && near(seen_from_inside(blocks), 2.1, 0.05) &&
                      near(total(blocks), 8) && near(8 / 0.24, 33, 0.5) &&
                      std::lround(8 / seen_from_inside(blocks)) == 4);
    checks.report("your turn: 19.9 ms, and half of the running requests are slow",
                  near(0.99 * 10 + 0.01 * 1000, 19.9) && near(10 / 19.9, 0.5, 5e-3));
}

// ---------------------------------------------------------------- 3

/// The best possible hit ratio: when the cache is full, throw out the key that is needed last (Belady).
double best_hit_ratio(const std::vector<int>& keys, std::size_t room, std::size_t warm_up) {
    std::vector<int> kept;
    i64 hits = 0;
    const auto next_use = [&](int key, std::size_t from) {
        return std::find(keys.begin() + static_cast<std::ptrdiff_t>(from), keys.end(), key);
    };
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (std::find(kept.begin(), kept.end(), keys[i]) != kept.end()) {
            hits += i >= warm_up;
            continue;
        }
        if (kept.size() == room)
            kept.erase(std::max_element(kept.begin(), kept.end(),
                                        [&](int x, int y) { return next_use(x, i) < next_use(y, i); }));
        kept.push_back(keys[i]);
    }
    return static_cast<double>(hits) / static_cast<double>(keys.size() - warm_up);
}

/// A piece of work of `work` hours that starts again after each interruption. Returns the average time.
double simulated_job(Random& rng, double work, double rate, double restart, int runs) {
    double sum = 0;
    for (int k = 0; k < runs; ++k)
        for (double left = 0;;) {
            left = rng.expovariate(rate);
            if (left >= work) {
                sum += work;
                break;
            }
            sum += left + restart;
        }
    return sum / runs;
}

void cycles(Checks& checks) {
    checks.section("3. Cycles: renewal-reward");
    Random rng(3);
    const Answers small = ttl_cache({0, 1, 2, 4, 7, 9, 11}, 5);
    checks.report("requests at 0, 1, 2, 4, 7, 9, 11, TTL 5: 5 hits, 2 misses, 71%",
                  small.hits == 5 && small.misses == 2 && near(small.hit_ratio(), 0.71, 5e-3) &&
                      ttl_cache({0, 1, 2, 4, 7, 9, 11, 14}, 5).misses == 3);
    checks.report("the formula: 2.5 / 3.5, one miss in 7 s", near(ttl_hit_ratio(0.5, 5), 5 / 7.0) &&
                                                                 near(1 / (5 + 1 / 0.5), 1 / 7.0) &&
                                                                 near(0.5 / (1 + 0.5 * 5), 1 / 7.0));
    checks.report("one request per second: 91% with TTL 10 s, 99% with 100 s, 9% are misses",
                  near(ttl_hit_ratio(1, 10), 0.91, 1e-3) && near(ttl_hit_ratio(1, 100), 0.99, 1e-3) &&
                      near(1 - ttl_hit_ratio(1, 10), 0.09, 1e-3));
    bool same = true;
    for (const auto& [rate, ttl] : {std::pair{0.5, 5.0}, {1.0, 10.0}, {0.1, 10.0}, {3.0, 0.1}, {0.02, 200.0}})
        same &= near(ttl_cache(arrivals(rng, rate, 300000 / rate), ttl).hit_ratio(), ttl_hit_ratio(rate, ttl), 0.004);
    checks.report("five simulated caches agree with the formula", same);
    double reward = 0, time = 0;
    for (int i = 0; i < 400000; ++i) {
        const double c = rng.uniform(1, 3);
        time += c;
        reward += c * c;  // the reward depends on the length of its cycle: E[C²] / E[C]
    }
    checks.report("the theorem also holds if long cycles bring more", near(reward / time, (13 / 3.0) / 2, 0.01),
                  f("{:.3f}", reward / time));
    checks.report("the wrong average of 3/4 and 2/3 is 0.708, the truth is 0.714",
                  near((3 / 4.0 + 2 / 3.0) / 2, 0.708, 5e-4) && near(5 / 7.0, 0.714, 5e-4));

    Answers places;
    for (const auto& here : deal_out(rng, arrivals(rng, 1, 400000), 10)) {
        const Answers a = ttl_cache(here, 10);
        places.hits += a.hits;
        places.misses += a.misses;
    }
    checks.report("10 locations: 50% instead of 91%, 0.5 requests per second instead of 0.09 reach the origin",
                  near(ttl_hit_ratio(0.1, 10), 0.5) && near(places.hit_ratio(), 0.5, 0.005) &&
                      near(10 * 0.1 / 2, 0.5) && near(1 / 11.0, 0.09, 1e-3) &&
                      near(static_cast<double>(places.misses) / 400000, 0.5, 0.006));

    const std::vector<double> four = {0.4, 0.3, 0.2, 0.1};
    const auto asked = [](double p) { return 1 - std::exp(-3 * p); };
    checks.report("Che with 4 keys: T = 3 gives 0.70, 0.59, 0.45, 0.26, together 2.0",
                  near(asked(0.4), 0.70, 5e-3) && near(asked(0.3), 0.59, 5e-3) && near(asked(0.2), 0.45, 5e-3) &&
                      near(asked(0.1), 0.26, 5e-3) && near(different_keys(four, 3), 2, 0.005) &&
                      near(che_time(four, 2), 3, 0.01));
    checks.report(
        "within exactly 3 requests the first key is asked for with probability 0.78; for small shares the two agree",
        near(1 - std::pow(0.6, 3), 0.78, 5e-3) && near(1 - std::pow(0.999, 1000), 1 - std::exp(-1.0), 5e-4));
    double exact = 0;  // the cache holds the last two different keys: i was last, and the last other key was j
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = 0; j < 4; ++j)
            if (i != j) exact += four[i] * four[j] / (1 - four[i]) * (four[i] + four[j]);
    std::vector<int> keys;
    for (int i = 0; i < 400000; ++i)
        keys.push_back(static_cast<int>(rng.choices(std::vector<int>{0, 1, 2, 3}, four)[0]));
    checks.report("its hit ratio is 0.57, the exact one 0.58",
                  near(che_hit_ratio(four, 2), 0.57, 5e-3) &&
                      near(0.4 * 0.70 + 0.3 * 0.59 + 0.2 * 0.45 + 0.1 * 0.26, 0.57, 5e-3) && near(exact, 0.58, 5e-3) &&
                      near(lru_cache(keys, 2, 100).hit_ratio(), exact, 0.003),
                  f("exact {:.4f}", exact));
    std::vector<double> zipf;
    for (int r = 1; r <= 1000; ++r) zipf.push_back(std::pow(r, -0.9));
    const double all = total(zipf);
    for (double& p : zipf) p /= all;
    std::vector<int> names(1000);
    std::iota(names.begin(), names.end(), 0);
    const std::vector<int> stream = rng.choices(names, zipf, 200000);
    double worst = 0;
    for (const std::size_t room : {10u, 100u, 400u})
        worst = worse(worst, std::abs(lru_cache(stream, room, 20000).hit_ratio() -
                                      che_hit_ratio(zipf, static_cast<double>(room))));
    checks.report("1,000 keys: Che is within half a percentage point of LRU", worst < 0.005, f("{:.4f}", worst));
    std::vector<int> even, loop;
    for (int i = 0; i < 200000; ++i) even.push_back(static_cast<int>(rng.below(50)));
    for (int i = 0; i < 4000; ++i) loop.push_back(i % 11);
    checks.report("all keys equally popular: hit ratio K / N",
                  near(lru_cache(even, 20, 1000).hit_ratio(), 0.4, 0.005) &&
                      near(che_hit_ratio(std::vector<double>(50, 0.02), 20), 0.4, 1e-9));
    const std::vector<int> some(even.begin(), even.begin() + 4000);
    checks.report("but a cache that can see the future does better, even if all keys are equally popular",
                  best_hit_ratio(some, 20, 500) > 0.6, f("{:.2f} instead of 0.40", best_hit_ratio(some, 20, 500)));
    checks.report("a loop over 11 keys with room for 4: at best 3/10, and LRU gets 0",
                  near(best_hit_ratio(loop, 4, 100), 0.3, 0.01) && lru_cache(loop, 4).hits == 0,
                  f("{:.3f}", best_hit_ratio(loop, 4, 100)));
    checks.report("a cache that keeps 4 of the 11 keys for ever gets 4/11, a little more",
                  near(static_cast<double>(std::count_if(loop.begin(), loop.end(), [](int key) { return key < 4; })) /
                           static_cast<double>(loop.size()),
                       4 / 11.0, 1e-3) &&
                      4 / 11.0 > 3 / 10.0);

    checks.report("one hour of work: 0.37, 2.72 tries, 1.72 + 0.17 = 1.89 hours",
                  near(std::exp(-1.0), 0.37, 5e-3) && near(std::exp(1.0), 2.72, 5e-3) &&
                      near(std::exp(1.0) - 1, 1.72, 5e-3) && near(time_with_restarts(1, 1, 0.1), 1.89, 5e-3));
    checks.report("simulated",
                  about(simulated_job(rng, 1, 1, 0.1, 300000), time_with_restarts(1, 1, 0.1), 0.01) &&
                      about(simulated_job(rng, 2, 0.7, 0.3, 300000), time_with_restarts(2, 0.7, 0.3), 0.01));
    checks.report("four pieces of 15 minutes: 1.25 hours", near(4 * time_with_restarts(0.25, 1, 0.1), 1.25, 1e-3));
    const double M = 100, c = 2, tau = 20;  // save every 20 minutes, 2 minutes per save, one break in 100 minutes
    checks.report(
        "saves and breaks: the shortcut says 20% lost, the exact share is 19%",
        near(c / tau + tau / (2 * M), 0.2) && near(1 - tau / time_with_restarts(tau + c, 1 / M, 0), 0.19, 5e-3));
    std::vector<double> clock;
    for (int i = 0; i < 1000; ++i) clock.push_back(6.0 * i);
    checks.report("one request every 6 s with TTL 5 s never hits; the formula says 45%",
                  ttl_cache(clock, 5).hits == 0 && near(ttl_hit_ratio(1 / 6.0, 5), 0.45, 5e-3));
    checks.report("your turn: 75% and 9%", near(ttl_hit_ratio(3, 1), 0.75) && near(ttl_hit_ratio(0.1, 1), 0.09, 1e-3));
}

// ---------------------------------------------------------------- 4

/// Walks from `from` until 0 or `top`: the share that ends at the top, and the average number of steps.
std::pair<double, double> simulated_walks(Random& rng, int from, int top, double up, int runs) {
    double reached = 0, steps = 0;
    for (int k = 0; k < runs; ++k) {
        int at = from;
        for (; at > 0 && at < top; ++steps) at += rng.random() < up ? 1 : -1;
        reached += at == top;
    }
    return {reached / runs, steps / runs};
}

void random_walks(Checks& checks) {
    checks.section("4. Random walks");
    Random rng(4);
    checks.report(
        "1,000 moments at +1: 250 + 62.5 + 15.6 + ... = 333 alerts at +3",
        near(250 / (1 - 0.25), 333, 0.5) && near(1000 * reaches_top(1, 3), 333, 0.5) && near(250 / 16.0, 15.6, 0.05));
    checks.report("a distance of 10 leaves 4 of 40", near(40 * reaches_top(1, 10), 4));
    Random night(11898);  // the seed of ./run stochastic/flapping and of the figure
    QueueWalk queue{1, 200, 100};
    Alert one{101, 100}, two{110, 100};
    for (int i = 0; i < 6000; ++i) {
        const int length = queue.step(night);
        one.see(length);
        two.see(length);
    }
    checks.report("the night in the picture: 40 alerts with one limit, 4 with two", one.fired == 40 && two.fired == 4);
    std::vector<Alert> alerts = {{101, 100}, {102, 100}, {103, 100}, {105, 100}, {110, 100}};
    QueueWalk busy{1, 200, 100};
    for (int i = 0; i < 20000000; ++i) {
        const int length = busy.step(rng);
        for (Alert& a : alerts) a.see(length);
    }
    bool shares = true;
    for (const Alert& a : alerts)
        shares &=
            about(static_cast<double>(a.fired) / static_cast<double>(alerts[0].fired), 1.0 / (a.on_at - 100), 0.05);
    checks.report("many nights: 1, 1/2, 1/3, 1/5 and 1/10 of the alerts are left", shares,
                  f("{:,} → {:,}", alerts[0].fired, alerts.back().fired));

    std::vector<double> end100, end10000;
    for (int k = 0; k < 20000; ++k) {
        int at = 0;
        for (int i = 0; i < 100; ++i) at += rng.random() < 0.5 ? 1 : -1;
        end100.push_back(at);
        if (k >= 4000) continue;
        at = 0;
        for (int i = 0; i < 200; ++i) {  // 50 steps at once: count the ones among 50 random bits
            int up = 0;
            for (std::uint64_t bits = rng.getrandbits(50); bits; bits &= bits - 1) ++up;
            at += 2 * up - 50;
        }
        end10000.push_back(at);
    }
    checks.report("a fair walk is 10 away after 100 steps and 100 away after 10,000",
                  about(std_dev(end100), 10, 0.02) && about(std_dev(end10000), 100, 0.03),
                  f("{:.1f} and {:.0f}", std_dev(end100), std_dev(end10000)));
    bool first_step = true;
    for (const double p : {0.5, 0.45, 0.6, 1 / 2.25})
        for (int w = 2; w <= 12; ++w) {
            first_step &= near(reaches_top(0, w, p), 0) && near(reaches_top(w, w, p), 1);
            for (int i = 1; i < w; ++i)
                first_step &= near(reaches_top(i, w, p),
                                   p * reaches_top(i + 1, w, p) + (1 - p) * reaches_top(i - 1, w, p), 1e-12);
        }
    checks.report("both formulas solve the first-step equation at every place", first_step);
    bool duration = true;
    for (int w = 2; w <= 20; ++w)
        for (int i = 1; i < w; ++i)
            duration &= near(steps_to_leave(i, w), 1 + steps_to_leave(i + 1, w) / 2 + steps_to_leave(i - 1, w) / 2);
    checks.report("i (w − i) solves the equation for the time", duration && near(steps_to_leave(1, 3), 2));
    const auto [third, two_steps] = simulated_walks(rng, 1, 3, 0.5, 300000);
    checks.report("simulated: from 1, one third reaches 3 before 0, after 2 steps on average",
                  near(third, 1 / 3.0, 0.004) && near(two_steps, 2, 0.02));
    const double r = 1 / 0.8, up = 0.8 / 1.8;
    checks.report("80% load: r = 1.25, and 3% of the climbs reach +10",
                  near((1 - up) / up, r) && near(0.25 / (std::pow(1.25, 10) - 1), 0.03, 5e-4) &&
                      near(reaches_top(1, 10, up), 0.03, 5e-4) &&
                      near(simulated_walks(rng, 1, 10, up, 300000).first, 0.0301, 0.0015));
    checks.report("from the middle of ±10: 100 steps; of ±100: 10,000",
                  near(steps_to_leave(10, 20), 100) && near(steps_to_leave(100, 200), 10000) &&
                      about(simulated_walks(rng, 10, 20, 0.5, 20000).second, 100, 0.03));
    checks.report("up in 55% of the steps: drift 0.1, σ = 0.995, equal to the noise after 99 steps",
                  near(0.55 - 0.45, 0.1) && near(std::sqrt(1 - 0.01), 0.995, 5e-4) && near(0.99 / 0.01, 99));
    checks.report("the backlog: 900 minutes = 15 hours; after a week 10,080 ± 3,012",
                  near(30.0 * 30, 900) && near(900 / 60.0, 15) && near(7 * 24 * 60, 10080) &&
                      near(30 * std::sqrt(10080), 3012, 0.5));
    checks.report("coming back to 0: the chance to get to w first is 1/w, the time w − 1",
                  near(reaches_top(1, 1000), 0.001) && near(steps_to_leave(1, 1000), 999));
    checks.report("your turn: 900 s and 3,600 s",
                  near(steps_to_leave(30, 60), 900) && near(900 / 60.0, 15) && near(steps_to_leave(60, 120), 3600));
}

// ---------------------------------------------------------------- 5

/// The slowest rate at which a server with random arrivals forgets its start: the second-smallest eigenvalue of
/// its table of rates, cut off at `levels` requests. Every length n flows to n + 1 at the rate `load` and to
/// n − 1 at the rate 1; the symmetric form of this table has −√load beside the diagonal. The number of negative
/// pivots of (table − x) is the number of eigenvalues below x, so x can be found by halving an interval.
double forgetting_rate(double load, int levels) {
    const auto below = [&](double x) {
        int n = 0;
        double pivot = 1;
        for (int i = 0; i < levels; ++i) {
            const double diagonal = (i + 1 < levels ? load : 0) + (i > 0 ? 1 : 0);
            pivot = diagonal - x - (i > 0 ? load / pivot : 0);
            if (pivot == 0) pivot = 1e-300;
            n += pivot < 0;
        }
        return n;
    };
    double lo = 1e-9, hi = 1;  // the smallest eigenvalue is 0: the steady state itself
    for (int i = 0; i < 60; ++i) (below((lo + hi) / 2) >= 2 ? hi : lo) = (lo + hi) / 2;
    return lo;
}

/// The same server as a simulation: requests inside at time t, on average over many runs that start empty.
double simulated_inside(Random& rng, double load, double t, int runs) {
    double sum = 0;
    for (int k = 0; k < runs; ++k) {
        int n = 0;
        for (double now = 0;;) {
            const double all = load + (n > 0 ? 1 : 0);
            now += rng.expovariate(all);
            if (now > t) break;
            n += rng.random() * all < load ? 1 : -1;
        }
        sum += n;
    }
    return sum / runs;
}

void markov_chains(Checks& checks) {
    checks.section("5. Markov chains");
    Random rng(5);
    const Table table = {{0.9, 0.1}, {0.3, 0.7}};
    const std::vector<double> fast = {1000, 900, 840, 804, 782}, slow = {0, 300, 480, 588, 653};
    bool rows = true, factor = true;
    std::vector<double> x = {1, 0}, y = {0, 1};
    for (std::size_t s = 0; s < 5; ++s) {
        rows &= near(1000 * x[0], fast[s], 0.5) && near(1000 * y[0], slow[s], 0.5);
        const auto nx = next_shares(x, table), ny = next_shares(y, table);
        factor &= near(nx[0] - 0.75, 0.6 * (x[0] - 0.75), 1e-12) && near(ny[0] - 0.75, 0.6 * (y[0] - 0.75), 1e-12);
        x = nx;
        y = ny;
    }
    checks.report("the two rows of the table", rows);
    checks.report(
        "each step multiplies the distance from 750 by 0.6",
        factor && near(250 * std::pow(0.6, 4), 32, 0.5) && near(after_steps({1, 0}, table, 30)[0], 0.75, 1e-6));
    checks.report("0.3 + 0.6 · 0.75 = 0.75 = b / (a + b)", near(0.3 + 0.6 * 0.75, 0.75) && near(0.3 / 0.4, 0.75));
    checks.report("after 10 s less than 1% of the difference is left; relaxation time 2.5 s",
                  std::pow(0.6, 10) < 0.01 && near(1 / (0.1 + 0.3), 2.5));

    checks.report("relaxation time of a queue: 12 at 50%, 380 at 90%, 33 times as long",
                  near(relaxation_time(0.5), 12, 0.5) && near(relaxation_time(0.9), 380, 0.5) &&
                      near(relaxation_time(0.9) / relaxation_time(0.5), 33, 0.5));
    checks.report("compared with the eigenvalue of a table with 4,000 rows",
                  about(1 / forgetting_rate(0.5, 4000), relaxation_time(0.5), 1e-3) &&
                      about(1 / forgetting_rate(0.9, 4000), relaxation_time(0.9), 1e-3),
                  f("{:.2f} and {:.1f}", 1 / forgetting_rate(0.5, 4000), 1 / forgetting_rate(0.9, 4000)));
    checks.report(
        "90% of the normal length: after 10 service times at 50% load, after 275 at 90%",
        near(mean_inside(0.5, 0, {10.25})[0], 0.9 * 1, 0.002) && near(mean_inside(0.9, 0, {275})[0], 0.9 * 9, 0.005));
    checks.report("simulated: 20,000 servers that start empty",
                  about(simulated_inside(rng, 0.9, 275, 20000), 8.1, 0.03) &&
                      about(simulated_inside(rng, 0.5, 10.25, 100000), 0.9, 0.03));

    std::vector<double> path, means;
    bool is_fast = true;
    for (int i = 0; i < 400000; ++i) {
        path.push_back(is_fast);
        is_fast = rng.random() < (is_fast ? 0.9 : 0.3);
    }
    const auto lag = [&](std::ptrdiff_t k) {
        return correlation(std::vector<double>(path.begin(), path.end() - k),
                           std::vector<double>(path.begin() + k, path.end()));
    };
    checks.report("autocorrelation 0.6, 0.36, 0.22", near(lag(1), 0.6, 0.01) && near(lag(2), 0.36, 0.01) &&
                                                         near(lag(3), 0.22, 0.012) &&
                                                         near(std::pow(0.6, 3), 0.22, 5e-3));
    for (int k = 0; k < 8000; ++k) {
        bool state = rng.random() < 0.75;
        double sum = 0;
        for (int i = 0; i < 1000; ++i) {
            sum += state;
            state = rng.random() < (state ? 0.9 : 0.3);
        }
        means.push_back(sum / 1000);
    }
    checks.report("1,000 measurements in a row are worth 250",
                  near((1 + 0.6) / (1 - 0.6), 4) && near(1 + 2 * 0.6 / (1 - 0.6), 4) &&
                      about(variance(means), 0.75 * 0.25 / 250, 0.06),
                  f("{:.0f}", 0.75 * 0.25 / variance(means)));

    checks.report("5% false alarms: 20, 420 and 8,420 checks until 1, 2 and 3 in a row",
                  near(checks_until_row(1, 0.05), 20, 1e-6) && near(checks_until_row(2, 0.05), 420, 1e-6) &&
                      near(checks_until_row(3, 0.05), 8420, 1e-6));
    checks.report("that is 20 minutes, 7 hours, 6 days", near(420 / 60.0, 7) && near(8420 / 1440.0, 6, 0.2));
    double needed = 0;
    for (int k = 0; k < 100000; ++k)
        for (int row = 0; row < 3; ++needed) row = rng.random() < 0.3 ? row + 1 : 0;
    checks.report("simulated with 30%", about(needed / 100000, checks_until_row(3, 0.3), 0.02),
                  f("{:.1f}", needed / 100000));

    const std::vector<double> tau = climb_times(3, 1 / 5.0, 1);
    checks.report("three copies: 1.7 + 6.7 + 71.7 = 80 days", near(tau[0], 1.7, 0.05) && near(tau[1], 6.7, 0.05) &&
                                                                  near(tau[2], 71.7, 0.05) &&
                                                                  near(total(tau), 80, 0.01));
    double life = 0;
    for (int k = 0; k < 20000; ++k)
        for (int lost = 0; lost < 3;) {  // the first of all running clocks rings
            const double die = (3 - lost) / 5.0, repair = lost;
            life += rng.expovariate(die + repair) / 20000;
            lost += rng.random() * (die + repair) < die ? 1 : -1;
        }
    checks.report("simulated with clocks", about(life, 80, 0.03), f("{:.1f} days", life));

    double best = 0, second = 0;
    int best_story = -1;
    for (int story = 0; story < 8;
         ++story) {  // bit k: is the car on the side road at signal k? The signals say 0, 1, 0.
        double p = 1;
        for (int k = 0; k < 3; ++k) {
            const int road = story >> k & 1, signal = k == 1;
            p *= road == signal ? 0.6 : 0.4;
            if (k > 0) p *= road == (story >> (k - 1) & 1) ? 0.9 : 0.1;
        }
        if (p > best) {
            best = p;
            best_story = story;
        }
        if (story == 2) second = p;
    }
    checks.report(
        "the hidden road: 0.117 against 0.002, 54 times; of all 8 stories 'always motorway' wins",
        best_story == 0 && near(best, 0.117, 5e-4) && near(second, 0.002, 5e-4) && near(best / second, 54, 0.5));
    const Table link = {{0.95, 0.05}, {0.2, 0.8}};
    checks.report("your turn: 0.35, 0.8 and 0.75",
                  near(after_steps({0, 1}, link, 2)[0], 0.35) && near(steady_state(link)[0], 0.8, 1e-9) &&
                      near(1 - 0.05 - 0.2, 0.75) && near(0.8 - 0.2, 0.6) && near(0.8 - 0.35, 0.45));
}

// ---------------------------------------------------------------- 6

Table random_table(Random& rng, std::size_t n) {
    Table t(n, std::vector<double>(n));
    for (auto& row : t) {
        double sum = 0;
        for (double& p : row) sum += p = rng.random() < 0.4 ? 0.02 : rng.random();
        for (double& p : row) p /= sum;
    }
    return t;
}

void steady_states(Checks& checks) {
    checks.section("6. Steady states and balance");
    Random rng(6);
    const auto change = [](double dead) { return 5 - 200 * dead / 5000; };
    checks.report("dead keys: +5, +3, 0, −15 per second", near(change(0), 5) && near(change(50), 3) &&
                                                              near(change(125), 0) && near(change(500), -15) &&
                                                              near(125 / 5000.0, 0.025));
    double level = 0;
    int dead = 500;
    for (int s = 0; s < 40000; ++s) {
        int deleted = 0;
        for (int look = 0; look < 200; ++look) deleted += rng.below(5000) < dead - deleted;
        dead += 5 - deleted;
        if (s >= 1000) level += dead / 39000.0;
    }
    checks.report("simulated: 125 dead keys", about(level, 125, 0.03), f("{:.1f}", level));
    const std::vector<double> two = steady_state({{0.9, 0.1}, {0.3, 0.7}});
    checks.report("fast 0.75, slow 0.25; 75 servers change each way", near(two[0], 0.75, 1e-9) &&
                                                                          near(1000 * two[0] * 0.1, 75, 1e-6) &&
                                                                          near(1000 * two[1] * 0.3, 75, 1e-6));

    bool cuts = true, by_cycles = true;
    for (int run = 0; run < 30; ++run) {
        const Table t = random_table(rng, 5);
        const std::vector<double> pi = steady_state(t);
        cuts &= near(total(pi), 1, 1e-9);
        for (int side = 1; side < 31; ++side) {  // every way to divide 5 states into two sides
            double there = 0, back = 0;
            for (std::size_t i = 0; i < 5; ++i)
                for (std::size_t j = 0; j < 5; ++j) {
                    const bool from = side >> i & 1, to = side >> j & 1;
                    if (from && !to) there += pi[i] * t[i][j];
                    if (!from && to) back += pi[i] * t[i][j];
                }
            cuts &= near(there, back, 1e-10);
        }
    }
    checks.report("random chains with 5 states: the flows are equal across all 30 cuts", cuts);
    for (int run = 0; run < 3; ++run) {
        const Table t = random_table(rng, 4);
        const std::vector<double> pi = steady_state(t);
        std::vector<double> time(4, 0);
        double cycles = 0;
        for (std::size_t state = 0; cycles < 60000;) {
            ++time[state];
            double u = rng.random();
            std::size_t next = 0;
            while (next < 3 && u >= t[state][next]) u -= t[state][next++];
            state = next;
            cycles += state == 0;
        }
        for (std::size_t j = 0; j < 4; ++j) by_cycles &= near(time[j] / total(time), pi[j], 0.01);
        by_cycles &= about(total(time) / cycles, 1 / pi[0], 0.03);  // the mean time between two visits
    }
    checks.report("time in a state per cycle / length of a cycle; a share is 1 / (time between visits)", by_cycles);
    const Table to_and_fro = {{0, 1}, {1, 0}};
    checks.report(
        "a periodic chain never forgets: after 1,000 steps it is where it started",
        near(after_steps({1, 0}, to_and_fro, 1000)[0], 1) && near(after_steps({1, 0}, to_and_fro, 1001)[0], 0));

    const std::vector<double> broken = up_and_down({2 * 0.1, 0.1}, {1, 2});
    checks.report("two machines: weights 1, 0.2, 0.01; 82.6%, 16.5%, 0.8%",
                  near(broken[0], 1 / 1.21) && near(broken[0], 0.826, 5e-4) && near(broken[1], 0.165, 5e-4) &&
                      near(broken[2], 0.008, 5e-4));
    checks.report("the same as two independent machines, each broken for 1 of 11 days",
                  near(broken[2], 1 / 121.0) && near(broken[0], 100 / 121.0));
    const std::vector<double> queue = up_and_down(std::vector<double>(200, 0.8), std::vector<double>(200, 1));
    checks.report("the queue of a server at 80% load: shares 0.2 · 0.8^n",
                  near(queue[0], 0.2, 1e-9) && near(queue[5], 0.2 * std::pow(0.8, 5), 1e-9));

    const std::vector<std::vector<int>> links = {{1, 2}, {2}, {0}, {2}};
    const Table web = surfer(links);
    const std::vector<double> rank = steady_state(web);
    checks.report("the four pages: 37%, 20%, 39%, 4%", near(rank[0], 0.37, 5e-3) && near(rank[1], 0.20, 5e-3) &&
                                                           near(rank[2], 0.39, 5e-3) && near(rank[3], 0.04, 5e-3));
    bool formula = true;
    for (std::size_t j = 0; j < 4; ++j) {
        double sum = 0.15 / 4;
        for (std::size_t i = 0; i < 4; ++i)
            for (const int to : links[i])
                sum += to == static_cast<int>(j) ? 0.85 * rank[i] / static_cast<double>(links[i].size()) : 0;
        formula &= near(sum, rank[j], 1e-9);
    }
    checks.report("they solve the PageRank equation; for A: 0.15/4 + 0.85 · 0.39 = 0.37",
                  formula && near(0.15 / 4 + 0.85 * 0.39, 0.37, 5e-3));
    std::vector<std::vector<int>> wild(12);
    for (auto& l : wild)
        for (int k = static_cast<int>(rng.below(4)); k > 0; --k) l.push_back(static_cast<int>(rng.below(12)));
    bool coupled = true;
    for (const Table& t : {web, surfer(wild)}) {
        std::vector<std::vector<double>> start(t.size(), std::vector<double>(t.size(), 0));
        for (std::size_t s = 0; s < t.size(); ++s) start[s][s] = 1;
        for (int n = 1; n <= 50; ++n) {
            for (auto& s : start) s = next_shares(s, t);
            for (std::size_t j = 0; j < t.size(); ++j) {
                double lo = 1, hi = 0;
                for (const auto& s : start) {
                    lo = std::min(lo, s[j]);
                    hi = std::max(hi, s[j]);
                }
                coupled &= hi - lo <= std::pow(0.85, n) + 1e-12;
            }
        }
    }
    checks.report("after n clicks two starts differ by at most 0.85^n: 4% after 20, 0.03% after 50",
                  coupled && near(std::pow(0.85, 20), 0.04, 5e-3) && near(std::pow(0.85, 50), 0.0003, 5e-5));
    const std::vector<std::vector<int>> friends = {{1, 2, 3}, {0, 2}, {0, 1, 4}, {0, 4}, {2, 3}};
    Table wander(5, std::vector<double>(5, 0));
    for (std::size_t i = 0; i < 5; ++i)
        for (const int j : friends[i])
            wander[i][static_cast<std::size_t>(j)] = 1.0 / static_cast<double>(friends[i].size());
    const std::vector<double> stay = steady_state(wander);
    bool degrees = true;
    for (std::size_t i = 0; i < 5; ++i) degrees &= near(stay[i], static_cast<double>(friends[i].size()) / 12, 1e-9);
    checks.report("links in both directions: the time is proportional to the number of neighbours", degrees);
    const std::vector<double> ring = steady_state({{0.5, 0.5, 0}, {0, 0.5, 0.5}, {0.5, 0, 0.5}});
    checks.report("a ring: all shares are 1/3, but nothing flows from B to A",
                  near(ring[0], 1 / 3.0, 1e-9) && near(ring[1], 1 / 3.0, 1e-9));
    checks.report("a retry costs 1 token, a success earns 0.1: 10%; 2,000 keys/s for 60 s: 120,000",
                  near(0.1 / 1, 0.10) && near(2000 * 60, 120000));
    const std::vector<double> fleet = steady_state({{0.98, 0.02}, {0.38, 0.62}});
    checks.report("your turn: 5% are broken, 19 break and 19 are repaired per hour",
                  near(fleet[1], 0.05, 1e-9) && near(950 * 0.02, 19) && near(50 * 0.38, 19));
}

// ---------------------------------------------------------------- 7

void feedback(Checks& checks) {
    checks.section("7. Feedback, growth and epidemics");
    Random rng(7);
    double x = 1000, sum = 0;
    for (int k = 0; k < 60; ++k) {
        sum += x;
        x *= 0.5;
    }
    checks.report("gain 0.5: 1,000 + 500 + 250 + ... = 2,000", near(sum, 2000, 1e-6) && near(1000 / (1 - 0.5), 2000));
    double i = 1;  // the S-curve in tiny steps: i grows by β u / n of itself, u = n − i
    bool curve = true;
    const double n = 1000, beta = 1.7, step = 1e-4;
    for (int k = 1; k <= 80000; ++k) {
        i += step * beta * i * (n - i) / n;
        if (k % 10000 == 0) curve &= about(i, logistic(n, beta, k * step), 0.002);
    }
    checks.report("the logistic formula solves 'every member reaches β others per second'", curve);
    bool odds = true;
    for (double t = 0; t < 12; t += 0.5) {
        const double known = logistic(n, beta, t);
        odds &= about(known / (n - known), std::exp(beta * t) / (n - 1), 1e-6);
    }
    checks.report("the odds are e^(βt) / (n − 1)", odds);
    checks.report("1,000 members, one call per second: 129 after 5 s, 523 after 7 s, 957 after 10 s",
                  near(logistic(1000, 1, 5), 129, 0.5) && near(logistic(1000, 1, 7), 523, 0.5) &&
                      near(logistic(1000, 1, 10), 957, 0.5));
    Random dice(12);
    const auto until_half =
        [&](int start) {  // i members reach somebody new at the rate i (n − i) / n: when do 500 of 1,000 know it?
            std::vector<double> times;
            for (int k = 0; k < 4000; ++k) {
                double t = 0;
                for (int knows = start; knows < 500; ++knows) t += dice.expovariate(knows * (1000 - knows) / 1000.0);
                times.push_back(t);
            }
            return times;
        };
    const std::vector<double> from_one = until_half(1), from_fifty = until_half(50);
    checks.report(
        "with real dice half of them know it after 7.5 ± 1.3 s instead of 6.9 s; from 50 members on only ± 0.2 s",
        near(std::log(999), 6.9, 0.01) && near(average(from_one), 7.5, 0.1) && near(std_dev(from_one), 1.3, 0.1) &&
            std_dev(from_fifty) < 0.2 && near(average(from_fifty), std::log(950 / 50.0), 0.05),
        f("{:.2f} ± {:.2f} and {:.2f} ± {:.2f}", average(from_one), std_dev(from_one), average(from_fifty),
          std_dev(from_fifty)));
    double rounds = 0;
    for (int k = 0; k < 4000; ++k) rounds += static_cast<double>(rumour(rng, 1000).size() - 1) / 4000;
    checks.report("a rumour among 1,000: 10 + 7 = 17 rounds by the formula, 18.0 simulated",
                  near(std::log2(1000), 10, 0.05) && near(std::log(1000), 7, 0.1) &&
                      near(std::log2(1000) + std::log(1000), 17, 0.2) && near(rounds, 18.0, 0.1),
                  f("{:.2f}", rounds));
    checks.report("a server is missed by 1,000 calls with probability 0.37",
                  near(std::pow(1 - 1 / 1000.0, 1000), 0.37, 5e-3));
    checks.report("a million servers: 34 rounds, twice as many",
                  near(std::log2(1e6) + std::log(1e6), 34, 0.5) &&
                      near((std::log2(1e6) + std::log(1e6)) / (std::log2(1e3) + std::log(1e3)), 2, 1e-9));
    double ten = 0, many = 0;
    for (int k = 0; k < 2000; ++k) ten += static_cast<double>(rumour(rng, 10).size() - 1) / 2000;
    for (int k = 0; k < 80; ++k) many += static_cast<double>(rumour(rng, 100000).size() - 1) / 80;
    checks.report("in the picture: 6 rounds for 10 servers, 29 for 100,000", near(ten, 6, 0.3) && near(many, 29.3, 0.5),
                  f("{:.1f} and {:.1f}", ten, many));
    checks.report("SWIM: n^(2 − 2λ) = 0.00006 for n = 128 and λ = 2, from the S-curve with β = 2",
                  near(std::pow(128, -2), 0.00006, 5e-6) &&
                      about(128 - logistic(128, 2, 2 * std::log(128)), std::pow(128, -2), 0.01) &&
                      about(128 * 128 * std::exp(-2 * 2 * std::log(128)), std::pow(128, -2), 1e-9));

    const RetryLoop loop;
    const std::vector<double> at = loop.balances(70);
    checks.report("70 new calls per second: balances at 70, 93 and 280",
                  at.size() == 3 && near(at[0], 70, 0.5) && near(at[1], 93, 0.5) && near(at[2], 280, 0.01));
    const auto after = [&](double calls) {
        for (int k = 0; k < 200; ++k) calls = loop.created(calls, 70);
        return calls;
    };
    checks.report("70 and 280 attract, 93 repels", near(after(92), at[0], 0.01) && near(after(94), 280, 0.01));
    checks.report("only the good one up to 25, both from 26 to 80, only the bad one from 81",
                  loop.balances(25).size() == 1 && loop.balances(25)[0] < 26 && loop.balances(26).size() == 3 &&
                      loop.balances(80).size() == 3 && loop.balances(81).size() == 1 && loop.balances(81)[0] > 320);
    RetryLoop careful = loop;
    careful.budget = 0.1;
    double most = 0;
    for (double calls = 0; calls <= 400; ++calls) most = std::max(most, careful.created(calls, 70));
    checks.report("with a budget of 10% never more than 77, and one balance",
                  near(most, 77, 1e-9) && careful.balances(70).size() == 1);
    double late = 0, free_at = 0, now = 0;
    for (int k = 0; k < 1000000; ++k) {
        now += rng.expovariate(90);
        free_at = std::max(free_at, now) + rng.expovariate(100);
        late += free_at - now > 0.2;
    }
    checks.report("90 calls per second: 13.5% of the answers take longer than 0.2 s",
                  near(loop.too_late(90), 0.135, 5e-4) && near(late / 1e6, 0.135, 0.015),
                  f("simulated {:.3f}", late / 1e6));
    const auto end = [](const std::vector<double>& calls) {
        return average(std::vector<double>(calls.end() - 20, calls.end()));
    };
    Random a(3), b(3), c(3);
    const double high = end(loop.simulate(a, 70, 60, 20, 1)), saved = end(careful.simulate(b, 70, 60, 20, 1)),
                 low = end(loop.simulate(c, 20, 60, 20, 1));
    checks.report("a pause of 1 s: 20 per second recovers, 70 does not, 70 with a budget does",
                  about(high, 280, 0.05) && saved < 80 && low < 25,
                  f("{:.0f}, {:.0f}, {:.0f} calls per second at the end", low, high, saved));
    int tipped = 0;
    for (std::uint64_t run = 0; run < 600; ++run) {
        Random chance(100 + run);
        const std::vector<double> calls = loop.simulate(chance, 70, 60, 1e9, 0);
        tipped += average(std::vector<double>(calls.end() - 5, calls.end())) > 100;
    }
    checks.report("without any pause, chance alone tips 30% of the servers with 70 calls per second within a minute",
                  near(tipped / 600.0, 0.30, 0.06), f("{:.0%}", tipped / 600.0));

    bool fill = true;
    for (const auto& [k, value] : {std::pair{1, 0.5}, {2, 0.586}, {10, 0.670}, {100, 0.691}}) {
        double top = 0, bottom = 0;
        for (int j = 0; j < k; ++j) {
            const double grown = std::pow(2, static_cast<double>(j) / k);
            top += grown / 2 / grown;
            bottom += 1 / grown;  // fill × how common, and how common
        }
        fill &= near(top / bottom, k * (1 - std::pow(2, -1.0 / k)), 1e-12) && near(top / bottom, value, 5e-4);
    }
    checks.report("k (1 − 2^(−1/k)) = 0.5, 0.586, 0.670, 0.691, in the end ln 2 = 0.693",
                  fill && near(1e6 * (1 - std::pow(2, -1e-6)), std::log(2), 1e-5) && near(std::log(2), 0.693, 5e-4));
    Pages pages(100);
    double average_fill = 0;
    for (int key = 0; key < 1600000; ++key) {
        pages.insert(rng.random());
        if (key >= 800000 && key % 1000 == 0) average_fill += pages.average_fill() / 800;
    }
    const std::vector<double> fills = pages.fills();
    const double young = share_of(fills, [](double p) { return p > 0.515 && p < 0.565; }),
                 old = share_of(fills, [](double p) { return p > 0.945 && p < 0.995; });
    checks.report("simulated pages: 69% full, and just over half full is more than 3 times as common as almost full",
                  near(average_fill, std::log(2), 0.006) && young / old > 3 && young / old < 4,
                  f("{:.1f}%, {:.1f} times", 100 * average_fill, young / old));
    checks.report("doubling every day: a billion times in a month", near(std::pow(2, 30) / 1e9, 1, 0.08));
    checks.report("your turn: safe up to 300; with half of 600 the storm still makes 900",
                  near(900 / 3.0, 300) && near(3 * 300, 900));
}

// ---------------------------------------------------------------- 8

void practice(Checks& checks) {
    checks.section("8. Practice and interview");
    Random rng(8);
    checks.report("1: 6 / 7 = 86%", near(ttl_hit_ratio(12, 0.5), 0.857, 5e-4));
    checks.report("2: 28.7 and 7.2 minutes",
                  near(86 / 3.0, 28.7, 0.05) && near(seen_from_inside({1, 2, 9}), 7.2, 0.05));
    checks.report("3: ln(20) / 2 = 1.5 days", near(std::log(20), 3.0, 5e-3) && near(std::log(20) / 2, 1.5, 5e-3) &&
                                                  near(std::exp(-2 * 1.498), 0.05, 1e-4));
    checks.report("4: 20 dead disks per year, one in 18 days, 19% quiet months",
                  near(365 / 20.0, 18, 0.3) && near(30 / 18.25, 1.64, 5e-3) && near(std::exp(-30 / 18.25), 0.19, 5e-3));
    checks.report("5: from 79 it is one of 6 steps to 74: 30 → 5 alerts", near(30 * reaches_top(1, 6), 5));
    checks.report("6: 25%, 20%, 25%, best at 20 minutes",
                  near(2 / 10.0 + 10 / 200.0, 0.25) && near(2 / 20.0 + 20 / 200.0, 0.2) &&
                      near(2 / 40.0 + 40 / 200.0, 0.25) && near(std::sqrt(2 * 2 * 100), 20));
    double rounds = 0;
    for (int run = 0; run < 5000; ++run) {
        std::vector<char> knows(64, 0);
        knows[0] = 1;
        for (int known = 1; known < 64; ++rounds) {
            const std::vector<char> callers = knows;
            for (int s = 0; s < 64; ++s)
                for (int call = 0; call < 2 && callers[static_cast<std::size_t>(s)]; ++call) {
                    const auto other = static_cast<std::size_t>((s + 1 + rng.below(63)) % 64);
                    known += !knows[other];
                    knows[other] = 1;
                }
        }
    }
    checks.report("7: two calls per round, 3.8 + 2.1 = 6 rounds (simulated 6.7); one call: 10",
                  near(std::log(64) / std::log(3), 3.8, 0.05) && near(std::log(64) / 2, 2.1, 0.05) &&
                      near(std::exp(-2), 0.135, 5e-4) && near(std::log2(64) + std::log(64), 10, 0.2) &&
                      near(rounds / 5000, 6.7, 0.1),
                  f("{:.2f}", rounds / 5000));
    checks.report("8: 240 is 2.4 times √10,000; that happens in 1.6% of all cases",
                  near(5120 - 4880, 240) && near(2 * normal_cdf(-2.4), 0.016, 5e-4));
    checks.report("9: busy 80%, r = 0.75, 1,000 / 7 = 143",
                  near(0.2 / 0.25, 0.8) && near(1.75 / 0.25, 7) && near(1000 / 7.0, 143, 0.5));
    std::vector<int> three;
    for (int k = 0; k < 3000; ++k) three.push_back(k % 3);
    checks.report("10: a loop over 3 keys with room for 2: LRU 0, at best 1/2",
                  lru_cache(three, 2).hits == 0 && near(best_hit_ratio(three, 2, 30), 0.5, 0.01));
    checks.report("11: 1,200 against 1,000, with the budget 480", near(3 * 400, 1200) && near(1.2 * 400, 480));
    checks.report("12: one query in 100 takes 60 s, the others 0.6 s: half of the running ones are long",
                  near(60 / (60 + 99 * 0.6), 0.5, 5e-3));
    checks.report("interview 3: a wait of 8 minutes needs an average square of 160, σ = 7.7",
                  near(2 * 10 * 8, 160) && near(std::sqrt(160 - 100), 7.7, 0.05));
    checks.report("interview 6: 380 service times of 100 ms are 38 s, more than half of a minute",
                  near(relaxation_time(0.9) * 0.1, 38, 0.1) && relaxation_time(0.9) * 0.1 > 30);
    checks.report("interview 9: 13 + 9 rounds for 10,000 nodes, 5.6 more for ten times as many",
                  near(std::log2(1e4), 13, 0.4) && near(std::log(1e4), 9, 0.3) && near(std::log2(10), 3.3, 0.05) &&
                      near(std::log(10), 2.3, 0.05) && near(std::log2(10) + std::log(10), 5.6, 0.05));
}

}  // namespace

int main() {
    Checks checks("Stochastic");
    poisson_process(checks);
    inspection(checks);
    cycles(checks);
    random_walks(checks);
    markov_chains(checks);
    steady_states(checks);
    feedback(checks);
    practice(checks);
    return checks.finish();
}
