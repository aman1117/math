/// A controller that sees old numbers. Change one option, guess what will happen, and run it again.
///
/// 1. An autoscaler wants --target servers and starts with --start. In every step it corrects the share --gain of the
/// gap
///    that it sees, and it sees the number from --delay steps ago.
/// 2. Two senders share a line and know nothing about each other. Each one adds --plus per step. When the line is too
///    full, each one keeps only the share --keep of its speed.
///
///     ./run signals/control_loop                        gain 1, delay 1: it never settles
///     ./run signals/control_loop --gain 0.5             half the correction
///     ./run signals/control_loop --gain 0.5 --delay 6   the same gain, but it looks six times as often
///     ./run signals/control_loop --wait                 cure: decide only when the last order is visible
///     ./run signals/control_loop --count-orders         cure: also count the servers that are still starting
///     ./run signals/control_loop --rates 95 5 --keep 0.7
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "signals/signals.hpp"

using namespace lab;
using namespace signals;

namespace {

/// A line of text from lo to hi with the target and the value on it.
std::string on_a_line(double value, double target, double lo, double hi) {
    const int width = 52;
    const auto at = [&](double v) {
        const double place = (v - lo) / (hi - lo) * width;
        return std::isfinite(place) ? static_cast<int>(std::lround(std::clamp(place, 0.0, static_cast<double>(width))))
                                    : 0;  // an exploding loop can leave the range of a double
    };
    std::string s;
    for (int i = 0; i <= width; ++i)
        s += i == at(value)    ? (std::abs(value - target) < 0.02 * std::abs(target) ? green("●") : red("●"))
             : i == at(target) ? "│"
                               : "·";
    return s;
}

/// 112.5, or 1.2e+15 when an exploding loop makes the numbers too long for the table.
std::string shown(double v, const std::string& sign = "") {
    return f(std::abs(v) < 1e6 ? "{:" + sign + ".1f}" : "{:" + sign + ".2g}", v);
}

/// `every`: the loop acts only once in so many steps, and it sees the result of its last action.
std::string verdict(double gain, int delay, int every) {
    const double calm = calm_limit(delay), settle = settle_limit(delay);
    if (gain <= calm) return green("calm: it comes closer in every step and never overshoots");
    if (std::abs(gain - settle) < 1e-9)
        return red(f("exactly at the limit: it swings for ever, once every {} steps", (4 * delay + 2) * every));
    if (gain < settle) return yellow("it overshoots, swings, and settles");
    return red("it explodes: every swing is larger than the one before");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "A feedback loop with a delay, and two senders that share a line.");
    const double gain = args.real("--gain", 1, "share of the gap that is corrected per step");
    const int delay =
        static_cast<int>(args.integer("--delay", 1, "how many steps old the numbers are that the controller sees"));
    const double start = args.real("--start", 50, "servers at the beginning");
    const double target = args.real("--target", 100, "servers that are needed");
    const int steps = static_cast<int>(args.integer("--steps", 20, "how many steps are shown"));
    const bool wait = args.flag("--wait", "after a decision, wait until its result can be seen");
    const bool count =
        args.flag("--count-orders", "compare the target with everything ordered so far, not with the old number");
    const std::vector<double> rates = args.reals("--rates", {80, 20}, "speeds of the senders at the beginning");
    const double capacity = args.real("--capacity", 100, "speed of the line");
    const double plus = args.real("--plus", 10, "what each sender adds per step");
    const double keep = args.real("--keep", 0.5, "share of its speed that a sender keeps when the line is too full");
    args.done();
    const bool speeds = rates.size() >= 2 && *std::min_element(rates.begin(), rates.end()) >= 0 && capacity > 0 &&
                        plus > 0 && keep > 0 && keep < 1;
    if (!(gain > 0) || delay < 0 || delay > 1000 || steps < 1 || !speeds) {
        print(
            "Please use --gain above 0, --delay from 0 to 1000, --steps 1 or more, at least two --rates (none below "
            "0), --capacity and --plus above 0, and --keep between 0 and 1.");
        return 1;
    }

