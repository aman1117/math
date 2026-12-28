#pragma once
/// @file
/// The formulas of this module as small C++ functions, in the order of the lessons: turning points,
/// distances on the globe, keys for the cells of a map, boxes and polygons, groups of points. All
/// programs here use them, and geometry_check.cpp gets every result in a second way.

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/fmt.hpp"
#include "common/text.hpp"

namespace geometry {

using namespace lab;

// ---------------------------------------------------------------- 1. and 2. angles and turns

constexpr double PI = std::numbers::pi;
constexpr double radians(double degrees) { return degrees * PI / 180; }
constexpr double degrees(double radians) { return radians * 180 / PI; }

struct Vec2 {
    double x = 0, y = 0;
};
inline Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(double c, Vec2 a) { return {c * a.x, c * a.y}; }
inline double dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline double length(Vec2 a) { return std::hypot(a.x, a.y); }

/// From polar coordinates to x and y: go `radius` in the direction `angle` (radians, 0 = right).
inline Vec2 at_angle(double angle, double radius = 1) { return {radius * std::cos(angle), radius * std::sin(angle)}; }

/// Turn a point around (0, 0). Counter-clockwise, if y points up.
inline Vec2 turned(Vec2 p, double angle) {
    const double c = std::cos(angle), s = std::sin(angle);
    return {p.x * c - p.y * s, p.x * s + p.y * c};
}

// ---------------------------------------------------------------- 3. places on the globe

constexpr double EARTH_KM = 6371.0088;                 // mean radius; the real Earth is slightly flattened
constexpr double EQUATOR_KM = 40075.017;               // once around the equator
constexpr double KM_PER_DEGREE = EARTH_KM * PI / 180;  // one degree of latitude: 111.2 km

struct City {
    std::string name;
    double lat = 0, lng = 0;  // degrees; south and west are negative
};
/// City centres with the coordinates that Wikipedia gives.
inline const std::vector<City>& cities() {
    static const std::vector<City> list = {
        {"Amsterdam", 52.3728, 4.8936},  {"Bengaluru", 12.9789, 77.5917},       {"Berlin", 52.5200, 13.4050},
        {"Cairo", 30.0444, 31.2358},     {"Cape Town", -33.9253, 18.4239},      {"Helsinki", 60.1708, 24.9375},
        {"London", 51.5072, -0.1275},    {"Los Angeles", 34.0500, -118.2500},   {"Mumbai", 19.0761, 72.8775},
        {"Nairobi", -1.2864, 36.8172},   {"New Delhi", 28.6139, 77.2089},       {"New York", 40.7128, -74.0061},
        {"Paris", 48.8567, 2.3522},      {"Quito", -0.2200, -78.5125},          {"Reykjavik", 64.1458, -21.9425},
        {"Rome", 41.8933, 12.4828},      {"San Francisco", 37.7775, -122.4164}, {"Sao Paulo", -23.5500, -46.6333},
        {"Singapore", 1.2833, 103.8333}, {"Sydney", -33.8678, 151.2100},        {"Tokyo", 35.6897, 139.6922},
        {"Tromso", 69.6517, 18.9556},    {"Vancouver", 49.2608, -123.1139}};
    return list;
}
inline const City& city(const std::string& name) {
    std::vector<std::string> names;
    for (const City& c : cities()) {
        if (lower(c.name) == lower(name)) return c;
        names.push_back(c.name);
    }
    throw std::invalid_argument("I don't know \"" + name + "\". I know: " + join(names, ", "));
}

/// A difference of longitudes, brought into -180..180: the shorter way around.
inline double shorter_way(double dlng) { return floormod(dlng + 180, 360.0) - 180; }

/// Pythagoras with degrees turned into kilometres. Good for up to a few hundred km, but not close to a pole.
inline double flat_km(const City& a, const City& b) {
    const double north = b.lat - a.lat, east = shorter_way(b.lng - a.lng) * std::cos(radians((a.lat + b.lat) / 2));
    return KM_PER_DEGREE * std::hypot(north, east);
}

/// sin²(δ/2) for the angle δ between two places, seen from the centre of the Earth.
inline double haversine(const City& a, const City& b) {
    const double p = std::sin(radians(b.lat - a.lat) / 2), l = std::sin(radians(b.lng - a.lng) / 2);
    return p * p + std::cos(radians(a.lat)) * std::cos(radians(b.lat)) * l * l;
}
/// The shortest way along the surface, for any two places.
inline double great_circle_km(const City& a, const City& b) {
    return 2 * EARTH_KM * std::asin(std::min(1.0, std::sqrt(haversine(a, b))));
}

// ---------------------------------------------------------------- 4. one key for a cell of a map

/// A cell of a map with 2^bits columns and 2^bits rows. (0, 0) is the bottom left corner.
struct Cell {
    int x = 0, y = 0;
    friend bool operator==(const Cell&, const Cell&) = default;
};
using Curve = i64 (*)(Cell c, int bits);

inline i64 row_key(Cell c, int bits) { return (static_cast<i64>(c.y) << bits) + c.x; }

/// Z-order (Morton): the bits of y and x in turn, y first.
inline i64 z_key(Cell c, int bits) {
    i64 key = 0;
    for (int b = bits - 1; b >= 0; --b) key = key << 2 | (c.y >> b & 1) << 1 | (c.x >> b & 1);
    return key;
}

inline Cell z_cell(i64 key, int bits) {
    Cell c;
    for (int b = 0; b < bits; ++b) {
        c.x |= static_cast<int>(key >> (2 * b) & 1) << b;
        c.y |= static_cast<int>(key >> (2 * b + 1) & 1) << b;
    }
    return c;
}

/// The Hilbert curve, straight from its construction: four smaller curves, bottom left, top left, top
/// right, bottom right. The first and the last are mirrored, so that each ends next to the next start.
inline Cell hilbert_cell(i64 key, int bits) {
    if (bits == 0) return {0, 0};
    const int h = 1 << (bits - 1);                // the side of a quarter
    const i64 keys = i64{1} << (2 * (bits - 1));  // the keys in a quarter
    const Cell c = hilbert_cell(key % keys, bits - 1);
    switch (key / keys) {
        case 0:
            return {c.y, c.x};
        case 1:
            return {c.x, c.y + h};
        case 2:
            return {c.x + h, c.y + h};
        default:
            return {2 * h - 1 - c.y, h - 1 - c.x};
    }
}
/// The same construction backwards: find the quarter, undo its mirror, look into the smaller curve.
inline i64 hilbert_key(Cell c, int bits) {
    if (bits == 0) return 0;
    const int h = 1 << (bits - 1);
    const i64 keys = i64{1} << (2 * (bits - 1));
    if (c.x < h && c.y < h) return hilbert_key({c.y, c.x}, bits - 1);
    if (c.x < h) return keys + hilbert_key({c.x, c.y - h}, bits - 1);
    if (c.y >= h) return 2 * keys + hilbert_key({c.x - h, c.y - h}, bits - 1);
    return 3 * keys + hilbert_key({h - 1 - c.y, 2 * h - 1 - c.x}, bits - 1);
}

using Range = std::pair<i64, i64>;  // first and last key
/// The unbroken ranges of keys that cover a box of width x height cells: one seek for each.
inline std::vector<Range> key_ranges(Curve key, Cell corner, int width, int height, int bits) {
    std::vector<i64> keys;
    for (int x = 0; x < width; ++x)
        for (int y = 0; y < height; ++y) keys.push_back(key({corner.x + x, corner.y + y}, bits));
    std::sort(keys.begin(), keys.end());
    std::vector<Range> out;
    for (const i64 k : keys) {
        if (out.empty() || out.back().second != k - 1)
            out.push_back({k, k});
        else
            out.back().second = k;
    }
    return out;
}
/// The average number of ranges over all positions of a side x side box. A range starts wherever the
/// curve enters the box. So for every cell of the curve, count the boxes that contain it but not the
/// cell before it.
inline double average_ranges(Cell (*cell_of)(i64 key, int bits), int side, int bits) {
    const int last = (1 << bits) - side;  // the box can start at 0, 1, ..., last
    const auto places = [&](int from, int to) {
        return std::max(0, std::min(from, last) - std::max(0, to - side + 1) + 1);
    };  // starts that cover from..to
    double total = 0;
    Cell before;
    for (i64 key = 0; key < i64{1} << (2 * bits); ++key) {
        const Cell c = cell_of(key, bits);
        total += places(c.x, c.x) * static_cast<double>(places(c.y, c.y));
        if (key > 0)
            total -= places(std::min(c.x, before.x), std::max(c.x, before.x)) *
                     static_cast<double>(places(std::min(c.y, before.y), std::max(c.y, before.y)));
        before = c;
    }
    return total / (last + 1) / (last + 1);
}

/// One halving of the globe: which half of [lo, hi) holds the coordinate?
struct Halving {
    bool is_lng = false;
    double lo = 0, hi = 0;
    int bit = 0;  // 1 = the upper half (north, east)
};
/// Longitude and latitude in turn, longitude first.
inline std::vector<Halving> halve_the_map(double lat, double lng, int bits) {
    double lo[2] = {-180, -90}, hi[2] = {180, 90};
    std::vector<Halving> out;
    for (int i = 0; i < bits; ++i) {
        const int axis = i % 2;
        const double middle = (lo[axis] + hi[axis]) / 2;
        const bool upper = (axis == 0 ? lng : lat) >= middle;
        out.push_back({axis == 0, lo[axis], hi[axis], upper});
        (upper ? lo : hi)[axis] = middle;
    }
    return out;
}
/// The same bits, written five at a time as one of 32 characters: a geohash.
inline std::string geohash(double lat, double lng, int characters) {
    static const std::string letters = "0123456789bcdefghjkmnpqrstuvwxyz";  // no a, i, l, o
    std::string out;
    int value = 0, count = 0;
    for (const Halving& h : halve_the_map(lat, lng, 5 * characters)) {
        value = 2 * value + h.bit;
        if (++count % 5 == 0) {
            out += letters[static_cast<std::size_t>(value)];
            value = 0;
        }
    }
    return out;
}

// ---------------------------------------------------------------- 5. boxes and polygons

struct Box {
    double x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};
inline bool inside(const Box& b, Vec2 p) { return b.x0 <= p.x && p.x <= b.x1 && b.y0 <= p.y && p.y <= b.y1; }
inline bool overlap(const Box& a, const Box& b) { return a.x0 <= b.x1 && b.x0 <= a.x1 && a.y0 <= b.y1 && b.y0 <= a.y1; }
/// How far is a point from a box? 0 if it is inside.
inline double distance(const Box& b, Vec2 p) {
    return std::hypot(std::max({b.x0 - p.x, 0.0, p.x - b.x1}), std::max({b.y0 - p.y, 0.0, p.y - b.y1}));
}

/// A quadtree: split a square into four quarters while it holds more than `most` points. Returns the
/// squares that are left at the end.
inline std::vector<Box> quadtree(const std::vector<Vec2>& points, const Box& square, std::size_t most) {
    if (points.size() <= most || square.x1 - square.x0 < 1e-9)
        return {square};  // the second test: many points at one place
    const double mx = (square.x0 + square.x1) / 2, my = (square.y0 + square.y1) / 2;
    std::vector<Box> leaves;
    for (const bool top : {false, true})
        for (const bool right : {false, true}) {
            std::vector<Vec2> part;
            for (const Vec2 p : points)
                if ((p.x >= mx) == right && (p.y >= my) == top) part.push_back(p);
            const Box quarter{right ? mx : square.x0, top ? my : square.y0, right ? square.x1 : mx,
                              top ? square.y1 : my};
            for (const Box& leaf : quadtree(part, quarter, most)) leaves.push_back(leaf);
        }
    return leaves;
}

using Polygon = std::vector<Vec2>;
/// Walk from p to the right, to infinity: how many edges do you cross?
inline int crossings(const Polygon& zone, Vec2 p) {
    int count = 0;
    for (std::size_t i = 0; i < zone.size(); ++i) {
        const Vec2 a = zone[i], b = zone[(i + 1) % zone.size()];
        if ((a.y > p.y) == (b.y > p.y)) continue;  // both ends above or both below: no crossing
        const double x = a.x + (p.y - a.y) / (b.y - a.y) * (b.x - a.x);
        count += x > p.x;
    }
    return count;
}
inline bool inside(const Polygon& zone, Vec2 p) { return crossings(zone, p) % 2 == 1; }
/// The shoelace formula. Positive if the corners are listed counter-clockwise.
inline double area(const Polygon& zone) {
    double twice = 0;
    for (std::size_t i = 0; i < zone.size(); ++i) {
        const Vec2 a = zone[i], b = zone[(i + 1) % zone.size()];
        twice += a.x * b.y - b.x * a.y;
    }
    return twice / 2;
}

// ---------------------------------------------------------------- 6. nearest neighbours

using List = std::vector<double>;  // one point, with as many numbers as you like
using Points = std::vector<List>;

inline double squared_distance(const List& a, const List& b) {
    double s = 0;
    for (std::size_t i = 0; i < a.size(); ++i) s += (a[i] - b[i]) * (a[i] - b[i]);
    return s;
}
/// The number of the point that is closest to q (the first one, if there is a tie).
inline std::size_t closest(const Points& points, const List& q) {
    std::size_t best = 0;
    double least = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < points.size(); ++i)
        if (const double d = squared_distance(points[i], q); d < least) {
            least = d;
            best = i;
        }
    return best;
}

