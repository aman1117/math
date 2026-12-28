/// Checks every formula and every number of decisions/README.md: by hand, by listing all cases, or by
/// simulation. If the text says it, this program computes it.
#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>

#include "common/check.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "decisions/rules.hpp"

using namespace lab;
using namespace decisions;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

using Costs = std::vector<std::vector<double>>;

/// The cost of `month` months of building your own service, in dollars.
double build_cost(double month, double run, double vendor_meanwhile = 0) {
    return month <= 12 ? (62500 + vendor_meanwhile) * month : (62500 + vendor_meanwhile) * 12 + run * (month - 12);
}
/// The first moment after the building year at which building is not dearer any more (-1: never).
double paid_back(double run, double vendor, double vendor_meanwhile = 0) {
    for (double m = 12; m < 600; m += 0.01)
        if (build_cost(m, run, vendor_meanwhile) <= vendor * m) return m;
    return -1;
}

double binomial(int n, int k, double p) { return choose(n, k) * std::pow(p, k) * std::pow(1 - p, n - k); }

/// The chance that a test with n views each picks the worse of two options (a tie is decided by a coin).
double picks_worse(int n, double good, double bad) {
    double wrong = 0;
    for (int i = 0; i <= n; ++i)
        for (int j = i; j <= n; ++j) wrong += binomial(n, i, good) * binomial(n, j, bad) * (i == j ? 0.5 : 1);
    return wrong;
}

/// Density of the belief about a rate after `good` successes and `bad` failures: Beta(good + 1, bad + 1).
double belief(double p, double good, double bad) {
    return std::exp(std::lgamma(good + bad + 2) - std::lgamma(good + 1) - std::lgamma(bad + 1) + good * std::log(p) +
                    bad * std::log(1 - p));
}
double belief_quantile(double good, double bad, double q) {
    double lo = 0, hi = 1;
    for (int i = 0; i < 60; ++i) (beta_inc(good + 1, bad + 1, (lo + hi) / 2) < q ? lo : hi) = (lo + hi) / 2;
    return lo;
}

/// One request of the hedging model: about 10 ms, but 2% of the time a pause of 100 to 500 ms.
double one_request(Random& rng) {
    return rng.random() < 0.02 ? rng.uniform(100, 500) : rng.lognormvariate(std::log(10.0), 0.3);
}

}  // namespace

