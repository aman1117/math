#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "distributions/formulas.hpp"
#include "review/problem.hpp"

namespace distributions {

using review::Problem;

/// One of a few round values.
template <class T>
T one_of(Random& rng, const std::vector<T>& v) {
    return rng.choice(v);
}

// ---------------------------------------------------------------- probabilities, densities, cumulative curves

inline Problem share_between(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 20)) * 5, b = a + static_cast<int>(rng.randint(2, 20)) * 5;
    const int fa = static_cast<int>(rng.randint(30, 70)), fb = static_cast<int>(rng.randint(fa + 8, 97));
    return {f("A load test says: {}% of the requests are done after {} ms, and {}% are done after {} ms. What "
              "percentage takes between {} and {} ms?",
              fa, a, fb, b, a, b),
            static_cast<double>(fb - fa), "%",
            f("The {}% contain the {}% that were already done after {} ms.\nWhat came in between is the difference: "
              "F({}) − F({}) = {}% − {}% = {}%",
              fb, fa, a, b, a, fb, fa, fb - fa)};
}

inline Problem percentile_from_a_table(Random& rng) {
    const std::vector<int> limit = {10, 25, 50, 100, 250, 500};
    std::vector<int> done = {static_cast<int>(rng.randint(20, 45))};
    for (const int most : {70, 88, 95, 98, 100})
        done.push_back(most == 100 ? 100 : static_cast<int>(rng.randint(done.back() + 1, most)));
    const int q = one_of<int>(rng, {50, 75, 90, 95});
    std::size_t i = 0;
    while (done[i] < q) ++i;
    std::string table;
    for (std::size_t k = 0; k < limit.size(); ++k) table += f("{}{} ms: {}%", k ? ", " : "", limit[k], done[k]);
    return {f("Your metrics count how many requests were done within each limit:\n{}.\nWhich limit is the first one "
              "that covers the p{}?",
              table, q),
            static_cast<double>(limit[i]), "ms",
            f("Read the cumulative curve backwards: go along the percentages until you reach {}%.\nThe first limit "
              "with at least {}% is {} ms ({}%).",
              q, q, limit[i], done[i])};
}

inline Problem density_times_width(Random& rng) {
    const int t = static_cast<int>(rng.randint(2, 30)) * 10, w = static_cast<int>(rng.randint(1, 6)),
              d = static_cast<int>(rng.randint(2, 30));
    const double x = d * 0.001 * w * 100;
    return {f("Around {} ms the density of the response times is {:g} per millisecond. About what percentage of the "
              "requests takes between {} and {} ms?",
              t, d * 0.001, t, t + w),
            x, "%",
            f("A density is a share PER millisecond, so multiply by the width:\n{:g} per ms × {} ms = {:g} = {:g}%",
              d * 0.001, w, d * 0.001 * w, x)};
}

// ---------------------------------------------------------------- binomial

inline Problem quorum_by_hand(Random& rng) {
    const int pct = static_cast<int>(rng.randint(2, 30));
    const double q = pct / 100.0, two = 3 * q * q * (1 - q), all = q * q * q, x = 100 * (two + all);
    return {f("A write needs 2 of 3 copies. Each copy is down {}% of the time, independently. What percentage of the "
              "time is writing impossible?",
              pct),
            x, "%",
            f("Impossible means: 2 or 3 copies are down.\nExactly 2 down: 3 ways to choose them, 3 × {:g}² × {:g} = "
              "{:.4g}\nAll 3 down: {:g}³ = {:.4g}\nTogether {:.4g} = {:.4g}%",
              q, 1 - q, two, q, all, two + all, x)};
}

inline Problem size_of_a_group(Random& rng) {
    const int users = static_cast<int>(rng.randint(1, 40)) * 10000, pct = one_of<int>(rng, {1, 2, 5, 10, 20, 50});
    const double p = pct / 100.0, x = std::sqrt(users * p * (1 - p));
    return {
        f("A feature flag puts each of {:,} users into the test group with probability {}%. On average that gives "
          "{:,.0f} users. What is the standard deviation of the size of the group?",
          users, pct, users * p),
        x, "users",
        f("Count the ones in {:,} independent yes/no tries: √(n·p·(1 − p))\n= √({:,} × {:g} × {:g}) = √{:.6g} = {:.4g}",
          users, users, p, 1 - p, users * p * (1 - p), x)};
}

