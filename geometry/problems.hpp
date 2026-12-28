#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "geometry/geo.hpp"
#include "review/problem.hpp"

namespace geometry {

using review::Problem;

inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }
/// -3 -> "−3", with a real minus sign.
inline std::string shown(double x) { return (x < 0 ? "−" : "") + f("{:.4g}", std::abs(x)); }
inline std::string shown(Vec2 p) { return "(" + shown(p.x) + ", " + shown(p.y) + ")"; }
/// A factor in a product: 3 or (−3).
inline std::string bracketed(double x) { return x < 0 ? "(" + shown(x) + ")" : shown(x); }
/// 76.97 or 52,842: four digits, but never fewer than the digits before the point.
inline std::string readable(double x) { return std::abs(x) >= 1000 ? f("{:,.0f}", x) : f("{:.4g}", x); }
/// The tolerance for whole numbers below 10,000: only the exact number is right.
constexpr double EXACT = 1e-4;
/// A quarter turn to the left, `times` times. Whole numbers stay whole.
inline Vec2 quarter_turns(Vec2 p, int times) {
    for (int i = 0; i < times % 4; ++i) p = {-p.y, p.x};
    return {p.x + 0.0, p.y + 0.0};  // −0 becomes 0
}
struct Place {
    std::string name;
    double cosine;  // of its latitude
};
/// A city where the cosine makes a visible difference, so not one near the equator.
inline Place some_city(Random& rng) {
    while (true) {
        const City& c = rng.choice(cities());
        if (const double cosine = std::cos(radians(c.lat)); cosine < 0.95) return {c.name, round_to(cosine, 3)};
    }
}

// ---------------------------------------------------------------- lesson 1

inline Problem step_to_the_north(Random& rng) {
    const int angle =
                  rng.choice(std::vector<int>{20, 25, 30, 35, 40, 50, 55, 60, 65, 70, 110, 120, 130, 140, 150, 160}),
              meters = pick(rng, 4, 60) * 5;
    const double c = round_to(std::cos(radians(angle)), 3), s = round_to(std::sin(radians(angle)), 3);
    const bool north = rng.below(2) == 0;
    const double x = meters * (north ? s : c);
    return {f("A driver goes {} m in the direction {}° (0° is east, 90° is north). The cosine of {}° is {}, the sine "
              "is {}. How far does he get to the {}? (Write a minus sign if he goes the other way.)",
              meters, angle, angle, shown(c), shown(s), north ? "north" : "east"),
            x, "m",
            f("On a circle with radius 1 the cosine is how far to the right (east), the sine how far up (north).\nThe "
              "step is {} times as long: {} · {} = {} m to the {}{}.",
              meters, meters, bracketed(north ? s : c), shown(x), north ? "north" : "east",
              x < 0 ? f(", that is {} m to the west", shown(-x)) : "")};
}

inline Problem way_on_a_circle(Random& rng) {
    const int radius = pick(rng, 2, 30), angle = pick(rng, 2, 34) * 10;
    const double x = radius * radians(angle);
    return {f("A ring road is a circle with a radius of {} km. You drive on it until you have turned by {}° around the "
              "middle. How many kilometres have you driven?",
              radius, angle),
            x, "km",
            f("The length of the way is the radius times the angle in radians.\n{}° = {} · π / 180 = {:.4g} radians, "
              "so {} · {:.4g} = {:.4g} km.",
              angle, angle, radians(angle), radius, radians(angle), x)};
}

inline Problem traffic_of_a_day(Random& rng) {
    const int average = pick(rng, 2, 40) * 100, swing = pick(rng, 2, 8) * 10,
              hour = rng.choice(std::vector<int>{0, 6, 12, 18});
    const int sine = hour == 0 ? -1 : hour == 12 ? 1 : 0;
    const double x = average * (1 + sine * swing / 100.0);
    return {f("A service gets {:,} · (1 + {:.1f} · sin(2πt/24 − π/2)) requests per second, where t is the time in "
              "hours after midnight. How many requests per second is that at {:02d}:00?",
              average, swing / 100.0, hour),
            x, "requests per second",
            f("At t = {} the angle is {} · π/2 − π/2 = {}. Its sine is {}.\n{:,} · (1 + {:.1f} · {}) = {:,.0f} "
              "requests per second.",
              hour, hour / 6,
              hour == 0    ? "−π/2"
              : hour == 6  ? "0"
              : hour == 12 ? "π/2"
                           : "π",
              shown(sine), average, swing / 100.0, sine < 0 ? "(−1)" : shown(sine), x)};
}

