/// Why can one short text pattern use up a whole processor? Match the same pattern against longer and longer
/// texts in three ways and count the steps.
///
///   forgets       tries one way after the other and forgets what it has tried ("backtracking"). Many
///                 regular-expression engines work like this.
///   remembers     the same search, but no pair (place in the pattern, place in the text) is tried twice
///   all at once   follows all ways at the same time and reads every character once
///
///     ./run graphs/pattern_race
///     ./run graphs/pattern_race --pattern "(a|aa)*b" --length 30
///     ./run graphs/pattern_race --pattern ".*.*=.*" --start "x=" --letter x      the core of a famous outage
#include "common/args.hpp"
#include "common/check.hpp"
#include "common/term.hpp"
#include "graphs/machines.hpp"

using namespace lab;
using namespace graphs;

int main(int argc, char** argv) {
    Args args(argc, argv, "One pattern, one text, and three ways to compare them.");
    const std::string pattern = args.str("--pattern", "(a+)+b", "letters . [a-z] | ( ) * + ?");
    const std::string start = args.str("--start", "", "the text begins with this ...");
    const std::string letter = args.str("--letter", "a", "... and then repeats this letter n times");
    const int length = static_cast<int>(args.integer("--length", 24, "the largest n (4 to 10000)"));
    const i64 limit = args.integer("--limit", 200'000'000, "give up after this many steps");
    args.done();
    if (length < 4 || length > 10000 || limit < 1) {
        eprint("need a --length of 4 to 10000 and a --limit of at least 1");
        return 2;
    }
    try {
        const TextPattern p(pattern);
        print("Pattern {} against {}{}{}{}... Does the WHOLE text fit?\n", bold(pattern), start, letter, letter,
              letter);
        print("  {:>6s} {:>6s} | {:>15s} {:>12s} {:>12s} | {:>10s}", "n", "fits", "forgets", "remembers", "all at once",
              "seconds");
        const auto text_of = [&](int n) {
            std::string text = start;
            for (int i = 0; i < n; ++i) text += letter;
            return text;
        };
        i64 last = 0, before = 0;
        const int step = std::max(1, length / 12);
        for (int n = length % step ? length % step : step; n <= length; n += step) {
            const std::string text = text_of(n);
            const double t0 = now();
            const auto slow = p.one_way_after_the_other(text, false, limit);
            const double seconds = now() - t0;
            const auto marked = p.one_way_after_the_other(text, true), fast = p.all_ways_at_once(text);
            const std::string shown = slow.gave_up ? red(f("{:>15s}", "gave up")) : f("{:>15,}", slow.steps);
            print("  {:>6d} {:>6s} | {} {:>12,} {:>12,} | {:>10.3f}", n, fast.fits ? "yes" : "no", shown, marked.steps,
                  fast.steps, seconds);
            if (slow.gave_up) break;
            before = last;
            last = slow.steps;
        }
        const auto times = [](i64 a, i64 b) {
            const double ratio = static_cast<double>(a) / static_cast<double>(b);
            return red(ratio < 100 ? f("{:.3g}", ratio) : f("{:,.0f}", ratio));
        };
        const auto half = p.one_way_after_the_other(text_of(length / 2), false, limit);
        if (before > 0)
            print("\n  Without a memory, {} more letter{} mean{} {} times the work.", step, step == 1 ? "" : "s",
                  step == 1 ? "s" : "", times(last, before));
        if (length % 2 == 0 && !half.gave_up) {
            const auto full = p.one_way_after_the_other(text_of(length), false, limit);
            if (!full.gave_up)
                print("  Twice as many letters ({} instead of {}): {} times the work.", length, length / 2,
                      times(full.steps, half.steps));
        }
        print("\n  With a memory there are at most {} places × (length of the text + 1) pairs to look at, whatever",
              p.size());
        print("  the text says. The difference in the code: does a mark stay when the search goes back?");
    } catch (const std::invalid_argument& e) {
        eprint("{}", e.what());
        return 2;
    }
}
