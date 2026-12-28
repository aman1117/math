/// Checks every formula and every number of backprop/README.md. Each matrix gradient is computed three
/// times: from one single entry with loops, as a matrix product, and by nudging (central differences).
#include <array>
#include <functional>

#include "backprop/backward.hpp"
#include "common/check.hpp"
#include "common/linalg.hpp"

using namespace backprop;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool same(const ArrD& a, const ArrD& b, double tolerance = 1e-9) {
    return a.shape() == b.shape() && max_abs_diff(a, b) <= tolerance;
}
/// Does a formula fit a measurement? The error is shown in the report.
bool fits(const ArrD& formula, const ArrD& measurement) { return relative_error(formula, measurement) < 1e-7; }
std::string error(const ArrD& a, const ArrD& b) { return f("relative error {:.0e}", relative_error(a, b)); }

/// Central difference of a function of one variable.
double slope(const std::function<double(double)>& fn, double x, double step = 1e-5) {
    return (fn(x + step) - fn(x - step)) / (2 * step);
}

ArrD diag(const ArrD& v) {
    ArrD m({v.size(), v.size()});
    for (i64 i = 0; i < v.size(); ++i) m(i, i) = v[i];
    return m;
}
ArrD row(std::initializer_list<double> v) { return ArrD::of(v).reshape({1, static_cast<i64>(v.size())}); }

/// The table of all slopes of y = fn(x), measured: one row per output, one column per input.
ArrD measured_table(const std::function<ArrD(const ArrD&)>& fn, ArrD x, double step = 1e-5) {
    const i64 outputs = fn(x).size();
    ArrD J({outputs, x.size()});
    for (i64 j = 0; j < x.size(); ++j) {
        const double old = x[j];
        x[j] = old + step;
        const ArrD up = fn(x);
        x[j] = old - step;
        const ArrD down = fn(x);
        x[j] = old;
        for (i64 i = 0; i < outputs; ++i) J(i, j) = (up[i] - down[i]) / (2 * step);
    }
    return J;
}

void tiny_network(Checks& checks) {
    checks.section("0. Before you start, and the tiny network");
    checks.report("the self-test: slope 24, and the row (7, 2)",
                  near(slope([](double x) { return (3 * x + 1) * (3 * x + 1); }, 1), 24, 1e-6) &&
                      same(matmul(row({1, 2}), ArrD::of({{1, 0}, {3, 1}})), row({7, 2})));
    Net net;
    ArrD x = X;
    const Values v = forward(net, x);
    checks.report("forward pass", same(v.Z, ArrD::of({{3, 1}, {1, -3}, {-3, 1}})) &&
                                      same(v.H, ArrD::of({{3, 1}, {1, 0}, {0, 1}})) &&
                                      same(v.S, ArrD::of({{3, 0}, {0, 0}, {0, 3}})));
    checks.report("the loss is 7.5", near(squared_error(v.S, Y), 7.5));
    const Grads g = backward(net, x, v, squared_error_grad(v.S, Y));
    checks.report("dS, dH, dZ as in the picture", same(g.S, ArrD::of({{3, -1}, {-1, 0}, {0, 2}})) &&
                                                      same(g.H, ArrD::of({{4, 1}, {-1, -1}, {-2, 4}})) &&
                                                      same(g.Z, ArrD::of({{4, 1}, {-1, 0}, {0, 4}})));
    checks.report("dW, db, dV, dc, dX as in the picture",
                  same(g.W, ArrD::of({{5, -3}, {6, -6}})) && same(g.b, ArrD::of({3, 5})) &&
                      same(g.V, ArrD::of({{8, -3}, {3, 1}})) && same(g.c, ArrD::of({2, 1})) &&
                      same(g.X, ArrD::of({{6, 3}, {-1, -1}, {8, -4}})));
    const auto loss = [&] { return squared_error(forward(net, x).S, Y); };
    checks.report("all 18 of them agree with a measurement",
                  fits(g.W, measured(loss, net.W)) && fits(g.b, measured(loss, net.b)) &&
                      fits(g.V, measured(loss, net.V)) && fits(g.c, measured(loss, net.c)) &&
                      fits(g.X, measured(loss, x)));
}

