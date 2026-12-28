/// Draw the pictures used in distributions/README.md (saved to distributions/images/). Every number
/// in them is computed here, most of them with the functions of formulas.hpp.
///
///     ./run distributions/make_figures
#include <cmath>
#include <functional>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "distributions/formulas.hpp"

using namespace lab;
using namespace lab::plot;
using namespace distributions;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1";

int saved = 0;
void save(Figure& fig, const std::string& name) {
    fig.save("distributions/images/" + name + ".svg");
    ++saved;
}

using Fn = std::function<double(double)>;
Vec curve(const Vec& x, const Fn& fn) {
    Vec y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}
Vec grid(double lo, double hi, int n = 400) { return linspace(lo, hi, n).vec(); }
Vec log_grid(double lo, double hi, int n = 200) { return geomspace(lo, hi, n).vec(); }
Vec whole(int from, int to) {
    Vec v;
    for (int k = from; k <= to; ++k) v.push_back(k);
    return v;
}

/// Two panels, the left one wider than the right one.
Grid left_wider(double ratio) {
    Grid g;
    g.width_ratios = {ratio, 1};
    g.wspace = 0.12;
    return g;
}

// ---------------------------------------------------------------- 1. one distribution, three views

void fig_three_views() {
    const double mu = std::log(30.0), sigma = std::log(4.0) / normal_quantile(0.99);  // median 30 ms, p99 120 ms
    const Fn F = [&](double t) { return t <= 0 ? 0.0 : normal_cdf((std::log(t) - mu) / sigma); };
    const Fn density = [&](double t) { return t <= 0 ? 0.0 : bell((std::log(t) - mu) / sigma) / (sigma * t); };
    Figure fig(13.5, 4.4);
    auto ax = fig.subplots(1, 3);
    const Vec t = grid(0, 150, 601), part = grid(40, 60, 81);

    Axes& a = *ax[0];
    a.fill_between(part, curve(part, density), 0.0, fc(PALE_ORANGE), ec("none"));
    a.plot(t, curve(t, density), color(BLUE), lw(2.4));
    a.annotate(f("this area is {:.2f}:\n{:.0%} of the requests\ntake 40 to 60 ms", F(60) - F(40), F(60) - F(40)),
               {51, density(51) * 0.55}, {78, density(34)}, fontsize(10.5), color(ORANGE), ha("left"), va("center"));
    a.set_xlim(0, 150);
    a.set_ylim(0, density(21) * 1.12);
    a.set_xlabel("response time (ms)");
    a.set_ylabel("share per millisecond");
    a.set_title("Density: areas are shares");

    Axes& b = *ax[1];
    b.plot(t, curve(t, F), color(BLUE), lw(2.4));
    b.arrow({60, 0}, {60, F(60)}, color(ORANGE), lw(1.8), shrink(0));
    b.arrow({60, F(60)}, {0, F(60)}, color(ORANGE), lw(1.8), shrink(0));
    b.arrow({0, 0.99}, {120, 0.99}, color(GREEN), lw(1.8), ls("--"), shrink(0));
    b.arrow({120, 0.99}, {120, 0}, color(GREEN), lw(1.8), ls("--"), shrink(0));
    b.text(63, 0.40, f("forwards:\n{:.0%} are done\nafter 60 ms", F(60)), fontsize(10.5), color(ORANGE), va("center"));
    b.text(117, 0.13, "backwards:\n99% are done\nafter 120 ms", fontsize(10.5), color(GREEN), ha("right"),
           va("center"));
    b.set_xlim(0, 150);
    b.set_ylim(0, 1.08);
    b.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    b.set_xlabel("response time (ms)");
    b.set_ylabel("share that is done");
    b.set_title("Cumulative curve F: read it both ways");

    Axes& c = *ax[2];
    const Vec far = grid(1, 250, 400);
    c.plot(far, curve(far, [&](double x) { return 1 - F(x); }), color(BLUE), lw(2.4));
    for (const auto& [q, name] : {std::pair<double, const char*>{0.9, "p90"}, {0.99, "p99"}, {0.999, "p99.9"}}) {
        const double x = lognormal_quantile(q, mu, sigma);
        c.plot({x}, {1 - q}, "o", color(RED), ms(7), zorder(3));
        c.text(x + 7, (1 - q) * 1.12, f("{} = {:.0f} ms", name, x), fontsize(10.5), color(RED));
    }
    c.set_yscale("log");
    c.set_ylim(4e-4, 1.3);
    c.set_xlim(0, 250);
    c.set_yticks({1, 0.1, 0.01, 0.001}, {"100%", "10%", "1%", "0.1%"});
    c.set_xlabel("response time (ms)");
    c.set_ylabel("share that is still running");
    c.set_title("What is left: 1 − F, on a log scale");
    save(fig, "three_views");
}

// ---------------------------------------------------------------- 2. binomial: spares

