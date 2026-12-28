/// Two ways to fool yourself with a score, and what an honest test shows.
///
/// 1. Learning by heart. A model may store d numbers. The more it may store, the better it repeats
///    the data that it has seen, and the worse it does on new data.
/// 2. The lucky winner. Many models are tried on the same questions and the best one is chosen. Its
///    score on these questions is too good, even if all models are equally bad.
///
///     ./run metrics/honest_test
///     ./run metrics/honest_test --points 512                 more data: the gap closes
///     ./run metrics/honest_test --models 100 --questions 30  many tries, few questions
#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "metrics/scores.hpp"

using namespace lab;
using namespace metrics;

namespace {

/// Small requests take 10 ms, large ones 20 ms. Every measurement is off by some noise.
Values measure(Generator& rng, std::size_t n, double noise) {
    Values y(n);
    for (std::size_t i = 0; i < n; ++i) y[i] = (i < n / 2 ? 10 : 20) + noise * rng.standard_normal();
    return y;
}

void by_heart(Generator& rng, std::size_t n, double noise, int repeats) {
    print("1. {} measurements, small requests take 10 ms and large ones 20 ms, with a noise of ±{:g} ms.", n, noise);
    print("   The model may store d averages. Mean squared error over {:,} repetitions:\n", repeats);
    print("  {:>5s} | {:>12s} {:>14s} | {:>10s} {:>14s} |", "d", "data it saw", "σ²(1 − d/n)", "new data",
          "σ²(1 + d/n)");
    const double variance = noise * noise, points = static_cast<double>(n);
    double best = 1e300;
    std::vector<std::pair<std::string, double>> rows;
    for (std::size_t d = 1; d <= n; d *= 2) {
        double seen = 0, fresh = 0;
        for (int r = 0; r < repeats; ++r) {
            const Values train = measure(rng, n, noise), test = measure(rng, n, noise),
                         model = group_averages(train, d);
            seen += squared_error(model, train) / repeats;
            fresh += squared_error(model, test) / repeats;
        }
        const double share = static_cast<double>(d) / points,
                     too_simple = d == 1 ? 25 : 0;  // one number can't follow the step from 10 to 20
        best = std::min(best, fresh);
        rows.push_back({f("  {:>5d} | {:>12.2f} {:>14.2f} | {:>10.2f} {:>14.2f} |", d, seen,
                          too_simple + variance * (1 - share), fresh, too_simple + variance * (1 + share)),
                        fresh});
    }
    for (const auto& [text, fresh] : rows) print("{} {}", text, fresh == best ? green("best on new data") : "");
    print("\n   On the data it saw the error falls to 0: with d = {} the model repeats every measurement by heart.", n);
    print("   On new data the same model is the worst of all that know the step. (d = 1 is too simple: it");
    print("   predicts about 15 ms for everything and is wrong by 5 ms, so 25 is added in its formulas.)\n");
}

void lucky_winner(Generator& rng, int models, int questions, double skill, int repeats) {
    print("2. Every model answers {:.0f}% of all questions right. Choose the best one by its score on {}", 100 * skill,
          questions);
    print("   validation questions, then ask it {} new ones ({:,} repetitions).\n", questions, repeats);
    print("  {:>13s} | {:>24s} {:>10s} | {:>12s}", "models tried", "score that wins, average", "formula",
          "new questions");
    std::vector<int> tried = {1, 2, 5, 20, 100, 1000};
    if (std::find(tried.begin(), tried.end(), models) == tried.end()) {
        tried.push_back(models);
        std::sort(tried.begin(), tried.end());
    }
    for (const int m : tried) {
        double winner = 0, again = 0;
        for (int r = 0; r < repeats; ++r) {
            i64 best = 0;
            for (int i = 0; i < m; ++i) best = std::max(best, rng.binomial(questions, skill));
            winner += static_cast<double>(best) / questions / repeats;
            again += static_cast<double>(rng.binomial(questions, skill)) / questions /
                     repeats;  // the winner is no better than the others
        }
        const std::string line = f("  {:>13,d} | {:>24.1%} {:>10.1%} | {:>12.1%}  {}", m, winner,
                                   score_of_the_best(m, questions, skill), again, bar(winner - again, 0.5, 40));
        print("{}", m == models ? bold(line) : line);
    }
    print("\n   The bar is the difference: pure luck. It grows with the number of models that you try and");
    print("   shrinks with the number of questions. So choose with one set and report with another.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Learning by heart and lucky winners: why a model is tested on data that it never saw.");
    const i64 points = args.integer("--points", 64, "how many measurements the model learns from (a power of 2)");
    const double noise = args.real("--noise", 2, "typical size of the noise in one measurement (ms)");
    const i64 models = args.integer("--models", 20, "how many models are tried");
    const i64 questions = args.integer("--questions", 100, "size of the validation set");
    const double skill = args.real("--skill", 50, "true percentage of right answers of every model") / 100;
    const i64 seed = args.integer("--seed", 0, "another seed gives other noise");
    args.done();
    const auto n = static_cast<std::size_t>(points);
    if (points < 2 || points > 4096 || (n & (n - 1)) != 0 || !(noise > 0)) {
        eprint("--points must be a power of 2 from 2 to 4096, and --noise more than 0.");
        return 2;
    }
    if (models < 1 || models > 10000 || questions < 1 || questions > 10000 || models * questions > 10'000'000 ||
        !(skill > 0 && skill < 1)) {
        eprint(
            "--models and --questions 1 to 10000 (multiplied at most 10 million, or it takes minutes), --skill between "
            "0 and 100.");
        return 2;
    }
    Generator rng(static_cast<u64>(seed));
    by_heart(rng, n, noise, 2000);
    lucky_winner(rng, static_cast<int>(models), static_cast<int>(questions), skill, 400);
}
