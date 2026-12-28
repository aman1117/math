#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "review/problem.hpp"
#include "stochastic/processes.hpp"

namespace stochastic {

using namespace lab;
using review::Problem;

/// 1,110 and 0.4359: four digits, and commas for large numbers.
inline std::string number(double x) { return std::abs(x) < 1000 ? f("{:.4g}", x) : f("{:,.0f}", x); }

// ---------------------------------------------------------------- the Poisson process

inline Problem stampede(Random& rng) {
    const int rate = static_cast<int>(rng.randint(2, 60)) * 50, ms = static_cast<int>(rng.randint(2, 40)) * 20;
    const double later = rate * ms / 1000.0, x = 1 + later;
    return {f("A value in a cache is read {:,} times per second, at random moments. It expires, and it takes {} ms to "
              "compute it again. Until then every read goes to the database. How many equal queries does the "
              "database get, on average?",
              rate, ms),
            x, "queries",
            f("The first read finds nothing. During the next {} ms more reads come: rate × time = {:,} × {:g} = "
              "{}.\nTogether 1 + {} = {}.",
              ms, rate, ms / 1000.0, number(later), number(later), number(x))};
}

inline Problem quiet_time(Random& rng) {
    const int per_hour = static_cast<int>(rng.randint(2, 12)), minutes = static_cast<int>(rng.randint(2, 12)) * 5;
    const double m = per_hour * minutes / 60.0;
    if (m > 4) return quiet_time(rng);
    const double x = 100 * std::exp(-m);
    return {f("Errors come at random moments, on average {} per hour. How likely is it that {} minutes pass without "
              "any error, in %?",
              per_hour, minutes),
            x, "%",
            f("On average {} × {} / 60 = {:.4g} errors come in this time.\nNone: e^−{:.4g} = {:.4g}%", per_hour,
              minutes, m, m, x)};
}

inline Problem idle_server(Random& rng) {
    const int servers = static_cast<int>(rng.randint(4, 40)), rate = static_cast<int>(rng.randint(5, 60)) * 10,
              ms = static_cast<int>(rng.randint(2, 25)) * 10;
    const double m = static_cast<double>(rate) / servers * ms / 1000;
    if (m < 0.1 || m > 4) return idle_server(rng);
    const double x = 100 * std::exp(-m);
    return {f("{} requests per second arrive at random moments. A load balancer throws a die with {} sides for each "
              "one to choose the server. How likely is it that server 1 gets nothing during {} ms, in %?",
              rate, servers, ms),
            x, "%",
            f("The split rule: server 1 sees random arrivals with the rate {} / {} = {:.4g} per second.\nIn {} ms that "
              "is {:.4g} on average. None: e^−{:.4g} = {:.4g}%",
              rate, servers, static_cast<double>(rate) / servers, ms, m, m, x)};
}

inline Problem first_of_many(Random& rng) {
    const int years = static_cast<int>(rng.randint(10, 60)), disks = static_cast<int>(rng.randint(2, 40)) * 25;
    const double x = 365.0 * years / disks;
    return {f("A disk dies once in {} years on average, at a random moment, whatever its age. You run {:,} of them, "
              "and they die independently. After how many days does the first one die, on average? (1 year = 365 days)",
              years, disks),
            x, "days",
            f("Merge the {:,} clocks: their rates add up, so the first one rings {:,} times as soon.\n{} × 365 / {:,} "
              "= {:.4g} days",
              disks, disks, years, disks, x)};
}

// ---------------------------------------------------------------- the inspection paradox

inline Problem edited_chunk(Random& rng) {
    const int small = static_cast<int>(rng.randint(1, 8)), large = small + static_cast<int>(rng.randint(6, 30)),
              n = static_cast<int>(rng.randint(2, 5));
    std::vector<double> size(static_cast<std::size_t>(n), small);
    size.push_back(large);
    const double x = seen_from_inside(size), all = total(size);
    return {f("A file is cut into {} chunks of {} KB and one chunk of {} KB. You change one random byte, and its chunk "
              "must be uploaded again. How many KB is that on average?",
              n, small, large),
            x, "KB",
            f("The file has {:g} KB. A random byte lies in the large chunk with probability {}/{:g}, otherwise in a "
              "small one.\n({} × {}² + {}²) / {:g} = {:.4g} KB. (The plain average is only {:.4g} KB.)",
              all, large, all, n, small, large, all, x, average(size))};
}

inline Problem running_requests(Random& rng) {
    const int pct = static_cast<int>(rng.randint(1, 10)), fast = static_cast<int>(rng.randint(1, 10)) * 5,
              slow = static_cast<int>(rng.randint(5, 40)) * 50;
    const double a = pct * slow / 100.0, b = (100 - pct) * fast / 100.0, x = 100 * a / (a + b);
    return {f("{}% of all requests take {:,} ms, the others {} ms. At a random moment you list the requests that are "
              "running. What share of them are the long ones, in %?",
              pct, slow, fast),
            x, "%",
            f("A request is in the list for as long as it runs. Per request: {:.4g} ms of long ones and {:.4g} ms of "
              "short ones.\n{:.4g} / ({:.4g} + {:.4g}) = {:.4g}%",
              a, b, a, a, b, x)};
}

inline Problem wait_for_the_bus(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 9)), b = a + static_cast<int>(rng.randint(5, 40));
    const double x = (a * a + b * b) / (2.0 * (a + b));
    return {
        f("The gaps between two buses are {} and {} minutes in turn. You come to the stop at a random moment. How long "
          "do you wait on average?",
          a, b),
        x, "minutes",
        f("You land in the long gap with probability {}/{} and in the short one with {}/{}. Half of the gap is still "
          "to come.\n({}² + {}²) / (2 × {}) = {:.4g} minutes. (Half of the average gap would be only {:.4g}.)",
          b, a + b, a, a + b, a, b, a + b, x, (a + b) / 4.0)};
}

