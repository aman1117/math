#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "review/problem.hpp"

namespace units {

using namespace lab;
using review::Problem;

inline Problem copy_time(Random& rng) {
    const int gb = static_cast<int>(rng.randint(2, 90)) * 10,
              mbit = rng.choice(std::vector<int>{50, 100, 200, 400, 800});
    const double seconds = gb * 8000.0 / mbit;
    const bool hours = seconds > 7200;
    const double x = seconds / (hours ? 3600 : 60);
    const std::string unit = hours ? "h" : "min";
    return {
        f("A database of {} GB must be copied over a link of {} Mbit/s. How many {} does it take?", gb, mbit,
          hours ? "hours" : "minutes"),
        x, unit,
        f("Bytes to bits: {} GB × 8 bit/B = {:,} Gbit = {:,} Mbit.\n"
          "Amount / rate: {:,} Mbit / {} Mbit/s = {:,.0f} s.\n"
          "Seconds to {}: / {:,} = {:.4g} {}",
          gb, gb * 8, gb * 8000, gb * 8000, mbit, seconds, hours ? "hours" : "minutes", hours ? 3600 : 60, x, unit)};
}

inline Problem bytes_per_day(Random& rng) {
    const int millions = static_cast<int>(rng.randint(1, 40)), every = rng.choice(std::vector<int>{5, 10, 15, 30, 60}),
              bytes = rng.choice(std::vector<int>{8, 16, 24, 100});
    const double gb = millions * 1e6 * (86400.0 / every) * bytes / 1e9;
    const bool large = gb >= 1000;
    const double x = large ? gb / 1000 : gb;
    const std::string unit = large ? "TB" : "GB";
    return {
        f("{} million sensors send one value every {} seconds. A value takes {} bytes. How many {} per day is that?",
          millions, every, bytes, unit),
        x, unit,
        f("Values per sensor and day: 86,400 s / {} s = {:,}.\n"
          "{} · 10^6 sensors × {:,} values/sensor × {} B/value: sensors and values cancel, bytes are left.\n"
          "= {:.4g} · 10^{} B = {:.4g} {} per day",
          every, 86400 / every, millions, 86400 / every, bytes, x, large ? 12 : 9, x, unit)};
}

inline Problem last_byte(Random& rng) {
    const int mb = static_cast<int>(rng.randint(3, 20)), gbit = rng.choice(std::vector<int>{1, 2, 5, 10}),
              km = static_cast<int>(rng.randint(4, 60)) * 200;  // neither part is so small that you could forget it
    const double push = mb * 8.0 / gbit, way = km / 200.0, x = push + way;
    return {f("You send {} MB through a cable of {} Gbit/s to a city {:,} km away. Light in the cable covers 200 km "
              "per millisecond. After how many milliseconds has the last byte arrived?",
              mb, gbit, km),
            x, "ms",
            f("Pushing the data into the cable: {} MB × 8 = {} Mbit, and {} Gbit/s is {:,} Mbit per ms: {:.4g} ms.\n"
              "Travelling: {:,} km / 200 km/ms = {:.4g} ms.\n"
              "One after the other: {:.4g} + {:.4g} = {:.4g} ms",
              mb, mb * 8, gbit, gbit, push, km, way, push, way, x)};
}

inline Problem catch_up(Random& rng) {
    const int can = static_cast<int>(rng.randint(9, 30)) * 100,
              burst = can + static_cast<int>(rng.randint(1, 15)) * 100,
              length = static_cast<int>(rng.randint(1, 12)) * 10;
    const int later = can - static_cast<int>(rng.randint(1, 4)) * 100;
    const int backlog = (burst - can) * length;
    const double x = backlog / static_cast<double>(can - later);
    return {f("A job can process {:,} events per second. For {} seconds {:,} events per second arrive, and after that "
              "{:,} per second. How many seconds after the end of the burst is the queue empty?",
              can, length, burst, later),
            x, "s",
            f("During the burst the queue grows by {:,} − {:,} = {:,} per second, for {} s: {:,} events.\n"
              "Afterwards it shrinks by {:,} − {:,} = {:,} per second.\n"
              "{:,} / {:,} = {:.4g} s",
              burst, can, burst - can, length, backlog, can, later, can - later, backlog, can - later, x)};
}

inline Problem direct_or_inverse(Random& rng) {
    if (rng.below(2) == 0) {
        const int servers = static_cast<int>(rng.randint(2, 12)), each = static_cast<int>(rng.randint(2, 20)) * 500,
                  factor = static_cast<int>(rng.randint(2, 9));
        const double x = servers * factor;
        return {f("{} servers carry {:,} requests per second and are just busy enough. How many servers of the same "
                  "kind do you need for {:,} requests per second?",
                  servers, servers * each, servers * each * factor),
                x, "servers",
                f("More load needs more servers: direct proportion.\n"
                  "{} × {:,} / {:,} = {} × {} = {:.4g}",
                  servers, servers * each * factor, servers * each, servers, factor, x)};
    }
    const int workers = static_cast<int>(rng.randint(2, 12)), hours = static_cast<int>(rng.randint(3, 30)),
              now = workers * static_cast<int>(rng.randint(2, 5)) + static_cast<int>(rng.randint(0, 3));
    const double x = workers * hours / static_cast<double>(now);
    return {f("{} workers need {} hours for a job that can be split freely. How many hours do {} workers need?",
              workers, hours, now),
            x, "h",
            f("More workers need less time: inverse proportion.\n"
              "The job is {} × {} = {} worker-hours, whoever does it.\n"
              "{} / {} = {:.4g} h",
              workers, hours, workers * hours, workers * hours, now, x)};
}

inline Problem write_amplification(Random& rng) {
    const int copies = static_cast<int>(rng.randint(2, 5)), again = static_cast<int>(rng.randint(4, 25)),
              mb = static_cast<int>(rng.randint(2, 60)) * 10;
    const double x = static_cast<double>(mb) * copies * (1 + again) / 1000;
    return {f("A database keeps {} copies of all data. Each copy writes the data once to a log and then {} times more "
              "while it merges its files. Users write {} MB/s. How many GB/s do all disks write together?",
              copies, again, mb),
            x, "GB/s",
            f("Inside one copy the writes add up: 1 + {} = {}.\n"
              "The copies multiply: {} × {} = {}. This is the amplification factor.\n"
              "{} MB/s × {} = {:,.0f} MB/s = {:.4g} GB/s",
              again, 1 + again, copies, 1 + again, copies * (1 + again), mb, copies * (1 + again), x * 1000, x)};
}

inline Problem servers_for_the_peak(Random& rng) {
    const int billions = static_cast<int>(rng.randint(2, 40)), peak = static_cast<int>(rng.randint(2, 5)),
              can = static_cast<int>(rng.randint(4, 40)) * 500, busy = static_cast<int>(rng.randint(5, 8)) * 10;
    const double average = billions * 1e9 / 86400, exact = average * peak / (can * busy / 100.0), x = std::ceil(exact);
    return {f("A service gets {} billion requests a day. The peak is {} times the average. One server can answer {:,} "
              "requests per second and should be at most {}% busy. How many servers do you need, without spares? "
              "(Calculate with 86,400 s.)",
              billions, peak, can, busy),
            x, "servers",
            f("Average: {} · 10^9 / 86,400 = {:,.0f} per second. Peak: × {} = {:,.0f}.\n"
              "One server may do {:,} × {:.1f} = {:,.0f}.\n"
              "{:,.0f} / {:,.0f} = {:.2f}, rounded up: {:.0f}",
              billions, average, peak, average * peak, can, busy / 100.0, can * busy / 100.0, average * peak,
              can * busy / 100.0, exact, x),
            0.3 / x};  // the whole number counts: neither one server more nor one less
}

inline Problem two_regions(Random& rng) {
    std::vector<int> a = {1, 2, 3, 6}, b = {1, 2, 3, 6};
    const int size_a = static_cast<int>(rng.randint(1, 9)) * 10, size_b = static_cast<int>(rng.randint(1, 9)) * 10;
    rng.shuffle(a);
    do rng.shuffle(b);
    while (std::max_element(a.begin(), a.end()) - a.begin() ==
           std::max_element(b.begin(), b.end()) - b.begin());  // the peaks come at different times
    int top = 0;
    std::string rows_a, rows_b, both;
    for (std::size_t i = 0; i < 4; ++i) {
        const int x = a[i] * size_a, y = b[i] * size_b;
        const std::string gap = i ? ", " : "";
        rows_a += gap + std::to_string(x);
        rows_b += gap + std::to_string(y);
        both += gap + std::to_string(x + y);
        top = std::max(top, x + y);
    }
    const double mean = 3.0 * (size_a + size_b), x = top / mean;
    return {f("Two regions have these loads in the four parts of a day (requests per second):\n"
              "  region A: {}\n"
              "  region B: {}\n"
              "Each one alone has a peak of 2 times its average. What is peak / average for both together?",
              rows_a, rows_b),
            x, "",
            f("Add the loads part by part: {}.\n"
              "Peak {}, average {:g}: {} / {:g} = {:.4g}.\n"
              "The peaks come at different times, so the mixture is flatter than its parts.",
              both, top, mean, top, mean, x)};
}

inline Problem tokens_on_a_gpu(Random& rng) {
    const double hour = static_cast<double>(rng.randint(4, 24)) / 4;
    const int rate = static_cast<int>(rng.randint(2, 40)) * 100, busy = static_cast<int>(rng.randint(2, 10)) * 10;
    const double useful = rate * 3600.0 * busy / 100, x = hour / useful * 1e6;
    return {f("A rented GPU costs {:.2f} dollars per hour. When it works, it writes {:,} tokens per second, and it "
              "works {}% of the time. What do a million tokens cost, in dollars?",
              hour, rate, busy),
            x, "dollars",
            f("Tokens in one paid hour: {:,} × 3,600 × {:.1f} = {:.4g} million.\n"
              "Dollars per hour / million tokens per hour: hours cancel.\n"
              "{:.2f} / {:.4g} = {:.3g} dollars per million tokens",
              rate, busy / 100.0, useful / 1e6, hour, useful / 1e6, x)};
}

inline Problem price_steps(Random& rng) {
    const int one = rng.choice(std::vector<int>{9, 10, 12}), two = rng.choice(std::vector<int>{7, 8}),
              rest = rng.choice(std::vector<int>{4, 5}), tb = static_cast<int>(rng.randint(12, 30)) * 5;
    const double x = 100.0 * one + 400.0 * two + (tb - 50) * 10.0 * rest;
    return {f("Traffic costs {} cents per GB for the first 10 TB of a month, {} cents for the next 40 TB, and {} cents "
              "for all the rest. What do {} TB cost, in dollars?",
              one, two, rest, tb),
            x, "dollars",
            f("Every GB pays the price of its own step (1 TB = 1,000 GB):\n"
              "10,000 × {:.2f} + 40,000 × {:.2f} + {:,} × {:.2f} = {:,} + {:,} + {:,} = {:,.0f} dollars.\n"
              "({:,} dollars if every GB cost {} cents: too much.)",
              one / 100.0, two / 100.0, (tb - 50) * 1000, rest / 100.0, 100 * one, 400 * two, (tb - 50) * 10 * rest, x,
              tb * 10 * one, one)};
}

inline Problem share_of_the_fixed_cost(Random& rng) {
    const int fixed = static_cast<int>(rng.randint(2, 40)) * 100, per_thousand = static_cast<int>(rng.randint(2, 9)),
              thousands = static_cast<int>(rng.randint(20, 80)) * 10;
    const double total = fixed + per_thousand * static_cast<double>(thousands), x = total * 100 / (thousands * 1000.0);
    return {
        f("A system costs {:,} dollars a month even without customers, plus {} dollars for every 1,000 orders. This "
          "month it had {:,} orders. What did one order cost, in cents?",
          fixed, per_thousand, thousands * 1000),
        x, "cents",
        f("Fixed + variable: {:,} + {} × {} = {:,.0f} dollars.\n"
          "Shared by {:,} orders: {:,.0f} × 100 / {:,} = {:.4g} cents.\n"
          "(Only {:.2g} cents of it are the order itself; the rest is its share of the fixed cost.)",
          fixed, per_thousand, thousands, total, thousands * 1000, total, thousands * 1000, x, per_thousand / 10.0)};
}

inline Problem page_budget(Random& rng) {
    const int before = static_cast<int>(rng.randint(2, 20)), after = static_cast<int>(rng.randint(2, 30)),
              budget = static_cast<int>(rng.randint(12, 30)) * 10;
    std::vector<int> calls;
    for (int i = 0; i < 4; ++i) calls.push_back(static_cast<int>(rng.randint(5, 60)));
    const int slowest = *std::max_element(calls.begin(), calls.end());
    const double x = budget - before - slowest - after;
    return {
        f("A page must be ready after {} ms. First it works for {} ms. Then it makes four calls at the same time: {}, "
          "{}, {} and {} ms. After that it needs {} ms to build the answer. How many milliseconds of slack are left?",
          budget, before, calls[0], calls[1], calls[2], calls[3], after),
        x, "ms",
        f("Calls at the same time: wait for the slowest one, {} ms.\n"
          "One after the other: {} + {} + {} = {} ms.\n"
          "{} − {} = {} ms",
          slowest, before, slowest, after, before + slowest + after, budget, before + slowest + after,
          budget - before - slowest - after),
        0.3 / x};  // every millisecond counts, or a forgotten short step would pass
}

inline Problem split_by_weight(Random& rng) {
    std::vector<int> w;
    int sum = 0;
    for (int i = 0; i < 4; ++i) {
        w.push_back(static_cast<int>(rng.randint(1, 8)));
        sum += w.back();
    }
    const int total = static_cast<int>(rng.randint(3, 40)) * 100;
    const double x = total * w[3] / static_cast<double>(sum);
    return {f("Four customers share {:,} requests per second in the ratio {} : {} : {} : {}. How many does the last "
              "one get?",
              total, w[0], w[1], w[2], w[3]),
            x, "",
            f("All weights together: {} + {} + {} + {} = {}.\n"
              "The last customer gets {} of {} parts: {:,} × {} / {} = {:.4g}",
              w[0], w[1], w[2], w[3], sum, w[3], sum, total, w[3], sum, x)};
}

inline Problem chain_of_errors(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 8)), percent = static_cast<int>(rng.randint(8, 40));
    const double x = (std::pow(1 + percent / 100.0, n) - 1) * 100;
    return {f("You multiply {} numbers. Each of them is {}% too large. By how many percent is the result too large?", n,
              percent),
            x, "%",
            f("Each number has a wrong factor of {:.2f}. In a product the factors multiply:\n"
              "{:.2f}^{} = {:.4g}, so the result is {:.4g}% too large.\n"
              "(Adding the percentages gives {}%: too little, because the errors are large.)",
              1 + percent / 100.0, 1 + percent / 100.0, n, 1 + x / 100, x, n * percent)};
}

