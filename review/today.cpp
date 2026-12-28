/// Today's practice: a few problems from all the modules you have read, mixed, with new numbers.
///
/// Problems you get right come back after 1, 3, 7, 16, 35 and 70 days. Problems you get wrong come
/// back at the end of the session, with other numbers, and again tomorrow. You are not told which
/// lesson a problem belongs to until you have answered: choosing the method is half of the exercise.
///
///     ./run review/today                        10 problems
///     ./run review/today --read expectation     add a module you have finished reading
///     ./run review/today --module expectation   practise one module now, due or not
///     ./run review/today --core 5               only the first 5 lessons of the core route (see README.md)
///     ./run review/today --stats                what you know, and what comes back when
///
/// The answer line is a calculator: 1/4, 25%, 2^10, sqrt(2600) and 86,400 are all fine.
#include <iostream>
#include <random>

#include "common/args.hpp"
#include "common/term.hpp"
#include "review/all.hpp"
#include "review/schedule.hpp"
#include "tools/modules.hpp"

using namespace review;

namespace {

struct Entry {
    std::string id;
    Kind kind;
};

const Entry& entry(const std::vector<Entry>& all, const std::string& id) {
    return *std::find_if(all.begin(), all.end(), [&](const Entry& e) { return e.id == id; });
}

/// One line from the learner; false when the input has ended.
bool ask(const std::string& prompt, std::string& line) {
    std::cout << prompt << std::flush;
    if (std::getline(std::cin, line)) return true;
    std::cout << "\n";
    return false;
}

std::string link(const std::string& lesson) {
    const auto parts = split(lesson, "#");
    return parts[0] + "/README.md#" + parts[1];
}

enum class Result { right, wrong, quit };

Result pose(const Entry& e, Random& rng, int number, int total) {
    Problem p = e.kind.make(rng);
    print("\n{}\n", bold(f("Problem {} of {}", number, total)));
    for (const std::string& paragraph : split(p.question, "\n"))
        for (const std::string& l : wrap(paragraph, 92)) print("  {}", l);

    bool right = false;
    std::string line;
    if (p.choices.empty()) {
        std::optional<double> x;
        while (!x) {
            if (!ask(f("\n  your answer{}: ", p.unit.empty() ? "" : " in " + p.unit), line) || strip(line) == "q")
                return Result::quit;
            x = typed_answer(p, line);
            if (!x)
                print(
                    "  I can't read that as a number. Examples: 0.25 (with a point), 1/4, 25%, 86,400, 2^10, "
                    "sqrt(2600). ('q' stops.)");
        }
        right = is_right(p, *x);
    } else {
        std::vector<std::string> options = p.choices;
        rng.shuffle(options);
        for (std::size_t i = 0; i < options.size(); ++i) print("    {}) {}", static_cast<char>('a' + i), options[i]);
        while (true) {
            if (!ask("\n  your answer (letter): ", line) || strip(line) == "q") return Result::quit;
            const std::string t = lower(strip(line));
            if (t.size() == 1 && t[0] >= 'a' && t[0] < static_cast<char>('a' + options.size())) {
                right = options[static_cast<std::size_t>(t[0] - 'a')] == p.choices[0];
                break;
            }
            print("  Type one of the letters. ('q' stops.)");
        }
    }
    print("\n  {}  The answer: {}", right ? ansi("32;1", "✔ right") : ansi("31;1", "✘ not yet"), bold(shown_answer(p)));
    for (const std::string& l : split(p.solution, "\n")) print("    {}", l);
    print("  {}", dim("lesson: " + link(e.kind.lesson)));
    return right ? Result::right : Result::wrong;
}

void show_stats(const Progress& p, const std::vector<Entry>& all, i64 day) {
    print("{:18s} {:>6s} {:>5s} {:>6s} {:>6s}   {}", "module", "kinds", "seen", "right", "wrong", "comes back");
    for (const Module& m : all_modules()) {
        int seen = 0, right = 0, wrong = 0, due = 0;
        i64 next = 0;
        for (const Entry& e : all) {
            const auto it = p.cards.find(e.id);
            if (module_of(e.id) != m.name || it == p.cards.end()) continue;
            ++seen;
            right += it->second.right;
            wrong += it->second.wrong;
            due += it->second.due <= day;
            if (next == 0 || it->second.due < next) next = it->second.due;
        }
        const std::string when = !p.read.contains(m.name) ? "not read yet"
                                 : seen == 0              ? "new"
                                 : due                    ? f("{} due now", due)
                                 : next - day == 1        ? "tomorrow"
                                                          : f("in {} days", next - day);
        print("{:18s} {:>6d} {:>5d} {:>6d} {:>6d}   {}", m.name, m.kinds.size(), seen, right, wrong, when);
    }
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Mixed practice from the modules you have read, spread over days.");
    const std::string add = args.str("--read", "", "add a module you have finished reading ('all' for every module)");
    const std::string only = args.str("--module", "", "practise this module now, due or not");
    const i64 core = args.integer("--core", 0, "practise only the first N lessons of the core route");
    const int count = static_cast<int>(args.integer("--count", 10, "problems in this session"));
    const int fresh = static_cast<int>(args.integer("--new", 5, "at most this many kinds you have never seen"));
    const bool stats = args.flag("--stats", "show what you know and stop");
    const i64 seed = args.integer("--seed", -1, "fixed numbers (default: new ones every time)");
    args.done();
    if (core < 0 || core > static_cast<i64>(CORE_LESSONS.size())) {
        eprint("the core route has the lessons 1 to {}", CORE_LESSONS.size());
        return 2;
    }

    std::vector<Entry> all;
    std::vector<std::string> ids, modules;
    for (const Module& m : all_modules()) {
        modules.push_back(m.name);
        for (const Kind& k : m.kinds) {
            all.push_back({m.name + "/" + k.name, k});
            ids.push_back(all.back().id);
        }
    }
    const std::string path = repo_path("review/out/progress.json");
    Progress progress = Progress::load(path);
    const i64 day = today_number();
    const auto mark = [&](const std::string& names) {
        for (const std::string& m : names == "all" ? modules : split(names)) {
            if (std::find(modules.begin(), modules.end(), m) != modules.end())
                progress.read.insert(m);
            else
                print("There is no module '{}'. The modules are: {}", m, join(modules, ", "));
        }
        progress.save(path);
    };

    if (!add.empty()) mark(add);
    if (stats) {
        show_stats(progress, all, day);
        return 0;
    }
    std::string line;
    if (progress.read.empty() && only.empty() && core == 0) {
        print("Which modules have you read? Type their names with spaces between them, or 'all'.\n  {}",
              join(modules, ", "));
        if (!ask("\nread: ", line)) return 0;
        mark(strip(line));
    }

    Random rng(seed >= 0 ? static_cast<std::uint64_t>(seed) : static_cast<std::uint64_t>(std::random_device{}()));
    std::vector<std::string> todo;
    if (!only.empty()) {  // the kinds you have practised least, in a random order
        for (const std::string& id : ids)
            if (module_of(id) == only) todo.push_back(id);
        if (todo.empty()) print("There is no module '{}'. The modules are: {}", only, join(modules, ", "));
        const auto seen = [&](const std::string& id) {
            const auto c = progress.cards.find(id);
            return c == progress.cards.end() ? 0 : c->second.right + c->second.wrong;
        };
        rng.shuffle(todo);
        std::stable_sort(todo.begin(), todo.end(),
                         [&](const std::string& a, const std::string& b) { return seen(a) < seen(b); });
        if (static_cast<int>(todo.size()) > count) todo.resize(static_cast<std::size_t>(count));
    } else if (core > 0) {  // the same schedule, but lessons count as read instead of whole modules
        const std::set<std::string> lessons(CORE_LESSONS.begin(), CORE_LESSONS.begin() + core);
        Progress scope = progress;
        std::vector<std::string> known;
        for (const Entry& e : all) {
            if (!lessons.contains(e.kind.lesson)) continue;
            known.push_back(e.id);
            scope.read.insert(module_of(e.id));
        }
        todo = interleave(pick(scope, known, day, count, fresh));
        if (todo.empty())
            print("Nothing is due today. Read the next lesson of the core route, then use --core {}.", core + 1);
    } else {
        todo = interleave(pick(progress, ids, day, count, fresh));
        if (todo.empty())
            print("Nothing is due today. Read a new module, then add it: ./run review/today --read <module>");
    }

    std::map<std::string, int> tries;
    std::size_t solved = 0, first_try = 0;
    for (std::size_t i = 0; i < todo.size(); ++i) {
        const std::string id = todo[i];
        const Result r = pose(entry(all, id), rng, static_cast<int>(i) + 1, static_cast<int>(todo.size()));
        if (r == Result::quit) break;
        const int attempt = ++tries[id];
        if (attempt == 1 || r == Result::wrong) progress.answered(id, r == Result::right, day);
        progress.save(path);
        solved += r == Result::right;
        first_try += r == Result::right && attempt == 1;
        if (r == Result::wrong && attempt < 3) todo.push_back(id);  // once more at the end, with new numbers
    }
    if (!tries.empty())
        print("\n{} of {} kinds right at the first try, {} solved in the end. See you tomorrow: ./run review/today",
              first_try, tries.size(), solved);
}
