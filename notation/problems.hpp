#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "review/problem.hpp"

namespace notation {

using namespace lab;
using review::Problem;

namespace detail {
inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }
/// A number with a real minus sign, in brackets if it is negative: (−3).
inline std::string num(double x) { return (x < 0 ? "−" : "") + f("{:g}", std::abs(x)); }
inline std::string factor(double x) { return x < 0 ? "(" + num(x) + ")" : num(x); }
/// 10^4 or 10^(−4), the way the answer line reads it.
inline std::string ten_to(int e) { return "10^" + factor(e); }
inline std::string list(const std::vector<int>& v) {
    std::vector<std::string> s;
    for (const int x : v) s.push_back(num(x));
    return join(s, ", ");
}
/// The tolerance when only the exact whole number is right: in a counting problem "one too many" is the typical
/// mistake.
inline double exact(double x) { return 0.3 / std::max(1.0, std::abs(x)); }
/// "1 + 2", "1 + 2 + 3", "1 + ... + 7".
inline std::string one_to(int n) { return n == 2 ? "1 + 2" : n == 3 ? "1 + 2 + 3" : "1 + ... + " + std::to_string(n); }
}  // namespace detail

// ---------------------------------------------------------------- letters, subscripts and decorations

inline Problem neuron_by_hand(Random& rng) {
    using namespace detail;
    const int x1 = pick(rng, 1, 9), x2 = pick(rng, 1, 9), w1 = pick(rng, 2, 6), w2 = -pick(rng, 1, 5),
              b = pick(rng, 1, 20);
    const double z = w1 * x1 + w2 * x2 + b;
    return {f("A neuron calculates z = w₁x₁ + w₂x₂ + b. The inputs are x₁ = {}, x₂ = {}, the weights are w₁ = {}, w₂ = "
              "{}, and b = {}. What is z?",
              x1, x2, w1, num(w2), b),
            z, "",
            f("Two names side by side are multiplied:\n{} · {} + {} · {} + {} = {} − {} + {} = {}", w1, x1, factor(w2),
              x2, b, w1 * x1, -w2 * x2, b, num(z)),
            exact(z)};
}

inline Problem cell_of_a_table(Random& rng) {
    using namespace detail;
    std::vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    rng.shuffle(v);
    const int i = pick(rng, 1, 3), j = pick(rng, 1, 4);
    static const std::vector<std::string> small = {"₀", "₁", "₂", "₃", "₄"};
    const auto cell = [&](int r, int c) { return v[static_cast<std::size_t>((r - 1) * 4 + c - 1)]; };
    std::string table;
    for (int r = 1; r <= 3; ++r)
        table += f("\nrow {}: {}, {}, {}, {}", r, cell(r, 1), cell(r, 2), cell(r, 3), cell(r, 4));
    return {f("The table W has three rows and four columns. What is W{}{}?{}", small[static_cast<std::size_t>(i)],
              small[static_cast<std::size_t>(j)], table),
            static_cast<double>(cell(i, j)), "",
            f("The first index is the row, the second one the column: row {}, column {}. In C++, which counts from 0, "
              "it is W[{}][{}].",
              i, j, i - 1, j - 1)};
}

