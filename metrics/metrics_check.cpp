/// Checks every formula and every number of metrics/README.md: by hand, by listing all cases, or by
/// simulation. If the text says it, this program computes it.
#include <functional>

#include "common/check.hpp"
#include "common/linalg.hpp"
#include "common/random.hpp"
#include "metrics/scores.hpp"

using namespace lab;
using namespace metrics;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

const Values& SCORE = PAYMENT_SCORES;
const Labels& FRAUD = PAYMENT_IS_FRAUD;
/// The measurements of the lesson on overfitting (ms).
const Values SEEN = {12, 12, 8, 12, 22, 22, 18, 22}, FRESH = {12, 8, 12, 8, 22, 18, 18, 22};

Groups at(double threshold) { return groups_at(SCORE, FRAUD, threshold); }

/// Random scores (many ties) and random truths, with at least one yes and one no.
void random_case(Generator& rng, Values& s, Labels& y) {
    const std::size_t n = 2 + static_cast<std::size_t>(rng.integers(0, 12));
    s.assign(n, 0);
    y.assign(n, 0);
    for (std::size_t i = 0; i < n; ++i) {
        s[i] = static_cast<double>(rng.integers(0, 11)) / 10;
        y[i] = rng.random() < 0.4;
    }
    y[0] = 1;
    y[1] = 0;
}

void precision_and_recall(Checks& c) {
    c.section("1. Precision and recall");
    c.report("the platform: 146 of 195 thousand are 75%, 146 of 292 thousand are 50%",
             near(146.0 / 195, 0.75, 5e-3) && near(146.0 / 292, 0.5));
    const Groups g = at(0.5);
    c.report("ten payments: 3 caught, 1 missed, 2 false alarms, 4 left alone",
             g.tp == 3 && g.fn == 1 && g.fp == 2 && g.tn == 4);
    c.report("precision 3/5, recall 3/4, F1 = 6/9",
             near(g.precision(), 0.6) && near(g.recall(), 0.75) && near(g.f1(), 6.0 / 9));
    Generator rng(1);
    bool ratio = true, harmonic = true, twice = true, equal = true;
    for (int run = 0; run < 5000; ++run) {
        Groups r{static_cast<double>(rng.integers(1, 30)), static_cast<double>(rng.integers(0, 30)),
                 static_cast<double>(rng.integers(0, 30)), static_cast<double>(rng.integers(0, 30))};
        const double p = r.precision(), q = r.recall();
        ratio &= near(p / q, (r.tp + r.fn) / r.flagged(), 1e-12);
        harmonic &= near(r.f1(), 2 / (1 / p + 1 / q), 1e-12);
        twice &= r.f1() <= 2 * std::min(p, q) + 1e-12;
        r.fn = r.fp;  // as many flags as real cases
        equal &= near(r.precision(), r.recall());
    }
    c.report("precision / recall = real cases / flags (5,000 random tables)", ratio && near(0.6 / 0.75, 4.0 / 5));
    c.report("as many flags as real cases: precision = recall", equal);
    c.report("F1 is the harmonic mean, and never more than twice the smaller one", harmonic && twice);
    const Groups everything{10, 990, 0, 0};
    c.report("1% useful and everything returned: F1 = 0.02, the usual average 0.505",
             near(everything.f1(), 0.02, 5e-4) && near((everything.precision() + everything.recall()) / 2, 0.505));
    const std::vector<Values> router = {{4, 0, 0}, {1, 2, 0}, {0, 0, 3}};
    const double right = router[0][0] + router[1][1] + router[2][2];
    c.report("router: 9 of 10 right; \"convert units\" has recall 2/3 and precision 2/2",
             near(right, 9) && near(router[1][1] / 3, 2.0 / 3) &&
                 near(router[1][1] / (router[0][1] + router[1][1] + router[2][1]), 1));
    const Groups never{0, 0, 3, 997}, all = at(0), one = at(0.95);
    c.report("\"never fraud\" with 0.3% fraud: accuracy 99.7%, recall 0",
             near(never.accuracy(), 0.997) && near(never.recall(), 0));
    c.report(
        "block everything: recall 100%, precision 40%, F1 = 8/14 = 0.57",
        near(all.recall(), 1) && near(all.precision(), 0.4) && near(all.f1(), 8.0 / 14) && near(all.f1(), 0.57, 5e-3));
    c.report("block one: precision 100%, recall 25%", near(one.precision(), 1) && near(one.recall(), 0.25));
    const Groups spam{45, 5, 15, 535}, lazy{60, 540, 0, 0}, nothing{0, 0, 60, 540};
    c.report("spam: 90%, 75%, F1 0.82, accuracy 96.7%", near(spam.precision(), 0.9) && near(spam.recall(), 0.75) &&
                                                            near(spam.f1(), 0.82, 5e-3) &&
                                                            near(spam.accuracy(), 0.967, 5e-4));
    c.report("\"everything is spam\": 10% and 0.18; \"nothing is spam\": accuracy 90%",
             near(lazy.precision(), 0.1) && near(lazy.f1(), 0.18, 5e-3) && near(nothing.accuracy(), 0.9));
}

