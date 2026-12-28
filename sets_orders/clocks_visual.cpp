/// Decide for pairs of events which one came first, and see why comparing two short lists of numbers
/// gives exactly the right answer.
///
///   step 1  three servers send messages; every event gets a vector clock
///   step 2  you decide: before, after or concurrent?
///   step 3  what a number in a clock means: it counts events in the past
///   step 4  all pairs: following the arrows and comparing the clocks give the same answer
///   step 5  why one number per event is not enough
///   step 6  snapshots: which ones could have happened?
///
///     ./run sets_orders/clocks_visual                        (press Enter to go to the next step)
///     ./run sets_orders/clocks_visual --seed 3 --events 10   another history, made at random
#include <cstdio>
#include <iostream>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "sets_orders/history.hpp"

using namespace lab;
using namespace sets_orders;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 86));
}

std::string server(int i) { return std::string(1, static_cast<char>('A' + i)); }

/// One line per server; time goes to the right, one column per event.
void draw(const History& h) {
    for (int s = 0; s < h.servers(); ++s) {
        std::string line;
        for (const Event& e : h.events)
            line += e.server == s ? bold(e.name()) + repeat("─", 6 - std::ssize(e.name())) : repeat("─", 6);
        print("  {}  {}", server(s), line);
    }
    std::string messages;
    for (const Event& e : h.events)
        if (e.sender >= 0) messages += "    " + h.events[e.sender].name() + " → " + e.name();
    print("\n  messages:{}\n", messages.empty() ? "    none" : messages);
}

/// One way along the arrows from a to b: "a1 → b2 → b3".
std::string path(const History& h, int a, int b) {
    if (a == b) return h.events[a].name();
    for (const int x : {h.events[b].previous, h.events[b].sender})
        if (x >= 0 && (x == a || h.happened_before(a, x))) return path(h, a, x) + " → " + h.events[b].name();
    return "";
}

std::string reason(const History& h, int x, int y) {
    const Event &a = h.events[x], &b = h.events[y];
    const Relation r = compare(a.clock, b.clock);
    if (r == Relation::before) return "No entry of " + a.name() + " is larger, and there is a way: " + path(h, x, y);
    if (r == Relation::after) return "No entry of " + b.name() + " is larger, and there is a way: " + path(h, y, x);
    std::string first, second;
    for (int s = h.servers() - 1; s >= 0; --s) {
        if (a.clock[s] > b.clock[s]) first = server(s);
        if (a.clock[s] < b.clock[s]) second = server(s);
    }
    return a.name() + " is ahead for " + first + ", " + b.name() + " is ahead for " + second +
           ": neither has seen the other";
}

/// Ask about one pair. Without a keyboard (a pipe, a test) it only shows the answer.
bool ask(const History& h, int x, int y) {
    const Relation truth = compare(h.events[x].clock, h.events[y].clock);
    print("  {} {}    {} {}", bold(h.events[x].name()), repr(h.events[x].clock), bold(h.events[y].name()),
          repr(h.events[y].clock));
    std::string typed;
    if (stdin_is_terminal()) {
        out("      Is {} before {}, after it, or are they concurrent?  [b/a/c] ", h.events[x].name(),
            h.events[y].name());
        std::fflush(stdout);
        std::getline(std::cin, typed);
    }
    const bool right = !typed.empty() && lower(typed)[0] == say(truth)[0];
    print("      {}{}. {}.\n",
          typed.empty() ? ""
          : right       ? green("Right: ")
                        : red("No: "),
          bold(say(truth)), reason(h, x, y));
    return right;
}

void step_clocks(const History& h) {
    print("STEP 1: {} servers do things and send each other messages.\n", h.servers());
    draw(h);
    print("  Every event gets a clock with one number per server. Two rules:");
    print("    1. For every event, add 1 to your own number.");
    print("    2. A message carries the clock of its sender. Whoever receives it first takes the");
    print("       larger number in every place, and then follows rule 1.\n");
    for (const Event& e : h.events) {
        std::string how = "+1 for " + server(e.server);
        if (e.sender >= 0) {
            const Clock own =
                e.previous < 0 ? Clock(static_cast<std::size_t>(h.servers()), 0) : h.events[e.previous].clock;
            how = "larger of " + repr(own) + " and " + repr(h.events[e.sender].clock) + " (from " +
                  h.events[e.sender].name() + "), then " + how;
        }
        print("  {}  {}   {}", e.name(), green(repr(e.clock)), dim(how));
    }
}

