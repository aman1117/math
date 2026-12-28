/// Checks every formula and every number of eigen_svd/README.md: by hand, by trying many random
/// matrices, or by simulation. If the text says it, this program computes it.
#include "common/check.hpp"
#include "common/random.hpp"
#include "eigen_svd/by_hand.hpp"
#include "eigen_svd/fine_tune.hpp"

using namespace eigen_svd;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool same(const ArrD& a, const ArrD& b, double tolerance = 1e-9) {
    return a.size() == b.size() && max_abs_diff(a.flatten(), b.flatten()) <= tolerance;
}
ArrD vec(std::initializer_list<double> v) { return ArrD::of(v); }
ArrD power(const ArrD& A, int n) {
    ArrD P = eye(A.dim(0));
    for (int k = 0; k < n; ++k) P = matmul(P, A);
    return P;
}
/// A random arrow of length 1.
ArrD random_direction(Generator& rng, i64 n) {
    const ArrD x = randn(rng, {n});
    return x / norm(x);
}
/// r random arrows of length 1 at right angles, as columns.
ArrD random_frame(Generator& rng, i64 n, i64 r) { return qr(randn(rng, {n, r})).Q; }

// ---------------------------------------------------------------- 1. eigenvectors

void check_eigenvectors(Checks& checks) {
    checks.section("1. Eigenvectors");
    const ArrD M = ArrD::of({{2, 2}, {1, 3}});
    ArrD x = vec({3, 0});
    bool levels = true;
    double before = 0;
    const std::vector<double> share = {0, 1.0 / 3, 0.4545, 0.4884, 0.4971}, growth = {0, 3, 3.67, 3.91, 3.977};
    for (int n = 0; n <= 12; ++n) {
        const double all = sum(x);
        levels &= x[0] == std::pow(4, n) + 2 && x[1] == std::pow(4, n) - 1;
        if (n < 5) levels &= near(x[1] / all, share[n], 1e-4) && (n == 0 || near(all / before, growth[n], 5e-3));
        if (n == 10) levels &= x[0] == 1048578 && x[1] == 1048575;
        before = all;
        x = matmul(M, x);
    }
    checks.report("levels 0 to 12 of the crawler: 4ⁿ + 2 list pages, 4ⁿ − 1 articles", levels);
    checks.report("(1, 1) becomes (4, 4) and (2, −1) stays",
                  same(matmul(M, vec({1, 1})), vec({4, 4})) && same(matmul(M, vec({2, -1})), vec({2, -1})));

    int crossings = 0;
    for (int a = 0; a < 1800; ++a) {
        const double p = turned_by(M, arrow_at(a / 10.0 + 0.05)), q = turned_by(M, arrow_at(a / 10.0 + 0.15));
        crossings += (p > 0) != (q > 0);
    }
    checks.report("exactly two directions are not turned (1,800 directions tried)", crossings == 2);

    const auto e = eigenvalues(M);
    checks.report("the equation gives 4 and 1; sum = trace, product = determinant",
                  near(e[0].real(), 4) && near(e[1].real(), 1) && near(e[0].real() + e[1].real(), 5) &&
                      near(e[0].real() * e[1].real(), det(M)));
    checks.report("the recipe (b, λ − a) gives (2, 2) and (2, −1)",
                  same(vec({M(0, 1), 4 - M(0, 0)}), vec({2, 2})) && same(vec({M(0, 1), 1 - M(0, 0)}), vec({2, -1})));

    Generator rng(0);
    bool formula = true, library = true, separate = true;
    int real = 0, complex = 0;
    for (int k = 0; k < 3000; ++k) {
        const ArrD R = randn(rng, {2, 2});
        const auto l = eigenvalues(R);
        const auto lib = eigvals(R);
        library &= near(std::abs(l[0]), std::abs(lib[0]), 1e-6) && near(std::abs(l[1]), std::abs(lib[1]), 1e-6);
        if (std::abs(l[0].imag()) > 0) {
            ++complex;
            continue;
        }
        ++real;
        const ArrD v1 = eigenvector(R, l[0].real()), v2 = eigenvector(R, l[1].real());
        formula &= same(matmul(R, v1), v1 * l[0].real(), 1e-8) && same(matmul(R, v2), v2 * l[1].real(), 1e-8);
        separate &= std::abs(v1[0] * v2[1] - v1[1] * v2[0]) > 0;
    }
    checks.report("M v = λ v for the recipe on random matrices", formula && real > 500,
                  f("{} with real, {} with complex eigenvalues", real, complex));
    checks.report("the library finds the same eigenvalues", library);
    checks.report("different eigenvalues have different directions", separate);

    const ArrD E = ArrD::of({{1, 2}, {1, -1}}), D = ArrD::of({{4, 0}, {0, 1}});
    checks.report("M = E D E⁻¹", same(matmul(matmul(E, D), inverse(E)), M));
    const ArrD quarter = ArrD::of({{0, -1}, {1, 0}}), slide = ArrD::of({{1, 1}, {0, 1}});
    checks.report("a quarter turn: λ = ±i, every arrow turned by 90°",
                  near(eigenvalues(quarter)[0].real(), 0) && near(std::abs(eigenvalues(quarter)[0].imag()), 1) &&
                      near(turned_by(quarter, arrow_at(17)), 90));
    checks.report("the rows (1, 1), (0, 1): only the direction (1, 0)",
                  near(eigenvalues(slide)[0].real(), 1) && near(eigenvalues(slide)[1].real(), 1) &&
                      near(turned_by(slide, vec({1, 0})), 0) && turned_by(slide, vec({1, 1e-3})) < 0 &&
                      turned_by(slide, vec({1, -1e-3})) < 0);
    const ArrD huge = ArrD::of({{1e9, 1}, {1, 1e9}}), flat = ArrD::of({{1, 0}, {0, 0}});
    const auto h = eigenvalues(huge);
    checks.report("huge numbers: 10⁹ + 1 and 10⁹ − 1 with the directions (1, 1) and (1, −1)",
                  h[0].real() == 1e9 + 1 && h[1].real() == 1e9 - 1 &&
                      near(std::abs(dot(eigenvector(huge, h[0].real()), vec({1, -1}))), 0) &&
                      near(std::abs(dot(eigenvector(huge, h[1].real()), vec({1, 1}))), 0));
    bool half_turn = true;
    for (int a = -90; a < 90; ++a) half_turn &= turned_by(eye(2) * -1.0, arrow_at(a)) > 179.999;
    checks.report("a half turn is always 180° and never −180°; an arrow that becomes (0, 0) is not turned",
                  half_turn && turned_by(flat, arrow_at(-90)) == 0);
    const ArrD spiral = ArrD::of({{0.6, -0.9}, {0.5, 0.7}});
    const double per_step = std::pow(norm(matmul(power(spiral, 400), vec({1, 0}))), 1.0 / 400);
    checks.report("complex λ: its size is the average stretch per step",
                  near(per_step, std::abs(eigenvalues(spiral)[0]), 2e-3),
                  f("{:.4f} and {:.4f}", per_step, std::abs(eigenvalues(spiral)[0])));

    const ArrD centres = ArrD::of({{0.8, 0.1}, {0.2, 0.9}});
    const auto c = eigenvalues(centres);
    checks.report("two data centres: λ = 1 and 0.7, the split 300 and 600 stays",
                  near(c[0].real(), 1) && near(c[1].real(), 0.7) &&
                      same(matmul(centres, vec({300, 600})), vec({300, 600})) &&
                      same(matmul(centres, vec({1, -1})), vec({0.7, -0.7})));
    ArrD split = vec({900, 0});
    for (int minute = 0; minute < 10; ++minute) split = matmul(centres, split);
    checks.report("after 10 minutes 3% of a wrong split is left",
                  near((split[0] - 300) / 600, std::pow(0.7, 10)) && near(std::pow(0.7, 10), 0.03, 5e-3));
}

