/// Every up/down state of a small system, one per line. Some app servers, any one of them is enough,
/// all use the same database. How often does the whole system work?
///
/// The list is the truth. Below it stands the short formula for series and parallel, once for the
/// right picture (one database) and once for the wrong one (every app server has its own database).
///
///     ./run reliability/states
///     ./run reliability/states --copies 3 --app 0.9 --database 0.99
#include "common/args.hpp"
#include "common/term.hpp"
#include "reliability/models.hpp"

using namespace lab;
using namespace reliability;

namespace {

void result(const std::string& what, double up) {
    print("  {:<58s} {:>9.4%}  down {:>8.2f} h a year", what, up, (1 - up) * HOURS_PER_YEAR);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "List every up/down state of some app servers that share one database.");
    const int copies = static_cast<int>(args.integer("--copies", 2, "number of app servers, 1 to 5; one is enough"));
    const double app = args.real("--app", 0.99, "share of time that one app server is up");
    const double database = args.real("--database", 0.999, "share of time that the database is up");
    args.done();
    if (copies < 1 || copies > 5 || !(app >= 0 && app <= 1 && database >= 0 && database <= 1)) {
        eprint("--copies must be 1 to 5, the other two are shares between 0 and 1");
        return 2;
    }

    print("{} app server{} (up {:.4g}% of the time, one is enough) and one database (up {:.4g}%).\n", copies,
          copies > 1 ? "s" : "", app * 100, database * 100);
    std::string head;
    for (int i = 1; i <= copies; ++i) head += f("  app {}", i);
    print("{}  database   chance of this state   the system", head);
    double works = 0, all = 0;
    for (int state = 0; state < 2 << copies; ++state) {  // the bits of 0, 1, 2, ... say which parts are down
        std::string line;
        double chance = 1;
        int apps_up = 0;
        for (int i = 0; i < copies; ++i) {
            const bool up = !(state >> (copies - i) & 1);
            chance *= up ? app : 1 - app;
            apps_up += up;
            line += "  " + (up ? green("up   ") : red("down "));
        }
        const bool db_up = !(state & 1), ok = db_up && apps_up > 0;
        chance *= db_up ? database : 1 - database;
        all += chance;
        if (ok) works += chance;
        print("{}  {}       {:>16.6%}   {}", line, db_up ? green("up   ") : red("down "), chance,
              ok ? green("works") : red("fails"));
    }
    print("\n  All chances together: {:.4%}. The lines that work: {}.\n", all, bold(f("{:.4%}", works)));

    const double own = app * database;  // one app server with a database of its own
    const double wrong = parallel(std::vector<double>(static_cast<std::size_t>(copies), own));
    result("the list (the truth):", works);
    result("formula, one database in series with the app servers:",
           series({parallel(std::vector<double>(static_cast<std::size_t>(copies), app)), database}));
    result("formula, a separate database for every app server:", wrong);
    if (wrong > works) {
        print("\n  The wrong picture promises {:.3g} times less downtime. The formula is right, the picture is not:",
              (1 - works) / (1 - wrong));
        print("  the app servers don't fail independently, because they share the database.");
    }
    print("\nWhat would help?");
    result("one more app server:", database * parallel(std::vector<double>(static_cast<std::size_t>(copies) + 1, app)));
    result("a second, independent database:",
           parallel({database, database}) * parallel(std::vector<double>(static_cast<std::size_t>(copies), app)));
}
