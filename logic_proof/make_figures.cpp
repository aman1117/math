/// Draw the pictures used in logic_proof/README.md (saved to logic_proof/images/). Every order, state,
/// cache and count in them comes from logic_proof/small_systems.hpp.
///
///     ./run logic_proof/make_figures
#include <cmath>
#include <set>

#include "common/plot.hpp"
#include "common/random.hpp"
#include "common/text.hpp"
#include "logic_proof/small_systems.hpp"

using namespace lab;
using namespace lab::plot;
using namespace logic_proof;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#d9efd9", PALE_RED = "#fbd5d5",
                  PALE_GREY = "#f1f1f1";

void save(Figure& fig, const std::string& name) { fig.save("logic_proof/images/" + name + ".svg"); }

/// An empty drawing area with the given limits.
void canvas(Axes& a, double x0, double x1, double y0, double y1) {
    a.set_xlim(x0, x1);
    a.set_ylim(y0, y1);
    a.axis_off();
}

// ---------------------------------------------------------------- 1. if-then with a Bloom filter

void fig_if_then() {
    struct Key {
        std::string name;
        std::vector<int> bits;
        double x;
    };
    const std::vector<Key> added = {{"cat", {1, 4, 6}, 2.4}, {"dog", {2, 4, 7}, 5.6}},
                           asked = {{"cow", {1, 2, 5}, 2.4}, {"hen", {1, 2, 7}, 5.6}};
    std::vector<int> bit(8, 0);
    for (const Key& k : added)
        for (const int b : k.bits) bit[static_cast<std::size_t>(b)] = 1;
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.05, 1}});
    Axes& a = *ax[0];
    canvas(a, -0.2, 8.2, -3.5, 4.1);
    for (int b = 0; b < 8; ++b) {
        a.rect(b, 0, 1, 1, fc(bit[static_cast<std::size_t>(b)] ? PALE : "white"), ec("#555555"), lw(1.2));
        a.text(b + 0.5, 0.5, f("{}", bit[static_cast<std::size_t>(b)]), ha("center"), va("center"), fontsize(13),
               bold());
        a.text(b + 0.94, 0.09, f("{}", b), ha("right"), va("bottom"), fontsize(9), color(GREY));
    }
    for (const Key& k : added) {
        a.box(k.x, 3.2, 1.5, 0.75, k.name, fc(PALE_GREEN), ec(GREEN), fontsize(12));
        for (const int b : k.bits) a.arrow({k.x, 2.8}, {b + 0.5, 1.05}, color(GREEN), lw(1.4), shrink(1));
    }
    for (const Key& k : asked) {
        a.box(k.x, -2.2, 1.5, 0.75, k.name, fc(PALE_ORANGE), ec(ORANGE), fontsize(12));
        for (const int b : k.bits) {
            const bool zero = !bit[static_cast<std::size_t>(b)];
            a.arrow({k.x, -1.8}, {b + 0.5, -0.05}, color(zero ? RED : ORANGE), lw(zero ? 2.2 : 1.4), shrink(1));
        }
    }
    a.text(0, 3.2, "added:", va("center"), fontsize(11), color(GREEN), bold());
    a.text(0, -2.2, "asked:", va("center"), fontsize(11), color(ORANGE), bold());
    a.text(2.4, -2.75, "bit 5 is 0:\ncertainly never added", ha("center"), va("top"), fontsize(10.5), color(RED));
    a.text(5.9, -2.75, "all three are 1:\nmaybe added", ha("center"), va("top"), fontsize(10.5));
    a.set_title("A filter with 8 bits, 3 bits per key", bold());

    Axes& g = *ax[1];
    canvas(g, -2.6, 8.2, -2.4, 5.2);
    const auto cell = [&](int col, int row, const std::string& text, const std::string& face, const std::string& edge) {
        g.rect(col * 4, 2 - row * 2, 4, 2, fc(face), ec(edge), lw(1.6));
        g.text(col * 4 + 2, 3 - row * 2, text, ha("center"), va("center"), fontsize(12), bold(), color(edge));
    };
    cell(0, 0, "cat, dog", PALE_GREEN, GREEN);
    cell(1, 0, "never happens", PALE_RED, RED);
    cell(0, 1, "hen", PALE_ORANGE, ORANGE);
    cell(1, 1, "cow", PALE_ORANGE, ORANGE);
    g.text(2, 4.2, "all its bits are 1", ha("center"), fontsize(11), bold());
    g.text(6, 4.2, "some bit is 0", ha("center"), fontsize(11), bold());
    g.text(-0.2, 3, "added", ha("right"), va("center"), fontsize(11), bold());
    g.text(-0.2, 1, "never added", ha("right"), va("center"), fontsize(11), bold());
    g.text(2, -0.25, "two boxes are possible:\nmaybe added", ha("center"), va("top"), fontsize(10.5));
    g.text(6, -0.25, "only one box is left:\nnever added", ha("center"), va("top"), fontsize(10.5), color(RED));
    g.set_title("\"If added, then all bits are 1\" empties one box", bold());
    save(fig, "if_then");
}

