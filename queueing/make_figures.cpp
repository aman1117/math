/// Draw the pictures used in queueing/README.md (saved to queueing/images/). Every curve is computed or
/// simulated here.
///
///     ./run queueing/make_figures
#include <cmath>

#include "common/plot.hpp"
#include "queueing/queue_model.hpp"

using namespace queueing;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1";

void save(Figure& fig, const std::string& name) { fig.save("queueing/images/" + name + ".svg"); }

/// The five requests of the lesson on Little's law.
const std::vector<double> ARRIVE = {0, 1, 4, 5, 7}, LEAVE = {3, 5, 6, 10, 8};

/// The seconds of work that are still to be done, as a line over the time (it jumps up at each arrival).
void unfinished_work(const Traffic& t, double until, std::vector<double>& x, std::vector<double>& y) {
    double now = 0, work = 0;
    x = {0};
    y = {0};
    const auto run_to = [&](double next) {
        if (work > 0 && work < next - now) {
            x.push_back(now + work);
            y.push_back(0);
        }
        work = std::max(0.0, work - (next - now));
        now = next;
        x.push_back(now);
        y.push_back(work);
    };
    for (std::size_t i = 0; i < t.size() && t.arrive[i] < until; ++i) {
        run_to(t.arrive[i]);
        work += t.service[i];
        x.push_back(now);
        y.push_back(work);
    }
    run_to(until);
}

// ---------------------------------------------------------------- 1. work and time

void fig_work_and_time() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.set_xlim(-0.4, 13.4);
    a.set_ylim(0, 3.3);
    for (int i = 0; i < 4; ++i) {
        a.rect(2.5 * i, 1.9, 2, 0.6, fc(PALE), ec(BLUE), lw(1.4));
        a.text(2.5 * i + 1, 2.2, "2 s", ha("center"), va("center"), fontsize(10.5));
    }
    a.text(0, 2.66, "4 requests in 10 s: busy for 8 of the 10 s", fontsize(11), color(BLUE), bold());
    for (int i = 0; i < 6; ++i) {
        a.rect(2.0 * i, 0.5, 2, 0.6, fc(i < 5 ? PALE_ORANGE : PALE_RED), ec(i < 5 ? ORANGE : RED), lw(1.4));
        a.text(2.0 * i + 1, 0.8, "2 s", ha("center"), va("center"), fontsize(10.5));
    }
    a.text(0, 1.26, "6 requests in 10 s: 2 s of work are left over", fontsize(11), color(RED), bold());
    a.plot({10, 10}, {0.15, 3.1}, color(GREY), ls("--"), lw(1.4));
    a.set_yticks({});
    a.set_xticks({0, 2, 4, 6, 8, 10, 12});
    a.set_xlabel("seconds");
    a.set_title("One server has 10 s of time in 10 s");
    Axes& b = *ax[1];
    const double until = 1000;
    for (const auto& [load, c, name] :
         {std::tuple<double, std::string, std::string>{1.2, RED, "load 120%"}, {0.8, BLUE, "load 80%"}}) {
        std::vector<double> x, y;
        unfinished_work(make_traffic(load, 1, 1, 1500, 2), until, x, y);
        b.plot(x, y, color(c), lw(1.4), label(name));
    }
    b.plot({0, until}, {0, 0.2 * until}, color(GREY), ls("--"), lw(1.5), label("0.2 s more every second"));
    b.set_xlim(0, until);
    b.set_ylim(0, 260);
    b.set_xlabel("seconds");
    b.set_ylabel("work that is still waiting (s)");
    b.set_title("Below 100% the queue comes back to 0");
    b.legend(loc("upper left"));
    save(fig, "work_and_time");
}

// ---------------------------------------------------------------- 2. Little's law, counted in blocks

