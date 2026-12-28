/// Checks every formula and every number of sets_orders/README.md: by hand, by listing all cases, or
/// by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <numeric>
#include <set>

#include "common/check.hpp"
#include "common/hash.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "common/text.hpp"
#include "sets_orders/copies.hpp"
#include "sets_orders/history.hpp"

using namespace lab;
using namespace sets_orders;

namespace {

using Set = std::set<int>;

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

Set unite(const Set& a, const Set& b) {
    Set out = a;
    out.insert(b.begin(), b.end());
    return out;
}
Set common(const Set& a, const Set& b) {
    Set out;
    for (const int x : a)
        if (b.count(x)) out.insert(x);
    return out;
}
Set without(const Set& a, const Set& b) {
    Set out;
    for (const int x : a)
        if (!b.count(x)) out.insert(x);
    return out;
}
bool inside(const Set& a, const Set& b) { return std::includes(b.begin(), b.end(), a.begin(), a.end()); }

/// The elements of a bit mask: bit k set means that k is in the set.
Set members(unsigned mask) {
    Set out;
    for (int k = 0; k < 16; ++k)
        if (mask >> k & 1u) out.insert(k);
    return out;
}

// ---------------------------------------------------------------- 1. sets

void check_sets(Checks& checks) {
    checks.section("1. Sets and their operations");
    const Set O = {1, 2, 3, 4, 5}, E = {2, 3, 4, 5, 9};
    checks.report("the four results of the table", unite(O, E) == Set{1, 2, 3, 4, 5, 9} &&
                                                       common(O, E) == Set{2, 3, 4, 5} && without(O, E) == Set{1} &&
                                                       without(E, O) == Set{9});
    bool size = true, equal = true, filter = true, bits = true, adds_up = true;
    for (unsigned a = 0; a < 64; ++a)
        for (unsigned b = 0; b < 64; ++b) {
            const Set A = members(a), B = members(b);
            size &= unite(A, B).size() == A.size() + B.size() - common(A, B).size();
            equal &= (A == B) == (without(A, B).empty() && without(B, A).empty());
            filter &= inside(common(A, B), A);
            bits &= members(a | b) == unite(A, B) && members(a & b) == common(A, B) &&
                    members(a & ~b) == without(A, B) && ((a & b) == a) == inside(A, B);
            adds_up &= (unite(A, B).size() == A.size() + B.size()) == common(A, B).empty();
        }
    checks.report("|A ∪ B| = |A| + |B| − |A ∩ B| for all 4,096 pairs of sets", size && unite(O, E).size() == 6);
    checks.report("sets are equal exactly when both differences are empty", equal);
    checks.report("T ∩ F is always a subset of T", filter);
    checks.report("| is the union, & the intersection, (a & b) == a the subset test", bits);
    checks.report("sizes add up exactly when nothing is shared", adds_up);
    bool meet = true;
    for (unsigned a = 0; a < 32; ++a)
        for (unsigned b = 0; b < 32; ++b)
            if (members(a).size() == 3 && members(b).size() == 3) meet &= !common(members(a), members(b)).empty();
    checks.report("two groups of 3 out of 5 servers always share one", meet);
    Set monday, tuesday;
    for (int k = 0; k < 100; ++k) monday.insert(k);
    for (int k = 70; k < 150; ++k) tuesday.insert(k);
    checks.report("100 and 80 visitors, 30 on both days: 150",
                  tuesday.size() == 80 && common(monday, tuesday).size() == 30 && unite(monday, tuesday).size() == 150);
    std::array<int, 4> shard{};
    for (int k = 1; k <= 12; ++k) ++shard[crc32("user" + std::to_string(k)) % 4];
    checks.report("the 12 users of the picture: 2 + 4 + 2 + 4", shard == std::array<int, 4>{2, 4, 2, 4});
    checks.report("Jaccard index of O and E: 4 / 6 = 0.67",
                  near(static_cast<double>(common(O, E).size()) / static_cast<double>(unite(O, E).size()), 0.67, 5e-3));
    const std::vector<std::string> p = split("the cat the"), q = split("the the the");
    std::size_t shared = 0;
    for (const std::string& w : std::set<std::string>(p.begin(), p.end()))
        shared +=
            static_cast<std::size_t>(std::min(std::count(p.begin(), p.end(), w), std::count(q.begin(), q.end(), w)));
    checks.report("two texts share 2 words", shared == 2);
    const auto first_missing = [](const Set& done, int from) {
        while (done.count(from)) ++from;
        return from;
    };
    checks.report("smallest missing number: 102, and 42 in the practice",
                  first_missing({100, 101, 103}, 100) == 102 && first_missing({40, 41, 43, 44, 46}, 40) == 42);
    // An LRU cache is a list, last used first, cut to its size.
    Random rng(0);
    bool nested = true;
    for (int run = 0; run < 50; ++run) {
        std::vector<int> small, large;
        const auto use = [](std::vector<int>& cache, int key, std::size_t room) {
            std::erase(cache, key);
            cache.insert(cache.begin(), key);
            if (cache.size() > room) cache.pop_back();
        };
        for (int t = 0; t < 200; ++t) {
            const int key = static_cast<int>(rng.below(6));
            use(small, key, 2);
            use(large, key, 3);
            nested &= inside(Set(small.begin(), small.end()), Set(large.begin(), large.end()));
        }
    }
    checks.report("an LRU cache for 3 keys always holds what one for 2 keys holds", nested);
    checks.report("your turn: 30, 20 and 1,020",
                  1000 - 970 == 30 && 990 - 970 == 20 && 1000 + 990 - 970 == 1020 && 970 + 30 + 20 == 1020);
}

// ---------------------------------------------------------------- 2. relations

std::string normal_form(const std::string& url) {
    const std::string whole = url.substr(0, url.find('#'));
    const std::size_t path = whole.find('/', whole.find("//") + 2);
    return replace_all(lower(whole.substr(0, path)), ":80", "") + whole.substr(path);
}

void check_relations(Checks& checks) {
    checks.section("2. Relations and equivalence");
    std::map<std::string, int> classes;
    for (const char* u : {"http://Example.com/a", "HTTP://example.com:80/a", "http://example.com/a#top",
                          "http://example.com/b", "http://EXAMPLE.com/b"})
        ++classes[normal_form(u)];
    checks.report("five addresses, two pages, with 3 and 2 members",
                  classes == std::map<std::string, int>{{"http://example.com/a", 3}, {"http://example.com/b", 2}} &&
                      normal_form("HTTP://Example.com:80/a") == "http://example.com/a");

    // Every relation on four things is a table of 16 yes/no entries. Try all 65,536 of them.
    int equivalences = 0;
    bool same = true;
    for (unsigned r = 0; r < 65536; ++r) {
        const auto rel = [&](int a, int b) { return (r >> (4 * a + b) & 1u) != 0; };
        bool rules = true;
        for (int a = 0; a < 4; ++a) {
            rules &= rel(a, a);
            for (int b = 0; b < 4; ++b) {
                rules &= !rel(a, b) || rel(b, a);
                for (int c = 0; c < 4; ++c) rules &= !(rel(a, b) && rel(b, c)) || rel(a, c);
            }
        }
        // Partition: a is in its own class, and two classes are equal or have nothing in common.
        std::array<Set, 4> cls;
        for (int a = 0; a < 4; ++a)
            for (int b = 0; b < 4; ++b)
                if (rel(a, b)) cls[static_cast<std::size_t>(a)].insert(b);
        bool partition = true;
        for (std::size_t a = 0; a < 4; ++a) {
            partition &= cls[a].count(static_cast<int>(a)) == 1;
            for (std::size_t b = 0; b < 4; ++b) partition &= cls[a] == cls[b] || common(cls[a], cls[b]).empty();
        }
        equivalences += rules;
        same &= rules == partition;
    }
    checks.report("all 65,536 relations on 4 things: the three rules hold exactly when the classes are a partition",
                  same, f("{} equivalences", equivalences));

    using Version = std::map<int, std::string>;
    const Version v1 = {{1, "id"}, {3, "email"}}, v2 = {{1, "id"}}, v3 = {{1, "id"}, {3, "phone"}};
    const auto works = [](const Version& a, const Version& b) {
        for (const auto& [number, meaning] : a)
            if (b.count(number) && b.at(number) != meaning) return false;
        return true;
    };
    checks.report("versions 1, 2, 3: neighbours work together, 1 and 3 do not",
                  works(v1, v2) && works(v2, v3) && !works(v1, v3));
    checks.report("16^5 = 1,048,576 beginnings, about 954 leaked passwords each",
                  std::pow(16, 5) == 1048576 && near(1e9 / 1048576, 954, 0.5));
    // A 3 x 3 picture without symmetry: turning it and mirroring it gives 8 different pictures.
    std::set<std::string> versions, names;
    std::vector<std::string> all;
    const auto turned = [](const std::string& s) {
        return std::string{s[6], s[3], s[0], s[7], s[4], s[1], s[8], s[5], s[2]};
    };
    const auto mirrored = [](const std::string& s) {
        return std::string{s[2], s[1], s[0], s[5], s[4], s[3], s[8], s[7], s[6]};
    };
    const auto eight = [&](std::string s) {
        std::vector<std::string> out;
        for (int k = 0; k < 4; ++k) {
            out.push_back(s);
            out.push_back(mirrored(s));
            s = turned(s);
        }
        return out;
    };
    for (const std::string& s : eight("abcdefghi")) {
        const auto e = eight(s);
        versions.insert(s);
        names.insert(*std::min_element(e.begin(), e.end()));
    }
    checks.report("a picture has 4 · 2 = 8 versions, and the smallest of the 8 is the same for all of them",
                  versions.size() == 8 && names.size() == 1);
    checks.report("towns at 0, 8 and 16 km: near, near, not near", 8 <= 10 && 16 - 8 <= 10 && 16 - 0 > 10);
}

// ---------------------------------------------------------------- 3. total orders

struct Post {
    int time, id;
};
/// All ids in the order in which pages of `size` posts show them, newest first.
std::vector<int> read_pages(std::vector<Post> posts, int size, bool with_id) {
    std::sort(posts.begin(), posts.end(),
              [](const Post& a, const Post& b) { return std::pair(a.time, a.id) > std::pair(b.time, b.id); });
    std::vector<int> shown;
    std::pair<int, int> cursor = {1 << 20, 0};
    while (true) {
        int n = 0;
        std::pair<int, int> last = cursor;
        for (const Post& p : posts) {
            const bool older = with_id ? std::pair(p.time, p.id) < cursor : p.time < cursor.first;
            if (older && n < size) {
                shown.push_back(p.id);
                last = {p.time, p.id};
                ++n;
            }
        }
        if (n == 0) return shown;
        cursor = last;
    }
}

void check_total_orders(Checks& checks) {
    checks.section("3. Total orders");
    const std::vector<Post> six = {{1005, 7}, {1004, 6}, {1004, 5}, {1004, 4}, {1003, 3}, {1002, 2}};
    checks.report("the cursor (time) loses post 4, the cursor (time, id) loses nothing",
                  read_pages(six, 3, false) == std::vector<int>{7, 6, 5, 3, 2} &&
                      read_pages(six, 3, true) == std::vector<int>{7, 6, 5, 4, 3, 2});
    // "10:04 or older" instead: the pages 2, 3 and 4 are all the same.
    std::vector<int> or_older;
    for (int page = 0, time = 1 << 20; page < 4; ++page) {
        int n = 0, last = time;
        for (const Post& p : six)
            if (p.time <= time && n < 3) {
                or_older.push_back(p.id);
                last = p.time;
                ++n;
            }
        time = last;
    }
    checks.report("the cursor \"this time or older\" shows 6, 5, 4 again and again",
                  or_older == std::vector<int>{7, 6, 5, 6, 5, 4, 6, 5, 4, 6, 5, 4});
    Random rng(1);
    bool complete = true;
    int lossy = 0;
    for (int run = 0; run < 300; ++run) {
        std::vector<Post> posts;
        for (int id = 1; id <= 30; ++id) posts.push_back({static_cast<int>(rng.below(8)), id});
        std::vector<int> ids = read_pages(posts, 4, true);
        std::sort(ids.begin(), ids.end());
        std::vector<int> every(30);
        std::iota(every.begin(), every.end(), 1);
        complete &= ids == every;
        lossy += read_pages(posts, 4, false).size() < 30;
    }
    checks.report("300 random lists: pairs show every post exactly once", complete,
                  f("a time alone loses posts in {} of them", lossy));

    using Pair = std::pair<int, int>;
    std::vector<Pair> grid;
    for (int a = 0; a < 4; ++a)
        for (int b = 0; b < 4; ++b) grid.push_back({a, b});
    const auto less = [](const Pair& x, const Pair& y) {
        return x.first < y.first || (x.first == y.first && x.second < y.second);
    };
    bool one = true, chains = true, standard = true;
    for (const Pair& x : grid)
        for (const Pair& y : grid) {
            one &= x == y ? !less(x, y) : less(x, y) != less(y, x);
            standard &= less(x, y) == (x < y);
            for (const Pair& z : grid) chains &= !(less(x, y) && less(y, z)) || less(x, z);
        }
    checks.report("pairs: one always comes first, chains work, and std::pair agrees", one && chains && standard);
    std::vector<Pair> index;
    for (int day = 1; day <= 8; ++day)
        for (int customer = 1; customer <= 5; ++customer) index.push_back({customer, day});
    std::sort(index.begin(), index.end());
    const auto pieces = [&](const std::function<bool(const Pair&)>& wanted) {
        int n = 0;
        for (std::size_t i = 0; i < index.size(); ++i) n += wanted(index[i]) && (i == 0 || !wanted(index[i - 1]));
        return n;
    };
    checks.report("customer 3 is one piece of the index, day 3 is 5 pieces",
                  pieces([](const Pair& p) { return p.first == 3; }) == 1 &&
                      pieces([](const Pair& p) { return p.second == 3; }) == 5);
    const auto apart = [](std::vector<std::string> names, const std::string& a, const std::string& b) {
        std::sort(names.begin(), names.end());
        return std::abs(std::find(names.begin(), names.end(), a) - std::find(names.begin(), names.end(), b));
    };
    checks.report("host names written backwards bring one site together",
                  apart({"www.cnn.com", "edition.cnn.com", "www.bbc.com", "mail.example.org"}, "www.cnn.com",
                        "edition.cnn.com") > 1 &&
                      apart({"com.cnn.www", "com.cnn.edition", "com.bbc.www", "org.example.mail"}, "com.cnn.www",
                            "com.cnn.edition") == 1);
    checks.report("as text, 10 comes before 9, but 09 before 10",
                  std::string("10") < std::string("9") && std::string("09") < std::string("10"));
    std::vector<std::pair<int, std::string>> counts = {{7, "th"}, {9, "he"}, {9, "at"}, {2, "zz"}};
    const auto best = std::min_element(counts.begin(), counts.end(), [](const auto& x, const auto& y) {
        return std::pair(-x.first, x.second) < std::pair(-y.first, y.second);
    });
    checks.report("smallest (−count, pair): the largest count, then the first pair", best->second == "at");

    // A cache that accepts only a larger version, for every order of arrival.
    std::vector<int> versions = {1, 2, 3, 4};
    bool newest = true;
    do {
        int cached = 0;
        for (const int v : versions)
            if (v > cached) cached = v;
        newest &= cached == 4;
    } while (std::next_permutation(versions.begin(), versions.end()));
    checks.report("versions 1 to 4 in all 24 orders: the cache ends with 4", newest);
    // Two transactions read x and write x + 1. All mixtures of read1, write1, read2, write2.
    std::map<int, int> results;
    std::vector<int> steps = {0, 0, 1, 1};
    do {
        int x = 0;
        std::array<int, 2> seen{}, done{};
        for (const int t : steps) {
            const std::size_t i = static_cast<std::size_t>(t);
            if (done[i]++ == 0)
                seen[i] = x;
            else
                x = seen[i] + 1;
        }
        ++results[x];
    } while (std::next_permutation(steps.begin(), steps.end()));
    checks.report("two increments: one after the other gives 2, mixed steps can give 1",
                  results == std::map<int, int>{{1, 4}, {2, 2}}, "4 of the 6 mixtures lose one");
    double low = 1, high = 2;
    int inserted = 0;
    while (true) {
        const double middle = (low + high) / 2;
        if (!(low < middle && middle < high)) break;
        high = middle;
        ++inserted;
    }
    checks.report("a double has room for 52 insertions just behind 1", inserted == 52);
    const std::vector<int> queue = {1, 3, 2, 4};
    int wrong = 0, pairs = 0;
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = i + 1; j < 4; ++j) {
            ++pairs;
            wrong += queue[i] > queue[j];
        }
    checks.report("1, 3, 2, 4: 1 of 6 pairs is in the wrong order", wrong == 1 && pairs == 6);
    std::vector<std::pair<std::string, std::string>> cities = {
        {"IN", "Pune"}, {"DE", "Ulm"}, {"IN", "Agra"}, {"DE", "Bonn"}};
    std::sort(cities.begin(), cities.end());
    checks.report("your turn: Bonn, Ulm, Agra, Pune", cities[0].second == "Bonn" && cities[1].second == "Ulm" &&
                                                          cities[2].second == "Agra" && cities[3].second == "Pune");
}

