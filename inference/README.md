# Deciding from data

Version B scored higher than version A. Is it better, or was it lucky? Every A/B test, every model evaluation and every canary release ends with this
question. Data always contain luck, so you can never be certain. But you can calculate how often luck alone would fool you. And you can decide
*before* you start how much data you need.

**After this module** you can test whether a difference is more than luck, say how many users, requests or questions a test needs, and name the traps
that turn a useless change into a "significant" success: too many looks, too many metrics, wrong error bars, and groups that were different from the
start.

**Before you start:** you need [the standard error](../averages_tails/README.md#the-standard-error), the
[bell curve](../distributions/README.md#the-normal-distribution) and the rule that variances add up
([Adding random quantities](../expectation/README.md#adding-random-quantities)). Quick test: 400 people see a page, and 20% of them buy something. If
"the standard error of this share is 2 points" makes sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Tests and p-values](#tests-and-p-values) | Three of three runs got better. Is that a proof? |
| [Errors, power and sample size](#errors-power-and-sample-size) | How many visitors do I need to notice an improvement of 1%? |
| [Comparing two groups](#comparing-two-groups) | 3.8% bad answers against 0.3%: roll back, or wait? |
| [Less noise: pairs, strata and control variates](#less-noise-pairs-strata-and-control-variates) | Can last month's data make today's test more precise? |
| [Chi-square: do the counts fit?](#chi-square-do-the-counts-fit) | 1,000,000 users against 990,000: is that still an equal split? |
| [Many tests at once](#many-tests-at-once) | One of 20 new prompts is "significantly better". Is it? |
| [Peeking](#peeking) | Why may I not stop a test when it looks good? |
| [Cause or coincidence](#cause-or-coincidence) | People with the new feature order more. Because of the feature? |
| [Updating beliefs with data](#updating-beliefs-with-data) | Are 5.0 stars from 3 reviews better than 4.6 stars from 500? |

At the end, [one table](#which-test-one-table) says which test fits which data.

| File | What it shows |
|---|---|
| `ab_test_visual.cpp` | **Step by step in your terminal:** one A/B test, from two numbers to a decision. Press Enter for each step. |
| `peeking.cpp` | Look at a test again and again, and see what happens. Then see what honest rules cost. |
| `many_metrics.cpp` | A scorecard with 20 metrics: which rule finds the real effects, and which one is fooled? |
| `same_questions.cpp` | Two models answer the same questions. Compare the two scores, or compare question by question? |
| `decide.hpp`, `worlds.hpp` | All tests of this page as small functions, and worlds in which we know the truth. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module inference`). |
| `inference_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first three lessons in this order, because all others need them. Run `./run inference/ab_test_visual` after the first lesson
and once more after [Peeking](#peeking). Do the [mixed practice](#mixed-practice) on another day.

---

## Tests and p-values

**The question.** The `llama` module of the ml repo gave a small GPT a new kind of position signal (RoPE) and trained both versions with three
different seeds. The new version was better for every seed. Three out of three! Suppose the change did nothing at all. How often would you still get
such a clean result: once in 100 tries, once in 20, or once in 4?

**Small example.** If the change does nothing, only luck decides which run of a pair is better. That is the toss of a coin: better (B) or worse (W).
Here are all results of three tosses. They are equally likely:

BBB, BBW, BWB, BWW, WBB, WBW, WWB, WWW

In two of the eight, all seeds agree: BBB and WWW. (WWW counts too. Three times *worse* would have surprised you just as much.) So a change that does
nothing looks this clean in 2/8 = 25% of all cases. Three seeds prove nothing.

Now take ten seeds, and the new version is better for nine of them. There are $2^{10}$ = 1,024 results. One of them has ten B, and ten have nine B
(one for each seed that can be the exception). On the other side it is the same. Together 2 · (1 + 10) = 22 results, and 22/1,024 = 2.1%. Now luck is
a poor explanation.

![All results of ten coin tosses, and the p-values of 10,000 tests](images/null_world.svg)

**What to look at:** left, all 1,024 results of a change that does nothing. Red marks "9 of 10" and everything that is even more extreme. The right
side is explained below, under "Why it is true".

**In symbols.** First the words:

- The **null hypothesis** $H_0$ ("H zero") says: nothing happened, the change does nothing.
- A **statistic** $T$ measures how far a result is from "nothing". Here it is the number of B minus the number of W. We saw $t = 9 - 1 = 8$.
- The **significance level** $\alpha$ ("alpha") is a limit that you choose *before* you look, usually 5%.

```math
p = P\big(\,|T| \ge |t| \ \text{ if } H_0 \text{ is true}\,\big)
```

"The **p-value** is how often a world in which nothing happened gives a result at least as extreme as ours." The bars mean that both directions count:
the test is **two-sided**. If $p \le \alpha$, people call the result **significant**. The whole procedure is called a **hypothesis test**.

**Two ways to get this number.**

1. *Build the world in which nothing happened.* If the change does nothing, every measured difference could just as well have had the other sign. So
   flip the signs in all possible ways and count. Example: five seeds improve by 3, 2, 4, −1 and 2 points, together 10. The largest possible sum is 12
   (all plus), and flipping a number $x$ lowers it by $2x$. So only two patterns reach 10: all plus, and a minus at the 1. With the other side that
   makes 4 of $2^5 = 32$ patterns, p = 12.5%. This is the **sign-flip test**, a kind of **permutation test**. For many values a program tries 10,000
   random patterns.
2. *Use the bell curve.* An average of many values follows a bell curve. So count how many standard errors the result is away from 0. This number is
   called $z$. The p-value is the area of the bell curve that is at least as far out, on both sides: $p = 2(1 - \Phi(z))$ for a positive $z$, where
   $\Phi$ ("phi") is the area below $z$.

| $z$ or $-z$ | 1 | 1.64 | 1.96 | 2.58 | 3.29 |
|---|---|---|---|---|---|
| p-value | 32% | 10% | 5% | 1% | 0.1% |

The value at which $p$ reaches the level $\alpha$ is called the **critical value**. For 5% it is 1.96.

**Why it is true** that this protects you: *of all changes that do nothing, at most 5% get a p-value of 5% or less.*

1. Take all equally likely results of a world in which nothing happened, for example the 1,024 rows of ten tosses. Sort them, the most extreme first.
2. The p-value of a result says how many results are at least as extreme, divided by the length of the list. So it is the *place* of the result in
   this list. (Results that are equally extreme all get the last of their places.)
3. Therefore only results in the first 5% of the list have a p-value of 5% or less.
4. If nothing happened, every place is equally likely. So you land in the first 5% in at most 5% of all cases.

The same steps work for every limit $u$: without an effect, a p-value of at most $u$ comes with probability $u$. (It is less if there are ties. With
ten tosses only 2.1% of all results have a p-value below 5%, because 8 of 10 already has 11%.) So without an effect and without ties, p-values are
**spread evenly** from 0 to 1, and 0.03 is as likely as 0.93. The right side of the picture shows it. Use this to test your own tools: give both groups
the *same* version again and again. About 5% of these **A/A tests** must be "significant". If it is 20%, your calculation is wrong.

**Careful.** *"p = 3%, so the probability that the change does nothing is 3%."* No. The p-value is calculated *inside* a world in which the change
does nothing, so it cannot say how probable this world is. Take a coin from your pocket and toss six heads in a row: p = 3.1%. Are you now 97% sure
that the coin is fake? No, because fake coins are very rare. What you knew before counts too. That is
[Bayes' rule](../probability/README.md#bayes-rule-with-counts).

**Your turn.** A new cache rule was faster in 6 of 6 paired benchmark runs. What is the two-sided p-value? And what is the smallest p-value that five
runs can give?

<details><summary>Answer</summary>

Two of the $2^6 = 64$ results are this clean: 2/64 = 3.1%. Five runs can't get below 2/32 = 6.3%. Whatever you measure, five pairs are never
"significant" in this test. You need at least six.

</details>

**Where it is used.**
[llama: three seeds and a column of p-values](https://github.com/aman1117/ml/blob/main/llama/README.md#8-training-results-and-the-ablation-honest) ·
[evals: flipping signs to compare two models](https://github.com/aman1117/ml/blob/main/evals/README.md#7-comparing-two-models-paired-tests-and-how-many-examples-you-need) ·
[observability: the p-value of an A/B test](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[experimentation platform: 3% to 7% of all A/A tests must be "significant"](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#10-observability-and-slos)

---

## Errors, power and sample size

**The question.** 5.00% of the visitors of your shop buy something. A new checkout would make it 5.05%. That is 1% more orders, and worth a lot of
money. How many visitors must see each version until a test finds this reliably: 10,000, 100,000 or 3 million?

**Small example.** First with easier numbers. Single runs of a program vary by σ = 5 ms. You hope that your change saves δ = 2 ms ("delta"). You run
each version $n$ times and compare the two averages. Try $n = 50$:

1. One average has the variance 5²/50 = 0.5. The difference of two independent averages has 0.5 + 0.5 = 1. So its standard error (SE) is 1 ms.
2. "Significant" means more than 1.96 SE away from 0. Here that is 1.96 ms.
3. If the change really saves 2 ms, the measured difference is 2 ms on average, sometimes more, sometimes less. It passes 1.96 ms in only 52% of all
   tests. In almost every second test you miss a real improvement.

Now ask for more. 80% of a bell curve lies above the point that is 0.84 SE below its middle. So if you want to find the effect in 80% of all tests,
the 2 ms must lie 0.84 SE *beyond* the limit: 1.96 + 0.84 = 2.8 SE. Then one SE is 2/2.8 = 0.714 ms, and its square is 0.51. The variance of the
difference is 50/n, so $n = 50/0.51 = 98$ runs per version.

![Two bell curves with the limit between them, and power against the number of runs](images/power.svg)

**What to look at:** left, the two worlds. The distance between the two hilltops is 1.96 SE plus 0.84 SE. Right, the curve for half the effect is the
same curve again, but it needs four times as many runs.

**In symbols.** A test can be wrong in two ways:

| | the test says "no effect" | the test says "effect" |
|---|---|---|
| **the change does nothing** | right | **false alarm** (false positive, type I error), probability $\alpha$: here 5% |
| **the change has the effect δ** | **miss** (false negative, type II error), probability $\beta$: here 20% | found, probability $1 - \beta$: here 80%. This is the **power**. |

```math
n = \frac{2\,(z_{1-\alpha/2} + z_{1-\beta})^2\,\sigma^2}{\delta^2} = \frac{2\,(1.96 + 0.84)^2\,\sigma^2}{\delta^2} \approx \frac{16\,\sigma^2}{\delta^2} \quad \text{per group}
```

"Sixteen times the variance of one value, divided by the square of the effect." $z_{0.975} = 1.96$ is the point that 97.5% of a bell curve stay below,
and $z_{0.8} = 0.84$ is the point for 80%. The exact factor is 15.7. The effect δ is the smallest one that you don't want to miss, the **minimum
detectable effect** (MDE).

Back to the checkout. A visitor buys (1) or doesn't (0). The variance of such a value is $p(1-p)$ = 0.05 · 0.95 = 0.0475, and δ = 0.0005. So 15.7 ·
0.0475/0.0005² gives **3.0 million** visitors per group.

**Why it is true.** Four steps:

1. Variances of independent quantities add up, also for a difference. So the difference of the two averages has the variance $2\sigma^2/n$.
2. Only 5% false alarms: the limit must be 1.96 SE away from 0 (2.5% of the bell curve on each side).
3. Find the effect in 80% of all tests: the truth must lie 0.84 SE beyond the limit. Together $\delta = 2.8$ SE.
4. Square this: $\delta^2 = 2.8^2 \cdot 2\sigma^2/n$. Solve for $n$.

Look at the squares. **Half the effect needs four times the data**, a tenth of the effect 100 times. Only the ratio δ/σ counts, the effect measured in
standard deviations. It is called the **effect size**. Here it is 2/5 = 0.4. So half the noise helps as much as twice the effect, and
[less noise](#less-noise-pairs-strata-and-control-variates) is worth a lesson.

**Other questions, the same idea.** If only one side is uncertain, the 2 disappears, and half of the factor 15.7 is left, 7.85:

| You want to … | $n$ | Example |
|---|---|---|
| know a share to ± m, 95% sure | $1.96^2 \cdot p(1-p)/m^2$ | 70% right answers, ± 2 points: 2,017 questions |
| compare one group with a known share ($p$ = its own share) | $7.85 \cdot p(1-p)/\delta^2$ | a canary with $p$ = 0.2% errors instead of 0.1%: 15,700 requests |
| compare two versions on the *same* questions | $7.85 \cdot \sigma_d^2/\delta^2$ | see below |

In the last row only the spread $\sigma_d$ of the *differences* counts ([next lesson](#comparing-two-groups)). For right and wrong answers,
$\sigma_d^2$ is about the share of questions on which the two versions disagree. If they disagree on 10% of the questions, a gain of 10 points needs
about 80 questions, a gain of 3 points about 870. If they disagree on 20%, double these numbers.

**Careful.** *"The test found nothing, so the change does nothing."* No. With 50 runs, a real gain of 2 ms stays hidden in every second test. Say what
the test could have found: "we would have noticed 2.8 ms or more". If you want to show that B is *not worse* than A, use a **non-inferiority test**.
Choose a margin first, for example 2 points. Then the whole 95% interval of the difference must lie above −2. An interval from −4.6 to +3.7 points
contains 0, but it does not show that B is as good as A.

**How many of your wins are false?** Count ideas. Of 1,000 ideas, 100 work. A power of 80% finds 80 of them. The other 900 give 900 · 5% = 45 false
alarms. So 45 of 125 "significant" results are false. That is 36%, although each of them has p < 5%. With small tests (power 30%) it is 45 of 75, or
60%. If more ideas work, it gets better: at Microsoft [about one third](https://exp-platform.com/Documents/ExP_DMCaseStudies.pdf) of the tested ideas
improved the metric they were made for.

**The same two errors in systems.** Everything that raises an alarm has them:

| The alarm | False alarm | Miss |
|---|---|---|
| Bloom filter says "seen before" | at 1%, one in 100 new URLs is skipped | never happens |
| database (SSI) aborts a transaction | in 31 of 250 test runs the result was right without the extra abort | never happens |
| failure detector says "dead" | a live server in a long pause | a crash, until the detector has waited long enough |
| approximate rate limiter says "too many" | 1.6% of the requests | 2.5% of the requests |
| classifier says "forbidden post" | at 1%, 10,000 of a million good posts | the forbidden posts it lets through |

With the same data, a stricter limit gives fewer false alarms and more misses. Only more data, or less noise, makes both smaller.

**Your turn.** 98 runs per version find a gain of 2 ms. How many runs find 1 ms? You also remove the noise of other programs, and σ falls from 5 to
2.5 ms. How many runs find 2 ms now?

<details><summary>Answer</summary>

Half the effect: four times the runs, 392. Half the noise: a quarter of the runs, 98/4 = 24.5, so 25. (For so few runs the bell curve is a little too
optimistic. Take a few more.)

</details>

**Where it is used.**
[experimentation platform: 3 million users per group](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#2-back-of-the-envelope-estimates) ·
[evals: how many questions for a gain of 5 points?](https://github.com/aman1117/ml/blob/main/evals/README.md#how-many-examples) ·
[feature flags: how long must 1% of the traffic run?](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#64-change-safety-validation-approvals-staged-rollouts-and-kill-switches) ·
[reliability: a canary of 10 or of 100 minutes](https://github.com/aman1117/system-design/blob/main/reliability/README.md#13-deployment-safety-most-outages-are-changes) ·
[content moderation: 800,000 labels for a rare thing](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#65-measuring-prevalence-by-sampling)

---

## Comparing two groups

**The question.** A new, smaller language model answers a part of the traffic. After a few seconds the log says: 7 of its 186 answers are broken
(3.8%). The old model has 2 broken answers of 623 (0.3%). 186 answers are not many. Do you roll back now, or do you wait for more data?

**Small example.** Take rounder numbers. 200 visitors see page A, and 30 of them buy (15%). 200 others see page B, and 50 buy (25%). The difference is
10 points. Is it luck?

1. If nothing changed, all 400 visitors are alike. So put them together: 80 of 400 buy, 20%.
2. One yes/no answer has the variance 0.2 · 0.8 = 0.16. The share of a group of 200 has the variance 0.16/200 = 0.0008.
3. For the difference of two independent shares, the variances add up: 0.0016. The standard error is 0.04, or 4 points.
4. 10 points are z = 10/4 = 2.5 standard errors. The bell curve says p = 1.2%.

The same four steps for the new model give z = 3.9 and p = 0.009%. Roll back.

**In symbols.** For shares (left) and for averages (right):

```math
z = \frac{\hat p_B - \hat p_A}{\sqrt{\hat p\,(1 - \hat p)\left(\frac{1}{n_A} + \frac{1}{n_B}\right)}} \qquad\qquad z = \frac{\bar x_B - \bar x_A}{\sqrt{\frac{s_A^2}{n_A} + \frac{s_B^2}{n_B}}}
```

"The difference divided by its standard error." $\hat p_A$ = 0.15 and $\hat p_B$ = 0.25 ("p hat") are the two measured shares, $\hat p$ = 0.2 is the
share of both groups together, and $n_A = n_B$ = 200 are the sizes of the groups. For averages, $\bar x$ ("x bar") is the average of a group, and each
group keeps its own variance $s^2$ (this is **Welch's** version).

- *Few values.* With 10 values the variance itself is only a guess, so the limit must be higher than 1.96. For $n$ pairs it is 4.30 ($n = 3$), 2.78
  (5), 2.26 (10) or 2.05 (30). A test with these limits is called a **t-test**. Example: the three seeds of the first lesson improved the loss by
  0.029, 0.060 and 0.116. The average is 2.7 standard errors away from 0. That is less than 4.30, so this test is not convinced either (p is about
  11.5%).
- *Rare events.* If you expect fewer than about 5 events in a group, the bell curve is too rough. The new model is such a case: only 9 answers are
  broken altogether. Then count exactly. 186 of all 809 answers, or 23%, came from the new model. If both models were equally good, each broken answer
  would come from it with probability 23%, and 7 or more of 9 would happen in 0.08% of all cases. (There is nothing to add for the other side: even 0
  of 9 is not surprising, it happens in 10% of all cases.) That is nine times as much as 0.009%, but the decision is the same.

**Why it is true.** The groups contain different people, so they are independent, and variances of independent quantities add up. The minus sign
changes nothing, because it is squared. Any quantity divided by its standard deviation is a [z-score](../expectation/README.md#standardising), and
shares and averages of many values follow a bell curve ([central limit theorem](../averages_tails/README.md#the-central-limit-theorem)). We used the
common 20% for both groups, because a p-value is calculated in a world in which nothing happened. For an error bar around the 10 points, use the own
variance of each group: 10 ± 7.8 points.

**Pairs: the same questions for both.** Two models answer the same 50 questions. A gets 31 right, B gets 39. The formula says z = 1.75 and p = 8%, not
significant. But the formula is for two *independent* groups, and here every question was asked twice. So look at the questions one by one:

![Fifty questions sorted by who got them right, and how often each method notices the better model](images/pairs.svg)

**What to look at:** left, on 40 questions both models are right or both are wrong. These questions can't tell you who is better. Right, the same
simulated data, analysed in two ways. Question by question, 500 questions are enough for 80% power. With two scores you need almost twice as many.

On the other ten questions only one model is right: nine times B, once A. If both models were equally good, each of these questions would be the toss
of a coin. You did this calculation in the first lesson: 9 of 10, or even more extreme, has p = 2.1%. This is **McNemar's test**. For more than about
20 such questions there is a short way. A sum of $m$ tosses with +1 or −1 has the standard deviation $\sqrt{m}$, so $z = (b - a)/\sqrt{m}$, where $b$
and $a$ count the questions that only B or only A got right, and $m = a + b$.

If the scores are not just right or wrong, take one difference $d_i$ per question and test their average: $z = \bar d/(s_d/\sqrt{n})$, where $s_d$ is
the standard deviation of the differences. Or flip their signs, as in the first lesson.

**What is one independent value?** All these formulas count independent values. The page views of one user are not independent, because every user has
habits. Neither are ten questions about the same text, or two neighbouring hours. Example: 4 users, 24 page views, 6 clicks. The click rate is 25%.
How sure is it?

![The page views of four users, and two error bars for the click rate](images/clusters.svg)

**What to look at:** user 4 likes to click. These ten views are not ten opinions. They are one user.

- *Wrong:* 24 independent views. The standard error is $\sqrt{0.25 \cdot 0.75/24}$ = 8.8 points.
- *Right:* 4 independent users. How many clicks does each user have above or below 25% of the views? −0.5, −0.5, −1.5 and +2.5. The squares add up to
  9. The standard error is $\sqrt{9}/24$ = 12.5 points.

```math
\text{SE} = \frac{1}{N} \sqrt{\sum_{\text{users } u} \Big( \sum_{i \text{ in } u} (x_i - \bar x) \Big)^2}
```

"First add up the distances inside each user. Then square." $N$ = 24 is the number of views, and $x_i$ is 1 for a click and 0 otherwise. Why in this
order? The error of the average is the sum of all distances, divided by $N$. The totals of different users are independent, so *their* variances add
up, and the square of a total is our guess for its variance. (With four users this guess is rough. Real tests have thousands.) Inside one user the
distances push in the same direction, and squaring them one by one would lose the products: $(a + b)^2 = a^2 + b^2 + 2ab$.

This is the **cluster-robust standard error**. The **delta method** finds the same formula in another way: for small errors, a ratio such as
clicks/views changes almost like a [straight line](../derivatives/README.md#small-changes-linear-approximation) in both numbers. It matters: in the
observability module, tests of two *equal* versions were "significant" in 20.8% of all cases with the wrong error bar, instead of 5%.

**Careful.** *"Then we just collect more page views."* If the same four users view ten times as many pages, you know these four people better. You
still know only four people. The unit that chance assigned to a group is the unit that counts.

**Your turn.** Two prompts answered the same 300 questions. On 25 of them only one prompt was right: 20 times B, 5 times A. Is B better, and by how
many points?

<details><summary>Answer</summary>

The sum of 25 coin tosses has the standard deviation √25 = 5, so z = (20 − 5)/5 = 3 and p is about 0.3% (exactly 0.4%). Yes, B is better. The gain is
15/300 = 5 points.

</details>

**Where it is used.**
[evals: McNemar's test for two models](https://github.com/aman1117/ml/blob/main/evals/README.md#7-comparing-two-models-paired-tests-and-how-many-examples-you-need) ·
[evals: questions that come in groups](https://github.com/aman1117/ml/blob/main/evals/README.md#clustered-standard-errors) ·
[serving: is the new model really worse?](https://github.com/aman1117/ml/blob/main/serving/README.md#13-failure-modes-in-production-the-taxonomy) ·
[observability: clicks per page view when users are assigned](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[LLM gateway: 1,500 test runs that are not independent](https://github.com/aman1117/system-design/blob/main/interviews/39-llm-gateway.md#7-scaling-and-evolution)

---

## Less noise: pairs, strata and control variates

**The question.** Your test needs 3 million visitors per group, and you have only half of them. A colleague says: "Add last month's orders of the same
visitors to the calculation. Then half is enough." But last month nobody had seen the new version! How can old data make a *new* test more precise?

**Small example.** The orders of four users, last month ($X$) and this month ($Y$):

| User | $X$ | $Y$ | $Y - X$ | $Y - 0.9 \cdot (X - 4)$ |
|---|---|---|---|---|
| 1 | 1 | 2 | 1 | 4.7 |
| 2 | 3 | 3 | 0 | 3.9 |
| 3 | 5 | 6 | 1 | 5.1 |
| 4 | 7 | 7 | 0 | 4.3 |
| **average** | 4 | **4.5** | 0.5 | **4.5** |
| **variance** | 5 | **4.25** | 0.25 | **0.20** |

The orders of this month are spread widely: their variance is 4.25. But most of this is not luck. Users who ordered a lot last month order a lot
again. Subtract what you knew before, and the variance falls to 0.25. Subtract only 0.9 times the distance from last month's average, and it falls to
0.20, while the average stays at 4.5. The number of users you need is proportional to the variance. So here you would need 21 times fewer users. Real
users are less predictable: at Bing the method [halved the number of users](https://exp-platform.com/cuped/).

**In symbols.**

```math
Y_{\text{new}} = Y - \theta\,(X - \bar X) \qquad\quad \theta = \frac{\mathrm{Cov}(X, Y)}{\mathrm{Var}(X)} \qquad\quad \mathrm{Var}(Y_{\text{new}}) = (1 - \rho^2)\,\mathrm{Var}(Y)
```

"Subtract what last month predicts. The share $1 - \rho^2$ of the variance is left." Here $\theta$ ("theta") is 4.5/5 = 0.9. The letter $\rho$ ("rho")
is the [correlation](../expectation/README.md#covariance-and-correlation) of $X$ and $Y$. Here $\rho^2$ = 0.953, and 0.047 · 4.25 = 0.20. $X$ is
called a **control variate**. In A/B tests the method is called **CUPED**. With $\rho$ = 0.7 it leaves 51% of the variance, and 1.5 million visitors
do the work of 3 million.

![This month's orders against last month's, and the variance that is left for every theta](images/cuped.svg)

**What to look at:** left, the orange line shows what last month predicts. Only the short green pieces are left as noise. Right, the best θ lies at
the bottom of the parabola.

**Why it is true.**

*The average stays right.* $X - \bar X$ is 0 on average, so subtracting it does not move the average. In an A/B test, $\bar X$ is the average of *all*
users, of A and B together. So the difference between the two groups changes from $\bar Y_B - \bar Y_A$ to

```math
(\bar Y_B - \bar Y_A) - \theta\,(\bar X_B - \bar X_A)
```

If luck put more heavy users into group B, their advantage is subtracted. $X$ was measured before anybody saw the new version, and chance made the
groups. So $\bar X_B - \bar X_A$ is 0 on average, and the correction favours neither group.

(Do not subtract the average of each group on its own. Then $\bar X_B - \bar X_A$ drops out, and the measured difference is exactly the old one. Only
the error bar looks shorter, so equal versions are "significant" too often: for $\rho$ = 0.7 in 16% of all tests.)

*The noise shrinks.* Multiply out the square, as in [Adding random quantities](../expectation/README.md#adding-random-quantities):

```math
\mathrm{Var}(Y - \theta X) = \mathrm{Var}(Y) - 2\theta\,\mathrm{Cov}(X, Y) + \theta^2\,\mathrm{Var}(X)
```

With our numbers this is 4.25 − 9θ + 5θ², and that is the same as 5(θ − 0.9)² + 0.20. A square is never negative, so θ = 0.9 is the best choice, and
0.20 is left. The same step with letters gives the minimum at $\mathrm{Cov}(X, Y)/\mathrm{Var}(X)$. What is left is
$\mathrm{Var}(Y) - \mathrm{Cov}(X, Y)^2/\mathrm{Var}(X)$, and this is $(1 - \rho^2)$ times $\mathrm{Var}(Y)$, by the definition of $\rho$.

**Four ways to use it.**

- **Pairs.** Subtract the other version's result for the same question (θ = 1). If both have the variance $\sigma^2$, the difference has
  $2\sigma^2(1 - \rho)$ instead of $2\sigma^2$. In the evals module two seeds of one model have $\rho$ = 0.74. Then 26% of the variance is left, and
  the error bar is half as long. A search engine can even mix two rankings into one list for the same user and count which one gets the clicks
  (**interleaving**).
- **Common random numbers.** In a simulation you can *make* pairs: give every algorithm the same random input. The networking module sends the same
  20,000 requests through every load balancer, so a difference can only come from the algorithm.
- **Control variates.** Subtract what you knew about each user before the test. That is CUPED.
- **Strata.** Do not leave the mixture to luck. Half of all requests are reads (10 ms), half are writes (60 ms), and you time only two. Two random
  ones give 10, 35 or 60 ms on average, depending on how many writes you catch. One read and one write always give 35.

![Averages of random samples and of samples with fixed shares](images/strata.svg)

**What to look at:** both ways are right on average, but the green one does not depend on how many writes chance catches. The variance of a random
sample has two parts, inside the groups and between them ([total expectation](../expectation/README.md#averages-of-averages-total-expectation)). Fixed
shares remove the part between the groups.

You may also take more from one group (**stratum**) than its share, and give it its true weight afterwards. The best sample sizes are proportional to
the share of the group times the standard deviation inside it. In content moderation 1% of all views look suspicious to a classifier. Of these 4.7%
really break the rules, of all others only 0.003%. Then 26,000 labels from the first group and 65,000 from the second, weighted with 1% and 99%, are
as precise as 800,000 random ones.

**Careful.** *"Subtract everything that predicts the result."* Only what was fixed **before** the test. Suppose the new version brings users back: 4
visits instead of 2, and every visit is worth 1 dollar. The revenue per user doubles. Now subtract what the number of visits predicts, and the
difference is 0. You have subtracted the effect itself.

**Your turn.** For your metric the correlation between last month and this month is 0.5. The plain test needs 1 million users per group. How many with
CUPED? Which correlation would let you do it with 100,000?

<details><summary>Answer</summary>

1 − 0.5² = 0.75, so 750,000 users. A tenth of the users means $1 - \rho^2 = 0.1$, so $\rho = \sqrt{0.9} = 0.95$. The method needs a metric that is
very stable from month to month.

</details>

**Where it is used.**
[experimentation platform: CUPED as a way to get more tests](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#64-the-statistics-service-variance-ratio-metrics-cuped-and-peeking) ·
[observability: CUPED measured, and the trap](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[networking: every load balancer gets the same requests](https://github.com/aman1117/system-design/blob/main/networking/README.md#7-load-balancing-algorithms-and-the-slow-server-test) ·
[content moderation: nine times fewer labels](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#65-measuring-prevalence-by-sampling) ·
[evals: questions from every language and every kind of customer](https://github.com/aman1117/ml/blob/main/evals/README.md#4-building-an-eval-set)

---

## Chi-square: do the counts fit?

**The question.** A test was planned with two equal groups. The log shows 1,000,000 users in group A and 990,000 in group B. That is 50.25% against
49.75%. Is this ordinary luck, or is something broken?

**Small example.** A hash function should spread keys evenly over the servers. You try 40 keys on 4 servers, so you expect 10 keys on each. You count
12, 8, 9 and 11. Take every distance from 10, square it, divide it by the expected 10, and add up: (4 + 4 + 1 + 1)/10 = **1.0**. Another hash gives
25, 5, 5 and 5: (225 + 25 + 25 + 25)/10 = **30**.

Which of these numbers is normal? Throw 40 keys at random, again and again, and look:

![Two hash functions, and the results of 100,000 fair ones](images/chi_square.svg)

**What to look at:** right, 100,000 fair hashes. Their result is 3 on average, one less than the number of servers, and only a few are above 7.8. So
1.0 is ordinary, and 30 does not happen by luck.

**In symbols.**

```math
\chi^2 = \sum_{i=1}^{k} \frac{(O_i - E_i)^2}{E_i}
```

"Chi-square (say *kai square*) is the sum of the squared distances, each divided by the expected count." There are $k$ groups. $O_i$ is the observed
count of group $i$, and $E_i$ is the expected one. What is normal depends on the number of groups. It is given by the **degrees of freedom**, $k - 1$:
if you know the total, the last count is no longer free. A fair system passes these limits in 5%, 1% or 0.1% of all cases:

| Groups | Degrees of freedom = average of a fair system | 5% | 1% | 0.1% |
|---|---|---|---|---|
| 2 | 1 | 3.84 | 6.63 | 10.83 |
| 4 | 3 | 7.81 | 11.34 | 16.27 |
| 10 | 9 | 16.9 | 21.7 | 27.9 |
| 100 | 99 | 123 | 135 | 148 |
| 256 | 255 | 293 | 310 | 331 |

In your head: the average is the number of degrees of freedom $f$, and the standard deviation is $\sqrt{2f}$. For 100 groups that is 99 ± 14. A result
more than three standard deviations above the average is suspicious.

Now the users. You expect 995,000 in each group, and both counts are 5,000 away: 2 · 5,000²/995,000 = **50.3**. The limit for 0.1% is 10.83. Something
is broken. In experiments this check is called **sample ratio mismatch** (SRM).

**Why it is true.**

*Two groups: it is a z-score, squared.* Each of $n$ users goes to A with probability $p$ and to B with probability $q = 1 - p$. If A has $d$ users too
many, B has $d$ too few. So

```math
\chi^2 = \frac{d^2}{np} + \frac{d^2}{nq} = \frac{d^2\,(q + p)}{npq} = \frac{d^2}{npq}
```

because $q + p = 1$. And $npq$ is the variance of the count ([binomial](../distributions/README.md#bernoulli-and-binomial)). So $\chi^2 = z^2$. That
is why the limit 3.84 is 1.96², and why the split above is √50.3 = 7.1 standard deviations away from an equal one.

*More groups: the average is k − 1.* The count of group $i$ has the expected value $E_i = np_i$ and the variance $np_i(1 - p_i)$. So on average its
part of the sum is the variance divided by $E_i$, that is $1 - p_i$. Add up all $k$ parts: $k$ minus the sum of all $p_i$, and this sum is 1. That
leaves $k - 1$, for any number of keys. Dividing by $E_i$ is what makes this work: 10 keys too many are a lot if you expect 20, and nothing if you
expect 10,000.

*The shape of the curve* and its standard deviation $\sqrt{2f}$ are not proved here. The shape follows from the bell curves of the single counts, so it
needs enough data. The usual rule: expect at least 5 in every group. The picture shows how well it fits with 10.

**Careful.** *"50.25% against 49.75% is close enough."* Percentages hide the number of users. With 2 million users, a fair split almost always stays
within 0.1 points. And the missing users are not random ones. In the observability module, a new version without any effect loses 2% of its users, all
with slow devices, because it crashes before they are counted. The report then says "+1.44% sessions, p = 0.0000016". So look at the group sizes
before you look at anything else.

**Three more uses of the same sum.**

- *Are two things independent?* 200 users take part in two experiments. 60 are in both new versions, 60 in neither, and 40 + 40 in exactly one. If the
  two assignments were independent, each of the four cells would hold (row total · column total)/200 = 100 · 100/200 = 50 users. So the sum is 4 ·
  10²/50 = 8. A table has (rows − 1) · (columns − 1) degrees of freedom, here 1, and p = 0.5%. The experiments are connected, for example because both
  use the same hash.
- *McNemar's test, the quick version.* If two counts $a$ and $b$ should be equal, the sum becomes $(b - a)^2/(a + b)$. For 1 and 9 that is 6.4. Many
  programs use $(\lvert b - a \rvert - 1)^2/(a + b)$ = 4.9 instead, because counts are whole numbers and the curve is smooth. That gives p = 2.7%. The
  exact value was 2.1%.
- *Numbers instead of groups.* 120 p-values should be spread evenly from 0 to 1. Are they? The **Kolmogorov–Smirnov test** draws the
  [cumulative curve](../distributions/README.md#probabilities-densities-and-cumulative-curves) of the data and measures its largest distance $D$ from
  the expected curve. If the theory is right, $D$ passes $1.63/\sqrt{n}$ in only 1% of all cases. For 120 values the limit is 0.149.

**Your turn.** A hash sends 51,000 of 100,000 users to group A and 49,000 to group B. Is it broken?

<details><summary>Answer</summary>

50,000 are expected in each group: 2 · 1,000²/50,000 = 40. That is far above 10.83, so yes. With a z-score: the standard deviation of the count is
√(100,000/4) = 158, 1,000 users are 6.3 of them, and 6.3² = 40.

</details>

**Where it is used.**
[experimentation platform: hide the result if the split is wrong](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#62-exposure-logging-triggering-and-sample-ratio-mismatch) ·
[architecture: 100,000 users in 100 groups](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy) ·
[probabilistic: a hash that fails on multiples of 256](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#2-hashing-the-raw-material) ·
[partitioning: do the shares fit 1:2:3:4?](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#51-rendezvous-highest-random-weight-hashing) ·
[serving: does the fast sampler follow the big model?](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding)

---

## Many tests at once

**The question.** You try 20 new prompts. In truth all of them are exactly as good as the old one, but you don't know that. You test each of them on
its own questions, with the limit p < 5%. How likely is at least one "significant" result: 5%, 20% or 64%?

**Small example.** One useless prompt stays quiet with probability 0.95. Every prompt has its own questions, so the tests are independent, and all 20
stay quiet with probability $0.95^{20}$ = 0.36 ([At least one](../probability/README.md#at-least-one)). So with 64% you get at least one false alarm.
On average you get 20 · 0.05 = 1.

(Usually all prompts get the *same* questions. Then one unlucky run of the old prompt makes many new ones look good at once. The false alarms come in
groups, so the chance of at least one is smaller: 42% in a simulation. The average is still 1.)

What do you do with a list of p-values, then? Here are four, sorted, and three rules for the level 5%:

| Place $k$ | p-value | Bonferroni: 5%/4 | Holm: 5%/(5 − k) | Benjamini–Hochberg: k · 5%/4 |
|---|---|---|---|---|
| 1 | 0.010 | 0.0125, yes | 0.0125, yes | 0.0125, yes |
| 2 | 0.015 | 0.0125, no | 0.0167, yes | 0.0250, yes |
| 3 | 0.030 | 0.0125, no | 0.0250, no: stop | 0.0375, yes |
| 4 | 0.200 | 0.0125, no | | 0.0500, no |
| **accepted** | | **1** | **2** | **3** |

**In symbols.** There are $m$ tests, and $p_{(k)}$ is the k-th smallest p-value.

| Rule | Accept | Promise |
|---|---|---|
| **Bonferroni** | every $p \le \alpha/m$ | the chance of *any* false win is at most $\alpha$ |
| **Holm** | go down the list while $p_{(k)} \le \alpha/(m - k + 1)$, then stop | the same |
| **Benjamini–Hochberg** (BH) | find the last $k$ with $p_{(k)} \le kq/m$ and accept the first $k$ | on average at most the share $q$ of the accepted results is false |

"Any false win" is called the **family-wise error rate**. "The share of the accepted results that is false" is called the **false discovery rate**
(FDR). If nothing is accepted, this share counts as 0. Bonferroni and Holm keep their promise for any tests. For Benjamini–Hochberg it is proved below
for independent tests. It also holds for many kinds of dependent tests, but not for all of them.

![The chance of a false alarm for many tests, and one list of p-values with the three limits](images/many_tests.svg)

**What to look at:** left, how fast "5%" becomes "almost certain". Right, 20 metrics, four of which really changed. The plain limit accepts five
results, and one of them is false. Bonferroni finds two of the real changes, Holm three, and Benjamini–Hochberg all four.

**Why it is true.**

*Bonferroni.* The chance that at least one of several things happens is at most the sum of their chances
([union bound](../probability/README.md#not-or-and)). For $m$ useless tests that is $m \cdot \alpha/m = \alpha$. The tests may depend on each other in
any way.

*Holm.* Let $m_0$ of the $m$ tests be useless. Look at the first useless test that Holm accepts. All tests before it are real effects, and there are
at most $m - m_0$ of those. So its place is at most $m - m_0 + 1$, and its limit is at most $\alpha/m_0$. A false win therefore needs a useless test
with $p \le \alpha/m_0$. There are $m_0$ useless tests, so by the union bound this happens with probability $m_0 \cdot \alpha/m_0 = \alpha$ at most.
And Holm's limits are never below Bonferroni's, so it never finds less.

*Benjamini–Hochberg, the idea.* Say $k$ results are accepted. All of them have $p \le kq/m$. How many of the useless tests have such a small p-value?
Each one with probability $kq/m$, so at most $m \cdot kq/m = kq$ on average. That is the share $q$ of the $k$ accepted results. This argument has a
gap: $k$ itself depends on the data. The full proof closes it.

<details><summary>The full proof, for independent tests</summary>

Take one useless test $i$ with the p-value $p_i$. Let $R$ be the number of accepted results you would get if $p_i$ were 0. This number depends only on
the *other* tests.

1. First a claim: test $i$ is accepted exactly when $p_i \le Rq/m$, and then exactly $R$ results are accepted. Why? If test $i$ is accepted, a smaller
   $p_i$ changes nothing: test $i$ stays among the accepted places, and the later places fail as before. So the number of accepted results is $R$. The
   other way round: if $p_i \le Rq/m$, then at least $R$ p-values lie below this line, so at least $R$ results are accepted, and test $i$ is one of
   them. (More than $R$ is impossible, because a larger $p_i$ never helps.)
2. $p_i$ is spread evenly from 0 to 1 and independent of $R$. So if $R = r$, test $i$ is accepted with probability $rq/m$.
3. Then it is one of $r$ accepted results, so its share is $1/r$. On average its share is $rq/m$ times $1/r$, that is $q/m$. This is the same for
   every $r$.
4. Add up over the $m_0$ useless tests: the average share of false results is $m_0 q/m$, and that is at most $q$. ∎

</details>

**What does each rule cost?** 20 metrics, four of them really changed by 3 standard errors, 20,000 simulated scorecards
(`./run inference/many_metrics`):

| Rule | at least one false win | false among the accepted | real changes found |
|---|---|---|---|
| none, just p < 5% | 56% | 16% | 85% |
| Bonferroni | 4% | 2% | 49% |
| Holm | 5% | 2% | 50% |
| Benjamini–Hochberg | 14% | 4% | 63% |

A stricter rule misses more. For a scorecard with many metrics, BH is the usual choice. If a single false win is expensive, take Holm. The one main
metric that you chose *before* the test needs no correction.

**Careful.** *"I tried 20 prompts, but I only report the best one, and its p-value is 4%."* All 20 count, because you would have reported any other
winner in the same way. The score of the winner is too good as well: the best of 20 equal prompts lies about 1.9 standard errors above its true value.
Test the winner again with new questions ([Overfitting and honest tests](../metrics/README.md#overfitting-and-honest-tests)).

**Your turn.** You compare 12 models, each one with each other. All are equally good. How many "significant" differences do you expect at 5%? Which
limit would Bonferroni use?

<details><summary>Answer</summary>

There are 12 · 11/2 = 66 pairs ([Counting links and pairs](../counting/README.md#counting-links-and-pairs)), so 66 · 0.05 = 3.3 false wins. Bonferroni
uses 0.05/66 = 0.00076. The 66 tests depend on each other, but neither of the two answers needs independence. (The chance of at least one false win
does need it. A simulation gives 72%, not $1 - 0.95^{66}$ = 97%.)

</details>

**Where it is used.**
[evals: 20 prompts and one lucky winner](https://github.com/aman1117/ml/blob/main/evals/README.md#many-comparisons) ·
[observability: three rules on the same scorecard](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[typeahead: 8 million tests every five minutes](https://github.com/aman1117/system-design/blob/main/interviews/08-typeahead.md#62-ranking-and-freshness-a-slow-accurate-base-plus-a-fast-overlay) ·
[probabilistic: one of 12 points is far off](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#10-similarity-minhash-lsh-and-simhash)

---

## Peeking

**The question.** A test shall run for 20 days. The new version does nothing, but you don't know that. Every morning you look at the p-value, and you
stop on the first day on which it is below 5%. How often do you end with a "significant" result: in 5%, 10% or 25% of such tests?

**Small example.** Count it with seeds, as in the first lesson. If the change does nothing, every pair of runs is the toss of a coin. You call a
result significant if its p-value is below 5%.

- After 6 pairs this takes 6 of 6: 2 of 64 results, 3.1%.
- After 9 pairs it takes 8 of 9: 2 · (1 + 9) = 20 of 512 results, 3.9%.

Each look alone keeps the promise of 5%. Now look both times, and stop at the first success. Of the 512 results of nine tosses:

- 16 pass the first look (the first six are equal: 2 ways; the other three are free: 8 ways),
- 20 pass the second look,
- 8 pass both (the first six are equal, and at most one of the last three is different: 2 · 4 ways).

Together 16 + 20 − 8 = 28 results ([Not, or, and](../probability/README.md#not-or-and)), and 28/512 = 5.5%. That is more than each look alone, and
more than you promised. A third look after 12 pairs (10 of 12, again 3.9% alone) makes it 7.1%.

![Forty useless changes over twenty days, and false alarms against the number of looks](images/peeking.svg)

**What to look at:** left, forty changes that do nothing. A dot is the day on which an impatient person stops. The pale lines show what would have
happened later: most of them come back. Right, the false alarms grow with every look.

**In symbols.** Let $Z_k$ be the z-score at look number $k$. You look $K$ times, always after the same amount of new data:

```math
P(\text{false alarm}) = P\big(\,|Z_1| > 1.96 \ \text{ or } \ |Z_2| > 1.96 \ \text{ or } \dots \text{ or } \ |Z_K| > 1.96\,\big)
```

| Looks $K$ | 1 | 2 | 5 | 10 | 20 | 100 |
|---|---|---|---|---|---|---|
| False alarms | 5.0% | 8.3% | 14.2% | 19.3% | **24.8%** | 37.4% |

(`stopped_by` in `decide.hpp` follows all tests that are still running, look by look. `./run inference/peeking` compares it with a simulation.)

**Why it is true.**

1. *More looks, more false alarms.* A later look never takes an alarm back, because you have already stopped. It can only add tests that were quiet
   until now.
2. *Why 25% and not 64%?* Twenty independent tests would give $1 - 0.95^{20}$ = 64%. But the looks share their data: day 20 contains all the data of
   day 19. So neighbouring z-scores are almost the same.
3. *It never stops growing.* Look only on day 1, 100, 10,000 and so on. Each time 99% of the data are new. So these looks are almost independent
   tests, each with its own 5%. If you have enough of them, one will be "significant". Whoever never stops looking always wins in the end.

**Three honest ways.**

| | How | The price |
|---|---|---|
| **Fixed plan** | calculate $n$ first, look once | you can't stop early |
| **Planned looks** (group-sequential test) | a stricter limit at every look. For 5 looks: 2.41 each time (Pocock), or 4.56, 3.23, 2.63, 2.28 and 2.04 (O'Brien–Fleming) | power: a real effect is found in 71% (Pocock) or 79% (O'Brien–Fleming) of all tests instead of 80% |
| **Look whenever you like** (always-valid test) | bet against "nothing happened", see below | more data for the same power |

Planned looks divide the 5% among the looks, like a budget. This is called **alpha spending**. O'Brien–Fleming spends almost nothing early, so its
last look is nearly a normal test.

**A test that allows peeking.** You have 1 dollar, and you bet against the sentence "this coin is fair". Every head multiplies your money by 1.5,
every tail by 0.5. If the coin is fair, the bet is fair too, because (1.5 + 0.5)/2 = 1. The rule: say "significant" as soon as you own 20 dollars.
Eight heads in a row are enough, because $1.5^8$ = 25.6.

Why is this safe at any time? Play until you have 20 dollars or until the time is up, and then stop. Every single bet is fair, and after you stop,
your money stays as it is. So no step changes the *average* money, and at the end it is still 1 dollar. Now let $P$ be the share of all games that
reach 20 dollars. These games alone add at least $20P$ to the average, and money is never negative. So $20P \le 1$, and $P$ is at most 5%. It does not
matter how often you looked.

Your money is a ratio: how probable the data are if heads come with 75%, divided by how probable they are if the coin is fair (0.75/0.5 = 1.5 for each
head). A test with this ratio is called a **sequential probability ratio test**. And 1 divided by the most money you ever had is a p-value that is
valid at every moment.

**Careful.** *"p = 7%: almost! Let us run it for another week."* That is peeking too. You would have stopped with 4%. So these are two looks, and with
a second week like the first the false alarms are 8.3%.

**Your turn.** You use the betting rule and see 9 heads and 1 tail. How much money do you have, and may you stop? Compare this with the first lesson.

<details><summary>Answer</summary>

$1.5^9 \cdot 0.5$ = 19.2 dollars. That is not enough, so go on. The plain test with ten planned tosses says p = 2.1%, significant. This difference is
the price for the right to look at any time.

</details>

**Where it is used.**
[observability: 20 days of looking, and three better ways](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[experimentation platform: "day 6 of 14, not yet decidable"](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#64-the-statistics-service-variance-ratio-metrics-cuped-and-peeking) ·
[feature flags: checking a rollout every minute](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#64-change-safety-validation-approvals-staged-rollouts-and-kill-switches) ·
[evals: an exercise that peeks after every 20 examples](https://github.com/aman1117/ml/blob/main/evals/README.md#19-exercises)

---

## Cause or coincidence

**The question.** People who switched on your new feature order 9 times a month. People who did not order 4 times. Does the feature bring five more
orders? Should you switch it on for everybody?

**Small example.** Take eight users. This time we know the truth: the feature brings exactly **one** more order, for everybody. Four heavy users order
10 times without the feature and 11 times with it. Four light users order 2 and 3 times. Each user decides alone. Three heavy users and one light user
switch it on:

- with the feature: (11 + 11 + 11 + 3)/4 = 9 orders,
- without it: (10 + 2 + 2 + 2)/4 = 4 orders.

The comparison says +5, but the truth is +1. The other four orders come from *who* switched it on. A heavy user likes new features *and* orders a lot.
Such a common cause is called a **confounder**.

Now let chance decide. This is a **randomised controlled experiment**. On a website it is called an **A/B test**. Write the eight names on slips of
paper and draw four. There are 70 ways to do this ([Choices](../counting/README.md#choices-combinations)). For each of them, calculate what the
comparison would say:

![Users who choose their group, and the 70 possible random splits](images/random_groups.svg)

**What to look at:** left, the dark circles are not shared equally. Right, one random split can be unlucky too, but the average over all splits is
exactly +1.

**In symbols.** Every user $i$ has two numbers: $Y_i(1)$, the orders with the feature, and $Y_i(0)$, the orders without it. You only ever see one of
them, and that is the whole difficulty. We want the average effect $\tau$ ("tau"), and we estimate it by the difference of the two groups:

```math
\tau = \text{average of } \big(Y_i(1) - Y_i(0)\big) \qquad\quad \hat\tau = \bar Y_{\text{with}} - \bar Y_{\text{without}} \qquad\quad \mathbb{E}[\hat\tau] = \tau \ \text{ if chance makes the groups}
```

"If chance makes the groups, the comparison is right on average over all random splits." ($\mathbb{E}$, the expected value, is this average.)

**Why it is true.**

1. Chance treats all users in the same way. Every user is in the first group in exactly half of the 70 splits.
2. So, averaged over all splits, the first group shows the average of $Y(1)$ over *all* eight users: (4 · 11 + 4 · 3)/8 = 7. Not only over the fans of
   the feature.
3. In the same way, the second group shows the average of $Y(0)$ over all users: (4 · 10 + 4 · 2)/8 = 6.
4. The average of a difference is the difference of the averages ([Linearity](../expectation/README.md#linearity-of-expectation)): 7 − 6 = 1. That is
   $\tau$.

We never used what a "heavy user" is. So the argument also covers every property that nobody has measured or even thought of. This is why a random
split beats any correction afterwards: you can only correct what you know. What remains is luck. It shrinks with more users, and p-values measure it.
The mistake in the left picture does not shrink. With a million users it is still +5.

**Three ways to lose it.**

1. *Before and after.* "The p99 fell from 900 to 250 ms after my change." In the same weeks the holiday traffic ended, and two other teams shipped
   something. Run both versions at the same time.
2. *Two changes at once.* An LSTM learns a text better than a simple RNN. Because of its gates, or because it has three times as many parameters? The
   lstm module also trains a larger RNN with as many parameters, and it still loses. Change one thing, keep everything else equal (also the seed), and
   compare. This is called an **ablation**.
3. *Groups that touch each other* (**interference**). 20 riders are waiting for 10 cars. Ten riders have the old app, and ten have a new app that
   books faster. The new app gets 8 of the cars, the old one 2:

![Share of riders with a car before, during and after the test](images/interference.svg)

**What to look at:** the test says "80% against 20%". But the new app does not make more cars. When everybody has it, half of the riders get one, as
before.

Our proof silently used that $Y_i(1)$ depends only on user $i$, and not on what the others got. (This assumption is called **SUTVA**, *stable unit
treatment value assumption*.) The remedy is a unit that does not touch the others. Assign whole cities instead of riders (**cluster randomisation**),
or switch a whole city between the two versions, hour by hour, at random (**switchback**). The price: you have far fewer units.

**If the chances are not equal: weights.** A log system keeps all 10 error lines, but only 10 of 90 normal lines. Half of the kept lines are errors.
Does that mean 50% errors? No. Let every kept line stand for the lines it was drawn from: an error counts 1, a normal line 9. The sum is 10 · 1 + 10 ·
9 = 100 lines, and 10% of them are errors.

```math
\widehat{\text{total}} = \sum_{\text{kept } i} \frac{y_i}{\pi_i}
```

"Divide every value by the probability $\pi_i$ (*pi*) with which it was kept." This is right on average: a value $y$ is kept with probability $\pi$
and then counts $y/\pi$, so it adds $\pi \cdot y/\pi = y$ on average. The method is called **inverse-probability weighting** (or **Horvitz–Thompson
estimate**). The same trick uses the log of an old ranking to judge a new one (**inverse propensity scoring**): a video that the old ranking showed
with 10% and the new one shows with 50% gets the weight 0.5/0.1 = 5. (A calculation with such ratios as weights is also called **importance
sampling**.) There are two conditions. You wrote down the probability (the **propensity**) when you used it, and it was never 0: from something that
was never tried you can't learn anything. That is why a fraud system lets 1% of its doubtful payments pass instead of blocking all of them.

**A small trick: swap.** A language model that judges two answers prefers the one it reads first, say by 2 points. Answer A deserves 7 points and B 6.
In the order AB, A leads by 7 + 2 − 6 = 3. In the order BA it leads by 7 − (6 + 2) = −1. The average is 1, which is the truth. The bonus cancels,
whatever it is.

**Your turn.** The old ranking shows video A with probability 90% and video B with 10%. After 1,000 views, A has 90 clicks and B has 30. A new ranking
would show each of them half of the time. How many clicks would it get from 1,000 views?

<details><summary>Answer</summary>

The weights are 0.5/0.9 = 0.556 for A and 0.5/0.1 = 5 for B. So 90 · 0.556 + 30 · 5 = 50 + 150 = 200 clicks, instead of 120. Check: A gets a click in
10% of its views, B in 30%, and the middle of the two is 20%.

</details>

**Where it is used.**
[observability: who is to blame, the redesign or the holiday?](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[ride hailing: tests that switch a whole city](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#62-matching-nearest-is-not-best) ·
[fraud detection: learning from payments that were blocked](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#63-feedback-loops-blocked-transactions-never-get-labels) ·
[llama: one change at a time](https://github.com/aman1117/ml/blob/main/llama/README.md#8-training-results-and-the-ablation-honest) ·
[evals: swapping the answers for a judge](https://github.com/aman1117/ml/blob/main/evals/README.md#11-llm-as-a-judge-and-how-to-trust-it)

---

## Updating beliefs with data

**The question.** Restaurant A has 5.0 stars from 3 reviews. Restaurant B has 4.6 stars from 500 reviews. Which one do you show first?

**Small example.** Give every restaurant 20 imaginary reviews with 3.8 stars, the average of the whole town:

- A: (20 · 3.8 + 3 · 5.0)/23 = 91/23 = **3.96**
- B: (20 · 3.8 + 500 · 4.6)/520 = 2,376/520 = **4.57**

B comes first. The imaginary reviews pull A down a lot and hardly move B. Where does such a rule come from? Take the simplest data, yes or no. 3 of 4
visitors clicked a new button. What is its true click rate? Suppose that only five rates are possible, and that you find all of them equally
believable before you see the data. A rate $x$ gives these three clicks and one "no" with the probability $x^3(1-x)$:

| Rate $x$ | 10% | 30% | 50% | 70% | 90% |
|---|---|---|---|---|---|
| belief before | 20% | 20% | 20% | 20% | 20% |
| $x^3(1-x)$ | 0.0009 | 0.0189 | 0.0625 | 0.1029 | 0.0729 |
| belief after | 0.3% | 7% | 24% | 40% | 28% |

The last row is the row above it, divided by its sum of 0.2581. This is [Bayes' rule](../probability/README.md#bayes-rule-with-counts): belief after =
belief before × probability of the data, scaled so that the total is 100%.

![Beliefs about a click rate, and the averages of 2,000 restaurants](images/beliefs.svg)

**What to look at:** left, the same calculation when every rate from 0 to 1 is possible. More data make the curve narrower. Right, 2,000 invented
restaurants. The best averages (red) belong to places with very few reviews. With 20 imaginary reviews added, other places win (green).

**In symbols.** The curve $x^{a-1}(1-x)^{b-1}$ over the rates from 0 to 1 is called the **Beta distribution**, written Beta(a, b). Its mean is
$a/(a+b)$. After $s$ successes and $f$ failures, Beta(a, b) becomes Beta(a + s, b + f), and its mean is

```math
\frac{a + s}{a + b + s + f} = \frac{C \cdot m + n \cdot \bar r}{C + n} \qquad \text{with } \ C = a + b, \quad m = \frac{a}{a + b}, \quad n = s + f, \quad \bar r = \frac{s}{n}
```

"The old belief $m$ counts like $C$ values, and the average $\bar r$ of the data counts like $n$ values." (Without any data, $n = 0$, only $m$ is left.)
This is a **Bayesian average**, and pulling small samples towards the usual value is called **shrinkage**. "Every rate is equally plausible" is
Beta(1, 1). After 3 of 4 clicks the estimate is 4/6 = 67% ± 18 points, and after 30 of 40 it is 31/42 = 74% ± 7. (Here ± is the standard deviation of
the curve.)

**Why it is true.**

*Beliefs change by adding counts.* The belief before is $x^{a-1}(1-x)^{b-1}$, and the data have the probability $x^s(1-x)^f$. The product is
$x^{a+s-1}(1-x)^{b+f-1}$: the same kind of curve, with the counts added. So the order of the data does not matter, and you may update after every
single click.

*Why 4/6 after 3 of 4.* Throw a ball at random on a line from 0 to 1. Its place is the unknown rate $x$. Throw four more balls. A ball that lands to
the left of the first one is a success, and that happens with probability $x$. Say three of the four are successes. Where will the next ball land? The
five balls cut the line into six gaps. A new random ball is equally likely to land in each of them, because all orders of six random balls are equally
likely. Three balls to the left of the first one make four gaps there. So the next ball is a success with probability 4/6. In general it is
$(s + 1)/(n + 2)$. That is the mean $a/(a + b)$ of Beta(s + 1, f + 1). (The formula also holds if $a$ and $b$ are not whole numbers, but the balls do
not show that.)

*How large should C be?* Averages of restaurants differ for two reasons. The restaurants really differ (variance $\tau^2$), and single reviews scatter
(variance $\sigma^2/n$ for an average of $n$). We look for the best factor $w$ in "usual value + $w$ · (measured value − usual value)". That is the
parabola from the lesson on [less noise](#less-noise-pairs-strata-and-control-variates): the best factor is the covariance of the measured value and
the truth, divided by the variance of the measured value. The noise has nothing to do with the truth, so this covariance is just $\tau^2$.

```math
w = \frac{\tau^2}{\tau^2 + \sigma^2/n} = \frac{n}{n + \sigma^2/\tau^2} \qquad\Rightarrow\qquad C = \frac{\sigma^2}{\tau^2}
```

So $C$ is not a matter of taste. It is the number of reviews at which the noise is as large as the real differences. If single reviews scatter by 0.92
stars and good and bad restaurants differ by ± 0.2 stars, then $C$ = 0.92²/0.2² = 21.

**The same rule for other data:**

| What you estimate | Belief before | Data | Estimate after |
|---|---|---|---|
| an average (stars) | like $C$ values with the average $m$ | $n$ values with the average $\bar r$ | $(Cm + n\bar r)/(C + n)$ |
| a share of yes/no | $a$ yes, $b$ no | $s$ yes, $f$ no | $(a + s)/(a + b + s + f)$ |
| a rate per day | $a$ events in $b$ days | $k$ events in $t$ days | $(a + k)/(b + t)$ |
| something that moves (**Kalman filter**) | a prediction with variance $P$ | a measurement with variance $R$ | prediction + $K$ · (measurement − prediction), $K = P/(P + R)$ |

The third row is for a crawler: pages of this kind change once in 10 days, and this page changed twice in 3 days. So expect (1 + 2)/(10 + 3) = 0.23
changes per day, not 2/3. For the last row: you predict 100 ms with variance 4 and measure 110 ms with variance 12. Then $K$ = 4/16 = 0.25, and the
new estimate is 0.75 · 100 + 0.25 · 110 = 102.5 ms. Its variance is 0.75² · 4 + 0.25² · 12 = 3, in general $(1 - K)P$. The next prediction starts from
there. And if the "usual value" is that of a larger group, such as the country for a new city, people speak of **partial pooling**.

**Careful.** *"Imaginary reviews falsify the data."* For one restaurant they are a bias. Over many restaurants they make the errors much smaller,
because extreme averages from few reviews are mostly luck. In the town of the picture the typical error falls from 0.29 to 0.13 stars. The 20 best
plain averages have a true quality of 3.97 stars. The 20 best with imaginary reviews have 4.24.

**Your turn.** In all your cities together, 90% of the deliveries are on time. A new city has 2 deliveries, both on time. Start with 10 imaginary
deliveries. What do you expect for this city? And for a city with 140 of 200 on time?

<details><summary>Answer</summary>

(9 + 2)/(10 + 2) = 92%, not 100%. For the large city (9 + 140)/(10 + 200) = 71%. Its own data say 70%, and they decide almost alone.

</details>

**Where it is used.**
[nearby places: 5.0 stars from 3 reviews](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#63-ranking-filters-and-open-now) ·
[web crawler: how often does a page change?](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#64-recrawl-policy-freshness-is-a-budget-allocation-problem) ·
[Michelangelo: a city without enough data uses the model of its country](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#15-uber-michelangelo-one-platform-from-feature-pipelines-to-monitored-predictions) ·
[experimentation platform: a Beta curve for every headline](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#variants-to-practice)

What to *do* with such beliefs, for example which headline to show next, is the topic of
[Explore or exploit](../decisions/README.md#explore-or-exploit).

---

## Which test? One table

| Your data | Test | Lesson |
|---|---|---|
| two groups, yes or no for each person | z-test for two shares; count exactly if there are few events | [Comparing two groups](#comparing-two-groups) |
| two groups, a number for each person | z-test for two averages (Welch), t-test for few values | [Comparing two groups](#comparing-two-groups) |
| the same questions for both, right or wrong | McNemar's test | [Comparing two groups](#comparing-two-groups) |
| the same questions for both, any score | paired z-test, or flip the signs | [Tests and p-values](#tests-and-p-values) |
| several values per user, per text or per hour | add up inside the user first (cluster-robust, delta method) | [Comparing two groups](#comparing-two-groups) |
| counts against the counts you expect | chi-square | [Chi-square](#chi-square-do-the-counts-fit) |
| many results at once | Holm, or Benjamini–Hochberg | [Many tests at once](#many-tests-at-once) |
| a test you want to look at early | planned looks with stricter limits, or a bet | [Peeking](#peeking) |

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "p = 3% means that I am 97% sure." | The p-value is calculated as if nothing worked. | Also ask how many such ideas work at all. |
| "Not significant means no effect." | 50 runs miss a real gain of 2 ms in every second test. | Say which effect the test could have found. |
| "Both models got the same questions, so I compare their two scores." | That throws away the pairs. | Look at the questions on which they disagree. |
| "24 page views are 24 pieces of data." | They come from 4 users. | Count the units that chance assigned to the groups. |
| "50.25% against 49.75% is almost equal." | With 2 million users it is 7 standard deviations off. | Check the group sizes first, with chi-square. |
| "The best of my 20 prompts has p = 4%." | Up to 64% of such searches have a false winner. | Use Holm or Benjamini–Hochberg, and test the winner again. |
| "It is significant today, so we stop." | With 20 looks, 25% of useless changes win. | Fix the plan, or use a rule for many looks. |
| "Users of the feature order more, so the feature works." | They were different before. | Let chance make the groups. |
| "The place with 5.0 stars is the best." | Few reviews give extreme averages. | Pull small samples towards the usual value. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* 18% of 1,000 visitors buy with page A, 22% of 1,000 others with page B. Together that is 20%, so the variance of the
difference is 0.16 · (1/1,000 + 1/1,000) = 0.00032 and the standard error is 1.8 points. So z = … . Is this significant at 5%?

<details><summary>Answer</summary>

z = 4/1.8 = 2.2. That is more than 1.96, so yes (p = 2.5%).

</details>

**2.** *(Finish the last two steps.)* Single requests vary by σ = 10 ms, and you want to notice δ = 5 ms. The rule says 16 · 10²/5² = … runs per
version. For δ = 2.5 ms you need … .

<details><summary>Answer</summary>

16 · 100/25 = 64 runs. Half the effect needs four times as many: 256.

</details>

**3.** A release changes nothing. An automatic check compares 50 independent metrics before and after, and each has the limit p < 1%. How often does it
raise at least one alarm?

<details><summary>Answer</summary>

1 − 0.99^50 = 39%. For at most 5% false alarms per release, Bonferroni says 0.05/50 = 0.001 for each metric.

</details>

**4.** A test was planned with 90% of the users in group A and 10% in group B. The log shows 90,900 and 9,100. Do you trust the result?

<details><summary>Answer</summary>

Expected are 90,000 and 10,000. So χ² = 900²/90,000 + 900²/10,000 = 9 + 81 = 90, far above 10.83. No. Find out why group B loses users before you look
at any metric. The small group gives most of the sum, because 900 of 10,000 are much more surprising than 900 of 90,000.

</details>

**5.** *(Uses the module on probability.)* In your team 2% of all ideas really work. Your tests have 5% false alarms and 80% power. A test is
significant. How likely is it that the idea works?

<details><summary>Answer</summary>

Count 1,000 ideas. 20 work, and 16 of them are found. 980 don't work, and 980 · 0.05 = 49 give a false alarm. So 16 of 65, about 25%. Three of four
wins are false ([Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts)). Repeat the test before you celebrate.

</details>

**6.** Customers who use the search filter buy three times as often as others. A colleague wants to open the filter for everybody and expects three
times the sales. What do you say, and what do you do?

<details><summary>Answer</summary>

People who already know what they want use the filter, and they also buy more. "Knows what to buy" is a confounder. The number says nothing about what
happens when others see an open filter. Let chance decide who gets the open filter, and compare all visitors of both groups, not only those who use
it.

</details>

**7.** A tracing system keeps all slow requests, but only 1 of 100 fast ones. It kept 40 slow and 60 fast requests. How many requests were there, and
what share was slow?

<details><summary>Answer</summary>

Weights 1 and 100: 40 + 60 · 100 = 6,040 requests. 40/6,040 = 0.7% were slow, not 40%.

</details>

**8.** *(Uses the module on logarithms.)* You bet against "this change does nothing". Every pair of runs multiplies your money by 1.2 if the new
version wins and by 0.8 if it loses. How many wins in a row bring you from 1 to 20 dollars?

<details><summary>Answer</summary>

$1.2^k \ge 20$ means $k \ge \ln 20/\ln 1.2 = 16.4$, so 17 wins ([Logarithms](../exponents_logs/README.md#logarithms)). A careful bet grows slowly.
With the factors 1.5 and 0.5 eight wins are enough, but one loss costs half of the money.

</details>

**9.** Two versions of a model score 71% and 73% on the same 1,000 questions. Two colleagues disagree. One says: "The standard error of the difference
is 2 points, so this is noise." The other says: "It is 0.7 points, so B is better." Both calculated correctly. What happened?

<details><summary>Answer</summary>

The first one treated the scores as two independent groups: √(0.72 · 0.28 · 2/1,000) = 2.0 points. The second one looked at the pairs. If the models
disagree on only 5% of the questions, the differences have the variance 0.05, and √(0.05/1,000) = 0.7 points. The questions were the same, so the
second one is right: 2/0.7 = 2.8 standard errors.

</details>

**10.** You test a new dispatch algorithm for drivers by switching whole cities, hour by hour, at random. 20 cities, 24 hours and 7 days give 3,360
city-hours, half of them for each version. The metric of one city-hour varies by 20% of its mean. Which difference can you find with 80% power?

<details><summary>Answer</summary>

Each version has 1,680 units. The standard error of the difference is 20% · √(2/1,680) = 0.69%. 2.8 of these are 1.9%. (This treats all city-hours as
independent. Neighbouring hours are alike, so plan for a larger effect or more weeks.) A test with millions of riders would look more precise, but
both groups of riders share the same drivers, so it would be wrong.

</details>

**11.** *(Explain it.)* The platform hides the p-value until day 14. A product manager is angry: "It is my data!" Explain it in three sentences.

<details><summary>One possible answer</summary>

Even if the new version does nothing, the p-value goes up and down every day, and with 14 looks it falls below 5% on some day in 22% of all such
tests. If you can stop on that day, one in five useless changes looks like a result. So we fixed the end before the start, or we use a rule that is
made for many looks.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is a p-value, and what is it not?</summary>

It is the probability of a result at least as extreme as ours in a world in which nothing happened. It is not the probability that nothing happened,
and not the probability that the result is luck. For that you would also need to know how often such changes work at all. Without an effect, p-values
are spread evenly between 0 and 1.

</details>

<details><summary>2. How many users does an A/B test need?</summary>

About 16σ²/δ² per group, for 5% false alarms and 80% power. σ² is the variance of the metric between users, for a conversion rate p(1 − p), and δ is
the smallest effect worth finding. A rate of 5% and a relative gain of 1% give about 3 million users per group. Half the effect needs four times the
users, so reduce the variance (CUPED), look only at users who reached the change, or accept a larger δ.

</details>

<details><summary>3. The product manager wants to look every day and stop when the result is significant. What do you offer?</summary>

First the number: with 20 looks, 25% of useless changes become "significant". Then three ways: a fixed end; a few planned looks with stricter limits
(O'Brien–Fleming); or an always-valid test, if people will look all the time anyway. An automatic stop for clear *harm* is fine, because it can only
take a change back.

</details>

<details><summary>4. Two models answer the same 500 questions. Which test do you use, and why?</summary>

A paired one. For right and wrong answers McNemar's test: only the questions on which the models disagree count, and each of them is a coin toss if
the models are equally good. For other scores, take the difference per question and flip signs, or use a paired z-test. Difficult questions are
difficult for both models, and in the difference this common part cancels. So you need fewer questions than with two independent groups.

</details>

<details><summary>5. Your metric is clicks per page view, but users are assigned to the groups. What can go wrong?</summary>

The views of one user are alike, so they are not independent. If you count every view as one value, the error bar is too short, and two equal versions
are "significant" far more often than 5%. Add up the deviations inside each user first (cluster-robust standard error or delta method), or resample
whole users.

</details>

<details><summary>6. An experiment has 100 metrics, and 4 are significant. Do you ship?</summary>

If nothing changed, you expect 5 of 100 below 5%. So four are no evidence. Decide with the one main metric that was chosen before the test. Correct
the others with Benjamini–Hochberg, and treat what is left as an idea for the next test.

</details>

<details><summary>7. A 50/50 test with 4 million users has 50.3% in group A. What do you do?</summary>

The standard deviation of the share is 0.5/√4,000,000 = 0.025 points, so 0.3 points are 12 of them. χ² = 144. This is a bug, not luck. Do not read any
metric. Look for the place where users get lost: by app version, browser and country, crashes before the user is counted, redirects, bot filters. Fix
it and start again with a new random assignment.

</details>

<details><summary>8. Explain CUPED in one minute. When does it not help?</summary>

Much of the difference between users was known before the test: heavy users stay heavy users. Subtract θ times last month's value, where θ is the
covariance divided by the variance of last month's value. The average stays right, because last month knows nothing about the new version, and the
variance falls to 1 − ρ² of the old one. It does not help if last month says nothing about this month, for example for new users. And you must never
subtract something that the new version can change.

</details>

<details><summary>9. When does an ordinary A/B test give a wrong answer, however many users it has?</summary>

When the groups touch each other. Riders in both groups share the same drivers, ads in both groups share the same budgets, friends in both groups talk
to each other. Then one group's gain is partly the other group's loss. Assign units that do not touch, such as cities, time slots or groups of
friends, and accept that there are fewer of them. Also when the groups lose different users, or when each user chooses the group.

</details>

<details><summary>10. How do you rank items by rating when some have only a few ratings?</summary>

Pull each average towards the average of all items: (C · m + n · r̄)/(C + n). C is the number of ratings at which the noise of an average is as large
as the real differences between items. Items with few ratings then start in the middle and move with their data. The same idea gives a new city or a
new customer a sensible start.

</details>

## Resources

- [Understanding p-values through simulations](https://rpsychologist.com/pvalue/) (Kristoffer Magnusson): move the true effect and watch how the
  p-values change.
- [How Not To Run an A/B Test](https://www.evanmiller.org/how-not-to-run-an-ab-test.html) (Evan Miller): the classic short text about peeking. His
  [sample size calculator](https://www.evanmiller.org/ab-testing/sample-size.html) uses almost the formula of this page. (It also counts the variance
  of the changed group. For small effects the result is nearly the same.)
- [Adding Error Bars to Evals](https://arxiv.org/abs/2411.00640) (Evan Miller, 2024): pairs, groups of questions and sample size for language models.
- [Always Valid Inference](https://arxiv.org/abs/1512.04922) (Johari, Pekelis and Walsh): the idea of the bet, made ready for real A/B tests.
- [Causal Inference: What If](https://miguelhernan.org/whatifbook) (Hernán and Robins): a free book. The first chapters explain random groups and
  confounders with very small tables.
- Next in this repo: [Measuring predictions](../metrics/README.md), then [Decisions](../decisions/README.md).
