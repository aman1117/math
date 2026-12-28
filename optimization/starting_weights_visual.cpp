/// Why are the first weights of a network described by a standard deviation? Built up one step at a time.
///
///   step 1  equal first weights: the neurons stay twins for ever, so the weights must be random
///   step 2  one neuron with 4 inputs: all 16 ways to toss its weights, and how large the sum is
///   step 3  more inputs: the sum grows with √n, so the weights must shrink with √n
///   step 4  only the standard deviation counts, not the largest value and not the shape
///   step 5  many layers: a small mistake is multiplied again and again
///   step 6  ReLU throws half of the squares away, so it needs twice the variance
///
///     ./run optimization/starting_weights_visual           (press Enter to go to the next step)
///     ./run optimization/starting_weights_visual --width 400 --layers 50 --seed 3
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "optimization/nets.hpp"

using namespace lab;
using namespace optimization;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

void show_training(const std::string& title, TinyNet net) {
    print("  {}", bold(title));
    print("  {:>12s}   {:>16s}   {:>16s}   {:>7s}", "", "neuron 1", "neuron 2", "loss");
    int done = 0;
    for (const int t : {0, 1, 100, 3000}) {
        net.train(t - done);
        done = t;
        print("  {:>12s}   {:>7.3f} {:>8.3f}   {:>7.3f} {:>8.3f}   {:>7.3f}   {}", t == 0 ? "start" : f("step {:,}", t),
              net.w[0][0], net.w[0][1], net.w[1][0], net.w[1][1], net.loss(),
              net.twins() ? red("twins") : green("two different neurons"));
    }
    print();
}

void step_1_why_random() {
    print("STEP 1: why random numbers? Let us try without.\n");
    print("  A tiny network with 2 inputs, 2 hidden neurons and 1 output learns XOR. It needs two");
    print("  different hidden neurons for that. Give all weights the same first value, 0.5, and train.");
    pause("\n  Guess: what happens to the two neurons?  [Enter] ");
    print();
    show_training("All weights start at 0.5", TinyNet::all_equal(0.5));
    print("  Equal weights give equal outputs. Equal outputs get equal gradients. So every step changes both");
    print("  neurons in the same way, and they stay twins for ever: two neurons do the work of one.\n");
    show_training("All weights start at 0", TinyNet::all_equal(0));
    print("  With zeros no weight moves at all: every gradient has a factor 0 in it (a saddle point).\n");
    show_training("Random first weights", TinyNet::random(0));
    print("  Random numbers make the neurons different from the first step on. Now the network can learn.");
    print("  So the first weights are random. The next question is: {}", bold("how large?"));
}

void step_2_one_neuron() {
    print("STEP 2: one neuron with 4 inputs. Each input is −1 or 1. Each weight is −1 or 1, by a coin.\n");
    print("  z = w1·x1 + w2·x2 + w3·x3 + w4·x4        every term is −1 or 1");
    pause("\n  Guess: how large is z, usually: about 1, about 2 or about 4?  [Enter] ");
    int ways[5] = {}, squares = 0;
    for (int coins = 0; coins < 16; ++coins) {
        const int x[4] = {1, -1, 1, 1};
        int z = 0, plus = 0;
        for (int i = 0; i < 4; ++i) z += (coins >> i & 1 ? 1 : -1) * x[i];
        plus = (z + 4) / 2;
        ++ways[plus];
        squares += z * z;
    }
    print("\n  There are 2·2·2·2 = 16 ways to toss the four weights. Here are all of them:\n");
    for (int k = 0; k <= 4; ++k)
        print("    z = {:>2d}   {:>2d} of 16  {:<24s} squares together: {:>2d}", 2 * k - 4, ways[k],
              blue(bar(ways[k], 6, 24)) + repeat(" ", 24 - 4 * ways[k]), ways[k] * (2 * k - 4) * (2 * k - 4));
    print("\n  The average of z is 0, because plus and minus are equally likely. That tells us nothing about");
    print("  its size. So average the SQUARES: {} / 16 = {}. That is the variance of z.", squares, squares / 16);
    print("  Its root is the standard deviation: √{} = {}. A typical z has the size 2.", squares / 16,
          green(f("{:g}", std::sqrt(squares / 16))));
    print("\n  Each of the 4 terms has the mean square 1, and 1 + 1 + 1 + 1 = 4: {}. The plus and",
          bold("variances add up"));
    print("  minus signs partly cancel, so the size is √4 = 2 and not 4.");
}

