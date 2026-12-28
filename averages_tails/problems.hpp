#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "review/problem.hpp"

namespace averages_tails {

using namespace lab;
using review::Problem;

inline Problem diluted_luck(Random& rng) {
    const int start = static_cast<int>(rng.randint(2, 20)) * 10,
              extra = static_cast<int>(rng.randint(3, 3 + static_cast<int>(std::sqrt(start)))),
              rest = static_cast<int>(rng.randint(10, 90)) * 100;
    const int first = start / 2 + extra, all = start + rest;
    const double x = 2.0 * extra;
    return {
        f("A load balancer sends each request to server A or server B at random. After {} requests, A has {} and B has "
          "{}. The next {:,} requests are ordinary. About how many requests is A ahead of B then?",
          start, first, start - first, rest),
        x, "requests",
        f("Luck is not paid back: of the next {:,} requests each server gets about half, {:,}. So A stays {} requests "
          "ahead.\nBut among {:,} requests this lead hardly counts: A has {:.2f}% of them, after {:.0f}% at the start.",
          rest, rest / 2, 2 * extra, all, 100.0 * (first + rest / 2.0) / all, 100.0 * first / start)};
}

inline Problem ten_heads(Random& rng) {
    if (rng.below(2) == 0)
        return {"A fair coin has just shown ten heads in a row. What do you expect for the next 1,000 tosses?",
                0,
                "",
                "The coin has no memory. The share of heads still moves towards 50%, because ten extra heads hardly "
                "count among 1,010 tosses.",
                0.02,
                {"About 500 heads: the ten extra heads are not paid back.", "About 495 heads: tails has to catch up.",
                 "About 510 heads: the coin likes heads.", "Exactly 500 heads."}};
    return {
        "You ask a model the same question 1,000 times, each time with the same input and settings, so it always gives "
        "the same answer. How many independent results is that?",
        0,
        "",
        "The formula σ/√n needs independent results. Copies of one result cancel nothing: the score is 0% or 100%, "
        "whatever the truth is.",
        0.02,
        {"One.", "1,000.", "About 32, the root of 1,000.", "500."}};
}

inline Problem score_error(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 40)) * 50, pct = static_cast<int>(rng.randint(5, 95));
    const double p = pct / 100.0, x = 100 * std::sqrt(p * (1 - p) / n);
    return {f("A model answers {}% of {:,} independent questions right. How large is the standard error of this score, "
              "in percentage points?",
              pct, n),
            x, "points",
            f("√(p(1 − p)/n) = √({:.2f} × {:.2f} / {:,}) = √{:.4g} = {:.4g}\nThat is {:.3g} percentage points. The "
              "true score is very probably within {} ± {:.2g} points.",
              p, 1 - p, n, p * (1 - p) / n, x / 100, x, pct, 2 * x)};
}

inline Problem mean_error(Random& rng) {
    const int root = static_cast<int>(rng.randint(3, 40)), mean = static_cast<int>(rng.randint(5, 40)) * 10,
              sd = static_cast<int>(rng.randint(2, 60)) * 5;
    const int n = root * root;
    const double x = sd / static_cast<double>(root);
    return {f("You measure {:,} independent requests. Their average is {} ms and their standard deviation is {} ms. "
              "What is the standard error of the average?",
              n, mean, sd),
            x, "ms",
            f("Divide by the root of the number of values, not by the number:\n{} / √{:,} = {} / {} = {:.4g} ms", sd, n,
              sd, root, x)};
}

inline Problem how_many_samples(Random& rng) {
    const int pct = static_cast<int>(rng.randint(1, 10)) * 5, tenths = static_cast<int>(rng.randint(5, 50));
    const double p = pct / 100.0, m = tenths / 1000.0, exact = 4 * p * (1 - p) / (m * m), x = std::ceil(exact - 1e-6);
    return {f("You want to measure a share of about {}%. Two standard errors should be {:.1f} percentage points. How "
              "many independent samples do you need?",
              pct, tenths / 10.0),
            x, "samples",
            f("One standard error is {:.4g}. Solve √(p(1 − p)/n) = {:.4g} for n:\nn = {:.2f} × {:.2f} / {:.4g}² = "
              "{:,.1f}, so {:,.0f}\n(Without knowing the share, 1/margin² = {:,.0f} is always enough.)",
              m / 2, m / 2, p, 1 - p, m / 2, exact, x, std::ceil(1 / (m * m) - 1e-6))};
}

