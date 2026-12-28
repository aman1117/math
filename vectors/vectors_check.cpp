/// Checks every formula and every number of vectors/README.md: by hand, by listing all cases, by a
/// second, independent calculation, or by simulation. If the text says it, this program computes it.
#include <cmath>
#include <set>

#include "common/check.hpp"
#include "common/linalg.hpp"
#include "common/text.hpp"
#include "vectors/random_vectors.hpp"

using namespace lab;
using vectors::cosine;
using vectors::degrees;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool same(const ArrD& a, const ArrD& b, double tolerance = 1e-9) {
    return a.shape() == b.shape() && max_abs_diff(a, b) <= tolerance;
}
ArrD v(std::initializer_list<double> x) { return ArrD::of(x); }

double total(const ArrD& x) { return sum(abs(x)); }    // L1
double largest(const ArrD& x) { return max(abs(x)); }  // L∞
double squared(const ArrD& x) { return dot(x, x); }
ArrD unit(const ArrD& x) { return x / norm(x); }
/// The projection of x onto the direction a.
ArrD projected(const ArrD& x, const ArrD& a) { return dot(x, a) / dot(a, a) * a; }

/// Share of random directions in n dimensions whose cosine with a fixed one is above c in size. The
/// angle has a density proportional to sin(angle)^(n - 2); the area is added up in small steps.
double exact_share(int n, double c) {
    double all = 0, far = 0;
    const int steps = 200000;
    for (int i = 0; i < steps; ++i) {
        const double angle = (i + 0.5) * std::numbers::pi / steps, y = std::pow(std::sin(angle), n - 2);
        all += y;
        far += std::abs(std::cos(angle)) > c ? y : 0;
    }
    return far / all;
}

/// Count words: one number per word of the vocabulary.
ArrD word_counts(const std::string& text, const std::vector<std::string>& vocabulary) {
    ArrD c({static_cast<i64>(vocabulary.size())});
    for (const std::string& w : split(text))
        c[std::find(vocabulary.begin(), vocabulary.end(), w) - vocabulary.begin()] += 1;
    return c;
}

void check_vectors(Checks& checks, Generator& rng) {
    checks.section("1. Vectors");
    const ArrD web = v({2, 2}), cache = v({1, 8}), machine = v({10, 24});
    checks.report("quick test: 1·3 + 2·4 = 11", near(dot(v({1, 2}), v({3, 4})), 11));
    checks.report("5 web tasks leave 14 GiB, 3 cache tasks leave 7 CPUs",
                  same(machine - 5.0 * web, v({0, 14})) && same(machine - 3.0 * cache, v({7, 0})));
    int mixes = 0;
    for (int a = 0; a <= 12; ++a)
        for (int b = 0; b <= 12; ++b)
            mixes += same(static_cast<double>(a) * web + static_cast<double>(b) * cache, machine);
    checks.report("4 web + 2 cache = (8, 8) + (2, 16) = (10, 24), and no other mix fits exactly",
                  same(4.0 * web, v({8, 8})) && same(2.0 * cache, v({2, 16})) &&
                      same(4.0 * web + 2.0 * cache, machine) && mixes == 1);
    const ArrD x = randn(rng, {768}), y = randn(rng, {768});
    checks.report("768 entries: any order of adding, and y − x leads from x to y",
                  same(x + y, y + x) && same(x + (y - x), y) && same(3.0 * (x + y), 3.0 * x + 3.0 * y));
    const ArrD e1 = v({1, 0, 0}), e2 = v({0, 1, 0}), e3 = v({0, 0, 1});
    checks.report("(5, 0, 7) = 5 e1 + 0 e2 + 7 e3", same(5.0 * e1 + 0.0 * e2 + 7.0 * e3, v({5, 0, 7})));
    const ArrD table = ArrD::of({{0.9, 0.3}, {0.8, 0.5}, {-0.6, 0.7}});
    checks.report("a one-hot vector times a table is a row of the table", same(matmul(e2, table), table.row(1)));
    checks.report("one-hot vectors are all √2 apart", near(norm(e1 - e2), std::sqrt(2)) &&
                                                          near(norm(e1 - e3), std::sqrt(2)) &&
                                                          near(norm(e2 - e3), std::sqrt(2)));
    checks.report("the embeddings of the picture: cat is nearer to dog than to fish",
                  norm(table.row(0) - table.row(1)) < norm(table.row(0) - table.row(2)));
    checks.report("concatenation: 2 + 3 = 5 entries",
                  same(concat<double>({v({1, 2}), v({7, 8, 9})}), v({1, 2, 7, 8, 9})));
    std::vector<ArrD> slices;
    for (i64 k = 0; k < 4; ++k) slices.push_back(maximum(x.slice(k * 192, (k + 1) * 192), 0.0));
    checks.report("entry by entry: ReLU on four quarters = ReLU on the whole list",
                  same(concat<double>(slices), maximum(x, 0.0)) && same(maximum(v({3, -1, 2}), 0.0), v({3, 0, 2})));
    const ArrD left = v({14, 28}) - 3.0 * web - cache;
    checks.report(
        "your turn: (7, 14) is left, and 6 web + 2 cache fill the machine",
        same(left, v({7, 14})) && same(left, 3.0 * web + cache) && same(6.0 * web + 2.0 * cache, v({14, 28})));
}