// ---------------------------------------------------------------- lesson 2

inline Problem score_after_turns(Random& rng) {
    const Vec2 q{static_cast<double>(pick(rng, 1, 6)), static_cast<double>(pick(rng, -5, 5))},
        k{static_cast<double>(pick(rng, -5, 5)), static_cast<double>(pick(rng, 1, 6))};
    const int m = pick(rng, 5, 400), apart = pick(rng, 1, 7), n = m + apart;
    const Vec2 moved = quarter_turns(k, apart);
    const double x = dot(q, moved);
    return {f("One pair of numbers in a RoPE head makes a quarter turn to the left per position. The query is q = {}, "
              "the key is k = {}. The query stands at position {} and the key at position {}. What is the score (the "
              "dot product after the turns)?",
              shown(q), shown(k), m, n),
            x, "",
            f("Only the distance counts: {} − {} = {}. So leave q where it is and turn k by {} quarter turn{}.\nA "
              "quarter turn moves (x, y) to (−y, x), and four of them change nothing: k becomes {}.\nThe score is {} · "
              "{} + {} · {} = {}.",
              n, m, apart, apart, apart == 1 ? "" : "s", shown(moved), shown(q.x), bracketed(moved.x), bracketed(q.y),
              bracketed(moved.y), shown(x)),
            EXACT};
}

inline Problem turn_a_point(Random& rng) {
    const auto [c, s] = rng.choice(std::vector<std::pair<double, double>>{
        {0.6, 0.8}, {0.8, 0.6}, {0.28, 0.96}, {0.96, 0.28}, {-0.6, 0.8}, {-0.8, 0.6}});
    const Vec2 p{static_cast<double>(pick(rng, 1, 9) * 5), static_cast<double>(pick(rng, 1, 9) * 5)};
    const bool first = rng.below(2) == 0;
    const double x =
        round_to(first ? p.x * c - p.y * s : p.x * s + p.y * c, 6) + 0.0;  // 20 · 0.6 − 15 · 0.8 must be exactly 0
    return {f("An angle has the cosine {} and the sine {}. You turn the point {} to the left by this angle, around (0, "
              "0). What is its new {} coordinate?",
              shown(c), shown(s), shown(p), first ? "x" : "y"),
            x, "",
            first ? f("New x = x · cosine − y · sine\n= {} · {} − {} · {} = {}", shown(p.x), bracketed(c), shown(p.y),
                      shown(s), shown(x))
                  : f("New y = x · sine + y · cosine\n= {} · {} + {} · {} = {}", shown(p.x), shown(s), shown(p.y),
                      bracketed(c), shown(x))};
}

inline Problem positions_per_turn(Random& rng) {
    const double speed =
        rng.choice(std::vector<double>{1, 0.5, 0.2, 0.1, 0.05, 0.02, 0.01, 0.005, 0.002, 0.001}) * pick(rng, 1, 3);
    const double x = 2 * PI / speed;
    return {f("A pair in a RoPE head turns by {:g} radian{} per position. After how many positions has it made one "
              "full turn?",
              speed, speed == 1 ? "" : "s"),
            x, "positions",
            f("A full turn is 2π = 6.283 radians.\n6.283 / {:g} = {} positions. After that the pair repeats itself: to "
              "this pair, a distance of 1 and a distance of about {:,.0f} look almost the same. Slower pairs can tell "
              "them apart.",
              speed, readable(x), x + 1)};
}

// ---------------------------------------------------------------- lesson 3

inline Problem degrees_for_kilometres(Random& rng) {
    const Place c = some_city(rng);
    const double km = pick(rng, 1, 40) / 2.0, x = km / (111.2 * c.cosine);
    return {f("{} lies at a latitude whose cosine is {:.3f}. How many degrees of longitude are {:g} km there? (One "
              "degree of latitude is 111.2 km.)",
              c.name, c.cosine, km),
            x, "degrees",
            f("To the east, one degree is shorter by the cosine of the latitude: 111.2 · {:.3f} = {:.4g} km.\n{:g} / "
              "{:.4g} = {:.4g} degrees. (To the north it would be only {:.4g}.)",
              c.cosine, 111.2 * c.cosine, km, 111.2 * c.cosine, x, km / 111.2)};
}