void fig_binomial() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    int i = 0;
    for (const int n : {60, 300}) {
        Axes& a = *ax[i++];
        const Vec k = whole(0, 10);
        std::vector<std::string> cs;
        for (const double x : k) cs.push_back(x <= 2 ? BLUE : RED);
        a.bar(k, curve(k, [&](double x) { return binomial(n, x, 0.01); }), 0.8, colors(cs));
        a.axvline(2.5, color(GREY), ls("--"), lw(1.4));
        const Stats s = binomial_stats(n, 0.01);
        a.text(2.7, 0.56, "two spares are\nnot enough", fontsize(10.5), color(RED), va("center"));
        a.text(6.4, 0.36, f("more than 2 down:\n{:.1f}% of the time", 100 * at_least(n, 3, 0.01)), fontsize(12.5),
               color(RED), bold(), va("center"), ha("center"));
        a.text(6.4, 0.25, f("on average {:g} down, ± {:.1f}", s.mean, s.sd), fontsize(10.5), va("center"),
               ha("center"));
        a.set_ylim(0, 0.62);
        a.set_xticks(k);
        a.yformat([](double v) { return f("{:.0f}%", 100 * v); });
        a.set_xlabel("servers down at the same time");
        a.set_ylabel(i == 1 ? "share of the time" : "");
        a.set_title(f("{} servers, each down 1% of the time", n));
    }
    save(fig, "binomial");
}

// ---------------------------------------------------------------- 3. geometric: retries and chunks

void fig_geometric() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    double left = 1000;
    for (int k = 1; k <= 5; ++k, left *= 0.2) {
        const double y = 5 - k;
        a.rect(0, y - 0.36, left, 0.72, fc(k == 1 ? BLUE : ORANGE), ec("none"));
        a.text(left + 18, y, left < 2 ? f("{:.1f}", left) : f("{:,.0f}", left), va("center"), fontsize(11));
    }
    a.set_yticks({4, 3, 2, 1, 0}, {"1st charge", "2nd charge", "3rd charge", "4th charge", "5th charge"});
    a.text(620, 1.35, "together 1,250 charges\nfor 1,000 customers:\n1.25 on average", fontsize(12), bold(),
           ha("center"), va("center"), color(ORANGE));
    a.set_xlim(0, 1180);
    a.set_ylim(-0.6, 4.7);
    a.set_xlabel("customers");
    a.set_title("After every charge, 20% have to try again");

    Axes& b = *ax[1];
    const double p = 1.0 / 8192;
    const Vec bytes = grid(1, 45000, 500);
    Vec kib, height;
    for (const double x : bytes) {
        kib.push_back(x / 1024);
        height.push_back(100 * 1024 * geometric(x, p));
    }
    const Vec tail = grid(24, 44, 100);
    b.fill_between(tail, curve(tail, [&](double x) { return 100 * 1024 * geometric(x * 1024, p); }), 0.0, fc(PALE_RED),
                   ec("none"));
    b.plot(kib, height, color(BLUE), lw(2.4));
    b.axvline(8, color(GREEN), ls("--"), lw(1.8));
    b.text(8.7, 9.6, "mean: 8 KiB", fontsize(11), color(GREEN), bold());
    b.annotate(f("{:.0%} of the chunks are longer\nthan 3 times the mean", std::pow(1 - p, 3 * 8192)), {27, 0.25},
               {29, 3.6}, fontsize(10.5), color(RED), ha("center"));
    b.set_xlim(0, 44);
    b.set_ylim(0, 13.4);
    b.set_xticks({0, 8, 16, 24, 32, 40});
    b.set_xlabel("length of the chunk (KiB)");
    b.set_ylabel("% of the chunks per KiB");
    b.set_title("A cut after each byte with chance 1/8192");
    save(fig, "geometric");
}

// ---------------------------------------------------------------- 4. Poisson

void fig_poisson() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec k = whole(0, 5);
    const std::vector<std::tuple<double, std::string, std::string>> kinds = {
        {10, "10 writes, each lost with 1/10", "#9ec1f2"},
        {100, "100 writes, 1/100", BLUE},
        {0, "Poisson with average 1", ORANGE}};
    int j = 0;
    for (const auto& [n, name, c] : kinds) {
        Vec at;
        for (const double x : k) at.push_back(x + 0.27 * (j - 1));
        const double tries = n;
        a.bar(at, curve(k, [tries](double x) { return tries > 0 ? binomial(tries, x, 1 / tries) : poisson(x, 1); }),
              0.26, color(c), label(name));
        ++j;
    }
    a.set_xticks(k);
    a.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    a.set_ylim(0, 0.45);
    a.set_xlabel("lost writes");
    a.set_ylabel("share of the failovers");
    a.set_title("Only the average matters, not the number of tries");
    a.legend(loc("upper right"));

    Axes& b = *ax[1];
    const Vec c = whole(22, 104);
    std::vector<std::string> cs;
    const Stats s = poisson_stats(50);
    for (const double x : c) cs.push_back(std::abs(x - s.mean) <= s.sd ? BLUE : "#9ec1f2");
    b.bar(c, curve(c, [](double x) { return poisson(x, 50); }), 0.85, colors(cs));
    b.arrow({s.mean - s.sd, 0.0605}, {s.mean + s.sd, 0.0605}, color(BLUE), arrowstyle("<->"), lw(1.8), shrink(0));
    b.text(50, 0.0632, f("50 ± {:.1f}", s.sd), ha("center"), fontsize(11.5), color(BLUE), bold());
    b.annotate("60: 1.4 standard\ndeviations, luck", {60, poisson(60, 50) + 0.001}, {76, 0.045}, fontsize(10.5),
               color(GREEN), ha("center"));
    b.annotate("100: 7 standard\ndeviations, not luck", {100, 0.0006}, {92, 0.019}, fontsize(10.5), color(RED),
               ha("center"));
    b.set_ylim(0, 0.069);
    b.set_xlim(22, 105);
    b.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    b.set_xlabel("crashes in 15 minutes, when 50 are expected");
    b.set_ylabel("probability");
    b.set_title("A count varies by its square root");
    save(fig, "poisson");
}