void check_length(Checks& checks, Generator& rng) {
    checks.section("2. Length and distance");
    const ArrD g = v({3, 4});
    checks.report("(3, 4): total 7, length 5, largest entry 4 (the same for (3, −4))",
                  near(total(g), 7) && near(norm(g), 5) && near(largest(g), 4) && near(total(v({3, -4})), 7) &&
                      near(norm(v({3, -4})), 5) && near(largest(v({3, -4})), 4));
    checks.report("shortened to the limit 1: (0.6, 0.8)", same(unit(g), v({0.6, 0.8})) && near(norm(v({0.6, 0.8})), 1));
    checks.report("from (1, 1) to (4, 5): distance 5", near(norm(v({4, 5}) - v({1, 1})), 5));
    // The hole in the middle of the large square, measured without Pythagoras: area by the corner formula.
    bool area = true;
    for (int run = 0; run < 100; ++run) {
        const double a = run ? rng.uniform(0.1, 9) : 3, b = run ? rng.uniform(0.1, 9) : 4;
        const std::vector<std::pair<double, double>> hole = {{a, 0}, {a + b, a}, {b, a + b}, {0, b}};
        double twice = 0;
        for (std::size_t i = 0; i < 4; ++i)
            twice += hole[i].first * hole[(i + 1) % 4].second - hole[(i + 1) % 4].first * hole[i].second;
        const double ux = hole[1].first - hole[0].first, uy = hole[1].second - hole[0].second,
                     wx = hole[3].first - hole[0].first, wy = hole[3].second - hole[0].second;
        area &= near(twice / 2, a * a + b * b, 1e-9) && near((a + b) * (a + b), 4 * a * b / 2 + twice / 2, 1e-9) &&
                near(ux * wx + uy * wy, 0);
        if (run == 0) area &= near(twice / 2, 25) && near(4 * a * b / 2, 24);
    }
    checks.report("Pythagoras: the hole is a square with the area a² + b² (3, 4: 49 = 24 + 25)", area);
    checks.report("(3, 4, 12): floor 5, arrow 13", near(norm(v({3, 4, 12})), 13) && near(std::hypot(5, 12), 13));
    bool order = true;
    for (int run = 0; run < 2000; ++run) {
        const ArrD x = randn(rng, {1 + rng.integers(30)});
        order &= largest(x) <= norm(x) + 1e-12 && norm(x) <= total(x) + 1e-12 &&
                 total(x) <= std::sqrt(static_cast<double>(x.size())) * norm(x) + 1e-9;
    }
    checks.report("largest entry ≤ length ≤ total ≤ √n · length (2,000 random vectors)", order);
    checks.report("(5, 0, 0, 0): all three are 5. (5, 5, 5, 5): 20, 10, 5",
                  near(total(v({5, 0, 0, 0})), 5) && near(norm(v({5, 0, 0, 0})), 5) &&
                      near(total(v({5, 5, 5, 5})), 20) && near(norm(v({5, 5, 5, 5})), 10));
    checks.report("one million entries of 0.01: length 10", near(norm(full({1000000}, 0.01)), 10, 1e-6));
    const ArrD d = randn(rng, {500});
    checks.report("standard deviation = length of the deviations / √n",
                  near(norm(d - mean(d)) / std::sqrt(500), stddev(d)));
    const ArrD token = randn(rng, {64}) * 7.0;
    checks.report("RMSNorm: 64 entries with the root mean square 1 have the length 8",
                  near(norm(token / std::sqrt(mean(square(token)))), 8));
    const ArrD t = v({2, -6, 3});
    checks.report("your turn: 11, 7, 6 and (0.29, −0.86, 0.43)", near(total(t), 11) && near(norm(t), 7) &&
                                                                     near(largest(t), 6) &&
                                                                     same(unit(t), v({0.29, -0.86, 0.43}), 5e-3));
}

