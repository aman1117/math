#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "review/problem.hpp"

namespace vectors {

using namespace lab;
using review::Problem;
using List = std::vector<int>;

/// For answers that are whole numbers: one off, or a forgotten bias, must count as wrong.
constexpr double EXACT = 0.001;
/// For answers that can be close to 0: rounded to two decimals they still count as right.
inline double two_decimals(double x) { return std::max(0.02, 0.0051 / std::abs(x)); }

inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }
/// -3 -> "−3", with a real minus sign.
inline std::string number(double x) { return (x < 0 ? "−" : "") + f("{:.4g}", std::abs(x)); }
/// (2, −1, 3)
inline std::string shown(const List& v) {
    std::vector<std::string> parts;
    for (const int x : v) parts.push_back(number(x));
    return "(" + join(parts, ", ") + ")";
}
inline int product(const List& a, const List& b) {
    int s = 0;
    for (std::size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
    return s;
}
/// "2 · 6 + 1 · 2", the way a dot product is written out.
inline std::string pairs(const List& a, const List& b) {
    std::string s;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const std::string factor = b[i] < 0 ? "(" + number(b[i]) + ")" : number(b[i]);
        s += (i == 0 ? (a[i] < 0 ? "−" : "") : a[i] < 0 ? " − " : " + ") + number(std::abs(a[i])) + " · " + factor;
    }
    return s;
}
/// Three numbers whose length is a whole number, in random order and with random signs.
inline List whole_length(Random& rng) {
    List v = rng.choice(std::vector<List>{{1, 2, 2},
                                          {2, 3, 6},
                                          {1, 4, 8},
                                          {4, 4, 7},
                                          {2, 6, 9},
                                          {6, 6, 7},
                                          {2, 4, 4},
                                          {3, 4, 12},
                                          {2, 5, 14},
                                          {2, 10, 11}});
    rng.shuffle(v);
    for (int& x : v) x *= rng.below(3) == 0 ? -1 : 1;
    return v;
}
inline double length(const List& v) { return std::sqrt(static_cast<double>(product(v, v))); }

inline Problem memory_left(Random& rng) {
    const int web_cpu = pick(rng, 1, 4), web_mem = pick(rng, 1, 6), cache_cpu = pick(rng, 1, 2),
              cache_mem = pick(rng, 2, 8) * 4, a = pick(rng, 2, 8), b = pick(rng, 2, 5);
    const int spare_cpu = pick(rng, 1, 9), spare_mem = pick(rng, 3, 40);
    const List machine = {a * web_cpu + b * cache_cpu + spare_cpu, a * web_mem + b * cache_mem + spare_mem};
    return {f("Free space and tasks are written as (CPUs, GiB). A machine has {} free. You place {} web tasks of {} "
              "and {} cache tasks of {}. How many GiB are left?",
              shown(machine), a, shown({web_cpu, web_mem}), b, shown({cache_cpu, cache_mem})),
            static_cast<double>(spare_mem), "GiB",
            f("Every entry is calculated on its own:\n{} − {} · {} − {} · {} = {}\nThe second entry is the memory: {} "
              "− {} − {} = {} GiB.",
              shown(machine), a, shown({web_cpu, web_mem}), b, shown({cache_cpu, cache_mem}),
              shown({spare_cpu, spare_mem}), machine[1], a * web_mem, b * cache_mem, spare_mem),
            EXACT};
}

inline Problem linear_combination(Random& rng) {
    const List a = {pick(rng, -5, 9), pick(rng, 1, 9), pick(rng, -5, 9)},
               b = {pick(rng, -5, 9), pick(rng, 1, 9), pick(rng, -5, 9)};
    const int c = pick(rng, 2, 6), d = pick(rng, 2, 6);
    const int x = c * a[1] - d * b[1];
    return {f("a = {} and b = {}. What is the second entry of {}a − {}b?", shown(a), shown(b), c, d),
            static_cast<double>(x), "",
            f("A linear combination is calculated entry by entry, so you only need the second entries:\n{} · {} − {} · "
              "{} = {}",
              c, a[1], d, b[1], number(x)),
            EXACT};
}

