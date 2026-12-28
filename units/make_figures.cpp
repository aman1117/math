/// Draw the pictures used in units/README.md (saved to units/images/). Every number in them is
/// computed here.
///
///     ./run units/make_figures
#include <algorithm>
#include <cmath>

#include "common/plot.hpp"
#include "common/random.hpp"
#include "units/day.hpp"
#include "units/units.hpp"

using namespace lab;
using namespace lab::plot;
using units::chain;
using units::Chain;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PURPLE = "#7b3fa0";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  PALE_GREY = "#eeeeee";

void save(Figure& fig, const std::string& name) { fig.save("units/images/" + name + ".svg"); }
double value(const std::vector<std::string>& factors) { return units::result(chain(factors)).value; }

// ---------------------------------------------------------------- 1. units cancel

/// A number (black) and its unit (coloured, struck through when it cancels), centred on x. `width` is the width of
/// the unit in points; the axes below use points as their unit.
void term(Axes& ax, double x, double y, const std::string& number, const std::string& unit, const std::string& c,
          double width, bool cancels) {
    ax.text(x - width / 2 - 3, y, number, ha("right"), va("center"), fontsize(19));
    ax.text(x - width / 2 + 3, y, unit, ha("left"), va("center"), fontsize(19), color(c), bold());
    if (cancels) ax.plot({x - width / 2 - 1, x + width / 2 + 7}, {y - 9, y + 9}, color(c), lw(2.4), zorder(4));
}

void fig_cancel() {
    const double hours = value({"300 GB", "8 bit/B", "/ 60 Mbit/s", "/ 3600 s/h"});
    Figure fig(11, 2.5);
    Axes& ax = fig.axes();
    ax.set_xlim(0, 780);
    ax.set_ylim(0, 168);
    ax.axis_off();
    const double mid = 92, up = 24;
    term(ax, 115, mid, "300 · $10^9$", "B", BLUE, 14, true);
    term(ax, 243, mid + up, "8", "bit", ORANGE, 26, true);
    term(ax, 243, mid - up, "1", "B", BLUE, 14, true);
    term(ax, 390, mid + up, "1", "s", PURPLE, 11, true);
    term(ax, 415, mid - up, "60 · $10^6$", "bit", ORANGE, 26, true);
    term(ax, 555, mid + up, "1", "h", GREEN, 12, false);
    term(ax, 568, mid - up, "3,600", "s", PURPLE, 11, true);
    for (const auto& [x0, x1] : std::vector<std::pair<double, double>>{{208, 272}, {325, 452}, {506, 594}})
        ax.plot({x0, x1}, {mid, mid}, color("black"), lw(1.6));
    for (const double x : {166.0, 298.0, 479.0}) ax.text(x, mid, "×", ha("center"), va("center"), fontsize(19));
    ax.text(620, mid, "=", ha("center"), va("center"), fontsize(19));
    ax.text(676, mid, f("{:.1f}", hours), ha("right"), va("center"), fontsize(23), bold());
    ax.text(682, mid, "h", ha("left"), va("center"), fontsize(23), bold(), color(GREEN));
    const std::vector<std::pair<double, std::string>> under = {{100, "what must be copied"},
                                                               {240, "bytes to bits"},
                                                               {388, "the link, upside down"},
                                                               {550, "seconds to hours"},
                                                               {672, "only hours are left"}};
    for (const auto& [x, t] : under) ax.text(x, 26, t, ha("center"), va("center"), fontsize(11), color(GREY));
    save(fig, "cancel");
}

// ---------------------------------------------------------------- 2. bandwidth and distance

