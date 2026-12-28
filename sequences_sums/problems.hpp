#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "review/problem.hpp"
#include "sequences_sums/sums.hpp"

namespace sequences_sums {

using review::Problem;

/// Small whole numbers must be exact: here an error of 1 is the typical mistake.
constexpr double EXACT = 1e-4;

/// "7, 12, 9": a list inside a sentence.
inline std::string listed(const List& v) {
    std::string s;
    for (const double x : v) s += (s.empty() ? "" : ", ") + f("{:g}", x);
    return s;
}

// ---------------------------------------------------------------- 1 + 2 + ... + n

inline Problem offset_export(Random& rng) {
    const int size = static_cast<int>(rng.choice(std::vector<int>{10, 20, 25, 50, 100})),
              pages = static_cast<int>(rng.randint(8, 60)) * 10;
    const int rows = size * pages;
    const double x = arithmetic_sum(size, rows, pages);
    return {f("A client reads a table of {:,} rows in pages of {} rows with OFFSET. For each page the database reads "
              "all rows from the first one up to the end of the page. How many rows does it read "
              "for the whole table?",
              rows, size),
            x, "rows",
            f("There are {:,} / {} = {} pages. The first one reads {} rows, the last one {:,}.\nHow many, times the "
              "average of the first and the last: {} × ({} + {:,}) / 2 = {:,.0f} rows.\n"
              "That is {:.0f} times the table.",
              rows, size, pages, size, rows, pages, size, rows, x, x / rows)};
}

inline Problem herd_of_clients(Random& rng) {
    const int accepted = static_cast<int>(rng.randint(2, 20)), rounds = static_cast<int>(rng.randint(6, 40)),
              clients = accepted * rounds;
    const double x = arithmetic_sum(clients, accepted, rounds);
    return {f("{} clients lose their connection. In every round all waiting clients call at the same time, and the "
              "server accepts {} of them. How many calls does it get until everybody is connected?",
              clients, accepted),
            x, "calls",
            f("The rounds have {}, {}, {}, ..., {} calls: {} rounds.\nHow many, times the average of the first and the "
              "last: {} × ({} + {}) / 2 = {:,.0f}",
              clients, clients - accepted, clients - 2 * accepted, accepted, rounds, rounds, clients, accepted, x)};
}

inline Problem records_repeated(Random& rng) {
    const int k = static_cast<int>(rng.randint(4, 60));
    return {f("A consumer saves its position after every {} records. It crashes when 1, 2, ... or {} records are not "
              "saved yet, each with the same probability. How many records does it process twice, on average?",
              k, k),
            (k + 1) / 2.0, "records",
            f("The average of 1, 2, ..., {} is the middle between the first and the last:\n(1 + {}) / 2 = {:g}", k, k,
              (k + 1) / 2.0),
            0.005};
}

// ---------------------------------------------------------------- geometric sums

inline Problem calls_with_retries(Random& rng) {
    const int pct = static_cast<int>(rng.randint(4, 14)) * 5, tries = static_cast<int>(rng.randint(2, 5));
    const double p = pct / 100.0, x = geometric_sum(1000, p, tries), missing = 1000 * std::pow(p, tries);
    return {f("{}% of all calls to a service fail. Every client tries at most {} times. How many calls arrive for 1000 "
              "requests, on average?",
              pct, tries),
            x, "calls",
            f("The first try sends 1000 calls, and every further try sends {:g} times as many as the one before "
              "it.\n(first − first missing) / (1 − ratio) = (1000 − {:.6g}) / (1 − {:g}) = {:.5g}",
              p, missing, p, x),
            0.001};
}

inline Problem waits_that_double(Random& rng) {
    const int first = static_cast<int>(rng.choice(std::vector<int>{1, 2, 5, 10, 20, 50, 100})),
              waits = static_cast<int>(rng.randint(4, 8));
    const double x = geometric_sum(first, 2, waits), missing = first * std::pow(2, waits);
    return {f("A client waits {} ms before its first retry and doubles the wait every time. How long do {} waits take "
              "together?",
              first, waits),
            x, "ms",
            f("The list is {}, {}, {}, ... with {} numbers. The first one that is missing is {} × 2^{} = "
              "{:,.0f}.\n(first missing − first) / (ratio − 1) = ({:,.0f} − {}) / 1 = {:,.0f} ms",
              first, 2 * first, 4 * first, waits, first, waits, missing, missing, first, x),
            0.002};  // tight enough to notice a forgotten "minus the first"
}

inline Problem loop_of_queries(Random& rng) {
    const int g100 = static_cast<int>(rng.randint(2, 48)) * 2;
    const double g = g100 / 100.0, x = endless_sum(1, g);
    return {f("A program repairs its cache with a query, and each query causes {:g} new queries on average. How many "
              "queries come from one query in the end, on average, the first one included?",
              g),
            x, "queries",
            f("1 + {:g} + {:g}² + ... is a geometric sum without an end. The ratio is below 1, so it has a limit:\n1 / "
              "(1 − {:g}) = {:.4g}",
              g, g, g, x)};
}

inline Problem last_level(Random& rng) {
    const int factor = static_cast<int>(rng.randint(2, 24));
    const double x = 100 * (1 - 1.0 / factor);
    return {f("A storage engine has many levels. Every level is {} times as large as the level above it. Which share "
              "of all data is in the last level?",
              factor),
            x, "%",
            f("Seen from the last level, the sizes are 1, 1/{}, 1/{}², ... Together 1 / (1 − 1/{}) = {:.4g}.\nThe last "
              "level is 1 of that: 1 / {:.4g} = {:.4g}%",
              factor, factor, factor, endless_sum(1, 1.0 / factor), endless_sum(1, 1.0 / factor), x)};
}

inline Problem tokens_per_pass(Random& rng) {
    const int pct = static_cast<int>(rng.randint(12, 19)) * 5, guesses = static_cast<int>(rng.randint(2, 8));
    const double a = pct / 100.0, x = geometric_sum(1, a, guesses + 1);
    return {f("A small model guesses {} tokens, and a large model checks them in one pass. Each guess is right with "
              "probability {}%. The pass gives all tokens up to the first wrong guess, plus one of its own. "
              "How many tokens is that on average?",
              guesses, pct),
            x, "tokens",
            f("Token 1 always comes. Token 2 needs one right guess ({:g}), token 3 two of them ({:g}²), and so on up "
              "to {:g}^{}.\n(1 − {:g}^{}) / (1 − {:g}) = {:.4g}",
              a, a, a, guesses, a, guesses + 1, a, x),
            0.003};
}

// ---------------------------------------------------------------- harmonic sums

inline Problem share_of_the_top(Random& rng) {
    const int k = static_cast<int>(rng.choice(std::vector<int>{100, 200, 500, 1000, 2000, 5000})),
              e = static_cast<int>(rng.randint(5, 9));
    const double n = std::pow(10, e), top = harmonic_shortcut(k), all = harmonic_shortcut(n), x = 100 * top / all;
    return {f("A catalogue has 10^{} products. The product with rank k gets 1/k of the views of the best one. A cache "
              "holds the best {:,} products. Which share of all views can it answer?",
              e, k),
            x, "%",
            f("Add up the weights: 1 + 1/2 + ... + 1/n ≈ ln n + 0.577.\nIn the cache: ln {:,} + 0.577 = {:.2f}. All "
              "products: ln 10^{} + 0.577 = {:.2f}.\n{:.2f} / {:.2f} = {:.3g}%",
              k, top, e, all, top, all, x)};
}

inline Problem moves_of_a_key(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 60)) * 50;
    const double x = harmonic(n) - 1;
    return {f("A cluster grows from 1 bucket to {:,} buckets, one at a time. When bucket number k comes, a key moves "
              "into it with probability 1/k. How often does a key move, on average?",
              n),
            x, "times",
            f("Add up the probabilities: 1/2 + 1/3 + ... + 1/{}.\nThat is the harmonic number without its first term: "
              "ln {} + 0.577 − 1 = {:.3g}",
              n, n, harmonic_shortcut(n) - 1)};
}

