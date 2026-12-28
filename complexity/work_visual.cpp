/// Watch work being counted, one step for each lesson of this module.
///
///   step 1  loops after each other and inside each other: count the squares
///   step 2  two plans for one join: small and large tables have different winners
///   step 3  halving: find a number in a sorted list
///   step 4  an array that doubles: a few expensive appends, and who pays for them
///   step 5  sorting by merging, and the best 10 without sorting
///   step 6  remembering: write a text with and without a cache, turn one word into another
///   step 7  a greedy rule against all possible orders
///   step 8  more and more workers
///
///     ./run complexity/work_visual                   (press Enter to go to the next step)
///     ./run complexity/work_visual --find 50 --from kitten --to sitting --alone 0.02
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "complexity/counted.hpp"

using namespace lab;
using namespace complexity;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 84));
}

void loops() {
    print("STEP 1: count the runs of the innermost line. Each run is one ■.\n");
    int runs = 0;
    for (int click = 1; click <= 3; ++click) {
        out("  click {}  ", click);
        for (int user = 1; user <= 4; ++user) {
            ++runs;
            out("■ ");
        }
        print("{}", click == 2 ? "      a loop INSIDE a loop: 3 rows of 4" : "");
    }
    print("  3 × 4 = {} comparisons: every click with every user\n", bold(f("{}", runs)));
    print("            ■ ■ ■ | ■ ■ ■ ■      two loops ONE AFTER THE OTHER: one row");
    print("  3 + 4 = {} steps: read all clicks, then all users\n", bold("7"));
    runs = 0;
    for (int round = 1; round <= 4; ++round) {
        out("  round {}  ", round);
        for (int step = 1; step <= round; ++step) {
            ++runs;
            out("■ ");
        }
        print("{}", round == 2 ? "          the inner loop GROWS: a staircase" : "");
    }
    print("  1 + 2 + 3 + 4 = {} steps: half of a 4 × 5 rectangle", bold(f("{}", runs)));
}

void two_plans() {
    print("STEP 2: join two tables with n rows each.\n");
    print("  Plan A compares every row with every row: n² comparisons.");
    print("  Plan B builds a hash table: only 2n steps, but each costs as much as 50 comparisons.");
    print("  Before you read on: which plan wins for 10 rows, and which for 10,000 rows?\n");
    print("  {:>10s} {:>14s} {:>12s}", "n", "plan A", "plan B");
    for (const double n : {4.0, 10.0, 50.0, 100.0, 200.0, 1000.0, 10000.0}) {
        const double a = compare_all(n), b = hash_and_look_up(n);
        print("  {:>10,.0f} {:>14,.0f} {:>12,.0f}   {}", n, a, b,
              a < b   ? blue(f("A is {:g} times cheaper", b / a))
              : a > b ? green(f("B is {:g} times cheaper", a / b))
                      : bold("equal"));
    }
    print("\n  For small n the price of one step decides, for large n the growth. Go from 100 to 200:");
    print("  A costs 4 times as much, B only 2 times. That is what O(n²) and O(n) say, and all they say.");
}

void halving(i64 x) {
    const std::vector<i64> sorted = {2, 3, 5, 8, 12, 17, 21, 23, 30, 34, 41, 47, 53, 60, 71};
    print("STEP 3: find the first number that is at least {}. (Another one: --find 50)\n", bold(f("{}", x)));
    std::vector<Look> looks;
    const int at = first_at_least(sorted, x, &looks);
    for (std::size_t k = 0; k < looks.size(); ++k) {
        const Look& l = looks[k];
        out("  look {} ", k + 1);
        for (int i = 0; i < 15; ++i)
            out("{}", i < l.from || i >= l.to ? dim("  · ")
                      : i == l.middle         ? yellow(f("[{:>2d}]", sorted[i]))
                                              : f(" {:>2d} ", sorted[i]));
        print("  {} is {}", sorted[l.middle], l.too_small ? "too small" : "large enough");
    }
    print("\n  Found: {}. {} looks for 15 numbers.",
          at < 15 ? green(f("{}, at position {}", sorted[at], at + 1)) : red("no number is that large"), looks.size());
    out("  Places where the answer could still be: ");
    for (const Look& l : looks) out("{} → ", l.possible());
    print("1\n");
    print("  Every look cuts the possible places in half. So 4 looks are enough for 15 numbers,");
    print("  {} for a thousand, {} for a million and {} for 200 million.", looks_needed(1e3), looks_needed(1e6),
          looks_needed(2e8));
}

