/// Draw the pictures used in reliability/README.md (saved to reliability/images/). Every number in
/// them is computed here, except the measurements of Google's storage systems, which come from the
/// paper named next to them.
///
///     ./run reliability/make_figures
#include <cmath>

#include "common/plot.hpp"
#include "common/text.hpp"
#include "reliability/models.hpp"

using namespace lab;
using namespace lab::plot;
using namespace reliability;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE_BLUE = "#dbe8fb", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1", PALE_ORANGE = "#fde5cc",
                  PALE_GREY = "#ececec";

void save(Figure& fig, const std::string& name) { fig.save("reliability/images/" + name + ".svg"); }

/// "3.65 days", "8.76 h", "52.6 min", "26 s": a time in the unit a person would use.
std::string readable(double minutes) {
    if (minutes >= 2 * 1440) return f("{:.3g} days", minutes / 1440);
    if (minutes >= 120) return f("{:.3g} h", minutes / 60);
    if (minutes >= 1) return f("{:.3g} min", minutes);
    return f("{:.2g} s", minutes * 60);
}

// ---------------------------------------------------------------- 1. one month, three failures

void fig_cycle() {
    const std::vector<std::pair<double, double>> log = {{300, 2}, {150, 6}, {258, 4}};  // hours up, then hours down
    double up = 0, down = 0;
    for (const auto& [u, d] : log) {
        up += u;
        down += d;
    }
    const double mttf = up / 3, mttr = down / 3;
    Figure fig(11.5, 3.5);
    Axes& ax = fig.axes();
    const auto row = [&](double y, const std::vector<std::pair<double, double>>& cycles) {
        double t = 0;
        for (const auto& [u, d] : cycles) {
            ax.rect(t, y, u, 0.5, fc(PALE_GREEN), ec("none"));
            ax.text(t + u / 2, y + 0.25, f("up {:g} h", u), ha("center"), va("center"), fontsize(11.5));
            ax.rect(t + u, y, d, 0.5, fc(RED), ec("none"));
            ax.text(t + u + d / 2 - (t + u + d > 700 ? 6 : 0), y + 0.56, f("down {:g} h", d), ha("center"),
                    va("bottom"), fontsize(10.5), color(RED));
            t += u + d;
        }
    };
    row(1.35, log);
    row(0.25, {{mttf, mttr}, {mttf, mttr}, {mttf, mttr}});
    ax.text(-10, 1.6, "what happened", ha("right"), va("center"), fontsize(11.5), bold());
    ax.text(-10, 0.5, "average cycles", ha("right"), va("center"), fontsize(11.5), bold());
    ax.arrow({0, 0.1}, {mttf + mttr, 0.1}, color(BLUE), arrowstyle("<->"), lw(1.8), shrink(0));
    ax.text((mttf + mttr) / 2, -0.02, f("from failure to failure: {:g} h", mttf + mttr), ha("center"), va("top"),
            fontsize(11), color(BLUE));
    ax.set_xlim(-130, 726);
    ax.set_ylim(-0.35, 2.15);
    ax.set_yticks({});
    ax.set_xticks({0, 120, 240, 360, 480, 600, 720}, {"0", "5", "10", "15", "20", "25", "30"});
    ax.set_xlabel("day of the month");
    ax.spines("left", false);
    ax.set_title(f("Up {:g} of 720 hours: {:.1f}% available", up, up / 7.2), bold());
    save(fig, "cycle");
}

// ---------------------------------------------------------------- 2. the nines

void fig_nines() {
    const std::vector<double> levels = {99, 99.9, 99.95, 99.99, 99.999};
    Figure fig(10, 3.9);
    Axes& ax = fig.axes();
    ax.set_xscale("log");
    for (std::size_t i = 0; i < levels.size(); ++i) {
        const double y = 4 - static_cast<double>(i), minutes = (100 - levels[i]) / 100 * MINUTES_PER_YEAR;
        ax.rect(1, y - 0.32, minutes - 1, 0.64, fc(minutes < 25 ? PALE_RED : PALE_BLUE), ec(minutes < 25 ? RED : BLUE),
                lw(1.2));
        ax.text(minutes * 1.08, y, readable(minutes), va("center"), fontsize(11.5), bold());
    }
    ax.plot({25, 25}, {-0.6, 4.7}, color(ORANGE), ls("--"), lw(1.8));
    ax.text(27, 4.75, "one incident solved by a person:\n5 min to react + 20 min to find the cause", va("bottom"),
            fontsize(10.5), color(ORANGE));
    ax.set_xlim(1, 30000);
    ax.set_ylim(-0.6, 5.75);
    ax.set_yticks({4, 3, 2, 1, 0}, {"99%", "99.9%", "99.95%", "99.99%", "99.999%"});
    ax.set_xticks({1, 10, 100, 1000, 10000}, {"1 min", "10 min", "100 min", "1,000 min", "10,000 min"});
    ax.set_xlabel("allowed downtime per year (every step to the right is 10 times as much)");
    ax.set_title("What is left for being down", bold());
    save(fig, "nines");
}

