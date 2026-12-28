/// Draw the pictures used in averages_tails/README.md (saved to averages_tails/images/). Every number in
/// them is computed here.
///
///     ./run averages_tails/make_figures
#include <cmath>

#include "averages_tails/tails.hpp"
#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"

using namespace averages_tails;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc";

void save(Figure& fig, const std::string& name) { fig.save("averages_tails/images/" + name + ".svg"); }

std::string percent(double share) { return f("{:g}%", round_to(100 * share, 4) + 0.0); }
double bell(double z) { return std::exp(-z * z / 2) / std::sqrt(2 * 3.14159265358979323846); }

// ---------------------------------------------------------------- 1. the score settles, the count does not

void fig_settle() {
    const int runs = 6, questions = 10000;
    const std::vector<std::string> tone = {BLUE, ORANGE, GREEN, "#7b4fb3", "#00838f", "#a1467e"};
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    std::vector<double> n, low, high, down, up;
    for (double x = 10; x < questions * 1.01; x *= 1.05) {
        n.push_back(std::min<double>(x, questions));
        const double se = 0.5 / std::sqrt(n.back());
        low.push_back(0.5 - 2 * se);
        high.push_back(0.5 + 2 * se);
    }
    ax[0]->fill_between(n, low, high, fc("#eeeeee"), ec("none"), zorder(0.5));
    std::vector<double> even;
    for (double x = 0; x <= questions; x += 50) {
        even.push_back(x);
        up.push_back(std::sqrt(x));
        down.push_back(-std::sqrt(x));
    }  // two times 0.5 √n
    ax[1]->fill_between(even, down, up, fc("#eeeeee"), ec("none"), zorder(0.5));
    Generator rng(29);
    for (int r = 0; r < runs; ++r) {
        std::vector<double> at, score, extra_at, extra;
        i64 right = 0;
        for (int q = 1; q <= questions; ++q) {
            right += rng.random() < 0.5;
            if (q >= 10 && (q < 300 || q % 20 == 0)) {
                at.push_back(q);
                score.push_back(real(right) / q);
            }
            if (q % 20 == 0) {
                extra_at.push_back(q);
                extra.push_back(real(right) - q / 2.0);
            }
        }
        ax[0]->plot(at, score, color(tone[static_cast<std::size_t>(r)]), lw(1.4));
        ax[1]->plot(extra_at, extra, color(tone[static_cast<std::size_t>(r)]), lw(1.4));
    }
    ax[0]->axhline(0.5, color("black"), ls("--"), lw(1.2));
    ax[1]->axhline(0, color("black"), ls("--"), lw(1.2));
    ax[0]->set_xscale("log");
    ax[0]->set_xlim(10, questions);
    ax[0]->set_ylim(0.1, 0.9);
    ax[0]->set_xticks({10, 100, 1000, 10000}, {"10", "100", "1,000", "10,000"});
    ax[0]->yformat(percent);
    ax[0]->set_xlabel("questions asked (each step is 10 times more)");
    ax[0]->set_ylabel("score so far");
    ax[0]->set_title("The score settles at 50%", bold());
    ax[1]->set_xlim(0, questions);
    ax[1]->set_ylim(-125, 125);
    ax[1]->set_xlabel("questions asked");
    ax[1]->set_ylabel("right answers minus half of the questions");
    ax[1]->set_title("The number of extra right answers does not", bold());
    ax[1]->text(300, 108, "the same six runs", fontsize(10.5), color(GREY));
    save(fig, "settle");
}

// ---------------------------------------------------------------- 2. four times the data, half the error