inline Problem difference_of_counters(Random& rng) {
    const int b = static_cast<int>(rng.randint(20, 90)) * 10, a = b + static_cast<int>(rng.randint(1, 9)),
              percent = static_cast<int>(rng.randint(1, 5));
    const double x = (a + b) * percent / 100.0;
    return {f("One counter shows {} million views, another one {} million. Each of them can be wrong by up to {}% of "
              "what it shows. By how many million views can the DIFFERENCE be wrong, at most?",
              a, b, percent),
            x, "million",
            f("Absolute errors: {} × {:.2f} = {:.4g} million and {} × {:.2f} = {:.4g} million.\n"
              "In the worst case one counter is too high and the other too low, so the errors add up: {:.4g} million.\n"
              "The difference itself is only {} million.",
              a, percent / 100.0, a * percent / 100.0, b, percent / 100.0, b * percent / 100.0, x, a - b)};
}

inline Problem peak_bandwidth(Random& rng) {
    const int users = static_cast<int>(rng.randint(2, 60)) * 10, loads = static_cast<int>(rng.randint(4, 30)),
              kb = static_cast<int>(rng.randint(1, 20)) * 10, peak = static_cast<int>(rng.randint(2, 4));
    const double x = users * 1e6 * loads * kb * 1e3 * 8 / 86400 * peak / 1e9;
    return {f("{} million users load a page {} times a day. One page is {} KB. The peak is {} times the average. How "
              "many Gbit/s must the network carry at the peak? An answer within 20% is fine: do it in your head.",
              users, loads, kb, peak),
            x, "Gbit/s",
            f("Loads per day: {} · 10^6 × {} = {:.4g} · 10^9. Per second: / 10^5 is about {:,.0f}.\n"
              "Times {} KB × 8 bit/B: about {:.3g} Gbit/s on average. Times {}: about {:.3g}.\n"
              "(With 86,400 seconds: {:.4g} Gbit/s.)",
              users, loads, users * loads / 1000.0, users * 1e6 * loads / 1e5, kb,
              users * 1e6 * loads / 1e5 * kb * 8e3 / 1e9, peak, users * 1e6 * loads / 1e5 * kb * 8e3 / 1e9 * peak, x),
            0.2};
}

