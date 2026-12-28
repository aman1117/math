#pragma once
/// @file
/// A tiny model of "the same picture, uploaded again": draw a picture, shrink it, save it with low quality, and
/// compare fingerprints made of its slowest waves. The recipe follows the image hash PDQ (64 x 64 pixels, the 16 x 16
/// slowest cosine waves, one bit each); only the shrinking is simpler here.

#include <algorithm>
#include <cmath>
#include <vector>

#include "common/nd.hpp"
#include "common/random.hpp"
#include "signals/signals.hpp"

namespace signals {

using lab::ArrD;
using lab::i64;

/// Two pictures from formulas, for a point (x, y) of the unit square, y pointing down. Brightness 0 to 255.
inline double landscape(double x, double y) {
    double v = 215 - 70 * y;                                                         // the sky
    if (std::hypot(x - 0.74, y - 0.24) < 0.12) v = 255;                              // the sun
    if (y > 0.36 + 0.75 * std::abs(x - 0.32)) v = 105 + 40 * (y - 0.36);             // a mountain
    if (y > 0.52 + 0.55 * std::abs(x - 0.82)) v = 70;                                // another one
    if (y > 0.74 + 0.03 * std::sin(9 * x)) v = 45 + 14 * std::sin(55 * x + 20 * y);  // grass
    return v;
}
inline double street(double x, double y) {
    double v = 60 + 60 * y;  // the evening sky
    if (x < 0.34 && y > 0.18)
        v = 165 + (std::sin(48 * x) > 0.2 && std::sin(40 * y) > 0.2 ? 70 : 0);  // a house with windows
    if (x > 0.52 && x < 0.88 && y > 0.4) v = 125 + (std::sin(42 * x) > 0.4 && std::sin(52 * y) > 0.3 ? 95 : 0);
    if (y > 0.84) v = 28;                               // the road
    if (std::hypot(x - 0.43, y - 0.3) < 0.05) v = 250;  // a lamp
    return v;
}
template <class F>
ArrD draw_picture(F brightness, i64 n) {
    ArrD p({n, n});
    for (i64 r = 0; r < n; ++r)
        for (i64 c = 0; c < n; ++c)
            p(r, c) = brightness((static_cast<double>(c) + 0.5) / static_cast<double>(n),
                                 (static_cast<double>(r) + 0.5) / static_cast<double>(n));
    return p;
}

/// Another size: every new pixel is the average of the area that it covers.
inline ArrD resized(const ArrD& p, i64 m) {
    const i64 n = p.dim(0);
    ArrD part({m, n});  // part(i, j): the share of old pixel j in new pixel i
    for (i64 i = 0; i < m; ++i)
        for (i64 j = 0; j < n; ++j) {
            const double from = std::max(static_cast<double>(i * n) / static_cast<double>(m), static_cast<double>(j));
            const double to =
                std::min(static_cast<double>((i + 1) * n) / static_cast<double>(m), static_cast<double>(j + 1));
            part(i, j) = std::max(0.0, to - from) * static_cast<double>(m) / static_cast<double>(n);
        }
    return lab::matmul(lab::matmul(part, p), part.t());
}

/// Row k: the cosine pattern with k half turns on n places, scaled so that all rows have the length 1.
inline ArrD cosine_table(i64 rows, i64 n) {
    ArrD d({rows, n});
    for (i64 k = 0; k < rows; ++k)
        for (i64 t = 0; t < n; ++t)
            d(k, t) =
                std::sqrt((k ? 2.0 : 1.0) / static_cast<double>(n)) *
                cosine_pattern(static_cast<std::size_t>(k), static_cast<std::size_t>(t), static_cast<std::size_t>(n));
    return d;
}

/// What JPEG does: cut the picture into blocks of 8 x 8, write each block as a sum of 64 cosine waves, round the
/// weights (the faster the wave, the more roughly), and add the waves up again. `zeros` counts the weights that became
/// 0.
inline ArrD saved_roughly(const ArrD& p, double roughness, i64* zeros = nullptr) {
    const ArrD D = cosine_table(8, 8);
    ArrD out = p;
    i64 none = 0;
    for (i64 r = 0; r + 8 <= p.dim(0); r += 8)
        for (i64 c = 0; c + 8 <= p.dim(1); c += 8) {
            ArrD w = lab::matmul(lab::matmul(D, p.slice(r, r + 8, 0).slice(c, c + 8, 1)), D.t());
            for (i64 i = 0; i < 8; ++i)
                for (i64 j = 0; j < 8; ++j) {
                    const double grid = roughness * static_cast<double>(1 + i + j);
                    w(i, j) = std::round(w(i, j) / grid) * grid;
                    none += w(i, j) == 0;
                }
            const ArrD block = lab::clip(lab::matmul(lab::matmul(D.t(), w), D), 0, 255);
            for (i64 i = 0; i < 8; ++i)
                for (i64 j = 0; j < 8; ++j) out(r + i, c + j) = std::round(block(i, j));
        }
    if (zeros) *zeros = none;
    return out;
}

/// 256 bits: shrink to 64 x 64, take the waves with 1 to 16 half turns in both directions, and write 1 for every weight
/// above the median.
inline std::vector<bool> fingerprint(const ArrD& p) {
    const ArrD D = cosine_table(17, 64), small = resized(p, 64);
    const ArrD w = lab::matmul(lab::matmul(D, small), D.t()).slice(1, 17, 0).slice(1, 17, 1);
    std::vector<double> sorted = w.vec();
    std::sort(sorted.begin(), sorted.end());
    const double median = (sorted[127] + sorted[128]) / 2;
    std::vector<bool> bits;
    for (const double v : w) bits.push_back(v > median);
    return bits;
}
inline int different_bits(const std::vector<bool>& a, const std::vector<bool>& b) {
    int n = 0;
    for (std::size_t i = 0; i < a.size(); ++i) n += a[i] != b[i];
    return n;
}

}  // namespace signals
