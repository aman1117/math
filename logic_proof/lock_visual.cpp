/// Is this lock safe? One claim, seen with every tool of this module.
///
///   step 1  a lock that looks right, and one run that works
///   step 2  test it 100,000 times: no failure
///   step 3  write down every order of the steps: four of six are bad
///   step 4  repair it: look and set in one step
///   step 5  more threads, again and again: visit every state instead of every order
///   step 6  any number of threads: an invariant
///   step 7  a new feature breaks the invariant, and with it the lock
///
///     ./run logic_proof/lock_visual                 (press Enter to go to the next step)
///     ./run logic_proof/lock_visual --threads 5 --tests 1000000
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "logic_proof/small_systems.hpp"

using namespace lab;
using namespace logic_proof;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// "A outside   B inside   busy = 1"
std::string shown(const LockState& s) {
    std::string out;
    for (std::size_t i = 0; i < s.at.size(); ++i) {
        const std::string name(1, static_cast<char>('A' + i));
        out += name + (s.at[i] == 'I' ? " inside   " : s.at[i] == 's' ? " saw free " : " outside  ");
    }
    return out + "busy = " + (s.busy ? "1" : "0");
}

Reached<LockState> all_states(Lock lock, int threads) {
    return explore(LockState{std::string(static_cast<std::size_t>(threads), '.')},
                   [lock](const LockState& s) { return lock_steps(lock, s); });
}

/// The shortest run that ends with two threads inside.
std::vector<std::string> path_to_bad(const Reached<LockState>& r) {
    return r.path(*std::find_if(r.states.begin(), r.states.end(), [](const LockState& s) { return s.inside() > 1; }));
}