inline Problem part_of_a_bill(Random& rng) {
    int storage, servers, traffic;
    do {
        storage = static_cast<int>(rng.randint(5, 60));
        servers = static_cast<int>(rng.randint(5, 60));
        traffic = static_cast<int>(rng.randint(5, 60));
    } while (std::abs(storage + servers + traffic - 100) < 5);  // with 100 you could forget to divide by the total
    const int cheaper = static_cast<int>(rng.randint(2, 8)) * 5;
    const int which = static_cast<int>(rng.below(3)),
              part = which == 0   ? storage
                     : which == 1 ? servers
                                  : traffic,
              total = storage + servers + traffic;
    const std::string name = which == 0 ? "storage" : which == 1 ? "servers" : "traffic";
    const double x = 100.0 * part * cheaper / 100 / total;
    return {f("A service pays {} thousand dollars a month for storage, {} thousand for servers and {} thousand for "
              "traffic. The {} become{} {}% cheaper. By how many percent does the whole bill fall?",
              storage, servers, traffic, name, which == 1 ? "" : "s", cheaper),
            x, "%",
            f("Saving: {} × {:.2f} = {:.4g} thousand dollars. The whole bill: {} thousand.\n"
              "{:.4g} / {} = {:.4g}%. In a sum, a part moves the total only by its own share.",
              part, cheaper / 100.0, part * cheaper / 100.0, total, part * cheaper / 100.0, total, x)};
}