void doubling() {
    print("STEP 4: an array that is replaced by one of twice the size whenever it is full.\n");
    print("  Every append pays 3 coins. 1 pays for writing the new record, 2 go into a savings box.");
    print("  Copying one old record costs 1 coin from the box. Watch whether the box is ever empty.\n");
    std::vector<i64> steps;
    append_all(17, twice, &steps);
    print("  {:>6s} {:>6s}  {:<26s} {:>10s}", "append", "copies", "steps of this append", "in the box");
    i64 box = 0, total = 0;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const i64 copies = steps[i] - 1;
        box += 2 - copies;
        total += steps[i];
        const std::string row = ljust(repeat("█", steps[i]) + f(" {}", steps[i]), 26);
        print("  {:>6d} {:>6d}  {} {:>10d}", i + 1, copies, copies ? red(row) : green(row), box);
    }
    print("\n  {} steps for 17 appends: {:.2f} per append, and never more than 3 on average.", total,
          static_cast<double>(total) / 17);
    print("  When an array of size 16 is full, 8 records are new since the last move. They saved");
    print("  2 coins each: 16 coins, exactly enough to copy all 16.");
}

void sorting(Random& rng) {
    print("STEP 5: sort 8 numbers by merging lists that are already sorted.\n");
    const auto s = merge_sort(std::vector<int>{6, 3, 8, 1, 7, 2, 5, 4});
    for (std::size_t r = 0; r < s.rounds.size(); ++r) {
        std::string row;
        for (const auto& run : s.rounds[r]) {
            for (const int x : run) row += f(" {}", x);
            row += " |";
        }
        row.pop_back();
        print("  {} {}", ljust(row, 34),
              r ? f("{} comparisons", s.comparisons[r - 1]) : std::string("8 lists of one number"));
    }
    print("\n  {} comparisons. Three rounds, because 8 = 2 · 2 · 2, and at most 8 comparisons in each:",
          bold(f("{}", s.total)));
    print("  never more than n · log2(n) = 24.\n");
    std::vector<double> scores(1000000);
    for (double& x : scores) x = rng.random();
    const Best b = best_k(scores, 10);
    print("  Now a million scores, and only the best 10 are wanted. Keep the best 10 so far in a heap,");
    print("  with the worst of them on top. Almost every new score loses against that one.\n");
    print("    sort everything      {:>12,d} comparisons", merge_sort(scores, false).total);
    print("    heap of 10           {:>12,d} comparisons: only {} scores ever got into the heap", b.comparisons,
          b.entered);
}

void remembering(const std::string& a, const std::string& b) {
    print("STEP 6: a model writes 6 tokens. For each new one it needs all the tokens before it.\n");
    const auto two_columns = [](const std::string& left, const std::string& right) {
        print("  {} {}", ljust(left, 22), right);
    };
    two_columns("without a cache", "with a cache        ■ goes through the model, · is remembered");
    int again = 0, once = 0;
    for (int t = 1; t <= 6; ++t) {
        two_columns(repeat("■ ", t), dim(repeat("· ", t - 1)) + green("■"));
        again += t;
        once += 1;
    }
    two_columns(f("{} tokens", again), f("{} tokens\n", once));
    const auto d = edit_table(a, b);
    print("  Remembered answers also solve puzzles. How many letters must change to turn");
    print("  \"{}\" into \"{}\"? Each cell looks at three neighbours: left, above, and both.\n", a, b);
    const auto path = edit_path(d, a, b);
    out("         ");
    for (const char c : b) out("  {} ", c);
    print("");
    for (int i = 0; i <= static_cast<int>(a.size()); ++i) {
        out("  {:>3s}", i ? std::string(1, a[static_cast<std::size_t>(i - 1)]) : "");
        for (int j = 0; j <= static_cast<int>(b.size()); ++j) {
            const bool on_path = std::find(path.begin(), path.end(), std::pair{i, j}) != path.end();
            out("{}", on_path ? green(rjust(f("[{}]", d[i][j]), 4)) : f(" {:>2d} ", d[i][j]));
        }
        print("");
    }
    print("\n  Answer: {}. That took {} cells.", bold(f("{}", d.back().back())), (a.size() + 1) * (b.size() + 1));
    i64 calls = 0;
    if (a.size() + b.size() <= 18) {
        edit_distance_forgetful(a, a.size(), b, b.size(), calls);
        print("  A function that asks for the same three neighbours but remembers nothing: {:,} calls.", calls);
    }
}

