/// Does a "95% interval" keep its promise? The only way to find out is to play a world in which the
/// truth is known: a model that answers a share p of all questions correctly.
///
/// We test it on n random questions, build an interval from the result, look whether p is inside,
/// and repeat. A good recipe catches p in 95% of the repetitions, whatever p and n are.
///
///   simple     share ± 1.96 standard errors
///   Wilson     all values p that are at most 1.96 of THEIR standard errors away from the share
///   bootstrap  the middle 95% of the shares of 2,000 resampled test sets
///
///     ./run statistics/coverage
///     ./run statistics/coverage --n 20 --p 0.95       few questions, a very good model
///     ./run statistics/coverage --level 80            another promise
#include <map>

#include "common/args.hpp"
#include "statistics/recipes.hpp"

using namespace lab;
using namespace statistics;

namespace {

/// The bootstrap interval of a test set with `right` ones among n answers. Drawing n answers from
/// the test set with putting back gives a binomial number of right ones.
Interval bootstrap_share(int right, int n, double level, Generator& rng) {
    Values shares;
    for (int b = 0; b < 2000; ++b)
        shares.push_back(static_cast<double>(rng.binomial(n, static_cast<double>(right) / n)) / n);
    shares = sorted(std::move(shares));
    return {nearest_rank(shares, (1 - level) / 2), nearest_rank(shares, (1 + level) / 2)};
}

struct Score {
    int inside = 0, too_low = 0, too_high = 0;
    double width = 0;
    void add(const Interval& i, double p) {
        ++(i.contains(p) ? inside : i.hi < p ? too_low : too_high);
        width += i.width();
    }
};

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "How often does a 95% interval contain the truth?");
    const double p = args.real("--p", 0.7, "the true share of right answers");
    const i64 questions = args.integer("--n", 100, "questions per test (1 to 10,000)");
    const i64 tests = args.integer("--runs", 20000, "how many tests (1 to 1,000,000)");
    const double level = args.real("--level", 95, "the promise in percent") / 100;
    args.done();
    if (!(p > 0 && p < 1 && level > 0 && level < 1) || questions < 1 || questions > 10000 || tests < 1 ||
        tests > 1000000) {
        eprint(
            "--p must lie between 0 and 1, --level between 0 and 100, --n between 1 and 10,000, --runs between 1 and "
            "1,000,000");
        return 2;
    }
    const int n = static_cast<int>(questions), runs = static_cast<int>(tests);
    const double z = normal_quantile((1 + level) / 2);
    Generator rng(0);

    print("The truth: {:g}% right. {:,} tests with n = {} questions each, z = {:.3f}.\n", 100 * p, runs, n, z);
    print("{:<10s} {:>22s} {:>15s} {:>15s} {:>15s}", "recipe", "contains the truth", "lies below it", "lies above it",
          "average width");
    Score simple, wilson, boot;
    std::map<int, Interval> known;  // the same number of right answers gives the same interval
    for (int r = 0; r < runs; ++r) {
        const int right = static_cast<int>(rng.binomial(n, p));
        simple.add(simple_interval(right, n, z), p);
        wilson.add(wilson_interval(right, n, z), p);
        if (!known.contains(right)) known[right] = bootstrap_share(right, n, level, rng);
        boot.add(known[right], p);
    }
    const auto share = [&](int k) { return static_cast<double>(k) / runs; };
    for (const auto& [name, s] :
         {std::pair<const char*, Score>{"simple", simple}, {"Wilson", wilson}, {"bootstrap", boot}})
        print("{:<10s} {:>22.1%} {:>15.1%} {:>15.1%} {:>15.3f}", name, share(s.inside), share(s.too_low),
              share(s.too_high), s.width / runs);

    print("\nThe same promise for other sizes and other truths (simple recipe / Wilson):\n");
    print("{:>8s} | {:>15s} {:>15s} {:>15s} {:>15s}", "n", "p = 0.5", "p = 0.8", "p = 0.95", "p = 0.99");
    for (const int size : {10, 20, 50, 100, 400, 2000}) {
        std::string row = f("{:>8,} |", size);
        for (const double truth : {0.5, 0.8, 0.95, 0.99}) {
            Score a, b;
            for (int r = 0; r < runs; ++r) {
                const double right = static_cast<double>(rng.binomial(size, truth));
                a.add(simple_interval(right, size, z), truth);
                b.add(wilson_interval(right, size, z), truth);
            }
            row += f(" {:>15s}", f("{:.0%} / {:.0%}", share(a.inside), share(b.inside)));
        }
        print("{}", row);
    }
    print("\nThe simple recipe breaks its promise when only a few answers are wrong (or right): then the");
    print("test often contains no wrong answer at all, and it reports \"100% ± 0\". Wilson stays much closer to {:g}%.",
          100 * level);
}