void thresholds(Checks& c) {
    c.section("2. Thresholds, ROC and AUC");
    struct Row {
        double limit;
        int blocked;
        double precision, recall;
        int false_alarms, misses;
        double cost;
    };
    bool table = true;
    for (const Row& r :
         {Row{0.9, 2, 1, 0.5, 0, 2, 126}, Row{0.7, 4, 0.75, 0.75, 1, 1, 75}, Row{0.5, 5, 0.6, 0.75, 2, 1, 87},
          Row{0.2, 8, 0.5, 1, 4, 0, 48}, Row{0.05, 10, 0.4, 1, 6, 0, 72}}) {
        const Groups g = at(r.limit);
        table &= near(g.flagged(), r.blocked) && near(g.precision(), r.precision) && near(g.recall(), r.recall) &&
                 near(g.fp, r.false_alarms) && near(g.fn, r.misses) && near(g.cost(MISS_COSTS, BLOCK_COSTS), r.cost);
    }
    c.report("the five rows of the table", table);
    double cheapest = 1e9;
    for (double t = 0; t <= 1.001; t += 0.001) cheapest = std::min(cheapest, at(t).cost(MISS_COSTS, BLOCK_COSTS));
    const double limit = break_even(BLOCK_COSTS, MISS_COSTS);
    c.report("12 / 75 = 0.16, and no threshold is cheaper than this one",
             near(limit, 0.16) && near(at(limit).cost(MISS_COSTS, BLOCK_COSTS), cheapest) && near(cheapest, 48));
    c.report("one miss costs more than four false alarms", MISS_COSTS > 4 * BLOCK_COSTS);
    bool rule = true;
    for (double p = 0; p <= 1; p += 0.0005) rule &= (p * MISS_COSTS > (1 - p) * BLOCK_COSTS) == (p > limit);
    c.report("blocking is cheaper on average exactly above that probability", rule && near(break_even(7, 7), 0.5));
    c.report("false alarm rate at 0.5: 2 of 6", near(at(0.5).false_alarm_rate(), 1.0 / 3));
    c.report("19 of 24 pairs: AUC 0.79; columns 2 + 3 + 3 + 3 + 4 + 4",
             near(auc(SCORE, FRAUD), 19.0 / 24) && 2 + 3 + 3 + 3 + 4 + 4 == 19 && near(19.0 / 24, 0.79, 5e-3));
    Generator rng(2);
    bool area = true, monotone = true, order_only = true, guess = true;
    for (int run = 0; run < 3000; ++run) {
        Values s;
        Labels y;
        random_case(rng, s, y);
        area &= near(area_under(roc(s, y)), auc(s, y), 1e-12);
        double recall = 0, alarms = 0;
        for (double t = 1.05; t > -0.1; t -= 0.1) {
            const Groups g = groups_at(s, y, t);
            monotone &= g.recall() >= recall && g.false_alarm_rate() >= alarms;
            recall = g.recall();
            alarms = g.false_alarm_rate();
        }
        Values bent = s;
        for (double& x : bent) x = x * x * x / 10;
        order_only &= near(auc(bent, y), auc(s, y));
        guess &= near(auc(Values(s.size(), 0.3), y), 0.5);
    }
    c.report("area under the ROC path = share of the right pairs, ties count half (3,000 random lists)", area);
    c.report("a lower threshold never lowers recall or the false alarm rate", monotone);
    c.report("any change of the scores that keeps the order keeps the AUC; one score for all gives 0.5",
             order_only && guess);
    c.report("F1 is 0.67 at the thresholds 0.90, 0.50 and 0.20",
             near(at(0.9).f1(), 2.0 / 3) && near(at(0.5).f1(), 2.0 / 3) && near(at(0.2).f1(), 2.0 / 3));
    Values tenth = SCORE;
    for (double& x : tenth) x /= 10;
    c.report("a tenth of every score: AUC 0.79, nobody is blocked, 252 dollars",
             near(auc(tenth, FRAUD), 19.0 / 24) && groups_at(tenth, FRAUD, limit).flagged() == 0 &&
                 near(groups_at(tenth, FRAUD, limit).cost(MISS_COSTS, BLOCK_COSTS), 252));
    Values many;
    Labels truth;
    for (std::size_t i = 0; i < SCORE.size(); ++i) {
        many.insert(many.end(), FRAUD[i] ? 1 : 200, SCORE[i]);
        truth.insert(truth.end(), FRAUD[i] ? 1 : 200, FRAUD[i]);
    }
    const Groups rare = groups_at(many, truth, 0.5);
    c.report("200 copies of each good payment: about 1 fraud in 300, same recall, false alarm rate and AUC",
             near(many.size() / 4.0, 301) && near(rare.recall(), 0.75) && near(rare.false_alarm_rate(), 1.0 / 3) &&
                 near(auc(many, truth), 19.0 / 24));
    c.report("but 3 hits and 400 false alarms: precision 0.7%",
             near(rare.tp, 3) && near(rare.fp, 400) && near(rare.precision(), 0.007, 5e-4));
    const auto cost = [](double refused, double needless) { return 10 * (1 - refused) * 10 + 90 * needless; };
    c.report("\"I don't know\": 87.5, 64.4, 23.4 and 37.8",
             near(cost(0.17, 0.05), 87.5, 1e-9) && near(cost(0.5, 0.16), 64.4, 1e-9) &&
                 near(cost(1, 0.26), 23.4, 1e-9) && near(cost(1, 0.42), 37.8, 1e-9));
}

