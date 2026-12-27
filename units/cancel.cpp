/// Check your own estimate: type its factors with their units and see what cancels. A factor that
/// starts with "/" is divided. If a unit is left over that you did not want, the formula is wrong.
///
///     ./run units/cancel "300 GB" "8 bit/B" "/ 60 Mbit/s" "/ 3600 s/h"     copy a database
///     ./run units/cancel "300 GB" "/ 60 Mbit/s"                            the 8 is missing: the units notice
///     ./run units/cancel "100 M link/day" "100 click/link" "/ 86400 s/day"
///     ./run units/cancel "500 M user" "10 load/user/day" "20 KB/load" "8 bit/B" "/ 86400 s/day"
///
/// Any word can be a unit. Known prefixes: K, M, G, T, P for B and bit (or b), m, µ, n for s; and "100 M" is
/// 100 million. The program does no conversion for you: 3,600 s/h or 8 bit/B is a factor to type.
#include "common/args.hpp"
#include "units/units.hpp"

using namespace lab;
using namespace units;

namespace {

/// Two units that measure the same kind of thing should not both survive.
void hints(const Unit& left) {
    struct Pair {
        const char *one, *other, *factor;
    };
    for (const Pair& p : {Pair{"bit", "B", "8 bit/B"},
                          {"s", "min", "60 s/min"},
                          {"s", "h", "3600 s/h"},
                          {"s", "day", "86400 s/day"},
                          {"s", "year", "31536000 s/year"},
                          {"min", "h", "60 min/h"},
                          {"min", "day", "1440 min/day"},
                          {"h", "day", "24 h/day"},
                          {"h", "month", "730 h/month"},
                          {"day", "year", "365 day/year"}})
        if (left.count(p.one) && left.count(p.other))
            print("  {} {} and {} are both left. Add the factor \"{}\" or \"/ {}\", whichever cancels.",
                  yellow("Hint:"), p.one, p.other, p.factor, p.factor);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Multiply numbers that carry units, and see which units cancel.");
    std::vector<std::string> typed = args.positional("factor ...", "like \"300 GB\", \"8 bit/B\" or \"/ 60 Mbit/s\"");
    args.done();
    if (typed.empty()) typed = {"300 GB", "8 bit/B", "/ 60 Mbit/s", "/ 3600 s/h"};
    try {
        const Chain c = chain(typed);
        print("\n{}\n", picture(c));
        print("  {:<28s} {}", "step by step", "so far");
        for (std::size_t i = 0; i < c.size(); ++i) {
            const std::string t = strip(typed[i]);
            print("  {:<28s} {}", c[i].divide ? "÷ " + strip(t.substr(1)) : (i ? "× " : "  ") + t,
                  shown(result(Chain(c.begin(), c.begin() + static_cast<std::ptrdiff_t>(i) + 1))));
        }
        const Quantity r = result(c);
        print("\n  Result: {}. Is \"{}\" the unit you wanted?", green(shown(r)),
              r.unit.empty() ? "a plain number" : unit_text(r.unit));
        hints(r.unit);
    } catch (const std::exception& e) {
        eprint("  {}", e.what());
        return 2;
    }
}