void fig_four_times() {
    const double p = 0.3;
    Figure fig(9.4, 6.6);
    auto ax = fig.subplots(3, 1);
    int row = 0;
    for (const i64 n : {54, 216, 864}) {
        Axes& a = *ax[static_cast<std::size_t>(row++)];
        const double se = standard_error(p, n), step = 1 / real(n),
                     top = 1.12 * exactly(n, p, std::llround(p * real(n))) * real(n);
        std::vector<double> x, height;
        for (i64 k = 0; k <= n; ++k)
            if (std::abs(real(k) * step - p) < 0.2) {
                x.push_back(real(k) * step);
                height.push_back(exactly(n, p, k) * real(n));
            }
        a.rect(p - se, 0, 2 * se, top * 1.25, fc(PALE_ORANGE), ec("none"), zorder(0.5));
        a.bar(x, height, step * (n > 500 ? 1.0 : 0.85), color(BLUE));
        a.arrow({p, top * 1.1}, {p + se, top * 1.1}, color(ORANGE), arrowstyle("<->"), lw(1.8), shrink(0));
        a.text(p + se + 0.006, top * 1.1, f("one standard error: {:.1f} points", 100 * se), va("center"), fontsize(11),
               color(ORANGE), bold());
        a.text(0.105, top * 0.72, f("{} questions", n), fontsize(13), bold());
        a.set_xlim(0.1, 0.5);
        a.set_ylim(0, top * 1.25);
        a.set_yticks({});
        a.xformat(percent);
    }
    ax[0]->set_title("All possible scores of a model that knows 30% of the answers", bold());
    ax[2]->set_xlabel("score in one exam (a taller bar means: happens more often)");
    save(fig, "four_times");
}

// ---------------------------------------------------------------- 3. how many samples?

void fig_how_many() {
    Figure fig(9.6, 5.4);
    Axes& a = fig.axes();
    Generator rng(0);
    struct Line {
        double p;
        std::string tone, text;
    };
    const std::vector<Line> lines = {{0.5, BLUE, "true share 50% (the hardest case)"},
                                     {0.1, GREEN, "true share 10%"},
                                     {0.01, ORANGE, "true share 1%"}};
    for (const auto& [p, tone, text] : lines) {
        std::vector<double> n, margin, at, seen;
        for (double x = 25; x <= 1.01e6; x *= 1.2) {
            n.push_back(x);
            margin.push_back(200 * std::sqrt(p * (1 - p) / x));
        }
        for (const i64 size : {50, 200, 1000, 5000, 20000, 100000}) {
            std::vector<double> shares;
            for (int s = 0; s < 3000; ++s) shares.push_back(real(rng.binomial(size, p)) / real(size));
            at.push_back(real(size));
            seen.push_back(200 * std_dev(shares));
        }
        a.plot(n, margin, color(tone), lw(2), label(text));
        a.plot(at, seen, "o", color(tone), ms(5.5));
    }
    struct Mark {
        double n, margin;
        std::string text;
    };
    for (const auto& [n, margin, text] : std::vector<Mark>{{100, 10, "100 samples: ± 10 points"},
                                                           {1112, 3, "1,112: ± 3"},
                                                           {10000, 1, "10,000: ± 1"},
                                                           {1000000, 0.1, "1 million: ± 0.1"}}) {
        a.plot({n}, {margin}, "s", color("black"), ms(8), zorder(4));
        const bool last = n > 5e5;  // no room to the right of the last one
        a.text(last ? n * 1.5 : n * 1.2, margin * (last ? 1.75 : 1.18), text, ha(last ? "right" : "left"), va("bottom"),
               fontsize(10.5), bold());
    }
    a.set_xscale("log");
    a.set_yscale("log");
    a.set_xlim(20, 1.6e6);
    a.set_ylim(0.015, 30);
    a.set_xticks({100, 1000, 10000, 100000, 1000000}, {"100", "1,000", "10,000", "100,000", "1,000,000"});
    a.set_yticks({0.03, 0.1, 0.3, 1, 3, 10, 30}, {"0.03", "0.1", "0.3", "1", "3", "10", "30"});
    a.grid();
    a.set_xlabel("number of samples n (log scale)");
    a.set_ylabel("two standard errors, in points (log scale)");
    a.set_title("One more digit costs 100 times the samples", bold());
    a.legend(loc("lower left"));
    save(fig, "how_many");
}

// ---------------------------------------------------------------- 4. totals become bells

