/// Checks every formula and every number of expectation/README.md: by hand, by listing all cases, or
/// by simulation. If the text says it, this program computes it.
#include <cmath>
#include <functional>

#include "common/check.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"

using namespace lab;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

/// Expected value of g(outcome) when all outcomes are equally likely.
template <class T> double average(const std::vector<T>& outcomes, const std::function<double(const T&)>& g) {
    double s = 0;
    for (const T& o : outcomes) s += g(o);
    return s / static_cast<double>(outcomes.size());
}

}  // namespace

int main() {
    Checks checks("Expectation");
    Generator rng(0);
    const ArrD A = ArrD::of({98, 100, 102, 100}), B = ArrD::of({40, 160, 60, 140});

    checks.section("1. Expected value");
    const double cache = 0.8 * 1 + 0.2 * 50;
    checks.report("8 hits of 1 ms and 2 misses of 50 ms: 10.8 ms", near(cache, 10.8) && near((8 * 1 + 2 * 50) / 10.0, cache));
    checks.report("one query at 95% hits costs 2.2 cents", near(0.95 * 1 + 0.05 * 25, 2.2));
    double total = 0;
    for (int i = 0; i < 400000; ++i) total += rng.random() < 0.8 ? 1 : 50;
    checks.report("the average of 400,000 simulated reads agrees", near(total / 400000, cache, 0.1), f("{:.2f} ms", total / 400000));

    checks.section("2. Linearity");
    const ArrD x = ArrD::of({10, 10, 10, 50}), y = ArrD::of({20, 20, 20, 100});
    checks.report("dependent calls: 20 + 40 = 60", near(mean(x + y), 60) && near(mean(x), 20) && near(mean(y), 40));
    checks.report("a product is different: 1400, not 800", near(mean(x * y), 1400) && near(mean(x) * mean(y), 800));
    checks.report("1,000 random ids out of 1,000,000: 0.4995 collisions", near(1000 * 999 / 2.0 / 1e6, 0.4995));
    double collisions = 0;
    for (int run = 0; run < 4000; ++run) {
        std::vector<i64> ids(1000);
        for (i64& id : ids) id = rng.integers(0, 1000000);
        std::sort(ids.begin(), ids.end());
        for (std::size_t i = 0; i < ids.size();) {  // a value that occurs c times makes c(c-1)/2 pairs
            std::size_t j = i;
            while (j < ids.size() && ids[j] == ids[i]) ++j;
            collisions += static_cast<double>((j - i) * (j - i - 1)) / 2, i = j;
        }
    }
    checks.report("4,000 simulated batches agree", near(collisions / 4000, 0.4995, 0.04), f("{:.3f}", collisions / 4000));

    checks.section("3. Variance");
    checks.report("deviations add up to 0 for both servers", near(sum(A - mean(A)), 0) && near(sum(B - mean(B)), 0));
    checks.report("server A: 2 ms², server B: 2,600 ms²", near(var(A), 2) && near(var(B), 2600));
    checks.report("shortcut: mean of squares − square of the mean", near(mean(B * B), 12600) && near(mean(B * B) - 100 * 100, 2600));
    checks.report("2, 4, 6: variance 8/3", near(var(ArrD::of({2, 4, 6})), 8.0 / 3));
    bool best = true;
    for (double c = 0; c <= 200; c += 0.5) best &= mean(square(B - c)) >= var(B) - 1e-9 && near(mean(square(B - c)), var(B) + (100 - c) * (100 - c), 1e-6);
    checks.report("around any other center c the mean square is larger by (mean − c)²", best);
    checks.report("writing every value twice changes nothing", near(var(concat<double>({B, B})), var(B)));

    checks.section("4. Standard deviation");
    checks.report("1.4 ms and 51 ms", near(stddev(A), 1.414, 5e-4) && near(stddev(B), 50.99, 5e-3));
    checks.report("the average distance of B is 50, a little less", near(mean(abs(B - 100.0)), 50));
    const ArrD out = ArrD::of({100, 100, 100, 100, 600});
    checks.report("one outlier: average distance 160, standard deviation 200", near(mean(abs(out - mean(out))), 160) && near(stddev(out), 200));
    checks.report("shift changes nothing, scale multiplies", near(stddev(B + 7.0), stddev(B)) && near(stddev(B * -3.0), 3 * stddev(B)));
    bool limit = true, exact = false;
    const std::vector<std::function<double()>> shapes = {[&] { return rng.standard_normal(); }, [&] { return rng.standard_exponential(); }, [&] { return rng.lognormal(0, 1.5); }, [&] { return rng.random(); }};
    for (const auto& draw : shapes)
        for (int run = 0; run < 50; ++run) {
            ArrD v({200});
            for (double& e : v) e = draw();
            for (double k = 1.1; k < 8; k += 0.1) {
                const double far = static_cast<double>(count_true(abs(v - mean(v)) > k * stddev(v))) / 200;
                limit &= far < 1 / (k * k);
            }
        }
    checks.report("fewer than 1/k² of the values are farther than k standard deviations (200 data sets, 4 shapes)", limit);
    ArrD worst({100});
    for (i64 i = 0; i < 25; ++i) worst[i] = i % 2 ? 1 : -1;  // 25 values at the same distance, the rest in the middle
    worst[24] = 0, exact = near(static_cast<double>(count_true(abs(worst) >= 2 * stddev(worst))) / 100, 0.24) && stddev(worst) < 0.5;
    checks.report("the limit is almost reached: 24 of 100 values can be 2 standard deviations away", exact, f("standard deviation {:.3f}", stddev(worst)));

    checks.section("5. N or N − 1");
    double by_n = 0, by_n1 = 0;
    for (const double a : {0.0, 10.0}) for (const double b : {0.0, 10.0}) by_n += var(ArrD::of({a, b})) / 4, by_n1 += sample_var(ArrD::of({a, b})) / 4;
    checks.report("all samples of two from {0, 10}: 12.5 and 25 (true: 25)", near(by_n, 12.5) && near(by_n1, 25));
    checks.report("99, 104, 106 ms: variance 13 for all requests", near(sample_var(ArrD::of({99, 104, 106})), 13));
    const ArrD s = ArrD::of({104, 109, 113, 118});
    checks.report("the identity: 590 = 106 + 4 · 11²", near(sum(square(s - 100.0)), 590) && near(sum(square(s - 111.0)), 106) && near(106 + 4 * 121, 590));

    checks.section("6. Adding random quantities");
    const std::vector<std::pair<int, int>> coins = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    checks.report("two coins: variance 1 + 1 = 2", near(average<std::pair<int, int>>(coins, [](const auto& c) { return std::pow(c.first + c.second, 2); }), 2));
    checks.report("the mixed products cancel", near(average<std::pair<int, int>>(coins, [](const auto& c) { return static_cast<double>(c.first * c.second); }), 0));
    checks.report("the same coin twice: variance 4", near(average<std::pair<int, int>>(coins, [](const auto& c) { return std::pow(2 * c.first, 2); }), 4));
    checks.report("100 servers of 100 ± 30: 10,000 ± 300, that is 3%", near(30 * std::sqrt(100), 300) && near(300 / 10000.0, 0.03));
    checks.report("64 requests of 20 ± 5 ms: 1,280 ± 40 ms", near(64 * 20, 1280) && near(5 * std::sqrt(64), 40));
    ArrD dots({20000});
    for (double& d : dots) for (int i = 0; i < 64; ++i) d += rng.standard_normal() * rng.standard_normal();
    checks.report("dot product of 64 random pairs: standard deviation 8", near(stddev(dots), 8, 0.15), f("{:.2f}", stddev(dots)));

    checks.section("7. Covariance and correlation");
    const ArrD rate = ArrD::of({10, 20, 30, 40}), ms = ArrD::of({12, 14, 18, 20});
    const double cov = mean((rate - mean(rate)) * (ms - mean(ms))), r = cov / stddev(rate) / stddev(ms);
    checks.report("covariance 35, correlation 0.99", near(cov, 35) && near(r, 0.99, 5e-3), f("{:.4f}", r));
    checks.report("shortcut: mean of products − product of means", near(mean(rate * ms) - mean(rate) * mean(ms), 35));
    checks.report("Var(X + Y) = Var X + Var Y + 2 Cov", near(var(rate + ms), var(rate) + var(ms) + 2 * cov));
    const ArrD t = ArrD::of({-1, 0, 1});
    checks.report("X and X² on −1, 0, 1: covariance 0 but dependent", near(mean(t * t * t) - mean(t) * mean(t * t), 0));

    checks.section("8. Standardising");
    checks.report("latency z = 2.5, errors z = 1.5", near((250 - 200) / 20.0, 2.5) && near((14 - 5) / 6.0, 1.5));
    const ArrD v = ArrD::of({2, 4, 6, 8}), z = (v - mean(v)) / stddev(v);
    checks.report("2, 4, 6, 8 → −1.34, −0.45, 0.45, 1.34", near(z[0], -1.342, 1e-3) && near(z[1], -0.447, 1e-3) && near(mean(z), 0) && near(stddev(z), 1));
    checks.report("coefficient of variation of server B: 0.51", near(stddev(B) / mean(B), 0.51, 5e-4));

    checks.section("9. Jensen");
    const auto w = [](double load) { return 1 / (1 - load); };
    checks.report("load 50% and 90%: average time 6, time at the average load 3.3", near((w(0.5) + w(0.9)) / 2, 6) && near(w(0.7), 3.33, 5e-3));
    checks.report("mean of squares ≥ square of the mean, mean of logs ≤ log of the mean", mean(B * B) > 100 * 100 && mean(log(B)) < std::log(100.0));
    checks.report("two workers, 10 and 1 jobs per second: 0.55 s per job on average", near((0.1 + 1.0) / 2, 0.55) && near(1 / 5.5, 0.18, 5e-3));

    checks.section("10. Total expectation");
    checks.report("90% × 10 + 10% × 60 = 15 ms", near(0.9 * 10 + 0.1 * 60, 15));
    const double within = 0.9 * 4 + 0.1 * 25, between = 0.9 * 25 + 0.1 * 45 * 45;
    checks.report("spread: 6.1 within, 225 between, standard deviation 15.2", near(within, 6.1) && near(between, 225) && near(std::sqrt(within + between), 15.2, 5e-3));
    double tries = 0;
    for (int i = 0; i < 200000; ++i) {
        do ++tries;
        while (rng.random() < 0.2);
    }
    checks.report("20% failures: 1.25 tries", near(tries / 200000, 1.25, 0.01), f("{:.3f}", tries / 200000));
    return checks.finish();
}