// ---------------------------------------------------------------- 2. for every write a machine, or one machine for
// every write

void fig_every_some() {
    Figure fig(12, 3.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {0.72, 1}});
    const std::vector<std::string> machine = {"A", "B", "C"};
    // Left: any two of the three machines store a write. Right: every machine stores the writes in order.
    const std::vector<std::set<int>> any = {{1, 3}, {1, 2}, {2, 3}}, logs = {{1, 2, 3, 4, 5}, {1, 2, 3, 4}, {1, 2}};
    for (int panel = 0; panel < 2; ++panel) {
        const auto& has = panel == 0 ? any : logs;
        const int writes = panel == 0 ? 3 : 5;
        Axes& a = *ax[static_cast<std::size_t>(panel)];
        canvas(a, -1.7, panel == 0 ? 5.6 : 8.8, -0.65, 3.6);
        for (int w = 1; w <= writes; ++w) {
            int copies = 0;
            for (const auto& h : has) copies += static_cast<int>(h.count(w));
            a.text(w - 0.5, 3.15, f("write {}", w), ha("center"), fontsize(10), color(copies >= 2 ? "black" : GREY));
            for (std::size_t m = 0; m < 3; ++m) {
                const double y = 2 - static_cast<double>(m);
                if (has[m].count(w))
                    a.rect(w - 0.95, y + 0.08, 0.9, 0.84, fc(copies >= 2 ? PALE : PALE_GREY),
                           ec(copies >= 2 ? BLUE : GREY), lw(1.4));
                else if (panel == 0)
                    a.rect(w - 0.95, y + 0.08, 0.9, 0.84, fc("white"), ec(RED), ls("--"), lw(1.4));
            }
        }
        for (std::size_t m = 0; m < 3; ++m) {
            const double y = 2.5 - static_cast<double>(m);
            a.text(-0.15, y, "machine " + machine[m], ha("right"), va("center"), fontsize(10.5), bold());
            std::vector<int> missing;
            for (int w = 1; w <= (panel == 0 ? 3 : 4); ++w)
                if (!has[m].count(w)) missing.push_back(w);
            const bool all = missing.empty();
            std::string note = all ? "has every acknowledged write"
                                   : f("misses {} {}", missing.size() == 1 ? "write" : "writes", missing[0]);
            if (missing.size() > 1) note += f(" and {}", missing[1]);
            a.text(writes + 0.25, y, note, va("center"), fontsize(10), color(all ? GREEN : RED));
        }
        a.text(-1.7, -0.4,
               panel == 0 ? "Every column has two machines. No row is complete."
                          : "Write 5 is on one machine only, so it is not acknowledged yet.",
               fontsize(10.5), va("center"));
        a.set_title(panel == 0 ? "Any two machines store a write" : "Every machine stores the writes in order", bold());
    }
    save(fig, "every_some");
}

// ---------------------------------------------------------------- 3. more memory, more misses

