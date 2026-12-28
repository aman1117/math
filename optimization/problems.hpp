#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "review/problem.hpp"

namespace optimization {

using namespace lab;
using review::Problem;

// ---------------------------------------------------------------- finding a minimum

inline Problem best_number_of_groups(Random& rng) {
    const int root = static_cast<int>(rng.randint(12, 400)), n = root * root;
    const double x = root;
    return {f("An index holds {:,} vectors in equally large groups. A query is compared with the centre of every group "
              "and then with all vectors of ONE group. Which number of groups needs the fewest "
              "comparisons?",
              n),
            x, "groups",
            f("With x groups: x + {:,}/x comparisons. One part grows, the other one falls, and their product is always "
              "{:,}.\nThe sum is smallest where both are equal: x = {:,}/x, so x² = {:,}.\nx = √{:,} = {}",
              n, n, n, n, n, root)};
}

inline Problem snapshot_interval(Random& rng) {
    const int best = static_cast<int>(rng.randint(2, 30)) * 2, loads = static_cast<int>(rng.randint(1, 5)),
              cost = best * best / 2 * loads;  // even, so that the cost is a whole number
    return {f("Writing a snapshot costs as much as replaying {:,} events. For each new event there {} {} load{}, and a "
              "load replays N/2 events on average. After how many events N should you take a snapshot, so "
              "that the total work is smallest?",
              cost, loads == 1 ? "is" : "are", loads, loads == 1 ? "" : "s"),
            static_cast<double>(best), "events",
            f("Work per event: {:,}/N for snapshots + {}·N/2 for replaying.\nBoth parts are equal at the best point: "
              "N² = 2 · {:,} / {} = {:,}\nN = {}",
              cost, loads, cost, loads, best * best, best)};
}

// ---------------------------------------------------------------- gradient descent

inline Problem largest_learning_rate(Random& rng) {
    const int c = static_cast<int>(rng.randint(2, 60));
    const double x = 1.0 / c;
    return {f("The loss is {} · w². Below which learning rate does gradient descent arrive at the minimum?", c), x, "",
            f("The slope is {} · w, so the curvature is a = {}.\nOne step multiplies w by 1 − η·{}. That stays between "
              "−1 and 1 as long as η < 2/a.\n2 / {} = {:.4g}",
              2 * c, 2 * c, 2 * c, 2 * c, x)};
}

inline Problem after_three_steps(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 20)), start = static_cast<int>(rng.randint(1, 9)),
              tenths = static_cast<int>(rng.randint(2, 24));
    const int t = tenths == 10 ? 11 : tenths;  // a factor of 0 would be no exercise
    const double eta = t / 10.0 / a, factor = 1 - t / 10.0, x = start * factor * factor * factor;
    return {f("The slope of a loss is {} · w. You start at w = {} and use the learning rate {:.4g}. Where are you "
              "after 3 steps of gradient descent?",
              a, start, eta),
            x, "",
            f("One step: w ← w − {:.4g} · {} · w, so w is multiplied by 1 − {:.4g} · {} = {:.1f}.\nThree steps: {} · "
              "({:.1f})³ = {:.4g}\n{}",
              eta, a, eta, a, factor, start, factor, x,
              std::abs(factor) > 1 ? "The size of the factor is above 1: it explodes."
              : factor < 0         ? "It jumps over the minimum in every step, but it arrives."
                                   : "It arrives from one side."),
            0.03};
}

// ---------------------------------------------------------------- bowls, saddles, flat bottoms

inline Problem kind_of_flat_point(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 9)), b = static_cast<int>(rng.randint(1, 9)),
              kind = static_cast<int>(rng.below(3));
    const std::string first = kind == 1 ? "−" : "", second = kind == 0 ? "+" : "−", A = a == 1 ? "" : f("{}", a),
                      B = b == 1 ? "" : f("{}", b);  // x², not 1x²
    const std::vector<std::string> names = {"A local minimum", "A local maximum", "A saddle point"};
    std::vector<std::string> choices = {names[static_cast<std::size_t>(kind)]};
    for (int k = 0; k < 3; ++k)
        if (k != kind) choices.push_back(names[static_cast<std::size_t>(k)]);
    choices.push_back("Not a flat point: the slope is not 0 there");
    return {f("The loss is L = {}{}x² {} {}y². What is the point (0, 0)?", first, A, second, B),
            0,
            "",
            f("Both slopes, {}{}x and {}{}y, are 0 at (0, 0), so it is a flat point.\nAlong x the loss goes {}, along "
              "y it goes {}: {}.",
              first, 2 * a, kind == 0 ? "" : "−", 2 * b, kind == 1 ? "down" : "up", kind == 0 ? "up" : "down",
              kind == 0   ? "up in every direction, a local minimum"
              : kind == 1 ? "down in every direction, a local maximum"
                          : "up in one direction and down in the other, a saddle"),
            0.02,
            choices};
}

