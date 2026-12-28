#pragma once
/// @file
/// Random arrows and random points in n dimensions, for the lesson "High dimensions". The program
/// high_dimensions.cpp, the figures and the check all use these functions with the same seed, so they
/// all show the same numbers.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "common/nd.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"

namespace vectors {

using namespace lab;

/// Bell-curve entries have no favourite axis, so this arrow points in a random direction.
inline ArrD random_arrow(Generator& rng, i64 n) { return randn(rng, {n}); }

inline double cosine(const ArrD& a, const ArrD& b) { return dot(a, b) / (norm(a) * norm(b)); }
inline double degrees(double cosine) { return std::acos(cosine) * 180 / std::numbers::pi; }

/// The cosine of the angle between two random arrows, for many pairs.
inline std::vector<double> random_cosines(u64 seed, i64 n, i64 pairs) {
    Generator rng({seed, static_cast<u64>(n)});
    std::vector<double> out;
    for (i64 k = 0; k < pairs; ++k) {
        const ArrD a = random_arrow(rng, n);
        out.push_back(cosine(a, random_arrow(rng, n)));
    }
    return out;
}

/// 90% of the angles lie between 90° − this and 90° + this.
inline double angle_range(const std::vector<double>& cosines) {
    std::vector<double> off;
    for (const double c : cosines) off.push_back(std::abs(degrees(c) - 90));
    return percentile(off, 90);
}

/// Distances from a query to `count` random points. With groups > 0 every point is one of the group
/// centres plus noise, and so is the query. One query can be lucky, so 101 queries are tried and the
/// one in the middle is returned (sorted by how much farther the farthest point is than the nearest).
inline std::vector<double> typical_distances(u64 seed, i64 n, i64 count, i64 groups = 0, double noise = 0) {
    Generator rng({seed, static_cast<u64>(n), static_cast<u64>(groups)});
    const ArrD centres = randn(rng, {std::max<i64>(groups, 1), n});
    const auto draw = [&] {
        return groups ? centres.row(rng.integers(groups)) + noise * random_arrow(rng, n) : random_arrow(rng, n);
    };
    ArrD points({count, n});
    for (i64 i = 0; i < count; ++i) points.set_row(i, draw());

    std::vector<std::pair<double, std::vector<double>>> tries;
    for (int q = 0; q < 101; ++q) {
        const ArrD query = draw();
        std::vector<double> d;
        for (i64 i = 0; i < count; ++i) {
            double s = 0;
            for (i64 k = 0; k < n; ++k) s += (points[i * n + k] - query[k]) * (points[i * n + k] - query[k]);
            d.push_back(std::sqrt(s));
        }
        const auto [lo, hi] = std::minmax_element(d.begin(), d.end());
        tries.emplace_back(*hi / *lo, std::move(d));
    }
    std::nth_element(tries.begin(), tries.begin() + 50, tries.end());
    return tries[50].second;
}

/// Replace every row of X by k dot products with random arrows, divided by √k.
inline ArrD random_projection(Generator& rng, const ArrD& X, i64 k) {
    return matmul(X, randn(rng, {X.dim(1), k})) / std::sqrt(static_cast<double>(k));
}

/// How wrong the distances between the rows of Y are, compared with X: the root of the average
/// squared relative error.
inline double distance_error(const ArrD& X, const ArrD& Y) {
    double square = 0, pairs = 0;
    for (i64 i = 0; i < X.dim(0); ++i)
        for (i64 j = 0; j < i; ++j) {
            square += std::pow(norm(Y.row(i) - Y.row(j)) / norm(X.row(i) - X.row(j)) - 1, 2);
            ++pairs;
        }
    return std::sqrt(square / pairs);
}

}  // namespace vectors
