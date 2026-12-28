/// How exactly can you count a million visitors with a few hundred small numbers? And where does
/// the 1.04 in HyperLogLog's error 1.04/√m come from?
///
/// Part 1 keeps the smallest hash of ONE group: right in size, but far too noisy.
/// Part 2 splits the visitors into m groups and averages. With the exact smallest numbers the error
///        is about 1/√m. HyperLogLog keeps only their leading zeros and pays 4% for it.
/// Part 3 adds up those 4% in a table that you can check with a calculator.
///
///     ./run sketches/count_distinct
///     ./run sketches/count_distinct --visitors 100000 --runs 100
#include "common/args.hpp"
#include "common/term.hpp"
#include "sketches/tiny.hpp"

using namespace sketches;

namespace {

/// Typical relative error of many estimates: the root of the average squared error.
double typical_error(const std::vector<double>& estimates, double truth) {
    double s = 0;
    for (const double e : estimates) s += (e / truth - 1) * (e / truth - 1);
    return std::sqrt(s / static_cast<double>(estimates.size()));
}

void one_group(i64 visitors) {
    print("1. ONE group: the smallest of n random numbers is about 1/n\n");
    print("  {:>14s} {:>16s} {:>14s} {:>22s} {:>8s}", "hash function", "smallest number", "1 / smallest",
          "first 1 at place M", "2^M");
    for (u64 seed = 1; seed <= 6; ++seed) {
        double least = 1;
        for (i64 v = 0; v < visitors; ++v) least = std::min(least, spot(static_cast<u64>(v), seed));
        const double below = Distinct::power_of_two_below(least);
        print("  {:>14d} {:>16.8f} {:>14,.0f} {:>22.0f} {:>8,.0f}", seed, least, 1 / least, -std::log2(below),
              1 / below);
    }
    print("\n  The true number is {:,}. One smallest number is not reliable: in one third of all cases the", visitors);
    print("  answer is wrong by more than a factor of 3 (probability 1 − (e^(−1/3) − e^(−3)) = 0.33).\n");
}

void many_groups(i64 visitors, int runs) {
    print("2. MANY groups: {:,} visitors, {} runs with different hash functions\n", visitors, runs);
    print("  {:>8s} | {:>21s} {:>8s} | {:>20s} {:>9s} {:>10s}", "groups m", "exact smallest number", "1/√m",
          "leading zeros only", "1.04/√m", "memory");
    for (int m = 16; m <= 1024; m *= 4) {
        std::vector<double> exact, zeros;
        for (int run = 0; run < runs; ++run) {
            Distinct d(m);
            for (i64 v = 0; v < visitors; ++v) d.see(spot(static_cast<u64>(v), static_cast<u64>(run)));
            exact.push_back(d.from_exact());
            zeros.push_back(d.from_zeros());
        }
        const double root = std::sqrt(static_cast<double>(m)), n = static_cast<double>(visitors);
        print("  {:>8d} | {:>21.2%} {:>8.2%} | {:>20.2%} {:>9.2%} {:>4d} bytes", m, typical_error(exact, n), 1 / root,
              typical_error(zeros, n), 1.04 / root, m * 6 / 8);
    }
    if (visitors < 5 * 1024) {
        print("\n  Careful: a row with fewer than about 5 visitors per group shows a formula that fails, because");
        print("  many groups are empty. Then one counts the empty groups: \"Few visitors\" in sketches/README.md.");
    }
    print("\n  With enough visitors, four times as many groups halve the error, and keeping 6 bits per group instead");
    print("  of the whole number costs almost nothing. (For few groups both are a little worse than the rule.)\n");
}

void where_1_04_comes_from() {
    print("3. WHY 1.04: one group with n visitors, measured in units of 1/n\n");
    print("  HyperLogLog knows only the power of two t just below the smallest number.");
    print("  The smallest number lies between t and 2t with probability e^(−t) − e^(−2t).\n");
    print("  {:>8s} {:>13s} {:>18s} {:>20s}", "t", "probability", "t × probability", "t² × probability");
    double p_sum = 0, mean = 0, square = 0;
    for (int k = 5; k >= -40; --k) {
        const double t = std::exp2(k), p = std::exp(-t) - std::exp(-2 * t);
        p_sum += p;
        mean += t * p;
        square += t * t * p;
        if (k >= -5 && k <= 3) print("  {:>8g} {:>13.4f} {:>18.4f} {:>20.4f}", t, p, t * p, t * t * p);
        if (k == -5) print("  {:>8s}", "...");
    }
    const double sd = std::sqrt(square - mean * mean);
    print("  {:>8s} {:>13.4f} {:>18.4f} {:>20.4f}\n", "sum", p_sum, mean, square);
    print("  average of t:        {:.4f}   (the exact smallest number: 1). HyperLogLog multiplies by it.", mean);
    print("  standard deviation:  √({:.4f} − {:.4f}²) = {:.4f}", square, mean, sd);
    print("  relative to average: {:.4f} / {:.4f} = {}   (the exact smallest number: 1)", sd, mean,
          green(f("{:.3f}", sd / mean)));
    print("  Exact value: √(3 ln 2 − 1) = {:.5f}. Averaging m groups divides it by √m.",
          std::sqrt(3 * std::log(2) - 1));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Counting different visitors with their smallest hash numbers.");
    const i64 visitors = args.integer("--visitors", 20000, "different visitors");
    const i64 runs = args.integer("--runs", 400, "how often part 2 is repeated");
    args.done();
    if (visitors < 1 || visitors > 10000000 || runs < 1 || runs > 10000) {
        eprint("Use 1 to 10,000,000 visitors and 1 to 10,000 runs.");
        return 2;
    }
    one_group(visitors);
    many_groups(visitors, static_cast<int>(runs));
    where_1_04_comes_from();
}