void calibration(Checks& c) {
    c.section("3. Calibration");
    const Values top(SCORE.begin(), SCORE.begin() + 5), low(SCORE.begin() + 5, SCORE.end());
    const auto mean_of = [](const Values& v) {
        return std::accumulate(v.begin(), v.end(), 0.0) / static_cast<double>(v.size());
    };
    c.report("averages 0.80 and 0.20, shares 0.60 and 0.20", near(mean_of(top), 0.8) && near(mean_of(low), 0.2) &&
                                                                 near(at(0.5).tp / 5, 0.6) &&
                                                                 near(at(0.5).fn / 5, 0.2));
    c.report("ECE with two groups 0.10, with one group per payment 0.35",
             near(calibration_error(SCORE, FRAUD, 2), 0.1) && near(calibration_error(SCORE, FRAUD, 10), 0.35) &&
                 near(calibration_error(SCORE, FRAUD, 1000), 0.35));
    c.report("Brier score 2.03 / 10; payments 1 and 3 add 0.0025 and 0.64",
             near(brier(SCORE, FRAUD), 0.203) && near(0.05 * 0.05, 0.0025) && near(0.8 * 0.8, 0.64));
    bool identity = true, honest = true;
    for (double q = 0; q <= 1; q += 0.05)
        for (double p = 0; p <= 1; p += 0.05) {
            const double average = q * (1 - p) * (1 - p) + (1 - q) * p * p;
            identity &= near(average, (p - q) * (p - q) + q * (1 - q), 1e-12);
            honest &= average >= q * (1 - q) - 1e-12;
        }
    c.report("q(1−p)² + (1−q)p² = (p−q)² + q(1−q), smallest at p = q", identity && honest);
    c.report("the upper group with 0.8 for everybody: 0.28 = 0.04 + 0.24",
             near(0.6 * 0.04 + 0.4 * 0.64, 0.28) && near(0.2 * 0.2 + 0.6 * 0.4, 0.28) &&
                 near(brier(Values(5, 0.8), {1, 1, 0, 1, 0}), 0.28));

    const Values repaired = isotonic(SCORE, FRAUD), expected = {1, 1, 0.5, 0.5, 0.25, 0.25, 0.25, 0.25, 0, 0};
    bool same = true;
    for (std::size_t i = 0; i < 10; ++i) same &= near(repaired[i], expected[i]);
    c.report("the staircase: 0, 0, 1/4 four times, 1/2 twice, 1, 1", same);
    Generator rng(3);
    bool best = true, own_data = true;
    for (int run = 0; run < 300; ++run) {
        Values s;
        Labels y;
        random_case(rng, s, y);
        const Values stairs = isotonic(s, y);
        for (std::size_t i = 0; i < s.size(); ++i) {  // every value is the share of yes among those who got it
            double n = 0, yes = 0;
            for (std::size_t j = 0; j < s.size(); ++j)
                if (near(stairs[j], stairs[i], 1e-12)) {
                    ++n;
                    yes += y[j];
                }
            own_data &= near(yes / n, stairs[i], 1e-9);
        }
        for (int other = 0; other < 200;
             ++other) {  // other staircases: a rising value for each of the 11 possible scores
            Values level(11);
            for (double& v : level) v = rng.random();
            std::sort(level.begin(), level.end());
            Values tried;
            for (std::size_t i = 0; i < s.size(); ++i) {
                const double mix = other % 2 ? 0.05 : 1;  // half of them are very close to ours
                tried.push_back((1 - mix) * stairs[i] + mix * level[static_cast<std::size_t>(std::lround(10 * s[i]))]);
            }
            best &= brier(tried, y) >= brier(stairs, y) - 1e-12;
        }
    }
    c.report("no other rising staircase has a smaller Brier score (60,000 tries)", best);
    c.report("on its own data the staircase is always calibrated", own_data);

    Values said, cooled, too_high;
    Labels came_true, right;
    for (int i = 0; i < 40000; ++i) {
        const double z = 1.6 * rng.standard_normal();
        came_true.push_back(rng.random() < win_chance(z));
        said.push_back(win_chance(2 * z));
        cooled.push_back(win_chance(z));
        const double q = rng.uniform(0.3, 0.8);
        too_high.push_back(q + 0.15);
        right.push_back(rng.random() < q);
    }
    c.report(
        "the model of the figure: ECE 0.10, and 0.01 after a temperature of 2, with the same order",
        near(calibration_error(said, came_true, 10), 0.10, 5e-3) && calibration_error(cooled, came_true, 10) < 0.015,
        f("{:.3f} and {:.3f}", calibration_error(said, came_true, 10), calibration_error(cooled, came_true, 10)));
    const double shortcut =
        mean_of(too_high) - std::accumulate(right.begin(), right.end(), 0.0) / static_cast<double>(right.size());
    c.report("too high in every group: ECE = average score − overall share",
             near(calibration_error(too_high, right, 10), shortcut, 1e-9), f("{:.3f}", shortcut));
    const Values same_for_all(10, 0.4);
    c.report("0.4 for everybody: ECE 0, AUC 0.5, Brier 0.24", near(calibration_error(same_for_all, FRAUD, 10), 0) &&
                                                                  near(auc(same_for_all, FRAUD), 0.5) &&
                                                                  near(brier(same_for_all, FRAUD), 0.24));
    c.report("10% for ads with 5% and 15%: right on average, 5 points wrong for each kind",
             near((0.05 + 0.15) / 2, 0.10) && near(std::abs(0.05 - 0.1), std::abs(0.15 - 0.1)));
    c.report("67 and 102 texts: ECE 0.056",
             near((67 * 0.02 + 102 * 0.08) / 169, 0.056, 5e-4) && near(67 * 0.02 + 102 * 0.08, 9.5));
}

