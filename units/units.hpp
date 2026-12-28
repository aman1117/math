#pragma once
/// @file
/// A number that carries its unit: the lesson "Units and conversions" as a C++ type.
///
///     const Quantity size = quantity("300 GB"), link = quantity("60 Mbit/s");
///     size * quantity("8 bit/B") / link       // 40,000 s: B and bit cancel
///     size + link                             // throws: cannot add B and bit/s
///
/// A unit is a list of names with exponents: "bit/s" is {bit: 1, s: -1}. Multiplying adds the
/// exponents, dividing subtracts them, and a name whose exponent becomes 0 disappears. Nothing else
/// is needed to cancel units. (std::chrono does the same for times, and checks it at compile time.)

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <regex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/fmt.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

namespace units {

using namespace lab;
using Unit = std::map<std::string, int>;

struct Quantity {
    double value = 0;
    Unit unit = {};
};

/// "bit/s", "click·s/day²", or "" for a plain number.
inline std::string unit_text(const Unit& unit) {
    std::string above, below;
    for (const auto& [name, exponent] : unit) {
        const int n = std::abs(exponent);
        const std::string power = n == 1 ? "" : n == 2 ? "²" : n == 3 ? "³" : "^" + std::to_string(n);
        if (exponent > 0)
            above += (above.empty() ? "" : "·") + name + power;
        else
            below += "/" + name + power;
    }
    return above.empty() && !below.empty() ? "1" + below : above + below;
}

inline Quantity operator*(const Quantity& a, const Quantity& b) {
    Quantity r{a.value * b.value, a.unit};
    for (const auto& [name, exponent] : b.unit)
        if ((r.unit[name] += exponent) == 0) r.unit.erase(name);
    return r;
}
inline Quantity operator/(const Quantity& a, const Quantity& b) {
    if (b.value == 0) throw std::invalid_argument("cannot divide by 0 " + unit_text(b.unit));
    Quantity upside_down{1 / b.value, {}};
    for (const auto& [name, exponent] : b.unit) upside_down.unit[name] = -exponent;
    return a * upside_down;
}
inline Quantity operator+(const Quantity& a, const Quantity& b) {
    if (a.unit != b.unit) throw std::invalid_argument("cannot add " + unit_text(a.unit) + " and " + unit_text(b.unit));
    return {a.value + b.value, a.unit};
}

// ---------------------------------------------------------------- reading "100 M link/day"

/// What one `name` is in its basic unit: 1 GB = 10^9 B, 1 Mbit = 10^6 bit, 1 ms = 0.001 s. Every other
/// word is a basic unit of its own ("click", "user"). So are "h" and "day", because 3,600 s/h is a step
/// that you should write down.
inline std::pair<double, std::string> basic(const std::string& name) {
    static const std::map<std::string, double> of_data = {
        {"", 1},     {"k", 1e3},  {"K", 1e3},     {"M", 1e6},        {"G", 1e9},           {"T", 1e12},
        {"P", 1e15}, {"E", 1e18}, {"Ki", 1024.0}, {"Mi", 1048576.0}, {"Gi", 1073741824.0}, {"Ti", 1099511627776.0}};
    static const std::map<std::string, double> of_time = {{"", 1}, {"m", 1e-3}, {"µ", 1e-6}, {"u", 1e-6}, {"n", 1e-9}};
    for (const std::string& unit : {std::string("bit"), std::string("B"), std::string("b"), std::string("s")}) {
        if (!name.ends_with(unit)) continue;
        const auto& prefixes = unit == "s" ? of_time : of_data;
        const auto it = prefixes.find(name.substr(0, name.size() - unit.size()));
        if (it != prefixes.end()) return {it->second, unit == "b" ? "bit" : unit};  // Mb is another spelling of Mbit
    }
    if (name.ends_with("bps") || name.ends_with("Bps")) {  // else "Mbps" would become a unit of its own
        const std::string prefix = name.substr(0, name.size() - 3), size = name.ends_with("bps") ? "bit/s" : "B/s";
        if (of_data.count(prefix)) throw std::invalid_argument("write \"" + prefix + size + "\", not \"" + name + "\"");
    }
    const bool plural = name.size() > 3 && name.ends_with("s") && !name.ends_with("ss") && !name.ends_with("ies");
    if (plural) return basic(name.substr(0, name.size() - 1));  // "links" and "link" are the same unit
    return {1, name};
}

/// "100 M link/day" taken apart: the number as written, and the words above and below the line.
struct Written {
    std::string number;
    std::vector<std::string> above, below;
};
inline Written take_apart(const std::string& text) {
    const std::string t = strip(text), digits = "0123456789";
    std::size_t end = std::min(t.find_first_not_of(digits + ".,"), t.size());
    if (t.find_first_of(digits) >= end)
        throw std::invalid_argument("write a number first, then its unit: \"" + t + "\"");
    std::size_t power = end + 1;  // 7.3e21, 1e+06, 2e-3
    if (power < t.size() && (t[power] == '+' || t[power] == '-')) ++power;
    if (power < t.size() && t[end] == 'e' && digits.find(t[power]) != std::string::npos)
        end = std::min(t.find_first_not_of(digits, power), t.size());
    Written w{t.substr(0, end), {}, {}};
    // 86,400 or 2.5 or 7.3e21, but not 1.2.3, and not 0,5: a comma only separates groups of three digits.
    static const std::regex number(R"((\d{1,3}(,\d{3})+|\d*)(\.\d*)?(e[-+]?\d+)?)");
    if (!std::regex_match(w.number, number))
        throw std::invalid_argument("this is not a number: \"" + w.number + "\" (write 0.5 with a point)");
    std::string rest = strip(t.substr(end));
    if (!rest.empty() && std::string("kKMGT").find(rest[0]) != std::string::npos &&
        (rest.size() == 1 || rest[1] == ' ')) {  // 100 M = 100 million
        w.number += " " + rest.substr(0, 1);
        rest = strip(rest.substr(1));
    }
    const std::vector<std::string> sides = split(rest, "/");
    for (std::size_t i = 0; i < sides.size(); ++i)
        for (const std::string& name : split(replace_all(sides[i], "·", " "))) {
            if (name == "1") continue;
            if (digits.find(name[0]) != std::string::npos)
                throw std::invalid_argument("one number for each factor, please: write \"" + name +
                                            " ...\" as a factor of its own");
            (i == 0 ? w.above : w.below).push_back(name);
        }
    return w;
}

inline Quantity quantity(const std::string& text) {
    const Written w = take_apart(text);
    const std::vector<std::string> number = split(w.number);
    Quantity q{std::strtod(replace_all(number[0], ",", "").c_str(), nullptr), {}};
    if (number.size() > 1)
        q.value *= number[1] == "k" || number[1] == "K" ? 1e3 : number[1] == "M" ? 1e6 : number[1] == "G" ? 1e9 : 1e12;
    const auto times = [&](const std::string& name, int exponent) {
        const auto [size, unit] = basic(name);
        q = q * Quantity{exponent > 0 ? size : 1 / size, {{unit, exponent}}};
    };
    for (const std::string& name : w.above) times(name, 1);
    for (const std::string& name : w.below) times(name, -1);
    return q;
}

// ---------------------------------------------------------------- writing

/// 115,741, or 8.64 × 10^14 when nobody would count the zeros.
inline std::string number_text(double x) {
    const double size = std::abs(x);
    if (size != 0 && (size >= 1e7 || size < 1e-3)) {
        const int n = static_cast<int>(std::floor(std::log10(size) + 1e-12));
        const std::string digits = f("{:.4g}", x / std::pow(10.0, n));
        return (digits == "1" ? "" : digits + " × ") + "10^" + std::to_string(n);
    }
    return size >= 1000 ? f("{:,.0f}", x) : f("{:.4g}", x);
}

/// 54.75 TB/year, 40,000 s, 115,741 click/s. Bytes and bits get a prefix that keeps the number short.
inline std::string shown(const Quantity& q) {
    static const std::vector<std::pair<double, std::string>> prefixes = {{1e18, "E"}, {1e15, "P"}, {1e12, "T"},
                                                                         {1e9, "G"},  {1e6, "M"},  {1e3, "k"}};
    double value = q.value;
    Unit unit = q.unit;
    for (const std::string& name : {std::string("B"), std::string("bit")}) {
        if (!unit.count(name) || unit.at(name) != 1) continue;
        for (const auto& [size, prefix] : prefixes)
            if (std::abs(value) >= size) {
                value /= size;
                unit.erase(name);
                unit[(prefix == "k" && name == "B" ? "K" : prefix) + name] = 1;
                break;
            }
        break;
    }
    const std::string u = unit_text(unit);
    return number_text(value) + (u.empty() ? "" : " " + u);
}

// ---------------------------------------------------------------- a chain of factors

/// One step of an estimate: "8 bit/B" multiplies, "/ 60 Mbit/s" divides.
struct Factor {
    Written written;
    Quantity q;
    bool divide = false;
};
inline Factor factor(const std::string& typed) {
    const std::string t = strip(typed);
    const bool divide = t.starts_with("/");
    const std::string text = divide ? strip(t.substr(1)) : t;
    Factor x{take_apart(text), quantity(text), divide};
    if (divide) std::swap(x.written.above, x.written.below);
    return x;
}
using Chain = std::vector<Factor>;
inline Chain chain(const std::vector<std::string>& typed) {
    Chain c;
    for (const std::string& t : typed) c.push_back(factor(t));
    return c;
}
inline Quantity result(const Chain& c) {
    Quantity q{1, {}};
    for (const Factor& x : c) q = x.divide ? q / x.q : q * x.q;
    if (!std::isfinite(q.value)) throw std::invalid_argument("the result is too large for a double");
    return q;
}

/// The chain as fractions in three lines of text. Units that cancel are struck through (in square
/// brackets when the output has no colours); what is left is green.
inline std::string picture(const Chain& c, const std::string& indent = "    ") {
    std::map<std::string, int> above, below;  // how often each basic unit still has to be struck out
    for (const Factor& x : c) {
        for (const std::string& name : x.written.above) ++above[basic(name).second];
        for (const std::string& name : x.written.below) ++below[basic(name).second];
    }
    for (auto& [unit, n] : above) n = below.count(unit) ? std::min(n, below[unit]) : 0;
    for (auto& [unit, n] : below) n = above.count(unit) ? above[unit] : 0;
    const bool colors = dim("x") != "x";
    // Returns the cell as shown and its width without colour codes.
    const auto cell = [&](const std::string& number, const std::vector<std::string>& names,
                          std::map<std::string, int>& to_strike) {
        std::string text = number;
        std::size_t width = utf8_len(number);
        for (const std::string& name : names) {
            const bool strike = to_strike[basic(name).second]-- > 0;
            const std::string plain = strike && !colors ? "[" + name + "]" : name;
            text += " " + (strike ? ansi("2;9", plain) : green(plain));
            width += 1 + utf8_len(plain);
        }
        return std::pair{text, width};
    };
    std::string top = indent, line = indent, bottom = indent;
    for (std::size_t i = 0; i < c.size(); ++i) {
        const Factor& x = c[i];
        const auto [t, tw] = cell(x.divide ? "1" : x.written.number, x.written.above, above);
        const auto [b, bw] = cell(x.divide ? x.written.number : "1", x.written.below, below);
        const std::size_t w = std::max(tw, bw);
        const auto centred = [&](const std::string& s, std::size_t width) {
            return repeat(" ", static_cast<long long>((w - width) / 2)) + s +
                   repeat(" ", static_cast<long long>(w - width - (w - width) / 2));
        };
        const std::string gap = i == 0 ? "" : "     ", times = i == 0 ? "" : "  ×  ";
        const bool whole = !x.divide && x.written.below.empty();  // "300 GB": nothing below the line
        top += gap + (whole ? repeat(" ", static_cast<long long>(w)) : centred(t, tw));
        line += times + (whole ? centred(t, tw) : repeat("─", static_cast<long long>(w)));
        bottom += gap + (whole ? repeat(" ", static_cast<long long>(w)) : centred(b, bw));
    }
    return rstrip(top) + "\n" + line + "  =  " + bold(shown(result(c))) + "\n" + rstrip(bottom);
}

}  // namespace units