// ---------------------------------------------------------------- 3. a square of 100 hours

void fig_series_parallel() {
    Figure fig(11, 5);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[static_cast<std::size_t>(k)];
        int good = 0;
        for (int col = 0; col < 10; ++col)
            for (int r = 0; r < 10; ++r) {
                const bool a_up = col < 9, b_up = r < 9, works = k == 0 ? a_up && b_up : a_up || b_up;
                good += works;
                a.rect(col, 9 - r, 1, 1, fc(works ? PALE_GREEN : PALE_RED), ec("white"), lw(1.5));
            }
        a.text(4.5, 10.25, "A up: 90 h", ha("center"), va("bottom"), fontsize(11));
        a.text(9.5, 10.25, "A down", ha("center"), va("bottom"), fontsize(11), color(RED));
        a.text(-0.25, 5.5, "B up: 90 h", ha("center"), va("center"), rotation(90), fontsize(11), offset(-6, 0));
        a.text(-0.25, 0.5, "B down", ha("right"), va("center"), fontsize(11), color(RED));
        a.text(4.5, 5.5, "both up\n81 h", ha("center"), va("center"), fontsize(13), bold(), color(GREEN),
               bbox(PALE_GREEN, "none", 0.25));
        a.text(9.5, 5.5, "9 h", ha("center"), va("center"), fontsize(12), bold(), color(k == 0 ? RED : GREEN));
        a.text(4.5, 0.5, "9 h", ha("center"), va("center"), fontsize(12), bold(), color(k == 0 ? RED : GREEN));
        a.text(9.5, 0.5, "1 h", ha("center"), va("center"), fontsize(12), bold(), color(RED));
        a.set_xlim(-1.9, 10.3);
        a.set_ylim(-0.2, 11);
        a.set_aspect_equal();
        a.axis_off();
        a.set_title(k == 0 ? f("Both are needed: {} good hours of 100", good)
                           : f("One is enough: 81 + 9 + 9 = {} good hours of 100", good),
                    bold());
    }
    save(fig, "series_parallel");
}

// ---------------------------------------------------------------- 4. many parts

void fig_many_parts() {
    Figure fig(11.5, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    for (const auto& [up, c, shift] : std::vector<std::tuple<double, std::string, double>>{
             {0.9999, GREEN, 1.2}, {0.999, BLUE, -1.2}, {0.99, ORANGE, 0}}) {
        std::vector<double> n, all;
        for (int k = 1; k <= 50; ++k) {
            n.push_back(k);
            all.push_back(100 * series(std::vector<double>(static_cast<std::size_t>(k), up)));
        }
        a.plot(n, all, color(c), lw(2.4));
        a.text(51, all.back() + shift, f("each {:g}%:\n{:.1f}%", up * 100, all.back()), va("center"), fontsize(10.5),
               color(c), bold());
    }
    a.set_xlim(0, 64);
    a.set_ylim(55, 104);
    a.set_xticks({1, 10, 20, 30, 40, 50});
    a.set_xlabel("number of services that are all needed");
    a.set_ylabel("the whole chain works (% of the time)");
    a.set_title("Chain: every part makes it worse");
    Axes& b = *ax[1];
    struct Point {
        std::string name;
        int k, n;
    };
    const std::vector<Point> points = {
        {"1 server", 1, 1}, {"2 copies", 1, 2}, {"3 copies", 1, 3}, {"2 of 3\nneeded", 2, 3}, {"3 of 5\nneeded", 3, 5}};
    std::vector<double> at;
    std::vector<std::string> names;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const double x = static_cast<double>(i), down = 1 - at_least(points[i].k, points[i].n, 0.99);
        const std::string c = i == 0 ? GREY : i < 3 ? GREEN : BLUE;
        b.rect(x - 0.32, 1e-7, 0.64, down - 1e-7, fc(c), ec("none"), alpha(0.75));
        b.text(x, down * 1.5, readable(down * MINUTES_PER_YEAR), ha("center"), va("bottom"), fontsize(11), bold());
        at.push_back(x);
        names.push_back(points[i].name);
    }
    b.set_yscale("log");
    b.set_ylim(1e-7, 0.08);
    b.set_xlim(-0.6, 4.6);
    b.set_xticks(at, names);
    b.set_ylabel("share of time down");
    b.set_title("Copies of a 99% server: down per year");
    save(fig, "many_parts");
}

