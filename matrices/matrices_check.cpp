/// Checks every formula and every number of matrices/README.md: by hand, by listing all cases, or with
/// random matrices. If the text says it, this program computes it.
#include <cmath>
#include <functional>
#include <numbers>
#include <set>

#include "common/check.hpp"
#include "common/linalg.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"
#include "matrices/shape_rules.hpp"

using namespace lab;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool same(const ArrD& a, const ArrD& b, double tolerance = 1e-9) {
    return a.shape() == b.shape() && max_abs_diff(a, b) <= tolerance;
}
template <class F>
bool throws(F fn) {
    try {
        fn();
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

/// The rule of the README, written as three loops. `steps` counts the multiplications.
ArrD times(const ArrD& A, const ArrD& B, i64* steps = nullptr) {
    ArrD C({A.dim(0), B.dim(1)});
    for (i64 i = 0; i < A.dim(0); ++i)
        for (i64 j = 0; j < B.dim(1); ++j)
            for (i64 k = 0; k < A.dim(1); ++k) {
                C(i, j) += A(i, k) * B(k, j);
                if (steps) ++*steps;
            }
    return C;
}

/// The matrix of any linear function: one row per basis vector.
ArrD matrix_of(const std::function<ArrD(const ArrD&)>& fn, i64 inputs) {
    std::vector<ArrD> rows;
    for (i64 i = 0; i < inputs; ++i) rows.push_back(fn(eye(inputs).row(i)));
    return stack(rows);
}

/// Gauss-Jordan elimination on [G | I] with row swaps. `product` becomes the product of the pivots, with
/// a minus sign for every swap. Returns the right half.
ArrD gauss_jordan(ArrD G, double& product) {
    const i64 n = G.dim(0);
    ArrD right = eye(n);
    product = 1;
    for (i64 c = 0; c < n; ++c) {
        i64 p = c;
        for (i64 r = c; r < n; ++r)
            if (std::abs(G(r, c)) > std::abs(G(p, c))) p = r;
        if (p != c) {
            for (ArrD* half : {&G, &right})
                for (i64 j = 0; j < n; ++j) std::swap((*half)(p, j), (*half)(c, j));
            product = -product;
        }
        const double pivot = G(c, c);
        product *= pivot;
        for (i64 r = 0; r < n; ++r) {
            const double k = r == c ? 0 : G(r, c) / pivot;
            for (ArrD* half : {&G, &right})
                for (i64 j = 0; j < n; ++j) (*half)(r, j) -= k * (*half)(c, j);
        }
        for (ArrD* half : {&G, &right})
            for (i64 j = 0; j < n; ++j) (*half)(c, j) /= pivot;
    }
    return right;
}

/// The determinant from its definition with permutations, to compare with elimination.
double det_by_permutations(const ArrD& A) {
    std::vector<i64> p(static_cast<std::size_t>(A.dim(0)));
    std::iota(p.begin(), p.end(), 0);
    double total = 0;
    do {
        double term = 1;
        for (std::size_t i = 0; i < p.size(); ++i) {
            term *= A(static_cast<i64>(i), p[i]);
            for (std::size_t j = 0; j < i; ++j)
                if (p[j] > p[i]) term = -term;
        }
        total += term;
    } while (std::next_permutation(p.begin(), p.end()));
    return total;
}

/// Multiplication of bytes in GF(256), as in the blob_storage module.
int byte_times(int a, int b) {
    int out = 0;
    for (; b; b >>= 1, a = a & 0x80 ? (a << 1) ^ 0x11d : a << 1)
        if (b & 1) out ^= a;
    return out;
}

ArrD rotation(double t) { return ArrD::of({{std::cos(t), std::sin(t)}, {-std::sin(t), std::cos(t)}}); }

/// Attention of one query over some pairs of a key and a value.
ArrD attend(const ArrD& q, const ArrD& K, const ArrD& V) { return matmul(softmax(matmul(K, q)), V); }

/// The mean squared error of a network x -> tanh(x W1) W2 during training, one number per step.
std::vector<double> train(const ArrD& X, const ArrD& Y, ArrD W1, ArrD W2) {
    std::vector<double> losses;
    for (int step = 0; step < 50; ++step) {
        const ArrD H = tanh(matmul(X, W1)), error = matmul(H, W2) - Y;
        losses.push_back(mean(square(error)));
        const ArrD dH = matmul(error, W2.t()) * (1.0 - H * H);
        W2 -= matmul(H.t(), error) * 0.01;
        W1 -= matmul(X.t(), dH) * 0.01;
    }
    return losses;
}

}  // namespace

int main() {
    Checks checks("Matrices");
    Generator rng(0);
    const ArrD A = ArrD::of({{3, 1, 0}, {1, 4, 2}}), B = ArrD::of({{1, 0}, {2, 3}, {1, 1}}), x = ArrD::of({10, 2});

    checks.section("1. A matrix is a function");
    checks.report("10 page views and 2 orders: 32, 18 and 4 operations",
                  same(matmul(x, A), ArrD::of({32, 18, 4})) &&
                      same(x[0] * A.row(0) + x[1] * A.row(1), ArrD::of({32, 18, 4})) && A(1, 1) == 4);
    const auto shop = [](const ArrD& in) { return ArrD::of({3 * in[0] + in[1], in[0] + 4 * in[1], 2 * in[1]}); };
    checks.report("two tests give the whole table", same(matrix_of(shop, 2), A));
    bool linear = true, rebuilt = true;
    for (int run = 0; run < 200; ++run) {
        const ArrD W = randn(rng, {4, 3}), u = randn(rng, {4}), v = randn(rng, {4});
        const double c = rng.normal(0, 3);
        const auto fn = [&](const ArrD& in) { return matmul(in, W); };
        linear &= same(fn(u + v), fn(u) + fn(v)) && same(fn(u * c), fn(u) * c);
        // A linear function that is not written as a matrix: running totals, then differences to the end.
        const auto odd = [](const ArrD& in) { return cumsum(in) * 2.0 - in[in.size() - 1]; };
        rebuilt &= same(matmul(u, matrix_of(odd, 4)), odd(u));
    }
    checks.report("every matrix respects adding and scaling (200 random ones)", linear);
    checks.report("a linear function that is written as a loop equals the matrix of its 4 tests", rebuilt);
    checks.report("figure: rows (2, 1) and (−1, 1) send (2, 1) to (3, 3)",
                  same(matmul(ArrD::of({2, 1}), ArrD::of({{2, 1}, {-1, 1}})), ArrD::of({3, 3})));
    const ArrD bias = ArrD::of({5, 0, 0});
    const auto affine = [&](const ArrD& in) { return shop(in) + bias; };
    checks.report("health checks: (37, 18, 4), and twice the traffic gives (69, 36, 8), not (74, 36, 8)",
                  same(affine(x), ArrD::of({37, 18, 4})) && same(affine(x * 2.0), ArrD::of({69, 36, 8})) &&
                      same(affine(x) * 2.0, ArrD::of({74, 36, 8})));
    const ArrD b = affine(ArrD::of({0, 0})), W3 = matrix_of(affine, 2) - b;
    checks.report("three calls give W and b of an affine function", same(b, bias) && same(W3, A));
    // Another box with the same two answers f(0, 0) and f(1, 0): two calls cannot tell them apart.
    const auto other = [&](const ArrD& in) { return affine(in) + in[1] * ArrD::of({7, 7, 7}); };
    checks.report("two calls are not enough: two boxes agree on (0, 0) and (1, 0), but not on (0, 1)",
                  same(affine(ArrD::of({0, 0})), other(ArrD::of({0, 0}))) &&
                      same(affine(ArrD::of({1, 0})), other(ArrD::of({1, 0}))) &&
                      !same(affine(ArrD::of({0, 1})), other(ArrD::of({0, 1}))));
    const ArrD cost = ArrD::of({1, 2, 1});
    checks.report("costs backwards: 5 ms per page view, 11 ms per order", same(matmul(A, cost), ArrD::of({5, 11})));
    checks.report("a copy forwards is a sum backwards",
                  same(matmul(ArrD::of({7}), ArrD::of({{1, 1}})), ArrD::of({7, 7})) &&
                      near(matmul(ArrD::of({{1, 1}}), ArrD::of({3, 4}))[0], 7));
    checks.report("your turn: layer(2, 3) = (8, 16)",
                  same(matmul(ArrD::of({2, 3}), ArrD::of({{2, 1}, {1, 5}})) + ArrD::of({1, -1}), ArrD::of({8, 16})));
    int by_bits = 0;
    for (int a = 0; a < 256; ++a)
        for (int c = 0; c < 256; ++c) {
            int sum = 0;
            for (int j = 0; j < 8; ++j)
                if (c >> j & 1) sum ^= byte_times(a, 1 << j);
            by_bits += sum == byte_times(a, c);
        }
    bool adds = true;
    for (int a = 0; a < 256; ++a)
        for (int c = 0; c < 256; ++c)
            for (int e = 0; e < 256; ++e) adds &= byte_times(a, c ^ e) == (byte_times(a, c) ^ byte_times(a, e));
    checks.report("bytes: 8 test bytes decide 'times a' (65,536 checks), and all 16.8 million triples agree",
                  by_bits == 65536 && adds && 256 * 256 * 256 == 16777216);

    checks.section("2. Matrix multiplication");
    const ArrD P = matmul(A, B);
    checks.report("AB has the rows (5, 3) and (11, 14)", same(P, ArrD::of({{5, 3}, {11, 14}})) && same(times(A, B), P));
    checks.report("two steps and one step both give (72, 58)",
                  same(matmul(matmul(x, A), B), ArrD::of({72, 58})) && same(matmul(x, P), ArrD::of({72, 58})));
    checks.report("the rule is the matrix of 'first A, then B'",
                  same(matrix_of([&](const ArrD& in) { return matmul(matmul(in, A), B); }, 2), P));
    i64 steps = 0;
    const ArrD big = times(randn(rng, {100, 64}), randn(rng, {64, 10}), &steps);
    checks.report("(100, 64)(64, 10) needs 64,000 multiplications and gives (100, 10)",
                  steps == 64000 && big.shape() == Shape{100, 10});
    const ArrD L = randn(rng, {1, 512}), down = randn(rng, {512, 8}), up = randn(rng, {8, 512}),
               ready = matmul(down, up);
    i64 narrow_work = 0, full_work = 0;
    const ArrD first = times(times(L, down, &narrow_work), up, &narrow_work), second = times(L, ready, &full_work);
    checks.report("(xA)B = x(AB), with 2dr and d² multiplications",
                  same(first, second, 1e-9) && narrow_work == 2 * 512 * 8 && full_work == 512 * 512);
    checks.report("for d = 4096 and r = 8: 65,536 against 16,777,216, 256 times less",
                  2 * 4096 * 8 == 65536 && 4096 * 4096 == 16777216 && 16777216 / 65536 == 256);
    const ArrD S = ArrD::of({{2, 0}, {0, 1}}), T = ArrD::of({{0, 1}, {-1, 0}});
    checks.report("ST and TS are different",
                  same(matmul(S, T), ArrD::of({{0, 2}, {-1, 0}})) && same(matmul(T, S), ArrD::of({{0, 1}, {-2, 0}})));
    const ArrD corners = ArrD::of({{0, 0}, {2, 0}, {0, 3}, {2, 3}}), st = matmul(corners, matmul(S, T)),
               ts = matmul(corners, matmul(T, S));
    checks.report("the letter F becomes 4 high (stretch first) or 6 long (turn first)",
                  near(max(st.col(1)) - min(st.col(1)), 4) && near(max(ts.col(0)) - min(ts.col(0)), 6));
    const ArrD M = randn(rng, {5, 4}), N = randn(rng, {5, 4}), K = randn(rng, {4, 6}), v5 = randn(rng, {5});
    checks.report("x(M + N) = xM + xN, so an adapter can be merged",
                  same(matmul(v5, M + N), matmul(v5, M) + matmul(v5, N)));
    bool views = true;
    ArrD layers({5, 6});
    for (i64 i = 0; i < 5; ++i) views &= same(matmul(M, K).row(i), matmul(M.row(i), K));
    for (i64 j = 0; j < 6; ++j) views &= same(matmul(M, K).col(j), matmul(M, K.col(j)));
    for (i64 k = 0; k < 4; ++k) layers += outer(M.col(k), K.row(k));
    checks.report("cell, row, column and sum over k give the same product",
                  views && same(layers, matmul(M, K)) && near(matmul(M, K)(2, 3), dot(M.row(2), K.col(3))));
    const ArrD a2 = ArrD::of({{1, 2}, {0, 1}}), b2 = ArrD::of({{3, 0}, {1, 1}});
    checks.report("your turn: AB = 5 2 / 1 1 and BA = 3 6 / 1 3, and the element-wise product is another one",
                  same(matmul(a2, b2), ArrD::of({{5, 2}, {1, 1}})) &&
                      same(matmul(b2, a2), ArrD::of({{3, 6}, {1, 3}})) && !same(a2 * b2, matmul(a2, b2)));
    const ArrD W1 = randn(rng, {3, 5}), W2 = randn(rng, {5, 2}), b1 = randn(rng, {5}), b3 = randn(rng, {2}),
               X3 = randn(rng, {7, 3});
    checks.report("two layers with biases are one affine layer",
                  same(matmul(matmul(X3, W1) + b1, W2) + b3, matmul(X3, matmul(W1, W2)) + (matmul(b1, W2) + b3)));
    checks.report("70 billion weights: 140 billion operations per token", near(2 * 70e9, 140e9));

    checks.section("3. Transpose, reshape and broadcasting");
    const ArrD six = ArrD::of({{1, 2, 3}, {4, 5, 6}});
    checks.report("reshape keeps the line 1 2 3 4 5 6, transpose makes 1 4 2 5 3 6",
                  same(six.reshape({3, 2}), ArrD::of({{1, 2}, {3, 4}, {5, 6}})) &&
                      same(six.t(), ArrD::of({{1, 4}, {2, 5}, {3, 6}})) &&
                      six.t().vec() == std::vector<double>{1, 4, 2, 5, 3, 6});
    const ArrD tokens = arange(1, 9).reshape({2, 4}), wrong = tokens.reshape({2, 2, 2}),
               right = tokens.reshape({2, 2, 2}).swapaxes(0, 1);
    checks.report("heads: the direct reshape gives head 0 the token 1 2 3 4, the swap gives it 1 2 and 5 6",
                  wrong.row(0).vec() == std::vector<double>{1, 2, 3, 4} &&
                      right.row(0).vec() == std::vector<double>{1, 2, 5, 6} && wrong.shape() == right.shape());
    const ArrD line = arange(0, 24).reshape({2, 3, 4});
    bool strides = true;
    for (i64 i = 0; i < 2; ++i)
        for (i64 j = 0; j < 3; ++j)
            for (i64 k = 0; k < 4; ++k) strides &= line(i, j, k) == static_cast<double>(12 * i + 4 * j + k);
    checks.report("shape (2, 3, 4): entry [i, j, k] lies at 12i + 4j + k, and [1, 2, 3] at 23",
                  strides && line(1, 2, 3) == 23);
    checks.report("figure: a bias for every row, a mean for every row",
                  same(six + ArrD::of({10, 20, 30}), ArrD::of({{11, 22, 33}, {14, 25, 36}})) &&
                      same(six - mean(six, 1, true), ArrD::of({{-1, 0, 1}, {-1, 0, 1}})));
    const ArrD batch = randn(rng, {3, 5, 4}), Wm = randn(rng, {4, 6}), out = matmul(batch, Wm);
    bool each = out.shape() == Shape{3, 5, 6};
    for (i64 i = 0; i < 3; ++i) each &= same(out.row(i), matmul(batch.row(i), Wm));
    checks.report("a stack: every table is multiplied by the same matrix", each);
    checks.report("(AB)ᵀ = BᵀAᵀ, and a layer in rows equals the same layer in columns",
                  same(matmul(M, K).t(), matmul(K.t(), M.t())) && same(matmul(x, A), matmul(A.t(), x)));
    checks.report("72 ms forwards and backwards: (xW)·y = x·(yWᵀ)",
                  near(dot(matmul(x, A), cost), 72) && near(dot(x, matmul(cost, A.t())), 72));
    const std::vector<i64> order = {4, 0, 3, 1, 2};
    checks.report("shuffled rows come out shuffled, and their sum does not change",
                  same(matmul(M.take(order), K), matmul(M, K).take(order)) &&
                      same(sum(matmul(M.take(order), K), 0), sum(matmul(M, K), 0)));
    const ArrD words = randn(rng, {3, 8}), Wq = randn(rng, {8, 4}), Wk = randn(rng, {8, 4}),
               Wv = randn(rng, {8, 4});  // dog, bites, man
    const auto sentence = [&](const std::vector<i64>& ids) {
        const ArrD s = words.take(ids);
        return attend(matmul(words.row(1), Wq), matmul(s, Wk), matmul(s, Wv));  // what "bites" collects
    };
    checks.report("attention without positions gives 'bites' the same output in both sentences",
                  same(sentence({0, 1, 2}), sentence({2, 1, 0})));
    const ArrD square3 = ArrD::of({{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}), means = mean(square3, 1);
    checks.report("the trap: with N = D the means (N) are subtracted from the columns",
                  same(square3 - means, ArrD::of({{-1, -3, -5}, {2, 0, -2}, {5, 3, 1}})) &&
                      same(square3 - mean(square3, 1, true), ArrD::of({{-1, 0, 1}, {-1, 0, 1}, {-1, 0, 1}})) &&
                      throws([&] { return six - mean(six, 1); }));
    checks.report("the trap with D = 1: (5, 1) − (5) gives a table of the shape (5, 5)",
                  (ones({5, 1}) - ones({5})).shape() == Shape{5, 5});
    checks.report("your turn: (64) and (32, 1) fit (8, 32, 64), (8, 32) does not",
                  broadcast_shape({8, 32, 64}, {64}) == Shape{8, 32, 64} &&
                      broadcast_shape({8, 32, 64}, {32, 1}) == Shape{8, 32, 64} &&
                      throws([] { return broadcast_shape({8, 32, 64}, {8, 32}); }));
    const ArrD c1 = randn(rng, {6, 3}), c2 = randn(rng, {2, 6}), cx = randn(rng, {3}), cb = randn(rng, {6});
    checks.report("your turn: h = W₁x + b, y = W₂h in the row style",
                  same(matmul(c2, matmul(c1, cx) + cb), matmul(matmul(cx, c1.t()) + cb, c2.t())));

    checks.section("4. Special matrices");
    const ArrD Perm = ArrD::of({{0, 1, 0}, {0, 0, 1}, {1, 0, 0}}), photo = ArrD::of({5, 7, 9}), w = ArrD::of({1, 2, 3});
    checks.report("the photo (5, 7, 9) becomes (9, 5, 7), the weights 3, 1, 2, and the output stays 46",
                  same(matmul(photo, Perm), ArrD::of({9, 5, 7})) && same(matmul(Perm.t(), w), ArrD::of({3, 1, 2})) &&
                      near(dot(photo, w), 46) && near(dot(matmul(photo, Perm), matmul(Perm.t(), w)), 46) &&
                      same(matmul(Perm, Perm.t()), eye(3)));
    const std::vector<i64> places = rng.permutation(12);
    const ArrD Shuffle = one_hot(ArrI::from(places), 12), photos = randn(rng, {40, 12}), target = randn(rng, {40, 2}),
               start1 = randn(rng, {12, 6}) * 0.3, start2 = randn(rng, {6, 2}) * 0.3;
    const auto plain = train(photos, target, start1, start2),
               scrambled = train(matmul(photos, Shuffle), target, matmul(Shuffle.t(), start1), start2);
    double gap = 0;
    for (std::size_t k = 0; k < plain.size(); ++k) gap = worse(gap, std::abs(plain[k] - scrambled[k]));
    checks.report("a network learns scrambled photos exactly as well, step by step",
                  gap < 1e-12 && plain.back() < plain.front(),
                  f("loss {:.3f} → {:.3f}, largest difference {:.0e}", plain.front(), plain.back(), gap));
    const ArrD Q = qr(randn(rng, {6, 6})).Q, long_x = randn(rng, {6});
    checks.report("orthogonal: QQᵀ = I = QᵀQ, and every length stays the same",
                  same(matmul(Q, Q.t()), eye(6)) && same(matmul(Q.t(), Q), eye(6)) &&
                      near(norm(matmul(long_x, Q)), norm(long_x)));
    const double t = 0.7;
    checks.report("a rotation: row 1 is where (1, 0) goes, and the transpose turns back",
                  same(rotation(t).row(0), ArrD::of({std::cos(t), std::sin(t)})) &&
                      same(rotation(t).t(), rotation(-t)) && same(matmul(rotation(t), rotation(t).t()), eye(2)) &&
                      same(rotation(std::numbers::pi / 2), T, 1e-15));
    const ArrD row = ArrD::of({{1, 2}}), G4 = ArrD::of({{1, 2}, {3, 4}});
    checks.report("two GPUs by columns: 7 and 10; by rows: (1, 2) + (6, 8)",
                  near(matmul(row, G4.slice(0, 1, 1))[0], 7) && near(matmul(row, G4.slice(1, 2, 1))[0], 10) &&
                      same(matmul(row.slice(0, 1, 1), G4.slice(0, 1)), ArrD::of({{1, 2}})) &&
                      same(matmul(row.slice(1, 2, 1), G4.slice(1, 2)), ArrD::of({{6, 8}})));
    checks.report(
        "block rules for random blocks",
        same(matmul(M.slice(0, 1, 1), K.slice(0, 1)) + matmul(M.slice(1, 4, 1), K.slice(1, 4)), matmul(M, K)) &&
            same(concat<double>({matmul(M, K.slice(0, 2, 1)), matmul(M, K.slice(2, 6, 1))}, 1), matmul(M, K)));
    ArrD D = eye(4), Dinv = eye(4);
    D(2, 2) = 50;
    Dinv(2, 2) = 1.0 / 50;
    checks.report("(VD)(D⁻¹W) = VW", same(matmul(matmul(M, D), matmul(Dinv, K)), matmul(M, K)));
    const ArrD diag = ArrD::of({{2, 0}, {0, 10}});
    checks.report("a diagonal matrix scales rows from the left and columns from the right",
                  same(matmul(diag, ones({2, 2})), ArrD::of({{2, 2}, {10, 10}})) &&
                      same(matmul(ones({2, 2}), diag), ArrD::of({{2, 10}, {2, 10}})));
    int packed = 0, single = 0;
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            single += j <= i;
            packed += j <= i && i / 3 == j / 3;
        }
    checks.report("your turn: 12 ones for two packed chats, 21 for one chat",
                  packed == 12 && single == 21 && single - packed == 9);
    double spread = 0;
    const ArrD q2 = randn(rng, {2}), k2 = randn(rng, {2});
    const auto score = [&](double m, double n) {
        return dot(matmul(q2, rotation(0.3 * m)), matmul(k2, rotation(0.3 * n)));
    };
    for (int m = 0; m < 9; ++m)
        for (int n = 0; n < 9; ++n) spread = worse(spread, std::abs(score(m, n) - score(m + 5, n + 5)));
    checks.report("RoPE scores form a Toeplitz table: only the distance counts", spread < 1e-12);
    ArrD bag({1, 2048});
    for (i64 k = 0; k < 14; ++k) bag(0, 140 * k + 3) = 1;
    const ArrD table = randn(rng, {2048, 16});
    ArrD added({1, 16});
    for (i64 k = 0; k < 14; ++k) added += table.slice(140 * k + 3, 140 * k + 4);
    checks.report("sparse: adding 14 rows equals the product with 2,048 features", same(added, matmul(bag, table)));

    checks.section("5. Linear equations and inverses");
    const ArrD G = ArrD::of({{1, 1}, {1, 2}}), s = ArrD::of({10, 17});
    checks.report(
        "a + b = 10, a + 2b = 17: a = 3 and b = 7",
        same(solve(G, s), ArrD::of({3, 7})) && same(matmul(ArrD::of({{2, -1}, {-1, 1}}), s), ArrD::of({3, 7})));
    const ArrD disks = ArrD::of({{1, 0}, {0, 1}, {1, 1}, {1, 2}}), stored = matmul(disks, ArrD::of({3, 7}));
    std::vector<double> minors;
    bool back = true;
    for (i64 i = 0; i < 4; ++i)
        for (i64 j = i + 1; j < 4; ++j) {
            const ArrD left = disks.take({i, j});
            minors.push_back(std::round(det(left)));
            back &= same(solve(left, stored.take({i, j})), ArrD::of({3, 7}));
        }
    checks.report("all six pairs of disks give the data back; determinants 1, 1, 2, −1, −1, 1",
                  back && minors == std::vector<double>{1, 1, 2, -1, -1, 1}, repr(minors));
    const ArrD bad = ArrD::of({{1, 1}, {2, 2}});
    checks.report("the bad design: determinant 0, and (3, 7) and (4, 6) both fit",
                  near(det(bad), 0) && same(matmul(bad, ArrD::of({3, 7})), ArrD::of({10, 20})) &&
                      same(matmul(bad, ArrD::of({4, 6})), ArrD::of({10, 20})) && throws([&] { return inverse(bad); }));
    bool two_by_two = true, zero_direction = true;
    for (int run = 0; run < 300; ++run) {
        const double p = rng.normal(0, 2), q = rng.normal(0, 2), r = rng.normal(0, 2), u = rng.normal(0, 2),
                     d = p * u - q * r;
        two_by_two &=
            same(ArrD::of({{u, -q}, {-r, p}}) / d, inverse(ArrD::of({{p, q}, {r, u}})), 1e-6 / std::min(1.0, d * d));
        const ArrD flat = ArrD::of({{p, q}, {p * r, q * r}});  // the second row is r times the first
        zero_direction &= same(matmul(flat, ArrD::of({q, -p})), ArrD::of({0, 0}), 1e-9);
    }
    checks.report("the formula for a 2 × 2 inverse (300 random matrices)", two_by_two);
    checks.report("determinant 0: adding (q, −p) to a solution gives another one", zero_direction);
    double product = 0, worst = 0;
    bool both_sides = true;
    for (int run = 0; run < 100; ++run) {
        const ArrD R = randn(rng, {4, 4}), E = gauss_jordan(R, product);
        worst = worse(worst, std::abs(product - det_by_permutations(R)));
        both_sides &= same(matmul(E, R), eye(4), 1e-6) && same(matmul(R, E), eye(4), 1e-6);
    }
    checks.report("the determinant is the product of the pivots (4 × 4, compared with the sum over permutations)",
                  worst < 1e-9, f("largest difference {:.0e}", worst));
    checks.report("Gauss-Jordan gives an inverse that works from both sides",
                  both_sides && same(gauss_jordan(G, product), ArrD::of({{2, -1}, {-1, 1}})));
    const ArrD side1 = ArrD::of({3, 1}), side2 = ArrD::of({1, 2}), slid2 = side2 - side1 / 3.0,
               slid1 = side1 - 3.0 / 5 * slid2;
    checks.report("area: the sides (3, 1) and (1, 2) slide to (3, 0) and (0, 5/3), a rectangle with the area 5",
                  same(slid2, ArrD::of({0, 5.0 / 3})) && same(slid1, ArrD::of({3, 0})) &&
                      near(slid1[0] * slid2[1], 5) && near(det(ArrD::of({{3, 1}, {1, 2}})), 5));
    checks.report("swapped rows: the determinant 5 becomes −5", near(det(ArrD::of({{1, 2}, {3, 1}})), -5));
    checks.report("parallel lines: a + b = 10 and 2a + 2b = 30 have determinant 0 and no solution (20 is not 30)",
                  near(det(bad), 0) && matrix_rank(bad) == 1 && matrix_rank(ArrD::of({{1, 1, 10}, {2, 2, 30}})) == 2);
    const ArrD first_zero = ArrD::of({{0, 1}, {2, 3}});
    checks.report("a 0 in the place of a pivot: swap first, then it works",
                  same(matmul(gauss_jordan(first_zero, product), first_zero), eye(2)) && near(product, -2) &&
                      near(det(first_zero), -2));
    checks.report("your turn: x = 3 and y = 2, determinant −9",
                  same(solve(ArrD::of({{1, 3}, {2, -3}}), ArrD::of({9, 0})), ArrD::of({3, 2})) &&
                      near(det(ArrD::of({{1, 3}, {2, -3}})), -9) && near(2 * 3 / 9.0, 2 / 3.0));

    checks.section("6. Independence and rank");
    const ArrD traffic = ArrD::of({{3, 2, 1}, {5, 3, 2}, {8, 5, 3}}), C = traffic.slice(1, 3, 1),
               R = ArrD::of({{1, 1, 0}, {1, 0, 1}});
    checks.report("the traffic table has rank 2 and is the product CR",
                  matrix_rank(traffic) == 2 && same(matmul(C, R), traffic) &&
                      same(traffic.row(0) + traffic.row(1), traffic.row(2)) &&
                      same(traffic.col(1) + traffic.col(2), traffic.col(0)));
    checks.report("elimination leaves the rows (3, 2, 1) and (0, −1/3, 1/3)",
                  same(traffic.row(1) - 5.0 / 3 * traffic.row(0), ArrD::of({0, -1.0 / 3, 1.0 / 3})) &&
                      same(traffic.row(2) - 8.0 / 3 * traffic.row(0), ArrD::of({0, -1.0 / 3, 1.0 / 3})));
    const ArrD any = matmul(randn(rng, {50, 3}), traffic);
    checks.report("the first output is always the sum of the other two", same(any.col(0), any.col(1) + any.col(2)));
    bool weakest = true, flips = true, kept = true, few = true;
    for (int run = 0; run < 60; ++run) {
        const i64 ra = rng.integers(1, 7), rb = rng.integers(1, 7);
        const ArrD F1 = matmul(randn(rng, {8, ra}), randn(rng, {ra, 7})),
                   F2 = matmul(randn(rng, {7, rb}), randn(rng, {rb, 9}));
        weakest &=
            matrix_rank(F1) == ra && matrix_rank(F2) == rb && matrix_rank(matmul(F1, F2), 1e-9) <= std::min(ra, rb);
        flips &= matrix_rank(F1.t(), 1e-9) == matrix_rank(F1, 1e-9);
        kept &= matrix_rank(matmul(F1, randn(rng, {7, 7})), 1e-9) == ra;
        few &=
            matrix_rank(matmul(randn(rng, {ra + 1, ra}), randn(rng, {ra, 9})), 1e-9) <= ra;  // r + 1 mixes of r vectors
    }
    checks.report("rank(AB) ≤ the smaller rank (60 random products)", weakest);
    checks.report("rows and columns give the same rank", flips);
    checks.report("an invertible factor does not change the rank", kept);
    checks.report("r + 1 mixes of r vectors are never independent", few);
    const ArrD Wa = matmul(randn(rng, {128, 64}), randn(rng, {64, 128}));
    checks.report("(128, 64)(64, 128): 16,384 numbers, none of them 0, rank 64",
                  Wa.size() == 16384 && min(abs(Wa)) > 0 && matrix_rank(Wa, 1e-9) == 64);
    const auto block = [&] { return matmul(randn(rng, {48, 8}), randn(rng, {8, 32})); };
    const ArrD b8 = block();
    checks.report("three blocks of rank 8 side by side: 24; twice the same block: 8",
                  matrix_rank(concat<double>({block(), block(), block()}, 1), 1e-9) == 24 &&
                      matrix_rank(concat<double>({b8, b8}, 1), 1e-9) == 8);
    const ArrD flat = ArrD::of({{2, 1}, {-1, -0.5}});
    std::set<std::pair<double, double>> spots;
    for (int i = -2; i <= 2; ++i)
        for (int j = -2; j <= 2; ++j) spots.insert({2.0 * i - j, i - 0.5 * j});
    checks.report("figure: rank 1 leaves 13 of 25 points",
                  matrix_rank(flat) == 1 && spots.size() == 13 && near(det(flat), 0));
    checks.report("a little noise gives the traffic table full rank",
                  matrix_rank(traffic + randn(rng, {3, 3}) * 0.01) == 3);
    checks.report("your turn: disks 1, 4 and 5 have rank 2",
                  matrix_rank(ArrD::of({{1, 0, 0}, {1, 1, 1}, {0, 1, 1}})) == 2);

    checks.section("7. Outer products and low-rank matrices");
    const ArrD one = outer(ArrD::of({1, 2, 3}), ArrD::of({4, 5})), two = outer(ArrD::of({1, 0, 1}), ArrD::of({1, -1}));
    checks.report("the two tables, their sum, and the sum as a product",
                  same(one, ArrD::of({{4, 5}, {8, 10}, {12, 15}})) &&
                      same(one + two, ArrD::of({{5, 4}, {8, 10}, {13, 14}})) &&
                      same(matmul(ArrD::of({{1, 1}, {2, 0}, {3, 1}}), ArrD::of({{4, 5}, {1, -1}})), one + two));
    checks.report("ranks 1, 1 and 2", matrix_rank(one) == 1 && matrix_rank(two) == 1 && matrix_rank(one + two) == 2);
    checks.report(
        "LoRA with r = 8 on 4096 × 4096: 65,536 numbers, 0.39%; on 128 × 128: 12.5%",
        8 * (4096 + 4096) == 65536 && near(65536 / 16777216.0, 0.0039, 5e-5) && near(8.0 * 256 / (128 * 128), 0.125));
    const ArrD X = randn(rng, {32, 9}), W0 = randn(rng, {9, 5}), Y = randn(rng, {32, 5});
    const auto loss = [&](const ArrD& W) { return 0.5 * sum(square(matmul(X, W) - Y)); };
    const ArrD g = matmul(X, W0) - Y;
    ArrD as_sum({9, 5}), measured({9, 5});
    for (i64 k = 0; k < 32; ++k) as_sum += outer(X.row(k), g.row(k));
    for (i64 k = 0; k < measured.size(); ++k) {
        ArrD plus = W0, minus = W0;
        plus[k] += 1e-5;
        minus[k] -= 1e-5;
        measured[k] = (loss(plus) - loss(minus)) / 2e-5;
    }
    checks.report("a gradient is a sum of outer products, one per example (compared with measured slopes)",
                  same(as_sum, measured, 1e-6) && same(as_sum, matmul(X.t(), g)));
    const ArrD members = ArrD::of({{2, 0}, {0, 2}, {1, 1}}), films = ArrD::of({{2, 0}, {1, 1}, {0, 2}, {2, 1}});
    checks.report("ratings from two hidden tastes: a table of rank 2",
                  matrix_rank(matmul(members, films.t())) == 2 && near(matmul(members, films.t())(2, 3), 3));
    const SVD id = svd(eye(64));
    double missing = 0;
    for (i64 k = 8; k < 64; ++k) missing += id.S[k] * id.S[k];
    checks.report("the identity cannot be copied with rank 8: 94% of its length is missing",
                  near(std::sqrt(missing / 64), std::sqrt(56.0 / 64)) && near(std::sqrt(56.0 / 64), 0.935, 1e-3));
    checks.report("your turn: 61,440 numbers, 2.6%, and 61,440 multiplications",
                  16 * (768 + 3072) == 61440 && 768 * 3072 == 2359296 && near(61440 / 2359296.0, 0.026, 5e-4) &&
                      768 * 16 + 16 * 3072 == 61440);

    checks.section("8. Shapes");
    using shape_rules::Reader;
    using shape_rules::Size;
    using shape_rules::Sizes;
    const auto gives = [](const std::string& text, const std::string& shape) {
        const auto r = Reader::result(text);
        return r && show(*r) == shape;
    };
    checks.report("(B, T, C) @ (C, 3C) = (B, T, 3C)",
                  gives("(B, T, C) @ (C, 3C)", "(B, T, 3C)") && gives("(B,T,C)@(C,3*C)+(3C,)", "(B, T, 3C)"));
    checks.report("LLaMA's shared keys: (B, kv, g, T, hs) @ (B, kv, 1, hs, T) = (B, kv, g, T, T)",
                  gives("(B, kv, g, T, hs) @ (B, kv, 1, hs, T)", "(B, kv, g, T, T)"));
    checks.report("refused: q @ k without a flip, means of the shape (N), a lost factor in a reshape",
                  !Reader::result("(B, nh, T, hs) @ (B, nh, T, hs)") && !Reader::result("(N, D) - (N,)") &&
                      !Reader::result("(B, T, C) -> (B, T, nh, C)") && gives("(N, D) - (N, 1)", "(N, D)"));
    checks.report("(B, T, C) → heads → scores → (B, T, C)",
                  gives("(B, T, C) -> (B, T, nh, C/nh)", "(B, T, nh, C/nh)") &&
                      gives("(B, T, nh, C/nh).swap(1, 2)", "(B, nh, T, C/nh)") &&
                      gives("(B, nh, T, hs) @ (B, nh, T, hs)^T + (T, T)", "(B, nh, T, T)") &&
                      gives("((B, nh, T, T) @ (B, nh, T, C/nh)).swap(1, 2) -> (B, T, C)", "(B, T, C)"));
    checks.report(
        "a plain list is a row on the left and a column on the right: (N, C) @ (C,) = (N,), (C,) @ (C, m) = (m,)",
        gives("(N, C) @ (C,)", "(N,)") && gives("(C,) @ (C, m)", "(m,)") && gives("(N, 1) - (N,)", "(N, N)"));
    checks.report("text that is no expression is refused",
                  throws([] { Reader::run("(B, T"); }) && throws([] { Reader::run("B, T"); }) &&
                      throws([] { Reader::run("(B, T) @"); }) && throws([] { Reader::run("(0, T)"); }) &&
                      throws([] { Reader::run("(B, T) (T, C)"); }));
    int products = 0, sums = 0, agree = 0;
    const int trials = 4000;
    for (int run = 0; run < trials; ++run) {  // random small shapes: the rules and the real library must agree
        Shape sa, sb;
        for (i64 k = rng.integers(1, 5); k > 0; --k) sa.push_back(rng.integers(1, 4));
        for (i64 k = rng.integers(1, 5); k > 0; --k) sb.push_back(rng.integers(1, 4));
        const auto sizes = [](const Shape& s) {
            Sizes out;
            for (const i64 n : s) out.push_back(Size(n));
            return out;
        };
        const auto compare = [&](const shape_rules::Verdict& rule, const std::function<Shape()>& real, int& fitting) {
            bool ok = true;
            Shape got;
            try {
                got = real();
            } catch (const std::invalid_argument&) {
                ok = false;
            }
            fitting += ok;
            agree += rule.fits == ok && (!ok || rule.shape == sizes(got));
        };
        compare(
            shape_rules::product(sizes(sa), sizes(sb)), [&] { return matmul(ArrD(sa), ArrD(sb)).shape(); }, products);
        compare(shape_rules::broadcast(sizes(sa), sizes(sb)), [&] { return (ArrD(sa) + ArrD(sb)).shape(); }, sums);
    }
    checks.report("the rules agree with the matrix library on 4,000 random pairs of shapes", agree == 2 * trials,
                  f("{} products and {} sums fit", products, sums));
    const i64 nb = 2, nt = 5, nc = 12, nh = 3, hs = nc / nh;  // sizes that are all different
    const ArrD xs = randn(rng, {nb, nt, nc}), Wqkv = randn(rng, {nc, 3 * nc}), Wo = randn(rng, {nc, nc});
    const ArrD qkv = matmul(xs, Wqkv);
    const auto heads = [&](i64 part) {
        return qkv.slice(part * nc, (part + 1) * nc, 2).reshape({nb, nt, nh, hs}).swapaxes(1, 2);
    };
    const ArrD scores = matmul(heads(0), heads(1).swapaxes(-1, -2)) + triu(full({nt, nt}, -1e9), 1),
               mixed = matmul(softmax(scores), heads(2)),
               result = matmul(mixed.swapaxes(1, 2).reshape({nb, nt, nc}), Wo);
    checks.report("the figure with real arrays: (2, 5, 12) → (2, 5, 36) → (2, 3, 5, 4) → (2, 3, 5, 5) → (2, 5, 12)",
                  qkv.shape() == Shape{2, 5, 36} && heads(0).shape() == Shape{2, 3, 5, 4} &&
                      scores.shape() == Shape{2, 3, 5, 5} && mixed.shape() == Shape{2, 3, 5, 4} &&
                      result.shape() == Shape{2, 5, 12});
    int fitting = 0;
    std::string found;
    const std::vector<std::pair<std::string, std::string>> pieces = {
        {"X", "(N, D)"}, {"Xᵀ", "(D, N)"}, {"dZ", "(N, K)"}, {"dZᵀ", "(K, N)"}};
    for (const auto& [name1, s1] : pieces)
        for (const auto& [name2, s2] : pieces)
            if (gives(s1 + " @ " + s2, "(D, K)")) {
                ++fitting;
                found = name1 + " " + name2;
            }
    checks.report("only one product has the shape of W", fitting == 1 && found == "Xᵀ dZ", found);

    checks.section("9. Mixed practice");
    checks.report("1: 12", near(4 * 3 + 2 * -1 + 2, 12));
    checks.report("2: 20,000 against 1,000,000, 50 times more",
                  1000 * 10 + 10 * 1000 == 20000 && 1000 * 1000 / 20000 == 50);
    int choices = 0;
    for (int bits = 0; bits < 64; ++bits) choices += std::popcount(static_cast<unsigned>(bits)) == 4;
    checks.report("4: 15 ways to keep 4 of 6 disks", choices == 15);
    checks.report("5: determinants −2, −2 and 2", near(det(ArrD::of({{1, 1}, {1, -1}})), -2) &&
                                                      near(det(ArrD::of({{1, 1}, {2, 0}})), -2) &&
                                                      near(det(ArrD::of({{1, -1}, {2, 0}})), 2));
    checks.report("6: 163,840 numbers, 327,680 bytes per token, 1.31 GB for 4,000 tokens",
                  2 * 80 * 8 * 128 == 163840 && 163840 * 2 == 327680 && 327680LL * 4000 == 1310720000LL);
    ArrD memory = randn(rng, {6});
    const double before = norm(memory);
    for (int k = 0; k < 50; ++k) memory = matmul(memory, Q * 0.9);
    checks.report("7: after 50 steps 0.5% of the length is left; with 1.1 it is 117 times as long",
                  near(norm(memory) / before, std::pow(0.9, 50)) && near(std::pow(0.9, 50), 0.005, 2e-4) &&
                      near(std::pow(1.1, 50), 117, 0.5));
    ArrD monitor({6, 5});
    for (i64 i = 0; i < 6; ++i) {
        const double r = static_cast<double>(rng.integers(50, 100)), good = static_cast<double>(rng.integers(10, 50));
        monitor.set_row(i, ArrD::of({r, good, r - good, 2 * good + 5 * (r - good), (r - good) / r}));
    }
    checks.report("8: five columns, rank 3", matrix_rank(monitor) == 3);
    checks.report("9: (100, 44) and (100, 100)", gives("(100, 44) @ (44, 1)", "(100, 1)") &&
                                                     gives("(100, 100) @ (100, 1)", "(100, 1)") &&
                                                     gives("(1, 44) @ (44, 100) + (1, 100) @ (100, 100)", "(1, 100)"));
    checks.report("10: a batch of 32 gives a gradient of rank 32",
                  matrix_rank(matmul(randn(rng, {48, 32}), randn(rng, {32, 48})), 1e-9) == 32);
    return checks.finish();
}
