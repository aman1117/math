/// Look inside a matrix, one step at a time.
///
///   step 1  a crawler goes from level to level: the mix of pages settles, and so does the growth
///   step 2  turn an arrow through all directions: which ones does the matrix not turn?
///   step 3  the same directions with a formula, and what they are good for
///   step 4  use one matrix 59 times: does a memory explode or fade?
///   step 5  PageRank: a surfer clicks and clicks
///   step 6  four texts, one number each: the direction with the largest spread
///   step 7  a circle becomes an ellipse: the singular values, and a copy of rank 1
///   step 8  tilt a line until its misses stand at a right angle: least squares
///
///     ./run eigen_svd/stretch_visual                        (press Enter to go to the next step)
///     ./run eigen_svd/stretch_visual --matrix 0 -1 1 0      steps 2 and 3 with your own matrix
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "eigen_svd/by_hand.hpp"

using namespace eigen_svd;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 86));
}

std::string number(double x, const std::string& spec = "{:.4g}") {
    if (std::abs(x) < 5e-10) x = 0;
    return (x < 0 ? "−" : "") + f(spec, std::abs(x));
}
std::string shown(const ArrD& v, const std::string& spec = "{:.4g}") {
    std::vector<std::string> parts;
    for (const double x : v) parts.push_back(number(x, spec));
    return "(" + join(parts, ", ") + ")";
}
/// A bar that goes to the left (red) for negative numbers and to the right (green) for positive ones.
std::string two_sided(double x, double full, int width) {
    const std::string left = bar(std::max(-x, 0.0), full, width);
    return repeat(" ", width - static_cast<long long>(utf8_len(left))) + red(left) + "│" +
           green(bar(std::max(x, 0.0), full, width));
}

void step_crawler() {
    print("STEP 1: a crawler starts with 3 list pages. Every list page leads to 2 new list pages and 1 new");
    print("article. Every article leads to 2 new list pages and 3 new articles.");
    print("Predict: which share of the pages will be articles in the long run, and how fast do the levels grow?\n");
    const ArrD M = ArrD::of({{2, 2}, {1, 3}});
    ArrD x = ArrD::of({3, 0});
    double before = 0;
    print("  {:>5s} {:>11s} {:>9s} {:>13s}   {}", "level", "list pages", "articles", "times before",
          "share of articles");
    for (int level = 0; level <= 8; ++level) {
        const double all = x[0] + x[1], share = x[1] / all;
        print("  {:>5d} {:>11,.0f} {:>9,.0f} {:>13s}   {} {:.1%}", level, x[0], x[1],
              level ? f("{:.3f}", all / before) : "", cyan(bar(share, 1, 40, "█", "·")), share);
        before = all;
        x = matmul(M, x);
    }
    print("\n  Half of the pages, and 4 times as many on every level. Look at a level with equally many of both:");
    print("     1 list page and 1 article  →  2 + 2 = 4 list pages and 1 + 3 = 4 articles.");
    print("  The mix (1, 1) stays the same mix, only 4 times as large. Such an arrow is an {}, and 4",
          bold("eigenvector"));
    print("  is its {}.", bold("eigenvalue"));
}

void step_turn(const ArrD& M) {
    print("STEP 2: look at the matrix as a machine that turns and stretches arrows. We send in an arrow of");
    print("length 1 for many directions and measure by how many degrees it gets turned.\n");
    print("     M = {} / {}      column 1 is where (1, 0) goes, column 2 is where (0, 1) goes\n", shown(M.row(0)),
          shown(M.row(1)));
    print("  {:>9s} {:>10s} {:>9s}   {}", "direction", "stretched", "turned", "to the right ← │ → to the left");
    double largest = 1;
    for (int a = -90; a < 90; a += 15) largest = std::max(largest, std::abs(turned_by(M, arrow_at(a))));
    for (int a = -90; a < 90; a += 15) {
        const double turn = turned_by(M, arrow_at(a));
        print("  {:>8s}° {:>9.2f}x {:>8s}°   {}{}", number(a), norm(matmul(M, arrow_at(a))),
              number(round_to(turn, 1), "{:.1f}"), two_sided(turn, largest, 22),
              std::abs(turn) < 0.05 ? bold("  not turned") : "");
    }
    const auto e = eigenvalues(M);
    if (std::abs(e[0].imag()) > 1e-12) {
        print("\n  The bar never changes its side: this matrix turns {} arrow. There is no direction that only",
              bold("every"));
        print("  stretches. The formula in the next step will say so, too.");
        return;
    }
    if (M(0, 1) == 0 && M(1, 0) == 0 && M(0, 0) == M(1, 1)) {
        if (M(0, 0) > 0)
            print("\n  This matrix turns no arrow at all. It stretches every direction by the factor {}.",
                  bold(number(M(0, 0))));
        else
            print(
                "\n  This matrix turns every arrow around, so each one stays on its own line. The factor is {} "
                "everywhere.",
                bold(number(M(0, 0))));
        return;
    }
    const bool one = std::abs(e[0] - e[1]) < 1e-12, around = e[0].real() < 0 || e[1].real() < 0;
    print("\n  An arrow stays on its own line where the turn is 0{}{}. {}:",
          around ? " (or 180°: then it only turns around)" : "",
          one || around ? "" : ": the bar changes its side there",
          one ? "Here only one direction does that" : "That happens at");
    for (const auto& l : one ? std::vector{e[0]} : std::vector{e[0], e[1]}) {
        const ArrD v = eigenvector(M, l.real());
        double angle = std::atan2(v[1], v[0]) * 180 / std::numbers::pi;
        if (angle <= -90) angle += 180;
        if (angle > 90) angle -= 180;
        print("     {:>6s}°   stretched by the factor {}", number(round_to(angle, 1), "{:.1f}"),
              bold(number(l.real())));
    }
}