inline Problem joined_input(Random& rng) {
    const int h = pick(rng, 2, 9) * 8, x = pick(rng, 10, 60);
    return {f("An LSTM gate reads the concatenation [h; x]. The state h has {} entries, the input x has {}. The gate "
              "has {} outputs, and every output has one weight per entry of its input (no biases). How many weights "
              "does the gate have?",
              h, x, h),
            static_cast<double>(h) * (h + x), "weights",
            f("Concatenation writes one vector below the other, so the lengths of the lists add up: {} + {} = {} "
              "entries.\nEach of the {} outputs has {} weights: {} · {} = {:,}",
              h, x, h + x, h, h + x, h, h + x, h * (h + x)),
            EXACT};
}

inline Problem one_hot(Random& rng) {
    const int row = pick(rng, 2, 9), words = pick(rng, 3, 60) * 1000, size = 1 << pick(rng, 6, 10);
    return {
        f("A table has one row for each of {:,} words, with {:,} numbers per row. You multiply the one-hot vector of "
          "word {} by this table. What do you get?",
          words, size, row),
        0,
        "",
        f("The one-hot vector is a list of weights for the rows. All rows are multiplied by 0, except row {}, which is "
          "multiplied by 1.\nSo the program simply looks up the row. It has {:,} numbers: the embedding of the word.",
          row, size),
        0.02,
        {f("Row {} of the table: {:,} numbers.", row, size), f("Column {} of the table: {:,} numbers.", row, words),
         f("The sum of all rows: {:,} numbers.", size), f("The number {}.", row)}};
}

inline Problem arrow_length(Random& rng) {
    List v = whole_length(rng);
    const int k = pick(rng, 1, 6);
    for (int& x : v) x *= k;
    const List square = {v[0] * v[0], v[1] * v[1], v[2] * v[2]};
    return {f("How long is the vector {}?", shown(v)), length(v), "",
            f("Square every entry, add, take the root (Pythagoras):\n√({} + {} + {}) = √{} = {:.4g}", square[0],
              square[1], square[2], square[0] + square[1] + square[2], length(v)),
            EXACT};
}

inline Problem clip_the_gradient(Random& rng) {
    const List base = rng.choice(std::vector<List>{{3, 4}, {4, 3}, {5, 12}, {12, 5}, {8, 6}, {8, 15}});
    const int k = pick(rng, 2, 9), limit = pick(rng, 1, 5);
    const List g = {base[0] * k, base[1] * k};
    const double size = length(g), x = g[0] * limit / size;
    return {f("The gradient is {}. The program limits its length to {}: if it is longer, all entries are multiplied by "
              "the same number until the length is {}. What is the first entry afterwards?",
              shown(g), limit, limit),
            x, "",
            f("Length: √({} + {}) = {:.4g}, more than {}.\nMultiply every entry by {} / {:.4g}: the first one becomes "
              "{} · {} / {:.4g} = {:.4g}.\nThe direction has not changed.",
              g[0] * g[0], g[1] * g[1], size, limit, limit, size, g[0], limit, size, x)};
}

inline Problem three_sizes(Random& rng) {
    List v = {pick(rng, 1, 9), -pick(rng, 1, 9), pick(rng, 1, 9), -pick(rng, 10, 19)};
    const int total = v[0] - v[1] + v[2] - v[3], largest = -v[3];
    rng.shuffle(v);
    if (rng.below(2) == 0)
        return {f("After a training step, four weights have changed by {}. How much did the weights move in total (the "
                  "L1 norm)?",
                  shown(v)),
                static_cast<double>(total), "",
                f("Add the sizes, without the signs:\n{} + {} + {} + {} = {}", std::abs(v[0]), std::abs(v[1]),
                  std::abs(v[2]), std::abs(v[3]), total),
                EXACT};
    return {f("Two programs should give the same four numbers. The differences are {}. What is the maximum norm of "
              "this list (the largest difference)?",
              shown(v)),
            static_cast<double>(largest), "",
            f("The maximum norm is the largest entry without its sign: {}.\nIt promises that no single number is off "
              "by more than that.",
              largest),
            EXACT};
}

