/// Checks every formula and every number of queueing/README.md: by hand, by listing all cases, or by
/// simulation. If the text says it, this program computes it.
#include <cmath>
#include <map>

#include "common/check.hpp"
#include "queueing/queue_model.hpp"

using namespace queueing;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// The same up to a relative error.
bool about(double a, double b, double relative) { return std::abs(a - b) <= relative * std::abs(b); }

/// Average of f(i) over i = 0 .. n - 1.
template <class F>
double mean_of(std::size_t n, F f) {
    double sum = 0;
    for (std::size_t i = 0; i < n; ++i) sum += f(i);
    return sum / static_cast<double>(n);
}
double share_waiting(const std::vector<double>& wait) {
    return mean_of(wait.size(), [&](std::size_t i) { return wait[i] > 1e-9 ? 1.0 : 0.0; });
}

/// Little's law on one run: the number inside from the clock, and rate × time from the requests.
struct Measured {
    double L, rate, W;
};
Measured measure(const Traffic& t, const std::vector<double>& wait) {
    const std::vector<double> leave = departures(t, wait);
    const Diary d = watch(t.arrive, leave);
    return {d.average(), static_cast<double>(t.size()) / d.span,
            mean_of(t.size(), [&](std::size_t i) { return leave[i] - t.arrive[i]; })};
}

double factorial(int n) { return n <= 1 ? 1 : n * factorial(n - 1); }

/// Erlang C exactly as written in the README, with powers and factorials.
double erlang_c_by_hand(int c, double a) {
    double below = 0;
    for (int n = 0; n < c; ++n) below += std::pow(a, n) / factorial(n);
    const double w = std::pow(a, c) / factorial(c) * c / (c - a);
    return w / (below + w);
}

/// Requests that find `room` others inside are refused. Returns the refused share. (M/M/1/K, or M/M/c/c.)
double refused_share(double rate, int servers, int room, int n, i64 seed) {
    Random gaps(seed), services(seed + 7);
    std::priority_queue<double, std::vector<double>, std::greater<>> leaving, free_at;
    for (int k = 0; k < servers; ++k) free_at.push(0);
    double now = 0;
    int refused = 0;
    for (int i = 0; i < n; ++i) {
        now += gaps.expovariate(rate);
        while (!leaving.empty() && leaving.top() <= now) leaving.pop();
        if (static_cast<int>(leaving.size()) >= room) {
            ++refused;
            continue;
        }
        const double end = std::max(now, free_at.top()) + services.expovariate(1);
        free_at.pop();
        free_at.push(end);
        leaving.push(end);
    }
    return static_cast<double>(refused) / n;
}

void load(Checks& checks) {
    checks.section("1. Load, service time and utilisation");
    checks.report("4 requests of 2 s in 10 s: 80%; 6 requests leave 2 s, 4 s after 20 s, 12 min after an hour",
                  near(4 * 2 / 10.0, 0.8) && near(6 * 2 - 10, 2) && near(12 * 2 - 20, 4) && near(0.2 * 3600 / 60, 12));
    checks.report("1,000 log-ins of 0.375 s: 375 cores", near(1000 * 0.375, 375));
    checks.report("20 busy CPUs, 40 at 50%; 50 and 150 photos; 5 dollars per useful hour; 200 threads at 100%",
                  near(2000 * 0.010, 20) && near(20 / 0.5, 40) && near(150 / 3.0, 50) && near(2 / 0.4, 5) &&
                      near(100 * 2 / 200.0, 1));
    checks.report("your turn: 80% and 27%", near(40 * 3 / 150.0, 0.8) && near(40 / 150.0, 0.27, 5e-3));
    for (const int c : {1, 3}) {
        const Traffic t = make_traffic(0.8, 2, 1.5, 300000, 1, c);  // very irregular on purpose: the law does not care
        const Diary d = watch(t.arrive, departures(t, fifo_waits(t, c)));
        double busy = 0;
        for (std::size_t n = 0; n < d.time.size(); ++n)
            busy += d.share(n) * std::min(static_cast<double>(n), static_cast<double>(c)) / c;
        checks.report(f("{} server(s): busy share = rate × service / servers", c),
                      about(busy, total(t.service) / d.span / c, 1e-9) && about(busy, 0.8, 0.02), f("{:.4f}", busy));
    }
    const auto left_over = [](double load, int n, i64 seed) {  // seconds of work that wait when the last request comes
        const Traffic t = make_traffic(load, 1, 1, n, seed);
        return std::pair(fifo_waits(t).back(), t.arrive.back());
    };
    const auto [work, seconds] = left_over(1.2, 200000, 1);
    checks.report("at 120% the waiting work grows by 0.2 s per second", about(work / seconds, 0.2, 0.05),
                  f("{:.3f}", work / seconds));
    double early = 0, late = 0;
    for (i64 seed = 0; seed < 1500; ++seed) {
        early += left_over(1, 1000, seed).first / 1500;
        late += left_over(1, 4000, seed).first / 1500;
    }
    checks.report("at exactly 100% it grows without limit, like a square root: 4 times as long, twice as much",
                  about(late / early, 2, 0.1), f("{:.1f} s → {:.1f} s", early, late));
}