struct Groups {
    Points centres;
    std::vector<std::size_t> owner;  // for each point: the number of its centre
    double total = 0;                // squared distances of all points to their own centres, added up
};
/// Step 1 of k-means: every point goes to the closest centre.
inline Groups assign(const Points& points, Points centres) {
    Groups g{std::move(centres), {}, 0};
    for (const List& p : points) {
        g.owner.push_back(closest(g.centres, p));
        g.total += squared_distance(p, g.centres[g.owner.back()]);
    }
    return g;
}
/// Step 2: every centre moves to the average of its points. (A centre without points stays.)
inline Points average_of_each(const Points& points, const Groups& g) {
    Points sum(g.centres.size(), List(g.centres[0].size(), 0.0));
    std::vector<double> count(g.centres.size(), 0.0);
    for (std::size_t i = 0; i < points.size(); ++i) {
        ++count[g.owner[i]];
        for (std::size_t d = 0; d < points[i].size(); ++d) sum[g.owner[i]][d] += points[i][d];
    }
    for (std::size_t c = 0; c < sum.size(); ++c) {
        if (count[c] == 0)
            sum[c] = g.centres[c];
        else
            for (double& x : sum[c]) x /= count[c];
    }
    return sum;
}
/// Repeat both steps until no point changes its centre.
inline Groups k_means(const Points& points, Points centres, int most_rounds = 100) {
    Groups g = assign(points, std::move(centres));
    for (int round = 0; round < most_rounds; ++round) {
        Groups next = assign(points, average_of_each(points, g));
        const bool settled = next.owner == g.owner;
        g = std::move(next);
        if (settled) break;
    }
    return g;
}

