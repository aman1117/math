/// A server stands still for 10 seconds. Afterwards nothing is broken any more, but the service
/// stays down, because the retries of the clients keep it down. Change one number and see what
/// saves it.
///
///     ./run reliability/retry_storm
///     ./run reliability/retry_storm --attempts 1         no retries
///     ./run reliability/retry_storm --budget 0.1         at most 1 retry per 10 new requests
///     ./run reliability/retry_storm --load 20            less traffic
///     ./run reliability/retry_storm --stop 1             a much shorter stop
#include "common/args.hpp"
#include "common/term.hpp"
#include "reliability/models.hpp"

using namespace lab;
using namespace reliability;

int main(int argc, char** argv) {
    Args args(argc, argv, "Can a service come back by itself after a short stop?");
    Service s;
    s.load = args.real("--load", 70, "new requests per second");
    s.attempts =
        static_cast<int>(args.integer("--attempts", 4, "how often one request is tried, the first time included"));
    s.budget = args.real("--budget", -1, "retries allowed per new request, for example 0.1; negative means no limit");
    s.stop_for = args.real("--stop", 10, "for so many seconds the server stands still");
    const int seed = static_cast<int>(args.integer("--seed", 1, "another seed gives other arrivals"));
    args.done();
    if (!(s.load > 0 && s.load <= 1000 && s.stop_for >= 0) || s.attempts < 1 || s.attempts > 20) {
        eprint("--load must be between 0 and 1000, --attempts between 1 and 20, --stop not negative");
        return 2;
    }

    print("A server can do {:g} calls per second. {:g} new requests arrive per second. A client waits {:g} second",
          s.capacity, s.load, s.patience);
    if (s.attempts == 1)
        print("for the answer and then gives up.");
    else
        print("for the answer and then sends the same request again, up to {} times in total.", s.attempts);
    if (s.budget >= 0) print("Retry budget: at most {:g} retries per new request, over all clients.", s.budget);
    print("From second {:g} to second {:g} the server stands still. Then it works normally again.\n", s.stop_at,
          s.stop_at + s.stop_for);
    print("{:>12s} {:>14s} {:>22s} {:>14s}", "seconds", "calls per s", "answered in time per s", "queue (calls)");
    const auto slices = simulate(s, 10, seed);
    for (std::size_t k = 0; k < slices.size(); ++k) {
        const Slice& x = slices[k];
        const std::string answered = f("{:>22.0f}", x.answered);
        print("{:>12s} {:>14.0f} {} {:>14,.0f}  {}", f("{}-{}", 10 * k, 10 * k + 10), x.calls,
              x.answered < 0.9 * s.load ? red(answered) : green(answered), x.queue, bar(x.answered, s.capacity, 30));
    }

    const double storm = s.load * (s.budget < 0 ? s.attempts : std::min<double>(1 + s.budget, s.attempts));
    print("\nWhile the queue is longer than a client waits, every call is answered too late, so every request uses");
    print("up all its attempts{}. Then {:.0f} calls arrive per second, and the server can do {:g}.",
          s.budget < 0 ? "" : " that the budget allows", storm, s.capacity);
    if (s.load >= s.capacity)
        print("{}", red("The new requests alone are too many: this service is overloaded even without retries."));
    else if (storm < s.capacity)
        print("{}", green("The queue gets shorter: the service comes back by itself."));
    else if (slices.back().answered < 0.9 * s.load)
        print("{}", red("The queue can't get shorter: the storm feeds itself."));
    else
        print("This time the queue never got that long. A longer stop would start a storm that feeds itself.");

    print("\nThe rule: the service comes back by itself if load × attempts is below the capacity of {:g}.", s.capacity);
    print("A simulation of 400 seconds for every combination (the server stands still for 10 seconds):\n");
    print("{:>12s} {:>12s} {:>12s} {:>12s} {:>12s}", "load per s", "1 attempt", "2 attempts", "3 attempts",
          "4 attempts");
    for (const double load : {10, 20, 30, 40, 60, 70, 80, 90}) {
        std::string line;
        for (int k = 1; k <= 4; ++k) {
            const auto x = simulate({.load = load, .attempts = k, .seconds = 400}, 50, seed);
            line +=
                x.back().answered > 0.9 * load ? green(f(" {:>12s}", "comes back")) : red(f(" {:>12s}", "stays down"));
        }
        print("{:>12g}{}", load, line);
    }
}