void little(Checks& checks) {
    checks.section("2. Little's law");
    const std::vector<double> arrive = {0, 1, 4, 5, 7}, leave = {3, 5, 6, 10, 8};
    std::vector<int> column(10, 0);
    int rows = 0;
    for (std::size_t i = 0; i < 5; ++i)
        for (int s = 0; s < 10; ++s) {
            column[static_cast<std::size_t>(s)] += arrive[i] <= s && s < leave[i];
            rows += arrive[i] <= s && s < leave[i];
        }
    checks.report("five requests: 15 blocks by rows and by columns",
                  rows == 15 && column == std::vector<int>{1, 2, 2, 1, 2, 2, 1, 2, 1, 1} &&
                      std::accumulate(column.begin(), column.end(), 0) == 15);
    std::vector<double> stair = leave;
    std::sort(stair.begin(), stair.end());
    std::vector<double> width;
    for (std::size_t i = 0; i < 5; ++i) width.push_back(stair[i] - arrive[i]);
    checks.report("between the stairs: widths 3, 4, 2, 3, 3, again 15",
                  width == std::vector<double>{3, 4, 2, 3, 3} && near(total(width), 15));
    checks.report("L = 1.5 = 0.5 per second × 3 s",
                  near(watch(arrive, leave).average(), 1.5) && near(5 / 10.0 * (15 / 5.0), 1.5));
    checks.report("a request that never leaves is missing in the list of finished ones (D: 1.0 instead of 1.5)",
                  near((3 + 4 + 2 + 1) / 10.0, 1.0) && near(watch(arrive, leave).average() - 5 / 10.0, 1.0));
    checks.report("50 calls per second: 1 at 20 ms, 50 at 1 s", near(50 * 0.02, 1) && near(50 * 1, 50));

    const Traffic random = make_traffic(0.8, 1, 1, 200000, 1);
    Traffic batch, clock;
    for (int i = 0; i < 60000; ++i) {
        batch.arrive.push_back(60.0 * (i / 100));
        batch.service.push_back(0.5);
    }
    for (int i = 0; i < 6000; ++i) {
        clock.arrive.push_back(10.0 * i);
        clock.service.push_back(i % 2 ? 9 : 3);
    }
    const Traffic wild = make_traffic(0.9, 3, 3, 100000, 5, 3);
    const std::vector<std::tuple<std::string, Measured, std::array<double, 3>>> systems = {
        {"random arrivals", measure(random, fifo_waits(random)), {4.0004, 0.7983, 5.0115}},
        {"newest first", measure(random, newest_first(random)), {3.9657, 0.7983, 4.9680}},
        {"100 jobs every minute", measure(batch, fifo_waits(batch)), {42.0950, 1.6671, 25.2500}},
        {"3 s and 9 s in turn", measure(clock, fifo_waits(clock)), {0.6, 0.1, 6}},
        {"three servers, bursts and very long jobs", measure(wild, fifo_waits(wild, 3)), {0, 0, 0}},
        {"shortest first", measure(random, waits_by_key(random, random.service)), {0, 0, 0}}};
    for (const auto& [name, m, table] : systems)
        checks.report(name + ": L = λW" + (table[0] > 0 ? ", as in the table" : ""),
                      about(m.L, m.rate * m.W, 1e-9) &&
                          (table[0] == 0 ||
                           (near(m.L, table[0], 6e-5) && near(m.rate, table[1], 6e-5) && near(m.W, table[2], 6e-5))),
                      f("{:.6f} = {:.6f}", m.L, m.rate * m.W));

    const std::vector<double> wait = fifo_waits(random), gone = departures(random, wait);
    const Diary line = [&] {
        std::vector<double> start;
        for (std::size_t i = 0; i < wait.size(); ++i) start.push_back(random.arrive[i] + wait[i]);
        return watch(random.arrive, start);
    }();
    checks.report("a box around the waiting line only: Lq = λ Wq", about(line.average(), total(wait) / line.span, 1e-9),
                  f("{:.3f}", line.average()));
    bool within = true;
    Random rng(3);
    for (int k = 0; k < 300; ++k) {  // windows that cut requests off at both edges
        const double T = std::pow(10, rng.uniform(0.5, 3.5)), from = rng.uniform(1000, 200000), to = from + T;
        double area = 0, stay = 0, longest = 0;
        int cut = 0;
        for (auto i = static_cast<std::size_t>(
                 std::lower_bound(random.arrive.begin(), random.arrive.end(), from - 500) - random.arrive.begin());
             i < random.size() && random.arrive[i] < to; ++i) {
            if (gone[i] <= from) continue;
            area += std::min(gone[i], to) - std::max(random.arrive[i], from);
            if (random.arrive[i] >= from) stay += gone[i] - random.arrive[i];
            if (random.arrive[i] < from || gone[i] > to) {
                ++cut;
                longest = std::max(longest, gone[i] - random.arrive[i]);
            }
        }
        within &= std::abs(area - stay) / T <= cut * longest / T + 1e-9;
    }
    checks.report("cut-off requests change it by at most m · w / T (300 random windows)",
                  within && near(500 * 2 / 3600.0, 0.28, 5e-3));
    checks.report("boxes: 10 connections, 120,000 keys, 12.5 MB, 41.7 million videos, 1.33 per tick",
                  near(2000 * 0.005, 10) && near(2000 * 60, 120000) && near(125 * 0.1, 12.5) &&
                      near(1e9 / 24 / 1e6, 41.7, 0.05) && near(8 / 6.0, 1.33, 5e-3));
    double done = 0;
    std::priority_queue<double, std::vector<double>, std::greater<>> clients;
    for (int i = 0; i < 8; ++i) clients.push(0);
    double now = 0;
    for (; now < 100000; ++done) {
        now = clients.top();
        clients.pop();
        clients.push(now + rng.expovariate(1 / 6.0));
    }
    checks.report("a closed loop of 8 clients with 6 ticks each does 8/6 per tick", about(done / now, 8 / 6.0, 0.02),
                  f("{:.3f}", done / now));
    checks.report("your turn: 12,000 messages at 400 per second are 30 s old", near(12000 / 400.0, 30));
}