void fig_bell() {
    Figure fig(13, 5.6);
    auto ax = fig.subplots(2, 4);
    std::vector<double> z, curve;
    for (double x = -4; x <= 4.001; x += 0.05) {
        z.push_back(x);
        curve.push_back(bell(x));
    }
    const std::vector<std::vector<i64>> sizes = {{1, 2, 3, 10}, {1, 10, 100, 1000}};
    for (std::size_t kind = 0; kind < 2; ++kind)
        for (std::size_t c = 0; c < 4; ++c) {
            Axes& a = *ax[kind * 4 + c];
            const i64 n = sizes[kind][c];
            const std::vector<double> total = total_of(kind == 0 ? die() : purchases(), n);
            const Moments s = moments_of(total);
            std::vector<double> at, height;
            for (std::size_t x = 0; x < total.size(); ++x) {
                const double where = (static_cast<double>(x) - s.mean) / s.sd;
                if (std::abs(where) < 4 && total[x] > 0) {
                    at.push_back(where);
                    height.push_back(total[x] * s.sd);
                }
            }
            const double top = std::max(0.5, 1.12 * *std::max_element(height.begin(), height.end()));
            a.bar(at, height, 1 / s.sd * (s.sd > 12 ? 1.0 : 0.85), color(kind == 0 ? BLUE : GREEN));
            a.plot(z, curve, color(ORANGE), lw(2.2), zorder(4));
            a.set_xlim(-4, 4);
            a.set_ylim(0, top);
            a.set_yticks({});
            a.set_xticks({-3, -2, -1, 0, 1, 2, 3}, {"−3", "−2", "−1", "0", "1", "2", "3"});
            const std::string what = kind == 0 ? (n == 1 ? "die" : "dice") : (n == 1 ? "visitor" : "visitors");
            a.set_title(f("{:,} {}", n, what), bold());
            if (kind == 1) a.set_xlabel("standard deviations from the mean");
        }
    ax[4]->text(0.35, 1.25, "80% buy nothing,\n1% buy 20 things\n(far to the right)", fontsize(10), va("center"));
    ax[3]->text(1.15, 0.41, "the bell curve", fontsize(10.5), color(ORANGE), bold());
    save(fig, "bell");
}

// ---------------------------------------------------------------- 5. a budget, and asking several times

void fig_budget() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> errors = {0, 0, 10, 20, 40, 50, 80, 120, 300, 380};
    double x = 0;
    for (const double e : errors) {  // the ten errors, laid end to end
        if (e > 0) a.rect(x, 2.0, e, 0.62, fc(e >= 300 ? "#f7c1c1" : PALE), ec(e >= 300 ? RED : BLUE), lw(1.2));
        if (e >= 50) a.text(x + e / 2, 2.31, f("{:g}", e), ha("center"), va("center"), fontsize(10));
        x += e;
    }
    a.text(500, 2.95, "ten errors, laid end to end: 1,000 together, 100 on average", ha("center"), va("center"),
           fontsize(10.5));
    for (int i = 0; i < 4; ++i) {
        a.rect(i * 300, 0.75, 300, 0.62, fc(i < 3 ? "#f7c1c1" : "white"), ec(RED), lw(1.4), ls(i < 3 ? "-" : "--"));
        a.text(i < 3 ? i * 300 + 150 : 1100, 1.06, i < 3 ? "300" : "no room", ha("center"), va("center"),
               fontsize(10.5), color(i < 3 ? "black" : RED));
    }
    a.plot({1000, 1000}, {0.55, 2.75}, color("black"), ls("--"), lw(1.4));
    a.text(500, 0.3, "at most three of the ten can be 300 or more", ha("center"), va("center"), fontsize(11),
           color(RED), bold());
    a.set_xlim(-20, 1240);
    a.set_ylim(0, 3.3);
    a.set_yticks({});
    a.set_xticks({0, 200, 400, 600, 800, 1000});
    a.xformat([](double v) { return f("{:,.0f}", v); });
    a.set_xlabel("sum of the errors (clicks of other ads)");
    a.set_title("Markov: an average is a fixed budget", bold());

    Axes& b = *ax[1];
    Generator rng(0);
    const int rows = 5, sketches = 300;
    const std::vector<double> bad = count_min_failures(20000, 272, 0.01, rows, sketches, rng);
    std::vector<double> d, limit;
    for (int r = 1; r <= rows; ++r) {
        d.push_back(r);
        limit.push_back(std::exp(-r));
    }
    b.plot(d, limit, "o-", color(RED), lw(2.4), ms(7), label("the guarantee: (1/e) to the power of d"));
    std::vector<double> seen_at, seen;
    for (int r = 1; r <= rows; ++r)
        if (bad[static_cast<std::size_t>(r - 1)] * 20000 * sketches >= 10) {
            seen_at.push_back(r);
            seen.push_back(bad[static_cast<std::size_t>(r - 1)]);
        }
    b.plot(seen_at, seen, "o-", color(BLUE), lw(2), ms(7), label(f("measured in {} sketches", sketches)));
    b.set_yscale("log");
    b.set_ylim(1e-6, 1);
    b.set_yticks({1, 1e-1, 1e-2, 1e-3, 1e-4, 1e-5, 1e-6}, {"100%", "10%", "1%", "0.1%", "0.01%", "0.001%", "0.0001%"});
    b.set_xticks({1, 2, 3, 4, 5});
    b.set_xlim(0.7, 5.3);
    b.set_xlabel("d: number of independent rows, the smallest count wins");
    b.set_ylabel("answers that are too high by 1% of all events");
    b.set_title("Each extra row makes a bad answer much rarer", bold());
    b.legend(loc("upper right"));
    save(fig, "budget");
}

