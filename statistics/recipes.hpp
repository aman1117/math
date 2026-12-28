#pragma once
/// @file
/// The formulas of this module as small C++ functions. The programs, the figures and the check all
/// use these, so what you read in statistics/README.md is what runs here. Copy what you need.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "common/random.hpp"
#include "common/stats.hpp"

namespace statistics {

using Values = std::vector<double>;

inline Values sorted(Values v) {
    std::sort(v.begin(), v.end());
    return v;
}

// ---------------------------------------------------------------- percentiles

/// The value at a place of a sorted list. Places count from 1. A place between two values means the
/// point on the straight line between them; a place outside the list means the first or last value.
inline double at_place(const Values& s, double place) {
    const double p = std::clamp(place, 1.0, static_cast<double>(s.size()));
    const auto k = static_cast<std::size_t>(p);
    return k == s.size() ? s[k - 1] : s[k - 1] + (p - static_cast<double>(k)) * (s[k] - s[k - 1]);
}

/// The place of the q-quantile by counting: the first place that has at least a share q of all n
/// values at or before it. In floating point 0.55 * 100 is 55.00000000000001, and rounding that up
/// would give 56; so a tiny amount is taken off first.
inline double nearest_place(double n, double q) { return std::max(1.0, std::ceil(q * n - 1e-9)); }

/// Three rules for the q-quantile (0 < q < 1) of sorted values. They agree for large samples.
inline double nearest_rank(const Values& s, double q) {
    return at_place(s, nearest_place(static_cast<double>(s.size()), q));
}
inline double linear_inclusive(const Values& s, double q) {
    return at_place(s, 1 + q * (static_cast<double>(s.size()) - 1));
}
inline double linear_exclusive(const Values& s, double q) {
    return at_place(s, q * (static_cast<double>(s.size()) + 1));
}

/// nearest_rank() of an unsorted list without sorting all of it: time proportional to N.
inline double quick_percentile(Values v, double q) {
    const auto k = v.begin() + static_cast<std::ptrdiff_t>(nearest_place(static_cast<double>(v.size()), q)) - 1;
    std::nth_element(v.begin(), k, v.end());
    return *k;
}

// ---------------------------------------------------------------- histogram

/// Counts of values in buckets (edges[i], edges[i + 1]]: the upper edge belongs to the bucket. A
/// value outside all edges is counted in the nearest bucket.
struct Buckets {
    Values edges, counts;

    explicit Buckets(Values e) : edges(std::move(e)), counts(edges.size() - 1, 0.0) {}
    std::size_t bucket_of(double x) const {
        const auto it = std::lower_bound(edges.begin() + 1, edges.end() - 1, x);
        return static_cast<std::size_t>(it - edges.begin()) - 1;
    }
    void add(double x) { ++counts[bucket_of(x)]; }
    /// The histogram of both data sets together, exactly.
    void merge(const Buckets& other) {
        for (std::size_t i = 0; i < counts.size(); ++i) counts[i] += other.counts[i];
    }
    double total() const { return lab::total(counts); }
    /// Read a quantile: find the bucket that holds the place q * N, then walk into it as far as the
    /// place is inside, as if its values were spread evenly.
    double quantile(double q) const {
        const double place = q * total();
        double before = 0;
        std::size_t i = 0;
        while (i + 1 < counts.size() && before + counts[i] < place) before += counts[i++];
        return edges[i] + (edges[i + 1] - edges[i]) * (place - before) / counts[i];
    }
};

// ---------------------------------------------------------------- intervals

struct Interval {
    double lo = 0, hi = 0;
    bool contains(double x) const { return lo <= x && x <= hi; }
    double width() const { return hi - lo; }
};

/// Share ± z standard errors, with the standard error computed from the measured share.
inline Interval simple_interval(double successes, double n, double z = 1.96) {
    const double p = successes / n, half = z * std::sqrt(p * (1 - p) / n);
    return {p - half, p + half};
}
/// All shares p whose distance from the measured share is at most z standard errors, with the
/// standard error computed from p itself. It stays honest for few trials and for shares near 0 or 1.
inline Interval wilson_interval(double successes, double n, double z = 1.96) {
    const double p = successes / n, zz = z * z;
    const double middle = (p + zz / (2 * n)) / (1 + zz / n),
                 half = z * std::sqrt(p * (1 - p) / n + zz / (4 * n * n)) / (1 + zz / n);
    return {middle - half, middle + half};
}

/// The same number of values, drawn from the data with putting back.
inline Values resample(const Values& data, lab::Generator& rng) {
    Values r(data.size());
    for (double& x : r) x = data[static_cast<std::size_t>(rng.integers(static_cast<std::int64_t>(data.size())))];
    return r;
}
/// The statistic of many resamples, sorted.
template <class F>
Values bootstrap(const Values& data, F statistic, int resamples, lab::Generator& rng) {
    Values out;
    for (int b = 0; b < resamples; ++b) out.push_back(statistic(resample(data, rng)));
    return sorted(std::move(out));
}
/// The middle 95% of the resampled statistics.
inline Interval middle_95(const Values& sorted_values) {
    return {nearest_rank(sorted_values, 0.025), nearest_rank(sorted_values, 0.975)};
}

// ---------------------------------------------------------------- moving averages

/// Mean of the last w values (of fewer at the start).
inline Values window_average(const Values& x, std::size_t w) {
    Values out;
    double sum = 0;
    for (std::size_t t = 0; t < x.size(); ++t) {
        sum += x[t] - (t >= w ? x[t - w] : 0);
        out.push_back(sum / static_cast<double>(std::min(t + 1, w)));
    }
    return out;
}
/// Keep the share beta of the old average and add 1 - beta of the new value.
inline Values exponential_average(const Values& x, double beta, double start) {
    Values out;
    double m = start;
    for (const double v : x) out.push_back(m = beta * m + (1 - beta) * v);
    return out;
}

// ---------------------------------------------------------------- likelihood

/// ln of the probability to see exactly this series of `successes` hits and `failures` misses.
inline double log_likelihood(double p, double successes, double failures) {
    return successes * std::log(p) + failures * std::log(1 - p);
}
inline double sigmoid(double z) { return 1 / (1 + std::exp(-z)); }
/// The surprise about one yes/no answer (label 1 or 0) for a model that said "yes" with sigmoid(z).
inline double logistic_loss(double z, bool yes) { return -std::log(sigmoid(yes ? z : -z)); }

}  // namespace statistics
