/// Checks every formula and every number of notation/README.md: by hand, by listing all cases, or by
/// trying many random ones. If the text says it, this program computes it. The last section reads
/// the ml and system-design repositories (when they are cloned next to this one) and checks that
/// SYMBOLS.md explains every mathematical sign that occurs in them.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <map>
#include <numeric>
#include <regex>
#include <set>

#include "common/check.hpp"
#include "common/random.hpp"
#include "common/text.hpp"

using namespace lab;

namespace {

using Numbers = std::vector<double>;
const double INF = std::numeric_limits<double>::infinity();

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
double sum(const Numbers& x) { return std::accumulate(x.begin(), x.end(), 0.0); }
double product(const Numbers& x) { return std::accumulate(x.begin(), x.end(), 1.0, std::multiplies<>()); }

/// The loop of the lesson on max: the largest value and its place (counted from 1, 0 = none found).
std::pair<double, int> best_of(const Numbers& s, double start = -INF) {
    double best = start;
    int where = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] > best) {
            best = s[i];
            where = static_cast<int>(i) + 1;
        }
    return {best, where};
}
int argmax(const Numbers& s) { return best_of(s).second; }

Numbers random_numbers(Random& rng, std::size_t n, double lo = -10, double hi = 10) {
    Numbers v(n);
    for (double& x : v) x = rng.uniform(lo, hi);
    return v;
}
Numbers each(Numbers v, double (*fn)(double)) {
    std::transform(v.begin(), v.end(), v.begin(), fn);
    return v;
}

void letters(Checks& checks) {
    checks.section("1. Letters, subscripts and decorations");
    const double x[] = {1, 2, 3}, w[] = {2, 0.5, -1}, b = 4;
    checks.report("the neuron: 2 + 1 − 3 + 4 = 4",
                  near(w[0] * x[0] + w[1] * x[1] + w[2] * x[2] + b, 4) && near(2 + 1 - 3 + 4, 4));
    const int W[3][4] = {{4, 0, 9, 1}, {3, 8, 7, 5}, {6, 2, 0, 4}};
    checks.report("W with the indices 2 3 is W[1][2] = 7", W[1][2] == 7);
    bool same = true, order = true;
    Random rng(1);
    for (int k = 0; k < 1000; ++k) {
        const double p = rng.uniform(-9, 9), q = rng.uniform(-9, 9), r = rng.uniform(1, 9);
        const auto neuron = [](double w1, double x1, double b1) { return w1 * x1 + b1; };
        const auto line = [](double m, double x1, double c) { return m * x1 + c; };
        same &= neuron(p, q, r) == line(p, q, r);
        order &= near(2 * p * p + 1, 1 + (p * p) * 2, 1e-9) && near((p + q) / r, p / r + q / r, 1e-9);
    }
    checks.report("w x + b and m x + c are one formula (1,000 random cases)", same && near(2 * 3 + 4, 10));
    checks.report("a new name that is not free changes the result: 9, not 10", near(2 * 3 + 3, 9));
    checks.report("powers first, then products, then sums; a fraction line is a bracket", order);
    const double inside = 1 * 1 + (-2) * 2 + 3;
    checks.report("your turn: the bracket is 0 and sigma(0) = 0.5",
                  near(inside, 0) && near(1 / (1 + std::exp(-inside)), 0.5));
}

