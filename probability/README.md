# Probability

Probability is counting for things that have not happened yet. How often is a page slow when it calls 100 services? Are three copies of a file enough?
The pager rings: is something really broken? When do two random ids collide? Both repos ask questions like these on almost every page, and the right
answer is often far away from the first guess.

**After this module** you can compute "not", "or", "and" and "at least one", say when you may multiply chances and what happens if you do it anyway,
turn a conditional probability around with Bayes' rule, and predict collisions, empty buckets and crowded ones.

**Before you start:** you need percent ([Percent and percentage points](../notation/README.md#percent-and-percentage-points)), powers
([Exponents](../exponents_logs/README.md#exponents)) and pairs ([Counting links and pairs](../counting/README.md#counting-links-and-pairs)). Quick test: if
$0.9^2 = 0.81$ and "23 people form $23 \cdot 22 / 2 = 253$ pairs" make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Counting equally likely outcomes](#counting-equally-likely-outcomes) | What does "a chance of 20%" mean, and how do I find the number? |
| ★ [Not, or, and](#not-or-and) | Two services have bad hours. How often is at least one of them down? |
| [At least one](#at-least-one) | One server answer in 100 is slow. Why are most pages slow? |
| ★ [Independence and when it fails](#independence-and-when-it-fails) | Three copies, each up 99% of the time: is that really one failure in a million? |
| [Conditional probability](#conditional-probability) | Why does a cache look worse when I put another cache in front of it? |
| [Bayes' rule with counts](#bayes-rule-with-counts) | The pager rings. How likely is it that something is really broken? |
| [The birthday problem](#the-birthday-problem) | How many random ids can I hand out before two are equal? |
| [Balls into bins](#balls-into-bins) | 1,000 random rows on 1,000 pages: how many pages does the database read? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `alert_visual.cpp` | **Step by step in your terminal:** follow 100,000 minutes through an alert until Bayes' rule appears. Press Enter for each step. |
| `common_cause.cpp` | Three copies with and without a small common cause. Change how much of the downtime is shared. |
| `buckets.cpp` | Throws keys into slots: collisions, empty slots, the fullest slot. Try birthdays, database pages, servers. |
| `chance.hpp` | The formulas of this module as small C++ functions. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module probability`). |
| `probability_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the lessons build on each other, so take them from top to bottom. Read one, cover the text, and do its *Your turn*. Run
`./run probability/alert_visual` after the lesson on Bayes' rule. Do the [mixed practice](#mixed-practice) on another day.

---

## Counting equally likely outcomes

**The question.** Your sessions live on 4 cache servers. The session with the hash $h$ is on server $h \bmod 4$ ("h mod 4": the remainder when you divide
$h$ by 4). Traffic grows, you add a fifth server, and the code now computes $h \bmod 5$. What share of the sessions is still on the server where the code looks
for it? Guess first: four out of five?

**Small example.** A good hash function makes every number equally likely. 20 is a multiple of both 4 and 5, so the pattern of the two remainders
repeats after 20 numbers. It is enough to look at $h = 0, 1, \dots, 19$:

| $h$ | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | … | 19 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| server before | 0 | 1 | 2 | 3 | 0 | 1 | 2 | 3 | 0 | … | 3 |
| server after | 0 | 1 | 2 | 3 | 4 | 0 | 1 | 2 | 3 | … | 4 |

Only 0, 1, 2 and 3 have the same server in both rows. That is 4 of 20 numbers: **20% stay, and 80% are not found any more.** One more server, and the
cache looks almost empty.

![A table of 20 hash values with four marked cells, and three measured shares that settle at 20 percent](images/mod_n.svg)

**What to look at:** on the left, every number from 0 to 19 sits in exactly one cell. Green cells have the same server before and after. On the right, three
counts of random keys: they jump at the beginning and settle at the same 20%.

**In symbols.** Everything that can happen is an **outcome** (here: the 20 values of $h$). The outcomes that interest you form an **event** $A$ (here: "the
session stays", the outcomes 0, 1, 2, 3). If all outcomes are equally likely:

```math
P(A) = \frac{\text{number of outcomes in } A}{\text{number of all outcomes}} = \frac{4}{20} = 0.2
```

"The probability of $A$ is the favourable cases over all cases." It is always between 0 (never) and 1 (always). Other texts write $\Pr(A)$ or $p(A)$,
and "w.p. 0.2" is short for "with probability 0.2".

**Why it is true.**

1. Some outcome always happens. So the 20 outcomes share the whole probability, which is 1 ("certain").
2. They are equally likely. So each one gets the same share, $1/20$.
3. Only one outcome can happen at a time. So the four good ones never overlap, and you may add their shares: $1/20 + 1/20 + 1/20 + 1/20 = 4/20$.

Nothing here is special about 4 and 5. With $N$ servers before and $N + 1$ after, the table has $N(N + 1)$ cells, each one equally likely, and $N$ of them are
green. So the share $N / (N(N + 1)) = 1 / (N + 1)$ stays. (Why every cell is used exactly once:
[Primes, common factors and full cycles](../number_theory/README.md#primes-common-factors-and-full-cycles).)

**What the number promises.** Look at many real sessions and compute "how many stayed" divided by "how many I looked at". This share is called the
**relative frequency**. After ten sessions it can be anything, after a million it is very close to 0.2
([The law of large numbers](../averages_tails/README.md#the-law-of-large-numbers)). So there are two ways to get a probability: *calculate* it from equally
likely cases, or *measure* it as a relative frequency. A sentence like "61% of the guesses were accepted" is the second kind.

**A probability for every outcome** is called a **probability distribution**: a list of numbers that are never negative and add up to 1. The outcomes
don't have to be equally likely. A language model ends with such a list, one probability for every possible next token. Each row of attention weights
is one, too: shares over the input positions. More in
[Probabilities, densities and cumulative curves](../distributions/README.md#probabilities-densities-and-cumulative-curves).

**When you can't count, compare lengths.** A car drives straight through map cells that are 500 m wide, and its phone sends the position every 40 m.
How often does a step end in the next cell? Every starting point in the cell is equally likely, and only a start in the last 40 m crosses the border.
So the probability is $40 / 500 = 0.08$. Lengths, areas or time spans take the place of the counts. This is called **geometric probability**.

**Careful.** *"Two coins show 0, 1 or 2 heads. That is three results, so each one has the probability 1/3."* No. The equally likely outcomes are HH,
HT, TH and TT, and "one head" contains two of them: $2/4$. Before you count cases, ask whether they really happen equally often.

**Your turn.** (a) A cluster with 10 servers and `hash mod 10` gets an eleventh server. What share of the keys has to move? (b) A model answers 27% of
the questions of a test correctly. Every question has 4 options. Is that good?

<details><summary>Answer</summary>

(a) There are $10 \cdot 11 = 110$ equally likely pairs (server before, server after). In 10 of them both numbers are equal. So $10/110 = 1/11$, about
9%, stay, and 91% move. An ideal method would move only the $1/11$ that the new server needs: see
[Consistent hashing](../sketches/README.md#consistent-hashing).

(b) No. Pure guessing picks one of 4 equally likely options and is right in $1/4 = 25$ percent of the cases. Compare every score with this **baseline** first.

</details>

**Where it is used.**
[partitioning: the same trap with N servers](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#3-partition-by-hash-and-the-mod-n-trap) ·
[evals: what pure guessing scores with four options](https://github.com/aman1117/ml/blob/main/evals/README.md#the-models-and-the-data-in-this-folder) ·
[search and geo: how often does a driver change the map cell?](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#15-moving-objects-indexing-drivers) ·
[security: how many certificates run out during an outage](https://github.com/aman1117/system-design/blob/main/security/README.md#18-when-the-security-plane-fails) ·
[probabilistic: the smallest hash is equally likely to be any element](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#10-similarity-minhash-lsh-and-simhash)

---

## Not, or, and

**The question.** A checkout needs the payment service *and* the stock service. In the last 100 hours payment was down for 5 hours and stock for 8
hours. For how many hours was the checkout broken: 8, 13, or something in between?

**Small example.** The two numbers alone don't decide it. You also need the **overlap**. Suppose the logs show 2 hours in which both were down at the
same time. Then every hour belongs to exactly one of four groups:

| Group | Hours |
|---|---|
| only payment is down | $5 - 2 = 3$ |
| only stock is down | $8 - 2 = 6$ |
| both are down | 2 |
| both are up | $100 - 3 - 6 - 2 = 89$ |

The checkout was broken for $3 + 6 + 2 = 11$ hours. The sum $5 + 8 = 13$ is too large by 2, because it counts the common hours twice.

![Three timelines with the same two outages and a different overlap](images/overlap.svg)

**What to look at:** the orange and the blue bars have the same length in all three cases. Only the overlap changes, and with it the red bars: 13, 11
or 8 hours.

**In symbols.** Let $A$ be "payment is down" and $B$ "stock is down". $A \cup B$ ("A or B", the *union*) means that at least one of them happens; in
mathematics "or" always includes "both". $A \cap B$ ("A and B", the *intersection*) means that both happen.

```math
\begin{aligned}
P(\text{not } A) &= 1 - P(A) && 1 - 0.05 = 0.95 \\
P(A \cup B) &= P(A) + P(B) - P(A \cap B) && 0.05 + 0.08 - 0.02 = 0.11 \\
P(A \cup B) &\le P(A) + P(B) && 0.11 \le 0.13 \\
P(A \cap B) &\le P(A) && 0.02 \le 0.05
\end{aligned}
```

The first line is the **complement rule**. The third line is called the **union bound**: the sum is never too small.

**Why it is true.** Call the shares of the four groups $a$ (only $A$), $b$ (only $B$), $c$ (both) and $d$ (neither). Every hour is in exactly one group, so
$a + b + c + d = 1$.

- *Not:* $P(A) = a + c$. "Not $A$" is all the rest, $b + d = 1 - (a + c)$.
- *Or:* $P(A) + P(B) = (a + c) + (b + c) = a + b + 2c$. But "A or B" is only $a + b + c$. So one $c$ has to go.
- *Union bound:* $c$ is never negative. If you forget to subtract it, the result can only become larger.
- *And:* $c$ is a part of $a + c$.

For more than two events, add them one after the other. Each new event adds at most its own probability, so the chance that *any* of $m$ events
happens is at most the sum of their $m$ probabilities. We assumed nothing about how the events depend on each other. That makes the union bound so
useful.

If two events can never happen together, they are called **disjoint**. Then $c = 0$ and you may simply add: a die shows 1 or 2 with probability
$1/6 + 1/6 = 1/3$.

**Three uses.**

- **The easy side.** A client and the leader of its partition sit in three zones, each in a random one. How often does a byte cross a zone border? The
  *one* case without a border is easy: the same zone, $1/3$. So the answer is the rest, $1 - 1/3 = 2/3$. (Many texts write $q$ for the rest $1 - p$.)
- **Many tests.** You try 20 useless prompts, and each one has a 5% chance to look better by luck. The chance of at least one false winner is at most
  $20 \cdot 0.05 = 1$. That promises nothing. Demand $0.05 / 20 = 0.0025$ from every single test, and the total risk is at most 5%, whatever the tests have in
  common. ([Many tests at once](../inference/README.md#many-tests-at-once))
- **Ruling out cases.** A language model gives four tokens the probabilities 0.5, 0.3, 0.15 and 0.05, and you keep only the best two. Now these two
  are everything, so they must add up to 1. Divide by what is left: $0.5 / 0.8 = 0.625$ and $0.3 / 0.8 = 0.375$. This is called **renormalising**. The
  two keep their ratio 5 : 3. The same division turns any list of positive weights into probabilities.

**Careful.** *"The opposite of 'all services are up' is 'all services are down'."* No. One broken service is enough to make "all are up" false, so the
opposite is "at least one is down". The complement rule only works with the exact opposite.
([And, or, not, if-then](../logic_proof/README.md#and-or-not-if-then))

**Your turn.** A request needs the identity provider (up 99.9% of the time), the database (99.95%) and the network (99.8%). You don't know whether they fail
together. What is the worst and what is the best possible availability of the request?

<details><summary>Answer</summary>

They are down for 0.1%, 0.05% and 0.2% of the time. **Worst:** the bad times never overlap. Then they add up to 0.35% (this is the union bound), and
the request works 99.65% of the time. **Best:** the two shorter ones lie completely inside the longest one. Then only 0.2% is lost: 99.8%. A request
is never better than its worst dependency.

</details>

**Where it is used.**
[messaging: a checkout that needs five services at once](https://github.com/aman1117/system-design/blob/main/messaging/README.md#1-why-asynchronous-messaging-decoupling-buffering-load-leveling) ·
[security: why your identity provider limits your availability](https://github.com/aman1117/system-design/blob/main/security/README.md#18-when-the-security-plane-fails) ·
[evals: a lucky winner among 20 prompts](https://github.com/aman1117/ml/blob/main/evals/README.md#many-comparisons) ·
[transformer: top-k sampling renormalises](https://github.com/aman1117/ml/blob/main/transformer/README.md#10-generation-sampling-and-the-kv-cache) ·
[caching: from 99% to 98% hits doubles the database load](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point)

---

## At least one

**The question.** A search page asks 100 servers at the same time and waits for all of them. Each server is slow in 1% of the cases. What share of the
pages is slow: about 1%, about 10%, or more than half?

**Small example.** Start with 3 servers that are slow in 10% of the cases, and follow 1,000 pages.

- Server 1 is fast for 90% of the 1,000 pages: 900 have met no slow answer.
- Server 2 is fast for 90% of those 900: 810.
- Server 3 is fast for 90% of those 810: 729.

So 729 of the 1,000 pages meet no slow answer, and the other 271 meet at least one. That is 27%: much more than 10%, a little less than 30%.

**In symbols.** For $n$ servers that are each slow with probability $p$:

```math
P(\text{at least one}) = 1 - (1 - p)^n
```

"One minus the chance that it never happens." In the example: $1 - 0.9^3 = 1 - 0.729 = 0.271$. For the question: $1 - 0.99^{100} = 1 - 0.366 = 0.634$.
**63% of the pages are slow**, although 99% of all server answers are fast.

![Pages that are left after each server, and the chance of at least one slow answer for many servers](images/at_least_one.svg)

**What to look at:** on the left, every server removes 10% of what is *left*, not 10% of the start. On the right, solid lines are the formula and
dashed lines are the shortcut $np$ (explained in a moment). They agree at first and separate when $np$ comes near 1.

**Why it is true.** "At least one is slow" and "none is slow" are exact opposites, so their probabilities add up to 1 ([Not, or, and](#not-or-and)).
Counting "at least one" directly is hard: one slow, two slow, three slow, in all combinations. "None" is a single case. It is a chain of filters:
every server lets the share $1 - p$ of the remaining pages pass. After $n$ filters $(1 - p)^n$ are left.

One condition is hidden here. Server 2 must be fast for 90% *of the pages that survived server 1*. That is true if the servers are slow independently of each
other. The [next lesson](#independence-and-when-it-fails) is about this condition.

**A shortcut for rare things.** If $np$ is small, the chance of at least one is almost exactly $np$. Example: 50 writes that each fail with
probability 0.0001 give $50 \cdot 0.0001 = 0.005$. The exact value is 0.004988. Here is how good the shortcut is, with proof:

1. *It is never too small.* That is the union bound: the true value is at most $np$.
2. *It is not much too large.* $n$ servers that are each slow in the share $p$ of the pages make $np$ slow answers per page on average. This counts a
   page with $k$ slow answers $k$ times. Take away 1 for every *pair* of slow answers on the page, that is $k(k-1)/2$. What is left is 0 for $k = 0$,
   1 for $k = 1$ and $k = 2$, and 0 or less for more. So a slow page now counts at most once and a fast page not at all, and the result is at most
   the true value. And we did not take away much: two given servers are both slow with probability $p^2$, and there are fewer than $n^2/2$ pairs of
   servers. Together that is less than $(np)^2/2$.

So the true value lies between $np - (np)^2/2$ and $np$. For $np = 0.1$ the shortcut says 10%, and the truth is at least 9.5%.

In words: **for something rare, the average number of times it happens is almost the chance that it happens at all.** This also works with time. Other
programs place 400 jobs per second on 10,000 machines, so your machine gets 0.04 of them per second. If your own decision takes one second, another
job lands on your machine in the meantime with a chance of about 4%
([cluster scheduler](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#64-scheduler-architecture-throughput-and-gang-scheduling)).

If $np$ is not small, use $1 - e^{-np}$ instead. For small $p$ it is very accurate
([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). It also shows that only the product $np$ matters:

| $np$: average number of slow answers per page | 0.01 | 0.1 | 0.5 | 1 | 2 | 3 | 5 |
|---|---|---|---|---|---|---|---|
| pages with at least one slow answer | 1% | 9.5% | 39% | 63% | 86% | 95% | 99.3% |

Two values are worth remembering. A one-in-a-hundred event happens within 100 tries with probability 63%, and within 300 tries with probability 95%.

**Careful.** *"100 servers with 1% each make 100%, so every page is slow."* No: 100 times 1% is the average *number* of slow answers per page, and it
is 1. Some pages get two or three of them, so others get none. 37% of the pages are lucky.

**Your turn.** You store one of 100 request traces, chosen at random. A rare bug hits 50 requests today. How likely is it that at least one of them is
in your store? How many hits would you need for a chance of 95%?

<details><summary>Answer</summary>

$1 - 0.99^{50} = 1 - 0.605 = 0.395$, about 40%. (Here $np = 0.5$, and the table says 39%.) For 95% you need $np = 3$, so about 300 hits. That is why
good tracing systems keep *every* trace with an error, and sample only the rest.

</details>

**Where it is used.**
[estimation: why pages with 100 calls are slow](https://github.com/aman1117/system-design/blob/main/estimation/README.md#92-fan-out-amplification) ·
[search and geo: every additional shard makes slow queries more common](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#7-distributed-search-sharding-scatter-gather-global-idf-and-the-tail) ·
[estimation: losing at least one of a million chunks](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss) ·
[architecture: five hops with 0.2% each reach 1%](https://github.com/aman1117/system-design/blob/main/architecture/README.md#1-monolith-modular-monolith-microservices-what-a-boundary-costs) ·
[observability: random sampling misses the rare errors](https://github.com/aman1117/system-design/blob/main/observability/README.md#10-sampling-traces-head-vs-tail)

---

## Independence and when it fails

**The question.** Three copies of a service run side by side. Each one is down 1% of the time, and one working copy is enough. So you only have a
problem when all three are down: $0.01 \cdot 0.01 \cdot 0.01$, one minute in a million, 32 seconds per year. Would you promise that to a customer?

**Small example.** Take two copies and numbers that are easy to draw. Each copy is down for 10 of 100 hours.

- **They have nothing to do with each other.** Then copy 2 fails as often during the 10 bad hours of copy 1 as at any other time: in 10% of them. That
  is 1 hour with both down. And 1 of 100 is $0.1 \cdot 0.1$.
- **Both get their power from the same cable, and nothing else ever fails.** Then copy 2 is down in *all* 10 bad hours of copy 1. That is 10 hours
  with both down.

If you watch only one copy, the two worlds look the same: 10 bad hours of 100.

![100 hours as small squares, with independent failures and with one common cause](images/independence.svg)

**What to look at:** every small square is one hour. On the left, copy 2 (blue) fails in one of ten hours, whether copy 1 is up or down. On the right,
both have the same bad hours.

**In symbols.** Two events are **independent** if

```math
P(A \cap B) = P(A) \cdot P(B)
```

"The chance of both is the product of the two chances." In other words: knowing that $A$ happened does not change the chance of $B$. More than two events are
independent if this works for every group of them. Then $n$ copies that are each down with probability $p$ are all down with probability $p^n$.

Now add a **common cause** that takes all copies down at once, with probability $c$. In the rest of the time each copy fails on its own with probability $q$:

```math
P(\text{all } n \text{ are down}) = c + (1 - c) \cdot q^n
```

"Either the common cause strikes, or all copies fail on their own."

**Why it is true.**

- *The product.* Take $N$ hours. $A$ happens in $N \cdot P(A)$ of them. Independent means that $B$ has its usual share in these hours, too:
  $N \cdot P(A) \cdot P(B)$. Divide by $N$. Every further copy adds one more step like this, and one more factor.
- *The common cause.* Sort the hours into two groups. In the share $c$ everything is down. In the other share, $1 - c$, the copies are independent, so
  all of them are down in the part $q^n$ of it. The two groups are disjoint, so you may add.

**Back to the three copies.** Follow one million minutes, almost two years. In both rows every copy is down for 10,000 of these minutes, exactly 1%:

| The 10,000 bad minutes of each copy | All three are down | Per year |
|---|---|---|
| 10,000 of its own | $1{,}000{,}000 \cdot 0.01^3 = 1$ minute | 32 seconds |
| 9,000 of its own, and 1,000 shared with the others (a bad config push) | $1{,}000 + 0.7$ minutes | 8.8 hours |

(The 0.7: outside the bad push a copy is down in $q = 9{,}000 / 999{,}000 = 0.9$ percent of the minutes, and $999{,}000 \cdot 0.009^3 = 0.7$.)

Only a tenth of the failures has a common cause, and the result is **1,000 times worse**. A fourth copy shrinks the 0.7 to 0.007. It does not touch the 1,000.

![Time per year with all copies down, for 1 to 6 copies](images/common_cause.svg)

**What to look at:** without a common cause every new copy makes a total failure 100 times rarer (blue). With one, the line becomes flat at $c$. From
there on more copies cost money and bring nothing. `./run probability/common_cause` simulates it, and you can change the shared part.

So the important question is not "how many copies?" but "what do they share?" The rack, the power, the region, the config, the deploy, the same bug,
the same clock.

**Check your own system.** Multiply, then compare with what you counted. Two replicas were each down for 10 of 1,000 hours. If they were independent,
both would be down together for about $1000 \cdot 0.01 \cdot 0.01 = 0.1$ hours. The log says 5 hours. That is 50 times more, so there is a common
cause. Go and find it.

**Dependence can also help.** Common causes are bad if *any one* part is enough, and good if you need *all* parts. Five services that are each down
0.1% of the time break a chain 0.5% of the time if they always fail at different times, but only 0.1% if they always fail together. The same happens
in machine learning. A model reverses strings of ten digits and gets 77.5% of the digits right. With independent mistakes only $0.775^{10} = 8$
percent of the strings would be completely right. The measured value is 40%, because the mistakes sit together: some strings are perfect, others fall
apart ([attention](https://github.com/aman1117/ml/blob/main/attention/README.md#2-the-bottleneck-problem)).

**Words you will meet.**

- **Independent numbers.** Two random numbers are independent if knowing one tells you nothing about the other. Then
  [variances add](../expectation/README.md#adding-random-quantities). The reads and writes of a chat are not like that: every message is read by its
  receivers, so the reads follow from the writes.
- **i.i.d.**, *independent and identically distributed*: all draws come from the same distribution, and none influences another. Error bars of test
  scores assume it. But ten questions about the same text are not ten independent questions.
- **Conditionally independent**: independent inside each group, but often not overall. Our copies are like that: as long as no bad config is out, they
  fail independently.

**Careful.** *"They never fail at the same time, so they are independent."* The opposite is true. If $A$ excludes $B$, then knowing that $A$ happened
tells you that $B$ did not. Disjoint events depend on each other very strongly.

**Your turn.** Three security checks stop 90% of all attacks each. (a) How many of 1,000 attacks get through if the checks work independently? (b) Now 2% of the
attackers have a stolen admin token, and all three checks trust that token. How many get through?

<details><summary>Answer</summary>

(a) $1000 \cdot 0.1^3 = 1$. (b) The 20 attackers with the token pass every check. Of the other 980 about one gets through. Together: 21. A fourth
independent check would bring (a) down to 0.1, but (b) only to 20.1. Better protect the token.

</details>

**Where it is used.**
[estimation: two "redundant" servers that share one database](https://github.com/aman1117/system-design/blob/main/estimation/README.md#103-the-independence-trap-negative-control) ·
[reliability: when nines may be multiplied](https://github.com/aman1117/system-design/blob/main/reliability/README.md#1-failure-is-normal-the-arithmetic-of-staying-up) ·
[postmortems: a leap second hits every replica in the same second](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#2-linux-fleets-the-leap-second-that-spun-cpus-2012-06-30) ·
[security: three checks that trust the same header](https://github.com/aman1117/system-design/blob/main/security/README.md#1-security-is-a-design-property-threat-models-trust-boundaries-blast-radius) ·
[evals: questions from one paragraph fail together](https://github.com/aman1117/ml/blob/main/evals/README.md#clustered-standard-errors)

---

## Conditional probability

**The question.** A shared cache answers 90% of all reads. You put a small cache in front of it, inside every server, and it takes half of the reads.
The next morning the dashboard says that the hit ratio of the shared cache fell from 90% to 80%. Did you break something?

**Small example.** Follow 1,000 reads.

- **Before:** the shared cache answers 900 and the database 100.
- **After:** the small cache answers 500. These are the most popular keys, and the shared cache used to answer all of them. So 400 reads are left for
  the shared cache, and the same 100 as before go to the database.

The shared cache now answers 400 of the 500 reads that it *sees*: 80%. Nothing is broken. The number changed because the question changed, from "of
all reads" to "of the reads that missed the small cache".

![1,000 reads as a square, before and after a small cache takes half of them](images/two_caches.svg)

**What to look at:** the orange area is the same on both sides: 100 of 1,000 reads. On the right it sits in a column that is only half as wide, so it
is twice as high: 20% of the column instead of 10% of everything.

**In symbols.** Let $A$ be "the small cache missed" and $B$ "the shared cache answered". The probability of $B$ *given* $A$ is

```math
P(B \mid A) = \frac{P(A \cap B)}{P(A)} = \frac{0.4}{0.5} = 0.8
```

Read the bar as "given that" or "if we already know". (It needs $P(A) > 0$. If the small cache never misses, the shared cache sees no read at all, and
its hit ratio is 0/0.) Two more rules follow:

```math
\begin{aligned}
\text{chain rule:} \quad & P(A \cap B) = P(A) \cdot P(B \mid A) && 0.5 \cdot 0.8 = 0.4 \\
\text{total probability:} \quad & P(C) = \sum_i P(A_i) \cdot P(C \mid A_i) && 0.5 \cdot 1 + 0.5 \cdot 0.8 = 0.9
\end{aligned}
```

The chain rule says "first $A$, then $B$ given $A$". Total probability says "split into cases, weight each case by its share". Here $C$ is "some cache
answered", and the two cases are "the small cache had it" (then $C$ is certain) and "it missed" (then $C$ has the chance 0.8). The result, $P(C)$
without knowing the case, is also called the **marginal** probability.

**Why it is true.** Count $N$ reads and look only at those in which $A$ happened. There are $N \cdot P(A)$ of them. $B$ happened as well in
$N \cdot P(A \cap B)$ of them. Divide, and the $N$ cancels. (This is the renormalising from [Not, or, and](#not-or-and): $A$ becomes the new whole.)
Multiply both sides by $P(A)$ and you have the chain rule. For total probability, every read belongs to exactly one case. So the parts are disjoint
and may be added, and each part is a chain-rule product.

Independence is the special case $P(B \mid A) = P(B)$: knowing $A$ changes nothing, and the chain rule becomes the plain product.

**Longer chains.** For three events the chain rule is $P(A \cap B \cap C) = P(A) \cdot P(B \mid A) \cdot P(C \mid A \cap B)$. Every factor may use
everything that happened before it. This is how a language model scores a text, with one factor per token (the numbers are invented):

```math
P(\text{the cat sat}) = P(\text{the}) \cdot P(\text{cat} \mid \text{the}) \cdot P(\text{sat} \mid \text{the cat}) = 0.05 \cdot 0.01 \cdot 0.2 = 0.0001
```

Such products get tiny, so programs add the logarithms of the factors ([Cross-entropy and perplexity](../information/README.md#cross-entropy-and-perplexity)).

**Careful.** *"20% of customer X's requests fail, so customer X causes 20% of the errors."* These are two different questions: the chance of an error
given X, and the chance of X given an error. Take 60,000 requests with 200 errors. X sent 100 of the requests, and 20 of these failed.

- Of X's requests, $20 / 100 = 20$ percent fail.
- Of all errors, $20 / 200 = 10$ percent belong to X.

Is X special? Compare with X's share of the traffic: $100 / 60{,}000 = 0.17$ percent. X is 60 times more common among the errors than in the traffic.
This factor is called the **lift**. A lift of 1 would mean that there is no connection.

**Your turn.** A table has 1,000,000 customers. 1% live in a certain town, and 1% have the postcode of that town. A query asks for both. The query
planner multiplies 1% by 1% and expects 100 rows. How many rows come back, and which probability did the planner get wrong?

<details><summary>Answer</summary>

Whoever lives in the town has its postcode. So the chance of the postcode *given* the town is 1, not 0.01. By the chain rule:
$1{,}000{,}000 \cdot 0.01 \cdot 1 = 10{,}000$ rows, 100 times more than expected. The planner multiplied the **selectivities** (the share of rows that
passes each filter) as if the columns were independent.

</details>

**Where it is used.**
[caching: every layer changes the traffic of the next one](https://github.com/aman1117/system-design/blob/main/caching/README.md#2-where-caches-live-the-layers-from-the-browser-to-the-buffer-pool) ·
[databases: dependent columns fool the query planner](https://github.com/aman1117/system-design/blob/main/databases/README.md#3-query-execution-plans-statistics-and-joins) ·
[transformer: every row predicts the next token, given the tokens before](https://github.com/aman1117/ml/blob/main/transformer/README.md#why-the-causal-mask-makes-parallel-training--generation) ·
[observability: the lift finds the broken customer](https://github.com/aman1117/system-design/blob/main/observability/README.md#8-logs-and-wide-structured-events) ·
[notification system: the delivery funnel is a chain rule](https://github.com/aman1117/system-design/blob/main/interviews/07-notification-system.md#10-observability-and-slos)

---

## Bayes' rule with counts

**The question.** At 3 a.m. the pager rings: "error rate too high". It is a good alert. It catches 90% of all broken minutes, and in a healthy minute
it fires by mistake only 1% of the time. The service is broken in 0.1% of all minutes. How likely is it that something is really broken right now?
Write down a guess.

**Small example.** Don't calculate with percentages. Count minutes. Of 100,000 minutes (about ten weeks):

- 0.1% are broken: 100 minutes. The other 99,900 are healthy.
- The alert catches 90% of the 100 broken minutes: **90 real alerts**.
- It fires by mistake in 1% of the 99,900 healthy minutes: **999 false alerts**.
- Together it rings in 1,089 minutes. In 90 of them something is broken: $90 / 1089 = 0.083$.

The answer is **8%**. Eleven of twelve alerts are false.

![A tree of counts, and all 1,089 alerts as dots with 90 of them in red](images/alerts.svg)

**What to look at:** the two boxes with alerts at the bottom of the tree. The red one takes a large part (90%) of a small group. The yellow one takes
a small part (1%) of a huge group, and it wins by far. On the right every dot is one alert.

**In symbols.** Let $B$ be "broken" and $A$ "the alert fires". The four numbers have names:

- $P(B) = 0.001$ is the **base rate**, also called the *prior*: what you know before the alert.
- $P(A \mid B) = 0.9$ is the **hit rate**. Other names: recall, sensitivity.
- $P(A \mid \text{not } B) = 0.01$ is the **false-alarm rate**, or false-positive rate.
- $P(B \mid A)$ is what we want, the *posterior*: what you know after the alert. For alerts and classifiers it is also called
  [precision](../metrics/README.md#precision-and-recall).

```math
P(B \mid A) = \frac{P(B) \cdot P(A \mid B)}{P(B) \cdot P(A \mid B) + P(\text{not } B) \cdot P(A \mid \text{not } B)}
= \frac{0.001 \cdot 0.9}{0.001 \cdot 0.9 + 0.999 \cdot 0.01} = \frac{0.0009}{0.01089} = 0.083
```

"Real alerts divided by all alerts." Multiply every product by 100,000 and you are back at 90 and 999.

**Why it is true.** Look at the minutes that are broken *and* have an alert. The [chain rule](#conditional-probability) can count them in two orders:

$$P(B) \cdot P(A \mid B) = P(A) \cdot P(B \mid A)$$

Both sides are the same 90 minutes: 90% of the 100 broken ones, and 8.3% of the 1,089 with an alert. Divide by $P(A)$ and the left side becomes the
formula. The denominator $P(A)$, all alerts, comes from total probability: alerts in broken minutes plus alerts in healthy minutes.

**The fast way: odds.** Instead of dividing by the total, compare the two groups directly. Before the alert, broken : healthy is $100 : 99{,}900$, or
$1 : 999$. Such a comparison is called **odds**. The alert keeps 90% of the left side and 1% of the right side. So it multiplies the odds by
$0.9 / 0.01 = 90$:

```math
\underbrace{\frac{P(B \mid A)}{P(\text{not } B \mid A)}}_{\text{odds after}} = \underbrace{\frac{P(B)}{P(\text{not } B)}}_{\text{odds before}} \cdot \underbrace{\frac{P(A \mid B)}{P(A \mid \text{not } B)}}_{\text{likelihood ratio}}
\qquad\qquad \frac{90}{999} = \frac{1}{999} \cdot 90
```

The factor is called the **likelihood ratio**: how much more often the alert fires when something is broken. (Why it works: write Bayes' rule for $B$
and for "not $B$" and divide one by the other. $P(A)$ cancels.) To go back, the odds $90 : 999$ mean the probability $90 / (90 + 999) = 0.083$.

Odds make the next piece of evidence easy. A second signal of the same quality fires too, and it is
[conditionally independent](#independence-and-when-it-fails) of the first: inside the broken minutes, and also inside the healthy ones. Then multiply by
90 again: $8100 : 999$, about $8 : 1$, that is 89%. That is one reason why many alerts ask for two signals. But two alerts on the same metric are not
independent. They are one signal, seen twice.

![Share of real alerts for different base rates and false-alarm rates](images/base_rate.svg)

**What to look at:** follow the blue line. The same alert is almost useless for a service that is rarely broken and very good for one that is broken
10% of the time (91%). To make an alert better, reduce the false alarms (green, orange).

**Careful.** *"The alert is right 99% of the time, so this alert is 99% certain."* The 99% is about all minutes, and almost all of them are quiet. An
"alert" that never rings would be right in 99.9% of all minutes. When you hear "99% accurate", ask for the base rate.

**A second use: undo a skewed training set.** Only 100 of 10,000 views end in a click. To save time, you train on all 100 clicks and on one tenth of
the other 9,900 views. The model sees $100 : 990$ and learns 9.2%. That is not the real click rate. But thinning out one side changed only the odds,
by a factor of 10. So divide the odds of the model by 10: $100 : 9{,}900$, which is 1%. Every single prediction is corrected in the same way: turn it
into odds, divide by 10, turn it back.

**Your turn.** 0.1% of all posts break the rules. A classifier finds 95% of them and wrongly flags 1% of the good posts. It flags a post. How likely
is it that the post is really bad? Use 100,000 posts, then check your result with odds.

<details><summary>Answer</summary>

100 posts are bad, and 95 of them are flagged. 99,900 are good, and 999 of them are flagged. So $95 / (95 + 999) = 0.087$: about 9%. With odds:
$1 : 999$ times $0.95 / 0.01 = 95$ gives $95 : 999$, the same. Removing flagged posts automatically would be wrong 91 times out of 100.

</details>

**Where it is used.**
[content moderation: which false-alarm rate allows automatic removal?](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#62-classifiers-and-thresholds-per-policy) ·
[recommendations: correcting predictions after thinning out the data](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#62-multi-stage-ranking-re-ranking-and-the-latency-budget) ·
[reliability: all servers look sick. Is it the fleet or the check?](https://github.com/aman1117/system-design/blob/main/reliability/README.md#12-graceful-degradation-fallbacks-and-health-checks) ·
[fraud detection: no complaint yet. Is the payment good?](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#62-point-in-time-correct-training-data-and-the-bias-of-late-labels)

Next step: [Updating beliefs with data](../inference/README.md#updating-beliefs-with-data) does the same for a whole range of possible values.

---

## The birthday problem

**The question.** Every event gets a random 64-bit id. There are $2^{64} \approx 1.8 \cdot 10^{19}$ different ones. After how many events is it more
likely than not that two of them have the same id? Guess the order of magnitude.

**Small example.** Make the numbers small: 4 people and 7 days of the week. How likely is it that two of them were born on the same weekday? The
opposite is easier: all days are different.

- Person 1 can have any day.
- Person 2 must avoid 1 day: $6/7$.
- Person 3 must avoid 2 days: $5/7$.
- Person 4 must avoid 3 days: $4/7$.

All different: $\frac{6}{7} \cdot \frac{5}{7} \cdot \frac{4}{7} = \frac{120}{343} = 0.35$. So two of the four share a weekday with probability 65%,
although there are more days than people. In the famous version, 23 people and 365 days give 51%.

**In symbols.** Draw $n$ values at random from $N$ equally likely ones.

```math
P(\text{all different}) = \left(1 - \frac{1}{N}\right)\left(1 - \frac{2}{N}\right) \cdots \left(1 - \frac{n-1}{N}\right) \approx e^{-n^2/(2N)}
\qquad
P(\text{collision}) \approx 1 - e^{-n^2/(2N)}
```

"Every new value must avoid all values before it." (The short form is good when $n$ is much smaller than $N$. For only a few values, take the exact
number of pairs, $n(n-1)/2$, instead of $n^2/2$.) As long as $n^2/(2N)$ is small, it is itself the chance of a collision. The chance reaches 50% at
$n \approx 1.18 \sqrt{N}$.

So the answer to the question is $1.18 \cdot 2^{32}$, about **5 billion** events. By then you have used only one in 3.6 billion of the possible ids.

![23 people with all their pairs, the birthday curve, and collisions of random ids](images/birthday.svg)

**What to look at:** on the left the reason: 23 people are few, but their 253 pairs are many. In the middle the exact curve. On the right random ids on
[log scales](../exponents_logs/README.md#log-scales-and-log-log-plots): ten times more ids make a collision 100 times more likely.

**Why it is true.** *The idea:* count pairs, not people. $n$ values form $n(n-1)/2$ pairs, and each pair is equal with probability $1/N$. The product
of the two is the average number of equal pairs ([Linearity of expectation](../expectation/README.md#linearity-of-expectation)):

$$x = \frac{n(n-1)}{2N}$$

For 23 people, $x = 253/365 = 0.693$. Twice as many ids form four times as many pairs. That is why trouble starts at the square root of $N$.

*The proof* puts the chance of a collision between two limits.

1. *At most* $x$. That is the [union bound](#not-or-and), added up over all pairs.
2. *At least* $1 - e^{-x}$. For every number $t$ we have $1 - t \le e^{-t}$: the curve $e^{-t}$ bends upward and touches the straight line $1 - t$ at
   $t = 0$, so it never falls below the line ([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). Replace every
   factor of the product by such a power. Powers are multiplied by adding their exponents, and $1 + 2 + \dots + (n-1) = n(n-1)/2$
   ([Adding 1 + 2 + ... + n](../sequences_sums/README.md#adding-1--2----n)). So the chance that all are different is at most $e^{-x}$.

For 23 people this gives a chance between 50.0% and 69.3%. The exact value is 50.7%. While $x$ is small, both limits are almost equal, so you can
simply use $x$. When $x$ is not small, the lower limit is the good one: each $t$ is at most $n/N$, which is tiny, and for a tiny $t$ the numbers
$1 - t$ and $e^{-t}$ are almost the same (0.99 and 0.99005 for $t = 0.01$). For 23 people even all 22 factors together are only 1.5% apart (0.493 and
0.500), and at the 50% point of a larger $N$ it is still less. So for the 50% point solve $1 - e^{-x} = 1/2$. That means $x = \ln 2 = 0.69$, so
$n^2 \approx 2 \cdot 0.69 \cdot N$ and $n \approx 1.18 \sqrt{N}$.

| Random bits | 50% chance of a collision at | One in a million at |
|---|---|---|
| 32 | 77,000 ids | 93 ids |
| 64 | 5.1 billion | 6.1 million |
| 122 (UUID version 4) | $2.7 \cdot 10^{18}$ | $3.3 \cdot 10^{15}$ |
| 256 (SHA-256) | $4.0 \cdot 10^{38}$ | $4.8 \cdot 10^{35}$ |

A rule to remember: with $b$ random bits, collisions become likely near $2^{b/2}$ values. The last row is why a hash may stand for the data itself:
when two SHA-256 values are equal, you can treat the contents as equal.

**Careful.** *"Then one of the other 22 people probably has my birthday."* No. For *your* birthday only the 22 pairs with you count:
$1 - (364/365)^{22} = 0.059$. "Does another key share the slot of *this* key?" is a question about one value, and its answer is about $1 - e^{-n/N}$.
"Do any two keys share a slot?" is a question about all pairs.

**Two random draws.** If the values are not equally likely, two draws are equal with probability $p_1^2 + p_2^2 + \dots$. That is never less than
$1/N$ (the mean of squares is at least the [square of the mean](../expectation/README.md#jensens-inequality)), so a bad hash function collides even
earlier. For a yes/no choice, two independent draws are *different* with probability $2p(1-p)$. Example: an experiment puts half of the users into
group B with a salted hash. A new salt means a new draw for everybody, and $2 \cdot 0.5 \cdot 0.5 = 0.5$ of the users change their group.

**Your turn.** A link shortener creates 10 million codes with 7 random characters. The alphabet has 62 characters, and $62^7 = 3.5 \cdot 10^{12}$. How
many pairs of equal codes do you expect? How many characters do you need to get below one in 1,000?

<details><summary>Answer</summary>

$x = n^2 / (2N) = 10^{14} / (7 \cdot 10^{12}) = 14$ equal pairs. Every additional character divides $x$ by 62: 8 characters give 0.23, 9 give 0.0037
and 10 give 0.00006. So you need 10 characters. Or you keep 7, and the database refuses a code that exists already.

</details>

**Where it is used.**
[partitioning: random ids without a central counter](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#12-unique-ids-without-a-central-counter) ·
[probabilistic: 64-bit hashes instead of whole URLs](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#2-hashing-the-raw-material) ·
[security: how many messages one key may encrypt](https://github.com/aman1117/system-design/blob/main/security/README.md#11-cryptography-for-system-designers-hash-mac-signature-aead) ·
[blob storage: the hash of a chunk is its name](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#8-content-addressing-and-deduplication) ·
[feature flags: what a new salt does to the users](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#61-evaluation-semantics-and-deterministic-bucketing)

---

## Balls into bins

**The question.** An index finds 1,000 rows for your query. They are scattered at random over a table of 1,000 pages. How many different pages must
the database read? All 1,000?

**Small example.** Take 3 rows and 3 pages. Each row can be on page 1, 2 or 3, so there are $3 \cdot 3 \cdot 3 = 27$ equally likely ways:

| Pages that hold a row | Ways |
|---|---|
| 3 (one row on each page) | $3 \cdot 2 \cdot 1 = 6$ |
| 1 (all rows on one page) | 3 |
| 2 | the rest: $27 - 6 - 3 = 18$ |

The average is $(6 \cdot 3 + 18 \cdot 2 + 3 \cdot 1) / 27 = 57/27 = 2.11$ pages. So 0.89 pages stay unread on average. The perfectly even case, one
row on every page, happens in only 6 of 27 ways: 22%.

**In symbols.** The general picture: throw $n$ balls (rows, keys, requests) at random into $m$ bins (pages, slots, servers).

```math
\begin{aligned}
\text{average number of empty bins} &= m \left(1 - \frac{1}{m}\right)^{n} \approx m \, e^{-n/m} \\
\text{average number of used bins} &= m - m \left(1 - \frac{1}{m}\right)^{n}
\end{aligned}
```

"One ball misses a given bin with probability $1 - 1/m$, all $n$ balls miss it with that number to the power $n$, and there are $m$ bins." In the
example: $3 \cdot (2/3)^3 = 8/9 = 0.89$ empty pages. (The short form with $e$ needs many bins. For 3 pages it would say 1.1.) For the question:
$1000 \cdot 0.999^{1000} = 368$ pages are not touched, so the database reads **632 pages**. In databases the second line is called *Cardenas'
formula*.

The same picture under other names:

| Balls | Bins | What you want to know |
|---|---|---|
| rows of a query | pages of a table | how many pages to read |
| online members of a group | gateways | how many copies of a message |
| changed keys | leaves of a hash tree | how many leaves to send |
| updates during a copy | rows of the table | how many rows are out of date |
| bits set by all keys | bits of a [Bloom filter](../sketches/README.md#bloom-filters) | how many bits are still 0 |

![A throw of 50 balls into 50 bins, and the number of servers that were hit after more and more requests](images/bins.svg)

**What to look at:** on the left a real throw. 18 of 50 bins get nothing, and one bin gets four balls. On the right 100 servers: after 100 requests
only 63 of them were hit, and the last one waits for more than 500.

**Why it is true.** Look at one bin. "At least one ball" is the opposite of "every ball misses it", exactly as in [At least one](#at-least-one) with
$p = 1/m$. So the bin is empty in the share $(1 - 1/m)^n$ of all throws, here 0.368. Now repeat the whole throw 1,000 times. *Each* of the 1,000 pages
is empty in 368 of the throws. Add this up over all pages: 368,000 empty pages in 1,000 throws, that is 368 per throw. It does not matter that the
bins influence each other. ([Linearity of expectation](../expectation/README.md#linearity-of-expectation) says this in general.)

The share of empty bins depends almost only on $n/m$, the average number of balls per bin (the *load factor* of a hash table):

| Balls per bin, $n/m$ | 0.5 | 1 | 2 | 3 | 5 |
|---|---|---|---|---|---|
| empty bins | 61% | 37% | 14% | 5% | 0.7% |

**How full is the fullest bin?** With 1,000 balls in 1,000 bins the average is 1, but the fullest bin holds 5 or 6 balls in 90% of all throws. More
than 7 are rare, and the union bound shows why. A given bin holds at least $k$ balls only if there is a group of $k$ balls that all land in it. There
are at most $n^k / k!$ groups of this size ("k factorial", $k! = 1 \cdot 2 \cdots k$; see
[Choices: combinations](../counting/README.md#choices-combinations)), and each lands there with probability $1/m^k$. For $n = m$ that is at most
$1/k!$ for one bin and $m/k!$ for all bins together. For $k = 8$: $1000 / 40320 = 0.025$.

With many balls per bin, the counts spread by about $\sqrt{n/m}$ around the average. (For one bin, every ball counts 1 with probability $1/m$ and 0
otherwise. That number has a variance of almost $1/m$, and [variances add](../expectation/README.md#adding-random-quantities): $n/m$ for $n$ balls.) 1,000
writes on 16 partitions give $62.5 \pm 8$, and the busiest partition gets about 77: 23% more than its fair share. With 100,000 writes it gets only 2%
more. So "random" becomes even, but only for large numbers.

**How long until every bin is hit?** When $j$ bins are still empty, a ball hits one of them with probability $j/m$. Something with probability $j/m$
takes $m/j$ tries on average ([Geometric: waiting for a success](../distributions/README.md#geometric-waiting-for-a-success)). Add up all the waits,
from $m$ empty bins down to one:

$$\frac{m}{m} + \frac{m}{m-1} + \dots + \frac{m}{2} + \frac{m}{1} = m\left(1 + \frac{1}{2} + \dots + \frac{1}{m}\right) \approx m (\ln m + 0.58)$$

For 3 pages: $1 + 1.5 + 3 = 5.5$ rows. For 100 servers: 519 requests, and the last server alone takes 100 of them. This is the **coupon collector**
problem: the last picture of a collection is the hard one. (The sum: [Harmonic sums](../sequences_sums/README.md#harmonic-sums).)

**Ranges instead of balls.** A range of length $w$ that starts at a random place touches $w/b + 1$ bins of width $b$ on average: the bin where it
starts, plus one for every border inside the range, and $w/b$ borders lie inside it on average.

`./run probability/buckets --keys 1000 --slots 1000` simulates the throw. Change the numbers.

**Careful.** *"A good hash function spreads the keys evenly."* It spreads them *randomly*, and that is not the same. With as many keys as slots, more
than a third of the slots stay empty. If you need even bins, you must count, or look before you place a ball
([Two choices](../sketches/README.md#two-choices)).

**Your turn.** Two copies of a database differ in 3,000 random keys. To find them, the keys are hashed into 1,024 groups, and every group that
contains a difference is sent as a whole. How many groups are sent on average?

<details><summary>Answer</summary>

$1024 \cdot (1023/1024)^{3000} = 55$ groups stay clean, so 969 of 1,024 are sent: almost everything. With $n/m = 2.9$ balls per bin only 5% of the
bins are empty. You need many more groups than differences.

</details>

**Where it is used.**
[databases: how many pages do random rows touch?](https://github.com/aman1117/system-design/blob/main/databases/README.md#2-indexes-from-read-every-page-to-read-four-pages) ·
[replication: comparing two copies with a hash tree](https://github.com/aman1117/system-design/blob/main/replication/README.md#anti-entropy-with-merkle-trees-hours-to-days) ·
[networking: copies of a group message](https://github.com/aman1117/system-design/blob/main/networking/README.md#14-scaling-websockets-connection-servers-pubsub-fan-out-reconnect-storms) ·
[networking: the fullest server, and how two choices help](https://github.com/aman1117/system-design/blob/main/networking/README.md#8-the-power-of-two-choices-and-why-least-loaded-herds) ·
[partitioning: why the busiest partition gets 8% and not 6.25%](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#2-partition-by-key-range)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "It works or it doesn't, so it is 50:50." | The two cases are not equally likely. | Count only cases that happen equally often. |
| "5% and 8% downtime make 13%." | Shared bad hours are counted twice. | Subtract the overlap. The sum is only an upper limit. |
| "100 calls at 1% make 100%." | Some pages get two slow answers, others none. | $1 - 0.99^{100}$, about 63%. |
| "Three copies at 99% fail once in a million." | A small common cause is 1,000 times stronger. | Multiply only independent chances. Ask what the copies share. |
| "Most errors come from X, so most of X's requests fail." | X may simply send most of the traffic. | "A given B" and "B given A" are different questions. |
| "The alert is 99% accurate, so it is almost certainly real." | Healthy minutes are 999 times more common. | Count real and false alerts. The base rate decides. |
| "There are $2^{64}$ ids, so two are never equal." | The number of *pairs* grows with the square. | Collisions start near the square root of $N$. |
| "A good hash fills all slots evenly." | Random is not even: 37% stay empty at $n = m$. | Use the formulas for empty and crowded bins. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A page calls 20 services, each one slow in 2% of the cases, independently. All are fast with probability
$0.98^{20} = 0.668$. How likely is at least one slow answer?

<details><summary>Answer</summary>

$1 - 0.668 = 0.332$: a third of all pages.

</details>

**2.** *(Finish the last two steps.)* Of 100,000 payments 300 are fraud. A rule catches 80% of the fraud: 240 payments. It also flags 1% of the 99,700
good payments: 997. So the rule flags … payments in total, and … % of them are fraud.

<details><summary>Answer</summary>

$240 + 997 = 1{,}237$ flagged payments, and $240 / 1237 = 0.194$. Only 19% are fraud, although the rule sounds precise. Fraud is rare, so the small
error on the many good payments wins.

</details>

**3.** You call an LLM provider, and if it fails you call a second one. Each fails in 0.5% of all calls. Your log says that both fail in 0.1% of all
calls. What would independence predict? If the first one has just failed, how likely is it that the second one fails too?

<details><summary>Answer</summary>

Independence predicts $0.005 \cdot 0.005 = 0.000025$, which is 0.0025%. The log shows 40 times more. Given a failure of the first, the second fails
with probability $0.1 / 0.5 = 0.2$: one in five instead of one in 200. Look for the common cause: the same cloud region, the same model behind both,
or a request that is too long for both.

</details>

**4.** *(Needs [Logarithms](../exponents_logs/README.md#logarithms).)* Every shard is slow in 1% of the cases. For how many shards is half of all queries slow?

<details><summary>Answer</summary>

$0.99^n = 0.5$. Take logarithms: $n = \ln 0.5 / \ln 0.99 = 69$ shards. (The shortcut: $1 - e^{-x} = 0.5$ at $x = 0.69$, and $x = n \cdot 0.01$.)

</details>

**5.** A model solves 30% of the tasks in one try. You give it 20 tries for each task and count a task as solved if at least one try is right. What
does the formula promise? In real tests the gain is much smaller. Why?

<details><summary>Answer</summary>

$1 - 0.7^{20} = 0.999$. But the tries at one task are not independent. Some tasks the model solves almost always, others almost never, and a new try
does not change that. The 30% is an average over easy and hard tasks. The formula is right *inside* one task, with the success rate of that task
([evals: pass@k](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance)).

</details>

**6.** Sampling keeps the three best tokens out of four with the probabilities 0.4, 0.3, 0.2 and 0.1. What are the new probabilities?

<details><summary>Answer</summary>

What is left adds up to 0.9. Divide: 0.444, 0.333 and 0.222. They add up to 1 again, and the ratios 4 : 3 : 2 are unchanged.

</details>

**7.** *(Needs [Choices: combinations](../counting/README.md#choices-combinations).)* Every customer gets 2 of 8 workers at random. One customer sends
poisoned requests and kills both of his workers. How likely is it that you lose *both* of yours? How likely is it that you lose at least one?

<details><summary>Answer</summary>

There are $8 \cdot 7 / 2 = 28$ equally likely pairs, and one of them is his: $1/28 = 3.6$ percent. "At least one" is the opposite of "none". You share
none if your pair comes from the other 6 workers: $6 \cdot 5 / 2 = 15$ pairs. So $1 - 15/28 = 13/28 = 46$ percent. With 100 workers and 5 per customer
the first number drops below one in 75 million
([shuffle sharding](https://github.com/aman1117/system-design/blob/main/reliability/README.md#14-cells-shuffle-sharding-and-static-stability)).

</details>

**8.** A crawler stores a 64-bit fingerprint for each of 10 billion URLs and skips a URL when its fingerprint is known. How many pairs of different
URLs share a fingerprint? Is that a problem?

<details><summary>Answer</summary>

$n^2 / (2N) = 10^{20} / (2 \cdot 1.84 \cdot 10^{19}) = 2.7$ pairs. About three pages out of ten billion are skipped by mistake. A crawler can live
with that. A bank could not, and would use 128 or 256 bits.

</details>

**9.** A tracing system keeps every trace with an error (1.5% of all traces) and 1% of the others. What share of all traces does it store? What share
of the stored ones has an error?

<details><summary>Answer</summary>

Two cases, weighted by their share: $0.015 \cdot 1 + 0.985 \cdot 0.01 = 0.02485$, so 2.5% are stored. Turn it around: $0.015 / 0.02485 = 0.60$. 60% of
the stored traces have an error. Don't read the error rate of your service from the store.

</details>

**10.** A message goes to 50 people who are online. They are connected to 200 gateways at random. To how many gateways must the message be copied, on average?

<details><summary>Answer</summary>

Used bins: $200 - 200 \cdot (199/200)^{50} = 200 - 155.7 = 44.3$. A little less than 50, because some gateways hold two of the people.

</details>

**11.** Two servers each pick a random waiting time between 150 and 300 ms. How likely is it that the two times are less than 15 ms apart? (Hint: draw
a square with one time on each side.)

<details><summary>Answer</summary>

All pairs of times form a square of 150 by 150. The pairs that are at least 15 ms apart form two triangles in its corners, with sides of
$150 - 15 = 135$. Together their area is $135^2$. So the chance is $1 - 135^2/150^2 = 1 - 0.81 = 0.19$. This is why
[Raft](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election) needs a range of waiting times that
is many times longer than one message takes: two servers that wake up almost together split the votes.

</details>

**12.** *(Explain it.)* A colleague says: "Our alert is broken. It has a false-alarm rate of only 1%, but nine of ten pages were false." Answer in
three sentences.

<details><summary>One possible answer</summary>

The alert does exactly what it promises: it fires in 1% of the healthy minutes. But almost all minutes are healthy, so 1% of them is more than all
broken minutes together. If we want fewer false pages, we must lower the 1%, for example by asking for two independent signals, not catch more
outages.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What does "a request is slow with probability 1%" mean, and how do you get the number?</summary>

Of many requests about one in 100 is slow, and the share settles at 1% as you count more of them. You get it by measuring (slow requests divided by
all requests), or by counting equally likely cases if the situation is symmetric, as with a hash or a random choice.

</details>

<details><summary>2. When may you add probabilities, and when may you multiply them?</summary>

Add for "or" if the events can't happen together. Otherwise subtract the overlap, or keep the sum as an upper limit (the union bound). Multiply for
"and" if the events are independent. Otherwise use the chain rule: the first one times the second one *given* the first.

</details>

<details><summary>3. Every backend has a good p99. Why is the page still slow so often?</summary>

The page waits for all backends. If each of 100 calls is slow with probability 1%, no call is slow only with probability $0.99^{100} = 0.37$. So 63%
of the pages contain a slow call. Ask fewer backends, send a second request when the first one is slow, or answer without the last ones.

</details>

<details><summary>4. A vendor says: "Two replicas with 99.9% each give 99.9999%." What do you ask?</summary>

What do they share? The product only holds for independent failures. If only a tenth of the downtime has a common cause (power, network, config,
deploy, a bug), both are down 0.01% of the time, and the pair has 99.99%. That is 100 times more downtime than promised, and a third replica does not
change it.

</details>

<details><summary>5. An alert finds 95% of all problems and has a false-positive rate of 1%. Why do people start to ignore it?</summary>

Because problems are rare. If 0.1% of the minutes are bad, then of 100,000 minutes 95 alerts are real and 999 are false: 9% are real. The way out is a
much lower false-positive rate (two signals, longer windows), or alerts only where problems are common.

</details>

<details><summary>6. May I use random 64-bit numbers as ids?</summary>

For a few million: yes, the chance of a collision is below one in a million. For a billion it is 2.7%, and at 5 billion it is 50%, because $n$ ids
form $n^2/2$ pairs. For large systems use 122 random bits or more, or ids that contain a time and a machine number.

</details>

<details><summary>7. You hash one million keys into one million buckets. What do you see?</summary>

About 37% of the buckets are empty ($1/e$), 37% hold one key, and the rest hold two or more. The fullest one holds about 8 or 9. Random is not even. A
hash table must handle collisions from the start, and a system with a hard limit per bucket needs a safety margin.

</details>

<details><summary>8. How does a language model get the probability of a whole text?</summary>

With the chain rule: the probability of the first token, times the probability of the second one given the first, and so on. Each factor is one output
of the model. Because the product is tiny, you add the logarithms instead. The training loss is minus their average.

</details>

<details><summary>9. All 200 servers fail their health check at the same moment. What do you think first?</summary>

That the check is broken, or something that all servers share. 200 independent failures in the same moment are practically impossible, so there is a
common cause. Compare the odds: if bad checks are deployed 20 times as often as the whole fleet fails, then the odds are 20 : 1 for the check. That is
why some load balancers keep sending traffic when *everything* looks sick.

</details>

## Resources

- [3Blue1Brown: The medical test paradox, and redesigning Bayes' rule](https://www.youtube.com/watch?v=lG4VkPoG3ko): the odds form of this module, in
  moving pictures.
- [Seeing Theory: Compound Probability](https://seeing-theory.brown.edu/compound-probability/index.html): sets and conditional probability to play
  with (Brown University).
- [Harvard Statistics 110](https://www.youtube.com/playlist?list=PL2SOU6wwxB0uwwH80KTQ6ht66KWxbzTIo), lectures 1–5: counting, birthdays, conditional
  probability, with proofs.
- [Jeff Preshing: Hash collision probabilities](https://preshing.com/20110504/hash-collision-probabilities/): the birthday problem for programmers,
  with a table for 32, 64 and 160 bits.
- [Google SRE Workbook: Alerting on SLOs](https://sre.google/workbook/alerting-on-slos/): how to build alerts whose pages are mostly real.
- Next in this repo: [Averages and spread](../expectation/README.md), then [Distributions](../distributions/README.md).
