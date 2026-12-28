/// Build a number format with 6 bits, then watch the same rules at work in double, float and int8.
///
///   step 1  write down every number of the 6-bit format: the gaps double at each power of two
///   step 2  store 1.1, 2.2 and 3.3 in it, and add: 1.1 + 2.2 is not 3.3
///   step 3  the same in double: the bits of 0.1, 0.2 and 0.3
///   step 4  adding: small numbers disappear next to large ones, and the order counts
///   step 5  too large, too small, and "not a number": softmax breaks and is repaired
///   step 6  a grid with equal steps instead: int8 and 4 bits against bf16
///   step 7  solve an equation by halving, and see why it must stop
///
///     ./run numerics/tiny_float_visual                          (press Enter to go to the next step)
///     ./run numerics/tiny_float_visual --exponent 4 --mantissa 3    a format with 8 bits
#include <cmath>

#include "common/args.hpp"
#include "common/nd.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "numerics/floats.hpp"
#include "numerics/search.hpp"

using namespace numerics;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

std::string coloured(const Bits& b) { return b.sign + " " + yellow(b.exponent) + " " + cyan(b.mantissa); }
std::string arrow(const std::string& from, double to) { return f("{} is stored as {}", from, bold(f("{:g}", to))); }

/// Softmax as in the formula, without protection.
ArrD naive_softmax(const ArrD& z) {
    const ArrD e = exp(z);
    return e / sum(e);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Floating-point numbers, built from 6 bits.");
    const int e = static_cast<int>(args.integer("--exponent", 3, "exponent bits of the small format (2 to 4)"));
    const int m = static_cast<int>(args.integer("--mantissa", 2, "mantissa bits of the small format (1 to 3)"));
    args.done();
    if (e < 2 || e > 4 || m < 1 || m > 3) {
        eprint("--exponent must be 2, 3 or 4, and --mantissa 1, 2 or 3");
        return 2;
    }
    const Format tiny{"tiny", e, m};
    const std::vector<double> all = tiny.numbers();

    print("STEP 1: a number format with {} bits: 1 for the sign, {} for the {}, {} for the {}.\n", tiny.bits(), e,
          yellow("exponent"), m, cyan("mantissa"));
    print("  A number is 1.mantissa (in binary) times a power of two. The exponent code says which power.\n");
    const int per_row = 1 << m;
    std::size_t width = 0;
    for (const double x : all) width = std::max(width, f("{:g}", x).size() + 2);
    print("  {:>8s}  {:<12s} the numbers with the mantissas {} to {}", "code", "power", repeat("0", m), repeat("1", m));
    for (std::size_t row = 0; row < all.size() / static_cast<std::size_t>(per_row); ++row) {
        std::string line;
        for (int k = 0; k < per_row; ++k)
            line += rjust(f("{:g}", all[row * static_cast<std::size_t>(per_row) + static_cast<std::size_t>(k)]), width);
        const int power = row == 0 ? tiny.smallest_exponent() : static_cast<int>(row) - tiny.bias();
        print("  {:>8s}  {:<12s}{}{}", binary(row, e), f("2^{} · {}.m", power, row == 0 ? 0 : 1), line,
              row == 0 ? "   (special: no leading 1, so that 0 exists)" : "");
    }
    print("  {:>8s}  {:<12s}{}", repeat("1", e), "", "  infinity, and codes for \"not a number\"");
    print("\n  All of them on a line from 0 to {:g}:\n", tiny.largest());
    std::string line(70, ' ');
    for (const double x : all) line[static_cast<std::size_t>(std::lround(x / tiny.largest() * 69))] = '|';
    print("  {}", line);
    print("  0{}{:g}\n", repeat(" ", 68 - static_cast<long long>(f("{:g}", tiny.largest()).size()) + 1),
          tiny.largest());
    print("  Between two powers of two the gaps are equal. At each power of two they double (not at {:g}, where the",
          tiny.smallest_normal());
    print(
        "  special row ends): near 1 the gap is {:g}, near {:g} it is {:g}. Large numbers are rough, small ones fine.",
        tiny.epsilon(), tiny.largest(), tiny.gap(tiny.largest()));
    next_step();

    print("STEP 2: store three decimal numbers in this format. Each becomes the nearest number of the list.\n");
    const double x = tiny.round(1.1), y = tiny.round(2.2), z = tiny.round(3.3), xy = tiny.round(x + y);
    for (const auto& [text, value] : {std::pair<std::string, double>{"1.1", 1.1}, {"2.2", 2.2}, {"3.3", 3.3}})
        print("  {}   (error {:g}, half a gap would be {:g})", arrow(text, tiny.round(value)),
              std::abs(tiny.round(value) - value), tiny.gap(value) / 2);
    print("\n  Now add: {:g} + {:g} = {:g}{}. But 3.3 was stored as {:g}.", x, y, x + y,
          x + y == xy ? "" : f(", stored as {:g}", xy), z);
    print("  So in this format 1.1 + 2.2 {} 3.3. {}", xy == z ? green("==") : red("!="),
          xy == z ? "Here the errors happen to cancel." : "Nothing is broken: each step rounds once, correctly.");
    print("  The error of one rounding is at most half a gap: at most {:.1f}% of the number.",
          100 * tiny.epsilon() / 2);
    next_step();

    print("STEP 3: a double has {} + {} + {} = 64 bits. The rules are the same, the gaps are much smaller.\n", 1, 11,
          52);
    const double sum = 0.1 + 0.2;
    for (const auto& [name, v] :
         {std::pair<std::string, double>{"0.1", 0.1}, {"0.2", 0.2}, {"0.1 + 0.2", sum}, {"0.3", 0.3}})
        print("  {:<10s} {}", name, coloured(bits_of(FP64, v)));
    print("\n  0.1 cannot be written with a last binary digit: 0.000110011001100... never ends. So it is rounded:");
    print("      0.1        = {:.40f}...", 0.1);
    print("      0.1 + 0.2  = {:.40f}...", sum);
    print("      0.3        = {:.40f}...", 0.3);
    print("  The sum of the two rounded numbers is not the rounded sum. It is the next double:");
    print("  0.1 + 0.2 == 0.3 is {}, and the difference is {:.2g}, one gap near 0.3.",
          0.1 + 0.2 == 0.3 ? "true" : red("false"), sum - 0.3);
    print("  1.1 + 2.2 == 3.3 is {} too.", 1.1 + 2.2 == 3.3 ? "true" : red("false"));
    next_step();

    print("STEP 4: what happens to small numbers next to large ones?\n");
    const double big = std::ldexp(1.0, tiny.bias()), small = tiny.gap(big) / 2;  // exactly half a gap above `big`
    print("  In the small format, {:g} + {:g} lies exactly in the middle between {:g} and {:g}: ties go to the", big,
          small, big, big + tiny.gap(big));
    print("  number whose last bit is 0, so {:g} + {:g} = {:g}.", big, small, tiny.round(big + small));
    const double left = tiny.round(tiny.round(big + small) + small),
                 right = tiny.round(big + tiny.round(small + small));
    print("    ({:g} + {:g}) + {:g} = {}", big, small, small, red(f("{:g}", left)));
    print("     {:g} + ({:g} + {:g}) = {}   the true sum is {:g}\n", big, small, small, green(f("{:g}", right)),
          big + 2 * small);
    const float million = 16777216.0f;
    print("  The same in float: 16,777,216 + 1 = {:,.0f}. A counter of requests in a float stops there.\n",
          static_cast<double>(million + 1.0f));
    float naive = 0;
    std::vector<float> tenths(10000000, 0.1f);
    for (const float t : tenths) naive += t;
    const float pairwise = pairwise_sum(tenths.data(), static_cast<i64>(tenths.size()));
    double wide = 0;
    for (const float t : tenths) wide += t;
    print("  Add 0.1 ten million times in float (the true sum is 1,000,000):");
    print("    one after the other     {}", red(f("{:,.1f}", static_cast<double>(naive))));
    print("    in pairs, then pairs of pairs (common/nd.hpp)   {}", green(f("{:,.1f}", static_cast<double>(pairwise))));
    print("    with a double as the running sum                {}", green(f("{:,.1f}", wide)));
    print("  The more you have already, the larger the gap, and the more each 0.1 is rounded.");
    next_step();

    print("STEP 5: too large and too small.\n");
    const double top = tiny.largest();
    print("  The largest number of the small format is {:g}. {:g} + {:g} = {}.", top, top, tiny.gap(top),
          red(f("{}", tiny.round(top + tiny.gap(top)))));
    print("  The smallest number above 0 is {:g}. Half of it becomes {}.\n", tiny.smallest(),
          red(f("{:g}", tiny.round(tiny.smallest() / 2))));
    print("  In double the limits are far away, but exp() gets there quickly: exp(1000) = {}.", std::exp(1000.0));
    const ArrD scores = ArrD::of({1000, 1001, 1002});
    const ArrD broken = naive_softmax(scores), safe = naive_softmax(scores - max(scores));
    print("  Softmax of the scores 1000, 1001, 1002:");
    print("    as in the formula             {}   (infinity / infinity is \"not a number\")",
          red(f("{} {} {}", broken[0], broken[1], broken[2])));
    print("    after subtracting the maximum  {}   (the same as for the scores 0, 1, 2)",
          green(f("{:.3f} {:.3f} {:.3f}", safe[0], safe[1], safe[2])));
    print("  Subtracting the same number from every score changes nothing, because e^(z - c) = e^z / e^c.");
    print("  And then the largest exponent is 0, so nothing can overflow.");
    next_step();

    print("STEP 6: another way to use few bits: a grid with EQUAL steps.\n");
    const std::vector<double> weights = {0.31, -0.87, 0.02, 1.00};
    for (const int levels : {127, 7}) {
        const EvenGrid g = EvenGrid::for_values(weights, levels);
        print("  {} bits: whole numbers from -{} to {}, times one step of {:.4f} (the largest weight / {})",
              levels == 127 ? 8 : 4, levels, levels, g.step, levels);
        print("    {:>8s} {:>8s} {:>10s} {:>10s} {:>16s}", "weight", "code", "stored", "error", "error in %");
        for (const double w : weights) {
            const double r = g.round(w);
            const std::string share = f("{:.1f}%", 100 * std::abs(r - w) / std::abs(w));
            print("    {:>8.2f} {:>8d} {:>10.4f} {:>10.4f} {:>16s}", w, g.code(w), r, std::abs(r - w),
                  std::abs(r - w) > 0.05 * std::abs(w) ? red(rjust(share, 16)) : share);
        }
        print("    No error is larger than half a step, {:.4f}.\n", g.step / 2);
    }
    print("  bf16 (16 bits, floating point) for the same weights:");
    for (const double w : weights)
        print("    {:>8.2f} {:>19.4f} {:>27s}", w, BF16.round(w),
              f("{:.2f}%", 100 * std::abs(BF16.round(w) - w) / std::abs(w)));
    print("\n  A grid has the same limit for the absolute error everywhere: small weights suffer. Floating point");
    print("  has the same limit for the relative error everywhere: {:.2f}% in bf16.", 100 * BF16.epsilon() / 2);
    next_step();

    print(
        "STEP 7: solve an equation by halving. With a million objects algebra has no chance; three are enough here.\n");
    print("  Three objects are asked for 2, 1 and 1 times per second. A cache with room for 2 of them keeps each");
    print("  object for T seconds after its last request. For which T are 2 objects in the cache on average?");
    print("  An object is there if it was asked for in the last T seconds: with probability 1 - e^(-rate · T).");
    print("  T = 0 gives too few, T = 2 too many. The number only grows with T, so halve again and again:\n");
    double lo = 0, hi = 2;
    print("    {:>4s} {:>10s} {:>10s} {:>24s}", "step", "from", "to", "objects at the middle");
    for (int s = 1; s <= 10; ++s) {
        const double mid = (lo + hi) / 2, objects = objects_cached(mid);
        print("    {:>4d} {:>10.4f} {:>10.4f} {:>15.3f} {}   {}", s, lo, hi, objects,
              objects < 2 ? "too few " : "too many",
              repeat(" ", std::lround(lo * 20)) + repeat("█", std::max(1L, std::lround((hi - lo) * 20))));
        (objects < 2 ? lo : hi) = mid;
    }
    const auto [below, above] = bisect([](double T) { return objects_cached(T) - 2; }, 0, 2);
    print("\n  After {:.0f} halvings the ends are neighbours: {:.17g} and {:.17g}.", std::log2(2 / (above - below)),
          below, above);
    print("  No double lies between them. A loop that waits for `hi - lo < 1e-20` would never end.");
    print("  Algebra can solve this small case with a trick, T = ln(1 + sqrt(2)) = {:.15g}, and agrees.",
          std::log(1 + std::sqrt(2.0)));
    print("\nNow read \"Floating-point numbers\" in numerics/README.md again and explain it to someone.");
}
