#pragma once
/// @file
/// The recipes of the lessons as short functions, written the way you do them with a pencil. The
/// programs and the pictures of this module use them. common/linalg.hpp has versions for matrices of
/// any size; eigen_svd_check.cpp compares the two.
///
/// Vectors are columns here: M times v is matmul(M, v).

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

#include "common/linalg.hpp"
#include "common/nd.hpp"
#include "common/stats.hpp"

namespace eigen_svd {

using namespace lab;

// ---------------------------------------------------------------- directions that only stretch

/// The two eigenvalues of [a b; c d], the larger one (by size) first. They solve
/// λ² − (a + d) λ + (ad − bc) = 0. If the number under the root is negative they are complex, and the
/// matrix turns every arrow. That number is ((a + d)/2)² − (ad − bc). Written as ((a − d)/2)² + bc it is
/// the same, but nothing large cancels, so 10⁹ + 1 and 10⁹ − 1 stay two eigenvalues.
inline std::array<std::complex<double>, 2> eigenvalues(const ArrD& M) {
    const double half_sum = (M(0, 0) + M(1, 1)) / 2, half_gap = (M(0, 0) - M(1, 1)) / 2;
    const std::complex<double> root = std::sqrt(std::complex<double>(half_gap * half_gap + M(0, 1) * M(1, 0)));
    const std::complex<double> p = half_sum + root, q = half_sum - root;
    return std::abs(p) >= std::abs(q) ? std::array{p, q} : std::array{q, p};
}

/// The direction (length 1) that belongs to a real eigenvalue. Row 1 of (M − λI) v = 0 is solved by
/// v = (b, λ − a), row 2 by v = (λ − d, c).
inline ArrD eigenvector(const ArrD& M, double lambda) {
    ArrD v = ArrD::of({M(0, 1), lambda - M(0, 0)});
    if (norm(v) < 1e-12) v = ArrD::of({lambda - M(1, 1), M(1, 0)});
    if (norm(v) < 1e-12) v = ArrD::of({1, 0});  // M = λI stretches every direction alike
    return v / norm(v);
}

/// The arrow of length 1 at an angle in degrees, counted from the x axis to the left.
inline ArrD arrow_at(double degrees) {
    const double t = degrees * std::numbers::pi / 180;
    return ArrD::of({std::cos(t), std::sin(t)});
}

/// By how many degrees does M turn this arrow? Between −180 and 180, positive to the left. A half turn is
/// always 180, and an arrow that M sends to zero counts as not turned.
inline double turned_by(const ArrD& M, const ArrD& x) {
    const ArrD y = matmul(M, x);
    if (norm(y) <= 1e-12 * norm(M) * norm(x)) return 0;
    const double turn = std::atan2(x[0] * y[1] - x[1] * y[0], dot(x, y)) * 180 / std::numbers::pi;
    return turn < -180 + 1e-9 ? 180 : turn;
}

/// Power iteration: multiply again and again, and scale back to length 1 each time. The direction
/// with the largest eigenvalue wins.
inline ArrD power_iteration(const ArrD& M, ArrD x, int steps) {
    for (int k = 0; k < steps; ++k) {
        x = matmul(M, x);
        x /= norm(x);
    }
    return x;
}

/// One PageRank step: with probability d follow a link (column j of P: where page j leads), else jump
/// to any page.
inline ArrD pagerank_step(const ArrD& P, const ArrD& x, double d) {
    return matmul(P, x) * d + (1 - d) / static_cast<double>(x.size());
}

/// e to the power of a matrix, straight from the definition: I + A + A²/2 + A³/6 + ...
inline ArrD matrix_exp(const ArrD& A) {
    ArrD sum = eye(A.dim(0)), term = sum;
    for (int k = 1; k < 200 && norm(term) > 1e-18 * norm(sum); ++k) {
        term = matmul(term, A) / static_cast<double>(k);
        sum += term;
    }
    return sum;
}

// ---------------------------------------------------------------- how many directions a matrix has

/// The closest matrix of rank r: keep the r largest singular values, drop the rest.
inline ArrD best_copy(const ArrD& A, i64 r) {
    const SVD s = svd(A);
    const ArrD U = s.U.slice(0, r, 1), Vt = s.Vt.slice(0, r, 0);
    return matmul(U * s.S.slice(0, r), Vt);  // column i of U times σ_i
}

/// The share of the squares that the r largest singular values hold.
inline double share_kept(const ArrD& singular, i64 r) {
    const ArrD squares = singular * singular;
    return sum(squares.slice(0, r)) / sum(squares);
}
/// How many directions are needed for this share?
inline i64 directions_for(const ArrD& singular, double share) {
    for (i64 r = 1; r < singular.size(); ++r)
        if (share_kept(singular, r) >= share) return r;
    return singular.size();
}

// ---------------------------------------------------------------- the line with the smallest misses

struct Line {
    double start = 0, slope = 0;
    double at(double t) const { return start + slope * t; }
    double reaches(double level) const { return (level - start) / slope; }
};

/// Least squares for a line: the slope is covariance / variance, and the line goes through the middle
/// (mean of t, mean of y).
inline Line trend_line(const std::vector<double>& t, const std::vector<double>& y) {
    const double slope = covariance(t, y) / variance(t);
    return {average(y) - slope * average(t), slope};
}
inline std::vector<double> residuals(const Line& line, const std::vector<double>& t, const std::vector<double>& y) {
    std::vector<double> r;
    for (std::size_t i = 0; i < t.size(); ++i) r.push_back(y[i] - line.at(t[i]));
    return r;
}
inline double sum_of_squares(const std::vector<double>& v) {
    double s = 0;
    for (const double x : v) s += x * x;
    return s;
}
/// The share of the variation of y that the line explains.
inline double r_squared(const Line& line, const std::vector<double>& t, const std::vector<double>& y) {
    return 1 - sum_of_squares(residuals(line, t, y)) / (variance(y) * static_cast<double>(y.size()));
}

}  // namespace eigen_svd
