/// Checks every formula and every number of randomness/README.md: by hand, by going through all possible
/// runs, or by simulation. If the text says it, this program computes it.
#include <cmath>
#include <numbers>
#include <set>

#include "common/check.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "common/text.hpp"
#include "randomness/events.hpp"
#include "randomness/samplers.hpp"

using namespace randomness;

namespace {

constexpr double PI = std::numbers::pi;

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool near(const std::vector<double>& a, const std::vector<double>& b, double tolerance = 1e-9) {
    bool ok = a.size() == b.size();
    for (std::size_t i = 0; ok && i < a.size(); ++i) ok = near(a[i], b[i], tolerance);
    return ok;
}

/// Chi-square p-value: how often luck alone gives counts that are at least this far from the shares.
double luck(const std::vector<double>& counts, const Weights& share) {
    const double n = total(counts);
    double x = 0;
    for (std::size_t i = 0; i < counts.size(); ++i)
        x += (counts[i] - n * share[i]) * (counts[i] - n * share[i]) / (n * share[i]);
    return chi2_sf(x, static_cast<double>(counts.size() - 1));
}
/// Draw many times with pick() and compare the counts with the shares.
template <class Pick>
double luck_of(int draws, const Weights& share, Pick pick) {
    std::vector<double> counts(share.size());
    for (int i = 0; i < draws; ++i) ++counts[pick()];
    return luck(counts, share);
}
constexpr double UNLIKELY = 1e-4;  // a correct sampler fails such a test once in 10,000 seeds, and the seeds are fixed

template <class Rule>
std::vector<i64> walk(Rule rule, i64 seed, int n) {
    std::vector<i64> out;
    for (int i = 0; i < n; ++i) out.push_back(seed = rule(seed));
    return out;
}

// ---------------------------------------------------------------- 1. seeds

/// Take back the last step of the Mersenne Twister, which mixes the bits of each number.
u32 unmix(u32 y) {
    y ^= y >> 18;
    y ^= y << 15 & 0xefc60000u;
    u32 x = y;
    for (int i = 0; i < 5; ++i) x = y ^ (x << 7 & 0x9d2c5680u);
    u32 z = x;
    for (int i = 0; i < 3; ++i) z = x ^ z >> 11;
    return z;
}
/// From 624 numbers in a row, calculate the ones that follow.
bool predicts_the_future(i64 seed) {
    Random victim(seed);
    for (int i = 0; i < 1000; ++i) victim.next_u32();
    std::vector<u32> x;
    while (x.size() < 624) x.push_back(unmix(victim.next_u32()));
    for (int i = 0; i < 2000; ++i) {
        const std::size_t k = x.size() - 624;
        const u32 y = (x[k] & 0x80000000u) | (x[k + 1] & 0x7fffffffu);
        x.push_back(x[k + 397] ^ y >> 1 ^ (y & 1 ? 0x9908b0dfu : 0u));
        if (x.back() != unmix(victim.next_u32())) return false;
    }
    return true;
}

void seeds(Checks& checks) {
    checks.section("1. Seeds");
    const auto rule = [](i64 x) { return (5 * x + 3) % 16; };
    checks.report(
        "seed 7 gives 6, 1, 8, 11, 10 and seed 2 gives 13, 4, 7, 6, 1",
        walk(rule, 7, 5) == std::vector<i64>{6, 1, 8, 11, 10} && walk(rule, 2, 5) == std::vector<i64>{13, 4, 7, 6, 1});
    const std::vector<i64> circle = walk(rule, 7, 16);
    checks.report("the rule visits all 16 numbers and comes back to the seed",
                  std::set<i64>(circle.begin(), circle.end()).size() == 16 && circle.back() == 7);
    bool alternate = true;
    for (std::size_t i = 0; i < 16; ++i) alternate &= circle[i] % 2 == static_cast<i64>(i % 2);
    checks.report("its numbers are even, odd, even, odd, ...", alternate);
    TinyRng tiny(7);
    checks.report("6 becomes 6/16 = 0.375, and the next one after 12 is 15 = 0.9375",
                  near(tiny.random(), 0.375) && rule(12) == 15 && near(15 / 16.0, 0.9375));
    const auto other = [](i64 x) { return (5 * x + 1) % 8; };
    checks.report("your turn: 0, 1, 6, 7 after seed 3 and 7, 4, 5, 2 after seed 6; it repeats after 8",
                  walk(other, 3, 4) == std::vector<i64>{0, 1, 6, 7} &&
                      walk(other, 6, 4) == std::vector<i64>{7, 4, 5, 2} && walk(other, 3, 8).back() == 3);

    const auto dice = [](i64 seed) {
        Random rng(seed);
        std::string s;
        for (int i = 0; i < 10; ++i) s += std::to_string(rng.randint(1, 6));
        return s;
    };
    checks.report("Random(42) throws 6 1 1 6 3 2 2 2 6 1, twice; Random(43) something else",
                  dice(42) == "6116322261" && dice(42) == dice(42) && dice(43) == "1362436614");
    checks.report("2^19937 − 1 has 6,002 digits", static_cast<int>(19937 * std::log10(2.0)) + 1 == 6002);
    checks.report("624 numbers of the Mersenne Twister give away the next 2,000", predicts_the_future(42));
    checks.report("a day has 86,400,000 milliseconds", 24 * 3600 * 1000 == 86400000);
    checks.report("two coins agree ten times in a row: 0.001", near(std::pow(0.5, 10), 0.001, 5e-5));
    int same = 0, different = 0;
    for (int i = 0; i < 1000; ++i) {
        same += near(Random(i).uniform(150, 300), Random(i).uniform(150, 300), 0);
        different += std::abs(Random(i).uniform(150, 300) - Random(i + 1).uniform(150, 300)) > 1e-9;
    }
    checks.report("equal seeds: equal election timeouts. Different seeds: different ones",
                  same == 1000 && different == 1000);
    const std::vector<double> rnn = {100, 24, 87};
    checks.report("100%, 24%, 87%: 70 ± 41", near(average(rnn), 70, 0.5) && near(std_dev(rnn, 1), 41, 0.5),
                  f("{:.1f} ± {:.1f}", average(rnn), std_dev(rnn, 1)));
    const std::vector<double> A = {0.71, 0.76, 0.69}, B = {0.74, 0.70, 0.75};
    checks.report("practice 7: 0.72 ± 0.036 against 0.73 ± 0.026", near(average(A), 0.72) && near(average(B), 0.73) &&
                                                                       near(std_dev(A, 1), 0.036, 5e-4) &&
                                                                       near(std_dev(B, 1), 0.026, 5e-4));
}

// ---------------------------------------------------------------- 2. any distribution from uniform numbers

/// The ziggurat: 256 flat layers of equal area cover half of the bell curve.
struct Ziggurat {
    double kept;   ///< share of the points that are kept: area under the curve / area of the layers
    double quick;  ///< share that needs no second look, because it lies left of the next layer's edge
};
Ziggurat ziggurat() {
    const auto height = [](double x) { return std::exp(-0.5 * x * x); };
    const double r = 3.6541528853610088, area = r * height(r) + std::sqrt(PI / 2) * std::erfc(r / std::sqrt(2.0));
    double x = r, y = height(r), quick = r * height(r) / area;  // the bottom layer: a rectangle and the tail
    for (int layer = 1; layer < 255; ++layer) {                 // going up, each layer is a little shorter
        y += area / x;
        const double shorter = std::sqrt(-2 * std::log(y));
        quick += shorter / x;
        x = shorter;
    }
    return {std::sqrt(PI / 2) / (256 * area), quick / 256};  // the top layer has no quick part
}
/// The same, measured: how often does Generator::standard_normal need only one 64-bit number?
double quick_normals(int draws) {
    Generator rng(1);
    int quick = 0;
    for (int i = 0; i < draws; ++i) {
        Generator one = rng;
        rng.standard_normal();
        one.next_u64();
        Generator a = rng, b = one;
        quick += a.next_u64() == b.next_u64();
    }
    return static_cast<double>(quick) / draws;
}

void uniform_to_anything(Checks& checks) {
    checks.section("2. Any distribution from uniform numbers");
    Random rng(1);
    const Weights page = {0.5, 0.3, 0.2};
    TinyRng tiny(7);
    std::string pages, numbers;
    for (int i = 0; i < 5; ++i) {
        const double u = tiny.random();
        numbers += f("{:g} ", u);
        pages += "ABC"[on_the_ruler(page, u)];
    }
    checks.report("0.375, 0.0625, 0.5, 0.6875, 0.625 choose A, A, B, B, B",
                  pages == "AABBB" && numbers == "0.375 0.0625 0.5 0.6875 0.625 ");
    checks.report("the ruler gives 50%, 30%, 20%",
                  luck_of(200000, page, [&] { return on_the_ruler(page, rng.random()); }) > UNLIKELY);
    checks.report("an item with the share 0 is never chosen, not even by u = 0",
                  on_the_ruler({0, 1, 0}, 0) == 1 && on_the_ruler({0, 1, 0}, 1 - 1e-16) == 1);
    checks.report("u = 0.1, 0.5, 0.9, 0.99 give 1.05, 6.9, 23 and 46 ms",
                  near(waiting_time(0.9, 10), 1.05, 5e-3) && near(waiting_time(0.5, 10), 6.9, 5e-2) &&
                      near(waiting_time(0.1, 10), 23, 5e-2) && near(waiting_time(0.01, 10), 46, 0.1));
    double sum = 0, late = 0, refresh_early = 0, refresh_late = 0, layer1 = 0, layer2 = 0;
    const int n = 400000;
    for (int i = 0; i < n; ++i) {
        const double u = 1 - rng.random(), t = waiting_time(u, 10), layer = std::floor(-std::log(u) / std::log(8.0));
        sum += t;
        late += t > 10;
        refresh_early += -0.2 * std::log(u) >= 1;
        refresh_late += -0.2 * std::log(u) >= 0.2;
        layer1 += layer >= 1;
        layer2 += layer >= 2;
    }
    checks.report("the waiting times have the mean 10 ms, and 37% are longer than the mean",
                  near(sum / n, 10, 0.08) && near(late / n, std::exp(-1), 4e-3),
                  f("{:.2f} ms, {:.1%}", sum / n, late / n));
    checks.report("early refresh: 0.7% one second before the end, 37% at 0.2 s",
                  near(std::exp(-5), 0.007, 5e-4) && near(std::exp(-1), 0.37, 5e-3) &&
                      near(refresh_early / n, std::exp(-5), 7e-4) && near(refresh_late / n, std::exp(-1), 4e-3));
    checks.report("search layers: 1/8 of the nodes reach layer 1, 1/64 layer 2",
                  near(layer1 / n, 1 / 8.0, 3e-3) && near(layer2 / n, 1 / 64.0, 1.2e-3));

    std::map<i64, int> kept;
    for (i64 x = 0; x < 8; ++x)
        if (x < 6) ++kept[x];
    checks.report("three bits: each of 0 to 5 comes from exactly one of 8 numbers, 1/8 out of 6/8 is 1/6",
                  kept.size() == 6 && near((1 / 8.0) / (6 / 8.0), 1 / 6.0) && near(8 / 6.0, 1.33, 5e-3));
    Random a(5), b(5);
    bool same = true;
    for (int i = 0; i < 1000; ++i) {
        std::uint64_t x;
        do x = b.getrandbits(3);
        while (x >= 6);
        same &= a.below(6) == static_cast<i64>(x);
    }
    checks.report("rng.below(6) does exactly this", same);
    checks.report("a die made in this way is fair", luck_of(200000, Weights(6, 1 / 6.0), [&] {
                                                        return static_cast<std::size_t>(redraw_until_small(6, 8, rng));
                                                    }) > UNLIKELY);

    const Weights third(3, 1 / 3.0);
    const KeepRule k = keep_rule(page, third);
    const Weights both = {k.keep[0] / 3, k.keep[1] / 3, k.keep[2] / 3};
    checks.report("the table: M = 1.5, keep 1, 0.6, 0.4; drawn and kept 0.333, 0.2, 0.133, together 1/M",
                  near(k.M, 1.5) && near(k.keep, {1, 0.6, 0.4}) && near(both, {1 / 3.0, 0.2, 2 / 15.0}) &&
                      near(total(both), 1 / k.M) && near(shares(both), page));
    bool exact = true;
    for (int r = 0; r < 1000; ++r) {  // any wanted chances from any other ones
        Weights p, q, joint;
        for (int i = 0; i < 6; ++i) {
            p.push_back(rng.random());
            q.push_back(0.05 + rng.random());
        }
        p = shares(p);
        q = shares(q);
        const KeepRule rule = keep_rule(p, q);
        for (std::size_t i = 0; i < 6; ++i) {
            joint.push_back(q[i] * rule.keep[i]);
            exact &= rule.keep[i] <= 1 + 1e-12;
        }
        exact &= near(shares(joint), p, 1e-12) && near(total(joint), 1 / rule.M, 1e-12);
    }
    checks.report("the same for 1,000 random pairs of p and q", exact);

    std::vector<double> x, y;
    double outside = 0, near_middle = 0;
    for (int i = 0; i < 200000; ++i) {
        const auto [s, t] = two_normals(1 - rng.random(), rng.random());
        x.push_back(s);
        y.push_back(t);
        outside += s * s + t * t > 4;
        near_middle += std::abs(s) < 1;
    }
    checks.report("Box-Muller: mean 0, standard deviation 1, independent, 68.3% within 1",
                  near(average(x), 0, 0.01) && near(std_dev(x), 1, 0.01) && near(correlation(x, y), 0, 0.01) &&
                      near(near_middle / 200000, 0.6827, 4e-3));
    checks.report("the share outside the distance r is e^(−r²/2)", near(outside / 200000, std::exp(-2), 4e-3),
                  f("r = 2: {:.4f} against {:.4f}", outside / 200000, std::exp(-2)));
    Random g(9), h(9);
    const double direction = h.random(), distance = 1 - h.random();
    checks.report("Random::gauss is Box-Muller", near(g.gauss(), two_normals(distance, direction).first, 1e-12));
    const Ziggurat z = ziggurat();
    checks.report("the ziggurat keeps 99.3% of the points, 98.5% after one comparison",
                  near(z.kept, 0.993, 5e-4) && near(z.quick, 0.985, 5e-4) && near(quick_normals(300000), z.quick, 1e-3),
                  f("{:.4f}, {:.4f}", z.kept, z.quick));
    checks.report("your turn: 7.56 is key 2, 10.3 is key 3, and u = 0.75 gives 27.7 s",
                  on_the_ruler({6, 3, 2}, 0.6875) == 1 && on_the_ruler({6, 3, 2}, 0.9375) == 2 &&
                      near(0.6875 * 11, 7.56, 5e-3) && near(0.9375 * 11, 10.3, 5e-2) &&
                      near(waiting_time(0.25, 20), 27.7, 5e-2));
    checks.report("practice 6: 1.28 draws, and three failures in a row with probability 0.010",
                  near(128 / 100.0, 1.28) && near(std::pow(28 / 128.0, 3), 0.010, 5e-4));
}

// ---------------------------------------------------------------- 3. shuffles and samples

void shuffles(Checks& checks) {
    checks.section("3. Shuffles and fair samples");
    Random rng(2);
    const auto fisher_yates = [](auto& r) { return shuffled("ABC", r); };
    const auto naive = [](auto& r) { return swapped_with_anyone("ABC", r); };
    const Chances good = every_path(fisher_yates), bad = every_path(naive);
    checks.report(
        "three names, swap with anyone: 27 runs end 4, 5, 5, 5, 4, 4 times",
        bad.paths == 27 &&
            bad.ways ==
                std::map<std::string, i64>{{"ABC", 4}, {"ACB", 5}, {"BAC", 5}, {"BCA", 5}, {"CAB", 4}, {"CBA", 4}} &&
            near(unfairness(bad), 1.25));
    checks.report("Fisher-Yates: 6 runs, one for every order",
                  good.paths == 6 && good.of.size() == 6 && near(unfairness(good), 1));
    bool fair = true, unfair = true, divides = false;
    for (const std::string items : {"ABCD", "ABCDE", "ABCDEF"}) {
        const Chances c = every_path([&](auto& r) { return shuffled(items, r); });
        double orders = 1;
        for (std::size_t i = 2; i <= items.size(); ++i) orders *= static_cast<double>(i);
        fair &= near(static_cast<double>(c.of.size()), orders) && near(static_cast<double>(c.paths), orders);
        unfair &= unfairness(every_path([&](auto& r) { return swapped_with_anyone(items, r); })) > 1.2;
    }
    checks.report("also for 4, 5 and 6 names, and swapping with anyone stays unfair", fair && unfair);
    for (i64 n = 3; n <= 15; ++n) {
        i64 power = 1, orders = 1;
        for (i64 i = 1; i <= n; ++i) {
            power *= n;
            orders *= i;
        }
        divides |= power % orders == 0;
    }
    checks.report("n! does not divide n^n for n = 3 to 15", !divides);
    bool same = true;
    for (int seed = 0; seed < 200; ++seed) {
        Random r1(seed), r2(seed);
        std::string s = "ABCDEFGHIJ";
        r1.shuffle(s);
        same &= s == shuffled("ABCDEFGHIJ", r2);
    }
    checks.report("Random::shuffle is this Fisher-Yates shuffle", same);
    const Chances pairs = every_path([](auto& r) {  // two places of five are filled, then stop
        std::string s = "12345";
        for (std::size_t i = 4; i > 2; --i)
            std::swap(s[i], s[static_cast<std::size_t>(r.below(static_cast<i64>(i) + 1))]);
        return std::vector<int>{s[3] - '0', s[4] - '0'};
    });
    checks.report("two places of the shuffle are a fair sample: all 10 pairs equally likely",
                  pairs.of.size() == 10 && near(unfairness(pairs), 1));

    const auto seat = [](const Chances& c, int item) {
        double p = 0;
        for (const auto& [group, chance] : c.of)
            for (const std::string& i : split(group)) p += i == std::to_string(item) ? chance : 0;
        return p;
    };
    bool table = true;
    for (int n = 3; n <= 5; ++n) {
        const Chances c = every_path([&](auto& r) { return reservoir(n, 2, r); });
        for (int i = 1; i <= n; ++i) table &= near(seat(c, i), 2.0 / n);
    }
    checks.report("the table of the reservoir: 2/3, 2/4, 2/5 for everybody", table && near(2 / 3.0 * 3 / 4, 2 / 4.0));
    const Chances five = every_path([](auto& r) { return reservoir(5, 2, r); });
    checks.report("5 requests, 2 seats: 60 runs, each of the 10 pairs from exactly 6",
                  five.paths == 60 && five.of.size() == 10 &&
                      std::all_of(five.ways.begin(), five.ways.end(), [](const auto& w) { return w.second == 6; }));
    bool all_groups = true;
    for (const auto& [n, k] : std::vector<std::pair<int, int>>{{6, 1}, {6, 3}, {7, 2}, {7, 5}, {8, 4}})
        all_groups &= near(unfairness(every_path([&, n = n, k = k](auto& r) { return reservoir(n, k, r); })), 1);
    checks.report("every group is equally likely for other sizes too", all_groups);
    bool step = true;  // one more request: groups without it and groups with it get the same chance
    for (int i = 4; i <= 8; ++i) {
        const Chances before = every_path([&](auto& r) { return reservoir(i - 1, 3, r); }),
                      after = every_path([&](auto& r) { return reservoir(i, 3, r); });
        const double g = before.of.at("1 2 3"), next = g * (i - 3) / i;
        for (const auto& [group, chance] : after.of) step &= near(chance, next, 1e-12);
    }
    checks.report("the step of the proof: g · (i − k) / i for groups with and without request i", step);
    const Chances coin = every_path([](auto& r) { return coin_reservoir(8, 2, r); });
    checks.report("a seat with probability 1/2 prefers the last request: 50% against 12% for the third",
                  near(seat(coin, 8), 0.5) && near(seat(coin, 3), 0.12, 5e-3));
    int first_stays = 0, tenth = 0;
    for (int i = 0; i < 100000; ++i) {
        const auto seats = reservoir(10, 3, rng);
        first_stays += std::count(seats.begin(), seats.end(), 1) > 0;
        tenth += std::count(seats.begin(), seats.end(), 10) > 0;
    }
    checks.report(
        "your turn and practice 2: 3 seats, 10 requests: 3/10 for the first and the last",
        near(first_stays / 1e5, 0.3, 6e-3) && near(tenth / 1e5, 0.3, 6e-3) && near(3 / 9.0 * 9 / 10, 3 / 10.0));

    const Weights w = {5, 3, 2}, u = {0.3, 0.9, 0.5};
    checks.report("the race: the clocks ring at 0.241, 0.035 and 0.347, so B wins",
                  near(ring_times(w, u), {0.241, 0.035, 0.347}, 5e-4) && first_to_ring(w, u) == 1);
    const auto three = [&] { return Weights{1 - rng.random(), 1 - rng.random(), 1 - rng.random()}; };
    checks.report("the winners of 200,000 races are 5 to 3 to 2",
                  luck_of(200000, {0.5, 0.3, 0.2}, [&] { return first_to_ring(w, three()); }) > UNLIKELY);
    bool same_race = true;
    for (int i = 0; i < 20000; ++i) {
        const Weights v = three();
        std::size_t largest = 0;
        for (std::size_t j = 1; j < 3; ++j)
            if (std::pow(v[j], 1 / w[j]) > std::pow(v[largest], 1 / w[largest])) largest = j;
        same_race &= largest == first_to_ring(w, v);
    }
    checks.report("the largest u^(1/w) is the same race", same_race);
    TorchRng torch(3);
    const std::vector<double> weights = {5, 3, 2};
    checks.report("TorchRng::multinomial is this race too",
                  luck_of(200000, {0.5, 0.3, 0.2}, [&] {
                      return static_cast<std::size_t>(torch.multinomial(std::span<const double>(weights)));
                  }) > UNLIKELY);

    std::vector<int> remainder(6);
    for (int x = 0; x < 8; ++x) ++remainder[static_cast<std::size_t>(x % 6)];
    checks.report("0 to 7 modulo 6: 0 and 1 come twice", remainder == std::vector<int>{2, 2, 1, 1, 1, 1});
    checks.report("65,536 = 6 · 10,000 + 5,536: groups of 7 and 6, 17% more",
                  65536 == 6 * 10000 + 5536 && near(7 / 6.0, 1.17, 5e-3));
    const u64 whole = ~0ULL / 10000;  // 2^64 − 1 and 2^64 have the same quotient here
    checks.report("2^64 / 10,000: 1,844,674,407,370,956 numbers or one less",
                  whole + 1 == 1844674407370956ULL && ~0ULL % 10000 != 9999);
    i64 decks = 1;
    for (i64 card = 2; card <= 13; ++card) decks *= card;
    checks.report("practice 3: 13! = 6,227,020,800 orders, but only 4,294,967,296 seeds of 32 bits",
                  decks == 6227020800 && (i64{1} << 32) == 4294967296 && decks - (i64{1} << 32) > 1900000000);
    std::map<std::string, std::size_t> order;
    for (const auto& [name, p] : good.of) order.emplace(name, order.size());
    const double sorted = luck_of(120000, Weights(6, 1 / 6.0), [&] {
        std::vector<std::pair<double, char>> v = {{rng.random(), 'A'}, {rng.random(), 'B'}, {rng.random(), 'C'}};
        std::sort(v.begin(), v.end());
        return order.at({v[0].second, v[1].second, v[2].second});
    });
    checks.report("practice 9: sorting by random numbers is fair", sorted > UNLIKELY);
}

// ---------------------------------------------------------------- 4. Monte Carlo

constexpr double SQUARE = 500, DRIVE = 40;
bool outside(double x, double y) { return x < 0 || x >= SQUARE || y < 0 || y >= SQUARE; }
bool leaves(Random& rng) {
    const double angle = rng.uniform(0, 2 * PI), x = rng.uniform(0, SQUARE) + DRIVE * std::cos(angle),
                 y = rng.uniform(0, SQUARE) + DRIVE * std::sin(angle);
    return outside(x, y);
}

void monte_carlo(Checks& checks) {
    checks.section("4. Monte Carlo");
    const std::vector<std::vector<int>> cars = {{67, 423, 274, 70, 383, 0},
                                                {127, 247, 161, 89, 260, 0},
                                                {325, 394, 33, 359, 416, 0},
                                                {14, 417, 155, -22, 434, 1},
                                                {381, 1, 160, 343, 15, 0}};
    bool table = true;
    for (const auto& c : cars) {
        const double x = c[0] + DRIVE * std::cos(c[2] * PI / 180), y = c[1] + DRIVE * std::sin(c[2] * PI / 180);
        table &= std::lround(x) == c[3] && std::lround(y) == c[4] && outside(x, y) == (c[5] == 1);
    }
    checks.report("the table of five cars: one of them is in a new square", table);
    const double first = 4 * DRIVE / (PI * SQUARE), twice = DRIVE * DRIVE / (PI * SQUARE * SQUARE), p = first - twice;
    checks.report("the formula: 0.10186 − 0.00204 = 0.09982",
                  near(first, 0.10186, 5e-6) && near(twice, 0.00204, 5e-6) && near(p, 0.09982, 5e-6));
    double cosine = 0, sides = 0, both = 0;
    const int steps = 100000;
    for (int i = 0; i < steps; ++i) {
        const double a = 2 * PI * (i + 0.5) / steps;
        cosine += std::abs(std::cos(a)) / steps;
        sides += DRIVE * std::abs(std::cos(a)) / SQUARE / steps;
        both += DRIVE * std::abs(std::cos(a)) / SQUARE * DRIVE * std::abs(std::sin(a)) / SQUARE / steps;
    }
    checks.report("the average of |cos| is 2/π = 0.637: 5.1% for the sides, 0.2% for both kinds of lines",
                  near(cosine, 2 / PI, 1e-6) && near(cosine, 0.637, 5e-4) && near(sides, 0.051, 5e-4) &&
                      near(both, 0.002, 5e-5) && near(2 * sides - both, p, 1e-6));
    checks.report("the average of |cos · sin| is 1/π", near(both * SQUARE * SQUARE / (DRIVE * DRIVE), 1 / PI, 1e-6));

    Random rng(1);
    const std::vector<std::pair<int, double>> said = {
        {100, 0.11}, {1000, 0.095}, {10000, 0.104}, {100000, 0.0988}, {1000000, 0.0995}};
    const std::vector<double> error = {3, 0.9, 0.3, 0.09, 0.03};
    int hits = 0, n = 0;
    bool numbers = true, errors = true;
    std::string seen;
    for (std::size_t i = 0; i < said.size(); ++i) {
        for (; n < said[i].first; ++n) hits += leaves(rng);
        const double share = static_cast<double>(hits) / n;
        numbers &= near(share, said[i].second, said[i].first < 100000 ? 5.1e-4 : 5.1e-5);
        errors &= near(100 * std::sqrt(share * (1 - share) / n), error[i], 0.13 * error[i]) &&
                  std::abs(share - p) < 3 * std::sqrt(p * (1 - p) / n);
        seen += f("{:.2%} ", share);
    }
    checks.report("100 to 1,000,000 cars: 11%, 9.5%, 10.4%, 9.88%, 9.95%", numbers, strip(seen));
    checks.report("their typical errors: 3, 0.9, 0.3, 0.09 and 0.03 points",
                  errors && near(std::sqrt(0.095 * 0.905 / 1000), 0.009, 5e-4));
    double fives = 0;
    for (int g = 0; g < 100000; ++g) {
        int in_five = 0;
        for (int i = 0; i < 5; ++i) in_five += leaves(rng);
        fives += in_five / 5.0 / 100000;
    }
    checks.report("groups of five cars are right on average", near(fives, p, 2e-3), f("{:.4f}", fives));
    int straight = 0;
    for (int i = 0; i < 200000; ++i) {
        const double x = rng.uniform(0, SQUARE);
        straight += x + DRIVE >= SQUARE;
    }
    checks.report("streets parallel to the squares: 8%",
                  near(DRIVE / SQUARE, 0.08) && near(straight / 2e5, 0.08, 3e-3));
    checks.report("your turn: 20% ± 0.8 points, and 0 of 2,500 with a rate of 0.12% in 5% of all tests",
                  near(std::sqrt(0.2 * 0.8 / 2500), 0.008) && near(std::pow(1 - 3 / 2500.0, 2500), 0.05, 5e-3));
    checks.report("practice 5: typical error 0.17 points, the gap is 1.2 of them",
                  near(std::sqrt(0.03 * 0.97 / 10000), 0.0017, 5e-5) && near(0.002 / 0.0017, 1.2, 0.05));
    checks.report("10,000 runs: at most 0.5 points", near(std::sqrt(0.25 / 10000), 0.005));
}

// ---------------------------------------------------------------- 5. events in time

/// The same queue without an event list: a request starts when it is there and the one before it is done.
std::vector<double> waits_by_recursion(const std::vector<Request>& r) {
    std::vector<double> wait;
    double done = 0;
    for (const Request& q : r) {
        const double start = std::max(q.arrive, done);
        wait.push_back(start - q.arrive);
        done = start + q.service;
    }
    return wait;
}

void events(Checks& checks) {
    checks.section("5. Events in time");
    const ServerRun run = one_server({{0, 4}, {2, 3}, {3, 1}, {10, 2}}, true);
    std::string story, inside;
    double by_event = 0;
    for (const Moment& m : run.log) {
        story += f("{:g}:{}{} ", m.time, m.request, m.arrival ? "+" : "-");
        inside += std::to_string(m.inside);
        by_event += m.inside / 8.0;
    }
    checks.report("eight events at 0, 2, 3, 4, 7, 8, 10 and 12 s",
                  story == "0:1+ 2:2+ 3:3+ 4:1- 7:2- 8:3- 10:4+ 12:4- " && run.events == 8);
    checks.report("the waits are 0, 2, 4, 0: 1.5 s on average",
                  near(run.wait, {0, 2, 4, 0}) && near(average(run.wait), 1.5));
    checks.report("inside after the events 1, 2, 3, 2, 1, 0, 1, 0: 1.25; over time 16/12 = 1.33",
                  inside == "12321010" && near(by_event, 1.25) && near(run.area, 16) && near(run.end, 12));
    checks.report("Little's law: 4/12 requests per second, 4 s inside each",
                  near((4 + 5 + 5 + 2) / 4.0, 4) && near(4 / 12.0 * 4, 16 / 12.0));
    const ServerRun mine = one_server({{0, 3}, {1, 2}, {4, 1}}, true);
    std::string times;
    for (const Moment& m : mine.log) times += f("{:g} ", m.time);
    checks.report("your turn: events at 0, 1, 3, 4, 5, 6 and waits 0, 2, 1",
                  times == "0 1 3 4 5 6 " && near(mine.wait, {0, 2, 1}) && near(average(mine.wait), 1));
    checks.report("one hour at 50 per second: 360,000 events, 3,600,000 steps",
                  2 * 50 * 3600 == 360000 && 3600 * 1000 == 3600000);
    checks.report("practice 10: 10/6 = 1.67 inside", near((1 * 1 + 2 * 4 + 1 * 1) / 6.0, 1.67, 5e-3));
    checks.report("a heap with a million events has about 20 levels", near(std::log2(1e6), 20, 0.1));

    const std::vector<std::pair<int, double>> said = {{1000, 3.45}, {10000, 3.68}, {100000, 3.91}, {1000000, 3.97}};
    bool numbers = true, recursion = true;
    for (const auto& [n, wait] : said) {
        Random rng(1);
        const std::vector<Request> traffic = random_traffic(n, 0.8, rng);
        const ServerRun r = one_server(traffic);
        numbers &= near(average(r.wait), wait, 5.1e-3) && r.events == 2 * n;
        recursion &= near(r.wait, waits_by_recursion(traffic), 1e-6);
    }
    checks.report("80% busy: 3.45, 3.68, 3.91 and 3.97 ms on the way to 4", numbers);
    checks.report("the event queue agrees with the direct recursion, request by request", recursion);
    std::vector<double> means;
    double spread = 0;
    for (int seed = 0; seed < 200; ++seed) {
        Random rng(seed);
        const std::vector<double> wait = waits_by_recursion(random_traffic(100000, 0.8, rng));
        means.push_back(average(wait));
        spread += std_dev(wait) / 200;
    }
    const double real = std_dev(means, 1), naive = spread / std::sqrt(1e5);
    checks.report("one wait: standard deviation 4.9 ms, √(ρ(2 − ρ)) / (1 − ρ)",
                  near(spread, 4.9, 0.05) && near(std::sqrt(0.8 * 1.2) / 0.2, 4.9, 5e-3));
    checks.report("200 seeds: the average spreads by 0.145 ms, not by 0.0155",
                  near(real, 0.145, 5e-3) && near(naive, 0.0155, 1e-4) && near(4.9 / std::sqrt(1e5), 0.0155, 5e-5) &&
                      near(real / naive, 9, 0.6),
                  f("{:.3f} and {:.4f}", real, naive));
    // Theory for this queue: n · Var(average wait) → ρ(2 + 5ρ − 4ρ² + ρ³) / (1 − ρ)⁴ (Daley, 1968).
    const double rho = 0.8, limit = rho * (2 + 5 * rho - 4 * rho * rho + rho * rho * rho) / std::pow(1 - rho, 4);
    checks.report("100,000 requests are worth about 1,200 independent ones",
                  near(1e5 * 4.9 * 4.9 / limit, 1200, 30) && near(std::sqrt(limit / 1e5), real, 0.012),
                  f("theory: spread {:.3f}", std::sqrt(limit / 1e5)));
    EventQueue q;
    std::string order;
    for (const char c : std::string("first in the list")) q.at(1, [&order, c] { order += c; });
    q.run();
    checks.report("events at the same time run in the order in which they were added", order == "first in the list");
}

// ---------------------------------------------------------------- 6. sampling from a model

void next_word(Checks& checks) {
    checks.section("6. Sampling from a model");
    Random rng(3);
    const Weights p = {0.50, 0.25, 0.17, 0.05, 0.03};
    checks.report("a 3% word in 100 words: 95%; practice 4: 0.64",
                  near(1 - std::pow(0.97, 100), 0.95, 5e-3) && near(1 - std::pow(0.98, 50), 0.64, 5e-3));
    checks.report("temperature 0.5: 0.725, 0.181, 0.084, 0.007, 0.003, and the squares add up to 0.345",
                  near(with_temperature(p, 0.5), {0.725, 0.181, 0.084, 0.007, 0.003}, 5e-4) &&
                      near(0.25 + 0.0625 + 0.0289 + 0.0025 + 0.0009, 0.345, 5e-4));
    bool softmax = true;
    for (const double T : {0.3, 0.5, 1.0, 2.0}) {
        ArrD z({5});
        for (i64 i = 0; i < 5; ++i) z[i] = std::log(p[static_cast<std::size_t>(i)]) / T + 7;
        softmax &= near(lab::softmax(z).vec(), with_temperature(p, T), 1e-12);
    }
    checks.report("powers of the probabilities are the softmax of the scores divided by T", softmax);
    checks.report("top-k with 2: 0.667, 0.333",
                  near(top_k(p, 2), {2 / 3.0, 1 / 3.0, 0, 0, 0}) && near(0.5 / 0.75, 0.667, 5e-4));
    checks.report("top-p with 0.9 keeps three words: 0.543, 0.272, 0.185",
                  top_p_count(p, 0.9) == 3 && near(top_p(p, 0.9), {0.543, 0.272, 0.185, 0, 0}, 5e-4));
    checks.report("a sure model keeps 1 word, a hundred names at 1% keep 90",
                  top_p_count({0.96, 0.02, 0.01, 0.01}, 0.9) == 1 && top_p_count(Weights(100, 0.01), 0.9) == 90);
    checks.report("\"draw again until a kept word comes\" gives the same chances",
                  luck_of(200000, {0.5 / 0.92, 0.25 / 0.92, 0.17 / 0.92}, [&] {
                      std::size_t w;
                      do w = on_the_ruler(p, rng.random());
                      while (w >= 3);
                      return w;
                  }) > UNLIKELY);
    checks.report("your turn: 0.444, 0.333, 0.222; practice 4: 95% is reached before the last 2%",
                  near(top_p({0.4, 0.3, 0.2, 0.06, 0.04}, 0.8), {0.444, 0.333, 0.222, 0, 0}, 5e-4) &&
                      top_p({0.6, 0.38, 0.02}, 0.95)[2] == 0);

    const Weights page = {0.5, 0.3, 0.2}, u = {0.3, 0.9, 0.5}, score = {std::log(0.5), std::log(0.3), std::log(0.2)};
    const Weights noisy = noisy_scores(score, u), noise = noisy_scores({0, 0, 0}, u);
    checks.report("the Gumbel table: scores, noise and sums; B wins with 1.05",
                  near(score, {-0.69, -1.20, -1.61}, 6e-3) && near(noise, {-0.19, 2.25, 0.37}, 5e-3) &&
                      near(noisy, {-0.88, 1.05, -1.24}, 5e-3) && gumbel_max(score, u) == 1);
    bool same = true;
    std::vector<double> z(8), up(8);
    for (int r = 0; r < 20000; ++r) {
        Weights v, w;
        for (std::size_t i = 0; i < 8; ++i) {
            z[i] = rng.uniform(-3, 3);
            up[i] = z[i] + 100;
            v.push_back(1 - rng.random());
            w.push_back(std::exp(z[i]));
        }
        same &= gumbel_max(z, v) == first_to_ring(w, v) && gumbel_max(up, v) == gumbel_max(z, v);
    }
    checks.report("20,000 random cases: largest noisy score = first clock, also with 100 added to all scores", same);
    checks.report("raw scores plus noise give the softmax probabilities",
                  luck_of(200000, page, [&] {
                      return gumbel_max({score[0] + 5, score[1] + 5, score[2] + 5},
                                        {1 - rng.random(), 1 - rng.random(), 1 - rng.random()});
                  }) > UNLIKELY);

    const Weights q = {0.3, 0.6, 0.1};
    const Speculation s = speculation(page, q);
    checks.report("the draft: accept 1, 0.5, 1; accepted 0.7; the missing part goes 2/3 to A and 1/3 to C",
                  near(s.accept, {1, 0.5, 1}) && near(s.accepted, 0.7) && near(s.rest, {2 / 3.0, 0, 1 / 3.0}));
    const auto result = [](const Weights& target, const Weights& draft) {  // the exact chance of every word
        const Speculation t = speculation(target, draft);
        Weights out;
        for (std::size_t i = 0; i < target.size(); ++i)
            out.push_back(draft[i] * t.accept[i] + (1 - t.accepted) * t.rest[i]);
        return out;
    };
    bool exact = near(result(page, q), page);
    for (int r = 0; r < 5000; ++r) {
        Weights a, b;
        for (int i = 0; i < 7; ++i) {
            a.push_back(rng.below(3) ? rng.random() : 0);
            b.push_back(rng.below(3) ? rng.random() : 0);
        }
        a[0] += 0.01;
        b[6] += 0.01;  // not all zero
        a = shares(a);
        b = shares(b);
        exact &= near(result(a, b), a, 1e-12);
    }
    checks.report("accept or replace gives exactly p, for 5,000 random pairs of p and q", exact);
    checks.report("the same by drawing", luck_of(200000, page, [&] {
                                             const std::size_t x = on_the_ruler(q, rng.random());
                                             return rng.random() < s.accept[x] ? x : on_the_ruler(s.rest, rng.random());
                                         }) > UNLIKELY);
    checks.report("the tempting rule is wrong: B comes with 0.18 instead of 0.3",
                  near(0.6 * 0.3, 0.18) && luck_of(200000, page, [&] {
                                               const std::size_t x = on_the_ruler(q, rng.random());
                                               return page[x] >= q[x] ? x : on_the_ruler(page, rng.random());
                                           }) < 1e-9);
    checks.report("your turn: accepted 0.7; practice 11: accepted 0.5, then always the third word",
                  near(speculation({0.4, 0.3, 0.2, 0.06, 0.04}, {0.6, 0.1, 0.3, 0, 0}).accepted, 0.7) &&
                      near(speculation({0.2, 0.3, 0.5}, {0.5, 0.5, 0}).accepted, 0.5) &&
                      near(speculation({0.2, 0.3, 0.5}, {0.5, 0.5, 0}).rest, {0, 0, 1}));
}

// ---------------------------------------------------------------- 7. jitter

void jitter(Checks& checks) {
    checks.section("7. Jitter");
    Crowd six;
    six.clients = 6;
    six.per_tick = 1;
    Random rng(3);
    const CrowdRun fixed = crowd(six, Rule::Fixed, rng);
    checks.report("six clients that wait 1 s: 21 tries, 5 seconds", fixed.tries == 21 && near(fixed.in_at.back(), 5));
    Random again(3);
    const CrowdRun full = crowd(six, Rule::Full, again, true);
    std::vector<double> waits;
    for (const Try& t : full.log)
        if (t.time == 0 && t.wait > 0) waits.push_back(t.wait);
    std::sort(waits.begin(), waits.end());
    checks.report("random waits of 0.24, 0.37, 0.54, 0.60, 0.63 s: 12 tries, all back after 0.76 s",
                  near(waits, {0.24, 0.37, 0.54, 0.60, 0.63}, 5.1e-3) && full.tries == 12 &&
                      near(full.in_at.back(), 0.76, 5.1e-3));
    double tries = 0, all_back = 0;
    for (int seed = 0; seed < 20000; ++seed) {
        Random r(seed);
        const CrowdRun run = crowd(six, Rule::Full, r);
        tries += static_cast<double>(run.tries) / 20000;
        all_back += run.in_at.back() / 20000;
    }
    checks.report("on average 12.5 tries and 1.7 s", near(tries, 12.5, 0.05) && near(all_back, 1.7, 0.05),
                  f("{:.2f} tries, {:.2f} s", tries, all_back));

    struct Row {
        Rule rule;
        i64 tries;
        double half, all;  // seconds
    };
    bool table = true;
    std::string seen;
    for (const Row& row : {Row{Rule::Fixed, 50500, 49, 99},
                           {Rule::Doubling, 50500, 44 * 60, 94 * 60},
                           {Rule::Percent, 5382, 29.7, 67.6},
                           {Rule::Equal, 4337, 8.9, 28.5},
                           {Rule::Full, 4252, 4.9, 29.7}}) {
        Random r(1);
        const CrowdRun run = crowd({}, row.rule, r);
        const double tolerance = row.rule == Rule::Doubling ? 30 : 0.051;
        table &= run.tries == row.tries && near(run.when(0.5), row.half, tolerance) &&
                 near(run.in_at.back(), row.all, tolerance);
        seen += f("{:,} ", run.tries);
    }
    checks.report("the table of 1,000 clients and five rules", table, strip(seen));
    const auto close = [](double a, double b) { return std::abs(a - b) <= 0.06 * b; };
    bool same_table = true;
    double soonest = 1e9, latest = 0;
    for (int seed = 2; seed < 42; ++seed) {
        for (const Row& row :
             {Row{Rule::Percent, 5382, 29.7, 67.6}, {Rule::Equal, 4337, 8.9, 28.5}, {Rule::Full, 4252, 4.9, 0}}) {
            Random r(seed);
            const CrowdRun run = crowd({}, row.rule, r);
            same_table &=
                close(static_cast<double>(run.tries), static_cast<double>(row.tries)) && close(run.when(0.5), row.half);
            if (row.rule == Rule::Full) {
                soonest = std::min(soonest, run.in_at.back());
                latest = std::max(latest, run.in_at.back());
            } else
                same_table &= close(run.in_at.back(), row.all);
        }
    }
    checks.report("40 other seeds: the same within 6%, but the last client with full jitter is back after 21 to 57 s",
                  same_table && near(soonest, 21, 0.5) && near(latest, 57, 0.5),
                  f("{:.1f} to {:.1f} s", soonest, latest));
    bool formula = true;
    for (const auto& [n, c] : std::vector<std::pair<int, int>>{{1000, 10}, {600, 20}, {100, 5}, {90, 1}}) {
        Crowd crowd_of;
        crowd_of.clients = n;
        crowd_of.per_tick = c;
        Random r(1);
        formula &= near(static_cast<double>(crowd(crowd_of, Rule::Doubling, r).tries), n * n / (2.0 * c) + n / 2.0);
    }
    checks.report("without jitter: N²/(2c) + N/2 tries, for four crowds", formula && 1000 * 1000 / 20 + 500 == 50500);
    Crowd big;
    big.clients = 10000;
    Random r(1);
    const double each = static_cast<double>(crowd(big, Rule::Full, r).tries) / big.clients;
    checks.report("ten times the crowd: 7.4 tries each with full jitter, 500 without",
                  near(each, 7.4, 0.05) && near((10000.0 * 10000 / 20 + 5000) / 10000, 500.5), f("{:.2f}", each));
    double mean_full = 0, mean_equal = 0;
    for (int i = 0; i < 100000; ++i) {
        mean_full += wait_after(4, Rule::Full, {}, rng) / 1e5;
        mean_equal += wait_after(4, Rule::Equal, {}, rng) / 1e5;
    }
    checks.report("after the fourth failure D is 8 s: full jitter waits 4 s on average, equal jitter 6 s",
                  near(mean_full, 4, 0.03) && near(mean_equal, 6, 0.02));
    Crowd patient;
    patient.cap = 1e9;
    Random p(1);
    const CrowdRun years = crowd(patient, Rule::Doubling, p);
    checks.report("without a cap the last wave comes after years, and the simulation doesn't care",
                  years.tries == 50500 && years.in_at.back() > 1e9 && years.per_tick.size() <= 1000);
    checks.report("the wait never exceeds the cap",
                  wait_after(50, Rule::Doubling, {}, rng) == 60 && wait_after(5000, Rule::Doubling, {}, rng) == 60);
    checks.report("your turn: a window of 50 s, wide enough after 7 failures, 32 s on average",
                  250000 / 5000 == 50 && std::pow(2, 5) < 50 && std::pow(2, 6) >= 50 && near(64 / 2.0, 32));
    checks.report("practice 8: 120 s for 600 jobs, and ±5 s means 60 jobs per second",
                  600 / 5 == 120 && 600 / 10 == 60);
}

}  // namespace

int main() {
    Checks checks("Randomness");
    seeds(checks);
    uniform_to_anything(checks);
    shuffles(checks);
    monte_carlo(checks);
    events(checks);
    next_word(checks);
    jitter(checks);
    return checks.finish();
}