void ranking(Checks& c) {
    c.section("4. Ranking");
    const Values A = {1, 0, 1, 0, 1}, B = {0, 0, 1, 1, 1}, missing = {1};
    c.report("both: precision@5 = 0.6, recall@5 = 0.75", near(useful_in_top(A, 5) / 5, 0.6) &&
                                                             near(useful_in_top(B, 5) / 5, 0.6) &&
                                                             near(useful_in_top(A, 5) / 4, 0.75));
    c.report("reciprocal ranks 1 and 1/3", near(reciprocal_rank(A), 1) && near(reciprocal_rank(B), 1.0 / 3));
    c.report("weights 1, 0.631, 0.500, 0.431, 0.387",
             near(position_weight(1), 1) && near(position_weight(2), 0.631, 5e-4) && near(position_weight(3), 0.5) &&
                 near(position_weight(4), 0.431, 5e-4) && near(position_weight(5), 0.387, 5e-4));
    c.report("position 15 counts a quarter; 1/rank gives 1/3 and 1/15",
             near(position_weight(15), 0.25) && near(1.0 / 15, 0.0667, 5e-5));
    c.report("DCG 1.887, 1.318 and 2.562", near(dcg(A, 5), 1.887, 5e-4) && near(dcg(B, 5), 1.318, 5e-4) &&
                                               near(dcg({1, 1, 1, 1, 0}, 5), 2.562, 5e-4));
    c.report("nDCG 0.74 and 0.51", near(ndcg(A, missing, 5), 0.74, 5e-3) && near(ndcg(B, missing, 5), 0.51, 5e-3));
    c.report("MRR of first hits at 1, 4 and nowhere: 0.42", near((1 + 0.25 + 0) / 3, 0.42, 5e-3) &&
                                                                near(reciprocal_rank({0, 0, 0, 1}), 0.25) &&
                                                                near(reciprocal_rank({0, 0}), 0));
    Generator rng(4);
    bool sorted_is_best = true, swap_helps = true, bounded = true, binary = true;
    for (int run = 0; run < 200; ++run) {
        const std::size_t n = 2 + static_cast<std::size_t>(rng.integers(0, 5));
        Values gains(n);
        for (double& g : gains) g = static_cast<double>(rng.integers(0, 4));
        Values order = gains;
        std::sort(order.begin(), order.end());
        double best = 0;
        do best = std::max(best, dcg(order, n));
        while (std::next_permutation(order.begin(), order.end()));
        std::sort(order.begin(), order.end(), std::greater<>());
        sorted_is_best &= near(dcg(order, n), best, 1e-12);
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = i + 1; j < n; ++j) {
                if (gains[i] >= gains[j]) continue;
                Values better = gains;
                std::swap(better[i], better[j]);
                const double plus = (gains[j] - gains[i]) * (position_weight(i + 1) - position_weight(j + 1));
                swap_helps &= plus > 0 && near(dcg(better, n) - dcg(gains, n), plus, 1e-12);
            }
        Values yes_no = gains, powers;
        for (double& g : yes_no) g = g > 1;
        for (const double g : yes_no) powers.push_back(std::pow(2, g) - 1);
        binary &= near(dcg(yes_no, n), dcg(powers, n));
        const double R = useful_in_top(gains, n);
        for (std::size_t k = 1; k <= n; ++k)
            bounded &= useful_in_top(gains, k) / static_cast<double>(k) <= R / static_cast<double>(k) + 1e-12;
    }
    c.report("the sorted list has the largest DCG of all orders (200 lists, every permutation)", sorted_is_best);
    c.report("swapping a wrong pair always adds (b − a)(w − v)", swap_helps && near((1 - 0) * (1 - 0.5), 0.5));
    c.report("2^rel − 1 is the same as rel for the grades 0 and 1", binary);
    c.report("precision@k is at most R/k", bounded && near(1.0 / 5, 0.2));
    c.report("nothing useful exists: nDCG is 0/0", std::isnan(ndcg({0, 0}, {}, 2)));

    const auto merged = fuse({{"A", "B", "C", "D"}, {"C", "E", "B", "F"}});
    std::string names;
    for (const auto& [name, sum] : merged) names += name;
    c.report("fusion: C 0.0323, B 0.0320, A 0.0164, E 0.0161, D and F 0.0156",
             names == "CBAEDF" && near(merged[0].second, 0.0323, 5e-5) && near(merged[1].second, 0.0320, 5e-5) &&
                 near(merged[2].second, 0.0164, 5e-5) && near(merged[3].second, 0.0161, 5e-5) &&
                 near(merged[4].second, 0.0156, 5e-5) && near(merged[5].second, merged[4].second));
    bool until_62 = true;
    for (int r = 1; r < 200; ++r) until_62 &= (2.0 / (60 + r) > 1.0 / 61) == (r < 62);
    c.report("two places r beat one first place for r < 62; 1/61 is 3% more than 1/63",
             until_62 && near(63.0 / 61, 1.03, 5e-3));
    const auto plain = fuse({{"A", "B", "C", "D"}, {"C", "E", "B", "F"}}, 0);
    c.report("without the 60, A overtakes B", plain[1].first == "A" && plain[2].first == "B");
    const Values graded = {3, 0, 2};
    c.report("grades 3, 0, 2: DCG 4, best 4.26, nDCG 0.94, the swap adds 0.26",
             near(dcg(graded, 3), 4) && near(dcg({3, 2, 0}, 3), 4.26, 5e-3) && near(ndcg(graded, {}, 3), 0.94, 5e-3) &&
                 near(dcg({3, 2, 0}, 3) - 4, 0.26, 5e-3));
}