inline Problem width_of_a_cell(Random& rng) {
    const Place c = some_city(rng);
    const auto [name, width, unit] = rng.choice(
        std::vector<std::tuple<std::string, double, std::string>>{{"a geohash cell with 6 characters", 1223, "m"},
                                                                  {"a geohash cell with 7 characters", 153, "m"},
                                                                  {"a geohash cell with 5 characters", 4.89, "km"},
                                                                  {"a map tile at zoom 14", 2.446, "km"},
                                                                  {"a map tile at zoom 12", 9.784, "km"}});
    const double x = width * c.cosine;
    return {f("At the equator, {} is {:,g} {} wide. How wide is it in {}, where the cosine of the latitude is {:.3f}?",
              name, width, unit, c.name, c.cosine),
            x, unit,
            f("The circle of latitude is only {:.3f} times as long as the equator, and it is cut into the same number "
              "of cells. So each cell is narrower:\n{:,g} · {:.3f} = {:.4g} {}",
              c.cosine, width, c.cosine, x, unit)};
}

inline Problem short_way_on_a_map(Random& rng) {
    const double north = pick(rng, 2, 30) / 10.0, east = pick(rng, 2, 30) / 10.0, c = pick(rng, 45, 98) / 100.0;
    const double a = 111.2 * north, b = 111.2 * c * east, x = std::hypot(a, b);
    return {f("Town B lies {:g}° further north and {:g}° further east than town A. The cosine of the latitude halfway "
              "between them is {:.2f}. How far apart are they, in km? (One degree of latitude is 111.2 km.)",
              north, east, c),
            x, "km",
            f("North: 111.2 · {:g} = {:.4g} km. East: 111.2 · {:.2f} · {:g} = {:.4g} km.\nFor such a short way the "
              "Earth is almost flat, so use Pythagoras: √({:.4g}² + {:.4g}²) = {:.4g} km",
              north, a, c, east, b, a, b, x)};
}

inline Problem across_the_date_line(Random& rng) {
    const double a = 180 - pick(rng, 1, 90) / 10.0, b = 180 - pick(rng, 1, 90) / 10.0, gap = 360 - a - b,
                 x = gap * 111.2;
    return {f("Two ships are on the equator, one at {:g}° east, the other at {:g}° west. How many kilometres are they "
              "apart? (One degree is 111.2 km.)",
              a, b),
            x, "km",
            f("The difference of the longitudes is {:g}°, but that is the long way around the Earth.\nThe short way is "
              "360 − {:g} = {:g}°, and {:g} · 111.2 = {} km.",
              a + b, a + b, gap, gap, readable(x))};
}

// ---------------------------------------------------------------- lesson 4

inline std::string binary(i64 value, int digits) {
    std::string s;
    for (int b = digits - 1; b >= 0; --b) s += value >> b & 1 ? '1' : '0';
    return s;
}

inline Problem mix_the_bits(Random& rng) {
    const int bits = pick(rng, 2, 4);
    const Cell c{pick(rng, 1, (1 << bits) - 1), pick(rng, 1, (1 << bits) - 1)};
    const i64 key = z_key(c, bits);
    return {f("A map has {} × {} cells. What is the Z-order number of the cell in column x = {} and row y = {} (both "
              "start at 0; y gives the first bit)?",
              1 << bits, 1 << bits, c.x, c.y),
            static_cast<double>(key), "",
            f("In binary, x = {} and y = {}.\nTake the bits in turn, y first: {}\nThat is the number {}.",
              binary(c.x, bits), binary(c.y, bits), binary(key, 2 * bits), key),
            EXACT};
}

inline Problem first_number_of_a_square(Random& rng) {
    const int levels = pick(rng, 1, 3), bits = pick(rng, levels + 2, 6);
    const i64 prefix = rng.randint(1, (i64{1} << (2 * levels)) - 1), rest = i64{1} << (2 * (bits - levels));
    const double x = static_cast<double>(prefix * rest);
    return {f("On a map with {} × {} cells, every cell has a Z-order number with {} bits. All cells whose number "
              "starts with the bits {} form a square. What is the smallest number in this square?",
              1 << bits, 1 << bits, 2 * bits, binary(prefix, 2 * levels)),
            x, "",
            f("The other {} bits run through everything from 0…0 to 1…1, so the square has 2^{} = {:,} cells.\nThe "
              "smallest number has {} zeros after the {}: {} · {:,} = {:,.0f}. The largest is {:,.0f}.",
              2 * (bits - levels), 2 * (bits - levels), rest, 2 * (bits - levels), binary(prefix, 2 * levels), prefix,
              rest, x, x + static_cast<double>(rest) - 1),
            EXACT};
}

