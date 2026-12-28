#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "review/problem.hpp"

namespace expectation {

using namespace lab;
using review::Problem;

inline Problem cache_latency(Random& rng) {
    const int hit = static_cast<int>(rng.randint(70, 98)), fast = static_cast<int>(rng.randint(1, 5)),
              slow = static_cast<int>(rng.randint(4, 20)) * 10;
    const double p = hit / 100.0, x = p * fast + (1 - p) * slow;
    return {f("A cache answers {}% of all reads in {} ms. The other reads go to the database and take {} ms. What is "
              "the average read time?",
              hit, fast, slow),
            x, "ms",
            f("Each value times its probability, added up:\n{:.2f} × {} + {:.2f} × {} = {:.2f} + {:.2f} = {:.2f} ms", p,
              fast, 1 - p, slow, p * fast, (1 - p) * slow, x)};
}

inline Problem expected_failures(Random& rng) {
    const int calls = static_cast<int>(rng.randint(2, 40)) * 50;
    const double pct = static_cast<double>(rng.randint(1, 30)) / 10;
    const double x = calls * pct / 100;
    return {f("A batch job makes {:,} calls. Each call fails with probability {:.1f}%. During an outage many of them "
              "fail together, so they are NOT independent. How many failed calls "
              "do you expect per batch, on average?",
              calls, pct),
            x, "calls",
            f("Count 1 for a failed call and 0 for a good one. Each of these numbers has the expected value "
              "{:.3f}.\nExpected values add up even when the calls depend on each other:\n"
              "{:,} × {:.3f} = {:.4g}",
              pct / 100, calls, pct / 100, x)};
}

inline Problem variance_by_hand(Random& rng) {
    const int m = static_cast<int>(rng.randint(10, 60)), a = static_cast<int>(rng.randint(1, 9)),
              b = static_cast<int>(rng.randint(1, 9));
    const std::vector<int> v = {m - a, m + b, m + a, m - b};
    const double x = (2.0 * a * a + 2.0 * b * b) / 4;
    return {f("What is the variance of these four numbers (they are all the data there is)?  {}, {}, {}, {}", v[0],
              v[1], v[2], v[3]),
            x, "",
            f("Mean: {}.\nDistances: {}, {}, {}, {}. Squares: {}, {}, {}, {}.\nTheir average: {} / 4 = {:.4g}", m, -a,
              b, a, -b, a * a, b * b, a * a, b * b, 2 * a * a + 2 * b * b, x)};
}

inline Problem far_away(Random& rng) {
    const int k = static_cast<int>(rng.randint(2, 6)), sd = static_cast<int>(rng.randint(5, 30)),
              x = static_cast<int>(rng.randint(5, 60)) * 10;
    const int n = x * k * k, mean = ((k * sd + 9) / 10 + static_cast<int>(rng.randint(0, 9))) *
                                    10;  // the limit is a whole number, and no time can be negative
    return {f("{:,} response times have the mean {} ms and the standard deviation {} ms. You know nothing else about "
              "them. At most how many of them can be {} ms or more away from the mean?",
              n, mean, sd, k * sd),
            static_cast<double>(x), "",
            f("{} ms is {} standard deviations ({} / {}).\nAt most 1/k² = 1/{} of all values can be that far away: "
              "{:,} / {} = {}",
              k * sd, k, k * sd, sd, k * k, n, k * k, x)};
}

inline Problem sd_after_change(Random& rng) {
    const int mean = static_cast<int>(rng.randint(20, 90)), sd = static_cast<int>(rng.randint(2, 15)),
              shift = static_cast<int>(rng.randint(5, 50)), scale = static_cast<int>(rng.randint(2, 9));
    const double x = scale * sd;
    return {f("A sensor delivers numbers with mean {} and standard deviation {}. Your code computes {} × value + {}. "
              "What is the standard deviation of the result?",
              mean, sd, scale, shift),
            x, "",
            f("Adding {} moves all values together: the distances stay the same.\nMultiplying by {} makes every "
              "distance {} times as long: {} × {} = {:.4g}",
              shift, scale, scale, scale, sd, x)};
}

inline Problem sample_variance(Random& rng) {
    const int m = static_cast<int>(rng.randint(10, 60)), a = static_cast<int>(rng.randint(1, 8)), n = 3;
    const double x = 2.0 * a * a / (n - 1);
    return {f("You time three requests out of millions: {}, {} and {} ms. Estimate the variance of ALL requests, so "
              "that the estimate is right on average.",
              m - a, m, m + a),
            x, "",
            f("The mean of the sample is {}. The squares are {}, 0 and {}, together {}.\nIt is a sample that stands "
              "for something bigger, so divide by N − 1 = 2: {} / 2 = {:.4g}",
              m, a * a, a * a, 2 * a * a, 2 * a * a, x)};
}

inline Problem pooled_servers(Random& rng) {
    const int root = static_cast<int>(rng.randint(2, 12)), pct = static_cast<int>(rng.randint(10, 60));
    const int n = root * root;
    const double x = pct / static_cast<double>(root);
    return {f("The load of one server has a standard deviation of {}% of its mean. {} such servers with independent "
              "loads sit behind one load balancer. What is the standard deviation of the total "
              "load, in % of its mean?",
              pct, n),
            x, "%",
            f("The mean grows {} times. Variances add, so the variance grows {} times and the standard deviation only "
              "√{} = {} times.\nThe ratio shrinks by {} / {} = 1/{}: {}% / {} = {:.4g}%",
              n, n, n, root, root, n, root, pct, root, x)};
}

inline Problem dot_product_spread(Random& rng) {
    const int root = static_cast<int>(rng.randint(2, 32)), d = root * root;
    const double x = root;
    return {f("Two random vectors have {} entries each. All entries are independent, with mean 0 and variance 1. What "
              "is the standard deviation of their dot product?",
              d),
            x, "",
            f("The dot product adds {} products. Each product has variance 1 × 1 = 1, and variances of independent "
              "terms add: variance {}.\nStandard deviation: √{} = {:.4g}. "
              "(This is why attention divides by √d.)",
              d, d, d, x)};
}

inline Problem correlation_meaning(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "The correlation between the number of deployments and the number of incidents per week is 0.9. What "
            "follows?",
            0,
            "",
            "A correlation says that two numbers move together. The reason can be a third one, for example how busy "
            "the week was.",
            0.02,
            {"In weeks with many deployments there are usually many incidents.", "Deployments cause incidents.",
             "90% of all deployments cause an incident.", "Fewer deployments would mean fewer incidents."}};
    if (choice == 1)
        return {
            "X is −1, 0 or 1 with equal probability, and Y = X². The covariance of X and Y is 0. Are they independent?",
            0,
            "",
            "Knowing X tells you Y exactly, so they are dependent. Covariance only sees relations along a straight "
            "line; here the plus and minus sides cancel.",
            0.02,
            {"No: covariance 0 only means that there is no straight-line relation.",
             "Yes: covariance 0 means independent.", "Yes, because their averages are different.",
             "You cannot tell from X."}};
    return {
        "You measure latency in seconds instead of milliseconds. What happens to its correlation with the request "
        "rate?",
        0,
        "",
        "Correlation divides by both standard deviations, so units cancel. The covariance, in contrast, becomes 1000 "
        "times smaller.",
        0.02,
        {"It stays the same.", "It becomes 1000 times smaller.", "It becomes 1000 times larger.",
         "It changes its sign."}};
}

