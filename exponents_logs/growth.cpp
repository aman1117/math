/// Growth (or decay) by p percent in every step. Change the percentage and predict the result first.
///
/// 1. Adding against multiplying: how far apart are they, and when has the value doubled? The rule
///    of 70 and the exact formula ln 2 / ln(1 + r) are compared with counting.
/// 2. The same multiplication inside a system: every layer of a call stack repeats a failing call.
/// 3. Doubling used for patience: the waits of an exponential backoff with a cap.
///
///     ./run exponents_logs/growth                             4% per month
///     ./run exponents_logs/growth --percent -10 --steps 24    decay: 10% less in every step
///     ./run exponents_logs/growth --layers 6 --tries 4        a deeper stack, more tries
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

int main(int argc, char** argv) {
    Args args(argc, argv, "Growth and decay by p percent per step, retries through layers, and backoff.");
    const double percent = args.real("--percent", 4, "growth per step in percent, negative for decay");
    const int steps = static_cast<int>(args.integer("--steps", 36, "how many steps"));
    const int layers =
        static_cast<int>(args.integer("--layers", 5, "layers of services above a database that is down"));
    const int tries = static_cast<int>(args.integer("--tries", 3, "how often each layer tries a failing call"));
    const double base = args.real("--base", 1, "first wait of the backoff in seconds");
    const double cap = args.real("--cap", 60, "longest wait of the backoff in seconds");
    args.done();
    // Below 0.0001% the counting in part 1 would take too long.
    if (!(percent > -100 && percent <= 100) || std::abs(percent) < 0.0001 || steps < 1 || steps > 1000 || layers < 1 ||
        layers > 12 || tries < 1 || tries > 9 || !(base > 0 && base < 1e9) || !(cap > 0 && cap < 1e9)) {
        eprint(
            "allowed: --percent above -100, up to 100 and at least 0.0001 away from 0, --steps 1 to 1000, --layers 1 "
            "to 12, --tries 1 to 9, --base and --cap above 0 and below 1e9");
        return 2;
    }
    const double r = percent / 100, factor = 1 + r;
    if (steps * std::log10(factor) > 12) {
        eprint("{} steps of {:g}% multiply by a number with {:.0f} digits. Use fewer steps.", steps, percent,
               steps * std::log10(factor) + 1);
        return 2;
    }

    print("1. {:+g}% in every step, starting at 100.\n", percent);
    print("  {:>6s} {:>16s} {:>18s}", "step", "adding", "multiplying");
    const double most = std::max(100.0, 100 * std::pow(factor, steps));
    const int stride = std::max(1, steps / 12);
    for (int t = 0; t <= steps; t += stride) {
        const double added = std::max(0.0, 100 + t * percent), multiplied = 100 * std::pow(factor, t);
        print("  {:>6,} {:>16,.1f} {:>18,.1f}  {}", t, added, multiplied, bar(multiplied, most, 34));
    }

    const double goal = r > 0 ? 2 : 0.5;
    const std::string word = r > 0 ? "doubled" : "halved";
    int counted = 0;
    for (double v = 1; r > 0 ? v < goal : v > goal; v *= factor) ++counted;
    print("\n  When has it {}?", word);
    print("    {:<22s} {:>9,}   (the first step that is there)", "counting steps", counted);
    print("    {:<22s} {:>9.2f}   (how many times must I multiply by {:.7g}?)", f("ln {:g} / ln {:.7g}", goal, factor),
          std::log(goal) / std::log(factor), factor);
    print("    {:<22s} {:>9.2f}   ({})", f("rule of 70: 70 / {:g}", std::abs(percent)), 70 / std::abs(percent),
          std::abs(percent) <= 10 ? "good for small percentages" : "too rough for such a large percentage");
    print("  Every further {} takes just as long, wherever you start.\n", r > 0 ? "doubling" : "halving");

    print("2. {} layer{} of services, a database that is down, and {} {} in every layer.\n", layers,
          layers == 1 ? "" : "s", tries, tries == 1 ? "try" : "tries");
    double calls = 1;
    for (int layer = 1; layer <= layers; ++layer) {
        calls *= tries;
        print("  after layer {:>2d}: {:>15,.0f} calls  {}", layer, calls, bar(calls, std::pow(tries, layers), 34));
    }
    print("\n  {}^{} = {:,.0f} call{} for one click. If only the first layer tried again, it would be {}.\n", tries,
          layers, calls, calls == 1 ? "" : "s", tries);

    print("3. A patient client: the wait doubles, starting at {:g} s, but never above {:g} s.\n", base, cap);
    std::vector<std::string> waits;
    double total = 0;
    for (int n = 0; n < 10; ++n) {
        const double wait = std::min(cap, base * std::exp2(n));
        waits.push_back(f("{:g}", wait));
        total += wait;
    }
    print("  waits in seconds: {}", join(waits, ", "));
    print("  Ten retries cover {:,.4g} s, about {:.3g} minutes. Ten retries with the first wait cover {:g} s.", total,
          total / 60, 10 * std::min(base, cap));
}