// ---------------------------------------------------------------- 2. powers

void check_powers(Checks& checks) {
    checks.section("2. Powers of a matrix and power iteration");
    const ArrD W = ArrD::of({{0.9, 1}, {0, 0.5}});
    const std::vector<std::pair<int, double>> table = {{0, 1},    {1, 1.12},  {2, 1.42},  {3, 1.52},
                                                       {4, 1.49}, {10, 0.87}, {59, 0.005}};
    bool lengths = true;
    for (const auto& [n, l] : table) lengths &= near(norm(matmul(power(W, n), vec({0, 1}))), l, 5.1e-3);
    checks.report("the lengths 1, 1.12, 1.42, 1.52, 1.49, 0.87, 0.005", lengths);
    checks.report("steps 2 and 3: (1.4, 0.25) and (1.51, 0.125)",
                  same(matmul(power(W, 2), vec({0, 1})), vec({1.4, 0.25})) &&
                      same(matmul(power(W, 3), vec({0, 1})), vec({1.51, 0.125})));
    checks.report("eigenvectors (1, 0) and (1, −0.4), and the split of the start",
                  same(matmul(W, vec({1, 0})), vec({0.9, 0})) && same(matmul(W, vec({1, -0.4})), vec({0.5, -0.2})) &&
                      same(vec({1, 0}) * 2.5 - vec({1, -0.4}) * 2.5, vec({0, 1})));
    checks.report("2.5 · 0.9⁵⁹ = 0.005", near(2.5 * std::pow(0.9, 59), 0.005, 1e-5));
    checks.report("one step stretches by at most 1.40, and 1.40⁵⁹ is far away from the truth",
                  near(svd(W).S[0], 1.40, 5e-3) && std::pow(svd(W).S[0], 59) > 1e8);

    // The matrix of the ml repo, rnn/vanishing_gradients.hpp: 64 x 64 normal numbers, scaled to radius 0.9.
    Generator same_seed(0);
    ArrD R = randn(same_seed, {64, 64});
    R *= 0.9 / std::abs(eigvals(R)[0]);
    const double one = svd(R).S[0], many = svd(power(R, 59)).S[0];
    checks.report("the 64 × 64 matrix of the rnn module: 1.77 in one step, 0.005 after 59",
                  near(one, 1.77, 5e-3) && near(many, 0.005, 5e-4), f("{:.3f} and {:.4f}", one, many));
    checks.report("1.77⁵⁹ is more than 10¹⁴", std::pow(1.77, 59) > 1e14);

    Generator rng(1);
    bool fades = true, explodes = true;
    for (int k = 0; k < 30; ++k) {
        ArrD A = randn(rng, {6, 6});
        A /= std::abs(eigvals(A)[0]);
        const ArrD x = random_direction(rng, 6);
        fades &= norm(matmul(power(A * 0.9, 300), x)) < 1e-9;
        explodes &= norm(matmul(power(A * 1.1, 300), x)) > 1e8;
    }
    checks.report("30 random 6 × 6 matrices: radius 0.9 fades, radius 1.1 explodes", fades && explodes);
    const ArrD few = ArrD::of({{0.9, 1}, {0, 0.9}});
    checks.report("too few directions: the factor n · 0.9ⁿ appears, and still goes to 0",
                  near(power(few, 40)(0, 1), 40 * std::pow(0.9, 39), 1e-9) && norm(power(few, 400)) < 1e-12);

    const ArrD M = ArrD::of({{2, 2}, {1, 3}}), found = power_iteration(M, vec({3, 0}), 10),
               goal = vec({1, 1}) / std::sqrt(2.0);
    checks.report("power iteration finds (1, 1): after 10 steps the wrong part is a millionth",
                  norm(found - goal) < 2e-6 && std::pow(4, -10) < 1e-6);

    const ArrD minus = ArrD::of({{-3, 1}, {1, -3}}),
               swap = ArrD::of({{0, 2}, {2, 0}});  // eigenvalues −4 and −2, 2 and −2
    const ArrD late = power_iteration(minus, vec({3, 0}), 60), later = power_iteration(minus, vec({3, 0}), 61);
    checks.report("λ₁ = −4: the arrow stays on the line of (1, −1) and turns around in every step",
                  near(late[0] + late[1], 0) && same(late + later, vec({0, 0})));
    checks.report("2 and −2: the arrow never settles, but its length doubles per step on average",
                  !same(power_iteration(swap, vec({1, 0}), 60), power_iteration(swap, vec({1, 0}), 61), 0.5) &&
                      same(matmul(power(swap, 10), vec({1, 0})), vec({1024, 0})));

    const ArrD P = ArrD::of({{0, 0, 1}, {0.5, 0, 0}, {0.5, 1, 0}});
    checks.report("PageRank without jumps: (0.4, 0.2, 0.4) stays",
                  same(matmul(P, vec({0.4, 0.2, 0.4})), vec({0.4, 0.2, 0.4})));
    ArrD x = full({3}, 1.0 / 3);
    for (int k = 0; k < 200; ++k) x = pagerank_step(P, x, 0.85);
    const ArrD exact = solve(eye(3) - P * 0.85, full({3}, 0.05));
    checks.report("with jumps: 0.388, 0.215, 0.397, the same as solving the equations",
                  same(x, vec({0.388, 0.215, 0.397}), 5e-4) && same(x, exact, 1e-12));
    bool shrinks = true;
    double worst = 0;
    for (const i64 n : {3, 30, 300}) {
        ArrD web({n, n});
        for (i64 page = 0; page < n; ++page) {
            const i64 links = rng.integers(1, std::min<i64>(n, 9));
            for (const i64 to : rng.choice(n, links, false)) web(to, page) = 1.0 / static_cast<double>(links);
        }
        ArrD y = zeros({n}), end = full({n}, 1.0 / static_cast<double>(n));
        y[0] = 1;  // everybody starts on one page
        for (int k = 0; k < 400; ++k) end = pagerank_step(web, end, 0.85);
        double error = sum(abs(y - end));
        for (int k = 0; k < 50; ++k) {
            const ArrD old = y;
            y = pagerank_step(web, y, 0.85);
            const double next = sum(abs(y - end));
            shrinks &= next <= 0.85 * error + 1e-15 &&
                       sum(abs(pagerank_step(web, y, 0.85) - y)) <= 0.85 * sum(abs(y - old)) + 1e-15;
            if (error > 1e-12) worst = worse(worst, next / error);
            error = next;
        }
    }
    checks.report("webs with 3, 30 and 300 pages: the error and the change shrink by at least 15% per step", shrinks,
                  f("largest factor {:.3f}", worst));
    checks.report("0.85⁵⁰ = 0.0003", near(std::pow(0.85, 50), 0.0003, 5e-5));

    const ArrD A = ArrD::of({{-0.5, 0.2}, {0.1, -0.4}});
    const auto l = eigenvalues(A);
    bool exponential = true;
    for (const auto& value : l) {
        const ArrD v = eigenvector(A, value.real());
        exponential &= same(matmul(matrix_exp(A * 2.0), v), v * std::exp(2 * value.real()), 1e-12);
    }
    checks.report("the matrix exponential multiplies an eigenvector by e^(λΔ)", exponential);
    checks.report("two steps of 1 are one step of 2; a diagonal matrix works cell by cell",
                  same(matmul(matrix_exp(A), matrix_exp(A)), matrix_exp(A * 2.0), 1e-12) &&
                      near(matrix_exp(ArrD::of({{-0.2, 0}, {0, -3}}))(0, 0), 0.82, 2e-3));

    const ArrD a = ArrD::of({{0.5, 3}, {0, 0.8}}), b = ArrD::of({{0.9, 0.3}, {0.3, 0.9}});
    checks.report("Your turn: radius 0.8 and 1.2, 1% left after 90 steps",
                  near(std::abs(eigenvalues(a)[0]), 0.8) && near(std::abs(eigenvalues(a)[1]), 0.5) &&
                      near(std::abs(eigenvalues(b)[0]), 1.2) && near(std::log(0.01) / std::log(0.95), 90, 0.5));
}

