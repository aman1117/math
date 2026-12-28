/// Draw the pictures used in integrals/README.md (saved to integrals/images/). Every curve, area and dot
/// in them is computed or simulated here.
///
///     ./run integrals/make_figures
#include <cmath>
#include <numbers>

#include "common/plot.hpp"
#include "common/text.hpp"
#include "integrals/areas.hpp"

using namespace integrals;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1";

void save(Figure& fig, const std::string& name) { fig.save("integrals/images/" + name + ".svg"); }

/// n + 1 points from lo to hi.
Vec points(double lo, double hi, int n = 200) {
    Vec x;
    for (int i = 0; i <= n; ++i) x.push_back(lo + (hi - lo) * i / n);
    return x;
}
/// The same, evenly spaced on a log axis.
Vec log_points(double lo, double hi, int n = 200) {
    Vec x;
    for (int i = 0; i <= n; ++i) x.push_back(lo * std::pow(hi / lo, static_cast<double>(i) / n));
    return x;
}
Vec at_each(const Vec& x, const Fn& fn) {
    Vec y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}
/// The area between a curve and the axis.
void shade(Axes& a, const Fn& fn, double lo, double hi, const std::string& c, double z = 0.5) {
    const Vec x = points(lo, hi);
    a.fill_between(x, at_each(x, fn), 0.0, color(c), zorder(z));
}
void dot(Axes& a, double x, double y, const std::string& c, double size = 8) {
    a.plot({x}, {y}, "o", color(c), ms(size), zorder(3));
}

// ---------------------------------------------------------------- lesson 1: a day of requests

void fig_day() {
    Figure fig(12.5, 4.5);
    auto ax = fig.subplots(1, 2, {{1.25, 1}});
    Axes& a = *ax[0];
    const Vec day = points(0, 23.999, 960);
    for (const auto& [lo, hi, c] : {std::tuple<double, double, std::string>{0, 8, PALE},
                                    {8, 12, PALE_ORANGE},
                                    {12, 20, PALE},
                                    {20, 23.999, PALE}})
        shade(a, requests_per_second, lo, hi, c);
    for (const double t : {8.0, 12.0, 20.0}) a.vline(t, 0, requests_per_second(t), color("white"), lw(2));
    a.plot(day, at_each(day, requests_per_second), color(BLUE), lw(2.6));
    a.text(4, 50, "100/s · 8 h\n2.88 million", ha("center"), va("center"), fontsize(10.5));
    a.text(16, 250, "500/s · 8 h\n14.40 million", ha("center"), va("center"), fontsize(11.5));
    a.text(21.85, 72, "300/s · 4 h\n4.32\nmillion", ha("center"), va("center"), fontsize(10.5));
    a.text(10.75, 70, "?", ha("center"), va("center"), fontsize(17), color(ORANGE), bold());
    a.set_xlim(0, 24);
    a.set_ylim(0, 560);
    a.set_xticks({0, 4, 8, 12, 16, 20, 24}, {"0:00", "4:00", "8:00", "12:00", "16:00", "20:00", "24:00"});
    a.set_ylabel("requests per second");
    a.set_title("Rate × time is an area");

    Axes& b = *ax[1];
    for (int i = 0; i < 4; ++i) {
        const double low = morning(i), high = morning(i + 1);
        b.rect(8 + i, 0, 1, low, fc(PALE), ec(BLUE), lw(1.2));
        b.rect(8 + i, low, 1, high - low, fc(PALE_ORANGE), ec(ORANGE), lw(1.2));
    }
    const Vec t = points(0, 4);
    b.plot(points(8, 12), at_each(t, morning), color("black"), lw(2.4), zorder(3));
    b.text(8.12, 470, "blue: at least 2.70 million", fontsize(11), color(BLUE), bold());
    b.text(8.12, 425, "blue + orange: at most 4.14 million", fontsize(11), color(ORANGE), bold());
    b.set_xlim(7.9, 12.1);
    b.set_ylim(0, 560);
    b.set_xticks({8, 9, 10, 11, 12}, {"8:00", "9:00", "10:00", "11:00", "12:00"});
    b.set_ylabel("requests per second");
    b.set_title("The climb from 8:00 to 12:00, read once per hour");
    save(fig, "day");
}

