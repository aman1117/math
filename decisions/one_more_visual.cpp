/// How many machines should wait for work that may not come? Decide it one machine at a time.
///
///   step 1  ten days, and how many machines each one needed
///   step 2  prepare for the average day: what does that cost?
///   step 3  one more machine: is it worth it? And the next one?
///   step 4  the total cost for every number of machines
///   step 5  the shortcut: one division instead of all these tables
///   step 6  the same division blocks a payment and reserves a server
///   step 7  what would change the decision?
///
///     ./run decisions/one_more_visual                    (press Enter to go to the next step)
///     ./run decisions/one_more_visual --missing 2        a waiting job costs less
///     ./run decisions/one_more_visual --need 0 0 1 1 2 9 --missing 3
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/stats.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "decisions/rules.hpp"

using namespace lab;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

std::string plural(double n, const std::string& one, const std::string& many) {
    return f("{:g} {}", n, n == 1 ? one : many);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Too much or too little: how many machines should be ready every morning?");
    const std::vector<i64> days =
        args.integers("--need", {4, 3, 5, 10, 2, 5, 8, 3, 6, 4}, "how many machines each day needed");
    const double few = args.real("--missing", 7, "what one missing machine costs per day, in dollars");
    const double many = args.real("--idle", 1, "what one idle machine costs per day, in dollars");
    args.done();
    if (days.empty() || days.size() > 40 || few <= 0 || many <= 0 || *std::min_element(days.begin(), days.end()) < 0 ||
        *std::max_element(days.begin(), days.end()) > 30) {
        eprint("need 1 to 40 days with 0 to 30 machines each, and two costs above 0");
        return 2;
    }
    std::vector<int> need;
    for (const i64 d : days) need.push_back(static_cast<int>(d));
    const int most = *std::max_element(need.begin(), need.end()), n = static_cast<int>(need.size());
    const double mean = average(need), ratio = few / (few + many);
    const int best = decisions::best_stock(need, few, many), usual = static_cast<int>(std::lround(mean));

    print("STEP 1: every morning you start machines for the test jobs of the day.\n");
    for (int i = 0; i < n; ++i)
        print("  day {:>2d}   {:>2d} needed  {}", i + 1, need[static_cast<std::size_t>(i)],
              blue(repeat("■ ", need[static_cast<std::size_t>(i)])));
    print("\n  On average: {:g}. An idle machine costs {} a day. A missing one costs {},", mean,
          plural(many, "dollar", "dollars"), plural(few, "dollar", "dollars"));
    print("  because a developer waits. Before you go on: how many would you start every morning?");
    next_step();

    print("STEP 2: prepare for the average day, with {}.\n", plural(usual, "machine", "machines"));
    double idle = 0, missing = 0;
    for (const int d : need) {
        const int over = std::max(0, usual - d), under = std::max(0, d - usual);
        idle += over;
        missing += under;
        print("  {:>2d} needed   {}{}{}", d, blue(repeat("■ ", std::min(d, usual))), yellow(repeat("□ ", over)),
              red(repeat("✗ ", under)));
    }
    print("\n  {} = idle: {:g} in total, costs {:g}.   {} = missing: {:g} in total, costs {:g}.", yellow("□"), idle,
          idle * many, red("✗"), missing, missing * few);
    print("  Together {} for {}.", bold(f("{:g}", decisions::stock_cost(need, usual, few, many))),
          plural(n, "day", "days"));
    next_step();

    print("STEP 3: look at ONE more machine, and ask only this: is it worth it?\n");
    print("  {:>12s} {:>15s} {:>8s} {:>15s} {:>8s} {:>9s}", "machine", "needed on", "saves", "idle on", "costs",
          "result");
    for (int k = 1; k <= most + 1; ++k) {
        const int d = decisions::days_needed(need, k);
        const double gain = d * few - (n - d) * many;
        print("  {:>12s} {:>15s} {:>8g} {:>15s} {:>8g} {:>9s}  {}", f("number {}", k), plural(d, "day", "days"),
              d * few, plural(n - d, "day", "days"), (n - d) * many, f("{:+g}", gain),
              gain > 1e-9    ? green("yes")
              : gain < -1e-9 ? red("no")
                             : yellow("equal"));
    }
    print("\n  A higher number is never needed on more days than a lower one. So once the answer is");
    print("  \"no\", it stays \"no\", and you can stop there: {}.", bold(plural(best, "machine", "machines")));
    next_step();

    print("STEP 4: check it. The total cost of {} for every number of machines:\n", plural(n, "day", "days"));
    const double lowest = decisions::stock_cost(need, best, few, many);
    double worst = 0;
    for (int q = 0; q <= most + 1; ++q) worst = std::max(worst, decisions::stock_cost(need, q, few, many));
    for (int q = 0; q <= most + 1; ++q) {
        const double cost = decisions::stock_cost(need, q, few, many);
        const std::string line = f("{:>4d}  {:>6g}  ", q, cost) + bar(cost, worst, 46);
        std::string note = q == best ? bold("  ← the lowest") : cost < lowest + 1e-9 ? "  ← just as low" : "";
        if (q == usual && q != best) note += "  ← the average day";
        print("  {}{}", q == best ? green(line) : line, note);
    }
    next_step();

    print("STEP 5: the shortcut. One more machine is worth it as long as\n");
    print("      (days that need it) × {:g}  >  (days that don't) × {:g}\n", few, many);
    print("  Solve this for the share of the days that you can serve already:");
    print("      stop when it reaches  {:g} / ({:g} + {:g}) = {}   (the critical ratio)\n", few, few, many,
          bold(f("{:.4g}", ratio)));
    for (int q = std::max(0, best - 3); q <= best + 1; ++q) {
        const double enough = 1 - static_cast<double>(decisions::days_needed(need, q + 1)) / n;
        print("  {:>2d} {:<22s} {:>4.0f}% of the days   {}", q,
              q == 1 ? "machine is enough on" : "machines are enough on", 100 * enough,
              q == best        ? green("← the first one that reaches it")
              : enough < ratio ? "too few"
                               : "more than you need");
    }
    print("\n  The average does not appear in this rule. Only the two costs and the days do.");
    next_step();

    print("STEP 6: the same division, twice more. Do it if the chance that it is right is above\n");
    print("      cost of doing it wrongly / (this cost + cost of not doing it)\n");
    print("  {:46s} {:>14s} {:>14s}", "", "wrongly done", "not done");
    const auto row = [](const std::string& what, double wrong, double missed, const std::string& unit) {
        print("  {:46s} {:>14s} {:>14s}   → above {:.3g}%", what, plural(wrong, unit, unit + "s"),
              plural(missed, unit, unit + "s"), 100 * decisions::threshold(wrong, missed));
    };
    row("start one more machine", many, few, "dollar");
    row("block a payment that looks like fraud", 18, 57, "dollar");
    row("reserve a server: 4 cents, or 10 by the hour", 4, 6, "cent");
    next_step();

    print("STEP 7: what would change the decision? Change the cost of a missing machine.\n");
    const auto same = [](double a, double b) { return std::abs(a - b) <= 1e-9 * b; };
    std::vector<double> costs = {0.25 * many, many, 2 * many, 4 * many, 30 * many, 1000 * many, few};
    std::sort(costs.begin(), costs.end());
    costs.erase(std::unique(costs.begin(), costs.end(), same), costs.end());
    for (const double c : costs) {
        const int q = decisions::best_stock(need, c, many);
        print("  missing {:>6g}, idle {:g}: ratio {:.3f}  → {:>2d} {:<8s}  {}{}", c, many, c / (c + many), q,
              q == 1 ? "machine" : "machines", blue(repeat("■ ", q)), same(c, few) ? bold("  ← your case") : "");
    }
    print("\n  If both mistakes cost the same, the answer is the middle day (the median). The more a");
    print("  missing machine hurts, the more machines wait. In practice the costs are only guesses, so");
    print("  look how far a guess can be wrong before the answer changes.");
    print("\nNow read \"Too much or too little\" in decisions/README.md again and explain it to someone.");
}