void backlogs(Checks& checks) {
    checks.section("3. Backlogs");
    const auto seconds_to_drain = [](double in, double out, double outage) {  // second by second, no formula
        double level = in * outage;
        int s = 0;
        for (; level > 1e-9; ++s) level += in - out;
        return s;
    };
    checks.report("one minute of outage: 6,000 messages, 600 s at 10% headroom, then 240, 120, 60 s",
                  seconds_to_drain(100, 110, 60) == 600 && seconds_to_drain(100, 125, 60) == 240 &&
                      seconds_to_drain(100, 150, 60) == 120 && seconds_to_drain(100, 200, 60) == 60);
    const double rho = 100 / 110.0;
    checks.report("the same by D · ρ / (1 − ρ), with the factor 10",
                  near(rho / (1 - rho), 10) && near(60 * 100 / (110.0 - 100), 600));
    checks.report("the last message in line waits 55 s", near(6000 / 110.0, 55, 0.5));
    checks.report("6,000 ± 77 random arrivals: about 1%",
                  near(std::sqrt(6000), 77, 0.5) && std::sqrt(6000) / 6000 < 0.014);
    Generator rng(1);
    double drained = 0;
    const int runs = 400;
    for (int k = 0; k < runs; ++k) {
        double level = static_cast<double>(rng.poisson(6000));
        int s = 0;
        for (; level > 0; ++s) level += static_cast<double>(rng.poisson(100) - rng.poisson(110));
        drained += static_cast<double>(s) / runs;
    }
    checks.report("random traffic: 600 s on average", about(drained, 600, 0.02), f("{:.0f} s", drained));
    checks.report("the table: 3 s, 30 requests, 125 dollars, 82,800 cases, 325 hours, 41 people",
                  near((1.5 - 1) * 6, 3) && near(300 * 0.1, 30) && near(5 * 25, 125) && near((35 - 12) * 3600, 82800) &&
                      near(6500 * 3 / 60.0, 325) && std::ceil(325 / 8.0) == 41);
    checks.report("your turn: 10,000 events, 10 s, 50 s",
                  near((1500 - 1000) * 20, 10000) && near(10000 / 1000, 10) && near(10000 / (1000 - 800), 50));
}

void one_server(Checks& checks) {
    checks.section("4. Why waiting explodes near full load");
    const Traffic five = {{0, 10, 15, 25, 40}, {4, 16, 4, 8, 8}};
    checks.report("Lindley by hand: 0, 0, 11, 5, 0; average 3.2 ms at 80% load",
                  fifo_waits(five) == std::vector<double>{0, 0, 11, 5, 0} && near(average(fifo_waits(five)), 3.2) &&
                      near(average(five.service) / 10, 0.8));
    Traffic regular;
    for (int i = 0; i < 1000; ++i) {
        regular.arrive.push_back(10 * i);
        regular.service.push_back(8);
    }
    checks.report("the same load without irregularity: nobody waits", total(fifo_waits(regular)) == 0);
    checks.report("20, 50, 100, 200 and 1,000 ms for a service of 10 ms",
                  near(mm1_time(0.5, 10), 20) && near(mm1_time(0.8, 10), 50) && near(mm1_time(0.9, 10), 100) &&
                      near(mm1_time(0.95, 10), 200) && near(mm1_time(0.99, 10), 1000));

    const Traffic t = make_traffic(0.8, 1, 1, 2000000, 1);
    const std::vector<double> wait = fifo_waits(t);
    const Diary d = watch(t.arrive, departures(t, wait));
    bool turns = true, shares = true, tails = true;
    double at_least = 1;
    for (std::size_t n = 0; n < 15; ++n) {
        turns &= std::abs(d.up[n] - d.down[n]) <= 1;
        shares &= about(d.share(n), 0.2 * std::pow(0.8, static_cast<double>(n)), 0.04);
        tails &= about(at_least, std::pow(0.8, static_cast<double>(n)), 0.04);
        at_least -= d.share(n);
    }
    checks.report("as many steps n → n + 1 as back, at every level", turns);
    checks.report("the share at level n is (1 − ρ)ρⁿ, at least n: ρⁿ", shares && tails, f("P0 = {:.4f}", d.share(0)));
    checks.report("the average number is ρ / (1 − ρ) = 4", about(d.average(), 4, 0.02), f("{:.3f}", d.average()));
    checks.report("ρ = 1/2: 1/2 + 1/4 + 1/8 + ... = 1",
                  near(mean_of(60, [](std::size_t n) { return 60 * std::pow(0.5, static_cast<double>(n) + 1); }), 1));
    std::vector<double> inside = wait;
    for (std::size_t i = 0; i < wait.size(); ++i) inside[i] += t.service[i];
    bool exponential = true;
    for (const double x : {2.0, 5.0, 10.0, 20.0})
        exponential &= about(mean_of(inside.size(), [&](std::size_t i) { return inside[i] > x ? 1.0 : 0.0; }),
                             std::exp(-x / 5), 0.05);
    checks.report("the time inside is exponential with mean W; p99 = 4.6 · W = 23",
                  exponential && near(std::log(100), 4.6, 0.01) && about(percentile(inside, 99), 23, 0.03),
                  f("p99 {:.1f}", percentile(inside, 99)));
    for (const double r : {0.5, 0.9}) {
        const double sim = average(fifo_waits(make_traffic(r, 1, 1, r < 0.8 ? 1000000 : 4000000, 1))) + 1;
        checks.report(f("time inside at {:.0f}% load: {:g} service times", 100 * r, mm1_time(r)),
                      about(sim, mm1_time(r), 0.03), f("{:.2f}", sim));
    }
    // The wait of a request that finds n others inside is n service times on average.
    std::map<int, std::pair<double, int>> seen;
    std::priority_queue<double, std::vector<double>, std::greater<>> leaving;
    for (std::size_t i = 0; i < 400000; ++i) {
        while (!leaving.empty() && leaving.top() <= t.arrive[i]) leaving.pop();
        auto& [sum, count] = seen[static_cast<int>(leaving.size())];
        sum += wait[i];
        ++count;
        leaving.push(t.arrive[i] + inside[i]);
    }
    bool predicts = true, random_eye = true;
    for (int n = 0; n <= 6; ++n) {
        predicts &= near(seen[n].first / seen[n].second, n, 0.05 * std::max(n, 1));
        random_eye &= about(seen[n].second / 400000.0, 0.2 * std::pow(0.8, n), 0.05);
    }
    checks.report("with n requests in front the wait is n · S on average", predicts);
    checks.report("a random arrival finds n others with probability P_n", random_eye);
    const auto limit = [](double r, int K) { return std::pow(r, K) * (1 - r) / (1 - std::pow(r, K + 1)); };
    const double refused = refused_share(0.9, 1, 10, 1000000, 1), overload = refused_share(1.2, 1, 10, 1000000, 2);
    checks.report("room for 10 at 90% load: 5% refused; at 120% it works, too",
                  near(limit(0.9, 10), 0.05, 1e-3) && about(refused, limit(0.9, 10), 0.05) &&
                      about(overload, limit(1.2, 10), 0.03),
                  f("{:.2%} and {:.1%}", refused, overload));
    const double full = refused_share(1, 1, 10, 1000000, 4);
    checks.report("at exactly 100% all 11 levels have the same share: 1/11 refused",
                  near(limit(1 - 1e-7, 10), 1 / 11.0, 1e-6) && about(full, 1 / 11.0, 0.03), f("{:.2%}", full));
    checks.report("45% load: 1.8 · S; your turn: 16 ms and 80 ms",
                  near(mm1_time(0.45), 1.8, 0.02) && near(mm1_time(0.75, 4), 16) && near(mm1_time(0.95, 4), 80));
}

