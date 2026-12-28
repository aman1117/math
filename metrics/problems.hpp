#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "metrics/scores.hpp"
#include "review/problem.hpp"

namespace metrics {

using namespace lab;
using review::Problem;

// ---------------------------------------------------------------- precision and recall

inline Problem flags_and_misses(Random& rng) {
    const int hits = static_cast<int>(rng.randint(12, 90));
    int wrong, missed;
    do {
        wrong = static_cast<int>(rng.randint(3, 60));
        missed = static_cast<int>(rng.randint(3, 60));
    } while (std::abs(wrong - missed) < 8);  // precision and recall must differ
    const std::string thing = rng.choice(std::vector<std::string>{"spam", "scams", "against the rules"});
    if (rng.below(2) == 0)
        return {f("A filter flags {} messages. {} of them are really {}. It misses {} others that are {} as well. What "
                  "is the precision, in %?",
                  hits + wrong, hits, thing, missed, thing),
                100.0 * hits / (hits + wrong), "%",
                f("Precision looks only at the flags: how many of them are right?\n{} / {} = {:.4g}%\n(The {} misses "
                  "don't matter for it.)",
                  hits, hits + wrong, 100.0 * hits / (hits + wrong), missed)};
    return {f("A filter flags {} messages. {} of them are really {}. It misses {} others that are {} as well. What is "
              "the recall, in %?",
              hits + wrong, hits, thing, missed, thing),
            100.0 * hits / (hits + missed), "%",
            f("Recall looks only at the real cases: {} found and {} missed make {}.\n{} / {} = {:.4g}%\n(The {} false "
              "alarms don't matter for it.)",
              hits, missed, hits + missed, hits, hits + missed, 100.0 * hits / (hits + missed), wrong)};
}

/// F1 is close to the plain average of precision and recall if the two are close. These problems need a clear
/// difference.
inline bool far_apart(int flags, int real) { return std::max(flags, real) >= 1.6 * std::min(flags, real); }

inline Problem one_number_for_both(Random& rng) {
    int hits, wrong, missed;
    do {
        hits = static_cast<int>(rng.randint(5, 40));
        wrong = static_cast<int>(rng.randint(2, 60));
        missed = static_cast<int>(rng.randint(2, 60));
    } while (!far_apart(hits + wrong, hits + missed));
    const double x = 2.0 * hits / (2 * hits + wrong + missed);
    return {f("An agent should have called {} tools in total. It made {} calls, and {} of them were right. What is F1?",
              hits + missed, hits + wrong, hits),
            x, "",
            f("Precision {} / {} = {:.3f}, recall {} / {} = {:.3f}.\nF1 = 2 × right calls / (all calls + needed calls) "
              "= {} / ({} + {}) = {:.4g}\n(The same as 2·P·R / (P + R).)",
              hits, hits + wrong, hits / static_cast<double>(hits + wrong), hits, hits + missed,
              hits / static_cast<double>(hits + missed), 2 * hits, hits + wrong, hits + missed, x)};
}

inline Problem alerts_per_month(Random& rng) {
    const int real = static_cast<int>(rng.randint(4, 40)) * 10, recall = static_cast<int>(rng.randint(8, 19)) * 5,
              precision = static_cast<int>(rng.randint(2, 18)) * 5;
    const double x = static_cast<double>(real) * recall / precision;
    return {f("There are {} real incidents per month. The alert finds {}% of them, and {}% of its alarms are real. How "
              "often does it ring per month?",
              real, recall, precision),
            x, "alarms",
            f("Real alarms: {}% of {} = {:g}. These are {}% of all alarms.\n{:g} / {:g} = {:.4g} alarms.\n(precision · "
              "alarms = recall · real incidents: both sides count the hits.)",
              recall, real, real * recall / 100.0, precision, real * recall / 100.0, precision / 100.0, x)};
}

// ---------------------------------------------------------------- thresholds, ROC and AUC

inline Problem threshold_from_prices(Random& rng) {
    int alarm, miss;
    do {
        alarm = static_cast<int>(rng.randint(2, 40));
        miss = static_cast<int>(rng.randint(10, 200));
    } while (alarm * 15 < miss);  // otherwise the wrong formula alarm / miss gives nearly the same
    const double x = 100 * break_even(alarm, miss);
    return {f("A blocked good customer costs {} dollars, a missed fraud costs {} dollars. From which probability of "
              "fraud on should you block, in %?",
              alarm, miss),
            x, "%",
            f("Allow a payment with probability p: you lose p × {} on average. Block it: (1 − p) × {}.\nBlocking is "
              "cheaper if p is above {} / ({} + {}) = {:.4g}%",
              miss, alarm, alarm, alarm, miss, x)};
}

inline Problem pairs_in_order(Random& rng) {
    std::vector<int> truth = {1, 1, 1, 0, 0, 0};
    const int more = static_cast<int>(rng.below(3));
    truth.insert(truth.end(), static_cast<std::size_t>(more), 0);
    rng.shuffle(truth);
    Values scores;
    std::string order, steps;
    int right = 0, below = 0, good = 0;
    for (std::size_t i = 0; i < truth.size(); ++i) {
        scores.push_back(1 - static_cast<double>(i) / 10);
        order += truth[i] ? " fraud" : " good";
        good += !truth[i];
    }
    for (std::size_t i = truth.size(); i-- > 0;) {
        if (truth[i]) {
            right += below;
            steps = f("{}", below) + (steps.empty() ? "" : " + ") + steps;
        } else
            ++below;
    }
    const double x = auc(scores, truth);
    return {f("A model sorts {} payments, the highest score first:{}. What is its AUC?", truth.size(), order), x, "",
            f("There are 3 × {} = {} pairs of a fraud and a good payment.\nFor each fraud, count the good payments "
              "that stand below it: {} = {}.\n{} / {} = {:.4g}",
              good, 3 * good, steps, right, right, 3 * good, x)};
}

inline Problem what_the_auc_sees(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {"You divide all scores of a fraud model by 10. What happens to the AUC?",
                0,
                "",
                "AUC depends only on the order of the scores, and the order is the same. But a fixed threshold such as "
                "0.16 no longer means the same.",
                0.02,
                {"It stays the same.", "It becomes ten times smaller.", "It becomes 0.5.",
                 "It rises, because the model is less sure of itself."}};
    if (choice == 1)
        return {
            "Fraud becomes ten times rarer, but the fraud cases and the good payments look the same as before. The "
            "threshold stays. Which number changes?",
            0,
            "",
            "Recall, the false alarm rate and AUC compare shares inside the group of the frauds and inside the group "
            "of the good payments. Precision mixes the two groups, so it falls.",
            0.02,
            {"Precision", "Recall", "The false alarm rate", "AUC"}};
    return {"You lower the threshold of a detector. What can NOT happen?",
            0,
            "",
            "A lower threshold only adds flags. So hits and false alarms can only grow. Precision can go up or down, "
            "because its denominator grows as well.",
            0.02,
            {"Recall falls.", "Precision falls.", "Precision rises.", "The false alarm rate rises."}};
}

// ---------------------------------------------------------------- calibration

inline Problem gaps_of_three_groups(Random& rng) {
    const std::vector<int> said = {20, 50, 90};
    std::vector<int> size(3), happened(3);
    double sum, n, plain;
    std::string terms;
    do {
        sum = n = plain = 0;
        terms.clear();
        for (std::size_t i = 0; i < 3; ++i) {
            size[i] = static_cast<int>(rng.randint(1, 5)) * 10;
            int gap = static_cast<int>(rng.randint(1, 3)) * 10;
            if (said[i] + gap > 100 || rng.below(2) == 0) gap = -gap;
            if (said[i] + gap < 0) gap = -gap;
            happened[i] = said[i] + gap;
            sum += size[i] * std::abs(gap) / 100.0;
            n += size[i];
            plain += std::abs(gap) / 300.0;
            terms += (i ? " + " : "") + f("{} × {:.2f}", size[i], std::abs(gap) / 100.0);
        }
    } while (std::abs(plain - sum / n) < 0.05 * sum / n);  // the sizes of the groups must matter
    const double x = sum / n;
    return {f("A model made {} predictions around 20% ({}% came true), {} around 50% ({}% came true) and {} around 90% "
              "({}% came true). What is its expected calibration error?",
              size[0], happened[0], size[1], happened[1], size[2], happened[2]),
            x, "", f("Weight the gap of each group by its size:\n({}) / {:g} = {:.4g}", terms, n, x)};
}

inline Problem brier_of_four(Random& rng) {
    Values said;
    Labels happened;
    std::string list, squares;
    for (int i = 0; i < 4; ++i) {
        said.push_back(static_cast<double>(rng.randint(1, 9)) / 10);
        happened.push_back(rng.random() < said.back());
        const double d = said.back() - happened.back();
        list += (i ? ", " : "") + f("{:.1f} ({})", said.back(), happened.back() ? "yes" : "no");
        squares += (i ? " + " : "") + f("{:.2f}", d * d);
    }
    const double x = brier(said, happened);
    return {f("A model gave these probabilities, and this is what happened: {}. What is the Brier score?", list), x, "",
            f("Squared distance to 1 for \"yes\" and to 0 for \"no\":\n({}) / 4 = {:.4g}", squares, x)};
}

inline Problem melt_the_stairs(Random& rng) {
    while (true) {  // draw again until something has to be melted
        std::vector<Stair> labels;
        std::string row;
        for (int i = 0; i < 7; ++i) {
            labels.push_back({static_cast<double>(rng.below(2)), 1});
            row += (i ? ", " : "") + f("{:g}", labels.back().value);
        }
        const std::vector<Stair> stairs = rising_stairs(labels);
        std::size_t widest = 0;
        for (std::size_t i = 0; i < stairs.size(); ++i)
            if (stairs[i].n > stairs[widest].n && stairs[i].value > 0 && stairs[i].value < 1) widest = i;
        const Stair s = stairs[widest];
        if (s.value <= 0 || s.value >= 1) continue;
        int from = 1;
        for (std::size_t i = 0; i < widest; ++i) from += static_cast<int>(stairs[i].n);
        std::string result;
        for (const Stair& t : stairs)
            for (int k = 0; k < static_cast<int>(t.n + 0.5); ++k)
                result += (result.empty() ? "" : ", ") + f("{:.3g}", t.value);
        return {
            f("Seven payments, sorted from the lowest score to the highest, with 1 for fraud: {}. Isotonic regression "
              "melts neighbours until no value is lower than the one before it. What is the new score of payment "
              "number {}?",
              row, from),
            s.value, "",
            f("Go from left to right. Whenever a value is lower than the one before it, replace both by their average "
              "(weighted by their sizes).\nResult: {}\nPayments {} to {} share the value {:.0f} / {:.0f} = {:.4g}",
              result, from, from + static_cast<int>(s.n) - 1, s.value * s.n, s.n, s.value)};
    }
}

// ---------------------------------------------------------------- ranking

inline Problem ndcg_by_hand(Random& rng) {
    Values gains(4);
    while (useful_in_top(gains, 4) < 1 || useful_in_top(gains, 4) > 3)
        for (double& g : gains) g = static_cast<double>(rng.below(2));
    const int lost = static_cast<int>(rng.below(3));
    std::string list, sum, best;
    const int all = static_cast<int>(useful_in_top(gains, 4)) + lost;
    for (std::size_t i = 0; i < 4; ++i) {
        list += (i ? ", " : "") + std::string(gains[i] > 0 ? "useful" : "useless");
        if (gains[i] > 0) sum += (sum.empty() ? "" : " + ") + f("{:.3f}", position_weight(i + 1));
        if (static_cast<int>(i) < all) best += (best.empty() ? "" : " + ") + f("{:.3f}", position_weight(i + 1));
    }
    const double x = ndcg(gains, Values(static_cast<std::size_t>(lost), 1.0), 4),
                 ideal = dcg(Values(static_cast<std::size_t>(all), 1.0), 4);
    const auto total = [](const std::string& terms, double value) {
        return contains(terms, "+") ? f("{} = {:.3f}", terms, value) : terms;
    };
    return {f("A search shows four results: {}. {} What is nDCG@4? (Weights: 1, 0.631, 0.5, 0.431.)", list,
              lost == 0 ? "Nothing else useful exists."
                        : f("{} more useful one{} exist{} but did not come back.", lost, lost > 1 ? "s" : "",
                            lost > 1 ? "" : "s")),
            x, "",
            f("DCG = {}\nBest possible with {} useful result{}: {}\n{:.3f} / {:.3f} = {:.4g}",
              total(sum, dcg(gains, 4)), all, all > 1 ? "s" : "", total(best, ideal), dcg(gains, 4), ideal, x)};
}

inline Problem first_hits(Random& rng) {
    std::string list, terms;
    double sum = 0;
    for (int i = 0; i < 4; ++i) {
        const int place = static_cast<int>(rng.randint(1, 6));
        const bool none = i == 3 && rng.below(2) == 0;
        list += (i ? ", " : "") + (none ? std::string("nowhere") : f("{}", place));
        terms += (i ? " + " : "") + (none ? std::string("0") : f("1/{}", place));
        sum += none ? 0 : 1.0 / place;
    }
    return {
        f("Four queries have their first useful result at these positions: {}. What is the mean reciprocal rank (MRR)?",
          list),
        sum / 4, "", f("({}) / 4 = {:.4g}", terms, sum / 4)};
}

inline Problem both_lists_or_first(Random& rng) {
    const int constant = static_cast<int>(rng.randint(5, 100));
    return {
        f("Reciprocal rank fusion gives 1 / ({} + position) for each list. Result X is at position r in BOTH lists. "
          "Result Y is first in one list and missing in the other. What is the largest r for which X still beats Y?",
          constant),
        constant + 1.0, "",
        f("X gets 2 / ({} + r), Y gets 1 / {}.\n2 / ({} + r) > 1 / {} means {} + r < {}, so r < {}.\nThe largest whole "
          "number is {}.",
          constant, constant + 1, constant, constant + 1, constant, 2 * (constant + 1), constant + 2, constant + 1),
        0.004};
}

inline Problem index_recall(Random& rng) {
    const int queries = static_cast<int>(rng.randint(2, 40)) * 10,
              missing = static_cast<int>(rng.randint(queries / 2, 3 * queries));
    const double x = 100.0 - 100.0 * missing / (10.0 * queries);
    return {f("For {} test queries you compare a fast index with an exact search. Each returns 10 neighbours. "
              "Together, {} of the true neighbours are missing in the lists of the index. What is recall@10, in %?",
              queries, missing),
            x, "%",
            f("There are {} × 10 = {} true neighbours. Found: {} − {} = {}.\n{} / {} = {:.4g}%\n(The precision is the "
              "same, because the index returns as many as there are.)",
              queries, 10 * queries, 10 * queries, missing, 10 * queries - missing, 10 * queries - missing,
              10 * queries, x)};
}

// ---------------------------------------------------------------- comparing answers and texts

inline Problem beyond_luck(Random& rng) {
    const double a = static_cast<double>(rng.randint(30, 80)), b = static_cast<double>(rng.randint(2, 15)),
                 c = static_cast<double>(rng.randint(2, 15)), d = static_cast<double>(rng.randint(10, 40));
    const Agreement g = agreement({{a, b}, {c, d}});
    const double n = a + b + c + d;
    return {f("Two reviewers check {:g} posts. Both say \"keep\" for {:g} and both say \"remove\" for {:g}. Only the "
              "first says \"remove\" for {:g}, only the second for {:g}. What is Cohen's kappa?",
              n, a, d, c, b),
            g.kappa(), "",
            f("They agree on ({:g} + {:g}) / {:g} = {:.3f}.\nThe first says \"keep\" for {:.3f} of the posts, the "
              "second for {:.3f}. By luck they agree in {:.3f} × {:.3f} + {:.3f} × {:.3f} = {:.3f}.\nkappa = ({:.3f} − "
              "{:.3f}) / (1 − {:.3f}) = {:.4g}",
              a, d, n, g.seen, (a + b) / n, (a + c) / n, (a + b) / n, (a + c) / n, (c + d) / n, (b + d) / n, g.by_luck,
              g.seen, g.by_luck, g.by_luck, g.kappa())};
}

inline Problem shared_words(Random& rng) {
    int right, shared, said;
    do {
        right = static_cast<int>(rng.randint(3, 12));
        shared = static_cast<int>(rng.randint(2, right));
        said = shared + static_cast<int>(rng.randint(1, 15));
    } while (!far_apart(said, right));
    const double x = 2.0 * shared / (said + right);
    return {f("The right answer has {} words, the model's answer has {} words, and {} words occur in both. What is the "
              "word F1?",
              right, said, shared),
            x, "",
            f("Precision {} / {}, recall {} / {}.\nF1 = 2 × {} / ({} + {}) = {:.4g}", shared, said, shared, right,
              shared, said, right, x)};
}

inline Problem running_in_circles(Random& rng) {
    const int length = static_cast<int>(rng.randint(20, 80)), pieces = length - 3,
              distinct = static_cast<int>(rng.randint(pieces / 4, pieces / 2));
    const double x = 100.0 - 100.0 * distinct / pieces;
    return {f("An answer has {} characters. Its pieces of 4 neighbouring characters contain only {} different ones. "
              "What share of the pieces is a repetition, in %?",
              length, distinct),
            x, "%",
            f("A text of {} characters has {} − 3 = {} pieces of 4 characters.\n1 − {} / {} = {:.4g}%", length, length,
              pieces, distinct, pieces, x),
            0.01};  // dividing by the length is wrong
}

// ---------------------------------------------------------------- overfitting and honest tests

inline Problem learned_noise(Random& rng) {
    const int n = static_cast<int>(rng.randint(4, 40)) * 10, d = static_cast<int>(rng.randint(n / 20, n / 2)),
              sigma = static_cast<int>(rng.randint(2, 6));
    const bool fresh = rng.below(2) == 0;
    const double share = static_cast<double>(d) / n, x = sigma * sigma * (fresh ? 1 + share : 1 - share);
    return {f("A model with {} free numbers can describe the truth. It was fitted to {} measurements by least squares, "
              "and their noise has the standard deviation {}. Which mean squared error do you expect on {}?",
              d, n, sigma, fresh ? "NEW measurements at the same places" : "the measurements that it was fitted to"),
            x, "",
            f("Variance of the noise: {}² = {}. Each free number changes the error by 1/{} of it.\n{} × (1 {} {}/{}) = "
              "{:.4g}",
              sigma, sigma * sigma, n, sigma * sigma, fresh ? "+" : "−", d, n, x),
            0.01};
}

inline Problem enough_points(Random& rng) {
    const int d = static_cast<int>(rng.randint(2, 60)), percent = rng.choice(std::vector<int>{1, 2, 5, 10, 20});
    const double x = 100.0 * d / percent;
    return {f("A model has {} free numbers and can describe the truth. How many measurements does it need so that its "
              "mean squared error on new data is only {}% above the unavoidable noise?",
              d, percent),
            x, "measurements",
            f("The error on new data is noise × (1 + d/n), so d/n = {:g}.\nn = {} / {:g} = {:.4g}", percent / 100.0, d,
              percent / 100.0, x)};
}

inline Problem which_score_to_report(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "You tried 50 prompts on the validation set. The best one has 71%, and on a test set that you never used "
            "before it has 66%. What do you report?",
            0,
            "",
            "The best of 50 noisy scores contains luck. The test set was not used to choose, so its score is honest.",
            0.02,
            {"66%", "71%", "68.5%, the average of both", "The average of all 50 prompts"}};
    if (choice == 1)
        return {"Training error 0.01, error on new data 0.90. Which change helps most likely?",
                0,
                "",
                "The model has learned its training data by heart. More data or less freedom closes the gap; longer "
                "training or a bigger model widens it.",
                0.02,
                {"More training data", "Longer training", "A bigger model", "A smaller test set"}};
    return {
        "A fraud model was tested on random payments of the same months from which it had learned. Why can the score "
        "be too high?",
        0,
        "",
        "In production the model sees the future: new methods of the thieves. A random split hides that. Learn from "
        "the past and test on the weeks after it.",
        0.02,
        {"The test does not look like the future.", "A random split is never allowed.", "The test set is too large.",
         "Fraud is too rare to be tested."}};
}

