#pragma once
/// @file
/// The tests of this module as small functions: p-values, sample sizes, limits for many tests and for
/// peeking, updated beliefs. The programs, the figures and the check all use these functions, so what
/// you read in inference/README.md is what runs here. Copy what you need.
///
///     two_sided(1.96)                       0.05   the p-value of a z-score
///     coin_test(9, 10)                      0.021  9 of 10 tosses agree, or even more
///     compare_shares(30, 200, 50, 200).p    0.012  15% against 25%, 200 visitors each
///     needed_per_group(5, 2)                98     runs per version to find 2 ms when runs vary by 5 ms

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <numeric>
#include <vector>

#include "common/random.hpp"
#include "common/stats.hpp"

namespace inference {

using Values = std::vector<double>;

// ---------------------------------------------------------------- p-values

/// Share of a bell curve that is at least |z| standard deviations away from its centre, both sides
/// together. erfc keeps its precision far out, where 1 - normal_cdf(z) would be rounded to 0.
inline double two_sided(double z) { return std::erfc(std::abs(z) / std::numbers::sqrt2); }

/// P(exactly k of n independent tries succeed), with logarithms so that n may be large.
inline double binomial(double n, double k, double p) {
    return std::exp(lab::log_factorial(n) - lab::log_factorial(k) - lab::log_factorial(n - k) + k * std::log(p) +
                    (n - k) * std::log1p(-p));
}

/// k of n tosses of a fair coin show one side. How often is a fair coin at least as lopsided, counting
/// both sides?
inline double coin_test(int k, int n) {
    double p = 0;
    for (int j = std::max(k, n - k); j <= n; ++j) p += 2 * binomial(n, j, 0.5);
    return std::min(p, 1.0);
}

/// If a change does nothing, every difference could just as well have had the other sign. Try all 2^n
/// combinations of signs: which share has a sum at least as far from 0 as the real one?
inline double sign_flip_test(const Values& d) {
    const double real = std::abs(lab::total(d)) - 1e-9;  // equal sums must count, in spite of rounding
    std::size_t extreme = 0;
    const std::size_t patterns = std::size_t{1} << d.size();
    for (std::size_t signs = 0; signs < patterns; ++signs) {
        double sum = 0;
        for (std::size_t i = 0; i < d.size(); ++i) sum += signs >> i & 1 ? -d[i] : d[i];
        extreme += std::abs(sum) >= real;
    }
    return static_cast<double>(extreme) / static_cast<double>(patterns);
}
/// The same for many differences: random signs instead of all combinations. The real result counts as
/// one of the patterns, so p is never exactly 0.
inline double sign_flip_test(const Values& d, int flips, lab::Generator& rng) {
    const double real = std::abs(lab::total(d)) - 1e-9;
    int extreme = 1;
    for (int k = 0; k < flips; ++k) {
        double sum = 0;
        for (const double x : d) sum += rng.random() < 0.5 ? -x : x;
        extreme += std::abs(sum) >= real;
    }
    return static_cast<double>(extreme) / (flips + 1);
}

// ---------------------------------------------------------------- comparing two groups

struct Comparison {
    double difference = 0, se = 0;
    double z() const { return difference / se; }
    double p() const { return two_sided(z()); }
};

/// Two shares, B minus A. If nothing happened both groups have the same share, so it is estimated from
/// all visitors together.
inline Comparison compare_shares(double yes_a, double n_a, double yes_b, double n_b) {
    const double all = (yes_a + yes_b) / (n_a + n_b);
    return {yes_b / n_b - yes_a / n_a, std::sqrt(all * (1 - all) * (1 / n_a + 1 / n_b))};
}
/// Two averages, B minus A. Every group keeps its own variance.
inline Comparison compare_means(const Values& a, const Values& b) {
    const auto n = [](const Values& v) { return static_cast<double>(v.size()); };
    return {lab::average(b) - lab::average(a), std::sqrt(lab::variance(a, 1) / n(a) + lab::variance(b, 1) / n(b))};
}
/// Both versions got the same questions: only the difference of each pair counts.
inline Comparison compare_pairs(const Values& a, const Values& b) {
    Values d(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) d[i] = b[i] - a[i];
    return {lab::average(d), std::sqrt(lab::variance(d, 1) / static_cast<double>(d.size()))};
}
/// McNemar's test for right/wrong answers to the same questions. Questions that both get right or both
/// get wrong say nothing about who is better. If nobody is, each of the others is a toss of a coin.
inline double mcnemar(int only_a, int only_b) { return coin_test(only_a, only_a + only_b); }

/// Standard error of sum(part) / sum(whole), for example clicks / views, when only the USERS are
/// independent: add up the deviations inside each user first, then square.
inline double ratio_se(const Values& part, const Values& whole) {
    const double all = lab::total(whole), ratio = lab::total(part) / all;
    double squares = 0;
    for (std::size_t u = 0; u < part.size(); ++u) squares += std::pow(part[u] - ratio * whole[u], 2);
    return std::sqrt(squares) / all;
}

// ---------------------------------------------------------------- how much data?

/// (1.96 + 0.84)² = 7.85 for 5% false alarms and 80% power.
inline double planning_factor(double alpha = 0.05, double power = 0.8) {
    return std::pow(lab::normal_quantile(1 - alpha / 2) + lab::normal_quantile(power), 2);
}
/// Values per group to find an effect `delta` when single values vary by `sigma`.
inline double needed_per_group(double sigma, double delta, double alpha = 0.05, double power = 0.8) {
    return 2 * planning_factor(alpha, power) * sigma * sigma / (delta * delta);
}
/// The same when only one side is uncertain: one group against a known value, or the differences of pairs.
inline double needed_values(double sigma, double delta, double alpha = 0.05, double power = 0.8) {
    return needed_per_group(sigma, delta, alpha, power) / 2;
}
/// How often a test finds an effect that is `effect` standard errors large.
inline double power_of(double effect, double alpha = 0.05) {
    const double limit = lab::normal_quantile(1 - alpha / 2);
    return lab::normal_cdf(effect - limit) + lab::normal_cdf(-effect - limit);
}

// ---------------------------------------------------------------- less noise

/// The factor that removes most noise when theta * (x - mean of x) is subtracted from y.
inline double best_theta(const Values& x, const Values& y) { return lab::covariance(x, y) / lab::variance(x); }
inline Values adjusted(const Values& y, const Values& x, double theta) {
    const double middle = lab::average(x);
    Values out(y);
    for (std::size_t i = 0; i < y.size(); ++i) out[i] -= theta * (x[i] - middle);
    return out;
}

// ---------------------------------------------------------------- chi-square

inline double chi_square(const Values& observed, const Values& expected) {
    double sum = 0;
    for (std::size_t i = 0; i < observed.size(); ++i) sum += std::pow(observed[i] - expected[i], 2) / expected[i];
    return sum;
}
/// The same with equal expected counts.
inline double chi_square(const Values& observed) {
    return chi_square(observed, Values(observed.size(), lab::average(observed)));
}
/// The value that a fair system exceeds with probability alpha (df = degrees of freedom).
inline double chi_square_limit(double df, double alpha) {
    double lo = 0, hi = 10 * df + 100;
    for (int i = 0; i < 200; ++i) {
        const double middle = (lo + hi) / 2;
        (lab::chi2_sf(middle, df) > alpha ? lo : hi) = middle;
    }
    return hi;
}

// ---------------------------------------------------------------- many tests at once

enum class Rule { none, bonferroni, holm, benjamini_hochberg };

/// Which of these p-values count as a result?
inline std::vector<bool> accepted(const Values& p, Rule rule, double alpha = 0.05) {
    const std::size_t m = p.size();
    std::vector<std::size_t> order(m);  // positions, smallest p-value first
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return p[a] < p[b]; });

    const double all = static_cast<double>(m);
    std::size_t winners = 0;  // the first `winners` places are accepted
    for (std::size_t i = 0; i < m; ++i) {
        const double place = static_cast<double>(i + 1), value = p[order[i]];
        if (rule == Rule::benjamini_hochberg) {
            if (value <= place * alpha / all) winners = i + 1;  // the LAST place under the line counts
        } else {
            const double limit = rule == Rule::none         ? alpha
                                 : rule == Rule::bonferroni ? alpha / all
                                                            : alpha / (all - place + 1);
            if (value > limit) break;
            winners = i + 1;
        }
    }
    std::vector<bool> out(m, false);
    for (std::size_t i = 0; i < winners; ++i) out[order[i]] = true;
    return out;
}

