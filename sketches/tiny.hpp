#pragma once
/// @file
/// Every structure of this module in a few lines, so that you can read all of them in ten minutes.
///
/// They share one idea. The hash of a key is a number u between 0 and 1 that looks random but is
/// always the same for the same key: a die that remembers. Then
///
///   bucket       which of m equal pieces of the line from 0 to 1 holds u?
///   Ring         the next server point after u on a circle
///   Bloom        k pieces per key, one bit each
///   CountMin     d pieces per key, one counter each
///   Distinct     the smallest u of each of m groups
///   min_hash     the smallest u of a set
///
/// Made for reading: no tuning, no deletes, no checks of the arguments. The real ones, with
/// measurements, are in the system-design repository: probabilistic/ (filters and sketches),
/// partitioning/ (rings), observability/ (percentiles), networking/ (two choices).

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "common/fmt.hpp"
#include "common/hash.hpp"
#include "common/random.hpp"

namespace sketches {

using namespace lab;

// ---------------------------------------------------------------- the die that remembers

/// 64 random-looking bits for a text. Another seed is another hash function.
inline u64 hash_bits(std::string_view key, u64 seed = 0) { return from_be(blake2b(key, 8, "", le_bytes(seed, 8))); }

/// The mixing step of the SplitMix64 generator: every bit of the input changes about half of the
/// output bits. Fast enough for millions of whole-number keys.
constexpr u64 mix(u64 x) {
    x += 0x9E3779B97F4A7C15u;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9u;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBu;
    return x ^ (x >> 31);
}
constexpr u64 hash_bits(u64 key, u64 seed = 0) { return mix(key ^ mix(seed)); }

/// The hash of a key as a number u with 0 <= u < 1. (53 bits are kept: all that a double can hold.)
template <class Key>
double spot(const Key& key, u64 seed = 0) {
    return static_cast<double>(hash_bits(key, seed) >> 11) * 0x1p-53;
}

/// Cut the line from 0 to 1 into m equal pieces. In which one is u?
inline int bucket(double u, int m) { return static_cast<int>(u * m); }

// ---------------------------------------------------------------- consistent hashing

/// Servers own points on a circle. A key belongs to the first point at or after its spot.
struct Ring {
    std::map<double, int> points;  // position -> server

    /// Another seed puts the same server at other points.
    void add(int server, int tokens, u64 seed = 0) {
        for (int t = 0; t < tokens; ++t)
            points[spot(static_cast<u64>(server) << 32 | static_cast<u64>(t), seed)] = server;
    }
    int owner(double u) const {
        const auto next = points.lower_bound(u);
        return next == points.end() ? points.begin()->second : next->second;  // past the last point: start again
    }
    /// How much of the circle each server owns: the arcs that end at its points.
    std::vector<double> shares(int servers) const {
        std::vector<double> s(static_cast<std::size_t>(servers));
        double before = points.rbegin()->first - 1;
        for (const auto& [at, server] : points) {
            s[static_cast<std::size_t>(server)] += at - before;
            before = at;
        }
        return s;
    }
};

// ---------------------------------------------------------------- filters and counters

/// "Certainly not" or "maybe": one hash function per seed.
struct Bloom {
    std::vector<bool> bits;
    std::vector<u64> seeds;

    Bloom(int m, std::vector<u64> hash_seeds) : bits(static_cast<std::size_t>(m)), seeds(std::move(hash_seeds)) {}
    template <class Key>
    std::size_t place(const Key& key, u64 seed) const {
        return static_cast<std::size_t>(bucket(spot(key, seed), static_cast<int>(bits.size())));
    }
    template <class Key>
    void add(const Key& key) {
        for (const u64 s : seeds) bits[place(key, s)] = true;
    }
    template <class Key>
    bool maybe(const Key& key) const {
        return std::all_of(seeds.begin(), seeds.end(), [&](u64 s) { return bits[place(key, s)]; });
    }
    double share_of_ones() const {
        return static_cast<double>(std::count(bits.begin(), bits.end(), true)) / static_cast<double>(bits.size());
    }
};

/// Counts that are never too low: one row of w counters per seed, and the smallest one is the answer.
struct CountMin {
    int w;
    std::vector<u64> seeds;
    std::vector<std::vector<i64>> rows;