// ---------------------------------------------------------------- recurrences

inline Problem long_run(Random& rng) {
    const int pct = static_cast<int>(rng.choice(std::vector<int>{5, 10, 20, 25, 40, 50})),
              fresh = static_cast<int>(rng.randint(2, 40)) * 50;
    const double x = fresh / (pct / 100.0);
    return {f("Every hour {}% of the entries of a table expire, and {:,} new ones are added. How many entries does the "
              "table have in the long run?",
              pct, fresh),
            x, "entries",
            f("In the steady state nothing changes: x = {:g}x + {:,}.\nSo {:g}x = {:,}, and x = {:,.0f}. There the "
              "table loses exactly as many entries as it gets.",
              1 - pct / 100.0, fresh, pct / 100.0, fresh, x)};
}

inline Problem three_steps(Random& rng) {
    const double keep = static_cast<double>(rng.choice(std::vector<int>{5, 6, 7, 8, 9, 11, 12})) / 10;
    const int add = static_cast<int>(rng.randint(1, 20)) * 10, start = static_cast<int>(rng.randint(0, 10)) * 100;
    const List x = iterate(start, 3, [&](double v) { return keep * v + add; });
    return {f("The next value is {:g} times the last value plus {}. The first value is {}. What is the value after "
              "three steps?",
              keep, add, start),
            x[3], "",
            f("{:g} × {:g} + {} = {:g}\n{:g} × {:g} + {} = {:g}\n{:g} × {:g} + {} = {:g}", keep, x[0], add, x[1], keep,
              x[1], add, x[2], keep, x[2], add, x[3])};
}

