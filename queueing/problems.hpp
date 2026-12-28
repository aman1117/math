#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "review/problem.hpp"

namespace queueing {

using namespace lab;
using review::Problem;

/// A random whole number, as int, so that it can be used in all kinds of formulas.
inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }

// ---------------------------------------------------------------- load

inline Problem busy_cores(Random& rng) {
    const int rate = pick(rng, 2, 60) * 100, ms = pick(rng, 2, 80);
    const double x = rate * ms / 1000.0;
    return {f("A service gets {:,} requests per second. Each request keeps one CPU core busy for {} ms. How many cores "
              "are busy on average?",
              rate, ms),
            x, "cores",
            f("Offered load = arrival rate × service time. Every second brings {:,} × {} ms = {:,} ms = {:.4g} s of "
              "work.\nA core does 1 s of work per second, so {:.4g} cores are busy.",
              rate, ms, rate * ms, x, x)};
}

inline Problem fleet_with_headroom(Random& rng) {
    const int rate = pick(rng, 5, 90) * 1000, one = pick(rng, 5, 40) * 100, target = pick(rng, 10, 16) * 5;
    const double load = rate / static_cast<double>(one), x = std::ceil(load * 100 / target - 1e-9);
    return {f("At the peak {:,} requests arrive per second. One server can do at most {:,} per second, and no server "
              "should be more than {}% busy. How many servers do you need?",
              rate, one, target),
            x, "servers",
            f("At 100% you would need {:,} / {:,} = {:.4g} servers.\nEach may work only {}% of the time: {:.4g} / "
              "{:.2f} = {:.4g}, rounded up: {:g}.",
              rate, one, load, target, load, target / 100.0, load * 100 / target, x),
            0.001};
}

inline Problem bottleneck(Random& rng) {
    const int threads = pick(rng, 2, 12) * 50, cores = pick(rng, 1, 4) * 4, rate = pick(rng, 5, 30) * 10;
    const bool slow = rng.random() < 0.5;  // is the server waiting or calculating?
    const int hold = slow ? 1100 * threads / rate : 200 * threads / rate,
              cpu = slow ? 200 * cores / rate + 1 : 1100 * cores / rate + 1;
    const double by_threads = 0.001 * rate * hold / threads, by_cores = 0.001 * rate * cpu / cores;
    const std::string first = slow ? "The threads." : "The CPU cores.",
                      second = slow ? "The CPU cores." : "The threads.";
    return {
        f("A server has {} threads and {} cores. {} requests arrive per second. Each request holds a thread for {} ms "
          "and uses {} ms of CPU time. What runs out first?",
          threads, cores, rate, hold, cpu),
        0,
        "",
        f("Calculate the load of each resource, rate × time / number:\nthreads: {} × {:.3f} s / {} = {:.0f}%\ncores: "
          "{} × {:.3f} s / {} = {:.0f}%\nThe larger one is the bottleneck; above 100% its line never stops growing.",
          rate, hold / 1000.0, threads, 100 * by_threads, rate, cpu / 1000.0, cores, 100 * by_cores),
        0.02,
        {first, second, "Both at the same moment.", "Nothing: every load is below 100%."}};
}

// ---------------------------------------------------------------- Little's law

inline Problem calls_in_flight(Random& rng) {
    const int rate = pick(rng, 2, 60) * 10, ms = pick(rng, 5, 60) * 2, timeout = pick(rng, 1, 10);
    const double x = rate * timeout;
    return {
        f("A service makes {} calls per second to a database. Usually a call takes {} ms. Now the database hangs, and "
          "every call waits for the timeout of {} s. How many calls are waiting at the same moment?",
          rate, ms, timeout),
        x, "calls",
        f("Little's law, number inside = rate × time inside: {} × {} = {:g}.\n(Before it was {} × {:.3f} = {:.4g}.)",
          rate, timeout, x, rate, ms / 1000.0, rate * ms / 1000.0)};
}

