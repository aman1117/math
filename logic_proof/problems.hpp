#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers (or picks one of several
/// situations) and writes the worked solution; ./run review/today mixes them with other modules.

#include <algorithm>
#include <cmath>

#include "common/stats.hpp"
#include "review/problem.hpp"

namespace logic_proof {

using namespace lab;
using review::Problem;

constexpr double EXACT = 1e-3;  // for answers that are counted: forgetting a small part must not pass as right

/// A question with fixed answers. The first choice is the right one.
struct Situation {
    std::string question, why;
    std::vector<std::string> choices;
};
inline Problem one_of(Random& rng, const std::vector<Situation>& all) {
    const Situation& s = rng.choice(all);
    return {s.question, 0, "", s.why, 0.02, s.choices};
}

// ---------------------------------------------------------------- and, or, not, if-then

inline Problem what_follows(Random& rng) {
    const std::string open = "Nothing is certain.";
    const int small = static_cast<int>(rng.randint(2, 40)), large = small + static_cast<int>(rng.randint(1, 30));
    return one_of(
        rng,
        {{"\"If a key was added to a Bloom filter, then all its bits are 1.\" You look a key up, and one of its bits "
          "is 0. What follows?",
          "This is the contrapositive: if some bit is 0, the key was not added. It says the same as the rule.",
          {"The key was never added.", "The key was added.", open}},
         {"\"If a key was added to a Bloom filter, then all its bits are 1.\" You look a key up, and all its bits are "
          "1. What follows?",
          "\"All bits are 1, so it was added\" would be the converse. It is false: other keys can have set these bits.",
          {open, "The key was added.", "The key was never added."}},
         {f("\"If event a happened before event b, then the Lamport number of a is smaller.\" Event a has the number "
            "{}, event b has the number {}. What follows?",
            small, large),
          f("If b had happened before a, its number would be smaller, but {} is larger than {}. So that is "
            "excluded.\nThat a came first does not follow: this would be the converse.",
            large, small),
          {"b did not happen before a.", "a happened before b.", "The two events happened at the same moment."}},
         {"\"If a server has no power, it does not answer.\" A server does not answer. What follows?",
          "This is the converse. The network could be broken, or the server could be slow.",
          {open, "The server has no power.", "The server has power."}},
         {"\"If a server has no power, it does not answer.\" A server answers. What follows?",
          "The contrapositive: if it answers, it is not true that it has no power.",
          {"The server has power.", open, "The server has no power."}},
         {"\"If two places have the same geohash prefix, they are close to each other.\" Two places are close to each "
          "other. What follows for their prefixes?",
          "The rule works in one direction only. Two close places can lie on different sides of a cell border, and "
          "then their prefixes differ.",
          {open, "They have the same prefix.", "They have different prefixes."}}});
}

inline Problem rows_shown(Random& rng) {
    int n[2][3];  // customers 7 and 8: open only, urgent only, both
    for (auto& customer : n)
        for (int& rows : customer) rows = static_cast<int>(rng.randint(2, 40));
    const int own = n[0][0] + n[0][1] + n[0][2], foreign = n[1][1] + n[1][2];
    return {
        f("A table holds tickets of two customers.\nCustomer 7: {} tickets are open and not urgent, {} are urgent and "
          "not open, {} are both.\nCustomer 8: {} are open and not urgent, {} are urgent and not open, {} are both.\n"
          "All other tickets are neither open nor urgent. How many rows does this filter return?\ncustomer = 7 AND "
          "open OR urgent",
          n[0][0], n[0][1], n[0][2], n[1][0], n[1][1], n[1][2]),
        static_cast<double>(own + foreign), "rows",
        f("AND binds tighter than OR, so the filter means (customer = 7 AND open) OR urgent.\nCustomer 7: open or "
          "urgent: {} + {} + {} = {}\nCustomer 8: every urgent row as well: {} + {} = {}\nTogether {}. "
          "The {} rows of customer 8 are a data leak. customer = 7 AND (open OR urgent) returns only {}.",
          n[0][0], n[0][1], n[0][2], own, n[1][1], n[1][2], foreign, own + foreign, foreign, own),
        EXACT};
}

inline Problem not_all_of_them(Random& rng) {
    const int tasks = static_cast<int>(rng.randint(5, 60));
    return one_of(
        rng,
        {{"An alert fires when the error rate of the last hour AND the error rate of the last 5 minutes are above the "
          "limit. When is it silent?",
          "De Morgan: not (A and B) is (not A) or (not B).",
          {"When at least one of the two rates is not above the limit.",
           "Only when both rates are not above the limit.",
           "Only when the rate of the last hour is not above the limit."}},
         {f("A checkpoint is complete when all {} tasks have answered. When is it NOT complete?", tasks),
          "\"For all\" turns into \"there exists ... not\".",
          {"When at least one task has not answered.", "When no task has answered.",
           "When exactly one task has not answered."}},
         {"A request is allowed when some rule allows it and no rule denies it. It was refused. What do you know?",
          "De Morgan: not (A and B) is (not A) or (not B). \"Some rule allows it\" turns into \"no rule allows it\".",
          {"No rule allows it, or some rule denies it.", "No rule allows it, and some rule denies it.",
           "Some rule denies it."}}});
}

// ---------------------------------------------------------------- for all, there exists

inline Problem best_machine(Random& rng) {
    const int ab = static_cast<int>(rng.randint(3, 60)), bc = static_cast<int>(rng.randint(3, 60)),
              ac = static_cast<int>(rng.randint(3, 60)), lost = std::min({ab, bc, ac});
    return {
        f("Every acknowledged write is on two of the three machines: {} writes are on A and B, {} are on B and C, {} "
          "are on A and C. One machine must take over with the data it has. You choose the best one. "
          "How many acknowledged writes are lost?",
          ab, bc, ac),
        static_cast<double>(lost), "writes",
        f("A does not have the writes on B and C: {} are lost.\nB does not have the writes on A and C: {}.\nC does not "
          "have the writes on A and B: {}.\nThe best choice loses {}. \"Every write is on some machine\" does not mean "
          "\"some machine has every write\".",
          bc, ac, ab, lost),
        EXACT};
}

inline Problem what_disproves_it(Random& rng) {
    const int term = static_cast<int>(rng.randint(2, 90));
    return one_of(
        rng,
        {{"\"Every shard has a healthy replica.\" What is enough to show that this is false?",
          "Turn each quantifier around: there exists a shard such that all its replicas are not healthy.",
          {"One shard whose replicas are all unhealthy.", "One unhealthy replica.",
           "Only that all replicas of all shards are unhealthy."}},
         {"\"There is a machine that has every write.\" What do you have to show to disprove it?",
          "The opposite is a \"for all\": every machine misses at least one write.",
          {"For every machine, some write that it does not have.", "One machine that misses a write.",
           "One write that is on only one machine."}},
         {f("\"There is at most one leader in term {}.\" What would disprove it?", term),
          "At most one means: if a and b are both leaders, then a = b. The counterexample is a pair.",
          {f("Two different servers that are both leaders in term {}.", term), f("No leader at all in term {}.", term),
           f("One server that is leader in the terms {} and {}.", term, term + 1)}},
         {"\"A bigger cache never has more misses.\" Somebody shows you one list of 12 requests where the bigger cache "
          "has more. What follows?",
          "A claim about all cases is destroyed by one case.",
          {"The claim is false.", "The claim is true in most cases, so it stays.",
           "Nothing: one example proves nothing."}}});
}

// ---------------------------------------------------------------- cases, and checking everything

inline Problem orders_to_try(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 8)), b = static_cast<int>(rng.randint(2, 7));
    const double x = choose(a + b, a);
    return {f("A checker tries every order in which the steps of two processes can mix. One process has {} steps, the "
              "other one has {}. Each keeps its own order. How many orders must it try?",
              a, b),
            x, "orders",
            f("All {} steps: {}! orders. Divide by the orders inside each process, because these are fixed:\n{}! / "
              "({}! × {}!) = {:,.0f}",
              a + b, a + b, a + b, a, b, x),
            EXACT};
}