// ---------------------------------------------------------------- 5. uniform

void fig_uniform() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Stats s = uniform_stats(0, 60);
    a.rect(0, 0, 60, 1, fc(PALE), ec(BLUE), lw(1.8));
    a.rect(54, 0, 6, 1, fc(PALE_RED), ec(RED), lw(1.4));
    a.plot({30, 30}, {0, 1}, color(GREEN), ls("--"), lw(1.8));
    a.arrow({s.mean - s.sd, 0.5}, {s.mean + s.sd, 0.5}, color(GREEN), arrowstyle("<->"), lw(1.8), shrink(0));
    a.text(31, 0.56, f("30 ± {:.0f} s", s.sd), fontsize(12), color(GREEN), bold(), va("bottom"));
    a.text(57, 1.04, "worst 10%:\n54 s or more", fontsize(10.5), color(RED), ha("center"), va("bottom"));
    a.text(24, 1.04, "all moments are equally likely", fontsize(10.5), color(BLUE), ha("center"), va("bottom"));
    a.set_xlim(-3, 66);
    a.set_ylim(0, 1.32);
    a.set_yticks({});
    a.set_xticks({0, 10, 20, 30, 40, 50, 60});
    a.set_xlabel("seconds since the last checkpoint when the job crashes");
    a.set_title("One number: flat between two limits");

    Axes& b = *ax[1];
    const double lo = 150, hi = 300, near = 10;
    b.rect(lo, lo, hi - lo, hi - lo, fc(PALE), ec(BLUE), lw(1.8));
    b.polygon({{lo, lo}, {lo + near, lo}, {hi, hi - near}, {hi, hi}, {hi - near, hi}, {lo, lo + near}}, fc("#f2a5a5"),
              ec(RED), lw(1.2));
    b.text(188, 262, "server 2 is\nclearly later", ha("center"), va("center"), fontsize(11), color(BLUE));
    b.text(262, 188, "server 1 is\nclearly later", ha("center"), va("center"), fontsize(11), color(BLUE));
    b.text(225, 225, f("less than 10 ms apart: {:.0f}%", 100 * (1 - std::pow(140 / 150.0, 2))), ha("center"),
           va("center"), fontsize(10.5), color(RED), bold(), rotation(45), bbox("white", "none", 0.15, 0.85));
    b.arrow({lo + near, 145}, {hi, 145}, color(BLUE), arrowstyle("<->"), lw(1.4), shrink(0));
    b.text((lo + near + hi) / 2, 138.5, "140 ms", ha("center"), va("center"), fontsize(10), color(BLUE));
    b.set_aspect_equal();
    b.set_xlim(140, 308);
    b.set_ylim(132, 308);
    b.set_xticks({150, 200, 250, 300});
    b.set_yticks({150, 200, 250, 300});
    b.set_xlabel("timeout of server 1 (ms)");
    b.set_ylabel("timeout of server 2 (ms)");
    b.set_title("Two numbers: every point of the square is equally likely");
    save(fig, "uniform");
}

// ---------------------------------------------------------------- 6. exponential

void fig_exponential() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec t = grid(0, 45), later = grid(10, 45);
    a.fill_between(later, curve(later, [](double x) { return still_waiting(x, 10); }), 0.0, fc(PALE_ORANGE),
                   ec("none"));
    a.plot(t, curve(t, [](double x) { return still_waiting(x, 10); }), color(BLUE), lw(2.4));
    a.plot(later, curve(later, [](double x) { return still_waiting(x - 10, 10); }), color(ORANGE), lw(2.4), ls("--"));
    a.plot({10, 10}, {0, 1}, color(GREY), ls(":"), lw(1.4));
    a.plot({10}, {still_waiting(10, 10)}, "o", color(BLUE), ms(8), zorder(3));
    a.text(1.2, 0.12, f("after 10 min\n{:.0f}% are left", 100 * std::exp(-1.0)), fontsize(10.5), color(BLUE),
           va("center"));
    a.annotate("the ones that are left, counted as 100%:\nthe same curve starts again", {15.5, still_waiting(5.5, 10)},
               {29, 0.84}, fontsize(10.5), color(ORANGE), ha("center"));
    a.set_xlim(0, 45);
    a.set_ylim(0, 1.05);
    a.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    a.set_xlabel("minutes since the bad deploy (10 on average)");
    a.set_ylabel("still not noticed");
    a.set_title("No memory: waiting does not bring the end closer");

    Axes& b = *ax[1];
    const double one = 54 * 24 / 419.0 * 16384;  // hours between interruptions, for one GPU (Llama 3)
    const Vec n = log_grid(1, 200000);
    b.plot(n, curve(n, [&](double x) { return one / x; }), color(BLUE), lw(2.4));
    for (const auto& [x, name] :
         {std::pair<double, const char*>{1, "1 GPU: 5.8 years"}, {16384, "16,384 GPUs:\n3.1 hours"}}) {
        b.plot({x}, {one / x}, "o", color(RED), ms(9), zorder(3), no_clip());
        b.text(x * 1.25, one / x * 1.55, name, fontsize(11), color(RED), bold(), va("bottom"));
    }
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_xlim(1, 200000);
    b.set_ylim(0.2, 300000);
    b.set_yticks({1, 24, 24 * 30.0, 8766}, {"1 hour", "1 day", "1 month", "1 year"});
    b.grid(true, "y");
    b.set_xlabel("GPUs in the job");
    b.set_ylabel("mean time to the first failure");
    b.set_title("The first of n comes n times sooner");
    save(fig, "exponential");
}

