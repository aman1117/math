#pragma once
/// @file
/// The made-up data behind two pictures. make_figures.cpp draws it and geometry_check.cpp checks the
/// numbers that the README quotes, so both must use the same points.

#include "common/random.hpp"
#include "geometry/geo.hpp"

namespace geometry {

/// 900 shops in a country of 100 km × 100 km: three crowded towns, and a few shops everywhere else.
inline std::vector<Vec2> three_towns() {
    struct Town {
        Vec2 centre;
        double spread;
        int shops;
    };
    Generator rng(7);
    std::vector<Vec2> out;
    for (const Town& t : {Town{{27, 66}, 4.5, 420}, Town{{68, 38}, 7, 260}, Town{{52, 84}, 3, 90}})
        for (int i = 0; i < t.shops; ++i)
            out.push_back(
                {t.centre.x + t.spread * rng.standard_normal(), t.centre.y + t.spread * rng.standard_normal()});
    for (int i = 0; i < 130; ++i) out.push_back({rng.uniform(0, 100), rng.uniform(0, 100)});
    return out;
}
inline i64 points_in(const std::vector<Vec2>& points, const Box& b) {
    return std::count_if(points.begin(), points.end(),
                         [&](Vec2 p) { return b.x0 <= p.x && p.x < b.x1 && b.y0 <= p.y && p.y < b.y1; });
}
/// The country, cut into side × side equal squares.
inline std::vector<Box> equal_squares(int side) {
    std::vector<Box> out;
    const double c = 100.0 / side;
    for (int row = 0; row < side; ++row)
        for (int column = 0; column < side; ++column)
            out.push_back({column * c, row * c, (column + 1) * c, (row + 1) * c});
    return out;
}

/// 128 cafés: half of them in the old town, the others anywhere on a map of 10 km × 7 km.
inline Points cafes() {
    Generator rng(21);
    Points out;
    while (out.size() < 128) {
        const bool old_town = out.size() < 64;
        const List p =
            old_town ? List{rng.normal(3, 0.9), rng.normal(4.4, 0.8)} : List{rng.uniform(0, 10), rng.uniform(0, 7)};
        if (p[0] > 0 && p[0] < 10 && p[1] > 0 && p[1] < 7) out.push_back(p);
    }
    return out;
}
/// Their k-d tree, with the edge of the map as the largest box.
inline Tree tree_of_cafes(const Points& all) {
    std::vector<std::size_t> everybody(all.size());
    std::iota(everybody.begin(), everybody.end(), std::size_t{0});
    return k_d_tree(all, everybody, {0, 0}, {10, 7}, 4);
}

/// Product quantisation with 4 pieces of 2 numbers and 8 typical pieces for each: small enough to draw.
struct Quantised {
    List stored, query;
    std::vector<Points> typical;     // for each piece: its 8 typical pieces
    std::vector<std::size_t> codes;  // for each piece of `stored`: the closest typical piece
    List part(const List& v, std::size_t m) const { return {v[2 * m], v[2 * m + 1]}; }
};
inline Quantised quantised_example() {
    Generator rng(3);
    Points vectors;
    for (int i = 0; i < 400; ++i) vectors.push_back(rng.uniform(0, 10, 8));
    Quantised q{vectors[17], vectors[42], {}, {}};
    for (std::size_t m = 0; m < 4; ++m) {
        Points parts;
        for (const List& v : vectors) parts.push_back(q.part(v, m));
        q.typical.push_back(k_means(parts, Points(parts.begin(), parts.begin() + 8)).centres);
        q.codes.push_back(closest(q.typical[m], q.part(q.stored, m)));
    }
    return q;
}

}  // namespace geometry
