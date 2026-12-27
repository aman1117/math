/// Why is a product of rough guesses useful at all? Because the errors rarely point in the same
/// direction. Three looks at it:
///
///   1  every case: each guess is wrong by exactly the factor k, too high or too low
///   2  a simulation: each guess is wrong by a random factor of at most k
///   3  the exception: all guesses lean to the same side, and nothing cancels
///
///     ./run units/guesses                              5 guesses, each within a factor of 2
///     ./run units/guesses --guesses 8 --within 3
#include <algorithm>
#include <cmath>
#include <vector>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"

using namespace lab;

namespace {

/// "÷ 8" for 1/8, "× 8" for 8.
std::string off_by(double factor) { return factor < 1 ? f("÷ {:.4g}", 1 / factor) : f("× {:.4g}", factor); }

/// The error of the product of n guesses, as a factor of at least 1, in `chains` random chains. Each guess is
/// wrong by k^u with u uniform on [from, 1]: from = -1 means "either side", from = 0 "always too high".
std::vector<double> errors(Generator& rng, int n, double k, double from, int chains) {
    std::vector<double> off;
    for (int i = 0; i < chains; ++i) {
        double exponent = 0;
        for (int j = 0; j < n; ++j) exponent += rng.uniform(from, 1);
        off.push_back(std::pow(k, std::abs(exponent)));
    }
    std::sort(off.begin(), off.end());
    return off;
}
double at(const std::vector<double>& sorted, double share) {
    return sorted[static_cast<std::size_t>(share * static_cast<double>(sorted.size() - 1))];
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "How wrong is a product of rough guesses?");
    const int n = static_cast<int>(
        std::clamp<i64>(args.integer("--guesses", 5, "how many guesses are multiplied (1 to 20)"), 1, 20));
    const double k = std::max(1.01, args.real("--within", 2, "each guess is within this factor of the truth"));
    const i64 seed = args.integer("--seed", 0, "another seed gives other chains");
    args.done();
    Generator rng(static_cast<std::uint64_t>(seed));

    print("1. Every case. Each of the {} guesses is wrong by exactly {:g}, too high or too low.\n", n, k);
    print("  {:>9s} {:>9s} {:>16s}", "too high", "cases", "result off by");
    double cases = 1, near = 0;
    const double all = std::pow(2.0, n);
    double most = 0;
    for (int high = 0; high <= n; ++high) most = std::max(most, high == 0 ? 1 : cases *= (n - high + 1.0) / high);
    cases = 1;
    for (int high = 0; high <= n; ++high) {
        if (high) cases *= (n - high + 1.0) / high;  // how many ways to choose which guesses are too high
        const int balance = 2 * high - n;            // the pairs "one too high, one too low" cancel
        if (std::abs(balance) <= 1) near += cases;
        print("  {:>9s} {:>9,.0f} {:>16s}   {}", f("{} of {}", high, n), cases, off_by(std::pow(k, balance)),
              std::abs(balance) <= 1 ? green(bar(cases, most, 30)) : bar(cases, most, 30));
    }
    print("\n  In {} of {:,.0f} cases the result is as good as ONE guess, or better: within {:g}.",
          green(f("{:,.0f}", near)), all, k);
    print("  Only 2 of {:,.0f} are as bad as {:g}^{} = {:.4g}.\n", all, k, n, std::pow(k, n));

    print("2. A simulation of 100,000 chains. Each guess is wrong by a random factor of at most {:g}.\n", k);
    print("  {:>8s} {:>20s} {:>20s} {:>20s}", "guesses", "half are within", "9 of 10 are within", "worst possible");
    for (const int m : {1, 2, 3, 5, 8, 12}) {
        const std::vector<double> off = errors(rng, m, k, -1, 100000);
        print("  {:>8d} {:>20s} {:>20s} {:>20s}", m, f("{:.2f}", at(off, 0.5)), f("{:.2f}", at(off, 0.9)),
              f("{:.4g}", std::pow(k, m)));
    }
    print("\n  More guesses make it worse, but slowly: too high and too low cancel most of the time.\n");

    const std::vector<double> lean = errors(rng, n, k, 0, 100000);
    print("3. The exception: all {} guesses lean to the same side (each is too high by 1 to {:g}).\n", n, k);
    print("  half are within {}, 9 of 10 within {}. Nothing cancels.", red(f("{:.2f}", at(lean, 0.5))),
          red(f("{:.2f}", at(lean, 0.9))));
    print("  So the danger is not a rough guess. It is hoping in the same direction every time.");
}
