#pragma once
/// @file
/// The shape rules of matrices/README.md as code: what comes out of "(B, T, C) @ (C, 3C)", and why.
///
/// A size can be a number or a name: 12, T, 3C, C/nh, nh*hs. Two named sizes count as equal only if
/// they are built from the same names. So this check also finds mistakes that a test run would miss
/// because T and C happen to have the same value.

#include <algorithm>
#include <cctype>
#include <map>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "common/fmt.hpp"

namespace shape_rules {

using namespace lab;

/// One size of a shape: a number times some names. C/nh is stored as 1/1 · C¹ · nh⁻¹.
struct Size {
    i64 top = 1, bottom = 1;           // the number, as a fraction in lowest terms
    std::map<std::string, int> names;  // name -> power, never 0

    Size() = default;
    explicit Size(i64 n) : top(n) {}
    explicit Size(const std::string& name) : names{{name, 1}} {}
    friend bool operator==(const Size&, const Size&) = default;
};

/// a · b, or a / b with power -1.
inline Size times(Size a, const Size& b, int power = 1) {
    a.top *= power > 0 ? b.top : b.bottom;
    a.bottom *= power > 0 ? b.bottom : b.top;
    const i64 common = std::gcd(a.top, a.bottom);
    if (common > 1) {
        a.top /= common;
        a.bottom /= common;
    }
    for (const auto& [name, p] : b.names)
        if ((a.names[name] += power * p) == 0) a.names.erase(name);
    return a;
}

inline std::string show(const Size& s) {
    std::string above, below;
    for (const auto& [name, p] : s.names)
        for (int k = 0; k < std::abs(p); ++k) {
            std::string& side = p > 0 ? above : below;
            side += (side.empty() ? "" : "·") + name;
        }
    if (s.top != 1 || above.empty()) above = std::to_string(s.top) + above;
    if (s.bottom != 1) below = std::to_string(s.bottom) + below;
    return below.empty() ? above : above + "/" + below;
}

using Sizes = std::vector<Size>;

inline std::string show(const Sizes& s) {
    std::string out;
    for (const Size& x : s) out += (out.empty() ? "" : ", ") + show(x);
    return "(" + out + (s.size() == 1 ? ",)" : ")");
}

/// How many numbers an array with this shape holds.
inline Size count(const Sizes& s) {
    Size n;
    for (const Size& x : s) n = times(n, x);
    return n;
}

/// What a rule says about one operation.
struct Verdict {
    bool fits = false;
    Sizes shape;      // of the result
    std::string why;  // the reason, in words
};

/// The rule for + - * / : write both shapes aligned at the right. Two sizes fit if they are equal, or
/// if one of them is 1 or missing; that array is then repeated.
inline Verdict broadcast(const Sizes& a, const Sizes& b) {
    const Size one;
    const std::size_t axes = std::max(a.size(), b.size());
    Sizes out(axes);
    std::string repeated;
    for (std::size_t i = 0; i < axes; ++i) {  // i counts from the right
        const Size x = i < a.size() ? a[a.size() - 1 - i] : one, y = i < b.size() ? b[b.size() - 1 - i] : one;
        if (x != y && x != one && y != one)
            return {
                false,
                {},
                f("counted from the right, axis {} is {} on one side and {} on the other", i + 1, show(x), show(y))};
        out[axes - 1 - i] = x == one ? y : x;
        if (x != y) repeated = show(x == one ? y : x) + (repeated.empty() ? "" : ", ") + repeated;
    }
    return {true, out, repeated.empty() ? "all sizes are equal" : "repeated along: " + repeated};
}

/// The rule for @ : the last two axes are the matrices, and their inner sizes must be equal. All
/// axes before them are a stack of matrices and follow the rule for +.
/// As in common/nd.hpp, a 1-D left operand is a row and a 1-D right operand a column.
inline Verdict product(Sizes a, Sizes b) {
    const bool row = a.size() == 1, column = b.size() == 1;
    if (row) a.insert(a.begin(), Size());
    if (column) b.push_back(Size());
    if (a.size() < 2 || b.size() < 2) return {false, {}, "a single number is not a matrix"};
    const Size n = a[a.size() - 2], inner = a.back(), inner_b = b[b.size() - 2], m = b.back();
    if (inner != inner_b) return {false, {}, f("the inner sizes are {} and {}", show(inner), show(inner_b))};
    const Verdict stack = broadcast(Sizes(a.begin(), a.end() - 2), Sizes(b.begin(), b.end() - 2));
    if (!stack.fits) return {false, {}, "the stacks do not fit: " + stack.why};
    Sizes out = stack.shape;
    if (!row) out.push_back(n);
    if (!column) out.push_back(m);
    return {true, out,
            f("the inner sizes are both {}, and they disappear", show(inner)) +
                (stack.shape.empty() ? "" : f("; the stack is {}", show(stack.shape)))};
}

/// A new shape for the same numbers: how many there are must not change.
inline Verdict reshape(const Sizes& a, const Sizes& to) {
    const Size before = count(a), after = count(to);
    if (before != after) return {false, {}, f("{} numbers cannot fill {} places", show(before), show(after))};
    return {true, to, f("{} numbers before and after", show(before))};
}

/// Two axes change places. Negative numbers count from the end: (-1, -2) transposes every matrix of
/// a stack.
inline Verdict swap_axes(Sizes a, int i, int j) {
    const int axes = static_cast<int>(a.size());
    if (i < 0) i += axes;
    if (j < 0) j += axes;
    if (std::min(i, j) < 0 || std::max(i, j) >= axes)
        return {false, {}, f("a shape with {} axes does not have both of these axes", axes)};
    std::swap(a[static_cast<std::size_t>(i)], a[static_cast<std::size_t>(j)]);
    return {true, a, f("axes {} and {} change places (counted from 0)", std::min(i, j), std::max(i, j))};
}

/// One operation of an expression, with its result.
struct Step {
    std::string text;  // "(B, T, C) @ (C, 3C)"
    Sizes a, b;        // b is empty for an operation with one operand
    char op = 0;       // '@', '+', '-', '*', '/', 'r' for a reshape, 's' for swapped axes
    Verdict result;
};

/// Reads an expression and applies the rules from left to right. As in Python, @ comes before + and -.
///
///     (B, T, C) @ (C, 3C) + (3C,)       a layer with its bias
///     (B, T, C) -> (B, T, nh, C/nh)     a reshape
///     (B, T, C)^T                       the last two axes change places
///     (B, T, nh, hs).swap(1, 2)         any two axes change places
class Reader {
  public:
    /// All steps, up to the first one that does not fit. Throws std::invalid_argument if the text is
    /// not an expression.
    static std::vector<Step> run(const std::string& text) {
        Reader r(text);
        try {
            r.line();
            if (r.skip(); r.at_ != text.size()) r.expected("an operation");
        } catch (const Misfit&) {
        }
        return r.steps_;
    }
    /// The shape of the result; empty if something does not fit.
    static std::optional<Sizes> result(const std::string& text) {
        const auto steps = run(text);
        if (!steps.empty() && !steps.back().result.fits) return std::nullopt;
        return steps.empty() ? Reader(text).atom() : steps.back().result.shape;
    }

