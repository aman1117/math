/// Ten payments, a fraud model and one question: from which score on should a payment be blocked?
/// The first three lessons grow out of these ten payments, one step at a time.
///
///   step 1  block or allow: every payment falls into one of four groups
///   step 2  precision and recall: the same dots, compared with two different wholes
///   step 3  move the threshold and count the dollars
///   step 4  walk down the list: the ROC curve, and why its area counts pairs
///   step 5  the same order with other numbers: the same AUC, a useless rule
///   step 6  does 0.80 mean 80%? Calibration, and how to repair a score
///   step 7  fraud is rare: which numbers notice it?
///
///     ./run metrics/threshold_visual                        (press Enter to go to the next step)
///     ./run metrics/threshold_visual --threshold 0.7
///     ./run metrics/threshold_visual --miss 21 --block 54   a shop with a margin of 90%
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "metrics/scores.hpp"

using namespace lab;
using namespace metrics;

namespace {

const Values& SCORE = PAYMENT_SCORES;
const Labels& FRAUD = PAYMENT_IS_FRAUD;

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 86));
}

/// "75%", or a dash when nothing was flagged (0 of 0).
std::string percent(double x) { return std::isnan(x) ? "–" : f("{:.0%}", x); }
std::string dot(bool fraud) { return fraud ? red("●") : blue("○"); }

void step_four_groups(double threshold) {
    print("STEP 1: a model gave ten payments a score. We block a payment from {:.2f} on.\n", threshold);
    print("  {:>7s} {:>7s}   {:<7s}  {:<8s}", "payment", "score", "really", "decision");
    for (std::size_t i = 0; i < SCORE.size(); ++i) {
        const bool blocked = SCORE[i] >= threshold;
        const std::string result = blocked ? (FRAUD[i] ? green("caught") : yellow("false alarm"))
                                           : (FRAUD[i] ? red("missed") : "rightly left alone");
        print("  {:>7d} {:>7.2f}   {} {}  {}  {}", i + 1, SCORE[i], dot(FRAUD[i]), FRAUD[i] ? "fraud" : "good ",
              blocked ? "blocked" : "allowed", result);
    }
    const Groups g = groups_at(SCORE, FRAUD, threshold);
    print("\n  {:>8s} {:>9s} {:>9s}", "", "blocked", "allowed");
    print("  {:>8s} {:>9.0f} {:>9.0f}", "fraud", g.tp, g.fn);
    print("  {:>8s} {:>9.0f} {:>9.0f}", "good", g.fp, g.tn);
}

void step_two_shares(double threshold) {
    const Groups g = groups_at(SCORE, FRAUD, threshold);
    print("STEP 2: is that a good rule? Two questions, two shares.\n");
    std::string blocked, frauds;
    for (std::size_t i = 0; i < SCORE.size(); ++i) {
        if (SCORE[i] >= threshold) blocked += dot(FRAUD[i]) + " ";
        if (FRAUD[i]) frauds += (SCORE[i] >= threshold ? red("●") : dim("●")) + " ";
    }
    print("  Look only at the blocked payments:   {}", blocked.empty() ? "(there are none)" : blocked);
    print("    {:.0f} of {:.0f} are fraud.               {} = {}\n", g.tp, g.flagged(), bold("precision"),
          percent(g.precision()));
    print("  Look only at the frauds:             {}", frauds);
    print("    {:.0f} of {:.0f} are blocked.             {}    = {}\n", g.tp, g.tp + g.fn, bold("recall"),
          percent(g.recall()));
    print("  The number on top is the same, {:.0f}. Only the whole below it changes.", g.tp);
    print("  F1 joins both: 2 × {:.0f} / ({:.0f} blocked + {:.0f} frauds) = {:.2f}", g.tp, g.flagged(), g.tp + g.fn,
          g.f1());
}

