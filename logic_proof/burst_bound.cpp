/// How many requests can get through a rate limiter in the worst case? The bound says: at most
/// burst + rate × window. Send ordinary traffic, then the worst traffic there is, and compare.
///
///     ./run logic_proof/burst_bound                                    (a tiny limiter, by hand)
///     ./run logic_proof/burst_bound --burst 100 --rate 100 --window 1  ("100 requests per second")
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "logic_proof/small_systems.hpp"

using namespace lab;
using namespace logic_proof;

namespace {

/// The times of the requests that the limiter lets through.
std::vector<double> let_through(TokenBucket bucket, const std::vector<double>& sent) {
    std::vector<double> in;
    for (const double t : sent)
        if (bucket.allow(t)) in.push_back(t);
    return in;
}

/// Ten digits, so that 1,000,001 is not shown as 1e+06.
std::string exact(double x) { return f("{:.10g}", x); }

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "The bound of a token bucket, ordinary traffic, and the attack that reaches the bound.");
    const i64 burst = args.integer("--burst", 3, "most tokens the bucket can hold");
    const double rate = args.real("--rate", 1, "new tokens per second");
    const double window = args.real("--window", 2, "length of the time window in seconds");
    const i64 seed = args.integer("--seed", 0, "another seed gives other random traffic");
    args.done();
    const double bound = static_cast<double>(burst) + rate * window;
    if (burst < 1 || !(rate > 0) || !(window > 0) || !(bound <= 1e6)) {
        print(
            "--burst must be at least 1, --rate and --window more than 0, and burst + rate × window at most 1,000,000");
        return 2;
    }
    const TokenBucket bucket{static_cast<double>(burst), rate};

    print("The bucket holds at most {} tokens and gets {:g} per second. A request takes one token.\n", burst, rate);
    print("How many requests can get through in {:g} s?", window);
    print("  1. When the {:g} s begin, there are at most {} tokens in the bucket.", window, bold(f("{}", burst)));
    print("  2. During the {:g} s at most {:g} × {:g} = {} new tokens arrive.", window, rate, window,
          bold(exact(rate * window)));
    print("  3. Every request takes one token, so at most {} + {} = {} get through.\n", burst, exact(rate * window),
          green(exact(bound)));

    // Ordinary and extreme traffic, long enough for about 200 windows (fewer for a very large limiter).
    Random rng(seed);
    const double fill = static_cast<double>(burst) / rate;  // seconds until an empty bucket is full
    const double end = std::clamp(2e6 / bound, 4.0, 200.0) * std::max(window, fill);
    std::vector<double> steady, fast, random, waves, attack;
    for (double t = 0; t < end; t += 1 / rate) steady.push_back(t);
    for (double t = 0; t < end; t += 0.5 / rate) fast.push_back(t);
    for (double t = rng.expovariate(2 * rate); t < end; t += rng.expovariate(2 * rate)) random.push_back(t);
    for (double t = 0; t < end; t += fill) waves.insert(waves.end(), static_cast<std::size_t>(burst), t);
    // The attack: wait until the bucket is full, take everything at once, then take each new token as it arrives.
    attack.assign(static_cast<std::size_t>(burst), 0.0);
    for (int k = 1; k <= static_cast<int>(rate * window + 1e-9); ++k) attack.push_back(k / rate);

    print("{:34s} {:>12s} {:>13s} {:>22s}", "traffic", "sent per s", "let through", f("most in any {:g} s", window));
    const std::vector<std::pair<std::string, const std::vector<double>*>> kinds = {
        {"steady, exactly the rate", &steady},
        {"steady, twice the rate", &fast},
        {"random, twice the rate", &random},
        {"a full bucket in every wave", &waves},
        {"the attack", &attack}};
    for (const auto& [name, sent] : kinds) {
        const std::vector<double> in = let_through(bucket, *sent);
        const int most = most_in_a_window(in, window);
        const double seconds = sent == &attack ? window : end;
        print("{:34s} {:>12.4g} {:>13,d} {:>10d}  {}", name, static_cast<double>(sent->size()) / seconds, in.size(),
              most, bar(most, bound, 24, "█", "░"));
    }
    print("{:34s} {:>12s} {:>13s} {:>10s}\n", "the bound", "", "", exact(bound));
    const int reached = most_in_a_window(let_through(bucket, attack), window);
    print("Nobody gets more than the bound.");
    if (reached == static_cast<int>(bound + 1e-9)) {
        print("The attack reaches it{}, so {} is exactly the worst case:",
              reached < bound ? " (as far as whole requests can)" : "", green(f("{}", reached)));
        print("the bound is {}.", bold("tight"));
    }
    print("\nThe attack, request by request:");
    TokenBucket b = bucket;
    const std::size_t n = attack.size();
    for (std::size_t i = 0; i < n; ++i) {
        const double before = std::min(b.size, b.tokens + (attack[i] - b.last) * b.rate);
        const bool in = b.allow(attack[i]);
        if (n > 12 && i == 3) print("    ...");
        if (n <= 12 || i < 3 || i + 4 > n)
            print("  at {:>6.3f} s   tokens: {:>4s}   {}", attack[i],
                  before < 1e4 ? f("{:.4g}", before) : f("{:.0f}", before), in ? green("in") : red("refused"));
    }
}