/// Edit distance straight from its definition: try all three edits for the last character.
int slow_distance(const std::string& a, const std::string& b) {
    if (a.empty() || b.empty()) return static_cast<int>(a.size() + b.size());
    const std::string x = a.substr(0, a.size() - 1), y = b.substr(0, b.size() - 1);
    return std::min({slow_distance(x, y) + (a.back() != b.back()), slow_distance(x, b) + 1, slow_distance(a, y) + 1});
}

void answers(Checks& c) {
    c.section("5. Comparing answers and texts");
    const Agreement ten = agreement({{5, 1}, {1, 3}}), lazy = agreement({{90, 0}, {10, 0}});
    c.report(
        "ten answers: 0.80 seen, 0.52 by luck, kappa 0.28 / 0.48 = 0.58",
        near(ten.seen, 0.8) && near(ten.by_luck, 0.52) && near(0.36 + 0.16, 0.52) && near(ten.kappa(), 0.58, 5e-3));
    c.report("the judge who always says \"good\": 0.9 seen, 0.9 by luck, kappa 0",
             near(lazy.seen, 0.9) && near(lazy.by_luck, 0.9) && near(lazy.kappa(), 0));
    Generator rng(5);
    int both = 0;
    for (int i = 0; i < 400000; ++i) both += (rng.random() < 0.6) == (rng.random() < 0.6);
    c.report("two raters who guess with these habits agree in 52% of the cases", near(both / 400000.0, 0.52, 3e-3),
             f("{:.3f}", both / 400000.0));
    c.report("one and the same mark for everything: kappa is 0/0", std::isnan(agreement({{10, 0}, {0, 0}}).kappa()));
    c.report(
        "perfect agreement gives 1 for every mix of labels",
        near(agreement({{97, 0}, {0, 3}}).kappa(), 1) && near(agreement({{2, 0, 0}, {0, 5, 0}, {0, 0, 1}}).kappa(), 1));

    struct Row {
        std::string right, answer;
        bool cleaned;
        double f1;
        int edits;
    };
    bool rows = true, exact = false;
    for (const Row& r :
         {Row{"the lighthouse", "The lighthouse.", true, 1, 2}, Row{"honey", "a jar of honey", false, 0.5, 9},
          Row{"12 days", "13 days", false, 0.5, 1}, Row{"the door is not locked", "the door is locked", false, 0.86, 4},
          Row{"calculator", "calculater", false, 0, 1}}) {
        exact |= r.right == r.answer;
        rows &= (clean_words(r.right) == clean_words(r.answer)) == r.cleaned &&
                near(word_f1(r.answer, r.right), r.f1, 5e-3) && edit_distance(r.answer, r.right) == r.edits;
    }
    c.report("the five rows of the table (none matches exactly)", rows && !exact);
    bool distances = true;
    for (int run = 0; run < 400; ++run) {
        std::string a, b;
        for (int i = static_cast<int>(rng.integers(0, 7)); i > 0; --i) a += static_cast<char>('a' + rng.integers(0, 3));
        for (int i = static_cast<int>(rng.integers(0, 7)); i > 0; --i) b += static_cast<char>('a' + rng.integers(0, 3));
        distances &= edit_distance(a, b) == slow_distance(a, b) && edit_distance(a, b) == edit_distance(b, a);
    }
    c.report("the edit distance equals a search over all ways to edit (400 random pairs)", distances);
    c.report("\"ha ha ha ha\": 8 pieces, 3 different ones, 62.5% repetitions",
             near(repetition("ha ha ha ha"), 1 - 3.0 / 8) && near(1 - 3.0 / 8, 0.625));
    c.report("a normal sentence has almost none",
             repetition("The keeper climbed the hundred stairs and lit the lamp before the storm.") < 0.08);
    c.report("after cleaning, \"a\" and \"the\" are equal", clean_words("a") == clean_words("the"));
    c.report("6 classes, 5 guesses: 83%", near(5.0 / 6, 0.83, 5e-3));
    Values kappas;
    for (int run = 0; run < 20000; ++run) {  // 40 answers with the chances of our table
        std::vector<Values> t = {{0, 0}, {0, 0}};
        for (int i = 0; i < 40; ++i) {
            const double u = rng.random();
            ++(u < 0.5 ? t[0][0] : u < 0.6 ? t[0][1] : u < 0.7 ? t[1][0] : t[1][1]);
        }
        kappas.push_back(agreement(t).kappa());
    }
    double m = 0, v = 0;
    for (const double k : kappas) m += k / 20000;
    for (const double k : kappas) v += (k - m) * (k - m) / 20000;
    c.report("40 answers: kappa 0.58 is known to about ±0.26", near(1.96 * std::sqrt(v), 0.26, 0.012),
             f("±{:.3f}", 1.96 * std::sqrt(v)));
    const Agreement reviewers = agreement({{20, 10}, {20, 150}});
    c.report("200 payments: 0.85 seen, 0.71 by luck, kappa 0.48; 20 of 50 suspicious ones in common",
             near(reviewers.seen, 0.85) && near(reviewers.by_luck, 0.71) && near(reviewers.kappa(), 0.48, 5e-3) &&
                 20 + 10 + 20 == 50);
}