inline Problem age_in_queue(Random& rng) {
    const int rate = pick(rng, 2, 90) * 10, seconds = pick(rng, 3, 200), inside = rate * seconds;
    return {f("A message queue has held about {:,} messages all day. {} new messages arrive per second. How many "
              "seconds does a message wait on average?",
              inside, rate),
            static_cast<double>(seconds), "s",
            f("Little's law, solved for the time: W = L / λ = {:,} / {} = {} s.", inside, rate, seconds)};
}

inline Problem refresh_rate(Random& rng) {
    const int users = pick(rng, 2, 29) * 100000, minutes = pick(rng, 1, 12) * 5;
    const double x = users / (minutes * 60.0);
    return {f("{:,} users are logged in. The app of each user renews its token every {} minutes. How many renewals "
              "arrive per second?",
              users, minutes),
            x, "",
            f("Each token \"stays inside\" for {} s. Little's law, solved for the rate: λ = L / W = {:,} / {} = {:.4g} "
              "per second.",
              minutes * 60, users, minutes * 60, x)};
}

// ---------------------------------------------------------------- backlogs

inline Problem drain_time(Random& rng) {
    const int in = pick(rng, 2, 50) * 20, spare = pick(rng, 1, 12) * 5, outage = pick(rng, 1, 30);
    const double x = outage * 100.0 / spare, out = in * (1 + spare / 100.0);
    return {f("{} messages arrive per second. The consumer was down for {} minutes. It can handle {:g} per second. How "
              "many minutes after the restart is the backlog gone?",
              in, outage, out),
            x, "min",
            f("Backlog: {} minutes of traffic. Only the spare capacity works it off: {:g} − {} = {:g} per second, that "
              "is {}% of the traffic.\n{} / {:.2f} = {:.4g} minutes.",
              outage, out, in, out - in, spare, outage, spare / 100.0, x)};
}

inline Problem last_of_the_burst(Random& rng) {
    const int out = pick(rng, 2, 40) * 50, more = pick(rng, 1, 8) * 50, seconds = pick(rng, 5, 60);
    const double backlog = more * seconds, x = backlog / out;
    return {f("A burst of {:,} events per second lasts {} s. The job can handle {:,} per second, first come, first "
              "served. How many seconds does the last event of the burst wait?",
              out + more, seconds, out),
            x, "s",
            f("The backlog grows by {} per second for {} s: {:,} events.\nThe last event waits until they are done, at "
              "full speed: {:,} / {:,} = {:.4g} s.",
              more, seconds, static_cast<int>(backlog), static_cast<int>(backlog), out, x)};
}

inline Problem overshoot(Random& rng) {
    const int dollars = pick(rng, 2, 60), delay = pick(rng, 5, 90);
    return {
        f("An advertising campaign spends {} dollars per second. When its budget is used up, it takes {} s until all "
          "servers know. How many dollars are spent too much?",
          dollars, delay),
        static_cast<double>(dollars * delay), "dollars",
        f("The tap stays open for {} s: rate × delay = {} × {} = {} dollars.", delay, dollars, delay, dollars * delay)};
}

// ---------------------------------------------------------------- one server

inline Problem time_inside(Random& rng) {
    const int ms = pick(rng, 1, 40), busy = pick(rng, 40, 97);
    const double x = ms / (1 - busy / 100.0);
    return {f("A server needs {} ms for a request on average and is {}% busy. Requests come at random, and the service "
              "times are exponential (M/M/1). How long is a request inside on average, waiting included?",
              ms, busy),
            x, "ms",
            f("W = S / (1 − ρ) = {} / {:.2f} = {:.4g} ms. The spare share of the time is {}%.", ms, 1 - busy / 100.0, x,
              100 - busy)};
}