void partial_derivatives(Checks& checks) {
    checks.section("1. Partial derivatives and the gradient");
    const auto L = [](double a, double b) { return 0.5 * a * a + 2 * b * b; };
    checks.report("slopes 3 and 4 at (3, 1), loss 6.5",
                  near(slope([&](double a) { return L(a, 1); }, 3), 3, 1e-8) &&
                      near(slope([&](double b) { return L(3, b); }, 1), 4, 1e-8) && near(L(3, 1), 6.5));
    const std::vector<std::array<double, 4>> steps = {{0.01, 0, 6.530050, 3.0},
                                                      {0, 0.01, 6.540200, 4.0},
                                                      {0.006, 0.008, 6.550146, 5.0},
                                                      {0.008, -0.006, 6.500104, 0.0}};
    bool table = true;
    for (const auto& [a, b, after, per_unit] : steps)
        table &= near(std::hypot(a, b), 0.01) && near(L(3 + a, 1 + b), after, 5e-7) &&
                 near((L(3 + a, 1 + b) - 6.5) / 0.01, per_unit, 0.05);
    checks.report("the four steps of the table", table);
    const auto rest = [&](double k) { return L(3 + 0.006 * k, 1 + 0.008 * k) - L(3, 1) - 0.05 * k; };
    checks.report("slope times step misses 0.000146, and 100 times less for a step 10 times shorter",
                  near(rest(1), 0.000146) && near(rest(1), 0.5 * 0.006 * 0.006 + 2 * 0.008 * 0.008) &&
                      near(rest(1) / rest(0.1), 100, 1e-4));
    double best = -1e9, worst = 1e9, best_angle = 0;
    for (double t = 0; t < 2 * std::numbers::pi; t += 1e-4) {
        const double s = slope([&](double k) { return L(3 + k * std::cos(t), 1 + k * std::sin(t)); }, 0);
        if (s > best) {
            best = s;
            best_angle = t;
        }
        worst = std::min(worst, s);
    }
    checks.report("of all directions, the one of (3, 4) is best: slope 5; the opposite one is worst",
                  near(best, 5, 1e-6) && near(worst, -5, 1e-6) && near(std::tan(best_angle), 4.0 / 3, 1e-3));
    const auto cell = [](double fo, double m, double i, double g) { return fo * m + i * g; };
    checks.report("LSTM cell: slopes 2, 0.9, 0.4, 0.5",
                  near(slope([&](double q) { return cell(q, 2, 0.5, 0.4); }, 0.9), 2, 1e-8) &&
                      near(slope([&](double q) { return cell(0.9, q, 0.5, 0.4); }, 2), 0.9, 1e-8) &&
                      near(slope([&](double q) { return cell(0.9, 2, q, 0.4); }, 0.5), 0.4, 1e-8) &&
                      near(slope([&](double q) { return cell(0.9, 2, 0.5, q); }, 0.4), 0.5, 1e-8));
    const auto mix = [](double z, double n, double m) { return (1 - z) * n + z * m; };
    checks.report("GRU mix: slopes 0.75, 0.25, −1.2, and a change of −0.012",
                  near(slope([&](double q) { return mix(0.25, q, -0.4); }, 0.8), 0.75, 1e-8) &&
                      near(slope([&](double q) { return mix(0.25, 0.8, q); }, -0.4), 0.25, 1e-8) &&
                      near(slope([&](double q) { return mix(q, 0.8, -0.4); }, 0.25), -1.2, 1e-8) &&
                      near(mix(0.26, 0.8, -0.4) - mix(0.25, 0.8, -0.4), -0.012));
}

/// The gradient of input `unit` of layer `l`, by following every single path to the end.
double over_all_paths(const std::vector<ArrD>& W, const ArrD& end, std::size_t l, i64 unit, i64& paths) {
    if (l == W.size()) return ++paths, end[unit];
    double total = 0;
    for (i64 next = 0; next < W[l].dim(1); ++next)
        total += W[l](unit, next) * over_all_paths(W, end, l + 1, next, paths);
    return total;
}

void many_paths(Checks& checks, Generator& rng) {
    checks.section("2. The chain rule over many paths");
    const Net net;
    const ArrD first = X.slice(0, 1), y = Y.slice(0, 1);
    ArrD nudged = first;
    nudged(0, 0) = 1.01;
    const Values a = forward(net, first), b = forward(net, nudged);
    checks.report("nudge x1 to 1.01: 3.01, 1.02, 3.03, 0.03 and the loss 5 → 5.0609",
                  same(b.H, row({3.01, 1.02})) && same(b.S, row({3.03, 0.03})) && near(squared_error(a.S, y), 5) &&
                      near(squared_error(b.S, y), 5.0609));
    const auto paths_from = [&](i64 input) {
        std::vector<double> effects;
        for (i64 j = 0; j < 2; ++j)
            for (i64 k = 0; k < 2; ++k) effects.push_back(net.W(input, j) * net.V(j, k) * (a.S(0, k) - y(0, k)));
        return effects;
    };
    checks.report("the four paths of x1: 3 + 1 + 6 − 4 = 6", paths_from(0) == std::vector<double>{3, 1, 6, -4});
    checks.report("the four paths of x2: 3 + 1 − 3 + 2 = 3", paths_from(1) == std::vector<double>{3, 1, -3, 2});
    const Grads g = backward(net, first, a, squared_error_grad(a.S, y));
    checks.report("backwards: 4 and 1 at the hidden units, then 6 and 3",
                  same(g.H, row({4, 1})) && same(g.X, row({6, 3})));

    std::vector<ArrD> W;
    for (int l = 0; l < 6; ++l) W.push_back(randn(rng, {5, 5}));
    const ArrD end = randn(rng, {5});
    ArrD back = end.reshape({1, 5});
    for (std::size_t l = W.size(); l-- > 0;) back = matmul(back, W[l].t());
    i64 paths = 0;
    checks.report("6 random layers of 5 units: every single path, added up, equals one walk back",
                  near(over_all_paths(W, end, 0, 2, paths), back[2], 1e-9),
                  f("{:,} paths against {} connections", paths, 6 * 25));
    checks.report("10 matrices of 100 × 100: 10^18 paths, 100,000 connections",
                  near(std::pow(100, 9), 1e18, 1) && 10 * 100 * 100 == 100000);
    checks.report("the bias of unit 1 adds up 4 − 1 + 0 = 3",
                  near(4 - 1 + 0, 3) && near(backward(net, X, forward(net, X), forward(net, X).S - Y).b[0], 3));
    checks.report("w · w at 3: slope 3 + 3 = 6", near(slope([](double w) { return w * w; }, 3), 6, 1e-8));
}

