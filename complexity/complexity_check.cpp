/// Checks every formula and every number of complexity/README.md: by hand, by listing all cases, or by
/// running the algorithm and counting its steps. If the text says it, this program computes it.
/// (Only the times of `race` are not checked. They depend on your machine.)
#include <algorithm>
#include <array>
#include <bit>
#include <climits>
#include <cmath>
#include <deque>
#include <functional>
#include <map>
#include <numeric>
#include <set>
#include <span>

#include "common/check.hpp"
#include "common/random.hpp"
#include "complexity/counted.hpp"

using namespace lab;
using namespace complexity;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
int pick(Random& rng, int from, int to) { return static_cast<int>(rng.randint(from, to)); }
int len(const auto& v) { return static_cast<int>(v.size()); }
double factorial(int n) { return n < 2 ? 1 : n * factorial(n - 1); }
std::vector<int> numbers(Random& rng, int n, int from, int to) {
    std::vector<int> v;
    for (int i = 0; i < n; ++i) v.push_back(pick(rng, from, to));
    return v;
}

// ---------------------------------------------------------------- counting steps

/// W machines in a ring add up their lists. Every list is cut into W pieces, and in every round every
/// machine sends one piece to its right neighbour. Returns how many lists each one has sent.
double ring_sum(std::vector<std::vector<double>> lists, bool& right) {
    const int w = len(lists);
    std::vector<double> total(lists[0].size(), 0);  // one number per piece is enough here
    for (const auto& l : lists)
        for (int p = 0; p < w; ++p) total[p] += l[p];
    int sent = 0;
    const auto round = [&](int first_piece, bool add) {  // machine m sends the piece first_piece + m
        const auto old = lists;
        for (int m = 0; m < w; ++m) {
            const int p = ((first_piece + m) % w + w) % w, to = (m + 1) % w;
            lists[to][p] = add ? lists[to][p] + old[m][p] : old[m][p];
        }
        ++sent;
    };
    for (int r = 0; r + 1 < w; ++r) round(-r, true);  // now machine m holds the finished piece m + 1
    for (int r = 0; r + 1 < w; ++r) round(1 - r, false);
    for (const auto& l : lists)
        for (int p = 0; p < w; ++p) right &= near(l[p], total[p]);
    return static_cast<double>(sent) / w;
}

// ---------------------------------------------------------------- halving

/// The best worst case of ANY method that asks yes-no questions, for up to `most` possible answers.
std::vector<int> best_possible_questions(int most) {
    std::vector<int> need(most + 1, 0);
    for (int p = 2; p <= most; ++p) {
        need[p] = INT_MAX;
        for (int yes = 1; yes < p; ++yes) need[p] = std::min(need[p], 1 + std::max(need[yes], need[p - yes]));
    }
    return need;
}

/// Average steps to a random entry of a skip list in which one entry in four also stands in the next lane.
double skip_list_steps(Random& rng, int n, int searches) {
    std::vector<int> lanes(n);
    int top = 1;
    for (int& l : lanes) {
        for (l = 1; rng.random() < 0.25;) ++l;
        top = std::max(top, l);
    }
    i64 steps = 0;
    for (int s = 0; s < searches; ++s) {
        const int goal = pick(rng, 0, n - 1);
        int at = -1;  // in front of the first entry
        for (int lane = top; lane >= 1; --lane) {
            while (true) {
                int next = at + 1;
                while (next < n && lanes[next] < lane) ++next;
                ++steps;
                if (next > goal) break;  // too far: one lane down
                at = next;
            }
        }
    }
    return static_cast<double>(steps) / searches;
}

/// Sums of the first entries from blocks of 1, 2, 4, 8, ... neighbours.
struct Fenwick {
    std::vector<int> block;
    explicit Fenwick(const std::vector<int>& v) : block(v.size() + 1, 0) {
        for (int i = 1; i < len(block); ++i)
            for (int b = i; b < len(block); b += b & -b) block[b] += v[i - 1];
    }
    int first(int k, int& additions) const {
        int s = 0;
        for (; k > 0; k -= k & -k) {
            s += block[k];
            ++additions;
        }
        return s;
    }
};

// ---------------------------------------------------------------- amortized cost

struct Cleaned {
    double written = 0;  ///< bytes written for each new byte
    double largest = 0;  ///< size of the files just before a cleaning, compared with the living data
};
/// A log with 1,000 keys. Each write makes the old version of its key garbage. Clean when the share d is garbage.
Cleaned clean_a_log(double d, int writes) {
    const int living = 1000;
    double in_files = living, written = 0;
    Cleaned c;
    int counted = 0;
    for (int i = 0; i < writes; ++i) {
        ++in_files;
        ++written;
        if (in_files - living >= d * in_files - 1e-9) {
            c.largest = std::max(c.largest, in_files / living);
            written += living;
            in_files = living;
            c.written = written / (i + 1);
            counted = i + 1;
        }
    }
    return counted ? c : Cleaned{};
}

/// `files` small sorted files arrive one by one, and four files of the same size become one.
/// Returns how often the record that moved most was copied.
int most_copies(int files, int together) {
    std::map<int, std::vector<int>> of_size;  // size -> copies so far of the records in each file
    int most = 0;
    for (int i = 0; i < files; ++i) {
        of_size[1].push_back(0);
        for (int s = 1; len(of_size[s]) == together; s *= together) {
            const int copies = *std::max_element(of_size[s].begin(), of_size[s].end()) + 1;
            of_size[s].clear();
            of_size[s * together].push_back(copies);
            most = std::max(most, copies);
        }
    }
    return most;
}

/// The largest of the last `window` values, from a list of candidates. Counts the entries that come and go.
std::vector<int> sliding_maximum(const std::vector<int>& v, int window, i64& steps) {
    std::deque<int> candidates;  // positions; their values fall from front to back
    std::vector<int> out;
    for (int i = 0; i < len(v); ++i) {
        while (!candidates.empty() && v[candidates.back()] <= v[i]) {
            candidates.pop_back();
            ++steps;
        }
        candidates.push_back(i);
        ++steps;
        if (candidates.front() <= i - window) {
            candidates.pop_front();
            ++steps;
        }
        out.push_back(v[candidates.front()]);
    }
    return out;
}

// ---------------------------------------------------------------- remember instead of recompute

using Matrix = std::vector<std::vector<double>>;
Matrix times(const Matrix& a, const Matrix& b) {
    Matrix c(a.size(), std::vector<double>(b[0].size(), 0));
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = 0; j < b[0].size(); ++j)
            for (std::size_t k = 0; k < b.size(); ++k) c[i][j] += a[i][k] * b[k][j];
    return c;
}
/// A tiny language model without a cache: two layers in which a token looks at itself and the tokens
/// before it. Returns the keys and values of all tokens in both layers.
std::vector<Matrix> keys_and_values(const Matrix& tokens, const std::vector<Matrix>& weights) {
    std::vector<Matrix> kept;
    Matrix x = tokens;
    for (std::size_t layer = 0; layer < 2; ++layer) {
        const Matrix q = times(x, weights[3 * layer]), k = times(x, weights[3 * layer + 1]),
                     v = times(x, weights[3 * layer + 2]);
        for (std::size_t t = 0; t < x.size(); ++t) {
            std::vector<double> w;
            double total = 0;
            for (std::size_t s = 0; s <= t; ++s) {
                w.push_back(std::exp(std::inner_product(q[t].begin(), q[t].end(), k[s].begin(), 0.0)));
                total += w.back();
            }
            for (std::size_t s = 0; s <= t; ++s)
                for (std::size_t d = 0; d < x[t].size(); ++d) x[t][d] += w[s] / total * v[s][d];
        }
        kept.push_back(k);
        kept.push_back(v);
    }
    return kept;
}