// ---------------------------------------------------------------- 4. partial orders

void check_partial_orders(Checks& checks) {
    checks.section("4. Partial orders and happens-before");
    const History h = readme_history();
    const std::map<std::string, Clock> table = {{"a1", {1, 0, 0}}, {"a2", {2, 0, 0}}, {"a3", {3, 3, 3}},
                                                {"b1", {0, 1, 0}}, {"b2", {1, 2, 0}}, {"b3", {1, 3, 0}},
                                                {"c1", {0, 0, 1}}, {"c2", {1, 3, 2}}, {"c3", {1, 3, 3}}};
    bool ok = h.size() == 9;
    for (const Event& e : h.events) ok &= table.at(e.name()) == e.clock;
    checks.report("the nine clocks of the picture", ok);
    const auto by_arrows = [&](const char* a, const char* b) {
        const int x = h.find(a), y = h.find(b);
        return h.happened_before(x, y)   ? Relation::before
               : h.happened_before(y, x) ? Relation::after
                                         : Relation::concurrent;
    };
    checks.report("the five pairs: before, neither, before, neither, after",
                  by_arrows("a1", "b3") == Relation::before && by_arrows("a2", "b3") == Relation::concurrent &&
                      by_arrows("b1", "c3") == Relation::before && by_arrows("c1", "a2") == Relation::concurrent &&
                      by_arrows("a3", "c1") == Relation::after);
    checks.report("the past of c2: 1 event of A, 3 of B, 2 of C", h.count_past(h.find("c2")) == Clock{1, 3, 2});

    Random rng(2);
    i64 pairs = 0, concurrent = 0, looks_ordered = 0;
    bool counts = true, gapless = true, exact = true, shortcut = true, cuts = true, lamport = true;
    for (int run = 0; run < 200; ++run) {
        const History r = random_history(static_cast<int>(rng.randint(2, 5)), 24, rng);
        std::vector<int> number;  // Lamport's clock: one number per event
        for (int x = 0; x < r.size(); ++x) {
            const Event& e = r.events[x];
            number.push_back(std::max(e.previous < 0 ? 0 : number[e.previous], e.sender < 0 ? 0 : number[e.sender]) +
                             1);
            counts &= r.count_past(x) == e.clock;
            cuts &= r.consistent(e.clock);
            const std::vector<bool> past = r.past(x);
            for (int y = 0; y < r.size(); ++y)
                gapless &= past[y] == (r.events[y].number <= e.clock[r.events[y].server]);
        }
        for (int x = 0; x < r.size(); ++x)
            for (int y = 0; y < r.size(); ++y) {
                if (x == y) continue;
                const Clock &v = r.events[x].clock, &w = r.events[y].clock;
                const bool before = r.happened_before(x, y);
                const std::size_t own = static_cast<std::size_t>(r.events[x].server);
                ++pairs;
                exact &= before == (at_most(v, w) && v != w);
                shortcut &= before == (v[own] <= w[own]);
                lamport &= !before || number[x] < number[y];
                if (x < y && compare(v, w) == Relation::concurrent) {
                    ++concurrent;
                    looks_ordered += number[x] != number[y];
                }
            }
    }
    checks.report("200 random histories: every clock counts the past of its event", counts);
    checks.report("the past always contains the first events of a server, without a gap", gapless);
    checks.report("comparing the clocks is exactly \"happened before\"", exact, f("{:,} pairs", pairs));
    checks.report("the entry of the own server is enough", shortcut);
    checks.report("one number per event: right for causes, but it orders concurrent events too",
                  lamport && looks_ordered > 0,
                  f("{:,} of {:,} concurrent pairs get different numbers", looks_ordered, concurrent));
    int all = 0, good = 0;
    for (int a = 0; a <= 3; ++a)
        for (int b = 0; b <= 3; ++b)
            for (int c = 0; c <= 3; ++c) {
                ++all;
                good += h.consistent({a, b, c});
            }
    checks.report("64 cuts, 25 of them consistent", all == 64 && good == 25);
    checks.report("(1, 3, 1) is consistent, (1, 2, 2) is not; the past of an event always is",
                  h.consistent({1, 3, 1}) && !h.consistent({1, 2, 2}) && cuts);
    checks.report("carts: [2, 0] and [1, 1] concurrent, [1, 1] older than [2, 1]",
                  compare({2, 0}, {1, 1}) == Relation::concurrent && compare({1, 1}, {2, 1}) == Relation::before);
    const std::vector<Clock> stored = {{1, 0}, {2, 0}, {1, 1}};
    std::vector<Clock> kept;
    for (const Clock& v : stored)
        if (std::none_of(stored.begin(), stored.end(),
                         [&](const Clock& w) { return compare(v, w) == Relation::before; }))
            kept.push_back(v);
    checks.report("of [1, 0], [2, 0], [1, 1] the last two are kept", kept == std::vector<Clock>{{2, 0}, {1, 1}});
    checks.report("a task for 16 CPUs and 8 GB against 10 free CPUs and 160 GB: not comparable",
                  compare({16, 8}, {10, 160}) == Relation::concurrent);
    checks.report(
        "a clock that is 5 ms behind: B reads the value of A (100 ms), writes 3 ms later and stamps it with 98",
        100 + 3 - 5 < 100);
    const Clock P = {3, 1, 0}, Q = {2, 1, 0}, R = {2, 2, 1};
    Clock merged = larger_entries(P, R);
    ++merged[0];
    checks.report("your turn: Q is old, P and R stay, the new clock is [4, 2, 1]",
                  compare(Q, P) == Relation::before && compare(P, R) == Relation::concurrent &&
                      merged == Clock{4, 2, 1} && at_most(P, merged) && at_most(R, merged));
}

