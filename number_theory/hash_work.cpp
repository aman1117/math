/// What makes a hash good, in two experiments.
///
/// 1. Mixing. Flip one bit of the key: how many of the 64 output bits change? A good hash changes each
///    of them with probability 1/2, so 32 on average. And what happens to keys with a pattern, such as
///    multiples of 256, if you keep only the low bits or only the top bits of the hash?
/// 2. Work. SHA-256 cut to a few bits: how many texts must you try until two of them have the same hash,
///    and how many until one has a GIVEN hash? The first number is about the square root of the second.
///
///     ./run number_theory/hash_work
///     ./run number_theory/hash_work --bits 24        (more bits: 16 times the work for every 4 bits)
#include <bit>
#include <cmath>
#include <functional>
#include <set>

#include "common/args.hpp"
#include "common/hash.hpp"
#include "common/random.hpp"
#include "number_theory/integers.hpp"

using namespace lab;
using namespace number_theory;

namespace {

using Hash = std::function<u64(u64)>;

struct Mixing {
    double changed = 0, lowest = 0, highest = 0;  // changed output bits; how often the lowest and the highest one flips
    std::size_t low_buckets = 0, top_buckets = 0;
};

Mixing measure(const Hash& h, int keys) {
    Mixing m;
    Random rng(1);
    const double tries = keys * 64.0;
    for (int k = 0; k < keys; ++k) {
        const u64 x = rng.getrandbits(64), hx = h(x);
        for (int bit = 0; bit < 64; ++bit) {
            const u64 diff = hx ^ h(x ^ u64{1} << bit);
            m.changed += std::popcount(diff) / tries;
            m.lowest += static_cast<double>(diff & 1) / tries;
            m.highest += static_cast<double>(diff >> 63) / tries;
        }
    }
    std::set<u64> low, top;
    for (u64 k = 0; k < 10000; ++k) {
        low.insert(h(256 * k) % 256);
        top.insert(h(256 * k) >> 56);
    }
    m.low_buckets = low.size();
    m.top_buckets = top.size();
    return m;
}

std::string years_at_ten_billion_per_second(double tries) {
    const double seconds = tries / 1e10;
    if (seconds < 1) return "less than a second";
    if (seconds < 86400) return f("{:.0f} seconds", seconds);
    const double years = seconds / 86400 / 365.25;
    return years < 1     ? f("{:.0f} days", seconds / 86400)
           : years < 1e4 ? f("{:,.0f} years", years)
                         : f("{:.0e} years", years);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Mixing and collisions: what a good hash has to do.");
    const i64 wanted_bits = args.integer("--bits", 20, "SHA-256 is cut to this many bits (8 to 24)");
    const i64 wanted_keys = args.integer("--keys", 500, "random keys for the mixing test");
    args.done();
    if (wanted_bits < 8 || wanted_bits > 24 || wanted_keys < 1 || wanted_keys > 100000) {
        eprint("Use 8 to 24 bits and 1 to 100,000 keys.");
        return 2;
    }
    const int bits = static_cast<int>(wanted_bits), keys = static_cast<int>(wanted_keys);

    print("1. MIXING: flip one bit of a 64-bit key.\n");
    print("{:28s} {:>14s} {:>12s} {:>12s} | {:>20s}", "", "output bits", "lowest bit", "highest bit",
          "keys 0, 256, 512, ...");
    print("{:28s} {:>14s} {:>12s} {:>12s} | {:>10s} {:>9s}", "hash", "that change", "flips", "flips", "% 256 uses",
          ">> 56 uses");
    const std::vector<std::pair<std::string, Hash>> hashes = {
        {"the key itself", [](u64 x) { return x; }},
        {"times 31", [](u64 x) { return x * 31; }},
        {"times a large odd number", [](u64 x) { return x * 0x9e3779b97f4a7c15ULL; }},
        {"SplitMix64", splitmix64},
        {"SHA-256, first 64 bits", [](u64 x) { return from_be(sha256(be_bytes(x, 8)).substr(0, 8)); }}};
    for (const auto& [name, h] : hashes) {
        const Mixing m = measure(h, keys);
        print("{:28s} {:>8.1f} of 64 {:>12.1%} {:>12.1%} | {:>10d} {:>10d}", name, m.changed, m.lowest, m.highest,
              m.low_buckets, m.top_buckets);
    }
    print("\n   In a product, bit j depends only on the bits 0 to j of the key, because a carry only moves");
    print("   to the left. So the lowest bit is not mixed at all, and the top bits are mixed best. That is");
    print("   why code takes the TOP bits of a product. SplitMix64 also moves top bits down (x ^ x >> 30).\n");

    const double results = std::pow(2.0, bits);
    print("2. WORK: SHA-256 cut to {} bits, which leaves {:,.0f} different results.\n", bits, results);
    const auto [one, two] = first_collision("text ", bits);
    double tries = 0;
    for (int run = 0; run < 20; ++run)
        tries += (first_collision("run " + std::to_string(run) + " text ", bits).second + 1) / 20.0;
    print("   Any two texts with the same hash: \"text {}\" and \"text {}\", after {:,} texts.", one, two, two + 1);
    print("   The average of 20 more runs is {:,.0f} texts. Expected: about 1.25 · √{:,.0f} = {:,.0f}.\n", tries,
          results, 1.2533 * std::sqrt(results));

    const int match = first_match("text ", short_hash("hello", bits), bits);
    tries = 0;
    for (int run = 0; run < 5; ++run)
        tries += (first_match("text ", short_hash("target " + std::to_string(run), bits), bits) + 1) / 5.0;
    print("   A text with the same hash as \"hello\": \"text {}\", after {:,} texts.", match, match + 1);
    print("   The average for 5 other targets is {:,.0f} texts. Expected: about {:,.0f}. (A single run can be much",
          tries, results);
    print("   faster or slower, like waiting for a six on a die.)\n");
    print("   The same work for longer hashes, at 10,000,000,000 hashes per second (one fast GPU):\n");
    print("   {:>8s} {:>26s} {:>26s}", "bits", "any two with one hash", "one with a given hash");
    for (const int b : {32, 64, 128, 256})
        print("   {:>8d} {:>26s} {:>26s}", b, years_at_ten_billion_per_second(1.2533 * std::pow(2.0, b / 2.0)),
              years_at_ten_billion_per_second(std::pow(2.0, b)));
    print("\n   This is the work if the hash has no weakness. MD5 and SHA-1 have one: people have built");
    print("   collisions for both. SHA-256 has no known weakness of this kind.");
}
