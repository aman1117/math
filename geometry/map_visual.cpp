/// From one angle to your nearest neighbour, in seven steps in your terminal. They follow the lessons of
/// geometry/README.md.
///
///   step 1  a step in some direction: how far east, how far north? (cosine and sine)
///   step 2  turn two arrows: the score depends only on how far apart they stand (RoPE)
///   step 3  two cities: from degrees to kilometres, first flat, then around the globe
///   step 4  halve the map again and again: five answers make one character of a geohash
///   step 5  two curves through a map: which pieces of the sorted list does a square need?
///   step 6  a delivery zone: am I inside? Walk to the right and count the borders
///   step 7  who is my nearest neighbour? The cells around some meeting points
///
///     ./run geometry/map_visual                                  (press Enter for the next step)
///     ./run geometry/map_visual --from Mumbai --to "New York"
///     ./run geometry/map_visual --angle 120 --turn 25
///     ./run geometry/map_visual --x 4 --y 3
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "geometry/geo.hpp"

using namespace lab;
using namespace geometry;

namespace {

using Paint = std::string (*)(std::string_view);

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 84));
}

/// "−0.50", with a real minus sign and always as wide.
std::string number(double x, int decimals = 2) {
    return (round_to(x, decimals) < 0 ? "−" : " ") + f("{:." + std::to_string(decimals) + "f}", std::abs(x));
}

/// A drawing made of characters. A character is about twice as high as wide, so x gets twice the room.
class Picture {
  public:
    Picture(int columns, int rows)
        : cells_(static_cast<std::size_t>(rows), std::vector<std::string>(static_cast<std::size_t>(columns), " ")) {}
    void put(long column, long row, const std::string& mark) {
        if (contains(column, row)) cells_[static_cast<std::size_t>(row)][static_cast<std::size_t>(column)] = mark;
    }
    void write(long column, long row, const std::string& text, Paint paint) {
        for (const std::string& c : utf8_chars(text)) put(column++, row, paint(c));
    }
    bool contains(long column, long row) const {
        return row >= 0 && row < std::ssize(cells_) && column >= 0 && column < std::ssize(cells_[0]);
    }
    void show() const {
        for (const auto& row : cells_) print("  {}", rstrip(join(row, ""), " "));
    }

  private:
    std::vector<std::vector<std::string>> cells_;
};

void step_circle(double angle) {
    const double a = radians(angle), radius = 9;
    print("STEP 1: walk 40 m in the direction {:g}° (0° is east, 90° is north). How far east, how far north?\n", angle);
    Picture p(84, 19);
    const auto column = [&](double x) { return std::lround(22 + 2 * radius * x); };
    const auto row = [&](double y) { return std::lround(9 - radius * y); };
    for (int k = 0; k < 72; ++k) p.put(column(std::cos(k * PI / 36)), row(std::sin(k * PI / 36)), dim("·"));
    const Vec2 tip = at_angle(a);
    for (long c = std::min(column(0), column(tip.x)); c <= std::max(column(0), column(tip.x)); ++c)
        p.put(c, row(0), cyan("─"));
    for (long r = std::min(row(0), row(tip.y)); r <= std::max(row(0), row(tip.y)); ++r)
        p.put(column(tip.x), r, yellow("│"));
    p.put(column(0), row(0), "+");
    p.put(column(tip.x), row(tip.y), red("●"));
    p.write(46, 4, f("cosine of {:g}° = {}", angle, number(tip.x, 3)), cyan);
    p.write(46, 5, f("sine of {:g}°   = {}", angle, number(tip.y, 3)), yellow);
    p.write(46, 8, f("east:  40 ·{} ={} m", number(tip.x, 3), number(40 * tip.x, 1)), cyan);
    p.write(46, 9, f("north: 40 ·{} ={} m", number(tip.y, 3), number(40 * tip.y, 1)), yellow);
    p.write(46, 12, f("{:g}° are {:.4g} radians.", angle, a), dim);
    p.write(46, 13, "On a circle with radius 1, this is", dim);
    p.write(46, 14, "the length of the way.", dim);
    p.show();
    print("\n  The point on the circle with radius 1 IS the pair (cosine, sine). Other radius? Multiply.");
    print("  The two always satisfy cosine² + sine² = {:.3f}² + {:.3f}² = 1: that is Pythagoras.", std::abs(tip.x),
          std::abs(tip.y));
}

