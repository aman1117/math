/// Checks every formula and every number of statistics/README.md: by hand, by listing all cases, or
/// by simulation. If the text says it, this program computes it.
#include <functional>

#include "common/check.hpp"
#include "statistics/recipes.hpp"

using namespace lab;
using namespace statistics;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

const Values FIVE = {10, 8, 961, 12, 9}, TEN = {12, 14, 15, 15, 17, 18, 20, 25, 90, 300};

/// Requests with a long tail, as in the figures: median 50 ms, sigma 0.8.
double latency_at(double share) { return 50 * std::exp(0.8 * normal_quantile(share)); }
Values latencies(Generator& rng, std::size_t n) {
    Values v(n);
    for (double& x : v) x = 50 * std::exp(0.8 * rng.standard_normal());
    return v;
}

double distance_sum(const Values& v, double c, double power) {
    double s = 0;
    for (const double x : v) s += std::pow(std::abs(x - c), power);
    return s;
}
double share_up_to(const Values& v, double x) {
    return static_cast<double>(std::count_if(v.begin(), v.end(), [&](double y) { return y <= x; })) /
           static_cast<double>(v.size());
}

double harmonic(const Values& v) {
    double s = 0;
    for (const double x : v) s += 1 / x;
    return static_cast<double>(v.size()) / s;
}
double geometric(const Values& v) {
    double s = 0;
    for (const double x : v) s += std::log(x);
    return std::exp(s / static_cast<double>(v.size()));
}

/// All k-element subsets of 1..n, each in increasing order.
void subsets(int n, int k, const std::function<void(const Values&)>& visit, Values chosen = {}, int from = 1) {
    if (static_cast<int>(chosen.size()) == k) return visit(chosen);
    for (int i = from; i <= n; ++i) {
        chosen.push_back(i);
        subsets(n, k, visit, chosen, i + 1);
        chosen.pop_back();
    }
}

/// P(exactly c successes in n tries).
double binomial(int n, int c, double p) {
    return std::exp(log_factorial(n) - log_factorial(c) - log_factorial(n - c) + c * std::log(p) +
                    (n - c) * std::log(1 - p));
}
/// Exact probability that the interval contains the true share p: add up all possible results.
double coverage(Interval (*recipe)(double, double, double), int n, double p) {
    double sum = 0;
    for (int c = 0; c <= n; ++c)
        if (recipe(c, n, 1.96).contains(p)) sum += binomial(n, c, p);
    return sum;
}

/// The share u for which the k-th smallest of n values lies below the u-quantile with probability `chance`.
double place_quantile(double k, double n, double chance) {
    double lo = 0, hi = 1;
    for (int i = 0; i < 60; ++i) {
        const double mid = (lo + hi) / 2;
        (beta_inc(k, n - k + 1, mid) < chance ? lo : hi) = mid;
    }
    return (lo + hi) / 2;
}

double mean_of(const Values& v) { return average(v); }
double median_of(const Values& v) { return median(v); }

}  // namespace

