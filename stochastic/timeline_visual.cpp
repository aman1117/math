/// Things that happen one after another, step by step in your terminal. Guess the answer before you press Enter.
///
///   step 1   two rows of dots: which one is random?
///   step 2   a cached value expires: how many requests hit the database?
///   step 3   a random byte in a file of four chunks
///   step 4   a cache with an expiry time: cycles from miss to miss
///   step 5   random walks: how far do they get?
///   step 6   an alert with one limit and with two
///   step 7   1,000 servers, fast or slow, forget how they started
///   step 8   dead keys: flow in and flow out
///   step 9   a surfer who clicks at random
///   step 10  a rumour in a cluster of 1,000 servers
///   step 11  a load that creates itself: the tipping point
///
///     ./run stochastic/timeline_visual
///     ./run stochastic/timeline_visual --seed 7
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "stochastic/processes.hpp"

using namespace stochastic;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 92));
}

/// Moments between 0 and `until` on a line of `width` characters: ● for one, a digit for several.
std::string on_a_line(const std::vector<double>& moments, double until, int width) {
    std::vector<int> count(static_cast<std::size_t>(width), 0);
    for (const double t : moments) ++count[static_cast<std::size_t>(std::min(t / until, 0.999999) * width)];
    std::string line;
    for (const int n : count) line += n == 0 ? "·" : n == 1 ? "●" : std::to_string(std::min(n, 9));
    return line;
}

/// Share of the numbers for which `wanted` is true.
template <class F>
double share_of(const std::vector<double>& v, F wanted) {
    return static_cast<double>(std::count_if(v.begin(), v.end(), wanted)) / static_cast<double>(v.size());
}

void which_row_is_random(Random& rng) {
    print("STEP 1: requests during one minute, 30 in each row (a digit = several at almost the same moment).");
    print("  One row is random. The other one only looks random.\n");
    std::vector<double> random, even;
    for (int i = 0; i < 30; ++i) {
        random.push_back(rng.uniform(0, 60));
        even.push_back(2 * (i + rng.uniform(0.15, 0.85)));
    }
    print("  A  {}", blue(on_a_line(random, 60, 84)));
    print("  B  {}", green(on_a_line(even, 60, 84)));
    print("\n  Which one is random?");
    pause("\n  [Enter] ");
    print("\n  {}. Real chance makes crowds and holes. Row B was made with one request in every 2 seconds.",
          bold("Row A"));
    std::vector<double> gaps;
    for (int i = 0; i < 200000; ++i) gaps.push_back(rng.expovariate(1));
    print("\n  200,000 gaps between random arrivals, one per second on average:");
    print("    shorter than half a second   {:>5.1%}   (formula 1 − e^−0.5 = {:.1%})",
          share_of(gaps, [](double g) { return g < 0.5; }), 1 - nothing_comes(1, 0.5));
    print("    longer than three seconds    {:>5.1%}   (formula e^−3 = {:.1%})",
          share_of(gaps, [](double g) { return g > 3; }), nothing_comes(1, 3));
}

void a_value_expires(Random& rng) {
    print("STEP 2: a value in a cache is read 2,000 times per second. It expires, and to compute it again takes");
    print("  0.2 s. Until then every read goes to the database. How many equal queries does the database get?");
    pause("\n  [Enter] ");
    print();
    std::vector<double> queries, rare;
    for (int i = 0; i < 200000; ++i) rare.push_back(1 + static_cast<double>(arrivals(rng, 1, 0.2).size()));
    for (int i = 0; i < 20000; ++i) {
        queries.push_back(
            1 + static_cast<double>(arrivals(rng, 2000, 0.2).size()));  // the first miss and everybody after it
        if (i < 5) print("  expiry {}: {:>4.0f} queries  {}", i + 1, queries.back(), red(bar(queries.back(), 500, 50)));
    }
    print("\n  20,000 expiries: {} queries on average, ± {:.1f}. The formula: 1 + 2,000 × 0.2 = {}, ± √400 = 20.",
          bold(f("{:.1f}", average(queries))), std_dev(queries), bold("401"));
    print("  A key that is read once per second is different: a second query comes in only {:.1%} of the expiries",
          share_of(rare, [](double n) { return n > 1; }));
    print("  (1 − e^−0.2 = {:.1%}).", 1 - nothing_comes(1, 0.2));
}

