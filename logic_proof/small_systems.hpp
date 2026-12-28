#pragma once
/// @file
/// Systems so small that a program can try everything that can happen to them: a read that races with
/// a write, two caches of different size, a lock, threads that count, a rate limiter. The walkthrough,
/// the experiments, the figures and the checks of this module all use these few functions.

#include <algorithm>
#include <array>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "common/fmt.hpp"

namespace logic_proof {

using lab::i64;

// ---------------------------------------------------------------- every order of the steps

/// Every way to mix processes that have these numbers of steps. An order lists whose turn it is:
/// {3, 2} gives the 10 different orders of 0 0 0 1 1.
inline std::vector<std::vector<int>> all_orders(const std::vector<int>& steps) {
    std::vector<int> turn;
    for (std::size_t p = 0; p < steps.size(); ++p)
        turn.insert(turn.end(), static_cast<std::size_t>(steps[p]), static_cast<int>(p));
    std::vector<std::vector<int>> out;
    do out.push_back(turn);
    while (std::next_permutation(turn.begin(), turn.end()));
    return out;
}

// ---------------------------------------------------------------- a read that races with a write

/// What the cache holds when the read and the write have both finished.
enum class Cached { nothing, new_value, old_value };

/// Process 0 reads: look in the (empty) cache, read the database, store the value in the cache.
/// Process 1 writes: change the database, delete the key from the cache (or the other way round).
/// With tickets a miss hands one out, a delete cancels it, and only a valid ticket may store.
inline Cached race(const std::vector<int>& order, bool tickets, bool delete_first = false) {
    bool database_new = false, read_new = false, ticket = false;
    Cached cache = Cached::nothing;
    int reader = 0, writer = 0;  // how many steps each one has done
    for (const int p : order) {
        if (p == 0) {
            if (reader == 0) ticket = true;
            if (reader == 1) read_new = database_new;
            if (reader == 2 && (ticket || !tickets)) cache = read_new ? Cached::new_value : Cached::old_value;
            ++reader;
        } else {
            if ((writer == 0) == delete_first) {
                cache = Cached::nothing;
                ticket = false;
            } else
                database_new = true;
            ++writer;
        }
    }
    return cache;
}

// ---------------------------------------------------------------- a small and a slightly larger cache

enum class Policy { fifo, lru };

/// A cache with at most 8 slots. key[0] is the next one to go: the oldest arrival (FIFO), or the key
/// that has not been used for the longest time (LRU).
struct Cache {
    Policy policy = Policy::fifo;
    int slots = 3;
    std::array<int, 8> key{};
    int used = 0, misses = 0;

    /// Ask for a key; true if it was there.
    bool access(int k) {
        const auto end = key.begin() + used, at = std::find(key.begin(), end, k);
        if (at != end) {
            if (policy == Policy::lru) std::rotate(at, at + 1, end);  // just used: to the back
            return true;
        }
        ++misses;
        if (used < slots) {
            key[static_cast<std::size_t>(used++)] = k;
        } else {
            std::rotate(key.begin(), key.begin() + 1, end);
            key[static_cast<std::size_t>(used - 1)] = k;
        }
        return false;
    }
};
inline int misses(Policy policy, int slots, const std::vector<int>& trace) {
    Cache c{policy, slots};
    for (const int k : trace) c.access(k);
    return c.misses;
}

/// The result of trying every trace of one length on a cache and on one with one slot more.
struct Search {
    i64 traces = 0, worse = 0;                    ///< all traces, and those where the larger cache misses more often
    std::vector<std::vector<int>> examples = {};  ///< the first few of those
};
/// The names of the keys don't matter (1 2 1 behaves like 7 9 7), so a new key gets the next free
/// number and every trace is tried once.
inline Search search_all_traces(Policy policy, int slots, int length) {
    struct Walk {
        Search found;
        std::size_t length;
        std::vector<int> trace = {};
        void go(const Cache& small, const Cache& large, int known) {
            if (trace.size() == length) {
                ++found.traces;
                if (large.misses > small.misses && ++found.worse <= 10) found.examples.push_back(trace);
                return;
            }
            for (int k = 1; k <= known + 1; ++k) {
                Cache s = small, l = large;
                s.access(k);
                l.access(k);
                trace.push_back(k);
                go(s, l, std::max(known, k));
                trace.pop_back();
            }
        }
    };
    Walk w{{}, static_cast<std::size_t>(length)};
    w.go(Cache{policy, slots}, Cache{policy, slots + 1}, 0);
    return w.found;
}

// ---------------------------------------------------------------- a model checker

/// All states that can be reached, in the order in which they were found, and how to get there.
template <class State>
struct Reached {
    std::vector<State> states;
    std::map<State, std::pair<State, std::string>> came_from;