// ---------------------------------------------------------------- 5. losing a zone

void fig_zones() {
    Figure fig(12, 4.4);
    fig.grid(1, 3, {.width_ratios = {1, 1, 1.15}});
    const double need = 18;
    int k = 0;
    for (const double bought : {24.0, 27.0}) {
        Axes& a = fig.cell(0, k++);
        const double per_zone = bought / 3, before = need / 3, after = need / 2;
        for (int z = 0; z < 3; ++z) {
            const double x = z;
            if (z == 2) {
                a.rect(x - 0.36, 0, 0.72, per_zone, fc("white"), ec(GREY), lw(1.2), ls("--"));
                a.text(x, per_zone / 2, "lost", ha("center"), va("center"), fontsize(12), color(GREY), bold());
                continue;
            }
            a.rect(x - 0.36, 0, 0.72, before, fc(PALE_BLUE), ec("none"));
            a.rect(x - 0.36, before, 0.72, std::min(after, per_zone) - before, fc(PALE_ORANGE), ec("none"));
            if (after > per_zone) {
                a.rect(x - 0.36, per_zone, 0.72, after - per_zone, fc(RED), ec("none"));
                a.text(x, after + 0.2, f("{:g} too much", after - per_zone), ha("center"), va("bottom"), fontsize(11),
                       color(RED), bold());
            }
            a.rect(x - 0.36, 0, 0.72, per_zone, fc("none"), ec("black"), lw(1.8));
            a.text(x, before / 2, "own\nwork: 6", ha("center"), va("center"), fontsize(10.5));
            a.text(x, (before + std::min(after, per_zone)) / 2, f("{:+.0f}", std::min(after, per_zone) - before),
                   ha("center"), va("center"), fontsize(11.5), bold());
        }
        a.set_ylim(0, 11);
        a.set_xlim(-0.55, 2.55);
        a.set_xticks({0, 1, 2}, {"zone 1", "zone 2", "zone 3"});
        a.set_yticks({0, 3, 6, 9});
        if (k == 1) a.set_ylabel("servers");
        a.set_title(
            f("{:.0f} servers, {:.0f} per zone: {}", bought, per_zone, after > per_zone ? "not enough" : "works"),
            bold(), color(after > per_zone ? RED : GREEN));
    }
    Axes& c = fig.cell(0, 2);
    std::vector<double> z, right, wrong;
    for (int n = 2; n <= 8; ++n) {
        z.push_back(n);
        right.push_back(100.0 / (n - 1));
        wrong.push_back(100.0 / n);
    }
    c.bar(z, right, 0.7, color(BLUE), alpha(0.75));
    for (std::size_t i = 0; i < z.size(); ++i)
        c.text(z[i], right[i] + 2, f("+{:.0f}%", right[i]), ha("center"), va("bottom"), fontsize(10.5), bold());
    c.plot(z, wrong, "o--", color(RED), lw(1.4), ms(5));
    c.text(4.6, 62, "red: the wrong guess\n\"one zone's share more\"", fontsize(10.5), color(RED), va("center"));
    c.set_ylim(0, 118);
    c.set_xticks(z);
    c.set_xlabel("number of zones");
    c.set_ylabel("extra servers you must buy (%)");
    c.set_title("The price of losing one zone", bold());
    save(fig, "zones");
}

// ---------------------------------------------------------------- 6. common causes

