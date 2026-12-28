#pragma once
/// @file
/// Simulating things that happen in time: a clock that jumps from event to event, and two small worlds
/// that run on it.
///
///   EventQueue    the clock and the list of things that will happen
///   one_server    requests queue up at one server
///   crowd         many clients lost their connection at the same moment and all want to come back
///
/// randomness_check.cpp compares the first world with the formula of the queueing module and the second one
/// with a calculation by hand.

#include <algorithm>
#include <cmath>
#include <deque>
#include <functional>
#include <queue>
#include <string>
#include <tuple>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"

namespace randomness {

using namespace lab;

/// "What happens next?" is all it can answer: the earliest event always comes out first.
class EventQueue {
  public:
    double now = 0;
    i64 handled = 0;

    void at(double time, std::function<void()> action) { waiting_.push({time, added_++, std::move(action)}); }
    void after(double delay, std::function<void()> action) { at(now + delay, std::move(action)); }

    /// Jump to the next event and let it happen. An event may add new ones, but never in the past.
    bool step() {
        if (waiting_.empty()) return false;
        const Event e = waiting_.top();
        waiting_.pop();
        now = e.time;
        ++handled;
        e.action();
        return true;
    }
    void run() {
        while (step()) {
        }
    }

  private:
    struct Event {
        double time;
        i64 number;  // two events at the same time: the one that was added first goes first, on every computer
        std::function<void()> action;
        bool operator>(const Event& e) const { return std::tie(time, number) > std::tie(e.time, e.number); }
    };
    std::priority_queue<Event, std::vector<Event>, std::greater<>> waiting_;
    i64 added_ = 0;
};

// ---------------------------------------------------------------- one server

struct Request {
    double arrive = 0, service = 0;
};
/// What one event did, for tables and pictures.
struct Moment {
    double time = 0;
    bool arrival = false;
    int request = 0;           ///< numbered from 1
    std::vector<int> waiting;  ///< in the queue after the event
    int inside = 0;            ///< waiting or being served after the event
};
struct ServerRun {
    std::vector<double> wait;  ///< of each request, before its service starts
    double area = 0;           ///< requests inside, added up over time
    double end = 0;            ///< time of the last event
    i64 events = 0;
    std::vector<Moment> log;
};
/// First come, first served. With keep_log every event is written down.
inline ServerRun one_server(const std::vector<Request>& requests, bool keep_log = false) {
    ServerRun run;
    run.wait.resize(requests.size());
    EventQueue world;
    std::deque<int> queue;
    bool busy = false;
    int inside = 0;
    double last = 0;

    const auto note = [&](bool arrival, int i) {
        if (!keep_log) return;
        run.log.push_back({world.now, arrival, i + 1, {}, inside});
        for (const int q : queue) run.log.back().waiting.push_back(q + 1);
    };
    const auto time_passed = [&] {
        run.area += inside * (world.now - last);
        last = world.now;
    };
    std::function<void(int)> start = [&](int i) {
        busy = true;
        run.wait[static_cast<std::size_t>(i)] = world.now - requests[static_cast<std::size_t>(i)].arrive;
        world.after(requests[static_cast<std::size_t>(i)].service, [&, i] {  // the end of the service is a new event
            time_passed();
            --inside;
            busy = false;
            if (!queue.empty()) {
                const int next = queue.front();
                queue.pop_front();
                start(next);
            }
            note(false, i);
        });
    };
    std::function<void(int)> arrive = [&](int i) {
        time_passed();
        ++inside;
        if (busy)
            queue.push_back(i);
        else
            start(i);
        const auto next = static_cast<std::size_t>(i) + 1;
        if (next < requests.size()) world.at(requests[next].arrive, [&, i] { arrive(i + 1); });
        note(true, i);
    };
    if (!requests.empty()) world.at(requests[0].arrive, [&] { arrive(0); });
    world.run();
    run.end = world.now;
    run.events = world.handled;
    return run;
}

/// Random traffic: exponential gaps with the mean 1 / load, exponential service times with the mean 1.
inline std::vector<Request> random_traffic(int requests, double load, Random& rng) {
    std::vector<Request> out;
    double now = 0;
    for (int i = 0; i < requests; ++i) {
        now += rng.expovariate(load);
        out.push_back({now, rng.expovariate(1)});
    }
    return out;
}

// ---------------------------------------------------------------- a crowd that wants to come back

/// How long to wait after a failed try. D is the wait without randomness.
enum class Rule {
    Fixed,     ///< always the base
    Doubling,  ///< D = base, 2 base, 4 base, ... up to the cap
    Percent,   ///< D, but 10% shorter or longer at random
    Equal,     ///< half of D, plus a random part of the other half
    Full       ///< a random time between 0 and D
};
inline const std::vector<std::pair<Rule, std::string>> RULES = {{Rule::Fixed, "fixed"},
                                                                {Rule::Doubling, "doubling"},
                                                                {Rule::Percent, "doubling, ±10%"},
                                                                {Rule::Equal, "equal jitter"},
                                                                {Rule::Full, "full jitter"}};

struct Crowd {
    int clients = 1000;
    int per_tick = 10;  ///< how many the server lets in per tick; it refuses the others at once
    double tick = 0.1;  ///< seconds
    double base = 1;    ///< seconds
    double cap = 60;    ///< the longest wait
};
inline double wait_after(int failures, Rule rule, const Crowd& c, Random& rng) {
    const double D =
        rule == Rule::Fixed ? c.base : std::min(c.cap, c.base * std::ldexp(1.0, std::min(failures - 1, 60)));
    switch (rule) {
        case Rule::Percent:
            return D * rng.uniform(0.9, 1.1);
        case Rule::Equal:
            return D / 2 + rng.uniform(0, D / 2);
        case Rule::Full:
            return rng.uniform(0, D);
        default:
            return D;
    }
}

/// One try: which client, when, and how long it will wait if it was refused (0: it got in).
struct Try {
    double time = 0;
    int client = 0;  ///< numbered from 1
    double wait = 0;
};
struct CrowdRun {
    i64 tries = 0;
    std::vector<int> per_tick;  ///< tries in each of the first WATCHED ticks
    std::vector<double> in_at;  ///< when each client got in, in order
    std::vector<Try> log;
    /// The time at which this share of the clients is back.
    double when(double share) const {
        return in_at[static_cast<std::size_t>(std::ceil(share * static_cast<double>(in_at.size()))) - 1];
    }
};
inline constexpr double WATCHED = 1000;  ///< long waits make very many ticks, and almost all of them are empty

/// All clients try at time 0. Whoever is refused waits and tries again.
inline CrowdRun crowd(const Crowd& c, Rule rule, Random& rng, bool keep_log = false) {
    CrowdRun run;
    EventQueue world;
    double tick = 0;  // the tick of the last try, and how many clients got in during it
    int let_in = 0;
    std::function<void(int, int)> knock = [&](int client, int failures) {
        const double now = std::floor(world.now / c.tick + 1e-9);  // 0.3 / 0.1 is a little less than 3
        if (now != tick) {
            tick = now;
            let_in = 0;
        }
        ++run.tries;
        if (tick < WATCHED) {
            const auto i = static_cast<std::size_t>(tick);
            if (i >= run.per_tick.size()) run.per_tick.resize(i + 1);
            ++run.per_tick[i];
        }
        double wait = 0;
        if (let_in < c.per_tick) {
            ++let_in;
            run.in_at.push_back(world.now);
        } else {
            wait = wait_after(failures + 1, rule, c, rng);
            world.after(wait, [&, client, failures] { knock(client, failures + 1); });
        }
        if (keep_log) run.log.push_back({world.now, client, wait});
    };
    for (int i = 1; i <= c.clients; ++i) world.at(0, [&, i] { knock(i, 0); });
    world.run();
    return run;
}

}  // namespace randomness