inline Problem second_route(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "You estimated the traffic of a video site from hours watched per day. Which check can also find a wrong "
            "ASSUMPTION, not only a slip in the arithmetic?",
            0,
            "",
            "A second route must start from another fact. The same numbers in another order, or with more digits, "
            "share the same assumption.",
            0.02,
            {"Compare the result with the traffic of the whole internet.", "Do the same calculation again.",
             "Do it again with 86,400 instead of 100,000 seconds.", "Multiply the same factors in another order."}};
    if (choice == 1)
        return {
            "Five guesses are multiplied. Each one is wrong by a factor of 2, up or down, like the toss of a coin. "
            "What is most likely?",
            0,
            "",
            "Too high and too low cancel in pairs. In 20 of the 32 cases one factor of 2 is left, in 10 cases a factor "
            "of 8, in 2 cases 32.",
            0.02,
            {"The result is within a factor of 2.", "The result is off by a factor of 32.",
             "The result is off by a factor of 10.", "The result is exactly right."}};
    return {
        "Your estimate multiplies: users (known to 5%), actions per day (known to 20%), bytes per action (known within "
        "a factor of 3). What do you measure first?",
        0,
        "",
        "In a product all factors have the same influence. So the least certain one decides how wrong the result can "
        "be.",
        0.02,
        {"The bytes per action.", "The users, because it is the largest number.", "All three equally.",
         "The actions per day."}};
}

