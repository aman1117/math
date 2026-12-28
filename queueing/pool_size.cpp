/// How many connections (threads, servers, GPUs) does a shared pool need?
///
/// Little's law gives the average number that is busy. The spare ones are for the moments when more
/// requests come than on average, and there the square root rules: a pool that is 100 times larger needs
/// only 10 times as many spare servers.
///
///     ./run queueing/pool_size
///     ./run queueing/pool_size --rate 4000              twice the traffic
///     ./run queueing/pool_size --ms 5 --may-wait 5      5% of the requests may wait
#include <cmath>

#include "common/args.hpp"
#include "queueing/queue_model.hpp"

using namespace queueing;

int main(int argc, char** argv) {
    Args args(argc, argv, "The size of a shared pool: Little's law plus a margin that grows with the square root.");
    const double rate = args.real("--rate", 2000, "requests per second");
    const double ms = args.real("--ms", 5, "how long a request holds a connection, in ms");
    const double may_wait = args.real("--may-wait", 1, "percent of the requests that may have to wait") / 100;
    const i64 requests = args.integer("--requests", 300000,
                                      "simulated requests per pool size, 100 to 10,000,000 (more for large pools)");
    args.done();
    const double busy = rate * ms / 1000;
    if (!(rate > 0 && ms > 0 && busy <= 20000 && may_wait > 0 && may_wait < 1) || requests < 100 ||
        requests > 10000000) {
        eprint(
            "need a positive rate and time (at most 20,000 busy connections), 0 < --may-wait < 100, and 100 to "
            "10,000,000 --requests");
        return 2;
    }
    const int n = static_cast<int>(requests), need = smallest_pool(busy, may_wait);
    const int first =
        std::min(need, std::max(static_cast<int>(busy) + 1,
                                static_cast<int>(busy / 0.97)));  // above 97% a short simulation has not settled
    print("{:g} requests per second × {:g} ms = {:g} connections busy on average (Little's law).\n", rate, ms, busy);
    print("  {:>11s} {:>7s} | {:>10s} {:>10s} | {:>11s} {:>11s}", "connections", "load", "must wait", "simulated",
          "mean wait", "simulated");
    const int step = std::max(1, (need + 1 - first) / 8);
    for (int c = first; c <= need + step; c += step) {
        const int size = c < need && c + step > need ? need : c;  // never step over the answer
        const std::vector<double> wait =
            fifo_waits(make_traffic(busy / size, 1, 1, std::max(n, std::min(3000 * size, 3000000)), size, size), size);
        const double waited =
            static_cast<double>(std::count_if(wait.begin(), wait.end(), [](double w) { return w > 1e-9; })) /
            static_cast<double>(wait.size());
        print("  {:>11d} {:>7.0%} | {:>10.2%} {:>10.2%} | {:>8.3f} ms {:>8.3f} ms {}", size, busy / size,
              erlang_c(size, busy), waited, pool_wait(size, busy, ms), average(wait) * ms,
              size == need ? f("  ← at most {:g}% must wait", may_wait * 100) : "");
        c = size;
    }

    const double beta = (need - busy) / std::sqrt(busy);
    print("\nThe margin: {} = {:g} + {:.2f} · √{:g}. The same {:.2f} standard deviations for other traffic:\n", need,
          busy, beta, busy, beta);
    print("  {:>12s} {:>16s} {:>12s} {:>18s} {:>8s}", "traffic", "busy on average", "square root", "exact (Erlang C)",
          "load");
    for (const double times : {0.1, 1.0, 2.0, 10.0, 100.0}) {
        const double a = busy * times;
        const int exact = smallest_pool(a, may_wait);
        print("  {:>11g}× {:>16g} {:>12.0f} {:>18d} {:>8.0%}", times, a, std::ceil(a + beta * std::sqrt(a)), exact,
              a / exact);
    }
    print("\nA big pool can be almost full and still hardly anybody waits. A small one can't.");
}
