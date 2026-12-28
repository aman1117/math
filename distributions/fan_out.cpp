/// The slowest of many calls, and two ways around it. A call takes about 10 ms, but with a small
/// chance it hits a pause of one second.
///
/// 1. A page waits for ALL its calls. How many pages are slow?
/// 2. Hedging: send a second copy when the first one is late, and take the FASTEST answer.
/// 3. Quorum: wait for the k-th of 4 replicas only.
///
///     ./run distributions/fan_out
///     ./run distributions/fan_out --calls 1000 --slow 0.001
///     ./run distributions/fan_out --hedge-ms 11        too early: look at the extra requests
///     ./run distributions/fan_out --hedge-ms 1200      too late: it does not help
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "distributions/formulas.hpp"

using namespace lab;
using namespace distributions;

int main(int argc, char** argv) {
    Args args(argc, argv, "The slowest, the fastest and the k-th of many calls.");
    const int calls = static_cast<int>(args.integer("--calls", 100, "calls per page"));
    const double slow = args.real("--slow", 0.01, "chance that one call hits a pause of one second");
    const double hedge = args.real("--hedge-ms", 20, "send a second copy after this many milliseconds");
    const int pages = static_cast<int>(args.integer("--pages", 20000, "how many pages are simulated"));
    const i64 seed = args.integer("--seed", 1, "another seed gives other calls");
    args.done();
    if (calls < 1 || calls > 10000 || !(slow >= 0 && slow <= 1) || !(hedge >= 0) || pages < 100) {
        eprint("need --calls between 1 and 10,000, --slow between 0 and 1, --hedge-ms >= 0, --pages >= 100");
        return 2;
    }
    Generator rng(static_cast<u64>(seed));
    const auto call = [&] { return rng.lognormal(std::log(10.0), 0.2) + (rng.random() < slow ? 1000 : 0); };
    const auto is_slow = [](double ms) { return ms > 500; };
    const auto line = [&](const std::string& name, double formula, const std::vector<double>& t,
                          const std::string& extra) {
        const double seen =
            static_cast<double>(std::count_if(t.begin(), t.end(), is_slow)) / static_cast<double>(t.size());
        print("  {:<26s} {:>10.4g}% {:>10.4g}% {:>10.0f} ms {:>8.0f} ms {:>12s}", name, 100 * formula, 100 * seen,
              percentile(t, 50), percentile(t, 99), extra);
    };
    const auto title = [](const std::string& what, const std::string& last) {
        print("  {:<26s} {:>11s} {:>11s} {:>13s} {:>11s} {:>12s}\n  {:<26s} {:>11s} {:>11s}", what,
              "slow:", "slow:", "p50", "p99", last, "", "formula", "simulated");
    };

    print("One call: about 10 ms, but with chance {:g}% it takes a second longer.\n", 100 * slow);
    print("1. The page waits for ALL its calls. It is fast only if every call is fast: (1 − {:g})ⁿ.\n", slow);
    title("calls per page", "");
    std::vector<int> sizes = {1, 10, 50, 100, calls};
    std::sort(sizes.begin(), sizes.end());
    sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());
    for (const int n : sizes) {
        std::vector<double> t;
        for (int p = 0; p < pages; ++p) {
            double worst = 0;
            for (int i = 0; i < n; ++i) worst = std::max(worst, call());
            t.push_back(worst);
        }
        line(f("{}", n), 1 - std::pow(1 - slow, n), t, "");
    }
    print("\n  For a page p99 without a pause, each call must be fast in {:.4f}% of all cases (0.99^(1/{})).\n",
          100 * std::pow(0.99, 1.0 / calls), calls);

    print("2. The same {}, but a call that has no answer after {:g} ms is sent a second time.\n",
          calls == 1 ? "single call" : f("{} calls", calls), hedge);
    title("", "extra calls");
    for (const int kind : {0, 1, 2, 3}) {  // no hedge, hedge, one common cause, common cause with hedge
        const bool hedged = kind % 2 == 1, together = kind >= 2;
        std::vector<double> t;
        double extra = 0;
        for (int p = 0; p < pages; ++p) {
            const double pause =
                together && rng.random() < slow ? 1000 : 0;  // the whole network stops, every copy waits
            double worst = 0;
            for (int i = 0; i < calls; ++i) {
                double ms = together ? rng.lognormal(std::log(10.0), 0.2) + pause : call();
                if (hedged && ms > hedge) {
                    ++extra;
                    ms = std::min(ms, hedge + (together ? rng.lognormal(std::log(10.0), 0.2) + pause : call()));
                }
                worst = std::max(worst, ms);
            }
            t.push_back(worst);
        }
        const bool helps = hedged && !together && hedge < 500;  // later than that, the first copy is almost back anyway
        const double formula = together ? slow : 1 - std::pow(1 - (helps ? slow * slow : slow), calls);
        line(together ? (hedged ? "one common cause, hedged" : "one common cause")
             : hedged ? "hedged"
                      : "not hedged",
             formula, t, f("{:.1f}%", 100 * extra / pages / calls));
    }
    print("\n  A hedged call is slow only if BOTH copies are: {:g} × {:g}. That works if the copies are slow for", slow,
          slow);
    print("  different reasons. With one common cause fewer pages are slow, but a second copy waits too.");
    if (slow > 0.007 && slow < 0.013) {
        print("  (Where about 1% of the pages are slow, the p99 can fall on either side of the gap: another");
        print("  --seed may turn 1015 ms into 24 ms. The lesson \"Mixtures\" explains this.)");
    }
    print();

    print("3. A write waits for k of 4 replicas. It is slow only if more than 4 − k of them are slow.\n");
    title("k", "");
    for (int k = 1; k <= 4; ++k) {
        std::vector<double> t;
        for (int p = 0; p < 5 * pages; ++p) {
            double ms[4] = {call(), call(), call(), call()};
            std::sort(ms, ms + 4);
            t.push_back(ms[k - 1]);
        }
        line(f("{}{}", k, k == 2 ? "  (with the leader: 3 of 5)" : ""), 1 - at_least(4, k, 1 - slow), t, "");
    }
    print("\n  Waiting for a majority hides slow machines. Waiting for all shows every one of them.");
}
