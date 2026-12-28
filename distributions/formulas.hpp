#pragma once
/// @file
/// The distributions of this module as small functions: the probability of one value, and the mean
/// and standard deviation. The last table of the README lists the same formulas.
///
///     binomial(60, 0, 0.01)          none of 60 servers is down, if each is down 1% of the time
///     binomial_stats(60, 0.01)       {mean 0.6, standard deviation 0.77}
///     at_least(4, 2, 0.99)           2 or more of 4 replicas have answered
///
/// The programs of this module draw and simulate with these functions. distributions_check.cpp
/// compares every one of them with a list of all cases or with a simulation.

#include <algorithm>
#include <cmath>
#include <limits>

#include "common/fmt.hpp"
#include "common/stats.hpp"

namespace distributions {

using namespace lab;

struct Stats {
    double mean = 0, sd = 0;
};

// ---------------------------------------------------------------- counting

/// P(exactly k of n independent tries succeed). Works with logarithms, so n may be large.
inline double binomial(double n, double k, double p) {
    if (k < 0 || k > n) return 0;
    if (p <= 0) return k == 0 ? 1 : 0;
    if (p >= 1) return k == n ? 1 : 0;
    return std::exp(log_factorial(n) - log_factorial(k) - log_factorial(n - k) + k * std::log(p) +
                    (n - k) * std::log1p(-p));
}
inline Stats binomial_stats(double n, double p) { return {n * p, std::sqrt(n * p * (1 - p))}; }

/// P(k or more of n succeed). This is also the chance that the k-th fastest of n answers has
/// arrived, if each answer has arrived with probability p.
inline double at_least(int n, int k, double p) {
    double s = 0;
    for (int j = std::max(k, 0); j <= n; ++j) s += binomial(n, j, p);
    return std::min(s, 1.0);
}

/// P(k rare events), when lambda of them are expected.
inline double poisson(double k, double lambda) {
    return k < 0 ? 0 : std::exp(k * std::log(lambda) - lambda - log_factorial(k));
}
inline Stats poisson_stats(double lambda) { return {lambda, std::sqrt(lambda)}; }

/// P(k marked things among n that are drawn without putting back), when K of all N are marked.
inline double hypergeometric(double N, double K, double n, double k) {
    return choose(K, k) * choose(N - K, n - k) / choose(N, n);
}
inline Stats hypergeometric_stats(double N, double K, double n) {
    const double p = K / N;
    return {n * p, std::sqrt(n * p * (1 - p) * (N - n) / (N - 1))};
}

// ---------------------------------------------------------------- waiting

/// P(the first success comes at try k), k = 1, 2, 3, ...
inline double geometric(double k, double p) { return k < 1 ? 0 : std::pow(1 - p, k - 1) * p; }
/// Tries until the r-th success; r = 1 is the geometric distribution.
inline Stats tries_stats(double p, double r = 1) { return {r / p, std::sqrt(r * (1 - p)) / p}; }

/// P(an event that can come at any moment is not there after t), if it takes `mean` on average.
inline double still_waiting(double t, double mean) { return t <= 0 ? 1 : std::exp(-t / mean); }

// ---------------------------------------------------------------- shapes

inline Stats uniform_stats(double a, double b) { return {(a + b) / 2, (b - a) / std::sqrt(12.0)}; }
/// Whole numbers 1, 2, ..., n, all equally likely.
inline Stats whole_uniform_stats(double n) { return {(n + 1) / 2, std::sqrt((n * n - 1) / 12)}; }

/// Height of the bell curve with mean 0 and standard deviation 1.
inline double bell(double z) { return std::exp(-z * z / 2) / std::sqrt(2 * 3.14159265358979323846); }

/// e^(mu + sigma Z): its logarithm is normal.
inline Stats lognormal_stats(double mu, double sigma) {
    const double mean = std::exp(mu + sigma * sigma / 2);
    return {mean, mean * std::sqrt(std::expm1(sigma * sigma))};
}
inline double lognormal_quantile(double q, double mu, double sigma) {
    return std::exp(mu + sigma * normal_quantile(q));
}

/// Sizes that start at `smallest`; the share larger than x is (smallest / x)^alpha.
inline Stats pareto_stats(double smallest, double alpha) {
    const double inf = std::numeric_limits<double>::infinity();
    return {alpha > 1 ? smallest * alpha / (alpha - 1) : inf,
            alpha > 2 ? smallest / (alpha - 1) * std::sqrt(alpha / (alpha - 2)) : inf};
}

/// 1 + 1/2^s + 1/3^s + ... + 1/n^s. Long sums end with an integral (Euler-Maclaurin), so even a
/// billion terms are fast.
inline double harmonic(double n, double s = 1) {
    const double cut = std::min(n, 100000.0);
    double sum = 0;
    for (double i = cut; i >= 1; --i) sum += std::pow(i, -s);  // small terms first: less rounding
    if (n <= cut) return sum;
    const double area = s == 1 ? std::log(n / cut) : (std::pow(n, 1 - s) - std::pow(cut, 1 - s)) / (1 - s);
    return sum + area + (std::pow(n, -s) - std::pow(cut, -s)) / 2;
}

// ---------------------------------------------------------------- the fastest, the slowest, the k-th

/// The k-th fastest of n exponential waits with mean 1: n run, then n - 1, then n - 2, ...
inline Stats kth_wait_stats(int n, int k) {
    double mean = 0, var = 0;
    for (int left = n; left > n - k; --left) {
        mean += 1.0 / left;
        var += 1.0 / left / left;
    }
    return {mean, std::sqrt(var)};
}

}  // namespace distributions