void fig_link() {
    const double km = 5600, on_the_way = km / 200;  // light in glass: 200 km per millisecond
    Figure fig(11.5, 4);
    auto ax = fig.subplots(1, 2);
    std::size_t k = 0;
    for (const double gbit : {1.0, 10.0}) {
        Axes& a = *ax[k++];
        const double push = 8 / gbit;  // 1 MB = 8 Mbit; 1 Gbit/s is 1 Mbit per millisecond
        a.polygon({{0, 0}, {on_the_way, km}, {on_the_way + push, km}, {push, 0}}, fc(PALE), ec(BLUE), lw(1.6));
        a.text(on_the_way / 2 - 1.6, km / 2 + 250, "first byte", ha("right"), va("center"), fontsize(10.5),
               color(BLUE));
        a.text(on_the_way / 2 + push + 1.6, km / 2 - 250, "last byte", ha("left"), va("center"), fontsize(10.5),
               color(BLUE));
        a.arrow({0, -420}, {push, -420}, color(ORANGE), arrowstyle(push > 2 ? "<->" : "-"), lw(push > 2 ? 1.8 : 4),
                shrink(0));
        a.text(push + 0.8, -420, f("{:g} ms: size / bandwidth", push), ha("left"), va("center"), fontsize(11),
               color(ORANGE), bold());
        a.arrow({0, km + 420}, {on_the_way, km + 420}, color(GREEN), arrowstyle("<->"), lw(1.8), shrink(0));
        a.text(on_the_way / 2, km + 820, f("{:g} ms: distance / speed", on_the_way), ha("center"), va("center"),
               fontsize(11), color(GREEN), bold());
        a.axvline(on_the_way + push, color(GREY), ls(":"), lw(1.3));
        a.set_xlim(-1, 42);
        a.set_ylim(-900, km + 1250);
        a.set_yticks({0, km}, {"New York", "London"});
        a.set_xticks({0, 10, 20, 30, 40});
        a.set_xlabel("time (ms)");
        a.set_title(f("{:g} Gbit/s: 1 MB has arrived after {:g} ms", gbit, on_the_way + push));
    }
    save(fig, "link");
}

// ---------------------------------------------------------------- 3. amplification

