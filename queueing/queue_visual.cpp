/// Queues, one step at a time in your terminal. Guess the answer before you press Enter.
///
///   step 1  five requests: count the time inside by rows and by columns (Little's law)
///   step 2  the same law in four very different systems, two of them without any chance
///   step 3  why anybody waits at a server that is free 20% of the time
///   step 4  steps up and steps down: where the formula for the queue length comes from
///   step 5  the hockey stick: the time inside when the load rises
///   step 6  throw darts at a time line: why long jobs count twice
///   step 7  two servers: two lines or one line?
///   step 8  a bucket of tokens: what a rate limit lets through
///
///     ./run queueing/queue_visual
///     ./run queueing/queue_visual --load 0.9 --seed 7
#include <cmath>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "queueing/queue_model.hpp"

using namespace queueing;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 92));
}

std::string join_sum(const std::vector<int>& v) {
    std::vector<std::string> parts;
    for (const int x : v) parts.push_back(std::to_string(x));
    return join(parts, " + ") + " = " + std::to_string(std::accumulate(v.begin(), v.end(), 0));
}

void five_requests() {
    print("STEP 1: ten seconds of a small server. One row per request, one block for each second inside.\n");
    const std::vector<int> arrive = {0, 1, 4, 5, 7}, leave = {3, 5, 6, 10, 8};
    std::vector<int> stay, inside(10, 0);
    print("  second      0  1  2  3  4  5  6  7  8  9");
    for (std::size_t i = 0; i < arrive.size(); ++i) {
        std::string row;
        for (int s = 0; s < 10; ++s) {
            const bool here = arrive[i] <= s && s < leave[i];
            row += here ? "■  " : "   ";
            inside[static_cast<std::size_t>(s)] += here;
        }
        stay.push_back(leave[i] - arrive[i]);
        print("  request {}   {} stays {} s", static_cast<char>('A' + i), blue(row), stay.back());
    }
    std::string columns;
    for (const int n : inside) columns += std::to_string(n) + "  ";
    print("  inside      {}", green(columns));
    print("\n  Before you go on: how many requests are inside on average?");
    pause("\n  [Enter] ");
    print("\n  Count the blocks row by row:        {}", blue(join_sum(stay)));
    print("  Count the blocks column by column:  {}", green(join_sum(inside)));
    print("  They are the same blocks, so both totals must agree. Divide both by the 10 seconds:\n");
    print("  by columns:  15 / 10                                    = {} requests inside on average", bold("1.5"));
    print("  by rows:     5 requests / 10 s × 15 s / 5 requests");
    print("               = 0.5 per second (λ) × 3 s each (W)         = {}", bold("1.5"));
    print("\n  That is Little's law, L = λ · W. We only counted blocks. Nobody asked about chance.");
}

/// One line of step 2: the number inside from the diary, the rest from the requests.
void little_row(const std::string& name, const Traffic& t, const std::vector<double>& wait) {
    const std::vector<double> leave = departures(t, wait);
    const Diary d = watch(t.arrive, leave);
    double stay = 0;
    for (std::size_t i = 0; i < t.size(); ++i) stay += leave[i] - t.arrive[i];
    const double n = static_cast<double>(t.size()), rate = n / d.span, W = stay / n;
    print("  {:<58s} {:>9.4f} {:>9.4f} {:>9.4f} {:>9.4f}", name, d.average(), rate, W, rate * W);
}

void four_systems(double load, int n, i64 seed) {
    print("STEP 2: does the law need random arrivals, or a certain order? Four very different systems.\n");
    print("  {:<58s} {:>9s} {:>9s} {:>9s} {:>9s}", "", "inside,", "rate", "mean time", "");
    print("  {:<58s} {:>9s} {:>9s} {:>9s} {:>9s}", "", "by time", "λ", "inside W", "λ · W");
    const Traffic random = make_traffic(load, 1, 1, n, seed);
    little_row(f("random arrivals, one server, {:g}% busy", 100 * load), random, fifo_waits(random));
    little_row("the same requests, newest first", random, newest_first(random));
    Traffic batch;  // no chance at all: 100 jobs of 0.5 s at the start of every minute
    for (int i = 0; i < 60000; ++i) {
        batch.arrive.push_back(60.0 * (i / 100));
        batch.service.push_back(0.5);
    }
    little_row("no chance: 100 jobs of 0.5 s at the start of every minute", batch, fifo_waits(batch));
    Traffic clock;  // like clockwork: nobody ever waits
    for (int i = 0; i < 6000; ++i) {
        clock.arrive.push_back(10.0 * i);
        clock.service.push_back(i % 2 ? 9 : 3);
    }
    little_row("no chance: every 10 s one job, taking 3 s and 9 s in turn", clock, fifo_waits(clock));
    print("\n  The first number adds up time, the last one adds up requests. They always agree, because they");
    print("  count the same area. The law is bookkeeping, not a statement about probability.");
}