// ---------------------------------------------------------------- 7. normal

void fig_normal() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Vec z = grid(-4, 4);
    const std::vector<std::pair<int, std::string>> coins = {{4, "#b9b9b9"}, {16, "#9ec1f2"}, {100, BLUE}};
    for (const auto& [n, c] : coins) {
        const Stats s = binomial_stats(n, 0.5);
        Vec x, y;
        for (int k = 0; k <= n; ++k) {
            x.push_back((k - s.mean) / s.sd);
            y.push_back(binomial(n, k, 0.5) * s.sd);
        }
        a.plot(x, y, "o", color(c), ms(n == 4 ? 9 : n == 16 ? 7 : 5), label(f("{} coins", n)), zorder(2));
    }
    a.plot(z, curve(z, bell), color(ORANGE), lw(2.2), label("the bell curve"), zorder(3));
    a.set_xlim(-4, 4);
    a.set_ylim(0, 0.46);
    a.set_xlabel("heads: distance from the mean, in standard deviations");
    a.set_ylabel("probability per standard deviation");
    a.set_title("Many small steps add up to a bell");
    a.legend(loc("upper right"));

    Axes& b = *ax[1];
    for (const auto& [k, c] : {std::pair<double, const char*>{3, "#e8effb"}, {2, "#c3d7f5"}, {1, "#8fb5ec"}}) {
        const Vec in = grid(-k, k);
        b.fill_between(in, curve(in, bell), 0.0, fc(c), ec("none"));
    }
    b.plot(z, curve(z, bell), color(BLUE), lw(2.2));
    for (const double k : {1.0, 2.0, 3.0}) {
        const double at = k == 1 ? 0.16 : k == 2 ? 0.075 : 0.018;
        b.arrow({-k, at}, {k, at}, color("#1a1a1a"), arrowstyle("<->"), lw(1.2), shrink(0));
        b.text(0, at + 0.012, f("{:.1f}%", 100 * (normal_cdf(k) - normal_cdf(-k))), ha("center"), fontsize(11), bold());
    }
    for (const auto& [q, name, top] :
         {std::tuple<double, const char*, double>{0.90, "90%", 0.245}, {0.975, "97.5%", 0.155}, {0.99, "99%", 0.075}}) {
        const double at = normal_quantile(q);
        b.plot({at, at}, {0, top + 0.03}, color(RED), lw(1.4), ls("--"));
        b.text(at + 0.07, top, f("{} lie\nbelow {:.2f}", name, at), fontsize(10), color(RED), va("bottom"));
    }
    b.set_xlim(-4, 4);
    b.set_ylim(0, 0.46);
    b.set_yticks({});
    b.set_xticks({-3, -2, -1, 0, 1, 2, 3});
    b.set_xlabel("z: distance from the mean, in standard deviations");
    b.set_title("How much lies within 1, 2 and 3 standard deviations");
    save(fig, "normal");
}

// ---------------------------------------------------------------- 8. lognormal

