#pragma once
/// @file
/// The samplers of this module, each in a few lines: a generator that you can run by hand, the ruler,
/// rejection, shuffles, the reservoir, the race, temperature, top-k, top-p, and the accept-or-replace step of
/// speculative decoding.
///
/// A sampler asks for its luck with rng.below(n), "give me one of 0, 1, ..., n - 1". Give it a real
/// generator (Random) and it draws. Give it EveryPath and it runs once for every possible answer, so the
/// exact chance of every result comes out. That is how this module proves that a sampler is fair:
///
///     const Chances c = every_path([](auto& rng) { return shuffled("ABC", rng); });
///     c.of.at("BCA")      // 0.1666...: one of 6 orders
///
/// The programs, the pictures and randomness_check.cpp all use these functions.

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <numbers>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"

namespace randomness {

using namespace lab;

using Weights = std::vector<double>;

// ---------------------------------------------------------------- a generator that you can run by hand

/// next = (5 * last + 3) mod 16. It visits all 16 numbers before it starts again. Good for learning, far
/// too small for anything else.
class TinyRng {
  public:
    static constexpr i64 SIZE = 16;
    explicit TinyRng(i64 seed) : x_(floormod(seed, SIZE)) {}
    i64 next() { return x_ = (5 * x_ + 3) % SIZE; }
    /// A number from 0 up to, but not including, 1.
    double random() { return static_cast<double>(next()) / SIZE; }

  private:
    i64 x_;
};

// ---------------------------------------------------------------- uniform numbers become anything

/// The ruler: lay the weights end to end and see in which piece u falls (0 <= u < 1). The weights don't
/// have to add up to 1. A piece of width 0 is never hit.
inline std::size_t on_the_ruler(const Weights& weight, double u) {
    const double at = u * total(weight);
    double end = 0;
    std::size_t last = 0;
    for (std::size_t i = 0; i < weight.size(); ++i) {
        if (weight[i] <= 0) continue;
        end += weight[i];
        last = i;
        if (at < end) return i;
    }
    return last;  // only when rounding leaves the last end a little too small
}

/// A waiting time with this mean: the t for which e^(-t / mean) = u. Here u must not be 0.
inline double waiting_time(double u, double mean) { return -mean * std::log(u); }

/// Rejection: a fair number 0 .. n - 1 from numbers 0 .. size - 1. Too large? Throw it away, draw again.
template <class Rng>
i64 redraw_until_small(i64 n, i64 size, Rng& rng) {
    i64 x;
    do x = rng.below(size);
    while (x >= n);
    return x;
}

/// How often each result can be kept so that draws with chances q come out with chances p: p / (M q).
struct KeepRule {
    double M = 0;  ///< the largest p / q: the number of tries per result, on average
    Weights keep;  ///< the chance to keep each result
};
inline KeepRule keep_rule(const Weights& p, const Weights& q) {
    KeepRule r;
    for (std::size_t i = 0; i < p.size(); ++i) r.M = std::max(r.M, p[i] / q[i]);
    for (std::size_t i = 0; i < p.size(); ++i) r.keep.push_back(p[i] / (r.M * q[i]));
    return r;
}

/// Two uniform numbers become two independent bell-curve numbers (the Box-Muller method). u1 must not be 0.
inline std::pair<double, double> two_normals(double u1, double u2) {
    const double radius = std::sqrt(-2 * std::log(u1)), angle = 2 * std::numbers::pi * u2;
    return {radius * std::cos(angle), radius * std::sin(angle)};
}

// ---------------------------------------------------------------- shuffles and samples

/// Fisher-Yates: fill the places from the last to the first, each with one of the items that are left.
template <class Rng>
std::string shuffled(std::string items, Rng& rng) {
    for (std::size_t i = items.size(); i-- > 1;)
        std::swap(items[i], items[static_cast<std::size_t>(rng.below(static_cast<i64>(i) + 1))]);
    return items;
}
/// Looks just as good and is not fair: swap every item with any place of the whole list.
template <class Rng>
std::string swapped_with_anyone(std::string items, Rng& rng) {
    const i64 n = static_cast<i64>(items.size());
    for (char& item : items) std::swap(item, items[static_cast<std::size_t>(rng.below(n))]);
    return items;
}

/// Reservoir (algorithm R): keep k items of a stream whose length nobody knows. The items are numbered
/// 1, 2, 3, ... Item i takes a random one of i seats, but only the first k seats exist.
template <class Rng>
std::vector<int> reservoir(int items, int k, Rng& rng) {
    std::vector<int> seats;
    for (int i = 1; i <= items; ++i) {
        if (i <= k)
            seats.push_back(i);
        else if (const i64 seat = rng.below(i); seat < k)
            seats[static_cast<std::size_t>(seat)] = i;
    }
    return seats;
}
/// Looks plausible and is not fair: every new item gets in with probability 1/2.
template <class Rng>
std::vector<int> coin_reservoir(int items, int k, Rng& rng) {
    std::vector<int> seats;
    for (int i = 1; i <= items; ++i) {
        if (i <= k)
            seats.push_back(i);
        else if (rng.below(2) == 0)
            seats[static_cast<std::size_t>(rng.below(k))] = i;
    }
    return seats;
}

/// The race: item i has an alarm clock that rings after -ln(u_i) / w_i. The first to ring wins.
inline Weights ring_times(const Weights& weight, const Weights& u) {
    Weights t;
    for (std::size_t i = 0; i < weight.size(); ++i) t.push_back(-std::log(u[i]) / weight[i]);
    return t;
}
inline std::size_t first_to_ring(const Weights& weight, const Weights& u) {
    const Weights t = ring_times(weight, u);
    return static_cast<std::size_t>(std::min_element(t.begin(), t.end()) - t.begin());
}
/// The same race on scores: add the noise -ln(-ln(u_i)) to each score and take the largest.
inline Weights noisy_scores(Weights score, const Weights& u) {
    for (std::size_t i = 0; i < score.size(); ++i) score[i] += -std::log(-std::log(u[i]));
    return score;
}
inline std::size_t gumbel_max(const Weights& score, const Weights& u) {
    const Weights s = noisy_scores(score, u);
    return static_cast<std::size_t>(std::max_element(s.begin(), s.end()) - s.begin());
}

// ---------------------------------------------------------------- the next word of a language model

/// Divide by the sum, so that the numbers add up to 1.
inline Weights shares(Weights w) {
    const double sum = total(w);
    for (double& x : w) x /= sum;
    return w;
}
/// Temperature T: the same as dividing the scores by T before the softmax.
inline Weights with_temperature(Weights p, double T) {
    for (double& x : p) x = std::pow(x, 1 / T);
    return shares(p);
}
/// Positions, most likely first.
inline std::vector<std::size_t> ranked(const Weights& p) {
    std::vector<std::size_t> order(p.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return p[a] > p[b]; });
    return order;
}
inline Weights keep_first(const Weights& p, std::size_t how_many) {
    const auto order = ranked(p);
    Weights kept(p.size(), 0.0);
    for (std::size_t i = 0; i < std::min(how_many, p.size()); ++i) kept[order[i]] = p[order[i]];
    return shares(kept);
}
/// Keep the k most likely words.
inline Weights top_k(const Weights& p, std::size_t k) { return keep_first(p, k); }
/// How many words top-p keeps: the fewest of the most likely words that together reach the share.
inline std::size_t top_p_count(const Weights& p, double share) {
    double sum = 0;
    std::size_t n = 0;
    for (const std::size_t i : ranked(p)) {
        sum += p[i];
        ++n;
        if (sum >= share) break;
    }
    return n;
}
inline Weights top_p(const Weights& p, double share) { return keep_first(p, top_p_count(p, share)); }

