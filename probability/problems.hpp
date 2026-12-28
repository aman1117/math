#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "probability/chance.hpp"
#include "review/problem.hpp"

namespace probability {

using namespace lab;
using review::Problem;

// ---------------------------------------------------------------- counting equally likely outcomes

inline Problem server_added(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 20));
    const std::string what = rng.choice(std::vector<std::string>{"cache server", "queue partition", "database shard"});
    const double x = 100.0 / (n + 1);
    return {f("You have {} {}s, and a key lives on number hash mod {}. You add one {} and use hash mod {} from now on. "
              "What share of the keys is still in the right place, in %?",
              n, what, n, what, n + 1),
            x, "%",
            f("Look at {} × {} = {} consecutive hash values. Every pair (old number, new number) turns up exactly "
              "once.\nThe key stays if both numbers are equal. That happens for {} of them.\n"
              "{} / {} = 1 / {} = {:.4g}%. All other keys have to move.",
              n, n + 1, n * (n + 1), n, n, n * (n + 1), n + 1, x)};
}

inline Problem crosses_the_border(Random& rng) {
    const int cell = rng.choice(std::vector<int>{200, 250, 400, 500, 800, 1000}),
              step = static_cast<int>(rng.randint(2, 12)) * 5;
    const double x = 100.0 * step / cell;
    return {f("A map is cut into strips that are {} m wide. A car drives straight across them and sends its position "
              "every {} m. How often does a new position lie in another strip than the one before, in %?",
              cell, step),
            x, "%",
            f("Every position inside a strip is equally likely. The next step crosses the border only from the last {} "
              "m of the strip.\nCompare lengths instead of counts: {} / {} = {:.4g}%",
              step, step, cell, x)};
}

// ---------------------------------------------------------------- not, or, and

inline Problem broken_hours(Random& rng) {
    const int total = rng.choice(std::vector<int>{500, 1000, 2000}), a = static_cast<int>(rng.randint(12, 60)),
              b = static_cast<int>(rng.randint(12, 60));
    const int both = static_cast<int>(rng.randint(9, std::min(a, b) - 1)), x = a + b - both;
    return {f("In the last {:,} hours service A was down for {} hours and service B for {} hours. In {} of these hours "
              "both were down at the same time. A page needs both services. For how many hours was the page broken?",
              total, a, b, both),
            static_cast<double>(x), "hours",
            f("The page is broken when A or B is down.\n{} + {} counts the {} common hours twice, so subtract them "
              "once: {} + {} − {} = {}",
              a, b, both, a, b, both, x)};
}

inline Problem risk_per_test(Random& rng) {
    const int tests = static_cast<int>(rng.randint(3, 60)), total = rng.choice(std::vector<int>{1, 5, 10});
    const double x = static_cast<double>(total) / tests;
    return {
        f("You run {} tests on the same data, and nobody knows how they depend on each other. The chance of at least "
          "one false alarm must stay below {}%. How large may the false-alarm rate of each single test be, in %?",
          tests, total),
        x, "%",
        f("The chance that at least one of several events happens is at most the sum of their chances (union bound). "
          "That is true whatever they have in common.\nSo give each test an equal part: {}% / {} = {:.4g}%",
          total, tests, x)};
}

inline Problem keep_the_best_tokens(Random& rng) {
    const int a = static_cast<int>(rng.randint(30, 50)), b = static_cast<int>(rng.randint(20, 25)), rest = 100 - a - b,
              d = rest / 3, c = rest - 2 * d;
    const double x = 100.0 * a / (a + b);
    return {f("A language model gives five tokens the probabilities {}%, {}%, {}%, {}% and {}%. The sampler keeps only "
              "the two most likely ones. What is the new probability of the first token, in %?",
              a, b, c, d, d),
            x, "%",
            f("The two that are left must add up to 100% again. Together they have {}% + {}% = {}%.\nDivide by that: "
              "{} / {} = {:.4g}%",
              a, b, a + b, a, a + b, x)};
}

// ---------------------------------------------------------------- at least one

inline Problem slow_page(Random& rng) {
    const int n = static_cast<int>(rng.randint(5, 150)), tenths = static_cast<int>(rng.randint(2, 30));
    const double p = tenths / 1000.0, x = 100 * at_least_one(n, p);
    return {f("A page calls {} services at the same time and waits for all of them. Each one is slow in {:g}% of the "
              "cases, independently of the others. What share of the pages meets at least one slow service, in %?",
              n, tenths / 10.0),
            x, "%",
            f("The opposite is easier: all {} are fast with probability {:g}^{} = {:.4f}.\nAt least one is slow: 1 − "
              "{:.4f} = {:.4g}%",
              n, 1 - p, n, std::pow(1 - p, n), std::pow(1 - p, n), x)};
}

