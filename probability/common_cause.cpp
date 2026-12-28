/// How often are ALL copies of something down?
///
/// Every copy is down 1% of the time. If the copies fail independently, the chances multiply and
/// three copies look almost perfect. Now let a small part of the same 1% have a common cause: a bad
/// config push, a power feed, a bug that all copies share. Every single copy looks as good as
/// before, but the result is a thousand times worse, and more copies do not help.
///
///     ./run probability/common_cause
///     ./run probability/common_cause --shared 0.01                 only 1% of the failures is shared
///     ./run probability/common_cause --down 5 --shared 0.5 --copies 4
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "probability/chance.hpp"

using namespace lab;

namespace {

/// A share of the time as time per year, in a unit that a person can imagine.
std::string per_year(double share) {
    const double s = share * 365 * 86400;
    if (s >= 36000) return f("{:.0f} hours", s / 3600);
    if (s >= 3600) return f("{:.1f} hours", s / 3600);
    if (s >= 60) return f("{:.0f} minutes", s / 60);
    return s >= 1 ? f("{:.0f} seconds", s) : f("{:.2g} seconds", s);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Three copies that are each down 1% of the time: how often are all of them down?");
    const double p = args.real("--down", 1, "percent of the time that each copy is down") / 100;
    const double c =
        args.real("--shared", 0.1, "percent of the time that a common cause takes all copies down (part of --down)") /
        100;
    const i64 most = args.integer("--copies", 5, "how many copies, at most");
    const i64 minutes = args.integer("--minutes", 20000000, "how many minutes are simulated");
    args.done();
    if (!(p > 0 && p < 1 && c >= 0 && c <= p && most >= 1 && most <= 100 && minutes >= 1)) {
        eprint(
            "need --down above 0 and below 100, --shared from 0 to --down, --copies from 1 to 100 and --minutes of at "
            "least 1");
        return 2;
    }
    const int copies = static_cast<int>(most);
    // Each copy is down p of the time in total: c of it together with the others, the rest alone.
    const double q = (p - c) / (1 - c);

    std::vector<i64> alone(static_cast<std::size_t>(copies) + 1),
        shared(alone);  // minutes in which the first n copies are all down
    Generator rng(0);
    for (i64 t = 0; t < minutes; ++t) {
        int n = 0;
        while (n < copies && rng.random() < p) ++n;
        for (int k = 1; k <= n; ++k) ++alone[k];
        const bool common = rng.random() < c;
        n = common ? copies : 0;
        while (n < copies && rng.random() < q) ++n;
        for (int k = 1; k <= n; ++k) ++shared[k];
    }
    const auto per_million = [](double share) {
        return share >= 1e-5 ? f("{:,.0f}", 1e6 * share) : f("{:.2g}", 1e6 * share);
    };
    const auto measured = [&](const std::vector<i64>& count, int n) {
        return static_cast<double>(count[static_cast<std::size_t>(n)]) / static_cast<double>(minutes);
    };

    print("Every copy is down {:g}% of the time. In how many of 1,000,000 minutes are ALL copies down?\n", 100 * p);
    print("{:>6s} | {:^37s} | {:^37s}", "", "independent failures", f("a common cause {:g}% of the time", 100 * c));
    print("{:>6s} | {:>10s} {:>10s} {:>15s} | {:>10s} {:>10s} {:>15s}", "copies", "formula", "simulated", "per year",
          "formula", "simulated", "per year");
    for (int n = 1; n <= copies; ++n) {
        const double a = probability::all_down(n, p), b = probability::all_down(n, q, c);
        print("{:>6d} | {:>10s} {:>10s} {:>15s} | {:>10s} {:>10s} {:>15s}", n, per_million(a),
              per_million(measured(alone, n)), per_year(a), per_million(b), per_million(measured(shared, n)),
              per_year(b));
    }
    const int n = std::min(3, copies);
    if (n > 1 && c > 0) {
        const double worse = probability::all_down(n, q, c) / probability::all_down(n, p);
        print("\nWith {} copies the common cause makes the result {} times worse than the product says.", n,
              f(worse < 10 ? "{:.1f}" : "{:,.0f}", worse));
        print("More copies make the second part of  c + (1 - c) · q^n  smaller. They never touch the {:g}% in front.",
              100 * c);
    } else if (n == 1) {
        print("\nWith one copy there is nothing to multiply. Try --copies 5.");
    } else {
        print("\nWithout a common cause the product is right. Try --shared 0.1.");
    }
    print("({:,} simulated minutes. What happens less than once in that time shows up as 0.)", minutes);
}
