#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "review/problem.hpp"

namespace randomness {

using namespace lab;
using review::Problem;

// ---------------------------------------------------------------- seeds

inline Problem next_number(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 3)) * 4 + 1, c = static_cast<int>(rng.randint(0, 7)) * 2 + 1,
              m = static_cast<int>(rng.choice(std::vector<int>{16, 32, 64})),
              seed = static_cast<int>(rng.randint(1, 15));
    const int x1 = (a * seed + c) % m, x2 = (a * x1 + c) % m, x3 = (a * x2 + c) % m;
    return {f("A tiny generator has the rule: times {}, plus {}, divide by {} and keep the remainder. The seed is {}. "
              "What is the THIRD number that it gives?",
              a, c, m, seed),
            static_cast<double>(x3), "",
            f("Each number is made from the one before it:\n{} × {} + {} = {}, remainder {}\n{} × {} + {} = {}, "
              "remainder {}\n{} × {} + {} = {}, remainder {}",
              a, seed, c, a * seed + c, x1, a, x1, c, a * x1 + c, x2, a, x2, c, a * x2 + c, x3),
            0.005};  // 61 is not 60
}

inline Problem what_a_seed_does(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {f("{} servers run the same program and all start with the seed 1. Each waits a \"random\" time before "
                  "it asks for votes. What happens?",
                  rng.randint(3, 9)),
                0,
                "",
                "The same seed gives the same numbers, so all of them wait equally long and block each other again and "
                "again. Randomness breaks a tie only if the seeds differ.",
                0.02,
                {"They all ask at the same moment, every time.",
                 "The random times spread them, so one of them wins soon.", "It depends on how good the generator is.",
                 "They ask one after the other, in the order in which they started."}};
    if (choice == 1)
        return {f("A test with random crashes failed last night. It ran with the seed {}. What do you do first?",
                  rng.randint(1000, 9999)),
                0,
                "",
                "The seed decides every random number of the run, so the same seed plays the same crashes again.",
                0.02,
                {"Run it again with the same seed: it fails in the same way.",
                 "Run it again with a new seed: a real bug shows up every time.",
                 "Run it many times and look for the average.", "Nothing: random failures can't be repeated."}};
    return {f("With seed 1 the new model scores 0.{} and the old one 0.{}. What follows?", 70 + rng.randint(1, 9),
              70 - rng.randint(1, 4)),
            0,
            "",
            "One seed is one sample of luck. Compare the gap with the spread over several seeds, and use the same "
            "seeds for both models.",
            0.02,
            {"Nothing yet: train both with several seeds and compare the gap with the spread.",
             "The new model is better.", "The new model is better if the test set is large.",
             "Look for the seed that is best for each model and compare those."}};
}

// ---------------------------------------------------------------- any distribution from uniform numbers

inline Problem which_piece(Random& rng) {
    std::vector<int> w(4);
    int total = 0, u = 0, item = 0;
    double at = 0;
    bool clear = false;
    while (!clear) {  // stay away from the borders between two pieces
        total = 0;
        u = static_cast<int>(rng.randint(3, 97));
        item = 0;
        for (int& x : w) {
            x = static_cast<int>(rng.randint(1, 9));
            total += x;
        }
        at = u / 100.0 * total;
        clear = true;
        for (int i = 0, end = 0; i < 4; ++i) {
            end += w[static_cast<std::size_t>(i)];
            clear &= std::abs(at - end) > 0.03 * total;
            item += at > end;
        }
    }
    return {f("Four providers have the weights {}, {}, {} and {}. One random number between 0 and 1 chooses one of "
              "them, with the ruler. It is {:.2f}. Which provider is chosen "
              "(1, 2, 3 or 4)?",
              w[0], w[1], w[2], w[3], u / 100.0),
            item + 1.0, "",
            f("The weights add up to {}, so look at {:.2f} × {} = {:.2f}.\nRunning totals: {}, {}, {}, {}.\nThe first "
              "one that is larger than {:.2f} belongs to provider {}.",
              total, u / 100.0, total, at, w[0], w[0] + w[1], w[0] + w[1] + w[2], total, at, item + 1)};
}

