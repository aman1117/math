/// "Any k of the n shards are enough." Is that true? Try every way to lose m shards, for several ways to
/// make the m extra shards. Two of them look right and lose data.
///
///     ./run coding/any_k_of_n
///     ./run coding/any_k_of_n --k 4 --m 2
#include <cmath>

#include "coding/codes.hpp"
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;
using namespace coding;

namespace {

/// The curve through the data once more, but calculated with uint8_t. For whole numbers as places, all
/// weights are whole numbers, so no division is needed to store the shards. The trouble comes later:
/// modulo 256 a table can be undone only if its determinant is odd, because only odd numbers have an
/// inverse. So it is enough to know every weight modulo 2.
Matrix curve_code_modulo_2(int k, int m) {
    std::vector<double> places(static_cast<std::size_t>(k));
    std::iota(places.begin(), places.end(), 0.0);
    Matrix g = identity(k);
    for (int x = k; x < k + m; ++x) {
        g.emplace_back();
        for (const double w : weights(Ordinary{}, places, static_cast<double>(x)))
            g.back().push_back(static_cast<int>(floormod(static_cast<i64>(std::llround(w)), 2)));
    }
    return g;
}

std::string shard_names(const std::vector<int>& lost, int k) {
    std::vector<std::string> names;
    for (const int i : lost) names.push_back(i < k ? f("D{}", i) : f("P{}", i - k));
    return join(names, " ");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Try every way to lose m of k + m shards.");
    const int k = static_cast<int>(args.integer("--k", 10, "data shards (2 to 14)"));
    const int m = static_cast<int>(args.integer("--m", 4, "extra shards (1 to 5)"));
    args.done();
    if (k < 2 || k > 14 || m < 1 || m > 5) {
        eprint("need 2 to 14 data shards and 1 to 5 extra shards");
        return 2;
    }
    const std::size_t ways = choices(k + m, m).size();
    const std::string extra = m == 1 ? "1 extra shard P0" : f("{} extra shards P0 to P{}", m, m - 1);
    print("{} data shards D0 to D{}, {}: {:,} ways to lose {} of {}.\n", k, k - 1, extra, ways, m, k + m);
    print("  {:<58s} {:>12s}   {}", "how the extra shards are made", "data lost in", "for example");
    const auto line = [&](const std::string& how, const std::vector<std::vector<int>>& fatal) {
        const std::string count = f("{:>12,}", fatal.size());
        print("  {:<58s} {}{}", how, fatal.empty() ? green(count) : red(count),
              fatal.empty() ? "" : "   without " + shard_names(fatal[0], k));
    };
    line("more points of the curve through the data, GF(256)", fatal_losses(FAST, curve_code(k, m), m));
    line("the same without fixed factors: 1 / (x + y), GF(256)", fatal_losses(FAST, cauchy_code(k, m), m));
    const auto wrapped = fatal_losses(Modulo{2}, curve_code_modulo_2(k, m), m);
    line("more points of the curve through the data, uint8_t", wrapped);
    const auto careless = fatal_losses(FAST, careless_code(k, m), m);
    line("the data are the coefficients of the curve, GF(256)", careless);

    print("\n  The third line is the reason for finite fields: modulo 256, different data can give the same {}", k);
    print("  shards. The fourth line mixes two kinds of numbers: the data are coefficients and not heights, so");
    print("  \"{} points fix the curve\" does not apply to them.", k);
    if (wrapped.empty() || careless.empty()) print("  A 0 in one of these two lines is luck. Try --k 10 --m 4.");

    print("\nThe same protection with copies, and the price of a repair:\n");
    print("  {:<16s} {:>20s} {:>26s} {:>32s}", "", "losses it survives", "bytes on disk per byte",
          "bytes read per lost byte");
    print("  {:<16s} {:>20d} {:>26.2f} {:>32d}", f("{} copies", m + 1), m, static_cast<double>(m + 1), 1);
    print("  {:<16s} {:>20d} {:>26.2f} {:>32d}", f("{} + {} shards", k, m), m, static_cast<double>(k + m) / k, k);

    print("\nAzure's code: 12 data shards in two groups of 6, one XOR per group, two shards over all 12.\n");
    const Matrix azure = local_groups_code();
    for (int losses = 1; losses <= 4; ++losses) {
        const std::size_t all = choices(16, losses).size(), bad = fatal_losses(FAST, azure, losses).size();
        print("  {} lost: {:>5,} of {:>5,} ways can be repaired ({:.1%})", losses, all - bad, all,
              static_cast<double>(all - bad) / static_cast<double>(all));
    }
    print("\n  A single lost shard of a group is the XOR of the 6 others: read 6 shards, not 12. The price: not");
    print("  every loss of 4 shards can be repaired, although there are 4 extra shards.");
}