void variability(Checks& checks) {
    checks.section("5. Variability costs time");
    checks.report("jobs of 1, 1, 1, 5 ms: 5/8 · 2.5 + 3/8 · 0.5 = 1.75 ms are left, 1 ms for equal jobs",
                  near(5 / 8.0 * 2.5 + 3 / 8.0 * 0.5, 1.75) && near((3 * 1 + 25) / 4.0 / (2 * 2), 1.75) &&
                      near(4 / (2.0 * 2), 1));
    Random rng(1);
    double rest = 0;
    for (int i = 0; i < 400000; ++i) {
        const double at = rng.uniform(0, 8);
        rest += (at < 3 ? std::ceil(at) : 8) - at;
    }
    checks.report("400,000 random moments agree", near(rest / 400000, 1.75, 0.01), f("{:.3f} ms", rest / 400000));
    checks.report("80% load: 2 ms if equal, 4 ms if exponential, 10 ms with c = 2",
                  near(kingman_wait(0.8, 1, 0), 2) && near(kingman_wait(0.8, 1, 1), 4) &&
                      near(kingman_wait(0.8, 1, 2), 10) && near(kingman_wait(0.8, 1, 1), mm1_time(0.8) - 1));
    for (const double cv : {0.0, 1.0, 2.0}) {
        const double sim = average(fifo_waits(make_traffic(0.8, 1, cv, 2000000, 3)));
        checks.report(f("Pollaczek-Khinchine, service cv {:g}", cv), about(sim, kingman_wait(0.8, 1, cv), 0.03),
                      f("{:.2f}", sim));
    }

    // One job in a hundred is long: only the mean and the average square count, not the shape.
    const auto jobs = [](bool equal, i64 seed) {
        Random gaps(seed), kind(seed + 1);
        Traffic t;
        double now = 0;
        for (int i = 0; i < 2000000; ++i) {
            now += gaps.expovariate(0.25);
            t.arrive.push_back(now);
            t.service.push_back(equal ? 2 : kind.random() < 0.01 ? 101 : 1);
        }
        return average(fifo_waits(t));
    };
    const double unequal = jobs(false, 1), equal = jobs(true, 1), square = (99 + 101.0 * 101) / 100;
    checks.report("99 jobs of 1 ms and one of 101 ms: average square 103, 26 times the wait",
                  near(square, 103) && near(square / 4, 25.75) && about(unequal, 25.75, 0.05) &&
                      about(unequal / equal, 25.75, 0.05),
                  f("{:.1f} ms instead of {:.2f}", unequal, equal));

    // The proof for any arrivals, step by step on simulated numbers.
    for (const auto& [ca, cs, r] : {std::tuple{0.0, 1.0, 0.5}, {2.0, 1.0, 0.5}, {0.5, 0.5, 0.9}}) {
        const Traffic t = make_traffic(r, ca, cs, 1000000, 4);
        const std::vector<double> w = fifo_waits(t);
        std::vector<double> X, I;
        bool one_is_zero = true;
        for (std::size_t i = 1; i < t.size(); ++i) {
            X.push_back(t.service[i - 1] - (t.arrive[i] - t.arrive[i - 1]));
            I.push_back(std::max(0.0, -(w[i - 1] + X.back())));
            one_is_zero &= std::min(w[i], I.back()) < 1e-6;
        }
        const double m = (1 - r) / r, exact = (variance(X) - variance(I)) / (2 * m);
        checks.report(
            f("arrivals cv {:g}, load {:g}: wait or idle time is 0, mean idle m, Wq = (Var X − Var I) / 2m", ca, r),
            one_is_zero && about(average(I), m, 0.03) && about(variance(X), cs * cs + ca * ca / (r * r), 0.03) &&
                about(exact, average(w), 0.05),
            f("{:.3f} and {:.3f}", exact, average(w)));
    }
    bool below = true;
    for (const double ca : {0.0, 0.5, 1.0, 2.0})
        for (const double cs : {0.0, 0.5, 1.0, 2.0})
            for (const double r : {0.3, 0.6, 0.9})
                below &= average(fifo_waits(make_traffic(r, ca, cs, r < 0.9 ? 100000 : 500000, 9))) <=
                         1.03 * kingman_limit(r, ca, cs) + 1e-9;
    checks.report("the proven limit holds for 48 kinds of traffic", below);
    // {arrival cv, load, simulated, Kingman, limit} as printed in the README
    for (const auto& [ca, r, sim, formula, limit] : {std::tuple{0.0, 0.5, 0.25, 0.50, 0.50},
                                                     {0.0, 0.9, 4.2, 4.5, 4.5},
                                                     {2.0, 0.5, 3.4, 2.5, 8.5},
                                                     {2.0, 0.9, 23.0, 22.5, 26.7}}) {
        const double measured = average(fifo_waits(make_traffic(r, ca, 1, r < 0.8 ? 1000000 : 3000000, 2)));
        checks.report(f("table: arrivals cv {:g}, {:.0f}% load", ca, 100 * r),
                      about(measured, sim, 0.04) && near(kingman_wait(r, ca, 1), formula, 0.05) &&
                          near(kingman_limit(r, ca, 1), limit, 0.05),
                      f("{:.2f}", measured));
    }
    // The same load and the same cv of the gaps (2), but bursts of another shape. The services are exponential.
    const auto mixed = [](double r, Random& rng) {
        const double p = (1 + std::sqrt(0.6)) / 2;
        return rng.expovariate(2 * r * (rng.random() < p ? p : 1 - p));
    };
    const auto groups = [](double r, Random& rng) {
        return rng.random() < 0.8 ? 0 : 5 / r;
    };  // on average five requests at the same moment
    const auto wait_with = [](double r, auto gap) {
        Random gaps(6), services(7);
        Traffic t;
        double now = 0;
        for (int i = 0; i < 2000000; ++i) {
            now += gap(r, gaps);
            t.arrive.push_back(now);
            t.service.push_back(services.expovariate(1));
        }
        return average(fifo_waits(t));
    };
    const double mixed50 = wait_with(0.5, mixed), groups50 = wait_with(0.5, groups), mixed90 = wait_with(0.9, mixed),
                 groups90 = wait_with(0.9, groups);
    checks.report("two other kinds of bursts with cv 2: 2.2 and 5.3 at 50% load, 22 and 25 at 90%",
                  about(mixed50, 2.16, 0.03) && about(groups50, 5.28, 0.03) && about(mixed90, 22.4, 0.08) &&
                      about(groups90, 24.9, 0.08),
                  f("{:.2f}, {:.2f}, {:.1f}, {:.1f}", mixed50, groups50, mixed90, groups90));
    bool close = true, rough = true;
    std::string errors;
    for (const auto& [ca, cs] : {std::pair{1.0, 0.0}, {1.0, 2.0}, {0.0, 0.5}, {0.0, 2.0}, {2.0, 0.0}, {3.0, 1.0}}) {
        const double off = average(fifo_waits(make_traffic(0.8, ca, cs, 1000000, 3, 4), 4)) /
                               (pool_wait(4, 3.2) * (ca * ca + cs * cs) / 2) -
                           1;
        if (ca == 1)
            close &= std::abs(off) < 0.05;
        else {
            rough &= std::abs(off) > 0.10 && std::abs(off) < 0.45;
            errors += f(" {:+.0%}", off);
        }
    }
    checks.report("Allen-Cunneen, 4 servers at 80%: within 5% for random arrivals, 10% to 45% off for others",
                  close && rough, errors);
    checks.report("your turn: 6, 12 and 60 ms", near(kingman_wait(0.75, 1, 0, 4), 6) &&
                                                    near(kingman_wait(0.75, 1, 1, 4), 12) &&
                                                    near(kingman_wait(0.75, 1, 3, 4), 60));
}

