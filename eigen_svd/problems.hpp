#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>
#include <numeric>

#include "review/problem.hpp"

namespace eigen_svd {

using namespace lab;
using review::Problem;

/// "−3" with a real minus sign, "+ 3" or "− 3" as the next term of a sum.
inline std::string num(double x) { return (x < 0 ? "−" : "") + f("{:.4g}", std::abs(x)); }
inline std::string term(double x) { return (x < 0 ? "− " : "+ ") + f("{:.4g}", std::abs(x)); }
/// A factor after "·": a negative one stands in brackets.
inline std::string factor(double x) { return x < 0 ? "(" + num(x) + ")" : num(x); }
inline std::string links(int n) { return f("{} link{}", n, n == 1 ? "" : "s"); }

// ---------------------------------------------------------------- eigenvectors

inline Problem stretch_factor(Random& rng) {
    // The direction (p, 1) and the factor L are chosen first, then a matrix that fits.
    const std::vector<int> steps = {-3, -2, -1, 1, 2, 3};
    const int p = rng.choice(steps), L = static_cast<int>(rng.randint(2, 9)), a = L - rng.choice(steps),
              c = static_cast<int>(rng.randint(-3, 4));
    const int b = (L - a) * p, d = L - c * p;
    return {f("A matrix has the rows ({}, {}) and ({}, {}). It does not turn the arrow ({}, 1). By which factor does "
              "it stretch this arrow?",
              num(a), num(b), num(c), num(d), num(p)),
            static_cast<double>(L), "",
            f("Multiply:\nrow 1: {} · {} {} · 1 = {}\nrow 2: {} · {} {} · 1 = {}\nThe result ({}, {}) is {} times ({}, "
              "1). So the eigenvalue is {}.",
              num(a), factor(p), term(b), num(L * p), num(c), factor(p), term(d), num(L), num(L * p), num(L), L, num(p),
              L)};
}

inline Problem largest_eigenvalue(Random& rng) {
    const int small = static_cast<int>(rng.randint(1, 5)), large = small + static_cast<int>(rng.randint(2, 7)),
              k = static_cast<int>(rng.randint(1, large - small - 1));
    const int a = small + k, b = k, c = large - small - k, d = large - k, sum = a + d, product = a * d - b * c;
    return {f("What is the largest eigenvalue of the matrix with the rows ({}, {}) and ({}, {})?", a, b, c, d),
            static_cast<double>(large), "",
            f("The eigenvalues add up to {} + {} = {}, and their product is {} · {} − {} · {} = {}.\nTwo numbers with "
              "the sum {} and the product {}: {} and {}.\n(Or solve λ² − {} λ + {} = 0.)",
              a, d, sum, a, d, b, c, product, sum, product, large, small, sum, product)};
}

inline Problem after_n_steps(Random& rng) {
    // The answer stays near 1,000 at most, and the tolerance is tight: forgetting the part that does not grow is a
    // mistake.
    const int L = static_cast<int>(rng.randint(2, 5)), n = static_cast<int>(rng.randint(3, 8 - L)),
              p = static_cast<int>(rng.randint(1, 4)), q = static_cast<int>(rng.randint(1, 5));
    const double x = p * std::pow(L, n) + q;
    return {f("A matrix stretches the arrow ({}, 1) by the factor {} and does not change the arrow ({}, −1). You start "
              "with their sum, ({}, 0), and apply the matrix {} times. What is the first number of the result?",
              p, L, q, p + q, n),
            x, "",
            f("Split the start: ({}, 0) = ({}, 1) + ({}, −1). Each part goes its own way:\nfirst part: {}^{} · {} = "
              "{:,.0f}, second part: 1 · {} = {}\nTogether: {:,.0f}",
              p + q, p, q, L, n, p, p * std::pow(L, n), q, q, x),
            0.0005};
}

// ---------------------------------------------------------------- powers of a matrix

inline Problem memory_left(Random& rng) {
    const int pct = static_cast<int>(rng.randint(90, 99)), n = static_cast<int>(rng.randint(2, 12)) * 5;
    const double x = 100 * std::pow(pct / 100.0, n);
    return {
        f("An RNN multiplies its memory by the same matrix in every step (no other effects). The largest eigenvalue "
          "has the size {:.2f}. How many percent of the part that fades most slowly are left after {} steps?",
          pct / 100.0, n),
        x, "%",
        f("Every step multiplies this part by {:.2f}:\n{:.2f}^{} = {:.4g}, that is {:.4g}%.", pct / 100.0, pct / 100.0,
          n, x / 100, x)};
}

inline Problem steps_until_faint(Random& rng) {
    const int pct = static_cast<int>(rng.randint(80, 99)), left = rng.choice(std::vector<int>{1, 5, 10, 20});
    const double x = std::log(left / 100.0) / std::log(pct / 100.0);
    return {f("The spectral radius of a recurrent matrix is {:.2f}. After how many steps are only {}% of a memory "
              "left? Count only the long-run factor, and give a decimal number.",
              pct / 100.0, left),
            x, "steps",
            f("Solve {:.2f}^n = {:.2f} with logarithms:\nn = ln {:.2f} / ln {:.2f} = {:.4g}", pct / 100.0, left / 100.0,
              left / 100.0, pct / 100.0, x)};
}

inline Problem one_click(Random& rng) {
    const int pages = static_cast<int>(rng.randint(3, 10)), most = pages - 1;  // a page links to other pages only
    const int links_a = static_cast<int>(rng.randint(1, std::min(4, most))),
              links_b = static_cast<int>(rng.randint(1, std::min(5, most)));
    const int share_a = static_cast<int>(rng.randint(5, 30)), share_b = static_cast<int>(rng.randint(5, 30));
    const double in = share_a / static_cast<double>(links_a) + share_b / static_cast<double>(links_b),
                 x = 0.85 * in + 15.0 / pages;
    return {f("PageRank with d = 0.85 on a web of {} pages. Only two pages link to page Z: page A (now {}% of the "
              "surfers, {} in total) and page B ({}%, {} in total). What share does Z have after the next step?",
              pages, share_a, links(links_a), share_b, links(links_b)),
            x, "%",
            f("Every page divides its share equally among its links: {}/{} + {}/{} = {:.4g}%.\nFollow a link with "
              "0.85, else jump to one of the {} pages:\n0.85 · {:.4g} + 15/{} = {:.4g}%",
              share_a, links_a, share_b, links_b, in, pages, in, pages, x)};
}

inline Problem fading_cell(Random& rng) {
    const double a = static_cast<double>(rng.randint(1, 12)) / 20, step = static_cast<double>(rng.randint(1, 8)) / 2;
    const double x = 100 * std::exp(-a * step);
    return {f("A memory cell of a Mamba layer has the entry {} in its diagonal matrix A. The input chooses the time "
              "step Δ = {:g}. How many percent of the old value does the cell keep?",
              num(-a), step),
            x, "%",
            f("The factor is e^(λΔ) with λ = {}:\ne^(−{:g} · {:g}) = e^(−{:.4g}) = {:.4g}, that is {:.4g}%.", num(-a),
              a, step, a * step, x / 100, x)};
}

// ---------------------------------------------------------------- symmetric matrices

inline Problem one_number_keeps(Random& rng) {
    const int a = static_cast<int>(rng.randint(3, 12)), b = static_cast<int>(rng.randint(1, a - 1));
    const double x = 100.0 * (a + b) / (2.0 * a);
    return {f("Two columns of data have the variance {} each and the covariance {}. PCA keeps one number per row. How "
              "many percent of the spread does it keep?",
              a, b),
            x, "%",
            f("S has the rows ({}, {}) and ({}, {}).\n(1, 1) becomes ({}, {}): eigenvalue {}. (1, −1) becomes ({}, "
              "−{}): eigenvalue {}.\nThe largest one divided by all: {} / {} = {:.4g}%",
              a, b, b, a, a + b, a + b, a + b, a - b, a - b, a - b, a + b, 2 * a, x)};
}

inline Problem largest_step_size(Random& rng) {
    // Eigenvalues small and small + 5m with the axes (1, −2) and (2, 1).
    const int small = static_cast<int>(rng.randint(1, 6)), m = static_cast<int>(rng.randint(1, 6)),
              large = small + 5 * m;
    const int a = small + 4 * m, b = 2 * m, d = small + m;
    return {f("Near its minimum a loss is ½ wᵀSw, where S has the rows ({}, {}) and ({}, {}). Above which step size "
              "does gradient descent explode? (Hint: try the arrow (2, 1).)",
              a, b, b, d),
            2.0 / large, "",
            f("(2, 1) becomes ({}, {}): curvature {}. At a right angle, (1, −2) becomes ({}, {}): curvature {}.\nA "
              "step multiplies the steep part by 1 − η · {}. It explodes when this is below −1:\nη = 2 / {} = {:.4g}",
              2 * large, large, large, small, num(-2 * small), small, large, large, 2.0 / large)};
}

inline Problem bowl_or_saddle(Random& rng) {
    const int k = rng.choice(std::vector<int>{1, 3, 4, 5, 6});
    const std::string bowl = "A bowl: (0, 0) is the lowest point.",
                      saddle = "A saddle: it goes up in one direction and down in another.",
                      hill = "A hill: (0, 0) is the highest point.",
                      valley = "A valley with a flat line as its bottom.";
    const std::string name = k == 1 ? "xy" : f("{}xy", k);
    return {f("What does f(x, y) = x² + {} + y² look like around (0, 0)?", name),
            0,
            "",
            f("The two directions to test are the main axes (1, 1) and (1, −1).\nf(1, 1) = 1 + {} + 1 = {} and f(1, "
              "−1) = 1 − {} + 1 = {}.\n{}",
              k, 2 + k, k, num(2 - k),
              k < 2 ? "Both are above 0, so every direction goes up." : "One is above 0 and one is below."),
            0.02,
            k < 2 ? std::vector<std::string>{bowl, saddle, hill, valley}
                  : std::vector<std::string>{saddle, bowl, hill, valley}};
}

// ---------------------------------------------------------------- singular values

inline Problem largest_stretch(Random& rng) {
    // The columns are multiples of (3, 4) and (−4, 3): they stand at a right angle.
    const int p = static_cast<int>(rng.randint(1, 9)), q = static_cast<int>(rng.randint(1, 9));
    const double x = 5.0 * std::max(p, q);
    return {f("A matrix has the columns ({}, {}) and ({}, {}). They stand at a right angle to each other. By how much "
              "can this matrix stretch an arrow at most?",
              3 * p, 4 * p, num(-4 * q), 3 * q),
            x, "",
            f("(1, 0) and (0, 1) are at a right angle, and so are their images, the columns. So the lengths of the "
              "columns are the singular values:\n√({}² + {}²) = {} and √({}² + {}²) = {}\nThe largest one is {:g}.",
              3 * p, 4 * p, 5 * p, 4 * q, 3 * q, 5 * q, x)};
}

inline Problem size_of_a_table(Random& rng) {
    std::vector<int> s(3);
    for (int& v : s) v = static_cast<int>(rng.randint(1, 12));
    std::sort(s.rbegin(), s.rend());
    const double squares = s[0] * s[0] + s[1] * s[1] + s[2] * s[2], x = std::sqrt(squares);
    return {f("A matrix has the singular values {}, {} and {}. What is its Frobenius norm, the root of the sum of all "
              "squared entries?",
              s[0], s[1], s[2]),
            x, "",
            f("The squares of the singular values add up to the squares of the entries:\n{} + {} + {} = {:g}, and "
              "√{:g} = {:.4g}",
              s[0] * s[0], s[1] * s[1], s[2] * s[2], squares, squares, x)};
}

inline Problem layers_in_a_row(Random& rng) {
    const double a = static_cast<double>(rng.randint(11, 25)) / 10, b = static_cast<double>(rng.randint(3, 9)) / 10,
                 c = static_cast<double>(rng.randint(5, 15)) / 10;
    const double x = a * b * c;
    return {f("Three matrices have the largest singular values {:.1f}, {:.1f} and {:.1f}. By how much can their "
              "product stretch an arrow at most?",
              a, b, c),
            x, "",
            f("The stretch of a product is at most the product of the stretches:\n{:.1f} · {:.1f} · {:.1f} = {:.4g}. "
              "(It can be less, if the best directions don't fit together.)",
              a, b, c, x)};
}

// ---------------------------------------------------------------- low rank

inline std::vector<int> falling(Random& rng, int n) {
    std::vector<int> s(static_cast<std::size_t>(n));
    for (int& v : s) v = static_cast<int>(rng.randint(1, 12));
    std::sort(s.rbegin(), s.rend());
    return s;
}

inline Problem share_of_the_squares(Random& rng) {
    const std::vector<int> s = falling(rng, 4);
    const int r = static_cast<int>(rng.randint(1, 3));
    double kept = 0, all = 0;
    std::string squares;
    for (int i = 0; i < 4; ++i) {
        all += s[i] * s[i];
        squares += (i ? ", " : "") + std::to_string(s[i] * s[i]);
        if (i < r) kept += s[i] * s[i];
    }
    return {f("The change of a weight matrix has the singular values {}, {}, {} and {}. You keep only {} direction{}. "
              "How many percent of the squares do you keep?",
              s[0], s[1], s[2], s[3], r, r == 1 ? "" : "s"),
            100 * kept / all, "%",
            f("Squares: {}. Together {:g}.\n{}: {:g}. {:g} / {:g} = {:.4g}%", squares, all,
              r == 1 ? "The largest one" : f("The {} largest", r), kept, kept, all, 100 * kept / all)};
}

inline Problem error_of_the_copy(Random& rng) {
    const std::vector<int> s = falling(rng, 4);
    const int r = static_cast<int>(rng.randint(1, 2));
    double dropped = 0;
    std::string parts;
    for (int i = r; i < 4; ++i) {
        dropped += s[i] * s[i];
        parts += (i > r ? " + " : "") + f("{}²", s[i]);
    }
    return {f("A table has the singular values {}, {}, {} and {}. How large is the error (as a length, Frobenius norm) "
              "of the best copy with rank {}?",
              s[0], s[1], s[2], s[3], r),
            std::sqrt(dropped), "",
            f("The error is made of the singular values that you drop:\n√({}) = √{:g} = {:.4g}", parts, dropped,
              std::sqrt(dropped))};
}

// ---------------------------------------------------------------- least squares

inline Problem slope_by_hand(Random& rng) {
    const int slope = rng.choice(std::vector<int>{-6, -5, -4, -3, -2, -1, 1, 2, 3, 4, 5, 6}),
              start = static_cast<int>(rng.randint(20, 60)), k = static_cast<int>(rng.randint(1, 4));
    const std::vector<int> wiggle =
        rng.choice(std::vector<std::vector<int>>{{1, -2, 1, 0}, {0, 1, -2, 1}, {1, -1, -1, 1}, {-1, 2, -1, 0}});
    std::vector<double> y;
    double mean = 0, products = 0;
    for (int t = 0; t < 4; ++t) {
        y.push_back(start + slope * t + k * wiggle[t]);
        mean += y.back() / 4;
    }
    for (int t = 0; t < 4; ++t) products += (t - 1.5) * (y[t] - mean);
    return {
        f("Four measurements at t = 0, 1, 2, 3: {:g}, {:g}, {:g}, {:g}. What is the slope of the least-squares line?",
          y[0], y[1], y[2], y[3]),
        static_cast<double>(slope), "",
        f("Measure from the middle: t̄ = 1.5, ȳ = {:g}.\nThe products (t − 1.5)(y − ȳ): (−1.5) · {} + (−0.5) · {} + 0.5 "
          "· {} + 1.5 · {} = {}\nThe squares (t − 1.5)²: 2.25 + 0.25 + 0.25 + 2.25 = 5\nSlope = {} / 5 = {}",
          mean, factor(y[0] - mean), factor(y[1] - mean), factor(y[2] - mean), factor(y[3] - mean), num(products),
          num(products), num(slope))};
}

inline Problem when_is_it_full(Random& rng) {
    const int slope = static_cast<int>(rng.randint(2, 9)), start = static_cast<int>(rng.randint(10, 40)),
              k = static_cast<int>(rng.randint(1, 5));
    const int months = static_cast<int>(rng.randint(6, 20)), rest = static_cast<int>(rng.randint(0, slope - 1)),
              limit = start + slope * months + rest;
    const int y0 = start - k, y1 = start + slope + 2 * k, y2 = start + 2 * slope - k;
    const double x = (limit - start) / static_cast<double>(slope);
    return {f("A disk held {}, {} and {} TB at the start of month 0, 1 and 2. Fit a line by least squares. In which "
              "month (as a decimal number) does it reach {} TB?",
              y0, y1, y2, limit),
            x, "",
            f("t̄ = 1, ȳ = {}.\nThe products (t − 1)(y − ȳ): (−1) · {} + 0 · {} + 1 · {} = {}\nThe squares (t − 1)²: 1 "
              "+ 0 + 1 = 2. So the slope is {}.\nThe line goes through the middle, so it starts at {} − {} = {}.\n{} + "
              "{} t = {} gives t = {:.4g}",
              start + slope, factor(-slope - k), factor(2 * k), factor(slope - k), 2 * slope, slope, start + slope,
              slope, start, start, slope, limit, x)};
}

inline Problem how_much_explained(Random& rng) {
    const int slope = static_cast<int>(rng.randint(1, 9)), k = static_cast<int>(rng.randint(1, 5)),
              start = static_cast<int>(rng.randint(15, 60));
    const double misses = 6.0 * k * k, all = 2.0 * slope * slope + misses, x = 1 - misses / all;
    return {f("Three packet groups at t = 0, 1, 2 had the delays {}, {} and {} ms. The least-squares line is {} + {} "
              "t. What is R²?",
              start - k, start + slope + 2 * k, start + 2 * slope - k, start, slope),
            x, "",
            f("The misses are {}, {} and {}, with the squares {} + {} + {} = {:g}.\nAround the mean {} the squares are "
              "{} + {} + {} = {:g}.\nR² = 1 − {:g} / {:g} = {:.4g}",
              num(-k), num(2 * k), num(-k), k * k, 4 * k * k, k * k, misses, start + slope, (slope + k) * (slope + k),
              4 * k * k, (slope - k) * (slope - k), all, misses, all, x)};
}

inline Problem growth_from_a_slope(Random& rng) {
    const double b = static_cast<double>(rng.randint(2, 32)) / 200;
    const double x = 100 * (std::exp(b) - 1);
    return {f("You fit a straight line to ln(traffic) over the months and get the slope {:.3f}. By how many percent "
              "does the traffic grow per month?",
              b),
            x, "%",
            f("Adding {:.3f} to the logarithm multiplies the traffic by e^{:.3f} = {:.4f}.\nThat is a growth of "
              "{:.4g}% per month.",
              b, b, std::exp(b), x)};
}

inline std::vector<review::Kind> problems() {
    return {{"eigen_svd#eigenvectors", "stretch-factor", stretch_factor},
            {"eigen_svd#eigenvectors", "largest-eigenvalue", largest_eigenvalue},
            {"eigen_svd#eigenvectors", "after-n-steps", after_n_steps},
            {"eigen_svd#powers-of-a-matrix-and-power-iteration", "memory-left", memory_left},
            {"eigen_svd#powers-of-a-matrix-and-power-iteration", "steps-until-faint", steps_until_faint},
            {"eigen_svd#powers-of-a-matrix-and-power-iteration", "one-click", one_click},
            {"eigen_svd#powers-of-a-matrix-and-power-iteration", "fading-cell", fading_cell},
            {"eigen_svd#symmetric-matrices-and-quadratic-bowls", "one-number-keeps", one_number_keeps},
            {"eigen_svd#symmetric-matrices-and-quadratic-bowls", "largest-step-size", largest_step_size},
            {"eigen_svd#symmetric-matrices-and-quadratic-bowls", "bowl-or-saddle", bowl_or_saddle},
            {"eigen_svd#the-singular-value-decomposition", "largest-stretch", largest_stretch},
            {"eigen_svd#the-singular-value-decomposition", "size-of-a-table", size_of_a_table},
            {"eigen_svd#the-singular-value-decomposition", "layers-in-a-row", layers_in_a_row},
            {"eigen_svd#the-best-low-rank-approximation", "share-of-the-squares", share_of_the_squares},
            {"eigen_svd#the-best-low-rank-approximation", "error-of-the-copy", error_of_the_copy},
            {"eigen_svd#least-squares", "slope-by-hand", slope_by_hand},
            {"eigen_svd#least-squares", "when-is-it-full", when_is_it_full},
            {"eigen_svd#least-squares", "how-much-explained", how_much_explained},
            {"eigen_svd#least-squares", "growth-from-a-slope", growth_from_a_slope}};
}

}  // namespace eigen_svd