void fig_common_cause() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double p = 0.01, c = 0.001;
    std::vector<double> n, alone, together;
    for (int k = 1; k <= 5; ++k) {
        n.push_back(k);
        alone.push_back(std::pow(p, k));
        together.push_back(c + (1 - c) * std::pow(p, k));
    }
    a.axhline(c, color(GREY), ls(":"), lw(1.5));
    a.plot(n, alone, "o-", color(BLUE), lw(2.4), ms(7));
    a.plot(n, together, "o-", color(ORANGE), lw(2.4), ms(7));
    a.text(3.15, 4e-6, "only their own failures:\n100 times better per copy", fontsize(11), color(BLUE), va("center"));
    a.text(3, 2.4e-3, "with a common cause, 0.1% of the time:\nthe floor", fontsize(11), color(ORANGE), va("bottom"),
           ha("center"));
    a.set_yscale("log");
    a.set_ylim(3e-11, 0.12);
    a.set_xlim(0.7, 5.3);
    a.set_xticks(n);
    a.set_xlabel("number of copies (each is down 1% of the time)");
    a.set_ylabel("share of time in which ALL are down");
    a.set_title("More copies can't go below the common cause", bold());
    // Ford et al., "Availability in Globally Distributed Storage Systems", OSDI 2010, table 3: mean time in
    // days until a piece of data is unavailable, with correlated failures and as if they were independent.
    Axes& b = *ax[1];
    const std::vector<double> real = {1.47e5, 6.82e6, 1.40e8, 2.41e9}, model = {4.99e5, 1.35e9, 2.75e12, 8.98e15};
    for (std::size_t i = 0; i < real.size(); ++i) {
        const double x = static_cast<double>(i) + 2;
        b.rect(x - 0.38, 10, 0.37, model[i] / 365 - 10, fc(BLUE), ec("none"), alpha(0.75));
        b.rect(x + 0.01, 10, 0.37, real[i] / 365 - 10, fc(ORANGE), ec("none"), alpha(0.85));
        if (i == 0) continue;
        b.text(x - 0.195, model[i] / 365 * 1.7, f("× {:,.0f}", std::round(model[i] / model[i - 1] / 100) * 100),
               ha("center"), va("bottom"), fontsize(10), bold(), color(BLUE));
        b.text(x + 0.195, real[i] / 365 * 1.7, f("× {:.0f}", real[i] / real[i - 1]), ha("center"), va("bottom"),
               fontsize(10), bold(), color(ORANGE));
    }
    b.text(1.6, 2e15, "blue: if failures were independent\norange: with failures in bursts, as observed", fontsize(11),
           va("center"), ha("left"));
    b.text(1.6, 3e12, "\"× 46\": 46 times as long\nas with one copy less", fontsize(10.5), va("center"), ha("left"),
           color(GREY));
    b.set_yscale("log");
    b.set_ylim(10, 1e17);
    b.set_xlim(1.5, 5.6);
    b.set_xticks({2, 3, 4, 5});
    b.set_xlabel("number of copies");
    b.set_ylabel("years until a piece of data is unreachable");
    b.set_title("Google's data centres (Ford et al., 2010)", bold());
    save(fig, "common_cause");
}

// ---------------------------------------------------------------- 7. burn rates

void fig_burn_rate() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<std::pair<double, std::string>> burns = {{1, GREEN}, {2, BLUE}, {6, ORANGE}, {20, RED}};
    for (const auto& [b, c] : burns)
        a.plot({0, 30 / b}, {100, 0}, color(c), lw(2.4),
               label(f("burn rate {:g}: empty after {}", b, readable(30 * 1440 / b))));
    a.legend(loc("upper right"));
    a.set_xlim(0, 31);
    a.set_ylim(0, 112);
    a.set_xticks({0, 5, 10, 15, 20, 25, 30});
    a.set_xlabel("day");
    a.set_ylabel("error budget that is left (%)");
    a.set_title("How long the budget lasts", bold());
    Axes& b = *ax[1];
    const double budget = 0.001;
    for (const auto& [rule, hours, burn, c] : std::vector<std::tuple<std::string, double, double, std::string>>{
             {"2% used in 1 hour", 1, 14.4, RED}, {"5% used in 6 hours", 6, 6, ORANGE}}) {
        std::vector<double> e, minutes;
        for (double x = std::log10(burn * budget); x < 1e-9; x += 0.01) {
            e.push_back(100 * std::pow(10, x));
            minutes.push_back(burn * budget * hours * 60 / std::pow(10, x));
        }
        e.push_back(100);
        minutes.push_back(burn * budget * hours * 60);
        b.plot(e, minutes, color(c), lw(2.4));
        b.plot({100 * burn * budget}, {hours * 60}, "o", color(c), ms(8));
        b.text(hours > 1 ? 0.75 : 1.65, hours > 1 ? 400 : 22, rule, fontsize(11), color(c), bold(),
               ha(hours > 1 ? "left" : "right"), va(hours > 1 ? "bottom" : "center"));
    }
    b.plot({2, 2}, {0.4, 43.2}, color(GREY), ls(":"), lw(1.5));
    b.plot({0.1, 2}, {43.2, 43.2}, color(GREY), ls(":"), lw(1.5));
    b.plot({2}, {43.2}, "o", color("black"), ms(7));
    b.text(0.108, 47, "2% errors: 43 min", fontsize(11), va("bottom"));
    b.text(50, 0.95, "total outage: 52 s", fontsize(11), ha("right"), va("center"));
    b.plot({100}, {0.864}, "o", color("black"), ms(7), no_clip(), zorder(4));
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_xlim(0.1, 110);
    b.set_ylim(0.4, 800);
    b.set_xticks({0.1, 1, 10, 100}, {"0.1%", "1%", "10%", "100%"});
    b.set_yticks({1, 10, 60, 360}, {"1 min", "10 min", "1 h", "6 h"});
    b.set_xlabel("error rate (allowed: 0.1%)");
    b.set_ylabel("time until somebody is called");
    b.set_title("The worse it is, the faster the alarm", bold());
    save(fig, "burn_rate");
}

