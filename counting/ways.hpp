#pragma once
/// @file
/// The lists behind the formulas of this module.
///
/// Every counting formula is the length of a list. For small numbers a program can write down the
/// whole list, so you can look at it, and counting_check.cpp can compare its length with the formula.
/// That is also the best way to find out whether YOU chose the right formula: list a tiny case.

#include <algorithm>
#include <bit>
#include <functional>
#include <vector>

#include "common/fmt.hpp"

namespace counting {

using lab::i64;

/// One way: a list of things, numbered from 0.
using Way = std::vector<int>;

/// n · (n - 1) · ... · 2 · 1. Exact up to 20!; 21! no longer fits into 64 bits.
constexpr i64 factorial(int n) { return n < 2 ? 1 : n * factorial(n - 1); }

/// "n choose k": the number of groups of k out of n things. Multiplies and divides in turn. After
/// step i the value is "n - k + i choose i", a whole number, so no division leaves a remainder, and
/// the numbers never become much larger than the result.
constexpr i64 binomial(i64 n, i64 k) {
    if (k < 0 || k > n) return 0;
    i64 r = 1;
    for (i64 i = 1; i <= k; ++i) r = r * (n - k + i) / i;
    return r;
}

/// Every way to pick k of the n things 0, 1, ..., n - 1. The two switches are two questions of the
/// decision path: is another order another way, and may the same thing be picked again?
inline std::vector<Way> picks(int n, int k, bool order_matters, bool may_repeat) {
    std::vector<Way> out;
    Way way;
    const std::function<void()> extend = [&] {
        if (static_cast<int>(way.size()) == k) {
            out.push_back(way);
            return;
        }
        for (int thing = 0; thing < n; ++thing) {
            if (!may_repeat && std::find(way.begin(), way.end(), thing) != way.end()) continue;
            if (!order_matters && !way.empty() && thing < way.back()) continue;  // write each group once: sorted
            way.push_back(thing);
            extend();
            way.pop_back();
        }
    };
    extend();
    return out;
}

/// Every order in which the steps of several processes can mix, if each process keeps its own order.
/// steps = {3, 2} means: process 0 takes 3 steps and process 1 takes 2. One way is a list like
/// 0 0 1 0 1: it says who takes the next step.
inline std::vector<Way> mixed_orders(const std::vector<int>& steps) {
    Way who;
    for (std::size_t p = 0; p < steps.size(); ++p)
        who.insert(who.end(), static_cast<std::size_t>(steps[p]), static_cast<int>(p));
    std::vector<Way> out;
    do out.push_back(who);
    while (std::next_permutation(who.begin(), who.end()));
    return out;
}

/// Every group of k out of n nodes, written as bits: node i is a member if bit i is 1.
inline std::vector<unsigned> groups(int n, int k) {
    std::vector<unsigned> out;
    for (unsigned g = 0; g < (1u << n); ++g)
        if (std::popcount(g) == k) out.push_back(g);
    return out;
}

// ---------------------------------------------------------------- two bugs that depend on the order

/// Every request adds 1 to a counter in two steps: it READS the number, then WRITES what it read
/// plus 1. Returns the counter at the end. It should be the number of requests.
inline int counter_after(const Way& order) {
    int counter = 0;
    std::vector<int> has_read(order.size(), -1);  // -1: this request has not read yet
    for (const int request : order) {
        int& read = has_read[static_cast<std::size_t>(request)];
        if (read < 0)
            read = counter;
        else
            counter = read + 1;
    }
    return counter;
}

/// Process 0 reads through an empty cache: look in the cache, read the database, fill the cache.
/// Process 1 changes the value: write the database, delete the cached copy. True if the cache holds
/// the old value at the end, although everybody has finished.
inline bool ends_stale(const Way& order) {
    bool database_is_new = false, read_new = false, cached = false, cached_new = false;
    int reader = 0, writer = 0;
    for (const int who : order) {
        if (who == 0) {
            ++reader;
            if (reader == 2) read_new = database_is_new;
            if (reader == 3) {
                cached = true;
                cached_new = read_new;
            }
        } else {
            ++writer;
            if (writer == 1) database_is_new = true;
            if (writer == 2) cached = false;
        }
    }
    return cached && !cached_new;
}

}  // namespace counting
