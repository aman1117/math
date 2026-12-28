/// How many strips does an area need? Cut it into 1, 2, 4, ... strips and compare four ways to choose the
/// height of a strip: its left edge, a straight line across the top (trapezoid), its middle, and
/// Simpson's mix of the last two. Look at the factor behind each error: it tells you the rule.
///
///     ./run integrals/strips                                   the bell curve from 0 to 1
///     ./run integrals/strips --curve bell --from -3 --to 3     99.7% of all values
///     ./run integrals/strips --curve refresh                   the early refresh of a cache
///     ./run integrals/strips --curve hyperbola --to 1000       steep at the start, flat later
///     ./run integrals/strips --curve jump                      a curve with a step spoils every rule
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "integrals/areas.hpp"

using namespace integrals;

namespace {

struct Rule {
    std::string name;
    double (*area)(const Fn&, double, double, i64);
};
const std::vector<Rule> RULES = {
    {"left edge", left_edge}, {"trapezoid", trapezoid}, {"middle", midpoint}, {"Simpson", simpson}};

/// The smallest power of 2 whose error is below the limit, or 0 if 2^22 strips are not enough.
i64 strips_needed(const Rule& rule, const Curve& c, double a, double b, double truth, double limit) {
    for (i64 n = 1; n <= i64{1} << 22; n *= 2)
        if (std::abs(rule.area(c.height, a, b, n) - truth) <= limit) return n;
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Areas from strips: how fast does the error disappear?");
    std::vector<std::string> names;
    for (const Curve& c : curves()) names.push_back(c.name);
    const Curve c = curve(args.choice("--curve", "bell", names, "which curve"));
    const double a = args.real("--from", c.from, "left end (default: the example of the README)");
    const double b = args.real("--to", c.to, "right end");
    const double limit = args.real("--error", 1e-6, "the error that you accept, for the last table");
    const i64 most = args.integer("--strips", 256, "largest number of strips in the first table");
    args.done();
    const double truth = c.area_so_far(b) - c.area_so_far(a);
    if (!(a < b) || !std::isfinite(b - a) || !std::isfinite(truth) || !(limit > 0) || most < 1 ||
        most > (i64{1} << 22)) {
        eprint(
            "--from must be smaller than --to, the curve must exist between them, --error must be positive and "
            "--strips at most 4,194,304");
        return 2;
    }

    print("{}: {}, from {:g} to {:g}", bold(c.formula), c.story, a, b);
    print("The exact area is {:.10g}.\n", truth);
    print("Error of the area, and how many times smaller it is than with half as many strips:\n");
    std::string head = f("  {:>7s}", "strips");
    for (const Rule& r : RULES) head += f(" {:>19s}", r.name);
    print("{}", head);
    std::vector<double> before(RULES.size(), 0);
    for (i64 n = 1; n <= most; n *= 2) {
        std::string row = f("  {:>7d}", n);
        for (std::size_t r = 0; r < RULES.size(); ++r) {
            const double area = RULES[r].area(c.height, a, b, n), error = area - truth;
            // Below 14 digits the error is only the rounding of the computer, so a factor means nothing.
            const bool rounding = std::abs(error) <= 1e-14 * std::max(std::abs(area), std::abs(truth));
            const std::string factor =
                n > 1 && !rounding && before[r] != 0 ? f("÷ {:<5.3g}", std::abs(before[r] / error)) : "";
            row += rounding ? f(" {:>11s} {:7s}", "0", "") : f(" {:>+11.1e} {:7s}", error, factor);
            before[r] = rounding ? 0 : error;
        }
        print("{}", row);
    }

    print("\nHow many strips until the error is below {:g}? (Only powers of 2 are tried.)\n", limit);
    for (const Rule& r : RULES) {
        const i64 n = strips_needed(r, c, a, b, truth, limit);
        print("  {:<10s} {:>12s}", r.name, n == 0 ? "over 4 million" : f("{:,}", n));
    }
    print(
        "\nFor a smooth curve and narrow strips the factors are 2, 4, 4 and 16. A corner, a jump or an infinite slope "
        "spoils them.");
    if (std::abs(c.height(a) - c.height(b)) <= 1e-9 * std::abs(c.height(a)))
        print(
            "Here the curve is equally high at both ends. Then the left edges add up to the same area as the "
            "trapezoids, so they get 4, too.");
}