void jacobians(Checks& checks, Generator& rng) {
    checks.section("3. Jacobians and why reverse mode is cheap");
    checks.report("a million runs of 4 ms take more than an hour", 1e6 * 0.004 / 3600 > 1);
    const Net net;
    const ArrD first = X.slice(0, 1), h = forward(net, first).H;
    const ArrD to_scores = measured_table([&](const ArrD& q) { return matmul(q, net.V) + net.c; }, h),
               to_hidden = measured_table([&](const ArrD& q) { return maximum(matmul(q, net.W) + net.b, 0.0); }, first);
    checks.report("both tables, measured slope by slope", same(to_scores, ArrD::of({{1, 1}, {-1, 2}}), 1e-8) &&
                                                              same(to_hidden, ArrD::of({{1, 1}, {2, -1}}), 1e-8));
    checks.report("the table of a layer is its transposed weight matrix",
                  same(to_hidden, net.W.t(), 1e-8) && same(to_scores, net.V.t(), 1e-8));
    const ArrD S = ArrD::of({{1, 1}, {-1, 2}}), H = ArrD::of({{1, 1}, {2, -1}});
    checks.report("from the loss: (3, −1) → (4, 1) → (6, 3)",
                  same(matmul(row({3, -1}), S), row({4, 1})) && same(matmul(row({4, 1}), H), row({6, 3})));
    checks.report(
        "from the inputs: a table (3, 0), (3, −3), then the same (6, 3)",
        same(matmul(S, H), ArrD::of({{3, 0}, {3, -3}})) && same(matmul(row({3, -1}), matmul(S, H)), row({6, 3})));
    checks.report("ten tables with n = 1000: 10^7 against about 9 · 10^9 multiplications, 900 times",
                  near((9e9 + 1e6) / (10 * 1e6), 900, 0.2));
    ArrD left = randn(rng, {1, 7});
    std::vector<ArrD> chain;
    for (int i = 0; i < 5; ++i) chain.push_back(randn(rng, {7, 7}));
    ArrD tables = chain[0], reverse = matmul(left, chain[0]);
    for (std::size_t i = 1; i < chain.size(); ++i) {
        tables = matmul(tables, chain[i]);
        reverse = matmul(reverse, chain[i]);
    }
    checks.report("a random chain gives the same row from both ends",
                  same(reverse, matmul(left, tables), 1e-9 * norm(reverse)));
    ArrD z = randn(rng, {6});
    const ArrD g = randn(rng, {1, 6}), slopes = 1.0 - tanh(z) * tanh(z),
               table = measured_table([](const ArrD& q) { return tanh(q); }, z);
    checks.report("tanh: the table is 0 outside the diagonal, so row times table is entry by entry",
                  same(table, diag(slopes), 1e-9) && same(matmul(g, table), g * slopes, 1e-9));
    checks.report(
        "your turn: (−1, 0) → (−1, −1) → ReLU → (−1, 0) → (−1, −1)",
        same(matmul(row({-1, 0}), S), row({-1, -1})) && same(matmul(row({-1, -1}) * row({1, 0}), H), row({-1, -1})));
}

