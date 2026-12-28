/// Who is my nearest neighbour, without looking at everybody? Two answers, on the same kind of points.
///
///   part 1  k-means cells: open only a few of them. Fast, but it can miss the true nearest neighbour.
///           (This is the IVF index of ../ml/rag and ../system-design/search_geo.)
///   part 2  a k-d tree with an exact stopping rule. It never misses. But how much must it read when the
///           points have more and more numbers?
///
///     ./run geometry/nearest
///     ./run geometry/nearest --groups 0          points without groups: both answers get worse
///     ./run geometry/nearest --dims 2            on a flat map one or two cells are enough
///     ./run geometry/nearest --cells 40          fewer, larger cells
#include <algorithm>
#include <cmath>
#include <iostream>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "geometry/geo.hpp"

using namespace lab;
using namespace geometry;

namespace {

/// Where the points come from: each one is the centre of a random group plus noise, or pure noise.
class Cloud {
  public:
    Cloud(i64 seed, i64 dims, i64 groups, double noise)
        : rng_(static_cast<u64>(seed)), dims_(static_cast<std::size_t>(dims)), noise_(noise) {
        for (i64 g = 0; g < groups; ++g) centres_.push_back(rng_.standard_normal(dims_));
    }
    List draw() {
        if (centres_.empty()) return rng_.standard_normal(dims_);
        List p = centres_[static_cast<std::size_t>(rng_.integers(std::ssize(centres_)))];
        for (double& x : p) x += noise_ * rng_.standard_normal();
        return p;
    }
    Points draw(i64 count) {
        Points out;
        for (i64 i = 0; i < count; ++i) out.push_back(draw());
        return out;
    }

  private:
    Generator rng_;
    std::size_t dims_;
    double noise_;
    Points centres_;
};

void cells_from_k_means(Cloud cloud, i64 count, i64 cells, i64 queries) {
    const Points points = cloud.draw(count);
    const Groups g = k_means(points, Points(points.begin(), points.begin() + cells), 25);
    std::vector<std::size_t> size(static_cast<std::size_t>(cells), 0);
    for (const std::size_t owner : g.owner) ++size[owner];

    // For every query: in which place of the list "closest cell first" does the true nearest neighbour live?
    std::vector<double> found(size.size(), 0), compared(size.size(), 0);
    for (i64 q = 0; q < queries; ++q) {
        const List query = cloud.draw();
        std::vector<std::pair<double, std::size_t>> order;
        for (std::size_t c = 0; c < g.centres.size(); ++c) order.push_back({squared_distance(query, g.centres[c]), c});
        std::sort(order.begin(), order.end());
        const std::size_t home = g.owner[closest(points, query)];
        double read = static_cast<double>(cells);  // the centres themselves
        bool seen = false;
        for (std::size_t k = 0; k < order.size(); ++k) {
            read += static_cast<double>(size[order[k].second]);
            seen |= order[k].second == home;
            compared[k] += read / static_cast<double>(queries);
            found[k] += seen / static_cast<double>(queries);
        }
    }

    print("  {:>12s} {:>14s} {:>14s} {:>20s}", "cells opened", "comparisons", "of all points", "true nearest found");
    std::vector<i64> rows;
    for (i64 k = 1; k < cells; k *= 2) rows.push_back(k);
    rows.push_back(cells);
    for (const i64 k : rows) {
        const std::size_t at = static_cast<std::size_t>(k - 1);
        print("  {:>12d} {:>14,.0f} {:>14.1%} {:>10.1%}  {}", k, compared[at],
              compared[at] / static_cast<double>(count), found[at], bar(found[at], 1, 30));
    }
    print("\n  One cell is fast but misses neighbours across its borders. All cells find everything, and cost");
    print("  more than no index at all, because of the centres. The useful settings lie in between.");
}

/// 1 -> "1 cell", 100 -> "100 cells".
std::string counted(i64 n, const std::string& thing) { return f("{:,} {}{}", n, thing, n == 1 ? "" : "s"); }

/// The share of all points that an exact search in a k-d tree has to measure.
double share_measured(Cloud cloud, i64 count, i64 queries) {
    const Points points = cloud.draw(count);
    const Tree tree = k_d_tree(points, 8);
    double measured = 0;
    for (i64 q = 0; q < queries; ++q) measured += static_cast<double>(nearest_in(tree, points, cloud.draw()).compared);
    return measured / static_cast<double>(queries) / static_cast<double>(count);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Nearest neighbours: a few k-means cells, or an exact k-d tree.");
    const i64 count = args.integer("--points", 10000, "how many points are stored");
    const i64 dims = args.integer("--dims", 16, "part 1: numbers per point");
    const i64 groups = args.integer("--groups", 200, "the points form this many groups (0 = no groups)");
    const double noise = args.real("--noise", 0.7, "how wide a group is, where 1 is the spread of the group centres");
    const i64 cells = args.integer("--cells", 100, "part 1: k-means cells");
    const i64 queries = args.integer("--queries", 400, "how many queries are tried");
    const i64 seed = args.integer("--seed", 1, "another seed gives other points");
    args.done();
    if (count < 1 || dims < 1 || groups < 0 || cells < 1 || cells > count || queries < 1 || noise < 0) {
        eprint(
            "--points, --dims, --cells and --queries must be at least 1, --groups and --noise at least 0, and --cells "
            "at most --points.");
        return 2;
    }
    if (count > 1000000 || dims > 10000 || groups > 100000 || queries > 1000000 ||
        static_cast<double>(count) * static_cast<double>(dims) * static_cast<double>(25 * cells + queries) > 2e10) {
        eprint(
            "That needs too much time or memory. Use at most 1,000,000 points, 10,000 numbers per point and 100,000 "
            "groups, and make --points, --dims, --cells or --queries smaller.");
        return 2;
    }
    const std::string kind = groups ? "in " + counted(groups, "group") : "without groups";

    print("PART 1: {} with {} each, {}. {} from k-means.\n", counted(count, "point"), counted(dims, "number"), kind,
          counted(cells, "cell"));
    cells_from_k_means(Cloud(seed, dims, groups, noise), count, cells, queries);

    print("\nPART 2: the same number of points, {}, in a k-d tree with at most 8 points per box.", kind);
    print("  It opens the closest box first and stops when even the closest unopened box is farther away");
    print("  than the best point so far. So it always finds the true nearest neighbour.");
    if (stdin_is_terminal()) {
        std::cout
            << "  Guess first: how many percent of the points must it measure with 2 numbers per point, and with 32? "
            << std::flush;
        std::string line;
        std::getline(std::cin, line);
    }
    print("\n  {:>18s} {:>20s}", "numbers per point", "points it measures");
    double share = 0;
    for (const i64 d : {2, 4, 8, 16, 32}) {
        share = share_measured(Cloud(seed, d, groups, noise), count, std::min<i64>(queries, 100));
        print("  {:>18d} {:>20.1%}  {}", d, share, bar(share, 1, 30));
    }
    if (share > 0.5) {
        print("\n  With many numbers per point, almost no box is farther away than the best point. Then there is");
        print("  nothing to skip, and an index that wants to be fast has to accept a few misses.");
    } else {
        print("\n  Here the nearest point is so close that most boxes are farther away, also with 32 numbers per");
        print("  point. The tree can skip them. With wider groups (a larger --noise) or fewer points it can't.");
    }
    print("  {}", groups ? "Now try points without groups: ./run geometry/nearest --groups 0"
                         : "Real embeddings form groups. Compare with --groups 200.");
}
