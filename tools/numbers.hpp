#pragma once
/// @file
/// Do the text and its check program still speak about the same numbers? The check of a module computes the
/// numbers of its README, but they are typed twice, so one side can change and the other stay behind.
///
/// The rule: every number of a README must also be written in a *_check.cpp of the same folder. The ones that are
/// not are listed in tools/unchecked_numbers.txt. So a changed number on either side stops the docs check until
/// the other side follows. Whole numbers below 100 are skipped: they are everywhere, and finding one proves nothing.
///
/// What it can't see: a wrong number that is also written somewhere else in the check.

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "common/fmt.hpp"
#include "common/text.hpp"
#include "tools/markdown.hpp"

namespace lab::numbers {

inline const std::string LIST = "tools/unchecked_numbers.txt";

/// Unlike std::stod, this also reads the smallest and largest numbers of the floating-point lessons.
inline double to_double(const std::string& s) { return std::strtod(s.c_str(), nullptr); }

struct Number {
    std::string value;  ///< always written the same way: 1,000 and 1e3 are both "1000"
    bool percent = false;
};

/// The numbers of a text or a program: 0.25, 86,400, 86{,}400 (in a formula), 86'400 and 4e5 (in C++).
inline std::vector<Number> scan(const std::string& text) {
    const std::string s = replace_all(text, "{,}", ",");
    const auto digit = [&](std::size_t i) { return i < s.size() && std::isdigit(static_cast<unsigned char>(s[i])); };
    const auto letter = [&](std::size_t i) {
        return i < s.size() && (std::isalpha(static_cast<unsigned char>(s[i])) || s[i] == '_');
    };
    std::vector<Number> out;
    for (std::size_t i = 0; i < s.size();) {
        if (!digit(i)) {
            ++i;
            continue;
        }
        const bool in_a_name = i > 0 && letter(i - 1);  // sha256, x_100
        std::string typed;
        while (digit(i)) {
            typed += s[i++];
            const bool separator = i < s.size() && (s[i] == ',' || s[i] == '\'');
            if (separator && digit(i + 1) && digit(i + 2) && digit(i + 3) && !digit(i + 4)) ++i;
        }
        if (i < s.size() && s[i] == '.' && digit(i + 1)) {
            typed += s[i++];
            while (digit(i)) typed += s[i++];
        }
        if (i < s.size() && s[i] == 'e' && (digit(i + 1) || (i + 1 < s.size() && s[i + 1] == '-' && digit(i + 2)))) {
            typed += s[i++];
            typed += s[i++];
            while (digit(i)) typed += s[i++];
        }
        if (in_a_name) continue;
        const double x = to_double(typed);
        const bool percent = s.compare(i, 1, "%") == 0 || s.compare(i, 2, "\\%") == 0;
        if (x >= 100 || x != static_cast<double>(static_cast<int>(x))) out.push_back({f("{:.15g}", x), percent});
    }
    return out;
}

/// The text of a README without what no program can check: link targets, diagrams and the list of sources.
inline std::string checkable(const md::Doc& d) {
    std::string out;
    bool sources = false;
    std::size_t fence = 0;
    for (std::size_t i = 0; i < d.lines.size(); ++i) {
        const std::string& line = d.lines[i];
        const int number = static_cast<int>(i) + 1;
        while (fence < d.fences.size() &&
               number > d.fences[fence].line + static_cast<int>(d.fences[fence].content.size()))
            ++fence;
        const bool diagram =
            fence < d.fences.size() && number >= d.fences[fence].line && d.fences[fence].language == "mermaid";
        if (!d.prose[i].empty() && line.starts_with("## ")) sources = contains(line, "Resources");
        if (sources || diagram) continue;
        for (std::size_t at = 0; at < line.size();) {
            const std::size_t target = line.find("](", at);
            out += line.substr(at, target == std::string::npos ? target : target - at);
            if (target == std::string::npos) break;
            const std::size_t end = line.find(')', target);
            at = end == std::string::npos ? line.size() : end + 1;
        }
        out += "\n";
    }
    return out;
}

/// The numbers of a module's README that none of its check programs contains.
inline std::set<std::string> unchecked(const std::string& module) {
    std::set<std::string> known, out;
    for (const auto& e : std::filesystem::directory_iterator(repo_path(module))) {
        if (!e.path().filename().string().ends_with("_check.cpp")) continue;
        for (const Number& n : scan(read_file(e.path().string()))) known.insert(n.value);
    }
    for (const Number& n : scan(checkable(md::Doc::load(module + "/README.md")))) {
        const bool as_fraction = n.percent && known.count(f("{:.15g}", to_double(n.value) / 100));  // 2.5% is 0.025
        if (!known.count(n.value) && !as_fraction) out.insert(n.value);
    }
    return out;
}

/// The list of known exceptions: one line per module, "expectation: 0.92 103".
inline std::map<std::string, std::set<std::string>> load_list() {
    std::map<std::string, std::set<std::string>> out;
    for (const std::string& line : split_lines(read_file(repo_path(LIST)))) {
        const std::size_t colon = line.find(':');
        if (line.starts_with("#") || colon == std::string::npos) continue;
        for (const std::string& n : split(line.substr(colon + 1))) out[line.substr(0, colon)].insert(n);
    }
    return out;
}

inline void save_list(const std::vector<std::string>& modules) {
    std::string out =
        "# Numbers of a README that its check program does not contain (see tools/numbers.hpp).\n"
        "# Better than a new entry here: a new line in the check. Written by ./run tools/docs_check --accept-numbers\n";
    for (const std::string& m : modules) {
        const std::set<std::string> found = unchecked(m);
        std::vector<std::string> sorted(found.begin(), found.end());
        std::sort(sorted.begin(), sorted.end(),
                  [](const std::string& a, const std::string& b) { return to_double(a) < to_double(b); });
        if (!sorted.empty()) out += m + ": " + join(sorted, " ") + "\n";
    }
    write_file(repo_path(LIST), out);
}

/// What is wrong with this module: a number without a check, or an entry of the list that is not needed any more.
inline std::vector<std::string> problems(const std::string& module) {
    static const auto list = load_list();
    const auto it = list.find(module);
    const std::set<std::string> accepted = it == list.end() ? std::set<std::string>{} : it->second;
    const std::set<std::string> found = unchecked(module);
    std::vector<std::string> out;
    for (const std::string& n : found)
        if (!accepted.count(n))
            out.push_back(
                f("{}/README.md: the number {} is not in the check program (did one of them change?)", module, n));
    for (const std::string& n : accepted)
        if (!found.count(n)) out.push_back(f("{}: {} is listed for {}, but not needed any more", LIST, n, module));
    return out;
}

}  // namespace lab::numbers
