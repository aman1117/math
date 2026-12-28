#pragma once
/// @file
/// The update rules of this module for a plain list of weights: one line of code for each line of the
/// README. The names are those of autograd/optim.hpp in the ml repository: w weights, g gradients,
/// lr the learning rate η, mu the momentum μ, b1 and b2 the two β of Adam, decay the λ of AdamW.

#include <cmath>
#include <functional>
#include <numbers>
#include <string>
#include <vector>

#include "common/random.hpp"

namespace optimization {

using Numbers = std::vector<double>;

/// What an optimizer remembers between two steps: up to two numbers per weight, all 0 at the start.
struct Memory {
    Numbers m, v;
    int t = 0;  ///< steps so far

    void make_room(std::size_t weights) {
        if (m.empty()) m = v = Numbers(weights);
    }
};

/// w ← w − η g
inline void sgd(Numbers& w, const Numbers& g, double lr) {
    for (std::size_t i = 0; i < w.size(); ++i) w[i] -= lr * g[i];
}

/// v ← μ v + g, then w ← w − η v
inline void momentum(Numbers& w, const Numbers& g, Memory& s, double lr, double mu = 0.9) {
    s.make_room(w.size());
    for (std::size_t i = 0; i < w.size(); ++i) {
        s.v[i] = mu * s.v[i] + g[i];
        w[i] -= lr * s.v[i];
    }
}

/// m ← m + g², then w ← w − η g / √(m + 10⁻⁸)
inline void adagrad(Numbers& w, const Numbers& g, Memory& s, double lr) {
    s.make_room(w.size());
    for (std::size_t i = 0; i < w.size(); ++i) {
        s.m[i] += g[i] * g[i];
        w[i] -= lr * g[i] / std::sqrt(s.m[i] + 1e-8);
    }
}

/// A running mean of the gradient, divided by the root of a running mean of its square. Both start at
/// 0 and are corrected for that.
inline void adam(Numbers& w, const Numbers& g, Memory& s, double lr, double b1 = 0.9, double b2 = 0.999,
                 double eps = 1e-8) {
    s.make_room(w.size());
    ++s.t;
    for (std::size_t i = 0; i < w.size(); ++i) {
        s.m[i] = b1 * s.m[i] + (1 - b1) * g[i];
        s.v[i] = b2 * s.v[i] + (1 - b2) * g[i] * g[i];
        const double m_hat = s.m[i] / (1 - std::pow(b1, s.t));
        const double v_hat = s.v[i] / (1 - std::pow(b2, s.t));
        w[i] -= lr * m_hat / (std::sqrt(v_hat) + eps);
    }
}

/// w ← (1 − ηλ) w, then the Adam step: the decay never passes through Adam's division.
inline void adamw(Numbers& w, const Numbers& g, Memory& s, double lr, double decay) {
    for (double& x : w) x *= 1 - lr * decay;
    adam(w, g, s, lr);
}

/// The schedule of the transformer module: a straight line up to max_lr, then half a cosine wave down
/// to min_ratio · max_lr. Steps are counted from 0.
inline double lr_at(int step, double max_lr, int warmup, int total, double min_ratio = 0.1) {
    if (step < warmup) return max_lr * (step + 1) / warmup;
    const double p = static_cast<double>(step - warmup) / (total - warmup);  // progress, from 0 to 1
    return max_lr * (min_ratio + (1 - min_ratio) * 0.5 * (1 + std::cos(std::numbers::pi * p)));
}

// ---------------------------------------------------------------- a race down a narrow valley

/// A loss with two weights that is flat along the valley and `ratio` times steeper across it. The
/// valley is turned by `angle` degrees; with 0 it runs along the axis of w1.
struct Valley {
    double ratio = 100, angle = 30;

