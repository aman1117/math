/// Checks every formula and every number of probability/README.md: by hand, by listing all cases, or
/// by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <bit>
#include <cmath>

#include "common/check.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "probability/chance.hpp"

using namespace lab;
using namespace probability;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

/// Share of the trials in which `happens(rng)` is true. The seed is fixed, so the result is, too.
template <class F>
double share_of(int trials, F happens) {
    Generator rng(7);
    int n = 0;
    for (int i = 0; i < trials; ++i) n += happens(rng) ? 1 : 0;
    return static_cast<double>(n) / trials;
}

/// Throw n balls into m bins; returns how many balls each bin holds.
std::vector<int> throw_balls(Generator& rng, int n, int m) {
    std::vector<int> bins(static_cast<std::size_t>(m));
    for (int i = 0; i < n; ++i) ++bins[static_cast<std::size_t>(rng.integers(m))];
    return bins;
}
int empties(const std::vector<int>& bins) { return static_cast<int>(std::count(bins.begin(), bins.end(), 0)); }
int fullest(const std::vector<int>& bins) { return *std::max_element(bins.begin(), bins.end()); }

void counting(Checks& c) {
    c.section("1. Counting equally likely outcomes");
    int stay = 0;
    std::vector<int> cell(20);
    for (int h = 0; h < 20; ++h) {
        stay += h % 4 == h % 5;
        ++cell[static_cast<std::size_t>(h % 4 * 5 + h % 5)];
    }
    c.report("4 → 5 servers: 4 of 20 hash values stay, 20%", stay == 4 && near(stay / 20.0, 0.2));
    c.report("each of the 20 pairs (before, after) turns up exactly once",
             std::count(cell.begin(), cell.end(), 1) == 20);
    bool general = true;
    for (int n = 1; n <= 40; ++n) {
        int same = 0;
        for (int h = 0; h < n * (n + 1); ++h) same += h % n == h % (n + 1);
        general &= same == n;
    }
    c.report("N → N + 1 servers: N of N(N + 1) stay, for N = 1 … 40", general);
    c.report("10 → 11 servers: 9% stay, 91% move", near(10.0 / 110, 0.09, 1e-3) && near(1 - 10.0 / 110, 0.91, 1e-3));
    const double measured = share_of(400000, [](Generator& g) {
        const auto h = g.next_u64();
        return h % 4 == h % 5;
    });
    c.report("400,000 random hashes agree", near(measured, 0.2, 0.002), f("{:.4f}", measured));
    const double cross = share_of(400000, [](Generator& g) { return g.uniform(0, 500) + 40 > 500; });
    c.report("steps of 40 m in cells of 500 m: 8% cross the border", near(40.0 / 500, 0.08) && near(cross, 0.08, 0.002),
             f("{:.4f}", cross));
    int one_head = 0;
    for (const int a : {0, 1})
        for (const int b : {0, 1}) one_head += a + b == 1;
    c.report("two coins: exactly one head in 2 of 4 cases", one_head == 2);
}

