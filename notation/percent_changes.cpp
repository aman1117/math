/// Percent, percentage points, and why percent changes multiply.
///
/// 1. A hit ratio changes. How much do the hits change, and how much the misses?
/// 2. A chain of changes: +50% and then −50% is not 0.
/// 3. How much must a value rise to undo a fall?
///
///     ./run notation/percent_changes
///     ./run notation/percent_changes --from 80 --to 85
///     ./run notation/percent_changes --changes 10 10 10 -30
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

/// "+27%" or "−27%". The plain word "percent" hides the base; the caller must name it.
std::string signed_percent(double fraction) {
    const double p = round_to(fraction * 100, 2);
    return (p < 0   ? "−"
            : p > 0 ? "+"
                    : "") +
           (std::abs(p) >= 1000 ? f("{:,.0f}%", std::abs(p)) : f("{:.4g}%", std::abs(p)));
}

/// The value after all changes, each one taken from the value before it.
double after(double value, const std::vector<double>& changes) {
    for (const double c : changes) value *= 1 + c / 100;
    return value;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Percent, percentage points, and chains of changes.");
    const double from = args.real("--from", 99, "hit ratio before, in percent");
    const double to = args.real("--to", 98, "hit ratio after, in percent");
    const std::vector<double> changes = args.reals("--changes", {50, -50}, "a chain of changes in percent");
    args.done();
    if (!(from > 0 && from < 100 && to >= 0 && to <= 100) || changes.empty() ||
        std::any_of(changes.begin(), changes.end(), [](double c) { return !(c >= -100 && c <= 10000); })) {
        eprint("--from must be between 0 and 100, --to from 0 to 100, and --changes needs numbers from -100 to 10000");
        return 2;
    }

    const double requests = 100000, hits0 = requests * from / 100, hits1 = requests * to / 100,
                 miss0 = requests - hits0, miss1 = requests - hits1;
    print("1. A cache gets {:,.0f} requests per second. Its hit ratio changes from {:g}% to {:g}%.\n", requests, from,
          to);
    print("  {:<20} {:>10} {:>10}   {}", "", "before", "after", "change");
    print("  {:<20} {:>10} {:>10}   {} percentage point{}", "hit ratio", f("{:g}%", from), f("{:g}%", to),
          (to < from ? "−" : "+") + f("{:g}", std::abs(round_to(to - from, 6))), std::abs(to - from) == 1 ? "" : "s");
    print("  {:<20} {:>10,.0f} {:>10,.0f}   {}", "hits per second", hits0, hits1, signed_percent(hits1 / hits0 - 1));
    print("  {:<20} {:>10,.0f} {:>10,.0f}   {}  (this is the load on the database)", "misses per second", miss0, miss1,
          bold(signed_percent(miss1 / miss0 - 1)));
    print("\n   One event, three numbers. A change in percent only has a meaning if you say \"of what\".\n");

    std::vector<std::string> names;
    for (const double c : changes) names.push_back(signed_percent(c / 100));
    print("2. Start at 100 and apply {} one after the other.\n", join(names, ", "));
    print("  {:>8} {:>10} {:>12}", "change", "factor", "value");
    double value = 100, sum = 0;
    print("  {:>8} {:>10} {:>12}", "", "", "100");
    for (const double c : changes) {
        value *= 1 + c / 100;
        sum += c;
        print("  {:>8} {:>10} {:>12.6g}   {}", signed_percent(c / 100), f("× {:g}", 1 + c / 100), value,
              bar(value, 250, 50));
    }
    std::vector<double> turned(changes.rbegin(), changes.rend());
    print("\n   In total: {}. Adding the percentages would give {}.", bold(signed_percent(value / 100 - 1)),
          signed_percent(sum / 100));
    print(
        "   In the opposite order you get {:.6g} too: the factors are the same, and the order of a product does not "
        "matter.\n",
        after(100, turned));

    print("3. How much must a value rise to undo a fall?\n");
    print("  {:>8} {:>12} {:>17} {:>14}", "fall", "what is left", "factor to go back", "rise needed");
    for (const double fall : {1.0, 10.0, 20.0, 50.0, 75.0, 90.0, 99.0})
        print("  {:>8} {:>12} {:>17} {:>14}", signed_percent(-fall / 100), f("{:g}%", 100 - fall),
              f("1 / {:g} = {:.4g}", 1 - fall / 100, 1 / (1 - fall / 100)), signed_percent(1 / (1 - fall / 100) - 1));
    print("\n   The rise is taken from the smaller value, so it always needs more percent than the fall.");
}
