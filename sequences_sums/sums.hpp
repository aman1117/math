#pragma once
/// @file
/// The formulas of this module as short functions. The figures, the programs and the check all use them, and
/// sequences_sums_check.cpp compares every shortcut with the plain loop that it replaces.
///
///   arithmetic_sum   20 + 40 + ... + 100        how many, times the average of the first and the last
///   geometric_sum    1000 + 200 + 40 + 8        (first term - first missing term) / (1 - ratio)
///   harmonic         1 + 1/2 + ... + 1/n        no shortcut that is exact; ln n + 0.577 is close
///   iterate          x, f(x), f(f(x)), ...      a recurrence is a loop
///   running_total    any window with one subtraction; differences() undoes it
///   largest_so_far   the number that only goes up

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"

namespace sequences_sums {

using namespace lab;
using List = std::vector<double>;

// ---------------------------------------------------------------- three famous sums

inline double arithmetic_sum(double first, double last, double count) { return count * (first + last) / 2; }

inline double geometric_sum(double first, double ratio, int count) {
    if (ratio == 1) return first * count;  // all terms are equal, and 1 - ratio would be 0
    const double missing = first * std::pow(ratio, count);
    return (first - missing) / (1 - ratio);
}

/// The same list without an end. It only has a sum if the ratio lies between -1 and 1.
inline double endless_sum(double first, double ratio) {
    if (ratio >= 1) return std::numeric_limits<double>::infinity();
    if (ratio <= -1) return std::numeric_limits<double>::quiet_NaN();  // it jumps up and down for ever
    return first / (1 - ratio);
}

/// 1 + 1/2^alpha + ... + 1/n^alpha. The small terms come first, because that keeps the rounding error small.
inline double harmonic(i64 n, double alpha = 1) {
    double sum = 0;
    for (i64 k = n; k >= 1; --k)
        sum += alpha == 1 ? 1 / static_cast<double>(k) : std::pow(static_cast<double>(k), -alpha);
    return sum;
}

inline constexpr double EULER = 0.5772156649015329;  // Euler's constant, the letter γ
inline double harmonic_shortcut(double n) { return std::log(n) + EULER; }

// ---------------------------------------------------------------- lists that grow step by step

/// The start value and the next `steps` values of x = f(x).
template <class F>
List iterate(double x, int steps, F f) {
    List out{x};
    for (int i = 0; i < steps; ++i) out.push_back(x = f(x));
    return out;
}

/// P[j] is the sum of the first j values and P[0] = 0, so the values a+1 to b add up to P[b] - P[a].
inline List running_total(const List& x) {
    List p{0};
    for (const double v : x) p.push_back(p.back() + v);
    return p;
}

inline List differences(const List& x) {
    List d;
    for (std::size_t i = 1; i < x.size(); ++i) d.push_back(x[i] - x[i - 1]);
    return d;
}

/// The sum of the last w values, after every step: the new value comes in, the oldest one goes out.
inline List moving_sum(const List& x, std::size_t w) {
    List out;
    double sum = 0;
    for (std::size_t i = 0; i < x.size(); ++i) {
        sum += x[i];
        if (i >= w) sum -= x[i - w];
        out.push_back(sum);
    }
    return out;
}

/// How much a counter grew, although its process may have restarted: after a fall it began again at 0.
inline double increase(const List& counter) {
    double sum = 0;
    for (std::size_t i = 1; i < counter.size(); ++i)
        sum += counter[i] >= counter[i - 1] ? counter[i] - counter[i - 1] : counter[i];
    return sum;
}

// ---------------------------------------------------------------- order

inline List largest_so_far(const List& x) {
    List out;
    for (const double v : x) out.push_back(out.empty() ? v : std::max(out.back(), v));
    return out;
}

/// How often is a value followed by a smaller one? 0 means that the list never goes down.
inline int descents(const List& x) {
    int n = 0;
    for (std::size_t i = 1; i < x.size(); ++i) n += x[i] < x[i - 1];
    return n;
}

/// Something happened at `time` and the server heard of it at `arrival` (both in seconds).
struct Event {
    double time = 0, arrival = 0;
};

/// Clicks on phones, ten per second, in the order in which they arrive. Most are a fraction of a second late;
/// 2% come from phones that were offline for 2 to 15 seconds.
inline std::vector<Event> phone_clicks(int n, Random& rng) {
    std::vector<Event> v;
    for (int i = 0; i < n; ++i) {
        const double time = (i + rng.random()) / 10;
        const double offline = rng.random() < 0.02 ? rng.uniform(2, 15) : 0;
        v.push_back({time, time + 0.05 + rng.expovariate(1 / 0.2) + offline});
    }
    std::sort(v.begin(), v.end(), [](const Event& a, const Event& b) { return a.arrival < b.arrival; });
    return v;
}

}  // namespace sequences_sums