void honest_tests(Checks& c) {
    c.section("6. Overfitting and honest tests");
    struct Row {
        std::size_t d;
        double seen, fresh;
    };
    bool table = true, formula = true;
    for (const Row& r : {Row{1, 28, 30}, Row{2, 3, 5}, Row{4, 2, 6}, Row{8, 0, 8}}) {
        const Values model = group_averages(SEEN, r.d);
        table &= near(squared_error(model, SEEN), r.seen) && near(squared_error(model, FRESH), r.fresh);
        const double share = static_cast<double>(r.d) / 8;
        if (r.d > 1) formula &= near(r.seen, 4 * (1 - share)) && near(r.fresh, 4 * (1 + share));
    }
    c.report("the four rows of the table: 28/30, 3/5, 2/6, 0/8", table);
    c.report("they are exactly 4(1 − d/8) and 4(1 + d/8) for d = 2, 4 and 8", formula);
    c.report("the stored numbers: 16; 11, 21; 12, 10, 22, 20",
             group_averages(SEEN, 1) == Values(8, 16.0) &&
                 group_averages(SEEN, 2) == Values({11, 11, 11, 11, 21, 21, 21, 21}) &&
                 group_averages(SEEN, 4) == Values({12, 12, 10, 10, 22, 22, 20, 20}));
    c.report("with 8 numbers, half of the new points are missed by 4 ms", [] {
        int off = 0;
        for (std::size_t i = 0; i < 8; ++i) off += near(std::abs(SEEN[i] - FRESH[i]), 4);
        return off == 4;
    }());

    Generator rng(6);
    const std::size_t n = 24;
    bool groups = true;
    for (const std::size_t d : {std::size_t{2}, std::size_t{6}, std::size_t{12}, std::size_t{24}}) {
        double seen = 0, fresh = 0;
        const int runs = 20000;
        for (int r = 0; r < runs; ++r) {
            Values a(n), b(n);
            for (std::size_t i = 0; i < n; ++i) {
                a[i] = (i < n / 2 ? 10 : 20) + 2 * rng.standard_normal();
                b[i] = (i < n / 2 ? 10 : 20) + 2 * rng.standard_normal();
            }
            const Values model = group_averages(a, d);
            seen += squared_error(model, a) / runs;
            fresh += squared_error(model, b) / runs;
        }
        const double share = static_cast<double>(d) / static_cast<double>(n);
        groups &= near(seen, 4 * (1 - share), 0.04) && near(fresh, 4 * (1 + share), 0.05);
    }
    c.report("random noise: σ²(1 − d/n) and σ²(1 + d/n) for 2, 6, 12 and 24 of 24 numbers", groups);

    bool curves = true;
    for (const int degree : {1, 3, 6}) {  // a straight line as the truth, polynomials with d = degree + 1 coefficients
        const i64 points = 20;
        ArrD x({points});
        for (i64 i = 0; i < points; ++i) x[i] = -1 + 2.0 * static_cast<double>(i) / static_cast<double>(points - 1);
        double seen = 0, fresh = 0;
        const int runs = 4000;
        for (int r = 0; r < runs; ++r) {
            ArrD a({points}), b({points});
            for (i64 i = 0; i < points; ++i) {
                a[i] = 3 + 2 * x[i] + rng.standard_normal();
                b[i] = 3 + 2 * x[i] + rng.standard_normal();
            }
            const ArrD k = polyfit(x, a, degree);
            for (i64 i = 0; i < points; ++i) {
                double y = 0;
                for (const double coefficient : k) y = y * x[i] + coefficient;
                seen += (y - a[i]) * (y - a[i]) / static_cast<double>(points) / runs;
                fresh += (y - b[i]) * (y - b[i]) / static_cast<double>(points) / runs;
            }
        }
        const double share = (degree + 1) / static_cast<double>(points);
        curves &= near(seen, 1 - share, 0.02) && near(fresh, 1 + share, 0.025);
    }
    c.report("the same for fitted lines and polynomials with 2, 4 and 7 coefficients", curves);

    int zero = 0, one = 0, two = 0;
    for (int a = 0; a < 4; ++a)
        for (int b = 0; b < 4; ++b) {
            const int best = std::max((a & 1) + (a >> 1), (b & 1) + (b >> 1));
            ++(best == 0 ? zero : best == 1 ? one : two);
        }
    c.report("two guessers, two questions: the better one has 0, 1, 2 in 1, 8, 7 of 16 cases, 69%",
             zero == 1 && one == 8 && two == 7 && near(22.0 / 16, 1.375) &&
                 near(score_of_the_best(2, 2, 0.5), 1.375 / 2) && near(1.375 / 2, 0.69, 5e-3));
    double winner = 0;
    for (int r = 0; r < 4000; ++r) {
        i64 best = 0;
        for (int i = 0; i < 20; ++i) best = std::max(best, rng.binomial(100, 0.5));
        winner += static_cast<double>(best) / 100 / 4000;
    }
    c.report("20 useless models, 100 questions: the winner shows 59%",
             near(score_of_the_best(20, 100, 0.5), 0.59, 5e-3) && near(winner, score_of_the_best(20, 100, 0.5), 2e-3),
             f("{:.4f}, simulated {:.4f}", score_of_the_best(20, 100, 0.5), winner));
    c.report("trained on the sizes 1 to 4 only: 11 ms, the truth at 7 KB is 20 ms", near((12 + 12 + 8 + 12) / 4.0, 11));
    // ml/evals, sections 1 and 12: 216 guesses on new pages, 24 of them inside passages that were copied from the
    // training text
    const double all_new = (192 * 0.240 + 24 * 0.667) / 216;
    c.report("the GPT: 24% without the copies and 67% on the copies make 29%, 70 points below 99%",
             near(all_new, 0.287, 1e-3) && near(98.9 - 100 * all_new, 70, 0.5), f("{:.3f}", all_new));
    c.report("20 of 100 numbers, variance 9: 7.2 and 10.8, factor 1.5; 2,000 points for 1%",
             near(9 * 0.8, 7.2) && near(9 * 1.2, 10.8) && near(10.8 / 7.2, 1.5) && near(20 / 0.01, 2000));
}