inline std::vector<review::Kind> problems() {
    return {{"units#units-and-conversions", "copy-time", copy_time},
            {"units#units-and-conversions", "bytes-per-day", bytes_per_day},
            {"units#rates-amount-time-and-rate", "last-byte", last_byte},
            {"units#rates-amount-time-and-rate", "catch-up", catch_up},
            {"units#ratios-and-amplification", "direct-or-inverse", direct_or_inverse},
            {"units#ratios-and-amplification", "write-amplification", write_amplification},
            {"units#peaks-averages-and-headroom", "servers-for-the-peak", servers_for_the_peak},
            {"units#peaks-averages-and-headroom", "two-regions", two_regions},
            {"units#cost-models", "tokens-on-a-gpu", tokens_on_a_gpu},
            {"units#cost-models", "price-steps", price_steps},
            {"units#cost-models", "share-of-the-fixed-cost", share_of_the_fixed_cost},
            {"units#budgets-splitting-a-total", "page-budget", page_budget},
            {"units#budgets-splitting-a-total", "split-by-weight", split_by_weight},
            {"units#rounding-significant-digits-and-error", "chain-of-errors", chain_of_errors},
            {"units#rounding-significant-digits-and-error", "difference-of-counters", difference_of_counters},
            {"units#fermi-estimates", "peak-bandwidth", peak_bandwidth},
            {"units#fermi-estimates", "part-of-a-bill", part_of_a_bill},
            {"units#fermi-estimates", "second-route", second_route}};
}

}  // namespace units