void matrix_product(Checks& checks, Generator& rng) {
    checks.section("4. Gradient of a matrix product");
    checks.report("the weight w21: 8 − 2 + 0 = 6; the input 2 of example 1: 4 − 1 = 3",
                  2 * 4 + 2 * -1 + -2 * 0 == 6 && 4 * 1 + 1 * -1 == 3);
    const ArrD dz = ArrD::of({{4, 1}, {-1, 0}, {0, 4}}), w = Net{}.W;
    checks.report("the wrong product dZ W gives (5, 7) for example 1, with the same shape",
                  same(matmul(dz, w).slice(0, 1), row({5, 7})) && matmul(dz, w).shape() == matmul(dz, w.t()).shape());

    // Three different sizes, so that no wrong product fits by chance. The loss is a random mix of all entries of Z.
    const i64 N = 5, D = 4, K = 3;
    ArrD x = randn(rng, {N, D}), W = randn(rng, {D, K}), b = randn(rng, {K});
    const ArrD dZ = randn(rng, {N, K});
    const auto loss = [&] { return sum((matmul(x, W) + b) * dZ); };
    ArrD dW({D, K}), dX({N, D}), db({K});
    for (i64 i = 0; i < D; ++i)
        for (i64 j = 0; j < K; ++j)
            for (i64 n = 0; n < N; ++n) dW(i, j) += x(n, i) * dZ(n, j);
    for (i64 n = 0; n < N; ++n)
        for (i64 i = 0; i < D; ++i)
            for (i64 j = 0; j < K; ++j) dX(n, i) += dZ(n, j) * W(i, j);
    for (i64 j = 0; j < K; ++j)
        for (i64 n = 0; n < N; ++n) db[j] += dZ(n, j);
    checks.report("dW: single entries = Xᵀ dZ = measured",
                  same(dW, matmul(x.t(), dZ), 1e-12) && fits(dW, measured(loss, W)), error(dW, measured(loss, W)));
    checks.report("dX: single entries = dZ Wᵀ = measured",
                  same(dX, matmul(dZ, W.t()), 1e-12) && fits(dX, measured(loss, x)), error(dX, measured(loss, x)));
    checks.report("db: single entries = sum over the examples = measured",
                  same(db, sum(dZ, 0), 1e-12) && fits(db, measured(loss, b)), error(db, measured(loss, b)));
    // Two layers with the same input: a gate G = tanh(X W) times a value X W₂, as in SwiGLU.
    ArrD W2 = randn(rng, {D, K});
    const auto gated = [&] { return sum(tanh(matmul(x, W)) * matmul(x, W2) * dZ); };
    const ArrD gate = tanh(matmul(x, W)), d_gate = dZ * matmul(x, W2) * (1.0 - gate * gate), d_value = dZ * gate;
    const ArrD both = matmul(d_gate, W.t()) + matmul(d_value, W2.t());
    checks.report("the same X in two layers: the two products are added = measured", fits(both, measured(gated, x)),
                  error(both, measured(gated, x)));

    ArrD Q = randn(rng, {3, 5}), keys = randn(rng, {4, 5});
    const ArrD dS = randn(rng, {3, 4});
    const auto scores = [&] { return sum(matmul(Q, keys.t()) * dS); };
    ArrD dK({4, 5});
    for (i64 j = 0; j < 4; ++j)
        for (i64 k = 0; k < 5; ++k)
            for (i64 i = 0; i < 3; ++i) dK(j, k) += dS(i, j) * Q(i, k);
    checks.report("attention scores Q Kᵀ: dK = single entries = dSᵀ Q = measured",
                  same(dK, matmul(dS.t(), Q), 1e-12) && fits(dK, measured(scores, keys)),
                  error(dK, measured(scores, keys)));
    checks.report("... and dQ = dS K", fits(matmul(dS, keys), measured(scores, Q)));
    checks.report("your turn: the keys get (1, 2) and (−1, −2)",
                  same(matmul(row({1, -1}).t(), row({1, 2})), ArrD::of({{1, 2}, {-1, -2}})));
}

void softmax_and_cross_entropy(Checks& checks, Generator& rng) {
    checks.section("5. Gradient of softmax with cross-entropy");
    checks.report("e^1.61, e^1.10, e^0.69 are 5, 3, 2 (rounded)",
                  near(std::exp(1.61), 5, 0.01) && near(std::exp(1.10), 3, 0.01) && near(std::exp(0.69), 2, 0.01));
    ArrD s = log(ArrD::of({5, 3, 2}));
    const ArrD p = softmax(s), y = ArrD::of({0, 1, 0});
    const auto loss = [&] { return -std::log(softmax(s)[1]); };
    checks.report("probabilities 0.5, 0.3, 0.2 and the loss 1.204",
                  same(p, ArrD::of({0.5, 0.3, 0.2})) && near(loss(), 1.204, 5e-4));
    checks.report("raise score 1 by 0.01: 5.050, 10.050, 0.2985, the loss rises by 0.005",
                  near(5 * std::exp(0.01), 5.050, 5e-4) && near(3 / (5 * std::exp(0.01) + 5), 0.2985, 5e-5) &&
                      near(-std::log(3 / (5 * std::exp(0.01) + 5)) - loss(), 0.005, 5e-5));
    checks.report("measured slopes 0.5, −0.7, 0.2 = p − y",
                  same(measured(loss, s), ArrD::of({0.5, -0.7, 0.2}), 1e-8) && same(p - y, ArrD::of({0.5, -0.7, 0.2})));

    ArrD S = randn(rng, {6, 5});
    const ArrD truth = one_hot(randint(rng, 0, 5, {6}), 5);
    const auto batch = [&] { return cross_entropy(S, truth); };
    checks.report("random scores, averaged over N examples: (P − Y) / N = measured",
                  fits(cross_entropy_grad(S, truth), measured(batch, S)),
                  error(cross_entropy_grad(S, truth), measured(batch, S)));
    checks.report("the pushes on one example add up to 0", max(abs(sum(cross_entropy_grad(S, truth), 1))) < 1e-15);

    const auto table_of = [](const ArrD& q) { return diag(q) - outer(q, q); };
    const ArrD J = table_of(p);
    checks.report("the table diag(p) − p pᵀ",
                  same(J, ArrD::of({{0.25, -0.15, -0.10}, {-0.15, 0.21, -0.06}, {-0.10, -0.06, 0.16}})));
    checks.report(
        "... agrees with the measured table, and its rows add up to 0",
        same(J, measured_table([](const ArrD& q) { return softmax(q); }, s), 1e-9) && max(abs(sum(J, 1))) < 1e-15);
    const auto short_form = [](const ArrD& q, const ArrD& g) { return q * (g - dot(g, q)); };
    const ArrD g = ArrD::of({0, -1 / 0.3, 0}), any = randn(rng, {3});
    checks.report("row times table = p (g − Σ g p), for the logarithm and for a random row",
                  same(matmul(any, J), short_form(p, any)) && same(short_form(p, g), ArrD::of({0.5, -0.7, 0.2})) &&
                      near(dot(g, p), -1));
    const ArrD sure = softmax(s * 8.0);
    checks.report("scores 8 times as large: 0.983, and no slope above 0.02",
                  near(sure[0], 0.983, 5e-4) && max(abs(table_of(sure))) < 0.02);

    Net net;
    const Values v = forward(net, X);
    const ArrD push = softmax(v.S) - Y;
    checks.report("the tiny network: 0.95 (sure and wrong), 0.5 (undecided), 0.05 (sure and right)",
                  same(push, ArrD::of({{0.95, -0.95}, {-0.5, 0.5}, {0.05, -0.05}}), 5e-3));
    const Grads c = backward(net, X, v, push / 3.0);
    const auto net_loss = [&] { return cross_entropy(forward(net, X).S, Y); };
    checks.report("the same walk back with dS = (P − Y) / 3 agrees with a measurement",
                  fits(c.W, measured(net_loss, net.W)) && fits(c.b, measured(net_loss, net.b)) &&
                      fits(c.V, measured(net_loss, net.V)) && fits(c.c, measured(net_loss, net.c)));
    checks.report("the squared error sends (0, 2) to example 3", same((v.S - Y).slice(2, 3), row({0, 2})));
    ArrD four = log(ArrD::of({0.1, 0.6, 0.25, 0.05}));
    const ArrD answer = measured([&] { return -std::log(softmax(four)[2]); }, four);
    checks.report("your turn: (0.1, 0.6, −0.75, 0.05), sum 0",
                  same(answer, ArrD::of({0.1, 0.6, -0.75, 0.05}), 1e-8) && near(sum(answer), 0, 1e-8));
}

