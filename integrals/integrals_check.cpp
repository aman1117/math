/// Checks every formula and every number of integrals/README.md: by hand, by adding up thin strips, by
/// listing all cases, or by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <numeric>

#include "common/check.hpp"
#include "common/stats.hpp"
#include "integrals/areas.hpp"

using namespace integrals;

namespace {

constexpr double PI = std::numbers::pi, E = std::numbers::e;

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// The same up to a relative error.
bool about(double a, double b, double relative) { return std::abs(a - b) <= relative * std::abs(b); }
/// Every value of `got` is within `tolerance` of the value in the README.
bool all_near(const std::vector<double>& got, const std::vector<double>& text, double tolerance = 1e-9) {
    bool ok = got.size() == text.size();
    for (std::size_t i = 0; ok && i < got.size(); ++i) ok = near(got[i], text[i], tolerance);
    return ok;
}
double slope(const Fn& fn, double x, double h = 1e-5) { return (fn(x + h) - fn(x - h)) / (2 * h); }
/// The area by many thin strips: the referee for every formula.
double area(const Fn& fn, double a, double b, i64 strips = 2000) { return simpson(fn, a, b, strips); }

/// A queue, second by second: it is empty at the start and never gets below 0.
double queue_after(const Fn& arrivals, double capacity, int seconds) {
    double queue = 0;
    for (int s = 0; s < seconds; ++s) queue = std::max(0.0, queue + arrivals(s + 0.5) - capacity);
    return queue;
}

/// The same as simulate_refresh(), but it asks every single request. Slow and simple: the referee.
Refresh ask_every_request(const EarlyRefresh& x, Random& rng) {
    const auto starts = [&](double left) { return left <= 0 || rng.random() < std::exp(-left / x.fade()); };
    double left = x.fade() * (std::max(0.0, std::log(x.rate * x.fade())) + 8);
    do left -= rng.expovariate(x.rate);
    while (!starts(left));
    Refresh r{left, 0, left <= 0};
    for (double t = rng.expovariate(x.rate); t < x.recompute; t += rng.expovariate(x.rate))
        r.others += starts(left - t);
    return r;
}

/// Share of the time during which the copy of a page is fresh. The page changes at random moments, once a
/// day on average, and the crawler comes back every `interval` days.
double fresh_share(double interval, int visits, Random& rng) {
    double fresh = 0, next_change = rng.expovariate(1);
    for (int v = 0; v < visits; ++v) {
        const double visit = v * interval;
        while (next_change <= visit) next_change += rng.expovariate(1);
        fresh += std::min(interval, next_change - visit);
    }
    return fresh / (visits * interval);
}

/// The leaf pages of a B-tree after many inserts with random keys: their average fill, and the share of them
/// that are less than 3/4 full. A full page is split into two halves.
std::pair<double, double> btree_fill(int inserts, std::size_t room, Random& rng) {
    std::map<double, std::vector<double>> pages;  // smallest possible key of a page -> its keys, sorted
    pages[0] = {};
    for (int i = 0; i < inserts; ++i) {
        const double key = rng.random();
        std::vector<double>& page = std::prev(pages.upper_bound(key))->second;
        page.insert(std::upper_bound(page.begin(), page.end(), key), key);
        if (page.size() <= room) continue;
        const auto middle = page.begin() + static_cast<std::ptrdiff_t>(page.size() / 2);
        std::vector<double> right(middle, page.end());
        page.erase(middle, page.end());
        pages[right.front()] = std::move(right);
    }
    double below = 0;
    for (const auto& [from, page] : pages) below += 4 * page.size() < 3 * room;
    return {static_cast<double>(inserts) / static_cast<double>(pages.size() * room),
            below / static_cast<double>(pages.size())};
}

/// Writes that are still on their way when the region dies: 1,000 per second, each with a random delay.
double lost_writes(const std::function<double()>& delay, int crashes) {
    i64 lost = 0;
    for (int c = 0; c < crashes; ++c)
        for (int i = 0; i < 40000; ++i) lost += delay() > (i + 0.5) / 1000;  // sent (i + 0.5) ms before the crash
    return static_cast<double>(lost) / crashes;
}

}  // namespace