void fig_more_memory() {
    const std::vector<int> trace = search_all_traces(Policy::fifo, 3, 12).examples.at(0);
    Figure fig(12, 5.4);
    auto ax = fig.subplots(2, 1, {.height_ratios = {3, 4}});
    for (int panel = 0; panel < 2; ++panel) {
        const int slots = 3 + panel;
        Axes& a = *ax[static_cast<std::size_t>(panel)];
        canvas(a, -2.4, 14.2, -0.15, slots + 1.25);
        Cache c{Policy::fifo, slots};
        for (std::size_t i = 0; i < trace.size(); ++i) {
            const double x = static_cast<double>(i);
            const bool hit = c.access(trace[i]);
            a.text(x + 0.5, slots + 0.5, f("{}", trace[i]), ha("center"), va("center"), fontsize(12), bold(),
                   color(hit ? GREEN : RED));
            for (int s = 0; s < slots; ++s) {
                const bool full = s < c.used, fresh = !hit && s == c.used - 1;
                a.rect(x + 0.06, s, 0.88, 0.92,
                       fc(fresh  ? PALE_RED
                          : full ? PALE
                                 : "white"),
                       ec(full ? "#8899bb" : "#cccccc"), lw(1));
                if (full)
                    a.text(x + 0.5, s + 0.46, f("{}", c.key[static_cast<std::size_t>(s)]), ha("center"), va("center"),
                           fontsize(11));
            }
        }
        a.text(-0.2, slots + 0.5, "request", ha("right"), va("center"), fontsize(10.5));
        a.text(-0.2, 0.46, "goes next", ha("right"), va("center"), fontsize(10.5), color(GREY));
        a.text(12.35, slots / 2.0, f("{} slots:\n{} misses", slots, c.misses), va("center"), fontsize(12.5), bold(),
               color(panel ? RED : "black"));
    }
    ax[0]->set_title("The same 12 requests (red: miss, green: hit). FIFO throws out the key that came in first",
                     bold());
    save(fig, "more_memory");
}

// ---------------------------------------------------------------- 4. all orders of a read and a write

void fig_ten_orders() {
    const auto orders = all_orders({3, 2});
    const std::vector<std::vector<std::string>> step = {{"look", "read", "store"}, {"change", "delete"}};
    Figure fig(10.5, 5.4);
    Axes& a = fig.axes();
    canvas(a, -0.75, 8.6, -0.1, 11.3);
    for (std::size_t i = 0; i < orders.size(); ++i) {
        const double y = 9 - static_cast<double>(i);
        std::vector<std::size_t> done = {0, 0};
        const Cached end = race(orders[i], false);
        const bool bad = end == Cached::old_value;
        if (bad) a.rect(-0.55, y - 0.02, 8.95, 1.0, fc(PALE_RED), ec(RED), lw(1.8));
        a.text(-0.12, y + 0.48, f("{}", i + 1), ha("right"), va("center"), fontsize(10.5), color(GREY));
        for (std::size_t k = 0; k < orders[i].size(); ++k) {
            const auto p = static_cast<std::size_t>(orders[i][k]);
            a.rect(static_cast<double>(k) * 1.25 + 0.05, y + 0.1, 1.15, 0.76, fc(p == 0 ? PALE : PALE_ORANGE),
                   ec(p == 0 ? BLUE : ORANGE), lw(1.1));
            a.text(static_cast<double>(k) * 1.25 + 0.625, y + 0.48, step[p][done[p]++], ha("center"), va("center"),
                   fontsize(10.5));
        }
        a.text(6.55, y + 0.48,
               end == Cached::nothing ? "nothing"
               : bad                  ? "the OLD value"
                                      : "the new value",
               va("center"), fontsize(10.5), color(bad ? RED : "black"), bad ? bold() : fontsize(10.5));
    }
    a.rect(0.05, 10.72, 0.3, 0.36, fc(PALE), ec(BLUE), lw(1.1));
    a.text(0.45, 10.9, "reader: look in the cache, read the database, store in the cache", va("center"), fontsize(10.5),
           color(BLUE));
    a.rect(0.05, 10.12, 0.3, 0.36, fc(PALE_ORANGE), ec(ORANGE), lw(1.1));
    a.text(0.45, 10.3, "writer: change the database, delete from the cache", va("center"), fontsize(10.5),
           color(ORANGE));
    a.text(6.55, 10.3, "the cache then holds", va("center"), fontsize(10.5), color(GREY));
    save(fig, "ten_orders");
}