// ---------------------------------------------------------------- ratings from comparisons

inline Problem never_met(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 9)), b = static_cast<int>(rng.randint(2, 9));
    const double x = 100.0 * a * b / (a * b + 1);
    return {f("People prefer model A to B in {} of {} comparisons and B to C in {} of {}. What does the Bradley-Terry "
              "model predict for A against C, in %?",
              a, a + 1, b, b + 1),
            x, "%",
            f("Odds multiply along the chain: {} : 1 and {} : 1 give {} : 1.\n{} / ({} + 1) = {:.4g}%", a, b, a * b,
              a * b, a * b, x),
            0.01};
}

inline Problem points_after_a_game(Random& rng) {
    const int mine = static_cast<int>(rng.randint(24, 40)) * 50, gap = static_cast<int>(rng.randint(1, 8)) * 50,
              k = rng.choice(std::vector<int>{10, 20, 32, 40});
    const bool stronger = rng.below(2) == 0;
    const double chance = elo_chance(stronger ? gap : -gap), x = k * (1 - chance);
    return {f("A player with {} Elo points beats one with {}. K is {}. How many points does the winner get?", mine,
              stronger ? mine - gap : mine + gap, k),
            x, "points",
            f("Chance to win: 1 / (1 + 10^({}{}/400)) = {:.3f}\nNew points: {} × (1 − {:.3f}) = {:.4g}",
              stronger ? "−" : "", gap, chance, k, chance, x)};
}

