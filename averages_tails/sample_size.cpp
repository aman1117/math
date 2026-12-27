/// How many samples do I need? You choose how far off the measured share may be and how sure you want to
/// be. The program gives three answers and then tests them.
///
///   - the bell curve: the fewest samples, but it is an approximation
///   - Hoeffding: a guarantee that holds for every sample size
///   - Chebyshev: also a guarantee, from the standard deviation alone, and very careful
///
///     ./run averages_tails/sample_size                              3 points, 95% sure
///     ./run averages_tails/sample_size --margin 1 --sure 99.9       more precise, more certain
///     ./run averages_tails/sample_size --share 2 --margin 0.5       the share of something rare
#include <cmath>

#include "averages_tails/tails.hpp"
#include "common/args.hpp"
#include "common/random.hpp"

using namespace averages_tails;

int main(int argc, char** argv) {
    Args args(argc, argv, "How many samples does a share need, and how often is it wrong then?");
    const double margin = args.real("--margin", 3, "how far off the share may be, in percentage points") / 100;
    const double sure = args.real("--sure", 95, "how often it has to be that close, in percent");
    const double wrong = std::round((100 - sure) * 1e10) / 1e12;  // 100 − 99.9999 is not exactly 0.0001 in a double
    const double p = args.real("--share", 50, "the true share, in percent (50 is the hardest case)") / 100;
    const int surveys = static_cast<int>(args.integer("--surveys", 4000, "how many surveys are simulated"));
    args.done();
    const bool possible = margin >= 0.0001 * (1 - 1e-9) && margin <= 1 && wrong >= 1e-6 * (1 - 1e-9) && wrong <= 0.5 &&
                          p > 0 && p < 1 && surveys >= 1;
    if (!possible) {
        eprint(
            "--margin must be between 0.01 and 100 points, --sure between 50 and 99.9999, --share between 0 and 100, "
            "--surveys at least 1");
        return 2;
    }

    const auto points = [](double m) { return f("{:g} point{}", 100 * m, 100 * m == 1 ? "" : "s"); };
    print("A share of {:g}% is measured with a random sample. It may be off by {} or more in at most", 100 * p,
          points(margin));
    print("{:.4g} of 1,000 surveys. How large must the sample be?\n", 1000 * wrong);
    struct Answer {
        std::string name;
        i64 n;
    };
    const std::vector<Answer> answers = {{"bell curve (approximation)", needed_by_bell(p, margin, wrong)},
                                         {"Hoeffding (guarantee)", needed_by_hoeffding(margin, wrong)},
                                         {"Chebyshev (guarantee)", needed_by_chebyshev(p, margin, wrong)}};
    print("  {:<28s} {:>13s}   {}", "", "samples", "how many of 1,000 surveys are off by that much");
    Generator rng(0);
    for (const auto& [name, n] : answers) {
        std::string truth = "too many samples to add up here";
        if (n <= 3'000'000) truth = f("exactly {:.3g}", 1000 * miss(n, p, margin));
        if (n <= 20'000) {  // more would take too long
            int off = 0;
            for (int s = 0; s < surveys; ++s) off += std::abs(real(rng.binomial(n, p)) / real(n) - p) >= margin - 1e-12;
            truth += f(", simulated {:.3g}", 1000.0 * off / surveys);
        }
        print("  {:<28s} {:>13,}   {}", name, n, truth);
    }

    print("\nWhat costs more: being more precise, or being more certain?\n");
    print("  {:>16s} {:>12s} {:>14s} {:>14s} {:>18s}", "margin", "sure", "bell curve", "Hoeffding", "Chebyshev");
    const auto row = [&](double m, double w) {
        print("  {:>16s} {:>12s} {:>14,} {:>14,} {:>18,}", points(m), f("{:.9g}%", 100 * (1 - w)),
              needed_by_bell(p, m, w), needed_by_hoeffding(m, w), needed_by_chebyshev(p, m, w));
    };
    row(margin, wrong);
    row(margin / 2, wrong);
    row(margin / 4, wrong);
    row(margin, wrong / 10);
    row(margin, wrong / 1000);
    print("\nHalf the margin costs 4 times the samples, in every column. Being wrong 10 times less often costs");
    print("a fixed number of extra samples with Hoeffding, but 10 times as many with Chebyshev.");
}
