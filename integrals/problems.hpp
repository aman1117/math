#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "review/problem.hpp"

namespace integrals {

using namespace lab;
using review::Problem;

/// A random whole number, as int, so that it can be used in all kinds of formulas.
inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }

// ---------------------------------------------------------------- area and accumulation

inline Problem server_hours(Random& rng) {
    const int from = pick(rng, 5, 9), until = pick(rng, 16, 21), night = pick(rng, 2, 15), day = pick(rng, 20, 90),
              evening = pick(rng, 8, 30);
    const int x = night * from + day * (until - from) + evening * (24 - until);
    return {f("An autoscaler runs {} servers from 0:00 to {}:00, {} servers from {}:00 to {}:00 and {} servers until "
              "24:00. How many server-hours is that?",
              night, from, day, from, until, evening),
            static_cast<double>(x), "server-hours",
            f("Three rectangles, servers × hours:\n{} · {} + {} · {} + {} · {} = {:,} server-hours. (A fixed fleet of "
              "{} would need {:,}.)",
              night, from, day, until - from, evening, 24 - until, x, day, 24 * day),
            0.005};
}

inline Problem rate_ramp(Random& rng) {
    const int low = pick(rng, 1, 20) * 10, high = low + pick(rng, 5, 60) * 10, minutes = pick(rng, 2, 45);
    const double x = (low + high) / 2.0 * 60 * minutes;
    return {f("The number of requests per second climbs in a straight line from {} to {} within {} minutes. How many "
              "requests arrive in this time?",
              low, high, minutes),
            x, "requests",
            f("On a straight line the second half is as much above the middle as the first half is below it.\nSo take "
              "the middle, ({} + {}) / 2 = {:g} per second, times {} · 60 = {:,} s: {:,.0f} requests.",
              low, high, (low + high) / 2.0, minutes, 60 * minutes, x)};
}

inline Problem queue_after_ramp(Random& rng) {
    const int capacity = pick(rng, 5, 30) * 100, below = pick(rng, 1, 4) * 100, above = pick(rng, 1, 4) * 100;
    const int minutes = (below + above) / 100 * pick(rng, 2, 6),
              busy = 60 * minutes * above / (below + above);  // whole minutes above the capacity
    const double x = busy * above / 2.0;
    return {f("A queue is empty. Within {} minutes the arrivals climb in a straight line from {:,} to {:,} jobs per "
              "second. The workers finish {:,} per second. How many jobs wait at the end?",
              minutes, capacity - below, capacity + above, capacity),
            x, "jobs",
            f("While fewer than {:,} arrive, the queue stays empty: nobody can work ahead.\nThe line climbs by {} in "
              "all and passes {:,} after the first {}. So {}/{} of the time are left, {:,} s.\nThe area above the "
              "capacity is a triangle: {:,} · {} / 2 = {:,.0f}.",
              capacity, below + above, capacity, below, above, below + above, busy, busy, above, x)};
}

inline Problem sum_of_points(Random& rng) {
    const int step = std::vector<int>{5, 10, 15, 30, 60}[static_cast<std::size_t>(pick(rng, 0, 4))],
              sum = pick(rng, 20, 900) * 100;
    const double x = static_cast<double>(sum) * step;
    return {f("A chart shows requests per second, one point for every {} seconds. A colleague adds up all points and "
              "says: \"{:,} requests.\" How many were there really?",
              step, sum),
            x, "requests",
            f("Adding heights gives a height, still in requests per second. Each point stands for a strip of {} "
              "s:\n{:,} · {} = {:,.0f} requests.",
              step, sum, step, x),
            0.005};
}

// ---------------------------------------------------------------- undoing the derivative

inline Problem growing_rate(Random& rng) {
    const int n = pick(rng, 1, 3), k = pick(rng, 1, 5), c = k * (n + 1), a = pick(rng, 0, 4),
              b = a + pick(rng, 2, 6);  // nobody counts half an error
    const double until_b = k * std::pow(b, n + 1), until_a = k * std::pow(a, n + 1), x = until_b - until_a;
    const std::vector<std::string> power = {"", "t", "t²", "t³", "t⁴"};
    return {f("After a bad deployment errors arrive faster and faster: {}·{} per second, t seconds after the start. "
              "How many errors arrive between t = {} and t = {}?",
              c, power[static_cast<std::size_t>(n)], a, b),
            x, "errors",
            f("Find a function with this slope: {}·{} / {}, that is {}{}.\nIts value at {} minus its value at {}: "
              "{:,.0f} − {:,.0f} = {:,.0f}.",
              c, power[static_cast<std::size_t>(n) + 1], n + 1, k == 1 ? "" : f("{}·", k),
              power[static_cast<std::size_t>(n) + 1], b, a, until_b, until_a, x)};
}

