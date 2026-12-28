#pragma once
/// @file
/// The formulas of this module, and small simulators that check them. Both are short on purpose: read a
/// formula, then read the loop that imitates it.
///
///   arrivals        things that come at random moments (the Poisson process)
///   sizes           which group does a random member see? (the inspection paradox)
///   caches          a copy that expires, a cache that is full, a job that starts again (cycles)
///   random walks    a number that goes up or down by one, and an alert that watches it
///   Markov chains   a table with the chances to go from state to state, and where it ends up
///   growth          a rumour, pages that split, and calls that create more calls

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <queue>
#include <utility>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"

namespace stochastic {

using namespace lab;

// ---------------------------------------------------------------- arrivals at random moments

/// The chance that nothing comes during `time`, if `rate` things come per unit of time on average.
inline double nothing_comes(double rate, double time) { return std::exp(-rate * time); }

/// The moments of a Poisson process between 0 and `until`: after each arrival a new exponential gap.
inline std::vector<double> arrivals(Random& rng, double rate, double until) {
    std::vector<double> moments;
    for (double now = rng.expovariate(rate); now < until; now += rng.expovariate(rate)) moments.push_back(now);
    return moments;
}

/// Every arrival goes to one of `places` by the throw of a die.
inline std::vector<std::vector<double>> deal_out(Random& rng, const std::vector<double>& moments, int places) {
    std::vector<std::vector<double>> at(static_cast<std::size_t>(places));
    for (const double t : moments) at[static_cast<std::size_t>(rng.below(places))].push_back(t);
    return at;
}

// ---------------------------------------------------------------- sizes

/// The average size of a group, seen from inside: every member reports the size of its own group, so a
/// group of size s makes s reports.
inline double seen_from_inside(const std::vector<double>& sizes) {
    double reports = 0;
    for (const double s : sizes) reports += s * s;
    return reports / total(sizes);
}

// ---------------------------------------------------------------- caches

struct Answers {
    i64 hits = 0, misses = 0;
    double hit_ratio() const { return static_cast<double>(hits) / static_cast<double>(hits + misses); }
};

/// A copy lives for `ttl` after the miss that fetched it, so `rate` × `ttl` hits follow each miss on average.
inline double ttl_hit_ratio(double rate, double ttl) { return rate * ttl / (1 + rate * ttl); }

/// One key in a cache, with the moments at which it is asked for. If `sliding`, every hit starts the ttl again.
inline Answers ttl_cache(const std::vector<double>& moments, double ttl, bool sliding = false) {
    Answers a;
    double fresh_until = -std::numeric_limits<double>::infinity();
    for (const double t : moments) {
        const bool hit = t < fresh_until;
        ++(hit ? a.hits : a.misses);
        if (!hit || sliding) fresh_until = t + ttl;
    }
    return a;
}

/// A cache with room for `room` keys. When it is full, the key that was not used for the longest time goes.
/// Request i asks for keys[i]; the first `warm_up` requests are not counted.
inline Answers lru_cache(const std::vector<int>& keys, std::size_t room, std::size_t warm_up = 0) {
    Answers a;
    std::vector<int> kept;  // the last used key is at the end
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const auto it = std::find(kept.begin(), kept.end(), keys[i]);
        const bool hit = it != kept.end();
        if (i >= warm_up) ++(hit ? a.hits : a.misses);
        if (hit)
            kept.erase(it);
        else if (kept.size() == room)
            kept.erase(kept.begin());
        kept.push_back(keys[i]);
    }
    return a;
}

/// Che's approximation: how many different keys are asked for in the time T, on average? Time is measured in
/// requests: in the time T, T requests come on average, at random moments.
inline double different_keys(const std::vector<double>& popularity, double T) {
    double n = 0;
    for (const double p : popularity) n += 1 - std::exp(-p * T);
    return n;
}
/// A key that nobody asks for stays in a full LRU cache for the time T in which `room` different keys are asked for.
inline double che_time(const std::vector<double>& popularity, double room) {
    double lo = 0, hi = 1;
    while (different_keys(popularity, hi) < room) hi *= 2;
    for (int i = 0; i < 100; ++i) {  // halve the interval that contains T
        const double mid = (lo + hi) / 2;
        (different_keys(popularity, mid) < room ? lo : hi) = mid;
    }
    return hi;
}
inline double che_hit_ratio(const std::vector<double>& popularity, double room) {
    const double T = che_time(popularity, room);
    double h = 0;
    for (const double p : popularity) h += p * (1 - std::exp(-p * T));
    return h;
}

