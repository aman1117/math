# Queues

A queue forms when work arrives and nobody is free to do it. Requests wait for a thread, transactions for a database connection, messages for a
consumer, training jobs for a GPU. This module answers the same questions for all of them: how busy are the servers, how many requests are inside, how
long do they wait, and how much spare capacity is enough?

**After this module** you can size a pool or a fleet from a request rate, say how long a backlog takes to disappear, explain why a server at 95% load
is ten times slower than one at 50%, and prove the formulas behind these answers.

**Before you start:** you need rates ([Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate)), averages and variance
([Averages and spread](../expectation/README.md)) and one sum ([Geometric sums](../sequences_sums/README.md#geometric-sums)). Quick test: if "200
requests per second for 3 seconds are 600 requests" and $1 + \frac{1}{2} + \frac{1}{4} + \dots = 2$ make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Load, service time and utilisation](#load-service-time-and-utilisation) | How many servers does this traffic keep busy? |
| ★ [Little's law](#littles-law) | How many requests are inside at the same moment? |
| [Backlogs: queues as water tanks](#backlogs-queues-as-water-tanks) | The consumer was down for a minute. When has it caught up? |
| [Why waiting explodes near full load](#why-waiting-explodes-near-full-load) | Why is a server at 95% so much slower than one at 80%? |
| [Variability costs time](#variability-costs-time) | Same average, same load: why does one service wait 5 times longer? |
| [Many servers and pooling](#many-servers-and-pooling) | How many connections does the pool need? |
| [Rate limits and bursts](#rate-limits-and-bursts) | What does "100 per second with a burst of 20" let through? |
| [Order, priority and fairness](#order-priority-and-fairness) | Who should go next, and what does it change? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `queue_visual.cpp` | **Step by step in your terminal:** Little's law in blocks, a queue by hand, steps up and down, the hockey stick, long jobs, two lines or one, a token bucket. |
| `one_server.cpp` | One server under your control: change the load, the irregularity or the order, and compare simulation and formula. |
| `pool_size.cpp` | How many connections does your traffic need? Change the rate, the time and the share that may wait. |
| `queue_model.hpp` | The formulas and the small simulators that all programs here share. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module queueing`). |
| `queueing_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first three lessons need almost no probability, so start there. Run `./run queueing/queue_visual` after the lesson on
Little's law. Do the [mixed practice](#mixed-practice) on another day.

In all lessons a *request* is anything that wants to be served, and a *server* is anything that serves one request at a time: a CPU core, a thread, a
connection, a person.

---

## Load, service time and utilisation

**The question.** 1,000 users log in per second. Checking one password keeps a CPU core busy for 0.375 seconds. (That is slow on purpose: it makes
stolen passwords expensive to guess.) How many cores do nothing but check passwords? Guess first: about 4, about 40 or about 400?

**Small example.** One server, 10 seconds. 4 requests arrive, and each needs 2 seconds of work.

- The requests bring $4 \cdot 2 = 8$ seconds of work.
- The server has 10 seconds. It is busy for 8 of them, that is **80%** of the time, and idle for 20%.

On a busier day 6 requests arrive in 10 seconds. They bring 12 seconds of work, but the server still has only 10 seconds. After 10 s there are 2 s of
work left over, after 20 s there are 4 s, after an hour 12 minutes. The queue never stops growing.

Now the log-ins. Every second brings $1{,}000 \cdot 0.375 = 375$ seconds of work. A core can do one second of work per second. So **375 cores** are
busy all the time.

![Blocks of work on a time line, and the waiting work over time at 80% and 120% load](images/work_and_time.svg)

**What to look at:** on the left, work is measured in seconds, so you can put it next to the time of the server. On the right, a simulation with
random requests of 1 s each on average. At 80% load the waiting work goes up and down, but it always comes back to 0. At 120% it grows by 0.2 s in
every second.

**In symbols.** Let $\lambda$ ("lambda") be the **arrival rate**, the number of requests per second. Let $S$ be the **service time**, the seconds for
which one request keeps one server busy, on average. With $c$ servers:

```math
a = \lambda S \qquad\qquad \rho = \frac{a}{c} = \frac{\lambda S}{c}
```

"The **offered load** $a$ is the arrival rate times the service time. The **utilisation** $\rho$ ('rho'), or simply the load, is the offered load
divided by the number of servers." In the small example $\lambda = 0.4$ per second and $S = 2$ s, so $a = 0.8$, and with one server $\rho = 0.8$. The
seconds cancel, so $a$ is a plain number: how many servers are busy on average. Telephone engineers call its unit the *erlang*, after A. K. Erlang of
the Copenhagen Telephone Company.

Many texts use the **service rate** $\mu = 1/S$ ("mew") instead: how many requests one server finishes per second while it works. 2 s per request is
the same as 0.5 requests per second. Then $\rho = \lambda / (c \mu)$, "arrivals divided by capacity".

**Why it is true.** Count the work during a long time $T$.

1. About $\lambda T$ requests arrive. They bring $\lambda T \cdot S$ seconds of work.
2. A busy server does 1 second of work per second. So the busy time of all servers together is exactly the work they have done.
3. The work done is the work that has arrived minus the work that is still waiting. If the waiting work does not grow with $T$, it is tiny compared
   with $T$ in the long run. Then the busy time is $\lambda T S$.
4. Divide by $T$: on average $\lambda S$ servers are busy. With $c$ servers, an average server is busy for the share $\lambda S / c$ of the time.

What if $\lambda S > c$? In the time $T$ the servers can do at most $c T$ seconds of work. At least $(\lambda S - c) T$ seconds are left over, and
this grows for ever. This gives the most important condition of this module:

> **A queue needs $\rho < 1$.** Above 1 the waiting work grows without limit. The queue is called *unstable*.

At exactly $\rho = 1$ it works only if nothing ever varies. With any randomness there is no spare time to recover from a bad moment. The queue then
grows slowly, but without limit, like a [random walk](../stochastic/README.md#random-walks).

**Three uses of the same division.**

| You want | Calculate | Example |
|---|---|---|
| the servers to pay for, if each may be busy only half of the time ([headroom](../units/README.md#peaks-averages-and-headroom)) | $a / 0.5$ | 2,000 requests/s × 10 ms = 20 busy CPUs, so pay for 40 |
| the highest possible rate | capacity / cost of one request | a disk with 150 operations/s: 50 photos/s at 3 operations each, 150 at 1 each |
| the price of a *useful* hour | price / $\rho$ | a GPU for 2 dollars per hour that is busy 40% of the time: 5 dollars per useful hour |

**Careful.** *"The CPU is at 20%, so the server is not overloaded."* A server has many resources, and each one has its own $\rho$: CPU, threads,
connections, disk. Suppose each of 200 threads waits 2 s for a slow database. At 100 requests per second the threads have
$\rho = 100 \cdot 2 / 200 = 1$, but the CPU has almost nothing to do. Its use even *falls*. Calculate $\rho$ for every resource. The largest one
limits the server.

**Your turn.** A disk can do 150 operations per second. 40 photos per second are requested, and each photo needs 3 operations. How busy is the disk? A
new file format needs only 1 operation per photo. How busy is it then?

<details><summary>Answer</summary>

$40 \cdot 3 / 150 = 0.8$, so 80%. With one operation: $40 \cdot 1 / 150 \approx 0.27$, so 27%. The same disk could now serve up to 150 photos per
second instead of 50.

</details>

**Where it is used.**
[security: 1,000 log-ins per second keep 375 cores busy](https://github.com/aman1117/system-design/blob/main/security/README.md#2-password-storage-salts-work-factors-and-the-attackers-arithmetic) ·
[architecture: 20 busy CPUs, 40 paid for](https://github.com/aman1117/system-design/blob/main/architecture/README.md#14-platforms-and-cost-containers-kubernetes-serverless-finops) ·
[networking: a slow server gets 145 requests per second and can do 40](https://github.com/aman1117/system-design/blob/main/networking/README.md#7-load-balancing-algorithms-and-the-slow-server-test) ·
[postmortems: the CPU use fell while all threads were waiting](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#13-slack-cold-clients-and-a-saturated-transit-gateway-2021-01-04) ·
[distributed training: which share of the peak is useful work?](https://github.com/aman1117/ml/blob/main/distributed/README.md#15-torchcompile-profiling-and-mfu)

---

## Little's law

**The question.** A service makes 50 calls per second to another service. Normally a call takes 20 ms. One day the other service hangs, and every call
waits for the timeout of 1 second. How many calls are now waiting at the same moment? Is a pool of 40 threads enough?

**Small example.** Watch a small server for ten seconds. Five requests come. Each block is one request that is inside for one second:

```
second       0  1  2  3  4  5  6  7  8  9
request A    ■  ■  ■                           3 s
request B       ■  ■  ■  ■                     4 s
request C                ■  ■                  2 s
request D                   ■  ■  ■  ■  ■      5 s
request E                         ■            1 s
inside       1  2  2  1  2  2  1  2  1  1
```

Count the blocks in two ways.

- **Row by row:** $3 + 4 + 2 + 5 + 1 = 15$. This adds up how long each request stays.
- **Column by column:** $1 + 2 + 2 + 1 + 2 + 2 + 1 + 2 + 1 + 1 = 15$. This adds up how many are inside in each second.

They are the same 15 blocks, so the two totals must be equal. Now divide by the 10 seconds. The columns say: on average **1.5** requests are inside.
The rows say: 5 requests in 10 s are 0.5 per second, each stays $15 / 5 = 3$ s on average, and $0.5 \cdot 3 = 1.5$.

![The five requests as rows, and as the area between an arrival stair and a departure stair](images/little_squares.svg)

**What to look at:** on the right, the blue stair goes up by 1 when a request arrives, the orange one when a request leaves. The same 15 blocks lie
between them. The *height* of the gap is the number inside at that moment. Its *width* is time spent inside. (E leaves before D, so the two widths at
the top are 3 and 3, not 5 and 1. The sum is the same.)

**In symbols.**

```math
L = \lambda W
```

"The average number inside is the arrival rate times the average time inside." This is **Little's law**; John Little published the first proof
in 1961. $L$ is the average number inside (1.5), $\lambda$ is the arrival rate (0.5 per second), and $W$ is the average time from arrival to
departure, waiting included (3 s). Two of the numbers give the third: $W = L / \lambda$ and $\lambda = L / W$.

Back to the question. Normally $50 \cdot 0.02 = 1$ call is under way. With the timeout it is $50 \cdot 1 = 50$. All 40 threads are stuck, and the
whole service stops, also the parts that never needed the broken service.

**Why it is true.** Watch any system for a time $T$. $N$ requests come, and they stay $W_1, W_2, \dots, W_N$ seconds. Let $A$ be the area of the
picture, the total number of blocks.

1. Count by requests: $A = W_1 + W_2 + \dots + W_N = N \cdot W$, because a sum is the number of terms times their average.
2. Count by time: $A = L \cdot T$, because $L$ is the average height of the picture over the time $T$.
3. It is the same area, so $L \cdot T = N \cdot W$. Divide by $T$: $L = \frac{N}{T} \cdot W = \lambda W$.

That is the whole proof. Look at what it does *not* use: no probability and no distribution. The requests may come at random, in bursts or like
clockwork. They may be served in any order, by any number of servers. Little's law is bookkeeping. Here are four simulated systems
(`./run queueing/queue_visual`, step 2), and in the last two nothing is random. The first number was measured by watching the clock, the last one by
asking the requests:

| System | $L$, over time | $\lambda$ per second | $W$ in seconds | $\lambda W$ |
|---|---|---|---|---|
| random arrivals, one server, 80% busy | 4.0004 | 0.7983 | 5.0115 | 4.0004 |
| the same requests, the newest goes first | 3.9657 | 0.7983 | 4.9680 | 3.9657 |
| 100 jobs of 0.5 s at the start of every minute | 42.0950 | 1.6671 | 25.2500 | 42.0950 |
| one job every 10 s, taking 3 s and 9 s in turn | 0.6000 | 0.1000 | 6.0000 | 0.6000 |

**One gap to close: the edges.** The proof counts whole rows. If a request is inside when the watching starts or ends, its row is cut off, and the two
counts differ by at most the time it stays. So if $m$ requests are cut off, and none stays longer than $w$ seconds, then $L$ and $\lambda W$ differ by
at most $m w / T$. With 500 such requests, none longer than 2 s, and one hour, that is $500 \cdot 2 / 3{,}600 \approx 0.28$ requests. The longer you
watch, the smaller it gets. Two things can go wrong. If the number inside grows for ever, it has no average at all. And a request that never leaves (a
leaked connection) is inside all the time, but it is missing in every list of finished requests.

![Stairs of a system without any chance, and the effect of cut-off requests for longer and longer windows](images/little_long.svg)

**What to look at:** on the left, 100 jobs come at every full minute. Nothing is random, and the law holds. On the right, windows cut out of a random
queue, with requests cut off at both ends. A window that is 10 times as long makes the difference 10 times as small.

**Draw the box where you like.** The law works for anything that has an inside:

| The box is drawn around | $\lambda$ | $W$ | $L$ |
|---|---|---|---|
| the database connections | 2,000 transactions/s | 5 ms | 10 busy connections (the offered load $\lambda S$ again) |
| only the waiting line | $\lambda$ | mean wait $W_q$ | $L_q = \lambda W_q$ requests in line |
| a cache | 2,000 new keys/s | each lives for 60 s | 120,000 keys |
| a network path | 125 MB/s | 100 ms round trip | 12.5 MB under way (the **bandwidth-delay product**) |
| all video players in the world | views started per second | length of a view | 1 billion hours per day / 24 hours = 41.7 million now |
| 8 clients that each start again when they are done | $8 / 6 = 1.33$ per tick | 6 ticks | always 8 |

The last one is a **closed loop**. There $L$ is fixed, so the law gives the throughput: $\lambda = L / W$. Slower answers mean fewer requests.

**Careful.** *"W is the service time."* No, it is the whole time inside the box, waiting included. And the law connects *averages*: $\lambda$ times
the [p99](../averages_tails/README.md#percentiles-and-tail-latency) of the time (99% stay below it) is not the p99 of the number inside.

**Your turn.** 12,000 messages sit in a queue, and it has been about that many all day. 400 new ones arrive per second. How old is a message when it
leaves the queue, on average?

<details><summary>Answer</summary>

$W = L / \lambda = 12{,}000 / 400 = 30$ s. You did not need to know how many consumers there are or how fast they are.

</details>

**Where it is used.**
[reliability: 50 calls stuck in a timeout](https://github.com/aman1117/system-design/blob/main/reliability/README.md#2-timeouts-and-deadlines) ·
[databases: 10 busy connections for 5,000 clients](https://github.com/aman1117/system-design/blob/main/databases/README.md#11-connection-pooling-why-5000-connections-is-a-bug) ·
[networking: 470 new connections per second use up all ports](https://github.com/aman1117/system-design/blob/main/networking/README.md#3-tcp-handshakes-slow-start-and-why-bytes-cost-round-trips) ·
[ticket shop: how many people to let in per second](https://github.com/aman1117/system-design/blob/main/interviews/14-ticket-booking.md#2-back-of-the-envelope-estimates) ·
[serving: how many requests a model server works on at once](https://github.com/aman1117/ml/blob/main/serving/README.md#10-load-testing-and-capacity-planning)

---

## Backlogs: queues as water tanks

**The question.** A consumer can handle 110 messages per second, and 100 arrive. It was down for one minute. When has it caught up: after another
minute, after ten minutes, or after an hour?

**Small example.** Think of a water tank. 100 litres per second flow in. The drain at the bottom can take 110 per second.

- For 60 s the drain is closed. The level rises to $60 \cdot 100 = 6{,}000$.
- Then the drain opens. 110 go out per second, but 100 still come in. The level falls by only 10 per second.
- $6{,}000 / 10 = 600$ s. That is **ten minutes** for one minute of outage.

![A backlog that rises for one minute and falls at four different speeds, and an enlarged view near zero](images/backlog.svg)

**What to look at:** on the left, the level rises with the full inflow, but it falls only with the *spare* capacity. The pale curve is a simulation
with random traffic; it stays close to the straight line. On the right you see the end of that curve, enlarged. The straight line says that nobody
waits any more. In truth short queues come and go all the time.

**In symbols.** Let $\lambda$ be what arrives per second, $\mu$ what can be handled per second (the capacity) and $Q(t)$ the **backlog**, that is what
waits at time $t$. While the queue is not empty:

```math
Q(t) = Q(0) + (\lambda - \mu)\, t \qquad\qquad T_{\text{drain}} = \frac{Q}{\mu - \lambda}
```

"The time to drain is the backlog divided by the spare capacity." After an outage of length $D$ the backlog is $\lambda D$, so
$T_{\text{drain}} = D \cdot \frac{\lambda}{\mu - \lambda}$. Divide above and below by $\mu$ and you get $D \cdot \frac{\rho}{1 - \rho}$ with
$\rho = \lambda / \mu$. Here $\rho = 100 / 110$ and the factor is 10: every minute of outage costs ten minutes. Remember this factor
$\frac{\rho}{1 - \rho}$. It comes back in the next two lessons.

**Why it is true.** What is in the tank is what was in it, plus what came in, minus what went out. In one second $\lambda$ come in and $\mu$ go out,
so the level changes by $\lambda - \mu$ in every second. Something that changes by the same amount every second is a
[straight line](../functions/README.md#straight-lines), and it reaches 0 after $Q / (\mu - \lambda)$ seconds. (If the rates change during the day, the
level is the [area](../integrals/README.md#area-and-accumulation) between the two rate curves.)

We pretended that exactly 100 messages come in every second. Real arrivals vary. But in 60 s about $6{,}000 \pm \sqrt{6{,}000}$ of them come, that is
$6{,}000 \pm 77$ ([Poisson](../distributions/README.md#poisson-counting-rare-events)). The randomness is only 1% of such a backlog. So the straight
line is a good picture of a *long* queue. It is called the **fluid approximation**. For a short queue it fails: it claims that nobody ever waits below
100% load. The next lesson shows how wrong that is.

**Two times that are easy to mix up.** The *last message in the line* waits only for the messages in front of it, and those leave at full speed:
$Q / \mu = 6{,}000 / 110 \approx 55$ s. The *line* is empty only after $Q / (\mu - \lambda) = 600$ s, because new messages keep joining it.

**The same tank in other places.**

| Situation | Calculation |
|---|---|
| A replica gets 1.5 s of work per second ($\rho = 1.5$). | Its lag grows by $\rho - 1 = 0.5$ s per second: 3 s after 6 s. |
| A limit is 100 per second, 300 arrive, and the servers learn the count 0.1 s too late. | Too many get in: rate × delay = $300 \cdot 0.1 = 30$. |
| An advertiser's budget is empty, but the stop signal needs 25 s, at 5 dollars per second. | 125 dollars too much. |
| At the peak 35 cases per second arrive and the reviewers can do 12. | After an hour $(35 - 12) \cdot 3{,}600 = 82{,}800$ cases wait. |
| 6,500 cases a day, 3 minutes each, and people who work 8 hours. | 325 hours of work / 8 hours = 41 people. |

**Your turn.** A burst of 1,500 events per second lasts for 20 s. The job can handle 1,000 per second. After the burst 800 per second arrive. How
large does the backlog get? How long does the last event of the burst wait? When is the backlog gone?

<details><summary>Answer</summary>

It grows by 500 per second for 20 s: 10,000 events. The last event of the burst waits for the 10,000 in front of it, $10{,}000 / 1{,}000 = 10$ s. The
backlog is gone after $10{,}000 / (1{,}000 - 800) = 50$ s.

</details>

**Where it is used.**
[messaging: ten minutes for a one-minute outage](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) ·
[stream processing: catching up after a crash](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#12-fault-tolerance-checkpoints-and-exactly-once) ·
[replication: a lag that grows by half a second per second](https://github.com/aman1117/system-design/blob/main/replication/README.md#replication-lag-is-a-queue) ·
[rate limiter: how many slip through between two syncs](https://github.com/aman1117/system-design/blob/main/interviews/02-rate-limiter.md#62-where-to-count-central-split-synced-or-leased) ·
[ad serving: overspending until every server knows](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#64-budget-pacing-across-a-distributed-fleet)

---

## Why waiting explodes near full load

**The question.** A request needs 10 ms of work. When the server is 50% busy, a request spends 20 ms inside on average, waiting included. How long is
it at 90%, and at 99%? Write down a guess.

**Small example.** First: why does anybody wait if the server has time to spare? Five requests come, every 10 ms on average, and they need 8 ms on
average. The load is 80%.

| Request | Gap before it | It needs | It waits |
|---|---|---|---|
| 1 | | 4 ms | 0 |
| 2 | 10 ms | 16 ms | $0 + 4 - 10$ is below 0, so 0 |
| 3 | 5 ms | 4 ms | $0 + 16 - 5 = 11$ ms |
| 4 | 10 ms | 8 ms | $11 + 4 - 10 = 5$ ms |
| 5 | 15 ms | 8 ms | $5 + 8 - 15$ is below 0, so 0 |

Each line uses the line above it: *new wait = old wait + old service time − gap*, but never less than 0. This is **Lindley's rule** (or recursion),
and a loop over it is already a simulator. The average wait is $16 / 5 = 3.2$ ms. Now make every gap exactly 10 ms and every service time exactly 8
ms. The load is the same, and nobody ever waits. So below 100% load, waiting comes from **irregularity**: a long job or a short gap makes a line, and
the server needs spare time to clear it.

**In symbols.** The simplest irregular world is called **M/M/1**. Requests arrive at random moments with the rate $\lambda$
([The Poisson process](../stochastic/README.md#the-poisson-process)), the service times are
[exponential](../distributions/README.md#exponential-waiting-without-memory) with the mean $S$, and there is 1 server. Both M's stand for
*memoryless*: what has happened so far says nothing about what comes next. Let $P_n$ be the share of the time with exactly $n$ requests inside. Then

```math
P_n = (1 - \rho)\,\rho^n \qquad\qquad L = \frac{\rho}{1 - \rho} \qquad\qquad W = \frac{S}{1 - \rho}
```

"The time inside is the service time divided by the spare share of the server." With $S = 10$ ms:

| Load $\rho$ | 50% | 80% | 90% | 95% | 99% |
|---|---|---|---|---|---|
| Time inside $W$ | 20 ms | 50 ms | 100 ms | 200 ms | 1,000 ms |

![The time inside against the load, as formula and as simulated points](images/hockey_stick.svg)

**What to look at:** the curve is nearly flat up to 60% and then turns upward like a hockey stick. The dots are simulations. The dashed curve is the
p99: at 80% load one request in a hundred takes more than 23 times the service time. The bend is called the *knee*. Services that must answer fast are
planned to the left of it, at 50% to 70% load.

**Why it is true.** Four steps.

**1. Steps up and steps down balance.** Write down all the time how many requests are inside. The number goes up by 1 with each arrival and down by 1
with each departure. Between two climbs from 2 to 3 it must come down from 3 to 2. So in the long run both steps are equally frequent. The same is
true for every pair of neighbours $n$ and $n + 1$. How frequent are they?

- Up from $n$: the number is $n$ for the share $P_n$ of the time, and arrivals come at the rate $\lambda$. That makes $\lambda P_n$ steps per second.
- Down from $n + 1$: the number is $n + 1$ for the share $P_{n+1}$ of the time, and the server finishes $1/S$ requests per second. That makes
  $P_{n+1} / S$ steps per second.

$$\lambda P_n = \frac{P_{n+1}}{S} \quad \Rightarrow \quad P_{n+1} = \lambda S \cdot P_n = \rho P_n$$

Each level gets $\rho$ times the time of the level below it. This is the place where we need *memoryless*, twice. At every moment requests arrive at
the rate $\lambda$, no matter when the last one came. And the server finishes at the rate $1/S$, no matter how long the current request has been
running.

![A path of the number inside with marked steps between 2 and 3, and the time spent at each level](images/up_and_down.svg)

**What to look at:** on the left, red arrows go from 2 to 3 and green ones from 3 to 2. They must take turns, so there are 5 of each. On the right,
the result at 80% load: each bar is 0.8 times as high as the bar before it.

**2. The shares.** The server is idle for the share $1 - \rho$ of the time ([first lesson](#load-service-time-and-utilisation)), so $P_0 = 1 - \rho$.
Multiply by $\rho$ for each level: $P_n = (1 - \rho) \rho^n$. For $\rho = 0.5$ these are 1/2, 1/4, 1/8, and so on.

**3. The average number.** For which share of the time are *at least* $n$ requests inside? At least 1: $\rho$, because then the server is busy. Every
level has $\rho$ times the time of the one below it, so "at least 2" has $\rho$ times the time of "at least 1". That is $\rho^2$, then $\rho^3$, and
so on. A moment with 3 requests inside counts in "at least 1", in "at least 2" and in "at least 3": three times, as it should. So the average number
is $L = \rho + \rho^2 + \rho^3 + \dots = \frac{\rho}{1 - \rho}$. Check with $\rho = 0.5$: $\frac{1}{2} + \frac{1}{4} + \frac{1}{8} + \dots = 1$.

**4. [Little's law](#littles-law)** turns the number into a time: $W = \frac{L}{\lambda} = \frac{\rho}{\lambda (1 - \rho)} = \frac{S}{1 - \rho}$,
because $\rho = \lambda S$.

We took one thing for granted: that the shares $P_n$ settle down in the long run. For $\rho < 1$ they do
([Steady states and balance](../stochastic/README.md#steady-states-and-balance)).

**Read the formula.** In every second $\rho$ seconds of new work arrive, and the server can do 1 second. Only the difference, the spare time
$1 - \rho$, makes a line shorter. From 90% to 95% the load grows by 5 points, but the spare time halves. So the time inside doubles.

**Not only the average.** A request comes at a random moment, so it finds $n$ others inside with the probability $P_n = (1 - \rho) \rho^n$. If the
oldest goes first, it leaves at the completion number $n + 1$ from then on. These probabilities mean: each completion is its own with the same
probability $1 - \rho$, if the earlier ones were not. So its end is as memoryless as the end of a service, only rarer. The time inside is exponential
with the mean $W$, and 1% of the requests need longer than $\ln(100) \cdot W \approx 4.6 \cdot W$. That is the p99 in the picture.

**A queue with a limit.** Let there be room for at most $K$ requests; whoever finds it full is refused (M/M/1/K). Step 1 stays the same, but the
levels end at $K$. Take $1, \rho, \dots, \rho^K$ and divide by their [sum](../sequences_sums/README.md#geometric-sums), so that all shares add up
to 1: $P_n = \rho^n \cdot \frac{1 - \rho}{1 - \rho^{K+1}}$. (At $\rho = 1$ all levels have the same share, $\frac{1}{K+1}$.) At 90% load and $K = 10$,
5% of the requests are refused, and nobody ever has more than 9 others in front. This works above 100% load, too. The server can even predict the wait
of a new request: about $n \cdot S$ with $n$ requests in front of it. If the client will not wait that long, refuse the request at the door.

**Careful.** *"Twice the load, twice the time."* From 45% to 90% the time inside grows from $S / 0.55 \approx 1.8 \cdot S$ to $10 \cdot S$. And do not
put an *average* load into the formula: the busy hours cost more than the quiet hours save
([Jensen's inequality](../expectation/README.md#jensens-inequality)).

**Your turn.** A database needs 4 ms per query and is 75% busy. Then the cache in front of it loses some of its hits, and the load rises to 95%. How
long does a query take before and after, waiting included?

<details><summary>Answer</summary>

Before: $4 / (1 - 0.75) = 16$ ms. After: $4 / (1 - 0.95) = 80$ ms. The load grew by about a quarter, the time by a factor of 5.

</details>

**Where it is used.**
[estimation: the hockey stick in numbers](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick) ·
[reliability: overload, and refusing requests at the door](https://github.com/aman1117/system-design/blob/main/reliability/README.md#6-overload-congestion-collapse-load-shedding-admission-control-and-fair-queueing) ·
[principal: capacity is measured at the knee, not at 100% CPU](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) ·
[stock exchange: why each matching thread stays below 70%](https://github.com/aman1117/system-design/blob/main/interviews/23-stock-exchange.md#63-low-latency-lmax-style)

---

## Variability costs time

**The question.** Two services look the same on the dashboard: 1 ms per request on average, 80% busy, random arrivals. In one of them requests wait 2
ms on average, in the other 10 ms. What does the dashboard not show?

**Small example.** You arrive while a server is busy. How long until the current job is done? Compare two servers. The average job takes 2 ms on both.

- Server A: every job takes 2 ms. You come at some random moment of it, so on average half of it is left: **1 ms**.
- Server B: the jobs take 1, 1, 1 and 5 ms. Together they fill 8 ms, and the long job fills 5 of them. So with probability 5/8 you hit the long job,
  and then 2.5 ms are left on average. With probability 3/8 you hit a short one, and 0.5 ms are left. Together:
  $\frac{5}{8} \cdot 2.5 + \frac{3}{8} \cdot 0.5 = 1.75$. So **1.75 ms**, although the average job is the same.

A long job hurts twice. It takes longer, *and* you hit it more often. (The same effect makes you wait too long for a bus:
[The inspection paradox](../stochastic/README.md#the-inspection-paradox).)

![The time left of the current job as triangles, for equal and for unequal jobs](images/rest_of_a_job.svg)

**What to look at:** the time left falls from the full length of a job to 0, which gives a triangle for each job. The area of a triangle grows with
the *square* of the job's length: the job of 5 ms has 25 times the area of a job of 1 ms. The green line is the average height.

**In symbols.** Measure irregularity with the *coefficient of variation*, the standard deviation divided by the mean
([Standardising](../expectation/README.md#standardising)). It is 0 if all values are equal, and 1 for exponential times. Let $c_s$ be the one of the
service times and $c_a$ the one of the gaps between arrivals. (Do not mix them up with $c$, the number of servers.) Let $W_q$ be the mean wait before
the service starts. For one server:

```math
\begin{aligned}
W_q &= \frac{\rho}{1 - \rho} \cdot \frac{1 + c_s^2}{2} \cdot S && \text{random arrivals (Pollaczek-Khinchine): exact} \\
W_q &\approx \frac{\rho}{1 - \rho} \cdot \frac{c_a^2 + c_s^2}{2} \cdot S && \text{any arrivals (Kingman): an approximation}
\end{aligned}
```

"The mean wait is a load factor times a variability factor times the service time." (Other texts call the two cases M/G/1 and G/G/1. G stands for
*general*: any distribution.) This answers the question. At 80% the load factor is $0.8 / 0.2 = 4$. If all requests take exactly 1 ms, the variability
factor is $\frac{1}{2}$, and the wait is 2 ms. With $c_s = 2$ (many quick requests and a few very slow ones) it is $\frac{1 + 4}{2} = 2.5$, and the
wait is 10 ms. For exponential times the factor is 1, and we are back at M/M/1.

![Mean wait against the load for three kinds of service times, and how far Kingman's formula is off](images/variability.svg)

**What to look at:** on the left, all curves have the same shape; irregular jobs only stretch it. On the right, simulated waits divided by Kingman's
formula. For random arrivals the ratio is 1 at every load. For other arrivals the formula is good near full load and poor at low load.

**Why it is true.** First for random arrivals. Where does each factor come from?

1. **The rest of the current job.** Let $R$ be the average time left when a request finds the server busy. In the picture a job of length $s$ is a
   triangle with the area $s^2 / 2$. The average height is the area of all triangles divided by the total time, so $R$ is the average of $s^2 / 2$
   divided by the average of $s$. The average square is the variance plus the square of the mean ([Variance](../expectation/README.md#variance)):
   $c_s^2 S^2 + S^2$. So $R = \frac{c_s^2 S^2 + S^2}{2 S} = \frac{1 + c_s^2}{2} \cdot S$. This is the **variability factor**. Check with server B: the
   average square is $28 / 4 = 7$, and $R = 3.5 / 2 = 1.75$ ms.
2. **The whole wait.** A new request finds the server busy with probability $\rho$. So the current job costs it $\rho R$ on average. Then it waits for
   everybody who is already in line: $L_q$ requests on average, each with a service time of $S$. By Little's law for the line, $L_q = \lambda W_q$, so
   they cost $\lambda W_q S = \rho W_q$. Together: $W_q = \rho R + \rho W_q$.
3. **Solve it.** $(1 - \rho) W_q = \rho R$, so $W_q = \frac{\rho}{1 - \rho} \cdot R$. This is the **load factor**. The wait stands on both sides,
   because those in front of you had to wait for those in front of them.

Step 2 uses that a new request sees the *average* state of the queue. For arrivals at random moments this is true, because an arrival is equally
likely at every moment, whatever the queue looks like. (We only give this reason. The complete proof is in R. W. Wolff's paper *Poisson arrivals see
time averages*, 1982.) It is written for "oldest first", but every order that ignores the size of the jobs has the same average
([last lesson](#order-priority-and-fairness)).

**Now for any arrivals.** (This is the hardest proof of the module. You can skip it at the first reading.) Take Lindley's rule and give a name to what
"never less than 0" adds: the idle time $I$. With $X$ = old service time − gap, it says new wait = old wait + $X + I$. (Request 5 in the
[M/M/1 lesson](#why-waiting-explodes-near-full-load): $5 + 8 - 15 + I = 0$, so $I = 2$ ms.)

- *Take averages.* In the long run the new and the old wait have the same average. So the average of $I$ is minus the average of $X$. Call it $m$: the
  mean gap $S / \rho$ minus the mean service time $S$, the spare time per request.
- *Take squares.* Write it as new wait − $I$ = old wait + $X$. The new wait or $I$ is always 0, so their product is 0 and the left square is just (new
  wait)² + $I^2$. The right square is (old wait)² + 2 · old wait · $X$ + $X^2$. Average both sides. In the long run the squares of the two waits have
  the same average, so they cancel, and the mean of old wait · $X$ is $-m W_q$, because both are independent:
  $\mathbb{E}[I^2] = -2 m W_q + \mathbb{E}[X^2]$, with $\mathbb{E}$ for "the average of".
- *Solve.* $W_q = \frac{\mathbb{E}[X^2] - \mathbb{E}[I^2]}{2 m}$. Subtract $m^2$ from both averages of squares, and they become variances:

$$W_q = \frac{\mathrm{Var}(X) - \mathrm{Var}(I)}{2 m} \qquad \text{with} \quad \mathrm{Var}(X) = c_s^2 S^2 + c_a^2 \left(\frac{S}{\rho}\right)^2$$

The variance of a difference of independent quantities is the *sum* of their variances
([Adding random quantities](../expectation/README.md#adding-random-quantities)). That is why the irregularity of the arrivals and that of the services
**add up**. The spare time $m = S (1 - \rho) / \rho$ below the line gives the load factor.

**What is proven, and what is not.** Everything up to here is proven, for independent gaps and service times in a queue that has settled, if these
averages are finite. A variance is never negative. So without $\mathrm{Var}(I)$ we get a sure upper limit:
$W_q \le \frac{\rho}{1 - \rho} \cdot \frac{c_a^2 / \rho^2 + c_s^2}{2} \cdot S$. Kingman's formula is this limit without the $\rho^2$. That step is
**not** a theorem. It is exactly right for random arrivals, and it becomes right when $\rho$ comes close to 1 (J. F. C. Kingman, 1961). In between you
have to test it:

| Arrivals (services with $c_s = 1$) | Load | Simulated wait | Kingman | Proven limit |
|---|---|---|---|---|
| like clockwork, $c_a = 0$ | 50% | 0.25 | 0.50 | 0.50 |
| like clockwork, $c_a = 0$ | 90% | 4.2 | 4.5 | 4.5 |
| in bursts, $c_a = 2$ | 50% | 3.4 | 2.5 | 8.5 |
| in bursts, $c_a = 2$ | 90% | 23 | 22.5 | 26.7 |

(All waits in service times. Try your own traffic: `./run queueing/one_server --arrival-cv 0 --load 0.5`.) Not only $c_a$ matters, but also the shape
of the bursts: two other kinds with $c_a = 2$ gave waits of 2.2 and 5.3 at 50% load. At 90% they gave 22 and 25, so there the shape matters less.

For a pool of servers people multiply the wait of the [next lesson](#many-servers-and-pooling) by the same variability factor. This *Allen-Cunneen
approximation* is a rule of thumb as well: with 4 servers at 80% load it was within 5% for random arrivals in our simulations, but 10% to 45% off for
others.

**Careful.** *"One slow request in a hundred does not matter."* Let 99 jobs take 1 ms and one take 101 ms. The mean is 2 ms. The average square is
$(99 + 10{,}201) / 100 = 103$, so $R = 103 / 4 \approx 26$ ms instead of 1 ms. On average *every* request, also a quick one, waits 26 times as long as
with equal jobs. Cut long jobs into pieces, limit them, or give them their own server. (Some
[power-law](../distributions/README.md#zipf-pareto-and-the-8020-rule) sizes have an infinite variance. Then the mean wait is infinite, too, at any
load.)

**Your turn.** A server is 75% busy, a request takes 4 ms on average, and the arrivals are random. How long is the mean wait if all requests are
equal, if they are exponential, and if $c_s = 3$?

<details><summary>Answer</summary>

The load factor is $0.75 / 0.25 = 3$. The variability factors are $\frac{1}{2}$, 1 and $\frac{1 + 9}{2} = 5$. So the waits are
$3 \cdot \frac{1}{2} \cdot 4 = 6$ ms, 12 ms and 60 ms.

</details>

**Where it is used.**
[estimation: why variance matters](https://github.com/aman1117/system-design/blob/main/estimation/README.md#8-queueing-iii-variance-matters-pollaczek-khinchine-and-kingman) ·
[serving: a long prompt is cut into chunks so that nobody waits behind it](https://github.com/aman1117/ml/blob/main/serving/README.md#8-other-tricks-prefix-caching-chunked-prefill-flashattention-parallelism) ·
[job scheduler: spreading the crowd at the top of the hour](https://github.com/aman1117/system-design/blob/main/interviews/19-job-scheduler.md#64-the-top-of-hour-herd-fairness-and-protecting-downstream-systems)

---

## Many servers and pooling

**The question.** 2,000 transactions arrive per second, and each holds a database connection for 5 ms. By Little's law 10 connections are busy on
average. Is a pool of 11 enough? Or do you need 15, 20 or 100?

**Small example.** Two servers share one line. On average $a = 1$ of them is busy, so the load is 50%. How much time does the system spend with 0, 1,
2, … requests inside? Compare neighbours, as we did for [one server](#why-waiting-explodes-near-full-load), and give "0 inside" the weight 1.

- 1 inside: one server works. The weight is $\frac{a}{1} = 1$ times the weight before: 1.
- 2 inside: now two servers work, so this level is left twice as fast. The weight is $\frac{a}{2} = \frac{1}{2}$ times the one before: 1/2.
- 3, 4, … inside: still only two servers. Each weight is half the one before: 1/4, 1/8, …

All weights together: $1 + 1 + \left(\frac{1}{2} + \frac{1}{4} + \frac{1}{8} + \dots\right) = 1 + 1 + 1 = 3$. A new request must wait when 2 or more
are inside, and these levels have the weight 1 of 3. So **one third** of the requests must wait. If each server had its own line at 50% load, it would
be **one half**.

**In symbols.** For $c$ servers with one shared line (M/M/c) and an offered load $a = \lambda S$ below $c$:

```math
C(c, a) = \frac{w}{1 + a + \frac{a^2}{2!} + \dots + \frac{a^{c-1}}{(c-1)!} + w}
\quad \text{with} \quad w = \frac{a^c}{c!} \cdot \frac{c}{c - a}
\qquad\qquad W_q = \frac{C(c, a) \cdot S}{c - a}
```

"The probability to wait is the weight of 'all servers busy' divided by the weight of all levels. The mean wait is this probability times the service
time, divided by the number of spare servers." The formula is called **Erlang C**. $c!$ ("c factorial") means $1 \cdot 2 \cdot 3 \cdots c$. The two
servers above: $w = \frac{1}{2} \cdot \frac{2}{1} = 1$, so $C = \frac{1}{1 + 1 + 1}$, and the mean wait is $\frac{1}{3} S$. With two separate lines it
is $S$, three times as long.

For the database pool, with $a = 10$ and $S = 5$ ms:

| Connections | Load | Must wait | Mean wait |
|---|---|---|---|
| 11 | 91% | 68% | 3.4 ms |
| 12 | 83% | 45% | 1.1 ms |
| 15 | 67% | 10% | 0.10 ms |
| 17 | 59% | 3.1% | 0.02 ms |
| 19 | 53% | 0.8% | 0.004 ms |

11 is not enough. 15 to 19 are fine. 100 would be a waste. (`./run queueing/pool_size --rate 2000 --ms 5` makes this table for your traffic.)

![The share of requests that must wait, for pools of 11 to 20, and for three pool sizes in units of the square root](images/pooling.svg)

**What to look at:** on the left, a few spare connections do almost all the work. (In the green pools less than 1% must wait.) On the right,
three pools of very different size. If you count the spare connections in units of $\sqrt{a}$, they all lie on nearly the same curve.

**Why it is true.** The same balance as for one server, with one change.

1. **Neighbours $n$ and $n + 1$ balance.** Up: $\lambda P_n$ steps per second. Down: with $n + 1$ requests inside, $n + 1$ servers work, and each
   finishes $1/S$ requests per second. So $\lambda P_n = (n + 1) \cdot P_{n+1} / S$, which means $P_{n+1} = \frac{a}{n + 1} P_n$. Starting from the
   weight 1 this gives $1, a, \frac{a^2}{2!}, \frac{a^3}{3!}, \dots$ These are the terms below the line.
2. **When all $c$ servers are busy**, more requests do not bring more working servers. From there on each weight is $\frac{a}{c} = \rho$ times the one
   before. The levels $c, c + 1, \dots$ weigh together $\frac{a^c}{c!} (1 + \rho + \rho^2 + \dots) = \frac{a^c}{c!} \cdot \frac{1}{1 - \rho}$, and
   $\frac{1}{1 - a/c} = \frac{c}{c - a}$. That is $w$.
3. **A random arrival sees the average state**, as in [the lesson before](#variability-costs-time). So it must wait with the probability $w$ divided
   by all weights.
4. **The mean wait.** While all servers are busy, each further level has $\rho$ times the time of the one below, exactly as in M/M/1. So during that
   time $\frac{\rho}{1 - \rho} = \frac{a}{c - a}$ requests stand in line on average. Over the whole time that is $L_q = C \cdot \frac{a}{c - a}$.
   Little's law gives $W_q = L_q / \lambda$, and $a / \lambda = S$.

This is exact for random arrivals and exponential service times. For other service times there is no such simple formula, only approximations.

**How much spare? The square-root rule.** Imagine that there are always enough servers. Then step 1 never stops, and the weights are $\frac{a^n}{n!}$
for every $n$. That is the [Poisson distribution](../distributions/README.md#poisson-counting-rare-events) with the mean $a$, and its standard
deviation is $\sqrt{a}$. So about $a \pm \sqrt{a}$ servers are busy at a random moment. A pool needs the mean plus a few standard deviations,
rounded up:

$$c \approx a + \beta \sqrt{a}$$

| Busy on average | $\beta = 1$ ("beta") | $\beta = 2$ | Load at $\beta = 2$ |
|---|---|---|---|
| 10 | 14 servers, 17% must wait | 17 servers, 3.1% must wait | 59% |
| 100 | 110 servers, 24% must wait | 120 servers, 3.3% must wait | 83% |
| 1,000 | 1,032 servers, 22% must wait | 1,064 servers, 2.7% must wait | 94% |

The same $\beta$ means about the same chance to wait, whatever the size. This is why **pooling** pays: one pool with 1,000 busy servers needs 64 spare
ones. A hundred pools with 10 busy servers need 7 spare ones each, 700 together. (That for large pools the chance depends only on $\beta$ was proven
by Halfin and Whitt in 1981. Here you only see it in the numbers.)

**Without a waiting line** a request that finds all servers busy is refused. Then the levels end at $c$, and the share of refused requests is
$B(c, a) = \frac{a^c / c!}{1 + a + \dots + a^c / c!}$, called **Erlang B**. For the two servers: $\frac{1/2}{1 + 1 + 1/2} = \frac{1}{5}$. Programs
calculate it by adding one server at a time, because then no factorial gets too large: $B_0 = 1$ and $B_k = \frac{a B_{k-1}}{k + a B_{k-1}}$. Erlang C
has the same terms, only the last one is $\frac{1}{1 - \rho}$ times as large, and that gives $C = \frac{B}{1 - \rho (1 - B)}$.

**Careful.** *"Never run servers above 70%."* That is good advice for one server: at 90% a request waits 9 service times. But in a pool of 100 servers
at 90% only 22% of the requests wait at all, and the mean wait is 0.02 service times. The opposite mistake is to pool everything: one slow kind of
request can then use up all connections. Separate pools (*bulkheads*) cost more servers and buy isolation.

**Your turn.** The traffic doubles, so 20 connections are busy on average instead of 10. The old pool had 17 connections, and 3.1% of the requests had
to wait. How many do you need for about the same chance: 27, 30 or 34?

<details><summary>Answer</summary>

The old margin was $7 = \beta \sqrt{10}$, so $\beta \approx 2.2$. Now $20 + 2.2 \cdot \sqrt{20} \approx 29.8$, so **30**. Erlang C agrees: 2.5% must
wait. 34 would be more than you need (0.3% wait), because the margin grows only with the square root. 27 would be too few (10% wait), because the old
margin of 7 is no longer enough.

</details>

**Where it is used.**
[databases: 19 connections instead of 5,000](https://github.com/aman1117/system-design/blob/main/databases/README.md#11-connection-pooling-why-5000-connections-is-a-bug) ·
[estimation: why pooling wins](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins) ·
[reliability: when separate pools are worth their price](https://github.com/aman1117/system-design/blob/main/reliability/README.md#5-bulkheads-and-isolation) ·
[cluster scheduler: why one big cell needs fewer machines](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#7-scaling-and-evolution)

---

## Rate limits and bursts

**The question.** An API allows "100 requests per second with a burst of 20". How many requests can one client get through in one second? And in ten
seconds?

**Small example.** A **token bucket** has room for 3 tokens. Tokens drip in steadily, one per second, so half a token in half a second. What finds the
bucket full is lost. A request takes one whole token. Without a whole token it is refused.

| Time | Tokens before | Answer | Tokens after |
|---|---|---|---|
| 0 s | 3 | accepted | 2 |
| 0 s | 2 | accepted | 1 |
| 0 s | 1 | accepted | 0 |
| 0 s | 0 | **refused** | 0 |
| 1.5 s | 1.5 | accepted | 0.5 |
| 1.5 s | 0.5 | **refused** | 0.5 |
| 4 s | $0.5 + 2.5 = 3$ | accepted | 2 |

Three requests at the same moment are fine. After that the client gets one per second.

**In symbols.** Let $r$ be the refill rate and $b$ the size of the bucket, the **burst**. After a pause of $\Delta t$ seconds ("delta t"):

```math
\text{tokens} \leftarrow \min(b,\ \text{tokens} + r \cdot \Delta t)
\qquad\qquad
\text{accepted in } t \text{ seconds} \le b + r\,t
```

"In any $t$ seconds at most $b + r t$ requests get through." For the API: in one second $20 + 100 = 120$, in ten seconds $20 + 1{,}000 = 1{,}020$.

![The level of the bucket over time, and the number of accepted requests below a straight line](images/token_bucket.svg)

**What to look at:** on the left, the level climbs by 1 per second and drops by 1 with each accepted request. On the right, a bucket with $r = 10$ and
$b = 5$. Even a client that sends as much as it can stays below the red line.

**Why it is true.** Follow the tokens during any $t$ seconds. At the beginning the bucket holds at most $b$. While you watch, at most $r t$ drop in.
Each accepted request takes one out, and the bucket never goes below 0. So at most $b + r t$ requests can be accepted. The limit can be reached: wait
until the bucket is full, then send as fast as you can. In the long run the burst does not matter, because $(b + r t) / t = r + b / t$ comes closer
and closer to $r$.

**What the limit buys.** Put the accepted requests in front of a server that needs at most $1 / \mu$ seconds for every request, with $\mu > r$. Then
never more than $b$ requests are inside. Look at any moment of a busy period that began $t$ seconds ago. At most $b + r t$ requests have arrived
since, and the server has done at least $\mu t$. So at most $b - (\mu - r) t \le b$ are left. With $b = 20$ and $\mu = 150$ per second every request is
done after at most $20 / 150 \approx 0.13$ s. This is a guarantee, not an average, and it needs no probability.

**Two relatives.**

- **GCRA** (*generic cell rate algorithm*) makes the same decisions but stores only one number: the time $F$ at which the bucket will be full again.
  (Other texts call it TAT, the theoretical arrival time.) One token needs $T = 1/r$ seconds to come back, so $(F - t) / T$ tokens are missing at time
  $t$. "There is a whole token left" becomes $\max(F, t) + T - t \le b T$, and an accepted request moves $F$ to $\max(F, t) + T$. In the example
  $T = 1$ s and $b T = 3$ s. After three requests at time 0, $F = 3$. The fourth would give $3 + 1 - 0 = 4$, more than 3: refused. At 1.5 s it is
  $3 + 1 - 1.5 = 2.5$, at most 3: accepted.
- **The leaky bucket** turns the picture around. Requests pour into the bucket and *leave* it at a constant rate $r$, like water through a hole. A
  burst is not let through but stretched: the output is perfectly even, and a request can wait up to $b / r$ seconds. Use a token bucket to *allow*
  bursts and a leaky bucket to *smooth* them.

**Careful.** *"60,000 tokens per minute means at most 60,000 in any minute."* If the bucket holds a full minute, $b = 60{,}000$, then
$60{,}000 + 60{,}000 = 120{,}000$ can pass in one minute. Counting per calendar minute has the same problem: 60,000 at the end of one minute and
60,000 at the start of the next. Always publish both numbers, $r$ and $b$.

**Your turn.** In no single second should more than 150 requests get through, and in the long run 100 per second. Which $r$ and $b$ do you choose? How
many requests can pass in one minute?

<details><summary>Answer</summary>

$r = 100$ per second, and $b + 100 \cdot 1 = 150$, so $b = 50$. In 60 seconds: $50 + 100 \cdot 60 = 6{,}050$.

</details>

**Where it is used.**
[reliability: seven algorithms and what each one promises](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms) ·
[rate limiter: GCRA in one Redis script](https://github.com/aman1117/system-design/blob/main/interviews/02-rate-limiter.md#61-which-algorithm-per-rule) ·
[LLM gateway: twice the limit in the first minute](https://github.com/aman1117/system-design/blob/main/interviews/39-llm-gateway.md#62-token-quotas-and-dollar-budgets) ·
[cluster scheduler: a token bucket for evictions](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#62-priorities-preemption-and-disruption-budgets)

---

## Order, priority and fairness

**The question.** After an outage thousands of old requests wait in line, and clients give up after a while. Should the server take the oldest request
first or the newest? And which of the two orders has the shorter average wait?

**Small example.** Four requests arrive at 0, 1, 2 and 3 s. Each needs 4 s.

| Wait of request | 1 | 2 | 3 | 4 | Sum | Average | Longest |
|---|---|---|---|---|---|---|---|
| oldest first (**FIFO**, first in, first out) | 0 s | 3 s | 6 s | 9 s | 18 s | 4.5 s | 9 s |
| newest first (**LIFO**, last in, first out) | 0 s | 11 s | 6 s | 1 s | 18 s | 4.5 s | 11 s |

The average is the same! But suppose that a client gives up after 2 s. Then "oldest first" serves only 1 request in time, "newest first" serves 2. In
a long overload this difference becomes huge: "oldest first" spends all its time on requests whose clients have already left.

**In symbols.** Three rules, for one server. Two classes of requests have the loads $\rho_1$ and $\rho_2$ (together $\rho$), the same mean service
time $S$ and the mean waits $W_1$ and $W_2$. $W_q$ and $R$ are the mean wait and the rest of the current job from
[Variability costs time](#variability-costs-time).

```math
\begin{aligned}
&\text{same average:} && W_q \text{ is the same for every order that ignores the size of the requests} \\
&\text{priority:} && \rho_1 W_1 + \rho_2 W_2 = \rho\, W_q, \qquad W_1 = \frac{\rho R}{1 - \rho_1} \text{ for the urgent class} \\
&\text{fair share:} && x_i = \min(d_i,\ \text{level}), \qquad \text{with the level at which all shares add up to the capacity}
\end{aligned}
```

"The order does not change the average. Priority only moves waiting from one class to another. A fair share $x_i$ is what you demand ($d_i$), but at
most a common level."

**Why it is true** that the order does not change the average. Imagine that the length of a request is decided only at the moment when it starts. If
the order ignores the lengths, this makes no difference. Now both orders can use the same list of lengths. Then the server starts and finishes at
exactly the same moments in both cases. Only the *names* of the requests are different. So the number inside is the same at every moment, $L$ is the
same, and by [Little's law](#littles-law) $W = L / \lambda$ is the same.

An order that looks at the sizes does change the average. Two jobs wait, one of 10 s and one of 1 s. The long one first: the waits are 0 and 10 s, on
average 5. The short one first: 0 and 1 s, on average 0.5.

![The distribution of the waits for two orders, and one freeze seen by two test programs](images/order.svg)

**What to look at:** on the left, both orders wait 4 service times on average at 80% load. But with "newest first" the unlucky 1% wait nearly three
times as long, and most of the others wait less. The right side is explained below.

**Priority.** A server is 80% busy with exponential requests of $S = 1$ s. Urgent requests make up 20% load, normal ones 60%. Without priority
everybody waits $\frac{0.8}{0.2} \cdot 1 = 4$ s. Now urgent requests go first, but a running request is not interrupted.

- An urgent request waits for the current job ($\rho R = 0.8$ s, because $R = S$ for exponential times) and for the urgent ones already in line
  ($\rho_1 W_1$, by the same argument as in [Variability costs time](#variability-costs-time)): $W_1 = 0.8 + 0.2 \cdot W_1$, so $W_1 = 1$ s.
- The waiting *work* is the number of waiting requests times $S$. For each class that is $\lambda_i W_i S = \rho_i W_i$ by Little's law. The total
  does not depend on the order, because the server works whenever somebody is there (the *conservation law*). So
  $0.2 \cdot 1 + 0.6 \cdot W_2 = 0.8 \cdot 4$, and $W_2 = 5$ s.

Urgent requests win 3 s, normal ones lose 1 s, and three times as many of them pay. (In general $W_2 = \frac{\rho R}{(1 - \rho_1)(1 - \rho)}$,
*Cobham's formula*, 1954.) When the total load comes close to 100%, the urgent requests hardly notice it, but the normal ones wait longer and longer.
That is **starvation**. The usual cure is **ageing**: the longer a request waits, the higher its priority becomes.

**Fair shares.** Three tenants share a capacity of 10 requests per second. A wants 2, B wants 3 and C wants 8. Equal parts would be 3.33 each. A needs
only 2, so 8 are left for B and C, 4 for each. B needs only 3, so C gets 5. The result is **2, 3, 5**. Think of three glasses that are filled at the
same speed; a full glass stops, and the others go on until the water is used up. This is called **max-min fairness**: nobody can get more without
taking it from somebody who has the same or less. Why? Whoever is not satisfied stands at the common level, and nobody has more than the level. With
weights $w_i$ the glasses are filled at different speeds. If all want more than they get, each gets the part $\frac{w_i}{\sum_j w_j}$ of the capacity.
If a machine cannot be split, weights work over time: the next turn goes to the tenant with the highest weight divided by its recent use.

![Water-filling for three tenants, with equal and with different weights](images/fair_shares.svg)

**What to look at:** on the left, A and B get all they want, and C gets the rest: the level is 5. On the right all three want more than their part,
and C has the weight 2, so it gets two of four parts.

**Who is counted? Closed loops hide the bad moments.** A server answers in 1 ms, but once it freezes for 1 s. You test it with 100 requests per second
for 10 s. A simple test program sends a request, waits for the answer, and only then sends the next. It meets the freeze with *one* request: 1 slow
answer among 901, so its p99 is 1 ms. Real users do not wait for each other. 100 requests arrive during the freeze and wait 1,000, 990, …, 10 ms. That
is 10% of all requests, and the p99 is 900 ms. Gil Tene calls this mistake **coordinated omission**: the tester stops asking exactly when the answers
are bad (right side of the picture above). Send on a schedule, and measure from the *planned* sending time.

**Giving up.** If clients leave the line after a while, the queue stays finite even above 100% load. At $\rho = 1.2$ the server can finish only
$1 / 1.2 \approx 0.83$, that is 83% of the requests, so at least 17% must give up, whatever the order is. (The model with random patience is called
*Erlang A*.)

**Your turn.** Four tenants want 1, 5, 9 and 9 requests per second. The capacity is 16. What is the max-min fair share of each?

<details><summary>Answer</summary>

Equal parts: 4 each. The first needs only 1, so 15 are left for three: 5 each. The second needs exactly 5. The other two get 5 each. The shares are 1,
5, 5, 5, and the level is 5.

</details>

**Where it is used.**
[messaging: newest first after an outage](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) ·
[reliability: a queue per tenant, served in turn](https://github.com/aman1117/system-design/blob/main/reliability/README.md#6-overload-congestion-collapse-load-shedding-admission-control-and-fair-queueing) ·
[estimation: load tests must be open-loop](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) ·
[cluster scheduler: fair shares of CPU and memory at once](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#63-quotas-and-fairness-admission-then-drf) ·
[content moderation: ageing, so that every report gets a decision](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#63-review-queues-virality-aware-priority-slas-and-wellbeing)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "At 80% load nobody waits, 20% is free." | Requests come irregularly. With M/M/1 the time inside is already 5 service times. | Waiting comes from irregularity. The spare time only clears the line. |
| "The CPU is at 20%, so there is capacity left." | The threads or connections can be 100% busy with waiting. | Calculate $\rho$ for every resource. |
| "10 connections are busy on average, so the pool needs 10." | That is 100% load, and the line never ends. | Average plus a margin: $a + 2\sqrt{a}$. |
| "A backlog of 6,000 at 110 per second is gone in 55 s." | 100 new ones arrive in every second. | Divide by the spare capacity, not by the full one. |
| "The mean service time tells me the mean wait." | One long job in a hundred can make everybody wait 26 times as long. | Look at the spread, too: $(1 + c_s^2) / 2$. |
| "Little's law needs random arrivals." | It only counts an area in two ways. | It needs averages that settle, nothing else. |
| "100 per second means at most 100 in any second." | The bucket may be full: $b + r$. | Publish both numbers. |
| "Newest first is unfair, so the average wait is longer." | The number inside is the same at every moment. | The order changes who waits, not how long on average. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* 300 requests arrive per second, and each spends 40 ms inside. One second brings $300 \cdot 0.04$ seconds of "being
inside". So on average … requests are inside.

<details><summary>Answer</summary>

$300 \cdot 0.04 = 12$ requests. That is Little's law.

</details>

**2.** *(Finish the last two steps.)* A consumer was down for 5 minutes. It can handle 20% more than what arrives. The backlog is 5 minutes of
traffic. In each minute after the restart it works off … minutes of old traffic. So it needs … minutes.

<details><summary>Answer</summary>

0.2 minutes of old traffic per minute, because the rest of its capacity goes to the new traffic. $5 / 0.2 = 25$ minutes.

</details>

**3.** The average time inside an M/M/1 server must not be longer than 3 service times. How busy may the server be?

<details><summary>Answer</summary>

$\frac{1}{1 - \rho} \le 3$ means $1 - \rho \ge \frac{1}{3}$, so $\rho \le \frac{2}{3}$: at most 67% busy.

</details>

**4.** A cache answers 90% of 10,000 reads per second. The others go to a database with 4 workers, and each query keeps a worker busy for 2 ms. How
busy is the database? After a bad deployment the cache answers only 80%. What happens?

<details><summary>Answer</summary>

Now 1,000 reads per second miss ([Percent and percentage points](../notation/README.md#percent-and-percentage-points)). $1{,}000 \cdot 0.002 = 2$ busy
workers of 4: 50%. At 80% hits the misses *double* to 2,000 per second, and 4 of 4 workers are busy: $\rho = 1$. The queue grows without limit. "Only
10 points less" in the hit ratio took the database from half busy to overloaded.

</details>

**5.** 90% of the requests take 1 ms, 10% take 11 ms. The arrivals are random and the server is 50% busy. How long is the mean wait? How long would it
be if every request took the same time?

<details><summary>Answer</summary>

You need the mean and the average square ([Variance](../expectation/README.md#variance)). The mean is $0.9 \cdot 1 + 0.1 \cdot 11 = 2$ ms. The average
square is $0.9 \cdot 1 + 0.1 \cdot 121 = 13$. The rest of the current job is $R = \frac{13}{2 \cdot 2} = 3.25$ ms, and
$W_q = \frac{0.5}{0.5} \cdot 3.25 = 3.25$ ms. With equal requests of 2 ms: $R = 1$ ms and $W_q = 1$ ms.

</details>

**6.** Ten servers are each 70% busy. One of them fails, and the others take over its traffic. How busy are they now? What happens to the average time
inside if each behaves like M/M/1?

<details><summary>Answer</summary>

The load of 7 busy servers is now shared by 9: $7 / 9 \approx 0.78$, so 78%. The time inside grows from $\frac{1}{0.3} = 3.3$ to
$\frac{1}{0.22} = 4.5$ service times. With one server fewer, everybody is 35% slower.

</details>

**7.** An API limits each client to 10 requests per second with a burst of 30. Behind it stands a service that handles the requests of this client one
after the other, 40 ms each. How long can it take at most until a request is done?

<details><summary>Answer</summary>

The service does $1 / 0.04 = 25$ requests per second, more than the 10 that keep coming. So never more than the burst, 30 requests, are inside, and
the last of them is done after $30 \cdot 0.04 = 1.2$ s.

</details>

**8.** A client repeats every failed request until it works. 60 new requests arrive per second, and the server can do 100 per second. Normally almost
nothing fails. During an incident half of all attempts fail. Is the server still stable?

<details><summary>Answer</summary>

Each request now needs $1 / (1 - 0.5) = 2$ attempts on average ("start again",
[Averages of averages](../expectation/README.md#averages-of-averages-total-expectation)). That is 120 attempts per second for a capacity of 100:
$\rho = 1.2$. The queue grows, more requests time out, and the incident feeds itself. See
[Retries and storms](../reliability/README.md#retries-and-storms).

</details>

**9.** A video service has 100 encoders at 90% load in one shared pool. Somebody suggests ten teams with 10 encoders each, "at the same load". Which
share of the videos has to wait before and after?

<details><summary>Answer</summary>

Before: $C(100, 90) \approx 0.22$, so 22%. After: $C(10, 9) \approx 0.67$, so 67%, and the mean wait is about 30 times as long (0.67 instead of 0.022
service times). `./run queueing/pool_size --rate 9 --ms 1000` shows the small pool.

</details>

**10.** Your load test uses 50 threads. Each sends a request, waits for the answer and sends the next one. The server answers in 100 ms. Which rate do
you test? What rate do you test when the server slows down to 1 s?

<details><summary>Answer</summary>

It is a closed loop: always 50 requests inside. $\lambda = L / W = 50 / 0.1 = 500$ per second. At 1 s it is only 50 per second. The test takes the
pressure away exactly when the server is in trouble. Real users would keep sending.

</details>

**11.** *(Explain it.)* A colleague says: "Little's law is only for Poisson arrivals." Answer in three sentences.

<details><summary>One possible answer</summary>

Draw one row for each request, as long as its stay. The area of this picture is the number of requests times their average stay, and it is also the
average number inside times the length of the observation, so both must be equal. Nothing in this argument asks how the requests arrived, in which
order they were served or whether chance played any role.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What does Little's law say, and why is it true?</summary>

The average number inside equals the arrival rate times the average time inside, $L = \lambda W$. Both sides, multiplied by the length of the
observation, count the same area: once second by second, once request by request. It needs no assumption about randomness, only a system whose
averages settle.

</details>

<details><summary>2. Requests time out, but the CPU is at 30%. What do you check?</summary>

The other resources. If requests wait for a slow dependency, all threads or connections can be busy while the CPU is idle. I calculate rate × holding
time for each pool and compare it with its size. The pool with the highest load is the bottleneck.

</details>

<details><summary>3. Why does latency explode when a server gets close to 100% busy?</summary>

Arrivals and service times are irregular, so lines form at any load. Only the spare time makes them shorter, and that is the share $1 - \rho$. In
M/M/1 the time inside is $S / (1 - \rho)$: 2 service times at 50%, 10 at 90%, 20 at 95%. Each time the spare share halves, the time doubles.

</details>

<details><summary>4. A queue consumer was down for 10 minutes. It can handle 25% more than what arrives. When has it recovered?</summary>

After $10 / 0.25 = 40$ more minutes, because only the spare capacity works off the backlog. If fresh messages matter more than old ones, I process the
newest first or drop what has expired.

</details>

<details><summary>5. How do you size a database connection pool?</summary>

First Little's law: transactions per second times the time each one holds a connection gives the average number of busy connections, say 10. Then a
margin for the bursts: about two to three times $\sqrt{10}$, so 17 to 20. Erlang C tells how many requests must wait: 3% with 17, under 1% with 19.
Then I check with a load test, because real holding times are not exponential.

</details>

<details><summary>6. One pool of 100 servers or ten pools of 10?</summary>

One pool needs fewer servers, because the swings of the load grow only with the square root of the size, and because no server is idle while somebody
waits elsewhere. Ten pools isolate: a slow or greedy tenant can only fill its own pool. So I pool similar work and separate work that could block the
rest.

</details>

<details><summary>7. Two services have the same mean service time and the same load. One waits five times as long. Why?</summary>

Its service times are more irregular. The mean wait contains the factor $(1 + c_s^2) / 2$: 0.5 if all requests are equal and 2.5 if the standard
deviation is twice the mean. A long job lasts longer and is also hit more often by arriving requests. The cure is to cut long jobs into pieces or give
them their own queue.

</details>

<details><summary>8. What does "100 per second, burst 50" promise?</summary>

In any interval of $t$ seconds at most $50 + 100 t$ requests pass. So up to 150 in one second, but 100 per second in the long run. A service behind it
that needs less than 10 ms for every request never has more than 50 of them inside.

</details>

<details><summary>9. Your load test reports a p99 of 5 ms, but users complain. What may be wrong with the test?</summary>

It may be a closed loop: each virtual user waits for its answer before it sends again. When the server stalls, the test stops sending, so the slow
moments are counted only once per user. I would send at a fixed rate and measure from the planned sending time.

</details>

## Resources

- [Queueing: an interactive study](https://encore.dev/blog/queueing) by Sam Rose: click requests into FIFO, LIFO and priority queues and watch what is
  lost.
- [Surprising economics of load-balanced systems](https://brooker.co.za/blog/2020/08/06/erlang.html) by Marc Brooker: a short, clear text on why
  bigger pools wait less.
- [How NOT to measure latency](https://www.youtube.com/watch?v=lJ8ydIuPFeU) by Gil Tene: the talk about coordinated omission.
- [Queueing Systems](https://iadan.win.tue.nl/queueing.pdf) by Ivo Adan and Jacques Resing: free lecture notes about most of the models on this page, for
  readers who want more mathematics.
- [Avoiding insurmountable queue backlogs](https://aws.amazon.com/builders-library/avoiding-insurmountable-queue-backlogs/) by David Yanacek (AWS):
  the lesson on backlogs in practice.
- Next in this repo: [Reliability](../reliability/README.md).
