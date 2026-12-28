/// Why gradients vanish or explode on a long way back, and what helps.
///
/// 1. One number: the same factor, again and again.
/// 2. A deep network of tanh layers with random weights: the length of a gradient on its way back,
///    without and with residual connections.
/// 3. Clipping: two ways to shorten a gradient that is too long, and what each does to its direction.
///
///     ./run backprop/long_products
///     ./run backprop/long_products --factor 1.05             another factor in part 1
///     ./run backprop/long_products --gain 3 --layers 100     larger weights and a deeper network in part 2
///     ./run backprop/long_products --limit 1                 a smaller limit in part 3
#include "backprop/backward.hpp"
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace backprop;

namespace {

/// The position of a length on a line from 1e-8 to 1e+8. Of a negative number only the size counts.
std::string on_a_log_line(double x) {
    const int at = static_cast<int>(std::lround((std::clamp(std::log10(std::abs(x)), -8.0, 8.0) + 8) / 16 * 32));
    std::string line;
    for (int i = 0; i <= 32; ++i) line += i == at ? "●" : i == 16 ? "│" : "·";
    return line;
}

void one_factor(double factor) {
    print("1. The factor {:g}, used again and again.\n", factor);
    print("  {:>6s} {:>12s}   1e-8            1            1e+8", "steps", "what is left");
    for (const int n : {1, 5, 10, 20, 50, 100})
        print("  {:>6d} {:>12.2g}   {}", n, std::pow(factor, n), on_a_log_line(std::pow(factor, n)));
    const double size = std::abs(factor), steps = std::abs(std::log(2.0) / std::log(size));
    if (size == 1)
        print("\n   This factor keeps the size, for ever.{}\n",
              factor < 0 ? " Only the sign changes in every step." : "");
    else if (size == 0)
        print("\n   After one step nothing is left.\n");
    else if (steps < 1)
        print("\n   Every step makes it {:.3g} times as large. Only a factor of size 1 keeps it as it is.\n", size);
    else
        print("\n   Its size {} every {:.1f} steps. Only a factor of size 1 keeps it as it is.\n",
              size < 1 ? "halves" : "doubles", steps);
}

/// The average factor per layer, from the last length that the computer can tell from 0.
double per_layer(const std::vector<double>& length) {
    std::size_t k = length.size() - 1;
    while (k > 1 && length[k] == 0) --k;
    return std::pow(length[k], 1.0 / static_cast<double>(k));
}

void deep_network(double gain, int layers) {
    const i64 width = 64;
    const std::vector<double> plain = lengths_going_back(gain, layers, width, false),
                              residual = lengths_going_back(gain, layers, width, true);
    print("2. {} tanh layers with {} units and random weights of standard deviation {:g}/√{}. A gradient", layers,
          width, gain, width);
    print("   of length 1 starts at the last layer. How long is it when it arrives further down?\n");
    print("  {:>6s} {:>9s}  {:33s} {:>9s}  {}", "layers", "h=tanh(hW)", "", "h=h+f(h)", "");
    for (int k = 0; k <= layers; k += std::max(1, layers / 10)) {
        const auto i = static_cast<std::size_t>(k);
        print("  {:>6d} {:>10.1g}  {} {:>9.2g}  {}", k, plain[i], on_a_log_line(plain[i]), residual[i],
              on_a_log_line(residual[i]));
    }
    print("\n   Without shortcuts every layer multiplies the length by about {:.2f}, with them by about {:.2f}:",
          per_layer(plain), per_layer(residual));
    print("   there the gradient itself is always one of the two things that are added.");
    print("   (Each branch is divided by √{}, so that {} added branches stay small. GPT-2 divides its", layers, layers);
    print("   starting weights in the same way.)\n");
}

void clipping(double limit) {
    const ArrD g = ArrD::of({24, 7});
    const ArrD by_length = clip_by_length(g, limit), by_value = clip(g, -limit, limit);
    const auto angle = [](const ArrD& v) { return std::atan2(v[1], v[0]) * 180 / 3.14159265358979323846; };
    print("3. The gradient (24, 7) has the length {:g}. The limit is {:g}.\n", norm(g), limit);
    print("  {:34s} {:>14s} {:>8s} {:>10s}", "", "result", "length", "direction");
    print("  {:34s} {:>14s} {:>8.2f} {:>9.1f}°", "before", "(24, 7)", norm(g), angle(g));
    print("  {:34s} {:>14s} {:>8.2f} {:>9.1f}°", "shrink the whole vector",
          f("({:.3g}, {:.3g})", by_length[0], by_length[1]), norm(by_length), angle(by_length));
    print("  {:34s} {:>14s} {:>8.2f} {:>9.1f}°", "cut every number to ± the limit",
          f("({:.3g}, {:.3g})", by_value[0], by_value[1]), norm(by_value), angle(by_value));
    if (limit >= norm(g)) {
        print("\n   The gradient is not longer than the limit, so nothing changes. Try a smaller one.");
        return;
    }
    print("\n   Shrinking keeps the direction. Cutting changes it, because it cuts the large numbers more than");
    print("   the small ones.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Vanishing and exploding gradients, residual connections, clipping.");
    const double factor = args.real("--factor", 0.9, "the factor of part 1");
    const double gain = args.real("--gain", 0.8, "size of the random weights in part 2");
    const i64 layers = args.integer("--layers", 50, "depth of the network in part 2");
    const double limit = args.real("--limit", 5, "the longest gradient allowed in part 3");
    args.done();
    if (!std::isfinite(factor) || !std::isfinite(gain) || layers < 1 || layers > 1000 || !(limit > 0)) {
        eprint(
            "--factor and --gain must be numbers, --layers must lie between 1 and 1000, and --limit must be above 0");
        return 2;
    }
    one_factor(factor);
    deep_network(gain, static_cast<int>(layers));
    clipping(limit);
}