/// Mean time for a piece of work if interruptions come at random moments, `rate` per unit of time, and each
/// one throws the work of this try away and costs a restart.
inline double time_with_restarts(double work, double rate, double restart) {
    return std::expm1(rate * work) * (1 / rate + restart);
}

// ---------------------------------------------------------------- random walks

/// The chance to reach `top` before 0, starting at `from`. Each step goes up with probability `up`, else down.
/// The differences between neighbours grow by the factor down / up. In a fair walk they are all equal.
inline double reaches_top(int from, int top, double up = 0.5) {
    if (up == 0.5) return static_cast<double>(from) / top;
    const double r = (1 - up) / up;
    return (std::pow(r, from) - 1) / (std::pow(r, top) - 1);
}
/// The mean number of steps until a fair walk that starts at `from` stands at 0 or at `top`.
inline double steps_to_leave(int from, int top) { return static_cast<double>(from) * (top - from); }

/// The length of a queue, written down at every arrival and departure. With the load ρ the next event is an
/// arrival with probability ρ / (1 + ρ). An empty queue can only grow, a full one can only shrink.
struct QueueWalk {
    double load = 1;
    int full = 200, length = 0;
    int step(Random& rng) {
        const bool up = length == 0 || (length < full && rng.random() < load / (1 + load));
        return length += up ? 1 : -1;
    }
};

/// An alert goes on when the value reaches `on_at`, and off when it is back at `off_at`.
struct Alert {
    int on_at, off_at;
    bool on = false;
    i64 fired = 0;
    void see(int value) {
        if (on)
            on = value > off_at;
        else if (value >= on_at) {
            on = true;
            ++fired;
        }
    }
};

// ---------------------------------------------------------------- Markov chains

/// table[i][j] is the chance to go from state i to state j in one step. Every row adds up to 1.
using Table = std::vector<std::vector<double>>;

/// Where are they after one more step? share[i] is the part of all systems that are in state i now.
inline std::vector<double> next_shares(const std::vector<double>& share, const Table& table) {
    std::vector<double> next(share.size(), 0);
    for (std::size_t i = 0; i < share.size(); ++i)
        for (std::size_t j = 0; j < share.size(); ++j) next[j] += share[i] * table[i][j];
    return next;
}
inline std::vector<double> after_steps(std::vector<double> share, const Table& table, int steps) {
    for (int k = 0; k < steps; ++k) share = next_shares(share, table);
    return share;
}
/// Go on until nothing changes any more. (A chain that jumps strictly to and fro never settles.)
inline std::vector<double> steady_state(const Table& table) {
    std::vector<double> share(table.size(), 1.0 / static_cast<double>(table.size()));
    for (int k = 0; k < 1000000; ++k) {
        const std::vector<double> next = next_shares(share, table);
        double change = 0;
        for (std::size_t j = 0; j < share.size(); ++j) change = std::max(change, std::abs(next[j] - share[j]));
        share = next;
        if (change < 1e-16) break;
    }
    return share;
}

/// A chain on the numbers 0, 1, 2, ... that only goes up or down by one: up[n] is the rate from n to n + 1,
/// down[n] the rate from n + 1 back to n. Neighbours balance, so each share follows from the one before it.
inline std::vector<double> up_and_down(const std::vector<double>& up, const std::vector<double>& down) {
    std::vector<double> share = {1};
    for (std::size_t n = 0; n < up.size(); ++n) share.push_back(share.back() * up[n] / down[n]);
    const double all = total(share);
    for (double& s : share) s /= all;
    return share;
}