inline Problem waiting_time_from_u(Random& rng) {
    const int mean = static_cast<int>(rng.randint(2, 60));
    int u;
    do u = static_cast<int>(rng.randint(5, 98));
    while (std::abs(u - 50) < 3);  // near 0.5 the wrong formula −m · ln(u) gives the same
    const double x = -mean * std::log(1 - u / 100.0);
    return {f("A simulation needs waiting times (exponential) of {} ms on average. The generator gives u = {:.2f}. "
              "Which waiting time does −m · ln(1 − u) make of it?",
              mean, u / 100.0),
            x, "ms",
            f("ln(1 − {:.2f}) = −{:.4f}, and −{} × −{:.4f} = {:.4g} ms.\nCheck: {}% of all waiting times should be "
              "shorter than this one.",
              u / 100.0, -std::log(1 - u / 100.0), mean, -std::log(1 - u / 100.0), x, u)};
}

inline Problem early_refresh(Random& rng) {
    const double d = static_cast<double>(rng.randint(2, 10)) / 10,
                 gap = d * static_cast<double>(rng.randint(3, 30)) / 10;
    const double x = 100 * std::exp(-gap / d);
    return {f("A cache entry expires in {:g} s. A request draws u between 0 and 1 and refreshes the entry early if "
              "−{:g} · ln(u) is at least {:g}. In how many percent of the "
              "cases does it refresh?",
              gap, d, gap),
            x, "%",
            f("−{:g} · ln(u) ≥ {:g} is the same as ln(u) ≤ −{:.4g}, or u ≤ e^(−{:.4g}) = {:.4g}.\nA uniform number is "
              "that small with exactly this probability: {:.4g}%",
              d, gap, gap / d, gap / d, std::exp(-gap / d), x)};
}

inline Problem draws_needed(Random& rng) {
    const int below = static_cast<int>(rng.randint(5, 1000));
    int bits = 1;
    while ((1 << bits) < below) ++bits;
    const double x = (1 << bits) / static_cast<double>(below);
    return {f("You need a fair number from 0 to {}. You draw {} random bits (0 to {}) and draw again if the number is "
              "too large. How many draws do you need on average?",
              below - 1, bits, (1 << bits) - 1),
            x, "draws",
            f("A draw is kept with probability {} / {} = {:.4g}.\nWaiting for a success takes 1 divided by this "
              "probability: {} / {} = {:.4g} draws.",
              below, 1 << bits, 1 / x, 1 << bits, below, x)};
}

// ---------------------------------------------------------------- shuffles and samples

inline Problem reservoir_seat(Random& rng) {
    const int k = static_cast<int>(rng.randint(2, 50)),
              n = k * static_cast<int>(rng.randint(3, 40)) + static_cast<int>(rng.randint(0, 9));
    const bool first = rng.below(2) == 0;
    const double x = 100.0 * k / n;
    return {first ? f("A reservoir keeps {} requests of an endless stream. {:,} requests have passed. How likely is "
                      "it, in percent, that the very FIRST request is still in it?",
                      k, n)
                  : f("A reservoir keeps {} requests of an endless stream. Now request number {:,} arrives. With which "
                      "probability, in percent, does it get a seat?",
                      k, n),
            x, "%",
            f("Everybody has the same chance, the first and the last: k / n = {} / {:,} = {:.4g}%.\n(The new request "
              "draws a number from 1 to {:,}; {} of them are seats.)",
              k, n, x, n, k)};
}

inline Problem short_hash(Random& rng) {
    int bits = 0, groups = 0;
    do {
        bits = static_cast<int>(rng.randint(7, 14));
        groups = static_cast<int>(rng.randint(3, 40)) * 5;
    } while ((1 << bits) % groups == 0 || (1 << bits) < 2 * groups);
    const int size = 1 << bits, whole = size / groups, extra = size % groups;
    const double x = 100.0 / whole;
    return {f("A hash has {} bits. Users are put into {} groups with hash % {}. Some groups are larger than the "
              "others. By how many percent?",
              bits, groups, groups),
            x, "%",
            f("{:,} hash values = {} × {} + {}.\nThe first {} groups get {} values, the others {}: {} / {} is {:.4g}% "
              "more.\nWith a 64-bit hash nobody could measure the difference.",
              size, whole, groups, extra, extra, whole + 1, whole, whole + 1, whole, x)};
}