void step_formula(const ArrD& M) {
    const double a = M(0, 0), b = M(0, 1), c = M(1, 0), d = M(1, 1);
    print("STEP 3: the same without measuring. M v = λ v means: M − λI sends v to zero, so its determinant is 0.\n");
    print("     ({} − λ)({} − λ) − ({})·({}) = 0", number(a), number(d), number(b), number(c));
    print("     λ² − ({}) λ + ({}) = 0\n", number(a + d), number(a * d - b * c));
    const auto e = eigenvalues(M);
    if (std::abs(e[0].imag()) > 1e-12) {
        print("     λ = {} ± {} i.   No real number solves it: every arrow gets turned.", number(e[0].real()),
              number(std::abs(e[0].imag())));
        print("     The size of λ is √({}² + {}²) = {}: that is the average stretch per step.", number(e[0].real()),
              number(std::abs(e[0].imag())), bold(number(std::abs(e[0]))));
        return;
    }
    const double l1 = e[0].real(), l2 = e[1].real();
    const ArrD v1 = eigenvector(M, l1), v2 = eigenvector(M, l2);
    print("     λ = {} with the direction {}", bold(number(l1)), shown(v1, "{:.3f}"));
    print("     λ = {} with the direction {}\n", bold(number(l2)), shown(v2, "{:.3f}"));
    const double area = v1[0] * v2[1] - v1[1] * v2[0];
    if (std::abs(area) < 1e-9) {
        if (b == 0 && c == 0)
            print("  Every direction belongs to this eigenvalue: the matrix only stretches.");
        else
            print("  Both are the same direction. This matrix has only one, so not every start can be split.");
        return;
    }
    ArrD x;
    double k1 = 0, k2 = 0;
    for (const ArrD& start : {ArrD::of({3, 0}), ArrD::of({0, 3}), ArrD::of({3, 3})}) {  // one that is a real mix
        x = start;
        k1 = (x[0] * v2[1] - x[1] * v2[0]) / area;
        k2 = (v1[0] * x[1] - v1[1] * x[0]) / area;
        if (std::abs(k1) > 1e-9 && std::abs(k2) > 1e-9) break;
    }
    print("  Now split the start {} into these two directions: {} and {}.", shown(x), cyan(shown(v1 * k1)),
          yellow(shown(v2 * k2)));
    print("  From step to step the first part is only multiplied by {} and the second only by {}:\n", number(l1),
          number(l2));
    print("  {:>5s} {:>26s} {:>26s} {:>22s} {:>22s}", "step", "first part", "second part", "sum", "with the matrix");
    ArrD y = x;
    for (int n = 0; n <= 5; ++n) {
        const ArrD p = v1 * (k1 * std::pow(l1, n)), q = v2 * (k2 * std::pow(l2, n));
        print("  {:>5d} {:>26s} {:>26s} {:>22s} {:>22s}", n, shown(p), shown(q), shown(p + q), shown(y));
        y = matmul(M, y);
    }
    print("\n  In its own directions a matrix is nothing but a list of numbers.");
}