void fig_little_squares() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.set_xlim(-1.9, 10.4);
    a.set_ylim(-1.35, 5.2);
    std::vector<int> inside(10, 0);
    for (std::size_t i = 0; i < ARRIVE.size(); ++i) {
        const double y = 4.0 - static_cast<double>(i);
        for (int s = static_cast<int>(ARRIVE[i]); s < LEAVE[i]; ++s) {
            a.rect(s, y, 1, 0.82, fc(PALE), ec(BLUE), lw(1.2));
            ++inside[static_cast<std::size_t>(s)];
        }
        a.text(-0.25, y + 0.41, f("request {}", static_cast<char>('A' + i)), ha("right"), va("center"), fontsize(10.5));
        a.text(LEAVE[i] < 10 ? LEAVE[i] + 0.2 : ARRIVE[i] - 0.2, y + 0.41, f("{:g} s", LEAVE[i] - ARRIVE[i]),
               ha(LEAVE[i] < 10 ? "left" : "right"), va("center"), fontsize(11), color(BLUE), bold());
    }
    a.text(-0.25, -0.6, "inside", ha("right"), va("center"), fontsize(10.5));
    for (int s = 0; s < 10; ++s)
        a.text(s + 0.5, -0.6, std::to_string(inside[static_cast<std::size_t>(s)]), ha("center"), va("center"),
               fontsize(12), color(GREEN), bold());
    a.set_yticks({});
    a.set_xticks({0, 2, 4, 6, 8, 10});
    a.set_xlabel("seconds");
    a.set_title("One row per request: 3 + 4 + 2 + 5 + 1 = 15 blocks");
    Axes& b = *ax[1];
    std::vector<double> left = LEAVE;
    std::sort(left.begin(), left.end());
    for (std::size_t n = 0; n < left.size(); ++n)
        for (int s = static_cast<int>(ARRIVE[n]); s < left[n]; ++s)
            b.rect(s, static_cast<double>(n), 1, 1, fc(PALE), ec("#9dbbe6"), lw(1));
    b.step(std::vector<double>{0, 0, 1, 4, 5, 7, 11}, std::vector<double>{0, 1, 2, 3, 4, 5, 5}, where("post"),
           color(BLUE), lw(2.6), label("arrived so far"));
    b.step(std::vector<double>{0, 3, 5, 6, 8, 10, 11}, std::vector<double>{0, 1, 2, 3, 4, 5, 5}, where("post"),
           color(ORANGE), lw(2.6), label("left so far"));
    b.arrow({5.5, 2.03}, {5.5, 3.97}, color(GREEN), arrowstyle("<->"), lw(2), shrink(0), zorder(4));
    b.text(5.32, 2.72, "height:\n2 inside", ha("right"), va("center"), fontsize(10.5), color(GREEN), bold(), zorder(5));
    b.arrow({7.03, 4.5}, {9.97, 4.5}, color(RED), arrowstyle("<->"), lw(2), shrink(0), zorder(4));
    b.text(8.5, 4.62, "width: time inside", ha("center"), fontsize(10.5), color(RED), bold(), zorder(5));
    b.set_xlim(0, 11);
    b.set_ylim(0, 5.6);
    b.set_xticks({0, 2, 4, 6, 8, 10});
    b.set_xlabel("seconds");
    b.set_ylabel("requests");
    b.set_title("The same 15 blocks between two stairs");
    b.legend(loc("upper left"));
    save(fig, "little_squares");
}

// ---------------------------------------------------------------- 3. Little's law without chance, and the edges

