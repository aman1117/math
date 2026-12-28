/// A server crashes, and all its clients want to come back at the same moment. Whoever is refused waits and
/// tries again. Which waiting rule brings them back fastest, and with the fewest tries?
///
/// The program runs on an event queue (events.hpp): a try that fails puts the next try on the list, and the
/// clock jumps from try to try. First you see six clients, event by event; then a crowd with five rules.
///
///     ./run randomness/retry_crowd
///     ./run randomness/retry_crowd --clients 10000             ten times the crowd
///     ./run randomness/retry_crowd --per-tick 100              a faster server
///     ./run randomness/retry_crowd --cap 5                     what if nobody waits longer than 5 s?
///     ./run randomness/retry_crowd --base 10                   start with a wide window
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "randomness/events.hpp"

using namespace randomness;

namespace {

std::string seconds(double s) { return s < 120 ? f("{:.1f} s", s) : f("{:.0f} min", s / 60); }

void six_clients(Rule rule, const std::string& name, i64 seed) {
    Crowd six;
    six.clients = 6;
    six.per_tick = 1;
    Random rng(seed);
    const CrowdRun run = crowd(six, rule, rng, true);
    print("  {} ({} tries, all are back after {:.1f} s)\n", bold(name), run.tries, run.in_at.back());
    for (std::size_t i = 0; i < run.log.size();) {  // one line for all tries at the same moment
        const double t = run.log[i].time;
        std::string in, refused;
        for (; i < run.log.size() && run.log[i].time == t; ++i) {
            const Try& k = run.log[i];
            if (k.wait == 0)
                in += f("client {} gets in", k.client);
            else
                refused += f("{} {} until {:.2f}", refused.empty() ? "" : ",", k.client, t + k.wait);
        }
        print("  {:>6.2f} s   {} {}", t, green(f("{:<17s}", in)), refused.empty() ? "" : "refused, waiting:" + refused);
    }
    print("");
}

/// Tries per second, drawn as blocks on a log scale.
std::string rhythm(const CrowdRun& run, double tick, int width) {
    const int per_second = static_cast<int>(std::lround(1 / tick));
    std::vector<double> v;
    for (int s = 0; s < width; ++s) {
        double sum = 0;
        for (int i = s * per_second; i < (s + 1) * per_second && i < static_cast<int>(run.per_tick.size()); ++i)
            sum += run.per_tick[static_cast<std::size_t>(i)];
        v.push_back(std::log10(1 + sum));
    }
    return sparkline(v, 0, 3.5);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Clients come back after a crash: five waiting rules.");
    Crowd c;
    const i64 clients = args.integer("--clients", c.clients, "clients that lost their connection");
    const i64 per_tick = args.integer("--per-tick", c.per_tick, "clients that the server lets in per 0.1 s");
    c.base = args.real("--base", c.base, "the first wait in seconds");
    c.cap = args.real("--cap", c.cap, "the longest wait in seconds");
    const i64 seed = args.integer("--seed", 1, "another seed gives other waits");
    args.done();
    if (clients < 1 || clients > 20000 || per_tick < 1 || per_tick > 1000000 || c.base < c.tick || c.cap < c.base ||
        c.cap > 1e9) {
        eprint("--clients 1 to 20000, --per-tick 1 to 1000000, --base at least 0.1, --cap from the base to 1e9");
        return 2;
    }
    c.clients = static_cast<int>(clients);
    c.per_tick = static_cast<int>(per_tick);
    const i64 waves = (clients + per_tick - 1) / per_tick,
              lockstep = waves * clients - per_tick * waves * (waves - 1) / 2;  // N + (N - c) + ...
    if (lockstep > 25'000'000) {
        eprint("Without jitter that makes {:,} tries and takes minutes. Use fewer --clients or a larger --per-tick.",
               lockstep);
        return 2;
    }

    print("1. Six clients, and a server that lets in one of them per 0.1 s. Base wait: 1 s.\n");
    six_clients(Rule::Fixed, "Everybody waits exactly 1 s", 3);
    six_clients(Rule::Full, "Everybody waits a random time (full jitter)", 3);

    const double ideal = c.tick * std::ceil(static_cast<double>(c.clients) / c.per_tick);
    print("2. {:,} clients. The server lets in {} per 0.1 s, so {} would be enough.", c.clients, c.per_tick,
          seconds(ideal));
    print("   D is the wait without randomness: {:g}, {:g}, {:g}, {:g}, ... at most {:g} s.\n", c.base,
          std::min(c.cap, 2 * c.base), std::min(c.cap, 4 * c.base), std::min(c.cap, 8 * c.base), c.cap);
    print("  {:<18s} {:>12s} {:>10s} {:>12s} {:>12s}   {}", "rule", "tries", "per client", "half back", "all back",
          "tries in each of the first 40 s");
    for (const auto& [rule, name] : RULES) {
        Random rng(seed);
        const CrowdRun run = crowd(c, rule, rng);
        print("  {} {:>12,} {:>10.1f} {:>12s} {:>12s}   {}", ljust(name, 18), run.tries,
              static_cast<double>(run.tries) / c.clients, seconds(run.when(0.5)), seconds(run.in_at.back()),
              rhythm(run, c.tick, 40));
    }
    print("\n   Without jitter the crowd never splits: N, N − {}, N − 2·{}, ... tries, together {:,}.", c.per_tick,
          c.per_tick, lockstep);
    print("   (If {} divides N, this is N²/(2·{}) + N/2.) With full jitter the crowd fits as soon as the window D",
          c.per_tick, c.per_tick);
    print("   is {} wide. That takes about {:.0f} doublings, and no client has to know how many others there are.",
          seconds(ideal), std::max(0.0, std::ceil(std::log2(ideal / c.base))));
}
