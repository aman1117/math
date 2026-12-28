/// Draw the pictures used in stochastic/README.md (saved to stochastic/images/). Every curve is computed or
/// simulated here.
///
///     ./run stochastic/make_figures
#include <cmath>

#include "common/plot.hpp"
#include "stochastic/processes.hpp"

using namespace stochastic;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", PURPLE = "#7b4fa3",
                  GREY = "#777777", PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf",
                  PALE_RED = "#f7c1c1";

void save(Figure& fig, const std::string& name) { fig.save("stochastic/images/" + name + ".svg"); }

std::vector<double> range(double from, double to, double step) {
    std::vector<double> x;
    for (int i = 0; from + i * step <= to + 1e-9; ++i) x.push_back(from + i * step);
    return x;
}
template <class F>
std::vector<double> map_to(const std::vector<double>& x, F fn) {
    std::vector<double> y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}

// ---------------------------------------------------------------- 1. arrivals

void fig_arrivals() {
    Figure fig(13, 5);
    fig.grid(1, 5);
    Axes& a = fig.cell(0, 0, 1, 3);
    Random rng(95);  // a minute with exactly 12 + 18 requests, so that the picture shows the average case
    const auto row = [&](double y, const std::vector<double>& t, const std::string& c, const std::string& name) {
        a.plot({0, 60}, {y, y}, color("#cccccc"), lw(1), zorder(1));
        a.plot(t, std::vector<double>(t.size(), y), "o", color(c), ms(6), zorder(3));
        a.text(-1.5, y, name, ha("right"), va("center"), fontsize(10.5));
    };
    std::vector<double> random, even;
    for (int i = 0; i < 30; ++i) {
        random.push_back(rng.uniform(0, 60));
        even.push_back(2 * (i + rng.uniform(0.15, 0.85)));
    }
    a.text(-17, 7.55, "Which row is random?", fontsize(11.5), bold());
    row(6.9, random, BLUE, "30 requests");
    row(6.1, even, BLUE, "30 requests");
    a.text(-17, 4.95, "Merge: the rates add up", fontsize(11.5), bold());
    const std::vector<double> first = arrivals(rng, 12 / 60.0, 60), second = arrivals(rng, 18 / 60.0, 60);
    row(4.3, first, BLUE, "12 per minute");
    row(3.5, second, ORANGE, "18 per minute");
    row(2.7, first, BLUE, "together: 30");
    row(2.7, second, ORANGE, "");
    a.text(-17, 1.55, "Split by a coin: each part is random again", fontsize(11.5), bold());
    std::vector<double> all = first;
    all.insert(all.end(), second.begin(), second.end());
    std::sort(all.begin(), all.end());
    const auto parts = deal_out(rng, all, 2);
    row(0.9, parts[0], GREEN, "server 1");
    row(0.1, parts[1], PURPLE, "server 2");
    a.set_xlim(-17.5, 61);
    a.set_ylim(-0.4, 8.1);
    a.set_yticks({});
    a.set_xticks({0, 15, 30, 45, 60});
    a.spines("left", false);
    a.set_xlabel("seconds");
    Axes& b = fig.cell(0, 3, 1, 2);
    std::vector<double> queries;
    for (int i = 0; i < 20000; ++i) queries.push_back(1 + static_cast<double>(arrivals(rng, 2000, 0.2).size()));
    std::vector<double> edges, k, chance;
    for (double e = 320.5; e <= 481; e += 5) edges.push_back(e);
    for (double n = 321; n <= 481; ++n) {
        const double later = n - 1;  // reads after the first one
        k.push_back(n);
        chance.push_back(std::exp(later * std::log(400.0) - 400 - log_factorial(later)));
    }
    b.hist(queries, edges, density(), color("#a9c4ee"), ec("white"), lw(0.5), label("20,000 simulated expiries"));
    b.plot(k, chance, color(ORANGE), lw(2.2), label("Poisson distribution"));
    b.axvline(401, color(GREY), ls("--"), lw(1.3));
    b.text(404, 0.0225, f("{:.0f} ± {:.0f}", average(queries), std_dev(queries)), fontsize(11), bold());
    b.set_ylim(0, 0.0285);
    b.set_yticks({});
    b.spines("left", false);
    b.set_xlabel("equal queries per expiry (2,000 reads per second, 0.2 s)");
    b.set_title("How many queries does the database get?");
    b.legend(loc("upper right"));
    save(fig, "arrivals");
}

// ---------------------------------------------------------------- 2. chunks and buses