/// A k-d tree: cut the points into two equal halves at the middle value of the first coordinate, cut each
/// half at the middle value of the second one, and so on, until a box holds at most `most` points.
struct Tree {
    List lo, hi;                      // the box, from corner to corner
    std::vector<std::size_t> points;  // only at the end of a branch
    std::vector<Tree> halves;         // two of them, or none at the end of a branch
};
inline Tree k_d_tree(const Points& all, std::vector<std::size_t> part, List lo, List hi, std::size_t most,
                     std::size_t axis = 0) {
    Tree t{std::move(lo), std::move(hi), {}, {}};
    if (part.size() <= most) return t.points = std::move(part), t;
    const auto middle = part.begin() + static_cast<std::ptrdiff_t>(part.size() / 2);
    std::nth_element(part.begin(), middle, part.end(), [&](std::size_t a, std::size_t b) {
        return std::pair(all[a][axis], a) < std::pair(all[b][axis], b);
    });
    const double cut = all[*middle][axis];
    List left_hi = t.hi, right_lo = t.lo;
    left_hi[axis] = right_lo[axis] = cut;
    const std::size_t next = (axis + 1) % all[0].size();
    t.halves.push_back(k_d_tree(all, {part.begin(), middle}, t.lo, left_hi, most, next));
    t.halves.push_back(k_d_tree(all, {middle, part.end()}, right_lo, t.hi, most, next));
    return t;
}
inline Tree k_d_tree(const Points& all, std::size_t most) {
    List lo = all[0], hi = all[0];
    for (const List& p : all)
        for (std::size_t d = 0; d < p.size(); ++d) {
            lo[d] = std::min(lo[d], p[d]);
            hi[d] = std::max(hi[d], p[d]);
        }
    std::vector<std::size_t> everybody(all.size());
    std::iota(everybody.begin(), everybody.end(), std::size_t{0});
    return k_d_tree(all, everybody, lo, hi, most);
}
/// The squared distance to the closest point of the box: the gaps of all coordinates, squared and added.
inline double squared_distance(const Tree& box, const List& q) {
    double s = 0;
    for (std::size_t d = 0; d < q.size(); ++d) {
        const double gap = std::max({box.lo[d] - q[d], 0.0, q[d] - box.hi[d]});
        s += gap * gap;
    }
    return s;
}