// ---------------------------------------------------------------- 5. six votes from five servers

void fig_six_votes() {
    Figure fig(10, 2);
    Axes& a = fig.axes();
    canvas(a, -0.2, 13.1, -0.85, 1.85);
    for (int i = 0; i < 6; ++i) {
        const double x = i * 1.55 + (i >= 3 ? 0.55 : 0);
        const bool exists = i < 5, first = i < 3;
        a.rect(x, 0, 1.3, 1.1,
               fc(!exists ? "white"
                  : first ? PALE
                          : PALE_ORANGE),
               ec(!exists ? RED
                  : first ? BLUE
                          : ORANGE),
               ls(exists ? "-" : "--"), lw(1.8));
        a.text(x + 0.65, 0.55, exists ? f("vote {}", i + 1) : "vote 6 ?", ha("center"), va("center"), fontsize(11.5),
               color(exists ? "black" : RED), bold());
        a.text(x + 0.65, -0.3, exists ? f("server {}", i + 1) : "nobody left", ha("center"), va("top"), fontsize(10.5),
               color(exists ? GREY : RED));
    }
    a.text(2.2, 1.42, "3 votes for the first winner", ha("center"), fontsize(11), color(BLUE));
    a.text(7.4, 1.42, "3 votes for the second winner", ha("center"), fontsize(11), color(ORANGE));
    a.text(10.1, 0.55, "two winners need 6 votes,\nfive servers have 5", va("center"), fontsize(11.5), bold());
    save(fig, "six_votes");
}

// ---------------------------------------------------------------- 6. two worlds that look the same

void fig_same_view() {
    Figure fig(12, 4.7);
    auto ax = fig.subplots(1, 2);
    for (int world = 0; world < 2; ++world) {
        Axes& a = *ax[static_cast<std::size_t>(world)];
        canvas(a, -3.1, 9.2, -2.2, 6.4);
        a.rect(-3, 0.1, 4.1, 5.4, fc(PALE), ec("none"), zorder(0.5));
        a.plot({0.5, 0.5}, {0.3, 5}, color("black"), lw(1.6));
        a.plot({7, 7}, {0.3, 5}, color("black"), lw(1.6));
        a.text(0.5, 5.75, "sender", ha("center"), fontsize(11.5), bold());
        a.text(7, 5.75, "receiver", ha("center"), fontsize(11.5), bold());
        a.text(0.2, 4.5, "sends the message", ha("right"), va("center"), fontsize(10));
        a.text(0.2, 1.9, "hears nothing", ha("right"), va("center"), fontsize(10));
        a.text(0.2, 0.7, "send it again?", ha("right"), va("center"), fontsize(10), bold());
        if (world == 0) {
            a.arrow({0.5, 4.5}, {3.8, 3.9}, color(BLUE), lw(1.8), shrink(0));
            a.text(4.15, 3.85, "×", ha("center"), va("center"), fontsize(22), color(RED), bold());
            a.text(4.6, 3.3, "message lost", ha("center"), va("center"), fontsize(10), color(RED));
        } else {
            a.arrow({0.5, 4.5}, {7, 3.5}, color(BLUE), lw(1.8), shrink(0));
            a.arrow({7, 3.3}, {4.4, 2.7}, color(BLUE), lw(1.8), shrink(0));
            a.text(4.05, 2.65, "×", ha("center"), va("center"), fontsize(22), color(RED), bold());
            a.text(4.0, 2.05, "reply lost", ha("center"), va("center"), fontsize(10), color(RED));
            a.text(7.25, 3.5, "gets it", va("center"), fontsize(10));
        }
        a.text(-3, -0.75, "If it sends again:", va("center"), fontsize(11));
        a.text(-3, -1.75, "If it gives up:", va("center"), fontsize(11));
        a.text(2.1, -0.75, world == 0 ? "the message arrives once" : "it can arrive TWICE", va("center"), fontsize(11),
               color(world == 0 ? GREEN : RED), bold());
        a.text(2.1, -1.75, world == 0 ? "it NEVER arrives" : "the message arrived once", va("center"), fontsize(11),
               color(world == 0 ? RED : GREEN), bold());
        a.set_title(world == 0 ? "World 1: the message is lost" : "World 2: the reply is lost", bold());
    }
    save(fig, "same_view");
}

