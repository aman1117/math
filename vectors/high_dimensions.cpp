/// Predict first, then measure: angles and distances of random vectors in many dimensions.
///
///   part 1  the angle between two random arrows
///   part 2  the nearest and the farthest of many random points
///   part 3  the same with points that form groups, as real embeddings do
///   part 4  random projection: replace 10,000 numbers by a few hundred and keep the distances
///
///     ./run vectors/high_dimensions                        (it asks for your guesses first)
///     ./run vectors/high_dimensions --dims 2 3 768 --points 5000
///     ./run vectors/high_dimensions --noise 3              the groups of part 3 dissolve
#include <algorithm>
#include <cmath>
#include <iostream>

#include "common/args.hpp"
#include "common/term.hpp"
#include "vectors/random_vectors.hpp"

using namespace lab;

namespace {

/// What the reader types before seeing the answer (empty when nobody is at the keyboard).
std::string guess(const std::string& prompt) {
    if (!stdin_is_terminal()) return "";
    std::cout << prompt << std::flush;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

/// How often each angle occurs, from 0 to 180 degrees, one character per 5 degrees.
std::string angle_chart(const std::vector<double>& angles) {
    const std::vector<double> counts = histogram(angles, 36, 0, 180).counts;
    return sparkline(counts, 0, *std::max_element(counts.begin(), counts.end()));
}

/// Prints one row per dimension and returns "farthest : nearest" for the largest dimension.
double distance_table(const std::vector<i64>& dims, u64 seed, i64 count, i64 groups, double noise) {
    double ratio = 0;
    print("  {:>10s} {:>10s} {:>10s} {:>10s} {:>24s}", "dimensions", "nearest", "average", "farthest",
          "farthest : nearest");
    for (const i64 n : dims) {
        const std::vector<double> d = vectors::typical_distances(seed, n, count, groups, noise);
        const auto [lo, hi] = std::minmax_element(d.begin(), d.end());
        print("  {:>10,d} {:>10.2f} {:>10s} {:>10.2f} {:>18.1f} times", n, *lo / average(d), "1", *hi / average(d),
              *hi / *lo);
        if (n == *std::max_element(dims.begin(), dims.end())) ratio = *hi / *lo;
    }
    return ratio;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Angles and distances of random vectors: predict them, then measure them.");
    const std::vector<i64> dims = args.integers("--dims", {2, 10, 100, 1000}, "the dimensions to compare");
    const i64 pairs = args.integer("--pairs", 50000, "pairs of random arrows per dimension");
    const i64 count = args.integer("--points", 1000, "random points for the distances");
    const i64 groups = args.integer("--groups", 20, "part 3: number of groups");
    const double noise =
        args.real("--noise", 0.3, "part 3: noise around a group centre, where 1 is the spread of the centres");
    const u64 seed = static_cast<u64>(args.integer("--seed", 1, "another seed gives other vectors"));
    args.done();
    const auto within = [](i64 x, i64 most) { return x >= 1 && x <= most; };
    if (dims.empty() || !std::all_of(dims.begin(), dims.end(), [&](i64 n) { return within(n, 10000); }) ||
        !within(pairs, 1000000) || !within(count, 100000) || !within(groups, 100000) || !(noise > 0)) {
        eprint(
            "--dims must be between 1 and 10,000, --pairs between 1 and 1,000,000, --points and --groups between 1 and "
            "100,000, --noise larger than 0");
        return 2;
    }
    if ((count + groups) * *std::max_element(dims.begin(), dims.end()) > 50000000) {
        eprint("that needs too much memory: use fewer --points or --groups, or smaller --dims");
        return 2;
    }

    print("PART 1: two arrows point in random directions. What is the angle between them?\n");
    print("  In 2 dimensions every angle from 0° to 180° is equally likely.");
    print("  And in 1,000 dimensions? 90% of all angles lie between ... and ...");
    const std::string angle_guess = guess("  Your guess (for example: 20 to 160): ");
    print("\n  {:>10s} {:>20s} {:>15s} {:>8s}   {}", "dimensions", "90% of all angles", "size of cos θ", "1/√n",
          "0°               90°              180°");
    for (const i64 n : dims) {
        const std::vector<double> c = vectors::random_cosines(seed, n, pairs);
        std::vector<double> angle;
        double square = 0;
        for (const double x : c) {
            angle.push_back(vectors::degrees(x));
            square += x * x / static_cast<double>(pairs);
        }
        const double most = vectors::angle_range(c);
        print("  {:>10,d} {:>20s} {:>15.4f} {:>8.4f}   {}", n, f("{:.1f}° to {:.1f}°", 90 - most, 90 + most),
              std::sqrt(square), 1 / std::sqrt(static_cast<double>(n)), cyan(angle_chart(angle)));
    }
    if (!angle_guess.empty()) print("\n  Your guess for 1,000 dimensions was: {}", bold(angle_guess));
    print("\n  In many dimensions almost every random arrow stands almost at a right angle to yours.");
    print("  The typical size of cos θ is 1/√n. The README proves it in four steps.");
    pause("\n  [Enter] next part ");

    print("\nPART 2: {:,} random points and a random query. How many times as far as the nearest is the farthest?\n",
          count);
    print("  In 2 dimensions the nearest point is almost at your feet, and the farthest is dozens of times as far.");
    const std::string ratio_guess = guess("  Your guess for 1,000 dimensions (how many times as far?): ");
    print();
    const double plain = distance_table(dims, seed, count, 0, 0);
    if (!ratio_guess.empty()) print("\n  Your guess for 1,000 dimensions was: {}", bold(ratio_guess));
    print("\n  In many dimensions all random points are almost equally far away: \"the nearest\" says very little.");
    pause("\n  [Enter] next part ");

    print("\nPART 3: now the points form {} groups: a random centre plus noise of size {:g}.\n", groups, noise);
    if (distance_table(dims, seed, count, groups, noise) > 2 * plain) {
        print("\n  The members of the query's own group are much nearer than all others, in many dimensions too.");
        print("  Real embeddings are like this, and that is why a fast index can work.");
        print("  Try --noise 3: then the groups are lost in the noise.");
    } else {
        print("\n  Here the groups make little difference: compare with part 2. They only help if the noise is");
        print("  small, if every group has several points, and if there are more than a few dimensions.");
    }
    pause("\n  [Enter] next part ");

    print("\nPART 4: random projection. 50 points have 10,000 numbers each. Replace each point by its dot");
    print("  products with k random arrows, divided by √k. Do the distances between the points survive?\n");
    Generator rng(seed);
    const ArrD X = randn(rng, {50, 10000});
    print("  {:>6s} {:>14s} {:>29s} {:>10s}", "k", "numbers kept", "typical error of a distance", "1/√(2k)");
    for (const i64 k : {10, 100, 1000})
        print("  {:>6,d} {:>14.1%} {:>29.1%} {:>10.1%}", k, static_cast<double>(k) / 10000,
              vectors::distance_error(X, vectors::random_projection(rng, X, k)),
              1 / std::sqrt(2.0 * static_cast<double>(k)));
    print("\n  1,000 random dot products replace 10,000 numbers, and a distance is still right to about 2%.");
    print("  The error depends on k only, not on how many numbers there were before.");
}
