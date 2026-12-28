/// Draw the pictures used in decisions/README.md (saved to decisions/images/). Every number in them
/// is computed here, or it is a measurement whose source is linked in the README.
///
///     ./run decisions/make_figures
#include <algorithm>
#include <cmath>
#include <optional>

#include "common/plot.hpp"
#include "common/random.hpp"
#include "decisions/rules.hpp"

using namespace lab;
using namespace lab::plot;
using decisions::Rule;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PURPLE = "#7b4fb0";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_RED = "#f7c1c1";

void save(Figure& fig, const std::string& name) { fig.save("decisions/images/" + name + ".svg"); }

std::string percent(double v) { return f("{:.0f}%", 100 * v); }

/// n + 1 numbers from lo to hi with equal steps.
Vec steps(double lo, double hi, int n) {
    Vec v;
    for (int i = 0; i <= n; ++i) v.push_back(lo + (hi - lo) * i / n);
    return v;
}
template <class F>
Vec apply(const Vec& x, F fn) {
    Vec y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}

// ---------------------------------------------------------------- 1. two costs, one threshold

void fig_threshold() {
    Figure fig(11.5, 4.5);
    auto ax = fig.subplots(1, 2);
    struct Shop {
        std::string title;
        double miss, wrong;
    };
    const std::vector<Shop> shops = {{"Shoes: a missed fraud costs 57, a wrong block 18", 57, 18},
                                     {"Game key: a missed fraud costs 21, a wrong block 54", 21, 54}};
    for (std::size_t k = 0; k < shops.size(); ++k) {
        Axes& a = *ax[k];
        const double miss = shops[k].miss, wrong = shops[k].wrong, turn = decisions::threshold(wrong, miss), p = 0.4;
        const auto pass = [&](double x) { return x * miss; };
        const auto block = [&](double x) { return (1 - x) * wrong; };
        const Vec all = steps(0, 1, 100), left = steps(0, turn, 60), right = steps(turn, 1, 60);
        a.rect(0, 0, turn, 66, fc(PALE_ORANGE), ec("none"), alpha(0.45), zorder(0));
        a.rect(turn, 0, 1 - turn, 66, fc(PALE), ec("none"), alpha(0.55), zorder(0));
        a.plot(all, apply(all, pass), color(ORANGE), lw(1.3));
        a.plot(all, apply(all, block), color(BLUE), lw(1.3));
        a.plot(left, apply(left, pass), color(ORANGE), lw(4.5));
        a.plot(right, apply(right, block), color(BLUE), lw(4.5));
        a.vline(turn, 0, 66, color(GREY), ls("--"), lw(1.3));
        a.plot({p, p}, {pass(p), block(p)}, "o", color("#222222"), ms(7), zorder(5));
        a.text(p + 0.022, pass(p) - 2, f("{:.2f}", pass(p)), va("center"), fontsize(10), bold());
        a.text(p + 0.022, block(p) + 2.2, f("{:.2f}", block(p)), va("center"), fontsize(10), bold());
        a.text(turn, 62, percent(turn), ha("center"), va("center"), fontsize(12), bold(),
               bbox("white", "#bbbbbb", 0.25));
        a.text(k == 0 ? turn / 2 : 0.52, 54, "let it\nthrough", ha("center"), va("center"), fontsize(11), color(ORANGE),
               bold());
        a.text((turn + 1) / 2, 54, "block it", ha("center"), va("center"), fontsize(11), color(BLUE), bold());
        a.text(k == 0 ? 0.70 : 0.93, k == 0 ? 43.5 : 22.5, f("p · {:g}", miss), ha("right"), fontsize(11),
               color(ORANGE));
        a.text(k == 0 ? 0.72 : 0.13, k == 0 ? 7.5 : 49, f("(1 − p) · {:g}", wrong), fontsize(11), color(BLUE));
        a.set_xlim(0, 1);
        a.set_ylim(0, 66);
        a.xformat(percent);
        a.set_xlabel("probability of fraud, p");
        if (k == 0) a.set_ylabel("average loss per payment (dollars)");
        a.set_title(shops[k].title);
    }
    save(fig, "threshold");
}