void fig_squeeze() {
    Figure fig(12.5, 4.5);
    auto ax = fig.subplots(1, 2);
    int k = 0;
    for (const int per_hour : {1, 4}) {
        Axes& a = *ax[k++];
        const double w = 1.0 / per_hour, column = 12.45;
        for (int i = 0; i < 4 * per_hour; ++i) {
            const double low = morning(i * w), high = morning((i + 1) * w);
            a.rect(8 + i * w, 0, w, low, fc(PALE), ec("#9dbbe6"), lw(0.8));
            a.rect(8 + i * w, low, w, high - low, fc(PALE_ORANGE), ec(ORANGE), lw(1.1));
            a.rect(column, low, w, high - low, fc(PALE_ORANGE), ec(ORANGE), lw(1.1));
        }
        const Vec t = points(0, 4);
        a.plot(points(8, 12), at_each(t, morning), color("black"), lw(2.2), zorder(3));
        for (const double level : {100.0, 500.0})
            a.plot({level == 100 ? 8.0 : 12.0, column + w + 0.1}, {level, level}, color(GREY), ls(":"), lw(1.2),
                   zorder(0.4));
        a.arrow({column + w + 0.25, 100}, {column + w + 0.25, 500}, color(RED), arrowstyle("<->"), lw(1.8), shrink(0));
        a.text(column + w + 0.36, 300, "500 − 100\n= 400/s", va("center"), fontsize(10.5), color(RED), bold());
        a.text(column + w / 2, 78, per_hour == 1 ? "1 hour" : "15 min", ha("center"), va("top"), fontsize(10.5),
               color(RED), bold());
        a.text(8.15, 470,
               f("all orange pieces together:\n400/s · {:,.0f} s = {:.2f} million", 3600 * w, 400 * 3600 * w / 1e6),
               va("center"), fontsize(11), color(ORANGE), bold());
        a.set_xlim(7.9, 14.75);
        a.set_ylim(0, 560);
        a.set_xticks({8, 9, 10, 11, 12}, {"8:00", "9:00", "10:00", "11:00", "12:00"});
        if (k == 1) a.set_ylabel("requests per second");
        a.set_title(per_hour == 1 ? "Strips of 1 hour" : "Strips of 15 minutes");
    }
    save(fig, "squeeze");
}

void fig_backlog() {
    const double capacity = 400, from = 6, to = 28;
    const std::vector<Moment> day = queue_over_day(capacity, 0, 30, 3600);
    const auto longest =
        std::max_element(day.begin(), day.end(), [](const Moment& a, const Moment& b) { return a.queue < b.queue; });
    const auto gone = std::find_if(longest, day.end(), [](const Moment& m) { return m.queue == 0; });
    const auto begins = std::find_if(day.begin(), day.end(), [](const Moment& m) { return m.queue > 0; });
    Figure fig(11.5, 6.4);
    auto ax = fig.subplots(2, 1, {{}, {1.15, 1}});
    Axes& a = *ax[0];
    const Vec up = points(begins->hour, longest->hour, 400), down = points(longest->hour, gone->hour, 400);
    a.fill_between(up, at_each(up, requests_per_second), capacity, color("#f9c48f"), zorder(0.6));
    a.fill_between(down, at_each(down, requests_per_second), capacity, color("#a9d3aa"), zorder(0.6));
    const Vec x = points(from, to, 2200);
    a.plot(x, at_each(x, requests_per_second), color(BLUE), lw(2.6));
    a.axhline(capacity, color("black"), ls("--"), lw(1.6));
    a.text(6.2, 418, "the workers finish 400 per second", fontsize(10.5));
    a.text(16.2, 450, "too much: 3.15 million", ha("center"), va("center"), fontsize(11), bold());
    a.text(23.9, 330, "spare:\nalso 3.15 million", ha("center"), va("center"), fontsize(11), bold());
    a.text(8.7, 215, "arrivals", fontsize(10.5), color(BLUE), bold());
    a.set_ylim(0, 580);
    a.set_ylabel("jobs per second");
    a.set_title("The area above the capacity fills the queue, the area below empties it");
    Axes& b = *ax[1];
    Vec hours, queue;
    for (std::size_t i = 0; i < day.size(); i += 60) {
        hours.push_back(day[i].hour);
        queue.push_back(day[i].queue / 1e6);
    }
    b.plot(hours, queue, color(RED), lw(2.6));
    b.set_ylim(0, 3.9);
    b.set_ylabel("queue (million jobs)");
    b.text(longest->hour, longest->queue / 1e6 + 0.14, f("longest at {}", time_of_day(longest->hour)), ha("center"),
           fontsize(11), color(RED), bold(), bbox("white", "none", 0.15), zorder(4));
    b.text(gone->hour + 0.2, 0.3, f("empty at {}", time_of_day(gone->hour)), fontsize(10.5), color(RED), bold());
    b.text(begins->hour - 0.2, 0.3, f("begins at {}", time_of_day(begins->hour)), ha("right"), fontsize(10.5),
           color(RED), bold());
    for (Axes* p : ax) {
        p->set_xlim(from, to);
        p->set_xticks(
            {6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28},
            {"6:00", "8:00", "10:00", "12:00", "14:00", "16:00", "18:00", "20:00", "22:00", "0:00", "2:00", "4:00"});
        for (const double t : {begins->hour, longest->hour, gone->hour})
            p->axvline(t, color(GREY), ls(":"), lw(1.3), zorder(0.4));
    }
    save(fig, "backlog");
}

// ---------------------------------------------------------------- lesson 2: the thin strip

