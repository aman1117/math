# Random numbers and simulation

A program only follows rules: the same input gives the same output. Still, programs shuffle training data, draw the next word of a text,
wait a random time before they try again, and play through thousands of crashes to see what breaks. All of this starts with one number, the
**seed**, and a calculation that makes "random" numbers out of it.

This module shows how that calculation works, how to turn its numbers into any kind of chance you need, how to **prove** that a shuffle or a
sample is fair, and how to use random numbers to answer questions for which you have no formula.

**After this module** you can say exactly what a seed is, draw weighted choices and waiting times from plain random numbers, and shuffle and
sample without favouring anybody. You can estimate a probability by trying and say how wrong the estimate is, play a queue event by event,
and explain top-p, speculative decoding and jitter.

**Before you start:** you need [remainders](../number_theory/README.md#remainders-and-modular-arithmetic), the
[uniform](../distributions/README.md#uniform) and the [exponential](../distributions/README.md#exponential-waiting-without-memory)
distribution, and [the standard error](../averages_tails/README.md#the-standard-error). Quick test: if "38 divided by 16 leaves the
remainder 6" and $e^{-6.9/10} \approx 0.5$ make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Seeds and pseudo-random numbers](#seeds-and-pseudo-random-numbers) | What is a seed, and why does every run print the same "random" numbers? |
| [Making any distribution from uniform numbers](#making-any-distribution-from-uniform-numbers) | The generator only gives numbers between 0 and 1. How do I get waiting times and weighted choices? |
| [Shuffles and fair samples](#shuffles-and-fair-samples) | How do I mix a list so that every order is equally likely? |
| [Monte Carlo](#monte-carlo) | How do I find a probability without a formula, and how wrong am I? |
| [Simulating events in time](#simulating-events-in-time) | How can a laptop play ten seconds of a cluster in a few milliseconds? |
| [Sampling from a model](#sampling-from-a-model) | How does a language model choose its next word? |
| [Jitter](#jitter) | Why should clients wait a *random* time before they try again? |

| File | What it shows |
|---|---|
| `seed_visual.cpp` | **Step by step in your terminal:** from one seed to a die, a lottery, a shuffle, a sentence, a probability and a queue. Press Enter for each step. |
| `fair_or_not.cpp` | Goes through *every* possible run of a shuffle, a sample and a remainder and counts the results. Change the number of items. |
| `retry_crowd.cpp` | 1,000 clients want to come back at the same moment. Compare five waiting rules, change the crowd and the server. |
| `samplers.hpp` | Every sampler of this page in a few lines. The other programs use it. |
| `events.hpp` | A clock that jumps from event to event, with a queue and a crowd that run on it. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module randomness`). |
| `randomness_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first three lessons in order, because everything else uses them. Then the others in any order. Run
`./run randomness/seed_visual` after the third lesson. The [table at the end](#which-sampler-one-table) is the summary.

---

## Seeds and pseudo-random numbers

**The question.** The system-design repo lets servers crash, messages get lost and timers run out at random moments. Still, its READMEs
promise that you will see exactly the numbers on the page. How can something be random and come out the same every time? People answer: "it
uses a seed". So what *is* a seed?

**Small example.** A program cannot throw a die. It can only calculate. So it takes the last number, applies a fixed rule, and calls the
result the next "random" number. Here is a complete generator. Its rule is: *multiply by 5, add 3, divide by 16 and keep the remainder.*

For the first step there is no last number yet, so somebody has to choose one. **This starting number is the seed. That is all a seed is.**
Take 7:

| Last number | times 5, plus 3 | remainder after dividing by 16 |
|---|---|---|
| 7 (the seed) | 38 | **6** |
| 6 | 33 | **1** |
| 1 | 8 | **8** |
| 8 | 43 | **11** |
| 11 | 58 | **10** |

The generator says 6, 1, 8, 11, 10. That looks mixed. Now start again:

- **With the same seed, 7:** 6, 1, 8, 11, 10. Of course. It is the same calculation.
- **With another seed, 2:** 13, 4, 7, 6, 1. Other numbers.

Look at the second list again. After 13 and 4 comes 7, and from there on it repeats the first list. There are only 16 possible numbers, and
the rule walks through all of them in one big circle. Another seed does not change the rule. It only changes the place on the circle where
you start.

![A circle of 16 numbers with two starting points, and pairs of neighbours for two generators](images/seed_circle.svg)

**What to look at:** left, both seeds walk along the same circle. In the middle, every dot is a number together with the one after it: with
the tiny rule all dots lie on a few straight lines, so you can *see* the rule. On the right the same picture for a real generator: no
pattern.

**In symbols.** Let $x_0$ be the seed and $x_1, x_2, \dots$ the numbers:

```math
x_{n+1} = (a \, x_n + c) \bmod m \qquad\qquad u_n = \frac{x_n}{m}
```

"The next number is a times the last one plus c, modulo m." *Modulo m* means: keep the remainder after dividing by m. Here $a = 5$, $c = 3$,
$m = 16$ and $x_0 = 7$. Most programs want a number between 0 and 1, so divide by m: the 6 becomes $u_1 = 6/16 = 0.375$. The result can be 0
but never 1. Numbers that look random but come from a rule are called **pseudo-random** ("pseudo" means "not really").

**The real one.** `Random` in `common/random.hpp` works in the same way, only bigger:

```cpp
Random rng(42);       // 42 is the seed
rng.randint(1, 6);    // one throw of a die
```

| Seed | Ten throws |
|---|---|
| 42 | 6 1 1 6 3 2 2 2 6 1 |
| 42 again | 6 1 1 6 3 2 2 2 6 1 |
| 43 | 1 3 6 2 4 3 6 6 1 4 |

It is called the **Mersenne Twister** (C++ has it as `std::mt19937`). It remembers 624 numbers of 32 bits instead of one, and the seed fills
them all with a rule much like ours. Its circle has $2^{19937} - 1$ steps, a number with 6,002 digits. Two seeds start so far apart that in
practice their paths never meet.

**Why it is true** that the same seed always gives the same numbers, on every computer. It is a proof by
[induction](../logic_proof/README.md#induction), one number after the other:

1. Both runs start with the same $x_0$, the seed.
2. If both runs have the same $x_n$, both calculate $5 x_n + 3$ and take the same remainder. A calculation has only one result. So they also
   have the same $x_{n+1}$.

Nothing else goes into the rule: no clock, no temperature, no luck.

**The same proof has a dark side.** Two servers run the same program and are in the same situation. Then they do the same, again and again.
Both want to be the leader, both ask for votes at the same moment, nobody gets a majority, both wait equally long, both ask again. In the
consensus module 139 of 200 such elections had no leader after 10 seconds. When every server waited a *random* time between 150 and 300 ms,
all 200 found one. Say that two servers toss a coin in every round, "now" or "later". They block each other only if both coins agree, and
ten times in a row that happens with probability $(1/2)^{10} \approx 0.001$. This is called **symmetry breaking**. It works only if the
servers have *different* seeds. A neural network needs it too: if all weights start at 0, all neurons of a layer learn the same.

**So what do I do with the seed?**

| You want | The seed |
|---|---|
| the same run again: a README, a test, a bug | Write it down. The crash that came with seed 17 comes again with seed 17. |
| to know whether a result was luck | Take several seeds. Report the mean and the standard deviation. |
| to compare two versions fairly | Give both the same seeds, so that both have the same luck ([common random numbers](../inference/README.md#less-noise-pairs-strata-and-control-variates)). |
| identical machines that must not act together | Give every machine its own. |
| a password, a key, a session token | Use none. Ask the operating system for random bytes. |

The last line matters. Whoever has seen 624 outputs in a row of the Mersenne Twister can calculate all later ones (`randomness_check.cpp`
does it). And a seed that can be guessed is as bad: in 1999 an online poker program used the milliseconds since midnight as the seed of
every shuffle. A day has only 86,400,000 of them. A security team
[calculated the cards of all players](https://catless.ncl.ac.uk/Risks/20/56) during the game.

**One run is one throw of a die.** Repeating an experiment with other seeds is called **replication**. An RNN was trained three times on a
memory task, each time with another seed. It reached 100%, 24% and 87%, where blind guessing gives 25%. After the first run alone you would
say "solved", after the second alone "hopeless". Together: mean 70%, standard deviation 41 points. That is written
$\bar{x} \pm s = 70 \pm 41$, and it means: we don't know yet. An LSTM with better starting values reached 100%, 100% and 100%. *That* is a
result.

**Careful.** Two wrong ideas:

- *"I train with 20 seeds and report the best one."* Then you report your luck. Report the mean and the spread of all 20.
- *"The numbers look mixed, so the generator is good."* Write down whether the numbers of the tiny generator are even or odd: even, odd,
  even, odd, for ever. (If $x$ is even, $5x + 3$ is odd, and the other way round. Taking away multiples of 16 changes nothing.) A coin made
  with `x % 2` would be no coin. Real generators must pass long lists of such tests.

**Your turn.** The rule is now: *multiply by 5, add 1, divide by 8 and keep the remainder.* (a) Which four numbers follow the seed 3? (b) A
friend starts with the seed 6. What do his numbers have to do with yours? (c) A rule like this knows only 8 different numbers. Why must it
repeat itself after 8 steps at the latest?

<details><summary>Answer</summary>

(a) $16 \to 0$, $1 \to 1$, $6 \to 6$, $31 \to 7$: the numbers are 0, 1, 6, 7. (b) $31 \to 7$, $36 \to 4$, $21 \to 5$, $26 \to 2$, so he gets
7, 4, 5, 2. Your list passes through 6 too, and from there on it is the same as his. (c) The seed and the next 8 numbers are 9 numbers with
only 8 possible values, so two of them are equal ([pigeonhole principle](../counting/README.md#the-pigeonhole-principle)). And after equal
numbers everything is equal, because the next number depends only on the last one.

</details>

**Where it is used.**
[consensus: equal timeouts often find no leader, random ones do](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election) ·
[lstm: the same training with three seeds](https://github.com/aman1117/ml/blob/main/lstm/README.md#6-the-key-experiment-remembering-across-a-long-gap) ·
[evals: how much another seed changes the score](https://github.com/aman1117/ml/blob/main/evals/README.md#7-comparing-two-models-paired-tests-and-how-many-examples-you-need) ·
[projects: failures on a schedule that can be replayed](https://github.com/aman1117/system-design/blob/main/projects/README.md#1-the-rules) ·
[networking: many balancers that all choose the same server](https://github.com/aman1117/system-design/blob/main/networking/README.md#8-the-power-of-two-choices-and-why-least-loaded-herds)

---

## Making any distribution from uniform numbers

**The question.** You want to test a cache with realistic traffic. Half of the requests ask for page A, 30% for page B and 20% for page C.
The time between two requests should be random too: 10 ms on average, often shorter, sometimes much longer. But the generator gives you only
one kind of number: between 0 and 1, all equally likely. How do you get from there to pages and to waiting times?

**Small example.** Take a ruler of length 1 and lay the three shares end to end:

| Page | A | B | C |
|---|---|---|---|
| share | 0.5 | 0.3 | 0.2 |
| piece of the ruler | 0 to 0.5 | 0.5 to 0.8 | 0.8 to 1 |

Put a random number on the ruler and read off the page. The tiny generator with the seed 7 gives 6, 1, 8, 11, 10. Divided by 16 that is
0.375, 0.0625, 0.5, 0.6875 and 0.625. So the pages are A, A, B, B, B. (0.5 belongs to B: every piece owns its left end, but not its right
end.)

The right ends 0.5, 0.8 and 1 are running totals. So the recipe is: **draw $u$, then go along the running total until it is larger than
$u$.**

**In symbols.** The running total is the [cumulative curve](../distributions/README.md#probabilities-densities-and-cumulative-curves)
$F(x)$, the share of the values that are at most $x$. We read it backwards. If $U$ is a random number between 0 and 1, then

```math
X = F^{-1}(U) \qquad\qquad \text{for example, a waiting time with the mean } m\text{:} \quad T = -m \ln(1 - U)
```

"X is the place where the curve F reaches the random height U." This is called **inverse transform sampling**. The formula for the waiting
time comes from $F(t) = 1 - e^{-t/m}$. Write $u$ for the left side: $e^{-t/m} = 1 - u$. Take the logarithm, $-t/m = \ln(1 - u)$, and
multiply by $-m$. With $m = 10$ ms the numbers 0.1, 0.5, 0.9 and 0.99 give 1.05, 6.9, 23 and 46 ms. (Many papers write $-m \ln U$. That is
the same thing, because $1 - U$ is as uniform as $U$.)

![Five random numbers hit three stacked pieces, and 20 equal steps become unequal steps on a curve](images/ruler.svg)

**What to look at:** on both sides you come from the left, at the height of the random number, and go right until you hit something. Where
the curve is steep, many numbers land close together; where it is flat, they are far apart.

**Why it is true** that the result has exactly the chances we wanted:

1. *Uniform* means: a piece of length 0.3 is hit with probability 0.3, wherever it lies. So page B comes with probability 0.3.
2. For a curve: the result is at most $x$ exactly when $U$ is at most $F(x)$, because the curve only goes up. A uniform number is at most
   0.8 with probability 0.8, and at most $F(x)$ with probability $F(x)$. So $P(X \le x) = F(x)$. That is the curve we started from.

**This one trick explains many strange lines in the two repos.** $u$ is always a uniform random number:

| What the code does | What it means |
|---|---|
| "yes" if $u < p$ | "Yes" with probability $p$. Used to drop a share of the requests: **thinning**. |
| take the first running total that is larger than $u$ | Keys with [Zipf popularity](../distributions/README.md#zipf-pareto-and-the-8020-rule) (key number $r$ has the weight $1/r$), test groups, feature flags. (A flag uses a *hash* of the user as $u$, so the same user always gets the same answer.) |
| refresh a cache entry now if $-\delta\beta \ln u \ge g$ | Divide by $-\delta\beta$ (that turns the sign around): $\ln u \le -g/(\delta\beta)$, so $u \le e^{-g/(\delta\beta)}$. That means: refresh with probability $e^{-g/(\delta\beta)}$ when $g$ seconds are left. ($\delta\beta$, "delta beta", is about the time that a refresh takes.) With $\delta\beta = 0.2$ s that is 0.7% one second before the end and 37% at 0.2 s. |
| put a new search node on layer $\lfloor -\ln(u) / \ln 8 \rfloor$ | The brackets mean: round down. Layer 1 or higher needs $u \le 1/8$, layer 2 or higher $u \le 1/64$. So every layer has an eighth of the nodes of the layer below it. |

**When you can't read the curve backwards: throw away.** Make a fair die from random bits. Three bits give a number from 0 to 7, each with
probability 1/8. Keep 0 to 5. If it is 6 or 7, throw it away and draw again. How likely is a 2 now? Among the kept numbers it is
$\frac{1/8}{6/8} = \frac{1}{6}$, and the same for all six. This is **rejection sampling**, and `rng.below(6)` does exactly this. It costs
$8/6 = 1.33$ draws per result on average ([why](../distributions/README.md#geometric-waiting-for-a-success)).

![Eight boxes of which two are thrown away, and points under a curve](images/rejection.svg)

**What to look at:** the picture on the right is the same idea for any shape. Throw points on the whole rectangle and keep those under the
curve. Where the curve is high, more points survive.

It also works if you can draw A, B and C with the chances $q$, but want the chances $p$. (Every result with $p > 0$ must also have $q > 0$:
what is never drawn can't be kept.) Draw one, and keep it with probability $\frac{p}{M q}$, where $M$ is the largest of the ratios $p/q$
(then no probability is above 1):

| | A | B | C | together |
|---|---|---|---|---|
| we can draw: $q$ | 1/3 | 1/3 | 1/3 | 1 |
| we want: $p$ | 0.5 | 0.3 | 0.2 | 1 |
| ratio $p/q$ | 1.5, this is $M$ | 0.9 | 0.6 | |
| keep with probability $\frac{p}{M q}$ | 1 | 0.6 | 0.4 | |
| drawn **and** kept | 0.333 | 0.200 | 0.133 | 0.667 |
| share among the kept ones | **0.5** | **0.3** | **0.2** | 1 |

*Why this is fair:* "drawn and kept" has the probability $q \cdot \frac{p}{M q} = \frac{p}{M}$. The $q$ has cancelled. Every result carries
the same factor $1/M$, so among the kept ones the shares are exactly $p$. All $p$ together are 1, so a draw is kept with probability $1/M$,
and one result costs $M$ draws on average.

**The bell curve** has no formula for $F^{-1}$. There are two ways around it, and `common/random.hpp` has both:

- **Box-Muller.** Take a random point in the plane: any direction, and the distance $R = \sqrt{-2 \ln U}$ from the middle. Its two
  coordinates are two independent bell-curve numbers. Why? Two bell curves together have the density
  $e^{-x^2/2} \cdot e^{-y^2/2} = e^{-r^2/2}$ (times a constant). It depends only on the distance $r$, so all directions are equally likely.
  A thin ring at distance $r$ is $2 \pi r$ long, so per unit of width it holds the share $r e^{-r^2/2}$ (times a constant). That is exactly
  the speed at which $e^{-r^2/2}$ falls ([its derivative](../derivatives/README.md#the-chain-rule)). So the share outside $r$ is
  $e^{-r^2/2}$. There is no constant left, because everything lies outside $r = 0$, and $e^0 = 1$. Set the share equal to $U$ and solve for
  $r$.
- **Ziggurat.** Rejection with a cover of 256 flat layers. It is so tight that 99.3% of all points are kept, and 98.5% need only a single
  comparison.

**Careful.** *"`-log(u)` is always a number."* `random()` can return exactly 0, and the logarithm of 0 is minus infinity. It never returns
1, so write $\ln(1 - u)$. For the same reason the ruler asks for a total *larger than* $u$. With "at least $u$", the number 0 would choose
the first item even if its share is 0.

**Your turn.** Three keys are requested with the Zipf weights 1, 1/2 and 1/3. Multiply them by 6 to get 6, 3 and 2. (a) The pieces add up to
11, so the ruler is too long. What do you do with $u$? (b) Which keys do $u = 0.6875$ and $u = 0.9375$ choose? (c) A timer should ring after
20 s on average. When does it ring for $u = 0.75$?

<details><summary>Answer</summary>

(a) Multiply it by 11. (b) The pieces end at 6, 9 and 11. $0.6875 \cdot 11 = 7.56$ is key 2, and $0.9375 \cdot 11 = 10.3$ is key 3. (c)
$-20 \cdot \ln(0.25) = 20 \cdot 1.386 = 27.7$ s.

</details>

**Where it is used.**
[caching: refresh early with the right probability](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) ·
[search: the layer of a new node](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#83-hnsw-a-navigable-small-world-graph-with-a-skip-list-hierarchy) ·
[partitioning: requests with Zipf popularity](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#8-hot-keys-and-the-celebrity-problem) ·
[feature flags: one number chooses among several variations](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#61-evaluation-semantics-and-deterministic-bucketing) ·
[reliability: a client refuses some of its own requests](https://github.com/aman1117/system-design/blob/main/reliability/README.md#6-overload-congestion-collapse-load-shedding-admission-control-and-fair-queueing)

---

## Shuffles and fair samples

**The question.** A ticket sale opens at 10:00. If the fastest click wins, the robots win. So everybody who is there before ten gets a
*random* place in the queue. You have the list of names and must mix it. Here is an idea: go through the list and swap every name with a
random name of the whole list. Every name moves, everything is random. Is it fair?

**Small example.** Three names: A, B and C. There are $3 \cdot 2 \cdot 1 = 6$ orders, also called **permutations**. Fair means that each of
them has the chance 1/6.

*The idea above.* Three steps with 3 choices each make $3 \cdot 3 \cdot 3 = 27$ equally likely runs. Go through all of them and count where
they end:

| Order | ABC | ACB | BAC | BCA | CAB | CBA |
|---|---|---|---|---|---|---|
| runs, of 27 | 4 | 5 | 5 | 5 | 4 | 4 |

It is not fair: three orders come 25% more often than the others.

*Better.* Fill the places one by one, from the last to the first, and choose only among the names that are **left**. There are 3 choices for
the last place, 2 for the middle, and the first place takes the name that remains. That makes $3 \cdot 2 \cdot 1 = 6$ runs, one for every
order. This is the **Fisher-Yates shuffle**.

![A tree with six leaves of chance 1/6, and six bars of unequal height](images/shuffle.svg)

**What to look at:** left, every path to an order is one third times one half. Right, 27 runs can't be shared equally by 6 orders.

**In symbols.** With $n$ items, numbered from 0:

```cpp
for (int i = n - 1; i > 0; --i) swap(items[i], items[rng.below(i + 1)]);   // below(i + 1): one of 0, 1, ..., i
```

```math
P(\text{any given order}) = \frac{1}{n} \cdot \frac{1}{n-1} \cdots \frac{1}{2} = \frac{1}{n!}
```

"One over n factorial", where $n! = n (n-1) \cdots 1$ is [the number of orders](../counting/README.md#orders-permutations-and-factorials).

**Why it is true.** Take any order, for example BCA. How can the loop end there? The first step must put A in the last place: 1 of 3
choices. The second step must put C in the middle: 1 of 2. There is no other way. So exactly one run ends in BCA, and its chance is
$\frac{1}{3} \cdot \frac{1}{2} = \frac{1}{6}$. The same argument works for every order, and for $n$ items it gives $1/n!$.

*Why the first idea can't be repaired.* It has $n^n$ equally likely runs. To be fair, every order must get the same number of them, so $n!$
must divide $n^n$. But $n!$ contains the factor $n - 1$, and $n - 1$ has
[no prime factor in common](../number_theory/README.md#primes-common-factors-and-full-cycles) with $n$. So from three items on it is
impossible.

**A fair sample of $k$ items** (books say *simple random sample*) is the same shuffle, stopped after $k$ places. All orders are equally
likely, and every group of $k$ items fills these places in equally many of them. So every group is equally likely, and every item is in it
with probability $k/n$. On average the sample is a small copy of the whole. So 1 trace in 1,000 can describe a system, and a scheduler can
look at 500 random machines instead of all 10,256. How far off it usually is, the
[standard error](../averages_tails/README.md#the-standard-error) tells you. Training uses the full shuffle: mix the data in every epoch, cut
it into batches, and every batch is a fair sample while every example is used exactly once.

**What if nobody knows how long the list is?** You want to keep $k = 2$ of all requests, each with the same chance, but they keep coming.
Use a **reservoir** with 2 seats. The first two requests sit down. After that, request number $i$ draws a number from 1 to $i$. If it is 1
or 2, the request takes that seat and the old owner is out.

| Chance to have a seat | request 1 | request 2 | request 3 | request 4 | request 5 |
|---|---|---|---|---|---|
| after 2 requests | 1 | 1 | | | |
| after 3 | 2/3 | 2/3 | 2/3 | | |
| after 4 | 2/4 | 2/4 | 2/4 | 2/4 | |
| after 5 | 2/5 | 2/5 | 2/5 | 2/5 | 2/5 |

One row by hand: request 4 gets a seat with probability 2/4. Request 1 loses its seat only if exactly this seat is drawn, with probability
1/4. So it still has one with probability $\frac{2}{3} \cdot \frac{3}{4} = \frac{2}{4}$.

*Why it stays fair* ([induction](../logic_proof/README.md#induction)): after the first $k$ requests everybody has a seat, and that is the
probability $\frac{k}{k} = 1$. Now suppose that after $i - 1$ requests everybody has a seat with probability $\frac{k}{i-1}$. Request $i$
gets one with probability $\frac{k}{i}$. All others keep theirs with probability $\frac{i-1}{i}$, and
$\frac{k}{i-1} \cdot \frac{i-1}{i} = \frac{k}{i}$. So everybody is equal again. And whole groups? Say that every group of $k$ had the same
chance $g$ before. A group *without* request $i$ survives if $i$ gets no seat: $g \cdot \frac{i-k}{i}$. A group *with* $i$ comes from an old
group in which one of the $i - k$ others sat on the seat that $i$ has now drawn: $(i-k) \cdot g \cdot \frac{1}{i}$. That is the same number,
so all groups are equally likely again.

![Eight equal bars, and eight bars that grow at the end](images/reservoir.svg)

**What to look at:** a rule that sounds just as good, "every new request gets a seat with probability 1/2", prefers whoever came last.
`./run randomness/fair_or_not` counts the groups: with 5 requests, each of the 10 possible pairs comes out of exactly 6 of the 60 runs.

**Weights: let clocks race.** 70% of the traffic goes to one provider and 30% to the other: use the ruler. (A weight must never be negative,
or the running total goes down. A negative weight made
[DNS queries at Cloudflare fail](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#5-cloudflare-a-negative-duration-panicked-rrdns-2017-01-01)
on the first day of 2017.) There is a second way, and it needs no total. Every item gets an alarm clock that rings after $-\ln(u)/w$, where
$w$ is its weight. **The first to ring wins.** With one random number for each item:

| | A | B | C |
|---|---|---|---|
| weight $w$ | 5 | 3 | 2 |
| random number $u$ | 0.3 | 0.9 | 0.5 |
| the clock rings after $-\ln(u)/w$ | 0.241 | **0.035** | 0.347 |

B wins this race. *Why A wins 5 races of 10 in the long run:* the clock of an item is an
[exponential wait](../distributions/README.md#exponential-waiting-without-memory) with the rate $w$. In a tiny moment of length $\Delta$ it
rings with probability $w \Delta$, however long it has been running. (That two clocks ring in the same tiny moment is so rare that it
doesn't count.) So whenever the first ring comes, it is the clock of A with probability
$\frac{5 \Delta}{5 \Delta + 3 \Delta + 2 \Delta} = \frac{5}{10}$. This is true at every moment, so it is true for the whole race.

![Ten races of three clocks, and the shares of the winners](images/race.svg)

**What to look at:** left, ten typical races. The filled dot rings first. The heavy item rings early *more often*, not always. Right, the
winners of many races: 5 to 3 to 2.

The race is so useful because every machine can run the clock of its own item, and nobody has to know all weights. Weighted hashing chooses
a server like this, with a hash of key and server as $u$. The second and the third to ring are more winners, and nobody wins twice: that is
a weighted sample. (The probabilistic module takes the largest $u^{1/w}$ instead. It is the same race: the logarithm of $u^{1/w}$ is
$\ln(u)/w$, so the largest one belongs to the clock that rings first.)

**Careful.** *"`x % n` is a fair number below n, if x is random."* Take three bits, 0 to 7, modulo 6: 0, 1, 2, 3, 4, 5, 0, 1. The results 0
and 1 come twice as often as the others. This is **modulo bias**. More bits make it smaller. 16 bits and 10,000 groups:
$65{,}536 = 6 \cdot 10{,}000 + 5{,}536$, so the first 5,536 groups get 7 numbers and the others 6. That is still 17% more. With 64 bits a
group gets 1,844,674,407,370,956 numbers or one less, and nobody can measure that. If you need it exactly fair, use
[rejection](#making-any-distribution-from-uniform-numbers).

**Your turn.** A reservoir has 3 seats. (a) With which probability does request 10 get a seat? (b) Request 1 still had a seat after 9
requests. With which probability does it survive request 10? (c) With which probability is request 1 still there after 1,000 requests?

<details><summary>Answer</summary>

(a) 3/10. (b) It is out only if exactly its seat is drawn from 1 to 10: probability 1/10. So it survives with 9/10. (c) 3/1000, like
everybody else. Being early is no advantage and no disadvantage.

</details>

**Where it is used.**
[ticket booking: a random place in the queue](https://github.com/aman1117/system-design/blob/main/interviews/14-ticket-booking.md#61-the-virtual-waiting-room-admission-control-and-fairness) ·
[probabilistic: reservoirs and weighted samples of a stream](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#9-sampling-a-stream) ·
[mlp: shuffle in every epoch](https://github.com/aman1117/ml/blob/main/mlp/README.md#8-training-loop-in-one-picture) ·
[partitioning: weighted hashing is a race](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#51-rendezvous-highest-random-weight-hashing) ·
[experiments: a 64-bit hash modulo 10,000](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#61-assignment-salted-hashing-layers-and-namespaces)

---

## Monte Carlo

**The question.** A taxi service divides the city into squares of 500 m and keeps a list of the cars in every square. Every 4 seconds a car
reports where it is. It has moved 40 m since the last report. How often is it in a new square, so that two lists must change? A quick
answer: 40 of 500 m is 8%. Is it less than that, exactly that, or more?

**Small example.** You don't need a formula to find out. Put a car at a random place, let it drive 40 m in a random direction, and look.
Five tries:

| Car | starts at (m) | direction | arrives at (m) | new square? |
|---|---|---|---|---|
| 1 | (67, 423) | 274° | (70, 383) | no |
| 2 | (127, 247) | 161° | (89, 260) | no |
| 3 | (325, 394) | 33° | (359, 416) | no |
| 4 | (14, 417) | 155° | (−22, 434) | **yes** |
| 5 | (381, 1) | 160° | (343, 15) | no |

One of five, so 20%. That is a bad estimate, but the method is complete: *describe one try, repeat it, count.* It is called the **Monte
Carlo method**, after the casino. Now let the computer do more tries:

| Cars | 100 | 1,000 | 10,000 | 100,000 | 1,000,000 |
|---|---|---|---|---|---|
| in a new square | 11% | 9.5% | 10.4% | 9.88% | 9.95% |
| typical error, in percentage points | 3 | 0.9 | 0.3 | 0.09 | 0.03 |

It is about 10%, not 8%.

![150 short arrows in a square, and errors that shrink along a straight line](images/monte_carlo.svg)

**What to look at:** left, only cars close to a line can leave the square. But there are two kinds of lines, and a car that drives
diagonally moves towards both. Right, 40 experiments: each one jumps up and down, but their typical error follows the red line.

**In symbols.** For a share, and for an average of any numbers $x_1, \dots, x_N$ with the standard deviation $s$:

```math
\hat p = \frac{\text{hits}}{N}, \quad \text{typical error } \sqrt{\frac{\hat p \, (1 - \hat p)}{N}} \qquad\qquad \bar x = \frac{1}{N} \sum_{i=1}^{N} x_i, \quad \text{typical error } \frac{s}{\sqrt{N}}
```

"P hat is the number of hits divided by the number of tries." (The error really depends on the true $p$. You don't know it, so put in your
estimate $\hat p$.) With 1,000 cars: $\hat p = 0.095$, and the typical error is $\sqrt{0.095 \cdot 0.905 / 1000} = 0.009$.

**Why it is true.**

1. Write 1 for a hit and 0 for a miss. The expected value of this number is the probability $p$ that we are looking for.
2. The average of $N$ such numbers has the same expected value ([linearity](../expectation/README.md#linearity-of-expectation)). So even
   five cars are not wrong *on average*: some groups of five say 0%, some 20%, some 40%, and all together they say $p$.
3. One such number has the variance $p(1-p)$. The average of $N$ independent ones has the variance $p(1-p)/N$, and the root of this is the
   typical error, the [standard error](../averages_tails/README.md#the-standard-error).

$N$ stands under a root. So **100 times the work gives one more correct digit**.

**Can we check it?** Here we can, because this question has a formula. A car that drives in the direction $\theta$ ("theta") moves
$40 \lvert \cos \theta \rvert$ metres sideways. It crosses a side line if it starts closer to the line than that: probability
$40 \lvert \cos \theta \rvert / 500$. Over all directions the average of $\lvert \cos \theta \rvert$ is $2/\pi = 0.637$
([average of a function](../integrals/README.md#the-average-of-a-function)). That gives 5.1%. The lines at the top and bottom give another
5.1%. Cars that cross both kinds of lines are counted twice now. For one direction that happens with probability
$\frac{40 \lvert \cos \theta \rvert}{500} \cdot \frac{40 \lvert \sin \theta \rvert}{500}$, and the average of
$\lvert \cos \theta \cdot \sin \theta \rvert$ is $1/\pi$. That gives 0.2%. With the distance $d = 40$ and the side $c = 500$:

```math
p = \frac{4 d}{\pi c} - \frac{d^2}{\pi c^2} = 0.10186 - 0.00204 = 0.09982
```

(It is an old riddle about a needle that falls on a tiled floor: the Buffon-Laplace problem.)

**Then why simulate at all?**

| Situation | Example |
|---|---|
| There is no simple formula | The time until all servers have answered. How often a payment that is sent several times at once is charged twice: in 114 of 150 random orders. |
| You don't trust the formula | Make fake data for which you know the truth, and see whether the error bar is right. In the evals module the simple one was 27% too short. |
| The inputs are uncertain | Change all weights of a decision at random, 20,000 times. The winner stays the winner in 90% of them. |

**Rare events need a trick.** A loss with probability $10^{-11}$ will not show up in a million tries. So test the *formula* where the event
is common, and then trust it where it is rare. The partitioning module tests its collision formula with IDs of 17 bits (44.5% simulated,
45.6% by formula) and then uses it for 122 bits.

**Careful.** *"A million tries, so 9.95% is right to three digits."* The typical error only knows the luck of the draw. It knows nothing
about a wrong model. If all streets run parallel to the squares, a car crosses only one kind of line, and the truth is 8%. The simulation
would still say 9.95% ± 0.03: a very exact answer to the wrong question.

**Your turn.** You test a payment service 2,500 times with random timing. 500 runs charge twice. (a) What is your estimate and its typical
error? (b) How many runs do you need for a tenth of this error? (c) After the repair 0 of 2,500 runs charge twice. Is the bug gone?

<details><summary>Answer</summary>

(a) 20%, and $\sqrt{0.2 \cdot 0.8 / 2500} = 0.008$: 20% ± 0.8 points. (b) 100 times as many: 250,000. (c) You don't know. (The formula says
± 0, but without a single hit you can't use it.) A bug that still shows up in 3 of 2,500 runs (0.12%) hides this well in 5% of all tests:
the [rule of three](../averages_tails/README.md#the-standard-error).

</details>

**Where it is used.**
[ride hailing: how often does a car change its square?](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#2-back-of-the-envelope-estimates) ·
[principal: a decision with uncertain weights](https://github.com/aman1117/system-design/blob/main/principal/README.md#6-decision-matrices-and-sensitivity-what-would-have-to-be-true) ·
[replication: how likely is a fresh read?](https://github.com/aman1117/system-design/blob/main/replication/README.md#7-probabilistically-bounded-staleness-how-eventual-is-eventual) ·
[evals: testing an error bar with fake data](https://github.com/aman1117/ml/blob/main/evals/README.md#clustered-standard-errors) ·
[partitioning: a collision formula tested with short IDs](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#12-unique-ids-without-a-central-counter)

---

## Simulating events in time

**The question.** The consensus module plays 10 seconds of a cluster: five servers, timers that run out, messages on their way. On your
laptop this takes a few milliseconds. How can a program play time faster than time itself? Your first idea may be a loop that moves the
clock forward by 1 ms and looks at everything. What is wrong with it?

**Small example.** One server, first come, first served, and four requests:

| Request | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| arrives at (s) | 0 | 2 | 3 | 10 |
| needs (s) | 4 | 3 | 1 | 2 |

Keep a list of things that *will* happen, sorted by time. At first it holds only the arrivals. Take the earliest one, set the clock to its
time and do what it says. That may put new events on the list.

| Clock | What happens | Waiting | New on the list |
|---|---|---|---|
| 0 | 1 arrives and starts | nobody | 1 is done at 4 |
| 2 | 2 arrives | 2 | |
| 3 | 3 arrives | 2, 3 | |
| 4 | 1 is done, 2 starts | 3 | 2 is done at 7 |
| 7 | 2 is done, 3 starts | nobody | 3 is done at 8 |
| 8 | 3 is done | nobody | |
| 10 | 4 arrives and starts | nobody | 4 is done at 12 |
| 12 | 4 is done | nobody | |

Eight steps for twelve seconds. The clock never shows 5, 6 or 9, because nothing happens then. The loop with 1 ms steps needs 12,000 steps,
almost all of them for nothing, and it can't say which of two events in the same millisecond came first. The requests waited 0, 2, 4 and 0
s, that is 1.5 s on average.

![A step curve of the requests inside, with a clock that jumps from event to event](images/events.svg)

**What to look at:** the red arrows. The clock jumps over all the time in which the blue line stays flat.

**In symbols.** Let $t$ be the clock and $E$ the list of future events:

```math
t \leftarrow \min_{e \in E} \; \text{time of } e
```

"Set the clock to the earliest time on the list." This is called **discrete-event simulation** (*discrete* means "in separate steps"). In
code, as in `events.hpp`:

```cpp
while (!events.empty()) {
    const Event e = events.top();   // the earliest one
    events.pop();
    now = e.time;                   // the jump
    e.action();                     // may add events at now + something
}
```

**Why it is true** that the jumps miss nothing:

1. The state (who waits, who is being served) changes only when an event happens. Between two events it stays as it is, so there is nothing
   to miss.
2. A new event always lies at "now plus a time that is not negative". So nothing is ever added to the past.
3. So when the clock shows $t$, everything before $t$ has already happened. This is an [invariant](../logic_proof/README.md#invariants): it
   is true at the start, and no step breaks it.

The work depends on the number of events, not on the length of the time. The list is a [heap](../complexity/README.md#sorting-and-merging),
so even with a million events on it, one step goes through only about 20 levels.

**Does the simulation agree with the formula?** Feed the server with random traffic: a request needs 1 ms on average (sometimes much more),
and the server is busy 80% of the time. The formula says that a request
[waits 4 ms on average](../queueing/README.md#why-waiting-explodes-near-full-load).

| Requests | 1,000 | 10,000 | 100,000 | 1,000,000 |
|---|---|---|---|---|
| average wait (ms) | 3.45 | 3.68 | 3.91 | 3.97 |

It gets there, but slowly. One wait has the standard deviation 4.9 ms, so for 100,000 requests you might expect an error of
$4.9 / \sqrt{100{,}000} = 0.0155$ ms. Now repeat the run with 200 other seeds. The results spread with a standard deviation of 0.145 ms, nine
times as much! The formula for the standard error needs *independent* values, and here a request waits long because the one before it waited
long. 100,000 requests tell you as much as about 1,200 independent ones. So measure the error with several seeds, and run longer when the
server is almost full.

**Careful.** Two traps:

- *"I average the state after every event."* In the example there are 1, 2, 3, 2, 1, 0, 1 and 0 requests inside after the eight events, 1.25
  on average. But some states last longer than others. Weighted by time it is $16/12 = 1.33$ (the area in the picture, divided by 12 s).
  That agrees with [Little's law](../queueing/README.md#littles-law): 4 requests in 12 s, each of them inside for 4 s on average, and
  $\frac{4}{12} \cdot 4 = 1.33$.
- *"If two events have the same time, any order will do."* Then the result depends on details of the heap, and the same seed can give
  different results on two computers. Number the events when you add them, and let the smaller number go first.

**Your turn.** Requests arrive at 0, 1 and 4 s and need 3, 2 and 1 s. (a) Write down the clock and what happens. (b) What is the average
wait? (c) You simulate one hour with 50 requests per second. How many events is that, and how many steps would a loop with 1 ms need?

<details><summary>Answer</summary>

(a) 0: request 1 arrives and starts. 1: request 2 arrives and waits. 3: 1 is done, 2 starts. 4: request 3 arrives and waits. 5: 2 is done, 3
starts. 6: 3 is done. (b) The waits are 0, 2 and 1 s, on average 1 s. (c) 180,000 requests with two events each make 360,000 events. The
loop needs 3,600,000 steps.

</details>

**Where it is used.**
[consensus: a whole cluster on simulated time](https://github.com/aman1117/system-design/blob/main/consensus/README.md#suggested-order) ·
[replication: a queue of "at time t, do this" (`sim.hpp`)](https://github.com/aman1117/system-design/blob/main/replication/README.md#files) ·
[reliability: requests, timeouts and retries, event by event](https://github.com/aman1117/system-design/blob/main/reliability/README.md#7-metastable-failures-when-the-overload-outlives-the-trigger) ·
[estimation: 300,000 customers against the formula](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick)

---

## Sampling from a model

**The question.** A language model has read "The cat sleeps on the" and gives a probability to every possible next word: mat 50%, sofa 25%,
roof 17%, moon 5%, spoon 3%. If you always take the best word, the text is dull and repeats itself. So you draw a word with these chances. A
spoon is rare, only 3%. How likely is at least one spoon in an answer of 100 words: 3%, 30%, or more?

**Small example.** $1 - 0.97^{100} = 0.95$, so 95%. Rare words are rare at one place, but a text has many places. That is why real systems
change the probabilities before they draw:

| | mat | sofa | roof | moon | spoon |
|---|---|---|---|---|---|
| the model | 0.50 | 0.25 | 0.17 | 0.05 | 0.03 |
| **temperature** 0.5 | 0.725 | 0.181 | 0.084 | 0.007 | 0.003 |
| **top-k** with k = 2 | 0.667 | 0.333 | 0 | 0 | 0 |
| **top-p** with p = 0.9 | 0.543 | 0.272 | 0.185 | 0 | 0 |

By hand:

- **Temperature 0.5:** square every number (0.25, 0.0625, 0.0289, …) and divide by the new sum, 0.345. The strong get stronger, but nothing
  is impossible. Temperature 2 takes the root instead, and the odd words get *more* likely
  ([why this works](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp)).
- **Top-k:** keep the k most likely words and divide by their sum: $0.50 / 0.75 = 0.667$.
- **Top-p**, also called **nucleus sampling**: go down the list and add up until you reach 0.9. After 0.50, 0.75, 0.92 you can stop: three
  words. Divide by 0.92.

![The probabilities of five words, changed in four ways](images/next_word.svg)

**What to look at:** the black lines are the original probabilities. Temperature moves all bars. Top-k and top-p cut off the end of the list
and stretch the rest.

**In symbols.** Let $S$ be the set of the words that are kept. Then

```math
p'_i = \frac{p_i}{\sum_{j \in S} p_j} \;\text{ for } i \in S, \qquad\qquad \text{top-p keeps } \min\Big\{ k : \sum_{i \le k} p_{(i)} \ge 0.9 \Big\} \text{ words}
```

"The new probability, p prime i, is the old one divided by the sum of what is kept. Top-p keeps the smallest number k of words whose
probabilities together reach the limit." The index in brackets means "sorted": $p_{(1)}$ is the largest probability, $p_{(2)}$ the next one.

**Why it is true** that this is fair to the words that stay. Draw from the full list. If the word is not in $S$, throw it away and draw
again. That is [rejection](#making-any-distribution-from-uniform-numbers), and it gives a word of $S$ with exactly the probability
$p_i / \sum_{j \in S} p_j$. So the kept words keep their relation: a mat is twice as likely as a sofa, before and after. To the others it is
unfair, and that is the purpose.

*Why top-p, if top-k is simpler?* Because a model is sometimes sure and sometimes not. After "The capital of France is" one word may have
96%. Top-k with k = 3 keeps two wrong words, top-p with 0.9 keeps one word. After "My name is" a hundred names may have 1% each. Now top-k
keeps 3 of them, top-p keeps 90.

**The same draw without probabilities: Gumbel.** A network gives scores, not probabilities. A word with the score $z$ has a probability
proportional to $e^z$. Let the [clocks race](#shuffles-and-fair-samples) with the weights $e^z$: word $i$ rings after $-\ln(u_i) / e^{z_i}$.
Take minus the logarithm of this time, so that "first" becomes "largest":

```math
\text{next word} = \arg\max_i \; (z_i + g_i) \qquad\qquad \text{with the noise } g_i = -\ln(-\ln u_i)
```

"Add a random number of this special kind to every score and take the word with the largest sum." (*arg max* means: the $i$ for which the
value is largest.) The noise is called **Gumbel** noise. Here is the race of the third lesson again, with the same $u$. The scores are
$\ln 0.5$, $\ln 0.3$ and $\ln 0.2$:

| | A | B | C |
|---|---|---|---|
| score $z$ | −0.69 | −1.20 | −1.61 |
| $u$ | 0.3 | 0.9 | 0.5 |
| noise $g$ | −0.19 | 2.25 | 0.37 |
| sum | −0.88 | **1.05** | −1.24 |

B wins again. It must be so: it *is* the same race, so it is just as fair. Adding a constant to all scores does not change who is largest,
so you can use the raw scores without a softmax. (`TorchRng::multinomial` in `common/random.hpp`, with which some models of the ml repo draw
their next character, is this race too.)

**A cheap model proposes, the big model decides: speculative decoding.** A large model is slow, but it can check several words at once. So a
small **draft** model proposes them. One word by hand:

| | A | B | C | together |
|---|---|---|---|---|
| the big model wants $p$ | 0.5 | 0.3 | 0.2 | 1 |
| the draft proposes with $q$ | 0.3 | 0.6 | 0.1 | 1 |
| accept with probability $\min(1, p/q)$ | 1 | 0.5 | 1 | |
| proposed and accepted: $\min(p, q)$ | 0.3 | 0.3 | 0.1 | 0.7 |
| still missing: $p - \min(p, q)$ | 0.2 | 0 | 0.1 | 0.3 |

If the proposal is rejected, draw the word from the last row: A with probability 2/3 and C with probability 1/3.

*Why the text is exactly that of the big model:* $p$ and $q$ both add up to 1, and the accepted part belongs to both. So what is rejected
(0.3) is exactly as much as what is missing (0.3). After a rejection every word gets its missing part: A gets $0.3 \cdot \frac{2}{3} = 0.2$.
In total each word comes with probability $\min(p, q)$ plus what is missing, and that is $p$. For A: $0.3 + 0.2 = 0.5$. A bad draft makes
the text slower, never worse. The chance that a proposal is accepted is the overlap $\sum \min(p, q)$, here 0.7. (Real systems let the draft
propose several words in a row and stop at the first rejection.)

![Three bars: accepted parts, a rejected part and missing parts that fill each other](images/speculative.svg)

**What to look at:** the orange piece of B is cut off. It has exactly the size of the two dashed gaps, and it fills them.

**Careful.** Two wrong ideas:

- *"Top-p 0.9 keeps 90% of the words."* It keeps the words that hold 90% of the *probability*. That can be one word or ten thousand.
- *"If the big model likes the proposal at least as much as the draft did, keep it. Otherwise draw a new word from the big model."* That
  sounds reasonable, but B then comes with $0.6 \cdot 0.3 = 0.18$ instead of 0.3. The serving module measures this bug.

**Your turn.** A model gives the probabilities 0.4, 0.3, 0.2, 0.06 and 0.04. (a) Which words does top-p with 0.8 keep, and what are their
new probabilities? (b) A draft model gives 0.6, 0.1, 0.3, 0 and 0 to the same words. How often is its proposal accepted by the original
model?

<details><summary>Answer</summary>

(a) 0.4, then 0.7, then 0.9: three words. Divided by 0.9: 0.444, 0.333, 0.222. (b) The overlap is $0.4 + 0.1 + 0.2 + 0 + 0 = 0.7$, so 70% of
the time.

</details>

**Where it is used.**
[transformer: temperature, top-k and top-p](https://github.com/aman1117/ml/blob/main/transformer/README.md#10-generation-sampling-and-the-kv-cache) ·
[rnn: drawing the next character](https://github.com/aman1117/ml/blob/main/rnn/README.md#4-inference-sampling-text) ·
[serving: speculative decoding, proved and measured](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding) ·
[caching: the Gumbel curve again, as the time of the first early refresh](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate)

---

## Jitter

**The question.** A server crashes and comes back. 1,000 clients have lost their connection at the same moment, and all try again at once.
Whoever is refused waits exactly one second and tries again. The server can let in 10 clients per tenth of a second, that is 100 per second.
So everybody should be back after 10 seconds. How long does it really take?

**Small example.** Six clients, and a server that lets in one client per tenth of a second.

*Everybody waits one second.* At 0 s all six knock at the same moment. One gets in, five are refused. One second later all five are back,
again at the same moment, and one gets in. So it takes $6 + 5 + 4 + 3 + 2 + 1 = 21$ tries and 5 seconds. In between the server has nothing
to do for nine tenths of every second.

*Everybody waits a random time* between 0 and 1 s. The five refused clients draw 0.24, 0.37, 0.54, 0.60 and 0.63 s. Four of them find a free
tenth of a second. Only the last one is refused, because 0.60 and 0.63 lie in the same tenth. It tries once more, at 0.76 s:
$6 + 5 + 1 = 12$ tries, and everybody is back. (Over many runs the average is 12.5 tries and 1.7 seconds.)

The random part of a waiting time is called **jitter**. Now the 1,000 clients. Many systems also double the wait after every failure
(**exponential backoff**). Call the doubled wait $D$: 1, 2, 4, 8, … seconds, but never more than 60.

| Wait after a failure | Tries | Half of them are back | All are back |
|---|---|---|---|
| always 1 s | 50,500 | after 49 s | after 99 s |
| $D$ | 50,500 | after 44 min | after 94 min |
| $D$, 10% more or less | 5,382 | after 29.7 s | after 67.6 s |
| half of $D$, plus a random part of the other half (**equal jitter**) | 4,337 | after 8.9 s | after 28.5 s |
| a random time between 0 and $D$ (**full jitter**) | 4,252 | after 4.9 s | after 29.7 s |

So the answer to the question is 99 seconds, not 10. `./run randomness/retry_crowd` prints this table, also for your own numbers. These are
the numbers of one seed. Other seeds give almost the same table, except for the last client in the last row: in 40 more runs it was back
after 21 to 57 s.

![Red waves every second, a blue crowd that thins out, and five curves of clients that are back](images/jitter.svg)

**What to look at:** top left, every wave comes in one tenth of a second, 100 times more than the server can take, and then it is idle.
Bottom left, random waits spread the same crowd until it fits under the dashed line. Right, the orange curve: doubling without jitter is by
far the worst.

**In symbols.** Before try number $k + 1$ (after $k$ failures, $k = 1, 2, 3, \dots$) a client sleeps for

```math
\text{sleep} \sim U(0, D_k) \qquad\qquad D_k = \min(\text{cap}, \; b \cdot 2^{k-1})
```

"The sleep is drawn from the uniform distribution between 0 and D. D is the base b, doubled after every further failure, but at most the
cap." Here $b = 1$ s and the cap is 60 s. (Many texts count from 0 and write $b \cdot 2^k$. It is the same list of waits.)

**Why it is true** that random waits help, and that doubling alone does not:

1. *Without jitter the crowd never splits.* All clients follow the same rule from the same moment, so they always come back together. That
   is the dark side of [the proof about seeds](#seeds-and-pseudo-random-numbers). If the server lets in $c$ clients per wave, the waves have
   $N$, $N - c$, $N - 2c$, … tries. [Added up](../sequences_sums/README.md#adding-1--2----n) that is $\frac{N^2}{2c} + \frac{N}{2}$, if $c$
   divides $N$. For 1,000 clients and $c = 10$: $50{,}000 + 500 = 50{,}500$. Doubling the wait moves the waves apart. It does not make them
   smaller.
2. *With jitter the crowd is spread over a window.* If $N$ clients choose random moments in a window of $D$ seconds, $N/D$ of them come per
   second on average. The server can take 100 per second, so the window must be at least $1000/100 = 10$ s wide.
3. *Doubling finds this window.* No client knows how large the crowd is. But after every failure its window is twice as wide: 1, 2, 4, 8, 16
   s. The fifth window is wide enough. So with 10 times as many clients, each one needs only about 3 more tries, because three doublings
   make the window 8 times as wide: 7.4 instead of 4.3 tries. Without jitter each one needs 500 instead of 50.

**It is not only for retries.** Everything that starts together comes back together. Cache entries that were written at the same time expire
at the same time: with ±20% on their lifetime the peak in the caching module was 24 times lower. The same goes for jobs that all start at
midnight, and for a navigation app that sends every driver to the same detour.

**Careful.** Two wrong ideas:

- *"We have exponential backoff, so we are safe."* See the second row of the table. In June 2025 a part of Google Cloud needed 2 hours
  and 40 minutes to recover in one region: the restarting tasks did not wait for random times and overloaded a database.
- *"Jitter is there, all clients use it."* If they all start with the same seed, they all draw the same "random" wait, and nothing has
  changed. And ±10% of one second is a window of only 0.2 s. What counts is the width of the window, compared with the size of the crowd
  divided by the capacity.

**Your turn.** A crash disconnects 250,000 clients. The other servers together can accept 5,000 per second. (a) How wide must the window be
at least? (b) The base is 1 s, with full jitter and no cap. After how many failures is the window wide enough? (c) How long does a client
wait in that window on average?

<details><summary>Answer</summary>

(a) $250{,}000 / 5{,}000 = 50$ s. (b) The windows are 1, 2, 4, 8, 16, 32, 64 s. The seventh is the first one with at least 50 s, so after 7
failures. (c) Half of 64 s: 32 s.

</details>

**Where it is used.**
[reliability: every kind of jitter, measured](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[networking: 50,000 clients reconnect](https://github.com/aman1117/system-design/blob/main/networking/README.md#14-scaling-websockets-connection-servers-pubsub-fan-out-reconnect-storms) ·
[caching: entries that expire together](https://github.com/aman1117/system-design/blob/main/caching/README.md#10-avalanches-cold-starts-and-penetration) ·
[API design: 10,000 webhooks after an outage](https://github.com/aman1117/system-design/blob/main/api_design/README.md#7-webhooks-done-right) ·
[architecture: the outage without random waits](https://github.com/aman1117/system-design/blob/main/architecture/README.md#outage-google-cloud-service-control-june-2025-an-unflagged-code-path-met-a-policy-push)

---

## Which sampler? One table

| You want | Do this | Why it is fair |
|---|---|---|
| "yes" with probability $p$ | $u < p$ | a piece of length $p$ is hit with probability $p$ |
| a whole number below $n$ | draw enough bits, throw away what is too large | the same chance for every number that is kept |
| one item by weight | the ruler: first running total larger than $u$ times the sum | long pieces are hit more often |
| one item by weight, and nobody knows all weights | the race: smallest $-\ln(u)/w$, or largest score plus Gumbel noise | at every moment the clocks ring in proportion to their weights |
| a waiting time with the mean $m$ | $-m \ln(1 - u)$ | the cumulative curve, read backwards |
| any shape for which you know the height | throw points on a cover, keep those under the curve | "drawn and kept" is $p/M$, with the same $M$ for all |
| a random order | Fisher-Yates: choose among those that are left | exactly one run for every order |
| $k$ of $n$ items | the first $k$ steps of the shuffle | every group is equally likely |
| $k$ items of a stream | the reservoir: item $i$ gets a seat with probability $k/i$ | $\frac{k}{i-1} \cdot \frac{i-1}{i} = \frac{k}{i}$ |
| exactly the words of a big model, but faster | accept with $\min(1, p/q)$, else draw what is missing | what is rejected is as much as what is missing |

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The seed makes the numbers random." | It is only the starting number of a fixed calculation. | The same seed gives the same numbers. |
| "My best seed reached 92%." | You measured your luck. | Report the mean and the spread of several seeds. |
| "Swap every item with any item: fair." | 27 runs can't be shared equally by 6 orders. | Choose only among the items that are left. |
| "`hash % n` makes equal groups." | 8 values for 6 groups: two groups get twice as much. | Use many more bits than you need, or draw again. |
| "More runs make the simulation right." | They reduce the luck, not the mistakes of the model. | Check the model first, then choose the number of runs. |
| "100,000 requests are 100,000 independent values." | In a queue, neighbours wait together. | Repeat the whole run with other seeds. |
| "Top-p 0.9 keeps 90% of the words." | It keeps the words that hold 90% of the probability. | The number of words changes from step to step. |
| "Exponential backoff spreads the crowd." | The crowd stays together and only comes less often. | Add jitter. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* The tiny generator (times 5, plus 3, modulo 16) has just given 12. The next step: $5 \cdot 12 + 3 = 63$,
and $63 = 3 \cdot 16 + 15$. What is the next number, and which number between 0 and 1 does it become?

<details><summary>Answer</summary>

15, and $15/16 = 0.9375$.

</details>

**2.** *(Finish the last two steps.)* A reservoir has 3 seats. After 9 requests everybody has a seat with probability 3/9. Request 10 gets a
seat with probability 3/10. An old owner loses his seat with probability … . So after request 10 he still has one with probability
$\frac{3}{9} \cdot$ … = … .

<details><summary>Answer</summary>

He loses it with probability 1/10, so he keeps it with 9/10. $\frac{3}{9} \cdot \frac{9}{10} = \frac{3}{10}$: the same as the new one.

</details>

**3.** 13 cards can lie in $13! = 6{,}227{,}020{,}800$ orders. Your shuffle is a correct Fisher-Yates shuffle, but its generator takes a
seed of 32 bits. Can every order come up?

<details><summary>Answer</summary>

No. There are only $2^{32} = 4{,}294{,}967{,}296$ seeds, and one seed always gives the same order. So at least 1.9 billion orders never come
up ([pigeonhole principle](../counting/README.md#the-pigeonhole-principle)). A fair shuffle needs a seed with enough bits.

</details>

**4.** At every step a model puts 2% of the probability on odd words, and they are the least likely ones. An answer has 50 words. How likely
is at least one odd word? And with top-p 0.95?

<details><summary>Answer</summary>

"At least one" is 1 minus "none" ([At least one](../probability/README.md#at-least-one)): $1 - 0.98^{50} = 0.64$. With top-p 0.95 it is 0:
the other words have 98% together, so the sum reaches 95% before the first odd word.

</details>

**5.** A simulation says 3.2% after 10,000 runs. Your formula says 3.0%. Is there a bug?

<details><summary>Answer</summary>

The typical error is $\sqrt{0.03 \cdot 0.97 / 10{,}000} = 0.0017$, that is 0.17 points. The gap of 0.2 points is 1.2 typical errors:
ordinary luck. With 10 times as many runs you would know more.

</details>

**6.** You need a fair number from 0 to 99 and draw 7 random bits. How many draws do you need on average? How likely is it that three draws
are not enough?

<details><summary>Answer</summary>

7 bits give 0 to 127. A draw is kept with probability $100/128$, so you need $128/100 = 1.28$ draws on average
([Geometric](../distributions/README.md#geometric-waiting-for-a-success)). Three failures in a row have the probability
$(28/128)^3 = 0.010$.

</details>

**7.** Three seeds give model A the scores 0.71, 0.76 and 0.69, and model B 0.74, 0.70 and 0.75. Is B better?

<details><summary>Answer</summary>

The means are 0.72 and 0.73, the standard deviations 0.036 and 0.026. The gap of 0.01 is much smaller than the spread, so you can't tell.
Train more seeds, and give both models the same ones.

</details>

**8.** 600 servers start a clean-up job at exactly 02:00. The database can take 5 of these jobs per second. (a) Which random delay do you
give them? (b) Is "plus or minus 5 seconds" enough?

<details><summary>Answer</summary>

(a) The window must be at least $600/5 = 120$ s wide. Take more, for example 5 minutes, because random moments always leave gaps and small
crowds. (b) No. That is a window of 10 s, so 60 jobs per second.

</details>

**9.** To shuffle a list, you give every item a random number between 0 and 1 and sort by it. Is that fair?

<details><summary>Answer</summary>

Yes. All numbers come from the same distribution, independently, so nothing makes one item different from another, and all orders are
equally likely. (Two equal numbers would be a problem, but with 53 random bits they practically never happen.) It is slower than
Fisher-Yates because it sorts. *Not* fair is a sort whose comparison tosses a coin. In C++ that is even undefined behaviour.

</details>

**10.** A queue simulation has four events: arrivals at 0 and 1 s, departures at 5 and 6 s. How many requests are inside on average?

<details><summary>Answer</summary>

One during the first second, two for 4 seconds, one during the last second. The average over time is
$(1 \cdot 1 + 2 \cdot 4 + 1 \cdot 1) / 6 = 1.67$.

</details>

**11.** The big model gives three words the probabilities 0.2, 0.3 and 0.5. The draft gives 0.5, 0.5 and 0: it never proposes the best word.
How often is it accepted, and what happens after a rejection?

<details><summary>Answer</summary>

Accepted: $0.2 + 0.3 + 0 = 0.5$. Only the third word is missing something, so after a rejection it always comes. In total it has the
probability 0.5, exactly as the big model wants. The draft is bad, the text is right.

</details>

**12.** *(Explain it.)* A friend asks: "What is a seed?" Answer in three sentences.

<details><summary>One possible answer</summary>

A program can't be random, so it calculates its "random" numbers, each one from the one before. The seed is the number with which this
calculation starts. The same seed gives the same numbers again, and another seed gives other numbers.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Why do you fix the seed in a test, but use several seeds in an experiment?</summary>

A test must give the same result every time, and a failure must be repeatable: write the seed down. An experiment asks whether an effect is
real. One seed is one sample of luck, so you need several seeds, and you report the mean and the spread. To compare two versions, give both
the same seeds.

</details>

<details><summary>2. You only have random(). How do you draw waiting times with a mean of 10 ms, and why does it work?</summary>

$t = -10 \ln(1 - u)$. The share of the waits that are at most $t$ should be $F(t) = 1 - e^{-t/10}$. The result is at most $t$ exactly when
$u \le F(t)$, and a uniform number does that with probability $F(t)$. Use $1 - u$, because $u$ can be exactly 0.

</details>

<details><summary>3. Prove that the Fisher-Yates shuffle is fair. What is wrong with swapping every item with a random place?</summary>

Every order is reached by exactly one run: the last place needs one certain choice of n, the next one of n − 1, and so on. So each order has
the chance $1/n!$. The other method has $n^n$ equally likely runs. $n!$ contains the factor n − 1, which has no prime factor in common with
n. So from three items on, $n^n$ runs can't be shared equally by $n!$ orders.

</details>

<details><summary>4. Keep 100 fair samples of a stream whose length you don't know.</summary>

Keep the first 100. Item $i$ draws a number from 1 to $i$; if it is at most 100, it takes that seat. By induction everybody has a seat with
probability $100/i$: the new item by the rule, an old one because $\frac{100}{i-1} \cdot \frac{i-1}{i} = \frac{100}{i}$. The memory stays
constant.

</details>

<details><summary>5. The items and their weights are spread over many machines. How do you choose one of them with a probability proportional to its weight?</summary>

Every machine calculates $-\ln(u)/w$ for its items and reports its smallest value. The smallest of all wins. These are exponential clocks
with the rates $w$, and the first to ring is item $i$ with probability $w_i / \sum w_j$. Nobody needs the total. If $u$ is a hash of key and
server, the choice is also the same every time: weighted rendezvous hashing.

</details>

<details><summary>6. What do temperature, top-k and top-p do to the probabilities of the next word?</summary>

Temperature divides the scores: below 1 the strong words get stronger, above 1 the list gets flatter, but every word stays possible. Top-k
keeps the k most likely words. Top-p keeps the fewest words that together reach the probability p, so it keeps few words when the model is
sure and many when it is not. After cutting, divide by the sum of what is left.

</details>

<details><summary>7. Why does speculative decoding not change the output of the big model?</summary>

The draft proposes a word with chances $q$, and it is accepted with $\min(1, p/q)$. So it comes out with probability $\min(p, q)$. What is
rejected in total is exactly what the words with $p > q$ are missing, and after a rejection we draw from these missing parts. Together every
word has probability $p$. A bad draft costs only time.

</details>

<details><summary>8. How exact is a simulation with 10,000 runs? What does one more digit cost?</summary>

For a share p the typical error is $\sqrt{p(1-p)/10{,}000}$, at most 0.5 points. One more digit costs 100 times as many runs, because the
number of runs stands under a root. This counts only the luck, not a wrong model, and it needs independent runs.

</details>

<details><summary>9. All your clients use exponential backoff. Why do you still want jitter?</summary>

They failed at the same moment and follow the same rule, so they come back at the same moment. Doubling only moves the waves apart. A random
wait between 0 and the doubled time spreads the crowd over a window, and the doubling makes this window wider until the crowd fits.

</details>

## Resources

- [Fisher–Yates Shuffle](https://bost.ocks.org/mike/shuffle/) by Mike Bostock: the shuffle as an animation, from the slow version to the
  good one.
- [Reservoir Sampling](https://samwho.dev/reservoir-sampling/) by Sam Rose: play with the cards yourself; no formulas.
- [Exponential Backoff and Jitter](https://aws.amazon.com/blogs/architecture/exponential-backoff-and-jitter/) by Marc Brooker: the article
  that made jitter popular, with a simulation.
- [Gumbel-Max Trick](https://timvieira.github.io/blog/gumbel-max-trick/) by Tim Vieira: the noise trick in ten lines of code.
- [The Curious Case of Neural Text Degeneration](https://arxiv.org/abs/1904.09751) by Holtzman and others: why always taking the best word
  makes bad text, and the paper that introduced top-p.
- Next in this repo: [Processes that unfold in time](../stochastic/README.md), then [Queues](../queueing/README.md).