inline Problem meaning_of_a_mark(Random& rng) {
    switch (rng.below(4)) {
        case 0:
            return {
                "A sketch counts clicks. The text writes f(x) and also f(x) with a hat on the f. What does the hat "
                "say?",
                0,
                "",
                "A hat marks an estimate or a prediction. The same letter without the hat is the true value.",
                0.02,
                {"It is an estimate of f(x), not the true count.", "It is the largest value of f.",
                 "It is the average of all f(x).", "It is f(x) squared."}};
        case 1:
            return {
                "A text about test scores uses s with a small i, and s with a bar on top. What is the one with the "
                "bar?",
                0,
                "",
                "A bar on top of a letter usually marks the average of all its values.",
                0.02,
                {"The average of all scores.", "The best score.", "The number of scores.",
                 "A score that was not counted."}};
        case 2:
            return {"A formula for the size of a cluster ends with \"n with a star = 31\". What is n with a star?",
                    0,
                    "",
                    "A star marks the best or the true value: here the number of servers with the highest throughput.",
                    0.02,
                    {"The best value of n.", "n multiplied by something.", "An estimate of n.", "The average of n."}};
        default:
            return {"The learning rate is called \"eta\" in one repo and \"lr\" in another one. What follows?",
                    0,
                    "",
                    "Before you calculate, every name is replaced by its number. The same number at the same place "
                    "gives the same result, whatever the name was.",
                    0.02,
                    {"Nothing: a name stands for a number, and renaming it everywhere changes no result.",
                     "The two formulas give different results.", "eta is more exact than lr.",
                     "Greek letters are always learned by the model."}};
    }
}

// ---------------------------------------------------------------- sums and products

inline Problem sum_from_to(Random& rng) {
    using namespace detail;
    const int a = pick(rng, 1, 4), n = pick(rng, 3, 5), c = pick(rng, 2, 7), d = pick(rng, 1, 9), last = a + n - 1;
    std::vector<int> terms;
    int s = 0;
    for (int i = a; i <= last; ++i) {
        terms.push_back(c * i + d);
        s += terms.back();
    }
    return {f("What is Σ ({}i + {}), the sum for i from {} to {}?", c, d, a, last), static_cast<double>(s), "",
            f("i = {} is the first round and i = {} the last one, both included: {} rounds.\nThe terms are {}. "
              "Together: {}",
              a, last, n, list(terms), s),
            exact(s)};
}

inline Problem masked_average(Random& rng) {
    using namespace detail;
    const int a = pick(rng, 30, 90), b = pick(rng, 30, 90), p = pick(rng, 1, 9), q = pick(rng, 1, 9),
              r = pick(rng, 1, 9);
    const double x = (p + q + r) / 30.0;
    return {f("Five characters have the losses {:.1f}, {:.1f}, {:.1f}, {:.1f}, {:.1f}. The mask m is 0, 0, 1, 1, 1. "
              "What is L = (sum of m·loss) / (sum of m)?",
              a / 10.0, b / 10.0, p / 10.0, q / 10.0, r / 10.0),
            x, "",
            f("The zeros switch the first two characters off.\nAbove the line: {:.1f} + {:.1f} + {:.1f} = {:.1f}. "
              "Below the line: 0 + 0 + 1 + 1 + 1 = 3.\nL = {:.1f} / 3 = {:.4g}",
              p / 10.0, q / 10.0, r / 10.0, (p + q + r) / 10.0, (p + q + r) / 10.0, x)};
}

inline Problem nested_sum(Random& rng) {
    using namespace detail;
    const int m = pick(rng, 2, 6), n = pick(rng, 2, 9);
    const int si = m * (m + 1) / 2, sj = n * (n + 1) / 2;
    return {f("What is Σ Σ i·j, if i runs from 1 to {} in the first sum and j from 1 to {} in the second one?", m, n),
            static_cast<double>(si * sj), "",
            f("In the inner loop i is a common factor and may go outside: i · ({}) = i · {}.\nThen {} is a common "
              "factor of the outer loop: ({}) · {} = {} · {} = {}",
              one_to(n), sj, sj, one_to(m), sj, si, sj, si * sj),
            exact(si * sj)};
}

inline Problem chain_of_services(Random& rng) {
    using namespace detail;
    const int a = pick(rng, 90, 99), b = pick(rng, 90, 99), c = pick(rng, 90, 99);
    const double x = a * b * c / 1e4;
    return {f("Three services stand in a chain and fail independently. They are up {}%, {}% and {}% of the time. How "
              "many percent of the time is the whole chain up? (It is the product of the three. One digit after the "
              "point is enough.)",
              a, b, c),
            x, "%",
            f("{:.2f} · {:.2f} · {:.2f} = {:.4f}, that is {:.4g}%.\nThe loop for a product starts at 1, not at 0.",
              a / 100.0, b / 100.0, c / 100.0, x / 100, x),
            0.002};  // 100 minus the three losses is close, but not the product
}

