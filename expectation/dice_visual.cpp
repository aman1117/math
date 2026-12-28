/// Watch an average and a standard deviation grow out of dice rolls, one step at a time.
///
///   step 1  roll a die and keep a running average: it settles at the expected value
///   step 2  how far is each face from that average? (the deviations cancel)
///   step 3  square them, average the squares: the variance
///   step 4  undo the square: the standard deviation, a typical distance
///   step 5  the guarantee: how many values can be far away?
///   step 6  add two dice: variances add, standard deviations don't
///
///     ./run expectation/dice_visual                 (press Enter to go to the next step)
///     ./run expectation/dice_visual --rolls 100000 --seed 7
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 74));
}

/// Position of a value on a line from 1 to 6, drawn as text.
std::string on_a_line(double x, const std::string& mark) {
    const int at = static_cast<int>(std::lround((x - 1) / 5 * 50));
    return repeat(" ", at) + mark;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Expected value, variance and standard deviation, built from dice rolls.");
    const i64 rolls = args.integer("--rolls", 10000, "how often the die is rolled");
    const i64 seed = args.integer("--seed", 1, "another seed gives other rolls");
    args.done();
    if (rolls < 1 || rolls > 1000000000) {
        eprint("--rolls must be between 1 and 1,000,000,000");
        return 2;
    }
    Random rng(seed);

    print("STEP 1: roll a die again and again and keep the average of all rolls so far.\n");
    print("  Before you go on: what number will the average settle at?\n");
    print("  {:>8s} {:>6s} {:>12s}", "roll", "face", "average");
    double sum = 0, squares = 0;
    i64 next = 1;
    for (i64 n = 1; n <= rolls; ++n) {
        const double x = static_cast<double>(rng.randint(1, 6));
        sum += x;
        squares += (x - 3.5) * (x - 3.5);
        const double average = sum / static_cast<double>(n);
        if (n <= 5 || n == next || n == rolls)
            print("  {:>8,} {:>6d} {:>12.4f}   {}", n, static_cast<int>(x), average, on_a_line(average, "●"));
        while (next <= n) next *= 10;
    }
    print("\n  It jumps around at first and then settles near {}. We can predict that number", green("3.5"));
    print("  without rolling: every face has probability 1/6, so the expected value is");
    print("      1·1/6 + 2·1/6 + 3·1/6 + 4·1/6 + 5·1/6 + 6·1/6 = 21/6 = {}", green("3.5"));
    print("  No single roll can ever show 3.5. It is the balance point, not a prediction of one roll.");
    next_step();

    print("STEP 2: how far is each face from 3.5?\n");
    for (int x = 1; x <= 6; ++x)
        print("  face {}   distance {:>5}   {}", x, f("{:+.1f}", x - 3.5),
              x < 3.5 ? red(bar(3.5 - x, 2.5, 20)) : green(bar(x - 3.5, 2.5, 20)));
    print("\n  Add them: -2.5 - 1.5 - 0.5 + 0.5 + 1.5 + 2.5 = {}.", bold("0"));
    print("  That always happens: the average is the balance point, so the minus side cancels");
    print("  the plus side. The plain average of the distances can't measure spread.");
    next_step();

    print("STEP 3: square each distance. A square is never negative, so nothing cancels.\n");
    double total = 0;
    for (int x = 1; x <= 6; ++x) {
        const double d = x - 3.5;
        total += d * d;
        print("  face {}   {:>4.1f}² = {:>5.2f}   {}", x, std::abs(d), d * d, bar(d * d, 6.25, 25));
    }
    print("\n  The sum is {:.2f}. Its average over the 6 faces is {:.2f} / 6 = {}: the {}.", total, total,
          green(f("{:.3f}", total / 6)), bold("variance"));
    print("  Why divide by 6? Because it is an average. Write every face down twice and the sum");
    print("  doubles, although the die is just as spread out as before. Dividing by the number of");
    print("  values makes the result independent of how many values you wrote down.");
    print("  Your {:,} roll{} give{} {:.3f}.", rolls, rolls == 1 ? "" : "s", rolls == 1 ? "s" : "",
          squares / static_cast<double>(rolls));
    next_step();

    const double sd = std::sqrt(total / 6);
    print("STEP 4: the variance is in \"squared points\". Take the square root to get back to points.\n");
    print("  {} = √{:.3f} = {}\n", bold("standard deviation"), total / 6, green(f("{:.3f}", sd)));
    print("  1         2         3   3.5   4         5         6");
    print("  {}", on_a_line(1, repeat("─", 51)));
    print("  {}", on_a_line(3.5 - sd, green("├" + repeat("─", 16) + "┼" + repeat("─", 16) + "┤")));
    print("  {}", on_a_line(3.1, "3.5 ± 1.7"));
    print("\n  Read it as: a typical roll is about 1.7 points away from 3.5.");
    print("  The true distances are 2.5, 1.5, 0.5, 0.5, 1.5, 2.5, so 1.7 is a fair summary.");
    next_step();

    print("STEP 5: what does it guarantee? Take ANY 100 numbers with standard deviation 10.\n");
    print("  Their squared distances add up to 100 × 10² = {}. That is a fixed budget.", bold("10,000"));
    print("  A value that is more than 20 (two standard deviations) away uses up more than");
    print("  20² = 400 of it. How many such values fit into the budget?\n");
    for (const int k : {5, 15, 24, 25}) {
        const double used = k * 400.0;
        print("  {:>2d} values × 400 = {:>6,.0f}  {}{}  {}", k, used,
              k < 25 ? green(bar(used, 10000, 25)) : red(bar(used, 10000, 25)), repeat("░", 25 - k),
              k < 25 ? "fits" : red("nothing left, but each of them needs MORE than 400"));
    }
    print("\n  So fewer than 25 of the 100 can be that far away, whatever the numbers are.");
    print("  In general at most 1/k² of all values are more than k standard deviations away.");
    print("  This is why the standard deviation measures spread: it limits how much can be far out.");
    next_step();

    print("STEP 6: roll TWO dice and add them. Is the spread twice as large?\n");
    std::vector<int> count(13, 0);
    double v2 = 0;
    for (int a = 1; a <= 6; ++a)
        for (int b = 1; b <= 6; ++b) {
            ++count[static_cast<std::size_t>(a + b)];
            v2 += (a + b - 7.0) * (a + b - 7.0) / 36;
        }
    for (int s = 2; s <= 12; ++s)
        print("  sum {:>2d}  {:>2d} of 36  {}", s, count[static_cast<std::size_t>(s)],
              bar(count[static_cast<std::size_t>(s)], 6, 24));
    print("\n  variance: one die {:.3f}, two dice {:.3f} = 2 × {:.3f}        {}", total / 6, v2, total / 6,
          green("variances add"));
    print("  standard deviation: {:.3f} → {:.3f} = √2 × {:.3f}, not 2 ×    (a high roll and a low roll", sd,
          std::sqrt(v2), sd);
    print("  often cancel: 6 + 1 = 7 is right in the middle)");
    print("\nNow read \"Standard deviation\" in expectation/README.md again and explain it to someone.");
}
