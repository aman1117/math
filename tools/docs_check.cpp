/// Docs check: this repository is a book, so a broken link, a formula that GitHub cannot show or a
/// lesson without its examples is a bug. For every Markdown file:
///   1. links, images and anchors exist, also those into the ml and system-design repositories
///      when they are cloned next to this one (../ml, ../system-design)
///   2. every formula is written so that GitHub shows it as maths (rules in tools/markdown.hpp)
///   3. commands (./run ...) and file names refer to programs and files that exist
///   4. every module README has the parts that make a lesson: a question, a worked example, the
///      formula, a reason why it is true, a problem with its answer, and where it is used
///
///     ./run tools/docs_check                 everything
///     ./run tools/docs_check expectation     some folders
///     ./run tools/docs_check --need-siblings fail if the other repositories are missing (CI)
#include <regex>

#include "common/args.hpp"
#include "common/check.hpp"
#include "tools/markdown.hpp"
#include "tools/modules.hpp"

using namespace lab;

namespace {

/// The parts of one lesson, in teaching order (see METHOD.md). Every lesson is a "## " section
/// that starts with a "**The question.**" paragraph.
const std::vector<std::string> LESSON_PARTS = {"**The question.**", "**Small example.**", "**In symbols.**", "**Why it is true", "**Your turn.**", "**Where it is used.**"};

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
            if (p == std::string::npos) say("lesson '" + name + "' has no " + part + (part.ends_with("**") ? "" : "**") + " paragraph (or it is out of order)");
            else at = p;
        }
        if (!contains(body, "<details>")) say("lesson '" + name + "' has no hidden answer for its 'Your turn'");
        if (!contains(body.substr(std::min(body.size(), body.rfind(LESSON_PARTS.back()))), "github.com/aman1117/")) say("lesson '" + name + "' has no link into ml or system-design");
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
        for (const auto& e : md::fs::directory_iterator(repo_path(module + "/images"))) on_disk.insert(e.path().filename().string());
    for (const std::string& i : on_disk)
        if (!shown.count(i)) say("image never shown: images/" + i);
    if (shown.size() < 4) say(f("only {} figures", shown.size()));
    if (count_of(d.text(), "**What to look at:**") < shown.size()) say("a figure has no '**What to look at:**' note");
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Check every Markdown file: links, formulas, commands, lesson structure.");
    const bool need = args.flag("--need-siblings", "fail when ../ml or ../system-design is missing");
    const std::vector<std::string> folders = args.positional("folder ...", "only these folders");
    args.done();

    md::Linter lint;
    lint.self = "math";
    lint.siblings = {"ml", "system-design"};
    Checks checks("Docs");
    std::vector<std::string> problems;
    for (const std::string& path : md::files(folders)) {
        const md::Doc d = md::Doc::load(path);
        std::vector<std::string> found = lint.check(d);
        const auto parts = split(path, "/");
        if (parts.size() == 2 && parts[1] == "README.md" && std::find(MODULES.begin(), MODULES.end(), parts[0]) != MODULES.end())
            for (std::string& m : module_problems(parts[0], d)) found.push_back(std::move(m));
        checks.report(path, found.empty(), found.empty() ? "" : f("{} problem(s)", found.size()));
        problems.insert(problems.end(), found.begin(), found.end());
    }
    if (folders.empty())
        for (const std::string& m : MODULES)
            if (!file_exists(repo_path(m + "/README.md"))) problems.push_back(m + "/README.md is missing"), checks.report(m + "/README.md exists", false);
    for (const std::string& p : problems) print("    - {}", std::string_view(p));
    print("\n{} links into ml and system-design checked{}", lint.sibling_links, lint.skipped_links ? f(", {} skipped (repository not cloned next to this one)", lint.skipped_links) : "");
    if (need) checks.report("the ml and system-design repositories are available", lint.skipped_links == 0);
    return checks.finish();
}
