/// Checks every formula and every number of averages_tails/README.md: by hand, by listing all cases, or by
/// simulation. If the text says it, this program computes it.
///
///     ./run averages_tails/averages_tails_check
#include <bit>
#include <cmath>
#include <functional>
#include <string>

#include "averages_tails/tails.hpp"
#include "common/check.hpp"
#include "common/random.hpp"

using namespace averages_tails;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

/// The average of one number per experiment, over many experiments.
double simulate(int experiments, const std::function<double()>& one) {
    double s = 0;
    for (int i = 0; i < experiments; ++i) s += one();
    return s / experiments;
}

/// How many of n uniform numbers are below p: one exam with n questions.
i64 yes(Generator& rng, i64 n, double p) {
    i64 k = 0;
    for (i64 i = 0; i < n; ++i) k += rng.random() < p;
    return k;
}

/// P(the average of n waiting times with mean 1 is above / below a value). The sum of n exponential
/// waiting times is below x exactly when at least n events have happened by then: the gamma function.
double average_wait_above(double n, double value) { return 1 - gamma_p(n, n * value); }
double average_wait_below(double n, double value) { return value <= 0 ? 0 : gamma_p(n, n * value); }

/// The raw HyperLogLog estimate from m registers after `items` different random hashes.
double hyperloglog(Generator& rng, int bits, int items) {
    const int m = 1 << bits;
    std::vector<int> reg(static_cast<std::size_t>(m), 0);
    for (int i = 0; i < items; ++i) {
        const u64 h = rng.next_u64(), rest = h << bits;
        int& r = reg[h >> (64 - bits)];
        r = std::max(r, std::countl_zero(rest) + 1);
    }
    double s = 0;
    for (const int r : reg) s += std::pow(2.0, -r);
    return 0.7213 / (1 + 1.079 / m) * m * m / s;
}

/// The average purchases of many visitors of the shop, and the square of its standard error, both from the same data.
struct ShopAverage {
    double mean = 0, squared_error = 0;
};
ShopAverage shop_average(Generator& rng, i64 visitors) {
    const double n = real(visitors);
    double sum = 0, squares = 0;
    for (i64 v = 0; v < visitors; ++v) {
        const double u = rng.random();
        if (u < 0.80) continue;  // buys nothing
        const double things = u < 0.90 ? 1 : u < 0.96 ? 2 : u < 0.99 ? 5 : 20;
        sum += things;
        squares += things * things;
    }
    return {sum / n, (squares / n - sum / n * sum / n) / n};
}

/// How often is the average more than 1.96 standard errors too high, and how often too low?
std::pair<double, double> shop_averages_too_far(Generator& rng, i64 visitors, int experiments) {
    const double truth = moments_of(purchases()).mean;
    double high = 0, low = 0;
    for (int e = 0; e < experiments; ++e) {
        const ShopAverage a = shop_average(rng, visitors);
        const double z = (a.mean - truth) / std::sqrt(a.squared_error);
        high += z > 1.96;
        low += z < -1.96;
    }
    return {high / experiments, low / experiments};
}

/// The same for the difference between two groups that see the same shop: every "win" is false.
std::pair<double, double> shop_differences_too_far(Generator& rng, i64 first, i64 second, int experiments) {
    double high = 0, low = 0;
    for (int e = 0; e < experiments; ++e) {
        const ShopAverage a = shop_average(rng, first), b = shop_average(rng, second);
        const double z = (a.mean - b.mean) / std::sqrt(a.squared_error + b.squared_error);
        high += z > 1.96;
        low += z < -1.96;
    }
    return {high / experiments, low / experiments};
}