inline Problem backlog_growth(Random& rng) {
    using namespace detail;
    const int lambda = pick(rng, 4, 12) * 100, mu = lambda * 2 + pick(rng, 1, 9) * lambda / 10;
    std::vector<int> own = {pick(rng, 3, 4), 3, pick(rng, 1, 2), 2, 1}, extra;
    rng.shuffle(own);
    int growth = 0;
    for (const int n : own) {
        extra.push_back(std::max(0, lambda * n - mu));
        growth += extra.back();
    }
    return {f("Five consumers own n = {} partitions. Each partition brings {} messages per second, and a consumer can "
              "process {} per second. The backlog grows by the sum over all consumers of max(0, {}·n − {}). "
              "How many messages per second is that?",
              list(own), lambda, mu, lambda, mu),
            static_cast<double>(growth), "messages",
            f("The max stands inside of the sum, so every consumer is cut at 0 first:\n{}\nTogether: {}. Consumers "
              "with time to spare do not help the others.",
              list(extra), growth)};
}

// ---------------------------------------------------------------- sets and intervals

inline Problem how_many_whole_numbers(Random& rng) {
    using namespace detail;
    const int a = pick(rng, 1, 60), len = pick(rng, 3, 90), kind = pick(rng, 0, 3), b = a + len;
    const bool lo = kind < 2, hi = kind % 2 == 1;
    const int count = len - 1 + lo + hi;
    return {f("How many whole numbers are in the interval {}{}, {}{}?", lo ? "[" : "(", a, b, hi ? "]" : ")"),
            static_cast<double>(count), "",
            f("[{}, {}) has {} − {} = {} whole numbers.\nHere {} is {} and {} is {}, so the count is {}.", a, b, b, a,
              len, a, lo ? "included" : "left out", b, hi ? "included" : "left out", count),
            exact(count)};
}

inline Problem owner_of_a_key(Random& rng) {
    using namespace detail;
    const int c1 = pick(rng, 1, 9) * 100, c2 = c1 + pick(rng, 1, 9) * 100, c3 = c2 + pick(rng, 1, 9) * 100;
    const int which = pick(rng, 0, 5);
    const std::vector<int> keys = {0, c1 - 1, c1, c2 - 1, c2, c3 - 1};
    const int key = keys[static_cast<std::size_t>(which)], owner = which / 2 + 1;
    return {f("Partition 1 holds the keys [0, {}), partition 2 holds [{}, {}), partition 3 holds [{}, {}). Which "
              "partition holds the key {}?",
              c1, c1, c2, c2, c3, key),
            static_cast<double>(owner), "",
            f("The square bracket keeps the start, the round bracket leaves the end out.\nSo {} is in partition {}, "
              "and in no other one.",
              key, owner)};
}

// ---------------------------------------------------------------- max, min and argmax

inline Problem place_of_the_winner(Random& rng) {
    using namespace detail;
    std::vector<int> v = {-9, -8, -7, -6, -5, -4, -3, -2, -1};
    rng.shuffle(v);
    v.resize(5);
    const int t = pick(rng, 2, 5);
    const auto it = std::max_element(v.begin(), v.end());
    const auto at = static_cast<int>(it - v.begin()) + 1;
    return {f("A model gives five answers the scores {}. All scores are then divided by the temperature {}. What is "
              "the argmax now? (Count the places from 1.)",
              list(v), t),
            static_cast<double>(at), "",
            f("The max is {} and stands at place {}. The argmax asks for the place.\nDividing all scores by the same "
              "positive number keeps their order, so the place stays {}.",
              num(*it), at, at)};
}

