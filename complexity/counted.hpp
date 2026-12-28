#pragma once
/// @file
/// The algorithms of this module, written so that they count their own steps.
///
/// The walkthrough, the figures and the check all use them. So every count in the README comes from
/// code that ran, not from a formula that somebody trusted.

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "common/fmt.hpp"

namespace complexity {

using lab::i64;

// ---------------------------------------------------------------- two plans for one join

/// Plan A: compare every row with every row. One step is one comparison.
inline double compare_all(double rows) { return rows * rows; }
/// Plan B: put one table into a hash table, look up the rows of the other one. A step computes a hash
/// and jumps through memory, so it costs as much as `price` comparisons.
inline double hash_and_look_up(double rows, double price = 50) { return 2 * rows * price; }

// ---------------------------------------------------------------- halving

/// One look of a search. Before it, every position from `from` to `to` could still be the answer.
struct Look {
    int from = 0, to = 0, middle = 0;
    bool too_small = false;
    int possible() const { return to - from + 1; }
};

/// Position of the first entry that is at least x, or one past the end. The list must be sorted.
template <class T>
int first_at_least(const std::vector<T>& sorted, const T& x, std::vector<Look>* looks = nullptr) {
    int from = 0, to = static_cast<int>(sorted.size());
    while (from < to) {
        const int middle = from + (to - from) / 2;
        const bool too_small = sorted[middle] < x;
        if (looks) looks->push_back({from, to, middle, too_small});
        if (too_small)
            from = middle + 1;  // and so is everything before it
        else
            to = middle;  // everything after it is not the first one
    }
    return from;
}

/// How often you must multiply 1 by b until you reach n: the logarithm with base b, rounded up.
inline int levels(double n, double b) {
    int k = 0;
    for (double reach = 1; reach < n; reach *= b) ++k;
    return k;
}
/// Looks that are always enough for n sorted entries: there are n + 1 possible answers.
inline int looks_needed(double n) { return levels(n + 1, 2); }

// ---------------------------------------------------------------- an array that grows

struct Growth {
    int moves = 0;     ///< how often a larger array was needed
    i64 copied = 0;    ///< records copied, all moves together
    i64 worst = 0;     ///< steps of the most expensive append
    i64 room = 0;      ///< places at the end, used or not
    double empty = 0;  ///< share of empty places right after the last move
};

/// Append `items` records one by one. A full array is replaced by one with room for bigger(room), and
/// everything is copied. An append costs 1 step for itself and 1 for each copy.
inline Growth append_all(i64 items, const std::function<i64(i64)>& bigger, std::vector<i64>* steps = nullptr) {
    Growth g;
    for (i64 used = 0; used < items; ++used) {
        i64 cost = 1;
        if (used == g.room) {
            g.room = std::max(bigger(g.room), used + 1);
            g.copied += used;
            cost += used;
            g.moves += used > 0;
            g.empty = static_cast<double>(g.room - used - 1) / static_cast<double>(g.room);
        }
        g.worst = std::max(g.worst, cost);
        if (steps) steps->push_back(cost);
    }
    return g;
}
inline i64 twice(i64 room) { return 2 * room; }

// ---------------------------------------------------------------- merging and sorting

/// Merge two sorted lists by comparing only their first entries. Returns the comparisons.
template <class T>
i64 merge_two(const std::vector<T>& a, const std::vector<T>& b, std::vector<T>& out) {
    i64 comparisons = 0;
    std::size_t i = 0, j = 0;
    out.clear();
    while (i < a.size() && j < b.size()) {
        ++comparisons;
        out.push_back(b[j] < a[i] ? b[j++] : a[i++]);
    }
    out.insert(out.end(), a.begin() + static_cast<std::ptrdiff_t>(i), a.end());  // one list is empty: take the rest
    out.insert(out.end(), b.begin() + static_cast<std::ptrdiff_t>(j), b.end());
    return comparisons;
}

template <class T>
using Runs = std::vector<std::vector<T>>;  ///< several sorted lists

/// Merge sort from the bottom up. rounds[0] holds the single entries, each later round has lists twice
/// as long, and the last one a single list.
template <class T>
struct MergeSort {
    std::vector<Runs<T>> rounds;
    std::vector<i64> comparisons;  ///< per round
    i64 total = 0;
};
template <class T>
MergeSort<T> merge_sort(const std::vector<T>& v, bool keep_rounds = true) {
    MergeSort<T> s;
    Runs<T> runs;
    for (const T& x : v) runs.push_back({x});
    if (keep_rounds) s.rounds.push_back(runs);
    while (runs.size() > 1) {
        Runs<T> next;
        i64 count = 0;
        for (std::size_t i = 0; i < runs.size(); i += 2) {
            next.emplace_back();
            if (i + 1 < runs.size())
                count += merge_two(runs[i], runs[i + 1], next.back());
            else
                next.back() = runs[i];
        }
        runs = std::move(next);
        s.comparisons.push_back(count);
        s.total += count;
        if (keep_rounds) s.rounds.push_back(runs);
    }
    if (!keep_rounds) s.rounds.push_back(runs);
    return s;
}

/// Insertion sort: take the next entry and move it left past all larger ones. Returns the comparisons.
template <class T>
i64 insertion_sort(std::vector<T>& v) {
    i64 comparisons = 0;
    for (std::size_t i = 1; i < v.size(); ++i)
        for (std::size_t j = i; j > 0; --j) {
            ++comparisons;
            if (!(v[j] < v[j - 1])) break;
            std::swap(v[j], v[j - 1]);
        }
    return comparisons;
}

/// A heap: a tree in which no parent is larger than its children, stored level by level in an array.
/// The children of entry i are the entries 2i + 1 and 2i + 2. The smallest entry is on top.
template <class T>
class Heap {
  public:
    std::size_t size() const { return v_.size(); }
    const T& top() const { return v_.front(); }
    const std::vector<T>& entries() const { return v_; }