void law_of_large_numbers(Checks& checks, Generator& rng) {
    checks.section("1. The law of large numbers");
    checks.report("8 of 10, then 495 of 990: 503 of 1,000, 3 extra in both",
                  8 + 495 == 503 && near(503 / 1000.0, 0.503) && 8 - 5 == 3 && 503 - 500 == 3);
    checks.report("limits for 10 points: 25%, 2.5%, 0.25%", near(chebyshev(0.5, 100, 0.1), 0.25) &&
                                                                near(chebyshev(0.5, 1000, 0.1), 0.025) &&
                                                                near(chebyshev(0.5, 10000, 0.1), 0.0025));
    checks.report("the true chance for 100 questions is 5.7%", near(miss(100, 0.5, 0.1), 0.057, 5e-4),
                  f("{:.4f}", miss(100, 0.5, 0.1)));
    bool below = true;
    for (const double p : {0.5, 0.3, 0.05})
        for (const i64 n : {10, 40, 160, 640})
            for (double e = 0.02; e < 0.5; e += 0.02)
                below &= miss(n, p, e) <= chebyshev(std::sqrt(p * (1 - p)), n, e) + 1e-12;
    checks.report("the exact chance never exceeds σ²/(n ε²) (3 shares, 4 sizes, 24 margins)", below);

    Generator picture(29);  // the first run of images/settle.svg
    i64 right = yes(picture, 10, 0.5);
    const i64 start = right;
    right += yes(picture, 9990, 0.5);
    checks.report("the blue run of the picture: 8 of 10 at the start, 25 extra at the end", start == 8 && right == 5025,
                  f("{} of 10,000", right));
    const double extra100 = simulate(4000, [&] { return std::pow(real(rng.binomial(100, 0.5)) - 50, 2); });
    const double extra10000 = simulate(4000, [&] { return std::pow(real(rng.binomial(10000, 0.5)) - 5000, 2); });
    checks.report("the number of extra answers grows like 0.5 √n: about 5 and about 50",
                  near(std::sqrt(extra100), 5, 0.25) && near(std::sqrt(extra10000), 50, 2.5),
                  f("{:.1f} and {:.1f}", std::sqrt(extra100), std::sqrt(extra10000)));
    checks.report("Raft: 0.38, 0.14, 0.055 for 1, 2, 3 failed rounds",
                  near(0.38 * 0.38, 0.14, 5e-3) && near(std::pow(0.38, 3), 0.055, 5e-4));
    // Pareto with exponent 1: x = 1/u. The typical average keeps growing (like ln n) and never settles.
    const auto typical_average = [&](int n) {
        std::vector<double> averages;
        for (int r = 0; r < 400; ++r) averages.push_back(simulate(n, [&] { return 1 / (1 - rng.random()); }));
        return median(averages);
    };
    const double few = typical_average(100), many = typical_average(10000);
    checks.report("a Pareto tail with exponent 1: averages of 10,000 are larger than averages of 100", many > few + 3,
                  f("typically {:.1f} and {:.1f}", few, many));
    checks.report("load balancer: 5,010 and 4,990, lead 20% and 0.2%",
                  60 + 4950 == 5010 && 40 + 4950 == 4990 && near(20 / 100.0, 0.2) && near(20 / 10000.0, 0.002));
}

