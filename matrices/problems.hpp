#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <string>
#include <vector>

#include "review/problem.hpp"

namespace matrices {

using namespace lab;
using review::Problem;

/// Most answers here are whole numbers, so an answer that is one off must count as wrong.
constexpr double EXACT = 0.001;

inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }
/// A factor inside a formula: negative numbers get brackets, "2 × (-3)".
inline std::string factor(int x) { return x < 0 ? f("({})", x) : f("{}", x); }

// ---------------------------------------------------------------- a matrix is a function

inline Problem load_of_a_mix(Random& rng) {
    const int a = pick(rng, 2, 9), b = pick(rng, 2, 6), c = pick(rng, 2, 9), d = pick(rng, 2, 9),
              views = pick(rng, 5, 60), orders = pick(rng, 2, 20);
    const int x = views * b + orders * d;
    return {f("One page view causes {} cache reads and {} database reads. One order causes {} cache reads and {} "
              "database reads. How many DATABASE reads per second do {} page views and {} orders "
              "per second cause?",
              a, b, c, d, views, orders),
            static_cast<double>(x), "reads/s",
            f("The table has the rows ({}, {}) and ({}, {}). The answer is the input ({}, {}) times column 2:\n{} × {} "
              "+ {} × {} = {} + {} = {}",
              a, b, c, d, views, orders, views, b, orders, d, views * b, orders * d, x),
            EXACT};
}

inline Problem closed_box(Random& rng) {
    const int b = pick(rng, 1, 9), w1 = pick(rng, 2, 9), w2 = -pick(rng, 1, 6), p = pick(rng, 2, 9),
              q = pick(rng, 2, 7);
    const int x = p * w1 + q * w2 + b;
    return {f("A closed box computes x W + b with two inputs and one output. You ask it three times: box(0, 0) = {}, "
              "box(1, 0) = {} and box(0, 1) = {}. What does box({}, {}) answer?",
              b, b + w1, b + w2, p, q),
            static_cast<double>(x), "",
            f("The bias is box(0, 0) = {}. Subtract it from the other two answers: the weights are {} and {}.\n{} × {} "
              "+ {} × ({}) + {} = {}",
              b, w1, w2, p, w1, q, w2, b, x),
            EXACT};
}

inline Problem calls_needed(Random& rng) {
    const int n = pick(rng, 2, 90) * 8, m = pick(rng, 2, 60);
    return {f("A layer computes x W + b with {} inputs and {} outputs. You cannot look inside, you can only call it. "
              "How many calls do you need at least until you know its answer for every input?",
              n, m),
            static_cast<double>(n + 1), "calls",
            f("One call with all inputs 0 gives b. One call per basis vector gives one row of W each: {} + 1 = "
              "{}.\nFewer are not enough: each output has {} weights and 1 bias, and every call gives one equation "
              "for them.",
              n, n + 1, n),
            EXACT};
}

inline Problem linear_or_not(Random& rng) {
    const int a = pick(rng, 2, 9);
    if (rng.below(2) == 0)
        return {"Which of these functions respects adding and scaling, so that it can be written as a matrix?",
                0,
                "",
                f("f(0, 0) must be (0, 0): x + {} fails.\nTwice the input must give twice the output: {}xy becomes 4 "
                  "times as large.\nf(1, 0) + f(-1, 0) must be f(0, 0): max(0, x) gives 1 + 0.\n"
                  "Only (x − {}y, 2x) passes. Its matrix has the rows f(1, 0) = (1, 2) and f(0, 1) = (-{}, 0).",
                  a, a, a, a),
                EXACT,
                {f("f(x, y) = (x − {}y, 2x)", a), f("f(x, y) = (x + {}, y)", a), f("f(x, y) = ({}xy, y)", a),
                 f("f(x, y) = (max(0, x), {}y)", a)}};
    return {f("A layer has a bias of {}, and all its weights are different from 0. You double all inputs. What happens "
              "to the output?",
              a),
            0,
            "",
            "x W doubles, b does not. The layer is affine, not linear.",
            EXACT,
            {"Only the part x W doubles, the bias stays the same.", "It doubles.", "It stays the same.",
             "The bias doubles, the rest stays the same."}};
}

// ---------------------------------------------------------------- matrix multiplication

