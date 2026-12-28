/// Two correct programs, two different answers. The same network is trained on the same text twice; in
/// run B one weight starts 0.00000000000000022 larger. Follow the difference step by step.
///
/// It also shows the two controls that tell "chaos" from "bug":
///   - run A again: every number must come out the same, to the last bit
///   - the averages: both runs must learn equally well (compared with runs from other random weights)
/// and a problem with one valley, a line through 20 points, where the same change dies out.
///
///     ./run numerics/butterfly
///     ./run numerics/butterfly --nudge 1e-9      a change some million times larger: how many steps earlier?
///     ./run numerics/butterfly --nudge 0         no change: the difference must be exactly 0
///     ./run numerics/butterfly --hidden 8        a smaller network: does the difference grow here too?
#include <cmath>

#include "common/args.hpp"
#include "common/stats.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "numerics/tiny_rnn.hpp"

using namespace numerics;

namespace {

/// The average loss per character over the last quarter of a run: how well did it learn?
double learned(const std::vector<double>& losses) {
    const std::vector<double> end(losses.begin() + static_cast<std::ptrdiff_t>(losses.size() * 3 / 4), losses.end());
    return average(end) / 25;
}

struct Run {
    TinyRnn net;
    std::vector<double> losses;
};
Run train(int hidden, u64 seed, int steps) {
    Run r{TinyRnn(NIGHT_SHIFT, hidden, seed), {}};
    for (int s = 0; s < steps; ++s) r.losses.push_back(r.net.step());
    return r;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Train a small recurrent network twice, with one weight changed in the 16th digit.");
    const i64 asked_steps = args.integer("--steps", 2000, "training steps of each run"),
              asked_hidden = args.integer("--hidden", 32, "memory cells of the network");
    const double nudge =
        args.real("--nudge", 2.220446049250313e-16, "added to one weight of run B before the first step");
    const u64 seed = static_cast<u64>(args.integer("--seed", 0, "another seed gives other starting weights"));
    args.done();
    if (asked_steps < 1 || asked_steps > 20000 || asked_hidden < 1 || asked_hidden > 128 || std::abs(nudge) > 1) {
        eprint("--steps must be from 1 to 20000, --hidden from 1 to 128, and --nudge from -1 to 1");
        return 2;
    }
    const int steps = static_cast<int>(asked_steps), hidden = static_cast<int>(asked_hidden);

    TinyRnn a(NIGHT_SHIFT, hidden, seed), b(NIGHT_SHIFT, hidden, seed);
    b.w[static_cast<std::size_t>(hidden * a.V)] += nudge;  // the first weight of the memory matrix
    print("{:,} weights, all equal in both runs, except one: in run B it is {:.2g} larger.\n", a.w.size(), nudge);
    print("  {:>6s} {:>10s} {:>10s} {:>14s} {:>20s}", "step", "loss A", "loss B", "difference", "largest difference");
    print("  {:>6s} {:>10s} {:>10s} {:>14s} {:>20s}", "", "", "", "of the losses", "of two weights");
    std::vector<double> loss_a, loss_b, apart;
    i64 next = 1;  // print steps 1, 10, 100, ... and every tenth of the run
    for (int s = 0; s < steps; ++s) {
        loss_a.push_back(a.step());
        loss_b.push_back(b.step());
        apart.push_back(TinyRnn::distance(a, b));
        if (s == 0 || s + 1 == next || (s + 1) % std::max(1, steps / 10) == 0) {
            const double d = std::abs(loss_a.back() - loss_b.back());
            const std::string shown = f("{:.4f}", loss_b.back());
            print("  {:>6d} {:>10.4f} {} {:>14.1e} {:>20.1e}", s + 1, loss_a.back(),
                  shown == f("{:.4f}", loss_a.back()) ? rjust(shown, 10) : red(rjust(shown, 10)), d, apart.back());
        }
        if (s + 1 == next) next *= 10;
    }

    print("\nHow fast does it grow? The first step at which two weights differ by more than");
    for (const double limit : {1e-14, 1e-11, 1e-8, 1e-5, 1e-2}) {
        const auto it = std::find_if(apart.begin(), apart.end(), [&](double x) { return x > limit; });
        print("  {:>7.0e}   {}", limit, it == apart.end() ? "never" : f("step {:,}", it - apart.begin() + 1));
    }
    print("  At the end the largest difference is {:.2g}.\n", apart.back());

    print("Control 1: run A once more, with the same start.");
    const std::vector<double> again = train(hidden, seed, steps).losses;
    double largest = 0;
    for (std::size_t s = 0; s < again.size(); ++s) largest = std::max(largest, std::abs(again[s] - loss_a[s]));
    print("  largest difference of all {:,} losses: {}   {}\n", steps, largest,
          largest == 0 ? green("equal to the last bit") : red("NOT equal: this program has a bug"));

    print("Control 2: has run B learned less? Average loss per character over the last quarter:");
    std::vector<double> others;
    double nearest = 1e300;
    for (u64 k = 1; k <= 6; ++k) {
        const Run r = train(hidden, seed + k, steps);
        others.push_back(learned(r.losses));
        nearest = std::min(nearest, TinyRnn::distance(a, r.net));
    }
    const auto [lo, hi] = std::minmax_element(others.begin(), others.end());
    print("  run A {:.3f}   run B {:.3f}   six runs from other random weights: {:.3f} to {:.3f}", learned(loss_a),
          learned(loss_b), *lo, *hi);
    print(
        "  The largest difference between two weights: {:.2g} between A and B, {:.2g} or more between A and the "
        "others.\n",
        apart.back(), nearest);

    print("A problem with one valley: fit a line to 20 points by gradient descent, the same change to its slope.");
    LineFit p(0), q(0);
    q.slope += nudge;
    print("  {:>6s} {:>22s} {:>14s}", "step", "slope", "difference");
    for (int s = 1; s <= 200; ++s) {
        p.step();
        q.step();
        if (s == 1 || s == 10 || s == 50 || s == 200)
            print("  {:>6d} {:>22.17g} {:>14.1e}", s, p.slope, std::abs(p.slope - q.slope));
    }
    print("\n  Every step pulls both lines towards the same best line, so the difference shrinks. Training a network");
    print("  often has no such pull. Then the difference grows, and later steps can't be compared number by number.");
}
