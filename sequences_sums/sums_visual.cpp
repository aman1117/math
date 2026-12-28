/// The whole module in eight steps, with numbers that you can check in your head.
///
///   step 1  1 + 2 + ... + n: two staircases make a rectangle
///   step 2  retries: every number is the one before it, times the share that fails
///   step 3  multiply, subtract, and almost everything cancels
///   step 4  clients that never give up: a list without an end that still has a sum
///   step 5  1 + 1/2 + 1/3 + ...: every doubling adds about 0.69
///   step 6  a rule that uses its own result: where does it settle?
///   step 7  running totals: any window with one subtraction
///   step 8  a number that only goes up: the newest version always wins
///
///     ./run sequences_sums/sums_visual                         (press Enter to go to the next step)
///     ./run sequences_sums/sums_visual --fail 0.5 --tries 3    other numbers for steps 2 to 4
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "sequences_sums/sums.hpp"

using namespace lab;
using namespace sequences_sums;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// 1000, 1.6, 0.32: no zeros at the end. A tiny number is shown as 1e-06, not as 0.
std::string number(double x) { return f("{:g}", x); }

/// A mark at the place of x on a line from lo to hi.
std::string on_a_line(double x, double lo, double hi, const std::string& mark) {
    return repeat(" ", std::lround((x - lo) / (hi - lo) * 40)) + mark;
}

void staircases() {
    const int n = 6;
    print("STEP 1: an agent sends the whole conversation again in every step. Step 1 sends 1 page,");
    print("  step 2 sends 2 pages, and so on. How many pages are sent in {} steps?\n", n);
    print("  Put a second staircase (light) upside down next to the first one (dark):\n");
    for (int k = 1; k <= n; ++k)
        print("    step {}  {}{}   {} + {} = {}", k, blue(repeat("██", k)), dim(repeat("░░", n + 1 - k)), k, n + 1 - k,
              n + 1);
    print("\n  Every row has {} blocks. {} rows are {} blocks, and half of them are ours: {}.", n + 1, n, n * (n + 1),
          green(f("{}", n * (n + 1) / 2)));
    print("  In general: 1 + 2 + ... + n = {}.\n", bold("n · (n + 1) / 2"));
    print("  Now guess: 10 steps send 55 pages. What do 20 steps send: 110?");
    pause("  [Enter] show ");
    for (const int m : {10, 20, 40})
        print("    {:>2} steps: {:>4} pages  {}", m, m * (m + 1) / 2, blue(bar(m * (m + 1) / 2.0, 820, 40)));
    print("  Twice as many steps cost almost {} times as much.", bold("four"));
}

void retries(double fail, int tries) {
    print("STEP 2: 1000 users click. {:g}% of all calls fail, and every client may try {} time{}.", fail * 100, tries,
          tries == 1 ? "" : "s");
    print("  Guess first: how much load do the retries add?\n");
    double calls = 1000, sum = 0;
    for (int k = 1; k <= tries; ++k) {
        sum += calls;
        print("    try {}: {:>8} calls  {:<30} {} fail", k, number(calls), blue(bar(calls, 1000, 30)),
              number(calls * fail));
        calls *= fail;
    }
    print("\n  Together {} calls: {:.4g} times the load without failures.", green(number(sum)), sum / 1000);
    print("  Every number is the one before it times {:g}. Such a list is called {}.", fail, bold("geometric"));
}