inline Problem rare_failures(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 40)) * 10, one_in = static_cast<int>(rng.randint(10, 60)) * 1000;
    const double x = 100 * at_least_one(n, 1.0 / one_in);
    return {f("A job makes {} independent calls. Each call fails once in {:,} times. How likely is it that at least "
              "one call of the job fails, in %? (A shortcut is good enough.)",
              n, one_in),
            x, "%",
            f("For rare events the chance of at least one is almost n · p:\n{} / {:,} = {:.4g}%\n(Exactly: 1 − (1 − "
              "1/{:,})^{} = {:.4g}%.)",
              n, one_in, 100.0 * n / one_in, one_in, n, x),
            0.03};
}

// ---------------------------------------------------------------- independence

inline Problem both_down(Random& rng) {
    const int total = rng.choice(std::vector<int>{1000, 2000, 5000}), a = static_cast<int>(rng.randint(2, 15)) * 10,
              b = static_cast<int>(rng.randint(2, 15)) * 10;
    const double x = static_cast<double>(a) * b / total;
    return {f("In {:,} hours replica 1 was down for {} hours and replica 2 for {} hours. For how many hours would both "
              "be down at the same time if their failures were independent?",
              total, a, b),
            x, "hours",
            f("Independent: replica 2 is down in the same share of the hours, {} / {:,}, whether replica 1 is up or "
              "down.\n{} hours × {} / {:,} = {:.4g} hours. If your log shows much more, look for a common cause.",
              b, total, a, b, total, x)};
}

inline Problem shared_failure(Random& rng) {
    // Numbers for which both parts matter: whoever forgets the second one is off by more than the tolerance.
    const int copies = static_cast<int>(rng.randint(2, 3)), own = static_cast<int>(rng.randint(copies == 2 ? 2 : 6, 9)),
              shared = static_cast<int>(rng.randint(1, 8));
    const double c = shared / 1000.0, q = own / 100.0, x = 100 * all_down(copies, q, c);
    return {f("{} copies of a service run side by side. {:g}% of the time a bad config takes all of them down "
              "together. In the rest of the time each copy fails on its own, {}% of the time and independently. What "
              "share of the time are all copies down, in %?",
              copies, shared / 10.0, own),
            x, "%",
            f("Two cases. The config is bad: {:g}% of the time, and everything is down.\nThe config is good: {:g}% of "
              "the time. Then all copies fail together with probability {:g}^{} = {:.3g}.\nTogether: {:g} + {:g} × "
              "{:.3g} = {:.4g}%",
              shared / 10.0, 100 * (1 - c), q, copies, std::pow(q, copies), c, 1 - c, std::pow(q, copies), x)};
}

inline Problem are_they_independent(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "Two servers never failed in the same hour, although each of them fails often. What follows?",
            0,
            "",
            "If one failure excludes the other, then knowing the first tells you about the second. That is a strong "
            "dependence. Independent servers would sometimes fail together, by chance.",
            0.02,
            {"Their failures are not independent.", "Their failures are independent.",
             "Together they are never down in the future.", "One of them must be the cause of the other's failures."}};
    if (choice == 1)
        return {
            "Each of two copies is down 1% of the time. The log shows that both are down 0.5% of the time. What is the "
            "best next step?",
            0,
            "",
            "Independent copies would both be down 0.01 × 0.01 = 0.01% of the time. The log shows 50 times more, so "
            "about half of the downtime has a common cause. More copies would share it.",
            0.02,
            {"Find what the two copies share.", "Add a third copy.", "Nothing: 0.5% is what independent copies give.",
             "Buy better servers for both copies."}};
    return {
        "Five services are all needed for a request. Each is down 0.1% of the time. When is the request broken least "
        "often?",
        0,
        "",
        "If all fail together, the bad times lie on top of each other: 0.1% in total. If they fail separately, the bad "
        "times add up to 0.5%. A common cause hurts copies, but it helps a chain.",
        0.02,
        {"When all five always fail at the same time.", "When their failures are independent.",
         "When they never fail at the same time.", "It makes no difference."}};
}

// ---------------------------------------------------------------- conditional probability

inline Problem second_cache(Random& rng) {
    const int first = static_cast<int>(rng.randint(30, 70)) * 10,
              second = static_cast<int>(std::lround((1000 - first) * static_cast<double>(rng.randint(40, 90)) / 100));
    const double x = 100.0 * second / (1000 - first);
    return {f("Of 1,000 reads the first cache answers {}. The second cache answers {} of the others. The rest goes to "
              "the database. Which hit ratio does the dashboard of the second cache show, in %?",
              first, second),
            x, "%",
            f("The second cache sees only the reads that missed the first one: 1,000 − {} = {}.\nGiven a miss in the "
              "first cache: {} / {} = {:.4g}%",
              first, 1000 - first, second, 1000 - first, x)};
}