inline Problem newest_visible_version(Random& rng) {
    using namespace detail;
    std::vector<int> v;
    int at = pick(rng, 3, 15);
    for (int i = 0; i < 5; ++i) {
        v.push_back(at);
        at += pick(rng, 2, 14);
    }
    const std::size_t k = static_cast<std::size_t>(pick(rng, 0, 3));
    const int snapshot = pick(rng, v[k], v[k + 1] - 1);
    return {f("A row was written at the times {}. A transaction reads the version max(v), taken over all v with v ≤ "
              "{}. Which one is that?",
              list(v), snapshot),
            static_cast<double>(v[k]), "",
            f("The condition below the sign filters first: only versions up to {} are allowed.\nThe largest of them is "
              "{}. (With ≤, a version written exactly at {} is also allowed.)",
              snapshot, v[k], snapshot),
            exact(v[k])};
}

inline Problem last_of_all(Random& rng) {
    using namespace detail;
    std::vector<int> t;
    for (int i = 0; i < 6; ++i) t.push_back(pick(rng, 5, 60) * 10);
    const int a = std::max(t[0], t[1]), b = std::max(t[2], t[3]), c = std::max(t[4], t[5]), all = std::max({a, b, c});
    return {f("A page uses three connections. The files on them are complete after ({}, {}), ({}, {}) and ({}, {}) ms. "
              "After how many ms is the whole page complete?",
              t[0], t[1], t[2], t[3], t[4], t[5]),
            static_cast<double>(all), "ms",
            f("Each connection is ready when its last file is: {}, {} and {} ms.\nThe page is ready when the last "
              "connection is: max = {} ms. This is the max of all six numbers, however they are grouped.",
              a, b, c, all),
            exact(all)};
}

// ---------------------------------------------------------------- approximately, much less, proportional

inline Problem leave_out_the_small_part(Random& rng) {
    using namespace detail;
    const int b = pick(rng, 2, 40) * 50, ratio = pick(rng, 5, 40);  // above 50, a / b would also count as right
    const double a = b / static_cast<double>(ratio), x = 100 * a / (a + b);
    return {f("A formula contains a + b with b = {}, and a is {} times smaller than b. You leave a out. How many "
              "percent of the exact value are missing?",
              b, ratio),
            x, "%",
            f("The missing part is a, as a share of a + b. Only the ratio counts, so take a = 1 and b = {}:\n1 / {} = "
              "{:.4g}%. This is always a little less than a / b = 1/{} = {:.4g}%.",
              ratio, ratio + 1, x, ratio, 100.0 / ratio)};
}

inline Problem half_the_effect(Random& rng) {
    using namespace detail;
    const int n = pick(rng, 2, 27) * 10, k = pick(rng, 2, 6);
    const double x = static_cast<double>(n) * k * k;
    return {f("The number of users that an experiment needs is proportional to 1/δ², where δ is the smallest effect "
              "you can see. {:,} users are enough for a certain effect. How many do you need for an effect that is {} "
              "times smaller?",
              n, k),
            x, "users",
            f("δ is divided by {}, so 1/δ² is multiplied by {}² = {}.\n{:,} · {} = {:,.0f}. The unknown constant "
              "cancels when you compare two cases.",
              k, k, k * k, n, k * k, x)};
}

inline Problem shares_of_a_total(Random& rng) {
    using namespace detail;
    const int a = pick(rng, 1, 12), b = pick(rng, 1, 12), c = pick(rng, 1, 12), sum = a + b + c;
    const double x = a / static_cast<double>(sum);
    return {f("Three servers get requests in proportion to their weights {}, {} and {}. What share of all requests "
              "does the first server get? (0.25 and 25% are both fine.)",
              a, b, c),
            x, "",
            f("The shares must add up to 1, so divide each weight by the total {} + {} + {} = {}:\n{} / {} = {:.4g}", a,
              b, c, sum, a, sum, x)};
}