// ---------------------------------------------------------------- 3. symmetric matrices

void check_symmetric(Checks& checks) {
    checks.section("3. Symmetric matrices and quadratic bowls");
    const ArrD X = ArrD::of({{-3, -2}, {-1, 0}, {1, 2}, {3, 0}}), S = matmul(X.t(), X) / 4.0;
    const auto average_square = [&](const ArrD& u) {
        const ArrD shadows = matmul(X, u);
        return mean(shadows * shadows);
    };
    checks.report("the mean is 0 and S has the rows (5, 2), (2, 2)",
                  same(mean(X, 0), vec({0, 0})) && same(S, ArrD::of({{5, 2}, {2, 2}})));
    checks.report("average squares 5, 2, 30 and 5",
                  near(average_square(vec({1, 0})), 5) && near(average_square(vec({0, 1})), 2) &&
                      near(average_square(vec({2, 1})), 30) && near(average_square(vec({1, -2})), 5));
    checks.report(
        "2x + y is −8, −2, 4, 6 and x − 2y is 1, −1, −3, 3",
        same(matmul(X, vec({2, 1})), vec({-8, -2, 4, 6})) && same(matmul(X, vec({1, -2})), vec({1, -1, -3, 3})));
    checks.report("the eigenvectors (2, 1) and (1, −2) with 6 and 1; one number keeps 86%",
                  same(matmul(S, vec({2, 1})), vec({12, 6})) && same(matmul(S, vec({1, -2})), vec({1, -2})) &&
                      near(6.0 / 7, 0.86, 5e-3));
    bool formula = true, between = true;
    for (int a = 0; a < 360; ++a) {
        const ArrD u = arrow_at(a);
        const double spread = average_square(u);
        formula &=
            near(spread, dot(u, matmul(S, u))) && near(spread, 5 * u[0] * u[0] + 4 * u[0] * u[1] + 2 * u[1] * u[1]);
        between &= spread <= 6 + 1e-9 && spread >= 1 - 1e-9;
    }
    checks.report("spread = u · S u in 360 directions, never above 6 or below 1", formula && between);

    Generator rng(2);
    bool theorem = true, best = true, second = true, pair = true;
    for (int k = 0; k < 40; ++k) {
        const i64 n = rng.integers(2, 8);
        const ArrD R = randn(rng, {n, n}), T = R + R.t();
        const Eigen e = eigh(T);
        const ArrD& V = e.vectors;
        theorem &= same(matmul(V.t(), V), eye(n), 1e-9) && same(matmul(T, V), V * e.values, 1e-9);
        const ArrD top = V.col(n - 1);
        for (int trial = 0; trial < 200; ++trial) {
            const ArrD u = random_direction(rng, n);
            best &= dot(u, matmul(T, u)) <= e.values[n - 1] + 1e-9;
            ArrD w = u - top * dot(u, top);  // the part at a right angle to the best direction
            w /= norm(w);
            second &= near(dot(matmul(T, w), top), 0, 1e-9) && dot(w, matmul(T, w)) <= e.values[n - 2] + 1e-9;
            const ArrD two = random_frame(rng, n, 2);
            pair &= sum(two * matmul(T, two)) <= e.values[n - 1] + e.values[n - 2] + 1e-9;
        }
    }
    checks.report("40 random symmetric matrices: n eigenvectors at right angles", theorem);
    checks.report("no direction beats the first one, and at a right angle none beats the second", best && second);
    checks.report("no two directions at a right angle beat the first two together", pair);
    const ArrD u = arrow_at(75), w = arrow_at(165);
    const auto spread_at = [&](double t) {
        const ArrD v = u + w * t;
        return dot(v, matmul(S, v)) / dot(v, v);
    };
    checks.report("turning u towards w by t changes the spread by 2t · (w · S u), the length by t²/2",
                  near((spread_at(1e-5) - spread_at(-1e-5)) / 2e-5, 2 * dot(w, matmul(S, u)), 1e-6) &&
                      near(norm(u + w * 1e-3) - 1, 0.5e-6, 1e-9));

    const auto bowl = [&](const ArrD& v) { return dot(v, matmul(S, v)) / 2; };
    const ArrD start = vec({3, -1});
    const ArrD slope = vec({(bowl(start + vec({1e-6, 0})) - bowl(start - vec({1e-6, 0}))) / 2e-6,
                            (bowl(start + vec({0, 1e-6})) - bowl(start - vec({0, 1e-6}))) / 2e-6});
    checks.report(
        "the gradient of the bowl is S w; weight 2 up by 1 changes the slope for weight 1 by S₁₂ = 2",
        same(slope, matmul(S, start), 1e-6) && near(matmul(S, start + vec({0, 1}))[0] - matmul(S, start)[0], S(0, 1)));
    checks.report("one step with 0.3: −0.8 along (2, 1) and 0.7 along (1, −2)",
                  same(start - matmul(S, start) * 0.3, vec({2, 1}) * -0.8 + vec({1, -2}) * 0.7));
    const auto after = [&](double eta) {
        ArrD v = start;
        for (int k = 0; k < 2000; ++k) v -= matmul(S, v) * eta;
        return norm(v);
    };
    checks.report("training converges for 0.33 and explodes for 0.34 (limit 2/6)",
                  after(0.33) < 1e-6 && after(0.34) > 1e6);
    const ArrD T = ArrD::of({{1, 2}, {2, 1}}), Q = ArrD::of({{5, 4}, {4, 5}});
    checks.report("Your turn: 9 and 1; the saddle has 3 and −1, and f(1, −1) = −2",
                  same(eigh(Q).values, vec({1, 9})) && same(eigh(T).values, vec({-1, 3})) && near(1 - 4 + 1, -2));
    ArrD latency({1000}), other({1000});
    for (i64 i = 0; i < 1000; ++i) {
        latency[i] = rng.normal(0.2, 0.05);
        other[i] = rng.normal(0, 1);
    }
    const auto first_direction = [&](const ArrD& a, const ArrD& b) {
        const ArrD p = a - mean(a), q = b - mean(b);
        return eigh(ArrD::of({{mean(p * p), mean(p * q)}, {mean(p * q), mean(q * q)}})).vectors.col(1);
    };
    checks.report("in s the first direction is the other column, in ms it is latency",
                  std::abs(first_direction(latency, other)[1]) > 0.99 &&
                      std::abs(first_direction(latency * 1000.0, other)[0]) > 0.99 &&
                      near(var(latency * 1000.0) / var(latency), 1e6, 1e-3));
}

