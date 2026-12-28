#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "decisions/rules.hpp"
#include "review/problem.hpp"

namespace decisions {

using namespace lab;
using review::Problem;

/// "1 dollar", "7 dollars"
inline std::string dollars(double n) { return f("{:g} dollar{}", n, n == 1 ? "" : "s"); }

// ---------------------------------------------------------------- expected loss

inline Problem fraud_threshold(Random& rng) {
    const int price = static_cast<int>(rng.randint(2, 60)) * 10, margin = static_cast<int>(rng.randint(1, 9)) * 10,
              fee = rng.choice(std::vector<int>{10, 15, 20, 25});
    const double wrong = price * margin / 100.0, goods = price - wrong, missed = goods + fee,
                 x = 100 * threshold(wrong, missed);
    return {
        f("A shop buys something for {:g} dollars and sells it for {}. If a payment turns out to be fraud, the goods "
          "are gone, the {} dollars go back to the owner of the card, and the bank takes a fee of {} dollars. Above "
          "which probability of fraud should the shop block a payment, in %?",
          goods, price, price, fee),
        x, "%",
        f("A wrong block costs the profit: {} − {:g} = {:g} dollars.\nA missed fraud costs the goods and the fee: {:g} "
          "+ {} = {:g} dollars. (The price came and went.)\nBlock above (cost of a wrong block) / (both costs) = "
          "{:g} / ({:g} + {:g}) = {:.4g}%",
          price, goods, wrong, goods, fee, missed, wrong, wrong, missed, x)};
}

inline Problem cheaper_choice(Random& rng) {
    const int p = static_cast<int>(rng.randint(2, 60)), missed = static_cast<int>(rng.randint(4, 40)) * 5,
              wrong = static_cast<int>(rng.randint(1, 20)) * 5;
    const double nothing = p * missed / 100.0, act = (100 - p) * wrong / 100.0, x = std::min(nothing, act);
    return {f("A classifier is well calibrated and says that a post is harmful with a probability of {}%. Leaving a "
              "harmful post online costs {}, hiding a harmless one costs {} (in points). You take the choice with the "
              "smaller "
              "expected loss. How large is this loss?",
              p, missed, wrong),
            x, "points",
            f("Leave it: {:g} × {} = {:.4g}.\nHide it: {:g} × {} = {:.4g}.\n", p / 100.0, missed, nothing,
              1 - p / 100.0, wrong, act) +
                (nothing == act
                     ? "Both cost the same, so it doesn't matter what you do."
                     : f("The smaller one is {:.4g}, so {}.", x, nothing < act ? "leave it online" : "hide it"))};
}

inline Problem wait_or_move(Random& rng) {
    const int wait = static_cast<int>(rng.randint(2, 20)), gone = static_cast<int>(rng.randint(3, 19)) * 5,
              move = static_cast<int>(rng.randint(4, 24)) * 10;
    const double x = wait + (100 - gone) * move / 100.0;
    return {f("A disk array is slow. {}% of such faults are gone after {} minutes. Moving to the spare system means {} "
              "minutes of slow service, in any case. If you wait {} minutes first and move only if the fault is still "
              "there: how many slow minutes do you expect on average?",
              gone, wait, move, wait),
            x, "minutes",
            f("The {} minutes of waiting are certain. After that you must move in {}% of the cases:\n{} + {:g} × {} = "
              "{:.4g} minutes. Moving at once would cost {}, so {}.",
              wait, 100 - gone, wait, 1 - gone / 100.0, move, x, move,
              x < move   ? "wait"
              : x > move ? "move at once"
                         : "both are equally good")};
}

// ---------------------------------------------------------------- break-even points

inline Problem contract_hours(Random& rng) {
    const int hourly = static_cast<int>(rng.randint(10, 60)),
              contract = static_cast<int>(std::lround(hourly * static_cast<double>(rng.randint(30, 75)) / 100));
    const double x = 168.0 * contract / hourly;
    return {
        f("A server costs {} cents per hour if you rent it by the hour. With a contract it costs {} cents per hour, "
          "but you pay for all 168 hours of the week. From how many hours of use per week is the contract cheaper?",
          hourly, contract),
        x, "hours",
        f("The contract costs 168 × {} = {:,} cents a week, whatever you do.\nBy the hour that is enough for {:,} / {} "
          "= {:.4g} hours, or {:.3g}% of the week.",
          contract, 168 * contract, 168 * contract, hourly, x, 100.0 * contract / hourly)};
}

inline Problem own_or_vendor(Random& rng) {
    const int build = static_cast<int>(rng.randint(5, 60)) * 10000, run = static_cast<int>(rng.randint(4, 40)) * 500,
              saving = static_cast<int>(rng.randint(8, 40)) * 500;
    const double x = static_cast<double>(build) / saving;
    return {f("A vendor takes {:,} dollars a month. Your own version costs {:,} dollars once, and then {:,} dollars a "
              "month. After how many months has it paid off?",
              run + saving, build, run),
            x, "months",
            f("Every month your own version saves {:,} − {:,} = {:,} dollars.\nThe extra cost at the start, divided by "
              "the saving per month: {:,} / {:,} = {:.4g}",
              run + saving, run, saving, build, saving, x)};
}

inline Problem money_that_is_gone(Random& rng) {
    const int spent = static_cast<int>(rng.randint(10, 90)) * 10000,
              rest = static_cast<int>(rng.randint(5, 50)) * 10000, saving = static_cast<int>(rng.randint(4, 40)) * 1000;
    const double x = static_cast<double>(rest) / saving;
    return {f("Your team has spent {:,} dollars on a new tool. Finishing it costs another {:,} dollars. Then it saves "
              "{:,} dollars a month. You must decide today whether to finish it. After how many months has the money "
              "that you still have to spend paid off?",
              spent, rest, saving),
            x, "months",
            f("The {:,} dollars are gone, whatever you decide. They stand on both sides and cancel.\nOnly what is "
              "still ahead counts: {:,} / {:,} = {:.4g} months.",
              spent, rest, saving, x)};
}

inline Problem index_or_scan(Random& rng) {
    const int per_share = static_cast<int>(rng.randint(1, 8)) * 50;
    const double items = static_cast<double>(rng.randint(1, 9)) * rng.choice(std::vector<double>{1e4, 1e5, 1e6}),
                 x = 100 * std::sqrt(per_share / items);
    return {f("A search may return only a share s of all {:,.0f} items. Walking through the index costs {} / s "
              "comparisons. Comparing with all allowed items costs s × {:,.0f}. At which share do both cost the same, "
              "in %?",
              items, per_share, items),
            x, "%",
            f("Set them equal: {} / s = s × {:,.0f}, so s² = {} / {:,.0f}.\ns = {:.4g}, that is {:.4g}%. Below this "
              "share the plain comparison is cheaper.",
              per_share, items, per_share, items, x / 100, x)};
}

// ---------------------------------------------------------------- the newsvendor

inline Problem which_percentile(Random& rng) {
    const int few = static_cast<int>(rng.randint(2, 60)), many = static_cast<int>(rng.randint(1, 20));
    const double x = 100 * threshold(few, many);
    return {f("A missing server costs you {} an hour, an idle one {}. Which percentile of the demand should your fleet "
              "cover? (For the 95th percentile type 95.)",
              dollars(few), dollars(many)),
            x, "",
            f("The critical ratio is (cost of too few) / (both costs):\n{} / ({} + {}) = {:.4g}, so the {:.4g}th "
              "percentile. The average does not matter.",
              few, few, many, x / 100, x)};
}

inline Problem ready_machines(Random& rng) {
    const auto [few, many] =
        rng.choice(std::vector<std::pair<int, int>>{{7, 1}, {3, 1}, {2, 1}, {5, 1}, {11, 1}, {1, 2}, {1, 3}, {5, 2}});
    std::vector<int> need;
    for (int i = 0; i < 10; ++i)
        need.push_back(static_cast<int>(rng.randint(1, 9)) +
                       (rng.below(5) == 0 ? static_cast<int>(rng.randint(1, 8)) : 0));
    std::sort(need.begin(), need.end());
    const double ratio = threshold(few, many);
    const int best = best_stock(need, few, many), place = static_cast<int>(std::ceil(10 * ratio));
    std::vector<std::string> shown;
    for (const int n : need) shown.push_back(f("{}", n));
    return {
        f("The last ten days needed so many machines (sorted): {}. A missing machine costs {} a day, an idle one {}. "
          "How many machines do you prepare for every day?",
          join(shown, ", "), dollars(few), dollars(many)),
        static_cast<double>(best), "",
        f("The critical ratio is {} / ({} + {}) = {:.3g}: have enough on at least that share of the days.\n{:.3g} × 10 "
          "= {:.3g}, so on {} of the ten days (round up).\nCount in the sorted list: the value at place {} is {}.",
          few, few, many, ratio, ratio, 10 * ratio, place, place, best)};
}

inline Problem bell_curve_fleet(Random& rng) {
    const auto [times, z] =
        rng.choice(std::vector<std::pair<int, double>>{{9, 1.282}, {19, 1.645}, {39, 1.960}, {99, 2.326}});
    const int mean = static_cast<int>(rng.randint(2, 40)) * 50,
              sd = static_cast<int>(rng.randint(2, 20)) * mean / 100 + 1;
    const double x = std::ceil(mean + z * sd);
    return {f("The demand of the peak hour is a bell curve with a mean of {} servers and a standard deviation of {}. A "
              "missing server costs {} times as much as an idle one. How many servers do you prepare? "
              "({:g}% of a bell curve lies below the mean plus {:.3f} standard deviations.)",
              mean, sd, times, 100.0 * times / (times + 1), z),
            x, "servers",
            f("The critical ratio is {} / {} = {:g}, so cover the {:g}th percentile.\n{} + {:.3f} × {} = {:.1f}, so "
              "{:g} servers.",
              times, times + 1, static_cast<double>(times) / (times + 1), 100.0 * times / (times + 1), mean, z, sd,
              mean + z * sd, x),
            0.005};
}

// ---------------------------------------------------------------- trade-offs

inline Problem who_stays(Random& rng) {
    std::vector<std::vector<double>> options;
    std::vector<std::string> lines;
    while (options.size() < 5) {
        const std::vector<double> design = {static_cast<double>(rng.randint(1, 20)),
                                            static_cast<double>(rng.randint(1, 20)) * 10};
        if (std::find(options.begin(), options.end(), design) != options.end())
            continue;  // two equal designs would both stay, and that is confusing
        lines.push_back(f("{}: {}, {:g} ms", std::string(1, static_cast<char>('A' + static_cast<int>(options.size()))),
                          dollars(design[0]), design[1]));
        options.push_back(design);
    }
    const std::vector<std::size_t> front = pareto_front(options);
    std::string steps;
    for (std::size_t i = 0; i < options.size(); ++i) {
        const auto by =
            std::find_if(options.begin(), options.end(), [&](const auto& o) { return dominates(o, options[i]); });
        const std::string name(1, static_cast<char>('A' + static_cast<int>(i)));
        steps += by == options.end()
                     ? f("{} stays: no other option is at least as good in both.\n", name)
                     : f("{} is out: {} is nowhere worse and somewhere better.\n", name,
                         std::string(1, static_cast<char>('A' + static_cast<int>(by - options.begin()))));
    }
    return {f("Five designs with their monthly cost and their latency: {}. Only these two numbers matter, and smaller "
              "is better. How many designs are left when you cross out every dominated one?",
              join(lines, "; ")),
            static_cast<double>(front.size()), "", steps + f("{} left.", front.size())};
}

inline Problem next_step_buys(Random& rng) {
    const int wait1 = static_cast<int>(rng.randint(1, 10)) * 100, more = static_cast<int>(rng.randint(2, 40)) * 100,
              points10 = static_cast<int>(rng.randint(1, 60));
    const double share1 = static_cast<double>(rng.randint(900, 939)) / 10, x = points10 / 10.0 / (more / 1000.0);
    return {f("A program waits {} ms for late events and then counts {:.1f}% of all events in time. If it waits {} ms, "
              "it counts {:.1f}%. How many percentage points does each extra second of waiting buy in this step?",
              wait1, share1, wait1 + more, share1 + points10 / 10.0),
            x, "",
            f("The step costs {} − {} = {} ms = {:g} s and brings {:.1f} points.\n{:.1f} / {:g} = {:.4g} points per "
              "second. Compare this with the step before: a sudden fall is the knee.",
              wait1 + more, wait1, more, more / 1000.0, points10 / 10.0, points10 / 10.0, more / 1000.0, x)};
}

// ---------------------------------------------------------------- explore or exploit

inline Problem upper_end_score(Random& rng) {
    const int shown = static_cast<int>(rng.randint(5, 80)), good = static_cast<int>(rng.randint(1, shown - 1)),
              total = shown + static_cast<int>(rng.randint(2, 40)) * 10;
    const Arm a{static_cast<double>(shown), static_cast<double>(good)};
    const double x = upper_end(a, total);
    return {f("After {} views in total, headline A has {} click{} in {} views. What is its UCB score, the observed "
              "rate plus the bonus √(2 · ln(all views) / views of A)?",
              total, good, good == 1 ? "" : "s", shown),
            x, "",
            f("Observed rate: {} / {} = {:.4f}.\nBonus: √(2 · ln {} / {}) = √({:.4f} / {}) = {:.4f}.\nTogether {:.4g}",
              good, shown, a.rate(), total, shown, 2 * std::log(total), shown, x - a.rate(), x)};
}

inline Problem price_of_random_views(Random& rng) {
    const int percent = static_cast<int>(rng.randint(1, 20)), best = static_cast<int>(rng.randint(30, 80)),
              gap = static_cast<int>(rng.randint(2, 25));
    const double x = 10000 * percent / 100.0 / 2 * gap / 100;
    return {f("Two videos: {}% of the viewers finish the first, {}% the second. A rule shows a random video in {}% of "
              "the views and otherwise the better one. How many finished views does it lose per 10,000 views?",
              best, best - gap, percent),
            x, "views",
            f("Random views: {}% of 10,000 = {:,}. Half of them show the worse video: {:g}.\nEach of these loses {:g} "
              "finished views on average: {:g} × {:g} = {:.4g}. The rule never stops paying this.",
              percent, percent * 100, percent * 50.0, gap / 100.0, percent * 50.0, gap / 100.0, x)};
}

inline Problem price_of_a_test(Random& rng) {
    const int views = static_cast<int>(rng.randint(5, 100)) * 200, a = static_cast<int>(rng.randint(20, 90)),
              gap = static_cast<int>(rng.randint(2, 15));
    const double x = views * gap / 1000.0;
    return {f("A test shows two headlines {:,} times each. The true click rates are {:.1f}% and {:.1f}%. How many "
              "clicks does the test cost, compared with showing the better one every time?",
              views, a / 10.0, (a - gap) / 10.0),
            x, "clicks",
            f("Only the {:,} views of the worse headline lose anything.\nThe gap is {:.1f} points, that is {:g} clicks "
              "per view: {:,} × {:g} = {:.4g}",
              views, gap / 10.0, gap / 1000.0, views, gap / 1000.0, x)};
}

// ---------------------------------------------------------------- games and auctions

inline Problem honest_gain(Random& rng) {
    const i64 worth = rng.randint(40, 95);
    const double value = static_cast<double>(worth) / 10;
    std::vector<double> bids;
    while (bids.size() < 3)
        if (const i64 bid = rng.randint(10, 80); bid != worth) bids.push_back(static_cast<double>(bid) / 10);  // no tie
    const double top = *std::max_element(bids.begin(), bids.end()), x = std::max(value - top, 0.0);
    return {f("A second-price auction: the highest bid wins and pays the second-highest one. The thing is worth {:.1f} "
              "dollars to you, and you bid exactly that. The others bid {:.1f}, {:.1f} and {:.1f}. How much do you "
              "gain, in dollars? "
              "(0 if you lose.)",
              value, bids[0], bids[1], bids[2]),
            x, "dollars",
            value > top
                ? f("Only the highest of the other bids matters: {:.1f}. You win and pay it.\n{:.1f} − {:.1f} = "
                    "{:.4g}. A higher bid would not change the price.",
                    top, value, top, x)
                : f("Only the highest of the other bids matters: {:.1f}. It is above your value, so you lose and gain "
                    "0.\nThat is good: a higher bid could win, but you would pay {:.1f} for something worth {:.1f}.",
                    top, top, value)};
}

inline Problem price_per_click(Random& rng) {
    std::vector<Ad> ads;
    for (int i = 0; i < 3; ++i)
        ads.push_back({std::string(1, static_cast<char>('A' + i)), static_cast<double>(rng.randint(5, 50)) / 10,
                       static_cast<double>(rng.randint(5, 60)) / 1000});
    std::string shown;
    for (const Ad& a : ads)
        shown += (shown.empty() ? "" : "; ") +
                 f("{} bids {:.2f} dollars per click and is clicked with {:.1f}%", a.name, a.bid, 100 * a.click);
    std::sort(ads.begin(), ads.end(), [](const Ad& a, const Ad& b) { return a.score() > b.score(); });
    const double x = gsp_prices(ads, 1)[0];
    return {f("One place for an ad. The score is bid × chance of a click, and the best score wins. {}. The winner pays "
              "the smallest bid that still wins. What does it pay per click, in dollars?",
              shown),
            x, "dollars",
            f("Scores: {} {:.4f}, {} {:.4f}, {} {:.4f}. So {} wins and must reach {:.4f}.\n{:.4f} / {:g} = {:.4g} "
              "dollars per click.",
              ads[0].name, ads[0].score(), ads[1].name, ads[1].score(), ads[2].name, ads[2].score(), ads[0].name,
              ads[1].score(), ads[1].score(), ads[0].click, x)};
}

inline Problem bid_below_value(Random& rng) {
    const int rivals = static_cast<int>(rng.randint(1, 7)), value = static_cast<int>(rng.randint(5, 80));
    const double x = static_cast<double>(value) * rivals / (rivals + 1);
    return {f("A first-price auction: the winner pays his own bid. {} compete{} with you. All values are random "
              "numbers between 0 and 100 dollars, and everybody knows only his own. Yours is {}. What do you bid in "
              "the equilibrium, in dollars?",
              rivals == 1 ? "One rival" : f("{} rivals", rivals), rivals == 1 ? "s" : "", value),
            x, "dollars",
            f("With n bidders everybody bids (n − 1) / n of his value. Here n = {}:\n{} / {} × {} = {:.4g} dollars. "
              "With more rivals you must go closer to your value.",
              rivals + 1, rivals, rivals + 1, value, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"decisions#expected-loss", "fraud-threshold", fraud_threshold},
            {"decisions#expected-loss", "cheaper-choice", cheaper_choice},
            {"decisions#expected-loss", "wait-or-move", wait_or_move},
            {"decisions#break-even-points", "contract-hours", contract_hours},
            {"decisions#break-even-points", "own-or-vendor", own_or_vendor},
            {"decisions#break-even-points", "money-that-is-gone", money_that_is_gone},
            {"decisions#break-even-points", "index-or-scan", index_or_scan},
            {"decisions#too-much-or-too-little-the-newsvendor", "which-percentile", which_percentile},
            {"decisions#too-much-or-too-little-the-newsvendor", "ready-machines", ready_machines},
            {"decisions#too-much-or-too-little-the-newsvendor", "bell-curve-fleet", bell_curve_fleet},
            {"decisions#trade-off-curves-and-pareto-choices", "who-stays", who_stays},
            {"decisions#trade-off-curves-and-pareto-choices", "next-step-buys", next_step_buys},
            {"decisions#explore-or-exploit", "upper-end-score", upper_end_score},
            {"decisions#explore-or-exploit", "price-of-random-views", price_of_random_views},
            {"decisions#explore-or-exploit", "price-of-a-test", price_of_a_test},
            {"decisions#games-and-auctions", "honest-gain", honest_gain},
            {"decisions#games-and-auctions", "price-per-click", price_per_click},
            {"decisions#games-and-auctions", "bid-below-value", bid_below_value}};
}

}  // namespace decisions
