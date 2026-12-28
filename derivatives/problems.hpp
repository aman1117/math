#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "derivatives/slopes.hpp"
#include "review/problem.hpp"

namespace derivatives {

using namespace lab;
using review::Problem;

/// A number for the middle of a formula: negative numbers get brackets.
inline std::string in_formula(double x) { return x < 0 ? f("({:g})", x) : f("{:g}", x); }
/// The factor in front of a letter: "3x", but "x" and not "1x".
inline std::string factor(int k) { return k == 1 ? "" : f("{}", k); }

// ---------------------------------------------------------------- limits

inline Problem tries_when_all_fail(Random& rng) {
    const int k = static_cast<int>(rng.randint(2, 8)), wait = static_cast<int>(rng.randint(2, 40)) * 25;
    return {f("A client tries a request at most {} times and waits {} ms for each try. If a try fails with probability "
              "p, it makes (1 − p^{}) / (1 − p) tries on average. Now the service is completely "
              "down: p = 1, and the formula is 0/0. How long does one client try?",
              k, wait, k),
            static_cast<double>(k * wait), "ms",
            f("Come closer to p = 1 instead: (1 − p^{}) / (1 − p) = 1 + p + p² + … has {} terms, and each of them goes "
              "to 1.\nSo the limit is {} tries, and {} × {} = {:,} ms.",
              k, k, k, k, wait, k * wait)};
}

inline Problem close_to_the_ceiling(Random& rng) {
    const int fixed = static_cast<int>(rng.randint(1, 8)), link = static_cast<int>(rng.randint(1, 10)) * 50,
              gap = static_cast<int>(rng.choice(std::vector<int>{1, 2, 4, 5, 10, 20}));
    const double x = link * fixed / 1000.0 * (100.0 / gap - 1);
    return {
        f("Each request costs a fixed {} ms, plus the time of its bytes on a link with {} MB/s. Larger requests bring "
          "the throughput closer to {} MB/s, but never up to it. How large must a request be so that only {}% "
          "of the link speed is missing?",
          fixed, link, link, gap),
        x, "MB",
        f("The missing share is fixed time / whole time. It is {}% if the whole time is {:g} times {} ms = {:g} "
          "ms.\nThen {:g} ms are left for the bytes: {:g} ms × {} MB/s = {:.4g} MB",
          gap, 100.0 / gap, fixed, fixed * 100.0 / gap, fixed * (100.0 / gap - 1), fixed * (100.0 / gap - 1), link, x)};
}

inline Problem limit_of_a_ratio(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 12)), b = static_cast<int>(rng.randint(1, 30)),
              c = static_cast<int>(rng.randint(2, 9)), d = static_cast<int>(rng.randint(1, 30));
    const double x = static_cast<double>(a) / c;
    return {f("A formula says ({}n + {}) / ({}n + {}). Which number does it approach when n becomes larger and larger?",
              a, b, c, d),
            x, "",
            f("Divide the top and the bottom by n: ({} + {}/n) / ({} + {}/n).\nThe parts with /n go to 0, so {} / {} = "
              "{:.4g} is left.",
              a, b, c, d, a, c, x)};
}

// ---------------------------------------------------------------- the derivative

inline Problem quotient_of_a_nudge(Random& rng) {
    const int x = static_cast<int>(rng.randint(2, 5)), w = static_cast<int>(rng.randint(1, 6)),
              error = static_cast<int>(rng.randint(1, 6)) * (rng.below(2) ? 1 : -1), y = x * w - error;
    const double s = 2.0 * error * x;
    return {f("A small network predicts {}·w. The right answer is {}, and the loss is the squared error. The weight is "
              "w = {} now. You move the weight by smaller and smaller steps h. Which number does "
              "(change of the loss) / h approach?",
              x, y, w),
            s, "",
            f("The error now is {}·{} − {} = {}. After the step it is {} + {}h.\nIts square is {} + {}h + {}h². Take "
              "away {}, divide by h: {} + {}h.\nFor h → 0 this is {:g}. (A {} slope: more weight, {} loss.)",
              x, w, in_formula(y), error, error, x, error * error, in_formula(2 * error * x), x * x, error * error,
              in_formula(2 * error * x), x * x, s, s > 0 ? "positive" : "negative", s > 0 ? "more" : "less")};
}