// ---------------------------------------------------------------- 4. singular values

void check_svd(Checks& checks) {
    checks.section("4. The singular value decomposition");
    const ArrD A = ArrD::of({{1.2, 0.4}, {1.1, 1.2}}), v1 = vec({0.8, 0.6}), v2 = vec({-0.6, 0.8});
    checks.report("(0.8, 0.6) becomes (1.2, 1.6), length 2; (−0.6, 0.8) becomes (−0.4, 0.3), length 0.5",
                  same(matmul(A, v1), vec({1.2, 1.6})) && same(matmul(A, v2), vec({-0.4, 0.3})) &&
                      near(norm(matmul(A, v1)), 2) && near(norm(matmul(A, v2)), 0.5));
    checks.report("right angles before and after", near(dot(v1, v2), 0) && near(dot(matmul(A, v1), matmul(A, v2)), 0));
    const ArrD U = ArrD::of({{0.6, -0.8}, {0.8, 0.6}}), D = ArrD::of({{2, 0}, {0, 0.5}}),
               Vt = ArrD::of({{0.8, 0.6}, {-0.6, 0.8}});
    checks.report("U Σ Vᵀ = A, and the library finds 2 and 0.5",
                  same(matmul(matmul(U, D), Vt), A) && same(svd(A).S, vec({2, 0.5})));
    const ArrD AtA = matmul(A.t(), A);
    checks.report("AᵀA has the rows (2.65, 1.8), (1.8, 1.6) and stretches (0.8, 0.6) by 4",
                  same(AtA, ArrD::of({{2.65, 1.8}, {1.8, 1.6}})) && same(matmul(AtA, v1), vec({3.2, 2.4})));
    checks.report("sum of the squared entries: 4.25 = 2² + 0.5²; Frobenius norm 2.06",
                  near(sum(A * A), 4.25) && near(norm(A), 2.06, 5e-3));
    bool longest = true;
    for (int a = 0; a < 3600; ++a) longest &= norm(matmul(A, arrow_at(a / 10.0))) <= 2 + 1e-9;
    checks.report("no arrow of length 1 becomes longer than 2 (3,600 tried)", longest);

    Generator rng(3);
    bool rebuilt = true, frobenius = true, spectral = true, product = true, compare = true, rank = true, iterate = true;
    for (int k = 0; k < 60; ++k) {
        const i64 m = rng.integers(1, 9), n = rng.integers(1, 9), r = std::min(m, n);
        const ArrD R = randn(rng, {m, n}), other = randn(rng, {n, 5});
        const SVD s = svd(R);
        rebuilt &= same(matmul(s.U.slice(0, r, 1) * s.S.slice(0, r), s.Vt.slice(0, r, 0)), R, 1e-9) &&
                   same(matmul(s.Vt.slice(0, r, 0), s.Vt.slice(0, r, 0).t()), eye(r), 1e-9);
        frobenius &= near(norm(R), norm(s.S), 1e-9);
        for (int trial = 0; trial < 50; ++trial) spectral &= norm(matmul(R, random_direction(rng, n))) <= s.S[0] + 1e-9;
        product &= svd(matmul(R, other)).S[0] <= s.S[0] * svd(other).S[0] + 1e-9;
        compare &= s.S[0] <= norm(R) + 1e-12;
        const i64 narrow = rng.integers(1, r + 1);
        const ArrD down = randn(rng, {m, narrow}), up = randn(rng, {narrow, n});
        rank &= matrix_rank(matmul(down, up)) == narrow;
        const ArrD top = power_iteration(matmul(R.t(), R), random_direction(rng, n), 20000);
        iterate &= near(norm(matmul(R, top)), s.S[0], 1e-6);
    }
    checks.report("60 random matrices of any shape: U Σ Vᵀ gives them back", rebuilt);
    checks.report("the squares of the singular values add up to the squares of the entries", frobenius);
    checks.report("no arrow is stretched more than σ₁, and σ₁ is at most the Frobenius norm", spectral && compare);
    checks.report("a product stretches at most by the product of the stretches", product);
    checks.report("the number of singular values above 0 is the rank", rank);
    checks.report("power iteration with AᵀA finds σ₁", iterate);
    const ArrD W = ArrD::of({{0.9, 1}, {0, 0.5}});
    checks.report("W: eigenvalues 0.9 and 0.5, singular values 1.40 and 0.32",
                  same(svd(W).S, vec({1.40, 0.32}), 5e-3) && near(std::abs(eigenvalues(W)[0]), 0.9) &&
                      near(std::abs(eigenvalues(W)[1]), 0.5));
    const ArrD texts = ArrD::of({{-3, -2}, {-1, 0}, {1, 2}, {3, 0}});
    const SVD one = svd(texts);
    checks.report("PCA with one SVD: σ² = 24 and 4 for the four texts, spreads 6 and 1, direction (2, 1)",
                  same(one.S * one.S, vec({24, 4})) && same(one.S * one.S / 4.0, vec({6, 1})) &&
                      near(std::abs(dot(one.Vt.row(0), vec({2, 1}))), std::sqrt(5)));
    checks.report("symmetric: singular values are the sizes of the eigenvalues",
                  same(svd(ArrD::of({{1, 2}, {2, 1}})).S, vec({3, 1})));
    const ArrD Y = ArrD::of({{0, 2}, {3, 0}});
    checks.report("Your turn: singular values 3 and 2, eigenvalues ±2.45 = ±√6",
                  same(svd(Y).S, vec({3, 2})) && near(std::abs(eigenvalues(Y)[0]), 2.45, 1e-3) &&
                      near(std::abs(eigenvalues(Y)[1]), std::sqrt(6)));
    checks.report("one neuron with the weights (3, 4): 5",
                  near(svd(ArrD::of({{3, 4}})).S[0], 5) && near(dot(vec({3, 4}), vec({0.6, 0.8})), 5));
}

