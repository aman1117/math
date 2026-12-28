#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "numerics/floats.hpp"
#include "review/problem.hpp"

namespace numerics {

using namespace lab;
using review::Problem;

inline Problem tiny_format(Random& rng) {
    double x = 0, part = 0;
    do {
        x = static_cast<double>(rng.randint(3, 139)) / 10;
        part = std::fmod(x / TINY.gap(x), 1.0);
    } while (part < 0.05 || part > 0.95 ||
             std::abs(part - 0.5) < 0.05);  // no numbers of the format itself, and no ties
    const double low = std::floor(x / TINY.gap(x)) * TINY.gap(x), high = low + TINY.gap(x);
    return {f("A number format has 3 exponent bits and 2 mantissa bits. Between two powers of two it has four numbers, "
              "for example 1, 1.25, 1.5, 1.75, then 2, 2.5, 3, 3.5, then 4, 5, 6, 7, then 8, "
              "10, 12, 14. Which number does it store for {:g}?",
              x),
            TINY.round(x), "",
            f("The neighbours are {:g} and {:g}.\n{:g} is {:.3g} away from {:g} and {:.3g} away from {:g}, so it "
              "becomes {:g}.",
              low, high, x, x - low, low, high - x, high, TINY.round(x))};
}

inline Problem gap_near(Random& rng) {
    const int k = static_cast<int>(rng.randint(4, 28));
    const i64 x = static_cast<i64>(std::ldexp(1.0, k) * rng.uniform(1.05, 1.95));
    const double gap = std::ldexp(1.0, k - 23);
    return {f("A `float` has 23 mantissa bits. How far apart are two neighbouring floats near {:,}?", x), gap, "",
            f("{:,} lies between 2^{} and 2^{}.\nThe gap there is 2^{} · 2^-23 = 2^{} = {:g}", x, k, k + 1, k, k - 23,
              gap)};
}

inline Problem exact_whole_numbers(Random& rng) {
    const int m = static_cast<int>(rng.randint(3, 52));
    return {f("A floating-point format has {} mantissa bits (plus the leading 1 that is not stored). Up to which "
              "number can it store EVERY whole number exactly?",
              m),
            std::ldexp(1.0, m + 1), "",
            f("With the leading 1 it has {} binary digits. Every whole number up to 2^{} = {:,.0f} fits.\nThe next odd "
              "number would need one digit more.",
              m + 1, m + 1, std::ldexp(1.0, m + 1))};
}

inline Problem cancellation_factor(Random& rng) {
    const double b = static_cast<double>(rng.randint(100, 9999)), d = static_cast<double>(rng.randint(1, 40)) / 10,
                 a = b + d;
    const double x = (a + b) / d;
    return {f("Two measured numbers, {:g} and {:g}, are each right to a relative error of 10^-6. How many times larger "
              "can the relative error of their difference be, at most?",
              a, b),
            x, "times",
            f("The errors can go in opposite directions: together up to ({:g} + {:g}) · 10^-6.\nDivided by the "
              "difference {:g}: the factor is ({:g} + {:g}) / {:g} = {}",
              a, b, d, a, b, d, x < 1000 ? f("{:.4g}", x) : f("{:,.0f}", x))};
}

inline Problem growth_steps(Random& rng) {
    const int digits = static_cast<int>(rng.randint(10, 17)), pct = static_cast<int>(rng.randint(1, 40)) * 5;
    const double g = 1 + pct / 100.0, x = digits * std::log(10.0) / std::log(g);
    return {
        f("Two copies of a training run start with a difference of 10^-{}. Every step makes the difference {}% larger. "
          "After about how many steps is it as large as 1?",
          digits, pct),
        std::round(x), "steps",
        f("10^-{} · {:g}^n = 1 means n · ln({:g}) = {} · ln(10).\nn = {:.4g} / {:.4g} = {:.4g}, so about {:.0f} steps",
          digits, g, g, digits, digits * std::log(10.0), std::log(g), x, x),
        0.05};  // 21 or 22 steps: both are right
}

inline Problem bug_or_chaos(Random& rng) {
    const auto version = rng.below(3);
    if (version == 0)
        return {
            "You run the same training program twice on the same machine, with the same seed and the same number of "
            "threads. The losses at step 500 are 21.32 and 21.35. What does that mean?",
            0,
            "",
            "The same bits go in and the same operations follow, so the same bits must come out. Something changed "
            "between the runs: uninitialised memory, a race between threads, or an order that "
            "depends on time.",
            0.02,
            {"A bug: something in the program depends on time or on uninitialised memory.",
             "Normal: rounding is random.", "Normal: training is chaotic.", "The loss function is wrong."}};
    if (version == 1)
        return {
            "You port a training program. Both versions start with the same weights and get the same data in the same "
            "order. At step 1 they print the same loss to 14 digits, but the losses of step 2 "
            "already differ in the third digit. What is the most likely reason?",
            0,
            "",
            "The loss of step 1 is calculated before the weights change, so it tests only the way from the data to the "
            "loss. And one step can't stretch a difference in the 15th digit up to the third "
            "one. So the weights were changed in a different way.",
            0.02,
            {"A bug in the gradient or in the update of the weights.", "None: training is chaotic, so this is normal.",
             "A bug in the loss function.", "A double has too few digits for training."}};
    return {
        "After a new compiler version, the first training steps print the same losses to 12 digits, but the loss at "
        "step 1,000 differs in the second digit. The average final loss over 5 seeds is the "
        "same. Is there a bug?",
        0,
        "",
        "The new compiler may round in other places. For example, it may calculate x · y + z with one rounding instead "
        "of two. So a last digit changes, and training magnifies this difference step by "
        "step. The first steps agree and the averages agree: nothing points to a bug.",
        0.02,
        {"No: tiny rounding differences grow during training, and the averages agree.",
         "Yes: a correct program always prints the same numbers.", "Yes: the new compiler is broken.",
         "It cannot be decided."}};
}

inline Problem softmax_far_away(Random& rng) {
    const int base = static_cast<int>(rng.randint(8, 40)) * 100, a = static_cast<int>(rng.randint(1, 4)),
              b = a + static_cast<int>(rng.randint(1, 4));
    const double total = 1 + std::exp(-a) + std::exp(-b), x = 1 / total;
    return {f("Three classes have the scores {}, {} and {}. The exponential of such a number is too large for a "
              "double. What probability does softmax give the best class?",
              base, base - a, base - b),
            x, "",
            f("Subtract the largest score from all of them: 0, -{}, -{}.\ne^0 + e^-{} + e^-{} = 1 + {:.3f} + {:.3f} = "
              "{:.3f}\n1 / {:.3f} = {:.3f}",
              a, b, a, b, std::exp(-a), std::exp(-b), total, total, x)};
}

inline Problem log_probability(Random& rng) {
    int n = 0, pct = 0;
    double x = 0;
    do {
        n = static_cast<int>(rng.randint(4, 20)) * 100;
        pct = static_cast<int>(rng.randint(1, 60));
        x = n * std::log(pct / 100.0);
    } while (x > -750);  // e^-745 is the smallest double
    return {f("A language model gives each of the {} tokens of a text the probability {}%. The probability of the "
              "whole text is too small for a double. What is its natural logarithm?",
              n, pct),
            x, "",
            f("A product becomes a sum of logarithms: {} · ln({:.2f}) = {} · ({:.4f}) = {:,.1f}", n, pct / 100.0, n,
              std::log(pct / 100.0), x)};
}

inline Problem not_a_number(Random& rng) {
    if (rng.below(2) == 0)
        return {"Which of these calculations gives \"not a number\" (NaN) in floating point?",
                0,
                "",
                "Infinity minus infinity can have any value, depending on how the two became infinite. The others have "
                "a clear answer: infinity, minus infinity, and 0 (e^-1000 is too small to store).",
                0.02,
                {"infinity − infinity", "1 / 0", "log(0)", "exp(−1000)"}};
    return {
        "A program stops the training with `if (loss > 100) break;`. The loss has become NaN. What happens?",
        0,
        "",
        "The comparisons <, > and == are false when a NaN takes part, even NaN == NaN. That gives a test: x != x is "
        "true only for NaN.",
        0.02,
        {"Nothing: NaN > 100 is false, so the training goes on.",
         "The loop stops, because NaN is larger than every number.", "The program crashes.", "NaN is treated as 0."}};
}

inline Problem int8_code(Random& rng) {
    const int top = static_cast<int>(rng.randint(2, 30));
    double w = 0, codes = 0;
    do {
        w = static_cast<double>(rng.randint(-top * 10 + 1, top * 10 - 1)) / 100;
        codes = w / (top / 10.0) * 127;
    } while (std::abs(std::abs(codes - std::trunc(codes)) - 0.5) < 0.05 || std::abs(codes) < 1);
    const double q = std::nearbyint(codes);
    return {f("The weights of a layer are stored in int8. Their largest absolute value is {:g}, and it becomes 127. "
              "Which whole number is stored for the weight {:g}?",
              top / 10.0, w),
            q, "",
            f("One step is {:g} / 127 = {:.5g}.\n{:g} / {:.5g} = {:.2f} steps, rounded to {:g}\n(Without the step: "
              "{:g} / {:g} · 127.)",
              top / 10.0, top / 1270.0, w, top / 1270.0, codes, q, w, top / 10.0),
            1e-6};  // a neighbouring whole number is wrong
}

inline Problem grid_error(Random& rng) {
    const bool four = rng.below(2) == 0;
    const double top = static_cast<double>(rng.randint(2, 60)) / 20;
    const double x = top / (four ? 14 : 254);
    return {f("A group of weights is stored in {} (whole numbers from -{} to {} times one step). The largest absolute "
              "weight is {:g}. How far can a stored weight be from the true one, at most?",
              four ? "4 bits" : "int8", four ? 7 : 127, four ? 7 : 127, top),
            x, "",
            f("The step is {:g} / {} = {:.4g}. Rounding is at most half a step off: {:.4g}", top, four ? 7 : 127, 2 * x,
              x)};
}

inline Problem model_memory(Random& rng) {
    const int billions = static_cast<int>(rng.randint(1, 40)) * 5, kind = static_cast<int>(rng.below(3));
    const char* const names[] = {"4 bits", "int8", "bf16"};
    const char* const sizes[] = {"4 bits are half a byte", "int8 has 1 byte", "bf16 has 2 bytes"};
    const double bytes[] = {0.5, 1, 2}, x = billions * bytes[kind];
    return {f("A model has {} billion weights, and each one is stored in {}. How many GB (10^9 bytes) is that?",
              billions, names[kind]),
            x, "GB", f("{}.\n{} · 10^9 · {:g} = {:g} GB", sizes[kind], billions, bytes[kind], x)};
}

inline Problem halvings(Random& rng) {
    const int width = static_cast<int>(rng.choice(std::vector<int>{1, 2, 5, 10, 60, 100, 1000})),
              k = static_cast<int>(rng.randint(2, 9));
    const double ratio = width * std::pow(10.0, k), n = std::ceil(std::log2(ratio));
    return {f("You look for the solution of an equation between 0 and {} by halving the interval. How many halvings "
              "until the interval is shorter than 10^-{}?",
              width, k),
            n, "",
            f("After n halvings the interval is {} / 2^n long.\n{} / 2^n < 10^-{} means 2^n > {:,.0f}, so n > "
              "log2({:,.0f}) = {:.2f}: {:g} halvings",
              width, width, k, ratio, ratio, std::log2(ratio), n),
            1e-6};
}

inline Problem newton_root(Random& rng) {
    int a = 0, guess = 0;
    do {
        a = static_cast<int>(rng.randint(2, 90));
        guess = static_cast<int>(rng.randint(1, 12));
    } while (guess * guess == a);
    const double x = (guess + a / static_cast<double>(guess)) / 2;
    return {f("You solve x² = {} with Newton's method and start with the guess {}. What is the next guess?", a, guess),
            x, "",
            f("f(x) = x² − {}, slope 2x.\n{} − ({} − {}) / {} = {:.4g}\n(The same as the average of {} and {}/{}.)", a,
              guess, guess * guess, a, 2 * guess, x, guess, a, guess)};
}

inline std::vector<review::Kind> problems() {
    return {{"numerics#floating-point-numbers", "tiny-format", tiny_format},
            {"numerics#floating-point-numbers", "gap-near", gap_near},
            {"numerics#floating-point-numbers", "exact-whole-numbers", exact_whole_numbers},
            {"numerics#rounding-errors-that-grow", "cancellation-factor", cancellation_factor},
            {"numerics#rounding-errors-that-grow", "growth-steps", growth_steps},
            {"numerics#rounding-errors-that-grow", "bug-or-chaos", bug_or_chaos},
            {"numerics#overflow-underflow-and-safe-formulas", "softmax-far-away", softmax_far_away},
            {"numerics#overflow-underflow-and-safe-formulas", "log-probability", log_probability},
            {"numerics#overflow-underflow-and-safe-formulas", "not-a-number", not_a_number},
            {"numerics#few-bits-quantisation", "int8-code", int8_code},
            {"numerics#few-bits-quantisation", "grid-error", grid_error},
            {"numerics#few-bits-quantisation", "model-memory", model_memory},
            {"numerics#solving-equations-by-search", "halvings", halvings},
            {"numerics#solving-equations-by-search", "newton-root", newton_root}};
}

}  // namespace numerics
