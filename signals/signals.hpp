#pragma once
/// @file
/// The ideas of this module as short functions. The walkthrough, the experiments, the figures and the check
/// all call these, so what you read in signals/README.md is what runs here.
///
///   slide             a filter on a signal: multiply in pairs, add, move on
///   combine           two filters in a row as one filter: the true convolution
///   shifted           the same signal, some places later
///   Wave              mean, height, period, time of the peak
///   recipe            how much of each wave is in a signal, and back again
///   fourier           the same numbers with far fewer steps (the fast Fourier transform)
///   cosine_weights    the relative that JPEG and picture fingerprints use (DCT)
///   delayed_loop      a controller that sees old numbers
///   TwoLimits         a switch that does not flutter (hysteresis)
///   share_a_line      senders that add slowly and halve when the line is full (AIMD)

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <numeric>
#include <string>
#include <vector>

#include "common/stats.hpp"

namespace signals {

using List = std::vector<double>;

inline constexpr double TURN = 2 * std::numbers::pi;  // a full turn in radians

// ---------------------------------------------------------------- filters

/// Lay the filter w on the first numbers of x, multiply in pairs and add. Move `step` places to the right and
/// do it again, as long as the filter fits.
inline List slide(const List& x, const List& w, std::size_t step = 1) {
    List y;
    for (std::size_t i = 0; i + w.size() <= x.size(); i += step)
        y.push_back(std::inner_product(w.begin(), w.end(), x.begin() + static_cast<std::ptrdiff_t>(i), 0.0));
    return y;
}

/// p zeros at both ends, so that the filter also fits at the border.
inline List padded(const List& x, std::size_t p) {
    List y(x.size() + 2 * p, 0.0);
    std::copy(x.begin(), x.end(), y.begin() + static_cast<std::ptrdiff_t>(p));
    return y;
}

/// The true convolution of a and b: entry r adds up a[u] * b[v] over all pairs of places with u + v = r.
/// Sliding a and then b gives the same result as sliding combine(a, b) once.
inline List combine(const List& a, const List& b) {
    List c(a.size() + b.size() - 1, 0.0);
    for (std::size_t u = 0; u < a.size(); ++u)
        for (std::size_t v = 0; v < b.size(); ++v) c[u + v] += a[u] * b[v];
    return c;
}

/// One number for each block. A last block that is too short is dropped.
template <class F>
List pool(const List& x, std::size_t block, F f) {
    List y;
    for (std::size_t i = 0; i + block <= x.size(); i += block)
        y.push_back(
            f(List(x.begin() + static_cast<std::ptrdiff_t>(i), x.begin() + static_cast<std::ptrdiff_t>(i + block))));
    return y;
}
inline double largest(const List& x) { return *std::max_element(x.begin(), x.end()); }

/// A layer of a network that looks at `width` neighbours and then moves `step` places.
struct Layer {
    int width = 3, step = 1;
};
/// How many neighbouring inputs one output of the last layer can see.
inline int receptive_field(const std::vector<Layer>& layers) {
    int seen = 1, apart = 1;  // apart: the distance in the input between two neighbours of the current layer
    for (const Layer& l : layers) {
        seen += (l.width - 1) * apart;
        apart *= l.step;
    }
    return seen;
}

/// Everything moves d places to the right. Zeros come in at the left, the last d numbers fall out.
inline List shifted(const List& x, std::size_t d) {
    List y(x.size(), 0.0);
    for (std::size_t i = d; i < x.size(); ++i) y[i] = x[i - d];
    return y;
}

/// Two ways to cut a text into blocks: every n letters, or after each vowel.
inline std::vector<std::string> fixed_blocks(const std::string& text, std::size_t n) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < text.size(); i += n) out.push_back(text.substr(i, n));
    return out;
}
inline std::vector<std::string> cut_after_vowels(const std::string& text) {
    std::vector<std::string> out(1);
    for (const char c : text) {
        if (!out.back().empty() && std::string("aeiou").find(out.back().back()) != std::string::npos)
            out.emplace_back();
        out.back() += c;
    }
    return out;
}

// ---------------------------------------------------------------- waves

struct Wave {
    double mean = 0, height = 1, period = 1, peak = 0;  // peak: a moment at which the wave is at its top
    double at(double t) const { return mean + height * std::cos(TURN * (t - peak) / period); }
};