// ---------------------------------------------------------------- 2. the same average, another risk

void fig_same_average() {
    Figure fig(10.5, 4.6);
    Axes& ax = fig.axes();
    const double blocks = 1e7, groups = 333, one = choose(10, 3) / choose(1000, 3), mean = blocks * one;
    Generator rng(17);  // a typical run: two groups die, and 2.4 is the average
    const int failures = 10000;
    Vec at = {0}, scattered = {0}, grouped = {0};
    double a = 0, b = 0;
    for (int i = 1; i <= failures; ++i) {
        a += static_cast<double>(rng.poisson(mean));
        if (rng.random() < groups * one) b += blocks / groups;
        if (i % 10 == 0) {
            at.push_back(i);
            scattered.push_back(a);
            grouped.push_back(b);
        }
    }
    ax.plot(at, scattered, color(BLUE), lw(2.6));
    ax.step(at, grouped, where("post"), color(ORANGE), lw(2.6));
    ax.text(6300, 52500, f("copies on random machines:\nabout {:.0f} blocks in almost every failure", mean),
            ha("right"), va("bottom"), fontsize(11), color(BLUE), bold());
    ax.text(4050, 13500,
            f("fixed groups of three machines: nothing for\nthousands of failures, then {:,.0f} blocks at once",
              blocks / groups),
            va("center"), fontsize(11), color(ORANGE), bold());
    ax.set_xlim(0, failures);
    ax.set_ylim(0, 80000);
    ax.xformat([](double v) { return f("{:,.0f}", v); });
    ax.yformat([](double v) { return f("{:,.0f}", v); });
    ax.set_xlabel("number of power failures that kill 10 of 1,000 machines");
    ax.set_ylabel("blocks lost so far");
    ax.set_title("The same average loss. Which line would you rather live with?", bold());
    save(fig, "same_average");
}

// ---------------------------------------------------------------- 3. break-even points

void fig_break_even() {
    Figure fig(12, 4.7);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.plot({0, 1}, {0, 10}, color(ORANGE), lw(1.3));
    a.plot({0, 1}, {6.2, 6.2}, color(GREY), lw(1.3));
    a.plot({0, 1}, {4, 4}, color(BLUE), lw(1.3));
    a.plot({0, 0.4}, {0, 4}, color(ORANGE), lw(4.5));
    a.plot({0.4, 1}, {4, 4}, color(BLUE), lw(4.5));
    a.plot({0.4, 0.62}, {4, 6.2}, "o", color("#222222"), ms(8), zorder(5));
    a.vline(0.4, 0, 4, color(GREY), ls("--"), lw(1.2));
    a.text(0.415, 0.35, "40% of the time", fontsize(10.5), bold());
    const double office = 50.0 / 168;
    a.plot({office}, {10 * office}, "s", color(ORANGE), ms(8), zorder(5));
    a.text(office - 0.03, 10 * office + 0.32, "office hours: 30%", ha("right"), va("center"), fontsize(10.5),
           color(ORANGE), bold());
    a.text(0.79, 8.6, "by the hour:\n10 cents", ha("right"), va("center"), fontsize(10.5), color(ORANGE), bold());
    a.text(0.99, 6.4, "one-year contract: 6.2", ha("right"), fontsize(10.5), color(GREY), bold());
    a.text(0.99, 3.25, "three-year contract: 4", ha("right"), fontsize(10.5), color(BLUE), bold());
    a.set_xlim(0, 1);
    a.set_ylim(0, 10.4);
    a.xformat(percent);
    a.set_xlabel("share of the time in which you use the server");
    a.set_ylabel("cents per hour of the contract");
    a.set_title("Rent or reserve? Follow the lowest line");

    Axes& b = *ax[1];
    const auto debt = [](double month, double run,
                         double vendor) {  // how much more building has cost so far, in 1,000 dollars
        return (month <= 12 ? 62.5 * month : 750 + run * (month - 12)) - vendor * month;
    };
    const Vec months = steps(0, 72, 288);
    const double pays = 12 + (750 - 12 * 45) / (45 - 39.25);
    b.axhline(0, color("#222222"), lw(1.4));
    b.plot(months, apply(months, [&](double m) { return debt(m, 49.667, 45); }), color(RED), lw(2.4));
    b.plot(months, apply(months, [&](double m) { return debt(m, 39.25, 45); }), color(BLUE), lw(2.8));
    b.plot(months, apply(months, [&](double m) { return debt(m, 39.25, 63); }), color(GREEN), lw(2.4));
    b.plot({pays}, {0}, "o", color("#222222"), ms(9), zorder(5));
    b.text(pays - 1.5, -38, f("paid back after {:.1f} months", pays), ha("right"), va("center"), fontsize(10.5),
           bold());
    b.text(47, 420, "2 people keep it running:\nit never pays off", ha("right"), va("center"), fontsize(10.5),
           color(RED), bold());
    b.text(27, 162, "1.5 people keep it running", va("center"), fontsize(10.5), color(BLUE), bold());
    b.text(33, -330, "1.5 people, and the vendor\ntakes 40% more: building\nis cheaper from the start", va("center"),
           fontsize(10.5), color(GREEN), bold());
    b.set_xlim(0, 72);
    b.set_ylim(-520, 520);
    b.set_xticks({0, 12, 24, 36, 48, 60, 72});
    b.set_xlabel("months");
    b.set_ylabel("building has cost more by (1,000 dollars)");
    b.set_title("Build or buy? The debt of building");
    save(fig, "break_even");
}

