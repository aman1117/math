/// Draw the pictures used in expectation/README.md (saved to expectation/images/). Every number in
/// them is computed here.
///
///     ./run expectation/make_figures
#include <cmath>

#include "common/nd.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"

using namespace lab;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc";

void save(Figure& fig, const std::string& name) { fig.save("expectation/images/" + name + ".svg"); }

/// The two servers of the README: the same mean, a very different spread (milliseconds).
const std::vector<double> A = {98, 100, 102, 100}, B = {40, 160, 60, 140};

/// "-60" with a real minus sign.
std::string signed_number(double x) { return (x < 0 ? "−" : "+") + f("{:g}", std::abs(x)); }

double mean_of(const std::vector<double>& v) { return mean(ArrD::from(v)); }
double sd_of(const std::vector<double>& v) { return stddev(ArrD::from(v)); }

// ---------------------------------------------------------------- 1. expected value = levelling

void fig_expected_value() {
    std::vector<double> ms(10, 1.0);
    ms[3] = ms[7] = 50;
    const double m = mean_of(ms);
    Figure fig(11, 4.2);
    auto ax = fig.subplots(1, 2);
    std::vector<double> n(10);
    for (int i = 0; i < 10; ++i) n[i] = i + 1;
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[k];
        std::vector<std::string> cs;
        for (const double v : ms) cs.push_back(k == 1 ? GREEN : v > 1 ? ORANGE : BLUE);
        a.bar(n, k == 0 ? ms : std::vector<double>(10, m), 0.75, colors(cs));
        a.axhline(m, color(GREEN), ls("--"), lw(1.5));
        a.set_ylim(0, 56);
        a.set_xticks(n);
        a.set_xlabel("request");
        a.set_ylabel("milliseconds");
    }
    ax[0]->text(4, 51.5, "miss: 50 ms", ha("center"), fontsize(10), color(ORANGE));
    ax[0]->text(8, 51.5, "miss: 50 ms", ha("center"), fontsize(10), color(ORANGE));
    ax[0]->text(1.6, 3.2, "hits: 1 ms", fontsize(10), color(BLUE));
    ax[0]->set_title("8 hits and 2 misses: 108 ms in total");
    ax[1]->text(5.5, m + 2, f("the same 108 ms, shared equally: {:.1f} ms each", m), ha("center"), fontsize(11),
                color(GREEN), bold());
    ax[1]->set_title("The expected value levels them out");
    save(fig, "expected_value");
}

// ---------------------------------------------------------------- 2. same mean, different spread

void fig_same_mean() {
    Figure fig(11, 3.6);
    Axes& ax = fig.axes();
    const std::vector<std::pair<std::string, const std::vector<double>*>> rows = {{"server A", &A}, {"server B", &B}};
    for (int r = 0; r < 2; ++r) {
        const auto& v = *rows[r].second;
        const double y = 1 - r, m = mean_of(v), s = sd_of(v);
        ax.rect(m - s, y - 0.3, 2 * s, 0.6, fc(PALE), ec("none"), zorder(1));
        ax.plot({m, m}, {y - 0.38, y + 0.38}, color(GREY), ls("--"), lw(1.3), zorder(2));
        for (std::size_t i = 0; i < v.size(); ++i) {
            const double at = y + (r == 0 && i == 3 ? 0.13 : r == 0 && i == 1 ? -0.13 : 0);
            ax.plot({m, v[i]}, {at, at}, color(ORANGE), lw(1.6), zorder(2.5));
            ax.plot({v[i]}, {at}, "o", color(BLUE), ms(9), zorder(3));
        }
        ax.text(12, y, rows[r].first, va("center"), fontsize(12), bold());
        ax.text(188, y, f("mean {:g} ms\nstandard deviation {:.1f} ms", m, s), va("center"), fontsize(10.5));
    }
    ax.set_xlim(8, 232);
    ax.set_ylim(-0.55, 1.6);
    ax.set_yticks({});
    ax.set_xticks({40, 60, 80, 100, 120, 140, 160});
    ax.set_xlabel("response time of four requests (ms)");
    ax.set_title("The same average, a very different experience", bold());
    save(fig, "same_mean");
}

