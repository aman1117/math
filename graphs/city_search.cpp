/// How much work does a good guess save? One made-up city, one start, one goal, and the same search with
/// guesses of different quality.
///
/// 1. Dijkstra: no guess at all. It looks at almost the whole city.
/// 2. A*: "every road takes at least 1 minute, so I still need at least |dx| + |dy| minutes".
/// 3. The same guess times 0, 0.5, 1, 1.5, 2 and 3: where does the search become faster, and where wrong?
///
///     ./run graphs/city_search
///     ./run graphs/city_search --guess 2          a guess that promises too much
///     ./run graphs/city_search --slowest 5        very different roads: the honest guess gets weak
#include "common/args.hpp"
#include "common/term.hpp"
#include "graphs/graph.hpp"

using namespace lab;
using namespace graphs;

namespace {

/// The dry crossing that is nearest to (x, y) in this direction. The river is two crossings wide and never
/// touches the left or the right edge, so there always is one.
int dry(const City& c, int x, int y, int step) {
    while (c.water[c.at(x, y)]) x += step;
    return c.at(x, y);
}

void draw(const City& c, const Route& r, int from, int to) {
    const auto n = static_cast<std::size_t>(c.roads.size());
    std::vector<bool> seen(n, false), way(n, false);
    for (const int v : r.taken) seen[v] = true;
    for (const int v : r.path) way[v] = true;
    for (int y = 0; y < c.height; ++y) {
        std::string line;
        for (int x = 0; x < c.width; ++x) {
            const int v = c.at(x, y);
            line += v == from    ? bold("S")
                    : v == to    ? bold("T")
                    : c.water[v] ? blue("≈")
                    : way[v]     ? green("●")
                    : seen[v]    ? yellow("·")
                                 : " ";
        }
        print("   │{}│", line);
    }
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Dijkstra and A* on a made-up city.");
    const double factor =
        args.real("--guess", 1, "the guess is this number times (|dx| + |dy|) minutes; 0 is Dijkstra");
    const double slowest = args.real("--slowest", 1.5, "every road takes between 1 and this many minutes");
    const int bridges = static_cast<int>(args.integer("--bridges", 2, "how many bridges cross the river"));
    const int width = static_cast<int>(args.integer("--width", 70, "crossings from left to right (20 to 200)"));
    const int height = static_cast<int>(args.integer("--height", 21, "crossings from top to bottom (5 to 100)"));
    const i64 seed = args.integer("--seed", 3, "another seed gives another city");
    args.done();
    if (factor < 0 || slowest < 1 || bridges < 1 || width < 20 || width > 200 || height < 5 || height > 100) {
        eprint("need --guess ≥ 0, --slowest ≥ 1, --bridges ≥ 1, a width of 20 to 200 and a height of 5 to 100");
        return 2;
    }
    const City c = made_up_city(width, height, bridges, slowest, seed);
    const int from = dry(c, width / 3, height / 2, -1), to = dry(c, width - 4, height / 2 + 2, 1);

    const Route plain = fastest(c.roads, from, to);
    print("1. No guess (Dijkstra): always take the crossing that is nearest to S.\n");
    draw(c, plain, from, to);
    print("\n   {} looked at, {} river, {} fastest route: {} crossings, {:.1f} minutes.", yellow("·"), blue("≈"),
          green("●"), plain.taken.size(), plain.cost);

    const Route a = fastest(c.roads, from, to, c.guess(to, factor));
    print("\n2. With a guess: take the crossing with the smallest \"minutes so far + {:g} × (|dx| + |dy|)\".\n",
          factor);
    draw(c, a, from, to);
    print("\n   {} crossings, {:.1f} minutes. {}", a.taken.size(), a.cost,
          a.cost > plain.cost + 1e-9
              ? red(f("This route is {:.1%} too slow: the guess promised too much.", a.cost / plain.cost - 1))
              : green("The same time as Dijkstra."));

    print("\n3. The same city, other factors:\n");
    print("   {:>8s} {:>12s} {:>10s}", "factor", "crossings", "minutes");
    for (const double k : {0.0, 0.5, 1.0, 1.5, 2.0, 3.0}) {
        const Route r = fastest(c.roads, from, to, c.guess(to, k));
        print("   {:>8.1f} {:>12,} {:>10.2f}   {}", k, r.taken.size(), r.cost,
              r.cost > plain.cost + 1e-9 ? red("too slow") : green("right"));
    }
    print("\n   Up to 1 the guess is never too large, so the answer is certainly right, and every bit of");
    print("   honest knowledge saves work. Above 1 the search is often even faster, but nobody guarantees");
    print("   the answer. It can still be right by luck. And some crossings are taken again when a better");
    print("   way to them turns up (they count twice), so it can even cost more work.");
}
