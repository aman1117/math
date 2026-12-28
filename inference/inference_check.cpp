/// Checks every formula and every number of inference/README.md: by hand, by listing all cases, or by
/// playing worlds in which the truth is known. If the text says it, this program computes it.
#include <array>
#include <bit>
#include <map>

#include "common/check.hpp"
#include "inference/worlds.hpp"

using namespace lab;
using namespace inference;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
double sum(const Values& v) { return total(v); }

/// All results of n tosses, as numbers whose bits are the heads.
template <class F>
int count_results(int n, F accept) {
    int c = 0;
    for (unsigned r = 0; r < 1u << n; ++r) c += accept(r);
    return c;
}
/// How many of the first k tosses show the side that is more frequent among them?
int most_equal(unsigned result, int k) {
    const int heads = std::popcount(result & ((1u << k) - 1));
    return std::max(heads, k - heads);
}

/// The value of |t| that a t-test with n pairs passes in 5% of all cases.
double t_limit(int n) {
    double lo = 0, hi = 50;
    for (int i = 0; i < 100; ++i) {
        const double middle = (lo + hi) / 2;
        (t_two_sided(middle, n - 1) > 0.05 ? lo : hi) = middle;
    }
    return hi;
}

void tests_and_p_values(Checks& checks, Generator& rng) {
    checks.section("1. Tests and p-values");
    checks.report("quick test: 20% of 400 people, standard error 2 points", near(std::sqrt(0.2 * 0.8 / 400), 0.02));
    checks.report("three seeds: 2 of 8 results are clean, 25%",
                  count_results(3, [](unsigned r) { return most_equal(r, 3) == 3; }) == 2);
    const int extreme = count_results(10, [](unsigned r) { return most_equal(r, 10) >= 9; });
    checks.report("ten seeds: 22 of 1,024 results are as extreme as 9 of 10, p = 2.1%",
                  extreme == 22 && near(coin_test(9, 10), 22 / 1024.0) && near(22 / 1024.0, 0.021, 5e-4));

    const Values gains = {3, 2, 4, -1, 2};
    checks.report("flipping the signs of 3, 2, 4, −1, 2: 4 of 32 patterns, 12.5%",
                  near(sum(gains), 10) && near(sign_flip_test(gains), 4 / 32.0));
    const double drawn = sign_flip_test(gains, 10000, rng);
    checks.report("10,000 random patterns agree", near(drawn, 0.125, 0.015), f("{:.1%}", drawn));
    checks.report("z = 1, 1.64, 1.96, 2.58, 3.29 give 32%, 10%, 5%, 1%, 0.1%",
                  near(two_sided(1), 0.32, 5e-3) && near(two_sided(1.64), 0.10, 2e-3) &&
                      near(two_sided(1.96), 0.05, 1e-4) && near(two_sided(2.58), 0.01, 2e-4) &&
                      near(two_sided(3.29), 0.001, 1e-5));

    bool promise = true;
    for (double u = 0.002; u < 1; u += 0.002)
        promise &= count_results(10, [&](unsigned r) { return coin_test(most_equal(r, 10), 10) <= u; }) <= u * 1024;
    checks.report("no effect: p ≤ u in at most a share u of all 1,024 results, for every u", promise);
    checks.report("ties: ten tosses have a p-value below 5% in only 2.1% of all cases, because 8 of 10 has 11%",
                  near(count_results(10, [](unsigned r) { return coin_test(most_equal(r, 10), 10) <= 0.05; }) / 1024.0,
                       0.021, 5e-4) &&
                      near(coin_test(8, 10), 0.11, 2e-3));
    int alarms = 0, high = 0;
    const int tests = 4000;
    for (int t = 0; t < tests; ++t) {
        const double p = sign_flip_test(rng.standard_normal(9));
        alarms += p <= 0.05;
        high += p > 0.9;
    }
    checks.report(
        "A/A tests with nine pairs: about 5% are significant, and p-values above 0.9 are just as common per width",
        near(alarms / 4000.0, 0.05, 0.012) && near(high / 4000.0, 0.1, 0.015),
        f("{:.1%} and {:.1%}", alarms / 4000.0, high / 4000.0));
    checks.report("6 of 6: 3.1%, and five pairs never get below 6.3%",
                  near(coin_test(6, 6), 2 / 64.0) && near(coin_test(5, 5), 2 / 32.0) && near(2 / 32.0, 0.063, 6e-4));
}

void sample_size(Checks& checks, Generator& rng) {
    checks.section("2. Errors, power and sample size");
    checks.report("50 runs with σ = 5 ms: standard error 1 ms, a gain of 2 ms is found in 52%",
                  near(std::sqrt(2 * 25 / 50.0), 1) && near(power_of(2), 0.52, 5e-3), f("{:.1%}", power_of(2)));
    checks.report("80% of a bell curve lie above −0.84, and 1.96 + 0.84 = 2.8",
                  near(normal_cdf(0.84), 0.8, 1e-3) && near(normal_quantile(0.975), 1.96, 1e-4));
    checks.report("98 runs per version find 2 ms, 392 find 1 ms, 25 are enough with half the noise",
                  std::round(needed_per_group(5, 2)) == 98 && std::round(needed_per_group(5, 1)) == 392 &&
                      near(needed_per_group(2.5, 2), 24.5, 0.05) && near(50 / std::pow(2 / 2.8, 2), 98));
    int found = 0;
    const int tests = 6000;
    for (int t = 0; t < tests; ++t) found += compare_means(rng.normal(100, 5, 98), rng.normal(98, 5, 98)).p() < 0.05;
    checks.report("simulated: 98 runs find it in 80% of the tests", near(static_cast<double>(found) / tests, 0.8, 0.02),
                  f("{:.1%}", static_cast<double>(found) / tests));
    checks.report("the factor is 15.7, and 7.85 with one uncertain side",
                  near(2 * planning_factor(), 15.7, 5e-3) && near(planning_factor(), 7.85, 5e-3));
    checks.report("5.00% → 5.05%: 3.0 million visitors per group",
                  near(needed_per_group(std::sqrt(0.0475), 0.0005) / 1e6, 3.0, 0.03));
    checks.report("70% ± 2 points: 2,017 questions", std::ceil(1.96 * 1.96 * 0.21 / 0.0004) == 2017);
    checks.report("canary with 0.2% instead of 0.1% errors: 15,700 requests",
                  near(needed_values(std::sqrt(0.002 * 0.998), 0.001), 15700, 50));
    checks.report("disagreement on 10%: 80 questions for 10 points, 870 for 3 points; on 20% twice as many",
                  near(needed_values(std::sqrt(0.1), 0.1), 80, 2) &&
                      near(needed_values(std::sqrt(0.1), 0.03), 870, 5) &&
                      near(needed_values(std::sqrt(0.2), 0.03), 2 * needed_values(std::sqrt(0.1), 0.03)));
    checks.report("100 of 1,000 ideas work: 45 of 125 wins are false (36%), with 30% power 45 of 75 (60%)",
                  near(900 * 0.05, 45) && near(45 / 125.0, 0.36) && near(45 / 75.0, 0.6));
}

