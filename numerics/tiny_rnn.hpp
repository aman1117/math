#pragma once
/// @file
/// A small recurrent network that learns to predict the next character of a text. It is the model of
/// the ml repo (its rnn/ module), trained in the same way (backpropagation through time, clipped
/// gradients, Adagrad), but in one page. butterfly.cpp trains it twice to show how a difference in the
/// 16th digit grows.

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

#include "common/random.hpp"
#include "common/worse.hpp"

namespace numerics {

using namespace lab;

inline constexpr std::string_view NIGHT_SHIFT =
    "the night was quiet and the servers hummed. a small red light went on, then another. nina put down her "
    "tea and looked at the screen. the queue was growing, slowly at first, then faster. she knew this shape. "
    "a disk had died, and a second one was slow. she moved the traffic to the other zone, and the line on the "
    "graph came down again. the red lights went out, one after the other. outside, the first birds began to "
    "sing. nina wrote the story into the log, so that the next person would know. then she finished her tea, "
    "which was cold by now, and waited for the morning. ";

class TinyRnn {
  public:
    std::vector<double> w;  ///< all weights in one row: input U, memory W, output O, two rows of biases

    TinyRnn(std::string_view text, int hidden, std::uint64_t seed, int chunk = 25, double rate = 0.1)
        : H(hidden), chunk_(chunk), rate_(rate) {
        std::string letters(text);
        std::sort(letters.begin(), letters.end());
        letters.erase(std::unique(letters.begin(), letters.end()), letters.end());
        V = static_cast<int>(letters.size());
        for (const char c : text) data_.push_back(static_cast<int>(letters.find(c)));
        Generator rng(seed);
        w.resize(size(), 0);
        for (std::size_t i = 0; i < w.size() - static_cast<std::size_t>(H + V); ++i)
            w[i] = rng.normal(0, 0.01);  // biases start at 0
        squares_.resize(size(), 0);
        memory_.resize(at(H), 0);
    }

    /// Learn from the next piece of the text. Returns the loss, summed over the characters of the piece.
    double step() {
        if (from_ + at(chunk_) + 1 > data_.size()) {
            from_ = 0;
            std::fill(memory_.begin(), memory_.end(), 0.0);
        }
        const double *U = w.data(), *W = U + H * V, *O = W + H * H, *b = O + V * H, *c = b + H;
        std::vector<std::vector<double>> h(at(chunk_ + 1), memory_), p(at(chunk_), std::vector<double>(at(V)));
        double loss = 0;
        for (int t = 0; t < chunk_; ++t) {
            const int in = data_[from_ + at(t)], next = data_[from_ + at(t) + 1];
            for (int i = 0; i < H; ++i) {
                double s = U[i * V + in] + b[i];
                for (int j = 0; j < H; ++j) s += W[i * H + j] * h[at(t)][at(j)];
                h[at(t + 1)][at(i)] = std::tanh(s);
            }
            double top = -1e300, total = 0;
            for (int k = 0; k < V; ++k) {
                double s = c[k];
                for (int i = 0; i < H; ++i) s += O[k * H + i] * h[at(t + 1)][at(i)];
                p[at(t)][at(k)] = s;
                top = std::max(top, s);
            }
            for (double& x : p[at(t)]) total += x = std::exp(x - top);  // softmax with the largest score subtracted
            for (double& x : p[at(t)]) x /= total;
            loss -= std::log(p[at(t)][at(next)]);
        }

        std::vector<double> g(w.size(), 0), back(at(H), 0);
        double *dU = g.data(), *dW = dU + H * V, *dO = dW + H * H, *db = dO + V * H, *dc = db + H;
        for (int t = chunk_ - 1; t >= 0; --t) {
            const std::vector<double>&now = h[at(t + 1)], &before = h[at(t)];
            p[at(t)][at(data_[from_ + at(t) + 1])] -=
                1;  // slope of the loss: probability minus 1 for the right character
            for (int k = 0; k < V; ++k) {
                const double e = p[at(t)][at(k)];
                dc[k] += e;
                for (int i = 0; i < H; ++i) {
                    dO[k * H + i] += e * now[at(i)];
                    back[at(i)] += O[k * H + i] * e;
                }
            }
            std::vector<double> earlier(at(H), 0);
            for (int i = 0; i < H; ++i) {
                const double d = back[at(i)] * (1 - now[at(i)] * now[at(i)]);  // back through tanh
                db[i] += d;
                dU[i * V + data_[from_ + at(t)]] += d;
                for (int j = 0; j < H; ++j) {
                    dW[i * H + j] += d * before[at(j)];
                    earlier[at(j)] += W[i * H + j] * d;
                }
            }
            back = earlier;
        }
        for (std::size_t i = 0; i < w.size(); ++i) {  // Adagrad with clipped gradients
            const double d = std::clamp(g[i], -5.0, 5.0);
            squares_[i] += d * d;
            w[i] -= rate_ * d / std::sqrt(squares_[i] + 1e-8);
        }
        memory_ = h.back();
        from_ += at(chunk_);
        return loss;
    }

    /// The largest difference between two weights at the same place.
    static double distance(const TinyRnn& a, const TinyRnn& b) {
        double d = 0;
        for (std::size_t i = 0; i < a.w.size(); ++i) d = worse(d, std::abs(a.w[i] - b.w[i]));
        return d;
    }

    int V = 0, H;

  private:
    static std::size_t at(int i) { return static_cast<std::size_t>(i); }
    std::size_t size() const { return at(H * V + H * H + V * H + H + V); }

    int chunk_;
    double rate_;
    std::vector<int> data_;
    std::size_t from_ = 0;
    std::vector<double> memory_, squares_;
};

/// Fit the line y = slope · x + start to 20 points by gradient descent. This problem has one valley,
/// so two runs always come together again.
class LineFit {
  public:
    double slope = 0, start = 0;

    explicit LineFit(std::uint64_t seed) {
        Generator rng(seed);
        for (int i = 0; i < 20; ++i) {
            x_.push_back(i / 20.0);
            y_.push_back(3 * i / 20.0 + 1 + rng.normal(0, 0.1));
        }
    }
    double step(double rate = 0.5) {
        double loss = 0, ds = 0, db = 0;
        for (std::size_t i = 0; i < x_.size(); ++i) {
            const double e = slope * x_[i] + start - y_[i];
            loss += e * e / static_cast<double>(x_.size());
            ds += 2 * e * x_[i] / static_cast<double>(x_.size());
            db += 2 * e / static_cast<double>(x_.size());
        }
        slope -= rate * ds;
        start -= rate * db;
        return loss;
    }

  private:
    std::vector<double> x_, y_;
};

}  // namespace numerics