void fig_little_long() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Traffic batch;  // 100 jobs of 0.5 s at the start of every minute
    for (int i = 0; i < 400; ++i) {
        batch.arrive.push_back(60.0 * (i / 100));
        batch.service.push_back(0.5);
    }
    const std::vector<double> gone = departures(batch, fifo_waits(batch));
    std::vector<double> x, arrived, left;
    for (double t = 0; t <= 240; t += 0.5) {
        x.push_back(t);
        arrived.push_back(
            static_cast<double>(std::upper_bound(batch.arrive.begin(), batch.arrive.end(), t) - batch.arrive.begin()));
        left.push_back(static_cast<double>(std::upper_bound(gone.begin(), gone.end(), t) - gone.begin()));
    }
    a.fill_between(x, left, arrived, color(PALE));
    a.step(x, arrived, where("post"), color(BLUE), lw(2.4), label("arrived so far"));
    a.step(x, left, where("post"), color(ORANGE), lw(2.4), label("left so far"));
    a.arrow({130, 222}, {130, 298}, color(GREEN), arrowstyle("<->"), lw(2), shrink(0));
    a.text(133, 205, "80 inside", va("center"), fontsize(10.5), color(GREEN), bold());
    a.arrow({180.5, 340}, {199.5, 340}, color(RED), arrowstyle("<->"), lw(2), shrink(0));
    a.text(201, 322, "request 340\nstays 20 s", va("top"), fontsize(10.5), color(RED), bold());
    a.set_xlim(0, 240);
    a.set_ylim(0, 430);
    a.set_xticks({0, 60, 120, 180, 240});
    a.set_xlabel("seconds");
    a.set_ylabel("requests");
    a.set_title("No chance at all: 100 jobs at every full minute");
    a.legend(loc("upper left"));
    Axes& b = *ax[1];
    const Traffic t = make_traffic(0.8, 1, 1, 200000, 5);
    const std::vector<double> leave = departures(t, fifo_waits(t));
    std::vector<double> spans, gap;
    for (double span = 10; span <= 200000; span *= 1.5) {
        // Average the difference over several windows, so that the line is not ruled by one lucky start.
        double sum = 0;
        const int windows = 100;
        for (int k = 0; k < windows; ++k) {
            const double from = 1000 + k * std::max(37.0, (t.arrive.back() - 2000 - span) / windows), to = from + span;
            double area = 0, stay = 0;
            for (auto i = static_cast<std::size_t>(std::lower_bound(t.arrive.begin(), t.arrive.end(), from - 400) -
                                                   t.arrive.begin());
                 i < t.size() && t.arrive[i] < to; ++i) {
                area += std::max(0.0, std::min(leave[i], to) - std::max(t.arrive[i], from));
                if (t.arrive[i] >= from) stay += leave[i] - t.arrive[i];
            }
            sum += std::abs(area - stay) / span / 4;
        }
        spans.push_back(span);
        gap.push_back(sum / windows);
    }
    b.plot({20, 200000}, {0.8, 0.00008}, color(GREY), ls("--"), lw(1.4));
    b.text(2600, 0.0135, "10 times longer,\n10 times smaller", fontsize(10.5), color(GREY));
    b.plot(spans, gap, "o-", color(BLUE), lw(2), ms(5));
    b.set_xscale("log");
    b.set_yscale("log");
    b.set_xlabel("length of the window (in service times)");
    b.set_ylabel("difference between L and λ·W, as share of L");
    b.set_title("Requests cut off at the edges stop mattering");
    save(fig, "little_long");
}

// ---------------------------------------------------------------- 4. backlogs

/// Backlog second by second: random (Poisson) arrivals at `rate`; `capacity` per second leave after `outage`.
std::vector<double> random_backlog(double rate, double capacity, double outage, int seconds, i64 seed) {
    Generator rng(static_cast<u64>(seed));
    std::vector<double> level = {0};
    for (int s = 0; s < seconds; ++s) {
        const double in = static_cast<double>(rng.poisson(rate)),
                     out = s < outage ? 0 : static_cast<double>(rng.poisson(capacity));
        level.push_back(std::max(0.0, level.back() + in - out));
    }
    return level;
}

void fig_backlog() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.35, 1}});
    Axes& a = *ax[0];
    const std::vector<double> real = random_backlog(100, 110, 60, 1000, 1);
    a.fill_between(std::vector<double>{0, 60}, std::vector<double>{6600, 6600}, 0, color("#eeeeee"));
    a.text(30, 6330, "outage", ha("center"), va("center"), fontsize(10.5), color(GREY));
    a.plot(arange(0, 1001).vec(), real, color("#9dbbe6"), lw(3.5));
    a.annotate("with random arrivals", {250, 4240}, {330, 4900}, color("#5b8bd0"), fontsize(11), bold(), ha("left"),
               arrowstyle("-"), lw(1));
    a.plot({0, 60}, {0, 6000}, color("black"), lw(2));
    for (const auto& [spare, c, name] : {std::tuple<double, std::string, std::string>{10, BLUE, "10% spare: 600 s"},
                                         {25, GREEN, "25% spare: 240 s"},
                                         {50, ORANGE, "50% spare: 120 s"},
                                         {100, RED, "100%: 60 s"}}) {
        const double done = 60 + 6000 / spare;
        a.plot({60, done}, {6000, 0}, color(c), lw(2));
        const double at = spare == 10 ? 360 : spare == 25 ? 213 : 0;
        if (at > 0) a.text(at, 6000 - spare * (at - 60) + 130, name, fontsize(11), color(c), bold());
    }
    a.annotate("50% spare: 120 s", {137, 2150}, {300, 1100}, color(ORANGE), fontsize(11), bold(), ha("left"),
               arrowstyle("-"), lw(1));
    a.annotate("100% spare: 60 s", {112, 800}, {300, 420}, color(RED), fontsize(11), bold(), ha("left"),
               arrowstyle("-"), lw(1));
    a.set_xlim(0, 700);
    a.set_ylim(0, 6600);
    a.set_xticks({0, 60, 180, 300, 420, 540, 660});
    a.set_xlabel("seconds since the consumer stopped");
    a.set_ylabel("messages waiting");
    a.set_title("One minute of outage, 100 messages per second");
    Axes& b = *ax[1];
    b.plot(arange(0, 1001).vec(), real, color("#5b8bd0"), lw(1.6), label("random arrivals"));
    b.plot({0, 60, 660, 1000}, {0, 6000, 0, 0}, color("black"), lw(2.4), ls("--"), label("straight line"));
    b.set_xlim(640, 940);
    b.set_ylim(-1.5, 100);
    b.set_xlabel("seconds since the consumer stopped");
    b.set_title("Close to 0 the straight line is wrong");
    b.legend(loc("upper right"));
    save(fig, "backlog");
}