inline Problem which_average(Random& rng) {
    if (rng.random() < 0.5)
        return {
            "Chunks have 8 KB on average, but a random byte lies in a chunk of 14 KB on average. You store 1 GB. Which "
            "number tells you how many index entries (one per chunk) you need?",
            0,
            "",
            "Number of chunks × average chunk = all bytes. So divide by the plain average. The 14 KB answer another "
            "question: how much does one changed byte cost?",
            0.02,
            {"8 KB: number of chunks = bytes / plain average.", "14 KB: most bytes lie in large chunks.",
             "11 KB: the middle of both.", "Neither, you need the median."}};
    return {
        "At a random moment you look at the jobs that are running. On average they need 3 hours. Is this the average "
        "length of a job?",
        0,
        "",
        "A job of 10 hours is in the list for 10 hours, a job of 1 minute for 1 minute. So long jobs are seen too "
        "often. Look at the jobs that finished in a day instead.",
        0.02,
        {"No, it is too large: long jobs are seen more often.", "No, it is too small: long jobs are not finished yet.",
         "Yes, a random moment gives a fair sample.", "Yes, if there are enough jobs."}};
}

// ---------------------------------------------------------------- cycles

inline Problem ttl_ratio(Random& rng) {
    const int per_hour = static_cast<int>(rng.randint(2, 60)), minutes = static_cast<int>(rng.randint(1, 24)) * 5;
    const double x = per_hour * minutes / 60.0, h = 100 * x / (1 + x);
    if (x < 0.2 || x > 7) return ttl_ratio(rng);  // near 100% every guess would be right
    return {f("A key is asked for {} times per hour, at random moments. The cache keeps a copy for {} minutes after "
              "each miss. What is the hit ratio, in %?",
              per_hour, minutes),
            h, "%",
            f("One cycle: 1 miss, then rate × TTL = {} × {} / 60 = {:.4g} hits on average.\n{:.4g} / (1 + {:.4g}) = "
              "{:.4g}%",
              per_hour, minutes, x, x, x, h)};
}

inline Problem more_locations(Random& rng) {
    const int per_ttl = static_cast<int>(rng.randint(2, 60)), places = static_cast<int>(rng.randint(2, 40));
    const double x = static_cast<double>(per_ttl) / places, h = 100 * x / (1 + x);
    if (x < 0.1 || x > 7) return more_locations(rng);
    return {f("A cache gets {} requests for a page per TTL, so its hit ratio is {:.0f}%. Now the same requests are "
              "spread over {} locations at random, with a cache each. What is the hit ratio at one location, in %?",
              per_ttl, 100.0 * per_ttl / (1 + per_ttl), places),
            h, "%",
            f("Each location sees {} / {} = {:.4g} requests per TTL.\n{:.4g} / (1 + {:.4g}) = {:.4g}%", per_ttl, places,
              x, x, x, h)};
}

