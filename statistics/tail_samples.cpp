/// How many requests does a percentile need?
///
/// A service has a known long tail (lognormal: median 50 ms). We pretend not to know it, measure N
/// requests, read off the percentile, and repeat that many times. How far apart are the answers?
/// Next to the simulation stands the rule that needs no simulation: the PLACE you read off is
/// uncertain by about ± 1.96 · √(N · q · (1 − q)) places, whatever the data look like.
///
///     ./run statistics/tail_samples
///     ./run statistics/tail_samples --q 99            another percentile
///     ./run statistics/tail_samples --sigma 1.5       a longer tail
#include "common/args.hpp"
#include "statistics/recipes.hpp"

using namespace lab;
using namespace statistics;

int main(int argc, char** argv) {
    Args args(argc, argv, "How far apart are repeated measurements of the same percentile?");
    const double percent = args.real("--q", 99.9, "the percentile, between 1 and 99.99");
    const double sigma = args.real("--sigma", 0.8, "how long the tail is, up to 5 (0.8 is typical for latencies)");
    const i64 repeats = args.integer("--runs", 1000, "how often each measurement is repeated (40 to 100,000)");
    const i64 largest = args.integer("--largest", 100000, "the largest N (100 to 10,000,000)");
    args.done();
    const double q = percent / 100;
    if (!(q >= 0.01 && q <= 0.9999 && sigma > 0 && sigma <= 5) || repeats < 40 || repeats > 100000 || largest < 100 ||
        largest > 10000000) {
        eprint(
            "--q must be between 1 and 99.99, --sigma above 0 and at most 5, --runs between 40 and 100,000, --largest "
            "between 100 and 10,000,000");
        return 2;
    }
    const int runs = static_cast<int>(repeats);
    const auto latency = [&](double share) { return 50 * std::exp(sigma * normal_quantile(share)); };
    const double truth = latency(q);
    Generator rng(0);

    print("The true p{:g} of this service is {:,.0f} ms. {:,} repeated measurements with N requests each:\n", percent,
          truth, runs);
    print("{:>9s} | {:>18s} | {:>9s} | {:>32s} | {:>23s}", "", "slower than", "no such", "95% of the answers",
          "what the rule for");
    print("{:>9s} | {:>18s} | {:>9s} | {:>32s} | {:>23s}", "N", "the true value", "request", "lie between",
          "places predicts");
    for (i64 n = 100; n <= largest; n *= 10) {
        Values answers;
        int none = 0;
        for (int r = 0; r < runs; ++r) {
            Values v(static_cast<std::size_t>(n));
            bool any = false;
            for (double& x : v) {
                x = 50 * std::exp(sigma * rng.standard_normal());
                any |= x > truth;
            }
            none += !any;
            answers.push_back(quick_percentile(std::move(v), q));
        }
        const Interval seen = middle_95(sorted(answers));
        const double N = static_cast<double>(n), wobble = 1.96 * std::sqrt(N * q * (1 - q)),
                     place = nearest_place(N, q);
        const double lo = place - wobble, hi = place + wobble;
        // The place k of N stands for the share k / (N + 1). Beyond the last place the sample ends.
        const std::string rule = lo < 1 || hi > N
                                     ? f("place {:.0f} ± {:.0f}: no limit", place, wobble)
                                     : f("{:,.0f} to {:,.0f} ms", latency(lo / (N + 1)), latency(hi / (N + 1)));
        const std::string slower = N * (1 - q) < 10 ? f("{:.3g}", N * (1 - q)) : f("{:,.0f}", N * (1 - q));
        print("{:>9,} | {:>7s} on average | {:>9.0%} | {:>32s} | {:>23s}", n, slower, static_cast<double>(none) / runs,
              f("{:,.0f} to {:,.0f} ms ({:+.0f}% to {:+.0f}%)", seen.lo, seen.hi, 100 * (seen.lo / truth - 1),
                100 * (seen.hi / truth - 1)),
              rule);
    }
    print("\nThe rule: with fewer than about 10 values beyond the percentile the answer is mostly luck.");
    print("With 100 values beyond it, the place is uncertain by at most ± 20 of them, and the answer is usable.");
    if (q < 0.5) print("(Below the p50 the rare requests are the FASTER ones, so count those.)");
    const double rare = std::min(q, 1 - q);
    print("For p{:g} that means N = 100 / {:g} = {:,.0f} requests.", percent, rare, 100 / rare);
}