void sums(Checks& checks) {
    checks.section("2. Sums and products");
    const Numbers loss = {4, 6, 0.3, 0.1, 0.2}, m = {0, 0, 1, 1, 1};
    double top = 0;
    for (std::size_t t = 0; t < 5; ++t) top += m[t] * loss[t];
    checks.report("the masked loss: 0.6 / 3 = 0.2", near(top, 0.6) && near(top / sum(m), 0.2));
    checks.report("the plain average: 10.6 / 5 = 2.12, more than ten times as much",
                  near(sum(loss), 10.6) && near(sum(loss) / 5, 2.12) && 2.12 / 0.2 > 10);

    Random rng(2);
    bool split = true, factor = true, pick = true, swap = true, parts = true, bias = true;
    for (int k = 0; k < 500; ++k) {
        const std::size_t n = static_cast<std::size_t>(rng.randint(1, 9));
        const Numbers x = random_numbers(rng, n), y = random_numbers(rng, n);
        const double c = rng.uniform(-5, 5);
        double both = 0, scaled = 0, with_b = 0;
        for (std::size_t i = 0; i < n; ++i) {
            both += x[i] + y[i];
            scaled += c * x[i];
            with_b += x[i] + c;
        }
        split &= near(both, sum(x) + sum(y), 1e-9);
        factor &= near(scaled, c * sum(x), 1e-9);
        bias &= near(with_b, sum(x) + static_cast<double>(n) * c, 1e-9);
        for (std::size_t i = 0; i < n; ++i) {
            double kept = 0;
            for (std::size_t j = 0; j < n; ++j) kept += (i == j ? 1 : 0) * x[j];
            pick &= kept == x[i];
        }
        double rows = 0, columns = 0;
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j) rows += x[i] * y[j] + x[i];
        for (std::size_t j = 0; j < n; ++j)
            for (std::size_t i = 0; i < n; ++i) columns += x[i] * y[j] + x[i];
        swap &= near(rows, columns, 1e-7);
        for (std::size_t cut = 0; cut <= n; ++cut) {  // cut = n leaves an empty second part
            const auto at = x.begin() + static_cast<std::ptrdiff_t>(cut);
            const Numbers p(x.begin(), at), q(at, x.end());
            parts &= near(sum(p) + sum(q), sum(x), 1e-9) &&
                     near(product(p) * product(q), product(x), 1e-6 * std::abs(product(x)));
        }
    }
    checks.report("a sum of sums can be split", split);
    checks.report("a common factor may go outside; 5·2 + 5·3 + 5·4 = 45",
                  factor && 5 * 2 + 5 * 3 + 5 * 4 == 5 * (2 + 3 + 4) && 5 * 9 == 45);
    checks.report("b inside of the sum is added n times", bias);
    checks.report("the Kronecker delta keeps exactly one term", pick);
    checks.report("two sum signs can change places", swap);
    checks.report("every cut works, also with an empty part: sum of nothing 0, product of nothing 1",
                  parts && sum({}) == 0 && product({}) == 1);
    const int t[3][4] = {{1, 2, 3, 4}, {2, 0, 1, 3}, {5, 1, 0, 2}};
    std::vector<int> r(3, 0), c(4, 0);
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 4; ++j) {
            r[i] += t[i][j];
            c[j] += t[i][j];
        }
    checks.report("the table: 10 + 6 + 8 = 8 + 3 + 4 + 9 = 24", r == std::vector<int>{10, 6, 8} &&
                                                                    c == std::vector<int>{8, 3, 4, 9} &&
                                                                    10 + 6 + 8 == 24 && 8 + 3 + 4 + 9 == 24);
    int pairs = 0;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) pairs += i < j;
    checks.report("i < j takes every pair of 4 things once: 6 of 16 cells", pairs == 6);
    checks.report("sum of products 11, product of sums 21",
                  1 * 3 + 2 * 4 == 11 && (1 + 2) * (3 + 4) == 21 && 21 - 11 == 1 * 4 + 2 * 3);
    checks.report("sum of squares 25, square of the sum 49", 3 * 3 + 4 * 4 == 25 && (3 + 4) * (3 + 4) == 49);
    double upwards = 0, lower = 0;
    for (int k = 3; k <= 5; ++k) upwards += k;
    for (int k = 1; k < 3; ++k) lower += k;
    checks.report("k ≥ 3 of 1 … 5: the sum of all minus the part below", upwards == 12 && upwards + lower == 15);
    double growth = 0;
    for (const double n : {3, 3, 2, 2, 2}) growth += std::max(0.0, 1000 * n - 2500);
    checks.report("the backlog grows by 1,000 per second, although 12,500 > 12,000",
                  growth == 1000 && 5 * 2500 > 12 * 1000);
    checks.report("with 6 consumers and 2 partitions each it does not grow",
                  std::max(0.0, 1000 * 2.0 - 2500) == 0 && 6 * 2 == 12);
}