void five_by_hand() {
    print("STEP 3: requests come every 10 ms on average and need 8 ms on average. The server is free 20% of");
    print("  the time. Will anybody have to wait?\n");
    const Traffic t = {{0, 10, 15, 25, 40}, {4, 16, 4, 8, 8}};
    const std::vector<double> wait = fifo_waits(t);
    print("  1 character = 1 ms: {} waits, {} is served", red("░"), blue("█"));
    for (std::size_t i = 0; i < t.size(); ++i) {
        const int before = static_cast<int>(t.arrive[i]), w = static_cast<int>(wait[i]),
                  s = static_cast<int>(t.service[i]);
        const std::string rule =
            i == 0 ? "(the first one)"
                   : f("max(0, {:g} + {:g} − {:g})", wait[i - 1], t.service[i - 1], t.arrive[i] - t.arrive[i - 1]);
        print("  request {}  {}{}{}{}  waits {:<22s} = {:>2g} ms", i + 1, repeat(" ", before), red(repeat("░", w)),
              blue(repeat("█", s)), repeat(" ", 48 - before - w - s), rule, wait[i]);
    }
    print("\n  The rule (Lindley): wait = max(0, wait before + service before − gap).");
    print("  The average wait is {:.1f} ms. With a gap of exactly 10 and a service of exactly 8 ms every time,",
          average(wait));
    print("  nobody would wait. The load is the same. Waiting below 100% load comes from irregularity.");
}

void up_and_down(double load, int n, i64 seed) {
    const Traffic t = make_traffic(load, 1, 1, n, seed);
    const Diary d = watch(t.arrive, departures(t, fifo_waits(t)));
    print("STEP 4: {:,} random requests at {:g}% load. Write down every change of the number inside.\n", n, 100 * load);
    print("  Before it can go from 2 to 3 a second time, it must come down from 3 to 2. So how do the");
    print("  number of steps 2 → 3 and the number of steps 3 → 2 compare?\n");
    print("  {:>8s} {:>14s} {:>16s} {:>16s} {:>14s} {:>14s}", "n inside", "steps n → n+1", "steps n+1 → n",
          "share of time", "÷ row above", "(1 − ρ)·ρⁿ");
    for (std::size_t k = 0; k < 8 && k < d.up.size(); ++k) {
        const std::string ratio = k == 0 ? "" : f("{:.3f}", d.share(k) / d.share(k - 1));
        print("  {:>8d} {:>14,} {:>16,} {:>15.2%} {:>14s} {:>13.2%}   {}", k, d.up[k], d.down[k], d.share(k), ratio,
              (1 - load) * std::pow(load, static_cast<double>(k)), bar(d.share(k), 1 - load, 16));
    }
    print("\n  Up and down are equally frequent. Steps up from n happen at the rate λ, steps down from n + 1 at the");
    print("  rate 1/S. So: λ × (time at n) = 1/S × (time at n + 1), and each level gets ρ = {:g} times the time", load);
    print("  of the level below it. On average {} are inside; the formula ρ / (1 − ρ) says {:.2f}.",
          bold(f("{:.2f}", d.average())), load / (1 - load));
}

void hockey_stick(int n, i64 seed) {
    print("STEP 5: the time inside, compared with an empty server. Guess the last two rows first.\n");
    print("  {:>6s} {:>12s} {:>12s}", "load", "1 / (1 − ρ)", "simulated");
    for (const double load : {0.1, 0.3, 0.5, 0.7, 0.8, 0.9, 0.95}) {
        const Traffic t =
            make_traffic(load, 1, 1, load < 0.75 ? 5 * n : 20 * n, seed + 1);  // near full load it settles slowly
        const double sim = average(fifo_waits(t)) + average(t.service);
        print("  {:>6.0%} {:>12.1f} {:>12.1f}  {}", load, mm1_time(load), sim,
              load < 0.85 ? green(bar(mm1_time(load), 20, 60)) : red(bar(mm1_time(load), 20, 60)));
    }
    print("\n  From 90% to 95% the load grows by 5 points, but the spare time halves: 10% → 5%. Only the spare");
    print("  time makes a line shorter, so the time inside doubles.");
}

void darts(i64 seed) {
    print("STEP 6: four jobs in a row take 1, 1, 1 and 5 ms. The average is 2 ms. You arrive at a random");
    print("  moment. How long until the current job is done? (Half of the average job: 1 ms?)\n");
    const std::vector<double> jobs = {1, 1, 1, 5};
    std::string line;
    for (const double j : jobs) line += "│" + repeat("█", static_cast<int>(j * 6) - 1);
    print("  {}│", blue(line));
    Random rng(seed);
    const int throws = 100000;
    int long_hits = 0;
    double rest = 0;
    for (int i = 0; i < throws; ++i) {
        double at = rng.uniform(0, 8), end = 0;
        std::size_t j = 0;
        while (end + jobs[j] <= at) end += jobs[j++];
        rest += end + jobs[j] - at;
        long_hits += j == 3;
    }
    print("\n  {:,} random moments: {:.1%} fall into the long job (it covers 5 of the 8 ms).", throws,
          static_cast<double>(long_hits) / throws);
    print("  On average {} ms are left: 5/8 · 2.5 + 3/8 · 0.5 = 1.75. Long jobs count twice: they take longer,",
          bold(f("{:.2f}", rest / throws)));
    print("  and they are hit more often. That is the factor (1 + cv²) / 2 of the Pollaczek-Khinchine formula.\n");
    print("  Mean wait at 80% load for a service time of 1 on average:");
    print("  {:>32s} {:>10s} {:>12s}", "", "formula", "simulated");
    for (const auto& [name, cv] : {std::pair<std::string, double>{"all jobs equal (cv 0)", 0},
                                   {"exponential (cv 1)", 1},
                                   {"a few long ones (cv 2)", 2}})
        print("  {:>32s} {:>10.1f} {:>12.1f}", name, kingman_wait(0.8, 1, cv),
              average(fifo_waits(make_traffic(0.8, 1, cv, 3000000, seed))));
}