void step_turn(double turn) {
    const Vec2 q{2, 1}, k{1, 4};
    print("STEP 2: a query q = (2, 1) and a key k = (1, 4). Both turn by {:g}° for every position.\n", turn);
    print("  {:>9s} {:>9s} {:>10s} {:>20s} {:>20s} {:>8s}", "query at", "key at", "apart", "query, turned",
          "key, turned", "score");
    for (const auto& [m, n] :
         std::vector<std::pair<int, int>>{{0, 2}, {1, 3}, {7, 9}, {103, 105}, {0, 3}, {103, 106}}) {
        const Vec2 a = turned(q, radians(turn * m)), b = turned(k, radians(turn * n));
        const std::string line = f("  {:>9d} {:>9d} {:>10d} {:>20s} {:>20s} ", m, n, n - m,
                                   f("({},{})", number(a.x), number(a.y)), f("({},{})", number(b.x), number(b.y)));
        print("{}{}", line, n - m == 2 ? green(rjust(number(dot(a, b)), 8)) : yellow(rjust(number(dot(a, b)), 8)));
    }
    if (std::abs(std::remainder(turn, 360)) < 1e-9) {
        print("\n  With {:g}° per position every arrow ends where it started, and all scores are equal. So this pair",
              turn);
        print("  can't see any distance. A model needs pairs that turn by other angles, too.");
        return;
    }
    print("\n  Other positions, other arrows (unless they are full turns apart). But both arrows turn, so the");
    print("  angle BETWEEN them only changes by (key position − query position) · {:g}°. The lengths stay the", turn);
    print("  same, too. So the score knows how far apart the two tokens are, and nothing else about their");
    print("  positions.");
}

void step_cities(const City& a, const City& b) {
    const double east = shorter_way(b.lng - a.lng), middle = (a.lat + b.lat) / 2, flat = flat_km(a, b),
                 way = great_circle_km(a, b);
    print("STEP 3: how far is it from {} to {}?\n", a.name, b.name);
    for (const City& c : {a, b})
        print("  {:14s} latitude {:>8.4f}° {}   longitude {:>8.4f}° {}", c.name, std::abs(c.lat),
              c.lat >= 0 ? "north" : "south", std::abs(c.lng), c.lng >= 0 ? "east" : "west");
    print("\n  One degree of latitude is {:.1f} km, everywhere. One degree of longitude is that times the",
          KM_PER_DEGREE);
    print("  cosine of the latitude: {:.1f} km at {:.1f}°, half way between the two.\n",
          KM_PER_DEGREE * std::cos(radians(middle)), middle);
    print("  to the {}  {:>9.4f}° · {:>6.2f} km = {:>8,.0f} km", b.lat >= a.lat ? "north" : "south",
          std::abs(b.lat - a.lat), KM_PER_DEGREE, std::abs(b.lat - a.lat) * KM_PER_DEGREE);
    print("  to the {}  {:>9.4f}° · {:>6.2f} km = {:>8,.0f} km", east >= 0 ? "east " : "west ", std::abs(east),
          KM_PER_DEGREE * std::cos(radians(middle)), std::abs(east) * KM_PER_DEGREE * std::cos(radians(middle)));
    print("  Pythagoras, as if the Earth were flat      {}", yellow(f("{:>8,.0f} km", flat)));
    print("  haversine formula, around the globe        {}", green(f("{:>8,.0f} km", way)));
    if (way > 0)
        print("\n  The flat formula is {} here.",
              std::abs(flat / way - 1) < 0.005 ? "good enough"
                                               : f("{:.1f}% too {}: a straight line on the map is not straight",
                                                   100 * std::abs(flat / way - 1), flat > way ? "long" : "short"));
    print("  Light in a glass fibre covers about 200 km per millisecond. So a request and its answer");
    print("  need at least {:.0f} ms, whatever you do with your servers.", 2 * way / 200);
}

void step_geohash(const City& c) {
    const int characters = 3;
    print("STEP 4: one key for two coordinates. Halve the map, again and again. Where is {}?\n", c.name);
    std::string word, digits;
    const std::string hash = geohash(c.lat, c.lng, 6);
    int i = 0;
    for (const Halving& h : halve_the_map(c.lat, c.lng, 5 * characters)) {
        const double middle = (h.lo + h.hi) / 2;
        digits += h.bit ? '1' : '0';
        std::string note;
        if (++i % 5 == 0) {
            int value = 0;
            for (const char d : digits) value = 2 * value + (d - '0');
            word += hash[static_cast<std::size_t>(i / 5 - 1)];
            note = f("   {} = {:2d}, character \"{}\"", digits, value, word.back());
            digits.clear();
        }
        print("  {} {:>10s} {:>9.4f}°? {}{}", h.is_lng ? "longitude:" : "latitude: ", h.is_lng ? "east of" : "north of",
              middle, h.bit ? green("yes  1") : yellow("no   0"), bold(note));
    }
    const double cell = EQUATOR_KM / std::pow(2, 15);
    print("\n  Three characters of the geohash: {}. Go on, and six characters are {}, a cell that is", bold(word),
          bold(hash));
    print("  {:.0f} m wide here and {:.0f} m high. A shorter prefix is a larger cell around the same place.",
          1000 * cell * std::cos(radians(c.lat)), 1000 * cell / 2);
}