inline Problem starts_again(Random& rng) {
    const int work = static_cast<int>(rng.randint(1, 8)), every = static_cast<int>(rng.randint(2, 12)),
              restart = static_cast<int>(rng.randint(2, 12)) * 5;
    if (work < 0.4 * every || work > 2 * every || restart < 3 * every)
        return starts_again(rng);  // both the lost work and the restarts must count
    const double rate = 1.0 / every, x = time_with_restarts(work, rate, restart / 60.0),
                 broken = std::expm1(rate * work);
    return {
        f("A job needs {} hour{} without an interruption. Its machine is taken away at random moments, on average once "
          "in {} hours of work. Then all work is lost, and a restart takes {} minutes. How many hours does the job "
          "take on "
          "average?",
          work, work == 1 ? "" : "s", every, restart),
        x, "hours",
        f("It gets through without an interruption with probability e^−{:.4g}, so it is interrupted e^{:.4g} − 1 = "
          "{:.4g} times on average.\nOne interruption comes per {} hours of work, so that is {:.4g} hours of work.\n"
          "Add the restarts: {:.4g} + {:.4g} × {:.4g} = {:.4g} hours",
          rate * work, rate * work, broken, every, broken * every, broken * every, broken, restart / 60.0, x)};
}

// ---------------------------------------------------------------- random walks

inline Problem two_limits(Random& rng) {
    const int line = static_cast<int>(rng.randint(2, 40)) * 10, w = static_cast<int>(rng.randint(2, 15)),
              alerts = w * static_cast<int>(rng.randint(2, 12)) + static_cast<int>(rng.randint(0, 9));
    const double x = static_cast<double>(alerts) / w;
    return {f("A value goes up or down by 1 in each step, with equal chances. An alert goes on above {} and off at {}. "
              "It goes on {} times a day. You change it: on at {}, off at {} as before. How many alerts per day are "
              "left, on average?",
              line, line, alerts, line + w, line),
            x, "alerts",
            f("After each crossing the value stands 1 above the line. From there a fair walk gets to +{} before it is "
              "back at 0 with probability 1/{}.\n{} / {} = {:.4g}",
              w, w, alerts, w, x)};
}

inline Problem out_of_the_band(Random& rng) {
    const int k = static_cast<int>(rng.randint(10, 120));
    const double x = k * k / 60.0;
    return {f("A value goes up or down by 1 every second, with equal chances. An alert goes on when it is {} away from "
              "its start. How many minutes does it take on average?",
              k),
            x, "minutes",
            f("From the middle of a band of ±{} a fair walk needs {} × {} = {:,} steps on average.\n{:,} s / 60 = "
              "{:.4g} minutes",
              k, k, k, k * k, k * k, x)};
}

inline Problem drift_or_noise(Random& rng) {
    const int d = static_cast<int>(rng.randint(1, 6)),
              sigma = d * static_cast<int>(rng.randint(3, 30)) + static_cast<int>(rng.randint(0, d - 1));
    const double x = static_cast<double>(sigma) / d * sigma / d / 60;
    return {f("A backlog grows by {} message{} per minute on average, but the change of each minute has a standard "
              "deviation of {} messages. After how many hours is the drift as large as the noise?",
              d, d == 1 ? "" : "s", sigma),
            x, "hours",
            f("After n minutes the drift is {} · n and the noise √n · {}. They are equal at n = ({} / {})² = {:.4g} "
              "minutes.\n{:.4g} / 60 = {:.4g} hours",
              d, sigma, sigma, d, x * 60, x * 60, x)};
}

// ---------------------------------------------------------------- Markov chains

inline Problem two_steps(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 8)) * 5, b = static_cast<int>(rng.randint(2, 12)) * 5;
    if (a + b == 100) return two_steps(rng);  // then one step is enough to forget the start
    const double p = a / 100.0, q = b / 100.0, x = 100 * (q * (1 - p) + (1 - q) * q);
    return {f("A connection is good or bad. In each minute a good one becomes bad with probability {}%, and a bad one "
              "becomes good with probability {}%. It is bad now. How likely is it good in two minutes, in %?",
              a, b),
            x, "%",
            f("After one minute it is good with {:.2f} and bad with {:.2f}.\nAfter two: {:.2f} × {:.2f} + {:.2f} × "
              "{:.2f} = {:.4g}%",
              q, 1 - q, q, 1 - p, 1 - q, q, x)};
}

inline Problem forgotten_start(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 20)), b = static_cast<int>(rng.randint(2, 30)),
              n = static_cast<int>(rng.randint(2, 6));
    const double r = 1 - (a + b) / 100.0, x = 100 * std::pow(r, n);
    return {f("A server is fast or slow. In each second a fast one becomes slow with probability {}%, and a slow one "
              "becomes fast with probability {}%. You compare two groups: one starts fast, the other slow. After {} "
              "seconds, how large is the difference "
              "between their shares of fast servers, in percentage points?",
              a, b, n),
            x, "points",
            f("Each step multiplies the difference by 1 − {:.2f} − {:.2f} = {:.2f}.\n{:.2f}^{} = {:.4g}, that is "
              "{:.4g} points",
              a / 100.0, b / 100.0, r, r, n, x / 100, x)};
}