/// The height of the sum of two waves of height 1 with the same period, one of them `angle` radians later. (After more
/// than half a turn the cosine is negative, but a height is not.)
inline double height_of_sum(double angle) { return 2 * std::abs(std::cos(angle / 2)); }

// ---------------------------------------------------------------- a signal as a sum of waves

/// Wave number k makes k full turns on the n places of the signal. Its cosine has the weight a[k], its sine b[k].
struct Recipe {
    std::size_t n = 0;
    List a, b;  // k = 0, 1, ..., n / 2

    static double cosine(std::size_t k, double t, std::size_t n) {
        return std::cos(TURN * static_cast<double>(k) * t / static_cast<double>(n));
    }
    static double sine(std::size_t k, double t, std::size_t n) {
        return std::sin(TURN * static_cast<double>(k) * t / static_cast<double>(n));
    }

    double height(std::size_t k) const { return std::hypot(a[k], b[k]); }
    /// The signal, added up from its waves.
    List rebuild() const {
        List x(n, 0.0);
        for (std::size_t t = 0; t < n; ++t)
            for (std::size_t k = 0; k < a.size(); ++k)
                x[t] += a[k] * cosine(k, static_cast<double>(t), n) + b[k] * sine(k, static_cast<double>(t), n);
        return x;
    }
    /// The same recipe with only these waves; the others get the weight 0.
    Recipe only(const std::vector<std::size_t>& keep) const {
        Recipe r{n, List(a.size(), 0.0), List(b.size(), 0.0)};
        for (const std::size_t k : keep) {
            r.a[k] = a[k];
            r.b[k] = b[k];
        }
        return r;
    }
    /// Wave numbers, the highest wave first (k = 0, the mean, is not a wave and is left out).
    std::vector<std::size_t> strongest() const {
        std::vector<std::size_t> ks(a.size() - 1);
        std::iota(ks.begin(), ks.end(), std::size_t{1});
        std::stable_sort(ks.begin(), ks.end(), [&](std::size_t p, std::size_t q) { return height(p) > height(q); });
        return ks;
    }
};

/// "How much of this pattern is in x?" The dot product with the pattern, divided by the squared length of the pattern.
inline double amount_of(const List& pattern, const List& x) {
    const double length2 = std::inner_product(pattern.begin(), pattern.end(), pattern.begin(), 0.0);
    return std::inner_product(pattern.begin(), pattern.end(), x.begin(), 0.0) / length2;
}

/// The recipe, found the slow way: one question per pattern.
inline Recipe recipe(const List& x) {
    const std::size_t n = x.size();
    Recipe r{n, List(n / 2 + 1, 0.0), List(n / 2 + 1, 0.0)};
    List pattern(n);
    for (std::size_t k = 0; k <= n / 2; ++k) {
        for (std::size_t t = 0; t < n; ++t) pattern[t] = Recipe::cosine(k, static_cast<double>(t), n);
        r.a[k] = amount_of(pattern, x);
        if (k == 0 || 2 * k == n) continue;  // here the sine is 0 at every place
        for (std::size_t t = 0; t < n; ++t) pattern[t] = Recipe::sine(k, static_cast<double>(t), n);
        r.b[k] = amount_of(pattern, x);
    }
    return r;
}

using Complex = std::complex<double>;

/// What libraries call the FFT: X[k] is the sum of x[t] * e^(-j * TURN * k * t / n). The length must be a power of
/// two. Solve the even places and the odd places apart, then combine the two halves with n additions. With
/// direction = +1 it undoes itself, up to the factor n.
inline std::vector<Complex> fourier(const std::vector<Complex>& x, int direction = -1) {
    const std::size_t n = x.size();
    if (n == 1) return x;
    std::vector<Complex> even, odd, out(n);
    for (std::size_t t = 0; t < n; t += 2) {
        even.push_back(x[t]);
        odd.push_back(x[t + 1]);
    }
    even = fourier(even, direction);
    odd = fourier(odd, direction);
    for (std::size_t k = 0; k < n / 2; ++k) {
        const Complex turned =
            std::polar(1.0, direction * TURN * static_cast<double>(k) / static_cast<double>(n)) * odd[k];
        out[k] = even[k] + turned;
        out[k + n / 2] = even[k] - turned;
    }
    return out;
}