// ---------------------------------------------------------------- peeking

/// You look at a test again and again, always after the same amount of new data, and stop as soon as
/// |z| passes the limit of that look. Returns the chance to have stopped by look 1, 2, ..., K.
///
/// With one unit of noise per look, z is S / sqrt(k), where S is a sum of k independent steps from a
/// bell curve. We follow the distribution of S over all tests that are still running: add one more step,
/// cut off what passes the limit, repeat (Armitage, McPherson and Rowe, 1969). `effect` is the true
/// effect, measured in standard errors at the last look; 0 means that nothing happened.
inline Values stopped_by(const Values& limits, double effect = 0) {
    const int cells = 400;  // Simpson's rule on an even number of cells
    const double step = effect / std::sqrt(static_cast<double>(limits.size()));
    const auto bell = [](double x) { return std::exp(-x * x / 2) / std::sqrt(2 * std::numbers::pi); };
    Values at = {0}, mass = {1}, out;  // before the first look: S = 0 for sure
    for (std::size_t k = 0; k < limits.size(); ++k) {
        const double edge = limits[k] * std::sqrt(static_cast<double>(k + 1)), h = 2 * edge / cells;
        Values next_at(cells + 1), next_mass(cells + 1);
        for (int i = 0; i <= cells; ++i) {
            const double x = -edge + i * h, weight = h / 3 * (i == 0 || i == cells ? 1 : i % 2 ? 4 : 2);
            double density = 0;
            for (std::size_t j = 0; j < at.size(); ++j) density += mass[j] * bell(x - at[j] - step);
            next_at[static_cast<std::size_t>(i)] = x;
            next_mass[static_cast<std::size_t>(i)] = weight * density;
        }
        at.swap(next_at);
        mass.swap(next_mass);
        out.push_back(1 - lab::total(mass));
    }
    return out;
}

