#pragma once
/// @file
/// Areas under curves: the rules that add up thin strips, and the curves of the README. The walkthrough,
/// the experiments, the figures and the checks all call these functions, so they show the same numbers.

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"

namespace integrals {

using namespace lab;
using Fn = std::function<double(double)>;

// ---------------------------------------------------------------- adding up strips

/// n strips of equal width from a to b. Each strip is as high as the curve at one place inside it:
/// place = 0 is its left edge, 1 its right edge, 0.5 its middle.
inline double add_strips(const Fn& fn, double a, double b, i64 n, double place) {
    const double width = (b - a) / static_cast<double>(n);
    double heights = 0;
    for (i64 i = 0; i < n; ++i) heights += fn(a + (static_cast<double>(i) + place) * width);
    return heights * width;
}
inline double left_edge(const Fn& fn, double a, double b, i64 n) { return add_strips(fn, a, b, n, 0); }
inline double right_edge(const Fn& fn, double a, double b, i64 n) { return add_strips(fn, a, b, n, 1); }
inline double midpoint(const Fn& fn, double a, double b, i64 n) { return add_strips(fn, a, b, n, 0.5); }
/// A straight line across the top of each strip: the average of its two edges.
inline double trapezoid(const Fn& fn, double a, double b, i64 n) {
    return (left_edge(fn, a, b, n) + right_edge(fn, a, b, n)) / 2;
}
/// The error of the trapezoid is twice the error of the midpoint, with the opposite sign. So two parts
/// midpoint and one part trapezoid cancel it.
inline double simpson(const Fn& fn, double a, double b, i64 n) {
    return (2 * midpoint(fn, a, b, n) + trapezoid(fn, a, b, n)) / 3;
}

// ---------------------------------------------------------------- lesson 1: a day of requests

/// Requests per second at an hour of the day: quiet at night, a climb from 8:00 to 12:00, busy until
/// 20:00, then down in a straight line until midnight. After 24 the next day begins.
inline double requests_per_second(double hour) {
    const double t = hour - 24 * std::floor(hour / 24);
    if (t < 8) return 100;
    if (t < 12) return 100 + 25 * (t - 8) * (t - 8);
    if (t < 20) return 500;
    return 500 - 100 * (t - 20);
}
/// The climb alone, with t = hours after 8:00.
inline double morning(double t) { return 100 + 25 * t * t; }

/// "21:00" for 21, "1:25" for 25.42.
inline std::string time_of_day(double hour) {
    const i64 minutes = std::llround(hour * 60);
    return f("{}:{:02d}", minutes / 60 % 24, minutes % 60);
}

struct Moment {
    double hour, queue;
};
/// The queue in front of workers that finish `capacity` requests per second. It is empty at the start. In
/// each small step it changes by (arrivals - capacity) x time, and it stops at 0: nobody can work ahead.
inline std::vector<Moment> queue_over_day(double capacity, double from, double to, int steps_per_hour = 3600) {
    const double step = 1.0 / steps_per_hour;
    std::vector<Moment> out = {{from, 0}};
    const i64 steps = std::llround((to - from) * steps_per_hour);
    for (i64 i = 0; i < steps; ++i) {
        const double middle = from + (static_cast<double>(i) + 0.5) * step;
        out.push_back({from + static_cast<double>(i + 1) * step,
                       std::max(0.0, out.back().queue + (requests_per_second(middle) - capacity) * 3600 * step)});
    }
    return out;
}

// ---------------------------------------------------------------- lesson 2: refresh a cached value early

/// XFetch: a request that finds u seconds left before the value expires refreshes it with the
/// chance e^(-u / (recompute x beta)). So refreshes are started at a rate that climbs towards the end.
struct EarlyRefresh {
    double rate = 500;       ///< requests per second (λ)
    double recompute = 0.2;  ///< seconds that one refresh takes (δ)
    double beta = 1;         ///< larger: start earlier, with fewer others (β)