inline Problem exactly_k(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 8)), k = static_cast<int>(rng.randint(1, 2)),
              pct = static_cast<int>(rng.randint(1, 8)) * 5;
    const double p = pct / 100.0, x = 100 * binomial(n, k, p);
    return {f("{} independent calls, each fails with probability {}%. What is the probability, in percent, that "
              "exactly {} of them fail{}?",
              n, pct, k, k == 1 ? "s" : ""),
            x, "%",
            f("Ways to choose which {}: {:g}. One such pattern has the probability {:g}^{} × {:g}^{}.\n{:g} × {:.4g} × "
              "{:.4g} = {:.4g} = {:.4g}%",
              k == 1 ? "call fails" : "2 calls fail", choose(n, k), p, k, 1 - p, n - k, choose(n, k), std::pow(p, k),
              std::pow(1 - p, n - k), x / 100, x)};
}

// ---------------------------------------------------------------- geometric

inline Problem charges_until_answer(Random& rng) {
    const int lost = static_cast<int>(rng.randint(3, 60));
    const double q = lost / 100.0, x = 1 / (1 - q);
    return {f("A server charges the card, but {}% of its answers get lost on the way back. The client then sends the "
              "payment again, without a key that marks it as the same payment, until it gets an answer. How often is a "
              "card charged on average?",
              lost),
            x, "times",
            f("Tries until the first success, with success probability {:g}:\n1 / {:g} = {:.4g}\n(Or count them: 1 + "
              "{:g} + {:g}² + ... = 1 / (1 − {:g}).)",
              1 - q, 1 - q, x, q, q, q)};
}

inline Problem more_than_k_tries(Random& rng) {
    const int full = static_cast<int>(rng.randint(5, 18)) * 5, k = static_cast<int>(rng.randint(2, 6));
    const double q = full / 100.0, x = 100 * std::pow(q, k);
    return {f("{}% of all short codes are taken. You try random codes until you find a free one. What percentage of "
              "the searches needs more than {} tries?",
              full, k),
            x, "%",
            f("More than {} tries means: the first {} codes were all taken.\n{:g}^{} = {:.4g} = {:.4g}%", k, k, q, k,
              x / 100, x)};
}

inline Problem scan_for_matches(Random& rng) {
    const int k = one_of<int>(rng, {10, 20, 25, 50, 100, 200});
    const double pct = one_of<double>(rng, {0.5, 1, 2, 2.5, 4, 5, 10}), x = k / (pct / 100);
    return {f("A search must return {} documents that the user may read. The user may read {:g}% of all documents, "
              "spread at random. How many candidates must you look at, on average?",
              k, pct),
            x, "candidates",
            f("One readable document takes 1/{:g} = {:g} candidates on average.\n{} of them, one after the other: {} × "
              "{:g} = {:g}\n(This is the average: about half of the searches need more.)",
              pct / 100, 100 / pct, k, k, 100 / pct, x)};
}

// ---------------------------------------------------------------- Poisson

inline Problem surprising_count(Random& rng) {
    const int usual = static_cast<int>(rng.randint(3, 40)) * 10;
    const double sd = std::sqrt(usual);
    const int now = usual + static_cast<int>(std::lround(sd * static_cast<double>(rng.randint(8, 70)) / 10));
    const double x = (now - usual) / sd;
    return {f("A service logs {} errors per hour on average, independently of each other. This hour there are {}. How "
              "many standard deviations is that above the average?",
              usual, now),
            x, "",
            f("A count of rare independent events has the standard deviation √average = √{} = {:.4g}.\n({} − {}) / "
              "{:.4g} = {:.3g}. {}",
              usual, sd, now, usual, sd, x,
              x > 3   ? "That is hardly luck: look for a cause."
              : x > 2 ? "Unusual, but with many alarms you will see it by luck."
                      : "That is ordinary luck.")};
}

inline Problem quiet_window(Random& rng) {
    const double average = static_cast<double>(rng.randint(2, 45)) / 10, x = 100 * std::exp(-average);
    return {f("A fleet loses {:g} disks per day on average. The failures are independent of each other. On what "
              "percentage of the days does no disk fail?",
              average),
            x, "%",
            f("A count of rare independent events with average λ is 0 with probability e^(−λ):\ne^(−{:g}) = {:.4g} = "
              "{:.4g}%",
              average, x / 100, x)};
}