inline Problem which_rule_settles(Random& rng) {
    const double small = static_cast<double>(rng.randint(3, 9)) / 10 * (rng.below(2) ? 1 : -1),
                 large = 1 + static_cast<double>(rng.randint(1, 5)) / 10;
    const int add = static_cast<int>(rng.randint(2, 30));
    const std::string size = f("{:g}", std::abs(small)), factor = (small < 0 ? "−" : "") + size,
                      below = (small < 0 ? "1 + " : "1 − ") + size;
    const std::string way = small < 0 ? ", jumping from side to side" : "";
    return {f("Four loops start at 100 and repeat one rule for ever. Which one settles at a fixed value?"),
            0,
            "",
            f("Every step multiplies the distance to the fixed point by the factor in front of x. It shrinks only if "
              "the factor lies between −1 and 1.\n{} does: the loop settles at {} / ({}) = {:.4g}{}. "
              "A factor of 1 adds {} for ever, and the other two factors make the distance larger.",
              factor, add, below, add / (1 - small), way, add),
            0.02,
            {f("x = {}x + {}", factor, add), f("x = {:g}x + {}", large, add), f("x = x + {}", add),
             f("x = −{:g}x + {}", large, add)}};
}

// ---------------------------------------------------------------- differences and running totals

inline Problem window_from_totals(Random& rng) {
    List x;
    for (int i = 0; i < 7; ++i) x.push_back(static_cast<double>(rng.randint(1, 30)));
    const List p = running_total(x);
    const auto from = static_cast<std::size_t>(rng.randint(2, 4)), to = static_cast<std::size_t>(rng.randint(5, 7));
    const List shown(p.begin() + 1, p.end());
    const double y = p[to] - p[from - 1];
    return {f("The running total of the orders after hour 1, 2, ..., 7 is {}. How many orders came in the hours {} to "
              "{}, both included?",
              listed(shown), from, to),
            y, "orders",
            f("Take the total after hour {} and subtract everything before hour {}, that is the total after hour "
              "{}:\n{:g} − {:g} = {:g}",
              to, from, from - 1, p[to], p[from - 1], y),
            EXACT};
}

inline Problem counter_after_restart(Random& rng) {
    List c = {static_cast<double>(rng.randint(10, 90)) * 10};
    const int restart = static_cast<int>(rng.randint(1, 3));
    for (int i = 1; i < 5; ++i)
        c.push_back(i == restart ? static_cast<double>(rng.randint(1, 9)) * 10
                                 : c.back() + static_cast<double>(rng.randint(1, 12)) * 10);
    const double x = increase(c);
    std::string steps;
    for (std::size_t i = 1; i < c.size(); ++i)
        steps += (i > 1 ? " + " : "") + f("{:g}", c[i] >= c[i - 1] ? c[i] - c[i - 1] : c[i]);
    return {f("A counter of requests only goes up, but it starts again at 0 when the process restarts. Five readings: "
              "{}. How many requests came in between the first and the last reading, at least?",
              listed(c)),
            x, "requests",
            f("Add the differences of neighbours. At the fall from {:g} to {:g} the process restarted, so count "
              "{:g}:\n{} = {:g}",
              c[static_cast<std::size_t>(restart) - 1], c[static_cast<std::size_t>(restart)],
              c[static_cast<std::size_t>(restart)], steps, x),
            EXACT};
}

inline Problem second_difference(Random& rng) {
    const int step = static_cast<int>(rng.randint(5, 60)),
              late = static_cast<int>(rng.randint(1, 4)) * (rng.below(2) ? 1 : -1);
    const double start = static_cast<double>(rng.randint(100, 999));
    const List t = {start, start + step, start + 2 * step, start + 3 * step + late}, d = differences(t),
               dd = differences(d);
    return {f("A database stores times as differences of differences. The times (in seconds) are {}. What does it "
              "store for the last one?",
              listed(t)),
            dd.back(), "s",
            f("Differences: {}. Their differences: {}.\nA regular clock gives zeros. The last time came {} s {}.",
              listed(d), listed(dd), std::abs(late), late > 0 ? "late" : "early")};
}

// ---------------------------------------------------------------- monotone sequences and limits