inline Problem one_cell(Random& rng) {
    int A[2][2], B[2][2];
    for (auto& row : A)
        for (int& v : row) v = pick(rng, -3, 6);
    for (auto& row : B)
        for (int& v : row) v = pick(rng, -3, 6);
    const int i = pick(rng, 1, 2), j = pick(rng, 1, 2), p = A[i - 1][0], q = A[i - 1][1], r = B[0][j - 1],
              s = B[1][j - 1];
    return {f("A has the rows ({}, {}) and ({}, {}). B has the rows ({}, {}) and ({}, {}). Which number stands in row "
              "{}, column {} of AB?",
              A[0][0], A[0][1], A[1][0], A[1][1], B[0][0], B[0][1], B[1][0], B[1][1], i, j),
            static_cast<double>(p * r + q * s), "",
            f("Row {} of A is ({}, {}). Column {} of B is ({}, {}).\n{} × {} + {} × {} = {} + {} = {}", i, p, q, j, r,
              s, p, factor(r), factor(q), factor(s), p * r, factor(q * s), p * r + q * s),
            EXACT};
}

inline Problem cheap_brackets(Random& rng) {
    const int r = 1 << pick(rng, 1, 5), d = r * pick(rng, 2, 40) * 4;
    const double x = d / (2.0 * r);
    return {f("LoRA computes x A B for a row x with {} numbers. A has the shape ({}, {}) and B has the shape ({}, {}). "
              "The product AB is stored too. How many times fewer multiplications does (xA)B need than x(AB)?",
              d, d, r, r, d),
            x, "times",
            f("(xA)B: {} × {} + {} × {} = {:,}.\nx(AB): {} × {} = {:,}.\nThe ratio is {:,} / {:,} = {:.4g}. The "
              "results are the same: brackets change only the work.",
              d, r, r, d, 2 * d * r, d, d, static_cast<i64>(d) * d, static_cast<i64>(d) * d, 2 * d * r, x),
            EXACT};
}

inline Problem other_order(Random& rng) {
    const int n = pick(rng, 2, 5), k = pick(rng, 6, 9), m = pick(rng, 10, 14);
    return {f("A has the shape ({}, {}) and B has the shape ({}, {}). AB has the shape ({}, {}). What do you know "
              "about BA?",
              n, k, k, m, n, m),
            0,
            "",
            f("For BA the inner sizes would be {} (columns of B) and {} (rows of A). They differ, so the product does "
              "not exist.",
              m, n),
            EXACT,
            {f("It does not exist, because {} and {} are different.", m, n), "It is the same matrix as AB.",
             f("It has the shape ({}, {}).", m, n), f("It has the shape ({}, {}).", k, k)}};
}

// ---------------------------------------------------------------- transpose, reshape, broadcasting

inline Problem place_in_memory(Random& rng) {
    const int a = pick(rng, 2, 5), b = pick(rng, 2, 8), c = pick(rng, 3, 12), i = pick(rng, 0, a - 1),
              j = pick(rng, 0, b - 1), k = pick(rng, 0, c - 1);
    const int x = (i * b + j) * c + k;
    return {f("An array has the shape ({}, {}, {}) and lies in memory with the last index moving fastest. At which "
              "position is the entry [{}, {}, {}]? Everything is counted from 0.",
              a, b, c, i, j, k),
            static_cast<double>(x), "",
            f("The strides are {} × {} = {}, then {}, then 1.\n{} × {} + {} × {} + {} = {}", b, c, b * c, c, i, b * c,
              j, c, k, x),
            EXACT};
}

inline Problem reshape_or_transpose(Random& rng) {
    const int n = pick(rng, 2, 5), m = n + pick(rng, 1, 4), i = pick(rng, 1, m), j = pick(rng, 1, n);
    const bool flip = rng.below(2) == 0;
    const int x = flip ? (j - 1) * m + i : (i - 1) * n + j;
    return {f("The numbers 1, 2, 3, ..., {} fill a table with {} rows and {} columns, row after row. You {} it to {} "
              "rows and {} columns. Which number is now in row {}, column {}? (Counted from 1.)",
              n * m, n, m, flip ? "TRANSPOSE" : "RESHAPE", m, n, i, j),
            static_cast<double>(x), "",
            flip ? f("Transposing swaps row and column: it is the number in row {}, column {} of the old table.\n({} − "
                     "1) × {} + {} = {}",
                     j, i, j, m, i, x)
                 : f("Reshaping keeps the order in memory. The new rows have {} numbers, and {} full rows come before "
                     "row {}.\n{} × {} + {} = {}",
                     n, i - 1, i, i - 1, n, j, x),
            EXACT};
}