inline Problem filter_on_one_column(Random& rng) {
    const int root = pick(rng, 5, 120), files = root * root;
    return {f("A table is sorted by the mixed bits of two columns and cut into {:,} files. Picture the files as equal "
              "squares that cover the map of the two columns. A query filters on ONE value of one of the columns. How "
              "many files does it read?",
              files),
            static_cast<double>(root), "files",
            f("The files form a square of √{:,} = {} rows and {} columns.\nA filter on one column hits one row (or one "
              "column) of files: {}. (Real files don't fit so well, and it is up to about twice as many.)",
              files, root, root, root),
            EXACT};
}

// ---------------------------------------------------------------- lesson 5

inline Problem borders_to_the_right(Random& rng) {
    const int w = pick(rng, 5, 12), low = pick(rng, 2, 4), narrow = pick(rng, 2, w - 2), h = low + pick(rng, 2, 6);
    const Polygon zone = {{0, 0},
                          {static_cast<double>(w), 0},
                          {static_cast<double>(w), static_cast<double>(low)},
                          {static_cast<double>(narrow), static_cast<double>(low)},
                          {static_cast<double>(narrow), static_cast<double>(h)},
                          {0, static_cast<double>(h)}};
    const Vec2 p{pick(rng, -2, w + 1) + 0.5, pick(rng, 0, h - 1) + 0.5};
    const int n = crossings(zone, p);
    std::vector<std::string> corners;
    for (const Vec2 c : zone) corners.push_back(shown(c));
    return {f("A delivery zone has the corners {}, in this order. A customer stands at {}. Walk from there to the "
              "right, forever. How many borders of the zone do you cross?",
              join(corners, ", "), shown(p)),
            static_cast<double>(n), "",
            f("At the height y = {}, the zone goes from x = 0 to x = {}. You start at x = {}.\nSo you cross {} "
              "border{}. {} number: the customer is {}.",
              shown(p.y), p.y < low ? w : narrow, shown(p.x), n, n == 1 ? "" : "s", n % 2 ? "An odd" : "An even",
              n % 2 ? "inside" : "outside"),
            EXACT};
}

inline Problem distance_to_a_box(Random& rng) {
    const auto [a, b] = rng.choice(
        std::vector<std::pair<int, int>>{{3, 4}, {4, 3}, {6, 8}, {8, 6}, {5, 12}, {12, 5}, {0, 7}, {9, 0}, {8, 15}});
    const Box box{static_cast<double>(pick(rng, -9, 9)), static_cast<double>(pick(rng, -9, 9)), 0, 0};
    const double x1 = box.x0 + pick(rng, 3, 12), y1 = box.y0 + pick(rng, 3, 12);
    const Vec2 p{a == 0         ? box.x0 + 1
                 : rng.below(2) ? x1 + a
                                : box.x0 - a,
                 b == 0         ? box.y0 + 1
                 : rng.below(2) ? y1 + b
                                : box.y0 - b};
    const double d = std::hypot(a, b);
    return {f("A cell of an index is a box: x from {} to {}, y from {} to {}. Your query is at {}. How far away is the "
              "closest point of the box?",
              shown(box.x0), shown(x1), shown(box.y0), shown(y1), shown(p)),
            d, "",
            f("Look at both directions on their own. The gap in x is {}, the gap in y is {} (a gap is 0 if you are "
              "between the two sides).\nPythagoras: √({}² + {}²) = {:g}. If you already know a point that is closer, "
              "skip this cell.",
              a, b, a, b, d)};
}

inline Problem places_in_a_circle(Random& rng) {
    double radius = 0, x = 0;
    int density = 0;
    while (x < 40) {  // enough shops that the nearest whole number counts as right
        radius = pick(rng, 5, 40) / 10.0;
        density = rng.choice(std::vector<int>{2, 5, 12, 50, 80, 200, 750, 2000});
        x = PI * radius * radius * density;
    }
    return {
        f("There are {:,} shops per km². How many do you expect within {:g} km of you?", density, radius),
        std::round(x), "shops",
        f("The area of the circle is πr² = 3.142 · {:g}² = {:.4g} km².\nTimes {:,} shops per km²: about {:,.0f} shops.",
          radius, PI * radius * radius, density, x)};
}