// ---------------------------------------------------------------- 5. low rank

void check_low_rank(Checks& checks) {
    checks.section("5. The best low-rank approximation");
    const ArrD A = ArrD::of({{1.2, 0.4}, {1.1, 1.2}}), keep = ArrD::of({{0.96, 0.72}, {1.28, 0.96}}),
               drop = ArrD::of({{0.24, -0.32}, {-0.18, 0.24}});
    checks.report("A is the sum of its two tables of rank 1",
                  same(keep + drop, A) && same(outer(vec({0.6, 0.8}), vec({0.8, 0.6})) * 2.0, keep) &&
                      same(outer(vec({-0.8, 0.6}), vec({-0.6, 0.8})) * 0.5, drop));
    checks.report("the error has the squares 0.25 and the length 0.5; 94% is kept",
                  near(sum(drop * drop), 0.25) && same(best_copy(A, 1), keep) && near(4 / 4.25, 0.94, 2e-3) &&
                      near(0.5 / norm(A), 0.24, 5e-3));
    const ArrD row = ArrD::of({{1.15, 0.8}, {1.15, 0.8}});
    checks.report("the average row, twice: 0.325", near(sum((A - row) * (A - row)), 0.325));

    Generator rng(4);
    double closest = 1e9;
    for (int k = 0; k < 50000; ++k) {
        const ArrD u = arrow_at(rng.uniform(0, 180)),
                   shadows = matmul(A, u);  // the best table whose rows are multiples of u
        const ArrD miss = A - outer(shadows, u);
        closest = std::min(closest, norm(miss));
    }
    checks.report("50,000 other tables of rank 1: none comes closer than 0.5",
                  closest >= 0.5 - 1e-12 && closest < 0.5 + 1e-6, f("closest {:.9f}", closest));

    bool error = true, bound = true, budget = true, bracket = true;
    for (int k = 0; k < 60; ++k) {
        const i64 m = rng.integers(3, 9), n = rng.integers(3, 9), r = rng.integers(1, 3);
        const ArrD R = randn(rng, {m, n});
        const SVD s = svd(R);
        const double dropped = norm(s.S.slice(r, s.S.size()));
        error &= near(norm(R - best_copy(R, r)), dropped, 1e-9);
        for (int trial = 0; trial < 40; ++trial) {
            const ArrD w = random_frame(rng, n, r), shadows = matmul(R, w);
            bound &=
                norm(R - matmul(shadows, w.t())) >= dropped - 1e-9 &&
                near(square(ArrD({1}, norm(R - matmul(shadows, w.t()))))[0], sum(R * R) - sum(shadows * shadows), 1e-8);
            // p_i: the squared shadows of v_i on the r arrows. The directions with σ = 0 share the rest.
            const ArrD all_v = eigh(matmul(R.t(), R)).vectors, p = sum(square(matmul(all_v.t(), w)), 1);
            budget &= near(sum(p), static_cast<double>(r), 1e-9) && max(p) <= 1 + 1e-9;
            bracket &= sum(shadows * shadows) <= sum(square(s.S.slice(0, r))) + 1e-9;
        }
    }
    checks.report("the error is made of the dropped singular values", error);
    checks.report("random directions: squared miss = squares of the row − squares of the shadows, never better", bound);
    checks.report("the coins: Σ p = r, every p ≤ 1, and the bracket is at most σ₁² + ... + σᵣ²", budget && bracket);

    const ArrD big = svd(randn(rng, {128, 384})).S;
    checks.report("random numbers, 128 × 384: 94 directions for 90% of the squares",
                  std::abs(directions_for(big, 0.9) - 94) <= 1, f("{}", directions_for(big, 0.9)));
    checks.report("49,152 numbers against 4,096", 128 * 384 == 49152 && 8 * (128 + 384) == 4096);

    const FineTune tune{Task{}};
    const ArrD update = tune.full_update();
    std::vector<double> errors;
    for (const i64 r : {1, 2, 3, 4, 5, 6, 8, 16, 32}) errors.push_back(tune.error_on_new_data(best_copy(update, r)));
    checks.report("fine-tuning in small: the error is smallest at the rank that the task needs",
                  std::min_element(errors.begin(), errors.end()) - errors.begin() == 3);
    checks.report("1.07 at rank 4, 1.47 for the full update; LoRA with rank 4 is as good as the copy",
                  near(errors[3], 1.07, 5e-3) && near(tune.error_on_new_data(update), 1.47, 5e-3) &&
                      tune.error_on_new_data(tune.lora_update(4)) <= errors[3],
                  f("{:.3f}, {:.3f}, LoRA {:.3f}", errors[3], tune.error_on_new_data(update),
                    tune.error_on_new_data(tune.lora_update(4))));
    checks.report("the full update has rank 48 and needs 15 directions for 90%",
                  matrix_rank(update) == 48 && directions_for(svd(update).S, 0.9) == 15);
    Task small;
    small.needed = 1;
    small.examples = 80;
    const FineTune little(small);
    const ArrD unsure = little.full_update();
    const std::vector<double> little_data = {little.error_on_new_data(unsure),
                                             little.error_on_new_data(best_copy(unsure, 1)),
                                             little.error_on_new_data(little.lora_update(1))};
    checks.report(
        "80 examples, rank 1: full update 5.90, its best copy 2.57, LoRA 1.07",
        near(little_data[0], 5.90, 5e-3) && near(little_data[1], 2.57, 5e-3) && near(little_data[2], 1.07, 5e-3),
        f("{:.3f}, {:.3f}, {:.3f}", little_data[0], little_data[1], little_data[2]));
    const SVD parts = svd(tune.lora_update(4));
    const ArrD left = parts.U.slice(0, 4, 1) * parts.S.slice(0, 4), right = parts.Vt.slice(0, 4, 0);
    const double reached = tune.error_on_seen_data(matmul(left, right));
    bool lowest = reached < tune.error_on_seen_data(best_copy(update, 4)) && tune.error_on_seen_data(update) < reached;
    for (int trial = 0; trial < 500; ++trial) {
        const ArrD a = left + randn(rng, left.shape()) * 0.01, b = right + randn(rng, right.shape()) * 0.01;
        lowest &= tune.error_on_seen_data(matmul(a, b)) > reached;
    }
    checks.report(
        "LoRA is in a minimum: it fits its examples better than the copy, and 500 small changes make it worse", lowest);
    bool always = true;
    for (u64 seed = 1; seed <= 5; ++seed) {
        Task task;
        task.seed = seed;
        const FineTune other(task);
        const ArrD full = other.full_update();
        always &= other.error_on_new_data(best_copy(full, 4)) < other.error_on_new_data(full) - 0.2 &&
                  other.error_on_new_data(best_copy(full, 4)) < other.error_on_new_data(best_copy(full, 1)) - 0.2;
    }
    checks.report("the same for five other tasks", always);
    checks.report("90% of the squares: the error has 32% of the length", near(std::sqrt(0.1), 0.32, 5e-3));
    const ArrD s = vec({6, 3, 2});
    checks.report("Your turn: length 7, errors 3.6 and 2, shares 73% and 92%",
                  near(norm(s), 7) && near(std::sqrt(13), 3.6, 6e-3) && near(share_kept(s, 1), 0.73, 5e-3) &&
                      near(share_kept(s, 2), 0.92, 5e-3) && directions_for(s, 0.9) == 2);
}

