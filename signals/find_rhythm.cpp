/// Find the rhythm in noisy numbers: take a signal apart into waves and look which ones are high.
///
/// Without --x the signal is made up: four weeks of a web shop, one number per hour, with a daily wave, quieter
/// weekends and noise. The program knows nothing about days or weeks. It asks for every wave: how much of you is in
/// here?
///
///     ./run signals/find_rhythm
///     ./run signals/find_rhythm --noise 800              you can't see the days any more, but the program still finds
///     them
///     ./run signals/find_rhythm --days 10                ten days are not a whole number of weeks: the week is spread
///     over several waves
///     ./run signals/find_rhythm --x 3 3 11 7 --keep 2    your own numbers
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "signals/traffic.hpp"

using namespace lab;
using namespace signals;

int main(int argc, char** argv) {
    Args args(argc, argv, "Which waves is a signal made of?");
    const int days = static_cast<int>(args.integer("--days", 28, "days of made-up traffic, one number per hour"));
    const double noise = args.real("--noise", 150, "standard deviation of the random part");
    const i64 seed = args.integer("--seed", 1, "another seed gives other noise");
    const int keep = static_cast<int>(args.integer("--keep", 5, "how many of the highest waves are shown"));
    const std::vector<double> own = args.reals("--x", {}, "your own numbers, at least 4");
    args.done();
    if ((!own.empty() && own.size() < 4) || days < 2 || days > 120 || !(noise >= 0) || keep < 1) {
        print("Please give at least 4 numbers, between 2 and 120 days, --noise 0 or more, and --keep 1 or more.");
        return 1;
    }
    const bool shop = own.empty();
    const List x = shop ? noisy_traffic(days, noise, static_cast<std::uint64_t>(seed)) : own;
    const auto n = static_cast<double>(x.size());

    if (shop) {
        print("{} days of traffic, one character for 3 hours, one line per week (Monday first):\n", days);
        const List blocks = pool(x, 3, [](const List& b) { return average(b); });
        const auto [lo, hi] = std::minmax_element(blocks.begin(), blocks.end());
        for (std::size_t i = 0; i < blocks.size(); i += 56)
            print("  {}", sparkline(List(blocks.begin() + static_cast<std::ptrdiff_t>(i),
                                         blocks.begin() + static_cast<std::ptrdiff_t>(std::min(i + 56, blocks.size()))),
                                    *lo, *hi));
    } else {
        print("Your {} numbers:  {}", x.size(), sparkline(x));
    }

    const Recipe r = recipe(x);
    const std::vector<std::size_t> best = r.strongest();
    const std::string unit = shop ? "hours" : "steps";
    double size = 0;
    for (const double v : x) size = std::max(size, std::abs(v));
    const auto height = [&](std::size_t k) {
        return r.height(k) < 1e-12 * size ? 0.0 : r.height(k);
    };  // below that it is only rounding
    print("\nThe mean is {:.4g}. The highest waves of all {}:\n", r.a[0], best.size());
    print("{:>18s} {:>16s} {:>10s}", "turns in the data", f("period ({})", unit), "height");
    for (std::size_t i = 0; i < std::min(best.size(), static_cast<std::size_t>(keep)); ++i) {
        const std::size_t k = best[i];
        const double period = n / static_cast<double>(k);
        const std::string name = !shop                                         ? ""
                                 : k == static_cast<std::size_t>(days)         ? "  a day"
                                 : k * 7 == static_cast<std::size_t>(days)     ? "  a week"
                                 : k * 7 == 2 * static_cast<std::size_t>(days) ? "  half a week"
                                                                               : "";
        print("{:>18d} {:>16.1f} {:>10.4g}   {}{}", static_cast<int>(k), period, height(k),
              blue(bar(height(k), height(best[0]), 30)), green(name));
    }
    if (shop && noise > 0) {
        // Noise makes waves, too. The square of their height is 4 * noise^2 / n on average and exponentially
        // distributed, so the highest of m such waves has about 1 + 1/2 + ... + 1/m times this square.
        double harmonic = 0;
        for (std::size_t k = 1; k <= best.size(); ++k) harmonic += 1 / static_cast<double>(k);
        print(
            "\nNoise alone makes waves with a height of up to about {:.0f}. Only a wave that is clearly higher tells "
            "you something.",
            2 * noise * std::sqrt(harmonic / n));
    }

    print("\nAdd the waves up again, the highest first. How far is a typical number from the data?\n");
    std::vector<std::size_t> used{0};
    for (std::size_t i = 0; i <= best.size(); ++i) {
        if (i > 0) used.push_back(best[i - 1]);
        if (i > 5 && i != 10 && i != 50 && i != best.size()) continue;
        print("{:>10s} {:>4d} {:<5s}   {:>8.2f}", "mean and", static_cast<int>(i), i == 1 ? "wave" : "waves",
              std::sqrt(mean_square_error(x, r.only(used).rebuild())));
    }
    if (shop) {
        if (noise >= 100)
            print(
                "\nAfter the first few waves the error is about as large as the noise ({:g}). The other waves mostly "
                "copy the noise.",
                noise);
        else
            print(
                "\nThere is little noise here, and still a few waves are not enough: a weekend starts and ends "
                "suddenly, and such edges need many waves.");
        print("All of them together give back every number exactly.");
        if (days < 7)
            print("{} days are less than a week, so these numbers can't show a weekly rhythm.", days);
        else if (days % 7)
            print(
                "In {} days a week makes {:.1f} turns, and no wave does that. So the weekly rhythm is spread, mostly "
                "over the waves with {} and {} turns.",
                days, days / 7.0, days / 7, days / 7 + 1);
    } else {
        print("\nAll waves together give back every number exactly: a list of numbers IS a sum of waves.");
    }
}