inline Problem flips_to_try(Random& rng) {
    const int message = static_cast<int>(rng.randint(4, 200)),
              tag = static_cast<int>(rng.choice(std::vector<int>{4, 8, 16, 32}));
    const int bits = 8 * (message + tag);
    return {f("A message of {} bytes travels with a checksum of {} bytes. You want to prove by checking everything "
              "that no single flipped bit stays unnoticed. How many cases are there?",
              message, tag),
            static_cast<double>(bits), "cases",
            f("Every bit of the message and of the checksum can flip:\n({} + {}) × 8 = {:,}. Check them all, and it is "
              "a proof (for this message).",
              message, tag, bits),
            EXACT};
}

// ---------------------------------------------------------------- contradiction

inline Problem votes_given_twice(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 25)),
              need = std::min(n, n / 2 + 1 + static_cast<int>(rng.randint(0, 2)));
    const int twice = 2 * need - n;
    return {f("{} servers vote. A candidate needs {} votes to win. Suppose that two candidates win. At least how many "
              "servers must have voted for both of them?",
              n, need),
            static_cast<double>(twice), "",
            f("Two winners have at least 2 × {} = {} votes. If every server votes only once, there are at most {}.\nSo "
              "at least {} − {} = {} server{} voted twice. If a server can't vote twice, two winners are impossible.",
              need, 2 * need, n, 2 * need, n, twice, twice == 1 ? "" : "s"),
            EXACT};
}