// ---------------------------------------------------------------- 3. variance is an average square

void fig_squares() {
    const double m = mean_of(B), s = sd_of(B);
    Figure fig(12, 4);
    Axes& ax = fig.axes();
    ax.set_xlim(-8, 372);
    ax.set_ylim(-42, 68);
    ax.set_aspect_equal();
    ax.axis_off();
    double x = 0;
    for (const double v : B) {
        const double d = v - m, side = std::abs(d);
        ax.rect(x, 0, side, side, fc(PALE_ORANGE), ec(ORANGE), lw(1.6));
        ax.text(x + side / 2, side / 2, f("{:,.0f}", d * d), ha("center"), va("center"), fontsize(12), bold());
        ax.text(x + side / 2, -7, f("{:g} − {:g}\n= {} ms", v, m, signed_number(d)), ha("center"), va("top"),
                fontsize(10.5));
        x += side + 14;
    }
    ax.arrow({x - 2, 30}, {x + 34, 30}, color("black"), lw(2), shrink(0));
    ax.text(x + 16, 37, "average area", ha("center"), fontsize(11));
    x += 46;
    ax.rect(x, 0, s, s, fc(PALE), ec(BLUE), lw(2.2));
    ax.text(x + s / 2, s / 2, f("variance\n{:,.0f} ms²", s * s), ha("center"), va("center"), fontsize(12), bold());
    ax.arrow({x, -9}, {x + s, -9}, color(BLUE), arrowstyle("<->"), lw(1.8), shrink(0));
    ax.text(x + s / 2, -15, f("side = √{:,.0f} = {:.0f} ms\nstandard deviation", s * s, s), ha("center"), va("top"),
            fontsize(11), color(BLUE), bold());
    ax.set_title(
        "Server B: each distance becomes a square. The variance is the average area, the standard deviation its side",
        bold(), fontsize(12.5));
    save(fig, "squares");
}

// ---------------------------------------------------------------- 4. the guarantee (Chebyshev)

void fig_guarantee() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    // Left: the budget argument with 100 values and sigma = 10.
    Axes& a = *ax[0];
    a.set_xlim(-300, 10700);
    a.set_ylim(-0.6, 3.2);
    for (int i = 0; i < 25; ++i)
        a.rect(i * 400, 1.6, 400, 0.6, fc(i < 24 ? PALE_ORANGE : "#f7c1c1"), ec(ORANGE), lw(0.8));
    a.rect(0, 0.5, 10000, 0.6, fc(PALE), ec(BLUE), lw(1.4));
    a.text(5000, 0.8, "all 100 squared distances together: 100 × 10² = 10,000", ha("center"), va("center"),
           fontsize(10.5));
    a.text(5000, 2.45, "a value more than 20 away needs MORE than 20² = 400", ha("center"), fontsize(10.5));
    a.text(5000, 1.9, "25 pieces of 400 already use up everything", ha("center"), va("center"), fontsize(10.5),
           bbox("white", "none", 0.25));
    a.text(5000, 0.05, "so fewer than 25 of the 100 values can be that far away", ha("center"), va("center"),
           fontsize(11), color(RED), bold());
    a.set_yticks({});
    a.set_xticks({0, 2000, 4000, 6000, 8000, 10000});
    a.set_title("Why: the squares have a fixed budget (σ = 10)");
    // Right: the promise 1/k^2 against three real shapes.
    Axes& b = *ax[1];
    Generator rng(0);
    const i64 N = 200000;
    std::vector<double> ks, bound;
    for (double k = 1; k <= 5.001; k += 0.05) {
        ks.push_back(k);
        bound.push_back(1 / (k * k));
    }
    b.plot(ks, bound, color(RED), lw(2.6), label("the limit: 1/k²"));
    const std::vector<std::tuple<std::string, std::string, double (*)(Generator&)>> shapes = {
        {"bell curve", BLUE, [](Generator& g) { return g.standard_normal(); }},
        {"waiting times (exponential)", GREEN, [](Generator& g) { return g.standard_exponential(); }},
        {"latencies (lognormal)", ORANGE, [](Generator& g) { return g.lognormal(0, 1); }}};
    for (const auto& [name, c, draw] : shapes) {
        ArrD x({N});
        for (double& v : x) v = draw(rng);
        const double m = mean(x), s = stddev(x);
        std::vector<double> share;
        for (const double k : ks) {
            i64 far = 0;
            for (const double v : x) far += std::abs(v - m) > k * s;
            share.push_back(std::max(static_cast<double>(far) / static_cast<double>(N), 1e-6));
        }
        b.plot(ks, share, color(c), lw(1.8), label(name));
    }
    b.set_yscale("log");
    b.set_ylim(1e-4, 1.5);
    b.set_xlabel("k: distance from the mean in standard deviations");
    b.set_ylabel("share of values farther away");
    b.set_title("The limit holds for every shape");
    b.legend(loc("lower left"));
    save(fig, "guarantee");
}