inline Problem price_of_a_wrong_choice(Random& rng) {
    const int c = static_cast<int>(rng.randint(12, 40));
    const double factor = c / 10.0, x = ((factor + 1 / factor) / 2 - 1) * 100;
    return {
        f("A cost a/x + b·x is smallest at some best x. You choose {:.1f} times this value. How many percent more than "
          "the best choice does that cost?",
          factor),
        x, "%",
        f("At the best x both parts are equal: call each one 1, together 2.\nNow one part is multiplied by {:.1f} and "
          "the other one divided by it: {:.1f} + {:.4g} = {:.4g}\n{:.4g} / 2 = {:.4g}: you take {:.1f} times the best "
          "value and pay {:.4g}% more.",
          factor, factor, 1 / factor, factor + 1 / factor, factor + 1 / factor, (factor + 1 / factor) / 2, factor, x),
        0.04};
}

// ---------------------------------------------------------------- stochastic gradients

inline Problem noise_of_a_batch(Random& rng) {
    const int root = 1 << rng.randint(1, 5), sigma = static_cast<int>(rng.randint(2, 40));
    const int B = root * root;
    const double x = sigma / static_cast<double>(root);
    return {f("The gradients of single examples have a standard deviation of {}. What is the typical error of the "
              "gradient of a random batch of {} examples?",
              sigma, B),
            x, "",
            f("The average of B independent values has the standard deviation σ/√B:\n{} / √{} = {} / {} = {:.4g}",
              sigma, B, sigma, root, x)};
}

inline Problem batch_for_less_noise(Random& rng) {
    const int B = 1 << rng.randint(3, 8), times = static_cast<int>(rng.randint(2, 8));
    const double x = static_cast<double>(B) * times * times;
    return {f("With batches of {} examples the gradient is too noisy. You want {} times less noise. How large must the "
              "batch be?",
              B, times),
            x, "examples",
            f("The noise falls with the root of the batch size.\n{} times less noise needs {}² = {} times as many "
              "examples: {} · {} = {:,.0f}",
              times, times, times * times, times * times, B, x)};
}

// ---------------------------------------------------------------- momentum and Adam

inline Problem first_adam_step(Random& rng) {
    const double g = (rng.below(2) ? -1 : 1) * static_cast<double>(rng.randint(11, 99)) *
                     std::pow(10.0, static_cast<double>(rng.randint(-5, 2)));
    const double eta = static_cast<double>(rng.randint(1, 9)) / 1000,
                 start = static_cast<double>(rng.randint(10, 99)) / 100, x = start + (g < 0 ? eta : -eta);
    return {f("A weight has the value {:.2f}. Adam (learning rate {:.3f}) gets the first gradient for it: {:.4g}. What "
              "is the weight after this step?",
              start, eta, g),
            x, "",
            f("In the first step the corrected averages are m̂ = {:.4g} and √v̂ = {:.4g}, so m̂/√v̂ = {}.\nThe size of the "
              "gradient cancels. The step is one learning rate against its sign: {:.2f} {} {:.3f} = {:.3f}",
              g, std::abs(g), g < 0 ? "−1" : "1", start, g < 0 ? "+" : "−", eta, x),
            0.0004};
}

inline Problem speed_of_momentum(Random& rng) {
    const std::vector<int> times = {2, 4, 5, 10, 20, 25, 50, 100};
    const int k = rng.choice(times);
    const double mu = 1 - 1.0 / k, g = static_cast<double>(rng.randint(1, 30)) / 10, x = g * k;
    return {
        f("SGD with momentum: v ← {:g} · v + g. The gradient is {:.1f} in every step. At which value does v settle?",
          mu, g),
        x, "",
        f("When v no longer changes, v = {:g} · v + {:.1f}, so {:g} · v = {:.1f}.\nv = {:.1f} / {:g} = {:.4g}, which "
          "is {} times the gradient.",
          mu, g, 1 - mu, g, g, 1 - mu, x, k)};
}