inline Problem highest_load(Random& rng) {
    const int times = pick(rng, 2, 40);
    const double x = 100 * (1 - 1.0 / times);
    return {f("An M/M/1 server needs {} ms per request. The average time inside must not be longer than {} ms. How "
              "busy may the server be, in percent?",
              5, 5 * times),
            x, "%",
            f("1 / (1 − ρ) may be at most {} / 5 = {}, so the spare share must be at least 1/{} = {:.4g}%.\nThe load "
              "may be at most {:.4g}%.",
              5 * times, times, times, 100.0 / times, x),
            0.005};
}

inline Problem at_least_n(Random& rng) {
    const int busy = pick(rng, 5, 9) * 10, n = pick(rng, 2, 8);
    const double x = 100 * std::pow(busy / 100.0, n);
    return {
        f("An M/M/1 server is {}% busy. For how many percent of the time are at least {} requests inside?", busy, n), x,
        "%",
        f("Each level gets {:.1f} times the time of the level below it. At least 1 request is inside for {}% of the "
          "time, and each further one multiplies by {:.1f}:\n{:.1f}^{} = {:.4g}%.",
          busy / 100.0, busy, busy / 100.0, busy / 100.0, n, x)};
}

// ---------------------------------------------------------------- variability

inline Problem rest_of_a_job(Random& rng) {
    const int count = pick(rng, 2, 9), little = pick(rng, 1, 5), big = little * pick(rng, 3, 20);
    const double sum = count * little + big, squares = count * little * little + big * static_cast<double>(big),
                 x = squares / (2 * sum);
    return {
        f("A server works all the time. In every {} jobs, {} take {} ms and one takes {} ms. You arrive at a random "
          "moment. How many ms are left of the current job, on average?",
          count + 1, count, little, big),
        x, "ms",
        f("Draw a triangle for each job, area = length² / 2. The average height is total area / total time:\n({} · {}² "
          "+ {}²) / 2 = {:g}, divided by {} · {} + {} = {:g}: {:.4g} ms.\n(The average job takes only {:.4g} ms.)",
          count, little, big, squares / 2, count, little, big, sum, x, sum / (count + 1))};
}

inline Problem mean_wait(Random& rng) {
    const int busy = pick(rng, 5, 9) * 10, cv = pick(rng, 0, 4), ms = pick(rng, 1, 20);
    const double load = busy / (100.0 - busy), spread = (1 + cv * cv) / 2.0, x = load * spread * ms;
    return {f("Requests come at random. The server is {}% busy, a request takes {} ms on average, and the standard "
              "deviation of the service time is {} ms. How long is the mean wait before the service starts?",
              busy, ms, cv * ms),
            x, "ms",
            f("Load factor: {:.1f} / {:.1f} = {:.4g}.\nVariability factor: the coefficient of variation is {} / {} = "
              "{}, so (1 + {}²) / 2 = {:g}.\nWait = {:.4g} × {:g} × {} = {:.4g} ms.",
              busy / 100.0, 1 - busy / 100.0, load, cv * ms, ms, cv, cv, spread, load, spread, ms, x)};
}

// ---------------------------------------------------------------- pools

inline Problem two_servers(Random& rng) {
    const int tenths = pick(rng, 2, 39);
    const double a = tenths / 20.0, wait = a * a / 2 / (1 - a / 2), all = 1 + a + wait, x = 100 * wait / all;
    return {f("Two servers share one line. On average {:g} of them are busy. Requests come at random, and the service "
              "times are exponential. How many percent of the requests must wait?",
              a),
            x, "%",
            f("Weights: nobody inside 1, one inside {:g}. Both busy: {:g}²/2 = {:.4g}, and each further level has {:g} "
              "times the weight before, together {:.4g} / (1 − {:g}) = {:.4g}.\nShare of \"both busy\": {:.4g} / (1 + "
              "{:g} + {:.4g}) = {:.4g}%.",
              a, a, a * a / 2, a / 2, a * a / 2, a / 2, wait, wait, a, wait, x)};
}

