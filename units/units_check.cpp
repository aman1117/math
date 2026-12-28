/// Checks every formula and every number of units/README.md: by hand, with units that cancel, by
/// listing all cases, or by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

#include "common/check.hpp"
#include "common/random.hpp"
#include "units/day.hpp"
#include "units/units.hpp"

using namespace lab;
using units::chain;
using units::quantity;
using units::Quantity;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
/// Is a within `share` of b? "Rounds to b" for a number that the text shows with few digits.
bool about(double a, double b, double share = 0.01) { return std::abs(a - b) <= share * std::abs(b); }
/// The number that a chain of factors gives, if its unit is the one the text promises (NaN otherwise).
double in(const std::string& unit, const std::vector<std::string>& factors) {
    const Quantity want = quantity("1 " + unit), q = units::result(chain(factors)) / want;
    return q.unit.empty() ? q.value : std::nan("");
}
/// Does this calculation stop with an error?
template <class Calculation>
bool refuses(Calculation calculation) {
    try {
        calculation();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}
double sum(const std::vector<double>& v) { return std::accumulate(v.begin(), v.end(), 0.0); }
double largest(const std::vector<double>& v) { return *std::max_element(v.begin(), v.end()); }
/// Round x > 0 to `digits` significant digits.
double significant(double x, int digits) {
    const double step = std::pow(10.0, std::floor(std::log10(x)) - digits + 1);
    return std::round(x / step) * step;
}
/// Split `whole` things by weights: round down, then give the rest to the largest remainders.
std::vector<int> split_whole(int whole, const std::vector<double>& weights) {
    std::vector<int> part;
    std::vector<std::pair<double, std::size_t>> rest;
    for (std::size_t i = 0; i < weights.size(); ++i) {
        const double share = whole * weights[i] / sum(weights);
        part.push_back(static_cast<int>(std::floor(share + 1e-12)));
        rest.push_back({share - part.back(), i});
    }
    std::sort(rest.rbegin(), rest.rend());
    int left = whole - std::accumulate(part.begin(), part.end(), 0);
    for (std::size_t i = 0; left > 0; ++i, --left) ++part[rest[i].second];
    return part;
}

}  // namespace