// ---------------------------------------------------------------- 5. steps up and steps down

void fig_up_and_down() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.45, 1}});
    Axes& a = *ax[0];
    const Traffic t = make_traffic(0.8, 1, 1, 400000, 39);
    const std::vector<double> leave = departures(t, fifo_waits(t));
    std::vector<double> out = leave;
    std::sort(out.begin(), out.end());
    const double from = 2260, until = 2290;
    std::size_t in = 0, gone = 0;
    std::vector<double> x, y;
    int up = 0, down = 0;
    while (true) {
        const bool arrival = in == gone || t.arrive[in] < out[gone];
        const double at = arrival ? t.arrive[in] : out[gone];
        const double n = static_cast<double>(in - gone);
        if (at > until) {
            x.push_back(until - from);
            y.push_back(n);
            break;
        }
        const double next = n + (arrival ? 1 : -1);
        if (at >= from) {
            if (x.empty()) {
                x.push_back(0);
                y.push_back(n);
            }
            x.push_back(at - from);
            y.push_back(n);
            x.push_back(at - from);
            y.push_back(next);
            if (std::max(n, next) == 3 && std::min(n, next) == 2) {
                a.arrow({at - from, n}, {at - from, next}, color(arrival ? RED : GREEN), lw(2.4), shrink(0), zorder(4));
                ++(arrival ? up : down);
            }
        }
        ++(arrival ? in : gone);
    }
    a.plot(x, y, color(BLUE), lw(1.6), zorder(2));
    a.axhspan(2, 3, color("#f2f2f2"), zorder(0.5));
    a.set_xlim(0, until - from);
    a.set_ylim(0, 7);
    a.set_xlabel("time (in service times)");
    a.set_ylabel("requests inside");
    a.set_title(f("Between 2 and 3: {} steps up (red), {} steps down (green)", up, down));
    Axes& b = *ax[1];
    const Diary d = watch(t.arrive, leave);
    std::vector<double> level, share, formula;
    for (int n = 0; n <= 10; ++n) {
        level.push_back(n);
        share.push_back(100 * d.share(static_cast<std::size_t>(n)));
        formula.push_back(100 * 0.2 * std::pow(0.8, n));
    }
    b.bar(level, share, 0.72, color("#9dbbe6"), label("simulated"));
    b.plot(level, formula, "o", color(ORANGE), ms(6), label("(1 − ρ) ρⁿ"));
    b.text(1.2, 18.9, "each bar is 0.8 times\nthe bar before it", fontsize(10.5), va("center"));
    b.set_xticks({0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
    b.set_ylim(0, 23);
    b.set_yticks({0, 5, 10, 15, 20});
    b.set_xlabel("n: requests inside");
    b.set_ylabel("% of the time");
    b.set_title("The time at each level");
    b.legend(loc("upper right"), anchor(1, 0.8));
    save(fig, "up_and_down");
}

// ---------------------------------------------------------------- 6. the hockey stick

void fig_hockey_stick() {
    Figure fig(10, 4.8);
    Axes& ax = fig.axes();
    std::vector<double> load, mean_time, tail;
    for (double r = 0; r <= 0.965; r += 0.005) {
        load.push_back(100 * r);
        mean_time.push_back(mm1_time(r));
        tail.push_back(std::log(100) * mm1_time(r));
    }
    ax.plot(load, tail, color(ORANGE), lw(2), ls("--"));
    ax.plot(load, mean_time, color(BLUE), lw(2.6));
    std::vector<double> at, sim, sim_tail;
    for (const double r : {0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 0.95}) {
        const Traffic t = make_traffic(r, 1, 1, r < 0.75 ? 1000000 : 4000000, 1);
        std::vector<double> stay = fifo_waits(t);
        for (std::size_t i = 0; i < stay.size(); ++i) stay[i] += t.service[i];
        at.push_back(100 * r);
        sim.push_back(average(stay));
        sim_tail.push_back(percentile(stay, 99));
    }
    ax.plot(at, sim, "o", color(BLUE), ms(7), zorder(3));
    ax.plot(at, sim_tail, "o", color(ORANGE), ms(6), zorder(3));
    for (const auto& [r, dx] : {std::pair<double, double>{0.5, 0}, {0.8, -1.2}, {0.9, -1.2}, {0.95, -1.2}}) {
        const std::string words = f("{:.0f}×", mm1_time(r));
        ax.text(100 * r + dx, mm1_time(r) + (dx == 0 ? 0.8 : 0.35), words, ha(dx == 0 ? "center" : "right"),
                fontsize(12), color(BLUE), bold());
    }
    ax.text(57, 13.4, "99% are faster than this (p99)", ha("right"), fontsize(11), color(ORANGE), bold());
    ax.text(22, 2.3, "average time inside: 1 / (1 − ρ)", ha("center"), fontsize(11), color(BLUE), bold());
    ax.set_xlim(0, 100);
    ax.set_ylim(0, 26);
    ax.set_xticks({0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100});
    ax.xformat([](double v) { return f("{:.0f}%", v); });
    ax.set_xlabel("load ρ of the server");
    ax.set_ylabel("time inside ÷ service time");
    ax.set_title("From 90% to 95% the spare time halves, so the time inside doubles", bold());
    save(fig, "hockey_stick");
}

// ---------------------------------------------------------------- 7. the rest of a job

void fig_rest_of_a_job() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    const std::vector<std::vector<double>> rows = {{2, 2, 2, 2}, {1, 1, 1, 5}};
    for (std::size_t k = 0; k < rows.size(); ++k) {
        Axes& a = *ax[k];
        double at = 0, area = 0;
        for (const double s : rows[k]) {
            const bool big = s > 2;
            a.polygon({{at, 0}, {at, s}, {at + s, 0}}, fc(big ? PALE_ORANGE : PALE), ec(big ? ORANGE : BLUE), lw(1.8));
            if (s >= 2)
                a.text(at + s / 3, big ? 0.85 : 0.5, f("area\n{:g}", s * s / 2), ha("center"), va("center"),
                       fontsize(10.5));
            else
                a.text(at + 0.62, 0.98, f("{:g}", s * s / 2), ha("center"), va("center"), fontsize(10.5));
            at += s;
            area += s * s / 2;
        }
        a.axhline(area / at, color(GREEN), ls("--"), lw(2));
        a.text(7.95, k == 0 ? 2.2 : 2.05, f("average height:\n{:g} / 8 = {:g} ms", area, area / at), ha("right"),
               fontsize(11), color(GREEN), bold());
        a.set_xlim(0, 8);
        a.set_ylim(0, 5.4);
        a.set_xlabel("the moment at which you arrive (ms)");
        if (k == 0) a.set_ylabel("time left of the current job (ms)");
        a.set_title(k == 0 ? "Jobs of 2, 2, 2 and 2 ms" : "Jobs of 1, 1, 1 and 5 ms: the same average");
    }
    save(fig, "rest_of_a_job");
}