void fig_chunks() {
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> size = {2, 2, 2, 10};
    double x = 0;
    for (const double s : size) {
        a.rect(x, 0, s, s, fc(PALE), ec(BLUE), lw(1.6));
        a.text(x + s / 2, s == 10 ? 3.0 : s / 2, f("{:g}", s * s), ha("center"), va("center"),
               fontsize(s == 10 ? 15 : 11), bold());
        x += s;
    }
    const double inside = seen_from_inside(size);
    a.plot({0, 16}, {inside, inside}, color(ORANGE), lw(2.4), ls("--"), zorder(4));
    a.text(0.1, inside + 0.35, f("seen from inside: {:g} KB", inside), color(ORANGE), fontsize(11), bold());
    a.plot({0, 16}, {4, 4}, color(GREY), lw(1.6), ls(":"), zorder(4));
    a.text(0.1, 4.3, "average chunk: 4 KB", color("#555555"), fontsize(11));
    Random rng(111);
    std::vector<double> bytes;
    for (int i = 0; i < 24; ++i) bytes.push_back(rng.uniform(0, 16));
    a.plot(bytes, std::vector<double>(bytes.size(), 0), "o", color(RED), ms(5), zorder(5), no_clip());
    a.set_xlim(-0.2, 16.4);
    a.set_ylim(0, 10.6);
    a.set_xticks({0, 2, 4, 6, 16});
    a.set_yticks({0, 2, 4, 7, 10});
    a.set_xlabel("place in the file (KB); red: random bytes");
    a.set_ylabel("size of the chunk around it (KB)");
    a.set_title("The area of a square = size × size");
    Axes& b = *ax[1];
    std::vector<double> gaps, landed;
    for (int i = 0; i < 200000; ++i) gaps.push_back(rng.expovariate(0.1));
    for (int i = 0; i < 200000; ++i)
        landed.push_back(rng.expovariate(0.1) +
                         rng.expovariate(0.1));  // time since the last bus + time to the next one
    const std::vector<double> t = range(0, 70, 0.5), edges = range(0, 70, 2.5);
    b.hist(gaps, edges, density(), color("#a9c4ee"), ec("white"), lw(0.5), alpha(0.75));
    b.hist(landed, edges, density(), color("#f4b77a"), ec("white"), lw(0.5), alpha(0.65));
    b.plot(t, map_to(t, [](double v) { return std::exp(-v / 10) / 10; }), color(BLUE), lw(2.4),
           label(f("all gaps: {:.0f} min on average", average(gaps))));
    b.plot(t, map_to(t, [](double v) { return v * std::exp(-v / 10) / 100; }), color(ORANGE), lw(2.4),
           label(f("the gap you land in: {:.0f} min", average(landed))));
    b.set_xlim(0, 70);
    b.set_ylim(0, 0.102);
    b.set_yticks({});
    b.spines("left", false);
    b.set_xlabel("length of the gap (minutes)");
    b.set_title("Buses at random moments, one per 10 minutes");
    b.legend(loc("upper right"), fontsize(10.5));
    save(fig, "chunks");
}

// ---------------------------------------------------------------- 3. TTL cycles

void fig_ttl_cycles() {
    Figure fig(13, 4.4);
    fig.grid(1, 9);
    Axes& a = fig.cell(0, 0, 1, 5);
    const std::vector<double> asked = {0, 1, 2, 4, 7, 9, 11, 14};
    double fresh_until = -1;
    for (const double t : asked) {
        const bool hit = t < fresh_until;
        if (!hit) {
            fresh_until = t + 5;
            const double end = std::min(fresh_until, 17.0);
            a.rect(t, 1.55, end - t, 0.7, fc(PALE_GREEN), ec(GREEN), lw(1.2), zorder(1));
        }
        a.plot({t, t}, {1.1, 2.6}, color(hit ? GREEN : RED), lw(1.6), zorder(2));
        a.plot({t}, {2.6}, "o", color(hit ? GREEN : RED), ms(9), zorder(3));
        a.text(t, 2.95, hit ? "hit" : "miss", ha("center"), fontsize(10.5), color(hit ? GREEN : RED),
               hit ? va("baseline") : bold());
    }
    a.text(2.5, 1.9, "fresh for 5 s", ha("center"), va("center"), fontsize(10), bbox(PALE_GREEN, "none", 0.15),
           zorder(4));
    const auto cycle = [&](double from, double to, const std::string& s) {
        a.arrow({from, 0.75}, {to, 0.75}, arrowstyle("<->"), color(BLUE), lw(1.6), shrink(0));
        a.text((from + to) / 2, 0.42, s, ha("center"), va("top"), fontsize(10.5), color(BLUE));
    };
    cycle(0, 7, "cycle 1: 7 s, 4 requests, 3 hits");
    cycle(7, 14, "cycle 2: 7 s, 3 requests, 2 hits");
    a.set_xlim(-0.7, 17);
    a.set_ylim(-0.3, 3.5);
    a.set_yticks({});
    a.spines("left", false);
    a.set_xticks({0, 1, 2, 4, 7, 9, 11, 14});
    a.set_xlabel("time of the request (s)");
    a.set_title("From miss to miss: 5 of 7 requests are hits");
    Axes& b = fig.cell(0, 5, 1, 4);
    std::vector<double> x;
    for (double e = -2; e <= 3.001; e += 0.05) x.push_back(std::pow(10, e));
    b.plot(x, map_to(x, [](double v) { return 100 * v / (1 + v); }), color(BLUE), lw(2.4), label("x / (1 + x)"),
           zorder(2));
    Random rng(2);
    const std::vector<std::pair<double, double>> cases = {{0.004, 5}, {2, 0.05}, {0.01, 30}, {0.05, 20}, {0.5, 5},
                                                          {20, 0.3},  {1, 10},   {0.1, 300}, {5, 20},    {3, 100}};
    std::vector<double> at, measured;
    for (const auto& [rate, ttl] : cases) {
        at.push_back(rate * ttl);
        measured.push_back(100 * ttl_cache(arrivals(rng, rate, 200000 / rate), ttl).hit_ratio());
    }
    b.plot(at, measured, "o", color(ORANGE), ms(8), zorder(3), label("10 simulated caches"));
    for (const auto& [v, s] : {std::pair<double, std::string>{1, "1 → 50%"}, {10, "10 → 91%"}})
        b.text(v * 1.35, 100 * v / (1 + v) - 5.5, s, fontsize(10.5), va("top"));
    b.set_xscale("log");
    b.set_xticks({0.01, 0.1, 1, 10, 100, 1000}, {"0.01", "0.1", "1", "10", "100", "1,000"});
    b.set_ylim(0, 106);
    b.yformat([](double v) { return f("{:.0f}%", v); });
    b.set_xlabel("requests per TTL: x = rate × TTL");
    b.set_title("The hit ratio");
    b.grid(true, "y");
    b.legend(loc("upper left"));
    save(fig, "ttl_cycles");
}