/// combine(a, b) by way of the waves: transform both, multiply wave by wave, transform back.
inline List combine_with_waves(const List& a, const List& b) {
    const std::size_t length = a.size() + b.size() - 1;
    std::size_t n = 1;
    while (n < length) n *= 2;
    std::vector<Complex> A(n), B(n);
    std::copy(a.begin(), a.end(), A.begin());
    std::copy(b.begin(), b.end(), B.begin());
    A = fourier(A);
    B = fourier(B);
    for (std::size_t k = 0; k < n; ++k) A[k] *= B[k];
    A = fourier(A, +1);
    List c(length);
    for (std::size_t i = 0; i < length; ++i) c[i] = A[i].real() / static_cast<double>(n);
    return c;
}

/// The cosine transform (DCT): pattern k is a cosine with k HALF turns. The signal is the sum of weight k times
/// cosine_pattern(k, t, n) over all n patterns.
inline double cosine_pattern(std::size_t k, std::size_t t, std::size_t n) {
    return std::cos(TURN / 4 * static_cast<double>(k * (2 * t + 1)) / static_cast<double>(n));
}
inline List cosine_weights(const List& x, std::size_t count) {
    List w(count), pattern(x.size());
    for (std::size_t k = 0; k < count; ++k) {
        for (std::size_t t = 0; t < x.size(); ++t) pattern[t] = cosine_pattern(k, t, x.size());
        w[k] = amount_of(pattern, x);
    }
    return w;
}

inline double mean_square_error(const List& x, const List& y) {
    double sum = 0;
    for (std::size_t i = 0; i < x.size(); ++i) sum += (x[i] - y[i]) * (x[i] - y[i]);
    return sum / static_cast<double>(x.size());
}
/// Peak signal-to-noise ratio in decibels: how small the mean squared error is, compared with the largest value.
inline double psnr(double mse, double top = 255) { return 10 * std::log10(top * top / mse); }

// ---------------------------------------------------------------- loops

/// In every step the controller corrects the share `gain` of the gap that it sees. It sees the value from `delay`
/// steps ago. Before the start the value was `start` for a long time. With every = 3 it acts only in every third step.
inline List delayed_loop(double start, double target, double gain, int delay, int steps, int every = 1) {
    List x{start};
    for (int t = 0; t < steps; ++t) {
        const double seen = x[static_cast<std::size_t>(std::max(0, t - delay))];
        x.push_back(x.back() + (t % every == 0 ? gain * (target - seen) : 0));
    }
    return x;
}
/// The largest gain with which such a loop never overshoots (G. Ladas, Ch. G. Philos and Y. G. Sficas, "Sharp
/// conditions for the oscillation of delay difference equations", 1989), and the gain at which it stops settling (S. A.
/// Levin and R. M. May, "A note on difference-delay equations", 1976).
inline double calm_limit(int delay) {
    return std::pow(delay / (delay + 1.0), delay) / (delay + 1);
}  // d^d / (d+1)^(d+1), without huge numbers
inline double settle_limit(int delay) { return 2 * std::cos(TURN / 2 * delay / (2 * delay + 1)); }

/// Something takes `leak` away in every step. The controller answers with p * gap + i * (sum of all gaps so far).
inline List leaking_loop(double start, double target, double leak, double p, double i, int steps) {
    List x{start};
    double sum = 0;
    for (int t = 0; t < steps; ++t) {
        const double gap = target - x.back();
        sum += gap;
        x.push_back(x.back() + p * gap + i * sum - leak);
    }
    return x;
}

/// On at `up` or above, off at `down` or below. Between the two limits it stays as it is.
struct TwoLimits {
    double up = 0, down = 0;
    bool on = false;
    bool see(double x) { return on = x >= up || (on && x > down); }
};
/// How often the switch changes while it sees this signal. With up == down it is a simple threshold.
inline int flips(const List& x, double up, double down) {
    TwoLimits s{up, down};
    int n = 0;
    for (const double v : x) {
        const bool before = s.on;
        n += s.see(v) != before;
    }
    return n;
}

/// Additive increase, multiplicative decrease: every sender adds `plus` per step. If all together are now above the
/// capacity, the next step is a cut instead, and every sender keeps the share `keep`.
inline std::vector<List> share_a_line(List rates, double capacity, double plus, double keep, int steps) {
    std::vector<List> history{rates};
    for (int t = 0; t < steps; ++t) {
        const bool too_much = std::accumulate(rates.begin(), rates.end(), 0.0) > capacity;
        for (double& r : rates) r = too_much ? keep * r : r + plus;
        history.push_back(rates);
    }
    return history;
}

}  // namespace signals