inline Problem fading_burst(Random& rng) {
    const int first = pick(rng, 2, 50) * 100, tau = pick(rng, 5, 60), until = tau * pick(rng, 1, 3);
    const double x = first * tau * (1 - std::exp(-static_cast<double>(until) / tau));
    return {f("A push message brings {:,} requests per second at first. Then the rate fades like e^(−t/{}), with t in "
              "seconds. How many requests does it bring in the first {} seconds?",
              first, tau, until),
            x, "requests",
            f("−{:,} · {} · e^(−t/{}) has the slope {:,} · e^(−t/{}).\nEnd minus start: {:,} · {} · (1 − e^(−{})) = "
              "{:,.0f}. (In the end, all together: {:,}.)",
              first, tau, tau, first, tau, first, tau, until / tau, x, first * tau)};
}

inline Problem others_refresh(Random& rng) {
    const int rate = pick(rng, 2, 30) * 100, fade10 = pick(rng, 2, 8),
              half = pick(rng, 0, 1);  // half: the refresh takes half as long
    const double fade = fade10 / 10.0, takes = half ? fade / 2 : fade,
                 start = std::ceil(10 * fade * std::log(rate * fade)) / 10;
    const double x = rate * fade * (std::exp(-(start - takes) / fade) - std::exp(-start / fade));
    return {f("When u seconds are left before a cached value expires, the requests start refreshes at the rate {:,} · "
              "e^(−u/{:.1f}) per second. The first refresh starts at u = {:.1f} and takes {:g} s. How many others "
              "start in the "
              "meantime, on average?",
              rate, fade, start, takes),
            x, "",
            f("−{:,} · {:.1f} · e^(−u/{:.1f}) has the slope {:,} · e^(−u/{:.1f}).\nThe area from u = {:g} to u = "
              "{:.1f}: {:,.0f} · (e^(−{:g}/{:.1f}) − e^(−{:.1f}/{:.1f})) = {:.4g}.",
              rate, fade, fade, rate, fade, start - takes, start, rate * fade, start - takes, fade, start, fade, x)};
}

inline Problem viral_post(Random& rng) {
    const int views = pick(rng, 1, 40) * 50, hours = pick(rng, 2, 8);
    const double x = views * (std::pow(2, hours) - 1) / std::log(2);
    return {f("A post gets {:,} views per hour, and this rate doubles every hour: after t hours it is {:,} · 2^t. A "
              "reviewer looks at the post after {} hours. How many views does it have by then?",
              views, views, hours),
            x, "views",
            f("2^t is e^(ln(2)·t), and ln(2) = 0.693. So a function with this slope is {:,} · 2^t / ln(2).\nEnd minus "
              "start: {:,} · ({:g} − 1) / ln(2) = {:,.0f}.",
              views, views, std::pow(2, hours), x)};
}

inline Problem slope_and_area(Random& rng) {
    const int choice = pick(rng, 0, 3);
    if (choice == 0)
        return {"A(t) is the number of requests from midnight until the time t. What is the slope of A at 15:00?",
                0,
                "",
                "In a short time h, one thin strip comes on top. It is h wide and as high as the curve. So the slope "
                "of the area is the height of the curve.",
                0.02,
                {"The number of requests per second at 15:00.", "The number of requests until 15:00.",
                 "How fast the request rate changes at 15:00.", "The average rate from midnight to 15:00."}};
    if (choice == 1)
        return {"You need a function whose slope is e^(−t/10). Which one is it?",
                0,
                "",
                "Take the slope to check: the slope of −10 · e^(−t/10) is −10 · (−1/10) · e^(−t/10) = e^(−t/10).",
                0.02,
                {"−10 · e^(−t/10)", "e^(−t/10)", "10 · e^(−t/10)", "−e^(−t/10) / 10"}};
    if (choice == 2)
        return {
            "More jobs arrive than the workers can finish, until 21:00. The arrivals had their peak at 14:00. When is "
            "the queue longest?",
            0,
            "",
            "The queue grows as long as more comes in than goes out, even while the arrivals are falling. Its slope is "
            "arrivals − capacity, and that is 0 at 21:00.",
            0.02,
            {"At 21:00.", "At 14:00.", "Between 14:00 and 21:00, in the middle.", "When the arrivals have stopped."}};
    return {
        "The curve e^(−t) is always above 0. Somebody says that the area from 0 to 2 is −e^(−2) = −0.135. What went "
        "wrong?",
        0,
        "",
        "−e^(−t) is right, but the area is its value at the end minus its value at the start: −e^(−2) − (−1) = 0.865.",
        0.02,
        {"The value at the start, −1, was not subtracted.", "The function should be e^(−t), without the minus.",
         "Areas under e^(−t) are negative.", "The end value must be divided by 2."}};
}