void step_again() {
    print("STEP 4: an RNN multiplies its memory by the same matrix in every step. This one can make an arrow");
    const ArrD W = ArrD::of({{0.9, 1}, {0, 0.5}});
    const double stretch = svd(W).S[0];
    print("up to {:.2f} times as long in ONE step. We use it 59 times. {:.2f}⁵⁹ would be {:.0e}. Predict the length.\n",
          stretch, stretch, std::pow(stretch, 59));
    print("     W = (0.9, 1) / (0, 0.5)     eigenvalues 0.9 and 0.5\n");
    ArrD x = ArrD::of({0, 1});
    for (int n = 0; n <= 59; ++n) {
        if (n <= 6 || n == 10 || n == 20 || n == 40 || n == 59)
            print("  step {:>2d}   {:>18s}   length {:>5.3f}  {}", n, shown(x, "{:.3f}"), norm(x),
                  bar(norm(x), 1.6, 40));
        x = matmul(W, x);
    }
    print("\n  It grows for three steps and then fades. The start is 2.5·(1, 0) − 2.5·(1, −0.4): two long parts that");
    print("  cancel. The second one fades by 0.5 per step. So the first one stands alone for a moment, and then");
    print("  it fades by 0.9 per step: 2.5 · 0.9⁵⁹ = {}.", bold(f("{:.3f}", 2.5 * std::pow(0.9, 59))));
    print("  The largest stretch limits ONE step. The largest eigenvalue decides the long run.");
}

void step_pagerank() {
    print("STEP 5: three pages. A links to B and C, B links to C, C links to A. A surfer clicks a random link in");
    print("85 of 100 cases and jumps to a random page otherwise. Which page is visited most?\n");
    const ArrD P = ArrD::of({{0, 0, 1}, {0.5, 0, 0}, {0.5, 1, 0}});
    ArrD x = full({3}, 1.0 / 3);
    ArrD goal = x;
    for (int k = 0; k < 400; ++k) goal = pagerank_step(P, goal, 0.85);
    print("  {:>5s}   {:<24s} {:<24s} {:<24s} {:>10s}", "click", "A", "B", "C", "error");
    for (int n = 0; n <= 20; ++n) {
        if (n <= 6 || n == 10 || n == 20) {
            std::string line = f("  {:>5d}   ", n);
            for (i64 i = 0; i < 3; ++i) line += f("{:.3f} ", x[i]) + cyan(bar(x[i], 0.5, 17, "█", "·")) + "  ";
            print("{} {:>10.1e}", line, sum(abs(x - goal)));
        }
        x = pagerank_step(P, x, 0.85);
    }
    print("\n  Multiplying again and again finds the answer. It is called {}. With billions of",
          bold("power iteration"));
    print("  pages it works in the same way: one step needs one multiplication per link, and the error shrinks to");
    print("  85% or less in every step, however many pages there are.");
}

void step_spread() {
    print("STEP 6: four texts have two numbers each: (−3, −2), (−1, 0), (1, 2), (3, 0). Only one number per text");
    print("may stay. We take the shadow on an arrow, and we want the shadows to be as far apart as possible.\n");
    const ArrD X = ArrD::of({{-3, -2}, {-1, 0}, {1, 2}, {3, 0}}), S = matmul(X.t(), X) / 4.0;
    const double best = std::atan2(1, 2) * 180 / std::numbers::pi;
    std::vector<double> angles;
    for (int a = 0; a < 180; a += 15) angles.push_back(a);
    angles.push_back(best);
    angles.push_back(best + 90);
    std::sort(angles.begin(), angles.end());
    print("  {:>9s} {:>30s} {:>8s}", "direction", "the four shadows", "spread");
    for (const double a : angles) {
        const ArrD u = arrow_at(a), shadows = matmul(X, u);
        const bool special = a == best || a == best + 90;
        const double spread = mean(shadows * shadows);
        const std::string drawn = bar(spread, 6, 36);
        print("  {:>8.1f}° {:>30s} {:>8.2f}   {}{}", a, shown(shadows, "{:.1f}"), spread,
              special ? green(drawn) : drawn,
              a == 0      ? "  keep only the first number"
              : a == 90   ? "  keep only the second number"
              : a == best ? green("  2x + y, the largest")
              : special   ? green("  x − 2y, the smallest")
                          : "");
    }
    print("\n  The spread is the average square of the shadows. The best and the worst direction stand at a right");
    print("  angle. They are the eigenvectors of S = {} / {} (variances and covariance), and the", shown(S.row(0)),
          shown(S.row(1)));
    print("  eigenvalues 6 and 1 are the spreads. One number keeps 6 of 7, that is 86%. This is {}.", bold("PCA"));
}