void fig_lognormal() {
    const double mu = std::log(40.0), sigma = 0.7;
    Generator rng(0);
    Vec x;
    for (int i = 0; i < 40000; ++i) x.push_back(rng.lognormal(mu, sigma));
    const double m = lognormal_stats(mu, sigma).mean, p99 = lognormal_quantile(0.99, mu, sigma);
    Figure fig(12, 4.3);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Vec edges;
    for (double e = 0; e <= 260; e += 5) edges.push_back(e);
    a.hist(x, edges, color("#9ec1f2"));
    const double top = 40000 * 5 * 0.0149;
    for (const auto& [at, name, c, h] :
         {std::tuple<double, std::string, std::string, double>{40, "median: 40", BLUE, 1.18},
          {m, f("mean: {:.0f}", m), ORANGE, 1.02},
          {p99, f("p99: {:.0f}", p99), RED, 0.40}}) {
        a.plot({at, at}, {0, top * h}, color(c), lw(2), ls("--"));
        a.text(at + 4, top * h, name, fontsize(11.5), color(c), bold(), va("top"));
    }
    a.set_xlim(0, 260);
    a.set_ylim(0, top * 1.24);
    a.set_xlabel("tokens in the answer");
    a.set_ylabel("answers (of 40,000)");
    a.set_title("A long right side pulls the mean above the median");

    Axes& b = *ax[1];
    Vec le;
    for (double e = std::log(3.0); e <= std::log(560.0); e += 0.1) le.push_back(std::exp(e));
    b.hist(x, le, color("#9ec1f2"));
    b.set_xscale("log");
    const double peak = 40000 * 0.1 * 0.57;
    b.plot({40, 40}, {0, peak * 1.12}, color(BLUE), lw(2), ls("--"));
    b.text(40, peak * 1.14, "median: 40", ha("center"), va("bottom"), fontsize(11.5), color(BLUE), bold());
    b.arrow({40 / std::exp(sigma), peak * 0.45}, {40 * std::exp(sigma), peak * 0.45}, color(GREEN), arrowstyle("<->"),
            lw(2), shrink(0));
    b.text(40, peak * 0.5, "68% within a\nfactor of 2", ha("center"), va("bottom"), fontsize(11), color(GREEN), bold(),
           bbox("#9ec1f2", "none", 0.1));
    b.set_xlim(3, 560);
    b.set_ylim(0, peak * 1.32);
    b.set_xticks({5, 10, 20, 40, 80, 160, 320}, {"5", "10", "20", "40", "80", "160", "320"});
    b.set_xlabel("tokens in the answer, each step to the right doubles");
    b.set_title("The same answers on a log scale: a bell");
    save(fig, "lognormal");
}

// ---------------------------------------------------------------- 9. Zipf and Pareto

void fig_zipf() {
    const double N = 1e6;
    Figure fig(13.5, 4.5);
    auto ax = fig.subplots(1, 3);
    Axes& a = *ax[0];
    const double H = harmonic(N);
    const Vec r = log_grid(1, N, 60);
    a.plot(r, curve(r, [&](double x) { return 1 / x / H; }), color(BLUE), lw(2.4));
    for (const double x : {1.0, 10.0, 100.0, 1000.0})
        a.plot({x}, {1 / x / H}, "o", color(BLUE), ms(7), zorder(3), no_clip());
    a.text(1.7, 1.15 / H, f("item 1: {:.1f}% of the reads", 100 / H), fontsize(10.5), color(BLUE), va("center"));
    a.text(17, 0.115 / H, f("item 10: {:.2f}%", 10 / H), fontsize(10.5), color(BLUE), va("center"));
    a.text(170, 0.0115 / H, f("item 100: {:.3f}%", 1 / H), fontsize(10.5), color(BLUE), va("center"));
    a.set_xscale("log");
    a.set_yscale("log");
    a.set_xlim(1, N);
    a.set_ylim(3e-8, 0.4);
    a.set_xlabel("rank of the item");
    a.set_ylabel("share of all reads");
    a.set_title("10 times the rank, a tenth of the reads");

    Axes& b = *ax[1];
    const Vec share = log_grid(1e-5, 1, 80);
    for (const auto& [s, c] : {std::pair<double, std::string>{1.2, RED}, {1.0, BLUE}, {0.8, GREEN}, {0.6, ORANGE}}) {
        const double all = harmonic(N, s), at1 = harmonic(0.01 * N, s) / all, power = s;
        b.plot(share, curve(share, [&](double x) { return harmonic(std::max(1.0, std::round(x * N)), power) / all; }),
               color(c), lw(2.2));
        b.plot({0.01}, {at1}, "o", color(c), ms(7), zorder(3));
        const bool lowest = s < 0.7;  // its label fits only on the right of the line
        b.text(lowest ? 0.014 : 0.0082, at1 + (lowest ? -0.045 : 0.05), f("s = {:g}: {:.0f}%", s, 100 * at1),
               fontsize(10.5), color(c), bold(), ha(lowest ? "left" : "right"), va("center"));
    }
    b.axvline(0.01, color(GREY), ls("--"), lw(1.3));
    b.set_xscale("log");
    b.set_xlim(1e-5, 1);
    b.set_ylim(0, 1.02);
    b.set_xticks({1e-4, 1e-3, 1e-2, 0.1, 1}, {"0.01%", "0.1%", "1%", "10%", "100%"});
    b.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    b.set_xlabel("share of the items in the cache");
    b.set_ylabel("share of the reads it answers");
    b.set_title("What a cache of the top 1% answers");

    Axes& c = *ax[2];
    const double e = std::log(0.8) / std::log(0.2);
    const Vec q = grid(0, 1, 400);
    c.plot({0, 1}, {0, 1}, color(GREY), ls(":"), lw(1.4));
    c.plot(q, curve(q, [&](double x) { return std::pow(x, e); }), color(BLUE), lw(2.4));
    for (const auto& [x, name, dx, dy] :
         {std::tuple<double, const char*, double, double>{0.2, "top 20%: 80%", 0.04, -0.045},
          {0.04, "top 4%: 64%", 0.05, -0.045},
          {0.008, "top 0.8%: 51%", 0.05, -0.045}}) {
        c.plot({x}, {std::pow(x, e)}, "o", color(RED), ms(7), zorder(3));
        c.text(x + dx, std::pow(x, e) + dy, name, fontsize(10.5), color(RED), va("center"));
    }
    c.text(0.62, 0.50, "if all were equal", fontsize(10), color(GREY), rotation(38), ha("center"), va("center"));
    c.set_xlim(-0.02, 1);
    c.set_ylim(0, 1.02);
    c.xformat([](double v) { return f("{:.0f}%", 100 * v); });
    c.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    c.set_xlabel("largest items, as a share of all items");
    c.set_ylabel("their share of the total");
    c.set_title("80/20, again and again");
    save(fig, "zipf");
}