    void push(const T& x) {  // start at the bottom and climb while the parent is larger
        v_.push_back(x);
        for (std::size_t i = v_.size() - 1; i > 0 && smaller(i, (i - 1) / 2); i = (i - 1) / 2)
            std::swap(v_[i], v_[(i - 1) / 2]);
    }
    void replace_top(const T& x) {  // start on top and sink while a child is smaller
        v_[0] = x;
        for (std::size_t i = 0, child = 1; child < v_.size(); i = child, child = 2 * i + 1) {
            if (child + 1 < v_.size() && smaller(child + 1, child)) ++child;
            if (!smaller(child, i)) return;
            std::swap(v_[i], v_[child]);
        }
    }
    void pop() {
        const T last = v_.back();
        v_.pop_back();
        if (!v_.empty()) replace_top(last);
    }
    i64 comparisons = 0;

  private:
    bool smaller(std::size_t i, std::size_t j) { return ++comparisons, v_[i] < v_[j]; }
    std::vector<T> v_;
};

/// The k largest scores, best first.
struct Best {
    std::vector<double> kept;
    i64 comparisons = 0;
    i64 entered = 0;  ///< scores that were among the best k at the moment they were seen
};
inline Best best_k(const std::vector<double>& scores, std::size_t k) {
    Heap<double> heap;  // the k best so far; on top the worst of them: the one to beat
    Best b;
    for (const double s : scores) {
        const bool full = heap.size() == k;
        b.comparisons += full;
        if (full && s <= heap.top()) continue;  // most scores leave here, after one comparison
        ++b.entered;
        if (full)
            heap.replace_top(s);
        else
            heap.push(s);
    }
    for (; heap.size() > 0; heap.pop()) b.kept.push_back(heap.top());
    std::reverse(b.kept.begin(), b.kept.end());
    b.comparisons += heap.comparisons;
    return b;
}

/// Merge many sorted lists at once. The heap holds the first unread entry of each list.
template <class T>
std::vector<T> merge_many(const Runs<T>& runs, i64* comparisons = nullptr) {
    Heap<std::pair<T, std::size_t>> heads;
    std::vector<std::size_t> next(runs.size(), 0);
    for (std::size_t r = 0; r < runs.size(); ++r)
        if (!runs[r].empty()) {
            heads.push({runs[r][0], r});
            next[r] = 1;
        }
    std::vector<T> out;
    while (heads.size() > 0) {
        const auto [x, r] = heads.top();
        out.push_back(x);
        if (next[r] < runs[r].size())
            heads.replace_top({runs[r][next[r]++], r});
        else
            heads.pop();
    }
    if (comparisons) *comparisons = heads.comparisons;
    return out;
}

// ---------------------------------------------------------------- edit distance

/// table[i][j]: how many letters must be inserted, deleted or replaced to turn the first i letters of a
/// into the first j letters of b. Every cell needs only three cells that are already there.
inline std::vector<std::vector<int>> edit_table(const std::string& a, const std::string& b) {
    std::vector<std::vector<int>> d(a.size() + 1, std::vector<int>(b.size() + 1));
    for (std::size_t i = 0; i <= a.size(); ++i)
        for (std::size_t j = 0; j <= b.size(); ++j) {
            if (i == 0 || j == 0)
                d[i][j] = static_cast<int>(i + j);
            else
                d[i][j] = std::min({d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] != b[j - 1])});
        }
    return d;
}

