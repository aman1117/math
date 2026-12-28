#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <array>
#include <cmath>

#include "review/problem.hpp"

namespace backprop {

using namespace lab;
using review::Problem;

/// A whole number from -most to most, but not 0: a slope of 0 would make the problem trivial.
inline int slope_of(Random& rng, int most) {
    const int size = static_cast<int>(rng.randint(1, most));
    return rng.below(2) ? size : -size;
}
/// A factor inside a product: negative numbers in brackets.
inline std::string factor(double x) { return x < 0 ? f("({:g})", x) : f("{:g}", x); }

// ---------------------------------------------------------------- partial derivatives

inline Problem slope_of_a_mix(Random& rng) {
    const int z = static_cast<int>(rng.randint(1, 9)), n = slope_of(rng, 9);
    int m = slope_of(rng, 9);
    if (m == n) m = -m;
    const double x = (m - n) / 10.0;
    return {f("A GRU cell mixes new content n with old memory m: h = (1 - z) · n + z · m. Now z = {:g}, n = {:g} and m "
              "= {:g}. What is the partial derivative of h for z?",
              z / 10.0, n / 10.0, m / 10.0),
            x, "",
            f("Only z moves, n and m stand still. Write h = n + z · (m - n): a straight line in z with the slope\nm - "
              "n = {:g} - {} = {:.4g}",
              m / 10.0, factor(n / 10.0), x)};
}

inline Problem steepest_slope(Random& rng) {
    const std::vector<std::array<int, 3>> triples = {{3, 4, 5}, {5, 12, 13}, {8, 15, 17}, {7, 24, 25}, {20, 21, 29}};
    const auto [a, b, c] = triples[static_cast<std::size_t>(rng.below(5))];
    const int scale = static_cast<int>(rng.randint(1, 9)), sign = rng.below(2) ? 1 : -1;
    const double ga = scale * a / 10.0, gb = sign * scale * b / 10.0, x = scale * c / 10.0;
    return {f("The partial derivatives of a loss for its two weights are {:g} and {:g}. You may step in any direction. "
              "How steep is the steepest one?",
              ga, gb),
            x, "",
            f("The steepest direction is the gradient itself, and the slope there is its length:\nsqrt({:g}² + {}²) = "
              "{:.4g}. (That is more than either weight alone can give.)",
              ga, factor(gb), x)};
}

inline Problem small_step(Random& rng) {
    const int a = slope_of(rng, 9), b = slope_of(rng, 9), p = static_cast<int>(rng.randint(1, 5));
    int q = static_cast<int>(rng.randint(1, 5));
    if (a * p == b * q) ++q;
    const double x = (a * p - b * q) / 100.0;
    return {f("The gradient of a loss is ({}, {}). The first weight grows by {:g}, the second one falls by {:g}. By "
              "how much does the loss change, approximately?",
              a, b, p / 100.0, q / 100.0),
            x, "",
            f("Slope times step for each weight, added up:\n{} · {:g} + {} · (-{:g}) = {:.4g}", factor(a), p / 100.0,
              factor(b), q / 100.0, x)};
}

// ---------------------------------------------------------------- many paths

inline Problem four_paths(Random& rng) {
    int a, b, c, d, e, g, s, t, x;
    do {
        a = slope_of(rng, 3);
        b = slope_of(rng, 3);
        c = slope_of(rng, 3);
        d = slope_of(rng, 3);
        e = slope_of(rng, 3);
        g = slope_of(rng, 3);
        s = slope_of(rng, 3);
        t = slope_of(rng, 3);
        x = a * (c * s + d * t) + b * (e * s + g * t);
    } while (x == 0);
    const int h1 = c * s + d * t, h2 = e * s + g * t;
    return {f("An input x feeds two hidden units with the slopes {} (h1) and {} (h2). Unit h1 feeds the scores s1 and "
              "s2 with the slopes {} and {}, unit h2 with {} and {}. The gradients {} and {} "
              "arrive at s1 and s2. What is the gradient of x?",
              a, b, c, d, e, g, s, t),
            static_cast<double>(x), "",
            f("Add up at every number, then go on:\nh1 gets {}·{} + {}·{} = {}\nh2 gets {}·{} + {}·{} = {}\nx gets "
              "{}·{} + {}·{} = {}",
              factor(c), factor(s), factor(d), factor(t), h1, factor(e), factor(s), factor(g), factor(t), h2, factor(a),
              factor(h1), factor(b), factor(h2), x)};
}

inline Problem bias_of_a_batch(Random& rng) {
    std::array<int, 4> g{};
    int total = 0;
    while (total == 0) {
        total = 0;
        for (int& v : g) {
            v = slope_of(rng, 9);
            total += v;
        }
    }
    const double x = total / 10.0;
    return {f("A batch has four examples. One bias is added to the same hidden unit of each. The gradients {:g}, {:g}, "
              "{:g} and {:g} arrive at this unit. What is the gradient of the bias?",
              g[0] / 10.0, g[1] / 10.0, g[2] / 10.0, g[3] / 10.0),
            x, "",
            f("The bias is used four times, each time with the slope 1. Every use is a path, and paths are "
              "added:\n{:g} + {} + {} + {} = {:.4g}. (Not the average, {:.4g}.)",
              g[0] / 10.0, factor(g[1] / 10.0), factor(g[2] / 10.0), factor(g[3] / 10.0), x, x / 4)};
}

// ---------------------------------------------------------------- Jacobians

inline Problem row_times_table(Random& rng) {
    int g1, g2, a, b, c, d, j, x;
    do {
        g1 = slope_of(rng, 5);
        g2 = slope_of(rng, 5);
        a = slope_of(rng, 5);
        b = slope_of(rng, 5);
        c = slope_of(rng, 5);
        d = slope_of(rng, 5);
        j = static_cast<int>(rng.below(2));
        x = j ? g1 * b + g2 * d : g1 * a + g2 * c;
    } while (x == 0);
    return {f("The table of slopes (one row per output, one column per input) has the rows ({}, {}) and ({}, {}). The "
              "gradients of the two outputs are ({}, {}). What is the gradient of input {}?",
              a, b, c, d, g1, g2, j + 1),
            static_cast<double>(x), "",
            f("Row times table: take column {}, because it holds the slopes for input {}:\n{} · {} + {} · {} = {}",
              j + 1, j + 1, factor(g1), factor(j ? b : a), factor(g2), factor(j ? d : c), x)};
}

inline Problem nudge_every_weight(Random& rng) {
    const int millions = static_cast<int>(rng.randint(2, 40)), ms = static_cast<int>(rng.randint(2, 30));
    const double seconds = millions * 1e3 * ms, x = seconds / 3600;
    return {f("A model has {} million weights, and one run takes {} ms. You nudge one weight after the other and run "
              "the model once for each. How many hours does that take?",
              millions, ms),
            x, "hours",
            f("{} million runs of {} ms are {:,.0f} seconds. Divide by 3,600: {:.4g} hours.\n(Backpropagation needs "
              "the time of about three runs: {} ms.)",
              millions, ms, seconds, x, 3 * ms)};
}

inline Problem which_end_first(Random& rng) {
    if (rng.below(2))
        return {
            "A simulation has one input (the arrival rate) and 5,000 outputs. You want the slope of every output for "
            "this input. Which way is cheaper?",
            0,
            "",
            "Start at the end with fewer numbers. Here that is the input: carry one column forwards, and one walk "
            "gives all 5,000 slopes. Reverse mode would need one walk per output.",
            0.02,
            {"Forward mode: one walk from the input.", "Reverse mode: one walk from the outputs.",
             "Both cost the same.", "Nudging each output."}};
    return {"Why does one walk back give the slopes for millions of weights?",
            0,
            "",
            "The loss is one number, so what is carried back is one row, for any number of weights. A row times a "
            "table is cheap and gives a row again.",
            0.02,
            {"The loss is a single number, so only one row of gradients is carried back.",
             "Most weights have the gradient 0.", "The weights are independent of each other.",
             "The computer nudges all weights in parallel."}};
}

// ---------------------------------------------------------------- the matrix product

inline Problem one_weight(Random& rng) {
    std::array<std::array<int, 2>, 3> in{}, dz{};
    int r, c, x;
    do {
        for (auto& v : in) v = {slope_of(rng, 4), slope_of(rng, 4)};
        for (auto& v : dz) v = {static_cast<int>(rng.randint(-4, 4)), static_cast<int>(rng.randint(-4, 4))};
        r = static_cast<int>(rng.below(2));
        c = static_cast<int>(rng.below(2));
        x = 0;
        for (std::size_t n = 0; n < 3; ++n)
            x += in[n][static_cast<std::size_t>(r)] * dz[n][static_cast<std::size_t>(c)];
    } while (x == 0);
    const auto i = static_cast<std::size_t>(r), j = static_cast<std::size_t>(c);
    return {
        f("A layer computes Z = X W for three examples. X has the rows ({}, {}), ({}, {}), ({}, {}). The gradient dZ "
          "has the rows ({}, {}), ({}, {}), ({}, {}). What is the gradient of the weight in row {}, column {} of W?",
          in[0][0], in[0][1], in[1][0], in[1][1], in[2][0], in[2][1], dz[0][0], dz[0][1], dz[1][0], dz[1][1], dz[2][0],
          dz[2][1], r + 1, c + 1),
        static_cast<double>(x), "",
        f("This weight multiplies input {} of every example, and the product goes into unit {}.\nSo take column {} of "
          "X and column {} of dZ:\n{}·{} + {}·{} + {}·{} = {}",
          r + 1, c + 1, r + 1, c + 1, factor(in[0][i]), factor(dz[0][j]), factor(in[1][i]), factor(dz[1][j]),
          factor(in[2][i]), factor(dz[2][j]), x)};
}

inline Problem one_input(Random& rng) {
    int a, b, c, d, p, q, i, x;
    do {
        a = slope_of(rng, 5);
        b = slope_of(rng, 5);
        c = slope_of(rng, 5);
        d = slope_of(rng, 5);
        p = slope_of(rng, 5);
        q = slope_of(rng, 5);
        i = static_cast<int>(rng.below(2));
        x = i ? p * c + q * d : p * a + q * b;
    } while (x == 0 || b == c);
    return {f("A layer computes z = x W. W has the rows ({}, {}) and ({}, {}). For one example the gradient dz = ({}, "
              "{}) arrives. What is the gradient of its input {}?",
              a, b, c, d, p, q, i + 1),
            static_cast<double>(x), "",
            f("Input {} goes into both units, with the weights in row {} of W:\n{}·{} + {}·{} = {}\n(That is dz times "
              "the transposed W.)",
              i + 1, i + 1, factor(p), factor(i ? c : a), factor(q), factor(i ? d : b), x)};
}

inline Problem which_product(Random& rng) {
    switch (rng.below(3)) {
        case 0:
            return {"Z = X W, one example per row of X. The gradient dZ arrives. What is dW?",
                    0,
                    "",
                    "One entry: W[i][j] is used in Z[n][j] for every example n, with the factor X[n][i]. The sum over "
                    "n of X[n][i] · dZ[n][j] is entry (i, j) of Xᵀ dZ.",
                    0.02,
                    {"Xᵀ dZ", "dZ Xᵀ", "dZᵀ X", "X dZᵀ"}};
        case 1:
            return {"Z = X W with a square matrix W. The gradient dZ arrives. What is dX?",
                    0,
                    "",
                    "One entry: X[n][i] is used in Z[n][j] for every unit j, with the factor W[i][j]. The sum over j "
                    "of dZ[n][j] · W[i][j] is entry (n, i) of dZ Wᵀ. The shapes alone would also allow dZ W.",
                    0.02,
                    {"dZ Wᵀ", "dZ W", "Wᵀ dZ", "W dZᵀ"}};
        default:
            return {"Attention mixes values: Out = A V, one query per row of A. The gradient dOut arrives. What is dV?",
                    0,
                    "",
                    "It is a layer like Z = X W with A in the place of X and V in the place of W. So dV = Aᵀ dOut, as "
                    "dW = Xᵀ dZ.",
                    0.02,
                    {"Aᵀ dOut", "dOut Aᵀ", "A dOut", "dOutᵀ A"}};
    }
}

// ---------------------------------------------------------------- softmax and cross-entropy

inline Problem push_on_a_score(Random& rng) {
    std::array<int, 3> e{};
    for (int& v : e) v = static_cast<int>(rng.randint(1, 9));
    const auto right = static_cast<std::size_t>(rng.below(3)), asked = static_cast<std::size_t>(rng.below(3));
    const int total = e[0] + e[1] + e[2];
    const double p = static_cast<double>(e[asked]) / total, x = p - (right == asked ? 1 : 0);
    return {f("A classifier has three classes. The exponentials of its scores are {}, {} and {}. Class {} is the right "
              "one, and the loss is softmax with cross-entropy. What is the gradient of the loss for the score of "
              "class {}?",
              e[0], e[1], e[2], right + 1, asked + 1),
            x, "",
            f("Predicted minus true. Softmax divides by the sum: p = {} / {} = {:.4f}.\nClass {} is {}, so the "
              "gradient is {:.4f} - {} = {:.4f}: this score is pushed {}.",
              e[asked], total, p, asked + 1, right == asked ? "right" : "wrong", p, right == asked ? 1 : 0, x,
              right == asked ? "up" : "down")};
}

inline Problem slope_of_softmax(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 12)), b = static_cast<int>(rng.randint(2, 7));
    const double p = a * 5 / 100.0, q = b * 5 / 100.0;
    const bool own = rng.below(2);
    const double x = own ? p * (1 - p) : -p * q;
    return {f("A softmax gives position 1 the weight {:.2f} and position 2 the weight {:.2f}. How fast does the weight "
              "of position 1 change when the score of position {} grows?",
              p, q, own ? 1 : 2),
            x, "",
            own ? f("Its own score: p · (1 - p) = {:.2f} · {:.2f} = {:.4g}. It is close to 0 when the weight is close "
                    "to 0 or to 1.",
                    p, 1 - p, x)
                : f("The score of another position: -p · q = -{:.2f} · {:.2f} = {:.4g}. What one position wins, the "
                    "others lose.",
                    p, q, x)};
}