inline Problem points_from_wins(Random& rng) {
    const int share = static_cast<int>(rng.randint(52, 97));
    const double x = 400 * std::log10(share / (100.0 - share));
    return {f("A new model wins {}% of its comparisons against the old one. How many Elo points is it better?", share),
            x, "points",
            f("Odds: {} to {}. On the Elo scale 400 points are odds of 10 to 1:\n400 × log10({} / {}) = {:.4g}", share,
              100 - share, share, 100 - share, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"metrics#precision-and-recall", "flags-and-misses", flags_and_misses},
            {"metrics#precision-and-recall", "one-number-for-both", one_number_for_both},
            {"metrics#precision-and-recall", "alerts-per-month", alerts_per_month},
            {"metrics#thresholds-roc-and-auc", "threshold-from-prices", threshold_from_prices},
            {"metrics#thresholds-roc-and-auc", "pairs-in-order", pairs_in_order},
            {"metrics#thresholds-roc-and-auc", "what-the-auc-sees", what_the_auc_sees},
            {"metrics#calibration", "gaps-of-three-groups", gaps_of_three_groups},
            {"metrics#calibration", "brier-of-four", brier_of_four},
            {"metrics#calibration", "melt-the-stairs", melt_the_stairs},
            {"metrics#ranking", "ndcg-by-hand", ndcg_by_hand},
            {"metrics#ranking", "first-hits", first_hits},
            {"metrics#ranking", "both-lists-or-first", both_lists_or_first},
            {"metrics#ranking", "index-recall", index_recall},
            {"metrics#comparing-answers-and-texts", "beyond-luck", beyond_luck},
            {"metrics#comparing-answers-and-texts", "shared-words", shared_words},
            {"metrics#comparing-answers-and-texts", "running-in-circles", running_in_circles},
            {"metrics#overfitting-and-honest-tests", "learned-noise", learned_noise},
            {"metrics#overfitting-and-honest-tests", "enough-points", enough_points},
            {"metrics#overfitting-and-honest-tests", "which-score-to-report", which_score_to_report},
            {"metrics#ratings-from-comparisons", "never-met", never_met},
            {"metrics#ratings-from-comparisons", "points-after-a-game", points_after_a_game},
            {"metrics#ratings-from-comparisons", "points-from-wins", points_from_wins}};
}

}  // namespace metrics
