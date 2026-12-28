/// Check any expression by its shapes, one operation at a time, before you run the real code.
///
///     ./run matrices/shapes                                 attention, line by line
///     ./run matrices/shapes "(B, T, C) @ (C, 3C)"           a line of your own
///     ./run matrices/shapes "(N, D) - (N,)"                 a line with a mistake: it suggests a repair
///     ./run matrices/shapes "(B, T, C) @ (C, 4C)" --sizes "B=16 T=32 C=64"
///
/// It knows @ + - * / , "x^T" (swap the last two axes), "x.swap(1, 2)" and "x -> (new shape)" for a
/// reshape. Sizes can be names, products and quotients: 3C, nh*hs, C/nh.
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "matrices/shape_rules.hpp"

using namespace lab;
using namespace shape_rules;

namespace {

using Numbers = std::map<std::string, i64>;

/// "B=16 T=32" -> {B: 16, T: 32}
Numbers read_numbers(const std::string& text) {
    Numbers out;
    for (const std::string& part : split(replace_all(text, ",", " "))) {
        const auto sides = split(part, "=");
        if (sides.size() != 2 || sides[1].empty() || sides[1].find_first_not_of("0123456789") != std::string::npos ||
            sides[1].size() > 9 || std::stoll(sides[1]) == 0)
            throw std::invalid_argument(
                "--sizes needs a list of sizes from 1 to 999,999,999 such as \"B=16 T=32\", got: " + part);
        out[sides[0]] = std::stoll(sides[1]);
    }
    return out;
}

/// Small changes that make a step fit. The usual mistakes are a missing transpose, the wrong order,
/// and a forgotten axis of size 1.
std::vector<std::string> repairs(const Step& s) {
    std::vector<std::string> out;
    const auto offer = [&](const std::string& text, const Verdict& v) {
        if (v.fits) out.push_back(text + " = " + show(v.shape));
    };
    if (s.op == '@') {
        const Verdict a = swap_axes(s.a, -1, -2), b = swap_axes(s.b, -1, -2);
        if (b.fits) offer(show(s.a) + " @ " + show(s.b) + "^T", product(s.a, b.shape));
        if (a.fits) offer(show(s.a) + "^T @ " + show(s.b), product(a.shape, s.b));
        if (a.fits && b.fits) offer(show(s.a) + "^T @ " + show(s.b) + "^T", product(a.shape, b.shape));
        offer(show(s.b) + " @ " + show(s.a), product(s.b, s.a));
    } else if (s.op != 'r' && s.op != 's' && s.b.size() < s.a.size()) {
        for (std::size_t at = 0; at <= s.b.size(); ++at) {
            Sizes b = s.b;
            b.insert(b.begin() + static_cast<std::ptrdiff_t>(at), Size());
            offer(f("{} {} {}", show(s.a), s.op, show(b)), broadcast(s.a, b));
        }
    }
    return out;
}

/// "(16, 32, 192), that is 98,304 values, computed with 6,291,456 multiplications"
std::string in_numbers(const Step& s, const Numbers& numbers) {
    Sizes shape;
    double work = static_cast<double>(value(s.a.empty() ? Size() : s.a.back(), numbers));
    for (const Size& x : s.result.shape) {
        shape.push_back(Size(value(x, numbers)));
        work *= static_cast<double>(shape.back().top);
    }
    if (work > 9e18) throw std::invalid_argument("these sizes are too large to count the values");
    const Size values = count(shape);
    std::string out = f("{}, that is {:,} values", show(shape), values.top);
    if (s.op == '@')
        out += f(", computed with {:,} multiplications",
                 values.top * value(s.a.back(), numbers));  // each value adds up one product per inner index
    return out;
}

void explain(const Step& s, const Numbers& numbers) {
    print("  {}", bold(s.text));
    if (!s.result.fits) {
        print("      {}: {}", red("does not fit"), s.result.why);
        for (const std::string& r : repairs(s)) print("      this would fit:  {}", r);
        return;
    }
    print("      {}: {}", green("fits"), s.result.why);
    print("      = {}", bold(show(s.result.shape)));
    if (!numbers.empty()) print("      in numbers: {}", in_numbers(s, numbers));
}

void run(const std::string& text, const Numbers& numbers) {
    const auto steps = Reader::run(text);
    if (steps.empty()) print("  {} is a shape. Combine two of them with @ or +.", text);
    for (const Step& s : steps) explain(s, numbers);
}

/// The attention layer of the ml repo (transformer, section 4), one operation per line.
void tour(const Numbers& numbers) {
    const std::vector<std::pair<std::string, std::string>> lines = {
        {"One matrix makes the queries, keys and values of all heads: x @ W_qkv.", "(B, T, C) @ (C, 3C)"},
        {"The queries are the first C numbers of each token. Cut them into nh pieces.",
         "(B, T, C) -> (B, T, nh, C/nh)"},
        {"Every head shall see all tokens, so the axes of heads and tokens change places.",
         "(B, T, nh, C/nh).swap(1, 2)"},
        {"Each query against each key: q @ kᵀ.", "(B, nh, T, C/nh) @ (B, nh, T, C/nh)^T"},
        {"The causal mask is one table for all heads and all texts.", "(B, nh, T, T) + (T, T)"},
        {"After the softmax: mix the values with these weights.", "(B, nh, T, T) @ (B, nh, T, C/nh)"},
        {"Put the heads side by side again.", "(B, nh, T, C/nh).swap(1, 2) -> (B, T, C)"},
        {"The last matrix W_o mixes the results of the heads.", "(B, T, C) @ (C, C)"}};
    print("Attention, checked by its shapes. B texts, T tokens each, C numbers per token, nh heads.\n");
    for (std::size_t i = 0; i < lines.size(); ++i) {
        print("{}. {}", i + 1, lines[i].first);
        run(lines[i].second, numbers);
        print();
    }
    pause("[Enter] three lines with a mistake ");
    print("Three lines with a mistake. Say what is wrong before you read the answer.\n");
    for (const char* text : {"(B, nh, T, hs) @ (B, nh, T, hs)", "(N, D) - (N,)", "(B, T, C) -> (B, T, nh, C)"}) {
        pause(f("  {}   [Enter] ", text));
        run(text, {});
        print();
    }
    print("Now try a line from your own code:  ./run matrices/shapes \"(N, D) @ (D, K) + (K,)\"");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Check an expression by its shapes: \"(B, T, C) @ (C, 3C) + (3C,)\".");
    const std::string sizes = args.str("--sizes", "", "numbers for the names, for example \"B=16 T=32 C=64\"");
    const std::vector<std::string> lines =
        args.positional("expression ...", "what to check (default: the attention layer)");
    args.done();
    try {
        const Numbers numbers = read_numbers(sizes);
        if (lines.empty()) tour(numbers);
        for (const std::string& line : lines) run(line, numbers);
    } catch (const std::exception& e) {
        eprint("{}", e.what());
        return 2;
    }
}
