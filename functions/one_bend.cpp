/// What does the strange step between two layers of a neural network add? Four small experiments.
///
///   1. many straight layers are worth one straight layer
///   2. an alarm that no straight network can learn: count how many random networks get it right
///   3. a number that goes round in a loop, with and without tanh
///   4. copying a wave with n corners, one ReLU per corner
///
///     ./run functions/one_bend
///     ./run functions/one_bend --bend tanh --layers 1000 --gain 0.9
///     ./run functions/one_bend --bend square          (another curve: is every bend good enough?)
#include <array>
#include <cmath>
#include <numbers>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "common/worse.hpp"
#include "functions/shapes.hpp"

using namespace lab;
using namespace functions;

namespace {

using Bend = double (*)(double);

/// Two inputs, two hidden neurons, one output: nine numbers.
struct Net {
    std::array<double, 9> w{};
    double operator()(Bend bend, double x1, double x2) const {
        const double h1 = bend(w[0] * x1 + w[1] * x2 + w[2]), h2 = bend(w[3] * x1 + w[4] * x2 + w[5]);
        return w[6] * h1 + w[7] * h2 + w[8];
    }
};

void collapse(int layers, Random& rng) {
    print("1. {} straight layers against one\n", layers);
    std::vector<std::pair<double, double>> net;  // each layer: x becomes a·x + b
    double a = 1, b = 0;                         // the single layer that does the same
    for (int i = 0; i < layers; ++i) {
        net.push_back({rng.uniform(0.7, 1.3) * (rng.random() < 0.5 ? -1 : 1), rng.uniform(-1, 1)});
        a = net.back().first * a;
        b = net.back().first * b + net.back().second;
    }
    print("   {:>6s} {:>22s} {:>22s}", "x", "through all layers", "one layer a·x + b");
    for (const double x : {0, 1, 2, 3}) {
        double y = x;
        for (const auto& [slope, start] : net) y = slope * y + start;
        print("   {:>6g} {:>22.10g} {:>22.10g}", x, y, a * x + b);
    }
    print("   The single layer has a = {:.6g} and b = {:.6g}. The other {} layers added nothing.\n", a, b, layers - 1);
}

/// How many of the four votes does the network answer correctly? Output above 0 means alarm.
int right_answers(const Net& net, Bend bend) {
    int right = 0;
    for (const int v : {0, 1, 2, 3}) right += (net(bend, v & 1, v >> 1) > 0) == ((v & 1) != (v >> 1));
    return right;
}

void alarm(const std::string& name, Bend bend, int tries, Random& rng) {
    print("2. Raise an alarm when exactly one of two replicas says yes. {} random networks of each kind:\n",
          f("{:,}", tries));
    print("   {:28s} {:>9s} {:>9s} {:>9s} {:>9s} {:>9s}", "right answers", "0 of 4", "1 of 4", "2 of 4", "3 of 4",
          "4 of 4");
    Net found;
    bool solved = false;
    for (const auto& [label, fn] : {std::pair<std::string, Bend>{"straight, no bend", [](double x) { return x; }},
                                    {"with " + name + " in between", bend}}) {
        std::array<int, 5> count{};
        for (int i = 0; i < tries; ++i) {
            Net net;
            for (double& w : net.w) w = rng.gauss(0, 2);
            const int right = right_answers(net, fn);
            ++count[static_cast<std::size_t>(right)];
            if (right == 4 && fn == bend && !solved) {
                found = net;
                solved = true;
            }
        }
        print("   {:28s} {:>9,} {:>9,} {:>9,} {:>9,} {:>9s}", label, count[0], count[1], count[2], count[3],
              count[4] ? green(f("{:>9,}", count[4])) : red(f("{:>9d}", 0)));
    }
    print("   No straight network ever gets all four: that is proved in the README, not bad luck.");
    if (solved) {
        print("\n   The plane as one of the good networks sees it (# = alarm; votes 0 and 1 on both axes):\n");
        for (int row = 8; row >= -4; --row) {  // from vote 2 at the top to vote -1
            std::string text;
            for (int col = -8; col <= 16; ++col) {
                const double x1 = col / 8.0, x2 = row / 4.0;
                const bool vote = (col == 0 || col == 8) && (row == 0 || row == 4), on = found(bend, x1, x2) > 0;
                text += vote ? bold(on ? "A" : "o") : on ? yellow("#") : dim("·");
            }
            print("      {:>4s} {}", row == 0 ? "0" : row == 4 ? "1" : "", text);
        }
        print("           {}0{}1        (A: a vote that must raise the alarm, o: a vote that must not)", repeat(" ", 8),
              repeat(" ", 7));
    }
    print();
}

void loop(double gain) {
    print("3. The same step again and again, starting with 0.1\n");
    print("   {:>6s} {:>18s} {:>20s}", "step", f("h = {:g}·h", gain), f("h = tanh({:g}·h)", gain));
    double free = 0.1, squashed = 0.1;
    for (int i = 1; i <= 100; ++i) {
        free *= gain;
        squashed = std::tanh(gain * squashed);
        if (i == 1 || i == 5 || i == 10 || i == 20 || i == 50 || i == 100)
            print("   {:>6d} {:>18s} {:>20.6f}", i, f("{:,.4g}", free), squashed);
    }
    const double size = std::abs(gain);  // a negative gain only makes the sign jump
    print("   {}\n",
          size > 1 ? "Without tanh it explodes. With tanh its size can't get past 1."
          : size == 1
              ? "Exactly 1 is the border: without tanh the size stays the same, with tanh it shrinks very slowly."
              : "Below 1 each step takes away a part of what is left: both numbers die out.");
}

void copy_a_wave(int most) {
    print("4. Copy one wave of a sine with straight pieces: one ReLU per piece\n");
    print("   {:>8s} {:>16s} {:>10s}", "ReLUs", "largest error", "× before");
    const auto wave = [](double x) { return std::sin(2 * std::numbers::pi * x); };
    double before = 0;
    for (int n = 2; n <= most; n *= 2) {
        std::vector<double> weight;  // the weight of a neuron is the change of the slope at its corner
        double slope = 0;
        for (int i = 0; i < n; ++i) {
            const double next = (wave((i + 1.0) / n) - wave(static_cast<double>(i) / n)) * n;
            weight.push_back(next - slope);
            slope = next;
        }
        double worst = 0;
        for (int k = 0; k <= 4000; ++k) {
            const double x = k / 4000.0;
            double y = 0;
            for (int i = 0; i < n; ++i) y += weight[static_cast<std::size_t>(i)] * relu(x - static_cast<double>(i) / n);
            worst = worse(worst, std::abs(y - wave(x)));
        }
        print("   {:>8d} {:>16.6f} {:>10s}", n, worst, before > 0 ? f("{:.2f}", worst / before) : "");
        before = worst;
    }
    print(
        "   Twice as many corners, about a quarter of the error: as close as you like, if you can afford the neurons.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "What one bend between two layers adds.");
    const i64 layers = args.integer("--layers", 100, "straight layers in experiment 1");
    const std::string name = args.choice("--bend", "relu", {"relu", "tanh", "sigmoid", "gelu", "silu", "square"},
                                         "the curve between the layers in experiment 2");
    const i64 tries = args.integer("--tries", 200000, "random networks in experiment 2");
    const double gain = args.real("--gain", 1.5, "the factor of each step in experiment 3");
    const i64 pieces = args.integer("--pieces", 64, "most ReLUs in experiment 4");
    const i64 seed = args.integer("--seed", 1, "another seed gives other random networks");
    args.done();
    if (layers < 2 || layers > 1000000 || tries < 1 || tries > 100000000 || !std::isfinite(gain) || pieces < 4 ||
        pieces > 4096) {
        eprint(
            "allowed: --layers 2 to 1,000,000, --tries 1 to 100,000,000, --pieces 4 to 4,096, --gain any finite "
            "number");
        return 2;
    }
    Random rng(seed);
    const Bend bend = name == "relu"      ? relu
                      : name == "tanh"    ? Bend([](double x) { return std::tanh(x); })
                      : name == "sigmoid" ? sigmoid
                      : name == "gelu"    ? gelu
                      : name == "silu"    ? silu
                                          : Bend([](double x) { return x * x; });
    collapse(static_cast<int>(layers), rng);
    alarm(name, bend, static_cast<int>(tries), rng);
    loop(gain);
    copy_a_wave(static_cast<int>(pieces));
}
