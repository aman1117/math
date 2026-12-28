#pragma once
/// @file
/// The curves of this module with their slopes, and the two ways to measure a slope. The walkthrough,
/// the experiments, the figures and the checks call these functions, so all of them show the same curves.

#include <cmath>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "common/fmt.hpp"

namespace derivatives {

using lab::f;
using Fn = std::function<double(double)>;

// ---------------------------------------------------------------- measuring a slope

/// Nudge the input to one side. The error shrinks like h.
inline double one_sided(const Fn& fn, double x, double h) { return (fn(x + h) - fn(x)) / h; }
/// Nudge it to both sides. The error shrinks like h². This is what every gradient check does.
inline double two_sided(const Fn& fn, double x, double h) { return (fn(x + h) - fn(x - h)) / (2 * h); }

// ---------------------------------------------------------------- the running examples of the README

/// The smallest network: one weight w. It predicts w·x, and its loss is the squared error.
struct TinyNet {
    double x = 2, y = 10;
    double predict(double w) const { return w * x; }
    double loss(double w) const { return (predict(w) - y) * (predict(w) - y); }
    double slope(double w) const { return 2 * (predict(w) - y) * x; }
};

/// Time lost by a training job that saves its state every t minutes: C/t for saving, t/(2M) for repeating.
struct Checkpoint {
    double save = 2, between_failures = 100;  ///< C and M, in minutes
    double waste(double t) const { return save / t + t / (2 * between_failures); }
    double slope(double t) const { return -save / (t * t) + 1 / (2 * between_failures); }
    double curvature(double t) const { return 2 * save / (t * t * t); }
    double best() const { return std::sqrt(2 * between_failures * save); }
};

// ---------------------------------------------------------------- curves and their slopes

inline double sigmoid(double z) { return 1 / (1 + std::exp(-z)); }
/// ln σ(z), written so that it stays exact for very negative z.
inline double log_sigmoid(double z) { return z < 0 ? z - std::log1p(std::exp(z)) : -std::log1p(std::exp(-z)); }

struct Curve {
    std::string name, formula, slope_formula;
    Fn value, slope;
};

inline const std::vector<Curve>& curves() {
    static const std::vector<Curve> all = {
        {"square", "x²", "2x", [](double x) { return x * x; }, [](double x) { return 2 * x; }},
        {"cube", "x³", "3x²", [](double x) { return x * x * x; }, [](double x) { return 3 * x * x; }},
        {"root", "√x", "1 / (2√x)", [](double x) { return std::sqrt(x); },
         [](double x) { return 1 / (2 * std::sqrt(x)); }},
        {"reciprocal", "1/x", "−1/x²", [](double x) { return 1 / x; }, [](double x) { return -1 / (x * x); }},
        {"exp", "e^x", "e^x", [](double x) { return std::exp(x); }, [](double x) { return std::exp(x); }},
        {"log", "ln x", "1/x", [](double x) { return std::log(x); }, [](double x) { return 1 / x; }},
        {"sigmoid", "a = 1 / (1 + e^(−x))", "a(1 − a)", sigmoid,
         [](double x) { return sigmoid(x) * (1 - sigmoid(x)); }},
        {"tanh", "a = tanh x", "1 − a²", [](double x) { return std::tanh(x); },
         [](double x) { return 1 - std::tanh(x) * std::tanh(x); }},
        {"logsigmoid", "ln σ(x)", "1 − σ(x) = σ(−x)", log_sigmoid, [](double x) { return sigmoid(-x); }},
        {"silu", "x·σ(x)", "σ + x·σ(1 − σ)", [](double x) { return x * sigmoid(x); },
         [](double x) { return sigmoid(x) + x * sigmoid(x) * (1 - sigmoid(x)); }},
        {"relu", "max(0, x)", "1 if x > 0, else 0", [](double x) { return x > 0 ? x : 0.0; },
         [](double x) { return x > 0 ? 1.0 : 0.0; }}};
    return all;
}
inline const Curve& curve(std::string_view name) {
    for (const Curve& c : curves())
        if (c.name == name) return c;
    throw std::invalid_argument("no curve named " + std::string(name));
}

}  // namespace derivatives