inline Problem funnel(Random& rng) {
    const int a = static_cast<int>(rng.randint(80, 98)), b = static_cast<int>(rng.randint(30, 75)),
              c = static_cast<int>(rng.randint(5, 40));
    const double x = a * b * c / 10000.0;
    return {f("{}% of the notifications reach the phone. Of those that reach it, {}% are seen. Of those that are seen, "
              "{}% are opened. What share of all notifications is opened, in %?",
              a, b, c),
            x, "%",
            f("Chain rule: every step counts only what survived the step before.\n{:g} × {:g} × {:g} = {:.4g}%",
              a / 100.0, b / 100.0, c / 100.0, x)};
}

inline Problem stored_traces(Random& rng) {
    const int errors = static_cast<int>(rng.randint(2, 12)), sample = static_cast<int>(rng.randint(5, 40));
    const double x = errors + (100 - errors) * sample / 100.0;
    return {f("{}% of all traces contain an error. Your system stores every trace with an error and a random {}% of "
              "the others. What share of all traces is stored, in %?",
              errors, sample),
            x, "%",
            f("Two cases, each weighted by its share:\n{:g} × 1 + {:g} × {:g} = {:.4g}%", errors / 100.0,
              1 - errors / 100.0, sample / 100.0, x)};
}

inline Problem two_questions(Random& rng) {
    const int fails = static_cast<int>(rng.randint(10, 45)), sent = static_cast<int>(rng.randint(2, 9)) * 100;
    const int broken = sent * fails / 100, others = static_cast<int>(rng.randint(2, 9)) * broken;
    const double x = 100.0 * broken / (broken + others);
    return {f("{}% of the {} requests from customer X fail. All other customers together have {:,} failed requests. "
              "What share of all failures belongs to X, in %?",
              fails, sent, others),
            x, "%",
            f("The {}% are the failures given X. The question is about X given a failure.\nFailures of X: {}% of {} = "
              "{}. All failures: {} + {:,} = {:,}.\n{} / {:,} = {:.4g}%",
              fails, fails, sent, broken, broken, others, broken + others, broken, broken + others, x)};
}

// ---------------------------------------------------------------- Bayes' rule

inline Problem real_alerts(Random& rng) {
    const double base = rng.choice(std::vector<double>{0.1, 0.2, 0.5, 1, 2}),
                 wrong = rng.choice(std::vector<double>{0.5, 1, 2, 5});
    const int hit = static_cast<int>(rng.randint(70, 99));
    const double broken = 1000 * base, good = broken * hit / 100, bad = (100000 - broken) * wrong / 100,
                 x = 100 * good / (good + bad);
    return {
        f("A service is broken in {:g}% of all minutes. An alert fires in {}% of the broken minutes, and by mistake in "
          "{:g}% of the healthy ones. The alert fires. How likely is it that the service is really broken, in %?",
          base, hit, wrong),
        x, "%",
        f("Count 100,000 minutes: {:,.0f} are broken and {:,.0f} are healthy.\nReal alerts: {}% of {:,.0f} = {:,.0f}. "
          "False alerts: {:g}% of {:,.0f} = {:,.0f}.\n{:,.0f} / ({:,.0f} + {:,.0f}) = {:.4g}%",
          broken, 100000 - broken, hit, broken, good, wrong, 100000 - broken, bad, good, good, bad, x)};
}

inline Problem odds(Random& rng) {
    const int against = static_cast<int>(rng.randint(5, 200)), ratio = static_cast<int>(rng.randint(3, 60));
    const double x = 100.0 * ratio / (ratio + against);
    return {f("Before a test, the odds that a payment is fraud are 1 : {}. The test is positive {} times as often for "
              "fraud as for good payments. It is positive. How likely is fraud now, in %?",
              against, ratio),
            x, "%",
            f("The odds are multiplied by the likelihood ratio: 1 : {} becomes {} : {}.\nBack to a probability: {} / "
              "({} + {}) = {:.4g}%",
              against, ratio, against, ratio, ratio, against, x)};
}

// ---------------------------------------------------------------- the birthday problem