/// Edit distance by trying: all words that are 1, 2, 3, ... steps away.
int steps_between(const std::string& a, const std::string& b, const std::string& letters) {
    std::set<std::string> seen = {a}, now = {a};
    for (int steps = 0;; ++steps) {
        if (now.count(b)) return steps;
        std::set<std::string> next;
        for (const std::string& w : now)
            for (std::size_t i = 0; i <= w.size(); ++i) {
                if (i < w.size()) next.insert(w.substr(0, i) + w.substr(i + 1));
                for (const char c : letters) {
                    if (w.size() < 6) next.insert(w.substr(0, i) + c + w.substr(i));
                    if (i < w.size()) next.insert(w.substr(0, i) + c + w.substr(i + 1));
                }
            }
        now.clear();
        for (const std::string& w : next)
            if (seen.insert(w).second) now.insert(w);
    }
}

/// How many calls the forgetful function makes for words with a and b letters.
double calls_without_memory(int a, int b) {
    std::vector<std::vector<double>> c(a + 1, std::vector<double>(b + 1, 1));
    for (int i = 1; i <= a; ++i)
        for (int j = 1; j <= b; ++j) c[i][j] = 1 + c[i - 1][j] + c[i][j - 1] + c[i - 1][j - 1];
    return c[a][b];
}

/// Position of a key in the list of recently used keys (1 = just used), 0 if it is new. Then it moves to the front.
int stack_distance(std::vector<int>& recent, int key) {
    const auto it = std::find(recent.begin(), recent.end(), key);
    const int d = it == recent.end() ? 0 : static_cast<int>(it - recent.begin()) + 1;
    if (d) recent.erase(it);
    recent.insert(recent.begin(), key);
    return d;
}

// ---------------------------------------------------------------- greedy choices

/// Calls visit(order) for every order of 0 ... n - 1.
template <class Visit>
void all_orders(int n, const Visit& visit) {
    std::vector<int> o(n);
    std::iota(o.begin(), o.end(), 0);
    do visit(o);
    while (std::next_permutation(o.begin(), o.end()));
}
double best_order(const std::vector<Post>& posts) {
    double best = 1e18;
    all_orders(len(posts), [&](const std::vector<int>& o) {
        std::vector<Post> p;
        for (const int i : o) p.push_back(posts[i]);
        best = std::min(best, people_reached(p));
    });
    return best;
}
std::vector<Post> by_smith(std::vector<Post> p) {
    std::stable_sort(p.begin(), p.end(), [](const Post& a, const Post& b) { return a.urgency() > b.urgency(); });
    return p;
}

/// The smallest possible largest load when each task goes to any of `workers`; also the fewest boxes.
int best_makespan(const std::vector<int>& tasks, int workers) {
    std::vector<int> load(workers, 0);
    int best = INT_MAX;
    const auto place = [&](const auto& self, int i) -> void {
        if (i == len(tasks)) {
            best = std::min(best, *std::max_element(load.begin(), load.end()));
            return;
        }
        for (int& l : load) {
            l += tasks[i];
            if (l < best) self(self, i + 1);
            l -= tasks[i];
        }
    };
    place(place, 0);
    return best;
}
int fewest_boxes(const std::vector<int>& sizes, int room) {
    int b = 1;
    while (best_makespan(sizes, b) > room) ++b;
    return b;
}
int next_idle_worker(const std::vector<int>& tasks, int workers) {
    std::vector<int> load(workers, 0);
    for (const int t : tasks) *std::min_element(load.begin(), load.end()) += t;
    return *std::max_element(load.begin(), load.end());
}

/// Misses of a cache with `room` keys that throws out the key whose next use is farthest away.
int farthest_next_use(const std::vector<int>& uses, int room) {
    std::set<int> cache;
    int misses = 0;
    for (int t = 0; t < len(uses); ++t) {
        if (cache.count(uses[t])) continue;
        ++misses;
        if (len(cache) == room) {
            int victim = 0, latest = -1;
            for (const int k : cache) {
                const int next = static_cast<int>(std::find(uses.begin() + t, uses.end(), k) - uses.begin());
                if (next > latest) {
                    latest = next;
                    victim = k;
                }
            }
            cache.erase(victim);
        }
        cache.insert(uses[t]);
    }
    return misses;
}
/// The fewest misses of any rule: remember the best result for every possible content of the cache.
int fewest_misses(const std::vector<int>& uses, int room) {
    std::map<std::set<int>, int> best = {{{}, 0}};
    for (const int u : uses) {
        std::map<std::set<int>, int> next;
        const auto keep = [&](const std::set<int>& c, int misses) {
            const auto [it, is_new] = next.insert({c, misses});
            if (!is_new) it->second = std::min(it->second, misses);
        };
        for (const auto& [cache, misses] : best) {
            if (cache.count(u)) {
                keep(cache, misses);
                continue;
            }
            std::set<int> with = cache;
            with.insert(u);
            if (len(cache) < room)
                keep(with, misses + 1);
            else
                for (const int k : cache) {
                    std::set<int> without = with;
                    without.erase(k);
                    keep(without, misses + 1);
                }
        }
        best = std::move(next);
    }
    int m = INT_MAX;
    for (const auto& [cache, misses] : best) m = std::min(m, misses);
    return m;
}

using Text = std::vector<std::string>;
Text glue(const Text& t, const std::string& a, const std::string& b) {
    Text out;
    for (std::size_t i = 0; i < t.size(); ++i) {
        if (i + 1 < t.size() && t[i] == a && t[i + 1] == b) {
            out.push_back(a + b);
            ++i;
        } else
            out.push_back(t[i]);
    }
    return out;
}
int count_pair(const Text& t, const std::string& a, const std::string& b) {
    int n = 0;
    for (std::size_t i = 0; i + 1 < t.size(); ++i) n += t[i] == a && t[i + 1] == b;
    return n;
}
/// Tokens left after `merges` merges: the tokenizer's rule, or the best of all ways.
int tokens_left(const Text& t, int merges, bool greedy) {
    if (merges == 0 || t.size() < 2) return len(t);
    std::set<std::pair<std::string, std::string>> pairs;
    for (std::size_t i = 0; i + 1 < t.size(); ++i) pairs.insert({t[i], t[i + 1]});
    if (greedy) {
        auto best = *pairs.begin();
        for (const auto& p : pairs)
            if (count_pair(t, p.first, p.second) > count_pair(t, best.first, best.second)) best = p;
        return tokens_left(glue(t, best.first, best.second), merges - 1, true);
    }
    int fewest = INT_MAX;
    for (const auto& [a, b] : pairs) fewest = std::min(fewest, tokens_left(glue(t, a, b), merges - 1, false));
    return fewest;
}

}  // namespace