// ---------------------------------------------------------------- 8. retries multiply

void fig_layers() {
    Figure fig(12, 4.6);
    fig.grid(1, 2, {.width_ratios = {1.55, 1}});
    Axes& a = fig.cell(0, 0);
    const std::vector<std::string> names = {"1 click",
                                            "service 1 calls service 2",
                                            "service 2 calls service 3",
                                            "service 3 calls service 4",
                                            "service 4 calls service 5",
                                            "service 5 calls the database"};
    int calls = 1;
    for (int row = 0; row <= 5; ++row, calls *= 3) {
        const double y = 5 - row;
        a.rect(-calls / 2.0, y, calls, 0.56, fc(row == 5 ? RED : row == 0 ? "black" : BLUE), ec("none"));
        a.text(-128, y + 0.28, names[static_cast<std::size_t>(row)], ha("right"), va("center"), fontsize(11));
        a.text(calls / 2.0 + 5, y + 0.28, f("{}", calls), va("center"), fontsize(12), bold(),
               color(row == 5 ? RED : "black"));
    }
    a.set_xlim(-262, 152);
    a.set_ylim(-0.3, 6);
    a.axis_off();
    a.set_title("The database is dead, every service tries 3 times", bold());
    Axes& b = fig.cell(0, 1);
    const std::vector<std::pair<int, std::string>> tries = {{1, GREY}, {2, GREEN}, {3, BLUE}, {4, RED}};
    for (const auto& [k, c] : tries) {
        std::vector<double> p, calls_per_request;
        for (int i = 0; i <= 100; ++i) {
            const double q = i / 100.0;
            double s = 0;
            for (int j = 0; j < k; ++j) s += std::pow(q, j);
            p.push_back(i);
            calls_per_request.push_back(s);
        }
        b.plot(p, calls_per_request, color(c), lw(2.4));
        b.text(102, k, k == 1 ? "no retries" : f("{} attempts", k), va("center"), fontsize(10.5), color(c), bold());
    }
    b.set_xlim(0, 134);
    b.set_ylim(0, 4.3);
    b.set_xticks({0, 25, 50, 75, 100});
    b.set_yticks({0, 1, 2, 3, 4});
    b.set_xlabel("attempts that fail (%)");
    b.set_ylabel("calls per request");
    b.set_title("One service, some attempts fail", bold());
    save(fig, "layers");
}

// ---------------------------------------------------------------- 9. a storm that feeds itself

