/// Checks every formula and every number of distributions/README.md: by listing all cases, by adding
/// up small areas, or by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <random>

#include "common/check.hpp"
#include "common/random.hpp"
#include "distributions/formulas.hpp"

using namespace lab;
using namespace distributions;

namespace {

using Fn = std::function<double(double)>;

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool near(const Stats& a, const Stats& b, double tolerance) {
    return near(a.mean, b.mean, tolerance) && near(a.sd, b.sd, tolerance);
}

/// Area under a curve, as many thin rectangles.
double area(const Fn& fn, double lo, double hi, int n = 200000) {
    const double h = (hi - lo) / n;
    double s = 0;
    for (int i = 0; i < n; ++i) s += fn(lo + (i + 0.5) * h);
    return s * h;
}
/// Mean and standard deviation of a whole-number quantity from the probabilities of its values.
Stats from_probabilities(const Fn& p, int lo, int hi) {
    double mean = 0, square = 0;
    for (int k = lo; k <= hi; ++k) {
        mean += k * p(k);
        square += static_cast<double>(k) * k * p(k);
    }
    return {mean, std::sqrt(square - mean * mean)};
}
Stats measured(const std::vector<double>& v) { return {average(v), std_dev(v)}; }
std::vector<double> draw(int n, const std::function<double()>& one) {
    std::vector<double> v;
    for (int i = 0; i < n; ++i) v.push_back(one());
    return v;
}
double share(const std::vector<double>& v, const std::function<bool(double)>& wanted) {
    return static_cast<double>(std::count_if(v.begin(), v.end(), wanted)) / static_cast<double>(v.size());
}

}  // namespace