void check_dot(Checks& checks, Generator& rng) {
    checks.section("3. The dot product");
    const ArrD task = v({2, 1}), A = v({6, 2}), B = v({2, 6}), C = v({10, 10});
    checks.report("scores 14 and 10; the empty machine gets 30",
                  near(dot(task, A), 14) && near(dot(task, B), 10) && near(dot(task, C), 30));
    checks.report("left over: A (4, 1), B (0, 5)", same(A - task, v({4, 1})) && same(B - task, v({0, 5})));
    checks.report("A and B are equally long (√40) and have 8 tenths free",
                  near(norm(A), std::sqrt(40)) && near(norm(B), std::sqrt(40)) && near(sum(A), 8) && near(sum(B), 8));
    const ArrD a = randn(rng, {50}), b = randn(rng, {50}), c = randn(rng, {50});
    checks.report("rules: order, sums and factors, a · a = squared length",
                  near(dot(a, b), dot(b, a)) && near(dot(a, 3.0 * b + c), 3 * dot(a, b) + dot(a, c), 1e-9) &&
                      near(dot(a, a), norm(a) * norm(a), 1e-9));
    checks.report("the neuron: 3 + 1 = 4", near(dot(v({0.5, 0.5, 0.5}), v({1, 2, 3})) + 1, 4));
    bool identity = true;
    for (int run = 0; run < 1000; ++run) {
        const i64 n = 1 + rng.integers(40);
        const ArrD p = randn(rng, {n}), q = randn(rng, {n});
        identity &= near(squared(p - q), squared(p) + squared(q) - 2 * dot(p, q), 1e-9);
    }
    checks.report("|a − b|² = |a|² + |b|² − 2 a·b (1,000 random pairs)", identity);
    checks.report(
        "task and A: 5 + 40 − 28 = 17; task and B: 5 + 40 − 20 = 25",
        near(squared(task - A), 17) && near(squared(task - B), 25) && near(squared(task), 5) && near(squared(A), 40));
    bool closest = true;
    for (int run = 0; run < 300; ++run) {  // candidates of equal length: largest dot product = closest tip
        const ArrD q = randn(rng, {8});
        ArrD score({20}), distance({20});
        for (i64 k = 0; k < 20; ++k) {
            const ArrD x = 3.0 * unit(randn(rng, {8}));
            score[k] = dot(q, x);
            distance[k] = norm(q - x);
        }
        closest &= argmax(score) == argmin(distance);
    }
    checks.report("equal lengths: the largest dot product belongs to the closest tip", closest);
    bool sign = true;
    for (int run = 0; run < 1000; ++run) {  // the angle in the plane from atan2, without any dot product
        const double one = rng.uniform(0, 360), two = rng.uniform(0, 360), r1 = rng.uniform(0.1, 5),
                     r2 = rng.uniform(0.1, 5), rad = std::numbers::pi / 180;
        double angle = std::abs(one - two);
        if (angle > 180) angle = 360 - angle;
        const double value =
            r1 * std::cos(one * rad) * r2 * std::cos(two * rad) + r1 * std::sin(one * rad) * r2 * std::sin(two * rad);
        sign &= (value > 0) == (angle < 90);
    }
    checks.report("positive below 90°, negative above", sign);
    checks.report("gate (1, 0, 0.5) ⊙ (2, 5, −4) = (2, 0, −2)", same(v({1, 0, 0.5}) * v({2, 5, -4}), v({2, 0, -2})));
    const auto bilinear = [](const ArrD& p, const ArrD& W, const ArrD& q) { return dot(p, matmul(W, q)); };
    checks.report("a table in the middle: 40; with the identity it is the dot product",
                  near(bilinear(v({1, 2}), ArrD::of({{0, 10}, {0, 0}}), v({3, 4})), 40) &&
                      near(bilinear(a, eye(50), b), dot(a, b), 1e-9));
    checks.report("your turn: 6 − 4 = 2, and (1, 2, 0) is orthogonal",
                  near(dot(v({2, -1, 3}), v({1, 2, 2})) - 4, 2) && near(dot(v({2, -1, 3}), v({1, 2, 0})), 0));
}