void one_line_or_two(int n, i64 seed) {
    print("STEP 7: two servers, 50% busy each. Every server has its own line, or both share one line?\n");
    const Traffic all = make_traffic(0.5, 1, 1, n, seed, 2);
    Random coin(seed + 5);
    std::vector<Traffic> side(2);
    for (std::size_t i = 0; i < all.size(); ++i) {
        Traffic& s = side[coin.random() < 0.5 ? 0 : 1];
        s.arrive.push_back(all.arrive[i]);
        s.service.push_back(all.service[i]);
    }
    std::vector<double> own = fifo_waits(side[0]);
    for (const double w : fifo_waits(side[1])) own.push_back(w);
    const std::vector<double> shared = fifo_waits(all, 2);
    const auto waiting = [](const std::vector<double>& w) {
        return static_cast<double>(std::count_if(w.begin(), w.end(), [](double x) { return x > 0; })) /
               static_cast<double>(w.size());
    };
    print("  {:<22s} {:>16s} {:>10s} {:>16s} {:>10s}", "", "have to wait", "formula", "mean wait", "formula");
    print("  {:<22s} {:>16.1%} {:>10.1%} {:>16.2f} {:>10.2f}", "two lines", waiting(own), 0.5, average(own), 1.0);
    print("  {:<22s} {:>16.1%} {:>10.1%} {:>16.2f} {:>10.2f}", "one shared line", waiting(shared), erlang_c(2, 1),
          average(shared), pool_wait(2, 1));
    print("\n  Same servers, same requests, a third of the waiting. With two lines, one server is often idle");
    print("  while somebody waits at the other one. With one line that never happens.");
}

void bucket() {
    print("STEP 8: a bucket holds 3 tokens and gets 1 new token per second. A request takes one token.\n");
    print("  {:>6s} {:>8s}   {:<10s} {:>14s} {:>40s}", "time", "tokens", "answer", "full again at",
          "GCRA: full at + 1 s − now ≤ 3 s ?");
    TokenBucket tokens(1, 3);
    Gcra gcra(1, 3);
    for (const double now : {0.0, 0.0, 0.0, 0.0, 1.5, 1.5, 4.0}) {
        const double before = tokens.tokens(now), need = std::max(gcra.full_at(), now) + 1 - now;
        const bool ok = tokens.allow(now), same = gcra.allow(now) == ok;
        print("  {:>4.1f} s {:>8.1f}   {} {:>12.1f} s {:>26.1f} s ≤ 3 s: {}{}", now, before,
              ok ? green("accepted  ") : red("refused   "), gcra.full_at(), need, ok ? "yes" : "no",
              same ? "" : "  (DIFFERENT)");
    }
    print("\n  In any t seconds at most 3 + 1 · t requests get through: what was in the bucket, plus what drips in.");
    print("  Both columns decide the same. GCRA needs to store only one number, the moment when the bucket is full.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Little's law, the hockey stick, long jobs, pooling and rate limits, step by step.");
    const double load = args.real("--load", 0.8, "load of the server in steps 2 and 4 (below 1)");
    const i64 requests = args.integer("--requests", 200000, "simulated requests, 1,000 to 2,000,000");
    const i64 seed = args.integer("--seed", 1, "another seed gives other random requests");
    args.done();
    if (!(load > 0 && load < 1)) {
        eprint("--load must be between 0 and 1: at 1 or more the queue grows for ever, so there is no average");
        return 2;
    }
    if (requests < 1000 || requests > 2000000) {
        eprint("--requests must be between 1,000 and 2,000,000: averages of fewer requests say nothing");
        return 2;
    }
    const int n = static_cast<int>(requests);
    five_requests();
    next_step();
    four_systems(load, n, seed);
    next_step();
    five_by_hand();
    next_step();
    up_and_down(load, n, seed);
    next_step();
    hockey_stick(n, seed);
    next_step();
    darts(seed);
    next_step();
    one_line_or_two(n, seed);
    next_step();
    bucket();
    print(
        "\nNow read \"Little's law\" in queueing/README.md again and explain to someone why it needs no probability.");
}
