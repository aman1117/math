# Processes that unfold in time

Requests arrive, copies in a cache expire, alerts go on and off, disks die and are repaired, a rumour runs through a cluster. In all these cases one
random event follows another, and you want to know what comes out in the long run. This module has one simple tool for each of them.

**After this module** you can say how many requests hit the database while a cached value is missing, calculate a hit ratio from an expiry time, stop
an alert from *flapping* (going on and off all the time), describe a system by its states and find out where it ends up, and explain why a service can
stay down after the cause is repaired.

**Before you start:** you need waiting without memory ([Exponential](../distributions/README.md#exponential-waiting-without-memory)), averages over
cases ([Averages of averages](../expectation/README.md#averages-of-averages-total-expectation)) and the rule that variances add up
([Adding random quantities](../expectation/README.md#adding-random-quantities)). Quick test: if "a machine that breaks once in 5 days on average gets
through a given day with probability $e^{-0.2} = 0.82$" and "a try that works with probability 1/4 needs 4 tries on average" make sense to you, you
are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [The Poisson process](#the-poisson-process) | A cached value expires. How many requests hit the database before it is back? |
| [The inspection paradox](#the-inspection-paradox) | The average chunk has 4.8 KB. Why does an average edit upload 7.5 KB? |
| [Cycles: renewal-reward](#cycles-renewal-reward) | A cache keeps each answer for 10 seconds. What share of the requests can it answer? |
| [Random walks](#random-walks) | The alert went on 40 times last night. Which number do you change? |
| [Markov chains](#markov-chains) | How long does a busy server remember how it started? |
| [Steady states and balance](#steady-states-and-balance) | 5 keys expire per second. How many dead keys stay in memory? |
| [Feedback, growth and epidemics](#feedback-growth-and-epidemics) | The cause is repaired. Why is the site still down? |

| File | What it shows |
|---|---|
| `timeline_visual.cpp` | **Step by step in your terminal:** random arrivals, chunks, a cache, a walk, an alert, a chain that forgets, a rumour, a tipping point. Press Enter for each step. |
| `flapping.cpp` | An alert that watches the length of a queue. Change the distance between "on" and "off" and count the alerts of a night. |
| `ttl_cache.cpp` | A cache with an expiry time. Change the traffic, the TTL and the number of locations, and compare with the formula. |
| `processes.hpp` | The formulas of this page as short functions, and the small simulators. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module stochastic`). |
| `stochastic_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom; each lesson uses the ones before it. Run `./run stochastic/timeline_visual` after the lesson on cycles, and
again at the end. Do the [mixed practice](#mixed-practice) on another day.

---

## The Poisson process

**The question.** A value in a cache is read 2,000 times per second by many users who know nothing of each other. It expires. Computing it again takes
0.2 s, and until it is back every read goes to the database. How many times does the database get the same query: once, about 40 times or about 400
times?

**Small example.** Take less traffic first: 0.3 requests per second. Cut the time into slots of one second. In each slot toss a coin that says "a
request comes" with probability 0.3, whatever happened before.

- In 10 seconds $10 \cdot 0.3 = 3$ requests come on average.
- No request in the next 2 seconds: the coin says "no" twice, $0.7 \cdot 0.7 = 0.49$.

This picture is still too coarse, because two requests can come within the same second. So take shorter slots with smaller chances:

| Length of a slot | Chance per slot | Requests in 10 s, on average | No request in 2 s |
|---|---|---|---|
| 1 s | 0.3 | $10 \cdot 0.3 = 3$ | $0.7^2 = 0.490$ |
| 0.1 s | 0.03 | $100 \cdot 0.03 = 3$ | $0.97^{20} = 0.544$ |
| 0.01 s | 0.003 | $1{,}000 \cdot 0.003 = 3$ | $0.997^{200} = 0.548$ |
| shorter and shorter | 0.3 × length | 3 | 0.549 |

The numbers settle. What you get in the end is called a **Poisson process**: *at every moment something comes with the same small chance, whatever
happened before.*

**In symbols.** Let $\lambda$ ("lambda") be the **rate**, the average number of arrivals per unit of time (0.3 per second). Let $N(t)$ be the number
of arrivals during a time $t$.

```math
\mathbb{E}[N(t)] = \lambda t \qquad\qquad P(\text{none in } t) = e^{-\lambda t} \qquad\qquad P(\text{at least one in } t) = 1 - e^{-\lambda t}
```

"On average, rate times time. None: e to the minus rate times time." For 2 seconds that is $0.3 \cdot 2 = 0.6$ requests on average, and
$e^{-0.6} = 0.549$.

Back to the question. The first read after the expiry finds nothing. During the next 0.2 s about $2{,}000 \cdot 0.2 = 400$ more reads come, and they
find nothing either. So the database gets about **401 equal queries**. For a key that is read once per second, a second query comes only with
probability $1 - e^{-0.2} = 0.18$.

**Three views of the same thing.** You will meet all of them:

- *The count* in a window of length $t$ has a [Poisson distribution](../distributions/README.md#poisson-counting-rare-events) with the mean
  $\lambda t$. So it is $\lambda t \pm \sqrt{\lambda t}$ (mean ± standard deviation), here $400 \pm 20$. Windows that do not overlap are independent.
- *The gaps* between arrivals are independent and [exponential](../distributions/README.md#exponential-waiting-without-memory) with the mean
  $1 / \lambda$. This is how programs make random traffic: `now += rng.expovariate(rate)`.
- *Darts.* If you only know that 400 reads came during the 0.2 s, their moments are like 400 darts thrown at that time. So on average a read still
  waits for half of it, 0.1 s.

**Merge and split.** Two rules make this process so useful:

- **Merge:** two independent streams with the rates $\lambda_A$ and $\lambda_B$ are together a Poisson process with the rate $\lambda_A + \lambda_B$.
  (Books call this *superposition*.) So if disks do not wear out and die at random moments, the first of $n$ healthy disks dies after $1/n$ of the life
  of a single disk, on average.
- **Split:** throw a die for each request to choose its server, so that server 1 gets it with probability $p$. Then server 1 sees a Poisson process
  with the rate $p \lambda$, and what one server sees is independent of what the others see. (To keep only a random part of the arrivals is called
  **thinning**.)

![Two rows of dots, one of them random, then streams that are merged and split, and the number of reads in 0.2 seconds](images/arrivals.svg)

**What to look at:** first the two rows at the top left. Which one is random? The upper one. It has crowds and holes. The lower one was made to look
"evenly random". Below them, two streams become one, and one stream becomes two. On the right, 20,000 simulated expiries: the database gets
$401 \pm 20$ equal queries.

**Why it is true.** Go back to the slots. Let a slot have the tiny length $\Delta$ ("delta"). Its chance is $\lambda \Delta$.

1. *The average.* There are $t / \Delta$ slots, and each one brings $\lambda \Delta$ arrivals on average. Averages add up: $\lambda t$. (This needs no
   independence. Rate times time is right for all traffic with a steady rate.)
2. *None.* All coins say "no": $(1 - \lambda \Delta)^{t / \Delta}$. For shorter and shorter slots this becomes $e^{-\lambda t}$
   ([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)).
3. *Count and gaps.* The count is the number of "yes" among very many coins with a small chance. That is exactly what the Poisson distribution
   describes. And a gap is longer than $t$ if none comes during $t$. This has the probability $e^{-\lambda t}$, so the gaps are exponential.
4. *Merge.* In one slot A comes with probability $\lambda_A \Delta$ and B with $\lambda_B \Delta$. Both in the same slot:
   $\lambda_A \lambda_B \Delta^2$. With one arrival per second each and $\Delta = 0.001$ s, that is one millionth, against two thousandths for "A or
   B". It disappears when the slots get shorter. So something comes with the chance $(\lambda_A + \lambda_B) \Delta$ in every slot, whatever happened
   before. That is the definition of a Poisson process.
5. *Split.* A request comes ($\lambda \Delta$) and the die says "server 1" ($p$): $p \lambda \Delta$ in every slot. Are the servers independent? They
   never get something in the same slot, and independent streams would do that with a chance of the size $\lambda^2 \Delta^2$. Over all $t / \Delta$
   slots this makes a difference of about $\lambda^2 t \Delta$, and it goes to 0 with $\Delta$.
6. *Darts.* All slots have the same chance. So every result with exactly 400 "yes" is equally likely, wherever they lie. The same is true for 400
   darts, because two darts in one slot get rarer and rarer when the slots get shorter.

**Where do Poisson processes come from?** Nobody tosses coins on a website. But take 1,000 users. Each of them sends one request every 1,000 s, as
regular as a clock, only with a random starting time. In a window of 2 s each user sends something with probability $2 / 1{,}000$, independently of
the others. Many tries with a small chance give a Poisson count, here with the mean 2. So the sum of many independent users looks like a Poisson
process, even if no single user does.

**A rate that changes.** Traffic has days and nights. Then the chance of a slot is $\lambda(t) \Delta$, and the average count is the area under the
rate curve ([Area and accumulation](../integrals/README.md#area-and-accumulation)): 8 hours with 10 orders per minute and 16 hours with 50 per minute
are $4{,}800 + 48{,}000 = 52{,}800$ orders. To simulate such traffic, draw it at the highest rate and keep each request with the probability "rate now
divided by highest rate". This is thinning again, with a probability that changes.

**Careful.** *"Random arrivals are spread evenly."* No. 39% of the gaps are shorter than half of the average gap, and 5% are more than three times as
long as the average. Take 3 errors per hour. 3 or 4 times a day the next error comes within one minute, and 3 or 4 times a day there is none for more
than an hour. Both are pure chance. The opposite mistake is just as common: *"traffic is always a Poisson process."* Not if the users react to the
same event: a goal in a match, the full hour, the end of an outage. Then the arrivals depend on each other, and the real crowds are much larger
([Independence and when it fails](../probability/README.md#independence-and-when-it-fails)).

**Your turn.** 1,500 cars per hour use a road, independently of each other. 5% of them have an app that reports their speed. (a) How many reports come
per minute? (b) How often does a whole minute pass without a report?

<details><summary>Answer</summary>

(a) The split rule: $0.05 \cdot 1{,}500 = 75$ per hour, that is 1.25 per minute. (b) $e^{-1.25} = 0.29$, so 29% of the minutes. One silent minute does
not mean that the road is empty.

</details>

**Where it is used.**
[caching: 401 copies of the same query](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) ·
[networking: a die with 100 sides splits the traffic between 100 locations](https://github.com/aman1117/system-design/blob/main/networking/README.md#12-cdns-edge-caching-cache-keys-ttls-invalidation-and-the-origin-shield) ·
[architecture: how often one region overwrites the other](https://github.com/aman1117/system-design/blob/main/architecture/README.md#11-multi-region-active-passive-active-active-and-data-residency) ·
[job scheduler: four kinds of jobs add up to 132,000 per second](https://github.com/aman1117/system-design/blob/main/interviews/19-job-scheduler.md#2-back-of-the-envelope-estimates) ·
[serving: a load test that sends requests like real users](https://github.com/aman1117/ml/blob/main/serving/README.md#10-load-testing-and-capacity-planning)

---

## The inspection paradox

**The question.** A backup tool cuts files into chunks. The average chunk has 4.8 KB. You change one byte somewhere, and the chunk that contains it
must be uploaded again. How many KB do you upload for one changed byte, on average: 4.8, less, or more?

**Small example.** A file of 16 KB has four chunks: 2, 2, 2 and 10 KB. The average chunk has $16 / 4 = 4$ KB. Now a random byte changes.

- 10 of the 16 KB lie in the large chunk. So with probability 10/16 you hit it and upload 10 KB.
- With probability 6/16 you hit a small chunk and upload 2 KB.
- On average: $\frac{10}{16} \cdot 10 + \frac{6}{16} \cdot 2 = 6.25 + 0.75 = 7$ KB.

Not 4 but **7**. There is only one large chunk, but it is hard to miss.

**In symbols.** Let $S$ be the size of a chunk, $\bar s$ ("s bar") its average over all chunks and $\sigma$ its standard deviation.

```math
\text{average seen from inside} = \frac{\mathbb{E}[S^2]}{\mathbb{E}[S]} = \bar s + \frac{\sigma^2}{\bar s}
```

"The average square divided by the average. That is the plain average plus the variance divided by the average." In the example the squares are 4, 4,
4 and 100, on average 28, and $28 / 4 = 7$. The variance is $28 - 4^2 = 12$, and $4 + 12 / 4 = 7$. This is called the **size-biased average**, and the
surprise has the name **inspection paradox**.

The chunks of the backup tool have $4.8 \pm 3.6$ KB (mean ± standard deviation). So one changed byte costs $4.8 + 3.6^2 / 4.8 = 7.5$ KB. Another tool
makes chunks that are more even, $4.5 \pm 1.4$ KB. There it costs 4.9 KB, a third less, although the average chunk is almost the same.

![Four chunks drawn as squares, and the gaps between random buses against the gap you land in](images/chunks.svg)

**What to look at:** on the left each chunk is a square, as high as it is wide. A random byte is a random point on the lower line, and it "sees" the
height above it. The orange line levels the squares out: 7 KB. On the right the same with time: long gaps are rare (blue), but you land in them more
often (orange).

**Why it is true.** Ask every byte: "How large is your chunk?" A chunk of $s$ bytes gives $s$ answers, and every answer is $s$. Together that is
$s \cdot s$. So all answers of the file add up to $2 \cdot 2 + 2 \cdot 2 + 2 \cdot 2 + 10 \cdot 10 = 112$, and there are 16 of them (count in KB):
$112 / 16 = 7$. In general this is $\sum s^2 / \sum s$. Divide both sums by the number of chunks, and you have $\mathbb{E}[S^2] / \mathbb{E}[S]$. The
second form follows because the average square is the variance plus the square of the mean ([Variance](../expectation/README.md#variance)).

The variance is never negative. So the view from inside is never smaller than the plain average, and it is equal only if all chunks have the same
size.

**Waiting for a bus: the same with time.** Now the chunks are the gaps between buses, and you are the random byte: you come to the stop at a random
moment. You land in long gaps more often. The gap around you lasts $\mathbb{E}[S^2] / \mathbb{E}[S]$ on average, and half of it, on average, is still
to come:

| A bus comes every 10 min on average | Average square | The gap you land in | Your wait |
|---|---|---|---|
| exactly every 10 min | 100 min² | 10 min | 5 min |
| at random moments (a Poisson process, σ = 10 min) | 200 min² | 20 min | **10 min** |
| nine gaps of 1 min, then one of 91 min | 829 min² | 83 min | 41 min |

The second row is "no memory" again: the next bus is 10 minutes away, whenever you come. By the same argument the last one left 10 minutes ago, and
$10 + 10 = 20$. For the same reason a request waits longer behind jobs of unequal length
([Variability costs time](../queueing/README.md#variability-costs-time)).

**More groups, seen from inside.**

| Groups | Plain average | Seen from inside |
|---|---|---|
| 30% of all meetings have 2 people; the average meeting has 5 | 30% of the *meetings* | $0.3 \cdot 2 / 5 = 0.12$: only 12% of the *people* |
| 80%, 10% and 10% of the open documents have 1, 2 and 3 editors, who all type equally much | 1.3 editors | an edit is seen by $(0.1 \cdot 2 \cdot 1 + 0.1 \cdot 3 \cdot 2) / 1.3 = 0.6$ *others*, not by 0.3 |
| one block of 4 MiB and 32 blocks of 128 KiB | 0.24 MiB | a random byte lies in a block of 2.1 MiB |

**Careful.** *"So the plain average is wrong."* No, the two averages answer different questions. Ask what you pay for. One index entry per block: use
the plain average, $8 \text{ MiB} / 0.24 \text{ MiB} = 33$ blocks. (With 2.1 MiB you would get 4 blocks, and that is nonsense.) A cost per byte, per
edit or per person: use the view from inside.

**Your turn.** 99% of the requests take 10 ms, and 1% take 1,000 ms. (a) How long does a request take on average? (b) At a random moment you list the
requests that are running. What share of them are slow ones?

<details><summary>Answer</summary>

(a) $0.99 \cdot 10 + 0.01 \cdot 1{,}000 = 19.9$ ms. (b) Of these 19.9 ms, 10 ms belong to slow requests: $10 / 19.9 = 50$ percent. A list of *running*
requests, queries or processes always shows too many long ones. It does not tell you what a typical request looks like.

</details>

**Where it is used.**
[blob storage: which chunk does an edit hit?](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#7-chunking-fixed-size-blocks-vs-content-defined-chunking) ·
[file sync: do not divide by the block size of a typical byte](https://github.com/aman1117/system-design/blob/main/interviews/11-file-sync.md#2-back-of-the-envelope-estimates) ·
[video conferencing: 30% of the meetings, 12% of the people](https://github.com/aman1117/system-design/blob/main/interviews/32-video-conferencing.md#61-media-topology-and-sfu-capacity) ·
[collaborative editor: 0.6 others see an edit](https://github.com/aman1117/system-design/blob/main/interviews/20-collaborative-editor.md#2-back-of-the-envelope-estimates)

---

## Cycles: renewal-reward

**The question.** A name server keeps every answer for 10 seconds. This time is called the *time to live*, or TTL. Users ask it for one name about
once per second, at random moments. What share of the requests can it answer from memory: 50%, 91% or 99%?

**Small example.** Take a TTL of 5 s and requests at the times 0, 1, 2, 4, 7, 9, 11 and 14 s.

| Time | What happens |
|---|---|
| 0 | not in memory: a **miss**. Fetch the answer and keep it until 5. |
| 1, 2, 4 | three **hits** |
| 7 | expired at 5: a miss. Keep the new copy until 12. |
| 9, 11 | two hits |
| 14 | a miss again, and so on |

From one miss to the next is one **cycle**. Here are two complete cycles of 7 s each, with 4 and 3 requests. 5 of these 7 requests are hits: 71%.

![Requests on a time line with the life of each copy, and the hit ratio against the number of requests per TTL](images/ttl_cycles.svg)

**What to look at:** on the left each green bar is the life of a copy. It begins with a miss (red) and answers all requests inside it. After its end
the cache waits for the next request. On the right the hit ratio: the dots are simulations with very different rates and TTLs, and all of them lie on
one curve. Only the number of requests per TTL counts.

**In symbols.** Let $\lambda$ be the rate of the requests (0.5 per second) and $T$ the TTL (5 s). While a copy is fresh, $\lambda T$ requests come on
average (2.5).

```math
\text{hit ratio} = \frac{\lambda T}{1 + \lambda T} \qquad\qquad \text{misses per second} = \frac{1}{T + 1 / \lambda} = \frac{\lambda}{1 + \lambda T}
```

"Hits per cycle, divided by requests per cycle": $2.5 / 3.5 = 0.71$. "One miss per cycle": one in 7 s. For the question, $\lambda T = 10$ and the hit
ratio is $10 / 11 = 91$ percent. The other 9% are the *miss ratio*. With a TTL of 100 s the cache would answer 99%.

Both formulas are cases of one rule. Something starts afresh again and again (a *renewal process*). Each cycle takes a time $C$ and brings a reward
$R$. (The "reward" is whatever you count: hits, seconds of downtime, dollars.) Then

```math
\text{long-run average per unit of time} = \frac{\mathbb{E}[R]}{\mathbb{E}[C]}
```

"What one cycle brings on average, divided by how long it takes on average." This is the **renewal-reward theorem**.

**Why it is true.**

1. *Watch many cycles.* After $n$ of them the rewards add up to about $n \cdot \mathbb{E}[R]$ and the times to about $n \cdot \mathbb{E}[C]$, because
   averages settle ([The law of large numbers](../averages_tails/README.md#the-law-of-large-numbers)). Divide, and $n$ cancels.
2. *The last cycle is cut off* when you stop watching. It is one of $n$, so its part of the result goes to 0.
3. *What it needs:* the cycles must be independent and of the same kind, with a finite average length and a finite average reward. The cache has this.
   After each miss there is a fresh copy, and the requests are a [Poisson process](#the-poisson-process), so the future does not know what came
   before.
4. *One cycle of the cache.* It starts with 1 miss. During the next $T$ seconds $\lambda T$ hits come on average. Then the copy is gone, and the next
   request comes after $1 / \lambda$ on average. (No memory: it does not matter when the last one came.) So a cycle has $1 + \lambda T$ requests in
   $T + 1 / \lambda$ seconds. For the hit ratio divide the hits per second by the requests per second: the time cancels.

**More caches, fewer hits.** Spread the requests of the question over 10 locations with a cache each. By the split rule each one gets 0.1 per second,
so $\lambda T = 1$ and the hit ratio falls from 91% to 50%. The *origin*, the server behind the caches, gets $10 \cdot 0.1 / 2 = 0.5$ requests per
second instead of 0.09. That is why large networks put one common cache, a *shield*, in front of the origin. Try
`./run stochastic/ttl_cache --places 10`.

**A cache that is full.** Many caches have no TTL but limited room. When they are full, they throw out the key that was not used for the longest time
(*least recently used*, **LRU**). How long does an unused key survive? Until enough other keys were asked for. **Che's approximation** pretends that
this takes the same time $T$ for every key. Measure the time in requests: during the time $T$, $T$ requests come on average, at random moments. Key
$i$ gets the share $p_i$ of them. It is in the cache if it was asked for at least once within the last $T$, and for
[random arrivals](#the-poisson-process) that has the probability $1 - e^{-p_i T}$. And $T$ is the time in which $K$ different keys are asked for,
where $K$ is the room of the cache:

```math
\sum_i \big(1 - e^{-p_i T}\big) = K \qquad\qquad \text{hit ratio} = \sum_i p_i \big(1 - e^{-p_i T}\big)
```

"Add up the chances of all keys to be there: that is the room of the cache. The hit ratio is the same chance, averaged over the requests." Example:
four keys get 40, 30, 20 and 10% of the requests, and there is room for two. Try $T = 3$: the four chances are 0.70, 0.59, 0.45 and 0.26, together
2.0. So $T = 3$ is right. The hit ratio is $0.4 \cdot 0.70 + 0.3 \cdot 0.59 + 0.2 \cdot 0.45 + 0.1 \cdot 0.26 = 0.57$. The exact value is 0.58. (Why
0.70 for the first key and not $1 - 0.6^3 = 0.78$? That would be the chance within *exactly* three requests. Here three come *on average*. For keys
with a small share there is almost no difference.)

![The chance of each of four keys to be asked for within the time T, their sum, and simulated LRU caches against the formula](images/lru.svg)

**What to look at:** on the left the green sum of the four curves reaches 2, the room of the cache, at $T = 3$. On the right 1,000 keys with
[Zipf](../distributions/README.md#zipf-pareto-and-the-8020-rule) popularity: the simulated caches (dots) lie on Che's curve. It is an approximation,
because in truth $T$ is a little different each time. In a large cache these differences almost cancel. (It also assumes that every request chooses
its key independently of the others, the *independent reference model*.)

Two special cases need no formula. If all $N$ keys are equally popular, the hit ratio is $K / N$, whatever the cache throws out, as long as it can't
see the future. And if a program reads $n$ keys in a loop, with $n > K$, then LRU always throws out the one of its keys that would be needed first,
and it never hits. Even a perfect cache gets at most $\frac{K - 1}{n - 1}$: to give a hit, a key must stay for the $n - 1$ steps between two of its
uses, and only $K - 1$ places are free for that, because one always holds the key in use. (A cache that may refuse to store a key can do a little
better: it keeps the same $K$ keys for ever and gets $K / n$.)

**A job that starts again.** One hour of work runs on a cheap machine that can be taken away at any moment, on average once per hour of work. Then all
is lost, and a restart takes 0.1 hours. How long does the job take?

- One hour without an interruption has the probability $e^{-1} = 0.37$. So the job needs $1 / e^{-1} = e = 2.72$ tries on average, and 1.72 of them
  are interrupted.
- Interruptions come once per hour of work. So 1.72 interruptions mean 1.72 hours of work, on average. (That is the theorem again: the cycle is the
  work for one finished job, and the reward is the number of interruptions.)
- With 1.72 restarts that makes $1.72 + 0.17 = 1.89$ hours.

In general it is $(e^{r w} - 1) \cdot (\frac{1}{r} + q)$ hours, for $w$ hours of work, $r$ interruptions per hour of work and $q$ hours per restart.
If you save the result every 15 minutes, and saving takes almost no time, you have four short jobs: $4 \cdot (e^{0.25} - 1) \cdot 1.1 = 1.25$ hours.

**Two more cycles.**

| System | The average, by cycles |
|---|---|
| a server runs for MTTF (*mean time to failure*) and is repaired for MTTR (*mean time to repair*), again and again (an *alternating renewal process*) | it is up for the share MTTF / (MTTF + MTTR) of the time ([Availability and nines](../reliability/README.md#availability-and-nines)) |
| a training job saves its state every $\tau$ ("tau") minutes, which takes $c$ minutes, and breaks once in $M$ minutes | it loses about the share $c / \tau + \tau / (2M)$: one save per $\tau$, and half an interval per break |

**Careful.** *"Average the hit ratios of the cycles."* They are 3/4 and 2/3, on average 0.708. The truth is $5 / 7 = 0.714$. Add up the hits, add up
the requests, and divide at the end. And the formula needs random arrivals: one request every 6 s, as regular as a clock, with a TTL of 5 s *never*
hits. The formula would say 45%.

**Your turn.** A photo is viewed 3 times a day, at random moments. (a) One cache keeps it for a day after each miss. What is the hit ratio? (b) The
same views are spread over 30 caches. And now?

<details><summary>Answer</summary>

(a) $\lambda T = 3$, so $3 / 4 = 75$ percent. (b) Each cache sees 0.1 views per day: $0.1 / 1.1 = 9$ percent. Old photos are almost never in the cache
near you.

</details>

**Where it is used.**
[networking: the hit ratio of a name server](https://github.com/aman1117/system-design/blob/main/networking/README.md#2-dns-names-caching-and-ttls) ·
[networking: 100 locations, with and without a shield](https://github.com/aman1117/system-design/blob/main/networking/README.md#12-cdns-edge-caching-cache-keys-ttls-invalidation-and-the-origin-shield) ·
[caching: Che's formula against real LRU](https://github.com/aman1117/system-design/blob/main/caching/README.md#7-sizing-working-sets-hit-ratio-curves-mattson-and-che) ·
[principal: is a machine worth its price if it can be taken away?](https://github.com/aman1117/system-design/blob/main/principal/README.md#21-exercises) ·
[training platform: how often to save](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#63-checkpointing-size-frequency-and-tiers)

---

## Random walks

**The question.** An alert goes on when more than 100 requests wait in a queue, and off when there are 100 or fewer again. All night the number goes
up by one or down by one, and the alert went on 40 times. A colleague wants to change one number: on at 110, off at 100 as before. How many of the 40
alerts would be left: 36, 20 or 4?

**Small example.** Count from the line, so 100 requests are 0. Let the alert go on at +3 and off at 0. The queue has just crossed the line and stands
at +1. From here it goes up or down with the same chance. Follow 1,000 such moments:

- 500 go down to 0. No alert.
- 500 go up to +2. From there 250 go on to +3: **alert**. The other 250 go back to +1.
- These 250 stand where they started. Again a quarter of them, 62.5, gets an alert and a quarter comes back to +1, and so on.

Alerts: $250 + 62.5 + 15.6 + \dots = \frac{250}{1 - 1/4} = 333$ ([Geometric sums](../sequences_sums/README.md#geometric-sums)). With a distance of 3
between "on" and "off", **one third** of the alerts is left. With a distance of 10 it is one tenth: **4 of 40**.

![The length of a queue during a night, with the alerts of both rules](images/alert.svg)

**What to look at:** the same night twice. The upper bar shows the alert with one limit: 40 times on, often for a moment only. The lower bar shows it
with two limits: 4 times on. It misses none of the long crowds.

**In symbols.** A **random walk** adds up random steps that are independent and of the same kind: $S_n = X_1 + X_2 + \dots + X_n$. The average step $d$
is its **drift**, and $\sigma$ is the standard deviation of one step. If the steps are +1 and −1 with equal chances, the walk is *fair*: $d = 0$ and
$\sigma = 1$.

```math
\begin{aligned}
&\text{where is it after } n \text{ steps?} && S_n \approx n d \pm \sqrt{n}\,\sigma \\
&\text{fair walk from } i \text{: does it reach } w \text{ before } 0 \text{?} && \text{with probability } i / w \\
&\text{fair walk from } i \text{: how long until it is at } w \text{ or at } 0 \text{?} && i \cdot (w - i) \text{ steps on average}
\end{aligned}
```

"The drift grows with $n$, the noise only with the root of $n$. From place $i$ the chance to reach $w$ first is $i$ divided by $w$." In the example
$i = 1$ and $w = 3$: probability 1/3, after 2 steps on average.

**Why it is true.**

*1. The spread.* Averages add up, and variances of independent steps add up
([Adding random quantities](../expectation/README.md#adding-random-quantities)): $n d$ and $n \sigma^2$. So a fair walk is about 10 away from its
start after 100 steps, and about 100 after 10,000 steps.

*2. Which end comes first?* Let $h_i$ be the probability to reach $w$ before 0, starting at $i$. Look only at the **first step**. It leads to $i + 1$
or to $i - 1$, each with probability 1/2, and from there the walk goes on as if it had started there:

$$h_i = \frac{1}{2} h_{i+1} + \frac{1}{2} h_{i-1}$$

So each $h_i$ lies exactly in the middle between its neighbours. Then all differences between neighbours are equal, and the values form a straight
line. It starts at $h_0 = 0$ and ends at $h_w = 1$, so $h_i = i / w$. To look at the first step only is called **first-step analysis**. You will need
it again. (In books this problem is called the *gambler's ruin*.)

*3. How long?* Let $t_i$ be the average number of steps until the end. (This is called a *hitting time*.) One step is always made, and then you stand
at a neighbour: $t_i = 1 + \frac{1}{2} t_{i+1} + \frac{1}{2} t_{i-1}$, with $t_0 = t_w = 0$. Test $t_i = i (w - i)$. The average of the two neighbours
is $\frac{1}{2} (i + 1)(w - i - 1) + \frac{1}{2} (i - 1)(w - i + 1) = i (w - i) - 1$. Add 1, and it fits. (Can there be a second solution? The average
is finite: $w$ steps up in a row always end the walk, and in every $w$ steps this has a chance of $1/2^w$, so on average the end comes after at most
$w \cdot 2^w$ steps. And the difference of two finite solutions would be a straight line, as in step 2, with 0 at both ends. So it is 0 everywhere.)

*4. With a drift.* Up with probability $p$, down with $q = 1 - p$: $h_i = p h_{i+1} + q h_{i-1}$. Write the left side as $p h_i + q h_i$ and sort:
$p (h_{i+1} - h_i) = q (h_i - h_{i-1})$. So each difference is $r = q / p$ times the one before it, and $h_i$ is the sum of the first $i$ differences:
a geometric sum. All $w$ of them together must give $h_w = 1$. So $h_i = \frac{r^i - 1}{r^w - 1}$. (Without a drift, $r = 1$, this would be 0/0. Then
all differences are equal, and step 2 has the answer.) The queue of a server at 80% load goes down more often than up: $r = 1 / 0.8 = 1.25$. From +1 it
reaches +10 before 0 with probability $0.25 / (1.25^{10} - 1) = 0.03$. So two limits help even more than in the fair case.

**Two limits for every switch.** Different limits for "on" and "off" are called **hysteresis**. The same cure helps wherever something changes its
state at a limit: a circuit breaker, or a user with a million followers whose posts are handled differently (switch at 1,000,000, switch back at
800,000). `./run stochastic/flapping --distance 5` lets you play with it.

![Eight fair walks with a band of plus and minus the square root of n, and three walks with a small drift](images/walks.svg)

**What to look at:** on the left, none of these walks has a drift, but some of them look like a clear trend. The band is $\pm \sqrt{n}$ (dark) and
$\pm 2 \sqrt{n}$ (light). On the right, each step has a small drift of +0.1. At first you can't see it. After 100 steps it is as large as the noise,
and later it wins.

**Far is slow.** From the middle of a band of $\pm k$ a fair walk needs $k \cdot k$ steps on average to leave it: 100 steps for ±10, 10,000 steps for
±100. That is the root rule read backwards.

**Drift or noise?** The drift moves the walk by $n d$ and the noise by about $\sqrt{n} \sigma$. They are equal after $n = (\sigma / d)^2$ steps. A
consumer with a long backlog gets 1 message per minute more than it can do, and the arrivals vary by ±30 per minute. Only after about $30^2 = 900$
minutes, 15 hours, is the growth as large as the noise. After a week the backlog has grown by $10{,}080 \pm 3{,}012$ messages.

**Does a fair walk come back to 0?** From +1 it reaches a far limit $w$ first only with probability $1 / w$. Let $w$ grow, and this goes to 0. So it
comes back for sure. But the average time $1 \cdot (w - 1)$ grows without limit. The number of requests at a server is such a walk, with a wall at 0.
Below 100% load the drift pulls it down to the wall. Above 100% it runs away. At exactly 100% it comes back for sure, but after an infinite time on
average, so the queue has no normal length ([Load, service time and utilisation](../queueing/README.md#load-service-time-and-utilisation)).

**Careful.** *"The curve has been climbing for days, so something drives it."* Look at the left picture again. A sum of pure noise wanders away and
looks like a trend. Compare the distance with $2 \sqrt{n} \sigma$ before you believe in a drift. For the same reason a limit for a *running total*
must grow with $\sqrt{n}$, if noise alone should seldom cross it. (And if you look every day, noise crosses even such a limit sooner or later:
[Peeking](../inference/README.md#peeking).)

**Your turn.** A value goes up or down by 1 every second, with equal chances. An alert goes on when it is 30 away from normal. (a) How long does it
take on average until the first false alert? (b) You want four times as long. How wide must the band be?

<details><summary>Answer</summary>

(a) $30 \cdot 30 = 900$ s, a quarter of an hour. (b) ±60, because $60 \cdot 60 = 3{,}600$ s. Twice the distance takes four times as long.

</details>

**Where it is used.**
[observability: "the alert fired and resolved five times in an hour"](https://github.com/aman1117/system-design/blob/main/observability/README.md#19-practical-tips-debugging-and-common-interview-mistakes) ·
[news feed: an account that must not flap at 999,999 followers](https://github.com/aman1117/system-design/blob/main/interviews/05-news-feed.md#61-fan-out-on-write-on-read-or-hybrid-and-where-exactly-the-line-is) ·
[observability: the running total of an experiment without any effect](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[probabilistic: an insert pushes others from bucket to bucket until one finds room](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#5-cuckoo-filters-and-the-rest-of-the-filter-family) ·
[estimation: how long until all copies are lost, one first step at a time](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss)

---

## Markov chains

**The question.** You start a load test with an empty server. The queue needs some time to reach its normal length. At 50% load it is 90% there after
about 10 service times (10 times the average time of one request). How long does it take at 90% load: 20 service times, 50 or almost 300?

**Small example.** First something simpler. A server is *fast* or *slow* (it cleans up its memory, or a neighbour uses the CPU). In each second

- a fast server becomes slow with probability 0.1,
- a slow server becomes fast with probability 0.3.

Follow 1,000 servers that are all fast. After one second $0.9 \cdot 1{,}000 = 900$ of them are fast. After two seconds 90% of these 900 are still
fast, and 30% of the 100 slow ones are fast again: $810 + 30 = 840$.

| Second | 0 | 1 | 2 | 3 | 4 | … | later |
|---|---|---|---|---|---|---|---|
| fast servers, if all start fast | 1,000 | 900 | 840 | 804 | 782 | … | 750 |
| fast servers, if all start slow | 0 | 300 | 480 | 588 | 653 | … | 750 |

Both rows go to 750. In the first row the distances from 750 are 250, 150, 90, 54 and 32: each is **0.6 times** the one before. In the second row,
too. The servers *forget* how they started.

**In symbols.** A **Markov chain** has a list of states and a table of chances (a [state machine](../graphs/README.md#state-machines) in which chance
chooses the arrow). $P_{ij}$ is the chance that the next state is $j$ if the present state is $i$:

| from ↓ to → | fast | slow |
|---|---|---|
| **fast** | 0.9 | 0.1 |
| **slow** | 0.3 | 0.7 |

The **Markov property** says: *the next state depends only on the present state*, not on how you came there. If $x_i$ is the share of the servers in
state $i$ now, then one step later

```math
x'_j = \sum_i x_i P_{ij} \qquad\qquad \text{two states: distance after } n \text{ steps} = (1 - a - b)^n \cdot \text{distance at the start}
```

"The new share of j (read *x prime j*): add up what comes from every state." Here $a = 0.1$ and $b = 0.3$ are the two chances to change, and
$1 - a - b = 0.6$. (The first formula is a row of numbers times a table: [Matrix multiplication](../matrices/README.md#matrix-multiplication). For $n$
steps multiply $n$ times: [Powers of a matrix](../eigen_svd/README.md#powers-of-a-matrix-and-power-iteration). That lesson turns the table on its
side: there the chances of one state stand in a *column*.)

![Two states with arrows, fast servers from two starts, and the average queue of a server that starts empty](images/forget.svg)

**What to look at:** in the middle both lines go to 750, and the start is forgotten after about 10 seconds. On the right the same for a queue that
starts empty. At 50% load it reaches 90% of its normal length after 10 service times, at 90% load after 275.

**Why it is true.** Let $x$ be the share of fast servers. One step later it is $0.9 x + 0.3 (1 - x) = 0.3 + 0.6 x$. The value 0.75 stays where it is,
because $0.3 + 0.6 \cdot 0.75 = 0.75$. Subtract this line: the new distance is $0.6 \cdot (x - 0.75)$. So each step multiplies the distance by 0.6
([Recurrences and fixed points](../sequences_sums/README.md#recurrences-and-fixed-points)). With letters, $(1 - a) x + b (1 - x) = b + (1 - a - b) x$.
The value that stays is $\frac{b}{a + b}$, and the factor is $1 - a - b$.

**How long does it remember?** The time $1 / (a + b)$ is called the **relaxation time**, here 2.5 seconds. After a few relaxation times the start does
not matter any more. A server with a queue is a Markov chain, too: its state is the number of requests inside. (This needs random arrivals and service
times without memory, as in [M/M/1](../queueing/README.md#why-waiting-explodes-near-full-load).) At the load $\rho$ ("rho") its relaxation time is

```math
\frac{1}{(1 - \sqrt{\rho})^2} \text{ service times}
```

That is 12 service times at 50% load and 380 at 90%. (An empty queue comes closer much faster at first, so it is 90% there after 275 already. The
relaxation time is the pace of the last part.) We do not prove this one, because the table has no end and needs more mathematics.
(`stochastic_check.cpp` calculates it from a table with 4,000 rows and finds the same numbers.) So near full load a queue is not only long. It also
remembers 33 times as long as at 50%: how the test started, and every burst.

**What this means for measurements.**

- *Throw the beginning away*, until the start is forgotten. Experiments that switch between two algorithms every hour throw away the first minutes of
  every hour.
- *Neighbours are alike.* Each step keeps the share $r = 1 - a - b$ of the distance from the average. So the state now and the state $k$ steps later
  have the correlation $r^k$: 0.6, 0.36, 0.22 and so on. This is called **autocorrelation**. So measurements in a row repeat each other. In the
  variance of their sum every pair counts with its [covariance](../expectation/README.md#covariance-and-correlation), and for a long row this
  multiplies the variance by $1 + 2 (r + r^2 + r^3 + \dots) = \frac{1 + r}{1 - r}$, here by 4. A row of 1,000 measurements is worth only 250
  independent ones.

**Put the past into the state.** An alert goes on after three failed checks *in a row*. The last check alone does not decide. Is this still a Markov
chain? Yes, if you choose the state well: "how many failures in a row", 0, 1, 2 or 3. Say that each check fails by chance with probability 5%,
independently of the others, and let $E_k$ be the average number of checks until there are $k$ failures in a row. First you need $k - 1$ in a row.
Then one more check. If it is good (95%), you start again:

$$E_k = E_{k-1} + 1 + 0.95 \cdot E_k \quad \Rightarrow \quad E_k = \frac{E_{k-1} + 1}{0.05}$$

This gives 20, 420 and 8,420 checks. With one check per minute you get a false alert every 20 minutes, every 7 hours, or every 6 days.

**Rates instead of chances.** Disks do not die in steps of one second. In a **continuous-time Markov chain** the table holds *rates*. Each arrow is a
clock without memory, and the first clock that rings decides. By the merge rule you stay for 1 / (sum of the rates) on average, and then you take an
arrow with the probability (its rate) / (sum of the rates) ([Exponential](../distributions/README.md#exponential-waiting-without-memory), "Who is
first?"). For a file with three copies, where each disk dies at the rate $\lambda$ and each lost copy is repaired at the rate $\mu$ ("mew"):

| Copies lost | One more disk dies | One copy is repaired |
|---|---|---|
| 0 | $3 \lambda$ | |
| 1 | $2 \lambda$ | $\mu$ |
| 2 | $\lambda$ | $2 \mu$ |
| 3 | the file is gone. No arrow leads out of this state. It is called **absorbing**. | |

What happens next depends only on how many copies are lost *now*. Let $\tau_k$ ("tau") be the average time from $k$ lost copies to $k + 1$ for the
first time. Of $n$ copies $n - k$ are still alive. So the file spends $\frac{1}{(n - k)\lambda}$ with $k$ lost copies, on average, until one more disk
dies. During this time repairs come at the rate $k \mu$, and each of them adds one more climb from $k - 1$ to $k$:

```math
\tau_k = \frac{1}{(n - k)\lambda} + \frac{k \mu}{(n - k)\lambda} \cdot \tau_{k-1}
```

"The time until the next disk dies, plus one climb for every repair that comes before." If a disk lives for 5 days and a repair takes 1 day, then
$1.7 + 6.7 + 71.7 = 80$ days pass until all three copies are lost.
[Durability: failure against repair](../reliability/README.md#durability-failure-against-repair) does this step by step for real disks, and says when
not to believe the result.

**States that you can't see.** A phone sends noisy positions. Which road is the car on? The road is the hidden state. Say that a signal names the
right one of two roads in 60% of the cases, and that a car stays on its road from one signal to the next in 90%. The signals say: motorway, side road,
motorway. Compare two stories. (Both start on the motorway, so the chance of the start is the same and can be left out.)

- The car was always on the motorway, and the second signal was wrong: $0.6 \cdot 0.9 \cdot 0.4 \cdot 0.9 \cdot 0.6 = 0.117$.
- It left the motorway and came back, and all signals were right: $0.6 \cdot 0.1 \cdot 0.6 \cdot 0.1 \cdot 0.6 = 0.002$.

The first story is 54 times as likely. This is a **hidden Markov model**: choose the most likely row of states, not the best state for each signal
alone. (You don't have to try all rows: [Remember instead of recompute](../complexity/README.md#remember-instead-of-recompute).)

**Careful.** *"A Markov chain has no memory, so today says nothing about tomorrow."* Today says a lot: a server that is slow now is slow in the next
second with 70%, a fast one with 10%. Only *yesterday* says nothing more, once you know today.

**Your turn.** A connection is good or bad. In each minute a good one becomes bad with probability 0.05, and a bad one becomes good with probability
0.2. It is bad now. (a) How likely is it good in two minutes? (b) How likely is it good at some moment far in the future? (c) By which factor does the
distance between the two shrink per minute?

<details><summary>Answer</summary>

(a) After one minute it is good with probability 0.2. After two: $0.2 \cdot 0.95 + 0.8 \cdot 0.2 = 0.35$. (b) $\frac{b}{a + b} = 0.2 / 0.25 = 0.8$.
(c) $1 - 0.05 - 0.2 = 0.75$. Check: the distances are 0.8, 0.6 and 0.45.

</details>

**Where it is used.**
[blob storage: a stripe that loses shards and gets them back](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[estimation: why a load test at 90% must run so long](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick) ·
[experimentation: the first minutes of every time window are thrown away](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#65-guardrails-auto-stop-and-interference) ·
[maps: which road was the phone really on?](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#63-eta-from-live-probe-data)

---

## Steady states and balance

**The question.** Nothing happens in memory when a key expires. A store like Redis has to look for such dead keys. In our simple version it looks at
200 random keys per second and deletes the dead ones among them. There are always 5,000 keys in memory (new ones keep coming), and 5 more of them die
in every second. How many dead keys are in memory in the long run: about 5, about 125, or more and more?

**Small example.** Suppose that $S$ of the 5,000 keys are dead. Each look finds a dead key with probability $S / 5{,}000$. So 200 looks delete
$200 \cdot S / 5{,}000 = 0.04 \cdot S$ keys per second.

| Dead keys now | New dead keys per second | Deleted per second | So the number |
|---|---|---|---|
| 0 | 5 | 0 | grows by 5 |
| 50 | 5 | 2 | grows by 3 |
| **125** | **5** | **5** | **stays** |
| 500 | 5 | 20 | falls by 15 |

Wherever it starts, the number moves towards **125** and stays there. That is 2.5% of all keys. Keys still die and are deleted in every second, but
the number does not change any more. This is called a **steady state** or an *equilibrium*.

![Inflow and outflow of dead keys against their number, and the number over time from two starts](images/balance.svg)

**What to look at:** on the left, the inflow is the same at every level, and the outflow grows with the level. Below 125 more comes in than goes out,
above it is the other way round. So both arrows point to the crossing. On the right a simulation from two starts (dashed: the average you expect).

**In symbols.** In a steady state **flow in = flow out**. For the dead keys: $5 = 0.04 \cdot S$, so $S = 5 / 0.04 = 125$. For a Markov chain let
$\pi_j$ ("pi") be the share of the time that it spends in state $j$. The flow from $i$ to $j$ is $\pi_i P_{ij}$, "how often it is in $i$, times the
chance to go to $j$".

```math
\begin{aligned}
&\text{every state } j \text{:} && \textstyle\sum_i \pi_i P_{ij} = \pi_j \\
&\text{every cut:} && \text{flow from the left side to the right side} = \text{flow back} \\
&\text{together:} && \textstyle\sum_j \pi_j = 1
\end{aligned}
```

"One more step changes no share. The two flows across a cut are equal. All shares together are 1." A *cut* is any line that divides the states into
two sides. The shares $\pi_j$ are called the **stationary distribution**, and a system that has reached them is called *stationary*: its chances do
not change with time any more. The server of the [last lesson](#markov-chains) has two states and only one cut:
$\pi_{\text{fast}} \cdot 0.1 = \pi_{\text{slow}} \cdot 0.3$, and $\pi_{\text{fast}} + \pi_{\text{slow}} = 1$. That gives 0.75 and 0.25. Of 1,000
servers 75 become slow in every second, and 75 become fast.

**Why it is true.**

*1. The flows across a cut are equal.* Watch one server for a long time. When it has gone from the left side to the right, it must come back before it
can go again. So the two numbers of crossings differ by at most 1. Divide them by the time, and the difference disappears. (Put the line around a
single state $j$: what comes in is what goes out. Add what stays, $\pi_j P_{jj}$, on both sides, and you have the first formula.)

*2. The shares exist, and the start does not matter.* Choose one state, say "slow". Whenever the chain comes there, everything begins again, because
the future depends only on this state. So the visits to "slow" cut the time into [cycles](#cycles-renewal-reward), and

$$\pi_j = \frac{\text{average time in state } j \text{ per cycle}}{\text{average length of a cycle}}$$

The first piece of time, before the first visit, does not count in the long run. This needs cycles with a finite average length. If there are only $N$
states, and you can get from every state to every other one, that is certain: from everywhere a way of at most $N$ steps leads to "slow", with some
probability $c > 0$. So on average it takes at most $N / c$ steps. With infinitely many states it can fail. The queue of a server at 100% load or more
has no steady state.

*3. Not only the share of the time settles.* The chance to be in state $j$ at a late moment settles at the same number $\pi_j$, wherever the chain has
started. You will see why below, with the surfer. (There is one exception: chains with a fixed rhythm, called *periodic*. One that jumps strictly to
and fro between A and B spends half of its time in each, but after an even number of steps it is always where it started.)

**Up and down by one.** If the states are numbers and each step leads one up or one down, every line between $n$ and $n + 1$ is a cut. So neighbours
balance, $\pi_n \cdot (\text{rate up from } n) = \pi_{n+1} \cdot (\text{rate down from } n + 1)$, and each share follows from the one before it. Such
a chain is called a **birth-death process**, and the equation between two states is called **detailed balance**. This is how you get
[the length of a queue](../queueing/README.md#why-waiting-explodes-near-full-load). Another example: two machines each break once in 10 days on
average, and a repair takes 1 day on average. Both can be repaired at the same time. Give "none broken" the weight 1. "One broken" gets
$\frac{2 \cdot 0.1}{1} = 0.2$, and "both broken" gets $0.2 \cdot \frac{0.1}{2} = 0.01$. Divide by the sum 1.21: 82.6%, 16.5% and 0.8%.

**A surfer who clicks at random.** Which web page is important? Let a surfer click on random links for ever. With probability 0.85 he follows a random
link of the page, and with probability 0.15 he jumps to any page. His share of the time on a page is its **PageRank**. With $N$ pages that all have
links, $d = 0.85$ and $k_i$ links on page $i$:

```math
\pi_j = \frac{1 - d}{N} + d \sum_{i \to j} \frac{\pi_i}{k_i}
```

"A page gets a small gift, and from each page that links to it an equal part of that page's share." For A in the picture:
$0.15 / 4 + 0.85 \cdot 0.39 = 0.37$.

![Four pages with links, sized by their share of the time, and the chance to be on page C after more and more clicks, from three starts](images/surfer.svg)

**What to look at:** three pages link to C, so it is on top. But A has only *one* incoming link and is almost as strong. That link comes from C, and C
has no other link, so A gets everything that C can give. On the right three surfers with different starts: after 12 clicks nobody can tell where they
began.

*Why is the start forgotten?* Let two surfers start on different pages and use the same dice. With probability 0.15 per click both of them jump, and
to the same page. From then on they stay together for ever. After $n$ clicks they are still apart with a probability of at most $0.85^n$: 4% after 20
clicks, 0.03% after 50. So their chances to be on any page differ by no more than that. (In the picture it goes even faster.) If one of the two
started in the steady state, the other one is practically in it, too. (This trick is called **coupling**. In a chain without such jumps, let the two
walk independently until they meet. So it proves claim 3 for all connected chains with finitely many states, except the periodic ones.)

A **random walk on a graph** whose links go both ways is even simpler. The walker always steps to a random neighbour. If all nodes are connected, his
share of the time at a node is proportional to its number of neighbours. Check it with flows. A node with $g$ neighbours has the weight $g$ and sends
$g \cdot \frac{1}{g} = 1$ over each of its links. So each link carries the same flow in both directions, and everything balances.
[Recommendation systems](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#61-candidate-generation-two-tower--ann-collaborative-filtering-and-heuristics)
start many short walks at the items that a user likes, and count which other items the walks visit most often.

**Stable or not?** A balance alone is not enough. When there are too many dead keys, more of them are deleted, and the number falls back. This balance
is **stable**, like a ball in a bowl. If too many would make the inflow grow faster than the outflow, then a small push would grow and grow. Such a
balance is **unstable**, like a ball on top of a hill. You never see a system rest there, but it is the border between two stable places. The next
lesson is about such borders.

**More balances.**

| What | Flow in | Flow out | So |
|---|---|---|---|
| tokens that allow retries | 0.1 for each success | 1 for each failure | in the long run at most one retry per ten successes |
| keys in a cache with a TTL of 60 s | 2,000 new keys per second | all keys, once per 60 s | 120,000 keys ([Little's law](../queueing/README.md#littles-law)) |

**Careful.** *"In a steady state every pair of states is in balance."* Not in general. Let everybody go round in a ring, A → B → C → A, and never
back. All shares stay at 1/3, but nothing flows from B to A. Only the *whole* flow into a state equals the whole flow out of it. Pairs balance if the
states form a line.

**Your turn.** In every hour 2% of the healthy servers of a fleet break, and 38% of the broken ones are repaired. (a) What share is broken in the long
run? (b) Of 1,000 servers, how many break and how many are repaired per hour then?

<details><summary>Answer</summary>

(a) $0.02 \cdot h = 0.38 \cdot b$ and $h + b = 1$. So $b = 0.02 / (0.02 + 0.38) = 0.05$: 5%. (b) 950 are healthy, and $0.02 \cdot 950 = 19$ of them
break. 50 are broken, and $0.38 \cdot 50 = 19$ are repaired.

</details>

**Where it is used.**
[caching: 2.5% of the keys are dead](https://github.com/aman1117/system-design/blob/main/caching/README.md#what-a-ttl-costs-lazy-and-active-expiry-redis) ·
[search and geo: PageRank](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#161-google-1998-barrels-hit-lists-and-pagerank) ·
[estimation: the number of requests moves up and down by one](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick) ·
[api design: ten successes pay for one retry](https://github.com/aman1117/system-design/blob/main/api_design/README.md#121-grpc-contract-semantics-deadlines-status-codes-retries-and-flow-control) ·
[object storage: failures push up, repairs pull down](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#14-follow-up-questions)

---

## Feedback, growth and epidemics

**The question.** On 23 September 2010 Facebook was down for about 2.5 hours. A configuration value was wrong. Every client that saw it asked a
database for a better one, and the database was flooded. Then the value was corrected, but the flood went on. In the end they
[had to turn the site off](https://engineering.fb.com/2010/09/23/uncategorized/more-details-on-today-s-outage/). What kept the flood alive when its
cause was gone?

**Small example.** The database was overloaded, so queries failed. A client that got an error deleted its copy of the value and asked again. Say that
1,000 queries fail now, and that each failed query leads to $g$ new failed queries.

| Round | 0 | 1 | 2 | 3 | … | Together |
|---|---|---|---|---|---|---|
| $g = 0.5$: half of the new queries work | 1,000 | 500 | 250 | 125 | … | 2,000 |
| $g = 1$: all new queries fail | 1,000 | 1,000 | 1,000 | 1,000 | … | no end |
| $g = 2$: each error makes two new ones | 1,000 | 2,000 | 4,000 | 8,000 | … | no end, and faster and faster |

With $g = 0.5$ the trouble is over after a few rounds. With $g = 1$ it goes on for ever, although nothing new comes from outside. The cause only
starts the flood. The number $g$ decides whether it ends.

**In symbols.** $g$ is the **gain** of the loop: how much one event causes one round later. A loop in which more leads to still more is called
**positive feedback**. ("Positive" means that it strengthens itself, not that it is good.) Let $x_t$ be the number in round $t$, so $x_0 = 1{,}000$:

```math
x_{t+1} = g\,x_t \qquad\qquad \text{all rounds together} = \frac{x_0}{1 - g} \quad \text{if } g < 1
```

"Each round is $g$ times the round before. All together: the first round divided by one minus the gain."

Nothing grows for ever. If there are only $n$ members to reach, the growth slows down when most of them are reached. Let one member have a piece of
news, and let everybody who has it tell $\beta$ ("beta") random members per second. Leave chance out for a moment. Then after $t$ seconds

```math
i(t) = \frac{n}{1 + (n - 1)\, e^{-\beta t}}
```

members have it: "all members, divided by one plus a part that shrinks exponentially". With $n = 1{,}000$ and $\beta = 1$ that is 129 members after 5
s, 523 after 7 s and 957 after 10 s. This S-shaped curve is called **logistic growth**: at first almost exponential, at the end flat. Epidemics grow
like this, too. (With real dice the first few calls come earlier or later. That moves the whole curve by about a second to the left or to the right.
Once 50 members know the news, chance hardly matters any more.)

**Why it is true.** *The sum* is a [geometric sum](../sequences_sums/README.md#geometric-sums): $x_0 (1 + g + g^2 + \dots)$.

*The S-curve.* $i$ members know the news and $u = n - i$ do not. Only the share $u / n$ of the calls reaches somebody new. So per second $i$ *grows*
by the fraction $\beta u / n$ of itself, and $u$ *shrinks* by the fraction $\beta i / n$ of itself. Now look at the ratio $i / u$, the **odds**. In a
short moment the top grows by one small fraction and the bottom shrinks by another, so the ratio grows by the sum of both:
$\beta u / n + \beta i / n = \beta$. A constant! So the odds grow purely exponentially, from $1 / (n - 1)$ at the start to $e^{\beta t} / (n - 1)$.
Turn the odds back into a number, $i = n \cdot \frac{\text{odds}}{1 + \text{odds}}$, and you have the formula. (It is the
[sigmoid](../functions/README.md#s-curves-and-non-linearity) of machine learning. There, too, the score is the logarithm of the odds.)

**A rumour in a cluster.** Clusters use this growth to spread news. In **gossip** every server that knows the news calls one other server per round,
chosen at random. How many rounds until all of 1,000 servers know it?

- *At first* almost every call finds somebody new, so the number doubles: $\log_2 1{,}000 \approx 10$ rounds.
- *At the end* almost everybody knows it, and there are almost 1,000 calls per round. A server that does not know it is missed by all of them with
  probability $(1 - 1/1{,}000)^{1000} \approx 1 / e = 0.37$. So each round leaves 37% of the rest, and it takes about $\ln 1{,}000 \approx 7$ rounds
  to get below one server.

Together about $\log_2 n + \ln n = 17$ rounds; a simulation needs 18.0 on average. (B. Pittel proved in 1987 that the rest, here about 1 round, does
not grow with $n$.) For a million servers the formula gives 34. A thousand times as many servers need only twice as many rounds. In the protocol SWIM
the answer to a call carries the news, too. So a member also learns it when it calls somebody who knows it. That doubles $\beta$. For a large $t$ the
formula of the S-curve leaves about $n^2 e^{-\beta t}$ members without the news. Put in $\beta = 2$ and $t = \lambda \ln n$ rounds, and
$n^{2 - 2\lambda}$ are left. ($\lambda$ is a number that you choose here, not a rate. For $n = 128$ and $\lambda = 2$ this is 0.00006.)

![The number of servers that know a rumour after each round, and the rounds needed for clusters of different size](images/rumour.svg)

**What to look at:** on the left, 20 simulated rumours in a cluster of 1,000. They hardly differ: slow, fast, slow. On the right the cluster grows
from 10 to 100,000 servers, and the number of rounds only from 6 to 29.

**A gain that depends on the load: the tipping point.** Take a server that can do 100 calls per second. A client waits for 0.2 s and then sends the
call again, up to 4 times in total. 70 new calls start per second. Now suppose that $x$ calls arrive per second for a while. The more arrive, the more
answers come too late ([M/M/1](../queueing/README.md#why-waiting-explodes-near-full-load) says how many), and the more calls are sent again. The red
curve shows how many calls $x$ calls create. (It is a simplified picture, because it pretends that the queue settles at once. The simulation on the
right does not pretend that.)

![The load that a load creates, with three balance points, and three simulated servers that stop for one second](images/tipping.svg)

**What to look at:** where the red curve meets the grey diagonal, a load creates exactly itself. That is a balance. Where the red curve lies below the
diagonal, the load falls. Where it lies above, the load grows. On the right each server stops once for one second. The one with 20 new calls per
second recovers. The one with 70 does not, unless it has a retry budget.

- **70:** stable. A little more load creates less than itself, so it falls back.
- **93:** unstable. This is the **tipping point**. A little more load creates still more load.
- **280** (4 times 70): stable, too, but every answer comes too late. The server works all the time, and nobody gets anything.

Both stable states belong to the *same* server with the same traffic. The pause of one second only pushes it from one to the other. Chance can do this,
too: without any pause, 30% of our simulated servers with 70 new calls per second tipped over within the first minute. "Stable" only means that small
pushes die out. Below $100 / 4 = 25$ new calls per second there is only the good balance. Between 25 and about 80 there are both: such a system is
called *vulnerable*. Above that the good balance is gone, although the server could do 100. The bad state is called a **metastable failure**. To get
out, push the load below the tipping point: stop the retries, or turn clients away. To make it impossible, limit the gain. With at most one retry per
ten new calls the curve never rises above 77, and then there is only one balance. ([Retries and storms](../reliability/README.md#retries-and-storms)
has the arithmetic of the retries.)

**Why pages are 69% full.** A database keeps its keys in pages. A page that is full is cut into two halves. How full is a page on average? Not 75%,
the middle between half and full. New keys come at random places, so a full page gets twice as many as a half-full one: every page grows by the same
*percentage*. In the time in which a page grows from 1/2 to 1, the number of pages doubles, too. So there are always more young pages than old ones. A
page that has grown by the factor $c$ since its birth has the fill $c / 2$, and such pages are $c$ times rarer than new ones, because there were $c$
times fewer pages then, and so $c$ times fewer splits. Multiply: $\frac{c}{2} \cdot \frac{1}{c} = \frac{1}{2}$, the same for every age! Now divide the
doubling time into $k$ equal parts. The average fill is

$$\frac{k \cdot \frac{1}{2}}{1 + 2^{-1/k} + 2^{-2/k} + \dots + 2^{-(k-1)/k}} = k \cdot (1 - 2^{-1/k})$$

(The bottom is a geometric sum with the value $\frac{1/2}{1 - 2^{-1/k}}$.) For $k = 1, 2, 10, 100$ this is 0.5, 0.586, 0.670 and 0.691. It goes to
$\ln 2 = 0.693$, because $2^{-1/k} = e^{-(\ln 2)/k}$ is almost $1 - \frac{\ln 2}{k}$ for a large $k$
([Small changes](../derivatives/README.md#small-changes-linear-approximation)).

![Pages of a simulated tree by their fill, and the average fill while the tree grows](images/page_fill.svg)

**What to look at:** on the left, pages that are just over half full are more than three times as common as almost full ones: they are younger, and
they fill up more slowly. On the right, all pages have about the same age at the beginning, so the average swings up and down. When pages of all ages
are mixed, it settles at 69%.

**Loops in real systems.** Each of them needs a brake that brings its gain below 1.

| What grows | What it causes | The brake |
|---|---|---|
| [timeouts](https://github.com/aman1117/system-design/blob/main/reliability/README.md#7-metastable-failures-when-the-overload-outlives-the-trigger) | retries, and they cause more timeouts | a retry budget; refuse early |
| [misses of an empty cache](https://github.com/aman1117/system-design/blob/main/caching/README.md#14-principal-level-lens) | a slow database, so the cache fills more slowly | let in few requests at first |
| [second copies of slow requests](https://github.com/aman1117/system-design/blob/main/estimation/README.md#94-hedges-are-load-too-the-hedge-storm) | more load, so more requests are slow | at most 5% copies |
| [nodes that are declared dead](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#6-how-many-partitions-fixed-dynamic-or-proportional-to-nodes) because they are slow | their data moves, and that slows the others down | move slowly, or ask a person |
| [work for one expert of a model](https://github.com/aman1117/ml/blob/main/llama/README.md#10-mixture-of-experts) | it learns more, so it gets still more work: "the rich get richer" | a penalty for uneven load |
| [clicks on a popular item](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#64-impression-logging-labels-feedback-loops-and-exploration) | it is shown more often, so it gets more clicks | show some items at random |

**Careful.** *"The cause is repaired, so the service will recover by itself."* Only if the gain is below 1 without the cause. Ask this question in
every design: if the trigger disappears after five minutes, does the system come back? The second trap: *"it doubles every day, so in a month it is a
billion times as much."* The start of an S-curve looks almost exactly like exponential growth. You can't see the limit in the early data. (Feedback can
also *calm* a system: [Feedback control](../signals/README.md#feedback-control).)

**Your turn.** A service can do 900 calls per second. Clients try each call up to 3 times. (a) Up to how many new calls per second is it safe from a
storm that feeds itself? (b) There is a storm at 600 new calls per second. The operator turns away half of the clients. Does the storm end?

<details><summary>Answer</summary>

(a) In a storm all three attempts are made. $900 / 3 = 300$ new calls per second. (b) Now 300 new calls start per second, and in the storm they make
$3 \cdot 300 = 900$ calls. That is exactly what the server can do, so the long queue does not get shorter, and all answers still come too late. The
operator must turn away clearly more than half, or switch off the retries.

</details>

**Where it is used.**
[caching: the loop that took Facebook down](https://github.com/aman1117/system-design/blob/main/caching/README.md#facebook-september-2010-a-cache-repair-feedback-loop-outage) ·
[postmortems: the metastable loop](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#the-metastable-loop) ·
[replication: gossip rounds until all copies agree](https://github.com/aman1117/system-design/blob/main/replication/README.md#11-crdts-replicas-that-converge-by-construction) ·
[replication: SWIM sends its news with every ping and every answer](https://github.com/aman1117/system-design/blob/main/replication/README.md#swim-probe-a-few-ask-others-suspect-gossip) ·
[storage engines: why leaves are 69% full](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#9-btrees-pages-fan-out-splits-and-the-buffer-pool)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "Random arrivals are spread evenly." | 39% of the gaps are shorter than half of the average gap. | Crowds and holes are normal. Expect $\lambda t \pm \sqrt{\lambda t}$. |
| "A bus comes every 10 minutes, so I wait 5." | You land in long gaps more often. | Only if the gaps are equal. For random buses you wait 10. |
| "Ten caches answer more than one." | Each sees a tenth of the traffic, so $\lambda T$ is ten times smaller. | More locations mean fewer hits. A shield behind them protects the origin. |
| "One limit for the alert is enough." | Noise crosses it again and again. | Two limits. A distance of $w$ leaves about $1/w$ of the alerts. |
| "It has been rising for days, so there is a trend." | A sum of pure noise wanders, too. | Compare the distance with $2 \sqrt{n} \sigma$. |
| "The test ran for ten minutes, so the numbers are right." | Near full load a queue remembers its start for a long time. | Count in relaxation times, not in minutes. |
| "In a steady state nothing happens." | Every second 75 servers become slow and 75 become fast. | Only the *numbers* stay. Flow in equals flow out. |
| "We fixed the cause, so it will recover." | Retries can keep the overload alive. | Bring the gain below 1, or push the load below the tipping point. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A page is asked for 12 times per hour at one location, at random moments, and the cache there keeps it for half an
hour after each miss. So on average $12 \cdot 0.5 = 6$ hits follow each miss. The hit ratio is …

<details><summary>Answer</summary>

$6 / 7 = 0.857$, so 86%.

</details>

**2.** *(Finish the last two steps.)* Three jobs run for 1, 2 and 9 minutes. The average is 4 minutes, and the squares are 1, 4 and 81. The average
square is …, and a job that you find running at a random moment lasts … minutes on average.

<details><summary>Answer</summary>

The average square is $86 / 3 = 28.7$. Divide by the average: $28.7 / 4 = 7.2$ minutes. (Directly: $86 / 12$.)

</details>

**3.** *(Needs [Logarithms](../exponents_logs/README.md#logarithms).)* Errors come at random moments, on average 2 per day. You deploy a fix. How many
quiet days do you need until you can say "without the fix, such a quiet time would have had a chance of only 5%"?

<details><summary>Answer</summary>

$e^{-2 t} = 0.05$, so $t = \ln(20) / 2 = 3.0 / 2 = 1.5$ days. A useful rule: wait until 3 errors would have come on average.

</details>

**4.** 1,000 disks run, and each one dies once in 50 years on average, whatever its age and independently of the others. How long is it until the next
one dies? How likely is a month (30 days) without a dead disk?

<details><summary>Answer</summary>

Merge the clocks: 1,000 / 50 = 20 per year, one every $365 / 20 = 18$ days. A quiet month: $30 / 18.25 = 1.64$ on average, so $e^{-1.64} = 0.19$,
about 19%.

</details>

**5.** An alert goes on at 80% CPU and off below 80%. The CPU value goes up or down by 1 point per minute, without a drift, and the alert goes on 30
times a day. You keep "on at 80" and change "off" to "below 75". About how many alerts per day are left?

<details><summary>Answer</summary>

Now turn the picture upside down. The alert is on, and the value has just dropped to 79. Before, that was enough to switch it off. Now it must reach
74 before it is back at 80. That is one of 6 steps, so it happens in 1/6 of the cases: about 5 alerts are left. The others become parts of longer
alerts.

</details>

**6.** *(Needs [Finding a minimum](../optimization/README.md#finding-a-minimum).)* A training job breaks once in 100 minutes on average. To save its
state takes 2 minutes. Which share of the time is lost to saves and repeated work if you save every 10, every 20 or every 40 minutes?

<details><summary>Answer</summary>

$2 / \tau + \tau / 200$: for 10 minutes $0.2 + 0.05 = 0.25$, for 20 minutes $0.1 + 0.1 = 0.2$, for 40 minutes $0.05 + 0.2 = 0.25$. The best interval
is where both parts are equal, $\tau = \sqrt{2 \cdot 2 \cdot 100} = 20$ minutes. (The formula is an approximation that is good as long as the loss is
small.)

</details>

**7.** 64 servers spread news by gossip, but every server that knows the news calls *two* others per round. How many rounds do you expect?

<details><summary>Answer</summary>

At first the number triples: $\log_3 64 = 3.8$ rounds. At the end a server is missed by $2 \cdot 64$ calls with probability $e^{-2} = 0.135$, so the
rest takes $\ln(64) / 2 = 2.1$ rounds. Together about 6 rounds, instead of $6 + 4.2 = 10$ with one call.

</details>

**8.** Your service has served 10,000 requests today, and 5,120 of them went to server A of two servers. The load balancer throws a fair coin for each
request. Is something wrong with it?

<details><summary>Answer</summary>

"A minus B" is a fair walk with 10,000 steps, and its typical distance from 0 is $\sqrt{10{,}000} = 100$. Here it is $5{,}120 - 4{,}880 = 240$, that
is 2.4 times as much. For a fair coin this happens on about 1.6% of all days
([The normal distribution](../distributions/README.md#the-normal-distribution)). So look at it, but don't be sure.

</details>

**9.** A worker is idle or busy. In each second an idle worker gets a job with probability 0.2, and a busy one finishes with probability 0.05. What
share of the time is it busy? You measure once per second for 1,000 seconds. How many independent measurements is that worth?

<details><summary>Answer</summary>

$0.2 / (0.2 + 0.05) = 0.8$, so 80%. The correlation of neighbours is $r = 1 - 0.2 - 0.05 = 0.75$, and $\frac{1 + r}{1 - r} = 1.75 / 0.25 = 7$. So
1,000 measurements are worth about 143.

</details>

**10.** A cache holds 2 keys, LRU. A program reads the keys 1, 2, 3, 1, 2, 3, … in a loop. What is the hit ratio? What would be the best possible hit
ratio for such a loop, if every key that is read must go into the cache?

<details><summary>Answer</summary>

LRU: 0. When key 1 is needed again, it was just thrown out for key 3. The best possible is $(2 - 1) / (3 - 1) = 50$ percent. Always throw out the key
that is needed *last*: when 3 comes, keep 1 and throw out 2. Then 1 is a hit. When 2 comes, keep 3 and throw out 1. Then 3 is a hit, and so on: every
second request is a hit.

</details>

**11.** A service can do 1,000 calls per second and gets 400 new calls per second. A failed call is tried up to 3 times in total. Is the service safe,
vulnerable, or lost? What changes with a retry budget of 20%?

<details><summary>Answer</summary>

In a storm $3 \cdot 400 = 1{,}200$ calls arrive per second, more than 1,000. So the bad balance exists: the service is *vulnerable*. It works well
until something pushes it. With the budget at most $1.2 \cdot 400 = 480$ calls arrive. The bad balance is gone.

</details>

**12.** *(Explain it.)* A colleague shows a list of the database queries that are running right now. Half of them are of a kind that takes a whole
minute. "Our typical query is far too slow", he says. Answer in three sentences.

<details><summary>One possible answer</summary>

A long query stays in the list for a long time, so at a random moment you nearly always see long ones, even if they are rare. If one query in 100
takes 60 s and the others take 0.6 s, then half of the running queries are long ones. To know the typical query, look at all queries that *finished*
in the last hour, not at those that are running now.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. A popular cache key expires and the database falls over. Explain it with a formula, and name two cures.</summary>

While the value is computed again, all requests miss. With $\lambda$ requests per second and $\delta$ seconds of work that is $1 + \lambda \delta$
equal queries: 401 for 2,000 per second and 0.2 s. Cures: let only one request compute the value and the others wait (singleflight, a lease), or serve
the old value while one request refreshes it. The queries also slow the database down, so $\delta$ grows, and then even more queries come: a feedback
loop.

</details>

<details><summary>2. How do you get the hit ratio of a cache from its TTL?</summary>

Look at one cycle from miss to miss. It has 1 miss and, on average, $\lambda T$ hits, so the hit ratio is $\lambda T / (1 + \lambda T)$. One request
per TTL gives 50%, 9 give 90%. It needs random arrivals, and $\lambda$ is the rate at *one* cache. If you add locations, each one sees less and the
hit ratio falls.

</details>

<details><summary>3. Trains come every 10 minutes on average, but people wait 8 minutes on average. How is that possible?</summary>

More people arrive in the long gaps. The average wait is $\mathbb{E}[S^2] / (2 \mathbb{E}[S])$. It is 5 minutes only if all gaps are equal, and larger
if they vary. For 8 minutes the average square must be 160, so the standard deviation of the gaps is about 7.7 minutes.

</details>

<details><summary>4. An alert goes on and off all the time. What do you change, and why does it help?</summary>

Two limits: on at a high value, off at a lower one. After crossing one limit, noise must walk the whole distance $w$ to the other one, and it does
that in only about $1/w$ of the cases. Or ask for several bad checks in a row: with 5% random failures, three in a row come once in 8,420 checks
instead of once in 20.

</details>

<details><summary>5. What is a Markov chain? Give an example from storage.</summary>

A system with states, in which the next state depends only on the present one. A file with three copies: the state is the number of lost copies. It
goes up with the rate (copies left) × (failure rate of a disk) and down with the rate (copies lost) × (repair rate). The average time until all copies
are lost follows from first-step analysis. The model needs independent failures, and real disks sometimes fail together.

</details>

<details><summary>6. Your load test runs at 90% load for one minute. Do you believe its p99, the time that 99% of the requests stay below?</summary>

Not without a calculation. A queue near full load remembers its start for a long time: about $1 / (1 - \sqrt{\rho})^2 = 380$ service times at 90%,
against 12 at 50%. With requests of 100 ms that is 38 s, so more than half of the minute is only the beginning. I throw the first part away and run
for many relaxation times.

</details>

<details><summary>7. What is a steady state? Does every system have one?</summary>

The numbers do not change any more because flow in equals flow out, although every single item still moves. A chain with finitely many states that are
all connected always has exactly one. A queue has one only below 100% load. And a system with an absorbing state, for example "data lost", ends there
for sure, so you ask for the time instead.

</details>

<details><summary>8. A server was slow for ten seconds. An hour later it is healthy, but the service is still down. What happened, and what do you do?</summary>

A metastable failure. The slow seconds caused timeouts, the timeouts caused retries, and the retries now make more load than the server can do. All
answers come too late, so all clients retry. I must break the loop: switch off the retries, or refuse most requests until the queue is empty, then let
the clients back slowly. Later I limit the gain with a retry budget.

</details>

<details><summary>9. How long does gossip need to reach 10,000 nodes?</summary>

About $\log_2 n + \ln n = 13 + 9 = 22$ or 23 rounds, if each informed node calls one random node per round. First the number doubles, and at the end
each round leaves about 37% of the rest. Ten times as many nodes need only $3.3 + 2.3 = 5.6$ rounds more.

</details>

<details><summary>10. Why are the pages of a B-tree about 69% full, and not 75%?</summary>

After a split a page is half full, and then all pages grow by the same percentage. The number of pages grows at the same speed, so there are always
more young, half-empty pages than old, full ones. With these weights the average is $\ln 2 = 0.693$. If the keys come in increasing order, it is
different: then only the last page grows.

</details>

## Resources

- [Markov Chains, explained visually](https://setosa.io/ev/markov-chains/) by Victor Powell and Lewis Lehe: states and arrows that move, with a table
  you can change.
- [The inspection paradox is everywhere](https://allendowney.blogspot.com/2015/08/the-inspection-paradox-is-everywhere.html) by Allen Downey: classes,
  trains, friends and runners, with real data.
- [Exponential growth and epidemics](https://www.youtube.com/watch?v=Kas0tIxDvrg) by 3Blue1Brown: from doubling to the S-curve in nine minutes.
- [Metastable failures in distributed systems](https://sigops.org/s/conferences/hotos/2021/papers/hotos21-s11-bronson.pdf) by Nathan Bronson and
  others: a short, readable paper about loops that keep a system down.
- [Metastability and distributed systems](https://brooker.co.za/blog/2021/05/24/metastable.html) by Marc Brooker: a short comment on that paper.
- Next in this repo: [Queues](../queueing/README.md), then [Reliability](../reliability/README.md).