void the_standard_error(Checks& checks, Generator& rng) {
    checks.section("2. The standard error");
    const std::vector<int> lists = {1, 4, 6, 4, 1};
    double squares = 0;
    std::vector<int> counted(5, 0);
    for (unsigned bits = 0; bits < 16; ++bits) {
        ++counted[static_cast<std::size_t>(std::popcount(bits))];
        squares += std::pow(std::popcount(bits) / 4.0 - 0.5, 2) / 16;
    }
    checks.report("the 16 lists of four answers: 1, 4, 6, 4, 1", counted == lists);
    checks.report("average squared distance 1/16, root 0.25 = 0.5/√4",
                  near(squares, 1.0 / 16) && near(std::sqrt(squares), standard_error(0.5, 4)));
    const double score = 62 / 216.0;
    checks.report("62 of 216: 0.287, standard error 0.031, two of them 6 points",
                  near(score, 0.287, 5e-4) && near(standard_error(score, 216), 0.031, 5e-4) &&
                      near(2 * standard_error(score, 216), 0.06, 5e-3));
    checks.report("picture: 6.2, 3.1 and 1.6 points for 54, 216 and 864 questions",
                  near(standard_error(0.3, 54), 0.062, 5e-4) && near(standard_error(0.3, 216), 0.031, 5e-4) &&
                      near(standard_error(0.3, 864), 0.016, 5e-4));
    std::vector<double> scores, waits;
    for (int i = 0; i < 20000; ++i) scores.push_back(real(rng.binomial(216, 0.3)) / 216);
    for (int i = 0; i < 20000; ++i) waits.push_back(simulate(25, [&] { return rng.lognormal(0, 1); }));
    const double sigma = std::sqrt((std::exp(1.0) - 1) * std::exp(1.0));  // of one lognormal value
    checks.report("simulated scores spread by √(p(1−p)/n)", near(std_dev(scores), standard_error(0.3, 216), 5e-4),
                  f("{:.4f}", std_dev(scores)));
    checks.report("averages of 25 lopsided values spread by σ/√25", near(std_dev(waits) / (sigma / 5), 1, 0.05),
                  f("{:.3f} against {:.3f}", std_dev(waits), sigma / 5));
    double inside = 0;
    for (const double s : scores) inside += std::abs(s - 0.3) <= 2 * standard_error(0.3, 216);
    checks.report("about 95 of 100 scores are within two standard errors", near(inside / 20000, 0.95, 0.012),
                  f("{:.3f}", inside / 20000));
    bool largest = true;
    for (double p = 0; p <= 1; p += 0.01) largest &= p * (1 - p) <= 0.25 + 1e-12;
    checks.report("p(1−p): at most 0.25; 0.21 at 0.3 and 0.0099 at 0.01",
                  largest && near(0.3 * 0.7, 0.21) && near(0.01 * 0.99, 0.0099));

    const auto samples = [](double margin) { return whole(1 / (margin * margin)); };
    checks.report("1/m², rounded up: 100, 400, 1,112, 10,000, 1,000,000",
                  samples(0.1) == 100 && samples(0.05) == 400 && samples(0.03) == 1112 && samples(0.01) == 10000 &&
                      samples(0.001) == 1000000);
    checks.report("with 1.96 instead of 2: 1,068 answers for ± 3 points", whole(0.25 * 1.96 * 1.96 / 0.0009) == 1068);
    checks.report("six questions: up to 20 points; 40 questions: steps of 2.5 points",
                  near(0.5 / std::sqrt(6), 0.2, 5e-3) && near(1 / 40.0, 0.025));
    checks.report("rare events: 100 → 10%, 400 → 5%, and 400 events at 5 in 10,000 are 800,000 views",
                  near(1 / std::sqrt(100), 0.1) && near(1 / std::sqrt(400), 0.05) && near(400 / 0.0005, 800000) &&
                      near(std::sqrt((1 - 0.0005) / (800000 * 0.0005)), 0.05, 1e-4));

    const double reads = standard_error(0.849, 1500), bloom = standard_error(0.01004, 100000),
                 broken = standard_error(0.05027, 25000);
    checks.report("noise: 83.9% against 84.9% is 1.1 SE",
                  near(reads, 0.0092, 5e-5) && near((0.849 - 0.839) / reads, 1.1, 0.05));
    checks.report("noise: 0.952% against 1.004% is 1.6 SE",
                  near(bloom, 0.00032, 5e-6) && near((0.01004 - 0.00952) / bloom, 1.6, 0.05),
                  f("{:.2f}", (0.01004 - 0.00952) / bloom));
    checks.report("a bug: 0.032% against 5.027% is 36 SE",
                  near(broken, 0.00138, 5e-6) && near((0.05027 - 0.00032) / broken, 36, 0.5),
                  f("{:.1f}", (0.05027 - 0.00032) / broken));
    const auto beyond = [](double z) { return 2 * (1 - normal_cdf(z)); };
    checks.report("a correct test fails once in 22 (2 SE) or once in 16,000 (4 SE)",
                  near(1 / beyond(2), 22, 0.1) && near(1 / beyond(4), 16000, 300),
                  f("{:.1f} and {:.0f}", 1 / beyond(2), 1 / beyond(4)));

    checks.report("2,000 payments with σ = 0.56 charges: 0.0125",
                  near(std::sqrt(0.2) / 0.8, 0.56, 5e-3) && near(std::sqrt(0.2) / 0.8 / std::sqrt(2000), 0.0125));
    checks.report("20,000 keys on 10 nodes: 2,000 ± 42", near(std::sqrt(20000 * 0.1 * 0.9), 42, 0.5));
    std::vector<double> deviations, distinct;
    for (int i = 0; i < 4000; ++i) deviations.push_back(std_dev(rng.standard_normal(30), 1));
    checks.report("the standard deviation of 30 values is itself off by 13%",
                  near(1 / std::sqrt(58), 0.13, 5e-3) && near(std_dev(deviations), 0.131, 0.006),
                  f("simulated {:.3f}", std_dev(deviations)));
    for (int i = 0; i < 1500; ++i) distinct.push_back(hyperloglog(rng, 8, 25600) / 25600);
    checks.report("HyperLogLog: 1.04/√m, 6.5% for 256 registers and 0.8% for 16,384",
                  near(std_dev(distinct) / 0.065, 1, 0.08) && near(1.04 / 128, 0.008, 2e-4),
                  f("simulated {:.4f}", std_dev(distinct)));

    checks.report("0.985^200 = 5%, and (1 − 3/n)^n is close to e^−3 = 5%",
                  near(std::pow(0.985, 200), 0.05, 2e-3) && near(std::pow(1 - 3 / 200.0, 200), std::exp(-3), 2e-3) &&
                      near(std::exp(-3), 0.05, 5e-4));
    checks.report("a video with 200 views: 3.2 points; 2,100 views for 1 point",
                  near(standard_error(0.3, 200), 0.032, 5e-4) && near(0.21 / 0.0001, 2100, 1e-6));
}

