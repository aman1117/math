/// How wrong are the shortcuts for small numbers? First for your own n and p: is 1 − np good enough for
/// (1 − p)^n? Then for 14 shortcuts of the same kind, most of them from the system-design repo.
///
///     ./run derivatives/shortcuts                          ten services with 99.99% each
///     ./run derivatives/shortcuts --n 2000 --p 0.001       p is tiny, and still the shortcut breaks
#include <cmath>
#include <string>
#include <vector>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

/// The share by which the shortcut is too high (+) or too low (−).
double off(double shortcut, double exact) { return shortcut / exact - 1; }

struct Place {
    std::string what;
    std::string spec;  ///< how to print the two values
    double exact, shortcut;
};

/// Where a machine for the price share s pays off: each of r interruptions per hour costs a restart R and
/// the work since the last save (every C hours). Solved by halving, because the exact formula can't be turned round.
double break_even(double s, double C, double R) {
    double lo = 1e-6, hi = 100;
    for (int k = 0; k < 200; ++k) {
        const double r = (lo + hi) / 2, hours = (1 / r + R) * std::expm1(r * C);
        (s * hours / C < 1 ? lo : hi) = r;
    }
    return lo;
}

std::vector<Place> places() {
    const auto entropy = [](double q) { return -q * std::log2(q) - (1 - q) * std::log2(1 - q); };
    const auto copies = [](double p, double S, double group) { return S * -std::expm1(group * std::log1p(-p / S)); };
    const double pi = std::acos(-1.0);
    return {
        {"ten services with 99.99% each: share of the time that the page is down", "{:.6f}",
         -std::expm1(10 * std::log1p(-1e-4)), 10 * 1e-4},
        {"a billion random 64-bit ids: chance that two are equal", "{:.6f}", -std::expm1(-1e18 / std::exp2(65)),
         1e18 / std::exp2(65)},
        {"a disk that lives 50 years on average: chance that it fails this year", "{:.6f}", -std::expm1(-1 / 50.0),
         1 / 50.0},
        {"cuckoo filter, 12-bit fingerprints, 8 places: chance of a false match", "{:.6f}",
         -std::expm1(8 * std::log1p(-std::exp2(-12))), 8 * std::exp2(-12)},
        {"sketch with 1% error: logarithm of the bucket width", "{:.6f}", std::log(1.01 / 0.99), 2 * 0.01},
        {"resolver, 1,000 questions/s, 300 s memory: questions/s that it passes on", "{:.6f}",
         1000 / (1 + 1000.0 * 300), 1 / 300.0},
        {"paging through 10,000 rows, 20 per page: rows read", "{:,.0f}", 10000 / 2.0 * (10000 / 20.0 + 1), 1e8 / 40},
        {"a user walks 42 m on a map with 1 km cells: chance of a new cell", "{:.6f}",
         4 * 42 / (pi * 1000) - 42.0 * 42 / (pi * 1e6), 4 * 42 / (pi * 1000)},
        {"best time between two saves of 2 s, a crash every 11,135 s: seconds", "{:.1f}",
         std::sqrt(2 * 11135 * 2.0) - 2, std::sqrt(2 * 11135 * 2.0)},
        {"a word in 0.1% of the documents: bits for each entry in its list", "{:.4f}", entropy(0.001) / 0.001,
         std::log2(1000) + 1.44},
        {"Bloom filter, 1,000 writes into 1,000 bits: share of bits still 0", "{:.6f}", std::pow(1 - 1e-3, 1000),
         std::exp(-1)},
        {"chat group of 99, 30% online, 330 gateways: copies of a message", "{:.1f}", copies(0.3, 330, 99), 0.3 * 99},
        {"chat group of 1,000: copies of a message", "{:.1f}", copies(0.3, 330, 1000), 0.3 * 1000},
        {"cheap machines that get interrupted: break-even, interruptions per hour", "{:.2f}", break_even(0.3, 1, 0.1),
         (1 - 0.3) / (0.5 + 0.1)},
    };
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "How wrong are the shortcuts for small numbers?");
    const double n = std::round(args.real("--n", 10, "how many steps, a whole number"));  // real: 1e12 is allowed
    const double p = args.real("--p", 0.0001, "the probability that one step fails");
    args.done();
    if (!(n >= 1) || !(p > 0 && p < 1)) {
        eprint("--n must be at least 1 and --p between 0 and 1");
        return 2;
    }

    const double np = n * p, truth = std::exp(n * std::log1p(-p)), low = 1 - np, high = std::exp(-np);
    print("{}, and each step fails with probability {:g}. The product np is {:g}.",
          n == 1 ? "1 step" : f("{:,.0f} steps", n), p, np);
    print("How likely is it that nothing fails?\n");
    print("  shortcut 1 − np        {:>14.8f}   too low by  {:.1e}", low, truth - low);
    print("  exact (1 − p)^n        {:>14.8f}", truth);
    print("  shortcut e^(−np)       {:>14.8f}   too high by {:.1e}\n", high, high - truth);
    print("  The truth always lies between the two. They are at most (np)²/2 = {:.1e} apart.", np * np / 2);
    if (np <= 0.1)
        print("  np is small, so {}.", green("both shortcuts are fine"));
    else if (p > 0.1)
        print("  Each single step already fails often, so {}. Take the exact formula.",
              yellow("e^(−np) is only a first guess, too"));
    else if (low > 0)
        print("  np is not small, so {}.", yellow("1 − np is only a first guess; take e^(−np)"));
    else
        print("  np is 1 or more. {}. Take e^(−np).",
              red("1 − np is useless: a probability can't be 0 here, or negative"));

    print("\n\nThe same idea in other places. One part is much smaller than another, so somebody left it out:\n");
    print("  {:<76s} {:>11s} {:>11s} {:>9s}", "", "exact", "shortcut", "off by");
    for (const Place& q : places()) {
        const double e = off(q.shortcut, q.exact);
        const std::string share = std::abs(e) < 0.00005 ? "0.00%" : replace_all(f("{:+.2f}%", 100 * e), "-", "−");
        print("  {:<76s} {:>11s} {:>11s} {}", q.what, f(q.spec, q.exact), f(q.spec, q.shortcut),
              std::abs(e) < 0.06 ? green(rjust(share, 9)) : red(rjust(share, 9)));
    }
    print(
        "\nThe last two are too far off to be used. In the chat group the \"small\" number of copies, 300, is almost "
        "as");
    print("large as the number of gateways. For the cheap machines, \"few interruptions\" are nearly two per hour.");
}