/// Speculative decoding for one word: a draft with chances q proposes, the target p has the last word.
struct Speculation {
    Weights accept;       ///< chance to accept each proposal: min(1, p / q)
    double accepted = 0;  ///< chance that a proposal is accepted: the overlap of p and q
    Weights rest;         ///< after a rejection, draw from this: what p has more than q
};
inline Speculation speculation(const Weights& p, const Weights& q) {
    Speculation s;
    for (std::size_t i = 0; i < p.size(); ++i) {
        s.accept.push_back(q[i] > 0 ? std::min(1.0, p[i] / q[i]) : 1.0);
        s.accepted += std::min(p[i], q[i]);
        s.rest.push_back(std::max(0.0, p[i] - q[i]));
    }
    if (total(s.rest) > 0) s.rest = shares(s.rest);
    return s;
}

// ---------------------------------------------------------------- the exact chance of every result

/// Answers the questions of a sampler with 0, 0, 0, ... on the first path, then counts up like the
/// kilometre counter of a car until every combination of answers has been tried.
class EveryPath {
  public:
    i64 below(i64 n) {
        if (at_ == answers_.size()) answers_.push_back({0, n});
        chance_ /= static_cast<double>(n);
        return answers_[at_++].given;
    }
    double chance() const { return chance_; }  ///< of the path walked so far
    bool next_path() {
        while (!answers_.empty() && answers_.back().given + 1 == answers_.back().of) answers_.pop_back();
        if (answers_.empty()) return false;
        ++answers_.back().given;
        at_ = 0;
        chance_ = 1;
        return true;
    }

  private:
    struct Answer {
        i64 given, of;
    };
    std::vector<Answer> answers_;
    std::size_t at_ = 0;
    double chance_ = 1;
};

struct Chances {
    std::map<std::string, double> of;  ///< the chance of each result
    std::map<std::string, i64> ways;   ///< how many paths lead to it
    i64 paths = 0;
};
inline std::string as_text(const std::string& s) { return s; }
inline std::string as_text(i64 x) { return std::to_string(x); }
/// A sample has no order: seats 3, 1 and seats 1, 3 are the same result "1 3".
inline std::string as_text(std::vector<int> v) {
    std::sort(v.begin(), v.end());
    std::string s;
    for (const int x : v) s += (s.empty() ? "" : " ") + std::to_string(x);
    return s;
}
template <class Sampler>
Chances every_path(Sampler draw) {
    Chances c;
    EveryPath rng;
    do {
        const std::string result = as_text(draw(rng));
        c.of[result] += rng.chance();
        ++c.ways[result];
        ++c.paths;
    } while (rng.next_path());
    return c;
}

/// The largest chance divided by the smallest: 1 means fair.
inline double unfairness(const Chances& c) {
    double lo = 1, hi = 0;
    for (const auto& [result, p] : c.of) {
        lo = std::min(lo, p);
        hi = std::max(hi, p);
    }
    return hi / lo;
}

}  // namespace randomness