    double fade() const { return recompute * beta; }  ///< δβ: every so many seconds, the rate changes by a factor of e
    double starts_per_second(double left) const { return rate * std::exp(-left / fade()); }
    /// The area under that rate while the time left goes from `more` down to `less` seconds.
    double starts_between(double more, double less) const {
        return rate * fade() * (std::exp(-less / fade()) - std::exp(-more / fade()));
    }
    /// How many others start while the first refresh is running, on average.
    double others() const { return std::exp(1 / beta) - 1; }
    /// Seconds that are left when the first refresh starts, on average.
    double mean_left() const { return fade() * (std::log(rate * fade()) + std::numbers::egamma); }
    /// Both averages need enough traffic: the refresh must (almost) always be finished before the value expires.
    bool formulas_hold() const { return starts_between(HUGE_VAL, recompute) >= 4; }
};

/// The time that is left when the next refresh starts, if `left` seconds are left now. (Below 0: the value
/// had already expired.) Requests come at random moments, and each of them starts a refresh with the chance
/// e^(-left / fade). Almost all start nothing, so asking every single one takes long. The trick is called
/// thinning: in a short piece of time no chance is larger than the one at its end. Draw only the requests
/// that win a first coin with this highest chance, and let a second coin make up for the difference.
inline double next_start(const EarlyRefresh& x, double left, Random& rng) {
    const double piece = x.fade() / 2;
    while (left > 0) {
        const double highest = std::min(1.0, std::exp(-(left - piece) / x.fade())),
                     wait = rng.expovariate(x.rate * highest);
        left -= std::min(wait, piece);
        if (wait < piece && rng.random() * highest < std::exp(-std::max(left, 0.0) / x.fade())) return left;
    }
    return left - rng.expovariate(x.rate);  // the value has expired: the next request starts a refresh in any case
}

struct Refresh {
    double left = 0;        ///< seconds before the end when the first refresh started
    int others = 0;         ///< how many more requests started one while it was running
    bool too_late = false;  ///< the value expired before anybody started
};
inline Refresh simulate_refresh(const EarlyRefresh& x, Random& rng) {
    Refresh r;
    // Begin to watch so early that a start before this moment has a chance of only e^(-8), 1 in 3,000.
    r.left = next_start(x, x.fade() * (std::max(0.0, std::log(x.rate * x.fade())) + 8), rng);
    r.too_late = r.left <= 0;
    for (double left = next_start(x, r.left, rng); left > r.left - x.recompute; left = next_start(x, left, rng))
        ++r.others;
    return r;
}

// ---------------------------------------------------------------- lesson 4: sums as areas

/// The area under x^(-alpha) from a to b.
inline double power_area(double alpha, double a, double b) {
    return alpha == 1 ? std::log(b / a) : (std::pow(b, 1 - alpha) - std::pow(a, 1 - alpha)) / (1 - alpha);
}
/// 1 + 1/2^alpha + ... + 1/n^alpha: the first terms one by one, the rest as one area that begins and ends
/// half a step outside.
inline double power_sum(double alpha, double n, int one_by_one = 10) {
    double sum = 0;
    for (int r = 1; r <= one_by_one && r <= n; ++r) sum += std::pow(r, -alpha);
    return n <= one_by_one ? sum : sum + power_area(alpha, one_by_one + 0.5, n + 0.5);
}

// ---------------------------------------------------------------- lesson 5: the bell curve

inline double bell(double z) { return std::exp(-z * z / 2) / std::sqrt(2 * std::numbers::pi); }
/// The area under the bell curve to the right of z, from the C++ library.
inline double bell_tail(double z) { return 0.5 * std::erfc(z / std::numbers::sqrt2); }

// ---------------------------------------------------------------- curves with a known area

struct Curve {
    std::string name, formula, story;
    Fn height;
    Fn area_so_far;  ///< a function whose slope is `height`
    double from, to;
};
inline const std::vector<Curve>& curves() {
    static const std::vector<Curve> all = {
        {"morning", "100 + 25·t²", "requests per second, t hours after 8:00", morning,
         [](double t) { return 100 * t + 25 * t * t * t / 3; }, 0, 4},
        {"decay", "e^(−t)", "chance that a copy is still fresh after t days", [](double t) { return std::exp(-t); },
         [](double t) { return -std::exp(-t); }, 0, 1},
        {"refresh", "500·e^(−5u)", "refreshes started per second when u seconds are left",
         [](double u) { return 500 * std::exp(-5 * u); }, [](double u) { return -100 * std::exp(-5 * u); }, 0.8, 1},
        {"hyperbola", "1/x", "popularity of the key with the rank x", [](double x) { return 1 / x; },
         [](double x) { return std::log(x); }, 1, 10},
        {"bell", "e^(−z²/2) / √(2π)", "the normal distribution", bell, [](double z) { return -bell_tail(z); }, 0,
         1},  // not 1 - tail: far out that would lose all digits
        {"root", "√x", "infinitely steep at 0", [](double x) { return std::sqrt(x); },
         [](double x) { return 2 * x * std::sqrt(x) / 3; }, 0, 1},
        {"jump", "0 below 0.3, then 1", "a curve with a step", [](double x) { return x < 0.3 ? 0.0 : 1.0; },
         [](double x) { return std::max(0.0, x - 0.3); }, 0, 1}};
    return all;
}
inline const Curve& curve(const std::string& name) {
    for (const Curve& c : curves())
        if (c.name == name) return c;
    throw std::invalid_argument("no curve named " + name);
}

}  // namespace integrals