void fig_strip() {
    Figure fig(13, 4.5);
    auto ax = fig.subplots(1, 3);
    const double x = 3, h = 0.4;
    Axes& a = *ax[0];
    const Fn line = [](double t) { return 2 * t; }, square = [](double t) { return t * t; };
    shade(a, line, 0, x, PALE);
    shade(a, line, x, x + h, "#f9c48f");
    a.plot({0, 4}, {0, 8}, color(BLUE), lw(2.6));
    a.arrow({x - 0.07, 0}, {x - 0.07, 6}, color(RED), arrowstyle("<->"), lw(1.8), shrink(0));
    a.text(x - 0.16, 3.2, "height 6", ha("right"), va("center"), fontsize(11), color(RED), bold());
    a.text(1.95, 1.5, "area so far:\n3 · 6 / 2 = 9", ha("center"), va("center"), fontsize(10.5));
    a.annotate("new strip:\nh wide,\nabout 6 high", {x + h / 2, 2.6}, {4.45, 2.2}, ha("center"), fontsize(10.5),
               color("#a4540a"));
    a.set_xlim(0, 5.2);
    a.set_ylim(0, 8.6);
    a.set_xticks({0, 1, 2, 3, 4});
    a.set_xlabel("t in seconds");
    a.set_ylabel("messages per second");
    a.set_title("The curve 2t");
    Axes& b = *ax[1];
    const Vec t = points(0, 4);
    b.plot(t, at_each(t, square), color(BLUE), lw(2.6));
    b.plot({x - 1.1, x + 0.95}, {9 - 6.6, 9 + 5.7}, color(RED), lw(2));
    dot(b, x, 9, "black");
    b.plot({x, x + h, x + h}, {9, 9, square(x + h)}, color(ORANGE), lw(2), zorder(2.6));
    b.text(x + h + 0.07, 10.1, "new area", va("center"), fontsize(10), color("#a4540a"));
    b.text(2.2, 3.2, "slope 6", ha("left"), va("center"), fontsize(11), color(RED), bold());
    b.text(2.9, 9.5, "area 9", ha("right"), fontsize(10.5));
    b.set_xlim(0, 4.6);
    b.set_ylim(0, 17);
    b.set_xticks({0, 1, 2, 3, 4});
    b.set_xlabel("t in seconds");
    b.set_ylabel("messages so far");
    b.set_title("The area so far: t²");
    Axes& c = *ax[2];
    const Fn wave = [](double s) { return 1.6 + 2.6 / (1 + std::exp(-1.7 * (s - 1.4))); };
    const double left = 1.05, right = 2.05;
    shade(c, wave, 0, left, PALE);
    c.rect(left, 0, right - left, wave(right), fc("white"), ec(ORANGE), lw(1.4), ls("--"), zorder(0.45));
    shade(c, wave, left, right, "#f9c48f");
    c.rect(left, 0, right - left, wave(left), fc("none"), ec("#a4540a"), lw(1.8), zorder(2.4));
    c.plot(points(0, 3), at_each(points(0, 3), wave), color(BLUE), lw(2.6), zorder(2.5));
    for (const auto& [y, name] : {std::pair<double, std::string>{wave(left), "low"}, {wave(right), "high"}}) {
        c.plot({right, 2.42}, {y, y}, color(GREY), ls(":"), lw(1.4));
        c.text(2.46, y, name, va("center"), fontsize(11), bold(), bbox("white", "none", 0.12), zorder(4));
    }
    c.arrow({left, -0.24}, {right, -0.24}, color("#a4540a"), arrowstyle("<->"), lw(1.6), shrink(0), no_clip());
    c.text((left + right) / 2, -0.36, "h", ha("center"), va("top"), fontsize(12), color("#a4540a"), bold(), no_clip());
    c.text(0.52, 1.0, "area so far", ha("center"), va("center"), fontsize(10.5));
    c.text((left + right) / 2, 1.0, "new\nstrip", ha("center"), va("center"), fontsize(10.5));
    c.text(left, -0.36, "x", ha("center"), va("top"), fontsize(11), no_clip());
    c.text(right + 0.02, -0.36, "x + h", ha("left"), va("top"), fontsize(11), no_clip());
    c.set_xlim(0, 3);
    c.set_ylim(0, 5.2);
    c.set_xticks({});
    c.set_yticks({});
    c.set_title("Any curve: low · h ≤ strip ≤ high · h");
    save(fig, "strip");
}

