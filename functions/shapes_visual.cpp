/// Recognise the shape: a sentence about a real system, a moment to guess, then the numbers.
///
///   step 1   "5 round trips and 20 ms of work"            a straight line
///   step 2   "150 million connections on n servers"       inverse proportion
///   step 3   "everybody sends video to everybody"         a square
///   step 4   "a task can't be split"                      a staircase
///   step 5   "two limits, the smaller one decides"        a minimum
///   step 6   "the cache answers 99% of the reads"         a blow-up
///   step 7   "the tenth time the word occurs"             saturation
///   step 8   "two straight layers"                        why a neural network needs a bend
///   step 9   "the output goes back in, again and again"   an S-curve: tanh
///   step 10  "a mix of two groups"                        a weighted average
///
///     ./run functions/shapes_visual                (press Enter to see the numbers, then for the next step)
///     ./run functions/shapes_visual --from 8       start at step 8
#include <cmath>
#include <functional>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "functions/shapes.hpp"

using namespace lab;
using namespace functions;

namespace {

/// The sentence and the question; the numbers come after Enter.
void ask(int step, const std::string& sentence, const std::string& question) {
    print("{}\n", repeat("=", 78));
    print("STEP {}", step);
    for (const std::string& l : wrap("“" + sentence + "”", 90)) print("  {}", bold(l));
    print();
    for (const std::string& l : wrap("Guess first: " + question, 90)) print("  {}", l);
    pause("\n  [Enter] show the numbers ");
    print();
}
void next_step() {
    pause("\n  [Enter] next step ");
    print();
}

/// One row per input: the output, how many times the row before it is, and a bar.
void table(const std::string& input, const std::string& output, const std::vector<double>& xs,
           const std::function<double(double)>& fn, const std::string& spec = "{:,.0f}") {
    double top = 0, before = 0;
    for (const double x : xs) top = std::max(top, fn(x));
    print("  {:>16s} {:>14s} {:>12s}", input, output, "× before");
    for (const double x : xs) {
        const double y = fn(x);
        print("  {:>16,.0f} {:>14s} {:>12s}  {}", x, f(spec, y), before > 0 ? f("{:.2f}", y / before) : "",
              blue(bar(y, top, 32)));
        before = y;
    }
}

void answer(const std::string& shape, const std::string& small_end, const std::string& large_end) {
    print("\n  Shape: {}", green(shape));
    print("  Small end: {}", small_end);
    print("  Large end: {}", large_end);
}

void straight_line() {
    ask(1, "The page needs 5 round trips to the server, and the server works for 20 ms.",
        "the round-trip time doubles. Does the page take twice as long?");
    table("round trip (ms)", "page (ms)", {10, 20, 40, 80, 160, 320}, [](double x) { return line(20, 5, x); });
    answer("a straight line, 20 + 5x", "20 ms, the fixed part. It never goes away.",
           "it grows for ever, 5 ms for each ms of distance. The 20 ms don't matter any more.");
    print("  Twice the input is almost, but not exactly, twice the output: only the part 5x doubles.");
}

void inverse_proportion() {
    ask(2, "150 million connections are shared by the servers.",
        "one server learns to hold twice as many. How many servers do you save? And the next time?");
    table("per server", "servers", {100000, 200000, 400000, 800000, 1600000},
          [](double x) { return shared_work(150e6, x); });
    answer("inverse proportion, 150 million / x",
           "explodes: with 1 connection per server you need 150 million servers.",
           "gets close to 0 but never reaches it.");
    print("  Every doubling halves what is left, so it saves less than the doubling before.");
}

void everybody_with_everybody() {
    ask(3, "In a video call everybody sends a stream to everybody else.",
        "the call grows from 5 to 10 people. Twice as many streams?");
    table("people", "streams", {5, 10, 20, 40, 80}, [](double n) { return n * (n - 1); });
    answer("a square, n·(n − 1) = n² − n", "almost nothing: 2 people, 2 streams.",
           "every doubling costs 4 times as much, and the “− n” no longer matters.");
}

void whole_ones() {
    ask(4, "1,000 tasks of one minute. A task can't be split between two workers.",
        "how long do 400 workers need: 2.5 minutes? And 499 workers?");
    print("  {:>16s} {:>16s} {:>10s}", "workers", "1,000 / workers", "minutes");
    for (const double w : {334, 400, 499, 500, 999, 1000}) {
        const double minutes = std::ceil(1000 / w);
        print("  {:>16.0f} {:>16.3f} {:>10.0f}  {}", w, 1000 / w, minutes, blue(bar(minutes, 3, 24)));
    }
    answer("a staircase, ⌈1000 / x⌉ (“round up”)", "one worker needs all 1,000 minutes.",
           "1 minute, even with a million workers.");
    print("  From 334 to 499 workers nothing changes. The 500th worker saves a whole minute.");
}

void slowest_part() {
    ask(5, "One round trip per batch of writes takes 1.5 ms. The network card carries 625 writes per ms.",
        "you make the batch larger and larger. What happens?");
    table(
        "batch size", "writes per ms", {1, 4, 16, 64, 256, 1024, 4096},
        [](double b) { return std::min(b / 1.5, 625.0); }, "{:.2f}");
    answer("a minimum, min(x / 1.5, 625)", "a line: 4 times the batch, 4 times the writes.",
           "flat: another part decides now, and larger batches buy nothing.");
}

void almost_full() {
    ask(6, "The cache answers 95% of the reads. After some work it answers 99%.",
        "only 4 points more. How much less work does the database get?");
    print("  {:>16s} {:>16s} {:>22s}", "hit ratio", "misses of 1,000", "load if it is empty");
    for (const double h : {0.0, 0.5, 0.8, 0.9, 0.95, 0.99})
        print("  {:>15.0f}% {:>16.0f} {:>21.0f}×  {}", 100 * h, 1000 * (1 - h), blow_up(h),
              blue(bar(blow_up(h), 100, 32)));
    answer("a blow-up, 1 / (1 − x)", "almost nothing happens: from 0% to 50% the factor goes from 1 to 2.",
           "explodes at the wall x = 100%.");
    print("  Look at the gap to 100%: from 5% to 1% it becomes 5 times smaller, so the database gets 5 times less.");
}

void tenth_one() {
    ask(7, "A page is a better match if it contains the search word more often.",
        "should the 10th occurrence count as much as the 1st?");
    table(
        "times on the page", "credit", {1, 2, 4, 8, 16, 32, 64}, [](double x) { return saturating(1.2, x); }, "{:.3f}");
    answer("saturation, x / (x + 1.2)", "almost a line: the first ones count a lot.",
           "a ceiling at 1. The step from 32 to 64 adds almost nothing.");
    print("  The 1st occurrence earns {:.3f}, the 10th only {:.3f}.", saturating(1.2, 1),
          saturating(1.2, 10) - saturating(1.2, 9));
    print("  Half of the ceiling is reached at x = 1.2, the number k in x / (x + k).");
}

void bend() {
    ask(8, "Layer 1 computes u = 2x + 1. Layer 2 computes y = 3u − 4.",
        "is this network with two layers stronger than a network with one layer?");
    print("  {:>6s} {:>12s} {:>12s} {:>16s} {:>30s}", "x", "u = 2x + 1", "y = 3u − 4", "one layer 6x − 1",
          "with a bend: 3·max(0, u) − 4");
    for (const double x : {-2, -1, 0, 1, 2})
        print("  {:>6g} {:>12g} {:>12g} {:>16g} {:>30g}", x, 2 * x + 1, 3 * (2 * x + 1) - 4, 6 * x - 1,
              3 * relu(2 * x + 1) - 4);
    print("\n  {}: two straight layers are one straight layer. So are a hundred.",
          bold("Columns 3 and 4 are the same"));
    print("  In the last column a max(0, u) sits between the layers. The steps are 0, 3, 6, 6: no longer a line.\n");
    print("  What is that good for? Two replicas vote 0 or 1. Raise an alarm when they disagree:\n");
    print("  {:>8s} {:>8s} {:>16s} {:>28s}", "votes", "wanted", "s = x1 + x2", "y = s − 2·max(0, s − 1)");
    for (const int v : {0, 1, 2, 3}) {
        const int x1 = v & 1, x2 = v >> 1, s = x1 + x2;
        print("  {:>8s} {:>8d} {:>16d} {:>28g}", f("{}, {}", x1, x2), x1 != x2 ? 1 : 0, s, s - 2 * relu(s - 1.0));
    }
    print("\n  From s = 0 to 1 the answer must go up, from 1 to 2 down again. A straight line can't turn round.");
    print("  One bend can. {}",
          green("That is all a “non-linear function” adds: the effect of +1 may depend on where you are."));
}

void loop() {
    ask(9, "A recurrent network feeds its output back in, step after step, and each step multiplies it by 1.5.",
        "where is the number after 50 steps, if you start with 0.1?");
    print("  {:>6s} {:>16s} {:>18s}", "step", "h = 1.5·h", "h = tanh(1.5·h)");
    double free = 0.1, squashed = 0.1;
    for (int i = 1; i <= 50; ++i) {
        free *= 1.5;
        squashed = std::tanh(1.5 * squashed);
        if (i <= 3 || i % 10 == 0) print("  {:>6d} {:>16s} {:>18.4f}", i, f("{:,.4g}", free), squashed);
    }
    answer("an S-curve, tanh(x)", "very negative x: flat, just above −1.", "large x: flat, just below 1.");
    print("  Near 0 it is almost the line y = x: tanh(0.1) = {:.4f}. So small signals pass, large ones are held back.",
          std::tanh(0.1));
    print("  The price: tanh(3) = {:.3f} and tanh(4) = {:.4f}. At the ends it can hardly tell two inputs apart.",
          std::tanh(3.0), std::tanh(4.0));
}

void mixture() {
    ask(10, "The model gets 24.0% of 192 new questions right, and 66.7% of 24 questions that it has seen before.",
        "is the overall score 45%, the middle?");
    print("  right answers: 46 of 192 and 16 of 24, together 62 of 216 = {}", green(f("{:.1f}%", 6200 / 216.0)));
    print("  or: {:.3f} × 24.0% + {:.3f} × 66.7% = {:.1f}%\n", 192 / 216.0, 24 / 216.0,
          100 * mix(0.240, 0.667, 24 / 216.0));
    for (const double t : {0.0, 24 / 216.0, 0.5, 1.0}) {
        const double m = mix(24.0, 66.7, t);
        print("  weight of the second group {:>4.0f}%   {}●  {:.1f}%", 100 * t,
              repeat("─", static_cast<int>((m - 24.0) / 42.7 * 40)), m);
    }
    answer("a weighted average, a + t·(b − a)", "t = 0: all a.",
           "t = 1: all b. It never leaves the range between the two.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Nine shapes: guess from the sentence, then look at the numbers.");
    const i64 from = args.integer("--from", 1, "start at this step (1 to 10)");
    args.done();
    if (from < 1 || from > 10) {
        eprint("--from must be between 1 and 10");
        return 2;
    }
    const std::vector<void (*)()> steps = {straight_line,
                                           inverse_proportion,
                                           everybody_with_everybody,
                                           whole_ones,
                                           slowest_part,
                                           almost_full,
                                           tenth_one,
                                           bend,
                                           loop,
                                           mixture};
    for (i64 i = from; i <= static_cast<i64>(steps.size()); ++i) {
        steps[static_cast<std::size_t>(i - 1)]();
        if (i < static_cast<i64>(steps.size())) next_step();
    }
    print(
        "\nNow cover the right half of the table “The shapes at a glance” in functions/README.md and fill it in from "
        "memory.");
}
