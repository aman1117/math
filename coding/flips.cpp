/// Store 4 bits in different ways, then flip bits. What can be repaired, what is only noticed, and what
/// goes wrong in silence? Nothing here is random: the program tries every pattern.
///
/// 1. Every pattern of flipped bits, and every pattern of missing bits, compared with the rule from the
///    smallest distance d: notice d - 1, repair (d - 1) / 2, fill in d - 1.
/// 2. A bad connection that flips each bit with a small probability: how often do the 4 bits arrive wrong?
///
///     ./run coding/flips
///     ./run coding/flips --copies 5 --noise 0.05
#include <cmath>

#include "coding/codes.hpp"
#include "common/args.hpp"

using namespace lab;
using namespace coding;

namespace {

struct Code {
    std::string name;
    int length;  // how many bits are stored for 4 bits of data
    std::vector<u64> words;
};

std::vector<Code> all_codes(int copies) {
    std::vector<Code> codes = {{"4 plain bits", 4, {}},
                               {"one parity bit", 5, {}},
                               {"Hamming, 7 bits", 7, {}},
                               {"Hamming + parity bit", 8, {}},
                               {f("{} copies", copies), 4 * copies, {}}};
    for (int data = 0; data < 16; ++data) {
        const u64 d = static_cast<u64>(data);
        u64 copied = 0;
        for (int c = 0; c < copies; ++c) copied = copied << 4 | d;
        codes[0].words.push_back(d);
        codes[1].words.push_back(d | static_cast<u64>(std::popcount(d) & 1) << 4);
        codes[2].words.push_back(hamming_word(data));
        codes[3].words.push_back(hamming_word_with_parity(data));
        codes[4].words.push_back(copied);
    }
    return codes;
}

/// What happens to a stored word when the bits in `damage` flip and the reader takes the nearest code word?
enum class Result { right, noticed, wrong };
Result after(const Code& code, u64 stored, u64 damage) {
    const std::vector<u64> best = nearest(code.words, stored ^ damage);
    return best.size() > 1 ? Result::noticed : best[0] == stored ? Result::right : Result::wrong;
}

/// The largest n so that a promise holds for every pattern with 1 to n bits, for every stored word.
template <class Promise>
int largest(const Code& code, Promise holds) {
    std::vector<bool> good(static_cast<std::size_t>(code.length) + 1, true);
    for (const u64 stored : code.words)
        for (u64 pattern = 1; pattern < u64{1} << code.length; ++pattern) {
            const auto size = static_cast<std::size_t>(std::popcount(pattern));
            if (good[size] && !holds(stored, pattern)) good[size] = false;
        }
    int n = 0;
    while (n < code.length && good[static_cast<std::size_t>(n) + 1]) ++n;
    return n;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Flip bits in stored words and see what a code can do about it.");
    const int copies = static_cast<int>(args.integer("--copies", 3, "how many copies the last code keeps (2 to 5)"));
    const double p = args.real("--noise", 0.01, "part 2: the probability that a bit flips");
    args.done();
    if (copies < 2 || copies > 5 || p < 0 || p > 0.5) {
        eprint("need 2 to 5 copies and a noise between 0 and 0.5");
        return 2;
    }
    const std::vector<Code> codes = all_codes(copies);

    print("1. Every pattern of flipped or missing bits, for all 16 stored words. A star marks what the distance");
    print("   d promises: d - 1, (d - 1) / 2 rounded down, d - 1.\n");
    print("   {:<22s} {:>5s} {:>3s} {:>18s} {:>18s} {:>18s}", "code", "bits", "d", "notices up to", "repairs up to",
          "fills in up to");
    for (const Code& code : codes) {
        const int d = smallest_distance(code.words);
        const int notice = largest(code, [&](u64 stored, u64 damage) {
            return std::find(code.words.begin(), code.words.end(), stored ^ damage) == code.words.end();
        });
        const int repair =
            largest(code, [&](u64 stored, u64 damage) { return after(code, stored, damage) == Result::right; });
        const int fill =
            largest(code, [&](u64 stored, u64 unknown) { return fitting(code.words, stored, unknown).size() == 1; });
        const auto cell = [](int measured, int promised) {
            return f("{}{}", measured, measured == promised ? " *" : "  ");
        };
        print("   {:<22s} {:>5d} {:>3d} {:>18s} {:>18s} {:>18s}", code.name, code.length, d, cell(notice, d - 1),
              cell(repair, (d - 1) / 2), cell(fill, d - 1));
    }
    print("\n   A flipped bit at an unknown place is twice as expensive as a missing bit.\n");

    print("2. A connection flips each bit with the probability {:g}. The receiver takes the nearest code word.\n", p);
    print("   {:<22s} {:>5s} {:>22s} {:>22s}", "code", "bits", "4 bits arrive wrong", "noticed, ask again");
    for (const Code& code : codes) {
        double wrong = 0, noticed = 0;
        for (u64 damage = 1; damage < u64{1} << code.length; ++damage) {  // every word behaves like the first one
            const int flips = std::popcount(damage);
            const double chance = std::pow(p, flips) * std::pow(1 - p, code.length - flips);
            const Result r = after(code, code.words[0], damage);
            (r == Result::wrong ? wrong : noticed) += r == Result::right ? 0 : chance;
        }
        const auto once_in = [](double x) {
            if (x == 0) return std::string("never");
            return x > 0.1        ? f("in {:.0f}% of all cases", 100 * x)
                   : 1 / x < 1e12 ? f("once in {:,.0f}", 1 / x)
                                  : f("once in {:.1e}", 1 / x);
        };
        print("   {:<22s} {:>5d} {:>22s} {:>22s}", code.name, code.length, once_in(wrong), once_in(noticed));
    }
    print("\n   Hamming's code repairs one flip, as three copies do, but with 3 extra bits and not 8. One more bit");
    print("   turns most silent mistakes into a warning. The memory of servers works like this.");
}
