#pragma once
/// @file
/// The formulas of this module, and small simulators that check them. Both are short on purpose: read a
/// formula, then read the loop that imitates it.
///
/// Words used in every program here (README, first lesson):
///   rate     how many requests arrive per unit of time (λ)
///   service  how long one request keeps one server busy, on average (S)
///   busy     rate × service: how many servers are busy on average (the offered load a)
///   load     busy / servers: the busy share of the time (ρ). At 1 or more the queue grows for ever.
///   cv       coefficient of variation, standard deviation / mean: 0 = always the same, 1 = exponential

#include <algorithm>
#include <cmath>
#include <functional>
#include <numeric>
#include <queue>
#include <utility>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"

namespace queueing {

using namespace lab;

// ---------------------------------------------------------------- one server

/// M/M/1: mean time inside (waiting and service) with random arrivals and exponential service times.
inline double mm1_time(double load, double service = 1) { return service / (1 - load); }

/// Mean wait in front of one server: load factor × variability factor × service time. Exact for random
/// arrivals (arrival_cv = 1), where it is called Pollaczek-Khinchine. For other arrivals it is Kingman's
/// approximation: right when the load is close to 1.
inline double kingman_wait(double load, double arrival_cv, double service_cv, double service = 1) {
    return load / (1 - load) * (arrival_cv * arrival_cv + service_cv * service_cv) / 2 * service;
}

/// What is proven for independent gaps of any kind: the mean wait never exceeds this.
inline double kingman_limit(double load, double arrival_cv, double service_cv, double service = 1) {
    return kingman_wait(load, arrival_cv / load, service_cv, service);
}

// ---------------------------------------------------------------- many servers

/// Erlang B: the chance to find all servers busy when nobody may wait. It adds one server at a time, so
/// no factorial can overflow.
inline double erlang_b(int servers, double busy) {
    double b = 1;
    for (int k = 1; k <= servers; ++k) b = busy * b / (k + busy * b);
    return b;
}

/// Erlang C: the chance that a request has to wait when all servers share one line (M/M/c).
inline double erlang_c(int servers, double busy) {
    if (busy >= servers) return 1;
    const double b = erlang_b(servers, busy);
    return b / (1 - busy / servers * (1 - b));
}

inline double pool_wait(int servers, double busy, double service = 1) {
    return erlang_c(servers, busy) * service / (servers - busy);
}

/// The smallest pool in which at most this share of the requests has to wait.
inline int smallest_pool(double busy, double may_wait) {
    int c = static_cast<int>(busy) + 1;
    double b = erlang_b(c, busy);
    while (b / (1 - busy / c * (1 - b)) > may_wait) {
        ++c;
        b = busy * b / (c + busy * b);
    }  // one more server: one more step
    return c;
}

// ---------------------------------------------------------------- traffic

/// A random time with a given mean and cv. One family (the gamma distribution) covers every cv: 0 is a
/// constant, 1 is the exponential distribution, 2 means many short times and a few very long ones.
struct RandomTime {
    double mean = 1, cv = 1;
    double draw(Random& rng) const { return cv == 0 ? mean : rng.gammavariate(1 / (cv * cv), mean * cv * cv); }
};

/// Request i arrives at arrive[i] and needs service[i]. Requests are numbered in order of arrival.
struct Traffic {
    std::vector<double> arrive, service;
    std::size_t size() const { return arrive.size(); }
};

/// n requests with a mean service time of 1, so every result is "in service times".
inline Traffic make_traffic(double load, double arrival_cv, double service_cv, int n, i64 seed, int servers = 1) {
    Random gaps(seed), services(seed + 1000);
    const RandomTime gap{1 / (load * servers), arrival_cv}, service{1, service_cv};
    Traffic t;
    double now = 0;
    for (int i = 0; i < n; ++i) {
        now += gap.draw(gaps);
        t.arrive.push_back(now);
        t.service.push_back(service.draw(services));
    }
    return t;
}

// ---------------------------------------------------------------- simulators

/// The wait of each request when the oldest goes first, to the server that gets free first. For one server
/// this is Lindley's rule: wait = max(0, wait before + service before - gap).
inline std::vector<double> fifo_waits(const Traffic& t, int servers = 1) {
    std::priority_queue<double, std::vector<double>, std::greater<>> free_at;  // the earliest time is on top
    for (int k = 0; k < servers; ++k) free_at.push(0);
    std::vector<double> wait(t.size());
    for (std::size_t i = 0; i < t.size(); ++i) {
        const double start = std::max(t.arrive[i], free_at.top());
        wait[i] = start - t.arrive[i];
        free_at.pop();
        free_at.push(start + t.service[i]);
    }
    return wait;
}

/// One server that never rests while somebody waits. When it gets free it takes the waiting request with
/// the smallest key: the number of the request means oldest first, minus the number newest first, the
/// service time shortest first.
inline std::vector<double> waits_by_key(const Traffic& t, const std::vector<double>& key) {
    std::priority_queue<std::pair<double, std::size_t>, std::vector<std::pair<double, std::size_t>>, std::greater<>>
        line;
    std::vector<double> wait(t.size());
    double now = 0;
    for (std::size_t next = 0; next < t.size() || !line.empty();) {
        if (line.empty()) now = std::max(now, t.arrive[next]);
        for (; next < t.size() && t.arrive[next] <= now; ++next) line.push({key[next], next});
        const std::size_t i = line.top().second;
        line.pop();
        wait[i] = now - t.arrive[i];
        now += t.service[i];
    }
    return wait;
}
inline std::vector<double> newest_first(const Traffic& t) {
    std::vector<double> key(t.size());
    for (std::size_t i = 0; i < key.size(); ++i) key[i] = -static_cast<double>(i);
    return waits_by_key(t, key);
}

inline std::vector<double> departures(const Traffic& t, const std::vector<double>& wait) {
    std::vector<double> leave(t.size());
    for (std::size_t i = 0; i < leave.size(); ++i) leave[i] = t.arrive[i] + wait[i] + t.service[i];
    return leave;
}

// ---------------------------------------------------------------- how many are inside

/// A diary of the number of requests inside. It only sees moments of arrival and departure, not who came or
/// left, so it can check Little's law independently of the waiting times.
struct Diary {
    std::vector<double> time;   ///< time[n]: how long exactly n requests were inside
    std::vector<i64> up, down;  ///< up[n]: steps from n to n + 1; down[n]: steps from n + 1 to n
    double span = 0, area = 0;  ///< length of the diary; number inside, added up over the time