// ---------------------------------------------------------------- normalisation

inline Problem through_a_unit_vector(Random& rng) {
    const int k = static_cast<int>(rng.randint(1, 4)), a = slope_of(rng, 5);
    int b = slope_of(rng, 5);
    if (4 * a == 3 * b) b = -b;  // the gradient would point along z, and nothing would be left
    const double along = (3 * a + 4 * b) / 5.0, rest = (16 * a - 12 * b) / 25.0, x = rest / (5 * k);
    return {
        f("The vector z = ({}, {}) is divided by its length. The gradient ({}, {}) arrives at the result. What is the "
          "gradient of the first entry of z?",
          3 * k, 4 * k, a, b),
        x, "",
        f("The length is {} and the unit vector is e = (0.6, 0.8).\nThe part of the gradient along e: {}·0.6 + {}·0.8 "
          "= {:.4g}.\nRemove it from the first entry: {} - {}·0.6 = {:.4g}. Divide by the length: {:.4g} / {} = {:.4g}",
          5 * k, factor(a), factor(b), along, a, factor(along), rest, rest, 5 * k, x)};
}

inline Problem layer_norm_by_hand(Random& rng) {
    const int half = static_cast<int>(rng.randint(1, 9)), low = static_cast<int>(rng.randint(-9, 9)),
              g = slope_of(rng, 9);
    const double x = 2.0 * g / half;
    return {f("LayerNorm turns the token ({}, {}, {}, {}) into numbers with mean 0 and standard deviation 1. The "
              "gradient (0, 0, 0, {}) arrives. What is the gradient of the last input?",
              low, low, low + 2 * half, low + 2 * half, 4 * g),
            x, "",
            f("Mean {}, standard deviation {}, so the output is n = (-1, -1, 1, 1).\nSubtract the mean of the "
              "gradient: {} - {} = {}.\nSubtract n times the mean of gradient · n, for the last entry 1 · {}: "
              "{}.\nDivide by the standard deviation: {} / {} = {:.4g}",
              low + half, half, 4 * g, factor(g), 3 * g, factor(g), 2 * g, 2 * g, half, x)};
}