inline Problem cache_per_token(Random& rng) {
    const int layers = pick(rng, 3, 20) * 4, heads = 1 << pick(rng, 1, 5), size = rng.below(2) ? 64 : 128,
              bytes = rng.below(2) ? 2 : 1;
    const i64 x = 2LL * layers * heads * size * bytes;
    return {f("For every token a model stores an array of the shape (2, {}, {}, {}): keys and values, layers, heads, "
              "numbers per head. Each number takes {} byte{}. How many bytes does one token need?",
              layers, heads, size, bytes, bytes == 1 ? "" : "s"),
            static_cast<double>(x), "bytes",
            f("Multiply all sizes, then the bytes per number:\n2 × {} × {} × {} × {} = {:,} bytes", layers, heads, size,
              bytes, x),
            EXACT};
}

inline Problem which_shape_fits(Random& rng) {
    const int n = pick(rng, 5, 60), d = n + pick(rng, 1, 90);
    if (rng.below(2) == 0)
        return {f("X has the shape ({}, {}): {} examples in rows. You want to subtract from every row its own mean. "
                  "Which shape must the array of means have?",
                  n, d, n),
                0,
                "",
                f("Shapes are aligned at the right. ({}, 1) keeps one number per row and repeats it along the row. "
                  "({},) would be aligned with the {} columns.",
                  n, n, d),
                EXACT,
                {f("({}, 1)", n), f("({},)", n), f("({},)", d), f("(1, {})", d)}};
    return {f("Z has the shape ({}, {}): {} examples with {} outputs each. Which shape must the bias have, so that Z + "
              "b adds the same bias to every example?",
              n, d, n, d),
            0,
            "",
            f("Aligned at the right, ({},) meets the {} outputs. The missing axis is repeated for all {} examples.", d,
              d, n),
            EXACT,
            {f("({},)", d), f("({},)", n), f("({}, 1)", n), f("({}, {})", d, n)}};
}

// ---------------------------------------------------------------- special matrices

inline Problem ones_in_a_mask(Random& rng) {
    const int a = pick(rng, 3, 14), b = pick(rng, 3, 14);
    const auto triangle = [](int n) { return n * (n + 1) / 2; };
    if (rng.below(2) == 0)
        return {f("A causal mask for {} tokens has a 1 where a token may look: at itself and at all earlier tokens. "
                  "How many of the {} cells are 1?",
                  a + b, (a + b) * (a + b)),
                static_cast<double>(triangle(a + b)), "",
                f("Token 1 sees 1 token, token 2 sees 2, and so on: 1 + 2 + ... + {} = {} × {} / 2 = {}", a + b, a + b,
                  a + b + 1, triangle(a + b)),
                EXACT};
    return {f("Two chats with {} and {} tokens are packed into one sequence. Every token may look at itself and at "
              "earlier tokens of its OWN chat. How many cells of the {} × {} mask are 1?",
              a, b, a + b, a + b),
            static_cast<double>(triangle(a) + triangle(b)), "",
            f("The mask is block-diagonal: a triangle for each chat, 0 everywhere else.\n{} × {} / 2 + {} × {} / 2 = "
              "{} + {} = {}",
              a, a + 1, b, b + 1, triangle(a), triangle(b), triangle(a) + triangle(b)),
            EXACT};
}

inline Problem partial_sum(Random& rng) {
    const int p = pick(rng, 2, 9), q = pick(rng, 2, 9), a = pick(rng, 1, 9), b = pick(rng, 1, 9), c = pick(rng, 1, 9),
              d = pick(rng, 1, 9);
    return {f("x = ({}, {}) is multiplied by a matrix with the rows ({}, {}) and ({}, {}). GPU 0 holds row 1, GPU 1 "
              "holds row 2. Each computes its part, then the parts are added. What is the FIRST number of the result?",
              p, q, a, b, c, d),
            static_cast<double>(p * a + q * c), "",
            f("GPU 0: {} × ({}, {}) = ({}, {}).\nGPU 1: {} × ({}, {}) = ({}, {}).\nAdded: ({}, {}).", p, a, b, p * a,
              p * b, q, c, d, q * c, q * d, p * a + q * c, p * b + q * d),
            EXACT};
}

// ---------------------------------------------------------------- linear equations and inverses

