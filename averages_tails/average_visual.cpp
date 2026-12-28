/// Watch an average settle, see how far off it can be, and find out how rare a large error is, one step
/// at a time.
///
///   step 1  one question after the other: the score settles, the number of lucky answers does not
///   step 2  list all 16 results of four questions: the standard error by hand
///   step 3  twenty exams with error bars: about one in twenty misses the truth
///   step 4  four times the questions, half the error
///   step 5  totals become bell curves, whatever you add up
///   step 6  how rare is "far off"? Two guarantees and the truth
///   step 7  two servers: their p90s cannot be averaged, their counts can be added
///
///     ./run averages_tails/average_visual                 (press Enter to go to the next step)
///     ./run averages_tails/average_visual --questions 1000000 --seed 7
#include <cmath>

#include "averages_tails/tails.hpp"
#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace averages_tails;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 86));
}

/// Twenty exams with n questions each; the model knows 30% of all answers. Every exam draws its score
/// and a bar of two standard errors to both sides. Returns how many bars miss the truth.
int exams(i64 n, Random& rng) {
    const double truth = 0.30, lowest = 0.15, per_column = 0.005;
    const auto column = [&](double share) { return static_cast<int>(std::lround((share - lowest) / per_column)); };
    const int width = column(0.45) + 1;
    print("  {:>6s}  {}30%{}", "score", repeat(" ", column(truth) - 1), repeat(" ", width - column(truth) - 2));
    int missed = 0;
    for (int exam = 0; exam < 20; ++exam) {
        i64 right = 0;
        for (i64 q = 0; q < n; ++q) right += rng.random() < truth;
        const double score = real(right) / real(n), se = standard_error(score, n);
        const bool miss = std::abs(score - truth) > 2 * se;
        missed += miss;
        std::string line;
        for (int c = 0; c < width; ++c) {
            const bool inside = c >= column(score - 2 * se) && c <= column(score + 2 * se);
            line += c == column(score) ? "●" : c == column(truth) ? "│" : inside ? "─" : " ";
        }
        print("  {:>6.1%}  {}{}", score, miss ? red(line) : line, miss ? red("  misses") : "");
    }
    return missed;
}

/// The share of all averages of n values in each of 48 slots, from 3 standard errors below the mean to 5 above.
std::string silhouette(const std::vector<double>& chance, i64 n) {
    const std::vector<double> total = total_of(chance, n);
    const Moments s = moments_of(total);
    std::vector<double> slot(48, 0.0);
    const double wide = 6 / s.sd;  // slots per whole number
    for (std::size_t x = 0; x < total.size(); ++x) {
        // A total is a bar that is one whole number wide. Share it between the slots that it covers. Without
        // this, a slot with two totals looks twice as tall as its neighbour with one.
        const double from = ((static_cast<double>(x) - s.mean) / s.sd + 3) * 6 - wide / 2, to = from + wide;
        for (int c = std::max(0, static_cast<int>(std::floor(from))); c < 48 && c < to; ++c)
            slot[static_cast<std::size_t>(c)] +=
                total[x] * std::max(0.0, std::min(to, c + 1.0) - std::max(from, static_cast<double>(c))) / wide;
    }
    return sparkline(slot, 0, *std::max_element(slot.begin(), slot.end()));
}