/// Two threads that each look and then take the lock if it was free, in the given order.
/// Returns how many are inside at the end; `text` gets one entry per step.
int run_order(const std::vector<int>& order, std::string& text) {
    bool busy = false, saw_free[2] = {false, false}, looked[2] = {false, false};
    int inside = 0;
    for (const int p : order) {
        const std::string name = p == 0 ? "A" : "B";
        if (!looked[p]) {
            looked[p] = true;
            saw_free[p] = !busy;
            text += ljust(name + " looks: " + (busy ? "busy" : "free"), 16);
        } else {
            if (saw_free[p]) {
                busy = true;
                ++inside;
            }
            text += ljust(name + (saw_free[p] ? " goes in" : " waits"), 11);
        }
    }
    return inside;
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "One claim about a lock: tested, listed, explored and finally proved.");
    const int threads = static_cast<int>(args.integer("--threads", 3, "threads in step 5 (2 to 8)"));
    const i64 tests = args.integer("--tests", 100000, "test runs in step 2");
    const double gap = args.real("--gap", 1, "nanoseconds between looking and setting in step 2 (at most 10,000)");
    const i64 seed = args.integer("--seed", 0, "another seed gives other test runs");
    args.done();
    if (threads < 2 || threads > 8 || tests < 1 || tests > 1000000000 || !(gap > 0 && gap <= 10000)) {
        print(
            "--threads must be from 2 to 8, --tests from 1 to 1,000,000,000, and --gap more than 0 and at most 10,000");
        return 2;
    }

    print("STEP 1: a lock made of one variable, busy. It is false at the start.\n");
    print("    if (!busy) {        // first step:  look");
    print("        busy = true;    // second step: take it");
    print("        ...             // now this thread is inside");
    print("    }                   // (a thread that sees busy waits and tries again)\n");
    print("  {} two threads are never inside at the same time.\n", bold("The claim:"));
    std::string text;
    run_order({0, 0, 1, 1}, text);
    print("  One run:  {}  {}", text, green("works"));
    next_step();

    print("STEP 2: test it {:,} times. In each test two threads ask for the lock at random moments", tests);
    print("  of the same millisecond. Between looking and setting, {:g} ns pass.\n", gap);
    Random rng(seed);
    i64 failures = 0;
    for (i64 i = 0; i < tests; ++i) failures += std::abs(rng.uniform(0, 1e6) - rng.uniform(0, 1e6)) < gap;
    print("  tests: {:,}   failures: {}\n", tests, failures == 0 ? green("0") : red(f("{:,}", failures)));
    print("  {}\n", failures == 0 ? "Would you ship it? Think before you go on."
                                  : "This time the tests were lucky and hit the bug.");
    const double p = 2 * gap / 1e6, all_clean = std::pow(1 - p, static_cast<double>(tests));
    print("  In this model both threads go in when they start less than {:g} ns apart. The chance is", gap);
    const std::string share = all_clean < 0.005   ? "hardly any"
                              : all_clean > 0.995 ? "almost all"
                                                  : f("{:.0%} of all", all_clean);
    print("  about 2 × {:g} / 1,000,000 = {:.2g} per test. So {} test series of this size find", gap, p, share);
    print("  nothing. In a service where threads meet like this 1,000 times per second, it happens");
    print("  86.4 million times per day: about {} failures {}.", red(f("{:,.0f}", p * 86.4e6)), bold("every day"));
    next_step();

    print("STEP 3: stop guessing. Two threads with two steps each can be mixed in only 6 ways.\n");
    int bad = 0, n = 0;
    for (const auto& order : all_orders({2, 2})) {
        std::string line;
        const int inside = run_order(order, line);
        bad += inside > 1;
        print("  {}.  {}  {}", ++n, line, inside > 1 ? red("two inside") : green("fine"));
    }
    print("\n  {} of the {} orders are bad: every order in which both look before one of them sets.", bad, n);
    print("  One bad order is a {}. The claim is false, whatever the tests said.", bold("counterexample"));
    next_step();

    print("STEP 4: the repair. The processor can look and set in ONE step:\n");
    print("    while (busy.exchange(true)) {}    // set busy, get the old value; true: try again\n");
    print("  Now each thread has one step, and there are only 2 orders:\n");
    print("  1.  A gets false: goes in      B gets true: waits       {}", green("fine"));
    print("  2.  B gets false: goes in      A gets true: waits       {}", green("fine"));
    print("\n  This is no longer a test. All cases are in the list, so it is a {}:", bold("proof"));
    print("  for two threads that each try once.");
    next_step();

    print("STEP 5: {} threads that enter and leave again and again. The orders never end,", threads);
    print("  but the lock can only be in a few {}. Start with everybody outside, do", bold("states"));
    print("  everything that can happen, and stop when nothing new appears:\n");
    const auto good = all_states(Lock::exchange, threads);
    for (const LockState& s : good.states) print("    {}   threads inside: {}", shown(s), s.inside());
    int most = 0;
    for (const LockState& s : good.states) most = std::max(most, s.inside());
    print("\n  {} states, and never more than {} thread inside. That is a proof for {} threads and", good.states.size(),
          most, threads);
    print("  runs of any length. A program that does this is called a {}.", bold("model checker"));
    const auto broken = all_states(Lock::look_then_set, threads);
    print("  The lock of step 1 with {} threads has {:,} states. The first bad one is found after:", threads,
          broken.states.size());
    print("    {}", join(path_to_bad(broken), "  →  "));
    next_step();

    print("STEP 6: and with 1,000 threads? Look at the list in step 5 again:\n");
    print("    {}\n", bold("the number of threads inside is always equal to busy."));
    print("  Check that no step can break this. There are only three kinds of steps:\n");
    print("    {:42s} {:>14s} {:>14s}", "", "busy, inside", "afterwards");
    print("    {:42s} {:>14s} {:>14s}   {}", "a thread tries and gets false", "0, 0", "1, 1", green("equal"));
    print("    {:42s} {:>14s} {:>14s}   {}", "a thread tries and gets true", "1, 1", "1, 1", green("equal"));
    print("    {:42s} {:>14s} {:>14s}   {}", "the thread inside leaves", "1, 1", "0, 0", green("equal"));
    print("\n  It is true at the start (0, 0), and every step keeps it. So it is true for ever: an");
    print("  {}. busy is never more than 1, so never more than one thread is inside.", bold("invariant"));
    print("  We never used the number of threads: this proof holds for 2 and for 2 million.");
    next_step();

    print("STEP 7: somebody adds a feature. A thread that dies must not block the others, so the");
    print("  lock becomes a {}: after 10 seconds it is free again. That is a fourth kind of step:\n", bold("lease"));
    print("    {:42s} {:>14s} {:>14s}   {}", "the lease runs out", "1, 1", "0, 1", red("NOT equal"));
    const auto leased = all_states(Lock::lease, 2);
    print("\n  The proof is gone, and the model checker says that the lock is gone too:");
    for (const std::string& step : path_to_bad(leased)) print("    {}", step);
    print("    {}", red("two threads are inside"));
    print("\n  A slow thread is enough (a pause of the garbage collector, a sleeping laptop). The usual");
    print("  repair is a number that grows with every lease; the storage refuses old numbers.");
    print("\nNow read \"Invariants\" in logic_proof/README.md again, and explain to someone why the lock of");
    print("step 4 is safe for any number of threads.");
}