// ---------------------------------------------------------------- 5. commutative, associative, idempotent

using Operation = std::function<double(double, double)>;

double fold(const std::vector<double>& v, const Operation& op) {
    return std::accumulate(v.begin() + 1, v.end(), v[0], op);
}

/// The results of all groupings of v[from, to).
template <class T, class Op>
std::set<T> all_groupings(const std::vector<T>& v, std::size_t from, std::size_t to, const Op& op) {
    if (to - from == 1) return {v[from]};
    std::set<T> out;
    for (std::size_t cut = from + 1; cut < to; ++cut)
        for (const T& x : all_groupings(v, from, cut, op))
            for (const T& y : all_groupings(v, cut, to, op)) out.insert(op(x, y));
    return out;
}

struct Laws {
    bool commutative = true, associative = true, idempotent = true;
};
Laws laws(const Operation& op) {
    Laws l;
    for (double a = 0; a <= 6; ++a) {
        l.idempotent &= op(a, a) == a;
        for (double b = 0; b <= 6; ++b) {
            l.commutative &= op(a, b) == op(b, a);
            for (double c = 0; c <= 6; ++c) l.associative &= op(op(a, b), c) == op(a, op(b, c));
        }
    }
    return l;
}
bool has(const Operation& op, bool commutative, bool associative, bool idempotent) {
    const Laws l = laws(op);
    return l.commutative == commutative && l.associative == associative && l.idempotent == idempotent;
}

