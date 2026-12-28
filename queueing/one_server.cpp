/// One server under your control: change the load, how irregular the traffic is, or who goes first, and
/// compare the simulation with the formula.
///
///     ./run queueing/one_server
///     ./run queueing/one_server --load 0.95                       almost full
///     ./run queueing/one_server --service-cv 0                    all requests need the same time
///     ./run queueing/one_server --service-cv 3                    a few requests take very long
///     ./run queueing/one_server --arrival-cv 0 --load 0.5         regular arrivals: Kingman is only a rough guess
///     ./run queueing/one_server --order newest                    the same average, another p99
///     ./run queueing/one_server --order shortest --service-cv 2   this order does change the average
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "queueing/queue_model.hpp"

using namespace queueing;

namespace {

std::vector<double> simulate(const Traffic& t, const std::string& order) {
    if (order == "newest") return newest_first(t);
    if (order == "shortest") return waits_by_key(t, t.service);
    return fifo_waits(t);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "One server: load, irregularity and order against the waiting time.");
    const double load = args.real("--load", 0.8, "busy share of the time (below 1)");
    const double arrival_cv =
        args.real("--arrival-cv", 1, "irregularity of the gaps: 0 = like clockwork, 1 = random, 2 = bursts");
    const double service_cv =
        args.real("--service-cv", 1, "irregularity of the service times: 0 = all equal, 1 = exponential");
    const std::string order = args.choice("--order", "oldest", {"oldest", "newest", "shortest"}, "who goes next");
    const i64 requests = args.integer("--requests", 1000000, "simulated requests, 100 to 20,000,000");
    const i64 seed = args.integer("--seed", 1, "another seed gives other requests");
    args.done();
    if (!(load > 0 && load < 1 && arrival_cv >= 0 && service_cv >= 0) || requests < 100 || requests > 20000000) {
        eprint(
            "the load must be between 0 and 1, the cv values at least 0, and there must be 100 to 20,000,000 requests");
        return 2;
    }
    const int n = static_cast<int>(requests);

    const Traffic t = make_traffic(load, arrival_cv, service_cv, n, seed);
    const std::vector<double> wait = simulate(t, order);
    const double predicted = kingman_wait(load, arrival_cv, service_cv);
    print("{:,} requests at one server that needs 1 ms for a request on average. It is {:g}% busy.\n", n, 100 * load);
    print("  mean wait, simulated          {:>9.2f} ms", average(wait));
    print("  mean wait, formula            {:>9.2f} ms   load factor {:.2f} × variability factor {:.2f} × 1 ms",
          predicted, load / (1 - load), (arrival_cv * arrival_cv + service_cv * service_cv) / 2);
    if (order == "shortest")
        print(
            "                                               The formula is for orders that ignore the size of the "
            "requests.");
    else if (arrival_cv == 1)
        print("                                               Exact: the arrivals are random (Pollaczek-Khinchine).");
    else
        print(
            "  proven limit                  {:>9.2f} ms   Kingman's formula is an approximation; the mean wait never "
            "exceeds this.",
            kingman_limit(load, arrival_cv, service_cv));
    // The queue forgets its past only after about (variability factor) / (1 − √ρ)² service times.
    const double memory = (arrival_cv * arrival_cv + service_cv * service_cv) / 2 / std::pow(1 - std::sqrt(load), 2);
    if (n < 100 * memory)
        print("  Too few requests for this traffic: the simulated average has not settled. Try more --requests.");
    print("  wait of the median, p99, max  {:>9.2f} {:>9.2f} {:>9.2f} ms", median(wait), percentile(wait, 99),
          *std::max_element(wait.begin(), wait.end()));

    const std::vector<double> leave = departures(t, wait);
    const Diary d = watch(t.arrive, leave);
    double stay = 0;
    for (std::size_t i = 0; i < t.size(); ++i) stay += leave[i] - t.arrive[i];
    print("  requests inside, by time      {:>9.4f}      Little's law: λ · W = {:.4f}\n", d.average(), stay / d.span);

    print("The same traffic at other loads (mean wait in ms):\n");
    print("  {:>6s} {:>10s} {:>10s}", "load", "simulated", "formula");
    for (const double x : {0.3, 0.5, 0.7, 0.8, 0.9, 0.95}) {
        const double sim = average(simulate(make_traffic(x, arrival_cv, service_cv, n, seed), order)),
                     formula = kingman_wait(x, arrival_cv, service_cv);
        print("  {:>6.0%} {:>10.2f} {:>10.2f}  {}", x, sim, formula,
              bar(formula, std::max(20.0, kingman_wait(0.95, arrival_cv, service_cv)), 50));
    }
}