inline Problem noise_or_bug(Random& rng) {
    const int pct = static_cast<int>(rng.randint(5, 50)), n = static_cast<int>(rng.randint(2, 50)) * 200,
              z10 = static_cast<int>(rng.randint(5, 90));
    const double p = pct / 100.0, se = std::sqrt(p * (1 - p) / n),
                 seen = std::round((p + z10 / 10.0 * se) * 10000) / 100, x = (seen / 100 - p) / se;
    return {f("A formula says that {}% of all runs succeed. A simulation with {:,} independent runs finds {:.2f}%. How "
              "many standard errors is that away from the formula?",
              pct, n, seen),
            x, "",
            f("Standard error: √({:.2f} × {:.2f} / {:,}) = {:.4g}, that is {:.3g} points.\nThe gap is {:.2f} points: "
              "{:.2f} / {:.3g} = {:.3g} standard errors.\n{}",
              p, 1 - p, n, se, 100 * se, seen - pct, seen - pct, 100 * se, x,
              x < 2   ? "That is ordinary noise."
              : x < 4 ? "That is unusual. Run it again with another seed and more runs."
                      : "Chance almost never does this. Look for a bug."),
            0.03};
}

inline Problem rare_events(Random& rng) {
    const int per = static_cast<int>(rng.randint(2, 50)) * 100, error = static_cast<int>(rng.randint(2, 20));
    const double events = 10000.0 / (error * error), x = std::ceil(events * per - 1e-6);
    return {f("About 1 of {:,} requests fails. You want to know this rate with a standard error of {}% OF THE RATE (a "
              "relative error). How many requests must you look at?",
              per, error),
            x, "requests",
            f("For rare things, count the events: the relative error is about 1/√(events seen).\n1/√events = {:.2f} "
              "needs {:.4g} events.\nOne in {:,} requests is an event: {:.4g} × {:,} = {:,.0f} requests.",
              error / 100.0, events, per, events, per, x)};
}

inline Problem average_too_high(Random& rng) {
    // The bell curve must fit: at least 355 · skewness² = 1,420 values, and not 3 standard errors out, where it fails
    // first.
    const int root = static_cast<int>(rng.randint(40, 80)), se = static_cast<int>(rng.randint(1, 6)), sd = se * root,
              mean = (sd / 10 + static_cast<int>(rng.randint(0, sd / 20))) * 10,
              z = static_cast<int>(rng.randint(1, 2));
    const double x = z == 1 ? 15.87 : 2.275;
    return {
        f("Response times are lopsided (skewness 2), with mean {} ms and standard deviation {} ms. You average {:,} "
          "independent requests, enough for a bell curve. About how often is the average above {} ms? (A bell curve is "
          "more than 1 or 2 standard deviations above its mean in 16% or 2.3% of all cases.)",
          mean, sd, root * root, mean + z * se),
        x, "%",
        f("The standard error is {} / √{:,} = {} ms.\n{} ms is {} / {} = {} standard error{} above the mean.\nAverages "
          "of many independent values follow a bell curve, although single response times don't: {}%.",
          sd, root * root, se, mean + z * se, z * se, se, z, z == 1 ? "" : "s", z == 1 ? "16" : "2.3"),
        0.05};
}

inline Problem lopsidedness(Random& rng) {
    const int root = static_cast<int>(rng.randint(2, 30)), tenths = static_cast<int>(rng.randint(10, 180));
    const double g = tenths / 10.0, x = g / root;
    return {f("The revenue per user has a skewness of {:.1f} (it is very lopsided). What is the skewness of the "
              "average over {:,} independent users?",
              g, root * root),
            x, "",
            f("The skewness of an average shrinks like the standard error: γ/√n = {:.1f} / √{:,} = {:.1f} / {} = "
              "{:.4g}.\nAt 0 the shape is symmetric, like a bell curve.",
              g, root * root, g, root, x)};
}

