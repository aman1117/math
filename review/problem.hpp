#pragma once
/// @file
/// Practice problems with fresh numbers. A module describes each KIND of problem once, as a
/// function that fills in random numbers (see expectation/problems.hpp); ./run review/today mixes
/// the kinds of all modules you have read.

#include <cmath>
#include <optional>
#include <regex>
#include <string>
#include <vector>

#include "common/fmt.hpp"
#include "common/random.hpp"
#include "common/text.hpp"

namespace review {

using namespace lab;

struct Problem {
    std::string question;
    double answer = 0;                      ///< the right number (ignored if there are choices)
    std::string unit;                       ///< written after the number: "ms", "%", "servers", ...
    std::string solution;                   ///< the worked solution, one step per line
    double tolerance = 0.02;                ///< relative error that still counts as right
    std::vector<std::string> choices = {};  ///< for a choice question; the FIRST one is right
};

struct Kind {
    std::string lesson;  ///< where it is explained: "expectation#standard-deviation"
    std::string name;    ///< short and unique in its module: "two-servers"
    Problem (*make)(Random& rng);
};

// ---------------------------------------------------------------- reading a typed answer

/// The value of what someone typed: 0.25, 1/4, 25%, 86,400, 3.2e6, 2^10, sqrt(2600), ln(2) * 3.
/// So the answer line doubles as a calculator. Empty if it is not an expression.
class Calculator {
  public:
    static std::optional<double> value(const std::string& typed) {
        Calculator c(typed);
        const double x = c.sum();
        c.skip();
        if (!c.ok_ || c.at_ != c.s_.size() || !std::isfinite(x)) return std::nullopt;
        return x;
    }

  private:
    explicit Calculator(const std::string& typed) {
        // Drop the commas of 86,400 and 1,000,000. "0,5" stays unreadable, because it could mean 0.5.
        static const std::regex grouped(R"(\b[1-9][0-9]{0,2}(,[0-9]{3})+\b)");
        std::size_t from = 0;
        for (std::sregex_iterator it(typed.begin(), typed.end(), grouped), end; it != end; ++it) {
            s_ += typed.substr(from, static_cast<std::size_t>(it->position()) - from) + replace_all(it->str(), ",", "");
            from = static_cast<std::size_t>(it->position() + it->length());
        }
        s_ += typed.substr(from);
    }
    static bool digit(char c) { return c >= '0' && c <= '9'; }
    void skip() {
        while (at_ < s_.size() && s_[at_] == ' ') ++at_;
    }
    bool take(std::string_view token) {
        skip();
        if (s_.compare(at_, token.size(), token) != 0) return false;
        at_ += token.size();
        return true;
    }
    double sum() {
        double x = product();
        while (true) {
            if (take("+"))
                x += product();
            else if (take("-"))
                x -= product();
            else
                return x;
        }
    }
    double product() {
        double x = signed_power();
        while (true) {
            if (take("*") || take("×"))
                x *= signed_power();
            else if (take("/") || take("÷"))
                x /= signed_power();
            else
                return x;
        }
    }
    double signed_power() {
        if (take("-")) return -signed_power();
        double x = atom();
        if (take("%")) x /= 100;
        return take("^") ? std::pow(x, signed_power()) : x;
    }
    double atom() {
        if (take("(")) {
            const double x = sum();
            ok_ &= take(")");
            return x;
        }
        for (const auto& [name, fn] : {std::pair<std::string_view, double (*)(double)>{"sqrt", std::sqrt},
                                       {"ln", std::log},
                                       {"log2", std::log2},
                                       {"log10", std::log10},
                                       {"exp", std::exp}})
            if (take(name)) return fn(atom());
        if (take("pi") || take("π")) return 3.14159265358979323846;
        skip();
        const std::size_t from = at_;
        while (at_ < s_.size() && (digit(s_[at_]) || s_[at_] == '.')) ++at_;
        if (at_ == from) {
            if (take("e")) return std::exp(1.0);
            ok_ = false;
            return 0;
        }
        if (at_ < s_.size() && (s_[at_] == 'e' || s_[at_] == 'E')) {  // 3.2e6, 1e-9
            std::size_t p = at_ + 1;
            if (p < s_.size() && (s_[p] == '-' || s_[p] == '+')) ++p;
            if (p < s_.size() && digit(s_[p]))
                for (at_ = p; at_ < s_.size() && digit(s_[at_]);) ++at_;
        }
        return std::stod(s_.substr(from, at_ - from));
    }

    std::string s_;
    std::size_t at_ = 0;
    bool ok_ = true;
};

/// The number a learner means. With the unit "%", both "25" and "25%" mean 25.
inline std::optional<double> typed_answer(const Problem& p, const std::string& typed) {
    std::string t = strip(typed);
    if (!p.unit.empty() && p.unit != "%" && t.ends_with(p.unit)) t = strip(t.substr(0, t.size() - p.unit.size()));
    if (p.unit == "%" && t.ends_with("%")) t.pop_back();
    return Calculator::value(t);
}
inline bool is_right(const Problem& p, double x) {
    return std::abs(x - p.answer) <= std::max(std::abs(p.answer) * p.tolerance, 1e-9);
}

/// The answer as text, with enough digits to compare.
inline std::string shown_answer(const Problem& p) {
    if (!p.choices.empty()) return p.choices[0];
    const double x = p.answer, size = std::abs(x);
    const std::string number = size < 1000 || size >= 1e15         ? f("{:.4g}", x)
                               : size >= 1e5 || x == std::round(x) ? f("{:,.0f}", x)
                                                                   : f("{:,.1f}", x);
    return number + (p.unit.empty() || p.unit == "%" ? "" : " ") + p.unit;
}

}  // namespace review