struct Found {
    std::size_t best = 0;  // the number of the nearest point
    double squared = std::numeric_limits<double>::infinity();
    std::size_t compared = 0;         // how many points were measured
    std::vector<const Tree*> opened;  // the boxes that were opened, in this order
};
/// Open the closest box first. Stop when even the closest unopened box is farther away than the best point.
inline Found nearest_in(const Tree& tree, const Points& all, const List& q) {
    struct Waiting {
        double squared;
        std::size_t order;  // for equal distances: first come, first served
        const Tree* box;
        bool operator<(const Waiting& other) const {
            return std::pair(other.squared, other.order) < std::pair(squared, order);
        }  // the smallest on top
    };
    std::priority_queue<Waiting> queue;
    std::size_t count = 0;
    queue.push({squared_distance(tree, q), count++, &tree});
    Found f;
    while (!queue.empty() && queue.top().squared < f.squared) {
        const Tree& box = *queue.top().box;
        queue.pop();
        for (const Tree& half : box.halves) queue.push({squared_distance(half, q), count++, &half});
        if (!box.halves.empty()) continue;
        f.opened.push_back(&box);
        for (const std::size_t i : box.points)
            if (++f.compared; squared_distance(all[i], q) < f.squared) {
                f.squared = squared_distance(all[i], q);
                f.best = i;
            }
    }
    return f;
}

