/// Checks every formula and every number of sequences_sums/README.md: with the plain loop that a shortcut
/// replaces, by listing all cases, or by simulation. If the text says it, this program computes it.
#include <cmath>
#include <functional>
#include <numeric>

#include "common/check.hpp"
#include "common/stats.hpp"
#include "sequences_sums/sums.hpp"

using namespace lab;
using namespace sequences_sums;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool same(const List& a, const List& b, double tolerance = 1e-9) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (!near(a[i], b[i], tolerance)) return false;
    return true;
}
double sum_of(const List& v) { return std::accumulate(v.begin(), v.end(), 0.0); }

/// 100 clients call together, `accepted` per round get in, the rest comes back. Returns the calls per round.
List herd(int clients, int accepted) {
    List rounds;
    for (; clients > 0; clients -= accepted) rounds.push_back(clients);
    return rounds;
}

/// The same herd with random waits: before try number k + 2 a client waits between 0 and 2^k slots.
int herd_with_jitter(Random& rng) {
    std::vector<std::vector<int>> slot(
        1 << 14);  // slot[t]: how often each client that calls at time t has failed so far
    slot[0].assign(100, 0);
    int calls = 0;
    for (std::size_t t = 0; t < slot.size(); ++t) {
        rng.shuffle(slot[t]);
        for (std::size_t i = 0; i < slot[t].size(); ++i) {
            ++calls;
            if (i < 5) continue;  // the server completes five calls per slot
            const double wait = rng.uniform(0, std::min(1000.0, std::pow(2, slot[t][i] + 1)));
            slot[std::min(slot.size() - 1, t + 1 + static_cast<std::size_t>(wait))].push_back(slot[t][i] + 1);
        }
    }
    return calls;
}

/// Rounds of the loop in Lamping and Veach's jump consistent hash.
int jump_rounds(u64 key, i64 buckets) {
    int rounds = 0;
    for (i64 b = 0, j = 0; j < buckets; ++rounds) {
        b = j;
        key = key * 2862933555777941757ULL + 1;
        j = static_cast<i64>(static_cast<double>(b + 1) * (2147483648.0 / static_cast<double>((key >> 33) + 1)));
    }
    return rounds;
}

/// H_n for a huge n: ln n + 0.577... + 1/(2n) - 1/(12n^2), accurate to about 1/(120 n^4).
double harmonic_far(double n) { return std::log(n) + EULER + 1 / (2 * n) - 1 / (12 * n * n); }

}  // namespace

