/// Start with 1 and double it again and again. On the way you meet every lesson of this module.
///
///   step 1  doubling: an exponent counts the factors
///   step 2  the same question backwards: a logarithm, and what "19.93 doublings" means
///   step 3  the same length measured with other bases
///   step 4  multiplying numbers is adding their logarithms (and the computer needs that)
///   step 5  growth in many small steps: where the number e comes from
///   step 6  halving: one number that remembers and forgets
///   step 7  an axis with equal steps for equal factors
///   step 8  scores become probabilities: the softmax
///
///     ./run exponents_logs/doubling_visual                     (press Enter to go to the next step)
///     ./run exponents_logs/doubling_visual --number 5000000    (reach another number)
#include <algorithm>
#include <cmath>
#include <numbers>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// A ruler for the distance from 1 to `top`, with a mark at every factor of `base`.
std::string ruler(double top, double base, int width) {
    std::string line(static_cast<std::size_t>(width) + 1, '-');
    for (double v = 1; v <= top * (1 + 1e-9); v *= base)
        line[static_cast<std::size_t>(std::lround(std::log(v) / std::log(top) * width))] = '|';
    return line;
}

std::string dot_at(double share, int width) { return repeat(" ", std::lround(share * width)) + "●"; }

/// The softmax of the scores at temperature T, computed as the lesson says.
std::vector<double> softmax(const std::vector<double>& scores, double T) {
    std::vector<double> p;
    double sum = 0;
    for (const double z : scores) {
        p.push_back(std::exp(z / T));
        sum += p.back();
    }
    for (double& v : p) v /= sum;
    return p;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Doubling, logarithms, e, decay, log axes and the softmax, one step at a time.");
    const double number = args.real("--number", 1000000, "the number to reach by doubling (10 to 1e12)");
    const i64 seed = args.integer("--seed", 2, "another seed gives other searches in step 6");
    args.done();
    if (!(number >= 10 && number <= 1e12) || number != std::floor(number)) {
        eprint("--number must be a whole number between 10 and 1e12");
        return 2;
    }

    print("STEP 1: start with 1 and double it until you reach {:,.0f}.\n", number);
    print("  Before you go on: how many doublings will it take? Write down a guess.");
    pause("\n  [Enter] show the doublings ");
    int whole = 0;  // doublings that still fit below the number
    while (std::exp2(whole + 1) <= number) ++whole;
    const int enough = std::exp2(whole) == number ? whole : whole + 1;
    print("\n  {:>9s} {:>19s}", "doublings", "value");
    for (int k = 0; k <= enough; ++k)
        print("  {:>9d} {:>19,.0f}  {}", k, std::exp2(k),
              k == enough ? green(bar(1, 1, 40)) : bar(std::exp2(k), std::exp2(enough), 40));
    print("\n  {} doublings: 2^{} = {:,.0f}. The {} counts the factors of 2.", green(f("{}", enough)), enough,
          std::exp2(enough), bold("exponent"));
    print("  For a long time you see almost nothing, and then the bar explodes. The last doubling");
    print("  adds as much as everything before it. That is exponential growth.");
    next_step();

    print("STEP 2: ask the question backwards. How many doublings are {:,.0f} exactly?\n", number);
    double missing = number / std::exp2(whole), so_far = whole;
    if (missing == 1) {
        print("  {} doublings give {:,.0f}. Nothing is missing: this number is a power of two.", whole, number);
    } else {
        print("  {} doublings give {:,.0f}. A factor of {:.4f} is still missing.", whole, std::exp2(whole), missing);
        print("  So use smaller steps. Half a doubling is √2 = 1.4142: twice that is one doubling.\n");
        print("  {:>16s} {:>12s} {:>8s} {:>12s} {:>16s}", "step", "its factor", "fits?", "so far", "still missing");
    }
    for (int part = 2; part <= 1024 && missing > 1; part *= 2) {
        const double factor = std::exp2(1.0 / part);
        const bool fits = factor <= missing;
        if (fits) {
            missing /= factor;
            so_far += 1.0 / part;
        }
        print("  {:>16s} {:>12s} {:>8s} {:>12s} {:>16s}", f("1/{} doubling", part), f("× {:.4f}", factor),
              fits ? "yes" : "no", f("{:.4f}", so_far), f("× {:.4f}", missing));
    }
    print("\n  The answer is the {}: log2 {:,.0f} = {}", bold("logarithm"), number,
          green(f("{:.4f}", std::log2(number))));
    print("  Read every logarithm as a question: how many times must I multiply to get there?");
    next_step();

    const int width = 56;
    print("STEP 3: one distance, three rulers. The distance goes from 1 to {:,.0f}.\n", number);
    const double log2 = std::log2(number), ln = std::log(number), log10 = std::log10(number);
    print("  factors of 2    {}  {:>6.2f}  = log2", ruler(number, 2, width), log2);
    print("  factors of e    {}  {:>6.2f}  = ln, std::log", ruler(number, std::numbers::e, width), ln);
    print("  factors of 10   {}  {:>6.2f}  = log10", ruler(number, 10, width), log10);
    print("\n  Only the unit is different. A factor of 10 is as long as log2 10 = {:.2f} doublings.", std::log2(10));
    print("  So divide to change the base: {:.2f} / {:.2f} = {:.2f}.", log2, std::log2(10), log2 / std::log2(10));
    next_step();

    print("STEP 4: a language model gives every correct character the probability 1/4.");
    print("  How likely is a whole text? Multiply. Or count halvings (1/4 is 2 of them) and add.\n");
    print("  {:>12s} {:>16s} {:>16s}", "characters", "product", "halvings");
    double product = 1;
    for (int i = 1; i <= 1000; ++i) {
        product *= 0.25;
        if (i == 1 || i == 2 || i == 10 || i == 100 || i == 500 || i == 1000)
            print("  {:>12,} {:>16s} {:>16,}", i, product == 0 ? red("               0") : f("{:.3g}", product), 2 * i);
    }
    print("\n  The product becomes smaller than the smallest number a computer can store. The sum");
    print("  stays an ordinary number. {}, so training code adds logarithms.", bold("A product becomes a sum"));
    next_step();

    print("STEP 5: grow by 100%, but cut the growth into n equal steps.");
    print("  Each step also grows what the steps before it have added.\n");
    print("  {:>36s}  2{}e", "", repeat("-", 29));
    for (const int n : {1, 2, 4, 12, 52, 365, 8760, 1000000}) {
        const double x = std::pow(1 + 1.0 / n, n);
        print("  {:>9,} {} of {:>8s}  {:.5f}  {}", n, n == 1 ? "step " : "steps", f("{:.3g}%", 100.0 / n), x,
              dot_at((x - 2) / (std::numbers::e - 2), 30));
    }
    print("\n  It settles at {} = {:.5f}. This is growth without any steps at all.", bold("e"), std::numbers::e);
    print("  ln asks: how much of this smooth growth do I need? ln 2 = {:.3f}, so 69% doubles.", std::log(2));
    next_step();

    print("STEP 6: a search box counts searches, but old ones should count less.");
    print("  Rule: after 2 days a search counts half (its half-life). Two ways to keep the score:\n");
    print("  {:>5s} {:>12s} {:>22s} {:>16s}", "day", "new searches", "sum over the whole list", "one number");
    Random rng(seed);
    std::vector<double> history;
    double score = 0;
    for (int day = 0; day <= 8; ++day) {
        const double fresh = static_cast<double>(day == 5 ? 0 : rng.randint(1, 9)) * 100;
        history.push_back(fresh);
        double list = 0;
        for (int d = 0; d <= day; ++d) list += history[static_cast<std::size_t>(d)] * std::exp2(-(day - d) / 2.0);
        score = score * std::exp2(-0.5) + fresh;  // one day is half of the half-life
        print("  {:>5d} {:>12,.0f} {:>22.1f} {:>16.1f}  {}", day, fresh, list, score, bar(score, 1800, 18));
    }
    print("\n  Both columns are the same. One day makes every old search {:.3f} times as heavy,", std::exp2(-0.5));
    print("  whatever its age. So it is enough to shrink the total: {}.", bold("score ← score · 2^(−1/2) + new"));
    next_step();

    print("STEP 7: put latencies on an axis. Left an ordinary axis, right one with equal steps");
    print("  for equal factors (a log axis).\n");
    const std::vector<std::pair<std::string, double>> latencies = {{"L1 cache      0.5 ns", 0.5},
                                                                   {"main memory   100 ns", 100},
                                                                   {"SSD read      150 µs", 150e3},
                                                                   {"disk seek      10 ms", 10e6},
                                                                   {"to Europe     150 ms", 150e6}};
    print("  {:20s}   {:28s}  {:28s}", "", "0 ... 150 ms", "0.1 ns ... 1 s");
    for (const auto& [name, ns] : latencies)
        print("  {:20s}   {}  {}", name, ljust(dot_at(ns / 150e6, 26), 28), dot_at((std::log10(ns) + 1) / 10, 26));
    print("\n  On the left, three of them sit on top of each other. On the right you can read all.");
    print("  The position on the right is a logarithm: how many factors of ten from the start?");
    next_step();

    print("STEP 8: a network gives three classes the scores 2, 1 and 0. Turn them into shares:");
    print("  take e to the power of each score, then divide by the sum. T divides the scores first.\n");
    for (const double T : {0.5, 1.0, 2.0}) {
        print("  T = {:g}{}", T,
              T < 1   ? "  (cold: all differences are doubled)"
              : T > 1 ? "  (hot: all differences are halved)"
                      : "");
        const std::vector<double> scores = {2, 1, 0}, p = softmax(scores, T);
        for (std::size_t k = 0; k < 3; ++k)
            print("    score {:g}   e^{:<4g} = {:>6.2f}   share {:.3f}  {}", scores[k], scores[k] / T,
                  std::exp(scores[k] / T), p[k], bar(p[k], 1, 36));
    }
    print("\n  At T = 1, one point more is always a factor of e. So adding 100 to all scores changes");
    print("  nothing: only the differences matter.");
    print("\nNow say in your own words what a logarithm asks, what e is, and what a softmax does.");
}