int main() {
    Checks checks("Decisions");
    Generator rng(0);
    Random dice(1);

    checks.section("1. Expected loss");
    const double shoes = threshold(60 - 42, 42 + 15), key = threshold(60 - 6, 6 + 15);
    checks.report("100 payments with 40% fraud: 2,280 dollars if they pass, 1,080 if they are blocked",
                  near(40 * (42 + 15), 2280) && near(60 * (60 - 42), 1080));
    checks.report("with 10% fraud: 570 against 1,620", near(10 * 57, 570) && near(90 * 18, 1620));
    checks.report("per payment: 22.80 against 10.80", near(0.4 * 57, 22.8) && near(0.6 * 18, 10.8));
    checks.report("thresholds: 24% for shoes, 72% for a game key, 30% for 1,000 dollars with 30% profit",
                  near(shoes, 0.24) && near(key, 0.72) && near(threshold(300, 700 + 15), 0.30, 5e-3),
                  f("{:.4f} {:.4f} {:.4f}", shoes, key, threshold(300, 715)));
    checks.report("counting the 60 dollars as a loss gives 19%", near(threshold(18, 75), 0.19, 5e-3));
    {
        // Bookkeeping without the word "loss": what does the shop have after n payments, for each border?
        const auto profit = [&](double border) {
            Generator same(3);
            double cash = 0;
            for (int i = 0; i < 400000; ++i) {
                const double p = same.random();
                const bool fraud = same.random() < p;
                if (p <= border)
                    cash += 60 - 42 - (fraud ? 60 + 15 : 0);  // sold: price in, shoes out; fraud: price back and a fee
            }
            return cash;
        };
        checks.report("cash after 400,000 payments: a border of 24% beats 19%, 30% and 50%",
                      profit(0.24) > profit(0.19) && profit(0.24) > profit(0.30) && profit(0.24) > profit(0.50),
                      f("{:,.0f} against {:,.0f}, {:,.0f}, {:,.0f} dollars", profit(0.24), profit(0.19), profit(0.30),
                        profit(0.50)));
    }
    bool best = true;
    for (int i = 0; i < 20000; ++i) {
        const double W = rng.uniform(0.1, 100), M = rng.uniform(0.1, 100), p = rng.random();
        best &= (p > threshold(W, M)) == ((1 - p) * W < p * M);
    }
    checks.report("the threshold rule picks the smaller expected loss (20,000 random cases)", best);
    checks.report("equal costs give 50%", near(threshold(7, 7), 0.5));
    double always_half = 0, by_rule = 0, brute = 1e18;
    std::vector<std::pair<double, bool>> payments;
    for (int i = 0; i < 200000; ++i) {
        const double p = rng.random() * rng.random();
        payments.emplace_back(p, rng.random() < p);
    }
    const auto bill = [&](double border) {
        double cost = 0;
        for (const auto& [p, fraud] : payments) cost += p > border ? (fraud ? 0 : 18) : (fraud ? 57 : 0);
        return cost;
    };
    always_half = bill(0.5);
    by_rule = bill(shoes);
    double best_border = 0;
    for (double b = 0; b <= 1; b += 0.01)
        if (const double c = bill(b); c < brute) {
            brute = c;
            best_border = b;
        }
    checks.report("200,000 simulated payments: 24% has a smaller bill than 50%, and no border is much better",
                  by_rule < 0.9 * always_half && by_rule < 1.003 * brute,
                  f("{:.0f} against {:.0f}; best border tried {:.2f}", by_rule, always_half, best_border));
    checks.report("posts: 91% with 100 readers, 1% with 100,000",
                  near(threshold(10, 1), 0.91, 1e-3) && near(threshold(10, 1000), 0.01, 1e-3));
    checks.report("risks: 50,000 and 30,000 dollars a year", near(0.01 * 5e6, 50000) && near(0.3 * 1e5, 30000));
    const double one_block = choose(10, 3) / choose(1000, 3), group_dies = 333 * one_block, per_group = 1e7 / 333;
    checks.report("random machines: 7.2 blocks per failure, and almost every failure hits one",
                  near(choose(10, 3), 120) && near(choose(1000, 3), 166167000) && near(1e7 * one_block, 7.2, 0.03) &&
                      1 - std::pow(1 - one_block, 1e7) > 0.999,
                  f("{:.3f}", 1e7 * one_block));
    checks.report("fixed groups: 30,030 blocks once in 4,158 failures, the same average",
                  near(per_group, 30030, 0.5) && near(1 / group_dies, 4158, 0.5) &&
                      near(group_dies * per_group, 1e7 * one_block));
    {
        double lost = 0;  // the average by brute force: throw blocks on 30 machines, kill 6 of them
        const int machines = 30, dead = 6, blocks = 200, rounds = 4000;
        for (int r = 0; r < rounds; ++r)
            for (int b = 0; b < blocks; ++b) {
                const std::vector<i64> at = dice.sample_indices(machines, 3);
                lost += at[0] < dead && at[1] < dead && at[2] < dead;
            }
        checks.report("a small cluster, simulated: C(6,3)/C(30,3) of the blocks are lost",
                      near(lost / rounds, blocks * choose(6, 3) / choose(30, 3), 0.05), f("{:.3f}", lost / rounds));
    }
    checks.report("asking the bank: 1.08 dollars instead of 10.80", near(0.6 * 0.1 * 18, 1.08));
    checks.report("send again: above 1% for a code, above 83% for an advertisement",
                  near(threshold(1, 100), 0.01, 1e-4) && near(threshold(5, 1), 0.83, 5e-3));

    checks.section("2. Break-even points");
    checks.report("a week: 500 against 672 cents, 1,680 against 672",
                  50 * 10 == 500 && 168 * 4 == 672 && 168 * 10 == 1680 && near(1 - 672 / 1680.0, 0.6) &&
                      near(672 / 500.0, 1.34, 5e-3));
    checks.report("equal at 67.2 hours, 40% of the week", near(break_even(672, 10), 67.2) && near(67.2 / 168, 0.4));
    bool one_crossing = true;
    for (int i = 0; i < 5000; ++i) {
        const double Fa = rng.uniform(0, 50), Fb = Fa + rng.uniform(0.1, 50), vb = rng.uniform(0, 5),
                     va = vb + rng.uniform(0.1, 5), x = break_even(Fb - Fa, va - vb);
        const auto lead = [&](double units) {
            return (Fa + va * units) - (Fb + vb * units);
        };  // positive: B is cheaper
        one_crossing &= near(lead(x), 0, 1e-9) && lead(x * 0.99) < 0 && lead(x * 1.01) > 0 && lead(x * 50) > 0;
    }
    checks.report("A is cheaper below, B above, and B stays ahead (5,000 random pairs)", one_crossing);
    checks.report("video: 3,700 watched hours", near(break_even(1, 0.00027), 3700, 10));
    checks.report("slow GPU: 30 minutes", near(break_even(3, 0.1), 30));
    checks.report(
        "cache: 0.00014 reads per second, one every 2 hours",
        near(break_even(0.000041, 0.30), 0.00014, 5e-6) && near(1 / break_even(0.000041, 0.30) / 3600, 2, 0.05),
        f("{:.2f} hours", 1 / break_even(0.000041, 0.30) / 3600));
    checks.report("spare zone: 127,000 dollars per hour", near(1e6 / 7.9, 127000, 500));
    const auto crossover = [](double n) { return std::sqrt(300 / n); };
    checks.report("filter: 0.32 for 3,000 items, 0.0017 for 100 million, and equal costs there",
                  near(crossover(3000), 0.32, 5e-3) && near(crossover(1e8), 0.0017, 5e-5) &&
                      near(300 / crossover(3000), crossover(3000) * 3000, 1e-9));
    checks.report("below that share the plain comparison is cheaper", 0.1 * 3000 < 300 / 0.1 && 0.6 * 3000 > 300 / 0.6);
    checks.report("building: a debt of 210,000 dollars, paid back in month 49",
                  near(build_cost(12, 39250) - 12 * 45000, 210000) && near(210000 / 5750.0, 36.5, 0.05) &&
                      std::ceil(paid_back(39250, 45000)) == 49,
                  f("{:.2f}", paid_back(39250, 45000)));
    checks.report("with the vendor during the first year: month 143", std::ceil(paid_back(39250, 45000, 45000)) == 143,
                  f("{:.2f}", paid_back(39250, 45000, 45000)));
    checks.report("1.5 people cost 39,250 a month, 2 people 49,667: never paid back",
                  near(1.5 * 250000 / 12 + 8000, 39250) && near(2 * 250000 / 12.0 + 8000, 49667, 0.5) &&
                      paid_back(49667, 45000) < 0);
    checks.report("a vendor for 63,000 is dearer from the first month",
                  near(1.4 * 45000, 63000) && build_cost(1, 39250) < 63000 && build_cost(12, 39250) < 12 * 63000.0);
    checks.report("sunk cost: 300,000 / 5,000 = 60 months", near(break_even(300000, 5000), 60));
    checks.report("40% of three years: 14.4 months", near(0.4 * 36, 14.4) && near(14.4 * 10, 36 * 4));
    checks.report(
        "rate limiter: 18 billion requests, and 300 million cost 180 dollars, 60 times less",
        near(break_even(11000, 0.60) / 1000, 18.3, 0.05) && near(300 * 0.6, 180) && near(11000 / 180.0, 60, 1.5));

    checks.section("3. The newsvendor");
    const std::vector<int> need = {2, 3, 3, 4, 4, 5, 5, 6, 8, 10};
    checks.report("the average is 5", near(average(need), 5));
    const std::vector<int> gains = {70, 70, 62, 46, 30, 14, 6, 6, -2, -2, -10};
    bool table = true;
    for (int k = 1; k <= 11; ++k) {
        const int d = days_needed(need, k);
        table &=
            d * 7 - (10 - d) == gains[static_cast<std::size_t>(k - 1)] &&
            near(stock_cost(need, k - 1, 7, 1) - stock_cost(need, k, 7, 1), gains[static_cast<std::size_t>(k - 1)]);
    }
    checks.report("the gain of each further machine: +14, +6, +6, −2, −2", table);
    checks.report("ten days cost 72 dollars with five machines and 46 with eight",
                  near(stock_cost(need, 5, 7, 1), 9 * 7 + 9 * 1) && 9 * 7 + 9 == 72 &&
                      near(stock_cost(need, 8, 7, 1), 2 * 7 + 32 * 1) && 2 * 7 + 32 == 46);
    checks.report("the rule says eight: 0.8 < 0.875 ≤ 0.9",
                  best_stock(need, 7, 1) == 8 && days_needed(need, 8) == 2 && days_needed(need, 9) == 1);
    bool rule = true, falling = true;
    for (int run = 0; run < 3000; ++run) {
        std::vector<int> days(static_cast<std::size_t>(rng.integers(1, 15)));
        for (int& d : days) d = static_cast<int>(rng.integers(0, 13));
        const double cu = rng.uniform(0.1, 10), co = rng.uniform(0.1, 10);
        double lowest = 1e18;
        for (int q = 0; q <= 13; ++q) lowest = std::min(lowest, stock_cost(days, q, cu, co));
        rule &= near(stock_cost(days, best_stock(days, cu, co), cu, co), lowest, 1e-9);
        for (int k = 2; k <= 13; ++k) falling &= days_needed(days, k) <= days_needed(days, k - 1);
    }
    checks.report("the critical ratio finds the cheapest number of all (3,000 random cases)", rule);
    checks.report("a further machine is never needed more often than the one before", falling);
    checks.report("thresholds of the three decisions: 0.24, 0.4, 0.125",
                  near(threshold(18, 57), 0.24) && near(threshold(4, 6), 0.4) && near(threshold(1, 7), 0.125));
    const std::vector<double> full = {0.006, 0.036, 0.110, 0.237, 0.401};
    bool hotel = true;
    for (int b = 100; b <= 104; ++b)
        hotel &= near(house_full(b, 100, 0.95), full[static_cast<std::size_t>(b - 100)], 6e-4);
    checks.report("hotel: 0.6%, 3.6%, 11.0%, 23.7%, 40.1%, and the border is 1/6",
                  hotel && near(threshold(200, 1000), 1.0 / 6));
    int limit = 0;
    double top = -1;
    for (int b = 90; b <= 115; ++b) {
        double profit = 0;
        for (int k = 0; k <= b; ++k)
            profit += binomial(b, k, 0.95) * (200.0 * std::min(k, 100) - 1000.0 * std::max(0, k - 100));
        if (profit > top) {
            top = profit;
            limit = b;
        }
    }
    checks.report("103 bookings bring the highest average profit of all limits", limit == 103,
                  f("{:.0f} dollars per night", top));
    checks.report("45 s of a developer: 1.25 dollars; the ratio is 0.9992, 1 of 1,250 moments",
                  near(100 * 45 / 3600.0, 1.25) && near(0.08 * 45 / 3600, 0.001) &&
                      near(threshold(1.25, 0.001), 0.9992, 5e-5) && near(1.251 / 0.001, 1250, 2));
    checks.report("a missing machine for 2 dollars: five machines; for 30: ten",
                  near(threshold(2, 1), 0.67, 5e-3) && best_stock(need, 2, 1) == 5 && best_stock(need, 30, 1) == 10);
    checks.report("equal costs: the median day", near(stock_cost(need, 4, 1, 1), stock_cost(need, 5, 1, 1)) &&
                                                     best_stock(need, 1, 1) == 4 && near(median(need), 4.5));
    const auto gpus = [](double too_few) {
        const std::vector<std::pair<int, double>> forecast = {{100, 0.3}, {150, 0.4}, {200, 0.2}, {300, 0.1}};
        double lowest = 1e18;
        int order = 0;
        for (const auto& [q, unused] : forecast) {
            double cost = 0;
            for (const auto& [n, p] : forecast) cost += p * (n > q ? too_few * (n - q) : 20.0 * (q - n));
            if (cost < lowest) {
                lowest = cost;
                order = q;
            }
        }
        return order;
    };
    checks.report("GPUs: ratio 0.6 → 150, ratio 0.94 → 300", near(threshold(30, 20), 0.6) && gpus(30) == 150 &&
                                                                 near(threshold(300, 20), 0.94, 5e-3) &&
                                                                 gpus(300) == 300);

    checks.section("4. Trade-offs");
    const Costs engines = {
        {2.19, 2.54, 38.00}, {6.69, 2.55, 13.96}, {15.75, 1.41, 6.53}, {34.68, 2.01, 1.49}, {286.41, 2.01, 1.49}};
    Costs two;
    for (const auto& e : engines) two.push_back({e[0], e[1]});
    checks.report("two costs: only A and C are left", pareto_front(two) == std::vector<std::size_t>{0, 2});
    checks.report("three costs: B and D are back, E stays out",
                  pareto_front(engines) == std::vector<std::size_t>{0, 1, 2, 3} && dominates(engines[3], engines[4]));
    const std::vector<double> collected = {33.98, 2.01, 1.49};  // engine E with 1,000 changes per transaction
    checks.report(
        "E with 1,000 changes at a time: 34.0 bytes, and now it dominates D",
        near(collected[0], 34.0, 0.05) && dominates(collected, engines[3]) && !dominates(engines[4], engines[3]));
    bool never_needed = true, on_front = true;
    for (int run = 0; run < 2000; ++run) {
        Costs options(8, std::vector<double>(3));
        for (auto& o : options)
            for (double& c : o) c = static_cast<double>(rng.integers(0, 8));
        const std::vector<double> w = {rng.uniform(0.01, 1), rng.uniform(0.01, 1), rng.uniform(0.01, 1)};
        const auto taste = [&](const std::vector<double>& c) {
            return w[0] * c[0] * c[0] + w[1] * std::sqrt(c[1]) + w[2] * c[2];
        };  // any function that grows with every cost
        const std::vector<std::size_t> front = pareto_front(options);
        for (std::size_t i = 0; i < options.size(); ++i)
            for (std::size_t j = 0; j < options.size(); ++j)
                if (dominates(options[i], options[j])) never_needed &= taste(options[i]) <= taste(options[j]);
        std::size_t cheapest = 0;
        const auto total = [&](const std::vector<double>& c) { return w[0] * c[0] + w[1] * c[1] + w[2] * c[2]; };
        for (std::size_t i = 1; i < options.size(); ++i)
            if (total(options[i]) < total(options[cheapest])) cheapest = i;
        on_front &= std::find(front.begin(), front.end(), cheapest) != front.end();
    }
    checks.report("a dominated option is never better, for a taste that is no straight sum", never_needed);
    checks.report("the best weighted sum always lies on the front (2,000 random tables)", on_front);
    bool middle = false;
    for (double v = 0.01; v < 1; v += 0.01)
        for (double w = 0.01; w < 1; w += 0.01) middle |= 6 * v + 6 * w <= std::min(10 * w, 10 * v);
    checks.report("the compromise (6, 6) never wins against (0, 10) and (10, 0), but nobody dominates it",
                  !middle && pareto_front({{0, 10}, {6, 6}, {10, 0}}).size() == 3);
    {
        const auto lead = [](double weight) {
            return (5 * 5 + 4 * 5 + 3 * 5 + 2 * 4 + 2 * 2 + weight * 2) -
                   (5 * 5 + 4 * 2 + 3 * 2 + 2 * 3 + 2 * 5 + weight * 5);
        };  // the scores of principal, section 6
        checks.report("flip point: a lead of 17 points, 3 lost per unit of weight, gone at 5.67",
                      near(lead(0), 17) && near(lead(0) - lead(1), 3) && near(lead(17 / 3.0), 0) &&
                          near(17 / 3.0, 5.67, 5e-3) && lead(3) > 0);
    }
    const std::vector<double> wait = {0, 0.5, 2, 8, 16}, share = {95.79, 98.07, 98.47, 99.42, 100},
                              slope = {4.6, 0.27, 0.16, 0.07};
    bool knee = true;
    for (std::size_t i = 0; i < 4; ++i)
        knee &= near((share[i + 1] - share[i]) / (wait[i + 1] - wait[i]), slope[i], i == 0 ? 0.05 : 0.005);
    checks.report("points per second: 4.6, 0.27, 0.16, 0.07, a drop by a factor of 17",
                  knee && near((2.28 / 0.5) / (0.40 / 1.5), 17, 0.2));
    const auto hedge = [](double after) {
        Random again(5);
        std::vector<double> ms;
        double extra = 0;
        const int n = 200000;
        for (int i = 0; i < n; ++i) {
            double t = one_request(again);
            if (t > after) {
                ++extra;
                t = std::min(t, after + one_request(again));
            }
            ms.push_back(t);
        }
        return std::pair(extra / n, percentile(ms, 99));
    };
    const auto none = hedge(1e9), h25 = hedge(25), h17 = hedge(17.5), h12 = hedge(12);
    checks.report("no second copy: p99 300 ms (half of the pauses, which are 1% of the requests, are longer)",
                  near(none.second, 300, 12), f("{:.0f} ms", none.second));
    checks.report("after 25 ms: 2% more requests, p99 35 ms", near(h25.first, 0.02, 0.003) && near(h25.second, 35, 1.5),
                  f("{:.1%} {:.1f} ms", h25.first, h25.second));
    const double late =
        0.02 + 0.98 * normal_cdf(-std::log(1.2) / 0.3);  // the exact share of requests that take more than 12 ms
    checks.report("after 17.5 ms: 5%, 28 ms; after 12 ms: 29%, 23 ms",
                  near(h17.first, 0.05, 0.004) && near(h17.second, 28, 1) && near(late, 0.29, 5e-3) &&
                      near(h12.first, late, 0.004) && near(h12.second, 23, 1),
                  f("{:.1%} {:.1f} ms, {:.1%} {:.1f} ms", h17.first, h17.second, h12.first, h12.second));
    checks.report("the four settings are all on the front",
                  pareto_front({{0, 300}, {2, 35}, {5, 28}, {29, 23}}).size() == 4);
    const Costs index = {
        {100 - 78, 0.011, 512}, {100 - 86, 0.048, 512}, {100 - 97, 0.34, 512}, {0, 1.44, 512}, {100 - 46, 0.5, 16}};
    Costs index2;
    for (const auto& o : index) index2.push_back({o[0], o[1]});
    checks.report("picture index: T is dominated by P, Q and R in two criteria, by nobody in three",
                  pareto_front(index2) == std::vector<std::size_t>{0, 1, 2, 3} && dominates(index2[0], index2[4]) &&
                      dominates(index2[1], index2[4]) && dominates(index2[2], index2[4]) &&
                      pareto_front(index).size() == 5 && near(1.44 / 0.34, 4, 0.3));

    checks.section("5. Explore or exploit");
    checks.report("one view each: wrong in 0.16 + 0.24 = 40% of the cases",
                  near(picks_worse(1, 0.6, 0.4), 0.40) && near(0.4 * 0.4 + 0.48 / 2, 0.40));
    const auto test_costs = [](int n) { return 0.2 * n + picks_worse(n, 0.6, 0.4) * (1000 - 2 * n) * 0.2; };
    checks.report("tests with 1, 10, 50, 200, 500 viewers each lose 80, 38, 14, 40, 100 views",
                  near(test_costs(1), 80, 0.5) && near(test_costs(10), 38, 0.5) && near(test_costs(50), 14, 0.5) &&
                      near(test_costs(200), 40, 0.5) && near(test_costs(500), 100, 0.5));
    int best_test = 1;
    for (int n = 1; n <= 200; ++n)
        if (test_costs(n) < test_costs(best_test)) best_test = n;
    checks.report("about 50 is the best length for 1,000 viewers", std::abs(best_test - 50) <= 5, f("{}", best_test));
    const Arm a{40, 30}, b{5, 3};
    checks.report("UCB scores after 45 views: 1.19 and 1.83",
                  near(upper_end(a, 45), 1.19, 5e-3) && near(upper_end(b, 45), 1.83, 5e-3) &&
                      near(upper_end(a, 45) - a.rate(), 0.44, 5e-3) && near(upper_end(b, 45) - b.rate(), 1.23, 5e-3));
    double b_wins = 0;
    const int slices = 20000;
    for (int i = 0; i < slices; ++i) {
        const double p = (i + 0.5) / slices;
        b_wins += belief(p, 3, 2) * beta_inc(31, 11, p) / slices;
    }
    int drawn = 0;
    for (int i = 0; i < 200000; ++i) drawn += dice.betavariate(4, 3) > dice.betavariate(31, 11);
    checks.report("B wins 20% of the draws", near(b_wins, 0.20, 5e-3) && near(drawn / 200000.0, b_wins, 0.004),
                  f("exact {:.4f}, drawn {:.4f}", b_wins, drawn / 200000.0));
    checks.report("95% of the belief: A 60% to 86%, B 22% to 88%",
                  near(belief_quantile(30, 10, 0.025), 0.60, 5e-3) &&
                      near(belief_quantile(30, 10, 0.975), 0.86, 5e-3) &&
                      near(belief_quantile(3, 2, 0.025), 0.22, 5e-3) && near(belief_quantile(3, 2, 0.975), 0.88, 5e-3));
    const auto bound = [](double t, double gap) { return 8 * std::log(t) / (gap * gap); };
    checks.report("the limit 8 ln t / Δ²: 1,842 for 10,000 views, 2,763 for a million, a factor of 1.5",
                  near(bound(1e4, 0.2), 1842, 0.5) && near(bound(1e6, 0.2), 2763, 0.5) &&
                      near(bound(1e6, 0.2) / bound(1e4, 0.2), 1.5));
    checks.report("the bonus is off with chance 1/t⁴, and the exceptions cost 1 + π²/3 = 4.3 views",
                  near(std::exp(-2 * 7 * (2 * std::log(50.0) / 7)), std::pow(50.0, -4), 1e-12) &&
                      near(1 + std::numbers::pi * std::numbers::pi / 3, 4.3, 0.02));
    bool honest = true;
    for (int run = 0; run < 400; ++run) {  // the steps of the proof, view by view: while both bonuses are honest, the
                                           // worse video stays below the limit
        std::vector<Arm> arms(2);
        for (int t = 0; t < 1500; ++t) {
            const std::size_t k = next_option(Rule::Ucb, arms, 0, dice);
            if (t >= 2 && k == 1) {
                const double bonus0 = upper_end(arms[0], t) - arms[0].rate(),
                             bonus1 = upper_end(arms[1], t) - arms[1].rate();
                if (std::abs(arms[0].rate() - 0.6) <= bonus0 && std::abs(arms[1].rate() - 0.4) <= bonus1)
                    honest &= bonus1 >= 0.1 - 1e-12 && arms[1].shown <= bound(t, 0.2) + 1e-9;
            }
            ++arms[k].shown;
            arms[k].good += dice.random() < (k == 0 ? 0.6 : 0.4);
        }
    }
    checks.report("every step of the proof holds in 400 simulated runs", honest);
    const auto play = [&](Rule r, const std::vector<double>& rates, int runs) {
        double lost = 0;
        int wrong = 0;
        for (int i = 0; i < runs; ++i) {
            const Run run = show_and_learn(r, rates, {10000}, 0.1, dice);
            lost += run.lost[0] / runs;
            wrong += run.arms[0].shown < 5000;
        }
        return std::pair(lost, static_cast<double>(wrong) / runs);
    };
    const std::vector<double> videos = {0.6, 0.4}, clicks = {0.05, 0.04};
    const auto greedy = play(Rule::Greedy, videos, 2000);
    checks.report("greedy: about 570 of 10,000 views lost, because 29% of the runs stay with the wrong video",
                  near(greedy.first, 570, 45) && near(greedy.second, 0.286, 0.022),
                  f("{:.0f}, {:.1%}", greedy.first, greedy.second));
    const double halves = play(Rule::Halves, videos, 1).first, random10 = play(Rule::Epsilon, videos, 300).first,
                 ucb = play(Rule::Ucb, videos, 300).first, thompson = play(Rule::Thompson, videos, 250).first;
    checks.report("half and half 1,000, 10% at random 107, UCB 62, Thompson 12",
                  near(halves, 1000) && near(random10, 107, 6) && near(ucb, 62, 5) && near(thompson, 12, 2),
                  f("{:.0f} {:.0f} {:.0f} {:.1f}", halves, random10, ucb, thompson));
    checks.report("UCB stays far below its limit (1,842 views of the worse video)", ucb / 0.2 < 1842);
    const double t54 = play(Rule::Thompson, clicks, 500).first, u54 = play(Rule::Ucb, clicks, 100).first;
    checks.report("click rates of 5% and 4%: 50 clicks lost, UCB 42, Thompson 17",
                  near(play(Rule::Halves, clicks, 1).first, 50, 1e-6) && near(u54, 42, 2) && near(t54, 17, 2),
                  f("{:.1f} {:.1f}", u54, t54));
    checks.report("10% at random loses 10 of 1,000 views for ever", near(1000 * 0.1 * 0.5 * 0.2, 10));
    checks.report("after 100 views: 0.96 for A, 0.95 for B; after one more miss it is B's turn",
                  near(upper_end({70, 42}, 100), 0.96, 5e-3) && near(upper_end({30, 12}, 100), 0.95, 5e-3) &&
                      upper_end({70, 42}, 100) > upper_end({30, 12}, 100) &&
                      upper_end({71, 42}, 101) < upper_end({30, 12}, 101));
    checks.report("exploring 5% of the views at 30% less costs 1.5%", near(0.05 * 0.3, 0.015));

    checks.section("6. Games and auctions");
    checks.report("the table of the small example",
                  near(second_price_gain(2, 1, 0.5), 1.5) && near(second_price_gain(2, 1, 1.5), 0) &&
                      near(second_price_gain(2, 2, 1.5), 0.5) && near(second_price_gain(2, 3, 2.5), -0.5) &&
                      near(second_price_gain(2, 2, 2.5), 0));
    bool dominant = true;
    for (int i = 0; i < 200000; ++i) {
        const double v = rng.uniform(0, 5), bid = rng.uniform(0, 8), c = rng.uniform(0, 8);
        dominant &= second_price_gain(v, v, c) >= second_price_gain(v, bid, c) &&
                    near(second_price_gain(v, v, c), std::max(v - c, 0.0));
    }
    checks.report("no other bid is ever better than the honest one (200,000 random auctions)", dominant);
    const auto best_first_price = [](int rivals, double value) {  // rivals: values up to 4, each bids (n - 1)/n of it
        const double part = static_cast<double>(rivals) / (rivals + 1);
        double bid = 0, most = -1;
        for (double x = 0; x <= value; x += 0.001)
            if (const double g = std::pow(std::min(1.0, x / (4 * part)), rivals) * (value - x); g > most) {
                most = g;
                bid = x;
            }
        return bid;
    };
    checks.report("first price: the best answer to 'half' is half; with 3 rivals 3/4",
                  near(best_first_price(1, 2), 1, 2e-3) && near(best_first_price(3, 2), 1.5, 2e-3) &&
                      near(best_first_price(1, 3.2), 1.6, 2e-3));
    double first = 0, second = 0, with_reserve = 0, best_reserve = 0, best_income = 0;
    const int rounds = 400000;
    std::vector<std::pair<double, double>> pairs;
    for (int i = 0; i < rounds; ++i) pairs.emplace_back(rng.random(), rng.random());
    for (const auto& [x, y] : pairs) {
        first += 4 * std::max(x, y) / 2 / rounds;
        second += 4 * std::min(x, y) / rounds;
    }
    checks.report("the seller gets 1.33 dollars with both rules",
                  near(first, 4.0 / 3, 0.01) && near(second, 4.0 / 3, 0.01), f("{:.3f} and {:.3f}", first, second));
    for (double r = 0; r <= 1; r += 0.05) {
        double income = 0;
        for (const auto& [x, y] : pairs) income += std::max(x, y) >= r ? std::max(r, std::min(x, y)) / rounds : 0;
        if (income > best_income) {
            best_income = income;
            best_reserve = r;
        }
        if (near(r, 0)) with_reserve = income;
    }
    checks.report(
        "reserve price for two bidders: best at 1/2, 0.42 instead of 0.33",
        near(best_reserve, 0.5, 0.051) && near(best_income, 5.0 / 12, 2e-3) && near(with_reserve, 1.0 / 3, 2e-3),
        f("{:.2f}: {:.3f}, without {:.3f}", best_reserve, best_income, with_reserve));
    double alone = 0, alone_at = 0;
    for (double r = 0; r <= 1; r += 0.01)
        if (r * (1 - r) > alone) {
            alone = r * (1 - r);
            alone_at = r;
        }
    checks.report("one bidder: r(1 − r) is largest at 1/2", near(alone_at, 0.5, 1e-9));
    const std::vector<Ad> ads = {{"A", 2, 0.05}, {"B", 3, 0.03}, {"C", 1, 0.04}};
    const std::vector<double> gsp = gsp_prices(ads, 2), vcg = vcg_prices(ads, {1, 0.5});
    checks.report("scores 0.100, 0.090, 0.040; GSP 1.80 and 1.33; VCG 1.30 and 1.33",
                  near(ads[0].score(), 0.1) && near(ads[1].score(), 0.09) && near(ads[2].score(), 0.04) &&
                      near(gsp[0], 1.8) && near(gsp[1], 1.33, 5e-3) && near(vcg[0], 1.3) && near(vcg[1], 1.33, 5e-3));
    checks.report("VCG: 0.110 without A, 0.045 with A, 0.065 per page; B: 0.020 / 0.015",
                  near(0.09 + 0.5 * 0.04, 0.110) && near(0.5 * 0.09, 0.045) && near(0.065 / 0.05, 1.3) &&
                      near(0.5 * 0.04, 0.020) && near(0.5 * 0.03, 0.015) && near(0.020 / 0.015, vcg[1]));
    checks.report("with one place both are the second price", near(gsp_prices(ads, 1)[0], vcg_prices(ads, {1})[0]));
    checks.report("GSP rewards a lie: 0.010 for the first place, 0.030 for the second",
                  near(0.05 * (2 - gsp[0]), 0.010) && near(0.05 * 0.5 * (2 - 0.04 / 0.05), 0.030));
    bool truthful = true;
    for (int i = 0; i < 20000; ++i) {  // VCG: does any other bid of ad 0 bring more than the honest one?
        std::vector<Ad> field(4);
        for (Ad& x : field) {
            x.bid = rng.uniform(0.1, 4);
            x.click = rng.uniform(0.01, 0.1);
        }
        field[0].name = "me";
        const double value = field[0].bid;
        const auto gain = [&](double bid) {
            std::vector<Ad> all = field;
            all[0].bid = bid;
            std::sort(all.begin(), all.end(), [](const Ad& x, const Ad& y) { return x.score() > y.score(); });
            const std::vector<double> price = vcg_prices(all, {1, 0.5});
            for (std::size_t k = 0; k < 2; ++k)
                if (all[k].name == "me") return all[k].click * (k == 0 ? 1 : 0.5) * (value - price[k]);
            return 0.0;
        };
        truthful &= gain(value) >= gain(rng.uniform(0.1, 6)) - 1e-12;
    }
    checks.report("VCG with two places: honesty is never worse (20,000 random auctions)", truthful);
    const std::vector<std::pair<int, int>> buyers = {{101, 300}, {100, 200}, {99, 400}},
                                           sellers = {{98, 200}, {99, 250}, {100, 300}};
    std::vector<int> volume;
    for (int p = 98; p <= 101; ++p) {
        int demand = 0, supply = 0;
        for (const auto& [most, n] : buyers) demand += most >= p ? n : 0;
        for (const auto& [least, n] : sellers) supply += least <= p ? n : 0;
        volume.push_back(std::min(demand, supply));
    }
    checks.report("opening price: 200, 450, 500, 300 shares at 98, 99, 100, 101",
                  volume == std::vector<int>{200, 450, 500, 300});
    const auto drf =
        [](double cpu,
           double memory) {  // tasks of the user who asks for (cpu, memory) next to one who needs (1, 4); 9 CPUs, 18 GB
            const double mine = std::max(cpu / 9, memory / 18), his = std::max(1.0 / 9, 4.0 / 18);
            const double s =
                std::min(9 / (cpu / mine + 1 / his),
                         18 / (memory / mine + 4 / his));  // the equal share at which the first resource runs out
            return s / mine;
        };
    checks.report("fair sharing: 2 tasks with the truth, 1.5 with the lie", near(drf(3, 1), 2) && near(drf(4, 1), 1.5));
    bool no_gain = true;
    for (double cpu = 0.25; cpu <= 9; cpu += 0.25)
        for (double gb = 0.25; gb <= 18; gb += 0.25) {
            const double claimed = drf(cpu, gb);
            no_gain &= std::min(claimed * cpu / 3, claimed * gb / 1) <=
                       2 + 1e-9;  // what he can really run with the CPUs and the memory that he gets
        }
    checks.report("no other claim lets him run more real tasks (2,592 lies)", no_gain);
    checks.report("Shapley: 35 and 25 points, together 60",
                  near(((30 - 10) + (70 - 20)) / 2.0, 35) && near(((70 - 30) + (20 - 10)) / 2.0, 25) && 70 - 10 == 60);
    checks.report("first price, values up to 10, yours is 6: bid 3, win 60%, gain 1.80",
                  near(0.6 * (6 - 3), 1.8) && near(second_price_gain(5, 5, 4), 1) &&
                      near(second_price_gain(5, 5, 6), 0) && near(second_price_gain(5, 7, 6), -1));

    checks.section("7. Mixed practice");
    checks.report("1 and 2: 5%, and three GPUs",
                  near(threshold(50, 950), 0.05) && near(threshold(3, 7), 0.3) && 0.35 > 0.3 && 0.10 < 0.3);
    checks.report("3: waiting costs 16 minutes, the turning point is 5/6",
                  near(10 + 0.1 * 60, 16) && near(10 + 60 * 5 / 6.0, 60));
    const double flagged = 95 / (95 + 999.0), rare = 95 / (95 + 99.9);
    checks.report("4: 0.087 < 0.17 < 0.49",
                  near(flagged, 0.087, 5e-4) && near(threshold(1, 5), 0.17, 5e-3) && near(rare, 0.49, 5e-3));
    checks.report("6: 3 dollars per click, 2.40 with a wrong probability, 20% less",
                  near(gsp_prices({{"X", 4, 0.02}, {"Y", 1.5, 0.04}}, 1)[0], 3) &&
                      near(gsp_prices({{"X", 4, 0.025}, {"Y", 1.5, 0.04}}, 1)[0], 2.4) && near(2.4 / 3, 0.8));
    checks.report("7: first B, then C (0.55, 0.49, 0.57)",
                  upper_end({100, 26}, 300) > std::max(upper_end({100, 20}, 300), upper_end({100, 22}, 300)) &&
                      near(upper_end({100, 20}, 400), 0.55, 5e-3) && near(upper_end({200, 50}, 400), 0.49, 6e-3) &&
                      near(upper_end({100, 22}, 400), 0.57, 5e-3));
    checks.report("8: 6.2 times on average, one chance in 10,000",
                  near(std::pow(1.2, 10), 6.2, 0.02) && near(std::pow(0.4, 10), 0.0001, 1e-5));
    checks.report("10: 1,165 servers, 1,083 with the better forecast",
                  near(threshold(19, 1), 0.95) && near(normal_quantile(0.95), 1.645, 1e-3) &&
                      std::ceil(1000 + 164.5) == 1165 && std::ceil(1000 + 1.645 * 50) == 1083);
    checks.report("the debt in the price example: 60,000 a month pays back in month 14",
                  std::ceil(paid_back(39250, 60000)) == 14);
    return checks.finish();
}