void the_central_limit_theorem(Checks& checks, Generator& rng) {
    checks.section("3. The central limit theorem");
    const auto ways = [](i64 dice) {
        std::vector<i64> w;
        const std::vector<double> total = total_of(die(), dice);
        for (std::size_t t = static_cast<std::size_t>(dice); t < total.size(); ++t)
            w.push_back(std::llround(total[t] * std::pow(6, dice)));
        return w;
    };
    checks.report("two dice: 1 2 3 4 5 6 5 4 3 2 1", ways(2) == std::vector<i64>{1, 2, 3, 4, 5, 6, 5, 4, 3, 2, 1});
    checks.report("three dice: 1 3 6 10 15 21 25 27 27 25 ...",
                  ways(3) == std::vector<i64>{1, 3, 6, 10, 15, 21, 25, 27, 27, 25, 21, 15, 10, 6, 3, 1});
    checks.report("a total of 10: 3 + 4 + 5 + 6 + 5 + 4 = 27 ways", 3 + 4 + 5 + 6 + 5 + 4 == 27);

    const std::vector<double> lopsided = {0.75, 0, 0, 0, 0.25};
    const Moments one = moments_of(lopsided), hundred = moments_of(total_of(lopsided, 100));
    checks.report("0, 0, 0 or 4: mean 1, variance 3, skewness 6/5.2 = 1.15",
                  near(one.mean, 1) && near(one.sd * one.sd, 3) && near(3 * std::sqrt(3), 5.2, 5e-3) &&
                      near(one.skew, 1.15, 5e-3));
    checks.report("the skewness of 100 values together is 0.115 = γ/√100",
                  near(hundred.skew, one.skew / 10, 1e-9) && near(hundred.skew, 0.115, 5e-4),
                  f("{:.4f}", hundred.skew));
    const std::vector<double> ten = total_of(die(), 10);
    double fourth = 0;
    const Moments m10 = moments_of(ten);
    for (std::size_t x = 0; x < ten.size(); ++x)
        fourth += ten[x] * std::pow((static_cast<double>(x) - m10.mean) / m10.sd, 4);
    double single = 0;
    for (int x = 1; x <= 6; ++x) single += std::pow((x - 3.5) / std::sqrt(35 / 12.0), 4) / 6;
    checks.report("fourth powers: 3 + (κ − 3)/n, close to the 3 of the bell curve",
                  near(fourth, 3 + (single - 3) / 10, 1e-9), f("{:.2f} for one die, {:.2f} for ten", single, fourth));
    // The largest gap between the exact share of totals below a value and the bell curve.
    const auto gap = [](const std::vector<double>& chance, i64 n) {
        const std::vector<double> total = total_of(chance, n);
        const Moments m = moments_of(total);
        double sum = 0, worst = 0;
        for (std::size_t x = 0; x < total.size(); ++x) {
            sum += total[x];
            worst = worse(worst, std::abs(sum - normal_cdf((static_cast<double>(x) + 0.5 - m.mean) / m.sd)));
        }
        return worst;
    };
    checks.report("ten dice fit the bell curve within half a point", gap(die(), 10) < 0.005,
                  f("{:.4f}", gap(die(), 10)));
    checks.report(
        "purchases: far from a bell for 1 and 10 visitors, close for 1,000",
        gap(purchases(), 1) > 0.2 && gap(purchases(), 10) > 0.05 && gap(purchases(), 1000) < 0.02,
        f("largest gap {:.2f}, {:.2f}, {:.3f}", gap(purchases(), 1), gap(purchases(), 10), gap(purchases(), 1000)));

    const auto within = [](double z) { return 2 * normal_cdf(z) - 1; };
    checks.report("68%, 95%, 99.7%, 99.994%", near(within(1), 0.68, 5e-3) && near(within(1.96), 0.95, 1e-4) &&
                                                  near(within(3), 0.997, 5e-4) && near(within(4), 0.99994, 5e-6));
    const std::vector<std::vector<double>> table = {
        {1, 0.052, 0.0}, {16, 0.037, 0.010}, {100, 0.030, 0.019}, {500, 0.027, 0.022}};
    bool same = true;
    for (const auto& row : table) {
        const double z = 1.96 / std::sqrt(row[0]);
        same &= near(average_wait_above(row[0], 1 + z), row[1], 5e-4) &&
                near(average_wait_below(row[0], 1 - z), row[2], 5.1e-4);
    }
    checks.report("averages of 1, 16, 100, 500 waiting times: too high 5.2, 3.7, 3.0, 2.7%, too low 0, 1.0, 1.9, 2.2%",
                  same);
    const double high = simulate(
        40000, [&] { return simulate(16, [&] { return rng.standard_exponential(); }) > 1 + 1.96 / 4 ? 1.0 : 0.0; });
    checks.report("a simulation with 16 waiting times agrees", near(high, 0.0368, 0.004), f("{:.4f}", high));
    const Moments shop = moments_of(purchases());
    checks.report("355 · 17.9² = 114,000 users; purchases: skewness 7.3, about 19,000 visitors",
                  near(355 * 17.9 * 17.9, 114000, 500) && near(shop.skew, 7.3, 0.05) &&
                      near(355 * shop.skew * shop.skew, 19000, 100));
    const auto [high19, low19] = shop_averages_too_far(rng, 19000, 6000);
    const auto [high1, low1] = shop_averages_too_far(rng, 1000, 10000);
    checks.report("with 19,000 visitors both sides stay between 2% and 3%, with 1,000 they don't",
                  high19 > 0.016 && low19 < 0.034 && low1 > 0.045,
                  f("{:.2%} and {:.2%}, against {:.2%} and {:.2%}", high19, low19, high1, low1));
    const auto [high2, low2] = shop_differences_too_far(rng, 1000, 1000, 10000);
    const auto [high91, low91] = shop_differences_too_far(rng, 9000, 1000, 4000);
    checks.report(
        "the difference of two groups of 1,000: 2.5% on each side; of 9,000 and 1,000: 4.6% and 1.2%",
        near(high2, 0.025, 0.005) && near(low2, 0.025, 0.005) && near(high91, 0.046, 0.01) && near(low91, 0.012, 0.005),
        f("{:.2%} and {:.2%}, against {:.2%} and {:.2%}", high2, low2, high91, low91));
    checks.report("2,500 requests with skewness 2: 1,420 are enough, standard error 2 ms, 104 ms in 2.3%",
                  near(355 * 2 * 2, 1420) && near(100 / std::sqrt(2500), 2) && near(1 - normal_cdf(2), 0.023, 5e-4) &&
                      near(average_wait_above(2500, 1.04), 0.023, 1.5e-3),
                  f("exactly {:.2%} for exponential times", average_wait_above(2500, 1.04)));
}

