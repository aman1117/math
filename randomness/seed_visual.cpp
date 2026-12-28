/// Everything grows out of one number. Follow a seed from a tiny generator to a die, a lottery, a shuffle, a
/// sentence, a probability and a queue.
///
///   step 1  a complete generator that you can run by hand
///   step 2  the same seed again, and another seed: a circle with two starting points
///   step 3  the real generator
///   step 4  the ruler: from a number between 0 and 1 to pages and waiting times
///   step 5  a fair die from random bits: throw away what is too large
///   step 6  a fair shuffle, place by place
///   step 7  the next word of a language model, with and without top-p
///   step 8  a probability by trying, and how wrong it is
///   step 9  a clock that jumps from event to event
///
///     ./run randomness/seed_visual                  (press Enter to go to the next step)
///     ./run randomness/seed_visual --seed 3         your own seed: everything changes, nothing breaks
#include <algorithm>
#include <cmath>
#include <limits>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "randomness/events.hpp"
#include "randomness/samplers.hpp"

using namespace randomness;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

std::string five_numbers(i64 seed) {
    TinyRng rng(seed);
    std::string s;
    for (int i = 0; i < 5; ++i) s += (i ? ", " : "") + std::to_string(rng.next());
    return s;
}
std::string ten_dice(i64 seed) {
    Random rng(seed);
    std::string s;
    for (int i = 0; i < 10; ++i) s += std::to_string(rng.randint(1, 6)) + " ";
    return s;
}

void tiny_generator(i64 seed) {
    print("STEP 1: a complete generator. The rule: times 5, plus 3, divide by 16, keep the remainder.\n");
    print("  A program can only calculate. Each \"random\" number is made from the one before it. For the");
    print("  first one there is nothing before it, so you must give a starting number: the {}.\n", bold("seed"));
    print("  {:>12s} {:>18s} {:>26s} {:>8s}", "last number", "times 5, plus 3", "take away 16, 16, ...", "next");
    TinyRng rng(seed);
    i64 last = floormod(seed, TinyRng::SIZE);
    for (int i = 0; i < 5; ++i) {
        const i64 product = 5 * last + 3, next = rng.next();
        print("  {:>12s} {:>18d} {:>26s} {:>8s}", i ? std::to_string(last) : f("seed {}", last), product,
              f("{} − {} × 16", product, product / 16), green(f("{:>8d}", next)));
        last = next;
    }
    print("\n  The numbers look mixed, but nothing here is left to chance.");
    print("  Before you go on: what do you get if you start with the same seed again?");
}

void circle(i64 seed, i64 other) {
    print("STEP 2: the same seed again, and another seed.\n");
    print("  seed {:>2d}         {}", seed, five_numbers(seed));
    print("  seed {:>2d} again   {}     {}", seed, five_numbers(seed), green("the same calculation, the same numbers"));
    print("  seed {:>2d}         {}\n", other, five_numbers(other));
    std::string line = "  ", marks = "  ";
    TinyRng rng(seed);
    i64 at = seed;
    for (int i = 0; i < 16; ++i, at = rng.next()) {
        const std::string cell = f("{:>2d}", at);
        line += (at == seed    ? green(cell)
                 : at == other ? yellow(cell)
                               : cell) +
                (i < 15 ? " → " : " → back to the first");
        marks += at == seed || at == other ? " ↑   " : "     ";
    }
    print("{}\n{}", line, marks);
    print("  The rule walks through all 16 numbers in one circle. A seed is only the place where you");
    print("  get on. That is all a seed is.");
    print("\n  And a warning. The numbers are, in turn:");
    std::string parity;
    TinyRng again(seed);
    for (int i = 0; i < 12; ++i) parity += again.next() % 2 ? "odd " : "even ";
    print("  {}...", parity);
    print("  A coin made from this generator would not be random at all. Real generators are tested for");
    print("  such patterns.");
}

void real_generator(i64 seed) {
    print("STEP 3: the real generator. It remembers 624 numbers instead of one; the idea is the same.\n");
    print("  Ten throws of a die:\n");
    print("  {:<26s} {}", f("Random rng({});", seed), ten_dice(seed));
    print("  {:<26s} {}     {}", f("Random rng({});", seed), ten_dice(seed), green("the same seed, the same throws"));
    const i64 other = seed == std::numeric_limits<i64>::max() ? 0 : seed + 1;
    print("  {:<26s} {}", f("Random rng({});", other), ten_dice(other));
    print("\n  Its circle has 2^19937 − 1 steps, a number with 6,002 digits.");
    print("  Everything below uses Random({}). Whoever types this seed sees the same numbers as you.", seed);
}