void normalisation(Checks& checks, Generator& rng) {
    checks.section("6. Gradients through normalisation");
    const ArrD z = ArrD::of({3, 4}), de = ArrD::of({2, 1}), e = unit(z);
    const ArrD along = e * dot(de, e), dz = unit_backward(z, de);
    checks.report(
        "e = (0.6, 0.8), part along it (1.2, 1.6), the rest (0.8, −0.6)",
        same(e, ArrD::of({0.6, 0.8})) && same(along, ArrD::of({1.2, 1.6})) && same(de - along, ArrD::of({0.8, -0.6})));
    checks.report("dz = (0.16, −0.12), at a right angle to z",
                  same(dz, ArrD::of({0.16, -0.12})) && near(dot(dz, z), 0));
    const ArrD after = ArrD::of({3.01, 4});
    checks.report("nudge to 3.01: length 5.0060, loss 2.0016, slope 0.16 and not 0.4",
                  near(norm(after), 5.0060, 5e-5) && near(dot(unit(after), de), 2.0016, 5e-5) &&
                      near((dot(unit(after), de) - 2) / 0.01, 0.16, 5e-4));
    checks.report("z twice as long: (0.08, −0.06)", same(unit_backward(ArrD::of({6, 8}), de), ArrD::of({0.08, -0.06})));

    ArrD x = randn(rng, {7}) * 2.0 + 1.0;
    const ArrD d = randn(rng, {7}), one = unit(x);
    ArrD single({7});  // the sum over the outputs, written out
    for (i64 j = 0; j < 7; ++j)
        for (i64 i = 0; i < 7; ++i) single[j] += d[i] * ((i == j ? 1.0 : 0.0) - one[i] * one[j]) / norm(x);
    const auto unit_loss = [&] { return dot(unit(x), d); };
    checks.report("unit vector: single entries = formula = measured",
                  same(single, unit_backward(x, d), 1e-12) && fits(single, measured(unit_loss, x)),
                  error(single, measured(unit_loss, x)));

    const ArrD token = ArrD::of({1, 1, 5, 5}), last = ArrD::of({0, 0, 0, 4}), n = layer_norm(token);
    checks.report("LayerNorm of 1, 1, 5, 5: mean 3, σ 2, result −1, −1, 1, 1",
                  near(mean(token), 3) && near(stddev(token), 2) && same(n, ArrD::of({-1, -1, 1, 1})));
    checks.report("its steps: (−1, −1, −1, 3), (0, 0, −2, 2), (0, 0, −1, 1)",
                  same(last - mean(last), ArrD::of({-1, -1, -1, 3})) && near(mean(last * n), 1) &&
                      same(last - mean(last) - n, ArrD::of({0, 0, -2, 2})) &&
                      same(layer_norm_backward(token, last), ArrD::of({0, 0, -1, 1})));
    const auto layer_loss = [&] { return dot(layer_norm(x), d); };
    const ArrD dx = layer_norm_backward(x, d);
    checks.report("LayerNorm, random numbers: formula = measured", fits(dx, measured(layer_loss, x)),
                  error(dx, measured(layer_loss, x)));
    const ArrD centred = x - mean(x);  // the two steps one after the other
    const ArrD du = unit_backward(centred, d * std::sqrt(7.0));
    checks.report("... = back through the division, then through the mean", same(dx, du - mean(du), 1e-12));
    checks.report("the gradient has no part along a shift, and none along a stretch",
                  near(sum(dx), 0, 1e-12) && near(dot(dx, x), 0, 1e-12));
    const auto rms_loss = [&] { return dot(rms_norm(x), d); };
    checks.report("RMSNorm: only the second step, = measured", fits(rms_norm_backward(x, d), measured(rms_loss, x)),
                  error(rms_norm_backward(x, d), measured(rms_loss, x)));
}