/// Random surfers: with probability `follow` a surfer clicks a random link of the page (links[i] lists where
/// they lead), otherwise he jumps to a random page. A page without links always means a jump.
inline Table surfer(const std::vector<std::vector<int>>& links, double follow = 0.85) {
    const std::size_t n = links.size();
    Table table(n, std::vector<double>(n, 0));
    for (std::size_t i = 0; i < n; ++i) {
        const double click = links[i].empty() ? 0 : follow;
        for (double& p : table[i]) p = (1 - click) / static_cast<double>(n);
        for (const int j : links[i])
            table[i][static_cast<std::size_t>(j)] += click / static_cast<double>(links[i].size());
    }
    return table;
}

/// tau[k]: the mean time from k lost copies to k + 1 for the first time, all repairs in between included.
inline std::vector<double> climb_times(int copies, double fail, double repair) {
    std::vector<double> tau;
    for (int k = 0; k < copies; ++k) tau.push_back((1 + (k > 0 ? k * repair * tau.back() : 0)) / ((copies - k) * fail));
    return tau;
}

/// The mean number of checks until `k` checks in a row have failed, if each fails with probability p by chance.
inline double checks_until_row(int k, double p) {
    double mean = 0;
    for (int j = 1; j <= k; ++j)
        mean = (mean + 1) / p;  // first a row of j - 1, then one more failure or all over again
    return mean;
}

/// A server with random arrivals (M/M/1) that holds exactly `start` requests at time 0. The average number
/// inside at each of the given times (in service times, increasing). It follows the shares of all lengths
/// in tiny steps.
inline std::vector<double> mean_inside(double load, int start, const std::vector<double>& times, double step = 0.02) {
    const auto levels = static_cast<std::size_t>(start) + static_cast<std::size_t>(std::ceil(40 / (1 - load)));
    std::vector<double> share(levels, 0), out;
    share[static_cast<std::size_t>(start)] = 1;
    double now = 0;
    for (const double t : times) {
        for (; now < t - step / 2; now += step) {
            double from_below = 0;  // what climbed up from the level below in this step
            for (std::size_t n = 0; n < levels; ++n) {
                const double up = n + 1 < levels ? share[n] * load * step : 0, down = n > 0 ? share[n] * step : 0;
                share[n] += from_below - up - down;
                if (n > 0) share[n - 1] += down;
                from_below = up;
            }
        }
        double mean = 0;
        for (std::size_t n = 0; n < levels; ++n) mean += static_cast<double>(n) * share[n];
        out.push_back(mean);
    }
    return out;
}
/// How long such a server remembers, in service times: in the long run a deviation from the normal length
/// shrinks by the factor e in every such time.
inline double relaxation_time(double load) { return 1 / std::pow(1 - std::sqrt(load), 2); }

// ---------------------------------------------------------------- growth

/// How many of n know a rumour at time t, if one knows it at time 0 and everybody who knows it tells `rate`
/// others per unit of time. The odds "knows : does not know" grow by the factor e^(rate · t).
inline double logistic(double n, double rate, double t) { return n / (1 + (n - 1) * std::exp(-rate * t)); }

/// In every round each server that knows the rumour calls one other server at random. Returns how many know
/// it after round 0, 1, 2, ... until all do.
inline std::vector<int> rumour(Random& rng, int n) {
    std::vector<char> knows(static_cast<std::size_t>(n), 0);
    std::vector<int> informed = {0}, count = {1};
    knows[0] = 1;
    while (count.back() < n) {
        const std::size_t callers = informed.size();
        for (std::size_t i = 0; i < callers; ++i) {
            auto other = static_cast<int>(rng.below(n - 1));
            if (other >= informed[i]) ++other;  // nobody calls himself
            if (!knows[static_cast<std::size_t>(other)]) {
                knows[static_cast<std::size_t>(other)] = 1;
                informed.push_back(other);
            }
        }
        count.push_back(static_cast<int>(informed.size()));
    }
    return count;
}

