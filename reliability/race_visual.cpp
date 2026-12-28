/// Failure against repair: how disks that die after 100 days keep a file for many years. One step
/// at a time.
///
///   step 1  one copy is left: the repair races against the next death
///   step 2  the life of one file with two copies, race after race
///   step 3  how long does it last on average? rounds × time per round
///   step 4  a third copy: climbing a ladder that throws you back
///   step 5  real disks: 2% die per year
///   step 6  something that destroys all copies at once
///
///     ./run reliability/race_visual                    (press Enter to go to the next step)
///     ./run reliability/race_visual --repair 10        a repair takes 10 days instead of 1
///     ./run reliability/race_visual --dies 50 --seed 7
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "reliability/models.hpp"

using namespace lab;
using namespace reliability;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 86));
}

std::string days(double x) { return f("{:,.{}f} days", x, x < 100 ? 2 : x < 1000 ? 1 : 0); }
std::string span(double x) { return f("{:g} day{}", x, x == 1 ? "" : "s"); }
/// "101", but "3.5" for small numbers.
std::string times(double x) { return f("{:,.{}f}", x, x < 10 ? 1 : 0); }
std::string nines(double rate) { return f("{:.1f}", -std::log10(-std::expm1(-rate))); }

/// How many nines does a file have after one year, for a repair time in hours and 2, 3, 4 copies?
void nines_table(double common) {
    print("  {:>16s} {:>10s} {:>10s} {:>10s}", "a repair takes", "2 copies", "3 copies", "4 copies");
    const std::vector<std::pair<std::string, double>> rows = {
        {"1 week", 168}, {"1 day", 24}, {"6 hours", 6}, {"1 hour", 1}};
    for (const auto& [name, hours] : rows) {
        std::string line;
        for (const int r : {2, 3, 4})
            line += f(" {:>10s}", nines(loss_rate(copies(r, 0.02, HOURS_PER_YEAR / hours)) + common));
        print("  {:>16s}{}", name, line);
    }
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "How long does a file live on disks that die and are repaired?");
    const double lives = args.real("--dies", 100, "a disk dies after so many days, on average");
    const double repair = args.real("--repair", 1, "a repair takes so many days, on average");
    const i64 seed = args.integer("--seed", 1, "another seed gives other deaths");
    args.done();
    if (!(lives > 0 && repair > 0 && lives / repair <= 1000)) {
        eprint("both times must be positive, and a disk may live at most 1000 times as long as a repair takes");
        return 2;
    }
    Random rng(seed);
    const double fail = 1 / lives, back = 1 / repair, lose = fail / (fail + back);

    print("STEP 1: a file has two copies, and one disk has just died. Two clocks are running.\n");
    print("  A disk lives {} on average. A repair (a new copy on another disk) takes {} on average.", span(lives),
          span(repair));
    print("  If the repair is done first, all is well. If the other disk dies first, the file is gone.");
    print("  Before you go on: how many of 100 such races do you lose?\n");
    print("  {:>6s} {:>20s} {:>24s}", "race", "repair done after", "other disk dies after");
    int lost = 0;
    const int races = 100000;
    for (int i = 1; i <= races; ++i) {
        const double r = rng.expovariate(back), d = rng.expovariate(fail);
        lost += d < r;
        if (i <= 8) print("  {:>6d} {:>20s} {:>24s}   {}", i, days(r), days(d), d < r ? red("LOST") : green("saved"));
    }
    print("\n  {:,} races: {:,} lost, that is 1 in {}.", races, lost,
          times(static_cast<double>(races) / std::max(lost, 1)));
    print("  A rate says how often something happens per day: 1/{:g} for a repair, 1/{:g} for a death.", repair, lives);
    print("  Each clock wins in proportion to its rate, so you lose");
    print("      {:.3g} / ({:.3g} + {:.3g}) = {} of the races: 1 in {}.", fail, fail, back, green(f("{:.3g}", lose)),
          times(1 / lose));
    next_step();

    print("STEP 2: the whole life of one file with two copies.\n");
    const Group two = copies(2, fail, back);
    const auto events = life(rng, two);
    const std::size_t rounds = events.size() / 2;  // the first death of a round, and how its race ends
    for (std::size_t k = 0; k < rounds; ++k) {
        const Event &first = events[2 * k], &second = events[2 * k + 1];
        if (k == 4 && rounds > 6) print("  {:>14s}  ... {} more races, all saved ...", "", rounds - 5);
        if (k >= 4 && k + 1 < rounds && rounds > 6) continue;
        print("  {:>14s}  disk {} dies.   {}", f("day {:,.1f}", first.time), first.disk == 0 ? "A" : "B",
              second.died ? red(f("After {} disk {} dies too: the file is LOST.", days(second.time - first.time),
                                  second.disk == 0 ? "A" : "B"))
                          : green(f("Repaired after {}.", days(second.time - first.time))));
    }
    print("\n  This file lived {} ({:,.1f} years) and won {} race{} before it lost one.", days(events.back().time),
          events.back().time / 365, rounds - 1, rounds == 2 ? "" : "s");
    next_step();

    const double wait = 1 / (2 * fail), race = 1 / (fail + back);
    print("STEP 3: how long does a file with two copies live on average?\n");
    print("  Wait for the first death. Two disks can die, so it comes twice as soon:   {:>14s}", days(wait));
    print("  Then the race, until one of the two clocks rings:                         {:>14s}", days(race));
    print("  One round:                                                                {:>14s}", days(wait + race));
    print("  Rounds until a race is lost, if you lose 1 in {:<6s}                      {:>14s}\n",
          times(1 / lose) + ":", times(1 / lose));
    const double mean = mean_time_to_loss(two);
    print("  {} × {} = {}, about {:,.1f} years.", times(1 / lose), days(wait + race), green(days(mean)), mean / 365);
    double sum = 0;
    const int files = 20000;
    for (int i = 0; i < files; ++i) sum += life(rng, two).back().time;
    print("  {:,} simulated files lived {} on average.", files, days(sum / files));
    print("  Without any repair it would be {} + {} = {}.", days(wait), days(lives), days(wait + lives));
    next_step();

    print("STEP 4: a third copy. To lose the file, three steps up are needed, and every repair is a");
    print("step down.\n");
    print("  {:<22s} {:>16s} {:>18s} {:>13s} {:>22s}", "climb", "next death", "next repair", "repair wins",
          "average time to climb");
    const Group three = copies(3, fail, back);
    const auto steps = climbs(three);
    for (int i = 0; i < 3; ++i) {
        const double up = (3 - i) * fail, down = i * back;
        print("  {:<22s} {:>16s} {:>18s} {:>13s} {:>22s}", f("{} lost → {} lost", i, i + 1), f("{:.3g} per day", up),
              i ? f("{:.3g} per day", down) : "-", i ? f("{:.1%}", down / (up + down)) : "-",
              days(steps[static_cast<std::size_t>(i)]));
    }
    const double mean3 = mean_time_to_loss(three);
    print("\n  Together {}, about {} years: {} times as long as with two copies.", green(days(mean3)),
          times(mean3 / 365), times(mean3 / mean));
    print("  You pay for one copy more. If repairs are much faster than deaths, the new factor is about");
    print("  2/3 × repair rate / death rate.");
    print("  The time of the last climb contains all the falls back to the bottom. That is why it is so long.");
    next_step();

    print("STEP 5: real disks. About 2% of them die per year. How many nines does a file get?");
    print("(11 nines means: in one year you lose 1 of 100,000,000,000 files.)\n");
    nines_table(0);
    print("\n  Read one column from top to bottom: a faster repair is worth more with more copies. With 3");
    print("  copies you must lose two races in a row to lose the file, with 4 copies three, and a faster");
    print("  repair makes each lost race rarer. With 3 copies and a repair within 6 hours the calculation");
    print("  gives almost {}.", green("the famous 11 nines"));
    next_step();

    print("STEP 6: the same table, but once in a million years something destroys all copies of a file");
    print("at the same moment: a bug, a wrong command, a fire in the only building.\n");
    nines_table(1e-6);
    print("\n  {} The races don't matter any more, and neither do more copies or", bold("Never more than 6 nines."));
    print("  faster repairs. All the nines of step 5 came from one assumption: that the disks die");
    print("  independently of each other. Protect the files against the other events with other tools:");
    print("  different buildings, old versions, a delayed delete, a backup that you have tested.");
    print("\nNow read \"Durability: failure against repair\" in reliability/README.md again.");
}