std::string listed(std::vector<double> ms) {
    std::sort(ms.begin(), ms.end());
    std::string s;
    for (const double x : ms) s += f("{:g} ", x);
    return s;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Averages settle, errors shrink, tails get rare: step by step.");
    const i64 questions = args.integer("--questions", 100000, "how many questions are asked in step 1");
    const i64 seed = args.integer("--seed", 1, "another seed gives other luck");
    args.done();
    if (questions < 10 || questions > 1'000'000'000) {
        eprint("--questions must be between 10 and 1,000,000,000");
        return 2;
    }
    Random rng(seed);

    print("STEP 1: ask a model one question after the other. It is right half of the time.\n");
    print("  Before you go on: does the NUMBER of right answers come closer and closer to half?\n");
    print("  {:>10s} {:>9s} {:>9s} {:>14s} {:>18s} {:>14s}", "questions", "right", "score", "typical miss",
          "right minus half", "typical size");
    i64 right = 0, next = 10;
    for (i64 n = 1; n <= questions; ++n) {
        right += rng.random() < 0.5;
        if (n != next && n != questions) continue;
        while (next <= n) next *= 10;
        print("  {:>10,} {:>9,} {:>9.2%} {:>14s} {:>+18.1f} {:>14s}", n, right, real(right) / real(n),
              f("± {:.2%}", standard_error(0.5, n)), real(right) - real(n) / 2,
              f("± {:.0f}", 0.5 * std::sqrt(real(n))));
    }
    print("\n  The {} settles at 50%. The number of extra right answers does {} settle: its typical", green("score"),
          bold("not"));
    print("  size grows like √n. But the score divides it by n, and √n / n = 1/√n goes to 0.");
    print("  Luck is not paid back. It is diluted. That is the law of large numbers.");
    next_step();

    print("STEP 2: how far off is a score of only four questions? List all 16 results (● right, ○ wrong).\n");
    double squares = 0;
    for (int yes = 0; yes <= 4; ++yes) {
        std::string lists;
        int count = 0;
        for (int bits = 0; bits < 16; ++bits) {
            std::string one;
            int ones = 0;
            for (int i = 0; i < 4; ++i) {
                one += bits >> i & 1 ? "●" : "○";
                ones += bits >> i & 1;
            }
            if (ones == yes) {
                lists += one + "  ";
                ++count;
            }
        }
        const double off = yes / 4.0 - 0.5;
        squares += count * off * off;
        print("  score {:.2f}   {}   {} × {:.4f}", yes / 4.0, ljust(lists, 36), count, off * off);
    }
    print("\n  The last column: how many lists × the squared distance from the truth, 0.5.");
    print("  Together {:g}, so the average squared distance is {:g}/16, and its root is {}.", squares, squares,
          green(f("{:.2f}", std::sqrt(squares / 16))));
    print("  One question alone is always 0.5 off. Four questions: 0.25 = 0.5/√4. Not 0.5/4.");
    print("  This typical distance of an average from the truth is its {}.", bold("standard error"));
    next_step();

    print("STEP 3: twenty exams with 216 questions each. The model really knows 30% of the answers.");
    print("  Nobody can see that. Each exam reports its score ± 2 standard errors.\n");
    const int first = exams(216, rng);
    print("\n  {} of the 20 bars miss the truth. In the long run it is about 1 in 20.", first);
    print("  One standard error is √(0.3 · 0.7 / 216) = {:.1f} points.", 100 * standard_error(0.3, 216));
    next_step();

    print("STEP 4: the same with 864 questions, four times as many.\n");
    const int second = exams(864, rng);
    print("\n  The bars are {} as long: one standard error is now {:.1f} points. {} of 20 miss this time;",
          green("half"), 100 * standard_error(0.3, 864), second);
    print("  in the long run it is still 1 in 20. More questions make the bars shorter, not safer.");
    next_step();

    print("STEP 5: what shape do totals have? First a die, then the purchases of shop visitors.\n");
    for (const i64 n : {1, 2, 3, 10}) {
        const std::vector<double> total = total_of(die(), n);
        const std::vector<double> bars(total.begin() + static_cast<std::ptrdiff_t>(n), total.end());
        print("  {:>4d} {}  {}", n, n == 1 ? "die     " : "dice    ",
              sparkline(bars, 0, *std::max_element(bars.begin(), bars.end())));
    }
    print("\n  Four of five visitors buy nothing, one of a hundred buys 20 things:\n");
    for (const i64 n : {1, 10, 100, 1000})
        print("  {:>4d} {}  {}", n, n == 1 ? "visitor " : "visitors", silhouette(purchases(), n));
    print("  {:>14s} {:<18s}^ the mean", "", "");
    print("\n  Flat or very lopsided: add up enough independent values and you get a bell. This is the");
    print("  {}. The lopsided shape only needs more of them.", bold("central limit theorem"));
    next_step();

    print("STEP 6: a model that is right half of the time answers 100 questions. How often is its score far off?\n");
    print("  {:>16s} {:>22s} {:>22s} {:>14s}", "off by at least", "Chebyshev guarantees", "Hoeffding guarantees",
          "the truth");
    for (const double margin : {0.05, 0.10, 0.15, 0.20, 0.30})
        print("  {:>16s} {:>22s} {:>22s} {:>14.2g}", f("{:.0f} points", margin * 100),
              f("at most {:.2g}", chebyshev(0.5, 100, margin)), f("at most {:.2g}", hoeffding(100, margin)),
              miss(100, 0.5, margin));
    print("\n  Both limits hold without knowing the shape. Chebyshev falls like 1/margin², Hoeffding like");
    print("  e^(-2 n margin²), which is far smaller for large errors. It needs independent values that lie");
    print("  between 0 and 1.");
    next_step();

    print("STEP 7: two servers, ten requests each, in ms. p90 = the value that 90% do not exceed:");
    print("  the 9th of 10 sorted values, the 18th of 20.\n");
    const std::vector<double> a(10, 10.0);
    for (const int slow : {2, 5}) {
        std::vector<double> b(10, 10.0);
        std::fill(b.begin(), b.begin() + slow, 100.0);
        const std::vector<double> all = together(a, b);
        print("  A    {:<54s} p90 = {:g}", listed(a), percentile_by_count(a, 0.9));
        print("  B    {:<54s} p90 = {:g}", listed(b), percentile_by_count(b, 0.9));
        print("  all  {:<54s} p90 = {}\n", "", bold(f("{:g}", percentile_by_count(all, 0.9))));
    }
    print("  Both times the servers report 10 and 100. The real p90 is 10 the first time and 100 the");
    print("  second time. So {} can find it from the two p90s. Averaging them gives 55 ms,", red("no formula"));
    print("  which no request ever took. What does work is adding counts:\n");
    print("  {:>12s} {:>14s} {:>14s}", "", "up to 10 ms", "11 to 100 ms");
    for (const int slow : {2, 5}) {
        print("  {:>12s} {:>14d} {:>14d}", "server A", 10, 0);
        print("  {:>12s} {:>14d} {:>14d}", "server B", 10 - slow, slow);
        print("  {:>12s} {:>14d} {:>14d}   the 18th of 20 is {}\n", "together", 20 - slow, slow,
              green(slow == 2 ? "in the first bucket" : "in the second bucket"));
    }
    print("Now read averages_tails/README.md again and explain each step to someone.");
}