void check_operations(Checks& checks) {
    checks.section("5. Commutative, associative, idempotent");
    const Operation add = std::plus<double>(), newest = [](double, double y) { return y; },
                    larger = [](double x, double y) { return std::max(x, y); },
                    middle = [](double x, double y) { return (x + y) / 2; };
    checks.report("adding 5, 3, 2: 10, 10, 10, and 13 with a repeated 3",
                  fold({5, 3, 2}, add) == 10 && fold({5, 2, 3}, add) == 10 && add(5, add(3, 2)) == 10 &&
                      fold({5, 3, 3, 2}, add) == 13);
    checks.report("the newest total: 10 with a direct repeat, 8 when 10 overtakes 8",
                  fold({5, 8, 8, 10}, newest) == 10 && fold({5, 10, 8}, newest) == 8);
    checks.report("the larger total: 10 in every case",
                  fold({5, 10, 8}, larger) == 10 && fold({5, 8, 10, 8}, larger) == 10);
    checks.report("the first three rows of the picture lack exactly one property each",
                  has(add, true, true, false) && has(newest, false, true, true) && has(middle, true, false, true) &&
                      has(larger, true, true, true));

    // All 19,683 operations on the three values 0, 1, 2. Which facts does the result forget?
    int groups = 0, orders = 0, repeats = 0;
    bool step1 = true, step2 = true, step3 = true;
    for (int code = 0; code < 19683; ++code) {
        std::array<std::array<int, 3>, 3> table{};
        for (int k = 0, c = code; k < 9; ++k, c /= 3)
            table[static_cast<std::size_t>(k / 3)][static_cast<std::size_t>(k % 3)] = c % 3;
        const auto op = [&](int x, int y) { return table[static_cast<std::size_t>(x)][static_cast<std::size_t>(y)]; };
        bool com = true, ass = true, ide = true;
        for (int a = 0; a < 3; ++a) {
            ide &= op(a, a) == a;
            for (int b = 0; b < 3; ++b) {
                com &= op(a, b) == op(b, a);
                for (int c = 0; c < 3; ++c) ass &= op(op(a, b), c) == op(a, op(b, c));
            }
        }
        if (!ass) continue;
        ++groups;
        orders += com;
        repeats += com && ide;
        std::map<std::vector<int>, int> by_bag;  // sorted list -> result
        std::map<Set, int> by_set;
        for (int list = 0; list < 81; ++list) {
            const std::vector<int> v = {list % 3, list / 3 % 3, list / 9 % 3, list / 27};
            const std::set<int> results = all_groupings(v, 0, 4, op);
            const int result = *results.begin();
            step1 &= results.size() == 1;
            std::vector<int> bag = v;
            std::sort(bag.begin(), bag.end());
            if (com) step2 &= by_bag.emplace(bag, result).first->second == result;
            if (com && ide) step3 &= by_set.emplace(Set(v.begin(), v.end()), result).first->second == result;
        }
    }
    checks.report("step 1: associative operations give the same for all groupings of 4 values", step1,
                  f("all {} associative operations on 3 values", groups));
    checks.report("step 2: with commutative, only the bag matters", step2, f("{} operations", orders));
    checks.report("step 3: with idempotent, only the set matters", step3, f("{} operations", repeats));

    checks.report("a late retry: set 8, set 10, set 8 again ends at 8", fold({8, 10, 8}, newest) == 8);
    using Versioned = std::pair<int, int>;  // (version, total): the larger version wins
    const auto accept = [](Versioned stored, Versioned message) {
        return message.first > stored.first ? message : stored;
    };
    checks.report("with versions it ends at 10", accept(accept(accept({0, 0}, {1, 8}), {2, 10}), {1, 8}).second == 10);
    bool actions = true;
    for (int x = -20; x <= 20; ++x) actions &= (x + 10) - 5 == (x - 5) + 10;
    Set cache = {1, 2, 3}, other = cache;
    cache.erase(1);
    cache.erase(2);
    cache.erase(1);
    other.erase(2);
    other.erase(1);
    checks.report("+10 and −5 commute, \"set to 105\" and \"set to 95\" do not, deletes commute and repeat",
                  actions && fold({0, 105, 95}, newest) != fold({0, 95, 105}, newest) && cache == other);
    checks.report("three messages with the ids a, b, b count as 2", std::set<std::string>{"a", "b", "b"}.size() == 2);
    // A client with an old map: 50 of 128 partitions have moved. A wrong entry costs one redirect.
    Random rng(3);
    std::vector<int> truth(128, 0), known(128, 0);
    for (int k = 0; k < 50; ++k) truth[static_cast<std::size_t>(k)] = 1;
    int redirects = 0;
    for (int request = 0; request < 20000; ++request) {
        const std::size_t part = static_cast<std::size_t>(rng.below(128));
        if (known[part] != truth[part]) {
            ++redirects;
            known[part] = truth[part];
        }
    }
    checks.report("50 moved partitions cost 50 redirects, whatever the client asks", redirects == 50 && known == truth);
    const double inf = std::numeric_limits<double>::infinity();
    checks.report(
        "neutral elements: 0 for adding, −∞ for the maximum, \"\" for texts",
        add(0, 7) == 7 && larger(-inf, -7) == -7 && std::string() + "x" == "x" && unite({}, {1, 2}) == Set{1, 2});
    checks.report("averages of 4, 8, 3: 4.5 or 4.75, but the truth is 5",
                  middle(middle(4, 8), 3) == 4.5 && middle(4, middle(8, 3)) == 4.75 && (4 + 8 + 3) / 3.0 == 5);
    checks.report("(12, 2) and (3, 1) make (15, 3): 5", 4 + 8 == 12 && (12 + 3) / static_cast<double>(2 + 1) == 5);
    checks.report("medians can't be merged: 2 and 10 can mean 5.5 or 2.5",
                  median(std::vector<int>{1, 2, 9}) == 2 && median(std::vector<int>{0, 2, 3}) == 2 &&
                      median(std::vector<int>{1, 2, 9, 10}) == 5.5 && median(std::vector<int>{0, 2, 3, 10}) == 2.5);
    // Registers of a HyperLogLog, bits of a Bloom filter, counters of a Count-Min sketch: the first part arrives twice.
    const std::vector<int> part1 = {3, 0, 5, 1}, part2 = {1, 4, 2, 1};
    const auto combine = [](std::vector<int> x, const std::vector<int>& y, const std::function<int(int, int)>& op) {
        for (std::size_t i = 0; i < x.size(); ++i) x[i] = op(x[i], y[i]);
        return x;
    };
    const auto once_and_twice_agree = [&](const std::function<int(int, int)>& op) {
        return combine(combine(part1, part2, op), part1, op) == combine(part1, part2, op);
    };
    checks.report("merging a part twice: harmless with \"or\" and the maximum, wrong with adding",
                  once_and_twice_agree(std::bit_or<int>()) &&
                      once_and_twice_agree([](int x, int y) { return std::max(x, y); }) &&
                      !once_and_twice_agree(std::plus<int>()));
    checks.report("2T²d = 12Td² exactly at T = 6d", 2.0 * 768 * 768 * 128 == 12.0 * 768 * 128 * 128 && 768 == 6 * 128);
    checks.report("7 = max(7, 5) = max(7, 6): the maximum forgets", larger(7, 5) == larger(7, 6));
    const auto increase = [](double before, double after) { return after >= before ? after - before : after; };
    checks.report("increases of 10 and 5, but the increase of the sum is 105",
                  increase(90, 100) == 10 && increase(95, 5) == 5 && increase(90 + 95, 100 + 5) == 105);
    const auto x_or = [](double x, double y) { return static_cast<double>(static_cast<int>(x) ^ static_cast<int>(y)); };
    checks.report("your turn: minimum, subtraction, XOR",
                  has([](double x, double y) { return std::min(x, y); }, true, true, true) &&
                      has(std::minus<double>(), false, false, false) && has(x_or, true, true, false) &&
                      5 - 3 - 2 == 0 && 5 - (3 - 2) == 4);
    checks.report(
        "your turn: joining texts is only associative",
        std::string("a") + "b" != std::string("b") + "a" &&
            all_groupings(std::vector<std::string>{"a", "b", "c", "d"}, 0, 4, std::plus<std::string>()).size() == 1 &&
            std::string("a") + "a" != "a");
}