// ---------------------------------------------------------------- 5. N or N - 1

void fig_n_minus_one() {
    Figure fig(11, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double mu = 100;
    const std::vector<double> sample = {104, 109, 113, 118};
    const double m = mean_of(sample);
    a.set_xlim(94, 124);
    a.set_ylim(-1.4, 2.0);
    a.set_yticks({});
    double to_own = 0, to_true = 0;
    for (std::size_t i = 0; i < sample.size(); ++i) {
        const double y = 1.1 - 0.42 * static_cast<double>(i), v = sample[i];
        a.plot({mu, v}, {y, y}, color("#e3b27a"), lw(5), zorder(1));
        a.plot({m, v}, {y, y}, color(BLUE), lw(2), zorder(2));
        a.plot({v}, {y}, "o", color("black"), ms(7), zorder(3));
        to_own += (v - m) * (v - m);
        to_true += (v - mu) * (v - mu);
    }
    a.plot({m, m}, {-0.5, 1.5}, color(BLUE), ls("--"), lw(1.4));
    a.plot({mu, mu}, {-0.5, 1.5}, color(ORANGE), ls("--"), lw(1.4));
    a.text(m, 1.62, f("mean of this sample: {:g}", m), ha("center"), fontsize(10.5), color(BLUE));
    a.text(mu, 1.62, "true mean: 100", ha("center"), fontsize(10.5), color(ORANGE));
    a.text(109, -0.95, f("squared distances to its own mean: {:g}\nto the true mean: {:g}", to_own, to_true),
           ha("center"), va("center"), fontsize(10.5));
    a.set_title("A sample sits closer to its own mean");
    Axes& b = *ax[1];
    const std::vector<double> sizes = {2, 3, 4, 5, 7, 10, 20, 50};
    std::vector<double> by_n, by_n1;
    Generator rng(0);
    for (const double n : sizes) {
        double ss = 0;
        const int runs = 400000;
        for (int r = 0; r < runs; ++r) ss += var(randn(rng, {static_cast<i64>(n)})) * n;
        by_n.push_back(ss / runs / n);
        by_n1.push_back(ss / runs / (n - 1));
    }
    b.axhline(1, color(GREY), ls(":"), lw(1.5));
    b.plot(sizes, by_n1, "o-", color(GREEN), lw(2), label("divided by N − 1"));
    b.plot(sizes, by_n, "o-", color(RED), lw(2), label("divided by N"));
    b.set_xscale("log");
    b.set_xticks(sizes, {"2", "3", "4", "5", "7", "10", "20", "50"});
    b.set_ylim(0.4, 1.12);
    b.set_xlabel("sample size N");
    b.set_ylabel("average result (the truth is 1)");
    b.set_title("Dividing by N is too small on average");
    b.legend(loc("lower right"));
    save(fig, "n_minus_one");
}

// ---------------------------------------------------------------- 6. pooling

void fig_pooling() {
    Figure fig(12, 3.8);
    auto ax = fig.subplots(1, 3);
    Generator rng(3);
    const i64 minutes = 120;
    int k = 0;
    for (const i64 n : {1, 10, 100}) {
        ArrD total({minutes});
        for (i64 t = 0; t < minutes; ++t)
            for (i64 s = 0; s < n; ++s) total[t] += rng.normal(100, 30) / static_cast<double>(n);
        Axes& a = *ax[k++];
        const double s = 30 / std::sqrt(static_cast<double>(n));
        a.rect(0, 100 - s, static_cast<double>(minutes), 2 * s, fc(PALE), ec("none"), zorder(1));
        a.plot(arange(0, static_cast<double>(minutes)).vec(), total.vec(), color(BLUE), lw(1.4));
        a.set_ylim(0, 200);
        a.set_xlim(0, static_cast<double>(minutes));
        a.set_title(f("{} server{}: ± {:.1f}%", n, n == 1 ? "" : "s", s));
        a.set_xlabel("minute");
        if (k == 1) a.set_ylabel("load in % of the average");
    }
    save(fig, "pooling");
}

// ---------------------------------------------------------------- 7. covariance as signed rectangles

void fig_covariance() {
    const std::vector<double> x = {10, 20, 30, 40}, y = {12, 14, 18, 20};
    const double mx = mean_of(x), my = mean_of(y);
    double c = 0;
    Figure fig(11, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    for (std::size_t i = 0; i < x.size(); ++i) {
        const double dx = x[i] - mx, dy = y[i] - my;
        c += dx * dy / 4;
        a.rect(std::min(mx, x[i]), std::min(my, y[i]), std::abs(dx), std::abs(dy), fc("#cfe8cf"), ec(GREEN), lw(1.2),
               alpha(0.7));
        const bool wide = std::abs(dx) > 10;
        a.text(wide ? (mx + 2 * x[i]) / 3 : (mx + x[i]) / 2, wide ? (my + 2 * y[i]) / 3 : (my + y[i]) / 2,
               f("{:g}", dx * dy), ha("center"), va("center"), fontsize(11), color(GREEN), bold());
    }
    a.plot(x, y, "o", color(BLUE), ms(9), zorder(3));
    a.axvline(mx, color(GREY), ls("--"), lw(1.2));
    a.axhline(my, color(GREY), ls("--"), lw(1.2));
    a.set_xlim(5, 45);
    a.set_ylim(10.5, 21.5);
    a.set_xlabel("requests per second");
    a.set_ylabel("latency (ms)");
    a.set_title(f("All areas count +: covariance {:g}", c));
    Axes& b = *ax[1];
    Generator rng(141);  // independent numbers; with this seed their plus and minus areas are almost equal, as they are
                         // on average
    std::vector<double> u, v;
    for (int i = 0; i < 24; ++i) {
        u.push_back(rng.uniform(9, 41));
        v.push_back(rng.normal(16, 1.9));
    }
    const double mu = mean_of(u), mv = mean_of(v);
    double cov = 0;
    for (std::size_t i = 0; i < u.size(); ++i) {
        const double dx = u[i] - mu, dy = v[i] - mv;
        cov += dx * dy / static_cast<double>(u.size());
        b.rect(std::min(mu, u[i]), std::min(mv, v[i]), std::abs(dx), std::abs(dy),
               fc(dx * dy > 0 ? "#cfe8cf" : "#f7c1c1"), ec("none"), alpha(0.45));
    }
    b.plot(u, v, "o", color(BLUE), ms(6), zorder(3));
    b.axvline(mu, color(GREY), ls("--"), lw(1.2));
    b.axhline(mv, color(GREY), ls("--"), lw(1.2));
    b.set_xlim(5, 45);
    b.set_ylim(10.5, 21.5);
    b.set_xlabel("requests per second");
    b.set_title(f("Green (+) and red (−) cancel: covariance {}", signed_number(round_to(cov, 1))));
    save(fig, "covariance");
}

// ---------------------------------------------------------------- 8. Jensen

void fig_jensen() {
    Figure fig(8.6, 4.8);
    Axes& ax = fig.axes();
    std::vector<double> rho, wait;
    for (double r = 0; r <= 0.925; r += 0.005) {
        rho.push_back(r);
        wait.push_back(1 / (1 - r));
    }
    const auto fn = [](double r) { return 1 / (1 - r); };
    ax.plot(rho, wait, color(BLUE), lw(2.4));
    ax.plot({0.5, 0.9}, {fn(0.5), fn(0.9)}, color(ORANGE), lw(1.8), ls("--"));
    ax.plot({0.5, 0.9}, {fn(0.5), fn(0.9)}, "o", color(BLUE), ms(9), zorder(3));
    const double avg = (fn(0.5) + fn(0.9)) / 2, at = fn(0.7);
    ax.plot({0.7}, {avg}, "o", color(ORANGE), ms(10), zorder(3));
    ax.plot({0.7}, {at}, "o", color(GREEN), ms(10), zorder(3));
    ax.arrow({0.7, at + 0.25}, {0.7, avg - 0.3}, color(RED), arrowstyle("<->"), lw(1.8), shrink(0));
    ax.text(0.68, avg + 0.15, f("average of the times: {:.0f}", avg), ha("right"), fontsize(11), color(ORANGE), bold());
    ax.text(0.715, at - 0.35, f("time at the average load: {:.1f}", at), ha("left"), va("top"), fontsize(11),
            color(GREEN), bold());
    ax.text(0.5, fn(0.5) - 0.35, "half of the time:\nload 50%", ha("center"), va("top"), fontsize(10));
    ax.text(0.885, fn(0.9) + 0.55, "half of the time:\nload 90%", ha("right"), va("center"), fontsize(10));
    ax.set_xlim(0, 1);
    ax.set_ylim(0, 12.5);
    ax.set_xlabel("load of the server (1 = completely busy)");
    ax.set_ylabel("response time (1 = empty server)");
    ax.set_title("On a curve that bends upward, the average lies above the curve", bold());
    save(fig, "jensen");
}

// ---------------------------------------------------------------- 9. two groups

void fig_two_groups() {
    Figure fig(9.5, 4);
    Axes& ax = fig.axes();
    Generator rng(0);
    std::vector<double> reads, writes, all;
    for (int i = 0; i < 9000; ++i) {
        reads.push_back(rng.normal(10, 2));
        all.push_back(reads.back());
    }
    for (int i = 0; i < 1000; ++i) {
        writes.push_back(rng.normal(60, 5));
        all.push_back(writes.back());
    }
    std::vector<double> edges;
    for (double e = 0; e <= 80; e += 1) edges.push_back(e);
    ax.hist(reads, edges, color(BLUE), label("90% reads: 10 ± 2 ms"));
    ax.hist(writes, edges, color(ORANGE), label("10% writes: 60 ± 5 ms"));
    const double m = mean_of(all), s = sd_of(all);
    ax.axvline(m, color(GREEN), ls("--"), lw(2), label(f("everything: {:.0f} ± {:.0f} ms", m, s)));
    ax.rect(m - s, 0, 2 * s, 130, fc("#cfe8cf"), ec("none"), alpha(0.8), zorder(0.5));
    ax.set_xlabel("response time (ms)");
    ax.set_ylabel("requests");
    ax.set_title("Most of the spread comes from the distance between the two groups", bold());
    ax.legend(loc("upper right"));
    save(fig, "two_groups");
}

}  // namespace

int main() {
    fig_expected_value();
    fig_same_mean();
    fig_squares();
    fig_guarantee();
    fig_n_minus_one();
    fig_pooling();
    fig_covariance();
    fig_jensen();
    fig_two_groups();
    print("9 figures saved to expectation/images/");
}
