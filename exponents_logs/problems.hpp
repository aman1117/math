#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "review/problem.hpp"

namespace exponents_logs {

using namespace lab;
using review::Problem;

/// Whole-number answers: 59 must not pass for 60.
constexpr double EXACT = 0.001;

/// Steps of "times b", starting at 1, until x is reached.
inline int steps_up(double b, double x) {
    int n = 0;
    for (double v = 1; v < x; v *= b) ++n;
    return n;
}

// ---------------------------------------------------------------- exponents

inline Problem same_base(Random& rng) {
    const int bits = rng.choice(std::vector<int>{2, 3, 4, 5, 6, 8}), n = static_cast<int>(rng.randint(5, 64)),
              symbols = 1 << bits;
    return {f("A random token has {} characters. Each character is one of {} symbols, so there are {}^{} tokens. As a "
              "power of two that is 2 to the power of … ?",
              n, symbols, symbols, n),
            1.0 * bits * n, "",
            f("Give both the same base: {} = 2^{}.\n{}^{} = (2^{})^{}, and a power of a power multiplies the "
              "exponents: {} × {} = {}",
              symbols, bits, symbols, n, bits, n, bits, n, bits * n),
            EXACT};
}

inline Problem part_of_an_hour(Random& rng) {
    const int pct = static_cast<int>(rng.randint(40, 90)),
              minutes = rng.choice(std::vector<int>{10, 12, 15, 20, 30, 40, 45, 90, 120});
    const double x = 100 * std::pow(pct / 100.0, minutes / 60.0);
    return {
        f("A cheap cloud machine can be taken away at any moment, and every minute is equally risky. It survives one "
          "hour with probability {}%. With what probability does it survive {} minutes?",
          pct, minutes),
        x, "%",
        f("{} minutes are {} / 60 = {:.4g} hours, and that is the exponent:\n{:.2f}^{:.4g} = {:.4f}, that is {:.4g}%",
          minutes, minutes, minutes / 60.0, pct / 100.0, minutes / 60.0, x / 100, x),
        0.005};
}

inline Problem negative_power(Random& rng) {
    const int root = static_cast<int>(rng.randint(2, 10)), rank = root * root,
              first = static_cast<int>(rng.randint(2, 30)) * 1000;
    const double alpha = rng.choice(std::vector<double>{0.5, 1.0, 1.5}), power = std::pow(rank, alpha),
                 x = first / power;
    const std::string by_hand =
        alpha == 0.5   ? f("{}^0.5 is the root of {}, that is {}.", rank, rank, root)
        : alpha == 1.0 ? f("{}^1 = {}.", rank, rank)
                       : f("{}^1.5 = {}^1 × {}^0.5 = {} × {} = {:g}.", rank, rank, rank, rank, root, power);
    return {f("Requests fall with the popularity rank r of a key like r^−{:g}. The key with rank 1 gets {:,} requests "
              "per second. How many does the key with rank {} get?",
              alpha, first, rank),
            x, "per second",
            f("The minus sign means \"divide\": {}^−{:g} = 1 / {}^{:g}.\n{}\n{:,} / {:g} = {:.4g}", rank, alpha, rank,
              alpha, by_hand, first, power, x)};
}

// ---------------------------------------------------------------- exponential growth

inline Problem compound_growth(Random& rng) {
    const int pct = static_cast<int>(rng.randint(2, 12)), months = static_cast<int>(rng.randint(6, 30));
    const double factor = std::pow(1 + pct / 100.0, months), x = 100 * (factor - 1);
    return {f("The traffic of a service grows by {}% every month. By how many percent has it grown after {} months?",
              pct, months),
            x, "%",
            f("Every month multiplies by {:.2f}, so {} months multiply by {:.2f}^{} = {:.4g}.\nThat is {:.4g}% more. "
              "(Adding {} × {}% = {}% misses the growth on the growth.)",
              1 + pct / 100.0, months, 1 + pct / 100.0, months, factor, x, months, pct, months * pct)};
}

inline Problem doubling_time(Random& rng) {
    const double pct = static_cast<double>(rng.randint(10, 90)) / 10, x = std::log(2) / std::log(1 + pct / 100);
    const bool data = rng.below(2) == 0;
    return {data ? f("Your database grows by {:g}% a year. After about how many years is it twice as large?", pct)
                 : f("Your traffic grows by {:g}% a month. After about how many months has it doubled?", pct),
            x, data ? "years" : "months",
            f("Rule of 70: 70 / {:g} = {:.3g}.\nExactly: ln 2 / ln {:.4g} = {:.4g}", pct, 70 / pct, 1 + pct / 100, x),
            0.04};
}

inline Problem retry_tree(Random& rng) {
    const int users = rng.choice(std::vector<int>{1, 10, 20, 50, 100, 200}),
              tries = static_cast<int>(rng.randint(2, 5)), layers = static_cast<int>(rng.randint(2, 6));
    const double calls = std::pow(tries, layers), x = users * calls;
    return {f("{} user request{} through {} layers of services. When a call fails, every layer makes {} tries in "
              "total. The database below the last layer is down. How many calls does it get?",
              users, users == 1 ? " goes" : "s go", layers, tries),
            x, "calls",
            f("Every layer multiplies the calls by {}: {}^{} = {:,.0f} for one request.\n{} × {:,.0f} = {:,.0f}", tries,
              tries, layers, calls, users, calls, x),
            EXACT};
}

inline Problem backoff_wait(Random& rng) {
    const double base = rng.choice(std::vector<double>{0.1, 0.5, 1, 2, 5});
    const int cap = rng.choice(std::vector<int>{30, 60, 120, 300}), n = static_cast<int>(rng.randint(4, 11));
    const double raw = base * std::exp2(n - 1), x = std::min<double>(cap, raw);
    return {
        f("A client waits {:g} s before its first retry and doubles the wait before every further retry, but it never "
          "waits longer than {} s. How long does it wait before its {}th retry?",
          base, cap, n),
        x, "s",
        f("The first wait is doubled {} times: {:g} × 2^{} = {:,g} s.\n{}", n - 1, base, n - 1, raw,
          raw > cap ? f("That is above the cap, so it waits {} s.", cap) : f("That is below the cap of {} s.", cap)),
        EXACT};
}

// ---------------------------------------------------------------- logarithms

inline Problem bits_to_name(Random& rng) {
    const std::string thing = rng.choice(std::vector<std::string>{"users", "products", "files", "sensors", "words"});
    const double n = std::round(std::pow(10, rng.uniform(1.2, 3))) * std::pow(10, static_cast<double>(rng.below(7)));
    const int bits = steps_up(2, n);
    return {
        f("You give each of {:,.0f} {} its own number, written with a fixed number of bits. How many bits do you need?",
          n, thing),
        1.0 * bits, "bits",
        f("How many times must you double 1 to reach {:,.0f}? log2 = {:.2f}, rounded up: {}.\nCheck: 2^{} = {:,.0f} is "
          "too small, 2^{} = {:,.0f} is enough.",
          n, std::log2(n), bits, bits - 1, std::exp2(bits - 1), bits, std::exp2(bits)),
        EXACT};
}

inline Problem index_levels(Random& rng) {
    const int fan = rng.choice(std::vector<int>{50, 120, 150, 200, 300, 500}),
              per_page = rng.choice(std::vector<int>{50, 100, 200});
    const double rows = static_cast<double>(rng.randint(1, 9)) * std::pow(10, static_cast<double>(rng.randint(5, 11))),
                 leaves = std::ceil(rows / per_page);
    const int steps = steps_up(fan, leaves);
    return {f("A database index is a tree. The lowest pages hold {} rows each, and every page above them points to {} "
              "pages. The table has {:,.0f} rows. How many pages must be read to find one row?",
              per_page, fan, rows),
            steps + 1.0, "pages",
            f("The rows fill {:,.0f} lowest pages.\nHow many times must you multiply by {} to reach that? {:.2f} "
              "times, so {} steps down.\nTogether with the top page: {} pages",
              leaves, fan, std::log(leaves) / std::log(fan), steps, steps + 1),
            EXACT};
}

inline Problem how_long_until(Random& rng) {
    const int now = static_cast<int>(rng.randint(20, 45)), limit = static_cast<int>(rng.randint(60, 90)),
              pct = static_cast<int>(rng.randint(2, 12));
    const double k = static_cast<double>(limit) / now, x = std::log(k) / std::log(1 + pct / 100.0);
    return {f("A disk is {}% full, and the data grows by {}% a month. After how many months is the disk {}% full?", now,
              pct, limit),
            x, "months",
            f("The data must grow by the factor {} / {} = {:.4g}.\nHow many times must you multiply by {:.2f}? ln "
              "{:.4g} / ln {:.2f} = {:.4g} / {:.4g} = {:.4g}",
              limit, now, k, 1 + pct / 100.0, k, 1 + pct / 100.0, std::log(k), std::log(1 + pct / 100.0), x)};
}

inline Problem nats_to_bits(Random& rng) {
    const double nats = static_cast<double>(rng.randint(20, 600)) / 100, x = nats / std::log(2);
    return {f("A program computes its loss with std::log and prints {:.2f} per token. How many bits per token is that?",
              nats),
            x, "bits",
            f("std::log has the base e. To change to base 2, divide by ln 2:\n{:.2f} / 0.6931 = {:.4g}", nats, x),
            0.01};
}

// ---------------------------------------------------------------- rules of logarithms

inline Problem log_by_hand(Random& rng) {
    const int twos = static_cast<int>(rng.randint(0, 4)), threes = static_cast<int>(rng.randint(twos == 0 ? 1 : 0, 3)),
              tens = static_cast<int>(rng.randint(twos + threes == 1 ? 1 : 0, 7));
    const double n = std::pow(2, twos) * std::pow(3, threes) * std::pow(10, tens),
                 x = twos * 0.301 + threes * 0.477 + tens;
    std::vector<std::string> factors, terms;
    const auto add = [&](int k, const std::string& base, const std::string& log) {  // base^k; a power 0 is left out
        if (k == 0) return;
        factors.push_back(k == 1 ? base : f("{}^{}", base, k));
        terms.push_back(base == "10" ? f("{}", k) : k == 1 ? log : f("{} × {}", k, log));
    };
    add(twos, "2", "0.301");
    add(threes, "3", "0.477");
    add(tens, "10", "1");
    return {f("Without a calculator: what is log10 of {:,.0f}? You know log10 2 = 0.301 and log10 3 = 0.477.", n), x,
            "",
            f("{:,.0f} = {}. Products become sums and powers become factors:\n{} = {:.4g}", n, join(factors, " × "),
              join(terms, " + "), x),
            0.004};
}

inline Problem password_bits(Random& rng) {
    const auto [what, size] =
        rng.choice(std::vector<std::pair<std::string, int>>{{"digits", 10},
                                                            {"lowercase letters", 26},
                                                            {"letters and digits (62 symbols)", 62},
                                                            {"printable characters (95 symbols)", 95},
                                                            {"words from a list of 7,776", 7776}});
    const int n = static_cast<int>(size > 1000 ? rng.randint(3, 9) : rng.randint(6, 20));
    const double x = n * std::log2(size);
    return {f("A password is made of {} random {}. How many bits of randomness is that? (That is the base-2 logarithm "
              "of the number of possible passwords.)",
              n, what),
            x, "bits",
            f("There are {:,}^{} passwords. The power becomes a factor:\nlog2({:,}^{}) = {} × log2 {:,} = {} × {:.3f} "
              "= {:.4g}",
              size, n, size, n, n, size, n, std::log2(size), x),
            0.01};
}

inline Problem which_rule(Random& rng) {
    switch (rng.below(4)) {
        case 0:
            return {"Which one is equal to log(a) + log(b)?",
                    0,
                    "",
                    "Adding exponents multiplies powers, so adding logarithms multiplies the numbers: log(a · b).",
                    0.02,
                    {"log(a · b)", "log(a + b)", "log(a) · log(b)", "log(a) / log(b)"}};
        case 1:
            return {
                "Two models give an answer the probabilities p and q. A program prints log p − log q. What does it "
                "compare?",
                0,
                "",
                "log p − log q = log(p / q). It is 0 if both are equal, and log 2 if p is twice as large.",
                0.02,
                {"their ratio p / q", "their difference p − q", "their product p · q", "their sum p + q"}};
        case 2:
            return {
                "What happens to log2 x when x becomes 8 times as large?",
                0,
                "",
                "log2(8 · x) = log2 8 + log2 x = 3 + log2 x. Eight times is three doublings.",
                0.02,
                {"It grows by 3.", "It becomes 8 times as large.", "It becomes 3 times as large.", "It grows by 8."}};
        default:
            return {"What is −ln(1/50)?",
                    0,
                    "",
                    "Turning a number over changes the sign of its logarithm: ln(1/50) = −ln 50. This is the loss of a "
                    "guess among 50 classes.",
                    0.02,
                    {"ln 50, about 3.9", "1 / ln 50, about 0.26", "−ln 50, about −3.9", "50"}};
    }
}

// ---------------------------------------------------------------- e and ln

inline Problem first_loss(Random& rng) {
    const int classes = static_cast<int>(rng.below(2) ? rng.randint(3, 200) : rng.randint(2, 130) * 1000);
    const double x = std::log(classes);
    return {f("A classifier has {:,} classes. Before the training it gives every class the same probability. What loss "
              "(natural logarithm) should the first line of the log show?",
              classes),
            x, "",
            f("Every class gets 1/{:,}. The loss is −ln(1/{:,}) = ln {:,} = {:.4g}", classes, classes, classes, x),
            0.01};
}

inline Problem empty_share(Random& rng) {
    const int slots = rng.choice(std::vector<int>{1000, 2000, 5000, 10000, 1000000}),
              tenths = static_cast<int>(rng.randint(3, 30));
    const double ratio = tenths / 10.0, throws = slots * ratio, x = 100 * std::exp(-ratio);
    return {f("{:,.0f} requests hit {:,} servers. Every request picks its server at random. About what share of the "
              "servers gets no request at all?",
              throws, slots),
            x, "%",
            f("One server is missed every time with probability (1 − 1/{:,})^{:,.0f}.\nFor a small risk that is e to "
              "the power of −{:,.0f}/{:,} = e^−{:g} = {:.4g}%",
              slots, throws, throws, slots, ratio, x)};
}

// ---------------------------------------------------------------- decay

inline Problem half_life_left(Random& rng) {
    const int H = static_cast<int>(rng.randint(2, 15)) * 2, halves = static_cast<int>(rng.randint(1, 8)),
              start = static_cast<int>(rng.randint(2, 40)) * 100;
    const double t = H * halves / 2.0, x = start * std::exp2(-halves / 2.0);
    return {f("A counter forgets with a half-life of {} days. Today it shows {:,}, and nothing new happens. What does "
              "it show after {:g} days?",
              H, start, t),
            x, "",
            f("{:g} days are {:g} / {} = {:g} half-lives.\n{:,} × 2^−{:g} = {:.4g}", t, t, H, halves / 2.0, start,
              halves / 2.0, x)};
}

inline Problem one_number_score(Random& rng) {
    const int H = static_cast<int>(rng.randint(2, 24)), k = static_cast<int>(rng.randint(1, 3)),
              old = static_cast<int>(rng.randint(3, 60)) * 8, fresh = static_cast<int>(rng.randint(5, 200));
    const double x = old / std::exp2(k) + fresh;
    return {f("A trend score has a half-life of {} hours. Its value was {} when it was last updated. Now, {} hours "
              "later, {} new clicks arrive, and each one counts 1. What is the new score?",
              H, old, k * H, fresh),
            x, "",
            f("{} hours are {} half-li{}: {} becomes {:g}.\nAdd the new clicks: {:g} + {} = {:g}", k * H, k,
              k == 1 ? "fe" : "ves", old, old / std::exp2(k), old / std::exp2(k), fresh, x)};
}

inline Problem time_constant(Random& rng) {
    const int tau = rng.choice(std::vector<int>{100, 200, 500, 1000, 2000}),
              tenths = static_cast<int>(rng.randint(2, 35));
    const double dt = tau * tenths / 10.0, x = 100 * std::exp(-tenths / 10.0);
    return {f("A load balancer keeps a moving average of the latency. An old value counts e^(−t/τ) after t ms, with τ "
              "= {} ms. How much of its weight is left after {:g} ms?",
              tau, dt),
            x, "%",
            f("t / τ = {:g} / {} = {:g}.\ne^−{:g} = {:.4f}, that is {:.4g}%", dt, tau, tenths / 10.0, tenths / 10.0,
              x / 100, x)};
}

// ---------------------------------------------------------------- log scales

inline Problem slope_is_the_exponent(Random& rng) {
    const double k = rng.choice(std::vector<double>{-3, -2, -1.5, -1, -0.5, 0.5, 1, 1.5, 2, 3}),
                 x1 = rng.choice(std::vector<double>{1, 2, 5, 10, 50}),
                 y1 = static_cast<double>(rng.randint(2, 9)) * (k < 0 ? 1e6 : 1);
    const double x2 = x1 * 100, y2 = y1 * std::pow(100, k);
    return {f("Both axes of a chart are logarithmic. A straight line goes through the points ({:,g} | {:,.10g}) and "
              "({:,g} | {:,.10g}). So y is proportional to x to the power of … ?",
              x1, y1, x2, y2),
            k, "",
            f("Count factors of ten. To the right: {:,g} / {:,g} = 100, that is 2 of them.\n{}\nThe slope is the "
              "exponent: {:g} / 2 = {:g}",
              x2, x1,
              k > 0 ? f("Up: {:g} of them.", 2 * k) : f("Down: {:g} of them, so count them as {:g}.", -2 * k, 2 * k),
              2 * k, k)};
}

inline Problem middle_of_a_log_axis(Random& rng) {
    const int lo = rng.choice(std::vector<int>{1, 2, 3, 5, 10, 20, 40}),
              k = rng.choice(std::vector<int>{2, 3, 5, 10, 20, 100});
    const double x = 1.0 * lo * k, hi = x * k;
    return {f("On a logarithmic axis, which number lies exactly in the middle between {} and {:,.0f}?", lo, hi), x, "",
            f("Equal distances are equal factors. The whole way is the factor {:,}, so half of the way is its root, "
              "{}.\n{} × {} = {:,.0f}",
              k * k, k, lo, k, x),
            0.01};
}

inline Problem which_axes(Random& rng) {
    const std::vector<std::string> all = {"an exponential law such as y = 5 · 2^x", "a power law such as y = 5 · x^2",
                                          "a straight-line law such as y = 5 + 2 · x",
                                          "a logarithm such as y = 5 + log x"};
    if (rng.below(2) == 0)
        return {
            "A chart has a normal x axis and a logarithmic y axis. The points lie on a straight line that goes up. "
            "What kind of law is it?",
            0,
            "",
            "log y grows by the same amount for every step in x, so y is multiplied by the same factor in every step.",
            0.02,
            all};
    return {
        "Both axes of a chart are logarithmic. The points lie on a straight line with slope 2. What kind of law is it?",
        0,
        "",
        "log y = log c + 2 · log x means y = c · x^2. On log-log axes the slope is the exponent.",
        0.02,
        {all[1], all[0], all[2], all[3]}};
}

// ---------------------------------------------------------------- softmax

inline Problem two_scores(Random& rng) {
    const double a = static_cast<double>(rng.randint(-20, 40)) / 10,
                 gap = static_cast<double>(rng.randint(2, 25)) / 10 * (rng.below(2) ? 1 : -1),
                 T = rng.choice(std::vector<double>{0.5, 1, 2});
    const double b = a - gap, x = 100 / (1 + std::exp(-gap / T));
    return {f("A language model chooses between two tokens with the scores {:.1f} and {:.1f}. The temperature is {:g}. "
              "What is the probability of the first token?",
              a, b, T),
            x, "%",
            f("Only the difference counts: {:.1f}. Divide it by T: {:g}.\n1 / (1 + e^({:g})) = {:.4g}%", gap, gap / T,
              -gap / T, x)};
}

inline Problem three_scores(Random& rng) {
    const int a = static_cast<int>(rng.randint(0, 4)), b = static_cast<int>(rng.randint(-2, 3)),
              c = static_cast<int>(rng.randint(-2, 3));
    const double ea = std::exp(a), eb = std::exp(b), ec = std::exp(c), x = 100 * ea / (ea + eb + ec);
    return {f("A network gives three classes the scores {}, {} and {}. What probability does the softmax give to the "
              "first class?",
              a, b, c),
            x, "%",
            f("e to the power of each score: {:.4g}, {:.4g}, {:.4g}. The sum is {:.4g}.\n{:.4g} / {:.4g} = {:.4g}%", ea,
              eb, ec, ea + eb + ec, ea, ea + eb + ec, x)};
}

inline Problem sharpen_shares(Random& rng) {
    const int a = static_cast<int>(rng.randint(8, 14)), b = static_cast<int>(rng.randint(3, 5)), c = 20 - a - b;
    const double sum = a * a + b * b + c * c, x = 100 * a * a / sum;
    return {f("At temperature 1 a model gives three tokens the probabilities {:.2f}, {:.2f} and {:.2f}. You sample "
              "with temperature 0.5. What is the probability of the first token now?",
              a / 20.0, b / 20.0, c / 20.0),
            x, "%",
            f("Raise every probability to the power 1/T = 2 and divide by the new sum:\n{:.4f} / ({:.4f} + {:.4f} + "
              "{:.4f}) = {:.4g}%",
              a * a / 400.0, a * a / 400.0, b * b / 400.0, c * c / 400.0, x)};
}

inline Problem same_for_all(Random& rng) {
    if (rng.below(2) == 0)
        return {"You add 100 to every score before a softmax. What happens to the probabilities?",
                0,
                "",
                "Every exponential becomes e^100 times as large, and so does their sum. The factor cancels. Only "
                "differences between scores count.",
                0.02,
                {"Nothing changes.", "The largest one gets almost everything.", "They all move closer together.",
                 "They all become 100 times as large."}};
    return {"You multiply every score by 3 before a softmax. What happens to the probabilities?",
            0,
            "",
            "All differences become 3 times as large. That is the same as a temperature of 1/3: the best score wins "
            "more clearly.",
            0.02,
            {"The largest one gets a larger share.", "Nothing changes.", "They all move closer together.",
             "They all become 3 times as large."}};
}

inline Problem gate_bias(Random& rng) {
    const int pct = static_cast<int>(rng.randint(60, 99));
    const double x = std::log(pct / (100.0 - pct));
    return {f("A gate is the sigmoid of a bias b. You want it to be {:.2f} at the start. Which b do you need?",
              pct / 100.0),
            x, "",
            f("Go backwards with the log-odds: b = ln(p / (1 − p)) = ln({:.2f} / {:.2f}) = ln {:.4g} = {:.4g}",
              pct / 100.0, 1 - pct / 100.0, pct / (100.0 - pct), x)};
}

inline std::vector<review::Kind> problems() {
    return {{"exponents_logs#exponents", "same-base", same_base},
            {"exponents_logs#exponents", "part-of-an-hour", part_of_an_hour},
            {"exponents_logs#exponents", "negative-power", negative_power},
            {"exponents_logs#exponential-growth", "compound-growth", compound_growth},
            {"exponents_logs#exponential-growth", "doubling-time", doubling_time},
            {"exponents_logs#exponential-growth", "retry-tree", retry_tree},
            {"exponents_logs#exponential-growth", "backoff-wait", backoff_wait},
            {"exponents_logs#logarithms", "bits-to-name", bits_to_name},
            {"exponents_logs#logarithms", "index-levels", index_levels},
            {"exponents_logs#logarithms", "how-long-until", how_long_until},
            {"exponents_logs#logarithms", "nats-to-bits", nats_to_bits},
            {"exponents_logs#rules-of-logarithms", "log-by-hand", log_by_hand},
            {"exponents_logs#rules-of-logarithms", "password-bits", password_bits},
            {"exponents_logs#rules-of-logarithms", "which-rule", which_rule},
            {"exponents_logs#the-number-e-and-the-natural-logarithm", "first-loss", first_loss},
            {"exponents_logs#the-number-e-and-the-natural-logarithm", "empty-share", empty_share},
            {"exponents_logs#exponential-decay-and-half-life", "half-life-left", half_life_left},
            {"exponents_logs#exponential-decay-and-half-life", "one-number-score", one_number_score},
            {"exponents_logs#exponential-decay-and-half-life", "time-constant", time_constant},
            {"exponents_logs#log-scales-and-log-log-plots", "slope-is-the-exponent", slope_is_the_exponent},
            {"exponents_logs#log-scales-and-log-log-plots", "middle-of-a-log-axis", middle_of_a_log_axis},
            {"exponents_logs#log-scales-and-log-log-plots", "which-axes", which_axes},
            {"exponents_logs#softmax-temperature-and-log-sum-exp", "two-scores", two_scores},
            {"exponents_logs#softmax-temperature-and-log-sum-exp", "three-scores", three_scores},
            {"exponents_logs#softmax-temperature-and-log-sum-exp", "sharpen-shares", sharpen_shares},
            {"exponents_logs#softmax-temperature-and-log-sum-exp", "same-for-all", same_for_all},
            {"exponents_logs#softmax-temperature-and-log-sum-exp", "gate-bias", gate_bias}};
}

}  // namespace exponents_logs