void fig_refresh() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2, {{1.15, 1}});
    Axes& a = *ax[0];
    const EarlyRefresh x;
    const Fn rate = [&](double u) { return x.starts_per_second(u); };
    shade(a, rate, 1, 1.7, PALE);
    shade(a, rate, 0.8, 1, "#f9c48f");
    const Vec u = points(0.62, 1.7);
    a.plot(u, at_each(u, rate), color(BLUE), lw(2.6));
    a.vline(1, 0, rate(1), color("black"), lw(1.8));
    a.annotate("the first refresh\nstarts here", {1, rate(1)}, {1.16, 11.2}, ha("center"), fontsize(10.5));
    a.annotate(f("while it runs, {:.2f} others\nstart one, too", x.starts_between(1, 0.8)), {0.89, 3.2}, {0.985, 17.4},
               ha("center"), fontsize(10.5), color("#a4540a"));
    a.annotate(f("area up to here: {:.2f} starts\nwere to be expected", x.starts_between(20, 1)), {1.12, 0.9},
               {1.42, 4.9}, ha("center"), fontsize(10.5), color(BLUE));
    a.set_xlim(0.62, 1.7);
    a.set_ylim(0, 22);
    a.invert_x();
    a.set_xticks({1.6, 1.4, 1.2, 1.0, 0.8});
    a.set_yticks({0, 5, 10, 15, 20});
    a.set_xlabel("seconds left until the value expires (time runs to the right)");
    a.set_ylabel("refreshes started per second");
    a.set_title("500 requests per second, a refresh takes 0.2 s");
    Axes& b = *ax[1];
    const Vec betas = points(0.42, 4, 300);
    b.plot(betas, at_each(betas, [](double beta) { return std::exp(1 / beta); }), color(BLUE), lw(2.4),
           label("formula: e to the power 1/β"));
    int seed = 1;
    for (const auto& [per_second, c, mark] :
         {std::tuple<double, std::string, std::string>{300, GREEN, "s"}, {1000, ORANGE, "o"}, {5000, RED, "^"}}) {
        Vec at, calls;
        for (const double beta : {0.5, 0.75, 1.0, 1.5, 2.0, 3.0, 4.0}) {
            EarlyRefresh y{per_second, 0.2, beta};
            Random rng(seed++);
            const int runs = 20000;
            double others = 0;
            for (int i = 0; i < runs; ++i) others += simulate_refresh(y, rng).others;
            at.push_back(beta);
            calls.push_back(1 + others / runs);
        }
        b.plot(at, calls, mark, color(c), ms(7), label(f("simulated, {:,.0f} requests/s", per_second)));
    }
    b.axhline(1, color(GREY), ls(":"), lw(1.4));
    b.text(3.95, 0.82, "1 call would be enough", ha("right"), va("top"), fontsize(10), color(GREY));
    b.set_xlim(0.3, 4.15);
    b.set_ylim(0, 9.5);
    b.set_xlabel("β: larger values start the refresh earlier");
    b.set_ylabel("calls for one refresh");
    b.set_title("The traffic does not matter");
    b.legend(loc("upper right"));
    save(fig, "refresh");
}

// ---------------------------------------------------------------- lesson 3: averages

void fig_average() {
    Figure fig(12.5, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    for (int k = 0; k < 3; ++k) {
        const double s = 10 * k;
        a.polygon({{s, 0}, {s + 5, 5}, {s + 10, 5}, {s + 10, 0}}, fc(PALE), ec("none"), zorder(0.5));
        a.polygon({{s + 5, 5}, {s + 10, 10}, {s + 10, 5}}, fc("#f9c48f"), ec("none"), zorder(0.5));
        a.plot({s, s + 10, s + 10}, {0, 10, 0}, color(BLUE), lw(2.4));
    }
    a.axhline(5, color(GREEN), lw(2.2), ls("--"), zorder(2.2));
    a.text(10.4, 5.35, "average\n5 GB", fontsize(11), color(GREEN), bold());
    a.text(7.9, 6.0, "too\nmuch", ha("center"), va("bottom"), fontsize(9.5), color("#a4540a"));
    a.text(1.75, 3.5, "missing", ha("center"), va("center"), fontsize(9.5), color("#a4540a"));
    a.set_xlim(0, 30.3);
    a.set_ylim(0, 11.5);
    a.set_xticks({0, 10, 20, 30});
    a.set_xlabel("minutes");
    a.set_ylabel("size of the log (GB)");
    a.set_title("A log that is emptied every 10 minutes");
    Axes& b = *ax[1];
    const Fn fresh = [](double t) { return std::exp(-t); };
    const double level = 1 - std::exp(-1), cross = -std::log(level);
    b.rect(0, 0, 1, level, fc(PALE), ec("none"), zorder(0.4));
    const Vec early = points(0, cross), late = points(cross, 1);
    b.fill_between(early, at_each(early, fresh), level, color("#f9c48f"), zorder(0.5));
    b.fill_between(late, at_each(late, fresh), level, fc("white"), color("white"), zorder(0.5));
    b.plot(points(0, 1), at_each(points(0, 1), fresh), color(BLUE), lw(2.6));
    b.hline(level, 0, 1, color(GREEN), lw(2.2), ls("--"), zorder(2.2));
    b.text(1.015, level, "average 63%", va("center"), fontsize(11), color(GREEN), bold(), no_clip());
    b.hline(0.684, 0, 1, color(GREY), lw(1.3), ls(":"), zorder(2.1));
    b.text(1.015, 0.715, "middle 68%", va("center"), fontsize(10.5), color(GREY), no_clip());
    b.text(0.11, 0.735, "too much", ha("center"), va("center"), fontsize(9.5), color("#a4540a"));
    b.text(0.87, 0.53, "missing", ha("center"), va("center"), fontsize(9.5), color("#a4540a"));
    b.set_xlim(0, 1);
    b.set_ylim(0, 1.08);
    b.set_xticks({0, 0.25, 0.5, 0.75, 1}, {"0", "6 h", "12 h", "18 h", "24 h"});
    b.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    b.set_xlabel("time since the last visit");
    b.set_ylabel("chance that the copy is fresh");
    b.set_title("A page that changes once a day on average");
    save(fig, "average");
}

void fig_weeks() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2, {{1.35, 1}});
    const auto orders = [](int day) { return day % 7 >= 5 ? 170.0 : 100.0; };  // day 0 is a Monday
    Axes& a = *ax[0];
    for (int d = 0; d < 21; ++d)
        a.rect(d + 0.08, 0, 0.84, orders(d), fc(d % 7 >= 5 ? "#f9c48f" : PALE), ec(d % 7 >= 5 ? ORANGE : BLUE), lw(1));
    const auto window = [&](int start, double y, const std::string& c) {
        double sum = 0;
        for (int d = start; d < start + 10; ++d) sum += orders(d);
        a.arrow({static_cast<double>(start), y}, {start + 10.0, y}, color(c), arrowstyle("<->"), lw(2), shrink(0));
        a.text(start + 5.0, y + 6, f("10 days: {:.0f} per day", sum / 10), ha("center"), fontsize(11), color(c),
               bold());
    };
    window(0, 192, RED);
    window(4, 222, GREEN);
    a.set_xlim(0, 21);
    a.set_ylim(0, 255);
    Vec at;
    std::vector<std::string> names;
    for (int d = 0; d < 21; ++d) {
        at.push_back(d + 0.5);
        names.push_back(std::string(1, "MTWTFSS"[d % 7]));
    }
    a.set_xticks(at, names);
    a.set_yticks({0, 50, 100, 150, 200});
    a.set_ylabel("orders per day");
    a.set_title("Nothing changes, and still the average moves");
    Axes& b = *ax[1];
    Vec starts;
    for (int s = 0; s < 14; ++s) starts.push_back(s);
    for (const auto& [days, c, name] :
         {std::tuple<int, std::string, std::string>{10, ORANGE, "10 days"}, {14, BLUE, "7 or 14 days"}}) {
        Vec y;
        for (int s = 0; s < 14; ++s) {
            double sum = 0;
            for (int d = 0; d < days; ++d) sum += orders(s + d);
            y.push_back(sum / days);
        }
        b.plot(starts, y, "o-", color(c), lw(2.2), ms(6), label(name));
    }
    std::vector<std::string> days;
    for (int s = 0; s < 14; ++s) days.push_back(std::string(1, "MTWTFSS"[s % 7]));
    b.set_xticks(starts, days);
    b.set_ylim(108, 136);
    b.set_xlabel("first day of the window");
    b.set_ylabel("average orders per day");
    b.set_title("Whole weeks always agree");
    b.legend(loc("upper right"));
    save(fig, "weeks");
}

