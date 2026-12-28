/// Checks every formula and every number of reliability/README.md: by hand, by listing all cases, or
/// by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <array>
#include <cmath>

#include "common/check.hpp"
#include "common/linalg.hpp"
#include "reliability/models.hpp"

using namespace lab;
using namespace reliability;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// Equal up to a relative error.
bool close(double a, double b, double share = 1e-9) { return std::abs(a - b) <= share * std::abs(b); }

/// P(at least k parts are up), by listing all 2^n states of n parts.
double list_states(const std::vector<double>& up, int k) {
    const auto n = static_cast<unsigned>(up.size());
    double sum = 0;
    for (unsigned state = 0; state < 1U << n; ++state) {
        double p = 1;
        int working = 0;
        for (unsigned i = 0; i < n; ++i) {
            const bool on = state >> i & 1U;
            p *= on ? up[i] : 1 - up[i];
            working += on;
        }
        if (working >= k) sum += p;
    }
    return sum;
}

/// Calls that reach the bottom when nobody answers and every layer tries k times.
int calls_at_the_bottom(int layers, int k) {
    if (layers == 0) return 1;
    int calls = 0;
    for (int attempt = 0; attempt < k; ++attempt) calls += calls_at_the_bottom(layers - 1, k);
    return calls;
}

/// Minutes until the average error rate of the last `window` minutes reaches `limit`, when the rate
/// jumps from 0 to e; -1 if it never does. In steps of a tenth of a second.
double alarm_after(double e, double window, double limit) {
    const double step = 1.0 / 600;
    for (double t = step; t <= 2 * window; t += step)
        if (e * std::min(t, window) / window >= limit - 1e-12) return t;
    return -1;
}

/// The mean time to data loss from the equations of the ladder, solved by plain elimination.
double by_elimination(const Group& g) {
    const i64 m = g.f + 1;
    ArrD A({m, m}), b({m});
    for (int i = 0; i < m; ++i) {
        const double die = (g.n - i) * g.fail, back = i * g.repair;
        A(i, i) = die + back;
        b[i] = 1;
        if (i + 1 < m) A(i, i + 1) = -die;
        if (i > 0) A(i, i - 1) = -back;
    }
    return solve(A, b)[0];
}

/// Average life of a simulated group.
double simulated_life(const Group& g, double common, int lives, int seed) {
    Random rng(seed);
    double sum = 0;
    for (int i = 0; i < lives; ++i) sum += life(rng, g, common).back().time;
    return sum / lives;
}

}  // namespace

