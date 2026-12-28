/// Your own scores through a softmax: every number of the calculation, the temperature, and the
/// reason why real code subtracts the largest score first.
///
///     ./run exponents_logs/softmax
///     ./run exponents_logs/softmax --scores 2 0 -2 --temperature 0.5
///     ./run exponents_logs/softmax --shift 800          add 800 to every score
#include <algorithm>
#include <cmath>
#include <limits>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

using Vec = std::vector<double>;

/// The formula exactly as it is written in the lesson. For large scores e^z becomes infinite.
Vec as_written(const Vec& z) {
    double sum = 0;
    for (const double v : z) sum += std::exp(v);
    Vec p;
    for (const double v : z) p.push_back(std::exp(v) / sum);
    return p;
}

/// The same after subtracting the maximum m: the largest exponential is e^0 = 1.
Vec safe(const Vec& z) {
    const double m = *std::max_element(z.begin(), z.end());
    Vec moved;
    for (const double v : z) moved.push_back(v - m);
    return as_written(moved);
}

double logsumexp(const Vec& z) {
    const double m = *std::max_element(z.begin(), z.end());
    double sum = 0;
    for (const double v : z) sum += std::exp(v - m);
    return m + std::log(sum);
}

Vec each(const Vec& z, double add, double divide) {
    Vec out;
    for (const double v : z) out.push_back((v + add) / divide);
    return out;
}

std::string shares(const Vec& p) {
    std::string line;
    for (const double v : p) line += std::isnan(v) ? red("     nan") : f("{:>8.3f}", v);
    return line;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Softmax, temperature and log-sum-exp with your own scores.");
    const Vec scores = args.reals("--scores", {2, 1, 0}, "one score per class (2 to 10 of them)");
    const double T = args.real("--temperature", 1, "divide the scores by this number first");
    const double shift = args.real("--shift", 1000, "add this number to every score in part 2");
    args.done();
    const auto too_large = [](double v) {
        return !(std::abs(v) <= 1e9);
    };  // a double has 16 digits: beyond that, differences like 0.1 get lost
    if (scores.size() < 2 || scores.size() > 10 || std::any_of(scores.begin(), scores.end(), too_large) ||
        !(T >= 1e-9 && T <= 1e9) || too_large(shift)) {
        eprint(
            "give 2 to 10 scores and a temperature above 0 (scores and shift at most 1e9 in size, temperature from "
            "1e-9 to 1e9)");
        return 2;
    }

    const Vec z = each(scores, 0, T), p = safe(z);
    double sum = 0;
    for (const double v : z) sum += std::exp(v);
    print("1. From scores to shares at temperature {:g}.\n", T);
    print("  {:>8s} {:>10s} {:>14s} {:>9s}", "score", "÷ T", "e^(score/T)", "share");
    for (std::size_t k = 0; k < z.size(); ++k)
        print("  {:>8g} {:>10.4g} {:>14.4g} {:>9.3f}  {}", scores[k], z[k], std::exp(z[k]), p[k], bar(p[k], 1, 36));
    print("  {:>8s} {:>10s} {:>14.4g} {:>9.3f}\n", "", "sum", sum, 1.0);

    print("2. Add the same number to every score. Only the differences count, so nothing may change.\n");
    print("  {:>12s}   {:<{}}   {}", "added", "the formula as written", static_cast<int>(8 * z.size()),
          "after subtracting the maximum");
    for (const double c : {0.0, 10.0, shift})
        print("  {:>12g}   {}   {}", c, shares(as_written(each(scores, c, T))), shares(safe(each(scores, c, T))));
    print("\n  The largest number a double can store is about e^{:.1f}, the smallest about e^{:.1f}. Outside",
          std::log(std::numeric_limits<double>::max()), std::log(std::numeric_limits<double>::denorm_min()));
    print("  of that, e^z becomes infinite or 0. Then the division is infinite / infinite or 0 / 0, and both");
    print("  are \"not a number\" (nan). The second column never gets there: its largest e^z is always 1.\n");

    print("3. Other temperatures for the same scores.\n");
    for (const double t : {0.1, 0.5, 1.0, 2.0, 10.0}) print("  T = {:<5g} {}", t, shares(safe(each(scores, 0, t))));
    print("\n  Cold: the best score takes everything. Hot: all shares become {:.3f}. The order never changes.\n",
          1.0 / static_cast<double>(z.size()));

    const double m = *std::max_element(z.begin(), z.end()), all = logsumexp(z);
    print("4. log-sum-exp = {:.4f}: between the largest score {:g} and {:g} + ln {} = {:.4f}.", all, m, m, z.size(),
          m + std::log(static_cast<double>(z.size())));
    print("   The loss is log-sum-exp minus the score of the correct class:");
    for (std::size_t k = 0; k < z.size(); ++k)
        print("     if class {} is correct: {:.4f} − {} = {:.4f}", k + 1, all,
              f(z[k] < 0 ? "({:.4g})" : "{:.4g}", z[k]), all - z[k]);
}