// ---------------------------------------------------------------- uniform

inline Problem work_lost(Random& rng) {
    const int every = static_cast<int>(rng.randint(2, 60)) * 10, kind = static_cast<int>(rng.below(3)),
              worst = one_of<int>(rng, {5, 10, 20, 25});
    const std::string start =
        f("A job saves a checkpoint every {} seconds. A crash comes at a random moment, and everything since the last "
          "checkpoint must be done again. ",
          every);
    if (kind == 0)
        return {start + "How many seconds of work are lost on average?", every / 2.0, "s",
                f("Every moment between 0 and {} s is equally likely, so the average is the middle: {:g} s", every,
                  every / 2.0)};
    if (kind == 1)
        return {
            start + "What is the standard deviation of the lost seconds?", every / std::sqrt(12.0), "s",
            f("Uniform between 0 and {}: width / √12 = {} / 3.464 = {:.4g} s", every, every, every / std::sqrt(12.0))};
    const double x = every * (1 - worst / 100.0);
    return {start + f("How many seconds are lost at least in the worst {}% of the crashes?", worst), x, "s",
            f("Equally likely between 0 and {}: the worst {}% are the last {}% of the interval.\nThey start at {:g} × "
              "{} = {:g} s",
              every, worst, worst, 1 - worst / 100.0, every, x)};
}

inline Problem timeouts_collide(Random& rng) {
    const int width = static_cast<int>(rng.randint(4, 40)) * 25, near = static_cast<int>(rng.randint(1, 5)) * 5;
    const double r = 1 - static_cast<double>(near) / width, x = 100 * (1 - r * r);
    return {
        f("Two servers each draw a random timeout from a range that is {} ms wide. If the two are less than {} ms "
          "apart, both start an election. How often does that happen, in percent?",
          width, near),
        x, "%",
        f("Draw all pairs as a square with side {}. The pairs that are far enough apart form two triangles.\nTogether "
          "they are a square with side {} − {} = {}: share ({}/{})² = {:.6g}\n1 − {:.6g} = {:.4g}%",
          width, width, near, width - near, width - near, width, r * r, r * r, x)};
}

// ---------------------------------------------------------------- exponential

inline Problem first_of_many(Random& rng) {
    const int years = static_cast<int>(rng.randint(2, 60)), n = one_of<int>(rng, {50, 100, 200, 500, 1000, 2000, 5000});
    const double x = years * 365.0 / n;
    return {f("One machine fails once in {} years on average, at a random moment. Your job needs {:,} such machines at "
              "the same time. After how many days does the first one fail, on average? (1 year = 365 days)",
              years, n),
            x, "days",
            f("{:,} independent clocks run at the same time, so the first one rings {:,} times sooner.\n{} × 365 / "
              "{:,} = {:.4g} days",
              n, n, years, n, x)};
}

inline Problem still_unnoticed(Random& rng) {
    const int fives = static_cast<int>(rng.randint(1, 12)), mean = 5 * fives,
              t = 5 * static_cast<int>(rng.randint(1, std::min(18, 4 * fives)));
    const double x = 100 * std::exp(-static_cast<double>(t) / mean);
    return {f("A bad deploy is noticed at a random moment, after {} minutes on average (exponential). The next wave "
              "starts after {} minutes. In what percentage of the cases does the bad version reach it?",
              mean, t),
            x, "%", f("Still unnoticed after t: e^(−t/mean) = e^(−{}/{}) = {:.4g} = {:.4g}%", t, mean, x / 100, x)};
}

inline Problem buffer_for_late_packets(Random& rng) {
    const int mean = static_cast<int>(rng.randint(3, 40));
    const double late = one_of<double>(rng, {0.1, 0.5, 1, 2, 5}), x = mean * std::log(100 / late);
    return {f("Packets of a call arrive with a random extra delay (exponential, {} ms on average). How long must the "
              "receiver wait so that only {:g}% of the packets come too late?",
              mean, late),
            x, "ms",
            f("Late means longer than D: e^(−D/{}) = {:g}.\nTake the logarithm: D = {} × ln({:g}) = {} × {:.4g} = "
              "{:.4g} ms",
              mean, late / 100, mean, 100 / late, mean, std::log(100 / late), x)};
}

// ---------------------------------------------------------------- normal