inline Problem same_shard(Random& rng) {
    const int jobs = static_cast<int>(rng.randint(3, 6)), shards = static_cast<int>(rng.randint(8, 40));
    const double all = all_different(jobs, shards), x = 100 * (1 - all);
    std::string steps;
    for (int i = 1; i < jobs; ++i) steps += (i > 1 ? " × " : "") + f("{}/{}", shards - i, shards);
    return {f("{} jobs start at the same time, each on one of {} shards chosen at random. How likely is it that at "
              "least two of them land on the same shard, in %?",
              jobs, shards),
            x, "%",
            f("First all different. Every job must avoid the shards that are already taken:\n{} = {:.4f}\nAt least two "
              "together: 1 − {:.4f} = {:.4g}%",
              steps, all, all, x)};
}

inline Problem equal_ids(Random& rng) {
    const int choice = static_cast<int>(rng.below(4)), digit = static_cast<int>(rng.randint(1, 9));
    const int bits = std::vector<int>{32, 40, 48, 64}[static_cast<std::size_t>(choice)];
    const double n = digit * std::vector<double>{1e5, 1e6, 1e7, 1e10}[static_cast<std::size_t>(choice)],
                 N = std::pow(2.0, bits), x = n * (n - 1) / 2 / N;
    return {
        f("You hand out {:,.0f} random ids with {} bits each. How many pairs of equal ids do you expect, on average?",
          n, bits),
        x, "pairs",
        f("Count pairs, not ids: n²/2 = {:.4g} pairs.\nEach pair is equal with probability 1/2^{}: {:.4g} / {:.4g} = "
          "{:.4g}",
          n * n / 2, bits, n * n / 2, N, x)};
}

// ---------------------------------------------------------------- balls into bins

inline Problem pages_read(Random& rng) {
    const int pages = static_cast<int>(rng.randint(2, 20)) * 100,
              rows = static_cast<int>(std::lround(pages * static_cast<double>(rng.randint(3, 30)) / 10));
    const double empty = empty_bins(rows, pages), x = pages - empty;
    return {
        f("A query needs {:,} rows. They are scattered at random over a table of {:,} pages. How many different pages "
          "must be read, on average?",
          rows, pages),
        x, "pages",
        f("One page is missed by all rows with probability (1 − 1/{:,})^{:,} = {:.4f}, which is close to "
          "e^(−{:g}).\nSo {:,} × {:.4f} = {:.1f} pages stay unread.\n{:,} − {:.1f} = {:.4g} pages are read.",
          pages, rows, empty / pages, static_cast<double>(rows) / pages, pages, empty / pages, empty, pages, empty, x)};
}

inline Problem every_server_hit(Random& rng) {
    const int m = static_cast<int>(rng.randint(10, 60));
    const double x = balls_until_full(m);
    return {f("Requests go to {} servers, each time to a random one. How many requests does it take on average until "
              "every server got at least one?",
              m),
            x, "requests",
            f("When j servers are still waiting, a request hits one of them with probability j/{}. That takes {}/j "
              "requests on average.\nAdd up all waits: {} × (1 + 1/2 + ... + 1/{}) = {:.4g}\n(Shortcut: {} × (ln {} + "
              "0.58) = {:.4g})",
              m, m, m, m, x, m, m, m * (std::log(m) + 0.58))};
}

inline std::vector<review::Kind> problems() {
    return {{"probability#counting-equally-likely-outcomes", "server-added", server_added},
            {"probability#counting-equally-likely-outcomes", "crosses-the-border", crosses_the_border},
            {"probability#not-or-and", "broken-hours", broken_hours},
            {"probability#not-or-and", "risk-per-test", risk_per_test},
            {"probability#not-or-and", "keep-the-best-tokens", keep_the_best_tokens},
            {"probability#at-least-one", "slow-page", slow_page},
            {"probability#at-least-one", "rare-failures", rare_failures},
            {"probability#independence-and-when-it-fails", "both-down", both_down},
            {"probability#independence-and-when-it-fails", "shared-failure", shared_failure},
            {"probability#independence-and-when-it-fails", "are-they-independent", are_they_independent},
            {"probability#conditional-probability", "second-cache", second_cache},
            {"probability#conditional-probability", "funnel", funnel},
            {"probability#conditional-probability", "stored-traces", stored_traces},
            {"probability#conditional-probability", "two-questions", two_questions},
            {"probability#bayes-rule-with-counts", "real-alerts", real_alerts},
            {"probability#bayes-rule-with-counts", "odds", odds},
            {"probability#the-birthday-problem", "same-shard", same_shard},
            {"probability#the-birthday-problem", "equal-ids", equal_ids},
            {"probability#balls-into-bins", "pages-read", pages_read},
            {"probability#balls-into-bins", "every-server-hit", every_server_hit}};
}

}  // namespace probability