inline Problem radius_for_results(Random& rng) {
    const int wanted = pick(rng, 2, 40) * 10, density = rng.choice(std::vector<int>{2, 3, 12, 40, 100, 500, 2000});
    const double x = std::sqrt(wanted / (PI * density));
    return {
        f("A search should read about {} places, and there are {:,} places per km². Which radius do you choose, in km?",
          wanted, density),
        x, "km",
        f("A circle with the radius r holds πr² · {:,} places. Set this to {} and solve for r:\nr = √({} / (3.142 · "
          "{:,})) = √{:.4g} = {:.3g} km",
          density, wanted, wanted, density, wanted / (PI * density), x)};
}

inline Problem hexagons_around_you(Random& rng) {
    const int k = pick(rng, 1, 24), x = 1 + 3 * k * (k + 1);
    const std::string rings = k == 1 ? "6" : k == 2 ? "6 + 12" : k == 3 ? "6 + 12 + 18" : f("6 + 12 + … + {}", 6 * k);
    return {f("A city is covered with hexagons. A price is averaged over your cell and all cells that you can reach "
              "with at most {} step{} from cell to cell. How many cells is that?",
              k, k == 1 ? "" : "s"),
            static_cast<double>(x), "cells",
            f("Ring number 1 has 6 cells, ring number 2 has 12, and each further ring has 6 more than the one "
              "before.\nWith your own cell: 1 + {} = 1 + 3 · {} · {} = {:,}",
              rings, k, k + 1, x),
            EXACT};
}

inline Problem price_of_nine_cells(Random& rng) {
    const int r = pick(rng, 5, 30) * 20, w = r + pick(rng, 1, 30) * 20, h = r + pick(rng, 0, 20) * 20;
    const double x = 9.0 * w * h / (PI * r * r);
    return {f("You need everything within {} m. Your index has cells of {:,} m × {:,} m, and you read the 3 × 3 cells "
              "around you. How many times as large as the circle is the area that you read?",
              r, w, h),
            x, "",
            f("Nine cells: 9 · {:,} · {:,} = {:,} m². The circle: 3.142 · {}² = {:,.0f} m².\nThe ratio is {:.4g}. (It "
              "is never below 9/π = 2.9.)",
              w, h, 9 * w * h, r, PI * r * r, x)};
}

// ---------------------------------------------------------------- lesson 6

inline Problem comparisons_with_cells(Random& rng) {
    const int millions = pick(rng, 1, 50), cells = rng.choice(std::vector<int>{1000, 2000, 4000, 5000, 10000}),
              opened = pick(rng, 1, 32);
    const double x = cells + opened * millions * 1e6 / cells;
    return {f("{} million vectors are divided into {:,} cells of about the same size. A query is compared with all "
              "centres and then with all vectors in the {} closest cell{}. How many comparisons is that?",
              millions, cells, opened, opened == 1 ? "" : "s"),
            x, "comparisons",
            f("The centres: {:,}. One cell holds about {:,.0f} vectors, and you open {}: {:,.0f}.\nTogether {:,.0f}, "
              "instead of {:,}.",
              cells, millions * 1e6 / cells, opened, opened * millions * 1e6 / cells, x, millions * 1000000)};
}

inline Problem bytes_of_codes(Random& rng) {
    const int millions = pick(rng, 1, 40) * 50, pieces = rng.choice(std::vector<int>{8, 16, 32, 48, 64, 96}),
              numbers = pieces * rng.choice(std::vector<int>{4, 8, 16});
    const double x = millions * 1e6 * pieces / 1e9;
    return {f("You store {:,} million vectors with {:,} numbers each. Product quantisation cuts every vector into {} "
              "pieces and keeps one byte per piece. How many GB (10^9 bytes) do the codes need?",
              millions, numbers, pieces),
            x, "GB",
            f("{} bytes per vector: {:,} million · {} bytes = {:.4g} GB.\n(The full vectors with 4 bytes per number "
              "would need {} GB, {} times as much.)",
              pieces, millions, pieces, x, readable(millions * 1e6 * numbers * 4 / 1e9), numbers * 4 / pieces)};
}