inline Problem many_small_entries(Random& rng) {
    const int root = pick(rng, 2, 40) * 100, thousandths = pick(rng, 1, 20);
    const double entry = thousandths / 1000.0, x = entry * root;
    return {f("A gradient has {:,} entries. Each one is about {:g} in size. How long is the gradient vector?",
              static_cast<i64>(root) * root, entry),
            x, "",
            f("n squares of the same size s give the length √(n · s²) = s · √n:\n{:g} · √{:,} = {:g} · {:,} = "
              "{:.4g}\nMany tiny entries can make a long vector.",
              entry, static_cast<i64>(root) * root, entry, root, x)};
}

inline Problem neuron_output(Random& rng) {
    const List w = {pick(rng, 1, 6), -pick(rng, 1, 5), pick(rng, 1, 6)},
               x = {pick(rng, 1, 9), pick(rng, 1, 9), pick(rng, 0, 9)};
    const int bias = pick(rng, 1, 12), s = product(w, x);
    return {f("A neuron has the weights {} and the bias {}. Its input is {}. What is the weighted sum plus the bias "
              "(before the activation function)?",
              shown(w), number(-bias), shown(x)),
            static_cast<double>(s - bias), "",
            f("Multiply in pairs and add: {} = {}\nAdd the bias: {} − {} = {}", pairs(w, x), number(s), number(s), bias,
              number(s - bias)),
            EXACT};
}

inline Problem best_machine(Random& rng) {
    List task = {pick(rng, 2, 3), 1};
    if (rng.below(2) == 0) std::swap(task[0], task[1]);
    const List a = {pick(rng, 6, 9), pick(rng, 3, 5)}, b = {a[1], a[0]};  // the same length, another direction
    const int one = product(task, a), two = product(task, b);
    return {f("A scheduler gives each machine a score: the dot product of what the task needs and what the machine has "
              "free. Both are written as (CPU, memory) in tenths of a machine. The task needs {}, machine A has {} "
              "free, machine B {}. "
              "What is the highest score?",
              shown(task), shown(a), shown(b)),
            static_cast<double>(std::max(one, two)), "",
            f("A: {} = {}\nB: {} = {}\nMachine {} wins. Both arrows are equally long, so the direction decides: its "
              "free space has the shape of the task.",
              pairs(task, a), one, pairs(task, b), two, one > two ? "A" : "B"),
            EXACT};
}

inline Problem distance_of_tips(Random& rng) {
    const int p = pick(rng, 3, 9), q = pick(rng, 3, 9), s = pick(rng, -p * q / 2, p * q / 2);
    const double x = std::sqrt(static_cast<double>(p * p + q * q - 2 * s));
    return {f("Two vectors have the lengths {} and {}. Their dot product is {}. How far apart are their tips?", p, q,
              number(s)),
            x, "",
            f("|a − b|² = |a|² + |b|² − 2 (a · b) = {} + {} − 2 · {} = {}\nThe root: {:.4g}", p * p, q * q,
              s < 0 ? "(" + number(s) + ")" : number(s), p * p + q * q - 2 * s, x)};
}

inline Problem cosine_of_two(Random& rng) {
    const List a = whole_length(rng);
    List b = whole_length(rng);
    while (b == a) b = whole_length(rng);
    if (product(a, b) == 0) b[0] = b[0] + (a[0] > 0 ? 1 : -1);  // orthogonal pairs are asked elsewhere
    const double x = product(a, b) / (length(a) * length(b));
    return {f("What is the cosine similarity of {} and {}?", shown(a), shown(b)), x, "",
            f("Dot product: {} = {}\nLengths: √{} = {:.4g} and √{} = {:.4g}\nCosine: {} / ({:.4g} · {:.4g}) = {}",
              pairs(a, b), number(product(a, b)), product(a, a), length(a), product(b, b), length(b),
              number(product(a, b)), length(a), length(b), number(x)),
            two_decimals(x)};
}