void intervals(Checks& checks) {
    checks.section("3. Sets and intervals");
    const auto count = [](int a, int b, bool lo, bool hi) {
        int n = 0;
        for (int v = a; v <= b; ++v) n += (v > a || lo) && (v < b || hi);
        return n;
    };
    checks.report("Anna 3 nights, Ben 2 nights; with both ends 4 and 3",
                  count(3, 6, true, false) == 3 && count(6, 8, true, false) == 2 && count(3, 6, true, true) == 4 &&
                      count(6, 8, true, true) == 3);
    checks.report("the four kinds between 3 and 6 have 4, 3, 3 and 2 whole numbers",
                  count(3, 6, false, true) == 3 && count(3, 6, false, false) == 2);
    bool length = true, one_home = true, borders = true;
    for (int a = 0; a <= 25; ++a)
        for (int b = a + 1; b <= 25; ++b) {
            length &= count(a, b, true, false) == b - a;
            for (int c = b + 1; c <= 25; ++c)
                for (int x = a; x < c; ++x) {
                    one_home &= (a <= x && x < b) + (b <= x && x < c) == 1;
                    if (x == b)
                        borders &=
                            (a <= x && x <= b) + (b <= x && x <= c) == 2 && (a < x && x < b) + (b < x && x < c) == 0;
                }
        }
    checks.report("[a, b) always has b − a whole numbers", length);
    checks.report("[a, b) and [b, c) give every x exactly one home", one_home);
    checks.report("closed ends give the border two homes, open ends none", borders);
    const std::set<int> S = {3, 4, 5};
    std::set<int> big;
    for (const int x : S)
        if (x > 3) big.insert(x);
    checks.report("4 is in S, 6 is not, its size is 3, and x > 3 leaves 4 and 5",
                  S.contains(4) && !S.contains(6) && S.size() == 3 && big == std::set<int>{4, 5});
    const u64 largest = ~u64{0};
    checks.report("the largest 64-bit hash divided by 2^64 is exactly 1 in a double",
                  static_cast<double>(largest) / 0x1p64 == 1.0);
    checks.report("with 53 bits it stays below 1", static_cast<double>(largest >> 11) / 0x1p53 < 1.0);
    const auto block = [](int offset) { return offset < 500 ? 1 : offset < 1200 ? 2 : 3; };
    checks.report("the second block holds 700 records, 1200 is in the third",
                  1200 - 500 == 700 && block(1200) == 3 && block(1199) == 2);
}

