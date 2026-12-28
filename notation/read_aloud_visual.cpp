/// Read real formulas aloud, then run them by hand, one round of the loop at a time. One step for
/// each lesson:
///
///   step 1  letters and small numbers: a neuron, name by name
///   step 2  the big signs: a sum is a loop that starts at 0, a product is a loop that starts at 1
///   step 3  intervals: a range that has its start but not its end fits to its neighbour
///   step 4  max and argmax: how large is the winner, and where does it stand?
///   step 5  about, much less, proportional: what may be left out?
///   step 6  percent and percentage points: one event, three correct sentences
///   step 7  powers of ten: a long division without counting zeros
///
///     ./run notation/read_aloud_visual                      (press Enter to go to the next step)
///     ./run notation/read_aloud_visual --step 4 --scores -7.2 -3.1 -5
///     ./run notation/read_aloud_visual --step 6 --changes 10 10 10
///     ./run notation/read_aloud_visual --step 7 --bytes 1e15 --speed 1e9
#include <algorithm>
#include <cmath>
#include <limits>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// "3" or "−3", with a real minus sign.
std::string number(double x) { return replace_all(f("{:g}", x), "-", "−"); }
/// A negative number in front of a product needs brackets: (−1) · 3.
std::string factor(double x) { return x < 0 ? "(" + number(x) + ")" : number(x); }

/// 12 as small raised digits: ¹².
std::string superscript(int n) {
    static const std::vector<std::string> digits = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};
    std::string s = n < 0 ? "⁻" : "";
    for (const char c : std::to_string(std::abs(n))) s += digits[static_cast<std::size_t>(c - '0')];
    return s;
}

/// x = digits · 10^exponent with 1 <= digits < 10.
struct Scientific {
    double digits;
    int exponent;
    std::string text() const { return f("{:.3g} · 10{}", digits, superscript(exponent)); }
};
Scientific scientific(double x) {
    const int e = static_cast<int>(std::floor(std::log10(x)));
    const double d = x / std::pow(10, e);
    return d >= 9.9995 ? Scientific{d / 10, e + 1} : Scientific{d, e};
}

const std::vector<double> x = {1, 2, 3}, w = {2, 0.5, -1};
const double b = 4;

void letters() {
    print("STEP 1: a letter is a name for a number. A small number below it is a position in a list.\n");
    print("  The formula    {}", bold("z = w₁x₁ + w₂x₂ + w₃x₃ + b"));
    print("  Say it         \"z equals w one times x one, plus w two times x two, plus w three times");
    print("                  x three, plus b\". Two names side by side are multiplied.\n");
    print("  {:<8} {:<8} {}", "maths", "C++", "number");
    const std::vector<std::string> low = {"₁", "₂", "₃"};
    for (std::size_t i = 0; i < 3; ++i) print("  {:<8} {:<8} {}", "x" + low[i], f("x[{}]", i), number(x[i]));
    for (std::size_t i = 0; i < 3; ++i) print("  {:<8} {:<8} {}", "w" + low[i], f("w[{}]", i), number(w[i]));
    print("  {:<8} {:<8} {}\n", "b", "b", number(b));
    print("  Put the numbers in the place of the names, then calculate:\n");
    std::vector<std::string> products;
    double z = b;
    for (std::size_t i = 0; i < 3; ++i) {
        products.push_back(factor(w[i]) + " · " + number(x[i]));
        z += w[i] * x[i];
    }
    print("      z = {} + {}", join(products, " + "), number(b));
    print("        = 2 + 1 − 3 + 4");
    print("        = {}", green(number(z)));
}