void not_or_and(Checks& c) {
    c.section("2. Not, or, and");
    // The 100 hours of the figure: payment is down in hours 20-24, stock in hours 23-30.
    int only_a = 0, only_b = 0, both = 0, none = 0;
    for (int h = 0; h < 100; ++h) {
        const bool a = h >= 20 && h < 25, b = h >= 23 && h < 31;
        if (a && b)
            ++both;
        else if (a)
            ++only_a;
        else if (b)
            ++only_b;
        else
            ++none;
    }
    c.report("the groups are 3, 6, 2 and 89 hours; the checkout is broken for 11",
             only_a == 3 && only_b == 6 && both == 2 && none == 89 && only_a + only_b + both == 5 + 8 - 2);
    c.report("0.05 + 0.08 − 0.02 = 0.11 ≤ 0.13", near(0.05 + 0.08 - 0.02, 0.11) && 0.11 <= 0.05 + 0.08);
    Generator rng(3);
    bool rules = true;
    for (int run = 0; run < 2000; ++run) {  // any three events on 64 equally likely outcomes, as bit patterns
        const u64 A = rng.next_u64() & rng.next_u64(), B = rng.next_u64(),
                  C = run % 2 ? A | rng.next_u64() : rng.next_u64();
        const auto P = [](u64 event) { return std::popcount(event) / 64.0; };
        rules &= near(P(~A), 1 - P(A)) && near(P(A | B), P(A) + P(B) - P(A & B)) && P(A | B) <= P(A) + P(B) + 1e-12 &&
                 P(A & B) <= std::min(P(A), P(B)) + 1e-12 && P(A | B | C) <= P(A) + P(B) + P(C) + 1e-12;
    }
    c.report("complement, addition rule, union bound: 2,000 random triples of events", rules);
    int crossing = 0;
    for (int client = 0; client < 3; ++client)
        for (int leader = 0; leader < 3; ++leader) crossing += client != leader;
    c.report("two random zones of three are different with 1 − 1/3 = 2/3",
             near(crossing / 9.0, 1 - 1 / 3.0) && near(crossing / 9.0, 2 / 3.0));
    c.report("20 tests at 5%: the bound is 1. At 0.25% each: 5%", near(20 * 0.05, 1) && near(20 * 0.0025, 0.05));
    c.report("keep 0.5 and 0.3 of four tokens: 0.625 and 0.375",
             near(0.5 / 0.8, 0.625) && near(0.3 / 0.8, 0.375) && near(0.5 / 0.3, 0.625 / 0.375));
    c.report("0.1%, 0.05% and 0.2% down: between 99.65% and 99.8% up",
             near(100 - (0.1 + 0.05 + 0.2), 99.65) && near(100 - 0.2, 99.8));
}

void one_or_more(Checks& c) {
    c.section("3. At least one");
    c.report("1,000 → 900 → 810 → 729 pages, 271 with a slow answer",
             near(1000 * std::pow(0.9, 3), 729) && near(1000 * at_least_one(3, 0.1), 271));
    double by_cases = 0;  // the same number from all 8 combinations of slow and fast
    for (int s = 1; s < 8; ++s)
        by_cases +=
            std::pow(0.1, (s & 1) + (s >> 1 & 1) + (s >> 2)) * std::pow(0.9, 3 - (s & 1) - (s >> 1 & 1) - (s >> 2));
    c.report("adding all cases with one, two or three slow servers gives the same", near(by_cases, 0.271));
    c.report("100 servers at 1%: 63.4%",
             near(at_least_one(100, 0.01), 0.634, 5e-4) && near(std::pow(0.99, 100), 0.366, 5e-4));
    const double sim = share_of(40000, [](Generator& g) {
        for (int i = 0; i < 100; ++i)
            if (g.random() < 0.01) return true;
        return false;
    });
    c.report("40,000 simulated pages agree", near(sim, 0.634, 0.01), f("{:.3f}", sim));
    c.report("50 writes at 0.0001: 0.004988, shortcut 0.005", near(at_least_one(50, 1e-4), 0.004988, 5e-7));
    bool sandwich = true, pairs = true;
    for (const double p : {1e-6, 1e-4, 0.001, 0.01, 0.1, 0.5})
        for (const double n : {1.0, 2.0, 3.0, 10.0, 50.0, 100.0, 1000.0})
            sandwich &= at_least_one(n, p) <= n * p + 1e-15 && at_least_one(n, p) >= n * p - n * p * n * p / 2 - 1e-15;
    for (int k = 0; k <= 50; ++k) pairs &= k - k * (k - 1) / 2 <= (k > 0 ? 1 : 0);
    c.report("np − (np)²/2 ≤ exact value ≤ np, for 42 pairs (n, p)", sandwich);
    c.report("k − k(k − 1)/2 is never more than 1, and 0 for k = 0", pairs);
    c.report("np = 0.1: between 9.5% and 10%", near(0.1 - 0.1 * 0.1 / 2, 0.095));
    c.report("400 jobs per second on 10,000 machines: 0.04 per second, a chance of about 4%",
             near(400 / 10000.0, 0.04) && near(at_least_one(400, 1e-4), 0.04, 1e-3));
    const std::vector<std::pair<double, double>> table = {{0.01, 1}, {0.1, 9.5}, {0.5, 39}, {1, 63},
                                                          {2, 86},   {3, 95},    {5, 99.3}};
    bool rows = true;
    for (const auto& [x, percent] : table)
        rows &= near(100 * (1 - std::exp(-x)), percent, x == 0.1 || x == 5 ? 0.05 : 0.5) &&
                near(at_least_one(x * 1000, 0.001), 1 - std::exp(-x), 2e-4);
    c.report("the table for np = 0.01 … 5", rows);
    c.report("one in a hundred: 63% within 100 tries, 95% within 300",
             near(at_least_one(100, 0.01), 0.63, 5e-3) && near(at_least_one(300, 0.01), 0.95, 5e-3));
    c.report("50 hits, 1% stored: 0.395",
             near(at_least_one(50, 0.01), 0.395, 5e-4) && near(std::pow(0.99, 50), 0.605, 5e-4));
}