inline Problem unit_distance(Random& rng) {
    const int pct = pick(rng, -30, 98);
    const double c = pct / 100.0, x = std::sqrt(2 - 2 * c);
    return {f("Two text vectors are stored with length 1. Their cosine is {}. What is the distance between them?",
              number(c)),
            x, "",
            f("For vectors of length 1: distance² = 1 + 1 − 2 · cosine = 2 − 2 · {} = {:.4g}\nThe root: {:.4g}. A "
              "larger cosine always means a smaller distance, so both give the same ranking.",
              c < 0 ? "(" + number(c) + ")" : number(c), 2 - 2 * c, x),
            two_decimals(x)};
}

inline Problem pasted_text(Random& rng) {
    const int times = pick(rng, 2, 50);
    return {f("A search engine compares word counts. Somebody fills a page with {} copies of its old text, one after "
              "the other. What happens to its scores for your query?",
              times),
            0,
            "",
            f("All counts become {} times as large. So the dot product and the length of the page vector both grow {} "
              "times.\nThe cosine divides one by the other, and the factor cancels: only the direction counts.",
              times, times),
            0.02,
            {f("The dot product becomes {} times as large, the cosine stays the same.", times),
             f("Both become {} times as large.", times), "Both stay the same.",
             f("The dot product stays the same, the cosine becomes {} times as large.", times)}};
}

inline Problem part_along(Random& rng) {
    const List base = rng.choice(std::vector<List>{{3, 4}, {4, 3}, {5, 12}, {6, 8}, {8, 6}}),
               x = {pick(rng, 1, 15), pick(rng, 1, 15)};
    const double p = product(x, base) / length(base);
    return {f("How long is the part of x = {} that goes in the direction of a = {} (its shadow on the line of a)?",
              shown(x), shown(base)),
            p, "",
            f("Dot product: {} = {}\na has the length {:.4g}, not 1, so divide by it: {} / {:.4g} = {:.4g}",
              pairs(x, base), product(x, base), length(base), product(x, base), length(base), p)};
}

inline Problem closest_point(Random& rng) {
    const List a = rng.choice(std::vector<List>{{1, 2}, {2, 1}, {1, 1}, {1, 3}, {3, 1}, {3, 4}, {4, 3}}),
               x = {pick(rng, 2, 20), pick(rng, 2, 20)};
    const double factor = static_cast<double>(product(x, a)) / product(a, a), p = factor * a[0];
    return {f("A straight line goes through (0, 0) and {}. Which point of the line is closest to {}? Give its first "
              "coordinate.",
              shown(a), shown(x)),
            p, "",
            f("Factor: (x · a) / (a · a) = {} / {} = {:.4g}\nThe point is {:.4g} · {} = ({:.4g}, {:.4g}). The rest is "
              "at a right angle to the line.",
              product(x, a), product(a, a), factor, factor, shown(a), p, factor * a[1])};
}

inline Problem distance_from_border(Random& rng) {
    const List w = rng.choice(std::vector<List>{{3, 4}, {4, 3}, {6, 8}, {5, 12}, {8, 15}}),
               x = {pick(rng, 1, 9), pick(rng, 1, 9)};
    const int bias = -pick(rng, 1, 40);
    const int score = product(w, x) + bias == 0 ? 1 : product(w, x) + bias, b = score - product(w, x);
    const double d = score / length(w);
    return {
        f("A neuron has the weights {} and the bias {}. Its border is the line where the score is 0. How far is the "
          "point {} from the border? Use a minus sign if it lies on the negative side.",
          shown(w), number(b), shown(x)),
        d, "",
        f("Score: {} {} {} = {}\nOne step along the weights changes the score by their length {:.4g}, so divide: {} / "
          "{:.4g} = {}",
          pairs(w, x), b < 0 ? "−" : "+", std::abs(b), number(score), length(w), number(score), length(w), number(d)),
        two_decimals(d)};
}