void fig_circle() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {{0.75, 1}});
    Axes& a = *ax[0];
    const Vec turn = points(0, 2 * std::numbers::pi, 300);
    a.plot(at_each(turn, [](double t) { return std::cos(t); }), at_each(turn, [](double t) { return std::sin(t); }),
           color(GREY), lw(1.8));
    const double angle = 0.62, px = std::cos(angle), py = std::sin(angle);
    a.plot({px, 1.05}, {0, 0}, color(GREY), lw(1), ls(":"));
    a.plot({px, px}, {0, py}, color(GREY), lw(1), ls(":"));
    a.plot({0, px}, {0, 0}, color(ORANGE), lw(2.4));
    a.plot({0, px}, {0, py}, color("black"), lw(1.6));
    a.arrow({px, py}, {px - py, py + px}, color(BLUE), lw(2.4),
            shrink(0));  // the radius, turned by a quarter: (x, y) becomes (-y, x)
    a.plot({px, px}, {py, py + px}, color(ORANGE), lw(2.4));
    a.plot({px, px - py}, {py + px, py + px}, color(GREY), lw(1), ls(":"));
    dot(a, px, py, "black", 7);
    a.text(0.3, 0.095, "θ", fontsize(12), ha("center"), va("center"));
    a.text(px / 2, -0.06, "cos θ", ha("center"), va("top"), fontsize(11), color(ORANGE), bold());
    a.text(px + 0.06, py + px / 2, "up: cos θ", va("center"), fontsize(11), color(ORANGE), bold());
    a.text(px - py - 0.06, py + px - 0.03, "speed 1", ha("right"), va("center"), fontsize(11), color(BLUE), bold());
    a.arrow({-1.28, -1}, {-1.28, 1}, color(GREEN), arrowstyle("<->"), lw(1.8), shrink(0));
    a.text(-1.36, 0, "2 up,\n2 down", ha("right"), va("center"), fontsize(11), color(GREEN), bold());
    a.set_xlim(-2.0, 1.75);
    a.set_ylim(-1.12, 1.5);
    a.set_aspect_equal();
    a.axis_off();
    a.set_title("One round is 2π long");
    Axes& b = *ax[1];
    const Fn up = [](double t) { return std::abs(std::cos(t)); };
    shade(b, up, 0, 2 * std::numbers::pi, PALE_ORANGE);
    b.plot(turn, at_each(turn, up), color(ORANGE), lw(2.4));
    b.axhline(2 / std::numbers::pi, color(GREEN), ls("--"), lw(2.2));
    b.text(std::numbers::pi / 2, 0.67, "average 0.64", ha("center"), fontsize(11), color(GREEN), bold());
    b.text(std::numbers::pi, 0.32, "area 2", ha("center"), va("center"), fontsize(11), color("#a4540a"));
    b.text(0.62, 0.32, "area 1", ha("center"), va("center"), fontsize(11), color("#a4540a"));
    b.text(2 * std::numbers::pi - 0.62, 0.32, "area 1", ha("center"), va("center"), fontsize(11), color("#a4540a"));
    b.set_xlim(0, 2 * std::numbers::pi);
    b.set_ylim(0, 1.1);
    b.set_xticks({0, std::numbers::pi / 2, std::numbers::pi, 1.5 * std::numbers::pi, 2 * std::numbers::pi},
                 {"0", "π/2", "π", "3π/2", "2π"});
    b.set_xlabel("angle θ (a full turn is 2π)");
    b.set_ylabel("size of cos θ");
    b.set_title("How fast it moves up or down");
    save(fig, "circle");
}