void independence(Checks& c) {
    c.section("4. Independence and when it fails");
    c.report("10 of 100 hours each: 1 hour together if independent", near(100 * 0.1 * 0.1, 1));
    const double q = 9000.0 / 999000;
    c.report("three copies at 1%: 1 minute in a million, 32 seconds a year",
             near(1e6 * all_down(3, 0.01), 1) && near(all_down(3, 0.01) * 365 * 86400, 32, 0.5));
    c.report("a million minutes are almost two years", near(1e6 / 525600, 1.9, 0.01));
    c.report("both rows: every copy is down for 10,000 of the million minutes",
             near(1e6 * all_down(1, q, 0.001), 10000, 1e-6) && near(1e6 * all_down(1, 0.01), 10000, 1e-6));
    c.report("1,000 shared minutes: 1,000.7 with all down, 8.8 hours a year",
             near(1e6 * all_down(3, q, 0.001), 1000.7, 0.05) && near(all_down(3, q, 0.001) * 8760, 8.8, 0.05) &&
                 near(999000 * std::pow(0.009, 3), 0.7, 0.05));
    c.report("1,000 times worse; a fourth copy: 0.007 instead of 0.7",
             near(all_down(3, q, 0.001) / all_down(3, 0.01), 1000, 1) && near(999000 * std::pow(q, 4), 0.007, 5e-4));
    Generator rng(1);
    i64 apart = 0, shared = 0;
    const i64 minutes = 20000000;
    for (i64 t = 0; t < minutes; ++t) {
        apart += rng.random() < 0.01 && rng.random() < 0.01;
        shared += rng.random() < 0.001 || (rng.random() < q && rng.random() < q && rng.random() < q);
    }
    c.report("simulated: two independent copies are down together 0.01% of the time",
             near(static_cast<double>(apart) / static_cast<double>(minutes), 1e-4, 8e-6),
             f("{:.2e}", static_cast<double>(apart) / static_cast<double>(minutes)));
    c.report("simulated: three copies with a common cause are down 0.1% of the time",
             near(static_cast<double>(shared) / static_cast<double>(minutes), 1.0007e-3, 3e-5),
             f("{:.2e}", static_cast<double>(shared) / static_cast<double>(minutes)));
    c.report("10 of 1,000 hours each: 0.1 hours predicted, 5 is 50 times more",
             near(1000 * 0.01 * 0.01, 0.1) && near(5 / 0.1, 50));
    c.report("five services at 0.1%: at most 0.5% together, 0.1% if they coincide",
             near(5 * 0.1, 0.5) && at_least_one(5, 0.001) < 0.005);
    c.report("0.775^10 = 8%", near(std::pow(0.775, 10), 0.08, 0.005));
    const auto die = [](unsigned faces) {
        return std::popcount(faces) / 6.0;
    };  // an event is a set of faces, one bit each
    const unsigned shows_1 = 1u << 1, shows_2 = 1u << 2;
    c.report("disjoint events are not independent: a die shows 1 and 2 with 0, not with 1/36",
             near(die(shows_1 & shows_2), 0) && near(die(shows_1) * die(shows_2), 1 / 36.0));
    c.report("three checks: 1 of 1,000 passes; with 2% stolen tokens 21; a fourth check 20.1",
             near(1000 * all_down(3, 0.1), 1) && near(1000 * all_down(3, 0.1, 0.02), 21, 0.05) &&
                 near(1000 * all_down(4, 0.1, 0.02), 20.1, 0.01) && near(1000 * all_down(4, 0.1), 0.1));
}