// ---------------------------------------------------------------- 7. growing one server at a time

void fig_growing() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 4, {.width_ratios = {1.7, 2.95, 4.2, 5.45}});
    std::vector<std::vector<int>> server(1);
    for (int k = 1; k <= 12; ++k) server[0].push_back(k);
    for (std::size_t n = 1; n <= 4; ++n) {
        if (n > 1) {  // the new server takes the same part, 1/n, from the end of every old one
            std::vector<int> fresh;
            for (auto& s : server) {
                const std::size_t give = s.size() / n;
                fresh.insert(fresh.end(), s.end() - static_cast<std::ptrdiff_t>(give), s.end());
                s.resize(s.size() - give);
            }
            server.push_back(fresh);
        }
        Axes& a = *ax[n - 1];
        canvas(a, -0.35, static_cast<double>(n) * 1.25 + 0.1, -1.4, 13.2);
        for (std::size_t s = 0; s < n; ++s) {
            const double x = static_cast<double>(s) * 1.25;
            const bool fresh = n > 1 && s == n - 1;
            for (std::size_t k = 0; k < server[s].size(); ++k) {
                a.rect(x, static_cast<double>(k), 1, 0.9, fc(fresh ? PALE_ORANGE : PALE), ec(fresh ? ORANGE : BLUE),
                       lw(1));
                a.text(x + 0.5, static_cast<double>(k) + 0.43, f("{}", server[s][k]), ha("center"), va("center"),
                       fontsize(9.5));
            }
            a.text(x + 0.5, static_cast<double>(server[s].size()) + 0.35, f("{}", server[s].size()), ha("center"),
                   fontsize(12.5), bold(), color(fresh ? ORANGE : BLUE));
            a.text(x + 0.5, -0.35, f("S{}", s + 1), ha("center"), va("top"), fontsize(10.5));
        }
        a.set_title(n == 1 ? "1 server" : f("{} servers", n), bold());
    }
    save(fig, "growing");
}

// ---------------------------------------------------------------- 8. the states of a lock and its invariant

void fig_lock_states() {
    struct Place {
        std::string at;
        bool busy;
        double x, y;
    };
    const std::vector<Place> places = {{"..", false, 1.7, 3},    {"I.", true, 5.1, 4.7},   {".I", true, 5.1, 1.3},
                                       {"I.", false, 10.7, 4.7}, {".I", false, 10.7, 1.3}, {"..", true, 10.7, 3},
                                       {"II", true, 15.8, 3.9},  {"II", false, 15.8, 2.1}};
    Figure fig(12.5, 5.2);
    Axes& a = fig.axes();
    canvas(a, -0.2, 17.9, -0.2, 7);
    const auto zone = [&](double x, double w, const std::string& face, const std::string& edge,
                          const std::string& title) {
        a.rect(x, 0.1, w, 5.75, fc(face), ec(edge), lw(1.4), rounding(0.25), zorder(0.5));
        a.text(x + w / 2, 6.05, title, ha("center"), fontsize(11), color(edge), bold());
    };
    zone(0, 6.9, "#eef8ee", GREEN, "threads inside = busy");
    zone(8.85, 3.7, PALE_GREY, GREY, "at most one inside,\nbut not equal to busy");
    zone(14.1, 3.4, "#fdecec", RED, "two inside");
    const auto find = [&](const LockState& s) {
        return *std::find_if(places.begin(), places.end(),
                             [&](const Place& p) { return p.at == s.at && p.busy == s.busy; });
    };
    for (const Place& p : places) {
        const LockState s{p.at, p.busy};
        const int in = s.inside();
        const std::string who = in == 0          ? "nobody inside"
                                : in == 2        ? "A and B inside"
                                : p.at[0] == 'I' ? "A inside"
                                                 : "B inside";
        const std::string edge = in == 2 ? RED : in == (p.busy ? 1 : 0) ? GREEN : GREY;
        a.box(p.x, p.y, 2.75, 1.0, who + f("\nbusy = {}", p.busy ? 1 : 0), fc("white"), ec(edge), fontsize(10.5),
              lw(1.6));
        // The steps of the lock that start here: draw those that stay in the green zone or lead to two inside.
        for (const auto& [what, t] : lock_steps(Lock::exchange, s)) {
            const Place q = find(t);
            const bool stays = in == (p.busy ? 1 : 0), breaks = in < 2 && t.inside() == 2;
            if (!stays && !breaks) continue;
            const bool enters = t.inside() > in;
            if (stays && !enters) continue;  // drawn as the other end of the double arrow
            const double right = p.x + 1.42, left = q.x - 1.42;
            if (stays)
                a.arrow({p.x + 0.4, p.y + (q.y > p.y ? 0.55 : -0.55)}, {left, q.y}, color(GREEN), arrowstyle("<->"),
                        lw(1.8), shrink(0));
            else
                a.arrow({right, p.y}, {left, q.y + (p.y > q.y ? 0.25 : -0.25)}, color(RED), lw(1.8), shrink(0));
        }
    }
    a.text(1.35, 4.45, "A enters\nor leaves", ha("center"), va("center"), fontsize(10), color(GREEN));
    a.text(1.35, 1.5, "B enters\nor leaves", ha("center"), va("center"), fontsize(10), color(GREEN));
    a.text(13.35, 4.85, "B enters", ha("center"), va("center"), fontsize(10), color(RED));
    a.text(13.4, 1.75, "A enters", ha("center"), va("center"), fontsize(10), color(RED));
    for (const double y : {4.7, 1.3}) {
        a.arrow({6.5, y}, {9.3, y}, color(ORANGE), ls("--"), lw(2.2), shrink(0));
        a.text(7.88, y + (y > 3 ? 0.38 : -0.38), "lease ends", ha("center"), va("center"), fontsize(10), color(ORANGE),
               bold());
    }
    save(fig, "lock_states");
}