void cancel(double fail, int tries) {
    print("STEP 3: add that list without adding. Multiply every number by {:g}: each one becomes", fail);
    print("  the NEXT one. So both lines contain the same numbers, only shifted:\n");
    std::string top = "1000", low = repeat(" ", 4), left = bold("1000");
    double x = 1000;
    for (int k = 1; k <= tries; ++k) {
        x *= fail;
        const std::string t = " + " + number(x), gap = repeat(" ", static_cast<long long>(utf8_len(t)));
        const bool last = k == tries;  // the term that the first line does not have any more
        top += last ? "" : " + " + dim(number(x));
        low += last ? " + " + red(bold(number(x))) : (k == 1 ? "   " : " + ") + dim(number(x));
        left += last ? red(bold(" - " + number(x))) : gap;
    }
    print("            S = {}", top);
    print("    {:>5} · S = {}", number(fail), low);
    print("    {}   subtract", repeat("-", 64));
    print("    {:>5} · S = {}", number(1 - fail), left);
    if (fail == 1) {
        print("\n  With 100% failures nothing is left: 0 = 0. That says nothing about S. But then all terms");
        print("  are equal, and you can simply count them: {} · 1000 = {}.", tries, green(number(1000.0 * tries)));
        return;
    }
    print("            S = {} / {} = {}", number(1000 - x), number(1 - fail), green(number((1000 - x) / (1 - fail))));
    print("\n  Only the two ends survive: {}.", bold("(first term - first missing term) / (1 - ratio)"));
}

void endless(double fail) {
    print("STEP 4: now the clients never give up. The list has no end. Is the load without limit?\n");
    if (fail < 1) {
        const double limit = endless_sum(1000, fail);
        print("  {:>9} {:>12} {:>14} {:>16}", "tries", "calls so far", "still missing", "share missing");
        for (const int n : {1, 2, 3, 4, 6, 10, 20, 40}) {
            const double s = geometric_sum(1000, fail, n);
            print("  {:>9} {:>12.3f} {:>14.6f} {:>15.4f}%", n, s, limit - s, (limit - s) / limit * 100);
        }
        print("\n  The missing term shrinks to nothing. What is left: 1000 / (1 - {:g}) = {}.\n", fail,
              green(number(limit)));
    } else {
        print("  With 100% failures it is: every round adds 1000 calls, so 1000, 2000, 3000 and so on.\n");
    }
    print("  Calls per request, for other failure rates: 1 / (1 - rate)");
    for (const double p : {0.01, 0.2, 0.5, 0.8, 0.9})
        print("    {:>4.0f}%  {:>6.2f}  {}", p * 100, 1 / (1 - p),
              p < 0.6 ? green(bar(1 / (1 - p), 10, 40)) : red(bar(1 / (1 - p), 10, 40)));
    print("    100%  {}", red("no limit: every round adds 1000 more"));
    print("  Flat at the left, steep at the right: retries are cheap until the service is in trouble.");
}

void harmonic_blocks() {
    print("STEP 5: 1 + 1/2 + 1/3 + 1/4 + ... These terms shrink too. Does this sum have a limit?\n");
    print("  Cut the list into blocks. Every block has twice as many terms as the one before it,");
    print("  and its terms are about half as large.\n");
    print("  {:>18} {:>9} {:>12} {:>18}", "terms", "block", "sum so far", "ln n + 0.5772");
    double sum = 1;
    print("  {:>18} {:>9} {:>12.3f} {:>18.3f}   {}", "1", "1.000", sum, harmonic_shortcut(1), blue(bar(sum, 9, 22)));
    for (int lo = 1; lo < 4096; lo *= 2) {
        const double block = harmonic(2 * lo) - harmonic(lo);
        sum += block;
        const std::string terms = lo == 1 ? "1/2" : f("1/{} ... 1/{}", lo + 1, 2 * lo);
        print("  {:>18} {:>9.3f} {:>12.3f} {:>18.3f}   {}", terms, block, sum, harmonic_shortcut(2 * lo),
              blue(bar(sum, 9, 22)));
    }
    print("\n  Every block adds about 0.69 and never less than 0.5. So the sum has {} limit.", bold("no"));
    print("  But it is slow. It counts doublings, and that is what a logarithm does.");
}