// ---------------------------------------------------------------- the average of a function

inline Problem sawtooth_level(Random& rng) {
    const int base = pick(rng, 0, 20), minutes = pick(rng, 2, 30), tenths = pick(rng, 2, 40);
    const double grow = tenths / 10.0, x = base + grow * minutes / 2;
    return {f("A log starts with {} GB and grows by {:g} GB per minute. Every {} minutes it is cut back to {} GB. How "
              "large is it on average?",
              base, grow, minutes, base),
            x, "GB",
            f("One tooth climbs in a straight line from {} to {:g} GB. The average of a straight climb is the "
              "middle:\n{} + {:g} · {} / 2 = {:g} GB. All teeth are equal, so this is the average for ever.",
              base, base + grow * minutes, base, grow, minutes, x)};
}

inline Problem fresh_share(Random& rng) {
    const int change = pick(rng, 2, 60) * 10, keep = pick(rng, 1, 30) * 10;
    const double z = static_cast<double>(keep) / change, x = 100 * (1 - std::exp(-z)) / z;
    return {f("A cache keeps a value for {} s. The original changes at random, once in {} s on average, so after t "
              "seconds the value is still right with the chance e^(−t/{}). The reads come evenly. How many percent of "
              "them get the right value?",
              keep, change, change),
            x, "%",
            f("Average height = area / width. The area from 0 to {} is {} · (1 − e^(−{}/{})) = {:.4g} s.\nDivided by "
              "{} s: {:.4g}%.",
              keep, change, keep, change, change * (1 - std::exp(-z)), keep, x)};
}

inline Problem labels_so_far(Random& rng) {
    const int first = pick(rng, 5, 20), last = first + pick(rng, 5, 25), p = pick(rng, 3, 10) * 5,
              q = p + pick(rng, 2, 9) * 5;
    const double x = (first * p / 2.0 + (last - first) * (p + q) / 2.0) / last;
    return {f("Fraud is reported late. The share that has been reported rises in a straight line from 0% to {}% in the "
              "first {} days, and then in a straight line to {}% on day {}. What is the average share over these {} "
              "days, in percent?",
              p, first, q, last, last),
            x, "%",
            f("The area is a triangle and a piece with a slanted top:\n{} · {} / 2 = {:g} and {} · ({} + {}) / 2 = "
              "{:g}, together {:g}.\nDivided by {} days: {:.4g}%.",
              first, p, first * p / 2.0, last - first, p, q, (last - first) * (p + q) / 2.0, x * last, last, x)};
}

inline Problem ten_day_window(Random& rng) {
    const int week = pick(rng, 5, 60) * 10, monday = pick(rng, 0, 1);
    const int end = week / 10 *
                    std::vector<int>{3, 5, 15, 17, 20, 25}[static_cast<std::size_t>(
                        pick(rng, 0, 5))];  // far from `week`, or the window would not matter
    const int extra = monday ? 2 : 4;
    const double x = ((10 - extra) * week + extra * end) / 10.0, truth = (5 * week + 2 * end) / 7.0;
    return {f("A shop has {} orders on each weekday and {:,} on Saturday and on Sunday, week after week. You measure "
              "10 days and start on a {}. Which average per day do you get?",
              week, end, monday ? "Monday" : "Friday"),
            x, "orders",
            f("These 10 days contain {} days of a weekend: ({} · {} + {} · {:,}) / 10 = {:g}.\nWhole weeks would give "
              "(5 · {} + 2 · {:,}) / 7 = {:.4g}, whatever day you start on.",
              extra, 10 - extra, week, extra, end, x, week, end, truth),
            0.005};
}

// ---------------------------------------------------------------- sums and integrals