// ---------------------------------------------------------------- 10. sampling without putting back

void fig_overlap() {
    Figure fig(12.5, 4.6);
    fig.grid(1, 2, left_wider(1.25));
    Axes& a = fig.cell(0, 0);
    a.set_xlim(-0.2, 10.4);
    a.set_ylim(-0.75, 4.75);
    a.set_aspect_equal();
    a.axis_off();
    int i = 0;
    for (int x = 0; x < 5; ++x)
        for (int y = x + 1; y < 5; ++y, ++i) {
            const double left = 2.1 * (i % 5), top = i < 5 ? 3.4 : 0.9;
            const bool miss = x >= 2;
            a.rect(left - 0.08, top - 1.35, 1.94, 1.95, fc(miss ? "#fbdcdc" : "#f1f7f1"), ec(miss ? RED : "#b8d4b8"),
                   lw(1.2), rounding(0.12));
            for (int s = 0; s < 5; ++s) {
                const double cx = left + 0.21 + 0.34 * s;
                const bool asked = s == x || s == y;
                a.circle(cx, top + 0.1, 0.145, fc(s < 2 ? BLUE : "white"), ec(s < 2 ? BLUE : GREY), lw(1.2));
                if (asked) a.arrow({cx, top - 0.62}, {cx, top - 0.12}, color(ORANGE), lw(2), shrink(0));
            }
            a.text(left + 0.89, top - 1.0,
                   miss               ? "misses"
                   : x == 0 && y == 1 ? "finds it twice"
                                      : "finds it",
                   ha("center"), va("center"), fontsize(10), color(miss ? RED : GREEN), bold());
        }
    a.text(5.1, 4.45, "Blue: the 2 servers that have the write. Arrows: the 2 servers that are asked.", ha("center"),
           va("center"), fontsize(10.5));
    a.set_title("All 10 ways to ask 2 of 5 servers: 3 miss the write", bold(), fontsize(12.5));

    Axes& b = fig.cell(0, 1);
    const Vec m = whole(0, 5);
    std::vector<std::string> cs = {GREEN, ORANGE, ORANGE, ORANGE, ORANGE, RED};
    b.bar(m, curve(m, [](double x) { return hypergeometric(100, 5, 5, x); }), 0.75, colors(cs));
    for (const double x : m) {
        const double p = hypergeometric(100, 5, 5, x);
        b.text(x, p * 1.6,
               p > 0.001  ? f("{:.1f}%", 100 * p)
               : p > 1e-4 ? "0.06%"
               : p > 1e-7 ? "6 in a\nmillion"
                          : "1 in 75\nmillion",
               ha("center"), va("bottom"), fontsize(10));
    }
    b.set_yscale("log");
    b.set_ylim(1e-9, 90);
    b.set_yticks({1e-8, 1e-6, 1e-4, 1e-2, 1}, {"1 in 100 million", "1 in a million", "0.01%", "1%", "100%"});
    b.set_xticks(m);
    b.set_xlabel("workers shared with the bad customer");
    b.set_title("100 workers, 5 for each customer");
    save(fig, "overlap");
}

// ---------------------------------------------------------------- 11. fan-out

void fig_fan_out() {
    Figure fig(13, 4.6);
    fig.grid(1, 2, left_wider(1.35));
    Axes& a = fig.cell(0, 0);
    Generator rng(6);
    const int pages = 14, calls = 100;
    std::vector<double> gx, gy, rx, ry;
    int slow_pages = 0;
    for (int p = 0; p < pages; ++p) {
        bool slow = false;
        for (int c = 0; c < calls; ++c) {
            const bool bad = rng.random() < 0.01;
            (bad ? rx : gx).push_back(c + 1);
            (bad ? ry : gy).push_back(pages - p);
            slow |= bad;
        }
        slow_pages += slow;
        a.text(104, pages - p, slow ? "slow" : "fast", fontsize(10.5), va("center"), color(slow ? RED : GREEN), bold());
    }
    a.scatter(gx, gy, color("#b9cfee"), ms(3.4));
    a.scatter(rx, ry, color(RED), ms(9), zorder(3));
    a.set_xlim(-1, 113);
    a.set_ylim(0.2, pages + 0.8);
    a.set_yticks({});
    a.set_xticks({1, 25, 50, 75, 100});
    a.set_xlabel("the 100 calls of a page (red: one of the slow 1%)");
    a.set_ylabel("one page per row");
    a.set_title(f("1 call in 100 is slow, but {} of {} pages are", slow_pages, pages));

    Axes& b = fig.cell(0, 1);
    const Vec n = log_grid(1, 1000);
    for (const auto& [p, c, name] : {std::tuple<double, std::string, const char*>{0.05, ORANGE, "5% slow calls"},
                                     {0.01, RED, "1%"},
                                     {0.001, BLUE, "0.1%"}}) {
        const double share = p;
        b.plot(n, curve(n, [share](double x) { return 1 - std::pow(1 - share, x); }), color(c), lw(2.3), label(name));
    }
    const double at = 1 - std::pow(0.99, 100);
    b.plot({100}, {at}, "o", color(RED), ms(9), zorder(3));
    b.text(113, at - 0.03, f("100 calls:\n{:.0f}% of the pages", 100 * at), fontsize(11), color(RED), bold(),
           va("top"));
    b.set_xscale("log");
    b.set_xlim(1, 1000);
    b.set_ylim(0, 1.03);
    b.set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
    b.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    b.set_xlabel("calls that a page waits for");
    b.set_ylabel("pages with at least one slow call");
    b.set_title("The share of slow pages is $1 - (1 - p)^n$");
    b.legend(loc("upper left"));
    save(fig, "fan_out");
}