void two_groups(Checks& checks, Generator& rng) {
    checks.section("3. Comparing two groups");
    const Comparison shop = compare_shares(30, 200, 50, 200);
    checks.report(
        "15% against 25%: 10 points, standard error 4 points, z = 2.5, p = 1.2%",
        near(shop.difference, 0.1) && near(shop.se, 0.04) && near(shop.z(), 2.5) && near(shop.p(), 0.012, 5e-4));
    checks.report("the error bar with the variance of each group: 10 ± 7.8 points",
                  near(196 * std::sqrt(0.15 * 0.85 / 200 + 0.25 * 0.75 / 200), 7.8, 0.03));
    const Comparison canary = compare_shares(2, 623, 7, 186);
    checks.report("7 of 186 against 2 of 623: 3.8%, 0.3%, z = 3.9, p = 0.009%",
                  near(7 / 186.0, 0.038, 5e-4) && near(2 / 623.0, 0.003, 3e-4) && near(canary.z(), 3.9, 0.05) &&
                      near(canary.p(), 9e-5, 5e-6));
    const double share = 186 / 809.0, exact = binomial(9, 7, share) + binomial(9, 8, share) + binomial(9, 9, share);
    checks.report("counted exactly: 23%, 7 or more of 9 in 0.08% of all cases, nine times as much",
                  near(share, 0.23, 5e-4) && near(exact, 0.0008, 5e-5) && near(exact / canary.p(), 9, 0.3),
                  f("{:.3%}", exact));
    checks.report("the other side: even 0 of 9 happens in 10% of all cases", near(binomial(9, 0, share), 0.10, 5e-3),
                  f("{:.1%}", binomial(9, 0, share)));
    checks.report("limits of the t-test: 4.30, 2.78, 2.26 and 2.05 for 3, 5, 10 and 30 pairs",
                  near(t_limit(3), 4.30, 5e-3) && near(t_limit(5), 2.78, 5e-3) && near(t_limit(10), 2.26, 5e-3) &&
                      near(t_limit(30), 2.05, 6e-3));

    const Comparison seeds = compare_pairs({0.924, 0.878, 0.890}, {0.953, 0.938, 1.006});
    checks.report("three seeds of llama, 0.029, 0.060 and 0.116 better: 2.7 standard errors, p about 11.5%",
                  near(seeds.z(), 2.7, 0.03) && near(t_two_sided(seeds.z(), 2), 0.115, 5e-4),
                  f("{:.2f}, {:.3f}", seeds.z(), t_two_sided(seeds.z(), 2)));

    const Comparison scores = compare_shares(31, 50, 39, 50);
    checks.report("31 against 39 of 50 as two groups: z = 1.75, p = 8%",
                  near(scores.z(), 1.75, 5e-3) && near(scores.p(), 0.08, 1e-3));
    checks.report("the same data as pairs: 1 against 9, p = 2.1%", near(mcnemar(1, 9), 22 / 1024.0));
    int spread = 0;
    for (unsigned r = 0; r < 1024; ++r) spread += static_cast<int>(std::pow(2 * std::popcount(r) - 10, 2));
    checks.report("the sum of 10 tosses with ±1 has the variance 10", spread == 10 * 1024);
    checks.report("20 against 5: z = 3, p = 0.3%, exactly 0.4%; the gain is 5 points",
                  near((20 - 5) / std::sqrt(25), 3) && near(two_sided(3), 0.003, 5e-4) &&
                      near(mcnemar(5, 20), 0.004, 5e-4) && near(15 / 300.0, 0.05));
    const Found at_500 = how_often_found({}, 500, 3000, rng), at_950 = how_often_found({}, 950, 3000, rng);
    checks.report("picture: 500 questions are enough for the pairs, the two scores need about 950",
                  near(at_500.as_pairs, 0.8, 0.03) && at_500.as_groups < 0.45 && near(at_950.as_groups, 0.8, 0.03),
                  f("{:.0%}, {:.0%}, {:.0%}", at_500.as_pairs, at_500.as_groups, at_950.as_groups));

    const Values views = {2, 2, 10, 10}, clicks = {0, 0, 1, 5};
    checks.report("24 views, 6 clicks: 8.8 points as views, 12.5 points as users",
                  near(std::sqrt(0.25 * 0.75 / 24), 0.088, 5e-4) && near(ratio_se(clicks, views), 0.125));
    // The formula with single page views, and the delta method: variance of clicks - ratio * views, over (users *
    // average views)^2.
    double inside = 0, spread_of_users = 0;
    for (std::size_t u = 0; u < 4; ++u) {
        double user = 0;
        for (int v = 0; v < static_cast<int>(views[u]); ++v) user += (v < static_cast<int>(clicks[u]) ? 1 : 0) - 0.25;
        inside += user * user;
        spread_of_users += std::pow(clicks[u] - 0.25 * views[u], 2) / 4;
    }
    checks.report("adding up single views gives the same, and so does the delta method",
                  near(std::sqrt(inside) / 24, 0.125) && near(std::sqrt(spread_of_users / 4) / 6, 0.125));
    int naive = 0, honest = 0;
    const int tests = 1500;
    for (int t = 0; t < tests; ++t) {  // two equal versions; one user in five loves to click and to browse
        double rate[2], wrong[2], right[2];
        for (int g = 0; g < 2; ++g) {
            Values n, c;
            for (int u = 0; u < 400; ++u) {
                const bool fan = rng.random() < 0.2;
                n.push_back(1 + static_cast<double>(rng.poisson(fan ? 8.5 : 1.5)));
                c.push_back(static_cast<double>(rng.binomial(static_cast<i64>(n.back()), fan ? 0.3 : 0.03)));
            }
            rate[g] = sum(c) / sum(n);
            wrong[g] = rate[g] * (1 - rate[g]) / sum(n);
            right[g] = std::pow(ratio_se(c, n), 2);
        }
        naive += std::abs(rate[1] - rate[0]) > 1.96 * std::sqrt(wrong[0] + wrong[1]);
        honest += std::abs(rate[1] - rate[0]) > 1.96 * std::sqrt(right[0] + right[1]);
    }
    checks.report("two equal versions, users with habits: far more than 5% false alarms per view, 5% per user",
                  naive > 0.12 * tests && near(static_cast<double>(honest) / tests, 0.05, 0.02),
                  f("{:.1%} and {:.1%}", static_cast<double>(naive) / tests, static_cast<double>(honest) / tests));
}

