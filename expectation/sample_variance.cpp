/// Divide by N or by N - 1? First list every possible sample of a tiny population, so that nothing
/// is left to chance. Then check the rule on larger samples by simulation.
///
///     ./run expectation/sample_variance
#include <cmath>

#include "common/nd.hpp"
#include "common/random.hpp"

using namespace lab;

int main() {
    print("The population: half of all values are 0, half are 10. Mean 5, variance 25.\n");
    print("Every sample of size 2 (all four are equally likely):\n");
    print("  {:>10s} {:>12s} {:>18s} {:>16s} {:>18s}", "sample", "its mean", "sum of squares", "divided by 2",
          "divided by 1");
    double by_n = 0, by_n1 = 0;
    for (const double a : {0.0, 10.0})
        for (const double b : {0.0, 10.0}) {
            const double m = (a + b) / 2, ss = (a - m) * (a - m) + (b - m) * (b - m);
            by_n += ss / 2 / 4;
            by_n1 += ss / 1 / 4;
            print("  {:>10s} {:>12.1f} {:>18.1f} {:>16.1f} {:>18.1f}", f("{:.0f}, {:.0f}", a, b), m, ss, ss / 2, ss);
        }
    print("  {:>10s} {:>12s} {:>18s} {:>16.1f} {:>18.1f}\n", "average", "", "", by_n, by_n1);
    print("Dividing by N = 2 finds only half of the true 25. Dividing by N - 1 = 1 is right on average.\n");

    print("Larger samples from a bell curve with variance 1 (200,000 samples each):\n");
    print("  {:>4s} {:>16s} {:>18s} {:>14s}", "N", "divided by N", "divided by N - 1", "(N - 1) / N");
    Generator rng(0);
    for (const i64 N : {2, 5, 10, 30, 100}) {
        const int samples = 200000;
        double total = 0;
        for (int s = 0; s < samples; ++s) {
            const ArrD x = randn(rng, {N});
            total += var(x) * static_cast<double>(N);
        }
        const double ss = total / samples, n = static_cast<double>(N);
        print("  {:>4d} {:>16.3f} {:>18.3f} {:>14.3f}", N, ss / n, ss / (n - 1), (n - 1) / n);
    }
    print("\nThe error is the factor (N - 1) / N: large for 5 values, invisible for 1000.");
}