void check_angles(Checks& checks, Generator& rng) {
    checks.section("4. Angles and cosine similarity");
    const ArrD A = v({4, 3}), B = v({8, 6}), C = v({0, 5});
    checks.report("dot products 25, 50, 15; lengths 5, 10, 5", near(dot(A, A), 25) && near(dot(A, B), 50) &&
                                                                   near(dot(A, C), 15) && near(norm(A), 5) &&
                                                                   near(norm(B), 10) && near(norm(C), 5));
    checks.report("cosines 1 and 0.6 (53°), and the scaled tips are 0.89 apart",
                  near(cosine(A, B), 1) && near(cosine(A, C), 0.6) && near(degrees(0.6), 53, 0.5) &&
                      near(norm(unit(A) - unit(C)), 0.89, 5e-3));
    checks.report("task and machines: 8° and 45°", near(degrees(cosine(v({2, 1}), v({6, 2}))), 8, 0.5) &&
                                                       near(degrees(cosine(v({2, 1}), v({2, 6}))), 45));
    const double rad = std::numbers::pi / 180;
    checks.report("table of cosines", near(std::cos(45 * rad), 0.71, 5e-3) && near(std::cos(60 * rad), 0.5) &&
                                          near(std::cos(120 * rad), -0.5) && near(std::cos(std::numbers::pi), -1));
    const ArrD a = v({6, 0}), b = v({4, 3});
    checks.report("the picture: 4 along, h² = 9, distance² = 13, also by the law of cosines and from the lists",
                  near(norm(b) * 0.8, 4) && near(cosine(a, b), 0.8) && near(25 - 16, 9) &&
                      near(9 + 4, squared(a - b)) && near(36 + 25 - 2 * 6 * 5 * 0.8, 13) &&
                      near(36 + 25 - 2 * dot(a, b), 13));
    bool plane = true, space = true, order = true, limit = true;
    for (int run = 0; run < 1000; ++run) {
        const double r1 = rng.uniform(0.1, 9), r2 = rng.uniform(0.1, 9), start = rng.uniform(0, 7),
                     angle = rng.uniform(0, std::numbers::pi);
        const ArrD p = v({r1 * std::cos(start), r1 * std::sin(start)}),
                   q = v({r2 * std::cos(start + angle), r2 * std::sin(start + angle)});
        plane &= near(dot(p, q), r1 * r2 * std::cos(angle), 1e-9) &&
                 near(squared(p - q), r1 * r1 + r2 * r2 - 2 * r1 * r2 * std::cos(angle), 1e-9);
    }
    checks.report("a · b = |a| |b| cos θ for 1,000 pairs drawn with a known angle", plane);
    for (int run = 0; run < 50; ++run) {  // the same inside a random flat sheet of a 768-dimensional space
        const ArrD e = unit(randn(rng, {768})), other = randn(rng, {768}), f2 = unit(other - projected(other, e));
        const double angle = rng.uniform(0, std::numbers::pi);
        space &= near(cosine(4.0 * e, 7.0 * (std::cos(angle) * e + std::sin(angle) * f2)), std::cos(angle), 1e-9);
    }
    checks.report("the same in 768 dimensions", space);
    for (int run = 0; run < 200; ++run) {
        const ArrD q = unit(randn(rng, {16}));
        std::vector<double> by_cosine, by_distance;
        for (int k = 0; k < 30; ++k) {
            const ArrD u = unit(randn(rng, {16}));
            by_cosine.push_back(-dot(q, u));
            by_distance.push_back(norm(q - u));
            order &= near(squared(q - u), 2 - 2 * dot(q, u), 1e-9);
        }
        order &= argsort(by_cosine) == argsort(by_distance);
        const ArrD x = randn(rng, {16}),
                   y = x * rng.normal(0, 2) + randn(rng, {16}) * 0.01;  // almost parallel: close to the limit
        limit &= std::abs(dot(x, y)) <= norm(x) * norm(y) + 1e-12;
    }
    checks.report("length 1: distance² = 2 − 2 cos θ, and both give the same order", order);
    checks.report("|a · b| ≤ |a| |b|", limit);
    const ArrD x = randn(rng, {200}), y = 0.5 * x + randn(rng, {200});
    checks.report("a correlation is the cosine of the centred lists",
                  near(correlation(x, y), cosine(x - mean(x), y - mean(y))));
    checks.report("0.5 is 60°, 0.9 is 26°", near(degrees(0.5), 60) && near(degrees(0.9), 26, 0.5));
    const std::vector<std::string> words = {"how", "do", "i", "enable", "disable", "mfa"};
    checks.report(
        "enable or disable mfa: cosine 0.8",
        near(cosine(word_counts("how do i enable mfa", words), word_counts("how do i disable mfa", words)), 0.8));
    checks.report("turning picture: 25, 21.7, 12.5, 0", near(25 * std::cos(30 * rad), 21.7, 0.05) &&
                                                            near(25 * std::cos(60 * rad), 12.5) &&
                                                            near(25 * std::cos(90 * rad), 0));
    const ArrD s = v({1, 2, 2}), t = v({2, 1, 2});
    checks.report("your turn: 8/9 = 0.89, 27°, distance 0.47",
                  near(cosine(s, t), 8.0 / 9) && near(degrees(8.0 / 9), 27, 0.5) &&
                      near(norm(unit(s) - unit(t)), 0.47, 5e-3) && near(squared(unit(s) - unit(t)), 2.0 / 9));
}

