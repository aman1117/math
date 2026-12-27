/// A gradient check in miniature. Choose a curve and a point: the slope by formula, and the slope
/// measured with two function calls, for every step size. This is what every gradient_check program in
/// the ml repo does with its loss, once for each weight.
///
///     ./run derivatives/slope_check                            x³ at x = 1
///     ./run derivatives/slope_check --curve tanh --at 0.5      another curve and another point
///     ./run derivatives/slope_check --curve sigmoid --at 2 --wrong     a formula with a typical bug
///     ./run derivatives/slope_check --curve relu --at 0        a corner: there is no single answer
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "derivatives/slopes.hpp"

using namespace lab;
using namespace derivatives;

namespace {

/// A formula that somebody could write by mistake.
struct Bug {
    std::string curve, formula, mistake;
    Fn slope;
};
const std::vector<Bug> bugs = {
    {"square", "x", "the 2 is forgotten", [](double x) { return x; }},
    {"cube", "3x", "the power did not go down by one, but by two", [](double x) { return 3 * x; }},
    {"root", "1 / √x", "the factor 1/2 is forgotten", [](double x) { return 1 / std::sqrt(x); }},
    {"reciprocal", "1/x²", "the minus sign is lost", [](double x) { return 1 / (x * x); }},
    {"exp", "x·e^(x − 1)", "the power rule is for x², not for e^x", [](double x) { return x * std::exp(x - 1); }},
    {"log", "1/x²", "one power too many", [](double x) { return 1 / (x * x); }},
    {"sigmoid", "x(1 − x)", "the formula needs the output a, not the input x", [](double x) { return x * (1 - x); }},
    {"tanh", "1 − a", "the square is forgotten", [](double x) { return 1 - std::tanh(x); }},
    {"logsigmoid", "σ(x)", "the sign inside is lost", [](double x) { return sigmoid(x); }},
    {"silu", "σ(1 − σ)", "only the second part of the product rule is there, without its x", [](double x) { return sigmoid(x) * (1 - sigmoid(x)); }},
    {"relu", "1", "the slope 0 on the left side is forgotten", [](double) { return 1.0; }}};

/// 0 if both agree, 1 if they have nothing in common: the measure used in the ml repo.
double relative_error(double a, double b) { return a == b ? 0 : std::abs(a - b) / (std::abs(a) + std::abs(b)); }

/// How many digits are right, as a bar of at most 12 blocks.
std::string digits(double error) {
    const double right = error == 0 ? 12 : std::clamp(-std::log10(error), 0.0, 12.0);
    return bar(right, 12, 12);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Compare the slope of a curve by formula with a measurement.");
    std::vector<std::string> names;
    for (const Curve& c : curves()) names.push_back(c.name);
    const Curve& c = curve(args.choice("--curve", "cube", names, "which curve"));
    const double x = args.real("--at", 1, "at which point");
    const bool wrong = args.flag("--wrong", "use a formula with a typical bug");
    args.done();
    if (!std::isfinite(c.value(x - 0.1)) || !std::isfinite(c.value(x + 0.1)) || !std::isfinite(c.slope(x))) {
        eprint("{} has no value or no slope near {}", c.formula, x);
        return 2;
    }
    const Bug& bug = *std::find_if(bugs.begin(), bugs.end(), [&](const Bug& b) { return b.curve == c.name; });
    const double by_formula = wrong ? bug.slope(x) : c.slope(x);

    print("The curve {} at x = {:g}. Somebody says that its slope is {}.\n", bold(c.formula), x, bold(wrong ? bug.formula : c.slope_formula));
    print("  slope by this formula: {:.12f}\n", by_formula);
    print("  {:>8s} | {:>16s} {:>9s} {:<12s} | {:>16s} {:>9s} {:<12s}", "step h", "one side", "error", "right digits", "both sides", "error", "right digits");
    for (int k = 1; k <= 16; ++k) {
        const double h = std::pow(10, -k), one = one_sided(c.value, x, h), two = two_sided(c.value, x, h);
        const double e1 = relative_error(one, by_formula), e2 = relative_error(two, by_formula);
        const std::string line = f("  {:>8s} | {:>16.10f} {:>9.0e} {:<12s} | {:>16.10f} {:>9.0e} {:<12s}", "10^-" + std::to_string(k), one, e1, digits(e1), two, e2, digits(e2));
        print("{}", k == 5 ? green(line) : line);
    }
    const double error = relative_error(two_sided(c.value, x, 1e-5), by_formula);
    print("\nThe test: both sides, h = 10^-5, relative error {:.0e}. {}", error, error < 1e-6 ? green("OK: formula and measurement agree.") : red("FAIL: they don't agree."));
    if (c.name == "relu" && std::abs(x) < 0.1 && !wrong) {
        print("\nThis point is at the corner of ReLU, or close to it. If the step reaches over the corner, one side");
        print("measures the slope 1 and the other side the slope 0. A gradient check must stay away from corners.");
    } else if (wrong && error >= 1e-6) {
        print("\nThe bug: {}.", bug.mistake);
        print("A smaller or a larger step does not repair it. That is how you know that the formula is wrong");
        print("and not the measurement.");
    } else if (wrong) {
        print("\nThe bug ({}) can't be seen at this point. Check more than one point.", bug.mistake);
    } else {
        print("\nFrom top to bottom the step gets smaller. At first every row has more right digits: 1 more with one");
        print("side, 2 more with both. Then rounding takes over, and the digits get lost again.");
    }
    return 0;
}