void long_products(Checks& checks, Generator& rng) {
    checks.section("7. Vanishing and exploding gradients");
    checks.report("0.54^80 is about 4 · 10^-22", near(std::pow(0.54, 80) / 4e-22, 1, 0.05));
    const std::vector<std::array<double, 4>> rows = {
        {0.5, 0.001, 9e-16, 8e-31}, {0.9, 0.35, 0.005, 0.00003}, {1, 1, 1, 1}, {1.1, 2.6, 117, 13781}};
    bool table = true;
    for (const auto& [q, ten, fifty, hundred] : rows)
        table &= near(std::pow(q, 10) / ten, 1, 0.05) && near(std::pow(q, 50) / fifty, 1, 0.05) &&
                 near(std::pow(q, 100) / hundred, 1, 0.15);
    checks.report("the table of factors", table);
    checks.report("ten sigmoids: at most 4^-10, about a millionth", near(std::pow(4, -10), 1e-6, 1e-7));
    double steepest = 0;
    for (double x = -8; x <= 8; x += 0.01)
        steepest = std::max(steepest, slope([](double q) { return 1 / (1 + std::exp(-q)); }, x));
    checks.report("the slope of a sigmoid is at most 1/4", steepest <= 0.25 + 1e-9 && steepest > 0.2499);
    double gelu = 0, silu = 0;
    for (double x = -8; x <= 8; x += 0.01) {
        gelu = std::max(gelu, slope([](double q) { return q * 0.5 * std::erfc(-q / std::numbers::sqrt2); }, x));
        silu = std::max(silu, slope([](double q) { return q / (1 + std::exp(-q)); }, x));
    }
    checks.report("the slopes of GELU and SiLU go up to 1.13 and 1.10",
                  near(gelu, 1.13, 5e-3) && near(silu, 1.10, 5e-3), f("{:.3f}, {:.3f}", gelu, silu));

    // 12 random tables: the length never grows faster than the largest stretch allows.
    bool bounded = true;
    double q = 0, length = 1;
    ArrD g = randn(rng, {1, 6});
    g /= norm(g);
    std::vector<ArrD> J;
    for (int i = 0; i < 12; ++i) {
        J.push_back(randn(rng, {6, 6}) * 0.3);
        q = std::max(q, svd(J.back()).S[0]);
    }
    for (std::size_t i = 0; i < J.size(); ++i) {
        g = matmul(g, J[i]);
        length *= q;
        bounded &= norm(g) <= length * (1 + 1e-12);
    }
    checks.report("after n tables the gradient is at most q^n times as long", bounded, f("q = {:.2f}", q));

    checks.report("ten layers with the slope 0.1: 10^-10 without shortcuts, 2.6 with them",
                  near(std::pow(0.1, 10) / 1e-10, 1) && near(std::pow(1.1, 10), 2.6, 0.01));
    double by_paths = 0;
    for (int mask = 0; mask < 1024; ++mask) {
        double product = 1;
        for (int layer = 0; layer < 10; ++layer) product *= mask >> layer & 1 ? 0.1 : 1;
        by_paths += product;
    }
    checks.report("1.1^10 is the sum over all 1,024 paths, one of which is 1", near(by_paths, std::pow(1.1, 10)));
    ArrD h = randn(rng, {1, 8});
    const ArrD W = randn(rng, {8, 8}), arriving = randn(rng, {1, 8}), a = tanh(matmul(h, W));
    const ArrD residual = arriving + matmul(arriving * (1.0 - a * a), W.t());
    const auto loss = [&] { return sum((h + tanh(matmul(h, W))) * arriving); };
    checks.report("residual layer: the gradient itself plus the share of the branch, = measured",
                  fits(residual, measured(loss, h)), error(residual, measured(loss, h)));
    const auto small = lengths_going_back(0.8, 50, 64, false), large = lengths_going_back(3, 50, 64, false),
               small_r = lengths_going_back(0.8, 50, 64, true), large_r = lengths_going_back(3, 50, 64, true);
    checks.report("50 random layers: small weights lose the gradient, large ones let it explode",
                  small.back() < 1e-4 && large.back() > 1e5, f("{:.0e} and {:.0e}", small.back(), large.back()));
    checks.report("... with shortcuts the length stays between 1 and about 2",
                  min(ArrD::from(small_r)) > 0.95 && max(ArrD::from(large_r)) < 2.1,
                  f("{:.2f} and {:.2f}", small_r.back(), large_r.back()));

    const ArrD big = ArrD::of({24, 7});
    checks.report("clip (24, 7) at 5: (4.8, 1.4), and cut to (5, 5)",
                  near(norm(big), 25) && same(clip_by_length(big, 5), ArrD::of({4.8, 1.4})) &&
                      same(clip(big, -5.0, 5.0), ArrD::of({5, 5})));
    checks.report("a short gradient is not changed",
                  same(clip_by_length(ArrD::of({0.3, 0.4}), 5), ArrD::of({0.3, 0.4})));
    checks.report("two parts of length 3 and 4 make 5", near(std::hypot(3, 4), 5));
    checks.report("four batches added up without dividing: four times as long", near(norm(big * 4.0), 100));
}

