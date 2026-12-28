/// Add up something that changes all the time, one step at a time in your terminal. Guess before you press
/// Enter. The steps belong to the lessons of integrals/README.md:
///
///   lesson 1   step 1   a day of requests, hour by hour: a rectangle for each hour
///              step 2   "at least" and "at most": two sums that close in on one number
///              step 3   a queue under a changing load: when is it longest?
///   lesson 2   step 4   one thin strip: the slope of the area is the height of the curve
///              step 5   who else refreshes the cache? strips, one subtraction, and a simulation
///   lesson 3   step 6   how much of the time is a copy fresh? an average of a curve
///              step 7   why an experiment should run for whole weeks
///   lesson 4   step 8   a billion terms with ten additions
///   lesson 5   step 9   the average delay, counted in blocks in two ways
///              step 10  endless tails: one has a finite area, one does not
///              step 11  the bell curve, which has no formula for its area
///
///     ./run integrals/area_visual                    all steps
///     ./run integrals/area_visual --lesson 2         only the steps of lesson 2
///     ./run integrals/area_visual --capacity 350     slower workers in step 3
#include <cmath>
#include <utility>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "integrals/areas.hpp"

using namespace integrals;

namespace {

void think() {
    pause("\n  [Enter] show the answer ");
    print();
}

void a_day_of_requests() {
    print("STEP 1: requests per second over one day. How many requests are there in total?\n");
    print("  Each line is one hour. The bar is the rate in the middle of the hour, and 1 hour = 3,600 s.\n");
    print("  {:>6s} {:>11s}   {:<26s} {:>14s} {:>14s}", "from", "requests/s", "", "in this hour", "so far");
    double sum = 0;
    for (int hour = 0; hour < 24; ++hour) {
        const double rate = requests_per_second(hour + 0.5), amount = rate * 3600;
        sum += amount;
        print("  {:>6s} {:>11.0f}   {}{} {:>14,.0f} {:>14,.0f}", time_of_day(hour), rate, blue(bar(rate, 500, 25)),
              repeat(" ", 26 - static_cast<int>(utf8_len(bar(rate, 500, 25)))), amount, sum);
    }
    print("\n  Each bar is a rectangle: 3,600 s wide and as high as the rate. Its area is a number of requests.");
    print("  All together: {} million. The exact number is 24.96 million, because the rate also changes",
          bold(f("{:.2f}", sum / 1e6)));
    print("  inside an hour. The next step takes care of that.");
}

void at_least_at_most() {
    print("STEP 2: only the climb from 8:00 to 12:00. You read the dashboard once per hour:\n");
    print("  8:00  100     9:00  125     10:00  200     11:00  325     12:00  500    requests per second\n");
    print("  The rate only goes up. So from 8:00 to 9:00 it was at least 100 and at most 125. This gives a sum");
    print("  that is too small and a sum that is too large. What happens if you read it more often?");
    think();
    print("  {:>16s} {:>14s} {:>14s} {:>14s}", "one strip is", "at least", "at most", "difference");
    for (const auto& [name, strips] : {std::pair<std::string, i64>{"1 hour", 4},
                                       {"30 minutes", 8},
                                       {"15 minutes", 16},
                                       {"1 minute", 240},
                                       {"1 second", 14400}}) {
        const double low = 3600 * left_edge(morning, 0, 4, strips), high = 3600 * right_edge(morning, 0, 4, strips);
        print("  {:>16s} {:>14,.0f} {:>14,.0f} {:>14,.0f}   {}", name, low, high, high - low,
              red(bar(high - low, 1440000, 30)));
    }
    print("\n  The difference is always (500 − 100) × the width of one strip. It gets as small as you like, so only");
    print("  one number fits between all these sums: {}. That number is the integral.", bold("3,360,000"));
}

void queue_under_load(double capacity) {
    print("STEP 3: now the requests are jobs, and your workers can finish {:g} per second.\n", capacity);
    print("  Most jobs come between 12:00 and 20:00. When is the queue longest? And when is it empty again?");
    think();
    const std::vector<Moment> day = queue_over_day(capacity, 0, 36);  // until noon of the next day: only one rush
    const auto longest =
        std::max_element(day.begin(), day.end(), [](const Moment& a, const Moment& b) { return a.queue < b.queue; });
    if (longest->queue == 0) {
        print("  Never: {:g} per second is enough for the busiest hour. Try --capacity 400.", capacity);
        return;
    }
    const bool catches_up = capacity > 24.96e6 / 86400;
    print("  {:>6s} {:>10s} {:>12s} {:>14s}", "time", "arrive/s", "too many/s", "queue");
    for (int hour = 10; hour <= 30; ++hour) {
        const Moment& m = day[static_cast<std::size_t>(hour) * 3600];
        const double extra = requests_per_second(hour) - capacity;
        const std::string sign = f("{:>+12.0f}", extra);
        print("  {:>6s} {:>10.0f} {} {:>14,.0f}   {}", time_of_day(hour), requests_per_second(hour),
              extra > 0 ? red(sign) : green(sign), m.queue, bar(m.queue, longest->queue, 36));
        if (m.queue == 0 && hour > 21) break;
    }
    if (!catches_up) {
        print("\n  The workers are slower than the average of the whole day, 289 per second: the queue never empties.");
        return;
    }
    const auto gone = std::find_if(longest, day.end(), [](const Moment& m) { return m.queue == 0; });
    if (gone == day.end()) {
        print("\n  Longest at {}: {:,.0f} jobs. The next rush begins before the queue is empty.",
              bold(time_of_day(longest->hour)), longest->queue);
        return;
    }
    print("\n  Longest at {}: {:,.0f} jobs. Not in the middle of the rush, but when the rate falls below {:g}:",
          bold(time_of_day(longest->hour)), longest->queue, capacity);
    print("  until then more comes in than goes out. The area above the capacity has filled the queue, and the");
    print("  area below it empties the queue. They are equal at {}{}.", bold(time_of_day(gone->hour)),
          gone->hour > 24 ? " on the next day" : "");
}

void one_thin_strip() {
    print("STEP 4: a rate that grows itself: after t seconds, 2t messages arrive per second.\n");
    print("  The area so far is a triangle, t · 2t / 2 = t². At t = 3 it is 9. Now go on for a short time h.");
    print("  How much area comes on top, and what is that per second?");
    think();
    print("  {:>8s} {:>16s} {:>14s}   {:<34s}", "h", "new area", "new area / h", "the curve in this strip");
    for (const double h : {1.0, 0.1, 0.01, 0.001}) {
        const double extra = (3 + h) * (3 + h) - 9;
        print("  {:>8g} {:>16.6f} {:>14s}   between 6 and {:g}", h, extra, green(f("{:>14.3f}", extra / h)),
              2 * (3 + h));
    }
    print("\n  The new piece is one strip: h wide, and about as high as the curve, 6. So the {}",
          bold("slope of the area"));
    print("  {}. Turn this around: to find an area, look for a function whose slope is",
          bold("is the height of the curve"));
    print("  the curve. For 2t that is t², so the area from 1 to 3 is 3² − 1² = 8. No strips needed.");
}

void who_else_refreshes(int runs, i64 seed) {
    const EarlyRefresh x;
    print("STEP 5: 500 requests per second read one cached value. When u seconds are left before it expires, they");
    print("  start a refresh at the rate 500 · e^(−5u) per second. The first refresh starts at u = 1 and takes");
    print("  0.2 s. How many others start one in the meantime, on average?\n");
    print("  At u = 1 the rate is {:.1f} per second, at u = 0.8 it is {:.1f}. So it must be between {:.1f} and {:.1f}.",
          x.starts_per_second(1), x.starts_per_second(0.8), 0.2 * x.starts_per_second(1),
          0.2 * x.starts_per_second(0.8));
    think();
    const Fn rate = [&](double u) { return x.starts_per_second(u); };
    print("  {:<52s} {:.4f}", "1 strip, as high as the curve in the middle", midpoint(rate, 0.8, 1, 1));
    print("  {:<52s} {:.4f}", "4 strips", midpoint(rate, 0.8, 1, 4));
    print("  {:<52s} {:.4f}", "16 strips", midpoint(rate, 0.8, 1, 16));
    print("  {:<52s} {}\n", "no strips, one subtraction: 100·e^(−4) − 100·e^(−5)",
          green(f("{:.4f}", x.starts_between(1, 0.8))));
    Random rng(seed);
    double others = 0, left = 0;
    for (int i = 0; i < runs; ++i) {
        const Refresh r = simulate_refresh(x, rng);
        others += r.others;
        left += r.left;
    }
    print("  The first one does not always start at u = 1. Averages of {:,} simulated refreshes:", runs);
    print("    seconds left at the first start    {:.3f}   (formula {:.3f})", left / runs, x.mean_left());
    print("    others that start in the meantime  {:.3f}   (formula e − 1 = {:.3f})", others / runs, x.others());
}

void how_fresh() {
    print("STEP 6: a crawler copies a page once a day. The page changes at random, once a day on average. After");
    print("  t days the copy is still fresh with the chance e^(−t): 100% at the start, 37% at the end.");
    print("  How much of the time is it fresh? The middle, 68%?");
    think();
    const Fn fresh = [](double t) { return std::exp(-t); };
    print("  Look at {} equally spaced moments, and take an ordinary average:\n", "n");
    for (const i64 n : {4, 24, 1440, 86400}) {
        const double average = midpoint(fresh, 0, 1, n);
        print("  {:>8,} moments   {:.4f}   {}", n, average, blue(bar(average, 1, 40)));
    }
    print("\n  It settles at {} = 1 − 1/e: the area under the curve, divided by its width. That is less than the",
          green(f("{:.4f}", 1 - std::exp(-1))));
    print("  middle, 0.6839, because the curve falls quickly at first.");
}

void whole_weeks() {
    print("STEP 7: a shop has 100 orders on each weekday and 170 on Saturday and on Sunday. Nothing ever changes.");
    print("  You measure the average for 7, 10 or 14 days. Does it matter on which day you start?");
    think();
    const std::vector<double> orders = {100, 100, 100, 100, 100, 170, 170};
    const std::vector<std::string> names = {"Monday", "Tuesday",  "Wednesday", "Thursday",
                                            "Friday", "Saturday", "Sunday"};
    print("  {:>12s} {:>9s} {:>9s} {:>9s}", "start", "7 days", "10 days", "14 days");
    for (std::size_t start = 0; start < 7; ++start) {
        std::vector<double> average;
        for (const std::size_t days : {7, 10, 14}) {
            double sum = 0;
            for (std::size_t d = 0; d < days; ++d) sum += orders[(start + d) % 7];
            average.push_back(sum / static_cast<double>(days));
        }
        print("  {:>12s} {:>9.0f} {} {:>9.0f}", names[start], average[0],
              average[1] == 120 ? f("{:>9.0f}", average[1]) : red(f("{:>9.0f}", average[1])), average[2]);
    }
    print("\n  A window of whole weeks always holds the same days. Move it by one day, and the day that comes in on");
    print("  the right is the same kind of day as the one that drops out on the left.");
}

void a_billion_terms() {
    print("STEP 8: 1 + 1/2 + 1/3 + ... + 1/1,000,000,000. Your program needs this sum (Zipf's law), again and again.");
    print("  Compare each term with the area under the curve 1/x, from half a step before to half a step after:\n");
    print("  {:>6s} {:>10s} {:>10s} {:>12s}", "r", "1/r", "area", "difference");
    double sum = 0;
    for (int r = 1; r <= 10; ++r) {
        const double area = power_area(1, r - 0.5, r + 0.5);
        sum += 1.0 / r;
        if (r <= 5 || r == 10) print("  {:>6d} {:>10.5f} {:>10.5f} {:>12.5f}", r, 1.0 / r, area, area - 1.0 / r);
    }
    print("\n  Already the tenth term hardly differs. So add ten terms one by one and take one area for the rest.");
    print("  How close will that be?");
    think();
    const double rest = power_area(1, 10.5, 1e9 + 0.5);
    print("  the first ten terms                                      {:>10.4f}", sum);
    print("  the area from 10.5 to 1,000,000,000.5: ln(... / 10.5)    {:>10.4f}", rest);
    print("  together                                                 {:>10.4f}", sum + rest);
    print("  the true sum                                             {:>10.4f}", std::log(1e9) + std::numbers::egamma);
}

void average_delay() {
    print("STEP 9: four writes are sent to another region. Each ■ is 0.1 s on the way.\n");
    const std::vector<int> tenths = {2, 2, 4, 12};
    std::string counts;
    int by_column = 0;
    for (std::size_t i = 0; i < tenths.size(); ++i)
        print("  write {}            {}{} {:.1f} s", i + 1, blue(repeat("■ ", tenths[i])), repeat("  ", 13 - tenths[i]),
              tenths[i] / 10.0);
    for (int s = 0; s < 12; ++s) {
        int still = 0;
        for (const int t : tenths) still += t > s;
        by_column += still;
        counts += f("{} ", still);
    }
    print("  still on the way   {}", green(counts));
    print("\n  Before you go on: what is the average delay? Find two ways to count.");
    think();
    print("  By rows:    2 + 2 + 4 + 12 = 20 blocks. Shared by 4 writes: 5 blocks each, {} s.", bold("0.5"));
    print("  By columns: 4 + 4 + 2 + 2 + 1 + ... + 1 = {} blocks. Divide by 4 again, and each column becomes",
          by_column);
    print("              “the share of the writes that take longer than s”. So:\n");
    print("  {}", bold("The average is the area under the curve “longer than s”."));
    print(
        "\n  A region with 1,000 writes per second dies. A write that was sent s seconds ago is lost if it needs "
        "longer");
    print(
        "  than s. Add that up over all s: 1,000 · 0.5 = 500 writes are lost on average, whatever the delays look "
        "like.");
}

void endless_tails() {
    print("STEP 10: two curves that go to 0 and never end: 1/x² and 1/x. How much area lies under each of them?");
    print("  Cut them into pieces, each ten times as wide as the one before.");
    think();
    print("  {:>24s} {:>12s} {:>12s} {:>14s} {:>12s}", "from .. to", "under 1/x²", "so far", "under 1/x", "so far");
    double finite = 0, endless = 0;
    for (int k = 0; k < 6; ++k) {
        const double a = std::pow(10, k), b = 10 * a;
        finite += power_area(2, a, b);
        endless += power_area(1, a, b);
        print("  {:>24s} {:>12.6f} {:>12.6f} {:>14.4f} {:>12.4f}", f("{:,.0f} .. {:,.0f}", a, b), power_area(2, a, b),
              finite, power_area(1, a, b), endless);
    }
    print(
        "\n  A piece is 10 times as wide. Under 1/x² it is 100 times as low, so its area is only a tenth: the sum "
        "stops");
    print("  at 1. Under 1/x it is 10 times as low, so each piece has the {} area, 2.3026, and the sum never stops.",
          bold("same"));
}

void bell_area() {
    print("STEP 11: how many values of a bell curve lie between the mean and one standard deviation above it?");
    print("  No formula made of roots, powers, e and ln gives this area. So we must add up strips. How many?");
    think();
    const double truth = 0.5 - bell_tail(1);
    print("  {:>7s} {:>22s} {:>22s} {:>22s}", "strips", "left edge", "middle", "Simpson");
    for (const i64 n : {1, 2, 4, 8, 16, 32}) {
        const auto cell = [&](double area) { return f("{:.7f} ({:>+8.0e})", area, area - truth); };
        print("  {:>7d} {:>22s} {:>22s} {:>22s}", n, cell(left_edge(bell, 0, 1, n)), cell(midpoint(bell, 0, 1, n)),
              cell(simpson(bell, 0, 1, n)));
    }
    print(
        "\n  Twice the strips make the error 2 times smaller at the left edge, 4 times smaller in the middle, and 16 "
        "times");
    print("  smaller with Simpson's rule. The answer is 0.3413447: both sides together are the famous {}.",
          bold("68%"));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Areas, averages, long sums and endless tails, step by step.");
    const i64 lesson = args.integer("--lesson", 0, "show only the steps of this lesson, 1 to 5 (0 = all)");
    const double capacity = args.real("--capacity", 400, "jobs per second that the workers of step 3 can finish");
    const i64 runs = args.integer("--refreshes", 20000, "simulated refreshes in step 5");
    const i64 seed = args.integer("--seed", 1, "another seed gives other refreshes");
    args.done();
    if (lesson < 0 || lesson > 5 || !(capacity > 0) || runs < 1 || runs > 10000000) {
        eprint("--lesson goes from 0 to 5, --capacity must be positive, and --refreshes goes from 1 to 10,000,000");
        return 2;
    }
    const std::vector<std::pair<i64, std::function<void()>>> steps = {
        {1, a_day_of_requests},
        {1, at_least_at_most},
        {1, [&] { queue_under_load(capacity); }},
        {2, one_thin_strip},
        {2, [&] { who_else_refreshes(static_cast<int>(runs), seed); }},
        {3, how_fresh},
        {3, whole_weeks},
        {4, a_billion_terms},
        {5, average_delay},
        {5, endless_tails},
        {5, bell_area}};
    bool first = true;
    for (const auto& [of_lesson, show] : steps) {
        if (lesson != 0 && of_lesson != lesson) continue;
        if (!first) {
            pause("\n  [Enter] next step ");
            print("\n{}\n", repeat("=", 100));
        }
        first = false;
        show();
    }
    print("\nNow read the lesson again and explain it to somebody without the word \"integral\".");
}