    double average() const { return area / span; }
    double share(std::size_t n) const { return n < time.size() ? time[n] / span : 0; }
};

/// Watches from time 0 until the last departure.
inline Diary watch(std::vector<double> arrive, std::vector<double> leave) {
    std::sort(arrive.begin(), arrive.end());
    std::sort(leave.begin(), leave.end());
    Diary d;
    d.time.assign(2, 0);
    d.up.assign(2, 0);
    d.down.assign(2, 0);
    std::size_t in = 0, out = 0;
    double now = 0;
    while (out < leave.size()) {
        const bool arrival =
            in == out || (in < arrive.size() && arrive[in] < leave[out]);  // nobody can leave an empty room
        const double next = arrival ? arrive[in] : leave[out];
        const std::size_t n = in - out;
        d.time[n] += next - now;
        d.area += static_cast<double>(n) * (next - now);
        now = next;
        if (arrival) {
            ++d.up[n];
            ++in;
        } else {
            ++d.down[n - 1];
            ++out;
        }
        if (in - out >= d.time.size()) {
            d.time.push_back(0);
            d.up.push_back(0);
            d.down.push_back(0);
        }
    }
    d.span = now;
    return d;
}

// ---------------------------------------------------------------- limits and fair shares

/// `rate` tokens per second drip into a bucket that holds `burst`. A request needs one whole token.
class TokenBucket {
  public:
    TokenBucket(double rate, double burst) : rate_(rate), burst_(burst), tokens_(burst) {}
    double tokens(double now) const { return std::min(burst_, tokens_ + (now - last_) * rate_); }
    bool allow(double now) {
        tokens_ = tokens(now);
        last_ = now;
        if (tokens_ < 1) return false;
        tokens_ -= 1;
        return true;
    }

  private:
    double rate_, burst_, tokens_, last_ = 0;
};

/// The same promise with one stored number: the moment when the bucket will be full again.
class Gcra {
  public:
    Gcra(double rate, double burst) : gap_(1 / rate), burst_(burst) {}
    double full_at() const { return full_at_; }
    bool allow(double now) {
        const double next = std::max(full_at_, now) + gap_;
        if (next - now > burst_ * gap_) return false;
        full_at_ = next;
        return true;
    }

  private:
    double gap_, burst_, full_at_ = 0;
};

/// Max-min fair shares: everybody gets the same level (times a weight), except those who want less.
inline std::vector<double> fair_shares(double capacity, const std::vector<double>& demand,
                                       std::vector<double> weight = {}) {
    if (weight.empty()) weight.assign(demand.size(), 1);
    std::vector<double> share(demand.size(), 0);
    std::vector<std::size_t> hungry(demand.size());
    std::iota(hungry.begin(), hungry.end(), std::size_t{0});
    while (!hungry.empty()) {
        double weights = 0;
        for (const std::size_t i : hungry) weights += weight[i];
        const double level = capacity / weights;
        std::vector<std::size_t> rest;
        for (const std::size_t i : hungry) {
            if (demand[i] > level * weight[i])
                rest.push_back(i);
            else {
                share[i] = demand[i];
                capacity -= demand[i];
            }  // satisfied: the others share what is left
        }
        if (rest.size() == hungry.size()) {
            for (const std::size_t i : hungry) share[i] = level * weight[i];
            break;
        }
        hungry = rest;
    }
    return share;
}

}  // namespace queueing