int main() {
    Checks checks("Units");
    Generator rng(0);

    checks.section("1. Units and conversions");
    checks.report("6 MB over 2 Mbit/s: 24 s", near(in("s", {"6 MB", "8 bit/B", "/ 2 Mbit/s"}), 24));
    checks.report("300 GB over 60 Mbit/s: 11.1 h, and 1.4 h without the 8",
                  about(in("h", {"300 GB", "8 bit/B", "/ 60 Mbit/s", "/ 3600 s/h"}), 11.1, 0.002) &&
                      about(300e9 / 60e6 / 3600, 1.4));
    checks.report("without the 8 the units do not cancel",
                  std::isnan(in("h", {"300 GB", "/ 60 Mbit/s", "/ 3600 s/h"})));
    checks.report("day 86,400 s, month 2,592,000 s, year 31,536,000 s",
                  24 * 60 * 60 == 86400 && 30 * 86400 == 2592000 && 365 * 86400 == 31536000);
    checks.report("10^5 is 16% too much for a day, 3 · 10^7 is 5% too little for a year",
                  about(1e5 / 86400 - 1, 0.16, 0.02) && about(1 - 3e7 / 31536000, 0.05, 0.03),
                  f("{:.1%}, {:.1%}", 1e5 / 86400 - 1, 3e7 / 31536000 - 1));
    checks.report("1 million per day is 11.6 per second; 8,760 h / 12 = 730 h; 1 Gbit/s = 125 MB/s",
                  about(in("click/s", {"1 M click/day", "/ 86400 s/day"}), 11.6, 0.003) && 365 * 24 == 8760 &&
                      8760 / 12 == 730 && near(in("MB/s", {"1 Gbit/s", "/ 8 bit/B"}), 125));
    const bool refused = refuses([] { return quantity("5 s") + quantity("3 MB"); });
    const Quantity in_s = quantity("5 s") * quantity("3 MB"), in_ms = quantity("5000 ms") * quantity("3 MB");
    checks.report("5 s + 3 MB is refused; 5 s × 3 MB is the same amount when written with 5,000 ms",
                  refused && in_s.unit == in_ms.unit && near(in_s.value, in_ms.value, 1e-3) &&
                      near((quantity("5 s") + quantity("250 ms")).value, 5.25));
    checks.report("dividing by 0 s and a unit without a number are refused",
                  refuses([] { return quantity("1 B") / quantity("0 s"); }) && refuses([] { return quantity("abc"); }));
    bool million = true;
    for (const char* text : {"1e6 B", "1e+06 B", "1,000,000 B", "1 M B", "1 MB", "1000 KB"})
        million &= near(quantity(text).value, 1e6) && quantity(text).unit == quantity("1 B").unit;
    checks.report("a million bytes, typed in six ways",
                  million && near(quantity("2e-3 s").value, 0.002) && near(quantity("5 event").value, 5));
    checks.report("Mb/s is Mbit/s; Mbps, 1.2.3, 0,5 and a second number in one factor are refused",
                  near(in("Mbit/s", {"60 Mb/s"}), 60) && refuses([] { return quantity("60 Mbps"); }) &&
                      refuses([] { return quantity("60 MBps"); }) && refuses([] { return quantity("1.2.3 s"); }) &&
                      refuses([] { return quantity("0,5 s"); }) && refuses([] { return quantity("5 GB / 3 s"); }));
    checks.report("a result that is too large for a double is refused",
                  refuses([] { return units::result(chain({"1e300 B", "1e300 B"})); }));
    bool undone = true;
    const std::vector<std::string> words = {"B", "bit", "s", "h", "click", "user"};
    for (int run = 0; run < 2000; ++run) {
        const auto any = [&] {
            Quantity q{rng.uniform(0.1, 1000), {}};
            for (const std::string& w : words)
                if (const int e = static_cast<int>(rng.integers(-2, 3)); e != 0) q.unit[w] = e;
            return q;
        };
        const Quantity a = any(), b = any(), back = a * b / b;
        undone &= back.unit == a.unit && about(back.value, a.value, 1e-9) && (a * b).unit == (b * a).unit;
    }
    checks.report("2,000 random quantities: a · b / b = a, and the order of a product does not matter", undone);
    checks.report("10 Gbit/s for 80 ms: 100 MB sent", near(in("MB", {"10 Gbit/s", "80 ms", "/ 8 bit/B"}), 100, 1e-6));
    checks.report("loss 26.8 per 25 characters is 1.07 per character", about(26.8 / 25, 1.07, 0.003));
    checks.report("10 million series, one value of 16 B every 10 s: 1.4 TB per day",
                  near(86400 / 10.0, 8640) &&
                      about(in("TB/day", {"10 M series", "8640 value/series/day", "16 B/value"}), 1.4, 0.02));

    checks.section("2. Rates");
    checks.report("120 pictures in 60 s: 2 per second, 600 in 5 minutes, 450 s for 900, 0.5 s for one",
                  near(120 / 60.0, 2) && near(2 * 300, 600) && near(900 / 2.0, 450) && near(1 / 2.0, 0.5));
    const double push = in("ms", {"1 MB", "8 bit/B", "/ 1 Gbit/s"}), way = in("ms", {"5600 km", "/ 200 km/ms"});
    checks.report("1 MB to London: 8 + 28 = 36 ms, and 28.8 ms with ten times the bandwidth",
                  near(push, 8) && near(way, 28) && near(push + way, 36) && near(push / 10 + way, 28.8));
    checks.report("14 GB at 2 TB/s: 7 ms; 8 round trips of 40 ms: 320 ms",
                  near(in("ms", {"14 GB", "/ 2 TB/s"}), 7) && 8 * 40 == 320);
    checks.report(
        "7 · 10^12 messages a day: 81 million per second; 842 in 0.1 s: 8,420 per second; 1 / 100 ms = 10 per second",
        about(7e12 / 86400, 81e6) && near(842 / 0.1, 8420, 1e-6) && near(1 / 0.1, 10));
    checks.report("100 ms more per round trip and 600 ms more in total: 6 round trips",
                  (6 * 200 + 20) - (6 * 100 + 20) == 600 && 600 / 100 == 6);
    double queue = 0;
    int seconds = 0;
    for (; seconds < 20; ++seconds) queue += 1500 - 1000;
    const double longest = queue;
    for (; queue > 0; ++seconds) queue += 800 - 1000;
    checks.report("second by second: the queue grows to 10,000 in 20 s and is empty 50 s later",
                  near(longest, 10000) && seconds == 70);
    checks.report("800 entries at 80 a day: 10 days; 419 failures: one per 50,700 GPU-hours",
                  800 / 80 == 10 && about(54 * 24 * 16384 / 419.0, 50700, 0.001),
                  f("{:,.0f}", 54 * 24 * 16384 / 419.0));
    double amount = 0;
    std::vector<double> rate;
    for (int i = 0; i < 1000; ++i) {
        rate.push_back(rng.lognormal(3, 1));
        amount += rate.back();
    }
    checks.report("a rate that changes every second: average rate × time = total",
                  near(sum(rate) / 1000 * 1000, amount, 1e-6));
    i64 finished = 0;
    for (int worker = 0; worker < 100; ++worker)
        for (double t = rng.uniform(0, 0.05) + 0.05; t < 10; t += 0.05) ++finished;
    checks.report("100 workers with 50 ms per request finish 2,000 per second",
                  about(static_cast<double>(finished) / 10, 2000),
                  f("simulated: {:,.0f}", static_cast<double>(finished) / 10));
    checks.report("410 GB at 100 MB/s: 4,100 s, 68 min; in 10 minutes: 683 MB/s, 5.5 Gbit/s",
                  near(in("s", {"410 GB", "/ 100 MB/s"}), 4100) && about(4100 / 60.0, 68) &&
                      about(in("MB/s", {"410 GB", "/ 600 s"}), 683, 0.001) &&
                      about(in("Gbit/s", {"410 GB", "8 bit/B", "/ 600 s"}), 5.5));

    checks.section("3. Ratios and amplification");
    checks.report("7.8 MB for 16 kB: a factor of about 490", about(7800 / 16.0, 490));
    int queries = 0;
    for (int call = 0; call < 4; ++call)
        for (int query = 0; query < 3; ++query) ++queries;
    checks.report("4 calls with 3 queries each, counted: 12", queries == 12);
    checks.report("3 servers for 12,000 → 5 for 20,000; 4 workers 6 h → 12 workers 2 h; 24 worker-hours",
                  near(3 * 20000 / 12000.0, 5) && near(6 * 4 / 12.0, 2) && 4 * 6 == 12 * 2);
    checks.report("2,315 posts × 200 followers = 463,000 per second",
                  2315 * 200 == 463000 && about(500e6 * 0.4 / 86400, 2315, 0.001));
    checks.report("two users: 505 followers on average, but 9,010 copies of 10 posts are 901 per post",
                  (10 + 1000) / 2 == 505 && 1 * 10 + 9 * 1000 == 9010 && 9010 / (1 + 9) == 901);
    checks.report("7 billion weights × 2 B = 14 GB; 10^8 × 768 × 4 B = 307 GB",
                  near(7e9 * 2, 14e9) && about(1e8 * 768 * 4, 307e9, 0.001));
    checks.report("a fifth of the links of 30 days are 600 million; × 300 B = 180 GB of cache",
                  near(100e6 * 30 * 0.2, 600e6) && near(in("GB", {"600 M link", "300 B/link"}), 180));
    checks.report("20 of 20.03 TB: 99.85%; a quarter of a ring is 90 degrees",
                  about(20 / 20.03, 0.9985, 1e-4) && near(360.0 / 4, 90));
    int unnoticed = 0;
    for (int fault = 0; fault < 100000; ++fault) unnoticed += rng.exponential(30) > 60;
    checks.report("groups 60 minutes apart, a fault is noticed after 30 on average: most never reach the next group",
                  unnoticed < 20000, f("simulated: {:.0%} do", unnoticed / 100000.0));
    checks.report("3 copies × (1 + 10) = 33; 200 MB/s become 6.6 GB/s", 3 * (1 + 10) == 33 && near(200 * 33, 6600));

    checks.section("4. Peaks");
    const double clicks = in("click/s", {"100 M link/day", "100 click/link", "/ 86400 s/day"});
    checks.report("10 billion clicks a day: 115,741 per second; 6 servers of 20,000 carry the average",
                  about(clicks, 115741, 1e-5) && near(std::ceil(clicks / 20000), 6));
    checks.report("peak 347,222; / 14,000 = 24.8; 25 servers", about(3 * clicks, 347222, 1e-5) &&
                                                                   about(3 * clicks / 14000, 24.8, 0.001) &&
                                                                   near(std::ceil(3 * clicks / (20000 * 0.7)), 25));
    const std::vector<double> A = {10, 20, 60, 30}, B = {60, 30, 10, 20}, both = {70, 50, 70, 50};
    checks.report("regions: averages 30, 30 and 60, peaks 60, 60 and 70, ratios 2, 2 and 1.17",
                  near(sum(A) / 4, 30) && near(sum(B) / 4, 30) && near(sum(both) / 4, 60) && near(largest(both), 70) &&
                      about(70 / 60.0, 1.17, 0.003) && near(A[2] + B[2], both[2]));
    bool below = true, flatter = true;
    for (int run = 0; run < 20000; ++run) {
        std::vector<double> a, b, total;
        for (int i = 0; i < 24; ++i) {
            a.push_back(rng.lognormal(0, 1));
            b.push_back(rng.lognormal(0.5, 0.7));
            total.push_back(a.back() + b.back());
        }
        const double ka = largest(a) / (sum(a) / 24), kb = largest(b) / (sum(b) / 24),
                     k = largest(total) / (sum(total) / 24);
        below &= largest(total) <= largest(a) + largest(b) + 1e-9;
        flatter &= k <= std::max(ka, kb) + 1e-9 && ka >= 1 && kb >= 1;
    }
    checks.report("20,000 random days: peak of the sum ≤ sum of the peaks", below);
    checks.report("... and the mixture never has a larger peak factor than both of its parts; no factor is below 1",
                  flatter && 2 * 30 + 5 * 30 == 210 && 210 < 5 * 60);
    const std::vector<double> day = units::day_curve(3, 20, 10);
    const double over = units::moments_above(day, 120000 / clicks) / 10.0;
    checks.report("the made-up day: average 1, peak 3, 6 servers too weak for 9 hours",
                  near(sum(day) / 240, 1, 1e-9) && near(largest(day), 3, 1e-6) && about(over, 9, 0.05),
                  f("{:.1f} h", over));
    checks.report("WhatsApp: 342,000 per second at the peak, 19 billion a day: 1.6",
                  about(342000 / (19e9 / 86400), 1.6, 0.03), f("{:.2f}", 342000 / (19e9 / 86400)));
    checks.report("job scheduler 6.6, stock exchange 47",
                  about(132000 / 20000.0, 6.6) && about(1e6 / (500e6 / (6.5 * 3600)), 47, 0.01));
    checks.report("60% on average with a peak factor of 2 is 120%", near(0.6 * 2, 1.2));
    const double typed = 5e9 * 6 / 86400;
    checks.report("autocomplete: 347,000 per second, peak 1.04 million, 35 servers",
                  about(typed, 347000, 0.001) && about(3 * typed, 1.04e6, 0.002) &&
                      about(3 * typed / 30000, 34.7, 0.001) && near(std::ceil(3 * typed / 30000), 35));

    checks.section("5. Cost models");
    const auto per_million = [](double dollars_per_hour, double tokens_per_second, double busy) {
        return dollars_per_hour / (tokens_per_second * 3600 * busy) * 1e6;
    };
    checks.report("140 tokens/s: 504,000 per hour, 3.97 dollars per million; 2,500 tokens/s: 0.22; busy 25%: 0.89",
                  140 * 3600 == 504000 && 2500 * 3600 == 9000000 && about(per_million(2, 140, 1), 3.97, 0.001) &&
                      about(per_million(2, 2500, 1), 0.22, 0.02) && about(per_million(2, 2500, 0.25), 0.89, 0.002));
    const auto cents_per_order = [](double n) { return (600 + 2 * n / 1000) / n * 100; };
    checks.report("10,000 orders: 620 dollars, 6.2 cents each; a million: 2,600 dollars, 0.26 cents each",
                  near(600 + 2 * 10.0, 620) && near(cents_per_order(1e4), 6.2) && near(600 + 2 * 1000.0, 2600) &&
                      near(cents_per_order(1e6), 0.26));
    bool falling = true;
    for (double n = 1; n < 1e9; n *= 1.5)
        falling &= cents_per_order(n * 1.5) < cents_per_order(n) && cents_per_order(n) > 0.2;
    checks.report("the cost of one order always falls and never reaches 0.2 cents", falling);
    double bill = 0;
    for (int gb = 1; gb <= 1000000; ++gb)
        bill += gb <= 10000 ? 0.09 : gb <= 50000 ? 0.085 : gb <= 150000 ? 0.07 : 0.05;  // every GB pays its own price
    checks.report("1 PB, added GB by GB: 53,800 dollars, 5.4 cents on average; 90,000 is 67% too much",
                  near(bill, 53800, 1e-3) && about(bill / 1e6, 0.054, 0.005) && about(90000 / bill - 1, 0.67, 0.005),
                  f("{:,.0f}", bill));
    const auto megabytes_per_second = [](double kib) {
        return kib * 1024 / (0.001 + kib * 1024 / 100e6) / 1e6;
    };  // 1 ms per request, a link of 100 MB/s
    checks.report("16 KB per request instead of 1 KB: 14 MB/s instead of 1",
                  about(megabytes_per_second(16), 14) && about(megabytes_per_second(1), 1, 0.02),
                  f("{:.1f} and {:.1f}", megabytes_per_second(16), megabytes_per_second(1)));
    checks.report("payback time: 819,000 / 5,750 = 142.4 months, almost 12 years; one token: 0.00000397 dollars",
                  near(819000 / 5750.0, 142.4, 0.05) && 142 * 5750 < 819000 && about(142.4 / 12, 11.9, 0.003) &&
                      about(per_million(2, 140, 1) / 1e6, 0.00000397, 0.001));
    checks.report("1.5 million dollars over 36 months: about 42,000; 36 months at 2.3 cents: 83 cents",
                  about(1.5e6 / 36, 42000) && about(0.023 * 36, 0.83, 0.003));
    const double logs = in("GB/month", {"10,000 request/s", "1 KB/request", "2,592,000 s/month"});
    checks.report("logs: 10 MB/s, 25,900 GB, 13,000 dollars, 650 with 5%",
                  about(logs, 25900, 0.001) && about(logs * 0.5, 13000, 0.004) && about(logs * 0.5 * 0.05, 650, 0.004));

    checks.section("6. Budgets");
    checks.report("20, 30, 40 ms: 90 in a row, 40 together, 55 with 10 before and 5 after",
                  20 + 30 + 40 == 90 && std::max({20, 30, 40}) == 40 && 10 + 40 + 5 == 55);
    checks.report("the page: 10 + 5 + 30 + 5 + 20 + 60 + 10 + 20 + 40 = 200 ms",
                  10 + 5 + 30 + 5 + 20 + 60 + 10 + 20 + 40 == 200);
    bool between = true, whole = true;
    for (int run = 0; run < 5000; ++run) {
        std::vector<double> t;
        for (i64 i = rng.integers(1, 12); i > 0; --i) t.push_back(rng.exponential(20));
        between &= largest(t) <= sum(t) + 1e-12;
        double given = 0;
        for (const double w : t) given += 800 * w / sum(t);
        whole &= near(given, 800, 1e-9);
    }
    checks.report("5,000 random sets of steps: the longest is never more than the sum", between);
    checks.report("5,000 random sets of weights: the shares always add up to the whole", whole);
    checks.report("weights 1, 1, 2, 4 of 800: 100, 100, 200, 400",
                  split_whole(800, {1, 1, 2, 4}) == std::vector<int>{100, 100, 200, 400});
    checks.report("the page after its heavy ranking: 130 ms are over, 70 are left",
                  10 + 5 + 30 + 5 + 20 + 60 == 130 && 200 - 130 == 70);
    checks.report("equal weights: B / n; 200,000 writes at 10,000 per counter: 20 counters",
                  split_whole(800, {1, 1, 1, 1}) == std::vector<int>{200, 200, 200, 200} &&
                      near(std::ceil(200000 / 10000.0), 20));
    checks.report("10 servers for 5, 3, 1: 5.56, 3.33, 1.11, that is 6, 3, 1",
                  about(50 / 9.0, 5.56, 0.001) && about(30 / 9.0, 3.33, 0.002) && about(10 / 9.0, 1.11, 0.002) &&
                      split_whole(10, {5, 3, 1}) == std::vector<int>{6, 3, 1});
    checks.report("10% of 1.39 million per second for 5 s: about 700,000 followers", about(0.1 * 1390000 * 5, 700000));
    int late = 0;
    for (int page = 0; page < 200000; ++page) {
        bool ok = true;
        for (int step = 0; step < 4; ++step) ok &= rng.random() < 0.99;
        late += !ok;
    }
    checks.report("4 steps that are in time 99 of 100 times: 4 of 100 pages are late",
                  about(1 - std::pow(0.99, 4), 0.04, 0.02) && about(late / 200000.0, 0.0394, 0.05),
                  f("simulated: {:.3f}", late / 200000.0));
    checks.report("a split limit: min(82.5, 10) + 9 · 7.5 = 77.5",
                  near(75 + 7.5, 82.5) && near(std::min(82.5, 10.0) + 9 * 7.5, 77.5));
    checks.report("fraud check: 47 ms, 53 ms of slack",
                  3 + std::max(5, 15) + 3 + 1 + 8 + 2 + 15 == 47 && 100 - 47 == 53);

    checks.section("7. Rounding and errors");
    checks.report("220 for 200: 20 absolute, 10% relative; the same 20 of 20,000: 0.1%",
                  near((220 - 200) / 200.0, 0.1) && near(20 / 20000.0, 0.001));
    checks.report("10% and 5% give 15.5%; 1.2 · 1.1 = 1.32; 1.16^5 = 2.1, while 1 + 5 · 0.16 = 1.8",
                  near(1.1 * 1.05, 1.155) && near(1.2 * 1.1, 1.32) && about(std::pow(1.16, 5), 2.1, 0.002) &&
                      near(1 + 5 * 0.16, 1.8));
    bool product = true, quotient = true;
    for (int run = 0; run < 20000; ++run) {
        const double a = rng.uniform(-0.1, 0.1), b = rng.uniform(-0.1, 0.1);
        product &= near((1 + a) * (1 + b), 1 + a + b + a * b, 1e-12);
        quotient &= std::abs((1 + a) / (1 + b) - (1 + a - b)) < 0.025;
    }
    checks.report("20,000 random errors up to 10%: products follow a + b + ab, quotients a − b up to 2.5%",
                  product && quotient);
    double low = 1e9, high = -1e9;
    for (const double x : {990.0, 1010.0})
        for (const double y : {970.0, 990.0}) {
            low = std::min(low, x - y);
            high = std::max(high, x - y);
        }
    checks.report("(1,000 ± 10) − (980 ± 10) goes from 0 to 40; (100 ± 5) + (200 ± 10) = 300 ± 15",
                  near(low, 0) && near(high, 40) && 105 + 210 == 315 && 95 + 190 == 285);
    double two = 0, one = 0;
    for (double x = 1; x < 10; x += 0.0001) {
        two = worse(two, std::abs(significant(x, 2) - x) / x);
        one = worse(one, std::abs(significant(x, 1) - x) / x);
    }
    checks.report("two significant digits: at most 5% wrong; one digit: at most 33%",
                  two < 0.05 && one < 1 / 3.0 + 1e-4, f("{:.1%} and {:.1%}", two, one));
    checks.report("115,741 with two significant digits is 1.2 · 10^5", near(significant(115741, 2), 120000));
    double apart = 0, tick = 0;
    for (int run = 0; run < 100000; ++run) {
        apart = worse(apart, std::abs(rng.uniform(-4, 4) - rng.uniform(-4, 4)));
        const double t = rng.uniform(0, 1000);
        tick = std::max(tick, t - std::floor(t / 10) * 10);
    }
    checks.report(
        "two clocks, each at most 4 ms wrong: up to 8 ms apart; a clock with steps of 10 ms: up to 10 ms wrong",
        apart <= 8 && apart > 7.9 && tick < 10 && tick > 9.9, f("{:.2f}, {:.2f}", apart, tick));
    checks.report("1,000,000 too high: 10% of 10 million, 20,000 times 50",
                  near(1e6 / 1e7, 0.1) && near(1e6 / 50, 20000));
    std::vector<double> corners;
    for (const double x : {0.8, 1.2})
        for (const double y : {0.8, 1.2})
            for (const double z : {0.8, 1.2}) corners.push_back(x * y * z);
    checks.report(
        "three factors, each ±20%: from 0.51 to 1.73 times the truth (all 8 corners)",
        about(*std::min_element(corners.begin(), corners.end()), 0.51, 0.005) && about(largest(corners), 1.73, 0.005));

    checks.section("8. Fermi estimates");
    const double bitly = in("click/s", {"100 G click/year", "/ 31,536,000 s/year"});
    checks.report("Bitly: 3,200 clicks per second; ours is more than 30 times as large; 50 clicks per link",
                  about(bitly, 3200) && clicks / bitly > 30 && near(100 / 2.0, 50),
                  f("{:,.0f}, {:.1f} times", bitly, clicks / bitly));
    checks.report("in the head: 10^8 · 10^2 / 10^5 = 10^5", near(1e8 * 1e2 / 1e5, 1e5));
    std::vector<int> cases(6, 0);
    int good = 0, terrible = 0;
    for (int pattern = 0; pattern < 32; ++pattern) {
        double result = 1;
        int too_high = 0;
        for (int guess = 0; guess < 5; ++guess) {
            const bool up = pattern >> guess & 1;
            result *= up ? 2.0 : 0.5;
            too_high += up;
        }
        ++cases[static_cast<std::size_t>(too_high)];
        good += result >= 0.5 && result <= 2;
        terrible += result == 32 || result == 1 / 32.0;
        if (!near(result, std::pow(2, 2 * too_high - 5))) good = -100;
    }
    checks.report("all 32 cases of 5 guesses: 1, 5, 10, 10, 5, 1; 20 are within 2, 2 are off by 32",
                  cases == std::vector<int>{1, 5, 10, 10, 5, 1} && good == 20 && terrible == 2);
    std::vector<double> off;
    for (int i = 0; i < 100000; ++i) {
        double exponent = 0;
        for (int j = 0; j < 10; ++j) exponent += rng.uniform(-1, 1);
        off.push_back(std::pow(2, std::abs(exponent)));
    }
    std::sort(off.begin(), off.end());
    checks.report("ten random guesses within 2: half of the products within 2.4, 9 of 10 within 8, worst 1,024",
                  about(off[50000], 2.4, 0.03) && about(off[90000], 8, 0.05),
                  f("{:.2f}, {:.2f}", off[50000], off[90000]));
    checks.report("shortener: 1,157 links per second; storage 55 TB a year (60 in the head)",
                  about(in("link/s", {"100 M link/day", "/ 86400 s/day"}), 1157, 0.001) &&
                      about(in("TB/year", {"100 M link/day", "500 B/link", "365 day/year", "3"}), 55, 0.01) &&
                      near(1e8 * 500 * 400 * 3, 60e12));
    checks.report("shortener: network 1.4 Gbit/s at the peak (1.2 in the head); 300,000 / 14,000 is about 20",
                  about(3 * clicks * 500 * 8, 1.4e9, 0.01) && near(300000.0 * 500 * 8, 1.2e9) &&
                      about(300000 / 14000.0, 20, 0.08));
    checks.report("three regions, one may fail: 13 + 2 spares each, 45 servers",
                  near(3 * (std::ceil(350000 / 2.0 / 14000) + 2), 45));
    const double bits = in("bit/day", {"1e9 h/day", "3600 s/h", "2 Mbit/s"}),
                 site = in("Tbit/s", {"1e9 h/day", "3600 s/h", "2 Mbit/s", "/ 86400 s/day"});
    checks.report("video site, route 1: 7.2 · 10^18 bit per day, 83 Tbit/s",
                  about(bits, 7.2e18, 1e-9) && about(site, 83, 0.005));
    const double watching = in("h/h", {"1e9 h/day", "/ 24 h/day"});
    checks.report("video site, route 2: 42 million people × 2 Mbit/s = 83 Tbit/s, exactly the same",
                  about(watching, 42e6, 0.01) && near(watching * 2e6 / 1e12, site, 1e-9));
    const double world = in("Tbit/s", {"7.3e21 B/year", "8 bit/B", "/ 31536000 s/year"});
    checks.report(
        "the whole internet in 2024: 1,850 Tbit/s; the site is 4.5% of it, or 36% with bits and bytes mixed up",
        about(world, 1850, 0.002) && about(site / world, 0.045, 0.01) && about(8 * site / world, 0.36, 0.005),
        f("{:,.0f}", world));
    const double upload = in("Tbit/s", {"500 h/min", "1440 min/day", "3600 s/h", "10 Mbit/s", "/ 86400 s/day"});
    checks.report("500 hours per minute are 30,000 uploads at the same time, 0.3 Tbit/s",
                  500 * 60 == 30000 && near(30000 * 10e6, 0.3e12, 1));
    checks.report("evening 170 Tbit/s, more than 4,000 servers of 40 Gbit/s; uploads 0.3 Tbit/s, 280 times less",
                  about(2 * site, 170, 0.02) && 2 * site * 1000 / 40 > 4000 && about(upload, 0.3, 0.001) &&
                      about(site / upload, 280, 0.01));
    const auto servers = [](double users, double online, double kb, double full) {
        return std::ceil(users * online / (32e9 / (kb * 1000) * full) - 1e-9);
    };
    checks.report("chat: 150 million connections, 700,000 per server, 215 servers; 108 with 16 KB, 429 with 64 KB",
                  near(500e6 * 0.3, 150e6) && near(32e9 / 32e3 * 0.7, 700000, 1e-6) &&
                      near(servers(500e6, 0.3, 32, 0.7), 215) && near(servers(500e6, 0.3, 16, 0.7), 108) &&
                      near(servers(500e6, 0.3, 64, 0.7), 429));
    checks.report("the bill: 52,600 dollars; 10% off the storage saves 3.1%, off the servers 1.2%",
                  16500 + 11500 + 11300 + 7000 + 6300 == 52600 && about(1650 / 52600.0, 0.031, 0.02) &&
                      about(630 / 52600.0, 0.012, 0.01));
    checks.report("servers of 44 instead of 40 Gbit/s, 10% more: 0.91 times as many servers, 9% less",
                  about((2 * site * 1000 / 44) / (2 * site * 1000 / 40), 0.91, 0.002));
    checks.report("small estimates: 30,000 places, 86%, 50 s",
                  near(2e8 * 0.018 / 120, 30000, 1e-6) && about(60 * 1.2 * 1.2, 86, 0.01) && 60 - 10 == 50);
    checks.report("the Mississippi: 1 · 1/250 · 120 and 1000 · 1000 / 5000 / 365 cubic miles a day, both about half",
                  about(120 / 250.0, 0.5, 0.05) && about(1e6 / 5000 / 365, 0.5, 0.1),
                  f("{:.2f} and {:.2f}", 120 / 250.0, 1e6 / 5000 / 365));
    const double feed = in("Gbit/s", {"500 M user", "10 load/user/day", "20 KB/load", "8 bit/B", "/ 86400 s/day", "3"});
    checks.report(
        "news feed: 28 Gbit/s at the peak, 24 in the head by both routes",
        about(feed, 28, 0.01) && near(5e9 / 1e5 * 3 * 20e3 * 8, 24e9, 1) && near(5e8 * 2e5 / 1e5 * 8 * 3, 24e9, 1),
        f("{:.1f}", feed));

    checks.section("9. Practice and interview questions");
    checks.report("60 Mbit/s is 7.5 MB/s; 3 GB at 50 MB/s: 60 s",
                  near(60 / 8.0, 7.5) && near(400 / 8.0, 50) && near(3000 / 50.0, 60));
    checks.report("2 billion a day: 60,000 at the peak and 20 servers in the head, 69,444 and 24 exactly",
                  near(2e9 / 1e5 * 3 / 3000, 20) && about(2e9 / 86400 * 3, 69444, 1e-5) &&
                      near(std::ceil(2e9 / 86400 * 3 / 3000), 24));
    checks.report("32 GiB / 32 KiB = 2^20 = 1,048,576",
                  near(quantity("32 GiB").value / quantity("32 KiB").value, 1048576));
    checks.report("100 TB over 1 Gbit/s: 800,000 s, 9.3 days; by car in 5 h: 44 Gbit/s",
                  near(in("s", {"100 TB", "8 bit/B", "/ 1 Gbit/s"}), 800000, 1e-3) && 800000 / 86400.0 > 9 &&
                      about(8e14 / 18000, 44e9, 0.02));
    checks.report(
        "463,000 messages: 1.39 million receipts; 50,000 h / 16,384 GPUs = 3.05 h",
        about(463000 * 1.5 * 2, 1.39e6, 0.001) && about(50000 / 16384.0, 3.05, 0.001) && about(50000 / 8760.0, 5.7));
    checks.report("queue: 400 against 940 dollars, and 1,200 against 1,020",
                  near(1000 * 0.4, 400) && near(900 + 1000 * 0.04, 940) && near(3000 * 0.4, 1200) &&
                      near(900 + 3000 * 0.04, 1020));
    checks.report("video call: 132 ms, 18 left; across the Atlantic 170, 20 too long",
                  25 + 5 + 20 + 2 + 20 + 40 + 20 == 132 && 150 - 132 == 18 && 132 + 38 == 170);
    checks.report("two counters: a difference of 100,000 ± 199,000",
                  10000000 - 9900000 == 100000 && near(0.01 * 10000000 + 0.01 * 9900000, 199000, 1e-6));
    checks.report("1 billion a day: 11,574 per second, about 35,000 at the peak",
                  about(1e9 / 86400, 11574, 1e-4) && about(3e9 / 86400, 35000, 0.01));
    checks.report("New York to London and back: at least 56 ms", near(2 * 5600 / 200.0, 56));
    return checks.finish();
}