// ---------------------------------------------------------------- 9. a token bucket under its bound

void fig_token_bucket() {
    const TokenBucket bucket{3, 1};
    const double end = 6;
    Random rng(4);
    std::vector<double> attack, steady, random;
    for (double t = 0; t <= end; t += 0.01) attack.insert(attack.end(), t == 0 ? 3u : 1u, t);
    for (double t = 0.4; t <= end; t += 1) steady.push_back(t);
    for (double t = rng.expovariate(1.6); t <= end; t += rng.expovariate(1.6)) random.push_back(t);
    Figure fig(9.5, 5);
    Axes& a = fig.axes();
    a.fill_between(Vec{0, end}, Vec{3, 3 + end}, 10.5, color(PALE_RED), alpha(0.55), zorder(0.4));
    a.plot({0, end}, {3, 3 + end}, color(RED), lw(2.4));
    const auto stairs = [&](const std::vector<double>& sent, const std::string& c, double width) {
        TokenBucket b = bucket;
        Vec x = {0}, y = {0};
        for (const double t : sent)
            if (b.allow(t)) {
                x.insert(x.end(), {t, t});
                y.insert(y.end(), {y.back(), y.back() + 1});
            }
        x.push_back(end);
        y.push_back(y.back());
        a.plot(x, y, color(c), lw(width));
        return y.back();
    };
    const double hi = stairs(attack, ORANGE, 2.4), mid = stairs(random, GREY, 1.6), lo = stairs(steady, BLUE, 1.8);
    a.plot({2}, {5}, "o", color(RED), ms(9), zorder(5));
    a.annotate("2 seconds:\nat most 3 + 1 · 2 = 5", {2, 5}, {1.35, 8.1}, fontsize(10.5), color(RED));
    a.text(3.6, 8.2, "impossible", ha("center"), fontsize(11.5), color(RED), italic());
    a.text(5.95, 9.1, "3 + 1 · t", ha("right"), va("bottom"), fontsize(11.5), color(RED), bold());
    a.text(6.08, hi, "the attack", va("center"), fontsize(10.5), color(ORANGE), bold());
    a.text(6.08, mid, "random requests", va("center"), fontsize(10.5), color(GREY));
    a.text(6.08, lo, "one per second", va("center"), fontsize(10.5), color(BLUE));
    a.set_xlim(0, 7.6);
    a.set_ylim(0, 10.5);
    a.set_xticks({0, 1, 2, 3, 4, 5, 6});
    a.set_xlabel("seconds since the start of the window (bucket full at the start)");
    a.set_ylabel("requests let through so far");
    a.set_title("A bucket with 3 tokens, 1 new token per second", bold());
    save(fig, "token_bucket");
}

