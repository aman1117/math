/// Count without a formula first, then see why the formula is the length of your list. One step at a
/// time; before each answer you can guess.
///
///   step 1  one more label: "and" multiplies, "or" adds
///   step 2  orders: one option fewer in every place
///   step 3  groups: list all orders, then divide by the ones that make no difference
///   step 4  links: half of a table without its diagonal
///   step 5  two majorities: try to make them miss each other
///   step 6  overlaps: who was counted twice?
///   step 7  windows: count the places where one can start
///
///     ./run counting/counting_visual                 (press Enter to go on)
///     ./run counting/counting_visual --workers 5 --shard 3 --servers 7
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "counting/ways.hpp"

using namespace lab;
using namespace counting;

namespace {

void guess(const std::string& question) {
    print("\n  {} {}", bold("Guess:"), question);
    pause("  [Enter] show me ");
    print();
}

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// The things of a way as letters: 0 2 1 becomes "ACB".
std::string letters(const Way& way) {
    std::string s;
    for (const int thing : way) s += static_cast<char>('A' + thing);
    return s;
}

void labels() {
    print("STEP 1: a metric has a label \"service\" (A, B) and a label \"code\" (200, 404, 500).");
    print("  Every combination of labels is one time series:\n");
    const std::vector<std::string> services = {"A", "B"}, codes = {"200", "404", "500"}, regions = {"eu", "us"};
    for (const std::string& s : services) {
        std::string line = "    ";
        for (const std::string& c : codes) line += ljust(s + "/" + c, 10);
        print("{}", line);
    }
    print("\n  2 rows of 3: 2 × 3 = {} series.", green("6"));
    guess("now somebody adds a label \"region\" with 2 values. Are there 8 series, or more?");
    for (const std::string& s : services) {
        std::string line = "    ";
        for (const std::string& r : regions) {
            for (const std::string& c : codes) line += ljust(s + "/" + c + "/" + r, 12);
            line += "  ";
        }
        print("{}", line);
    }
    print("\n  {}: every old series exists once per region. 6 × 2, not 6 + 2.", green("12"));
    print("  One choice AND another choice: multiply. This case OR that case: add.");
}

void orders() {
    print("STEP 2: put A, B and C in order. Fill the places from left to right.\n");
    for (int k = 1; k <= 3; ++k) {
        std::vector<std::string> words;
        for (const Way& way : picks(3, k, true, false)) words.push_back(letters(way));
        print("    {} place{}   {} option{} for the last one   {:>2d} ways:  {}", k, k == 1 ? " " : "s", 4 - k,
              k == 3 ? " " : "s", words.size(), join(words, " "));
    }
    print("\n  3 × 2 × 1 = 3! = {}. After every choice one option fewer is left, whichever you took.", green("6"));
    guess("how many orders do 10 things have? 100? 10,000?");
    print("  10! = {}. That is why a program that tries all orders gives up so early:\n",
          green(f("{:,}", factorial(10))));
    for (const int n : {3, 4, 5, 8, 10, 13, 15}) print("    {:>2d}! = {:>17,}", n, factorial(n));
}

void shards(int workers, int size) {
    print("STEP 3: every customer gets {} of {} workers. How many different groups are there?\n", size, workers);
    const i64 ordered = factorial(workers) / factorial(workers - size), same = factorial(size);
    print("  Pick one worker after the other: {:,} ways. But the order makes no difference for the", ordered);
    print("  customer. Here every row is ONE group, written in all its orders:\n");
    const std::vector<Way> all = picks(workers, size, false, false);
    for (Way group : all) {
        std::string line = "    " + green(letters(group)) + (size > 1 ? dim("  =") : "");
        while (std::next_permutation(group.begin(), group.end())) line += dim(" " + letters(group));
        print("{}", line);
    }
    print("\n  Each group was written {}! = {} time{}. So there {} {:,} / {} = {} group{}.", size, same,
          same == 1 ? "" : "s", all.size() == 1 ? "is" : "are", ordered, same, green(f("{:,}", all.size())),
          all.size() == 1 ? "" : "s");
    print("  This is \"{} choose {}\". Dividing by what makes no difference is the whole idea.", workers, size);
    guess("and 5 of 100 workers? A thousand groups? A million?");
    print("  100·99·98·97·96 / (5·4·3·2·1) = {} groups.", green(f("{:,}", binomial(100, 5))));
}

void links() {
    const int n = 5;
    print("STEP 4: {} servers, and everybody is connected with everybody. How many links?\n", n);
    print("  A table has a row and a column for every server:\n");
    print("        1  2  3  4  5");
    for (int a = 1; a <= n; ++a) {
        std::string line = f("     {}  ", a);
        for (int b = 1; b <= n; ++b) line += a == b ? dim("·  ") : a < b ? green("●  ") : yellow("○  ");
        print("{}", line);
    }
    print("\n  25 cells. Nobody links to itself: minus 5 on the diagonal, {} are left.", 20);
    print("  1–2 and 2–1 are the same link, so only one half counts: 20 / 2 = {} = 5·4 / 2.", green("10"));
    guess("twice as many servers. Twice as many links?");
    print("  10 servers: 10·9 / 2 = {}. Not 20. Twice the servers, about four times the links.", green("45"));
}

void majorities(int servers) {
    const int majority = servers / 2 + 1, left = servers - majority;
    const auto row = [&](int from, int to, const std::string& mark) {
        std::string s;
        for (int i = 0; i < servers; ++i) s += i >= from && i < to ? mark + " " : dim("· ");
        return s;
    };
    print("STEP 5: {} servers. A majority is more than half: {}. Two groups vote, each with {} members.", servers,
          majority, majority);
    print("  Try to choose the second group so that the two groups have no server in common.\n");
    std::string head;
    for (int i = 1; i <= servers; ++i) head += f("{} ", i % 10);
    print("    server        {}", head);
    print("    first group   {}  {} red tickets", row(0, majority, red("■")), majority);
    guess(f("how many servers are left for the {} blue tickets of the second group?", majority));
    print("    server        {}", head);
    print("    first group   {}", row(0, majority, red("■")));
    print("    second group  {}  {} blue ticket{} a server without a red one", row(majority, servers, blue("■")), left,
          left == 1 ? " finds" : "s find");
    const int forced = majority - left;
    print("    ... and       {}  the other {} must go to a server that has a red one", row(0, forced, blue("■")),
          forced);
    print("\n  {} + {} = {} tickets for {} servers: at least {} server{} get{} two. {}", majority, majority,
          2 * majority, servers, forced, forced == 1 ? "" : "s", forced == 1 ? "s" : "",
          green("Two majorities always meet."));
    print("  You did not have to know WHICH servers voted. That is why replicated databases use majorities.");
}

void overlaps() {
    const std::vector<std::string> monday = {"Ana", "Ben", "Cem", "Dana"}, tuesday = {"Cem", "Dana", "Eva"};
    print("STEP 6: who visited the page?\n");
    print("    Monday     {}      {} people", join(monday, "  "), monday.size());
    print("    Tuesday    {}           {} people", join(tuesday, "  "), tuesday.size());
    guess("how many different people? 7?");
    std::vector<std::string> both;
    for (const std::string& name : monday)
        if (std::find(tuesday.begin(), tuesday.end(), name) != tuesday.end()) both.push_back(name);
    print("  {} are in both lists, so 4 + 3 counts them twice.", red(join(both, " and ")));
    print("  Take them away once: 4 + 3 - 2 = {}. \"A or B\" = A + B - both.", green("5"));
}

void windows() {
    const int cells = 10, size = 4, step = 2;
    print("STEP 7: a window of {} cells moves over {} cells, {} cells at a time.\n", size, cells, step);
    std::string head = "    cell      ";
    for (int c = 0; c < cells; ++c) head += f("{} ", c);
    print("{}", head);
    print("    start 0   {}", repeat("■ ", size));
    guess("how many places are there for the window: 10 / 2 = 5, or less?");
    int places = 0;
    print("{}", head);
    for (int start = 0; start < cells; start += step) {
        const bool fits = start + size <= cells;
        places += fits;
        const int inside = std::min(size, cells - start);
        print("    start {}   {}{}{}", start, repeat("  ", start),
              fits ? green(repeat("■ ", inside)) : red(repeat("■ ", inside) + repeat("✗ ", size - inside)),
              fits ? "" : red("  over the end"));
        if (!fits) break;
    }
    print("\n  {} places. The last window starts at 10 - 4 = 6. From 0 to 6 there are 6 / 2 = 3 steps,",
          green(f("{}", places)));
    print("  and 3 steps connect 4 places. This + 1 is easy to forget:");
    print("      places = (cells - window) / step, rounded down, + 1");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Seven small lists, and the formulas that count them.");
    const i64 workers = args.integer("--workers", 4, "step 3: how many workers there are (2 to 6)");
    const i64 shard = args.integer("--shard", 2, "step 3: how many workers each customer gets (1 to 3)");
    const i64 servers = args.integer("--servers", 5, "step 5: how many servers vote (3 to 15)");
    args.done();
    if (workers < 2 || workers > 6 || shard < 1 || shard > 3 || shard > workers || servers < 3 || servers > 15) {
        eprint("need 2 to 6 workers, a shard of 1 to 3 of them, and 3 to 15 servers");
        return 2;
    }
    labels();
    next_step();
    orders();
    next_step();
    shards(static_cast<int>(workers), static_cast<int>(shard));
    next_step();
    links();
    next_step();
    majorities(static_cast<int>(servers));
    next_step();
    overlaps();
    next_step();
    windows();
    print("\nNow do the mixed practice in counting/README.md. Its first part helps you to choose the tool.");
}
