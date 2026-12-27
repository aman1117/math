/// One complete estimate, one step at a time: how big is a URL shortener? The numbers are those of
/// the interview design system-design/interviews/01-url-shortener.md.
///
///   step 1  write down every number with its unit
///   step 2  multiply so that the units cancel
///   step 3  the same in your head: one digit and a power of ten
///   step 4  machines are sized for the busiest moment
///   step 5  bytes: storage uses the average, the network uses bits
///   step 6  is the size believable? come from another side
///   step 7  which guess matters most?
///
///     ./run units/estimate_visual                    (press Enter to go to the next step)
///     ./run units/estimate_visual --links 5 --peak 10
#include <algorithm>
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "units/day.hpp"
#include "units/units.hpp"

using namespace lab;
using namespace units;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// A number as one digit times a power of ten: 86,400 -> 9 and 4.
struct Rough {
    int digit, zeros;
};
Rough rough(double x) {
    const int zeros = static_cast<int>(std::floor(std::log10(x) + 1e-12));
    const int digit = static_cast<int>(std::lround(x / std::pow(10.0, zeros)));
    return digit == 10 ? Rough{1, zeros + 1} : Rough{digit, zeros};
}
std::string text(Rough r) { return (r.digit == 1 ? "" : f("{} × ", r.digit)) + f("10^{}", r.zeros); }

/// A number as you would type it: 1,000,000 or 0.5.
std::string plain(double x) { return x >= 1000 || x == std::floor(x) ? f("{:,.0f}", x) : f("{:.4g}", x); }