void check_projection(Checks& checks, Generator& rng) {
    checks.section("5. Projection");
    const ArrD e = v({0.6, 0.8}), g = v({5, 0}), along = dot(g, e) * e, across = g - along;
    checks.report("3 along (1.8, 2.4), 4 across (3.2, −2.4), right angle",
                  near(dot(g, e), 3) && same(along, v({1.8, 2.4})) && same(across, v({3.2, -2.4})) &&
                      near(norm(across), 4) && near(dot(across, e), 0));
    const double step = 1e-6;
    checks.report("a small step along g and back to length 1 moves e by 4 × step, in the direction of the rest",
                  near(norm(unit(e + step * g) - e) / step, 4, 1e-4) &&
                      near(cosine(unit(e + step * g) - e, across), 1, 1e-6) &&
                      near(norm(unit(e + step * along) - e) / step, 0, 1e-6));
    checks.report("the grey points of the picture: 4.47", near(norm(g - 1.0 * e), std::sqrt(20)) &&
                                                              near(norm(g - 5.0 * e), std::sqrt(20)) &&
                                                              near(std::sqrt(20), 4.47, 5e-3));
    checks.report("the direction (6, 8) gives the same point, but the dot product 30",
                  same(projected(g, v({6, 8})), along) && near(dot(g, v({6, 8})), 30));
    bool closest = true;
    for (int run = 0; run < 200; ++run) {
        const ArrD x = randn(rng, {30}), a = randn(rng, {30}) * 3.0, p = projected(x, a);
        closest &= near(dot(x - p, a), 0, 1e-9);
        for (int k = 0; k < 20; ++k) {
            const double t = rng.normal(0, 1), s = dot(x, a) / norm(a);  // the point t · u, with u = a / |a|
            closest &= norm(x - p) <= norm(x - t * unit(a)) &&
                       near(squared(x - t * unit(a)), (s - t) * (s - t) + squared(x - p), 1e-9);
        }
    }
    checks.report("no other point of the line is closer (200 random lines in 30 dimensions)", closest);
    const ArrD x = v({2, 4, 9}), ones3 = ones({3});
    checks.report("projection onto (1, 1, 1) = the mean: (5, 5, 5), rest (−3, −1, 4)",
                  same(projected(x, ones3), v({5, 5, 5})) && same(x - projected(x, ones3), v({-3, -1, 4})));
    // LayerNorm: the gradient by small differences has no part along (1, ..., 1) and none along the token.
    const ArrD token = randn(rng, {12}), pull = randn(rng, {12});
    const auto output = [&](const ArrD& t) { return dot(pull, (t - mean(t)) / stddev(t)); };
    ArrD gradient({12});
    for (i64 i = 0; i < 12; ++i) {
        ArrD up = token, down = token;
        up[i] += 1e-5;
        down[i] -= 1e-5;
        gradient[i] = (output(up) - output(down)) / 2e-5;
    }
    checks.report(
        "LayerNorm: no gradient along (1, …, 1) and along the token",
        near(sum(gradient), 0, 1e-6) && near(dot(gradient, token - mean(token)), 0, 1e-6) && norm(gradient) > 0.1);
    const ArrD w = v({3, 4}), p = v({4, 2});
    const double score = dot(w, p) - 10;
    checks.report("the border: score 10, distance 2, and the nearest border point is really 2 away",
                  near(score, 10) && near(score / norm(w), 2) && near(dot(w, p - 2.0 * unit(w)) - 10, 0) &&
                      near(dot(w, p + unit(w)) - dot(w, p), norm(w)));
    const ArrD q = projected(v({7, 1}), v({3, 4}));
    checks.report("your turn: (3, 4), 5 away",
                  same(q, v({3, 4})) && near(norm(v({7, 1}) - q), 5) && near(dot(v({4, -3}), v({3, 4})), 0));
}

