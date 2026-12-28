#pragma once
/// @file
/// Worlds in which we know the truth. The only way to test a test is to play a world in which nothing
/// happened and count the false alarms, and then a world with a real effect and count what is found.

#include "inference/decide.hpp"

namespace inference {

// ---------------------------------------------------------------- two models, the same questions

/// Shares of all questions: the two models disagree on only_a + only_b of them.
struct Pair {
    double both = 0.65, only_a = 0.05, only_b = 0.10;
    double right_a() const { return both + only_a; }
    double right_b() const { return both + only_b; }
    double disagree() const { return only_a + only_b; }
    double gain() const { return only_b - only_a; }
};
struct PairCounts {
    int both = 0, only_a = 0, only_b = 0, neither = 0;
    int questions() const { return both + only_a + only_b + neither; }
    /// The p-value if you treat the two scores as two independent groups. Too careful here.
    double p_as_groups() const {
        const double n = questions();
        const Comparison c = compare_shares(both + only_a, n, both + only_b, n);
        return c.se > 0 ? c.p() : 1;
    }
    double p_as_pairs() const { return mcnemar(only_a, only_b); }
};
/// Both models answer n random questions.
inline PairCounts ask(const Pair& truth, int n, lab::Generator& rng) {
    PairCounts out;
    for (int i = 0; i < n; ++i) {
        const double u = rng.random();
        ++(u < truth.both                       ? out.both
           : u < truth.right_a()                ? out.only_a
           : u < truth.right_a() + truth.only_b ? out.only_b
                                                : out.neither);
    }
    return out;
}
struct Found {
    double as_groups = 0, as_pairs = 0;
};
/// How often each of the two tests gives p < 5%.
inline Found how_often_found(const Pair& truth, int n, int tests, lab::Generator& rng) {
    int groups = 0, pairs = 0;
    for (int t = 0; t < tests; ++t) {
        const PairCounts c = ask(truth, n, rng);
        groups += c.p_as_groups() < 0.05;
        pairs += c.p_as_pairs() < 0.05;
    }
    return {static_cast<double>(groups) / tests, static_cast<double>(pairs) / tests};
}

// ---------------------------------------------------------------- one scorecard with many metrics

/// The z-scores of `metrics` independent tests. The first `moved` metrics have a real effect of `shift`
/// standard errors; the others did not change.
struct Scorecard {
    int metrics = 20, moved = 4;
    double shift = 3;
    Values draw(lab::Generator& rng) const {
        Values p;
        for (int i = 0; i < metrics; ++i) p.push_back(two_sided(rng.standard_normal() + (i < moved ? shift : 0)));
        return p;
    }
};
struct Quality {
    double any_false = 0;    ///< share of the scorecards with at least one false win
    double false_share = 0;  ///< average share of the wins that are false (0 if there is no win)
    double found = 0;        ///< share of the real effects that are found
};
inline Quality judge(const Scorecard& world, Rule rule, int cards, lab::Generator& rng, double alpha = 0.05) {
    Quality q;
    for (int c = 0; c < cards; ++c) {
        const std::vector<bool> win = accepted(world.draw(rng), rule, alpha);
        const auto real = static_cast<double>(std::count(win.begin(), win.begin() + world.moved, true));
        const auto wrong = static_cast<double>(std::count(win.begin() + world.moved, win.end(), true));
        q.any_false += wrong > 0;
        q.false_share += wrong > 0 ? wrong / (wrong + real) : 0;
        q.found += world.moved ? real / world.moved : 0;
    }
    q.any_false /= cards;
    q.false_share /= cards;
    q.found /= cards;
    return q;
}

// ---------------------------------------------------------------- one test, watched every day

/// The z-score after each of `looks` equal portions of data. `effect` is the true effect in standard
/// errors at the last look.
inline Values watch(int looks, double effect, lab::Generator& rng) {
    const double step = effect / std::sqrt(static_cast<double>(looks));
    Values z;
    double sum = 0;
    for (int k = 1; k <= looks; ++k)
        z.push_back((sum += rng.standard_normal() + step) / std::sqrt(static_cast<double>(k)));
    return z;
}
/// The first look at which |z| passes its limit, counted from 1; 0 if it never does. The test ends with
/// the last limit, also if z goes on.
inline int first_stop(const Values& z, const Values& limits) {
    for (std::size_t k = 0; k < std::min(z.size(), limits.size()); ++k)
        if (std::abs(z[k]) > limits[k]) return static_cast<int>(k) + 1;
    return 0;
}

// ---------------------------------------------------------------- a town full of restaurants

/// Every restaurant has a true quality around 3.8 stars (standard deviation 0.2) and between 2 and 500
/// reviews. One review is 1 to 5 stars and is right on average; it scatters by 0.92 stars.
struct Restaurants {
    Values quality, reviews, raw;

    Restaurants(int count, lab::Generator& rng) {
        for (int i = 0; i < count; ++i) {
            const double q = std::clamp(rng.normal(3.8, 0.2), 1.0, 5.0),
                         n = std::floor(std::exp(rng.uniform(std::log(2.0), std::log(501.0))));
            quality.push_back(q);
            reviews.push_back(n);
            raw.push_back(1 + static_cast<double>(rng.binomial(static_cast<std::int64_t>(4 * n), (q - 1) / 4)) /
                                  n);  // stars above 1: each of 4 comes with the same probability
        }
    }
    double score(std::size_t i, bool pulled) const { return pulled ? shrunk(raw[i], reviews[i], 3.8, 20) : raw[i]; }
    /// The restaurants from the best to the worst average; pulled = with 20 imaginary reviews of 3.8 stars.
    std::vector<std::size_t> ranking(bool pulled) const {
        std::vector<std::size_t> order(raw.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::stable_sort(order.begin(), order.end(),
                         [&](std::size_t a, std::size_t b) { return score(a, pulled) > score(b, pulled); });
        return order;
    }
    /// Typical distance between the score and the true quality.
    double typical_error(bool pulled) const {
        double squares = 0;
        for (std::size_t i = 0; i < raw.size(); ++i) squares += std::pow(score(i, pulled) - quality[i], 2);
        return std::sqrt(squares / static_cast<double>(raw.size()));
    }
};

}  // namespace inference