inline Problem rate_from_a_counter(Random& rng) {
    const int minutes = static_cast<int>(rng.randint(1, 10)), from = static_cast<int>(rng.randint(1000, 90000)),
              per_second = static_cast<int>(rng.randint(3, 400));
    const int to = from + per_second * 60 * minutes;
    return {f("A request counter shows {:,}. {} minute{} later it shows {:,}. What is the average number of requests "
              "per second in between?",
              from, minutes, minutes == 1 ? "" : "s", to),
            static_cast<double>(per_second), "requests/s",
            f("Change of the output divided by change of the input:\n({:,} − {:,}) / ({} × 60 s) = {:,} / {} = {}", to,
              from, minutes, to - from, 60 * minutes, per_second)};
}

inline Problem speed_right_now(Random& rng) {
    const int t = static_cast<int>(rng.randint(2, 30)) * 10, c = static_cast<int>(rng.randint(1, 12));
    const double per = c / 20.0, x = 2 * per * t;
    return {f("After a bad release the backlog grows like {:g}·t² messages, where t is the time in seconds. How fast "
              "does it grow at the moment t = {} s?",
              per, t),
            x, "messages/s",
            f("{:g}·(t + h)² − {:g}·t² = {:g}·(2th + h²). Divide by h: {:g}·(2t + h), and for h → 0 {:g}·2t.\nAt t = "
              "{}: {:g} × {} = {:g} messages/s. (The average since the start is only half of that.)",
              per, per, per, per, per, t, per, 2 * t, x)};
}

// ---------------------------------------------------------------- rules

inline Problem slope_of_a_polynomial(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 5)), b = static_cast<int>(rng.randint(1, 9)),
              c = static_cast<int>(rng.randint(1, 20)), x = static_cast<int>(rng.randint(1, 5));
    const double s = 3.0 * a * x * x - 2.0 * b * x + c;
    return {f("What is the slope of {}x³ − {}x² + {}x at x = {}?", factor(a), factor(b), factor(c), x), s, "",
            f("The power comes to the front and goes down by one: {}x² − {}x + {}.\nAt x = {}: {} − {} + {} = {:g}",
              3 * a, 2 * b, c, x, 3 * a * x * x, 2 * b * x, c, s)};
}

inline Problem growing_bandwidth(Random& rng) {
    const int u = static_cast<int>(rng.randint(2, 40)) * 50, du = static_cast<int>(rng.randint(1, 12)) * 5,
              v = static_cast<int>(rng.randint(5, 90)), dv = static_cast<int>(rng.randint(1, 6));
    const double x = du * v + u * dv;
    return {f("A service gets {:,} requests per second, and this grows by {} every month. A response has {} KB, and "
              "this grows by {} KB every month. How fast does the bandwidth grow at the moment?",
              u, du, v, dv),
            x, "KB/s per month",
            f("Bandwidth = requests × size, so use the product rule: slope of the first × second + first × slope of "
              "the second.\n{} × {} + {:,} × {} = {:,} + {:,} = {:,.0f} KB/s per month",
              du, v, u, dv, du * v, u * dv, x)};
}

inline Problem cost_per_user(Random& rng) {
    const int users = static_cast<int>(rng.randint(2, 20)) * 1000, per_user = static_cast<int>(rng.randint(2, 12)),
              cost = users * per_user;
    const int new_users = static_cast<int>(rng.randint(1, 9)) * 50,
              same = per_user * new_users;  // with this much more money the cost per user would not change
    const int extra = same + static_cast<int>(rng.randint(1, 9)) * 50 * (same > 500 && rng.below(2) ? -1 : 1);
    const double x = 100.0 * (static_cast<double>(extra) * users - static_cast<double>(cost) * new_users) /
                     (static_cast<double>(users) * users);
    return {f("A service costs {:,} dollars per month, and this grows by {:,} dollars every month. It has {:,} users, "
              "and this grows by {} every month. How fast does the cost per user change, in cents per month? "
              "(Minus means that it falls.)",
              cost, extra, users, new_users),
            x, "cents",
            f("Quotient rule: (slope of the top × bottom − top × slope of the bottom) / bottom².\n({:,} × {:,} − {:,} "
              "× {}) / {:,}² = {:.4g} dollars = {:.4g} cents per month",
              extra, users, cost, new_users, users, x / 100, x)};
}

// ---------------------------------------------------------------- the chain rule

inline Problem chain_of_costs(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 12)), b = static_cast<int>(rng.randint(2, 30)),
              c = static_cast<int>(rng.randint(1, 9));
    const double x = a * b * c / 10.0;
    return {f("One more user means {} more requests per minute. One more request per minute means {} KB/s more "
              "traffic. One more KB/s costs {:g} cents per month. What does one more user cost per month?",
              a, b, c / 10.0),
            x, "cents", f("Slopes along a chain are multiplied:\n{} × {} × {:g} = {:g} cents", a, b, c / 10.0, x)};
}