inline Problem part_of_harmonic(Random& rng) {
    const int from = pick(rng, 5, 60), to = from * pick(rng, 3, 400);
    double x = 0;
    for (int r = from; r <= to; ++r) x += 1.0 / r;
    return {f("The key with the rank r gets 1/r times the reads of the best key. How much is 1/{} + 1/{} + ... + "
              "1/{:,}? (Use an area. The answer line knows ln.)",
              from, from + 1, to),
            x, "",
            f("Each bar is 1 wide with its middle at r, so the bars reach from {:g} to {:,.1f}.\nThe area under 1/x "
              "there is ln({:,.1f} / {:g}) = {:.4f}. (Added one by one: {:.4f}.)",
              from - 0.5, to + 0.5, to + 0.5, from - 0.5, std::log((to + 0.5) / (from - 0.5)), x),
            0.01};
}

inline Problem three_loops(Random& rng) {
    const int n = pick(rng, 10, 90) * 10;
    const double exact = n * (n + 1.0) * (2 * n + 1.0) / 6;
    return {f("Three nested loops: i goes from 1 to {}, and for each i both j and k go from 1 to i. About how often "
              "does the inner line run, in millions?",
              n),
            exact / 1e6, "million",
            f("For each i it runs i · i times, so the sum is 1² + 2² + ... + {}².\nThe area under x² from 0 to n is n³ "
              "/ 3 = {:.4g} million. (Exactly: {:.4g} million.)",
              n, n * (n * static_cast<double>(n)) / 3e6, exact / 1e6),
            0.025};
}

inline Problem flat_popularity(Random& rng) {
    const int top = pick(rng, 10, 90) * 100, times = pick(rng, 5, 100), all = top * times;
    double cached = 0, total = 0;
    for (int r = 1; r <= all; ++r) {
        total += 1 / std::sqrt(r);
        if (r <= top) cached += 1 / std::sqrt(r);
    }
    const double x = 100 * cached / total;
    return {f("The popularity of the key with the rank r falls like 1/√r. A cache holds the best {:,} of {:,} keys. "
              "How many percent of the reads does it answer? (2·√x has the slope 1/√x.)",
              top, all),
            x, "%",
            f("Both sums are almost areas under 1/√x. From 1 to n that is 2·√n − 2, and for large n the 2 hardly "
              "matters.\nThe share is about √({:,} / {:,}) = {:.3g}%. (Added one by one: {:.3g}%.)",
              top, all, 100 / std::sqrt(times), x),
            0.03};
}

// ---------------------------------------------------------------- tails and strips

inline Problem mean_from_steps(Random& rng) {
    const int a = pick(rng, 1, 20), b = a + pick(rng, 1, 40), c = b + pick(rng, 10, 400), more = pick(rng, 5, 16) * 5,
              most = pick(rng, 1, 4) * 5;
    const double x = a + more / 100.0 * (b - a) + most / 100.0 * (c - b);
    return {f("Every call takes {}, {} or {} ms. {}% of the calls take longer than {} ms, and {}% take longer than {} "
              "ms. What is the average?",
              a, b, c, more, a, most, b),
            x, "ms",
            f("The average is the area under \"the share that takes longer than t\". It has three steps:\n{} · 1 + {} "
              "· {:.2f} + {} · {:.2f} = {:.4g} ms.",
              a, b - a, more / 100.0, c - b, most / 100.0, x)};
}

inline Problem held_until_timeout(Random& rng) {
    const int mean = pick(rng, 1, 30) * 100, timeout = mean / 2 * pick(rng, 1, 6);  // from half to three times the mean
    const double x = mean * (1 - std::exp(-static_cast<double>(timeout) / mean));
    return {f("A call lasts longer than t ms with the chance e^(−t/{:,}). Your client gives up after {:,} ms. For how "
              "many ms does a call hold a thread on average?",
              mean, timeout),
            x, "ms",
            f("The timeout cuts the tail off at {:,} ms. The area up to there:\n{:,} · (1 − e^(−{:,}/{:,})) = {:,.0f} "
              "ms. (Without a timeout: {:,} ms.)",
              timeout, mean, timeout, mean, x, mean)};
}

inline Problem lost_writes(Random& rng) {
    const int rate = pick(rng, 1, 90) * 100, delay = pick(rng, 2, 80) * 10;
    const double x = rate * delay / 1000.0;
    return {f("A region gets {:,} writes per second and copies them to a second region. The copy arrives {} ms later "
              "on average, but the delays vary a lot. The first region dies without a warning. How many writes are "
              "lost on average?",
              rate, delay),
            x, "writes",
            f("A write from s seconds ago is lost if it needs longer than s. Add up over all s: rate × area under "
              "\"longer than s\".\nThat area is the average delay, whatever the shape: {:,} · {:.2f} = {:,.0f} writes.",
              rate, delay / 1000.0, x)};
}

