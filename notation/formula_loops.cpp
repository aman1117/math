/// Formula -> sentence -> loop. Choose a formula of the two repos and see it three times: as maths,
/// as a sentence you can say, and as C++. Then its loop runs and prints every round.
///
///     ./run notation/formula_loops                                     (the first example, and the list)
///     ./run notation/formula_loops --formula softmax --values 2 1 0
///     ./run notation/formula_loops --formula lag --values 4 4 4
///     ./run notation/formula_loops --formula masked --values 4 6 0.3 0.1 0.2 --weights 0 0 1 1 1
///
/// Change one number, say what you expect, and run it again.
#include <algorithm>
#include <cmath>
#include <limits>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

using Numbers = std::vector<double>;

struct Formula {
    std::string name, where, maths, say;
    std::vector<std::string> code;
    std::string values_are, weights_are;  // what --values and --weights mean here
    Numbers values, weights;              // the defaults
    void (*run)(const Numbers& v, const Numbers& w);
};

std::string num(double x) { return std::isinf(x) ? (x < 0 ? "−∞" : "∞") : replace_all(f("{:.5g}", x), "-", "−"); }

/// One line of the trace, in columns.
void row(const std::vector<std::string>& cells) {
    std::string line = "   ";
    for (const std::string& c : cells) line += " " + rjust(c, 13);
    print("{}", line);
}
void result(const std::string& text) { print("\n    {}", bold(green(text))); }