inline Problem watermark_now(Random& rng) {
    const int wait = static_cast<int>(rng.randint(2, 15));
    List t;
    double now = static_cast<double>(rng.randint(20, 60));
    for (int i = 0; i < 6; ++i) {
        t.push_back(now + static_cast<double>(rng.randint(-9, 9)));
        now += static_cast<double>(rng.randint(1, 6));
    }
    const double newest = largest_so_far(t).back();
    return {f("Events arrive with these times (in seconds): {}. A job waits {} seconds for late events. What is its "
              "watermark after the last one?",
              listed(t), wait),
            newest - wait, "s",
            f("The watermark is the newest time so far minus the waiting time. An older event that arrives later does "
              "not change it:\n{:g} − {} = {:g}",
              newest, wait, newest - wait),
            EXACT};
}

inline Problem changes_taken(Random& rng) {
    List v;
    for (int i = 1; i <= 7; ++i) v.push_back(i);
    rng.shuffle(v);
    const List top = largest_so_far(v);
    List taken;
    for (std::size_t i = 0; i < v.size(); ++i)
        if (i == 0 || v[i] > top[i - 1]) taken.push_back(v[i]);
    return {f("A cache takes a change only if its version is larger than every version that it has seen. Changes "
              "arrive with the versions {}. How many of them does it take?",
              listed(v)),
            static_cast<double>(taken.size()), "",
            f("The largest version so far is {}.\nA change is taken when this number grows (the first one always "
              "counts): {}. That makes {}.",
              listed(top), listed(taken), taken.size())};
}

inline Problem missing_messages(Random& rng) {
    const int last = static_cast<int>(rng.randint(20, 900)), gap = static_cast<int>(rng.randint(1, 25));
    return {f("The messages of a chat are numbered without gaps. A phone has received all messages up to number {}, "
              "and now number {} arrives. How many messages are missing in between?",
              last, last + gap + 1),
            static_cast<double>(gap), "messages",
            f("The first missing one is {}, the last missing one is {}.\n{} − {} − 1 = {}", last + 1, last + gap,
              last + gap + 1, last, gap)};
}

inline Problem highest_speed(Random& rng) {
    const int pct = static_cast<int>(rng.randint(1, 25)), n = static_cast<int>(rng.randint(2, 40)) * 5;
    const double s = pct / 100.0, now = n / (1 + s * (n - 1)), x = 1 / s;
    return {
        f("{}% of the work can only be done by one server at a time. Then n servers are n / (1 + {:g}(n − 1)) times as "
          "fast as one. With {} servers that is {:.3g} times. How many times as fast can it become with more and more "
          "servers?",
          pct, s, n, now),
        x, "times",
        f("Divide the top and the bottom by n: 1 / (1/n + {:g}(1 − 1/n)).\nFor a huge n the two terms 1/n disappear, "
          "and 1 / {:g} = {:.4g} is left.",
          s, s, x),
        0.005};
}

inline std::vector<review::Kind> problems() {
    return {{"sequences_sums#adding-1--2----n", "offset-export", offset_export},
            {"sequences_sums#adding-1--2----n", "herd-of-clients", herd_of_clients},
            {"sequences_sums#adding-1--2----n", "records-repeated", records_repeated},
            {"sequences_sums#geometric-sums", "calls-with-retries", calls_with_retries},
            {"sequences_sums#geometric-sums", "waits-that-double", waits_that_double},
            {"sequences_sums#geometric-sums", "loop-of-queries", loop_of_queries},
            {"sequences_sums#geometric-sums", "last-level", last_level},
            {"sequences_sums#geometric-sums", "tokens-per-pass", tokens_per_pass},
            {"sequences_sums#harmonic-sums", "share-of-the-top", share_of_the_top},
            {"sequences_sums#harmonic-sums", "moves-of-a-key", moves_of_a_key},
            {"sequences_sums#recurrences-and-fixed-points", "long-run", long_run},
            {"sequences_sums#recurrences-and-fixed-points", "three-steps", three_steps},
            {"sequences_sums#recurrences-and-fixed-points", "which-rule-settles", which_rule_settles},
            {"sequences_sums#differences-and-running-totals", "window-from-totals", window_from_totals},
            {"sequences_sums#differences-and-running-totals", "counter-after-restart", counter_after_restart},
            {"sequences_sums#differences-and-running-totals", "second-difference", second_difference},
            {"sequences_sums#monotone-sequences-and-limits", "watermark-now", watermark_now},
            {"sequences_sums#monotone-sequences-and-limits", "changes-taken", changes_taken},
            {"sequences_sums#monotone-sequences-and-limits", "missing-messages", missing_messages},
            {"sequences_sums#monotone-sequences-and-limits", "highest-speed", highest_speed}};
}

}  // namespace sequences_sums