void conditional(Checks& c) {
    c.section("5. Conditional probability");
    c.report("400 of the 500 reads that missed the small cache: 80%", near(0.4 / 0.5, 0.8) && 500 + 400 + 100 == 1000);
    c.report("chain rule 0.4, total probability 0.9", near(0.5 * 0.8, 0.4) && near(0.5 * 1 + 0.5 * 0.8, 0.9));
    // Two dice: check the three rules by listing all 36 outcomes. A = "the first is even", B = "the sum is at least 9".
    int A = 0, B = 0, AB = 0, B_odd = 0;
    for (int x = 1; x <= 6; ++x)
        for (int y = 1; y <= 6; ++y) {
            A += x % 2 == 0;
            B += x + y >= 9;
            AB += x % 2 == 0 && x + y >= 9;
            B_odd += x % 2 == 1 && x + y >= 9;
        }
    const double b_given_a = static_cast<double>(AB) / A, b_given_odd = static_cast<double>(B_odd) / (36 - A);
    c.report(
        "two dice, all 36 cases: P(A) P(B|A) = P(A and B), and the cases add up to P(B)",
        near(A / 36.0 * b_given_a, AB / 36.0) && near(A / 36.0 * b_given_a + (1 - A / 36.0) * b_given_odd, B / 36.0),
        f("P(B|A) = {:.3f}, P(B) = {:.3f}", b_given_a, B / 36.0));
    c.report("the cat sat: 0.05 · 0.01 · 0.2 = 0.0001", near(0.05 * 0.01 * 0.2, 0.0001));
    const double x_fails = 20.0 / 100, x_among_errors = 20.0 / 200, lift = x_among_errors / (100.0 / 60000);
    c.report(
        "customer X: 20% fail, 10% of the errors, 0.17% of the traffic, lift 60",
        near(x_fails, 0.2) && near(x_among_errors, 0.1) && near(100 * 100.0 / 60000, 0.17, 0.005) && near(lift, 60));
    c.report("the lift is the same from both sides", near(lift, x_fails / (200.0 / 60000)));
    c.report("town and postcode: 100 rows expected, 10,000 found",
             near(1e6 * 0.01 * 0.01, 100) && near(1e6 * 0.01 * 1, 10000));
}

void bayes_rule(Checks& c) {
    c.section("6. Bayes' rule with counts");
    const double real = 100000 * 0.001 * 0.9, wrong = 99900 * 0.01;
    c.report("100,000 minutes: 90 real alerts, 999 false ones, 8.3%",
             near(real, 90) && near(wrong, 999) && near(real / (real + wrong), 0.083, 5e-4) &&
                 near(bayes(0.001, 0.9, 0.01), real / (real + wrong)));
    c.report("about ten weeks; eleven of twelve alerts are false",
             near(100000 / 1440.0 / 7, 10, 0.1) && near(wrong / (real + wrong), 11.0 / 12, 0.001));
    c.report("0.0009 / 0.01089", near(0.001 * 0.9, 0.0009) && near(0.001 * 0.9 + 0.999 * 0.01, 0.01089));
    Generator rng(5);
    int alerts = 0, hits = 0;
    for (int i = 0; i < 4000000; ++i) {
        const bool broken = rng.random() < 0.001;
        if (rng.random() < (broken ? 0.9 : 0.01)) {
            ++alerts;
            hits += broken;
        }
    }
    c.report("4 million simulated minutes agree", near(static_cast<double>(hits) / alerts, 0.0826, 0.004),
             f("{} of {:,} = {:.4f}", hits, alerts, static_cast<double>(hits) / alerts));
    bool odds = true;
    for (const double b : {0.001, 0.02, 0.3, 0.9})
        for (const double h : {0.5, 0.95})
            for (const double w : {0.001, 0.2}) {
                const double after = b / (1 - b) * h / w;
                odds &= near(after / (1 + after), bayes(b, h, w));
            }
    c.report("odds times likelihood ratio gives the same as the formula", odds);
    c.report("two independent signals: 8,100 : 999, about 8 : 1, 89%",
             near(90.0 * 90, 8100) && near(8100 / 999.0, 8, 0.2) && near(8100 / 9099.0, 0.89, 5e-3) &&
                 near(bayes(0.001, 0.81, 0.0001), 8100 / 9099.0));
    c.report("the same alert at a base rate of 10%: 91%", near(bayes(0.1, 0.9, 0.01), 0.91, 5e-3));
    c.report("the figure: 8%, 47% and 90% for 1%, 0.1% and 0.01% false alarms",
             near(bayes(0.001, 0.9, 0.01), 0.08, 5e-3) && near(bayes(0.001, 0.9, 0.001), 0.47, 5e-3) &&
                 near(bayes(0.001, 0.9, 0.0001), 0.90, 5e-3));
    c.report("the alert decides rightly in 99% of all minutes, a silent one in 99.9%",
             near((90 + 98901) / 100000.0, 0.99, 5e-4) && near(99900 / 100000.0, 0.999));
    const double learned = 100.0 / 1090, o = learned / (1 - learned) / 10, r = 0.1;
    c.report(
        "thinned training set: 9.2% learned, odds / 10 gives 1% back",
        near(learned, 0.092, 5e-4) && near(o / (1 + o), 0.01) && near(learned / (learned + (1 - learned) / r), 0.01));
    c.report("posts: 95 of 1,094 flagged ones are bad, 9%", near(95.0 / (95 + 999), 0.087, 5e-4) &&
                                                                near(bayes(0.001, 0.95, 0.01), 95.0 / 1094) &&
                                                                near(0.95 / 0.01, 95));
}