/// Pages with room for `room` keys each. A page that is too full is cut into two halves.
class Pages {
  public:
    explicit Pages(int room) : room_(static_cast<std::size_t>(room)) { pages_[0]; }
    void insert(double key) {
        std::vector<double>& page = std::prev(pages_.upper_bound(key))->second;
        page.insert(std::upper_bound(page.begin(), page.end(), key), key);
        ++keys_;
        if (page.size() <= room_) return;
        const auto half = page.begin() + static_cast<std::ptrdiff_t>(page.size() / 2);
        std::vector<double> right(half, page.end());
        page.erase(half, page.end());
        const double first = right.front();
        pages_.emplace(first, std::move(right));
    }
    std::size_t count() const { return pages_.size(); }
    double average_fill() const { return static_cast<double>(keys_) / static_cast<double>(count() * room_); }
    /// How full each page is, from 0 to 1.
    std::vector<double> fills() const {
        std::vector<double> out;
        for (const auto& [first, page] : pages_)
            out.push_back(static_cast<double>(page.size()) / static_cast<double>(room_));
        return out;
    }

  private:
    std::size_t room_;
    i64 keys_ = 0;
    std::map<double, std::vector<double>> pages_;  // by the smallest key that belongs into the page
};

/// A server that can do `capacity` calls per second, and clients that send a call again if there is no answer
/// after `patience` seconds, up to `attempts` times in total.
struct RetryLoop {
    double capacity = 100, patience = 0.2;
    int attempts = 4;
    double budget = -1;  ///< at most this many retries per new call; negative: no limit

    /// If `calls` arrive per second for a while, which share gets its answer too late? The time inside a server
    /// with random arrivals is exponential (queueing/README.md). At full load every answer comes too late.
    double too_late(double calls) const { return calls >= capacity ? 1 : std::exp(-(capacity - calls) * patience); }

    /// How many calls per second are sent then, new ones and retries together?
    double created(double calls, double new_calls) const {
        double sent = 1, again = 1;
        for (int k = 1; k < attempts; ++k) {
            again *= too_late(calls);
            sent += again;
        }
        if (budget >= 0) sent = std::min(sent, 1 + budget);
        return new_calls * sent;
    }

    /// The loads that create exactly themselves: created(x) = x. They come in turn: stable, unstable, stable.
    std::vector<double> balances(double new_calls) const {
        std::vector<double> found;
        const auto surplus = [&](double x) { return created(x, new_calls) - x; };
        const double end = new_calls * attempts + 1, width = 0.01;
        for (double x = 0; x < end; x += width) {
            double lo = x, hi = x + width;
            if ((surplus(lo) > 0) == (surplus(hi) > 0)) continue;
            const bool before = surplus(lo) > 0;
            for (int i = 0; i < 60; ++i) {
                const double mid = (lo + hi) / 2;
                ((surplus(mid) > 0) == before ? lo : hi) = mid;
            }
            found.push_back(hi);
        }
        return found;
    }

    /// The same as a simulation: calls that arrive in each second. At `stop_at` the server stands still for
    /// `stop_for` seconds. It does not know which clients have given up, so it does the old work, too.
    std::vector<double> simulate(Random& rng, double new_calls, int seconds, double stop_at, double stop_for) const {
        using Call = std::pair<double, int>;  // when it is sent, and which attempt it is
        std::priority_queue<Call, std::vector<Call>, std::greater<>> calls;
        for (const double t : arrivals(rng, new_calls, seconds)) calls.push({t, 1});
        std::vector<double> arrived(static_cast<std::size_t>(seconds), 0);
        double free_at = 0, allowed = 0;
        bool stopped = false;
        while (!calls.empty()) {
            const auto [now, attempt] = calls.top();
            calls.pop();
            if (now >= seconds) break;
            if (!stopped && now >= stop_at) {
                stopped = true;
                free_at = std::max(free_at, stop_at) + stop_for;
            }
            if (attempt == 1) {
                allowed += std::max(budget, 0.0);
            } else if (budget >= 0) {
                if (allowed < 1) continue;  // the budget is used up: give up instead of trying again
                allowed -= 1;
            }
            ++arrived[static_cast<std::size_t>(now)];
            free_at = std::max(free_at, now) + rng.expovariate(capacity);
            if (free_at > now + patience && attempt < attempts) calls.push({now + patience, attempt + 1});
        }
        return arrived;
    }
};

}  // namespace stochastic
