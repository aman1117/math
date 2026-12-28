/// Checks every table and every number of logic_proof/README.md: by listing all cases, with exact
/// whole numbers, or by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numeric>
#include <set>

#include "common/check.hpp"
#include "common/random.hpp"
#include "common/stats.hpp"
#include "logic_proof/small_systems.hpp"

using namespace lab;
using namespace logic_proof;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }
bool implies(bool a, bool b) { return !a || b; }

/// p/q with whole numbers, so nothing is rounded.
struct Fraction {
    i64 p, q;
    friend Fraction operator*(Fraction a, Fraction b) { return {a.p * b.p, a.q * b.q}; }
    friend bool operator==(Fraction a, Fraction b) { return a.p * b.q == b.p * a.q; }
};

Reached<LockState> lock_states(Lock lock, int threads) {
    return explore(LockState{std::string(static_cast<std::size_t>(threads), '.')},
                   [lock](const LockState& s) { return lock_steps(lock, s); });
}

// ---------------------------------------------------------------- Raft in miniature

/// The rules of Raft that the proof "no acknowledged write is lost" uses. Each one can be switched off.
struct Rules {
    bool vote_only_for_newer_logs = true;
    bool count_only_own_entries = true;
};
struct Entry {
    int term, id;
    bool operator==(const Entry&) const = default;
};
struct Server {
    int term = 0;
    std::vector<Entry> log = {};
};