inline Problem corrected_average(Random& rng) {
    const int t = static_cast<int>(rng.randint(1, 8));
    const double weight = 1 - std::pow(0.9, t), g = static_cast<double>(rng.randint(5, 95)) / 10,
                 m = round_to(g * weight, 4), x = m / weight;
    return {f("Adam uses β₁ = 0.9 and starts with m = 0. After {} steps m is {:.4g}. What is the corrected average m̂?",
              t, m),
            x, "",
            f("The weights inside m add up to only 1 − 0.9^{} = {:.4g}, because m started at 0.\nDivide by that: "
              "{:.4g} / {:.4g} = {:.4g}",
              t, weight, m, weight, x)};
}

// ---------------------------------------------------------------- schedules

inline Problem cosine_schedule(Random& rng) {
    const int warmup = static_cast<int>(rng.randint(1, 5)) * 100, rest = static_cast<int>(rng.randint(2, 20)) * 600,
              peak = static_cast<int>(rng.randint(1, 9)), where = static_cast<int>(rng.below(4));
    const double top = peak / 1000.0;
    if (where == 0) {
        const int part = static_cast<int>(rng.randint(1, 9));
        const double x = top * part / 10;
        return {f("The learning rate climbs in a straight line from 0 to {:.3f} during {} warmup steps. What is it in "
                  "step {}?",
                  top, warmup, warmup * part / 10),
                x, "",
                f("Step {} is {}% of the warmup: {:.1f} · {:.3f} = {:.4g}", warmup * part / 10, part * 10, part / 10.0,
                  top, x)};
    }
    const std::vector<std::string> progress = {"", "a third", "half", "two thirds"}, cosine = {"", "0.5", "0", "−0.5"},
                                   sum = {"", "1 + 0.5", "1 + 0", "1 − 0.5"};
    const double share = where == 1 ? 0.75 : where == 2 ? 0.5 : 0.25, x = top * share;
    const std::size_t w = static_cast<std::size_t>(where);
    const int step = warmup + (where == 1 ? rest / 3 : where == 2 ? rest / 2 : rest / 3 * 2);
    return {f("After {} warmup steps the learning rate is {:.3f}. Then it falls along half a cosine wave to 0 in step "
              "{:,}: η · (1 + cos(πp))/2, with the progress p from 0 to 1. What is it in step {:,}? "
              "(cos of a third of π is 0.5, of half of π 0, of two thirds of π −0.5.)",
              warmup, top, warmup + rest, step),
            x, "",
            f("Step {:,} is {} of the way from step {} to step {:,}, so the cosine is {}.\n({})/2 = {:g}, and {:g} · "
              "{:.3f} = {:.4g}",
              step, progress[w], warmup, warmup + rest, cosine[w], sum[w], share, share, top, x)};
}

inline Problem noise_that_stays(Random& rng) {
    const int percent = static_cast<int>(rng.randint(2, 60)), sigma = static_cast<int>(rng.randint(1, 20));
    const double eta = percent / 100.0, x = sigma * std::sqrt(eta / (2 - eta));
    return {f("SGD with the constant learning rate {:.2f} on the loss ½(w − best)², where the noise of the gradient "
              "has the standard deviation {}. How far from the best value is w typically, after a long time?",
              eta, sigma),
            x, "",
            f("In the long run V = (1 − η)² V + η² σ², so V = η/(2 − η) · σ².\nV = {:.2f}/{:.2f} · {} = {:.4g}\nThe "
              "typical distance is √V = {:.4g}. Only a smaller learning rate makes it smaller.",
              eta, 2 - eta, sigma * sigma, x * x, x)};
}

// ---------------------------------------------------------------- regularisation

inline Problem weight_decay_step(Random& rng) {
    const int w = static_cast<int>(rng.randint(2, 20)), g = static_cast<int>(rng.randint(-9, 9)),
              rate = static_cast<int>(rng.randint(1, 20)), strength = static_cast<int>(rng.randint(1, 9));
    const double eta = rate / 100.0, lambda = strength / 10.0, x = w * (1 - eta * lambda) - eta * g;
    return {f("A weight is {}, its gradient is {}. The learning rate is {:.2f} and the weight decay is λ = {:.1f}. "
              "What is the weight after one step of SGD?",
              w, g, eta, lambda),
            x, "",
            f("First shrink it: {} · (1 − {:.2f} · {:.1f}) = {} · {:.4g} = {:.4g}\nThen follow the gradient: {:.4g} − "
              "{:.2f} · ({}) = {:.4g}",
              w, eta, lambda, w, 1 - eta * lambda, w * (1 - eta * lambda), w * (1 - eta * lambda), eta, g, x),
            0.002};
}