void step_3_more_inputs(Generator& rng) {
    print("STEP 3: the same with more inputs. Weights and inputs are still −1 or 1.\n");
    print("  {:>8s} {:>18s} {:>8s} {:>26s}", "inputs n", "typical size of z", "√n", "with weights of size 1/√n");
    for (const int n : {4, 16, 64, 256, 1024}) {
        const int runs = 4000;
        double squares = 0;
        for (int r = 0; r < runs; ++r) {
            double z = 0;
            for (int i = 0; i < n; ++i) z += draw(rng, "coin");
            squares += z * z / runs;
        }
        const double size = std::sqrt(squares);
        print("  {:>8d} {:>18.1f} {:>8.0f} {:>26.2f}", n, size, std::sqrt(n), size / std::sqrt(n));
    }
    print("\n  A neuron makes its input √n times larger. To undo that, make every weight √n times smaller:");
    print("  give the weights the standard deviation {}. Then z is as large as the inputs, for every n.",
          green("1/√n"));
}

void step_4_only_the_spread() {
    print("STEP 4: does the shape of the random numbers matter? Four ways to draw 100 weights.\n");
    print("  Two of them are \"random numbers between −1 and 1\". Do you expect the same z?");
    pause("  [Enter] ");
    struct Way {
        std::string text, shape;
        double scale;
    };
    const std::vector<Way> ways = {{"coin: −1 or 1", "coin", 1},
                                   {"evenly between −1 and 1", "flat", 1 / std::sqrt(3.0)},
                                   {"evenly between −1.73 and 1.73", "flat", 1},
                                   {"bell curve", "bell", 1}};
    print("\n  {:<31s} {:>8s} {:>12s} {} {:>18s}", "weights", "largest", "average |w|", bold(f("{:>8s}", "std")),
          "typical size of z");
    for (const Way& way : ways) {
        Generator rng(11);
        const int n = 100, runs = 20000;
        double largest = 0, distance = 0, squares = 0, z_squares = 0;
        for (int r = 0; r < runs; ++r) {
            double z = 0;
            for (int i = 0; i < n; ++i) {
                const double w = way.scale * draw(rng, way.shape);
                largest = std::max(largest, std::abs(w));
                distance += std::abs(w) / n / runs;
                squares += w * w / n / runs;
                z += i % 2 ? w : -w;  // the inputs are −1 and 1
            }
            z_squares += z * z / runs;
        }
        print("  {:<31s} {:>8.2f} {:>12.2f} {} {:>18.1f}", way.text, largest, distance,
              bold(f("{:>8.2f}", std::sqrt(squares))), std::sqrt(z_squares));
    }
    print("\n  Look at the first two rows: both reach up to 1, but one z is almost twice as large as the other.");
    print("  Look at the rows with std 1: three different shapes, the same z.");
    print("  The size of a sum depends on ONE number of the weights, their standard deviation. {}",
          bold("That is why"));
    print("  {}", bold("initial weights are described by a standard deviation and not by \"between … and …\"."));
}

/// A mark on a line from 10⁻⁶ to 10⁶, two characters for each factor of 10.
std::string on_a_log_line(double size) {
    const int half = 12, at = static_cast<int>(std::lround(2 * std::clamp(std::log10(size), -6.0, 6.0))) + half;
    std::string line;
    for (int c = 0; c <= 2 * half; ++c)
        line += c == at ? (std::abs(at - half) <= 1 ? green("●") : red("●")) : c == half ? "|" : "·";
    return line;
}

