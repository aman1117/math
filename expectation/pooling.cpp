/// Two places where "variances add" decides how a system behaves.
///
/// 1. Pooling: the load of one server swings by 30%. How much does the total load of n servers
///    swing? And what if all of them swing for the same reason?
/// 2. Dot products: how large is the dot product of two random vectors with d entries? This is why
///    attention divides by √d (../ml/attention, ../ml/transformer) and why the initial weights of a
///    layer are scaled by 1/√(number of inputs).
///
///     ./run expectation/pooling
///     ./run expectation/pooling --minutes 100000
#include <cmath>

#include "common/args.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"

using namespace lab;

int main(int argc, char** argv) {
    Args args(argc, argv, "How spread behaves when random quantities are added.");
    const i64 minutes = args.integer("--minutes", 20000, "how many minutes are simulated");
    args.done();
    if (minutes < 2 || minutes > 100000000) {
        eprint("--minutes must be between 2 and 100,000,000: a single minute shows no spread");
        return 2;
    }
    Generator rng(0);

    print("1. The total load of n servers. Each has mean 100 and standard deviation 30.\n");
    print("{:>8s} | {:>10s} {:>12s} {:>10s} | {:>22s}", "servers", "mean", "independent", "√n rule",
          "one common cause");
    for (const i64 n : {1, 4, 16, 100}) {
        ArrD apart({minutes}), together({minutes});
        for (i64 t = 0; t < minutes; ++t) {
            for (i64 s = 0; s < n; ++s) apart[t] += rng.normal(100, 30);
            together[t] = static_cast<double>(n) * rng.normal(100, 30);  // everybody has the same good or bad minute
        }
        const double m = 100.0 * static_cast<double>(n), rule = 30 * std::sqrt(static_cast<double>(n));
        print("{:>8d} | {:>10,.0f} {:>5.0f} ({:>4.1%}) {:>10.0f} | {:>13,.0f} ({:>4.1%})", n, m, stddev(apart),
              stddev(apart) / m, rule, stddev(together), stddev(together) / m);
    }
    print("\n   Independent swings partly cancel: 100 times the load, but only 10 times the swing.");
    print("   Swings with a common cause (everyone watches the same match) don't cancel at all.\n");

    print("2. The dot product of two random vectors with d entries (mean 0, standard deviation 1).\n");
    print("{:>8s} | {:>12s} {:>8s} | {:>20s}", "d", "simulated", "√d", "after dividing by √d");
    for (const i64 d : {4, 16, 64, 256, 1024}) {
        const i64 trials = 4000;
        ArrD dots({trials});
        for (i64 k = 0; k < trials; ++k) {
            double s = 0;
            for (i64 i = 0; i < d; ++i) s += rng.standard_normal() * rng.standard_normal();
            dots[k] = s;
        }
        const double root = std::sqrt(static_cast<double>(d));
        print("{:>8d} | {:>12.1f} {:>8.1f} | {:>20.2f}", d, stddev(dots), root, stddev(dots) / root);
    }
    print("\n   Each of the d products has variance 1, and variances add: the sum has variance d,");
    print("   so its standard deviation is √d. Dividing by √d brings it back to 1 for every d.");
}