inline Problem dropout_scale(Random& rng) {
    const int percent = static_cast<int>(rng.randint(1, 12)) * 5, a = static_cast<int>(rng.randint(1, 40));
    const double p = percent / 100.0, x = a / (1 - p);
    return {f("A neuron has the output {}. Dropout in training sets it to 0 with probability {}%. What does it become "
              "when it is NOT set to 0?",
              a, percent),
            x, "",
            f("The average must stay {}. It survives with probability {:.2f}, so the survivor must be larger: {} / "
              "{:.2f} = {:.4g}\nCheck: {:.2f} · {:.4g} + {:.2f} · 0 = {}",
              a, 1 - p, a, 1 - p, x, 1 - p, x, p, a)};
}

inline Problem shrunk_weight(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 20)), lambda = static_cast<int>(rng.randint(1, 20)),
              best = static_cast<int>(rng.randint(1, 12));
    const double x = best * static_cast<double>(a) / (a + lambda);
    return {f("Without a penalty the loss is {}/2 · (w − {})², so the best w is {}. Now you add {}/2 · w². Where is "
              "the lowest point now?",
              a, best, best, lambda),
            x, "",
            f("The slope must be 0: {} · (w − {}) + {} · w = 0\n{} · w = {}, so w = {:.4g}\nIt keeps the share a/(a + "
              "λ) = {}/{} of the old value.",
              a, best, lambda, a + lambda, a * best, x, a, a + lambda)};
}

// ---------------------------------------------------------------- starting weights

inline Problem he_standard_deviation(Random& rng) {
    const int n = static_cast<int>(rng.randint(4, 200)) * 8;
    const double x = std::sqrt(2.0 / n);
    return {f("A layer has {:,} inputs per neuron, and ReLU follows. Which standard deviation should its first random "
              "weights have, so that the signal keeps its size?",
              n),
            x, "",
            f("A neuron adds {:,} random terms, so the variance is multiplied by {:,} · Var(w). ReLU throws away half "
              "of it.\n½ · {:,} · Var(w) = 1, so Var(w) = 2/{:,}\nstd = √(2/{:,}) = {:.4g}",
              n, n, n, n, n, x)};
}

inline Problem signal_after_layers(Random& rng) {
    const int root = static_cast<int>(rng.randint(5, 30)), layers = static_cast<int>(rng.randint(2, 6)),
              n = root * root, tenths = static_cast<int>(rng.randint(4, 30));
    const double sd = round_to(tenths / 10.0 / root, 3), factor = sd * root, x = std::pow(factor, layers);
    return {f("A network has {} inputs per neuron, no activation function, and random weights with mean 0 and standard "
              "deviation {:.3f}. The input has the typical size 1. How large are the numbers after {} layers?",
              n, sd, layers),
            x, "",
            f("One layer multiplies the typical size by std · √n = {:.3f} · {} = {:.4g}.\nAfter {} layers: {:.4g}^{} = "
              "{:.4g}",
              sd, root, factor, layers, factor, layers, x),
            0.03};
}

inline Problem convolution_weights(Random& rng) {
    const int channels = 1 << rng.randint(0, 9), k = 2 * static_cast<int>(rng.randint(0, 3)) + 1;
    const int n = channels * k * k;
    const double x = std::sqrt(2.0 / n);
    return {f("A convolution layer reads {} channels with filters of {} × {}, and ReLU follows. Which standard "
              "deviation do its first weights need (He's rule)?",
              channels, k, k),
            x, "",
            f("One output adds {} · {} · {} = {:,} products, so n = {:,}.\n√(2/{:,}) = {:.4g}", channels, k, k, n, n, n,
              x)};
}

inline Problem evenly_spread_weights(Random& rng) {
    const int root = static_cast<int>(rng.randint(4, 30)), n = root * root,
              hundredths = static_cast<int>(rng.randint(2, 60));
    const double limit = hundredths / 100.0, x = limit / std::sqrt(3.0) * root;
    return {f("A neuron has {} inputs, each −1 or 1. Its first weights are drawn evenly between −{:.2f} and {:.2f}. "
              "How large is its output typically (its standard deviation)?",
              n, limit, limit),
            x, "",
            f("Only the standard deviation of the weights counts. For numbers spread evenly between −b and b it is "
              "b/√3 = {:.4g}.\nThe sum of {} terms is √{} = {} times as large: {:.4g}",
              limit / std::sqrt(3.0), n, n, root, x)};
}