void ruler(Random& rng) {
    print("STEP 4: a number between 0 and 1 chooses a page. Page A has 50%, B 30%, C 20%.\n");
    const Weights share = {0.5, 0.3, 0.2};
    const std::string names = "ABC";
    print("  0                        0.5            0.8       1");
    print("  {}{}{}", blue(repeat("A", 25)), yellow(repeat("B", 15)), green(repeat("C", 10)));
    for (int i = 0; i < 5; ++i) {
        const double u = rng.random();
        print("  {:<50s}   u = {:.3f} → page {}", repeat(" ", static_cast<int>(u * 50)) + "↑", u,
              names[on_the_ruler(share, u)]);
    }
    std::vector<int> count(3);
    for (int i = 0; i < 10000; ++i) ++count[on_the_ruler(share, rng.random())];
    print("\n  10,000 numbers:");
    for (std::size_t i = 0; i < 3; ++i)
        print("    page {} {:>6.1%}  {}", names[i], count[i] / 10000.0, bar(count[i], 6000, 36));
    print("  A long piece is hit more often. That is the whole proof.\n");
    print("  The same with a curve instead of pieces gives waiting times, 10 ms on average:");
    std::string line = "    ";
    for (int i = 0; i < 7; ++i) line += f("{:.1f}  ", waiting_time(1 - rng.random(), 10));
    print("{}", line);
    print("  Each of them is −10 · ln(1 − u). Many are short, a few are long.");
}

void die_from_bits(Random& rng) {
    print("STEP 5: a fair die from three random bits. They give 0 to 7, but a die has only 6 sides.\n");
    std::string line = "  ";
    int kept = 0, drawn = 0;
    while (kept < 16) {
        const i64 x = rng.below(8);
        ++drawn;
        line += x < 6 ? green(std::to_string(x)) + " " : red("(" + std::to_string(x) + ")") + " ";
        kept += x < 6;
    }
    print("{}", line);
    print("\n  {} are kept, {} in brackets are too large: thrown away, drawn again.", kept, drawn - kept);
    print("  All six kept results have the same chance, 1/8 out of 6/8, so each one comes with 1/6.\n");
    print("  The \"clever\" way is to use them all with x % 6. Count what 0 to 7 turn into:");
    print("    0 1 2 3 4 5 6 7   →   0 1 2 3 4 5 {} {}", red("0"), red("1"));
    print("  Now 0 and 1 come twice as often. That is {}.", bold("modulo bias"));
}

void shuffle_by_hand(Random& rng) {
    print("STEP 6: a fair shuffle. Fill the places from the last to the first. Choose only among");
    print("those that are left.\n");
    std::string items = "ABCDE";
    double chance = 1;
    print("  start      {}", items);
    for (std::size_t i = items.size(); i-- > 1;) {
        const auto j = static_cast<std::size_t>(rng.below(static_cast<i64>(i) + 1));
        chance /= static_cast<double>(i + 1);
        const std::string left = items.substr(0, i + 1);
        std::swap(items[i], items[j]);
        print("  place {}    {}{}     choose 1 of {}: {}", i + 1, items.substr(0, i), green(items.substr(i)), left,
              items[i]);
    }
    print("\n  The chance of exactly this order: 1/5 · 1/4 · 1/3 · 1/2 = 1/{:.0f}. Every other order has", 1 / chance);
    print("  the same chance, because only one way leads to it.");
    print("  ./run randomness/fair_or_not goes through every way and counts.");
}