// ---------------------------------------------------------------- 4. the newsvendor

void fig_one_more() {
    const std::vector<int> need = {2, 3, 3, 4, 4, 5, 5, 6, 8, 10};
    const double few = 7, many = 1;
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.15, 1}});
    Axes& a = *ax[0];
    for (int k = 1; k <= 11; ++k) {
        const int days = decisions::days_needed(need, k);
        for (int d = 0; d < 10; ++d)
            a.rect(k - 0.42, d + 0.06, 0.84, 0.88, fc(d < days ? BLUE : PALE_ORANGE), ec("none"));
        const double gain = days * few - (10 - days) * many;
        a.text(k, 10.55, f("{}{:g}", gain < 0 ? "−" : "+", std::abs(gain)), ha("center"), va("center"), fontsize(11),
               color(gain > 0 ? GREEN : RED), bold());
    }
    const double line = 10 * decisions::threshold(many, few);
    a.hline(line, 0.4, 11.6, color(RED), ls("--"), lw(2));
    a.text(11.72, line, "12.5%\nof the days", va("center"), fontsize(10.5), color(RED), bold());
    a.text(11.72, 10.55, "gain (dollars)", va("center"), fontsize(10.5), color(GREY));
    a.text(2.5, 5, "needed: saves 7", ha("center"), va("center"), fontsize(11), color("white"), bold(),
           bbox(BLUE, "none", 0.35));
    a.text(8.5, 7, "idle: costs 1", ha("center"), va("center"), fontsize(11), color("#8a4a0a"), bold(),
           bbox(PALE_ORANGE, "none", 0.35));
    a.set_xlim(0.3, 13.9);
    a.set_ylim(0, 11.2);
    a.set_xticks({1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    a.set_yticks({0, 2, 4, 6, 8, 10});
    a.set_xlabel("machine number");
    a.set_ylabel("days (of 10)");
    a.set_title("Is one more machine worth it?");

    Axes& b = *ax[1];
    Vec q, idle, missing;
    for (int have = 2; have <= 11; ++have) {
        double i = 0, m = 0;
        for (const int n : need) {
            i += std::max(0, have - n) * many;
            m += std::max(0, n - have) * few;
        }
        q.push_back(have);
        idle.push_back(i);
        missing.push_back(m);
    }
    b.bar(q, idle, 0.7, color("#f2b277"), label("idle machines"));
    b.bar(q, missing, 0.7, base(idle), color(RED), label("missing machines"));
    for (std::size_t i = 0; i < q.size(); ++i)
        b.text(q[i], idle[i] + missing[i] + 4, f("{:g}", idle[i] + missing[i]), ha("center"), fontsize(10.5),
               color(q[i] == 8 ? GREEN : "#1a1a1a"), q[i] == 8 ? bold() : alpha(1));
    b.annotate("the best number", {8, 60}, {8, 118}, ha("center"), color(GREEN), fontsize(11), bold());
    b.annotate("the average day", {5, 86}, {5.4, 158}, ha("center"), color(GREY), fontsize(11), bold());
    b.set_ylim(0, 228);
    b.set_xticks(q);
    b.set_xlabel("machines that you start every morning");
    b.set_ylabel("cost of the ten days (dollars)");
    b.set_title("The total cost, for every number");
    b.legend(loc("upper right"));
    save(fig, "one_more");
}

// ---------------------------------------------------------------- 5. dominated options

void fig_engines() {
    struct Engine {
        std::string name;
        double writes, space, scan, dx, dy;
        std::string side;
    };
    const std::vector<Engine> engines = {{"A: log", 2.19, 2.54, 38.00, 0, -12, "center"},
                                         {"B: LSM tree, tiered", 6.69, 2.55, 13.96, 4, -12, "center"},
                                         {"C: LSM tree, leveled", 15.75, 1.41, 6.53, -10, 0, "right"},
                                         {"D: B+tree, in place", 34.68, 2.01, 1.49, 0, -12, "center"},
                                         {"E: B+tree, copy on write", 286.41, 2.01, 1.49, 0, -12, "center"}};
    Figure fig(10.5, 5);
    Axes& ax = fig.axes();
    ax.rect(2.19, 2.54, 1000, 1, fc("#e4e4e4"), ec("none"), zorder(0));
    ax.rect(15.75, 1.41, 1000, 2, fc("#e4e4e4"), ec("none"), zorder(0));
    ax.plot({2.19, 2.19}, {2.9, 2.54}, color(GREEN), lw(1.6), ls("--"));
    ax.plot({2.19, 15.75}, {2.54, 2.54}, color(GREEN), lw(1.6), ls("--"));
    ax.plot({15.75, 15.75}, {2.54, 1.41}, color(GREEN), lw(1.6), ls("--"));
    ax.plot({15.75, 700}, {1.41, 1.41}, color(GREEN), lw(1.6), ls("--"));
    std::vector<std::vector<double>> two;
    for (const Engine& e : engines) two.push_back({e.writes, e.space});
    const std::vector<std::size_t> front = decisions::pareto_front(two);
    for (std::size_t i = 0; i < engines.size(); ++i) {
        const Engine& e = engines[i];
        const bool best = std::find(front.begin(), front.end(), i) != front.end();
        ax.plot({e.writes}, {e.space}, "o", color(best ? GREEN : GREY), ms(12), zorder(4));
        ax.text(e.writes, e.space, f("{}\n{:.2g} reads per range", e.name, e.scan), offset(e.dx, e.dy), ha(e.side),
                va(e.side == "right" ? "center" : "top"), fontsize(10.5), color(best ? GREEN : "#333333"), bold());
    }
    ax.text(110, 1.6, "grey area: another engine writes less\nAND needs less space", ha("center"), va("center"),
            fontsize(10.5), color("#555555"));
    ax.set_xscale("log");
    ax.set_xlim(1.2, 700);
    ax.set_ylim(1.2, 2.8);
    ax.set_xticks({2, 5, 10, 20, 50, 100, 200, 500}, {"2", "5", "10", "20", "50", "100", "200", "500"});
    ax.set_xlabel("bytes written to disk per byte of data (log scale)");
    ax.set_ylabel("disk space per byte of data");
    ax.set_title("Two costs: only A and C are left. The third cost brings B and D back", bold());
    save(fig, "engines");
}

// ---------------------------------------------------------------- 6. the knee

/// One request: usually about 10 ms, but 2% of the time a pause of 100 to 500 ms. The model of the
/// reliability module of the system-design repo.
double one_request(Random& rng) {
    return rng.random() < 0.02 ? rng.uniform(100, 500) : rng.lognormvariate(std::log(10.0), 0.3);
}

struct Hedge {
    double extra = 0, p99 = 0;
};
Hedge hedged(std::optional<double> after) {
    Random rng(0);
    std::vector<double> ms;
    double extra = 0;
    const int n = 200000;
    for (int i = 0; i < n; ++i) {
        double t = one_request(rng);
        if (after && t > *after) {
            ++extra;
            t = std::min(t, *after + one_request(rng));
        }
        ms.push_back(t);
    }
    return {extra / n, percentile(ms, 99)};
}

void fig_knee() {
    Figure fig(12.5, 4.7);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec wait = {0, 0.5, 2, 8, 16},
              share = {95.79, 98.07, 98.47, 99.42, 100};  // measured: stream_processing, section 9
    a.plot(wait, share, "o-", color(BLUE), lw(2.4), ms(8));
    a.plot({0.5}, {98.07}, "o", color(ORANGE), ms(13), zorder(4));
    a.text(0.95, 97.72, "the knee: wait half a second", va("center"), fontsize(11), color(ORANGE), bold());
    a.text(0.55, 96.75, "+4.6 points\nper second", va("center"), fontsize(10.5));
    a.text(4.6, 98.62, "+0.16 points per second", fontsize(10.5));
    a.text(12.4, 99.45, "+0.07", fontsize(10.5));
    a.set_xticks({0, 2, 4, 6, 8, 10, 12, 14, 16});
    a.set_xlim(-0.4, 16.8);
    a.set_ylim(95.3, 100.4);
    a.yformat([](double v) { return f("{:.0f}%", v); });
    a.set_xlabel("how long the program waits for late events (seconds)");
    a.set_ylabel("events that are counted in time");
    a.set_title("Wait for late events");

    Axes& b = *ax[1];
    Vec extra, p99;
    const Vec delays = {400, 200, 150, 100, 70, 50, 35, 25, 17.5, 15, 12, 10.5, 9};
    const Hedge never = hedged({});
    extra.push_back(0);
    p99.push_back(never.p99);
    for (const double d : delays) {
        const Hedge h = hedged(d);
        extra.push_back(100 * h.extra);
        p99.push_back(h.p99);
        if (d == 100) b.text(100 * h.extra, h.p99, f("after {:g} ms", d), offset(9, 0), va("center"), fontsize(10.5));
        if (d == 17.5) b.text(100 * h.extra, h.p99, f("after {:g} ms", d), offset(0, -9), va("top"), fontsize(10.5));
        if (d == 12 || d == 9)
            b.text(100 * h.extra, h.p99, f("after {:g} ms", d), offset(0, 9), ha("center"), fontsize(10.5));
    }
    b.plot(extra, p99, color(BLUE), lw(2.4));
    b.plot(extra, p99, "o", color(BLUE), ms(6.5));
    const Hedge knee = hedged(25);
    b.plot({100 * knee.extra}, {knee.p99}, "o", color(ORANGE), ms(13), zorder(4));
    b.text(5, 62, "the knee: after 25 ms", va("center"), fontsize(11), color(ORANGE), bold());
    b.text(3, never.p99, "no second copy, or a very late one", va("center"), fontsize(10.5));
    b.set_xlim(-1.5, 70);
    b.set_ylim(0, 350);
    b.xformat([](double v) { return f("{:.0f}%", v); });
    b.set_xlabel("extra requests");
    b.set_ylabel("p99 of the response time (ms)");
    b.set_title("Send a second copy when the first is late");
    save(fig, "knee");
}

// ---------------------------------------------------------------- 7. how long to test

/// The chance that a test with n views each picks the worse of two options (a tie is decided by a coin).
double picks_worse(int n, double good, double bad) {
    const auto chance = [n](double p, int k) { return choose(n, k) * std::pow(p, k) * std::pow(1 - p, n - k); };
    double wrong = 0;
    for (int i = 0; i <= n; ++i)
        for (int j = i; j <= n; ++j) wrong += chance(good, i) * chance(bad, j) * (i == j ? 0.5 : 1);
    return wrong;
}

void fig_test_length() {
    Figure fig(9.5, 4.4);
    Axes& ax = fig.axes();
    const std::vector<int> sizes = {1, 5, 10, 20, 50, 100, 200, 500};
    Vec x, during, after;
    std::vector<std::string> names;
    for (std::size_t i = 0; i < sizes.size(); ++i) {
        const int n = sizes[i];
        x.push_back(static_cast<double>(i));
        names.push_back(f("{}", n));
        during.push_back(0.2 * n);
        after.push_back(picks_worse(n, 0.6, 0.4) * (1000 - 2 * n) * 0.2);
    }
    ax.bar(x, during, 0.7, color("#f2b277"), label("lost during the test"));
    ax.bar(x, after, 0.7, base(during), color(RED), label("lost afterwards, if the test picked the worse video"));
    for (std::size_t i = 0; i < x.size(); ++i)
        ax.text(x[i], during[i] + after[i] + 2, f("{:.0f}", during[i] + after[i]), ha("center"), fontsize(11),
                color(sizes[i] == 50 ? GREEN : "#1a1a1a"), sizes[i] == 50 ? bold() : alpha(1));
    ax.set_xticks(x, names);
    ax.set_ylim(0, 142);
    ax.set_xlabel("viewers per video in the test");
    ax.set_ylabel("finished views lost (of 1,000 viewers)");
    ax.set_title("A short test picks the wrong video, a long test wastes viewers", bold());
    ax.legend(loc("upper center"));
    save(fig, "test_length");
}

// ---------------------------------------------------------------- 8. what you believe about two videos

void fig_beliefs() {
    Figure fig(10.5, 4.6);
    Axes& ax = fig.axes();
    const auto density = [](double p, double good, double bad) {  // Beta(good + 1, bad + 1)
        return std::exp(std::lgamma(good + bad + 2) - std::lgamma(good + 1) - std::lgamma(bad + 1) +
                        good * std::log(p) + bad * std::log(1 - p));
    };
    const Vec x = steps(0.002, 0.998, 400);
    const Vec a = apply(x, [&](double p) { return density(p, 30, 10); }),
              b = apply(x, [&](double p) { return density(p, 3, 2); });
    ax.fill_between(x, a, 0.0, color(BLUE), alpha(0.25));
    ax.fill_between(x, b, 0.0, color(ORANGE), alpha(0.3));
    ax.plot(x, a, color(BLUE), lw(2.4));
    ax.plot(x, b, color(ORANGE), lw(2.4));
    ax.text(0.64, 5.2, "video A: 30 of 40 finished.\nProbably between 60% and 86%", ha("right"), va("center"),
            fontsize(11), color(BLUE), bold());
    ax.text(0.33, 2.15, "video B: 3 of 5 finished.\nAnything from 22% to 88%\nis believable", ha("right"), va("center"),
            fontsize(11), color(ORANGE), bold());
    ax.annotate("B could even be\nbetter than A", {0.885, 0.75}, {0.96, 2.9}, ha("center"), fontsize(11), color(ORANGE),
                bold());
    ax.set_xlim(0, 1.05);
    ax.set_ylim(0, 6.7);
    ax.set_xticks({0, 0.2, 0.4, 0.6, 0.8, 1});
    ax.set_yticks({});
    ax.xformat(percent);
    ax.set_xlabel("share of all viewers who would finish the video");
    ax.set_ylabel("how believable");
    ax.set_title("A looks better. About B you know very little", bold());
    save(fig, "beliefs");
}

// ---------------------------------------------------------------- 9. regret

void fig_regret() {
    Figure fig(10.5, 5);
    Axes& ax = fig.axes();
    std::vector<int> at;
    for (int t = 100; t <= 10000; t += 100) at.push_back(t);
    struct Line {
        Rule rule;
        std::string color, text;
        double x, y;
        std::string side;
    };
    const std::vector<Line> lines = {
        {Rule::Halves, GREY, "half and half\n(1,000 at the end)", 1650, 232, "right"},
        {Rule::Greedy, RED, "always the best so far\n(about 570 at the end)", 4350, 206, "left"},
        {Rule::Epsilon, PURPLE, "10% at random", 9900, 119, "right"},
        {Rule::Ucb, BLUE, "highest upper end (UCB)", 9900, 70, "right"},
        {Rule::Thompson, GREEN, "Thompson sampling", 9900, 21, "right"}};
    const int runs = 1000;
    for (const Line& l : lines) {
        Random rng(4);
        Vec mean(at.size() + 1, 0.0), x = {0};
        for (const int t : at) x.push_back(t);
        for (int r = 0; r < (l.rule == Rule::Halves ? 1 : runs); ++r) {
            const decisions::Run run = decisions::show_and_learn(l.rule, {0.6, 0.4}, at, 0.1, rng);
            for (std::size_t i = 0; i < at.size(); ++i)
                mean[i + 1] += run.lost[i] / (l.rule == Rule::Halves ? 1 : runs);
        }
        ax.plot(x, mean, color(l.color), lw(2.6));
        ax.text(l.x, l.y, l.text, ha(l.side), va("center"), fontsize(11), color(l.color), bold());
    }
    ax.set_xlim(0, 10000);
    ax.set_ylim(0, 260);
    ax.xformat([](double v) { return f("{:,.0f}", v); });
    ax.set_xlabel("views so far (video A: 60% finish it, video B: 40%)");
    ax.set_ylabel("finished views lost so far");
    ax.set_title("Three rules lose for ever. Two rules learn", bold());
    save(fig, "regret");
}

// ---------------------------------------------------------------- 10. second price

void fig_second_price() {
    Figure fig(12.5, 4.7);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.axhline(0, color("#222222"), lw(1.2));
    a.polygon({{1, 0}, {1, 1}, {2, 0}}, fc(PALE_ORANGE), ec(ORANGE), lw(1.2), zorder(1));
    a.polygon({{2, 0}, {3, 0}, {3, -1}}, fc(PALE_RED), ec(RED), lw(1.2), zorder(1));
    a.plot({0, 2, 4}, {2, 0, 0}, color(GREEN), lw(3.4), zorder(3));
    a.text(0.62, 1.62, "you bid 2, your true value", fontsize(11), color(GREEN), bold());
    a.annotate("you bid only 1:\nthese gains are missed", {1.36, 0.36}, {2.75, 0.92}, ha("center"), fontsize(10.5),
               color(ORANGE), bold());
    a.annotate("you bid 3: you win things\nthat cost more than 2", {2.6, -0.4}, {1.05, -0.72}, ha("center"),
               fontsize(10.5), color(RED), bold());
    a.set_xlim(0, 4);
    a.set_ylim(-1.2, 2.1);
    a.set_xlabel("highest bid of the others (dollars)");
    a.set_ylabel("your gain (dollars)");
    a.set_title("Second price: no other bid is ever better");

    Axes& b = *ax[1];
    // One rival with a value between 0 and 4. Second price: he bids his value. First price: half of it.
    const Vec bid = steps(0, 3, 300);
    const Vec second = apply(bid, [](double x) { return (2 * x - x * x / 2) / 4; }),
              first = apply(bid, [](double x) { return std::min(1.0, x / 2) * (2 - x); });
    b.axhline(0, color("#222222"), lw(1.2));
    b.plot(bid, second, color(GREEN), lw(3));
    b.plot(bid, first, color(BLUE), lw(3));
    b.plot({2}, {0.5}, "o", color(GREEN), ms(10), zorder(4));
    b.plot({1}, {0.5}, "o", color(BLUE), ms(10), zorder(4));
    b.vline(2, -0.25, 0.5, color(GREEN), ls("--"), lw(1.2));
    b.vline(1, -0.25, 0.5, color(BLUE), ls("--"), lw(1.2));
    b.text(2.05, 0.545, "second price:\nbest at your value", va("bottom"), fontsize(11), color(GREEN), bold());
    b.text(0.95, 0.545, "first price:\nbest at half of it", ha("right"), va("bottom"), fontsize(11), color(BLUE),
           bold());
    b.set_xlim(0, 3);
    b.set_ylim(-0.25, 0.75);
    b.set_xlabel("your bid (dollars). Your value is 2");
    b.set_ylabel("your average gain (dollars)");
    b.set_title("One rival, whose value is between 0 and 4");
    save(fig, "second_price");
}

}  // namespace

int main() {
    fig_threshold();
    fig_same_average();
    fig_break_even();
    fig_one_more();
    fig_engines();
    fig_knee();
    fig_test_length();
    fig_beliefs();
    fig_regret();
    fig_second_price();
    print("10 figures saved to decisions/images/");
}