void fig_amplification() {
    Figure fig(11.5, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.set_xlim(-1.4, 12.6);
    a.set_ylim(-0.5, 2.55);
    a.axis_off();
    const auto dot = [&](double x, double y, const std::string& c) {
        a.plot({x}, {y}, "o", color(c), ms(13), zorder(3));
    };
    for (int call = 0; call < 4; ++call) {
        const double x = 1.5 + 3 * call;
        a.plot({6, x}, {2, 1}, color(GREY), lw(1.3));
        for (int query = 0; query < 3; ++query) {
            a.plot({x, x - 1 + query}, {1, 0}, color(GREY), lw(1.3));
            dot(x - 1 + query, 0, ORANGE);
        }
        dot(x, 1, BLUE);
    }
    dot(6, 2, GREEN);
    a.text(6.6, 2.04, "1 page view", va("center"), fontsize(11.5), color(GREEN), bold());
    a.text(-1.4, 1.3, "× 4 calls", va("center"), fontsize(11.5), color(BLUE), bold());
    a.text(-1.4, 0.34, "× 3\nqueries", va("center"), fontsize(11.5), color(ORANGE), bold());
    a.text(6, -0.42, "1 × 4 × 3 = 12 queries", ha("center"), va("center"), fontsize(11.5), bold());
    a.set_title("A chain of calls multiplies");
    Axes& b = *ax[1];
    const double useful = 16e3, list = 7.8e6,
                 side = std::sqrt(list / useful);  // areas to scale: the small square has side 1
    b.set_aspect_equal();
    b.set_xlim(-15, side + 1);
    b.set_ylim(-3.5, side + 1);
    b.axis_off();
    b.rect(0, 0, side, side, fc(PALE_RED), ec(RED), lw(1.6));
    b.rect(-3.2, 0, 1, 1, fc(BLUE), ec(BLUE), lw(1));
    b.text(side / 2, side / 2, f("written with it:\na list of free pages, 7.8 MB\n\n{:.0f} × 16 kB", list / useful),
           ha("center"), va("center"), fontsize(12), color(RED));
    b.text(-3.9, 0.5, "useful data:\nat most 16 kB", ha("right"), va("center"), fontsize(12), color(BLUE), bold());
    b.set_title("One write at Roblox in 2021 (areas to scale)");
    save(fig, "amplification");
}

// ---------------------------------------------------------------- 4. size for the peak

void fig_headroom() {
    const double average = value({"100 M link/day", "100 click/link", "/ 86400 s/day"}) / 1000,
                 one = 20;  // thousand clicks per second
    const int per_hour = 10;
    const std::vector<double> day = units::day_curve(3, 20, per_hour);
    std::vector<double> hours, load, over;
    const double few = std::ceil(average / one), many = std::ceil(3 * average / (0.7 * one));
    for (std::size_t i = 0; i < day.size(); ++i) {
        hours.push_back(static_cast<double>(i) / per_hour);
        load.push_back(day[i] * average);
        over.push_back(std::max(load.back(), few * one));
    }
    hours.push_back(24);
    load.push_back(load[0]);
    over.push_back(over[0]);
    Figure fig(10.5, 4.4);
    Axes& ax = fig.axes();
    ax.fill_between(hours, load, 0.0, color(PALE), zorder(1));
    ax.fill_between(hours, over, few * one, color(PALE_RED), zorder(1.5));
    ax.plot(hours, load, color(BLUE), lw(2.4));
    ax.axhline(few * one, color(RED), lw(1.8));
    ax.axhline(many * one, color(GREEN), lw(1.8));
    ax.axhline(0.7 * many * one, color(GREEN), lw(1.3), ls("--"));
    ax.text(1.3, few * one + 9, f("{:.0f} servers, bought for the average: {:.0f},000", few, few * one), fontsize(11),
            color(RED), bold());
    ax.text(1.3, many * one + 9, f("{:.0f} servers, bought for the peak: {:.0f},000", many, many * one), fontsize(11),
            color(GREEN), bold());
    ax.text(1.3, 0.7 * many * one + 9, "70% of that: the busiest they should be", fontsize(11), color(GREEN));
    const double above = static_cast<double>(units::moments_above(day, few * one / average)) / per_hour;
    ax.text(20, 0.52 * 3 * average, f("overloaded:\n{:.0f} hours a day", above), ha("center"), va("center"),
            fontsize(11), color(RED), bold());
    ax.set_xlim(0, 24);
    ax.set_ylim(0, 560);
    ax.set_xticks({0, 4, 8, 12, 16, 20, 24});
    ax.set_xlabel("hour of a made-up day");
    ax.set_ylabel("thousand clicks per second");
    ax.set_title("The average is a bad size: the evening is three times as busy", bold());
    save(fig, "headroom");
}

// ---------------------------------------------------------------- 5. peaks at different times

void fig_regions() {
    const std::vector<double> A = {10, 20, 60, 30}, B = {60, 30, 10, 20}, x = {1, 2, 3, 4};
    std::vector<double> both(4);
    for (std::size_t i = 0; i < 4; ++i) both[i] = A[i] + B[i];
    Figure fig(12, 3.9);
    auto ax = fig.subplots(1, 3);
    const auto draw = [&](Axes& a, const std::vector<double>& v, const std::string& name) {
        const double peak = *std::max_element(v.begin(), v.end()), mean = (v[0] + v[1] + v[2] + v[3]) / 4;
        a.axhline(mean, color(GREY), ls("--"), lw(1.4), zorder(3));
        a.set_ylim(0, 135);
        a.set_xticks(x, {"0–6 h", "6–12 h", "12–18 h", "18–24 h"});
        a.set_xlim(0.4, 4.6);
        a.set_title(f("{}: peak {:g}, average {:g}, ratio {:.3g}", name, peak, mean, peak / mean));
        a.text(4.55, mean + 3, "average", ha("right"), fontsize(10), color(GREY));
    };
    ax[0]->bar(x, A, 0.7, color(BLUE));
    draw(*ax[0], A, "Region A");
    ax[1]->bar(x, B, 0.7, color(ORANGE));
    draw(*ax[1], B, "Region B");
    ax[2]->bar(x, A, 0.7, color(BLUE));
    ax[2]->bar(x, B, 0.7, base(A), color(ORANGE));
    draw(*ax[2], both, "Together");
    ax[2]->axhline(120, color(RED), lw(1.8));
    ax[2]->text(2.5, 124, "both peaks at the same time: 120", ha("center"), fontsize(10.5), color(RED), bold());
    ax[0]->set_ylabel("requests per second");
    save(fig, "regions");
}

// ---------------------------------------------------------------- 6. fixed cost and tiers

void fig_cost() {
    Figure fig(11.5, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double fixed = 60000, each = 0.2;  // cents per month, cents per order
    std::vector<double> n, whole, share;
    for (double e = 3.7; e <= 7.001; e += 0.05) {
        n.push_back(std::pow(10, e));
        whole.push_back(fixed / n.back() + each);
        share.push_back(fixed / n.back());
    }
    a.fill_between(n, whole, each, color(PALE_ORANGE), zorder(1));
    a.fill_between(n, std::vector<double>(n.size(), each), 0.0, color(PALE), zorder(1));
    a.plot(n, whole, color("black"), lw(2.2));
    a.set_xscale("log");
    a.set_ylim(0, 8);
    a.set_xlim(n.front(), n.back());
    for (const double orders : {1e4, 1e5, 1e6}) {
        const double cents = fixed / orders + each;
        a.plot({orders}, {cents}, "o", color("black"), ms(8), zorder(4));
        a.text(orders * 1.12, cents + 0.35, f("{:.2g} cents", cents), fontsize(10.5), bold());
    }
    a.text(7.2e3, 1.6, "share of the\nfixed 600 dollars", ha("left"), va("center"), fontsize(10.5), color(ORANGE));
    a.annotate("0.2 cents for the\norder itself", {6e6, 0.1}, {3.6e6, 2.6}, fontsize(10.5), color(BLUE));
    a.set_xticks({1e4, 1e5, 1e6, 1e7}, {"10 thousand", "100 thousand", "1 million", "10 million"});
    a.set_xlabel("orders per month");
    a.set_ylabel("cost of one order (cents)");
    a.set_title("Many orders share the fixed cost");
    Axes& b = *ax[1];
    const std::vector<std::pair<double, double>> tiers = {
        {10, 9}, {40, 8.5}, {100, 7}, {850, 5}};  // TB in the tier, cents per GB
    std::vector<double> tb, average;
    const auto bill = [&](double x) {  // in TB × cents per GB
        double left = x, sum = 0;
        for (const auto& [size, price] : tiers) {
            sum += std::min(left, size) * price;
            left -= std::min(left, size);
        }
        return sum;
    };
    for (double e = 0; e <= 3.0001; e += 0.01) {
        tb.push_back(std::pow(10, e));
        average.push_back(bill(tb.back()) / tb.back());
    }
    double from = 0;
    for (const auto& [size, price] : tiers) {
        const double left = std::max(from, 1.0), right = from + size;
        b.rect(left, 0, right - left, price, fc(PALE), ec("white"), lw(1), zorder(1));
        b.plot({left, right}, {price, price}, color(BLUE), lw(3), zorder(2));
        b.text(std::sqrt(left * right), price - 0.75, f("{:g}", price), ha("center"), fontsize(11), color(BLUE),
               bold());
        from += size;
    }
    b.plot(tb, average, color(ORANGE), lw(2.4), zorder(3));
    b.plot({1000}, {average.back()}, "o", color(ORANGE), ms(8), zorder(4));
    b.annotate(f("average of\n1 PB: {:.2f}", average.back()), {1000, average.back()}, {480, 8.6}, fontsize(11),
               color(ORANGE), bold());
    b.text(31, 1.2, "price of the next GB (blue)", ha("center"), fontsize(11), color(BLUE));
    b.set_xscale("log");
    b.set_xlim(1, 1080);
    b.set_ylim(0, 10);
    b.set_xticks({1, 10, 50, 150, 1000}, {"1", "10", "50", "150", "1,000"});
    b.set_xlabel("traffic in the month (TB)");
    b.set_ylabel("cents per GB");
    b.set_title("Tiers: every GB pays the price of its own step");
    save(fig, "cost");
}

// ---------------------------------------------------------------- 7. a latency budget

void fig_budget() {
    struct Stage {
        std::string name;
        double ms;
    };
    const std::vector<Stage> stages = {{"user features", 10}, {"user vector", 5},    {"ten sources at once", 30},
                                       {"filters", 5},        {"light ranking", 20}, {"features, heavy ranking", 60},
                                       {"re-ranking", 10},    {"network", 20},       {"slack", 40}};
    const std::vector<double> sources = {12, 30, 18, 9,  22,
                                         26, 14, 20, 11, 24};  // made-up: the budget only fixes the slowest one
    Figure fig(11, 4.6);
    Axes& ax = fig.axes();
    double at = 0, y = 10, waited_at = 0;  // waited_at: the height at which the last bar ended
    std::vector<double> ticks;
    std::vector<std::string> names;
    for (const Stage& s : stages) {
        const bool parallel = s.ms == 30, slack = s.name == "slack";
        const double height = parallel ? 2.2 : 0.7, top = y - 0.22;
        const double middle = top - height / 2;
        if (at > 0) ax.plot({at, at}, {waited_at, top}, color(GREY), ls(":"), lw(1.2));
        if (parallel) {
            for (std::size_t i = 0; i < sources.size(); ++i) {
                const double row = top - 0.22 * static_cast<double>(i + 1);
                ax.rect(at, row, sources[i], 0.17, fc(sources[i] == 30 ? ORANGE : "#f3b27a"), ec("none"), zorder(2));
                if (sources[i] == 30) waited_at = row;
            }
        } else {
            ax.rect(at, middle - height / 2, s.ms, height, fc(slack ? PALE_GREY : BLUE), ec(slack ? GREY : "none"),
                    lw(1), hatch(slack ? "///" : ""), zorder(2));
            waited_at = middle - height / 2;
        }
        const std::string words = parallel ? "30 ms: you wait for the slowest, not for the sum" : f("{:g} ms", s.ms);
        if (slack)
            ax.text(at - 1.5, middle, words, ha("right"), va("center"), fontsize(10.5), color(GREY));
        else
            ax.text(at + s.ms + 1.5, middle, words, va("center"), fontsize(10.5), color(parallel ? ORANGE : "#1a1a1a"));
        ticks.push_back(middle);
        names.push_back(s.name);
        at += s.ms;
        y = top - height;
    }
    ax.set_yticks(ticks, names);
    ax.set_xlim(0, 204);
    ax.set_ylim(y - 0.3, 10);
    ax.set_xticks({0, 50, 100, 150, 200});
    ax.axvline(200, color(RED), lw(1.8));
    ax.set_xlabel("milliseconds since the request arrived");
    ax.set_title(f("Where the {:g} ms of a page go", at), bold());
    save(fig, "budget");
}

// ---------------------------------------------------------------- 8. errors in a product

void fig_errors() {
    Figure fig(11.5, 4.3);
    auto ax = fig.subplots(1, 2, {{1, 1.25}});
    Axes& a = *ax[0];
    const double e = 0.2, d = 0.1;
    a.set_aspect_equal();
    a.set_xlim(-0.16, 1.36);
    a.set_ylim(-0.12, 1.24);
    a.axis_off();
    a.rect(0, 0, 1, 1, fc(PALE), ec(BLUE), lw(1.6));
    a.rect(1, 0, e, 1, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
    a.rect(0, 1, 1, d, fc(PALE_ORANGE), ec(ORANGE), lw(1.4));
    a.rect(1, 1, e, d, fc(PALE_RED), ec(RED), lw(1.4));
    a.text(0.5, 0.5, "the truth: 100%", ha("center"), va("center"), fontsize(12), color(BLUE), bold());
    a.text(1 + e / 2, 0.5, "+20%", ha("center"), va("center"), fontsize(11.5), color(ORANGE), bold(), rotation(90));
    a.text(0.5, 1 + d / 2, "+10%", ha("center"), va("center"), fontsize(11.5), color(ORANGE), bold());
    a.text(1 + e + 0.03, 1 + d / 2, f("+{:g}%", 100 * e * d), va("center"), fontsize(11.5), color(RED), bold());
    a.text(0.5, -0.07, "20% too wide", ha("center"), va("center"), fontsize(11));
    a.text(-0.07, 0.5, "10% too high", ha("center"), va("center"), fontsize(11), rotation(90));
    a.set_title(f("1.2 × 1.1 = {:g}: almost 20% + 10%", (1 + e) * (1 + d)));
    Axes& b = *ax[1];
    std::vector<double> n, product, sum;
    for (int i = 0; i <= 10; ++i) {
        n.push_back(i);
        product.push_back(std::pow(1.16, i));
        sum.push_back(1 + 0.16 * i);
    }
    b.plot(n, product, "o-", color(RED), lw(2.2), ms(6));
    b.plot(n, sum, "o-", color(ORANGE), lw(2.2), ms(6));
    b.axhline(1, color(GREY), ls(":"), lw(1.3));
    b.text(7.7, 3.75, "what happens:\n1.16 × 1.16 × ...", ha("right"), va("center"), fontsize(11), color(RED), bold());
    b.text(8.3, 1.62, "adding the\npercentages", ha("center"), va("center"), fontsize(11), color(ORANGE), bold());
    b.annotate(f("5 factors: {:.1f} times\nthe truth, not {:.1f}", product[5], sum[5]), {5, product[5]}, {2.4, 2.9},
               fontsize(11));
    b.set_xlim(-0.2, 10.2);
    b.set_ylim(0.8, 4.7);
    b.set_xticks({0, 2, 4, 6, 8, 10});
    b.set_xlabel("number of factors, each 16% too large");
    b.set_ylabel("result / truth");
    b.set_title("In a long chain the small corners add up");
    save(fig, "errors");
}

// ---------------------------------------------------------------- 9. a product of guesses

void fig_guesses() {
    Figure fig(11.5, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    std::vector<double> cases(6, 0), x = {1, 2, 3, 4, 5, 6};
    for (int pattern = 0; pattern < 32; ++pattern) {  // bit j says whether guess j is too high
        int high = 0;
        for (int j = 0; j < 5; ++j) high += pattern >> j & 1;
        ++cases[static_cast<std::size_t>(high)];
    }
    a.bar(x, cases, 0.75, colors({"#e08a8a", "#f0c27a", GREEN, GREEN, "#f0c27a", "#e08a8a"}));
    for (std::size_t i = 0; i < 6; ++i)
        a.text(x[i], cases[i] + 0.25, f("{:g}", cases[i]), ha("center"), fontsize(11), bold());
    a.set_xticks(x, {"÷ 32", "÷ 8", "÷ 2", "× 2", "× 8", "× 32"});
    a.set_ylim(0, 13);
    a.text(3.5, 11.6, f("{:g} of 32: as good as one guess", cases[2] + cases[3]), ha("center"), fontsize(11),
           color(GREEN), bold());
    a.set_xlabel("the result is off by");
    a.set_ylabel("number of cases");
    a.set_title("5 guesses, each wrong by a factor of 2");
    Axes& b = *ax[1];
    Generator rng(0);
    std::vector<double> n, half, most, worst;
    for (int m = 1; m <= 10; ++m) {
        std::vector<double> off;
        for (int i = 0; i < 40000; ++i) {
            double exponent = 0;
            for (int j = 0; j < m; ++j) exponent += rng.uniform(-1, 1);
            off.push_back(std::pow(2, std::abs(exponent)));
        }
        std::sort(off.begin(), off.end());
        n.push_back(m);
        half.push_back(off[off.size() / 2]);
        most.push_back(off[off.size() * 9 / 10]);
        worst.push_back(std::pow(2, m));
    }
    b.plot(n, worst, "o-", color(RED), lw(2), ms(6));
    b.plot(n, most, "o-", color(ORANGE), lw(2), ms(6));
    b.plot(n, half, "o-", color(GREEN), lw(2), ms(6));
    b.set_yscale("log");
    b.set_ylim(1, 2000);
    b.set_yticks({1, 2, 5, 10, 100, 1000}, {"1", "2", "5", "10", "100", "1,000"});
    b.set_xticks({1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
    b.text(6.4, 150, "worst possible", ha("right"), fontsize(11), color(RED), bold());
    b.text(10, most.back() * 1.5, "9 of 10 results are within", ha("right"), fontsize(11), color(ORANGE), bold());
    b.text(10, half.back() * 0.52, "half of the results are within", ha("right"), fontsize(11), color(GREEN), bold());
    b.set_xlabel("how many guesses are multiplied");
    b.set_ylabel("off by a factor of");
    b.set_title("Usual errors grow slowly");
    save(fig, "guesses");
}

// ---------------------------------------------------------------- 10. two routes to one number

void fig_two_routes() {
    const auto bits_per_day = units::result(chain({"1e9 h/day", "3600 s/h", "2 Mbit/s"}));
    const auto route1 = units::result(chain({"1e9 h/day", "3600 s/h", "2 Mbit/s", "/ 86400 s/day"}));
    const double watching = value({"1e9 h/day", "/ 24 h/day"});
    const double world = value({"7.3e21 B/year", "8 bit/B", "/ 31536000 s/year"});
    Figure fig(12, 4.7);
    Axes& ax = fig.axes();
    ax.set_xlim(0, 120);
    ax.set_ylim(0, 47);
    ax.axis_off();
    const auto box = [&](double x, double y, double w, double h, const std::string& t, const std::string& fill,
                         const std::string& edge) {
        ax.box(x, y, w, h, t, fc(fill), ec(edge), fontsize(11.5), rounding(1.2));
    };
    const auto step = [&](Point from, Point to, Point at, const std::string& t, const std::string& c) {
        ax.arrow(from, to, color(c), lw(1.8), shrink(1));
        ax.text(at.first, at.second, t, ha("center"), va("center"), fontsize(10.5), color(c));
    };
    box(13, 29, 23, 10, "1 billion hours\nwatched per day", PALE_GREY, GREY);
    box(57, 40, 24, 9, f("{:.1f} · $10^{{18}}$ bit\nper day", bits_per_day.value / 1e18), PALE, BLUE);
    box(57, 20, 24, 9, f("{:.0f} million people\nwatching right now", watching / 1e6), PALE_ORANGE, ORANGE);
    box(106, 30, 24, 10, f("{:.0f} Tbit/s\non average", route1.value / 1e12), PALE_GREEN, GREEN);
    step({25, 33}, {44.6, 39}, {33, 41.5}, "× 3,600 s/h\n× 2 Mbit/s", BLUE);
    step({69.4, 40}, {93.6, 33}, {82, 41}, "÷ 86,400 s/day", BLUE);
    step({25, 26}, {44.6, 21}, {33, 18.7}, "÷ 24 h/day", ORANGE);
    step({69.4, 20}, {93.6, 27.4}, {82, 19.4}, "× 2 Mbit/s", ORANGE);
    ax.text(32, 46, "route 1: count the bits of a day", ha("center"), fontsize(11), color(BLUE), bold());
    ax.text(32, 12.8, "route 2: count the people", ha("center"), fontsize(11), color(ORANGE), bold());
    box(13, 4.6, 23, 8.6, "all internet traffic\n2024: 7.3 · $10^{21}$ B", PALE_GREY, GREY);
    box(57, 4.6, 24, 8.6, f("{:,.0f} Tbit/s\non average", std::round(world / 1e13) * 10), PALE_GREY, GREY);
    step({25, 4.6}, {44.6, 4.6}, {34.7, 7.2}, "× 8 ÷ 31,536,000", GREY);
    ax.arrow({69.4, 4.6}, {106, 24.6}, color(GREY), lw(1.6), ls("--"), curve(0.25), shrink(1));
    ax.text(89, 3.6,
            f("a check from outside: {:.1f}% of everything.\nPossible for the largest video site.",
              100 * route1.value / world),
            ha("left"), va("center"), fontsize(10.5), color("#444444"));
    save(fig, "two_routes");
}

// ---------------------------------------------------------------- 11. which guess matters

void fig_sensitivity() {
    // 64 GB of memory per server, half of it for connections.
    const auto servers = [](double users_m, double online, double kb, double busy) {
        return std::ceil(users_m * 1e6 * online / (32e9 / (kb * 1e3) * busy) - 1e-9);
    };
    struct Guess {
        std::string name, low, high;
        double at_low, at_high;
    };
    const std::vector<Guess> guesses = {
        {"memory per connection", "16 KB", "64 KB", servers(500, 0.3, 16, 0.7), servers(500, 0.3, 64, 0.7)},
        {"share of users online", "20%", "40%", servers(500, 0.2, 32, 0.7), servers(500, 0.4, 32, 0.7)},
        {"users per day", "400 M", "600 M", servers(400, 0.3, 32, 0.7), servers(600, 0.3, 32, 0.7)},
        {"how full a server may be", "80%", "60%", servers(500, 0.3, 32, 0.8), servers(500, 0.3, 32, 0.6)}};
    const double base_case = servers(500, 0.3, 32, 0.7);
    Figure fig(10.5, 3.7);
    Axes& ax = fig.axes();
    std::vector<double> y;
    std::vector<std::string> names;
    for (std::size_t i = 0; i < guesses.size(); ++i) {
        const Guess& g = guesses[i];
        const double at = static_cast<double>(guesses.size() - i);
        ax.rect(g.at_low, at - 0.3, base_case - g.at_low, 0.6, fc("#9dbdec"), ec("none"));
        ax.rect(base_case, at - 0.3, g.at_high - base_case, 0.6, fc("#f3b27a"), ec("none"));
        ax.text(g.at_low - 4, at, f("{}: {:.0f}", g.low, g.at_low), ha("right"), va("center"), fontsize(10.5));
        ax.text(g.at_high + 4, at, f("{}: {:.0f}", g.high, g.at_high), va("center"), fontsize(10.5));
        y.push_back(at);
        names.push_back(g.name);
    }
    ax.vline(base_case, 0.5, 4.45, color("black"), lw(1.6));
    ax.text(base_case, 4.6, f("our estimate: {:.0f} servers", base_case), ha("center"), fontsize(11), bold());
    ax.set_yticks(y, names);
    ax.set_ylim(0.5, 4.95);
    ax.set_xlim(0, 500);
    ax.set_xlabel("servers for the open connections of a chat app");
    ax.set_title("Change one guess at a time", bold());
    save(fig, "sensitivity");
}

}  // namespace

int main() {
    fig_cancel();
    fig_link();
    fig_amplification();
    fig_headroom();
    fig_regions();
    fig_cost();
    fig_budget();
    fig_errors();
    fig_guesses();
    fig_two_routes();
    fig_sensitivity();
    print("11 figures saved to units/images/");
}
