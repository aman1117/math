#pragma once
/// @file
/// A small distributed system: servers, their events, and the messages between them. It knows two
/// ways to answer "did a happen before b?": the definition (is there a path of arrows from a to b?)
/// and the comparison of vector clocks. The walkthrough, the figures and the checks all use it.

#include <algorithm>
#include <string>
#include <vector>

namespace sets_orders {

/// One counter per server.
using Clock = std::vector<int>;

/// V <= W: no entry of V is larger than the same entry of W.
inline bool at_most(const Clock& v, const Clock& w) {
    for (std::size_t i = 0; i < v.size(); ++i)
        if (v[i] > w[i]) return false;
    return true;
}

/// The larger number in every place.
inline Clock larger_entries(Clock v, const Clock& w) {
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = std::max(v[i], w[i]);
    return v;
}

enum class Relation { before, after, concurrent, same };

inline Relation compare(const Clock& v, const Clock& w) {
    const bool le = at_most(v, w), ge = at_most(w, v);
    if (le && ge) return Relation::same;
    return le ? Relation::before : ge ? Relation::after : Relation::concurrent;
}
inline std::string say(Relation r) {
    return r == Relation::before  ? "before"
           : r == Relation::after ? "after"
           : r == Relation::same  ? "the same"
                                  : "concurrent";
}

struct Event {
    int server = 0;     // 0 = A, 1 = B, ...
    int number = 0;     // 1 for the first event of its server
    int previous = -1;  // the event just before it on the same server, or -1
    int sender = -1;    // the event whose message arrives here, or -1
    Clock clock;

    std::string name() const { return std::string(1, static_cast<char>('a' + server)) + std::to_string(number); }
};

class History {
  public:
    explicit History(int servers) : last_(static_cast<std::size_t>(servers), -1) {}

    /// The next event of a server; `sender` is the event whose message it receives. Events must be
    /// added in an order that could have happened: the sending first, then the receipt.
    int add(int server, int sender = -1) {
        Event e;
        e.server = server;
        e.previous = last_[server];
        e.sender = sender;
        e.number = e.previous < 0 ? 1 : events[e.previous].number + 1;
        e.clock = e.previous < 0 ? Clock(last_.size(), 0) : events[e.previous].clock;
        if (sender >= 0) e.clock = larger_entries(e.clock, events[sender].clock);
        ++e.clock[server];
        events.push_back(e);
        return last_[server] = size() - 1;
    }

    /// The past of e: e itself and every event from which a path of arrows leads to e. It does not
    /// look at the clocks: this is the definition that they are compared with.
    std::vector<bool> past(int e) const {
        std::vector<bool> seen(events.size(), false);
        std::vector<int> open = {e};
        while (!open.empty()) {
            const int x = open.back();
            open.pop_back();
            if (x < 0 || seen[x]) continue;
            seen[x] = true;
            open.push_back(events[x].previous);
            open.push_back(events[x].sender);
        }
        return seen;
    }
    bool happened_before(int a, int b) const { return a != b && past(b)[a]; }

    /// How many events of each server are in the past of e, by counting them.
    Clock count_past(int e) const {
        const std::vector<bool> p = past(e);
        Clock n(last_.size(), 0);
        for (int x = 0; x < size(); ++x) n[events[x].server] += p[x];
        return n;
    }

    /// A cut takes the first cut[i] events of server i. It is consistent if it contains no effect
    /// without its cause: with every event also everything that happened before it.
    bool consistent(const Clock& cut) const {
        const auto inside = [&](int x) { return events[x].number <= cut[events[x].server]; };
        for (int x = 0; x < size(); ++x) {
            if (!inside(x)) continue;
            const std::vector<bool> p = past(x);
            for (int y = 0; y < size(); ++y)
                if (p[y] && !inside(y)) return false;
        }
        return true;
    }

    int size() const { return static_cast<int>(events.size()); }
    int servers() const { return static_cast<int>(last_.size()); }
    int find(const std::string& name) const {
        for (int x = 0; x < size(); ++x)
            if (events[x].name() == name) return x;
        return -1;
    }

    std::vector<Event> events;

  private:
    std::vector<int> last_;  // the latest event of each server
};

/// The history of the README: three servers, nine events, three messages.
inline History readme_history() {
    History h(3);
    const int a1 = h.add(0);
    h.add(1);      // b1
    h.add(2);      // c1
    h.add(1, a1);  // b2 receives the message of a1
    h.add(0);      // a2
    const int b3 = h.add(1);
    h.add(2, b3);  // c2 receives the message of b3
    const int c3 = h.add(2);
    h.add(0, c3);  // a3 receives the message of c3
    return h;
}

/// A history with random messages. A message may arrive late and overtake others.
template <class Rng>
History random_history(int servers, int events, Rng& rng) {
    History h(servers);
    for (int k = 0; k < events; ++k) {
        const int server = static_cast<int>(rng.below(servers));
        std::vector<int> others;
        for (int x = 0; x < h.size(); ++x)
            if (h.events[x].server != server) others.push_back(x);
        h.add(server, !others.empty() && rng.random() < 0.5 ? rng.choice(others) : -1);
    }
    return h;
}

}  // namespace sets_orders
