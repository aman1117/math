#pragma once
/// @file
/// The rules of this module as small C++ functions. The programs and the figures use them, and
/// decisions_check.cpp compares each one with a list of all cases or with a simulation.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "common/random.hpp"
#include "common/stats.hpp"

namespace decisions {

// ---------------------------------------------------------------- two costs, one threshold

/// Act when the chance that you should lies above this: what acting wrongly costs, divided by both
/// costs. The same rule blocks a payment, reserves a server and starts one more machine.
inline double threshold(double wrong, double missed) { return wrong / (wrong + missed); }

/// From how many units on is the option with the higher fixed cost cheaper?
inline double break_even(double extra_fixed_cost, double saving_per_unit) { return extra_fixed_cost / saving_per_unit; }

// ---------------------------------------------------------------- too much or too little

/// What `have` machines cost on all days together. need[i] is the number that day i needed.
inline double stock_cost(const std::vector<int>& need, int have, double too_few, double too_many) {
    double cost = 0;
    for (const int n : need) cost += n > have ? too_few * (n - have) : too_many * (have - n);
    return cost;
}
/// On how many days is machine number k needed?
inline int days_needed(const std::vector<int>& need, int k) {
    return static_cast<int>(std::count_if(need.begin(), need.end(), [k](int n) { return n >= k; }));
}
/// The newsvendor rule: the smallest number that is enough on a share of at least
/// too_few / (too_few + too_many) of the days.
inline int best_stock(std::vector<int> need, double too_few, double too_many) {
    std::sort(need.begin(), need.end());
    const double ratio = too_few / (too_few + too_many), days = static_cast<double>(need.size());
    for (std::size_t i = 0; i < need.size(); ++i)
        if (static_cast<double>(i + 1) / days >= ratio - 1e-12) return need[i];
    return need.back();
}
/// The chance that at least `rooms` of `bookings` guests come, if each comes with probability `show`.
inline double house_full(int bookings, int rooms, double show) {
    double p = 0;
    for (int k = rooms; k <= bookings; ++k)
        p += lab::choose(bookings, k) * std::pow(show, k) * std::pow(1 - show, bookings - k);
    return p;
}

// ---------------------------------------------------------------- trade-offs

/// An option is a list of costs. a dominates b: nowhere worse, and better somewhere.
inline bool dominates(const std::vector<double>& a, const std::vector<double>& b) {
    bool better = false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i] > b[i]) return false;
        better |= a[i] < b[i];
    }
    return better;
}
/// The positions of all options that nobody dominates.
inline std::vector<std::size_t> pareto_front(const std::vector<std::vector<double>>& options) {
    std::vector<std::size_t> front;
    for (std::size_t i = 0; i < options.size(); ++i)
        if (std::none_of(options.begin(), options.end(),
                         [&](const auto& other) { return dominates(other, options[i]); }))
            front.push_back(i);
    return front;
}

// ---------------------------------------------------------------- explore or exploit

/// What we have seen of one option so far.
struct Arm {
    double shown = 0, good = 0;
    double rate() const { return shown > 0 ? good / shown : 0; }
};
/// The highest rate that is still believable after `t` views of all options together: the observed
/// rate plus a bonus that shrinks with every view of this option.
inline double upper_end(const Arm& a, double t) { return a.rate() + std::sqrt(2 * std::log(t) / a.shown); }

enum class Rule { Halves, Greedy, Epsilon, Ucb, Thompson };

/// Which option gets the next view? Ties are broken at random. `epsilon` is for Rule::Epsilon only.
inline std::size_t next_option(Rule rule, const std::vector<Arm>& arms, double epsilon, lab::Random& rng) {
    double t = 0;
    for (const Arm& a : arms) t += a.shown;
    if (rule == Rule::Halves) return static_cast<std::size_t>(t) % arms.size();
    const auto n = static_cast<std::int64_t>(arms.size());
    if (rule == Rule::Epsilon && rng.random() < epsilon) return static_cast<std::size_t>(rng.below(n));
    std::size_t best = 0;
    double top = -1;
    int ties = 0;
    for (std::size_t k = 0; k < arms.size(); ++k) {
        const Arm& a = arms[k];
        if (a.shown == 0 && rule != Rule::Thompson) return k;  // no rate yet: show everything once first
        const double score = rule == Rule::Thompson ? rng.betavariate(a.good + 1, a.shown - a.good + 1)
                             : rule == Rule::Ucb    ? upper_end(a, t)
                                                    : a.rate();
        if (score > top) {
            top = score;
            best = k;
            ties = 1;
        } else if (score == top && rng.below(++ties) == 0)
            best = k;
    }
    return best;
}

/// One run: every view goes to the option that the rule picks. lost[i] is the regret after
/// checkpoints[i] views: the gap to the best option, added up over all views.
struct Run {
    std::vector<double> lost;
    std::vector<Arm> arms;
};
inline Run show_and_learn(Rule rule, const std::vector<double>& rates, const std::vector<int>& checkpoints,
                          double epsilon, lab::Random& rng) {
    Run run{{}, std::vector<Arm>(rates.size())};
    const double best = *std::max_element(rates.begin(), rates.end());
    double lost = 0;
    int t = 0;
    for (const int until : checkpoints) {
        for (; t < until; ++t) {
            const std::size_t k = next_option(rule, run.arms, epsilon, rng);
            ++run.arms[k].shown;
            run.arms[k].good += rng.random() < rates[k];
            lost += best - rates[k];
        }
        run.lost.push_back(lost);
    }
    return run;
}

// ---------------------------------------------------------------- auctions

/// What an auction for one thing brings you. `value` is what it is worth to you, `other` the highest
/// bid of all others.
inline double second_price_gain(double value, double bid, double other) { return bid > other ? value - other : 0; }
inline double first_price_gain(double value, double bid, double other) { return bid > other ? value - bid : 0; }

/// An ad pays `bid` per click and is clicked with probability `click` when it is seen.
struct Ad {
    std::string name;
    double bid = 0, click = 0;
    double score() const { return bid * click; }
};
/// Second price for several places (GSP): the smallest bid per click that still beats the next ad.
/// `ads` must be sorted by score, highest first.
inline std::vector<double> gsp_prices(const std::vector<Ad>& ads, std::size_t places) {
    std::vector<double> price;
    for (std::size_t i = 0; i < std::min(places, ads.size()); ++i)
        price.push_back((i + 1 < ads.size() ? ads[i + 1].score() : 0) / ads[i].click);
    return price;
}
/// VCG: each winner pays, per click, what the others lose because it is there. share[k] is the part
/// of its clicks that an ad keeps in place k.
inline std::vector<double> vcg_prices(const std::vector<Ad>& ads, const std::vector<double>& share) {
    const auto worth = [&](std::size_t left_out,
                           bool stays) {  // what all other ads get, with or without the ad `left_out`
        double sum = 0;
        std::size_t place = 0;
        for (std::size_t i = 0; i < ads.size() && place < share.size(); ++i) {
            if (i == left_out && !stays) continue;
            if (i != left_out) sum += ads[i].score() * share[place];
            ++place;
        }
        return sum;
    };
    std::vector<double> price;
    for (std::size_t i = 0; i < std::min(share.size(), ads.size()); ++i)
        price.push_back((worth(i, false) - worth(i, true)) / (ads[i].click * share[i]));
    return price;
}

}  // namespace decisions