inline Problem bell_limit(Random& rng) {
    const int mean = static_cast<int>(rng.randint(5, 60)) * 10,
              sd = static_cast<int>(rng.randint(3, std::min(40, mean / 5))),
              i = static_cast<int>(rng.below(4));  // no negative sizes
    const char* q[] = {"90", "95", "99", "99.9"};
    const double z[] = {1.28, 1.64, 2.33, 3.09}, x = mean + z[i] * sd;
    return {f("The size of a nightly backup follows a bell curve: {} ± {} GB (mean ± standard deviation). How much "
              "space covers {}% of all nights?\n(Below z standard deviations lie 90%: z = 1.28, 95%: 1.64, 99%: 2.33, "
              "99.9%: 3.09.)",
              mean, sd, q[i]),
            x, "GB", f("mean + z × standard deviation = {} + {} × {} = {:.4g} GB", mean, z[i], sd, x)};
}

inline Problem beyond_k(Random& rng) {
    const int k = static_cast<int>(rng.randint(1, 3)), mean = static_cast<int>(rng.randint(10, 60)) * 10,
              sd = static_cast<int>(rng.randint(5, 30)), n = static_cast<int>(rng.randint(1, 12)) * 5000;
    const double x = n * (1 - normal_cdf(k)), inside = k == 1 ? 68.27 : k == 2 ? 95.45 : 99.73;
    return {f("{:,} measurements follow a bell curve with mean {} and standard deviation {}. About how many of them "
              "are LARGER than {}?",
              n, mean, sd, mean + k * sd),
            x, "measurements",
            f("{} is {} standard deviation{} above the mean. Within this distance to both sides lie {}%, so {:.3g}% "
              "are outside.\nHalf of those are on the upper side: {:.4g}% of {:,} ≈ {:.4g}\n(With the rounded rule "
              "68-95-99.7 you get about the same.)",
              mean + k * sd, k, k == 1 ? "" : "s", inside, 100 - inside, (100 - inside) / 2, n, x),
            0.13};
}

// ---------------------------------------------------------------- lognormal

inline Problem mean_above_median(Random& rng) {
    const int m = static_cast<int>(rng.randint(2, 60)) * 5;
    const double s = static_cast<double>(rng.randint(4, 15)) / 10, x = m * std::exp(s * s / 2);
    return {f("Half of the answers of a model are shorter than {} tokens. The logarithm of the length follows a bell "
              "curve with standard deviation {:g}. What is the MEAN length?",
              m, s),
            x, "tokens",
            f("Median × e^(σ²/2) = {} × e^({:g}/2) = {} × {:.4g} = {:.4g}\n(The long right side pulls the mean above "
              "the median.)",
              m, s * s, m, std::exp(s * s / 2), x)};
}

inline Problem sigma_from_percentiles(Random& rng) {
    const int p50 = static_cast<int>(rng.randint(1, 40)) * 5, times = static_cast<int>(rng.randint(3, 20));
    const double x = std::log(static_cast<double>(times)) / 2.33;
    return {f("Your latencies have p50 = {} ms and p99 = {} ms. Suppose they are lognormal. What is σ, the standard "
              "deviation of ln(latency)? (99% of a bell curve lie below 2.33 standard deviations.)",
              p50, p50 * times),
            x, "",
            f("On the log scale the p99 lies 2.33σ above the median:\nσ = ln({} / {}) / 2.33 = ln({}) / 2.33 = {:.4g}",
              p50 * times, p50, times, x)};
}

// ---------------------------------------------------------------- Zipf and Pareto

inline Problem top_share(Random& rng) {
    const double n = std::pow(10, static_cast<double>(rng.randint(4, 9))),
                 k = n / std::pow(10, static_cast<double>(rng.randint(1, 3))) *
                     static_cast<double>(one_of<int>(rng, {1, 2, 5}));
    const double x = 100 * (std::log(k) + 0.577) / (std::log(n) + 0.577);
    return {f("{:,.0f} items are read by Zipf's law with exponent 1 (the item of rank r in proportion to 1/r). The "
              "cache holds the {:,.0f} most popular ones. What percentage of the reads can it answer? (1 + 1/2 + ... + "
              "1/n ≈ ln n + 0.577)",
              n, k),
            x, "%",
            f("Weight of the top items divided by the weight of all:\n(ln {:,.0f} + 0.577) / (ln {:,.0f} + 0.577) = "
              "{:.4g} / {:.4g} = {:.4g}%",
              k, n, std::log(k) + 0.577, std::log(n) + 0.577, x)};
}