inline Problem markov_limit(Random& rng) {
    const int mean = static_cast<int>(rng.randint(1, 40)) * 5, factor = static_cast<int>(rng.randint(3, 40));
    const double x = 100.0 / factor;
    return {
        f("The average response time of a service is {} ms. You know nothing else. At most what percentage of the "
          "requests can take {:,} ms or longer?",
          mean, mean * factor),
        x, "%",
        f("Response times are never negative, so Markov's inequality holds.\n{:,} ms is {} times the average, so at "
          "most 1/{} = {:.4g}% of the requests take that long.\n(More would use up more than the whole average.)",
          mean * factor, factor, factor, x)};
}

inline Problem smallest_of_rows(Random& rng) {
    const int pct = static_cast<int>(rng.randint(10, 50)), rows = static_cast<int>(rng.randint(2, 7));
    const double q = pct / 100.0, x = 100 * std::pow(q, rows);
    return {f("One row of a sketch gives an answer that is far too high with probability {}%. The sketch has {} "
              "independent rows and returns the smallest of their answers. How likely is it that this answer is far "
              "too high?",
              pct, rows),
            x, "%",
            f("The smallest answer is bad only if all {} rows are bad. They are independent, so multiply:\n{:.2f}^{} = "
              "{:.3g}, that is {:.3g}%.",
              rows, q, rows, x / 100, x)};
}

inline Problem hoeffding_guarantee(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 60)) * 100, points = static_cast<int>(rng.randint(3, 10));
    const double t = points / 100.0, power = 2 * n * t * t, x = 2 * std::exp(-power);
    if (x > 0.5 || x < 1e-6) return hoeffding_guarantee(rng);  // promises nothing, or too small to type
    return {
        f("An eval has {:,} independent questions with scores between 0 and 1. Hoeffding's inequality: the average is "
          "off by t or more with probability at most 2·e^(−2·n·t²). What does it guarantee for an error of {} points "
          "or more? (Type an expression like 2*exp(-3).)",
          n, points),
        x, "", f("2 · n · t² = 2 × {:,} × {:.2f}² = {:.4g}\n2 · e^(−{:.4g}) = {:.3g}", n, t, power, power, x), 0.03};
}

inline Problem samples_for_a_guarantee(Random& rng) {
    const int points = static_cast<int>(rng.randint(1, 8)),
              one_in = static_cast<int>(std::pow(10, rng.randint(1, 6))) * static_cast<int>(rng.randint(1, 5));
    const double t = points / 100.0, exact = std::log(2.0 * one_in) / (2 * t * t), x = std::ceil(exact - 1e-6);
    return {
        f("A share should be off by {} percentage point{} or more in at most 1 of {:,} cases. How many samples "
          "does Hoeffding's inequality ask for? (Solve 2·e^(−2·n·t²) = 1/{:,}.)",
          points, points == 1 ? "" : "s", one_in, one_in),
        x, "samples",
        f("2·n·t² = ln(2 × {:,}) = {:.4g}\nn = {:.4g} / (2 × {:.2f}²) = {:,.1f}, so {:,.0f}\n(Being more certain is "
          "cheap: ten times fewer misses cost only ln(10)/(2t²) = {:,.0f} more samples.)",
          one_in, std::log(2.0 * one_in), std::log(2.0 * one_in), t, exact, x, std::log(10.0) / (2 * t * t))};
}