// ---------------------------------------------------------------- 4. a full cache

void fig_lru() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> popularity = {0.4, 0.3, 0.2, 0.1}, T = range(0, 8, 0.05);
    const std::vector<std::string> shade = {"#0b3d91", "#2f6fd0", "#5b8fdc", "#86aee6"};
    a.plot(T, map_to(T, [&](double t) { return different_keys(popularity, t); }), color(GREEN), lw(2.8));
    a.axhline(2, color(RED), ls("--"), lw(1.5));
    a.text(0.15, 2.07, "room of the cache: 2 keys", color(RED), fontsize(10.5));
    a.plot({3, 3}, {0, 2}, color(GREY), ls(":"), lw(1.5));
    a.plot({3}, {different_keys(popularity, 3)}, "o", color(GREEN), ms(9), zorder(4));
    a.text(0.2, 2.98, "sum of the four:\nhow many different keys\nare asked for", color(GREEN), fontsize(10.5), bold(),
           va("top"));
    const std::vector<double> label_at = {1.04, 0.91, 0.78, 0.55};  // apart from each other
    for (std::size_t i = 0; i < 4; ++i) {
        const double p = popularity[i];
        a.plot(T, map_to(T, [&](double t) { return 1 - std::exp(-p * t); }), color(shade[i]), lw(1.9));
        a.plot({3}, {1 - std::exp(-3 * p)}, "o", color(shade[i]), ms(6), zorder(4));
        a.text(8.1, label_at[i], f("{:.0f}%", 100 * p), color(shade[i]), fontsize(10.5), va("center"), no_clip());
    }
    a.set_xlim(0, 8);
    a.set_ylim(0, 3.3);
    a.set_xticks({0, 1, 2, 3, 4, 5, 6, 7, 8});
    a.set_xlabel("T: time, measured in requests");
    a.set_ylabel("chance to be asked for");
    a.set_title("Four keys: at T = 3 the sum is 2");
    Axes& b = *ax[1];
    std::vector<double> zipf, upto;
    double sum = 0;
    for (int r = 1; r <= 1000; ++r) {
        zipf.push_back(std::pow(r, -0.9));
        sum += zipf.back();
    }
    for (double& p : zipf) {
        p /= sum;
        upto.push_back((upto.empty() ? 0 : upto.back()) + p);
    }
    Random rng(3);
    std::vector<int> asked;
    for (int i = 0; i < 150000; ++i)
        asked.push_back(static_cast<int>(
            std::min<std::ptrdiff_t>(std::upper_bound(upto.begin(), upto.end(), rng.random()) - upto.begin(), 999)));
    std::vector<double> room = range(5, 995, 10), dots = {10, 30, 60, 100, 200, 300, 450, 600, 800}, simulated;
    for (const double c : dots)
        simulated.push_back(100 * lru_cache(asked, static_cast<std::size_t>(c), 20000).hit_ratio());
    b.plot(room, map_to(room, [&](double c) { return 100 * che_hit_ratio(zipf, c); }), color(BLUE), lw(2.4),
           label("Che's formula"));
    b.plot(dots, simulated, "o", color(ORANGE), ms(8), zorder(3), label("simulated LRU cache"));
    b.set_xlim(0, 1000);
    b.set_ylim(0, 103);
    b.yformat([](double v) { return f("{:.0f}%", v); });
    b.set_xticks({0, 200, 400, 600, 800, 1000}, {"0", "200", "400", "600", "800", "1,000"});
    b.set_xlabel("room of the cache (keys)");
    b.set_ylabel("hit ratio");
    b.set_title("1,000 keys with Zipf popularity");
    b.grid(true, "y");
    b.legend(loc("lower right"));
    save(fig, "lru");
}

// ---------------------------------------------------------------- 5. an alert at night