// ---------------------------------------------------------------- 6. exponentially small tails

void fig_tails() {
    Figure fig(12.4, 4.8);
    auto ax = fig.subplots(1, 2);
    const double margin = 0.1;
    std::vector<double> n, cheb, hoef, truth;
    for (i64 size = 20; size <= 1000; size += 20) {
        n.push_back(real(size));
        cheb.push_back(chebyshev(0.5, size, margin));
        hoef.push_back(hoeffding(size, margin));
        truth.push_back(miss(size, 0.5, margin));
    }
    Axes& a = *ax[0];
    a.plot(n, cheb, color(RED), lw(2.4), label("Chebyshev guarantees"));
    a.plot(n, hoef, color(ORANGE), lw(2.4), label("Hoeffding guarantees"));
    a.plot(n, truth, color(BLUE), lw(2.4), label("the exact chance"));
    a.set_yscale("log");
    a.set_ylim(1e-11, 3);
    a.set_yticks({1, 1e-2, 1e-4, 1e-6, 1e-8, 1e-10},
                 {"certain", "1 in 100", "1 in 10,000", "1 in 1 million", "1 in 100 million", "1 in 10 billion"});
    a.set_xlim(0, 1000);
    a.set_xlabel("number of questions n");
    a.set_ylabel("chance that the score is off by 10 points or more");
    a.set_title("More questions: Chebyshev gets better slowly", bold());
    a.legend(loc("lower left"));
    Axes& b = *ax[1];
    std::vector<double> points, cheb2, hoef2, truth2;
    for (int k = 1; k <= 40; ++k) {
        const double m = k / 100.0;
        points.push_back(k);
        cheb2.push_back(chebyshev(0.5, 100, m));
        hoef2.push_back(hoeffding(100, m));
        truth2.push_back(miss(100, 0.5, m));
    }
    b.plot(points, cheb2, color(RED), lw(2.4));
    b.plot(points, hoef2, color(ORANGE), lw(2.4));
    b.plot(points, truth2, color(BLUE), lw(2.4));
    b.text(31, 6e-2, "Chebyshev", fontsize(10.5), color(RED), bold());
    b.text(28.6, 6e-7, "Hoeffding", fontsize(10.5), color(ORANGE), bold());
    b.text(28.2, 1e-9, "exact", ha("right"), fontsize(10.5), color(BLUE), bold());
    b.set_yscale("log");
    b.set_ylim(1e-16, 3);
    b.set_yticks({1, 1e-3, 1e-6, 1e-9, 1e-12, 1e-15},
                 {"certain", "1 in 1,000", "1 in 1 million", "1 in 1 billion", "1 in 10¹²", "1 in 10¹⁵"});
    b.set_xlim(0, 40);
    b.set_xlabel("how far off the score is, in points (100 questions)");
    b.set_ylabel("chance of being that far off");
    b.set_title("Larger errors: exponentially rare", bold());
    save(fig, "tails");
}