void winners(Checks& checks) {
    checks.section("4. Max, min and argmax");
    const std::vector<Numbers> keys = {{0.31, 0.87, 0.55}, {0.90, 0.12, 0.47}, {0.20, 0.35, 0.66}};
    checks.report("the winners are servers 2, 1 and 3 with 0.87, 0.90 and 0.66",
                  best_of(keys[0]) == std::pair(0.87, 2) && best_of(keys[1]) == std::pair(0.90, 1) &&
                      best_of(keys[2]) == std::pair(0.66, 3));
    std::vector<int> after;
    for (Numbers k : keys) {
        k.pop_back();
        after.push_back(argmax(k));
    }
    checks.report("without server 3 only the third key moves, to server 2", after == std::vector<int>{2, 1, 2});
    Random rng(3);
    bool stays = true, groups = true, keeps = true, turned = true;
    for (int k = 0; k < 5000; ++k) {
        const std::size_t n = static_cast<std::size_t>(rng.randint(2, 8));
        const Numbers s = random_numbers(rng, n);
        const int j = argmax(s);
        Numbers less = s;
        const auto gone = static_cast<std::size_t>(rng.below(static_cast<i64>(n)));
        less[gone] = -INF;  // a removed server can never win
        stays &= static_cast<int>(gone) + 1 == j || argmax(less) == j;
        const auto cut = s.begin() + rng.randint(1, static_cast<i64>(n) - 1);
        groups &= std::max(best_of({s.begin(), cut}).first, best_of({cut, s.end()}).first) == best_of(s).first;
        keeps &= argmax(each(s, [](double v) { return v / 1.57; })) == j &&
                 argmax(each(s, [](double v) { return v + 5; })) == j &&
                 argmax(each(s, [](double v) { return std::exp(v); })) == j;
        turned &= argmax(each(s, [](double v) { return -v; })) ==
                  static_cast<int>(std::min_element(s.begin(), s.end()) - s.begin()) + 1;
    }
    checks.report("removing a loser never changes the winner (5,000 random cases)", stays);
    checks.report("the max of the groups' maxima is the max of all", groups);
    checks.report("dividing, adding and e^s keep the argmax; a minus sign gives the argmin", keeps && turned);
    const Numbers logs = {-4.2, -1.3, -2.7};
    checks.report("start with 0 and no log-probability wins; start with −∞ and B wins",
                  best_of(logs, 0).second == 0 && best_of(logs).second == 2);
    checks.report("the first of two equal values wins with '>'", argmax({1, 7, 7}) == 2);
    checks.report("the page is complete after max(340, 410, 200) = 410 ms",
                  std::max({120, 340}) == 340 && std::max({95, 410}) == 410 && std::max({200, 180}) == 200 &&
                      std::max({120, 340, 95, 410, 200, 180}) == 410);
    double now = 0, peak = 0;
    Numbers in_use;
    for (const double d : {40, 30, -50, 60}) {
        now += d;
        peak = std::max(peak, now);
        in_use.push_back(now);
    }
    checks.report("the peak of 40, 70, 20 and 80 MB is 80 MB", peak == 80 && in_use == Numbers{40, 70, 20, 80});
    double total = 0;
    for (const double s : {2.0, 5.0, 1.0, 4.0}) total += std::exp(s);
    checks.report("the figure: after a softmax the winner has 0.696", near(std::exp(5) / total, 0.696, 5e-4));
}

void about(Checks& checks) {
    checks.section("5. Approximately, much less, proportional");
    checks.report("1024 is about 1000: 24 of 1024 is 2.3%", near(24 / 1024.0, 0.023, 5e-4));
    const double exact = 1 / (0.001 + 0.1), rough = 1 / 0.1;
    checks.report("9.90 hours and 10 hours: a factor of 1.01",
                  near(exact, 9.90, 5e-3) && near(rough, 10) && near(rough / exact, 1.01, 1e-9));
    bool below = true, inverse = true, ratio = true, shares = true;
    Random rng(4);
    for (int k = 0; k < 2000; ++k) {
        const double a = rng.uniform(0.001, 50), b = rng.uniform(1, 100), c = rng.uniform(0.1, 9),
                     x1 = rng.uniform(1, 9), x2 = rng.uniform(1, 9);
        below &= a / (a + b) < a / b;
        inverse &= near((1 / b) / (1 / (a + b)), 1 + a / b, 1e-9);
        ratio &= near((c * x2) / (c * x1), x2 / x1, 1e-9);
        const Numbers v = random_numbers(rng, 5, 0.1, 9);
        double all = 0;
        for (const double e : v) all += e / sum(v);
        shares &= near(all, 1, 1e-12);
    }
    checks.report("the relative error is always below a / b", below);
    checks.report("a negative small part costs a little more than its share: 1 / 99 is 1.01%, not 1%",
                  near(1 / 99.0, 0.0101, 5e-5) && 1 / 99.0 > 1 / 100.0);
    checks.report("in a fraction the factor is exactly 1 + a / b", inverse);
    checks.report("x / (1 + x) at both ends: 99% for x = 99, 1% for x = 0.01",
                  near(99 / 100.0, 0.99) && near(0.01 / 1.01, 0.01, 1e-4));
    checks.report("the constant cancels in a ratio", ratio);
    checks.report("each value divided by the total: the shares add up to 1", shares);
    checks.report("10 times smaller costs 9.1%, 100 times smaller 0.99%, equally large 50%",
                  near(10 / 110.0, 0.091, 5e-4) && near(1 / 101.0, 0.0099, 5e-5) && near(100 / 200.0, 0.5));
    bool table = true;
    for (const auto& [d, n] : std::map<double, double>{{4, 2500}, {2, 10000}, {1, 40000}, {0.5, 160000}})
        table &= near(n * d * d, 40000);
    checks.report("users for effects of 4, 2, 1 and 0.5 points: n δ² is always 40,000",
                  table && near(std::pow(2.0 / 1.0, 2), 4));
    checks.report("10,000 users for 2 points is realistic: 16 σ² / δ² with σ = 0.5",
                  near(16 * 0.25 / (0.02 * 0.02), 10000, 1e-6));
    checks.report("0.78 ± 0.1 goes from 0.68 to 0.88", near(0.78 - 0.1, 0.68) && near(0.78 + 0.1, 0.88));
    checks.report("1,000 machines: a failure every 50 hours; weights 0.5, 0.25, 0.25",
                  near(50000 / 1000.0, 50) && near(4 / 8.0, 0.5) && near(2 / 8.0, 0.25));
}