inline Problem one_neuron(Random& rng) {
    const int w = static_cast<int>(rng.randint(1, 5)), x = static_cast<int>(rng.randint(2, 6)),
              b = static_cast<int>(rng.randint(-4, 4)),
              error = static_cast<int>(rng.randint(1, 5)) * (rng.below(2) ? 1 : -1);
    const int guess = w * x + b, y = guess - error;
    return {f("A neuron predicts w·x + b with w = {}, x = {} and b = {}. The right answer is {}, and the loss is "
              "½·(prediction − answer)². What is the slope of the loss for the weight w?",
              w, x, b, y),
            static_cast<double>(error * x), "",
            f("Forwards: the prediction is {}·{} + {} = {}.\nBackwards: the slope for the prediction is the error, {} "
              "− {} = {}.\nThe prediction moves x = {} times as far as w: {} × {} = {}",
              w, x, in_formula(b), guess, guess, in_formula(y), error, x, error, x, error * x)};
}

inline Problem two_layers(Random& rng) {
    const int x = static_cast<int>(rng.randint(2, 5)), w1 = static_cast<int>(rng.randint(1, 4)),
              w2 = static_cast<int>(rng.randint(2, 5)),
              error = static_cast<int>(rng.randint(1, 4)) * (rng.below(2) ? 1 : -1);
    const int u = x * w1, guess = w2 * u, y = guess - error;
    return {
        f("Two layers without an activation function: u = {}·w1, and the prediction is w2·u. Now w1 = {} and w2 = {}. "
          "The right answer is {}, and the loss is ½·(prediction − answer)². What is the slope of the loss for w1?",
          x, w1, w2, y),
        static_cast<double>(error * w2 * x), "",
        f("Forwards: u = {}, prediction = {}, error = {}.\nBackwards: {} for the prediction, times w2 = {} for u, "
          "times {} for w1:\n{} × {} × {} = {}",
          u, guess, error, error, w2, x, error, w2, x, error * w2 * x)};
}

// ---------------------------------------------------------------- slopes of sigmoid, tanh, exp and log

inline Problem slope_of_a_gate(Random& rng) {
    const int pct = static_cast<int>(rng.randint(2, 98));
    const double a = pct / 100.0, x = a * (1 - a);
    return {f("A gate in an LSTM is a sigmoid. Its output is {:g} at the moment. How steep is the sigmoid there?", a),
            x, "",
            f("You don't need the input. The slope is output × what is missing to 1:\n{:g} × {:g} = {:.4g}  (never "
              "more than 1/4)",
              a, 1 - a, x)};
}

inline Problem through_many_steps(Random& rng) {
    const int steps = static_cast<int>(rng.randint(2, 6)), pct = static_cast<int>(rng.randint(10, 94));
    const double a = pct / 100.0, one = 1 - a * a, x = 100 * std::pow(one, steps);
    return {
        f("A signal goes through {} tanh units, one after the other. All weights are 1. Each unit also gets another "
          "input, and its output is {:g}. How many percent of a small nudge at the start arrive at the end?",
          steps, a),
        x, "%",
        f("One tanh unit passes on 1 − output² = 1 − {:.4g} = {:.4g}.\nA chain multiplies: {:.4g}^{} = {:.4g}%", a * a,
          one, one, steps, x)};
}

inline Problem pull_of_a_pair(Random& rng) {
    const double z = static_cast<double>(rng.randint(-8, 8)) / 2, beta = static_cast<double>(rng.randint(1, 10)) / 10,
                 x = beta * sigmoid(-z);
    return {f("DPO training has the loss −ln σ(z) for each pair of answers. Here z = β·(difference of the "
              "log-probabilities), with β = {:g}. For one pair z = {:g}. How large is the slope of the loss for this "
              "difference (without its minus sign)?",
              beta, z),
            x, "",
            f("The slope of ln σ(z) is what is missing to 1: 1 − σ({:g}) = {:.4g}.\nThe difference is multiplied by β "
              "first, so the chain rule adds the factor {:g}: {:.4g}.\n{}",
              z, sigmoid(-z), beta, x,
              z >= 2    ? "The pair is ranked correctly already, so it hardly pulls any more."
              : z <= -2 ? "The pair is ranked wrongly, so it pulls with almost full strength."
                        : "The model is not sure, so the pair pulls with medium strength.")};
}