void a_random_byte(Random& rng) {
    print("STEP 3: a file of 16 KB in four chunks. The average chunk has 4 KB. You change one random byte, and");
    print("  its chunk must be uploaded again. How many KB is that on average?\n");
    const std::vector<double> size = {2, 2, 2, 10};
    print("  {}{}{}{}   4 letters = 1 KB", blue("AAAAAAAA"), green("BBBBBBBB"), blue("CCCCCCCC"),
          yellow(repeat("D", 40)));
    pause("\n  [Enter] ");
    std::vector<int> hit(4, 0);
    double uploaded = 0;
    const int edits = 100000;
    for (int i = 0; i < edits; ++i) {
        double at = rng.uniform(0, 16);
        std::size_t chunk = 0;
        while (at >= size[chunk]) at -= size[chunk++];
        ++hit[chunk];
        uploaded += size[chunk];
    }
    print("\n  {:,} edits at random places:\n", edits);
    for (std::size_t c = 0; c < 4; ++c)
        print("  chunk {}  {:>2.0f} KB   hit by {:>5.1%} of the edits  {}", static_cast<char>('A' + c), size[c],
              static_cast<double>(hit[c]) / edits, bar(hit[c], edits, 50));
    print("\n  Uploaded per edit: {} KB. Every KB \"votes\" for the size of its chunk: (4 + 4 + 4 + 100) / 16 = {}.",
          bold(f("{:.2f}", uploaded / edits)), bold("7"));
    print("  There is only one large chunk, but it is hard to miss.");
}

void a_cache(Random& rng) {
    print("STEP 4: a cache keeps each copy for 5 seconds. One character = a quarter of a second.\n");
    const std::vector<double> asked = {0, 1, 2, 4, 7, 9, 11, 14};
    std::string life(72, ' '), marks(72, ' ');
    double fresh_until = -1;
    for (const double t : asked) {
        const auto at = static_cast<std::size_t>(4 * t);
        const bool hit = t < fresh_until;
        marks[at] = hit ? 'h' : 'M';
        if (!hit) {
            fresh_until = t + 5;
            std::fill_n(life.begin() + static_cast<std::ptrdiff_t>(at), std::min<std::size_t>(20, life.size() - at),
                        '=');
        }
    }
    print("  {}   M = miss, h = hit", marks);
    print("  {}   = a fresh copy is there", green(life));
    print("  0       2       4       6       8       10      12      14      16  seconds\n");
    print("  Two complete cycles from miss to miss: 7 requests, 5 of them are hits: {:.0f}%.", 100 * 5 / 7.0);
    print("  On average a cycle has 1 miss and (rate × time to live) hits. Which share of the requests are");
    print("  hits if one request comes per second and a copy lives for 10 seconds?");
    pause("\n  [Enter] ");
    print("\n  {:>10s} {:>10s} {:>14s} {:>11s} {:>14s}", "rate", "lives for", "per lifetime", "simulated",
          "x / (1 + x)");
    for (const auto& [rate, ttl] : {std::pair{0.5, 5.0}, {1.0, 10.0}, {0.1, 10.0}, {1.0, 100.0}}) {
        const std::vector<double> moments = arrivals(rng, rate, 400000 / rate);
        print("  {:>6g} / s {:>8g} s {:>14g} {:>11.1%} {:>14.1%}  {}", rate, ttl, rate * ttl,
              ttl_cache(moments, ttl).hit_ratio(), ttl_hit_ratio(rate, ttl),
              green(bar(ttl_hit_ratio(rate, ttl), 1, 25)));
    }
    print("\n  Only the number of requests per lifetime matters. Ten caches that share the traffic see a tenth");
    print("  of it each: row 2 becomes row 3.");
}

void walks(Random& rng) {
    print(
        "STEP 5: a value goes up or down by 1, like a coin. Three walks of 8,000 steps, drawn one above the other:\n");
    for (int k = 0; k < 3; ++k) {
        std::vector<double> path;
        int at = 0;
        for (int i = 0; i < 8000; ++i) {
            at += rng.random() < 0.5 ? 1 : -1;
            if (i % 100 == 99) path.push_back(at);
        }
        print("  {}  ends at {:+d}", blue(sparkline(path)), at);
    }
    print("\n  Some of them look like a trend. There is none: every step is a coin.");
    print("  How far from the start is a walk after 100 steps? And after 100 times as many?");
    pause("\n  [Enter] ");
    print("\n  {:>10s} {:>32s} {:>8s}", "steps", "distance (standard deviation)", "√steps");
    for (const int steps : {100, 400, 1600, 10000}) {
        std::vector<double> end;
        for (int k = 0; k < 4000; ++k) {
            int at = 0;
            for (int i = 0; i < steps; i += 32) {  // 32 coins at once: count the ones in 32 random bits
                const int coins = std::min(32, steps - i);
                std::uint64_t bits = rng.getrandbits(coins);
                int up = 0;
                for (; bits; bits &= bits - 1) ++up;
                at += 2 * up - coins;
            }
            end.push_back(at);
        }
        print("  {:>10,} {:>32.1f} {:>8.1f}  {}", steps, std_dev(end), std::sqrt(steps), bar(std_dev(end), 100, 30));
    }
    print("\n  100 times as many steps, only 10 times as far.");
}