inline Problem how_to_start(Random& rng) {
    return one_of(
        rng,
        {{"You want to prove by contradiction: \"No acknowledged write is lost.\" How does the proof start?",
          "Suppose the exact opposite. The opposite of \"none\" is \"at least one\".",
          {"Suppose there is an acknowledged write that is lost.", "Suppose all acknowledged writes are lost.",
           "Suppose no acknowledged write is lost."}},
         {"You want to prove by contradiction: \"At most one thread is inside the lock.\" How does the proof start?",
          "The opposite of \"at most one\" is \"at least two\".",
          {"Suppose two different threads are inside at the same time.", "Suppose no thread is inside.",
           "Suppose one thread is inside."}},
         {"You want to prove by contradiction: \"The smallest counter is at most the average.\" How does the proof "
          "start?",
          "If the smallest one is above the average, all of them are. Then the sum is too large.",
          {"Suppose all counters are above the average.", "Suppose all counters are equal.",
           "Suppose the largest counter is above the average."}},
         {"A sender hears nothing. Either its message was lost, or the reply was lost. Why can no program guarantee "
          "that the message arrives exactly once?",
          "In two situations that look the same, a program does the same. One of them goes wrong.",
          {"The two situations look the same to the sender, and it would have to act differently in them.",
           "Networks are too slow.", "The sender could ask again, and then it would know."}}});
}

// ---------------------------------------------------------------- induction

inline Problem keys_that_move(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 12)), keys = n * (n + 1) * static_cast<int>(rng.randint(2, 60)),
              x = keys / (n + 1);
    return {f("{:,} keys are spread evenly over {} servers. One more server joins and takes the same part from each "
              "old one, so that the load is even again. How many keys move?",
              keys, n),
            static_cast<double>(x), "keys",
            f("After the step each of the {} servers has 1/{} of all keys. Only the keys of the new server have "
              "moved:\n{:,} / {} = {:,}. (Each old server gives {} of its {}.)",
              n + 1, n + 1, keys, n + 1, x, x / n, keys / n),
            EXACT};
}

inline Problem how_far_does_it_reach(Random& rng) {
    const int first = static_cast<int>(rng.randint(3, 40));
    return one_of(
        rng,
        {{"Somebody proves: P(1) is true. And: if P(n) is true, then P(n + 1) is true, for every n from 2 on. For "
          "which n is P(n) proved?",
          "The step from 1 to 2 is missing, so the chain is broken at the first link.",
          {"Only for n = 1.", "For every n from 1 on.", "For every n from 2 on."}},
         {"Somebody proves: P(1) is true. And: if P(n) is true, then P(n + 2) is true, for every n from 1 on. For "
          "which n is P(n) proved?",
          "1, then 3, then 5, ... The even numbers are never reached.",
          {"For every odd n.", "For every n from 1 on.", "Only for n = 1 and n = 3."}},
         {f("Somebody proves: P({}) is true. And: if P(n) is true, then P(n + 1) is true, for every n from 1 on. For "
            "which n is P(n) proved?",
            first),
          f("The chain starts at {} and only goes up.", first),
          {f("For every n from {} on.", first), "For every n from 1 on.", f("For every n up to {}.", first)}},
         {"Somebody proves: if P(n) is true, then P(n + 1) is true, for every n from 1 on. For which n is P(n) proved?",
          "There is no start. \"If the load is even, it stays even\" does not say that it was ever even.",
          {"For no n.", "For every n from 1 on.", "For every n from 2 on."}},
         {"Two replicas start in the same state and run the same commands in the same order. Which command breaks the "
          "proof that they stay equal?",
          "The step needs: same state, same command, so same new state. A clock is different on every machine.",
          {"Set x to the time that the local clock shows.", "Add 1 to x.", "Set x to y if y is larger than 10."}}});
}