// ---------------------------------------------------------------- 7. percentiles: read the curves the right way

struct Service {
    double share, median;
};
const double SPREAD = 0.6;  // of the logarithm of a response time
double below(const Service& s, double ms) { return normal_cdf(std::log(ms / s.median) / SPREAD); }
/// The response time that a share q of all requests of these services stays below, by halving an interval.
double quantile(const std::vector<Service>& parts, double q) {
    double lo = 0.01, hi = 1e6;
    for (int i = 0; i < 200; ++i) {
        const double mid = std::sqrt(lo * hi);
        double share = 0;
        for (const Service& s : parts) share += s.share * below(s, mid);
        (share < q ? lo : hi) = mid;
    }
    return hi;
}

void fig_wrong_way() {
    Figure fig(12.6, 5);
    auto ax = fig.subplots(1, 2);
    const Service fast{0.9, 40}, slow{0.1, 300};
    std::vector<double> time, f_fast, f_slow, f_all;
    for (double x = 8; x <= 2500; x *= 1.02) {
        time.push_back(x);
        f_fast.push_back(below(fast, x));
        f_slow.push_back(below(slow, x));
        f_all.push_back(fast.share * f_fast.back() + slow.share * f_slow.back());
    }
    const double q = 0.9, a = quantile({{1, 40}}, q), b = quantile({{1, 300}}, q), all = quantile({fast, slow}, q);
    Axes& l = *ax[0];
    l.plot(time, f_fast, color(BLUE), lw(2.2));
    l.plot(time, f_slow, color(ORANGE), lw(2.2));
    l.plot(time, f_all, color("black"), lw(2.6));
    l.plot({8, 2500}, {q, q}, color(GREY), ls(":"), lw(1.4));
    l.plot({a, b}, {q, q}, "o", color(GREY), ms(8), zorder(4));
    l.plot({(a + b) / 2}, {q}, "X", color(RED), ms(11), zorder(5));
    l.plot({all}, {q}, "o", color("black"), ms(9), zorder(5));
    l.annotate(f("average of the two p90s:\n{:.0f} ms, wrong", (a + b) / 2), {(a + b) / 2, q}, {(a + b) / 2, 1.1},
               fontsize(10.5), color(RED), arrowstyle("->"), ha("center"), va("center"));
    l.annotate(f("true p90: {:.0f} ms", all), {all, q}, {185, 0.66}, fontsize(10.5), arrowstyle("->"), ha("center"),
               va("center"), bold());
    l.text(23, 0.42, "90% of the\ntraffic", fontsize(10.5), color(BLUE), ha("right"), va("center"));
    l.text(520, 0.36, "10% of the\ntraffic", fontsize(10.5), color(ORANGE), ha("left"), va("center"));
    l.text(66, 0.42, "all\nrequests", fontsize(10.5), bold(), ha("left"), va("center"));
    l.set_xscale("log");
    l.set_xlim(8, 2500);
    l.set_ylim(0, 1.17);
    l.set_xticks({10, 30, 100, 300, 1000}, {"10", "30", "100", "300", "1,000"});
    l.set_yticks({0, 0.25, 0.5, 0.75, 0.9}, {"0%", "25%", "50%", "75%", "90%"});
    l.set_xlabel("response time (ms, log scale)");
    l.set_ylabel("share of the requests that are this fast");
    l.set_title("Average the shares (up and down), not the times", bold());

    Axes& r = *ax[1];
    std::vector<double> share, truth, mean;
    const double p_fast = quantile({{1, 40}}, 0.99), p_slow = quantile({{1, 300}}, 0.99);
    for (double s = 0.1; s <= 50; s *= 1.15) {
        share.push_back(s);
        truth.push_back(quantile({{1 - s / 100, 40}, {s / 100, 300}}, 0.99));
        mean.push_back((9 * p_fast + p_slow) / 10);
    }
    r.plot(share, truth, color("black"), lw(2.6));
    r.plot(share, mean, color(RED), lw(2.4), ls("--"));
    r.plot({10}, {quantile({{0.9, 40}, {0.1, 300}}, 0.99)}, "o", color("black"), ms(8), zorder(4));
    r.annotate("all ten servers get\nthe same traffic", {10, quantile({{0.9, 40}, {0.1, 300}}, 0.99)}, {2.0, 800},
               fontsize(10.5), arrowstyle("->"), ha("center"), va("center"));
    r.text(0.115, mean[0] + 32, f("average of the ten\np99s: always {:.0f} ms", mean[0]), fontsize(10.5), color(RED),
           bold());
    r.text(21, 640, "the true p99\nof all requests", fontsize(10.5), bold(), ha("left"), va("center"));
    r.set_xscale("log");
    r.set_xlim(0.1, 50);
    r.set_ylim(0, 1150);
    r.set_xticks({0.1, 0.3, 1, 3, 10, 30}, {"0.1%", "0.3%", "1%", "3%", "10%", "30%"});
    r.set_xlabel("share of the traffic that the slow server gets (log scale)");
    r.set_ylabel("p99 (ms)");
    r.set_title("Nine fast servers and a slow one: too high, then too low", bold());
    save(fig, "wrong_way");
}

