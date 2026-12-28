/// Checks for the practice program: every kind of problem makes sense for hundreds of random
/// numbers, its lesson exists, answers are read correctly, and the schedule does what it says.
#include <regex>

#include "common/check.hpp"
#include "review/all.hpp"
#include "review/schedule.hpp"
#include "tools/markdown.hpp"
#include "tools/modules.hpp"

using namespace review;

int main() {
    Checks checks("Review");

    checks.section("1. Reading a typed answer");
    const std::vector<std::pair<std::string, double>> typed = {{"0.25", 0.25},
                                                               {" 1/4 ", 0.25},
                                                               {"25%", 0.25},
                                                               {"86,400", 86400},
                                                               {"1,000,000 / 4", 250000},
                                                               {"3.2e6", 3.2e6},
                                                               {"1e-9", 1e-9},
                                                               {"2^10", 1024},
                                                               {"sqrt(2600)", std::sqrt(2600)},
                                                               {"-3 + 5 * 2", 7},
                                                               {"2*(3+4)", 14},
                                                               {"ln(2)*3", 3 * std::log(2)},
                                                               {"2^3^2", 512},
                                                               {"log2(8)", 3},
                                                               {"10 - 2 - 3", 5},
                                                               {"-2^2", -4},
                                                               {"exp(1)", std::exp(1)},
                                                               {"e^2", std::exp(2)}};
    int ok = 0;
    for (const auto& [t, x] : typed) {
        const auto v = Calculator::value(t);
        if (v && std::abs(*v - x) < 1e-12 * std::max(1.0, std::abs(x)))
            ++ok;
        else
            checks.report("reads " + t, false, v ? f("{}", *v) : "not a number");
    }
    checks.report("numbers, fractions, percent, powers, roots, logarithms", ok == static_cast<int>(typed.size()),
                  f("{} forms", ok));
    ok = 0;
    for (const char* t : {"", "abc", "1/", "(2", "2)", "1 2", "--", "1/0", "sqrt(-1)", "0,5", "12,34", "1,0000"})
        ok += !Calculator::value(t);
    checks.report("refuses what is not a number, and 0,5, which could mean 0.5 or 5", ok == 12);
    const Problem percent{"", 25, "%", "", 0.02}, plain{"", 0.25, "", "", 0.02}, ms{"", 120, "ms", "", 0.02};
    checks.report("'25' and '25%' both answer a question in percent",
                  is_right(percent, *typed_answer(percent, "25")) && is_right(percent, *typed_answer(percent, "25%")));
    checks.report("'25%' answers 0.25, and '120 ms' answers 120 ms",
                  is_right(plain, *typed_answer(plain, "25%")) && is_right(ms, *typed_answer(ms, "120 ms")));

    checks.section("2. The schedule");
    Progress p;
    p.read = {"a", "b", "c"};
    p.answered("a/x", true, 100);
    checks.report("a right first answer comes back after 1 day", p.cards["a/x"].due == 101);
    p.answered("a/x", true, 101);
    p.answered("a/x", true, 104);
    checks.report("then after 3 and 7 days", p.cards["a/x"].due == 111);
    p.answered("a/x", false, 111);
    checks.report("a wrong answer comes back tomorrow", p.cards["a/x"].due == 112);
    for (int i = 0; i < 20; ++i) p.answered("a/y", true, 200);
    checks.report("the longest wait is the last box", p.cards["a/y"].due == 200 + WAIT_DAYS.back());
    checks.report("only due kinds of modules that were read are picked",
                  pick(p, {"a/x", "a/y", "d/z"}, 112, 10, 5) == std::vector<std::string>{"a/x"});
    checks.report("new kinds are limited", pick(p, {"b/1", "b/2", "b/3", "c/1"}, 112, 10, 2).size() == 2);
    const auto mixed = interleave({"a/1", "a/2", "a/3", "b/1", "b/2", "c/1"});
    bool alternates = mixed.size() == 6;
    for (std::size_t i = 1; i < mixed.size(); ++i) alternates &= module_of(mixed[i]) != module_of(mixed[i - 1]);
    checks.report("neighbours come from different modules", alternates, join(mixed, " "));
    const std::string file = repo_path("review/out/check.json");
    p.save(file);
    const Progress q = Progress::load(file);
    checks.report("progress survives saving and loading",
                  q.read == p.read && q.cards.size() == p.cards.size() && q.cards.at("a/x").due == 112);

    checks.section("3. The problems of each module (300 random versions of each kind)");
    for (const Module& m : all_modules()) {
        std::string bad;
        std::set<std::string> names, lessons, anchors;
        const std::string readme = repo_path(m.name + "/README.md");
        if (file_exists(readme))
            for (const auto& h : md::headings(md::Doc::load(m.name + "/README.md"))) anchors.insert(h.anchor);
        for (const Kind& k : m.kinds) {
            const auto say = [&](const std::string& why) {
                if (bad.empty()) bad = k.name + ": " + why;
            };
            if (!names.insert(k.name).second) say("two kinds with this name");
            const auto parts = split(k.lesson, "#");
            if (parts.size() != 2 || parts[0] != m.name || !anchors.count(parts[1]))
                say("lesson " + k.lesson + " does not exist");
            lessons.insert(k.lesson);
            std::set<std::string> versions;
            for (int seed = 0; seed < 300; ++seed) {
                Random rng(seed);
                const Problem x = k.make(rng);
                versions.insert(x.question);
                if (x.question.empty() || x.solution.empty()) say("empty text");
                static const std::regex unfinished(
                    R"(\{|\b(nan|inf)\b)");  // a placeholder that was not filled in, or a number that went wrong
                static const std::regex empty_word(
                    R"([A-Za-z,]  [A-Za-z]| [,;](\s|$))");  // "a  of milk": a word that is missing
                if (std::regex_search(x.question + x.solution, unfinished) || std::regex_search(x.question, empty_word))
                    say("broken text: " + x.question);
                if (!x.choices.empty()) {
                    if (std::set<std::string>(x.choices.begin(), x.choices.end()).size() != x.choices.size() ||
                        x.choices.size() < 2)
                        say("bad choices");
                } else if (!std::isfinite(x.answer)) {
                    say("the answer is not finite");
                } else if (!is_right(x, x.answer) ||
                           is_right(x, x.answer * (1 + 3 * x.tolerance) + (x.answer == 0 ? 1 : 0))) {
                    say(f("tolerance {} does not separate right from wrong", x.tolerance));
                } else if (const auto back = typed_answer(x, f("{:.4g}", x.answer)); !back || !is_right(x, *back)) {
                    say("an answer rounded to 4 digits is refused: " + f("{}", x.answer));
                }
            }
            if (versions.size() < (k.make(*std::make_unique<Random>(1)).choices.empty() ? 20u : 1u))
                say(f("only {} different versions", versions.size()));
        }
        checks.report(m.name, bad.empty(),
                      bad.empty() ? f("{} kinds for {} lessons", m.kinds.size(), lessons.size()) : bad);
    }
    std::string without;
    for (const std::string& lesson : CORE_LESSONS) {
        bool found = false;
        for (const Module& m : all_modules())
            for (const Kind& k : m.kinds) found |= k.lesson == lesson;
        if (!found) without += " " + lesson;
    }
    checks.report("every lesson of the core route has a problem", without.empty(), without);
    return checks.finish();
}