// ---------------------------------------------------------------- 6. merges

void check_merges(Checks& checks) {
    checks.section("6. Merges that always agree");
    std::vector<Slots> arrive = {{4, 0, 0}, {5, 3, 0}, {4, 0, 0}};
    Slots c = {0, 0, 2};
    std::vector<int> totals = {total(c)};
    for (const Slots& m : arrive) {
        c = merge(c, m);
        totals.push_back(total(c));
    }
    bool any_order = c == Slots{5, 3, 2};
    std::sort(arrive.begin(), arrive.end());
    do {
        Slots x = {0, 0, 2};
        for (const Slots& m : arrive) x = merge(x, m);
        any_order &= x == c;
    } while (std::next_permutation(arrive.begin(), arrive.end()));
    checks.report("the list of C: totals 2, 6, 10, 10, and [5, 3, 2] in any order",
                  totals == std::vector<int>{2, 6, 10, 10} && any_order);

    // The join by its definition: among everything above both, the one that is below all the others.
    bool lowest = true, all_laws = true;
    std::vector<Clock> grid;
    for (int a = 0; a < 4; ++a)
        for (int b = 0; b < 4; ++b) grid.push_back({a, b});
    for (const Clock& x : grid)
        for (const Clock& y : grid) {
            std::vector<Clock> above, least;
            for (const Clock& z : grid)
                if (at_most(x, z) && at_most(y, z)) above.push_back(z);
            for (const Clock& z : above)
                if (std::all_of(above.begin(), above.end(), [&](const Clock& w) { return at_most(z, w); }))
                    least.push_back(z);
            lowest &= least == std::vector<Clock>{larger_entries(x, y)};
            for (const Clock& z : grid)
                all_laws &= larger_entries(larger_entries(x, y), z) == larger_entries(x, larger_entries(y, z)) &&
                            larger_entries(x, y) == larger_entries(y, x) && larger_entries(x, x) == x;
        }
    checks.report("lists: the larger number in every place is the least upper bound",
                  lowest && larger_entries({4, 0, 2}, {5, 3, 0}) == Clock{5, 3, 2} &&
                      larger_entries({4, 1}, {2, 3}) == Clock{4, 3});
    checks.report("and it is commutative, associative and idempotent", all_laws);
    bool sets = true;
    for (unsigned a = 0; a < 16; ++a)
        for (unsigned b = 0; b < 16; ++b)
            for (unsigned z = 0; z < 16; ++z)
                sets &= (inside(members(a), members(z)) && inside(members(b), members(z))) ==
                        inside(members(a | b), members(z));
    checks.report("sets: the union is the least upper bound", sets);

    // The other direction, for every operation on three values that has the three properties.
    int joins = 0;
    bool order = true;
    for (int code = 0; code < 19683; ++code) {
        std::array<int, 9> t{};
        for (int k = 0, rest = code; k < 9; ++k, rest /= 3) t[static_cast<std::size_t>(k)] = rest % 3;
        const auto op = [&](int x, int y) { return t[static_cast<std::size_t>(3 * x + y)]; };
        bool three = true;
        for (int a = 0; a < 3; ++a)
            for (int b = 0; b < 3; ++b)
                for (int d = 0; d < 3; ++d)
                    three &= op(a, a) == a && op(a, b) == op(b, a) && op(op(a, b), d) == op(a, op(b, d));
        if (!three) continue;
        ++joins;
        const auto le = [&](int x, int y) { return op(x, y) == y; };
        for (int a = 0; a < 3; ++a)
            for (int b = 0; b < 3; ++b) {
                order &= le(a, a) && (a == b || !(le(a, b) && le(b, a))) && le(a, op(a, b)) && le(b, op(a, b));
                for (int d = 0; d < 3; ++d)
                    order &= (!(le(a, b) && le(b, d)) || le(a, d)) && (!(le(a, d) && le(b, d)) || le(op(a, b), d));
            }
    }
    checks.report("every operation with the three properties is the join of a partial order", order,
                  f("{} operations on 3 values", joins));

    const Run good = run_copies(Rule::larger, 5), bad = run_copies(Rule::add, 5);
    checks.report("the picture: 75, 75, 75 and 62, 94, 81",
                  good.truth.back() == 75 && total({good.shown[0].back(), 0, 0}) == 75 && good.shown[1].back() == 75 &&
                      good.shown[2].back() == 75 && bad.shown[0].back() == 62 && bad.shown[1].back() == 94 &&
                      bad.shown[2].back() == 81);
    bool never_above = true;
    int agree = 0, wrong = 0;
    for (int seed = 0; seed < 300; ++seed) {
        const Run g = run_copies(Rule::larger, seed, 200), b = run_copies(Rule::add, seed, 200);
        Slots F{};
        for (const Slots& s : g.states) F = merge(F, s);
        never_above &= total(F) == g.truth.back();  // the join of all lists that ever existed is the truth itself
        agree += g.shown[0].back() == g.truth.back() && g.shown[1].back() == g.truth.back() &&
                 g.shown[2].back() == g.truth.back();
        wrong += b.shown[0].back() != b.truth.back() || b.shown[1].back() != b.truth.back() ||
                 b.shown[2].back() != b.truth.back();
    }
    checks.report("300 runs: no list is ever above the true one", never_above);
    checks.report("300 runs: with the larger numbers all copies end at the truth, with adding they do not",
                  agree == 300 && wrong == 300, f("{} and {}", agree, 300 - wrong));

    const Set cart = {1, 2}, deleted = {1};  // 1 = book, 2 = mug
    checks.report("the deleted mug comes back with the union", unite(deleted, cart) == cart);
    using Tags = std::pair<Set, Set>;  // tags of additions, tags of removals
    const auto merge_tags = [](const Tags& x, const Tags& y) {
        return Tags{unite(x.first, y.first), unite(x.second, y.second)};
    };
    const Tags mine = {{1, 7}, {7}}, old = {{1, 7}, {}}, m = merge_tags(mine, old);  // the mug has tag 7
    checks.report("with a removed tag it stays deleted", without(m.first, m.second) == Set{1});
    checks.report("the last item, sold twice: −1 left", 1 - (1 + 1) == -1);

    // Groups that contain each other. People: 1 = ann, 2 = carol, 3 = mallory.
    using Groups = std::pair<Set, Set>;  // (eng, sre)
    const auto rules = [](const Groups& g) { return Groups{unite({1}, g.second), unite({2}, g.first)}; };
    std::vector<Groups> rounds = {Groups{}};
    while (rounds.size() < 2 || rounds.back() != rounds[rounds.size() - 2]) rounds.push_back(rules(rounds.back()));
    checks.report("the rounds: nobody; ann and carol; both in both; no change",
                  rounds.size() == 4 && rounds[1] == Groups{{1}, {2}} && rounds[2] == Groups{{1, 2}, {1, 2}});
    int fixed = 0;
    bool least = true, mallory = false;
    for (unsigned a = 0; a < 16; a += 2)
        for (unsigned b = 0; b < 16; b += 2) {
            const Groups g = {members(a), members(b)};
            if (rules(g) != g) continue;
            ++fixed;
            least &= inside(rounds.back().first, g.first) && inside(rounds.back().second, g.second);
            mallory |= g.first.count(3) && g.second.count(3);
        }
    checks.report("other fixed points exist (with mallory), and ours lies inside all of them",
                  fixed == 2 && least && mallory);

    const auto insert = [](std::string text, std::size_t place, char letter) { return text.insert(place, 1, letter); };
    checks.report("\"cat\": bcats in one order, bcast in the other",
                  insert(insert("cat", 3, 's'), 0, 'b') == "bcats" &&
                      insert(insert("cat", 0, 'b'), 3, 's') == "bcast" &&
                      insert(insert("cat", 0, 'b'), 4, 's') == "bcats");
    bool tp1 = true;
    for (std::size_t p = 0; p <= 3; ++p)
        for (std::size_t q = 0; q <= 3; ++q) {  // s at p, b at q; if the places are equal, b goes first
            const std::size_t s_after_b = q <= p ? p + 1 : p, b_after_s = p < q ? q + 1 : q;
            tp1 &= insert(insert("cat", p, 's'), b_after_s, 'b') == insert(insert("cat", q, 'b'), s_after_b, 's');
        }
    checks.report("adjusted edits meet in the same text, for all 16 pairs of places", tp1);
    checks.report("your turn: [7, 4, 1] with 12, adding gives 19, and the two are concurrent",
                  merge({7, 2, 0}, {5, 4, 1}) == Slots{7, 4, 1} && total({7, 4, 1}) == 12 && 9 + 10 == 19 &&
                      total({7, 2, 0}) + total({5, 4, 1}) == 19 &&
                      compare({7, 2, 0}, {5, 4, 1}) == Relation::concurrent);
}

