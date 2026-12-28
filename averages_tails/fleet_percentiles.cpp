/// Which latency do the slowest 1% of all users see? Every server knows its own p99. This program shows
/// what happens when those numbers are averaged or added, and what to do instead.
///
/// 1. Ten servers, one of them slow. Change how much traffic the slow one gets.
/// 2. Several services one after the other. Change how often a service stalls.
///
///     ./run averages_tails/fleet_percentiles
///     ./run averages_tails/fleet_percentiles --percentile 50 --servers 3
///     ./run averages_tails/fleet_percentiles --stall 1.2 --steps 4
#include <cmath>

#include "averages_tails/tails.hpp"
#include "common/args.hpp"
#include "common/random.hpp"

using namespace averages_tails;

namespace {

/// Counts per bucket. The buckets are the same on every server, each 10% wider than the one before, so two
/// histograms can be added, and a percentile read from the sum is off by at most about 5%.
class Buckets {
  public:
    void add(double ms) { ++count_[static_cast<std::size_t>(bucket(ms))]; }
    void add(const Buckets& other) {
        for (std::size_t b = 0; b < count_.size(); ++b) count_[b] += other.count_[b];
    }
    double percentile(double q) const {
        i64 all = 0, seen = 0;
        for (const i64 c : count_) all += c;
        const i64 rank = whole(q * real(all));
        std::size_t b = 0;
        while (b + 1 < count_.size() && (seen += count_[b]) < rank) ++b;
        return LOWEST * std::pow(1.1, static_cast<double>(b) + 0.5);  // the middle of the bucket
    }
    static constexpr int SIZE = 150;

  private:
    static constexpr double LOWEST = 0.1;  // ms
    static int bucket(double ms) {
        return std::clamp(static_cast<int>(std::floor(std::log(ms / LOWEST) / std::log(1.1))), 0, SIZE - 1);
    }
    std::vector<i64> count_ = std::vector<i64>(SIZE, 0);
};

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Percentiles of many servers and of many steps.");
    const int servers = static_cast<int>(args.integer("--servers", 10, "number of servers; the last one is slow"));
    const double q = args.real("--percentile", 99, "which percentile") / 100;
    const int steps =
        static_cast<int>(args.integer("--steps", 7, "services that a request visits one after the other"));
    const double stall = args.real("--stall", 0.8, "how often a service stalls for 300 ms, in percent") / 100;
    const i64 requests = args.integer("--requests", 200000, "simulated requests per row");
    args.done();
    if (servers < 2 || steps < 1 || !(q > 0 && q < 1) || !(stall >= 0 && stall <= 1) || requests < 1000) {
        eprint("at least 2 servers, 1 step and 1000 requests, please, and percentages between 0 and 100");
        return 2;
    }
    if (requests < 100 * static_cast<i64>(servers)) {  // a server without requests has no percentile
        eprint("at least 100 requests per server, please: --requests {}", 100 * static_cast<i64>(servers));
        return 2;
    }
    const std::string name = f("p{:g}", 100 * q);
    Generator rng(0);

    print("1. {} servers. {} in about 40 ms, one is slow: about 300 ms.\n", servers,
          servers == 2 ? "One answers" : f("{} answer", servers - 1));
    print("  {:>18s} | {:>14s} {:>16s} | {:>14s} {:>18s}", "traffic of the", "average of the", "average weighted",
          f("true {} of", name), "histograms added,");
    print("  {:>18s} | {:>14s} {:>16s} | {:>14s} {:>18s}", "slow server", f("{} {}s", servers, name), "by traffic",
          "all requests", f("then {}", name));
    for (const double share : {0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.3}) {
        double plain = 0, weighted = 0;
        std::vector<double> all;
        Buckets added;
        for (int s = 0; s < servers; ++s) {
            const bool slow = s == servers - 1;
            const double traffic = slow ? share : (1 - share) / (servers - 1);
            std::vector<double> ms(static_cast<std::size_t>(std::llround(traffic * real(requests))));
            Buckets own;  // this is what the server sends instead of its percentile
            for (double& x : ms) {
                x = rng.lognormal(std::log(slow ? 300.0 : 40.0), 0.6);
                own.add(x);
            }
            added.add(own);
            const double p = percentile_by_count(ms, q);
            plain += p / servers;
            weighted += traffic * p;
            all = together(std::move(all), ms);
        }
        print("  {:>17g}% | {:>11.0f} ms {:>13.0f} ms | {:>11.0f} ms {:>15.0f} ms", 100 * share, plain, weighted,
              percentile_by_count(all, q), added.percentile(q));
    }
    print("\n   The average of the {}s hardly moves, because it does not know who gets the traffic. The", name);
    print("   weighted average is wrong too. Only the counts can be added: {} numbers per server.\n", Buckets::SIZE);

    print("2. A request visits {} takes 5 to 15 ms and stalls for 300 ms",
          steps == 1 ? "1 service. It" : f("{} services one after the other. Each", steps));
    print("   in {:g}% of its calls.\n", 100 * stall);
    print("  {:<44s} {:>12s} {:>16s}", "", f("sum of {}s", name), f("true {}", name));
    for (const bool same_time : {false, true}) {
        std::vector<std::vector<double>> ms(static_cast<std::size_t>(steps));
        std::vector<double> total;
        for (i64 r = 0; r < requests; ++r) {
            double t = 0;
            const bool all_stall = rng.random() < stall;
            for (auto& step : ms) {
                const bool slow = same_time ? all_stall : rng.random() < stall;
                step.push_back(rng.uniform(5, 15) + (slow ? 300 : 0));
                t += step.back();
            }
            total.push_back(t);
        }
        double sum = 0;
        for (const auto& step : ms) sum += percentile_by_count(step, q);
        print("  {:<44s} {:>9.0f} ms {:>13.0f} ms",
              same_time ? "all stall together (a shared cause)" : "stalls are independent", sum,
              percentile_by_count(total, q));
    }
    print("\n   The same {}s of the single services, two different totals. A budget that works in both", name);
    print("   cases: let each of the {} services be late in at most {:.3g}% of its calls. Then at most {:g}%", steps,
          100 * (1 - q) / steps, 100 * (1 - q));
    print("   of the requests can meet a late service at all.");
}