inline Problem pool_margin(Random& rng) {
    const int root = pick(rng, 3, 12), beta = pick(rng, 1, 3), grow = pick(rng, 2, 5);
    const int busy = root * root, pool = busy + beta * root, more = busy * grow * grow, x = more + beta * root * grow;
    return {f("On average {} connections are busy, and a pool of {} works well. The traffic grows {} times. How many "
              "connections give about the same chance to wait?",
              busy, pool, grow * grow),
            static_cast<double>(x), "connections",
            f("The margin is {} = {} · √{} standard deviations.\nNow {} are busy on average, and √{} = {}: {} + {} · "
              "{} = {}. The margin grows only {} times.",
              pool - busy, beta, busy, more, more, root * grow, more, beta, root * grow, x, grow),
            0.005};
}

// ---------------------------------------------------------------- rate limits

inline Problem burst_bound(Random& rng) {
    const int rate = pick(rng, 1, 20) * 5, burst = pick(rng, 1, 60) * 10, seconds = pick(rng, 2, 60);
    const double x = burst + rate * static_cast<double>(seconds);
    return {
        f("A token bucket allows {} requests per second with a burst of {}. How many requests can get through in {} "
          "seconds at most?",
          rate, burst, seconds),
        x, "requests",
        f("What is in the bucket, plus what drips in: {} + {} × {} = {:,}.", burst, rate, seconds, static_cast<int>(x)),
        0.005};
}

inline Problem tokens_now(Random& rng) {
    const int burst = pick(rng, 5, 40), rate = pick(rng, 1, 8), left = pick(rng, 0, 4), tenths = pick(rng, 5, 80);
    const double pause = tenths / 10.0, raw = left + rate * pause, x = std::min<double>(burst, raw);
    return {f("A token bucket holds at most {} tokens and gets {} per second. Right now it holds {}. How many are in "
              "it after a pause of {:.1f} s?",
              burst, rate, left, pause),
            x, "tokens",
            f("{} + {} × {:.1f} = {:.4g}{}", left, rate, pause, raw,
              raw > burst ? f(", but the bucket holds only {}. The rest is lost.", burst) : ".")};
}

inline Problem longest_line(Random& rng) {
    const int rate = pick(rng, 2, 40) * 10, burst = pick(rng, 2, 50) * 10, faster = rate + pick(rng, 1, 20) * 10;
    const double x = 1000.0 * burst / faster;
    return {f("A limiter lets {} requests per second through, with a burst of {}. The service behind it gets only "
              "these requests and handles {} per second, one after the other. How many ms does it take at most until a "
              "request is done?",
              rate, burst, faster),
            x, "ms",
            f("Because {} is more than {}, never more than the burst is inside, the newest request included: {} "
              "requests.\nThe newest one is done after {} / {} = {:.4g} s = {:.4g} ms.",
              faster, rate, burst, burst, faster, x / 1000, x)};
}

// ---------------------------------------------------------------- order and fairness

inline Problem fair_share(Random& rng) {
    const int a = pick(rng, 1, 20), b = a + pick(rng, 1, 20), rest = b + pick(rng, 1, 30), capacity = a + b + rest,
              c = rest + pick(rng, 5, 60);
    return {f("Three teams share {} requests per second fairly (max-min). They want {}, {} and {}. How many does the "
              "third one get?",
              capacity, a, b, c),
            static_cast<double>(rest), "",
            f("Equal parts would be {:.4g} each. The first two want {} and {}. {}\nWhat is left goes to the third: {} "
              "− {} − {} = {}.",
              capacity / 3.0, a, b,
              b > capacity / 3.0
                  ? "The first needs less, so the others can take more, and the second gets all it wants, too."
                  : "Neither wants more than that, so both get all they want.",
              capacity, a, b, rest),
            0.005};
}

