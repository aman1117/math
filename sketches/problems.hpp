#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>
#include <numbers>

#include "review/problem.hpp"

namespace sketches {

using namespace lab;
using review::Problem;

// ---------------------------------------------------------------- hashing

inline Problem uneven_partitions(Random& rng) {
    const int root = static_cast<int>(rng.randint(5, 60)), m = static_cast<int>(rng.randint(2, 40)) * 8;
    const i64 per = static_cast<i64>(root) * root, n = per * m;
    const double x = 100.0 / root;
    return {f("A good hash function spreads {:,} keys over {} partitions. How far is a partition typically from the "
              "average, in % of the average?",
              n, m),
            x, "%",
            f("Average: {:,} / {} = {:,} keys. The typical deviation is about the root of that: {} keys.\n{} / {:,} = "
              "{:.4g}%",
              n, m, per, root, root, per, x),
            0.04};  // also right: √(n/m · (1 − 1/m))
}

inline Problem tries_in_a_full_table(Random& rng) {
    const int full = static_cast<int>(rng.randint(20, 98));
    const double x = 100.0 / (100 - full);
    return {f("A hash table stores one key per slot. {}% of the slots are taken. A new key tries random slots until it "
              "finds a free one. How many tries does it need on average?",
              full),
            x, "tries",
            f("Each try fails with probability {:.2f}, so the average is 1 + {:.2f} + {:.2f}² + ... = 1 / (1 − {:.2f}) "
              "= {:.4g}",
              full / 100.0, full / 100.0, full / 100.0, full / 100.0, x)};
}

// ---------------------------------------------------------------- consistent hashing

inline Problem one_more_server(Random& rng) {
    const bool ring = rng.below(2) == 0;
    const int n = static_cast<int>(
        rng.randint(3, ring ? 40 : 12));  // for more servers "mod" always moves about 97%, and a guess would be right
    const double x = 100.0 * (ring ? 1 : n) / (n + 1);
    return {ring ? f("{} servers share their keys on a hash ring. One more server joins. What share of the keys moves "
                     "to another server, on average (in %)?",
                     n)
                 : f("{} servers share their keys with \"hash mod {}\". One more server joins, so the rule becomes "
                     "\"hash mod {}\". What share of the keys moves to another server (in %)?",
                     n, n, n + 1),
            x, "%",
            ring ? f("Only the new server takes keys, and it takes its fair share: 1/{} = {:.4g}%", n + 1, x)
                 : f("Of {} · {} neighbouring hash numbers only {} have the same remainder both times. So 1/{} stays "
                     "and {}/{} = {:.4g}% move.",
                     n, n + 1, n, n + 1, n, n + 1, x),
            ring ? 0.02 : 0.005};
}

inline Problem ring_deviation(Random& rng) {
    const int n = static_cast<int>(rng.randint(10, 80)), v = static_cast<int>(rng.randint(2, 60)) * 10;
    const double x = 100 * std::sqrt((n - 1.0) / (static_cast<double>(n) * v + 1));
    return {f("{} servers have {} random points each on a hash ring. How far is a server typically from its fair "
              "share, in % of the fair share?",
              n, v),
            x, "%",
            f("√((N − 1) / (N·v + 1)) = √({} / {}) = {:.4g}%. (The short form 1/√v gives {:.3g}%.)", n - 1, n * v + 1,
              x, 100 / std::sqrt(static_cast<double>(v))),
            0.06};
}

// ---------------------------------------------------------------- bloom filters

inline Problem false_maybes(Random& rng) {
    const int ones = static_cast<int>(rng.randint(20, 80)), k = static_cast<int>(rng.randint(2, 9));
    const double x = 100 * std::pow(ones / 100.0, k);
    return {f("In a Bloom filter with {} hash functions, {}% of the bits are 1. What share of the keys that were never "
              "added gets a \"maybe\" (in %)?",
              k, ones),
            x, "%",
            f("All {} bits of a stranger must be 1. Each of them is 1 with probability {:.2f}:\n{:.2f}^{} = {:.4g}%", k,
              ones / 100.0, ones / 100.0, k, x)};
}

inline Problem filter_size(Random& rng) {
    const int millions = static_cast<int>(rng.randint(2, 90)), halvings = static_cast<int>(rng.randint(3, 14));
    const double bits = halvings / std::numbers::ln2, x = millions * bits / 8;
    return {f("A Bloom filter for {} million keys may say \"maybe\" to 1 of {:,} strangers. How many MB does it need? "
              "(1 MB = 1 million bytes)",
              millions, static_cast<i64>(1) << halvings),
            x, "MB",
            f("1/{:,} is {} halvings, so {} hash functions, and each costs 1.44 bits per key: {:.4g} bits per key.\n{} "
              "million × {:.4g} / 8 = {:.4g} MB",
              static_cast<i64>(1) << halvings, halvings, halvings, bits, millions, bits, x)};
}

inline Problem wrong_maybes(Random& rng) {
    const int known = static_cast<int>(rng.randint(1, 20)) * 5, rate = static_cast<int>(rng.randint(1, 5));
    const double wrong = (1000 - known) * rate / 100.0, x = 100 * wrong / (wrong + known);
    return {f("A Bloom filter gives {}% of all strangers a \"maybe\". You ask it about 1,000 keys. {} of them were "
              "added. What share of its \"maybe\" answers is wrong (in %)?",
              rate, known),
            x, "%",
            f("Right answers: all {} added keys. Wrong ones: {}% of {} strangers = {:.4g}.\n{:.4g} / ({:.4g} + {}) = "
              "{:.4g}%",
              known, rate, 1000 - known, wrong, wrong, wrong, known, x)};
}

// ---------------------------------------------------------------- frequencies

inline Problem count_min_width(Random& rng) {
    const int millions = static_cast<int>(rng.randint(2, 90)), off = static_cast<int>(rng.randint(1, 50)) * 1000;
    const double x = std::ceil(std::numbers::e * millions * 1e6 / off);
    return {f("A Count-Min sketch will see {} million events. An answer may be at most {:,} too high (except in rare "
              "cases). How many counters does one row need?",
              millions, off),
            x, "counters",
            f("ε is the allowed error as a share of all events: {:,} / {:,}. The width is w = e / ε = 2.718 · {:,} / "
              "{:,}, rounded up {:,.0f}",
              off, static_cast<i64>(millions) * 1000000, static_cast<i64>(millions) * 1000000, off, x)};
}

inline Problem heavy_hitters(Random& rng) {
    const int k = static_cast<int>(rng.randint(4, 100)) * 5, x = static_cast<int>(rng.randint(2, 90)) * 100,
              events = k * x;
    return {f("Misra-Gries finds all names that make up more than 1/{} of a stream, with {} counters. After {:,} "
              "events, by how much can one of its counters be too low, at most?",
              k, k - 1, events),
            static_cast<double>(x), "",
            f("Each subtraction removes {} events with {} different names, so it happens at most {:,} / {} = {:,} "
              "times. A name loses at most 1 each time.",
              k, k, events, k, x)};
}

// ---------------------------------------------------------------- distinct things

inline Problem hyperloglog_error(Random& rng) {
    const int p = static_cast<int>(rng.randint(4, 18)), bits = static_cast<int>(rng.randint(5, 8));
    const i64 m = static_cast<i64>(1) << p;
    const double x = 104 / std::sqrt(static_cast<double>(m));
    return {f("A HyperLogLog has {:,} groups with {} bits each ({:,} bytes). How large is its typical error, in %?", m,
              bits, m * bits / 8),
            x, "%",
            f("Only the number of groups matters: 1.04 / √{:,} = 1.04 / {:.4g} = {:.3g}%", m,
              std::sqrt(static_cast<double>(m)), x)};
}

inline Problem empty_groups(Random& rng) {
    const int m = 1 << rng.randint(7, 13), share = static_cast<int>(rng.randint(15, 85)), empty = m * share / 100;
    const double x = m * std::log(static_cast<double>(m) / empty);
    return {
        f("A HyperLogLog has {:,} groups, and {:,} of them are still empty. About how many different visitors came?", m,
          empty),
        x, "visitors",
        f("A group stays empty with probability e^(−n/m), so {:,} = {:,} · e^(−n/{:,}).\nn = {:,} · ln({:,} / {:,}) = "
          "{:,.0f}",
          empty, m, m, m, m, empty, x)};
}

// ---------------------------------------------------------------- similarity

inline Problem similarity(Random& rng) {
    const int common = static_cast<int>(rng.randint(5, 80)) * 5, a = common + static_cast<int>(rng.randint(1, 40)) * 5,
              b = common + static_cast<int>(rng.randint(1, 40)) * 5;
    const double x = static_cast<double>(common) / (a + b - common);
    return {f("Page A has {} groups of words and page B has {}. {} of them are in both. With which probability do both "
              "pages have the same smallest hash number?",
              a, b, common),
            x, "",
            f("It is their Jaccard similarity, common / all different ones:\n{} / ({} + {} − {}) = {} / {} = {:.4g}",
              common, a, b, common, common, a + b - common, x)};
}

inline Problem bands(Random& rng) {
    int s = 0, r = 0, b = 0;
    double one = 0, x = 100;
    while (x < 5 || x > 95) {  // "almost 100%" would be easy to guess
        s = static_cast<int>(rng.randint(2, 9));
        r = static_cast<int>(rng.randint(3, 6));
        b = static_cast<int>(rng.randint(2, 8)) * 5;
        one = std::pow(s / 10.0, r);
        x = 100 * (1 - std::pow(1 - one, b));
    }
    return {f("Signatures are cut into {} bands of {} numbers. Two pages have the similarity 0.{}. How likely is it "
              "that they share at least one band (in %)?",
              b, r, s),
            x, "%",
            f("One band agrees with probability 0.{}^{} = {:.4g}. No band agrees with probability (1 − {:.4g})^{} = "
              "{:.4g}.\nThe rest: {:.4g}%",
              s, r, one, one, b, 1 - x / 100, x)};
}

// ---------------------------------------------------------------- percentiles

inline Problem growing_buckets(Random& rng) {
    const int percent = static_cast<int>(rng.randint(1, 10)), zeros = static_cast<int>(rng.randint(2, 8));
    const double gamma = (100.0 + percent) / (100 - percent), x = std::ceil(zeros * std::log(10) / std::log(gamma));
    return {f("A quantile sketch may be {}% off. Its largest value is 10^{} times its smallest one. How many buckets "
              "does it need?",
              percent, zeros),
            x, "buckets",
            f("The borders grow by the factor {:.2f} / {:.2f} = {:.5g}. How often do you multiply by it to reach "
              "10^{}?\nln(10^{}) / ln({:.5g}), rounded up {:,.0f}",
              1 + percent / 100.0, 1 - percent / 100.0, gamma, zeros, zeros, gamma, x)};
}

inline Problem what_can_be_merged(Random& rng) {
    const int servers = static_cast<int>(rng.randint(3, 90)) * 10;
    if (rng.below(2) == 0)
        return {f("{} servers count the different users of today. You want the number for all servers together. What "
                  "should each server send?",
                  servers),
                0,
                "",
                "Somebody who used two servers must count once. Only a sketch of the SET knows that: keep the larger "
                "value in every group, and you have the sketch of all users.",
                0.02,
                {"Its HyperLogLog, which you merge by taking the larger value in each group.",
                 "Its number of different users, which you add.", "Its number of different users, which you average.",
                 "Its number of requests, which you add."}};
    return {
        f("{} servers measure response times. You want the p99 of all requests together. What should each server send?",
          servers),
        0,
        "",
        "Counters of the same bucket can be added, because every request is counted once. Percentiles can be neither "
        "averaged nor added.",
        0.02,
        {"A table of counters with the same bucket borders on all servers, which you add.",
         "Its p99, which you average.", "Its p99, of which you take the largest.",
         "Its average and its standard deviation."}};
}

// ---------------------------------------------------------------- two choices

inline Problem all_busy(Random& rng) {
    const int busy = static_cast<int>(rng.randint(5, 80)), d = static_cast<int>(rng.randint(2, 3));
    const double x = 100 * std::pow(busy / 100.0, d);
    return {f("{}% of the servers are overloaded. A new request looks at {} random servers and takes the emptiest of "
              "them. How likely is it that it ends on an overloaded server (in %)?",
              busy, d),
            x, "%",
            f("All {} servers must be overloaded: {:.2f}^{} = {:.4g}%. (With one random server it would be {}%.)", d,
              busy / 100.0, d, x, busy)};
}

inline std::vector<review::Kind> problems() {
    return {{"sketches#hashing-as-fair-throwing", "uneven-partitions", uneven_partitions},
            {"sketches#hashing-as-fair-throwing", "tries-in-a-full-table", tries_in_a_full_table},
            {"sketches#consistent-hashing", "one-more-server", one_more_server},
            {"sketches#consistent-hashing", "ring-deviation", ring_deviation},
            {"sketches#bloom-filters", "false-maybes", false_maybes},
            {"sketches#bloom-filters", "filter-size", filter_size},
            {"sketches#bloom-filters", "wrong-maybes", wrong_maybes},
            {"sketches#counting-frequencies-count-min-and-heavy-hitters", "count-min-width", count_min_width},
            {"sketches#counting-frequencies-count-min-and-heavy-hitters", "heavy-hitters", heavy_hitters},
            {"sketches#counting-distinct-things-hyperloglog", "hyperloglog-error", hyperloglog_error},
            {"sketches#counting-distinct-things-hyperloglog", "empty-groups", empty_groups},
            {"sketches#similar-sets-and-vectors-minhash-and-lsh", "similarity", similarity},
            {"sketches#similar-sets-and-vectors-minhash-and-lsh", "bands", bands},
            {"sketches#quantile-sketches", "growing-buckets", growing_buckets},
            {"sketches#quantile-sketches", "what-can-be-merged", what_can_be_merged},
            {"sketches#two-choices", "all-busy", all_busy}};
}

}  // namespace sketches
