/// You test a change that does nothing. You look at the result again and again, and you stop as soon as
/// it is "significant". How often do you announce a success that does not exist? And what do honest
/// rules cost when the effect is real?
///
///   one look          wait for the planned end, look once
///   peeking           the usual limit 1.96 at every look
///   Pocock            one stricter limit for all planned looks
///   O'Brien-Fleming   very strict at first, almost 1.96 at the end
///   betting           look whenever you like, even after the planned end
///
///     ./run inference/peeking
///     ./run inference/peeking --looks 5
///     ./run inference/peeking --effect 2        a weaker effect, in standard errors at the planned end
#include "common/args.hpp"
#include "inference/worlds.hpp"

using namespace lab;
using namespace inference;

namespace {

struct Plan {
    std::string name;
    Values limits;
};

struct Outcome {
    double stopped = 0;  ///< share of the tests that passed a limit
    double data = 0;     ///< data used on average, as a share of the planned amount
};
Outcome play(const Plan& plan, const std::vector<Values>& paths, int planned) {
    Outcome o;
    for (const Values& z : paths) {
        const int stop = first_stop(z, plan.limits), last = static_cast<int>(plan.limits.size());
        o.stopped += stop > 0;
        o.data += static_cast<double>(stop ? stop : last) / planned;
    }
    o.stopped /= static_cast<double>(paths.size());
    o.data /= static_cast<double>(paths.size());
    return o;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "What happens if you look at a test every day and stop when it looks good?");
    const i64 often = args.integer("--looks", 20, "how often you look");
    const double effect = args.real("--effect", 2.8, "the real effect, in standard errors at the planned end");
    const i64 repeats = args.integer("--tests", 20000, "how many tests are simulated");
    args.done();
    if (often < 1 || often > 200 || repeats < 1 || repeats > 100'000 || !std::isfinite(effect)) {
        eprint("--looks must lie between 1 and 200, --tests between 1 and 100,000, and --effect must be a number");
        return 2;
    }
    const int looks = static_cast<int>(often), tests = static_cast<int>(repeats);
    Generator rng(0);

    print("1. A change that does nothing, and the usual limit |z| > 1.96 at every look.\n");
    print("   {:>8s} {:>18s} {:>12s}", "looks", "false alarms", "simulated");
    for (const int k : {1, 2, 5, 10, 20, 100}) {
        int alarms = 0;
        for (int t = 0; t < tests; ++t) alarms += first_stop(watch(k, 0, rng), same_limit(k)) > 0;
        print("   {:>8d} {:>18.1%} {:>12.1%}", k, stopped_by(same_limit(k)).back(),
              static_cast<double>(alarms) / tests);
    }
    print("\n   The change never does anything. Only the number of looks is different.\n");

    print("2. {} planned looks. Every rule sees the same {:,} tests without an effect and the same {:,} tests", looks,
          tests, tests);
    print("   with an effect of {:g} standard errors at the planned end.\n", effect);
    std::vector<Values> nothing, real;  // twice as long as planned, for the rule that may go on
    for (int t = 0; t < tests; ++t) {
        nothing.push_back(watch(2 * looks, 0, rng));
        real.push_back(watch(2 * looks, effect * std::sqrt(2.0), rng));
    }

    Values once(static_cast<std::size_t>(looks), 1e9);  // no alarm is possible before the end
    once.back() = 1.959964;
    const std::vector<Plan> plans = {{"one look", once},
                                     {"peeking", same_limit(looks)},
                                     {"Pocock", pocock(looks)},
                                     {"O'Brien-Fleming", obrien_fleming(looks)},
                                     {"betting", betting_limits(looks)},
                                     {"betting, goes on", betting_limits(2 * looks, 2.8 * std::sqrt(2.0))}};
    print("   {:<18s} {:>18s} | {:>13s} | {:>13s} {:>18s}", "", "limit for |z|:", "nothing there:", "real effect:", "");
    print("   {:<18s} {:>18s} | {:>14s} | {:>13s} {:>18s}", "rule", "first look, last", "false alarms", "found",
          "data used");
    for (const Plan& p : plans) {
        const Outcome quiet = play(p, nothing, looks), found = play(p, real, looks);
        const std::string first = p.name == "one look" ? "-" : f("{:.2f}", p.limits.front());
        print("   {:<18s} {:>18s} | {:>14.1%} | {:>13.0%} {:>18.0%}", p.name,
              first + ", " + f("{:.2f}", p.limits.back()), quiet.stopped, found.stopped, found.data);
    }
    if (looks == 1) {
        print("\n   With one planned look there is nothing to correct. Try --looks 20.");
        return 0;
    }
    print(
        "\n   Peeking finds the most, because it says \"found\" too easily. Pocock and O'Brien-Fleming keep the 5% "
        "and");
    print("   need less data on average, but they find a real effect less often. The bet is safe however often you");
    print("   look. It pays with fewer results at the planned end, and it may simply go on (here to 200%).");
}