void greedy() {
    const std::vector<Post> posts = {{"A", 6, 10}, {"B", 4, 2}, {"C", 3, 3}};
    print("STEP 7: three reported posts wait for one reviewer. People see a post until it is reviewed.\n");
    for (const Post& p : posts)
        print(
            "    {}: {:g} people per minute, {:>2g} minutes to review   → {:.1f} people per minute, per minute of work",
            p.name, p.views, p.minutes, p.urgency());
    print("\n  Before you read on: which post should be first? Here are all orders:\n");
    double best = 1e9;
    std::vector<int> order = {0, 1, 2};
    std::vector<std::pair<double, std::string>> all;
    do {
        const std::vector<Post> o = {posts[order[0]], posts[order[1]], posts[order[2]]};
        all.push_back({people_reached(o), o[0].name + " " + o[1].name + " " + o[2].name});
        best = std::min(best, all.back().first);
    } while (std::next_permutation(order.begin(), order.end()));
    for (const auto& [people, name] : all)
        print("    {}   {:>4g} people  {}", name, people,
              people == best ? green(bar(people, 160, 40)) + "  the fewest" : bar(people, 160, 40));
    print("\n  B, C, A is the order of the last column above. One rule, no search. And it is always right:");
    print("  if two neighbours stand in the other order, swapping them makes it better.");
}

void workers(double alone) {
    print("STEP 8: a job takes 100 minutes. {:g} minutes of it only one worker can do.\n", 100 * alone);
    print("  {:>8s} {:>12s} {:>9s}   {:>30s}", "workers", "minutes", "speed-up", "if each talks to all others");
    for (const int n : {1, 2, 4, 8, 16, 32, 64, 128, 1024}) {
        const double s = speed_up(n, alone), t = speed_up_with_talk(n, alone, 0.001);
        print("  {:>8,d} {:>12.1f} {:>8.1f}x   {:>6.1f}x {}", n, 100 * alone + (100 - 100 * alone) / n, s, t,
              t >= 1 ? bar(t, 20, 30) : red("slower than one worker"));
    }
    if (alone > 0)
        print("\n  The {:g} minutes never shrink. So no number of workers makes the job more than {:g} times faster.",
              100 * alone, 1 / alone);
    const double best = std::sqrt((1 - alone) / 0.001);
    if (best >= 2)
        print(
            "  And if each worker must talk to every other one (6 seconds each time), then more than {:.0f} workers\n  "
            "make the job slower again.",
            best);
    else
        print(
            "  And if each worker must talk to every other one (6 seconds each time), then one worker alone is the "
            "fastest.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Counting work, one step for each lesson.");
    const i64 find = args.integer("--find", 34, "the number to look for in step 3");
    const std::string a = args.str("--from", "sytem", "first word of step 6"),
                      b = args.str("--to", "system", "second word of step 6");
    const double alone =
        std::clamp(args.real("--alone", 0.05, "share of the job in step 8 that cannot be divided (0 to 1)"), 0.0, 1.0);
    args.done();
    for (const std::string& word : {a, b})
        if (word.size() > 30 ||
            std::any_of(word.begin(), word.end(), [](unsigned char c) { return c < ' ' || c > '~'; })) {
            eprint(
                "--from and --to: please use at most 30 plain letters (a to z)");  // step 6 prints one column per byte
            return 2;
        }
    Random rng(1);

    loops();
    next_step();
    two_plans();
    next_step();
    halving(find);
    next_step();
    doubling();
    next_step();
    sorting(rng);
    next_step();
    remembering(a, b);
    next_step();
    greedy();
    next_step();
    workers(alone);
    print("\nNow pick one step, cover the screen, and explain to somebody why its count is right.");
}
