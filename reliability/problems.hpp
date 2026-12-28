#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>

#include "common/stats.hpp"
#include "review/problem.hpp"

namespace reliability {

using namespace lab;
using review::Problem;

/// One of a few values, as a number.
inline double one_of(Random& rng, const std::vector<double>& values) { return rng.choice(values); }
inline int number(Random& rng, int from, int to) { return static_cast<int>(rng.randint(from, to)); }

// ---------------------------------------------------------------- availability and nines

inline Problem allowed_downtime(Random& rng) {
    const double up = one_of(rng, {99, 99.5, 99.8, 99.9, 99.95, 99.99});
    const int days = number(rng, 7, 90);
    const double x = (100 - up) / 100 * days * 1440;
    return {f("A service promises to work {:g}% of the time. How many minutes may it be down in {} days?", up, days), x,
            "min",
            f("It may be down {:g}% of the time, that is a share of {:g}.\n{} days have {} × 1,440 = {:,} "
              "minutes.\n{:g} × {:,} = {:.4g} minutes",
              100 - up, (100 - up) / 100, days, days, days * 1440, (100 - up) / 100, days * 1440, x)};
}

inline Problem repair_time(Random& rng) {
    const int runs = number(rng, 10, 90) * 10, repair = number(rng, 1, 9);
    const double x = 8760.0 * repair / (runs + repair);
    return {f("A server runs for {} hours on average before it fails. A repair takes {} hours on average. How many "
              "hours is it down per year (8,760 hours)?",
              runs, repair),
            x, "h",
            f("One cycle lasts {} + {} = {} hours, and {} of them are down.\nShare of time down: {} / {} = "
              "{:.4g}\n{:.4g} × 8,760 = {:.4g} hours",
              runs, repair, runs + repair, repair, repair, runs + repair, x / 8760, x / 8760, x)};
}

inline Problem failures_of_a_crowd(Random& rng) {
    const int years = number(rng, 2, 12), machines = number(rng, 2, 60) * 100;
    const double x = years * 8760.0 / machines;
    return {f("One GPU fails about once in {} years. A training job uses {:,} of them and stops whenever one fails. "
              "How many hours are there between two stops, on average? (A year has 8,760 hours.)",
              years, machines),
            x, "h",
            f("The rates of all GPUs add up: {:,} failures in {} years.\n{} years are {:,} hours.\n{:,} / {:,} = "
              "{:.4g} hours",
              machines, years, years, years * 8760, years * 8760, machines, x)};
}

// ---------------------------------------------------------------- series and parallel

inline Problem chain_downtime(Random& rng) {
    const int parts = number(rng, 2, 12);
    const double up = one_of(rng, {99.5, 99.8, 99.9, 99.95}), all = std::pow(up / 100, parts), x = (1 - all) * 8760;
    return {f("A request needs {} services, and each one is up {:g}% of the time. They fail independently. How many "
              "hours per year (8,760 hours) is at least one of them down?",
              parts, up),
            x, "h",
            f("All are up {:g}^{} = {:.6f} of the time.\nSo at least one is down {:.6f} of the time: {:.6f} × 8,760 = "
              "{:.4g} hours\n(Shortcut: {} × {:.3g}% = {:.3g}% down.)",
              up / 100, parts, all, 1 - all, 1 - all, x, parts, 100 - up, parts * (100 - up)),
            0.03};
}

inline Problem copies_down(Random& rng) {
    const int copies = number(rng, 2, 3), down = number(rng, 1, 12);
    const double share = std::pow(down / 100.0, copies), x = share * 525600;
    return {f("Each of {} copies of a service is down {}% of the time, independently of the others. One copy is "
              "enough. How many minutes per year (525,600 minutes) is the service down?",
              copies, down),
            x, "min",
            f("It is down only while {} are down: {:g}^{} = {:.{}f} of the time.\n{:.{}f} × 525,600 = {:.4g} minutes",
              copies == 2 ? "both" : "all 3", down / 100.0, copies, share, 2 * copies, share, 2 * copies, x)};
}

inline Problem majority(Random& rng) {
    const int down = number(rng, 1, 25);
    const double u = down / 100.0, x = 100 * (3 * u * u * (1 - u) + u * u * u);
    return {f("A database needs 2 of its 3 nodes. Each node is down {}% of the time, independently of the others. What "
              "percentage of the time is the database down?",
              down),
            x, "%",
            f("It is down if two or three nodes are down.\nExactly two: 3 choices × {:g}² × {:g} = {:.6f}\nAll three: "
              "{:g}³ = {:.6f}\nTogether {:.6f}, that is {:.4g}%",
              u, 1 - u, 3 * u * u * (1 - u), u, u * u * u, x / 100, x)};
}

inline Problem pieces_after_a_zone(Random& rng) {
    const int zones = number(rng, 3, 6), per_zone = number(rng, 2, 6), n = zones * per_zone;
    const int extra = number(rng, 0, std::min(3, n - per_zone - 2)),
              needed = n - per_zone - extra;  // at least 2 are needed
    return {f("A file is cut into {} pieces, and any {} of them are enough to rebuild it. The pieces are spread evenly "
              "over {} zones. One zone burns down. How many more pieces can the file lose and still be rebuilt?",
              n, needed, zones),
            static_cast<double>(extra), "",
            f("The file survives {} − {} = {} losses.\nThe zone held {} / {} = {} pieces.\n{} − {} = {}", n, needed,
              n - needed, n, zones, per_zone, n - needed, per_zone, extra)};
}

// ---------------------------------------------------------------- spare capacity

inline Problem survive_a_zone(Random& rng) {
    const int zones = number(rng, 2, 6), spares = number(rng, 0, 2), need = number(rng, 10, 120);
    const int per_zone = (need + zones - 2) / (zones - 1), x = zones * per_zone + spares;
    return {f("At peak you need {} servers. They run in {} zones of the same size, and the loss of one whole zone must "
              "not hurt. {}How many servers do you buy?",
              need, zones, spares ? f("In addition you want {} spare{}. ", spares, spares > 1 ? "s" : "") : ""),
            static_cast<double>(x), "servers",
            f("The other {} zone{} must carry everything: {} / {} = {:.4g}{} per zone.\n{} zones × {} = {}{}",
              zones - 1, zones > 2 ? "s" : "", need, zones - 1, static_cast<double>(need) / (zones - 1),
              need % (zones - 1) ? f(", rounded up {}", per_zone) : "", zones, per_zone, zones * per_zone,
              spares ? f(", plus {} = {}", spares, x) : ""),
            0.001};
}

inline Problem busy_after_a_loss(Random& rng) {
    const int zones = number(rng, 2, 8), busy = number(rng, 20, 90 * (zones - 1) / zones);
    const double x = static_cast<double>(busy) * zones / (zones - 1);
    return {f("{} regions share the traffic equally, and their servers are {}% busy. One region dies and the others "
              "take over its traffic. How busy are they now?",
              zones, busy),
            x, "%",
            f("The same work on {} instead of {} regions: factor {} / {}.\n{}% × {} / {} = {:.4g}%", zones - 1, zones,
              zones, zones - 1, busy, zones, zones - 1, x)};
}

// ---------------------------------------------------------------- failures that come together

inline Problem common_cause(Random& rng) {
    const int own = number(rng, 1, 4), pushes = number(rng, 2, 40);
    const double c = pushes / 43200.0, p = own / 100.0, x = (c + (1 - c) * p * p) * 43200;
    return {
        f("Two copies of a service are each down {}% of the time for their own reasons, independently. In addition a "
          "bad configuration push stops both at once, for {} minutes in 30 days (43,200 minutes). How many minutes in "
          "30 days are both down?",
          own, pushes),
        x, "min",
        f("By chance: {:g}² = {:g} of the time, {:g} × 43,200 = {:.4g} minutes.\nBy the common cause: {} "
          "minutes.\nTogether about {:.4g} minutes. (The minutes in which both reasons meet are too few to matter.)",
          p, p * p, p * p, p * p * 43200, pushes, p * p * 43200 + pushes),
        0.03};
}

inline Problem shared_database(Random& rng) {
    const int app = number(rng, 1, 6);
    const double database = one_of(rng, {0.05, 0.1, 0.2, 0.3, 0.5}), a = app / 100.0, d = database / 100;
    const double up = (1 - a * a) * (1 - d), x = (1 - up) * 8760;
    return {f("Two app servers are down {}% of the time each, and one of them is enough. Both use the same database, "
              "which is down {:g}% of the time. All three fail independently. How many hours per year (8,760 hours) is "
              "the service down?",
              app, database),
            x, "h",
            f("The pair is up 1 − {:g}² = {:.4f} of the time.\nThe database is ONE box in series: {:.4f} × {:.4f} = "
              "{:.5f}\nDown: {:.5f} × 8,760 = {:.4g} hours",
              a, 1 - a * a, 1 - a * a, 1 - d, up, 1 - up, x),
            0.03};
}

inline Problem what_helps(Random& rng) {
    const int copies = number(rng, 3, 6);
    const std::vector<std::string> shared = {"network switch", "power line", "DNS server", "load balancer"};
    const std::string& part = rng.choice(shared);
    return {f("{} copies of a service hang on one {}. Each copy is down 1% of the time, the {} 0.05% of the time. What "
              "reduces the downtime most?",
              copies, part, part),
            0,
            "",
            f("All {} copies are down together for only 0.01^{} of the time. Practically all downtime comes from the "
              "{}. It is a floor that no number of copies gets below.",
              copies, copies, part),
            0.02,
            {f("A second, independent {}.", part), "Two more copies.", "Copies that are down only 0.5% of the time.",
             "A faster restart of the copies."}};
}

// ---------------------------------------------------------------- error budgets

inline Problem burn_rate(Random& rng) {
    const double allowed = one_of(rng, {0.05, 0.1, 0.5, 1}), times = number(rng, 3, 60) / 2.0, errors = allowed * times,
                 x = 720 / times;
    return {f("You promise that {:g}% of all requests succeed, counted over 30 days (720 hours). Now {:g}% of the "
              "requests fail. After how many hours is the error budget of the whole 30 days gone?",
              100 - allowed, errors),
            x, "h",
            f("Allowed: {:g}% errors. The burn rate is {:g} / {:g} = {:g}.\nThe budget lasts 720 / {:g} = {:.4g} hours",
              allowed, errors, allowed, times, times, x)};
}

inline Problem budget_of_an_incident(Random& rng) {
    const double allowed = one_of(rng, {0.1, 0.5, 1});
    const int minutes = number(rng, 2, 24) * 5, errors = number(rng, 2, 50);
    const double x = 100 * errors * minutes / (allowed * 43200);
    return {f("You promise {:g}% good requests over 30 days (43,200 minutes). An incident lasts {} minutes, and {}% of "
              "the requests fail. What percentage of the error budget does it use? (The traffic is steady.)",
              100 - allowed, minutes, errors),
            x, "%",
            f("Burn rate: {} / {:g} = {:.4g}.\nShare of the period: {} / 43,200 = {:.4g}\n{:.4g} × {:.4g} = {:.4g}, "
              "that is {:.4g}%",
              errors, allowed, errors / allowed, minutes, minutes / 43200.0, errors / allowed, minutes / 43200.0,
              x / 100, x)};
}

inline Problem alarm_level(Random& rng) {
    const int window = static_cast<int>(one_of(rng, {1, 2, 3, 4, 6, 8, 12, 24}));
    const int used = number(rng, window / 6 + 1, 20);  // always faster than the budget allows: a burn rate above 1
    const double x = used / 100.0 * 720 / window;
    return {f("An alarm should ring when {}% of a 30-day error budget (720 hours) is used within {} hour{}. Which burn "
              "rate is that?",
              used, window, window > 1 ? "s" : ""),
            x, "",
            f("Budget used = burn rate × window / period. Solve for the burn rate:\n{:g} × 720 / {} = {:.4g}",
              used / 100.0, window, x)};
}

// ---------------------------------------------------------------- retries

inline Problem attempts_per_request(Random& rng) {
    const int k = number(rng, 2, 4), fail = number(rng, 2, 18) * 5;
    const double p = fail / 100.0, x = (1 - std::pow(p, k)) / (1 - p);
    std::string sum = "1";
    for (int j = 1; j < k; ++j) sum += f(" + {:.4g}", std::pow(p, j));
    return {f("A call fails with probability {}%, independently each time. A client tries at most {} times. How many "
              "calls does one request cost on average?",
              fail, k),
            x, "calls",
            f("The next attempt happens only if all attempts before it failed:\n{} = {:.4g} calls", sum, x)};
}

inline Problem layers_of_retries(Random& rng) {
    const int layers = number(rng, 2, 6), retries = number(rng, 1, 4), extra = number(rng, 1, 5);
    const double one = std::pow(retries + 1, layers), x = one * extra;
    return {f("A request goes through {} services in a row and ends at a database. Every service tries a failed call "
              "again, up to {} more time{}. The database is dead. How many calls does it get for {} click{}?",
              layers, retries, retries > 1 ? "s" : "", extra, extra > 1 ? "s" : ""),
            x, "calls",
            f("{} mean{} {} attempts. Every service multiplies the calls by {}:\n{}^{} = {:,.0f} calls per click{}",
              retries > 1 ? f("{} retries", retries) : "1 retry", retries > 1 ? "" : "s", retries + 1, retries + 1,
              retries + 1, layers, one, extra > 1 ? f(", {:,.0f} for {} clicks", x, extra) : ""),
            0.005};
}

inline Problem safe_load(Random& rng) {
    const int capacity = number(rng, 3, 60) * 50, attempts = number(rng, 2, 5);
    const double x = static_cast<double>(capacity) / attempts;
    return {f("A server can do {:,} calls per second. Clients try each request up to {} times, and the server does not "
              "notice when a client has given up. Below how many new requests per second does the service come back by "
              "itself after a short stop?",
              capacity, attempts),
            x, "per second",
            f("After the stop every answer comes too late, so each request becomes {} calls.\nThe queue gets shorter "
              "only if {} × load < {:,}: load < {:,} / {} = {:.4g} per second",
              attempts, attempts, capacity, capacity, attempts, x)};
}

// ---------------------------------------------------------------- durability

inline Problem lost_races(Random& rng) {
    const int lives = number(rng, 2, 40) * 10, repair = number(rng, 1, 5);
    const double x = 1 + static_cast<double>(lives) / repair;
    return {f("One of two copies of a file is gone. A repair takes {} day{} on average, and a disk lives {} days on "
              "average (both without memory). You lose one of how many such races, on average?",
              repair, repair > 1 ? "s" : "", lives),
            x, "races",
            f("Rates per day: repair 1/{}, death 1/{}.\nThe death wins with probability (1/{}) / (1/{} + 1/{}) = {} / "
              "{}\nThat is one of {:.4g} races",
              repair, lives, lives, lives, repair, repair, lives + repair, x)};
}

inline Problem life_of_two_copies(Random& rng) {
    const int lives = number(rng, 5, 60) * 10, repair = number(rng, 1, 4);
    const double x = static_cast<double>(lives) * lives / (2 * repair) / 365;
    return {f("A disk lives {} days on average, a repair takes {} day{}. How many years does a file with two copies "
              "live on average? Use the short formula MTTF² / (2 · MTTR) and 365 days per year.",
              lives, repair, repair > 1 ? "s" : ""),
            x, "years",
            f("{}² / (2 × {}) = {:,.0f} days\n{:,.0f} / 365 = {:.4g} years", lives, repair, x * 365, x * 365, x)};
}

inline Problem faster_repair(Random& rng) {
    const int copies = number(rng, 2, 4), faster = number(rng, 2, 12);
    const double x = std::pow(faster, copies - 1);
    return {f("You keep {} copies of every file. You make the repair {} times faster. How many times fewer files do "
              "you lose, if the disks die independently?",
              copies, faster),
            x, "times",
            f("To lose a file after the first death, {} more race{} must be lost. A repair that is {} times faster "
              "makes each lost race {} times rarer.\n{}^{} = {:.4g}",
              copies - 1, copies > 2 ? "s in a row" : "", faster, faster, faster, copies - 1, x)};
}

inline Problem losses_of_a_fleet(Random& rng) {
    const int nines = number(rng, 8, 11), million = number(rng, 1, 90) * 100;
    const double x = million * 1e6 * std::pow(10.0, -nines);
    return {f("A store has a durability of {} nines per year: each object is lost with probability 10^-{}. It holds "
              "{:,} million objects. How many does it lose per year on average?",
              nines, nines, million),
            x, "objects",
            f("Expected values add up, one small number for each object:\n{:,} × 10^6 × 10^-{} = {:.4g}", million,
              nines, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"reliability#availability-and-nines", "allowed-downtime", allowed_downtime},
            {"reliability#availability-and-nines", "repair-time", repair_time},
            {"reliability#availability-and-nines", "failures-of-a-crowd", failures_of_a_crowd},
            {"reliability#series-and-parallel", "chain-downtime", chain_downtime},
            {"reliability#series-and-parallel", "copies-down", copies_down},
            {"reliability#series-and-parallel", "majority", majority},
            {"reliability#series-and-parallel", "pieces-after-a-zone", pieces_after_a_zone},
            {"reliability#spare-capacity-n1-and-zones", "survive-a-zone", survive_a_zone},
            {"reliability#spare-capacity-n1-and-zones", "busy-after-a-loss", busy_after_a_loss},
            {"reliability#failures-that-come-together", "common-cause", common_cause},
            {"reliability#failures-that-come-together", "shared-database", shared_database},
            {"reliability#failures-that-come-together", "what-helps", what_helps},
            {"reliability#error-budgets-and-burn-rates", "burn-rate", burn_rate},
            {"reliability#error-budgets-and-burn-rates", "budget-of-an-incident", budget_of_an_incident},
            {"reliability#error-budgets-and-burn-rates", "alarm-level", alarm_level},
            {"reliability#retries-and-storms", "attempts-per-request", attempts_per_request},
            {"reliability#retries-and-storms", "layers-of-retries", layers_of_retries},
            {"reliability#retries-and-storms", "safe-load", safe_load},
            {"reliability#durability-failure-against-repair", "lost-races", lost_races},
            {"reliability#durability-failure-against-repair", "life-of-two-copies", life_of_two_copies},
            {"reliability#durability-failure-against-repair", "faster-repair", faster_repair},
            {"reliability#durability-failure-against-repair", "losses-of-a-fleet", losses_of_a_fleet}};
}

}  // namespace reliability