int main() {
    Checks checks("Sequences and sums");
    Random rng(1);
    Generator gen(1);

    checks.section("1. Adding 1 + 2 + ... + n");
    const List pages = {20, 40, 60, 80, 100};
    bool columns = true;
    for (std::size_t i = 0; i < 5; ++i) columns &= pages[i] + pages[4 - i] == 120;
    checks.report("100 rows in 5 pages: every column 120, 300 rows read",
                  columns && sum_of(pages) == 300 && arithmetic_sum(20, 100, 5) == 300 && 300 == 20 * 15);
    double read = 0;
    for (int page = 1; page <= 500; ++page) read += 20.0 * page;
    checks.report("10,000 rows in 500 pages: 2,505,000 rows read, 250 times the table",
                  read == 2505000 && arithmetic_sum(20, 10000, 500) == read && near(read / 10000, 250.5) &&
                      near(10000.0 * 10000 / 40 / read, 1, 0.01));
    bool loops = true, any = true;
    for (int n = 1; n <= 300; ++n) {
        i64 inner = 0, up = 0;
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < i; ++j) ++inner;
        for (int i = 1; i <= n; ++i) up += i;
        loops &=
            inner == static_cast<i64>(n) * (n - 1) / 2 && up == static_cast<i64>(n) * (n + 1) / 2 && up - inner == n;
        const double first = rng.uniform(-50, 50), step = rng.uniform(-3, 3);
        double s = 0;
        for (int i = 0; i < n; ++i) s += first + i * step;
        any &= near(arithmetic_sum(first, first + (n - 1) * step, n), s, 1e-7);
    }
    checks.report("n(n + 1)/2 and n(n - 1)/2 for the two loops, n = 1 to 300", loops);
    checks.report("n times the average of first and last, for 300 random starts and steps", any);
    checks.report("10, 20 and 40 steps: 55, 210, 820, that is 3.8 and 3.9 times as much",
                  arithmetic_sum(1, 10, 10) == 55 && arithmetic_sum(1, 20, 20) == 210 &&
                      arithmetic_sum(1, 40, 40) == 820 && near(210 / 55.0, 3.8, 0.05) && near(820 / 210.0, 3.9, 0.05));
    checks.report("ten times the steps, about a hundred times the work",
                  near(1000 * 999 / 2.0 / (100 * 99 / 2.0), 100, 1));
    double ramp = 0;
    for (int i = 0; i < 100000; ++i) ramp += 66 * (i + 0.5) / 100000 / 100000;
    checks.report("averages of a ramp: 5.5 records, 16.5 characters, 33 TB",
                  near(arithmetic_sum(1, 10, 10) / 10, 5.5) && near(arithmetic_sum(1, 32, 32) / 32, 16.5) &&
                      near(ramp, 33, 1e-6));
    List hits(16, 0.0);
    for (int i = 0; i < 5000; ++i) ++hits[static_cast<std::size_t>(rng.below(16))];
    checks.report("16 partial counters add up to the total", sum_of(hits) == 5000);
    const List rounds = herd(100, 5);
    checks.report("100 clients, 5 per round: 20 rounds and 1,050 calls",
                  rounds.size() == 20 && sum_of(rounds) == 1050 && arithmetic_sum(100, 5, 20) == 1050);
    double jittered = 0;
    for (int run = 0; run < 200; ++run) jittered += herd_with_jitter(rng) / 200.0;
    checks.report("with random delays only about 400 calls", jittered > 330 && jittered < 480,
                  f("{:.0f} on average", jittered));

    checks.section("2. Geometric sums");
    const List calls = {1000, 200, 40, 8};
    checks.report("1000 + 200 + 40 + 8 = 1248, by hand and by (1000 - 1.6) / 0.8",
                  sum_of(calls) == 1248 && near(geometric_sum(1000, 0.2, 4), 1248) && near((1000 - 1.6) / 0.8, 1248) &&
                      near((1 - 0.0016) / 0.8, 1.248));
    bool finite = true, endless = true, share = true;
    for (int run = 0; run < 400; ++run) {
        const double first = rng.uniform(-5, 5), r = rng.uniform(-2, 2);
        const int n = static_cast<int>(rng.randint(1, 25));
        double s = 0, term = first;
        for (int k = 0; k < n; ++k) {
            s += term;
            term *= r;
        }
        finite &= near(geometric_sum(first, r, n), s, 1e-6 * std::max(1.0, std::abs(s))) &&
                  near((first - term) / (1 - r), s, 1e-6 * std::max(1.0, std::abs(s)));
        const double q = rng.uniform(-0.95, 0.95);
        double far = 0, t = 1;
        for (int k = 0; k < 2000; ++k) {
            far += t;
            t *= q;
        }
        endless &= near(endless_sum(1, q), far, 1e-9);
        share &= near((endless_sum(1, q) - geometric_sum(1, q, n)) / endless_sum(1, q), std::pow(q, n), 1e-9);
    }
    checks.report("(first - first missing) / (1 - ratio) equals the loop: 400 random lists, ratios -2 to 2", finite);
    checks.report("1 / (1 - ratio) equals 2,000 terms added one by one, ratios -0.95 to 0.95", endless);
    checks.report("the share that is missing after n terms is exactly r^n", share);
    checks.report("ratio 1: n equal terms", geometric_sum(1, 1, 7) == 7);
    checks.report("clients that never give up: 1000 / 0.8 = 1250, 25% more", near(endless_sum(1000, 0.2), 1250));
    double waits = 0;
    for (int m = 1; m <= 256; m *= 2) waits += m;
    checks.report("1 + 2 + ... + 256 = 511 minutes, about 8.5 hours",
                  waits == 511 && near(geometric_sum(1, 2, 9), 511) && near(511 / 60.0, 8.5, 0.02));
    bool bernoulli = true;
    for (int n = 1; n <= 60; ++n) bernoulli &= std::pow(5, n) >= 1 + 4 * n && std::pow(0.2, n) <= 1.0 / (1 + 4 * n);
    checks.report("5^n >= 1 + 4n, so 0.2^n falls below every number", bernoulli);
    checks.report("ratio 0.9: 35% missing after 10 terms, 1% after 44",
                  near(std::pow(0.9, 10), 0.35, 0.002) && std::pow(0.9, 44) < 0.01 && std::pow(0.9, 43) > 0.01);
    checks.report("the table: 1.01, 2 and 10 calls; 1.11 levels; 3.36 tokens; 10 for momentum",
                  near(endless_sum(1, 0.01), 1.01, 2e-4) && near(endless_sum(1, 0.5), 2) &&
                      near(endless_sum(1, 0.9), 10) && near(endless_sum(1, 0.1), 1.111, 2e-4) &&
                      near(geometric_sum(1, 0.8, 5), 3.36, 2e-3));
    double tries = 0, tokens = 0;
    for (int run = 0; run < 200000; ++run) {
        do ++tries;
        while (rng.random() < 0.2);
        int right = 0;
        while (right < 4 && rng.random() < 0.8) ++right;
        tokens += right + 1;
    }
    checks.report("simulated: 1.25 calls per request, 3.36 tokens per pass",
                  near(tries / 200000, 1.25, 0.01) && near(tokens / 200000, 3.3616, 0.02),
                  f("{:.3f} and {:.3f}", tries / 200000, tokens / 200000));
    const double gamma =
        1.01 /
        0.99;  // the edges of a histogram with 1% error: the middle answer 2/(gamma + 1) is equally wrong at both edges
    double steepest = 0;
    for (double z = -9; z <= 9; z += 0.001)
        steepest = std::max(steepest, 1 / (1 + std::exp(-z)) * (1 - 1 / (1 + std::exp(-z))));
    checks.report(
        "only the list: sigmoid slopes are at most 0.25; buckets 2% apart give an error of 1%",
        near(steepest, 0.25, 1e-7) && near(gamma, 1.02, 3e-4) && near((gamma - 1) / (gamma + 1), 0.01, 1e-12));
    checks.report("levels: 31 next to 32, and 90% in the last level at a factor of 10",
                  1 + 2 + 4 + 8 + 16 == 31 && near(1 / endless_sum(1, 0.1), 0.9) && near(1000 / 1111.0, 0.9, 1e-3));
    bool average = true;
    double m = 0;  // an exponential average of a signal that is always 1, started at 0
    for (int n = 1; n <= 60; ++n) {
        m = 0.9 * m + 0.1;
        average &= near(m, 1 - std::pow(0.9, n)) && near(0.1 * geometric_sum(1, 0.9, n), m);
    }
    checks.report("weights of an exponential average: 1 - 0.9^n after n steps, 1 in the end",
                  average && near(0.1 * endless_sum(1, 0.9), 1));
    bool staircase = true;
    for (const double r : {0.1, 0.5, 0.8, 0.95}) {
        double s = 0;
        for (int k = 1; k < 3000; ++k) s += k * std::pow(r, k);
        staircase &= near(s, r / ((1 - r) * (1 - r)), 1e-7);
    }
    checks.report("r + 2r^2 + 3r^3 + ... = r / (1 - r)^2", staircase);
    bool generating = true;
    for (const double z : {0.0, 0.3, 0.98, 1.0, 1.4}) {
        double s = 0;
        for (int k = 0; k <= 12; ++k) s += choose(12, k) * std::pow(0.3, k) * std::pow(0.7, 12 - k) * std::pow(z, k);
        generating &= near(s, std::pow(0.7 + 0.3 * z, 12), 1e-12);
    }
    double without = 0;
    for (int run = 0; run < 40000; ++run) {  // 12 people, online with 30%, on one of 5 servers: is server 0 left out?
        bool hit = false;
        for (int person = 0; person < 12; ++person) hit |= rng.random() < 0.3 && rng.below(5) == 0;
        without += !hit;
    }
    checks.report("generating function of 12 people online with 30%, and the servers without a copy",
                  generating && near(without / 40000, std::pow(1 - 0.3 / 5, 12), 0.012),
                  f("{:.3f} vs {:.3f}", without / 40000, std::pow(1 - 0.3 / 5, 12)));
    double sigma = 0.5, power = 0.5, factor = 0.5;
    int terms = 1;
    while (true) {
        power *= power;
        factor *= 2;
        if (sigma + factor * power == sigma) break;
        sigma += factor * power;
        ++terms;
    }
    checks.report("x + x^2 + 2x^4 + 4x^8 + ... for x = 0.5: nothing changes after 6 terms",
                  terms == 6 && near(sigma, 0.5 + 0.25 + 0.125 + 0.015625, 2e-4), f("{:.6f}", sigma));
    checks.report("ratio 2: the formula says -1", near(1 / (1 - 2.0), -1) && std::isinf(endless_sum(1, 2)));
    double above = 0;
    for (double level = 10000000; level > 1;) {
        level = std::ceil(level / 500);
        above += level;
    }
    checks.report("your turn: 1.75 calls; 20,000 + 40 + 1 pages, formula 20,040, 0.2% of the leaves, about 320 MB",
                  near(geometric_sum(1, 0.5, 3), 1.75) && above == 20041 &&
                      near(endless_sum(20000, 1 / 500.0), 20040, 0.1) && near(above / 1e7, 0.002, 1e-5) &&
                      near(above * 16 / 1000, 320, 1));

    checks.section("3. Harmonic sums");
    checks.report("four products: 25/12, shares 48% and 72%",
                  near(harmonic(4), 25 / 12.0) && near(1 / harmonic(4), 0.48) && near(harmonic(2) / harmonic(4), 0.72));
    bool table = near(harmonic(4), 2.083, 5e-4) && near(harmonic(10), 2.929, 5e-4) &&
                 near(harmonic(100), 5.187, 5e-4) && near(harmonic(1000), 7.485, 6e-4) &&
                 near(harmonic(100000), 12.090, 5e-4) && near(harmonic_far(1e9), 21.300, 6e-4);
    for (const auto& [n, shown] :
         {std::pair<double, double>{4, 1.963}, {10, 2.880}, {100, 5.182}, {1000, 7.485}, {1e5, 12.090}, {1e9, 21.300}})
        table &= near(std::log(n) + 0.577, shown, 5e-4);
    checks.report("the table of H_n and ln n + 0.577", table && near(harmonic_far(1000000), harmonic(1000000), 1e-11));
    checks.report("1% of the products answer 62% of the views", near(harmonic(1000) / harmonic(100000), 0.62, 0.001),
                  f("{:.4f}", harmonic(1000) / harmonic(100000)));
    checks.report("ten times the terms add 2.3, which is 19 points",
                  near(harmonic(100000) - harmonic(10000), std::log(10), 1e-4) &&
                      near(std::log(10) / harmonic(100000), 0.19, 0.001));
    bool blocks = true;
    for (i64 n = 1; n <= 1 << 18; n *= 2) {
        const double block = harmonic(2 * n) - harmonic(n);
        blocks &= block >= 0.5 - 1e-12 && block < 1 && (n < 16 || near(block, 0.69, 0.02));
    }
    checks.report("every doubling adds between 1/2 and 1: 0.50, 0.58, 0.63, later about ln 2 = 0.69",
                  blocks && near(harmonic(2) - 1, 0.50, 1e-9) && near(harmonic(4) - harmonic(2), 0.58, 0.005) &&
                      near(harmonic(8) - harmonic(4), 0.63, 0.005) && near(std::log(2), 0.69, 0.005));
    double corners = 0;
    bool fit = true;
    for (int k = 1; k <= 2000000; ++k) {
        const double corner = 1.0 / k - std::log1p(1.0 / k);
        corners += corner;
        fit &= corner > 0 && corner < 1.0 / k - 1.0 / (k + 1);
    }
    checks.report("the orange corners fit into their heights and add up to 0.5772",
                  fit && near(corners, 0.5772, 5e-5) && near(corners, EULER, 1e-6), f("{:.6f}", corners));
    double jumps = 0, moves = 0;
    for (int run = 0; run < 20000; ++run) {
        jumps += jump_rounds(gen.next_u64(), 1000) / 20000.0;
        for (int k = 1; k <= 1000; ++k) moves += (rng.random() * k < 1) / 20000.0;
    }
    checks.report(
        "jump hash: 7.5 rounds for 1,000 buckets, and so do moves with chance 1/k",
        near(jumps, harmonic(1000), 0.07) && near(moves, harmonic(1000), 0.07) && near(harmonic(1000), 7.5, 0.02),
        f("{:.2f} and {:.2f}", jumps, moves));
    double longest = 0, dead = 0;
    for (int run = 0; run < 100000; ++run) {
        List at;
        for (int i = 0; i < 10; ++i) at.push_back(rng.random());
        std::sort(at.begin(), at.end());
        double arc = 1 - at.back() + at.front();
        for (std::size_t i = 1; i < 10; ++i) arc = std::max(arc, at[i] - at[i - 1]);
        longest += arc * 10 / 100000;
        dead += std::max({rng.expovariate(1 / 50.0), rng.expovariate(1 / 50.0), rng.expovariate(1 / 50.0)}) / 100000;
    }
    checks.report("longest arc of 10 servers: 2.93 times the average",
                  near(longest, harmonic(10), 0.02) && near(harmonic(10), 2.93, 0.005), f("{:.3f}", longest));
    checks.report("three disks: 50/3 + 50/2 + 50 = 91.7 years",
                  near(50 / 3.0 + 25 + 50, 91.7, 0.05) && near(50 * harmonic(3), 91.7, 0.05) && near(dead, 91.7, 1),
                  f("{:.1f} simulated", dead));
    double previous = 0;
    for (int row = 2; row <= 10; ++row) previous += 1.0 / row / 9;
    checks.report("equal attention: 21% for the previous character",
                  near(previous, (harmonic(10) - 1) / 9) && near(previous, 0.21, 0.005));
    bool ratios = true;
    for (const double alpha : {0.8, 1.0, 1.2}) {
        const double block = harmonic(200000, alpha) - harmonic(100000, alpha),
                     next = harmonic(400000, alpha) - harmonic(200000, alpha);
        ratios &= near(next / block, std::pow(2, 1 - alpha), 1e-4);
    }
    checks.report("the ratio of the blocks is 2^(1 - alpha): 1.15, 1 and 0.87",
                  ratios && near(std::pow(2, 0.2), 1.15, 0.002) && near(std::pow(2, -0.2), 0.87, 0.001));
    const double above_one = harmonic(1000000, 1.2) + 5 * std::pow(1e6, -0.2);  // the tail lies below its area
    checks.report("alpha = 1.2: the sum never passes 5.6, so 1,000 products always answer 77%",
                  above_one < 5.6 && above_one > 5.59 && harmonic(1000, 1.2) / above_one > 0.77,
                  f("limit {:.4f}, share {:.4f}", above_one, harmonic(1000, 1.2) / above_one));
    checks.report("alpha = 1: 62% among 10^5 and 35% among 10^9",
                  near(harmonic(1000) / harmonic_far(1e9), 0.35, 0.002));
    const auto power_law = [](double n) { return std::pow(n, 0.2) / 0.2; };
    checks.report(
        "alpha = 0.8: grows like n^0.2 / 0.2; 34% among 10^5, 5% among 10^9",
        near((harmonic(1000000, 0.8) - harmonic(100000, 0.8)) / (power_law(1e6) - power_law(1e5)), 1, 1e-4) &&
            near(harmonic(1000, 0.8) / harmonic(100000, 0.8), 0.34, 0.002) &&
            near(harmonic(1000, 0.8) / (harmonic(1000000, 0.8) + power_law(1e9) - power_law(1e6)), 0.05, 0.001));
    checks.report(
        "H_n passes 10 after 12,367 terms and 20 after 272 million",
        harmonic(12367) > 10 && harmonic(12366) < 10 && harmonic_far(272400600) > 20 && harmonic_far(272400599) < 20);
    checks.report("your turn: 19.0, so the best post gets 5%", near(harmonic_shortcut(1e8), 19.0, 0.01) &&
                                                                   near(std::log(1e8), 18.4, 0.03) &&
                                                                   near(1 / harmonic_shortcut(1e8), 0.05, 0.004));

    checks.section("4. Recurrences and fixed points");
    const auto cell = [](double x) { return 0.9 * x + 0.2; };
    const List low = iterate(0, 1000, cell), high = iterate(5, 1000, cell);
    checks.report("0.2, 0.38, 0.542; 1.30 after 10 steps, 1.99 after 50, never above 2",
                  near(low[1], 0.2) && near(low[2], 0.38) && near(low[3], 0.542) && near(low[10], 1.30, 0.005) &&
                      near(low[50], 1.99, 0.005) && largest_so_far(low).back() <= 2 + 1e-12 && near(low[1000], 2));
    checks.report("from 5: 4.7, 4.43, 4.187, and also to 2",
                  near(high[1], 4.7) && near(high[2], 4.43) && near(high[3], 4.187) && near(high[1000], 2));
    checks.report("the distance after 10 steps: -2 · 0.9^10 = -0.70",
                  near(-2 * std::pow(0.9, 10), -0.70, 0.005) && near(low[10] - 2, -2 * std::pow(0.9, 10)));
    bool law = true, unrolled = true;
    for (int run = 0; run < 300; ++run) {
        const double a = rng.uniform(-1.5, 1.5), b = rng.uniform(-3, 3), x0 = rng.uniform(-9, 9), star = b / (1 - a);
        const List x = iterate(x0, 12, [&](double v) { return a * v + b; });
        for (int t = 0; t <= 12; ++t)
            law &= near(x[static_cast<std::size_t>(t)] - star, std::pow(a, t) * (x0 - star),
                        1e-7 * (1 + std::abs(star) * 100));
        unrolled &= near(x[3], a * a * a * x0 + b * (1 + a + a * a), 1e-9);
    }
    checks.report("x_t - x* = a^t (x_0 - x*) for 300 random rules, and the unrolled x_3", law && unrolled);
    const List side = iterate(1, 60, [](double x) { return -0.8 * x + 0.2; }),
               away = iterate(1, 20, [](double x) { return 1.1 * x + 0.2; }),
               line = iterate(1, 20, [](double x) { return x + 0.2; });
    checks.report("a loop that starts at the fixed point stays there, also with the factor 1.5",
                  iterate(-0.5, 20, [](double x) { return 1.5 * x + 0.25; }).back() == -0.5 &&
                      iterate(8, 3, [](double) { return 0.2; })[1] == 0.2);
    checks.report("the four cases: jump around and settle, grow by b, run away",
                  near(side.back(), 0.2 / 1.8, 1e-5) && (side[1] - 0.2 / 1.8) * (side[2] - 0.2 / 1.8) < 0 &&
                      near(line.back(), 5) && away.back() > 18);
    checks.report("retries as a recurrence settle at 1250",
                  near(iterate(0, 60, [](double x) { return 1000 + 0.2 * x; }).back(), 1250));
    const List events = {100, -80, 50};
    List balance = running_total(events);
    const auto apply = [](double s, double e) { return s + e; };
    checks.report("a fold: 100, 20, 70, and std::accumulate gives the same",
                  same(balance, {0, 100, 20, 70}) && std::accumulate(events.begin(), events.end(), 0.0, apply) == 70 &&
                      apply(apply(apply(0, 100), -80), 50) == 70);
    List log;
    for (int i = 0; i < 5000; ++i) log.push_back(static_cast<double>(rng.randint(-100, 100)));
    const auto rule = [](double s, double e) { return std::fmod(3 * s + e, 1009); };  // here the order matters
    const double full = std::accumulate(log.begin(), log.end(), 0.0, rule),
                 snapshot = std::accumulate(log.begin(), log.begin() + 4990, 0.0, rule);
    checks.report("snapshot after event 4,990 plus the last ten events = full replay",
                  std::accumulate(log.begin() + 4990, log.end(), snapshot, rule) == full &&
                      std::accumulate(log.rbegin(), log.rend(), 0.0, rule) != full);
    bool erlang = true;
    for (const double a : {0.5, 3.0, 10.0}) {
        double b = 1, weight = 1, all = 1;
        for (int k = 1; k <= 20; ++k) {
            b = a * b / (k + a * b);
            weight *= a / k;
            all += weight;
            erlang &= near(b, weight / all, 1e-12);
        }
    }
    checks.report("Erlang's recurrence equals the formula with factorials, 1 to 20 operators", erlang);
    const List budget = iterate(1000, 5, [](double c) { return 1.1 * c + 10; });
    checks.report("retry budget: 1110, 1231, 1364, 1511, 1672; fixed point -100",
                  same(budget, {1000, 1110, 1231, 1364.1, 1510.51, 1671.561}, 1e-6) && near(1.1 * -100 + 10, -100) &&
                      near(10 / (1 - 1.1), -100));
    const List sessions = iterate(0, 200, [](double x) { return 0.8 * x + 500; });
    checks.report("your turn: 500, 900, 1220, in the long run 2500; distance -1280",
                  near(sessions[1], 500) && near(sessions[2], 900) && near(sessions[3], 1220) &&
                      near(sessions.back(), 2500, 1e-6) && near(-2500 * 0.8 * 0.8 * 0.8, -1280));

    checks.section("5. Differences and running totals");
    const List counter = {100, 130, 170, 20, 50};
    checks.report("the counter with a restart: +30 +40 -150 +30, so 120 requests, not -50",
                  same(differences(counter), {30, 40, -150, 30}) && increase(counter) == 120 &&
                      counter.back() - counter.front() == -50);
    checks.report(
        "a restart nobody saw: 100, restart, 170 new requests look like +70; with a reading at 40 they are 170",
        increase({100, 170}) == 70 && increase({100, 40, 170}) == 170);
    double truth = 0, value = 0, crashes = 0;
    List samples = {0};
    for (int second = 1; second <= 7200; ++second) {  // two hours at 100 requests per second, three restarts
        const double now = static_cast<double>(gen.poisson(100));
        truth += now;
        value += now;
        if (second == 1507 || second == 3911 || second == 5503) {
            value = 0;
            ++crashes;
        }
        if (second % 15 == 0) samples.push_back(value);
    }
    checks.report("a simulated server with three restarts: differences find more than 99%",
                  crashes == 3 && increase(samples) <= truth && increase(samples) > 0.99 * truth &&
                      samples.back() - samples.front() < 0.5 * truth,
                  f("{:.2f}% vs {:.0f}% for last minus first", increase(samples) / truth * 100,
                    (samples.back() - samples.front()) / truth * 100));
    const List x = {3, 1, 4, 1, 5, 9, 2, 6}, p = running_total(x);
    checks.report("the running total 0, 3, 4, 8, 9, 14, 23, 25, 31; minutes 4 to 6: 23 - 8 = 15",
                  same(p, {0, 3, 4, 8, 9, 14, 23, 25, 31}) && p[6] - p[3] == 15 && 1 + 5 + 9 == 15);
    bool windows = true, undo = true, telescope = true, moving = true;
    for (int run = 0; run < 60; ++run) {
        List v;
        for (int i = 0; i < 40; ++i) v.push_back(static_cast<double>(rng.randint(-20, 20)));
        const List total = running_total(v);
        for (std::size_t a = 0; a < 40; ++a)
            for (std::size_t b = a; b <= 40; ++b)
                windows &= std::accumulate(v.begin() + static_cast<std::ptrdiff_t>(a),
                                           v.begin() + static_cast<std::ptrdiff_t>(b), 0.0) == total[b] - total[a];
        undo &= differences(total) == v;
        telescope &= sum_of(differences(v)) == v.back() - v.front();
        List partial(40), back(40);
        std::partial_sum(v.begin(), v.end(), partial.begin());
        std::adjacent_difference(partial.begin(), partial.end(), back.begin());
        undo &= back == v && partial == List(total.begin() + 1, total.end());
        for (const std::size_t w : {std::size_t{1}, std::size_t{5}, std::size_t{12}}) {
            const List s = moving_sum(v, w);
            for (std::size_t i = 0; i < 40; ++i) moving &= s[i] == total[i + 1] - total[i + 1 > w ? i + 1 - w : 0];
        }
    }
    checks.report("any window is one subtraction: all 820 windows of 60 random lists", windows);
    checks.report("differences and running total undo each other, also std::partial_sum", undo);
    checks.report("telescoping: 30 + 40 + 20 = 190 - 100, and for 60 random lists",
                  telescope && sum_of(differences({100, 130, 170, 190})) == 90);
    checks.report("moving sums equal the sum of the last w values", moving);
    checks.report("a month has 43,200 minutes; 2 minutes in steps of 10 s are 12 buckets",
                  30 * 24 * 60 == 43200 && 120 / 10 == 12);
    List bad(70, 0.0);
    bad[10] = 30;
    const List month = moving_sum(bad, 28);
    checks.report("one bad day counts for exactly 28 days",
                  std::count(month.begin(), month.end(), 30.0) == 28 && month[37] == 30 && month[38] == 0);
    checks.report("times 100, 110, 120, 131: differences 10, 10, 11, second differences 0, 1",
                  same(differences({100, 110, 120, 131}), {10, 10, 11}) &&
                      same(differences(differences({100, 110, 120, 131})), {0, 1}) &&
                      same(differences(differences({5, 8, 11, 14, 17})), {0, 0, 0}));
    checks.report("tokens 20 + 100 - 60 = 60; the cursor goes to 120 and to 115",
                  20 + 100 - 60 == 60 && 118 + 2 == 120 && 120 - 5 == 115);
    std::vector<int> feed(100);
    std::iota(feed.begin(), feed.end(), 0);
    std::vector<int> changed = feed;
    changed.insert(changed.begin() + 3, {-1, -2, -3});  // 3 rows come in before the page ...
    changed.erase(changed.begin() + 8);                 // ... and one goes out
    checks.report("a page at offset 20 moves by 3 - 1 = 2 rows: two rows are seen twice",
                  changed[20] == feed[18] && changed[21] == feed[19] && changed[22] == feed[20]);
    std::string file = rng.randbytes(4096), moved = "x" + file;
    int kept = 0;
    for (std::size_t at = 0; at < 4096; at += 256) kept += file.substr(at, 256) == moved.substr(at, 256);
    checks.report("one byte at the start changes every block of a file", kept == 0);
    const List a = {100, 130, 20}, b = {500, 560, 640}, both = {600, 690, 660};
    checks.report("servers first, then the sum: 50 + 140 = 190, but the added counters give 750",
                  increase(a) == 50 && increase(b) == 140 && increase(both) == 750 && a[1] + b[1] == both[1] &&
                      a[2] + b[2] == both[2]);
    const List orders = running_total({4, 7, 2, 9, 5});
    checks.report("your turn: 0, 4, 11, 13, 22, 27; hours 2 to 4 have 18 orders",
                  same(orders, {0, 4, 11, 13, 22, 27}) && orders[4] - orders[1] == 18 && orders[4] - orders[2] == 11);

    checks.section("6. Monotone sequences and limits");
    checks.report("versions 1, 3, 2, 4, 3: largest so far 1, 3, 3, 4, 4",
                  same(largest_so_far({1, 3, 2, 4, 3}), {1, 3, 3, 4, 4}));
    List message = {1, 2, 3, 3, 4};
    bool newest = true;
    int orders_tried = 0;
    do {
        double held = 0, stored = 0;
        for (const double v : message)
            if (v > held) {
                held = v;
                stored = v;
            }
        newest &= stored == 4;
        ++orders_tried;
    } while (std::next_permutation(message.begin(), message.end()));
    checks.report("in every order of arrival the cache ends with version 4", newest && orders_tried == 60,
                  f("{} orders", orders_tried));
    checks.report("after 57 comes 60: two are missing; 60 - 52 = 8 unread", 60 - 57 - 1 == 2 && 60 - 52 == 8);
    const List clicks = {2, 5, 4, 9, 7, 3, 12, 10};
    List mark = largest_so_far(clicks);
    for (double& w : mark) w -= 3;
    checks.report("watermarks -1, 2, 2, 6, 6, 6, 9, 9: the window to 5 closes at the click from 9",
                  same(mark, {-1, 2, 2, 6, 6, 6, 9, 9}) && mark[2] < 5 && mark[3] >= 5 && clicks[5] < mark[4]);
    bool rises = true, promise = true;
    for (int run = 0; run < 200; ++run) {
        List one, two;
        for (int i = 0; i < 50; ++i) {
            one.push_back(i + rng.uniform(0, 4));
            two.push_back(i + rng.uniform(0, 4));
        }
        const List top = largest_so_far(one), other = largest_so_far(two);
        rises &= descents(top) == 0;
        for (std::size_t i = 0; i + 1 < 50; ++i)
            for (std::size_t j = i + 1; j < 50; ++j)
                promise &= std::min(one[j], two[j]) >= std::min(top[i], other[i]) - 4;
    }
    checks.report("a running maximum never goes down; the smaller watermark is safe for both inputs", rises && promise);
    checks.report("the versions 1, 3, 2, 4, 3 have two descents, a monotone list has none",
                  descents({1, 3, 2, 4, 3}) == 2 && descents({1, 3, 3, 4, 4}) == 0);
    const auto ring = [](double w) { return 2 * (w - 1) / w; };
    bool band = true;
    for (int w = 2; w <= 5000; ++w) band &= near(2 - ring(w), 2.0 / w) && (w > 20) == (2 - ring(w) < 0.1 - 1e-12);
    checks.report("2(W - 1)/W: 1, 1.5, 1.75, 1.98; closer than 0.1 for every W above 20",
                  ring(2) == 1 && ring(4) == 1.5 && ring(8) == 1.75 && near(ring(128), 1.98, 0.005) && band);
    const auto speed = [](double n) { return n / (1 + 0.05 * (n - 1)); };
    checks.report(
        "5% shared work: a million servers stay below 20 times",
        speed(1e6) < 20 && speed(1e6) > 19.99 && near(1 / 0.05, 20) && near(speed(1000), 1 / (0.001 + 0.05 * 0.999)));
    checks.report("e^(-x) goes to 0",
                  std::exp(-50.0) < 1e-21 && std::exp(-std::numeric_limits<double>::infinity()) == 0);
    bool freeze = true;
    for (int digits = 0; digits <= 6; ++digits) {  // the first digits of 2 - 1/2^n never go down and end at 1.99...9
        i64 before = 0;
        const i64 unit = std::llround(std::pow(10, digits));
        for (int n = 0; n <= 40; ++n) {
            const i64 shown = (unit * ((i64{2} << n) - 1)) >> n;
            freeze &= shown >= before;
            before = shown;
        }
        freeze &= before == 2 * unit - 1;
    }
    for (int n = 0; n <= 40; ++n) {  // three frozen digits: at most 0.001 away from the limit
        const double term = 2 - std::pow(0.5, n);
        if (std::floor(term * 1000) == 1999) freeze &= 2 - term <= 0.001;
    }
    checks.report("the digits of 1, 1.5, 1.75, ... freeze one after the other at 1.999999", freeze);
    const List late = {10, 14, 12, 19, 16, 23};
    List wm = largest_so_far(late);
    checks.report("your turn: newest 10, 14, 14, 19, 19, 23; two descents; closes after the event of second 23",
                  same(wm, {10, 14, 14, 19, 19, 23}) && descents(late) == 2 && wm[4] - 5 == 14 && wm[5] - 5 == 18);

    checks.section("7. Mixed practice and interview check");
    checks.report("eleven waits: 2047 s, about 34 minutes",
                  near(geometric_sum(1, 2, 11), 2047) && std::pow(2, 10) == 1024 && near(2047 / 60.0, 34, 0.2));
    checks.report("20 prompts: 5250 tokens on average, 105,000 together, 10,000 new ones",
                  arithmetic_sum(500, 10000, 20) == 105000 && 105000 / 20 == 5250 && 20 * 500 == 10000);
    const List minute = {900, 960, 40, 100, 30, 90};
    checks.report("the counter 900, 960, 40, 100, 30, 90: 250 requests, 2 restarts, not -810",
                  increase(minute) == 250 && descents(minute) == 2 && minute.back() - minute.front() == -810);
    checks.report("gradient descent: 1, -0.5, 0.25, -0.125 and 1, -1.1, 1.21, -1.331",
                  same(iterate(1, 3, [](double w) { return w - 0.15 * 10 * w; }), {1, -0.5, 0.25, -0.125}) &&
                      same(iterate(1, 3, [](double w) { return w - 0.21 * 10 * w; }), {1, -1.1, 1.21, -1.331}));
    double capped = 0;
    for (int k = 0; k < 10; ++k) capped += std::min(60.0, std::pow(2, k));
    checks.report("ten waits with a limit of 60 s: 63 + 240 = 303 s", capped == 303 && geometric_sum(1, 2, 6) == 63);
    checks.report("levels with a factor of 4: 1.33 times, 75% in the last one",
                  near(endless_sum(1, 0.25), 4 / 3.0) && near(1 / endless_sum(1, 0.25), 0.75));
    checks.report("0.9^n = 0.01 at n = 43.7", near(std::log(0.01) / std::log(0.9), 43.7, 0.05));
    int trips = 0;
    for (double sent = 0, load = 14600; sent < 1e6; sent += load, load *= 2) ++trips;
    checks.report("1 MB over a new connection: 68.5 first loads, 7 round trips, 350 ms",
                  near(1e6 / 14600, 68.5, 0.01) && trips == 7 && trips * 50 == 350);
    double changes = 0;
    for (int run = 0; run < 4000; ++run) {
        double slowest = -1;
        for (int k = 0; k < 1000; ++k)
            if (const double t = rng.random(); t > slowest) {
                slowest = t;
                changes += 1 / 4000.0;
            }
    }
    checks.report(
        "a running maximum changes H_n times: 7.5 in 1,000, 14.4 in a million",
        near(changes, harmonic(1000), 0.15) && near(harmonic(1000000), 14.4, 0.01) && near(std::log(1e6), 13.8, 0.02),
        f("{:.2f} simulated", changes));
    const int part_a = 5 * 60 + 30 - 20, part_b = 4 * 60 + 10 - 20;  // seconds after 12:00
    checks.report("two partitions: 12:05:10 and 12:03:50, complete up to 12:03",
                  part_a == 5 * 60 + 10 && part_b == 3 * 60 + 50 && std::min(part_a, part_b) / 60 == 3);
    checks.report(
        "load 1.01 and 2 times, 1.75 with three tries; a budget gives 1.1",
        near(endless_sum(1, 0.01), 1.01, 2e-4) && endless_sum(1, 0.5) == 2 && near(geometric_sum(1, 0.5, 3), 1.75));
    checks.report("N^2 / (2L) = 2.5 million rows", near(1e8 / 40, 2.5e6));
    return checks.finish();
}
