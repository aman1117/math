/// Draw the pictures used in statistics/README.md (saved to statistics/images/). Every number in
/// them is computed here, with the functions of recipes.hpp.
///
///     ./run statistics/make_figures
#include "common/plot.hpp"
#include "statistics/recipes.hpp"

using namespace lab;
using namespace lab::plot;
using namespace statistics;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", LIGHT = "#b9c9e4";

void save(Figure& fig, const std::string& name) { fig.save("statistics/images/" + name + ".svg"); }

/// The ten requests of the README (milliseconds), sorted.
const Values TEN = {12, 14, 15, 15, 17, 18, 20, 25, 90, 300};

Values grid(double lo, double hi, int n) { return linspace(lo, hi, n).vec(); }
template <class F>
Values map(const Values& x, F fn) {
    Values y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}

// ---------------------------------------------------------------- 1. mean and median

void fig_mean_median() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const auto five = [](double x) { return Values{8, 9, 10, 12, x}; };
    const Values x = grid(0, 1000, 201);
    a.plot(x, map(x, [&](double v) { return average(five(v)); }), color(RED), lw(2.4));
    a.plot(x, map(x, [&](double v) { return median(five(v)); }), color(GREEN), lw(2.4));
    for (const double v : {11.0, 961.0}) {
        a.plot({v}, {average(five(v))}, "o", color(RED), ms(8), zorder(3));
        a.plot({v}, {median(five(v))}, "o", color(GREEN), ms(8), zorder(3));
    }
    a.text(560, 150, "mean", color(RED), bold(), fontsize(12), ha("right"));
    a.text(560, 20, "median", color(GREEN), bold(), fontsize(12), ha("center"));
    a.text(945, 205, "961 ms: mean 200 ms", color(RED), ha("right"), fontsize(10.5));
    a.text(30, 44, "11 ms: both\nare 10 ms", fontsize(10.5), va("bottom"));
    a.set_xlim(0, 1020);
    a.set_ylim(0, 225);
    a.set_xlabel("time of the third request (ms); the others: 8, 9, 10, 12");
    a.set_ylabel("ms");
    a.set_title("One value drags the mean, not the median");

    Axes& b = *ax[1];
    const Values data = {8, 9, 10, 12, 16};
    const auto distance = [&](double c) {
        double s = 0;
        for (const double v : data) s += std::abs(v - c);
        return s;
    };
    const Values c = grid(5.5, 18, 251);
    b.plot(c, map(c, distance), color(BLUE), lw(2.4));
    b.text(7.3, 21.5, "0 left, 5 right:\nslope −5", fontsize(10), va("center"));
    b.text(8.75, 14.7, "1 left, 4 right: −3", fontsize(10), va("center"));
    b.text(14.3, 17.4, "4 left, 1 right:\nslope +3", fontsize(10), va("center"));
    b.text(16.7, 25.6, "5 left: +5", fontsize(10), va("center"));
    b.plot(data, Values(5, 3.2), "o", color("black"), ms(8), no_clip());
    b.text(12.6, 3.2, "the five values", fontsize(10), va("center"));
    b.plot({10}, {distance(10)}, "o", color(GREEN), ms(10), zorder(3));
    b.text(10, 9.1, "median 10: 2 left, 2 right", color(GREEN), bold(), ha("center"), va("top"), fontsize(11));
    b.set_xlim(5.5, 18.6);
    b.set_ylim(1.5, 31);
    b.set_xlabel("centre c (ms)");
    b.set_ylabel("sum of the distances to c (ms)");
    b.set_title("The total distance is smallest at the median");
    save(fig, "mean_median");
}

// ---------------------------------------------------------------- 2. percentiles

