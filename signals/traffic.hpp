#pragma once
/// @file
/// Made-up traffic of a web shop, one number per hour, for the lesson on waves: a daily wave, quieter weekends, and
/// noise.

#include <cstddef>
#include <cstdint>

#include "common/random.hpp"
#include "signals/signals.hpp"

namespace signals {

/// Requests per second for every hour of these days. Hour 0 is midnight before a Monday; the day peaks at 16:00.
/// Saturday and Sunday are 250 lower. `noise` is the standard deviation of the random part. (With much noise some
/// numbers would be negative; real traffic can't be, but for this experiment it does no harm.)
inline List noisy_traffic(int days, double noise, std::uint64_t seed) {
    lab::Generator rng(seed);
    const Wave day{1000, 300, 24, 16};
    List load;
    for (int h = 0; h < 24 * days; ++h) load.push_back(day.at(h) - (h / 24 % 7 >= 5 ? 250 : 0) + rng.normal(0, noise));
    return load;
}

}  // namespace signals