    CountMin(int width, std::vector<u64> hash_seeds)
        : w(width),
          seeds(std::move(hash_seeds)),
          rows(seeds.size(), std::vector<i64>(static_cast<std::size_t>(width))) {}
    template <class Key>
    i64& counter(const Key& key, std::size_t row) {
        return rows[row][static_cast<std::size_t>(bucket(spot(key, seeds[row]), w))];
    }
    template <class Key>
    void add(const Key& key, i64 times = 1) {
        for (std::size_t r = 0; r < rows.size(); ++r) counter(key, r) += times;
    }
    template <class Key>
    i64 estimate(const Key& key) {
        i64 least = counter(key, 0);
        for (std::size_t r = 1; r < rows.size(); ++r) least = std::min(least, counter(key, r));
        return least;
    }
};

/// Misra-Gries: k - 1 counters find everything that makes up more than 1/k of the stream.
template <class Key>
struct Survivors {
    std::size_t k;
    std::map<Key, i64> counters = {};
    i64 cancellations = 0;

    void see(const Key& key) {
        if (counters.contains(key) || counters.size() + 1 < k) {
            ++counters[key];
            return;
        }
        ++cancellations;  // this event and one of each counter disappear together: k different keys
        for (auto it = counters.begin(); it != counters.end();)
            it = --it->second == 0 ? counters.erase(it) : std::next(it);
    }
};

// ---------------------------------------------------------------- the smallest hash

/// Counting different things: the smallest spot in each of m groups. 1 means that nothing came yet.
struct Distinct {
    std::vector<double> smallest;

    explicit Distinct(int m) : smallest(static_cast<std::size_t>(m), 1.0) {}
    /// The first digits of u choose the group; the rest is a fresh number between 0 and 1.
    void see(double u) {
        const double x = u * static_cast<double>(smallest.size()), group = std::floor(x);
        double& s = smallest[static_cast<std::size_t>(group)];
        s = std::min(s, std::max(x - group, 0x1p-53));
    }
    double m() const { return static_cast<double>(smallest.size()); }
    /// With the exact smallest numbers: m groups of about 1 / average.
    double from_exact() const {
        double sum = 0;
        for (const double s : smallest) sum += s;
        return m() * (m() - 1) / sum;  // m - 1 instead of m: the average of 1/x is a little above 1/average
    }
    /// HyperLogLog keeps only the leading zeros, that is the power of two just below each number.
    /// (A floating-point number stores exactly this power as its exponent.)
    static double power_of_two_below(double s) { return std::ldexp(1.0, std::ilogb(s)); }
    double from_zeros() const {
        double sum = 0;
        for (const double s : smallest) sum += power_of_two_below(s);
        return 0.7213 / (1 + 1.079 / m()) * m() * m() / sum;
    }
    /// For small counts: the number of empty groups.
    double from_empty_groups() const {
        return m() * std::log(m() / static_cast<double>(std::count(smallest.begin(), smallest.end(), 1.0)));
    }
};

/// The smallest spot of a set. Two sets share it with a probability equal to their similarity.
template <class Set>
double min_hash(const Set& set, u64 seed) {
    double least = 1;
    for (const auto& key : set) least = std::min(least, spot(key, seed));
    return least;
}

// ---------------------------------------------------------------- percentiles

/// Buckets that grow by a fixed factor, so that every answer is within a share alpha of the truth.
struct LogBuckets {
    double gamma;
    std::map<int, i64> count = {};
    i64 total = 0;

    explicit LogBuckets(double alpha) : gamma((1 + alpha) / (1 - alpha)) {}
    int index(double x) const {
        return static_cast<int>(std::ceil(std::log(x) / std::log(gamma)));
    }  // gamma^(i-1) < x <= gamma^i
    double answer(int i) const { return 2 * std::pow(gamma, i) / (gamma + 1); }
    void add(double x) {
        ++count[index(x)];
        ++total;
    }
    void merge(const LogBuckets& other) {
        for (const auto& [i, c] : other.count) count[i] += c;
        total += other.total;
    }
    /// The value at a place in the sorted order, counted from 1.
    double at_rank(i64 rank) const {
        for (const auto& [i, c] : count)
            if ((rank -= c) <= 0) return answer(i);
        return answer(count.rbegin()->first);
    }
};

// ---------------------------------------------------------------- two choices

/// Requests arrive one by one. Each looks at `choices` random servers and goes to the emptiest of them.
inline std::vector<int> spread_requests(i64 servers, i64 requests, int choices, Generator& rng) {
    std::vector<int> load(static_cast<std::size_t>(servers));
    for (i64 r = 0; r < requests; ++r) {
        std::size_t best = static_cast<std::size_t>(rng.integers(servers));
        for (int c = 1; c < choices; ++c)
            if (const auto other = static_cast<std::size_t>(rng.integers(servers)); load[other] < load[best])
                best = other;
        ++load[best];
    }
    return load;
}
inline int fullest(const std::vector<int>& load) { return *std::max_element(load.begin(), load.end()); }

}  // namespace sketches