void settle() {
    print("STEP 6: a memory cell keeps 90% of its value and adds 0.2, again and again: x = 0.9 · x + 0.2");
    print("  One cell starts at 0, another one at 5. Where are they after 40 steps?\n");
    const auto rule = [](double x) { return 0.9 * x + 0.2; };
    const List low = iterate(0, 40, rule), high = iterate(5, 40, rule);
    print("  {:>4} {:>8} {:>8}   0{}2{}5", "step", "from 0", "from 5", repeat(" ", 15), repeat(" ", 23));
    for (const std::size_t t : {0, 1, 2, 3, 5, 10, 20, 40}) {
        const std::string a = on_a_line(low[t], 0, 5, blue("●"));
        const auto from = std::lround(low[t] / 5 * 40), to = std::lround(high[t] / 5 * 40);
        print("  {:>4} {:>8.3f} {:>8.3f}   {}{}", t, low[t], high[t], a,
              to > from ? repeat(" ", to - from - 1) + red("●") : "");
    }
    print("\n  Both go to {}. There the cell loses 10% of 2 = 0.2 and gets 0.2: nothing changes.", green("2"));
    print("  To find such a point, solve x = 0.9 · x + 0.2. The distance to it shrinks by 10% per step.");
}

void windows() {
    print("STEP 7: requests per minute. How many came in the minutes 4 to 6?\n");
    const List x = {3, 1, 4, 1, 5, 9, 2, 6}, p = running_total(x);
    out("  {:<16}", "minute");
    for (std::size_t j = 0; j <= x.size(); ++j) out("{:>5}", j);
    out("\n  {:<16}{:>5}", "requests", "");
    for (std::size_t i = 0; i < x.size(); ++i)
        out("{}", i >= 3 && i <= 5 ? yellow(f("{:>5.0f}", x[i])) : f("{:>5.0f}", x[i]));
    out("\n  {:<16}", "running total");
    for (std::size_t j = 0; j < p.size(); ++j)
        out("{}", j == 3 || j == 6 ? green(f("{:>5.0f}", p[j])) : f("{:>5.0f}", p[j]));
    print("\n\n  Add them: 1 + 5 + 9 = 15. Or take two running totals: 23 - 8 = {}.", green("15"));
    print("  The first way takes longer for a longer window. The second one is always one subtraction,");
    print("  also for a window of a whole month.");
}

void newest_wins() {
    print("STEP 8: a cache receives changes of one row, mixed up and some of them twice.");
    print("  It remembers one number: the largest version so far.\n");
    const List arrives = {1, 3, 2, 4, 4, 3, 6, 5}, top = largest_so_far(arrives);
    print("  {:>8} {:>15}", "version", "largest so far");
    for (std::size_t i = 0; i < arrives.size(); ++i) {
        const bool take = i == 0 || arrives[i] > top[i - 1];
        print("  {:>8.0f} {:>15.0f}   {:<10} {}", arrives[i], top[i], take ? green("take it") : red("too old"),
              bar(top[i], 6, 24));
    }
    print("\n  The bar never gets shorter. So a \"too old\" is final: no later message can change it.");
    print("  In every order of arrival the cache ends with version 6.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Sums and sequences, step by step.");
    const double fail = args.real("--fail", 0.2, "share of the calls that fail (0 to 1), for steps 2 to 4");
    const i64 most = args.integer("--tries", 4, "how often a client tries (1 to 7)");
    args.done();
    if (!(fail >= 0 && fail <= 1) || most < 1 || most > 7) {  // written so that "nan" fails too
        print("--fail must be between 0 and 1, and --tries between 1 and 7");
        return 2;
    }
    const int tries = static_cast<int>(most);

    staircases();
    next_step();
    retries(fail, tries);
    next_step();
    cancel(fail, tries);
    next_step();
    endless(fail);
    next_step();
    harmonic_blocks();
    next_step();
    settle();
    next_step();
    windows();
    next_step();
    newest_wins();
    print("\nNow change the numbers: ./run sequences_sums/sums_visual --fail 0.9 --tries 6");
}
