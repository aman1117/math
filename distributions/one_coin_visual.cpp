/// One coin, eight distributions. Toss an unfair coin and ask it eight different questions.
///
///   step 1  one toss: did the call fail?                  Bernoulli
///   step 2  how many of 10 calls fail?                    binomial
///   step 3  how many calls until the next failure?        geometric
///   step 4  a rarer coin, tossed more often               Poisson
///   step 5  one toss every millisecond: how long?         exponential, and why it has no memory
///   step 6  add up 1,000 tosses                           the bell curve
///   step 7  multiply instead of adding                    lognormal
///   step 8  100 waits at the same time: the slowest one   order statistics
///
///     ./run distributions/one_coin_visual                 (press Enter to go to the next step)
///     ./run distributions/one_coin_visual --p 0.5 --seed 7
#include <algorithm>
#include <cmath>
#include <functional>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "distributions/formulas.hpp"

using namespace lab;
using namespace distributions;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// One line of a table: a value, how often it came up, how often the formula expects it, a bar.
void row(const std::string& value, double seen, double expected, double full) {
    print("  {:>9s} {:>11.1%} {:>10.1%}   {}", value, seen, expected, bar(seen, full, 40));
}
void header(const std::string& what) { print("  {:>9s} {:>11s} {:>10s}", what, "simulated", "formula"); }