void an_alert(Random& rng) {
    print("STEP 6: an alert watches a value that goes up or down by 1. It has just crossed the line and stands");
    print("  1 above it. The alert goes on only when the value is w above the line. Of 1,000 such moments, how");
    print("  many become an alert before the value is back at the line?");
    pause("\n  [Enter] ");
    print("\n  {:>4s} {:>16s} {:>10s}", "w", "simulated", "1,000 / w");
    for (const int w : {1, 2, 3, 5, 10, 20}) {
        const int trials = 40000;
        int alerts = 0;
        for (int k = 0; k < trials; ++k) {
            int at = 1;
            while (at > 0 && at < w) at += rng.random() < 0.5 ? 1 : -1;
            alerts += at == w;
        }
        print("  {:>4d} {:>16.0f} {:>10.0f}  {}", w, 1000.0 * alerts / trials, 1000 * reaches_top(1, w),
              red(bar(reaches_top(1, w), 1, 50)));
    }
    print("\n  With w = 1 every crossing is an alert. With \"on at +10, off at the line\" one in ten is left.");
}

void fast_or_slow(Random& rng) {
    print("STEP 7: 1,000 servers. In each second a fast one becomes slow with probability 0.1, and a slow one");
    print("  becomes fast with probability 0.3. How many are fast after a long time?\n");
    const Table table = {{0.9, 0.1}, {0.3, 0.7}};
    std::vector<double> a = {1, 0}, b = {0, 1};
    int fast = 1000;
    print("  {:>6s} | {:>26s} {:>10s} | {:>26s} {:>10s} | {:>14s}", "", "all start fast: average", "from 750",
          "all start slow: average", "from 750", "one simulation");
    for (int second = 0; second <= 12; ++second) {
        if (second <= 6 || second == 12)
            print("  {:>6d} | {:>26.1f} {:>+10.1f} | {:>26.1f} {:>+10.1f} | {:>14d}", second, 1000 * a[0],
                  1000 * a[0] - 750, 1000 * b[0], 1000 * b[0] - 750, fast);
        if (second == 6) print("  {:>6s} |", "...");
        a = next_shares(a, table);
        b = next_shares(b, table);
        int next = 0;
        for (int i = 0; i < 1000; ++i) next += rng.random() < (i < fast ? 0.9 : 0.3);
        fast = next;
    }
    print("\n  In each second the distance from 750 becomes 0.6 times as large (1 − 0.1 − 0.3), from both sides.");
    print("  The servers forget how they started. (One simulation varies by about ± {:.0f} around the average.)",
          std::sqrt(1000 * 0.75 * 0.25));
    print("  At 750 the flows are equal: 750 × 0.1 = 75 become slow, 250 × 0.3 = 75 become fast.");
}

void dead_keys(Random& rng) {
    print("STEP 8: a store holds 5,000 keys. 5 more of them die per second. The store looks at 200 random keys");
    print("  per second and deletes the dead ones. Do the dead keys pile up?");
    pause("\n  [Enter] ");
    print("\n  {:>7s} | {:>12s} {:>10s} {:>10s} | {:>12s} {:>10s} {:>10s}", "second", "dead keys", "new", "deleted",
          "dead keys", "new", "deleted");
    int low = 0, high = 500;
    const auto one_second = [&](int dead) {
        int deleted = 0;
        for (int look = 0; look < 200; ++look) deleted += rng.below(5000) < dead - deleted;
        return deleted;
    };
    for (int second = 0; second <= 200; ++second) {
        const int from_low = one_second(low), from_high = one_second(high);
        if (second % 25 == 0)
            print("  {:>7d} | {:>12d} {:>10d} {:>10d} | {:>12d} {:>10d} {:>10d}", second, low, 5, from_low, high, 5,
                  from_high);
        low += 5 - from_low;
        high += 5 - from_high;
    }
    print("\n  Both starts end near {}. There 200 looks × 125 / 5,000 = 5 dead keys are found per second,",
          bold("125"));
    print("  as many as die. Flow in equals flow out.");
}

