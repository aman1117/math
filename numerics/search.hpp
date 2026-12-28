#pragma once
/// @file
/// Finding where a function is 0: by halving an interval, and by following the slope (Newton).

#include <cmath>
#include <utility>

namespace numerics {

/// Halve [lo, hi] `steps` times, or until no double lies between the ends. f(lo) must be negative
/// and f(hi) positive. The result still contains a place where f changes from negative to positive.
template <class F>
std::pair<double, double> bisect(F f, double lo, double hi, int steps = 2000) {
    for (int i = 0; i < steps; ++i) {
        const double middle = lo + (hi - lo) / 2;  // (lo + hi) / 2 could overflow
        if (middle == lo || middle == hi) break;   // lo and hi are neighbours
        (f(middle) < 0 ? lo : hi) = middle;
    }
    return {lo, hi};
}

/// Newton's method: from x, go to where the tangent line crosses 0. It needs the slope of f.
template <class F, class S>
double newton(F f, S slope, double x, int steps) {
    for (int i = 0; i < steps; ++i) x -= f(x) / slope(x);
    return x;
}

/// The example of the README. Three objects are asked for 2, 1 and 1 times per second, and a cache
/// keeps each one for T seconds after its last request. The average number of objects in the cache.
inline double objects_cached(double T) { return (1 - std::exp(-2 * T)) + 2 * (1 - std::exp(-T)); }
inline double objects_slope(double T) { return 2 * std::exp(-2 * T) + 2 * std::exp(-T); }

}  // namespace numerics
