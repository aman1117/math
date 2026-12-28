/// How much load do retries add? Every second new requests arrive. A call fails by chance, and its client
/// tries again one second later, until its tries are used up. Watch the load settle, and compare it with
/// the geometric sum.
///
///     ./run sequences_sums/retry_load                            20% fail, at most 4 tries
///     ./run sequences_sums/retry_load --fail 0.5 --tries 3       an incident
///     ./run sequences_sums/retry_load --fail 0.9 --tries 0       0 = the clients never give up
///     ./run sequences_sums/retry_load --fail 1 --tries 0         where does it stop?
#include "common/args.hpp"
#include "common/term.hpp"
#include "sequences_sums/sums.hpp"

using namespace lab;
using namespace sequences_sums;

int main(int argc, char** argv) {
    Args args(argc, argv, "The load of a service whose clients retry.");
    const double fail = args.real("--fail", 0.2, "share of the calls that fail (0 to 1)");
    const i64 most = args.integer("--tries", 4, "how often a client tries (at most 1000); 0 = it never gives up");
    const i64 fresh = args.integer("--new", 1000, "new requests per second (1 to 100,000)");
    const i64 watch = args.integer("--seconds", 12, "how long to watch (1 to 1000)");
    const i64 seed = args.integer("--seed", 1, "another seed, other failures");
    args.done();
    if (!(fail >= 0 && fail <= 1) || most < 0 || most > 1000 || fresh < 1 || fresh > 100000 || watch < 1 ||
        watch > 1000) {
        print(
            "--fail must be between 0 and 1, --tries between 0 and 1000, --new between 1 and 100,000, and --seconds "
            "between 1 and 1000");
        return 2;
    }
    const int tries = static_cast<int>(most), seconds = static_cast<int>(watch);
    Generator rng(static_cast<u64>(seed));

    // With at most `tries` tries the load settles at a finite sum, otherwise at the endless one.
    const double settles = tries > 0 ? geometric_sum(static_cast<double>(fresh), fail, tries)
                                     : endless_sum(static_cast<double>(fresh), fail);
    const double full = std::isfinite(settles) ? settles : static_cast<double>(fresh) * seconds;

    print("{:,} new request{} per second, {:g}% of the calls fail, {}.\n", fresh, fresh == 1 ? "" : "s", fail * 100,
          tries > 0 ? f("at most {} {} per request", tries, tries == 1 ? "try" : "tries")
                    : std::string("the clients never give up"));
    print("{:>8} {:>8} {:>12} {:>10} {:>10}", "second", "new", "sent again", "all calls", "formula");
    std::vector<i64> waiting;  // waiting[k]: requests that have failed k + 1 times and try again now
    double failed = 0;
    for (int t = 1; t <= seconds; ++t) {
        std::vector<i64> calls = {fresh};
        calls.insert(calls.end(), waiting.begin(), waiting.end());
        i64 all = 0;
        waiting.clear();
        for (std::size_t k = 0; k < calls.size(); ++k) {
            all += calls[k];
            const i64 bad = rng.binomial(calls[k], fail);
            if (tries == 0 || static_cast<int>(k) + 1 < tries)
                waiting.push_back(bad);
            else
                failed += static_cast<double>(bad);
        }
        const int terms = tries > 0 ? std::min(t, tries) : t;
        print("{:>8} {:>8,} {:>12,} {:>10,} {:>10,.0f}  {}", t, fresh, all - fresh, all,
              geometric_sum(static_cast<double>(fresh), fail, terms), bar(static_cast<double>(all), full, 30));
    }
    if (std::isfinite(settles))
        print("\nIt settles at {} calls per second on average: {:.3f} times the load without failures.",
              fresh < 100 ? f("{:.4g}", settles) : f("{:,.0f}", settles), settles / static_cast<double>(fresh));
    else
        print("\nIt does not settle. Every second adds {:,} calls to the ones before, and none of them ever succeeds.",
              fresh);
    if (tries > 0)
        print("After {} a client gives up: that happened to {:,.0f} request{} in {} second{}.",
              tries == 1 ? std::string("one try") : f("{} tries", tries), failed, failed == 1 ? "" : "s", seconds,
              seconds == 1 ? "" : "s");

    print("\nCalls per request, for other failure rates and other limits:\n");
    print("{:>8} |{:>9} {:>9} {:>9} {:>9} | {}", "fail", "2 tries", "3 tries", "5 tries", "endless",
          "still fail after 3 tries");
    for (const double p : {0.01, 0.1, 0.2, 0.5, 0.9, 0.99, 1.0}) {
        const double end = endless_sum(1, p);
        print("{:>7.0f}% |{:>9.2f} {:>9.2f} {:>9.2f} {:>9} | {:.4f}%", p * 100, geometric_sum(1, p, 2),
              geometric_sum(1, p, 3), geometric_sum(1, p, 5),
              std::isfinite(end) ? f("{:.2f}", end) : std::string("no limit"), p * p * p * 100);
    }
    print("\nAt 1% the retries are almost free and very useful. At 90% three tries send 2.7 times as many calls,");
    print("and still 73% of the requests fail.");
}