inline Problem eighty_twenty_again(Random& rng) {
    const int few = one_of<int>(rng, {10, 20, 25, 30, 40}), much = one_of<int>(rng, {50, 60, 70, 75, 80, 90});
    const double top = few * few / 100.0, x = much * much / 100.0;
    return {f("The largest {}% of the customers cause {}% of the traffic, and the sizes follow a power law, so the "
              "same rule holds again inside this group. What percentage of the traffic do the largest {:g}% cause?",
              few, much, top),
            x, "%",
            f("{:g}% is {}% of {}%. The rule applied twice: {:g} × {:g} = {:.4g} = {:.4g}%", top, few, few,
              much / 100.0, much / 100.0, x / 100, x)};
}

// ---------------------------------------------------------------- sampling without putting back

inline Problem read_misses_the_write(Random& rng) {
    const int n = static_cast<int>(rng.randint(4, 9)), w = static_cast<int>(rng.randint(1, n / 2)),
              r = static_cast<int>(rng.randint(1, n - w));
    const double x = 100 * choose(n - w, r) / choose(n, r);
    return {f("{} servers hold copies. A write has reached {} of them. A read asks {}, chosen at random. In what "
              "percentage of the cases does the read miss the write?",
              n, w, r == 1 ? "one server" : f("{} different servers", r)),
            x, "%",
            f("Count the groups: all choices of {} out of {}: {:g}.\nThose that avoid the write take {} from the other "
              "{}: {:g}.\n{:g} / {:g} = {:.4g}%",
              r, n, choose(n, r), r == 1 ? "the one" : f("all {}", r), n - w, choose(n - w, r), choose(n - w, r),
              choose(n, r), x)};
}

inline Problem all_picked_succeed(Random& rng) {
    const int n = static_cast<int>(rng.randint(8, 20)), k = static_cast<int>(rng.randint(2, 4)),
              good = static_cast<int>(rng.randint(k + 1, n - 1));
    const double x = 100 * choose(good, k) / choose(n, k);
    std::string steps;
    for (int i = 0; i < k; ++i) steps += f("{}{}/{}", i ? " × " : "", good - i, n - i);
    return {f("You ran an agent {} times and it succeeded {} times. You pick {} different runs at random. What is the "
              "probability, in percent, that {} were successes?",
              n, good, k, k == 2 ? "both" : f("all {}", k)),
            x, "%",
            f("No run is picked twice, so both numbers go down by one each time:\n{} = {:.4g} = {:.4g}%\n(With putting "
              "back it would be ({}/{})^{} = {:.4g}%.)",
              steps, x / 100, x, good, n, k, 100 * std::pow(static_cast<double>(good) / n, k))};
}

// ---------------------------------------------------------------- the fastest, the slowest, the k-th

inline Problem slowest_of_n(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 200));
    const double pct = one_of<double>(rng, {0.1, 0.2, 0.5, 1, 2, 5}), p = pct / 100, x = 100 * (1 - std::pow(1 - p, n));
    return {f("A page sends {} calls in parallel and waits for all of them. Each call is slow with probability {:g}%, "
              "independently. What percentage of the pages is slow?",
              n, pct),
            x, "%",
            f("The page is fast only if ALL calls are fast: {:g}^{} = {:.4g}\nSo it is slow with probability 1 − "
              "{:.4g} = {:.4g}%",
              1 - p, n, 1 - x / 100, 1 - x / 100, x)};
}

inline Problem hedged_pages(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 40)) * 10, pct = static_cast<int>(rng.randint(1, 5));
    const double p = pct / 100.0, x = 100 * (1 - std::pow(1 - p * p, n));
    return {f("A page waits for {} calls. Each call is slow with probability {}%. You now send a second copy of every "
              "late call and use the faster answer; the two copies are slow independently. What percentage of the "
              "pages is still slow?",
              n, pct),
            x, "%",
            f("A call is slow only if BOTH copies are: {:g}² = {:g}.\nThe page is fast if all {} are fast: 1 − (1 − "
              "{:g})^{} = {:.4g}%\n(Without the second copies: {:.4g}%.)",
              p, p * p, n, p * p, n, x, 100 * (1 - std::pow(1 - p, n)))};
}

