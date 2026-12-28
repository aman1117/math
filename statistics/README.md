# Describing data

You have 10,000 response times, 216 test scores, or the loss of 1,000 training steps. Nobody can look at all of them, so you report two or
three numbers instead. This module is about choosing these numbers, saying how sure they are, and noticing when they mislead.

**After this module** you can choose between mean, median and percentile and defend your choice, say exactly what "95% confidence"
promises, put an error bar on any number, and recognise a sample that cannot answer your question.

**Before you start:** you need the average and the [standard deviation](../expectation/README.md#standard-deviation). From
[Confidence intervals](#confidence-intervals) on you also need the [standard error](../averages_tails/README.md#the-standard-error). Quick
test: if you can check with a pen that 2, 4 and 6 have the mean 4 and the standard deviation 1.63, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Mean and median](#mean-and-median) | Which single number describes a response time? |
| ★ [Percentiles](#percentiles) | What exactly is a p99, and how many requests does it need? |
| [Averages that mislead](#averages-that-mislead) | Why is the average of 60 and 20 km/h not 40? |
| [Histograms](#histograms) | What do I lose when I count values in buckets? |
| [Moving and exponential averages](#moving-and-exponential-averages) | How do I smooth a jumpy curve, and how late does it become? |
| [Estimators: bias and variance](#estimators-bias-and-variance) | How do I make a good guess from a few values? |
| [Maximum likelihood](#maximum-likelihood) | Which parameter explains my data best, and what has that to do with a loss function? |
| [Confidence intervals](#confidence-intervals) | What does "95%" promise? |
| [The bootstrap](#the-bootstrap) | How do I get an error bar without a formula? |
| [Samples that lie](#samples-that-lie) | When does more data not help? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `latency_visual.cpp` | **Step by step in your terminal:** ten raw response times become a median, percentiles, a histogram and an error bar. Press Enter for each step. |
| `tail_samples.cpp` | Measures the same p99.9 again and again: how far apart are the answers? Try `--q 99` or `--sigma 1.5`. |
| `coverage.cpp` | Counts how often a 95% interval really contains the truth. Try `--n 20 --p 0.95`. |
| `recipes.hpp` | The formulas of this page as small C++ functions. Copy what you need. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module statistics`). |
| `statistics_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read a lesson, cover the text, and do its *Your turn*. Run `./run statistics/latency_visual` after the lesson on
percentiles, and again at the end. Do the [mixed practice](#mixed-practice) on another day.

---

## Mean and median

**The question.** A server answers five requests in 10, 8, 961, 12 and 9 ms. The third one had to wait for a garbage collection. Somebody
asks: "How long does a request take?" You may say one number. Which one?

**Small example.**

- **Mean:** add up and divide. $(10 + 8 + 961 + 12 + 9) / 5 = 1000 / 5 = 200$ ms.
- **Median:** sort and take the middle one. 8, 9, **10**, 12, 961: the median is 10 ms.

No request took anything like 200 ms. Now suppose there was no garbage collection and the third request took 11 ms. The mean falls from 200
to 10 ms. The median was 10 ms and stays 10 ms.

With an even number of values there are two in the middle. Take their average: the median of 8, 9, 10, 12 is 9.5.

![The mean follows one changing value, the median does not; the total distance is smallest at the median](images/mean_median.svg)

**What to look at:** on the left only one of the five values changes. The mean follows it along a straight line, the median stays. The right
side belongs to the proof below. (There the third request took 16 ms, so that everything fits into the picture.)

**In symbols.** For $N$ values $x_1, \dots, x_N$:

```math
\bar{x} = \frac{1}{N} \sum_{i=1}^{N} x_i
\qquad\qquad
\text{median} = x_{\left(\frac{N+1}{2}\right)} \quad \text{if } N \text{ is odd}
```

$\bar{x}$ ("x bar") is the mean: "add all values and divide by how many there are". An index in brackets is the place after sorting:
$x_{(1)} = 8$ is the smallest value, $x_{(5)} = 961$ the largest. With $N = 5$ the median is $x_{(3)} = 10$, "the third value of the sorted
list".

**Why it is true** that the median does not care how far away an outlier is. Look for the centre $c$ with the smallest *total distance* to
all values. Put $c$ between two values and move it 0.1 ms to the right, without passing a value:

1. Every value on the left of $c$ is now 0.1 ms farther away.
2. Every value on the right is 0.1 ms closer.
3. So the total changes by 0.1 ms times (number of values on the left − number of values on the right).

As long as there are more values on the right, moving right makes the total smaller. Between 9 and 10 ms there are 2 values on the left and
3 on the right: go on. Between 10 and 12 ms there are 3 on the left and 2 on the right: go back. So the best place is 10 ms, the median.
(With an even number of values, every place between the two middle ones is equally good.) The argument only *counts* values. It never asks
how far away they are, so 961 ms counts exactly as much as 12 ms.

The mean is the centre for another total, the sum of the *squared* distances ([Variance](../expectation/README.md#variance) proves it). A
square makes far values count much more. If one of $N$ values grows by $d$, the mean moves by $d / N$. Here: $950 / 5 = 190$ ms.

**So which one?** They answer different questions.

- *What does a typical user see?* The median. Half of them wait less, half of them wait longer.
- *How much work, memory or money is it in total?* The mean, because the total is $N \cdot \bar{x}$. The five requests kept the server busy
  for $5 \cdot 200 = 1000$ ms. With the median you would plan for 50 ms.

A mean far above the median says that a few large values carry much of the total: the data have a **long right tail**. That is normal for
response times and file sizes. (For [lognormal](../distributions/README.md#lognormal-products-of-many-factors) data the relation is exact:
the median is the mean times $e^{-\sigma^2 / 2}$.)

**More words for the same job:**

| Word | Meaning | For 8, 9, 10, 12, 961 |
|---|---|---|
| range | largest minus smallest value | 953 ms |
| median absolute deviation (MAD) | the median of the distances from the median | distances 2, 1, 0, 2, 951, so 2 ms |
| robust standard deviation | $1.4826 \cdot \text{MAD}$. For a bell curve it equals $\sigma$: half of the values lie within $0.6745 \sigma$, and $1 / 0.6745 = 1.4826$ | 3 ms, while $\sigma$ is 381 ms |
| geometric mean | the typical *factor*, see [Averages that mislead](#averages-that-mislead) | 24 ms |

**Careful.** *"The median ignores outliers, so it is the better number."* It also ignores your unhappy users. If 60% of the requests take
10 ms and 40% take 1,000 ms, the median is 10 ms and everything looks fine. That is why the next lesson exists.

**Your turn.** A Redis server stores one million sets of user ids. You look at six random sets. They have 1, 1, 2, 2, 3 and 591 members. One
id takes 8 bytes. How much memory do all the ids need? Which centre do you use, and what would the other one give?

<details><summary>Answer</summary>

A total needs the mean: $600 / 6 = 100$ ids per set, so $1{,}000{,}000 \cdot 100 \cdot 8$ bytes = 800 MB. The median is 2 and would give
16 MB, 50 times too little. (Six sets are far too few for a good estimate, because one of them carries almost everything.)

</details>

**Where it is used.**
[caching: why the mean latency and the p50 differ](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) ·
[estimation: a mean that describes almost nobody](https://github.com/aman1117/system-design/blob/main/estimation/README.md#91-why-averages-lie) ·
[probabilistic: the memory of a sketch needs the mean, not the median](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#14-principal-level-lens) ·
[serving: outliers found with the median and a robust standard deviation](https://github.com/aman1117/ml/blob/main/serving/README.md#13-failure-modes-in-production-the-taxonomy)

---

## Percentiles

**The question.** You give the same ten response times to three tools and ask for the p90. They answer 90 ms, 111 ms and 279 ms. Which tool
is broken? And what is a p90 in the first place?

**Small example.** Here are the ten requests, already sorted:

| Place | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| ms | 12 | 14 | 15 | 15 | 17 | 18 | 20 | 25 | 90 | 300 |

The **percentile** p90 (say "p ninety") is the time within which 90% of the requests are done. So sort and count:

- p90: $0.90 \cdot 10 = 9$. The value at place 9 is **90 ms**. Nine of the ten requests took 90 ms or less.
- p50: $0.50 \cdot 10 = 5$. Place 5: **17 ms**. Half of the requests are done. This is almost the median: the two values in the middle are
  17 and 18, and their average is 17.5.
- p99: $0.99 \cdot 10 = 9.9$. There is no place 9.9, and 9 places are not enough, so round up. Place 10: **300 ms**.

![Ten sorted bars with p50 and p90, and the same data as a staircase](images/percentiles.svg)

**What to look at:** on the left, count the bars from the fast end. On the right the same data: the curve shows which share of the requests
took $x$ or less. To read a percentile, start at the share, go across to the curve and then down. At 0.9 the curve is flat from 90 to
300 ms, and the three tools point to three places of this flat part.

**In symbols.** For $N$ sorted values and a share $q$ (0.9 for the p90):

```math
k = \lceil q \cdot N \rceil \qquad\qquad p_q = x_{(k)}
```

"Multiply the share by the number of values, round up, and take the value at that place." The brackets $\lceil \cdot \rceil$ mean
[rounding up](../functions/README.md#floor-ceiling-and-rounding). For the p90 above: $q = 0.9$, $N = 10$, $k = 9$, $x_{(9)} = 90$. This rule
is called **nearest rank**. Another word for percentile is **quantile**. It is written as a share: the p90 is the 0.9-quantile.

**Why it is true** that this number keeps the promise "at least 90% of the requests are this fast":

1. The values at the places 1 to $k$ are all at most $x_{(k)}$, because the list is sorted. These are $k$ values, and $k \ge qN$, because we
   rounded up. So at least the share $q$ of all values is at most $x_{(k)}$.
2. Only the $N - k$ values behind place $k$ can be larger. That is at most the share $1 - q$.
3. No smaller number keeps the promise. A number below $x_{(k)}$ has at most $k - 1$ values at or below it, and $k - 1 < qN$, because we
   rounded up only as far as needed.

So a percentile is the smallest value that at least the share $q$ of the data does not exceed. The goal "p99 ≤ 300 ms" means exactly this: at
least 99 of 100 requests finish within 300 ms. It says nothing about the last one, which may take 301 ms or an hour.

**Three rules for the same percentile.** Often $qN$ is not a whole number. Then many tools don't round up, but go between two values on a
straight line. The rules differ in how they compute the place:

| Rule | Place | p50 | p90 | p99 | Used by |
|---|---|---|---|---|---|
| nearest rank | $\lceil qN \rceil$ | 17 | **90** | 300 | PostgreSQL `percentile_disc` |
| inclusive | $1 + q(N - 1)$ | 17.5 | **111** | 281 | NumPy (default), PostgreSQL `percentile_cont`, `percentile()` in `common/stats.hpp` |
| exclusive | $q(N + 1)$ | 17.5 | **279** | none | Minitab, SPSS, Excel `PERCENTILE.EXC`, Python `statistics.quantiles` (default) |

Example: the inclusive place of the p90 is $1 + 0.9 \cdot 9 = 9.1$. Take the 9th value and go 0.1 of the way to the 10th:
$90 + 0.1 \cdot (300 - 90) = 111$ ms. (The exclusive p99 needs place 10.89, behind the last value. Then some tools return the largest value,
some extrapolate, and some report an error.)

No tool is broken. All three places lie between $qN$ and $qN + 1$, so they never differ by a whole place. With ten requests one place can
mean 210 ms. With 10,000 requests the neighbours of the p90 are almost equal, and all rules agree. (R even
[offers nine rules](https://stat.ethz.ch/R-manual/R-devel/library/stats/html/quantile.html).) So if two tools disagree about a p99, ask
first how many values there were.

**How many requests does a p99.9 need?** Only 1 request in 1,000 is slower than the p99.9. If you measure 1,000 requests, about one value
decides, and it is there by luck. In 37% of such measurements *not a single* request is slower than the true p99.9, because
$0.999^{1000} = 0.37$ ([At least one](../probability/README.md#at-least-one)). Then your answer is too low for sure.

In general each request is slower than the true value with probability $1 - q$. So the number of slower ones in your sample is
[binomial](../distributions/README.md#bernoulli-and-binomial): $N(1 - q)$ on average, with a standard deviation of about $\sqrt{N(1 - q)}$.
The place that you read off is uncertain by about twice that. For a service whose true p99.9 is 592 ms:

| Requests $N$ | slower than the true p99.9 | 95 of 100 measurements say |
|---|---|---|
| 1,000 | 1 ± 2 | 380 to 820 ms |
| 10,000 | 10 ± 6 | 510 to 680 ms |
| 100,000 | 100 ± 20 | 565 to 620 ms |

> **Rule of thumb: have at least 100 values beyond the percentile.** So $N = 100 / (1 - q)$: 10,000 requests for a p99, 100,000 for a p99.9.

![Repeated measurements of the same p99.9 for different sample sizes](images/tail_samples.svg)

**What to look at:** every dot is one measurement of the same service. With 100 requests the answers are scattered, and most of them are too
low, because the slow requests are missing. Try your own numbers with `./run statistics/tail_samples --q 99`.

A service with 100 requests per second needs 17 minutes to collect 100,000 requests. A graph of its "p99.9 per minute" shows mostly luck.

**The other direction: rank.** Which share of the values is at most *this* one? 25 ms is at place 8 of 10, so its **percentile rank** is
80%. A game with 100 million players tells the player at rank 1,843,227 (counted from the best): "better than 98.16%", because
$1 - 1{,}843{,}227 / 100{,}000{,}000 = 0.9816$. A rank only knows the order, not the sizes. That loses information, but it helps when
sizes can't be compared: the results of two search engines with different score scales can still be merged by rank.

**In C++:** `std::nth_element` finds a percentile without sorting everything. Compute the place with whole numbers, `(55 * n + 99) / 100`:
`std::ceil(0.55 * 100)` is 56, because [0.55 is not stored exactly](../numerics/README.md#floating-point-numbers).

**Careful.** *"The average of the p99s of my ten servers is the p99 of the service."* No. Percentiles can't be averaged and can't be added:
[Percentiles and tail latency](../averages_tails/README.md#percentiles-and-tail-latency) proves it. What you *can* add are the counts of a
[histogram](#histograms).

**Your turn.** Twenty sorted response times: 5, 6, 6, 7, 7, 8, 8, 8, 9, 9, 10, 10, 11, 12, 13, 15, 18, 24, 60, 210 ms. What are the p50, the
p95 and the p99 by nearest rank? Which of the three would you show to somebody?

<details><summary>Answer</summary>

The places are $0.50 \cdot 20 = 10$, $0.95 \cdot 20 = 19$ and $0.99 \cdot 20 = 19.8$, rounded up to 20. So p50 = 9 ms, p95 = 60 ms,
p99 = 210 ms. Show only the p50. One value lies beyond the p95 and none beyond the p99, so tomorrow both can be completely different.

</details>

**Where it is used.**
[serving: what the unlucky users saw during a burst](https://github.com/aman1117/ml/blob/main/serving/README.md#10-load-testing-and-capacity-planning) ·
[partitioning: why the median jumps when more than half of the queries meet a slow shard](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#9-secondary-indexes-local-scatter-gather-vs-global-term-partitioned) ·
[blob storage: a second request after the p95 costs only 5% more reads](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#19-interview-check) ·
[principal: what the goal "feed p99 < 300 ms" forces you to do](https://github.com/aman1117/system-design/blob/main/principal/README.md#3-requirements-engineering-from-a-vague-prompt-to-numbers) ·
[leaderboard: the rank and the percentile of a player](https://github.com/aman1117/system-design/blob/main/interviews/21-leaderboard.md#3-api-design)

---

## Averages that mislead

**The question.** A map service sees two cars on the same road of 1 km. One drives 60 km/h, the other 20 km/h. To predict how long the road
takes, it averages the speeds: $(60 + 20) / 2 = 40$ km/h, so 90 seconds. Is that right?

**Small example.** Check it with the times. The fast car needs 60 s, the slow car 180 s. The average is 120 s, not 90 s. Together they drove
2 km in 240 s. That is **30 km/h**, not 40.

Why? The slow car is on the road for 180 of the 240 seconds. An average over the time must give it three quarters of the weight:
$\frac{1}{4} \cdot 60 + \frac{3}{4} \cdot 20 = 15 + 15 = 30$.

![Two rectangles with the same area: a fast short drive and a slow long drive](images/harmonic.svg)

**What to look at:** speed times time is distance, so both rectangles have the same area: 1 km. The green line spreads the two areas evenly
over the whole time.

**In symbols.** The values are $x_1, \dots, x_N$. In the third formula, group $j$ has $n_j$ members with the mean $\bar{x}_j$.

```math
\text{harmonic: } H = \frac{N}{\sum_i \frac{1}{x_i}}
\qquad
\text{geometric: } G = \Big( \prod_i x_i \Big)^{1/N}
\qquad
\text{weighted: } \bar{x} = \frac{\sum_j n_j \, \bar{x}_j}{\sum_j n_j}
```

- "The **harmonic mean** is the number of values divided by the sum of their reciprocals": $2 / (\frac{1}{60} + \frac{1}{20}) = 30$.
- "The **geometric mean** is the $N$-th root of the product." The sign $\prod$, a capital pi, means "multiply all": $\sqrt{60 \cdot 20} = 34.6$.
- "The **weighted mean** multiplies each group mean by the size of its group."

**Why it is true.** All these formulas come from one question: **which total must stay the same?** A mean is the one number $v$ that can
replace every value without changing the total that matters.

| Your values are | The total that matters | So $v$ must satisfy | The right mean |
|---|---|---|---|
| times, sizes, costs | the sum | $N v = \sum x_i$ | arithmetic (the usual one) |
| speeds over equal distances, rates for equal jobs | the time | $N / v = \sum 1 / x_i$ | harmonic |
| factors: growth, shrinking, ratios | the product | $v^N = \prod x_i$ | geometric |
| averages of groups | the sum over all members | $v \sum n_j = \sum n_j \bar{x}_j$ | weighted |

Solve each equation for $v$, and you get the formula. An example for factors: a signal shrinks to 0.9 of its size in the first step and to
0.4 in the second, together to 0.36. The typical factor per step is $\sqrt{0.36} = 0.6$, because $0.6 \cdot 0.6 = 0.36$. The usual mean,
0.65, would give 0.42. (Logarithms turn the product into a sum, so programs compute $G$ as the exponential of the average logarithm.)

For positive values always harmonic ≤ geometric ≤ arithmetic. For two values: $(\sqrt{a} - \sqrt{b})^2 \ge 0$ multiplied out gives
$a + b \ge 2 \sqrt{ab}$, and that says arithmetic ≥ geometric. Write the same for $1/a$ and $1/b$ and take the reciprocal of both sides:
geometric ≥ harmonic. (For more than two values: the logarithm bends downward, so the average of the logarithms is at most the logarithm of
the average, by [Jensen's inequality](../expectation/README.md#jensens-inequality). That says $\ln G$ is at most the logarithm of the usual
mean. The same with all $1/x_i$ gives the other half.) So the harmonic mean is the strictest one, because a small value pulls it down. That
is why [precision and recall](../metrics/README.md#precision-and-recall) are joined by it (the $F_1$ score). A search that returns
everything has recall 1 and precision 0.01. The usual mean says 0.505, the harmonic mean says 0.02.

**Simpson's paradox: better every day, worse in total.** You test a new checkout B against the old one A. On Friday only 10% of the users get
B, a careful start. On Saturday half of them do. On Saturdays people look around and rarely buy.

| | A (old) | B (new) | Better |
|---|---|---|---|
| Friday | 90 of 900 buy: 10% | 12 of 100 buy: 12% | **B** |
| Saturday | 10 of 500 buy: 2% | 15 of 500 buy: 3% | **B** |
| both days | 100 of 1,400 buy: 7.1% | 27 of 600 buy: 4.5% | A? |

![Two lines for the versions; the totals sit at different places on them](images/simpson.svg)

**What to look at:** the total of a version lies on its line, at the share of its users that came on Friday. B's line is higher everywhere.
But B's point sits far to the left, because B got most of its users on the bad day.

A total is a weighted average of the daily rates, and the two versions have different weights: Friday has 64% of A's users but only 17% of
B's. So the totals compare *days*, not versions. With the *same* weights $w_j$ for both versions this can't happen: if B is better on every
day $j$, then each term $w_j \cdot \text{rate}_j$ is larger for B, and so is the sum. Half and half gives 6% for A and 7.5% for B. This is
the fair comparison. (The day influenced both who got B and who bought. More about such hidden causes in
[Cause or coincidence](../inference/README.md#cause-or-coincidence).)

**Three more traps:**

- *Dilution.* Only 10% of the users ever see your change, and it raises the share of buyers among them by 5 percentage points. Measured over
  all users, the effect is $0.1 \cdot 5 + 0.9 \cdot 0 = 0.5$ points. Analyse the users who could see it.
- *A hidden group.* A service can be up 99.99% of the time on average while one customer was down for an hour. Report per customer, too.
- *A promise about the average.* A filter that is wrong in at most 1% of the cases *on average* can still show 1.1% in one test. A limit for
  the expected value is no limit for one measurement.

**Your turn.** (a) A job reads three files of the same size at 100, 50 and 25 MB/s. What is its average throughput? (b) Micro-batch 1 has 100
tokens with an average loss of 2.0, micro-batch 2 has 300 tokens with 3.0. What is the average loss per token?

<details><summary>Answer</summary>

(a) Equal sizes, so the time must stay the same: harmonic. $3 / (\frac{1}{100} + \frac{1}{50} + \frac{1}{25}) = 3 / 0.07 = 42.9$ MB/s, not
58.3. (b) Groups of different size: weighted. $(100 \cdot 2.0 + 300 \cdot 3.0) / 400 = 1100 / 400 = 2.75$, not 2.5.

</details>

**Where it is used.**
[maps: average the travel times, not the speeds](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#63-eta-from-live-probe-data) ·
[distributed: when the mean of micro-batch means is wrong](https://github.com/aman1117/ml/blob/main/distributed/README.md#6-gradient-accumulation) ·
[feature flags: changing the split during an experiment](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#65-experimentation-integration-and-flag-debt) ·
[probabilistic: a harmonic mean protects HyperLogLog from lucky registers](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog) ·
[evals: perplexity, the geometric mean of 1 / probability](https://github.com/aman1117/ml/blob/main/evals/README.md#9-likelihood-evals-perplexity-bits-per-byte-multiple-choice)

---

## Histograms

**The question.** The true p99 of a service is 322 ms. Its dashboard shows 401 ms, every day. The software has no bug. Where do the 79 ms come
from?

**Small example.** A busy server can't keep every response time. It keeps a few counters, called **buckets**. The ten requests from the lesson
on [percentiles](#percentiles) (12, 14, 15, 15, 17, 18, 20, 25, 90, 300 ms) become:

| Bucket (ms) | 0–10 | 10–25 | 25–50 | 50–100 | 100–250 | 250–500 |
|---|---|---|---|---|---|---|
| count | 0 | 8 | 0 | 1 | 0 | 1 |
| count up to the upper edge | 0 | 8 | 8 | 9 | 9 | 10 |

(The value 25 sits on an edge. Here an edge belongs to the bucket on its left.)

Now find the p90. Its place is $0.9 \cdot 10 = 9$. Up to 50 ms there are 8 requests, up to 100 ms there are 9. So the 9th request is in the
bucket from 50 to 100 ms. Where in the bucket? That is forgotten. The usual guess is that the values of a bucket are spread evenly. We need
1 more after the first 8, and the bucket holds 1, so walk the whole way: $50 + 50 \cdot \frac{9 - 8}{1} = 100$ ms. The truth is 90.

For the p99 the place is 9.9, in the last bucket: $250 + 250 \cdot \frac{9.9 - 9}{1} = 475$ ms. The truth is 300. The wider the bucket, the
larger the possible error.

![Ten requests in buckets, and a p99 read from buckets](images/buckets.svg)

**What to look at:** on the right, the blue curve is the truth. The buckets know it only at the orange dots, and between two dots they assume
a straight line. The real curve bends, so the line reaches 99% too late: at 401 instead of 322 ms.

**In symbols.** The buckets have the edges $b_0 < b_1 < b_2 < \dots$ Bucket $i$ holds the $n_i$ values with $b_{i-1} < x \le b_i$. $C_i$ is the
count of the buckets 1 to $i$ together.

```math
\hat{p}_q = b_{i-1} + (b_i - b_{i-1}) \cdot \frac{q N - C_{i-1}}{n_i}
\qquad \text{for the first bucket } i \text{ with } C_i \ge q N
```

"Go to the bucket that holds the place $qN$. Start at its lower edge and walk into it as far as the place is inside." The hat on $\hat{p}$ marks
an estimate. In the p90 example: $b_{i-1} = 50$, $b_i = 100$, $C_{i-1} = 8$, $n_i = 1$. Prometheus does exactly this for its classic
histograms (`histogram_quantile`).

**Why it is true** that the error is never larger than one bucket: fewer than $qN$ values lie up to the lower edge, so the true percentile
is above it. At least $qN$ values lie up to the upper edge, so the true percentile is not above *that* edge. The truth and the estimate are
in the same bucket. Nothing was assumed about the data. (But the bucket needs an upper edge. The last bucket of Prometheus has none. If the
percentile lies there, you get the last finite edge, and the truth can be far above it.)

**Why buckets are worth this error:** *counts can be added.* Whether a request took between 50 and 100 ms does not depend on which server
counted it. So the sum of the counters of 200 servers is exactly the histogram of all requests, and you can read one p99 for all of them.
From 200 finished p99s you can't.

![The same 500 response times with wide, medium and narrow buckets](images/bucket_width.svg)

**What to look at:** the same 500 response times three times. In truth there are two groups, a cache at about 10 ms and a disk at about 16 ms.
Wide buckets hide this, very narrow ones show mostly noise. There is no correct width. Try three before you believe a shape.

**How to choose the buckets:**

- *Put an edge at the limit you care about.* With an edge at 300 ms, "which share took at most 300 ms?" has an exact answer: one counter
  divided by another.
- *Let the edges grow by a constant factor* (100, 110, 121 ms, ...). Then the largest possible error in percent is the same everywhere.
  [Quantile sketches](../sketches/README.md#quantile-sketches) are built on this.
- *Make the buckets equally full* ("equi-depth") by putting the edges at percentiles. Then the detail is where the data are.
- *Compare shares, not counts*, when two data sets have different sizes. When buckets have different widths, also divide by the width, or the
  wide ones look too important. Then the *area* of a bar is its share
  (a [density](../distributions/README.md#probabilities-densities-and-cumulative-curves)).
- *Buckets can also be names.* Count errors by type, or how often each pair of letters occurs. This is a **frequency table**. A BPE tokenizer
  merges the most frequent pair, again and again.

To test a simulation, compare its shares with the shares that a formula predicts, bucket by bucket
([Chi-square: do the counts fit?](../inference/README.md#chi-square-do-the-counts-fit)).

**Your turn.** A histogram of 1,000 requests says: up to 100 ms: 900, from 100 to 200 ms: 60, from 200 to 400 ms: 40. (a) Which p95 and p99
does it show? (b) Between which values does the true p99 lie for sure? (c) Which share took at most 200 ms, and how sure are you?

<details><summary>Answer</summary>

(a) p95: place 950, in the second bucket. $100 + 100 \cdot \frac{950 - 900}{60} = 183$ ms. p99: place 990, in the third.
$200 + 200 \cdot \frac{990 - 960}{40} = 350$ ms. (b) Between 200 and 400 ms. (c) $960 / 1000 = 0.96$, so 96%, and it is exact, because 200 ms is
an edge.

</details>

**Where it is used.**
[observability: fixed buckets, and why the p99 is read too high](https://github.com/aman1117/system-design/blob/main/observability/README.md#5-histograms-and-quantile-sketches) ·
[leaderboard: equally full buckets for a billion players](https://github.com/aman1117/system-design/blob/main/interviews/21-leaderboard.md#62-one-board-beyond-one-node) ·
[serving: have the prompts changed? Compare two histograms](https://github.com/aman1117/ml/blob/main/serving/README.md#14-drift-detection) ·
[evals: grouping predictions by confidence](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) ·
[tokenizer: counting pairs](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#3-the-bpe-training-algorithm)

---

## Moving and exponential averages

**The question.** At 12:00 something breaks, and from now on 2% of all requests fail. Your alarm looks at the error rate of the *last hour* and
rings at 1.44%. When does it ring?

**Small example.** Seven values with one spike. (Before step 1 every value was 10, too.) Smooth them in two ways:

| Step | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| value | 10 | 10 | 10 | **40** | 10 | 10 | 10 |
| mean of the last 3 values | 10 | 10 | 10 | 20 | 20 | 20 | 10 |
| half the old average, half the new value | 10 | 10 | 10 | 25 | 17.5 | 13.75 | 11.875 |

The second row is a **moving average** (or sliding window). The spike counts for three steps and is then forgotten at once. The third row is an
**exponential average**: $0.5 \cdot 10 + 0.5 \cdot 40 = 25$, then $0.5 \cdot 25 + 0.5 \cdot 10 = 17.5$. It forgets step by step and never
completely. Its advantage: it stores one number, not a whole window.

**In symbols.**

```math
\bar{x}_t = \frac{1}{w} \sum_{i = t - w + 1}^{t} x_i
\qquad\qquad
m_t = \beta \, m_{t-1} + (1 - \beta) \, x_t
```

Left: "the mean of the last $w$ values", here $w = 3$. Right: "keep the share $\beta$ (beta) of the old average and add the share $1 - \beta$ of the
new value", here $\beta = 0.5$. Other names are EMA and EWMA, *exponentially weighted moving average*. Some texts write $\alpha$ for the share of
the *new* value, so $\alpha = 1 - \beta$. Check which one is meant before you copy a number.

**Why it is true** that this is an average of *all* past values. Put the formula into itself:

$$m_t = (1 - \beta) x_t + \beta m_{t-1} = (1 - \beta) x_t + \beta (1 - \beta) x_{t-1} + \beta^2 m_{t-2} = \dots$$

Every step back multiplies the weight by $\beta$. For $\beta = 0.9$ the weights are 10%, 9%, 8.1%, 7.3% and so on. They add up to 100%
([Geometric sums](../sequences_sums/README.md#geometric-sums)).

![A noisy jump with two smoothed curves, and the weights of both averages](images/smoothing.svg)

**What to look at:** on the left both smooth curves reach the new level only about 20 steps after the jump. The right side shows why: the
averages still contain old values. A window gives 19 values the same weight, the exponential average gives the newest value the most.

**How late is it?** A smooth curve is made of old values, so it is always late. Let $A$ be the average age of the data in $m_t$. The share
$1 - \beta$ is brand new: age 0. The share $\beta$ comes from the old average, and its data are now one step older than they were: age $1 + A$. So

$$A = (1 - \beta) \cdot 0 + \beta \cdot (1 + A) \quad \Rightarrow \quad A = \frac{\beta}{1 - \beta}$$

For $\beta = 0.9$ this is 9 steps. The values in a window have the ages 0 to $w - 1$, on average $(w - 1) / 2$. So $\beta = 0.9$ is as late
as a window of 19. It is also exactly as smooth: for independent noise the variance of a weighted sum is $\sigma^2$ times the sum of the
*squared* weights, and that sum is $1/19$ for both. In general, make the two ages equal, $(w - 1) / 2 = \beta / (1 - \beta)$, and solve for
$w$. So $\beta$ belongs to a window of

$$w = \frac{1 + \beta}{1 - \beta}$$

Then the smoothness is equal, too: the squared weights of the exponential average are a geometric sum,
$(1 - \beta)^2 / (1 - \beta^2) = (1 - \beta) / (1 + \beta) = 1/w$.

People also say that $\beta = 0.9$ "remembers about 10 values", $1 / (1 - \beta)$. After 10 steps a value has lost about two thirds of its
weight: $0.9^{10} = 0.35$.

**Back to the alarm.** After $t$ minutes the window of 60 minutes holds $t$ bad ones, so its average is $2 \cdot t / 60$ percent. It reaches
1.44% at $t = 60 \cdot 1.44 / 2 = 43$ minutes. If all requests fail, it rings within the first minute. In general a window needs the time
$w \cdot \text{threshold} / \text{jump}$. A long window is calm but late, so good alarms combine a long one with a short one.

**The first steps.** If you start with $m_0 = 0$, the first averages are too small: for $\beta = 0.9$ and the constant value 10, the first
result is 1. After $t$ steps the weights of the real values add up to only $1 - \beta^t$. Divide by this: $1 / (1 - 0.9) = 10$. This is the
**bias correction** in [Adam](../optimization/README.md#momentum-and-adam).

**Careful.** *"The smooth curve shows how things are now."* It shows how they were about $A$ steps ago. A training loss smoothed with 0.999
describes the last thousand steps: while the model improves, it looks worse than it is. And a wrong value stays inside for a long time. In 2017
some DNS servers of Cloudflare measured negative durations during a leap second. Smoothing hid the first ones. The failures began later, when the
average itself had become negative.

**Your turn.** A load balancer keeps the latency of a server as an exponential average with $\beta = 0.8$. It says 100 ms. The server is repaired,
and from now on requests take almost 0 ms. After how many requests is the average below 10 ms?

<details><summary>Answer</summary>

Each request multiplies the old average by 0.8. We need $100 \cdot 0.8^t < 10$, so $0.8^t < 0.1$. Take
[logarithms](../exponents_logs/README.md#logarithms): $t > \ln 0.1 / \ln 0.8 = 10.3$. After 11 requests.

</details>

**Where it is used.**
[observability: how many minutes until an alarm rings](https://github.com/aman1117/system-design/blob/main/observability/README.md#12-alerting-on-slos-multiwindow-multi-burn-rate) ·
[networking: a balancer that remembers which server is slow](https://github.com/aman1117/system-design/blob/main/networking/README.md#7-load-balancing-algorithms-and-the-slow-server-test) ·
[lstm: a printed loss that lags behind](https://github.com/aman1117/ml/blob/main/lstm/README.md#5-training-on-the-same-text-as-the-rnn) ·
[postmortems: the negative duration of 2017](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#5-cloudflare-a-negative-duration-panicked-rrdns-2017-01-01)

---

## Estimators: bias and variance

**The question.** Your competitor numbers its orders 1, 2, 3, ... every day. You have seen four of today's numbers at random: 19, 40, 42 and 60.
How many orders does the competitor have today? At least 60, that is clear. But what is a *good* guess?

**Small example.** Make the world so small that we can list everything. There are 5 orders, and you see 2 of them. All 10 pairs are equally
likely. Let $m$ be the larger number of the pair, and try two rules for guessing:

| Pairs | $m$ | Rule 1: $m$ | Rule 2: $1.5 m - 1$ |
|---|---|---|---|
| (1,2) | 2 | 2 | 2 |
| (1,3) (2,3) | 3 | 3 | 3.5 |
| (1,4) (2,4) (3,4) | 4 | 4 | 5 |
| (1,5) (2,5) (3,5) (4,5) | 5 | 5 | 6.5 |
| **average over all 10 pairs** | | **4** | **5** |

The truth is 5. Rule 1 is never too high and often too low, on average by 1. Rule 2 is sometimes too low and sometimes too high, and on average
exactly right.

**In symbols.** A rule that turns a sample into a guess is called an **estimator**. The hat marks a guess: $\hat{\theta}$ ("theta hat") is the
guess for the true value $\theta$.

```math
\text{bias} = \mathbb{E}[\hat{\theta}] - \theta
\qquad\qquad
\mathbb{E}\big[ (\hat{\theta} - \theta)^2 \big] = \text{bias}^2 + \mathrm{Var}(\hat{\theta})
```

"The **bias** is how far the guesses are off on average. The average squared miss is the squared bias plus the variance", and the variance says how
much the guess jumps from sample to sample. An estimator with bias 0 is called **unbiased**: right on average. Rule 1 has the bias $4 - 5 = -1$,
rule 2 is unbiased.

**Why it is true.**

*The formula for the miss.* You know it already. In the lesson on [variance](../expectation/README.md#variance) the average squared distance to any
point $c$ was the variance plus the squared distance from the mean to $c$. Here the values are the guesses, their mean is
$\mathbb{E}[\hat{\theta}]$, and $c$ is the truth.

*Rule 2.* You see $k$ of the numbers 1 to $N$. The $N - k$ unseen numbers lie in $k + 1$ gaps: before the first seen one, between two neighbours,
and after the last. No gap is special, so on average each one holds $\frac{N - k}{k + 1}$ unseen numbers. (To see this, bend the line into a circle.
Add one extra place where the two ends meet, and call it "seen" as well. On a circle all gaps look alike.) Only the last gap lies above the largest
seen number $m$. So on average

$$m = N - \frac{N - k}{k + 1} = \frac{k (N + 1)}{k + 1} \quad \Rightarrow \quad \hat{N} = m \Big( 1 + \frac{1}{k} \Big) - 1$$

(To get $N$ alone, multiply by $\frac{k + 1}{k} = 1 + \frac{1}{k}$ and subtract 1.)

In the small world $N = 5$ and $k = 2$: 3 unseen numbers in 3 gaps, one each, and $m = 5 - 1 = 4$ on average. For the competitor:
$60 \cdot 1.25 - 1 = 74$ orders.

This is the **German tank problem**. In the Second World War the Allies used it on the serial numbers of captured tanks. For August 1942 it gave
327 tanks per month, while the secret services believed in 1,550. German records found after the war said 342.

![Histograms of three estimators for the number of orders](images/tanks.svg)

**What to look at:** 1,000 orders, 5 of them seen, repeated 100,000 times. Red: never too high, and on average 166 too low (bias). Blue: twice the mean minus 1,
right on average (the mean of 1 to $N$ is $(N + 1)/2$) but widely scattered (variance). Green: right on average and less scattered.

**Unbiased is not everything.** In the small world of 5 orders:

| Rule | Average guess | Bias | Variance | Average squared miss |
|---|---|---|---|---|
| $m$ | 4 | −1 | 1 | **2** |
| $1.5 m - 1$ | 5 | 0 | 2.25 | 2.25 |
| twice the mean, minus 1 | 5 | 0 | 3 | 3 |

Here the biased rule misses the least! To accept a little bias in exchange for much less variance is the **bias-variance trade-off**. Real systems do
it on purpose:

- *Shrinkage:* pull a guess from few data towards the usual value: $(n \cdot \text{new mean} + k \cdot \text{usual value}) / (n + k)$. One live car
  changes a predicted travel time a little, twelve cars change it a lot. ([Updating beliefs with data](../inference/README.md#updating-beliefs-with-data)
  shows where this comes from.)
- *Clipping:* a training row with the weight 100 makes everything jump. Cut the weight at 20.
- *Simple models:* a small model is wrong in the same way every time (bias), a huge one follows the noise of its training data (variance). What a model
  assumes before it has seen any data is its **inductive bias**. A good assumption replaces a lot of data.

**Another unbiased estimator worth knowing.** An agent solved a task in 6 of 8 runs. How likely are two successes in a row? The simple guess
$(6/8)^2 = 0.56$ is too high on average, because squaring [bends upward](../expectation/README.md#jensens-inequality). Count pairs instead: of the 28
pairs of runs, 15 are "both successful", so $15/28 = 0.54$. This is unbiased, because *each* pair is successful with probability $p^2$, and
[averages add up](../expectation/README.md#linearity-of-expectation), even for overlapping pairs.

**More words you will meet:**

| Word | Meaning |
|---|---|
| RMSE | the root of the average squared miss: the typical miss, in the original unit |
| sample mean | unbiased for the true mean, because averages add up. So 32 random examples can stand for a whole training set |
| best constant guess | the mean for squared errors, the median for absolute errors, the most frequent value for right or wrong. A model must beat this **baseline** |
| ratio estimator | clicks per user divided by views per user. A little biased for few users (*finite-sample bias*), fine for many |
| sufficient statistics | the few numbers that keep everything the sample says about a parameter. For bell-shaped data the count, the sum and the sum of squares are enough. But you can't get a percentile of the sample from them |

**Careful.** *"More data will fix it."* More data shrinks the variance, not a bias of the measurement. Ask an LLM judge five times and the noise becomes
smaller, but its preference for the first answer stays. And digits that are smaller than the bias mean nothing.

**Your turn.** You see three ticket numbers: 8, 15 and 21. (a) How many tickets are there, by the unbiased rule? (b) A friend says: "21 is the best
guess, because nobody has seen a higher number." What is wrong with it?

<details><summary>Answer</summary>

(a) $21 \cdot (1 + \frac{1}{3}) - 1 = 27$. (b) 21 is the smallest possible answer. It can only be too low or exactly right, so it is too low on average.
(It has one advantage: with 21 tickets, these three numbers are more probable than with any other count. That is the idea of the next lesson.)

</details>

**Where it is used.**
[agents: "works every time", estimated from 8 runs](https://github.com/aman1117/ml/blob/main/agents/README.md#11-evaluating-agents) ·
[id generator: what sequential ids tell a competitor](https://github.com/aman1117/system-design/blob/main/interviews/04-unique-id-generator.md#9-security-privacy-and-abuse) ·
[observability: the true count after sampling events](https://github.com/aman1117/system-design/blob/main/observability/README.md#8-logs-and-wide-structured-events) ·
[fraud detection: weights that are clipped at 20](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#63-feedback-loops-blocked-transactions-never-get-labels) ·
[evals: several votes of a judge remove noise, not bias](https://github.com/aman1117/ml/blob/main/evals/README.md#11-llm-as-a-judge-and-how-to-trust-it)

---

## Maximum likelihood

**The question.** A new retry logic worked in 3 of 4 tests. How likely is it to work? "75%", everybody says. But 60% or 90% can produce 3 of 4 as well.
What makes 75% the *best* answer? Asked for millions of weights, the same question gives the loss function of a language model.

**Small example.** The results were: success, success, failure, success. If the success probability is $p$, then exactly this series has the probability
$p \cdot p \cdot (1 - p) \cdot p$. Try some values:

| $p$ | 0.5 | 0.6 | 0.7 | **0.75** | 0.8 | 0.9 |
|---|---|---|---|---|---|---|
| $p^3 (1 - p)$ | 0.0625 | 0.0864 | 0.1029 | **0.1055** | 0.1024 | 0.0729 |

With $p = 0.75$ our results are the least surprising. This $p$ is the **maximum likelihood estimate**.

**In symbols.** The **likelihood** $L(\theta)$ is the probability of the data that you have seen, as a function of the unknown parameter $\theta$ (here
$\theta$ is $p$). For independent observations $x_1, \dots, x_n$:

```math
L(\theta) = \prod_{i=1}^{n} P(x_i \mid \theta)
\qquad
\ln L(\theta) = \sum_{i=1}^{n} \ln P(x_i \mid \theta)
\qquad
\hat{\theta} = \arg\max_{\theta} \, \ln L(\theta)
```

"Multiply the probabilities of all observations. Take the logarithm, so that the product becomes a sum. Choose the $\theta$ where it is highest." The
logarithm does not move the highest point, because it always rises. And you need it: the product of a thousand probabilities can be too small for a
`double` ([Overflow, underflow and safe formulas](../numerics/README.md#overflow-underflow-and-safe-formulas)). Programs like to minimise, so they take the
average with a minus sign and call it a **loss**: $-\frac{1}{n} \ln L(\theta)$.

**Why it is true** that the best $p$ is the share of successes. With $c$ successes in $n$ tests, $\ln L(p) = c \ln p + (n - c) \ln(1 - p)$. At the top of a
smooth curve [the slope is 0](../derivatives/README.md#curvature-minima-and-convexity). The slope of $\ln p$ is $1/p$, the slope of $\ln(1 - p)$ is
$-1/(1 - p)$. So

$$\frac{c}{p} - \frac{n - c}{1 - p} = 0 \quad \Rightarrow \quad c (1 - p) = (n - c) p \quad \Rightarrow \quad c = n p \quad \Rightarrow \quad p = \frac{c}{n}$$

It is a top and not a bottom: for a smaller $p$ the first term wins and the curve rises, for a larger $p$ the second term wins and it falls. For 3 of 4:
$p = 3/4$. (If every test succeeds, $c = n$, the slope is never 0: $\ln L = n \ln p$ rises all the way to $p = 1$. So the best $p$ is again $c/n = 1$. In the
same way it is 0 for $c = 0$.)

![Likelihood curves for 3 of 4, 30 of 40 and 300 of 400, and a fitted S-curve](images/likelihood.svg)

**What to look at:** on the left all three curves have their top at 0.75, but more data make it sharper: other values become hard to believe. (The
sharpness of the top, averaged over all possible data, is called the **Fisher information**. A fine-tuning method uses it to find the weights that matter
for the old task.) On the right the same idea fits a curve.

**The same idea gives you most loss functions.** Say what the data look like, take the logarithm, change the sign:

| What you assume | $-\ln$ of the probability (or density) | So maximum likelihood means |
|---|---|---|
| value = prediction + bell-shaped noise | squared error divided by $2 \sigma^2$, plus a constant | [least squares](../eigen_svd/README.md#least-squares); for one constant prediction: the mean |
| value = prediction + noise with the density $\frac{1}{2} e^{-\lvert \text{noise} \rvert}$ | absolute error, plus a constant | for one constant prediction: the median |
| yes or no, predicted with probability $p$ | $-\ln p$ for "yes", $-\ln(1 - p)$ for "no" | logistic loss |
| the next one of many tokens | $-\ln$ of the probability of the token that came | [cross-entropy](../information/README.md#cross-entropy-and-perplexity) |

So a language model that is trained with "minus the average log-probability of the next token" does maximum likelihood. (The tokens of a text are not
independent. But the [chain rule](../probability/README.md#conditional-probability) also makes the probability of a text a product: one factor per token, given
all tokens before it.)

**Logistic regression: many clues, one probability.** Does a text chunk answer the question? You have clues $f_1, f_2, \dots$ (a search score, the number of
shared words). Weigh them, add them, and turn the sum into a probability with the [sigmoid](../functions/README.md#s-curves-and-non-linearity) $\sigma$:

```math
z = w_1 f_1 + w_2 f_2 + \dots + b \qquad\qquad p = \sigma(z) = \frac{1}{1 + e^{-z}}
```

Say $z = 2$, so $p = 0.881$. If the chunk is relevant, the loss is $-\ln 0.881 = 0.13$. If it is not, the loss is $-\ln 0.119 = 2.13$: the model was confident
and wrong. The best weights are those with the smallest total loss over all labelled examples. There is no formula for them; a program walks downhill
([Gradient descent](../optimization/README.md#gradient-descent-and-the-step-size)). You can read the weights: $z$ is the logarithm of the **odds**
$p / (1 - p)$, so one more unit of the clue $f_1$ multiplies the odds by $e^{w_1}$.

A reward model does the same with $z = r_w - r_l$, the score of the answer that a human preferred minus the score of the other one. Its loss
$-\ln \sigma(r_w - r_l)$ is the surprise about the human's choice.

**Careful.**

- *"The likelihood of 0.75 is the probability that p is 0.75."* No. It is the probability of the *data* if $p$ were 0.75. The likelihoods of all $p$ don't
  add up to 1. How probable a value of $p$ is depends also on what you knew before ([Updating beliefs with data](../inference/README.md#updating-beliefs-with-data)).
- *"3 of 3 tests passed, so it always works."* That is what maximum likelihood says: $p = 1$. It explains the past best and is still a bad forecast. For few
  data, report a range as well: next lesson.

**Your turn.** A health check succeeded in 18 of 20 calls. (a) Which $p$ is the least surprising? (b) How many times more probable are these results with that
$p$ than with $p = 0.5$? Use logarithms.

<details><summary>Answer</summary>

(a) $18/20 = 0.9$. (b) $18 \ln 0.9 + 2 \ln 0.1 = -1.896 - 4.605 = -6.50$, and $20 \ln 0.5 = -13.86$. The difference is 7.36, so the results are
$e^{7.36} \approx 1{,}570$ times more probable.

</details>

**Where it is used.**
[rag: six clues become the probability that a chunk is relevant](https://github.com/aman1117/ml/blob/main/rag/README.md#10-reranking) ·
[finetuning: the loss of a reward model](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo) ·
[finetuning: the loss of each training stage](https://github.com/aman1117/ml/blob/main/finetuning/README.md#2-the-three-stages-pretraining--sft--preference-tuning) ·
[finetuning: protecting the weights of the old task](https://github.com/aman1117/ml/blob/main/finetuning/README.md#8-catastrophic-forgetting)

---

## Confidence intervals

**The question.** Your model answers 70 of 100 test questions correctly. The report says "70%, 95% confidence interval [61%, 79%]". What exactly is
95% here? Write down your answer before you read on. Many people get it wrong, scientists too.

**Small example.** First the numbers. The 100 questions are a random sample of all possible questions, so the measured share $\hat{p} = 0.70$ is a
little off. Its [standard error](../averages_tails/README.md#the-standard-error) says how much, typically:

$$\sqrt{\frac{\hat{p} (1 - \hat{p})}{n}} = \sqrt{\frac{0.7 \cdot 0.3}{100}} = 0.046$$

Go 1.96 standard errors to both sides: $1.96 \cdot 0.046 = 0.09$. That gives the interval from 0.61 to 0.79.

Now the meaning. Let 50 teams test the same model, each with 100 new random questions. This is a simulation, so we know the truth: the model answers
70% of all possible questions correctly.

![Fifty intervals around one fixed truth, and how often two recipes keep their promise](images/coverage.svg)

**What to look at:** on the left every line is the interval of one team. The truth stands still, the intervals jump. 47 of them contain the truth, 3 of
them (red) miss it. No team can see whether its own interval is a red one. (The right side is explained below.)

**In symbols.**

```math
\text{estimate} \pm z \cdot \text{SE}
\qquad\qquad
\text{SE} = \sqrt{\frac{\hat{p} (1 - \hat{p})}{n}} \; \text{ for a share},
\qquad
\text{SE} = \frac{s}{\sqrt{n}} \; \text{ for a mean}
```

"The estimate, plus and minus $z$ standard errors." $s$ is the standard deviation of the $n$ values. For 95% take $z = 1.96$, for 90% take 1.645, for 99%
take 2.576. These numbers come from the [normal distribution](../distributions/README.md#the-normal-distribution): 95% of a bell curve lies within 1.96
standard deviations of its middle.

**Why it is true.**

1. The estimate is an average of many independent results. Over many tests such averages form a bell curve around the truth, with the standard deviation
   SE ([central limit theorem](../averages_tails/README.md#the-central-limit-theorem)).
2. So in 95% of all tests the estimate lands within 1.96 SE of the truth.
3. Distance works in both directions. If the estimate is within 1.96 SE of the truth, then the truth is within 1.96 SE of the estimate, and the interval
   contains it. So this happens in 95% of all tests.

Read step 3 again: "in 95% of all *tests*". The argument never speaks about one finished interval.

> **What "95%" means:** if you repeat the whole test again and again, with new data, and build the interval by the same recipe, then about 95% of the
> intervals contain the truth.

What it does *not* mean:

| Wrong reading | What is wrong |
|---|---|
| "The truth lies between 61% and 79% with probability 95%." | The truth does not move. It is in this interval or it is not. The 95% belongs to the recipe, not to this interval. |
| "95% of the single results lie in the interval." | It is a range for the *average*. The single results here are 0 or 1. |
| "A second test will land in it with probability 95%." | Only with about 83%, because the second test has its own error. |
| "The number is 95% certain." | Only the luck of the draw is covered. If the questions are bad or were in the training data, no interval will tell you ([Samples that lie](#samples-that-lie)). |
| "The intervals of A and B overlap, so there is no difference." | The error of a *difference* is smaller than the two intervals suggest. Compute an interval for the difference ([Comparing two groups](../inference/README.md#comparing-two-groups)). |

If you want to say "the truth lies here with probability 95%", you must first say what you believed before the test. Then you compute another kind of range,
a *credible interval* ([Updating beliefs with data](../inference/README.md#updating-beliefs-with-data)). With much data both give almost the same numbers.
(The 83%: the difference between two equal tests has the standard error $\sqrt{2} \cdot \text{SE}$, and 83% of a bell curve lies within
$1.96 / \sqrt{2} = 1.39$.)

**A recipe must keep its promise, and you can test that.** Steps 1 and 2 are only approximately true: the shape is not exactly a bell curve, and we don't know
the true standard error and compute it from the measured share. So play it through with a known truth and count. This is the **coverage** of the recipe
(`./run statistics/coverage`). For $p = 0.7$ and $n = 100$ it is 95.0%, as promised. But for a model that is right in 95% of all cases and $n = 20$ questions it
is only **64%**. The reason: often all 20 answers are right. Then $\hat{p} = 1$, the standard error is 0, and the recipe reports "100% ± 0".

The **Wilson interval** repairs this. It takes every possible truth $p$ and asks: is the measured share within 1.96 standard errors of $p$, with the
standard error of *this* $p$? All $p$ with the answer "yes" form the interval. As a formula, $\lvert \hat{p} - p \rvert \le z \sqrt{p (1 - p) / n}$. Square
both sides, solve the quadratic equation, and the two ends are

```math
\frac{\hat{p} + \frac{z^2}{2n} \pm z \sqrt{\frac{\hat{p} (1 - \hat{p})}{n} + \frac{z^2}{4 n^2}}}{1 + \frac{z^2}{n}}
```

For 15 right answers out of 15 it says: from 80% to 100%. That is honest. The right side of the figure compares both recipes. Use Wilson when $n$ is small or
the share is near 0 or 1. (For a *mean* of few values 1.96 is too small, because $s$ is itself uncertain. Take 2.78 for 5 values, 2.26 for 10, 2.05 for 30.
This is called Student's t.)

**Nothing went wrong: the rule of three.** 300 random crash tests of a consensus algorithm, no violation. Is the failure probability 0? Ask which failure
probability $p$ would make 300 clean runs a 5% surprise: $(1 - p)^{300} = 0.05$. Take logarithms: $300 \cdot \ln(1 - p) = \ln 0.05 = -3.0$. For small $p$ the
logarithm $\ln(1 - p)$ is almost $-p$ ([Small changes](../derivatives/README.md#small-changes-linear-approximation)). So $p \approx 3 / 300$, which is 1%.

> $n$ runs without a failure show, with 95% confidence, that the failure probability is below about $3/n$. They don't show that it is 0.

**One new value: the prediction interval.** 36 trips took 30 minutes on average, with a standard deviation of 6. The *average* trip is known well:
$30 \pm 1.96 \cdot 6 / \sqrt{36}$, that is ±2 minutes. But *your* next trip has its own luck: $\pm 1.96 \cdot 6 \cdot \sqrt{1 + 1/36}$, that is ±12 minutes.
More data make the first interval narrow, but not the second. A forecast needs the second kind. (The formula assumes a bell curve. For long tails use
percentiles: "between the p10 and the p90 of past trips".)

**Your turn.** 240 of 400 answers are correct. (a) What is the 95% interval? (b) How many questions make it half as wide? (c) A colleague says: "So the truth
lies between 55% and 65% with probability 95%." Correct the sentence.

<details><summary>Answer</summary>

(a) $0.6 \pm 1.96 \cdot \sqrt{0.6 \cdot 0.4 / 400} = 0.6 \pm 0.048$, so 55.2% to 64.8%. (b) Four times as many, 1,600, because the error falls with the
square root. (c) "This recipe catches the truth in 95% of all tests. This time it gave 55% to 65%. Whether this one caught it, nobody can see."

</details>

**Where it is used.**
[evals: error bars of a score](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number) ·
[evals: why 0 of 42 right is not a certain 0](https://github.com/aman1117/ml/blob/main/evals/README.md#9-likelihood-evals-perplexity-bits-per-byte-multiple-choice) ·
[consensus: 300 random runs without a violation](https://github.com/aman1117/system-design/blob/main/consensus/README.md#7-raft-iii-safety-the-election-restriction-and-figure-8) ·
[experimentation: does the interval contain a known effect in 95% of the tests?](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#14-follow-up-questions) ·
[principal: a prediction interval for next year's traffic (exercise 5)](https://github.com/aman1117/system-design/blob/main/principal/README.md#21-exercises)

---

## The bootstrap

**The question.** 40 requests, and their *median* is 48 ms. How sure is this number? For a mean there is the formula $s / \sqrt{n}$. For a median, a p95 or an
$F_1$ score there is no simple one.

**Small example.** Three values: 1, 2, 6. Draw three values from them **with putting back**, so a value may come twice. This is called a **resample**. There
are $3 \cdot 3 \cdot 3 = 27$ equally likely results, so we can list them all:

| Resample (in any order) | Cases of 27 | Mean | Median |
|---|---|---|---|
| 1, 1, 1 | 1 | 1 | 1 |
| 1, 1, 2 | 3 | 1.33 | 1 |
| 1, 1, 6 | 3 | 2.67 | 1 |
| 1, 2, 2 | 3 | 1.67 | 2 |
| 2, 2, 2 | 1 | 2 | 2 |
| 1, 2, 6 | 6 | 3 | 2 |
| 2, 2, 6 | 3 | 3.33 | 2 |
| 1, 6, 6 | 3 | 4.33 | 6 |
| 2, 6, 6 | 3 | 4.67 | 6 |
| 6, 6, 6 | 1 | 6 | 6 |

The median is 1 in 7 cases, 2 in 13 cases and 6 in 7 cases. So "the median is 2" is a very uncertain statement. For the mean we can compare with the formula:
the 27 means have the standard deviation 1.25, and $\sigma / \sqrt{n} = 2.16 / \sqrt{3} = 1.25$. The same number, and the list did not need the formula.

**In symbols.**

```math
\theta^{\ast}_b = \text{stat}(\text{resample } b), \quad b = 1, \dots, B
\qquad\qquad
\text{95\% interval} = \big[ \, p_{2.5} \text{ of all } \theta^{\ast}_b, \;\; p_{97.5} \text{ of all } \theta^{\ast}_b \, \big]
```

"Draw a resample, compute your statistic from it (*stat* can be a median, a p95, an F1 score), call the result theta star, and do this $B$ times, for example
10,000 times. The interval goes from the 2.5th to the 97.5th [percentile](#percentiles) of the results." The star marks numbers that come from a resample. In
C++ it is one loop: `bootstrap()` in `recipes.hpp`.

**Why it is true.** What we want to know: how much would the median jump if we measured 40 *new* requests, again and again? We can't measure again. The idea:
the sample is the best picture of the world that we have. So let the sample play the role of the world, and draw new samples from it.

```
the real world ── draw 40 ──> the sample   ── median ──>  48 ms
the sample     ── draw 40 ──> a resample   ── median ──>  43 ms, 38 ms, 56 ms, ...
```

For the *mean* we can prove that it works. One value drawn from the sample has the variance $\hat{\sigma}^2$ of the sample. A resample has $n$ independent
draws, so its mean has the standard deviation $\hat{\sigma} / \sqrt{n}$ ([Adding random quantities](../expectation/README.md#adding-random-quantities)). That is
the formula of the standard error, as in the example. For the median and other statistics the full proof needs more mathematics than this page has. The next
picture is evidence, not a proof.

![A sample with three resamples, and the medians of 20,000 resamples next to the medians of 20,000 new samples](images/bootstrap.svg)

**What to look at:** on the right, orange: the medians of 20,000 resamples of *one* sample. Black: the medians of 20,000 really new samples, which you never have
in practice. The middle is a little different, but the width is about the same, and the width is what we need.

**Why with putting back?** Without it every resample would be the old sample in another order, and nothing would vary. With it, a given value is missing in about
37% of the resamples, $(1 - 1/n)^n$, and in others it appears twice or more.

**What do you draw?** Always the *independent* units. If 216 questions belong to 7 paragraphs, and questions about the same paragraph succeed or fail together,
then you have 7 independent units and not 216. Draw paragraphs. In the evals module the honest interval is 2.7 times as wide as the one from single
questions. In the same way draw users and not page views, tasks and not runs.

To compare two systems on the same questions, draw questions and keep both results of a question together: the *paired* bootstrap
([Less noise](../inference/README.md#less-noise-pairs-strata-and-control-variates)). If the whole 95% interval of the difference lies above −1 point, you can
say with 95% confidence that the new system is at most 1 point worse. This is called a *non-inferiority* test.

**Careful.**

- *"10,000 resamples are as good as 10,000 measurements."* No new information appears. More resamples only make the two ends of the interval steadier.
- *"The bootstrap always works."* It knows nothing except the sample. If 15 of 15 answers are right, every resample is 15 of 15, and the interval is "100% to
  100%". (Use [Wilson](#confidence-intervals).) A maximum, or a p99.9 of 100 values, can't be bootstrapped either. And with only 10 values the "95%" interval of
  a mean catches the truth in only about 90% of the cases, with long-tailed data in 84%.

**Your turn.** Five response times: 3, 3, 3, 3 and 8 ms. (a) With which probability does a resample contain no 8 at all? (b) What follows for the lower end of the
95% interval of the mean?

<details><summary>Answer</summary>

(a) Each draw misses the 8 with probability $4/5$, and the five draws are independent: $(4/5)^5 = 0.33$. (b) In 33% of the resamples the mean is exactly 3, the
smallest possible value. That is more than 2.5%, so the interval starts at 3 ms.

</details>

**Where it is used.**
[evals: resampling questions, and then paragraphs](https://github.com/aman1117/ml/blob/main/evals/README.md#the-bootstrap) ·
[agents: resampling tasks](https://github.com/aman1117/ml/blob/main/agents/README.md#11-evaluating-agents) ·
[rag: a paired bootstrap between two retrievers](https://github.com/aman1117/ml/blob/main/rag/README.md#11-retrieval-metrics-and-how-sure-we-can-be) ·
[experimentation: error bars for a p95 per user](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#64-the-statistics-service-variance-ratio-metrics-cuped-and-peeking) ·
[vector search: is the new model at least not worse?](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#65-re-embedding-on-a-model-upgrade)

---

## Samples that lie

**The question.** A server freezes for five seconds. A load test runs at the same time and reports: 1 of 8 requests was slow. The users complain: 5 of 12 were
slow. Same server, same twelve seconds. Who is lying?

**Small example.** One user arrives every second. A normal answer takes 0.1 s. From second 3.5 to second 8.5 the server does nothing.

![A test client that waits for each answer, and users who arrive every second](images/closed_loop.svg)

**What to look at:** on the right the users don't know each other. They keep coming, and those who come at 4, 5, 6, 7 and 8 s wait until the freeze is over. On
the left the test client also wants to send one request per second, but it *waits for each answer* before it sends the next one. During the freeze it sends
nothing. The four requests that it did not send would all have been slow.

| | Requests | Slow | Mean |
|---|---|---|---|
| users | 12 | 5 (42%) | $(7 \cdot 0.1 + 4.6 + 3.6 + 2.6 + 1.6 + 0.6) / 12 = 1.14$ s |
| test client | 8 | 1 (13%) | $(7 \cdot 0.1 + 4.6) / 8 = 0.66$ s |

Nobody lies. But the client's sample contains mostly the good moments. This is **selection bias**: whether a value gets into the sample depends on the value
itself. (In load tests it has its own name, *coordinated omission*.)

**In symbols.** Let $s_i = 1$ if the value $x_i$ gets into the sample and $s_i = 0$ if it does not. Then the average that you see is

```math
\frac{\sum_i s_i x_i}{\sum_i s_i} = \mathbb{E}[X] + \frac{\mathrm{Cov}(X, s)}{\mathbb{E}[s]}
```

"What you see is the true average plus an error. The error is the [covariance](../expectation/README.md#covariance-and-correlation) between the value and being
seen, divided by the share that is seen." Here the true average is 1.14 s. The error is −0.48 s, because slow requests are seen less often. Together: 0.66 s.

**Why it is true.** Divide the top and the bottom of the fraction on the left by the number of all values. The top becomes the average of $s x$, the bottom the
average of $s$. The second equation is the shortcut for the covariance:

$$\text{what you see} = \frac{\mathbb{E}[s X]}{\mathbb{E}[s]} \qquad\qquad \mathrm{Cov}(X, s) = \mathbb{E}[s X] - \mathbb{E}[s] \cdot \mathbb{E}[X]$$

Divide the second equation by $\mathbb{E}[s]$ and add $\mathbb{E}[X]$ on both sides. That is the formula. Two things follow from it:

1. If being seen has nothing to do with the value, the covariance is 0 and the sample is fair on average. Drawing at random guarantees this.
2. **The number of values does not appear in it.** More data make a biased sample more precise, but not more true. In 1936 the magazine *The Literary Digest* got
   2.4 million answers to its poll before the US election and predicted a clear victory of Landon. Roosevelt won in a landslide. George Gallup had asked about
   50,000 people and named the right winner.

**A checklist for your own data:**

| Name | What goes wrong | Example | Repair |
|---|---|---|---|
| selection | some values have a better chance to be in the sample | the share of successful appeals: people appeal mostly when the decision was wrong | draw at random |
| survivorship | only those who are still there are counted | users who gave up on the first day are missing in the survey of the second month | follow a fixed group from the start |
| coordinated omission | the load generator waits when the server is slow | the example above | send on a fixed schedule |
| censoring | unfinished cases are thrown away or counted as "no" | elections cut off after 10 s; a fraud complaint that comes three weeks later | keep "more than 10 s" as a value; wait until the labels are complete |
| leakage | the data contain the answer, or the future | a click rate that already includes the click you want to predict | use only what was known at that moment |
| winner's curse | the best of many noisy scores is too high | the best of 12 models scores 0.34 in the test that selected it and 0.28 on new questions | test the winner again on new data |
| distribution shift | the world has changed since the sample was taken | an old threshold used with a new model | measure again, and watch for drift |
| undersampling | a rare class is made frequent on purpose | keep all fraud cases, but only 1% of the good payments | allowed, but correct the predicted probabilities (problem 9 below) |
| surrogate metric | you measure what is easy, not what you want | clicks instead of satisfied users | compare with the real goal from time to time |
| post-treatment bias | you filter by something that the change itself influences | comparing only the users who finished the new checkout | filter only by facts from before the change |

**A median survives censoring.** Of five elections, three took 2, 3 and 4 s, and two were stopped at 10 s without a leader. The median of the *finished* ones is
3 s. But the two others belong in the list, at its end: 2, 3, **4**, > 10, > 10. The median is 4 s. We know it exactly, although we don't know the two long
times. (This works as long as more than half of the values are finished.) A mean can't be saved like this. We only know that it is at least
$(2 + 3 + 4 + 10 + 10) / 5 = 5.8$ s.

**Your turn.** 100 requests per second for 100 s. A normal answer takes 10 ms. Once, the server freezes for 10 s. (a) Which p99 does a test client report that waits
for each answer? (b) Which p99 do users see who arrive every 10 ms?

<details><summary>Answer</summary>

(a) The client sends about 9,000 fast requests and one that takes 10 s. One in 9,000 is far less than 1%, so its p99 is 10 ms. (b) 1,000 of the 10,000 users arrive
during the freeze and wait 10 s, 9.99 s, 9.98 s and so on. The slowest 1% are 100 users, and they all wait more than 9 s. So the p99 is about 9 s, 900 times as much.

</details>

**Where it is used.**
[serving: a load test that sends on a schedule](https://github.com/aman1117/ml/blob/main/serving/README.md#10-load-testing-and-capacity-planning) ·
[consensus: an election without a winner counts as "> 10 s"](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election) ·
[fraud detection: labels that arrive weeks later](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#62-point-in-time-correct-training-data-and-the-bias-of-late-labels) ·
[evals: the best of 12 training runs](https://github.com/aman1117/ml/blob/main/evals/README.md#13-goodhart-overfitting-to-the-eval) ·
[content moderation: what appeals can't tell you](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#64-enforcement-ladders-appeals-and-policy-versioning)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The mean is the typical value." | 10, 8, 961, 12, 9 ms: the mean is 200 ms. | Typical: the median. For totals: the mean. |
| "I have 1,000 requests, so I can show a p99.9." | About one request decides. In 37% of the cases none is slow enough. | Have 100 values beyond the percentile. |
| "Average the p99s of all servers." | Percentiles can't be averaged. | Add the histograms, then read the p99. |
| "B wins every day, so B wins in total." | The days have different weights for A and B. | Compare day by day, or use the same weights. |
| "The smooth curve shows the present." | It is made of old values. | It is late by about $\beta / (1 - \beta)$ steps. |
| "Unbiased means correct." | One unbiased guess can be far off. | Right on average. Look at the variance as well. |
| "The truth is in my interval with probability 95%." | The truth does not jump, the interval does. | The recipe works in 95% of all tests. |
| "No failure in 100 runs: it is safe." | Code that fails in 3% of all runs survives 100 runs with probability 5%. | The failure rate is below about $3/n$. |
| "We have millions of rows, so the sample is fine." | The size does not appear in the formula of the bias. | Ask how a value gets into the data. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule
use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* You have 250 sorted response times and want the p95. The place is $0.95 \cdot 250 = 237.5$. So you take the value at place … .

<details><summary>Answer</summary>

Round up: place 238. At place 237 only $237 / 250 = 0.948$, that is 94.8% of the requests, would be done.

</details>

**2.** *(Finish the last two steps.)* 64 of 100 answers are right. The standard error is $\sqrt{0.64 \cdot 0.36 / 100} = 0.048$. So the half-width of the 95%
interval is … , and the interval goes from … to … .

<details><summary>Answer</summary>

$1.96 \cdot 0.048 = 0.094$. The interval goes from 54.6% to 73.4%.

</details>

**3.** A server gets 40 requests per second. The median response time is 16 ms, the mean is 64 ms. How many requests are inside the server on average?

<details><summary>Answer</summary>

[Little's law](../queueing/README.md#littles-law): arrivals per second times the *mean* time inside, $40 \cdot 0.064 = 2.6$ requests. The number inside comes from
the total of all times, so it needs the mean. With the median you would get 0.64, four times too small.

</details>

**4.** A pipeline copies four equal parts of 1 GB at 200, 200, 200 and 20 MB/s. A colleague reports an average of 155 MB/s. What is the real average speed?

<details><summary>Answer</summary>

The parts have equal sizes, so add the times: $5 + 5 + 5 + 50 = 65$ s for 4,000 MB, that is 61.5 MB/s. The slow part takes 50 of the 65 seconds. (The harmonic mean
gives the same: $4 / (3/200 + 1/20) = 61.5$.)

</details>

**5.** Your dashboard draws the p99.9 of every minute. The service has 200 requests per second. Is the graph worth looking at? What would you draw?

<details><summary>Answer</summary>

12,000 requests per minute, so 12 ± 7 of them are slower than the true p99.9. The graph shows mostly luck. For 100 values beyond the percentile you need 100,000
requests, 500 s or about 8 minutes. Or draw the p99: 120 values lie beyond it in every minute.

</details>

**6.** 0 failures in 300 test runs. The specification asks for a failure probability below 0.1%. Is this shown? How many clean runs would show it?

<details><summary>Answer</summary>

No. By the rule of three, 300 clean runs only show that it is below about $3/300$, which is 1%. Code that fails in 0.5% of all runs survives 300 runs with
probability $0.995^{300} = 0.22$ ([At least one](../probability/README.md#at-least-one)). For 0.1% you need $3 / 0.001 = 3{,}000$ clean runs.

</details>

**7.** An alarm uses an exponential average of the error rate with $\beta = 0.95$ per minute and stands at 0%. An outage begins with 10% errors. When does the
average reach 5%?

<details><summary>Answer</summary>

After $t$ minutes the average is $10 \cdot (1 - 0.95^t)$ percent, because the old zeros keep the weight $0.95^t$. It is 5 when $0.95^t = 0.5$, so
$t = \ln 0.5 / \ln 0.95 = 13.5$. After 14 minutes. (This is a [half-life](../exponents_logs/README.md#exponential-decay-and-half-life).)

</details>

**8.** Somebody takes the largest of 20 measured latencies as an estimate of "the largest possible latency". Is this estimator biased? In which direction? Does it
help to measure 200?

<details><summary>Answer</summary>

It is biased downwards. The largest value that you saw can't be above the largest possible one, and it is usually below. With 200 values the bias becomes smaller but
does not disappear. (Here more data help, because the bias comes from the small sample. They would not help if the sample itself were unfair.)

</details>

**9.** A fraud model was trained with all fraud cases but only 1% of the good payments. For one payment it says $p' = 0.5$. What is the real probability of fraud?

<details><summary>Answer</summary>

Think in odds. In the training data the odds are 1 to 1. But only 1 in 100 good payments was kept, so in reality there are 100 times as many of them: the odds are 1
to 100. The probability is $1 / 101$, about 1%. As a formula: $p = p' / (p' + (1 - p') / w)$ with the kept share $w = 0.01$.
([Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts) is the same idea.)

</details>

**10.** A video is shown 100 times. 2 viewers click and watch 3 and 7 minutes. A logistic regression without any clues (only the constant $b$) is trained, and each
click counts as many times as it was watched in minutes. Which odds does maximum likelihood give, and what do they tell you?

<details><summary>Answer</summary>

The "successes" have the total weight $3 + 7 = 10$, the "failures" 98. The best $p$ is the share of the successes, $10 / 108$, so the odds are $10 / 98 = 0.10$. That
is almost the watch time per impression, $10 / 100 = 0.1$ minutes. YouTube ranked videos by
[expected watch time](https://github.com/aman1117/system-design/blob/main/papers/README.md#ml-systems) in this way.

</details>

**11.** *(Explain it.)* An app asks: "Do you like our app?" 94% of 50,000 answers say yes. Explain in three sentences why this number may be worthless.

<details><summary>One possible answer</summary>

People who did not like the app have deleted it and can't answer, so only the survivors are asked. Among those who are asked, happy people may answer more often.
50,000 answers make the number precise (±0.2 points), but not fair, because the size of a sample does not remove a selection.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. "Our p99 is 300 ms." What does this mean, and what does it not say?</summary>

At least 99% of the requests finished within 300 ms, and 300 ms is the smallest number with this property. It does not say how slow the last 1% is: that can be
301 ms or a minute. And it does not say how many requests were counted. With fewer than about 10,000 the number is shaky.

</details>

<details><summary>2. When do you report the median, and when must you use the mean?</summary>

The median describes a typical case and ignores outliers. Only the mean gives totals: work, cost, memory, the number of requests in a system. A mean far above the
median says that there is a long tail. For latency show the median *and* high percentiles.

</details>

<details><summary>3. How many requests do you need for a p99.9?</summary>

Only 1 in 1,000 is beyond it. The number beyond it in the sample varies by about its square root. With 100 of them (100,000 requests) the place is known to about ±20
of 100, which is usable. With 1,000 requests one lucky or unlucky value decides.

</details>

<details><summary>4. What does a 95% confidence interval promise?</summary>

If I repeat the whole measurement many times and build the interval in the same way, 95% of the intervals contain the true value. It does not say that the truth lies
in this interval with probability 95%, and not that 95% of the data lie in it. It covers only random sampling error, not a biased sample.

</details>

<details><summary>5. Two hundred servers. How do you show one correct p99?</summary>

Every server counts its requests in the same buckets. Add the counters, which is exact, and read the p99 from the sum. The error is at most the width of one bucket, so
put an edge at the limit you care about, or use buckets that grow by a constant factor. Averaging 200 p99s is wrong.

</details>

<details><summary>6. How do you get an error bar for a p95 or an F1 score?</summary>

With the bootstrap: draw as many cases as you have, with putting back, compute the statistic, repeat 10,000 times, and take the middle 95% of the results. Draw the
independent units, for example users or documents, not single requests. It fails for tiny samples, for extremes, and when every case is right.

</details>

<details><summary>7. Version B is better on every single day, but worse over the whole experiment. What happened?</summary>

Simpson's paradox. The split changed during the experiment, so the two versions have different shares of good and bad days, and the totals compare the days. Compare
within each day and combine the days with the same weights for both. Better: don't change the split during an experiment.

</details>

<details><summary>8. Your load test shows a p99 of 12 ms, your users see 900 ms. Which mistake do you look for first?</summary>

Does the load generator wait for an answer before it sends the next request? Then it sends nothing while the server is stuck, and the slow requests are missing
(coordinated omission). Send on a fixed schedule, and count the time from the moment when the request *should* have been sent.

</details>

<details><summary>9. Why is cross-entropy the loss of a language model?</summary>

It is maximum likelihood. The model gives a probability to each next token, and the probability of the whole text is the product. We want the weights that make the
real text as probable as possible. That is the same as making the average of minus the logarithm of these probabilities as small as possible, and this average is the
cross-entropy.

</details>

## Resources

- [Seeing Theory: Frequentist Inference](https://seeing-theory.brown.edu/frequentist-inference/index.html): watch confidence intervals hit and miss, and a bootstrap grow (Brown University).
- [Gil Tene: How NOT to Measure Latency](https://www.youtube.com/watch?v=lJ8ydIuPFeU): percentiles and coordinated omission, in one talk.
- [Kristoffer Magnusson: Understanding Maximum Likelihood Estimation](https://rpsychologist.com/likelihood): move the parameters yourself and see the likelihood change.
- [Greenland et al. (2016): a guide to misinterpretations](https://pmc.ncbi.nlm.nih.gov/articles/PMC4877414/): 25 wrong readings of p-values, confidence intervals and power, explained.
- [Tim Hesterberg: What Teachers Should Know about the Bootstrap](https://arxiv.org/abs/1411.5279): when it works, when it does not, and why.
- Next in this repo: [Deciding from data](../inference/README.md) and [Measuring predictions](../metrics/README.md).