inline Problem when_to_stop(Random& rng) {
    const int side = pick(rng, 2, 20) * 50, ring = pick(rng, 1, 4), near_side = pick(rng, 1, side / 20 - 1) * 10;
    const double x = ring * side + near_side;
    return {f("Drivers are stored in square cells of {:,} m. You stand {} m from the nearest side of your cell. You "
              "have searched your own cell and {} ring{} around it. Up to which distance can you be sure that a driver "
              "you found is really the nearest?",
              side, near_side, ring, ring == 1 ? "" : "s"),
            x, "m",
            f("Everything you have not seen lies outside the searched block. Its edge is {} cell{} further away than "
              "the side of your cell:\n{} · {:,} + {} = {:,.0f} m. A driver found at most so far away cannot be "
              "beaten. Is the best one farther away? Then search the next ring.",
              ring, ring == 1 ? "" : "s", ring, side, near_side, x)};
}

inline Problem one_round_of_k_means(Random& rng) {
    const int a = pick(rng, 1, 5), b = a + pick(rng, 1, 3), c = b + pick(rng, 10, 15), d = c + pick(rng, 1, 4),
              e = d + pick(rng, 1, 5);
    const int left = pick(rng, a, b),
              right = pick(rng, c, e);  // c − b > e − c, so the border between them lies in the gap between b and c
    const double x = (c + d + e) / 3.0;
    return {f("Five points on a line: {}, {}, {}, {}, {}. k-means has two centres, at {} and at {}. Do one round "
              "(assign the points, then move the centres). Where is the right centre afterwards?",
              a, b, c, d, e, left, right),
            x, "",
            f("The points {}, {} and {} are closer to {} than to {}.\nThe centre moves to their average: ({} + {} + "
              "{}) / 3 = {:.4g}",
              c, d, e, right, left, c, d, e, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"geometry#angles-circles-sine-and-cosine", "step-to-the-north", step_to_the_north},
            {"geometry#angles-circles-sine-and-cosine", "way-on-a-circle", way_on_a_circle},
            {"geometry#angles-circles-sine-and-cosine", "traffic-of-a-day", traffic_of_a_day},
            {"geometry#rotations-and-complex-numbers", "score-after-turns", score_after_turns},
            {"geometry#rotations-and-complex-numbers", "turn-a-point", turn_a_point},
            {"geometry#rotations-and-complex-numbers", "positions-per-turn", positions_per_turn},
            {"geometry#distances-on-a-map", "degrees-for-kilometres", degrees_for_kilometres},
            {"geometry#distances-on-a-map", "width-of-a-cell", width_of_a_cell},
            {"geometry#distances-on-a-map", "short-way-on-a-map", short_way_on_a_map},
            {"geometry#distances-on-a-map", "across-the-date-line", across_the_date_line},
            {"geometry#grids-quadtrees-and-space-filling-curves", "mix-the-bits", mix_the_bits},
            {"geometry#grids-quadtrees-and-space-filling-curves", "first-number-of-a-square", first_number_of_a_square},
            {"geometry#grids-quadtrees-and-space-filling-curves", "filter-on-one-column", filter_on_one_column},
            {"geometry#shapes-boxes-polygons-and-hexagons", "borders-to-the-right", borders_to_the_right},
            {"geometry#shapes-boxes-polygons-and-hexagons", "distance-to-a-box", distance_to_a_box},
            {"geometry#shapes-boxes-polygons-and-hexagons", "places-in-a-circle", places_in_a_circle},
            {"geometry#shapes-boxes-polygons-and-hexagons", "radius-for-results", radius_for_results},
            {"geometry#shapes-boxes-polygons-and-hexagons", "hexagons-around-you", hexagons_around_you},
            {"geometry#shapes-boxes-polygons-and-hexagons", "price-of-nine-cells", price_of_nine_cells},
            {"geometry#nearest-neighbours", "comparisons-with-cells", comparisons_with_cells},
            {"geometry#nearest-neighbours", "bytes-of-codes", bytes_of_codes},
            {"geometry#nearest-neighbours", "when-to-stop", when_to_stop},
            {"geometry#nearest-neighbours", "one-round-of-k-means", one_round_of_k_means}};
}

}  // namespace geometry