const std::vector<Formula>& formulas() {
    static const std::vector<Formula> all = {
        {"lag",
         "system-design/messaging, section 7",
         "Σ_c max(0, λ·n_c − μ)",
         "the sum over all consumers c of the larger of zero and lambda times n c minus mu",
         {"double growth = 0;", "for (double n : partitions) growth += std::max(0.0, lambda * n - mu);"},
         "n_c: how many partitions each consumer c owns. Each partition brings λ = 1000 messages per second, a "
         "consumer can process μ = 2500.",
         "",
         {3, 3, 2, 2, 2},
         {},
         [](const Numbers& v, const Numbers&) {
             double growth = 0, spare = 0;
             row({"consumer c", "n_c", "λ·n_c − μ", "added", "growth so far"});
             for (std::size_t c = 0; c < v.size(); ++c) {
                 const double extra = 1000 * v[c] - 2500;
                 growth += std::max(0.0, extra);
                 spare += extra;
                 row({num(static_cast<double>(c + 1)), num(v[c]), num(extra), num(std::max(0.0, extra)), num(growth)});
             }
             result(f("the backlog grows by {} messages per second", num(growth)));
             if (spare == growth) return print("    No consumer has time to spare, so here the max changes nothing.");
             print("    Without the max the sum would be {}. The max stands inside of the Σ, so every", num(spare));
             print("    consumer is cut at 0 before the adding: a consumer with time to spare can't help the others.");
         }},
        {"mean",
         "ml/evals, section 6",
         "s̄ = (1/n) · Σᵢ sᵢ",
         "s bar equals one over n, times the sum of all s i",
         {"double sum = 0;", "for (double s : scores) sum += s;",
          "double mean = sum / n;      // not 1 / n * sum: for whole numbers 1 / n is 0 in C++"},
         "sᵢ: the score of question i (1 = right, 0 = wrong).",
         "",
         {1, 0, 1, 1},
         {},
         [](const Numbers& v, const Numbers&) {
             double sum = 0;
             row({"i", "sᵢ", "sum so far"});
             for (std::size_t i = 0; i < v.size(); ++i) {
                 sum += v[i];
                 row({num(static_cast<double>(i + 1)), num(v[i]), num(sum)});
             }
             result(f("mean = {} / {} = {}", num(sum), v.size(), num(sum / static_cast<double>(v.size()))));
         }},
        {"masked",
         "ml/finetuning, loss masking",
         "L = Σ_t m_t·ℓ_t / Σ_t m_t",
         "L equals the sum of m t times l t over all t, divided by the sum of all m t",
         {"double top = 0, bottom = 0;", "for (int t = 0; t < n; ++t) top += m[t] * loss[t], bottom += m[t];",
          "double L = top / bottom;"},
         "ℓ_t: the loss of character t.",
         "m_t: 1 if character t counts, 0 if not.",
         {4, 6, 0.3, 0.1, 0.2},
         {0, 0, 1, 1, 1},
         [](const Numbers& v, const Numbers& w) {
             double top = 0, bottom = 0;
             row({"t", "ℓ_t", "m_t", "m_t·ℓ_t", "top so far", "bottom so far"});
             for (std::size_t t = 0; t < v.size(); ++t) {
                 top += w[t] * v[t];
                 bottom += w[t];
                 row({num(static_cast<double>(t + 1)), num(v[t]), num(w[t]), num(w[t] * v[t]), num(top), num(bottom)});
             }
             result(f("L = {} / {} = {}", num(top), num(bottom), num(top / bottom)));
         }},
        {"chain",
         "system-design/estimation, section 10.2",
         "A = Πᵢ aᵢ",
         "A equals the product of all a i",
         {"double up = 1;             // a product starts at 1", "for (double a : services) up *= a;"},
         "aᵢ: the share of the time that service i is up.",
         "",
         {0.999, 0.999, 0.99, 0.9999},
         {},
         [](const Numbers& v, const Numbers&) {
             double up = 1;
             row({"i", "aᵢ", "up so far", "down so far"});
             for (std::size_t i = 0; i < v.size(); ++i) {
                 up *= v[i];
                 row({num(static_cast<double>(i + 1)), num(v[i]), num(up), num(1 - up)});
             }
             result(f("the chain is up {:.3f}% of the time", up * 100));
         }},
        {"zipf",
         "system-design/caching, section 1",
         "H = Σ i^(−α)  for i = 1 … N",
         "H equals the sum of i to the minus alpha, for i from 1 to N",
         {"double H = 0;",
          "for (int i = 1; i <= N; ++i) H += std::pow(i, -alpha);      // here i itself is used, so it starts at 1"},
         "N and α: how many keys, and how fast their popularity falls.",
         "",
         {3, 1},
         {},
         [](const Numbers& v, const Numbers&) {
             const int N = static_cast<int>(v[0]);
             double H = 0;
             row({"i", "i^(−α)", "H so far"});
             for (int i = 1; i <= N; ++i) {
                 const double term = std::pow(i, -v[1]);
                 H += term;
                 if (i <= 10 || i == N)
                     row({num(i), num(term), num(H)});
                 else if (i == 11)
                     row({"...", "...", "..."});
             }
             result(f("H = {}; the most popular key gets 1 / H = {:.1f}% of the requests", num(H), 100 / H));
         }},
        {"norms",
         "system-design/probabilistic, section 6",
         "‖f‖₁ = Σ_x |f(x)|,  ‖f‖₂ = √( Σ_x f(x)² )",
         "the one norm of f is the sum of all sizes; the two norm of f is the root of the sum of all squares",
         {"double one = 0, squares = 0;", "for (double c : counts) one += std::abs(c), squares += c * c;",
          "double two = std::sqrt(squares);"},
         "f(x): how often item x was seen.",
         "",
         {3, 4},
         {},
         [](const Numbers& v, const Numbers&) {
             double one = 0, squares = 0;
             row({"x", "f(x)", "f(x)²", "sum of sizes", "of squares"});
             for (std::size_t i = 0; i < v.size(); ++i) {
                 one += std::abs(v[i]);
                 squares += v[i] * v[i];
                 row({num(static_cast<double>(i + 1)), num(v[i]), num(v[i] * v[i]), num(one), num(squares)});
             }
             result(f("‖f‖₁ = {}, ‖f‖₂ = √{} = {}", num(one), num(squares), num(std::sqrt(squares))));
         }},
        {"softmax",
         "ml/mlp, section 5",
         "p_k = e^(z_k) / Σⱼ e^(zⱼ)",
         "p k equals e to the z k, divided by the sum of e to the z j over all j",
         {"double total = 0;",
          "for (double s : z) total += std::exp(s);                       // j runs over all classes",
          "for (int k = 0; k < n; ++k) p[k] = std::exp(z[k]) / total;      // one answer for every k"},
         "z_k: the score of class k.",
         "",
         {2, 1, 0},
         {},
         [](const Numbers& v, const Numbers&) {
             double total = 0, best = -std::numeric_limits<double>::infinity();
             std::size_t where = 0;
             for (const double z : v) total += std::exp(z);
             row({"k", "z_k", "e^(z_k)", "p_k"});
             for (std::size_t k = 0; k < v.size(); ++k) {
                 if (v[k] > best) {
                     best = v[k];
                     where = k + 1;
                 }
                 row({num(static_cast<double>(k + 1)), num(v[k]), num(std::exp(v[k])), num(std::exp(v[k]) / total)});
             }
             row({"sum", "", num(total), "1"});
             result(f("argmax = {}: the class with the largest score also has the largest probability", where));
         }},
        {"chi2",
         "system-design/observability, section 16",
         "χ² = Σᵢ (Oᵢ − Eᵢ)² / Eᵢ",
         "chi squared equals the sum over i of O i minus E i, squared, divided by E i",
         {"double x = 0;", "for (int i = 0; i < n; ++i) x += (O[i] - E[i]) * (O[i] - E[i]) / E[i];"},
         "Oᵢ: the observed counts. The expected counts Eᵢ are all equal to their average.",
         "",
         {12, 8, 9, 11},
         {},
         [](const Numbers& v, const Numbers&) {
             double sum = 0, x = 0;
             for (const double o : v) sum += o;
             const double E = sum / static_cast<double>(v.size());
             row({"i", "Oᵢ", "Eᵢ", "(Oᵢ−Eᵢ)²/Eᵢ", "χ² so far"});
             for (std::size_t i = 0; i < v.size(); ++i) {
                 x += (v[i] - E) * (v[i] - E) / E;
                 row({num(static_cast<double>(i + 1)), num(v[i]), num(E), num((v[i] - E) * (v[i] - E) / E), num(x)});
             }
             result(f("χ² = {}", num(x)));
         }},
        {"peak",
         "ml/distributed, section 5",
         "peak = max_t Σ_{i ≤ t} Δᵢ",
         "the peak is the max over t of the sum of all delta i with i up to t",
         {"double now = 0, peak = 0;      // 0 is right here: before the first step nothing is in use",
          "for (double d : changes) now += d, peak = std::max(peak, now);      // two loops in one"},
         "Δᵢ: how much memory step i takes (+) or gives back (−).",
         "",
         {40, 30, -50, 60, -80},
         {},
         [](const Numbers& v, const Numbers&) {
             double now = 0, peak = 0;
             row({"t", "Δ_t", "in use now", "peak so far"});
             for (std::size_t t = 0; t < v.size(); ++t) {
                 now += v[t];
                 peak = std::max(peak, now);
                 row({num(static_cast<double>(t + 1)), num(v[t]), num(now), num(peak)});
             }
             result(f("peak = {}", num(peak)));
         }},
        {"bm25",
         "ml/rag, section 5",
         "score = Σ_{t ∈ q} idf(t) · tf(t)·(k₁ + 1) / (tf(t) + k₁·(1 − b + b·|d|/avgdl))",
         "the sum over all words t of the query of idf of t, times a fraction: tf of t times k one plus one, over tf "
         "of t plus k one times one minus b plus b times the length of d over the average length",
         {"double score = 0;", "for (const auto& t : query)",
          "    score += idf(t) * tf(t, d) * (k1 + 1) / (tf(t, d) + k1 * (1 - b + b * length(d) / average));"},
         "tf(t): how often word t of the query occurs in the text. The text has the average length, so the last "
         "bracket is 1, and k₁ = 1.2.",
         "idf(t): how much word t is worth. Rare words are worth more.",
         {3, 0},
         {2, 1},
         [](const Numbers& v, const Numbers& w) {
             double score = 0;
             row({"word t", "idf(t)", "tf(t)", "added", "score so far"});
             for (std::size_t t = 0; t < v.size(); ++t) {
                 const double term = w[t] * v[t] * 2.2 / (v[t] + 1.2);
                 score += term;
                 row({num(static_cast<double>(t + 1)), num(w[t]), num(v[t]), num(term), num(score)});
             }
             result(f("score = {}", num(score)));
         }}};
    return all;
}