/// Bradley-Terry by maximum likelihood: walk uphill until the predicted wins equal the real ones.
Values fit_ratings(const std::vector<Values>& wins) {
    const std::size_t n = wins.size();
    Values r(n);
    for (int step = 0; step < 20000; ++step) {
        Values slope(n);
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j)
                if (i != j)
                    slope[i] += wins[i][j] * (1 - win_chance(r[i] - r[j])) - wins[j][i] * win_chance(r[i] - r[j]);
        for (std::size_t i = 0; i < n; ++i) r[i] += 0.05 * slope[i];
    }
    return r;
}

void ratings(Checks& c) {
    c.section("7. Ratings from comparisons");
    c.report("strengths 6, 2, 1: 86%, 75% and 67%",
             near(6.0 / 7, 0.86, 5e-3) && near(6.0 / 8, 0.75) && near(2.0 / 3, 0.67, 5e-3));
    c.report("ratings 1.79, 0.69, 0; sigmoid of 1.10 is 0.75",
             near(std::log(6), 1.79, 5e-3) && near(std::log(2), 0.69, 5e-3) &&
                 near(win_chance(std::log(6) - std::log(2)), 0.75) && near(std::log(3), 1.10, 5e-3));
    const Values r = fit_ratings({{0, 3, 0}, {1, 0, 2}, {0, 1, 0}});
    c.report("maximum likelihood finds the same from the votes 3:1 and 2:1, and 86% for the pair that never met",
             near(win_chance(r[0] - r[1]), 0.75, 1e-6) && near(win_chance(r[1] - r[2]), 2.0 / 3, 1e-6) &&
                 near(win_chance(r[0] - r[2]), 6.0 / 7, 1e-6));
    Generator rng(7);
    bool forms = true, shift = true, slopes = true;
    for (int i = 0; i < 1000; ++i) {
        const double a = rng.uniform(0.1, 9), b = rng.uniform(0.1, 9), z = std::log(a / b), h = 1e-5;
        forms &=
            near(a / (a + b), win_chance(z), 1e-12) && near(a / (a + b), elo_chance(400 * std::log10(a / b)), 1e-12);
        shift &= near(5 * a / (5 * a + 5 * b), a / (a + b), 1e-12);
        slopes &=
            near((std::log(win_chance(z + h)) - std::log(win_chance(z - h))) / (2 * h), 1 - win_chance(z), 1e-7) &&
            near((std::log(1 - win_chance(z + h)) - std::log(1 - win_chance(z - h))) / (2 * h), -win_chance(z), 1e-7);
    }
    c.report("strengths, sigmoid and Elo give the same chance (1,000 random pairs)", forms && shift);
    c.report("the slope is \"result minus chance\" after a win and after a loss", slopes);
    c.report("Elo: 0, 100, 200, 400, 800 points are 50%, 64%, 76%, 91%, 99%",
             near(elo_chance(0), 0.5) && near(elo_chance(100), 0.64, 5e-3) && near(elo_chance(200), 0.76, 5e-3) &&
                 near(elo_chance(400), 0.91, 5e-3) && near(elo_chance(800), 0.99, 5e-3) &&
                 near(std::pow(10, 800 / 400.0), 100));
    c.report("1600 against 1500, K = 32: +11.5 or −20.5",
             near(32 * (1 - elo_chance(100)), 11.5, 0.05) && near(32 * elo_chance(100), 20.5, 0.05));
    c.report("191 + 120 = 311 points: 86%",
             near(400 * std::log10(3), 191, 0.5) && near(400 * std::log10(2), 120, 0.5) &&
                 near(400 * std::log10(6), 311, 0.5) && near(elo_chance(400 * std::log10(6)), 6.0 / 7));

    const auto play = [&](const Values& strength, int games,
                          double K) {  // average rating after the first half of the games
        const std::size_t n = strength.size();
        Values rating(n, 1500.0), average(n);
        for (int g = 0; g < games; ++g) {
            const auto i = static_cast<std::size_t>(rng.integers(static_cast<i64>(n)));
            const std::size_t j = (i + 1 + static_cast<std::size_t>(rng.integers(static_cast<i64>(n) - 1))) % n;
            const double won = rng.random() < strength[i] / (strength[i] + strength[j]),
                         step = K * (won - elo_chance(rating[i] - rating[j]));
            rating[i] += step;
            rating[j] -= step;
            if (g >= games / 2)
                for (std::size_t k = 0; k < n; ++k) average[k] += rating[k] / (games - games / 2);
        }
        return average;
    };
    const Values e = play({6, 2, 1}, 400000, 8);
    c.report("Elo ratings settle where the predicted chances are the real ones",
             near(e[0] - e[1], 191, 6) && near(e[1] - e[2], 120, 6),
             f("differences {:.0f} and {:.0f}", e[0] - e[1], e[1] - e[2]));
    const Values circle = fit_ratings({{0, 10, 0}, {0, 0, 10}, {10, 0, 0}});
    c.report("rock, paper, scissors: equal ratings, 50% predicted for every pair",
             near(circle[0], circle[1], 1e-9) && near(circle[1], circle[2], 1e-9) &&
                 near(win_chance(circle[0] - circle[1]), 0.5));
    Values bigger = {6, 2, 1};
    bigger.insert(bigger.end(), 10, 0.1);
    const Values old_ones = play(bigger, 400000, 8);
    c.report("ten weak newcomers lift the ratings of the old players",
             old_ones[0] > e[0] + 100 && old_ones[1] > e[1] + 100 && old_ones[2] > e[2] + 100,
             f("A: {:.0f} → {:.0f}", e[0], old_ones[0]));
    c.report("your turn: 0.82 and 15.2 points",
             near(win_chance(1.5), 0.82, 5e-3) && near(std::exp(-1.5) + 1, 1.223, 5e-4) &&
                 near(20 * (1 - elo_chance(-200)), 15.2, 0.05) && near(elo_chance(-200), 0.24, 5e-3) &&
                 near(std::pow(10, 0.5), 3.16, 5e-3));
}

