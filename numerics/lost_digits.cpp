/// A correct formula that prints a wrong number: how long do n pieces of a file on n disks survive, if
/// any `lost` of them may be missing? (The model is explained in reliability/README.md, "Durability".)
///
/// The equations for the average time until the data is lost are solved three times:
///   elimination   the usual way to solve linear equations, in double. It subtracts almost equal numbers.
///   ladder        a formula for the same time that only adds, multiplies and divides, in double
///   exact         the ladder with exact fractions (numerics/exact.hpp): nothing is rounded
///
///     ./run numerics/lost_digits
///     ./run numerics/lost_digits --hours 24          a slower repair: elimination is right to 1%
///     ./run numerics/lost_digits --disks 3 --lost 2  three copies
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "numerics/lost_digits.hpp"

using namespace numerics;

namespace {

std::string percent(double relative) { return std::abs(relative) < 1e-9 ? "0" : f("{:+.1%}", relative); }
/// "wrong by 2e-16 of its value" for the tiny errors, a percentage for the visible ones.
std::string how_wrong(double relative) { return std::abs(relative) < 1e-6 ? f("{:.0e} of its value", std::abs(relative)) : f("{:+.1%}", relative); }

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Solve the same equations with and without subtracting almost equal numbers.");
    Group g{static_cast<int>(args.integer("--disks", 14, "pieces, one per disk (14 = 10 data + 4 parity)")),
            static_cast<int>(args.integer("--lost", 4, "how many may be missing at the same time")), 0, 0};
    const double hours = args.real("--hours", 6, "average time of one repair");
    const double yearly = args.real("--afr", 0.02, "share of all disks that die per year");
    args.done();
    if (g.lost < 1 || g.lost >= g.disks) {
        eprint("--lost must be between 1 and disks - 1");
        return 2;
    }
    g.die = -std::log(1 - yearly) / 8766;  // 8766 hours are one year
    g.repair = 1 / hours;

    const auto fractions = ladder<Fraction>(g, as_fraction);
    const auto ladder_climbs = ladder<double>(g, as_double);
    const Eliminated e = eliminate(g);
    print("{} disks, {} may be missing. A disk dies once in {:,.0f} hours, a repair takes {:g} hours.", g.disks, g.lost, 1 / g.die, hours);
    print("Repairs are {:,.0f} times faster than deaths. The error of each climb, state by state:\n", g.repair / g.die);
    print("  {:>8s} {:>10s} {:>12s} {:>14s} {:>14s} {:>14s}", "missing", "b / a", "climb (h)", "elimination", "estimate", "ladder");
    double expected = std::ldexp(1.0, -53);  // the largest relative error of one rounding
    for (int i = 0; i <= g.lost; ++i) {
        const auto k = static_cast<std::size_t>(i);
        const double truth = fractions[k].value(), factor = i ? g.repairs(i) / g.deaths(i) : 1;
        expected *= factor;
        print("  {:>8d} {:>10s} {:>12.3g} {:>14.1e} {:>14.1e} {:>14.1e}", i, i ? f("{:,.0f}", factor) : "", truth, std::abs(e.climb[k] / truth - 1), expected, std::abs(ladder_climbs[k] / truth - 1));
    }
    print("\n  The elimination computes (a + b) - b · back, with a = deaths and b = repairs. The answer is a, but");
    print("  a is b / a times smaller than b. So every state multiplies the relative error by about b / a.");
    print("  Estimate: {:.1e}, the error of one rounding, times all b / a so far.\n", std::ldexp(1.0, -53));

    const double truth = exact_total(g), ladder_sum = ladder_total(g);
    print("  average time until the data is lost, in hours:");
    print("    {:<28s} {:.6e}", "exact fractions", truth);
    print("    {:<28s} {:.6e}   wrong by {}", "ladder in double", ladder_sum, green(how_wrong(ladder_sum / truth - 1)));
    print("    {:<28s} {:.6e}   wrong by {}", "elimination in double", e.total, red(how_wrong(e.total / truth - 1)));
    print("    {:<28s} {:.6e}   wrong by {}   (the solver in common/linalg)", "elimination, other order", by_solver(g), red(how_wrong(by_solver(g) / truth - 1)));
    Fraction sum = 0;
    for (const Fraction& c : fractions) sum = sum + c;
    print("  The exact answer is a fraction of two whole numbers with {} and {} digits.\n", sum.n.str().size(), sum.d.str().size());

    print("The same with other repair times:");
    print("  {:>8s} {:>12s} {:>14s} {:>14s} {:>14s}", "repair", "exact (h)", "ladder", "elimination", "solver");
    for (const double h : {1.0, 3.0, 6.0, 12.0, 24.0, 48.0}) {
        Group other = g;
        other.repair = 1 / h;
        const double x = exact_total(other);
        print("  {:>6g} h {:>12.3g} {:>14s} {:>14s} {:>14s}", h, x, percent(ladder_total(other) / x - 1), percent(eliminate(other).total / x - 1), percent(by_solver(other) / x - 1));
    }
    print("\n  A percentage below -100% means a negative time. The fast repairs are the good systems, and there the");
    print("  elimination fails. Its numbers also change with the compiler and the CPU: that alone is a warning.");
}