void step_dollars(double miss, double block) {
    print("STEP 3: move the threshold. A missed fraud costs {:g} dollars, a blocked good sale {:g}.\n", miss, block);
    print("  {:>10s} {:>8s} {:>10s} {:>7s} {:>13s} {:>5s} {:>6s}", "block from", "blocked", "precision", "recall",
          "false alarms", "F1", "cost");
    Values limits = {1.01};  // nothing is blocked
    limits.insert(limits.end(), SCORE.begin(), SCORE.end());
    Values cost;
    for (const double t : limits) cost.push_back(groups_at(SCORE, FRAUD, t).cost(miss, block));
    const double cheapest = *std::min_element(cost.begin(), cost.end()),
                 dearest = *std::max_element(cost.begin(), cost.end());
    for (std::size_t i = 0; i < limits.size(); ++i) {
        const Groups g = groups_at(SCORE, FRAUD, limits[i]);
        const std::string line = bar(cost[i], dearest, 24);
        print("  {:>10s} {:>8.0f} {:>10s} {:>7s} {:>13s} {:>5.2f} {:>6g}  {}", i ? f("{:.2f}", limits[i]) : "never",
              g.flagged(), percent(g.precision()), percent(g.recall()), f("{:.0f} of 6", g.fp), g.f1(), cost[i],
              cost[i] == cheapest ? green(line + "  cheapest") : line);
    }
    print("\n  From top to bottom, recall and false alarms never fall. Precision goes up and down.");
    print("\n  You can calculate the best limit. Take one payment that is fraud with probability p.");
    print("  Allow it: you lose p × {:g} on average. Block it: you lose (1 − p) × {:g}.", miss, block);
    const double limit = break_even(block, miss), by_rule = groups_at(SCORE, FRAUD, limit).cost(miss, block);
    print("  Blocking is cheaper from p = {:g} / ({:g} + {:g}) = {} on.", block, block, miss,
          green(f("{:.2f}", limit)));
    if (by_rule > cheapest) {
        print("\n  But in the table this limit costs {:g} dollars, and another one is cheaper. The rule is right for",
              by_rule);
        print("  many payments whose scores are real probabilities. Here there are only ten, and step 6 will");
        print("  show that their high scores promise too much.");
    }
}

void step_pairs() {
    print("STEP 4: forget the threshold. How good is the ORDER of the payments?\n");
    print("  Compare every fraud with every good payment. A filled cell means: the fraud has the");
    print("  higher score, as it should.\n");
    std::string head = "  good payment:  ";
    for (std::size_t j = 0; j < SCORE.size(); ++j)
        if (!FRAUD[j]) head += f("{:>6.2f}", SCORE[j]);
    print("{}", head);
    int right = 0;
    for (std::size_t i = SCORE.size(); i-- > 0;) {  // the fraud with the highest score at the bottom
        if (!FRAUD[i]) continue;
        std::string row = f("  fraud {:.2f}     ", SCORE[i]);
        int here = 0;
        for (std::size_t j = 0; j < SCORE.size(); ++j)
            if (!FRAUD[j]) {
                row += SCORE[i] > SCORE[j] ? green("  ████") : dim("   ·  ");
                here += SCORE[i] > SCORE[j];
            }
        right += here;
        print("{}   {} of 6", row, here);
    }
    std::string walk;
    for (const int fraud : FRAUD) walk += fraud ? red(" ↑") : blue(" →");
    print("\n  {} of 24 pairs are in the right order: {} = {:.2f}. Guessing gives 0.5.", right, bold("AUC"),
          auc(SCORE, FRAUD));
    print("\n  Now start at the bottom left corner and walk down the list of payments. Go up for a");
    print("  fraud and right for a good payment:{}", walk);
    print("  You walk along the edge of the filled area. This path is the ROC curve, so the area");
    print("  under it IS the share of the pairs in the right order.");
}

void step_same_order(double miss, double block) {
    Values small = SCORE;
    for (double& s : small) s /= 10;
    const double limit = break_even(block, miss);
    const Groups first = groups_at(SCORE, FRAUD, limit), second = groups_at(small, FRAUD, limit);
    print("STEP 5: another model gives every payment a tenth of the score: 0.095, 0.090, ... 0.005.\n");
    print("  {:<16s} {:>6s} {:>28s} {:>14s}", "", "AUC", f("blocked with the limit {:.2f}", limit), "cost");
    print("  {:<16s} {:>6.2f} {:>28.0f} {:>14g}", "first model", auc(SCORE, FRAUD), first.flagged(),
          first.cost(miss, block));
    print("  {:<16s} {:>6.2f} {:>28.0f} {:>14g}", "a tenth of it", auc(small, FRAUD), second.flagged(),
          second.cost(miss, block));
    print("\n  The order is the same, so the AUC is the same. But the rule needs real probabilities: the");
    print("  first model blocks {:.0f} payments, the second one {:.0f}. A good AUC says nothing about the numbers",
          first.flagged(), second.flagged());
    print("  themselves.");
}