void percent(Checks& checks) {
    checks.section("6. Percent and percentage points");
    const double before = 100000 * (1 - 0.99), after = 100000 * (1 - 0.98);
    checks.report("99% to 98%: hits −1%, misses from 1,000 to 2,000, +100%",
                  near(before, 1000, 1e-6) && near(after, 2000, 1e-6) && near(98000 / 99000.0 - 1, -0.01, 2e-4) &&
                      near(after / before - 1, 1, 1e-9));
    checks.report("200 ppm of a day are 17 seconds", near(200e-6 * 86400, 17.28, 1e-9));
    checks.report("+50% and −50%: 0.75, in both orders", near(1.5 * 0.5, 0.75) && near(0.5 * 1.5, 0.75));
    bool chain = true;
    Random rng(5);
    for (int k = 0; k < 1000; ++k) {
        const double v = rng.uniform(1, 100), r = rng.uniform(-0.9, 2), s = rng.uniform(-0.9, 2), first = v + r * v;
        chain &= near(first + s * first, (1 + r) * (1 + s) * v, 1e-9);
    }
    checks.report("each change is one factor (1,000 random chains)", chain);
    checks.report("undo −20%, −50%, −90%: +25%, +100%, +900%",
                  near(1 / 0.8, 1.25) && near(1 / 0.5, 2) && near(1 / 0.1, 10));
    checks.report("10% of 5% is 0.5%: 5 of 1,000 users",
                  near(0.1 * 0.05, 0.005) && near(1000 * 0.05, 50) && near(50 * 0.1, 5));
    checks.report("75% busy and 27% more requests: 95%", near(0.75 * 1.27, 0.95, 3e-3));
    checks.report("18,000 to 1,327 records: 93% less, 14 times less",
                  near(1 - 1327 / 18000.0, 0.926, 5e-4) && near(18000 / 1327.0, 13.6, 5e-2));
    checks.report("0.02% to 2%: 1.98 points, a factor of 100", near(2 - 0.02, 1.98) && near(2 / 0.02, 100));
}