    /// The shortest list of steps from the start to s.
    std::vector<std::string> path(const State& s) const {
        std::vector<std::string> out;
        for (State at = s; came_from.at(at).second != "";) {
            out.push_back(came_from.at(at).second);
            at = came_from.at(at).first;
        }
        std::reverse(out.begin(), out.end());
        return out;
    }
};
/// Visit every state that can be reached from `start`, nearest first. next(s) lists what can happen in
/// state s as (description, new state). A state is never continued twice: its future is the same,
/// whatever happened before.
template <class State, class Next>
Reached<State> explore(const State& start, Next next) {
    Reached<State> r;
    r.states = {start};
    r.came_from[start] = {start, ""};
    for (std::size_t i = 0; i < r.states.size(); ++i) {
        const State s = r.states[i];
        for (const auto& [step, t] : next(s))
            if (r.came_from.emplace(t, std::pair{s, step}).second) r.states.push_back(t);
    }
    return r;
}

// ---------------------------------------------------------------- a lock

/// Three ways to build a lock from one flag `busy`.
enum class Lock {
    look_then_set,  ///< if (!busy) busy = true;    two steps: another thread can run in between
    exchange,       ///< busy.exchange(true)        looks and sets in one step
    lease           ///< exchange, but the lock is taken away after a while, even from a thread that is still inside
};

/// Each thread is outside ('.'), has seen a free lock but not taken it yet ('s'), or is inside ('I').
struct LockState {
    std::string at;
    bool busy = false;

    int inside() const { return static_cast<int>(std::count(at.begin(), at.end(), 'I')); }
    friend bool operator<(const LockState& a, const LockState& b) {
        return std::tie(a.at, a.busy) < std::tie(b.at, b.busy);
    }
};

/// Everything that can happen next. Threads that have to wait change nothing, so they are left out.
inline std::vector<std::pair<std::string, LockState>> lock_steps(Lock lock, const LockState& s) {
    std::vector<std::pair<std::string, LockState>> out;
    for (std::size_t i = 0; i < s.at.size(); ++i) {
        const std::string name(1, static_cast<char>('A' + i));
        const auto then = [&](const std::string& what, char at, bool busy) {
            LockState t = s;
            t.at[i] = at;
            t.busy = busy;
            out.push_back({name + what, t});
        };
        if (s.at[i] == '.' && !s.busy && lock == Lock::look_then_set) then(" looks: free", 's', s.busy);
        if (s.at[i] == '.' && !s.busy && lock != Lock::look_then_set) then(" takes the lock", 'I', true);
        if (s.at[i] == 's') then(" takes the lock", 'I', true);
        if (s.at[i] == 'I') then(" leaves", '.', false);
        if (s.at[i] == 'I' && s.busy && lock == Lock::lease)
            then(" is still inside, but its lease runs out", 'I', false);
    }
    return out;
}

// ---------------------------------------------------------------- threads that count

/// Threads that each run x = x + 1 once, in two steps: read x, then write the value that was read
/// plus 1. A thread has not started (-1), holds the value it has read, or is done (-2).
struct CountState {
    std::vector<int> held;
    int x = 0;

    friend bool operator<(const CountState& a, const CountState& b) {
        return std::tie(a.held, a.x) < std::tie(b.held, b.x);
    }
};
inline std::vector<std::pair<std::string, CountState>> count_steps(const CountState& s) {
    std::vector<std::pair<std::string, CountState>> out;
    for (std::size_t i = 0; i < s.held.size(); ++i) {
        CountState t = s;
        if (s.held[i] == -1)
            t.held[i] = s.x;
        else if (s.held[i] >= 0) {
            t.x = s.held[i] + 1;
            t.held[i] = -2;
        } else
            continue;
        out.push_back({std::string(1, static_cast<char>('A' + i)) + (s.held[i] == -1 ? " reads" : " writes"), t});
    }
    return out;
}

// ---------------------------------------------------------------- a rate limiter, and counting in few counters

/// Holds at most `size` tokens and gains `rate` tokens per second; a request needs one token.
struct TokenBucket {
    double size, rate;
    double tokens = size, last = 0;

    bool allow(double now) {
        tokens = std::min(size, tokens + (now - last) * rate);
        last = now;
        if (tokens < 1 - 1e-9)
            return false;  // the small margin forgives rounding, or 1/3 + 1/3 + 1/3 could be too little
        tokens -= 1;
        return true;
    }
};
/// The most events in any window of length d, both ends included. `t` must be sorted.
inline int most_in_a_window(const std::vector<double>& t, double d) {
    std::size_t most = 0;
    for (std::size_t from = 0, to = 0; from < t.size(); ++from) {
        while (to < t.size() && t[to] <= t[from] + d + 1e-9) ++to;
        most = std::max(most, to - from);
    }
    return static_cast<int>(most);
}

/// Misra-Gries: count a stream with k - 1 counters. A key without a counter takes a free one; if none
/// is free, every counter loses 1. The counts are too low by at most (stream length) / k.
inline std::map<int, int> misra_gries(const std::vector<int>& stream, int k) {
    std::map<int, int> count;
    for (const int x : stream) {
        if (count.contains(x) || static_cast<int>(count.size()) < k - 1) {
            ++count[x];
            continue;
        }
        for (auto it = count.begin(); it != count.end();) it = --it->second == 0 ? count.erase(it) : std::next(it);
    }
    return count;
}
/// Space-Saving: count a stream with k counters. A new key takes over the smallest counter and adds 1.
inline std::map<int, int> space_saving(const std::vector<int>& stream, int k) {
    std::map<int, int> count;
    for (const int x : stream) {
        if (!count.contains(x) && static_cast<int>(count.size()) == k) {
            const auto least = std::min_element(count.begin(), count.end(),
                                                [](const auto& a, const auto& b) { return a.second < b.second; });
            const int n = least->second;
            count.erase(least);
            count[x] = n;
        }
        ++count[x];
    }
    return count;
}

}  // namespace logic_proof