void pools(Checks& checks) {
    checks.section("6. Many servers and pooling");
    checks.report("two servers, one busy on average: 1/3 must wait, mean wait S/3",
                  near(erlang_c(2, 1), 1 / 3.0) && near(pool_wait(2, 1), 1 / 3.0));
    bool same = true;
    for (const int c : {1, 2, 5, 11, 20, 40})
        for (const double part : {0.1, 0.5, 0.9, 0.99})
            same &= about(erlang_c(c, part * c), erlang_c_by_hand(c, part * c), 1e-9) &&
                    about(
                        erlang_b(c, part * c),
                        std::pow(part * c, c) / factorial(c) /
                            [&] {
                                double s = 0;
                                for (int n = 0; n <= c; ++n) s += std::pow(part * c, n) / factorial(n);
                                return s;
                            }(),
                        1e-9);
    checks.report("the step-by-step way gives the formulas of Erlang B and C", same);
    // {connections, load %, must wait %, mean wait in ms} as printed in the README
    for (const auto& [c, busy, must, ms] : {std::tuple{11, 91.0, 68.0, 3.4},
                                            {12, 83.0, 45.0, 1.1},
                                            {15, 67.0, 10.0, 0.10},
                                            {17, 59.0, 3.1, 0.02},
                                            {19, 53.0, 0.8, 0.004}})
        checks.report(f("10 busy, {} connections: {:g}% must wait, {:g} ms", c, must, ms),
                      near(1000.0 / c, busy, 0.5) && near(100 * erlang_c(c, 10), must, must < 5 ? 0.05 : 0.5) &&
                          near(pool_wait(c, 10, 5), ms,
                               ms < 0.01 ? 5e-4
                               : ms < 1  ? 5e-3
                                         : 0.05));
    for (const int c : {12, 15}) {
        const Traffic t = make_traffic(10.0 / c, 1, 1, 2000000, 5, c);
        const std::vector<double> wait = fifo_waits(t, c);
        const Diary d = watch(t.arrive, departures(t, wait));
        bool turns = true, neighbours = true;
        for (std::size_t n = 0; n < static_cast<std::size_t>(c) + 6; ++n) {
            turns &= std::abs(d.up[n] - d.down[n]) <= 1;
            if (n > 2)
                neighbours &= about(d.share(n + 1) / d.share(n),
                                    10 / std::min(static_cast<double>(n) + 1, static_cast<double>(c)), 0.06);
        }
        checks.report(f("simulated pool of {}: steps balance, P(n+1) = a / (n + 1) · P(n), then ρ", c),
                      turns && neighbours);
        checks.report(f("simulated pool of {}: share that waits, mean wait", c),
                      about(share_waiting(wait), erlang_c(c, 10), 0.03) && about(average(wait), pool_wait(c, 10), 0.05),
                      f("{:.1%}, {:.4f} S", share_waiting(wait), average(wait)));
    }
    // {busy, beta, servers, must wait %} as printed in the README
    for (const auto& [a, beta, c, must] : {std::tuple{10.0, 1.0, 14, 17.0},
                                           {10.0, 2.0, 17, 3.1},
                                           {100.0, 1.0, 110, 24.0},
                                           {100.0, 2.0, 120, 3.3},
                                           {1000.0, 1.0, 1032, 22.0},
                                           {1000.0, 2.0, 1064, 2.7}})
        checks.report(f("{:g} busy, β = {:g}: {} servers, {:g}% must wait", a, beta, c, must),
                      static_cast<int>(std::ceil(a + beta * std::sqrt(a))) == c &&
                          near(100 * erlang_c(c, a), must, must < 5 ? 0.05 : 0.5));
    checks.report("load at β = 2: 59%, 83%, 94%; spare servers 64 against 100 · 7 = 700",
                  near(10 / 17.0, 0.59, 5e-3) && near(100 / 120.0, 0.83, 5e-3) && near(1000 / 1064.0, 0.94, 5e-3));
    const auto large = [](double beta) {
        return 1 / (1 + beta * normal_cdf(beta) * std::sqrt(2 * std::acos(-1.0)) * std::exp(beta * beta / 2));
    };
    checks.report("very large pools approach the curve in the picture",
                  near(erlang_c(1000000 + 1000, 1000000), large(1), 1e-3) &&
                      near(erlang_c(1000000 + 2000, 1000000), large(2), 1e-3),
                  f("{:.4f}", large(1)));
    double weight = std::exp(-10.0), mean = 0, square = 0;
    for (int n = 1; n < 100; ++n) {
        weight *= 10.0 / n;
        mean += n * weight;
        square += n * n * weight;
    }
    checks.report("enough servers for everybody: 10 ± √10 are busy", near(mean, 10) && near(square - mean * mean, 10));
    const double refused = refused_share(1, 2, 2, 1000000, 3);
    checks.report("no waiting line: 1/5 refused with two servers",
                  near(erlang_b(2, 1), 0.2) && about(refused, 0.2, 0.02), f("{:.3f}", refused));
    checks.report("100 servers at 90%: 22% wait, 0.02 S; 10 servers: 67%, 0.67 S; one server: 9 S",
                  near(erlang_c(100, 90), 0.22, 5e-3) && near(pool_wait(100, 90), 0.022, 5e-4) &&
                      near(erlang_c(10, 9), 0.67, 5e-3) && near(pool_wait(10, 9), 0.67, 5e-3) &&
                      near(pool_wait(1, 0.9), 9));
    const double beta = 7 / std::sqrt(10);
    checks.report("your turn: β = 2.2, 29.8; 30 → 2.5%, 34 → 0.3%, 27 → 10%",
                  near(beta, 2.2, 0.02) && near(20 + 2.2 * std::sqrt(20), 29.8, 0.05) &&
                      near(erlang_c(30, 20), 0.025, 5e-4) && near(erlang_c(34, 20), 0.003, 5e-4) &&
                      near(erlang_c(27, 20), 0.10, 5e-3));
    bool wins = true;
    for (int c = 2; c <= 64; c *= 2)
        for (const double r : {0.3, 0.6, 0.9}) wins &= pool_wait(c, r * c) < pool_wait(c / 2, r * c / 2);
    checks.report("at the same load the larger pool always waits less", wins);
}

