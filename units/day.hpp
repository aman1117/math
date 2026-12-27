#pragma once
/// @file
/// A made-up day: loads with a chosen peak-to-average ratio. The walkthrough and the figures use it to
/// show what a fleet that was sized for the average feels like in the evening.

#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace units {

/// The load at `per_hour` moments of every hour: mean 1, largest value `peak` at `busiest` o'clock. The shape is
/// e^(a·cos(angle)): smooth, never negative, and the larger a, the sharper the peak. We search the a that gives `peak`.
inline std::vector<double> day_curve(double peak, int busiest = 20, int per_hour = 1) {
    const int n = 24 * per_hour;
    std::vector<double> load(static_cast<std::size_t>(n));
    double low = 0, high = 60;
    for (int step = 0; step < 60; ++step) {
        const double a = (low + high) / 2;
        for (int i = 0; i < n; ++i)
            load[static_cast<std::size_t>(i)] =
                std::exp(a * (std::cos(2 * 3.14159265358979323846 * (i - busiest * per_hour) / n) - 1));
        const double mean = std::accumulate(load.begin(), load.end(), 0.0) / n;
        for (double& x : load) x /= mean;
        (load[static_cast<std::size_t>(busiest * per_hour)] < peak ? low : high) = a;
    }
    return load;
}

/// How many of these moments have a load above `capacity`? (A rounding error is not an overload.)
inline int moments_above(const std::vector<double>& load, double capacity) {
    return static_cast<int>(
        std::count_if(load.begin(), load.end(), [&](double x) { return x > capacity * (1 + 1e-9); }));
}

}  // namespace units