// ---------------------------------------------------------------- long products

inline Problem what_is_left(Random& rng) {
    const int keep = static_cast<int>(rng.randint(80, 98)), steps = static_cast<int>(rng.randint(1, 12)) * 5;
    const double x = 100 * std::pow(keep / 100.0, steps);
    return {f("On its way back through an RNN, a gradient keeps {}% of its length per step. How many percent are left "
              "after {} steps?",
              keep, steps),
            x, "%", f("The factors multiply: {:.2f}^{} = {:.4g}, that is {:.4g}%.", keep / 100.0, steps, x / 100, x)};
}

inline Problem clip_the_length(Random& rng) {
    const std::vector<std::array<int, 3>> triples = {{3, 4, 5}, {5, 12, 13}, {8, 15, 17}, {7, 24, 25}, {20, 21, 29}};
    const auto [a, b, c] = triples[static_cast<std::size_t>(rng.below(5))];
    const int scale = static_cast<int>(rng.randint(1, 6)), limit = static_cast<int>(rng.randint(1, 4));
    const double x = static_cast<double>(limit) * a / c;
    return {f("The gradient ({}, {}) is clipped to the length {}, so that its direction stays the same. What is its "
              "first entry afterwards?",
              scale * a, scale * b, limit),
            x, "",
            f("The length is sqrt({}² + {}²) = {}. That is above the limit, so multiply everything by {} / {}:\n{} · "
              "{} / {} = {:.4g}",
              scale * a, scale * b, scale * c, limit, scale * c, scale * a, limit, scale * c, x)};
}