// ---------------------------------------------------------------- 8. variability

void fig_variability() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    for (const auto& [cv, c, name, at] :
         {std::tuple<double, std::string, std::string, double>{2, RED, "a few long ones (cv 2)", 74},
          {1, BLUE, "", 0},
          {0, GREEN, "", 0}}) {
        std::vector<double> x, y, sx, sy;
        for (double r = 0; r <= 0.951; r += 0.005) {
            x.push_back(100 * r);
            y.push_back(kingman_wait(r, 1, cv));
        }
        a.plot(x, y, color(c), lw(2.2));
        for (const double r : {0.2, 0.4, 0.6, 0.7, 0.8, 0.9}) {
            sx.push_back(100 * r);
            sy.push_back(average(fifo_waits(make_traffic(r, 1, cv, 1000000, 3))));
        }
        a.plot(sx, sy, "o", color(c), ms(6), zorder(3));
        if (at > 0)
            a.text(at - 1.5, kingman_wait(at / 100, 1, cv) + 0.2, name, ha("right"), fontsize(11), color(c), bold());
    }
    a.text(95.5, 12.6, "exponential\n(cv 1)", ha("left"), va("center"), fontsize(11), color(BLUE), bold());
    a.text(95.5, 5.2, "all equal\n(cv 0)", ha("left"), va("center"), fontsize(11), color(GREEN), bold());
    a.set_xlim(0, 121);
    a.set_ylim(0, 14);
    a.set_xticks({0, 20, 40, 60, 80, 100});
    a.xformat([](double v) { return f("{:.0f}%", v); });
    a.set_xlabel("load of the server");
    a.set_ylabel("mean wait ÷ service time");
    a.set_title("Random arrivals: the formula is exact");
    Axes& b = *ax[1];
    b.axhline(1, color(GREY), ls(":"), lw(1.5));
    for (const auto& [ca, cs, c, name] :
         {std::tuple<double, double, std::string, std::string>{1, 1, BLUE, "random arrivals (exact)"},
          {0.5, 0.5, GREEN, "both fairly regular (cv 0.5)"},
          {2, 1, RED, "bursts of arrivals (cv 2)"},
          {0, 1, ORANGE, "arrivals like clockwork (cv 0)"}}) {
        std::vector<double> x, y;
        for (const double r : {0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 0.95}) {
            x.push_back(100 * r);
            y.push_back(average(fifo_waits(make_traffic(r, ca, cs, r < 0.85 ? 1000000 : 8000000, 8))) /
                        kingman_wait(r, ca, cs));
        }
        b.plot(x, y, "o-", color(c), lw(2), ms(5), label(name));
    }
    b.set_xlim(15, 100);
    b.set_ylim(0, 2.2);
    b.set_xticks({20, 40, 60, 80, 100});
    b.xformat([](double v) { return f("{:.0f}%", v); });
    b.set_xlabel("load of the server");
    b.set_ylabel("simulated wait ÷ Kingman's formula");
    b.set_title("Other arrivals: good only near full load");
    b.legend(loc("lower right"));
    save(fig, "variability");
}

