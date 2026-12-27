# Hashing and approximate counting

A filter of 60 GB remembers 50 billion web pages. A table of 12 KB counts a billion different visitors. A cluster gets one more server, and
most keys stay where they are. All of this is done with one tool, a **hash function**, and a few rules of chance. The price is a small
error, and you can calculate it before you build anything.

The other repo builds these structures and states their formulas:
[probabilistic](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md) (filters and counters) and
[partitioning](https://github.com/aman1117/system-design/blob/main/partitioning/README.md) (rings). Here you learn **why the formulas are
true**.

**After this module** you can derive the error of a Bloom filter, a Count-Min sketch and HyperLogLog, say how many keys move on a hash ring
and how uneven its servers are, find similar pairs without comparing all of them, and choose the size of each structure for your own system.

**Before you start:** three facts about chance do most of the work. Independent chances multiply
([Independence](../probability/README.md#independence-and-when-it-fails)), averages add up
([Linearity of expectation](../expectation/README.md#linearity-of-expectation)), and many small chances give a power of $e$
([At least one](../probability/README.md#at-least-one)). Quick test: if you know why $0.99^{100}$ is about $e^{-1} = 0.37$, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Hashing as fair throwing](#hashing-as-fair-throwing) | How does a program find one of 500 customers without looking at the others? |
| [Consistent hashing](#consistent-hashing) | I add one server to ten. How many keys have to move? |
| [Bloom filters](#bloom-filters) | How can 10 bits remember a web page, and what is the price? |
| [Counting frequencies: Count-Min and heavy hitters](#counting-frequencies-count-min-and-heavy-hitters) | Who clicks too often, if there is no room for a counter per address? |
| [Counting distinct things: HyperLogLog](#counting-distinct-things-hyperloglog) | How do 12 KB count a billion different visitors? |
| [Similar sets and vectors: MinHash and LSH](#similar-sets-and-vectors-minhash-and-lsh) | How do I find near-copies among a billion pages? |
| [Quantile sketches](#quantile-sketches) | What is the p99 of 5,000 servers together? |
| [Two choices](#two-choices) | Why is looking at two servers so much better than looking at one? |

| File | What it shows |
|---|---|
| `one_hash_visual.cpp` | **Step by step in your terminal:** one hash function does five tricks with real names: buckets, a ring, a Bloom filter, counting visitors, comparing texts. Press Enter for each step. |
| `count_distinct.cpp` | Counting with the smallest hash number: one group is useless, many groups are good, and a table shows where the 1.04 comes from. Change the number of visitors. |
| `two_choices.cpp` | Why one extra look helps so much, level by level, and what happens when the load information is old. Change the number of choices. |
| `tiny.hpp` | Every structure of this page in a few lines of C++. Read it next to the lessons. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module sketches`). |
| `sketches_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first lesson is needed for all others. HyperLogLog uses a trick from *Consistent hashing*, so read that one before
it. Run `./run sketches/one_hash_visual` after the first three lessons. Do the [mixed practice](#mixed-practice) on another day.

---

## Hashing as fair throwing

**The question.** A database matches 2,000 orders with 500 customers. Comparing every order with every customer takes 1,000,000 comparisons.
The database does it in about 2,500 steps, one for each row. How can it find the right customer without looking at the others?

**Small example.** A **hash function** turns a name into a number between 0 and 1. The number looks random, but the same name always gets
the same number. Think of a die that remembers: it rolls when it sees a name for the first time, and later it repeats the old result. Here
are eight names with real hash numbers. Each name goes into one of eight **buckets**: multiply its number by 8 and round down.

| Name | ana | ben | cleo | dan | eva | finn | gita | hugo |
|---|---|---|---|---|---|---|---|---|
| Hash number | 0.145 | 0.600 | 0.883 | 0.063 | 0.420 | 0.167 | 0.962 | 0.771 |
| Bucket | 1 | 4 | 7 | 0 | 3 | 1 | 7 | 6 |

Is zoe in this table? Her number is 0.105, and $8 \cdot 0.105 = 0.84$, so look into bucket 0. Only dan is there. The answer is no, after one
comparison instead of eight. Buckets 2 and 5 are empty, buckets 1 and 7 hold two names. But 8 names in 8 buckets are always 1 name per
bucket on average, whatever the names are. An array of buckets like this is called a **hash table** (`std::unordered_map` in C++).

(Programs often use a large whole number as the hash and take the remainder, `hash % 8`. That is the same idea:
[Remainders](../number_theory/README.md#remainders-and-modular-arithmetic). How a hash function mixes its input:
[Hash functions](../number_theory/README.md#hash-functions).)

**In symbols.** There are $n$ keys and $m$ buckets.

```math
P(\text{a key lands in bucket } j) = \frac{1}{m} \qquad\qquad \text{keys per bucket} = \frac{n}{m} \pm \sqrt{\frac{n}{m}}
```

"Every bucket is equally likely. A bucket holds n over m keys on average, and the typical deviation is at most the square root of that." (The
typical deviation is the [standard deviation](../expectation/README.md#standard-deviation).) The average $n/m$ is called the **load
factor**, often written $\alpha$ ("alpha"). In the example $n = m = 8$ and $\alpha = 1$.

**Why it is true.**

1. *The average.* Look at one bucket. Count 1 for each key that lands in it and 0 for each other key. One key counts $1/m$ on average,
   because it lands here with probability $1/m$. Averages [add up](../expectation/README.md#linearity-of-expectation), so $n$ keys count
   $n/m$. The cost of a lookup depends on $n/m$, not on $n$. With twice the keys *and* twice the buckets it stays the same.
2. *The deviation.* Such a 0-or-1 number has the variance $\frac{1}{m}(1 - \frac{1}{m})$, a little less than $\frac{1}{m}$
   ([why](../distributions/README.md#bernoulli-and-binomial)). The keys are independent, so their
   [variances add up](../expectation/README.md#adding-random-quantities) to at most $n/m$. The root of that is the typical deviation.
3. *Where is the chance?* The function is fixed: ana gets 0.145 today and tomorrow. But we chose the function without looking at the keys,
   as if we had drawn it at random. So no bucket is preferred. This is an assumption about the function, not a theorem. It fails when
   somebody knows the function and picks the keys to hurt you. Then a secret **seed** helps, a number that is mixed into every hash.

![Keys per bucket for 32 and for 3,200 keys](images/fair_not_equal.svg)

**What to look at:** fair does not mean equal. With one key per bucket (left) the deviation is as large as the average: 9 of 32 buckets are
empty and one holds four keys ([Balls into bins](../probability/README.md#balls-into-bins)). With 100 keys per bucket (right) it is 10%.
With 100,000 keys per bucket it would be 0.3%.

**Why tables have empty slots.** Some tables store one key per slot and try another random slot when the first one is taken. If a share
$\alpha$ of all slots is taken, each try fails with probability $\alpha$. So a new key needs
$1 + \alpha + \alpha^2 + \dots = \frac{1}{1 - \alpha}$ tries on average ([Geometric sums](../sequences_sums/README.md#geometric-sums)): 2
tries in a half-full table, 10 at 90%, 100 at 99%. That is why such tables stay about half empty, and why 80 GB of data need 160 GB of
memory. (Trying simply the *next* slot is worse, because taken slots grow into long groups: about 50 tries at 90%. Clever tables with four
slots per bucket can be filled to about 95%.)

**One number, many computers.** A hash number needs no messages. "Keep this trace if its number is below 0.01" keeps 1% of all traces, and
every server keeps the *same* 1%. Another seed is another die. If each experiment has its own seed (called a **salt**), each one splits the
users in a new way that has nothing to do with the others.

**Careful.** *"A good hash function spreads the load evenly."* It spreads the *keys*. If one key gets 30% of all requests, the server with
this key gets at least 30% of all requests. No hash function can cut a key into pieces.

**Your turn.** 5 million devices are hashed onto 600 partitions of a message queue. How many devices share a partition, and how large is the
typical deviation, in devices and in percent?

<details><summary>Answer</summary>

$5{,}000{,}000 / 600 = 8{,}333$ devices. The deviation is $\sqrt{8333} = 91$ devices, that is 1.1%. With so many keys per partition, random
is almost even.

</details>

**Where it is used.**
[databases: a hash join takes 2,500 steps instead of 1,000,000 comparisons](https://github.com/aman1117/system-design/blob/main/databases/README.md#3-query-execution-plans-statistics-and-joins) ·
[partitioning: a hash makes any set of keys look evenly spread](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#3-partition-by-hash-and-the-mod-n-trap) ·
[observability: every service keeps the same traces](https://github.com/aman1117/system-design/blob/main/observability/README.md#10-sampling-traces-head-vs-tail) ·
[feature flags: a stable 10% of all users, without a list](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#61-evaluation-semantics-and-deterministic-bucketing) ·
[attention: a lookup finds one key or none, attention takes a bit of every key](https://github.com/aman1117/ml/blob/main/attention/README.md#4-the-general-form-attentionq-k-v)

---

## Consistent hashing

**The question.** Ten cache servers share the keys. A key lives on server `hash % 10`, the remainder after dividing its hash by 10. You add
an eleventh server. How many keys now belong to another server? Guess: one in eleven? Half of them?

**Small example.** Go from 3 to 4 servers, with the hashes 0 to 11:

| Hash | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `hash % 3` | **0** | **1** | **2** | 0 | 1 | 2 | 0 | 1 | 2 | 0 | 1 | 2 |
| `hash % 4` | **0** | **1** | **2** | 3 | 0 | 1 | 2 | 3 | 0 | 1 | 2 | 3 |

Only 0, 1 and 2 keep their server. Nine of twelve keys move, although the new server needs only a quarter of them.

Now a better way. Bend the line from 0 to 1 into a **ring**. The servers get places on it too: A at 0.20, B at 0.50, C at 0.80. (Real
systems hash the name of the server.) A key belongs to the next server clockwise. After 1 the ring starts again at 0.

- With the eight names of the first lesson, A gets cleo, gita, dan, ana and finn. B gets eva. C gets ben and hugo.
- D joins at 0.65. The keys between B and D now meet D first. That is only ben (0.600). Everybody else finds the same server as before.

![Three servers on a ring, a fourth one joins, and many points per server](images/ring.svg)

**What to look at:** in the middle only the red arc has a new owner. On the right every server has 12 points instead of one, so it owns many
short arcs from all around the ring.

**In symbols.** $N$ is the number of servers before the change, and $v$ is the number of points per server (also called *virtual nodes* or
*tokens*).

```math
\underbrace{\frac{N}{N+1}}_{\text{share that moves, remainder}} \qquad \underbrace{\frac{1}{N+1}}_{\text{share that moves, ring}} \qquad \frac{\text{typical deviation}}{\text{fair share}} = \sqrt{\frac{N-1}{Nv+1}} \approx \frac{1}{\sqrt{v}}
```

"With the remainder almost all keys move, 10 of 11 in the question. On the ring only the fair share of the new server moves. The servers
differ from their fair share by about one over the root of v."

**Why it is true.**

*The remainder.* A key with hash $h$ stays if $h$ leaves the same remainder $r$ for $N$ and for $N + 1$. Then both numbers divide $h - r$.
Neighbours like 3 and 4 have no common factor, so their product divides $h - r$ too
([Primes, common factors and full cycles](../number_theory/README.md#primes-common-factors-and-full-cycles)). So in every block of $N(N+1)$
hashes only the first $N$ stay, one for each remainder. That is the share $\frac{1}{N+1}$. All others move.

*The ring.* A new point takes the arc that ends at it and nothing else. How long is that arc? $N + 1$ random points cut the ring into
$N + 1$ arcs. No point is special, so all arcs are equally long on average. Together they are the whole ring, so each is $\frac{1}{N+1}$ of
it. (With $v$ points per server the new one gets $v$ of $(N+1)v$ arcs. That is the same share.)

*How uneven are the servers?* Let $S$ be the share of the ring that one server owns. A random key lands there with probability $S$. Now the
trick: throw **two** random keys. Both land there with probability $S \cdot S$. So the average of $S^2$ over all random rings is the
probability that two random keys meet on this server, and that we can count:

1. The first key lands on our server with probability $\frac{1}{N}$. No server is special.
2. Now $Nv$ points and the first key lie on the ring. They make $Nv + 1$ gaps. The second key falls into each gap with the same probability,
   because no gap is special either.
3. It reaches our server from $v + 1$ of the gaps: from the $v$ gaps that end at one of its points, and from the gap that ends at the first
   key. (Walk past the first key, and our server is the next one.)

![Two keys on a ring that is cut open, and the deviation for more and more points](images/shares.svg)

**What to look at:** left, the ring is cut open and drawn as a line, with three servers and two points each. The black key belongs to blue.
From 3 of the 7 gaps the second key reaches blue too. Right, the formula and measured rings.

So the average of $S^2$ is $\frac{1}{N} \cdot \frac{v+1}{Nv+1}$. The variance is this minus the square of the average share, $\frac{1}{N^2}$
([Variance](../expectation/README.md#variance)). Divide by $\frac{1}{N^2}$ to compare it with the fair share:

```math
\frac{\text{variance}}{(\text{fair share})^2} = \frac{N(v+1)}{Nv+1} - 1 = \frac{N-1}{Nv+1}
```

The root of this is the formula from above. Ten servers with one point each: $\sqrt{9/11} = 0.90$, so a typical server is 90% off. With 100
points it is 9.5% off, with 1,000 points 3%.

**Two other ways** to move only the fair share:

| Method | Rule | Why only $\frac{1}{N+1}$ moves |
|---|---|---|
| **Rendezvous hashing** | Compute one number from the key *and* each server. The server with the largest number wins ([argmax](../notation/README.md#max-min-and-argmax)). | One of $N + 1$ random numbers is the largest with probability $\frac{1}{N+1}$. If it is not the new one, the old winner is still the largest. |
| **Jump hashing** | Imagine that the servers came one by one. When number $n$ comes, a key jumps to it with probability $\frac{1}{n}$, decided by a random number made from the key. | That is the rule itself. It is also fair: an older server had $\frac{1}{n-1}$ of the keys and keeps the part $\frac{n-1}{n}$ of them. That is $\frac{1}{n}$ again. |

Rendezvous hashing needs no memory, but $N$ hashes per lookup. Jump hashing needs no memory and only a few steps, because a key jumps about
$\ln N$ times in total ([Harmonic sums](../sequences_sums/README.md#harmonic-sums)). But you can only add or remove the *last* server.

**Careful.** *"Consistent hashing balances the load."* It limits how many keys *move*. With one point per server, the fullest of ten servers
has 2.9 times its fair share on average (measured; the formula is $1 + \frac{1}{2} + \dots + \frac{1}{10}$). More points repair that, but
they don't help against one very popular key. For that, real systems give every server a limit of $1 + \varepsilon$ times the average load,
for example 1.25 times, and a key walks on when its server is full. There is always a server with room, because not all of them can be above
the average.

**Your turn.** 40 chat servers hold their users on a ring, with 100 points per server. One server dies. What share of the users must connect
again? What share would it be with `hash % 40` → `hash % 39`? How far is a typical server from its fair share?

<details><summary>Answer</summary>

On the ring $1/40 = 2.5$%: the users of the dead server. With the remainder only 1 in 40 stays, so 97.5% move. The deviation is
$\sqrt{39/4001} = 0.099$, about 10% of the fair share.

</details>

**Where it is used.**
[partitioning: the ring and virtual nodes, measured](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#4-consistent-hashing-the-ring-and-virtual-nodes) ·
[partitioning: rendezvous, jump and Maglev hashing](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#5-rendezvous-jump-and-maglev-hashing) ·
[networking: a limit for the load of each server](https://github.com/aman1117/system-design/blob/main/networking/README.md#9-consistent-hashing-for-affinity-ring-bounded-loads-maglev) ·
[LLM serving: a chat returns to the replica that remembers it](https://github.com/aman1117/system-design/blob/main/interviews/24-llm-serving-platform.md#62-routing-kv-cache-aware-and-prefix-aware-load-balancing) ·
[object storage: which disks hold a stripe, without a list](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#63-data-placement-and-erasure-coding-across-azs)

---

## Bloom filters

**The question.** A crawler knows 50 billion web pages. For every link it finds, it must ask: do I know this page already? Even 8 bytes per
page need 400 GB of memory. A Bloom filter needs 60 GB. That is 9.6 *bits* per page, although an address alone has about 80 letters. What
does it give up in return?

**Small example.** Take 10 bits, all 0, and two hash functions. To add a name, set the two bits that its two numbers point to.

- ana sets the bits 4 and 0, ben sets 1 and 6, cleo sets 7 and 4. Now the bits 0, 1, 4, 6 and 7 are 1. That is half of them.
- Was dan added? His bits are 1 and 8. Bit 8 is 0. If he had been added, it would be 1. So: **certainly not**.
- Was eva added? Her bits are 7 and 1. Both are 1. So: **maybe**. But she was never added! cleo and ben have set her bits. This is a **false
  positive**.

How often does that happen? The two numbers of a stranger are fresh random numbers. Each one hits a 1 with probability $5/10$, so both do
with probability $0.5 \cdot 0.5 = 25$%.

![Ten bits, three names that were added and two that were asked](images/bloom_bits.svg)

**What to look at:** one bit that nobody has set (dashed arrow) is enough to give dan the right answer. eva's two bits were set by two
*different* names.

**In symbols.** A filter with $m$ bits and $k$ hash functions holds $n$ keys. The **false-positive rate** $p$ is the probability that a
stranger gets a "maybe". ($\ln$ is the [natural logarithm](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm).)

```math
p \approx \left(1 - e^{-kn/m}\right)^k \qquad\quad k_{\text{best}} = \frac{m}{n} \ln 2 \qquad\quad \frac{m}{n} = 1.44 \cdot \log_2 \frac{1}{p}
```

"The rate is the share of ones to the power k. The best number of hash functions is 0.69 times the bits per key. With this k, each halving
of the rate costs 1.44 bits per key." With 10 bits per key the best $k$ is 6.9, so take 7, and $p$ is 0.8%.

**Why it is true.**

*"No" is always right.* Bits are only set, never cleared. So an added key finds all its bits at 1. Turn this around: one 0 proves that the
key was never added ([And, or, not, if-then](../logic_proof/README.md#and-or-not-if-then)). The error has only one direction, a **one-sided
error**. That is why a filter can stand in front of an exact check. A wrong "maybe" costs one extra look, never a wrong answer.

*The share of ones.* Adding $n$ keys means $kn$ throws at $m$ bits. A given bit is missed by one throw with probability $1 - \frac{1}{m}$,
and by all of them with probability $(1 - \frac{1}{m})^{kn} \approx e^{-kn/m}$
([Balls into bins](../probability/README.md#balls-into-bins)). This is the share of zeros. Call it $z$. The share of ones is $1 - z$, and a
stranger needs $k$ ones in a row: $p = (1 - z)^k$.

*The best number of hash functions.* With more functions a stranger must pass more tests, but the filter also fills up faster. To see who
wins, write everything with $z$. From $z = e^{-kn/m}$ follows $k = -\frac{m}{n} \ln z$. Put this into $\ln p = k \ln(1 - z)$:

```math
\ln p = -\frac{m}{n} \cdot \ln z \cdot \ln(1 - z)
```

We want a small $p$, so the product $\ln z \cdot \ln(1 - z)$ must be as large as possible. Swap $z$ and $1 - z$, and the product stays the
same. So its curve is symmetric. It also has only one peak (the box below shows why), so this peak is in the middle: $z = \frac{1}{2}$.
**A filter is best when exactly half of its bits are 1.** Then $e^{-kn/m} = \frac{1}{2}$, and that means $k = \frac{m}{n} \ln 2$.

![The false-positive rate for different numbers of hash functions, and the symmetric curve](images/bloom_best.svg)

**What to look at:** left, one function tests too little and 15 functions fill the filter too much. The bottom is flat: 6 or 8 instead of 7
changes almost nothing. Right, the symmetric curve.

<details><summary>Why can the symmetric curve not have two peaks? (needs derivatives)</summary>

Let $g(z) = \ln z \cdot \ln(1 - z)$. Its slope is $\frac{\ln(1 - z)}{z} - \frac{\ln z}{1 - z}$. Multiply by $z(1 - z)$, which is positive.
So the slope has the same sign as $q(z) = (1 - z) \ln(1 - z) - z \ln z$.

This $q$ is 0 at both ends, $z = 0$ and $z = \frac{1}{2}$. In between it bends downward, because its second derivative
$\frac{1}{1 - z} - \frac{1}{z}$ is negative for $z < \frac{1}{2}$ ([Curvature](../derivatives/README.md#curvature-minima-and-convexity)). A
curve that bends downward between two zeros lies above 0. So $g$ rises all the way up to $\frac{1}{2}$, and by symmetry it falls after that.

</details>

*The size.* In a half-full filter $p = (\frac{1}{2})^k$: a stranger must win $k$ coin tosses in a row. So $k = \log_2 \frac{1}{p}$, the
number of halvings from 1 down to $p$. And $\frac{m}{n} = \frac{k}{\ln 2} = 1.44 \thinspace k$. For 1% you need 6.6 halvings and 9.6 bits
per key, for 0.1% 10 halvings and 14.4 bits. The length of the key plays no role.

**Two details.** First, the formula is a little too low. For tiny filters like the one above it says 20.4%, and the truth is 22.6%. Most of
this comes from writing $e^{-kn/m}$ for $(1 - \frac{1}{m})^{kn}$: without that step you get 22.0%. The rest comes from the share of ones,
which is itself slightly random ([Jensen's inequality](../expectation/README.md#jensens-inequality)). For thousands of bits you see no
difference.

Second, a **cuckoo filter** stores a short fingerprint of $f$ bits per key instead. A question compares it with at most 8 stored ones, and
each is equal by accident with probability $2^{-f}$. So $p$ is at most $8 / 2^f$, or 0.2% for 12 bits
([Not, or, and](../probability/README.md#not-or-and)).

**Careful.** *"A 1% filter means that 1% of its 'maybe' answers are wrong."* No: 1% of the *strangers* get a "maybe". Ask about 1,000 pages,
10 of them known. You get 10 right and about 10 wrong "maybe" answers, so half of them are wrong
([Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts)). And the 1% holds only for the planned number of keys. Put
twice as many keys into a filter with 10 bits per key, and only a quarter of the bits stay 0. The rate jumps from 0.8% to 14%.

**Your turn.** An API gateway wants to refuse wrong keys without asking a database. It has 10 million valid keys, and 0.1% of the wrong ones
may pass. How many hash functions does the filter need, and how much memory?

<details><summary>Answer</summary>

0.1% is one in 1,000, and $\log_2 1000 = 9.97$, so $k = 10$. The filter needs $1.44 \cdot 9.97 = 14.4$ bits per key. For $10^7$ keys that
is $1.44 \cdot 10^8$ bits, or 18 MB. It fits into every gateway.

</details>

**Where it is used.**
[storage engines: a filter per file saves the disk read](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#8-bloom-filters-and-the-lsm-read-path) ·
[web crawler: "new" is certain, "seen" gets a second check](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#62-url-dedup-normalization-the-bloom-filters-real-semantics-traps) ·
[recommendations: ten times too many items, and 99.5% look "seen"](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#4-data-model-and-storage-choice) ·
[rate limiter: 12 MB stop a flood of wrong keys](https://github.com/aman1117/system-design/blob/main/interviews/02-rate-limiter.md#63-hot-keys-and-cheap-rejection) ·
[probabilistic: the real filter, with measurements](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#3-bloom-filters)

---

## Counting frequencies: Count-Min and heavy hitters

**The question.** A system gets a billion clicks a day and wants to know which addresses click too often. A counter for every address would
need gigabytes. A Count-Min sketch uses 13,595 counters (54 KB) for all addresses together. Its answers are *never* too low, and in 99% of
all cases they are too high by at most 0.1% of all clicks. How can counters that thousands of addresses share make such a promise?

**Small example.** Ten clicks arrive: ana, ben, ana, cleo, ana, ben, dan, ana, ben, ana. So ana clicked 5 times, ben 3 times, cleo and dan
once. The sketch has two rows of four counters, and one hash function per row. A click adds 1 to one counter in *each* row.

| | counter 0 | counter 1 | counter 2 | counter 3 |
|---|---|---|---|---|
| row 1 | ben 3 + dan 1 = **4** | ana 5 = **5** | cleo 1 = **1** | **0** |
| row 2 | ana 5 + dan 1 = **6** | cleo 1 = **1** | ben 3 = **3** | **0** |

To ask for a name, read its counter in each row and take the smaller one. ana: 5 and 6, so 5. ben: 4 and 3, so 3. cleo: 1 and 1, so 1. All
three are right, because each of them is alone in at least one row. dan: 4 and 6, so 4. That is 3 too many, because he shares his counter in
both rows.

![The two rows with one square per click, and ten clicks that cancel each other](images/count_min.svg)

**What to look at:** left, dan's two counters are full of other people's clicks. The right side belongs to the second half of this lesson.

**In symbols.** $f(x)$ is the true count of $x$, and $\hat f(x)$ ("f hat") the answer. $N$ is the number of all events, $w$ the number of
counters per row and $d$ the number of rows.

```math
f(x) \;\le\; \hat f(x) \;\le\; f(x) + \varepsilon N \quad \text{with probability at least } 1 - \delta \qquad\quad w = \frac{e}{\varepsilon} \qquad d = \ln \frac{1}{\delta}
```

"The answer is never too low. It is too high by at most epsilon times *all* events, except in a share delta of the cases." You choose both
numbers. For $\varepsilon = 0.001$ and $\delta = 0.01$ you need $w = 2{,}719$ and $d = 4.6$, so 5 rows.

**Why it is true.**

1. *Never too low.* Each of dan's counters got all his own clicks, plus those of others. So each is at least $f$, and so is the smallest.
2. *The average excess in one row.* There are $N - f$ other events, and each lands in dan's counter with probability $\frac{1}{w}$. Averages
   add up, so on average there are at most $\frac{N}{w}$ foreign clicks. Here $9/4 = 2.25$.
3. *An average limits large values.* The excess is never negative. So it reaches $c$ times its average with probability at most
   $\frac{1}{c}$. This is Markov's inequality
   ([Guarantees without knowing the shape](../averages_tails/README.md#guarantees-without-knowing-the-shape)).
4. *All rows must be bad at once.* The answer is the smallest counter. It is too high by $c \cdot \frac{N}{w}$ only if *every* row is. The
   rows have independent hash functions, so this has the probability $\frac{1}{c^d}$ at most.
5. *Fill in the promise.* We want $c \cdot \frac{N}{w} = \varepsilon N$, so $w = \frac{c}{\varepsilon}$. And we want
   $\frac{1}{c^d} = \delta$, so $d = \ln \frac{1}{\delta} / \ln c$. Any $c$ above 1 works! It only changes the size of the table:

```math
w \cdot d = \frac{1}{\varepsilon} \cdot \ln \frac{1}{\delta} \cdot \frac{c}{\ln c}
```

The last factor is 2.89 for $c = 2$ and 2.73 for $c = 3$. It is smallest for $c = e$, where it is 2.72. That is the only reason for the $e$
in the formula: it gives the smallest table. (To find it, set the slope of $c / \ln c$ to zero. The slope has the factor $\ln c - 1$.)

**Finding the heavy hitters: Misra-Gries.** Count-Min answers "how often did x come?". It cannot list the names that make up a large share
of all events, the **heavy hitters**. For that, keep $k - 1$ counters, each with a name on it. For every event:

- if the name has a counter, add 1,
- else, if a counter is free, use it for this name,
- else subtract 1 from **every** counter and drop the event. A counter that reaches 0 is free again.

With $k = 3$, so two counters, our ten clicks give: ana 1 → ana 1, ben 1 → ana 2, ben 1 → *cleo:* ana 1 → ana 2 → ana 2, ben 1 → *dan:* ana
1 → ana 2 → ana 2, ben 1 → **ana 3, ben 1**.

The promise: **a name with more than $N/k$ of the events is always in the table at the end, and no counter is more than $N/k$ too low.** The
reason: a subtraction removes $k$ events with $k$ *different* names, the new one and one from each of the $k - 1$ counters (right side of
the picture). There are only $N$ events, so this happens at most $N/k$ times. Each time a name loses at most 1. So ana, with 5 of 10 events,
can lose at most 3 and must survive.

**Space-Saving** is a popular variant. It has $k$ counters, and a new name takes over the smallest one and adds 1. Now the counts are too
*high*, again by at most $N/k$: every event adds 1 to one counter, so the $k$ counters add up to $N$, and the smallest is at most $N/k$.

**Careful.** *"An error of 0.1% means that each count is about 0.1% off."* It is 0.1% of **all** events. With a billion clicks that is a
million. For an address with 10 million clicks this is fine. For an address with 50 clicks the answer is worthless. Count-Min is a tool for
the big ones.

**Your turn.** A gateway handles 20 million requests per minute. You want every client that sends more than 1% of them. How many counters
does Misra-Gries need, and how wrong can a count be?

<details><summary>Answer</summary>

More than $\frac{1}{100}$ of the stream, so $k = 100$ and 99 counters are enough, whatever the number of clients. A count can be too low by
up to $20{,}000{,}000 / 100 = 200{,}000$. If you need exact numbers, count these few clients exactly in the next minute.

</details>

**Where it is used.**
[partitioning: 50 counters find every hot key](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#8-hot-keys-and-the-celebrity-problem) ·
[caching: is the new key more popular than the one it would push out?](https://github.com/aman1117/system-design/blob/main/caching/README.md#6-eviction-ii-arc-w-tinylfu-s3-fifo-and-beladys-ceiling) ·
[ad clicks: a rule on such counts flags too many, never too few](https://github.com/aman1117/system-design/blob/main/interviews/18-ad-click-aggregator.md#64-dedup-and-invalid-traffic) ·
[ad serving: when the sketch is larger than the exact counters](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#65-frequency-capping-at-scale) ·
[probabilistic: real sketches on a skewed stream](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch)

---

## Counting distinct things: HyperLogLog

**The question.** How many *different* people saw a page this month? Somebody who comes back 50 times counts once. A list of all visitors
needs gigabytes. HyperLogLog needs 12 KB, for a thousand people or for a billion, and is typically 0.8% off. How can so little memory count
so many people? (The number of *different* things in a set is called its **cardinality**.)

**Small example.** Give every visitor a hash number. Sixteen people come: ana, ben, cleo, dan and twelve others. The smallest of the sixteen
numbers is dan's, 0.063.

- Sixteen random numbers between 0 and 1 are about $\frac{1}{16} = 0.0625$ apart, so the smallest one should be near that. Turn it around:
  $1 / 0.063 = 15.9$. About 16 people!
- dan comes back five times. He brings the same number, so the smallest number stays the same. **Repeated visitors don't count.**
- In binary, 0.063 is 0.0001000… : three zeros, then the first 1 at place 4. Every zero halves the number, so "place 4" means "between
  $\frac{1}{16}$ and $\frac{2}{16}$". Keep only the 4, and you still know the size: $2^4 = 16$.
- That was luck. Ten other people have vera's 0.027 as their smallest number, and $1 / 0.027 = 37$. One smallest number alone is not
  reliable: in one third of all cases it is wrong by more than a factor of 3.

![The smallest of 4, 16, 64, 256 and 1,024 random numbers](images/smallest.svg)

**What to look at:** with four times as many visitors, the smallest number (dark blue) moves about two places to the left. It jumps around
the expected place $1/n$ (orange), often by a factor of 2 or more.

**In symbols.** The first bits of the hash put each visitor into one of $m$ groups (**stochastic averaging**). The other bits are the
number. Group $j$ keeps only $M_j$, the place of the first 1 in its smallest number (0 while the group is empty).

```math
\hat n = 0.72 \cdot \frac{m^2}{\sum_{j=1}^{m} 2^{-M_j}} \qquad\qquad \text{typical error} \approx \frac{1.04}{\sqrt{m}}
```

"Two to the minus M is about the smallest number in a group. One over the average of these is about the number of visitors per group. Times
m groups, times a correction of 0.72." An $M_j$ fits into 6 bits. So 16,384 groups take 12 KB, and the typical error is
$1.04 / 128 = 0.81$%.

**Why it is true.** Look at one group with $n$ visitors first.

**Step 1: the smallest of $n$ random numbers is about $\frac{1}{n}$.** Let one more visitor come. He brings a new smallest number with a
probability equal to the old smallest number, because that is what "random between 0 and 1" means. But each of the $n + 1$ visitors is
equally likely to have the smallest number. So the old smallest number is $\frac{1}{n+1}$ on average.

**Step 2: one group alone is about 100% off.** Use the trick with two keys from [Consistent hashing](#consistent-hashing). Let *two* more
visitors come. Both are below the old smallest number $s$ with probability $s^2$. Then they are the two smallest of $n + 2$ numbers. All
$\frac{(n+2)(n+1)}{2}$ pairs are equally likely to be that, so the average of $s^2$ is $\frac{2}{(n+1)(n+2)}$, about $\frac{2}{n^2}$. The
variance is $\frac{2}{n^2} - \frac{1}{n^2} = \frac{1}{n^2}$, and its root is $\frac{1}{n}$. The deviation is as large as the average itself.

**Step 3: many groups.** An average of $m$ independent values is $\sqrt{m}$ times more exact than one value
([The standard error](../averages_tails/README.md#the-standard-error)). So 100% becomes $\frac{1}{\sqrt{m}}$. If we stored the exact
smallest numbers, we would be finished: the error would be $1.00 / \sqrt{m}$.

**Step 4: where the 1.04 comes from.** HyperLogLog stores only the place $M$. So it does not know the smallest number, only the power of two
just below it, $2^{-M}$. What does that change? Measure in units of $\frac{1}{n}$ and write $2^{-M} = \frac{t}{n}$. All $n$ numbers are
above $\frac{t}{n}$ with probability $(1 - \frac{t}{n})^n \approx e^{-t}$. So the smallest one lies between $\frac{t}{n}$ and $\frac{2t}{n}$
with probability $e^{-t} - e^{-2t}$. If $n$ is a power of two, then $t$ is one of 8, 4, 2, 1, 1/2, … Take a calculator and add up:

| $t$ | 8 | 4 | 2 | 1 | 1/2 | 1/4 | 1/8 | 1/16 | less | **sum** |
|---|---|---|---|---|---|---|---|---|---|---|
| probability | 0.000 | 0.018 | 0.117 | 0.233 | 0.239 | 0.172 | 0.104 | 0.057 | 0.061 | **1** |
| times $t$ | 0.003 | 0.072 | 0.234 | 0.233 | 0.119 | 0.043 | 0.013 | 0.004 | 0.001 | **0.721** |
| times $t^2$ | 0.021 | 0.288 | 0.468 | 0.233 | 0.060 | 0.011 | 0.002 | 0.000 | 0.000 | **1.082** |

(The sums were made with more digits than the table shows.) The average of $t$ is 0.721. With the exact numbers it would be 1. So the
visitors per group are 0.721 divided by the average of all $2^{-M_j}$, and that is the formula from above. The variance is
$1.082 - 0.721^2 = 0.562$, and its root is 0.750. Compared with the average that is $0.750 / 0.721 = 1.04$. So one group is now 104% off
instead of 100%, and $m$ groups are $\frac{1.04}{\sqrt{m}}$ off. **Forgetting everything except the leading zeros makes the error only 4%
larger**, and each group needs 6 bits instead of 64.

![What HyperLogLog remembers of one group, and the error with and without the exact numbers](images/hll_error.svg)

**What to look at:** left, the probabilities from the table. Right, measured errors times $\sqrt{m}$. With more and more groups they come
down to 1 (exact smallest numbers) and to 1.04 (leading zeros only).

**What is only sketched here.** (1) The table is for an $n$ that is a power of two. For other $n$ the sums change by less than 0.02%. We
computed that, we did not prove it. (Their exact middle values are $\frac{1}{2 \ln 2}$ and $\frac{3}{4 \ln 2}$, so 1.04 is
$\sqrt{3 \ln 2 - 1}$.) (2) The groups don't all get the same number of visitors. (3) "One over an average" has the same relative error as
the average only if the error is small ([Small changes](../derivatives/README.md#small-changes-linear-approximation)). With 16 groups the
factor is 1.11, not 1.04. The paper by Flajolet and others (see [Resources](#resources)) closes all three gaps.

**Few visitors.** If there are fewer visitors than groups, many groups are empty and the formula fails. Then count the empty groups. A group
stays empty with probability $e^{-n/m}$, like a bit in a [Bloom filter](#bloom-filters). If $V$ of the $m$ groups are empty, then
$V \approx m \thinspace e^{-n/m}$, and so $n \approx m \ln \frac{m}{V}$. This is **linear counting**. With 512 of 1,024 groups empty, there
were about $1024 \cdot \ln 2 = 710$ visitors. For $x = n/m$ visitors per group its typical error is $\sqrt{e^x - x - 1} / x$ divided by
$\sqrt{m}$, for example $0.85 / \sqrt{m}$ at one visitor per group (checked by simulation, not proved here).

**Merging.** The smallest number of two crowds together is the smaller one of their two smallest numbers. So you merge two sketches by
keeping the larger $M_j$ in every group. The result is exactly the sketch of everybody, and nobody is counted twice. Hours become days, and
servers become a fleet ([Commutative, associative, idempotent](../sets_orders/README.md#commutative-associative-idempotent)).

**Careful.** *"Then I also know how many people saw both pages: add the two counts and subtract the merged one."* The formula is right
([Inclusion and exclusion](../counting/README.md#inclusion-and-exclusion)), but the errors belong to the large numbers. Take two pages with
100,000 visitors each and 2,000 people who saw both. With 12 KB per page, the answer for these 2,000 is typically 1,200 off.

**Your turn.** A fraud system counts the different cards per shop with 1,024 groups of 6 bits. How many bytes is that, and how large is the
typical error? How many groups do you need for 0.5%, if their number must be a power of two?

<details><summary>Answer</summary>

$1024 \cdot 6 / 8 = 768$ bytes, and $1.04 / 32 = 3.25$%. For 0.5% you need $\sqrt{m} = 1.04 / 0.005 = 208$, so $m = 43{,}264$. The next
power of two is 65,536 groups, that is 48 KB. Half the error costs four times the memory.

</details>

**Where it is used.**
[probabilistic: the full algorithm, also for small counts](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog) ·
[ad clicks: the different users of every ad in 12 KB](https://github.com/aman1117/system-design/blob/main/interviews/18-ad-click-aggregator.md#65-serving-rollups-top-n-and-unique-users) ·
[fraud detection: 768 bytes and 3.25%](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#61-the-online-feature-store-velocity-counters-over-sliding-windows) ·
[experiments: where 0.81% is far too much](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#62-exposure-logging-triggering-and-sample-ratio-mismatch) ·
[logging: small summaries per block are merged](https://github.com/aman1117/system-design/blob/main/interviews/35-logging-platform.md#64-query-engine-fan-out-tiers-retention-and-legal-hold)

---

## Similar sets and vectors: MinHash and LSH

**The question.** A crawler has a billion pages and wants to drop near-copies, for example the same article with another advert. Comparing
all pairs means $5 \cdot 10^{17}$ comparisons. At a billion per second that takes 16 years. How can you find the similar pairs without even
looking at most of the others?

**Small example.** Take two texts as sets of words: A = {the, cat, sat, on, mat} and B = {the, cat, sat, on, sofa}. Four words are in both,
and there are six different words in total. Their **Jaccard similarity** is $4/6 = 0.67$.

Now give every word a hash number, and ask each text for its word with the *smallest* number. Do it with six different hash functions:

| Hash function | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| smallest in A | cat | on | mat | the | cat | mat |
| smallest in B | cat | on | sofa | the | cat | sofa |
| equal? | yes | yes | no | yes | yes | no |

They are equal in 4 of 6 cases. (Exactly 0.67 is luck. Six other functions may give 3 or 5.) So each page only keeps its list of smallest
numbers, its **signature**. Two pages can be compared without their words.

**In symbols.** $A \cap B$ is what the sets share, $A \cup B$ is everything together, and the bars mean "how many"
([Sets](../sets_orders/README.md#sets-and-their-operations)).

```math
P\big(\min h(A) = \min h(B)\big) = \frac{\lvert A \cap B \rvert}{\lvert A \cup B \rvert} = J
```

"The probability that both sets have the same smallest hash number is the size of the common part divided by the size of everything."
Searching with these numbers is called **MinHash**.

**Why it is true.** Put all six words in one line, ordered by their hash numbers. Every word is equally likely to be the first. (Two words
with the same number are so rare that we ignore them.)

- If the first word is in both sets (4 of 6 words), it is the smallest in A *and* the smallest in B. Equal.
- If the first word is only in A (mat), then the smallest number of A is below every number of B. Not equal. The same holds for sofa.

So the probability is exactly the number of common words divided by the number of all words.

![Six words in two overlapping sets, and 250 measured pairs](images/minhash.svg)

**What to look at:** left, if one of the four green words comes first, the smallest numbers are equal. Right, 128 hash functions for each of
250 pairs. Each function is a coin that shows "equal" with probability $J$, so the share of equal ones is typically $\sqrt{J(1-J)/128}$ away
from $J$: at most 0.044.

**Bands: from a similarity to yes or no.** This makes one comparison cheap, but there are still too many pairs. So cut each signature into
$b$ **bands** of $r$ numbers. For each band, put the page into a bucket that depends on all $r$ numbers. Only pages that share a bucket in
at least one band are compared at all.

```math
P(\text{two pages are compared}) = 1 - \left(1 - s^r\right)^b
```

Here $s$ is the similarity. Read it from the inside: one number is equal with probability $s$, a whole band with $s^r$. One band fails with
$1 - s^r$, and all $b$ bands fail with that to the power $b$. The rest is "at least one band agrees"
([At least one](../probability/README.md#at-least-one)). For 20 bands of 5:

| Similarity $s$ | 0.3 | 0.5 | 0.8 |
|---|---|---|---|
| one band agrees: $s^5$ | 0.2% | 3% | 33% |
| at least one of 20 agrees | 5% | 47% | 99.96% |

The power $r$ pushes small similarities down much more than large ones. The $b$ tries then lift the large ones up to 1. Together they make
an S-curve, almost a switch. It switches where one agreeing band is expected, $b \cdot s^r = 1$, so near $s = (1/b)^{1/r}$. Here that is
0.55.

![Three S-curves, and a random line between two arrows](images/s_curve.svg)

**What to look at:** left, the same 100 numbers cut in three ways. Long bands move the switch to the right. Right, the idea for vectors.

**Vectors: SimHash.** For vectors, for example word counts with weights, draw a random line through the origin and write down one bit: on
which side does the arrow lie? Two arrows get different bits exactly when the line falls between them. All directions of the line are
equally likely, so with an angle of $\theta$ degrees ("theta") this happens with probability $\theta / 180$. In many dimensions the line
becomes a plane, but it cuts the flat surface through both arrows in a random line again. With 64 bits, arrows that are 8 degrees apart
differ in about 3 bits, and unrelated ones (90 degrees) in 32 ([High dimensions](../vectors/README.md#high-dimensions)).

All this is **locality-sensitive hashing** (LSH): hash functions that *want* collisions, but only between similar things.

**Careful.** *"Similar texts have similar hash numbers."* No. A good hash function gives a completely different number after one changed
letter. The similarity is not in how *close* the numbers are, but in how *often* the smallest ones are exactly equal.

**Your turn.** Two pages have 300 groups of words each, and 200 groups are in both. How similar are they? How likely are they compared with
20 bands of 5?

<details><summary>Answer</summary>

Together they have $300 + 300 - 200 = 400$ different groups, so $s = 200/400 = 0.5$. One band agrees with probability $0.5^5 = 1/32$. At
least one of 20 agrees with probability $1 - (31/32)^{20} = 0.47$. If you must find such pairs, use shorter bands or more numbers.

</details>

**Where it is used.**
[probabilistic: MinHash, bands and SimHash, measured](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#10-similarity-minhash-lsh-and-simhash) ·
[web crawler: "at most 3 different bits" among 10 billion pages](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#63-content-dedup-exact-hashes-and-simhash-at-billions-of-pages) ·
[web crawler: cleaning a training text for language models](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#variants-to-practice) ·
[content moderation: copies of a text with a few changed words](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#61-hash-matching-exact-and-perceptual-at-76k-lookupss)

---

## Quantile sketches

**The question.** 5,000 servers measure how long each request takes. What is the p99 of *all* requests, the time that 99% of them stay
below? You can't average the 5,000 p99s ([Percentiles and tail latency](../averages_tails/README.md#percentiles-and-tail-latency)), and you
can't send every measurement. But each server may send a small table of counters. Which borders should the counters have, so that the answer
is at most 1% wrong?

**Small example.** Allow 20% instead of 1%, so that we can draw it. Let every border be 1.5 times the one before: 1, 1.5, 2.25, 3.4, 5.1, …
ms. Ten requests take 2, 3, 3, 4, 5, 6, 8, 12, 20 and 100 ms. We only count how many fall into each bucket:

| Bucket | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 12 |
|---|---|---|---|---|---|---|---|---|
| up to (ms) | 2.25 | 3.4 | 5.1 | 7.6 | 11.4 | 17.1 | 25.6 | 129.7 |
| requests | 1 | 2 | 2 | 1 | 1 | 1 | 1 | 1 |
| its answer (ms) | 1.8 | 2.7 | 4.05 | 6.1 | 9.1 | 13.7 | 20.5 | 103.8 |

What is the p90, the 9th of the 10 values? Count until you reach 9: $1 + 2 + 2 + 1 + 1 + 1 + 1$. That is in bucket 8, and its answer is 20.5
ms. The truth is 20 ms. The worst case in this table is the 5th value: the answer is 4.05 ms and the truth is 5 ms, 19% off. No answer is
more than 20% off.

![Ten values in buckets that grow, and one bucket in detail](images/log_buckets.svg)

**What to look at:** left, the buckets are narrow where the numbers are small and wide where they are large. (The tenth value, 100 ms, lies
far to the right, in bucket 12.) Right, the answer is not in the middle of the bucket. It is where both ends have the same error
*in percent*.

**In symbols.** You choose $\alpha$ ("alpha"), the relative error that you accept. The borders grow by the factor $\gamma$ ("gamma").

```math
\gamma = \frac{1 + \alpha}{1 - \alpha} \qquad\quad \text{bucket of } x: \; i = \lceil \log_\gamma x \rceil \qquad\quad \text{answer of bucket } i: \; \frac{2 \gamma^i}{\gamma + 1}
```

"Bucket i ends at gamma to the power i." For $\alpha = 0.2$ this is $\gamma = 1.2 / 0.8 = 1.5$, and bucket 8 answers
$2 \cdot 25.6 / 2.5 = 20.5$. The corner brackets mean "round up"
([Floor, ceiling and rounding](../functions/README.md#floor-ceiling-and-rounding)).

**Why it is true.** Take one bucket, from $L$ to $U$. We need one answer $c$ that is good for every value in it.

1. The two ends are the worst cases. For the smallest value we need $c \le (1 + \alpha) L$, for the largest $c \ge (1 - \alpha) U$.
2. Both are possible if $(1 - \alpha) U \le (1 + \alpha) L$, so if $U / L$ is at most $\frac{1 + \alpha}{1 - \alpha}$. The widest bucket
   that we may use has exactly this ratio. That is $\gamma$.
3. Then only one answer is left: $c = (1 - \alpha) U$. This is the same as $\frac{2U}{\gamma + 1}$, because
   $\gamma + 1 = \frac{2}{1 - \alpha}$.
4. And it is the right bucket. The counts are exact, and the buckets are in the same order as the values. So counting up to place 9 ends in
   the bucket that really holds the 9th value.

So the answer is at most $\alpha$ off, for *every* percentile and for data of any shape.

*How many buckets?* From the smallest to the largest value it takes $\log_\gamma$ of their ratio. One microsecond to one hour is a factor of
$3.6 \cdot 10^9$. For 1% the borders grow by 1.0202, and that makes 1,101 buckets. *Merging* means adding the counters of the same bucket.
The result is exactly the table that one server would have, had it seen all requests.

**Two kinds of error.** Other sketches (KLL, GK) promise that the *place* in the sorted list is almost right. Take 10,000 requests with a
typical long tail ([lognormal](../distributions/README.md#lognormal-products-of-many-factors), median 50 ms, p99 320 ms). You ask for place
9,900. A place error of 1% means that you may get any value between place 9,800 and place 10,000. In this list these are 259 ms and about
1,000 ms! For latencies ask for a small error in the *value*.

The **t-digest** also controls the place, but it is strict where it matters. It joins neighbours in the sorted list into clusters, and
clusters near the ends must be small. Its rule is a picture:

![Equal steps on a half circle, projected onto the sorted list](images/half_circle.svg)

**What to look at:** twelve equal steps on the half circle, seen from above. In the middle a step covers many values, at both ends only a
few.

As a formula, a cluster may cover one unit of $k(q) = \frac{\delta}{2 \pi} \arcsin(2q - 1)$, where $q$ is the place as a share of the list.
The arcsine is the angle on the half circle, and $\delta$ sets the number of steps. For $\delta = 100$ a cluster in the middle holds up to
3.1% of all values, but at the p99 only 0.6%.

**Careful.** *"Equal buckets are simpler and just as good."* With buckets of 10 ms up to one hour you need 360,000 counters, and a request
of 3 ms still gets the answer 5 ms, 67% off. Equal steps waste counters on large numbers and are blind for small ones.

**Your turn.** You accept 2%. By which factor do the borders grow, and how many buckets reach from 1 ms to 100 s?

<details><summary>Answer</summary>

$\gamma = 1.02 / 0.98 = 1.0408$. The ratio is $100 / 0.001 = 100{,}000$, and $\ln 100{,}000 / \ln 1.0408 = 11.51 / 0.0400 = 288$ buckets.
Twice the error, half the buckets.

</details>

**Where it is used.**
[observability: this sketch, built and compared with fixed buckets](https://github.com/aman1117/system-design/blob/main/observability/README.md#5-histograms-and-quantile-sketches) ·
[observability: why Datadog wanted an error in the value](https://github.com/aman1117/system-design/blob/main/observability/README.md#datadog-ddsketch-percentiles-you-can-merge) ·
[key-value store: merge the tables, never average the p99s](https://github.com/aman1117/system-design/blob/main/interviews/03-key-value-store.md#10-observability-and-slos) ·
[training platform: the step times of 36,864 GPUs](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#10-observability-and-slos)

---

## Two choices

**The question.** 10,000 requests arrive, and each goes to a random one of 10,000 servers. That is one request per server on average, but
the unluckiest server gets about 7. Now let every request look at *two* random servers and take the emptier one. How many does the fullest
server get now: 6? 5? (This is known as the **power of two choices**.)

**Small example.** Eight requests, eight servers. Each request draws two random servers. With one choice it goes to the first one. With two
choices it goes to the emptier one (if both are equal, to the first).

| Request | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| draws | 4 and 5 | 5 and 3 | 8 and 3 | 6 and 3 | 4 and 8 | 2 and 6 | 4 and 6 | 7 and 3 |
| one choice | 4 | 5 | 8 | 6 | 4 | 2 | **4** | 7 |
| two choices | 4 | 5 | 8 | 6 | 4 | 2 | **6** | 7 |

With one choice server 4 gets 3 requests. With two choices request 7 sees that server 4 already has 2 and server 6 only 1, so it goes to 6.
Nobody has more than 2. With eight servers this is a small gain. With 10,000 servers it is **7 against 3**, with a million 9 against 4.

**In symbols.** $n$ requests go to $n$ servers, and each looks at $d$ of them. The number on the fullest server grows like this:

```math
\text{one choice: } \; \frac{\ln n}{\ln \ln n} \qquad\qquad d \ge 2 \text{ choices: } \; \frac{\ln \ln n}{\ln d} + \text{a constant}
```

"Ln ln n" is the logarithm of the logarithm. It hardly grows at all: 2.2 for 10,000 and 2.6 for a million. (These formulas say how fast the
number *grows*. They are not exact: for 10,000 servers the first one gives 4.1, and the truth is about 7.)

**Why it is true.** Count the servers with *at least* $k$ requests.

*One choice.* A server has $k$ or more requests with probability at most $\frac{1}{k!}$
([Balls into bins](../probability/README.md#balls-into-bins)). So the next level is always about $k$ times rarer: 1/2, 1/6, 1/24, 1/120,
1/720, 1/5,040. Of 10,000 servers, on average at most 2 have 7 or more requests, and 8 are unlikely.

*Two choices.* A server gets its request number $k + 1$ only if *both* servers that this request looked at had $k$ already. If the share $s$
of all servers has $k$ or more, this happens with probability $s \cdot s$. So only about $n s^2$ of the $n$ requests reach the next level,
and the next share is at most $s^2$. The share is not divided at each level. It is **squared**.

Start with $k = 2$. At most half of the servers can have 2 requests, because there are only $n$ requests. Then at most 1/4 have 3, 1/16 have
4, 1/256 have 5 and 1/65,536 have 6. After $j$ squarings the share is $(\frac{1}{2})^{2^j}$. It falls below $\frac{1}{n}$, less than one
server, when $2^j$ is larger than $\log_2 n$, so when $j$ is larger than $\log_2 \log_2 n$. That is where the double logarithm comes from.

![The probability that both servers are full, and the share of servers on each level](images/two_choices.svg)

**What to look at:** left, a square with side 1. Each random server falls into the blue part with probability 0.23, both together into the
small red square. Right, the blue line falls by a factor of about $k$ per step, the orange one falls much faster. The real shares are 23%
with 2 or more and 0.9% with 3 or more, below $0.23^2 = 5.3$%.

**An honest gap.** We used the share at the *end* for all requests, and we treated averages as if they were certain. The full proof (Azar,
Broder, Karlin and Upfal, 1994) shows level by level that large deviations from the average are very unlikely
([Exponentially small tails](../averages_tails/README.md#exponentially-small-tails)).

**Why not look at all servers?** Because the information is old. Say that the table with the loads is updated after every $B$ requests.
"Take the emptiest of all" sends all $B$ requests to the same server. This is called **herding**. With two random servers, a given server is
one of the two with probability $\frac{2}{n}$ only. So it gets at most about $\frac{2B}{n}$ of these requests, twice its fair share, however
empty it looks. `./run sketches/two_choices` shows it.

**Careful.** *"Two are good, so three are much better."* From one to two, a logarithm becomes a double logarithm. From two to three, you
only divide by $\ln 3$ instead of $\ln 2$. With 10,000 servers the fullest has 3 in both cases, and each extra look costs a message.

**Your turn.** 30% of your servers have 5 or more requests in progress. A new request looks at two random servers and takes the emptier one.
How likely is it that it ends on a server with 5 or more? And with one or three random servers?

<details><summary>Answer</summary>

All servers that it looks at must be busy. With two: $0.3 \cdot 0.3 = 9$%. With one: 30%. With three: $0.3^3 = 2.7$%.

</details>

**Where it is used.**
[networking: the numbers, and why "least loaded" fails](https://github.com/aman1117/system-design/blob/main/networking/README.md#8-the-power-of-two-choices-and-why-least-loaded-herds) ·
[networking: thousands of clients with old data](https://github.com/aman1117/system-design/blob/main/networking/README.md#twitter-finagle-and-linkerd-p2c-peak-ewma-and-aperture) ·
[video calls: choosing the server for a new meeting](https://github.com/aman1117/system-design/blob/main/interviews/32-video-conferencing.md#61-media-topology-and-sfu-capacity) ·
[logging: the partition with the smaller backlog](https://github.com/aman1117/system-design/blob/main/interviews/35-logging-platform.md#62-ingestion-kafka-as-the-write-ahead-log-parsing-and-pii-scrubbing) ·
[cluster scheduler: many schedulers ask only a few machines](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#64-scheduler-architecture-throughput-and-gang-scheduling)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "A hash spreads the load evenly." | One key with 30% of the traffic stays one key. | It spreads *keys*. Hot keys need copies, a cache or a load limit. |
| "Hash buckets are equally full." | 8 names in 8 buckets: two are empty, two hold two. | The deviation is about the root of the average. Only many keys per bucket are nearly even. |
| "A Bloom filter can miss a key that I added." | Its bits are 1 for ever. | Only "maybe" can be wrong. "No" is a proof. |
| "1% false positives: 99% of the *maybe* answers are right." | 10 known pages and 990 strangers: half are wrong. | The 1% is a share of the strangers. |
| "A count that is 0.1% wrong is good for every key." | 0.1% of a billion events is a million. | Count-Min and Misra-Gries are for the frequent keys. |
| "More visitors make HyperLogLog less exact." | $1.04/\sqrt{m}$ contains no $n$. | The relative error depends only on the memory. |
| "I can average, add or subtract the answers of sketches." | A visitor of two servers would count twice. | Merge the sketches (keep the larger place, or add the counters), then ask once. |
| "Always take the emptiest server." | With old information everybody runs to the same one. | Take the better one of two random servers. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A Bloom filter has 10 bits per key and 7 hash functions. When it is full, the share of zeros is
$e^{-7/10} = 0.50$. So the share of ones is 0.50. What share of the strangers gets a "maybe"?

<details><summary>Answer</summary>

Seven ones in a row: $0.5^7 = 0.8$%.

</details>

**2.** *(Finish the last two steps.)* A HyperLogLog has 4,096 groups of 6 bits. $\sqrt{4096} = 64$. So the typical error is … and the size
is … .

<details><summary>Answer</summary>

$1.04 / 64 = 1.6$%, and $4096 \cdot 6 / 8 = 3072$ bytes, 3 KB.

</details>

**3.** A ring has 24 servers with 200 points each. One more server joins. What share of the keys moves? How far is a typical server from its
fair share?

<details><summary>Answer</summary>

The new server takes its fair share: $1/25 = 4$%. The deviation is about $1/\sqrt{200} = 7$% of the fair share.

</details>

**4.** A Count-Min sketch with 20,000 counters per row has seen 50 million requests. It says that address X sent 1,300 of them. A colleague
says: "The average excess of a row is 2,500, so this number means nothing." Is he right?

<details><summary>Answer</summary>

No. The answer is never too low. So X sent *at most* 1,300 requests, and it is certainly not a heavy sender. A small answer is a safe upper
limit. Only a large answer needs a second look.

</details>

**5.** A slow database has a Bloom filter with a rate of 1% in front of it. Only 2% of all questions are about keys that exist. Of 1,000
questions, how many reach the database, and how many of those find something?

<details><summary>Answer</summary>

20 keys exist, and all of them pass. Of the 980 others 1% pass, about 10. So about 30 questions reach the database, instead of 1,000. 20 of
these 30 find something, 67%. This is [Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts).

</details>

**6.** To save memory you store a 32-bit hash of each address instead of the address, for 100,000 addresses. How likely is it that two
addresses get the same hash? And with 64 bits?

<details><summary>Answer</summary>

This is [The birthday problem](../probability/README.md#the-birthday-problem). There are about $10^{10} / 2 = 5 \cdot 10^9$ pairs, and each
pair is equal with probability $2^{-32}$. That makes 1.16 equal pairs on average, so there is at least one with probability
$1 - e^{-1.16} = 69$%. With 64 bits it is $5 \cdot 10^9 / 2^{64}$, about 3 in ten billion.

</details>

**7.** 100 servers send you numbers about today. Which of them can you combine without a new error, and how? (a) the p99, (b) the number of
different users, (c) a HyperLogLog, (d) the counters of growing buckets, (e) the average response time.

<details><summary>Answer</summary>

(a) No. (b) No: somebody who used two servers would count twice. (c) Yes, keep the larger place in every group. (d) Yes, add them. (e) Only
together with the number of requests of each server, as weights ([Averages that mislead](../statistics/README.md#averages-that-mislead)).

</details>

**8.** Two articles have 500 word groups each and share 400 of them. You use 20 bands of 5 numbers. How similar are the articles, and how
likely are they found?

<details><summary>Answer</summary>

$s = 400 / (500 + 500 - 400) = 0.67$. One band agrees with probability $0.67^5 = 0.13$. At least one of 20: $1 - 0.87^{20} = 94$%.

</details>

**9.** A hash table with one key per slot is 75% full, and a new key tries random slots until one is free. How many tries does it need on
average? And after you have doubled the table?

<details><summary>Answer</summary>

$1 / (1 - 0.75) = 4$ tries. After doubling it is 37.5% full: $1 / 0.625 = 1.6$ tries.

</details>

**10.** A Bloom filter was planned for 4,500 items: half of its bits are 1, with 7 hash functions. A very active user puts 45,000 items into
it. What share of the bits is still 0, and what is the false-positive rate now?

<details><summary>Answer</summary>

Ten times the throws means that a bit must survive ten times: $(\frac{1}{2})^{10} = 0.001$. So 99.9% of the bits are 1, and a stranger
passes with probability $0.999^7 = 99$%. The filter says "maybe" to almost everything, and nobody gets an error message.

</details>

**11.** *(Explain it.)* "HyperLogLog counts a billion people in 12 KB. So why can't it tell me whether Bob was there?" Answer in three
sentences.

<details><summary>One possible answer</summary>

Each group remembers only how small the smallest hash number of its visitors was. If Bob's number is not the smallest of his group, he
leaves no trace at all, so the sketch looks the same with and without him. For that question you need a Bloom filter, which spends about 10
bits on every single person.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Why is a "no" from a Bloom filter certain and a "yes" not?</summary>

Adding a key sets its $k$ bits, and no bit is ever cleared. So one 0 proves that the key was never added. If all $k$ bits are 1, other keys
may have set them. That happens with probability "share of ones to the power $k$".

</details>

<details><summary>2. How many hash functions does a Bloom filter need, and why?</summary>

As many as make it half full: $k = \frac{m}{n} \ln 2$, about 7 for 10 bits per key. Fewer functions test too little, more functions fill the
filter. With $z$ as the share of zeros, $\ln p$ is $-\frac{m}{n}$ times $\ln z \cdot \ln(1 - z)$. This product is symmetric in $z$ and
$1 - z$, so its peak is at $\frac{1}{2}$. Then $p = 2^{-k}$, and each halving of $p$ costs 1.44 bits per key.

</details>

<details><summary>3. You go from 10 to 11 servers. What moves with "hash mod N", what moves on a ring, and what are virtual nodes for?</summary>

With the remainder 10 of 11 keys move. A key stays only if both remainders are equal. On a ring only the arcs that end at the new points
move, $\frac{1}{11}$ on average. With one point per server the arcs are very uneven (a typical server is 90% off). With $v$ points per
server the deviation falls like $1/\sqrt{v}$: about 10% for 100 points.

</details>

<details><summary>4. State the promise of Count-Min and say where each part comes from.</summary>

Never too low, because every counter holds all events of the key. Too high by more than $\varepsilon N$ with probability at most $\delta$. A
row has the average excess $N/w$. By Markov it reaches $e$ times that with probability at most $\frac{1}{e}$, so
$w = \frac{e}{\varepsilon}$. All $d$ independent rows must fail at once, so $d = \ln \frac{1}{\delta}$. The number $e$ gives the smallest
table.

</details>

<details><summary>5. How can HyperLogLog count people that it does not store?</summary>

The smallest of $n$ random numbers is about $\frac{1}{n}$, and the same person always brings the same number. One smallest number is about
100% off, so the hash splits the people into $m$ groups, and the average is $\sqrt{m}$ times better. Keeping only the place of the first 1,
in 6 bits, makes the error 4% larger: $1.04/\sqrt{m}$, 0.81% for 12 KB.

</details>

<details><summary>6. Why is P(equal smallest hash) the Jaccard similarity, and how do bands turn it into a switch?</summary>

Each element of the union is equally likely to have the smallest hash. The two sets agree exactly if that element is in both. A band of $r$
numbers agrees with probability $s^r$, and at least one of $b$ bands with $1 - (1 - s^r)^b$. This is an S-curve that switches near
$(1/b)^{1/r}$.

</details>

<details><summary>7. You need the p99 over 5,000 servers, at most 1% wrong. What does each server send?</summary>

A table of counters with borders that grow by $\gamma = 1.01/0.99$, about 1,100 of them at most. Add the tables, count up to the place of
the p99, and answer with $2\gamma^i/(\gamma + 1)$. A p99 per server is useless, because percentiles can't be averaged.

</details>

<details><summary>8. Why does a load balancer look at two random servers and not at all of them?</summary>

Two looks get most of the gain: the share of overloaded servers is squared at each level, so the number on the fullest server grows like
$\ln \ln n$ and not like $\ln n / \ln \ln n$. Looking at all servers is only better with fresh information. With old information all
balancers run to the same "emptiest" server. With two random choices a given server gets at most twice its fair share.

</details>

<details><summary>9. When would you not use any of these sketches?</summary>

When the answer must be exact (money), when the exact data are small, or when the interesting counts are small. Example: at most 3 adverts
per user and day. A Count-Min sketch per user needs 680 counters, the exact list 240 bytes. Calculate before you choose.

</details>

## Resources

- [Sam Rose: Bloom Filters](https://samwho.dev/bloom-filters/): add names to a real filter and fill it up, in your browser.
- [Mining of Massive Datasets](http://www.mmds.org/) (free book, Stanford): chapter 3 is about MinHash and bands, chapter 4 about counting
  in streams.
- [Broder and Mitzenmacher: Network Applications of Bloom Filters](https://www.eecs.harvard.edu/~michaelm/postscripts/im2005b.pdf): the
  formulas of this page and many uses, easy to read.
- [Flajolet, Fusy, Gandouet, Meunier: HyperLogLog](https://algo.inria.fr/flajolet/Publications/FlFuGaMe07.pdf) (2007): the full proof behind
  the 1.04. The first pages explain the idea.
- [Mitzenmacher, Richa, Sitaraman: The Power of Two Random Choices](https://www.eecs.harvard.edu/~michaelm/postscripts/handbook2001.pdf):
  the complete proof, and what else two choices are good for.
- Next in this repo: [Geometry](../geometry/README.md), where the nearest neighbours of a vector are found with maps instead of hashes.