/// Why the formula says nothing about these numbers: a service that is up 150% of the time, an average of nothing.
/// Empty if they are fine.
std::string objection(const std::string& name, const Numbers& v, const Numbers& w) {
    const auto outside = [](const Numbers& x, double lo, double hi) {
        return std::any_of(x.begin(), x.end(), [&](double e) { return !(e >= lo && e <= hi); });
    };
    const auto all_zero = [](const Numbers& x) {
        return std::all_of(x.begin(), x.end(), [](double e) { return e == 0; });
    };
    const double most = 1e9;
    if (outside(v, -most, most) || outside(w, -most, most)) return "every number must lie between -10^9 and 10^9";
    if (name == "lag" && outside(v, 0, most)) return "a consumer owns 0 or more partitions";
    if (name == "masked" && (outside(w, 0, most) || all_zero(w)))
        return "the weights must be 0 or more, and one of them above 0: if nothing counts, L would be 0 / 0";
    if (name == "chain" && outside(v, 0, 1)) return "a share of the time lies between 0 and 1";
    if (name == "zipf" && (v.size() != 2 || outside({v[0]}, 1, 1e7) || outside({v[1]}, 0, 10)))
        return "--values needs two numbers: N (1 to 10 million) and alpha (0 to 10)";
    if (name == "softmax" && outside(v, -700, 700))
        return "e^710 is too large for a double. Subtract the largest score from all scores first: the shares stay the "
               "same";
    if (name == "chi2" && (outside(v, 0, most) || all_zero(v)))
        return "counts are 0 or more, and one of them is above 0";
    if (name == "bm25" && outside(v, 0, most)) return "a word occurs 0 or more times in a text";
    return "";
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> names;
    for (const Formula& x : formulas()) names.push_back(x.name);
    Args args(argc, argv, "A formula as maths, as a sentence, as C++, and as a loop that runs.");
    const std::string name = args.choice("--formula", "lag", names, "which formula");
    const Formula& it =
        *std::find_if(formulas().begin(), formulas().end(), [&](const Formula& x) { return x.name == name; });
    const Numbers values = args.reals("--values", it.values, "the numbers in the formula");
    const Numbers weights = args.reals("--weights", it.weights, "a second list of the same length (masked, bm25)");
    args.done();
    if (values.empty() || weights.size() != (it.weights.empty() ? 0 : values.size())) {
        eprint("--formula {} needs {}", name,
               it.weights.empty() ? "--values with at least one number, and no --weights"
                                  : "--values and --weights with the same length");
        return 2;
    }
    if (const std::string why = objection(name, values, weights); !why.empty()) {
        eprint("--formula {}: {}", name, why);
        return 2;
    }

    print("{}   {}\n", bold(it.name), dim("(" + it.where + ")"));
    print("  maths    {}", yellow(it.maths));
    const auto sentence = wrap("\"" + it.say + "\"", 84);
    for (std::size_t i = 0; i < sentence.size(); ++i) print("  {:<8} {}", i ? "" : "say", sentence[i]);
    for (std::size_t i = 0; i < it.code.size(); ++i) print("  {:<8} {}", i ? "" : "C++", cyan(it.code[i]));
    print();
    const auto list = [](const std::string& option, const Numbers& v, const std::string& meaning) {
        std::vector<std::string> s;
        for (const double x : v) s.push_back(num(x));
        print("  {:<10} {}", option, join(s, ", "));
        for (const std::string& line : wrap(meaning, 84)) print("  {:<10} {}", "", dim(line));
    };
    list("--values", values, it.values_are);
    if (!weights.empty()) list("--weights", weights, it.weights_are);
    print();
    it.run(values, weights);
    print("\nOther formulas: --formula {}", join(names, ", "));
}
