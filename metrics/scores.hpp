#pragma once
/// @file
/// The formulas of this module as small C++ functions. The programs, the pictures and the practice
/// problems use them, and metrics_check.cpp compares each one with a slower way that is easy to
/// believe.
///
/// In every function `truth` holds 1 for yes (fraud, relevant, right) and 0 for no, and a higher
/// score means "more likely yes".

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "common/text.hpp"

namespace metrics {

using Values = std::vector<double>;
using Labels = std::vector<int>;

/// The ten payments of the first three lessons, from the highest score to the lowest.
inline const Values PAYMENT_SCORES = {0.95, 0.90, 0.80, 0.70, 0.65, 0.35, 0.30, 0.20, 0.10, 0.05};
inline const Labels PAYMENT_IS_FRAUD = {1, 1, 0, 1, 0, 0, 0, 1, 0, 0};
/// What a mistake costs in dollars. The shop buys the goods for 48 and sells them for 60. A missed
/// fraud costs the goods and a fee of 15, a good sale that is blocked costs the profit.
inline constexpr double MISS_COSTS = 48 + 15, BLOCK_COSTS = 60 - 48;

// ---------------------------------------------------------------- precision and recall

/// The four groups of a yes/no decision. A share of an empty group is 0/0, so it becomes NaN.
struct Groups {
    double tp = 0;  ///< flagged, and rightly so
    double fp = 0;  ///< flagged by mistake: a false alarm
    double fn = 0;  ///< not flagged by mistake: a miss
    double tn = 0;  ///< not flagged, and rightly so
    double flagged() const { return tp + fp; }
    double precision() const { return tp / (tp + fp); }
    double recall() const { return tp / (tp + fn); }
    double false_alarm_rate() const { return fp / (fp + tn); }
    double accuracy() const { return (tp + tn) / (tp + fp + fn + tn); }
    double f1() const { return 2 * tp / (2 * tp + fp + fn); }
    double cost(double per_miss, double per_false_alarm) const { return fn * per_miss + fp * per_false_alarm; }
};

/// Flag everything with a score of at least `threshold`, and count.
inline Groups groups_at(const Values& scores, const Labels& truth, double threshold) {
    Groups g;
    for (std::size_t i = 0; i < scores.size(); ++i) {
        const bool flag = scores[i] >= threshold;
        if (truth[i])
            ++(flag ? g.tp : g.fn);
        else
            ++(flag ? g.fp : g.tn);
    }
    return g;
}

// ---------------------------------------------------------------- thresholds, ROC and AUC

/// One point of the ROC curve: the share of false alarms (to the right) and the share of hits (up).
struct Corner {
    double false_alarms = 0, hits = 0;
};

/// Lower the threshold past one score after the other. Equal scores are passed together, so a tie
/// between a yes and a no becomes a sloping step.
inline std::vector<Corner> roc(const Values& scores, const Labels& truth) {
    std::vector<std::size_t> order(scores.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return scores[a] > scores[b]; });
    const double yes = std::accumulate(truth.begin(), truth.end(), 0.0), no = static_cast<double>(truth.size()) - yes;
    std::vector<Corner> path = {{0, 0}};
    double up = 0, right = 0;
    for (std::size_t i = 0; i < order.size();) {
        const double score = scores[order[i]];
        for (; i < order.size() && scores[order[i]] == score; ++i) ++(truth[order[i]] ? up : right);
        path.push_back({right / no, up / yes});
    }
    return path;
}
/// Area under a path of straight pieces.
inline double area_under(const std::vector<Corner>& path) {
    double area = 0;
    for (std::size_t i = 1; i < path.size(); ++i)
        area += (path[i].false_alarms - path[i - 1].false_alarms) * (path[i].hits + path[i - 1].hits) / 2;
    return area;
}

/// AUC by counting: the share of all pairs (one yes, one no) in which the yes has the higher score.
/// A tie counts half.
inline double auc(const Values& scores, const Labels& truth) {
    double right = 0, pairs = 0;
    for (std::size_t i = 0; i < scores.size(); ++i)
        for (std::size_t j = 0; j < scores.size(); ++j)
            if (truth[i] && !truth[j]) {
                right += scores[i] > scores[j] ? 1 : scores[i] == scores[j] ? 0.5 : 0;
                ++pairs;
            }
    return right / pairs;
}

/// The probability of "yes" from which on it is cheaper to act than to do nothing.
inline double break_even(double cost_of_false_alarm, double cost_of_miss) {
    return cost_of_false_alarm / (cost_of_false_alarm + cost_of_miss);
}

// ---------------------------------------------------------------- calibration