    double c() const { return std::cos(angle * std::numbers::pi / 180); }
    double s() const { return std::sin(angle * std::numbers::pi / 180); }
    /// The point `along` the valley and `across` it, as (w1, w2).
    Numbers point(double along, double across) const {
        return {c() * along - s() * across, s() * along + c() * across};
    }
    double along(const Numbers& w) const { return c() * w[0] + s() * w[1]; }
    double across(const Numbers& w) const { return -s() * w[0] + c() * w[1]; }
    double loss(const Numbers& w) const { return 0.5 * (along(w) * along(w) + ratio * across(w) * across(w)); }
    Numbers gradient(const Numbers& w) const { return point(along(w), ratio * across(w)); }
};

/// An update rule that can take part in the race.
struct Optimizer {
    std::string name;
    std::function<void(Numbers& w, const Numbers& g, Memory& s, double lr)> step;
};
inline std::vector<Optimizer> optimizers(double mu = 0.9) {
    return {{"SGD", [](Numbers& w, const Numbers& g, Memory&, double lr) { sgd(w, g, lr); }},
            {"SGD + momentum", [mu](Numbers& w, const Numbers& g, Memory& s, double lr) { momentum(w, g, s, lr, mu); }},
            {"AdaGrad", [](Numbers& w, const Numbers& g, Memory& s, double lr) { adagrad(w, g, s, lr); }},
            {"Adam", [](Numbers& w, const Numbers& g, Memory& s, double lr) { adam(w, g, s, lr); }}};
}

/// All points from the start on, `steps` steps long.
inline std::vector<Numbers> path(const Optimizer& o, const Valley& valley, Numbers w, double lr, int steps) {
    std::vector<Numbers> points = {w};
    Memory memory;
    for (int t = 0; t < steps; ++t) {
        o.step(w, valley.gradient(w), memory, lr);
        points.push_back(w);
    }
    return points;
}

/// The first step after which the loss stays below `goal` times its first value for 100 steps, so that
/// a lucky jump through the minimum does not count. limit + 1 means: not within `limit` steps.
inline int steps_needed(const Optimizer& o, const Valley& valley, const Numbers& start, double lr, double goal = 1e-3,
                        int limit = 2000) {
    const std::vector<Numbers> points = path(o, valley, start, lr, limit + 100);
    int below = 0;
    for (int t = 0; t <= limit + 100; ++t) {
        below = valley.loss(points[static_cast<std::size_t>(t)]) <= goal * valley.loss(start)
                    ? below + 1
                    : 0;  // NaN counts as above
        if (below == 100) return t - 99;
    }
    return limit + 1;
}

struct Best {
    double lr = 0;
    int steps = 0;
};
/// Grid search: try 51 learning rates from 0.0001 to 10, each 1.26 times the one before.
inline Best best_rate(const Optimizer& o, const Valley& valley, const Numbers& start, double goal = 1e-3,
                      int limit = 2000) {
    Best best;
    for (int k = -40; k <= 10; ++k) {
        const double lr = std::pow(10.0, k / 10.0);
        const int steps = steps_needed(o, valley, start, lr, goal, limit);
        if (best.lr == 0 || steps < best.steps) best = {lr, steps};
    }
    return best;
}

// ---------------------------------------------------------------- noisy gradients

/// Fit one number w to the data 1, 3, 5, 7 with one random example per step: the loss of an example
/// x is ½ (w − x)², so its gradient is w − x, and the best w is the mean, 4.
inline const Numbers DATA = {1, 3, 5, 7};

/// The typical distance of w from 4 after each step (root of the mean square over many runs).
inline Numbers typical_distance(const std::function<double(int)>& lr, double start, int steps, int runs,
                                std::uint64_t seed) {
    lab::Generator rng(seed);
    Numbers squares(static_cast<std::size_t>(steps) + 1);
    for (int r = 0; r < runs; ++r) {
        double w = start;
        for (int t = 0; t <= steps; ++t) {
            squares[static_cast<std::size_t>(t)] += (w - 4) * (w - 4) / runs;
            w -= lr(t) * (w - DATA[static_cast<std::size_t>(rng.integers(4))]);
        }
    }
    for (double& s : squares) s = std::sqrt(s);
    return squares;
}

}  // namespace optimization
