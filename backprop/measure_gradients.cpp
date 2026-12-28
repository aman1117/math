/// Trust a formula only after a measurement. Two experiments:
///
/// 1. Every backward pass of this module against central differences, (L(w + ε) - L(w - ε)) / 2ε.
///    Then use a wrong formula on purpose and see which lines notice.
/// 2. How large should ε be? The error of the measurement itself, for steps from 0.1 down to 1e-12.
///
///     ./run backprop/measure_gradients
///     ./run backprop/measure_gradients --break transpose    or bias, relu, softmax, length, shift
///     ./run backprop/measure_gradients --step 1             a step that is too large: right formulas "fail"
#include "backprop/backward.hpp"
#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"

using namespace backprop;

namespace {

struct Row {
    std::string what, formula;
    double error;
};

/// The tiny network with the squared error. The three mistakes are the ones people really make.
void network_rows(std::vector<Row>& rows, const std::string& mistake, double step) {
    Net net;
    ArrD x = X;
    const Values v = forward(net, x);
    Grads g = backward(net, x, v, squared_error_grad(v.S, Y));
    if (mistake == "relu") {
        g.Z = g.H;
        g.W = matmul(x.t(), g.Z);
        g.b = sum(g.Z, 0);
        g.X = matmul(g.Z, net.W.t());
    }
    if (mistake == "transpose") g.X = matmul(g.Z, net.W);  // the shape is right, because W is square
    if (mistake == "bias") g.b = mean(g.Z, 0);
    const auto loss = [&] { return squared_error(forward(net, x).S, Y); };
    rows.push_back({"W", "Xᵀ dZ", relative_error(g.W, measured(loss, net.W, step))});
    rows.push_back({"b", "sum of dZ over the examples", relative_error(g.b, measured(loss, net.b, step))});
    rows.push_back({"X", "dZ Wᵀ", relative_error(g.X, measured(loss, x, step))});
}

void softmax_row(std::vector<Row>& rows, const std::string& mistake, double step) {
    ArrD S = forward(Net{}, X).S;
    const ArrD g = mistake == "softmax" ? softmax(S) / 3.0 : cross_entropy_grad(S, Y);
    rows.push_back(
        {"scores", "(P - Y) / N", relative_error(g, measured([&] { return cross_entropy(S, Y); }, S, step))});
}

/// A vector goes through a normalisation; the loss is a fixed random mix of the outputs. (Their plain
/// sum would be a bad test: for LayerNorm it is always 0, so many wrong formulas would pass.)
void norm_rows(std::vector<Row>& rows, const std::string& mistake, double step) {
    Generator rng(0);
    ArrD x = randn(rng, {6});
    const ArrD mix = randn(rng, {6}), n = layer_norm(x);
    ArrD de = unit_backward(x, mix), dx = layer_norm_backward(x, mix);
    if (mistake == "length") de = mix / norm(x);
    if (mistake == "shift") dx = (mix - n * mean(mix * n)) / stddev(x);
    rows.push_back({"unit vector", "(de - (de·e) e) / |z|",
                    relative_error(de, measured([&] { return dot(unit(x), mix); }, x, step))});
    rows.push_back({"LayerNorm", "(d - mean(d) - n mean(d n)) / σ",
                    relative_error(dx, measured([&] { return dot(layer_norm(x), mix); }, x, step))});
    rows.push_back(
        {"RMSNorm", "(d - n mean(d n)) / rms",
         relative_error(rms_norm_backward(x, mix), measured([&] { return dot(rms_norm(x), mix); }, x, step))});
}

void step_sizes() {
    const Net net;
    const Values v = forward(net, X);
    const double exact = backward(net, X, v, cross_entropy_grad(v.S, Y)).W(1, 0);
    print("2. The weight w21 of the tiny network with softmax + cross-entropy. Backprop says {:.10f}.\n", exact);
    print("  {:>7s} | {:>14s} {:>14s} | {:>17s}", "step ε", "one side", "both sides", "both sides, float");
    for (int k = 1; k <= 12; ++k) {
        const double e = std::pow(10.0, -k);
        const double one = (loss_of_w21(1 + e) - loss_of_w21(1.0)) / e,
                     two = (loss_of_w21(1 + e) - loss_of_w21(1 - e)) / (2 * e);
        const float up = 1.0f + static_cast<float>(e), down = 1.0f - static_cast<float>(e);
        const std::string single = up == down
                                       ? "1 + ε = 1"
                                       : f("{:.0e}", std::abs(static_cast<double>(loss_of_w21(up) - loss_of_w21(down)) /
                                                                  static_cast<double>(up - down) -
                                                              exact));
        print("  {:>7s} | {:>14.0e} {:>14.0e} | {:>17s}", f("1e-{}", k), std::abs(one - exact), std::abs(two - exact),
              single);
    }
    print("\n   Down the table the error first shrinks: 10 times per line on one side, 100 times on both sides.");
    print("   Then rounding takes over: two almost equal losses are subtracted, and the few digits that are left");
    print("   are divided by a tiny number. The best step is near 1e-5 in double, and between 1e-3 and 1e-2");
    print("   in float.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Compare every backward pass of this module with a measured gradient.");
    const std::string mistake =
        args.choice("--break", "none", {"none", "transpose", "bias", "relu", "softmax", "length", "shift"},
                    "use a wrong formula on purpose");
    const double step = args.real("--step", 1e-5, "the size of the nudge in part 1");
    args.done();
    if (!(step > 0 && std::isfinite(step))) {
        eprint("--step must be a number above 0, for example: --step 0.001");
        return 2;
    }

    std::vector<Row> rows;
    network_rows(rows, mistake, step);
    softmax_row(rows, mistake, step);
    norm_rows(rows, mistake, step);

    print("1. Formula against measurement, with the step {:g}{}.\n", step,
          mistake == "none" ? "" : " and the mistake \"" + mistake + "\"");
    print("  {:12s} {:32s} {:>14s}", "gradient of", "formula in the README", "relative error");
    int wrong = 0;
    for (const Row& r : rows) {
        const bool ok = r.error < 1e-6;
        wrong += !ok;
        print("  {:12s} {:32s} {:>14.0e}  {}", r.what, r.formula, r.error, ok ? green("fits") : red("DOES NOT FIT"));
    }
    if (mistake == "none" && wrong == 0)
        print("\n   All fit. Now break one: --break transpose, bias, relu, softmax, length or shift.\n");
    else if (mistake == "none")
        print(
            "\n   The formulas are right, but this step is not. It is too large (the curve bends inside such a wide\n  "
            " step, or a ReLU switches on the way) or too small (rounding).\n");
    else
        print(
            "\n   A wrong formula has a relative error between 0.01 and 1. A right one has about 1e-10, if the step is "
            "good.\n");
    step_sizes();
}