void powers(Checks& checks) {
    checks.section("7. Powers of ten and powers of two");
    checks.report("6 TB at 200 MB/s: 3 · 10^4 s = 8.3 hours",
                  near(6e12 / 2e8, 3e4, 1e-6) && near(3e4 / 3600, 8.3, 5e-2));
    bool rule = true, decides = true;
    for (int a = -12; a <= 12; ++a)
        for (int b = -12; b <= 12; ++b)
            rule &= near(std::pow(10, a) * std::pow(10, b) / std::pow(10, a + b), 1, 1e-12) &&
                    near(std::pow(10, a) / std::pow(10, b) / std::pow(10, a - b), 1, 1e-12);
    Random rng(6);
    for (int k = 0; k < 5000; ++k) {
        const int b = static_cast<int>(rng.randint(-30, 28)), a = b + static_cast<int>(rng.randint(1, 2));
        decides &= rng.uniform(1, 10) * std::pow(10, a) > rng.uniform(1, 9.999999) * std::pow(10, b);
    }
    checks.report("exponents add and subtract, from −12 to 12; 10^0 = 1",
                  rule && std::pow(10, 0) == 1 && near(std::pow(10, -3), 0.001));
    checks.report("the larger exponent wins, whatever stands in front (5,000 cases)", decides && 2e-14 > 8e-31);
    const Numbers gap = {2.4, 4.9, 7.4, 10.0, 12.6, 15.3};
    bool gaps = true;
    for (int k = 1; k <= 6; ++k)
        gaps &=
            near((std::pow(2, 10 * k) / std::pow(10, 3 * k) - 1) * 100, gap[static_cast<std::size_t>(k - 1)], 0.05) &&
            near(std::pow(2, 10 * k) / std::pow(10, 3 * k), std::pow(1.024, k), 1e-9);
    checks.report("the gaps of KiB ... EiB: 2.4, 4.9, 7.4, 10.0, 12.6, 15.3%", gaps);
    checks.report("2^30 = 1.074 · 10^9", near(std::pow(2, 30) / 1e9, 1.074, 5e-4));
    checks.report("a disk with 1 TB has 931 GiB, 69 less than 1,000", near(1e12 / std::pow(2, 30), 931, 0.5));
    checks.report("10^7 objects at 10^(−11) per year: one in 10,000 years",
                  near(1e7 * 1e-11, 1e-4, 1e-15) && near(1 / 1e-4, 1e4, 1e-6) && 1.3e-8 > 5e-9);
    checks.report("the figure: almost 17 orders of magnitude from 0.5 ns to a year",
                  near(std::log10(31536000 / 0.5e-9), 16.8, 0.05));
}

void practice(Checks& checks) {
    checks.section("8. Common mistakes, mixed practice, interview check");
    const int n = 4;
    checks.report("in C++ the whole-number division 1 / 4 is 0, and 2 XOR 10 is 8",
                  1 / n == 0 && (2 ^ (n + 6)) == 8 && (1 << 10) == 1024);
    int squares = 0;
    for (int i = 1; i <= 4; ++i) squares += i * i;
    checks.report("1: 30", squares == 30);
    checks.report("2: up 98.89%, down 1.11%",
                  near(0.99 * 0.999 * 0.9999, 0.9889, 5e-5) && near(1 - 0.99 * 0.999 * 0.9999, 0.0111, 5e-5));
    checks.report("3: 0.1%", near(0.05 * 0.02, 0.001));
    double x = 0;
    for (const double o : {12, 8, 9, 11}) x += (o - 10) * (o - 10) / 10;
    checks.report("4: chi-square 1", near(x, 1));
    checks.report("5: 75% less, and 300% more in the other direction", near(1 - 1 / 4.0, 0.75) && near(4 / 1.0 - 1, 3));
    checks.report("6: argmax 2 of the scores, 3 per word",
                  argmax({-6, -5, -9}) == 2 && argmax({-6 / 2.0, -5 / 1.0, -9 / 6.0}) == 3 && near(-9 / 6.0, -1.5));
    checks.report("7: 40 km/h", near((60 + 60) / (60 / 30.0 + 60 / 60.0), 40));
    checks.report("8: 156 operations per byte", near(312e12 / 2e12, 156, 1e-9));
    checks.report("9: length 5, along the streets 7", near(std::hypot(3, 4), 5) && 3 + 4 == 7);
    const double k1 = 1.2;
    double score = 0;
    bool any_b = true;
    for (const auto& [idf, tf] : std::vector<std::pair<double, double>>{{2, 3}, {1, 0}})
        score += idf * tf * (k1 + 1) / (tf + k1 * (1 - 0.75 + 0.75 * 1));
    for (double b = 0; b <= 1; b += 0.1) any_b &= near(1 - b + b * 1, 1);
    checks.report("10: the score is 3.14, for every b",
                  near(score, 3.14, 5e-3) && near(2 * 3 * 2.2 / 4.2, score) && any_b);
    std::vector<double> counted;
    for (const double t : {40.0, 41.0, 99.5, 100.0})
        if (100 - 60 < t && t <= 100) counted.push_back(t);
    checks.report("11: 41, 99.5 and 100 count", counted == std::vector<double>{41, 99.5, 100});
    checks.report("interview: 1 PB = 0.888 PiB, and 1 PiB is 126 TB more than 1 PB",
                  near(1e15 / std::pow(2, 50), 0.888, 5e-4) && near((std::pow(2, 50) - 1e15) / 1e12, 126, 0.5));
}