// ---------------------------------------------------------------- percent and percentage points

inline Problem misses_after_a_change(Random& rng) {
    using namespace detail;
    const int miss0 = pick(rng, 2, 25), step = pick(rng, 1, miss0 == 2 ? 1 : std::min(miss0 - 1, 8));
    const bool up = rng.below(2) == 0;
    const int miss1 = up ? miss0 - step : miss0 + step;
    const double x = 100.0 * std::abs(miss1 - miss0) / miss0;
    return {f("The hit ratio of a cache {} from {}% to {}%. The traffic stays the same. By how many percent does the "
              "number of misses {}?",
              up ? "rises" : "falls", 100 - miss0, 100 - miss1, up ? "fall" : "rise"),
            x, "%",
            f("Look at the misses: they go from {}% to {}% of the traffic.\nThe change of {} point{} is taken from the "
              "old value {}: {} / {} = {:.4g}%",
              miss0, miss1, step, step == 1 ? "" : "s", miss0, step, miss0, x)};
}

inline Problem undo_a_fall(Random& rng) {
    using namespace detail;
    const int fall = pick(rng, 5, 95);
    const double left = 1 - fall / 100.0, x = 100 * (1 / left - 1);
    return {f("The traffic falls by {}%. By how many percent must it rise to reach the old value again?", fall), x, "%",
            f("After the fall {:.2f} of the old value is left. To go back you need the factor 1 / {:.2f} = "
              "{:.4g},\nand that is a rise of {:.4g}%. The rise is taken from the smaller value.",
              left, left, 1 / left, x)};
}

inline Problem share_of_a_share(Random& rng) {
    using namespace detail;
    const int a = pick(rng, 2, 40), b = pick(rng, 1, 30);
    const double x = a * b / 100.0;
    return {f("{}% of all requests go to a new version. {}% of the requests to the new version fail. How many percent "
              "of ALL requests fail because of it?",
              a, b),
            x, "%",
            f("\"Of\" means times: {:.2f} · {:.2f} = {:.4g}, that is {:.4g}%.\nWith counts: of 10,000 requests, {:,} "
              "go to the new version, and {:,.0f} of them fail.",
              a / 100.0, b / 100.0, x / 100, x, a * 100, x * 100)};
}

inline Problem chain_of_changes(Random& rng) {
    using namespace detail;
    const int start = pick(rng, 2, 40) * 10, up = pick(rng, 1, 10) * 10, down = pick(rng, 1, 8) * 10;
    const double x = start * (1 + up / 100.0) * (1 - down / 100.0);
    return {f("A bill of {} dollars rises by {}% and then falls by {}%. How many dollars is it now?", start, up, down),
            x, "dollars",
            f("Every change is a factor, taken from the value before it:\n{} · {:g} · {:g} = {:.6g}. (Adding {} − {} "
              "percent would be wrong.)",
              start, 1 + up / 100.0, 1 - down / 100.0, x, up, down),
            0.005};  // +10% and −10%: "unchanged" is only 1% off
}

// ---------------------------------------------------------------- powers of ten and powers of two

inline Problem copy_time(Random& rng) {
    using namespace detail;
    const int tb = pick(rng, 1, 9), mb = pick(rng, 1, 5) * 100;
    const double x = tb * 1e12 / (mb * 1e6) / 3600;
    return {f("{} TB must be copied at {} MB per second. How many hours does that take?", tb, mb), x, "hours",
            f("{} TB = {} · 10^12 bytes, {} MB = {} · 10^8 bytes.\n{} / {} = {:.4g} and 12 − 8 = 4, so {:.4g} · 10^4 = "
              "{:,.0f} seconds. Divide by 3,600: {:.4g} hours",
              tb, tb, mb, mb / 100, tb, mb / 100, tb / (mb / 100.0), tb / (mb / 100.0), x * 3600, x)};
}