int main() {
    Checks checks("Integrals");
    Random rng(0);

    checks.section("1. Area and accumulation");
    checks.report("the easy pieces: 2.88, 14.40 and 4.32 million",
                  near(100 * 8 * 3600, 2.88e6) && near(500 * 8 * 3600, 14.4e6) && near(300 * 4 * 3600, 4.32e6) &&
                      near(3600 * area(requests_per_second, 20, 23.9999999), 4.32e6, 1));
    checks.report("the dashboard at 8:00, 9:00, ... shows 100, 125, 200, 325, 500",
                  all_near({morning(0), morning(1), morning(2), morning(3), morning(4)}, {100, 125, 200, 325, 500}) &&
                      requests_per_second(10) == 200 && requests_per_second(23) == 200);
    std::vector<double> low, high;
    bool column = true;
    for (const i64 n : {4, 16, 240, 14400}) {
        low.push_back(3600 * left_edge(morning, 0, 4, n));
        high.push_back(3600 * right_edge(morning, 0, 4, n));
        column &= near(high.back() - low.back(), 400 * 4 * 3600.0 / static_cast<double>(n), 1e-3);
    }
    checks.report(
        "at least 2,700,000, 3,183,750, 3,348,017, 3,359,800",
        all_near(low, {2700000, 3183750, 3348017, 3359800}, 0.5) && near((100 + 125 + 200 + 325) * 3600, 2.7e6));
    checks.report(
        "at most 4,140,000, 3,543,750, 3,372,017, 3,360,200",
        all_near(high, {4140000, 3543750, 3372017, 3360200}, 0.5) && near((125 + 200 + 325 + 500) * 3600, 4.14e6));
    checks.report("their difference is 400 per second × one strip: 1.44 million, then 400",
                  column && near(400 * 3600, 1.44e6));
    bool any_rising = true;
    const std::vector<Fn> rising = {[](double x) { return x * x * x; }, [](double x) { return std::sqrt(x); },
                                    [](double x) { return x < 1 ? 0.0 : 3.0; }, [](double x) { return -std::exp(-x); }};
    for (const Fn& fn : rising)
        for (const i64 n : {1, 3, 10, 77})
            any_rising &= near(right_edge(fn, 0, 2, n) - left_edge(fn, 0, 2, n),
                               (fn(2) - fn(0)) * 2 / static_cast<double>(n), 1e-9);
    checks.report("the column is there for other rising curves, too, even with a jump", any_rising);
    const double day = 3600 * (area(requests_per_second, 0, 8) + area(requests_per_second, 8, 12) +
                               area(requests_per_second, 12, 20) + area(requests_per_second, 20, 24 - 1e-9));
    checks.report("the climb: 933.3 × 3,600 = 3.36 million; the whole day: 24.96 million",
                  near(area(morning, 0, 4), 933.3, 0.05) && near(3600 * area(morning, 0, 4), 3.36e6, 1e-3) &&
                      near(day, 24.96e6, 1),
                  f("{:,.0f}", day));
    double loop = 0;
    const int thin = 1000000;
    for (int i = 0; i < thin; ++i) loop += morning(i * 4.0 / thin) * (4.0 / thin);
    checks.report("the loop of the README settles at 933.3", near(loop, 933.3, 0.05), f("{:.3f}", loop));
    const Fn wave = [](double x) { return std::sin(x); };
    checks.report(
        "areas side by side add up, and below 0 they count as minus",
        near(area(wave, 0, 5), area(wave, 0, 2) + area(wave, 2, 5), 1e-9) && near(area(wave, PI, 2 * PI), -2, 1e-9));
    const std::vector<Moment> queue = queue_over_day(400, 0, 36);
    const auto longest = std::max_element(queue.begin(), queue.end(),
                                          [](const Moment& a, const Moment& b) { return a.queue < b.queue; });
    const auto begins = std::find_if(queue.begin(), queue.end(), [](const Moment& m) { return m.queue > 0; });
    const auto gone = std::find_if(longest, queue.end(), [](const Moment& m) { return m.queue == 0; });
    checks.report("the queue begins at 11:28, is longest at 21:00 and empty at 1:25",
                  time_of_day(begins->hour) == "11:28" && time_of_day(longest->hour) == "21:00" &&
                      time_of_day(gone->hour) == "1:25" && gone->hour > 24,
                  f("{:,.0f} jobs", longest->queue));
    const Fn climb_area = curve("morning").area_so_far;
    const double cross = std::sqrt(12),
                 by_hand = climb_area(4) - climb_area(cross) - 400 * (4 - cross) + 100 * 8 + 100 / 2.0;
    checks.report(
        "3.15 million, most of it the rectangle 100 × 8 h = 2.88 million",
        near(longest->queue, 3.15e6, 5e3) && near(3600 * by_hand, longest->queue, 2) && 100 * 8 * 3600 == 2880000);
    const double green =
        3600 * (400 * (gone->hour - 21) - area(requests_per_second, 21, 24 - 1e-9) - 100 * (gone->hour - 24));
    checks.report("the green area is as large as the orange one", about(green, longest->queue, 1e-4),
                  f("{:,.0f}", green));
    checks.report("average of the day 289 per second; the queue grows for more than 9 hours",
                  near(day / 86400, 289, 0.5) && longest->hour - begins->hour > 9);
    const std::vector<double> come = {0, 1, 4, 5, 7}, leave = {3, 5, 6, 10, 8};
    std::vector<std::pair<double, int>> events;
    for (const double t : come) events.push_back({t, 1});
    for (const double t : leave) events.push_back({t, -1});
    std::sort(events.begin(), events.end());
    double inside = 0, last = 0, under = 0, stay = 0;
    for (const auto& [now, change] : events) {
        under += inside * (now - last);
        last = now;
        inside += change;
    }
    for (std::size_t i = 0; i < come.size(); ++i) stay += leave[i] - come[i];
    checks.report("area += inside · (now − last event) adds up all the time spent inside",
                  near(under, stay) && near(under, 15));
    checks.report("7,794 / 6,048 server-months: 29% more", near(7794.0 / 6048, 1.29, 5e-3));
    double five = 0, one = 0;
    for (int i = 0; i < 288; ++i) five += requests_per_second((i + 0.5) / 12);
    for (int i = 0; i < 1440; ++i) one += requests_per_second((i + 0.5) / 60);
    checks.report("288 points add up to 83,200, and × 300 s to 24.96 million; 1,440 points to 5 times as much",
                  near(five, 83200, 5) && near(five * 300, 24.96e6, 2e3) && about(one / five, 5, 1e-4),
                  f("{:,.1f}", five));
    const Fn ramp = [](double s) { return 800 + 400 * s / 600; };
    checks.report("your turn: 600,000 jobs arrive, the workers can do 600,000, and still 30,000 wait",
                  near(area(ramp, 0, 600), 600000, 1e-3) && near(queue_after(ramp, 1000, 600), 30000, 1) &&
                      300 * 200 / 2 == 30000);
    checks.report("quick test: 200 per second for a minute are 12,000", 200 * 60 == 12000);

    checks.section("2. Undoing the derivative");
    const EarlyRefresh cache;
    checks.report("3.4 starts per second at 1 s, 9.2 at 0.8 s: between 0.7 and 1.8 others",
                  near(cache.starts_per_second(1), 3.4, 0.05) && near(cache.starts_per_second(0.8), 9.2, 0.05) &&
                      near(0.2 * 3.4, 0.7, 0.05) && near(0.2 * 9.2, 1.8, 0.05));
    const Fn line = [](double t) { return 2 * t; }, square = [](double t) { return t * t; };
    bool triangle = true;
    for (int t = 0; t <= 4; ++t) triangle &= near(t == 0 ? 0 : area(line, 0, t), t * t) && near(t * line(t) / 2, t * t);
    checks.report("the area under 2t up to t is t²: 0, 1, 4, 9, 16", triangle);
    checks.report("one strip more at t = 3: 7, 0.61, 0.0601, per second 7, 6.1, 6.01",
                  all_near({square(4) - 9, square(3.1) - 9, square(3.01) - 9}, {7, 0.61, 0.0601}, 1e-9) &&
                      near((square(3.1) - 9) / 0.1, 6.1, 1e-9) && near((square(3.01) - 9) / 0.01, 6.01, 1e-9) &&
                      near(line(3.01), 6.02));
    checks.report("a strip on the left of 3 also lies between low and high: 5.98, 5.99, 6",
                  near(line(2.99), 5.98) && near((9 - square(2.99)) / 0.01, 5.99, 1e-9));
    checks.report("the area from 1 to 3 is 8", near(area(line, 1, 3), 8) && square(3) - square(1) == 8);
    bool slopes = true, areas = true;
    std::vector<std::pair<Fn, Fn>> table = {{[](double) { return 7.0; }, [](double x) { return 7 * x; }},
                                            {[](double x) { return 1 / x; }, [](double x) { return std::log(x); }}};
    for (const double n : {-3.0, -2.0, -0.5, 0.5, 1.0, 2.0, 3.0})
        table.push_back(
            {[n](double x) { return std::pow(x, n); }, [n](double x) { return std::pow(x, n + 1) / (n + 1); }});
    for (const double k : {-5.0, -0.4, 0.693, 2.0})
        table.push_back({[k](double x) { return std::exp(k * x); }, [k](double x) { return std::exp(k * x) / k; }});
    table.push_back(
        {[](double x) { return 3 * x * x + std::exp(x); }, [](double x) { return x * x * x + std::exp(x); }});
    for (const auto& [fn, F] : table) {
        for (const double x : {0.7, 1.3, 2.1}) slopes &= about(slope(F, x), fn(x), 1e-6);
        areas &= about(area(fn, 0.5, 2.5), F(2.5) - F(0.5), 1e-8);
    }
    checks.report("every antiderivative of the table has the right slope", slopes, f("{} functions", table.size()));
    checks.report("F(b) − F(a) is the area by 2,000 strips", areas);
    bool known = true;
    for (const Curve& c : curves())
        known &= near(midpoint(c.height, c.from, c.to, 200000), c.area_so_far(c.to) - c.area_so_far(c.from), 1e-4);
    checks.report("also for the curves of areas.hpp, with a root and a jump among them", known);
    checks.report("the climb again: 400 + 533.3 = 933.3",
                  near(climb_area(4), 933.3, 0.05) && near(25.0 / 3 * 64, 533.3, 0.05) && climb_area(0) == 0);
    checks.report("the cache: −0.67 + 1.83 = 1.16",
                  near(-100 * std::exp(-5), -0.67, 5e-3) && near(100 * std::exp(-4), 1.83, 5e-3) &&
                      near(cache.starts_between(1, 0.8), 1.16, 5e-3) &&
                      near(area([&](double u) { return cache.starts_per_second(u); }, 0.8, 1),
                           cache.starts_between(1, 0.8), 1e-9));
    double started = 0;
    const int refreshes = 200000;
    for (int i = 0; i < refreshes; ++i)
        for (double t = rng.expovariate(500); t < 0.2; t += rng.expovariate(500))
            started += rng.random() < std::exp(-(1 - t) / 0.2);
    checks.report("200,000 simulated refreshes that start 1 s before the end: 1.16 others",
                  near(started / refreshes, 1.158, 0.015), f("{:.3f}", started / refreshes));
    bool halves = true;
    const std::vector<Fn> climbs = {[](double x) { return x * x * (3 - 2 * x); },
                                    [](double x) { return x + 0.4 * std::sin(6 * PI * x); },
                                    [](double x) { return std::sqrt(x); }};
    for (const Fn& D :
         climbs) {  // each rises by 1 from 0 to 1: halve the way 20 times and keep a half with enough rise
        double a = 0, b = 1;
        for (int k = 0; k < 20; ++k) {
            const double m = (a + b) / 2, need = (b - a) / 2;
            (D(m) - D(a) >= need - 1e-12 ? b : a) = m;
            halves &= D(b) - D(a) >= b - a - 1e-9;
        }
    }
    checks.report("halving: some piece of every size keeps the average slope 1", halves);
    bool general = true;
    for (int i = 0; i < 200; ++i) {
        const EarlyRefresh x{rng.uniform(50, 5000), rng.uniform(0.05, 1), rng.uniform(0.5, 4)};
        const double g = x.recompute + rng.uniform(0, 2);
        const double formula = x.rate * x.fade() * std::exp(-g / x.fade()) * (std::exp(1 / x.beta) - 1);
        general &= about(area([&](double u) { return x.starts_per_second(u); }, g - x.recompute, g), formula, 1e-8);
    }
    checks.report("λδβ · e^(−g/δβ) · (e^(1/β) − 1) is this area, for 200 random settings", general);
    double fast = 0, slow = 0, fast_left = 0, slow_left = 0;
    for (int i = 0; i < 20000; ++i) {
        const EarlyRefresh x{i % 2 ? 20.0 : 200.0, 0.2,
                             1};  // with only 20 per second, many values expire before the refresh is done
        const Refresh a = simulate_refresh(x, rng), b = ask_every_request(x, rng);
        fast += a.others / 20000.0;
        slow += b.others / 20000.0;
        fast_left += a.left / 20000;
        slow_left += b.left / 20000;
    }
    checks.report("the fast simulation agrees with one that asks every single request",
                  near(fast, slow, 0.08) && near(fast_left, slow_left, 0.01),
                  f("{:.3f} and {:.3f} others, {:.3f} and {:.3f} s", fast, slow, fast_left, slow_left));
    double expected_before = 0, beyond_one = 0;
    std::vector<double> calls;
    for (const auto& [rate, beta] : {std::pair<double, double>{300, 1}, {1000, 1}, {5000, 1}, {1000, 2}}) {
        const EarlyRefresh x{rate, 0.2, beta};
        const int runs = 50000;
        double others = 0;
        for (int i = 0; i < runs; ++i) {
            const Refresh r = simulate_refresh(x, rng);
            others += r.others;
            const double before = x.rate * x.fade() * std::exp(-r.left / x.fade());
            expected_before += before / (4.0 * runs);
            beyond_one += (before > 1) / (4.0 * runs);
        }
        calls.push_back(1 + others / runs);
    }
    checks.report("starts to be expected before the first one: 1 on average, more than 1 with chance 1/e",
                  near(expected_before, 1, 0.015) && near(beyond_one, 1 / E, 0.008),
                  f("{:.3f}, {:.3f}", expected_before, beyond_one));
    checks.report(
        "calls per refresh: 2.72 for β = 1 at three amounts of traffic, 1.65 for β = 2",
        all_near(calls, {E, E, E, std::sqrt(E)}, 0.05) && near(E, 2.72, 5e-3) && near(std::sqrt(E), 1.65, 5e-3),
        f("{:.2f}, {:.2f}, {:.2f}, {:.2f}", calls[0], calls[1], calls[2], calls[3]));
    int late = 0;
    for (int i = 0; i < 5000; ++i) late += simulate_refresh({2, 0.2, 1}, rng).too_late;
    checks.report("with 2 requests per second most values expire first", late > 2500, f("{:.0f}%", late / 50.0));
    const Fn decay = [](double t) { return std::exp(-t); };
    checks.report("e^(−t) from 0 to 2: −0.135 − (−1) = 0.865",
                  near(-decay(2), -0.135, 5e-4) && near(area(decay, 0, 2), 0.865, 5e-4));
    checks.report("−1/x at 1 minus −1/x at −1 is −2, but 1/x² is never negative and has no limit at 0",
                  -1.0 / 1 - (-1.0 / -1) == -2 && midpoint([](double x) { return 1 / (x * x); }, -1, 1, 1000000) > 1e6);
    checks.report("without early refreshes: 500 · 0.2 = 100 times the same question", near(500 * 0.2, 100));
    const Fn views = [](double t) { return 1000 * std::pow(2, t); };
    checks.report("your turn: about 10,100 and 4,330 views",
                  near(area(views, 0, 3), 10100, 5) && near(area(views, 0, 2), 4330, 5) &&
                      near(1000 / 0.693, 1443, 0.5) && near(std::log(2), 0.693, 5e-4) && 4330.0 / 10100 < 0.5,
                  f("{:,.0f} and {:,.0f}", area(views, 0, 3), area(views, 0, 2)));

    checks.section("3. The average of a function");
    checks.report(
        "the log: 50 GB·min / 10 min = 5 GB",
        10 * 10 / 2 == 50 && near(area([](double t) { return std::fmod(t, 10.0); }, 0, 9.999999999) / 10, 5, 1e-6));
    double waited = 0;
    for (int i = 0; i < 200000; ++i) {
        const double done = rng.uniform(0, 1e4), interval = 10;
        waited += std::ceil(done / interval) * interval - done;
    }
    checks.report("asking every 10 s: a finished job waits 10/2 = 5 s on average", near(waited / 200000, 5, 0.03),
                  f("{:.3f} s", waited / 200000));
    checks.report("fresh after a day: 37%, middle 68%, average 63%; weekly 0.14",
                  near(decay(1), 0.37, 5e-3) && near((1 + decay(1)) / 2, 0.68, 5e-3) &&
                      near(area(decay, 0, 1), 0.632, 5e-4) && near(area(decay, 0, 7) / 7, 0.14, 5e-3));
    const double daily = fresh_share(1, 400000, rng), weekly = fresh_share(7, 60000, rng);
    checks.report("a simulated page: fresh for 63% and 14% of the time",
                  near(daily, 0.632, 5e-3) && near(weekly, 0.143, 4e-3), f("{:.3f}, {:.3f}", daily, weekly));
    checks.report("ordinary averages: 4 moments 0.6305, 24 moments 0.6321",
                  near(midpoint(decay, 0, 1, 4), 0.6305, 5e-5) && near(midpoint(decay, 0, 1, 24), 0.6321, 5e-5));
    double random_moment = 0;
    for (int i = 0; i < 400000; ++i) random_moment += decay(rng.random()) / 400000;
    checks.report("a random moment finds the same average", near(random_moment, 0.632, 2e-3),
                  f("{:.4f}", random_moment));
    const auto orders = [](int day_of_test) { return day_of_test % 7 >= 5 ? 170.0 : 100.0; };
    double fewest = 1e9, most = 0;
    bool whole = true;
    for (int start = 0; start < 7; ++start) {
        std::map<int, double> average;
        for (const int days : {7, 10, 14})
            for (int d = start; d < start + days; ++d) average[days] += orders(d) / days;
        whole &= near(average[7], 120) && near(average[14], 120);
        fewest = std::min(fewest, average[10]);
        most = std::max(most, average[10]);
    }
    checks.report("7 and 14 days: always 120 orders; 10 days: from 114 to 128, +12%",
                  whole && near(fewest, 114) && near(most, 128) && near(most / fewest - 1, 0.12, 5e-3));
    const Fn periodic = [](double x) {
        return 3 + std::sin(2 * PI * x) + 0.5 * std::cos(6 * PI * x) + (x - std::floor(x));
    };
    bool same = true;
    for (double start = 0; start < 2; start += 0.13)
        same &= near(midpoint(periodic, start, start + 1, 20000), midpoint(periodic, 0, 1, 20000), 1e-3);
    checks.report("the average over a whole period does not depend on the start", same);
    double up_and_down = 0;
    for (int i = 0; i < 100000; ++i)
        up_and_down += std::abs(std::sin(2 * PI * (i + 1) / 100000) - std::sin(2 * PI * i / 100000));
    const Fn size_of_cos = [](double t) { return std::abs(std::cos(t)); };
    checks.report("one round goes 2 up and 2 down; the area under the size of cos is 4, the average 0.64",
                  near(up_and_down, 4, 1e-6) && near(area(size_of_cos, 0, 2 * PI), 4, 1e-5) &&
                      near(2 / PI, 0.64, 5e-3) && near(4 / (2 * PI), 2 / PI));
    checks.report("over time 30 inside, for the average request 46",
                  (10 + 50) / 2 == 30 && near((100 * 10 + 900 * 50) / 1000.0, 46));
    const Fn reported = [](double a) { return a < 14 ? 40 * a / 14 : 40 + 35 * (a - 14) / 16; };
    checks.report("your turn: 280 + 920 = 1,200, that is 40%", near(area(reported, 0, 14), 280, 1e-6) &&
                                                                   near(area(reported, 14, 30), 920, 1e-6) &&
                                                                   near((280 + 920) / 30.0, 40) && reported(30) == 75);

    checks.section("4. Sums and integrals");
    checks.report("four bars 1.283, the area from 1.5 to 5.5: 1.299",
                  near(0.5 + 1 / 3.0 + 0.25 + 0.2, 1.283, 5e-4) && near(std::log(5.5 / 1.5), 1.299, 5e-4));
    std::vector<double> pieces;
    for (const double r : {1, 2, 3, 5, 10}) pieces.push_back(power_area(1, r - 0.5, r + 0.5));
    checks.report("the table: 1.09861, 0.51083, 0.33647, 0.20067, 0.10008",
                  all_near(pieces, {1.09861, 0.51083, 0.33647, 0.20067, 0.10008}, 5e-6));
    double ten = 0, million = 0;
    for (int r = 1; r <= 10; ++r) ten += 1.0 / r;
    for (int r = 1000000; r > 0; --r) million += 1.0 / r;  // small terms first: smaller rounding errors
    const auto harmonic = [](double n) {
        return std::log(n) + std::numbers::egamma + 1 / (2 * n) - 1 / (12 * n * n);
    };  // exact to 1/(120 n⁴)
    checks.report("ten terms 2.9290, one area 18.3719, together 21.3009 (true: 21.3005)",
                  near(ten, 2.9290, 5e-5) && near(std::log(1000000000.5 / 10.5), 18.3719, 5e-5) &&
                      near(power_sum(1, 1e9), 21.3009, 5e-5) && near(harmonic(1e9), 21.3005, 5e-5) &&
                      near(harmonic(1e6), million, 1e-10));
    checks.report("the first million: 14.3931 (true: 14.3927); the cache answers 67.6%",
                  near(power_sum(1, 1e6), 14.3931, 5e-5) && near(million, 14.3927, 5e-5) &&
                      near(14.3931 / 21.3009, 0.676, 5e-4) && near(million / harmonic(1e9), 0.676, 5e-4));
    bool other = true;
    for (const double alpha : {0.6, 0.8, 1.2, 2.0}) {
        double sum = 0;
        for (int r = 200000; r > 0; --r) sum += std::pow(r, -alpha);
        other &= about(power_sum(alpha, 200000), sum, 5e-4);
    }
    checks.report("the same trick for the exponents 0.6, 0.8, 1.2 and 2", other);
    bool bend = true;
    for (const double r : {10.0, 20.0, 50.0})
        bend &= about(power_area(1, r - 0.5, r + 0.5) - 1 / r, 1 / (12 * r * r * r), 0.01);
    checks.report("the error of one bar is f''/24, for 1/r it is 1/(12 r³): 0.00008 at 10",
                  bend && near(1 / 12000.0, 0.00008, 5e-6));
    bool fences = true;
    const std::vector<Fn> falling = {[](double x) { return 1 / x; }, [](double x) { return std::exp(-0.3 * x); },
                                     [](double x) { return 1 / std::sqrt(x); }, [](double x) { return 5 - 0.1 * x; }};
    for (const Fn& fn : falling)
        for (const int b : {2, 5, 40}) {
            double sum = 0;
            for (int r = 1; r <= b; ++r) sum += fn(r);
            fences &= area(fn, 1, b + 1) <= sum && sum <= fn(1) + area(fn, 1, b);
        }
    checks.report("the fences hold for four falling curves", fences);
    bool between = true;
    double running = 0;
    for (int n = 1; n <= 100000; ++n) {
        running += 1.0 / n;
        between &= std::log(n + 1.0) <= running && running <= 1 + std::log(n) + 1e-12;
    }
    checks.report("1 + 1/2 + ... + 1/n lies between ln(n + 1) and 1 + ln n, up to 100,000", between);
    const Fn one_over = [](double x) { return 1 / x; };
    double corners = 0;  // each bar begins at its number and sticks out above the curve
    for (int r = 1; r <= 100000; ++r) corners += 1.0 / r - power_area(1, r, r + 1);
    checks.report("the red corners of all bars from 1 on add up to 0.577", near(corners, 0.577, 5e-4),
                  f("{:.5f}", corners));
    checks.report("under 1/x each doubling has the area 0.693",
                  near(area(one_over, 1, 2), 0.693, 5e-4) && near(area(one_over, 2, 4), area(one_over, 1, 2), 1e-9) &&
                      near(area(one_over, 4, 8), area(one_over, 1, 2), 1e-9));
    double s1 = 0, s2 = 0, logs = 0;
    const double big = 100000;
    for (int i = 1; i <= 100000; ++i) {
        s1 += i;
        s2 += static_cast<double>(i) * i;
        logs += std::log(i);
    }
    checks.report("n²/2, n³/3, n·ln n − n are close to the sums for n = 100,000",
                  about(big * big / 2, s1, 1e-4) && about(big * big * big / 3, s2, 1e-4) &&
                      about(big * std::log(big) - big, logs, 1e-4) && near(harmonic(big), std::log(big) + 0.577, 5e-4));
    const auto [fill, not_so_full] = btree_fill(300000, 64, rng);
    const Fn weight = [](double x) { return 1 / (x * x); };
    checks.report("the average fill is the area under 1/x from 1/2 to 1: ln 2 = 0.69; a real B-tree agrees",
                  near(area(one_over, 0.5, 1), 0.69, 5e-3) && near(area(weight, 0.5, 1), 1, 1e-9) &&
                      near(fill, std::log(2), 0.02),
                  f("{:.3f}", fill));
    checks.report(
        "its pages have the density 1/x²: two thirds are less than 3/4 full; full ones are 4 times as rare as "
        "half-full ones",
        near(area(weight, 0.5, 0.75), 2 / 3.0, 1e-9) && near(not_so_full, 2 / 3.0, 0.03) &&
            weight(0.5) == 4 * weight(1),
        f("{:.3f}", not_so_full));
    checks.report("the first term against its area: 1.0986, 10% too much", near(power_area(1, 0.5, 1.5), 1.0986, 5e-5));
    const double n = 1e6, comparisons = std::lgamma(n + 1) / std::log(2);
    checks.report("your turn: 12.8 million, × 1.443 = 18.5 million comparisons, n·log2 n = 19.9 million",
                  near(area([](double x) { return std::log(x); }, 1, 100), 100 * std::log(100) - 100 + 1, 1e-6) &&
                      near(n * (13.816 - 1), 12.8e6, 0.05e6) && near(std::log(n), 13.816, 5e-4) &&
                      near(1 / std::log(2), 1.443, 5e-4) && near(n * 12.816 * 1.443, 18.5e6, 0.05e6) &&
                      near(comparisons, 18.5e6, 0.05e6) && near(n * std::log2(n), 19.9e6, 0.05e6) &&
                      about(slope([](double x) { return x * std::log(x) - x; }, 7), std::log(7), 1e-6),
                  f("exactly {:,.0f}", comparisons));

    checks.section("5. Infinite tails and numerical areas");
    const std::vector<double> delays = {0.2, 0.2, 0.4, 1.2};
    const auto longer = [&](double s) {
        return static_cast<double>(std::count_if(delays.begin(), delays.end(), [&](double d) { return d > s; })) / 4;
    };
    checks.report("four delays: 0.5 s by rows and by columns",
                  near(average(delays), 0.5) && near(0.2 * longer(0.1) + 0.2 * longer(0.3) + 0.8 * longer(0.8), 0.5) &&
                      longer(0.1) == 1 && longer(0.3) == 0.5 && longer(0.8) == 0.25);
    bool tail_is_mean = true, tail_is_square = true;
    for (int trial = 0; trial < 50; ++trial) {
        std::vector<double> x(200);
        for (double& v : x) v = rng.lognormvariate(0, 1.5);
        std::sort(x.begin(), x.end());
        double steps = 0, squares = 0, before = 0, mean_square = 0;
        for (std::size_t i = 0; i < x.size(); ++i) {
            const double share = static_cast<double>(x.size() - i) / 200;
            steps += (x[i] - before) * share;
            squares += (x[i] * x[i] - before * before) * share;  // the area under 2s from `before` to x[i]
            mean_square += x[i] * x[i] / 200;
            before = x[i];
        }
        tail_is_mean &= about(steps, average(x), 1e-9);
        tail_is_square &= about(squares, mean_square, 1e-9);
    }
    checks.report("the area under the tail of any 200 numbers is their average, with 2s it is the average square",
                  tail_is_mean && tail_is_square);
    checks.report("the same for an exponential wait with mean 3: 3 and 2 · 3² = 18",
                  near(area([](double s) { return std::exp(-s / 3); }, 0, 150, 20000), 3, 1e-6) &&
                      near(area([](double s) { return 2 * s * std::exp(-s / 3); }, 0, 150, 20000), 18, 1e-6));
    const double plain = lost_writes([&] { return rng.expovariate(2); }, 200);
    const double mixed =
        lost_writes([&] { return rng.random() < 0.8 ? rng.expovariate(1 / 0.15) : rng.expovariate(1 / 1.9); }, 200);
    const double fixed = lost_writes([] { return 0.5; }, 1);
    checks.report("a region dies 200 times: 500 writes lost, for three kinds of delay",
                  near(plain, 500, 8) && near(mixed, 500, 8) && near(fixed, 500, 1),
                  f("{:.0f}, {:.0f}, {:.0f}", plain, mixed, fixed));
    checks.report("the orange curve of the picture also has the area 0.5", near(0.8 * 0.15 + 0.2 * 1.9, 0.5));
    double tries = 0;
    for (int i = 0; i < 200000; ++i) {
        int made = 1;
        while (made < 3 && rng.random() < 0.5) ++made;
        tries += made / 200000.0;
    }
    checks.report("at most 3 tries that fail with 0.5: 1.75 tries",
                  near(1 + 0.5 + 0.25, 1.75) && near(tries, 1.75, 0.01), f("{:.3f}", tries));
    checks.report(
        "pieces of the tails: 0.9, 0.09, 0.009; 2.30; 2.92, 4.63, 7.35",
        all_near({power_area(2, 1, 10), power_area(2, 10, 100), power_area(2, 100, 1000)}, {0.9, 0.09, 0.009}) &&
            all_near({power_area(1, 1, 10), power_area(1, 10, 100), power_area(1, 100, 1000)}, {2.30, 2.30, 2.30},
                     5e-3) &&
            all_near({power_area(0.8, 1, 10), power_area(0.8, 10, 100), power_area(0.8, 100, 1000)}, {2.92, 4.63, 7.35},
                     5.1e-3));
    bool factor = true;
    for (const double alpha : {0.5, 0.8, 1.2, 2.0, 3.0})
        for (double a = 1; a < 1e4; a *= 10)
            factor &=
                about(power_area(alpha, 10 * a, 100 * a) / power_area(alpha, a, 10 * a), std::pow(10, 1 - alpha), 1e-9);
    checks.report("the next piece is 10^(1 − α) times the one before", factor);
    checks.report("1/x²: area 1; x^−1.2: 5; 1/x: 4.6 more for each factor of 100",
                  near(power_area(2, 1, 1e12), 1, 1e-9) && near(power_area(1.2, 1, 1e60), 5, 1e-9) &&
                      near(std::log(100), 4.6, 0.01) && power_area(1, 1, 1e300) > 690);
    checks.report("the area under e^(−t/τ) is τ",
                  near(area([](double t) { return std::exp(-t / 3); }, 0, 120, 20000), 3, 1e-9));
    const double truth = 0.5 - bell_tail(1);
    checks.report("two strips under the bell: 0.3755, 0.3363, 0.3439, 0.34136; the truth is 0.34134",
                  all_near({left_edge(bell, 0, 1, 2), trapezoid(bell, 0, 1, 2), midpoint(bell, 0, 1, 2)},
                           {0.3755, 0.3363, 0.3439}, 5e-5) &&
                      near(simpson(bell, 0, 1, 2), 0.34136, 5e-6) && near(truth, 0.34134, 5e-6));
    const auto shrinks = [&](double (*rule)(const Fn&, double, double, i64)) {
        return (rule(bell, 0, 1, 16) - truth) / (rule(bell, 0, 1, 32) - truth);
    };
    checks.report("twice the strips: errors 2, 4, 4 and 16 times smaller",
                  near(shrinks(left_edge), 2, 0.05) && near(shrinks(trapezoid), 4, 0.02) &&
                      near(shrinks(midpoint), 4, 0.02) && near(shrinks(simpson), 16, 0.1),
                  f("{:.2f}, {:.2f}, {:.2f}, {:.2f}", shrinks(left_edge), shrinks(trapezoid), shrinks(midpoint),
                    shrinks(simpson)));
    checks.report("by hand: (0.3989 + 4 · 0.3521 + 0.2420) / 6 = 0.34155, both sides 68.3%",
                  all_near({bell(0), bell(0.5), bell(1)}, {0.3989, 0.3521, 0.2420}, 5e-5) &&
                      near((0.3989 + 4 * 0.3521 + 0.2420) / 6, 0.34155, 1e-9) &&
                      near(simpson(bell, 0, 1, 1), 0.34155, 5e-5) && near(2 * 0.34155, 0.683, 5e-4) &&
                      near(2 * truth, 0.683, 5e-4));
    double weighted = 0;
    const int points = 20;  // 10 strips with their middles
    for (int i = 0; i <= points; ++i) weighted += bell(i / 20.0) * (i == 0 || i == points ? 1 : i % 2 ? 4 : 2) / 20 / 3;
    checks.report("h/3 · (1, 4, 2, 4, ..., 1) is the same rule", near(weighted, simpson(bell, 0, 1, 10), 1e-15));
    const double h = 0.7, second = 1.9;  // one strip around 0 with the curve ½·f''·t²
    const Fn parabola = [&](double t) { return second * t * t / 2; },
             cubic = [](double t) { return 4 - t + 2 * t * t + 5 * t * t * t; },
             quartic = [](double t) { return t * t * t * t; };
    checks.report("the bend: true area f''h³/24, midpoint 0, trapezoid f''h³/8",
                  near(area(parabola, -h / 2, h / 2), second * h * h * h / 24, 1e-12) &&
                      midpoint(parabola, -h / 2, h / 2, 1) == 0 &&
                      near(trapezoid(parabola, -h / 2, h / 2, 1), second * h * h * h / 8, 1e-12));
    // On e^x, because all its slopes are equally large. Near a place where the fourth slope is 0 the 32 shows only for
    // very thin strips.
    const Fn growth = [](double t) { return std::exp(t); };
    const auto one_strip = [&](double (*rule)(const Fn&, double, double, i64)) {
        const auto error = [&](double width) { return rule(growth, 0, width, 1) - std::expm1(width); };
        return error(0.05) / error(0.025);
    };
    checks.report("half the width: the error of ONE strip is about 4, 8, 8 and 32 times smaller",
                  near(one_strip(left_edge), 4, 0.1) && near(one_strip(trapezoid), 8, 0.2) &&
                      near(one_strip(midpoint), 8, 0.2) && near(one_strip(simpson), 32, 0.8),
                  f("{:.2f}, {:.2f}, {:.2f}, {:.2f}", one_strip(left_edge), one_strip(trapezoid), one_strip(midpoint),
                    one_strip(simpson)));
    checks.report("a flat top at the left edge misses ½·f'·h² under a line",
                  near(area([](double t) { return 3 * t; }, 0, h) - left_edge([](double t) { return 3 * t; }, 0, h, 1),
                       3 * h * h / 2, 1e-12));
    checks.report("one Simpson strip is exact up to t³, not for t⁴",
                  near(simpson(cubic, -1, 3, 1), midpoint(cubic, -1, 3, 200000), 1e-6) &&
                      std::abs(simpson(quartic, 0, 1, 1) - 0.2) > 1e-3);
    checks.report("16 strips give 8 right digits", std::abs(simpson(bell, 0, 1, 16) - truth) < 5e-9,
                  f("error {:.0e}", simpson(bell, 0, 1, 16) - truth));
    bool bound = true;
    for (double z = 0.1; z < 30; z += 0.1) bound &= bell_tail(z) < bell(z) / z;
    checks.report("the tail is smaller than height / z: 1.04e-8 against 1.01e-8 at 5.61",
                  bound && near(bell(5.61) / 5.61, 1.04e-8, 5e-11) && near(bell_tail(5.61), 1.01e-8, 5e-11) &&
                      bell(15) / 15 < 1e-50);
    bool library = true;
    for (const double z : {0.0, 1.0, 2.5, 5.61, 9.0}) library &= about(area(bell, z, z + 12, 4000), bell_tail(z), 1e-9);
    const Fn narrow = [](double t) { return 2 / std::sqrt(PI) * std::exp(-t * t); };
    const Curve& far = curve("bell");
    checks.report("the areas of strips.cpp keep their digits far out, from 30 to 40",
                  about(far.area_so_far(40) - far.area_so_far(30), area(bell, 30, 40, 200000), 1e-9),
                  f("{:.2e}", far.area_so_far(40) - far.area_so_far(30)));
    checks.report("std::erfc is this area by strips, for z up to 9",
                  library && about(area(narrow, 1.3, 14, 4000), std::erfc(1.3), 1e-9) &&
                      near(area(narrow, -9, 9, 4000), 2, 1e-9));
    volatile double nine = 9;  // volatile: the program computes it, not the compiler
    const double below = 0.5 * std::erfc(-nine / std::sqrt(2.0));
    checks.report("at z = 9 one minus the share below is 0, but the tail is 1.1e-19",
                  1 - below == 0 && near(bell_tail(9), 1.1e-19, 5e-21));
    bool gamma = true;
    for (const int freedom : {2, 3, 4, 10})
        for (const double x : {0.5, 3.0, 12.0}) {
            const double a = freedom / 2.0;
            gamma &= about(area([a](double t) { return std::pow(t, a - 1) * std::exp(-t); }, x / 2, x / 2 + 60, 20000) /
                               std::tgamma(a),
                           chi2_sf(x, freedom), 1e-7);
        }
    checks.report("the incomplete gamma function is an area, and gives the chi-square tail", gamma);
    checks.report("χ² = 38.7 with one degree of freedom: 4.9e-10",
                  near(std::erfc(std::sqrt(38.7 / 2)), 4.9e-10, 5e-12) &&
                      about(chi2_sf(38.7, 1), std::erfc(std::sqrt(38.7 / 2)), 1e-5),
                  f("{:.2e}", std::erfc(std::sqrt(38.7 / 2))));
    double nearest = 1e9;
    midpoint([&](double x) { return nearest = std::min(nearest, std::abs(x)), 0.0; }, -1000, 1000, 100);
    checks.report("these strips are 20 wide, the middles nearest to 0 are −10 and 10", near(nearest, 10));
    checks.report("100 strips from −1,000 to 1,000 find an area of 0 under the bell",
                  midpoint(bell, -1000, 1000, 100) < 1e-15 && near(midpoint(bell, -1000, 1000, 100000), 1, 1e-9));
    const Fn bad_day = [](double t) { return 1 / (1 + t); };
    checks.report("your turn: 0.86 s, then 1.10 s, and without a timeout no limit",
                  near(area(decay, 0, 2), 0.86, 5e-3) && near(area(bad_day, 0, 2), 1.10, 5e-3) &&
                      near(area(bad_day, 0, 2), std::log(3), 1e-9) && std::log1p(1e300) > 690);

    checks.section("6. Mixed practice and interview check");
    checks.report("1: 640 server-hours, a fixed fleet 960, 50% more",
                  10 * 8 + 40 * 12 + 20 * 4 == 640 && 40 * 24 == 960 && 960 / 640.0 == 1.5);
    checks.report("2: 117 errors, 39 per second, not 43.5", near(area([](double t) { return 3 * t * t; }, 2, 5), 117) &&
                                                                117 / 3 == 39 && (12 + 75) / 2.0 == 43.5);
    checks.report("3: 54.38 / 60 = 90.6%, in the head 0.905",
                  near(300 * (1 - std::exp(-0.2)), 54.38, 5e-3) &&
                      near(area([](double t) { return std::exp(-t / 300); }, 0, 60) / 60, 0.906, 5e-4) &&
                      near(std::exp(-0.1), 0.905, 5e-4) && near(1 - 0.1 + 0.1 * 0.1 / 2, 0.905));
    const Fn excess = [](double x) { return 200 * (1 - x * x); };
    checks.report("4: 960,000 jobs at 13:00, empty at 14:00",
                  near(3600 * area(excess, -1, 1), 960000, 1e-3) && near(area(excess, -1, 2), 0, 1e-9) &&
                      area(excess, -1, 1.9) > 0 && near(200 * 2 / 3.0, 133.3, 0.05));
    double faster = 0;
    for (int i = 0; i < 200000; ++i) faster += std::min(rng.expovariate(0.1), rng.expovariate(0.1)) / 200000;
    checks.report(
        "5: the faster of two answers: 5 ms",
        near(area([](double t) { return std::exp(-t / 5); }, 0, 200, 20000), 5, 1e-6) && near(faster, 5, 0.05),
        f("{:.2f} ms", faster));
    double top = 0, all = 0;
    for (int r = 1; r <= 1000000; ++r) {
        all += 1 / std::sqrt(r);
        top += r <= 10000 ? 1 / std::sqrt(r) : 0;
    }
    checks.report("6: 68% for 1/r, 10% for 1/√r",
                  near(harmonic(1e4), 9.79, 5e-3) && near(million, 14.39, 5e-3) &&
                      near(harmonic(1e4) / million, 0.68, 5e-3) && near(top / all, 0.10, 5e-3),
                  f("{:.1f}%", 100 * top / all));
    double worst = 0;
    for (int start = 0; start < 7; ++start) {
        const auto load = [](int d) { return d % 7 >= 5 ? 400.0 : 1000.0; };
        double first = 0, then = 0;
        for (int d = 0; d < 30; ++d) {
            first += load(start + d) / 30;
            then += load(start + 30 + d) / 30;
        }
        worst = std::min(worst, then / first - 1);
    }
    checks.report("7: 840 and 800 requests per second, 4.8% less",
                  (22 * 1000 + 8 * 400) / 30 == 840 && (20 * 1000 + 10 * 400) / 30 == 800 && near(worst, -0.048, 5e-4));
    checks.report("8: 504,000 with straight lines, 516,000 with Simpson's rule",
                  600 * (300 + 450) / 2 + 600 * (450 + 480) / 2 == 504000 && 200 * (300 + 4 * 450 + 480) == 516000);
    checks.report("9: 2 s and 1.99 s; no average and 19 s",
                  near(1 + power_area(2, 1, 1e12), 2, 1e-9) && near(1 + power_area(2, 1, 100), 1.99) &&
                      near(1 + power_area(0.5, 1, 100), 19) && power_area(0.5, 1, 1e12) > 1e6);
    checks.report("a copy that changes once per interval: 63%; for a small λI about 1 − λI/2",
                  near(1 - 1 / E, 0.63, 5e-3) && near((1 - std::exp(-0.1)) / 0.1, 1 - 0.05, 2e-3));
    return checks.finish();
}
