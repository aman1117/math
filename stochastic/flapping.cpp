/// An alert watches the length of a queue. It goes on when the queue is `--distance` above a line, and off
/// when the queue is back at the line. How many alerts does a night bring, and how many of them does a
/// larger distance save?
///
/// The queue goes up by one with each arrival and down by one with each departure. At 100% load both are
/// equally likely: a fair random walk. Below 100% it is pulled down, and two limits help even more.
///
///     ./run stochastic/flapping
///     ./run stochastic/flapping --distance 5
///     ./run stochastic/flapping --load 0.9 --line 20       a queue that is usually short
///     ./run stochastic/flapping --seed 7                   another night
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "stochastic/processes.hpp"

using namespace stochastic;

namespace {

std::string times(i64 n) { return f("{:,} time{}", n, n == 1 ? "" : "s"); }

/// The night in `columns` pieces: a sparkline of the average length, and one row that shows where the alert is on.
void draw(const std::vector<int>& path, Alert one, Alert two, std::size_t columns) {
    std::vector<double> length;
    std::string on_one, on_two;
    for (std::size_t c = 0; c < columns; ++c) {
        const std::size_t from = c * path.size() / columns, to = (c + 1) * path.size() / columns, piece = to - from;
        double sum = 0;
        i64 with_one = 0, with_two = 0;
        for (std::size_t i = from; i < to; ++i) {
            one.see(path[i]);
            two.see(path[i]);
            sum += path[i];
            with_one += one.on;
            with_two += two.on;
        }
        length.push_back(sum / static_cast<double>(piece));
        const auto mark = [&](i64 steps) { return steps == 0 ? "·" : 2 * steps < static_cast<i64>(piece) ? "▄" : "█"; };
        on_one += mark(with_one);
        on_two += mark(with_two);
    }
    print("  queue length  {}", blue(sparkline(length)));
    print("  one limit     {}  on {}", red(on_one), times(one.fired));
    print("  two limits    {}  on {}", yellow(on_two), times(two.fired));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Count the alerts of a night with one limit and with two.");
    const int distance = static_cast<int>(args.integer("--distance", 10, "how far above the line the alert goes on"));
    const double load = args.real("--load", 1.0, "load of the server: 1 = up and down are equally likely");
    const int line = static_cast<int>(args.integer("--line", 100, "the length at which the alert goes off"));
    const int steps = static_cast<int>(args.integer("--steps", 6000, "arrivals and departures in one night"));
    const i64 seed = args.integer("--seed", 11898, "another seed gives another night");
    args.done();
    if (distance < 1 || distance > 1000000 || line < 1 || line > 1000000 || load <= 0 || load > 1.5 || steps < 100 ||
        steps > 10000000) {
        eprint(
            "need --distance and --line between 1 and 1,000,000, --load above 0 and up to 1.5, and --steps between 100 "
            "and 10,000,000");
        return 2;
    }
    const int full = std::max(2 * std::max(line, distance), line + 20);  // the queue has room for this many
    const double up = load / (1 + load);

    Random rng(seed);
    QueueWalk queue{load, full, line};
    std::vector<int> night;
    for (int i = 0; i < steps; ++i) night.push_back(queue.step(rng));
    print("One night with {:,} arrivals and departures at {:g}% load. The line is at {} request{}.\n", steps,
          100 * load, line, line == 1 ? "" : "s");
    draw(night, {line + 1, line}, {line + distance, line}, 84);
    print("\n  One limit: on at {}, off at {}. Two limits: on at {}, off at {}.", line + 1, line, line + distance,
          line);

    print("\nMany nights ({:,} steps each, on average):\n", steps);
    print("  {:>9s} {:>9s} {:>9s} {:>14s} {:>26s}", "distance", "on at", "alerts", "share left",
          "chance to get from +1 to w");
    std::vector<int> distances = {1, 2, 3, 5, 10, 20, distance};
    std::sort(distances.begin(), distances.end());
    distances.erase(std::unique(distances.begin(), distances.end()), distances.end());
    const i64 total_steps = 40000000;
    std::vector<Alert> alerts;
    for (const int w : distances) alerts.push_back({line + w, line});
    QueueWalk long_run{load, full, line};
    for (i64 i = 0; i < total_steps; ++i) {
        const int length = long_run.step(rng);
        for (Alert& a : alerts) a.see(length);
    }
    const double nights = static_cast<double>(total_steps) / steps;
    for (std::size_t k = 0; k < distances.size(); ++k) {
        const double left =
            alerts[0].fired ? static_cast<double>(alerts[k].fired) / static_cast<double>(alerts[0].fired) : 0;
        print("  {:>9d} {:>9d} {:>9.3g} {:>14.1%} {:>26.1%}  {}", distances[k], line + distances[k],
              static_cast<double>(alerts[k].fired) / nights, left, reaches_top(1, distances[k], up),
              red(bar(left, 1, 24)));
    }
    if (alerts[0].fired < 1000)
        print(
            "\nThe line was crossed only {} in all these nights. That is too few to compare the two columns: move "
            "--load closer to 1 or make --line smaller.",
            times(alerts[0].fired));
    if (load == 1)
        print("\nAt 100% load the walk is fair, and the chance is 1/w. The price: the alert comes w − 1 steps higher.");
    else
        print("\nWith a drift the chance is (r − 1) / (r^w − 1) with r = down / up = {:.3g}.", (1 - up) / up);
}
