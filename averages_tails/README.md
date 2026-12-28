# Many repetitions: averages and tails

One measurement tells you little. A thousand measurements tell you a lot, but how much exactly? This module gives the answer: how far an
average can be from the truth, how many samples you need, what shape the error has, and how rare a very bad case is.

Three questions come up again and again in both repos. *Is this difference real, or only noise? How many questions, requests or runs do I
need? How slow are the slowest 1% of all requests?* All three are answered here, with the reasons.

**After this module** you can put an error bar on any average or share, compute what a given precision costs, give a guarantee without
knowing the shape of the data, and combine the p99s of many servers in the right way.

**Before you start:** you need the [standard deviation](../expectation/README.md#standard-deviation) and the rule that variances of
independent quantities add up ([Adding random quantities](../expectation/README.md#adding-random-quantities)). Quick test: 100 independent
waiting times are added, each with a standard deviation of 3 ms. If you know why the total has a standard deviation of 30 ms and not 300 ms,
you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [The law of large numbers](#the-law-of-large-numbers) | Why does a score settle down when there are more questions? |
| ★ [The standard error](#the-standard-error) | How far off is my average, and how many samples do I need? |
| [The central limit theorem](#the-central-limit-theorem) | Why may I use a bell curve for averages of data that look nothing like a bell? |
| [Guarantees without knowing the shape](#guarantees-without-knowing-the-shape) | What can I promise if I only know the average? |
| [Exponentially small tails](#exponentially-small-tails) | 505,000 against 495,000: luck or a bug? |
| [Percentiles and tail latency](#percentiles-and-tail-latency) | Why can't I average the p99s of ten servers, and what do I do instead? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `average_visual.cpp` | **Step by step in your terminal:** a score settles, twenty exams get error bars, totals become bell curves, and two p90s cannot be averaged. Press Enter for each step. |
| `sample_size.cpp` | How many samples do you need? Choose the margin and how sure you want to be. The program gives three answers and tests them. |
| `fleet_percentiles.cpp` | Ten servers, one of them slow: the average of the p99s, the truth, and histograms that can be added. |
| `tails.hpp` | The formulas of this page as small functions. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module averages_tails`). |
| `averages_tails_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom, because each lesson uses the one before. Cover the text when you do *Your turn*. Run
`./run averages_tails/average_visual` after the third lesson, and do the [mixed practice](#mixed-practice) on another day. If you have time
for one lesson only, take [the standard error](#the-standard-error): both repos use it more often than all other lessons of this page
together.

---

## The law of large numbers

**The question.** A model answers test questions, one after the other. It starts with luck: 8 of the first 10 answers are right, a score of
80%. After 1,000 questions the score is 50.3%. Did the model have a time of *bad* luck in between, to pay back the good luck at the start?
Make a guess before you read on.

**Small example.** Say that the model is right half of the time, like a coin. In 10 questions you expect 5 right answers, so it got 3 extra.
Now let the other 990 questions be completely ordinary:

| | Questions | Right | Score | Extra right answers |
|---|---|---|---|---|
| lucky start | 10 | 8 | 80% | 3 |
| ordinary rest | 990 | 495 | 50% | 0 |
| **together** | **1,000** | **503** | **50.3%** | **3** |

Nobody took the 3 extra answers back. But 3 extra answers among 1,000 are only 0.3 points. The score settles because luck is *diluted*, like
a drop of ink in more and more water. It is not paid back.

![Six runs: the score settles, the number of extra right answers does not](images/settle.svg)

**What to look at:** on the left the scores of six runs close in on 50%. The blue run starts like the example, with 8 of 10. On the right
the same six runs, drawn as the number of right answers above or below half. This number does not go back to 0. It wanders further and
further away, but much more slowly than the number of questions grows. (The grey band is two [standard errors](#the-standard-error) wide on
each side.)

**In symbols.** Repeat an experiment $n$ times, independently. Call the results $X_1, \dots, X_n$ (here 1 for right and 0 for wrong) and
their expected value $\mu$ (here 0.5). Their average is the **sample mean** $\bar X_n$, "X bar" (0.8 after the first 10 questions). Choose
any margin $\varepsilon > 0$ ("epsilon"), as small as you like. Then:

```math
P\big(\lvert \bar X_n - \mu \rvert \ge \varepsilon\big) \;\to\; 0 \qquad \text{as } n \to \infty
```

"The chance that the average misses the expected value by epsilon or more goes to 0 when $n$ grows."

**Why it is true.** The module on averages and spread has proved everything we need.

1. The average of $n$ independent results has the expected value $\mu$ and the standard deviation $\sigma / \sqrt{n}$, where $\sigma$ is the
   standard deviation of one result ([Adding random quantities](../expectation/README.md#adding-random-quantities)). (If $\sigma = 0$, every
   result is $\mu$, and there is nothing to prove.)
2. Measure the margin in these standard deviations: $\varepsilon$ is $k = \varepsilon \sqrt{n} / \sigma$ of them.
3. At most $1/k^2$ of all cases are $k$ or more standard deviations away from the mean, whatever the shape. That is Chebyshev's inequality
   ([Standard deviation](../expectation/README.md#standard-deviation)). So:

   $$P(\lvert \bar X_n - \mu \rvert \ge \varepsilon) \le \frac{1}{k^2} = \frac{\sigma^2}{n \varepsilon^2}$$

4. $\sigma$ and $\varepsilon$ stay the same while $n$ grows. So the right side goes to 0.

With numbers: a yes/no result with $\mu = 0.5$ has $\sigma = 0.5$. For a margin of 10 points ($\varepsilon = 0.1$) and 100 questions the
limit is $0.25 / (100 \cdot 0.01) = 0.25$, that is 25%. After 1,000 questions it is 2.5%, after 10,000 it is 0.25%. The true chances are
much smaller (5.7% for 100 questions), but a limit that goes to 0 is all we need. (This proof needs a finite $\sigma$. The law also holds
without it, as long as $\mu$ exists. That proof is longer, and we leave it out.)

**"With probability 1".** In Raft, a method to elect a leader, every server waits for a random time before it asks for votes, so that two of
them rarely ask at the same moment. Sometimes they still do. Then nobody wins, and a new round starts. Say that a round fails with
probability 0.38, independently of the others. Then the first $k$ rounds all fail with probability $0.38^k$: 38%, 14%, 5.5%, … This goes
to 0. People say that the election ends **with probability 1**, or **almost surely**. It does not mean that some round is guaranteed to be
the last one. (There is also a *strong* law of large numbers: with probability 1, the running average of one endless run settles at the
expected value.)

**Careful.** *"With enough data the average is right."* It settles at the expected value of *what you sample*. Two things can go wrong:

- **The sample is not what you think.** If the test questions are easier than the real ones, the score settles very nicely at the wrong
  number. And 1,000 copies of one question are still one question: the results are not independent, so nothing cancels.
- **There is no expected value.** Some quantities have so many huge values that a single one can decide the whole average. An example is a
  [Pareto tail](../distributions/README.md#zipf-pareto-and-the-8020-rule) with an exponent of 1 or less. Such averages never settle.

**Your turn.** A load balancer sends each request to server A or server B at random. After 100 requests A has 60 and B has 40. The next
9,900 requests are ordinary. How many requests does each server have then? How large is the lead of A before and after, in requests and in
percent of all requests?

<details><summary>Answer</summary>

A: $60 + 4950 = 5010$. B: $40 + 4950 = 4990$. The lead is 20 requests before and 20 requests after. But 20 of 100 is 20%, and 20 of 10,000
is 0.2%. The load is balanced although nobody corrected the start.

</details>

**Where it is used.**
[caching: 40,000 simulated requests land about 1% from the formula](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) ·
[search: word statistics of one shard agree with all shards, if shards are large and random](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#7-distributed-search-sharding-scatter-gather-global-idf-and-the-tail) ·
[S3: the bursts of many customers cancel](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#6-amazon-s3-durability-as-a-process-strong-consistency-as-an-upgrade) ·
[serving: 200,000 draws come close to the exact probabilities](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding) ·
[consensus: why Raft picks random timeouts](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election)

---

## The standard error

**The question.** A language model answers 62 of 216 test questions right: 28.7%. With 216 other questions of the same kind, the score would
be different. By how much, usually: 0.3 points, 3 points or 10 points? And how many questions do you need for half of that error?

**Small example.** Make it so small that we can list everything. A model is right half of the time.

- **One question.** The score is 0 or 1. Both are 0.5 away from the truth. So the standard deviation of the score is 0.5.
- **Four questions.** There are $2^4 = 16$ equally likely lists of right and wrong answers:

| Score of four questions | 0 | 0.25 | 0.5 | 0.75 | 1 |
|---|---|---|---|---|---|
| Lists (of 16) | 1 | 4 | 6 | 4 | 1 |
| Distance from the truth, squared | 0.25 | 0.0625 | 0 | 0.0625 | 0.25 |

The average squared distance is $(1 \cdot 0.25 + 4 \cdot 0.0625 + 6 \cdot 0 + 4 \cdot 0.0625 + 1 \cdot 0.25) / 16 = 1/16$. Its root is 0.25.

Four times the questions, **half** the error. Not a quarter.

![Three histograms of scores that get narrower](images/four_times.svg)

**What to look at:** the arrows. From row to row there are four times as many questions, and the arrow is half as long.

**In symbols.** The standard deviation of an average is called its **standard error** (SE). It says how far an average of $n$ values usually
is from the truth. If one value has the standard deviation $\sigma$, then:

```math
\text{SE} = \frac{\sigma}{\sqrt{n}} \qquad\qquad \text{and for a share of yes/no results:} \quad \text{SE} = \sqrt{\frac{p(1-p)}{n}}
```

"The standard error is the standard deviation of one value, divided by the root of the number of values." In the example $\sigma = 0.5$ and
$n = 4$, so it is $0.5 / 2 = 0.25$. In the second formula $p$ is the true share of "yes".

You never know $p$ exactly. Put the measured share in its place. It is written $\hat p$ ("p hat"; the hat means "estimated from data"). For
other values use the standard deviation $s$ of your sample ([dividing by N − 1](../expectation/README.md#n-or-n-minus-1)). So for the
question:

$$\hat p = \frac{62}{216} = 0.287 \qquad \text{SE} = \sqrt{\frac{0.287 \cdot 0.713}{216}} = 0.031$$

The score is usually about 3 points off. About 95 of 100 averages lie within *two* standard errors of the truth (the
[next lesson](#the-central-limit-theorem) says why), so people write 29 ± 6 points. What exactly the 95% mean is a lesson of its own:
[Confidence intervals](../statistics/README.md#confidence-intervals).

**Why it is true.** For the average of $n$ independent values:

1. Add the values. Variances of independent quantities add up, so the sum has the variance $n \sigma^2$.
2. Divide the sum by $n$. Every distance becomes $n$ times smaller, so every *squared* distance becomes $n^2$ times smaller:
   $n \sigma^2 / n^2 = \sigma^2 / n$.
3. Take the root: $\sigma / \sqrt{n}$.

In words: some errors are too high, some are too low, and they partly cancel. So the error of the sum grows only like $\sqrt{n}$, but we
divide it by the full $n$.

For yes/no results write 1 for yes and 0 for no. The mean is $p$. Squaring changes nothing ($0^2 = 0$ and $1^2 = 1$), so the mean of the
squares is $p$ too. The variance is the mean of the squares minus the square of the mean ([Variance](../expectation/README.md#variance)):
$\sigma^2 = p - p^2 = p(1-p)$. For $p = 0.5$ this is 0.25, the largest value it can have. For $p = 0.3$ it is 0.21, for $p = 0.01$ only
0.0099.

**How many samples do I need?** Decide how large *two* standard errors may be. Call this margin $m$ and solve $m = 2\sqrt{p(1-p)/n}$ for
$n$:

```math
n = \frac{4\,p(1-p)}{m^2} \;\le\; \frac{1}{m^2}
```

The last step uses $p(1-p) \le 1/4$. So "one over the margin squared" is enough for *every* share:

| Margin (two SE) | ± 10 points | ± 5 | ± 3 | ± 1 | ± 0.1 |
|---|---|---|---|---|---|
| Samples (rounded up) | 100 | 400 | 1,112 | 10,000 | 1,000,000 |

With 1.96 instead of 2, ± 3 points take 1,068 answers. This is why an opinion poll of about 1,000 people reports ± 3 points. For the average
of other values the same steps give $n = 4 \sigma^2 / m^2$. (To see a *difference* between two groups you need more:
[Errors, power and sample size](../inference/README.md#errors-power-and-sample-size).)

![Two standard errors against the number of samples on log scales](images/how_many.svg)

**What to look at:** one step to the right is 10 times the samples, and every line falls by one step. That is a factor of about 3, exactly
$\sqrt{10}$. So one more correct digit, a factor of 10, costs 100 times the samples, for every share. The dots are simulated.

**Small samples** show very little. With 40 questions the score can only move in steps of $1/40$, that is 2.5 points. With 6 questions the
standard error is up to 20 points: a story, not a measurement.

**Rare things: count the events, not the samples.** 5 of 10,000 views show forbidden content, so $p = 0.0005$. An error of ± 1 point would
be useless here. What matters is the error *in percent of* $p$, the **relative standard error** $\sqrt{(1-p)/(np)}$. For a small $p$ this is
almost $1/\sqrt{np}$, and $np$ is the number of events that you expect to see. So 100 events give an error of 10%, and 400 events give 5%.
To see 400 events at 5 in 10,000 you must check 800,000 views.

**Noise or a bug?** Divide the gap between two numbers by the standard error. Three examples from the system-design repo:

| Measured | Formula | Results | Standard error | Gap | Verdict |
|---|---|---|---|---|---|
| [83.9% consistent reads](https://github.com/aman1117/system-design/blob/main/replication/README.md#7-probabilistically-bounded-staleness-how-eventual-is-eventual) | 84.9% | 1,500 | 0.92 points | 1.1 SE | noise |
| [0.952% false positives](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#3-bloom-filters) | 1.004% | 100,000 | 0.032 points | 1.6 SE | noise |
| [0.032% false positives](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#17-exercises) | 5.027% | 25,000 | 0.138 points | 36 SE | a bug |

The same idea tells you how tolerant an automatic test must be. A test that allows 2 standard errors fails for a *correct* program once in
22 runs. With 4 standard errors it is once in 16,000.

**Standard errors you will meet:**

| Estimate | Standard error | Example |
|---|---|---|
| average of $n$ values | $\sigma / \sqrt{n}$ | 2,000 payments with $\sigma = 0.56$ charges: 0.0125 charges |
| share of $n$ yes/no results | $\sqrt{p(1-p)/n}$ | 30% of 200 views: 3.2 points |
| *number* of yes among $n$ | $\sqrt{np(1-p)}$ | 20,000 keys on 10 nodes: 2,000 ± 42 keys per node |
| rare events, relative | $1 / \sqrt{\text{events seen}}$ | 400 events: 5% |
| standard deviation, relative (bell-shaped data) | $1 / \sqrt{2(n-1)}$ | 30 runs: 13% |
| [HyperLogLog](../sketches/README.md#counting-distinct-things-hyperloglog) with $m$ registers, relative | $1.04 / \sqrt{m}$ | $m = 16{,}384$: 0.8% |

The first four rows follow from this lesson. The last two are not proved here; the check program measures them.

**Careful.** Three wrong ideas:

- *"More data makes the standard deviation smaller."* No. The standard deviation describes single values, and they stay as spread out as
  they are. The standard *error* describes the average, and that one shrinks.
- *"216 questions are 216 pieces of evidence."* Only if they are independent. In the example the questions belong to 7 paragraphs, and
  questions on the same paragraph succeed or fail together. The honest standard error is 7.6 points, not 3.1.
- *"0 failures in 200 runs, so the failure rate is 0."* The formula gives $\sqrt{0 \cdot 1 / 200} = 0$, and that is nonsense. Code that
  fails in 1.5% of all runs still survives 200 runs with probability $0.985^{200} \approx 5$%. After $n$ runs without a failure, a rate of
  up to about $3/n$ is possible. This is the rule of three ([Confidence intervals](../statistics/README.md#confidence-intervals)).

**Your turn.** A new video is shown 200 times, and 30% of the viewers watch it to the end. What is the standard error of the 30%? Can you
tell this video apart from one with 33%? How many views do you need for a standard error of 1 point?

<details><summary>Answer</summary>

$\sqrt{0.3 \cdot 0.7 / 200} = \sqrt{0.00105} = 0.032$, that is 3.2 points. 33% is less than one standard error away, so you can't tell them
apart. For 1 point: $0.01 = \sqrt{0.21 / n}$, so $n = 0.21 / 0.0001 = 2100$ views.

</details>

**Where it is used.**
[evals: error bars of a score, and questions that come in groups](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number) ·
[API design: why another seed prints 1.239 instead of 1.25](https://github.com/aman1117/system-design/blob/main/api_design/README.md#3-idempotency-keys-making-retry-the-post-safe) ·
[probabilistic: HyperLogLog averages over its registers](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog) ·
[content moderation: 800,000 labels for a rare thing](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#65-measuring-prevalence-by-sampling) ·
[observability: the noise of an A/B test](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change)

---

## The central limit theorem

**The question.** In a web shop 80% of the visitors buy nothing and 1% buy 20 things. An A/B test compares the average number of purchases
in two groups. It calls a difference real if it is larger than 1.96 standard errors, and the number 1.96 comes from the bell curve. But
purchases look nothing like a bell. Is the test wrong?

**Small example.** Start with something simple: the total of one, two and three dice. Count in how many ways each total can happen:

| Dice | Ways to get each total |
|---|---|
| 1 | 1, 1, 1, 1, 1, 1 (totals 1 to 6) |
| 2 | 1, 2, 3, 4, 5, 6, 5, 4, 3, 2, 1 (totals 2 to 12) |
| 3 | 1, 3, 6, 10, 15, 21, 25, 27, 27, 25, 21, 15, 10, 6, 3, 1 (totals 3 to 18) |

Every number is the sum of up to six neighbours in the row above. For example, a total of 10 with three dice needs a total of 4, 5, 6, 7, 8
or 9 from the first two dice, and then the third die must fit: $3 + 4 + 5 + 6 + 5 + 4 = 27$ ways. So one more die means averaging over
neighbours, and averaging makes every shape smoother: first flat, then a triangle, then a bell.

![Totals of dice and of purchases become bell curves](images/bell.svg)

**What to look at:** the orange curve is always the same bell curve (drawn lower where a green bar is very tall). In the top row the total
of ten dice already fits it. The purchases in the bottom row are very **lopsided**: a few huge values far to the right. They need many more
visitors, but they arrive at the same curve.

**In symbols.** Let $X_1, \dots, X_n$ be independent values from the same distribution, with mean $\mu$ and a finite standard deviation
$\sigma$. For large $n$:

```math
\frac{\bar X_n - \mu}{\sigma / \sqrt{n}} \;\approx\; \mathcal{N}(0, 1)
```

"The distance of the average from the truth, measured in standard errors, follows the standard bell curve. The shape of the single values
does not matter." $\mathcal{N}(0, 1)$ is short for the [normal distribution](../distributions/README.md#the-normal-distribution) with mean 0
and standard deviation 1. This is where the rule of two standard errors comes from:

| Distance from the truth | 1 SE | 1.96 SE | 3 SE | 4 SE |
|---|---|---|---|---|
| Share of all averages that are closer | 68% | 95% | 99.7% | 99.994% |

So the A/B test is right if the groups are large enough: it uses the bell curve for *averages*, not for single visitors.

**Why it is true (the idea, not a full proof).** Let us measure how lopsided a shape is. Turn all values into
[z-scores](../expectation/README.md#standardising) and average their *cubes*. A cube keeps the sign, so a long tail to the right gives a
positive number, and a symmetric shape gives 0. This number is called the **skewness** $\gamma$ ("gamma").

Example: a value is 0, 0, 0 or 4, all equally likely. The mean is 1. The distances are $-1, -1, -1, 3$, so the variance is $12 / 4 = 3$. The
cubes are $-1, -1, -1, 27$, on average 6. Divide by $\sigma^3 = 3 \sqrt{3} = 5.2$: the skewness is $\gamma = 1.15$. What happens to it when
we average $n$ values?

1. Take $n$ independent z-scores $Z_1, \dots, Z_n$ and multiply out the cube of their sum. It contains $n$ terms like $Z_1^3$. Each has the
   average $\gamma$, together $n \gamma$.
2. Every other term contains some factor only once, like $Z_1$ in $Z_1 \cdot Z_2^2$. The values are independent, so the average of the
   product is the product of the averages. And the single factor has the average 0. So all these terms vanish.
3. To bring the sum back to a standard deviation of 1, divide it by $\sqrt{n}$. That divides its cube by $n \sqrt{n}$. So the skewness of
   the average is $n \gamma / (n \sqrt{n}) = \gamma / \sqrt{n}$.

It goes to 0. After 100 values, 1.15 has become 0.115: the lopsided part dies out. The same steps with fourth powers give a number that goes
to 3, and that is exactly the value of the bell curve. In this way every special feature of the original shape disappears. Only the mean and
the standard deviation survive, so all shapes must end in the same curve. This is not a complete proof: we looked at two powers only, and we
did not show that the powers decide the shape.

**How many values are enough?** For a symmetric shape like a die, ten. A lopsided shape needs more. Here are averages of $n$ waiting times
([exponential](../distributions/README.md#exponential-waiting-without-memory), skewness 2), measured in their true standard error. If the
bell curve were exact, 2.5% of them would be more than 1.96 SE too high, and 2.5% too low:

| $n$ | 1 | 16 | 100 | 500 | bell curve |
|---|---|---|---|---|---|
| more than 1.96 SE too high | 5.2% | 3.7% | 3.0% | 2.7% | 2.5% |
| more than 1.96 SE too low | 0.0% | 1.0% | 1.9% | 2.2% | 2.5% |

A rule from online experiments asks for $355 \cdot \gamma^2$ values per average. Then both sides stay between 2% and 3%. The purchases of
the question have a skewness of 7.3, so this means about 19,000 visitors. At Bing the revenue per user had a skewness of about 18, and the
rule asks for 114,000 users (rule 7 in [Kohavi et al., 2014](https://www.exp-platform.com/Documents/2014%20experimentersRulesOfThumb.pdf)).
A *difference* between two groups of the same size needs far fewer: both averages are lopsided in the same way, and this cancels. In a
simulation of the shop, 1,000 visitors per group already give 2.5% on each side. With 9,000 and 1,000 visitors it does not cancel: 4.6% on
one side and 1.2% on the other.

**Careful.** *"With enough data, response times follow a bell curve."* No. Their *averages* do. Single response times keep their long tail,
however many you collect. So never use the bell curve to guess a p99: in an example of the estimation module, "mean plus 2.33 standard
deviations" gives 368 ms, and the real p99 is 952 ms.

**Your turn.** Requests take 100 ms on average with a standard deviation of 100 ms and a skewness of 2. You average 2,500 independent
requests. Are these enough for a bell curve? How often is that average above 104 ms? And how often is a *single* request above 104 ms?

<details><summary>Answer</summary>

The rule asks for $355 \cdot 2^2 = 1420$ values, so 2,500 are enough. The standard error is $100 / \sqrt{2500} = 2$ ms, so 104 ms is two
standard errors above the mean. A bell curve is that high in about 2.3% of all cases. For a single request we can't say: it does not follow
a bell curve, and the mean and the standard deviation alone don't tell us.

</details>

**Where it is used.**
[observability: comparing averages of lopsided metrics with ± 1.96](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[evals: the bell-curve interval agrees with resampling](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number) ·
[estimation: where it must not be used, the p99 of single calls](https://github.com/aman1117/system-design/blob/main/estimation/README.md#91-why-averages-lie)

---

## Guarantees without knowing the shape

**The question.** A Count-Min sketch counts the clicks of 100 million ads in a small table. Ads share counters, so an answer is never too
low, but clicks of other ads can make it too high: by 100 on average. You know nothing else. How often can an answer be too high by 300 or
more? In 1 of 100 answers, 1 of 10, or 1 of 3?

**Small example.** Ten answers are too high by 0, 0, 10, 20, 40, 50, 80, 120, 300 and 380. That is 1,000 together and 100 on average. Two of
them are 300 or more. Could it be four of ten? No: four such errors alone need at least $4 \cdot 300 = 1200$, and there are only 1,000 to
share. At most $1000 / 300 = 3.3$ fit, so at most three.

You have met this argument before. In the lesson on the [standard deviation](../expectation/README.md#standard-deviation) the *squared*
distances had a fixed budget. Here the errors themselves have one.

![Errors as a budget, and failures against the number of rows](images/budget.svg)

**What to look at:** on the left, the red blocks of 300: a fourth one does not fit into the budget. On the right, how a sketch turns a weak
guarantee into a strong one (explained below).

**In symbols.** Let $X$ be a quantity that is **never negative** and has an average above 0. Let $a$ be any number above 0. **Markov's
inequality** says:

```math
P\big(X \ge a \cdot \mathbb{E}[X]\big) \;\le\; \frac{1}{a}
```

"At most one in $a$ values can be $a$ times the average or more." In the example the average is 100 and $a = 3$: at most 1/3 of all answers.

**Why it is true.** Write $t = a \cdot \mathbb{E}[X]$ for the threshold (300 in the example).

1. Compare $X$ with a simpler quantity $Y$: let $Y = t$ if $X \ge t$, and $Y = 0$ otherwise.
2. $Y$ is never larger than $X$. If $X \ge t$, then $Y = t \le X$. Otherwise $Y = 0 \le X$, because $X$ is not negative.
3. So the averages are in the same order: $\mathbb{E}[Y] \le \mathbb{E}[X]$. And $Y$ is $t$ with probability $P(X \ge t)$, so
   $\mathbb{E}[Y] = t \cdot P(X \ge t)$.
4. Divide by $t$: $P(X \ge t) \le \mathbb{E}[X] / t = 1/a$.

**Chebyshev is Markov for squares.** Use the squared distance $(X - \mu)^2$ in place of $X$. It is never negative, and its average is
$\sigma^2$. "At least $k$ standard deviations away" is the same as "squared distance at least $k^2 \sigma^2$", that is $k^2$ times the
average. Markov's inequality gives $1/k^2$ at once. Remember this trick: *put something else into Markov's inequality, and you get a better
guarantee.* The next lesson does it with powers.

**From a weak promise to a strong one.** "One in three" is a weak promise. A Count-Min sketch makes it strong: it keeps $d$ independent
tables, called rows, and answers with the *smallest* of the $d$ counts. That answer is bad only if *all* rows are bad. Call an error bad if
it is $e = 2.718$ times the average or more. Then one row is bad with probability at most $1/e = 0.37$, and five rows are all bad with
probability at most $0.37^5 = 0.7$%.

A promise of this kind has two numbers. People call it an $(\varepsilon, \delta)$ **guarantee** ("epsilon, delta"):

```math
P\big(\hat f \ge f + \varepsilon N\big) \;\le\; \delta
```

Here $f$ is the true count, $\hat f$ the answer of the sketch, and $N$ the number of all events. "The answer is too high by a share
$\varepsilon$ of all events or more in at most a share $\delta$ of all cases." So $\varepsilon$ says *how wrong*, and $\delta$ says *how
often*. For $\varepsilon = 0.1$% and $\delta = 1$% a Count-Min sketch needs $e / \varepsilon = 2719$ counters per row and
$\ln(1/\delta) = 4.6$, so 5 rows. Why exactly these numbers:
[Count-Min and heavy hitters](../sketches/README.md#counting-frequencies-count-min-and-heavy-hitters).

**Careful.** Two wrong ideas:

- *"The average is 100, so at most half of the values can be 200 or more."* Only for quantities that are never negative. The values $-800$
  and 1,000, half and half, have the average 100, and half of them are ten times that.
- *"At most 37% are bad, so about 37% are bad."* A limit is not an estimate. It covers the worst possible shape (nine zeros and one value of
  1,000 reach the limit for $a = 10$ exactly). In the simulation of the picture, one row is bad in 4.5% of the cases.

**Your turn.** The average response time of an API is 200 ms, and that is all you know. At most what percentage of the requests can take 2
seconds or longer? A customer says: "A quarter of all requests take more than a second." Can that be true?

<details><summary>Answer</summary>

2,000 ms is 10 times the average, so at most $1/10 = 10$%. One second is 5 times the average, so at most 20% can take a second or longer. A
quarter of all requests is impossible. (His own requests may be slower than those of the others.)

</details>

**Where it is used.**
[probabilistic: why a Count-Min sketch is e/ε wide and ln(1/δ) deep](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch) ·
[probabilistic: the error you accept, for every sketch](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#1-why-approximate-the-memoryaccuracy-trade) ·
[caching: the four rows that decide what a cache admits](https://github.com/aman1117/system-design/blob/main/caching/README.md#6-eviction-ii-arc-w-tinylfu-s3-fifo-and-beladys-ceiling) ·
[papers: the original Count-Min guarantee](https://github.com/aman1117/system-design/blob/main/papers/README.md#probabilistic-structures)

---

## Exponentially small tails

**The question.** An A/B test splits one million users at random, half and half. You count 505,000 users in group A and 495,000 in group B.
The standard error is $0.5 / \sqrt{1{,}000{,}000} = 0.05$ points, and group A has half a point too much. That is 10 standard errors.
Chebyshev's inequality only promises that this happens in at most 1 of 100 tests. Is it luck?

**Small example.** Toss a coin 10 times. How rare are 9 or 10 heads? By counting: $10 + 1 = 11$ of the 1,024 lists, 1.1%. Chebyshev's limit
is $2.5 / 4^2 = 16$%: the variance of ten tosses is $10 \cdot \frac{1}{4} = 2.5$, and 9 heads are 4 above the average of 5. Here is a trick
that gives a better limit. Play a game: you start with 1 dollar, every head triples your money, every tail changes nothing.

- One toss multiplies your money by 3 or by 1, so by 2 on average. The tosses are independent, so after ten tosses you have $2^{10} = 1024$
  dollars on average.
- With 9 or more heads you have at least $3^9 = 19{,}683$ dollars.
- Markov's inequality for the *money*: this can happen in at most $1024 / 19{,}683 = 5.2$% of all games.

If every head multiplies your money by 9 instead of 3, the same steps give $5^{10} / 9^9 = 2.5$%.

Now toss 100 times and ask for 90 or more heads. The limit becomes $5^{100} / 9^{90}$. That is the old limit *to the power of 10*:
$0.025^{10} = 10^{-16}$. Chebyshev's limit only goes from 16% to 1.6%. This is what "exponentially small" means: every toss multiplies the
limit by the same factor below 1.

![Limits and true chances on a log scale](images/tails.svg)

**What to look at:** the vertical axes are log scales, so every tick is 100 or 1,000 times rarer than the one above. On the left Chebyshev's
limit becomes almost flat, but Hoeffding's limit (the formula below) and the true chance keep falling in a straight line: every 100
questions make them 7 to 10 times smaller. On the right, the same for larger and larger errors.

**In symbols.** Let $\bar X$ be the average of $n$ **independent** values that all lie **between 0 and 1**, and $\mu$ its expected value.
**Hoeffding's inequality** says:

```math
P\big(\lvert \bar X - \mu \rvert \ge t\big) \;\le\; 2\,e^{-2 n t^2}
```

"The chance that the average is off by $t$ or more is at most 2 times $e$ to the power of minus 2 $n$ $t$ squared." In the question
$n = 1{,}000{,}000$ and $t = 0.005$. So $2 n t^2 = 50$, and the limit is $2 e^{-50} = 4 \cdot 10^{-22}$. This is not luck. Something is
broken. (If the values lie between 0 and $c$, write $t / c$ in place of $t$.)

**Why it is true.** It is the money game for a fair coin, with the best possible factor. Write each toss as its distance from the mean,
$Y_i = +\frac{1}{2}$ or $-\frac{1}{2}$. The average is at least $t$ too high exactly when the sum of all $Y_i$ is at least $nt$. The numbers
in brackets are for 100 tosses and $t = 0.1$, that is 60 heads or more.

1. **The game.** Each toss multiplies your money by $e^{s Y_i}$, with a number $s > 0$ that we choose later (0.4). At the end you have $e$
   to the power of $s$ times the sum. So "the sum is at least $nt$" means the same as "you have at least $e^{s n t}$ dollars" ($e^4 = 55$).
2. **One toss** multiplies your money on average by $\frac{1}{2}(e^{s/2} + e^{-s/2})$. This is at most $e^{s^2/8}$ (1.0201 against 1.0202).
3. **All tosses.** They are independent, so the average factors multiply. On average you have at most $e^{n s^2/8}$ dollars at the end
   ($e^2 = 7.4$).
4. **Markov's inequality** for the money: the chance is at most $e^{n s^2/8} / e^{s n t} = e^{n(s^2/8 - s t)}$ ($7.4 / 55 = 0.135$).
5. **The best game.** The exponent $s^2/8 - st$ is smallest at $s = 4t$, and there it is $2t^2 - 4t^2 = -2t^2$. So the chance is at most
   $e^{-2 n t^2}$ ($e^{-2} = 0.135$; the true chance is 0.028). The same holds for "too low". Both together give the factor 2.

*Step 2 in detail.* The [series](../derivatives/README.md#small-changes-linear-approximation)
$e^x = 1 + x + \frac{x^2}{2!} + \frac{x^3}{3!} + \dots$ is all we need. In the average of $e^x$ and $e^{-x}$ the odd powers cancel, and
$1 + \frac{x^2}{2} + \frac{x^4}{24} + \frac{x^6}{720} + \dots$ remains. The other side is
$e^{x^2/2} = 1 + \frac{x^2}{2} + \frac{x^4}{8} + \frac{x^6}{48} + \dots$. Term by term the second line is at least as large: 24 is more than
8, 720 is more than 48, and so on, because $(2k)! \ge 2^k \cdot k!$. With $x = s/2$ this is step 2.

For other values between 0 and 1 only step 2 changes. The limit $e^{s^2/8}$ still holds. This is called Hoeffding's lemma. The idea behind
it: no quantity between 0 and 1 has a larger variance than the fair coin (1/4). That is only a hint and not a proof. We leave the proof out,
and the check program tests the lemma with many numbers.

**For counts: Chernoff's inequality.** Let a count be the sum of independent yes/no results, and $m$ its expected value. Then for
$0 < r \le 1$:

$$P(\text{count} \ge (1 + r) m) \le e^{-r^2 m / 3}$$

The proof is the same game with other numbers; we leave it out. The point is that only the *expected count* $m$ matters. Spread 1,000,000
keys over 100 servers with a hash function: $m = 10{,}000$ keys each. The chance that one server gets 10% more is at most
$e^{-33.3} = 3 \cdot 10^{-15}$, and for any of the 100 servers at most 100 times that ([union bound](../probability/README.md#not-or-and)).
With only 100 keys per server the limit is $e^{-0.33} = 72$% and promises nothing; the true chance is 17%. Hashing balances the load only
when every server gets many keys.

**Certainty is cheap, precision is expensive.** Solve $2 e^{-2 n t^2} = \delta$ for $n$, and you get $n = \ln(2/\delta) / (2 t^2)$ samples.
For a share with a margin of 3 points:

| Off by 3 points or more in at most | bell curve (approximation) | Hoeffding (guarantee) | Chebyshev (guarantee) |
|---|---|---|---|
| 5 of 100 cases | 1,068 | 2,050 | 5,556 |
| 1 of 1,000 | 3,008 | 4,223 | 277,778 |
| 1 of 1,000,000 | 6,647 | 8,061 | 277,777,778 |

Being wrong 1,000 times less often costs a few thousand more samples. Half the margin costs four times as many. Try your own numbers:
`./run averages_tails/sample_size --margin 1 --sure 99.9`. (Hoeffding's inequality knows nothing about the share. For a rare thing it asks
for far too many samples; then count events, as in the lesson on the standard error.)

**Careful.** *"Large deviations are always exponentially rare."* Only for averages and counts of many **independent** values with a **fixed
range**. A single response time can have a long tail that falls much more slowly. And if all clients retry at the same second, they are not
independent, and no formula of this lesson holds.

**Your turn.** An eval (a test for a model) has 2,000 independent questions, each scored between 0 and 1. What does Hoeffding's inequality
guarantee for an error of 5 points or more?

<details><summary>Answer</summary>

$2 n t^2 = 2 \cdot 2000 \cdot 0.05^2 = 10$. The chance is at most $2 e^{-10} = 0.00009$: less than 1 in 10,000 evals. This needs no bell
curve and no knowledge about the model.

</details>

**Where it is used.**
[feature flags: a split of 505,000 to 495,000 means a bug](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#65-experimentation-integration-and-flag-debt) ·
[observability: the check that blocks an A/B test with a wrong split](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[partitioning: how even a hash function is with 2,000 keys per node](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#3-partition-by-hash-and-the-mod-n-trap)

---

## Percentiles and tail latency

**The question.** Ten servers each report their p99, the time that 99% of their requests stay under. A dashboard shows the average of the
ten numbers: 487 ms. But the p99 of *all* requests together is 615 ms. What went wrong? And is the average at least always on the safe side?

**Small example.** Two servers with ten requests each, in milliseconds. We use the p90 to keep the lists short: sort the requests and take
the value that 90% of them do not exceed. That is the 9th of 10 values, and the 18th of 20. (The exact definition and other variants:
[Percentiles](../statistics/README.md#percentiles).)

| | Server A | Server B | All 20 requests | True p90 |
|---|---|---|---|---|
| Case 1 | ten times 10 | eight times 10, two times 100 | 18 times 10, two times 100 | **10** |
| Case 2 | ten times 10 | five times 10, five times 100 | 15 times 10, five times 100 | **100** |
| Reported p90, both cases | **10** | **100** | average of the reports: 55 | |

In both cases server A reports 10 and server B reports 100, and both servers have the same traffic. But the true p90 is 10 in one case and
100 in the other. The average of the reports is wrong both times, and no request ever took 55 ms.

**In symbols.** Let $F_i(x)$ be the share of the requests of server $i$ that take at most $x$ ms, and $w_i$ the share of all traffic that
goes to server $i$. For all requests together:

```math
F(x) = \sum_i w_i F_i(x) \qquad\qquad \text{p99} = \text{the smallest } x \text{ with } F(x) \ge 0.99
```

"First average the *shares* at a fixed time, weighted by traffic. Then read off the time." In case 1 for $x = 10$ this is
$F(10) = \frac{1}{2} \cdot 1 + \frac{1}{2} \cdot 0.8 = 0.9$, so the p90 is 10. The dashboard does it the other way round: it averages
*times* at a fixed share.

![Averaging shares is right, averaging times is wrong](images/wrong_way.svg)

**What to look at:** on the left, choose any time and look up and down: the black curve is the weighted average of the other two, close to
the blue one, because the blue server has 90% of the traffic. Along the dotted 90% line, the average of the two grey dots (the red cross)
has nothing to do with the black dot. On the right, the average of ten p99s does not notice how much traffic the slow server gets. It is too
high at the left end and much too low at the right end.

**Why it is true** that no formula can repair this. A formula would get the two reports, 10 and 100, and perhaps the traffic, 10 requests
each. The same input always gives the same output. But the right answers are 10 and 100. So every formula is wrong in at least one of the
two cases: the average, a weighted average, the maximum, all of them. The information is simply not in the reports.

**What you can still say:** the common p99 lies between the smallest and the largest p99 of the servers. Let $M$ be the largest one. On
*every* server at least 99% of the requests take at most $M$. So this holds for all requests together, and the common p99 is not above $M$.
Now take any time below the smallest p99. On every server less than 99% of the requests are that fast, so the common p99 is not that low.

**What works: add counts.** Every server counts its requests in the same buckets, for example "up to 10 ms", "up to 20 ms", "up to 50 ms".
Counts of the same bucket can be added, because every request is counted exactly once. Then read the p99 from the sum. This is the formula
above: $w_i F_i(x)$ is the number of requests of server $i$ that take at most $x$ ms, divided by the number of *all* requests.

![Two histograms are added bucket by bucket](images/merge.svg)

**What to look at:** the red bucket holds the p99. It is the 100 ms bucket on A, the 500 ms bucket on B, and the 200 ms bucket for both
together. No percentile was averaged.

The price is precision: you only know the bucket. If every bucket is 10% wider than the one before, the answer is within 5% of the truth.
150 such buckets reach from 0.1 ms to more than 2 minutes. [Quantile sketches](../sketches/README.md#quantile-sketches) work like this. The
same rule holds for time: for the p99 of an hour, add the counts of its 60 minutes; don't average 60 p99s.
`./run averages_tails/fleet_percentiles` shows all of this with random requests.

**Percentiles of steps don't add up either.** Ten requests visit service A and then service B. In each service nine of them need 10 ms and
one needs 100 ms. So both services have a p90 of 10 ms, and the sum of the p90s is 20 ms.

- If the *same* request is slow in both, the totals are nine times 20 and once 200. The p90 is 20 ms.
- If *different* requests are slow, the totals are eight times 20 and twice 110. The p90 is 110 ms.

Again the same reports, but two right answers. (Averages do add up: that is [linearity](../expectation/README.md#linearity-of-expectation).)
What does add up is the *share of late requests*. If a request takes longer than all budgets together, at least one service was over its own
budget. So if each of 4 services is late in at most 0.25% of its calls, then at most $4 \cdot 0.25 = 1$% of the requests are late in total.
To keep a p99 budget over 4 services, give each one its part of the time at its **p99.75**, not at its p99.

**Why the tail matters at all.** The slowest requests are called the **tail**, and their times the **tail latency**. A page waits for 100
servers. Each of them is slow in 1% of its calls, independently of the others. Then the page is slow in $1 - 0.99^{100} = 63$% of the cases
([The fastest, the slowest, the k-th](../distributions/README.md#the-fastest-the-slowest-the-k-th)). For failures instead of slow answers
people count **nines**: 99.9% is "three nines", 1 failure in 1,000. Amazon S3 is designed for a durability of 11 nines per year. For *one*
photo this is a chance of $10^{-11}$ to lose it within a year. Of ten million photos you lose $10^7 \cdot 10^{-11} = 0.0001$ per year on
average, that is one in 10,000 years. More in [Availability and nines](../reliability/README.md#availability-and-nines).

**Careful.** *"The average of the p99s may be inexact, but it is on the safe side."* No. In the question it says 487 ms, and the users get
615 ms. If the slow server gets very little traffic, it is too high instead.

**Your turn.** Two servers count their requests in three buckets. Which bucket holds the p90 of all requests? Which one holds it for A
alone, and for B alone?

| | up to 10 ms | 11 to 50 ms | 51 to 200 ms |
|---|---|---|---|
| Server A | 70 | 25 | 5 |
| Server B | 10 | 50 | 40 |

<details><summary>Answer</summary>

Add: 80, 75, 45, together 200 requests. The p90 is the 180th. The first two buckets hold $80 + 75 = 155$, so it is in the third bucket, 51
to 200 ms. For A alone it is the 90th of 100, in the second bucket ($70 + 25 = 95$). For B alone the 90th is in the third bucket
($10 + 50 = 60$ is not enough).

</details>

**Where it is used.**
[observability: 487 ms on the dashboard, 615 ms for the users](https://github.com/aman1117/system-design/blob/main/observability/README.md#4-percentiles-and-why-you-cannot-average-them) ·
[estimation: a 200 ms budget over four hops](https://github.com/aman1117/system-design/blob/main/estimation/README.md#15-practical-tips-debugging-and-common-interview-mistakes) ·
[vector search: the p99s of seven stages add up to 170 ms, and that is not a limit](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#10-observability-and-slos) ·
[serving: bucket counts of several servers can be summed](https://github.com/aman1117/ml/blob/main/serving/README.md#9-the-server-api-design-streaming-backpressure-timeouts) ·
[Instagram: 11 nines for a photo](https://github.com/aman1117/system-design/blob/main/interviews/27-instagram.md#1-clarify-the-problem)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "After good luck, bad luck is due." | A coin has no memory. | More data dilutes luck. Nothing pays it back. |
| "Twice the data, half the error." | $\sqrt{2} = 1.4$, not 2. | Half the error costs *four* times the data. |
| "A country with 1,000 times more people needs a larger poll." | The size of the population is not in the formula. | 1,000 random people give ± 3 points for a town and for a country. |
| "The error bar shows the spread of the data." | It describes the average, not the single values. | Standard error $= \sigma / \sqrt{n}$. |
| "200 tests without a failure: the failure rate is 0." | With 1.5% failures you would see the same in 5% of the cases. | At most about $3/n$. |
| "With enough data everything is a bell curve." | Only sums and averages are. | A p99 needs the real data. |
| "The limit says 10%, so 10% will happen." | A limit covers the worst case. | Measure, or use a formula that knows more. |
| "The p99 of a service is the average p99 of its servers." | The same p99s can belong to different totals. | Add histograms, then read the p99. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* The average of 900 response times is 210 ms. One response time has a standard deviation of 60 ms. The
standard error is $60 / \sqrt{900} = 60 / 30 =$ … ms.

<details><summary>Answer</summary>

2 ms. So the true average is very probably between 206 and 214 ms (two standard errors to each side).

</details>

**2.** *(Finish the last two steps.)* A model answers 80% of 400 questions right. $p(1-p) = 0.8 \cdot 0.2 = 0.16$. Divided by $n$ this is
$0.16 / 400 = 0.0004$. The standard error is … points, and the 95% interval is 80 ± … points.

<details><summary>Answer</summary>

$\sqrt{0.0004} = 0.02$, so 2 points. Two standard errors: 80 ± 4 points.

</details>

**3.** Two servers handle 100 requests each. Their counts for "up to 20 ms", "21 to 100 ms" and "101 to 500 ms" are 95, 4, 1 for server A
and 60, 30, 10 for server B. In which bucket is the p95 of all 200 requests?

<details><summary>Answer</summary>

Add: 155, 34, 11. The p95 is request number $0.95 \cdot 200 = 190$ in the sorted list. The first two buckets hold 189. So it is in the third
bucket, 101 to 500 ms, by one single request. (A alone has its p95 in the first bucket, B alone in the third.)

</details>

**4.** One million requests are sent to two data centres at random, half and half. You count 500,700 and 499,300. Is the random choice
broken?

<details><summary>Answer</summary>

The count has a standard error of $\sqrt{1{,}000{,}000 \cdot 0.5 \cdot 0.5} = 500$ requests. 700 too many are 1.4 standard errors: ordinary
noise. (5,000 too many would be 10 standard errors, and that is a bug.)

</details>

**5.** Uploads have an average size of 3 MB. An upload of 60 MB or more does not fit into the buffer. You know nothing else. At most what
percentage of the uploads don't fit?

<details><summary>Answer</summary>

60 MB is 20 times the average, and sizes are never negative. Markov's inequality: at most $1/20 = 5$%.

</details>

**6.** *(Uses the module on probability.)* A test suite has 50 checks. Each one compares a simulation with a formula and allows two standard
errors. The code is correct. How likely is it that all 50 checks pass? And with four standard errors?

<details><summary>Answer</summary>

One check passes with probability 0.954. All 50 pass with probability $0.954^{50} \approx 0.1$
([At least one](../probability/README.md#at-least-one)): nine times out of ten the suite fails although nothing is wrong. With four standard
errors one check fails with probability 0.00006, and at least one of 50 with probability 0.3%.

</details>

**7.** A batch job runs 10,000 independent tasks, one after the other. A task takes 2 s on average with a standard deviation of 6 s, a
lopsided shape with a skewness of 5. How long does the batch take, and how often does it take longer than 21,200 s?

<details><summary>Answer</summary>

Mean: 20,000 s. Standard deviation of the sum: $\sqrt{10{,}000} \cdot 6 = 600$ s. 21,200 s is two standard deviations above the mean. The
rule for a skewness of 5 asks for $355 \cdot 25 = 8875$ values. So a sum of 10,000 is close to a bell curve, and this happens in about 2.3%
of the runs.

</details>

**8.** *(Uses the module on averages and spread.)* Server A has an average latency of 52 ms with a standard error of 1.5 ms. Server B has 48
ms with a standard error of 2 ms. Is B really faster?

<details><summary>Answer</summary>

The difference is 4 ms. Variances of independent quantities add, also for a difference. So the standard error of the difference is
$\sqrt{1.5^2 + 2^2} = \sqrt{6.25} = 2.5$ ms, and the gap is 1.6 standard errors. Luck alone does that too often. Measure longer. More about
this: [Comparing two groups](../inference/README.md#comparing-two-groups).

</details>

**9.** *(Uses the module on logarithms.)* A share may be off by 2 points or more in at most 1 of 100 cases, guaranteed, and you know nothing
about the share. How many samples does Hoeffding's inequality ask for?

<details><summary>Answer</summary>

$2 e^{-2 n t^2} = 0.01$ means $2 n t^2 = \ln 200 = 5.298$. With $t = 0.02$: $n = 5.298 / (2 \cdot 0.0004) = 6623$ samples.

</details>

**10.** A request visits five services, one after the other. In total it should take at most 250 ms for 99% of the requests. You give each
service 50 ms. Which percentile must each service keep at 50 ms, so that the promise holds in every case?

<details><summary>Answer</summary>

If the total is above 250 ms, at least one service took more than 50 ms. Allow each of the five $1 / 5 = 0.2$% late calls: together at most
1%. So each service must keep its p99.8 at 50 ms or below. Its p99 is not enough.

</details>

**11.** *(Explain it.)* A colleague doubled the number of test questions and is surprised that the error bar is almost as long as before.
Explain it in three sentences.

<details><summary>One possible answer</summary>

Errors of single questions partly cancel, so the error of the *sum* grows with the square root of the number of questions. The average
divides this error by the number of questions itself, so the error bar shrinks like one over the square root. Twice the questions make it
only 1.4 times shorter; for half the length you need four times the questions.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. A new model scores 73% on 500 questions, the old one 71%. Is it better?</summary>

You can't tell from this. Each score has a standard error of $\sqrt{0.72 \cdot 0.28 / 500} = 0.02$, that is 2 points, and the difference of
two independent scores $\sqrt{2}$ times that, 2.8 points. A gap of 2 points is less than one standard error. Use more questions, or compare
the models question by question on the same questions, which removes much of the noise
([pairs](../inference/README.md#less-noise-pairs-strata-and-control-variates)).

</details>

<details><summary>2. How many requests do you need to measure an error rate of about 2% to within ± 0.2 points?</summary>

Two standard errors should be 0.2 points, so one is 0.1 points or 0.001. Then $n = 0.02 \cdot 0.98 / 0.001^2 = 19{,}600$ requests. A second
way to check it: this gives about 390 errors, their relative error is $1/\sqrt{390} = 5$%, and 5% of 2% is 0.1 points.

</details>

<details><summary>3. What is the difference between a standard deviation and a standard error?</summary>

The standard deviation says how far single values are from the mean. It is a property of the system, and more data does not change it. The
standard error says how far an average of $n$ values is from the true mean. It is $\sigma / \sqrt{n}$ and shrinks with more data.

</details>

<details><summary>4. What does the central limit theorem say, and when does it mislead you?</summary>

The average of many independent values with a finite variance follows a bell curve, whatever the shape of the values. It misleads you in
four situations. The values depend on each other. There are too few of them for a lopsided shape. You look very far out in the tail. Or you
use it for single values: the p99 of latencies does not come from a bell curve.

</details>

<details><summary>5. You only know that the average latency is 50 ms. What can you promise about slow requests?</summary>

Latencies are never negative, so Markov's inequality holds: at most 1 in $a$ requests takes $a$ times the average or longer. At most 10%
take 500 ms or more, at most 1% take 5 s or more. With the standard deviation you could use Chebyshev's $1/k^2$. Both are limits, not
estimates.

</details>

<details><summary>6. An A/B test with a 50/50 split shows 505,000 and 495,000 users. What do you do?</summary>

Stop and look for a bug. The standard error of the count is 500 users, so this is 10 standard errors off, and Hoeffding's inequality gives a
chance of at most $4 \cdot 10^{-22}$. Typical reasons: one version crashes before the user is counted, or a filter for bots treats the two
groups differently. No result of this test can be trusted.

</details>

<details><summary>7. Why can't you average the p99s of ten servers? What do you do instead?</summary>

A p99 is the value at one position of one sorted list. Different lists can report the same p99s and still have a different p99 together, so
the average can be too high or too low. All you know is that the common p99 lies between the smallest and the largest. Counts do add up:
collect histograms with the same buckets, or mergeable sketches, add them, and read the p99 from the sum.

</details>

<details><summary>8. Your request has a p99 budget of 200 ms and passes through four services. Can each one get a p99 of 50 ms?</summary>

No. If the slow calls hit different requests, up to 4% of the requests meet a slow service. Give each service 50 ms at its p99.75: then at
most $4 \cdot 0.25 = 1$% of the requests are over the total budget, whether the services are independent or not. And measure the p99 of the
whole request directly.

</details>

## Resources

- [Adding Error Bars to Evals](https://arxiv.org/abs/2411.00640) (Evan Miller, 2024): standard errors for scores of language models, also
  for questions that come in groups.
- [5 key things to know about the margin of error in election polls](https://www.pewresearch.org/short-reads/2016/09/08/understanding-the-margin-of-error-in-election-polls/)
  (Pew Research Center): the same ± 3 points, explained for everybody.
- [But what is the Central Limit Theorem?](https://www.youtube.com/watch?v=zeJD6dqJ5lo) (3Blue1Brown): sums of random things turn into a
  bell curve, as an animation.
- [Histograms and summaries](https://prometheus.io/docs/practices/histograms/) (Prometheus documentation): how a monitoring system adds
  histograms, and why it cannot add percentiles.
- Next in this repo: [Random numbers and simulation](../randomness/README.md), then [Describing data](../statistics/README.md).