int main() {
    Checks checks("Statistics");
    Generator rng(0);

    checks.section("1. Mean and median");
    checks.report("10, 8, 961, 12, 9 ms: mean 200, median 10", near(average(FIVE), 200) && near(median(FIVE), 10));
    checks.report("with 11 instead of 961 both are 10; the median of 8, 9, 10, 12 is 9.5",
                  near(average(Values{10, 8, 11, 12, 9}), 10) && near(median(Values{10, 8, 11, 12, 9}), 10) &&
                      near(median(Values{8, 9, 10, 12}), 9.5));
    bool smallest = true, slope = true, squares = true;
    for (int run = 0; run < 200; ++run) {
        Values v(5 + static_cast<std::size_t>(rng.integers(0, 6)));
        for (double& x : v) x = static_cast<double>(rng.integers(0, 100));
        const double c = rng.uniform(0, 100), h = 1e-6;
        const double left = 100 * share_up_to(v, c), right = 100 - left, n = static_cast<double>(v.size());
        smallest &= distance_sum(v, c, 1) >= distance_sum(v, median(v), 1) - 1e-9;
        squares &= distance_sum(v, c, 2) >= distance_sum(v, average(v), 2) - 1e-9;
        slope &= near((distance_sum(v, c + h, 1) - distance_sum(v, c, 1)) / h, (left - right) / 100 * n, 1e-4);
    }
    checks.report("moving the centre changes the total distance by (values left) − (values right)", slope);
    const Values even = {8, 9, 10, 12};
    checks.report("four values: every centre from 9 to 10 has the same, smallest total distance",
                  near(distance_sum(even, 9, 1), 5) && near(distance_sum(even, 9.3, 1), 5) &&
                      near(distance_sum(even, 10, 1), 5) && distance_sum(even, 8.9, 1) > 5 &&
                      distance_sum(even, 10.1, 1) > 5);
    checks.report("the median has the smallest total distance, the mean the smallest total of squares (200 lists)",
                  smallest && squares);
    checks.report("one value grows by 950: the mean moves by 950 / 5 = 190",
                  near(average(FIVE) - average(Values{10, 8, 11, 12, 9}), 190));
    double middle = median(FIVE);
    Values away;
    for (const double x : FIVE) away.push_back(std::abs(x - middle));
    checks.report("range 953, MAD 2, robust standard deviation 3, sigma 381, geometric mean 24",
                  near(961 - 8, 953) && near(median(away), 2) && near(1.4826 * median(away), 3, 0.05) &&
                      near(std_dev(FIVE), 381, 0.6) && near(geometric(FIVE), 24, 0.3),
                  f("{:.2f}, {:.1f}, {:.1f}", 1.4826 * median(away), std_dev(FIVE), geometric(FIVE)));
    checks.report("half of a bell curve lies within 0.6745 sigma, and 1 / 0.6745 = 1.4826",
                  near(normal_quantile(0.75), 0.6745, 5e-5) && near(1 / normal_quantile(0.75), 1.4826, 5e-5));
    const Values many = latencies(rng, 400000);
    checks.report("lognormal: the median is the mean times exp(−sigma²/2)",
                  near(median(many) / average(many), std::exp(-0.32), 0.006),
                  f("{:.3f} and {:.3f}", median(many) / average(many), std::exp(-0.32)));
    checks.report("60% of the requests at 10 ms, 40% at 1,000 ms: median 10",
                  near(median(Values{10, 10, 10, 1000, 1000}), 10));
    const Values sets = {1, 1, 2, 2, 3, 591};
    checks.report("a million sets of ids: 800 MB with the mean, 16 MB with the median",
                  near(average(sets) * 1e6 * 8 / 1e6, 800) && near(median(sets) * 1e6 * 8 / 1e6, 16));

    checks.section("2. Percentiles");
    checks.report("nearest rank: p50 = 17, p90 = 90, p99 = 300", near(nearest_rank(TEN, 0.5), 17) &&
                                                                     near(nearest_rank(TEN, 0.9), 90) &&
                                                                     near(nearest_rank(TEN, 0.99), 300));
    checks.report("inclusive: 17.5, 111, 281, the same as percentile() of the library",
                  near(linear_inclusive(TEN, 0.5), 17.5) && near(linear_inclusive(TEN, 0.9), 111) &&
                      near(linear_inclusive(TEN, 0.99), 281.1, 1e-6) && near(percentile(TEN, 90), 111));
    checks.report(
        "exclusive: 17.5, 279, and the p99 would need place 10.89",
        near(linear_exclusive(TEN, 0.5), 17.5) && near(linear_exclusive(TEN, 0.9), 279) && near(0.99 * 11, 10.89));
    bool promise = true, tight = true, places = true, quick = true;
    for (int run = 0; run < 2000; ++run) {
        Values v(1 + static_cast<std::size_t>(rng.integers(0, 60)));
        for (double& x : v) x = static_cast<double>(rng.integers(0, 40));  // many equal values
        const Values s = sorted(v);
        const double n = static_cast<double>(v.size()), q = static_cast<double>(rng.integers(1, 100)) / 100,
                     p = nearest_rank(s, q);
        promise &= share_up_to(v, p) >= q - 1e-12 && 1 - share_up_to(v, p) <= 1 - q + 1e-12;
        tight &= share_up_to(v, p - 0.5) < q - 1e-12;
        for (const double place : {nearest_place(n, q), 1 + q * (n - 1), q * (n + 1)})
            places &= place >= q * n - 1e-9 && place < q * n + 1 + 1e-9;
        quick &= near(quick_percentile(v, q), p);
    }
    checks.report("at least the share q is at or below the percentile, at most 1 − q above it (2,000 lists)", promise);
    checks.report("no smaller number keeps this promise", tight);
    checks.report("the places of all three rules lie between qN and qN + 1", places);
    checks.report("nth_element gives the same value without sorting everything", quick);
    const Values big = sorted(latencies(rng, 10000));
    checks.report("with 10,000 requests the three rules agree",
                  near(nearest_rank(big, 0.9) / linear_exclusive(big, 0.9), 1, 1e-3) &&
                      near(linear_inclusive(big, 0.9) / linear_exclusive(big, 0.9), 1, 1e-3));
    checks.report("0.999^1000 = 0.37: no request above the true p99.9", near(std::pow(0.999, 1000), 0.37, 0.005));
    checks.report("the true p99.9 of the service is 592 ms, its p99 322 ms",
                  near(latency_at(0.999), 592, 0.5) && near(latency_at(0.99), 322, 0.5));
    bool ranges = true, wobbles = true;
    std::string shown;
    for (const auto& [n, lo, hi, plus] : {std::tuple<double, double, double, double>{1000, 380, 820, 2},
                                          {10000, 510, 680, 6},
                                          {100000, 565, 620, 20}}) {
        const double k = nearest_place(n, 0.999), a = latency_at(place_quantile(k, n, 0.025)),
                     b = latency_at(place_quantile(k, n, 0.975));
        ranges &= near(a, lo, 5) && near(b, hi, 6);
        wobbles &= near(1.96 * std::sqrt(n * 0.999 * 0.001), plus, 0.5);
        shown += f("{:.0f} to {:.0f}  ", a, b);
    }
    checks.report("1,000, 10,000 and 100,000 requests: 95% of all measurements lie in the ranges of the table", ranges,
                  shown);
    checks.report("requests above the true p99.9: 1 ± 2, 10 ± 6, 100 ± 20", wobbles);
    int inside = 0;
    for (int run = 0; run < 2000; ++run) {
        const double seen = quick_percentile(latencies(rng, 1000), 0.999);
        inside += seen >= 381 && seen <= 815;
    }
    checks.report("2,000 simulated measurements with 1,000 requests agree", near(inside / 2000.0, 0.95, 0.02),
                  f("{:.1%} inside", inside / 2000.0));
    checks.report("100 requests per second: 100,000 of them take 17 minutes", near(100000 / 100.0 / 60, 17, 0.4));
    checks.report("percentile ranks: 25 ms is at 80%, rank 1,843,227 of 100 million at 98.16%",
                  near(share_up_to(TEN, 25), 0.8) && near(1 - 1843227 / 1e8, 0.9816, 5e-5));
    bool whole = true;
    for (int n = 1; n <= 3000; ++n)
        for (int percent = 1; percent < 100; ++percent)
            whole &= nearest_place(n, percent / 100.0) == (percent * n + 99) / 100;
    checks.report("ceil(0.55 * 100) is 56; whole numbers give the right place", std::ceil(0.55 * 100) == 56 && whole);
    const Values twenty = {5, 6, 6, 7, 7, 8, 8, 8, 9, 9, 10, 10, 11, 12, 13, 15, 18, 24, 60, 210};
    checks.report("twenty requests: p50 = 9, p95 = 60, p99 = 210", near(nearest_rank(twenty, 0.5), 9) &&
                                                                       near(nearest_rank(twenty, 0.95), 60) &&
                                                                       near(nearest_rank(twenty, 0.99), 210));

    checks.section("3. Averages that mislead");
    checks.report("60 and 20 km/h over the same road: 120 s per km, 30 km/h",
                  near((60 + 180) / 2.0, 120) && near(harmonic({60, 20}), 30) && near(60 / 4.0 + 20 * 3 / 4.0, 30));
    checks.report(
        "geometric mean of 60 and 20: 34.6; of the factors 0.9 and 0.4: 0.6, not 0.65",
        near(geometric({60, 20}), 34.6, 0.05) && near(geometric({0.9, 0.4}), 0.6) && near(0.65 * 0.65, 0.42, 0.005));
    bool order = true, totals = true, fair = true;
    for (int run = 0; run < 2000; ++run) {
        Values v(2 + static_cast<std::size_t>(rng.integers(0, 6)));
        for (double& x : v) x = rng.uniform(0.1, 50);
        const double n = static_cast<double>(v.size()), h = harmonic(v), g = geometric(v), a = average(v);
        order &= h <= g + 1e-9 && g <= a + 1e-9;
        double time = 0, product = 1;
        for (const double x : v) {
            time += 1 / x;
            product *= x;
        }
        totals &= near(n / h, time, 1e-9 * time) && near(std::pow(g, n) / product, 1, 1e-9) &&
                  near(n * a, total(v), 1e-9 * n * a);
        // B better on each of three days, both versions weighted alike: B is better in total
        double wa = 0, wb = 0;
        for (int day = 0; day < 3; ++day) {
            const double w = rng.random(), rate = rng.random();
            wa += w * rate;
            wb += w * (rate + 0.01);
        }
        fair &= wb > wa;
    }
    checks.report("harmonic ≤ geometric ≤ arithmetic (2,000 lists)", order);
    checks.report("each mean keeps its total: the time, the product, the sum", totals);
    checks.report("precision 0.01 and recall 1: mean 0.505, F1 0.02",
                  near((0.01 + 1) / 2, 0.505) && near(harmonic({0.01, 1}), 0.02, 5e-4));
    checks.report("Simpson: B wins on both days (12 > 10, 3 > 2) and loses in total (4.5 < 7.1)",
                  12 / 100.0 > 90 / 900.0 && 15 / 500.0 > 10 / 500.0 && near(100 / 1400.0, 0.071, 5e-4) &&
                      near(27 / 600.0, 0.045));
    checks.report("the totals are weighted by 64% and 17% Fridays",
                  near(900 / 1400.0, 0.64, 0.005) && near(100 / 600.0, 0.17, 0.005) &&
                      near(900 / 1400.0 * 0.10 + 500 / 1400.0 * 0.02, 100 / 1400.0) &&
                      near(100 / 600.0 * 0.12 + 500 / 600.0 * 0.03, 27 / 600.0));
    checks.report("half and half: 6% for A, 7.5% for B; equal weights never turn the order around",
                  near((10 + 2) / 2.0, 6) && near((12 + 3) / 2.0, 7.5) && fair);
    int above = 0;
    for (int run = 0; run < 4000; ++run) above += static_cast<double>(rng.binomial(30000, 0.01)) / 30000 >= 0.011;
    checks.report("a filter that errs in 1% of the cases shows 1.1% or more in some tests", above > 50 && above < 400,
                  f("{} of 4,000 tests with 30,000 queries", above));
    checks.report("three files at 100, 50, 25 MB/s: 42.9, not 58.3; tokens: 2.75, not 2.5",
                  near(harmonic({100, 50, 25}), 42.9, 0.05) && near(175 / 3.0, 58.3, 0.05) &&
                      near((100 * 2.0 + 300 * 3.0) / 400, 2.75));

    checks.section("4. Histograms");
    Buckets h({0, 10, 25, 50, 100, 250, 500});
    for (const double x : TEN) h.add(x);
    checks.report("the ten requests: 0, 8, 0, 1, 0, 1", h.counts == Values{0, 8, 0, 1, 0, 1});
    checks.report("from the buckets: p90 = 100 ms, p99 = 475 ms",
                  near(h.quantile(0.9), 100) && near(h.quantile(0.99), 475));
    bool same_bucket = true, additive = true;
    for (int run = 0; run < 1000; ++run) {
        Buckets a(h.edges), b(h.edges), both(h.edges);
        Values all;
        for (int i = 0; i < 40; ++i) {
            const double x = std::min(499.0, std::exp(rng.normal(3.5, 1.2))), y = rng.uniform(0, 500);
            a.add(x);
            b.add(y);
            both.add(x);
            both.add(y);
            all.push_back(x);
            all.push_back(y);
        }
        a.merge(b);
        additive &= a.counts == both.counts;
        const double q = rng.uniform(0.01, 0.99), truth = nearest_rank(sorted(all), q), guess = a.quantile(q);
        const std::size_t i = a.bucket_of(truth);
        same_bucket &= guess >= a.edges[i] - 1e-9 && guess <= a.edges[i + 1] + 1e-9;
    }
    checks.report("the estimate lies in the bucket of the true percentile (1,000 data sets)", same_bucket);
    checks.report("adding the counts of two servers gives the histogram of all requests", additive);
    const auto cdf = [](double x) { return normal_cdf(std::log(x / 50) / 0.8); };
    const double read = 250 + 250 * (0.99 - cdf(250)) / (cdf(500) - cdf(250));
    checks.report("a true p99 of 322 ms is read as 401 ms from the bucket 250–500 ms", near(read, 401, 0.6),
                  f("{:.1f}", read));
    Values grown = {1};
    while (grown.back() < 1e5) grown.push_back(grown.back() * 1.1);
    Buckets log_buckets(grown);
    for (const double x : big) log_buckets.add(x);
    bool relative = near(grown[1] * 100, 110) && near(grown[2] * 100, 121);
    for (const double q : {0.1, 0.5, 0.9, 0.99, 0.999})
        relative &= std::abs(log_buckets.quantile(q) / nearest_rank(big, q) - 1) < 0.1;
    checks.report("edges that grow by 10% keep the error below 10% at every percentile", relative);
    Buckets third({0, 100, 200, 400});
    third.counts = {900, 60, 40};
    checks.report("900, 60, 40 requests: p95 = 183, p99 = 350, and exactly 96% up to 200 ms",
                  near(third.quantile(0.95), 183, 0.5) && near(third.quantile(0.99), 350) && near(960 / 1000.0, 0.96));

    checks.section("5. Moving and exponential averages");
    const Values spike = {10, 10, 10, 40, 10, 10, 10};
    checks.report("the window of 3: 10 10 10 20 20 20 10",
                  window_average(spike, 3) == Values{10, 10, 10, 20, 20, 20, 10});
    checks.report("half and half: 10 10 10 25 17.5 13.75 11.875",
                  exponential_average(spike, 0.5, 10) == Values{10, 10, 10, 25, 17.5, 13.75, 11.875});
    double weights = 0, age = 0, weight_squares = 0;
    for (int k = 0; k < 2000; ++k) {
        const double w = 0.1 * std::pow(0.9, k);
        weights += w;
        age += k * w;
        weight_squares += w * w;
    }
    checks.report("the weights 10%, 9%, 8.1%, 7.3%, ... add up to 100%",
                  near(weights, 1) && near(0.1 * std::pow(0.9, 3), 0.073, 5e-4));
    checks.report("the average age for beta = 0.9 is 9 steps, as in a window of 19",
                  near(age, 9, 1e-6) && near((19 - 1) / 2.0, 9));
    checks.report("the sum of the squared weights is 1/19 for both",
                  near(weight_squares, 1 / 19.0) && near(19 * (1 / 19.0) * (1 / 19.0), 1 / 19.0));
    bool pairs = true;
    for (const double beta : {0.5, 0.8, 0.95, 0.99}) {
        const double w = (1 + beta) / (1 - beta);
        pairs &= near(beta / (1 - beta), (w - 1) / 2, 1e-9) &&
                 near((1 - beta) * (1 - beta) / (1 - beta * beta), 1 / w, 1e-12);
    }
    checks.report("w = (1 + beta)/(1 − beta) has the same age and the same smoothness for every beta", pairs);
    Values noise(200000);
    for (double& x : noise) x = rng.standard_normal();
    const double smooth = variance(exponential_average(noise, 0.9, 0)), boxed = variance(window_average(noise, 19));
    checks.report("simulated noise: both averages keep 1/19 of the variance",
                  near(smooth * 19, 1, 0.05) && near(boxed * 19, 1, 0.05),
                  f("1/{:.1f} and 1/{:.1f}", 1 / smooth, 1 / boxed));
    checks.report("0.9^10 = 0.35", near(std::pow(0.9, 10), 0.35, 0.002));
    Values errors(60, 0.0);
    errors.insert(errors.end(), 60, 2.0);
    const Values hour = window_average(errors, 60);
    const auto rings =
        std::find_if(hour.begin(), hour.end(), [](double e) { return e >= 1.44; }) - hour.begin() - 60 + 1;
    checks.report("2% errors, alarm at 1.44% over the last hour: after 43 minutes",
                  near(60 * 1.44 / 2, 43.2) && rings == 44, f("43.2 minutes; minute by minute it is the {}th", rings));
    checks.report("everything fails: it rings within the first minute", 60 * 1.44 / 100 < 1);
    double m = 0;
    bool corrected = true;
    for (int t = 1; t <= 30; ++t) {
        m = 0.9 * m + 0.1 * 10;
        corrected &= near(m / (1 - std::pow(0.9, t)), 10) && (t > 1 || near(m, 1));
    }
    checks.report("starting at 0: the first average is 1; divided by 1 − beta^t it is always 10", corrected);
    checks.report("beta = 0.999 looks 999 steps back on average", near(0.999 / 0.001, 999, 1e-6));
    const Values repaired = exponential_average(Values(20, 0.0), 0.8, 100);
    checks.report("from 100 ms to below 10 ms with beta = 0.8: 11 requests",
                  repaired[9] > 10 && repaired[10] < 10 && near(std::log(0.1) / std::log(0.8), 10.3, 0.05));

    checks.section("6. Estimators");
    struct Tally {
        double sum = 0, squared_miss = 0, n = 0;
        Values all;
        void add(double guess, double truth) {
            sum += guess;
            squared_miss += (guess - truth) * (guess - truth);
            ++n;
            all.push_back(guess);
        }
        double mean() const { return sum / n; }
        double miss() const { return squared_miss / n; }
    };
    Tally rule1, rule2, rule3;
    subsets(5, 2, [&](const Values& s) {
        rule1.add(s[1], 5);
        rule2.add(1.5 * s[1] - 1, 5);
        rule3.add(2 * average(s) - 1, 5);
    });
    checks.report("5 orders, 2 seen, all 10 pairs: the average guesses are 4, 5 and 5",
                  rule1.n == 10 && near(rule1.mean(), 4) && near(rule2.mean(), 5) && near(rule3.mean(), 5));
    checks.report("variances 1, 2.25, 3 and average squared misses 2, 2.25, 3",
                  near(variance(rule1.all), 1) && near(variance(rule2.all), 2.25) && near(variance(rule3.all), 3) &&
                      near(rule1.miss(), 2) && near(rule2.miss(), 2.25) && near(rule3.miss(), 3));
    checks.report("average squared miss = bias² + variance",
                  near(rule1.miss(), (rule1.mean() - 5) * (rule1.mean() - 5) + variance(rule1.all)));
    bool unbiased = true, gaps = true;
    for (int n = 2; n <= 10; ++n)
        for (int k = 1; k <= n; ++k) {
            double guesses = 0, count = 0;
            Values gap(static_cast<std::size_t>(k) + 1, 0.0);
            subsets(n, k, [&](const Values& s) {
                guesses += s.back() * (1 + 1.0 / k) - 1;
                ++count;
                for (std::size_t i = 0; i <= s.size(); ++i)
                    gap[i] += (i < s.size() ? s[i] : n + 1) - (i > 0 ? s[i - 1] : 0) - 1;
            });
            unbiased &= near(guesses / count, n, 1e-9);
            for (const double g : gap) gaps &= near(g / count, static_cast<double>(n - k) / (k + 1), 1e-9);
        }
    checks.report("m (1 + 1/k) − 1 is right on average for every N ≤ 10 and every k", unbiased);
    checks.report("all k + 1 gaps hold (N − k)/(k + 1) unseen numbers on average", gaps);
    checks.report("5 of 1,000 orders seen: the largest number is 1000 − 5·1001/6 = 166 too low on average",
                  near(1000 - 5 * 1001 / 6.0, 166, 0.5));
    checks.report("19, 40, 42, 60: 74 orders. 8, 15, 21: 27 tickets",
                  near(60 * 1.25 - 1, 74) && near(21 * (1 + 1 / 3.0) - 1, 27));
    bool pass = true, too_high = true;
    for (const double p : {0.1, 0.5, 0.75, 0.9}) {
        double by_pairs = 0, plug_in = 0;
        for (int c = 0; c <= 8; ++c) {
            by_pairs += binomial(8, c, p) * choose(c, 2) / choose(8, 2);
            plug_in += binomial(8, c, p) * (c / 8.0) * (c / 8.0);
        }
        pass &= near(by_pairs, p * p, 1e-9);
        too_high &= plug_in > p * p + 1e-6;
    }
    checks.report("6 of 8 runs: 0.56 by squaring, 15/28 = 0.54 by pairs",
                  near(0.75 * 0.75, 0.56, 0.005) && near(choose(6, 2) / choose(8, 2), 0.54, 0.005) &&
                      near(choose(8, 2), 28) && near(choose(6, 2), 15));
    checks.report("counting pairs is unbiased, squaring the share is too high on average", pass && too_high);
    checks.report("shrinkage with k = 3: one car counts 25%, twelve cars 80%",
                  near(1 / 4.0, 0.25) && near(12 / 15.0, 0.8));
    const Values u = {0, 4, 5}, w = {1, 2, 6};
    checks.report(
        "same count, sum and sum of squares, but another median",
        near(total(u), total(w)) && near(distance_sum(u, 0, 2), distance_sum(w, 0, 2)) && median(u) != median(w));

    checks.section("7. Maximum likelihood");
    const auto four = [](double p) { return p * p * p * (1 - p); };
    checks.report("3 of 4: 0.0625, 0.0864, 0.1029, 0.1055, 0.1024, 0.0729",
                  near(four(0.5), 0.0625) && near(four(0.6), 0.0864) && near(four(0.7), 0.1029) &&
                      near(four(0.75), 0.1055, 5e-5) && near(four(0.8), 0.1024) && near(four(0.9), 0.0729));
    bool top = true, sharp = true;
    for (int n = 2; n <= 20; ++n)
        for (int c = 1; c < n; ++c) {
            const double best = static_cast<double>(c) / n, e = 1e-4;
            for (double p = 0.005; p < 1; p += 0.005)
                top &= log_likelihood(p, c, n - c) <= log_likelihood(best, c, n - c) + 1e-12;
            const double bend = (log_likelihood(best + e, c, n - c) - 2 * log_likelihood(best, c, n - c) +
                                 log_likelihood(best - e, c, n - c)) /
                                (e * e);
            sharp &= near(-bend / (n / (best * (1 - best))), 1, 1e-3);
        }
    checks.report("the best p is c/n for every n ≤ 20", top);
    bool edge = true;
    for (double p = 0.01; p < 0.985; p += 0.01)
        edge &= log_likelihood(p + 0.01, 7, 0) > log_likelihood(p, 7, 0) &&
                log_likelihood(p + 0.01, 0, 7) < log_likelihood(p, 0, 7);
    checks.report("7 of 7: the likelihood rises up to p = 1; 0 of 7: it falls from p = 0 on", edge);
    checks.report("the top bends by n / (p (1 − p)): sharper with more data", sharp);
    checks.report("the product of 1,000 probabilities of 0.4 is 0 in a double, the sum of logarithms is fine",
                  std::pow(0.4, 1000) == 0 && near(1000 * std::log(0.4), -916.3, 0.05));
    double area = 0;
    for (int i = 0; i < 10000; ++i) area += four((i + 0.5) / 10000) / 10000;
    checks.report("the likelihoods of all p add up to 0.05, not to 1", near(area, 0.05, 1e-6));
    double data_mean = 0, best_square = 1e300, best_absolute = 1e300, at_square = 0, at_absolute = 0;
    for (const double x : FIVE) data_mean += x / 5;
    for (double c = 0; c <= 400;
         c += 0.5) {  // minus the log-likelihood of a constant prediction, without the constant part
        if (distance_sum(FIVE, c, 2) / 2 < best_square) {
            best_square = distance_sum(FIVE, c, 2) / 2;
            at_square = c;
        }
        if (distance_sum(FIVE, c, 1) < best_absolute) {
            best_absolute = distance_sum(FIVE, c, 1);
            at_absolute = c;
        }
    }
    checks.report("bell-shaped noise leads to the mean, noise with density exp(−|x|)/2 to the median",
                  near(at_square, data_mean) && near(at_absolute, 10));
    checks.report("z = 2: p = 0.881, loss 0.13 if relevant, 2.13 if not",
                  near(sigmoid(2), 0.881, 5e-4) && near(-std::log(0.119), 2.13, 0.005) &&
                      near(logistic_loss(2, true), 0.13, 0.005) && near(logistic_loss(2, false), 2.13, 0.005));
    const auto odds = [](double z) { return sigmoid(z) / (1 - sigmoid(z)); };
    const double e = 1e-6;
    checks.report("one more unit multiplies the odds by e^w; the slope of the loss is p − y",
                  near(odds(0.3 + 0.7) / odds(0.3), std::exp(0.7), 1e-9) &&
                      near((logistic_loss(2 + e, true) - logistic_loss(2 - e, true)) / (2 * e), sigmoid(2) - 1, 1e-6) &&
                      near((logistic_loss(2 + e, false) - logistic_loss(2 - e, false)) / (2 * e), sigmoid(2), 1e-6));
    checks.report("18 of 20: −6.50 against −13.86, so 1,570 times more probable",
                  near(log_likelihood(0.9, 18, 2), -6.50, 0.005) && near(20 * std::log(0.5), -13.86, 0.005) &&
                      near(std::exp(7.36), 1570, 5) && near(18 * std::log(0.9), -1.896, 5.1e-4) &&
                      near(2 * std::log(0.1), -4.605, 5e-4));

    checks.section("8. Confidence intervals");
    const Interval seventy = simple_interval(70, 100);
    checks.report("70 of 100: standard error 0.046, interval 0.61 to 0.79",
                  near(std::sqrt(0.7 * 0.3 / 100), 0.046, 5e-4) && near(seventy.lo, 0.61, 0.002) &&
                      near(seventy.hi, 0.79, 0.002));
    checks.report("z is 1.96 for 95%, 1.645 for 90%, 2.576 for 99%", near(normal_quantile(0.975), 1.96, 5e-4) &&
                                                                         near(normal_quantile(0.95), 1.645, 5e-4) &&
                                                                         near(normal_quantile(0.995), 2.576, 5e-4));
    Generator teams(7);  // the seed of the figure
    int caught = 0;
    for (int i = 0; i < 50; ++i)
        caught += simple_interval(static_cast<double>(teams.binomial(100, 0.7)), 100).contains(0.7);
    checks.report("the figure: 47 of 50 intervals contain the truth", caught == 47);
    checks.report(
        "exact coverage: 95.0% for p = 0.7 and n = 100, only 64% for p = 0.95 and n = 20",
        near(coverage(simple_interval, 100, 0.7), 0.95, 5e-4) && near(coverage(simple_interval, 20, 0.95), 0.64, 0.005),
        f("{:.3f} and {:.3f}", coverage(simple_interval, 100, 0.7), coverage(simple_interval, 20, 0.95)));
    int hits = 0;
    for (int run = 0; run < 40000; ++run)
        hits += simple_interval(static_cast<double>(rng.binomial(100, 0.7)), 100).contains(0.7);
    checks.report("40,000 simulated tests agree", near(hits / 40000.0, 0.95, 0.005), f("{:.1%}", hits / 40000.0));
    checks.report("20 right answers of 20 happen in 36% of these tests, and then the interval has no width",
                  near(std::pow(0.95, 20), 0.36, 0.005) && simple_interval(20, 20).width() == 0);
    bool ends = true, honest = true;
    for (const int n : {5, 15, 40, 200})
        for (int c = 0; c <= n; ++c) {
            const Interval i = wilson_interval(c, n);
            for (const double p : {i.lo, i.hi})
                ends &= near(std::abs(static_cast<double>(c) / n - p), 1.96 * std::sqrt(std::max(0.0, p * (1 - p)) / n),
                             1e-7);
        }
    for (const double p : {0.7, 0.9, 0.95})
        for (const int n : {15, 20, 50, 100, 400}) honest &= coverage(wilson_interval, n, p) > 0.91;
    checks.report("the ends of the Wilson interval are exactly 1.96 of their own standard errors away", ends);
    checks.report("Wilson: 15 of 15 gives 80% to 100%, and the coverage stays above 91%",
                  near(wilson_interval(15, 15).lo, 0.80, 0.005) && near(wilson_interval(15, 15).hi, 1) && honest);
    int second = 0;
    for (int run = 0; run < 100000; ++run) second += std::abs(rng.standard_normal() - rng.standard_normal()) < 1.96;
    checks.report("a second test lands in the interval of the first in 83% of the cases",
                  near(2 * normal_cdf(1.96 / std::sqrt(2.0)) - 1, 0.83, 0.005) &&
                      near(second / 100000.0, 0.834, 0.005) && near(1.96 / std::sqrt(2.0), 1.39, 0.005));
    checks.report("two intervals can overlap although the difference is clear (difference 3, both errors 1)",
                  3 < 2 * 1.96 && 3 > 1.96 * std::sqrt(2.0));
    checks.report("few values: 2.78 for 5, 2.26 for 10, 2.05 for 30", near(t_two_sided(2.78, 4), 0.05, 5e-4) &&
                                                                          near(t_two_sided(2.26, 9), 0.05, 5e-4) &&
                                                                          near(t_two_sided(2.05, 29), 0.05, 1e-3));
    checks.report("rule of three: 300 clean runs, below 1%",
                  near(std::log(0.05), -3.0, 0.005) && near(1 - std::pow(0.05, 1 / 300.0), 0.01, 1e-4));
    checks.report("code that fails in 3% of all runs survives 100 runs with probability 5%",
                  near(std::pow(0.97, 100), 0.05, 0.003));
    checks.report("36 trips of 30 ± 6 minutes: average ± 2, next trip ± 12",
                  near(1.96 * 6 / 6, 2, 0.05) && near(1.96 * 6 * std::sqrt(1 + 1 / 36.0), 12, 0.1));
    int next_inside = 0, mean_inside = 0;
    for (int run = 0; run < 20000; ++run) {
        Values trips(36);
        for (double& t : trips) t = rng.normal(30, 6);
        const double a = average(trips), s = std_dev(trips, 1), next = rng.normal(30, 6);
        mean_inside += std::abs(a - 30) <= 1.96 * s / 6;
        next_inside += std::abs(next - a) <= 1.96 * s * std::sqrt(1 + 1 / 36.0);
    }
    checks.report("simulated: both intervals keep about 95%",
                  near(mean_inside / 20000.0, 0.945, 0.01) && near(next_inside / 20000.0, 0.945, 0.01),
                  f("{:.1%} and {:.1%}", mean_inside / 20000.0, next_inside / 20000.0));
    const Interval six = simple_interval(240, 400);
    checks.report("240 of 400: 55.2% to 64.8%; 1,600 questions halve the width",
                  near(six.lo, 0.552, 5e-4) && near(six.hi, 0.648, 5e-4) &&
                      near(simple_interval(960, 1600).width(), six.width() / 2));

    checks.section("9. The bootstrap");
    const Values three = {1, 2, 6};
    Values means;
    std::map<double, int> medians;
    for (const double a : three)
        for (const double b : three)
            for (const double c : three) {
                means.push_back((a + b + c) / 3);
                ++medians[median(Values{a, b, c})];
            }
    checks.report("all 27 resamples of 1, 2, 6: the median is 1, 2, 6 in 7, 13, 7 cases",
                  medians[1] == 7 && medians[2] == 13 && medians[6] == 7);
    checks.report("their means spread by 1.25, the same as sigma / √n",
                  near(std_dev(means), 1.25, 0.005) && near(std_dev(three) / std::sqrt(3.0), std_dev(means)) &&
                      near(std_dev(three), 2.16, 0.005));
    const auto times = [&](double value) {
        return std::count_if(means.begin(), means.end(), [&](double x) { return near(x, value, 0.005); });
    };
    checks.report("the table: means 1.33, 2.67, 1.67, 3, 3.33, 4.33, 4.67 with 3, 3, 3, 6, 3, 3, 3 cases",
                  times(1.333) == 3 && times(2.667) == 3 && times(1.667) == 3 && times(3) == 6 && times(3.333) == 3 &&
                      times(4.333) == 3 && times(4.667) == 3);
    Generator picture(4);  // the seed of the figure
    const Values forty = sorted(latencies(picture, 40));
    std::string drawn;
    for (int i = 0; i < 3; ++i) drawn += f("{:.0f} ", median(resample(forty, picture)));
    checks.report("the figure: median 48 ms, and 43, 38, 56 ms in the first three resamples",
                  near(median(forty), 48, 0.5) && drawn == "43 38 56 ");
    checks.report("a value is missing in about 37% of the resamples",
                  near(std::pow(1 - 1 / 40.0, 40), 0.37, 0.01) && near(std::pow(1 - 1 / 1000.0, 1000), 0.37, 0.005));
    const Values five = {3, 3, 3, 3, 8};
    int all_three = 0;
    for (int run = 0; run < 40000; ++run) all_three += average(resample(five, rng)) == 3;
    checks.report("3, 3, 3, 3, 8: no 8 in 33% of the resamples, so the interval starts at 3",
                  near(std::pow(0.8, 5), 0.33, 0.005) && near(all_three / 40000.0, 0.33, 0.01) &&
                      middle_95(bootstrap(five, mean_of, 2000, rng)).lo == 3);
    checks.report("15 of 15 right: the interval is 100% to 100%",
                  middle_95(bootstrap(Values(15, 1.0), mean_of, 200, rng)).lo == 1);
    int bell = 0, tail = 0, med = 0;
    const int runs = 1500;
    for (int run = 0; run < runs; ++run) {
        Values a(10);
        for (double& x : a) x = rng.standard_normal();
        bell += middle_95(bootstrap(a, mean_of, 800, rng)).contains(0);
        tail += middle_95(bootstrap(latencies(rng, 10), mean_of, 800, rng)).contains(50 * std::exp(0.32));
        med += middle_95(bootstrap(latencies(rng, 40), median_of, 400, rng)).contains(50);
    }
    const auto percent_of = [&](int k) { return static_cast<double>(k) / runs; };
    checks.report("with 10 values the interval of a mean catches the truth in 90%, with a long tail in 84%",
                  near(percent_of(bell), 0.90, 0.025) && near(percent_of(tail), 0.84, 0.03),
                  f("{:.0%} and {:.0%}", percent_of(bell), percent_of(tail)));
    checks.report("the median of 40 requests: about 95%", near(percent_of(med), 0.945, 0.025),
                  f("{:.0%}", percent_of(med)));
    // Questions in groups: 7 paragraphs of 30 questions that succeed or fail together.
    Values paragraphs, questions;
    for (const double right : {1, 0, 1, 1, 0, 1, 0}) {
        paragraphs.push_back(right);
        questions.insert(questions.end(), 30, right);
    }
    const double narrow = middle_95(bootstrap(questions, mean_of, 2000, rng)).width(),
                 wide = middle_95(bootstrap(paragraphs, mean_of, 2000, rng)).width();
    checks.report("drawing single questions out of groups gives an interval that is far too narrow", wide > 3 * narrow,
                  f("{:.2f} instead of {:.2f}", narrow, wide));

    // The numbers of ml/evals/README.md, section 6: 0.227 to 0.347 from questions, 0.164 to 0.483 from paragraphs.
    checks.report("the evals module: the interval from paragraphs is 2.7 times as wide",
                  near((0.483 - 0.164) / (0.347 - 0.227), 2.7, 0.05));

    checks.section("10. Samples that lie");
    const auto answer = [](double start, double from, double to, double service) {
        return start + service > from && start < to ? to + service - start : service;
    };
    Values users, client, seen;
    double free_at = 0;
    for (int s = 0; s < 12; ++s) {
        users.push_back(answer(s, 3.5, 8.5, 0.1));
        seen.push_back(s >= free_at);
        if (s >= free_at) {
            client.push_back(users.back());
            free_at = s + users.back();
        }
    }
    const auto slow = [](const Values& v) {
        return std::count_if(v.begin(), v.end(), [](double x) { return x > 0.5; });
    };
    checks.report("users: 5 of 12 slow, mean 1.14 s. Test client: 1 of 8 slow, mean 0.66 s",
                  users.size() == 12 && slow(users) == 5 && near(average(users), 1.14, 0.005) && client.size() == 8 &&
                      slow(client) == 1 && near(average(client), 0.66, 0.005));
    checks.report("the waiting times are 4.6, 3.6, 2.6, 1.6, 0.6 s", near(users[4], 4.6) && near(users[5], 3.6) &&
                                                                         near(users[6], 2.6) && near(users[7], 1.6) &&
                                                                         near(users[8], 0.6));
    checks.report("the error is Cov(X, s) / E[s] = −0.48 s",
                  near(covariance(users, seen) / average(seen), -0.48, 0.005) &&
                      near(average(users) + covariance(users, seen) / average(seen), average(client)));
    bool identity = true;
    for (int run = 0; run < 500; ++run) {
        Values x(30), s(30);
        double top_sum = 0;
        for (std::size_t i = 0; i < 30; ++i) {
            x[i] = rng.uniform(0, 10);
            s[i] = i == 0 || rng.random() < 0.1 + 0.08 * x[i];
            top_sum += x[i] * s[i];
        }
        identity &= near(top_sum / total(s), average(x) + covariance(x, s) / average(s), 1e-9);
    }
    checks.report("the formula holds for 500 random samples", identity);
    Values bias;
    for (const int n : {2000, 200000}) {  // slow values are seen less often; ten times more data does not help
        double kept = 0, sum = 0;
        for (int i = 0; i < n; ++i) {
            const double x = rng.uniform(0, 10);
            if (rng.random() < 1 - 0.09 * x) {
                sum += x;
                ++kept;
            }
        }
        bias.push_back(sum / kept - 5);
    }
    checks.report("2,000 or 200,000 values: the same error", near(bias[0], bias[1], 0.3) && bias[1] < -1,
                  f("{:.2f} and {:.2f}", bias[0], bias[1]));
    checks.report(
        "the best of 12 models in ml/evals/README.md, section 13: 0.338 where it was selected, 0.284 on other words",
        near(0.338, 0.34, 0.005) && near(0.284, 0.28, 0.005));
    checks.report("five elections, two cut off: median 4 s, mean at least 5.8 s",
                  near(median(Values{2, 3, 4, 1e9, 1e9}), 4) && near(median(Values{2, 3, 4}), 3) &&
                      near((2 + 3 + 4 + 10 + 10) / 5.0, 5.8));
    Values many_users, one_client;
    free_at = 0;
    for (int i = 0; i < 10000; ++i) {
        const double start = i * 0.01, wait = answer(start, 45, 55, 0.01);
        many_users.push_back(wait);
        if (start >= free_at - 1e-9) {
            one_client.push_back(wait);
            free_at = start + wait;
        }
    }
    const double p99_users = quick_percentile(many_users, 0.99), p99_client = quick_percentile(one_client, 0.99);
    checks.report("a freeze of 10 s in 100 s: p99 of the client 10 ms, of the users 9 s",
                  near(p99_client, 0.01, 1e-6) && near(p99_users, 9, 0.05) && one_client.size() > 8950 &&
                      one_client.size() < 9050,
                  f("{:.3f} s and {:.2f} s", p99_client, p99_users));

    checks.section("11. Mixed practice and interview");
    checks.report("1: place 238 of 250; place 237 is only 94.8%",
                  nearest_place(250, 0.95) == 238 && near(237 / 250.0, 0.948));
    checks.report("2: 64 of 100: 54.6% to 73.4%",
                  near(simple_interval(64, 100).lo, 0.546, 5e-4) && near(simple_interval(64, 100).hi, 0.734, 5e-4));
    checks.report("3: 40 requests/s of 64 ms: 2.6 inside; with the median 0.64",
                  near(40 * 0.064, 2.6, 0.05) && near(40 * 0.016, 0.64));
    checks.report("4: 65 s for 4,000 MB: 61.5 MB/s, not 155", near(4000 / 65.0, 61.5, 0.05) &&
                                                                  near(harmonic({200, 200, 200, 20}), 61.5, 0.05) &&
                                                                  near((600 + 20) / 4.0, 155));
    checks.report("5: 12 ± 7 of 12,000 requests; 500 s for 100,000; 120 beyond the p99",
                  near(200 * 60 * 0.001, 12) && near(1.96 * std::sqrt(12), 7, 0.3) && near(100000 / 200.0, 500) &&
                      near(12000 * 0.01, 120));
    checks.report("6: 0.995^300 = 0.22; 3,000 clean runs for 0.1%",
                  near(std::pow(0.995, 300), 0.22, 0.003) && near(3 / 0.001, 3000));
    checks.report("7: 13.5 minutes to half of the jump with beta = 0.95",
                  near(std::log(0.5) / std::log(0.95), 13.5, 0.05) &&
                      near(exponential_average(Values(14, 10.0), 0.95, 0).back(), 5, 0.2) &&
                      exponential_average(Values(14, 10.0), 0.95, 0).back() >= 5);
    double fraud = 0, good = 0;
    for (int i = 0; i < 2000000; ++i) {  // both kinds look the same to the model: fraud in 1 of 101 payments
        if (rng.random() < 1 / 101.0)
            ++fraud;
        else if (rng.random() < 0.01)
            ++good;
    }
    checks.report("9: all fraud and 1% of the good payments: the model sees one half, the truth is 1/101",
                  near(0.5 / (0.5 + 0.5 / 0.01), 1 / 101.0) && near(fraud / (fraud + good), 0.5, 0.01),
                  f("{:.3f} in the training data", fraud / (fraud + good)));
    checks.report("10: weights 3 + 7 against 98: odds 0.10, the watch time per impression",
                  near((10 / 108.0) / (1 - 10 / 108.0), 10 / 98.0) && near(10 / 98.0, 0.10, 0.003));
    checks.report("11: 94% of 50,000 answers: ± 0.2 points",
                  near(100 * simple_interval(47000, 50000).width() / 2, 0.2, 0.01));
    return checks.finish();
}