// ---------------------------------------------------------------- 9. pools

void fig_pooling() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    std::vector<double> size, chance;
    std::vector<std::string> cs;
    for (int c = 11; c <= 20; ++c) {
        size.push_back(c);
        chance.push_back(100 * erlang_c(c, 10));
        cs.push_back(erlang_c(c, 10) <= 0.01 ? GREEN : BLUE);
        a.text(c, chance.back() + 1.2, f(chance.back() < 1.95 ? "{:.1f}%" : "{:.0f}%", chance.back()), ha("center"),
               fontsize(10.5));
    }
    a.bar(size, chance, 0.72, colors(cs));
    a.text(20.4, 56, "2,000 requests per second × 5 ms:\n10 connections busy on average", ha("right"), va("center"),
           fontsize(11));
    a.set_xticks(size);
    a.set_ylim(0, 78);
    a.set_xlabel("connections in the pool");
    a.set_ylabel("% of the requests that must wait");
    a.set_title("A few spare connections do the work");
    Axes& b = *ax[1];
    for (const auto& [busy, c, m] :
         {std::tuple<double, std::string, std::string>{10, ORANGE, "o"}, {100, BLUE, "s"}, {1000, GREEN, "^"}}) {
        std::vector<double> x, y;
        double last = -1;
        for (int n = static_cast<int>(busy) + 1; n <= busy + 3.05 * std::sqrt(busy); ++n) {
            const double beta = (n - busy) / std::sqrt(busy);
            if (beta - last < 0.19) continue;
            last = beta;
            x.push_back(beta);
            y.push_back(100 * erlang_c(n, busy));
        }
        b.plot(x, y, m, color(c), ms(7), label(f("{:,.0f} busy on average", busy)));
    }
    std::vector<double> x, y;
    for (double beta = 0.02; beta <= 3.05; beta += 0.02) {
        x.push_back(beta);
        y.push_back(100 / (1 + beta * normal_cdf(beta) * std::sqrt(2 * std::acos(-1.0)) * std::exp(beta * beta / 2)));
    }
    b.plot(x, y, color(GREY), lw(1.6), zorder(1), label("limit for very large pools"));
    b.set_xlim(0, 3.1);
    b.set_ylim(0, 100);
    b.set_xlabel("β: spare connections ÷ √(busy on average)");
    b.set_ylabel("% of the requests that must wait");
    b.set_title("Counted in square roots, all pools look alike");
    b.legend(loc("upper right"));
    save(fig, "pooling");
}