inline Problem decimal_or_binary(Random& rng) {
    using namespace detail;
    const int which = pick(rng, 0, 2), n = pick(rng, 1, 64);
    const std::vector<std::string> dec = {"GB", "TB", "PB"}, bin = {"GiB", "TiB", "PiB"};
    const int k = which + 3;
    const double x = n * std::pow(10, 3 * k) / std::pow(2, 10 * k);
    const auto w = static_cast<std::size_t>(which);
    return {f("A disk has {} {} (powers of ten). How many {} (powers of two) is that?", n, dec[w], bin[w]), x, bin[w],
            f("{} · 10^{} / 2^{} = {:.4g}.\nOne {} is larger than one {} by the factor 1.024^{} = {:.4g}, so you get "
              "fewer of them.",
              n, 3 * k, 10 * k, x, bin[w], dec[w], k, std::pow(1.024, k)),
            0.005};
}

inline Problem multiply_powers(Random& rng) {
    using namespace detail;
    const int m = pick(rng, 1, 9), a = pick(rng, 6, 10), p = pick(rng, 1, 9), b = -pick(rng, 8, 12);
    const double x = m * p * std::pow(10, a + b);
    return {f("A system stores {} · {} objects. Each one is lost with a probability of {} · {} per year. How many "
              "objects are lost per year on average? (1e-4 and 0.0001 are both fine.)",
              m, ten_to(a), p, ten_to(b)),
            x, "",
            f("Multiply the front numbers and add the exponents:\n{} · {} = {} and {} + {} = {}, so {} · {} = {:g}", m,
              p, m * p, a, factor(b), num(a + b), m * p, ten_to(a + b), x)};
}

/// Mixed on purpose: a short session of this module alone still visits every lesson.
inline std::vector<review::Kind> problems() {
    return {{"notation#percent-and-percentage-points", "misses-after-a-change", misses_after_a_change},
            {"notation#sums-and-products", "masked-average", masked_average},
            {"notation#powers-of-ten-and-powers-of-two", "copy-time", copy_time},
            {"notation#sets-and-intervals", "owner-of-a-key", owner_of_a_key},
            {"notation#max-min-and-argmax", "place-of-the-winner", place_of_the_winner},
            {"notation#approximately-much-less-proportional", "half-the-effect", half_the_effect},
            {"notation#letters-subscripts-and-decorations", "neuron-by-hand", neuron_by_hand},
            {"notation#sums-and-products", "backlog-growth", backlog_growth},
            {"notation#percent-and-percentage-points", "undo-a-fall", undo_a_fall},
            {"notation#sets-and-intervals", "how-many-whole-numbers", how_many_whole_numbers},
            {"notation#letters-subscripts-and-decorations", "meaning-of-a-mark", meaning_of_a_mark},
            {"notation#max-min-and-argmax", "newest-visible-version", newest_visible_version},
            {"notation#sums-and-products", "sum-from-to", sum_from_to},
            {"notation#approximately-much-less-proportional", "shares-of-a-total", shares_of_a_total},
            {"notation#powers-of-ten-and-powers-of-two", "multiply-powers", multiply_powers},
            {"notation#percent-and-percentage-points", "chain-of-changes", chain_of_changes},
            {"notation#letters-subscripts-and-decorations", "cell-of-a-table", cell_of_a_table},
            {"notation#max-min-and-argmax", "last-of-all", last_of_all},
            {"notation#sums-and-products", "nested-sum", nested_sum},
            {"notation#approximately-much-less-proportional", "leave-out-the-small-part", leave_out_the_small_part},
            {"notation#powers-of-ten-and-powers-of-two", "decimal-or-binary", decimal_or_binary},
            {"notation#percent-and-percentage-points", "share-of-a-share", share_of_a_share},
            {"notation#sums-and-products", "chain-of-services", chain_of_services}};
}

}  // namespace notation
