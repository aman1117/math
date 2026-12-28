#pragma once
/// @file
/// The formulas of this module as small functions, so that all its programs compute the same thing.
///
/// A distribution is a list of probabilities that add up to 1. Results are in BITS. Multiply by
/// ln 2 = 0.693 to get nats, the unit of every loss in the ml repo.

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>
#include <queue>
#include <string>
#include <vector>

#include "common/fmt.hpp"

namespace information {

using namespace lab;
using Dist = std::vector<double>;

inline constexpr double LN2 = std::numbers::ln2;

/// Surprise in bits: how many times must you halve 1 to get p?
inline double surprise(double p) { return -std::log2(p); }

/// Average surprise when the world follows p and you believe q. An outcome that never happens
/// costs nothing. One that happens although q calls it impossible costs infinitely much.
inline double cross_entropy(const Dist& p, const Dist& q) {
    double h = 0;
    for (std::size_t i = 0; i < p.size(); ++i)
        if (p[i] > 0) h += p[i] * surprise(q[i]);
    return h;
}
/// Entropy: the average surprise when you believe the truth.
inline double entropy(const Dist& p) { return cross_entropy(p, p); }
/// Entropy of a yes/no answer that is "yes" with probability q.
inline double entropy(double q) { return entropy(Dist{q, 1 - q}); }

/// Kullback-Leibler divergence: what the belief q costs on top of the entropy.
inline double kl(const Dist& p, const Dist& q) {
    double d = 0;
    for (std::size_t i = 0; i < p.size(); ++i)
        if (p[i] > 0) d += p[i] * std::log2(p[i] / q[i]);
    return d;
}
/// Population stability index, in nats as everywhere: the divergences in both directions together.
inline double psi(const Dist& a, const Dist& e) {
    double d = 0;
    for (std::size_t i = 0; i < a.size(); ++i) d += (a[i] - e[i]) * std::log(a[i] / e[i]);
    return d;
}
/// Total variation: how much probability lies in the wrong place, from 0 to 1.
inline double total_variation(const Dist& p, const Dist& q) {
    double d = 0;
    for (std::size_t i = 0; i < p.size(); ++i) d += std::abs(p[i] - q[i]) / 2;
    return d;
}

/// Counts to shares: 4, 2, 1, 1 becomes 0.5, 0.25, 0.125, 0.125.
inline Dist shares(std::vector<double> count) {
    const double total = std::accumulate(count.begin(), count.end(), 0.0);
    for (double& c : count) c /= total;
    return count;
}

// ---------------------------------------------------------------- codes

/// Lengths of the best code words (Huffman, 1952): glue the two rarest things together, again and
/// again, until one group is left. Each time, the words of everything inside get one bit longer.
inline std::vector<int> huffman_lengths(const std::vector<double>& weight) {
    struct Group {
        double weight;
        std::size_t born;  // breaks ties, so the result is the same on every machine
        std::vector<std::size_t> members;
    };
    const auto later = [](const Group& a, const Group& b) {
        return a.weight != b.weight ? a.weight > b.weight : a.born > b.born;
    };
    std::priority_queue<Group, std::vector<Group>, decltype(later)> queue(later);
    std::size_t born = 0;
    for (const double w : weight) {
        queue.push({w, born, {born}});
        ++born;
    }
    std::vector<int> length(weight.size(), weight.size() == 1 ? 1 : 0);
    while (queue.size() > 1) {
        Group a = queue.top();
        queue.pop();
        const Group b = queue.top();
        queue.pop();
        a.members.insert(a.members.end(), b.members.begin(), b.members.end());
        for (const std::size_t i : a.members) ++length[i];
        queue.push({a.weight + b.weight, born++, std::move(a.members)});
    }
    return length;
}

/// Code words with these lengths, short ones first, each one the next free number: 0, 10, 110, 111.
inline std::vector<std::string> code_words(const std::vector<int>& length) {
    std::vector<std::size_t> order(length.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return length[a] < length[b]; });
    std::vector<std::string> word(length.size());
    u64 next = 0;
    int bits = 0;
    for (const std::size_t i : order) {
        next <<= length[i] - bits;
        bits = length[i];
        for (int b = bits - 1; b >= 0; --b) word[i] += (next >> b & 1) ? '1' : '0';
        ++next;
    }
    return word;
}

/// Average number of bits per thing: each length times its share, added up.
inline double average_length(const Dist& p, const std::vector<int>& length) {
    double total = 0;
    for (std::size_t i = 0; i < p.size(); ++i) total += p[i] * length[i];
    return total;
}

/// Read a bit string from left to right. A word is recognised as soon as it is complete, because no
/// word is the beginning of another one.
inline std::vector<std::size_t> decode(const std::string& bits, const std::vector<std::string>& word) {
    std::vector<std::size_t> out;
    std::string open;
    for (const char b : bits) {
        open += b;
        const auto it = std::find(word.begin(), word.end(), open);
        if (it == word.end()) continue;
        out.push_back(static_cast<std::size_t>(it - word.begin()));
        open.clear();
    }
    return out;
}

}  // namespace information