void less_noise(Checks& checks, Generator& rng) {
    checks.section("4. Less noise");
    const Values x = {1, 3, 5, 7}, y = {2, 3, 6, 7};
    const double theta = best_theta(x, y), rho2 = std::pow(correlation(x, y), 2);
    const Values left = adjusted(y, x, theta), wanted = {4.7, 3.9, 5.1, 4.3}, minus_x = {1, 0, 1, 0};
    bool table = near(theta, 0.9) && near(average(left), 4.5) && near(average(y), 4.5) && near(variance(x), 5) &&
                 near(variance(y), 4.25) && near(variance(minus_x), 0.25) && near(variance(left), 0.20);
    for (std::size_t i = 0; i < 4; ++i) table &= near(left[i], wanted[i]) && near(y[i] - x[i], minus_x[i]);
    checks.report("the table: θ = 0.9, variances 5, 4.25, 0.25 and 0.20, the average stays 4.5", table);
    checks.report("ρ² = 0.953, and 0.047 · 4.25 = 0.20: 21 times less",
                  near(rho2, 0.953, 5e-4) && near((1 - rho2) * 4.25, 0.20) && near(4.25 / 0.2, 21, 0.3));
    bool parabola = true;
    for (double t = -1; t < 3; t += 0.1)
        parabola &= near(4.25 - 9 * t + 5 * t * t, 5 * std::pow(t - 0.9, 2) + 0.2) &&
                    near(variance(adjusted(y, x, t)), 4.25 - 9 * t + 5 * t * t);
    checks.report("4.25 − 9θ + 5θ² = 5(θ − 0.9)² + 0.20 is the variance for every θ", parabola);
    checks.report(
        "ρ = 0.7 leaves 51%: 3 million become 1.5 million; ρ = 0.5 leaves 75%; a tenth needs ρ = 0.95",
        near(1 - 0.49, 0.51) && near(3 * 0.51, 1.5, 0.04) && near(1 - 0.25, 0.75) && near(std::sqrt(0.9), 0.95, 2e-3));
    checks.report("pairs with ρ = 0.74: 26% of the variance, half the error bar",
                  near(1 - 0.74, 0.26) && near(std::sqrt(0.26), 0.5, 0.01));

    Values plain, better,
        alone;  // the measured effect of 2,000 simulated A/B tests with 50 users per group and a true effect of 0.3
    for (int t = 0; t < 2000; ++t) {
        Values before, after;
        for (int u = 0; u < 100; ++u) {
            const double habit = rng.standard_normal();
            before.push_back(habit);
            after.push_back(0.7 * habit + std::sqrt(0.51) * rng.standard_normal() + (u < 50 ? 0.3 : 0));
        }
        const Values corrected = adjusted(after, before, best_theta(before, after));
        const auto effect = [](const Values& v) {
            return average(Values(v.begin(), v.begin() + 50)) - average(Values(v.begin() + 50, v.end()));
        };
        plain.push_back(effect(after));
        better.push_back(effect(corrected));
        const auto group = [](const Values& v, int g) { return Values(v.begin() + 50 * g, v.begin() + 50 * (g + 1)); };
        const double theta_of_both = best_theta(before, after);
        alone.push_back(average(adjusted(group(after, 0), group(before, 0), theta_of_both)) -
                        average(adjusted(group(after, 1), group(before, 1), theta_of_both)));
    }
    checks.report("simulated A/B tests with ρ = 0.7: the effect stays 0.3, about half of the variance is left",
                  near(average(better), 0.3, 0.015) && near(variance(better) / variance(plain), 0.51, 0.06),
                  f("{:.3f}, {:.0%}", average(better), variance(better) / variance(plain)));

    double moved = 0;
    for (std::size_t i = 0; i < plain.size(); ++i) moved = worse(moved, std::abs(alone[i] - plain[i]));
    checks.report(
        "with the average of each group alone nothing changes, but the error bar is √0.51 times as long: 16% false "
        "alarms",
        moved < 1e-12 && near(two_sided(1.96 * std::sqrt(0.51)), 0.16, 5e-3),
        f("{:.1%}", two_sided(1.96 * std::sqrt(0.51))));

    Values two;
    for (const double a : {10.0, 60.0})
        for (const double b : {10.0, 60.0}) two.push_back((a + b) / 2);
    checks.report("two random requests average 10, 35, 35 or 60 ms", two == Values{10, 35, 35, 60});
    Values luck, fixed;
    for (int s = 0; s < 20000; ++s) {
        double a = 0, b = 0;
        for (int i = 0; i < 20; ++i) {
            a += (rng.random() < 0.5 ? rng.normal(10, 2) : rng.normal(60, 5)) / 20;
            b += (i % 2 ? rng.normal(10, 2) : rng.normal(60, 5)) / 20;
        }
        luck.push_back(a);
        fixed.push_back(b);
    }
    checks.report(
        "fixed shares keep only the part inside the groups: 35 ± 5.65 and 35 ± 0.85 ms",
        near(std_dev(luck), std::sqrt((14.5 + 625) / 20), 0.1) && near(std_dev(fixed), std::sqrt(14.5 / 20), 0.02),
        f("{:.2f}, {:.2f}", std_dev(luck), std_dev(fixed)));
    const double rate = 0.01 * 0.047 + 0.99 * 0.00003, high = 0.01 * std::sqrt(0.047 * 0.953),
                 low = 0.99 * std::sqrt(0.00003 * 0.99997);
    checks.report(
        "26,000 + 65,000 labels are as precise as 800,000",
        near(std::sqrt(high * high / 26000 + low * low / 65000) / std::sqrt(rate * (1 - rate) / 800000), 1, 0.01));
    checks.report("their numbers are proportional to share · standard deviation",
                  near(high / (high + low), 26.0 / 91, 0.01));
    checks.report("2 → 4 visits of 1 dollar each: subtract what the visits predict, and the effect is gone",
                  near((4 - 2) * 1.0, 2) && near((4 - 1.0 * 4) - (2 - 1.0 * 2), 0));
}