void sums() {
    print("STEP 2: the same neuron with the sum sign.\n");
    print("       3");
    print("  {}      \"z equals the sum of w i times x i, for i from 1 to 3, plus b\"", bold("z =  Σ  wᵢxᵢ + b"));
    print("      i=1\n");
    print("  {}", cyan("double z = 0;                            // the sum of nothing is 0"));
    print("  {}", cyan("for (int i = 1; i <= 3; ++i)             // below the sign: start; on top: the last i"));
    print("  {}", cyan("    z += w[i - 1] * x[i - 1];            // right of the sign: what is added"));
    print("  {}\n", cyan("z += b;                                  // not part of the sum: added once"));
    print("  {:>7} {:>6} {:>6} {:>8} {:>8}", "i", "wᵢ", "xᵢ", "wᵢxᵢ", "z so far");
    double z = 0;
    print("  {:>7} {:>6} {:>6} {:>8} {:>8}", "start", "", "", "", number(z));
    for (std::size_t i = 0; i < 3; ++i) {
        z += w[i] * x[i];
        print("  {:>7} {:>6} {:>6} {:>8} {:>8}   {}", i + 1, number(w[i]), number(x[i]), number(w[i] * x[i]), number(z),
              green(bar(z, 4, 16)));
    }
    print("  {:>7} {:>6} {:>6} {:>8} {:>8}   {}\n", "+ b", "", "", number(b), number(z + b), green(bar(z + b, 4, 16)));

    print("  Π is the same loop with \"times\" in place of \"plus\". It starts at 1, not at 0.");
    print("  Five services in a chain, each one up 99% of the time:\n");
    double up = 1;
    print("  {:>7} {:>8} {:>8}", "i", "up", "down");
    print("  {:>7} {:>8.4f} {:>8.4f}", "start", up, 1 - up);
    for (int i = 1; i <= 5; ++i) {
        up *= 0.99;
        print("  {:>7} {:>8.4f} {:>8.4f}   {}", i, up, 1 - up, red(bar(1 - up, 0.05, 20)));
    }
    print("\n  The whole chain is up {} of the time. Start this loop at 0 and it stays 0 for ever:",
          bold(f("{:.1f}%", up * 100)));
    print("  the product of nothing must be the number that changes nothing, and that is 1.");
}

void intervals() {
    print("STEP 3: [a, b) contains a but not b. Which partition owns the key 100?\n");
    const std::vector<int> cut = {0, 100, 250, 400};
    print("  {:>6} {:>10} {:>12} {:>12} |  {}", "", "", "", "", "how many partitions own the key?");
    print("  {:>6} {:>10} {:>12} {:>12} | {:>10} {:>10} {:>10}", "key", "[0, 100)", "[100, 250)", "[250, 400)",
          "[a, b)", "[a, b]", "(a, b)");
    for (const int key : {0, 99, 100, 101, 249, 250, 399}) {
        int half = 0, closed = 0, open = 0;
        std::vector<std::string> in;
        for (std::size_t p = 0; p + 1 < cut.size(); ++p) {
            const int lo = cut[p], hi = cut[p + 1];
            half += lo <= key && key < hi;
            closed += lo <= key && key <= hi;
            open += lo < key && key < hi;
            in.push_back(lo <= key && key < hi ? "yes" : "");
        }
        const auto homes = [](int n) {
            return n == 1 ? rjust(std::to_string(n), 10) : red(rjust(std::to_string(n), 10));
        };
        print("  {:>6} {:>10} {:>12} {:>12} | {} {} {}", key, in[0], in[1], in[2], homes(half), homes(closed),
              homes(open));
    }
    print("\n  With [a, b) every key has exactly one home. With both ends included the keys on a border");
    print("  have two homes, with both ends left out they have none.");
    print("  And counting is easy: [100, 250) has 250 − 100 = {} whole numbers.", bold("150"));
}

