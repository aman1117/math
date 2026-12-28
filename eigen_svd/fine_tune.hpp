#pragma once
/// @file
/// Fine-tuning in small: one linear layer learns a new task from a few noisy examples. Used by
/// update_rank.cpp, by the spectrum picture and by the check.
///
/// The old weights are W0. The new task wants W0 + T, and T has a low rank: the task differs from the
/// old one in only a few directions. The examples are y = (W0 + T) x + noise. What the old weights
/// already predict drops out, so every update is fitted to the rest, y − W0 x = T x + noise.
///
/// As in the ml repo, one example is one ROW here: rest = X · update.

#include "common/linalg.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"
#include "eigen_svd/by_hand.hpp"

namespace eigen_svd {

struct Task {
    i64 inputs = 64, outputs = 48;
    i64 needed = 4;  ///< the rank of the change that the task really needs
    i64 examples = 200;
    double noise = 1;  ///< standard deviation of the noise in every output
    u64 seed = 0;
};

class FineTune {
  public:
    explicit FineTune(const Task& task) : t_(task) {
        Generator rng(t_.seed);
        // Entries of size 1/√inputs, so that T x has about the same size as the noise of 1.
        const double scale = 1 / std::sqrt(static_cast<double>(t_.inputs * t_.needed));
        const ArrD down = randn(rng, {t_.inputs, t_.needed}), up = randn(rng, {t_.needed, t_.outputs});
        needed_ = matmul(down, up) * scale;
        const ArrD X = randn(rng, {t_.examples, t_.inputs}),
                   rest = matmul(X, needed_) + randn(rng, {t_.examples, t_.outputs}) * t_.noise;
        XtX_ = matmul(X.t(), X);
        Xt_rest_ = matmul(X.t(), rest);
        rest_squares_ = sum(rest * rest);
        X_new_ = randn(rng, {2000, t_.inputs});
        rest_new_ = matmul(X_new_, needed_) + randn(rng, {2000, t_.outputs}) * t_.noise;
    }

    /// The change that the task needs. Nobody knows it in practice.
    const ArrD& needed() const { return needed_; }

    /// Full fine-tuning until nothing improves any more: all weights are free. This is least squares,
    /// solved by the normal equations: two small tables hold all that the examples say.
    ArrD full_update() const { return solve(XtX_, Xt_rest_); }

    /// LoRA with rank r: the update is A B with r numbers in the middle. With B fixed, the best A is an
    /// ordinary least-squares problem, and the other way round. Repeat both until nothing changes.
    ArrD lora_update(i64 r) const {
        const ArrD free = full_update();
        ArrD B = svd(free).Vt.slice(0, r, 0), A;
        for (int round = 0; round < 60; ++round) {
            A = solve(matmul(B, B.t()), matmul(B, free.t())).t();  // A B as close as possible to the free update
            B = solve(matmul(A.t(), matmul(XtX_, A)),
                      matmul(A.t(), Xt_rest_));  // (X A) B as close as possible to the examples
        }
        return matmul(A, B);
    }

    /// Average squared error per output on the examples of the training: ‖rest − X · update‖², multiplied out.
    double error_on_seen_data(const ArrD& update) const {
        const double squares = rest_squares_ - 2 * sum(update * Xt_rest_) + sum(update * matmul(XtX_, update));
        return squares / static_cast<double>(t_.examples * t_.outputs);
    }
    /// Average squared error per output on 2,000 examples that no training has seen. Even a perfect
    /// update keeps the noise, noise².
    double error_on_new_data(const ArrD& update) const {
        const ArrD miss = rest_new_ - matmul(X_new_, update);
        return mean(miss * miss);
    }
    double error_without_training() const { return error_on_new_data(zeros({t_.inputs, t_.outputs})); }

  private:
    Task t_;
    ArrD needed_, XtX_, Xt_rest_, X_new_, rest_new_;
    double rest_squares_ = 0;
};

}  // namespace eigen_svd