// ---------------------------------------------------------------- 7. intervals

struct Interval {
    int start, end;
};
bool overlap(const Interval& a, const Interval& b) { return a.start < b.end && b.start < a.end; }

void check_intervals(Checks& checks) {
    checks.section("7. Overlapping intervals");
    const Interval stay = {12, 15};
    checks.report("the five new stays: no, no, yes, yes, yes", !overlap(stay, {10, 12}) && !overlap(stay, {15, 17}) &&
                                                                   overlap(stay, {14, 16}) && overlap(stay, {13, 14}) &&
                                                                   overlap(stay, {11, 20}));
    bool test = true, part = true, morgan = true, closed = true;
    std::set<std::array<int, 4>> positions, apart;
    const auto sign = [](int x, int y) { return x < y ? -1 : x > y ? 1 : 0; };
    for (int a1 = 0; a1 < 9; ++a1)
        for (int a2 = a1 + 1; a2 <= 9; ++a2)
            for (int b1 = 0; b1 < 9; ++b1)
                for (int b2 = b1 + 1; b2 <= 9; ++b2) {
                    const Interval a = {a1, a2}, b = {b1, b2};
                    Set shared;
                    for (int x = 0; x < 9; ++x)
                        if (a1 <= x && x < a2 && b1 <= x && x < b2) shared.insert(x);
                    test &= overlap(a, b) == !shared.empty();
                    const int from = std::max(a1, b1), to = std::min(a2, b2);
                    part &= static_cast<int>(shared.size()) == std::max(0, to - from) &&
                            (shared.empty() || (*shared.begin() == from && *shared.rbegin() == to - 1));
                    morgan &= overlap(a, b) == !(a2 <= b1 || b2 <= a1);
                    closed &= (a1 <= b2 && b1 <= a2) == (from <= to);  // both ends count: they share max(a1, b1)
                    const std::array<int, 4> where = {sign(b1, a1), sign(b1, a2), sign(b2, a1), sign(b2, a2)};
                    positions.insert(where);
                    if (!overlap(a, b)) apart.insert(where);
                }
    checks.report("the test says yes exactly when a night is shared (all pairs with ends from 0 to 9)", test);
    checks.report("the common part runs from the later start to the earlier end", part);
    checks.report("it is the opposite of \"one ends before the other starts\"", morgan);
    checks.report("closed intervals: the same with ≤", closed);
    checks.report("13 positions, 4 of them without a clash", positions.size() == 13 && apart.size() == 4);
    checks.report("an empty stay [13, 13) fools the test", overlap(stay, {13, 13}));

    Random rng(4);
    bool no_loss = true, neighbours = true;
    for (int run = 0; run < 2000; ++run) {
        std::vector<int> rows;
        for (int k = 0; k < 6; ++k) rows.push_back(static_cast<int>(rng.below(60)));
        const int lo = static_cast<int>(rng.below(60)), hi = lo + static_cast<int>(rng.below(12)),
                  min = *std::min_element(rows.begin(), rows.end()), max = *std::max_element(rows.begin(), rows.end());
        const bool match = std::any_of(rows.begin(), rows.end(), [&](int x) { return lo <= x && x <= hi; });
        no_loss &= !match || (min <= hi && max >= lo);
        std::vector<Interval> stays;
        for (int k = 0; k < 6; ++k) {
            const int s = static_cast<int>(rng.below(60));
            stays.push_back({s, s + static_cast<int>(rng.randint(1, 8))});
        }
        std::sort(stays.begin(), stays.end(), [](const Interval& a, const Interval& b) { return a.start < b.start; });
        bool any = false, next = false;
        for (std::size_t i = 0; i < stays.size(); ++i)
            for (std::size_t j = i + 1; j < stays.size(); ++j) {
                any |= overlap(stays[i], stays[j]);
                next |= j == i + 1 && overlap(stays[i], stays[j]);
            }
        neighbours &= any == next;
    }
    checks.report("skipping files by smallest and largest value never loses a row (2,000 files)", no_loss);
    checks.report("after sorting, comparing neighbours finds a clash if there is one (2,000 lists)", neighbours);
    checks.report("joining needs the latest end so far: [1, 2) and [5, 6) do not clash, [0, 10) covers both",
                  !overlap({1, 2}, {5, 6}) && overlap({0, 10}, {1, 2}) && overlap({0, 10}, {5, 6}));
    // The two layouts of the picture: 24 files with 50 rows each.
    Random picture(2);
    std::vector<double> rows(1200);
    for (double& x : rows) x = picture.uniform(0, 1000);
    const auto opened = [](const std::vector<double>& v) {
        int n = 0;
        for (auto it = v.begin(); it != v.end(); it += 50) {
            const auto [lo, hi] = std::minmax_element(it, it + 50);
            n += *lo <= 470 && *hi >= 400;
        }
        return n;
    };
    const int mixed = opened(rows);
    std::sort(rows.begin(), rows.end());
    checks.report("the picture: 3 files when sorted, all 24 when mixed", opened(rows) == 3 && mixed == 24);
    Set blocks;
    for (int mb = 6; mb < 14; ++mb) blocks.insert(mb / 4);
    checks.report("6 to 14 MB touch the 4 MB blocks 1, 2 and 3", blocks == Set{1, 2, 3});
    // Cover [now − 7 days, now) with whole days, then whole hours, then minutes, counted in minutes.
    const int now = 100 * 1440 + 14 * 60 + 25;
    int days = 0, hours = 0, minutes = 0;
    for (int t = now - 7 * 1440; t < now;) {
        if (t % 1440 == 0 && t + 1440 <= now) {
            t += 1440;
            ++days;
        } else if (t % 60 == 0 && t + 60 <= now) {
            t += 60;
            ++hours;
        } else {
            ++t;
            ++minutes;
        }
    }
    checks.report("7 days up to 14:25 are 6 days, 23 hours and 60 minutes: 89 pieces for 10,080 minutes",
                  days == 6 && hours == 23 && minutes == 60 && days + hours + minutes == 89 && 7 * 1440 == 10080);
    Set visible;  // the newest version that a reader at snapshot 10, at snapshot 20 or without a snapshot sees
    for (const int snapshot : {10, 20, 1000}) {
        int newest = 0;
        for (const int v : {4, 7, 12, 25})
            if (v <= snapshot) newest = v;
        visible.insert(newest);
    }
    checks.report("snapshots 10 and 20: the versions 7, 12 and 25 are needed, 4 is not", visible == Set{7, 12, 25});
    int moved = 0;
    for (int u = 0; u < 12; ++u) {  // 12 equal parts of [0, 1)
        const int before = u < 4 ? 0 : u < 8 ? 1 : 2, after = u < 6 ? 0 : u < 9 ? 1 : 2;
        moved += before != after;
    }
    checks.report("thirds to 50/25/25: 1/6 + 1/12 = 25% of the users change",
                  moved == 3 && near(1.0 / 6 + 1.0 / 12, 0.25));
    const std::vector<int> leader = {1, 2, 3, 4}, follower = {1, 2, 5};
    checks.report("the follower keeps 2 entries",
                  std::mismatch(follower.begin(), follower.end(), leader.begin()).first - follower.begin() == 2);
    const auto open = [](int min, int max, int lo, int hi) { return min <= hi && max >= lo; };
    checks.report("your turn: skip, open, open, skip, and open (10, 90)",
                  !open(1, 19, 20, 30) && open(18, 22, 20, 30) && open(25, 60, 20, 30) && !open(31, 40, 20, 30) &&
                      open(10, 90, 20, 30));
}