void fig_alert() {
    const int steps = 6000;
    Random rng(11898);  // the same night as ./run stochastic/flapping
    QueueWalk queue{1, 200, 100};
    Alert one{101, 100}, two{110, 100};
    std::vector<double> x, length;
    std::vector<std::pair<double, double>> on_one, on_two;
    for (int i = 0; i < steps; ++i) {
        const int now = queue.step(rng);
        const bool was_one = one.on, was_two = two.on;
        one.see(now);
        two.see(now);
        const auto change = [&](bool was, bool is, std::vector<std::pair<double, double>>& on) {
            if (is && !was) on.push_back({i, steps});
            if (!is && was) on.back().second = i;
        };
        change(was_one, one.on, on_one);
        change(was_two, two.on, on_two);
        x.push_back(i);
        length.push_back(now);
    }
    Figure fig(13, 5);
    auto ax = fig.subplots(2, 1, {{}, {3, 1.15}});
    Axes& a = *ax[0];
    a.plot(x, length, color(BLUE), lw(1.1), zorder(3));
    a.axhline(100, color(GREY), lw(1.4));
    a.axhline(110, color(ORANGE), lw(1.4), ls("--"));
    a.text(steps + 40, 99, "100: off", va("center"), fontsize(10.5), color("#555555"), no_clip());
    a.text(steps + 40, 111, "110: on", va("center"), fontsize(10.5), color(ORANGE), no_clip());
    a.set_xlim(0, steps);
    a.set_xticks({});
    a.set_ylabel("requests in the queue");
    a.set_title("One night: up and down by one, 6,000 times", bold());
    Axes& b = *ax[1];
    for (const auto& [from, to] : on_one) b.rect(from, 1.1, std::max(to - from, 6.0), 0.8, fc(RED), ec("none"));
    for (const auto& [from, to] : on_two) b.rect(from, 0, std::max(to - from, 6.0), 0.8, fc(ORANGE), ec("none"));
    b.text(-60, 1.5, "one limit", ha("right"), va("center"), fontsize(10.5), no_clip());
    b.text(-60, 0.4, "two limits", ha("right"), va("center"), fontsize(10.5), no_clip());
    b.text(steps + 40, 1.5, f("on {} times", one.fired), va("center"), fontsize(10.5), color(RED), bold(), no_clip());
    b.text(steps + 40, 0.4, f("on {} times", two.fired), va("center"), fontsize(10.5), color(ORANGE), bold(),
           no_clip());
    b.set_xlim(0, steps);
    b.set_ylim(-0.2, 2.1);
    b.set_yticks({});
    b.spines("left", false);
    b.set_xticks({0, 1000, 2000, 3000, 4000, 5000, 6000}, {"0", "1,000", "2,000", "3,000", "4,000", "5,000", "6,000"});
    b.set_xlabel("arrivals and departures");
    save(fig, "alert");
}

// ---------------------------------------------------------------- 6. walks

void fig_walks() {
    Figure fig(13, 4.8);
    auto ax = fig.subplots(1, 2, {{}, {}, 0.24});
    const auto walk = [](Random& rng, int steps, int every, double up) {
        std::vector<double> at = {0};
        int now = 0;
        for (int i = 1; i <= steps; ++i) {
            now += rng.random() < up ? 1 : -1;
            if (i % every == 0) at.push_back(now);
        }
        return at;
    };
    const std::vector<std::string> cs = {BLUE, ORANGE, GREEN, RED, PURPLE, "#8c6d31", "#17a2b8", "#e377c2"};
    Axes& a = *ax[0];
    const std::vector<double> n = range(0, 10000, 50);
    const auto band = [&](double k) { return map_to(n, [&](double v) { return k * std::sqrt(v); }); };
    a.fill_between(n, band(-2), band(2), fc("#eeeeee"), ec("none"), zorder(0.5));
    a.fill_between(n, band(-1), band(1), fc("#d5d5d5"), ec("none"), zorder(0.6));
    Random rng(6);
    for (int k = 0; k < 8; ++k) a.plot(n, walk(rng, 10000, 50, 0.5), color(cs[static_cast<std::size_t>(k)]), lw(1.3));
    for (const auto& [y, s] :
         {std::pair<double, std::string>{100, "+√n"}, {200, "+2√n"}, {-100, "−√n"}, {-200, "−2√n"}})
        a.text(10120, y, s, va("center"), fontsize(10.5), color("#444444"), no_clip());
    a.set_xlim(0, 10000);
    a.set_ylim(-240, 240);
    a.set_xticks({0, 2500, 5000, 7500, 10000}, {"0", "2,500", "5,000", "7,500", "10,000"});
    a.set_xlabel("steps n");
    a.set_ylabel("distance from the start");
    a.set_title("No drift: eight fair walks");
    Axes& b = *ax[1];
    const std::vector<double> m = range(0, 1000, 5);
    const auto drift = [&](double k) { return map_to(m, [&](double v) { return 0.1 * v + k * std::sqrt(v); }); };
    b.fill_between(m, drift(-2), drift(2), fc("#eeeeee"), ec("none"), zorder(0.5));
    b.fill_between(m, drift(-1), drift(1), fc("#d5d5d5"), ec("none"), zorder(0.6));
    b.plot(m, drift(0), color("#444444"), lw(1.8), ls("--"), label("drift: 0.1 · n"));
    Random other(5);
    for (int k = 0; k < 3; ++k) b.plot(m, walk(other, 1000, 5, 0.55), color(cs[static_cast<std::size_t>(k)]), lw(1.5));
    b.axvline(100, color(GREY), ls(":"), lw(1.5));
    b.text(112, 150, "n = 100: drift and\nnoise are equal, 10 = √100", fontsize(10.5), va("top"));
    b.axhline(0, color("#bbbbbb"), lw(1));
    b.set_xlim(0, 1000);
    b.set_ylim(-35, 172);
    b.set_xticks({0, 200, 400, 600, 800, 1000}, {"0", "200", "400", "600", "800", "1,000"});
    b.set_xlabel("steps n");
    b.set_title("A small drift: up in 55% of the steps");
    b.legend(loc("lower right"));
    save(fig, "walks");
}