void best_of(const std::vector<double>& scores) {
    print("STEP 4: max asks \"how much?\", argmax asks \"where?\". One loop answers both.\n");
    print("  {}", cyan("double best = -INFINITY;  int where = 0;            // the largest of nothing"));
    print("  {}\n", cyan("for (int i = 1; i <= n; ++i) if (s[i - 1] > best) best = s[i - 1], where = i;"));
    double best = -std::numeric_limits<double>::infinity();
    std::size_t where = 0;
    print("  {:>7} {:>8} {:>12} {:>8}", "i", "sᵢ", "best so far", "where");
    print("  {:>7} {:>8} {:>12} {:>8}", "start", "", "−∞", "");
    for (std::size_t i = 0; i < scores.size(); ++i) {
        const bool better = scores[i] > best;
        if (better) {
            best = scores[i];
            where = i + 1;
        }
        print("  {:>7} {:>8} {:>12} {:>8}   {}", i + 1, number(scores[i]), number(best), where,
              better ? green("new best") : "");
    }
    print("\n  max = {}, argmax = {}.", bold(number(best)), bold(std::to_string(where)));
    print("  Now change all scores with a function that keeps their order:\n");
    const auto show = [&](const std::string& name, double (*fn)(double)) {
        std::vector<double> t;
        for (const double s : scores) t.push_back(fn(s));
        const auto it = std::max_element(t.begin(), t.end());
        print("  {:<22} max {:>10}   argmax {}", name, replace_all(f("{:.6g}", *it), "-", "−"), it - t.begin() + 1);
    };
    show("sᵢ / 2", [](double s) { return s / 2; });
    show("sᵢ + 100", [](double s) { return s + 100; });
    show("e to the power sᵢ", [](double s) { return std::exp(s); });
    show("−sᵢ (turns the order)", [](double s) { return -s; });
    print("\n  The first three move the height of the winner, never its place. The last one turns the order around.");
}

void approximately() {
    print("STEP 5: how wrong is it to leave the small part out?\n");
    print("  {:>8} {:>6} | {:>10} {:>12} | {:>16} {:>8}", "a", "b", "exact a+b", "without a", "error in %", "a / b");
    for (const double a : {100.0, 10.0, 1.0, 0.1}) {
        const double exact = a + 100;
        print("  {:>8g} {:>6} | {:>10g} {:>12} | {:>15.2f}% {:>7g}%   {}", a, 100, exact, 100, a / exact * 100, a,
              red(bar(a / exact, 0.5, 20)));
    }
    print("\n  The error is never larger than a / b, and almost equal to it when a is small. So \"a ≪ b\"");
    print("  (a is much less than b) is a permission: you may drop a, and you know what it costs.\n");
    print("  \"n ∝ 1/δ²\" (n is proportional to one over delta squared) hides a constant. Suppose that");
    print("  10,000 users are enough to see an effect δ of 2 points:\n");
    print("  {:>8} {:>10} {:>12}", "δ", "users n", "n · δ²");
    for (const double d : {4.0, 2.0, 1.0, 0.5})
        print("  {:>8g} {:>10,.0f} {:>12,.0f}   {}", d, 40000 / (d * d), 40000.0, blue(bar(1 / (d * d), 4, 32)));
    print("\n  Half the effect needs 4 times the users. The constant 40,000 was not needed for that:");
    print("  it cancels when you compare two cases.");
}

void percent(const std::vector<double>& changes) {
    print("STEP 6: a cache gets 100,000 requests per second. Its hit ratio falls from 99% to 98%.\n");
    print("  {:<28} {:>8} {:>8}   {}", "", "before", "after", "change");
    print("  {:<28} {:>8} {:>8}   {}", "hit ratio", "99%", "98%", "−1 percentage point");
    print("  {:<28} {:>8,} {:>8,}   {}", "hits per second", 99000, 98000, "−1% (1,000 of 99,000)");
    print("  {:<28} {:>8,} {:>8,}   {}\n", "misses per second", 1000, 2000,
          red("+100%: the database gets twice the load"));
    print("  All three sentences are true. Always ask: percent of what?\n");
    print("  A chain of changes. Each percentage is taken from the value just before it:\n");
    double value = 100, added = 0;
    print("  {:>10} {:>12} {:>10}", "change", "factor", "value");
    print("  {:>10} {:>12} {:>10}", "start", "", number(value));
    for (const double c : changes) {
        value *= 1 + c / 100;
        added += c;
        print("  {:>10} {:>12} {:>10}   {}", (c < 0 ? "−" : "+") + f("{:g}%", std::abs(c)), f("× {:g}", 1 + c / 100),
              number(round_to(value, 4)), blue(bar(value, 200, 40)));
    }
    const auto change = [](double c) { return (c < 0 ? "−" : c > 0 ? "+" : "") + f("{:.4g}%", std::abs(c)); };
    print("\n  Together: {}. Adding the percentages would say {}: percent changes multiply, they don't add.",
          bold(change(value - 100)), change(added));
}