// ---------------------------------------------------------------- invariants

inline Problem jobs_that_disappeared(Random& rng) {
    const int waiting = static_cast<int>(rng.randint(5, 300)), running = static_cast<int>(rng.randint(1, 40)),
              done = static_cast<int>(rng.randint(500, 9000)), lost = static_cast<int>(rng.randint(1, 60));
    const int added = waiting + running + done + lost;
    return {f("A job is waiting, running or done, and jobs are never deleted. At one moment the counters show: {:,} "
              "added, {} waiting, {} running, {:,} done. How many jobs have disappeared?",
              added, waiting, running, done),
            static_cast<double>(lost), "jobs",
            f("Every correct step keeps the invariant added = waiting + running + done.\n{} + {} + {:,} = {:,}, but "
              "{:,} were added. {:,} − {:,} = {}",
              waiting, running, done, added - lost, added, added, added - lost, lost),
            EXACT};
}

inline Problem which_step_breaks_it(Random& rng) {
    const int seconds = static_cast<int>(rng.randint(5, 60)), more = static_cast<int>(rng.randint(5, 30));
    return one_of(
        rng,
        {{"A lock keeps the invariant: threads inside = busy (0 or 1). Which new feature breaks it?",
          "busy goes from 1 to 0 while the number of threads inside stays 1. Then the next thread can enter as well.",
          {f("After {} seconds the lock is set to free, even if the thread is still inside.", seconds),
           f("A thread that waits gives up after {} seconds.", seconds),
           "Waiting threads are served in the order in which they came."}},
         {"The invariant is: reserved is at most total. Many programs reserve rooms at the same time. Which way can "
          "never break it?",
          "Check and change must be one step. With two steps somebody can come in between.",
          {"One statement: UPDATE rooms SET reserved = reserved + 1 WHERE reserved + 1 <= total",
           "Read reserved, compare it in the program, then write reserved + 1.",
           "Compare first, wait 10 ms, compare again, then write reserved + 1."}},
         {f("Transfers move money between two accounts x and y, and x + y is always 100 before and after a transfer. A "
            "report reads x, then y, and finds {} in total. What does this prove?",
            100 + more),
          "Every complete transfer keeps the sum at 100. So the report read x before a transfer and y after it.",
          {"A transfer came between the two reads: the report shows an old x and a new y.",
           "A transfer has created money.", "Somebody has opened a third account."}},
         {"Two replicas both see a balance of 100. The rule is: never below 0. Each one allows a payment of 80, and "
          "later they are merged. What happens?",
          "100 − 80 − 80 = −60. Each part kept the rule, the whole did not.",
          {"The merged balance is −60, although each replica kept the rule.", "The merged balance is 20.",
           "The merge refuses one of the payments automatically."}}});
}

// ---------------------------------------------------------------- bounds

inline Problem burst_and_rate(Random& rng) {
    const int burst = static_cast<int>(rng.randint(2, 40)) * 10, rate = static_cast<int>(rng.randint(1, 30)) * 10,
              seconds = static_cast<int>(rng.randint(1, 20)), x = burst + rate * seconds;
    return {f("A token bucket holds at most {} tokens and gets {} new ones per second. A request takes one token. At "
              "most how many requests can get through in {} s?",
              burst, rate, seconds),
            static_cast<double>(x), "requests",
            f("Add the worst case of each part:\nat most {} tokens at the start, at most {} × {} = {:,} new "
              "ones.\nTogether {:,}.",
              burst, rate, seconds, rate * seconds, x),
            EXACT};
}