void step_curves() {
    const Cell corner{2, 1};
    const int side = 3, bits = 3;
    print("STEP 5: 64 cells of a map, numbered along two curves. You need the marked 3 × 3 square.\n");
    print("     {:38s}{}", "Z-order (bits of y and x in turn)", "Hilbert (always steps to a neighbour)");
    for (int y = 7; y >= 0; --y) {
        std::string line = "  ";
        for (const Curve key : {z_key, hilbert_key}) {
            for (int x = 0; x < 8; ++x) {
                const bool in = x >= corner.x && x < corner.x + side && y >= corner.y && y < corner.y + side;
                line += in ? red(f("{:>3d}", key({x, y}, bits))) + red("*") : dim(f("{:>3d} ", key({x, y}, bits)));
            }
            line += "      ";
        }
        print("{}", rstrip(line, " "));
    }
    for (const auto& [name, key] :
         std::vector<std::pair<std::string, Curve>>{{"Z-order", z_key}, {"Hilbert", hilbert_key}}) {
        std::vector<std::string> parts;
        for (const auto& [lo, hi] : key_ranges(key, corner, side, side, bits))
            parts.push_back(lo == hi ? f("{}", lo) : f("{}-{}", lo, hi));
        print("\n  {:8s} {} pieces of the sorted list: {}", name, parts.size(), bold(join(parts, ", ")));
    }
    print("\n  Every piece is one jump on the disk. The Z-order curve jumps, so it comes back into the");
    print("  square more often. On average a q × q square needs q pieces on Hilbert, almost 2q on Z-order.");
    print("  Try your own squares: ./run geometry/curves --x 3 --y 3 --side 2");
}

void step_zone(Vec2 you) {
    const Polygon zone = {{0, 0}, {8, 0}, {8, 5}, {6, 5}, {6, 2}, {2, 2}, {2, 5}, {0, 5}};
    print("STEP 6: a restaurant delivers along two streets and the road between them. You (●) are at ({:g}, {:g})",
          you.x, you.y);
    print("km. Does it deliver to you? Walk to the right and count how often you cross the border.\n");
    Picture p(72, 18);
    const auto column = [](double x) { return std::lround(10 + 6 * x); };
    const auto row = [](double y) { return std::lround(16 - 3 * y); };
    for (long c = std::max(0L, column(you.x) + 1); c < 72; ++c) p.put(c, row(you.y), dim("·"));
    std::vector<std::pair<double, std::string>> passed;  // the edges at your height, from left to right
    bool on_border = false;
    for (std::size_t i = 0; i < zone.size(); ++i) {
        const Vec2 a = zone[i], b = zone[(i + 1) % zone.size()];
        const bool upright = a.x == b.x;
        on_border |= std::min(a.x, b.x) <= you.x && you.x <= std::max(a.x, b.x) && std::min(a.y, b.y) <= you.y &&
                     you.y <= std::max(a.y, b.y);
        for (long c = std::min(column(a.x), column(b.x)); c <= std::max(column(a.x), column(b.x)); ++c)
            for (long r = std::min(row(a.y), row(b.y)); r <= std::max(row(a.y), row(b.y)); ++r)
                p.put(c, r, cyan(upright ? "│" : "─"));
        if ((a.y > you.y) == (b.y > you.y)) continue;
        const double x = a.x + (you.y - a.y) / (b.y - a.y) * (b.x - a.x);
        passed.emplace_back(
            x, f("  the edge from ({:g}, {:g}) to ({:g}, {:g}) passes your height at x = {:g}: {}", a.x, a.y, b.x, b.y,
                 x, you.x < x ? green("on your right, it counts") : yellow("not on your right")));
    }
    for (const Vec2 c : zone) p.put(column(c.x), row(c.y), cyan("+"));
    for (const auto& [x, line] : passed)
        if (you.x < x) p.put(column(x), row(you.y), red("✕"));
    p.put(column(you.x), row(you.y), red("●"));
    p.show();
    print("{}", p.contains(column(you.x), row(you.y)) ? "" : "  (You stand outside this picture.)\n");
    std::sort(passed.begin(), passed.end());
    for (const auto& [x, line] : passed) print("{}", line);
    const int n = crossings(zone, you);
    print("  {}\n", passed.empty() ? "No edge passes your height." : "The other edges don't pass your height.");
    print("  You cross {} border{}. That is {}, so you are {}.", n, n == 1 ? "" : "s", n % 2 ? "odd" : "even",
          n % 2 ? green("inside") : red("outside"));
    print("  Far to the right you are outside, and every border changes the side.");
    if (on_border)
        print("  (You stand exactly on the border. Then both answers are possible.)");
    else if (n % 2)
        print("  Now stand between the two streets: ./run geometry/map_visual --x 4 --y 3");
}

