/// Which video does the next person get? Five rules play the same game: nobody knows how good the
/// videos are, and every view that goes to the worse one is lost.
///
/// 1. One run in slow motion: the first views of the UCB rule, with the numbers it looks at.
/// 2. Many runs: how many finished views does each rule lose, compared with somebody who knew the
///    best video from the start? How often does a rule stay with the wrong one?
///
///     ./run decisions/bandit
///     ./run decisions/bandit --rates 0.05 0.04               click rates of two headlines
///     ./run decisions/bandit --rates 0.6 0.5 0.4 0.3         four videos
///     ./run decisions/bandit --epsilon 0.02 --views 100000 --runs 50
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "decisions/rules.hpp"

using namespace lab;
using decisions::Rule;

int main(int argc, char** argv) {
    Args args(argc, argv, "Explore or exploit: what five rules lose while they learn which option is best.");
    const std::vector<double> rates =
        args.reals("--rates", {0.6, 0.4}, "the true success rate of each option (the rules don't know them)");
    const int views = static_cast<int>(args.integer("--views", 10000, "how many people get one option each"));
    const int runs = static_cast<int>(args.integer("--runs", 300, "how often the whole game is repeated"));
    const double epsilon = args.real("--epsilon", 0.1, "share of random views of the epsilon rule");
    const i64 seed = args.integer("--seed", 1, "another seed gives other viewers");
    args.done();
    if (rates.size() < 2 || rates.size() > 26 || views < 100 || views > 10'000'000 || runs < 1 || epsilon < 0 ||
        epsilon > 1 || *std::min_element(rates.begin(), rates.end()) < 0 ||
        *std::max_element(rates.begin(), rates.end()) > 1) {
        eprint(
            "need 2 to 26 rates between 0 and 1, --views from 100 to 10,000,000, --runs >= 1, and --epsilon between 0 "
            "and 1");
        return 2;
    }
    const auto name = [](std::size_t k) { return std::string(1, static_cast<char>('A' + static_cast<int>(k))); };
    const double best = *std::max_element(rates.begin(), rates.end());

    print("1. The first 12 views of the rule \"highest upper end\" (UCB). It shows the option with the");
    print("   largest sum: observed rate + bonus √(2 · ln(views so far) / views of this option).{}\n",
          rates.size() > 4 ? "\n   (There is room for the first four options only.)" : "");
    Random rng(seed);
    std::vector<decisions::Arm> arms(rates.size());
    for (int t = 0; t < 12; ++t) {
        std::string seen;
        for (std::size_t k = 0; k < std::min<std::size_t>(arms.size(), 4); ++k)
            seen += arms[k].shown == 0
                        ? f("   {}: {:<18s}", name(k), "never shown")
                        : f("   {}: {:.2f} + {:.2f} = {:.2f}", name(k), arms[k].rate(),
                            decisions::upper_end(arms[k], t) - arms[k].rate(), decisions::upper_end(arms[k], t));
        const std::size_t k = decisions::next_option(Rule::Ucb, arms, 0, rng);
        const bool good = rng.random() < rates[k];
        print("   view {:>2d} {}  → {} {}", t + 1, seen, bold(name(k)), good ? green("finished") : red("not finished"));
        ++arms[k].shown;
        arms[k].good += good;
    }

    std::vector<int> at;
    for (int n = 100; n < views; n *= 10) at.push_back(n);
    at.push_back(views);
    std::string truth;
    for (std::size_t k = 0; k < rates.size(); ++k) truth += (k ? ", " : "") + f("{} {:g}", name(k), rates[k]);
    print("\n2. The truth: {}. Views lost by each rule after ..., averaged over {:,} run{}:\n", truth, runs,
          runs == 1 ? "" : "s");
    std::string head = f("   {:<26s}", "rule");
    for (const int n : at) head += f(" {:>9,}", n);
    print("{} {:>24s}", head, "best one shown less");
    print("   {:<26s}{} {:>24s}", "", repeat(" ", static_cast<long long>(10 * at.size())), "than half of the time");
    const std::vector<std::pair<Rule, std::string>> rules = {
        {Rule::Halves, "all options equally often"},
        {Rule::Greedy, "always the best so far"},
        {Rule::Epsilon, f("random in {:g}% of views", 100 * epsilon)},
        {Rule::Ucb, "highest upper end (UCB)"},
        {Rule::Thompson, "Thompson sampling"}};
    double most = 0;
    std::vector<double> final_loss;
    for (const auto& [rule, text] : rules) {
        std::vector<double> lost(at.size(), 0.0);
        int wrong = 0;
        for (int r = 0; r < runs; ++r) {
            const decisions::Run run = decisions::show_and_learn(rule, rates, at, epsilon, rng);
            for (std::size_t i = 0; i < at.size(); ++i) lost[i] += run.lost[i] / runs;
            double on_best = 0;
            for (std::size_t k = 0; k < rates.size(); ++k) on_best += rates[k] == best ? run.arms[k].shown : 0;
            wrong += on_best < views / 2.0;
        }
        std::string line = f("   {:<26s}", text);
        for (const double x : lost) line += f(" {:>9,.1f}", x);
        print("{} {:>18.0f}% of runs", line, 100.0 * wrong / runs);
        final_loss.push_back(lost.back());
        most = std::max(most, lost.back());
    }
    print("\n   Lost after {:,} views:", views);
    for (std::size_t i = 0; i < rules.size(); ++i)
        print("   {:<26s} {} {:.0f}", rules[i].second, bar(final_loss[i], most, 40), final_loss[i]);
    if (most == 0) {
        print("\nAll options are equally good here, so no rule can lose anything. Try --rates 0.6 0.4.");
        return 0;
    }
    print("\nThe first three don't get better with time: in the long run every further 1,000 views cost the same.");
    print("UCB and Thompson sampling learn. The longer they run, the more rarely they show an option that");
    print("is clearly worse, so further views cost less and less.");
}