void limits(Checks& checks) {
    checks.section("7. Rate limits and bursts");
    TokenBucket bucket(1, 3);
    Gcra gcra(1, 3);
    std::vector<double> before, full;
    std::vector<bool> answers, same;
    for (const double now : {0.0, 0.0, 0.0, 0.0, 1.5, 1.5, 4.0}) {
        before.push_back(bucket.tokens(now));
        answers.push_back(bucket.allow(now));
        same.push_back(gcra.allow(now));
        full.push_back(gcra.full_at());
    }
    checks.report("the example: 3, 2, 1, 0, 1.5, 0.5, 3 tokens; the 4th and the 6th are refused",
                  before == std::vector<double>{3, 2, 1, 0, 1.5, 0.5, 3} &&
                      answers == std::vector<bool>{true, true, true, false, true, false, true});
    checks.report("GCRA decides the same with one number",
                  same == answers && full == std::vector<double>{1, 2, 3, 3, 4, 4, 5});
    checks.report("the API: 120 in one second, 1,020 in ten", near(20 + 100 * 1, 120) && near(20 + 100 * 10, 1020));

    Random rng(1);
    bool agree = true, bounded = true, short_queue = true;
    double fullest = 0;
    for (int run = 0; run < 40; ++run) {
        // Times and rates are multiples of 1/64, so the two limiters calculate without rounding.
        const double rate = static_cast<double>(1 << rng.randint(0, 6)),
                     burst = static_cast<double>(rng.randint(1, 30)), mu = rate * 1.5;
        TokenBucket a(rate, burst);
        Gcra b(rate, burst);
        std::vector<double> accepted;
        double now = 0, free_at = 0;
        for (int i = 0; i < 600; ++i) {
            now += rng.random() < 0.5 ? 0 : static_cast<double>(rng.randint(0, 200)) / 64 / rate;
            const bool ok = a.allow(now);
            agree &= ok == b.allow(now);
            if (!ok) continue;
            accepted.push_back(now);
            free_at = std::max(free_at, now) + 1 / mu;
            short_queue &= (free_at - now) * mu <= burst + 1e-9;  // work in the server, counted in requests
        }
        for (std::size_t i = 0; i < accepted.size(); ++i)
            for (std::size_t j = i; j < accepted.size(); ++j) {
                const double count = static_cast<double>(j - i + 1), most = burst + rate * (accepted[j] - accepted[i]);
                bounded &= count <= most + 1e-9;
                fullest = std::max(fullest, count / most);
            }
    }
    checks.report("token bucket and GCRA agree on 24,000 random requests", agree);
    checks.report("every interval passes at most b + r · t, and the limit is reached", bounded && near(fullest, 1));
    checks.report("behind the bucket a faster server is done with every request after b / μ; 20 / 150 = 0.13 s",
                  short_queue && near(20 / 150.0, 0.13, 5e-3));
    double last = -1, longest = 0, closest = 1;  // a leaky bucket for 5 requests; one leaves every 0.1 s
    double now = 0;
    for (int i = 0; i < 100000; ++i) {
        now += rng.random() < 0.5 ? 0 : rng.expovariate(12);
        const double leave = std::max(now, last + 0.1);
        if (leave - now > 5 / 10.0) continue;  // full
        closest = std::min(closest, leave - last);
        longest = std::max(longest, leave - now);
        last = leave;
    }
    checks.report("a leaky bucket: requests leave at least 1 / r apart and wait at most b / r",
                  closest > 0.1 - 1e-6 && longest <= 0.5 && longest > 0.49,
                  f("{:.3f} s apart, longest wait {:.2f} s", closest, longest));
    checks.report("a full minute in the bucket lets 120,000 through; your turn: b = 50, 6,050 per minute",
                  near(60000 + 60000, 120000) && near(50 + 100, 150) && near(50 + 100 * 60, 6050));
}

