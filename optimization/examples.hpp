#pragma once
/// @file
/// Small problems that the check and the figures share, so that both show the same numbers: the web
/// crawler, a curve through noisy points, and a regression with 10,000 examples.

#include <cmath>
#include <numbers>
#include <vector>

#include "common/linalg.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"

namespace optimization {

/// A page changes at random, `changes` times a day on average, and is visited `visits` times a day.
/// The result is the share of the day during which our copy is up to date.
inline double freshness(double changes, double visits) {
    const double x = changes / visits;  // changes between two visits
    return (1 - std::exp(-x)) / x;
}

/// Ten noisy points of a sine wave, and a polynomial with ten weights: as many weights as points, so
/// it can go through all of them.
struct NoisyCurve {
    static constexpr lab::i64 POINTS = 10;
    lab::ArrD x = lab::linspace(-1, 1, POINTS), y = lab::ArrD({POINTS});

    explicit NoisyCurve(lab::u64 seed) {
        lab::Generator rng(seed);
        for (lab::i64 i = 0; i < POINTS; ++i) y[i] = truth(x[i]) + rng.normal(0, 0.3);
    }
    static double truth(double at) { return std::sin(std::numbers::pi * at); }
    static double predict(const lab::ArrD& w, double at) {
        double sum = 0;
        for (lab::i64 k = w.size(); k-- > 0;) sum = sum * at + w[k];
        return sum;
    }
    /// The weights with the smallest ½ Σ (error)² + ½ λ Σ w². The penalty is the same as POINTS more
    /// equations, √λ · w = 0, in a least-squares problem.
    lab::ArrD fit(double lambda) const {
        lab::ArrD A({2 * POINTS, POINTS}), b({2 * POINTS, 1});
        for (lab::i64 i = 0; i < POINTS; ++i) {
            for (lab::i64 k = 0; k < POINTS; ++k) A(i, k) = std::pow(x[i], static_cast<double>(k));
            A(POINTS + i, i) = std::sqrt(lambda);
            b[i] = y[i];
        }
        return lab::lstsq(A, b).flatten();
    }
    /// Root of the mean squared error on the ten points, and against the true curve everywhere.
    double training_error(const lab::ArrD& w) const {
        double s = 0;
        for (lab::i64 i = 0; i < POINTS; ++i) s += std::pow(predict(w, x[i]) - y[i], 2) / static_cast<double>(POINTS);
        return std::sqrt(s);
    }
    static double new_error(const lab::ArrD& w) {
        double s = 0;
        for (const double at : lab::linspace(-1, 1, 201)) s += std::pow(predict(w, at) - truth(at), 2) / 201;
        return std::sqrt(s);
    }
};

/// 10,000 examples with 20 inputs; the answer is a weighted sum of the inputs plus noise. The inputs
/// have different sizes, so some weights are easy to find and others need many steps.
struct Regression {
    static constexpr lab::i64 EXAMPLES = 10000, INPUTS = 20;
    lab::ArrD X = lab::ArrD({EXAMPLES, INPUTS}), y = lab::ArrD({EXAMPLES, 1}), best;

    explicit Regression(lab::u64 seed = 0) {
        lab::Generator rng(seed);
        const lab::ArrD w = lab::randn(rng, {INPUTS, 1}), size = lab::linspace(1, 0.3, INPUTS);
        for (lab::i64 i = 0; i < EXAMPLES; ++i) {
            for (lab::i64 k = 0; k < INPUTS; ++k) {
                X(i, k) = size[k] * rng.standard_normal();
                y[i] += X(i, k) * w[k];
            }
            y[i] += rng.standard_normal();
        }
        best = lab::lstsq(X, y);
    }
    /// The mean of ½ (error)² over all examples.
    double loss(const lab::ArrD& w) const { return 0.5 * lab::mean(lab::square(lab::matmul(X, w) - y)); }
    lab::ArrD gradient(const lab::ArrD& w) const {
        return lab::matmul(X.t(), lab::matmul(X, w) - y) / static_cast<double>(EXAMPLES);
    }
    lab::ArrD batch_gradient(const lab::ArrD& w, const std::vector<lab::i64>& rows) const {
        const lab::ArrD Xb = X.take(rows);
        return lab::matmul(Xb.t(), lab::matmul(Xb, w) - y.take(rows)) / static_cast<double>(rows.size());
    }
};

}  // namespace optimization