void next_word(Random& rng) {
    print("STEP 7: a language model has read \"The cat sleeps on the\". What comes next?\n");
    const std::vector<std::string> words = {"mat", "sofa", "roof", "moon", "spoon"};
    const Weights p = {0.50, 0.25, 0.17, 0.05, 0.03}, cut = top_p(p, 0.9);
    print("  {:>8s} {:>10s} {:>12s}", "", "model", "top-p 0.9");
    double sum = 0;
    for (std::size_t i = 0; i < words.size(); ++i) {
        sum += p[i];
        print("  {:>8s} {:>10.0%} {:>12.1%}   {}", words[i], p[i], cut[i],
              f("together so far {:.0%}{}", sum, i + 1 == top_p_count(p, 0.9) ? ": enough, cut here" : ""));
    }
    for (const auto& [name, q] : {std::pair<std::string, const Weights&>{"the model", p}, {"with top-p", cut}}) {
        std::string line;
        int odd = 0;
        for (int i = 0; i < 100; ++i) {
            const std::size_t w = on_the_ruler(q, rng.random());
            odd += w >= 3;
            if (i < 9) line += (w >= 3 ? red(words[w]) : words[w]) + " ";
        }
        print("\n  {:>10s}: {}...", name, line);
        print("  {:>10s}  {} of 100 draws are \"moon\" or \"spoon\"", "", odd);
    }
    print("\n  The words that stay keep their relation: a mat is twice as likely as a sofa in both columns.");
}

void monte_carlo(Random& rng) {
    print("STEP 8: how likely is at least one \"spoon\" (3%) in a text of 100 words? Write many texts");
    print("and count.\n");
    const double truth = 1 - std::pow(0.97, 100);
    print("  {:>8s} {:>12s} {:>16s} {:>14s}", "texts", "with spoon", "typical error", "real error");
    int hits = 0, n = 0;
    for (const int stop : {10, 100, 1000, 10000, 100000}) {
        for (; n < stop; ++n) {
            bool spoon = false;
            for (int w = 0; w < 100; ++w) spoon |= rng.random() < 0.03;
            hits += spoon;
        }
        const double share = static_cast<double>(hits) / n;
        print("  {:>8,} {:>12.2%} {:>16.2%} {:>14.2%}", n, share, std::sqrt(share * (1 - share) / n),
              std::abs(share - truth));
    }
    print("\n  The formula says 1 − 0.97^100 = {}. 100 times as many texts give one more correct",
          green(f("{:.2%}", truth)));
    print("  digit, because the number of texts stands under a square root.");
}

void jumping_clock() {
    print("STEP 9: time. One server and four requests. They arrive at 0, 2, 3 and 10 s and need 4, 3,");
    print("1 and 2 s. The clock jumps to the next thing that happens.\n");
    const ServerRun run = one_server({{0, 4}, {2, 3}, {3, 1}, {10, 2}}, true);
    print("  {:>6s}   {:<14s} {:<14s} {}", "clock", "event", "waiting", "inside");
    double last = 0;
    for (const Moment& m : run.log) {
        std::string waiting;
        for (const int w : m.waiting) waiting += std::to_string(w) + " ";
        print("  {:>4g} s   {:<14s} {:<14s} {}{}", m.time, f("{} {}", m.request, m.arrival ? "arrives" : "is done"),
              waiting.empty() ? "nobody" : waiting, repeat("#", m.inside),
              m.time - last > 1 ? dim(repeat(" ", 6 - m.inside) + f("(jumped over {:g} s)", m.time - last)) : "");
        last = m.time;
    }
    print("\n  {} steps for {:g} seconds. Between two events nothing changes, so there is nothing to miss.", run.events,
          run.end);
    print("  Average wait: (0 + 2 + 4 + 0) / 4 = {:g} s.", average(run.wait));
    print("\nNow run ./run randomness/retry_crowd: 1,000 clients on the same kind of clock.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "From one seed to a die, a lottery, a shuffle, a sentence, a probability and a queue.");
    const i64 seed = args.integer(
        "--seed", 7, "the starting number, 0 to 15 for the tiny generator (larger ones are taken modulo 16)");
    args.done();
    const i64 tiny = floormod(seed, TinyRng::SIZE), other = tiny == 2 ? 7 : 2;
    Random rng(seed);

    tiny_generator(tiny);
    next_step();
    circle(tiny, other);
    next_step();
    real_generator(seed);
    next_step();
    ruler(rng);
    next_step();
    die_from_bits(rng);
    next_step();
    shuffle_by_hand(rng);
    next_step();
    next_word(rng);
    next_step();
    monte_carlo(rng);
    next_step();
    jumping_clock();
}