void check_high_dimensions(Checks& checks, Generator& rng) {
    checks.section("6. High dimensions");
    std::vector<int> agree(5, 0);
    double square = 0;
    for (int code = 0; code < 16; ++code) {
        int same_sign = 0;
        for (int i = 0; i < 4; ++i) same_sign += code >> i & 1;
        ++agree[static_cast<std::size_t>(same_sign)];
        square += std::pow((same_sign - (4 - same_sign)) / 4.0, 2) / 16;
    }
    checks.report("all 16 vectors of ±1: 1, 4, 6, 4, 1; the average cos² is 1/4",
                  agree == std::vector<int>{1, 4, 6, 4, 1} && near(square, 0.25));
    checks.report("100 coins: ± 5, cosine 0.1 = 84°. 10,000 coins: ± 50, cosine 0.01",
                  near(std::sqrt(100 * 0.25), 5) && near((55 - 45) / 100.0, 0.1) && near(degrees(0.1), 84, 0.5) &&
                      near(std::sqrt(10000 * 0.25), 50) && near((5050 - 4950) / 10000.0, 0.01));
    const std::vector<std::pair<int, int>> range = {{2, 9}, {10, 59}, {100, 81}, {1000, 87}};
    for (const auto& [n, from] : range) {
        const std::vector<double> c = vectors::random_cosines(1, n, 20000);
        double mean_square = 0;
        for (const double value : c) mean_square += value * value / static_cast<double>(c.size());
        const bool centred = std::abs(average(c)) < 4 / std::sqrt(static_cast<double>(n) *
                                                                  static_cast<double>(c.size()));  // 4 standard errors
        // Exact: the share outside [from, 180 − from] must be 10% when "from" is rounded to whole degrees.
        const bool exact = exact_share(n, std::cos((from - 0.5) * std::numbers::pi / 180)) < 0.10 &&
                           exact_share(n, std::cos((from + 0.5) * std::numbers::pi / 180)) > 0.10;
        checks.report(f("n = {:,}: 90% of the angles between {}° and {}°, average cosine 0, typical size 1/√n", n, from,
                        180 - from),
                      exact && centred && near(90 - vectors::angle_range(c), from, 1.0) &&
                          near(std::sqrt(mean_square) * std::sqrt(n), 1, 0.03),
                      f("simulated: {:.1f}°, {:.4f}", 90 - vectors::angle_range(c), std::sqrt(mean_square)));
    }
    checks.report("1/√1000 = 0.032, about 2° from a right angle, 3% of the length",
                  near(1 / std::sqrt(1000), 0.032, 5e-4) && near(90 - degrees(1 / std::sqrt(1000)), 2, 0.25));
    const std::vector<std::tuple<i64, double, double>> ratios = {
        {2, 75, 0.5}, {10, 4.1, 0.05}, {100, 1.5, 0.05}, {1000, 1.1, 0.05}};
    for (const auto& [n, ratio, tolerance] : ratios) {
        const std::vector<double> d = vectors::typical_distances(1, n, 1000);
        const auto [lo, hi] = std::minmax_element(d.begin(), d.end());
        checks.report(f("n = {:,}: farthest : nearest = {:g}", n, ratio), near(*hi / *lo, ratio, tolerance),
                      f("{:.2f}", *hi / *lo));
    }
    int usual = 0;
    for (u64 seed = 2; seed < 42; ++seed) {
        const std::vector<double> d = vectors::typical_distances(seed, 2, 1000);
        const auto [lo, hi] = std::minmax_element(d.begin(), d.end());
        usual += *hi / *lo > 70 && *hi / *lo < 90;
    }
    checks.report("n = 2: other points usually give 70 to 90", usual >= 28, f("{} of 40 sets of points", usual));
    std::vector<double> spread;
    for (const i64 n : {100, 400, 1600}) {
        std::vector<double> d;
        for (int k = 0; k < 4000; ++k) d.push_back(norm(randn(rng, {n}) - randn(rng, {n})));
        spread.push_back(std_dev(d) / average(d));
    }
    checks.report("the spread of a distance, compared with the distance, shrinks like 1/√n (4 times the entries: half)",
                  near(spread[0] / spread[1], 2, 0.15) && near(spread[1] / spread[2], 2, 0.15) &&
                      near(spread[1] * std::sqrt(800), 1, 0.05),
                  f("{:.1%}, {:.1%}, {:.1%} for n = 100, 400, 1,600", spread[0], spread[1], spread[2]));
    const std::vector<double> grouped = vectors::typical_distances(1, 1000, 1000, 20, 0.3);
    const auto [lo, hi] = std::minmax_element(grouped.begin(), grouped.end());
    checks.report("with 20 groups the nearest stays clearly nearer in 1,000 dimensions", *hi / *lo > 3,
                  f("{:.1f} times", *hi / *lo));

    const ArrD x = randn(rng, {300}) * 2.0;
    double average_square = 0;
    for (int k = 0; k < 20000; ++k) average_square += std::pow(dot(x, randn(rng, {300})), 2) / 20000;
    checks.report("the average square of a dot product with a random arrow is |x|²",
                  near(average_square / squared(x), 1, 0.05), f("{:.3f}", average_square / squared(x)));
    const ArrD squares = lab::square(randn(rng, {200000}));  // the squares of dot products with a vector of length 1
    const ArrD blocks = squares.reshape({4000, 50});
    checks.report(
        "one square has a spread of √2 times its average, the average of 50 squares √(2/50), the root half of that",
        near(stddev(squares) / mean(squares), std::sqrt(2), 0.03) &&
            near(stddev(mean(blocks, 1)), std::sqrt(2.0 / 50), 0.01) &&
            near(stddev(sqrt(mean(blocks, 1))), std::sqrt(2.0 / 50) / 2, 0.005),
        f("{:.3f}, {:.3f}, {:.3f}", stddev(squares) / mean(squares), stddev(mean(blocks, 1)),
          stddev(sqrt(mean(blocks, 1)))));
    checks.report("1/√(2k): 7% for k = 100, 2% for k = 1,000, 5% for k = 200",
                  near(1 / std::sqrt(200), 0.07, 1e-3) && near(1 / std::sqrt(2000), 0.02, 3e-3) &&
                      near(1 / std::sqrt(400), 0.05));
    for (const i64 n : {1000, 10000}) {
        const ArrD X = randn(rng, {30, n});
        double error = 0;
        for (int run = 0; run < 5; ++run)
            error += vectors::distance_error(X, vectors::random_projection(rng, X, 100)) / 5;
        checks.report(f("random projection from {:,} to 100 numbers: distances are off by 7%", n),
                      near(error, 0.071, 0.01), f("{:.1%}", error));
    }
    const ArrD u = unit(randn(rng, {40})), other = randn(rng, {40}), across = unit(other - projected(other, u)),
               w = std::cos(std::numbers::pi / 4) * u + std::sin(std::numbers::pi / 4) * across;
    int differ = 0;
    for (int k = 0; k < 40000; ++k) {
        const ArrD r = randn(rng, {40});
        differ += (dot(r, u) > 0) != (dot(r, w) > 0);
    }
    checks.report("45°: one quarter of the signs differ", near(differ / 40000.0, 0.25, 0.01),
                  f("{:.3f}", differ / 40000.0));
    const ArrD entries = randn(rng, {3072});
    checks.report("keeping 1,024 of 3,072 entries loses two thirds of the squared length",
                  near(squared(entries), squared(entries.slice(0, 1024)) + squared(entries.slice(1024, 3072)), 1e-6) &&
                      near(squared(entries.slice(1024, 3072)) / squared(entries), 2.0 / 3, 0.03));
    const double rare = exact_share(1000, 0.1);
    checks.report("a cosine above 0.1 in 1,000 dimensions: 1 in 650", near(1 / rare, 650, 10),
                  f("1 in {:.0f}", 1 / rare));
    checks.report("your turn: 1/√1600 = 0.025, so 0.25 is 10 times that; with 4 entries 0.5",
                  near(1 / std::sqrt(1600), 0.025) && near(0.25 / 0.025, 10) && near(1 / std::sqrt(4), 0.5));
}