inline Problem more_unusual(Random& rng) {
    const int m = static_cast<int>(rng.randint(10, 40)) * 10, s = static_cast<int>(rng.randint(4, 25)),
              z10 = static_cast<int>(rng.randint(10, 45));
    const double v = m + s * z10 / 10.0;
    return {
        f("Latency is usually {} ms with a standard deviation of {} ms. Right now it is {:g} ms. What is its z-score?",
          m, s, v),
        z10 / 10.0, "",
        f("How many standard deviations above the mean?\n({:g} − {}) / {} = {:.4g}", v, m, s, z10 / 10.0)};
}

inline Problem average_on_a_curve(Random& rng) {
    const int lo = static_cast<int>(rng.randint(2, 12)) * 5, hi = static_cast<int>(rng.randint(16, 19)) * 5;
    const double a = 1 / (1 - lo / 100.0), b = 1 / (1 - hi / 100.0), x = (a + b) / 2, at = 1 / (1 - (lo + hi) / 200.0);
    return {f("The response time of a server is 1/(1 − load), where 1 means an empty server. It runs at {}% load "
              "during half of the day and at {}% during the other half. What is the average "
              "response time over the day, if every hour counts the same?",
              lo, hi),
            x, "",
            f("Average the times, not the loads:\n1/(1 − {:.2f}) = {:.2f} and 1/(1 − {:.2f}) = {:.2f}, average "
              "{:.2f}.\n(At the average load of {:g}% the formula gives only {:.2f}: a curve that bends upward "
              "punishes the busy half.)",
              lo / 100.0, a, hi / 100.0, b, x, (lo + hi) / 2.0, at)};
}

inline Problem two_kinds_of_requests(Random& rng) {
    const int reads = static_cast<int>(rng.randint(60, 95)), fast = static_cast<int>(rng.randint(2, 20)),
              slow = static_cast<int>(rng.randint(30, 200));
    const double p = reads / 100.0, x = p * fast + (1 - p) * slow;
    return {f("{}% of the requests are reads and take {} ms on average. The rest are writes and take {} ms on average. "
              "What is the average over all requests?",
              reads, fast, slow),
            x, "ms",
            f("Weight each group by its share:\n{:.2f} × {} + {:.2f} × {} = {:.2f} ms. (The plain average of the two "
              "averages, {:g} ms, would be wrong.)",
              p, fast, 1 - p, slow, x, (fast + slow) / 2.0)};
}

inline Problem tries_until_success(Random& rng) {
    const int fail = static_cast<int>(rng.randint(5, 85));
    const double q = fail / 100.0, x = 1 / (1 - q);
    return {f("A job fails with probability {}% and is started again until it succeeds. The tries are independent. How "
              "many starts does it need on average?",
              fail),
            x, "starts",
            f("Let E be the answer. The first start always happens; with probability {:.2f} we are back at the "
              "beginning:\nE = 1 + {:.2f} · E, so E = 1 / (1 − {:.2f}) = {:.4g}",
              q, q, q, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"expectation#expected-value", "cache-latency", cache_latency},
            {"expectation#linearity-of-expectation", "expected-failures", expected_failures},
            {"expectation#variance", "variance-by-hand", variance_by_hand},
            {"expectation#standard-deviation", "far-away", far_away},
            {"expectation#standard-deviation", "sd-after-change", sd_after_change},
            {"expectation#n-or-n-minus-1", "sample-variance", sample_variance},
            {"expectation#adding-random-quantities", "pooled-servers", pooled_servers},
            {"expectation#adding-random-quantities", "dot-product-spread", dot_product_spread},
            {"expectation#covariance-and-correlation", "correlation-meaning", correlation_meaning},
            {"expectation#standardising", "more-unusual", more_unusual},
            {"expectation#jensens-inequality", "average-on-a-curve", average_on_a_curve},
            {"expectation#averages-of-averages-total-expectation", "two-kinds-of-requests", two_kinds_of_requests},
            {"expectation#averages-of-averages-total-expectation", "tries-until-success", tries_until_success}};
}

}  // namespace expectation
