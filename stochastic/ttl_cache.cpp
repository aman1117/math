/// A cache keeps every copy for a fixed time, the TTL. What share of the requests can it answer?
///
/// Each miss starts a cycle: one miss, then all requests that come while the copy is fresh. The formula
/// needs only the number of requests per TTL, x: the hit ratio is x / (1 + x). It is right for requests
/// at random moments. Try regular traffic or bursts and see how far off it is.
///
///     ./run stochastic/ttl_cache                                      one request per second, TTL 10 s
///     ./run stochastic/ttl_cache --places 10                          the same traffic at 10 locations
///     ./run stochastic/ttl_cache --traffic clockwork --rate 0.1667 --ttl 5
///     ./run stochastic/ttl_cache --traffic bursts
///     ./run stochastic/ttl_cache --sliding                            every hit starts the TTL again
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "stochastic/processes.hpp"

using namespace stochastic;

namespace {

/// Request times with the same average rate and a different pattern.
std::vector<double> make_traffic(Random& rng, const std::string& pattern, double rate, double until) {
    if (pattern == "random") return arrivals(rng, rate, until);
    std::vector<double> moments;
    if (pattern == "clockwork") {
        for (double t = rng.random() / rate; t < until; t += 1 / rate) moments.push_back(t);
        return moments;
    }
    for (const double start : arrivals(rng, rate / 5, until)) {  // bursts: five requests within half a second
        for (int k = 0; k < 5; ++k) moments.push_back(start + rng.uniform(0, 0.5));
    }
    std::sort(moments.begin(), moments.end());
    return moments;
}

/// The first `columns` seconds of a cache: which requests hit, and when is a fresh copy there?
void draw(const std::vector<double>& moments, double ttl, bool sliding, double second, int columns) {
    std::string marks, life;
    double fresh_until = -1;
    std::size_t i = 0;
    for (int c = 0; c < columns; ++c) {
        const double end = (c + 1) * second;
        int hits = 0, misses = 0;
        const bool fresh = c * second < fresh_until;
        for (; i < moments.size() && moments[i] < end; ++i) {
            const bool hit = moments[i] < fresh_until;
            ++(hit ? hits : misses);
            if (!hit || sliding) fresh_until = moments[i] + ttl;
        }
        marks += misses ? red("M") : hits ? green("h") : dim("·");
        life += fresh || misses ? green("━") : " ";
    }
    print("  {}   {} = miss, {} = only hits", marks, red("M"), green("h"));
    print("  {}   {} = a fresh copy is there", life, green("━"));
    print("  one character = {:g} s\n", second);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "The hit ratio of a cache whose copies expire after a fixed time.");
    const double rate = args.real("--rate", 1, "requests per second for one key, all locations together");
    const double ttl = args.real("--ttl", 10, "seconds for which a copy is kept");
    const int places = static_cast<int>(
        args.integer("--places", 1, "locations with a cache each; every request goes to a random one"));
    const std::string pattern =
        args.choice("--traffic", "random", {"random", "clockwork", "bursts"}, "pattern of the requests");
    const bool sliding = args.flag("--sliding", "start the TTL again at every hit");
    const i64 seed = args.integer("--seed", 1, "another seed gives other requests");
    args.done();
    if (rate <= 0 || ttl <= 0 || places < 1 || places > 10000) {
        eprint("--rate and --ttl must be positive, and --places between 1 and 10,000");
        return 2;
    }
    Random rng(seed);
    const auto formula = [&](double t) {
        return sliding ? 1 - nothing_comes(rate / places, t) : ttl_hit_ratio(rate / places, t);
    };
    const double longest = 4000000 / rate;  // 4 million requests are enough, and they fit into the memory
    const auto measure = [&](double t) {
        const std::vector<double> moments =
            make_traffic(rng, pattern, rate, std::min(std::max(400000 / rate, 200 * t), longest));
        Answers all;
        for (const auto& here : deal_out(rng, moments, places)) {
            const Answers a = ttl_cache(here, t, sliding);
            all.hits += a.hits;
            all.misses += a.misses;
        }
        return all.hit_ratio();
    };

    print("{:g} request{} per second, TTL {:g} s, {} location{}, traffic: {}{}.\n", rate, rate == 1 ? "" : "s", ttl,
          places, places == 1 ? "" : "s", pattern, sliding ? ", every hit starts the TTL again" : "");
    const double second = std::min(std::max(ttl / 10, places / rate / 12), longest / 90);
    draw(deal_out(rng, make_traffic(rng, pattern, rate, 90 * second), places)[0], ttl, sliding, second, 80);

    const double x = rate / places * ttl, simulated = measure(ttl);
    print("  requests per TTL at one location   x = {:g} × {:g} = {:g}", rate / places, ttl, x);
    if (sliding)
        print(
            "  hit ratio, formula                 1 − e^−x = {:.1%}   (a hit if the last request was less than a TTL "
            "ago)",
            formula(ttl));
    else
        print("  hit ratio, formula                 x / (1 + x) = {:.1%}", formula(ttl));
    print("  hit ratio, simulated               {:.1%}", simulated);
    print("  requests that reach the origin     {:.3g} per second (one cache for everybody: {:.3g})\n",
          rate * (1 - simulated), rate * (1 - (sliding ? 1 - nothing_comes(rate, ttl) : ttl_hit_ratio(rate, ttl))));
    if (pattern != "random")
        print("  The formula is made for requests at random moments. {}\n",
              pattern == "clockwork" ? "Regular requests can miss every time."
                                     : "In a burst the first request pays for all the others.");

    print("  {:>9s} {:>9s} {:>11s} {:>9s}", "TTL", "x", "simulated", "formula");
    for (const double t : {ttl / 10, ttl / 3, ttl, ttl * 3, ttl * 10, ttl * 100})
        print("  {:>7.4g} s {:>9.4g} {:>11.1%} {:>9.1%}  {}", t, rate / places * t, measure(t), formula(t),
              green(bar(formula(t), 1, 40)));
}