/// All predictions with similar scores: how many, their average score, and the share of yes.
struct Bin {
    double n = 0, score = 0, share = 0;
};
/// Cut 0 to 1 into `bins` intervals of equal width.
inline std::vector<Bin> reliability(const Values& scores, const Labels& truth, int bins) {
    std::vector<Bin> out(static_cast<std::size_t>(bins));
    for (std::size_t i = 0; i < scores.size(); ++i) {
        Bin& b = out[static_cast<std::size_t>(std::min(static_cast<int>(scores[i] * bins), bins - 1))];
        ++b.n;
        b.score += scores[i];
        b.share += truth[i];
    }
    for (Bin& b : out)
        if (b.n > 0) {
            b.score /= b.n;
            b.share /= b.n;
        }
    return out;
}
/// Expected calibration error: the gap of each bin, weighted by its size.
inline double calibration_error(const Values& scores, const Labels& truth, int bins) {
    double e = 0;
    for (const Bin& b : reliability(scores, truth, bins))
        e += b.n / static_cast<double>(scores.size()) * std::abs(b.share - b.score);
    return e;
}
/// Average squared distance between the probability and what happened (1 or 0).
inline double brier(const Values& scores, const Labels& truth) {
    double e = 0;
    for (std::size_t i = 0; i < scores.size(); ++i) e += (scores[i] - truth[i]) * (scores[i] - truth[i]);
    return e / static_cast<double>(scores.size());
}

/// A stair of a rising staircase: n neighbours that share one value.
struct Stair {
    double value = 0, n = 0;
};
/// Pool adjacent violators: whenever a stair is lower than the one before it, melt the two into
/// their average. `labels` are sorted by score, the lowest first.
inline std::vector<Stair> rising_stairs(const std::vector<Stair>& labels) {
    std::vector<Stair> out;
    for (Stair s : labels) {
        while (!out.empty() && out.back().value > s.value) {
            const Stair before = out.back();
            out.pop_back();
            s = {(before.value * before.n + s.value * s.n) / (before.n + s.n), before.n + s.n};
        }
        out.push_back(s);
    }
    return out;
}
/// Isotonic regression: the new score of every item. The order is kept, only the numbers change.
inline Values isotonic(const Values& scores, const Labels& truth) {
    std::map<double, Stair> by_score;  // items with the same score must get the same value
    for (std::size_t i = 0; i < scores.size(); ++i) {
        Stair& s = by_score[scores[i]];
        s.value = (s.value * s.n + truth[i]) / (s.n + 1);
        ++s.n;
    }
    std::vector<Stair> labels;
    for (const auto& [score, s] : by_score) labels.push_back(s);
    std::map<double, double> repaired;
    auto next = by_score.begin();
    for (const Stair& s : rising_stairs(labels))
        for (double left = s.n; left > 0.5; ++next) {
            repaired[next->first] = s.value;
            left -= next->second.n;
        }
    Values out;
    for (const double x : scores) out.push_back(repaired[x]);
    return out;
}

// ---------------------------------------------------------------- ranking

/// How much a result counts at position 1, 2, 3, ...: 1, 0.63, 0.5, 0.43, ...
inline double position_weight(std::size_t position) { return 1 / std::log2(static_cast<double>(position) + 1); }

/// Discounted cumulative gain of the first k results. `gains` lists how useful each result is, from
/// the top of the list.
inline double dcg(const Values& gains, std::size_t k) {
    double sum = 0;
    for (std::size_t i = 0; i < std::min(k, gains.size()); ++i) sum += gains[i] * position_weight(i + 1);
    return sum;
}
/// DCG divided by the DCG of the best possible list. `missing` are the useful things that the search
/// did not return at all.
inline double ndcg(const Values& gains, const Values& missing, std::size_t k) {
    Values best = gains;
    best.insert(best.end(), missing.begin(), missing.end());
    std::sort(best.begin(), best.end(), std::greater<>());
    return dcg(gains, k) / dcg(best, k);
}
/// 1 / position of the first useful result, 0 if there is none.
inline double reciprocal_rank(const Values& gains) {
    for (std::size_t i = 0; i < gains.size(); ++i)
        if (gains[i] > 0) return 1 / static_cast<double>(i + 1);
    return 0;
}
inline double useful_in_top(const Values& gains, std::size_t k) {
    return static_cast<double>(std::count_if(gains.begin(),
                                             gains.begin() + static_cast<std::ptrdiff_t>(std::min(k, gains.size())),
                                             [](double g) { return g > 0; }));
}

/// Reciprocal rank fusion: merge several lists by their positions only. The best result comes first.
inline std::vector<std::pair<std::string, double>> fuse(const std::vector<std::vector<std::string>>& lists,
                                                        double constant = 60) {
    std::vector<std::pair<std::string, double>> out;
    for (const auto& list : lists)
        for (std::size_t i = 0; i < list.size(); ++i) {
            auto at = std::find_if(out.begin(), out.end(), [&](const auto& r) { return r.first == list[i]; });
            if (at == out.end()) at = out.insert(out.end(), {list[i], 0.0});
            at->second += 1 / (constant + static_cast<double>(i + 1));
        }
    std::stable_sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    return out;
}

// ---------------------------------------------------------------- answers and texts

