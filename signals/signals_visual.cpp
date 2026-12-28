/// Filters, waves and loops with numbers that you can check by hand, one step at a time.
///
///   step 1  slide three numbers over seven pixels: an edge detector
///   step 2  two filters in a row are one longer filter
///   step 3  move the input: the result moves too
///   step 4  insert one letter into a file: which blocks are new?
///   step 5  two regions with the same daily wave
///   step 6  four numbers fall apart into waves, and come back
///   step 7  an autoscaler that reads an old number
///   step 8  two senders find a fair share of a line
///
///     ./run signals/signals_visual                (press Enter to see the answer, then for the next step)
///     ./run signals/signals_visual --from 5       start at step 5
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "signals/signals.hpp"

using namespace lab;
using namespace signals;

namespace {

void step(int number, const std::string& title) {
    print("{}", repeat("=", 78));
    print("STEP {}: {}\n", number, title);
}
void think(const std::string& question) {
    print("\n  Guess first: {}", bold(question));
    pause("  [Enter] show the answer ");
    print();
}
void next_step() {
    pause("\n  [Enter] next step ");
    print();
}

/// "−6" with a real minus sign.
std::string number(double x) { return (x < 0 ? "−" : "") + f("{:g}", std::abs(x)); }
/// Numbers in columns that are four characters wide.
std::string row(const List& v, int from = 0) {
    std::string s = repeat(" ", 4 * from);
    for (const double x : v) s += rjust(number(x), 4);
    return s;
}

const List PIXELS = {2, 2, 2, 8, 8, 8, 2}, EDGE = {-1, 0, 1};

void edge_detector() {
    step(1, "slide three numbers over seven pixels.");
    print("  pixels  {}      2 is dark, 8 is bright", bold(row(PIXELS)));
    print("  filter  {}      lay it on the first three pixels, multiply in pairs, add", yellow(row(EDGE)));
    think("at which places will the result not be 0?");
    print("  pixels  {}", bold(row(PIXELS)));
    const List y = slide(PIXELS, EDGE);
    for (std::size_t i = 0; i < y.size(); ++i) {
        std::string sum;
        for (std::size_t u = 0; u < 3; ++u)
            sum += (u ? " + " : "") + (EDGE[u] < 0 ? "(" + number(EDGE[u]) + ")" : number(EDGE[u])) + "·" +
                   number(PIXELS[i + u]);
        const std::string result = rjust(number(y[i]), 3);
        print("          {}   {} = {}", yellow(ljust(row(EDGE, static_cast<int>(i)), 28)), sum,
              y[i] > 0   ? green(result + "  brighter")
              : y[i] < 0 ? red(result + "  darker")
                         : result);
    }
    print("\n  The same question at every place: is it brighter on my right than on my left?");
    print("  With 1/3, 1/3, 1/3 the same steps give {}: the average of three neighbours.",
          join({"2", "4", "6", "8", "6"}, ", "));
}

void two_filters() {
    step(2, "two filters in a row.");
    const List pair = {1, 1}, once = slide(PIXELS, pair), twice = slide(once, pair);
    print("  pixels                    {}", bold(row(PIXELS)));
    print("  filter 1, 1               {}", row(once));
    print("  filter 1, 1 on the result {}", row(twice));
    think("which single filter gives the last line in one go? How many pixels does it look at?");
    print("  Three neighbours a, b, c become a+b and b+c, and then a + 2b + c. The filter is {}.", green("1, 2, 1"));
    print("  filter 1, 2, 1            {}    the same line", row(slide(PIXELS, combine(pair, pair))));
    print("\n  Each further filter widens the view by its own width minus 1. Three filters of width 3");
    print("  see 3 + 2 + 2 = {} pixels, but not all of them equally often: {}.",
          receptive_field({{3, 1}, {3, 1}, {3, 1}}), strip(row(combine(combine({1, 1, 1}, {1, 1, 1}), {1, 1, 1}))));
    print("  The same sum multiplies whole numbers: 1, 2, 3 and 1, 1 give {}, and 123 × 11 = 1353.",
          strip(row(combine({1, 2, 3}, {1, 1}))));
}

void move_the_input() {
    step(3, "move the input.");
    const List before = {0, 0, 5, 0, 0, 0, 0}, after = shifted(before, 2), own = {0, 1, 2, 1, 0, 0, 0}, w = {1, 2, 1};
    const auto neuron = [&](const List& x) { return std::inner_product(x.begin(), x.end(), own.begin(), 0.0); };
    print("  a bright pixel at place 2          {}", bold(row(before)));
    print("  one weight for each place          {}    result {}", yellow(row(own)), number(neuron(before)));
    print("  the filter 1, 2, 1, sliding        {}            largest {}", green(row(slide(before, w))),
          number(largest(slide(before, w))));
    think("the pixel moves to place 4. What do the three numbers on the right and the green line become?");
    print("  the pixel at place 4               {}", bold(row(after)));
    print("  one weight for each place          {}    result {}", yellow(row(own)),
          red(number(neuron(after)) + ", it is blind here"));
    print("  the filter 1, 2, 1, sliding        {}            largest {}", green(row(slide(after, w))),
          number(largest(slide(after, w))));
    print("\n  The line of the filter moved by 2, like the input: that is called {}.", bold("equivariant"));
    print("  Its largest number did not change at all: {}. The neuron would have to learn", bold("invariant"));
    print("  the pixel again at every place, because every place has its own weight.");
}

void insert_a_letter() {
    step(4, "insert one letter at the front of a file.");
    const std::string text = "bcadefghijkl", longer = "x" + text;
    const auto show = [](const std::vector<std::string>& blocks, const std::vector<std::string>& known) {
        std::string s;
        for (const std::string& b : blocks)
            s += (std::find(known.begin(), known.end(), b) != known.end() ? green("[" + b + "]") : red("[" + b + "]")) +
                 " ";
        return s;
    };
    print("  Rule 1, cut after 4 letters:     {}", join(fixed_blocks(text, 4), " | "));
    print("  Rule 2, cut after every vowel:   {}", join(cut_after_vowels(text), " | "));
    think("now the file is " + longer + ". How many blocks must be uploaded again, with each rule?");
    print("  Rule 1:  {}   all new", show(fixed_blocks(longer, 4), fixed_blocks(text, 4)));
    print("  Rule 2:  {}   only the first one is new", show(cut_after_vowels(longer), cut_after_vowels(text)));
    print("\n  Rule 1 counts from the start, and every letter is one place further away now. Rule 2 looks");
    print("  only at the letters themselves, so its cuts move along with the text.");
}

void two_regions() {
    step(5, "two regions with the same daily wave: 600 requests per second, ± 400.");
    print("  Region A has its peak at hour 0. In region B everything happens later.");
    think("how far does the total swing if B is 0, 8 or 12 hours later?");
    const Wave A{600, 400, 24, 0};
    print("  {:>5s} {:>8s} | {:>12s} {:>14s} {:>15s}", "hour", "A alone", "B 0 h later", "B 8 h later", "B 12 h later");
    for (int h = 0; h <= 24; h += 4) {
        out("  {:>5d} {:>8.0f} |", h, A.at(h));
        for (const double later : {0.0, 8.0, 12.0}) out(" {:>14.0f}", A.at(h) + Wave{600, 400, 24, later}.at(h));
        print();
    }
    print("\n  {:<12s} {:>26s}", "difference", "height of the summed wave");
    for (const double later : {0.0, 6.0, 8.0, 12.0})
        print("  {:>4.0f} hours   2 · 400 · cos({:>2.0f}°) = {:>5.0f}   {}", later, later * 7.5,
              400 * height_of_sum(TURN * later / 24), blue(bar(height_of_sum(TURN * later / 24), 2, 30)));
    print("\n  Two waves with the same period always add up to a wave with this period. Half a turn apart");
    print("  they cancel, and a third of a turn apart both together swing like one.");
}

void take_apart() {
    step(6, "four numbers fall apart into waves.");
    const List x = {3, 3, 11, 7};
    const Recipe r = recipe(x);
    print("  the signal          {}", bold(row(x)));
    print("  flat                {}", row({1, 1, 1, 1}));
    print("  a slow wave         {}", row({1, 0, -1, 0}));
    print("  a quarter later     {}", row({0, 1, 0, -1}));
    print("  the fastest wave    {}", row({1, -1, 1, -1}));
    think("how much of the flat pattern is in the signal? (It is the mean.)");
    print("  Ask each pattern: multiply in pairs, add, and divide by the pattern times itself.\n");
    print("  flat:              (3 + 3 + 11 + 7) / 4 = {}", green(number(round_to(r.a[0], 9))));
    print("  a slow wave:       (3 − 11) / 2         = {}", green(number(round_to(r.a[1], 9))));
    print("  a quarter later:   (3 − 7) / 2          = {}", green(number(round_to(r.b[1], 9))));
    print("  the fastest wave:  (3 − 3 + 11 − 7) / 4 = {}", green(number(round_to(r.a[2], 9))));
    print("\n  Add them up again:  first number 6 − 4 + 0 + 1 = 3,  third number 6 + 4 + 0 + 1 = 11.");
    List rough = r.only({0, 1}).rebuild();
    for (double& v : rough) v = round_to(v, 9);
    print("  Without the fastest wave: {}. Every number is off by 1, the shape is still there.", strip(row(rough)));
    print("  That is how JPEG saves space: it keeps the slow waves and rounds most of the fast ones to 0.");
}

void old_number() {
    step(7, "an autoscaler that reads an old number.");
    print("  100 servers are needed, 50 are there. Every minute the autoscaler orders what is missing.");
    print("  But its dashboard is one minute old.");
    think("where is the number of servers after 6 minutes?");
    print("  {:>6s} | {:>16s} {:>10s} | {:>12s} {:>12s}   {}", "minute", "corrects all", "it sees", "a half",
          "a quarter", "corrects all, as a bar");
    const List full = delayed_loop(50, 100, 1, 1, 12), half = delayed_loop(50, 100, 0.5, 1, 12),
               quarter = delayed_loop(50, 100, 0.25, 1, 12);
    for (std::size_t t = 0; t <= 12; ++t)
        print("  {:>6d} | {} {:>10.0f} | {:>12.1f} {:>12.1f}   {}", static_cast<int>(t),
              full[t] == 100 ? green(f("{:>16.0f}", full[t])) : red(f("{:>16.0f}", full[t])), full[t ? t - 1 : 0],
              half[t], quarter[t], bar(full[t], 150, 24));
    print("\n  Back at 50 after 6 minutes, and so on for ever. Every order was right for the number on the");
    print("  dashboard, but the same gap was filled twice. With a half it overshoots, swings a little and");
    print("  settles, with a quarter it never overshoots. Try ./run signals/control_loop --gain 0.5 --delay 6");
}

void share_the_line() {
    step(8, "two senders share a line of 100.");
    print("  Sender 1 has 80, sender 2 has 20. Each one adds 10 per step. When packets get lost because the");
    print("  total is above 100, each one halves its speed. They never talk to each other.");
    think("does sender 1 keep its advantage?");
    const auto h = share_a_line({80, 20}, 100, 10, 0.5, 14);
    for (std::size_t t = 0; t < h.size(); ++t) {
        const double sum = h[t][0] + h[t][1];
        print("  step {:>2d}  {:>5.1f} {:<20s} {:>5.1f} {:<20s} difference {:>4.1f}  {}", static_cast<int>(t), h[t][0],
              bar(h[t][0], 100, 20), h[t][1], bar(h[t][1], 100, 20), h[t][0] - h[t][1],
              sum > 100 ? red("too much") : "");
    }
    print("\n  Adding 10 to both keeps the difference. Halving both halves it: 60, 30, 15, 7.5, ...");
    print("  This is how TCP connections share a line fairly, if their round trips take equally long.");
    print("\nNow read \"Feedback control\" in signals/README.md again and explain it to someone.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Filters, waves and loops, by hand.");
    const int from = static_cast<int>(args.integer("--from", 1, "start at this step (1 to 8)"));
    args.done();
    const std::vector<void (*)()> steps = {edge_detector, two_filters, move_the_input, insert_a_letter,
                                           two_regions,   take_apart,  old_number,     share_the_line};
    for (std::size_t i = static_cast<std::size_t>(std::clamp(from, 1, 8) - 1); i < steps.size(); ++i) {
        steps[i]();
        if (i + 1 < steps.size()) next_step();
    }
}