/// One random run: elections, appends and copies in any order. False if a later leader misses a committed entry.
bool raft_run(Random& rng, int servers, int steps, const Rules& rules) {
    std::vector<Server> all(static_cast<std::size_t>(servers));
    std::vector<Entry> committed;  // by position
    int leader = -1, next_id = 1;
    const auto majority = static_cast<std::size_t>(servers / 2 + 1);
    for (int step = 0; step < steps; ++step) {
        const auto pick = static_cast<std::size_t>(rng.below(servers));
        const double dice = rng.random();
        if (leader < 0 || dice < 0.12) {  // `pick` asks a random majority (itself included) for votes in a new term
            Server& candidate = all[pick];
            int newest = 0;
            for (const Server& s : all) newest = std::max(newest, s.term);
            candidate.term = newest + 1;
            const auto last = [](const Server& s) {
                return std::pair(s.log.empty() ? 0 : s.log.back().term, s.log.size());
            };
            std::size_t votes = 0;
            for (const i64 v : rng.sample_indices(servers, static_cast<i64>(majority))) {
                Server& voter = all[static_cast<std::size_t>(v)];
                voter.term = candidate.term;
                votes += !rules.vote_only_for_newer_logs || last(candidate) >= last(voter);
            }
            leader = -1;
            if (votes < majority) continue;
            leader = static_cast<int>(pick);
            for (std::size_t i = 0; i < committed.size(); ++i)
                if (i >= candidate.log.size() || !(candidate.log[i] == committed[i])) return false;
            continue;
        }
        Server& boss = all[static_cast<std::size_t>(leader)];
        if (dice < 0.35) {
            boss.log.push_back({boss.term, next_id++});
        } else if (Server& follower = all[pick];
                   pick != static_cast<std::size_t>(leader) && follower.term <= boss.term) {
            // Copy the first n entries. The follower deletes entries only where its log differs.
            follower.term = boss.term;
            const auto n = static_cast<std::size_t>(rng.below(static_cast<i64>(boss.log.size()) + 1));
            for (std::size_t i = 0; i < n; ++i) {
                if (i < follower.log.size() && follower.log[i] == boss.log[i]) continue;
                follower.log.resize(i);
                follower.log.push_back(boss.log[i]);
            }
        }
        // The leader commits the longest prefix that a majority has stored.
        for (std::size_t i = boss.log.size(); i > committed.size(); --i) {
            std::size_t copies = 0;
            for (const Server& s : all) copies += s.log.size() >= i && s.log[i - 1] == boss.log[i - 1];
            if (copies < majority || (rules.count_only_own_entries && boss.log[i - 1].term != boss.term)) continue;
            committed.assign(boss.log.begin(), boss.log.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    return true;
}
int bad_raft_runs(int runs, const Rules& rules) {
    Random rng(1);
    int bad = 0;
    for (int i = 0; i < runs; ++i) bad += !raft_run(rng, i % 2 ? 3 : 5, 80, rules);
    return bad;
}

// ---------------------------------------------------------------- the lessons

void if_then(Checks& checks) {
    checks.section("1. And, or, not, if-then");
    std::bitset<8> filter;
    for (const int b : {1, 4, 6, 2, 4, 7}) filter.set(static_cast<std::size_t>(b));
    checks.report("Bloom filter: cow has a 0 at bit 5, hen has only ones",
                  !filter[5] && filter[1] && filter[2] && filter[7] && filter.count() == 5);
    int same = 0, converse_differs = 0, de_morgan = 0;
    for (const bool a : {true, false})
        for (const bool b : {true, false}) {
            same += implies(a, b) == implies(!b, !a);
            converse_differs += implies(a, b) != implies(b, a);
            const bool not_both = !(a && b), one_is_false = !a || !b, not_even_one = !(a || b),
                       both_are_false = !a && !b;
            de_morgan += (not_both == one_is_false) + (not_even_one == both_are_false);
        }
    checks.report("truth table: contrapositive equal in all 4 rows, converse different in 2",
                  same == 4 && converse_differs == 2);
    checks.report("De Morgan's rules in all 4 rows", de_morgan == 8);
    int leaks = 0, right = 0, spread = 0;
    for (int row = 0; row < 8; ++row) {
        const bool a = row & 1, b = row & 2, c = row & 4;
        leaks += !a && ((a && b) || c);
        right += !a && (a && (b || c));
        spread += (a && (b || c)) == ((a && b) || (a && c));
    }
    checks.report("tenant AND open OR urgent shows rows of other tenants, with brackets it does not",
                  leaks == 2 && right == 0);
    checks.report("a and (b or c) = (a and b) or (a and c) in all 8 rows", spread == 8);
    int written = 0;
    for (int fn = 0; fn < 256; ++fn) {  // bit r of fn: is the condition true in row r? One group for every such row.
        bool ok = true;
        for (int row = 0; row < 8; ++row) {
            bool some_group = false;
            for (int group = 0; group < 8; ++group)
                if (fn >> group & 1)
                    some_group |=
                        ((row & 1) == (group & 1)) && ((row & 2) == (group & 2)) && ((row & 4) == (group & 4));
            ok &= some_group == static_cast<bool>(fn >> row & 1);
        }
        written += ok;
    }
    checks.report("every condition on three statements has a disjunctive normal form", written == 256,
                  f("{} of 256", written));
    Random rng(1);
    const std::uint64_t open = rng.getrandbits(64), urgent = rng.getrandbits(64);
    bool rows = true;
    for (int i = 0; i < 64; ++i)
        rows &= static_cast<bool>((open & urgent) >> i & 1) == ((open >> i & 1) && (urgent >> i & 1)) &&
                static_cast<bool>((open | urgent) >> i & 1) == ((open >> i & 1) || (urgent >> i & 1));
    checks.report("one & and one | answer for 64 rows of a bitmap", rows);

    // Lamport clocks on random message passing; "happened before" comes from the definition.
    int promise_broken = 0, converse_false = 0, excluded = 0;
    for (int run = 0; run < 30; ++run) {
        const int events = 40, machines = 4;
        std::vector<int> stamp, machine;
        std::vector<std::vector<bool>> before(events, std::vector<bool>(events, false));
        std::vector<int> last(machines, -1);
        for (int e = 0; e < events; ++e) {
            const int m = static_cast<int>(rng.below(machines)),
                      from = e > 0 && rng.random() < 0.4 ? static_cast<int>(rng.below(e)) : -1;
            int s = 0;
            for (const int cause : {last[m], from}) {
                if (cause < 0) continue;
                s = std::max(s, stamp[cause]);
                before[cause][e] = true;
                for (int k = 0; k < e; ++k)
                    if (before[k][cause]) before[k][e] = true;
            }
            stamp.push_back(s + 1);
            machine.push_back(m);
            last[m] = e;
        }
        for (int a = 0; a < events; ++a)
            for (int b = 0; b < events; ++b) {
                promise_broken += before[a][b] && stamp[a] >= stamp[b];
                converse_false += stamp[a] < stamp[b] && !before[a][b];
                excluded += stamp[a] < stamp[b] && before[b][a];
            }
    }
    checks.report("Lamport clocks: the promise and its contrapositive always hold, the converse does not",
                  promise_broken == 0 && excluded == 0 && converse_false > 100,
                  f("the converse fails for {:,} pairs", converse_false));
}

void quantifiers(Checks& checks) {
    checks.section("2. For all, there exists");
    const auto each_has_one = [](int table) {  // bit 3w + m: machine m has write w
        bool ok = true;
        for (int w = 0; w < 3; ++w) ok &= (table >> 3 * w & 7) != 0;
        return ok;
    };
    const auto one_has_all = [](int table) {
        bool any = false;
        for (int m = 0; m < 3; ++m) any |= (table >> m & 1) && (table >> (3 + m) & 1) && (table >> (6 + m) & 1);
        return any;
    };
    const int example = 0b101'110'011;  // write 1 on A and B, write 2 on B and C, write 3 on C and A
    checks.report("three writes: every write has a machine, no machine has every write",
                  each_has_one(example) && !one_has_all(example));
    int stronger = 0, only_weaker = 0, negation = 0;
    for (int t = 0; t < 512; ++t) {
        stronger += implies(one_has_all(t), each_has_one(t));
        only_weaker += each_has_one(t) && !one_has_all(t);
        bool empty_row = false;  // there exists a write such that for all machines: not stored
        for (int w = 0; w < 3; ++w) empty_row |= (t >> 3 * w & 7) == 0;
        negation += !each_has_one(t) == empty_row;
    }
    checks.report("in all 512 tables: 'one for all' implies 'for each its own', not the other way round",
                  stronger == 512 && only_weaker > 0, f("{} tables have only the weaker one", only_weaker));
    checks.report("in all 512 tables: not (for all, there exists) = there exists, for all not", negation == 512);
    bool logs = true;
    for (int a = 0; a <= 6; ++a)
        for (int b = 0; b <= 6; ++b)
            for (int c = 0; c <= 6; ++c)
                for (int w = 1; w <= 6; ++w)
                    if ((a >= w) + (b >= w) + (c >= w) >= 2)
                        logs &= std::max({a, b, c}) >= w && std::max(a, b) >= w && std::max(b, c) >= w &&
                                std::max(a, c) >= w;
    checks.report("logs without gaps: the longest one has every acknowledged write, also after the loss of one machine",
                  logs);
    const std::vector<int> trace = {1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5};
    checks.report("FIFO: 9 misses with 3 slots, 10 with 4",
                  misses(Policy::fifo, 3, trace) == 9 && misses(Policy::fifo, 4, trace) == 10);
    Cache four{Policy::fifo, 4};
    bool next_one = true;
    for (std::size_t i = 0; i < trace.size(); ++i) {
        const int victim = four.key[0];
        four.access(trace[i]);
        if (i >= 6 && i + 1 < trace.size()) next_one &= victim == trace[i + 1];
    }
    checks.report("from the 7th to the 11th request it throws out exactly the key that is needed next", next_one);
    i64 shorter = 0;
    for (int n = 1; n <= 11; ++n) shorter += search_all_traces(Policy::fifo, 3, n).worse;
    checks.report("no sequence of 11 requests or fewer does this", shorter == 0);
    const std::vector<int> nothing;
    checks.report("all_of an empty list is true, any_of is false",
                  std::all_of(nothing.begin(), nothing.end(), [](int) { return false; }) &&
                      !std::any_of(nothing.begin(), nothing.end(), [](int) { return true; }));
}

void cases(Checks& checks) {
    checks.section("3. Proof by cases and by checking everything");
    const auto orders = all_orders({3, 2});
    std::vector<int> plain, tickets, delete_first;
    for (std::size_t i = 0; i < orders.size(); ++i) {
        const int row = static_cast<int>(i) + 1;
        if (race(orders[i], false) == Cached::old_value) plain.push_back(row);
        if (race(orders[i], true) == Cached::old_value) tickets.push_back(row);
        if (race(orders[i], false, true) == Cached::old_value) delete_first.push_back(row);
    }
    checks.report("10 orders, and only row 3 keeps the old value", orders.size() == 10 && plain == std::vector<int>{3});
    checks.report("with tickets no row does", tickets.empty());
    checks.report("delete first: rows 2, 3, 4, 5, 7 and 8", delete_first == std::vector<int>{2, 3, 4, 5, 7, 8});
    const std::vector<std::tuple<int, double, std::size_t>> table = {
        {2, 6, 12}, {3, 90, 59}, {5, 113400, 2027}, {7, 681080400, 96679}};
    for (const auto& [n, orders_said, states_said] : table) {
        double count = 1;
        for (int i = 2; i <= 2 * n; ++i) count *= i;
        count /= std::pow(2, n);
        const auto r = explore(CountState{std::vector<int>(static_cast<std::size_t>(n), -1)}, count_steps);
        checks.report(f("{} threads: {:,.0f} orders, {:,} states", n, count, r.states.size()),
                      near(count, orders_said) && r.states.size() == states_said &&
                          (n > 3 || static_cast<double>(
                                        all_orders(std::vector<int>(static_cast<std::size_t>(n), 2)).size()) == count));
    }
    // The four cases of a synchronised folder: s is the last common state, l the laptop, r the server.
    bool covered = true;
    for (int s = 0; s < 4; ++s)
        for (int l = 0; l < 4; ++l)
            for (int r = 0; r < 4; ++r) {
                const int rows = (l == s && r == s) + (l != s && r == s) + (l == s && r != s) + (l != s && r != s);
                covered &= rows == 1;
            }
    checks.report("folder: every situation is in exactly one of the four rows", covered);
}

void contradiction(Checks& checks) {
    checks.section("4. Proof by contradiction");
    int two_winners = 0, all_votes = 0;
    for (int n = 1; n <= 9; ++n) {
        const int majority = n / 2 + 1;
        int patterns = 1;
        for (int i = 0; i < n; ++i) patterns *= 3;
        for (int v = 0; v < patterns;
             ++v, ++all_votes) {  // every server votes for nobody, for the first or for the second candidate
            int first = 0, second = 0;
            for (int i = 0, rest = v; i < n; ++i, rest /= 3) {
                first += rest % 3 == 1;
                second += rest % 3 == 2;
            }
            two_winners += first >= majority && second >= majority;
        }
    }
    checks.report("1 to 9 servers, every way to vote once: never two winners", two_winners == 0,
                  f("{:,} ways", all_votes));
    std::vector<int> votes = {1, 1, 1, 2, 2};
    votes.push_back(2);  // server 3 has crashed, has forgotten its vote and votes again
    checks.report("one forgotten vote is enough: 5 servers, 6 votes, 3 for each",
                  std::count(votes.begin(), votes.end(), 1) == 3 && std::count(votes.begin(), votes.end(), 2) == 3);
    bool more = true;
    for (int n = 1; n <= 100000; ++n) more &= 2 * (n / 2 + 1) > n;
    checks.report("two majorities are always more than n: 6 > 5 and 6 > 4",
                  more && 2 * (5 / 2 + 1) == 6 && 2 * (4 / 2 + 1) == 6);
    int programs_that_work = 0;
    for (const bool send_again : {false, true}) {
        const int arrives_if_message_lost = 0 + send_again, arrives_if_reply_lost = 1 + send_again;
        programs_that_work += arrives_if_message_lost == 1 && arrives_if_reply_lost == 1;
    }
    checks.report("exactly once: both reactions fail in one of the two worlds", programs_that_work == 0);
    int both_old = 0;
    for (const auto& order :
         all_orders({2, 2})) {  // two clients: each writes its own value and then reads the other one
        std::array<bool, 2> has_written{}, sees_the_other{};
        for (const int client : order) {
            const auto me = static_cast<std::size_t>(client);
            if (has_written[me])
                sees_the_other[me] = has_written[1 - me];
            else
                has_written[me] = true;
        }
        both_old += !sees_the_other[0] && !sees_the_other[1];
    }
    checks.report("one copy, two clients that write and then read: in none of the 6 orders both read the old value",
                  both_old == 0 && all_orders({2, 2}).size() == 6);
    Random rng(2);
    bool top = true;
    for (int run = 0; run < 2000; ++run) {
        std::vector<int> score(400);
        std::iota(score.begin(), score.end(), 0);
        rng.shuffle(score);  // position i: document i, on shard i % 8
        std::vector<std::vector<int>> shard(8);
        for (std::size_t i = 0; i < score.size(); ++i)
            shard[static_cast<std::size_t>(rng.below(8))].push_back(score[i]);
        std::set<int> returned;
        for (auto& s : shard) {
            std::sort(s.rbegin(), s.rend());
            returned.insert(s.begin(), s.begin() + std::min<std::ptrdiff_t>(10, std::ssize(s)));
        }
        for (int best = 390; best < 400; ++best) top &= returned.contains(best);
    }
    checks.report("8 shards return 10 each: the true top 10 is always among them (2,000 random collections)", top);
}

void induction(Checks& checks) {
    checks.section("5. Induction");
    std::vector<int> keys = {12};
    std::vector<std::vector<int>> seen = {keys};
    for (int n = 2; n <= 4; ++n) {
        int fresh = 0;
        for (int& k : keys) {
            fresh += k / n;
            k -= k / n;
        }
        keys.push_back(fresh);
        seen.push_back(keys);
    }
    checks.report("12 keys: 12; 6, 6; 4, 4, 4; 3, 3, 3, 3",
                  seen == std::vector<std::vector<int>>{{12}, {6, 6}, {4, 4, 4}, {3, 3, 3, 3}});
    bool step = true;
    for (i64 n = 1; n <= 10000; ++n) {
        const Fraction old_server = Fraction{1, n} * Fraction{n, n + 1},
                       new_server = Fraction{n, 1} * Fraction{1, n} * Fraction{1, n + 1};
        step &= old_server == Fraction{1, n + 1} && new_server == Fraction{1, n + 1};
    }
    checks.report("the step, with exact fractions for n = 1 to 10,000: 1/n becomes 1/(n + 1)", step);
    std::vector<double> share = {1};
    for (int n = 1; n < 1000; ++n) {
        double fresh = 0;
        for (double& s : share) {
            fresh += s / (n + 1);
            s -= s / (n + 1);
        }
        share.push_back(fresh);
    }
    const auto [least, most] = std::minmax_element(share.begin(), share.end());
    checks.report("after 1,000 servers every share is 1/1000", near(*least, 0.001, 1e-13) && near(*most, 0.001, 1e-13),
                  f("smallest {:.15f}, largest {:.15f}", *least, *most));
    std::vector<int> uneven = {9, 3};
    int third = 0;
    for (int& k : uneven) {
        third += k / 3;
        k -= k / 3;
    }
    checks.report("9 and 3 keys become 6, 2 and 4: without a start the load stays uneven",
                  uneven == std::vector<int>{6, 2} && third == 4);
    Random rng(3);
    std::vector<int> kept(8, 0);
    for (int run = 0; run < 160000; ++run) {
        std::size_t sample = 0;
        for (std::size_t i = 1; i < kept.size(); ++i)
            if (rng.below(static_cast<i64>(i) + 1) == 0) sample = i;
        ++kept[sample];
    }
    const auto [rare, frequent] = std::minmax_element(kept.begin(), kept.end());
    checks.report("a sample of one from 8 requests: each is kept in 1/8 of 160,000 runs",
                  *rare > 19400 && *frequent < 20600, f("{:,} to {:,}, expected 20,000", *rare, *frequent));

    const int runs = 40000;
    const int none = bad_raft_runs(runs, {});
    const int any_log = bad_raft_runs(runs, {.vote_only_for_newer_logs = false}),
              any_entry = bad_raft_runs(runs, {.count_only_own_entries = false});
    checks.report(f("Raft in miniature, {:,} random runs: no committed entry is lost", runs), none == 0);
    checks.report("without the vote rule entries are lost (negative control)", any_log > 0, f("in {:,} runs", any_log));
    checks.report("when older entries are counted too, entries are lost (negative control, Figure 8)", any_entry > 0,
                  f("in {:,} runs", any_entry));
}

void invariants(Checks& checks) {
    checks.section("6. Invariants");
    bool equal = true, sizes = true;
    for (int n = 1; n <= 8; ++n) {
        const auto r = lock_states(Lock::exchange, n);
        sizes &= r.states.size() == static_cast<std::size_t>(n) + 1;
        for (const LockState& s : r.states) equal &= s.inside() == s.busy;
    }
    checks.report("1 to 8 threads: in every reachable state, threads inside = busy", equal && sizes);
    int green_stays = 0, green_steps = 0, grey_breaks = 0, states = 0;
    for (const char* at : {"..", "I.", ".I", "II"})
        for (const bool busy : {false, true}) {
            const LockState s{at, busy};
            ++states;
            for (const auto& [what, t] : lock_steps(Lock::exchange, s)) {
                if (s.inside() == s.busy) {
                    ++green_steps;
                    green_stays += t.inside() == t.busy;
                } else if (s.inside() <= 1)
                    grey_breaks += t.inside() == 2;
            }
        }
    checks.report("8 states: no step leaves 'inside = busy', but 'at most one inside' can break",
                  states == 8 && green_steps == 4 && green_stays == 4 && grey_breaks == 2);
    const auto leased = lock_states(Lock::lease, 2);
    checks.report("a lease breaks it: two threads inside after three steps",
                  std::any_of(leased.states.begin(), leased.states.end(),
                              [&](const LockState& s) { return s.inside() == 2 && leased.path(s).size() == 3; }));
    Random rng(4);
    std::vector<int> v = rng.sample(std::vector<int>{3, 9, -4, 17, 8, 0, 21, 5}, 8);
    int best = v[0];
    bool loop = true;
    for (std::size_t i = 0; i < v.size(); ++i) {
        best = std::max(best, v[i]);
        loop &= best == *std::max_element(v.begin(), v.begin() + static_cast<std::ptrdiff_t>(i) + 1);
    }
    checks.report("the loop invariant holds after every round", loop && best == 21);
    int x = 50, y = 50;
    bool sum = true;
    for (int i = 0; i < 1000; ++i) {
        const int amount = static_cast<int>(rng.randint(-20, 20));
        const int read_x = x;
        x -= amount;
        const int seen_by_reader = read_x + (y + amount);  // x from before the transfer, y from after it
        y += amount;
        sum &= x + y == 100 && seen_by_reader == 100 + amount;
    }
    checks.report("transfers keep x + y = 100; a reader in the middle of a transfer of 10 sees 110", sum);
    std::vector<int> stream;
    for (int i = 0; i < 3000; ++i) stream.push_back(static_cast<int>(rng.randint(1, 60)));
    bool adds_up = true;
    for (std::size_t n = 1; n <= stream.size(); n += 37) {
        int total = 0;
        for (const auto& [key, c] : space_saving({stream.begin(), stream.begin() + static_cast<std::ptrdiff_t>(n)}, 10))
            total += c;
        adds_up &= total == static_cast<int>(n);
    }
    checks.report("the counters of a Space-Saving sketch always add up to the number of requests", adds_up);
    // Two programs add 2 rooms each, 3 are free. One step: check and change. Two steps: look first, change later.
    struct Rooms {
        std::string at;
        int reserved;
        bool operator<(const Rooms& o) const { return std::tie(at, reserved) < std::tie(o.at, o.reserved); }
    };
    const auto rooms = [](bool one_step) {
        const auto r = explore(Rooms{"..", 7}, [one_step](const Rooms& s) {
            std::vector<std::pair<std::string, Rooms>> next;
            for (std::size_t i = 0; i < 2; ++i) {
                Rooms t = s;
                if (s.at[i] == '.' && s.reserved + 2 <= 10) {
                    t.at[i] = one_step ? 'd' : 'l';
                    t.reserved += one_step ? 2 : 0;
                    next.push_back({"check", t});
                }
                if (s.at[i] == 'l') {
                    t.at[i] = 'd';
                    t.reserved += 2;
                    next.push_back({"change", t});
                }
            }
            return next;
        });
        int most_reserved = 0;
        for (const Rooms& s : r.states) most_reserved = std::max(most_reserved, s.reserved);
        return most_reserved;
    };
    checks.report("check and change in one step: at most 10 rooms; in two steps: 11",
                  rooms(true) == 9 && rooms(false) == 11);
    int left = 5, undone = 0, crashes = 0;
    while (left > 0) {
        if (rng.random() < 0.6)
            ++crashes;  // the log keeps what was undone
        else {
            --left;
            ++undone;
        }
    }
    checks.report("5 changes to undo: 5 successful steps, whatever the crashes", undone == 5,
                  f("{} crashes in between", crashes));
    checks.report("two replicas pay 80 of 100 each: −60; with 50 each it stays at 0 or more",
                  100 - 80 - 80 == -60 && 100 - 50 - 50 >= 0);
    // LRU: the content is always the k most recent keys, for every sequence of up to 8 requests.
    bool recent = true, inside = true;
    i64 sequences = 0;
    std::vector<int> t;
    const std::function<void(int)> all_traces = [&](int known) {
        if (t.size() == 8) return;
        for (int k = 1; k <= known + 1; ++k) {
            t.push_back(k);
            ++sequences;
            std::vector<int> order;  // different keys, the most recent one first
            for (std::size_t i = t.size(); i-- > 0;)
                if (std::find(order.begin(), order.end(), t[i]) == order.end()) order.push_back(t[i]);
            std::vector<std::set<int>> content;
            for (const int slots : {3, 4}) {
                Cache c{Policy::lru, slots};
                for (const int key : t) c.access(key);
                content.push_back({c.key.begin(), c.key.begin() + c.used});
                recent &= content.back() == std::set<int>(order.begin(), order.begin() + std::min<std::ptrdiff_t>(
                                                                                             slots, std::ssize(order)));
            }
            inside &= std::includes(content[1].begin(), content[1].end(), content[0].begin(), content[0].end());
            all_traces(std::max(known, k));
            t.pop_back();
        }
    };
    all_traces(0);
    checks.report("LRU holds the k most recent keys, so 3 slots are always a part of 4", recent && inside,
                  f("{:,} sequences", sequences));
}

void bounds(Checks& checks) {
    checks.section("7. Bounds");
    const auto through = [](TokenBucket b, const std::vector<double>& sent) {
        std::vector<double> in;
        for (const double t : sent)
            if (b.allow(t)) in.push_back(t);
        return in;
    };
    checks.report("3 tokens, 1 per second: 5 requests at 0, 0, 0, 1 and 2 s all get through",
                  through({3, 1}, {0, 0, 0, 1, 2}).size() == 5);
    std::vector<double> attack(100, 0.0);
    for (int k = 1; k <= 100; ++k) attack.push_back(k / 100.0);
    checks.report("100 tokens, 100 per second: 200 requests within one second",
                  most_in_a_window(through({100, 100}, attack), 1) == 200);
    Random rng(5);
    bool never_more = true;
    for (int run = 0; run < 300; ++run) {
        const double size = static_cast<double>(rng.randint(1, 20)), rate = static_cast<double>(rng.randint(1, 20));
        std::vector<double> sent;
        for (double t = 0; t < 40; t += rng.random() < 0.3 ? 0 : rng.expovariate(2 * rate)) sent.push_back(t);
        const auto in = through({size, rate}, sent);
        for (const double d : {0.1, 0.5, 1.0, 3.0, 10.0})
            never_more &= most_in_a_window(in, d) <= size + rate * d + 1e-6;
    }
    checks.report("random buckets and traffic: never more than b + r · d in any window", never_more);
    // The worst case of the promise is reached: 20,000 requests spread over 50 counters, then a new key.
    std::vector<int> round_robin;
    for (int i = 0; i < 20000; ++i) round_robin.push_back(i % 50);
    round_robin.push_back(50);
    checks.report("a new key after 20,000 requests in 50 counters is too high by exactly 400",
                  space_saving(round_robin, 50).at(50) - 1 == 400);
    bool rules = true, triangle = true;
    for (int i = 0; i < 100000; ++i) {
        const double a = rng.uniform(-9, 9), b = rng.uniform(-9, 9), c = rng.uniform(-9, 9), u = a + rng.random(),
                     v = b + rng.random(), k = rng.random();
        rules &= a + b <= u + v && k * a <= k * u && -a >= -u;
        triangle &= std::abs(a - c) <= std::abs(a - b) + std::abs(b - c) + 1e-12;
    }
    checks.report("the rules for inequalities, and the triangle inequality", rules && triangle);
    // A file gets one record per hour. It closes when it is 7 days old and is deleted 7 days after its last record.
    double file_start = 0, last_record = 0, first_record_dies = 0;
    for (double hour = 0; first_record_dies == 0; ++hour) {
        if (hour - file_start <= 7 * 24) last_record = hour;  // the file is still open
        if (hour - last_record > 7 * 24) first_record_dies = hour - file_start;
    }
    checks.report("a record can live about 14 days, not 7", near(first_record_dies / 24, 14, 0.1),
                  f("{:.2f} days", first_record_dies / 24));
    checks.report("100 addresses × 10 per hour × 6 hours = 6,000", 100 * 10 * 6 == 6000);
    checks.report("50 counters, 20,000 requests: the smallest is at most 400", 20000 / 50 == 400);
    bool least_is_small = true, sandwich = true, errors = true;
    for (int run = 0; run < 200; ++run) {
        const int k = static_cast<int>(rng.randint(2, 40)), n = static_cast<int>(rng.randint(100, 3000));
        std::vector<int> stream;
        std::map<int, int> truth;
        for (int i = 0; i < n; ++i) {
            stream.push_back(static_cast<int>(std::min(200.0, rng.paretovariate(0.8))));
            ++truth[stream.back()];
        }
        const auto few = misra_gries(stream, k), saving = space_saving(stream, k);
        int least = n;
        for (const auto& [key, c] : saving) least = std::min(least, c);
        least_is_small &= static_cast<int>(saving.size()) < k || least * k <= n;
        for (const auto& [key, count] : truth) {
            const int c = few.contains(key) ? few.at(key) : 0;
            sandwich &= c <= count && c * k >= count * k - n;
            if (saving.contains(key)) errors &= saving.at(key) >= count && (saving.at(key) - count) * k <= n;
        }
    }
    checks.report("smallest ≤ average, and no Space-Saving count is wrong by more than N/k (200 random streams)",
                  least_is_small && errors);
    checks.report("Misra-Gries: f − N/k ≤ counter ≤ f for every key", sandwich);
    checks.report("light needs 2 · 5570 / 200 = 55.7 ms, two clocks of 4 ms differ by at most 8 ms",
                  near(2 * 5570 / 200.0, 55.7) && 4 + 4 == 8);
    checks.report("58.3% − 39.1% = 19.2 points", near(58.3 - 39.1, 19.2));
    const std::vector<std::vector<double>> round_trip = {
        {0, 80, 160}, {80, 0, 220}, {160, 220, 0}};  // ms: US, Europe, Tokyo
    std::vector<double> commit;
    for (std::vector<double> far : round_trip) {
        std::sort(far.begin(), far.end());
        commit.push_back(far[1]);  // a majority of 3 is the leader and the server that is nearest to it
    }
    checks.report("three continents: a write takes 80 ms or 160 ms, it depends on the leader",
                  commit == std::vector<double>{80, 80, 160});
    bool later_is_larger = true;
    for (int i = 0; i < 100000; ++i) {  // Spanner: a clock shows an interval that contains the true time
        const auto interval = [&](double now) { return std::pair(now - rng.uniform(0, 7), now + rng.uniform(0, 7)); };
        double now = rng.uniform(0, 1000);
        const double s1 = interval(now).second;
        while (interval(now).first <= s1) now += 0.05;  // commit wait
        const double finish = now, start = finish + rng.uniform(0, 0.01), s2 = interval(start).second;
        later_is_larger &= s1 < finish && finish <= start && start <= s2 && s1 < s2;
    }
    checks.report("commit wait: the later transaction always gets the later stamp (100,000 pairs)", later_is_larger);
    bool both_sides = true;
    for (int difference = -1000; difference <= 1000; ++difference)
        both_sides &= (std::abs(difference) <= 300) == (-300 <= difference && difference <= 300);
    checks.report("|now − t| ≤ 300 is the same as −300 ≤ now − t ≤ 300", both_sides);
    const auto login_ends = [](int minutes_between_clicks, int idle_limit, int maximum_age) {
        const int year = 365 * 24 * 60;
        for (int age = 0; age < year; age += minutes_between_clicks)
            if (minutes_between_clicks > idle_limit || age > maximum_age) return age;
        return year;
    };
    checks.report("a click every 29 minutes: a limit of 30 idle minutes never ends the login, a maximum age does",
                  login_ends(29, 30, 1 << 30) == 365 * 24 * 60 && login_ends(29, 30, 12 * 60) < 13 * 60);
    const auto per_clock_second = [](const std::vector<double>& sent) {
        std::map<int, int> used;
        std::vector<double> in;
        for (const double t : sent)
            if (used[static_cast<int>(t)]++ < 100) in.push_back(t);
        return in;
    };
    std::vector<double> edge(100, 0.99);
    edge.insert(edge.end(), 100, 1.0);
    std::vector<double> flood;
    for (int i = 0; i < 20000; ++i) flood.push_back(rng.uniform(0, 20));
    std::sort(flood.begin(), flood.end());
    checks.report("a limit per clock second: 200 requests within 0.01 s, never more in one second",
                  most_in_a_window(per_clock_second(edge), 0.0101) == 200 &&
                      most_in_a_window(per_clock_second(flood), 0.999999) <= 200);
}

void testing(Checks& checks) {
    checks.section("8. Testing is not proof");
    checks.report("300 runs miss a bug of 1 in 1,000 with 74%, of 1 in 100 with 4.9%",
                  near(std::pow(0.999, 300), 0.74, 5e-3) && near(std::pow(0.99, 300), 0.049, 5e-4));
    checks.report("0.99^300 = 0.0490, 0.999^3000 = 0.0497, e^−3 = 0.0498",
                  near(std::pow(0.99, 300), 0.0490, 5e-5) && near(std::pow(0.999, 3000), 0.0497, 5e-5) &&
                      near(std::exp(-3), 0.0498, 5e-5));
    bool below = true;
    for (int n = 3; n <= 100000; n += n / 7 + 1)
        below &= std::pow(1 - 3.0 / n, n) <= std::exp(-3) && std::exp(-3) < 0.05;
    for (double y = -5; y <= 5; y += 0.01) below &= 1 - y <= std::exp(-y) + 1e-15;
    checks.report("the rule of three: 1 − x ≤ e^−x, so with p = 3/N all runs are clean with at most e^−3 < 5%", below);
    const Search eleven = search_all_traces(Policy::fifo, 3, 11), twelve = search_all_traces(Policy::fifo, 3, 12);
    checks.report("FIFO: all 678,570 sequences of 11 requests pass", eleven.traces == 678570 && eleven.worse == 0);
    checks.report("8 of the 4,213,597 sequences of 12 requests fail", twelve.traces == 4213597 && twelve.worse == 8);
    Random rng(0);
    int found = 0;
    for (int run = 0; run < 20000; ++run) {
        Cache small{Policy::fifo, 3}, large{Policy::fifo, 4};
        for (int i = 0; i < 1000; ++i) {
            const int k = static_cast<int>(rng.randint(1, 5));
            small.access(k);
            large.access(k);
        }
        found += large.misses > small.misses;
    }
    checks.report("20,000 random sequences of 1,000 requests all pass", found == 0);
    const i64 low = i64{1} << 30, high = (i64{1} << 30) + 5;
    checks.report("(low + high) / 2 does not fit into an int for more than a billion elements",
                  low + high > INT32_MAX && high <= INT32_MAX && low > 1000000000);
    // One token takes T microseconds. The bucket is full again at time F. Whole numbers, so nothing is rounded.
    bool agree = true;
    int decisions = 0, allowed = 0;
    for (int run = 0; run < 100; ++run) {
        const i64 T = rng.randint(1, 1000), b = rng.randint(1, 20);
        i64 missing = 0, full_at = 0, now = 0, last = 0;  // `missing` = tokens the bucket lacks, times T
        for (int i = 0; i < 500; ++i, ++decisions) {
            now += rng.randint(0, 2 * T);
            missing = std::max<i64>(0, missing - (now - last));
            last = now;
            const bool by_tokens = b * T - missing >= T;
            const i64 F = std::max(full_at, now);
            const bool by_time = F + T - now <= b * T;
            agree &= by_tokens == by_time && (F - now <= (b - 1) * T) == by_time;
            if (by_tokens) missing += T;
            if (by_time) full_at = F + T;
            allowed += by_time;
        }
    }
    checks.report("token bucket: tokens and time stamps always decide the same",
                  agree && allowed > 0 && allowed < decisions, f("{:,} decisions", decisions));
    checks.report("3,000 clean runs: below 0.1%, up to 1,000 failures per year",
                  near(3.0 / 3000, 0.001) && near(0.001 * 1e6, 1000));
}

void practice(Checks& checks) {
    checks.section("9. Practice, interview check and the walkthrough");
    checks.report("orders: 252, 756,756 (13 minutes) and 11,732,745,024 (136 days)",
                  near(choose(10, 5), 252) && near(choose(15, 5) * choose(10, 5), 756756) &&
                      near(choose(20, 5) * choose(15, 5) * choose(10, 5), 11732745024.0) &&
                      near(756756 / 60000.0, 12.6, 0.05) && near(11732745024.0 / 86400000, 136, 0.5));
    Random rng(6);
    bool sure = true, unsure = false;
    for (int i = 0; i < 200000; ++i) {
        const double a = rng.uniform(0, 100), b = a + rng.uniform(-60, 60), stamp_a = a + rng.uniform(-10, 10),
                     stamp_b = b + rng.uniform(-10, 10);
        if (stamp_b - stamp_a > 20) sure &= a < b;
        if (stamp_b - stamp_a > 15 && stamp_b - stamp_a < 20) unsure |= a > b;
    }
    checks.report("clocks of ±10 ms: more than 20 ms apart is sure, 15 ms is not", sure && unsure);
    checks.report("the queue: 40 + 0 + 950 = 990, so 10 jobs have disappeared", 1000 - (40 + 0 + 950) == 10);
    checks.report("two regions 4,000 km apart: at least 40 ms; 30 ms reach 3,000 km",
                  near(2 * 4000 / 200.0, 40) && near(30 * 200 / 2.0, 3000));
    checks.report("the nightly test sees the bug with 4.9%, and it happens 43 times per day",
                  near(100 * (1 - std::pow(1 - 1 / 2e6, 1e5)), 4.9, 0.05) && near(86.4e6 / 2e6, 43, 0.5));
    checks.report("4 gateways of 25: at most 100; 5 gateways: 125", 4 * 25 == 100 && 5 * 25 == 125);
    checks.report("3 in 10,000 at 1,000 per second: about 1,000 failures per hour",
                  near(3e-4 * 1000 * 3600, 1000, 100));
    int both = 0;
    for (const auto& order : all_orders({2, 2})) {
        bool busy = false, free_seen[2] = {}, looked[2] = {};
        int inside = 0;
        for (const int p : order) {
            if (!looked[p]) {
                looked[p] = true;
                free_seen[p] = !busy;
            } else if (free_seen[p]) {
                busy = true;
                ++inside;
            }
        }
        both += inside == 2;
    }
    checks.report("look, then set: two threads get in with 4 of the 6 orders", both == 4);
    const auto broken = lock_states(Lock::look_then_set, 3);
    checks.report("the model checker finds it too: 45 states with 3 threads",
                  broken.states.size() == 45 && std::any_of(broken.states.begin(), broken.states.end(),
                                                            [](const LockState& s) { return s.inside() == 2; }));
    checks.report("1 ns of 1 ms: about 173 failures per day, and 82% of the test series see none",
                  near(2e-6 * 86.4e6, 172.8) && near(std::pow(1 - 2e-6, 100000), 0.82, 5e-3));
}

}  // namespace

int main() {
    Checks checks("Logic and proof");
    if_then(checks);
    quantifiers(checks);
    cases(checks);
    contradiction(checks);
    induction(checks);
    invariants(checks);
    bounds(checks);
    testing(checks);
    practice(checks);
    return checks.finish();
}