void order(Checks& checks) {
    checks.section("8. Order, priority and fairness");
    const Traffic four = {{0, 1, 2, 3}, {4, 4, 4, 4}};
    const std::vector<double> fifo = fifo_waits(four), lifo = newest_first(four);
    const auto in_time = [](const std::vector<double>& w) {
        return std::count_if(w.begin(), w.end(), [](double x) { return x <= 2; });
    };
    checks.report("four requests: waits 0, 3, 6, 9 and 0, 11, 6, 1, both 4.5 s on average",
                  fifo == std::vector<double>{0, 3, 6, 9} && lifo == std::vector<double>{0, 11, 6, 1} &&
                      near(average(fifo), 4.5) && near(average(lifo), 4.5));
    checks.report("within 2 s: 1 request in time against 2", in_time(fifo) == 1 && in_time(lifo) == 2);

    // The proof: give out the lengths in the order in which requests start. Then both servers are busy at the same
    // moments.
    const Traffic t = make_traffic(0.8, 1, 1, 1000000, 1);
    const std::vector<double> old_first = fifo_waits(t), new_first = newest_first(t);
    const auto ends = [](const Traffic& traffic, bool newest) {
        std::vector<double> line, end;
        double now = 0;
        for (std::size_t next = 0, started = 0; started < traffic.size(); ++started) {
            if (line.empty()) now = std::max(now, traffic.arrive[next]);
            for (; next < traffic.size() && traffic.arrive[next] <= now; ++next) line.push_back(traffic.arrive[next]);
            if (newest)
                line.pop_back();
            else
                line.erase(line.begin());
            now += traffic.service[started];
            end.push_back(now);
        }
        return end;
    };
    const Traffic part = make_traffic(0.8, 1, 1, 50000, 2);
    checks.report("lengths decided at the start: both orders finish at exactly the same moments",
                  ends(part, false) == ends(part, true));
    checks.report("a million requests: the same average, p99 of 22 against 62",
                  about(average(new_first), average(old_first), 0.01) && near(percentile(old_first, 99), 22, 0.5) &&
                      near(percentile(new_first, 99), 62, 1),
                  f("{:.2f} and {:.2f}", average(old_first), average(new_first)));
    checks.report("most requests wait less with newest first",
                  mean_of(9, [&](std::size_t i) {
                      return percentile(new_first, 10.0 * static_cast<double>(i + 1)) <=
                                     percentile(old_first, 10.0 * static_cast<double>(i + 1))
                                 ? 1.0
                                 : 0.0;
                  }) == 1);
    checks.report("10 s and 1 s: average wait 5 s or 0.5 s", near((0 + 10) / 2.0, 5) && near((0 + 1) / 2.0, 0.5));

    const auto cobham = [](double r1, double r, double R) {
        return std::pair(r * R / (1 - r1), r * R / ((1 - r1) * (1 - r)));
    };
    const auto [w1, w2] = cobham(0.2, 0.8, 1);
    checks.report("priority: 1 s and 5 s instead of 4 s; 0.2 · 1 + 0.6 · 5 = 0.8 · 4",
                  near(w1, 1) && near(w2, 5) && near(0.2 * w1 + 0.6 * w2, 0.8 * 4));
    bool conserved = true;
    for (double r1 = 0.05; r1 < 0.9; r1 += 0.05)
        for (double r2 = 0.05; r1 + r2 < 0.99; r2 += 0.05) {
            const auto [a, b] = cobham(r1, r1 + r2, 1.7);
            conserved &= near(r1 * a + r2 * b, (r1 + r2) * (r1 + r2) * 1.7 / (1 - r1 - r2), 1e-9);
        }
    checks.report("Cobham's formula keeps the sum of load × wait for all loads", conserved);
    Random coin(9);
    std::vector<double> key;
    std::vector<bool> urgent;
    for (std::size_t i = 0; i < t.size(); ++i) {
        urgent.push_back(coin.random() < 0.25);
        key.push_back(static_cast<double>(i) + (urgent.back() ? 0 : 1e9));
    }
    const std::vector<double> wait = waits_by_key(t, key);
    double first = 0, second = 0;
    const auto count = static_cast<double>(std::count(urgent.begin(), urgent.end(), true));
    for (std::size_t i = 0; i < wait.size(); ++i) (urgent[i] ? first : second) += wait[i];
    checks.report("a million requests with priorities agree",
                  about(first / count, 1, 0.03) && about(second / (static_cast<double>(wait.size()) - count), 5, 0.03),
                  f("{:.2f} s and {:.2f} s", first / count, second / (static_cast<double>(wait.size()) - count)));

    checks.report("fair shares: 2, 3, 5 and with weights 3, 3, 6",
                  fair_shares(10, {2, 3, 8}) == std::vector<double>{2, 3, 5} &&
                      fair_shares(12, {9, 9, 9}, {1, 1, 2}) == std::vector<double>{3, 3, 6});
    checks.report("your turn: 1, 5, 5, 5", fair_shares(16, {1, 5, 9, 9}) == std::vector<double>{1, 5, 5, 5});
    bool fair = true;
    for (int run = 0; run < 2000; ++run) {
        std::vector<double> want(static_cast<std::size_t>(coin.randint(1, 8))), weight(want.size());
        for (std::size_t i = 0; i < want.size(); ++i) {
            want[i] = coin.uniform(0.1, 10);
            weight[i] = coin.uniform(0.5, 3);
        }
        const double capacity = coin.uniform(1, 40);
        const std::vector<double> got = fair_shares(capacity, want, weight);
        double top = 0;
        for (std::size_t i = 0; i < got.size(); ++i) top = std::max(top, got[i] / weight[i]);
        fair &= near(total(got), std::min(capacity, total(want)), 1e-9);
        for (std::size_t i = 0; i < got.size(); ++i)
            fair &=
                near(got[i], want[i], 1e-9) || near(got[i] / weight[i], top, 1e-9);  // satisfied, or nobody has more
    }
    checks.report("max-min: everybody is satisfied or stands at the highest level (2,000 cases)", fair);

    std::vector<double> schedule, loop;
    for (int i = 0; i < 1000; ++i) schedule.push_back(i < 100 ? 1000 - 10 * i : 1);
    for (int i = 0; i < 901; ++i) loop.push_back(i == 0 ? 1000 : 1);
    checks.report("a freeze of 1 s: p99 of 1 ms for the closed loop, 900 ms on a schedule",
                  near(percentile(loop, 99), 1) && near(percentile(schedule, 99), 900, 0.5));
    double now = 0, free_at = 0;
    int left = 0;
    const int n = 1000000;
    for (int i = 0; i < n; ++i) {
        now += coin.expovariate(1.2);
        if (coin.expovariate(0.1) < free_at - now)
            ++left;
        else
            free_at = std::max(free_at, now) + coin.expovariate(1);
    }
    checks.report("clients that give up keep a load of 120% finite; at least 17% leave",
                  near(1 - 1 / 1.2, 0.17, 5e-3) && static_cast<double>(left) / n > 1 - 1 / 1.2 &&
                      static_cast<double>(left) / n < 0.3,
                  f("{:.1%} leave", static_cast<double>(left) / n));
}