int main() {
    Checks checks("Complexity");
    Random rng(1);

    // ================================================================ 1
    checks.section("1. Counting steps");
    int operations = 0;
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 3; ++j) operations += 2;
    checks.report("2 outputs, 3 inputs: 6 weights, 12 operations", operations == 12);
    const double arithmetic = 14e9 / 312e12, reading = 14e9 / 2e12;
    checks.report("a token: 0.045 ms of arithmetic (22,000 per second), 7 ms of reading (about 140 per second)",
                  near(arithmetic * 1000, 0.045, 5e-4) && near(1 / arithmetic, 22'000, 500) &&
                      near(reading * 1000, 7) && near(1 / reading, 140, 4),
                  f("{:.0f} and {:.0f} tokens/s", 1 / arithmetic, 1 / reading));
    checks.report("the arithmetic waits more than 99% of the time", 1 - arithmetic / reading > 0.99);
    checks.report("5,000 cheap and 500 expensive scores: 100,500 million, 99.5% for the expensive ones",
                  near(5000 * 0.1 + 500 * 200, 100'500) && near(100'000 / 100'500.0, 0.995, 5e-4));
    bool shapes = true;
    for (int m = 0; m <= 30; ++m)
        for (int n = 0; n <= 30; ++n) {
            int after = 0, inside = 0, growing = 0;
            for (int i = 0; i < m; ++i) ++after;
            for (int i = 0; i < n; ++i) ++after;
            for (int i = 0; i < m; ++i)
                for (int j = 0; j < n; ++j) ++inside;
            for (int i = 1; i <= n; ++i)
                for (int j = 0; j < i; ++j) ++growing;
            shapes &= after == m + n && inside == m * n && growing == n * (n + 1) / 2;
        }
    checks.report("loops: m + n, m · n and n(n + 1)/2 for all sizes up to 30 (7, 12 and 10 in the table)",
                  shapes && 3 + 4 == 7 && 3 * 4 == 12 && 4 * 5 / 2 == 10);
    checks.report("training: 6 · 405 billion · 15 trillion = 3.6e25", near(6 * 405e9 * 15e12 / 1e25, 3.6, 0.05));
    checks.report("100 time stamps of 8 bytes: 800 bytes", 100 * 8 == 800);
    bool ring = true;
    for (int w = 2; w <= 12; ++w) {
        bool right = true;
        std::vector<std::vector<double>> lists(w, std::vector<double>(w));
        for (auto& l : lists)
            for (double& x : l) x = rng.random();
        const double sent = ring_sum(lists, right);
        ring &= right && near(sent, 2.0 * (w - 1) / w);
    }
    checks.report("the ring adds correctly and sends 2(W − 1)/W lists: 1.5 for 4, 1.998 for 1,000",
                  ring && near(2.0 * 3 / 4, 1.5) && near(2.0 * 999 / 1000, 1.998));
    checks.report("from 4 to 1,000 GPUs the traffic of each one grows by a third", near(1.998 / 1.5, 4 / 3.0, 0.002));
    checks.report("72 weights at 256 places: 18,432 multiplications, more than 1,536",
                  72 * 256 == 18'432 && 18'432 > 1536);
    checks.report("your turn: 500,000 weights, 1 million operations, 1 MB; 64 users: 64 million operations",
                  500 * 1000 == 500'000 && 2 * 500'000 * 64 == 64'000'000);

    // ================================================================ 2
    checks.section("2. Big-O");
    checks.report("the table of the join", compare_all(10) == 100 && hash_and_look_up(10) == 1000 &&
                                               compare_all(100) == hash_and_look_up(100) &&
                                               compare_all(200) == 40'000 && hash_and_look_up(200) == 20'000 &&
                                               compare_all(10'000) / hash_and_look_up(10'000) == 100);
    const auto pattern = [](double n) { return n * n + 7 * n + 15; };
    bool below2 = true, below23 = true;
    for (int n = 1; n <= 100'000; ++n) {
        below2 &= n < 9 || pattern(n) <= 2.0 * n * n;
        below23 &= pattern(n) <= 23.0 * n * n;
    }
    checks.report("n² + 7n + 15 ≤ 2n² from n = 9 on (159 and 162), not at 8, and ≤ 23n² from 1 on",
                  below2 && below23 && pattern(9) == 159 && 2 * 81 == 162 && pattern(8) > 2 * 64);
    bool slower = true, highest_power = true;
    for (int n = 9; n <= 10'000; ++n)
        slower &= pattern(n + 1) - (n + 1.0) * (n + 1) - (pattern(n) - 1.0 * n * n) == 7 &&
                  (n + 1.0) * (n + 1) - 1.0 * n * n >= 19;
    for (int run = 0; run < 300; ++run) {
        const std::vector<int> factor = numbers(rng, 4, -20, 20);  // of 1, n, n², n³
        double positive = 0;
        for (const int c : factor) positive += std::max(c, 0);
        for (double n = 1; n <= 100; ++n)
            highest_power &=
                factor[0] + factor[1] * n + factor[2] * n * n + factor[3] * n * n * n <= positive * n * n * n;
    }
    checks.report("from 9 on, each letter adds 7 to 7n + 15 and at least 19 to n²", slower);
    checks.report("a sum of powers is at most (the positive factors together) · (the highest power)", highest_power);
    checks.report("twice the items: + 1, × 2, a little more than × 2, × 4, squared",
                  near(std::log2(2000.0) - std::log2(1000.0), 1) &&
                      near(2000 * std::log2(2000.0) / (1000 * std::log2(1000.0)), 2.2, 0.01) &&
                      compare_all(2000) / compare_all(1000) == 4 &&
                      near(std::exp2(40.0), std::exp2(20.0) * std::exp2(20.0)));
    checks.report("10 ms at 200 MB/s are 2 MB, so 3 jumps cost as much as 6 MB", near(0.010 * 200, 2) && 3 * 2 == 6);
    checks.report("an index with 4 per row loses against 1,000 pages from 250 rows on", 4 * 250 == 1000);
    checks.report("12 T d² = 2 T² d at T = 6d", near(12.0 * 768 * 128 * 128, 2.0 * 768 * 768 * 128) && 768 == 6 * 128);
    std::vector<int> bucket(1000, 0);
    double found = 0, not_found = 0;
    for (int run = 0; run < 200; ++run) {
        std::fill(bucket.begin(), bucket.end(), 0);
        for (int key = 0; key < 1000; ++key)
            found += ++bucket[pick(rng, 0, 999)] / 200'000.0;  // the key stands at the end of its bucket
        not_found += bucket[pick(rng, 0, 999)] / 200.0;
    }
    checks.report("as many buckets as keys: a search looks at fewer than 2 keys on average", found < 2 && not_found < 2,
                  f("found: {:.2f}, not found: {:.2f}", found, not_found));
    checks.report("n² + 7n + 15 ~ n², but 2n² is not",
                  near(pattern(1e7) / 1e14, 1, 1e-6) && !near(2e14 / 1e14, 1, 0.5));
    checks.report("your turn: 999 and 999,000 threads, then 1,999 and 3,998,000",
                  1000 * 999 == 999'000 && 2000 * 1999 == 3'998'000 && near(3'998'000 / 999'000.0, 4, 0.01));

    // ================================================================ 3
    checks.section("3. Halving");
    const std::vector<int> sorted = {2, 3, 5, 8, 12, 17, 21, 23, 30, 34, 41, 47, 53, 60, 71};
    std::vector<Look> looks;
    const int at = first_at_least(sorted, 34, &looks);
    checks.report("34 among 15 numbers: looks at 23, 47, 34, 30; 16, 8, 4, 2 places",
                  sorted[at] == 34 && len(looks) == 4 && sorted[looks[0].middle] == 23 &&
                      sorted[looks[1].middle] == 47 && sorted[looks[2].middle] == 34 && sorted[looks[3].middle] == 30 &&
                      looks[0].possible() == 16 && looks[1].possible() == 8 && looks[2].possible() == 4 &&
                      looks[3].possible() == 2);
    bool enough = true;
    for (int n = 0; n <= 600; ++n) {
        std::vector<int> v(n);
        std::iota(v.begin(), v.end(), 0);
        int worst = 0;
        for (int x = 0; x <= n; ++x) {
            looks.clear();
            enough &= first_at_least(v, x, &looks) == x;
            worst = std::max(worst, len(looks));
        }
        enough &= worst == looks_needed(n) && worst == static_cast<int>(std::ceil(std::log2(n + 1.0)));
    }
    checks.report("the worst case is log2(n + 1), rounded up, for every n up to 600", enough);
    checks.report("15: 4, a thousand: 10, a million: 20, a billion: 30, 200 million: 28",
                  looks_needed(15) == 4 && looks_needed(1000) == 10 && looks_needed(1e6) == 20 &&
                      looks_needed(1e9) == 30 && looks_needed(2e8) == 28);
    const std::vector<int> need = best_possible_questions(400);
    bool best_possible = true;
    for (int p = 1; p <= 400; ++p) best_possible &= need[p] == levels(p, 2);
    checks.report("no method with yes-no answers is better (all ways to split up to 400 places)", best_possible);
    checks.report("5 million pages: 23 jumps by halving, 4 with 200 keys per page; 0.23 s and 0.04 s",
                  looks_needed(1e9 / 200) == 23 && levels(1e9, 200) == 4);
    checks.report("log2 of 200 is 7.6", near(std::log2(200.0), 7.6, 0.05) &&
                                            near(std::log(1e9) / std::log(200.0), std::log2(1e9) / std::log2(200.0)));
    checks.report("the lists of the race: 4, 13 and 25 looks",
                  looks_needed(15) == 4 && looks_needed(8191) == 13 && looks_needed(33'554'431) == 25);
    bool doubling = true;
    for (int goal = 1; goal <= 5000; ++goal) {
        int steps = 1, reach = 1;
        while (reach < goal) {
            reach *= 2;
            ++steps;
        }  // 1, 2, 4, 8, ... until it is past the answer
        steps += reach > 1 ? levels(reach / 2.0, 2) : 0;  // then halve the last gap
        doubling &= steps <= 2 * std::log2(goal) + 2;
    }
    checks.report("doubling search needs about 2 · log2 of the distance", doubling);
    checks.report("two Merkle trees with 14 levels: 1 + 2 · 14 = 29 hashes, about 3 of 50,000 keys at each end",
                  1 + 2 * 14 == 29 && near(50'000 / std::exp2(14.0), 3, 0.1));
    const double lanes = skip_list_steps(rng, 16'384, 3000), formula = 4 * std::log(16'384.0) / std::log(4.0);
    checks.report("a skip list needs about 4 · log4(n) steps: 53 for 100 million",
                  near(lanes / formula, 1, 0.2) && near(4 * std::log(1e8) / std::log(4.0), 53, 0.5),
                  f("{:.1f} measured, {:.1f} by the formula, for 16,384 entries", lanes, formula));
    const std::vector<int> v = numbers(rng, 1000, 0, 9);
    const Fenwick tree(v);
    bool sums = true;
    for (int k = 0; k <= 1000; ++k) {
        int additions = 0;
        sums &= tree.first(k, additions) == std::accumulate(v.begin(), v.begin() + k, 0) &&
                additions == std::popcount(static_cast<unsigned>(k)) && additions <= std::log2(1000 + 1.0);
    }
    checks.report("a Fenwick tree adds up the first k entries with at most log2(n + 1) additions", sums);
    const auto blocks = [](const auto& self, int from, int to, int a,
                           int b) -> int {  // whole blocks of the tree that cover a ... b - 1
        if (b <= from || to <= a) return 0;
        if (a <= from && to <= b) return 1;
        const int middle = (from + to) / 2;
        return self(self, from, middle, a, b) + self(self, middle, to, a, b);
    };
    int most_blocks = 0;
    for (int a = 0; a < 256; ++a)
        for (int b = a + 1; b <= 256; ++b) most_blocks = std::max(most_blocks, blocks(blocks, 0, 256, a, b));
    checks.report("a segment tree covers every range with at most 2 · log2(n) blocks", most_blocks <= 2 * 8,
                  f("{} for 256 entries", most_blocks));
    checks.report("adding in pairs: 1,000 machines need 10 rounds and 10 back", 2 * levels(1000, 2) == 20);
    checks.report("two levels: 2 · √100,000 = 632", near(2 * std::sqrt(100'000.0), 632, 0.5));
    int tries = 0;
    std::vector<int> secret = numbers(rng, 64, 0, 15), guess(64, 0);
    for (std::size_t d = 0; d < 64; ++d)
        for (guess[d] = 0; ++tries, guess[d] != secret[d];)
            ++guess[d];  // the slower answer tells that digit d is right
    checks.report("64 digits guessed one by one: at most 64 · 16 = 1,024 tries",
                  guess == secret && tries <= 1024 && 64 * 16 == 1024, f("{} tries", tries));
    const std::vector<int> mixed = {3, 9, 1, 7, 5};
    const int wrong = first_at_least(mixed, 9);
    checks.report("in the unsorted list 3, 9, 1, 7, 5 halving misses the 9",
                  mixed[mixed.size() / 2] == 1 && (wrong == 5 || mixed[static_cast<std::size_t>(wrong)] != 9));
    bool pool = true;
    for (int smallest = 1; smallest <= 128; ++smallest) {
        int from = 1, to = 128, tests = 0;
        while (from < to) {
            const int c = (from + to) / 2;
            ++tests;
            if (c >= smallest)
                to = c;
            else
                from = c + 1;
        }
        pool &= from == smallest && tests == 7;
    }
    checks.report("your turn: 7 tests instead of 127 (70 minutes instead of 21 hours)",
                  pool && 127 * 10 / 60 == 21 && 7 * 10 == 70);

    // ================================================================ 4
    checks.section("4. Amortized cost");
    std::vector<i64> steps;
    append_all(9, twice, &steps);
    checks.report("9 appends: 1 2 3 1 5 1 1 1 9, together 24",
                  steps == std::vector<i64>{1, 2, 3, 1, 5, 1, 1, 1, 9} &&
                      std::accumulate(steps.begin(), steps.end(), i64{0}) == 24 && near(24 / 9.0, 2.7, 0.04));
    const Growth more = append_all(1'000'000, [](i64 room) { return room + 1000; });
    steps.clear();
    const Growth twofold = append_all(1'000'000, twice, &steps);
    checks.report("a million records: 499,500,000 copies or 1,048,575",
                  more.copied == 499'500'000 && twofold.copied == 1'048'575 && near(more.copied / 1e6, 500, 1));
    checks.report("the most expensive append copies 524,288 records", twofold.worst == 524'288 + 1);
    i64 total = 0, box = 0;
    bool below_3 = true, never_empty = true;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        total += steps[i];
        box += 3 - steps[i];
        below_3 &= total < 3 * static_cast<i64>(i + 1);
        never_empty &= box >= 0;
    }
    checks.report("after every single append the average is below 3, and the savings box is never empty",
                  below_3 && never_empty);
    bool all_sizes = true;
    for (i64 n = 1, last = 0; n <= 5000; ++n) {  // last: the size of the last array that was copied
        if (n >= 2 && std::has_single_bit(static_cast<unsigned long long>(n - 1))) last = n - 1;
        all_sizes &= append_all(n, twice).copied == (last ? 2 * last - 1 : 0) && last < n;
    }
    checks.report("the copies are 1 + 2 + 4 + ... + 2^k with 2^k < n, for every n up to 5,000", all_sizes);
    bool parabola = true;
    for (const i64 n : {100'000, 200'000, 400'000})
        parabola &= near(static_cast<double>(append_all(n, [](i64 room) { return room + 1000; }).copied) /
                             static_cast<double>(n) / (static_cast<double>(n) / 2000),
                         1, 0.02);
    checks.report("1,000 places more: about n / 2000 copies for each record", parabola);
    bool amplification = true;
    for (const double d : {0.2, 0.25, 0.5, 0.8}) {
        const Cleaned c = clean_a_log(d, 200'000);
        amplification &= near(c.written, 1 / d, 0.01) && near(c.largest, 1 / (1 - d), 0.01);
    }
    checks.report(
        "cleaning at d writes 1/d bytes per byte and lets the files grow to 1/(1 − d): 2 and 2, 5 and 1.25, 1.25 and 5",
        amplification);
    checks.report("2 TB written for 1.5 GB: about 1,300 times", near(2e12 / 1.5e9, 1300, 40));
    checks.report("500 small files, 4 at a time: nobody is copied more than 4 times",
                  most_copies(500, 4) == 4 && near(std::log(500.0) / std::log(4.0), 4.5, 0.05) &&
                      std::pow(4, 4) <= 500 && std::pow(4, 5) > 500);
    checks.report("1 ms shared by 50 is 0.02 ms, 32 bits shared by 64 weights are half a bit",
                  near(1.0 / 50, 0.02) && 32 / 64.0 == 0.5);
    bool window = true;
    for (const int w : {1, 2, 7, 100, 1000}) {
        const std::vector<int> x = numbers(rng, 3000, 0, 500);
        i64 n = 0;
        const std::vector<int> m = sliding_maximum(x, w, n);
        for (int i = 0; i < 3000; ++i)
            window &= m[i] == *std::max_element(x.begin() + std::max(0, i - w + 1), x.begin() + i + 1);
        window &= n <= 2 * 3000;
    }
    checks.report("the largest of the last 100 values: right, and at most 2n steps for every window", window);
    const Growth slow = append_all(1'000'000, [](i64 room) { return room + std::max<i64>(1, room / 10); });
    checks.report("factor 1.1: about 10 copies per record and 9% empty; factor 2: 1 to 2 copies, 50% empty",
                  near(slow.copied / 1e6, 10, 1.1) && near(slow.empty, 0.09, 0.002) &&
                      near(twofold.empty, 0.5, 0.001) && twofold.copied > 1'000'000 && twofold.copied < 2'000'000,
                  f("{:.1f} copies", slow.copied / 1e6));
    i64 set = 0, cleared = 0;
    std::vector<int> bit(50, 0);
    for (int i = 0, hand = 0; i < 100'000; ++i) {
        if (rng.random() < 0.7) {
            int& b = bit[static_cast<std::size_t>(pick(rng, 0, 49))];
            set += b == 0;
            b = 1;
        } else {
            while (bit[static_cast<std::size_t>(hand)]) {
                bit[static_cast<std::size_t>(hand)] = 0;
                ++cleared;
                hand = (hand + 1) % 50;
            }
            hand = (hand + 1) % 50;
        }
    }
    checks.report("the hand of the CLOCK clears at most as many bits as the hits have set", cleared <= set,
                  f("{:,} and {:,}", cleared, set));
    checks.report("your turn: 4 bytes per byte, 1.33 times as large", near(1 / 0.25, 4) && near(1 / 0.75, 1.33, 0.004));

    // ================================================================ 5
    checks.section("5. Sorting and merging");
    std::vector<int> merged;
    checks.report("2 5 9 and 3 4 10: 5 comparisons",
                  merge_two<int>({2, 5, 9}, {3, 4, 10}, merged) == 5 && merged == std::vector<int>{2, 3, 4, 5, 9, 10});
    const auto eight = merge_sort<int>({6, 3, 8, 1, 7, 2, 5, 4});
    checks.report("8 numbers: 4 + 6 + 7 = 17 comparisons in 3 rounds; all pairs are 28",
                  eight.comparisons == std::vector<i64>{4, 6, 7} && eight.total == 17 && 8 * 7 / 2 == 28);
    bool limit = true;
    for (int n = 1; n <= 300; ++n) {
        const std::vector<int> x = numbers(rng, n, 0, 1000);
        const auto s = merge_sort(x);
        std::vector<int> y = x;
        std::sort(y.begin(), y.end());
        limit &= s.rounds.back()[0] == y && len(s.comparisons) == levels(n, 2) &&
                 s.total <= static_cast<i64>(n) * levels(n, 2);
        for (const i64 c : s.comparisons) limit &= c < n;
    }
    checks.report("merge sort is right, has log2(n) rounds, and every round needs fewer than n comparisons", limit);
    checks.report("8! = 40,320 orders, more than 2^15 = 32,768: at least 16 comparisons",
                  factorial(8) == 40'320 && (1 << 15) == 32'768 && (1 << 16) >= 40'320);
    bool half_of_the_factors = true;
    for (int n = 2; n <= 150; ++n) half_of_the_factors &= factorial(n) >= std::pow(n / 2.0, n / 2.0);
    checks.report("n! ≥ (n/2)^(n/2) for n up to 150", half_of_the_factors);
    std::vector<double> scores(1'000'000);
    Random one(1);
    for (double& s : scores) s = one.random();
    const Best best = best_k(scores, 10);
    std::vector<double> top = scores;
    const i64 sorting = merge_sort(scores, false).total;
    std::partial_sort(top.begin(), top.begin() + 10, top.end(), std::greater<>());
    top.resize(10);
    checks.report("the best 10 of a million: 1,000,583 comparisons with a heap, 18.7 million by sorting",
                  best.kept == top && best.comparisons == 1'000'583 && near(sorting / 1e6, 18.7, 0.05),
                  f("{:,} and {:,}", best.comparisons, sorting));
    double harmonic = 0;
    for (int i = 11; i <= 1'000'000; ++i) harmonic += 1.0 / i;
    checks.report("131 scores entered the heap; about 125 are expected",
                  best.entered == 131 && near(10 + 10 * harmonic, 125, 1), f("{:.1f}", 10 + 10 * harmonic));
    checks.report("each of the other 999,990 scores must lose once, so the heap is close to the least possible",
                  best.comparisons >= 999'990 && static_cast<double>(best.comparisons) / 999'990 < 1.001);
    bool insertion = true;
    for (int n = 0; n <= 16; ++n) {
        std::vector<int> x = numbers(rng, n, 0, 99), y = x, falling(static_cast<std::size_t>(n));
        std::sort(y.begin(), y.end());
        std::iota(falling.rbegin(), falling.rend(), 0);
        insertion &= insertion_sort(x) <= n * (n - 1) / 2 && x == y && insertion_sort(falling) == n * (n - 1) / 2;
    }
    checks.report("insertion sort is right, and needs up to n(n − 1)/2 comparisons: 120 for 16 numbers",
                  insertion && 16 * 15 / 2 == 120);
    std::vector<double> rising(10'000);
    std::iota(rising.begin(), rising.end(), 0.0);
    const Best all_enter = best_k(rising, 10);
    checks.report("worst case: every score enters, and each costs at most 1 + 2 · log2(10) comparisons",
                  all_enter.entered == 10'000 &&
                      static_cast<double>(all_enter.comparisons) <= 10'000 * (1 + 2 * std::log2(10.0)));
    bool many = true, almost = true;
    for (int run = 0; run < 200; ++run) {
        Runs<int> runs(static_cast<std::size_t>(pick(rng, 1, 9)));
        std::vector<int> all;
        for (auto& r : runs) {
            r = numbers(rng, pick(rng, 0, 12), 0, 99);
            std::sort(r.begin(), r.end());
            all.insert(all.end(), r.begin(), r.end());
        }
        std::sort(all.begin(), all.end());
        i64 c = 0;
        many &= merge_many(runs, &c) == all &&
                c <= (2 * len(all) + len(runs)) * static_cast<i64>(std::log2(len(runs)));  // 2 comparisons per level
        // a list in which nobody is more than k places away from the right place, sorted with a heap of k + 1
        const int k = pick(rng, 1, 5);
        std::vector<int> x = numbers(rng, 40, 0, 1000);
        std::sort(x.begin(), x.end());
        const std::vector<int> right = x;
        for (int b = 0; b < 40; b += k + 1) {
            std::span<int> group(x.data() + b, static_cast<std::size_t>(std::min(k + 1, 40 - b)));
            rng.shuffle(group);
        }
        Heap<int> h;
        std::vector<int> out;
        for (const int e : x) {
            h.push(e);
            if (h.size() > static_cast<std::size_t>(k)) {
                out.push_back(h.top());
                h.pop();
            }
        }
        for (; h.size() > 0; h.pop()) out.push_back(h.top());
        almost &= out == right;
    }
    checks.report("a heap merges many lists, and sorts a list that is almost sorted with k + 1 entries",
                  many && almost);
    checks.report(
        "1.8 million jumps take 5 hours, reading 12.5 GB takes a minute, with almost 900 times as many entries",
        near(1.8e6 * 0.010 / 3600, 5) && near(12.5e9 / 200e6, 62.5) && near(12.5e9 / 8 / 1.8e6, 868, 1));
    bool documents = true;
    for (int run = 0; run < 300; ++run) {
        std::vector<std::vector<double>> shards(4);
        std::vector<double> all, sent;
        for (int i = 0; i < 60; ++i) {
            all.push_back(rng.random());
            shards[static_cast<std::size_t>(pick(rng, 0, 3))].push_back(all.back());
        }
        for (const auto& s : shards)
            for (const double x : best_k(s, 10).kept) sent.push_back(x);
        documents &= best_k(sent, 10).kept == best_k(all, 10).kept;
    }
    std::map<char, int> server1 = {{'x', 10}, {'y', 9}}, server2 = {{'z', 10}, {'y', 9}};
    checks.report("the best 10 of each part contain the best 10 of all documents, but sums fail: y has 18",
                  documents && server1['y'] + server2['y'] == 18 && 18 > 10);
    checks.report("your turn: 6 rounds, 384 million; 26 rounds, 1.66 billion",
                  levels(64, 2) == 6 && 6 * 64 == 384 && levels(64e6, 2) == 26 && near(26 * 64e6 / 1e9, 1.66, 0.005) &&
                      near(26 / 6.0, 4, 0.4));

    // ================================================================ 6
    checks.section("6. Remember instead of recompute");
    checks.report("4 tokens: 10 against 4; 8 tokens: 36; 1,000 tokens: 500,500",
                  1 + 2 + 3 + 4 == 10 && 8 * 9 / 2 == 36 && 1000 * 1001 / 2 == 500'500);
    checks.report("7 billion weights (32 layers, 4,096 numbers of 2 bytes): half a megabyte per token",
                  2 * 32 * 4096 * 2 == 524'288 && near(1000 * 524'288 / 1e9, 0.5, 0.03));
    std::vector<Matrix> weights(6, Matrix(4, std::vector<double>(4)));
    for (Matrix& w : weights)
        for (auto& row : w)
            for (double& x : row) x = rng.uniform(-1, 1);
    Matrix tokens(7, std::vector<double>(4));
    for (auto& row : tokens)
        for (double& x : row) x = rng.uniform(-1, 1);
    const std::vector<Matrix> full = keys_and_values(tokens, weights);
    bool same = true;
    for (std::size_t t = 1; t <= 7; ++t) {
        const std::vector<Matrix> part =
            keys_and_values(Matrix(tokens.begin(), tokens.begin() + static_cast<std::ptrdiff_t>(t)), weights);
        for (std::size_t m = 0; m < full.size(); ++m)
            for (std::size_t s = 0; s < t; ++s)
                for (std::size_t d = 0; d < 4; ++d) same &= near(part[m][s][d], full[m][s][d], 1e-12);
    }
    checks.report("a tiny model: later tokens never change the keys and values of earlier ones", same);
    i64 pairs = 0;
    for (i64 m = 1; m <= 1000; ++m) pairs += m * (m + 1) / 2;
    checks.report("comparisons for 1,000 tokens without a cache: 167 million", pairs == 167'167'000);
    i64 calls = 0;
    checks.report("sytem and system: distance 1, 5,479 calls, 42 cells",
                  edit_distance_forgetful("sytem", 5, "system", 6, calls) == 1 && calls == 5479 &&
                      edit_table("sytem", "system")[5][6] == 1 && 6 * 7 == 42 && calls_without_memory(5, 6) == 5479);
    checks.report("two words of 20 letters: 441 cells against 3.9e14 calls",
                  21 * 21 == 441 && near(calls_without_memory(20, 20) / 1e14, 3.9, 0.05),
                  f("{:.3g}", calls_without_memory(20, 20)));
    bool distance = true;
    for (int run = 0; run < 60; ++run) {
        std::string a, b;
        for (int i = pick(rng, 0, 4); i > 0; --i) a += rng.choice("ab");
        for (int i = pick(rng, 0, 4); i > 0; --i) b += rng.choice("ab");
        distance &= edit_table(a, b)[a.size()][b.size()] == steps_between(a, b, "ab");
    }
    checks.report("the table agrees with trying all words that are 1, 2, 3, ... steps away", distance);
    std::vector<double> q(128), x(128);
    for (double& e : q) e = rng.uniform(-1, 1);
    for (double& e : x) e = rng.uniform(-1, 1);
    double by_table = 0, direct = 0;
    int look_ups = 0;
    for (std::size_t part = 0; part < 128; part += 8) {
        by_table += std::inner_product(q.begin() + static_cast<std::ptrdiff_t>(part),
                                       q.begin() + static_cast<std::ptrdiff_t>(part + 8),
                                       x.begin() + static_cast<std::ptrdiff_t>(part), 0.0);
        ++look_ups;
    }
    for (std::size_t i = 0; i < 128; ++i) direct += q[i] * x[i];
    checks.report("a dot product of 128 numbers is a sum of 16 partial products",
                  look_ups == 16 && near(by_table, direct, 1e-12));
    checks.report("10! = 3,628,800 orders, 2^10 = 1,024 sets", factorial(10) == 3'628'800 && (1 << 10) == 1024);
    std::vector<int> uses, recent, distances;
    for (int i = 0; i < 3000; ++i) {
        uses.push_back(std::min(pick(rng, 0, 30), pick(rng, 0, 30)));
        distances.push_back(stack_distance(recent, uses.back()));
    }
    bool every_size = true;
    for (int room = 1; room <= 32; ++room) {
        std::vector<int> cache;  // least recently used at the end
        int hits = 0, by_distance = 0;
        for (const int u : uses) {
            const auto it = std::find(cache.begin(), cache.end(), u);
            if (it != cache.end()) {
                ++hits;
                cache.erase(it);
            } else if (len(cache) == room)
                cache.pop_back();
            cache.insert(cache.begin(), u);
        }
        for (const int d : distances) by_distance += d > 0 && d <= room;
        every_size &= hits == by_distance;
    }
    checks.report("one pass with stack distances gives the hits of an LRU cache of every size", every_size);
    bool viterbi = true;
    for (int run = 0; run < 50; ++run) {
        constexpr std::size_t R = 3, T = 6;
        std::array<std::array<double, R>, R> step{};
        std::array<std::array<double, R>, T> fit{};
        for (auto& row : step)
            for (double& p : row) p = rng.random();
        for (auto& row : fit)
            for (double& p : row) p = rng.random();
        std::array<double, R> best_end = fit[0];
        for (std::size_t t = 1; t < T; ++t) {
            std::array<double, R> next{};
            for (std::size_t j = 0; j < R; ++j)
                for (std::size_t i = 0; i < R; ++i) next[j] = std::max(next[j], best_end[i] * step[i][j] * fit[t][j]);
            best_end = next;
        }
        double by_listing = 0;
        for (int code = 0; code < 729; ++code) {  // all 3^6 paths
            std::array<std::size_t, T> road{};
            for (int c = code, t = 0; t < static_cast<int>(T); ++t, c /= 3)
                road[static_cast<std::size_t>(t)] = static_cast<std::size_t>(c % 3);
            double p = fit[0][road[0]];
            for (std::size_t t = 1; t < T; ++t) p *= step[road[t - 1]][road[t]] * fit[t][road[t]];
            by_listing = std::max(by_listing, p);
        }
        viterbi &= near(*std::max_element(best_end.begin(), best_end.end()), by_listing, 1e-12);
    }
    checks.report("the best path that ends at each road gives the best path of all", viterbi);
    checks.report("the crawler: 610,000 candidates (4.9 MB) with 4 tables, 47 with 20; a fifth of the memory",
                  near(4 * 1e10 / 65'536, 610'000, 500) && near(4 * 1e10 / 65'536 * 8 / 1e6, 4.9, 0.05) &&
                      near(20 * 1e10 / std::exp2(32.0), 47, 0.5) && 5 * 320 == 1600);
    int fewest_kept = INT_MAX;
    for (int every = 1; every <= 36; ++every) fewest_kept = std::min(fewest_kept, (36 + every - 1) / every + every);
    checks.report("36 layers: 6 + 6 = 12 outputs are the fewest; one more forward pass is a third more work",
                  fewest_kept == 12 && near(2.0 / 6, 1.0 / 3));
    i64 without = 0;
    for (int t = 0; t < 400; ++t) without += 2000 + t;
    checks.report("your turn: 879,800 tokens against 2,399, 367 times",
                  without == 879'800 && 2000 + 399 == 2399 && near(879'800 / 2399.0, 367, 0.5));

    // ================================================================ 7
    checks.section("7. Greedy choices");
    const Post a{"A", 6, 10}, b{"B", 4, 2}, c{"C", 3, 3};
    checks.report("A first: 108 people, B first: 80",
                  people_reached({a, b}) == 108 && people_reached({b, a}) == 80 && 108 - 4 * 10 + 6 * 2 == 80);
    checks.report("the six orders: 153, 159, 125, 113, 147, 119",
                  people_reached({a, b, c}) == 153 && people_reached({a, c, b}) == 159 &&
                      people_reached({b, a, c}) == 125 && people_reached({b, c, a}) == 113 &&
                      people_reached({c, a, b}) == 147 && people_reached({c, b, a}) == 119);
    bool smith = true;
    for (int run = 0; run < 300; ++run) {
        std::vector<Post> p;
        for (int i = pick(rng, 2, 6); i > 0; --i)
            p.push_back({"", static_cast<double>(pick(rng, 1, 20)), static_cast<double>(pick(rng, 1, 12))});
        smith &= near(people_reached(by_smith(p)), best_order(p), 1e-9);
    }
    checks.report("Smith's rule is the best of all orders (300 random lists of 2 to 6 posts)", smith);
    checks.report("the drivers: 1 + 10 = 11 minutes against 2 + 2 = 4", 1 + 10 == 11 && 2 + 2 == 4);
    checks.report("4, 5, 5, 6 into boxes of 10: 3 boxes; largest first: 2",
                  first_fit({4, 5, 5, 6}, 10).size() == 3 && first_fit({6, 5, 5, 4}, 10).size() == 2);
    bool twice_at_most = true, one_half = true;
    for (int run = 0; run < 2000; ++run) {
        const std::vector<int> items = numbers(rng, pick(rng, 1, 8), 1, 10);
        const int fewest = fewest_boxes(items, 10);
        const auto boxes = first_fit(items, 10);
        int half = 0;
        for (const auto& bx : boxes) half += std::accumulate(bx.begin(), bx.end(), 0) <= 5;
        one_half &= half <= 1;
        twice_at_most &= len(boxes) <= 2 * fewest;
    }
    checks.report("first box with room: at most one box is half full or less, never more than twice the best",
                  one_half && twice_at_most);
    checks.report("largest first is not always the best either: 5, 4, 3, 3, 3, 2 need 3 boxes instead of 2",
                  first_fit({5, 4, 3, 3, 3, 2}, 10).size() == 3 && fewest_boxes({5, 4, 3, 3, 3, 2}, 10) == 2);
    bool belady = true, deadlines = true, parts = true, pieces = true, idle = true;
    for (int run = 0; run < 150; ++run) {
        const std::vector<int> u = numbers(rng, 14, 0, 5);
        belady &= farthest_next_use(u, 3) == fewest_misses(u, 3);

        const std::vector<int> length = numbers(rng, 5, 1, 6);
        std::vector<int> due;
        for (int i = 0; i < 5; ++i) due.push_back(pick(rng, 3, 20));
        const auto meets_all = [&](const std::vector<int>& o) {
            int clock = 0;
            for (const int i : o) {
                clock += length[static_cast<std::size_t>(i)];
                if (clock > due[static_cast<std::size_t>(i)]) return false;
            }
            return true;
        };
        std::vector<int> earliest = {0, 1, 2, 3, 4};
        std::sort(earliest.begin(), earliest.end(),
                  [&](int i, int j) { return due[static_cast<std::size_t>(i)] < due[static_cast<std::size_t>(j)]; });
        bool possible = false;
        all_orders(5, [&](const std::vector<int>& o) { possible |= meets_all(o); });
        deadlines &= meets_all(earliest) == possible;

        std::vector<int> has(4, 0);  // 10 parts on 4 servers; the new shares are 3, 3, 2, 2 in some order
        for (int i = 0; i < 10; ++i) ++has[static_cast<std::size_t>(pick(rng, 0, 3))];
        std::vector<int> fullest = {0, 1, 2, 3};
        std::stable_sort(fullest.begin(), fullest.end(), [&](int i, int j) {
            return has[static_cast<std::size_t>(i)] > has[static_cast<std::size_t>(j)];
        });
        const auto moved = [&](int i, int j) {  // servers i and j get three parts
            int m = 0;
            for (int s = 0; s < 4; ++s) m += std::max(0, (s == i || s == j ? 3 : 2) - has[static_cast<std::size_t>(s)]);
            return m;
        };
        int fewest = INT_MAX;
        for (int i = 0; i < 4; ++i)
            for (int j = i + 1; j < 4; ++j) fewest = std::min(fewest, moved(i, j));
        parts &= moved(fullest[0], fullest[1]) == fewest;

        const std::vector<int> sentence = numbers(rng, 12, 1, 9);
        int greedy_pieces = 1, used = 0;
        for (const int s : sentence) {
            if (used + s > 12) {
                ++greedy_pieces;
                used = 0;
            }
            used += s;
        }
        std::vector<int> fewest_pieces(13, 99);
        fewest_pieces[0] = 0;
        for (int end = 1; end <= 12; ++end)
            for (int start = end, sum = 0; start >= 1 && (sum += sentence[static_cast<std::size_t>(start - 1)]) <= 12;
                 --start)
                fewest_pieces[static_cast<std::size_t>(end)] =
                    std::min(fewest_pieces[static_cast<std::size_t>(end)],
                             fewest_pieces[static_cast<std::size_t>(start - 1)] + 1);
        pieces &= greedy_pieces == fewest_pieces[12];

        const std::vector<int> tasks = numbers(rng, 7, 1, 9);
        idle &= next_idle_worker(tasks, 3) <= 2 * best_makespan(tasks, 3);
    }
    checks.report("the key that is needed farthest in the future: never more misses than the best plan", belady);
    checks.report("the earliest deadline first: meets all deadlines whenever some order does", deadlines);
    checks.report("the third part for the fullest servers: the fewest parts move", parts);
    checks.report("whole sentences until the piece is full: the fewest pieces", pieces);
    checks.report("the next idle worker: 3 instead of 2 for the tasks 1, 1, 2, and never worse than twice the best",
                  idle && next_idle_worker({1, 1, 2}, 2) == 3 && best_makespan({1, 1, 2}, 2) == 2);
    checks.report("knapsack: 7/6 is the best value per size, but 5 + 5 = 10 beats 7",
                  7 / 6.0 > 5 / 5.0 && 6 + 5 > 10 && 5 + 5 <= 10);
    const Text letters = {"a", "a", "a", "b", "a", "a", "b"};
    checks.report("aaabaab with two merges: 4 tokens by the most frequent pair, 3 are possible",
                  tokens_left(letters, 2, true) == 4 && tokens_left(letters, 2, false) == 3);
    checks.report("the most likely word first: 0.30, the best sentence 0.36",
                  near(0.6 * 0.5, 0.30) && near(0.4 * 0.9, 0.36));
    const std::vector<double> place = {0, -1, 4};  // 0 and 4 are connected only through -1
    checks.report("a walk to the nearest neighbour can get stuck", std::abs(place[1] - 4) > std::abs(place[0] - 4));
    bool pruned = true;
    for (int run = 0; run < 100; ++run) {
        std::vector<double> kept, all;
        int scored = 0;
        for (int i = 0; i < 300; ++i) {
            const double s = rng.random(), upper = s + 0.3 * rng.random();
            all.push_back(s);
            std::sort(kept.begin(), kept.end(), std::greater<>());
            if (kept.size() == 10 && upper <= kept.back()) continue;  // it cannot win
            ++scored;
            if (kept.size() < 10)
                kept.push_back(s);
            else
                kept.back() = std::max(kept.back(), s);
        }
        std::sort(kept.begin(), kept.end(), std::greater<>());
        pruned &= kept == best_k(all, 10).kept && scored < 300;
    }
    checks.report("skipping what cannot win never changes the best 10", pruned);
    checks.report("shortest first: 502 people, D first: 305", people_reached({{"E", 1, 2}, {"D", 100, 3}}) == 502 &&
                                                                  people_reached({{"D", 100, 3}, {"E", 1, 2}}) == 305);
    checks.report(
        "shortest first gives B, C, A, too; 150³ = 3.4 million; 14 − 6 = 8 months",
        b.minutes < c.minutes && c.minutes < a.minutes && near(150 * 150 * 150 / 1e6, 3.4, 0.03) && 14 - 6 == 8);
    const Post px{"X", 10, 5}, py{"Y", 1, 1}, pz{"Z", 12, 8};
    checks.report("your turn: X, Z, Y with 220 people; 240 and 229 with the other rules",
                  people_reached({px, pz, py}) == 220 && best_order({px, py, pz}) == 220 &&
                      people_reached({pz, px, py}) == 240 && people_reached({py, px, pz}) == 229);

    // ================================================================ 8
    checks.section("8. Limits of parallel speed-up");
    const auto minutes = [](double n) { return 5 + 95 / n; };
    checks.report("100, 52.5, 14.5, 5.95 and 5.095 minutes: 1, 1.9, 6.9, 16.8 and 19.6 times as fast",
                  minutes(1) == 100 && minutes(2) == 52.5 && near(minutes(10), 14.5) && near(minutes(100), 5.95) &&
                      near(minutes(1000), 5.095) && near(100 / minutes(2), 1.9, 0.05) &&
                      near(100 / minutes(10), 6.9, 0.05) && near(100 / minutes(100), 16.8, 0.05) &&
                      near(100 / minutes(1000), 19.6, 0.05) &&
                      near(100 / minutes(1000) - 100 / minutes(100), 2.8, 0.05));
    bool amdahl = true;
    for (int run = 0; run < 1000; ++run) {
        const double s = rng.uniform(0.001, 1), n = pick(rng, 1, 10'000);
        amdahl &= speed_up(n, s) < 1 / s && near(speed_up(1e12, s) * s, 1, 1e-6) &&
                  near(speed_up(n, s), speed_up_with_talk(n, s, 0), 1e-6);
    }
    checks.report("the speed-up is less than 1/s and comes as close to it as you like",
                  amdahl && near(speed_up(10, 0.05), 6.9, 0.01));
    checks.report("70% twice as fast: 0.65 of the time, 1.54 times as fast; for free: 3.3",
                  near(0.3 + 0.7 / 2, 0.65) && near(1 / 0.65, 1.54, 0.005) && near(1 / 0.3, 3.3, 0.04));
    checks.report("efficiency: 4.7 / 8 = 0.59; 10 seconds on 4 threads with 70%: 3.6 s",
                  near(4.7 / 8, 0.59, 5e-3) && near(10 / (4 * 0.7), 3.6, 0.03));
    bool talking = true;
    for (int n = 1; n <= 300; ++n)
        talking &= near(100 / (5 + 95.0 / n + 0.1 * (n - 1)), speed_up_with_talk(n, 0.05, 0.001), 1e-9);
    checks.report("the minutes with talking and the universal scalability law are the same formula", talking);
    checks.report("8, 32, 64 and 128 workers: 5.7, 9.0, 7.8 and 5.4 times",
                  near(speed_up_with_talk(8, 0.05, 0.001), 5.7, 0.05) &&
                      near(speed_up_with_talk(32, 0.05, 0.001), 9.0, 0.05) &&
                      near(speed_up_with_talk(64, 0.05, 0.001), 7.8, 0.05) &&
                      near(speed_up_with_talk(128, 0.05, 0.001), 5.4, 0.05));
    int peak = 1;
    for (int n = 1; n <= 2000; ++n)
        if (speed_up_with_talk(n, 0.05, 0.001) > speed_up_with_talk(peak, 0.05, 0.001)) peak = n;
    bool root = true;
    for (int run = 0; run < 200; ++run) {
        const double s = rng.uniform(0.01, 0.5), k = rng.uniform(1e-4, 0.01), n = std::sqrt((1 - s) / k);
        for (const double other : {0.8, 0.95, 1.05, 1.3})
            root &= speed_up_with_talk(n, s, k) > speed_up_with_talk(n * other, s, k);
    }
    checks.report("the best number of workers is 31, and √((1 − σ)/κ) in general",
                  peak == 31 && near(std::sqrt(950.0), 31, 0.2) && root);
    checks.report("the arithmetic catches up with the reading at 156 users", near(reading / arithmetic, 156, 0.01));
    const double cache_of_a_token =
        2.0 * 32 * 4096 * 2 / 2e12;  // seconds to read the keys and values of one token (LLaMA-2, 7 billion weights)
    checks.report(
        "the KV cache of 1,000 tokens: 0.26 ms, more than the arithmetic; the memory decides from 172 tokens per user "
        "on",
        near(1000 * cache_of_a_token * 1000, 0.26, 0.005) && 1000 * cache_of_a_token > arithmetic &&
            172 * cache_of_a_token > arithmetic && 171 * cache_of_a_token < arithmetic);
    checks.report("272 look-ups with 153 fingerprints: 42,000 comparisons, 240 times fewer than 10 million",
                  near(272 * 153, 42'000, 400) && near(10e6 / (272 * 153), 240, 1) && near(10e6 / 65'536, 153, 0.5) &&
                      16 * 17 == 272);
    checks.report("1,000 machines with their own data: 95,005 minutes in 100, 950 times",
                  1000 * 95 + 5 == 95'005 && near(95'005 / 100.0, 950, 0.1));
    checks.report("your turn: 1.25 and 1.67 times", near(1 / 0.8, 1.25) && near(1 / (0.2 + 0.4), 1.67, 0.004));

    // ================================================================ 9
    checks.section("9. Mixed practice and interview check");
    checks.report(
        "1: 20 looks. 2: 1,023 copies, 2,023 steps, 2.02 per append",
        looks_needed(1'000'000) == 20 && append_all(1000, twice).copied == 1023 && near(2023 / 1000.0, 2.02, 0.004));
    checks.report("3: 66,795 numbers, 183 times 365. 4: 1,000,000 against 125,000",
                  365 * 366 / 2 == 66'795 && near(66'795 / 365.0, 183) && 2000 * 500 == 1'000'000 &&
                      (500 + 2000) * 50 == 125'000);
    double records = 0;
    for (int run = 0; run < 4000; ++run) {
        double best_so_far = -1;
        for (int i = 0; i < 1000; ++i)
            if (const double s = rng.random(); s > best_so_far) {
                best_so_far = s;
                records += 1 / 4000.0;
            }
    }
    double h = 0;
    for (int i = 1; i <= 1000; ++i) h += 1.0 / i;
    checks.report("5: the best so far changes 7.5 times in 1,000 random tries",
                  near(h, 7.5, 0.02) && near(records, h, 0.2), f("{:.2f} simulated, {:.3f} exact", records, h));
    checks.report("6: 2^20 < 2^21 < 3 million < 2^22: 22 questions",
                  (1 << 21) < 3'000'000 && 3'000'000 < (1 << 22) && looks_needed(3e6 - 1) == 22);
    checks.report("7: 160 results, and 160,160 for page 1,001", 16 * 10 == 160 && 16 * 10'010 == 160'160);
    std::vector<int> coins = {0};
    for (int n = 1; n <= 6; ++n) {
        int fewest = 99;
        for (const int coin : {1, 3, 4})
            if (n >= coin) fewest = std::min(fewest, coins[static_cast<std::size_t>(n - coin)] + 1);
        coins.push_back(fewest);
    }
    checks.report("8: coins for 1 to 6 cents: 1, 2, 1, 1, 2, 2; the largest coin first needs 3",
                  coins == std::vector<int>{0, 1, 2, 1, 1, 2, 2} && 4 + 1 + 1 == 6);
    checks.report("9: 4 times as fast with 8 threads: 1/7 cannot be divided; 5.1 times with 16",
                  near(speed_up(8, 1.0 / 7), 4, 1e-12) && near(speed_up(16, 1.0 / 7), 5.1, 0.02));
    checks.report("a tree with 200 keys per page: log200 of a billion = 3.9",
                  near(std::log(1e9) / std::log(200.0), 3.9, 0.02));

    return checks.finish();
}
