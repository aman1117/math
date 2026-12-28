# Distributions

An average hides a lot. Two services can both need 20 ms on average, and still one of them makes every hundredth user wait for a second. A
**distribution** says it all: which values are possible, and how often each of them comes.

Hundreds of distributions have a name. About a dozen are enough for almost everything in the two other repos, and you don't have to learn them as
formulas. Each one belongs to a **story**: "count the successes", "wait for the first failure", "take the slowest of 100". If you recognise the story,
you know the formula, the mean and the standard deviation. So every lesson says which story it is, and when it does *not* fit.

**After this module** you can look at a random quantity in a system, tell its story, name its distribution, and say what is normal and how often
something extreme happens.

**Before you start:** you need the [standard deviation](../expectation/README.md#standard-deviation),
[independence](../probability/README.md#independence-and-when-it-fails), [combinations](../counting/README.md#choices-combinations) and
[the number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm). Quick test: if $\binom{4}{2} = 6$ and
$0.99^{100} \approx e^{-1} \approx 0.37$ make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Probabilities, densities and cumulative curves](#probabilities-densities-and-cumulative-curves) | Which curve tells me how many requests are done after 100 ms? |
| [Bernoulli and binomial](#bernoulli-and-binomial) | How often are more than 2 of 60 servers down? |
| [Geometric: waiting for a success](#geometric-waiting-for-a-success) | How many tries until it works? |
| [Poisson: counting rare events](#poisson-counting-rare-events) | Usually 50 crashes, now 60. Is that an alarm? |
| ★ [Uniform](#uniform) | How much work is lost when a crash comes at a random moment? |
| [Exponential: waiting without memory](#exponential-waiting-without-memory) | One GPU fails every 5.8 years. When does the first of 16,384 fail? |
| [The normal distribution](#the-normal-distribution) | How unusual is a value 2.5 standard deviations above the mean? |
| [Lognormal: products of many factors](#lognormal-products-of-many-factors) | Why is the mean length of an answer larger than the median? |
| [Zipf, Pareto and the 80/20 rule](#zipf-pareto-and-the-8020-rule) | Why does a cache for 1% of the items answer 68% of the reads? |
| [Sampling without putting back](#sampling-without-putting-back) | How many customers share a machine with the one that crashes everything? |
| [The fastest, the slowest, the k-th](#the-fastest-the-slowest-the-k-th) | Why are 63% of the pages slow if only 1% of the calls are? |
| [Mixtures](#mixtures) | 98% are done after 0.2 seconds. How can the p99 be one minute? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `one_coin_visual.cpp` | **Step by step in your terminal:** one unfair coin and eight questions. Eight distributions grow out of it. Press Enter for each step. |
| `fan_out.cpp` | The slowest of 100 calls, a second copy of late calls, and a quorum. Change the number of calls or the chance of a pause. |
| `zipf_cache.cpp` | What share of the reads a small cache answers. Change the exponent and the size. |
| `formulas.hpp` | Every distribution of this page as a few short functions. The programs use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module distributions`). |
| `distributions_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first three lessons in order, then the others one by one. "The fastest, the slowest, the k-th" needs the lessons on binomial
and exponential. Run `./run distributions/one_coin_visual` after the lesson on the normal distribution. The [table at the end](#which-story-one-table)
is the summary.

---

## Probabilities, densities and cumulative curves

**The question.** Your team promises: "99% of all requests are answered within 100 ms." A load test gives you 100,000 response times. How can you
check the promise with one look at a curve? And a stranger question to think about first: how likely is it that a request takes *exactly* 37 ms, not
37.1 and not 36.999?

**Small example.** Start with something you can count. A page makes 1, 2, 3 or 4 database calls:

| Calls $x$ | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| share of the pages | 0.1 | 0.4 | 0.3 | 0.2 |
| at most $x$ calls (add up from the left) | 0.1 | 0.5 | 0.8 | 1.0 |
| more than $x$ calls (what is left) | 0.9 | 0.5 | 0.2 | 0 |

The row "at most" answers two kinds of questions:

- **Forwards:** how many pages need at most 3 calls? 0.8, that is 80%.
- **Backwards:** how many calls cover 90% of the pages? Go along the row until you reach 0.9. With 3 calls you have only 0.8, so the answer is 4.

"Backwards" is what a percentile does. 4 is the p90, the value that covers 90%.

**In symbols.** Let $X$ be the number of calls of a random page. There are four ways to describe it:

| Symbol | Name | Meaning | Example |
|---|---|---|---|
| $p(x) = P(X = x)$ | **probability mass function** (PMF) | how often exactly $x$? | $p(3) = 0.3$ |
| $F(x) = P(X \le x)$ | **cumulative distribution function** (CDF) | how often at most $x$? | $F(3) = 0.8$ |
| $1 - F(x) = P(X > x)$ | **survival function** or tail probability | how often more than $x$? | $1 - F(3) = 0.2$ |
| $F^{-1}(q)$, "F inverse of q" | **quantile function** | which $x$ covers the share $q$? | $F^{-1}(0.9) = 4$ |

(If no $x$ hits $q$ exactly, take the smallest $x$ with $F(x) \ge q$.) The bell curve has its own letter for $F$: $\Phi$, the capital Greek "phi".
$\Phi(1) = 0.84$ means that 84% of a [bell curve](#the-normal-distribution) lie below 1. Read backwards, $\Phi^{-1}(0.975) = 1.96$ is the famous
number in error bars.

**Times need one more idea.** Suppose all times between 0 and 50 ms are equally likely. A window of 1 ms then holds 1/50 of the requests, a window of
0.1 ms holds 1/500, a window of 0.001 ms holds 1/50,000. For the exact time 37 ms the window has shrunk to a point, and the probability is 0. But the
share *per millisecond* is 0.02 in every window. This is the **density** $f(x)$. For times, a probability is an *area* under the density:

```math
P(a < X \le b) \;=\; \text{area under } f \text{ from } a \text{ to } b \;=\; F(b) - F(a)
```

![The same response times as a density, as a cumulative curve and as a tail](images/three_views.svg)

**What to look at:** the same response times three times. Left, the share between 40 and 60 ms is an area. Middle, $F$ climbs from 0 to 100%. Read it
forwards (after 60 ms, 88% are done) or backwards (99% are done after 120 ms: the p99). Right, what is still running, on a
[log scale](../exponents_logs/README.md#log-scales-and-log-log-plots): now you can see the tail, which is just flat in the middle picture.

**Why it is true** that $P(a < X \le b) = F(b) - F(a)$: "at most $b$" can happen in two ways, "at most $a$" or "more than $a$, but at most $b$". Both
can't happen together, so their probabilities add up: $F(b) = F(a) + P(a < X \le b)$. Move $F(a)$ to the other side. In the table: exactly 3 calls is
$0.8 - 0.5 = 0.3$.

And the density? A narrow window of width $h$ holds the share $F(x + h) - F(x)$. Per millisecond that is this difference divided by $h$: the *slope*
of $F$ ([The derivative](../derivatives/README.md#the-derivative)). So $f$ is the slope of $F$, and $F(x)$ is the area under $f$ up to $x$
([Undoing the derivative](../integrals/README.md#undoing-the-derivative)).

**Three tricks.**

- **From data.** Sort the measured values and draw a curve that climbs by $1/n$ at each of them. This is the **empirical CDF** $\hat{F}(t)$ ("F hat"):
  the share of the measured values that are at most $t$. No buckets, nothing to choose. Your promise holds if this curve has reached 0.99 at 100 ms.
- **Change the scale.** If a function $g$ always goes up, then $g(X) \le g(x)$ happens exactly when $X \le x$. So percentiles move along: the p99 of
  $\ln X$ is the logarithm of the p99 of $X$. (Averages don't do that: [Jensen's inequality](../expectation/README.md#jensens-inequality).) An LSTM, a
  network with memory cells, can choose their starting values like this: draw a memory length evenly between 1 and $T$ steps and take its logarithm.
- **From a random number to a place in the queue.** A
  [ticket shop](https://github.com/aman1117/system-design/blob/main/interviews/14-ticket-booking.md#3-api-design) gives each of 2 million waiting fans
  a random number between 0 and 1, and small numbers go first. You get 0.25. Nobody has to sort anything: the share in front of you is
  $F(0.25) = 0.25$, so about 500,000 fans are in front of you.

**Careful.** Two different traps:

- *"The density is 20. That must be a bug, a probability is at most 1."* A density is not a probability, it has a unit. If all times between 0 and
  0.05 *seconds* are equally likely, the density is 20 per second. The area is still $20 \cdot 0.05 = 1$.
- *"99.9% and 99.99% are almost the same."* Look at what is left: 1 in 1,000 against 1 in 10,000, ten times less. That is why people count the
  [nines](../reliability/README.md#availability-and-nines). "Eleven nines" means that $10^{-11}$ is left.

**Your turn.** The packets of a video call arrive with a random extra delay. The share that needs more than $D$ ms is $e^{-D/10}$. The receiver waits
$D$ ms before it plays a packet. How large must $D$ be so that at most 1% of the packets come too late? Which of the four functions did you use?

<details><summary>Answer</summary>

Solve $e^{-D/10} = 0.01$. Take the logarithm: $-D/10 = \ln 0.01 = -4.6$, so $D = 46$ ms. This is the p99 of the delay: the quantile function at 0.99.

</details>

**Where it is used.**
[networking: how many packets are late for a given buffer](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) ·
[serving: the latency curve of a load test](https://github.com/aman1117/ml/blob/main/serving/README.md#10-load-testing-and-capacity-planning) ·
[stream processing: how long to wait until a window is complete](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#9-watermarks-when-is-a-window-complete) ·
[finetuning: 16 levels at the quantiles of a bell curve](https://github.com/aman1117/ml/blob/main/finetuning/README.md#qlora-and-nf4-conceptually) ·
[lstm: starting values from random memory lengths](https://github.com/aman1117/ml/blob/main/lstm/README.md#6-the-key-experiment-remembering-across-a-long-gap)

---

## Bernoulli and binomial

**The question.** You run 60 servers. Each one is down 1% of the time, for its own reasons. You bought two spares. How much of the time are *more*
than two servers down: 0.01%, 0.2% or 2%?

**Small example.** Three copies of your data. Each copy is up 80% of the time. A write needs at least 2 of them. Here is everything that can happen (U
= up, D = down):

| Copies up | Cases | Probability of one case | Together |
|---|---|---|---|
| 3 | UUU | $0.8 \cdot 0.8 \cdot 0.8 = 0.512$ | 0.512 |
| 2 | UUD, UDU, DUU | $0.8 \cdot 0.8 \cdot 0.2 = 0.128$ | 0.384 |
| 1 | UDD, DUD, DDU | $0.8 \cdot 0.2 \cdot 0.2 = 0.032$ | 0.096 |
| 0 | DDD | $0.2 \cdot 0.2 \cdot 0.2 = 0.008$ | 0.008 |

A write works with probability $0.512 + 0.384 = 0.896$.

**When may I use it?** You make a fixed number $n$ of yes/no tries. Every try succeeds with the same probability $p$, the tries are independent, and
you *count* the successes. One such try is called a **Bernoulli trial**: it gives 1 with probability $p$ and 0 with probability $1 - p$. The count is
called **binomial**. (If you keep each log line with probability 1/20, every line is such a trial. This is **Bernoulli sampling**.)

**In symbols.** Let $X$ be the number of successes:

```math
P(X = k) = \binom{n}{k}\, p^k (1-p)^{n-k} \qquad\quad \text{mean } n p \qquad\quad \text{standard deviation } \sqrt{n p (1-p)}
```

"n choose k, times p to the k, times one minus p for all the others." In the table $n = 3$ and $p = 0.8$. For $k = 2$ there are $\binom{3}{2} = 3$
cases, each with $0.8^2 \cdot 0.2$.

**Why it is true.**

1. *The formula.* One particular case with $k$ successes has the probability $p^k (1-p)^{n-k}$, because independent probabilities multiply. There are
   $\binom{n}{k}$ such cases ([Choices](../counting/README.md#choices-combinations)), and only one of them can happen at a time. So add them up.
2. *The mean.* $X$ is a sum of $n$ numbers that are 1 or 0. Each has the average $1 \cdot p + 0 \cdot (1-p) = p$, and
   [averages always add](../expectation/README.md#linearity-of-expectation): $np$.
3. *The standard deviation.* One such number is 1 with probability $p$, and then it is $1-p$ away from its mean. Otherwise it is 0 and $p$ away. The
   average square is $p(1-p)^2 + (1-p)p^2 = p(1-p) \cdot \big((1-p) + p\big) = p(1-p)$.
   [Variances of independent numbers add](../expectation/README.md#adding-random-quantities): $np(1-p)$. Take the root.

For the three copies: $3 \cdot 0.8 = 2.4$ are up on average, with a standard deviation of $\sqrt{3 \cdot 0.8 \cdot 0.2} = 0.69$.

**Back to the 60 servers.** None, one or two are down with the probabilities 0.547, 0.332 and 0.099. That leaves 0.022 for more than two: **2.2%** of
the time, or 8 days a year.

![How many of 60 and of 300 servers are down at the same time](images/binomial.svg)

**What to look at:** the same rule "two spares" on both sides. With 60 servers it fails 2.2% of the time. With 300 servers it fails more than half of
the time, because 3 are down on average. So a large fleet needs the mean *plus a few standard deviations* as spares: for 300 servers
$3 + 3 \cdot 1.7 \approx 8$. Eight spares fail only 0.4% of the time.

**Careful.** *"Each copy is down 1% of the time, so both are down at the same time in 1% of 1%."* Only if they fail for their own reasons. One bad
deploy takes many servers down together, and then this formula is far too optimistic
([Failures that come together](../reliability/README.md#failures-that-come-together)). And $p$ must stay the same from try to try. If you draw from a
small group [without putting back](#sampling-without-putting-back), it changes.

**Your turn.** An experiment sends each of 1,000,000 users to A or B with probability 1/2. A gets 501,500 users. How large is the standard deviation
of this number? Is the split suspicious?

<details><summary>Answer</summary>

$\sqrt{1{,}000{,}000 \cdot 0.5 \cdot 0.5} = 500$ users. A has 1,500 more than the expected 500,000, that is 3 standard deviations. A fair split is
that far off only in 1 of 370 experiments ([The normal distribution](#the-normal-distribution)). Look for a bug before you read the results.

</details>

**Where it is used.**
[principal: why two spares are not enough for a large fleet](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) ·
[replication: how often can you still write?](https://github.com/aman1117/system-design/blob/main/replication/README.md#sloppy-quorum-and-hinted-handoff-seconds-to-hours) ·
[evals: are 8 wins against 15 losses more than bad luck?](https://github.com/aman1117/ml/blob/main/evals/README.md#7-comparing-two-models-paired-tests-and-how-many-examples-you-need) ·
[interviews: how many guests may a hotel overbook?](https://github.com/aman1117/system-design/blob/main/interviews/26-hotel-reservation.md#62-concurrency-and-overbooking-one-transaction-one-invariant)

---

## Geometric: waiting for a success

**The question.** A server charges a card, but 20% of its answers get lost on the way back. The client sees "no answer" and sends the payment again,
until an answer arrives. How often is a card charged on average? And how many customers pay three times or more?

**Small example.** Follow 1,000 customers:

| | Customers |
|---|---|
| charged once | 1,000 |
| answer lost, charged a 2nd time | 200 |
| lost again, charged a 3rd time | 40 |
| charged a 4th time | 8 |
| a 5th time, a 6th time, ... | $1.6 + 0.32 + \dots = 2$ |
| **charges together** | **1,250** |

That is 1.25 charges per customer. And 40 of 1,000 customers, 4%, are charged three times or more.

**When may I use it?** You repeat independent tries with the same success probability $p$, you stop at the first success, and you count the *tries*.
Here a success is "the answer arrives", so $p = 0.8$.

**In symbols.** Let $N$ be the number of tries, the successful one included, and let $q = 1 - p$ be the probability of a failure:

```math
P(N = k) = q^{k-1}\, p \qquad\quad P(N > k) = q^k \qquad\quad \text{mean } \frac{1}{p} \qquad\quad \text{standard deviation } \frac{\sqrt{q}}{p}
```

"First $k - 1$ failures, then a success." And "more than $k$ tries" means that the first $k$ have all failed. Three charges or more:
$P(N > 2) = 0.2^2 = 0.04$.

![Charges per customer, and the lengths of chunks](images/geometric.svg)

**What to look at:** left, the table as bars: each bar is a fifth of the bar above. Right, the same law with a tiny $p$. A backup tool cuts a file
after each byte with probability 1/8192, so a chunk has 8 KiB on average. But 63% of the chunks are shorter than that, and 5% are longer than 24 KiB.
(If no cut is allowed in the first 2 KiB, everything moves to the right and the mean is about $2 + 8 = 10$ KiB.)

**Why it is true.**

1. *The mean.* Count row by row, as in the table. A customer with 3 charges stands in exactly 3 rows. So the average number of charges is the sum of
   the shares of all rows: $1 + q + q^2 + \dots = \frac{1}{1 - q} = \frac{1}{p}$ ([Geometric sums](../sequences_sums/README.md#geometric-sums)).
2. *The standard deviation.* Use the trick "start again" from [total expectation](../expectation/README.md#averages-of-averages-total-expectation).
   Let $M$ be the average of $N^2$. With probability $p$ the first try works and $N^2 = 1$. With probability $q$ one try is used up and you are back
   at the beginning, so $N$ becomes $1 + N$:

   $$M = p + q \cdot \mathbb{E}[(1 + N)^2] = p + q \cdot \left(1 + \frac{2}{p} + M\right) = 1 + \frac{2q}{p} + q M$$

   Bring $qM$ to the left: $p M = 1 + \frac{2q}{p}$, so $M = \frac{p + 2q}{p^2} = \frac{1 + q}{p^2}$. Subtract the square of the mean,
   $\frac{1}{p^2}$. The variance is $\frac{q}{p^2}$. (The trick needs an $M$ that is not infinite. That is so, because $q^k$ shrinks much faster than
   $k^2$ grows.)

For the payments that is $\sqrt{0.2} / 0.8 = 0.56$. For a tiny $p$ the standard deviation is almost as large as the mean: very long waits are normal.

**It has no memory.** You have failed 5 times. The probability that you need more than $k$ *further* tries is
$P(N > 5 + k) / P(N > 5) = q^{5+k} / q^5 = q^k$, the same as at the beginning.

**Waiting for $r$ successes.** Start a new wait after each success. Means add up, and so do variances: the mean is $r/p$ and the standard deviation
$\sqrt{rq}/p$ (the **negative binomial** distribution). A search must return 100 documents, and the user may read only 1% of all documents. It has to
look at $100 / 0.01 = 10{,}000 \pm 995$ candidates. If it stops at exactly 10,000, it has too few in almost half of the cases (49%).

**Careful.** Two different traps:

- *"It has failed five times, so now it must work."* No memory means: the next try is as good or bad as the first.
- *"The mean is 1/p in every library."* Some count only the *failures* before the success: 0, 1, 2, ... with the mean $\frac{1}{p} - 1$. C++ does: add
  1 to the result of `std::geometric_distribution` if you want tries.

**Your turn.** 75% of all short codes are taken. You draw random codes until you find a free one. How many draws do you need on average? How often do
you need more than 10?

<details><summary>Answer</summary>

A draw succeeds with $p = 0.25$, so $1 / 0.25 = 4$ draws. More than 10 draws: the first 10 have all failed, $0.75^{10} = 0.056$, or 5.6% of the time.

</details>

**Where it is used.**
[api design: 1.25 charges per payment without a key](https://github.com/aman1117/system-design/blob/main/api_design/README.md#1-why-api-design-is-a-system-design-topic) ·
[blob storage: how long are chunks?](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#7-chunking-fixed-size-blocks-vs-content-defined-chunking) ·
[interviews: random short codes](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#61-minting-codes-unique-short-not-sequential-no-bottleneck) ·
[interviews: how many candidates must a filtered search look at?](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#62-partitioning-multi-tenancy-and-filtered-search) ·
[probabilistic: runs of zeros in HyperLogLog](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog)

---

## Poisson: counting rare events

**The question.** Your app crashes 50 times per 15 minutes, somewhere in the world. That is normal. After a deploy you count 60 crashes. In the next
15 minutes you count 100. Which of these two numbers is an alarm? You don't know how many people use the app. You only know the average.

**Small example.** Take a smaller average first. When a region fails and another one takes over (a **failover**), **one** write is lost on average,
one that was still on its way. How often is none lost? With 10 writes on their way, each lost with probability 1/10, that is $0.9^{10} = 0.349$. With
100 writes and 1/100 it is $0.99^{100} = 0.366$. The average is 1 in every row:

| Writes on their way | Each is lost with | none lost | exactly 1 | exactly 2 | exactly 3 |
|---|---|---|---|---|---|
| 10 | 1/10 | 0.349 | 0.387 | 0.194 | 0.057 |
| 100 | 1/100 | 0.366 | 0.370 | 0.185 | 0.061 |
| 1,000 | 1/1,000 | 0.368 | 0.368 | 0.184 | 0.061 |
| more and more | less and less | 0.368 | 0.368 | 0.184 | 0.061 |

The numbers settle. In the end only the average matters. (And even with one lost write on average, 37% of the failovers lose nothing and 63% lose
something.)

**When may I use it?** Very many things *could* happen, each of them is unlikely, they are independent, and you know only how many happen on average
in a window: requests per second, errors per hour, failed disks per day.

**In symbols.** Let $K$ be the count and $\lambda$ ("lambda") its average:

```math
P(K = k) = e^{-\lambda}\, \frac{\lambda^k}{k!} \qquad\quad \text{mean } \lambda \qquad\quad \text{standard deviation } \sqrt{\lambda}
```

"e to the minus lambda, times lambda to the k, divided by k factorial." In the last row of the table, $\lambda = 1$ and $k = 2$ give
$e^{-1} \cdot \frac{1}{2} = 0.184$.

**Why it is true.** Take the binomial with $n$ tries and $p = \lambda / n$, and let $n$ grow.

1. *No event:* $P(0) = (1 - \lambda/n)^n$. This goes to $e^{-\lambda}$
   ([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). It is also a useful shortcut: $(1 - p)^n \approx e^{-n p}$
   for a small $p$.
2. *One more event:* write down the binomial formula for $k$ and for $k - 1$ and divide. Almost everything cancels:

   $$\frac{P(k)}{P(k-1)} = \frac{n - k + 1}{k} \cdot \frac{p}{1 - p}$$

   When $n$ grows, $(n - k + 1) \cdot p$ goes to $\lambda$ and $1 - p$ goes to 1. So $P(k) = P(k-1) \cdot \frac{\lambda}{k}$.
3. *All of them:* start with $e^{-\lambda}$ and multiply by $\frac{\lambda}{1}$, then by $\frac{\lambda}{2}$, then by $\frac{\lambda}{3}$, and so on.
   After $k$ steps you have the formula.

Mean and standard deviation follow from step 2, written as $k \cdot P(k) = \lambda \cdot P(k-1)$:

- *The mean.* Add this up over all $k$. The left side becomes the mean. The right side becomes $\lambda$ times the sum of all probabilities, that is
  $\lambda \cdot 1$. (They do add up to 1, because $1 + \lambda + \frac{\lambda^2}{2!} + \frac{\lambda^3}{3!} + \dots = e^{\lambda}$. This is the
  [series](../derivatives/README.md#small-changes-linear-approximation) of $e^{\lambda}$.)
- *The variance.* Multiply both sides by $k - 1$ and add up again: the average of $K(K-1)$ is $\lambda$ times the average of $K$, that is $\lambda^2$.
  So $\mathbb{E}[K^2] = \lambda^2 + \lambda$. Subtract the square of the mean: the variance is $\lambda$.

**Back to the crashes.** The standard deviation is $\sqrt{50} = 7.1$. 60 crashes are $10 / 7.1 = 1.4$ standard deviations too many: luck, 9% of all
windows have 60 or more. 100 crashes are 7 standard deviations too many. That is not luck.

![The Poisson distribution as the limit of the binomial, and the count of 50 crashes](images/poisson.svg)

**What to look at:** left, with 100 writes the bars already equal the Poisson bars. Right, the dark bars are within one standard deviation of 50. You
will see 60 now and then, but practically never 100.

**Careful.** *"Every count varies by its square root."* Only if the events are independent. If a broken phone model sends its crash reports ten at a
time, then 50 reports are 5 *causes*. Causes vary by $\sqrt{5} = 2.2$, so the reports are $50 \pm 22$ and not $50 \pm 7$. A count whose variance is
larger than its mean is called **overdispersed**. Test your own data: compare the variance of past windows with their mean. (Words do this too. A text
*about* queues says "queue" ten times, another one mentions it once. These are two Poisson curves [mixed](#mixtures), the idea behind the search
formula BM25.)

**Your turn.** (a) A canary server, the first one with the new version, handles 60,000 requests. A good version makes 60 errors on average. You count
90. How many standard deviations is that? (b) A small service has 3 errors per day on average. How often is a day without errors?

<details><summary>Answer</summary>

(a) $(90 - 60) / \sqrt{60} = 3.9$ standard deviations. Roll back. (b) $e^{-3} = 0.05$: one day in 20. So one quiet day does not prove that something
got better.

</details>

**Where it is used.**
[reliability: is the canary worse, or is it luck?](https://github.com/aman1117/system-design/blob/main/reliability/README.md#13-deployment-safety-most-outages-are-changes) ·
[architecture: 63% of the failovers lose a write](https://github.com/aman1117/system-design/blob/main/architecture/README.md#11-multi-region-active-passive-active-active-and-data-residency) ·
[interviews: stop an experiment after 15 minutes](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#65-guardrails-auto-stop-and-interference) ·
[interviews: trends that are not just luck](https://github.com/aman1117/system-design/blob/main/interviews/08-typeahead.md#62-ranking-and-freshness-a-slow-accurate-base-plus-a-fast-overlay) ·
[rag: why BM25 saturates](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25)

---

## Uniform

**The question.** A stream job saves a checkpoint every 60 seconds. When it crashes, it must repeat everything since the last checkpoint. How many
seconds of work are lost on average? And in the worst 10% of the crashes?

**Small example.** First with whole numbers. A consumer confirms its work after every 4 records. It crashes after 1, 2, 3 or 4 unconfirmed records,
all equally likely, and has to repeat them.

- Average: $(1 + 2 + 3 + 4) / 4 = 2.5$ records. That is the middle between 1 and 4.
- Distances from 2.5: $1.5, 0.5, 0.5, 1.5$. The average square is $(2.25 + 0.25 + 0.25 + 2.25) / 4 = 1.25$, so the standard deviation is 1.12.

**When may I use it?** Every value between two limits is equally likely, none is preferred: a crash between two checkpoints, a hash value, a random
delay ("jitter"), a random place in a list.

**In symbols.** $U(a, b)$ is the usual name for a random number between $a$ and $b$.

| | Whole numbers 1 to $n$ | Any value from $a$ to $b$ |
|---|---|---|
| probability | $\frac{1}{n}$ for each number | density $\frac{1}{b - a}$ |
| share up to $x$ | $\frac{x}{n}$ | $\frac{x - a}{b - a}$ |
| mean | $\frac{n + 1}{2}$ | $\frac{a + b}{2}$ |
| standard deviation | $\sqrt{\frac{n^2 - 1}{12}}$ | $\frac{b - a}{\sqrt{12}} \approx 0.29 (b - a)$ |

The checkpoint is $U(0, 60)$: 30 s are lost on average, with a standard deviation of $60 / \sqrt{12} = 17$ s. The worst 10% are the last tenth of the
interval: 54 s or more.

**Why it is true.**

*The mean.* Every value has a partner on the other side of the middle that is equally likely: 1 and 4, 2 and 3. Each pair has the same average, the
middle.

*The standard deviation, without calculus.* Let $V$ be the variance for an interval of width 1. Cut it into two halves and use "inside plus between"
([total expectation](../expectation/README.md#averages-of-averages-total-expectation)):

- *Inside* a half everything is uniform again, but half as wide. All distances are halved, so the squares are a quarter: $V / 4$.
- *Between* the halves: their middles are at 1/4 and 3/4, both 1/4 away from 1/2. The square is $1/16$.

So $V = \frac{V}{4} + \frac{1}{16}$. Then $\frac{3}{4} V = \frac{1}{16}$ and $V = \frac{1}{12}$. In an interval of width $w$ all distances are $w$
times as long: $w / \sqrt{12}$.

*Whole numbers.* A random point between 0 and $n$ is a random whole number from 0 to $n - 1$ plus a random fraction. The two are independent, so their
variances add up to $\frac{n^2}{12}$. The fraction has $\frac{1}{12}$, so the whole number has $\frac{n^2 - 1}{12}$. The numbers from 1 to $n$ have
the same variance, because a shift changes no distance. For $n = 4$: $15/12 = 1.25$.

**Two uniform numbers.** In Raft, a method to elect a leader, every server waits a random time between 150 and 300 ms before it starts an election. If
two servers start within 10 ms, they may split the votes. How often does that happen? Not in 10/150 = 7% of the cases:

![One uniform number and two uniform numbers](images/uniform.svg)

**What to look at:** left, the worst 10% are simply the last 10% of the interval. Right, every point of the square is one pair of timeouts. The pairs
that are far enough apart form two triangles. Together they make a square with the side $150 - 10 = 140$. So the red part is
$1 - (140/150)^2 = 0.129$: 13%, almost twice 7%, because the second server may be 10 ms later *or* earlier. (The difference of two uniform numbers is
called **triangular**: small differences are the most likely ones, and the largest one almost never happens.)

**Careful.** *"I don't know how many users we will have, so I draw a number uniformly between 1 million and 100 million."* Then 91% of your draws are
above 10 million, because these are 90 of the 99 million values. If 1 to 10 million should be as likely as 10 to 100 million, draw the *logarithm*
uniformly and raise $e$ to that power (**log-uniform**).

**Your turn.** 10,000 clients ask for new settings every 30 seconds, each at its own random moment. You change a setting. How long does a client need
on average until it knows? How long do the slowest 1% need at least? How many know it after 10 seconds?

<details><summary>Answer</summary>

The waiting time is $U(0, 30)$. Average: 15 s. The slowest 1% need more than $0.99 \cdot 30 = 29.7$ s. After 10 s a third of them know it, about
3,333.

</details>

**Where it is used.**
[stream processing: a crash repeats half an interval](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#12-fault-tolerance-checkpoints-and-exactly-once) ·
[messaging: duplicates per crash](https://github.com/aman1117/system-design/blob/main/messaging/README.md#8-delivery-semantics-at-most-once-at-least-once-exactly-once) ·
[consensus: random election timeouts](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election) ·
[reliability: full jitter spreads a crowd](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[replication: how far apart are two clocks?](https://github.com/aman1117/system-design/blob/main/replication/README.md#last-writer-wins-loses-writes-and-the-math-says-how-many)

---

## Exponential: waiting without memory

**The question.** Counted per GPU, a big training job is interrupted once in 5.8 years. That sounds harmless. Meta trained Llama 3 on 16,384 GPUs at
the same time. How long does it take until the first interruption: a month, a day, three hours?

**Small example.** A bad deploy is live. In every minute, somebody notices it with probability 1/10, whatever happened before. So it takes 10 minutes
on average ([geometric](#geometric-waiting-for-a-success)). Is it still unnoticed after 10 minutes? $0.9^{10} = 0.349$. But one minute is a coarse
step. Take seconds, with probability 1/600 each: $(1 - 1/600)^{600} = 0.3676$. With finer and finer steps you reach $e^{-1} = 0.3679$. In the same
way: $e^{-0.5} = 0.61$ after 5 minutes and $e^{-2} = 0.14$ after 20 minutes.

**When may I use it?** You wait for something that can happen at any moment, and its rate is the same at every moment, however long you have waited
already: the next request, the failure of a part that does not wear out, somebody noticing a problem.

**In symbols.** Let $T$ be the waiting time and $\lambda$ the **rate**, the number of events per unit of time (here 0.1 per minute):

```math
P(T > t) = e^{-\lambda t} \qquad\quad \text{mean } \frac{1}{\lambda} \qquad\quad \text{standard deviation } \frac{1}{\lambda}
```

"The probability that you are still waiting after t is e to the minus rate times time." For a percentile, solve $e^{-\lambda t} = 1 - q$:
$t = -\ln(1 - q) / \lambda$. So the median is 0.69 times the mean, the p90 is 2.3 times and the p99 is 4.6 times the mean.

**Why it is true.** Cut the time into tiny steps of length $\Delta$ ("delta"). In each step the event comes with probability $\lambda \Delta$. The
number of steps is geometric, and you know everything about it:

- *Still waiting after a time* $t$: $t / \Delta$ steps have failed, $(1 - \lambda \Delta)^{t/\Delta}$. For smaller and smaller steps this becomes
  $e^{-\lambda t}$.
- *Mean:* $\frac{1}{\lambda \Delta}$ steps of length $\Delta$ are $\frac{1}{\lambda}$.
- *Standard deviation:* $\frac{\sqrt{1 - \lambda \Delta}}{\lambda \Delta}$ steps of length $\Delta$ are $\frac{\sqrt{1 - \lambda \Delta}}{\lambda}$,
  which becomes $\frac{1}{\lambda}$.

**It has no memory.** You have waited for a time $s$ and nothing happened. The probability to wait at least $t$ more is
$e^{-\lambda (s + t)} / e^{-\lambda s} = e^{-\lambda t}$. The $s$ is gone: the rest of the wait is as long as a new wait, 10 minutes on average.

**The first of many: rates add.** Start $n$ independent waits together. *All* of them last longer than $t$ with probability
$(e^{-\lambda t})^n = e^{-n \lambda t}$. So the first event is exponential again, with $n$ times the rate. For the GPUs: 5.8 years are about 50,700
hours. Divide by 16,384: **3.1 hours**.

![The curve of an exponential wait, and the time to the first of n failures](images/exponential.svg)

**What to look at:** left, cut off the first 10 minutes and count what is left as 100%: you get the same curve again. Right, 10 times the GPUs, a
tenth of the time. The lower dot is real data: Llama 3 had 419 unexpected interruptions in 54 days. The upper dot is calculated from it.

**Who is first?** If the rates differ, A comes before B with probability $\frac{\lambda_A}{\lambda_A + \lambda_B}$. In the tiny step in which the
first event comes, A has the chance $\lambda_A \Delta$ and B has $\lambda_B \Delta$. Weighted hashing uses this race to give a machine with twice the
weight twice as many keys.

**Relatives.** To simulate a queue you need waits that are more regular or less regular than this. The measure is the standard deviation divided by
the mean ([Standardising](../expectation/README.md#standardising)):

| You draw | Name | Mean | Standard deviation / mean |
|---|---|---|---|
| $k$ waits, one after the other | Erlang | $k/\lambda$ | $1/\sqrt{k}$: more regular |
| one wait | exponential | $1/\lambda$ | 1 |
| at random a short or a long kind of wait | hyperexponential, a [mixture](#mixtures) | weighted average | above 1: less regular |

**Careful.** *"It takes 10 minutes on average and I have waited 9, so it must come soon."* True for a bus with a timetable, false here. The other way
round, don't use this distribution for things that wear out or for times with a minimum (no packet crosses an ocean in 1 ms). A quick test of your
data: the standard deviation is about as large as the mean, and about 37% of the values are above the mean.

**Your turn.** (a) The database Cassandra calls a node dead when it has been silent for so long that such a gap has the probability $10^{-8}$, if gaps
are exponential. How many mean gaps is that? (b) 2% of the disks fail within a year. What is the rate $\lambda$ per year?

<details><summary>Answer</summary>

(a) $e^{-x} = 10^{-8}$, so $x = 8 \cdot \ln 10 = 18.4$ mean gaps. (b) $1 - e^{-\lambda} = 0.02$, so $\lambda = -\ln 0.98 = 0.0202$ failures per disk
and year.

</details>

**Where it is used.**
[interviews: a job on twice as many GPUs breaks twice as often](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#2-back-of-the-envelope-estimates) ·
[architecture: does the next wave get the bad deploy?](https://github.com/aman1117/system-design/blob/main/architecture/README.md#10-cell-based-architecture-blast-radius-and-shuffle-sharding) ·
[security: a check that has to wait, waits the full mean lag](https://github.com/aman1117/system-design/blob/main/security/README.md#9-the-new-enemy-problem-and-zookies) ·
[blob storage: failure rates of disks](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[partitioning: weighted hashing as a race](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#51-rendezvous-highest-random-weight-hashing)

---

## The normal distribution

**The question.** A node sends a heartbeat every second. The gaps between its heartbeats have the mean 1,000 ms and the standard deviation 4 ms. Now
you have been waiting for 1,010 ms. How often does a *healthy* node make you wait that long: once in 10 gaps, once in 160, or once in a million?

**Small example.** Where does the famous bell come from? Toss 4 coins and count the heads. Of the 16 equally likely results, 1, 4, 6, 4 and 1 have 0,
1, 2, 3 and 4 heads: there are many ways to a middle result and few ways to an extreme one. With 100 coins you get 50 heads on average, with the
standard deviation $\sqrt{100 \cdot 0.5 \cdot 0.5} = 5$ ([binomial](#bernoulli-and-binomial)). Go away from the middle in steps of 5:

| Heads | 50 | 55 | 60 | 65 |
|---|---|---|---|---|
| probability | 0.0796 | 0.0485 | 0.0108 | 0.0009 |
| compared with the step before | | 0.61 | 0.22 | 0.08 |

Each step costs more than the step before. That gives a bell with very thin ends. The gap between two heartbeats is such a sum too: many small delays,
some a little longer than usual and some a little shorter.

**When may I use it?** The value is a sum or an average of many small independent parts, and no single part dominates: average scores, errors of a
measurement, counts with a large mean.

**In symbols.** $X \sim \mathcal{N}(\mu, \sigma^2)$ is read "X is normal with mean mu and variance sigma squared". (Some texts write the standard
deviation in the second place. Check which one is meant.) Measure the distance from the mean in standard deviations, $z = \frac{x - \mu}{\sigma}$
([Standardising](../expectation/README.md#standardising)):

```math
\text{density } f(x) = \frac{1}{\sigma \sqrt{2\pi}}\, e^{-z^2/2} \qquad\quad \Phi(z) = \text{share of the values below } z
```

There is no simple formula for the area $\Phi$ ("phi"). Computers add it up in small steps, and everybody remembers a few values:

| $z$ | 1 | 1.28 | 1.64 | 1.96 | 2.33 | 2.5 | 3 | 4 | 5.61 |
|---|---|---|---|---|---|---|---|---|---|
| below $z$ | 84.1% | 90% | 95% | 97.5% | 99% | 99.4% | 99.87% | 99.997% | 99.999999% |
| above $z$ | 15.9% | 10% | 5% | 2.5% | 1% | 0.62% | 0.13% | 0.003% | 1 in 100 million |

Both sides together: **68%** of all values are within 1 standard deviation of the mean, **95%** within 2, and **99.7%** within 3.

The heartbeat: $z = (1010 - 1000) / 4 = 2.5$. A healthy node is that late in 0.62% of the gaps, once in 160.

![Coins turn into a bell, and the areas under the bell](images/normal.svg)

**What to look at:** left, 4 coins are already close to the curve and 100 coins lie on it. Right, the areas for 1, 2 and 3 standard deviations. 1.96
leaves 2.5% on each side, 5% together: error bars use it.

**Why it is true** that the curve is $e^{-z^2/2}$. Take $n$ coins and stand $d$ heads above the middle:

1. *One step out.* From $k$ to $k + 1$ heads the number of ways changes by the factor $\frac{n - k}{k + 1}$. With $k = \frac{n}{2} + d$ this is
   $1 - \frac{2d + 1}{n/2 + d + 1}$. For many coins that is about $1 - \frac{d + 1/2}{n/4}$, and $n/4$ is the variance $\sigma^2$.
2. *Take the logarithm.* $\ln(1 - x)$ is about $-x$ for a small $x$ ([Small changes](../derivatives/README.md#small-changes-linear-approximation)). So
   this step lowers the logarithm of the probability by $(d + \frac{1}{2}) / \sigma^2$: the farther out you are, the more a step costs.
3. *Add up all steps.* From 0 to $d$ that is $\frac{1}{2} + \frac{3}{2} + \dots + (d - \frac{1}{2}) = \frac{d^2}{2}$, divided by $\sigma^2$. The
   logarithm has fallen by $\frac{d^2}{2 \sigma^2} = \frac{z^2}{2}$, so the probability has been multiplied by $e^{-z^2/2}$.

Test it: 55 of 100 heads is $z = 1$, and $0.0796 \cdot e^{-1/2} = 0.0483$. The exact value is 0.0485. The argument says "about" twice and it is only
about coins, so it shows the idea and is not a full proof. That almost *every* sum of many small independent parts gives the same curve is the
[central limit theorem](../averages_tails/README.md#the-central-limit-theorem).

*Its mean and standard deviation.* Let $\varphi(z) = \frac{1}{\sqrt{2\pi}} e^{-z^2/2}$ (small "phi"). It is symmetric, so the mean is 0. For the
variance, look at the function $-z \varphi(z)$. Its slope is $z^2 \varphi(z) - \varphi(z)$
([product rule](../derivatives/README.md#rules-for-derivatives); the slope of $\varphi$ is $-z \varphi$). It starts at 0 on the far left and ends at 0
on the far right, so it goes up as much as it goes down. Therefore the area under $z^2 \varphi(z)$, which is the variance, equals the area under
$\varphi(z)$, which is 1. And $\mu + \sigma Z$ has the mean $\mu$ and the standard deviation $\sigma$.

<details><summary>Optional: where does the 2π come from, and how do you make bell numbers from uniform ones?</summary>

Take two independent bell numbers $x$ and $y$ as a point in the plane. Its density is $c^2 e^{-x^2/2} e^{-y^2/2} = c^2 e^{-r^2/2}$ with an unknown
constant $c$. It depends only on the distance $r$ from the centre, so all directions are equally likely.

A thin ring at the distance $r$ has the area $2 \pi r$ times its thickness, so it holds $2 \pi c^2 \cdot r e^{-r^2/2}$ times its thickness. The slope
of $-e^{-r^2/2}$ is $r e^{-r^2/2}$. So all rings outside $r$ hold $2 \pi c^2 e^{-r^2/2}$ together. For $r = 0$ this is everything, that is 1. So
$c = \frac{1}{\sqrt{2\pi}}$, and the share outside $r$ is $e^{-r^2/2}$: the number $r^2/2$ is exponential with mean 1.

Go backwards and you can *make* bell numbers from two uniform numbers between 0 and 1: distance $r = \sqrt{-2 \ln U_1}$, direction $2 \pi U_2$, and
$Z = r \cos(2 \pi U_2)$. This is the **Box-Muller** method ([more ways](../randomness/README.md#making-any-distribution-from-uniform-numbers)).

</details>

**Careful.** *"The alarm fires at 5.61 standard deviations, so it is wrong once in 100 million gaps."* Only if the gaps are normal. Real gaps contain
rare long pauses: one part that dominates the sum. In the replication module such an alarm was wrong in 0.51% of the gaps, once in 200. The thin ends
are the first thing that fails. So describe response times with percentiles and not with a bell, which would even allow negative times.

**Your turn.** The nightly backup follows a bell curve: $200 \pm 20$ GB. How much space covers 99% of the nights? In how many of 10,000 nights is the
backup larger than 260 GB?

<details><summary>Answer</summary>

99% lie below $z = 2.33$: $200 + 2.33 \cdot 20 = 246.6$ GB. 260 GB is $z = 3$, and 0.13% of the values are larger: about 13 of 10,000 nights.

</details>

**Where it is used.**
[replication: how late is too late for a heartbeat?](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning) ·
[evals: 1.96 in the error bar of a score](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number) ·
[transformer: the first weights are drawn from N(0, 0.02²)](https://github.com/aman1117/ml/blob/main/transformer/README.md#8-training) ·
[finetuning: 4 bits for weights that follow a bell curve](https://github.com/aman1117/ml/blob/main/finetuning/README.md#qlora-and-nf4-conceptually) ·
[architecture: the limit 148 of a chi-square test](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy)
(the program there computes it from a bell curve, because the cube root of a chi-square number is almost normal: the Wilson-Hilferty approximation)

---

## Lognormal: products of many factors

**The question.** Half of the answers of a chatbot have at most 40 tokens. You plan the GPUs for 1,000 answers: $1000 \cdot 40 = 40{,}000$ tokens. The
real total is 51,000, and that is not an accident. Where do the other 11,000 tokens come from?

**Small example.** An answer starts with 40 tokens. Two things influence it, and each of them doubles the length or halves it, with a fair coin. The
four equally likely results:

- double, double: 160 tokens
- double, halve: 40 tokens
- halve, double: 40 tokens
- halve, halve: 10 tokens

The median is 40. The mean is $(160 + 40 + 40 + 10) / 4 = 62.5$. Doubling and halving are equally likely, so they cancel in the *median*. But doubling
adds 40 tokens and halving takes away only 20. So the *mean* is higher.

**When may I use it?** The value is a product of many independent factors. In other words: every influence changes it by some *percent*. Often a good
first try for response times, file sizes and lengths of answers.

**In symbols.** $\ln X$ is normal with mean $\mu$ and standard deviation $\sigma$, so $X = e^{\mu + \sigma Z}$ with a bell number $Z$:

```math
\text{median } e^{\mu} \qquad\quad \text{mean } e^{\mu + \sigma^2/2} \qquad\quad \text{standard deviation } \text{mean} \cdot \sqrt{e^{\sigma^2} - 1} \qquad\quad \text{p99 } e^{\mu + 2.33 \sigma}
```

For the chatbot $\mu = \ln 40$ and $\sigma = 0.7$. Median 40, mean $40 \cdot e^{0.245} = 51.1$, standard deviation 40.6, p99 $40 \cdot e^{1.63} = 204$
tokens.

Note that $\mu$ and $\sigma$ belong to the logarithm. $\sigma = 0.7$ is not a number of tokens, it is a *factor*: $e^{0.7} \approx 2$. About 68% of
the answers are within a factor of 2 of the median, between 20 and 80 tokens.

![Answer lengths on a normal and on a logarithmic scale](images/lognormal.svg)

**What to look at:** left, the long right side pulls the mean above the median. Right, the same answers, but every step to the right doubles the
length: a bell.

**Why it is true.**

1. *A bell on the log scale.* The logarithm of a product is a sum of logarithms
   ([Rules of logarithms](../exponents_logs/README.md#rules-of-logarithms)), and a sum of many independent parts is close to a bell curve.
2. *Median and percentiles.* $e^x$ always goes up, so percentiles move along ([first lesson](#probabilities-densities-and-cumulative-curves)). The
   median of $\mu + \sigma Z$ is $\mu$, so the median of $X$ is $e^{\mu}$.
3. *The mean.* We need the average of $e^{\sigma Z}$. It is the area under $e^{\sigma z} \cdot e^{-z^2/2}$, times $\frac{1}{\sqrt{2\pi}}$. Rewrite the
   exponent:

   $$\sigma z - \frac{z^2}{2} = \frac{\sigma^2}{2} - \frac{(z - \sigma)^2}{2}$$

   (Multiply out the right side to check it.) So the function is $e^{\sigma^2/2}$ times a bell curve that has moved to the right by $\sigma$. The area
   under a moved bell curve is still 1. What is left is $e^{\sigma^2/2}$.
4. *The standard deviation.* $X^2 = e^{2\mu + 2\sigma Z}$ is lognormal again, with $2\sigma$ in the place of $\sigma$. So
   $\mathbb{E}[X^2] = e^{2\mu + 2\sigma^2}$. Subtract the square of the mean, $e^{2\mu + \sigma^2}$. What is left is the square of the mean times
   $(e^{\sigma^2} - 1)$. Take the root.

**From your dashboard to $\mu$ and $\sigma$.**

- You know p50 and p99: $\mu = \ln(\text{p50})$ and $\sigma = \ln(\text{p99} / \text{p50}) / 2.33$.
- You know the mean $m$ and the ratio $c$ of standard deviation and mean: $\sigma^2 = \ln(1 + c^2)$ and $\mu = \ln m - \sigma^2/2$.

**Careful.** Two different traps:

- *"51 ± 41 tokens, so most answers have between 10 and 92."* Plus and minus belongs to symmetric curves. Here say "40, times or divided by 2".
- *"I average the logarithms and take e to that power. That is the mean."* No, that is the
  [geometric mean](../statistics/README.md#averages-that-mislead), and here it equals the median: 40, not 51.

**Your turn.** Your service has a p50 of 20 ms and a p99 of 100 ms. Suppose that the latencies are lognormal. What are $\sigma$ and the mean?

<details><summary>Answer</summary>

$\sigma = \ln(100/20) / 2.33 = 1.61 / 2.33 = 0.69$. The mean is $20 \cdot e^{0.69^2/2} = 20 \cdot 1.27 = 25.4$ ms.

</details>

**Where it is used.**
[serving: lengths of answers in a batch](https://github.com/aman1117/ml/blob/main/serving/README.md#4-batching-static-dynamic-continuous) ·
[caching: why the p50 is 0.44 ms when the mean is 0.5 ms](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) ·
[networking: which share of the receivers is too slow for 720p?](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) ·
[principal: a decision when you are not sure of the weights](https://github.com/aman1117/system-design/blob/main/principal/README.md#6-decision-matrices-and-sensitivity-what-would-have-to-be-true)

---

## Zipf, Pareto and the 80/20 rule

**The question.** Your site has one million items. The cache has room for 10,000 of them, that is 1%. What share of the reads can it answer: 1%, 10%
or 68%?

**Small example.** Five items. The second is read half as often as the first, the third a third as often, and so on:

| Rank | 1 | 2 | 3 | 4 | 5 | Sum |
|---|---|---|---|---|---|---|
| weight | 1 | 1/2 | 1/3 | 1/4 | 1/5 | 2.283 |
| share of the reads | 43.8% | 21.9% | 14.6% | 10.9% | 8.8% | 100% |

A cache for 2 of the 5 items answers $1.5 / 2.283 = 0.66$, or 66% of the reads.

**When may I use it?** There is no typical size: a few items are huge, most are small, and ten times larger is always the same factor rarer, whether
you go from 10 to 100 or from a million to ten million. That is called a **power law**. Examples: popularity of pages and words, followers, sizes of
customers. A distribution with so many giants is **heavy-tailed**: extreme values are far more frequent than in a
[bell curve](#the-normal-distribution).

**In symbols.** There are two views of the same law. **Zipf's law** gives the popularity of the item with rank $r$ among $N$ items. The exponent $s$
says how steep it is:

```math
p(r) = \frac{r^{-s}}{H_N} \qquad H_N = 1 + \frac{1}{2^s} + \dots + \frac{1}{N^s} \qquad\quad \text{share of the top } k: \; \frac{H_k}{H_N}
```

In the table $s = 1$ and $H_5 = 2.283$. For $s = 1$ there is a shortcut, $H_n \approx \ln n + 0.577$
([Harmonic sums](../sequences_sums/README.md#harmonic-sums)). The question: $H_{10{,}000} / H_{1{,}000{,}000} = 9.79 / 14.39$, that is **68%**.

The **Pareto distribution** gives the size $X$ of a random item. $m$ is the smallest possible size, and the exponent is called $\alpha$ ("alpha"):

```math
P(X > x) = \left(\frac{m}{x}\right)^{\alpha} \qquad\quad \text{mean } \frac{\alpha m}{\alpha - 1} \;\; (\alpha > 1) \qquad\quad \text{standard deviation } \frac{m}{\alpha - 1} \sqrt{\frac{\alpha}{\alpha - 2}} \;\; (\alpha > 2)
```

"Ten times larger is $10^\alpha$ times rarer." For a smaller $\alpha$ the mean or the standard deviation is infinite. Both views fit together: about
$r = N (m/x)^\alpha$ items are larger than $x$, so the item of rank $r$ has the size $m (N/r)^{1/\alpha}$. That is Zipf's law with $s = 1/\alpha$.

![Popularity by rank, the share answered by a cache, and the 80/20 rule repeated](images/zipf.svg)

**What to look at:** left, on two log scales the law is a straight line. Middle, everything depends on the exponent: with $s = 0.6$ the same cache
answers only 16%. Right, the largest 20% hold 80%, *and the largest 20% of those* hold 80% of that: 4% hold 64%. Such a curve, the share of the total
that the largest items hold, is a **Lorenz curve**.

**Why it is true.**

1. *The mean of a Pareto.* The mean of a positive quantity is the area under $P(X > x)$
   ([Infinite tails](../integrals/README.md#infinite-tails-and-numerical-areas)). From 0 to $m$ this curve is 1: area $m$. After that, the area under
   $(m/x)^\alpha$ is $\frac{m}{\alpha - 1}$ if $\alpha > 1$, and infinite otherwise. Together:
   $m + \frac{m}{\alpha - 1} = \frac{\alpha m}{\alpha - 1}$.
2. *The standard deviation.* The average of $X^2$ is the area under $2x \cdot P(X > x)$. (This is the rule of step 1 for the quantity $X^2$: when $x$
   grows by a tiny $h$, its square grows by about $2xh$.) The area is $m^2 + \frac{2 m^2}{\alpha - 2} = \frac{\alpha m^2}{\alpha - 2}$ if
   $\alpha > 2$, and infinite otherwise. Subtract the square of the mean and simplify: the variance is
   $\frac{\alpha m^2}{(\alpha - 1)^2 (\alpha - 2)}$.
3. *The 80/20 rule,* also called the **Pareto principle** (for $\alpha > 1$, so that there is a mean). Look only at the items larger than some size
   $c$. Among them, the share larger than $x$ is
   $\left(\frac{m}{x}\right)^\alpha / \left(\frac{m}{c}\right)^\alpha = \left(\frac{c}{x}\right)^\alpha$. This is the same law again, starting at $c$
   (that is what "no typical size" means). So their mean is $c/m$ times the mean of all items. If they are the top share $q$, then $(m/c)^\alpha = q$,
   so $c/m = q^{-1/\alpha}$. They hold $q \cdot q^{-1/\alpha} = q^{1 - 1/\alpha}$ of the total.

For 80/20 we need $0.2^{1 - 1/\alpha} = 0.8$, so $1 - 1/\alpha = \ln 0.8 / \ln 0.2 = 0.139$ and $\alpha = 1.16$. Then the top 40% hold
$0.4^{0.139} = 0.88$ of everything: a cache of twice the size gains only 8 points.

**Careful.**

- *"The average account has 200 followers, so plan for 200."* For $\alpha = 1.16$ the mean is 7.2 times the smallest size, but 90% of the items are
  smaller than the mean, and the median is only 1.8 times the smallest size. A few giants carry the mean, and the standard deviation is infinite: the
  average of your data jumps whenever a new giant appears. Plan for the largest one.
- *"80/20 is a law of nature."* It is one value of the exponent. Measure yours before you promise a hit ratio.

The **Gini coefficient** puts this inequality into one number: half of the average difference between two random items, divided by the mean. 0 means
that all are equal, almost 1 that one item has everything. Items with 1, 1 and 8 reads give 0.47, an 80/20 Pareto gives 0.76.

**Your turn.** 100,000 keys with $s = 1$. $H_{100{,}000} = 12.09$ and $H_{1{,}000} = 7.49$. (a) What share of the reads goes to the hottest key? (b)
To the top 1,000 keys? (c) You double the number of machines. What changes for the machine that holds the hottest key?

<details><summary>Answer</summary>

(a) $1 / 12.09 = 0.083$: 8.3%. (b) $7.49 / 12.09 = 0.62$: 62% for 1% of the keys. (c) Almost nothing. One key lives on one machine, so this machine
still gets at least 8.3% of all reads.

</details>

**Where it is used.**
[caching: hit ratio from the popularity curve](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget) ·
[partitioning: hot keys](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#8-hot-keys-and-the-celebrity-problem) ·
[tokenizer: how often is each token used?](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#7-vocabulary-size-compression-vs-parameters-vs-rare-tokens) ·
[interviews: 80/20 decides the size of a cache](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#2-back-of-the-envelope-estimates) ·
[replication: a few very slow messages](https://github.com/aman1117/system-design/blob/main/replication/README.md#7-probabilistically-bounded-staleness-how-eventual-is-eventual)

---

## Sampling without putting back

**The question.** You have 100 workers, and every customer gets 5 of them at random. One customer sends a request that crashes every worker it
touches, so 5 workers are gone. How likely is it that another customer has lost at least one worker? And all five?

**Small example.** 5 servers hold copies: A, B, C, D and E. A write has reached A and B. A read asks 2 different servers, chosen at random. There are
10 possible pairs: AB, AC, AD, AE, BC, BD, BE, CD, CE, DE. Three of them, CD, CE and DE, miss the write. So the read misses it with probability
$3/10$.

![All ten pairs of servers, and the overlap of two groups of workers](images/overlap.svg)

**What to look at:** left, the ten pairs. Right (the scale is logarithmic), two groups of 5 out of 100 workers: 77% share no worker, 21% share one,
and only 1 in 75 million shares all five.

**When may I use it?** There is a fixed group of $N$ things and $K$ of them are marked. You take $n$ *different* ones at random and count the marked
ones. Nothing can be taken twice.

**In symbols.** The count $X$ is called **hypergeometric**. In the example $N = 5$, $K = 2$ and $n = 2$:

```math
P(X = k) = \frac{\binom{K}{k} \binom{N - K}{n - k}}{\binom{N}{n}} \qquad\quad \text{mean } n \frac{K}{N} \qquad\quad \text{standard deviation } \sqrt{n \, \frac{K}{N} \left(1 - \frac{K}{N}\right) \cdot \frac{N - n}{N - 1}}
```

"Choose the $k$ marked ones, choose the rest from the unmarked ones, and divide by all choices." The read misses the write with $k = 0$:
$\binom{2}{0} \binom{3}{2} / \binom{5}{2} = 1 \cdot 3 / 10$.

The workers: another customer shares none with probability $\binom{95}{5} / \binom{100}{5} = 0.770$. So **23%** of the customers lose at least one
worker. All five: $1 / \binom{100}{5}$, **1 in 75 million**.

**Why it is true.**

1. *The formula.* All $\binom{N}{n}$ groups are equally likely, so count the good ones and divide. A good group is a choice of $k$ marked things
   together with a choice of $n - k$ unmarked things, so [multiply](../counting/README.md#multiply-choices-add-cases).
2. *The mean.* Look at one of the $n$ draws, for example the last. If you know nothing about the others, it is marked with probability $K/N$, like the
   first one. Averages add even if the draws depend on each other: $n \frac{K}{N}$. In the example: 0.8.
3. *The standard deviation.* A marked thing that is gone leaves fewer for the next draw, so the draws are not independent. Each draw alone has the
   variance $v = \frac{K}{N}(1 - \frac{K}{N})$, and each pair of draws has the same [covariance](../expectation/README.md#covariance-and-correlation)
   $c$: $\mathrm{Var}(X) = n v + n (n-1) c$. This $c$ belongs to two draws, so it does not depend on $n$. To find it, use a trick: take *everything*,
   $n = N$. Then $X = K$ for sure and the variance is 0. So $0 = N v + N (N-1) c$, which gives $c = -\frac{v}{N - 1}$. Put it in:
   $\mathrm{Var}(X) = n v \left(1 - \frac{n-1}{N-1}\right) = n v \cdot \frac{N - n}{N - 1}$.

The last factor is the only difference to the [binomial](#bernoulli-and-binomial). It is 1 if you take one thing and 0 if you take everything.

**Careful.** *"An agent solved a task in 7 of 10 runs. If I pick 3 of these runs, all three are good in 0.7 · 0.7 · 0.7 = 34% of the cases."* That
would be right if you put each run back. But they are different runs: $\frac{7}{10} \cdot \frac{6}{9} \cdot \frac{5}{8} = 0.292$. For large groups the
difference disappears: $0.95^5 = 0.774$ is close to the 0.770 above. If you take at most a twentieth of the group, both are fine for the usual counts.
But not for very rare ones: all five workers shared is 1 in 75 million, and with putting back it would be $0.05^5$, 1 in 3.2 million.

**Your turn.** A model writes 10 programs for one task, and 4 of them are correct. You show the user 3 of the 10, chosen at random. How likely is it
that at least one of them is correct? (This number is called pass@3.)

<details><summary>Answer</summary>

All three are wrong with probability $\binom{6}{3} / \binom{10}{3} = 20 / 120 = 1/6$. So at least one is correct with probability $5/6$, or 83%.

</details>

**Where it is used.**
[reliability: how many customers does one bad customer hurt?](https://github.com/aman1117/system-design/blob/main/reliability/README.md#14-cells-shuffle-sharding-and-static-stability) ·
[replication: a read that misses the write](https://github.com/aman1117/system-design/blob/main/replication/README.md#7-probabilistically-bounded-staleness-how-eventual-is-eventual) ·
[evals: pass@k and pass^k from recorded samples](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance) ·
[estimation: data loss when 10 of 1,000 nodes die](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss) ·
[interviews: tenants that share a flooded partition](https://github.com/aman1117/system-design/blob/main/interviews/35-logging-platform.md#62-ingestion-kafka-as-the-write-ahead-log-parsing-and-pii-scrubbing)

---

## The fastest, the slowest, the k-th

**The question.** A page asks 100 servers at the same time and is ready when the last answer has arrived. Every server answers in 10 ms, but 1 call in
100 takes a whole second. How many *pages* take a second: 1 in 100, 1 in 10, or more?

**Small example.** Two calls. Each is fast (F) with probability 0.9 and slow (S) with probability 0.1:

| What happens | FF | FS | SF | SS |
|---|---|---|---|---|
| probability | 0.81 | 0.09 | 0.09 | 0.01 |
| you wait for **both**: the slowest decides | fast | slow | slow | slow |
| you take the **first** answer: the fastest decides | fast | fast | fast | slow |

- Waiting for both is fast only if **all** are fast: $0.9 \cdot 0.9 = 0.81$. So it is slow with probability $1 - 0.81 = 0.19$, almost twice as often
  as one call.
- Taking the first answer is slow only if **all** are slow: $0.1 \cdot 0.1 = 0.01$, ten times less often than one call.

So there is only one thing to calculate: "all of them". Multiply. And "at least one" is 1 minus "none".

**In symbols.** Look at the clock at time $x$. One call is done by then with probability $p = F(x)$. There are $n$ independent calls:

| You wait for | "Done at time x" means | Probability |
|---|---|---|
| the slowest of $n$ | all $n$ are done | $p^n$ |
| the fastest of $n$ | not all $n$ are still running | $1 - (1 - p)^n$ |
| the $k$-th of $n$ | at least $k$ are done | $\sum_{j=k}^{n} \binom{n}{j} p^j (1 - p)^{n - j}$ |

Books write the sorted times as $X_{(1)} \le X_{(2)} \le \dots \le X_{(n)}$, with the index in brackets, and call them **order statistics**. $X_{(1)}$
is the fastest, $X_{(n)}$ the slowest.

The page: after 10 ms one call is done with $p = 0.99$, and $0.99^{100} = 0.366$. So $1 - 0.366 = 0.634$: **63% of the pages take a second.**

![Fourteen pages with 100 calls each, and the share of slow pages](images/fan_out.svg)

**What to look at:** left, one row is one page. Red dots are rare, but most rows have one. Right, the red curve crosses 50% at 69 calls. With 0.1%
slow calls the same happens at 693 calls: better servers move the problem, they don't remove it.

**Why it is true.** The slowest call is done at time $x$ exactly when *every* call is done. The calls are independent, so their probabilities
multiply: $p \cdot p \cdots p = p^n$. The fastest call is *not* done exactly when every call is still running. That has the probability $(1 - p)^n$,
and everything else is $1 - (1 - p)^n$. For the $k$-th, ask each call "are you done at time x?". The number of yes answers is
[binomial](#bernoulli-and-binomial). Add up the cases with $k$ or more.

**The p99 of 100 parallel calls.** Turn the question around: which time do 99% of the *pages* meet? We need $p^{100} = 0.99$, so
$p = 0.99^{1/100} = 0.9999$. The p99 of the page is the **p99.99 of one call**. The median page needs $p = 0.5^{1/100} = 0.993$, so half of the pages
are slower than 99.3% of the calls. An example without any pauses: [lognormal](#lognormal-products-of-many-factors) calls with a median of 10 ms and
$\sigma = 0.5$. (The last column is about the pauses from above.)

| Calls per page | p50 of the page | p99 of the page | Pages with a slow call, if 1% of the calls are slow |
|---|---|---|---|
| 1 | 10 ms | 32 ms | 1% |
| 10 | 21 ms | 47 ms | 9.6% |
| 100 | 34 ms | 64 ms | 63% |
| 1,000 | 49 ms | 84 ms | 99.996% |

With 100 calls the *typical* page (34 ms) is slower than the p99 of one call (32 ms).

**Two ways out.**

- **Hedging: use the fastest of two.** If a call has no answer after 20 ms, send a second copy to another server and take the first answer. Now a call
  is slow only if *both* copies are slow: $0.01 \cdot 0.01 = 0.0001$. Slow pages: $1 - 0.9999^{100} = 0.01$. That is 1% instead of 63%, for about 1%
  more requests.
- **A quorum: wait for the k-th.** A leader with 4 followers needs only 2 answers, because then 3 of 5 have the data. It is slow only if 3 or 4
  followers are slow: $4 \cdot 0.01^3 \cdot 0.99 + 0.01^4 = 0.000004$. If it waits for all 4, it is slow with probability $1 - 0.99^4 = 0.039$, almost
  ten thousand times as often.

Try both with `./run distributions/fan_out`. Send the second copy too early or too late and see what happens.

![The curves for the fastest, second and slowest of four, and three waits one after the other](images/kth.svg)

**What to look at:** left, waiting for 2 of 4 has a better p99 (17 ms) than a single replica (32 ms). Right, why the slowest of three
[exponential](#exponential-waiting-without-memory) waits takes 1.83 times the mean.

**How long does it take on average?**

- *Exponential waits with mean 1.* While $n$ are running, the first one ends after $\frac{1}{n}$, because rates add. The others have no memory, so the
  next of the $n - 1$ ends after another $\frac{1}{n-1}$, and so on. The slowest takes $1 + \frac{1}{2} + \dots + \frac{1}{n}$
  ([Harmonic sums](../sequences_sums/README.md#harmonic-sums)): 1.83 for 3 followers, 5.2 for 100 calls. The stages are independent, so their
  variances add up too: $1 + \frac{1}{4} + \dots + \frac{1}{n^2}$.
- *Uniform numbers between 0 and 1.* The $k$-th of $n$ is at $\frac{k}{n+1}$ on average, because $n$ random points cut the line into $n + 1$ pieces
  with the same average length. (Put $n + 1$ random points on a circle. No arc is special, so all have the same average. Now cut the circle open at
  one of the points.) So two random points are 1/3 apart, and from the smallest to the largest of $n$ points it is $\frac{n-1}{n+1}$. And in a lottery
  for places in a queue, 10,000 accounts together get the best place at $\frac{1}{10{,}001}$: almost the front.
- *Bell curves.* The best of 12 random scores is 1.63 standard deviations above the mean on average. (There is no simple formula for it. The check
  program adds up small areas.) If you try 12 equally good prompts and report the best score, you report luck. This is the **winner's curse**.

**Careful.** Two different traps:

- *"Every server has a p99 of 100 ms, so the page has a p99 of 100 ms too."* With 100 calls only 37% of the pages meet 100 ms.
- *"63% of the pages are slow, whatever the reason is."* The formula needs independent calls. If the whole network hangs 1% of the time, then 1% of
  the pages are slow. But then the second copy hangs too, and it adds load.

**Your turn.** Three replicas, and each is slow in 5% of the calls. How often are you slow if you wait for (a) all three, (b) the first one, (c) two
of the three?

<details><summary>Answer</summary>

(a) $1 - 0.95^3 = 0.143$: 14.3%. (b) $0.05^3 = 0.000125$: 0.0125%. (c) You are slow if at least 2 are slow:
$3 \cdot 0.05^2 \cdot 0.95 + 0.05^3 = 0.007$: 0.7%.

</details>

**Where it is used.**
[estimation: fan-out amplification](https://github.com/aman1117/system-design/blob/main/estimation/README.md#92-fan-out-amplification) ·
[reliability: hedged requests](https://github.com/aman1117/system-design/blob/main/reliability/README.md#11-hedged-requests-and-tail-tolerance) ·
[consensus: a majority has a short tail](https://github.com/aman1117/system-design/blob/main/consensus/README.md#10-the-cost-of-consensus-latency-throughput-geography) ·
[distributed: every training step waits for the slowest GPU](https://github.com/aman1117/ml/blob/main/distributed/README.md#16-failure-modes-at-scale) ·
[evals: the best of 12 noisy scores is too good](https://github.com/aman1117/ml/blob/main/evals/README.md#13-goodhart-overfitting-to-the-eval)

---

## Mixtures

**The question.** You switch off a broken feature. After 0.2 seconds, 98% of your servers know it. Your dashboard says: "p99 = 59 seconds". Is the
dashboard broken?

**Small example.** 100 servers. 98 of them have a connection and learn it after 0.2 s. The other 2 have lost their connection and learn it when they
reconnect, for example after 30 s and after 90 s. Sort the times:

$0.2, 0.2, 0.2, \dots, 0.2$ (98 times), then $30, 90$

- The median is 0.2 s.
- The 99th of the 100 is 30 s: that is the p99.
- The mean is $(98 \cdot 0.2 + 30 + 90) / 100 = 1.4$ s. No server took 1.4 s.

Nothing is broken. There are two *kinds* of servers, and the p50 and the p99 look at different kinds.

**When may I use it?** Every value first gets a kind at random and is then drawn from the distribution of its kind: hits and misses, calls with and
without a pause, healthy and sick servers.

**In symbols.** Kind 1 has the share $w_1$, the curve $F_1$ and the mean $\mu_1$, and kind 2 has $w_2$, $F_2$ and $\mu_2$:

```math
F(x) = w_1 F_1(x) + w_2 F_2(x) \qquad\quad \text{mean } w_1 \mu_1 + w_2 \mu_2 \qquad\quad \text{variance} = \text{inside} + \text{between}
```

The variance has the two parts from [Averages of averages](../expectation/README.md#averages-of-averages-total-expectation). Suppose the lost servers
reconnect at a random moment within 120 s, 60 s on average. Then the mean is $0.98 \cdot 0.2 + 0.02 \cdot 60 = 1.4$ s and the standard deviation is
9.7 s, almost seven times the mean.

For percentiles there is a simple rule. Let the slow kind have the share $w$, and let every slow value be above every fast one. If $w$ is more than
1%:

```math
P(\text{a slow value is above the p99}) = \frac{0.01}{w}
```

Here $0.01 / 0.02 = \frac{1}{2}$: the p99 is the *median of the slow servers*, 60 s.

![The top of the curve of two kinds of servers, and the p99 for different shares of slow servers](images/mixture.svg)

**What to look at:** left, the curve jumps to 98% at once and then climbs slowly. The 99% line meets it in the middle of the slow part. Right, the p99
against the share of slow servers: flat at 0.2 s, and then a cliff at 1%.

**Why it is true.** "At most $x$" happens with kind 1 or with kind 2, never with both. Add the two cases
([Conditional probability](../probability/README.md#conditional-probability)): that is the first formula. For the second one, 1% of *all* values are
above the p99. All of these are slow values. The slow values are the share $w$ of all. So inside the slow kind they are the share $0.01 / w$.

**The cliff.** Below 1% the p99 is a fast value. Just above 1% it falls into the slow kind:

| Share of slow servers | 0.5% | 0.9% | 1.1% | 2% | 5% | 10% |
|---|---|---|---|---|---|---|
| p99 | 0.2 s | 0.2 s | 10.9 s | 60 s | 96 s | 108 s |

So a p99 that jumps from 0.2 s to 11 s can have a tiny cause: 0.2 percentage points more lost connections.

**Careful.** *"I take the average of the p99s of my 20 hosts."* All hosts get the same traffic. 19 always need 10 ms and one always needs 1,000 ms.
The average of the 20 numbers is 59.5 ms. But 5% of all requests need 1,000 ms, so the real p99 is 1,000 ms. Percentiles of a mixture have to be read
from the *mixed* curve. Add up the histograms first ([Percentiles and tail latency](../averages_tails/README.md#percentiles-and-tail-latency)).

**Other names you will meet.** Here only their stories. The links lead to the formulas:

| Name | Its story | Mean | You meet it in |
|---|---|---|---|
| Gaussian mixture | several clusters, each one a bell | weighted average | test data for [vector search](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#82-vector-search-why-exact-k-nn-does-not-scale) |
| Beta($a$, $b$) | a share between 0 and 1: the $a$-th smallest of $a + b - 1$ uniform numbers | $\frac{a}{a + b}$ | [the part of a hash ring that one node owns](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#4-consistent-hashing-the-ring-and-virtual-nodes), [beliefs about a rate](../inference/README.md#updating-beliefs-with-data) |
| Dirichlet | several shares that add up to 1, like the pieces between random cuts | equal pieces: $\frac{1}{n}$ each | the arcs of the same hash ring |
| Gumbel | the largest of very many exponential waits, $n$ of them, minus $\ln n$ | 0.577 | [refreshing a cache early](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) |
| Chi-square with $k$ degrees of freedom | the sum of $k$ squared bell numbers | $k$ | [do the counts fit?](../inference/README.md#chi-square-do-the-counts-fit) |
| Boltzmann or Gibbs | probabilities proportional to $e^{\text{score}}$ | depends on the scores | [softmax](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp), [learning from preferences](https://github.com/aman1117/ml/blob/main/finetuning/README.md#from-the-rlhf-objective-to-a-classification-loss), restricted Boltzmann machines |

**Your turn.** A cache answers 97% of the reads in 1 ms. A miss takes between 20 and 80 ms, all values equally likely. What is the p99? Which hit
ratio do you need for a p99 of 1 ms?

<details><summary>Answer</summary>

$0.01 / 0.03 = 1/3$ of the misses are slower than the p99. The slowest third of the interval from 20 to 80 begins at 60, so the p99 is 60 ms. For 1
ms, fewer than 1% may miss: more than 99% hits.

</details>

**Where it is used.**
[architecture: how fast does a kill switch reach everybody?](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy) ·
[caching: which misses set the p99?](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) ·
[estimation: why averages lie](https://github.com/aman1117/system-design/blob/main/estimation/README.md#91-why-averages-lie) ·
[observability: ten p99s and one sick host](https://github.com/aman1117/system-design/blob/main/observability/README.md#4-percentiles-and-why-you-cannot-average-them)

---

## Which story? One table

![How the distributions of this module are related](images/map.svg)

**What to look at:** start on the left with one yes/no try and follow the arrows. Every arrow is something you *do*: count, wait, make the steps tiny,
add up, multiply. Three stories stand alone: all values equally likely (uniform), no typical size (Pareto), and several kinds at once (mixture).

| Story | Distribution | Mean | Standard deviation | Used for |
|---|---|---|---|---|
| one yes/no try | Bernoulli($p$) | $p$ | $\sqrt{p (1-p)}$ | [keep 1 log line in 20](https://github.com/aman1117/system-design/blob/main/observability/README.md#8-logs-and-wide-structured-events) |
| successes in $n$ independent tries | Binomial($n$, $p$) | $n p$ | $\sqrt{n p (1-p)}$ | [spare servers](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting), quorums, A/B splits |
| marked things in a sample without putting back | Hypergeometric($N$, $K$, $n$) | $n \frac{K}{N}$ | $\sqrt{n \frac{K}{N} (1 - \frac{K}{N}) \frac{N-n}{N-1}}$ | [shuffle sharding](https://github.com/aman1117/system-design/blob/main/reliability/README.md#14-cells-shuffle-sharding-and-static-stability), pass@k |
| tries until the first success | Geometric($p$) | $\frac{1}{p}$ | $\frac{\sqrt{1-p}}{p}$ | [retries](https://github.com/aman1117/system-design/blob/main/api_design/README.md#1-why-api-design-is-a-system-design-topic), chunk lengths |
| tries until the $r$-th success | Negative binomial($r$, $p$) | $\frac{r}{p}$ | $\frac{\sqrt{r (1-p)}}{p}$ | [filtered search](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#62-partitioning-multi-tenancy-and-filtered-search) |
| many rare events, counted in a window | Poisson($\lambda$) | $\lambda$ | $\sqrt{\lambda}$ | [error counts](https://github.com/aman1117/system-design/blob/main/reliability/README.md#13-deployment-safety-most-outages-are-changes), arrivals |
| wait for something that can come at any moment | Exponential(rate $\lambda$) | $\frac{1}{\lambda}$ | $\frac{1}{\lambda}$ | [time to a failure](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#2-back-of-the-envelope-estimates) |
| $k$ such waits, one after the other | Erlang($k$, $\lambda$) | $\frac{k}{\lambda}$ | $\frac{\sqrt{k}}{\lambda}$ | [regular arrivals in a queue](https://github.com/aman1117/system-design/blob/main/estimation/README.md#8-queueing-iii-variance-matters-pollaczek-khinchine-and-kingman) |
| the fastest of $n$ such waits | Exponential(rate $n \lambda$) | $\frac{1}{n \lambda}$ | $\frac{1}{n \lambda}$ | [the first acknowledgement](https://github.com/aman1117/system-design/blob/main/replication/README.md#2-single-leader-replication-one-log-many-followers) |
| the slowest of $n$ such waits | order statistic | $\frac{1}{\lambda} (1 + \frac{1}{2} + \dots + \frac{1}{n})$ | $\frac{1}{\lambda} \sqrt{1 + \frac{1}{4} + \dots + \frac{1}{n^2}}$ | [fan-out](https://github.com/aman1117/system-design/blob/main/estimation/README.md#92-fan-out-amplification) |
| any value between two limits, equally likely | Uniform($a$, $b$) | $\frac{a+b}{2}$ | $\frac{b-a}{\sqrt{12}}$ | [jitter](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification), crash between checkpoints |
| sum of many small independent parts | Normal($\mu$, $\sigma^2$) | $\mu$ | $\sigma$ | [error bars](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number), first weights |
| product of many factors | Lognormal($\mu$, $\sigma^2$) | $e^{\mu + \sigma^2/2}$ | $\text{mean} \cdot \sqrt{e^{\sigma^2} - 1}$ | [latencies](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point), sizes |
| no typical size, a few giants | Pareto($m$, $\alpha$), Zipf by rank | $\frac{\alpha m}{\alpha - 1}$, infinite if $\alpha \le 1$ | $\frac{m}{\alpha-1} \sqrt{\frac{\alpha}{\alpha-2}}$, infinite if $\alpha \le 2$ | [popular keys](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget), customers |
| first a kind, then a value | Mixture | $w_1 \mu_1 + w_2 \mu_2$ | root of inside + between | [hits and misses](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) |

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "I know the average, so I know what to expect." | 98% need 0.2 s and 2% need 60 s: nobody needs the average of 1.4 s. | Ask for the story and the percentiles first. |
| "Two spares are enough for any fleet." | With 300 servers, 3 are down on average. | Mean plus a few standard deviations: $np + 3 \sqrt{np}$ for a small $p$. |
| "It has failed five times, now it must work." | Independent tries have no memory. | It still takes $1/p$ more tries on average. |
| "60 instead of 50 crashes: 20% more, an alarm!" | A count of 50 varies by $\pm 7$ by luck alone. | Compare with the square root of the count. |
| "Random means uniform." | Uniform between 1 and 100 million gives 91% numbers above 10 million. | Decide what is equally likely: the values or their logarithms. |
| "Three standard deviations never happen." | That is a rule for bell curves. Pauses and products have long tails. | Use percentiles, or fit the right curve and test its tail. |
| "Every server is fast 99% of the time, so the page is too." | $0.99^{100} = 0.37$. | Waiting for all: multiply. |
| "The two copies fail together once in 10,000." | Only if they fail for different reasons. | Look for a common cause before you multiply. |

## Mixed practice

These problems are not sorted by lesson. Finding the story is half of the work. For new numbers and a spaced schedule use `./run review/today`
([how it works](../review/README.md)).

**1.** *(Finish the last step.)* 20 independent calls fail with probability 0.1 each. The number of failures has the mean $20 \cdot 0.1 = 2$ and the
variance $20 \cdot 0.1 \cdot 0.9 = 1.8$. What is its standard deviation?

<details><summary>Answer</summary>

$\sqrt{1.8} = 1.34$. So $2 \pm 1.3$ failures.

</details>

**2.** *(Finish the last two steps.)* A query waits for 3 shards (servers that each hold one part of the data). Each one answers within 50 ms with
probability 0.9, independently. All three answer in time with probability $0.9 \cdot 0.9 \cdot 0.9$, which is … . So the share of the queries that
need more than 50 ms is … .

<details><summary>Answer</summary>

$0.9^3 = 0.729$, so $1 - 0.729 = 0.271$: 27% of the queries, not 10%.

</details>

**3.** Name the distribution. (a) Requests to a service in the next second. (b) Rolls of a die until the first six. (c) Bad disks among 8 disks that
you take from a box of 40 with 5 bad ones. (d) The time until the next request. (e) The number of employees of a random company. (f) The time of a job
when each of many influences makes it some percent longer or shorter. (g) The average score over 5,000 questions.

<details><summary>Answer</summary>

(a) Poisson. (b) Geometric. (c) Hypergeometric. (d) Exponential. (e) Pareto: many tiny ones and a few giants. (f) Lognormal. (g) Normal.

</details>

**4.** A cached copy is refreshed every 40 seconds. The original changes at a random moment. How long is the copy wrong: on average, with which
standard deviation, and in the worst 5% of the cases?

<details><summary>Answer</summary>

Uniform between 0 and 40 s. Average 20 s, standard deviation $40 / \sqrt{12} = 11.5$ s. The worst 5% are the last twentieth of the interval: 38 s or
more.

</details>

**5.** *(You also need [expected values](../expectation/README.md#linearity-of-expectation).)* A service has 100 errors per minute on average. An
alarm fires when a minute has more than 130. Nothing is wrong. How many false alarms do you get per day?

<details><summary>Answer</summary>

$\sqrt{100} = 10$, so 130 is 3 standard deviations above the mean. For a bell curve that happens with probability 0.0013. A day has 1,440 minutes:
$1440 \cdot 0.0013 \approx 2$ false alarms per day. (The exact Poisson calculation gives 2.5, because its upper tail is a little longer than that of
the bell.) If the errors come in bursts, there will be many more.

</details>

**6.** *(You also need [Bayes' rule](../probability/README.md#bayes-rule-with-counts).)* 90% of the reads are hits, and 0.1% of the hits take more
than 100 ms. 10% are misses, and 20% of the misses take more than 100 ms. A read has just taken more than 100 ms. How likely is it that it was a miss?

<details><summary>Answer</summary>

Take 10,000 reads. 9,000 hits give 9 slow ones, 1,000 misses give 200 slow ones. $200 / 209 = 0.96$. The slow part of a mixture belongs almost
completely to the slow kind.

</details>

**7.** A page waits for 50 calls. Each call is slow with probability 2%. You add a second copy for late calls, and the copies are slow independently.
How many pages are slow before and after?

<details><summary>Answer</summary>

Before: $1 - 0.98^{50} = 0.64$, or 64%. After, a call is slow with probability $0.02^2 = 0.0004$, so $1 - 0.9996^{50} = 0.02$, or 2%.

</details>

**8.** You run 10,000 disks, and 2% of them fail per year. How many fail per week on average? In how many weeks per year does none fail?

<details><summary>Answer</summary>

200 per year, that is $200 / 52 = 3.85$ per week. Many disks, each unlikely to fail in a given week: Poisson. $e^{-3.85} = 0.021$, so about one week
per year.

</details>

**9.** *(You also need [logarithms](../exponents_logs/README.md#logarithms).)* One call in 1,000 is slow. At most 5% of your queries may be slow. How
many shards can a query ask in parallel?

<details><summary>Answer</summary>

$0.999^n \ge 0.95$. Take logarithms: $n \le \ln 0.95 / \ln 0.999 = 51.3$, so 51 shards. The shortcut gives almost the same: $0.05 / 0.001 = 50$.

</details>

**10.** The p50 of your latency is 80 ms and the p99 is 800 ms. A colleague reports a mean of 80 ms. Can that be right?

<details><summary>Answer</summary>

Hardly. If the latency is lognormal, $\sigma = \ln 10 / 2.33 = 0.99$ and the mean is $80 \cdot e^{0.99^2/2} = 131$ ms. The colleague has probably
reported the median, or averaged the logarithms.

</details>

**11.** To save money you keep each log line with probability 1/20. One customer had 21 errors. How many of them do you keep on average, and how
likely is it that you keep none?

<details><summary>Answer</summary>

$21 / 20 = 1.05$ on average. None: $0.95^{21} = 0.34$. In one of three such cases the customer has no trace at all in your logs. Keep all errors and
sample only the rest.

</details>

**12.** *(Explain it.)* Your manager asks: "Every one of our 100 services meets its goal of 99% fast answers. Why do users complain?" Answer in three
sentences.

<details><summary>One possible answer</summary>

A page needs all 100 services, and it is as slow as the slowest of them. All 100 are fast at the same time in only $0.99^{100}$, that is 37% of the
cases, so 63% of the pages have to wait for somebody. We must either make each service fast in 99.99% of the calls, or ask fewer services, or send a
second copy of late calls.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. A request goes to 100 servers ("leaves") at the same time and waits for all of them. Each leaf has a p99 of 100 ms. What is the p99 of the request?</summary>

Much more than 100 ms. All 100 leaves are below 100 ms with probability $0.99^{100} = 0.37$, so 63% of the requests are above. The p99 of the request
is the $0.99^{1/100} = 0.9999$ quantile of a leaf, its p99.99. This assumes independent leaves.

</details>

<details><summary>2. When may you use the binomial distribution? Give an example where it fails.</summary>

A fixed number of tries, the same success probability for each, independent of each other, and you count the successes. It fails for servers that
share a rack, a deploy or a bug: they go down together, so "many down at once" is far more likely than the formula says. It also fails when you draw
from a small group without putting back (hypergeometric).

</details>

<details><summary>3. You keep two spare servers. The fleet grows from 60 to 300 servers. Is N+2 still fine?</summary>

No. At 1% downtime the mean number of servers down grows from 0.6 to 3, and more than two are down 58% of the time instead of 2.2%. The mean grows
with $n$ and the spread with $\sqrt{n}$, so plan $np + 3\sqrt{np}$ spares: about 8.

</details>

<details><summary>4. Errors went from 100 to 130 per minute after a deploy. Is that significant?</summary>

If errors are independent, the count is Poisson with a standard deviation of $\sqrt{100} = 10$, so this is 3 standard deviations: about 1 in 740 by
luck, if you use the bell curve. That is strong, but if you check every minute of the day it happens twice a day. Look at a longer window: after 10
minutes, 1,300 against 1,000 is 9.5 standard deviations. And check first whether errors come in bursts.

</details>

<details><summary>5. What does "memoryless" mean? What is memoryless and what is not?</summary>

The remaining wait does not depend on how long you have waited already: $P(T > s + t \mid T > s) = P(T > t)$. Only the exponential distribution does
that for times, and the geometric for tries. Good examples: the next request from millions of users, a hardware fault without wear. Bad examples: a
batch job that is 90% done, a part that wears out, a timeout.

</details>

<details><summary>6. Your latencies have a mean of 50 ms, a p50 of 30 ms and a p99 of 400 ms. Which distribution would you try, and why not a bell curve?</summary>

The mean is far above the median and the tail is long and only on the right: lognormal is the first try ($\sigma = \ln(400/30)/2.33 = 1.1$ would give
a mean of 56 ms, close to 50). A bell curve is symmetric, so its mean and median are equal, and it would allow negative times. Look at a histogram as
well: it may be a mixture of two kinds of requests.

</details>

<details><summary>7. Explain hedged requests with numbers. When do they make things worse?</summary>

Send a second copy when the first has not answered by about the p95, and take the first answer. If 1% of the calls are slow and the copies are
independent, both are slow once in 10,000. The cost is the share of calls that are later than the delay: 5% more requests at the p95. It makes things
worse when the slowness comes from overload or from another common cause: then the copy is slow too and adds load.

</details>

<details><summary>8. Why does a majority quorum have a better tail than waiting for all replicas?</summary>

It waits for the k-th fastest answer and not for the slowest. With 5 replicas the leader needs 2 of 4 followers. If each is slow 1% of the time, the
commit is slow only if at least 3 of the 4 are slow: 4 in a million, against 3.9% when it waits for all four.

</details>

<details><summary>9. A cache holds 1% of the keys. What hit ratio do you expect?</summary>

It depends on how uneven the popularity is. If all keys are equally popular: 1%. With Zipf's law and exponent 1 on a million keys:
$(\ln 10{,}000 + 0.577) / (\ln 1{,}000{,}000 + 0.577) = 0.68$, or 68%. With exponent 0.6 only 16%. So measure the popularity curve of the real traffic
first.

</details>

<details><summary>10. 0.9% of your requests hit a 1-second pause. A small regression makes it 1.1%. What happens to the p99?</summary>

It jumps from a normal value to about a second, although almost nothing has changed. The p99 looks at the slowest 1%: at 0.9% there are still a few
normal requests among them, at 1.1% there are only paused ones. That is why it is better to watch the *share* of slow requests than the p99 alone.

</details>

## Resources

- [Seeing Theory: Probability Distributions](https://seeing-theory.brown.edu/probability-distributions/index.html): change the parameters and watch
  the curves (Brown University).
- [Harvard Statistics 110](https://www.youtube.com/playlist?list=PL2SOU6wwxB0uwwH80KTQ6ht66KWxbzTIo), lectures 8, 11-13, 16 and 25: the same idea of
  "stories", with full proofs.
- [3Blue1Brown: Why π is in the normal distribution](https://www.3blue1brown.com/lessons/gaussian-integral): the argument with the rings, as a film.
- [Power laws, Pareto distributions and Zipf's law](https://arxiv.org/abs/cond-mat/0412004) by M. E. J. Newman: many real data sets, and how such laws
  arise.
- [The Tail at Scale](https://research.google/pubs/the-tail-at-scale/) by Dean and Barroso: the article behind "the slowest of 100".
- Next in this repo: [Averages and tails](../averages_tails/README.md), then [Random numbers and simulation](../randomness/README.md).