double share(const std::vector<double>& v, const std::function<bool(double)>& wanted) {
    return static_cast<double>(std::count_if(v.begin(), v.end(), wanted)) / static_cast<double>(v.size());
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Eight distributions that grow out of one unfair coin.");
    const double p = args.real("--p", 0.2, "chance that one call fails, between 0.01 and 0.99");
    const i64 seed = args.integer("--seed", 1, "another seed gives other tosses");
    args.done();
    if (!(p >= 0.01 && p <= 0.99)) {  // a rarer failure would take minutes to wait for in steps 3 and 5
        eprint("--p must be between 0.01 and 0.99");
        return 2;
    }
    Generator rng(static_cast<u64>(seed));
    const auto fails = [&](double q) { return rng.random() < q; };

    print("STEP 1: one toss. A call to a service fails with probability {:g}.\n", p);
    std::string line;
    int ones = 0;
    for (int i = 0; i < 70; ++i) {
        const bool bad = fails(p);
        ones += bad;
        line += bad ? red("█") : "·";
    }
    print("  70 calls:  {}      (· success, {} failure)", line, red("█"));
    print("  {} of them failed. Write 1 for a failure and 0 for a success. The average of such a number is", ones);
    print("  1·{:g} + 0·{:g} = {}, and its standard deviation is √({:g}·{:g}) = {:.2f}.", p, 1 - p, green(f("{:g}", p)),
          p, 1 - p, std::sqrt(p * (1 - p)));
    print("  This is a {}. Everything below uses the same coin and asks another question.", bold("Bernoulli trial"));
    next_step();

    print("STEP 2: count. How many of 10 calls fail?\n");
    std::vector<double> counts;
    for (int g = 0; g < 20000; ++g) {
        std::string calls;
        int k = 0;
        for (int i = 0; i < 10; ++i) {
            const bool bad = fails(p);
            k += bad;
            if (g < 4) calls += bad ? red("█") : "·";
        }
        if (g < 4) print("  {}  {} failed", calls, k);
        counts.push_back(k);
    }
    print("  ... and 19,996 more groups of 10.\n");
    header("failures");
    double most = 0;
    for (int k = 0; k <= 10; ++k) most = std::max(most, binomial(10, k, p));
    for (int k = 0; k <= 10; ++k)
        if (binomial(10, k, p) > 5e-4)
            row(f("{}", k), share(counts, [&](double x) { return x == k; }), binomial(10, k, p), most);
    const Stats b = binomial_stats(10, p);
    print("\n  {}: ways to choose which k calls fail, times p for each failure, times 1 − p for each",
          bold("Binomial"));
    print("  success. Mean 10·{:g} = {}, standard deviation √(10·{:g}·{:g}) = {:.2f}.", p, green(f("{:g}", b.mean)), p,
          1 - p, b.sd);
    next_step();

    print("STEP 3: wait. How many calls until the next failure, counting the failed one?\n");
    std::vector<double> tries;
    for (int g = 0; g < 20000; ++g) {
        double n = 1;
        while (!fails(p)) ++n;
        tries.push_back(n);
    }
    header("calls");
    for (int k = 1; k <= 8; ++k) row(f("{}", k), share(tries, [&](double x) { return x == k; }), geometric(k, p), p);
    row("more", share(tries, [](double x) { return x > 8; }), std::pow(1 - p, 8), p);
    print("\n  {}: every count is {:g} times as likely as the one before, because one more success comes first.",
          bold("Geometric"), 1 - p);
    print("  The most likely answer is always 1. The mean is 1/{:g} = {} (these {:,} waits: {:.2f}).", p,
          green(f("{:.3g}", 1 / p)), 20000, average(tries));
    next_step();

    const double lambda = 10 * p;
    print("STEP 4: make the failures 10 times rarer and make 10 times as many calls. Then again.");
    print("  On average there are always {:g} failures. Does the picture change?\n", lambda);
    print("  {:>9s} {:>12s} {:>12s} {:>13s} {:>12s}", "failures", "10 calls", "100 calls", "1,000 calls", "Poisson");
    for (int k = 0; k <= 7; ++k)
        print("  {:>9d} {:>12.1%} {:>12.1%} {:>13.1%} {:>12s}", k, binomial(10, k, p), binomial(100, k, p / 10),
              binomial(1000, k, p / 100), green(f("{:>11.1%}", poisson(k, lambda))));
    print("\n  It settles. In the end only the average {:g} matters: {}. This is the count of rare", lambda,
          bold("Poisson"));
    print("  events in a time window when you don't know how many chances there were. Its standard");
    print("  deviation is the square root of the average: √{:g} = {:.2f}.", lambda, std::sqrt(lambda));
    next_step();

    const double q = p / 200, mean = 1 / q;
    print("STEP 5: toss a very rare coin once every millisecond. How long until it shows a failure?\n");
    std::vector<double> waits;
    for (int g = 0; g < 20000; ++g) {
        double ms = 1;
        while (!fails(q)) ++ms;
        waits.push_back(ms);
    }
    const double old = share(waits, [&](double x) { return x > mean; });
    print("  The chance per millisecond is {:g}, so the mean wait is {:,.0f} ms.\n", q, mean);
    print("  {:>16s} {:>12s} {:>10s}   {}", "still waiting", "simulated", "e^(−t/m)",
          "among those who already waited the whole mean:");
    print("  {:>16s} {:>12s} {:>10s}   {}", "after t", "", "", "still waiting after ANOTHER t");
    for (const double part : {0.25, 0.5, 1.0, 1.5, 2.0}) {
        const double t = part * mean;
        print("  {:>13,.0f} ms {:>12.1%} {:>10.1%}   {:>8.1%}   {}", t, share(waits, [&](double x) { return x > t; }),
              still_waiting(t, mean), share(waits, [&](double x) { return x > mean + t; }) / old,
              bar(still_waiting(t, mean), 1, 30));
    }
    print("\n  {}: the two simulated columns agree. The coin does not know how long you have", bold("Exponential"));
    print("  waited. After any wait, the rest is as long as at the beginning. Its standard deviation");
    print("  equals its mean: here {:,.0f} and {:,.0f} ms.", std_dev(waits), average(waits));
    next_step();

    print("STEP 6: add. Count the failures among 1,000 calls, 5,000 times.\n");
    const Stats s = binomial_stats(1000, p);
    std::vector<double> z;
    for (int g = 0; g < 5000; ++g) {
        double k = 0;
        for (int i = 0; i < 1000; ++i) k += fails(p);
        z.push_back((k - s.mean) / s.sd);
    }
    const double width = std::max(1.0, std::round(s.sd / 2));  // about half a standard deviation, in whole failures
    print("  Mean {:g}, standard deviation {:.1f}.\n", s.mean, s.sd);
    header("failures");
    for (int i = -6; i <= 6; ++i) {
        const double from = std::ceil(s.mean + (i - 0.5) * width),
                     to = from + width - 1;   // the curve covers half a step more on each side
        if (to < 0 || from > 1000) continue;  // no such count
        const double lo = (from - 0.5 - s.mean) / s.sd, hi = (to + 0.5 - s.mean) / s.sd;
        const double first = std::max(from, 0.0), last = std::min(to, 1000.0);
        row(first == last ? f("{:g}", first) : f("{:g}-{:g}", first, last),
            share(z, [&](double x) { return x > lo && x < hi; }), normal_cdf(hi) - normal_cdf(lo), 0.2);
    }
    print("\n  {}: a sum of many small independent parts. Within 1, 2 and 3 standard deviations:", bold("Normal"));
    for (const double k : {1.0, 2.0, 3.0})
        out("  {:.1%} (bell curve {:.1%}) ", share(z, [&](double x) { return std::abs(x) <= k; }),
            normal_cdf(k) - normal_cdf(-k));
    print("");
    next_step();

    print("STEP 7: multiply. A job takes 100 ms. 50 things make it longer (× f) or shorter (÷ f), each with");
    print("  a fair coin. The smallest thing has f = 1.004, the largest f = 1.2.\n");
    double var = 0;
    std::vector<double> factors;
    for (int i = 1; i <= 50; ++i) {
        factors.push_back(1 + 0.004 * i);
        var += std::pow(std::log(factors.back()), 2);
    }
    const double sigma = std::sqrt(var);
    std::vector<double> ms;
    for (int g = 0; g < 40000; ++g) {
        double t = 100;
        for (const double factor : factors) t *= fails(0.5) ? factor : 1 / factor;
        ms.push_back(t);
    }
    std::vector<double> plain(40), logs(40);
    for (const double t : ms) {
        const int i = static_cast<int>(t / 12.5), j = static_cast<int>((std::log(t / 100) / sigma + 4) * 5);
        if (i < 40) ++plain[static_cast<std::size_t>(i)];
        if (j >= 0 && j < 40) ++logs[static_cast<std::size_t>(j)];
    }
    print("  from 0 to 500 ms, equal steps:       {}", sparkline(plain));
    print("  the same jobs on a log scale:        {}\n", sparkline(logs));
    const Stats ln = lognormal_stats(std::log(100.0), sigma);
    print("  median {:>5.0f} ms  (as many × as ÷: they cancel)", median(ms));
    print("  mean   {:>5.0f} ms  (formula: 100·e^(σ²/2) = {:.0f}; the variances (ln f)² add up to σ² = {:.2f})",
          average(ms), ln.mean, var);
    print("  p99    {:>5.0f} ms  (formula: 100·e^(2.33σ) = {:.0f})", percentile(ms, 99),
          lognormal_quantile(0.99, std::log(100.0), sigma));
    print("\n  {}: the logarithm of a product is a sum, so the logarithm is a bell curve. The long", bold("Lognormal"));
    print("  right side pulls the mean above the median. Many latencies and sizes look like this.");
    next_step();

    print("STEP 8: 100 waits like those of step 5 start together, now with 10 ms on average. Which one do you need?\n");
    std::vector<double> one, first, last;
    for (int g = 0; g < 20000; ++g) {
        double lo = 1e300, hi = 0;
        for (int i = 0; i < 100; ++i) {
            const double t = rng.exponential(10);
            if (i == 0) one.push_back(t);
            lo = std::min(lo, t);
            hi = std::max(hi, t);
        }
        first.push_back(lo);
        last.push_back(hi);
    }
    print("  {:>22s} {:>10s} {:>10s} {:>10s}", "you wait for", "mean", "p50", "p99");
    for (const auto& [name, v] : {std::pair<const char*, const std::vector<double>*>{"one call", &one},
                                  {"the fastest of 100", &first},
                                  {"the slowest of 100", &last}})
        print("  {:>22s} {:>7.1f} ms {:>7.1f} ms {:>7.1f} ms   {}", name, average(*v), median(*v), percentile(*v, 99),
              bar(average(*v), 60, 36));
    print(
        "\n  Formulas: the fastest takes 10/100 = 0.1 ms on average, the slowest 10·(1 + 1/2 + ... + 1/100) = {:.1f} "
        "ms.",
        10 * harmonic(100));
    print("  Half of the pages that wait for 100 calls are slower than {:.1f}% of the single calls.",
          100 * std::pow(0.5, 0.01));
    print("\n  To find the distribution, find the story: count, wait, add, multiply, or take the slowest.");
    print("Now read the table at the end of distributions/README.md and tell the story of each row.");
}