void birthdays(Checks& c) {
    c.section("7. The birthday problem");
    int shared = 0;
    for (int w = 0; w < 7 * 7 * 7 * 7; ++w) {
        const std::vector<int> day = {w % 7, w / 7 % 7, w / 49 % 7, w / 343};
        bool same = false;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < i; ++j) same |= day[static_cast<std::size_t>(i)] == day[static_cast<std::size_t>(j)];
        shared += same;
    }
    c.report("4 people, 7 weekdays, all 2,401 cases: 65%", near(shared / 2401.0, 1 - 120.0 / 343) &&
                                                               near(shared / 2401.0, 0.65, 5e-3) &&
                                                               near(120.0 / 343, 0.35, 5e-4));
    c.report("23 people, 365 days: 50.7%",
             near(1 - all_different(23, 365), 0.507, 5e-4) && 1 - all_different(22, 365) < 0.5);
    const double sim = share_of(100000, [](Generator& g) { return fullest(throw_balls(g, 23, 365)) > 1; });
    c.report("100,000 simulated rooms agree", near(sim, 0.507, 0.005), f("{:.4f}", sim));
    const double x = 23 * 22 / 2 / 365.0;
    c.report("253 pairs, x = 0.693, limits 50.0% and 69.3%",
             23 * 22 / 2 == 253 && near(x, 0.693, 5e-4) && near(1 - std::exp(-x), 0.500, 5e-4));
    bool limits = true;
    for (const double N : {7.0, 100.0, 365.0, 1e4, 1e6})
        for (int n = 2; n <= 60 && n <= N; ++n) {
            const double p = 1 - all_different(n, N), pairs = n * (n - 1) / 2.0 / N;
            limits &= p <= pairs + 1e-12 && p >= 1 - std::exp(-pairs) - 1e-12;
        }
    c.report("1 − e^(−x) ≤ chance of a collision ≤ x, for all n up to 60 and five sizes", limits);
    bool below = true;
    for (double t = -5; t <= 5; t += 0.01) below &= 1 - t <= std::exp(-t) + 1e-15;
    c.report("1 − t ≤ e^(−t)", below);
    c.report("for a small t they are almost equal: 0.99 and 0.99005", near(std::exp(-0.01), 0.99005, 1e-6));
    const auto gap = [](double N) {
        const double n = std::sqrt(2 * N * std::log(2.0));
        return 1 - all_different(static_cast<int>(n), N) / std::exp(-std::floor(n) * (std::floor(n) - 1) / 2 / N);
    };
    c.report("at the 50% point the lower limit is almost exact: 1.5% for 23 people, less for larger N",
             near(all_different(23, 365), 0.493, 5e-4) &&
                 near(1 - all_different(23, 365) / std::exp(-x), 0.015, 5e-4) && gap(365) > gap(1e4) &&
                 gap(1e4) > gap(1e6) && gap(1e6) < 1e-3);
    const auto half = [](double bits) { return std::sqrt(2 * std::pow(2.0, bits) * std::log(2.0)); };
    const auto rare = [](double bits) { return std::sqrt(2 * std::pow(2.0, bits) * 1e-6); };
    c.report("50% at 1.18 √N: 5 billion ids of 64 bits, one in 3.6 billion of all",
             near(std::sqrt(2 * std::log(2.0)), 1.18, 5e-3) && near(half(64) / 1e9, 5.06, 0.01) &&
                 near(std::pow(2.0, 64) / half(64) / 1e9, 3.65, 0.01) &&
                 near(collision(half(64), std::pow(2.0, 64)), 0.5, 1e-6));
    c.report("the table: 50% points", near(half(32), 77000, 500) && near(half(64), 5.1e9, 5e7) &&
                                          near(half(122), 2.7e18, 5e16) && near(half(256), 4.0e38, 5e36));
    c.report("the table: one in a million", near(rare(32), 93, 0.5) && near(rare(64), 6.1e6, 5e4) &&
                                                near(rare(122), 3.3e15, 5e13) && near(rare(256), 4.8e35, 5e33) &&
                                                near(collision(rare(64), std::pow(2.0, 64)), 1e-6, 1e-9));
    c.report("my birthday: 5.9% with 22 other people", near(at_least_one(22, 1 / 365.0), 0.059, 5e-4));
    c.report("another key shares the slot of this one: about 1 − e^(−n/N)",
             near(at_least_one(999, 1 / 1000.0), 1 - std::exp(-1.0), 5e-4) &&
                 near(at_least_one(22, 1 / 365.0), 1 - std::exp(-23 / 365.0), 3e-3));
    Generator rng(9);
    bool uneven = true;
    for (int run = 0; run < 500; ++run) {
        const std::vector<double> p = rng.dirichlet(std::vector<double>(8, 0.7));
        double equal = 0;
        for (const double v : p) equal += v * v;
        uneven &= equal >= 1.0 / 8 - 1e-12;
    }
    c.report("two draws are equal with probability Σp² ≥ 1/N (500 random distributions)", uneven);
    const double moved = share_of(200000, [](Generator& g) { return (g.random() < 0.5) != (g.random() < 0.5); });
    c.report("two yes/no draws differ with 2p(1 − p) = 50%",
             near(2 * 0.5 * 0.5, 0.5) && near(moved, 0.5, 0.005) && near(1 - (0.3 * 0.3 + 0.7 * 0.7), 2 * 0.3 * 0.7));
    const auto codes = [](int length) { return 1e14 / 2 / std::pow(62.0, length); };
    c.report("62^7 = 3.5 · 10^12, 14 equal pairs among 10 million codes",
             near(std::pow(62.0, 7) / 1e12, 3.5, 0.05) && near(codes(7), 14, 0.5));
    c.report("8, 9, 10 characters: 0.23, 0.0037, 0.00006", near(codes(8), 0.23, 5e-3) && near(codes(9), 0.0037, 5e-5) &&
                                                               near(codes(10), 0.00006, 5e-6) && codes(9) > 0.001 &&
                                                               codes(10) < 0.001);
}