// ---------------------------------------------------------------- SYMBOLS.md against the two repositories

/// Commands that only change spacing, size or layout. They have no meaning to look up.
const std::set<std::string> LAYOUT = {
    "text",       "operatorname", "mathrm",  "mathbf",  "mathit", "texttt",   "textstyle", "displaystyle",
    "begin",      "end",          "left",    "right",   "big",    "Big",      "bigg",      "Bigg",
    "bigl",       "bigr",         "Bigl",    "Bigr",    "quad",   "qquad",    "thinspace", "medspace",
    "thickspace", "phantom",      "mathrel", "mathbin", "limits", "nolimits", "hline",     "lparen",
    "rparen",     "label",        "tag",     "middle",  "boxed",  "small",    "mathstrut"};

/// Other spellings. The table lists every sign once, under its usual name; < and > share a row with \le and \ge.
const std::map<std::string, std::string> SAME_SIGN = {{"\\dfrac", "\\frac"},
                                                      {"\\tfrac", "\\frac"},
                                                      {"\\leq", "\\le"},
                                                      {"\\geq", "\\ge"},
                                                      {"\\neq", "\\ne"},
                                                      {"\\lt", "\\le"},
                                                      {"\\gt", "\\ge"},
                                                      {"\\ldots", "\\dots"},
                                                      {"\\implies", "\\Rightarrow"},
                                                      {"\\Longrightarrow", "\\Rightarrow"},
                                                      {"\\rightarrow", "\\to"},
                                                      {"\\gets", "\\leftarrow"},
                                                      {"\\land", "∧"},
                                                      {"\\lor", "∨"},
                                                      {"\\neg", "¬"},
                                                      {"\\notin", "∉"},
                                                      {"\\gtrsim", "≳"},
                                                      {"\\mp", "∓"},
                                                      {"\\Join", "⨝"},
                                                      {"\\pmod", "\\bmod"},
                                                      {"\\star", "\\ast"}};

/// SYMBOLS.md says that these do not occur in the two repositories.
const std::vector<std::string> UNUSED = {"\\zeta", "ζ",       "\\nu",     "ν",       "\\xi", "ξ",      "\\omega",
                                         "ω",      "\\Theta", "Θ",        "\\Omega", "Ω",    "w.h.p.", "w.p.",
                                         "i.i.d.", "a.s.",    "w.l.o.g.", "LHS",     "RHS",  "QED",    ":="};