void fig_storm() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    struct Case {
        std::string name, color;
        Service service;
    };
    const std::vector<Case> cases = {{"4 attempts", RED, {}},
                                     {"no retries", BLUE, {.attempts = 1}},
                                     {"4 attempts, budget 10%", GREEN, {.budget = 0.1}}};
    for (Axes* a : ax) a->axvspan(20, 30, fc(PALE_GREY), ec("none"), zorder(0));
    for (const Case& c : cases) {
        std::vector<double> t, calls, answered;
        const auto slices = simulate(c.service, 2);
        for (std::size_t k = 0; k < slices.size(); ++k) {
            t.push_back(2 * static_cast<double>(k) + 1);
            calls.push_back(slices[k].calls);
            answered.push_back(slices[k].answered);
        }
        ax[0]->plot(t, calls, color(c.color), lw(2));
        ax[1]->plot(t, answered, color(c.color), lw(2), label(c.name));
    }
    ax[0]->axhline(100, color("black"), ls("--"), lw(1.4));
    ax[0]->text(119, 106, "the server can do 100", ha("right"), va("bottom"), fontsize(10.5));
    ax[0]->text(75, 322, "4 attempts: 4 × 70 = 280", ha("center"), va("bottom"), fontsize(11), color(RED), bold());
    ax[0]->text(75, 40, "no retries, or a budget of 10%", ha("center"), va("center"), fontsize(11), color(GREEN),
                bold());
    ax[0]->set_ylim(0, 370);
    ax[0]->set_title("Calls that arrive per second", bold());
    ax[1]->text(91, 5, "4 attempts: stays at 0", ha("center"), va("bottom"), fontsize(11), color(RED), bold());
    ax[1]->set_ylim(0, 135);
    ax[1]->set_title("Requests answered in time per second", bold());
    ax[1]->legend(loc("upper right"));
    for (Axes* a : ax) {
        a->text(25, a == ax[0] ? 362 : 131, "server\nstands still", ha("center"), va("top"), fontsize(10), color(GREY));
        a->set_xlim(0, 120);
        a->set_xticks({0, 20, 40, 60, 80, 100, 120});
        a->set_xlabel("seconds");
    }
    save(fig, "storm");
}

// ---------------------------------------------------------------- 10. three disks, one file

void fig_race() {
    const Group g = copies(3, 0.1, 0.5);  // a disk lives 10 days, a repair takes 2 days
    std::vector<Event> events;
    for (int seed = 1;; ++seed) {  // a life that fits on the page
        Random rng(seed);
        events = life(rng, g);
        if (events.back().time > 75 && events.back().time < 95) break;
    }
    const double end = events.back().time;
    Figure fig(12, 4.5);
    Axes& ax = fig.axes();
    const std::vector<std::string> names = {"disk A", "disk B", "disk C"};
    for (int d = 0; d < 3; ++d) {
        const double y = 3.1 - 0.8 * d;
        double from = 0;
        bool up = true;
        const auto piece = [&](double to) {
            ax.rect(from, y, to - from, 0.55, fc(up ? PALE_GREEN : RED), ec("none"));
            from = to;
        };
        for (const Event& e : events)
            if (e.disk == d) {
                piece(e.time);
                up = !e.died;
            }
        piece(end + 1.2);
        ax.text(-1, y + 0.27, names[static_cast<std::size_t>(d)], ha("right"), va("center"), fontsize(11.5), bold());
    }
    std::vector<double> t = {0}, left = {3};
    for (const Event& e : events) {
        t.push_back(e.time);
        left.push_back(left.back() + (e.died ? -1 : 1));
    }
    t.push_back(end + 1.2);
    left.push_back(left.back());
    for (double& v : left) v = v * 0.32;
    ax.step(t, left, where("post"), color(BLUE), lw(2));
    for (int k = 0; k <= 3; ++k)
        ax.text(-1, 0.32 * k, f("{}", k), ha("right"), va("center"), fontsize(10.5), color(BLUE));
    ax.text(-4.2, 0.48, "copies\nleft", ha("right"), va("center"), fontsize(11.5), bold(), color(BLUE));
    ax.plot({end, end}, {-0.1, 3.8}, color("black"), ls("--"), lw(1.5));
    ax.text(end, 3.9, f("day {:.0f}: all three are gone", end), ha("right"), va("bottom"), fontsize(11.5), bold(),
            color(RED));
    ax.set_xlim(-9.5, end + 1.4);
    ax.set_ylim(-0.12, 4.3);
    ax.set_yticks({});
    ax.spines("left", false);
    ax.set_xlabel("day (green: the disk has a copy, red: it is dead and its copy is being rebuilt)");
    ax.set_title("A file lives as long as the red parts of all disks don't meet", bold());
    save(fig, "race");
}

// ---------------------------------------------------------------- 11. the ladder

