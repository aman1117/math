#pragma once
/// @file
/// The formulas of reliability/README.md as short functions, and the two small worlds they are
/// compared with: a file on several disks that die and are repaired, and a server whose clients
/// try again.
///
/// Availability is a share of time between 0 and 1. A rate is "how often per unit of time"; any
/// unit works, as long as all rates of one call use the same one.

#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <vector>

#include "common/random.hpp"
#include "common/stats.hpp"

namespace reliability {

using namespace lab;

inline constexpr double HOURS_PER_YEAR = 365 * 24, MINUTES_PER_YEAR = HOURS_PER_YEAR * 60;

// ---------------------------------------------------------------- series, parallel, k of n

/// All parts are needed: the shares of time up multiply.
inline double series(const std::vector<double>& up) {
    double all = 1;
    for (const double a : up) all *= a;
    return all;
}

/// One part is enough: the shares of time down multiply.
inline double parallel(const std::vector<double>& up) {
    double none = 1;
    for (const double a : up) none *= 1 - a;
    return 1 - none;
}

/// At least k of n equal parts are needed: add the cases with exactly k, k + 1, ..., n parts up.
inline double at_least(int k, int n, double up) {
    double s = 0;
    for (int j = k; j <= n; ++j) s += choose(n, j) * std::pow(up, j) * std::pow(1 - up, n - j);
    return s;
}

// ---------------------------------------------------------------- durability

/// One file as n pieces on n disks. Any f pieces may be missing; with f + 1 missing the data is
/// lost. Every disk dies at the rate `fail`; every missing piece is rebuilt at the rate `repair`,
/// all of them at the same time.
struct Group {
    int n, f;
    double fail, repair;
};
/// r full copies: one is enough, so r - 1 may be missing.
inline Group copies(int r, double fail, double repair) { return {r, r - 1, fail, repair}; }

/// Average time to climb from i missing pieces to i + 1 for the first time, for i = 0, 1, ..., f,
/// with all the falls back in between. There is no minus sign in this calculation. That matters:
/// repair is about 100,000 times faster than failure, and a subtraction of almost equal numbers
/// would lose the digits that count (see numerics/README.md).
inline std::vector<double> climbs(const Group& g) {
    std::vector<double> steps;
    double below = 0;
    for (int i = 0; i <= g.f; ++i) {
        below = (1 + i * g.repair * below) / ((g.n - i) * g.fail);
        steps.push_back(below);
    }
    return steps;
}
/// MTTDL, the mean time to data loss: all climbs together.
inline double mean_time_to_loss(const Group& g) { return total(climbs(g)); }

/// How often data is lost, by the straight way up: the first disk dies, then f races in a row are
/// lost. A good approximation if repair is much faster than failure.
inline double loss_rate(const Group& g) {
    double rate = g.n * g.fail;
    for (int i = 1; i <= g.f; ++i) rate *= (g.n - i) * g.fail / (i * g.repair);
    return rate;
}

/// A disk dies, or its piece is back on a new disk.
struct Event {
    double time;
    int disk;
    bool died;
};
/// One life of a group from "all pieces are there" to the loss of the data (the last event).
/// `common` is the rate of events that destroy all pieces at once; such an event has disk -1.
inline std::vector<Event> life(Random& rng, const Group& g, double common = 0) {
    std::vector<bool> missing(static_cast<std::size_t>(g.n), false);
    std::vector<Event> events;
    double now = 0;
    for (int gone = 0;;) {
        const double die = (g.n - gone) * g.fail, back = gone * g.repair, all = die + back + common;
        now += rng.expovariate(all);  // the first of all running clocks rings
        const double which = rng.random() * all;
        if (which >= die + back) {
            events.push_back({now, -1, true});
            return events;
        }
        const bool died = which < die;
        auto skip = rng.below(died ? g.n - gone : gone);  // any of the disks it can be, equally likely
        int disk = 0;
        while (missing[static_cast<std::size_t>(disk)] == died || skip-- > 0) ++disk;
        missing[static_cast<std::size_t>(disk)] = died;
        gone += died ? 1 : -1;
        events.push_back({now, disk, died});
        if (gone > g.f) return events;
    }
}

// ---------------------------------------------------------------- retries

/// A server with one queue, and clients that give up after `patience` seconds and send the same
/// request again. The server does not know that they are gone, so it does the old work too. For
/// `stop_for` seconds the server stands still: that is the trigger.
struct Service {
    double load = 70;       ///< new requests per second
    int attempts = 4;       ///< how often one request is tried, the first time included
    double budget = -1;     ///< retries allowed per new request; negative means no limit
    double capacity = 100;  ///< calls per second the server can do
    double patience = 1, stop_at = 20, stop_for = 10, seconds = 120;
};
/// What happened in one slice of time.
struct Slice {
    double calls = 0;     ///< calls that arrived, per second
    double answered = 0;  ///< requests answered while the client was still waiting, per second
    double queue = 0;     ///< calls that wait at the end of the slice
};
/// The budget is a jar of tokens: a new request puts `budget` tokens in (the jar holds at most 10),
/// a retry takes one out, and with an empty jar there is no retry.
inline std::vector<Slice> simulate(const Service& s, double slice, int seed = 1) {
    struct Call {
        double time;
        int attempt;
        bool operator>(const Call& o) const { return time > o.time; }
    };
    Random rng(seed);
    std::priority_queue<Call, std::vector<Call>, std::greater<>> calls;
    calls.push({rng.expovariate(s.load), 1});
    const auto slices = static_cast<std::size_t>(std::lround(s.seconds / slice));
    std::vector<Slice> out(slices);
    std::vector<double> started;  // when the server begins with each call, in order
    double free_at = 0, tokens = 1;
    while (!calls.empty() && calls.top().time < s.seconds) {
        const Call c = calls.top();
        calls.pop();
        if (c.attempt == 1) {
            calls.push({c.time + rng.expovariate(s.load), 1});
            tokens = std::min(tokens + std::max(s.budget, 0.0), 10.0);
        } else if (s.budget >= 0) {
            if (tokens < 1) continue;  // the retry budget is empty: give up
            tokens -= 1;
        }
        double start = std::max(c.time, free_at);
        if (start >= s.stop_at && start < s.stop_at + s.stop_for) start = s.stop_at + s.stop_for;
        free_at = start + 1 / s.capacity;
        out[std::min(static_cast<std::size_t>(c.time / slice), slices - 1)].calls += 1 / slice;
        started.push_back(start);
        if (free_at <= c.time + s.patience) {
            const auto done = static_cast<std::size_t>(free_at / slice);
            if (done < slices) out[done].answered += 1 / slice;
        } else if (c.attempt < s.attempts) {
            calls.push({c.time + s.patience, c.attempt + 1});
        }
    }
    double arrived = 0;
    for (std::size_t k = 0; k < slices; ++k) {
        arrived += out[k].calls * slice;
        const double now = static_cast<double>(k + 1) * slice;
        const auto begun = std::upper_bound(started.begin(), started.end(), now) - started.begin();
        out[k].queue = std::max(0.0, arrived - static_cast<double>(begun));
    }
    return out;
}

}  // namespace reliability
