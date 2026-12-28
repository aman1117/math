/// What a low rank saves, and what it cannot do.
///
/// 1. LoRA describes a change of d × d numbers with two thin tables: A (d × r) and B (r × d). How many
///    numbers are that, and how much faster is (xA)B than x(AB)?
/// 2. Which tables can a product with r in the middle copy at all? Some tables look complicated and
///    need only two directions. Others need all of them.
///
///     ./run matrices/low_rank
///     ./run matrices/low_rank --d 2048 --r 16
#include <cmath>
#include <set>

#include "common/args.hpp"
#include "common/check.hpp"
#include "common/linalg.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"

using namespace lab;

namespace {

/// Milliseconds of the fastest of several runs; the fastest run has the least noise.
template <class F>
double milliseconds(F work) {
    double best = 1e9;
    for (int run = 0; run < 5; ++run) {
        const double start = now();
        work();
        best = std::min(best, 1000 * (now() - start));
    }
    return best;
}

/// The error of the best copy with rank r: its length (all cells as one long vector) in % of the length
/// of the table. The best copy keeps the r largest singular values, and the error is made of the
/// others; ../eigen_svd explains why.
double error_of_copy(const ArrD& singular, i64 r) {
    double left = 0, all = 0;
    for (i64 k = 0; k < singular.size(); ++k) {
        all += singular[k] * singular[k];
        if (k >= r) left += singular[k] * singular[k];
    }
    return 100 * std::sqrt(left / all);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Storage, work and limits of a low-rank table.");
    const i64 d = args.integer("--d", 1024, "inputs and outputs of the layer");
    const i64 r = args.integer("--r", 8, "the rank: how many numbers fit through the middle");
    args.done();
    if (d < 2 || d > 8192 || r < 1 || r > d) {
        eprint("--d must be between 2 and 8192, and --r between 1 and d");
        return 2;
    }
    Generator rng(0);
    const i64 examples = 64;

    print("1. A layer with {} inputs and {} outputs has {:,} numbers. Two thin tables instead:\n", d, d, d * d);
    print("  {:>6s} | {:>12s} {:>8s} | {:>9s} {:>10s} {:>10s} {:>9s} | {:>10s}", "", "numbers", "share", "less work",
          "time of", "time of", "really", "biggest");
    print("  {:>6s} | {:>12s} {:>8s} | {:>9s} {:>10s} {:>10s} {:>9s} | {:>10s}", "r", "in A and B", "of d²",
          "(counted)", "(xA)B", "x(AB)", "faster", "difference");
    const ArrD x = randn(rng, {examples, d});
    for (const i64 rank : std::set<i64>{1, r, std::max<i64>(1, d / 8), d / 2, d}) {
        const ArrD A = randn(rng, {d, rank}), B = randn(rng, {rank, d}), change = matmul(A, B);
        ArrD thin, full;
        const double t_thin = milliseconds([&] { thin = matmul(matmul(x, A), B); }),
                     t_full = milliseconds([&] { full = matmul(x, change); });
        const double share = 2.0 * static_cast<double>(rank) / static_cast<double>(d);
        print("  {:>6d} | {:>12,} {:>8.2%} | {:>8.1f}x {:>7.3f} ms {:>7.3f} ms {:>8.1f}x | {:>10.1e}", rank,
              2 * d * rank, share, 1 / share, t_thin, t_full, t_full / t_thin,
              max_abs_diff(thin, full) / max(abs(full)));
    }
    print("\n   Both ways give the same numbers, up to rounding: the brackets don't matter. The work does.");
    print("   For a small r the clock shows less than the count, because reading x and writing the result");
    print("   take time too. From r = d/2 on, the thin tables are not even smaller than the full one.\n");

    const i64 n = 64;
    ArrD times({n, n}), wave({n, n}), ratings = matmul(uniform(rng, 0, 1, {n, 3}), uniform(rng, 0, 1, {3, n}));
    for (i64 i = 0; i < n; ++i)
        for (i64 j = 0; j < n; ++j) {
            times(i, j) = static_cast<double>((i + 1) * (j + 1));
            wave(i, j) = std::cos(0.3 * static_cast<double>(i - j));
            ratings(i, j) += 0.05 * rng.standard_normal();
        }
    std::set<i64> ranks = {1, 2, 3, 8, 32};
    if (r <= n) ranks.insert(r);
    print("2. How large is the error of the best copy with rank r? Five tables with {} × {} numbers:\n", n, n);
    std::string head = f("  {:<46s} {:>5s} |", "", "rank");
    for (const i64 k : ranks) head += f(" {:>7s}", f("r = {}", k));
    print("{}", head);
    for (const auto& [name, t] : {std::pair<std::string, ArrD>{"multiplication table, i · j", times},
                                  {"waves, cos(0.3 · (i − j))", wave},
                                  {"ratings: 3 hidden tastes, and a little noise", ratings},
                                  {"random numbers", randn(rng, {n, n})},
                                  {"identity: every input goes to its own output", eye(n)}}) {
        const ArrD singular = svd(t).S;
        std::string line = f("  {:<46s} {:>5d} |", name, matrix_rank(t));
        for (const i64 k : ranks) line += f(" {:>6.1f}%", error_of_copy(singular, k));
        print("{}", line);
    }
    print("\n   The waves look complicated, but two directions are enough, because");
    print("   cos(a − b) = cos a · cos b + sin a · sin b is a sum of two outer products.");
    print("   The ratings have full rank because of the noise, but three directions carry almost everything.");
    print("   Random numbers and the identity have no preferred direction: a low rank loses most of them.");
    print("   LoRA is a bet that the change a model needs looks like the first three tables.");
}