void a_surfer(Random& rng) {
    print("STEP 9: four pages. A links to B and C, B links to C, C links to A, D links to C. A surfer follows a");
    print("  random link of the page (85%) or jumps to a random page (15%). Where is he most of the time?");
    pause("\n  [Enter] ");
    const std::vector<std::vector<int>> links = {{1, 2}, {2}, {0}, {2}};
    const std::vector<double> rule = steady_state(surfer(links));
    std::vector<int> visits(4, 0);
    const int clicks = 200000;
    int page = 3;
    for (int k = 0; k < clicks; ++k) {
        page = rng.random() < 0.85 ? rng.choice(links[static_cast<std::size_t>(page)]) : static_cast<int>(rng.below(4));
        ++visits[static_cast<std::size_t>(page)];
    }
    print("\n  {:>6s} {:>22s} {:>14s}", "page", f("{:,} clicks", clicks), "flow in = out");
    for (std::size_t i = 0; i < 4; ++i)
        print("  {:>6} {:>22.1%} {:>14.1%}  {}", static_cast<char>('A' + i), static_cast<double>(visits[i]) / clicks,
              rule[i], blue(bar(rule[i], 0.4, 40)));
    print("\n  Three pages link to C. Only one links to A, but it is C, and C sends all of its visitors there.");
}

void a_rumour(Random& rng) {
    print("STEP 10: one of 1,000 servers has news. In every round each server that knows it calls one other server");
    print("  at random. How many rounds until all of them know it?");
    pause("\n  [Enter] ");
    print();
    const std::vector<int> count = rumour(rng, 1000);
    for (std::size_t r = 0; r < count.size(); ++r)
        print("  round {:>2d} {:>6,}  {}{}", r, count[r], green(bar(count[r], 1000, 60)),
              count[r] > 985 && count[r] < 1000 ? red(f("  {} left", 1000 - count[r])) : "");
    double rounds = 0;
    for (int k = 0; k < 2000; ++k) rounds += static_cast<double>(rumour(rng, 1000).size() - 1) / 2000;
    print("\n  At first the number doubles: log₂ 1,000 ≈ 10 rounds. At the end each round misses about 37% of the");
    print("  rest: ln 1,000 ≈ 7 rounds. Together 17. Average of 2,000 rumours: {:.1f} rounds.", rounds);
}

void a_tipping_point() {
    print("STEP 11: a server can do 100 calls per second. 70 new calls start per second. An answer that takes more");
    print("  than 0.2 s is too late, and the client calls again, up to 4 times in total. Suppose that x calls");
    print("  arrive per second. How many calls does that create?\n");
    const RetryLoop loop;
    RetryLoop careful;
    careful.budget = 0.1;
    print("  {:>16s} {:>10s} {:>12s}", "calls arriving", "too late", "calls sent");
    for (const double x : {75.0, 85.0, 90.0, 93.0, 94.0, 96.0, 100.0})
        print("  {:>16.0f} {:>10.1%} {:>12.1f}   {}", x, loop.too_late(x), loop.created(x, 70),
              loop.created(x, 70) < x ? green("less than before: the load falls")
                                      : red("more than before: the load grows"));
    print("\n  Now follow the load. A short pause pushes it up. Does it come back?");
    pause("\n  [Enter] ");
    const auto follow = [](const RetryLoop& l, double x) {
        std::string s = f("{:>4.0f}", x);
        for (int k = 0; k < 12; ++k) {
            const double next = l.created(x, 70);
            if (std::abs(next - x) < 0.5) break;
            s += f(" → {:.0f}", x = next);
        }
        return s;
    };
    print("\n  start at  92: {}", green(follow(loop, 92)));
    print("  start at  94: {}", red(follow(loop, 94)));
    const std::vector<double> balance = loop.balances(70);
    print(
        "\n  Three loads create exactly themselves: {:.0f} (good and stable), {:.0f} (the tipping point) and {:.0f} "
        "(stable",
        balance[0], balance[1], balance[2]);
    print("  too, but every answer is too late). With at most one retry per ten new calls only the good one is left:");
    print("\n  start at 200: {}", green(follow(careful, 200)));
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Random events in time: arrivals, cycles, walks, states and loops, step by step.");
    const i64 seed = args.integer("--seed", 1, "another seed gives other random numbers");
    args.done();
    Random rng(seed);
    which_row_is_random(rng);
    next_step();
    a_value_expires(rng);
    next_step();
    a_random_byte(rng);
    next_step();
    a_cache(rng);
    next_step();
    walks(rng);
    next_step();
    an_alert(rng);
    next_step();
    fast_or_slow(rng);
    next_step();
    dead_keys(rng);
    next_step();
    a_surfer(rng);
    next_step();
    a_rumour(rng);
    next_step();
    a_tipping_point();
    print("\nNow read \"Feedback, growth and epidemics\" in stochastic/README.md again and explain it to someone.");
}