void practice(Checks& c) {
    c.section("8. Mixed practice and interview check");
    c.report("1: recall 60%, and 0.75 / 0.60 = 50 / 40", near(30.0 / 50, 0.6) && near(0.75 / 0.6, 50.0 / 40));
    c.report("2: 3 of 4 pairs", near(auc({0.9, 0.4, 0.7, 0.2}, {1, 1, 0, 0}), 0.75));
    c.report("3: the best of 100 shows 62.5% with 100 questions and 54% with 1,000",
             near(score_of_the_best(100, 100, 0.5), 0.625, 1e-3) && near(score_of_the_best(100, 1000, 0.5), 0.54, 1e-3),
             f("{:.4f} and {:.4f}", score_of_the_best(100, 100, 0.5), score_of_the_best(100, 1000, 0.5)));
    const auto precision = [](double rate) { return 95 / (95 + 99900 * rate); };
    c.report("4: precision 49%, and 99% needs about 1 false alarm in 100,000",
             near(precision(0.001), 0.49, 5e-3) && near(precision(1e-5), 0.99, 5e-4) && near(95.0 / 96, 0.99, 5e-4));
    c.report("6: ECE 0.07, averages 0.69 and 0.66", near(0.5 * 0.1 + 0.2 * 0.1, 0.07) &&
                                                        near(0.5 * 0.9 + 0.3 * 0.6 + 0.2 * 0.3, 0.69) &&
                                                        near((40 + 18 + 8) / 100.0, 0.66));
    c.report("7: margin 90%, block from 0.72 on",
             near(break_even(54, 21), 0.72) && near(0.9 * 60, 54) && near(0.1 * 60 + 15, 21));
    const double x = std::sqrt(0.9 * 0.1 / 400), y = std::sqrt(0.92 * 0.08 / 400);
    c.report("8: standard errors 1.5, 1.4 and 2.0 points",
             near(100 * x, 1.5) && near(100 * y, 1.4, 0.05) && near(100 * std::sqrt(x * x + y * y), 2.0, 0.05));
    c.report("9: odds 12 to 1, 92%, 432 points", near(12.0 / 13, 0.92, 5e-3) && near(400 * std::log10(12), 432, 0.5));
    c.report("10: 1,900 of 2,000 are 95%", near(1900.0 / 2000, 0.95));
    c.report("interview 6: one of 57 questions is almost 2 points", near(100.0 / 57, 1.75, 5e-3));
}

}  // namespace

int main() {
    Checks checks("Metrics");
    precision_and_recall(checks);
    thresholds(checks);
    calibration(checks);
    ranking(checks);
    answers(checks);
    honest_tests(checks);
    ratings(checks);
    practice(checks);
    return checks.finish();
}