void check_practice(Checks& checks, Generator& rng) {
    checks.section("7. Common mistakes, mixed practice and interview check");
    checks.report("(3, 0) + (0, 4) has the length 5; a detour is never shorter", near(norm(v({3, 0}) + v({0, 4})), 5));
    bool detour = true;
    for (int run = 0; run < 500; ++run) {
        const ArrD a = randn(rng, {6}), b = randn(rng, {6});
        detour &= norm(a + b) <= norm(a) + norm(b) + 1e-12;
    }
    checks.report("|a + b| ≤ |a| + |b| (500 random pairs)", detour);
    checks.report("1: 36/49 = 0.73, 43°", near(dot(v({2, 3, 6}), v({6, 2, 3})), 36) &&
                                              near(cosine(v({2, 3, 6}), v({6, 2, 3})), 0.73, 5e-3) &&
                                              near(degrees(36.0 / 49), 43, 0.5));
    const ArrD p = projected(v({5, 10}), v({3, 4}));
    checks.report("2: factor 2.2, point (6.6, 8.8), distance 2", near(55.0 / 25, 2.2) && same(p, v({6.6, 8.8})) &&
                                                                     same(v({5, 10}) - p, v({-1.6, 1.2})) &&
                                                                     near(norm(v({5, 10}) - p), 2));
    checks.report("3: 768 million multiplications, 3.07 GB, 0.03 s; 100 times the vectors: 3 s",
                  near(1e6 * 768 * 4 / 1e9, 3.07, 5e-3) && near(3.072 / 100, 0.03, 1e-3) && near(307.2 / 100, 3, 0.1));
    checks.report("4: orthogonal, so 14 + 6 = 20 and √20 = 4.47",
                  near(dot(v({3, -2, 1}), v({1, 2, 1})), 0) && near(squared(v({3, -2, 1})), 14) &&
                      near(squared(v({1, 2, 1})), 6) && same(v({3, -2, 1}) + v({1, 2, 1}), v({4, 0, 2})) &&
                      near(norm(v({4, 0, 2})), 4.47, 5e-3));
    checks.report("5: 0.002 · √4,000,000 = 4", near(0.002 * std::sqrt(4e6), 4));
    const ArrD healthy = v({200, 0.01}), X = v({230, 0.01}), Y = v({201, 0.09}), scale = v({20, 0.01});
    checks.report("6: raw distances 30 and 1; scaled 1.5 and 8",
                  near(norm(X - healthy), 30) && near(norm(Y - healthy), 1, 5e-3) &&
                      near(norm((X - healthy) / scale), 1.5) && near(norm((Y - healthy) / scale), 8, 5e-3));
    checks.report("7: 50 million pairs, 50 s; ten times the texts: 5,000 s",
                  near(10000.0 * 9999 / 2 / 1e6, 50, 0.01) && near(100000.0 * 99999 / 2 * 1e-6, 5000, 1));
    checks.report("8: 1/√256 = 0.0625, and 0.41 is more than 6 times that",
                  near(1 / std::sqrt(256), 0.0625) && 0.41 / 0.0625 > 6 && 0.08 / 0.0625 < 1.5);
    ArrD items = randn(rng, {200, 8}), user = randn(rng, {8});
    for (i64 i = 0; i < 200; ++i) items.set_row(i, items.row(i) * rng.uniform(0.2, 5));  // popular items are longer
    const auto rank = [&](bool unit_items, double user_length) {
        std::vector<double> score;
        for (i64 i = 0; i < 200; ++i)
            score.push_back(-dot(user_length * unit(user), unit_items ? unit(items.row(i)) : items.row(i)));
        return argsort(score);
    };
    checks.report("9: scaling the items changes the order, scaling the user does not",
                  rank(false, 1) != rank(true, 1) && rank(false, 1) == rank(false, 7.5));
    const auto fires = [](double w1, double w2, double bias, int x1, int x2) { return w1 * x1 + w2 * x2 + bias > 0; };
    bool is_and = true, is_xor = false;
    for (int x1 : {0, 1})
        for (int x2 : {0, 1}) is_and &= fires(1, 1, -1.5, x1, x2) == (x1 && x2);
    for (int i = 0; i < 200000; ++i) {
        const double w1 = rng.normal(0, 3), w2 = rng.normal(0, 3), bias = rng.normal(0, 3);
        bool all = true;
        for (int x1 : {0, 1})
            for (int x2 : {0, 1}) all &= fires(w1, w2, bias, x1, x2) == (x1 != x2);
        is_xor |= all;
    }
    checks.report("10: weights (1, 1) and bias −1.5 are AND; none of 200,000 random neurons is an exclusive or",
                  is_and && !is_xor);
    checks.report("interview 4: clipping (10, 1) entry by entry turns it by almost 40°",
                  near(degrees(cosine(v({10, 1}), v({1, 1}))), 39.3, 0.05) &&
                      near(cosine(v({10, 1}), v({10, 1}) / norm(v({10, 1}))), 1));
    checks.report("interview 5: 1/√768 = 0.036", near(1 / std::sqrt(768), 0.036, 5e-4));
}

}  // namespace

int main() {
    Checks checks("Vectors");
    Generator rng(0);
    check_vectors(checks, rng);
    check_length(checks, rng);
    check_dot(checks, rng);
    check_angles(checks, rng);
    check_projection(checks, rng);
    check_high_dimensions(checks, rng);
    check_practice(checks, rng);
    return checks.finish();
}