/// The same question asked again and again, without remembering any answer. Counts its own calls.
inline int edit_distance_forgetful(const std::string& a, std::size_t i, const std::string& b, std::size_t j,
                                   i64& calls) {
    ++calls;
    if (i == 0 || j == 0) return static_cast<int>(i + j);
    const int drop = edit_distance_forgetful(a, i - 1, b, j, calls) + 1;
    const int add = edit_distance_forgetful(a, i, b, j - 1, calls) + 1;
    const int keep = edit_distance_forgetful(a, i - 1, b, j - 1, calls) + (a[i - 1] != b[j - 1]);
    return std::min({drop, add, keep});
}

/// The cells of the best way from the first cell to the last one, as (i, j).
inline std::vector<std::pair<int, int>> edit_path(const std::vector<std::vector<int>>& d, const std::string& a,
                                                  const std::string& b) {
    int i = static_cast<int>(a.size()), j = static_cast<int>(b.size());
    std::vector<std::pair<int, int>> path = {{i, j}};
    while (i > 0 || j > 0) {
        if (i > 0 && j > 0 && d[i][j] == d[i - 1][j - 1] + (a[i - 1] != b[j - 1])) {
            --i;
            --j;
        } else if (j > 0 && d[i][j] == d[i][j - 1] + 1)
            --j;
        else
            --i;
        path.push_back({i, j});
    }
    std::reverse(path.begin(), path.end());
    return path;
}

// ---------------------------------------------------------------- greedy choices

/// A reported post. People go on seeing it until somebody has reviewed it.
struct Post {
    std::string name;
    double views = 0;    ///< people per minute
    double minutes = 0;  ///< time that the review takes
    double urgency() const { return views / minutes; }
};

/// One reviewer takes the posts in this order. How many people see a post before its review is finished?
inline double people_reached(const std::vector<Post>& order) {
    double clock = 0, people = 0;
    for (const Post& p : order) {
        clock += p.minutes;
        people += p.views * clock;
    }
    return people;
}

/// Put each item into the first box that still has room for it.
inline std::vector<std::vector<int>> first_fit(const std::vector<int>& sizes, int room) {
    std::vector<std::vector<int>> boxes;
    std::vector<int> used;
    for (const int s : sizes) {
        std::size_t b = 0;
        while (b < boxes.size() && used[b] + s > room) ++b;
        if (b == boxes.size()) {
            boxes.emplace_back();
            used.push_back(0);
        }
        boxes[b].push_back(s);
        used[b] += s;
    }
    return boxes;
}

// ---------------------------------------------------------------- many workers

/// Speed-up with n workers when the share `alone` of the work cannot be divided (Amdahl).
inline double speed_up(double n, double alone) { return 1 / (alone + (1 - alone) / n); }
/// The same if every worker also has to talk to every other one, and one talk takes the share `talk` of the old time
/// (Gunther's universal scalability law). The new time is alone + (1 - alone) / n + talk * (n - 1).
inline double speed_up_with_talk(double n, double alone, double talk) {
    return n / (1 + alone * (n - 1) + talk * n * (n - 1));
}

}  // namespace complexity