// ---------------------------------------------------------------- 6. least squares

void check_least_squares(Checks& checks) {
    checks.section("6. Least squares");
    const std::vector<double> t = {0, 1, 2, 3}, y = {11, 10, 15, 16};
    const Line best = trend_line(t, y), ends{11, 5.0 / 3}, recent{13, 1}, flat{13, 0};
    const auto squares = [&](const Line& line) { return sum_of_squares(residuals(line, t, y)); };
    checks.report(
        "the line is 10 + 2t with the misses 1, −2, 1, 0",
        near(best.start, 10) && near(best.slope, 2) && same(ArrD::from(residuals(best, t, y)), vec({1, -2, 1, 0})));
    checks.report("squares 20, 7.56, 6 and 26 (flat)", near(squares(recent), 20) && near(squares(ends), 7.56, 5e-3) &&
                                                           near(squares(best), 6) && near(squares(flat), 26));
    checks.report("they reach 30 in month 17, 11.4 and 10",
                  near(recent.reaches(30), 17) && near(ends.reaches(30), 11.4) && near(best.reaches(30), 10));
    Generator rng(5);
    bool smallest = true;
    for (int k = 0; k < 200000; ++k) smallest &= squares({rng.uniform(0, 25), rng.uniform(-5, 8)}) >= 6 - 1e-12;
    checks.report("200,000 random lines: none has less than 6", smallest);

    const ArrD A = ArrD::of({{1, 0}, {1, 1}, {1, 2}, {1, 3}}), Y = ArrD::from(y), AtA = matmul(A.t(), A),
               Aty = matmul(A.t(), Y);
    checks.report(
        "normal equations: (4, 6), (6, 14) times (10, 2) is (52, 88)",
        same(AtA, ArrD::of({{4, 6}, {6, 14}})) && same(Aty, vec({52, 88})) && same(matmul(AtA, vec({10, 2})), Aty));
    checks.report("lstsq, polyfit and the normal equations agree",
                  same(lstsq(A, Y), vec({10, 2})) && same(polyfit(ArrD::from(t), Y, 1), vec({2, 10})) &&
                      same(solve(AtA, Aty), vec({10, 2})));
    checks.report("the misses stand at a right angle to both columns",
                  same(matmul(A.t(), Y - matmul(A, vec({10, 2}))), vec({0, 0})));
    checks.report("R² = 0.77 = square of the correlation 0.877",
                  near(r_squared(best, t, y), 0.77, 5e-3) && near(correlation(t, y), 0.877, 5e-4) &&
                      near(r_squared(best, t, y), std::pow(correlation(t, y), 2)));
    checks.report("Pythagoras around the mean: 26 = 6 + 2² · 5, and R² = b² Var(t) / Var(y)",
                  near(squares(flat), squares(best) + best.slope * best.slope * 5) &&
                      near(r_squared(best, t, y), best.slope * best.slope * variance(t) / variance(y)));
    bool pythagoras = true;
    for (int k = 0; k < 1000; ++k) {
        const ArrD X = randn(rng, {7, 3}), z = randn(rng, {7}), beta = lstsq(X, z), other = randn(rng, {3}),
                   r = z - matmul(X, beta), s = matmul(X, other - beta);
        pythagoras &= near(sum(square(z - matmul(X, other))), sum(r * r) + sum(s * s), 1e-8);
    }
    checks.report("1,000 random problems with 3 unknowns: ‖r − s‖² = ‖r‖² + ‖s‖²", pythagoras);

    // Growth, seasons and noise, as in principal/capacity.hpp of the system-design repo.
    const std::vector<double> season = {0.92, 0.90, 0.95, 0.97, 0.98, 0.97, 0.96, 0.97, 1.00, 1.04, 1.25, 1.35};
    ArrD dependent({36, 14}), repaired({36, 13}), log_peak({36});
    for (i64 m = 0; m < 36; ++m) {
        const i64 month = m % 12;
        dependent(m, 0) = repaired(m, 0) = 1;
        dependent(m, 1) = repaired(m, 1) = static_cast<double>(m);
        dependent(m, 2 + month) = 1;
        for (i64 j = 0; j < 11; ++j)
            repaired(m, 2 + j) = month == 11 ? -1 : month == j ? 1 : 0;  // the twelve numbers add up to 0
        log_peak[m] =
            std::log(20000 * std::pow(1.04, static_cast<double>(m)) * season[static_cast<std::size_t>(month)]);
    }
    const ArrD fit = lstsq(repaired, log_peak);
    double december = 0;
    for (i64 j = 0; j < 11; ++j) december -= fit[2 + j];
    checks.report("growth of 4% per month is found through the logarithm, with the seasons",
                  near(std::exp(fit[1]) - 1, 0.04, 1e-9) && near(december - fit[2], std::log(1.35 / 0.92), 1e-9));
    checks.report("12 month columns and a column of ones are dependent: rank 13 of 14; the repair has full rank",
                  matrix_rank(dependent, 1e-9) == 13 && matrix_rank(repaired, 1e-9) == 13 && repaired.dim(1) == 13);
    ArrD shifted = randn(rng, {14}), original = shifted;
    shifted[0] += 5;
    for (i64 j = 2; j < 14; ++j) shifted[j] -= 5;
    checks.report("level + 5 and every month − 5 predict the same",
                  same(matmul(dependent, original), matmul(dependent, shifted), 1e-9));

    std::vector<double> rank_log, count_log;
    for (int r = 10; r <= 1000; ++r) {
        rank_log.push_back(std::log(r));
        count_log.push_back(std::log(5000 / std::pow(r, 0.95)));
    }
    checks.report("a power law with the exponent −0.95 is a line with this slope",
                  near(trend_line(rank_log, count_log).slope, -0.95, 1e-9));
    const std::vector<double> nodes = {2, 4, 8, 16};
    ArrD usl({4, 2}), turned({4});
    for (i64 i = 0; i < 4; ++i) {
        const double n = nodes[static_cast<std::size_t>(i)], X = n / (1 + 0.05 * (n - 1) + 0.001 * n * (n - 1));
        usl(i, 0) = n - 1;
        usl(i, 1) = n * (n - 1);
        turned[i] = n / X - 1;
    }
    checks.report("throughput of 2 to 16 nodes gives σ = 0.05 and κ = 0.001 back",
                  same(lstsq(usl, turned), vec({0.05, 0.001}), 1e-9));

    // Work with what is left.
    std::vector<double> earlier, now;
    for (int i = 0; i < 20000; ++i) {
        const double habit = rng.standard_normal();
        earlier.push_back(habit);
        now.push_back(0.7 * habit + std::sqrt(1 - 0.49) * rng.standard_normal());
    }
    const Line habit_line = trend_line(earlier, now);
    checks.report("subtracting the line lowers the variance by the share R² (CUPED)",
                  near(variance(residuals(habit_line, earlier, now)) / variance(now),
                       1 - r_squared(habit_line, earlier, now), 1e-9) &&
                      near(habit_line.slope, 0.7, 0.02));
    std::vector<double> left(200), feature(200), prediction(200, 0.0);
    for (std::size_t i = 0; i < 200; ++i) {
        feature[i] = static_cast<double>(i) / 200;
        left[i] = std::sin(7 * feature[i]);
    }
    const double at_first = sum_of_squares(left);
    for (int round = 0; round < 400; ++round) {  // the smallest tree: one cut, one number on each side
        double best_gain = -1, cut = 0, low = 0, high = 0;
        for (std::size_t c = 5; c < 200; c += 5) {
            double a = 0, b = 0;
            for (std::size_t i = 0; i < 200; ++i) (i < c ? a : b) += left[i];
            const double p = static_cast<double>(c), q = static_cast<double>(200 - c), gain = a * a / p + b * b / q;
            if (gain > best_gain) {
                best_gain = gain;
                cut = feature[c];
                low = a / p;
                high = b / q;
            }
        }
        for (std::size_t i = 0; i < 200; ++i) {
            const double step = 0.1 * (feature[i] < cut ? low : high);
            prediction[i] += step;
            left[i] -= step;
        }
    }
    checks.report("boosting: 400 tiny trees on the residuals explain more than 95% of a curve",
                  sum_of_squares(left) < 0.05 * at_first, f("{:.1%} left", sum_of_squares(left) / at_first));

    checks.report("an outage in the last month (4, not 16) turns the slope to −1.6",
                  near(trend_line(t, {11, 10, 15, 4}).slope, -1.6));
    const std::vector<double> group = {0, 1, 2}, delay = {20, 26, 26};
    const Line queue = trend_line(group, delay);
    checks.report("Your turn: 21 + 3t, misses −1, 2, −1, R² = 0.75",
                  near(queue.start, 21) && near(queue.slope, 3) &&
                      same(ArrD::from(residuals(queue, group, delay)), vec({-1, 2, -1})) &&
                      near(r_squared(queue, group, delay), 0.75));
    const auto condition = [](const ArrD& B) { return svd(B).S[0] / svd(B).S[-1 + svd(B).S.size()]; };
    checks.report("building AᵀA squares the condition number", near(condition(AtA), std::pow(condition(A), 2), 1e-6),
                  f("{:.2f} and {:.2f}", condition(A), condition(AtA)));
}