// ---------------------------------------------------------------- checking

inline Problem measured_slope(Random& rng) {
    int slope, bend;
    do {  // one side alone must give an answer that is clearly wrong
        slope = slope_of(rng, 90);
        bend = static_cast<int>(rng.randint(2, 9));
    } while (10 * bend < std::abs(slope));
    const int start = static_cast<int>(rng.randint(10, 60));
    const double e = 0.01, g = slope / 10.0, base = start / 10.0, up = base + g * e + bend * e * e,
                 down = base - g * e + bend * e * e;
    return {f("You nudge a weight by 0.01 in both directions. The loss is {:.4f} at w + 0.01, {:.4f} at w, and {:.4f} "
              "at w - 0.01. What is your best estimate of the slope?",
              up, base, down),
            g, "",
            f("Use both sides, because the bend of the curve cancels:\n({:.4f} - {:.4f}) / 0.02 = {:.4g}\n(One side "
              "gives {:.4g}.)",
              up, down, g, (up - base) / e),
            0.005};
}

inline Problem smaller_nudge(Random& rng) {
    const int error = static_cast<int>(rng.randint(2, 90)), times = static_cast<int>(rng.randint(2, 10));
    const bool both = rng.below(3) > 0;
    const double x = both ? error / static_cast<double>(times * times) : error / static_cast<double>(times);
    return {f("With the step ε = 0.1, a gradient measured {} is off by {} thousandths. How many thousandths do you "
              "expect with a step {} times smaller? (Rounding does not matter yet.)",
              both ? "on both sides" : "on one side only", error, times),
            x, "",
            both ? f("On both sides the error shrinks like ε²: {} / {}² = {:.4g}", error, times, x)
                 : f("On one side the error shrinks only like ε: {} / {} = {:.4g}", error, times, x)};
}

