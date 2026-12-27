#pragma once
/// @file
/// The shapes of this module, one line of C++ each. The walkthrough, the experiments, the figures and
/// the checks all call these functions, so the text and the pictures show the same curves.

#include <algorithm>
#include <cmath>

#include "common/stats.hpp"

namespace functions {

inline double line(double a, double b, double x) { return a + b * x; }           ///< a fixed start, then the same for each one
inline double shared_work(double k, double x) { return k / x; }                  ///< inverse proportion: x of them share the work k
inline double power(double c, double p, double x) { return c * std::pow(x, p); } ///< p = 2: everybody with everybody
inline double saturating(double k, double x) { return x / (x + k); }             ///< the tenth one hardly helps; one half at x = k
inline double blow_up(double x) { return 1 / (1 - x); }                          ///< almost full: no limit as x goes to 1
inline double mix(double a, double b, double t) { return a + t * (b - a); }      ///< t of the way from a to b (std::lerp in C++20)

// The bends that are used between the layers of a neural network.
inline double relu(double x) { return std::max(0.0, x); }
inline double sigmoid(double x) { return 1 / (1 + std::exp(-x)); }
inline double gelu(double x) { return x * lab::normal_cdf(x); }
inline double silu(double x) { return x * sigmoid(x); }

}  // namespace functions