void chi_squares(Checks& checks, Generator& rng) {
    checks.section("5. Chi-square");
    checks.report("12, 8, 9, 11 → 1.0 and 25, 5, 5, 5 → 30",
                  near(chi_square({12, 8, 9, 11}), 1) && near(chi_square({25, 5, 5, 5}), 30));
    const auto throws = [&](int keys, const Values& shares, int runs) {
        Values out, expected;
        for (const double p : shares) expected.push_back(keys * p);
        for (int r = 0; r < runs; ++r) {
            Values seen(shares.size(), 0.0);
            for (int k = 0; k < keys; ++k) {
                double u = rng.random();
                std::size_t g = 0;
                while (g + 1 < shares.size() && u >= shares[g]) u -= shares[g++];
                ++seen[g];
            }
            out.push_back(chi_square(seen, expected));
        }
        return out;
    };
    const Values fair = throws(40, Values(4, 0.25), 40000), uneven = throws(60, {0.1, 0.2, 0.3, 0.4}, 20000);
    const auto above = [](const Values& v, double limit) {
        return static_cast<double>(std::count_if(v.begin(), v.end(), [&](double s) { return s > limit; })) /
               static_cast<double>(v.size());
    };
    checks.report("40 keys on 4 servers: 3 on average, few above 7.8",
                  near(average(fair), 3, 0.05) && near(above(fair, 7.815), 0.045, 0.01),
                  f("{:.2f}, {:.1%}", average(fair), above(fair, 7.815)));
    checks.report("groups of different size: also 3 on average", near(average(uneven), 3, 0.06),
                  f("{:.2f}", average(uneven)));
    const std::vector<std::array<double, 4>> limits = {{1, 3.84, 6.63, 10.83},
                                                       {3, 7.81, 11.34, 16.27},
                                                       {9, 16.9, 21.7, 27.9},
                                                       {99, 123, 135, 148},
                                                       {255, 293, 310, 331}};
    bool table = true;
    for (const auto& [df, five, one, tenth] : limits) {
        const double rounding = df < 5 ? 0.0055 : df < 50 ? 0.055 : 0.55;
        table &= near(chi_square_limit(df, 0.05), five, rounding) && near(chi_square_limit(df, 0.01), one, rounding) &&
                 near(chi_square_limit(df, 0.001), tenth, rounding);
    }
    checks.report("the table of limits", table);
    const Values hundred = throws(1000, Values(100, 0.01), 3000);
    checks.report("100 groups: 99 ± 14", near(average(hundred), 99, 1) && near(std_dev(hundred), 14, 0.7),
                  f("{:.1f} ± {:.1f}", average(hundred), std_dev(hundred)));
    const double split = chi_square({1000000, 990000});
    checks.report("1,000,000 against 990,000: 50.25%, chi-square 50.3, 7.1 standard deviations",
                  near(1000 / 1990.0, 0.5025, 5e-5) && near(split, 50.3, 0.06) &&
                      near(5000 / std::sqrt(1990000 / 4.0), 7.1, 0.02) && near(std::sqrt(split), 7.1, 0.02));
    bool squares = true;
    for (int t = 0; t < 200; ++t) {
        const double n = 1000, p = rng.uniform(0.05, 0.95), a = static_cast<double>(rng.binomial(1000, p));
        squares &= near(chi_square({a, n - a}, {n * p, n * (1 - p)}), std::pow(a - n * p, 2) / (n * p * (1 - p)), 1e-9);
    }
    checks.report("two groups: chi-square is the squared z-score (200 random splits)",
                  squares && near(1.96 * 1.96, 3.84, 2e-3));
    checks.report("2 million users: a fair split stays within 0.1 points (3 standard deviations)",
                  near(3 * 100 * 0.5 / std::sqrt(2e6), 0.1, 0.01));
    const double cells = chi_square({60, 40, 40, 60}, {50, 50, 50, 50});
    checks.report("two experiments, 60/40/40/60 users: chi-square 8, p = 0.5%",
                  near(cells, 8) && near(chi2_sf(cells, 1), 0.005, 5e-4));
    checks.report(
        "McNemar's quick version for 1 and 9: 6.4, or 4.9 with p = 2.7%",
        near(chi_square({1, 9}), 6.4) && near(std::pow(8 - 1, 2) / 10, 4.9) && near(chi2_sf(4.9, 1), 0.027, 5e-4));
    int far = 0;
    const int lists = 20000;
    for (int t = 0; t < lists; ++t) {
        Values p = rng.random(120);
        std::sort(p.begin(), p.end());
        double distance = 0;
        for (std::size_t i = 0; i < 120; ++i)
            distance = worse(distance, static_cast<double>(i + 1) / 120 - p[i], p[i] - static_cast<double>(i) / 120);
        far += distance > 0.149;
    }
    checks.report("Kolmogorov–Smirnov, 120 values: the limit 0.149 is passed in 1%",
                  near(1.63 / std::sqrt(120), 0.149, 5e-4) && near(static_cast<double>(far) / lists, 0.01, 0.003),
                  f("{:.2%}", static_cast<double>(far) / lists));
    checks.report("51,000 against 49,000: 40 = 6.3²", near(chi_square({51000, 49000}), 40) &&
                                                          near(std::sqrt(100000 / 4.0), 158, 0.2) &&
                                                          near(1000 / std::sqrt(100000 / 4.0), 6.3, 0.03));
}

