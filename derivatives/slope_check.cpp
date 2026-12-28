/// A gradient check in miniature. Choose a curve and a point: the slope by formula, and the slope
/// measured with two function calls, for every step size. This is what every gradient_check program in
/// the ml repo does with its loss, once for each weight.
///
///     ./run derivatives/slope_check                            x³ at x = 1
///     ./run derivatives/slope_check --curve tanh --at 0.5      another curve and another point
///     ./run derivatives/slope_check --curve sigmoid --at 2 --wrong     a formula with a typical bug
///     ./run derivatives/slope_check --curve relu --at 0        a corner: there is no single answer
///     ./run derivatives/slope_check --curve cube --at 0        a slope of 0: the relative error is no help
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
    {"silu", "σ(1 − σ)", "only the second part of the product rule is there, without its x",
     [](double x) { return sigmoid(x) * (1 - sigmoid(x)); }},
    {"relu", "1", "the slope 0 on the left side is forgotten", [](double) { return 1.0; }}};

/// 0 if both agree, 1 if they have nothing in common: the measure used in the ml repo.
double relative_error(double a, double b) { return a == b ? 0 : std::abs(a - b) / (std::abs(a) + std::abs(b)); }
/// If the true slope is 0, the relative error is 1 as soon as the measurement is not exactly 0. Then
/// look at the two numbers themselves.
bool both_tiny(double a, double b) { return std::max(std::abs(a), std::abs(b)) < 1e-9; }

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
    const double x = args.real("--at", 1, "at which point, from -1000 to 1000");
    const bool wrong = args.flag("--wrong", "use a formula with a typical bug");
    args.done();
    if (!(std::abs(x) <= 1000)) {
        eprint("--at must be from -1000 to 1000: farther away, rounding would need larger steps");
        return 2;
    }
    if (!std::isfinite(c.value(x - 0.1)) || !std::isfinite(c.value(x + 0.1)) || !std::isfinite(c.slope(x))) {
        eprint(
            "the steps reach from {:g} to {:g}, but {} is not defined everywhere there, or it is too large for a "
            "double",
            x - 0.1, x + 0.1, c.formula);
        return 2;
    }
    const Bug& bug = *std::find_if(bugs.begin(), bugs.end(), [&](const Bug& b) { return b.curve == c.name; });
    const double by_formula = wrong ? bug.slope(x) : c.slope(x);

    print("The curve {} at x = {:g}. Somebody says that its slope is {}.\n", bold(c.formula), x,
          bold(wrong ? bug.formula : c.slope_formula));
    const bool large = std::abs(by_formula) >= 1e5;
    const std::string number = large ? "{:>16.9e}" : "{:>16.10f}";
    print("  slope by this formula: {}\n", f(large ? "{:.12e}" : "{:.12f}", by_formula));
    print("  {:>8s} | {:>16s} {:>9s} {:<12s} | {:>16s} {:>9s} {:<12s}", "step h", "one side", "error", "right digits",
          "both sides", "error", "right digits");
    for (int k = 1; k <= 16; ++k) {
        const double h = std::pow(10, -k), one = one_sided(c.value, x, h), two = two_sided(c.value, x, h);
        const double e1 = relative_error(one, by_formula), e2 = relative_error(two, by_formula);
        const std::string line = f("  {:>8s} | {} {:>9.0e} {:<12s} | {} {:>9.0e} {:<12s}", "10^-" + std::to_string(k),
                                   f(number, one), e1, digits(e1), f(number, two), e2, digits(e2));
        print("{}", k == 5 ? green(line) : line);
    }
    const double measured = two_sided(c.value, x, 1e-5), error = relative_error(measured, by_formula);
    const bool tiny = both_tiny(measured, by_formula), agree = error < 1e-6 || tiny;
    print("\nThe test: both sides, h = 10^-5, relative error {:.0e}. {}", error,
          agree ? green("OK: formula and measurement agree.") : red("FAIL: they don't agree."));
    if (tiny && relative_error(one_sided(c.value, x, 1e-5), by_formula) >= 1e-6) {
        print("\nThe slope is 0 here, or almost 0. Then the relative error is 1 as soon as a measurement is not");
        print("exactly 0. So look at the numbers themselves: with both sides they are tiny, so they agree.");
    }
    if (c.name == "relu" && std::abs(x) < 0.1 && !wrong) {
        print("\nThis point is at the corner of ReLU, or close to it. If the step reaches over the corner, one side");
        print("measures the slope 1 and the other side the slope 0. A gradient check must stay away from corners.");
    } else if (wrong && !agree) {
        print("\nThe bug: {}.", bug.mistake);
        print("A smaller or a larger step does not repair it. That is how you know that the formula is wrong");
        print("and not the measurement.");
    } else if (wrong) {
        print("\nThe bug ({}) can't be seen at this point. Check more than one point.", bug.mistake);
    } else if (c.name == "relu") {
        print(
            "\nHere ReLU is a straight line, and a line is its own tangent. So the error does not depend on the step");
        print("at first. Only rounding makes the smallest steps worse.");
    } else if (!tiny) {
        print("\nFrom top to bottom the step gets smaller. At first every row has more right digits: usually 1 more");
        print("with one side, 2 more with both. Then rounding takes over, and the digits get lost again.");
    }
    return 0;
}
