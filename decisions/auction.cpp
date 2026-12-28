/// What should you bid? Two auctions for the same thing, and only the price differs.
///
/// Second price: the highest bid wins and pays the second-highest bid. Honesty is the best plan,
/// whatever the others do. First price: the winner pays what he bid. Now the best bid is lower than
/// the value, and how much lower depends on the number of rivals.
///
///     ./run decisions/auction
///     ./run decisions/auction --rivals 4                  more rivals: bid closer to the value
///     ./run decisions/auction --value 3.5 --most 5
#include <algorithm>
#include <array>
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "decisions/rules.hpp"

using namespace lab;

int main(int argc, char** argv) {
    Args args(argc, argv, "Second price or first price: which bid brings the most?");
    const double value = args.real("--value", 2, "what the thing is worth to you, in dollars");
    const int rivals = static_cast<int>(args.integer("--rivals", 1, "how many others bid"));
    const double most = args.real("--most", 4, "the value of each rival is a random number between 0 and this");
    const int rounds = static_cast<int>(args.integer("--rounds", 400000, "how many auctions are simulated"));
    const i64 seed = args.integer("--seed", 1, "another seed gives other rivals");
    args.done();
    if (value <= 0 || most < value || rivals < 1 || rivals > 100 || rounds < 1000 || rounds > 10'000'000) {
        eprint("need 0 < --value <= --most, 1 to 100 rivals and 1,000 to 10,000,000 rounds");
        return 2;
    }

    print("The thing is worth {:g} dollars to you.\n", value);
    print("1. Second price, case by case. You win {:g} minus the price if your bid is the highest.\n", value);
    print("   {:>26s} | {:>12s} {:>12s} {:>12s}", "highest bid of the others", f("you bid {:g}", value / 2),
          f("you bid {:g}", value), f("you bid {:g}", value * 1.5));
    for (const double share : {0.25, 0.75, 1.25, 1.75}) {
        const double other = share * value;
        const auto cell = [&](double bid) {
            return bid > other ? f("{:+.2f}", decisions::second_price_gain(value, bid, other)) : std::string("lost: 0");
        };
        print("   {:>26.2f} | {:>12s} {:>12s} {:>12s}", other, cell(value / 2), cell(value), cell(value * 1.5));
    }
    print("\n   No column is better than the honest one in any row. A lower bid misses a good deal,");
    print("   a higher bid buys something for more than it is worth.\n");

    // In a first-price auction everybody bids less than the value. If all n bidders bid (n - 1) / n of
    // their value, nobody gains by changing his own bid alone.
    const double part = static_cast<double>(rivals) / (rivals + 1);
    Generator rng(static_cast<u64>(seed));
    std::vector<double> top;
    for (int r = 0; r < rounds; ++r) {
        double best = 0;
        for (int k = 0; k < rivals; ++k) best = std::max(best, rng.uniform(0, most));
        top.push_back(best);
    }
    print("2. Many auctions against {} rival{}, each with a random value between 0 and {:g} dollars.", rivals,
          rivals == 1 ? "" : "s", most);
    print("   Second price: the rivals bid their value. First price: they bid {}/{} of it.\n", rivals, rivals + 1);
    print("   {:>9s} | {:^24s} | {:^24s}", "", "second price", "first price");
    print("   {:>9s} | {:>10s} {:>13s} | {:>10s} {:>13s}", "your bid", "you win", "average gain", "you win",
          "average gain");
    const int steps = 12;
    std::vector<std::array<double, 4>> rows;
    for (int i = 1; i <= steps; ++i) {
        const double bid = value * 1.5 * i / steps;
        std::array<double, 4> r{};
        for (const double t : top) {
            r[0] += (bid > t) / static_cast<double>(rounds);
            r[1] += decisions::second_price_gain(value, bid, t) / rounds;
            r[2] += (bid > part * t) / static_cast<double>(rounds);
            r[3] += decisions::first_price_gain(value, bid, part * t) / rounds;
        }
        rows.push_back(r);
    }
    // Start with the honest bid: another one is marked only if it brought more. With the second price
    // that never happens, because no other bid is better in any single auction.
    const std::size_t honest = 2 * steps / 3 - 1;
    std::size_t best2 = honest, best1 = honest;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (rows[i][1] > rows[best2][1]) best2 = i;
        if (rows[i][3] > rows[best1][3]) best1 = i;
    }
    const bool won = rows[best1][3] > 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto cell = [&](double gain, bool best) {
            return best ? green(f("{:>13.3f}", gain)) : f("{:>13.3f}", gain);
        };
        print("   {:>9.3f} | {:>10.0%} {} | {:>10.0%} {} {}", value * 1.5 * static_cast<double>(i + 1) / steps,
              rows[i][0], cell(rows[i][1], i == best2), rows[i][2], cell(rows[i][3], won && i == best1),
              i == best2          ? i == honest ? "← best with second price: your value" : "← best with second price"
              : won && i == best1 ? "← best with first price"
                                  : "");
    }
    if (const double wins = std::round(rows[honest][0] * rounds); wins < 1000)
        print(
            "\n   Careful: with an honest bid you won only {:,.0f} of these {:,} auctions, so the averages say "
            "little.\n   Take fewer rivals or more --rounds.",
            wins, rounds);
    print("\n   First price: the best bid is {}/{} of your value, here {:.4g}. More rivals push it up towards {:g}.",
          rivals, rivals + 1, part * value, value);
    print("   Second price: the best bid is {:g}, for any number of rivals and whatever they bid.", value);
}