void guarantees(Checks& checks, Generator& rng) {
    checks.section("4. Guarantees without knowing the shape");
    const std::vector<double> errors = {0, 0, 10, 20, 40, 50, 80, 120, 300, 380};
    checks.report("ten errors: 1,000 together, 100 on average, two of 300 or more",
                  near(total(errors), 1000) && near(average(errors), 100) &&
                      std::count_if(errors.begin(), errors.end(), [](double e) { return e >= 300; }) == 2);
    checks.report("1000/300 = 3.3: at most three", static_cast<int>(1000 / 300.0) == 3 && 4 * 300 > 1000);
    bool holds = true;
    const std::vector<std::function<double()>> shapes = {
        [&] { return rng.standard_exponential(); }, [&] { return rng.lognormal(0, 1.5); }, [&] { return rng.random(); },
        [&] { return 1 / std::sqrt(1 - rng.random()); }};
    for (const auto& draw : shapes)
        for (int run = 0; run < 50; ++run) {
            std::vector<double> v;
            for (int i = 0; i < 200; ++i) v.push_back(draw());
            for (double a = 0.5; a < 30; a *= 1.1)
                holds &= static_cast<double>(
                             std::count_if(v.begin(), v.end(), [&](double x) { return x >= a * average(v); })) /
                             200 <=
                         1 / a;
        }
    checks.report("Markov: at most 1/a of the values reach a times the average (200 data sets, 4 shapes)", holds);
    std::vector<double> extreme(10, 0.0);
    extreme[0] = 1000;
    checks.report("nine zeros and one 1,000 reach the limit exactly",
                  near(average(extreme), 100) && near(1 / 10.0, 0.1));
    checks.report("five rows: 0.37^5 = 0.7%", near(std::exp(-1), 0.37, 5e-3) && near(std::pow(0.37, 5), 0.007, 1e-4) &&
                                                  near(std::exp(-5), 0.007, 3e-4));
    checks.report("ε = 0.1%, δ = 1%: 2,719 counters per row and 5 rows",
                  whole(std::exp(1.0) / 0.001) == 2719 && near(std::log(100), 4.6, 6e-3) && whole(std::log(100)) == 5);
    const std::vector<double> bad = count_min_failures(20000, 272, 0.01, 3, 60, rng);
    checks.report("simulated Count-Min: one row is bad in 4.5% of the cases, far below 37%",
                  near(bad[0], 0.045, 0.004) && bad[1] < std::exp(-2) && bad[2] < std::exp(-3),
                  f("{:.4f}, {:.5f}, {:.6f}", bad[0], bad[1], bad[2]));
    checks.report("−800 and 1,000: average 100, but half are ten times that",
                  near((-800 + 1000) / 2.0, 100) && near(1000 / 100.0, 10));
    checks.report("an average of 200 ms: at most 10% take 2 s, at most 20% take 1 s",
                  near(200 / 2000.0, 0.1) && near(200 / 1000.0, 0.2));
}