inline Problem add_the_buckets(Random& rng) {
    const std::vector<int> edges = {10, 50, 200, 1000};
    std::vector<int> a(4), b(4), both(4);
    int all = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        a[i] = static_cast<int>(rng.randint(i == 3 ? 0 : 2, i == 0 ? 90 : 30 - 8 * static_cast<int>(i)));
        b[i] = static_cast<int>(rng.randint(i == 3 ? 0 : 2, i == 0 ? 30 : 60 - 15 * static_cast<int>(i)));
        all += both[i] = a[i] + b[i];
    }
    const double place = std::ceil(0.9 * all - 1e-9);
    int seen = 0;
    std::size_t i = 0;
    std::string steps;
    while (true) {
        seen += both[i];
        steps += f("up to {} ms: {}\n", edges[i], seen);
        if (seen >= place) break;
        ++i;
    }
    const auto list = [](const std::vector<int>& v) { return f("{}, {}, {}, {}", v[0], v[1], v[2], v[3]); };
    return {f("Two servers count their requests in the buckets \"up to 10 ms\", \"11 to 50\", \"51 to 200\", \"201 to "
              "1000\". Server A: {}. Server B: {}. In which bucket is the p90 of all requests? Type its upper edge.",
              list(a), list(b)),
            static_cast<double>(edges[i]), "ms",
            f("Add the buckets: {}. Together {} requests, so the p90 is number {:.0f} (90%, rounded up).\nCount until "
              "you reach it:\n{}So the p90 is at most {} ms. The p90s of the single servers are not needed.",
              list(both), all, place, steps, edges[i])};
}

inline Problem late_calls(Random& rng) {
    const int steps = static_cast<int>(rng.randint(3, 20)), tenths = static_cast<int>(rng.randint(1, 20));
    const double total = tenths / 10.0, x = total / steps;
    return {f("A request visits {} services one after the other. At most {:.1f}% of all requests may take longer than "
              "the sum of the {} time budgets. In what percentage of its calls may each service exceed its own budget, "
              "so that this holds "
              "even if the services influence each other?",
              steps, total, steps),
            x, "%",
            f("A request that is over the total is over the budget of at least one service. Shares of late calls add "
              "up at most:\n{:.1f}% / {} = {:.4g}%. Each service keeps its budget at the p{:.6g}.",
              total, steps, x, 100 - x)};
}

inline Problem two_p99s(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 20)) * 10, b = a + static_cast<int>(rng.randint(5, 60)) * 10;
    return {f("Server A reports a p99 of {} ms, server B a p99 of {} ms. Both handled the same number of requests. "
              "What is the p99 of all requests together?",
              a, b),
            0,
            "",
            f("On both servers at least 99% of the requests take at most {} ms, so the common p99 is not above {} ms; "
              "in the same way it is not below {} ms. More can't be known: different requests lead to the same two "
              "reports.\nAdd the "
              "histograms of the servers instead.",
              b, b, a),
            0.02,
            {f("Somewhere between {} and {} ms. The two numbers don't say where.", a, b),
             f("{} ms, the average.", (a + b) / 2), f("{} ms, the larger one.", b), f("{} ms, the sum.", a + b)}};
}

inline std::vector<review::Kind> problems() {
    return {{"averages_tails#the-law-of-large-numbers", "diluted-luck", diluted_luck},
            {"averages_tails#the-law-of-large-numbers", "ten-heads", ten_heads},
            {"averages_tails#the-standard-error", "score-error", score_error},
            {"averages_tails#the-standard-error", "mean-error", mean_error},
            {"averages_tails#the-standard-error", "how-many-samples", how_many_samples},
            {"averages_tails#the-standard-error", "noise-or-bug", noise_or_bug},
            {"averages_tails#the-standard-error", "rare-events", rare_events},
            {"averages_tails#the-central-limit-theorem", "average-too-high", average_too_high},
            {"averages_tails#the-central-limit-theorem", "lopsidedness", lopsidedness},
            {"averages_tails#guarantees-without-knowing-the-shape", "markov-limit", markov_limit},
            {"averages_tails#guarantees-without-knowing-the-shape", "smallest-of-rows", smallest_of_rows},
            {"averages_tails#exponentially-small-tails", "hoeffding-guarantee", hoeffding_guarantee},
            {"averages_tails#exponentially-small-tails", "samples-for-a-guarantee", samples_for_a_guarantee},
            {"averages_tails#percentiles-and-tail-latency", "add-the-buckets", add_the_buckets},
            {"averages_tails#percentiles-and-tail-latency", "late-calls", late_calls},
            {"averages_tails#percentiles-and-tail-latency", "two-p99s", two_p99s}};
}

}  // namespace averages_tails