void step_neighbours(i64 seed) {
    print("STEP 7: eight cafés, A to H, seen from above. Every place shows the letter of its closest café.\n");
    Random rng(seed);
    const int columns = 72, rows = 20;
    std::vector<Vec2> sites;
    while (sites.size() < 8) {
        const Vec2 p{rng.uniform(5, columns - 5),
                     2 * rng.uniform(2, rows - 2)};  // a row is twice as high as a column is wide
        bool free = true;
        for (const Vec2 s : sites) free &= length(p - s) > 13;
        if (free) sites.push_back(p);
    }
    const std::vector<Paint> paints = {cyan, yellow, green, magenta, blue, red, cyan, yellow};
    const auto closest_two = [&](Vec2 p) {
        std::vector<std::pair<double, std::size_t>> d;
        for (std::size_t i = 0; i < sites.size(); ++i) d.push_back({length(sites[i] - p), i});
        std::sort(d.begin(), d.end());
        return std::pair(d[0], d[1]);
    };
    Picture picture(columns, rows);
    Vec2 you;
    double least = 1e9;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c) {
            const Vec2 p{static_cast<double>(c), 2.0 * r};
            const auto [first, second] = closest_two(p);
            picture.put(c, r, paints[first.second](std::string(1, static_cast<char>('a' + first.second))));
            if (second.first - first.first < least && c > 20 && c < 52 && r > 5 && r < 15) {
                least = second.first - first.first;
                you = p;
            }
        }
    for (std::size_t i = 0; i < sites.size(); ++i)
        picture.put(std::lround(sites[i].x), std::lround(sites[i].y / 2),
                    ansi("7", std::string(1, static_cast<char>('A' + i))));
    picture.put(std::lround(you.x), std::lround(you.y / 2), ansi("1;7", "*"));
    picture.show();
    const auto [first, second] = closest_two(you);
    print("\n  These areas are the Voronoi cells of the cafés. Their borders are straight lines.");
    print("  You (*) stand almost on a border: {} is {:.0f} m away, {} is {:.0f} m away. (One letter is 10 m",
          static_cast<char>('A' + first.second), 10 * first.first, static_cast<char>('A' + second.second),
          10 * second.first);
    print("  wide and 20 m high.) An index that opens only the closest cell misses good neighbours just");
    print("  across the line. So it opens a few cells.");
    print("  How many are enough? ./run geometry/nearest");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Seven steps from an angle to the nearest neighbour.");
    const double angle = args.real("--angle", 30, "step 1: the direction in degrees, from east, turning left");
    const double turn = args.real("--turn", 40, "step 2: degrees per position");
    const std::string from = args.str("--from", "Paris", "steps 3 and 4: a city");
    const std::string to = args.str("--to", "Vancouver", "step 3: another city");
    const double x = args.real("--x", 1, "step 6: your place, in km to the east");
    const double y = args.real("--y", 3, "step 6: your place, in km to the north");
    const i64 seed = args.integer("--seed", 3, "step 7: another seed gives other cafés");
    args.done();
    if (!std::isfinite(angle) || !std::isfinite(turn)) {
        eprint("--angle and --turn are degrees, for example 30 and 40.");
        return 2;
    }
    if (!(std::abs(x) <= 100 && std::abs(y) <= 100)) {
        eprint("--x and --y are kilometres. The zone is 8 km wide and 5 km high, so choose something near it.");
        return 2;
    }
    City a, b;
    try {
        a = city(from);
        b = city(to);
    } catch (const std::invalid_argument& e) {
        eprint("{}", e.what());
        return 2;
    }

    step_circle(angle);
    next_step();
    step_turn(turn);
    next_step();
    step_cities(a, b);
    next_step();
    step_geohash(a);
    next_step();
    step_curves();
    next_step();
    step_zone({x, y});
    next_step();
    step_neighbours(seed);
    print("\nNow read \"Nearest neighbours\" in geometry/README.md again and explain it to someone.");
}