void exponential_tails(Checks& checks) {
    checks.section("5. Exponentially small tails");
    checks.report("505,000 of 1,000,000: standard error 0.05 points, 10 of them, Chebyshev 1/100",
                  near(standard_error(0.5, 1000000), 0.0005) && near(0.005 / 0.0005, 10) &&
                      near(chebyshev(0.5, 1000000, 0.005), 0.01));
    checks.report("9 or 10 heads of 10: 11 of 1,024 lists, 1.1%",
                  near(at_least(10, 0.5, 9), 11 / 1024.0, 1e-12) && near(11 / 1024.0, 0.011, 5e-4));
    checks.report("Chebyshev for 10 and 100 coins: 16% and 1.6%",
                  near(2.5 / 16, 0.16, 5e-3) && near(25 / 1600.0, 0.016, 5e-4));
    checks.report("tripling the money: 1,024 / 19,683 = 5.2%",
                  near(std::pow(2, 10), 1024) && near(std::pow(3, 9), 19683) && near(1024 / 19683.0, 0.052, 5e-4));
    const double nine = std::pow(5, 10) / std::pow(9, 9);
    checks.report("factor 9: 5^10 / 9^9 = 2.5%, for 100 coins its 10th power 10^−16",
                  near(nine, 0.025, 5e-4) && near(std::pow(5, 100) / std::pow(9, 90) / std::pow(nine, 10), 1) &&
                      near(std::pow(nine, 10) / 1e-16, 1, 0.05),
                  f("{:.2g}, the true chance is {:.2g}", std::pow(nine, 10), at_least(100, 0.5, 90)));
    checks.report("the best factor for 9 of 10 is 9", [] {
        double best = 1, at = 0;
        for (double b = 1; b < 30; b += 0.5)
            if (const double limit = std::pow((1 + b) / 2, 10) / std::pow(b, 9); limit < best) {
                best = limit;
                at = b;
            }
        return near(at, 9);
    }());
    checks.report("Hoeffding for the split: 2 e^−50 = 4·10^−22", near(hoeffding(1000000, 0.005) / 4e-22, 1, 0.05),
                  f("{:.2g}", hoeffding(1000000, 0.005)));
    checks.report("the true chance is even smaller", 2 * at_least(1000000, 0.5, 505000) < hoeffding(1000000, 0.005),
                  f("{:.2g}", 2 * at_least(1000000, 0.5, 505000)));
    bool holds = true, lemma = true;
    for (const double p : {0.5, 0.3, 0.1, 0.01})
        for (const i64 n : {10, 50, 200, 1000})
            for (double t = 0.02; t < 0.6; t += 0.02) holds &= miss(n, p, t) <= hoeffding(n, t) + 1e-12;
    checks.report("the exact chance never exceeds Hoeffding's limit (4 shares, 4 sizes, 29 margins)", holds);
    for (double p = 0.01; p < 1; p += 0.01)
        for (double s = -12; s <= 12; s += 0.1)
            lemma &= p * std::exp(s * (1 - p)) + (1 - p) * std::exp(-s * p) <= std::exp(s * s / 8) * (1 + 1e-12);
    checks.report("Hoeffding's lemma: average factor ≤ e^(s²/8) for 99 shares and 241 values of s", lemma);
    checks.report(
        "60 heads of 100, s = 0.4: 1.0201 against 1.0202 per toss, 7.4 / 55 = 0.135, the true chance is 0.028",
        near((std::exp(0.2) + std::exp(-0.2)) / 2, 1.0201, 5e-5) && near(std::exp(0.02), 1.0202, 5e-5) &&
            near(std::exp(2), 7.4, 0.02) && near(std::exp(4), 55, 0.5) && near(std::exp(-2), 0.135, 5e-4) &&
            near(at_least(100, 0.5, 60), 0.028, 5e-4));
    double factorial = 1, twice = 1;
    bool larger = true;
    for (int k = 1; k <= 20; ++k) {
        factorial *= k;
        twice *= (2.0 * k - 1) * 2 * k;
        larger &= twice >= std::pow(2, k) * factorial;
    }
    checks.report("(2k)! ≥ 2^k k! for k up to 20", larger);
    checks.report("s²/8 − st is smallest at s = 4t, where it is −2t²", [] {
        const double t = 0.07;
        double best = 1, at = 0;
        for (double s = 0; s < 2; s += 0.001)
            if (s * s / 8 - s * t < best) {
                best = s * s / 8 - s * t;
                at = s;
            }
        return near(at, 4 * t, 1e-3) && near(best, -2 * t * t, 1e-6);
    }());
    bool steps = near(hoeffding(400, 0.1) / hoeffding(500, 0.1), 7.4, 0.02);
    for (i64 n = 100; n < 1000; n += 100)
        steps &=
            miss(n, 0.5, 0.1) / miss(n + 100, 0.5, 0.1) > 7.4 && miss(n, 0.5, 0.1) / miss(n + 100, 0.5, 0.1) < 10.1;
    checks.report("every 100 questions divide the 10-point limit by 7.4, and the true chance by 8 to 10", steps);

    bool counts = true;
    for (const double p : {0.5, 0.1, 0.01})
        for (const i64 n : {200, 1000, 5000})
            for (double r = 0.1; r <= 1; r += 0.1)
                counts &= at_least(n, p, whole(real(n) * p * (1 + r))) <= chernoff(real(n) * p, r) + 1e-12;
    checks.report("Chernoff's limit for counts holds (3 shares, 3 sizes, 10 sizes of the excess)", counts);
    checks.report("10,000 keys per server, 10% more: 3·10^−15; for 100 servers 3·10^−13",
                  near(chernoff(10000, 0.1) / 3e-15, 1, 0.12) && near(std::exp(-33.3) / 3e-15, 1, 0.16) &&
                      near(100 * chernoff(10000, 0.1) / 3e-13, 1, 0.12));
    checks.report("100 keys per server: the limit is 72%, the true chance 17%",
                  near(chernoff(100, 0.1), 0.72, 5e-3) && near(at_least(10000, 0.01, 110), 0.17, 6e-3),
                  f("{:.3f}", at_least(10000, 0.01, 110)));
    const auto row = [](double wrong, i64 bell, i64 hoeff, i64 cheb) {
        return needed_by_bell(0.5, 0.03, wrong) == bell && needed_by_hoeffding(0.03, wrong) == hoeff &&
               needed_by_chebyshev(0.5, 0.03, wrong) == cheb;
    };
    checks.report("samples for 3 points: 1,068 / 2,050 / 5,556", row(0.05, 1068, 2050, 5556));
    checks.report("1 of 1,000: 3,008 / 4,223 / 277,778", row(0.001, 3008, 4223, 277778));
    checks.report("1 of 1,000,000: 6,647 / 8,061 / 277,777,778", row(1e-6, 6647, 8061, 277777778));
    checks.report("half the margin needs four times the samples",
                  near(real(needed_by_hoeffding(0.015, 0.05)) / 2050, 4, 0.01));
    checks.report("2,000 questions, 5 points: 2 e^−10 = 0.00009, less than 1 in 10,000",
                  near(hoeffding(2000, 0.05), 0.00009, 1e-6) && hoeffding(2000, 0.05) < 1e-4);
}

