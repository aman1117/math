/// One A/B test from the first number to the decision, one step at a time.
///
///   step 1  the result: 15% against 25%. Is that luck?
///   step 2  build a world in which nothing happened: mix all visitors and split them again
///   step 3  count how often that world looks like your result: the p-value
///   step 4  1,000 tests of two equal pages: the 5% that are wrong
///   step 5  1,000 tests of a page that is really better: how many notice it?
///   step 6  look every day and stop when it looks good
///   step 7  five questions before you believe a result
///
///     ./run inference/ab_test_visual                 (press Enter to go to the next step)
///     ./run inference/ab_test_visual --seed 7        other visitors, other luck
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "inference/worlds.hpp"

using namespace lab;
using namespace inference;

namespace {

constexpr int VISITORS = 200, BUY_A = 30, BUY_B = 50;

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// Mix all visitors of both pages and give the first half to page A. Returns the buyers of page A.
int mix_and_split(Random& rng) {
    std::vector<int> buys(2 * VISITORS, 0);
    std::fill(buys.begin(), buys.begin() + BUY_A + BUY_B, 1);
    rng.shuffle(buys);
    return static_cast<int>(std::count(buys.begin(), buys.begin() + VISITORS, 1));
}

/// 1,000 tests as 1,000 dots. The filled ones are "significant".
void show_dots(const std::vector<bool>& significant, bool good) {
    for (std::size_t row = 0; row < 20; ++row) {
        std::string line = "    ";
        for (std::size_t i = 50 * row; i < 50 * (row + 1); ++i)
            line += significant[i] ? (good ? green("●") : red("●")) : dim("·");
        print("{}", line);
    }
}

/// 1,000 A/B tests with real visitors: which of them give p < 5%?
std::vector<bool> thousand_tests(int visitors, double rate_a, double rate_b, Generator& rng) {
    std::vector<bool> out;
    for (int t = 0; t < 1000; ++t) {
        const double a = static_cast<double>(rng.binomial(visitors, rate_a)),
                     b = static_cast<double>(rng.binomial(visitors, rate_b));
        const Comparison c = compare_shares(a, visitors, b, visitors);
        out.push_back(c.se > 0 && c.p() < 0.05);
    }
    return out;
}
int how_many(const std::vector<bool>& v) { return static_cast<int>(std::count(v.begin(), v.end(), true)); }

/// A z-score between -4 and 4 as a mark on a line, with the two limits.
std::string on_the_line(double z, bool alarm) {
    const auto column = [](double v) {
        return static_cast<std::size_t>(std::lround((std::clamp(v, -4.0, 4.0) + 4) * 6));
    };
    std::vector<std::string> cells(49, " ");
    cells[column(0)] = dim("┊");
    cells[column(-1.96)] = cells[column(1.96)] = yellow("│");
    cells[column(z)] = alarm ? red("●") : "●";
    return join(cells, "");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "One A/B test from the first number to the decision.");
    const i64 seed = args.integer("--seed", 1, "another seed gives other visitors");
    args.done();
    Random rng(seed);
    Generator fast(static_cast<u64>(seed));

    print("STEP 1: the result. 200 visitors saw page A, and 200 others saw page B.\n");
    print("  page A   {} of {} bought   15%   {}", BUY_A, VISITORS, bar(15, 30, 36));
    print("  page B   {} of {} bought   25%   {}", BUY_B, VISITORS, bar(25, 30, 36));
    print("\n  B is 10 points better. Is the page better, or did it just get the better visitors?");
    print("  Write down a guess: if both pages were equally good, how often would the two groups");
    print("  still be 10 points apart, or more? Once in 5 tests, once in 50, once in 1,000?");
    next_step();

    print("STEP 2: build a world in which nothing happened.\n");
    print("  If the page does not matter, the same {} people would have bought on either page. So", BUY_A + BUY_B);
    print("  mix all 400 visitors and split them again into two groups of 200. Now every difference");
    print("  between the groups is luck, because nothing else is left.\n");
    print("  {:>5s} {:>12s} {:>12s} {:>14s}", "mix", "A bought", "B bought", "B - A");
    for (int i = 1; i <= 8; ++i) {
        const int a = mix_and_split(rng), b = BUY_A + BUY_B - a;
        const int points = 100 * (b - a) / VISITORS;
        print("  {:>5d} {:>12d} {:>12d} {:>+7d} points   {}", i, a, b, points, repeat(" ", points + 14) + "●");
    }
    print("\n  Luck alone moves the two numbers apart by a few points, in both directions.");
    next_step();

