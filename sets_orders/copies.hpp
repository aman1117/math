#pragma once
/// @file
/// Three copies of one counter that tell each other their numbers over a bad network: messages come
/// late, a quarter of them come twice, some never arrive. Two ways to use what arrives.

#include <algorithm>
#include <array>
#include <vector>

#include "common/random.hpp"

namespace sets_orders {

/// One number per copy: who has counted how many likes.
using Slots = std::array<int, 3>;

inline Slots merge(Slots x, const Slots& y) {
    for (std::size_t s = 0; s < 3; ++s) x[s] = std::max(x[s], y[s]);
    return x;
}
inline int total(const Slots& x) { return x[0] + x[1] + x[2]; }

struct Run {
    std::vector<int> truth;                 // all likes so far, at every moment
    std::array<std::vector<int>, 3> shown;  // the total that each copy shows
    std::vector<Slots> states;              // every list that any copy ever had
};

enum class Rule {
    larger,  // send the whole list; the receiver keeps the larger number in every place
    add      // send only the new likes; the receiver adds them
};

/// 60 moments with likes; after that, only messages travel.
inline Run run_copies(Rule rule, std::int64_t seed, int moments = 100) {
    struct Message {
        int arrives;
        std::size_t to;
        Slots content;
    };
    lab::Random rng(seed);
    std::array<Slots, 3> state{}, told{};
    std::vector<Message> network;
    Run run;
    int likes = 0;
    for (int t = 0; t < moments; ++t) {
        for (std::size_t me = 0; me < 3; ++me) {
            if (t < 60 && rng.random() < 0.4) {
                ++state[me][me];
                ++likes;
            }
            if (rng.random() > 0.25) continue;  // now and then, tell somebody
            const std::size_t to = (me + 1 + static_cast<std::size_t>(rng.below(2))) % 3;
            Slots content = state[me];
            if (rule == Rule::add) {
                content = {};
                content[me] = state[me][me] - told[me][to];
                told[me][to] = state[me][me];
            }
            const int copies = rng.random() < 0.25 ? 2 : rng.random() < 0.15 ? 0 : 1;
            for (int c = 0; c < 2; ++c) {
                const int delay = static_cast<int>(rng.randint(1, 12));
                if (c < copies) network.push_back({t + delay, to, content});
            }
        }
        for (const Message& m : network) {
            if (m.arrives != t) continue;
            Slots& mine = state[m.to];
            if (rule == Rule::larger)
                mine = merge(mine, m.content);
            else
                for (std::size_t s = 0; s < 3; ++s) mine[s] += m.content[s];
        }
        run.truth.push_back(likes);
        for (std::size_t me = 0; me < 3; ++me) {
            run.shown[me].push_back(total(state[me]));
            run.states.push_back(state[me]);
        }
    }
    return run;
}

}  // namespace sets_orders