void step_quiz(const History& h, const std::vector<std::pair<int, int>>& pairs) {
    print("STEP 2: you decide. Follow the arrows in the picture, or compare the clocks.\n");
    draw(h);
    int right = 0;
    for (const auto& [x, y] : pairs) right += ask(h, x, y);
    if (stdin_is_terminal()) print("  {} of {} right.", right, pairs.size());
}

void step_meaning(const History& h, int e) {
    const Event& event = h.events[e];
    print("STEP 3: what do the numbers mean? Take {} with the clock {}.\n", bold(event.name()), repr(event.clock));
    print("  Walk back along the arrows from {} and collect every event you can reach:\n", event.name());
    const std::vector<bool> past = h.past(e);
    for (int s = 0; s < h.servers(); ++s) {
        std::string inside, outside;
        for (int x = 0; x < h.size(); ++x)
            if (h.events[x].server == s) (past[x] ? inside : outside) += " " + h.events[x].name();
        print("    events of {}:  {:<14s} {} in the past    {}", server(s), inside,
              green(std::to_string(event.clock[s])), dim("not in it:" + (outside.empty() ? " none" : outside)));
    }
    print("\n  Three things to see:");
    print("  1. The clock is simply this count.");
    print("  2. The past always contains the FIRST events of a server, without a gap. So a");
    print("     number like 3 says exactly which three events are meant.");
    print("  3. A message joins two pasts. For example, 'the first 1' and 'the first 3' together");
    print("     are 'the first 3': that is why the receiver takes the larger number.");
}

void step_all_pairs(const History& h) {
    print("STEP 4: is {} before {}? Compare the two answers for every pair.\n", "x", "y");
    out("      ");
    for (const Event& e : h.events) out(" {}", e.name());
    print("");
    int pairs = 0, agree = 0;
    for (int x = 0; x < h.size(); ++x) {
        std::string line;
        for (int y = 0; y < h.size(); ++y) {
            const Relation by_clock = compare(h.events[x].clock, h.events[y].clock);
            line += by_clock == Relation::before  ? "  <"
                    : by_clock == Relation::after ? "  >"
                    : by_clock == Relation::same  ? "  ="
                                                  : "  ·";
            if (x == y) continue;
            const Relation by_arrows = h.happened_before(x, y)   ? Relation::before
                                       : h.happened_before(y, x) ? Relation::after
                                                                 : Relation::concurrent;
            ++pairs;
            agree += by_arrows == by_clock;
        }
        print("   {}  {}", h.events[x].name(), line);
    }
    print("\n  <  the row came before the column     >  after it     ·  concurrent");
    print("  Following the arrows and comparing the clocks agree for {} of {} pairs.", green(std::to_string(agree)),
          pairs);
    print("  Why? A clock says how large the past is. 'No number is larger' means that one past lies");
    print("  inside the other. And an event is in its own past: so the smaller one is in the past of");
    print("  the larger one, which is what 'before' means.");
}

void step_one_number(const History& h) {
    print("STEP 5: could one number per event do the same job?\n");
    print("  Lamport's clock: add 1; when a message arrives, first take the larger of the two numbers.\n");
    std::vector<int> t;
    for (const Event& e : h.events)
        t.push_back(std::max(e.previous < 0 ? 0 : t[e.previous], e.sender < 0 ? 0 : t[e.sender]) + 1);
    out("  ");
    for (int x = 0; x < h.size(); ++x) out(" {}:{}", h.events[x].name(), t[x]);
    print("\n");
    int concurrent = 0, looks_ordered = 0;
    std::string example;
    for (int x = 0; x < h.size(); ++x)
        for (int y = x + 1; y < h.size(); ++y) {
            if (compare(h.events[x].clock, h.events[y].clock) != Relation::concurrent) continue;
            ++concurrent;
            if (t[x] == t[y]) continue;
            ++looks_ordered;
            const int first = t[x] < t[y] ? x : y, second = first == x ? y : x;
            example = f("{} has {} and {} has {}, but neither came first", h.events[first].name(), t[first],
                        h.events[second].name(), t[second]);
        }
    print("  If a came before b, then the number of a is smaller. That part works.");
    print("  The other direction fails: {} of {} concurrent pairs get different numbers",
          red(std::to_string(looks_ordered)), concurrent);
    if (!example.empty()) print("  ({}).", example);
    for (int x = 0; x < h.size(); ++x)
        for (int y = 0; y < h.size(); ++y)
            for (int z = 0; z < h.size(); ++z) {
                const Clock &a = h.events[x].clock, &b = h.events[y].clock, &c = h.events[z].clock;
                if (compare(a, b) != Relation::concurrent || compare(a, c) != Relation::concurrent ||
                    compare(b, c) != Relation::before)
                    continue;
                print("  And no other single number can work. {} is concurrent with {} and with {}. If equal",
                      h.events[x].name(), h.events[y].name(), h.events[z].name());
                print("  numbers meant 'neither', all three would be equal. But {} came before {}.", h.events[y].name(),
                      h.events[z].name());
                return;
            }
}