// ---------------------------------------------------------------- lesson 4: sums

void fig_sum_area() {
    Figure fig(13, 4.3);
    auto ax = fig.subplots(1, 3);
    const Fn one_over = [](double x) { return 1 / x; };
    int k = 0;
    for (const auto& [shift, name] : {std::pair<double, std::string>{0, "Each bar begins at its number: too high"},
                                      {-1, "Each bar ends at its number: too low"},
                                      {-0.5, "The number in the middle: errors cancel"}}) {
        Axes& a = *ax[k];
        for (int r = 2; r <= 5; ++r) {
            const double left = r + shift, y = 1.0 / r;
            a.rect(left, 0, 1, y, fc(PALE), ec(BLUE), lw(1.3), zorder(1));
            const Vec x = points(left, left + 1, 60), bar_top(x.size(), y);
            a.fill_between(x, at_each(x, [&](double v) { return std::min(y, one_over(v)); }), bar_top, color(PALE_RED),
                           zorder(1.2));  // the bar above the curve
            a.fill_between(x, bar_top, at_each(x, [&](double v) { return std::max(y, one_over(v)); }), color("#f9c48f"),
                           zorder(1.2));  // the curve above the bar
            a.text(r + shift + 0.5, y / 2, f("1/{}", r), ha("center"), va("center"), fontsize(10.5), zorder(3));
        }
        const Vec x = points(k == 1 ? 0.95 : 1.4, 6.3);
        a.plot(x, at_each(x, one_over), color("black"), lw(2.2), zorder(2.5));
        a.set_xlim(0.9, 6.3);
        a.set_ylim(0, 1.05);
        a.set_xticks({1, 2, 3, 4, 5, 6});
        a.set_title(name);
        const double from = 2 + shift, area = std::log((from + 4) / from);
        a.text(2.75, 0.86,
               f("bars: {:.3f}\ncurve from {:g} to {:g}: {:.3f}", 1 / 2.0 + 1 / 3.0 + 1 / 4.0 + 1 / 5.0, from, from + 4,
                 area),
               va("center"), fontsize(10.5));
        if (k++ == 0) a.set_ylabel("the curve 1/x");
    }
    save(fig, "sum_area");
}

void fig_log_area() {
    Figure fig(12.5, 4.3);
    auto ax = fig.subplots(1, 2, {{1.2, 1}});
    const Fn one_over = [](double x) { return 1 / x; };
    Axes& a = *ax[0];
    int k = 0;
    for (const auto& [lo, hi, c] :
         {std::tuple<double, double, std::string>{1, 2, "#f9c48f"}, {2, 4, PALE_GREEN}, {4, 8, PALE}}) {
        shade(a, one_over, lo, hi, c);
        a.vline(hi, 0, 1 / hi, color("white"), lw(1.6));
        a.text((lo + hi) / 2,
               k == 0   ? 0.3
               : k == 1 ? 0.15
                        : 0.07,
               "0.693", ha("center"), va("center"), fontsize(11), bold());
        ++k;
    }
    const Vec x = points(0.93, 8.6, 300);
    a.plot(x, at_each(x, one_over), color("black"), lw(2.2));
    a.annotate("from 2 to 4: twice as wide\nand half as high as from 1 to 2", {3.0, 0.27}, {3.4, 0.72}, fontsize(10.5));
    a.set_xlim(0.7, 8.6);
    a.set_ylim(0, 1.1);
    a.set_xticks({1, 2, 4, 8});
    a.set_xlabel("x");
    a.set_ylabel("the curve 1/x");
    a.set_title("Every doubling adds the same area");
    Axes& b = *ax[1];
    const Vec to = points(1, 8.6, 300);
    b.plot(to, at_each(to, [](double v) { return std::log(v); }), color(BLUE), lw(2.6));
    for (const double v : {1.0, 2.0, 4.0, 8.0}) dot(b, v, std::log(v), BLUE, 7);
    for (const double v : {1.0, 2.0, 4.0}) {
        b.plot({v, 2 * v, 2 * v}, {std::log(v), std::log(v), std::log(2 * v)}, color(ORANGE), lw(1.5), ls("--"));
        b.text(2 * v + 0.1, std::log(v) + 0.3, "+0.693", fontsize(10.5), color("#a4540a"), va("center"));
    }
    b.set_xlim(0.7, 9.3);
    b.set_ylim(-0.08, 2.4);
    b.set_xticks({1, 2, 4, 8});
    b.set_xlabel("x");
    b.set_ylabel("area from 1 to x");
    b.set_title("So the area is a logarithm: ln x");
    save(fig, "log_area");
}