void checking(Checks& checks) {
    checks.section("8. Checking a gradient");
    Net net;
    const auto loss = [&](double w21) {
        Net n;
        n.W(1, 0) = w21;
        return squared_error(forward(n, X).S, Y);
    };
    checks.report("the loss at 0.9, 1 and 1.1 is 6.98, 7.5 and 8.18",
                  near(loss(0.9), 6.98) && near(loss(1), 7.5) && near(loss(1.1), 8.18));
    checks.report("one side 6.8, both sides 6", near((loss(1.1) - loss(1)) / 0.1, 6.8) && near(slope(loss, 1, 0.1), 6));
    bool parabola = true;
    for (double e = -0.45; e <= 0.45; e += 0.05) parabola &= near(loss(1 + e), 7.5 + 6 * e + 8 * e * e);
    checks.report("L = 7.5 + 6ε + 8ε² as long as no ReLU switches", parabola);
    checks.report("ε = 1 crosses a kink and gives 8", near(slope(loss, 1, 1), 8));

    const Values v = forward(net, X);
    const double exact = backward(net, X, v, cross_entropy_grad(v.S, Y)).W(1, 0);
    const auto one = [&](double e) { return std::abs((loss_of_w21(1 + e) - loss_of_w21(1.0)) / e - exact); };
    const auto two = [&](double e) { return std::abs((loss_of_w21(1 + e) - loss_of_w21(1 - e)) / (2 * e) - exact); };
    checks.report("a step 10 times smaller: error 10 times smaller on one side, 100 times on both",
                  near(one(1e-2) / one(1e-3), 10, 0.2) && near(two(1e-2) / two(1e-3), 100, 1),
                  f("{:.1f} and {:.1f}", one(1e-2) / one(1e-3), two(1e-2) / two(1e-3)));
    checks.report("the best step in double is near 5 · 10^-6", near(std::cbrt(1e-16), 5e-6, 5e-7) && two(1e-5) < 1e-9);
    checks.report("10^-12 is far worse than 10^-5", two(1e-12) > 100 * two(1e-5) && two(1e-12) < 1e-2,
                  f("{:.0e} against {:.0e}", two(1e-12), two(1e-5)));
    double best = 1;
    for (const float e : {0.05f, 0.02f, 0.01f, 0.005f, 0.002f, 0.001f})
        best = std::min(best, std::abs(static_cast<double>(loss_of_w21(1 + e) - loss_of_w21(1 - e)) /
                                           static_cast<double>((1 + e) - (1 - e)) -
                                       exact));
    checks.report("in float the best step is near 0.005, and only a few digits are right",
                  near(std::cbrt(1e-7), 0.005, 5e-4) && best > 1e-8 && best < 1e-3, f("error {:.0e}", best));

    const Grads g = backward(net, X, v, squared_error_grad(v.S, Y));
    const auto along = [&](const ArrD& d) {  // the measured slope if all of W moves along d
        const auto at = [&](double k) {
            Net n;
            n.W += d * k;
            return squared_error(forward(n, X).S, Y);
        };
        return (at(0.01) - at(-0.01)) / 0.02;
    };
    const ArrD d = ArrD::of({{1, -1}, {2, 1}}), equal = ones({2, 2});
    checks.report(
        "all of W along the rows (1, −1) and (2, 1): 5 + 3 + 12 − 6 = 14 = measured, and a transposed dW gives −13",
        near(sum(g.W * d), 14) && near(along(d), 14) && near(sum(g.W.t() * d), -13));
    checks.report("... but a direction with equal numbers cannot see the transpose: 2 = 2 = measured",
                  near(sum(g.W * equal), 2) && near(sum(g.W.t() * equal), 2) && near(along(equal), 2));
    const ArrD wrong = matmul(X.t(), g.H);
    Net stepped;
    stepped.W -= wrong * 0.01;
    checks.report(
        "without the switch of ReLU: 7, −2, 10, −8, and the loss still falls to 6.3",
        same(wrong, ArrD::of({{7, -2}, {10, -8}})) && near(squared_error(forward(stepped, X).S, Y), 6.3, 0.02));
    const std::vector<double> mistakes = {relative_error(wrong, g.W), relative_error(matmul(g.Z, net.W), g.X),
                                          relative_error(mean(g.Z, 0), g.b),
                                          relative_error(softmax(v.S) / 3.0, cross_entropy_grad(v.S, Y))};
    checks.report("typical mistakes have relative errors between 0.01 and 1",
                  *std::min_element(mistakes.begin(), mistakes.end()) > 0.01 &&
                      *std::max_element(mistakes.begin(), mistakes.end()) < 1);
    ArrD x = ArrD::of({0.3, -1.2, 2.0, 0.7});
    checks.report("the plain sum of LayerNorm or softmax outputs has the gradient 0",
                  norm(measured([&] { return sum(layer_norm(x)); }, x)) < 1e-9 &&
                      norm(measured([&] { return sum(softmax(x)); }, x)) < 1e-9);
    checks.report("... and against rounding errors of 10^-12 the relative error of the right formula 0 is 1",
                  near(relative_error(zeros({4}), ones({4}) * 1e-12), 1));
    const auto without_stretch_term = [&](const ArrD& d) { return (d - mean(d)) / stddev(x); };
    const ArrD plain = ones({4}), mix = ArrD::of({0.5, -1, 2, 0.3});
    checks.report("... so LayerNorm without its stretch term passes that test, but not one with a random mix",
                  norm(without_stretch_term(plain)) < 1e-12 &&
                      relative_error(without_stretch_term(mix), layer_norm_backward(x, mix)) > 0.05);
    checks.report("your turn: measured 2, relative error 0.33",
                  near((3.0405 - 3.0005) / 0.02, 2) && near(2 / 6.0, 0.33, 5e-3));
}