inline Problem smallest_counter(Random& rng) {
    const int k = static_cast<int>(rng.choice(std::vector<int>{8, 20, 50, 64, 100, 200, 500})),
              average = static_cast<int>(rng.randint(12, 900)), n = k * average;
    return {f("A sketch has counted {:,} requests with {} counters. Every request added 1 to exactly one counter. Now "
              "a new key comes. It takes over the smallest counter, so its count is too high by the old value of that "
              "counter. At most how large can this error be?",
              n, k),
            static_cast<double>(average), "",
            f("The counters add up to {:,} (an invariant). If all {} were above {:,} / {} = {}, the sum would be "
              "larger.\nSo the smallest one is at most {}.",
              n, k, n, k, average, average),
            EXACT};
}

inline Problem two_clocks(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 40)), b = static_cast<int>(rng.randint(1, 40));
    return {f("The clock of machine A is at most {} ms wrong, the clock of machine B at most {} ms. Both machines "
              "write a time stamp at the same moment. By how many ms can the two stamps differ, at most?",
              a, b),
            static_cast<double>(a + b), "ms",
            f("Go from one clock to the true time and from there to the other clock (triangle inequality):\n{} + {} = "
              "{} ms. So a smaller difference between two stamps says nothing about the order.",
              a, b, a + b),
            EXACT};
}

inline Problem light_in_a_fibre(Random& rng) {
    const int km = static_cast<int>(rng.randint(3, 80)) * 100, trips = static_cast<int>(rng.randint(1, 4));
    const double x = 2.0 * km * trips / 200;
    return {f("A client and a server are {:,} km apart, and the protocol needs {} round trip{} before the answer is "
              "complete. Light in a fibre travels 200 km per ms. What is the least possible time?",
              km, trips, trips == 1 ? "" : "s"),
            x, "ms",
            f("One round trip: 2 × {:,} / 200 = {:g} ms.{}\nThis is a lower bound: no code can beat it.", km,
              2.0 * km / 200, trips == 1 ? "" : f(" {} of them: {:g} ms.", trips, x))};
}

inline Problem longest_life(Random& rng) {
    const int open = static_cast<int>(rng.randint(1, 10)), keep = static_cast<int>(rng.randint(1, 14)),
              check = static_cast<int>(rng.randint(1, 12));
    const int x = 24 * (open + keep) + check;
    return {f("A log file is closed at most {} day{} after its first record. It may be deleted {} day{} after its last "
              "record. A job that deletes such files runs every {} hour{}. How many hours can a record live, at most?",
              open, open == 1 ? "" : "s", keep, keep == 1 ? "" : "s", check, check == 1 ? "" : "s"),
            static_cast<double>(x), "hours",
            f("Add the worst case of each part, for the first record of a file:\n{} × 24 = {} hours until the file is "
              "closed, {} × 24 = {} hours of waiting, {} until the job runs again.\nTogether {} hours.",
              open, 24 * open, keep, 24 * keep, check, x),
            EXACT};
}

inline Problem inside_the_sandwich(Random& rng) {
    const int k = static_cast<int>(rng.choice(std::vector<int>{10, 20, 50, 100, 200})),
              slack = static_cast<int>(rng.randint(5, 80)) * 10, n = k * slack,
              count = static_cast<int>(rng.randint(10, n / 3));
    return {
        f("A sketch counts {:,} requests and promises: counter ≤ true number ≤ counter + N/{}, where N is the number "
          "of all requests. The counter of a key shows {:,}. How many requests can this key have had, at most?",
          n, k, count),
        static_cast<double>(count + slack), "requests",
        f("N/{} = {:,} / {} = {}.\nThe upper side of the sandwich: {:,} + {} = {:,}. (The lower side: at least {:,}.)",
          k, n, k, slack, count, slack, count + slack, count),
        EXACT};
}

// ---------------------------------------------------------------- testing is not proof

inline Problem clean_runs(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 100)) * 50;
    const double x = 300.0 / n;
    return {f("A crash test ran {:,} times, and no run failed. Up to which failure rate, in %, is this still plausible "
              "with 95% confidence?",
              n),
            x, "%",
            f("The rule of three: 0 failures in N runs, so the rate is below 3/N.\n3 / {:,} = {:.4g} = {:.4g}%. It is "
              "not proved to be 0.",
              n, 3.0 / n, x)};
}