// ---------------------------------------------------------------- 7. forgetting the start

void fig_forget() {
    Figure fig(13.5, 4.4);
    fig.grid(1, 13);
    Axes& a = fig.cell(0, 0, 1, 4);
    a.set_xlim(-0.4, 6.4);
    a.set_ylim(-0.6, 4.6);
    a.set_aspect_equal();
    a.axis_off();
    a.circle(1, 2, 1.05, fc(PALE_GREEN), ec(GREEN), lw(1.8));
    a.circle(5, 2, 1.05, fc(PALE_ORANGE), ec(ORANGE), lw(1.8));
    a.text(1, 2.15, "fast", ha("center"), va("center"), fontsize(13), bold());
    a.text(5, 2.15, "slow", ha("center"), va("center"), fontsize(13), bold());
    a.text(1, 1.6, "stays: 0.9", ha("center"), va("center"), fontsize(10));
    a.text(5, 1.6, "stays: 0.7", ha("center"), va("center"), fontsize(10));
    a.arrow({1.75, 2.75}, {4.25, 2.75}, color(ORANGE), lw(2), curve(-0.3), shrink(2));
    a.arrow({4.25, 1.25}, {1.75, 1.25}, color(GREEN), lw(2), curve(-0.3), shrink(2));
    a.text(3, 3.4, "0.1", ha("center"), fontsize(12), color(ORANGE), bold());
    a.text(3, 0.6, "0.3", ha("center"), va("top"), fontsize(12), color(GREEN), bold());
    a.set_title("Chances per second");
    Axes& b = fig.cell(0, 4, 1, 4);
    const Table table = {{0.9, 0.1}, {0.3, 0.7}};
    std::vector<double> s, from_fast, from_slow;
    std::vector<double> x = {1, 0}, y = {0, 1};
    for (int k = 0; k <= 12; ++k) {
        s.push_back(k);
        from_fast.push_back(1000 * x[0]);
        from_slow.push_back(1000 * y[0]);
        x = next_shares(x, table);
        y = next_shares(y, table);
    }
    b.axhline(750, color(GREY), ls("--"), lw(1.4));
    b.plot(s, from_fast, "o-", color(GREEN), lw(2), ms(5.5));
    b.plot(s, from_slow, "o-", color(ORANGE), lw(2), ms(5.5));
    b.text(1.2, 935, "all start fast", fontsize(10.5), color(GREEN));
    b.text(2.4, 400, "all start slow", fontsize(10.5), color(ORANGE));
    b.text(12, 715, "750", ha("right"), va("top"), fontsize(10.5), color("#444444"));
    b.set_ylim(0, 1050);
    b.set_xticks({0, 2, 4, 6, 8, 10, 12});
    b.yformat([](double v) { return f("{:,.0f}", v); });
    b.set_xlabel("seconds");
    b.set_title("Fast servers, of 1,000");
    Axes& c = fig.cell(0, 8, 1, 5);
    std::vector<double> t;
    for (double e = 0; e <= 3.17; e += 0.04) t.push_back(std::round(std::pow(10, e) * 50) / 50);
    for (const auto& [load, col, name] :
         {std::tuple<double, std::string, std::string>{0.5, BLUE, "50% load"}, {0.9, RED, "90% load"}}) {
        const double normal = load / (1 - load);
        const std::vector<double> mean = mean_inside(load, 0, t);
        c.plot(t, map_to(mean, [&](double v) { return 100 * v / normal; }), color(col), lw(2.4));
        c.text(load == 0.5 ? 1.0 : 72, load == 0.5 ? 79 : 45, name, color(col), fontsize(11), bold());
        const double at = load == 0.5 ? 10.25 : 274.7;
        c.plot({at, at}, {0, 90}, color(col), ls(":"), lw(1.4));
        c.plot({at}, {90}, "o", color(col), ms(7), zorder(4));
        c.text(at * 1.09, 4, load == 0.5 ? "10" : "275", color(col), fontsize(11), bold());
    }
    c.axhline(90, color(GREY), ls("--"), lw(1.2));
    c.set_xscale("log");
    c.set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
    c.set_ylim(0, 105);
    c.yformat([](double v) { return f("{:.0f}%", v); });
    c.set_xlabel("service times since the start");
    c.set_title("Average queue, in % of its normal length");
    save(fig, "forget");
}

// ---------------------------------------------------------------- 8. dead keys in balance

