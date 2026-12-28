/// Fit a trend line to your own numbers and see why it is the best one.
///
/// The program prints the line, every miss, the two right angles that make it the best line, and R².
/// With --limit it says when the line reaches a level, and what other ways to draw a line would say.
///
///     ./run eigen_svd/trend                                          the four months of the lesson
///     ./run eigen_svd/trend --y 11 10 15 4 --limit 30                an outage in the last month
///     ./run eigen_svd/trend --y 20 26 26                             three packet delays (Your turn)
///     ./run eigen_svd/trend --growth --y 100 104 109 112 118 122 --limit 200
///                                                                    growth in percent: fit the logarithm
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "eigen_svd/by_hand.hpp"

using namespace eigen_svd;

namespace {

/// "−3" with a real minus sign.
std::string number(double x) { return (x < 0 ? "−" : "") + f("{:.4g}", std::abs(x)); }
std::string signed_number(double x) {
    return std::abs(x) < 5e-10 ? "0" : (x < 0 ? "−" : "+") + f("{:.4g}", std::abs(x));
}

/// "in step 10.0", or why there is no such step to come. The measurements begin with the value `first`
/// and end at step `last`.
std::string arrival(const Line& line, double level, double first, double last) {
    const std::string never = "never, if the line goes on like this";
    if (line.slope == 0) return line.start == level ? "in every step" : never;
    const double step = line.reaches(level);
    if (step >= last - 1e-9) return f(step < 1e6 ? "in step {:.1f}" : "in step {:.3g}", step);
    const bool other_side = (first - level) * (line.at(last) - level) <= 0;
    return other_side ? "already passed" : never;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Least squares for a line, with your own numbers.");
    const std::vector<double> measured =
        args.reals("--y", {11, 10, 15, 16}, "measurements at t = 0, 1, 2, ... (at least 3)");
    const double limit = args.real("--limit", 30, "when does the line reach this level?");
    const bool growth = args.flag("--growth", "fit ln y instead of y: a constant growth in percent");
    args.done();
    if (measured.size() < 3 || (growth && *std::min_element(measured.begin(), measured.end()) <= 0)) {
        eprint("give at least 3 numbers after --y (positive ones with --growth)");
        return 2;
    }
    std::vector<double> t, y;
    for (std::size_t i = 0; i < measured.size(); ++i) {
        t.push_back(static_cast<double>(i));
        y.push_back(growth ? std::log(measured[i]) : measured[i]);
    }
    const std::string name = growth ? "ln y" : "y";

    const Line line = trend_line(t, y);
    const std::vector<double> miss = residuals(line, t, y);
    double largest = 1e-300;
    for (const double r : miss) largest = std::max(largest, std::abs(r));
    print("The line with the smallest sum of squares:   {} = {} {} {} · t\n", name, bold(number(line.start)),
          line.slope < 0 ? "−" : "+", bold(number(std::abs(line.slope))));
    print("  {:>4s} {:>10s} {:>10s} {:>10s} {:>12s}", "t", name, "line", "miss", "miss²");
    double along_ones = 0, along_t = 0;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const double r = miss[i];
        along_ones += r;
        along_t += r * t[i];
        print("  {:>4.0f} {:>10s} {:>10s} {:>10s} {:>12.4g}   {}", t[i], number(y[i]), number(line.at(t[i])),
              signed_number(r), r * r, r < 0 ? red(bar(-r, largest, 20)) : green(bar(r, largest, 20)));
    }
    print("\n  Sum of the squares: {:.4g}. No other line has a smaller one:", sum_of_squares(miss));
    const std::size_t last = t.size() - 1;
    const Line ends{y[0], (y[last] - y[0]) / t[last]},
        recent{y[last] - (y[last] - y[last - 1]) * t[last], y[last] - y[last - 1]}, flat{average(y), 0};
    const std::vector<std::pair<std::string, Line>> others = {{"through the first and the last point", ends},
                                                              {"through the last two points", recent},
                                                              {"flat, at the mean", flat}};
    for (const auto& [what, other] : others) print("     {:<38s} {:.4g}", what, sum_of_squares(residuals(other, t, y)));

    print("\n  Why it is the best: the misses, seen as one arrow with {} numbers, stand at a right angle", t.size());
    print("  to both columns of the table.   misses · (1, 1, ...) = {}   misses · (0, 1, 2, ...) = {}",
          signed_number(along_ones), signed_number(along_t));
    if (variance(y) == 0)
        print("\n  All measurements are equal. There is no variation to explain, so R² does not exist.");
    else
        print("\n  R² = {:.2f}: the line explains {:.0%} of the variation of {}.", r_squared(line, t, y),
              r_squared(line, t, y), name);
    if (growth)
        print("  A slope of {} for the logarithm means a factor of e^({}) = {:.4f} per step: {}.", number(line.slope),
              number(line.slope), std::exp(line.slope),
              bold(signed_number(round_to(100 * (std::exp(line.slope) - 1), 2)) + "% per step"));

    if (growth && limit <= 0) return 0;
    const double level = growth ? std::log(limit) : limit;
    print("\nWhen is {:g} reached?", limit);
    print("     least squares                          {}", bold(arrival(line, level, y[0], t[last])));
    for (std::size_t k = 0; k < 2; ++k)
        print("     {:<38s} {}", others[k].first, arrival(others[k].second, level, y[0], t[last]));
    print("\nThe line knows only the {} points above. Far to the right it is a hope, not a measurement.", t.size());
}