void bins(Checks& c) {
    c.section("8. Balls into bins");
    std::vector<int> ways(4);
    double used = 0;
    for (int w = 0; w < 27; ++w) {
        std::vector<int> page(3);
        ++page[static_cast<std::size_t>(w % 3)];
        ++page[static_cast<std::size_t>(w / 3 % 3)];
        ++page[static_cast<std::size_t>(w / 9)];
        const int k = 3 - empties(page);
        ++ways[static_cast<std::size_t>(k)];
        used += k / 27.0;
    }
    c.report("3 rows on 3 pages: 6, 18 and 3 of 27 ways, 2.11 pages on average",
             ways == std::vector<int>({0, 3, 18, 6}) && near(used, 57 / 27.0) && near(used, 2.11, 5e-3));
    c.report("the short form needs many bins: 1.1 for 3 pages, not 0.89",
             near(3 * std::exp(-1.0), 1.1, 5e-3) && near(1000 * std::exp(-1.0), 368, 0.5));
    c.report("the formula gives 8/9 empty pages; 22% are perfectly even",
             near(empty_bins(3, 3), 8 / 9.0) && near(3 - used, empty_bins(3, 3)) && near(6 / 27.0, 0.22, 5e-3));
    c.report("1,000 rows on 1,000 pages: 368 untouched, 632 read",
             near(empty_bins(1000, 1000), 368, 0.5) && near(1000 - empty_bins(1000, 1000), 632, 0.5));
    Generator rng(11);
    double empty = 0, most16 = 0, many16 = 0, waits = 0;
    int five_six = 0, eight = 0, never = 0;
    const int runs = 4000;
    for (int r = 0; r < runs; ++r) {
        const std::vector<int> b = throw_balls(rng, 1000, 1000);
        empty += empties(b);
        five_six += fullest(b) == 5 || fullest(b) == 6;
        eight += fullest(b) >= 8;
        never += fullest(b) >= 20;
        most16 += fullest(throw_balls(rng, 1000, 16));
        std::vector<int> hit(100);
        for (int missing = 100; missing > 0; ++waits)
            missing -= hit[static_cast<std::size_t>(rng.integers(100))]++ == 0;
    }
    for (int r = 0; r < 200; ++r) many16 += fullest(throw_balls(rng, 100000, 16));
    c.report("simulated: 368 empty pages", near(empty / runs, 368, 1), f("{:.1f}", empty / runs));
    const std::vector<std::pair<double, double>> table = {{0.5, 61}, {1, 37}, {2, 14}, {3, 5}, {5, 0.7}};
    bool rows = true;
    for (const auto& [load, percent] : table)
        rows &= near(100 * empty_bins(load * 10000, 10000) / 10000, percent, load == 5 ? 0.05 : 0.5) &&
                near(empty_bins(load * 10000, 10000) / 10000, std::exp(-load), 1e-3);
    c.report("the table of empty bins", rows);
    c.report("the fullest of 1,000 bins holds 5 or 6 balls in 90% of the throws",
             near(five_six / static_cast<double>(runs), 0.9, 0.02), f("{:.3f}", five_six / static_cast<double>(runs)));
    c.report("8 or more balls: at most 1000/8! = 2.5%",
             near(1000 / 40320.0, 0.025, 5e-4) && eight / static_cast<double>(runs) < 0.025 && never == 0,
             f("{:.4f}", eight / static_cast<double>(runs)));
    bool groups = true;
    for (int k = 1; k <= 20; ++k)
        groups &= choose(1000, k) <= std::pow(1000.0, k) / std::exp(log_factorial(k)) * (1 + 1e-9);
    c.report("there are at most n^k / k! groups of k balls", groups);
    c.report("1,000 writes on 16 partitions: 62.5 ± 8, the fullest about 77 (23% more)",
             near(1000 / 16.0, 62.5) && near(std::sqrt(62.5), 8, 0.2) && near(most16 / runs, 77, 0.6) &&
                 near(most16 / runs / 62.5, 1.23, 0.01),
             f("{:.1f}", most16 / runs));
    c.report("100,000 writes: only 2% more", near(many16 / 200 / 6250, 1.02, 0.005), f("{:.0f}", many16 / 200));
    c.report("until every bin is hit: 5.5 rows for 3 pages, 519 requests for 100 servers",
             near(balls_until_full(3), 5.5) && near(1 + 1.5 + 3, 5.5) && near(balls_until_full(100), 519, 0.5));
    c.report("simulated: 519 requests", near(waits / runs, 519, 6), f("{:.0f}", waits / runs));
    double touched = 0;
    for (int r = 0; r < 200000; ++r) {
        const double from = rng.uniform(0, 5);  // bins of width 5, a range of length 32
        touched += std::floor((from + 32) / 5) + 1;
    }
    c.report("a random range of length 32 touches 32/5 + 1 = 7.4 bins of width 5",
             near(touched / 200000, 32 / 5.0 + 1, 0.01), f("{:.3f}", touched / 200000));
    c.report("the shortcut m (ln m + 0.58)", near(100 * (std::log(100.0) + 0.58), 519, 1));
    c.report("3,000 differences in 1,024 groups: 55 clean, 969 sent, 2.9 per group",
             near(empty_bins(3000, 1024), 55, 0.5) && near(1024 - empty_bins(3000, 1024), 969, 0.5) &&
                 near(3000 / 1024.0, 2.9, 0.05) && near(empty_bins(3000, 1024) / 1024, 0.05, 5e-3));
}