// ---------------------------------------------------------------- constraints

inline Problem split_the_load(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 6)), b = static_cast<int>(rng.randint(1, 6)),
              unit = static_cast<int>(rng.randint(2, 20)), load = unit * (a + b);
    const double x = unit * b;
    const auto times = [](int k) { return k == 1 ? std::string() : f("{} · ", k); };
    return {f("Two servers share {} units of load. x units on server 1 cost {}x², y units on server 2 cost {}y². How "
              "many units should server 1 get, so that the total cost is smallest?",
              load, times(a), times(b)),
            x, "units",
            f("At the best split a little more load costs the same on both: {}x = {}y.\nWith x + y = {}: x = {} · "
              "{}/({} + {}) = {:g}\n(Server 2 gets {}. Both slopes are {}: that is the price λ of one more unit.)",
              2 * a, 2 * b, load, load, b, a, b, x, load - unit * b, 2 * a * unit * b)};
}

inline Problem error_rates_of_levels(Random& rng) {
    const int times = static_cast<int>(rng.randint(3, 20)), tenths = static_cast<int>(rng.randint(5, 60));
    const double total = tenths / 10.0, x = total / (1 + times);
    return {f("Two levels of a storage engine have Bloom filters. Level 2 has {} times as many keys as level 1. The "
              "filter memory is split in the best way, and the two error rates add up to {:.1f}%. What is the error "
              "rate of level 1?",
              times, total),
            x, "%",
            f("At the best split, one more bit helps equally on both levels. That means: error rate / number of keys "
              "is equal.\nSo level 2 has {} times the error rate of level 1, and the sum is {} times the rate of level "
              "1.\n{:.1f}% / {} = {:.4g}%",
              times, 1 + times, total, 1 + times, x)};
}

inline Problem constraint_or_weight(Random& rng) {
    const int points = static_cast<int>(rng.randint(5, 20));
    return {f("You score three designs, and higher points are better. One of them breaks a law. A colleague wants to "
              "subtract {} points for that. What is better?",
              points),
            0,
            "",
            "A weight can always be bought back by enough points in other places. A constraint first removes what is "
            "not allowed. Then the objective chooses between the rest.",
            0.02,
            {"Remove the design first, then compare the points of the others.", "Subtract twice as many points.",
             "Subtract the points and compare all three.", "Give all other criteria a smaller weight."}};
}

inline std::vector<review::Kind> problems() {
    return {{"optimization#finding-a-minimum", "best-number-of-groups", best_number_of_groups},
            {"optimization#finding-a-minimum", "snapshot-interval", snapshot_interval},
            {"optimization#gradient-descent-and-the-step-size", "largest-learning-rate", largest_learning_rate},
            {"optimization#gradient-descent-and-the-step-size", "after-three-steps", after_three_steps},
            {"optimization#bowls-saddles-and-flat-regions", "kind-of-flat-point", kind_of_flat_point},
            {"optimization#bowls-saddles-and-flat-regions", "price-of-a-wrong-choice", price_of_a_wrong_choice},
            {"optimization#stochastic-gradients", "noise-of-a-batch", noise_of_a_batch},
            {"optimization#stochastic-gradients", "batch-for-less-noise", batch_for_less_noise},
            {"optimization#momentum-and-adam", "first-adam-step", first_adam_step},
            {"optimization#momentum-and-adam", "speed-of-momentum", speed_of_momentum},
            {"optimization#momentum-and-adam", "corrected-average", corrected_average},
            {"optimization#learning-rate-schedules", "cosine-schedule", cosine_schedule},
            {"optimization#learning-rate-schedules", "noise-that-stays", noise_that_stays},
            {"optimization#regularisation", "weight-decay-step", weight_decay_step},
            {"optimization#regularisation", "dropout-scale", dropout_scale},
            {"optimization#regularisation", "shrunk-weight", shrunk_weight},
            {"optimization#starting-weights", "he-standard-deviation", he_standard_deviation},
            {"optimization#starting-weights", "signal-after-layers", signal_after_layers},
            {"optimization#starting-weights", "convolution-weights", convolution_weights},
            {"optimization#starting-weights", "evenly-spread-weights", evenly_spread_weights},
            {"optimization#optimising-under-a-constraint", "split-the-load", split_the_load},
            {"optimization#optimising-under-a-constraint", "error-rates-of-levels", error_rates_of_levels},
            {"optimization#optimising-under-a-constraint", "constraint-or-weight", constraint_or_weight}};
}

}  // namespace optimization