inline Problem failures_in_a_row(Random& rng) {
    const int pct = static_cast<int>(rng.randint(4, 30)), k = static_cast<int>(rng.randint(2, 3));
    const double p = pct / 100.0, x = checks_until_row(k, p);
    std::string steps = f("One failure: 1 / {:.2f} = {:.4g} checks.", p, checks_until_row(1, p));
    for (int j = 2; j <= k; ++j)
        steps += f("\n{} in a row: ({} + 1) / {:.2f} = {} checks.", j, number(checks_until_row(j - 1, p)), p,
                   number(checks_until_row(j, p)));
    return {f("A health check fails by chance in {}% of the cases, independently. An alert goes on after {} failures "
              "in a row. How many checks does it take on average until the first false alert?",
              pct, k),
            x, "checks",
            steps + "\n(To get one more in a row you need one more check, and with a good one you start again.)"};
}

// ---------------------------------------------------------------- steady states

inline Problem broken_servers(Random& rng) {
    const int breaks = static_cast<int>(rng.randint(1, 9)), repaired = static_cast<int>(rng.randint(10, 45)),
              n = static_cast<int>(rng.randint(2, 40)) * 100;
    const double x = static_cast<double>(n) * breaks / (breaks + repaired);
    return {f("Every day {}% of the healthy servers of a fleet break, and {}% of the broken ones are repaired. The "
              "fleet has {:,} servers. How many of them are broken in the long run?",
              breaks, repaired, n),
            x, "servers",
            f("Flow in = flow out: {:.2f} × healthy = {:.2f} × broken.\nSo the broken share is {} / ({} + {}) = "
              "{:.4g}, and {:,} × {:.4g} = {}",
              breaks / 100.0, repaired / 100.0, breaks, breaks, repaired, x / n, n, x / n, number(x))};
}

inline Problem dead_keys(Random& rng) {
    const int looks = static_cast<int>(rng.randint(2, 20)) * 50,
              dying = static_cast<int>(rng.randint(2, looks / 10 + 1)),
              keys = static_cast<int>(rng.randint(2, 50)) * 1000;
    const double x = static_cast<double>(keys) * dying / looks;
    return {f("A store holds {:,} keys. {} of them expire per second. The store looks at {:,} random keys per second "
              "and deletes the dead ones. How many dead keys are in memory in the long run?",
              keys, dying, looks),
            x, "keys",
            f("With S dead keys the store finds {:,} × S / {:,} of them per second. In balance this equals {}.\nS = {} "
              "× {:,} / {:,} = {}",
              looks, keys, dying, dying, keys, looks, number(x))};
}

inline Problem stable_or_not(Random& rng) {
    const int balance = static_cast<int>(rng.randint(5, 40)) * 100, push = static_cast<int>(rng.randint(1, 5)) * 10;
    const double factor = static_cast<double>(rng.random() < 0.5 ? rng.randint(2, 8) : rng.randint(12, 19)) / 10;
    const std::string question =
        f("A system is in balance at {:,} calls per second. For one second {} calls more than that arrive. They cause "
          "retries, so in the next second the load is {:g} calls above the balance. What happens then?",
          balance, push, push * factor);
    const std::string rounds = f("Each round multiplies the surplus by {:g}: {}, {:g}, {:g}, ...", factor, push,
                                 push * factor, push * factor * factor);
    const std::string back = f("The load comes back to {:,}: the balance is stable.", balance),
                      grows = "The surplus grows: the balance is unstable, a tipping point.";
    const std::string stays = f("The load stays at {:,.0f}.", balance + push * factor);
    if (factor < 1)
        return {question, 0,
                "",       rounds + " It dies out. The slope at the balance is below 1.",
                0.02,     {back, grows, stays, f("The load falls below {:,} and stays there.", balance)}};
    return {question, 0,
            "",       rounds + " The slope at the balance is above 1, so this is a tipping point.",
            0.02,     {grows, back, stays, "It depends on what caused the first calls."}};
}

// ---------------------------------------------------------------- feedback