void practice(Checks& c) {
    c.section("9. Mixed practice and interview check");
    c.report("1: 0.98^20 = 0.668, so 0.332",
             near(std::pow(0.98, 20), 0.668, 5e-4) && near(at_least_one(20, 0.02), 0.332, 5e-4));
    c.report("2: 240 of 1,237 flagged payments are fraud, 19%",
             near(300 * 0.8, 240) && near(99700 * 0.01, 997) && near(240 / 1237.0, 0.194, 5e-4));
    c.report("3: 0.0025% predicted, 40 times more counted, 20% given a failure",
             near(0.005 * 0.005, 0.000025) && near(0.001 / 0.000025, 40) && near(0.1 / 0.5, 0.2));
    c.report("4: half of the queries are slow at 69 shards",
             near(std::log(0.5) / std::log(0.99), 69, 0.05) && near(-std::log(0.5), 0.69, 5e-3));
    double solved = 0;  // half of the tasks succeed with 2%, the other half with 58%: 30% on average
    for (const double skill : {0.02, 0.58}) solved += at_least_one(20, skill) / 2;
    c.report("5: 1 − 0.7^20 = 0.999, but only 67% if the tasks differ (2% and 58%, average 30%)",
             near(at_least_one(20, 0.3), 0.999, 5e-4) && near((0.02 + 0.58) / 2, 0.3) && near(solved, 0.67, 5e-3));
    c.report("6: 0.444, 0.333, 0.222",
             near(0.4 / 0.9, 0.444, 5e-4) && near(0.3 / 0.9, 0.333, 5e-4) && near(0.2 / 0.9, 0.222, 5e-4));
    int same = 0, some = 0, pairs = 0;
    for (int a = 0; a < 8; ++a)
        for (int b = a + 1; b < 8; ++b) {
            ++pairs;
            same += a == 0 && b == 1;
            some += a <= 1;
        }  // his workers are 0 and 1
    c.report("7: 28 pairs, 1/28 = 3.6% lose both, 13/28 = 46% at least one",
             pairs == 28 && same == 1 && some == 13 && near(100 / 28.0, 3.6, 0.05) && near(1300 / 28.0, 46, 0.5) &&
                 choose(100, 5) > 75e6);
    c.report("8: 2.7 pairs of URLs with the same 64-bit fingerprint", near(1e20 / 2 / std::pow(2.0, 64), 2.7, 0.05));
    c.report("9: 2.5% stored, 60% of them with an error",
             near(0.015 + 0.985 * 0.01, 0.02485) && near(0.015 / 0.02485, 0.60, 5e-3));
    c.report("10: 44.3 of 200 gateways",
             near(empty_bins(50, 200), 155.7, 0.05) && near(200 - empty_bins(50, 200), 44.3, 0.05));
    const double close =
        share_of(400000, [](Generator& g) { return std::abs(g.uniform(150, 300) - g.uniform(150, 300)) < 15; });
    c.report("11: two random times are less than 15 ms apart with 19%",
             near(1 - 135.0 * 135 / (150.0 * 150), 0.19) && near(close, 0.19, 0.003), f("{:.4f}", close));
    const double pair = all_down(2, 0.0009 / 0.9999, 0.0001);
    c.report("interview 4: a tenth shared makes 99.99%, 100 times more downtime",
             near(all_down(1, 0.0009 / 0.9999, 0.0001), 0.001) && near(pair, 1e-4, 2e-6) && near(pair / 1e-6, 100, 2));
    c.report("interview 6: a few million ids are below one in a million, a billion 2.7%",
             collision(4e6, std::pow(2.0, 64)) < 1e-6 && near(collision(1e9, std::pow(2.0, 64)), 0.027, 5e-4) &&
                 near(collision(5e9, std::pow(2.0, 64)), 0.5, 0.01));
    Generator rng(13);
    int eight_nine = 0;
    double ones = 0;
    for (int r = 0; r < 20; ++r) {
        const std::vector<int> b = throw_balls(rng, 1000000, 1000000);
        eight_nine += fullest(b) == 8 || fullest(b) == 9;
        ones += static_cast<double>(std::count(b.begin(), b.end(), 1)) / 20e6;
    }
    c.report("interview 7: a million keys in a million buckets: 37% empty, 37% with one key, fullest 8 or 9",
             near(empty_bins(1e6, 1e6) / 1e6, 0.37, 5e-3) && near(ones, 0.37, 5e-3) && eight_nine >= 15,
             f("8 or 9 in {} of 20 throws", eight_nine));
}

}  // namespace

int main() {
    Checks checks("Probability");
    counting(checks);
    not_or_and(checks);
    one_or_more(checks);
    independence(checks);
    conditional(checks);
    bayes_rule(checks);
    birthdays(checks);
    bins(checks);
    practice(checks);
    return checks.finish();
}