// ---------------------------------------------------------------- lesson 5: tails

void fig_tail_mean() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec delay = {1.2, 0.4, 0.2, 0.2};
    const std::vector<std::string> fills = {PALE, "#c4daf7", "#adcbf3", "#97bcee"};
    for (int i = 0; i < 4; ++i) {
        a.rect(0, 0.25 * i, delay[i], 0.25, fc(fills[i]), ec("white"), lw(1.2));
        a.text(delay[i] + 0.02, 0.25 * i + 0.125, f("{:.1f} s", delay[i]), va("center"), fontsize(10.5));
    }
    a.plot({0, 0.2, 0.2, 0.4, 0.4, 1.2, 1.2}, {1, 1, 0.5, 0.5, 0.25, 0.25, 0}, color(RED), lw(2.4));
    a.text(0.66, 0.9, "by rows: ¼ · (0.2 + 0.2 + 0.4 + 1.2) = 0.5", fontsize(10.5), color(BLUE));
    a.text(0.66, 0.8, "by columns: 0.2 · 1 + 0.2 · ½ + 0.8 · ¼ = 0.5", fontsize(10.5), color(RED));
    a.set_xlim(0, 1.75);
    a.set_ylim(0, 1.08);
    a.set_yticks({0, 0.25, 0.5, 0.75, 1}, {"0", "¼", "½", "¾", "1"});
    a.set_xticks({0, 0.2, 0.4, 0.6, 0.8, 1, 1.2, 1.4});
    a.set_xlabel("s: seconds since the write was sent");
    a.set_ylabel("share of the writes that need longer");
    a.set_title("Four delays: the average is an area");
    Axes& b = *ax[1];
    // Two shapes with the same mean of 0.5 s: exponential, and 80% quick ones with 20% slow ones.
    const Fn plain = [](double s) { return std::exp(-s / 0.5); };
    const Fn mixed = [](double s) { return 0.8 * std::exp(-s / 0.15) + 0.2 * std::exp(-s / 1.9); };
    shade(b, plain, 0, 3.2, PALE, 0.4);
    const Vec s = points(0, 3.2);
    b.plot(s, at_each(s, plain), color(BLUE), lw(2.6), label("one kind of delay: area 0.5"));
    b.plot(s, at_each(s, mixed), color(ORANGE), lw(2.6), label("80% quick, 20% slow: area 0.5"));
    b.set_xlim(0, 3.2);
    b.set_ylim(0, 1.08);
    b.set_xlabel("s: seconds since the write was sent");
    b.set_title("Same area, same number of lost writes");
    b.legend(loc("upper right"));
    save(fig, "tail_mean");
}

void fig_endless() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 2, {{1, 1.1}});
    Axes& a = *ax[0];
    const Vec x = points(1, 12, 300);
    for (const auto& [p, c] : {std::pair<double, std::string>{2, GREEN}, {1, RED}}) {
        const double power = p;
        shade(
            a, [=](double v) { return std::pow(v, -power); }, 1, 12, p == 2 ? PALE_GREEN : PALE_RED,
            p == 2 ? 0.6 : 0.4);
        a.plot(x, at_each(x, [=](double v) { return std::pow(v, -power); }), color(c), lw(2.4));
    }
    a.text(2.3, 0.5, "1/x: no limit", fontsize(11.5), color(RED), bold());
    a.annotate("1/x²: area 1", {2.3, 0.1}, {6.3, 0.3}, ha("center"), fontsize(11.5), color(GREEN), bold());
    a.set_xlim(0.6, 12);
    a.set_ylim(0, 1.05);
    a.set_xticks({1, 2, 4, 6, 8, 10, 12});
    a.set_xlabel("x");
    a.set_ylabel("height of the curve");
    a.set_title("Which area is finite? The picture does not tell");
    Axes& b = *ax[1];
    const Vec to = log_points(1, 1e8, 300);
    for (const auto& [p, c, name, at] :
         {std::tuple<double, std::string, std::string, double>{0.8, "#7b1fa2", "x to the power −0.8", 5e3},
          {1, RED, "1/x: a line that never ends", 3e4},
          {1.2, ORANGE, "x to the power −1.2: ends at 5", 2e4},
          {2, GREEN, "1/x²: ends at 1", 2e4}}) {
        const double power = p;
        b.plot(to, at_each(to, [=](double v) { return power_area(power, 1, v); }), color(c), lw(2.4));
        const double y = power_area(p, 1, at);
        if (p == 0.8)
            b.text(1.6e3, 18.6, name, ha("right"), fontsize(10.5), color(c), bold());
        else
            b.text(p == 1 ? 2.6e5 : at, p == 1 ? 10.6 : y + (p == 2 ? 0.45 : 0.75), name, ha("left"), fontsize(10.5),
                   color(c), bold());
    }
    b.set_xscale("log");
    b.set_xlim(1, 1e8);
    b.set_ylim(0, 21);
    b.set_yticks({0, 5, 10, 15, 20});
    b.set_xticks({1, 100, 1e4, 1e6, 1e8}, {"1", "100", "10,000", "1 million", "100 million"});
    b.set_xlabel("b (each step is 100 times as far)");
    b.set_ylabel("area from 1 to b");
    b.set_title("Go farther and farther to the right");
    save(fig, "endless");
}