/// The mathematical signs of one Markdown file: LaTeX commands inside of formulas, Unicode signs anywhere in the text,
/// and the unused words.
void collect(const std::string& path, const std::string& shown, std::map<std::string, std::string>& first) {
    static const std::regex command(R"(\\([A-Za-z]+))"), code("`[^`]*`");
    bool fence = false, math = false;
    int number = 0;
    for (const std::string& raw : split_lines(read_file(path))) {
        ++number;
        const std::string s = lstrip(raw, " >");
        if (s.starts_with("```")) {
            math = !fence && s.starts_with("```math");
            fence = !fence;
            continue;
        }
        if (fence && !math) continue;
        const std::string line = math ? raw : std::regex_replace(raw, code, " ");
        const std::string at = shown + ":" + std::to_string(number);
        if (math || contains(line, "$"))
            for (std::sregex_iterator it(line.begin(), line.end(), command), end; it != end; ++it)
                first.try_emplace("\\" + (*it)[1].str(), at);
        for (const std::string& u : UNUSED)
            if (u[0] != '\\' && contains(line, u)) first.try_emplace(u, at);
        for (const char32_t c : utf8_decode(line)) {
            const bool sign = (c >= 0x391 && c <= 0x3D6) || (c >= 0x2190 && c <= 0x22FF) ||
                              (c >= 0x2308 && c <= 0x230B) || c == 0x27E8 || c == 0x27E9 || c == 0x2A1D || c == U'±' ||
                              c == U'×' || c == U'÷' || c == U'·' || c == U'¬' || c == U'′' || c == U'§' || c == U'†' ||
                              c == U'µ';
            if (sign) first.try_emplace(utf8_encode(c), at);
        }
    }
}

void symbols(Checks& checks) {
    checks.section("9. SYMBOLS.md");
    namespace fs = std::filesystem;
    const std::string table = read_file(repo_path("SYMBOLS.md"));
    std::set<std::string> known;
    const std::regex command(R"(\\[A-Za-z]+)");
    for (std::sregex_iterator it(table.begin(), table.end(), command), end; it != end; ++it) known.insert(it->str());
    std::map<std::string, std::string> first;  // sign -> where it occurs first
    int files = 0;
    for (const std::string repo : {"ml", "system-design"}) {
        const fs::path root = fs::path(repo_path()) / ".." / repo;
        if (!fs::exists(root / "README.md")) continue;
        for (auto it = fs::recursive_directory_iterator(root); it != fs::recursive_directory_iterator(); ++it) {
            const std::string leaf = it->path().filename().string();
            if (it->is_directory() && (leaf.starts_with(".") || leaf.starts_with("build") || leaf == "out" ||
                                       leaf == "mine" || leaf == "node_modules"))
                it.disable_recursion_pending();
            else if (it->path().extension() == ".md") {
                ++files;
                collect(it->path().string(), repo + "/" + fs::relative(it->path(), root).generic_string(), first);
            }
        }
    }
    if (files == 0)
        return print("  the ml and system-design repositories are not cloned next to this one: nothing to compare");
    std::vector<std::string> missing;
    int checked = 0;
    for (const auto& [sign, at] : first) {
        if (sign[0] == '\\' && LAYOUT.count(sign.substr(1))) continue;
        ++checked;
        const auto usual = SAME_SIGN.find(sign);
        const std::string& look_up = usual == SAME_SIGN.end() ? sign : usual->second;
        if (!(look_up[0] == '\\' ? known.count(look_up) > 0 : contains(table, look_up)))
            missing.push_back(sign + " (" + at + ")");
    }
    checks.report(f("every sign of {} Markdown files is explained", files), missing.empty(),
                  f("{} different signs", checked));
    for (const std::string& m : missing) print("       missing: {}", std::string_view(m));
    std::vector<std::string> wrong;
    for (const std::string& u : UNUSED)
        if (first.count(u)) wrong.push_back(u + " (" + first[u] + ")");
    checks.report("the signs and words that it calls unused are unused", wrong.empty());
    for (const std::string& w : wrong) print("       used after all: {}", std::string_view(w));
}

}  // namespace

int main() {
    Checks checks("Notation");
    letters(checks);
    sums(checks);
    intervals(checks);
    winners(checks);
    about(checks);
    percent(checks);
    powers(checks);
    practice(checks);
    symbols(checks);
    return checks.finish();
}