    const int seen_delay = count ? 0 : delay, every = wait ? delay + 1 : 1;
    const List x = delayed_loop(start, target, gain, seen_delay, steps, every);
    int lines = 0;  // an exploding loop soon leaves every sensible range
    while (lines < steps &&
           std::abs(x[static_cast<std::size_t>(lines)] - target) < 1e9 * (1 + std::abs(target - start)))
        ++lines;
    const List visible(x.begin(), x.begin() + lines);
    print(
        "1. {:g} servers are needed, {:g} are there. The numbers are {} step{} old; the autoscaler corrects {:g}% of "
        "the gap.\n",
        target, start, delay, delay == 1 ? "" : "s", 100 * gain);
    print("{:>6s} {:>9s} {:>9s} {:>11s}", "step", "servers", count ? "ordered" : "it sees", "correction");
    double span = std::max(1e-6, 0.1 * std::abs(target));
    for (const double v : visible) span = std::max(span, 1.1 * std::abs(v - target));
    for (int t = 0; t < lines; ++t) {
        const auto now = static_cast<std::size_t>(t);
        const double seen = x[static_cast<std::size_t>(std::max(0, t - seen_delay))];
        print("{:>6d} {:>9s} {:>9s} {:>11s}   {}", t, shown(x[now]), shown(seen), shown(x[now + 1] - x[now], "+"),
              on_a_line(x[now], target, target - span, target + span));
    }
    if (lines < steps) print("   ... and so on. The numbers no longer make sense.");
    if (wait)
        print("\n   It acts once in {} steps, so it always sees the result of its last order.", every);
    else if (count)
        print("\n   It counts what it has already ordered, so there is no delay in its loop.");
    print("{}   Verdict: {}.", wait || count ? "" : "\n",
          start == target ? "it starts at the target, so there is nothing to correct"
                          : verdict(gain, wait || count ? 0 : delay, every));
    if (*std::min_element(visible.begin(), visible.end()) < 0)
        print(
            "   (The plain rule does not know that there can't be fewer than 0 servers. A real fleet would swing "
            "between 0 and its maximum.)");
    const std::string when =
        wait || count ? "Without this cure" : f("With numbers that are {} step{} old", delay, delay == 1 ? "" : "s");
    print("   {}, a gain up to {:.3g} never overshoots, and a gain below {:.3g} settles.", when, calm_limit(delay),
          settle_limit(delay));

    print("\n2. {} senders on a line of {:g}. Each one adds {:g} per step and keeps {:g}% when the line is too full.\n",
          rates.size(), capacity, plus, 100 * keep);
    const auto h = share_a_line(rates, capacity, plus, keep, 40);
    std::string head = f("{:>6s}", "step");
    for (std::size_t i = 0; i < rates.size(); ++i) head += f(" {:>9s}", f("sender {}", i + 1));
    print("{} {:>9s} {:>12s}", head, "total", "largest gap");
    bool cut = false;
    int cuts = 0;
    for (std::size_t t = 0; t < h.size(); ++t) {
        const double sum = total(h[t]);
        if (t == 0 || cut) {  // the start, and the state after every cut
            std::string line = f("{:>6d}", static_cast<int>(t));
            for (const double r : h[t]) line += f(" {:>9.2f}", r);
            print("{} {:>9.1f} {:>12.2f}   {}", line, sum, largest(h[t]) - *std::min_element(h[t].begin(), h[t].end()),
                  t == 0 ? "start" : "after a cut");
            cuts += cut;
        }
        cut = sum > capacity;
    }
    print("\n   Adding the same to everybody does not change the gap. Every cut multiplies it by {:g}.", keep);
    if (cuts)
        print("   So the speeds come closer and closer, although no sender knows the others or the line.");
    else
        print(
            "   But in these {} steps the line was never too full, so there was no cut. Try a smaller --capacity or a "
            "larger --plus.",
            h.size() - 1);
}