// ---------------------------------------------------------------- small changes

inline Problem downtime_of_a_chain(Random& rng) {
    const auto [nines, down] = rng.choice(std::vector<std::pair<std::string, double>>{
        {"99.9%", 1e-3}, {"99.95%", 5e-4}, {"99.99%", 1e-4}, {"99.995%", 5e-5}});
    const int n = static_cast<int>(rng.randint(3, 30));
    const double x = n * down * 43200;
    return {f("A page needs {} services, and each of them is up {} of the time, independently of the others. In your "
              "head: how many minutes is the page down in a month of 43,200 minutes?",
              n, nines),
            x, "min",
            f("Each service takes away {:g}%, so together about {} × {:g}% = {:g}%.\n{:g}% of 43,200 minutes = {:.4g} "
              "minutes. (Exactly {:.4g}: n·p is small, so the shortcut is good.)",
              100 * down, n, 100 * down, 100 * n * down, 100 * n * down, x, -43200 * std::expm1(n * std::log1p(-down))),
            0.03};
}

inline Problem error_of_the_shortcut(Random& rng) {
    const double x = static_cast<double>(rng.randint(2, 30)) / 100, exact = -std::expm1(-x),
                 off = 100 * (x / exact - 1);
    return {
        f("The chance of at least one failure is 1 − e^(−{:g}). A colleague writes {:g} instead. By about how many "
          "percent is this too high?",
          x, x),
        off, "%",
        f("The shortcut x is too high by a share of about x/2 = {:g}%.\nExactly: {:g} / {:.5g} = {:.5g}, so {:.3g}%",
          50 * x, x, exact, x / exact, off),
        0.08};
}

inline Problem equal_ids(Random& rng) {
    const int bits = static_cast<int>(rng.randint(34, 66));
    const double target = std::pow(10, -2.6 + 1.4 * rng.random()), raw = std::sqrt(target * std::exp2(bits + 1)),
                 unit = std::pow(10, std::floor(std::log10(raw)));
    const double n = std::max(1.0, std::round(raw / unit)) * unit, x = n * n / std::exp2(bits + 1),
                 chance = -100 * std::expm1(-x);
    return {f("{:,.0f} objects get random ids of {} bits. How likely is it that at least two of them are equal? (2^{} "
              "= {:.3g})",
              n, bits, bits + 1, std::exp2(bits + 1)),
            chance, "%",
            f("There are about n²/2 pairs, and each pair is equal with probability 1/2^{}.\nx = n² / 2^{} = {:.3g}. "
              "The chance is 1 − e^(−x), and for a small x that is almost x: {:.3g}%",
              bits, bits + 1, x, chance),
            0.06};
}

inline Problem follow_the_tangent(Random& rng) {
    const int load = static_cast<int>(rng.randint(40, 85)), ms = static_cast<int>(rng.randint(60, 300)),
              step = static_cast<int>(rng.randint(1, 4)) * (rng.below(2) ? 1 : -1);
    const int s = std::max(
        1, static_cast<int>(
               std::lround(ms / (100.0 - load))));  // as in a queue: the response time divided by the free capacity
    const double x = ms + s * step;
    return {f("At {}% load a service answers in {} ms. There the slope of the response time is {} ms per percentage "
              "point of load. What do you expect at {}% load?",
              load, ms, s, load + step),
            x, "ms",
            f("New value ≈ old value + slope × step:\n{} + {} × {} = {:g} ms. (Only for a small step: the curve bends "
              "upward.)",
              ms, s, in_formula(step), x)};
}

// ---------------------------------------------------------------- curvature

inline Problem best_interval(Random& rng) {
    const int save = static_cast<int>(rng.randint(5, 120)), hours = static_cast<int>(rng.randint(1, 24));
    const double x = std::sqrt(2.0 * hours * 3600 * save);
    return {
        f("A job saves its state every t seconds. A save takes {} s, and the job crashes every {} h on average. The "
          "lost share of the time is {}/t for saving plus t/(2·{:,}) for repeated work. For which t is it lowest?",
          save, hours, save, hours * 3600),
        x, "s",
        f("The slope is −{}/t² + 1/{:,}. It is 0 for t² = {} × {:,} = {:,}.\nt = {:.4g} s. (The second derivative is "
          "positive, so it is a valley.)",
          save, 2 * hours * 3600, save, 2 * hours * 3600, save * 2 * hours * 3600, x)};
}