inline Problem right_or_wrong(Random& rng) {
    if (rng.below(2))
        return {
            "A gradient check in double, with the step 1e-5, reports a relative error of 0.3 for one matrix and 1e-9 "
            "for all others. What do you conclude?",
            0,
            "",
            "A right formula gives 1e-7 or less. 0.3 is typical for a real mistake, for example a missing transpose or "
            "a forgotten sum. The other gradients are fine.",
            0.02,
            {"The formula for this one matrix is wrong.", "The step is too small.", "0.3 is normal for large matrices.",
             "The whole backward pass is wrong."}};
    return {
        "You test the backward pass of LayerNorm. The loss of your test is the plain sum of its outputs. The check "
        "passes. What have you shown?",
        0,
        "",
        "The outputs of LayerNorm always add up to 0, so the right gradient of this loss is 0. A formula with a wrong "
        "factor gives 0, too, and so does one without the stretch term.\nMultiply the outputs by random numbers "
        "before you add them up.",
        0.02,
        {"Very little: the right gradient is 0 here, and many wrong formulas also give 0.",
         "The backward pass is right.", "The backward pass is right for small inputs.",
         "The gradient check itself is broken."}};
}

inline std::vector<review::Kind> problems() {
    return {{"backprop#partial-derivatives-and-the-gradient", "slope-of-a-mix", slope_of_a_mix},
            {"backprop#partial-derivatives-and-the-gradient", "steepest-slope", steepest_slope},
            {"backprop#partial-derivatives-and-the-gradient", "small-step", small_step},
            {"backprop#the-chain-rule-over-many-paths", "four-paths", four_paths},
            {"backprop#the-chain-rule-over-many-paths", "bias-of-a-batch", bias_of_a_batch},
            {"backprop#jacobians-and-why-reverse-mode-is-cheap", "row-times-table", row_times_table},
            {"backprop#jacobians-and-why-reverse-mode-is-cheap", "nudge-every-weight", nudge_every_weight},
            {"backprop#jacobians-and-why-reverse-mode-is-cheap", "which-end-first", which_end_first},
            {"backprop#gradient-of-a-matrix-product", "one-weight", one_weight},
            {"backprop#gradient-of-a-matrix-product", "one-input", one_input},
            {"backprop#gradient-of-a-matrix-product", "which-product", which_product},
            {"backprop#gradient-of-softmax-with-cross-entropy", "push-on-a-score", push_on_a_score},
            {"backprop#gradient-of-softmax-with-cross-entropy", "slope-of-softmax", slope_of_softmax},
            {"backprop#gradients-through-normalisation", "through-a-unit-vector", through_a_unit_vector},
            {"backprop#gradients-through-normalisation", "layer-norm-by-hand", layer_norm_by_hand},
            {"backprop#vanishing-and-exploding-gradients", "what-is-left", what_is_left},
            {"backprop#vanishing-and-exploding-gradients", "clip-the-length", clip_the_length},
            {"backprop#checking-a-gradient", "measured-slope", measured_slope},
            {"backprop#checking-a-gradient", "smaller-nudge", smaller_nudge},
            {"backprop#checking-a-gradient", "right-or-wrong", right_or_wrong}};
}

}  // namespace backprop