inline Problem lost_disks(Random& rng) {
    const int a = pick(rng, 2, 60), b = pick(rng, 2, 60), k = pick(rng, 2, 6);
    return {
        f("Two numbers a and b were stored on four disks: a, b, a + b and a + {}b. The first two disks are dead. The "
          "third holds {} and the fourth holds {}. What is a?",
          k, a + b, a + k * b),
        static_cast<double>(a), "",
        f("Subtract the third from the fourth: {}b = {} − {} = {}{}.\nThen a = {} − {} = {}",
          k == 2 ? "" : f("{}", k - 1), a + k * b, a + b, (k - 1) * b, k == 2 ? "" : f(", so b = {}", b), a + b, b, a),
        EXACT};
}

inline Problem determinant(Random& rng) {
    const int p = pick(rng, -4, 9), q = pick(rng, -4, 9), r = pick(rng, 1, 9), t = pick(rng, 1, 9), x = p * t - q * r;
    return {f("A matrix has the rows ({}, {}) and ({}, {}). Compute the determinant, the number that tells whether the "
              "matrix has an inverse.",
              p, q, r, t),
            static_cast<double>(x), "",
            f("Multiply along the main diagonal, then subtract the product of the other diagonal:\n{} × {} − {} × {} = "
              "{} − {} = {}\nThis is {}: the matrix has {} inverse.",
              p, t, factor(q), r, p * t, factor(q * r), x, x == 0 ? "0" : "not 0", x == 0 ? "no" : "an"),
            EXACT};
}

// ---------------------------------------------------------------- independence and rank

inline Problem when_dependent(Random& rng) {
    const int a = pick(rng, 2, 9), b = pick(rng, 2, 12), k = pick(rng, 2, 9);
    return {f("For which value of t are the vectors ({}, {}) and ({}, t) NOT independent?", a, b, a * k, k * b),
            static_cast<double>(k * b), "",
            f("One of them must be a multiple of the other. {} is {} times {}, so t must be {} times {}: {}.\nCheck: "
              "the determinant {}·t − {}·{} is 0 exactly then.",
              a * k, k, a, k, b, k * b, a, b, a * k),
            EXACT};
}

inline Problem rank_of_a_product(Random& rng) {
    const int n = pick(rng, 3, 60) * 8, m = pick(rng, 3, 60) * 8, r = pick(rng, 1, 40) * 4;
    const int x = std::min({n, m, r});
    return {f("A matrix is the product of two matrices with the shapes ({}, {}) and ({}, {}). What is the largest rank "
              "it can have?",
              n, r, r, m),
            static_cast<double>(x), "",
            f("A product has at most the rank of its weakest factor, and a factor has at most as many independent rows "
              "as its shorter side.\nThe smallest of {}, {} and {} is {}.",
              n, r, m, x),
            EXACT};
}

// ---------------------------------------------------------------- outer products and low rank

inline Problem lora_numbers(Random& rng) {
    const int in = pick(rng, 2, 48) * 64, out = pick(rng, 2, 48) * 64, r = 1 << pick(rng, 1, 5);
    const i64 x = static_cast<i64>(r) * (in + out);
    return {
        f("A layer has {} inputs and {} outputs. How many numbers does a LoRA adapter with rank {} store for it?", in,
          out, r),
        static_cast<double>(x), "numbers",
        f("A has the shape ({}, {}) and B has the shape ({}, {}).\n{} × ({} + {}) = {:,}. The full matrix has {:,}.",
          in, r, r, out, r, in, out, x, static_cast<i64>(in) * out),
        EXACT};
}

inline Problem sum_of_outer_products(Random& rng) {
    int u[2], v[2], p[2], q[2];
    for (int* list : {u, v, p, q})
        for (int k = 0; k < 2; ++k) list[k] = pick(rng, -2, 7);
    const int i = pick(rng, 1, 2), j = pick(rng, 1, 2), x = u[i - 1] * v[j - 1] + p[i - 1] * q[j - 1];
    return {f("A table is the sum of two outer products: the column ({}, {}) times the row ({}, {}), plus the column "
              "({}, {}) times the row ({}, {}). Which number stands in row {}, column {}?",
              u[0], u[1], v[0], v[1], p[0], p[1], q[0], q[1], i, j),
            static_cast<double>(x), "",
            f("In each table the cell is number {} of the column times number {} of the row.\n{} × {} + {} × {} = {} + "
              "{} = {}",
              i, j, u[i - 1], factor(v[j - 1]), factor(p[i - 1]), factor(q[j - 1]), u[i - 1] * v[j - 1],
              factor(p[i - 1] * q[j - 1]), x),
            EXACT};
}