double servers(double clicks_per_second, double peak, double per_server) {
    return std::max(1.0, std::ceil(clicks_per_second * peak / (per_server * 0.7) - 1e-9));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Estimate a URL shortener step by step.");
    const double links = args.real("--links", 100, "new links per day, in millions");
    const double clicks = args.real("--clicks", 100, "clicks per link");
    const double bytes = args.real("--bytes", 500, "bytes stored per link");
    const double peak = args.real("--peak", 3, "busiest moment divided by the average (1 to 15)");
    const double server = args.real("--server", 20000, "clicks per second that one server answers");
    args.done();
    for (const double x : {links, clicks, bytes, server})
        if (!(x >= 0.001 && x <= 1e6)) {
            eprint("  --links (in millions), --clicks, --bytes and --server must be from 0.001 to 1,000,000.");
            return 2;
        }
    if (!(peak >= 1 && peak <= 15)) {
        eprint("  --peak must be from 1 to 15: the busiest moment is never below the average.");
        return 2;
    }
    const std::string L = plain(links) + " M link/day", C = plain(clicks) + " click/link", B = plain(bytes) + " B/link";

    print("STEP 1: write down what you know, every number with its unit.\n");
    print("  new links                     {}", bold(L));
    print("  clicks                        {}", bold(C));
    print("  stored for one link           {}", bold(B));
    print("  sent for one click            {}", bold("500 B/click"));
    print("  busiest moment                {} × the average", bold(f("{:g}", peak)));
    print("  one server                    {}, and it should be at most 70% busy", bold(plain(server) + " click/s"));
    print("\n  Before you go on: how many clicks per second is that, roughly?");
    print("  1 thousand, 100 thousand or 10 million?");
    next_step();

    const Chain rate = chain({L, C, "/ 86,400 s/day"});
    const double per_second = result(rate).value;
    print("STEP 2: multiply so that the units cancel. You want clicks per second: click/s.\n");
    print("{}\n", picture(rate));
    print("  \"link\" stands above and below the line, so it cancels. So does \"day\".");
    print("  What is left is click/s, the unit you wanted.\n");
    print("  What if you multiply by 86,400 instead? The units complain:");
    print("  {}. Nobody can say what that means,", red(shown(result(chain({L, C, "86,400 s/day"})))));
    print("  so the formula must be wrong.");
    next_step();

    const Rough a = rough(links * 1e6), b = rough(clicks);
    const double head = a.digit * b.digit * std::pow(10.0, a.zeros + b.zeros - 5);
    print("STEP 3: now without a calculator. One digit and a power of ten are enough.\n");
    print("  {} M ≈ {},   {} ≈ {},   86,400 ≈ 10^5\n", plain(links), text(a), plain(clicks), text(b));
    const auto signed_text = [](int n) { return (n < 0 ? "−" : "") + std::to_string(std::abs(n)); };
    print("  Digits:   {} · {} = {}        Zeros:   {} + {} − 5 = {}", a.digit, b.digit, a.digit * b.digit, a.zeros,
          b.zeros < 0 ? "(" + signed_text(b.zeros) + ")" : signed_text(b.zeros), signed_text(a.zeros + b.zeros - 5));
    print("  Together: {} click/s\n", bold(number_text(head)));
    print("  exact    {:>12s}  {}", plain(per_second), bar(per_second, std::max(per_second, head), 40));
    print("  in head  {:>12s}  {}", plain(head), green(bar(head, std::max(per_second, head), 40)));
    print("\n  The day has 86,400 seconds, not 100,000. This rounding alone makes every rate");
    print("  14% too small. Say it once and go on: the other numbers are far less certain.");
    next_step();

    const double needed = servers(per_second, peak, server), naive = servers(per_second, 1, server / 0.7);
    print("STEP 4: machines must survive the busiest moment, not the average one.\n");
    print("  peak          {:g} × {} = {} click/s", peak, plain(per_second), bold(plain(peak * per_second)));
    print("  one server    {} click/s × 70% = {} click/s", plain(server), plain(0.7 * server));
    print("  servers       {} / {} = {:.1f}, rounded up: {}\n", plain(peak * per_second), plain(0.7 * server),
          peak * per_second / (0.7 * server), green(plain(needed)));
    print("  With the average you would have bought {}. A made-up day shows what happens then", red(plain(naive)));
    print("  (green: they can carry it, red: they cannot):\n");
    const std::vector<double> day = day_curve(peak);
    const double capacity = naive * server / per_second;  // in units of the average load
    for (int h = 0; h < 24; h += 2) {
        const double load = day[static_cast<std::size_t>(h)];
        const int width = static_cast<int>(std::lround(load / peak * 50)),
                  fits = static_cast<int>(std::lround(std::min(load, capacity) / peak * 50));
        print("  {:02d}:00 {}{}", h, green(repeat("█", fits)), red(repeat(dim("x") == "x" ? "▒" : "█", width - fits)));
    }
    print("\n  Overloaded in {} of 24 hours, every day.", red(f("{}", moments_above(day, capacity))));
    next_step();

    const Chain storage = chain({L, B, "365 day/year", "3"});
    const Chain network = chain({plain(peak * per_second) + " click/s", "500 B/click", "8 bit/B"});
    print("STEP 5: the same links and clicks, now as bytes. We keep 3 copies of every link.\n");
    print("{}\n", picture(storage));
    print("  Storage piles up all year, so it needs the average, not the peak.");
    print("  The network must carry the peak, and networks are sold in bits:\n");
    print("{}\n", picture(network));
    const bool big = result(storage).value > 8e12, wide = result(network).value > 1e10;
    print("  So what? {}", wide ? "That is more than one network card of 10 Gbit/s."
                                : "One network card carries 10 Gbit/s: the network is no problem.");
    print("  {}", big ? "One machine holds a few TB: the links need many machines, more every year."
                      : "One machine can hold a few TB: the links of a year fit on one.");
    next_step();

    const double bitly = result(chain({"100 G click/year", "/ 31,536,000 s/year"})).value;
    print("STEP 6: is the size believable? Come from another side.\n");
    print("  Bitly, a real and large service, reports for one YEAR: over 100 billion clicks and");
    print("  scans, and over 2 billion new links and QR codes (its About page, December 2026).\n");
    print("{}\n", picture(chain({"100 G click/year", "/ 31,536,000 s/year"})));
    print("  clicks per second    {}. Ours: {}, that is {:.3g} times Bitly.", plain(bitly), plain(per_second),
          per_second / bitly);
    print("  clicks per link      100 / 2 = 50. Ours: {}.\n", plain(clicks));
    print("  A check like this finds a wrong ASSUMPTION. Going through your own numbers again only");
    print("  finds a wrong multiplication.");
    next_step();

    print("STEP 7: which guess should you worry about? Change one at a time and keep the others.\n");
    struct Guess {
        std::string name, could_be;
        double fewest, most;  // servers
        std::string advice;
    };
    const double calm = std::min(2.0, peak), busy = std::max(10.0, peak);
    const std::vector<Guess> guesses = {
        {"clicks per link", plain(clicks / 2) + " to " + plain(clicks * 2), servers(per_second / 2, peak, server),
         servers(per_second * 2, peak, server), "ask how many clicks an old link has today"},
        {"peak / average", plain(calm) + " to " + plain(busy), servers(per_second, calm, server),
         servers(per_second, busy, server), "ask which events bring everybody at once"},
        {"one server (click/s)", plain(server / 2) + " to " + plain(server * 2.5),
         servers(per_second, peak, server * 2.5), servers(per_second, peak, server / 2), "run a load test"}};
    const Guess* widest = &guesses[0];
    double most = needed;
    for (const Guess& g : guesses) {
        most = std::max(most, g.most);
        if (g.most - g.fewest > widest->most - widest->fewest) widest = &g;
    }
    print("  {:<22s} {:>18s} {:>16s}", "guess", "could be", "servers");
    for (const Guess& g : guesses) {
        const int from = static_cast<int>(std::lround(g.fewest / most * 34)),
                  to = std::max(from + 1, static_cast<int>(std::lround(g.most / most * 34)));
        print("  {:<22s} {:>18s} {:>16s}  {}{}", g.name, g.could_be, plain(g.fewest) + " to " + plain(g.most),
              repeat(" ", from), yellow(repeat("█", to - from)));
    }
    print("\n  In a product every factor has the same power: twice the factor, twice the result");
    print("  (or half of it, if you divide by the factor, as by the clicks of one server).");
    if (widest->most == widest->fewest) {
        print("  Here no guess matters: one server is enough in every case.");
    } else {
        print("  So the guess you know LEAST decides, not the largest number. Here it is \"{}\":", widest->name);
        print("  {}.", widest->advice);
    }
    print("\nNow do the video site in units/README.md (\"Fermi estimates\") with pen and paper.");
}