void step_ellipse() {
    const ArrD A = ArrD::of({{1.2, 0.4}, {1.1, 1.2}});
    print("STEP 7: send all arrows of length 1 through A = (1.2, 0.4) / (1.1, 1.2). Their tips form a circle (·).");
    print("What shape do the results (●) form?\n");
    constexpr int half_width = 21, half_height = 9;  // 11 characters and 5 lines per unit
    std::vector<std::vector<std::string>> cells(2 * half_height + 1, std::vector<std::string>(2 * half_width + 1, " "));
    const auto put = [&](const ArrD& p, const std::string& mark) {
        const long col = half_width + std::lround(p[0] * 11), row = half_height - std::lround(p[1] * 5);
        if (row >= 0 && row <= 2 * half_height && col >= 0 && col <= 2 * half_width)
            cells[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)] = mark;
    };
    for (int a = 0; a < 360; a += 4) put(arrow_at(a), dim("·"));
    for (int a = 0; a < 360; a += 2) put(matmul(A, arrow_at(a)), cyan("●"));
    for (int k = 1; k < 8; ++k) {
        put(ArrD::of({1.2, 1.6}) * (k / 8.0), green("+"));
        put(ArrD::of({-0.4, 0.3}) * (k / 8.0), yellow("+"));
    }
    const std::vector<std::string> notes = {"",
                                            "",
                                            "",
                                            "An ellipse. Its long half axis:",
                                            "  A(0.8, 0.6) = (1.2, 1.6), length " + green("2"),
                                            "Its short half axis:",
                                            "  A(−0.6, 0.8) = (−0.4, 0.3), length " + yellow("0.5"),
                                            "",
                                            "Right angles before:",
                                            "  0.8 · (−0.6) + 0.6 · 0.8 = 0",
                                            "and after:",
                                            "  1.2 · (−0.4) + 1.6 · 0.3 = 0",
                                            "",
                                            "2 and 0.5 are the " + bold("singular values") + "."};
    for (std::size_t r = 0; r < cells.size(); ++r)
        print("  {}  {}", join(cells[r], ""), r < notes.size() ? notes[r] : "");
    const ArrD copy = best_copy(A, 1), rest = A - copy;
    print("\n  Keep only the long axis: the copy {} / {} has rank 1.", shown(copy.row(0)), shown(copy.row(1)));
    print("  The error {} / {} has the length {}: exactly the singular value that we dropped.", shown(rest.row(0)),
          shown(rest.row(1)), bold(number(norm(rest))));
}

void step_line() {
    print("STEP 8: four months of traffic: 11, 10, 15 and 16 thousand requests per second. Which line fits best?");
    print("For every slope we take the best height and add up the squares of the misses.\n");
    const std::vector<double> t = {0, 1, 2, 3}, y = {11, 10, 15, 16};
    print("  {:>6s} {:>16s} {:>28s} {:>8s}", "slope", "line", "misses", "squares");
    for (const double slope : {0.0, 1.0, 1.5, 2.0, 2.5, 3.0, 4.0}) {
        const Line line{average(y) - slope * average(t), slope};
        const std::vector<double> r = residuals(line, t, y);
        const double s = sum_of_squares(r);
        const std::string drawn = bar(s, 26, 26);
        print("  {:>6.1f} {:>16s} {:>28s} {:>8.2f}   {}", slope, f("{:g} + {:g} t", line.start, slope),
              shown(ArrD::from(r)), s, slope == 2 ? green(drawn) + "  the smallest" : drawn);
    }
    print("\n  For slope 2 the misses are (1, −2, 1, 0). Seen as an arrow they stand at a right angle to (1, 1, 1, 1)");
    print("  and to (0, 1, 2, 3): 1 − 2 + 1 + 0 = 0 and 0 − 2 + 2 + 0 = 0. That is the sign of the best line, as");
    print("  with the shadow of an arrow: the shortest way to a line stands at a right angle to it. (The squares");
    print("  form a bowl. Go 0.5 away from slope 2, to the left or to the right, and you get the same 7.25.)");
    print("\nNow read \"Eigenvectors\" in eigen_svd/README.md again and explain it to someone. To go on:");
    print("./run eigen_svd/update_rank (LoRA) and ./run eigen_svd/trend (your own numbers).");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Inside a matrix: special directions, the long run, singular values, least squares.");
    const std::vector<double> m = args.reals("--matrix", {2, 2, 1, 3}, "four numbers, row by row, for steps 2 and 3");
    args.done();
    if (m.size() != 4 || (m[0] == 0 && m[1] == 0 && m[2] == 0 && m[3] == 0)) {
        eprint("--matrix needs four numbers, not all 0: first row, then second row");
        return 2;
    }
    const ArrD M({2, 2}, m);
    step_crawler();
    next_step();
    step_turn(M);
    next_step();
    step_formula(M);
    next_step();
    step_again();
    next_step();
    step_pagerank();
    next_step();
    step_spread();
    next_step();
    step_ellipse();
    next_step();
    step_line();
}
