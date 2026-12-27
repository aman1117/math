/// Two small experiments with the optimizers of the ml repository.
///
/// 1. A race down a narrow valley. Every optimizer gets the learning rate that suits it best (found by
///    trying 51 of them), so the race is fair.
/// 2. Noisy gradients: a constant learning rate keeps jumping around the best point, a falling one settles.
///
///     ./run optimization/optimizers
///     ./run optimization/optimizers --ratio 1000       a much narrower valley
///     ./run optimization/optimizers --angle 0          the valley runs along one weight: who gains?
///     ./run optimization/optimizers --momentum 0.98
#include "optimization/optimizers.hpp"

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;
using namespace optimization;

namespace {

void race(const Valley& valley, double mu) {
    const int limit = 5000;
    const Numbers start = valley.point(-10, 1);
    print("1. A valley that is {:g} times steeper across than along, turned by {:g} degrees.", valley.ratio, valley.angle);
    print("   How many steps until the loss stays below a thousandth of its first value?\n");
    print("   {:<16s} {:>20s} {:>8s}", "optimizer", "best learning rate", "steps");
    int most = 1;
    std::vector<std::pair<std::string, Best>> table;
    for (const Optimizer& o : optimizers(mu)) {
        const Best b = best_rate(o, valley, start, 1e-3, limit);
        table.push_back({o.name, b});
        if (b.steps <= limit) most = std::max(most, b.steps);
    }
    for (const auto& [name, b] : table)
        print("   {:<16s} {:>20.3g} {:>8s}  {}", name, b.lr, b.steps > limit ? f("> {:,}", limit) : f("{:,}", b.steps), blue(bar(std::min(b.steps, most), most, 40)));
    print("\n   Plain SGD must keep its steps small because of the steep side, so it creeps along the flat floor.");
    print("   Momentum builds up speed on the floor, while the zig-zags across cancel.");
    print("   Adam and AdaGrad choose a step for each WEIGHT. That is perfect if the valley runs along one weight");
    print("   (--angle 0), and helps less if both weights share the steep direction.\n");
}

void noise(int runs) {
    const int steps = 200;
    const double start = 20;
    const std::vector<std::pair<std::string, std::function<double(int)>>> schedules = {
        {"constant 0.1", [](int) { return 0.1; }},
        {"constant 0.02", [](int) { return 0.02; }},
        {"warmup, then cosine from 0.1 to 0.01", [](int t) { return lr_at(t, 0.1, 10, steps); }},
        {"1/t: the running average of the data", [](int t) { return 1.0 / (t + 1); }}};
    print("2. Fit one number w to the data 1, 3, 5, 7 with one random example per step. The best w is 4.");
    print("   Typical distance from 4 over {:,} runs that start at {:g}:\n", runs, start);
    out("   {:<38s}", "learning rate");
    const std::vector<int> shown = {0, 10, 25, 50, 100, 150, 200};
    for (const int t : shown) out("{:>9s}", f("step {}", t));
    print();
    for (const auto& [name, lr] : schedules) {
        const Numbers d = typical_distance(lr, start, steps, runs, 0);
        out("   {:<38s}", name);
        for (const int t : shown) out("{:>9.2f}", d[static_cast<std::size_t>(t)]);
        print();
    }
    print("\n   The large constant rate arrives early and then keeps jumping around. The small one is quiet but slow.");
    print("   The cosine is fast first and quiet later, so it wins against both. For this simple loss 1/t is even");
    print("   better: it is exactly the average of all examples so far. For a network nobody knows the best curve.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Race the optimizers of the ml repository down a narrow valley, then add noise.");
    Valley valley;
    valley.ratio = args.real("--ratio", 100, "how many times steeper the valley is across than along");
    valley.angle = args.real("--angle", 30, "how far the valley is turned against the axes, in degrees");
    const double mu = args.real("--momentum", 0.9, "the momentum μ, from 0 to just below 1");
    const int runs = static_cast<int>(args.integer("--runs", 5000, "part 2: over how many runs the distance is averaged"));
    args.done();
    if (valley.ratio < 1 || mu < 0 || mu >= 1 || runs < 1) {
        eprint("the ratio must be at least 1, the momentum from 0 to just below 1, and runs at least 1");
        return 2;
    }
    race(valley, mu);
    noise(runs);
}