inline Problem allowed_slow_calls(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 50)) * 10;
    const double pages = one_of<double>(rng, {0.5, 1, 2, 5}), x = 100 * (1 - std::pow(1 - pages / 100, 1.0 / n));
    return {f("A page waits for {} parallel calls. At most {:g}% of the pages may be slow. What percentage of the "
              "single calls may be slow, at most?",
              n, pages),
            x, "%",
            f("All {} calls must be fast in {:g}% of the cases: pⁿ = {:g}, so p = {:g}^(1/{}) = {:.7g}.\nSlow: 1 − p = "
              "{:.4g}%, almost the same as {:g}% / {} = {:.4g}%",
              n, 100 - pages, 1 - pages / 100, 1 - pages / 100, n, 1 - x / 100, x, pages, n, pages / n),
            0.03};
}

inline Problem average_slowest(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 6)), mean = static_cast<int>(rng.randint(1, 60));
    const double x = mean * harmonic(n);
    std::string sum = "1";
    for (int i = 2; i <= n; ++i) sum += f(" + 1/{}", i);
    return {f("A write goes to {} followers at the same time. Each answers after a random time (exponential, {} ms on "
              "average). How long does it take on average until ALL of them have answered?",
              n, mean),
            x, "ms",
            f("With {} waiting, the first answer comes after {}/{} ms on average. Then {}. The last one takes the full "
              "{} ms.\n{} × ({}) = {} × {:.4g} = {:.4g} ms",
              n, mean, n, n == 2 ? "1 is left" : f("{} are left, and so on", n - 1), mean, mean, sum, mean, harmonic(n),
              x)};
}

// ---------------------------------------------------------------- mixtures

inline Problem p99_in_the_slow_group(Random& rng) {
    const double pct = one_of<double>(rng, {1.25, 1.5, 2, 2.5, 4, 5, 8, 10});
    const int longest = static_cast<int>(rng.randint(2, 40)) * 15;
    const double x = longest * (1 - 1 / pct);
    return {
        f("A new setting reaches {:g}% of the servers after 0.2 seconds. The other {:g}% have lost their connection: "
          "they learn it at a random moment within {} seconds, all moments equally likely. What is the p99 of all "
          "servers?",
          100 - pct, pct, longest),
        x, "s",
        f("1% of ALL servers are slower than the p99, and they are all in the slow group of {:g}%.\nInside that group "
          "they are the slowest 1/{:g} = {:.3g}. So the p99 sits at {:.3g} of the way: {} × {:.3g} = {:.4g} s",
          pct, pct, 1 / pct, 1 - 1 / pct, longest, 1 - 1 / pct, x)};
}

inline Problem what_is_the_p99(Random& rng) {
    const int fast = static_cast<int>(rng.randint(2, 20)), slow = static_cast<int>(rng.randint(3, 20)) * 100;
    const double pct = one_of<double>(rng, {0.3, 0.5, 0.8, 1.5, 2, 3});
    const bool below = pct < 1;
    const std::string a = f("{} ms", fast), b = f("{} ms", slow),
                      mean = f("{:.0f} ms", fast + pct / 100 * (slow - fast)), middle = f("{} ms", (fast + slow) / 2);
    return {f("{:g}% of the requests hit the cache and take {} ms. The other {:g}% go to a far region and take {} ms. "
              "What is the p99?",
              100 - pct, fast, pct, slow),
            0,
            "",
            f("Sort 1,000 requests: the p99 is number 990. The slow ones are the last {:g}.\n{}", 10 * pct,
              below ? f("Number 990 is still a fast one: {} ms.", fast) : f("Number 990 is one of them: {} ms.", slow)),
            0.02,
            {below ? a : b, below ? b : a, mean, middle}};
}

// ---------------------------------------------------------------- which story?