inline Problem simpson_by_hand(Random& rng) {
    const int step = pick(rng, 1, 10), first = pick(rng, 5, 50) * 10, middle = pick(rng, 10, 90) * 10,
              last = pick(rng, 5, 50) * 10;
    const double x = step * 60 / 3.0 * (first + 4 * middle + last);
    return {f("You know the request rate at three moments only: {} per second now, {} after {} min and {} after {} "
              "min. Estimate the number of requests in these {} minutes with Simpson's rule.",
              first, middle, step, last, 2 * step, 2 * step),
            x, "requests",
            f("h / 3 · (first + 4 · middle + last), with h = {} s:\n{} · ({} + 4 · {} + {}) = {:,.0f} requests.",
              60 * step, 20 * step, first, middle, last, x),
            0.005};
}

inline Problem which_tail(Random& rng) {
    const int choice = pick(rng, 0, 3);
    if (choice == 0)
        return {
            "Every session lasts at least 1 minute. The share that lasts longer than t minutes is 1/t. How long is a "
            "session on average?",
            0,
            "",
            "The average is the area under this tail. From 1 to 10, from 10 to 100, from 100 to 1,000 ... each piece "
            "has the same area, 2.3. The sum never stops.",
            0.02,
            {"There is no average: the area under the tail has no limit.", "1 minute", "2 minutes", "2.3 minutes"}};
    if (choice == 1)
        return {
            "Every call lasts at least 1 second. The share that lasts longer than t seconds is 1/t². How long is a "
            "call on average?",
            0,
            "",
            "The area under the tail: from 0 to 1 the share is 1, that gives 1 s. From 1 on, −1/t has the slope 1/t², "
            "so the area is 0 − (−1) = 1 s. Together 2 s.",
            0.02,
            {"2 seconds", "1 second", "There is no average.", "Half a second"}};
    if (choice == 2)
        return {
            "You cut a smooth area into twice as many strips. How much smaller does the error of Simpson's rule get?",
            0,
            "",
            "Its error shrinks with the fourth power of the width: 2 · 2 · 2 · 2 = 16.",
            0.02,
            {"About 16 times", "2 times", "4 times", "8 times"}};
    return {
        "Why does a C++ program call std::erfc for the chance to be more than 3 standard deviations above the mean?",
        0,
        "",
        "e^(−z²/2) has no antiderivative made of powers, roots, e and logarithms. The library uses an approximation "
        "with about 16 right digits instead.",
        0.02,
        {"There is no simple formula for the area under the bell curve.", "The formula is known, but too slow.",
         "The area is infinite.", "Because the chance is always 0.3%."}};
}

inline std::vector<review::Kind> problems() {
    return {{"integrals#area-and-accumulation", "server-hours", server_hours},
            {"integrals#area-and-accumulation", "rate-ramp", rate_ramp},
            {"integrals#area-and-accumulation", "queue-after-ramp", queue_after_ramp},
            {"integrals#area-and-accumulation", "sum-of-points", sum_of_points},
            {"integrals#undoing-the-derivative", "growing-rate", growing_rate},
            {"integrals#undoing-the-derivative", "fading-burst", fading_burst},
            {"integrals#undoing-the-derivative", "others-refresh", others_refresh},
            {"integrals#undoing-the-derivative", "viral-post", viral_post},
            {"integrals#undoing-the-derivative", "slope-and-area", slope_and_area},
            {"integrals#the-average-of-a-function", "sawtooth-level", sawtooth_level},
            {"integrals#the-average-of-a-function", "fresh-share", fresh_share},
            {"integrals#the-average-of-a-function", "labels-so-far", labels_so_far},
            {"integrals#the-average-of-a-function", "ten-day-window", ten_day_window},
            {"integrals#sums-and-integrals", "part-of-harmonic", part_of_harmonic},
            {"integrals#sums-and-integrals", "three-loops", three_loops},
            {"integrals#sums-and-integrals", "flat-popularity", flat_popularity},
            {"integrals#infinite-tails-and-numerical-areas", "mean-from-steps", mean_from_steps},
            {"integrals#infinite-tails-and-numerical-areas", "held-until-timeout", held_until_timeout},
            {"integrals#infinite-tails-and-numerical-areas", "lost-writes", lost_writes},
            {"integrals#infinite-tails-and-numerical-areas", "simpson-by-hand", simpson_by_hand},
            {"integrals#infinite-tails-and-numerical-areas", "which-tail", which_tail}};
}

}  // namespace integrals