// ---------------------------------------------------------------- 10. the token bucket

void fig_token_bucket() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.plot({0, 0, 1.5, 1.5, 4, 4, 5, 6}, {3, 0, 1.5, 0.5, 3, 2, 3, 3}, color(BLUE), lw(2.2));
    a.axhline(3, color(GREY), ls("--"), lw(1.4));
    a.text(2.6, 3.08, "the bucket is full: 3 tokens", ha("center"), fontsize(10.5), color(GREY));
    a.plot({0, 0, 0, 1.5, 4}, {2, 1, 0, 0.5, 2}, "o", color(GREEN), ms(9), zorder(4), no_clip());
    a.plot({0.32, 1.78}, {0, 0.5}, "x", color(RED), ms(9), mew(2.4), zorder(4), no_clip());
    a.text(0.13, 2, "accepted", va("center"), fontsize(10.5), color(GREEN));
    a.text(0.13, 1, "accepted", va("center"), fontsize(10.5), color(GREEN));
    a.text(0.5, 0.06, "3rd accepted, 4th refused", va("center"), fontsize(10.5), color(RED));
    a.text(1.95, 0.5, "one accepted, one refused", va("center"), fontsize(10.5), color(RED));
    a.text(4.15, 1.94, "accepted", va("center"), fontsize(10.5), color(GREEN));
    a.text(2.55, 1.86, "+ 1 token\nper second", ha("right"), va("center"), fontsize(10.5), color(BLUE));
    a.set_xlim(-0.15, 6);
    a.set_ylim(-0.12, 3.5);
    a.set_yticks({0, 1, 2, 3});
    a.set_xlabel("seconds");
    a.set_ylabel("tokens in the bucket");
    a.set_title("Every accepted request takes one token");
    Axes& b = *ax[1];
    b.plot({0, 3}, {5, 35}, color(RED), lw(2.4));
    b.plot({0, 3}, {0, 30}, color(GREY), ls("--"), lw(1.5));
    const auto accepted = [](double rate, i64 seed, bool regular) {
        TokenBucket bucket(10, 5);
        Random rng(seed);
        std::vector<double> at = {0}, total = {0};
        for (double now = 0; now < 3; now += regular ? 1 / rate : rng.expovariate(rate))
            if (bucket.allow(now)) {
                at.push_back(now);
                total.push_back(total.back() + 1);
            }
        at.push_back(3);
        total.push_back(total.back());
        return std::pair(at, total);
    };
    const auto greedy = accepted(400, 1, true), normal = accepted(6, 3, false);
    b.step(greedy.first, greedy.second, where("post"), color(ORANGE), lw(2.2));
    b.step(normal.first, normal.second, where("post"), color(BLUE), lw(2.2));
    b.text(1.42, 23.5, "limit: 5 + 10 · t", ha("right"), fontsize(11), color(RED), bold());
    b.text(1.27, 26.5, "a client that sends all it can", ha("right"), fontsize(11), color(ORANGE), bold());
    b.text(1.75, 4.6, "a client that sends\n6 per second", fontsize(11), color(BLUE), bold(), ha("left"));
    b.text(2.42, 21.6, "10 · t", fontsize(10.5), color(GREY), ha("left"));
    b.set_xlim(0, 3);
    b.set_ylim(0, 37);
    b.set_xticks({0, 1, 2, 3});
    b.set_xlabel("seconds t");
    b.set_ylabel("accepted so far");
    b.set_title("10 per second with a burst of 5");
    save(fig, "token_bucket");
}

// ---------------------------------------------------------------- 11. order, and who is counted