    print("STEP 3: do it 10,000 times and count.\n");
    std::vector<int> times(61, 0);  // how often B - A was -30, -29, ..., 30 points
    int extreme = 0;
    for (int i = 0; i < 10000; ++i) {
        const int points =
            (BUY_A + BUY_B) / 2 - mix_and_split(rng);  // one buyer more or less moves both groups: 1 point
        ++times[static_cast<std::size_t>(std::clamp(points + 30, 0, 60))];
        extreme += std::abs(points) >= 10;
    }
    const int top = *std::max_element(times.begin(), times.end());
    for (int points = -13; points <= 13; ++points) {
        const int n = times[static_cast<std::size_t>(points + 30)];
        const std::string line = f("  {:>+4d} points {:>5d}  {}", points, n, bar(n, top, 48));
        print("{}", std::abs(points) >= 10 ? red(line) : line);
    }
    const Comparison real = compare_shares(BUY_A, VISITORS, BUY_B, VISITORS);
    print("\n  Red: at least as far apart as your result. That is {} of 10,000, or {}.", extreme,
          bold(f("{:.1%}", extreme / 10000.0)));
    print("  This share is the {}: how often a world without any effect looks like your data.", bold("p-value"));
    print("  A formula finds almost the same without mixing: the difference is {:.0f} points, its standard",
          100 * real.difference);
    print("  error is {:.0f} points, so z = {:.1f}, and a bell curve is that far out in {:.1%} of all cases.",
          100 * real.se, real.z(), real.p());
    print("  (Buyers are whole numbers and the bell curve is smooth, so the two differ a little.)");
    next_step();

    print("STEP 4: what does \"p < 5%\" promise? 1,000 tests in which both pages are THE SAME.\n");
    const std::vector<bool> equal = thousand_tests(VISITORS, 0.2, 0.2, fast);
    show_dots(equal, false);
    print("\n  Every dot is one test. The {} red ones say \"significant\", and all of them are wrong.",
          how_many(equal));
    print("  About 5% false alarms: you chose that number when you chose the limit z = 1.96.");
    print("  Test two equal pages on purpose (an A/A test) to see whether your own tools keep it.");
    next_step();

    print("STEP 5: now page B is REALLY 10 points better. 1,000 tests with 200 visitors per page.\n");
    const std::vector<bool> better = thousand_tests(VISITORS, 0.15, 0.25, fast);
    show_dots(better, true);
    print("\n  {} tests find it. The others miss a real improvement of 10 points! \"Not significant\"",
          how_many(better));
    print("  does not mean \"no effect\". The share that is found is called {}. New tests for each size:\n",
          bold("power"));
    for (const int n : {50, 100, 200, 250, 400}) {
        const int found = how_many(thousand_tests(n, 0.15, 0.25, fast));
        print("  {:>5d} visitors per page: {:>4d} of 1,000   {}", n, found, green(bar(found, 1000, 40)));
    }
    print("\n  The rule 16 · 0.2 · 0.8 / 0.10² = {:.0f} visitors per page gives about 80%.", 16 * 0.16 / 0.01);
    print("  An effect of 5 points would need 4 times as many. Decide this BEFORE the test.");
    next_step();

    print("STEP 6: the pages are the same again, but now you look every day for 20 days. Here is one of the");
    print("  tests that fool you. (I looked for one. How common they are is counted below.)\n");
    int day = 0;
    Values path;
    while (day < 5 || day > 12 || path[static_cast<std::size_t>(day - 1)] < 2.1 || path.back() > 1.2) {
        path = watch(20, 0, fast);
        day = first_stop(path, same_limit(20));
    }
    print("  {:>8s}   {}{}{}", "", ljust("  -4", 12), ljust("-1.96", 12) + ljust("0", 10), "+1.96        +4");
    for (int k = 1; k <= 20; ++k) {
        const double z = path[static_cast<std::size_t>(k - 1)];
        print("  day {:>4d}   {}{}", k, on_the_line(z, std::abs(z) > 1.96),
              k == day ? red("  <- \"significant!\"") : "");
    }
    int alarms = 0;
    for (int t = 0; t < 1000; ++t) alarms += first_stop(watch(20, 0, fast), same_limit(20)) > 0;
    print("\n  Whoever stops on day {} announces a success. On day 20 it is gone. Of 1,000 new tests of two", day);
    print("  equal pages, {} pass a limit on some day, instead of 50. Look once, at the end, or use a",
          bold(f("{}", alarms)));
    print("  rule that is made for many looks (./run inference/peeking).");
    next_step();

    print("STEP 7: five questions before you believe \"significant\".\n");
    print("  1. Was the number of visitors fixed before the start?      {}", cyan("Peeking"));
    print("  2. How many metrics and variants did you look at?          {}", cyan("Many tests at once"));
    print("  3. Are the groups as large as planned?                     {}", cyan("Chi-square: do the counts fit?"));
    print("  4. Is every row of the data an independent visitor?        {}", cyan("Comparing two groups"));
    print("  5. Did chance decide who saw which page, and nothing else? {}", cyan("Cause or coincidence"));
    print("\nThe names on the right are lessons of inference/README.md. Read \"Tests and p-values\" again and");
    print("explain to someone why the p-value is NOT the probability that the pages are equal.");
}