void practice(Checks& checks, Generator& rng) {
    checks.section("Mixed practice");
    checks.report("1: 2 − 4 − 6 = −8", 2 * 1 - 1 * 4 + 3 * -2 == -8);
    checks.report("2: (8, 6) clipped to (4, 3)", same(clip_by_length(ArrD::of({8, 6}), 5), ArrD::of({4, 3})));
    checks.report("3: passage 4 is pushed 14 times as hard as passage 2", near(0.70 / 0.05, 14));
    checks.report("4: less than 1% after 21 steps", std::pow(0.8, 20) > 0.01 && std::pow(0.8, 21) < 0.01 &&
                                                        near(std::log(0.01) / std::log(0.8), 20.6, 0.05));
    const ArrD x = row({1, 2}), A = ArrD({2, 1}, {1, 1}), dy = row({1, -2});
    ArrD a = A, B({1, 2});
    const ArrD dB = matmul(matmul(x, a).t(), dy), dA = matmul(x.t(), matmul(dy, B.t()));
    const auto lora = [&] { return sum(matmul(matmul(x, a), B) * dy); };
    checks.report("5: LoRA with B = 0: dB = (3, −6), dA = 0, both measured", same(dB, row({3, -6})) && norm(dA) == 0 &&
                                                                                 same(dB, measured(lora, B), 1e-8) &&
                                                                                 same(dA, measured(lora, a), 1e-8));
    double ratio = 0;
    for (int run = 0; run < 40; ++run) {
        const ArrD g = randn(rng, {1, 256}), W = randn(rng, {256, 256}) * 0.05;
        ratio += norm(matmul(g, W.t())) * norm(matmul(g, W.t())) / (norm(g) * norm(g)) / 40;
    }
    checks.report("6: the squared length changes by 256 · 0.05² = 0.64, simulated",
                  near(256 * 0.05 * 0.05, 0.64) && near(ratio, 0.64, 0.02) && near(std::pow(0.8, 20), 0.012, 5e-4) &&
                      near(256 * 0.0625 * 0.0625, 1),
                  f("{:.3f}", ratio));
    checks.report("7: (3, 4) through the unit vector of (0, 5): (0.6, 0)",
                  same(unit_backward(ArrD::of({0, 5}), ArrD::of({3, 4})), ArrD::of({0.6, 0})));
    const auto twice = [](double w) { return w * (3 * w + 1); };
    checks.report("8: 7 + 6 = 13, from 15.33 and 12.73",
                  near(twice(2.1), 15.33) && near(twice(1.9), 12.73) && near(slope(twice, 2, 0.1), 13));
    checks.report("9: 10 · 32 · 50 = 16,000", 10 * 32 * 50 == 16000);
    const auto scale = [](double other, double number) { return 1 / std::sqrt((other * other + number * number) / 2); };
    checks.report("10: the RMSNorm scale 0.2 of (1, 7) has the slope −r³ · 7 / 2 = −0.028",
                  near(scale(1, 7), 0.2) && near(-0.2 * 0.2 * 0.2 * 7 / 2, -0.028) &&
                      near(slope([&](double v) { return scale(1, v); }, 7), -0.028));
    bool pairs = true;
    for (const auto& pair : {std::array{1.5, 1.5, 0.5}, std::array{3.0, -1.0, 0.018}}) {
        const double good = pair[0], bad = pair[1], push = pair[2];
        const auto loss = [](double a, double b) { return -std::log(1 / (1 + std::exp(-(a - b)))); };
        const ArrD p = softmax(row({good, bad})), d = p - row({1, 0});
        pairs = pairs && near(loss(good, bad), -std::log(p[0])) && near(d[0], -push, 5e-4) && near(d[1], push, 5e-4);
        pairs = pairs && near(slope([&](double v) { return loss(v, bad); }, good), d[0], 1e-8) &&
                near(slope([&](double v) { return loss(good, v); }, bad), d[1], 1e-8);
    }
    checks.report("11: DPO is a softmax with two classes: slopes ∓0.5 for the difference 0, ∓0.018 for 4, measured",
                  pairs);
}

}  // namespace

int main() {
    Checks checks("Backprop");
    Generator rng(0);
    tiny_network(checks);
    partial_derivatives(checks);
    many_paths(checks, rng);
    jacobians(checks, rng);
    matrix_product(checks, rng);
    softmax_and_cross_entropy(checks, rng);
    normalisation(checks, rng);
    long_products(checks, rng);
    checking(checks);
    practice(checks, rng);
    return checks.finish();
}