void fig_rules() {
    Figure fig(13, 4.6);
    auto ax = fig.subplots(1, 3);
    Axes& a = *ax[0];
    const Fn bend = [](double t) { return 1 + 0.35 * t + 1.5 * t * t; };  // t from the middle of the strip
    const Vec t = points(-1, 1);
    const Vec curve_y = at_each(t, bend), middle(t.size(), bend(0)),
              across = at_each(t, [&](double v) { return (bend(-1) + bend(1)) / 2 + (bend(1) - bend(-1)) / 2 * v; });
    a.fill_between(t, 0.0 * ArrD::from(curve_y), curve_y, color(PALE), zorder(0.4));
    a.fill_between(t, curve_y, across, color(PALE_RED), zorder(0.5));
    a.fill_between(t, middle, curve_y, color("#a9d3aa"), zorder(0.45));
    a.plot(t, across, color(RED), lw(2.2));
    a.plot(t, middle, color(GREEN), lw(2.2));
    a.plot(points(-1.18, 1.18), at_each(points(-1.18, 1.18), bend), color("black"), lw(2.4), zorder(3));
    for (const double v : {-1.0, 0.0, 1.0}) {
        a.vline(v, 0, bend(v), color(GREY), lw(1), ls(":"));
        dot(a, v, bend(v), "black", 7);
    }
    a.text(-0.92, 2.72, "straight line across:\nthe red part is too much", fontsize(10), color(RED), bold(),
           va("bottom"));
    a.text(0, 0.55, "flat, as high as the middle:\nthe green corners are missing", ha("center"), va("center"),
           fontsize(10), color(GREEN), bold(), bbox(PALE, "none", 0.1), zorder(4));
    a.set_xlim(-1.2, 1.2);
    a.set_ylim(0, 3.6);
    a.set_xticks({-1, 0, 1}, {"x", "middle", "x + h"});
    a.set_yticks({});
    a.set_title("One strip, two ways to cut its top");
    Axes& b = *ax[1];
    const double truth = 0.5 - bell_tail(1);
    for (const auto& [name, c, rule] :
         {std::tuple<std::string, std::string, double (*)(const Fn&, double, double, i64)>{"left edge", GREY,
                                                                                           left_edge},
          {"straight line across", RED, trapezoid},
          {"middle", GREEN, midpoint},
          {"Simpson", BLUE, simpson}}) {
        Vec n, error;
        for (i64 k = 1; k <= 1024; k *= 2) {
            n.push_back(static_cast<double>(k));
            error.push_back(std::max(1e-17, std::abs(rule(bell, 0, 1, k) - truth)));
        }
        b.plot(n, error, "o-", color(c), lw(1.8), ms(4.5), label(name));
    }
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_ylim(1e-17, 1e3);
    b.set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
    b.set_yticks({1e-16, 1e-12, 1e-8, 1e-4, 1}, {"$10^{-16}$", "$10^{-12}$", "$10^{-8}$", "$10^{-4}$", "1"});
    b.set_xlabel("number of strips");
    b.set_ylabel("error of the area");
    b.set_title("The bell curve from 0 to 1");
    b.legend(loc("upper right"));
    Axes& d = *ax[2];
    const Vec z = points(0.5, 6.4);
    d.plot(z, at_each(z, bell_tail), color(BLUE), lw(2.6), label("area to the right of z"));
    d.plot(z, at_each(z, [](double v) { return bell(v) / v; }), color(ORANGE), lw(1.8), ls("--"),
           label("estimate: height / z"));
    for (const auto& [level, name] :
         {std::pair<double, std::string>{1, "level 1: 10%"}, {2, "level 2: 1%"}, {8, "level 8: 1 in 100 million"}}) {
        const double chance = std::pow(10, -level), at = -normal_quantile(chance);
        dot(d, at, chance, RED, 8);
        if (level < 8)
            d.text(at + 0.2, chance * 1.5, name, fontsize(10.5), color(RED), bold());
        else
            d.text(at - 0.2, chance * 0.5, name, ha("right"), va("top"), fontsize(10.5), color(RED), bold());
    }
    d.set_yscale("log");
    d.set_xlim(0.4, 6.4);
    d.set_ylim(1e-10, 30);
    d.set_xticks({1, 2, 3, 4, 5, 6});
    d.set_yticks({1e-10, 1e-8, 1e-6, 1e-4, 1e-2, 1},
                 {"$10^{-10}$", "$10^{-8}$", "$10^{-6}$", "$10^{-4}$", "$10^{-2}$", "1"});
    d.set_xlabel("z: standard deviations above the mean");
    d.set_ylabel("chance to be that late or later");
    d.set_title("The tail of the bell curve");
    d.legend(loc("upper right"));
    save(fig, "rules");
}

}  // namespace

int main() {
    fig_day();
    fig_squeeze();
    fig_backlog();
    fig_strip();
    fig_refresh();
    fig_average();
    fig_weeks();
    fig_circle();
    fig_sum_area();
    fig_log_area();
    fig_tail_mean();
    fig_endless();
    fig_rules();
    print("13 figures saved to integrals/images/");
}