void step_cuts(const History& h) {
    print("STEP 6: a snapshot takes the first few events of every server. Could it have happened?\n");
    draw(h);
    int receive = -1;
    for (int x = 0; x < h.size(); ++x)
        if (h.events[x].sender >= 0) receive = x;
    if (receive >= 0) {
        const Event &e = h.events[receive], &s = h.events[e.sender];
        Clock bad = e.clock;
        bad[s.server] = s.number - 1;
        print("  {}  everything that happened before {}: {}", repr(e.clock), e.name(),
              h.consistent(e.clock) ? green("consistent") : red("inconsistent"));
        const std::string what = s.name() + (e.clock[s.server] > s.number ? " and what came after it" : "");
        print("  {}  the same without {}: {}. It contains the arrival of a message", repr(bad), what,
              h.consistent(bad) ? green("consistent") : red("inconsistent"));
        print("  {}  that nobody has sent yet. After a restart from it, the message is sent and",
              repeat(" ", std::ssize(repr(bad))));
        print("  {}  counted a second time.", repeat(" ", std::ssize(repr(bad))));
    }
    Clock most(static_cast<std::size_t>(h.servers()), 0);
    for (const Event& e : h.events) most[e.server] = e.number;
    i64 all = 0, good = 0;
    for (Clock cut(most.size(), 0);;) {  // count through all cuts like an odometer
        ++all;
        good += h.consistent(cut);
        std::size_t i = 0;
        while (i < cut.size() && cut[i] == most[i]) cut[i++] = 0;
        if (i == cut.size()) break;
        ++cut[i];
    }
    if (good < all)
        print("\n  Of all {} cuts through this picture only {} are consistent.", all, green(std::to_string(good)));
    else
        print("  Without messages no effect can lose its cause: all {} cuts through this picture are consistent.", all);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Vector clocks: before, after or concurrent?");
    const i64 seed = args.integer("--seed", 0, "0 is the history of the README, any other number makes a random one");
    const i64 events = args.integer("--events", 9, "how many events a random history has (3 to 12)");
    const i64 servers = args.integer("--servers", 3, "how many servers a random history has (2 to 4)");
    args.done();
    if (events < 3 || events > 12 || servers < 2 || servers > 4) {
        print("--events must be from 3 to 12 and --servers from 2 to 4");
        return 2;
    }
    if (seed == 0 && (args.given("--events") || args.given("--servers"))) {
        print("--events and --servers are for random histories: add --seed 1");
        return 2;
    }
    Random rng(seed);
    const History h =
        seed == 0 ? readme_history() : random_history(static_cast<int>(servers), static_cast<int>(events), rng);

    std::vector<std::pair<int, int>> pairs;
    if (seed == 0) {
        for (const auto& [a, b] : {std::pair("a1", "b3"), {"a2", "b3"}, {"b1", "c3"}, {"c1", "a2"}, {"a3", "c1"}})
            pairs.push_back({h.find(a), h.find(b)});
    } else {
        for (int k = 0; k < 5; ++k) {
            const auto two = rng.sample_indices(h.size(), 2);
            pairs.push_back({static_cast<int>(two[0]), static_cast<int>(two[1])});
        }
    }
    int widest = 0;  // the event that knows the most, except for the last one
    for (int x = 0; x + 1 < h.size(); ++x)
        if (h.events[x].sender >= 0) widest = x;

    step_clocks(h);
    next_step();
    step_quiz(h, pairs);
    next_step();
    step_meaning(h, seed == 0 ? h.find("c2") : widest);
    next_step();
    step_all_pairs(h);
    next_step();
    step_one_number(h);
    next_step();
    step_cuts(h);
    print("\nNow read \"Partial orders and happens-before\" in sets_orders/README.md again and explain it to someone.");
}