inline Problem clock_race(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 20)), b = static_cast<int>(rng.randint(2, 20)),
              c = static_cast<int>(rng.randint(2, 20));
    const double x = 100.0 * a / (a + b + c);
    return {f("Three servers have the weights {}, {} and {}. For every key each server calculates −ln(u) / weight with "
              "its own random u, and the smallest value gets the key. How "
              "many percent of the keys go to the server with the weight {} (the first one)?",
              a, b, c, a),
            x, "%",
            f("−ln(u) / w is an exponential waiting time with the rate w: a race of alarm clocks.\nThe first to ring "
              "is clock 1 with probability {} / ({} + {} + {}) = {:.4g}%",
              a, a, b, c, x)};
}

// ---------------------------------------------------------------- Monte Carlo

inline Problem error_of_a_share(Random& rng) {
    const int runs = static_cast<int>(rng.randint(2, 50)) * 200, pct = static_cast<int>(rng.randint(2, 60)),
              hits = runs * pct / 100;
    const double p = static_cast<double>(hits) / runs, x = 100 * std::sqrt(p * (1 - p) / runs);
    return {f("A simulation runs {:,} times, and {:,} runs end with a double payment. How large is the typical error "
              "of this share, in percentage points?",
              runs, hits),
            x, "points",
            f("The share is {} / {} = {:.4g}.\n√({:.4g} × {:.4g} / {}) = {:.4g}, that is {:.4g} percentage points.",
              hits, runs, p, p, 1 - p, runs, x / 100, x)};
}

inline Problem more_digits(Random& rng) {
    const int runs = static_cast<int>(rng.randint(1, 40)) * 500, factor = static_cast<int>(rng.randint(2, 10));
    const double x = static_cast<double>(runs) * factor * factor;
    return {f("You simulate a request {:,} times. The average latency that you get is good to about ±{:g} ms. How many "
              "runs do you need for ±0.5 ms?",
              runs, 0.5 * factor),
            x, "runs",
            f("The error must become {} times smaller. It shrinks with the square root of the number of runs, so you "
              "need {}² = {} times as many:\n{:,} × {} = {:,.0f}",
              factor, factor, factor * factor, runs, factor * factor, x)};
}

// ---------------------------------------------------------------- events in time

inline Problem three_requests(Random& rng) {
    int a2, a3, s1, s2, s3, start2, start3;
    do {
        a2 = static_cast<int>(rng.randint(1, 6));
        a3 = a2 + static_cast<int>(rng.randint(1, 6));
        s1 = static_cast<int>(rng.randint(2, 9));
        s2 = static_cast<int>(rng.randint(1, 9));
        s3 = static_cast<int>(rng.randint(1, 5));
        start2 = std::max(a2, s1);
        start3 = std::max(a3, start2 + s2);
    } while (start3 <= a3 || s1 == a2 || s1 == a3 || start2 + s2 == a3);
    const double x = start3 - a3;
    return {f("One server, first come, first served. Three requests arrive at 0, {} and {} s and need {}, {} and {} s. "
              "Jump from event to event. How long does the third request "
              "wait before it is served?",
              a2, a3, s1, s2, s3),
            x, "s",
            f("Request 1 is done at {} s.\nRequest 2 starts at {} s and is done at {} s.\nRequest 3 arrives at {} s "
              "and starts at {} s: it waits {} s.",
              s1, start2, start2 + s2, a3, start3, start3 - a3)};
}