inline Problem which_story(Random& rng) {
    struct Case {
        const char* story;
        const char* name;
        const char* why;
    };
    static const std::vector<Case> cases = {
        {"You know that a service gets 40 requests per second on average. How many arrive in the next second?",
         "Poisson", "Many possible senders, each unlikely in this second, and only the average is known."},
        {"20 servers, each is down 2% of the time, independently. How many are down now?", "Binomial",
         "A fixed number of independent yes/no tries with the same probability: count the successes."},
        {"A download is started again until it works. How many starts does it need?", "Geometric",
         "Independent tries until the first success."},
        {"5 of 40 disks have bad firmware. You take 8 different disks for a new machine. How many of the 8 are bad?",
         "Hypergeometric", "A small fixed group, and no disk can be taken twice."},
        {"A disk without wear can fail at any moment with the same rate. How long does it live?", "Exponential",
         "The time until something that can happen at any moment, whatever happened before."},
        {"A cron job starts at a random second of the hour. Which second is it?", "Uniform",
         "Every value between two limits is equally likely."},
        {"The score of a model is the average over 5,000 questions. How does it vary from one set of questions to the "
         "next?",
         "Normal", "An average adds many small independent parts."},
        {"A request passes many steps, and each one makes it some percent longer or shorter. How long does it take?",
         "Lognormal", "A product of many factors: its logarithm is a sum."},
        {"Most customers are tiny, a few are huge, and one is as large as the next hundred together. How large is a "
         "customer?",
         "Pareto", "No typical size, and a few items hold most of the total: a power law."}};
    const auto i = static_cast<std::size_t>(rng.below(static_cast<i64>(cases.size())));
    std::vector<std::string> names;
    for (std::size_t j = 0; j < cases.size(); ++j)
        if (j != i) names.push_back(cases[j].name);
    rng.shuffle(names);
    return {f("Which distribution fits this story?\n{}", cases[i].story),
            0,
            "",
            cases[i].why,
            0.02,
            {cases[i].name, names[0], names[1], names[2]}};
}

inline std::vector<review::Kind> problems() {
    return {{"distributions#probabilities-densities-and-cumulative-curves", "share-between", share_between},
            {"distributions#probabilities-densities-and-cumulative-curves", "percentile-from-a-table",
             percentile_from_a_table},
            {"distributions#probabilities-densities-and-cumulative-curves", "density-times-width", density_times_width},
            {"distributions#bernoulli-and-binomial", "quorum-by-hand", quorum_by_hand},
            {"distributions#bernoulli-and-binomial", "size-of-a-group", size_of_a_group},
            {"distributions#bernoulli-and-binomial", "exactly-k", exactly_k},
            {"distributions#geometric-waiting-for-a-success", "charges-until-answer", charges_until_answer},
            {"distributions#geometric-waiting-for-a-success", "more-than-k-tries", more_than_k_tries},
            {"distributions#geometric-waiting-for-a-success", "scan-for-matches", scan_for_matches},
            {"distributions#poisson-counting-rare-events", "surprising-count", surprising_count},
            {"distributions#poisson-counting-rare-events", "quiet-window", quiet_window},
            {"distributions#uniform", "work-lost", work_lost},
            {"distributions#uniform", "timeouts-collide", timeouts_collide},
            {"distributions#exponential-waiting-without-memory", "first-of-many", first_of_many},
            {"distributions#exponential-waiting-without-memory", "still-unnoticed", still_unnoticed},
            {"distributions#exponential-waiting-without-memory", "buffer-for-late-packets", buffer_for_late_packets},
            {"distributions#the-normal-distribution", "bell-limit", bell_limit},
            {"distributions#the-normal-distribution", "beyond-k", beyond_k},
            {"distributions#lognormal-products-of-many-factors", "mean-above-median", mean_above_median},
            {"distributions#lognormal-products-of-many-factors", "sigma-from-percentiles", sigma_from_percentiles},
            {"distributions#zipf-pareto-and-the-8020-rule", "top-share", top_share},
            {"distributions#zipf-pareto-and-the-8020-rule", "eighty-twenty-again", eighty_twenty_again},
            {"distributions#sampling-without-putting-back", "read-misses-the-write", read_misses_the_write},
            {"distributions#sampling-without-putting-back", "all-picked-succeed", all_picked_succeed},
            {"distributions#the-fastest-the-slowest-the-k-th", "slowest-of-n", slowest_of_n},
            {"distributions#the-fastest-the-slowest-the-k-th", "hedged-pages", hedged_pages},
            {"distributions#the-fastest-the-slowest-the-k-th", "allowed-slow-calls", allowed_slow_calls},
            {"distributions#the-fastest-the-slowest-the-k-th", "average-slowest", average_slowest},
            {"distributions#mixtures", "p99-in-the-slow-group", p99_in_the_slow_group},
            {"distributions#mixtures", "what-is-the-p99", what_is_the_p99},
            {"distributions#which-story-one-table", "which-story", which_story}};
}

}  // namespace distributions