void fig_order() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Traffic t = make_traffic(0.8, 1, 1, 1000000, 1);
    for (const auto& [name, c, wait] :
         {std::tuple<std::string, std::string, std::vector<double>>{"oldest first", BLUE, fifo_waits(t)},
          {"newest first", ORANGE, newest_first(t)}}) {
        std::vector<double> w = wait, x, y;
        std::sort(w.begin(), w.end());
        for (double at = 0; at <= 80; at += 0.5) {
            x.push_back(at);
            y.push_back(100 * static_cast<double>(w.end() - std::upper_bound(w.begin(), w.end(), at)) /
                        static_cast<double>(w.size()));
        }
        a.plot(x, y, color(c), lw(2.2),
               label(f("{}: average {:.1f}, p99 {:.0f}", name, average(wait), percentile(wait, 99))));
    }
    a.axhline(1, color(GREY), ls(":"), lw(1.4));
    a.set_yscale("log");
    a.set_xlim(0, 80);
    a.set_ylim(0.1, 100);
    a.set_yticks({0.1, 1, 10, 100}, {"0.1%", "1%", "10%", "100%"});
    a.set_xlabel("t (in service times)");
    a.set_ylabel("requests that wait longer than t");
    a.set_title("The order changes who waits, not the average");
    a.legend(loc("upper right"));
    Axes& b = *ax[1];
    std::vector<double> at, ms_open, at_closed = {}, ms_closed = {};
    for (int i = 0; i < 300; ++i) {
        const double send = i * 0.01;
        at.push_back(send);
        ms_open.push_back(send >= 0.995 && send < 1.995 ? 1000 * (2 - send) : 1);
    }
    for (int i = 0; i <= 100; ++i) {
        at_closed.push_back(i * 0.01);
        ms_closed.push_back(i == 100 ? 1000 : 1);
    }
    for (int i = 200; i < 300; ++i) {
        at_closed.push_back(i * 0.01);
        ms_closed.push_back(1);
    }
    b.axvspan(1, 2, color("#eeeeee"));
    b.text(1.5, 1105, "the server freezes for 1 s", ha("center"), fontsize(10.5), color(GREY));
    b.plot(at, ms_open, "o", color(ORANGE), ms(4), label("requests on a schedule: 100 slow ones"));
    b.plot(at_closed, ms_closed, "o", color(BLUE), ms(6), label("a tester that waits for each answer: 1 slow one"));
    b.set_xlim(0, 3);
    b.set_ylim(-30, 1500);
    b.set_yticks({0, 250, 500, 750, 1000});
    b.set_xlabel("planned sending time (s)");
    b.set_ylabel("response time (ms)");
    b.set_title("One freeze, seen by two test programs");
    b.legend(loc("upper right"));
    save(fig, "order");
}

// ---------------------------------------------------------------- 12. fair shares

void fig_fair_shares() {
    Figure fig(11, 3.9);
    auto ax = fig.subplots(1, 2);
    const auto draw = [](Axes& a, double capacity, const std::vector<double>& demand, const std::vector<double>& weight,
                         const std::string& title) {
        const std::vector<double> share = fair_shares(capacity, demand, weight);
        for (std::size_t i = 0; i < demand.size(); ++i) {
            const double x = static_cast<double>(i);
            a.rect(x - 0.32, 0, 0.64, demand[i], fc("white"), ec(GREY), lw(1.4), ls("--"));
            a.rect(x - 0.32, 0, 0.64, share[i], fc(PALE_GREEN), ec(GREEN), lw(1.8));
            a.text(x, share[i] / 2, f("gets {:g}", share[i]), ha("center"), va("center"), fontsize(11), color(GREEN),
                   bold());
            a.text(x, demand[i] + 0.15, f("wants {:g}", demand[i]), ha("center"), fontsize(10.5), color(GREY));
        }
        a.set_xlim(-0.6, 2.75);
        a.set_ylim(0, 10.4);
        a.set_ylabel("requests per second");
        a.set_title(title);
    };
    draw(*ax[0], 10, {2, 3, 8}, {1, 1, 1}, "Capacity 10, everybody has the same right");
    ax[0]->plot({-0.5, 2.5}, {5, 5}, color(RED), ls("--"), lw(1.8), zorder(4));
    ax[0]->text(-0.5, 5.2, "water level: 5", fontsize(11), color(RED), bold());
    ax[0]->set_xticks({0, 1, 2}, {"A", "B", "C"});
    draw(*ax[1], 12, {9, 9, 9}, {1, 1, 2}, "Capacity 12, C has twice the weight");
    ax[1]->set_xticks({0, 1, 2}, {"A (weight 1)", "B (weight 1)", "C (weight 2)"});
    save(fig, "fair_shares");
}

}  // namespace

int main() {
    fig_work_and_time();
    fig_little_squares();
    fig_little_long();
    fig_backlog();
    fig_up_and_down();
    fig_hockey_stick();
    fig_rest_of_a_job();
    fig_variability();
    fig_pooling();
    fig_token_bucket();
    fig_order();
    fig_fair_shares();
    print("12 figures saved to queueing/images/");
}
