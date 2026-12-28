/// Checks every formula and every number of geometry/README.md: by hand, by listing all cases, by
/// brute force or by simulation. If the text says it, this program computes it.
#include <array>
#include <cmath>
#include <complex>
#include <functional>
#include <map>
#include <set>

#include "common/check.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "geometry/examples.hpp"
#include "geometry/geo.hpp"

using namespace lab;
using namespace geometry;

namespace {

using Complex = std::complex<double>;

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool same(Vec2 a, Vec2 b, double tolerance = 1e-9) { return near(a.x, b.x, tolerance) && near(a.y, b.y, tolerance); }
double deg_cos(double degrees) { return std::cos(radians(degrees)); }
double deg_sin(double degrees) { return std::sin(radians(degrees)); }
Vec2 random_point(Generator& rng, double lo, double hi) { return {rng.uniform(lo, hi), rng.uniform(lo, hi)}; }

/// The average of a function over a full turn, by adding up many thin slices.
double average_over_a_turn(const std::function<double(double)>& g) {
    double s = 0;
    for (int k = 0; k < 100000; ++k) s += g(2 * PI * (k + 0.5) / 100000) / 100000;
    return s;
}

// ---------------------------------------------------------------- lesson 1

void angles(Checks& checks) {
    checks.section("1. Angles, circles, sine and cosine");
    // The proof: the arrow, its mirror image and the line between the tips have the same length.
    const Vec2 tip{std::sqrt(0.75), 0.5}, mirror{tip.x, -tip.y};
    checks.report("a step at 30°: arrow, mirror image and the line between the tips are all 1 long",
                  near(length(tip), 1) && near(length(tip - mirror), 1) && same(tip, at_angle(radians(30))));
    checks.report("40 m at 30°: 34.6 m east and 20 m north", same(at_angle(radians(30), 40), {34.6, 20}, 0.05));
    const std::vector<std::array<double, 4>> table = {
        {0, 0, 1, 0},       {30, PI / 6, 0.866, 0.5}, {45, PI / 4, 0.707, 0.707}, {60, PI / 3, 0.5, 0.866},
        {90, PI / 2, 0, 1}, {180, PI, -1, 0},         {270, 3 * PI / 2, 0, -1}};
    bool ok = true;
    for (const auto& [d, r, c, s] : table)
        ok &= near(radians(d), r) && near(std::cos(r), c, 5e-4) && near(std::sin(r), s, 5e-4);
    checks.report("the table of seven angles", ok);

    double walked = 0;  // walk along the circle with radius 2.5 in tiny straight steps
    for (int k = 0; k < 100000; ++k)
        walked += length(at_angle(1.3 * (k + 1) / 100000, 2.5) - at_angle(1.3 * k / 100000, 2.5));
    checks.report("the walk on a circle is radius × angle in radians", near(walked, 2.5 * 1.3, 1e-6),
                  f("{:.4f}", walked));
    checks.report("one radian is 57.3°, a full turn 6.28; std::cos(60) is −0.95",
                  near(degrees(1), 57.3, 0.05) && near(2 * PI, 6.28, 5e-3) && near(std::cos(60.0), -0.95, 5e-3));
    checks.report("arcsin 0.5 is 30°, and atan2 finds the direction in all four quarters",
                  near(degrees(std::asin(0.5)), 30) && near(degrees(std::atan2(-1.0, -1.0)), -135));

    Generator rng(1);
    bool pythagoras = true, symmetric = true, difference = true, twice = true;
    for (int i = 0; i < 1000; ++i) {
        const double a = rng.uniform(-10, 10), b = rng.uniform(-10, 10);
        pythagoras &= near(std::pow(std::cos(a), 2) + std::pow(std::sin(a), 2), 1);
        symmetric &= near(std::sin(a + 2 * PI), std::sin(a)) && near(std::cos(-a), std::cos(a)) &&
                     near(std::sin(-a), -std::sin(a)) && near(std::sin(a), std::cos(PI / 2 - a));
        difference &= near(std::cos(a - b), dot(at_angle(a), at_angle(b))) &&
                      near(std::cos(a + b), std::cos(a) * std::cos(b) - std::sin(a) * std::sin(b)) &&
                      near(std::sin(a + b), std::sin(a) * std::cos(b) + std::cos(a) * std::sin(b));
        twice &= near(std::cos(2 * a), 1 - 2 * std::pow(std::sin(a), 2)) &&
                 near(std::sin(2 * a), 2 * std::sin(a) * std::cos(a));
    }
    checks.report("cos² + sin² = 1; periodic, even, odd; sin a = cos(90° − a)", pythagoras && symmetric);
    checks.report("the difference formula, the sum formulas and the double angles (1,000 random angles)",
                  difference && twice);
    checks.report("by hand: 90° and 30° give 0 · 0.866 + 1 · 0.5 = 0.5",
                  near(deg_cos(90) * deg_cos(30) + deg_sin(90) * deg_sin(30), 0.5));

    checks.report("positions 3, 5 and 103, 105 at 10° per position: 20° apart, the clock adds 0.94",
                  near(10 * 103, 1030) &&
                      near(deg_sin(1050) * deg_sin(1030) + deg_cos(1050) * deg_cos(1030), 0.94, 5e-4) &&
                      near(deg_sin(50) * deg_sin(30) + deg_cos(50) * deg_cos(30), 0.94, 5e-4));
    const auto position = [](int p) {  // the position vector of the first Transformer, 64 numbers
        List v;
        for (int i = 0; i < 32; ++i) {
            v.push_back(std::sin(p * std::pow(10000, -2 * i / 64.0)));
            v.push_back(std::cos(p * std::pow(10000, -2 * i / 64.0)));
        }
        return v;
    };
    const auto product = [](const List& a, const List& b) {
        double s = 0;
        for (std::size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
        return s;
    };
    bool only_distance = true;
    for (int d = 0; d < 40; ++d)
        for (const int p : {0, 7, 500})
            only_distance &= near(product(position(p), position(p + d)), product(position(1000), position(1000 + d)));
    checks.report("real position vectors: the dot product depends only on the distance", only_distance);
    checks.report("after 36 positions the clocks with 40° and 10° have made 4 full turns and 1",
                  36 * 40 == 4 * 360 && 36 * 10 == 360);

    const auto traffic = [](double t) { return 1 + 0.6 * std::sin(2 * PI * t / 1440 - PI / 2); };
    double day = 0;
    for (int t = 0; t < 1440; ++t) day += traffic(t) / 1440;
    checks.report(
        "traffic: 40% at midnight, 160% at noon, average 100%, the same every day",
        near(traffic(0), 0.4) && near(traffic(720), 1.6) && near(day, 1) && near(traffic(300), traffic(300 + 1440)));
    checks.report(
        "the average of |cos| is 2/π = 0.64 and of |sin · cos| 1/π = 0.32",
        near(average_over_a_turn([](double t) { return std::abs(std::cos(t)); }), 2 / PI, 1e-6) &&
            near(average_over_a_turn([](double t) { return std::abs(std::sin(t) * std::cos(t)); }), 1 / PI, 1e-6) &&
            near(2 / PI, 0.64, 5e-3) && near(1 / PI, 0.32, 5e-3));
    const auto radar = [](const std::vector<double>& scores) {
        Polygon p;
        for (std::size_t k = 0; k < scores.size(); ++k)
            p.push_back(at_angle(2 * PI * static_cast<double>(k) / static_cast<double>(scores.size()), scores[k]));
        return area(p);
    };
    checks.report("the area of a radar chart changes with the order of the scores",
                  !near(radar({4, 4, 4, 2, 2, 2, 2}), radar({4, 2, 4, 2, 4, 2, 2}), 0.5));
    checks.report("your turn: 50 m at 120° is −25 m and 43.3 m; 1,000 at 06:00 and 1,600 at 12:00",
                  same(at_angle(radians(120), 50), {-25, 43.3}, 0.05) && near(1000 * traffic(360), 1000) &&
                      near(1000 * traffic(720), 1600));
}

// ---------------------------------------------------------------- lesson 2

void rotations(Checks& checks) {
    checks.section("2. Rotations and complex numbers");
    const Vec2 q{2, 1}, k{1, 4};
    const std::vector<Vec2> queries = {{2, 1}, {-1, 2}, {-2, -1}, {1, -2}}, keys = {{1, 4}, {-4, 1}, {-1, -4}, {4, -1}};
    bool table = true;
    for (int p = 0; p < 4; ++p)
        table &= same(turned(q, p * PI / 2), queries[static_cast<std::size_t>(p)]) &&
                 same(turned(k, p * PI / 2), keys[static_cast<std::size_t>(p)]);
    checks.report("the table of quarter turns", table);
    checks.report("scores −7, −7 and −6", near(dot(queries[1], keys[2]), -7) && near(dot(queries[2], keys[3]), -7) &&
                                              near(dot(queries[1], keys[3]), -6));

    Generator rng(2);
    bool polar = true, lengths = true, add = true, relative = true, complex_turn = true, conjugate = true,
         one_line = true, back = true, product = true;
    for (int i = 0; i < 1000; ++i) {
        const Vec2 a = random_point(rng, -5, 5), b = random_point(rng, -5, 5);
        const double t = rng.uniform(-7, 7), u = rng.uniform(-7, 7);
        const int m = static_cast<int>(rng.integers(0, 2000)), n = static_cast<int>(rng.integers(0, 2000));
        polar &= same(turned(a, t),
                      at_angle(std::atan2(a.y, a.x) + t, length(a)));  // a turn adds to the angle and keeps the length
        lengths &= near(dot(turned(a, t), turned(b, t)), dot(a, b), 1e-8);
        add &= same(turned(turned(a, t), u), turned(a, t + u));
        relative &= near(dot(turned(a, m * 0.3), turned(b, n * 0.3)), dot(a, turned(b, (n - m) * 0.3)), 1e-8);
        const Complex za(a.x, a.y), zb(b.x, b.y), w = za * Complex(std::cos(t), std::sin(t));
        complex_turn &= same({w.real(), w.imag()}, turned(a, t)) &&
                        std::abs(std::exp(Complex(0, t)) - Complex(std::cos(t), std::sin(t))) < 1e-12;
        conjugate &=
            near((za * std::conj(zb)).real(), dot(a, b)) && near((za * std::conj(zb)).imag(), a.y * b.x - a.x * b.y);
        back &= near(dot(turned(a, t), b), dot(a, turned(b, -t)), 1e-9);  // what a transposed matrix does
        const double sum = std::arg(za * zb) - std::arg(za) - std::arg(zb);
        product &=
            near(std::abs(za * zb), std::abs(za) * std::abs(zb), 1e-9) && near(std::remainder(sum, 2 * PI), 0, 1e-9);
        one_line &= std::abs(za * std::polar(1.0, m * 0.3) * std::conj(zb * std::polar(1.0, n * 0.3)) -
                             za * std::conj(zb) * std::polar(1.0, (m - n) * 0.3)) < 1e-8;
    }
    checks.report("the turning formula adds to the angle and keeps the length", polar);
    checks.report("turning both arrows keeps the dot product, and turns add up", lengths && add);
    checks.report("the RoPE score depends only on the distance (1,000 random queries, keys and positions)", relative);
    checks.report("j · j = −1, and multiplying by cos θ + j sin θ = e^(jθ) is the turn",
                  Complex(0, 1) * Complex(0, 1) == Complex(-1, 0) && complex_turn);
    checks.report("the real part of a times conjugate of b is the dot product; the proof in one line",
                  conjugate && one_line);
    checks.report("the turn back is the transposed table; for a product, sizes multiply and angles add up",
                  back && product);
    Complex steps = 1;
    for (int i = 0; i < 200; ++i) steps *= Complex(1, PI / 2 / 200);
    checks.report("a quarter turn in 200 steps: 0.6% too long and 0.002° too small",
                  near(std::abs(steps) - 1, 0.006, 5e-4) && near(std::exp(PI * PI / 4 / 400), std::abs(steps), 1e-5) &&
                      near(90 - degrees(std::arg(steps)), 0.002, 5e-4),
                  f("{:.4f}, {:.4f}°", std::abs(steps), 90 - degrees(std::arg(steps))));
    bool bounds = true;
    for (const double angle : {0.1, 1.0, PI / 2, 3.0, 6.0})
        for (const int n : {1, 2, 3, 5, 10, 50, 1000}) {
            const double t = angle / n, step = std::atan2(t, 1.0);  // the angle of the point 1 + jt
            bounds &= std::pow(std::hypot(1, t), n) <= std::exp(angle * angle / (2 * n)) + 1e-9 && step < t &&
                      t - step < t * t * t / 2 && angle - n * step < std::pow(angle, 3) / (2.0 * n * n) + 1e-12;
        }
    checks.report("the proof: n steps are at most e^(θ²/2n) times too long and lose less than θ³/(2n²)", bounds);
    checks.report("RoPE with 128 numbers: 6.3 positions per turn for the first pair, 54,400 for the last",
                  near(2 * PI, 6.3, 0.02) && near(2 * PI / std::pow(10000, -126 / 128.0), 54400, 50));

    using Kernel = std::array<std::array<int, 3>, 3>;
    const auto quarter = [](const Kernel& a) {
        Kernel b{};
        for (std::size_t r = 0; r < 3; ++r)
            for (std::size_t c = 0; c < 3; ++c) b[2 - c][r] = a[r][c];
        return b;
    };
    const Kernel kernel = {{{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}};
    Kernel left_right = kernel, both = kernel, turn = quarter(quarter(kernel));
    for (std::size_t r = 0; r < 3; ++r)
        for (std::size_t c = 0; c < 3; ++c) {
            left_right[r][c] = kernel[r][2 - c];
            both[r][c] = kernel[2 - r][2 - c];
        }
    bool never = true;
    Kernel t = kernel;
    for (int i = 0; i < 4; ++i, t = quarter(t)) never &= t != left_right;
    checks.report("two mirrors are a half turn; one mirror is none of the four turns",
                  both == turn && both[0][0] == 9 && never);
    checks.report("your turn: scores 2 and 2, and j³ = −j",
                  near(dot({3, 1}, turned({2, 0}, PI / 2)), 2) &&
                      near(dot(turned({3, 1}, 5 * PI / 2), turned({2, 0}, 6 * PI / 2)), 2) &&
                      Complex(0, 1) * Complex(0, 1) * Complex(0, 1) == Complex(0, -1));
}

// ---------------------------------------------------------------- lesson 3

struct Vec3 {
    double x, y, z;
};
Vec3 on_globe(const City& c) {
    return {deg_cos(c.lat) * deg_cos(c.lng), deg_cos(c.lat) * deg_sin(c.lng), deg_sin(c.lat)};
}

void distances(Checks& checks) {
    checks.section("3. Distances on a map");
    const City paris = city("Paris"), london = city("London"), vancouver = city("Vancouver");
    const double north = 40000 / 360.0, east = north * deg_cos(paris.lat);
    checks.report("1 km in Paris is 0.0090° to the north and 0.0137° to the east",
                  near(1 / north, 0.0090, 5e-5) && near(1 / east, 0.0137, 5e-5) &&
                      near(deg_cos(paris.lat), 0.658, 5e-4) && near(east, 73, 0.5));
    checks.report("one degree of latitude: 111.2 km; one degree of the equator: 111.32 km",
                  near(KM_PER_DEGREE, 111.2, 0.05) && near(EQUATOR_KM / 360, 111.32, 5e-3));
    checks.report("Paris to London: 2.65° and 2.48°, halfway at 50.18°",
                  near(london.lat - paris.lat, 2.65, 5e-3) && near(paris.lng - london.lng, 2.48, 5e-3) &&
                      near((london.lat + paris.lat) / 2, 50.18, 5e-3) && near(deg_cos(50.18), 0.640, 5e-4));
    checks.report("by hand, with these numbers: 294.7 km and 176.5 km make 343.5 km",
                  near(2.65 * 111.2, 294.7, 0.05) && near(2.48 * 111.2 * 0.640, 176.5, 0.05) &&
                      near(std::hypot(294.7, 176.5), 343.5, 0.05));

    struct Row {
        std::string from, to;
        double flat, round, published;  // published: timeanddate.com, 27 December 2026
    };
    const std::vector<Row> rows = {{"Paris", "London", 344, 344, 344},
                                   {"Paris", "Rome", 1107, 1105, 1107},
                                   {"Paris", "New York", 6094, 5837, 5853},
                                   {"Paris", "Vancouver", 9142, 7923, 7945},
                                   {"San Francisco", "Amsterdam", 10128, 8772, 8795}};
    bool table = true;
    double worst = 0;
    for (const Row& r : rows) {
        const double d = great_circle_km(city(r.from), city(r.to));
        table &= near(flat_km(city(r.from), city(r.to)), r.flat, 0.5) && near(d, r.round, 0.5);
        worst = worse(worst, std::abs(d / r.published - 1));
    }
    for (const auto& [a, b, km] :
         std::vector<std::tuple<std::string, std::string, double>>{{"London", "New York", 5586},
                                                                   {"Paris", "Tokyo", 9736},
                                                                   {"Singapore", "Sydney", 6293},
                                                                   {"Singapore", "New York", 15349},
                                                                   {"Paris", "Nairobi", 6469},
                                                                   {"London", "Reykjavik", 1894},
                                                                   {"San Francisco", "Los Angeles", 559},
                                                                   {"Paris", "Mumbai", 7023}})
        worst = worse(worst, std::abs(great_circle_km(city(a), city(b)) / km - 1));
    checks.report("the table of five city pairs", table);
    checks.report("13 published distances: the haversine formula is at most 0.3% away", worst < 0.003,
                  f("largest difference {:.2%}", worst));

    checks.report("the worst case: a degree to the north at the equator is really 110.574 km long, 0.6% less",
                  near(KM_PER_DEGREE / 110.574 - 1, 0.006, 5e-4));
    Generator rng(3);
    bool arrows = true, formula = true, close = true;
    for (int i = 0; i < 20000; ++i) {
        const City a{"", degrees(std::asin(rng.uniform(-1, 1))), rng.uniform(-180, 180)},
            b{"", degrees(std::asin(rng.uniform(-1, 1))), rng.uniform(-180, 180)};
        const Vec3 u = on_globe(a), v = on_globe(b);
        const double cosine = u.x * v.x + u.y * v.y + u.z * v.z;
        arrows &= near(great_circle_km(a, b), EARTH_KM * std::acos(std::clamp(cosine, -1.0, 1.0)), 0.01);
        formula &=
            near(cosine, 1 - 2 * haversine(a, b), 1e-12) &&
            near(cosine, deg_cos(a.lat) * deg_cos(b.lat) * deg_cos(b.lng - a.lng) + deg_sin(a.lat) * deg_sin(b.lat),
                 1e-12);
        const City c{"", a.lat * 0.7 + rng.uniform(-1, 1), a.lng + rng.uniform(-1, 1)}, d{"", a.lat * 0.7, a.lng};
        close &= near(flat_km(c, d) / great_circle_km(c, d), 1, 5e-4);
    }
    checks.report("haversine = the angle between two arrows from the middle of the Earth (20,000 random pairs)",
                  arrows && formula);
    checks.report("up to about 200 km (and below 64° of latitude) the flat formula is right to 0.05%", close);

    // Walk both ways from Paris to Vancouver in small steps.
    const Vec3 u = on_globe(paris), v = on_globe(vancouver);
    const double angle = great_circle_km(paris, vancouver) / EARTH_KM;
    double blue = 0, orange = 0, highest = 0;
    bool greenland = true;
    City before = paris, before_map = paris;
    for (int k = 1; k <= 20000; ++k) {
        const double t = k / 20000.0, s = std::sin((1 - t) * angle) / std::sin(angle),
                     w = std::sin(t * angle) / std::sin(angle);
        const City now{"", degrees(std::asin(s * u.z + w * v.z)),
                       degrees(std::atan2(s * u.y + w * v.y, s * u.x + w * v.x))},
            map{"", paris.lat + t * (vancouver.lat - paris.lat), paris.lng + t * (vancouver.lng - paris.lng)};
        blue += great_circle_km(before, now);
        orange += great_circle_km(before_map, map);
        highest = std::max(highest, now.lat);
        if (now.lng < -40 && now.lng > -50)
            greenland &= now.lat > 66.9 && now.lat < 68.1;  // the ice sheet of Greenland
        before = now;
        before_map = map;
    }
    checks.report("both ways, walked in 20,000 steps: 9,142 km and 7,923 km, 1,200 km shorter",
                  near(orange, 9142, 1) && near(blue, 7923, 1) && near(orange - blue, 1200, 25),
                  f("{:.0f} and {:.0f}", orange, blue));
    checks.report("the short way goes up to 68° north and crosses Greenland", near(highest, 68.3, 0.05) && greenland);

    int zero = 0, too_far = 0;
    bool right = true;
    for (int i = 0; i < 20000; ++i) {  // 500 m from a random place in a random direction, all with 32-bit numbers
        const double here = rng.uniform(-1.4, 1.4), direction = rng.uniform(0, 2 * PI), way = 0.5 / 6371;
        const float a = static_cast<float>(here), b = static_cast<float>(here + way * std::cos(direction)),
                    l = static_cast<float>(way * std::sin(direction) / std::cos(here));
        const float cosine = std::cos(a) * std::cos(b) * std::cos(l) + std::sin(a) * std::sin(b),
                    p = std::sin((b - a) / 2), q = std::sin(l / 2);
        const double km = 6371 * std::acos(static_cast<double>(std::min(1.0f, cosine)));
        zero += km == 0;
        too_far += km > 2.19;
        right &= near(2 * 6371 * std::asin(std::sqrt(p * p + std::cos(a) * std::cos(b) * q * q)), 0.5, 0.01);
    }
    checks.report(
        "32-bit numbers, 500 m: the cosine says 0 m or sometimes 2.2 km, nothing in between; the haversine formula 500 "
        "m",
        right && zero + too_far == 20000 && zero > 10000 && too_far > 200,
        f("{:.0f}% and {:.0f}%", zero / 200.0, too_far / 200.0));
    const float below = std::nextafter(1.0f, 0.0f);
    bool exact_way = true;
    double low = 0, pole = 0;  // the largest error of the flat formula, for 300 km in any direction
    for (const double lat : {0.0, 20.0, 40.0, 60.0, 70.0, 88.0})
        for (int bearing = 0; bearing < 360; bearing += 10) {
            const double way = 300 / EARTH_KM, b = radians(bearing), l = radians(lat);
            const double to = std::asin(std::sin(l) * std::cos(way) + std::cos(l) * std::sin(way) * std::cos(b));
            const double east =
                std::atan2(std::sin(b) * std::sin(way) * std::cos(l), std::cos(way) - std::sin(l) * std::sin(to));
            const City here{"here", lat, 0}, there{"there", degrees(to), degrees(east)};
            exact_way &= near(great_circle_km(here, there), 300, 1e-6);
            double& worst = lat > 80 ? pole : low;
            worst = worse(worst, std::abs(flat_km(here, there) / 300 - 1));
        }
    checks.report("300 km with the flat formula: at most 0.1% off up to 70° north, useless at 88°",
                  exact_way && low < 0.001 && pole > 0.5, f("{:.2f}% and {:.0f}%", 100 * low, 100 * pole));
    checks.report("the largest 32-bit number below 1 is 0.99999994, and as a cosine it means 2.2 km",
                  near(below, 0.99999994, 5e-9) && near(6371 * std::acos(static_cast<double>(below)), 2.2, 0.01));
    checks.report("179° east and 179° west are 2° apart",
                  near(shorter_way(-179 - 179), 2) &&
                      near(great_circle_km({"", 0, 179}, {"", 0, -179}), 2 * KM_PER_DEGREE, 1e-6));

    std::vector<Vec2> fits;
    for (int x = -200; x <= 200; ++x)
        for (int y = -200; y <= 200; ++y)
            if (const Vec2 p{x / 10.0, y / 10.0};
                near(length(p), 5) && near(length(p - Vec2{8, 0}), 5) && near(length(p - Vec2{0, 6}), 5))
                fits.push_back(p);
    checks.report("three circles of radius 5 around (0, 0), (8, 0), (0, 6) meet only in (4, 3)",
                  fits.size() == 1 && same(fits[0], {4, 3}));

    const double cell = EQUATOR_KM / std::pow(2, 15) * 1000;
    checks.report("a geohash cell with 6 characters: 1,223 m at the equator, 805 m in Paris, 608 m in Helsinki",
                  near(cell, 1223, 0.5) && near(cell * deg_cos(paris.lat), 805, 0.5) &&
                      near(cell * deg_cos(city("Helsinki").lat), 608, 0.5) && near(1223 * 0.497, 608, 0.5));
    checks.report("a map tile at zoom 14 and 40° north: 1.87 km",
                  near(EQUATOR_KM / std::pow(2, 14), 2.446, 5e-4) &&
                      near(EQUATOR_KM / std::pow(2, 14) * deg_cos(40), 1.87, 5e-3));
    double rings = 0;  // the surface of the sphere from 100,000 thin cones, compared with the tube
    for (int k = 0; k < 100000; ++k) {
        const double a = -PI / 2 + PI * k / 100000, b = -PI / 2 + PI * (k + 1) / 100000;
        rings += PI * (std::cos(a) + std::cos(b)) * length(at_angle(b) - at_angle(a));
    }
    checks.report("the surface of a sphere is that of the tube, 2πR · 2R = 4πR²", near(rings, 4 * PI, 1e-6));
    checks.report("the Earth: 510 million km², 5.07 km² per S2 cell of level 12",
                  near(4 * PI * EARTH_KM * EARTH_KM / 1e6, 510, 0.5) &&
                      near(4 * PI * EARTH_KM * EARTH_KM / 6 / std::pow(4, 12), 5.07, 5e-3));
    // S2: the size of a cell on the globe, for equal squares on the cube and for S2's own division.
    const auto spread = [](bool corrected) {
        double lo = 1e9, hi = 0;
        for (int i = 0; i <= 100; ++i)
            for (int k = 0; k <= 100; ++k) {
                const double a = 0.5 + i / 200.0,
                             b = 0.5 + k / 200.0;  // one quarter of a face; the others are mirror images
                const double u = corrected ? (4 * a * a - 1) / 3 : 2 * a - 1,
                             v = corrected ? (4 * b * b - 1) / 3 : 2 * b - 1;
                const double square = corrected ? 8 * a / 3 * 8 * b / 3 : 4,
                             size = square / std::pow(1 + u * u + v * v, 1.5);
                lo = std::min(lo, size);
                hi = std::max(hi, size);
            }
        return hi / lo;
    };
    checks.report("S2 cells of one level differ by a factor of 2.1; without the correction it would be 5.2",
                  near(spread(true), 2.1, 0.01) && near(spread(false), 5.2, 0.01),
                  f("{:.2f} and {:.2f}", spread(true), spread(false)));
    checks.report("your turn: 55.3 km per degree and 0.018° in Helsinki; New York to London and back: 56 ms",
                  near(111.2 * 0.497, 55.3, 0.05) && near(1 / 55.3, 0.018, 5e-4) &&
                      near(great_circle_km(city("New York"), london), 5570, 1) && near(2 * 5570 / 200.0, 56, 0.5));
}

// ---------------------------------------------------------------- lesson 4

void curves(Checks& checks) {
    checks.section("4. Grids, quadtrees and space-filling curves");
    const std::vector<std::vector<int>> table = {{0, 1, 4, 5}, {2, 3, 6, 7}, {8, 9, 12, 13}, {10, 11, 14, 15}};
    bool ok = true;
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
            ok &= z_key({x, y}, 2) == table[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
    checks.report("the 4 × 4 table; the cell (2, 1) has the number 2² + 2¹ = 6", ok && z_key({2, 1}, 2) == 6);

    // Every square of the pattern, on every level, is one unbroken range of keys. Try all of them.
    const int bits = 6;
    bool one_range = true, neighbours = true, all_once = true, inverse = true;
    for (int level = 0; level <= bits; ++level) {
        const int side = 1 << (bits - level);
        for (int x = 0; x < 64; x += side)
            for (int y = 0; y < 64; y += side)
                one_range &= key_ranges(z_key, {x, y}, side, side, bits).size() == 1 &&
                             key_ranges(hilbert_key, {x, y}, side, side, bits).size() == 1;
    }
    checks.report("every square of the pattern is one range, for both curves (all 5,461 squares on a 64 × 64 map)",
                  one_range);
    for (int b = 1; b <= 8; ++b) {
        std::set<std::pair<int, int>> seen;
        Cell before;
        for (i64 key = 0; key < i64{1} << (2 * b); ++key) {
            const Cell c = hilbert_cell(key, b);
            inverse &= hilbert_key(c, b) == key && z_key(z_cell(key, b), b) == key;
            if (key > 0) neighbours &= std::abs(c.x - before.x) + std::abs(c.y - before.y) == 1;
            seen.insert({c.x, c.y});
            before = c;
        }
        all_once &= seen.size() == std::size_t{1} << (2 * b) && hilbert_cell(0, b) == Cell{0, 0} &&
                    before == Cell{(1 << b) - 1, 0};
    }
    checks.report(
        "Hilbert: every cell once, only steps to a neighbour, from bottom left to bottom right (up to 256 × 256)",
        neighbours && all_once && inverse);
    checks.report(
        "the red square: 5 ranges on Z-order, 3 on Hilbert",
        key_ranges(z_key, {2, 1}, 3, 3, 3).size() == 5 && key_ranges(hilbert_key, {2, 1}, 3, 3, 3).size() == 3);

    // The average number of ranges, once with the formula of the proof and once by trying every place.
    bool averages = true;
    for (const int side : {2, 3, 5, 8}) {
        double z = 0, h = 0;
        const int places = 32 - side + 1;
        for (int x = 0; x < places; ++x)
            for (int y = 0; y < places; ++y) {
                z += static_cast<double>(key_ranges(z_key, {x, y}, side, side, 5).size());
                h += static_cast<double>(key_ranges(hilbert_key, {x, y}, side, side, 5).size());
            }
        averages &= near(z / places / places, average_ranges(z_cell, side, 5)) &&
                    near(h / places / places, average_ranges(hilbert_cell, side, 5));
    }
    const double z16 = average_ranges(z_cell, 16, 8), h16 = average_ranges(hilbert_cell, 16, 8);
    checks.report("counting where the curve comes in = counting the ranges at every place", averages);
    checks.report("a 16 × 16 square on 256 × 256 cells: about q on Hilbert, almost 2q on Z-order",
                  near(h16, 16, 0.2) && z16 > 28 && z16 < 32, f("{:.1f} and {:.1f}", h16, z16));
    int cut = 0;  // places of a 7 × 7 square whose border separates two neighbouring cells in the middle of the map
    for (int x = 0; x < 60; ++x)
        for (int y = 0; y < 60; ++y)
            cut += (x <= 30 && 30 < x + 7 && y <= 30 && 30 < y + 7) != (x <= 31 && 31 < x + 7 && y <= 30 && 30 < y + 7);
    checks.report("the border of a q × q square cuts one step in 2q places", cut == 14);
    bool jumps = true;
    for (int a = 0; a <= 7; ++a)
        for (int b = 0; b <= 7; ++b) {
            int places = 0;
            const auto holds = [](int x, int y, int cx, int cy) {
                return x <= cx && cx < x + 7 && y <= cy && cy < y + 7;
            };
            for (int x = 0; x < 60; ++x)
                for (int y = 0; y < 60; ++y) places += holds(x, y, 30, 30) != holds(x, y, 30 + a, 30 + b);
            jumps &= places == 2 * 7 * (a + b) - 2 * a * b;
        }
    checks.report("a jump over a columns and b rows is cut in 2q(a + b) − 2ab places", jumps);
    checks.report("one step in the list can be a jump over the whole map: 31 and 32 are (7, 3) and (0, 4)",
                  z_cell(31, 3) == Cell{7, 3} && z_cell(32, 3) == Cell{0, 4});
    std::map<int, double> steps;
    double total = 0;
    const i64 count = (i64{1} << 20) - 1;
    for (i64 key = 0; key < count; ++key) {
        const Cell a = z_cell(key, 10), b = z_cell(key + 1, 10);
        const int d = std::abs(a.x - b.x) + std::abs(a.y - b.y);
        steps[d] += 1.0 / static_cast<double>(count);
        total += static_cast<double>(d) / static_cast<double>(count);
    }
    checks.report("Z-order steps: half are 1 long, 1/4 + 1/8 are 2, 1/16 + 1/32 are 4; the average is 2",
                  near(steps[1], 0.5, 1e-3) && near(steps[2], 0.375, 1e-3) && near(steps[4], 0.09375, 1e-3) &&
                      near(total, 2, 3e-3),
                  f("average {:.3f}", total));

    bool last_bits = true;
    for (i64 key = 0; key < 4095; ++key) {
        const Cell a = z_cell(key, 6), b = z_cell(key + 1, 6);
        last_bits &= (key % 2 != 0 || b == Cell{a.x + 1, a.y}) && (key % 4 != 1 || b == Cell{a.x - 1, a.y + 1});
    }
    checks.report("a number that ends in 0: the next cell is on the right; in 01: one up and one to the left",
                  last_bits);

    const City paris = city("Paris");
    std::string first;
    for (const Halving& h : halve_the_map(paris.lat, paris.lng, 5)) first += h.bit ? '1' : '0';
    checks.report("Paris: 11010 = 26 = u, and the geohash u09tvw",
                  first == "11010" && geohash(paris.lat, paris.lng, 6) == "u09tvw");
    checks.report("the published example u4pruydqqvj", geohash(57.64911, 10.40744, 11) == "u4pruydqqvj");
    const City west{"", 51.4779, -0.00001}, east{"", 51.4779, 0.00001};
    checks.report("Greenwich: gcpuzgrb and u10hb520 are 1.4 m apart",
                  geohash(west.lat, west.lng, 8) == "gcpuzgrb" && geohash(east.lat, east.lng, 8) == "u10hb520" &&
                      near(1000 * great_circle_km(west, east), 1.4, 0.05));

    const std::vector<Vec2> shops = three_towns();
    i64 fullest = 0, empty = 0, most = 0, together = 0;
    for (const Box& b : equal_squares(12)) {
        fullest = std::max(fullest, points_in(shops, b));
        empty += points_in(shops, b) == 0;
    }
    const std::vector<Box> leaves = quadtree(shops, {0, 0, 100, 100}, 16);
    for (const Box& b : leaves) {
        most = std::max(most, points_in(shops, b));
        together += points_in(shops, b);
    }
    checks.report(
        "900 points: a cell with 160 and 44 empty ones in the grid, at most 16 in the smaller quadtree",
        shops.size() == 900 && fullest == 160 && empty == 44 && most <= 16 && together == 900 && leaves.size() < 144,
        f("{} leaves", leaves.size()));

    // A table sorted by the mixed bits of some columns and cut into files. How many files can hold a
    // given value of one column, that is, for how many does it lie between the smallest and the largest?
    Generator rng(4);
    const auto files_read = [&](std::size_t columns, int files, int bits_each, int rows_per_file) {
        std::vector<std::pair<i64, std::array<i64, 4>>> rows;
        for (int i = 0; i < files * rows_per_file; ++i) {
            std::array<i64, 4> v{};
            for (std::size_t c = 0; c < columns; ++c) v[c] = rng.integers(0, i64{1} << bits_each);
            i64 key = 0;
            for (int b = bits_each - 1; b >= 0; --b)
                for (std::size_t c = columns; c-- > 0;) key = key << 1 | (v[c] >> b & 1);
            rows.push_back({key, v});
        }
        std::sort(rows.begin(), rows.end());
        std::vector<double> read(columns, 0);
        for (std::size_t c = 0; c < columns; ++c)
            for (int k = 0; k < files; ++k) {
                const auto from = rows.begin() + static_cast<std::ptrdiff_t>(k) * rows_per_file;
                const auto [lo, hi] =
                    std::minmax_element(from, from + rows_per_file,
                                        [&](const auto& x, const auto& y) { return x.second[c] < y.second[c]; });
                read[c] +=
                    static_cast<double>(hi->second[c] - lo->second[c] + 1) / static_cast<double>(i64{1} << bits_each);
            }
        return read;
    };
    const auto two = files_read(2, 3000, 12, 1000);
    checks.report("a filter on one of two mixed columns: √3,000 = 55 files at best, 114 and 78 in the simulation",
                  near(std::sqrt(3000.0), 55, 0.5) && near(two[0], 114, 2) && near(two[1], 78, 2),
                  f("{:.0f} and {:.0f}", two[0], two[1]));
    const auto four = files_read(4, 10000, 7, 60);
    checks.report("four mixed columns: 1,000 of 10,000 files at best, up to about twice as many in the simulation",
                  near(std::pow(10000, 0.75), 1000, 1e-6) && four[0] > 1000 && four[0] < 2100, f("{:.0f}", four[0]));
    checks.report("rows of 1 m: a square of 1 km is 1,000 ranges",
                  key_ranges(row_key, {37, 21}, 100, 100, 8).size() == 100);
    checks.report("your turn: 27, 26 and 15, and 16 is the cell (4, 0); careful: 3 and 6",
                  z_key({5, 3}, 3) == 27 && z_key({4, 3}, 3) == 26 && z_key({3, 3}, 3) == 15 &&
                      z_cell(16, 3) == Cell{4, 0} && z_key({1, 1}, 2) == 3 && z_key({2, 1}, 2) == 6);
}

// ---------------------------------------------------------------- lesson 5

/// Is p inside? The second way: turn around while you look at a point that walks along the border. If
/// you are inside, you make a full turn.
bool inside_by_turning(const Polygon& zone, Vec2 p) {
    double turn = 0;
    for (std::size_t i = 0; i < zone.size(); ++i) {
        const Vec2 a = zone[i] - p, b = zone[(i + 1) % zone.size()] - p;
        turn += std::atan2(a.x * b.y - a.y * b.x, dot(a, b));
    }
    return std::abs(turn) > PI;
}
/// The loop as it is printed in the README.
bool inside_loop(const Polygon& zone, double px, double py) {
    const std::size_t n = zone.size();
    std::vector<double> x, y;
    for (const Vec2 v : zone) {
        x.push_back(v.x);
        y.push_back(v.y);
    }
    bool inside = false;
    for (std::size_t i = 0, j = n - 1; i < n; j = i++)
        if ((y[i] > py) != (y[j] > py) && px < x[i] + (py - y[i]) / (y[j] - y[i]) * (x[j] - x[i])) inside = !inside;
    return inside;
}

void shapes(Checks& checks) {
    checks.section("5. Shapes: boxes, polygons and hexagons");
    const Polygon zone = {{0, 0}, {6, 0}, {6, 2}, {2, 2}, {2, 5}, {0, 5}};
    checks.report("the L-shaped zone: A crosses 1 border, B 0, D 2; C is outside the box",
                  crossings(zone, {1, 4}) == 1 && crossings(zone, {4, 3}) == 0 && crossings(zone, {-1, 0.8}) == 2 &&
                      !inside(Box{0, 0, 6, 5}, {7, 1.75}));
    Generator rng(5);
    bool agree = true;
    for (int z = 0; z < 200; ++z) {
        Polygon star;  // corners in all directions at random distances: a star without crossing edges
        const int corners = static_cast<int>(rng.integers(3, 12));
        for (int k = 0; k < corners; ++k) star.push_back(at_angle(2 * PI * k / corners, rng.uniform(1, 6)));
        for (int i = 0; i < 200; ++i) {
            const Vec2 p = random_point(rng, -7, 7);
            agree &= inside(star, p) == inside_by_turning(star, p) && inside(star, p) == inside_loop(star, p.x, p.y);
        }
    }
    for (int i = 0; i < 5000; ++i) {
        const Vec2 p = random_point(rng, -1, 7);
        agree &= inside(zone, p) ==
                 ((p.x > 0 && p.x < 6 && p.y > 0 && p.y < 2) || (p.x > 0 && p.x < 2 && p.y > 0 && p.y < 5));
    }
    checks.report("counting crossings = turning around once (45,000 random points, 201 zones)", agree);
    const Polygon tent = {{0, 0}, {2, 0}, {1, 1}}, notch = {{0, 0}, {4, 0}, {4, 3}, {2, 1}, {0, 3}};
    checks.report("a walk exactly through corners is counted correctly",
                  inside(zone, {1, 2}) && !inside(zone, {-1, 2}) && !inside(zone, {-1, 5}) && !inside(zone, {3, 5}));
    checks.report("a corner that touches the walk from below counts 0 times, from above 2 times",
                  crossings(tent, {-1, 1}) == 0 && crossings(notch, {1, 1}) == 3 && inside(notch, {1, 1}));

    const Box box{0, 0, 6, 5};
    bool nearest = true;
    for (int i = 0; i < 200; ++i) {
        const Vec2 p = random_point(rng, -6, 12);
        double least = 1e9;
        for (int a = 0; a <= 60; ++a)
            for (int b = 0; b <= 50; ++b) least = std::min(least, length(p - Vec2{a / 10.0, b / 10.0}));
        nearest &= least >= distance(box, p) - 1e-12 && least < distance(box, p) + 0.08;
    }
    checks.report("distance to a box: 5 from (9, 9), and never more than any of its points is away",
                  near(distance(box, {9, 9}), 5) && nearest);

    bool covered = true;
    for (int i = 0; i < 20000; ++i) {
        const double r = rng.uniform(0.1, 1);
        const Vec2 you = random_point(rng, 0, 1),
                   p = you + at_angle(rng.uniform(0, 2 * PI), r * std::sqrt(rng.random()));
        covered &= inside(Box{-1, -1, 2, 2}, p);
    }
    checks.report("3 × 3 cells contain the circle if a cell is at least r wide and high", covered);
    checks.report("the price: 2.9 times the area, and 5.6 times in Paris with r = 500 m",
                  near(9 / PI, 2.9, 0.05) && near(9 * 805 * 611 / (PI * 500 * 500), 5.6, 0.05));
    Polygon disc;
    for (int k = 0; k < 10000; ++k) disc.push_back(at_angle(2 * PI * k / 10000, 3));
    checks.report("the area of a circle is πr²", near(area(disc), PI * 9, 1e-4));
    checks.report("2 km around you: 25,000 places in the city, 13 in the country",
                  near(PI * 4 * 2000, 25000, 200) && near(PI * 4, 13, 0.5));

    bool only_three = true;
    for (int n = 3; n <= 1000; ++n) {
        const double angle = 180.0 - 360.0 / n, fit = 360 / angle;
        only_three &= near(fit, std::round(fit), 1e-9) == (n == 3 || n == 4 || n == 6);
    }
    checks.report("only triangles, squares and hexagons fill 360° around a corner; three pentagons make 324°",
                  only_three && near(3 * 108, 324) && near(180 - 360 / 5.0, 108));
    const auto regular = [](int n) {  // a regular shape with side 1
        Polygon p = {{0, 0}};
        for (int k = 0; k < n - 1; ++k) p.push_back(p.back() + at_angle(2 * PI * k / n));
        return p;
    };
    checks.report("a hexagon has the area 2.6 s²; for the area 1 its border is 3.72, a square has 4, a triangle 4.56",
                  near(area(regular(6)), 2.6, 5e-3) && near(6 / std::sqrt(area(regular(6))), 3.72, 5e-3) &&
                      near(4 / std::sqrt(area(regular(4))), 4) && near(3 / std::sqrt(area(regular(3))), 4.56, 5e-3));

    // Hexagons with side 1: the centres are √3 apart. Count the cells that k steps can reach.
    const Vec2 right{std::sqrt(3.0), 0}, up = at_angle(radians(60), std::sqrt(3.0));
    checks.report("the six neighbours of a hexagon are all √3 sides away",
                  near(length(right), std::sqrt(3.0)) && near(length(up), std::sqrt(3.0)) &&
                      near(length(up - right), std::sqrt(3.0)));
    std::set<std::pair<int, int>> reached = {{0, 0}};
    bool rings = true;
    for (int k = 1; k <= 12; ++k) {
        std::set<std::pair<int, int>> next = reached;
        for (const auto& [i, j] : reached)
            for (const auto& [di, dj] :
                 std::vector<std::pair<int, int>>{{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, -1}, {-1, 1}})
                next.insert({i + di, j + dj});
        rings &= static_cast<int>(next.size()) == 1 + 3 * k * (k + 1) &&
                 next.size() - reached.size() == static_cast<std::size_t>(6 * k);
        reached = next;
    }
    checks.report("k steps from cell to cell reach 1 + 3k(k + 1) hexagons: 7, 19, 37, ...", rings);

    // Random steps of 40 m on squares of 500 m, and on hexagons with the same area.
    const double side = 500 / std::sqrt(area(regular(6)));
    const auto hexagon_of = [&](Vec2 p) {  // the closest centre of the hexagon grid
        const double j = std::round(p.y / (side * up.y)), i = std::round((p.x - j * side * up.x) / (side * right.x));
        std::pair<double, double> best;
        double least = 1e18;
        for (int a = -1; a <= 1; ++a)
            for (int b = -1; b <= 1; ++b) {
                const Vec2 centre = side * ((i + a) * right + (j + b) * up);
                if (length(p - centre) < least) {
                    least = length(p - centre);
                    best = {i + a, j + b};
                }
            }
        return best;
    };
    double squares = 0, walls = 0, hexagon_walls = 0;
    const int steps = 400000;
    for (int i = 0; i < steps; ++i) {
        const Vec2 a = random_point(rng, 0, 50000), b = a + at_angle(rng.uniform(0, 2 * PI), 40);
        const bool x = std::floor(a.x / 500) != std::floor(b.x / 500),
                   y = std::floor(a.y / 500) != std::floor(b.y / 500);
        walls += (static_cast<double>(x) + static_cast<double>(y)) / steps;
        squares += static_cast<double>(x || y) / steps;
        if (i % 4 != 0) continue;
        for (int part = 0; part < 20; ++part)
            hexagon_walls += static_cast<double>(hexagon_of(a + (part / 20.0) * (b - a)) !=
                                                 hexagon_of(a + ((part + 1) / 20.0) * (b - a))) /
                             (steps / 4);
    }
    checks.report("steps of 40 m cross 2/π · 40 · 2/500 = 0.10 borders of 500 m squares",
                  near(2 / PI * 40 * 2 / 500, 0.102, 5e-4) && near(walls, 0.102, 0.002), f("simulated {:.4f}", walls));
    checks.report("steps over a corner: 0.2 percentage points fewer cell changes", near(walls - squares, 0.002, 4e-4),
                  f("{:.4f}", squares));
    checks.report("borders of hexagons with the same area: 7% fewer crossings",
                  near(6 / std::sqrt(area(regular(6))) / 4, 0.93, 1e-3) && near(hexagon_walls / walls, 0.93, 0.015),
                  f("simulated {:.3f} of the squares", hexagon_walls / walls));

    const auto euler = [](double pentagons, double hexagons_) {
        return (5 * pentagons + 6 * hexagons_) / 3 - (5 * pentagons + 6 * hexagons_) / 2 + pentagons + hexagons_;
    };
    bool twelve = true;
    for (int p = 0; p <= 40; ++p)
        for (int h = 0; h <= 200; ++h) twelve &= near(euler(p, h), 2) == (p == 12);
    checks.report(
        "Euler: cube 8 − 12 + 6 = 2; with three cells per corner it is 2 only for 12 pentagons (football: 60 − 90 + "
        "32)",
        8 - 12 + 6 == 2 && twelve && near((5 * 12 + 6 * 20) / 3.0, 60) && near((5 * 12 + 6 * 20) / 2.0, 90));
    checks.report("your turn: (3, 1) crosses one border to each side; 37 hexagons; 63 km²",
                  crossings(zone, {3, 1}) == 1 &&
                      crossings({{0, 0}, {-6, 0}, {-6, 2}, {-2, 2}, {-2, 5}, {0, 5}}, {-3, 1}) == 1 &&
                      1 + 3 * 3 * 4 == 37 && near(30 * 2 + PI, 63, 0.2));
}

// ---------------------------------------------------------------- lesson 6

void neighbours(Checks& checks) {
    checks.section("6. Nearest neighbours");
    const Points one = {{1, 2}, {1, 4}, {2, 4}, {4, 2}}, two = {{6, 3}, {8, 1}, {8, 5}, {10, 3}};
    const List q = {4.5, 4};
    const auto centre = [](const Points& p) {
        List c = {0, 0};
        for (const List& v : p) {
            c[0] += v[0] / static_cast<double>(p.size());
            c[1] += v[1] / static_cast<double>(p.size());
        }
        return c;
    };
    checks.report("the centres (2, 3) and (8, 3) are the averages of the groups",
                  centre(one) == List{2, 3} && centre(two) == List{8, 3});
    checks.report("squared distances 7.25 and 13.25 to the centres, 4.25 and 3.25 to the best points",
                  near(squared_distance(q, {2, 3}), 7.25) && near(squared_distance(q, {8, 3}), 13.25) &&
                      near(squared_distance(q, one[closest(one, q)]), 4.25) &&
                      near(squared_distance(q, two[closest(two, q)]), 3.25));
    checks.report(
        "the border is the line x = 5",
        near((73 - 13) / 12.0, 5) && near(squared_distance({5, -7.5}, {2, 3}), squared_distance({5, -7.5}, {8, 3})));
    const double compared = 10000 + 10 * 100e6 / 10000;
    checks.report("100 million vectors: 307 GB, 10 of 10,000 lists are 110,000 comparisons, 99.9% less",
                  near(100e6 * 768 * 4 / 1e9, 307, 0.5) && near(307 / 100.0, 3, 0.1) && near(compared, 110000) &&
                      near(1 - compared / 100e6, 0.999, 2e-4));

    Generator rng(6);
    bool finds = true, straight = true;
    for (int round = 0; round < 40; ++round) {
        std::vector<Vec2> sites;
        for (int i = 0; i < 60; ++i) sites.push_back(random_point(rng, 0, 10));
        std::vector<std::vector<std::size_t>> links;
        for (std::size_t i = 0; i < sites.size(); ++i) {
            const VoronoiCell cell = voronoi_cell(sites, i, {0, 0, 10, 10});
            links.push_back(cell.neighbours);
            for (const Vec2 corner : cell.border)
                for (const Vec2 s : sites) straight &= length(corner - sites[i]) <= length(corner - s) + 1e-9;
        }
        for (int t = 0; t < 50; ++t) {
            const Vec2 goal = random_point(rng, 0, 10);
            const std::vector<std::size_t> path = walk(sites, links, static_cast<std::size_t>(rng.integers(60)), goal);
            for (const Vec2 s : sites) finds &= length(sites[path.back()] - goal) <= length(s - goal);
        }
    }
    checks.report("all corners of a Voronoi cell are at least as close to its centre as to any other (2,400 cells)",
                  straight);
    checks.report("walking along Voronoi neighbours always ends at the closest centre (2,000 walks)", finds);
    // With only the two closest points as links, the walk can get stuck.
    int stuck = 0;
    for (int t = 0; t < 300; ++t) {
        std::vector<Vec2> sites;
        for (int i = 0; i < 60; ++i) sites.push_back(random_point(rng, 0, 10));
        std::vector<std::vector<std::size_t>> links;
        for (std::size_t i = 0; i < sites.size(); ++i) {
            std::vector<std::pair<double, std::size_t>> d;
            for (std::size_t j = 0; j < sites.size(); ++j)
                if (j != i) d.push_back({length(sites[i] - sites[j]), j});
            std::sort(d.begin(), d.end());
            links.push_back({d[0].second, d[1].second, d[2].second});
        }
        const Vec2 goal = random_point(rng, 0, 10);
        const Vec2 end = sites[walk(sites, links, 0, goal).back()];
        for (const Vec2 s : sites)
            if (length(s - goal) < length(end - goal)) {
                ++stuck;
                break;
            }
    }
    checks.report("with only 3 links per point the walk often gets stuck", stuck > 100, f("{} of 300", stuck));

    bool falls = true, ends = true;
    for (int round = 0; round < 50; ++round) {
        Points points;
        for (int i = 0; i < 80; ++i) points.push_back(rng.uniform(0, 10, 3));
        Groups g = assign(points, Points(points.begin(), points.begin() + 6));
        int turns = 0;
        while (true) {
            const Groups next = assign(points, average_of_each(points, g));
            falls &= next.total <= g.total + 1e-9;
            const bool settled = next.owner == g.owner;
            g = next;
            if (settled || ++turns > 200) break;
        }
        ends &= turns <= 200;
    }
    checks.report("k-means: the total never goes up, and the process stops (50 random clouds)", falls && ends);
    const Points four = {{0, 0}, {0, 1}, {10, 0}, {10, 1}};
    const Groups bad = k_means(four, {{5, 0}, {5, 1}}), good = k_means(four, {{0, 0}, {10, 0}});
    checks.report("four points: stuck at 100 with one start, 1 with another",
                  near(bad.total, 100) && bad.centres == Points{{5, 0}, {5, 1}} && near(good.total, 1));

    checks.report("4,096 bytes become 64, with 16,384 typical pieces",
                  1024 * 4 == 4096 && 1024 / 16 == 64 && 64 * 256 == 16384);
    const Quantised v = quantised_example();
    double split = 0, table = 0;
    List moved;
    for (std::size_t m = 0; m < 4; ++m) {
        split += squared_distance(v.part(v.stored, m), v.part(v.query, m));
        table += squared_distance(v.typical[m][v.codes[m]], v.part(v.query, m));
        for (const double x : v.typical[m][v.codes[m]]) moved.push_back(x);
    }
    checks.report("a squared distance splits exactly into the pieces",
                  near(split, squared_distance(v.stored, v.query)));
    checks.report("the picture: 74.9 from the table (= the distance to the moved vector), 78.1 exactly",
                  near(table, 74.9, 0.05) && near(split, 78.1, 0.05) && near(table, squared_distance(moved, v.query)),
                  f("{:.2f} and {:.2f}", table, split));

    // Rings on a grid with cells of side 1: the rule finds the nearest, "found one" does not always.
    bool rule = true;
    int too_early = 0;
    for (int t = 0; t < 2000; ++t) {
        std::vector<Vec2> drivers;
        for (int i = 0; i < 25; ++i) drivers.push_back(random_point(rng, -6, 6));
        const Vec2 you = random_point(rng, 0, 1);
        double truth = 1e9;
        for (const Vec2 d : drivers) truth = std::min(truth, length(d - you));
        double best = 1e9;
        bool found = false;
        for (int ring = 0; ring < 14; ++ring) {
            for (const Vec2 d : drivers)
                if (std::max(std::abs(std::floor(d.x)), std::abs(std::floor(d.y))) == ring)
                    best = std::min(best, length(d - you));
            if (!found && best < 1e9) {
                found = true;
                too_early += best > truth + 1e-12;
            }
            const double edge = std::min({you.x, you.y, 1 - you.x, 1 - you.y}) + ring;
            if (best <= edge) break;
        }
        rule &= near(best, truth);
    }
    checks.report("rings: the stopping rule always finds the nearest (2,000 random grids)", rule);
    checks.report("stopping at the first ring with a driver is wrong now and then", too_early > 50,
                  f("{} of 2,000", too_early));

    // The links of a search graph. A point is left out if a kept neighbour is at least alpha times closer to it.
    Points cloud;
    for (int i = 0; i < 600; ++i) cloud.push_back(rng.standard_normal(6));
    const auto graph = [&](double alpha) {
        std::vector<std::vector<std::size_t>> kept(cloud.size());
        for (std::size_t i = 0; i < cloud.size(); ++i) {
            std::vector<std::pair<double, std::size_t>> others;
            for (std::size_t x = 0; x < cloud.size(); ++x)
                if (x != i) others.push_back({squared_distance(cloud[i], cloud[x]), x});
            std::sort(others.begin(), others.end());
            for (const auto& [far, x] : others)
                if (std::none_of(kept[i].begin(), kept[i].end(), [&, far = far, x = x](std::size_t y) {
                        return alpha * alpha * squared_distance(cloud[y], cloud[x]) <= far;
                    }))
                    kept[i].push_back(x);
        }
        return kept;
    };
    bool arrives = true;
    const auto measure =
        [&](const std::vector<std::vector<std::size_t>>& kept) {  // links per point, their length, steps of a walk
            double count = 0, way = 0, steps = 0;
            for (std::size_t i = 0; i < kept.size(); ++i)
                for (const std::size_t x : kept[i]) {
                    ++count;
                    way += std::sqrt(squared_distance(cloud[i], cloud[x]));
                }
            for (std::size_t from = 0; from < cloud.size(); ++from) {
                const List& goal = cloud[(from * 7 + 3) % cloud.size()];
                std::size_t at = from;
                for (double d = squared_distance(cloud[at], goal); d > 0; ++steps) {
                    for (const std::size_t x : kept[at])
                        if (squared_distance(cloud[x], goal) < squared_distance(cloud[at], goal)) at = x;
                    const double next = squared_distance(cloud[at], goal);
                    if (next >= d) {
                        arrives = false;
                        break;
                    }
                    d = next;
                }
            }
            const double n = static_cast<double>(cloud.size());
            return std::array<double, 3>{count / n, way / count, steps / n};
        };
    const auto strict = measure(graph(1.0)), weak = measure(graph(1.3));
    checks.report("a link rule with α = 1.3 keeps more and longer links than α = 1, and a walk needs fewer steps",
                  arrives && weak[0] > strict[0] && weak[1] > strict[1] && weak[2] < strict[2],
                  f("{:.0f} → {:.0f} links, length {:.1f} → {:.1f}, {:.1f} → {:.1f} steps", strict[0], weak[0],
                    strict[1], weak[1], strict[2], weak[2]));

    // The k-d tree: always right, and no box too many.
    bool exact = true, only_touched = true;
    std::vector<double> share;
    for (const std::size_t dims : {std::size_t{2}, std::size_t{4}, std::size_t{8}, std::size_t{16}, std::size_t{32}}) {
        Points points;
        for (int i = 0; i < 10000; ++i) points.push_back(rng.standard_normal(dims));
        const Tree tree = k_d_tree(points, 8);
        double measured = 0;
        for (int t = 0; t < 60; ++t) {
            const List goal = rng.standard_normal(dims);
            const Found found = nearest_in(tree, points, goal);
            exact &= found.best == closest(points, goal);
            measured += static_cast<double>(found.compared) / 60 / 10000;
            std::size_t touched = 0;
            const std::function<void(const Tree&)> count = [&](const Tree& box) {
                touched += box.halves.empty() && squared_distance(box, goal) <= found.squared;
                for (const Tree& half : box.halves) count(half);
            };
            count(tree);
            only_touched &= touched == found.opened.size();
        }
        share.push_back(100 * measured);
    }
    checks.report(
        "the k-d tree always finds the nearest (300 searches), and opens exactly the boxes that the circle touches",
        exact && only_touched);
    checks.report("measured points for 2, 4, 8, 16, 32 numbers: 0.1%, 0.5%, 6%, 67%, 100%",
                  near(share[0], 0.1, 0.05) && near(share[1], 0.5, 0.15) && near(share[2], 6, 1.5) &&
                      near(share[3], 67, 6) && share[4] > 99.5,
                  f("{:.2f}, {:.2f}, {:.1f}, {:.1f}, {:.1f}", share[0], share[1], share[2], share[3], share[4]));
    const Points all = cafes();
    const Tree map = tree_of_cafes(all);
    std::vector<std::size_t> per_box;
    const std::function<void(const Tree&)> visit = [&](const Tree& box) {
        if (box.halves.empty()) per_box.push_back(box.points.size());
        for (const Tree& half : box.halves) visit(half);
    };
    visit(map);
    checks.report("the picture: 128 cafés in 32 boxes with 4 cafés each", per_box == std::vector<std::size_t>(32, 4));
    checks.report("from the right side of your cell, a corner of ring 1 is 2.49 away and ring 3 only 2.01",
                  near(length(Vec2{0.99, 0.5} - Vec2{-1, 2}), 2.49, 5e-3) && near(3 - 0.99, 2.01));
    const Points line = {{1}, {2}, {3}, {10}, {11}, {12}};
    const Points first = average_of_each(line, assign(line, {{1}, {2}}));
    checks.report("your turn: the centres 1, 2 move to 1, 7.6 and then to 2, 11; 32 GB of codes",
                  near(first[0][0], 1) && near(first[1][0], 7.6) &&
                      k_means(line, {{1}, {2}}).centres == Points{{2}, {11}} && near(1e9 * 32 / 1e9, 32));
}

// ---------------------------------------------------------------- practice

void practice(Checks& checks) {
    checks.section("7. Common mistakes, mixed practice, interview check");
    checks.report("1: 55.6 km per degree at 60°", near(111.2 * deg_cos(60), 55.6));
    checks.report("2: the cell (6, 1) has the number 22", z_key({6, 1}, 3) == 22 && 0b010110 == 22);
    checks.report("3: 250,000 updates per second, 25,000 with a new cell",
                  1000000 / 4 == 250000 && near(250000 * 2 / PI * 40 * 2 / 500, 25000, 500));
    checks.report("4: 0.0001155 radians and 54,400 positions",
                  near(std::pow(10000, -126 / 128.0), 0.0001155, 5e-8) && near(2 * PI / 0.0001155, 54400, 50));
    Generator rng(7);
    int hits = 0;
    for (int i = 0; i < 1000000; ++i) hits += length(random_point(rng, -1, 1)) < 1;
    checks.report("5: π/4 = 0.785, and a simulation gives π",
                  near(PI / 4, 0.785, 5e-4) && near(4 * hits / 1e6, PI, 0.01), f("{:.3f}", 4 * hits / 1e6));
    checks.report("6: 1.26 km in the city, 13.8 km in the village",
                  near(std::sqrt(60 / (PI * 12)), 1.26, 5e-3) && near(std::sqrt(60 / (PI * 0.1)), 13.8, 0.05));
    checks.report("7: the 3 × 3 block has 216 km², 69 times too much",
                  near(9 * 4.9 * 4.9, 216, 0.5) && near(216 / PI, 69, 0.5) &&
                      near(EQUATOR_KM / std::pow(2, 13), 4.9, 0.05) && near(EQUATOR_KM / std::pow(2, 16), 0.61, 5e-3));
    checks.report("8: 0.2° or 22 km apart, not 40,000 km", near(shorter_way(-179.9 - 179.9), 0.2) &&
                                                               near(0.2 * KM_PER_DEGREE, 22, 0.5) &&
                                                               near(359.8 * KM_PER_DEGREE, 40000, 100));
    checks.report("9: the corner is 5.4 away", near(std::hypot(3, 4.5), 5.4, 0.05));
}

}  // namespace

int main() {
    Checks checks("Geometry");
    angles(checks);
    rotations(checks);
    distances(checks);
    curves(checks);
    shapes(checks);
    neighbours(checks);
    practice(checks);
    return checks.finish();
}