void fig_percentiles() {
    Figure fig(12.4, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Values place;
    std::vector<std::string> cs;
    for (int i = 1; i <= 10; ++i) {
        place.push_back(i);
        cs.push_back(i <= 5 ? BLUE : i <= 9 ? LIGHT : ORANGE);
    }
    a.bar(place, TEN, 0.78, colors(cs));
    for (std::size_t i = 0; i < TEN.size(); ++i)
        a.text(place[i], TEN[i] + 5, f("{:g}", TEN[i]), ha("center"), fontsize(10.5));
    a.plot({5.5, 5.5}, {0, 150}, color(GREEN), ls("--"), lw(1.6));
    a.plot({9.5, 9.5}, {0, 235}, color(RED), ls("--"), lw(1.6));
    a.text(5.4, 153, "p50 = 17 ms:\n5 of 10 are done", color(GREEN), ha("right"), va("top"), fontsize(11), bold());
    a.text(9.4, 238, "p90 = 90 ms:\n9 of 10 are done", color(RED), ha("right"), va("top"), fontsize(11), bold());
    a.set_xticks(place);
    a.set_ylim(0, 325);
    a.set_xlabel("place after sorting");
    a.set_ylabel("response time (ms)");
    a.set_title("Sort, then count from the fast end");

    Axes& b = *ax[1];
    Values x = {8}, y = {0};
    for (std::size_t i = 0; i < TEN.size(); ++i) {
        x.push_back(TEN[i]);
        y.push_back(static_cast<double>(i + 1) / 10);
    }
    x.push_back(500);
    y.push_back(1);
    b.step(x, y, where("post"), color(BLUE), lw(2.4));
    b.plot({8, 17}, {0.5, 0.5}, color(GREEN), ls("--"), lw(1.5));
    b.plot({17, 17}, {0, 0.5}, color(GREEN), ls("--"), lw(1.5));
    b.text(18.3, 0.06, "p50: from 0.5 across to\nthe curve, then down", color(GREEN), fontsize(10.5));
    for (const double v : {nearest_rank(TEN, 0.9), linear_inclusive(TEN, 0.9), linear_exclusive(TEN, 0.9)})
        b.plot({v}, {0.9}, "o", color(RED), ms(8), zorder(3));
    b.text(94, 0.935, "90", color(RED), ha("right"), fontsize(10.5), bold());
    b.text(106, 0.935, "111", color(RED), fontsize(10.5), bold());
    b.text(284, 0.935, "279", color(RED), ha("right"), fontsize(10.5), bold());
    b.text(97, 0.80, "three tools, three p90s:\nthe curve is flat between\n90 and 300 ms", color(RED), va("top"),
           fontsize(10.5));
    b.set_xscale("log");
    b.set_xlim(8, 500);
    b.set_ylim(0, 1.06);
    b.set_xticks({10, 20, 50, 100, 200, 500}, {"10", "20", "50", "100", "200", "500"});
    b.set_yticks({0, 0.5, 0.9, 1}, {"0", "0.5", "0.9", "1"});
    b.set_xlabel("response time x (ms, log scale)");
    b.set_ylabel("share of requests that took x or less");
    b.set_title("The same ten requests as a staircase");
    save(fig, "percentiles");
}

// ---------------------------------------------------------------- 3. how many samples

void fig_tail_samples() {
    const auto latency = [](double share) { return 50 * std::exp(0.8 * normal_quantile(share)); };
    const double q = 0.999, truth = latency(q);
    Figure fig(9.6, 4.8);
    Axes& ax = fig.axes();
    Generator rng(0);
    const Values sizes = {100, 1000, 10000, 100000, 1000000};
    Values lo, hi, at;
    for (double e = 3.3; e <= 6.001; e += 0.1) {  // the rule for places, where the sample is large enough
        const double n = std::pow(10.0, e), wobble = 1.96 * std::sqrt(n * q * (1 - q)), place = q * n;
        at.push_back(n);
        lo.push_back(latency((place - wobble) / (n + 1)));
        hi.push_back(latency(std::min((place + wobble) / (n + 1), 1 - 0.3 / n)));
    }
    ax.fill_between(at, lo, hi, color(PALE), lw(0), zorder(0.5));
    for (const double n : sizes) {
        Values x, y;
        for (int run = 0; run < 60; ++run) {
            Values v(static_cast<std::size_t>(n));
            for (double& t : v) t = 50 * std::exp(0.8 * rng.standard_normal());
            y.push_back(quick_percentile(std::move(v), q));
            x.push_back(n * std::pow(10.0, rng.uniform(-0.14, 0.14)));
        }
        ax.plot(x, y, "o", color(ORANGE), ms(4), alpha(0.75));
    }
    ax.axhline(truth, color(GREEN), ls("--"), lw(1.8));
    ax.text(1.15e6 * 1.35, truth + 22, f("truth: {:.0f} ms", truth), color(GREEN), ha("right"), fontsize(11), bold());
    const std::vector<std::string> beyond = {"0.1", "1", "10", "100", "1,000"};
    for (std::size_t i = 0; i < sizes.size(); ++i)
        ax.text(sizes[i], 1255, beyond[i], ha("center"), fontsize(11), bold());
    ax.text(66, 1335, "requests above the true p99.9, on average:", fontsize(10.5), color(GREY));
    ax.text(1.25e4 * 3.2, 790, "light blue: what the rule\nfor places predicts", color(BLUE), fontsize(10.5),
            ha("center"), va("center"));
    ax.set_xscale("log");
    ax.set_xlim(60, 1.7e6);
    ax.set_ylim(0, 1420);
    ax.set_xticks(sizes, {"100", "1,000", "10,000", "100,000", "1 million"});
    ax.set_xlabel("number of requests N in one measurement");
    ax.set_ylabel("measured p99.9 (ms)");
    ax.set_title("The same service, measured 60 times for each N", bold());
    save(fig, "tail_samples");
}

// ---------------------------------------------------------------- 4. harmonic mean

void fig_harmonic() {
    Figure fig(9.6, 4.2);
    Axes& ax = fig.axes();
    ax.rect(0, 0, 60, 60, fc(PALE), ec(BLUE), lw(1.6));
    ax.rect(60, 0, 180, 20, fc(PALE_ORANGE), ec(ORANGE), lw(1.6));
    ax.text(30, 48, "1 km at 60 km/h\ntakes 60 s", ha("center"), va("center"), fontsize(10.5));
    ax.text(150, 10, "1 km at 20 km/h takes 180 s", ha("center"), va("center"), fontsize(10.5));
    ax.plot({0, 240}, {30, 30}, color(GREEN), ls("--"), lw(2.2));
    ax.text(236, 31.5, "2 km in 240 s: 30 km/h", color(GREEN), ha("right"), fontsize(11.5), bold());
    ax.plot({62, 240}, {40, 40}, color(RED), ls(":"), lw(1.8));
    ax.text(236, 41.5, "plain average of the speeds: 40 km/h", color(RED), ha("right"), fontsize(11));
    ax.set_xlim(0, 246);
    ax.set_ylim(0, 66);
    ax.set_xticks({0, 60, 120, 180, 240});
    ax.set_yticks({0, 20, 40, 60});
    ax.set_xlabel("time on the road (s)");
    ax.set_ylabel("speed (km/h)");
    ax.set_title("Equal distances, unequal times: the slow car counts for longer", bold());
    save(fig, "harmonic");
}

// ---------------------------------------------------------------- 5. Simpson's paradox

void fig_simpson() {
    Figure fig(9.6, 4.8);
    Axes& ax = fig.axes();
    const double a_fri = 10, a_sat = 2, b_fri = 12, b_sat = 3, a_share = 900.0 / 1400, b_share = 100.0 / 600;
    const auto total = [](double fri, double sat, double share) { return share * fri + (1 - share) * sat; };
    const double a = total(a_fri, a_sat, a_share), b = total(b_fri, b_sat, b_share);
    ax.plot({0, 1}, {a_sat, a_fri}, color(ORANGE), lw(2.4));
    ax.plot({0, 1}, {b_sat, b_fri}, color(BLUE), lw(2.4));
    ax.plot({0, 1}, {a_sat, a_fri}, "o", color(ORANGE), ms(7));
    ax.plot({0, 1}, {b_sat, b_fri}, "o", color(BLUE), ms(7));
    for (const auto& [x, y, c] : {std::tuple<double, double, std::string>{a_share, a, ORANGE}, {b_share, b, BLUE}}) {
        ax.plot({x, x}, {0, y}, color(c), ls("--"), lw(1.3));
        ax.plot({x}, {y}, "o", color(c), ms(13), zorder(3));
    }
    ax.text(a_share + 0.025, a - 0.35, f("A in total: {:.1f}%", a), color(ORANGE), va("top"), fontsize(11.5), bold());
    ax.text(b_share - 0.02, b + 0.35, f("B in total: {:.1f}%", b), color(BLUE), ha("right"), va("bottom"),
            fontsize(11.5), bold());
    ax.text(a_share + 0.012, 0.35, "64% of A's users\ncame on Friday", color(ORANGE), fontsize(10));
    ax.text(b_share + 0.012, 0.35, "17% of B's users\ncame on Friday", color(BLUE), fontsize(10));
    ax.text(1.015, a_fri, "A: 10%", color(ORANGE), va("center"), fontsize(11));
    ax.text(1.015, b_fri, "B: 12%", color(BLUE), va("center"), fontsize(11));
    ax.text(-0.015, a_sat, "A: 2%", color(ORANGE), ha("right"), va("center"), fontsize(11));
    ax.text(-0.015, b_sat, "B: 3%", color(BLUE), ha("right"), va("center"), fontsize(11));
    ax.set_xlim(-0.13, 1.13);
    ax.set_ylim(0, 13);
    ax.set_xticks({0, 0.25, 0.5, 0.75, 1}, {"0\n(only Saturday)", "25%", "50%", "75%", "100%\n(only Friday)"});
    ax.set_xlabel("share of the version's users that came on Friday");
    ax.set_ylabel("users who buy (%)");
    ax.set_title("B is above A everywhere, and still loses in total", bold());
    save(fig, "simpson");
}

// ---------------------------------------------------------------- 6. a percentile from buckets

void fig_buckets() {
    const auto cdf = [](double x) { return normal_cdf(std::log(x / 50) / 0.8); };
    const double truth = 50 * std::exp(0.8 * normal_quantile(0.99)),
                 read = 250 + 250 * (0.99 - cdf(250)) / (cdf(500) - cdf(250));
    Figure fig(12.4, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Buckets h({0, 10, 25, 50, 100, 250, 500});
    for (const double t : TEN) h.add(t);
    for (std::size_t i = 0; i < h.counts.size(); ++i) {
        const double x = static_cast<double>(i);
        a.rect(x + 0.04, 0, 0.92, h.counts[i], fc(PALE), ec(BLUE), lw(1.4));
        a.text(x + 0.5, h.counts[i] + 0.2, f("{:g}", h.counts[i]), ha("center"), fontsize(11.5), bold());
    }
    a.text(1.5, 4, "12, 14, 15,\n15, 17, 18,\n20, 25", ha("center"), va("center"), fontsize(10.5));
    a.text(3.5, 1.75, "90", ha("center"), fontsize(10.5), color(GREY));
    a.text(5.5, 1.75, "300", ha("center"), fontsize(10.5), color(GREY));
    a.set_xticks({0, 1, 2, 3, 4, 5, 6}, {"0", "10", "25", "50", "100", "250", "500"});
    a.set_xlim(0, 6);
    a.set_ylim(0, 9.4);
    a.set_xlabel("bucket edges (ms); a value on an edge belongs to the bucket left of it");
    a.set_ylabel("number of requests");
    a.set_title("Ten requests become six counts");

    Axes& b = *ax[1];
    const Values x = grid(90, 560, 300), knots = {50, 100, 250, 500, 1000};
    b.plot(x, map(x, [&](double v) { return 100 * cdf(v); }), color(BLUE), lw(2.4));
    b.plot(knots, map(knots, [&](double v) { return 100 * cdf(v); }), "o--", color(ORANGE), lw(2), ms(7));
    b.plot({90, read}, {99, 99}, color(GREY), ls(":"), lw(1.5));
    b.plot({truth, truth}, {80, 99}, color(BLUE), ls("--"), lw(1.4));
    b.plot({read, read}, {80, 99}, color(ORANGE), ls("--"), lw(1.4));
    b.text(truth - 6, 85.2, f("true p99:\n{:.0f} ms", truth), color(BLUE), ha("right"), fontsize(11), bold());
    b.text(read + 6, 85.2, f("p99 from the\nbuckets: {:.0f} ms", read), color(ORANGE), fontsize(11), bold());
    b.text(94, 99.3, "99%", color(GREY), va("bottom"), fontsize(10));
    b.axvspan(250, 500, color("#f1f1f1"), zorder(0.1));
    b.text(455, 81.4, "one bucket:\n250 to 500 ms", fontsize(10), color(GREY), ha("center"));
    b.set_xlim(90, 560);
    b.set_ylim(80, 101);
    b.set_xticks({100, 250, 500});
    b.set_yticks({80, 85, 90, 95, 100});
    b.yformat([](double v) { return f("{:.0f}%", v); });
    b.set_xlabel("response time (ms)");
    b.set_ylabel("requests that are this fast or faster");
    b.set_title("Between two edges the buckets only know a straight line");
    save(fig, "buckets");
}

// ---------------------------------------------------------------- 7. bucket width

void fig_bucket_width() {
    Generator rng(5);
    Values v;
    for (int i = 0; i < 280; ++i) v.push_back(rng.normal(10, 1.3));
    for (int i = 0; i < 220; ++i) v.push_back(rng.normal(16, 1.5));
    Figure fig(12.4, 3.8);
    auto ax = fig.subplots(1, 3);
    const std::vector<std::tuple<double, std::string, std::string>> panels = {{4, "4 ms wide: one hump", GREY},
                                                                              {1, "1 ms wide: two groups", GREEN},
                                                                              {0.1, "0.1 ms wide: mostly noise", GREY}};
    for (std::size_t k = 0; k < 3; ++k) {
        const auto& [w, name, c] = panels[k];
        Values edges;
        for (int i = 0; 5 + w * i <= 21.001; ++i) edges.push_back(5 + w * i);
        ax[k]->hist(v, edges, color(c == GREEN ? GREEN : LIGHT));
        ax[k]->set_xlim(4, 22);
        ax[k]->set_title(name);
        ax[k]->set_xlabel("response time (ms)");
        if (k == 0) ax[k]->set_ylabel("requests per bucket");
        if (k == 2) ax[k]->set_yticks({0, 5, 10, 15});
    }
    save(fig, "bucket_width");
}

// ---------------------------------------------------------------- 8. smoothing

void fig_smoothing() {
    Generator rng(3);
    Values t, x;
    const int jump = 60;
    for (int i = -60; i < 150; ++i) {
        t.push_back(i);
        x.push_back(rng.normal(i < jump ? 20 : 50, 7));
    }  // the picture starts at step 0
    Figure fig(12.6, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.plot(t, x, color("#c4c4c4"), lw(1.3), label("every value"));
    a.plot(t, window_average(x, 19), color(GREEN), lw(2.4), label("window of the last 19"));
    a.plot(t, exponential_average(x, 0.9, 20), color(ORANGE), lw(2.4), label("exponential, β = 0.9"));
    a.axvline(jump, color(GREY), ls(":"), lw(1.4));
    a.text(jump - 2, 68, "the jump", ha("right"), fontsize(10.5), color(GREY));
    a.set_xlim(0, 149);
    a.set_ylim(0, 74);
    a.set_xlabel("step");
    a.set_ylabel("value");
    a.set_title("Smoother means later");
    a.legend(loc("lower right"));

    Axes& b = *ax[1];
    Values age, box, decay;
    for (int k = 0; k < 40; ++k) {
        age.push_back(k);
        box.push_back(k < 19 ? 100.0 / 19 : 0);
        decay.push_back(10 * std::pow(0.9, k));
    }
    b.bar(age, decay, 0.8, color(ORANGE), alpha(0.75));
    b.plot({-0.5, 18.5, 18.5, 39}, {100.0 / 19, 100.0 / 19, 0, 0}, color(GREEN), lw(2.4));
    b.axvline(9, color(GREY), ls("--"), lw(1.6));
    b.text(9.6, 9.3, "average age of both: 9 steps", fontsize(11), color("#444444"), bold());
    b.text(19.2, 5.0, "window: 19 equal weights", color(GREEN), fontsize(10.5));
    b.text(19.2, 2.7, "exponential: 10% for the newest value,\nthen 0.9 times as much per step", color(ORANGE),
           fontsize(10.5));
    b.set_xlim(-0.8, 39);
    b.set_ylim(0, 10.6);
    b.set_xlabel("age of a value (steps ago)");
    b.set_ylabel("its weight in the average (%)");
    b.set_title("Two ways to forget");
    save(fig, "smoothing");
}

// ---------------------------------------------------------------- 9. estimators

void fig_tanks() {
    const int N = 1000, k = 5, runs = 100000;
    Generator rng(0);
    Values top, corrected, twice;
    for (int r = 0; r < runs; ++r) {
        const std::vector<i64> ids = rng.choice(N, k, false);
        double m = 0, sum = 0;
        for (const i64 id : ids) {
            m = std::max(m, static_cast<double>(id + 1));
            sum += static_cast<double>(id + 1);
        }
        top.push_back(m);
        corrected.push_back(m * (1 + 1.0 / k) - 1);
        twice.push_back(2 * sum / k - 1);
    }
    Figure fig(13, 4);
    auto ax = fig.subplots(1, 3);
    const std::vector<std::tuple<std::string, const Values*, std::string>> rows = {
        {"the largest number m", &top, RED},
        {"m · (1 + 1/k) − 1", &corrected, GREEN},
        {"twice the mean, minus 1", &twice, BLUE}};
    Values edges;
    for (double e = 0.5; e <= 2000; e += 40) edges.push_back(e);
    for (std::size_t i = 0; i < 3; ++i) {
        const auto& [name, v, c] = rows[i];
        Axes& a = *ax[i];
        const double m = average(*v), s = std_dev(*v), miss = std::sqrt(s * s + (m - N) * (m - N));
        a.hist(*v, edges, color(c), alpha(0.55));
        a.axvline(N, color("black"), lw(1.8));
        a.axvline(m, color(c), ls("--"), lw(2));
        a.set_ylim(0, 21000);
        a.text(60, 20200, f("average {:,.0f}\nspread ± {:.0f}\ntypical miss {:.0f}", m, s, miss), va("top"),
               fontsize(10.5), color(c), bold());
        a.text(1030, 20200, "truth: 1,000", va("top"), fontsize(10.5));
        a.set_xlim(0, 1900);
        a.set_xticks({0, 500, 1000, 1500}, {"0", "500", "1,000", "1,500"});
        a.set_yticks({});
        a.set_xlabel("estimate of N");
        if (i == 0) a.set_ylabel("how often");
        a.set_title(name);
    }
    save(fig, "tanks");
}

// ---------------------------------------------------------------- 10. likelihood

void fig_likelihood() {
    Figure fig(12.4, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Values p = grid(0.001, 0.999, 800);
    const std::vector<std::tuple<double, double, std::string, std::string>> rows = {
        {3, 1, "3 of 4", BLUE}, {30, 10, "30 of 40", ORANGE}, {300, 100, "300 of 400", GREEN}};
    for (const auto& [hits, misses, name, c] : rows) {
        const double top = log_likelihood(hits / (hits + misses), hits, misses), h = hits, m = misses;
        a.plot(p, map(p, [&](double v) { return std::exp(log_likelihood(v, h, m) - top); }), color(c), lw(2.4),
               label(name));
    }
    a.legend(loc("upper left"), title("successes"));
    a.plot({0.75, 0.75}, {0, 1}, color(GREY), ls("--"), lw(1.4));
    a.text(0.75, 1.03, "best: 0.75", ha("center"), fontsize(11));
    a.set_xlim(0, 1);
    a.set_ylim(0, 1.13);
    a.set_xlabel("success probability p");
    a.set_ylabel("likelihood of the data (highest point = 1)");
    a.set_title("More data, sharper peak");

    // A small logistic regression: does a chunk answer the question, given its search score?
    Generator rng(11);
    Values score, label;
    for (int i = 0; i < 40; ++i) {
        const double s = rng.uniform(0, 10);
        score.push_back(s);
        label.push_back(rng.random() < sigmoid(1.3 * (s - 5)) ? 1 : 0);
    }
    double w = 0, c0 = 0;
    for (int step = 0; step < 200000; ++step) {  // gradient ascent on the log-likelihood
        double gw = 0, gb = 0;
        for (std::size_t i = 0; i < score.size(); ++i) {
            const double e = label[i] - sigmoid(w * score[i] + c0);
            gw += e * score[i];
            gb += e;
        }
        w += 0.002 * gw;
        c0 += 0.002 * gb;
    }
    const auto fit = [&](double ww, double bb) {
        double l = 0;
        for (std::size_t i = 0; i < score.size(); ++i) l -= logistic_loss(ww * score[i] + bb, label[i] > 0.5);
        return l;
    };
    Axes& b = *ax[1];
    const Values x = grid(0, 10, 200);
    const double w2 = 0.35, b2 = -0.35 * 3;
    b.plot(x, map(x, [&](double v) { return sigmoid(w2 * v + b2); }), color(GREY), ls("--"), lw(2));
    b.plot(x, map(x, [&](double v) { return sigmoid(w * v + c0); }), color(GREEN), lw(2.6));
    for (std::size_t i = 0; i < score.size(); ++i)
        b.plot({score[i]}, {label[i]}, "o", color(label[i] > 0.5 ? BLUE : ORANGE), ms(6), alpha(0.8), no_clip());
    b.text(9.95, 1.05, "relevant chunks (y = 1)", color(BLUE), ha("right"), fontsize(10.5));
    b.text(0.05, -0.05, "irrelevant chunks (y = 0)", color(ORANGE), va("top"), fontsize(10.5));
    b.text(3.95, 0.72, f("best curve:\nlog-likelihood −{:.1f}", -fit(w, c0)), color(GREEN), ha("right"), va("center"),
           fontsize(11), bold());
    b.text(7.3, 0.6, f("another curve:\nlog-likelihood −{:.1f}", -fit(w2, b2)), color(GREY), va("center"),
           fontsize(11));
    b.set_xlim(0, 10);
    b.set_ylim(-0.13, 1.14);
    b.set_yticks({0, 0.2, 0.4, 0.6, 0.8, 1});
    b.set_xlabel("search score of the chunk");
    b.set_ylabel("predicted probability that it is relevant");
    b.set_title("Logistic regression: the least surprising S-curve");
    save(fig, "likelihood");
}

// ---------------------------------------------------------------- 11. coverage

/// Exact probability that the interval contains p: add up all possible results.
double coverage(Interval (*recipe)(double, double, double), int n, double p) {
    double sum = 0;
    for (int c = 0; c <= n; ++c)
        if (recipe(c, n, 1.96).contains(p))
            sum += std::exp(log_factorial(n) - log_factorial(c) - log_factorial(n - c) + c * std::log(p) +
                            (n - c) * std::log(1 - p));
    return sum;
}

void fig_coverage() {
    Figure fig(12.6, 5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Generator rng(7);
    int missed = 0;
    for (int i = 0; i < 50; ++i) {
        const double right = static_cast<double>(rng.binomial(100, 0.7));
        const Interval v = simple_interval(right, 100);
        const bool hit = v.contains(0.7);
        missed += !hit;
        a.plot({100 * v.lo, 100 * v.hi}, {i + 1.0, i + 1.0}, color(hit ? BLUE : RED), lw(hit ? 1.6 : 2.8));
        a.plot({right}, {i + 1.0}, "o", color(hit ? BLUE : RED), ms(3.6));
    }
    a.plot({70, 70}, {0, 52}, color(GREEN), lw(2));
    a.text(70, 53, "the truth: 70%", color(GREEN), ha("center"), fontsize(11), bold());
    a.set_xlim(46, 94);
    a.set_ylim(0, 57);
    a.set_yticks({1, 10, 20, 30, 40, 50});
    a.xformat([](double v) { return f("{:.0f}%", v); });
    a.set_xlabel("interval for the share of right answers");
    a.set_ylabel("test number (100 new questions each)");
    a.set_title(f("{} of 50 intervals miss the truth", missed));

    Axes& b = *ax[1];
    Values n, simple, wilson;
    for (int k = 5; k <= 400; k += k < 60 ? 1 : k < 150 ? 3 : 8) {
        n.push_back(k);
        simple.push_back(100 * coverage(simple_interval, k, 0.95));
        wilson.push_back(100 * coverage(wilson_interval, k, 0.95));
    }
    b.axhline(95, color(GREY), ls("--"), lw(1.5));
    b.plot(n, simple, color(RED), lw(1.9));
    b.plot(n, wilson, color(GREEN), lw(1.9));
    b.annotate("the promise: 95%", {8.8, 94.6}, {8.8, 83}, color(GREY), fontsize(10.5));
    b.text(75, 72, "simple recipe:\nshare ± 1.96 standard errors", color(RED), fontsize(11), bold(), va("center"));
    b.text(13, 99.6, "Wilson", color(GREEN), fontsize(11), bold(), va("bottom"));
    b.set_xscale("log");
    b.set_xlim(5, 400);
    b.set_ylim(20, 104);
    b.set_xticks({5, 10, 20, 50, 100, 200, 400}, {"5", "10", "20", "50", "100", "200", "400"});
    b.yformat([](double v) { return f("{:.0f}%", v); });
    b.set_xlabel("questions per test n");
    b.set_ylabel("intervals that contain the truth");
    b.set_title("A model that is right in 95% of all cases");
    save(fig, "coverage");
}

// ---------------------------------------------------------------- 12. bootstrap

void fig_bootstrap() {
    Generator rng(4);
    const auto draw = [&](int n) {
        Values v(static_cast<std::size_t>(n));
        for (double& t : v) t = 50 * std::exp(0.8 * rng.standard_normal());
        return v;
    };
    const Values data = sorted(draw(40));
    Figure fig(12.6, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const auto dots = [&](const Values& v, double y, const std::string& c) {  // equal values are stacked
        for (std::size_t i = 0; i < v.size(); ++i) {
            double height = 0;
            for (std::size_t j = 0; j < i; ++j) height += v[j] == v[i];
            a.plot({v[i]}, {y + 0.13 * height}, "o", color(c), ms(4.6), alpha(0.85));
        }
        const double m = median(v);
        a.plot({m, m}, {y - 0.16, y + 0.55}, color(GREEN), lw(2));
        a.text(395, y + 0.13, f("median {:.0f} ms", m), ha("right"), color(GREEN), fontsize(10.5), bold());
    };
    dots(data, 3, "black");
    for (int k = 0; k < 3; ++k) dots(sorted(resample(data, rng)), 2.0 - k, ORANGE);
    a.set_xlim(0, 400);
    a.set_ylim(-0.35, 3.9);
    a.set_yticks({3, 2, 1, 0}, {"the sample", "resample 1", "resample 2", "resample 3"});
    a.set_xlabel("response time (ms)");
    a.set_title("40 requests, and 40 draws from them with putting back");

    Axes& b = *ax[1];
    const Values medians = bootstrap(data, [](const Values& v) { return median(v); }, 20000, rng);
    const Interval i95 = middle_95(medians);
    Values fresh;
    for (int r = 0; r < 20000; ++r) fresh.push_back(median(draw(40)));
    Values edges;
    for (double e = 20; e <= 100; e += 2) edges.push_back(e);
    b.hist(medians, edges, color(ORANGE), alpha(0.6), label("medians of 20,000 resamples of ONE sample"));
    b.hist(fresh, edges, color("black"), outline_only(), lw(1.6),
           label("medians of 20,000 NEW samples (normally unknown)"));
    b.plot({i95.lo, i95.hi}, {4150, 4150}, color(GREEN), lw(4));
    b.text((i95.lo + i95.hi) / 2, 4300, f("middle 95%: {:.0f} to {:.0f} ms", i95.lo, i95.hi), ha("center"),
           color(GREEN), bold(), fontsize(11));
    b.set_xlim(20, 100);
    b.set_ylim(0, 6300);
    b.set_yticks({});
    b.set_xlabel("median (ms)");
    b.set_ylabel("how often");
    b.set_title("The spread of the resamples imitates the real one");
    b.legend(loc("upper right"));
    save(fig, "bootstrap");
}

// ---------------------------------------------------------------- 13. coordinated omission

void fig_closed_loop() {
    // One request per second for 12 s; a request takes 0.1 s, but the server freezes from 3.5 s to 8.5 s.
    const double from = 3.5, to = 8.5, service = 0.1;
    const auto done = [&](double start) {
        return start + service > from && start < to ? to + service : start + service;
    };
    Figure fig(12.6, 4.2);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[k];
        a.axvspan(from, to, color("#eeeeee"), zorder(0.1));
        a.text((from + to) / 2, 13.05, "server frozen", ha("center"), fontsize(10.5), color(GREY));
        Values waits;
        double free_at = 0;
        int row = 0;
        for (int s = 0; s < 12; ++s) {
            const double start = s;
            if (k == 0 && start < free_at) continue;  // the client still waits for its last answer
            const double end = done(start), y = 12 - row++;
            free_at = end;
            waits.push_back(end - start);
            const bool slow = end - start > 0.5;
            a.plot({start, std::max(end, start + 0.18)}, {y, y}, color(slow ? RED : BLUE), lw(6));
            if (slow) a.text(end + 0.15, y, f("{:.1f} s", end - start), va("center"), fontsize(10), color(RED));
        }
        const int slow = static_cast<int>(std::count_if(waits.begin(), waits.end(), [](double w) { return w > 0.5; }));
        a.set_xlim(-0.3, 12.3);
        a.set_ylim(0, 14);
        a.set_yticks({});
        a.set_xticks({0, 2, 4, 6, 8, 10, 12});
        a.set_xlabel("time (s)");
        a.set_ylabel("one row per request");
        a.set_title(k == 0 ? f("Test client that waits for each answer: {} of {} slow", slow, waits.size())
                           : f("Users who arrive every second: {} of {} slow", slow, waits.size()));
    }
    save(fig, "closed_loop");
}

}  // namespace

int main() {
    fig_mean_median();
    fig_percentiles();
    fig_tail_samples();
    fig_harmonic();
    fig_simpson();
    fig_buckets();
    fig_bucket_width();
    fig_smoothing();
    fig_tanks();
    fig_likelihood();
    fig_coverage();
    fig_bootstrap();
    fig_closed_loop();
    print("13 figures saved to statistics/images/");
}