inline Problem missing_the_best(Random& rng) {
    const int best = static_cast<int>(rng.randint(2, 20)) * 10,
              pct = static_cast<int>(rng.randint(5, 20)) * (rng.below(2) ? 1 : -1);
    const double r = 1 + pct / 100.0, x = 100 * (r - 1) * (r - 1) / (2 * r);
    return {f("A cost has the form a/t + b·t, and it is lowest at t = {}. You choose t = {:g}, which is {}% too {}. By "
              "about how many percent is your cost higher than the lowest one?",
              best, best * r, std::abs(pct), pct > 0 ? "large" : "small"),
            x, "%",
            f("At the bottom the slope is 0, so only the square of the miss counts:\n½ × {:g}² = {:.3g}%. (Exactly "
              "{:.3g}%.) Near the best value, mistakes are cheap.",
              std::abs(pct) / 100.0, pct * pct / 200.0, x),
            0.25};
}

inline Problem valley_or_hill(Random& rng) {
    const int at = static_cast<int>(rng.randint(2, 30)), size = static_cast<int>(rng.randint(1, 9)),
              kind = static_cast<int>(rng.below(3));
    const std::string low = "a lowest point (a valley)", high = "a highest point (a hill)",
                      open = "you can't tell from these two numbers", steep = "a point where the curve goes up";
    if (kind == 0)
        return {
            f("At x = {} the slope of a curve is 0 and its second derivative is {}. What do you find there?", at, size),
            0,
            "",
            "A positive second derivative says that the slope is growing. It is 0 here, so it was negative before and "
            "is positive after: down, then up.",
            0.02,
            {low, high, open, steep}};
    if (kind == 1)
        return {f("At x = {} the slope of a curve is 0 and its second derivative is −{}. What do you find there?", at,
                  size),
                0,
                "",
                "A negative second derivative says that the slope is falling. It is 0 here, so it was positive before "
                "and is negative after: up, then down.",
                0.02,
                {high, low, open, steep}};
    return {f("At x = {} the slope of a curve is 0 and its second derivative is 0, too. What do you find there?", at),
            0,
            "",
            "At 0, x⁴ has a valley with the same two numbers, −x⁴ a hill, and x³ a flat step. So look at the slope on "
            "both sides.",
            0.02,
            {open, low, high, steep}};
}

inline std::vector<review::Kind> problems() {
    return {{"derivatives#limits", "tries-when-all-fail", tries_when_all_fail},
            {"derivatives#limits", "close-to-the-ceiling", close_to_the_ceiling},
            {"derivatives#limits", "limit-of-a-ratio", limit_of_a_ratio},
            {"derivatives#the-derivative", "quotient-of-a-nudge", quotient_of_a_nudge},
            {"derivatives#the-derivative", "rate-from-a-counter", rate_from_a_counter},
            {"derivatives#the-derivative", "speed-right-now", speed_right_now},
            {"derivatives#rules-for-derivatives", "slope-of-a-polynomial", slope_of_a_polynomial},
            {"derivatives#rules-for-derivatives", "growing-bandwidth", growing_bandwidth},
            {"derivatives#rules-for-derivatives", "cost-per-user", cost_per_user},
            {"derivatives#the-chain-rule", "chain-of-costs", chain_of_costs},
            {"derivatives#the-chain-rule", "one-neuron", one_neuron},
            {"derivatives#the-chain-rule", "two-layers", two_layers},
            {"derivatives#slopes-of-sigmoid-tanh-exp-and-log", "slope-of-a-gate", slope_of_a_gate},
            {"derivatives#slopes-of-sigmoid-tanh-exp-and-log", "through-many-steps", through_many_steps},
            {"derivatives#slopes-of-sigmoid-tanh-exp-and-log", "pull-of-a-pair", pull_of_a_pair},
            {"derivatives#small-changes-linear-approximation", "downtime-of-a-chain", downtime_of_a_chain},
            {"derivatives#small-changes-linear-approximation", "error-of-the-shortcut", error_of_the_shortcut},
            {"derivatives#small-changes-linear-approximation", "equal-ids", equal_ids},
            {"derivatives#small-changes-linear-approximation", "follow-the-tangent", follow_the_tangent},
            {"derivatives#curvature-minima-and-convexity", "best-interval", best_interval},
            {"derivatives#curvature-minima-and-convexity", "missing-the-best", missing_the_best},
            {"derivatives#curvature-minima-and-convexity", "valley-or-hill", valley_or_hill}};
}

}  // namespace derivatives
