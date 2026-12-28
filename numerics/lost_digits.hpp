#pragma once
/// @file
/// How long do n pieces of a file on n disks survive, if any `lost` of them may be missing? The model
/// is explained in reliability/README.md ("Durability"). Here the same equations are solved in two
/// ways, one that subtracts almost equal numbers and one that never subtracts.

#include <vector>

#include "common/linalg.hpp"
#include "numerics/exact.hpp"

namespace numerics {

/// Rates per hour: how often one disk dies, how fast one missing piece is rebuilt.
struct Group {
    int disks, lost;
    double die, repair;
    double deaths(int missing) const { return (disks - missing) * die; }
    double repairs(int missing) const { return missing * repair; }
};

/// 10 data pieces and 4 parity pieces, 2% of the disks die per year (8766 hours).
inline Group ten_plus_four(double repair_hours) { return {14, 4, -std::log(1 - 0.02) / 8766, 1 / repair_hours}; }

/// The average time to climb from `missing` to `missing + 1` pieces, falls included, for each state.
/// T is a number type, double or Fraction, and `number` turns a double into it.
template <class T>
std::vector<T> ladder(const Group& g, T (*number)(double)) {
    std::vector<T> climbs;
    T below = number(0);
    for (int i = 0; i <= g.lost; ++i) {
        below = (number(1) + number(g.repairs(i)) * below) / number(g.deaths(i));  // only + × ÷ of positive numbers
        climbs.push_back(below);
    }
    return climbs;
}
inline Fraction as_fraction(double x) { return Fraction::of(x); }
inline double as_double(double x) { return x; }

/// Elimination, equation by equation from the first state to the last. It writes state i as
///     time(i) = back · time(i + 1) + climb
/// In exact arithmetic `back` is 1: from every state the group always reaches the next one, sooner or
/// later. But the computer finds `climb` by dividing by (deaths + repairs) - repairs · back, a small
/// difference of two large numbers.
struct Eliminated {
    std::vector<double> climb, back;
    double total = 0;  ///< average time until the data is lost
};
inline Eliminated eliminate(const Group& g) {
    Eliminated e;
    for (int i = 0; i <= g.lost; ++i) {
        const auto k = static_cast<std::size_t>(i);
        const double a = g.deaths(i), b = g.repairs(i);
        const double rest = (a + b) - (i ? b * e.back[k - 1] : 0);
        e.climb.push_back((1 + (i ? b * e.climb[k - 1] : 0)) / rest);
        e.back.push_back(a / rest);
    }
    for (std::size_t i = e.climb.size(); i-- > 0;) e.total = e.climb[i] + e.back[i] * e.total;
    return e;
}

/// The same equations for the solver in common/linalg. It may swap equations (partial pivoting), which
/// changes the rounding errors but does not remove them.
inline double by_solver(const Group& g) {
    const i64 m = g.lost + 1;
    ArrD A({m, m}), b({m}, 1.0);
    for (int i = 0; i < m; ++i) {
        A(i, i) = g.deaths(i) + g.repairs(i);
        if (i + 1 < m) A(i, i + 1) = -g.deaths(i);
        if (i > 0) A(i, i - 1) = -g.repairs(i);
    }
    return solve(A, b)[0];
}

/// All climbs together, without any rounding, as the nearest double.
inline double exact_total(const Group& g) {
    Fraction sum = 0;
    for (const Fraction& c : ladder<Fraction>(g, as_fraction)) sum = sum + c;
    return sum.value();
}
inline double ladder_total(const Group& g) {
    double sum = 0;
    for (const double c : ladder<double>(g, as_double)) sum += c;
    return sum;
}

}  // namespace numerics