  private:
    struct Misfit {};
    explicit Reader(std::string text) : text_(std::move(text)) {}

    Sizes keep(const std::string& text, const Sizes& a, const Sizes& b, char op, const Verdict& v) {
        steps_.push_back({text, a, b, op, v});
        if (!v.fits) throw Misfit();
        return v.shape;
    }
    Sizes apply(char op, const Sizes& a, const Sizes& b) {
        return keep(f("{} {} {}", show(a), op, show(b)), a, b, op, op == '@' ? product(a, b) : broadcast(a, b));
    }
    Sizes line() {
        Sizes s = sum();
        while (take("->")) {
            const Sizes to = atom();
            s = keep(show(s) + " -> " + show(to), s, to, 'r', reshape(s, to));
        }
        return s;
    }
    Sizes sum() {
        Sizes s = term();
        while (true) {
            skip();
            if (text_.compare(at_, 2, "->") == 0) return s;
            if (take("+"))
                s = apply('+', s, term());
            else if (take("-"))
                s = apply('-', s, term());
            else
                return s;
        }
    }
    Sizes term() {
        Sizes s = swapped();
        while (true) {
            if (take("@"))
                s = apply('@', s, swapped());
            else if (take("*"))
                s = apply('*', s, swapped());
            else if (take("/"))
                s = apply('/', s, swapped());
            else
                return s;
        }
    }
    Sizes swapped() {
        Sizes s = atom();
        while (true) {
            if (take("^T")) {
                s = keep(show(s) + "^T", s, {}, 's', swap_axes(s, -1, -2));
            } else if (take(".swap(")) {
                const int i = axis();
                if (!take(",")) expected("a comma");
                const int j = axis();
                if (!take(")")) expected("a closing bracket");
                s = keep(f("{}.swap({}, {})", show(s), i, j), s, {}, 's', swap_axes(s, i, j));
            } else {
                return s;
            }
        }
    }
    int axis() {
        skip();
        if (at_ >= text_.size() || !std::isdigit(static_cast<unsigned char>(text_[at_])))
            expected("the number of an axis");
        return text_[at_++] - '0';
    }
    /// A shape, or an expression in brackets. Every shape starts with "(", so "((" opens brackets.
    Sizes atom() {
        if (!take("(")) expected("a shape such as (B, T, C)");
        skip();
        if (at_ < text_.size() && text_[at_] == '(') {
            Sizes s = line();
            if (!take(")")) expected("a closing bracket");
            return s;
        }
        Sizes s;
        while (!take(")")) {
            if (!s.empty() && !take(",")) expected("a comma");
            if (take(")")) break;  // the comma of (D,)
            s.push_back(size());
        }
        return s;
    }
    Size size() {
        Size s = factor();
        while (true) {
            if (take("*") || take("·"))
                s = times(s, factor());
            else if (take("/"))
                s = times(s, factor(), -1);
            else if (at_ < text_.size() && std::isalpha(static_cast<unsigned char>(text_[at_])))
                s = times(s, factor());  // 3C
            else
                return s;
        }
    }
    Size factor() {
        skip();
        const std::size_t from = at_;
        const auto more = [&](auto good) {
            while (at_ < text_.size() && good(static_cast<unsigned char>(text_[at_]))) ++at_;
        };
        more([](unsigned char c) { return std::isdigit(c) != 0; });
        if (at_ > from) {
            const i64 n = at_ - from > 9 ? 0 : std::stoll(text_.substr(from, at_ - from));
            if (n == 0) {
                at_ = from;
                expected("a size between 1 and 999,999,999");
            }
            return Size(n);
        }
        more([](unsigned char c) { return std::isalnum(c) || c == '_'; });
        if (at_ == from) expected("a size such as 12, T, 3C or C/nh");
        return Size(text_.substr(from, at_ - from));
    }
    void skip() {
        while (at_ < text_.size() && text_[at_] == ' ') ++at_;
    }
    bool take(std::string_view token) {
        skip();
        if (text_.compare(at_, token.size(), token) != 0) return false;
        at_ += token.size();
        return true;
    }
    [[noreturn]] void expected(const std::string& what) const {
        throw std::invalid_argument(f("expected {} at position {} of: {}", what, at_ + 1, text_));
    }

    std::string text_;
    std::size_t at_ = 0;
    std::vector<Step> steps_;
};

/// The value of a size when the names are replaced by numbers. Throws if a name is missing, or if the
/// result is not a whole number: C/nh with C = 64 and nh = 5.
inline i64 value(const Size& s, const std::map<std::string, i64>& numbers) {
    i64 top = s.top, bottom = s.bottom;
    for (const auto& [name, p] : s.names) {
        const auto it = numbers.find(name);
        if (it == numbers.end()) throw std::invalid_argument(name + " has no value");
        for (int k = 0; k < std::abs(p); ++k) (p > 0 ? top : bottom) *= it->second;
    }
    if (bottom == 0 || top % bottom)
        throw std::invalid_argument(f("{} = {}/{} is not a whole number", show(s), top, bottom));
    return top / bottom;
}

}  // namespace shape_rules