void show_depth(const std::vector<std::pair<std::string, double>>& choices, int layers, i64 width,
                const std::string& act, i64 seed) {
    print("  {:<22s} {:>8s}   {:>10s} {:>10s} {:>10s}   size after the last layer", "std of the weights", "", "layer 1",
          f("layer {}", layers / 2), f("layer {}", layers));
    for (const auto& [name, sd] : choices) {
        const Signal s = pass(layers, width, fixed(sd), activation(act), static_cast<u64>(seed));
        print("  {:<22s} {:>8.4f}   {:>10.3g} {:>10.3g} {:>10.3g}   {}", name, sd, s.forward[1],
              s.forward[static_cast<std::size_t>(layers / 2)], s.forward.back(), on_a_log_line(s.forward.back()));
    }
}

void step_5_many_layers(int layers, i64 width, i64 seed) {
    const double right = 1 / std::sqrt(static_cast<double>(width));
    print("STEP 5: a deep network. The output of one layer is the input of the next.\n");
    print("  {} layers with {} neurons each, no activation yet. The input has the size 1.", layers, width);
    print("  What happens if the weights are only twice too large, or twice too small?");
    pause("  [Enter] ");
    print();
    show_depth({{"half of 1/√n", right / 2}, {"1/√n", right}, {"twice 1/√n", 2 * right}}, layers, width, "linear",
               seed);
    print("\n  Twice too large means: twice as large after 1 layer, 4 times after 2, 2^{} = {:.3g} times after {}.",
          layers, std::pow(2.0, layers), layers);
    print("  A gradient of that size makes the first step explode. A signal that fades to 0 carries nothing,");
    print("  and its gradient fades as well: such a network does not learn. Only std·√n = 1 stays steady.");
}

void step_6_relu(int layers, i64 width, i64 seed) {
    const double n = static_cast<double>(width);
    print("STEP 6: now with ReLU after each layer. ReLU replaces every negative z by 0.\n");
    print("  Go back to the 16 cases of step 2. Their squares were 16 + 16 + 0 + 16 + 16 = 64.");
    print("  z = −4 and z = −2 become 0, so 32 are left: exactly {}. That is no accident: turn all the", bold("half"));
    print("  signs of the weights around and z becomes −z, so both sides are equally heavy.");
    pause("\n  Guess: what does the rule 1/√n do now?  [Enter] ");
    print();
    show_depth({{"1/√n  (Xavier)", std::sqrt(1 / n)}, {"√(2/n)  (He)", std::sqrt(2 / n)}}, layers, width, "relu", seed);
    print("\n  Half of the squares are lost in every layer, so the size shrinks by √½ = 0.71 each time.");
    print(
        "  Give the weights twice the variance, 2/n instead of 1/n, to make up for the lost half. That is He's rule:");
    print("  std = {}. It is the line sqrt(gain / fan_in) in mlp.hpp, with the gain 2 for ReLU and 1 for tanh.",
          green("√(2/n)"));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Why the first weights of a network are described by a standard deviation.");
    const i64 width = args.integer("--width", 100, "neurons per layer in steps 5 and 6");
    const int layers = static_cast<int>(args.integer("--layers", 20, "layers in steps 5 and 6"));
    const i64 seed = args.integer("--seed", 0, "another seed draws other weights");
    args.done();
    if (width < 1 || layers < 2 || layers > 500 || !fits(layers, width)) {
        eprint(
            "--width must be at least 1 and --layers from 2 to 500, with at most 50 million weights (layers × width × "
            "width)");
        return 2;
    }
    Generator rng(static_cast<u64>(seed));

    step_1_why_random();
    next_step();
    step_2_one_neuron();
    next_step();
    step_3_more_inputs(rng);
    next_step();
    step_4_only_the_spread();
    next_step();
    step_5_many_layers(layers, width, seed);
    next_step();
    step_6_relu(layers, width, seed);
    print("\nNow read \"Starting weights\" in optimization/README.md again and explain it to someone.");
}
