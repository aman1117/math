#pragma once
/// @file
/// The backward passes of this module, each one a few lines long: the tiny network of the README, a
/// unit vector and LayerNorm, and a deep network that shows how gradients vanish. Plus the tool that
/// keeps them honest: a gradient that is measured by nudging, without any calculus.
///
///     Z = X W + b      H = ReLU(Z)      S = H V + c          rows are examples, as in ml/mlp
///
/// dX is short for dL/dX, as in the ml repo: the gradient of the loss for X. It always has the shape
/// of X.

#include <algorithm>
#include <cmath>
#include <vector>

#include "common/nd.hpp"
#include "common/random.hpp"

namespace backprop {

using namespace lab;

// ---------------------------------------------------------------- the tiny network

inline const ArrD X = ArrD::of({{1, 2}, {-1, 2}, {-1, -2}});  // three examples, two numbers each
inline const ArrD Y = ArrD::of({{0, 1}, {1, 0}, {0, 1}});     // the right answers: class 2, class 1, class 2

/// The weights are chosen so that every number of the forward pass is whole.
struct Net {
    ArrD W = ArrD::of({{1, 2}, {1, -1}}), b = ArrD::of({0, 1});
    ArrD V = ArrD::of({{1, -1}, {1, 2}}), c = ArrD::of({-1, 1});
};
struct Values {
    ArrD Z, H, S;
};
struct Grads {
    ArrD S, H, Z, W, b, V, c, X;
};

inline Values forward(const Net& net, const ArrD& x) {
    Values v;
    v.Z = matmul(x, net.W) + net.b;
    v.H = maximum(v.Z, 0.0);
    v.S = matmul(v.H, net.V) + net.c;
    return v;
}

/// From dL/dS back to everything else. It does not matter which loss sent dS.
inline Grads backward(const Net& net, const ArrD& x, const Values& v, const ArrD& dS) {
    Grads g;
    g.S = dS;
    g.V = matmul(v.H.t(), g.S);
    g.c = sum(g.S, 0);
    g.H = matmul(g.S, net.V.t());
    g.Z = where(v.Z > 0.0, g.H, 0.0);  // ReLU: a switch
    g.W = matmul(x.t(), g.Z);
    g.b = sum(g.Z, 0);
    g.X = matmul(g.Z, net.W.t());
    return g;
}

/// Half of the sum of all squared differences. Its gradient for the scores is S - Y.
inline double squared_error(const ArrD& S, const ArrD& y) { return 0.5 * sum(square(S - y)); }
inline ArrD squared_error_grad(const ArrD& S, const ArrD& y) { return S - y; }

/// Softmax and cross-entropy, averaged over the examples. Its gradient for the scores is (P - Y) / N.
inline double cross_entropy(const ArrD& S, const ArrD& y) {
    return -sum(y * log(softmax(S))) / static_cast<double>(S.dim(0));
}
inline ArrD cross_entropy_grad(const ArrD& S, const ArrD& y) {
    return (softmax(S) - y) / static_cast<double>(S.dim(0));
}

/// The cross-entropy as a function of one weight, w21, with all others fixed. A template, because the
/// lesson on checking compares the rounding errors of float and double.
template <class T>
T loss_of_w21(T w21) {
    const Net net;
    Array<T> W = net.W.as<T>();
    W(1, 0) = w21;
    const Array<T> H = maximum(matmul(X.as<T>(), W) + net.b.as<T>(), T{0});
    const Array<T> S = matmul(H, net.V.as<T>()) + net.c.as<T>();
    return -sum(Y.as<T>() * log(softmax(S))) / static_cast<T>(X.dim(0));
}

// ---------------------------------------------------------------- normalisation, one vector at a time

/// e = z / |z|: keeps the direction, forgets the length.
inline ArrD unit(const ArrD& z) { return z / norm(z); }
inline ArrD unit_backward(const ArrD& z, const ArrD& de) {
    const ArrD e = unit(z);
    return (de - e * dot(de, e)) / norm(z);
}

/// LayerNorm without its learned scale and shift: mean 0, standard deviation 1.
inline ArrD layer_norm(const ArrD& x) { return (x - mean(x)) / stddev(x); }
inline ArrD layer_norm_backward(const ArrD& x, const ArrD& d) {
    const ArrD n = layer_norm(x);
    return (d - mean(d) - n * mean(d * n)) / stddev(x);
}

/// RMSNorm: the same without subtracting the mean.
inline double rms(const ArrD& x) { return std::sqrt(mean(x * x)); }
inline ArrD rms_norm(const ArrD& x) { return x / rms(x); }
inline ArrD rms_norm_backward(const ArrD& x, const ArrD& d) {
    const ArrD n = rms_norm(x);
    return (d - n * mean(d * n)) / rms(x);
}

// ---------------------------------------------------------------- a long way back

/// Send a gradient of length 1 back through `layers` tanh layers and note its length after each one.
///
///     plain      h = tanh(h W)
///     residual   h = h + tanh(h W) / √layers
///
/// The random weights have the standard deviation gain/√width: then h W is about `gain` times as long
/// as h, and on the way back the gradient changes its length by about the same factor.
inline std::vector<double> lengths_going_back(double gain, int layers, i64 width, bool residual, u64 seed = 0) {
    Generator rng(seed);
    const double share = residual ? 1 / std::sqrt(static_cast<double>(layers)) : 1;
    std::vector<ArrD> weights, slopes;
    ArrD h = randn(rng, {1, width});
    for (int l = 0; l < layers; ++l) {
        weights.push_back(randn(rng, {width, width}) * (gain / std::sqrt(static_cast<double>(width))));
        const ArrD a = tanh(matmul(h, weights.back()));
        slopes.push_back((1.0 - a * a) * share);
        h = residual ? h + a * share : a;
    }
    ArrD g = randn(rng, {1, width});
    g /= norm(g);
    std::vector<double> length = {1.0};
    for (auto l = static_cast<std::size_t>(layers); l-- > 0;) {
        const ArrD through_the_layer = matmul(g * slopes[l], weights[l].t());
        g = residual ? g + through_the_layer : through_the_layer;
        length.push_back(norm(g));
    }
    return length;
}

/// Shrink the whole gradient to the length `limit` if it is longer. The direction stays.
inline ArrD clip_by_length(const ArrD& g, double limit) { return g * std::min(1.0, limit / std::max(norm(g), 1e-300)); }

// ---------------------------------------------------------------- checking

/// Measure a gradient: nudge every number of `at` both ways and see how much loss() changes.
template <class Loss>
ArrD measured(const Loss& loss, ArrD& at, double step = 1e-5) {
    ArrD g(at.shape());
    for (i64 i = 0; i < at.size(); ++i) {
        const double old = at[i];
        at[i] = old + step;
        const double up = loss();
        at[i] = old - step;
        const double down = loss();
        at[i] = old;
        g[i] = (up - down) / (2 * step);
    }
    return g;
}

/// The distance between two gradients as a share of their lengths: 0 = equal, 1 = as wrong as possible.
inline double relative_error(const ArrD& a, const ArrD& b) { return norm(a - b) / std::max(norm(a) + norm(b), 1e-300); }

}  // namespace backprop