// ---------------------------------------------------------------- 7. practice

void check_practice(Checks& checks) {
    checks.section("7. Mixed practice");
    const ArrD Q = ArrD::of({{4, 1}, {2, 3}});
    checks.report("1: eigenvalues 5 and 2 with (1, 1) and (1, −2)",
                  same(matmul(Q, vec({1, 1})), vec({5, 5})) && same(matmul(Q, vec({1, -2})), vec({2, -4})));
    checks.report("2: 85% of the squares, error 5, 38% of the length",
                  near(144.0 / 169, 0.85, 5e-3) && near(std::sqrt(25), 5) && near(5.0 / 13, 0.38, 5e-3));
    const Line cpu = trend_line({100, 200, 300, 400}, {31, 38, 51, 60});
    checks.report("3: 20% without traffic, 0.1 points per request per second, 80% at 600",
                  near(cpu.start, 20) && near(cpu.slope, 0.1) && near(cpu.reaches(80), 600, 1e-6));
    const double rho = std::pow(0.1, 1.0 / 200);
    checks.report(
        "4: radius 0.9886; 0.9786 leaves 1.3%, 0.9986 leaves 76%",
        near(rho, 0.9886, 5e-5) && near(std::pow(0.9786, 200), 0.013, 5e-4) && near(std::pow(0.9986, 200), 0.76, 5e-3));
    checks.report("5: at most 0.9", near(2 * 0.9 * 0.5, 0.9));
    checks.report("6: step size 0.04, 458 steps, the steep part gone at once",
                  near(2.0 / 50, 0.04) && near(std::log(0.01) / std::log(0.99), 458, 0.5) && near(1 - 0.02 * 50, 0));
    Generator rng(6);
    ArrD change = zeros({40, 30}), weights = randn(rng, {40, 30});
    for (int step = 0; step < 5; ++step) {
        const ArrD x = randn(rng, {4, 40}), target = randn(rng, {4, 30}),
                   gradient = matmul(x.t(), matmul(x, weights + change) - target);
        change -= gradient * 0.001;
    }
    checks.report("7: five steps with 4 examples each change a matrix by rank 20", matrix_rank(change, 1e-9) == 20);
    ArrD web({4, 4});
    for (const auto& [from, to, part] : std::vector<std::tuple<int, int, double>>{
             {0, 1, 1.0 / 3}, {0, 2, 1.0 / 3}, {0, 3, 1.0 / 3}, {1, 2, 1}, {2, 0, 1}})
        web(to, from) = part;
    ArrD leaking = full({4}, 0.25), whole = leaking, mended = web;
    for (i64 i = 0; i < 4; ++i) mended(i, 3) = 0.25;
    for (int k = 0; k < 300; ++k) {
        leaking = pagerank_step(web, leaking, 0.85);
        whole = pagerank_step(mended, whole, 0.85);
    }
    checks.report("9: a page without links loses shares; the repair keeps the sum at 1",
                  sum(leaking) < 0.95 && near(sum(whole), 1), f("sum {:.2f} without the repair", sum(leaking)));
    ArrD quarters({8, 5});
    for (i64 i = 0; i < 8; ++i) {
        quarters(i, 0) = 1;
        quarters(i, 1 + i % 4) = 1;
    }
    checks.report("10: a column of ones and four quarter columns have rank 4, not 5", matrix_rank(quarters, 1e-9) == 4);
}

}  // namespace

int main() {
    Checks checks("Eigenvectors, SVD and least squares");
    check_eigenvectors(checks);
    check_powers(checks);
    check_symmetric(checks);
    check_svd(checks);
    check_low_rank(checks);
    check_least_squares(checks);
    check_practice(checks);
    return checks.finish();
}