inline Problem urgent_first(Random& rng) {
    const int urgent = pick(rng, 1, 5) * 5, all = urgent + pick(rng, 6, 13) * 5, ms = pick(rng, 2, 30);
    const double x = all / 100.0 * ms / (1 - urgent / 100.0), without = all / 100.0 * ms / (1 - all / 100.0);
    return {
        f("An M/M/1 server needs {} ms per request and is {}% busy. Urgent requests make up {}% load and always go "
          "first (a running request is not interrupted). How long does an urgent request wait on average?",
          ms, all, urgent),
        x, "ms",
        f("It waits for the running request, {:.2f} × {} = {:.4g} ms on average, and for the urgent ones in line, "
          "{:.2f} × W.\nW = {:.4g} + {:.2f} · W, so W = {:.4g} / {:.2f} = {:.4g} ms. (Without priority: {:.4g} ms.)",
          all / 100.0, ms, all / 100.0 * ms, urgent / 100.0, all / 100.0 * ms, urgent / 100.0, all / 100.0 * ms,
          1 - urgent / 100.0, x, without)};
}

inline Problem order_and_average(Random& rng) {
    const int choice = pick(rng, 0, 2);
    if (choice == 0)
        return {
            "A server switches from \"oldest first\" to \"newest first\". The load stays the same. What happens to the "
            "waits?",
            0,
            "",
            "The server works whenever somebody is there, so the number inside is the same at every moment. By "
            "Little's law the average time is the same, too. Only the spread changes.",
            0.02,
            {"The average stays the same, but some requests wait much longer.", "The average gets shorter.",
             "The average gets longer.", "Nothing changes at all."}};
    if (choice == 1)
        return {
            "A load test sends a request, waits for the answer and then sends the next one. The server freezes for one "
            "second. What does the test report?",
            0,
            "",
            "While the server is frozen, the test sends nothing. It meets the freeze with one request per connection, "
            "but real users would have sent hundreds.",
            0.02,
            {"One slow request per connection: the freeze is almost invisible.",
             "All requests that users would have sent in this second, as slow ones.", "An error rate of 100%.",
             "A p99 that is too high."}};
    return {"Which order makes the average wait shorter?",
            0,
            "",
            "Only an order that uses the length of the jobs changes the average. Short jobs first: a short job in "
            "front delays the others only a little.",
            0.02,
            {"The shortest job first.", "The newest first.", "The oldest first.",
             "None: the average never depends on the order."}};
}

inline std::vector<review::Kind> problems() {
    return {{"queueing#load-service-time-and-utilisation", "busy-cores", busy_cores},
            {"queueing#load-service-time-and-utilisation", "fleet-with-headroom", fleet_with_headroom},
            {"queueing#load-service-time-and-utilisation", "bottleneck", bottleneck},
            {"queueing#littles-law", "calls-in-flight", calls_in_flight},
            {"queueing#littles-law", "age-in-queue", age_in_queue},
            {"queueing#littles-law", "refresh-rate", refresh_rate},
            {"queueing#backlogs-queues-as-water-tanks", "drain-time", drain_time},
            {"queueing#backlogs-queues-as-water-tanks", "last-of-the-burst", last_of_the_burst},
            {"queueing#backlogs-queues-as-water-tanks", "overshoot", overshoot},
            {"queueing#why-waiting-explodes-near-full-load", "time-inside", time_inside},
            {"queueing#why-waiting-explodes-near-full-load", "highest-load", highest_load},
            {"queueing#why-waiting-explodes-near-full-load", "at-least-n", at_least_n},
            {"queueing#variability-costs-time", "rest-of-a-job", rest_of_a_job},
            {"queueing#variability-costs-time", "mean-wait", mean_wait},
            {"queueing#many-servers-and-pooling", "two-servers", two_servers},
            {"queueing#many-servers-and-pooling", "pool-margin", pool_margin},
            {"queueing#rate-limits-and-bursts", "burst-bound", burst_bound},
            {"queueing#rate-limits-and-bursts", "tokens-now", tokens_now},
            {"queueing#rate-limits-and-bursts", "longest-line", longest_line},
            {"queueing#order-priority-and-fairness", "fair-share", fair_share},
            {"queueing#order-priority-and-fairness", "urgent-first", urgent_first},
            {"queueing#order-priority-and-fairness", "order-and-average", order_and_average}};
}

}  // namespace queueing