// ---------------------------------------------------------------- 10. a sandwich: truth between two bounds

void fig_sandwich() {
    const int N = 600, k = 20;
    Random rng(2);
    std::vector<int> keys;
    std::vector<double> weight;
    for (int i = 1; i <= 40; ++i) {
        keys.push_back(i);
        weight.push_back(1.0 / i);
    }
    const std::vector<int> stream = rng.choices(keys, weight, N);
    std::map<int, int> truth, count = misra_gries(stream, k);
    for (const int x : stream) ++truth[x];
    std::vector<int> order;
    for (const auto& [key, n] : truth) order.push_back(key);
    std::sort(order.begin(), order.end(),
              [&](int a, int b) { return std::pair(-truth[a], a) < std::pair(-truth[b], b); });
    order.resize(14);
    Figure fig(10.5, 4.6);
    Axes& a = fig.axes();
    const double slack = N / static_cast<double>(k);
    a.axhline(slack, color(GREEN), ls("--"), lw(1.5));
    Vec at;
    std::vector<std::string> names;
    for (std::size_t i = 0; i < order.size(); ++i) {
        const double x = static_cast<double>(i), low = count.contains(order[i]) ? count[order[i]] : 0;
        a.rect(x - 0.3, low, 0.6, slack, fc(PALE), ec(BLUE), lw(1.1), zorder(2));
        a.plot({x - 0.3, x + 0.3}, {low, low}, color(BLUE), lw(3.2), zorder(3));
        a.plot({x}, {static_cast<double>(truth[order[i]])}, "o", color("black"), ms(7), zorder(4));
        at.push_back(x);
        names.push_back(std::string(1, static_cast<char>('a' + i)));
    }
    const double top = truth[order[0]], low = count[order[0]];
    a.annotate(f("counter + {:g}: never too low", slack), {0.33, low + slack}, {2.9, low + slack}, fontsize(10.5),
               color(BLUE));
    a.annotate("the truth", {0.12, top}, {1.99, (2 * low + slack) / 2}, fontsize(10.5));
    a.annotate("the counter: never too high", {0.33, low}, {2.87, low}, fontsize(10.5), color(BLUE));
    a.text(13.5, slack + 3, f("N/k = {:g}: every key above this line has a counter", slack), ha("right"), va("bottom"),
           fontsize(10.5), color(GREEN));
    a.set_xticks(at, names);
    a.set_xlim(-0.7, 13.7);
    a.set_ylim(0, low + slack + 14);
    a.set_xlabel("key (the 14 most frequent of 40)");
    a.set_ylabel("requests");
    a.set_title(f("{} requests counted with only {} counters", N, k - 1), bold());
    save(fig, "sandwich");
}

// ---------------------------------------------------------------- 11. the best k of every shard are enough