void powers(double bytes, double speed) {
    const Scientific top = scientific(bytes), bottom = scientific(speed), t = scientific(bytes / speed);
    print("STEP 7: copy {:.4g} TB at {:.4g} MB per second. How long does it take?\n", bytes / 1e12, speed / 1e6);
    print("  1. Write both numbers as (1 to 10) times a power of ten.");
    print("         {:>12} = {} bytes", f("{:.4g} TB", bytes / 1e12), top.text());
    print("         {:>12} = {} bytes per second\n", f("{:.4g} MB/s", speed / 1e6), bottom.text());
    print("  2. Divide the numbers in front:  {:.3g} / {:.3g} = {:.3g}", top.digits, bottom.digits,
          top.digits / bottom.digits);
    print("     Subtract the exponents:       {} − {} = {}   (each ten below cancels one ten above)\n",
          number(top.exponent), factor(bottom.exponent), number(top.exponent - bottom.exponent));
    print("  3. The time is {} seconds = {} hours.\n", bold(t.text()), bold(f("{:.3g}", bytes / speed / 3600)));
    print("  Two kinds of prefix, and the gap between them grows:\n");
    print("  {:>6} {:>8} | {:>6} {:>8} | {}", "", "bytes", "", "bytes", "the binary one is larger by");
    const std::vector<std::string> names = {"K", "M", "G", "T", "P", "E"};
    for (int k = 1; k <= 6; ++k) {
        const double gap = std::pow(1.024, k) - 1;
        print("  {:>6} {:>8} | {:>6} {:>8} | {:>5.1f}%  {}",
              (k == 1 ? "k" : names[static_cast<std::size_t>(k - 1)]) + "B", "10" + superscript(3 * k),
              names[static_cast<std::size_t>(k - 1)] + "iB", "2" + superscript(10 * k), gap * 100,
              yellow(bar(gap, 0.16, 32)));
    }
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Seven formulas of the two repos, read aloud and then calculated step by step.");
    const i64 first = args.integer("--step", 1, "start at this step (1 to 7)");
    const std::vector<double> scores = args.reals("--scores", {2, 5, 1, 4}, "step 4: the numbers to compare");
    const std::vector<double> changes = args.reals("--changes", {50, -50}, "step 6: changes in percent");
    const double bytes = args.real("--bytes", 6e12, "step 7: how much is copied");
    const double speed = args.real("--speed", 2e8, "step 7: bytes per second");
    args.done();
    const auto within = [](const std::vector<double>& v, double lo, double hi) {
        return std::all_of(v.begin(), v.end(), [&](double e) { return e >= lo && e <= hi; });
    };
    std::string wrong;
    if (first < 1 || first > 7)
        wrong = "--step must be 1 to 7";
    else if (scores.empty() || !within(scores, -500, 500))
        wrong = "--scores needs one or more numbers from -500 to 500 (e^710 is too large for a double)";
    else if (!within(changes, -100, 10000))
        wrong = "--changes needs numbers from -100 to 10000: nothing can fall by more than 100%";
    else if (!within({bytes, speed}, 1, 1e24))
        wrong = "--bytes and --speed must lie between 1 and 1e24";
    if (!wrong.empty()) {
        eprint("{}", wrong);
        return 2;
    }
    for (i64 step = first; step <= 7; ++step) {
        if (step > first) next_step();
        if (step == 1) letters();
        if (step == 2) sums();
        if (step == 3) intervals();
        if (step == 4) best_of(scores);
        if (step == 5) approximately();
        if (step == 6) percent(changes);
        if (step == 7) powers(bytes, speed);
    }
    print("\nNow open one section of the ml or system-design repo and read its first formula aloud.");
}