void many_tests(Checks& checks, Generator& rng) {
    checks.section("6. Many tests at once");
    checks.report("20 independent tests: 0.95^20 = 36% stay quiet, 64% do not; 66 independent tests: 97%",
                  near(std::pow(0.95, 20), 0.36, 2e-3) && near(1 - std::pow(0.95, 20), 0.64, 2e-3) &&
                      near(1 - std::pow(0.95, 66), 0.97, 5e-3));
    int against_one = 0, all_pairs = 0;
    for (int t = 0; t < 40000; ++t) {  // the measured scores of equally good models, all with the same noise
        const Values score = rng.standard_normal(21);
        const auto significant = [&](std::size_t a, std::size_t b) {
            return std::abs(score[a] - score[b]) / std::numbers::sqrt2 > 1.96;
        };
        bool one = false, pair = false;
        for (std::size_t i = 1; i <= 20; ++i) one |= significant(0, i);
        for (std::size_t i = 0; i < 12; ++i)
            for (std::size_t j = 0; j < i; ++j) pair |= significant(i, j);
        against_one += one;
        all_pairs += pair;
    }
    checks.report("tests that share data: 42% for 20 prompts against the same old one, 72% for all pairs of 12 models",
                  near(against_one / 40000.0, 0.42, 0.01) && near(all_pairs / 40000.0, 0.72, 0.01),
                  f("{:.1%}, {:.1%}", against_one / 40000.0, all_pairs / 40000.0));
    const auto wins = [](const Values& p, Rule rule) {
        const std::vector<bool> a = accepted(p, rule);
        return static_cast<int>(std::count(a.begin(), a.end(), true));
    };
    const Values four = {0.010, 0.015, 0.030, 0.200};
    checks.report(
        "the four p-values: Bonferroni accepts 1, Holm 2, Benjamini–Hochberg 3",
        wins(four, Rule::bonferroni) == 1 && wins(four, Rule::holm) == 2 && wins(four, Rule::benjamini_hochberg) == 3);
    checks.report(
        "their limits: 0.0125, 0.0167, 0.0250, 0.0375, 0.0500",
        near(0.05 / 4, 0.0125) && near(0.05 / 3, 0.0167, 5e-5) && near(0.05 / 2, 0.025) && near(3 * 0.05 / 4, 0.0375));
    Generator example(193);
    const Values card = Scorecard{}.draw(example);
    checks.report("the picture: 5, 2, 3 and 4 accepted results",
                  wins(card, Rule::none) == 5 && wins(card, Rule::bonferroni) == 2 && wins(card, Rule::holm) == 3 &&
                      wins(card, Rule::benjamini_hochberg) == 4);

    const Scorecard world;
    std::vector<Quality> q;
    for (const Rule rule : {Rule::none, Rule::bonferroni, Rule::holm, Rule::benjamini_hochberg}) {
        Generator same(1);
        q.push_back(judge(world, rule, 20000, same));
    }
    checks.report("no rule: 56%, 16%, 85%", near(q[0].any_false, 0.56, 0.01) && near(q[0].false_share, 0.16, 0.01) &&
                                                near(q[0].found, 0.85, 0.01) &&
                                                near(1 - std::pow(0.95, 16), 0.56, 1e-3));
    checks.report("Bonferroni: 4%, 2%, 49%; Holm: 5%, 2%, 50%",
                  near(q[1].any_false, 0.04, 6e-3) && near(q[1].false_share, 0.02, 5e-3) &&
                      near(q[1].found, 0.49, 0.01) && near(q[2].any_false, 0.05, 6e-3) &&
                      near(q[2].false_share, 0.02, 5e-3) && near(q[2].found, 0.50, 0.01),
                  f("{:.1%} and {:.1%} any false win", q[1].any_false, q[2].any_false));
    checks.report("Benjamini–Hochberg: 14%, 4%, 63%, and 4% is q · 16/20",
                  near(q[3].any_false, 0.14, 0.01) && near(q[3].false_share, 0.05 * 16 / 20, 5e-3) &&
                      near(q[3].found, 0.63, 0.01),
                  f("{:.2%} false", q[3].false_share));

    int bonferroni = 0, holm = 0, never_less = 0;
    const int lists = 20000;
    for (int t = 0; t < lists; ++t) {  // ten tests that share half of their noise, two of them real
        const double common = rng.standard_normal();
        Values p;
        for (int i = 0; i < 10; ++i)
            p.push_back(two_sided((common + rng.standard_normal()) / std::sqrt(2.0) + (i < 2 ? 3.5 : 0)));
        const auto b = accepted(p, Rule::bonferroni), h = accepted(p, Rule::holm);
        bonferroni += std::count(b.begin() + 2, b.end(), true) > 0;
        holm += std::count(h.begin() + 2, h.end(), true) > 0;
        never_less += wins(p, Rule::holm) >= wins(p, Rule::bonferroni);
    }
    checks.report("dependent tests: both rules keep 5%, and Holm never finds less",
                  bonferroni <= 0.052 * lists && holm <= 0.052 * lists && never_less == lists,
                  f("{:.1%}, {:.1%}", bonferroni / 20000.0, holm / 20000.0));
    bool claim = true;
    for (int t = 0; t < 4000; ++t) {
        Values p = rng.random(6);
        for (double& v : p) v = std::pow(v, 3);  // many small ones
        for (std::size_t i = 0; i < p.size(); ++i) {
            Values zero = p;
            zero[i] = 0;
            const int R = wins(zero, Rule::benjamini_hochberg);
            const bool in = accepted(p, Rule::benjamini_hochberg)[i];
            claim &= in == (p[i] <= R * 0.05 / 6) && (!in || wins(p, Rule::benjamini_hochberg) == R);
        }
    }
    checks.report("step 1 of the full proof holds for 24,000 tests in random lists", claim);
    double best = 0;
    for (int t = 0; t < 40000; ++t) {
        const Values z = rng.standard_normal(20);
        best += *std::max_element(z.begin(), z.end()) / 40000;
    }
    checks.report("the best of 20 equal prompts lies 1.9 standard errors too high", near(best, 1.87, 0.02),
                  f("{:.2f}", best));
    checks.report("12 models: 66 pairs, 3.3 false wins, limit 0.00076",
                  choose(12, 2) == 66 && near(66 * 0.05, 3.3) && near(0.05 / 66, 0.00076, 5e-6));
}