void fig_balance() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.fill_between(std::vector<double>{0, 125}, std::vector<double>{0, 5}, std::vector<double>{5, 5}, fc(PALE_RED),
                   ec("none"), alpha(0.7), zorder(0.5));
    a.fill_between(std::vector<double>{125, 300}, std::vector<double>{5, 5}, std::vector<double>{5, 12}, fc(PALE),
                   ec("none"), alpha(0.8), zorder(0.5));
    a.plot({0, 300}, {5, 5}, color(RED), lw(2.4));
    a.plot({0, 300}, {0, 12}, color(BLUE), lw(2.4));
    a.text(297, 4.55, "in: 5 keys die per second", ha("right"), va("top"), fontsize(10.5), color(RED));
    a.text(205, 9.4, "out: 200 looks\nper second", ha("right"), va("bottom"), fontsize(10.5), color(BLUE));
    a.plot({125}, {5}, "o", color("black"), ms(9), zorder(5));
    a.plot({125, 125}, {0, 5}, color(GREY), ls(":"), lw(1.5));
    a.arrow({12, 1.0}, {112, 1.0}, color(RED), lw(2.2), shrink(0));
    a.arrow({290, 1.0}, {138, 1.0}, color(BLUE), lw(2.2), shrink(0));
    a.text(80, 1.35, "grows", ha("center"), fontsize(10.5), color(RED));
    a.text(215, 1.35, "falls", ha("center"), fontsize(10.5), color(BLUE));
    a.set_xlim(0, 300);
    a.set_ylim(0, 12.4);
    a.set_xticks({0, 50, 100, 125, 200, 250, 300});
    a.set_xlabel("dead keys in memory");
    a.set_ylabel("keys per second");
    a.set_title("Flow in and flow out");
    Axes& b = *ax[1];
    Random rng(6);
    const std::vector<double> t = range(0, 250, 1);
    for (const auto& [start, col] : {std::pair<int, std::string>{0, RED}, {500, BLUE}}) {
        std::vector<double> dead;
        int now = start;
        for (std::size_t k = 0; k < t.size(); ++k) {
            dead.push_back(now);
            int deleted = 0;
            for (int look = 0; look < 200; ++look) deleted += rng.below(5000) < now - deleted;
            now += 5 - deleted;
        }
        b.plot(t, dead, color(col), lw(1.3), alpha(0.8));
        b.plot(t, map_to(t, [s = start](double v) { return 125 + (s - 125) * std::pow(0.96, v); }), color(col), lw(1.8),
               ls("--"));
    }
    b.axhline(125, color(GREY), lw(1.2));
    b.text(248, 140, "125", ha("right"), fontsize(11), bold());
    b.text(22, 330, "starts with 500 dead keys", fontsize(10.5), color(BLUE));
    b.text(38, 60, "starts with none", fontsize(10.5), color(RED));
    b.set_xlim(0, 250);
    b.set_ylim(0, 520);
    b.set_xlabel("seconds");
    b.set_ylabel("dead keys in memory");
    b.set_title("Every start leads to the same level");
    save(fig, "balance");
}

// ---------------------------------------------------------------- 9. a random surfer

void fig_surfer() {
    const std::vector<std::vector<int>> links = {{1, 2}, {2}, {0}, {2}};
    const Table table = surfer(links);
    const std::vector<double> rank = steady_state(table);
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<Point> at = {{0.9, 0.9}, {2.9, 3.6}, {4.9, 0.9}, {7.2, 2.9}};
    const std::vector<std::string> fill = {PALE, PALE_GREEN, PALE_ORANGE, "#e6e6e6"},
                                   edge = {BLUE, GREEN, ORANGE, GREY};
    std::vector<double> radius;
    for (const double r : rank) radius.push_back(1.45 * std::sqrt(r));  // the area shows the share
    const auto link = [&](std::size_t i, std::size_t j, double bend, double side) {
        const double dx = at[j].first - at[i].first, dy = at[j].second - at[i].second, d = std::hypot(dx, dy);
        const double nx = -dy / d * side, ny = dx / d * side;  // move the two arrows between A and C apart
        const double r = std::sqrt(std::max(0.01, radius[i] * radius[i] - side * side)) + 0.06,
                     q = std::sqrt(std::max(0.01, radius[j] * radius[j] - side * side)) + 0.09;
        a.arrow({at[i].first + dx / d * r + nx, at[i].second + dy / d * r + ny},
                {at[j].first - dx / d * q + nx, at[j].second - dy / d * q + ny}, color("#444444"), lw(1.9), curve(bend),
                shrink(0));
    };
    link(0, 1, 0, 0);
    link(0, 2, 0, -0.32);
    link(1, 2, 0, 0);
    link(2, 0, 0, -0.32);
    link(3, 2, 0, 0);
    for (std::size_t i = 0; i < 4; ++i) {
        a.circle(at[i].first, at[i].second, radius[i], fc(fill[i]), ec(edge[i]), lw(1.8), zorder(3));
        const bool small = radius[i] < 0.5;
        a.text(at[i].first, at[i].second + (small ? 0 : 0.17), std::string(1, static_cast<char>('A' + i)), ha("center"),
               va("center"), fontsize(small ? 11 : 14), bold(), zorder(4));
        a.text(at[i].first, at[i].second + (small ? radius[i] + 0.12 : -0.3), f("{:.0f}%", 100 * rank[i]), ha("center"),
               small ? va("bottom") : va("center"), fontsize(11), zorder(4));
    }
    a.set_xlim(-0.2, 8);
    a.set_ylim(-0.2, 4.7);
    a.set_aspect_equal();
    a.axis_off();
    a.set_title("Share of the time on each page");
    Axes& b = *ax[1];
    std::vector<double> n = range(0, 25, 1);
    for (const std::size_t s : {0, 2, 3}) {  // B and D both link only to C, so a start on B looks like one on D
        std::vector<double> share(4, 0), on_c;
        share[s] = 1;
        for (std::size_t k = 0; k < n.size(); ++k) {
            on_c.push_back(100 * share[2]);
            share = next_shares(share, table);
        }
        b.plot(n, on_c, "o-", color(edge[s]), lw(1.7), ms(4), label(f("start on {}", static_cast<char>('A' + s))));
    }
    b.axhline(100 * rank[2], color("#444444"), ls("--"), lw(1.3));
    b.text(25, 100 * rank[2] + 4, f("{:.0f}%", 100 * rank[2]), ha("right"), fontsize(11), bold());
    b.set_ylim(0, 102);
    b.set_xlim(0, 25);
    b.yformat([](double v) { return f("{:.0f}%", v); });
    b.set_xlabel("clicks");
    b.set_title("Chance to be on page C");
    b.legend(loc("upper right"));
    save(fig, "surfer");
}