/// Lower case, no punctuation, no "a", "an" and "the": the cleaning rule of the SQuAD test.
inline std::vector<std::string> clean_words(const std::string& text) {
    std::string kept;
    for (const char c : lab::lower(text))
        if (!std::ispunct(static_cast<unsigned char>(c))) kept += c;
    std::vector<std::string> words = lab::split(kept);
    std::erase_if(words, [](const std::string& w) { return w == "a" || w == "an" || w == "the"; });
    return words;
}
/// F1 of the words of an answer: which share of them is right, and which share of the right words is
/// there? A word that occurs twice in both texts is shared twice.
inline double word_f1(const std::string& answer, const std::string& right) {
    const std::vector<std::string> a = clean_words(answer), b = clean_words(right);
    if (a.empty() || b.empty()) return a == b ? 1 : 0;
    std::map<std::string, int> left;
    for (const std::string& w : b) ++left[w];
    double shared = 0;
    for (const std::string& w : a)
        if (left[w] > 0) {
            --left[w];
            ++shared;
        }
    return 2 * shared / static_cast<double>(a.size() + b.size());
}
/// Smallest number of single characters to insert, delete or replace until a becomes b.
inline int edit_distance(const std::string& a, const std::string& b) {
    std::vector<int> row(b.size() + 1);
    std::iota(row.begin(), row.end(), 0);  // from "" to the first j characters of b: j insertions
    for (std::size_t i = 1; i <= a.size(); ++i) {
        int diagonal = row[0];
        row[0] = static_cast<int>(i);
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const int replace = diagonal + (a[i - 1] != b[j - 1]);
            diagonal = row[j];
            row[j] = std::min({replace, row[j] + 1, row[j - 1] + 1});
        }
    }
    return row[b.size()];
}
/// Share of the n-character pieces of a text that already occurred before: near 0 for normal text,
/// near 1 for a text that runs in circles.
inline double repetition(const std::string& text, std::size_t n = 4) {
    if (text.size() < n) return 0;
    std::set<std::string> distinct;
    const std::size_t total = text.size() - n + 1;
    for (std::size_t i = 0; i < total; ++i) distinct.insert(text.substr(i, n));
    return 1 - static_cast<double>(distinct.size()) / static_cast<double>(total);
}

/// How often two raters agree, and how often they would agree by luck.
struct Agreement {
    double seen = 0, by_luck = 0;
    double kappa() const { return (seen - by_luck) / (1 - by_luck); }
};
/// table[i][j]: how many items the first rater put into class i and the second into class j.
inline Agreement agreement(const std::vector<Values>& table) {
    double total = 0;
    for (const Values& row : table) total += std::accumulate(row.begin(), row.end(), 0.0);
    Agreement a;
    for (std::size_t c = 0; c < table.size(); ++c) {
        double column = 0;
        for (const Values& row : table) column += row[c];
        a.seen += table[c][c] / total;
        a.by_luck += std::accumulate(table[c].begin(), table[c].end(), 0.0) / total * column / total;
    }
    return a;
}

// ---------------------------------------------------------------- honest tests

/// A model that can store `numbers` averages: cut the points into that many equal groups and predict
/// the average of the group. One number is too simple, one number per point learns everything by heart.
inline Values group_averages(const Values& measured, std::size_t numbers) {
    const std::size_t size = measured.size() / numbers;
    Values out(measured.size());
    for (std::size_t from = 0; from < measured.size(); from += size) {
        const double sum = std::accumulate(measured.begin() + static_cast<std::ptrdiff_t>(from),
                                           measured.begin() + static_cast<std::ptrdiff_t>(from + size), 0.0);
        for (std::size_t i = from; i < from + size; ++i) out[i] = sum / static_cast<double>(size);
    }
    return out;
}
/// Average squared difference between predictions and measurements.
inline double squared_error(const Values& predicted, const Values& measured) {
    double e = 0;
    for (std::size_t i = 0; i < predicted.size(); ++i) e += (predicted[i] - measured[i]) * (predicted[i] - measured[i]);
    return e / static_cast<double>(predicted.size());
}

/// Average score of the BEST of several models that all answer a question right with probability p.
/// P(best <= k) = P(one model <= k)^models, and an average is a sum over what is still above k.
inline double score_of_the_best(int models, int questions, double p) {
    double below = 0, sum = 0;
    for (int k = 0; k < questions; ++k) {
        below += std::exp(std::lgamma(questions + 1.0) - std::lgamma(k + 1.0) - std::lgamma(questions - k + 1.0) +
                          k * std::log(p) + (questions - k) * std::log(1 - p));
        sum += 1 - std::pow(std::min(below, 1.0), models);
    }
    return sum / questions;
}

// ---------------------------------------------------------------- ratings

/// Bradley-Terry: the chance that the first player wins, from the difference of the two ratings.
inline double win_chance(double difference) { return 1 / (1 + std::exp(-difference)); }
/// The same on the scale of chess: 400 points are odds of 10 to 1.
inline double elo_chance(double points) { return 1 / (1 + std::pow(10.0, -points / 400)); }

}  // namespace metrics