void peeking(Checks& checks, Generator& rng) {
    checks.section("7. Peeking");
    const auto look = [](unsigned r, int k, int needed) { return most_equal(r, k) >= needed; };
    const int first = count_results(9, [&](unsigned r) { return look(r, 6, 6); }),
              second = count_results(9, [&](unsigned r) { return look(r, 9, 8); });
    const int both = count_results(9, [&](unsigned r) { return look(r, 6, 6) && look(r, 9, 8); }),
              any = count_results(9, [&](unsigned r) { return look(r, 6, 6) || look(r, 9, 8); });
    checks.report("of 512 results 16 pass the first look, 20 the second, 8 both, 28 at least one: 5.5%",
                  first == 16 && second == 20 && both == 8 && any == 28 && near(28 / 512.0, 0.055, 5e-4));
    checks.report("the looks alone: 3.1%, 3.9%, 3.9%", near(coin_test(6, 6), 0.031, 5e-4) &&
                                                           near(coin_test(8, 9), 0.039, 5e-4) &&
                                                           near(coin_test(10, 12), 0.039, 5e-4));
    const int three = count_results(12, [&](unsigned r) { return look(r, 6, 6) || look(r, 9, 8) || look(r, 12, 10); });
    checks.report("a third look after 12 pairs: 7.1%", near(three / 4096.0, 0.071, 5e-4), f("{:.2%}", three / 4096.0));

    const Values exact = stopped_by(same_limit(100));
    const auto after = [&](int k) { return exact[static_cast<std::size_t>(k - 1)]; };
    checks.report("1, 2, 5, 10, 20, 100 looks: 5.0%, 8.3%, 14.2%, 19.3%, 24.8%, 37.4%",
                  near(after(1), 0.05, 1e-6) && near(after(2), 0.083, 5e-4) && near(after(5), 0.142, 5e-4) &&
                      near(after(10), 0.193, 5e-4) && near(after(20), 0.248, 5e-4) && near(after(100), 0.374, 5e-4));
    checks.report("14 looks: 22%", near(after(14), 0.22, 5e-3));
    int alarms = 0;
    for (int t = 0; t < 20000; ++t) alarms += first_stop(watch(20, 0, rng), same_limit(20)) > 0;
    checks.report("20,000 simulated tests with 20 looks agree", near(alarms / 20000.0, after(20), 0.01),
                  f("{:.1%}", alarms / 20000.0));
    int quiet = 0;
    for (int t = 0; t < 40000; ++t) {  // looks at day 1, 100, 10,000, ...: 99% of the data are new each time
        double z = rng.standard_normal();
        bool alarm = std::abs(z) > 1.96;
        for (int k = 1; k < 10; ++k) {
            z = 0.1 * z + std::sqrt(0.99) * rng.standard_normal();
            alarm |= std::abs(z) > 1.96;
        }
        quiet += !alarm;
    }
    checks.report("ten looks with 99% new data each are almost ten independent tests",
                  near(quiet / 40000.0, std::pow(0.95, 10), 0.01),
                  f("{:.1%} against {:.1%}", quiet / 40000.0, std::pow(0.95, 10)));

    const Values p = pocock(5), o = obrien_fleming(5), wanted = {4.56, 3.23, 2.63, 2.28, 2.04};
    bool falling =
        near(p[0], 2.41, 5e-3) && near(stopped_by(p).back(), 0.05, 1e-6) && near(stopped_by(o).back(), 0.05, 1e-6);
    for (std::size_t k = 0; k < 5; ++k) falling &= near(o[k], wanted[k], 5e-3);
    checks.report("5 planned looks: Pocock 2.41, O'Brien–Fleming 4.56, 3.23, 2.63, 2.28, 2.04, both 5% false alarms",
                  falling);
    const double plan = std::sqrt(planning_factor());  // the effect that one look finds in 80% of all tests
    checks.report("... and their power: 71% and 79% instead of 80%",
                  near(power_of(plan), 0.80, 1e-3) && near(stopped_by(p, plan).back(), 0.71, 5e-3) &&
                      near(stopped_by(o, plan).back(), 0.79, 5e-3),
                  f("{:.1%}, {:.1%}", stopped_by(p, plan).back(), stopped_by(o, plan).back()));

    checks.report(
        "the bet: 1.5^8 = 25.6, and 9 heads and 1 tail give 19.2 dollars",
        near(std::pow(1.5, 8), 25.6, 0.05) && near(std::pow(1.5, 9) * 0.5, 19.2, 0.03) && std::pow(1.5, 7) < 20);
    double money = 0;
    int rich = 0;
    for (unsigned r = 0; r < 1u << 16; ++r) {
        double m = 1;
        for (int k = 0; k < 16 && m < 20; ++k) m *= r >> k & 1 ? 1.5 : 0.5;
        money += m / 65536;
        rich += m >= 20;
    }
    checks.report("all 65,536 games of 16 tosses, stopped at 20 dollars: the average money is still 1", near(money, 1),
                  f("{:.2%} reach 20", rich / 65536.0));
    rich = 0;
    for (int t = 0; t < 20000; ++t) {
        double m = 1;
        for (int k = 0; k < 2000 && m < 20 && m > 1e-9; ++k) m *= rng.random() < 0.5 ? 1.5 : 0.5;
        rich += m >= 20;
    }
    checks.report("games of 2,000 tosses: still at most 5% reach 20 dollars", rich <= 0.05 * 20000,
                  f("{:.1%}", rich / 20000.0));
    checks.report("the bet of ./run inference/peeking keeps 5% for 400 looks too",
                  stopped_by(betting_limits(400, 2.8)).back() < 0.05,
                  f("{:.1%}", stopped_by(betting_limits(400, 2.8)).back()));
}

