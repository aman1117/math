/// Which curve is it? Type in what you measured, and this program tries the shapes of this module.
///
/// The trick: each of these shapes is a straight line if you look at it in the right way. For k/x plot
/// 1/y instead of y, for a power use logarithms on both axes. So the program fits six straight lines, turns
/// them back into curves and shows how far each curve is from your points. Then it predicts far away from
/// them: that is where two shapes that look alike become very different.
///
///     ./run functions/which_shape --example call            everybody talks to everybody
///     ./run functions/which_shape --example batch --noise 3 with measurement errors of 3%
///     ./run functions/which_shape --x 1 2 4 8 --y 12 6 3 1.5
#include <cmath>
#include <functional>
#include <map>
#include <set>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "common/term.hpp"
#include "common/worse.hpp"
#include "functions/shapes.hpp"

using namespace lab;
using namespace functions;

namespace {

using Values = std::vector<double>;

struct Example {
    std::string story;
    Values x;
    std::function<double(double)> fn;
};
const std::map<std::string, Example> EXAMPLES = {
    {"page",
     {"round-trip time (ms) → time of a page with 5 round trips and 20 ms of work",
      {10, 20, 40, 80, 160},
      [](double x) { return line(20, 5, x); }}},
    {"fleet",
     {"connections per server (thousands) → servers for 150 million connections",
      {100, 200, 400, 800, 1600},
      [](double x) { return shared_work(150e3, x); }}},
    {"call",
     {"people in a video call → streams, everybody to everybody",
      {5, 10, 20, 40, 80},
      [](double x) { return x * (x - 1); }}},
    {"batch",
     {"messages per batch → messages per ms (1 ms per batch and 0.01 ms per message)",
      {5, 10, 20, 40, 80, 160},
      [](double x) { return 100 * saturating(100, x); }}},
    {"queue",
     {"load of a server → response time (1 = empty server)",
      {0.1, 0.2, 0.4, 0.6, 0.8, 0.9},
      [](double x) { return blow_up(x); }}},
    {"retry",
     {"layers of services → calls at the bottom, if every layer tries 3 times",
      {1, 2, 3, 4, 5},
      [](double x) { return std::pow(3, x); }}},
};

/// The straight line through the points (u, v) with the smallest sum of squared errors.
struct Line {
    double a = 0, b = 0;
};
Line fit(const Values& u, const Values& v) {
    const double b = covariance(u, v) / variance(u);
    return {average(v) - b * average(u), b};
}
Values map_all(const Values& v, double (*fn)(double)) {
    Values out;
    for (const double x : v) out.push_back(fn(x));
    return out;
}
double one_over(double x) { return 1 / x; }
double ln(double x) { return std::log(x); }
/// The powers that have a name of their own.
std::string name_of(double p) {
    static const std::vector<std::pair<double, std::string>> names = {
        {-2, "an inverse square"}, {-1, "inverse proportion"},
        {0.5, "a square root"},    {1, "a line through 0"},
        {2, "a square"},           {3, "a cube"}};
    for (const auto& [exact, name] : names)
        if (std::abs(p - exact) < 0.005) return ": " + name;
    return "";
}
/// "20 + 5·x" or "20 − 5·x".
std::string a_plus_b(const Line& l, const std::string& x) {
    return f("{:.4g} {} {:.4g}·{}", l.a, l.b < 0 ? "−" : "+", std::abs(l.b), x);
}

struct Candidate {
    std::string shape, formula, note;
    std::function<double(double)> fn;
    double error = 0;  // the largest relative distance to a point
};

std::vector<Candidate> candidates(const Values& x, const Values& y) {
    std::vector<Candidate> all;
    const Line straight = fit(x, y);
    all.push_back({"straight line", a_plus_b(straight, "x"), "equal steps in x give equal steps in y",
                   [=](double t) { return line(straight.a, straight.b, t); }});
    if (*std::min_element(x.begin(), x.end()) > 0 &&
        *std::min_element(y.begin(), y.end()) > 0) {  // 1/x and ln x need positive numbers
        const Values lx = map_all(x, ln), ly = map_all(y, ln), ix = map_all(x, one_over), iy = map_all(y, one_over);
        const Line power_line = fit(lx, ly), exp_line = fit(x, ly), log_line = fit(lx, y), sat = fit(ix, iy),
                   wall = fit(x, iy);
        all.push_back(
            {"power", f("{:.4g}·x^{:.3g}", std::exp(power_line.a), power_line.b),
             f("twice the input, {:.3g} times the output{}", std::pow(2, power_line.b), name_of(power_line.b)),
             [=](double t) { return power(std::exp(power_line.a), power_line.b, t); }});
        if (sat.a > 0 && sat.b > 0)  // 1/y = 1/top + (k/top)·(1/x)
            all.push_back({"saturation", f("{:.4g}·x/(x + {:.4g})", 1 / sat.a, sat.b / sat.a),
                           f("a ceiling at {:.4g}, half of it at x = {:.4g}", 1 / sat.a, sat.b / sat.a),
                           [=](double t) { return saturating(sat.b / sat.a, t) / sat.a; }});
        if (sat.a > 0 && wall.b < 0 &&
            -wall.a / wall.b > *std::max_element(x.begin(), x.end()))  // 1/y falls along a line and hits 0 at the wall
            all.push_back({"blow-up", f("{:.4g}/(1 − x/{:.4g})", 1 / wall.a, -wall.a / wall.b),
                           f("explodes at x = {:.4g}", -wall.a / wall.b),
                           [=](double t) { return blow_up(-t * wall.b / wall.a) / wall.a; }});
        all.push_back({"exponential", f("{:.4g}·{:.4g}^x", std::exp(exp_line.a), std::exp(exp_line.b)),
                       f("one more input, {:.4g} times the output", std::exp(exp_line.b)),
                       [=](double t) { return std::exp(exp_line.a + exp_line.b * t); }});
        all.push_back({"logarithm", a_plus_b(log_line, "ln x"),
                       f("twice the input, always {:+.3g} for the output", log_line.b * std::log(2)),
                       [=](double t) { return line(log_line.a, log_line.b, std::log(t)); }});
    }
    double top = 0;
    for (const double v : y) top = std::max(top, std::abs(v));
    for (Candidate& c : all)
        for (std::size_t i = 0; i < x.size(); ++i)
            c.error = worse(c.error, std::abs(c.fn(x[i]) - y[i]) / (y[i] != 0 ? std::abs(y[i]) : top));
    std::stable_sort(all.begin(), all.end(), [](const Candidate& a, const Candidate& b) { return a.error < b.error; });
    return all;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Fit the shapes of this module to a few measurements.");
    std::vector<std::string> names;
    for (const auto& [name, e] : EXAMPLES) names.push_back(name);
    const std::string name = args.choice("--example", "batch", names, "a ready example");
    const double noise = args.real("--noise", 0, "random measurement error in percent");
    Values x = args.reals("--x", {}, "your inputs");
    Values y = args.reals("--y", {}, "your outputs, as many as inputs");
    const i64 seed = args.integer("--seed", 1, "another seed gives other measurement errors");
    args.done();
    const auto finite = [](const Values& v) {
        return std::all_of(v.begin(), v.end(), [](double a) { return std::isfinite(a); });
    };
    if (x.size() != y.size() || !finite(x) || !finite(y) ||
        (args.given("--x") && std::set<double>(x.begin(), x.end()).size() < 3)) {
        eprint("give at least three different numbers after --x and as many after --y");
        return 2;
    }
    if (!y.empty() && variance(y) == 0) {
        eprint("all outputs are the same, so the output does not depend on the input here: there is no shape to find");
        return 2;
    }
    if (!(noise >= 0 && noise <= 1000)) {
        eprint("--noise must be between 0 and 1000 percent");
        return 2;
    }
    if (x.empty()) {
        const Example& e = EXAMPLES.at(name);
        print("{}\n", e.story);
        x = e.x;
        Random rng(seed);
        for (const double v : x) y.push_back(e.fn(v) * (1 + noise / 100 * rng.gauss()));
    }

    print("  {:>10s} {:>12s} {:>12s} {:>10s}", "x", "y", "change", "factor");
    for (std::size_t i = 0; i < x.size(); ++i)
        print("  {:>10.4g} {:>12.4g} {:>12s} {:>10s}", x[i], y[i], i ? f("{:+.4g}", y[i] - y[i - 1]) : "",
              i && y[i - 1] != 0 ? f("× {:.3g}", y[i] / y[i - 1]) : "");

    const double largest = *std::max_element(x.begin(), x.end()),
                 far = 10 * (largest > 0 ? largest : *std::min_element(x.begin(), x.end()));
    const std::vector<Candidate> all = candidates(x, y);
    print("\n  {:14s} {:30s} {:>14s}   {:>16s}", "shape", "best curve", "largest error", f("at x = {:g}", far));
    for (const Candidate& c : all) {
        const std::string row = f("  {:14s} {:30s} {:>14s}   {:>16s}", c.shape, c.formula,
                                  c.error < 10 ? f("{:.1f}%", 100 * c.error) : "over 1,000%",
                                  c.shape == "blow-up" ? "beyond the wall" : f("{:.4g}", c.fn(far)));
        print("{}", &c == &all[0] ? green(row) : row);
    }
    if (all[0].error > 0.1) {
        print("\n  None of these shapes comes close: even the best one is {:.0f}% away from a point.{}",
              100 * all[0].error, all.size() == 1 ? " (With 0 or negative numbers only the line can be tried.)" : "");
        return 0;
    }
    print("\n  Best: {}. In words: {}.", bold(all[0].shape), all[0].note);
    if (all.size() > 1 && all[1].error < 2 * all[0].error + 0.01)
        print(
            "  But “{}” is almost as good. Measure at a much larger x to decide: the last column shows how far apart "
            "they are.",
            all[1].shape);
}
