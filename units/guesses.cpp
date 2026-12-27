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

/// 2.25, 32, 531,441 or 1e+40: only as many digits as you want to read.
std::string plain(double x) { return x < 1000 || x >= 1e15 ? f("{:.4g}", x) : f("{:,.0f}", x); }
std::string two_decimals(double x) { return x < 1000 ? f("{:.2f}", x) : plain(x); }
/// "÷ 8" for 1/8, "× 8" for 8.
std::string off_by(double factor) { return factor < 1 ? "÷ " + plain(1 / factor) : "× " + plain(factor); }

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
    const i64 guesses = args.integer("--guesses", 5, "how many guesses are multiplied (2 to 20)");
    const double k = args.real("--within", 2, "each guess is within this factor of the truth (1.1 to 100)");
    const i64 seed = args.integer("--seed", 0, "another seed gives other chains");
    args.done();
    if (guesses < 2 || guesses > 20 || !(k >= 1.1 && k <= 100)) {
        eprint("  --guesses must be from 2 to 20, and --within from 1.1 to 100.");
        return 2;
    }
    const int n = static_cast<int>(guesses);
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
    print("  Only 2 of {:,.0f} are as bad as {:g}^{} = {}.\n", all, k, n, plain(std::pow(k, n)));

    print("2. A simulation of 100,000 chains. Each guess is wrong by a random factor of at most {:g}.\n", k);
    print("  {:>8s} {:>20s} {:>20s} {:>20s}", "guesses", "half are within", "9 of 10 are within", "worst possible");
    for (const int m : {1, 2, 3, 5, 8, 12}) {
        const std::vector<double> off = errors(rng, m, k, -1, 100000);
        print("  {:>8d} {:>20s} {:>20s} {:>20s}", m, two_decimals(at(off, 0.5)), two_decimals(at(off, 0.9)),
              plain(std::pow(k, m)));
    }
    print("\n  More guesses make it worse, but slowly: too high and too low cancel most of the time.\n");

    const std::vector<double> lean = errors(rng, n, k, 0, 100000);
    print("3. The exception: all {} guesses lean to the same side (each is too high by 1 to {:g}).\n", n, k);
    print("  half are within {}, 9 of 10 within {}. Nothing cancels.", red(two_decimals(at(lean, 0.5))),
          red(two_decimals(at(lean, 0.9))));
    print("  So the danger is not a rough guess. It is hoping in the same direction every time.");
}