inline Problem average_over_time(Random& rng) {
    int n1, n2, t1, t2, t3;
    double x, plain;
    do {
        n1 = static_cast<int>(rng.randint(1, 4));
        n2 = n1 + static_cast<int>(rng.randint(2, 9));
        t1 = static_cast<int>(rng.randint(5, 30));
        t2 = static_cast<int>(rng.randint(1, 6));
        t3 = static_cast<int>(rng.randint(2, 12));
        x = static_cast<double>(n1 * t1 + n2 * t2) / (t1 + t2 + t3);
        plain = (n1 + n2) / 3.0;
    } while (std::abs(plain - x) < 0.1 * x);  // the plain average must be clearly wrong
    return {f("In a simulation the number of requests inside is {} for {} s, then {} for {} s, then 0 for {} s. What "
              "is its average over time?",
              n1, t1, n2, t2, t3),
            x, "",
            f("Weight every state by how long it lasts:\n({} × {} + {} × {} + 0 × {}) / ({} + {} + {}) = {} / {} = "
              "{:.4g}\n(The plain average of the three states, {:.3g}, would "
              "be wrong.)",
              n1, t1, n2, t2, t3, t1, t2, t3, n1 * t1 + n2 * t2, t1 + t2 + t3, x, plain)};
}

// ---------------------------------------------------------------- sampling from a model

inline Problem top_p_share(Random& rng) {
    std::vector<int> p(5);
    int need = 0, kept = 0, sum = 0;
    bool good = false;
    while (!good) {
        p[0] = static_cast<int>(rng.randint(28, 60));
        p[1] = static_cast<int>(rng.randint(14, 27));
        p[2] = static_cast<int>(rng.randint(7, 20));
        p[3] = static_cast<int>(rng.randint(3, 12));
        p[4] = 100 - p[0] - p[1] - p[2] - p[3];
        need = static_cast<int>(rng.randint(5, 18)) * 5;
        kept = 0;
        sum = 0;
        while (kept < 5 && sum < need) sum += p[static_cast<std::size_t>(kept++)];
        good = p[4] > 0 && std::is_sorted(p.rbegin(), p.rend()) && kept >= 2 && kept <= 4 && sum != need;
    }
    const double x = 100.0 * p[0] / sum;
    return {f("A model gives five words the probabilities {}%, {}%, {}%, {}% and {}%. You sample with top-p = {:.2f}. "
              "How likely is the FIRST word now, in percent?",
              p[0], p[1], p[2], p[3], p[4], need / 100.0),
            x, "%",
            f("Add up from the top until the sum reaches {}%: {} words are kept, together {}%.\nDivide by what is "
              "kept: {} / {} = {:.4g}%",
              need, kept, sum, p[0], sum, x)};
}

inline Problem draft_accepted(Random& rng) {
    int a, b, c, d, e, g;
    do {
        a = static_cast<int>(rng.randint(1, 16)) * 5;
        b = static_cast<int>(rng.randint(1, 16)) * 5;
        c = 100 - a - b;
        d = static_cast<int>(rng.randint(1, 16)) * 5;
        e = static_cast<int>(rng.randint(1, 16)) * 5;
        g = 100 - d - e;
    } while (c < 5 || g < 5 || (a == d && b == e));
    const int x = std::min(a, d) + std::min(b, e) + std::min(c, g);
    return {f("Speculative decoding: the big model gives three words the probabilities {}%, {}%, {}%, and the draft "
              "gives {}%, {}%, {}%. How often is the proposal of the draft "
              "accepted, in percent?",
              a, b, c, d, e, g),
            static_cast<double>(x), "%",
            f("A word is proposed and accepted with the smaller of its two probabilities:\n{} + {} + {} = {}%.\nThe "
              "other {}% are rejected and filled with what is missing, so the "
              "result is exactly that of the big model.",
              std::min(a, d), std::min(b, e), std::min(c, g), x, 100 - x)};
}

// ---------------------------------------------------------------- jitter

