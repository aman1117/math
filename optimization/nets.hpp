#pragma once
/// @file
/// Two networks for the lesson about starting weights.
///
/// pass() is a DEEP network before its first training step. We send random numbers through it, and a
/// random gradient back, and measure how large both are after every layer. As in the ml repository,
/// an example is a row: Z = A_prev W, A = f(Z), and W has the shape (fan-in, fan-out).
///
/// TinyNet is the smallest network whose two hidden neurons must be different. It shows why the first
/// weights must not all be equal.

#include <cmath>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/nd.hpp"
#include "common/random.hpp"

namespace optimization {

struct Activation {
    std::string name;
    double (*value)(double z);
    double (*slope)(double z);
};
inline Activation activation(const std::string& name) {
    if (name == "relu")
        return {name, [](double z) { return z <= 0 ? 0.0 : z; },
                [](double z) { return z <= 0 ? 0.0 : 1.0; }};  // NaN stays NaN: an overflow must not look like a 0
    if (name == "tanh")
        return {name, [](double z) { return std::tanh(z); }, [](double z) { return 1 - std::tanh(z) * std::tanh(z); }};
    if (name == "linear") return {name, [](double z) { return z; }, [](double) { return 1.0; }};
    throw std::invalid_argument("unknown activation " + name);
}

/// The standard deviation of the first weights of a layer, from its number of inputs and outputs.
using Rule = std::function<double(double fan_in, double fan_out)>;
inline Rule rule(const std::string& name) {
    if (name == "he") return [](double in, double) { return std::sqrt(2 / in); };
    if (name == "xavier") return [](double in, double) { return std::sqrt(1 / in); };
    if (name == "glorot") return [](double in, double out) { return std::sqrt(2 / (in + out)); };
    if (name == "default") return [](double in, double) { return std::sqrt(1 / (3 * in)); };  // evenly between ±1/√in
    throw std::invalid_argument("unknown rule " + name);
}
inline Rule fixed(double sd) {
    return [sd](double, double) { return sd; };
}

/// The typical size of a table of numbers: the root of their mean square. If their mean is 0, this is
/// the standard deviation.
inline double typical_size(const lab::ArrD& x) { return std::sqrt(lab::mean(lab::square(x))); }

struct Signal {
    std::vector<lab::ArrD> numbers;         ///< [0] is the input, [l] the output of layer l
    std::vector<double> forward, backward;  ///< typical size of numbers[l], and of the gradient there
};

/// sizes = {inputs, neurons of layer 1, ..., neurons of the last layer}. The inputs and the gradient
/// that starts at the end are bell-curve numbers with mean 0 and standard deviation 1.
inline Signal pass(const std::vector<lab::i64>& sizes, const Rule& sd, const Activation& f, lab::u64 seed,
                   lab::i64 examples = 64) {
    using namespace lab;
    Generator rng(seed);
    const std::size_t layers = sizes.size() - 1;
    std::vector<ArrD> W, Z;
    Signal s;
    s.numbers.push_back(randn(rng, {examples, sizes[0]}));
    for (std::size_t l = 0; l < layers; ++l) {
        const double in = static_cast<double>(sizes[l]), out = static_cast<double>(sizes[l + 1]);
        W.push_back(randn(rng, {sizes[l], sizes[l + 1]}) * sd(in, out));
        Z.push_back(matmul(s.numbers.back(), W.back()));
        s.numbers.push_back(Z.back().map(f.value));
    }
    for (const ArrD& a : s.numbers) s.forward.push_back(typical_size(a));

    ArrD dA = randn(rng, {examples, sizes.back()});
    s.backward.assign(layers + 1, 0.0);
    s.backward[layers] = typical_size(dA);
    for (std::size_t l = layers; l-- > 0;) {
        dA = matmul(dA * Z[l].map(f.slope), W[l].t());  // through the activation, then through the weights
        s.backward[l] = typical_size(dA);
    }
    return s;
}
/// Does a network of this size fit into the memory of any laptop? (400 MB for the weights)
inline bool fits(lab::i64 layers, lab::i64 width) {
    return layers <= 1000 && width <= 7000 && layers * width * width <= 50'000'000;
}
/// The same for `layers` layers of equal width.
inline Signal pass(int layers, lab::i64 width, const Rule& sd, const Activation& f, lab::u64 seed,
                   lab::i64 examples = 64) {
    return pass(std::vector<lab::i64>(static_cast<std::size_t>(layers) + 1, width), sd, f, seed, examples);
}

/// One random number with mean 0 and standard deviation 1. "coin": −1 or 1. "flat": every value
/// between −√3 and √3 is equally likely. "bell": the normal distribution.
inline double draw(lab::Generator& rng, const std::string& shape) {
    if (shape == "coin") return rng.random() < 0.5 ? -1 : 1;
    if (shape == "flat") return rng.uniform(-std::sqrt(3.0), std::sqrt(3.0));
    if (shape == "bell") return rng.standard_normal();
    throw std::invalid_argument("unknown shape " + shape);
}

// ---------------------------------------------------------------- the tiny network

/// 2 inputs, 2 hidden neurons with tanh, 1 output. It learns XOR, written with −1 and 1: the right
/// answer is x1 · x2. One straight line cannot do that, so it needs two different neurons.
struct TinyNet {
    double w[2][3] = {};  ///< for each hidden neuron: the weights of x1 and x2, and the bias
    double v[3] = {};     ///< for the output: the weights of the two neurons, and the bias

    static TinyNet all_equal(double x) {
        TinyNet n;
        for (auto& neuron : n.w)
            for (double& a : neuron) a = x;
        for (double& a : n.v) a = x;
        return n;
    }
    /// Weights with the standard deviation 1/√2 (every neuron has 2 inputs), biases 0.
    static TinyNet random(lab::u64 seed) {
        lab::Generator rng(seed);
        TinyNet n;
        for (int i = 0; i < 2; ++i)
            for (auto& neuron : n.w) neuron[i] = rng.normal(0, std::sqrt(0.5));
        for (int j = 0; j < 2; ++j) n.v[j] = rng.normal(0, std::sqrt(0.5));
        return n;
    }

    /// The mean of ½ (ŷ − y)² over the four cases. With lr > 0, also one step of gradient descent.
    double step(double lr) {
        double loss = 0, dw[2][3] = {}, dv[3] = {};
        for (const double x1 : {-1.0, 1.0})
            for (const double x2 : {-1.0, 1.0}) {
                double h[2];
                for (int j = 0; j < 2; ++j) h[j] = std::tanh(w[j][0] * x1 + w[j][1] * x2 + w[j][2]);
                const double error = v[0] * h[0] + v[1] * h[1] + v[2] - x1 * x2;
                loss += error * error / 8;
                for (int j = 0; j < 2; ++j) {
                    const double dz = error / 4 * v[j] * (1 - h[j] * h[j]);
                    dw[j][0] += dz * x1;
                    dw[j][1] += dz * x2;
                    dw[j][2] += dz;
                    dv[j] += error / 4 * h[j];
                }
                dv[2] += error / 4;
            }
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 3; ++i) w[j][i] -= lr * dw[j][i];
        for (int j = 0; j < 3; ++j) v[j] -= lr * dv[j];
        return loss;
    }
    double loss() { return step(0); }
    void train(int steps, double lr = 0.2) {
        for (int t = 0; t < steps; ++t) step(lr);
    }
    bool twins() const { return w[0][0] == w[1][0] && w[0][1] == w[1][1] && w[0][2] == w[1][2]; }
};

}  // namespace optimization