// ---------------------------------------------------------------- 12. the k-th of n

void fig_kth() {
    Figure fig(13, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double mu = std::log(10.0), sigma = 0.5;
    const Fn F = [&](double t) { return t <= 0 ? 0.0 : normal_cdf((std::log(t) - mu) / sigma); };
    const Vec t = grid(0, 45);
    const std::vector<std::tuple<int, std::string, std::string>> kinds = {{1, "fastest of 4", GREEN},
                                                                          {2, "2nd of 4 (majority of 5)", BLUE},
                                                                          {0, "one replica alone", GREY},
                                                                          {4, "slowest of 4", RED}};
    for (const auto& [k, name, c] : kinds) {
        const int need = k;
        const Fn G = [&F, need](double x) { return need == 0 ? F(x) : at_least(4, need, F(x)); };
        double lo = 0, hi = 200;  // the p99, by halving
        for (int i = 0; i < 60; ++i) (G((lo + hi) / 2) < 0.99 ? lo : hi) = (lo + hi) / 2;
        a.plot(t, curve(t, G), color(c), lw(2.3), ls(k == 0 ? "--" : "-"), label(f("{}: p99 {:.0f} ms", name, lo)));
        a.plot({lo}, {0.99}, "o", color(c), ms(7), zorder(3));
    }
    a.axhline(0.99, color(GREY), ls(":"), lw(1.2));
    a.set_xlim(0, 45);
    a.set_ylim(0, 1.04);
    a.yformat([](double v) { return f("{:.0f}%", 100 * v); });
    a.set_xlabel("milliseconds (each replica: median 10 ms)");
    a.set_ylabel("share that is done");
    a.set_title("What you wait for decides the tail");
    a.legend(loc("lower right"));

    Axes& b = *ax[1];
    b.set_xlim(-0.12, 2.12);
    b.set_ylim(-0.75, 3.75);
    const std::vector<double> ends = {1.0 / 3, 1.0 / 3 + 0.5, 1.0 / 3 + 0.5 + 1};
    const std::vector<std::string> cs = {GREEN, BLUE, RED};
    const std::vector<std::string> what = {"fastest: 0.33", "second: 0.83", "slowest: 1.83"};
    for (int i = 0; i < 3; ++i) {
        const double y = 2.6 - i;
        b.rect(0, y - 0.2, ends[i], 0.4, fc(i == 0 ? PALE_GREEN : i == 1 ? PALE : PALE_RED), ec(cs[i]), lw(1.6));
        b.text(ends[i] + 0.04, y, what[i], va("center"), fontsize(11), color(cs[i]), bold());
        b.plot({ends[i], ends[i]}, {-0.12, y - 0.2}, color(GREY), ls(":"), lw(1.2));
    }
    double from = 0;
    const std::vector<std::string> phase = {"3 left:\n1/3", "2 left:\n1/2", "1 left:\n1"};
    for (int i = 0; i < 3; ++i) {
        b.arrow({from, -0.12}, {ends[i], -0.12}, color("#1a1a1a"), arrowstyle("<->"), lw(1.3), shrink(0));
        b.text((from + ends[i]) / 2, -0.22, phase[i], ha("center"), va("top"), fontsize(10.5));
        from = ends[i];
    }
    b.set_yticks({});
    b.set_xticks({0, 0.5, 1, 1.5, 2});
    b.set_xlabel("average time, if one wait takes 1 on average");
    b.set_title("Three exponential waits: 1/3, then 1/2, then 1");
    save(fig, "kth");
}

// ---------------------------------------------------------------- 13. mixtures

void fig_mixture() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Fn F = [](double x) { return x < 0.2 ? 0.0 : 0.98 + 0.02 * std::min(1.0, x / 120); };
    const Vec t = grid(0.2, 130);
    a.rect(0, 0.975, 0.9, 0.005, fc(BLUE), ec("none"));
    a.plot(t, curve(t, F), color(BLUE), lw(2.6));
    a.plot({0, 60}, {0.99, 0.99}, color(RED), lw(1.8), ls("--"));
    a.plot({60, 60}, {0.975, 0.99}, color(RED), lw(1.8), ls("--"));
    a.plot({60}, {0.99}, "o", color(RED), ms(9), zorder(3));
    a.text(63, 0.9885, "p99 = 60 s:\nthe middle of the slow 2%", fontsize(11), color(RED), bold(), va("top"));
    a.annotate("98% are done\nafter 0.2 s", {0.9, 0.9785}, {24, 0.9782}, fontsize(10.5), color(BLUE), ha("center"),
               va("center"));
    a.set_xlim(0, 130);
    a.set_ylim(0.975, 1.0012);
    a.yformat([](double v) { return f("{:.1f}%", 100 * v); });
    a.set_xlabel("seconds until a server knows the new setting");
    a.set_ylabel("share that knows it");
    a.set_title("Two kinds of servers in one curve (top 2.5% only)");

    Axes& b = *ax[1];
    Vec w, p99;
    for (double x = 0.0; x <= 0.1001; x += 0.0002) {
        w.push_back(100 * x);
        p99.push_back(x <= 0.01 ? 0.2 : 120 * (1 - 0.01 / x));
    }
    b.plot(w, p99, color(RED), lw(2.5));
    b.axvline(1, color(GREY), ls("--"), lw(1.3));
    b.text(1.25, 4, "1%: the cliff", fontsize(10.5), color(GREY), va("center"));
    b.plot({2}, {60}, "o", color(RED), ms(9), zorder(3));
    b.text(2.35, 58, "2% slow: p99 = 60 s", fontsize(11), color(RED), bold(), va("center"));
    b.text(0.1, 13, "p99 =\n0.2 s", fontsize(10), color(GREEN), bold(), va("center"));
    b.set_xlim(0, 10);
    b.set_ylim(-2, 120);
    b.set_xticks({0, 1, 2, 4, 6, 8, 10});
    b.xformat([](double v) { return f("{:g}%", v); });
    b.set_xlabel("share of slow servers");
    b.set_ylabel("p99 (seconds)");
    b.set_title("The p99 jumps when the slow share passes 1%");
    save(fig, "mixture");
}