// ---------------------------------------------------------------- 10. a rumour

void fig_rumour() {
    Figure fig(12.5, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Random rng(1);
    for (int k = 0; k < 20; ++k) {
        const std::vector<int> count = rumour(rng, 1000);
        a.plot(range(0, static_cast<double>(count.size()) - 1, 1), count, color(BLUE), lw(1.2), alpha(0.55));
    }
    a.axhline(1000, color(GREY), ls("--"), lw(1.2));
    a.text(4.7, 560, "doubles in\neach round", ha("center"), fontsize(10.5), color(GREEN));
    a.arrow({5.2, 530}, {7.2, 170}, color(GREEN), lw(1.5));
    a.text(16.6, 560, "each round misses\n37% of the rest", ha("center"), fontsize(10.5), color(ORANGE));
    a.arrow({16.4, 670}, {14.2, 930}, color(ORANGE), lw(1.5));
    a.set_xlim(0, 22);
    a.set_ylim(0, 1060);
    a.yformat([](double v) { return f("{:,.0f}", v); });
    a.set_xlabel("round");
    a.set_ylabel("servers that know it");
    a.set_title("20 rumours in a cluster of 1,000");
    Axes& b = *ax[1];
    const std::vector<double> size = {10, 30, 100, 300, 1000, 3000, 10000, 30000, 100000};
    std::vector<double> rounds;
    for (const double n : size) {
        const int runs = n > 5000 ? 60 : 1000;
        double sum = 0;
        for (int k = 0; k < runs; ++k) sum += static_cast<double>(rumour(rng, static_cast<int>(n)).size() - 1);
        rounds.push_back(sum / runs);
    }
    b.plot(size, map_to(size, [](double n) { return std::log2(n) + std::log(n); }), color(GREY), lw(2), ls("--"),
           label("log₂ n + ln n"));
    b.plot(size, rounds, "o-", color(BLUE), lw(2), ms(7), label("simulated average"));
    b.set_xscale("log");
    b.set_xticks({10, 100, 1000, 10000, 100000}, {"10", "100", "1,000", "10,000", "100,000"});
    b.set_ylim(0, 32);
    b.grid(true, "y");
    b.set_xlabel("servers in the cluster");
    b.set_ylabel("rounds until all know it");
    b.set_title("Ten times as many servers: 5.6 rounds more");
    b.legend(loc("upper left"));
    save(fig, "rumour");
}

// ---------------------------------------------------------------- 11. the tipping point

void fig_tipping() {
    const RetryLoop loop;
    RetryLoop careful;
    careful.budget = 0.1;
    Figure fig(13, 5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const std::vector<double> x = range(40, 330, 0.5);
    a.plot(x, x, color(GREY), lw(1.6), ls("--"));
    a.plot(x, map_to(x, [&](double v) { return loop.created(v, 70); }), color(RED), lw(2.6), label("up to 4 attempts"));
    a.plot(x, map_to(x, [&](double v) { return careful.created(v, 70); }), color(GREEN), lw(2.2),
           label("retry budget of 10%"));
    const std::vector<double> at = loop.balances(70);
    a.plot({at[0]}, {at[0]}, "o", color(BLUE), ms(10), zorder(5));
    a.plot({at[1]}, {at[1]}, "o", color("black"), mfc("white"), ms(10), mew(2), zorder(5));
    a.plot({at[2]}, {at[2]}, "o", color(BLUE), ms(10), zorder(5));
    a.annotate(f("{:.0f}: good, stable", at[0]), {at[0] + 2, at[0] - 4}, {120, 34}, fontsize(10.5), arrowstyle("->"),
               color("#333333"), va("center"));
    a.annotate(f("{:.0f}: tipping point, unstable", at[1]), {at[1] + 6, at[1] + 1}, {190, 104}, fontsize(10.5),
               arrowstyle("->"), color("#333333"), va("center"));
    a.text(at[2] - 4, at[2] + 14, f("{:.0f}: bad, stable", at[2]), ha("right"), fontsize(10.5));
    a.text(212, 197, "on this line a load\ncreates exactly itself", va("top"), fontsize(10.5), color("#555555"));
    a.set_xlim(40, 330);
    a.set_ylim(20, 330);
    a.set_xticks({50, 100, 150, 200, 250, 300});
    a.set_yticks({50, 100, 150, 200, 250, 300});
    a.set_xlabel("calls that arrive per second");
    a.set_ylabel("calls that are sent because of them, per second");
    a.set_title("What does a load create? (70 new calls per second)");
    a.legend(loc("upper left"));
    Axes& b = *ax[1];
    const int seconds = 60;
    std::vector<double> t;
    for (int k = 0; k < seconds; ++k) t.push_back(k + 0.5);
    b.axvspan(20, 21, fc("#cccccc"), ec("none"), zorder(0.5));
    b.axhline(100, color(GREY), ls("--"), lw(1.2));
    struct Run {
        double new_calls;
        const RetryLoop* clients;
        std::string col, name;
    };
    for (const Run& r :
         {Run{70, &loop, RED, "70 new calls per second"}, Run{70, &careful, GREEN, "70, with a retry budget"},
          Run{20, &loop, BLUE, "20 new calls per second"}}) {
        Random rng(3);
        b.plot(t, r.clients->simulate(rng, r.new_calls, seconds, 20, 1), color(r.col), lw(1.8), label(r.name));
    }
    b.text(59.5, 104, "all that the server can do", ha("right"), fontsize(10), color("#555555"));
    b.text(22.2, 178, "the server stops\nfor 1 second", fontsize(10.5), color("#555555"));
    b.set_xlim(0, seconds);
    b.set_ylim(0, 375);
    b.set_xlabel("seconds");
    b.set_ylabel("calls that arrive per second");
    b.set_title("The server stands still for one second");
    b.legend(loc("upper left"));
    save(fig, "tipping");
}

// ---------------------------------------------------------------- 12. how full are pages?

void fig_page_fill() {
    Figure fig(12.5, 4.4);
    auto ax = fig.subplots(1, 2);
    Random rng(4);
    const int room = 200;
    Pages pages(room);
    std::vector<double> keys, fill, percent;
    double next = room;
    for (i64 k = 1; k <= static_cast<i64>(room) * 16384; ++k) {
        pages.insert(rng.random());
        if (static_cast<double>(k) < next) continue;
        keys.push_back(static_cast<double>(k));
        fill.push_back(100 * pages.average_fill());
        next *= std::pow(2, 0.1);
        if (k > static_cast<i64>(room) * 8192)  // the last doubling: look at the pages ten times
            for (const double p : pages.fills()) percent.push_back(100 * p);
    }
    Axes& a = *ax[0];
    std::vector<double> edges =
        range(49.75, 97.25, 2.5);  // half a key below a possible fill, so that no page lies on an edge
    edges.push_back(100.25);
    a.hist(percent, edges, density(), color("#a9c4ee"), ec("white"), lw(0.6), label("simulated pages"));
    const std::vector<double> x = range(50, 100, 0.5);
    a.plot(x, map_to(x, [](double v) { return 100 / (v * v); }), color(ORANGE), lw(2.4), label("1 / fill²"));
    a.axvline(100 * std::log(2.0), color(GREEN), ls("--"), lw(1.8));
    a.text(70.3, 0.034, f("average {:.1f}%", average(percent)), fontsize(11), color(GREEN), bold());
    a.set_xlim(48, 102);
    a.set_yticks({});
    a.spines("left", false);
    a.xformat([](double v) { return f("{:.0f}%", v); });
    a.set_xlabel("how full a page is");
    a.set_title("Young pages are always the majority");
    a.legend(loc("upper right"));
    Axes& b = *ax[1];
    b.plot(keys, fill, color(BLUE), lw(1.8));
    b.axhline(100 * std::log(2.0), color(GREEN), ls("--"), lw(1.8));
    b.text(2.9e6, 72.2, "ln 2 = 69.3%", ha("right"), fontsize(11), color(GREEN), bold());
    b.set_xscale("log");
    b.set_xticks({1e3, 1e4, 1e5, 1e6}, {"1,000", "10,000", "100,000", "1,000,000"});
    b.set_ylim(48, 102);
    b.yformat([](double v) { return f("{:.0f}%", v); });
    b.set_xlabel("keys in the tree (200 per page at most)");
    b.set_ylabel("average fill");
    b.set_title("The average swings, then it settles");
    save(fig, "page_fill");
}

}  // namespace

int main() {
    fig_arrivals();
    fig_chunks();
    fig_ttl_cycles();
    fig_lru();
    fig_alert();
    fig_walks();
    fig_forget();
    fig_balance();
    fig_surfer();
    fig_rumour();
    fig_tipping();
    fig_page_fill();
    print("12 figures saved to stochastic/images/");
}