int main() {
    Checks checks("Distributions");
    Generator rng(0);

    checks.section("1. Probabilities, densities and cumulative curves");
    {
        const std::vector<double> p = {0.1, 0.4, 0.3, 0.2}, F = {0.1, 0.5, 0.8, 1.0}, left = {0.9, 0.5, 0.2, 0.0};
        double sum = 0;
        bool ok = true;
        for (std::size_t i = 0; i < 4; ++i) {
            sum += p[i];
            ok &= near(sum, F[i]) && near(1 - sum, left[i]);
        }
        const auto p90 = std::find_if(F.begin(), F.end(), [](double x) { return x >= 0.9; }) - F.begin() + 1;
        checks.report("database calls: at most 0.1, 0.5, 0.8, 1; more than 0.9, 0.5, 0.2, 0; p90 = 4", ok && p90 == 4);
        checks.report("exactly 3 = 0.8 − 0.5 = 0.3", near(F[2] - F[1], p[2]));
        checks.report("Φ(1) = 0.84 and Φ⁻¹(0.975) = 1.96",
                      near(normal_cdf(1), 0.84, 5e-3) && near(normal_quantile(0.975), 1.96, 5e-3));
        checks.report(
            "windows of 1, 0.1 and 0.001 ms: 1/50, 1/500, 1/50,000, always 0.02 per ms",
            near(1 / 50.0, 0.02) && near(0.1 / 50, 1 / 500.0) && near(0.001 / 50, 1 / 50000.0) && near(20 * 0.05, 1));
        const double mu = std::log(30.0), sigma = std::log(4.0) / normal_quantile(0.99);
        const Fn cdf = [&](double t) { return normal_cdf((std::log(t) - mu) / sigma); };
        const Fn density = [&](double t) { return bell((std::log(t) - mu) / sigma) / (sigma * t); };
        checks.report("figure: 88% after 60 ms, 19% between 40 and 60 ms",
                      near(cdf(60), 0.88, 5e-3) && near(cdf(60) - cdf(40), 0.19, 5e-3));
        checks.report("figure: p90 = 64, p99 = 120, p99.9 = 189 ms",
                      near(lognormal_quantile(0.9, mu, sigma), 64, 0.5) &&
                          near(lognormal_quantile(0.99, mu, sigma), 120, 1e-6) &&
                          near(lognormal_quantile(0.999, mu, sigma), 189, 0.5));
        checks.report("the area under the density is the difference of F",
                      near(area(density, 40, 60), cdf(60) - cdf(40), 1e-8));
        checks.report("the density is the slope of F", near((cdf(50.001) - cdf(49.999)) / 0.002, density(50), 1e-9));
        const std::vector<double> x = draw(200001, [&] { return rng.lognormal(mu, sigma); });
        std::vector<double> logs;
        for (const double v : x) logs.push_back(std::log(v));
        checks.report("percentiles move along: p99 of the logarithm = logarithm of the p99",
                      near(percentile(logs, 99), std::log(percentile(x, 99)), 1e-12));
        checks.report("averages don't", average(logs) < std::log(average(x)) - 0.1);
        checks.report("empirical CDF: 99% of the measured times are at most 120 ms",
                      near(share(x, [](double v) { return v <= 120; }), 0.99, 1e-3));
        const auto lottery = draw(200000, [&] { return rng.random(); });
        checks.report("2 million fans: the number 0.25 has about 500,000 in front of it",
                      near(share(lottery, [](double v) { return v < 0.25; }) * 2e6, 500000, 0.01 * 500000));
        checks.report("a delay longer than D has e^(−D/10): D = 46 ms for 1%",
                      near(10 * std::log(100), 46, 0.06) && near(std::log(0.01), -4.6, 6e-3));
    }

    checks.section("2. Bernoulli and binomial");
    {
        double by_count[4] = {};
        for (unsigned m = 0; m < 8; ++m)
            by_count[std::popcount(m)] += std::pow(0.8, std::popcount(m)) * std::pow(0.2, 3 - std::popcount(m));
        checks.report("three copies: 0.512, 0.384, 0.096, 0.008 by listing 8 cases",
                      near(by_count[3], 0.512) && near(by_count[2], 0.384) && near(by_count[1], 0.096) &&
                          near(by_count[0], 0.008));
        checks.report("a write works with probability 0.896", near(at_least(3, 2, 0.8), 0.896));
        bool pmf = true, moments = true;
        for (int n = 1; n <= 10; ++n)
            for (const double p : {0.05, 0.3, 0.5, 0.9}) {
                std::vector<double> listed(static_cast<std::size_t>(n) + 1);
                for (unsigned m = 0; m < (1u << n); ++m)
                    listed[static_cast<std::size_t>(std::popcount(m))] +=
                        std::pow(p, std::popcount(m)) * std::pow(1 - p, n - std::popcount(m));
                for (int k = 0; k <= n; ++k) pmf &= near(binomial(n, k, p), listed[static_cast<std::size_t>(k)], 1e-12);
                moments &= near(from_probabilities([&](double k) { return listed[static_cast<std::size_t>(k)]; }, 0, n),
                                binomial_stats(n, p), 1e-7);
            }
        checks.report("the formula equals the list of all 2ⁿ cases, n = 1 to 10", pmf);
        checks.report("mean np and standard deviation √(np(1 − p)) from the same lists", moments);
        checks.report("three copies: 2.4 ± 0.69", near(binomial_stats(3, 0.8), {2.4, 0.69}, 5e-3));
        checks.report("60 servers: 0.547, 0.332, 0.099 and 2.2% for more than two",
                      near(binomial(60, 0, 0.01), 0.547, 5e-4) && near(binomial(60, 1, 0.01), 0.332, 5e-4) &&
                          near(binomial(60, 2, 0.01), 0.099, 5e-4) && near(at_least(60, 3, 0.01), 0.022, 5e-4));
        checks.report("that is 8 days a year", near(at_least(60, 3, 0.01) * 365, 8, 0.3));
        checks.report("300 servers: 3 ± 1.7 down, two spares fail 58% of the time, eight 0.4%",
                      near(binomial_stats(300, 0.01), {3, 1.7}, 0.03) && near(at_least(300, 3, 0.01), 0.58, 5e-3) &&
                          near(at_least(300, 9, 0.01), 0.004, 5e-4));
        checks.report("1,000,000 users: ± 500; 3 standard deviations off is 1 in 370",
                      near(binomial_stats(1e6, 0.5).sd, 500) && near(1 / (2 * (1 - normal_cdf(3))), 370, 1));
        checks.report("8 or fewer wins of 23 fair coins: 10.5%, so 8 against 15 can be luck",
                      near(1 - at_least(23, 9, 0.5), 0.105, 5e-4));
    }

    checks.section("3. Geometric");
    {
        double charges = 0, left = 1000;
        for (int k = 0; k < 60; ++k, left *= 0.2) charges += left;
        checks.report("1,000 + 200 + 40 + 8 + 2 = 1,250 charges",
                      near(charges, 1250, 1e-9) && near(1000 * std::pow(0.2, 4) / 0.8, 2));
        checks.report("three charges or more: 4%", near(std::pow(0.2, 2), 0.04));
        bool moments = true, tail = true;
        for (const double p : {0.05, 0.25, 0.5, 0.8}) {
            moments &=
                near(from_probabilities([&](double k) { return geometric(k, p); }, 1, 1500), tries_stats(p), 1e-7);
            double more = 1;
            for (int k = 1; k <= 20; ++k) {
                more -= geometric(k, p);
                tail &= near(more, std::pow(1 - p, k), 1e-12);
            }
        }
        checks.report("mean 1/p and standard deviation √q/p by adding up the probabilities", moments);
        checks.report("P(N > k) = qᵏ", tail);
        checks.report("payments: standard deviation 0.56", near(tries_stats(0.8).sd, 0.56, 1e-3));
        checks.report("start again: M = 1 + 2q/p + qM gives (1 + q)/p²", [] {
            for (const double p : {0.1, 0.4, 0.8}) {
                const double q = 1 - p, M = (1 + q) / p / p;
                if (!near(M, 1 + 2 * q / p + q * M, 1e-9)) return false;
            }
            return true;
        }());
        const double p = 1 / 8192.0;
        checks.report("chunks: mean 8 KiB, 63% shorter than the mean, 5% longer than 24 KiB",
                      near(1 / p, 8192) && near(1 - std::pow(1 - p, 8192), 0.63, 5e-3) &&
                          near(std::pow(1 - p, 3 * 8192), 0.05, 5e-4) && near(tries_stats(p).sd * p, 1, 1e-4));
        const auto chunk = draw(20000, [&] { return 2048 + std::ceil(rng.exponential(8192)); });
        checks.report("no cut in the first 2 KiB: 10 KiB on average", near(average(chunk) / 1024, 10, 0.2),
                      f("{:.2f} KiB", average(chunk) / 1024));
        checks.report("no memory: P(N > 5 + k) / P(N > 5) = qᵏ",
                      near(std::pow(0.7, 5 + 3) / std::pow(0.7, 5), std::pow(0.7, 3), 1e-12));
        const Stats hundred = tries_stats(0.01, 100);
        double too_few = 0;
        for (int k = 0; k < 100; ++k) too_few += binomial(10000, k, 0.01);
        checks.report("100 readable documents at 1%: 10,000 ± 995, and 10,000 are too few in 49%",
                      near(hundred, {10000, 995}, 0.02) && near(too_few, 0.49, 5e-3), f("{:.1%}", too_few));
        std::mt19937 bits(1);
        std::geometric_distribution<int> failures(0.8);
        double sum = 0;
        int smallest = 99;
        for (int i = 0; i < 200000; ++i) {
            const int k = failures(bits);
            sum += k;
            smallest = std::min(smallest, k);
        }
        checks.report("std::geometric_distribution counts failures: from 0, mean 1/p − 1",
                      smallest == 0 && near(sum / 200000, 0.25, 0.01), f("{:.3f}", sum / 200000));
        checks.report("75% of the codes taken: 4 draws, more than 10 in 5.6%",
                      near(tries_stats(0.25).mean, 4) && near(std::pow(0.75, 10), 0.056, 5e-4));
    }

    checks.section("4. Poisson");
    {
        const std::vector<std::vector<double>> table = {{0.349, 0.387, 0.194, 0.057},
                                                        {0.366, 0.370, 0.185, 0.061},
                                                        {0.368, 0.368, 0.184, 0.061},
                                                        {0.368, 0.368, 0.184, 0.061}};
        bool ok = true;
        for (std::size_t r = 0; r < 4; ++r)
            for (std::size_t k = 0; k < 4; ++k) {
                const double n = std::pow(10, static_cast<double>(r) + 1), kk = static_cast<double>(k);
                ok &= near(r < 3 ? binomial(n, kk, 1 / n) : poisson(kk, 1), table[r][k], 5e-4);
            }
        checks.report("the table for 10, 100, 1,000 writes and the limit", ok);
        double worst = 0;
        for (int k = 0; k < 60; ++k) worst = worse(worst, std::abs(binomial(1e7, k, 20 / 1e7) - poisson(k, 20)));
        checks.report("ten million tries: the binomial is the Poisson distribution", worst < 1e-7);
        bool step = true, moments = true;
        for (const double a : {0.5, 3.0, 50.0}) {
            for (int k = 1; k < 100; ++k) step &= near(k * poisson(k, a), a * poisson(k - 1, a), 1e-12);
            moments &=
                near(from_probabilities([&](double k) { return poisson(k, a); }, 0, 300), poisson_stats(a), 1e-6);
        }
        checks.report("k · P(k) = λ · P(k − 1)", step);
        checks.report("mean λ and standard deviation √λ by adding up the probabilities", moments);
        double sixty = 1;
        for (int k = 0; k < 60; ++k) sixty -= poisson(k, 50);
        checks.report("50 crashes: ± 7.1; 60 is 1.4 and 100 is 7 standard deviations; 60 or more in 9%",
                      near(std::sqrt(50), 7.1, 0.05) && near(10 / std::sqrt(50), 1.4, 0.05) &&
                          near(50 / std::sqrt(50), 7, 0.1) && near(sixty, 0.09, 5e-3));
        checks.report("one lost write on average: 63% lose something", near(1 - poisson(0, 1), 0.63, 5e-3));
        const auto bursts = draw(100000, [&] { return 10.0 * static_cast<double>(rng.poisson(5)); });
        checks.report("5 causes with 10 reports each: 50 ± 22", near(measured(bursts), {50, 22.4}, 0.3),
                      f("{:.1f} ± {:.1f}", average(bursts), std_dev(bursts)));
        checks.report("canary: 90 instead of 60 is 3.9 standard deviations; a day without 3 errors: 5%",
                      near(30 / std::sqrt(60), 3.9, 0.05) && near(std::exp(-3), 0.05, 5e-4));
    }

    checks.section("5. Uniform");
    {
        bool whole = true;
        for (int n = 1; n <= 60; ++n)
            whole &= near(from_probabilities([&](double) { return 1.0 / n; }, 1, n), whole_uniform_stats(n), 1e-6);
        checks.report("whole numbers 1 to n: mean and standard deviation by listing, n = 1 to 60", whole);
        checks.report("1, 2, 3, 4: 2.5 ± 1.12", near(whole_uniform_stats(4), {2.5, 1.12}, 5e-3) &&
                                                    near(std::pow(whole_uniform_stats(4).sd, 2), 1.25));
        checks.report("the variance for width 1 is 1/12, and V = V/4 + 1/16",
                      near(area([](double x) { return (x - 0.5) * (x - 0.5); }, 0, 1), 1 / 12.0, 1e-9) &&
                          near(1 / 12.0, 1 / 48.0 + 1 / 16.0));
        checks.report("checkpoints: 30 ± 17 s, worst 10% from 54 s",
                      near(uniform_stats(0, 60), {30, 17.3}, 0.03) && near(0.9 * 60, 54));
        int close = 0;
        for (int i = 0; i < 400000; ++i) close += std::abs(rng.uniform(150, 300) - rng.uniform(150, 300)) < 10;
        checks.report("two timeouts less than 10 ms apart: 12.9%, not 7%",
                      near(1 - std::pow(140 / 150.0, 2), 0.129, 5e-4) && near(close / 400000.0, 0.129, 3e-3),
                      f("{:.1%}", close / 400000.0));
        const auto apart = draw(200000, [&] { return std::abs(rng.random() - rng.random()); });
        bool triangle = true;
        for (const double x : {0.1, 0.25, 0.5, 0.75, 0.9})
            triangle &= near(share(apart, [x](double v) { return v < x; }), 1 - (1 - x) * (1 - x), 4e-3);
        checks.report("the difference of two uniform numbers is triangular", triangle);
        checks.report("uniform from 1 million to 100 million: 91% above 10 million", near(90 / 99.0, 0.91, 5e-3));
        const auto logs = draw(100000, [&] { return std::exp(rng.uniform(std::log(1e6), std::log(1e8))); });
        checks.report("log-uniform: half of them above 10 million",
                      near(share(logs, [](double v) { return v > 1e7; }), 0.5, 0.01));
        checks.report("polling every 30 s: 15 s, 29.7 s, 3,333 clients after 10 s",
                      near(uniform_stats(0, 30).mean, 15) && near(0.99 * 30, 29.7) && near(10000 / 3.0, 3333, 0.5));
    }

    checks.section("6. Exponential");
    {
        checks.report("0.9¹⁰ = 0.349, (1 − 1/600)⁶⁰⁰ = 0.3676, e⁻¹ = 0.3679",
                      near(std::pow(0.9, 10), 0.349, 5e-4) && near(std::pow(1 - 1 / 600.0, 600), 0.3676, 5e-5) &&
                          near(std::exp(-1), 0.3679, 5e-5));
        checks.report("0.61 after 5 minutes, 0.14 after 20",
                      near(still_waiting(5, 10), 0.61, 5e-3) && near(still_waiting(20, 10), 0.14, 5e-3));
        checks.report("percentiles: median 0.69, p90 2.3, p99 4.6 means", near(-std::log(0.5), 0.69, 5e-3) &&
                                                                              near(-std::log(0.1), 2.3, 5e-3) &&
                                                                              near(-std::log(0.01), 4.6, 6e-3));
        const double step = 1e-6, rate = 0.1;
        checks.report("tiny steps: the geometric mean and standard deviation become 1/λ",
                      near(tries_stats(rate * step).mean * step, 10, 1e-9) &&
                          near(tries_stats(rate * step).sd * step, 10, 1e-5) &&
                          near(std::pow(1 - rate * step, 20 / step), std::exp(-2), 1e-6));
        const auto t = draw(400000, [&] { return rng.exponential(10); });
        const double old = share(t, [](double v) { return v > 10; }),
                     later = share(t, [](double v) { return v > 25; }) / old;
        checks.report("no memory: of those who waited 10 minutes, e^(−1.5) wait another 15",
                      near(later, std::exp(-1.5), 5e-3), f("{:.3f} and {:.3f}", later, std::exp(-1.5)));
        checks.report("standard deviation = mean, 37% above the mean",
                      near(measured(t), {10, 10}, 0.1) && near(old, 0.37, 5e-3));
        const auto first = draw(100000, [&] {
            double lo = 1e300;
            for (int i = 0; i < 20; ++i) lo = std::min(lo, rng.exponential(10));
            return lo;
        });
        checks.report("the first of 20 waits: again exponential, 20 times sooner",
                      near(measured(first), {0.5, 0.5}, 0.01) &&
                          near(share(first, [](double v) { return v > 1; }), std::exp(-2), 5e-3));
        int wins = 0;
        for (int i = 0; i < 200000; ++i) wins += rng.exponential(1 / 2.0) < rng.exponential(1 / 1.0);
        checks.report("rates 2 and 1: A is first in 2/3 of the races", near(wins / 200000.0, 2 / 3.0, 5e-3));
        const double job = 54 * 24 / 419.0;
        checks.report("Llama 3: one interruption in 3.1 h, 50,700 h or 5.8 years per GPU",
                      near(job, 3.1, 0.05) && near(job * 16384, 50700, 50) && near(job * 16384 / 8766, 5.8, 0.05),
                      f("{:.2f} h, {:.0f} h, {:.2f} years", job, job * 16384, job * 16384 / 8766));
        const auto erlang = draw(
            100000, [&] { return rng.exponential(1) + rng.exponential(1) + rng.exponential(1) + rng.exponential(1); });
        checks.report("Erlang, 4 waits in a row: mean 4, standard deviation / mean = 1/2",
                      near(measured(erlang), {4, 2}, 0.03));
        const auto hyper = draw(100000, [&] { return rng.random() < 0.9 ? rng.exponential(1) : rng.exponential(10); });
        checks.report("hyperexponential: standard deviation / mean above 1", std_dev(hyper) / average(hyper) > 1.5,
                      f("{:.2f}", std_dev(hyper) / average(hyper)));
        checks.report("Cassandra: 18.4 mean gaps; 2% per year is a rate of 0.0202",
                      near(8 * std::log(10), 18.4, 0.05) && near(-std::log(0.98), 0.0202, 5e-5) &&
                          near(1 - still_waiting(18.42, 1), 1 - 1e-8, 1e-10));
    }

    checks.section("7. The normal distribution");
    {
        const auto heads = [](double k) { return binomial(100, k, 0.5); };
        checks.report("4 coins: 1, 4, 6, 4, 1 of 16", near(binomial(4, 0, 0.5) * 16, 1) &&
                                                          near(binomial(4, 1, 0.5) * 16, 4) &&
                                                          near(binomial(4, 2, 0.5) * 16, 6));
        checks.report("100 coins: 0.0796, 0.0485, 0.0108, 0.0009",
                      near(heads(50), 0.0796, 5e-5) && near(heads(55), 0.0485, 5e-5) && near(heads(60), 0.0108, 5e-5) &&
                          near(heads(65), 0.0009, 5e-5));
        checks.report("each step costs more: 0.61, 0.22, 0.08", near(heads(55) / heads(50), 0.61, 5e-3) &&
                                                                    near(heads(60) / heads(55), 0.22, 5e-3) &&
                                                                    near(heads(65) / heads(60), 0.08, 5e-3));
        const std::vector<std::pair<double, double>> below = {{1, 0.841},   {1.28, 0.90}, {1.64, 0.95}, {1.96, 0.975},
                                                              {2.33, 0.99}, {2.5, 0.994}, {3, 0.9987},  {4, 0.99997}};
        bool ok = true;
        for (const auto& [z, share] : below)
            ok &= near(normal_cdf(z), share, 5.5e-4) && near(area(bell, -12, z), normal_cdf(z), 1e-8);
        checks.report("the table of Φ, also by adding up the area", ok);
        checks.report("above 2.5: 0.62%, once in 160. Above 5.61: 1 in 100 million",
                      near(1 - normal_cdf(2.5), 0.0062, 5e-5) && near(1 / (1 - normal_cdf(2.5)), 160, 2) &&
                          near(0.5 * std::erfc(5.61 / std::sqrt(2.0)) * 1e8, 1, 0.02));
        checks.report("68%, 95% and 99.7% within 1, 2 and 3", near(2 * normal_cdf(1) - 1, 0.68, 5e-3) &&
                                                                  near(2 * normal_cdf(2) - 1, 0.95, 5e-3) &&
                                                                  near(2 * normal_cdf(3) - 1, 0.997, 5e-4));
        bool factor = true, halves = true;
        for (int d = 0; d < 20; ++d) {
            const double n = 1000, k = n / 2 + d;
            factor &= near((n - k) / (k + 1), 1 - (2 * d + 1) / (n / 2 + d + 1), 1e-12) &&
                      near((2 * d + 1) / (n / 2), (d + 0.5) / (n / 4), 1e-12);
            double sum = 0;
            for (int j = 0; j < d; ++j) sum += j + 0.5;
            halves &= near(sum, d * d / 2.0);
        }
        checks.report("one step out: the factor of the text; the steps add up to d²/2", factor && halves);
        checks.report("55 of 100 heads: 0.0483 from the bell, 0.0485 exactly",
                      near(heads(50) * std::exp(-0.5), 0.0483, 5e-5));
        double worst = 0;
        const Stats many = binomial_stats(1e6, 0.5);
        for (int d = -1500; d <= 1500; d += 100)
            worst = worse(worst, std::abs(binomial(1e6, 5e5 + d, 0.5) * many.sd - bell(d / many.sd)));
        checks.report("a million coins lie on the curve", worst < 1e-6, f("largest distance {:.1e}", worst));
        checks.report(
            "area 1, variance 1; the slope of −zφ is z²φ − φ",
            near(area(bell, -12, 12), 1, 1e-9) &&
                near(area([](double z) { return z * z * bell(z); }, -12, 12), 1, 1e-9) &&
                near((-1.301 * bell(1.301) + 1.299 * bell(1.299)) / 0.002, (1.3 * 1.3 - 1) * bell(1.3), 1e-6));
        std::vector<double> z, half;
        for (int i = 0; i < 300000; ++i) {
            const double r = std::sqrt(-2 * std::log(1 - rng.random()));
            z.push_back(r * std::cos(2 * 3.14159265358979323846 * rng.random()));
            half.push_back(r * r / 2);
        }
        checks.report("Box-Muller gives bell numbers",
                      near(measured(z), {0, 1}, 0.01) &&
                          near(share(z, [](double v) { return v > 1.96; }), 0.025, 1e-3) &&
                          near(share(half, [](double v) { return v > 1; }), std::exp(-1), 5e-3));
        checks.report("wrong in 0.51% of the gaps is once in 200", near(1 / 0.0051, 200, 5));
        checks.report("backup: 246.6 GB cover 99%, 13 of 10,000 nights above 260",
                      near(200 + 2.33 * 20, 246.6) && near(200 + normal_quantile(0.99) * 20, 246.6, 0.1) &&
                          near(1e4 * (1 - normal_cdf(3)), 13, 0.6));
        const double cube = 99 * std::pow(1 - 2 / (9 * 99.0) + normal_quantile(0.999) * std::sqrt(2 / (9 * 99.0)), 3);
        checks.report("the cube root trick for chi-square: 148 for 99 degrees of freedom, like the exact limit 148.23",
                      near(cube, 148, 0.5) && near(chi2_sf(148.23, 99), 0.001, 1e-6) && near(cube, 148.23, 0.1),
                      f("{:.2f}", cube));
    }

    checks.section("8. Lognormal");
    {
        const std::vector<double> four = {160, 40, 40, 10};
        checks.report("two doublings or halvings: median 40, mean 62.5",
                      near(median(four), 40) && near(average(four), 62.5));
        const double mu = std::log(40.0), sigma = 0.7;
        const Stats s = lognormal_stats(mu, sigma);
        checks.report("answers: mean 51.1, standard deviation 40.6, p99 204 tokens",
                      near(s, {51.1, 40.6}, 0.05) && near(lognormal_quantile(0.99, mu, sigma), 204, 0.5) &&
                          near(40 * std::exp(1.63), 204, 0.5));
        const auto x = draw(400000, [&] { return rng.lognormal(mu, sigma); });
        checks.report("simulated answers agree", near(measured(x), s, 0.5) && near(median(x), 40, 0.3),
                      f("{:.1f} ± {:.1f}, median {:.1f}", average(x), std_dev(x), median(x)));
        checks.report("1,000 answers: 51,000 tokens and not 40,000", near(1000 * s.mean, 51000, 200));
        checks.report(
            "68% within a factor of 2",
            near(std::exp(0.7), 2, 0.02) &&
                near(share(x, [](double v) { return v > 40 / std::exp(0.7) && v < 40 * std::exp(0.7); }), 0.68, 5e-3));
        bool square = true, mean = true;
        for (const double a : {0.3, 0.7, 1.5}) {
            for (double v = -3; v <= 3; v += 0.25)
                square &= near(a * v - v * v / 2, a * a / 2 - (v - a) * (v - a) / 2, 1e-12);
            mean &= near(area([a](double v) { return std::exp(a * v) * bell(v); }, -15, 15), std::exp(a * a / 2), 1e-8);
        }
        checks.report("completing the square; the average of e^(σZ) is e^(σ²/2)", square && mean);
        const double c = 0.5, s2 = std::log(1 + c * c);
        checks.report("from mean and ratio c back to μ and σ",
                      near(lognormal_stats(std::log(7.0) - s2 / 2, std::sqrt(s2)), {7, 3.5}, 1e-9));
        checks.report("caching: mean 0.5 ms with σ = 0.5 has the median 0.44 ms",
                      near(0.5 * std::exp(-0.125), 0.44, 2e-3));
        const double own = std::log(5.0) / 2.33;
        checks.report("p50 = 20 and p99 = 100 ms: σ = 0.69, mean 25.4 ms",
                      near(own, 0.69, 5e-3) && near(20 * std::exp(own * own / 2), 25.4, 0.05));
        checks.report(
            "the average of the logarithms leads back to the median",
            near(
                std::exp(average(std::vector<double>{std::log(160.0), std::log(40.0), std::log(40.0), std::log(10.0)})),
                40, 1e-9));
    }

    checks.section("9. Zipf, Pareto and the 80/20 rule");
    {
        const double H5 = harmonic(5);
        checks.report("five items: sum 2.283, shares 43.8%, 21.9%, 14.6%, 10.9%, 8.8%, two of five 66%",
                      near(H5, 2.283, 5e-4) && near(1 / H5, 0.438, 5e-4) && near(1 / H5 / 2, 0.219, 5e-4) &&
                          near(1 / H5 / 3, 0.146, 5e-4) && near(1 / H5 / 4, 0.109, 6e-4) &&
                          near(1 / H5 / 5, 0.088, 5e-4) && near(1.5 / H5, 0.66, 5e-3));
        double direct = 0;
        for (double i = 3e6; i >= 1; --i) direct += std::pow(i, -0.8);
        checks.report("the fast sum for many items is exact", near(harmonic(3e6, 0.8), direct, 1e-8));
        checks.report("a million items, cache for 10,000: 9.79 / 14.39 = 68%",
                      near(harmonic(1e4), 9.79, 5e-3) && near(harmonic(1e6), 14.39, 5e-3) &&
                          near(harmonic(1e4) / harmonic(1e6), 0.68, 5e-4));
        checks.report("the shortcut ln n + 0.577 gives 68% too",
                      near((std::log(1e4) + 0.577) / (std::log(1e6) + 0.577), 0.68, 5e-4));
        checks.report("other exponents: 16% for 0.6, 36% for 0.8, 91% for 1.2",
                      near(harmonic(1e4, 0.6) / harmonic(1e6, 0.6), 0.16, 5e-3) &&
                          near(harmonic(1e4, 0.8) / harmonic(1e6, 0.8), 0.36, 5e-3) &&
                          near(harmonic(1e4, 1.2) / harmonic(1e6, 1.2), 0.91, 5e-3));
        checks.report("figure: item 1 gets 6.9% of the reads, item 10 a tenth of that",
                      near(1 / harmonic(1e6), 0.069, 6e-4));
        bool pareto = true;
        for (const double a : {2.5, 4.0}) {
            const double m = 3, end = 3e6;  // beyond the end the rest of the tail is added by formula
            const Fn log_scale = [&](double u) { return std::pow(m / std::exp(u), a) * std::exp(u); };
            const Fn log_square = [&](double u) { return 2 * std::exp(2 * u) * std::pow(m / std::exp(u), a); };
            const double mean = m + area(log_scale, std::log(m), std::log(end)),
                         square = m * m + area(log_square, std::log(m), std::log(end));
            const double rest = 2 * std::pow(m, a) * std::pow(end, 2 - a) / (a - 2);
            pareto &= near({mean, std::sqrt(square + rest - mean * mean)}, pareto_stats(m, a), 1e-4);
        }
        checks.report("Pareto: mean and standard deviation from the area under P(X > x)", pareto);
        checks.report("infinite for small exponents", std::isinf(pareto_stats(1, 1).mean) &&
                                                          std::isinf(pareto_stats(1, 2).sd) &&
                                                          !std::isinf(pareto_stats(1, 1.16).mean));
        const double e = std::log(0.8) / std::log(0.2), a = 1 / (1 - e);
        checks.report("80/20: 1 − 1/α = 0.139, α = 1.16; top 40% hold 88%, top 4% 64%, top 0.8% 51%",
                      near(e, 0.139, 5e-4) && near(a, 1.16, 5e-3) && near(std::pow(0.4, e), 0.88, 1e-3) &&
                          near(std::pow(0.04, e), 0.64, 1e-9) && near(std::pow(0.008, e), 0.512, 1e-9));
        checks.report("mean 7.2, median 1.8 times the smallest, 90% below the mean",
                      near(pareto_stats(1, a).mean, 7.2, 0.05) && near(std::pow(2, 1 / a), 1.8, 0.05) &&
                          near(1 - std::pow(pareto_stats(1, a).mean, -a), 0.90, 5e-3));
        // A long list of items with sizes (N/r)^(1/α): the top fifth holds 80% and the list is Zipf's law with s = 1/α.
        const double all = harmonic(1e9, 1 / 3.0), top = harmonic(2e8, 1 / 3.0);
        checks.report("by rank: for α = 3 the top 20% hold 0.2^(1 − 1/3) of the total",
                      near(top / all, std::pow(0.2, 2 / 3.0), 1e-5));
        const auto gini = [](const std::vector<double>& v) {
            double d = 0;
            for (const double x : v)
                for (const double y : v) d += std::abs(x - y);
            return d / 2 / static_cast<double>(v.size() * v.size()) / average(v);
        };
        const double curve = area([&](double q) { return std::pow(q, e); }, 0,
                                  1);  // Gini = 2 · area between the 80/20 curve and the diagonal
        checks.report("Gini: 1, 1, 8 give 0.47, the 80/20 Pareto 0.76", near(gini({1, 1, 8}), 0.47, 5e-3) &&
                                                                            near(2 * curve - 1, 0.76, 5e-3) &&
                                                                            near(2 * curve - 1, 1 / (2 * a - 1), 1e-6));
        checks.report("100,000 keys: 12.09, hottest 8.3%, top 1,000 62%",
                      near(harmonic(1e5), 12.09, 5e-3) && near(harmonic(1e3), 7.49, 5e-3) &&
                          near(1 / harmonic(1e5), 0.083, 5e-4) && near(harmonic(1e3) / harmonic(1e5), 0.62, 5e-3));
    }

    checks.section("10. Sampling without putting back");
    {
        int misses = 0, pairs = 0;
        for (int a = 0; a < 5; ++a)
            for (int b = a + 1; b < 5; ++b) {
                ++pairs;
                misses += a >= 2;
            }
        checks.report("5 servers, 2 have the write, 2 are asked: 3 of 10 pairs miss it",
                      pairs == 10 && misses == 3 && near(hypergeometric(5, 2, 2, 0), 0.3));
        bool pmf = true, moments = true, covariance = true;
        for (unsigned N = 2; N <= 9; ++N)
            for (unsigned K = 1; K < N; ++K)
                for (unsigned n = 2; n <= N; ++n) {
                    std::vector<double> count(N + 1);
                    double groups = 0, both = 0;
                    for (unsigned m = 0; m < (1u << N); ++m) {  // the things 0 .. K-1 are the marked ones
                        if (std::popcount(m) != static_cast<int>(n)) continue;
                        ++groups;
                        const double marked = std::popcount(m & ((1u << K) - 1));
                        ++count[static_cast<std::size_t>(marked)];
                        both += marked * (marked - 1) / n / (n - 1);  // two random draws of this group are both marked
                    }
                    for (unsigned k = 0; k <= N; ++k) pmf &= near(count[k] / groups, hypergeometric(N, K, n, k), 1e-12);
                    moments &=
                        near(from_probabilities([&](double k) { return count[static_cast<std::size_t>(k)] / groups; },
                                                0, static_cast<int>(N)),
                             hypergeometric_stats(N, K, n), 1e-7);
                    const double p = static_cast<double>(K) / N;
                    covariance &= near(both / groups - p * p, -p * (1 - p) / (N - 1), 1e-12);
                }
        checks.report("the formula equals the list of all groups, N = 2 to 9", pmf);
        checks.report("mean nK/N and the standard deviation from the same lists", moments);
        checks.report("two draws have the covariance −v/(N − 1)", covariance);
        checks.report("the example has the mean 0.8", near(hypergeometric_stats(5, 2, 2).mean, 0.8));
        checks.report("100 workers: 77.0% share none, 21% one, 23% at least one, 1 in 75 million all five",
                      near(hypergeometric(100, 5, 5, 0), 0.770, 5e-4) &&
                          near(hypergeometric(100, 5, 5, 1), 0.21, 5e-3) &&
                          near(1 - hypergeometric(100, 5, 5, 0), 0.23, 5e-3) &&
                          near(1 / hypergeometric(100, 5, 5, 5), 75287520, 1));
        checks.report("with putting back: 0.774, close; but all five 1 in 3.2 million instead of 1 in 75 million",
                      near(std::pow(0.95, 5), 0.774, 5e-4) && near(1 / std::pow(0.05, 5), 3.2e6, 1));
        checks.report("7 good runs of 10, pick 3: 0.292 and not 34%",
                      near(7 / 10.0 * 6 / 9 * 5 / 8, 0.292, 5e-4) &&
                          near(choose(7, 3) / choose(10, 3), 7 / 10.0 * 6 / 9 * 5 / 8, 1e-12) &&
                          near(std::pow(0.7, 3), 0.34, 5e-3));
        checks.report("pass@3 with 4 correct of 10: 1 − 20/120 = 5/6",
                      near(choose(6, 3), 20) && near(choose(10, 3), 120) && near(1 - 20 / 120.0, 0.83, 5e-3));
    }

    checks.section("11. The fastest, the slowest, the k-th");
    {
        checks.report("two calls: 0.81, 0.09, 0.09, 0.01; both 0.19 slow, first 0.01 slow",
                      near(0.9 * 0.9, 0.81) && near(0.9 * 0.1, 0.09) && near(1 - 0.81, 0.19));
        bool ok = true;
        for (int n = 1; n <= 9; ++n)
            for (const double p : {0.2, 0.7, 0.99})
                for (int k = 1; k <= n; ++k) {
                    double done = 0;  // list all patterns "done / still running"
                    for (unsigned m = 0; m < (1u << n); ++m)
                        if (std::popcount(m) >= k)
                            done += std::pow(p, std::popcount(m)) * std::pow(1 - p, n - std::popcount(m));
                    ok &= near(at_least(n, k, p), done, 1e-12);
                    if (k == n) ok &= near(done, std::pow(p, n), 1e-12);
                    if (k == 1) ok &= near(done, 1 - std::pow(1 - p, n), 1e-12);
                }
        checks.report("pⁿ, 1 − (1 − p)ⁿ and the sum for the k-th equal the list of all patterns", ok);
        checks.report("100 calls: 0.99¹⁰⁰ = 0.366, 63% of the pages are slow, 37% meet the p99 of a call",
                      near(std::pow(0.99, 100), 0.366, 5e-4) && near(1 - std::pow(0.99, 100), 0.634, 5e-4));
        checks.report("half of the pages are slow from 69 calls on, with 0.1% from 693",
                      std::pow(0.99, 68) > 0.5 && std::pow(0.99, 69) < 0.5 && std::pow(0.999, 692) > 0.5 &&
                          std::pow(0.999, 693) < 0.5);
        checks.report("the p99 of the page is the p99.99 of a call, its median the p99.3",
                      near(std::pow(0.99, 0.01), 0.9999, 5e-6) && near(std::pow(0.5, 0.01), 0.993, 5e-4));
        const std::vector<std::vector<double>> table = {
            {1, 10, 32, 1}, {10, 21, 47, 9.6}, {100, 34, 64, 63}, {1000, 49, 84, 99.996}};
        bool rows = true;
        for (const auto& r : table)
            rows &= near(lognormal_quantile(std::pow(0.5, 1 / r[0]), std::log(10.0), 0.5), r[1], 0.51) &&
                    near(lognormal_quantile(std::pow(0.99, 1 / r[0]), std::log(10.0), 0.5), r[2], 0.51) &&
                    near(100 * (1 - std::pow(0.99, r[0])), r[3], r[0] > 500 ? 5e-4 : 0.5);
        checks.report("the table for 1, 10, 100 and 1,000 lognormal calls", rows);
        const auto page = draw(20000, [&] {
            double worst = 0;
            for (int i = 0; i < 100; ++i) worst = std::max(worst, rng.lognormal(std::log(10.0), 0.5));
            return worst;
        });
        checks.report("20,000 simulated pages with 100 calls agree",
                      near(median(page), 34.2, 0.3) && near(percentile(page, 99), 64.2, 2),
                      f("p50 {:.1f}, p99 {:.1f} ms", median(page), percentile(page, 99)));
        checks.report("a second copy: 0.0001 per call, 1% of the pages",
                      near(1 - std::pow(1 - 0.0001, 100), 0.01, 1e-4));
        const double two = 1 - at_least(4, 2, 0.99), four = 1 - at_least(4, 4, 0.99);
        checks.report("2 of 4 followers: 0.000004 slow; all 4: 0.039, almost ten thousand times as often",
                      near(two, 4e-6, 5e-8) && near(two, 4 * std::pow(0.01, 3) * 0.99 + std::pow(0.01, 4), 1e-15) &&
                          near(four, 0.039, 5e-4) && near(four / two, 9925, 5));
        const Fn F = [](double t) { return normal_cdf((std::log(t) - std::log(10.0)) / 0.5); };
        checks.report("figure: p99 of the fastest 13, second 17, one alone 32, slowest of four 41 ms",
                      near(at_least(4, 1, F(12.7)), 0.99, 1e-3) && near(at_least(4, 2, F(17.13)), 0.99, 1e-3) &&
                          near(F(32.0), 0.99, 1e-4) && near(at_least(4, 4, F(40.7)), 0.99, 1e-3));
        checks.report("three followers 1.83, 100 calls 5.2 times the mean",
                      near(kth_wait_stats(3, 3).mean, 1.83, 5e-3) && near(kth_wait_stats(100, 100).mean, 5.2, 0.05) &&
                          near(harmonic(3), 1 / 3.0 + 1 / 2.0 + 1, 1e-12));
        bool waits = true, points = true;
        for (const int k : {1, 3, 5}) {
            std::vector<double> w, u, range;
            for (int r = 0; r < 60000; ++r) {
                double a[5], b[5];
                for (int i = 0; i < 5; ++i) {
                    a[i] = rng.exponential(1);
                    b[i] = rng.random();
                }
                std::sort(a, a + 5);
                std::sort(b, b + 5);
                w.push_back(a[k - 1]);
                u.push_back(b[k - 1]);
                range.push_back(b[4] - b[0]);
            }
            waits &= near(measured(w), kth_wait_stats(5, k), 0.02);
            points &= near(average(u), k / 6.0, 5e-3) && near(average(range), 4 / 6.0, 5e-3);
        }
        checks.report("the k-th of 5 exponential waits: mean and standard deviation by simulation", waits);
        checks.report("the k-th of 5 uniform numbers is at k/6, the smallest and the largest are 4/6 apart", points);
        const auto apart = draw(200000, [&] { return std::abs(rng.random() - rng.random()); });
        checks.report("two random points are 1/3 apart", near(average(apart), 1 / 3.0, 3e-3));
        const double best = area([](double z) { return z * 12 * bell(z) * std::pow(normal_cdf(z), 11); }, -10, 10);
        checks.report("the best of 12 random scores: 1.63 standard deviations above the mean", near(best, 1.63, 5e-3),
                      f("{:.3f}", best));
        checks.report("three replicas at 5%: 14.3%, 0.0125%, 0.7%", near(1 - std::pow(0.95, 3), 0.143, 5e-4) &&
                                                                        near(std::pow(0.05, 3), 0.000125, 1e-12) &&
                                                                        near(1 - at_least(3, 2, 0.95), 0.007, 5e-4));
    }

    checks.section("12. Mixtures");
    {
        std::vector<double> servers(98, 0.2);
        servers.push_back(30);
        servers.push_back(90);
        checks.report("98 fast servers, 30 s and 90 s: median 0.2, the 99th 30 s, mean 1.4 s",
                      near(median(servers), 0.2) && near(servers[98], 30) && near(average(servers), 1.4, 5e-3));
        const double mean = 0.98 * 0.2 + 0.02 * 60, inside = 0.02 * 120 * 120 / 12,
                     between = 0.98 * std::pow(0.2 - mean, 2) + 0.02 * std::pow(60 - mean, 2);
        checks.report("2% within 120 s: mean 1.4 s, standard deviation 9.7 s, almost seven times the mean",
                      near(mean, 1.4, 5e-3) && near(std::sqrt(inside + between), 9.7, 0.05) &&
                          near(std::sqrt(inside + between) / mean, 7, 0.06));
        const auto t = draw(400000, [&] { return rng.random() < 0.02 ? rng.uniform(0, 120) : 0.2; });
        checks.report("simulated: mean, standard deviation and p99 = 60 s",
                      near(measured(t), {1.4, 9.7}, 0.1) && near(percentile(t, 99), 60, 2.5),
                      f("{:.2f} ± {:.2f} s, p99 {:.1f} s", average(t), std_dev(t), percentile(t, 99)));
        const auto p99 = [](double w) { return w < 0.01 ? 0.2 : 120 * (1 - 0.01 / w); };
        checks.report("the cliff: 0.2, 0.2, 10.9, 60, 96, 108 s",
                      near(p99(0.005), 0.2) && near(p99(0.009), 0.2) && near(p99(0.011), 10.9, 0.05) &&
                          near(p99(0.02), 60) && near(p99(0.05), 96) && near(p99(0.1), 108));
        checks.report("20 hosts: average of the p99s 59.5 ms, real p99 1,000 ms",
                      near((19 * 10 + 1000) / 20.0, 59.5) && 1 / 20.0 > 0.01);
        const auto third = draw(200000, [&] {
            double u[7];
            for (double& v : u) v = rng.random();
            std::sort(u, u + 7);
            return u[2];
        });
        checks.report("Beta(3, 5) is the third smallest of 7 uniform numbers, with mean 3/8",
                      near(average(third), 3 / 8.0, 2e-3) &&
                          near(share(third, [](double v) { return v < 0.3; }), beta_inc(3, 5, 0.3), 5e-3));
        const auto gumbel = draw(30000, [&] {
            double hi = 0;
            for (int i = 0; i < 500; ++i) hi = std::max(hi, rng.standard_exponential());
            return hi - std::log(500.0);
        });
        checks.report("the largest of 500 waits minus ln 500: 0.577 on average (Gumbel)",
                      near(average(gumbel), 0.577, 0.03) &&
                          near(share(gumbel, [](double v) { return v <= 0; }), std::exp(-1), 0.01),
                      f("{:.3f}", average(gumbel)));
        const auto chi = draw(100000, [&] {
            double s = 0;
            for (int i = 0; i < 5; ++i) s += std::pow(rng.standard_normal(), 2);
            return s;
        });
        checks.report(
            "5 squared bell numbers: mean 5 (chi-square)",
            near(average(chi), 5, 0.05) && near(share(chi, [](double v) { return v > 9; }), chi2_sf(9, 5), 5e-3));
        checks.report("97% hits, misses between 20 and 80 ms: p99 = 60 ms",
                      near(20 + 60 * (1 - 0.01 / 0.03), 60, 1e-9));
    }

    checks.section("13. Practice and interview answers");
    {
        checks.report("20 calls at 0.1: ± 1.34; three shards at 0.9: 27% slow",
                      near(binomial_stats(20, 0.1), {2, 1.34}, 5e-3) && near(1 - std::pow(0.9, 3), 0.271));
        checks.report("refresh every 40 s: 20 ± 11.5 s, worst 5% from 38 s",
                      near(uniform_stats(0, 40), {20, 11.5}, 0.05) && near(0.95 * 40, 38));
        double above = 1;
        for (int k = 0; k <= 130; ++k) above -= poisson(k, 100);
        checks.report("more than 130 errors: 2 false alarms per day by the bell, 2.5 exactly",
                      near(1440 * (1 - normal_cdf(3)), 2, 0.06) && near(1440 * above, 2.5, 0.05),
                      f("{:.2f}, {:.2f}", 1440 * (1 - normal_cdf(3)), 1440 * above));
        checks.report("a read over 100 ms was a miss: 200/209 = 0.96",
                      near(0.1 * 0.2 / (0.1 * 0.2 + 0.9 * 0.001), 0.96, 5e-3) &&
                          near(200 / 209.0, 0.1 * 0.2 / (0.1 * 0.2 + 0.9 * 0.001), 1e-12));
        checks.report("50 calls at 2%: 64%, with a second copy 2%",
                      near(1 - std::pow(0.98, 50), 0.64, 5e-3) && near(1 - std::pow(1 - 0.0004, 50), 0.02, 5e-4));
        checks.report("10,000 disks at 2%: 3.85 per week, 0.021 without a failure, one week per year",
                      near(200 / 52.0, 3.85, 5e-3) && near(std::exp(-200 / 52.0), 0.021, 5e-4) &&
                          near(52 * std::exp(-200 / 52.0), 1, 0.15));
        checks.report("5% slow queries with 0.1% slow calls: 51 shards",
                      near(std::log(0.95) / std::log(0.999), 51.3, 0.05) && 1 - std::pow(0.999, 51) <= 0.05 &&
                          1 - std::pow(0.999, 52) > 0.05);
        checks.report("p50 = 80, p99 = 800: σ = 0.99, mean 131",
                      near(std::log(10) / 2.33, 0.99, 5e-3) && near(80 * std::exp(0.99 * 0.99 / 2), 131, 0.5));
        checks.report("21 errors at 1 in 20: 1.05 kept on average, none in 34%",
                      near(21 / 20.0, 1.05) && near(std::pow(0.95, 21), 0.34, 5e-3));
        checks.report("130 instead of 100: 3 standard deviations; 1,300 instead of 1,000: 9.5",
                      near(30 / std::sqrt(100), 3) && near(300 / std::sqrt(1000), 9.5, 0.05));
        const double sigma = std::log(400 / 30.0) / 2.33;
        checks.report("p50 = 30, p99 = 400: σ = 1.1 and a mean of 56 ms",
                      near(sigma, 1.1, 0.02) && near(30 * std::exp(sigma * sigma / 2), 56, 0.5));
    }
    return checks.finish();
}
