#pragma once
/// @file
/// The formulas of averages_tails/README.md as small functions: the exact chance that a share is far from
/// the truth, the limits that work without that calculation, and percentiles by sorting and counting.

#include <algorithm>
#include <cmath>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"

namespace averages_tails {

using namespace lab;

inline double real(i64 n) { return static_cast<double>(n); }

// ---------------------------------------------------------------- how far off is a share?

/// P(exactly k of n independent yes/no results are "yes"), if each is "yes" with probability p.
inline double exactly(i64 n, double p, i64 k) {
    if (k < 0 || k > n) return 0;
    const double all = real(n), yes = real(k);
    return std::exp(log_factorial(all) - log_factorial(yes) - log_factorial(all - yes) + yes * std::log(p) +
                    (all - yes) * std::log1p(-p));
}

/// P(at least k of n are "yes"), added up term by term.
inline double at_least(i64 n, double p, i64 k) {
    double s = 0;
    for (i64 i = n; i >= std::max<i64>(k, 0); --i) s += exactly(n, p, i);
    return s;
}

/// P(the share of "yes" among n results misses p by the margin or more), added up term by term.
inline double miss(i64 n, double p, double margin) {
    double s = 0;
    for (i64 k = 0; k <= n; ++k)
        if (std::abs(real(k) / real(n) - p) >= margin - 1e-12) s += exactly(n, p, k);
    return s;
}

/// The typical distance between a share of n results and the truth p.
inline double standard_error(double p, i64 n) { return std::sqrt(p * (1 - p) / real(n)); }

// ---------------------------------------------------------------- limits on being far off

/// At most this share of all averages of n values is off by the margin or more (sigma: of one value).
inline double chebyshev(double sigma, i64 n, double margin) {
    return std::min(1.0, sigma * sigma / (real(n) * margin * margin));
}
/// The same for values between 0 and 1. It falls exponentially with n.
inline double hoeffding(i64 n, double margin) { return std::min(1.0, 2 * std::exp(-2 * real(n) * margin * margin)); }
/// P(a count is more than its expected value m by the fraction r or more), for 0 < r <= 1.
inline double chernoff(double m, double r) { return std::exp(-r * r * m / 3); }

/// Round up, but forgive the last digits of a double: 2500000.0000000003 is meant to be 2,500,000.
inline i64 whole(double x) { return static_cast<i64>(std::ceil(x * (1 - 1e-12))); }
/// How many results are needed so that the share is off by the margin or more in at most `wrong` of all cases?
inline i64 needed_by_bell(double p, double margin, double wrong) {
    const double z = normal_quantile(1 - wrong / 2);
    return whole(p * (1 - p) * z * z / (margin * margin));
}
inline i64 needed_by_chebyshev(double p, double margin, double wrong) {
    return whole(p * (1 - p) / (margin * margin * wrong));
}
inline i64 needed_by_hoeffding(double margin, double wrong) {
    return whole(std::log(2 / wrong) / (2 * margin * margin));
}

// ---------------------------------------------------------------- the shape of a total

/// If chance[x] is the chance of the value x: the chances of every total of n independent such values.
inline std::vector<double> total_of(std::vector<double> chance, i64 n) {
    const auto add = [](const std::vector<double>& a, const std::vector<double>& b) {
        std::vector<double> sum(a.size() + b.size() - 1, 0.0);
        for (std::size_t i = 0; i < a.size(); ++i)
            if (a[i] > 1e-300)
                for (std::size_t j = 0; j < b.size(); ++j) sum[i + j] += a[i] * b[j];
        return sum;
    };
    std::vector<double> result = {1.0};  // the total of no values is 0 for sure
    for (; n > 0; n /= 2) {              // double the block, and use it if n has this binary digit
        if (n % 2) result = add(result, chance);
        if (n > 1) chance = add(chance, chance);
    }
    return result;
}

/// Mean, standard deviation and lopsidedness (the average cube of the z-score) of a list of chances.
struct Moments {
    double mean = 0, sd = 0, skew = 0;
};
inline Moments moments_of(const std::vector<double>& chance) {
    Moments s;
    double var = 0, cube = 0;
    for (std::size_t x = 0; x < chance.size(); ++x) s.mean += static_cast<double>(x) * chance[x];
    for (std::size_t x = 0; x < chance.size(); ++x) {
        const double d = static_cast<double>(x) - s.mean;
        var += d * d * chance[x];
        cube += d * d * d * chance[x];
    }
    s.sd = std::sqrt(var);
    s.skew = cube / (var * s.sd);
    return s;
}

/// One fair die, and the purchases of one visitor of a shop: 80% buy nothing, 1% buy 20 things.
inline std::vector<double> die() { return {0, 1.0 / 6, 1.0 / 6, 1.0 / 6, 1.0 / 6, 1.0 / 6, 1.0 / 6}; }
inline std::vector<double> purchases() {
    std::vector<double> chance(21, 0.0);
    chance[0] = 0.80;
    chance[1] = 0.10;
    chance[2] = 0.06;
    chance[5] = 0.03;
    chance[20] = 0.01;
    return chance;
}

// ---------------------------------------------------------------- a Count-Min sketch

/// How often a Count-Min sketch is too high by the share eps of all events or more, for 1, 2, ... rows.
/// The stream has `keys` keys with Zipf popularity (the i-th key gets a share proportional to 1/i).
inline std::vector<double> count_min_failures(int keys, int columns, double eps, int max_rows, int sketches,
                                              Generator& rng) {
    std::vector<double> events(static_cast<std::size_t>(keys));
    double all = 0;
    for (std::size_t i = 0; i < events.size(); ++i) {
        events[i] = 1 / (static_cast<double>(i) + 1);
        all += events[i];
    }
    std::vector<double> bad(static_cast<std::size_t>(max_rows), 0.0);
    for (int s = 0; s < sketches; ++s) {
        std::vector<double> smallest(events.size(), 1e300);
        for (std::size_t row = 0; row < bad.size(); ++row) {
            std::vector<double> cell(static_cast<std::size_t>(columns), 0.0);
            std::vector<std::size_t> column(events.size());
            for (std::size_t i = 0; i < events.size(); ++i) {
                column[i] = static_cast<std::size_t>(rng.integers(columns));
                cell[column[i]] += events[i];
            }
            for (std::size_t i = 0; i < events.size(); ++i) {
                smallest[i] =
                    std::min(smallest[i], cell[column[i]] - events[i]);  // what the others added to my counter
                bad[row] += smallest[i] >= eps * all;
            }
        }
    }
    for (double& b : bad) b /= static_cast<double>(keys) * sketches;
    return bad;
}

// ---------------------------------------------------------------- percentiles

/// The smallest value that at least a share q of all values does not exceed: sort, then count to
/// position q n (rounded up).
inline double percentile_by_count(std::vector<double> v, double q) {
    std::sort(v.begin(), v.end());
    return v[static_cast<std::size_t>(std::max<i64>(whole(q * static_cast<double>(v.size())), 1) - 1)];
}
inline std::vector<double> together(std::vector<double> a, const std::vector<double>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

}  // namespace averages_tails