void fig_top_k() {
    Random rng(5);
    std::vector<std::vector<int>> shard(3);
    std::vector<int> scores = {}, all = {};
    for (int s = 10; s <= 99; ++s) scores.push_back(s);
    scores = rng.sample(scores, 18);
    for (std::size_t i = 0; i < scores.size(); ++i) {
        shard[i % 3].push_back(scores[i]);
        all.push_back(scores[i]);
    }
    std::sort(all.rbegin(), all.rend());
    const std::set<int> best(all.begin(), all.begin() + 3);
    Figure fig(11, 4.6);
    Axes& a = fig.axes();
    canvas(a, -0.4, 15.4, -0.2, 7.5);
    for (std::size_t s = 0; s < 3; ++s) {
        std::sort(shard[s].rbegin(), shard[s].rend());
        const double x = static_cast<double>(s) * 2.7;
        a.rect(x - 0.2, 2.98, 2.2, 3.07, fc("#f3f7fe"), ec(BLUE), lw(1.8), rounding(0.15), zorder(0.8));
        a.text(x + 0.9, 6.95, f("shard {}", s + 1), ha("center"), fontsize(11.5), bold());
        for (std::size_t i = 0; i < 6; ++i) {
            const bool top = best.contains(shard[s][i]);
            a.rect(x, 5.05 - static_cast<double>(i), 1.8, 0.86, fc(top ? PALE_ORANGE : "white"),
                   ec(top ? ORANGE : "#aaaaaa"), lw(top ? 1.8 : 1), zorder(2));
            a.text(x + 0.9, 5.48 - static_cast<double>(i), f("{}", shard[s][i]), ha("center"), va("center"),
                   fontsize(11), zorder(3), color(i < 3 ? "black" : GREY));
        }
    }
    a.text(3.6, 6.32, "each shard returns its own best 3", ha("center"), fontsize(10.5), color(BLUE));
    a.arrow({7.7, 4.5}, {9.4, 4.5}, color("black"), lw(2), shrink(0));
    a.text(12.2, 6.95, "best 3 of the 9 returned", ha("center"), fontsize(11.5), bold());
    for (std::size_t i = 0; i < 3; ++i) {
        a.rect(11.3, 5.05 - static_cast<double>(i), 1.8, 0.86, fc(PALE_ORANGE), ec(ORANGE), lw(1.8));
        a.text(12.2, 5.48 - static_cast<double>(i), f("{}", all[i]), ha("center"), va("center"), fontsize(11));
    }
    a.text(12.2, 2.45,
           "a document of the true top 3 has at most\n2 better ones anywhere, so at most 2\non its own shard: it is "
           "always returned",
           ha("center"), va("top"), fontsize(10.5));
    save(fig, "top_k");
}

// ---------------------------------------------------------------- 12. what clean runs show

void fig_clean_runs() {
    Figure fig(9.5, 4.8);
    Axes& a = fig.axes();
    const std::vector<std::pair<int, std::string>> runs = {{300, BLUE}, {3000, GREEN}, {30000, ORANGE}};
    for (const auto& [N, c] : runs) {
        Vec x, y;
        for (double e = -5; e <= -0.7; e += 0.02) {
            x.push_back(std::pow(10, e));
            y.push_back(100 * std::pow(1 - x.back(), N));
        }
        a.plot(x, y, color(c), lw(2.2));
        const double half = 1 - std::pow(0.5, 1.0 / N);
        a.text(half * 1.12, 52, f("{:,} runs", N), fontsize(10.5), color(c), bold());
    }
    a.axhline(5, color(RED), ls("--"), lw(1.4));
    a.text(1.15e-5, 6.5, "5%", fontsize(10.5), color(RED), va("bottom"));
    const double seen = 100 * std::pow(0.99, 300), missed = 100 * std::pow(0.999, 300);
    a.plot({0.01, 0.001}, {seen, missed}, "o", color(BLUE), ms(9), zorder(4));
    a.annotate(f("a bug in 1 of 1,000 runs:\n300 runs miss it with a chance of {:.0f}%", missed), {0.001, missed},
               {0.012, 84}, fontsize(10.5));
    a.annotate(f("a bug in 1 of 100 runs:\nonly {:.0f}%", seen), {0.01, seen}, {0.033, 27}, fontsize(10.5));
    a.set_xscale("log");
    a.set_xlim(1e-5, 0.1);
    a.set_ylim(0, 104);
    a.set_xticks({1e-5, 1e-4, 1e-3, 1e-2, 1e-1}, {"1 in 100,000", "1 in 10,000", "1 in 1,000", "1 in 100", "1 in 10"});
    a.set_xlabel("how often the bug shows up in one run");
    a.set_ylabel("chance that all runs are clean (%)");
    a.set_title("Clean runs only rule out frequent bugs", bold());
    save(fig, "clean_runs");
}

}  // namespace

int main() {
    fig_if_then();
    fig_every_some();
    fig_more_memory();
    fig_ten_orders();
    fig_six_votes();
    fig_same_view();
    fig_growing();
    fig_lock_states();
    fig_token_bucket();
    fig_sandwich();
    fig_top_k();
    fig_clean_runs();
    print("12 figures saved to logic_proof/images/");
}