// ---------------------------------------------------------------- 8. what works: add the counts

void fig_merge() {
    const std::vector<std::string> names = {"10", "20", "50", "100", "200", "500"};
    const std::vector<double> a = {520, 380, 80, 14, 6, 0}, b = {10, 60, 150, 170, 102, 8};
    std::vector<double> all;
    for (std::size_t i = 0; i < a.size(); ++i) all.push_back(a[i] + b[i]);
    Figure fig(13, 4.2);
    auto ax = fig.subplots(1, 3, {.wspace = 0.28});
    const std::vector<std::pair<std::string, const std::vector<double>*>> panels = {
        {"Server A", &a}, {"Server B", &b}, {"Both: add bucket by bucket", &all}};
    const std::vector<double> at = {0, 1, 2, 3, 4, 5};
    for (std::size_t k = 0; k < 3; ++k) {
        Axes& p = *ax[k];
        const std::vector<double>& counts = *panels[k].second;
        double sum = 0, seen = 0;
        for (const double c : counts) sum += c;
        std::size_t hit = 0;
        while ((seen += counts[hit]) < 0.99 * sum) ++hit;  // the bucket that holds the request at 99%
        std::vector<std::string> fill(counts.size(), k == 0 ? BLUE : k == 1 ? ORANGE : GREY);
        fill[hit] = RED;
        p.bar(at, counts, 0.8, colors(fill));
        for (std::size_t i = 0; i < counts.size(); ++i)
            p.text(at[i], counts[i] + 9, f("{:g}", counts[i]), ha("center"), fontsize(10));
        p.annotate(f("p99 is here:\nat most {} ms", names[hit]), {at[hit], counts[hit] + 48},
                   {std::min(at[hit], 4.3), 330}, ha("center"), va("center"), fontsize(10.5), color(RED),
                   arrowstyle("->"));
        p.set_ylim(0, 620);
        p.set_yticks({});
        p.set_xticks(at, names);
        p.set_xlabel("response time up to … ms");
        p.set_title(f("{} ({:,.0f} requests)", panels[k].first, sum), bold(), fontsize(12));
    }
    ax[0]->text(1.11, 0.5, "+", axes_coords(), ha("center"), va("center"), fontsize(26), no_clip());
    ax[1]->text(1.11, 0.5, "=", axes_coords(), ha("center"), va("center"), fontsize(26), no_clip());
    save(fig, "merge");
}

}  // namespace

int main() {
    fig_settle();
    fig_four_times();
    fig_how_many();
    fig_bell();
    fig_budget();
    fig_tails();
    fig_wrong_way();
    fig_merge();
    print("8 figures saved to averages_tails/images/");
}