// ---------------------------------------------------------------- 14. how the stories are related

void fig_map() {
    Figure fig(13, 5.6);
    Axes& ax = fig.axes();
    ax.set_xlim(0, 130);
    ax.set_ylim(5, 60);
    ax.axis_off();
    const auto node = [&](double x, double y, const std::string& name, const std::string& story,
                          const std::string& face, const std::string& edge) {
        ax.box(x, y, 23, 8.6, "", fc(face), ec(edge), lw(1.6), rounding(1.4));
        ax.text(x, y + 1.7, name, ha("center"), va("center"), fontsize(12), bold());
        ax.text(x, y - 1.9, story, ha("center"), va("center"), fontsize(9.5));
    };
    const auto link = [&](Point from, Point to, const std::string& text, double tx, double ty,
                          const std::string& side = "center") {
        ax.arrow(from, to, color("#444444"), lw(1.6), shrink(0));
        ax.text(tx, ty, text, ha(side), va("center"), fontsize(10), color("#444444"), linespacing(1.15));
    };
    node(16, 34, "Bernoulli", "one yes/no try", "#fff3d6", "#c79a2b");
    node(52, 52, "Binomial", "successes in n tries", PALE, BLUE);
    node(52, 34, "Geometric", "tries until a success", PALE_GREEN, GREEN);
    node(52, 12, "Hypergeometric", "draw, don't put back", PALE, BLUE);
    node(88, 52, "Poisson", "rare events in a window", PALE, BLUE);
    node(88, 34, "Exponential", "time until an event", PALE_GREEN, GREEN);
    node(88, 12, "Normal", "sum of many small parts", PALE_ORANGE, ORANGE);
    node(117, 34, "Slowest, fastest", "of n waits", PALE_GREEN, GREEN);
    node(117, 12, "Lognormal", "product of many factors", PALE_ORANGE, ORANGE);
    link({27.5, 37}, {40.5, 50}, "count the\nsuccesses", 26.5, 46.5);
    link({27.5, 34}, {40.5, 34}, "wait for\nthe first", 34, 37.6);
    link({27.5, 31}, {40.5, 14}, "a fixed group,\nnobody twice", 25, 20);
    link({63.5, 52}, {76.5, 52}, "many tries,\neach rare", 70, 55.8);
    link({63.5, 34}, {76.5, 34}, "tiny steps\nof time", 70, 37.8);
    link({88, 47.7}, {88, 38.3}, "time between\nthe events", 86.5, 43, "right");
    link({58, 47.7}, {80, 16.3}, "many tries:\na bell", 66.5, 25.5, "right");
    link({99.5, 34}, {105.5, 34}, "n of them\nat once", 102.5, 41.6);
    link({99.5, 12}, {105.5, 12}, "multiply,\nnot add", 102.5, 19.6);
    save(fig, "map");
}

}  // namespace

int main() {
    fig_three_views();
    fig_binomial();
    fig_geometric();
    fig_poisson();
    fig_uniform();
    fig_exponential();
    fig_normal();
    fig_lognormal();
    fig_zipf();
    fig_overlap();
    fig_fan_out();
    fig_kth();
    fig_mixture();
    fig_map();
    print("{} figures saved to distributions/images/", saved);
}