inline Problem waves_without_jitter(Random& rng) {
    const int per_wave = static_cast<int>(rng.randint(1, 20)) * 5, waves = static_cast<int>(rng.randint(5, 60)),
              clients = per_wave * waves;
    const double x = static_cast<double>(clients) * (waves + 1) / 2;
    return {f("{:,} clients lose their connection at the same moment. All use the same waiting times without jitter, "
              "so they always come back together, and the server lets in {} "
              "of them each time. How many tries is that in total?",
              clients, per_wave),
            x, "tries",
            f("The waves have {:,}, {:,}, ..., {} tries: {} waves.\nThe average wave has ({:,} + {}) / 2 = {:g} tries: "
              "{} × {:g} = {:,.0f}",
              clients, clients - per_wave, per_wave, waves, clients, per_wave, (clients + per_wave) / 2.0, waves,
              (clients + per_wave) / 2.0, x),
            0.005};  // so that N²/(2c), without the N/2, is wrong
}

inline Problem wide_enough(Random& rng) {
    const int per_second = static_cast<int>(rng.randint(1, 20)) * 50, window = static_cast<int>(rng.randint(3, 120));
    const i64 clients = static_cast<i64>(per_second) * window;
    int failures = 1;
    double D = 1;
    std::string list = "1";
    while (D < window) {
        D *= 2;
        ++failures;
        list += f(", {:g}", D);
    }
    return {f("{:,} clients want to come back, and the servers accept {:,} per second. After each failure a client "
              "waits a random time between 0 and D, with D = 1, 2, 4, 8, ... "
              "seconds. After how many failures is D wide enough for the whole crowd?",
              clients, per_second),
            static_cast<double>(failures), "failures",
            f("The window must be {:,} / {:,} = {} s wide.\nThe windows are {} s: the last one of these is the first "
              "that is wide enough, after {} failures.",
              clients, per_second, window, list, failures)};
}

inline Problem average_sleep(Random& rng) {
    const int base = static_cast<int>(rng.randint(1, 10)) * 100, k = static_cast<int>(rng.randint(2, 9)),
              cap = static_cast<int>(rng.randint(5, 60));
    const double full = base * std::pow(2, k - 1) / 1000, D = std::min<double>(cap, full);
    return {f("A client uses exponential backoff with full jitter: base {} ms, doubled after every further failure, at "
              "most {} s. How long does it sleep on average after failure "
              "number {}?",
              base, cap, k),
            D / 2, "s",
            f("After failure {} the window is {} ms × 2^{} = {:g} s{}.\nA random time between 0 and {:g} s is half of "
              "it on average: {:.4g} s",
              k, base, k - 1, full, full > cap ? f(", but at most {} s", cap) : "", D, D / 2)};
}

inline std::vector<review::Kind> problems() {
    return {{"randomness#seeds-and-pseudo-random-numbers", "next-number", next_number},
            {"randomness#seeds-and-pseudo-random-numbers", "what-a-seed-does", what_a_seed_does},
            {"randomness#making-any-distribution-from-uniform-numbers", "which-piece", which_piece},
            {"randomness#making-any-distribution-from-uniform-numbers", "waiting-time-from-u", waiting_time_from_u},
            {"randomness#making-any-distribution-from-uniform-numbers", "early-refresh", early_refresh},
            {"randomness#making-any-distribution-from-uniform-numbers", "draws-needed", draws_needed},
            {"randomness#shuffles-and-fair-samples", "reservoir-seat", reservoir_seat},
            {"randomness#shuffles-and-fair-samples", "short-hash", short_hash},
            {"randomness#shuffles-and-fair-samples", "clock-race", clock_race},
            {"randomness#monte-carlo", "error-of-a-share", error_of_a_share},
            {"randomness#monte-carlo", "more-digits", more_digits},
            {"randomness#simulating-events-in-time", "three-requests", three_requests},
            {"randomness#simulating-events-in-time", "average-over-time", average_over_time},
            {"randomness#sampling-from-a-model", "top-p-share", top_p_share},
            {"randomness#sampling-from-a-model", "draft-accepted", draft_accepted},
            {"randomness#jitter", "waves-without-jitter", waves_without_jitter},
            {"randomness#jitter", "wide-enough", wide_enough},
            {"randomness#jitter", "average-sleep", average_sleep}};
}

}  // namespace randomness