inline Problem missed_bug(Random& rng) {
    const int one_in = static_cast<int>(rng.randint(5, 100)) * 10,
              runs = one_in * static_cast<int>(rng.randint(2, 20)) / 10;
    const double x = 100 * std::pow(1 - 1.0 / one_in, runs);
    return {f("A bug shows up in 1 of {:,} runs. You test {:,} times. With which probability, in %, do all runs miss "
              "the bug?",
              one_in, runs),
            x, "%",
            f("One run misses it with probability 1 − 1/{} = {:.5g}.\nAll {} runs: {:.5g}^{} = {:.3f} = {:.3g}%",
              one_in, 1 - 1.0 / one_in, runs, 1 - 1.0 / one_in, runs, x / 100, x)};
}

inline Problem what_does_it_show(Random& rng) {
    const int runs = static_cast<int>(rng.randint(2, 90)) * 100;
    return one_of(
        rng,
        {{"A program has tried every order of the steps of TWO threads. No order breaks the lock. What is proved?",
          "Checking everything is a proof, but only for the things that were checked.",
          {"The lock is safe for two threads that do these steps.", "The lock is safe for any number of threads.",
           "Nothing: it was only a test."}},
         {f("A check runs {:,} random crash tests and passes. You remove a safety rule on purpose, and the check still "
            "passes. What do you learn?",
            runs),
          "This is a negative control. A check that can't fail shows nothing.",
          {"The check can't see this kind of bug, so its passing says little.", "The safety rule is useless.",
           "The program is correct even without the rule."}},
         {"An A/B test says: \"no significant difference\". What do you know?",
          "Absence of evidence is not evidence of absence. Look at the interval: which differences are still possible?",
          {"The data were not enough to show a difference. There may still be one.", "There is no difference.",
           "The two versions are equally good."}},
         {"A proof shows that a binary search is correct for all whole numbers. The program still crashes for huge "
          "arrays. How is that possible?",
          "The proof assumed whole numbers without a limit. An int in the machine has 32 bits.",
          {"The proof is about a model, and the real numbers in the machine can overflow.",
           "Then the proof must contain a mistake.", "It is not possible."}}});
}

inline std::vector<review::Kind> problems() {
    return {{"logic_proof#and-or-not-if-then", "what-follows", what_follows},
            {"logic_proof#and-or-not-if-then", "rows-shown", rows_shown},
            {"logic_proof#and-or-not-if-then", "not-all-of-them", not_all_of_them},
            {"logic_proof#for-all-there-exists", "best-machine", best_machine},
            {"logic_proof#for-all-there-exists", "what-disproves-it", what_disproves_it},
            {"logic_proof#proof-by-cases-and-by-checking-everything", "orders-to-try", orders_to_try},
            {"logic_proof#proof-by-cases-and-by-checking-everything", "flips-to-try", flips_to_try},
            {"logic_proof#proof-by-contradiction", "votes-given-twice", votes_given_twice},
            {"logic_proof#proof-by-contradiction", "how-to-start", how_to_start},
            {"logic_proof#induction", "keys-that-move", keys_that_move},
            {"logic_proof#induction", "how-far-does-it-reach", how_far_does_it_reach},
            {"logic_proof#invariants", "jobs-that-disappeared", jobs_that_disappeared},
            {"logic_proof#invariants", "which-step-breaks-it", which_step_breaks_it},
            {"logic_proof#bounds", "burst-and-rate", burst_and_rate},
            {"logic_proof#bounds", "smallest-counter", smallest_counter},
            {"logic_proof#bounds", "two-clocks", two_clocks},
            {"logic_proof#bounds", "light-in-a-fibre", light_in_a_fibre},
            {"logic_proof#bounds", "longest-life", longest_life},
            {"logic_proof#bounds", "inside-the-sandwich", inside_the_sandwich},
            {"logic_proof#testing-is-not-proof", "clean-runs", clean_runs},
            {"logic_proof#testing-is-not-proof", "missed-bug", missed_bug},
            {"logic_proof#testing-is-not-proof", "what-does-it-show", what_does_it_show}};
}

}  // namespace logic_proof
