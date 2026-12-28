/// Two models answer the same questions. You can compare their two scores as if they came from two
/// different sets of questions, or you can compare question by question. The data are the same. How often
/// does each way notice that model B is better?
///
///     ./run inference/same_questions                                  B is 5 points better, they disagree on 15%
///     ./run inference/same_questions --disagree 30                    two very different models
///     ./run inference/same_questions --gain 2 --disagree 6 --questions 1000
#include "common/args.hpp"
#include "inference/worlds.hpp"

using namespace lab;
using namespace inference;

int main(int argc, char** argv) {
    Args args(argc, argv, "The same questions for two models: compare the scores, or compare pair by pair?");
    const double right = args.real("--right", 70, "how many percent model A gets right") / 100;
    const double gain = args.real("--gain", 5, "how many points B is better") / 100;
    const double disagree =
        args.real("--disagree", 15, "percent of the questions on which only one of them is right") / 100;
    const i64 asked = args.integer("--questions", 300, "questions in the example");
    const i64 repeats = args.integer("--tests", 3000, "simulated tests per row");
    const i64 seed = args.integer("--seed", 57, "another seed gives another example");
    args.done();
    const Pair truth{right - (disagree - gain) / 2, (disagree - gain) / 2, (disagree + gain) / 2};
    if (!(gain > 0 && gain < 1 && gain <= disagree && disagree <= 1)) {  // also true for nan
        eprint("--gain must be above 0 and below 100, and --disagree must lie between --gain and 100");
        return 2;
    }
    const double least = 100 * truth.only_a, most = 100 * (1 - truth.only_b);  // both right and both wrong need room
    if (!(100 * right > least - 1e-9 && 100 * right < most + 1e-9)) {
        eprint("with --gain {:g} and --disagree {:g}, --right must lie between {:g} and {:g}", 100 * gain,
               100 * disagree, least, most);
        return 2;
    }
    if (asked < 1 || asked > 1'000'000 || repeats < 1) {
        eprint("--questions must lie between 1 and 1,000,000, and --tests must be above 0");
        return 2;
    }
    const double groups = truth.right_a() * (1 - truth.right_a()) + truth.right_b() * (1 - truth.right_b());
    const double pairs = truth.disagree() - truth.gain() * truth.gain();
    const double needed = needed_values(std::sqrt(pairs), gain),
                 answers = 7.75 * needed * static_cast<double>(repeats);  // 0.25 + 0.5 + 1 + 2 + 4 = 7.75
    if (answers > 3e9) {
        eprint("a gain of {:g} points needs {:,.0f} questions per test. Try a larger --gain or fewer --tests.",
               100 * gain, std::ceil(needed));
        return 2;
    }
    const int questions = static_cast<int>(asked), tests = static_cast<int>(repeats);
    Generator rng(static_cast<u64>(seed));

    print(
        "The truth: A gets {:.4g}% right, B {:.4g}%. Only A is right on {:.4g}% of the questions, only B on {:.4g}%.\n",
        100 * truth.right_a(), 100 * truth.right_b(), 100 * truth.only_a, 100 * truth.only_b);
    const PairCounts c = ask(truth, questions, rng);
    print("1. One test with {} questions.\n", questions);
    print("   both right {}, only A right {}, only B right {}, both wrong {}", c.both, c.only_a, c.only_b, c.neither);
    print("   two scores, {:.1f}% against {:.1f}%:                 p = {:.3f}", 100.0 * (c.both + c.only_a) / questions,
          100.0 * (c.both + c.only_b) / questions, c.p_as_groups());
    print("   question by question, {} against {} coin tosses:   p = {:.3f}\n", c.only_a, c.only_b, c.p_as_pairs());

    print("2. How often is p below 5%? ({:,} simulated tests per row)\n", tests);
    print("   {:>10s} {:>14s} {:>24s}", "questions", "two scores", "question by question");
    for (const double share : {0.25, 0.5, 1.0, 2.0, 4.0}) {
        const int n = static_cast<int>(std::ceil(needed * share));
        const Found found = how_often_found(truth, n, tests, rng);
        print("   {:>10,} {:>14.0%} {:>24.0%}{}", n, found.as_groups, found.as_pairs,
              share == 1 ? "    <- 80% by the formula" : "");
    }

    print("\n   (The coin test finds a little less than the formula says: tosses are whole numbers, so its limit of");
    print("   5% is really a bit lower.)\n");
    print("3. Why: how much does the answer to ONE question scatter?\n");
    print("   two scores            {:.4g}·{:.4g} + {:.4g}·{:.4g} = {:.3f}", truth.right_a(), 1 - truth.right_a(),
          truth.right_b(), 1 - truth.right_b(), groups);
    print("   question by question  {:.4g} - {:.4g}² = {:.3f}, {}\n", truth.disagree(), truth.gain(), pairs,
          groups > pairs ? f("{:.1f} times less", groups / pairs)
                         : f("{:.1f} times as much: these two models are good at opposite questions", pairs / groups));
    print("   Two different sets of questions would need {:,.0f} questions for each model.",
          std::ceil(needed_values(std::sqrt(groups), gain)));
}