// ---------------------------------------------------------------- shapes

inline Problem size_of_a_result(Random& rng) {
    const int B = pick(rng, 2, 16), T = pick(rng, 3, 32), C = pick(rng, 2, 12) * 8, k = pick(rng, 2, 4);
    const i64 x = static_cast<i64>(B) * T * k * C;
    return {f("An array of the shape (B, T, C) = ({}, {}, {}) is multiplied by a matrix of the shape (C, {}C) = ({}, "
              "{}). How many numbers does the result have?",
              B, T, C, k, C, k * C),
            static_cast<double>(x), "numbers",
            f("The inner sizes are both C = {}. They disappear. B stays as the stack.\nThe result has the shape (B, T, "
              "{}C) = ({}, {}, {}): {:,} numbers.",
              C, k, B, T, k * C, x),
            EXACT};
}

inline Problem name_the_shape(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "q and k both have the shape (B, nh, T, hs). Which line computes one score for every pair of tokens in "
            "every head?",
            0,
            "",
            "The inner sizes must both be hs, because a score is a dot product of hs numbers. (B, nh, T, hs) @ (B, nh, "
            "hs, T) = (B, nh, T, T).",
            EXACT,
            {"q @ (k with its last two axes swapped)", "q @ k", "(q with its last two axes swapped) @ k", "q * k"}};
    if (choice == 1)
        return {
            "You must cut an array of the shape (B, T, C) into nh heads, so that every head sees a piece of every "
            "token. What do you do?",
            0,
            "",
            "A reshape keeps the order in memory. The C numbers of one token must first be cut into (nh, hs). Only "
            "then may the axes of tokens and heads change places.",
            EXACT,
            {"Reshape to (B, T, nh, hs), then swap the axes of T and nh.", "Reshape to (B, nh, T, hs).",
             "Reshape to (B, nh, hs, T).", "Transpose to (B, C, T), then reshape to (B, nh, T, hs)."}};
    return {"Z = X W with X: (N, D) and W: (D, K). dZ has the shape of Z. Which expression can be the gradient of W?",
            0,
            "",
            "The gradient must have the shape (D, K). Xᵀ dZ has (D, N) @ (N, K) = (D, K). The other lines do not fit "
            "or have another shape.",
            EXACT,
            {"Xᵀ @ dZ", "X @ dZ", "dZ @ Xᵀ", "dZᵀ @ X"}};
}

inline std::vector<review::Kind> problems() {
    return {{"matrices#a-matrix-is-a-function", "load-of-a-mix", load_of_a_mix},
            {"matrices#a-matrix-is-a-function", "closed-box", closed_box},
            {"matrices#a-matrix-is-a-function", "calls-needed", calls_needed},
            {"matrices#a-matrix-is-a-function", "linear-or-not", linear_or_not},
            {"matrices#matrix-multiplication", "one-cell", one_cell},
            {"matrices#matrix-multiplication", "cheap-brackets", cheap_brackets},
            {"matrices#matrix-multiplication", "other-order", other_order},
            {"matrices#transpose-reshape-and-broadcasting", "place-in-memory", place_in_memory},
            {"matrices#transpose-reshape-and-broadcasting", "reshape-or-transpose", reshape_or_transpose},
            {"matrices#transpose-reshape-and-broadcasting", "cache-per-token", cache_per_token},
            {"matrices#transpose-reshape-and-broadcasting", "which-shape-fits", which_shape_fits},
            {"matrices#special-matrices", "ones-in-a-mask", ones_in_a_mask},
            {"matrices#special-matrices", "partial-sum", partial_sum},
            {"matrices#linear-equations-and-inverses", "lost-disks", lost_disks},
            {"matrices#linear-equations-and-inverses", "determinant", determinant},
            {"matrices#independence-and-rank", "when-dependent", when_dependent},
            {"matrices#independence-and-rank", "rank-of-a-product", rank_of_a_product},
            {"matrices#outer-products-and-low-rank-matrices", "lora-numbers", lora_numbers},
            {"matrices#outer-products-and-low-rank-matrices", "sum-of-outer-products", sum_of_outer_products},
            {"matrices#check-any-expression-by-its-shapes", "size-of-a-result", size_of_a_result},
            {"matrices#check-any-expression-by-its-shapes", "name-the-shape", name_the_shape}};
}

}  // namespace matrices
