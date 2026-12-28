/// One test has 5% false alarms. A scorecard with 20 metrics is 20 tests. Which rule tells you which
/// "significant" metrics to believe?
///
///   none                 every p-value below 5% wins
///   Bonferroni           p below 5% / (number of metrics)
///   Holm                 the same promise, a little less strict
///   Benjamini-Hochberg   allows false wins, but only as a small share of all wins
///
///     ./run inference/many_metrics
///     ./run inference/many_metrics --moved 0              nothing works: every win is false
///     ./run inference/many_metrics --metrics 100 --moved 20 --shift 2.5
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "inference/worlds.hpp"

using namespace lab;
using namespace inference;

int main(int argc, char** argv) {
    Args args(argc, argv, "Which of many significant results can you believe?");
    Scorecard world;
    const i64 metrics = args.integer("--metrics", world.metrics, "tests on one scorecard");
    const i64 moved = args.integer("--moved", world.moved, "how many of them have a real effect");
    world.shift = args.real("--shift", world.shift, "size of the real effects in standard errors");
    const i64 many = args.integer("--cards", 20000, "how many scorecards are simulated");
    const i64 seed = args.integer("--seed", 193, "another seed gives another example");
    args.done();
    if (metrics < 1 || moved < 0 || moved > metrics || many < 1 || !std::isfinite(world.shift)) {
        eprint(
            "--metrics and --cards must be above 0, --moved must lie between 0 and --metrics, and --shift must be a "
            "number");
        return 2;
    }
    if (static_cast<double>(metrics) * static_cast<double>(many) > 5e7) {
        eprint("that would take very long: --metrics times --cards must stay below 50 million");
        return 2;
    }
    world.metrics = static_cast<int>(metrics);
    world.moved = static_cast<int>(moved);
    const int cards = static_cast<int>(many);
    const std::vector<std::pair<std::string, Rule>> rules = {{"none", Rule::none},
                                                             {"Bonferroni", Rule::bonferroni},
                                                             {"Holm", Rule::holm},
                                                             {"Benjamini-Hochberg", Rule::benjamini_hochberg}};

    Generator rng(static_cast<u64>(seed));
    const Values p = world.draw(rng);
    const double m = world.metrics;
    std::vector<std::size_t> order(p.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return p[a] < p[b]; });
    print("1. One scorecard with {} metrics, sorted by p-value ({} of them really changed).\n", world.metrics,
          world.moved);
    print("   {:>5s} {:>9s} {:>9s} | {:>22s} {:>22s} {:>22s}", "place", "p", "truth", "Bonferroni", "Holm",
          "Benjamini-Hochberg");
    const std::size_t shown = std::min<std::size_t>(p.size(), 10);
    const int digits = std::max(
        4, static_cast<int>(std::ceil(std::log10(m / 0.05))) + 1);  // the limits of 1,000 metrics start at 0.000050
    for (std::size_t i = 0; i < shown; ++i) {
        const double k = static_cast<double>(i + 1);
        const auto cell = [&](Rule rule, double limit) {
            const bool win = accepted(p, rule)[order[i]];
            const std::string text = rjust(f("limit {:.{}f} {}", limit, digits, win ? "win" : " - "), 23);
            return win ? green(text) : dim(text);
        };
        const bool real = order[i] < static_cast<std::size_t>(world.moved);
        print("   {:>5d} {:>9.{}f} {} |{}{}{}", i + 1, p[order[i]], digits,
              real ? green("  changed") : red("  no change"), cell(Rule::bonferroni, 0.05 / m),
              cell(Rule::holm, 0.05 / (m - k + 1)), cell(Rule::benjamini_hochberg, 0.05 * k / m));
    }
    if (p.size() > shown) print("   ... and {} more with larger p-values", p.size() - shown);

    print("\n2. {:,} such scorecards.\n", cards);
    print("   {:<20s} {:>22s} {:>24s} {:>20s}", "rule", "any false win", "false among the wins", "real effects found");
    for (const auto& [name, rule] : rules) {
        Generator same(1);  // every rule judges the same scorecards
        const Quality q = judge(world, rule, cards, same);
        print("   {:<20s} {:>22.1%} {:>24.1%} {:>20s}", name, q.any_false, q.false_share,
              world.moved ? f("{:.0%}", q.found) : "-");
    }
    const double quiet = m - world.moved;
    print("\n   Without a rule, {:g} metrics that did not change give a false win with probability", quiet);
    print("   1 - 0.95^{:g} = {:.0%}, and {:.1f} false wins per scorecard on average.", quiet,
          1 - std::pow(0.95, quiet), 0.05 * quiet);
}