/// The Voronoi cell of one site: all places that are closer to it than to any other site.
struct VoronoiCell {
    Polygon border;
    std::vector<std::size_t> neighbours;  // the sites on the other side of its edges
};
/// Start with the whole box. For every other site, cut off the part that is closer to it.
inline VoronoiCell voronoi_cell(const std::vector<Vec2>& sites, std::size_t i, const Box& box) {
    struct Corner {
        Vec2 at;
        std::size_t edge;  // the site behind the edge that starts here; i itself means the frame of the box
    };
    std::vector<Corner> shape = {
        {{box.x0, box.y0}, i}, {{box.x1, box.y0}, i}, {{box.x1, box.y1}, i}, {{box.x0, box.y1}, i}};
    for (std::size_t j = 0; j < sites.size(); ++j) {
        if (j == i) continue;
        const auto ours = [&](Vec2 p) {
            return dot(p - sites[j], p - sites[j]) - dot(p - sites[i], p - sites[i]);
        };  // > 0: closer to site i
        std::vector<Corner> kept;
        for (std::size_t k = 0; k < shape.size(); ++k) {
            const Corner a = shape[k], b = shape[(k + 1) % shape.size()];
            const double sa = ours(a.at), sb = ours(b.at);
            if (sa >= 0) kept.push_back(a);
            if ((sa >= 0) != (sb >= 0)) kept.push_back({a.at + (sa / (sa - sb)) * (b.at - a.at), sa >= 0 ? j : a.edge});
        }
        shape = std::move(kept);
    }
    VoronoiCell cell;
    for (const Corner& c : shape) {
        cell.border.push_back(c.at);
        if (c.edge != i) cell.neighbours.push_back(c.edge);
    }
    return cell;
}
/// Go from site to site, always to the neighbour that is closest to q, until no neighbour is closer.
inline std::vector<std::size_t> walk(const std::vector<Vec2>& sites,
                                     const std::vector<std::vector<std::size_t>>& neighbours, std::size_t start,
                                     Vec2 q) {
    std::vector<std::size_t> path = {start};
    while (true) {
        std::size_t best = path.back();
        for (const std::size_t n : neighbours[path.back()])
            if (length(sites[n] - q) < length(sites[best] - q)) best = n;
        if (best == path.back()) return path;
        path.push_back(best);
    }
}

}  // namespace geometry