void cause(Checks& checks, Generator& rng) {
    checks.section("8. Cause or coincidence");
    const Values without = {10, 10, 10, 10, 2, 2, 2, 2};
    const auto compare = [&](unsigned chosen) {  // the feature brings one more order to everybody
        double a = 0, b = 0;
        for (std::size_t i = 0; i < 8; ++i) (chosen >> i & 1 ? a : b) += without[i] + (chosen >> i & 1);
        return a / 4 - b / 4;
    };
    checks.report("three heavy users and one light one choose the feature: 9 against 4 orders",
                  near((11 + 11 + 11 + 3) / 4.0, 9) && near((10 + 2 + 2 + 2) / 4.0, 4) && near(compare(0b00010111), 5));
    std::map<double, int> seen;
    double all = 0;
    std::array<int, 8> times{};
    for (unsigned s = 0; s < 256; ++s)
        if (std::popcount(s) == 4) {
            ++seen[compare(s)];
            all += compare(s);
            for (std::size_t i = 0; i < 8; ++i) times[i] += s >> i & 1;
        }
    checks.report("70 splits: −7, −3, +1, +5, +9 occur 1, 16, 36, 16 and 1 times",
                  seen == std::map<double, int>{{-7, 1}, {-3, 16}, {1, 36}, {5, 16}, {9, 1}});
    checks.report("their average is +1, and every user is in the first group in 35 of them",
                  near(all / 70, 1) && std::all_of(times.begin(), times.end(), [](int t) { return t == 35; }));
    checks.report("averages over all users: 7 with, 6 without",
                  near((4 * 11 + 4 * 3) / 8.0, 7) && near(average(without), 6));
    double a[2] = {0, 0}, b[2] = {0, 0};
    int na = 0, nb = 0;
    const int users = 400000;
    for (int i = 0; i < users; ++i) {
        const bool heavy = i % 2 == 0;
        const double orders = heavy ? 10 : 2;
        if (rng.random() < (heavy ? 0.75 : 0.25)) {
            a[0] += orders + 1;
            ++na;
        } else
            b[0] += orders;
        if (rng.random() < 0.5) {
            a[1] += orders + 1;
            ++nb;
        } else
            b[1] += orders;
    }
    const double chosen = a[0] / na - b[0] / (users - na), random = a[1] / nb - b[1] / (users - nb);
    checks.report("400,000 users: +5 if they choose, +1 if chance chooses",
                  near(chosen, 5, 0.05) && near(random, 1, 0.05), f("{:+.2f} and {:+.2f}", chosen, random));
    checks.report("10 cars for 20 riders: 50%, then 80% against 20%, then 50%",
                  near(10 / 20.0, 0.5) && near(8 / 10.0, 0.8) && near(2 / 10.0, 0.2) && 8 + 2 == 10);

    checks.report("10 errors and 10 of 90 normal lines: 100 lines, 10% errors",
                  near(10 * 1 + 10 * (90 / 10.0), 100) && near(10 / 100.0, 0.1));
    const Values value = {4, 7, 1}, keep = {0.5, 0.2, 0.9};
    double expected = 0;
    for (unsigned s = 0; s < 8; ++s) {
        double chance = 1, estimate = 0;
        for (std::size_t i = 0; i < 3; ++i) {
            chance *= s >> i & 1 ? keep[i] : 1 - keep[i];
            estimate += s >> i & 1 ? value[i] / keep[i] : 0;
        }
        expected += chance * estimate;
    }
    checks.report("weights 1/probability are right on average: all 8 samples of three values", near(expected, 12));
    checks.report("swap: +3 and −1, on average +1",
                  near(7 + 2 - 6, 3) && near(7 - (6 + 2), -1) && near((3 - 1) / 2.0, 1));
    checks.report("the new ranking: weights 0.556 and 5, 200 clicks instead of 120",
                  near(0.5 / 0.9, 0.556, 5e-4) && near(0.5 / 0.1, 5) && near(90 * 0.5 / 0.9 + 30 * 0.5 / 0.1, 200) &&
                      near(0.5 * 90 / 900.0 + 0.5 * 30 / 100.0, 0.2));
}