inline Problem unusual_cosine(Random& rng) {
    const int root = 1 << pick(rng, 2, 6), pct = pick(rng, 5, 60), n = root * root;
    const double c = pct / 100.0, x = c * root;
    return {f("Your embeddings have {:,} entries. Two texts have the cosine {:g}. How many times the typical size for "
              "random arrows is that?",
              n, c),
            x, "times",
            f("The typical cosine of two random arrows is 1/√n = 1/{} = {:.4g}\n{:g} / {:.4g} = {:.4g}. {}", root,
              1.0 / root, c, 1.0 / root, x,
              x < 1   ? "Random arrows reach that all the time."
              : x < 2 ? "Random arrows reach that now and then."
              : x < 4 ? "That is rare for random arrows."
                      : "That is no coincidence.")};
}

inline Problem numbers_to_keep(Random& rng) {
    const int pct = pick(rng, 1, 15), n = pick(rng, 2, 50) * 1000;
    const double e = pct / 100.0, x = 1 / (2 * e * e), k = std::ceil(x - 1e-9);
    return {f("A random projection replaces vectors of {:,} numbers by k numbers. Distances should have a typical "
              "error of at most {}%. How large must k be at least?",
              n, pct),
            k, "",
            f("The typical error is 1/√(2k), so 2k = 1/{:g}² and k = 1/(2 · {:g}²) = {:.4g}. Keep at least {:,} "
              "numbers.\nThe {:,} numbers of the original vectors play no role.",
              e, e, x, static_cast<i64>(k), n),
            0.05};  // so that the number before rounding up counts as right, too
}

inline Problem different_bits(Random& rng) {
    const int bits = 32 << pick(rng, 0, 4), angle = pick(rng, 1, 30) * 6;
    const double x = bits * angle / 180.0;
    return {f("For each of {} random arrows you keep one bit: is the dot product with your vector positive? Two "
              "vectors are {}° apart. In how many bits do you expect them to differ?",
              bits, angle),
            x, "bits",
            f("A random line through zero separates the two arrows in {} of 180 degrees: {} / 180 = {:.4g} of all "
              "cases.\n{} · {:.4g} = {:.4g} bits",
              angle, angle, angle / 180.0, bits, angle / 180.0, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"vectors#vectors", "memory-left", memory_left},
            {"vectors#vectors", "linear-combination", linear_combination},
            {"vectors#vectors", "joined-input", joined_input},
            {"vectors#vectors", "one-hot", one_hot},
            {"vectors#length-and-distance", "arrow-length", arrow_length},
            {"vectors#length-and-distance", "clip-the-gradient", clip_the_gradient},
            {"vectors#length-and-distance", "three-sizes", three_sizes},
            {"vectors#length-and-distance", "many-small-entries", many_small_entries},
            {"vectors#the-dot-product", "neuron-output", neuron_output},
            {"vectors#the-dot-product", "best-machine", best_machine},
            {"vectors#the-dot-product", "distance-of-tips", distance_of_tips},
            {"vectors#angles-and-cosine-similarity", "cosine-of-two", cosine_of_two},
            {"vectors#angles-and-cosine-similarity", "unit-distance", unit_distance},
            {"vectors#angles-and-cosine-similarity", "pasted-text", pasted_text},
            {"vectors#projection", "part-along", part_along},
            {"vectors#projection", "closest-point", closest_point},
            {"vectors#projection", "distance-from-border", distance_from_border},
            {"vectors#high-dimensions", "unusual-cosine", unusual_cosine},
            {"vectors#high-dimensions", "numbers-to-keep", numbers_to_keep},
            {"vectors#high-dimensions", "different-bits", different_bits}};
}

}  // namespace vectors
