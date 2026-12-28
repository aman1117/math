/// Docs check: this repository is a book, so a broken link, a formula that GitHub cannot show or a
/// lesson without its examples is a bug. For every Markdown file:
///   1. links, images and anchors exist, also those into the ml and system-design repositories
///      when they are cloned next to this one (../ml, ../system-design)
///   2. every formula is written so that GitHub shows it as maths (rules in tools/markdown.hpp)
///   3. commands (./run ...) and file names refer to programs and files that exist
///   4. every module README has the parts that make a lesson: a question, a worked example, the
///      formula, a reason why it is true, a problem with its answer, and where it is used
///   5. every number of a module README is also in its check program (rules in tools/numbers.hpp)
///   6. the core route in README.md and the stars in the modules agree with tools/modules.hpp
///
///     ./run tools/docs_check                 everything
///     ./run tools/docs_check expectation     some folders
///     ./run tools/docs_check --need-siblings fail if the other repositories are missing (CI)
///     ./run tools/docs_check --accept-numbers  list the numbers that have no check (look at the diff!)
#include <regex>

#include "common/args.hpp"
#include "common/check.hpp"
#include "tools/markdown.hpp"
#include "tools/modules.hpp"
#include "tools/numbers.hpp"

using namespace lab;

namespace {

/// The parts of one lesson, in teaching order (see METHOD.md). Every lesson is a "## " section
/// that starts with a "**The question.**" paragraph.
const std::vector<std::string> LESSON_PARTS = {"**The question.**", "**Small example.**", "**In symbols.**",
                                               "**Why it is true",  "**Your turn.**",     "**Where it is used.**"};

std::vector<std::string> module_problems(const std::string& module, const md::Doc& d) {
    std::vector<std::string> out;
    const auto say = [&](const std::string& m) { out.push_back(d.path + ": " + m); };
    const auto secs = md::sections(d);
    for (const char* need : {"In this module", "Common mistakes", "Mixed practice", "Interview check", "Resources"})
        if (!md::find_section(secs, need)) say(std::string("missing section '") + need + "'");

    int lessons = 0;
    for (const auto& [name, body] : secs) {
        if (!contains(body, LESSON_PARTS[0])) continue;
        ++lessons;
        std::size_t at = 0;
        for (const std::string& part : LESSON_PARTS) {
            const std::size_t p = body.find(part, at);
            if (p == std::string::npos)
                say("lesson '" + name + "' has no " + part + (part.ends_with("**") ? "" : "**") +
                    " paragraph (or it is out of order)");
            else
                at = p;
        }
        if (!contains(body, "<details>")) say("lesson '" + name + "' has no hidden answer for its 'Your turn'");
        if (!contains(body.substr(std::min(body.size(), body.rfind(LESSON_PARTS.back()))), "github.com/aman1117/"))
            say("lesson '" + name + "' has no link into ml or system-design");
    }
    if (lessons < 3) say(f("only {} lessons (sections with '**The question.**')", lessons));

    if (const std::string* practice = md::find_section(secs, "Mixed practice")) {
        const std::size_t answers = count_of(*practice, "<details>");
        if (answers < 8) say(f("mixed practice has {} answers (at least 8)", answers));
    }
    if (const std::string* iq = md::find_section(secs, "Interview check"))
        if (count_of(*iq, "<details>") < 6) say("interview check has fewer than 6 answered questions");

    std::set<std::string> shown, on_disk;
    for (const md::Link& l : md::links(d))
        if (l.image && l.target.starts_with("images/")) shown.insert(l.target.substr(7));
    if (md::fs::exists(repo_path(module + "/images")))
        for (const auto& e : md::fs::directory_iterator(repo_path(module + "/images")))
            on_disk.insert(e.path().filename().string());
    for (const std::string& i : on_disk)
        if (!shown.count(i)) say("image never shown: images/" + i);
    if (shown.size() < 4) say(f("only {} figures", shown.size()));
    if (count_of(d.text(), "**What to look at:**") < shown.size()) say("a figure has no '**What to look at:**' note");
    return out;
}

/// The lessons that a text marks as core: the links in the table of README.md, or the rows with a star in a module.
std::vector<std::string> marked_lessons(const std::string& body, const std::string& module) {
    std::vector<std::string> out;
    static const std::regex in_readme(R"(\]\((\w+)/README\.md(#[^)]+)\))"), starred(R"(\| ★ \[[^\]]+\]\((#[^)]+)\))");
    for (std::sregex_iterator it(body.begin(), body.end(), module.empty() ? in_readme : starred), end; it != end; ++it)
        out.push_back(module.empty() ? it->str(1) + it->str(2) : module + it->str(1));
    return out;
}

std::vector<std::string> core_problems() {
    std::vector<std::string> out;
    const auto section = [](const std::string& path, const std::string& name) {
        const auto all = md::sections(md::Doc::load(path));
        const std::string* body = md::find_section(all, name);
        return body ? *body : "";
    };
    if (marked_lessons(section("README.md", "The core route"), "") != CORE_LESSONS)
        out.push_back("README.md: the core route is not the list CORE_LESSONS of tools/modules.hpp");
    for (const std::string& m : MODULES) {
        std::vector<std::string> want;
        for (const std::string& lesson : CORE_LESSONS)
            if (lesson.starts_with(m + "#")) want.push_back(lesson);
        if (marked_lessons(section(m + "/README.md", "In this module"), m) != want)
            out.push_back(m + "/README.md: the lessons with a ★ are not those of the core route");
    }
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Check every Markdown file: links, formulas, commands, lesson structure.");
    const bool need = args.flag("--need-siblings", "fail when ../ml or ../system-design is missing");
    const bool accept = args.flag("--accept-numbers", "write the numbers without a check to " + numbers::LIST);
    const std::vector<std::string> folders = args.positional("folder ...", "only these folders");
    args.done();
    if (accept) numbers::save_list(MODULES);

    md::Linter lint;
    lint.self = "math";
    lint.siblings = {"ml", "system-design"};
    Checks checks("Docs");
    std::vector<std::string> problems;
    for (const std::string& path : md::files(folders)) {
        const md::Doc d = md::Doc::load(path);
        std::vector<std::string> found = lint.check(d);
        const auto parts = split(path, "/");
        if (parts.size() == 2 && parts[1] == "README.md" &&
            std::find(MODULES.begin(), MODULES.end(), parts[0]) != MODULES.end())
            for (const auto& found_here : {module_problems(parts[0], d), numbers::problems(parts[0])})
                found.insert(found.end(), found_here.begin(), found_here.end());
        checks.report(path, found.empty(), found.empty() ? "" : f("{} problem(s)", found.size()));
        problems.insert(problems.end(), found.begin(), found.end());
    }
    if (folders.empty())
        for (const std::string& m : MODULES)
            if (!file_exists(repo_path(m + "/README.md"))) {
                problems.push_back(m + "/README.md is missing");
                checks.report(m + "/README.md exists", false);
            }
    if (folders.empty()) {
        const std::vector<std::string> found = core_problems();
        checks.report("the core route is the same everywhere", found.empty());
        problems.insert(problems.end(), found.begin(), found.end());
    }
    for (const std::string& p : problems) print("    - {}", std::string_view(p));
    print("\n{} links into ml and system-design checked{}", lint.sibling_links,
          lint.skipped_links ? f(", {} skipped (repository not cloned next to this one)", lint.skipped_links) : "");
    if (need) checks.report("the ml and system-design repositories are available", lint.skipped_links == 0);
    return checks.finish();
}