void percentiles(Checks& checks, Generator& rng) {
    checks.section("6. Percentiles and tail latency");
    const std::vector<double> a(10, 10.0);
    std::vector<double> b1(10, 10.0), b2(10, 10.0);
    std::fill(b1.begin(), b1.begin() + 2, 100.0);
    std::fill(b2.begin(), b2.begin() + 5, 100.0);
    const auto p90 = [](const std::vector<double>& v) { return percentile_by_count(v, 0.9); };
    checks.report("both cases: the servers report 10 and 100",
                  near(p90(a), 10) && near(p90(b1), 100) && near(p90(b2), 100));
    checks.report("but the true p90 is 10 in case 1 and 100 in case 2",
                  near(p90(together(a, b1)), 10) && near(p90(together(a, b2)), 100));
    checks.report("case 1: F(10) = ½ · 1 + ½ · 0.8 = 0.9", near(0.5 * 1 + 0.5 * 0.8, 0.9));
    bool between = true, average_off = false;
    for (int run = 0; run < 300; ++run) {
        std::vector<double> all;
        double least = 1e300, most = 0, sum = 0;
        for (int s = 0; s < 5; ++s) {
            std::vector<double> ms;
            const double middle = 20 * std::exp(2 * rng.random());
            for (i64 i = rng.integers(20, 400); i > 0; --i) ms.push_back(rng.lognormal(std::log(middle), 0.7));
            const double p = percentile_by_count(ms, 0.99);
            least = std::min(least, p);
            most = std::max(most, p);
            sum += p / 5;
            all = together(std::move(all), ms);
        }
        const double truth = percentile_by_count(all, 0.99);
        between &= truth >= least && truth <= most;
        average_off |= std::abs(sum / truth - 1) > 0.2;
    }
    checks.report("the common p99 lies between the smallest and the largest (300 random fleets)",
                  between && average_off);

    const std::vector<double> A = {520, 380, 80, 14, 6, 0}, B = {10, 60, 150, 170, 102, 8};
    const std::vector<double> edges = {10, 20, 50, 100, 200, 500};
    const auto bucket = [&](const std::vector<double>& counts, double q) {
        double seen = 0;
        std::size_t i = 0;
        while ((seen += counts[i]) < q * total(counts) - 1e-9) ++i;
        return i;
    };
    std::vector<double> both;
    for (std::size_t i = 0; i < A.size(); ++i) both.push_back(A[i] + B[i]);
    checks.report("picture: p99 in the 100 ms bucket (A), 500 (B), 200 (both)",
                  edges[bucket(A, 0.99)] == 100 && edges[bucket(B, 0.99)] == 500 && edges[bucket(both, 0.99)] == 200);
    checks.report("buckets that grow by 10%: at most 5% off, 150 of them reach from 0.1 ms to 2 minutes",
                  std::sqrt(1.1) - 1 < 0.05 && 0.1 * std::pow(1.1, 150) > 120e3);
    checks.report("two services: p90 10 and 10, together 20 or 110", [&] {
        std::vector<double> x(10, 10.0), y(10, 10.0), same(10, 0.0), different(10, 0.0);
        x[0] = 100;
        y[1] = 100;
        for (std::size_t i = 0; i < 10; ++i) {
            same[i] = x[i] + x[i];
            different[i] = x[i] + y[i];
        }
        return near(p90(x), 10) && near(p90(y), 10) && near(p90(same), 20) && near(p90(different), 110);
    }());
    bool budget = true;
    for (const bool dependent : {false, true}) {
        std::vector<std::vector<double>> step(4);
        std::vector<double> sums;
        for (int r = 0; r < 100000; ++r) {
            double t = 0;
            const bool shared = rng.random() < 0.004;
            for (auto& s : step) {
                s.push_back(rng.lognormal(2, 0.8) +
                            (dependent ? (shared ? 200 : 0) : (rng.random() < 0.004 ? 200 : 0)));
                t += s.back();
            }
            sums.push_back(t);
        }
        double limit = 0;
        for (const auto& s : step) limit += percentile_by_count(s, 0.9975);
        budget &= percentile_by_count(sums, 0.99) <= limit;
    }
    checks.report("the p99 of a sum of 4 steps is at most the sum of their p99.75s, dependent or not", budget);
    checks.report("100 servers with 1% slow calls: 63% slow pages", near(1 - std::pow(0.99, 100), 0.63, 5e-3));
    checks.report("11 nines: ten million photos lose 0.0001 per year", near(1e7 * 1e-11, 0.0001, 1e-12));
    const std::vector<double> x = {70, 25, 5}, y = {10, 50, 40}, z = {80, 75, 45};
    checks.report("your turn: p90 in bucket 3 for both, 2 for A, 3 for B",
                  bucket(z, 0.9) == 2 && bucket(x, 0.9) == 1 && bucket(y, 0.9) == 2 && near(total(z), 200));
}

