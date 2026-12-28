/// A correct formula that prints a wrong number: how long do n pieces of a file on n disks survive, if
/// any `lost` of them may be missing? (The model is explained in reliability/README.md, "Durability".)
///
/// The equations for the average time until the data is lost are solved three times:
///   elimination   the usual way to solve linear equations, in double. It subtracts almost equal numbers.
///   ladder        a formula for the same time that only adds, multiplies and divides, in double
///   exact         the ladder with exact fractions (numerics/exact.hpp): nothing is rounded
///
///     ./run numerics/lost_digits
///     ./run numerics/lost_digits --afr 0.02000000001   2% changed in the 10th digit: another wrong answer
///     ./run numerics/lost_digits --hours 24            a slower repair: elimination is right to 1%
///     ./run numerics/lost_digits --disks 3 --lost 2    three copies
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "numerics/lost_digits.hpp"

using namespace numerics;

namespace {

/// A relative error: a percentage if you can see it, "2e-16" if it is tiny.
std::string shown(double relative) {
    return relative == 0 ? "0" : std::abs(relative) < 1e-3 ? f("{:.0e}", std::abs(relative)) : f("{:+.1%}", relative);
}
std::string judged(double relative) {
    return std::abs(relative) < 1e-3 ? green(shown(relative)) : red(shown(relative));
}
std::string ratio(double x) { return x < 10 || x >= 1e9 ? f("{:.2g}", x) : f("{:,.0f}", x); }

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Solve the same equations with and without subtracting almost equal numbers.");
    const i64 disks = args.integer("--disks", 14, "pieces, one per disk (14 = 10 data + 4 parity)");
    const i64 lost = args.integer("--lost", 4, "how many may be missing at the same time");
    const double hours = args.real("--hours", 6, "average time of one repair");
    const double yearly = args.real("--afr", 0.02, "share of all disks that die per year");
    args.done();
    if (disks < 2 || disks > 1000 || lost < 1 || lost > 20 || lost >= disks) {
        eprint("--disks must be from 2 to 1000, and --lost from 1 to 20 and below --disks");
        return 2;
    }
    if (hours < 0.001 || hours > 1e6 || yearly < 1e-6 || yearly > 0.99) {
        eprint("--hours must be from 0.001 to 1000000, and --afr from 0.000001 to 0.99 (0.02 means 2% per year)");
        return 2;
    }
    const Group g{static_cast<int>(disks), static_cast<int>(lost), -std::log(1 - yearly) / 8766,
                  1 / hours};  // 8766 hours are one year

    const auto fractions = ladder<Fraction>(g, as_fraction);
    const auto ladder_climbs = ladder<double>(g, as_double);
    const Eliminated e = eliminate(g);
    print("{} disks, {} may be missing. A disk dies once in {:,.0f} hours, a repair takes {:g} hours.", g.disks, g.lost,
          1 / g.die, hours);
    print("a is the rate at which the next disk dies, b the rate of all running repairs. Climb is the average time");
    print("until one more piece is missing. The last three columns are relative errors of the climb:\n");
    print("  {:>8s} {:>12s} {:>12s} {:>14s} {:>14s} {:>14s}", "missing", "b / a", "climb (h)", "elimination",
          "estimate", "ladder");
    double expected = std::ldexp(1.0, -53);  // the largest relative error of one rounding
    for (int i = 0; i <= g.lost; ++i) {
        const auto k = static_cast<std::size_t>(i);
        const double truth = fractions[k].value(), factor = i ? g.repairs(i) / g.deaths(i) : 1;
        expected *= std::max(factor, 1.0);
        print("  {:>8d} {:>12s} {:>12.3g} {:>14.1e} {:>14.1e} {:>14.1e}", i, i ? ratio(factor) : "", truth,
              std::abs(e.climb[k] / truth - 1), expected, std::abs(ladder_climbs[k] / truth - 1));
    }
    print("\n  The elimination computes (a + b) - b · c, where c should be 1. The right result is a, but a is b / a");
    print("  times smaller than b. So every line multiplies the relative error by about b / a.");
    print("  Estimate: {:.1e}, the error of one rounding, times all b / a so far.\n", std::ldexp(1.0, -53));

    const double truth = exact_total(g), ladder_sum = ladder_total(g);
    print("  average time until the data is lost, in hours:");
    print("    {:<28s} {:.6e}", "exact fractions", truth);
    print("    {:<28s} {:.6e}   error {}", "ladder in double", ladder_sum, judged(ladder_sum / truth - 1));
    print("    {:<28s} {:.6e}   error {}", "elimination in double", e.total, judged(e.total / truth - 1));
    print("    {:<28s} {:.6e}   error {}   (the solver in common/linalg)", "elimination, other order", by_solver(g),
          judged(by_solver(g) / truth - 1));
    Fraction sum = 0;
    for (const Fraction& c : fractions) sum = sum + c;
    print("  The exact answer is a fraction of two whole numbers with {} and {} digits (never shortened).\n",
          sum.n.str().size(), sum.d.str().size());

    print("The same with other repair times:");
    print("  {:>8s} {:>12s} {:>14s} {:>14s} {:>14s}", "repair", "exact (h)", "ladder", "elimination", "solver");
    for (const double h : {1.0, 3.0, 6.0, 12.0, 24.0, 48.0}) {
        Group other = g;
        other.repair = 1 / h;
        const double x = exact_total(other);
        print("  {:>6g} h {:>12.3g} {:>14s} {:>14s} {:>14s}", h, x, shown(ladder_total(other) / x - 1),
              shown(eliminate(other).total / x - 1), shown(by_solver(other) / x - 1));
    }
    print("\n  A percentage below -100% means a negative time. The fast repairs are the good systems, and there the");
    print("  elimination fails. Its numbers also change with the compiler, the CPU and the last digits of the input:");
    print("  that alone is a warning.");
}
