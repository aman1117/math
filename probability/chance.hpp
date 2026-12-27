#pragma once
/// @file
/// The formulas of this module as small C++ functions. The programs and the figures use them, and
/// probability_check.cpp compares each one with a list of all cases or with a simulation.

#include <cmath>

namespace probability {

/// P(at least one of n independent events), each with probability p: 1 - (1 - p)^n.
/// Written with log1p and expm1, because for p = 2^-64 a double rounds 1 - p to exactly 1.
inline double at_least_one(double n, double p) { return -std::expm1(n * std::log1p(-p)); }

/// P(all n copies are down). A common cause (probability c) takes all of them at once; in the rest
/// of the time every copy fails on its own with probability q.
inline double all_down(int n, double q, double c = 0) { return c + (1 - c) * std::pow(q, n); }

/// Bayes' rule: how likely is it that something is broken, now that the alert fires?
/// Real alerts divided by all alerts.
inline double bayes(double base_rate, double hit_rate, double false_alarm_rate) {
    const double real = base_rate * hit_rate, wrong = (1 - base_rate) * false_alarm_rate;
    return real / (real + wrong);
}

/// P(n random values out of N possible ones are all different): value number i + 1 must avoid the
/// i values before it.
inline double all_different(int n, double N) {
    double p = 1;
    for (int i = 1; i < n; ++i) p *= 1 - i / N;
    return p;
}
/// P(at least two of n random values are equal), for any size: 1 - e^(-pairs / N).
inline double collision(double n, double N) { return -std::expm1(-n * (n - 1) / 2 / N); }

/// Average number of empty bins after n balls into m bins: m (1 - 1/m)^n.
inline double empty_bins(double n, double m) { return m * std::pow(1 - 1 / m, n); }

/// Average number of balls until no bin is empty: m (1 + 1/2 + ... + 1/m).
inline double balls_until_full(int m) {
    double sum = 0;
    for (int j = m; j >= 1; --j) sum += 1.0 / j;
    return m * sum;
}

}  // namespace probability