void beliefs(Checks& checks, Generator& rng) {
    checks.section("9. Updating beliefs with data");
    checks.report("5.0 stars from 3 reviews → 3.96, 4.6 from 500 → 4.57",
                  near(shrunk(5, 3, 3.8, 20), 3.96, 5e-3) && near(shrunk(4.6, 500, 3.8, 20), 4.57, 5e-3) &&
                      near(20 * 3.8 + 500 * 4.6, 2376));
    const Values rates = {0.1, 0.3, 0.5, 0.7, 0.9}, likely = {0.0009, 0.0189, 0.0625, 0.1029, 0.0729},
                 after = {0.003, 0.07, 0.24, 0.40, 0.28};
    bool table = near(sum(likely), 0.2581);
    for (std::size_t i = 0; i < 5; ++i)
        table &= near(std::pow(rates[i], 3) * (1 - rates[i]), likely[i]) &&
                 near(likely[i] / 0.2581, after[i], i ? 5e-3 : 5e-4);
    checks.report("the table for 3 of 4 clicks", table);
    const Beta few = Beta{}.after(3, 1), many = Beta{}.after(30, 10);
    checks.report("67% ± 18 after 3 of 4, 74% ± 7 after 30 of 40",
                  near(few.mean(), 0.67, 5e-3) && near(few.sd(), 0.18, 5e-3) && near(many.mean(), 0.74, 5e-3) &&
                      near(many.sd(), 0.07, 5e-3));
    double area = 0, mean = 0, square = 0;
    bool product = true;
    const Beta before{2, 5}, later = before.after(4, 3);
    const double scale = later.density(0.5) / (before.density(0.5) * std::pow(0.5, 7));
    for (int i = 0; i < 100000; ++i) {
        const double x = (i + 0.5) / 100000, d = few.density(x) / 100000;
        area += d;
        mean += d * x;
        square += d * x * x;
        if (i % 1000 == 0)
            product &= near(later.density(x), scale * before.density(x) * std::pow(x, 4) * std::pow(1 - x, 3), 1e-9);
    }
    checks.report("belief before × probability of the data is again a Beta curve, with the counts added", product);
    checks.report(
        "area under the curve 1, mean a/(a+b), and the ± of the text",
        near(area, 1, 1e-6) && near(mean, few.mean(), 1e-6) && near(std::sqrt(square - mean * mean), few.sd(), 1e-6));
    std::array<int, 6> balls = {0, 1, 2, 3, 4, 5};  // place of the first ball, of the four tries and of the next ball
    int three_of_four = 0, next = 0;
    do {
        int left = 0;
        for (std::size_t i = 1; i <= 4; ++i) left += balls[i] < balls[0];
        if (left == 3) {
            ++three_of_four;
            next += balls[5] < balls[0];
        }
    } while (std::next_permutation(balls.begin(), balls.end()));
    checks.report("all 720 orders of six balls: after 3 of 4 the next one is a success in 4 of 6",
                  three_of_four > 0 && next * 6 == three_of_four * 4, f("{} of {}", next, three_of_four));

    checks.report("C = 0.92²/0.2² = 21, where 0.92 stars is the noise of one review in the invented town",
                  near(0.92 * 0.92 / 0.04, 21, 0.2) && near(std::sqrt(4 * 0.7 * 0.3), 0.92, 5e-3));
    Values truth, measured;
    for (int i = 0; i < 200000; ++i) {
        truth.push_back(rng.normal(3.8, 0.2));
        measured.push_back(truth.back() + rng.normal(0, 0.92 / std::sqrt(10)));
    }
    checks.report("the best factor for 10 reviews is n/(n + C) = 0.32, as in the lesson on less noise",
                  near(best_theta(measured, truth), 10 / (10 + 0.92 * 0.92 / 0.04), 0.01),
                  f("{:.3f}", best_theta(measured, truth)));
    checks.report("a page that changed twice in 3 days: 0.23 changes per day", near((1 + 2) / (10 + 3.0), 0.23, 1e-3));
    bool best = true;
    for (double k = 0; k <= 1; k += 0.01) best &= (1 - k) * (1 - k) * 4 + k * k * 12 >= 3 - 1e-12;
    checks.report("Kalman filter: K = 0.25, 102.5 ms, variance 3, and no other K is better",
                  near(4 / 16.0, 0.25) && near(100 + 0.25 * 10, 102.5) && near((1 - 0.25) * 4, 3) &&
                      near(0.75 * 0.75 * 4 + 0.25 * 0.25 * 12, 3) && best);
    Generator same(0);  // the town of the picture
    const Restaurants town(2000, same);
    const auto top = [&](bool pulled) {
        double q = 0;
        const auto order = town.ranking(pulled);
        for (std::size_t i = 0; i < 20; ++i) q += town.quality[order[i]] / 20;
        return q;
    };
    checks.report("2,000 restaurants: typical error 0.29 → 0.13 stars, true quality of the best 20: 3.97 → 4.24",
                  near(town.typical_error(false), 0.29, 5e-3) && near(town.typical_error(true), 0.13, 5e-3) &&
                      near(top(false), 3.97, 5e-3) && near(top(true), 4.24, 5e-3),
                  f("{:.3f} → {:.3f}, {:.2f} → {:.2f}", town.typical_error(false), town.typical_error(true), top(false),
                    top(true)));
    checks.report("new city 92%, large city 71%", near(11 / 12.0, 0.92, 5e-3) && near(149 / 210.0, 0.71, 5e-3) &&
                                                      near(shrunk(1, 2, 0.9, 10), 11 / 12.0) &&
                                                      near(shrunk(0.7, 200, 0.9, 10), 149 / 210.0));
}

void practice(Checks& checks) {
    checks.section("Mixed practice and interview check");
    const Comparison pages = compare_shares(180, 1000, 220, 1000);
    checks.report("1. standard error 1.8 points, z = 2.2, p = 2.5%",
                  near(pages.se, 0.018, 2e-4) && near(pages.z(), 2.2, 0.05) && near(pages.p(), 0.025, 5e-4));
    checks.report("2. 64 and 256 runs", near(16 * 100 / 25.0, 64) && near(16 * 100 / 6.25, 256));
    checks.report("3. 50 metrics at 1%: 39%", near(1 - std::pow(0.99, 50), 0.39, 6e-3));
    checks.report("4. 90,900 and 9,100 instead of 90/10: 9 + 81 = 90",
                  near(chi_square({90900, 9100}, {90000, 10000}), 90));
    checks.report("5. 2% of the ideas work: 16 of 65 wins are real, 25%",
                  near(20 * 0.8, 16) && near(980 * 0.05, 49) && near(16 / 65.0, 0.25, 5e-3));
    checks.report("7. 6,040 requests, 0.7% slow", 40 + 60 * 100 == 6040 && near(40 / 6040.0, 0.007, 5e-4));
    checks.report("8. 17 wins in a row with the factor 1.2",
                  near(std::log(20) / std::log(1.2), 16.4, 0.05) && std::pow(1.2, 17) >= 20 && std::pow(1.2, 16) < 20);
    checks.report("9. 2.0 points as groups, 0.7 as pairs, 2.8 standard errors",
                  near(std::sqrt(0.72 * 0.28 * 2 / 1000), 0.020, 2e-4) && near(std::sqrt(0.05 / 1000), 0.007, 1e-4) &&
                      near(0.02 / std::sqrt(0.05 / 1000), 2.8, 0.05));
    const double se = 0.2 * std::sqrt(2 / 1680.0);
    checks.report("10. 3,360 city-hours: standard error 0.69%, smallest effect 1.9%",
                  20 * 24 * 7 == 3360 && near(se, 0.0069, 5e-5) && near(2.8 * se, 0.019, 5e-4));
    checks.report("interview 7: 50.3% of 4 million users is 12 standard deviations off, chi-square 144",
                  near(0.5 / std::sqrt(4e6), 0.00025) && near(0.003 / 0.00025, 12) &&
                      near(chi_square({0.503 * 4e6, 0.497 * 4e6}), 144, 1e-6));
}

}  // namespace

int main() {
    Checks checks("Inference");
    Generator rng(0);
    tests_and_p_values(checks, rng);
    sample_size(checks, rng);
    two_groups(checks, rng);
    less_noise(checks, rng);
    chi_squares(checks, rng);
    many_tests(checks, rng);
    peeking(checks, rng);
    cause(checks, rng);
    beliefs(checks, rng);
    practice(checks);
    return checks.finish();
}
