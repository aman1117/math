/// Gradient descent with a step size that you choose. Predict what happens before you press Enter.
///
/// 1. One weight, the loss ½ a w². Watch w walk, jump over the minimum, or run away.
/// 2. The same start with many learning rates: how many steps does each one need?
/// 3. Two weights, one steep and one flat. The steep one sets the limit, the flat one sets the speed.
///
///     ./run optimization/step_size
///     ./run optimization/step_size --lr 0.75
///     ./run optimization/step_size --lr 1.25
///     ./run optimization/step_size --curvature 10 --lr 0.205      (the exploding run of the mlp module)
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

const double TINY = 1e-12;  // rounding errors must not turn a factor of 1 into 0.9999999999999999

/// Steps until |factor|^t is at most `goal`, or -1 if that never happens.
int steps_until(double factor, double goal = 0.01) {
    const double f = std::abs(factor);
    if (f > 1 - TINY) return -1;
    return f < TINY ? 1 : static_cast<int>(std::ceil(std::log(goal) / std::log(f) - TINY));
}
std::string steps_text(int steps) { return steps < 0 ? "never" : f("{:,}", steps); }

std::string verdict(double factor) {
    if (std::abs(factor) > 1 + TINY) return red("explodes");
    if (std::abs(factor) > 1 - TINY) return red("never arrives");
    if (std::abs(factor) < TINY) return green("arrives in one step");
    return factor < 0 ? yellow("jumps over the minimum, but arrives") : green("arrives from one side");
}

/// The weight on a line from -edge to edge, with | at the minimum.
std::string on_a_line(double w, double edge) {
    const int half = 28, at = static_cast<int>(std::lround(std::clamp(w / edge, -1.0, 1.0) * half)) + half;
    std::string line;
    for (int c = 0; c <= 2 * half; ++c)
        line += c == at ? (std::abs(w) > edge ? red("×") : green("●")) : c == half ? "|" : "·";
    return line;
}

void one_weight(double a, double lr, double start, int steps) {
    const double factor = 1 - lr * a;
    print("1. One weight. The loss is ½ · {:g} · w², so its slope is {:g} · w.\n", a, a);
    print("   One step:  w ← w − {:g} · {:g} · w = ({:g}) · w", lr, a, factor);
    print("   Predict: what do you get if you multiply {:g} by {:g} again and again?", start, factor);
    pause("\n   [Enter] show the steps ");
    print("\n   {:>4s} {:>11s} {:>11s} {:>11s}", "step", "w", "slope", "loss");
    double w = start;
    for (int t = 0; t <= steps; ++t) {
        print("   {:>4d} {:>11.4g} {:>11.4g} {:>11.4g}  {}", t, w, a * w, 0.5 * a * w * w,
              on_a_line(w, 1.6 * std::abs(start)));
        w -= lr * a * w;
    }
    print("\n   The factor is {:g}: {}.", factor, verdict(factor));
    print("   The limit for this loss is 2 / {:g} = {}. The fastest is 1 / {:g} = {}.\n", a, bold(f("{:.4g}", 2 / a)),
          a, bold(f("{:.4g}", 1 / a)));
}

void many_rates(double a) {
    print("2. The same loss with other learning rates. How many steps until w is 100 times smaller?\n");
    print("   {:>14s} {:>10s} {:>8s}", "learning rate", "factor", "steps");
    for (const double part : {0.02, 0.1, 0.5, 1.0, 1.5, 1.9, 2.0, 2.1}) {
        const double factor = 1 - part;
        print("   {:>14.4g} {:>10.3g} {:>8s}   {}", part / a, factor, steps_text(steps_until(factor)), verdict(factor));
    }
    print();
}

void two_weights(double ratio) {
    print("3. Two weights with the loss ½ (w1² + {:g} · w2²). Each has its own factor.\n", ratio);
    print("   {:>14s} {:>12s} {:>12s} {:>22s}", "learning rate", "factor of w1", "factor of w2", "steps for both");
    const double best = 2 / (1 + ratio);
    for (const double lr : {0.1 * best, 0.5 * best, best, (best + 2 / ratio) / 2, 2 / ratio, 1.05 * 2 / ratio}) {
        const double f1 = 1 - lr, f2 = 1 - lr * ratio;
        const int slower = steps_until(f1) < 0 || steps_until(f2) < 0 ? -1 : std::max(steps_until(f1), steps_until(f2));
        print("   {:>14.4g} {:>12.3f} {:>12.3f} {:>22s}{}", lr, f1, f2, steps_text(slower),
              lr == best ? green("   the best that one rate can do") : "");
    }
    if (ratio < 1.5) {
        print("\n   Both weights are about equally steep, so one learning rate suits both. Try a larger --ratio.");
        return;
    }
    print("\n   w2 is steep: above 2 / {:g} = {:.4g} it explodes. w1 is flat: with such small rates it creeps.", ratio,
          2 / ratio);
    print("   No single learning rate suits both. That is why momentum and Adam exist.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Gradient descent on a parabola: walk, jump or explode.");
    const double a = args.real("--curvature", 2, "how fast the slope changes: the loss is ½ · curvature · w²");
    const double lr = args.real("--lr", 0.25, "the learning rate η");
    const double start = args.real("--start", 4, "the first value of w");
    const int steps = static_cast<int>(args.integer("--steps", 8, "how many steps are shown"));
    const double ratio = args.real("--ratio", 10, "part 3: how many times steeper w2 is than w1");
    args.done();
    if (!(a > 0) || !(lr > 0) || !(std::abs(start) > 0 && std::abs(start) <= 1e6) || !(ratio >= 1) || steps < 0 ||
        steps > 100) {
        eprint(
            "curvature and learning rate must be positive, start must not be 0 (and at most a million), the ratio at "
            "least 1, and steps from 0 to 100");
        return 2;
    }
    one_weight(a, lr, start, steps);
    many_rates(a);
    two_weights(ratio);
}