void fig_ladder() {
    const double fail = 0.01, back = 1;
    const auto steps = climbs(copies(3, fail, back));
    Figure fig(12, 3.8);
    Axes& ax = fig.axes();
    const std::vector<std::string> names = {"3 copies\nleft", "2 copies\nleft", "1 copy\nleft", "data\nlost"};
    for (int i = 0; i < 4; ++i)
        ax.box(3 * i, 0, 1.3, 0.9, names[static_cast<std::size_t>(i)],
               fc(i == 3   ? PALE_RED
                  : i == 0 ? PALE_GREEN
                           : PALE_BLUE),
               ec(i == 3   ? RED
                  : i == 0 ? GREEN
                           : BLUE),
               lw(1.8), fontsize(12), bold());
    for (int i = 0; i < 3; ++i) {
        const double x = 3 * i, up = (3 - i) * fail, down = i * back;
        ax.arrow({x + 0.72, 0.22}, {x + 2.28, 0.22}, color(RED), lw(2), shrink(0));
        ax.text(x + 1.5, 0.34, f("a disk dies:\n{} × λ = {:g} per day", 3 - i, up), ha("center"), va("bottom"),
                fontsize(10.5), color(RED));
        if (i > 0) {
            ax.arrow({x - 0.72, -0.22}, {x - 2.28, -0.22}, color(GREEN), lw(2), shrink(0));
            ax.text(x - 1.5, -0.34, f("repaired:\n{} × μ = {:g} per day", i, down), ha("center"), va("top"),
                    fontsize(10.5), color(GREEN));
            ax.text(x, -1.32, f("the next death wins\n{:.2g} of 100 races", 100 * up / (up + down)), ha("center"),
                    va("center"), fontsize(10.5));
        }
        ax.text(x + 1.5, 1.42, f("average climb: {:,.0f} days", steps[static_cast<std::size_t>(i)]), ha("center"),
                va("center"), fontsize(11), bold(), bbox("#f4f4f4", "#bbbbbb", 0.35));
    }
    ax.set_xlim(-0.9, 9.9);
    ax.set_ylim(-1.55, 1.7);
    ax.axis_off();
    ax.set_title("Three copies: every state in the middle is a race between a death and a repair", bold());
    save(fig, "ladder");
}

// ---------------------------------------------------------------- 12. repair speed

void fig_repair_speed() {
    Figure fig(10.5, 5);
    Axes& ax = fig.axes();
    struct Scheme {
        std::string name, color;
        int n, f;
        double label_shift;
    };
    const std::vector<Scheme> schemes = {{"2 copies", GREY, 2, 1, 0},
                                         {"3 copies", BLUE, 3, 2, 0},
                                         {"4 copies", GREEN, 4, 3, 0.35},
                                         {"any 10 of 14", ORANGE, 14, 4, -0.35}};
    for (const Scheme& s : schemes) {
        std::vector<double> hours, nines;
        for (double h = 1; h < 721; h *= 1.05) {
            hours.push_back(h);
            nines.push_back(-std::log10(loss_rate({s.n, s.f, 0.02, HOURS_PER_YEAR / h})));
        }
        ax.plot(hours, nines, color(s.color), lw(2.4));
        ax.text(hours.back() * 1.12, nines.back() + s.label_shift, s.name, va("center"), fontsize(11), color(s.color),
                bold());
    }
    ax.axhline(11, color("black"), ls(":"), lw(1.3));
    ax.text(1.06, 11.15, "11 nines", va("bottom"), fontsize(10.5));
    ax.axhline(6, color(RED), ls("--"), lw(2));
    ax.text(1.06, 5.75, "the limit, if something destroys\nall copies together, once in a million years", va("top"),
            fontsize(10.5), color(RED), bold());
    ax.set_xscale("log");
    ax.set_xlim(1, 2400);
    ax.set_ylim(2.5, 21);
    ax.set_yticks({4, 6, 8, 10, 12, 14, 16, 18, 20});
    ax.set_xticks({1, 6, 24, 168, 720}, {"1 hour", "6 hours", "1 day", "1 week", "30 days"});
    ax.set_xlabel("time for a repair");
    ax.set_ylabel("nines per year for one piece of data");
    ax.set_title("Faster repair buys nines, until something kills all copies together", bold());
    save(fig, "repair_speed");
}

}  // namespace

int main() {
    fig_cycle();
    fig_nines();
    fig_series_parallel();
    fig_many_parts();
    fig_zones();
    fig_common_cause();
    fig_burn_rate();
    fig_layers();
    fig_storm();
    fig_race();
    fig_ladder();
    fig_repair_speed();
    print("12 figures saved to reliability/images/");
}