void practice(Checks& checks) {
    checks.section("7. Mixed practice, interview check, common mistakes");
    checks.report("1: 60/30 = 2 ms", near(60 / std::sqrt(900), 2));
    checks.report("2: 2 points, 80 ± 4", near(standard_error(0.8, 400), 0.02));
    checks.report("3: 155, 34, 11: the 190th is one behind the first two buckets",
                  95 + 60 == 155 && 4 + 30 == 34 && 1 + 10 == 11 && 155 + 34 == 189 && whole(0.95 * 200) == 190);
    checks.report("4: standard error 500, 700 is 1.4 of them",
                  near(std::sqrt(1e6 * 0.25), 500) && near(700 / 500.0, 1.4));
    checks.report("5: 3 MB against 60 MB: 5%", near(3 / 60.0, 0.05));
    const double pass = 2 * normal_cdf(2) - 1, fail4 = 2 * (1 - normal_cdf(4));
    checks.report("6: 0.954^50 = 0.1, and 0.3% with four standard errors",
                  near(pass, 0.954, 6e-4) && near(std::pow(0.954, 50), 0.1, 6e-3) && near(fail4, 0.00006, 5e-6) &&
                      near(1 - std::pow(1 - fail4, 50), 0.003, 3e-4));
    checks.report("7: 20,000 ± 600 s, 21,200 s in 2.3% of the runs; 8,875 values are enough for a skewness of 5",
                  near(std::sqrt(10000) * 6, 600) && near((21200 - 20000) / 600.0, 2) && near(355 * 5 * 5, 8875));
    checks.report("8: √(1.5² + 2²) = 2.5, 4 ms is 1.6 of them",
                  near(std::sqrt(1.5 * 1.5 + 4), 2.5) && near(4 / 2.5, 1.6));
    checks.report("9: 6,623 samples", needed_by_hoeffding(0.02, 0.01) == 6623 && near(std::log(200), 5.3, 5e-3));
    checks.report("10: 1%/5 = 0.2%", near(1 / 5.0, 0.2));
    checks.report("11: twice the data, 1.4 times shorter", near(std::sqrt(2), 1.4, 0.02));
    checks.report(
        "interview 1: 2 points each, 2.8 for the difference",
        near(standard_error(0.72, 500), 0.02, 2e-4) && near(standard_error(0.72, 500) * std::sqrt(2), 0.028, 5e-4));
    checks.report("interview 2: 19,600 requests, about 390 errors", near(0.02 * 0.98 / 1e-6, 19600, 1e-6) &&
                                                                        near(19600 * 0.02, 390, 3) &&
                                                                        near(0.02 / std::sqrt(390), 0.001, 2e-5));
    checks.report("interview 5: 500 ms at most 10%, 5 s at most 1%", near(50 / 500.0, 0.1) && near(50 / 5000.0, 0.01));
    checks.report("interview 8: four services at p99: up to 4%, at p99.75: 1%",
                  near(4 * 0.01, 0.04) && near(4 * 0.0025, 0.01));
    checks.report("1,000 people: ± 3 points", near(1 / std::sqrt(1000), 0.03, 2e-3));
}

}  // namespace

int main() {
    Checks checks("Averages and tails");
    Generator rng(0);
    law_of_large_numbers(checks, rng);
    the_standard_error(checks, rng);
    the_central_limit_theorem(checks, rng);
    guarantees(checks, rng);
    exponential_tails(checks);
    percentiles(checks, rng);
    practice(checks);
    return checks.finish();
}