inline Problem loop_total(Random& rng) {
    const int start = static_cast<int>(rng.randint(1, 40)) * 50, pct = static_cast<int>(rng.randint(5, 95));
    const double g = pct / 100.0, x = start * 100.0 / (100 - pct);
    return {f("{:,} jobs fail. A job that fails is started again, as often as it fails, and each new start fails with "
              "probability {}%. How many restarts follow in total, on average?",
              start, pct),
            x, "restarts",
            f("The gain is {:.2f}: {:,} + {:,} × {:.2f} + {:,} × {:.2f}² + ...\n= {:,} / (1 − {:.2f}) = {}", g, start,
              start, g, start, g, start, g, number(x))};
}

inline Problem safe_from_storms(Random& rng) {
    const int attempts = static_cast<int>(rng.randint(2, 6)), capacity = static_cast<int>(rng.randint(4, 90)) * 100;
    const double x = static_cast<double>(capacity) / attempts;
    return {f("A service can do {:,} calls per second. Clients that get no answer in time try again, up to {} times in "
              "total. Up to how many new calls per second is it safe from a storm that keeps itself alive?",
              capacity, attempts),
            x, "calls",
            f("In a storm every call is tried {} times, so new calls × {} arrive per second.\nThe service recovers "
              "only if that is less than it can do: {:,} / {} = {}",
              attempts, attempts, capacity, attempts, number(x))};
}

inline Problem rumour_rounds(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 99)) * rng.choice(std::vector<int>{10, 100, 1000});
    const double x = std::log2(n) + std::log(n);
    return {f("In a cluster of {:,} servers each one that knows the news calls one other server per round, chosen at "
              "random. About how many rounds does it take until all of them know it? (Use the formula.)",
              n),
            x, "rounds",
            f("At first the number doubles: log₂ {:,} = {:.1f} rounds.\nAt the end each round leaves 37% of the rest: "
              "ln {:,} = {:.1f} rounds. Together about {:.0f}.\n(A simulation needs about one round more.)",
              n, std::log2(n), n, std::log(n), x),
            0.05};
}

inline Problem pages_needed(Random& rng) {
    const int per_page = static_cast<int>(rng.randint(1, 20)) * 50, pages = static_cast<int>(rng.randint(5, 90)) * 100,
              keys = per_page * pages;
    const double x = pages / std::log(2.0);
    return {f("{:,} keys arrive in random order. A page has room for {:,} keys, and a page that is too full is cut "
              "into two halves. About how many of these pages are there at the end?",
              keys, per_page),
            x, "pages",
            f("The pages are ln 2 = 69.3% full on average, because there are always more young pages than old "
              "ones.\n{:,} / ({:,} × 0.693) = {}. (Full pages would need only {:,}.)",
              keys, per_page, number(x), pages)};
}

inline std::vector<review::Kind> problems() {
    return {{"stochastic#the-poisson-process", "stampede", stampede},
            {"stochastic#the-poisson-process", "quiet-time", quiet_time},
            {"stochastic#the-poisson-process", "idle-server", idle_server},
            {"stochastic#the-poisson-process", "first-of-many", first_of_many},
            {"stochastic#the-inspection-paradox", "edited-chunk", edited_chunk},
            {"stochastic#the-inspection-paradox", "running-requests", running_requests},
            {"stochastic#the-inspection-paradox", "wait-for-the-bus", wait_for_the_bus},
            {"stochastic#the-inspection-paradox", "which-average", which_average},
            {"stochastic#cycles-renewal-reward", "ttl-ratio", ttl_ratio},
            {"stochastic#cycles-renewal-reward", "more-locations", more_locations},
            {"stochastic#cycles-renewal-reward", "starts-again", starts_again},
            {"stochastic#random-walks", "two-limits", two_limits},
            {"stochastic#random-walks", "out-of-the-band", out_of_the_band},
            {"stochastic#random-walks", "drift-or-noise", drift_or_noise},
            {"stochastic#markov-chains", "two-steps", two_steps},
            {"stochastic#markov-chains", "forgotten-start", forgotten_start},
            {"stochastic#markov-chains", "failures-in-a-row", failures_in_a_row},
            {"stochastic#steady-states-and-balance", "broken-servers", broken_servers},
            {"stochastic#steady-states-and-balance", "dead-keys", dead_keys},
            {"stochastic#steady-states-and-balance", "stable-or-not", stable_or_not},
            {"stochastic#feedback-growth-and-epidemics", "loop-total", loop_total},
            {"stochastic#feedback-growth-and-epidemics", "safe-from-storms", safe_from_storms},
            {"stochastic#feedback-growth-and-epidemics", "rumour-rounds", rumour_rounds},
            {"stochastic#feedback-growth-and-epidemics", "pages-needed", pages_needed}};
}

}  // namespace stochastic
