/// Refresh a popular cached value a little before it expires (XFetch), and count how many requests start
/// the same refresh. Two areas under one curve answer it, and a simulation checks them.
///
///     ./run integrals/early_refresh
///     ./run integrals/early_refresh --beta 2           start earlier, with fewer others
///     ./run integrals/early_refresh --rate 50000       100 times the traffic: does it cost more refreshes?
///     ./run integrals/early_refresh --rate 2           too few requests: the value expires before anybody comes
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "integrals/areas.hpp"

using namespace integrals;

namespace {

struct Result {
    double left = 0, others = 0, too_late = 0;
};
/// Averages over many refreshes.
Result simulate(const EarlyRefresh& x, int runs, i64 seed) {
    Random rng(seed);
    Result sum;
    for (int i = 0; i < runs; ++i) {
        const Refresh r = simulate_refresh(x, rng);
        sum.left += r.left;
        sum.others += r.others;
        sum.too_late += r.too_late;
    }
    return {sum.left / runs, sum.others / runs, sum.too_late / runs};
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "How many requests refresh the same cached value early?");
    EarlyRefresh x;
    x.rate = args.real("--rate", x.rate, "requests per second");
    x.recompute = args.real("--recompute", x.recompute, "seconds that one refresh takes");
    x.beta = args.real("--beta", x.beta, "larger: start earlier");
    const i64 refreshes = args.integer("--refreshes", 20000, "simulated refreshes");
    const i64 seed = args.integer("--seed", 1, "another seed gives other requests");
    args.done();
    const auto sensible = [](double v) { return v >= 1e-6 && v <= 1e9; };
    if (!sensible(x.rate) || !sensible(x.recompute) || !sensible(x.beta) || refreshes < 1) {
        eprint("--rate, --recompute and --beta go from 0.000001 to 1,000,000,000, and --refreshes must be at least 1");
        return 2;
    }
    if (static_cast<double>(refreshes) *
            std::max(1.0, std::min(std::exp(1 / std::min(x.beta, 0.5)), x.rate * x.recompute)) >
        5e7) {  // the smallest β of this run brings the most
        eprint("that would be too much work: choose fewer --refreshes or a larger --beta");
        return 2;
    }
    const int runs = static_cast<int>(refreshes);

    print("{:g} requests per second, a refresh takes {:g} s, β = {:g}.", x.rate, x.recompute, x.beta);
    print("A request that finds u seconds left starts a refresh with the chance e^(−u / {:g}).\n", x.fade());
    print("  {:>14s} {:>16s} {:>26s}", "seconds left", "starts per s", "starts expected until now");
    const double middle = std::max(x.fade(), x.mean_left());
    for (const double part : {2.0, 1.5, 1.25, 1.0, 0.75, 0.5}) {
        const double u = part * middle, area = x.starts_between(HUGE_VAL, u);
        print("  {:>14.3f} {:>16.2f} {:>26.3f}   {}", u, x.starts_per_second(u), area,
              blue(bar(std::min(area, 40.0), 40, 40)));
    }
    print("\n  The last column is an area: all the time up to now, under the curve of the column before it.");
    const double in_total = x.starts_between(HUGE_VAL, 0);
    if (in_total > 1)
        print("  The first refresh starts when about one start was to be expected.\n");
    else
        print(
            "  It never gets to 1: until the value expires, only {:.2g} starts are to be expected. Often nobody starts "
            "in time.\n",
            in_total);

    const Result r = simulate(x, runs, seed);
    print("  {:<48s} {:>10s} {:>10s}", f("{:,} simulated refreshes", runs), "simulated", "formula");
    print("  {:<48s} {:>10.3f} {:>10.3f}", "seconds left when the first refresh starts", r.left, x.mean_left());
    print("  {:<48s} {:>10.3f} {:>10s}", "others that start while it is running", r.others,
          f(x.others() < 1e5 ? "{:.3f}" : "{:.1e}", x.others()));
    print("  {:<48s} {:>10.1%}", "values that expired before anybody started", r.too_late);
    if (!x.formulas_hold())
        print("\n  {} They need so much traffic that the refresh is finished before the value expires.",
              red("The formulas do not hold here."));

    print("\nOther settings of β, with the same traffic:\n");
    print("  {:>6s} {:>24s} {:>18s} {:>18s}", "β", "seconds left at start", "calls per refresh", "formula e^(1/β)");
    for (const double beta : {0.5, 1.0, 2.0, 4.0}) {
        EarlyRefresh y = x;
        y.beta = beta;
        const Result s = simulate(y, runs, seed + 1);
        print("  {:>6g} {:>24.2f} {:>18.2f} {:>18.2f}  {}", beta, s.left, 1 + s.others, 1 + y.others(),
              y.formulas_hold() ? bar(1 + s.others, 10, 24) : red("too little traffic for the formula"));
    }
    print(
        "\nA larger β starts earlier and brings fewer others. If there is enough traffic, its amount does not matter.");
}