int main() {
    Checks checks("Reliability");
    Generator rng(0);

    checks.section("1. Availability and nines");
    checks.report("the log: 708 h up, 12 h down, 98.3%",
                  near(300 + 150 + 258, 708) && near(2 + 6 + 4, 12) && near(708 / 720.0, 0.983, 5e-4));
    checks.report("MTTF 236 h, MTTR 4 h, and 236 / 240 is the same share",
                  near(708 / 3.0, 236) && near(12 / 3.0, 4) && near(236 / 240.0, 708 / 720.0));
    const std::vector<double> nines = {0.99, 0.999, 0.9995, 0.9999, 0.99999},
                              year = {3.65 * 1440, 8.76 * 60, 4.38 * 60, 52.6, 5.3},
                              month = {7.2 * 60, 43.2, 21.6, 4.3, 26 / 60.0};
    bool table = true;
    for (std::size_t i = 0; i < nines.size(); ++i)
        table &=
            close((1 - nines[i]) * MINUTES_PER_YEAR, year[i], 0.01) && close((1 - nines[i]) * 43200, month[i], 0.01);
    checks.report("the table of nines, per year and per 30 days", table && near(MINUTES_PER_YEAR, 525600));
    checks.report("365.25 days instead of 365: 0.07% more; 250 of 2.5 million requests",
                  near(365.25 / 365 - 1, 0.0007, 5e-5) && near(0.0001 * 2.5e6, 250));
    checks.report("incidents of 25 minutes: two fit into four nines, none into five",
                  52.6 / 25 > 2 && 52.6 / 25 < 3 && 5.3 < 25);
    double up = 0, down = 0;
    for (int i = 0; i < 200000; ++i) {
        up += 236 * rng.lognormal(-0.5, 1);
        down += rng.uniform(0, 8);
    }  // two irregular shapes with the means 236 and 4
    checks.report("200,000 irregular cycles: the same share", near(up / (up + down), 236 / 240.0, 5e-4),
                  f("{:.4f}", up / (up + down)));
    const auto share = [](double mttf, double mttr) { return mttf / (mttf + mttr); };
    checks.report("half the repair time = twice the time between failures",
                  near(share(236, 2), share(472, 4)) && near(share(236, 4), 1 / (1 + 4 / 236.0)));
    checks.report("MTTF 1,000,000 h: 114 years, 0.88% per year, one of 1,000 disks in six weeks",
                  near(1e6 / 8760, 114, 0.5) && near(8760 / 1e6, 0.0088, 5e-5) && near(1000 / 24.0 / 7, 6, 0.1));
    checks.report("Llama 3: 2.8 h between interruptions, 94%, 5 years per GPU",
                  near(54 * 24 / 466.0, 2.8, 0.05) && near(466 * 10 / 60.0, 77.7, 0.05) &&
                      near(1 - 77.7 / 1296, 0.94, 5e-4) && near(1296 * 16000 / 466.0 / 8760, 5, 0.1));

    checks.section("2. Series and parallel");
    checks.report("two servers at 90%: 81 h, 9 h, 9 h, 1 h",
                  near(series({0.9, 0.9}), 0.81) && near(parallel({0.9, 0.9}), 0.99) && near(0.9 * 0.1, 0.09));
    checks.report("limiter and API: 99.8%, 17.5 h instead of 8.8 h", near(series({0.999, 0.999}), 0.998, 2e-6) &&
                                                                         near((1 - 0.998001) * 8760, 17.5, 0.05) &&
                                                                         near(0.001 * 8760, 8.8, 0.05));
    checks.report(
        "two limiters: down 0.000001, chain at 99.9%",
        near(1 - parallel({0.999, 0.999}), 1e-6) && near(series({parallel({0.999, 0.999}), 0.999}), 0.999, 2e-6));
    bool listed = true;
    for (int n = 1; n <= 7; ++n)
        for (int run = 0; run < 20; ++run) {
            std::vector<double> a(static_cast<std::size_t>(n));
            for (double& x : a) x = rng.random();
            listed &= near(series(a), list_states(a, n), 1e-12) && near(parallel(a), list_states(a, 1), 1e-12);
            for (int k = 1; k <= n; ++k)
                listed &= near(at_least(k, n, a[0]),
                               list_states(std::vector<double>(static_cast<std::size_t>(n), a[0]), k), 1e-12);
        }
    checks.report("all three formulas = listing every up/down state (up to 7 parts)", listed);
    checks.report("ten services at 99.9%: down 0.996%, the shortcut says 1%",
                  near(1 - std::pow(0.999, 10), 0.00996, 5e-6));
    checks.report("2 of 3 at 90%: 0.729 + 0.243 = 97.2%",
                  near(std::pow(0.9, 3), 0.729) && near(3 * 0.81 * 0.1, 0.243) && near(at_least(2, 3, 0.9), 0.972));
    bool losses = true;
    for (const auto& [n, k, survives] : {std::array{3, 1, 2}, {5, 3, 2}, {2, 1, 1}, {14, 10, 4}, {18 - 6, 10, 2}})
        losses &= n - survives >= k && n - survives - 1 < k;
    checks.report("k of n survives n − k losses (table)", losses);
    checks.report("picture: 50 services make 95.1%; copies of 99%: 52.6 min, 32 s; majorities 2.61 h, 5.18 min",
                  near(std::pow(0.999, 50), 0.951, 5e-4) &&
                      near((1 - at_least(1, 2, 0.99)) * MINUTES_PER_YEAR, 52.6, 0.05) &&
                      near((1 - at_least(1, 3, 0.99)) * MINUTES_PER_YEAR * 60, 32, 0.5) &&
                      near((1 - at_least(2, 3, 0.99)) * 8760, 2.61, 5e-3) &&
                      near((1 - at_least(3, 5, 0.99)) * MINUTES_PER_YEAR, 5.18, 5e-3));
    checks.report("a 99.9% load balancer in front of the pair: 0.9989",
                  near(series({0.999, parallel({0.99, 0.99})}), 0.9989, 5e-6));
    const double chain = series({0.9999, parallel({0.99, 0.99}), 0.9995});
    checks.report("gateway, pair, database: 0.9993, 6 h a year, 5 of 7 parts from the database",
                  near(chain, 0.9993, 5e-6) && near((1 - chain) * 8760, 6.1, 0.05) && near(0.0005 / 0.0007, 5 / 7.0));
    const double third = 1 - series({0.9999, parallel({0.99, 0.99, 0.99}), 0.9995});
    checks.report("a third app server saves 1 of the 7 parts", close((1 - chain - third) / (1 - chain), 1 / 7.0, 0.02),
                  f("{:.3f}", (1 - chain - third) / (1 - chain)));

    checks.section("3. Spare capacity");
    bool smallest = true;
    for (int need = 1; need <= 200; ++need)
        for (int z = 2; z <= 10; ++z) {
            int per_zone = 1;
            while (per_zone * (z - 1) < need) ++per_zone;  // the survivors of any one loss must be enough
            smallest &= z * per_zone == z * ((need + z - 2) / (z - 1));
        }
    checks.report("z · ⌈N / (z − 1)⌉ is the smallest number with equal zones (tried for N ≤ 200, z ≤ 10)", smallest);
    bool never_below = true;
    int gateways = 0;
    for (int need = 1; need <= 40; ++need) {  // three zones of any size
        int fewest = 1000;
        for (int a = 0; a <= need; ++a)
            for (int b = a; b <= need; ++b)
                for (int c = b; c <= need; ++c)
                    if (a + b >= need) fewest = std::min(fewest, a + b + c);  // the largest one, c, dies
        never_below &= fewest >= need * 3 / 2.0;
        if (need == 13) gateways = fewest;
    }
    checks.report("unequal zones never need fewer than N · z / (z − 1); 13 gateways: 7 + 7 + 6 = 20",
                  never_below && gateways == 20);
    checks.report("18 servers: 24 leave 16, 27 leave 18, 67% busy",
                  24 - 8 < 18 && 27 - 9 == 18 && near(18 / 27.0, 0.67, 5e-3));
    checks.report("factors 2, 1.5, 1.33, 1.25; extra 1/(z − 1)",
                  near(3 / 2.0, 1.5) && near(4 / 3.0, 1.33, 5e-3) && near(5 / 4.0, 1.25) && near(3 / 2.0 - 1, 1 / 2.0));
    checks.report("13 gateways in 3 zones with 2 spares: 23", 3 * ((13 + 1) / 2) + 2 == 23);
    checks.report("four regions at 60%: 80% after a loss; N + 1 is z = N + 1",
                  near(0.6 * 4 / 3, 0.8) && near(7 * 8 / 7.0, 8));
    const double broken =
        1 - std::pow(0.99, 60) - 60 * 0.01 * std::pow(0.99, 59) - choose(60, 2) * 1e-4 * std::pow(0.99, 58);
    checks.report("60 servers, each broken 1% of the time: more than two in 2.2% of the hours",
                  near(broken, 0.022, 5e-4), f("{:.4f}", broken));
    checks.report("policies: 128 servers at 60%, 90 servers if 85% is accepted",
                  3 * std::ceil(std::ceil(50000 / 600.0) / 2) + 2 == 128 &&
                      3 * std::max(std::ceil((84 + 2) / 3.0), std::ceil(50000 / 1700.0)) == 90);
    checks.report("40 servers: 80 in two zones (50%), 50 in five (80%)",
                  near(40 * 2 / 1.0, 80) && near(40 * 5 / 4.0, 50) && near(40 / 50.0, 0.8));

    checks.section("4. Failures that come together");
    checks.report("10,000 h: 1 h by chance + 10 h by the common cause, third copy 0.01 h",
                  near(1e4 * 0.01 * 0.01, 1) && near(1e4 * 0.001, 10) && near(1e4 * 1e-6, 0.01));
    const auto all_down = [](double c, double p, int n) { return c + (1 - c) * std::pow(p, n); };
    checks.report("the formula: 0.0011, 11 h",
                  near(all_down(0.001, 0.01, 2), 0.0011, 5e-7) && near(1e4 * all_down(0.001, 0.01, 2), 11, 0.01));
    int both = 0;
    const int hours = 4000000;
    for (int h = 0; h < hours; ++h) {
        const bool common = rng.random() < 0.02, a = rng.random() < 0.1, b = rng.random() < 0.1;
        both += common || (a && b);
    }
    checks.report("4,000,000 simulated hours with c = 2%, p = 10%",
                  near(both / static_cast<double>(hours), all_down(0.02, 0.1, 2), 3e-4),
                  f("{:.4f} and {:.4f}", both / static_cast<double>(hours), all_down(0.02, 0.1, 2)));
    bool floor = true;
    for (int n = 1; n <= 30; ++n) floor &= all_down(0.001, 0.01, n) >= 0.001;
    checks.report("never below the floor; it dominates from 4.3 minutes in 30 days",
                  floor && near(0.0001 * 43200, 4.3, 0.05) && near(0.0001 * MINUTES_PER_YEAR, 53, 0.5));
    checks.report("Google, third copy: 2,700 times if independent, 46 times in reality",
                  near(1.35e9 / 4.99e5, 2700, 10) && near(6.82e6 / 1.47e5, 46, 0.5));
    const double drawn_once = series({parallel({0.99, 0.99}), 0.999}),
                 drawn_twice = parallel({0.99 * 0.999, 0.99 * 0.999});
    checks.report("one database: 0.9989, 9.6 h; drawn twice: 1.1 h", near(drawn_once, 0.9989, 5e-6) &&
                                                                         near((1 - drawn_once) * 8760, 9.6, 0.05) &&
                                                                         near((1 - drawn_twice) * 8760, 1.1, 0.05));
    checks.report("switch: 0.000201 (106 min), fourth copy 0.00020001, second switch 0.00000104 (33 s)",
                  near(0.0002 + 1e-6, 0.000201) && near(0.000201 * MINUTES_PER_YEAR, 106, 0.5) &&
                      near(0.0002 + 1e-8, 0.00020001) && near(0.0002 * 0.0002 + 1e-6, 1.04e-6, 1e-12) &&
                      near(1.04e-6 * MINUTES_PER_YEAR * 60, 33, 0.3));

    checks.section("5. Error budgets and burn rates");
    checks.report(
        "720,000 requests, 720 may fail; at 2%: burn rate 20, 36 h, 2.8% per hour",
        near(0.001 * 720000, 720) && near(0.02 / 0.001, 20) && near(720 / 20.0, 36) && near(20 / 720.0, 0.028, 5e-4));
    checks.report("14.4, 6 and 1", near(0.02 * 720 / 1, 14.4) && near(0.05 * 720 / 6, 6) && near(0.10 * 720 / 72, 1));
    checks.report("alarm after 52 s (100% errors) and 43 min (2%)",
                  near(alarm_after(1, 60, 0.0144) * 60, 52, 0.5) && near(alarm_after(0.02, 60, 0.0144), 43.2, 0.05));
    checks.report("1% errors: the 1-hour rule never rings, the 6-hour rule after 3.6 h",
                  alarm_after(0.01, 60, 0.0144) < 0 && near(alarm_after(0.01, 360, 0.006) / 60, 3.6, 0.01));
    bool same_budget = true;
    for (const double e : {0.015, 0.02, 0.05, 0.3, 1.0})
        same_budget &= close(e * alarm_after(e, 60, 0.0144) / (0.001 * 43200), 0.02, 0.01);
    checks.report("whenever it rings, 2% of the budget are gone", same_budget);
    checks.report("43.2 min of total outage = 432 min with 10% errors; 5 min at 0.2% use 0.02%",
                  near(0.001 * 43200, 43.2) && near(43.2 / 0.1, 432) && near(2 * 5 / 43200.0, 0.0002, 5e-5));
    checks.report("819 of 895: burn rate 8.5, 85 h",
                  near((895 - 819) / 895.0 / 0.01, 8.5, 0.02) && near(720 / 8.5, 85, 0.5));

    checks.section("6. Retries and storms");
    checks.report("five layers with 3 attempts: 243 calls (counted), 4 attempts in 3 layers: 64",
                  calls_at_the_bottom(5, 3) == 243 && calls_at_the_bottom(2, 3) == 9 &&
                      calls_at_the_bottom(3, 4) == 64 && calls_at_the_bottom(1, 4) == 4);
    checks.report("half of the attempts fail: 1.75 calls",
                  near(0.5 * 1 + 0.25 * 2 + 0.25 * 3, 1.75) && near(1 + 0.5 + 0.25, (1 - 0.125) / 0.5));
    double calls = 0, good = 0;
    for (int i = 0; i < 400000; ++i)
        for (int attempt = 1; attempt <= 4; ++attempt) {
            ++calls;
            if (rng.random() >= 0.3) {
                ++good;
                break;
            }
        }
    checks.report(
        "simulated, p = 0.3 and k = 4: calls and successes",
        near(calls / 400000, (1 - std::pow(0.3, 4)) / 0.7, 4e-3) && near(good / 400000, 1 - std::pow(0.3, 4), 6e-4),
        f("{:.4f}, {:.4f}", calls / 400000, good / 400000));
    checks.report("p = 1%, 3 attempts: 1% more calls, one failure in a million",
                  near(1 + 0.01 + 0.0001, 1.01, 2e-4) && near(std::pow(0.01, 3), 1e-6));
    bool rule = true;
    for (const double load : {10, 20, 30, 40, 60, 70, 80, 90})
        for (int k = 1; k <= 4; ++k)
            rule &= (simulate({.load = load, .attempts = k, .seconds = 400}, 50).back().answered > 0.9 * load) ==
                    (load * k < 100);
    checks.report("the service comes back exactly if load × attempts < capacity (32 simulations)", rule);
    const auto storm = simulate({}, 10), without = simulate({.attempts = 1}, 5), budget = simulate({.budget = 0.1}, 5);
    checks.report("the storm: about 280 calls per second, nothing answered in time",
                  near(storm.back().calls, 280, 20) && storm.back().answered < 0.01, f("{:.0f}", storm.back().calls));
    const auto back =
        [](const std::vector<Slice>& s) {  // seconds from the end of the stop until 90% are answered again
            std::size_t k = 6;
            while (s[k].answered < 63) ++k;
            return 5.0 * static_cast<double>(k) - 30;
        };
    checks.report("back 20 to 30 s after the stop without retries or with a budget",
                  back(without) >= 15 && back(without) <= 25 && back(budget) >= 25 && back(budget) <= 35,
                  f("{:.0f} s and {:.0f} s", back(without), back(budget)));
    bool short_stop = true;
    for (int seed = 1; seed <= 20; ++seed)
        short_stop &= simulate({.stop_for = 2}, 10, seed).back().answered < 0.01 * 70;
    checks.report("a stop of 2 seconds starts the storm (20 of 20 runs)", short_stop);
    checks.report("retry budget of 10%: 77 calls per second; three layers 1.33",
                  near(1.1 * 70, 77) && near(std::pow(1.1, 3), 1.33, 5e-3));

    checks.section("7. Durability");
    const Group two = copies(2, 0.01, 1), three = copies(3, 0.01, 1);
    checks.report("50 days, 1 race in 101, 0.99 days: 101 · 50.99 = 5,150 days, 14 years",
                  near(1 / 0.02, 50) && near(0.01 / 1.01, 1 / 101.0) && near(1 / 1.01, 0.99, 5e-4) &&
                      near(101 * (50 + 1 / 1.01), 5150) && near(5150 / 365.0, 14, 0.2) && near(50 + 100, 150));
    checks.report("the exact formula (3λ + μ) / (2λ²)",
                  near(mean_time_to_loss(two), 1.03 / 0.0002, 1e-8) && near(1.03 / 0.0002, 5150));
    const double seen2 = simulated_life(two, 0, 20000, 1);
    checks.report("20,000 simulated files with two copies", close(seen2, 5150, 0.03), f("{:,.0f} days", seen2));
    const auto steps = climbs(three);
    checks.report("three copies: 33.3 + 1,717 + 343,433 = 345,183 days, 946 years, 67 times two copies",
                  near(steps[0], 33.3, 0.05) && near(steps[1], 1716.7, 0.05) && near(34.333 / 0.02, 1716.7, 0.06) &&
                      near(steps[2], 343433, 0.5) && near(3434.33 / 0.01, 343433, 0.5) &&
                      near(mean_time_to_loss(three), 345183, 0.5) && near(345183 / 365.0, 946, 0.5) &&
                      near(345183 / 5150.0, 67, 0.05));
    checks.report("the ladder = the solution of the linear equations (rates 100 times apart)",
                  close(mean_time_to_loss(three), by_elimination(three), 1e-6) &&
                      close(mean_time_to_loss({6, 2, 0.01, 1}), by_elimination({6, 2, 0.01, 1}), 1e-6));
    const Group fast = copies(3, 0.1, 0.5), wide = {6, 2, 0.05, 1};
    const double seen3 = simulated_life(fast, 0, 20000, 2), seen6 = simulated_life(wide, 0, 6000, 3);
    checks.report("simulated: three copies, and any 4 of 6",
                  close(seen3, mean_time_to_loss(fast), 0.03) && close(seen6, mean_time_to_loss(wide), 0.05),
                  f("{:.1f} and {:.1f} days, exact {:.1f} and {:.1f}", seen3, seen6, mean_time_to_loss(fast),
                    mean_time_to_loss(wide)));
    checks.report("the short formulas: 5,000 and 333,333 days (about 900 years)",
                  near(1 / loss_rate(two), 5000, 1e-6) && near(1 / loss_rate(three), 333333, 0.5) &&
                      near(333333 / 365.0, 900, 15));
    bool product = true;
    for (int n = 2; n <= 14; ++n)
        for (int lost = 1; lost < std::min(n, 6); ++lost) {
            const Group g = {n, lost, 0.02, 365};
            product &= close(1 / loss_rate(g), mean_time_to_loss(g), 2e-3);
            // The same number from the other side: any of n disks dies while f of the others are down.
            product &= close(loss_rate(g), n * choose(n - 1, lost) * 0.02 * std::pow(0.02 / 365, lost), 1e-9);
        }
    checks.report("the general product is within 0.2% of the exact value for real disks (up to 14 pieces)", product);
    const double t0 = 1 / 0.06, t1 = (1 + 365 * t0) / 0.04,
                 t2 = (1 + 365 * t1) / 0.02;  // the ladder with one repair at a time
    checks.report("if only one repair runs at a time, three copies lose data twice as often",
                  close(mean_time_to_loss(copies(3, 0.02, 365)) / (t0 + t1 + t2), 2, 1e-3));
    bool copies_formula = true;
    for (int r = 2; r <= 6; ++r)
        copies_formula &=
            close(1 / loss_rate(copies(r, 0.02, 365)), std::pow(50, r) / (r * std::pow(1 / 365.0, r - 1)), 1e-9);
    checks.report("r copies: MTTF^r / (r · MTTR^(r−1))", copies_formula);
    const auto per_year = [](int r, double repair_hours) {
        return loss_rate(copies(r, 0.02, HOURS_PER_YEAR / repair_hours));
    };
    checks.report("real disks: 1.8e-10, 1.1e-11, 3.1e-13 per year = 9.7, 10.9, 12.5 nines",
                  close(per_year(3, 24), 1.8e-10, 0.01) && close(per_year(3, 6), 1.1e-11, 0.03) &&
                      close(per_year(3, 1), 3.1e-13, 0.01) && near(-std::log10(per_year(3, 24)), 9.7, 0.05) &&
                      near(-std::log10(per_year(3, 6)), 10.9, 0.051) && near(-std::log10(per_year(3, 1)), 12.5, 0.05));
    bool one_more = true;
    for (int r = 2; r <= 5; ++r)
        one_more &= close(mean_time_to_loss(copies(r + 1, 0.02, 365)) / mean_time_to_loss(copies(r, 0.02, 365)),
                          r / (r + 1.0) * 365 / 0.02, 1e-3);
    checks.report("one more copy: r / (r + 1) · μ / λ times as long; 2/3 · 100 = 67",
                  one_more && near(2 / 3.0 * 100, 67, 0.4));
    checks.report("exactly eleven nines need a repair in 5.7 hours", close(per_year(3, 5.654), 1e-11, 1e-3));
    checks.report("24 times faster repair: 576 times fewer losses; λ/μ is about 1/18,000 at one day",
                  close(per_year(3, 24) / per_year(3, 1), 576) && close(365 / 0.02, 18000, 0.02));
    checks.report("rates of independent causes add up: 1e-6 per year leaves 6 nines",
                  near(-std::log10(per_year(3, 6) + 1e-6), 6, 1e-4));
    const double shared = simulated_life(fast, 0.01, 20000, 4), sum_of_rates = 1 / (1 / mean_time_to_loss(fast) + 0.01);
    checks.report("simulated with a common cause: the rates add up (approximately)", close(shared, sum_of_rates, 0.05),
                  f("{:.1f} and {:.1f} days", shared, sum_of_rates));
    double worst = 0;
    bool negative = false;
    for (int h = 1; h <= 48; ++h) {
        const Group coded = {14, 4, 0.02 / HOURS_PER_YEAR, 1.0 / h};
        const double solved = by_elimination(coded);
        worst = worse(worst, std::abs(solved / mean_time_to_loss(coded) - 1));
        negative |= solved < 0;
        product &= close(1 / loss_rate(coded), mean_time_to_loss(coded), 5e-3);
    }
    checks.report(
        "any 10 of 14: elimination fails in double precision, the ladder agrees with the product",
        worst > 0.5 && product,
        f("worst relative error of 48 repair times: {:.0f}{}", worst, negative ? ", some results are negative" : ""));
    std::vector<double> errors;
    int below_zero = 0;
    for (int k = -500; k <= 500; ++k) {  // 2% per year changed in the 10th digit, a repair in 6 hours
        const Group coded = {14, 4, (0.02 + k * 1e-11) / HOURS_PER_YEAR, 1 / 6.0};
        const double solved = by_elimination(coded);
        errors.push_back(std::abs(solved / mean_time_to_loss(coded) - 1));
        below_zero += solved < 0;
    }
    std::sort(errors.begin(), errors.end());
    checks.report(
        "2% changed in the 10th digit: elimination is typically more than 100% wrong, and about half of its answers "
        "are negative",
        errors[500] > 1 && below_zero > 400 && below_zero < 600,
        f("median error {:.0f}%, {} of 1001 negative", 100 * errors[500], below_zero));
    checks.report("MTTDL 5.6 billion years; of a billion groups one is lost every 5.6 years",
                  near(1 / per_year(3, 24) / 1e9, 5.6, 0.05) && near(1 / (1e9 * per_year(3, 24)), 5.6, 0.05));
    checks.report("two copies: 2.2e-6 per year, 2.2 of a million; 10 times faster: 10 and 100 times",
                  close(per_year(2, 24), 2.2e-6, 0.01) && close(per_year(2, 24) / per_year(2, 2.4), 10) &&
                      close(per_year(3, 24) / per_year(3, 2.4), 100));

    checks.section("8. Mixed practice and interview check");
    checks.report("1, 2: 216 minutes; 0.998001, 17.51 h", near(0.005 * 43200, 216) &&
                                                              near(std::pow(0.9995, 4), 0.998001, 5e-7) &&
                                                              near((1 - std::pow(0.9995, 4)) * 8760, 17.51, 5e-3));
    checks.report("3: 136 servers, 74% busy", 4 * std::ceil(100 / 3.0) == 136 && near(100 / 136.0, 0.74, 5e-3));
    checks.report("4: 16.8 disks per week, 38 at 2% per year",
                  near(1e5 * 168 / 1e6, 16.8) && near(1e5 * 0.02 / 52, 38, 0.5));
    checks.report("5: 5 copies; 32 seconds a year", near(-std::log10(0.05), 1.301, 5e-4) && std::pow(0.05, 5) <= 1e-6 &&
                                                        std::pow(0.05, 4) > 1e-6 &&
                                                        near(1e-6 * MINUTES_PER_YEAR * 60, 32, 0.5));
    checks.report("6: burn rate 100, 13.9%", near(0.1 / 0.001, 100) && near(100 / 720.0, 0.139, 5e-4));
    checks.report("7: 216 deployments, 7 per day", near(43.2 / (0.05 * 4), 216) && near(216 / 30.0, 7, 0.3));
    checks.report("8: 560 > 300, safe below 150", 2 * 280 == 560 && 300 / 2 == 150);
    checks.report("9: any 4 of 6 loses data 20 times as often as three copies",
                  close(loss_rate({6, 2, 0.02, 365}) / loss_rate(copies(3, 0.02, 365)), 20) &&
                      close(loss_rate({6, 2, 1, 1}), 60) && close(loss_rate(copies(3, 1, 1)), 3));
    checks.report("interview: ten services 87 h a year; 14.4 empties the budget in 50 h",
                  near((1 - std::pow(0.999, 10)) * 8760, 87, 0.5) && near(720 / 14.4, 50));
    return checks.finish();
}
