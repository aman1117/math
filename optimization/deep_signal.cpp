/// How large are the numbers inside a deep network before it has learned anything? Choose the
/// standard deviation of the first weights and see the signal grow, fade or stay.
///
///     ./run optimization/deep_signal                                      He's rule for ReLU
///     ./run optimization/deep_signal --std 0.01                           "small numbers are safe"
///     ./run optimization/deep_signal --rule xavier                        the rule without the factor 2
///     ./run optimization/deep_signal --rule xavier --activation tanh
///     ./run optimization/deep_signal --std 0.2 --activation linear --layers 50
#include "optimization/nets.hpp"

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;
using namespace optimization;

namespace {

/// A size, or the word for a number that no longer fits into a double.
std::string size_text(double size) { return std::isfinite(size) ? f("{:.3g}", size) : "overflow"; }
/// A mark on a line from 10⁻¹² to 10¹², one character for each factor of 10. | is the size 1.
std::string on_a_log_line(double size) {
    const int half = 12, at = static_cast<int>(
                                  std::lround(std::isfinite(size) ? std::clamp(std::log10(size), -12.0, 12.0) : 12.0)) +
                              half;
    std::string line;
    for (int c = 0; c <= 2 * half; ++c) line += c == at ? (at == half ? green("●") : red("●")) : c == half ? "|" : "·";
    return line;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "The size of the signal and of the gradient in a deep network with random weights.");
    const int layers = static_cast<int>(args.integer("--layers", 30, "number of layers"));
    const i64 width = args.integer("--width", 100, "neurons per layer, so also inputs per neuron");
    const std::string act =
        args.choice("--activation", "relu", {"relu", "tanh", "linear"}, "the function after each layer");
    const std::string name =
        args.choice("--rule", "he", {"he", "xavier", "glorot", "default"}, "how the standard deviation is chosen");
    const double sd = args.real("--std", 0, "a standard deviation of your own; 0 means: use the rule");
    const i64 seed = args.integer("--seed", 0, "another seed draws other weights");
    args.done();
    if (layers < 1 || width < 1 || !(sd >= 0 && std::isfinite(sd))) {
        eprint("layers and width must be at least 1, and the standard deviation must not be negative");
        return 2;
    }
    if (!fits(layers, width)) {
        eprint("too large: at most 1,000 layers and 50 million weights (layers × width × width)");
        return 2;
    }

    const double n = static_cast<double>(width), used = sd > 0 ? sd : rule(name)(n, n);
    const double kept = act == "relu" ? 0.5 : 1, factor = used * std::sqrt(n * kept);
    print("{} layers of {} neurons, {}. The first weights have the mean 0 and the standard deviation {:.4g}{}.\n",
          layers, width, act, used, sd > 0 ? "" : " (rule: " + name + ")");
    print("Prediction: every layer multiplies the typical size by std · √({}{}) = {}{}.", width,
          act == "relu" ? " / 2" : "", bold(f("{:.3f}", factor)),
          act == "tanh" ? ", or less, because tanh squeezes" : "");
    print("Do you expect it to grow, to fade or to stay?");
    pause("\n[Enter] show the layers ");

    const Signal s = pass(layers, width, fixed(used), activation(act), static_cast<u64>(seed));
    print("\n{:>6s} {:>12s} {:>12s}  {:<25s}   {:>12s}  {:<25s}", "layer", "predicted", "forward", "", "gradient", "");
    for (int l = 0; l <= layers; ++l) {
        if (layers > 20 && l % (layers / 10) != 0 && l != layers) continue;
        const std::size_t k = static_cast<std::size_t>(l);
        print("{:>6d} {:>12s} {:>12s}  {}   {:>12s}  {}", l, size_text(std::pow(factor, l)), size_text(s.forward[k]),
              on_a_log_line(s.forward[k]), size_text(s.backward[k]), on_a_log_line(s.backward[k]));
    }
    print("\nRead \"forward\" from top to bottom: the input has the size 1. Read \"gradient\" from bottom to top: it");
    print("starts at the last layer with the size 1 and walks back through the same weights.\n");
    if (width < 30)
        print(
            "With so few neurons, chance decides a lot, and a whole layer can even die. Try other values of --seed.\n");

    print("The same network with each rule (size after the last layer, and of the gradient at the input):\n");
    print("  {:<9s} {:>10s} {:>12s} {:>12s}", "rule", "std", "forward", "gradient");
    for (const std::string r : {"he", "xavier", "glorot", "default"}) {
        const Signal t = pass(layers, width, rule(r), activation(act), static_cast<u64>(seed));
        print("  {:<9s} {:>10.4f} {:>12s} {:>12s}", r, rule(r)(n, n), size_text(t.forward.back()),
              size_text(t.backward.front()));
    }
    print("\nhe: √(2/n) · xavier: √(1/n) · glorot: √(2/(n_in + n_out)) · default: evenly between ±1/√n, as in Linear");
}