void step_calibration() {
    print("STEP 6: are the scores probabilities? Take payments with similar scores and count.\n");
    print("  {:<14s} {:>14s} {:>12s} {:>8s} {:>6s}", "", "average score", "really fraud", "share", "gap");
    double error = 0;
    for (const std::size_t from : {std::size_t{0}, std::size_t{5}}) {
        double score = 0, fraud = 0;
        for (std::size_t i = from; i < from + 5; ++i) {
            score += SCORE[i] / 5;
            fraud += FRAUD[i];
        }
        const double gap = std::abs(fraud / 5 - score);
        error += gap / 2;
        print("  {:<14s} {:>14.2f} {:>12s} {:>8.2f} {:>6}", from ? "payments 6–10" : "payments 1–5", score,
              f("{:.0f} of 5", fraud), fraud / 5, gap > 0.01 ? red(f("{:>6.2f}", gap)) : green(f("{:>6.2f}", gap)));
    }
    print("\n  The high scores promise too much. The average gap is the {}: {:.2f}.",
          bold("expected calibration error"), error);
    print("  (Five payments prove nothing. Real checks need hundreds in each group.)\n");
    print("  Repair the scores without changing the order. Start with the lowest score and write 1 for");
    print("  a fraud and 0 for a good payment. Whenever a number is lower than the one before it, melt");
    print("  the two into their average:\n");
    std::vector<Stair> labels;
    for (std::size_t i = SCORE.size(); i-- > 0;) {
        labels.push_back({static_cast<double>(FRAUD[i]), 1});
        std::string line;
        for (const Stair& s : rising_stairs(labels))
            for (int k = 0; k < static_cast<int>(s.n + 0.5); ++k) line += f("{:>6}", f("{:.2g}", s.value));
        print("  {:.2f} {} {}", SCORE[i], dot(FRAUD[i]), line);
    }
    print("\n  The last line is the repaired score: of the four payments with 0.25, one is a fraud.");
    print("  This is {}. (Fit it on other data than you test it with.)", bold("isotonic regression"));
}

void step_rare() {
    print("STEP 7: in our list 4 of 10 payments are fraud. In real life it is about 1 in 300. Copy");
    print("every good payment again and again, with the same score, and block from 0.50 on.\n");
    print("  {:>14s} {:>12s} {:>8s} {:>13s} {:>6s} {:>10s}", "good payments", "fraud share", "recall", "false alarms",
          "AUC", "precision");
    for (const int copies : {1, 10, 100, 200}) {
        Values s;
        Labels y;
        for (std::size_t i = 0; i < SCORE.size(); ++i) {
            s.insert(s.end(), static_cast<std::size_t>(FRAUD[i] ? 1 : copies), SCORE[i]);
            y.insert(y.end(), static_cast<std::size_t>(FRAUD[i] ? 1 : copies), FRAUD[i]);
        }
        const Groups g = groups_at(s, y, 0.5);
        print("  {:>14,d} {:>12.1%} {:>8.0%} {:>13.0%} {:>6.2f} {}", 6 * copies, 4.0 / static_cast<double>(s.size()),
              g.recall(), g.false_alarm_rate(), auc(s, y), red(f("{:>10.1%}", g.precision())));
    }
    print("\n  Recall, the false alarm rate and the AUC look inside one group, so they don't notice.");
    print("  Precision collapses: a third of very many good payments is far more than all frauds.");
    print("\nNow read \"Thresholds, ROC and AUC\" in metrics/README.md again and explain it to someone.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv,
              "Ten payments and one threshold: precision, recall, ROC, AUC and calibration, built by counting.");
    const double threshold = args.real("--threshold", 0.5, "block a payment from this score on (steps 1 and 2)");
    const double miss = args.real("--miss", MISS_COSTS, "what a missed fraud costs, in dollars");
    const double block = args.real("--block", BLOCK_COSTS, "what a blocked good sale costs, in dollars");
    args.done();
    if (!(miss > 0 && block > 0)) {
        eprint("Both costs must be positive.");
        return 2;
    }
    step_four_groups(threshold);
    next_step();
    step_two_shares(threshold);
    next_step();
    step_dollars(miss, block);
    next_step();
    step_pairs();
    next_step();
    step_same_order(miss, block);
    next_step();
    step_calibration();
    next_step();
    step_rare();
}