/// The usual limit at every look: this is peeking.
inline Values same_limit(int looks, double limit = 1.959964) { return Values(static_cast<std::size_t>(looks), limit); }
/// O'Brien-Fleming: very strict at first, almost the usual limit at the end.
inline Values falling_limit(int looks, double last) {
    Values out;
    for (int k = 1; k <= looks; ++k) out.push_back(last * std::sqrt(static_cast<double>(looks) / k));
    return out;
}
/// Find the number that makes `looks` planned looks together a test with `alpha` false alarms.
template <class Shape>
Values honest_limits(Shape shape, int looks, double alpha = 0.05) {
    double lo = 1.5, hi = 5;
    for (int i = 0; i < 40; ++i) {
        const double middle = (lo + hi) / 2;
        (stopped_by(shape(looks, middle)).back() > alpha ? lo : hi) = middle;
    }
    return shape(looks, hi);
}
inline Values pocock(int looks, double alpha = 0.05) { return honest_limits(same_limit, looks, alpha); }
inline Values obrien_fleming(int looks, double alpha = 0.05) { return honest_limits(falling_limit, looks, alpha); }

/// Look whenever you like: bet against "nothing happened" and stop when 1 has grown to 1 / alpha. In a
/// fair game that happens with probability alpha at most, however long you play. The money here is spread
/// over all effects, positive and negative; `typical` is the effect the bet hopes for, in standard errors
/// after `looks` looks. Solved for z, "money = 1 / alpha" is a limit for each look.
inline Values betting_limits(int looks, double typical = 2.8, double alpha = 0.05) {
    const double rho = looks / (typical * typical);
    Values out;
    for (int k = 1; k <= looks; ++k)
        out.push_back(std::sqrt((k + rho) / k * (std::log((k + rho) / rho) + 2 * std::log(1 / alpha))));
    return out;
}

// ---------------------------------------------------------------- updating beliefs

/// What you believe about an unknown success rate: a - 1 successes and b - 1 failures more than "every
/// rate from 0 to 1 is equally plausible", which is Beta{1, 1}.
struct Beta {
    double a = 1, b = 1;
    Beta after(double successes, double failures) const { return {a + successes, b + failures}; }
    double mean() const { return a / (a + b); }
    double sd() const { return std::sqrt(a * b / ((a + b) * (a + b) * (a + b + 1))); }
    double density(double x) const {
        return std::exp(std::lgamma(a + b) - std::lgamma(a) - std::lgamma(b) + (a - 1) * std::log(x) +
                        (b - 1) * std::log1p(-x));
    }
};

/// The average of n values, pulled towards `usual` as if `c` more values with exactly that average had
/// been seen.
inline double shrunk(double average, double n, double usual, double c) { return (c * usual + n * average) / (c + n); }

}  // namespace inference