void practice(Checks& checks) {
    checks.section("9. Mixed practice and interview check");
    checks.report("1-3: 12 requests, 25 minutes, 67%",
                  near(300 * 0.04, 12) && near(5 / 0.2, 25) && near(1 - 1 / 3.0, 0.67, 5e-3));
    checks.report("4: 50% busy at 90% hits, 100% at 80%",
                  near(10000 * 0.1 * 0.002 / 4, 0.5) && near(10000 * 0.2 * 0.002 / 4, 1));
    checks.report("5: mean 2, average square 13, 3.25 ms against 1 ms",
                  near(0.9 + 0.1 * 11, 2) && near(0.9 + 0.1 * 121, 13) && near(13 / 4.0, 3.25));
    checks.report("6: 78% busy, 4.5 instead of 3.3, 35% slower",
                  near(7 / 9.0, 0.78, 5e-3) && near(mm1_time(7 / 9.0), 4.5, 0.01) && near(mm1_time(0.7), 3.3, 0.05) &&
                      near(mm1_time(7 / 9.0) / mm1_time(0.7), 1.35, 1e-3));
    checks.report("7-8: 1.2 s; 120 attempts per second", near(30 / 25.0, 1.2) && near(60 / (1 - 0.5), 120));
    checks.report("9: 30 times as long", near(pool_wait(10, 9) / pool_wait(100, 90), 30, 1));
    checks.report("10: 500 and 50 requests per second", near(50 / 0.1, 500) && near(50 / 1.0, 50));
    checks.report("interview: 40 minutes; 17 to 20 connections; 3% and under 1%",
                  near(10 / 0.25, 40) && std::ceil(10 + 2 * std::sqrt(10)) == 17 &&
                      std::ceil(10 + 3 * std::sqrt(10)) == 20 && near(erlang_c(17, 10), 0.03, 2e-3) &&
                      erlang_c(19, 10) < 0.01 && erlang_c(18, 10) > 0.01);
}

}  // namespace

int main() {
    Checks checks("Queueing");
    load(checks);
    little(checks);
    backlogs(checks);
    one_server(checks);
    variability(checks);
    pools(checks);
    limits(checks);
    order(checks);
    practice(checks);
    return checks.finish();
}