void check_practice(Checks& checks) {
    checks.section("8. Mixed practice");
    checks.report("1: [3, 1, 4] is older than [3, 2, 4]", compare({3, 1, 4}, {3, 2, 4}) == Relation::before);
    checks.report("2: skip, open, open", 240 < 250 && 235 <= 300 && 260 >= 250 && 290 <= 300 && 400 >= 250);
    std::vector<int> steps = {0, 0, 0, 1, 1, 1};
    int mixtures = 0;
    do ++mixtures;
    while (std::next_permutation(steps.begin(), steps.end()));
    checks.report("4: 20 mixtures, 2! = 2 and 4! = 24 orders", mixtures == 20 && 4 * 3 * 2 == 24);
    const auto colleague = [](Interval a, Interval b) { return !(a.end < b.start || b.end < a.start); };
    checks.report("5: the wrong test refuses a stay that begins on the last day",
                  colleague({12, 15}, {15, 17}) && !overlap({12, 15}, {15, 17}));
    using Stamped = std::pair<int, std::string>;
    const auto keep_mine = [](const Stamped& mine, const Stamped& other) {
        return other.first > mine.first ? other : mine;
    };
    checks.report("6: with equal timestamps each copy keeps its own value",
                  keep_mine({100, "x"}, {100, "y"}) != keep_mine({100, "y"}, {100, "x"}));
    checks.report("7: nobody loses the feature and 15% get it; or 10% lose it and 25% get it",
                  near(0.25 - 0.10, 0.15) && near(0.75 - 0.50, 0.25) && 0.50 >= 0.10);
}

}  // namespace

int main() {
    Checks checks("Sets and orders");
    check_sets(checks);
    check_relations(checks);
    check_total_orders(checks);
    check_partial_orders(checks);
    check_operations(checks);
    check_merges(checks);
    check_intervals(checks);
    check_practice(checks);
    return checks.finish();
}
