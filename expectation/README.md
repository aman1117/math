# Averages and spread

An average tells you how much there is per request, per user or per day. The standard deviation tells you how
far the single values usually are from it. Together they answer most "how much, usually?" questions in both
repos: the average latency of a cache, the swing of a server's load, the size of the first random weights of a
network, the noise of a test score.

**After this module** you can compute an expected value and a standard deviation by hand, say in plain words
what they mean, and prove why the standard deviation measures spread.

**Before you start:** you need the $\Sigma$ sign ([Sums and products](../notation/README.md#sums-and-products)) and the idea of a
probability ([Counting equally likely outcomes](../probability/README.md#counting-equally-likely-outcomes)). Quick test: if
$\sum_{i=1}^{3} i^2 = 14$ makes sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Expected value](#expected-value) | What does a random quantity cost, take or bring on average? |
| [Linearity of expectation](#linearity-of-expectation) | Can I add averages, even if the parts depend on each other? |
| [Variance](#variance) | How do I turn "spread out" into a number? |
| [Standard deviation](#standard-deviation) | How far is a typical value from the average, and what does that guarantee? |
| [N or N minus 1](#n-or-n-minus-1) | Why do some formulas divide by $N - 1$? |
| [Adding random quantities](#adding-random-quantities) | Why do 100 servers together swing less than one? |
| [Covariance and correlation](#covariance-and-correlation) | Do two numbers move together, and how strongly? |
| [Standardising](#standardising) | Is 250 ms more unusual than 14 errors? |
| [Jensen's inequality](#jensens-inequality) | Why is planning with the average load too optimistic? |
| [Averages of averages: total expectation](#averages-of-averages-total-expectation) | How do I combine the averages of several groups? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `dice_visual.cpp` | **Step by step in your terminal:** expected value, variance and standard deviation grow out of dice rolls. Press Enter for each step. |
| `sample_variance.cpp` | Lists every possible sample of a tiny population: dividing by $N$ is wrong on average, dividing by $N - 1$ is right. |
| `pooling.cpp` | The total load of many servers, and the size of random dot products: two uses of "variances add". |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module expectation`). |
| `expectation_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read a lesson, cover the text, and do its *Your turn*. Run `./run expectation/dice_visual` after the lesson
on standard deviation. Do the [mixed practice](#mixed-practice) on another day.

---

## Expected value

**The question.** A cache answers 80% of all reads in 1 ms. The other 20% go to the database and take 50 ms. How long
does a read take on average? Guess first: is it nearer to 1 ms or nearer to 50 ms?

**Small example.** Take 10 reads: 8 hits and 2 misses.

- Total time: $8 \cdot 1 + 2 \cdot 50 = 108$ ms.
- Shared equally by 10 reads: $108 / 10 = 10.8$ ms.

Two slow reads out of ten make the average more than ten times as long as a hit. Now write the same calculation differently.
Divide first, then add: $\frac{8}{10} \cdot 1 + \frac{2}{10} \cdot 50 = 0.8 + 10 = 10.8$. The fractions $\frac{8}{10}$ and $\frac{2}{10}$ are
the probabilities of a hit and a miss.

![Ten bars of different height next to ten bars of equal height](images/expected_value.svg)

**What to look at:** the coloured area is the same on both sides. The expected value is the height you get when all
bars share their total equally.

**In symbols.** Let $X$ be the time of a random read. It can take the values $x_1 = 1$ and $x_2 = 50$ with the probabilities
$p_1 = 0.8$ and $p_2 = 0.2$.

```math
\mathbb{E}[X] = \sum_i p_i x_i
```

Read it aloud: "the expected value of $X$ is each value times its probability, all added up". A quantity like $X$, whose
value depends on chance, is called a **random variable**. Other names for $\mathbb{E}[X]$ are *mean*, *average* and the letter $\mu$ ("mew").

**Why it is true.** Repeat the experiment $N$ times. The value $x_i$ turns up in about $p_i N$ of the runs, because that is
what a probability means. So the total is about $\sum_i p_i N \cdot x_i$. Divide by $N$ and the $N$ cancels: $\sum_i p_i x_i$. The word
"about" becomes "as exactly as you like" for large $N$. That is
the [law of large numbers](../averages_tails/README.md#the-law-of-large-numbers).

**Careful.** *"The expected value is what I should expect to see."* No: no read ever takes 10.8 ms. It is the balance point of
many reads, not a prediction for one.

**Your turn.** A query costs 1 cent when it is cached and 25 cents when it is not. 95% are cached. What do 1,000 queries cost
on average?

<details><summary>Answer</summary>

One query: $0.95 \cdot 1 + 0.05 \cdot 25 = 0.95 + 1.25 = 2.2$ cents. For 1,000 queries: 22 dollars. The 5% of
misses cost more than all the hits together.

</details>

**Where it is used.**
[caching: average latency from the hit ratio](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) ·
[serving: accepted guesses per step in speculative decoding](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding) ·
[reliability: how many servers fail per day](https://github.com/aman1117/system-design/blob/main/reliability/README.md#1-failure-is-normal-the-arithmetic-of-staying-up) ·
[blob storage: how often 11 nines lose an object](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means)

---

## Linearity of expectation

**The question.** A page calls service A and then service B. On average A takes 20 ms and B takes 40 ms. On bad days *both*
are slow at the same time. Is the average total still $20 + 40 = 60$ ms?

**Small example.** Four days, all equally likely. The two services clearly depend on each other:

| Day | A | B | A + B |
|---|---|---|---|
| 1 | 10 | 20 | 30 |
| 2 | 10 | 20 | 30 |
| 3 | 10 | 20 | 30 |
| 4 (bad day) | 50 | 100 | 150 |
| **average** | **20** | **40** | **60** |

It is 60. The dependence changes *when* the time is spent, not how much there is in total.

**In symbols.** For any two random variables, dependent or not:

```math
\mathbb{E}[X + Y] = \mathbb{E}[X] + \mathbb{E}[Y] \qquad \mathbb{E}[a X + b] = a\,\mathbb{E}[X] + b
```

"The average of a sum is the sum of the averages. Scaling and shifting go straight through."

**Why it is true.** Look at the table. You can first add along each row and then average the last column. Or you can first
average each column and then add the results. Both ways add up the same eight numbers, only in a different order. Nothing in
this argument asks whether A and B have anything to do with each other. (If some days are more likely than others, write them
into the table more often.) The second formula is even simpler: multiply every number of a column by $a$, and its average is
multiplied by $a$. Add $b$ to every number, and the average grows by $b$.

**A strong trick: count with zeros and ones.** You want the expected *number* of something. Write 1 for "it happened" and 0 for
"it did not". The expected value of such a number is simply its probability $p$, because $1 \cdot p + 0 \cdot (1 - p) = p$. Add
them up and you are done: 500 calls that each fail with probability 0.02 give $500 \cdot 0.02 = 10$ failures on average.
You don't need to know whether they fail independently.

**Careful.** *"Then the average of a product is the product of the averages."* Not in general. In the table the average of
$A \cdot B$ is $(200 + 200 + 200 + 5000) / 4 = 1400$, but $20 \cdot 40 = 800$. Products only work in special cases. If $X$ and $Y$ are
independent, $Y$ has its usual average whatever $X$ is. So for every single value $x$, the product $x \cdot Y$ is $x \cdot \mathbb{E}[Y]$
on average, and over all $x$ this gives $\mathbb{E}[X] \cdot \mathbb{E}[Y]$. (A weaker condition is enough: the two must be
[uncorrelated](#covariance-and-correlation).)

**Your turn.** You give 1,000 users a random id between 0 and 999,999. How many pairs of users share an id, on average?

<details><summary>Answer</summary>

There are $1000 \cdot 999 / 2 = 499{,}500$ pairs ([Counting links and pairs](../counting/README.md#counting-links-and-pairs)). Write 1 for a pair
that shares an id. Its probability is $1 / 1{,}000{,}000$. Add up: $499{,}500 / 1{,}000{,}000 \approx 0.5$ pairs. The pairs are not
independent of each other, and it does not matter.

</details>

**Where it is used.**
[probabilistic: wasted disk reads over 10 files](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#3-bloom-filters) ·
[partitioning: expected number of jumps in jump hash](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#52-jump-consistent-hash) ·
[evals: false winners among 20 useless prompts](https://github.com/aman1117/ml/blob/main/evals/README.md#many-comparisons) ·
[estimation: chunks lost per year, whatever the correlation](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss)

---

## Variance

**The question.** Two servers answer in 100 ms on average. Here are four requests of each:

- Server A: 98, 100, 102, 100 ms
- Server B: 40, 160, 60, 140 ms

Nobody would call them equally good. Which number tells them apart? A first idea: average the distances from 100. Try it before
you read on.

**Small example.** The distances from the mean (the **deviations**) are:

- A: $-2, 0, +2, 0$. Their average is 0.
- B: $-60, +60, -40, +40$. Their average is also 0!

The minus side always cancels the plus side, because the mean is the balance point. So the first idea fails. Square the distances
first, and nothing can cancel:

- A: $4, 0, 4, 0$. The average is $8 / 4 = 2$.
- B: $3600, 3600, 1600, 1600$. The average is $10{,}400 / 4 = 2600$.

Now the difference is obvious.

**In symbols.** With $N$ values $x_1, \dots, x_N$ and their mean $\mu$:

```math
\mathrm{Var}(X) = \mathbb{E}\big[(X - \mu)^2\big] = \frac{1}{N} \sum_{i=1}^{N} (x_i - \mu)^2
```

"The variance is the average squared distance from the mean."

**Why divide by N?** Because it is an average, and an average always divides by how many there are. Write all four values of B down
twice. The sum of the squares doubles, but B is not more spread out than before. Dividing by $N$, which doubles too, keeps the
result the same.

**Why it is true** that squares are a better choice than plain distances. Plain distances
$\lvert x_i - \mu \rvert$ would not cancel either. But squares have two properties that plain distances don't have:

1. **The mean is exactly the point with the smallest average square.** Take any other centre $c$. Write $x_i - c = (x_i - \mu) + (\mu - c)$
   and multiply out the square. The middle term contains the sum of all deviations, which is 0, so it disappears. What is left:

   $$\frac{1}{N} \sum_i (x_i - c)^2 = \mathrm{Var}(X) + (\mu - c)^2$$

   The extra part is 0 only for $c = \mu$ and positive everywhere else, so every other centre is worse. Mean and variance belong together.
2. **Variances of independent quantities add up.** That is the next big idea, in [Adding random quantities](#adding-random-quantities).

**A shortcut.** Put $c = 0$ into the formula above and move the last term to the other side:
$\mathrm{Var}(X) = \mathbb{E}[X^2] - \mu^2$, "the mean of the squares minus the square of the mean". For B:
$(1600 + 25{,}600 + 3600 + 19{,}600) / 4 - 100^2 = 12{,}600 - 10{,}000 = 2600$.

**Your turn.** What is the variance of 2, 4, 6?

<details><summary>Answer</summary>

The mean is 4. The deviations are $-2, 0, 2$, the squares $4, 0, 4$. The average is $8 / 3 \approx 2.67$.

</details>

**Where it is used.**
[attention: why scores are divided by √d](https://github.com/aman1117/ml/blob/main/attention/README.md#5-why-divide-by-d_k) ·
[transformer: the same step inside a GPT](https://github.com/aman1117/ml/blob/main/transformer/README.md#why-divide-by-d_k) ·
[estimation: the same mean and the same load, but five times the wait](https://github.com/aman1117/system-design/blob/main/estimation/README.md#8-queueing-iii-variance-matters-pollaczek-khinchine-and-kingman)

---

## Standard deviation

**The question.** The variance of server B is 2,600 *squared milliseconds*. Nobody can imagine a squared millisecond. How far is
a typical request of B from 100 ms, in plain milliseconds? And is that number just a description, or does it promise anything?

**Small example.** Undo the square: $\sqrt{2600} \approx 51$ ms. The real distances were 60, 60, 40 and 40 ms, so "a typical request
is about 51 ms away from the average" is a fair summary. For server A it is $\sqrt{2} \approx 1.4$ ms.

![Four squares of different size and one average square](images/squares.svg)

**What to look at:** every distance is drawn as a real square. The variance is the area of the average square. The standard
deviation is the *side* of that square, so it is a length in milliseconds again.

![Requests of both servers on a time axis with a band of one standard deviation](images/same_mean.svg)

**What to look at:** the light band reaches one standard deviation to both sides of the mean. Both servers have the same mean, but
the bands have nothing in common.

**In symbols.**

```math
\sigma = \sqrt{\mathrm{Var}(X)} = \sqrt{\frac{1}{N} \sum_{i=1}^{N} (x_i - \mu)^2}
```

"Sigma is the root of the average squared distance." Programs call it `std` or `sd`. Two rules follow directly:

- **Shift:** adding 5 to every value changes no distance, so $\sigma$ stays the same.
- **Scale:** multiplying every value by 3 (or by $-3$) makes every distance 3 times as long, so $\sigma$ becomes $3\sigma$.

**Why it is true** that this number measures spread: because it *limits* how much can be far away. Here is the proof with
numbers. Take **any** 100 values with $\sigma = 10$.

1. The average squared distance is $\sigma^2 = 100$. So all 100 squared distances together are exactly $100 \cdot 100 = 10{,}000$.
2. A value that is more than 20 away from the mean (more than $2\sigma$) has a squared distance of more than $20^2 = 400$.
3. If 25 values were that far away, they alone would need more than $25 \cdot 400 = 10{,}000$. That is more than there is.

So fewer than 25 of the 100 values can be farther than $2\sigma$ from the mean. We used nothing about the values except $\sigma$.
The same three steps with $N$ values and $k$ instead of 2: the budget is $N \sigma^2$. Every value farther than $k\sigma$ needs more than
$k^2 \sigma^2$ of it. So there are fewer than $N / k^2$ of them. (For $k \le 1$ this is no limit at all.)

> **At most $1/k^2$ of all values are farther than $k$ standard deviations from the mean.**
> At most 1/4 beyond $2\sigma$, at most 1/9 beyond $3\sigma$, at most 1/100 beyond $10\sigma$. (Chebyshev's inequality)

![A budget of squares, and the limit compared with three real distributions](images/guarantee.svg)

**What to look at:** on the left the budget argument: 25 pieces of 400 already use up all 10,000. On the right the limit (red) and
three real shapes: they always stay below it, usually far below. For a [bell curve](../distributions/README.md#the-normal-distribution)
only about 5% lie beyond $2\sigma$ and 0.3% beyond $3\sigma$.

**Careful.** *"The standard deviation is the average distance."* Almost, but not exactly. The average distance of B is 50, its
standard deviation is 51. Squaring gives large distances more weight. With the values 100, 100, 100, 100, 600 the average distance is
160, but the standard deviation is 200: one outlier pulls it up. That is why response times are usually described
by [percentiles](../statistics/README.md#percentiles).

**Your turn.** 1,000 requests have a mean of 80 ms and a standard deviation of 10 ms. You know nothing else. How many can be slower
than 120 ms or faster than 40 ms, at most?

<details><summary>Answer</summary>

40 ms away from the mean is $k = 4$ standard deviations. At most $1/4^2 = 1/16$ of the requests can be that far away:
$1000 / 16 = 62.5$, so at most 62.

</details>

**Where it is used.**
[mlp: the starting weights are described by their std](https://github.com/aman1117/ml/blob/main/mlp/README.md#initialization) ·
[evals: error bars of a score](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number) ·
[partitioning: how uneven are the shares of the nodes](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#4-consistent-hashing-the-ring-and-virtual-nodes) ·
[estimation: why the safety margin grows with the square root of the load](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins)

---

## N or N minus 1

**The question.** Some code divides the sum of squares by $N$, other code by $N - 1$. Which one is right?

**Small example.** Make the world so small that we can list everything. Half of all values are 0, half are 10. The true mean is 5 and the
true variance is $5^2 = 25$. Now somebody draws only *two* values, independently of each other, and tries to guess the variance
from them. There are four equally likely samples:

| Sample | Its mean | Sum of squares | Divided by 2 | Divided by 1 |
|---|---|---|---|---|
| 0, 0 | 0 | 0 | 0 | 0 |
| 0, 10 | 5 | 50 | 25 | 50 |
| 10, 0 | 5 | 50 | 25 | 50 |
| 10, 10 | 10 | 0 | 0 | 0 |
| **average** | | | **12.5** | **25** |

Dividing by $N = 2$ finds only half of the truth on average. Dividing by $N - 1 = 1$ is right on average.

**In symbols.** For a sample with mean $\bar{x}$ ("x bar") that stands for something bigger:

```math
s^2 = \frac{1}{N - 1} \sum_{i=1}^{N} (x_i - \bar{x})^2
```

**Why it is true.** We don't know the true mean $\mu$, so we use the mean of the sample. But the squares of a sample are smallest around
its *own* mean ([Variance](#variance), point 1). Around $\mu$ their sum is larger, unless both means happen to be equal. So the squares
come out too small.

![A sample is closer to its own mean than to the true mean](images/n_minus_one.svg)

**What to look at:** on the left every value has a blue distance (to the sample's own mean) and an orange one (to the true mean). The
squares of the blue ones add up to 106, those of the orange ones to 590. On the right the average result for many samples: dividing by
$N$ is too small, above all for small $N$.

How much too small? Use the formula from the [variance](#variance) lesson with $c = \mu$, multiplied by $N$:

$$\sum_i (x_i - \mu)^2 = \sum_i (x_i - \bar{x})^2 + N (\bar{x} - \mu)^2$$

Take the average over many samples. The left side becomes $N \sigma^2$. In the last term, $(\bar{x} - \mu)^2$ becomes the variance of the sample
mean. For $N$ independent values that is $\sigma^2 / N$ ([next lesson](#adding-random-quantities)), so the last term becomes
$N \cdot \sigma^2 / N = \sigma^2$. That leaves $(N - 1) \sigma^2$ for the middle sum on average, and dividing it by $N - 1$ gives $\sigma^2$. The
number $N - 1$ is called the **degrees of freedom**: the deviations must add up to 0, so once you know $N - 1$ of them, the last one is no longer
free.

**So which one?**

- You have *all* the values, or you only describe these values: divide by $N$. LayerNorm does this: it describes the numbers of one token.
- Your values are a *sample* that stands for something bigger: divide by $N - 1$. Error bars and tests do this.
- For 1,000 values the difference is 0.1%. Then it does not matter.
- For a single value the second formula is $0/0$. That is honest: one value says nothing about the spread.

**Your turn.** You time three requests of a service that answers millions: 99, 104 and 106 ms. Estimate the variance of all requests.

<details><summary>Answer</summary>

The mean is 103. The squares are 16, 1 and 9, together 26. It is a sample, so divide by $3 - 1 = 2$: the estimate is 13.

</details>

**Where it is used.**
[llama: the spread of three training runs, divided by 2 and not by 3](https://github.com/aman1117/ml/blob/main/llama/README.md#8-training-results-and-the-ablation-honest) ·
[architecture: 100 counts have 99 degrees of freedom](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy) ·
[transformer: LayerNorm divides by N](https://github.com/aman1117/ml/blob/main/transformer/README.md#layernorm)

---

## Adding random quantities

**The question.** The load of one server swings around its mean of 100 requests per second with a standard deviation of 30. That is 30%. You put 100
such servers behind one load balancer. How many percent does the *total* load swing: 30%? More? Less?

**Small example.** Toss two coins. Each one gives $+1$ or $-1$, so each has the mean 0 and the variance 1. The four equally likely sums are
$+2, 0, 0, -2$. Their variance is $(4 + 0 + 0 + 4) / 4 = 2$. That is $1 + 1$: **the variances add up**. The standard deviation is
$\sqrt{2} \approx 1.41$, not $1 + 1 = 2$, because in half of the cases the coins cancel each other.

**In symbols.** If $X$ and $Y$ are independent:

```math
\mathrm{Var}(X + Y) = \mathrm{Var}(X) + \mathrm{Var}(Y) \qquad \mathrm{Var}(a X + b) = a^2\,\mathrm{Var}(X)
```

For $n$ independent copies with standard deviation $\sigma$ it follows:

- their **sum** has the variance $n \sigma^2$ and the standard deviation $\sqrt{n} \cdot \sigma$,
- their **mean** (the sum divided by $n$) has the standard deviation $\sigma / \sqrt{n}$.

Back to the question: the total load has the mean $100 \cdot 100 = 10{,}000$ and the standard deviation $\sqrt{100} \cdot 30 = 300$. That is only
**3%**.

![Load of 1, 10 and 100 servers over time](images/pooling.svg)

**What to look at:** the same servers, the same scale. The band of one standard deviation shrinks from 30% to 9.5% to 3%. That is why large
systems can run closer to their limit.

**Why it is true.** Let $d_x$ and $d_y$ be the deviations of $X$ and $Y$ from their means. The deviation of the sum is $d_x + d_y$, and

$$(d_x + d_y)^2 = d_x^2 + 2 d_x d_y + d_y^2$$

Take the average of each term. The first and the last give $\mathrm{Var}(X)$ and $\mathrm{Var}(Y)$. The middle one gives 0: for independent quantities the
average of a product is the product of the averages ([Linearity](#linearity-of-expectation), under *Careful*), and deviations are 0 on average. For
the coins the four products $d_x d_y$ are $+1, -1, -1, +1$. More than two quantities? Add them one after the other. The second formula is the
shift and scale rule of the [standard deviation](#standard-deviation), squared.

**Two famous uses.**

- **Attention divides by $\sqrt{d}$.** Take two random vectors whose entries are independent, with mean 0 and variance 1. Their dot product adds $d$
  products $q_i k_i$. Each product has the mean 0, so its variance is the average of $q_i^2 k_i^2$, and that is $1 \cdot 1 = 1$ (independent, so
  the averages multiply). So the dot product has the variance $d$ and the typical size $\sqrt{d}$. Dividing by $\sqrt{d}$ brings it back to 1 for
  every $d$. Run `./run expectation/pooling` to see it.
- **Starting weights.** A neuron adds $n$ terms $w_i x_i$, and the same calculation holds for them. To give its output the same variance as its
  inputs, each weight needs the variance $1/n$, that is a standard deviation of $1 / \sqrt{n}$. This is why the first weights of a network are
  *described* by a standard deviation: it controls the size of everything that follows.

**Careful.** *"Many servers always smooth the load."* Only if they swing independently. If all of them swing for the same reason (everybody
watches the same match), then $X + X = 2X$ has the standard deviation $2\sigma$, not $\sqrt{2}\sigma$. Nothing cancels: 100 servers swing by 30%, like one.

**Your turn.** A request takes $20 \pm 5$ ms (mean ± standard deviation). A job runs 64 of them one after the other, and they are independent. How
long does the job take, mean ± standard deviation?

<details><summary>Answer</summary>

Mean: $64 \cdot 20 = 1280$ ms. Standard deviation: $\sqrt{64} \cdot 5 = 40$ ms. So $1280 \pm 40$ ms. The mean grew 64 times, the spread only 8 times.

</details>

**Where it is used.**
[mlp: He and Xavier initialization](https://github.com/aman1117/ml/blob/main/mlp/README.md#initialization) ·
[transformer: why divide by √d](https://github.com/aman1117/ml/blob/main/transformer/README.md#why-divide-by-d_k) ·
[estimation: why pooling wins](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins) ·
[evals: how noisy is a score from n questions](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number)

---

## Covariance and correlation

**The question.** When the request rate goes up, latency seems to go up too. How strongly do the two numbers move together? You want one number that
does not depend on the units.

**Small example.** Four minutes of data, with the deviations from the means (25 requests/s and 16 ms):

| Requests/s | Latency (ms) | Deviations | Product |
|---|---|---|---|
| 10 | 12 | $-15$ and $-4$ | $+60$ |
| 20 | 14 | $-5$ and $-2$ | $+10$ |
| 30 | 18 | $+5$ and $+2$ | $+10$ |
| 40 | 20 | $+15$ and $+4$ | $+60$ |

The average product is $140 / 4 = 35$. It is positive, because both deviations always have the same sign: both low or both high.

**In symbols.** The average product is the **covariance**. Divide it by both standard deviations and the units cancel. The result is
the **correlation** $\rho$ ("rho"), a number between $-1$ and $+1$:

```math
\mathrm{Cov}(X, Y) = \mathbb{E}\big[(X - \mu_X)(Y - \mu_Y)\big] \qquad \rho = \frac{\mathrm{Cov}(X, Y)}{\sigma_X \sigma_Y}
```

Here $\sigma_X = 11.2$ and $\sigma_Y = 3.16$, so $\rho = 35 / (11.2 \cdot 3.16) = 0.99$: almost a perfect straight line. (If one of the two never
changes, its $\sigma$ is 0, and there is no correlation to compute.)

![Signed rectangles for two data sets](images/covariance.svg)

**What to look at:** each point makes a rectangle with the two mean lines. Green areas count as plus, red areas as minus. The covariance is their
average. On the left everything is green. On the right green and red cancel almost completely.

**Why it is true** that $\rho$ stays between $-1$ and $+1$: scale both quantities to the standard deviation 1. Their covariance is then $\rho$
itself. Now look at the variance of their sum and of their difference. Multiplying out as in the [last lesson](#adding-random-quantities), but
now *keeping* the middle term, gives $1 + 1 + 2\rho$ for the sum and $1 + 1 - 2\rho$ for the difference. A variance is never negative. So
$2 + 2\rho \ge 0$ and $2 - 2\rho \ge 0$, which means $-1 \le \rho \le 1$. At $\rho = 1$ the difference has the variance 0. It never changes, so
all points lie exactly on a rising straight line. The same calculation gives the full rule for sums:
$\mathrm{Var}(X + Y) = \mathrm{Var}(X) + \mathrm{Var}(Y) + 2 \thinspace \mathrm{Cov}(X, Y)$.

**Careful.** Two different traps:

- *"Correlation 0 means independent."* No. Let $X$ be $-1$, 0 or 1, all equally likely, and $Y = X^2$. The covariance is 0, but $X$ decides $Y$
  completely. Correlation only sees straight lines.
- *"Correlation means one causes the other."* No. Something third can drive both. See [Cause or coincidence](../inference/README.md#cause-or-coincidence).

**Your turn.** You measure latency in seconds instead of milliseconds. What happens to the covariance, and what to the correlation?

<details><summary>Answer</summary>

Every latency deviation becomes 1,000 times smaller, so the covariance becomes 1,000 times smaller. $\sigma_Y$ also becomes 1,000 times
smaller, so in $\rho$ the factor cancels: the correlation stays the same.

</details>

**Where it is used.**
[lstm: do units that remember a lot show little of it?](https://github.com/aman1117/ml/blob/main/lstm/README.md#looking-inside-what-the-gates-do-in-the-trained-model) ·
[evals: errors inside a group of questions](https://github.com/aman1117/ml/blob/main/evals/README.md#clustered-standard-errors) ·
[databases: does the order of a column follow the order on disk?](https://github.com/aman1117/system-design/blob/main/databases/README.md#2-indexes-from-read-every-page-to-read-four-pages)

---

## Standardising

**The question.** Two alarms: latency is 250 ms (usually $200 \pm 20$), and there are 14 errors per minute (usually $5 \pm 6$). Which one is more
unusual? You can't compare milliseconds with errors.

**Small example.** Measure each one in its own standard deviations:

- Latency: $(250 - 200) / 20 = 2.5$ standard deviations above normal.
- Errors: $(14 - 5) / 6 = 1.5$ standard deviations above normal.

Measured like this, the latency is more unusual, although 14 looks almost three times as large as 5.

**In symbols.** The **z-score** says how many standard deviations a value is above ($+$) or below ($-$) the mean:

```math
z = \frac{x - \mu}{\sigma}
```

**Why it is true** that all z-scores live on the same scale: subtracting $\mu$ shifts the mean to 0. Dividing by $\sigma$ divides the standard deviation
by $\sigma$, so it becomes 1. After this, every quantity has the mean 0 and the standard deviation 1, whatever its unit was.

This is what **LayerNorm** does to the numbers of one token. Take 2, 4, 6, 8: the mean is 5, the standard deviation is $\sqrt{5} = 2.24$, and
the result is $-1.34, -0.45, 0.45, 1.34$. (A tiny number under the root makes sure that it never divides by 0. At the end every position is
multiplied by a learned number and shifted by another one.)

**Coefficient of variation.** For quantities that are always positive, people often use $\sigma / \mu$: the spread in percent of the mean. Server
B has $51 / 100 = 0.51$. Queueing formulas use it, because it does not depend on the unit.

**Careful.** *"A z-score above 3 or below −3 happens once in 370 times."* That is true for a bell curve only. Response times have
a [long tail](../distributions/README.md#lognormal-products-of-many-factors): there a z-score of 3 is much more common. The only promise for *every* shape is
the $1/k^2$ limit from above.

**Your turn.** Requests per second are usually $400 \pm 50$. Now there are 280. What is the z-score?

<details><summary>Answer</summary>

$(280 - 400) / 50 = -2.4$. The minus sign says that the traffic is unusually *low*, which is often a worse sign than high traffic.

</details>

**Where it is used.**
[transformer: LayerNorm](https://github.com/aman1117/ml/blob/main/transformer/README.md#layernorm) ·
[replication: how many standard deviations of silence mean "dead"?](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning) ·
[estimation: spread of service times without units](https://github.com/aman1117/system-design/blob/main/estimation/README.md#8-queueing-iii-variance-matters-pollaczek-khinchine-and-kingman)

---

## Jensen's inequality

**The question.** A server is 50% busy during half of the day and 90% busy during the other half. The average load is 70%. The response time of a server grows
like $1 / (1 - \text{load})$ (see [Why waiting explodes near full load](../queueing/README.md#why-waiting-explodes-near-full-load)). Can you
put the average load into this formula to get the average response time?

**Small example.** An empty server counts as 1.

- With the average load: $1 / (1 - 0.7) = 3.3$.
- Honestly: at 50% the time is $1 / 0.5 = 2$, at 90% it is $1 / 0.1 = 10$. The average is $(2 + 10) / 2 = 6$.

The shortcut is too optimistic by almost a factor of 2. (Here every hour counts the same. More requests arrive in the busy half, so the
average over all *requests* is even higher: 7.1.)

![A curve that bends upward, with a straight line between two of its points](images/jensen.svg)

**What to look at:** the average of two points always lies in the middle of the dashed line. The curve bends upward, so it runs *below* that line. The red
arrow is the mistake you make with the shortcut.

**In symbols.** If the curve $f$ bends upward (the word is **convex**), then for every random variable $X$:

```math
\mathbb{E}[f(X)] \ge f(\mathbb{E}[X])
```

"The average of the curve is at least the curve at the average." If it bends downward (**concave**, like a logarithm), the sign turns around. For a
straight line both sides are equal: that is [linearity](#linearity-of-expectation).

**Why it is true.** Put a straight line under the curve that touches it at the average $\mu$. A curve that bends upward never falls below such a line. So
at every point $f(X)$ is at least as large as the line. Average both sides: the average of the line is its value at $\mu$, because straight lines are
linear. And at $\mu$ the line touches the curve, so its value is $f(\mu)$.

**You already know one case.** For $f(x) = x^2$ it says $\mathbb{E}[X^2] \ge \mu^2$. The difference is exactly the variance.

**Careful.** *"Average speed is the average of the speeds."* One worker does 10 jobs per second, another 1 job per second, and each gets half of
the jobs. The average of the rates is 5.5, which suggests $1 / 5.5 = 0.18$ s per job. But the times are 0.1 s and 1 s, and their average is 0.55
s. The curve $1/x$ bends upward.

**Your turn.** Is the average of $\log x$ larger or smaller than the $\log$ of the average?

<details><summary>Answer</summary>

Smaller (or equal). The logarithm bends downward. Example with 1 and 100 in base 10: the average of the logs is $(0 + 2) / 2 = 1$, the
log of the average is $\log_{10} 50.5 = 1.7$.

</details>

**Where it is used.**
[estimation: the hockey stick of waiting times](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick) ·
[evals: with 20 tries the model finds 38% of the words, not the 99.9% that its average promises](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance) ·
[maps: averaged speeds promise an arrival that is too early](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#63-eta-from-live-probe-data)

---

## Averages of averages: total expectation

**The question.** 90% of the requests are reads, $10 \pm 2$ ms. 10% are writes, $60 \pm 5$ ms. What are the mean and the standard deviation of *all* requests? Not $(10 + 60) / 2$,
that much is clear.

**Small example.** Weight each group by its share: $0.9 \cdot 10 + 0.1 \cdot 60 = 9 + 6 = 15$ ms.

For the spread there are two sources:

- **inside** the groups: $0.9 \cdot 2^2 + 0.1 \cdot 5^2 = 3.6 + 2.5 = 6.1$
- **between** the groups, whose means are 5 and 45 away from 15: $0.9 \cdot 5^2 + 0.1 \cdot 45^2 = 22.5 + 202.5 = 225$

Together the variance is 231.1, and the standard deviation is 15.2 ms. That is much more than the 2 or 5 ms inside each group.

![Two separate groups of response times and their common mean](images/two_groups.svg)

**What to look at:** almost no request takes 15 ms. The average lies in the gap between the groups. The green band, one standard deviation to both
sides, describes neither of them. Whenever you see such a picture, report the groups separately.

**In symbols.** Let $G$ be the group, and let $\mathbb{E}[X \mid G]$ ("the expected value of $X$ given $G$") be the average inside the group:

```math
\begin{aligned}
\mathbb{E}[X] &= \sum_g P(G = g) \cdot \mathbb{E}[X \mid G = g] \\
\mathrm{Var}(X) &= \underbrace{\mathbb{E}[\mathrm{Var}(X \mid G)]}_{\text{inside}} + \underbrace{\mathrm{Var}(\mathbb{E}[X \mid G])}_{\text{between}}
\end{aligned}
```

"The average of everything is the average of the group averages, each weighted by its share. The variance of everything is the average variance inside
the groups plus the variance between the group averages."

**Why it is true.** Sort all requests by group. The total time is the total of the reads plus the total of the writes. The total of a group is its number of
requests times its average. Divide by the number of all requests, and the number of requests of a group becomes its share. For the variance, take one group
and measure from the overall mean $\mu$. The [variance](#variance) lesson with $c = \mu$ says: the average square is the variance of the group plus the
squared distance from the group mean to $\mu$. Average this over the groups, weighted by their shares, and you have the two parts.

**A strong trick: start again.** A job fails with probability 20%, every time, and is started again until it succeeds. How many starts does it
need on average? Call the answer $E$. One start always happens. Then, with probability 0.2, you are back at the beginning and need $E$ more:

$$E = 1 + 0.2 \cdot E \quad \Rightarrow \quad 0.8 \cdot E = 1 \quad \Rightarrow \quad E = 1.25$$

In general $E = 1 / p$ for a success probability $p$ above 0. (The trick assumes that the average is not infinite. Check it by adding up the chances that
start number 1, 2, 3, ... is needed: $1 + 0.2 + 0.04 + \dots = 1.25$, a [geometric sum](../sequences_sums/README.md#geometric-sums).)

**Careful.** *"The average of the averages is the average."* You can rely on that only if all groups have the same size. See
[Averages that mislead](../statistics/README.md#averages-that-mislead).

**Your turn.** 70% of the traffic goes to region 1 with an error rate of 0.1%, 30% to region 2 with 2%. What is the overall error rate?

<details><summary>Answer</summary>

$0.7 \cdot 0.1 + 0.3 \cdot 2 = 0.07 + 0.6 = 0.67$ percent. Region 2 has less than a third of the traffic but causes 90% of the errors.

</details>

**Where it is used.**
[caching: hits and misses are two groups](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) ·
[estimation: a mean of 29.8 ms that almost no call takes](https://github.com/aman1117/system-design/blob/main/estimation/README.md#91-why-averages-lie) ·
[API design: 1.25 charges per payment if every fifth answer is lost](https://github.com/aman1117/system-design/blob/main/api_design/README.md#3-idempotency-keys-making-retry-the-post-safe)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The expected value is the most likely value." | 10.8 ms never happens in the cache example. | It is the balance point of many repetitions. |
| "Standard deviations add up." | Two coins: 1.41, not 2. | Variances add (if independent). Then take the root. |
| "The deviation can be averaged without squaring." | Plus and minus always cancel to 0. | Square first, average, take the root. |
| "More servers always smooth the load." | A common cause moves them all. | Smoothing needs independence. |
| "Zero correlation means unrelated." | $Y = X^2$ is completely determined by $X$. | Zero correlation means no *straight-line* relation. |
| "Average load in, average latency out." | The latency curve bends upward. | Average the latencies, not the loads. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule
use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* Four values have the squared deviations 9, 1, 1, 9. The variance is $20 / 4 = 5$. What is the standard deviation?

<details><summary>Answer</summary>

$\sqrt{5} \approx 2.24$.

</details>

**2.** *(Finish the last two steps.)* A dot product adds 256 independent products with variance 1 each. So its variance is … and its standard deviation is … .

<details><summary>Answer</summary>

Variances add: 256. The root: 16. Attention with $d = 256$ would divide by 16.

</details>

**3.** A coupon costs a shop 5 dollars when it is used. 30% of 2,000 customers use it. Whole families use them together. What is the expected cost?

<details><summary>Answer</summary>

$2000 \cdot 0.3 \cdot 5 = 3000$ dollars. That families use them together does not matter for the *expected* cost. It does make the
cost less predictable: the variance is larger.

</details>

**4.** A neuron has 100 independent inputs with mean 0 and variance 1. All weights are drawn with mean 0 and a standard deviation of 0.5. How
large is the standard deviation of the sum $\sum_i w_i x_i$? What should the standard deviation of the weights be to get 1?

<details><summary>Answer</summary>

Each term has the variance $0.5^2 \cdot 1 = 0.25$. 100 of them give 25, so the standard deviation is 5: the signal grows 5 times in every layer. To
get 1, each term needs the variance $1/100$, so the weights need the standard deviation $1 / \sqrt{100} = 0.1$.

</details>

**5.** Your dashboard shows the average latency of each of 10 servers. One server handles 91% of the traffic with 200 ms, the other nine handle 1% each with
20 ms. A colleague averages the ten numbers and reports 38 ms. What is the real average?

<details><summary>Answer</summary>

$0.91 \cdot 200 + 0.09 \cdot 20 = 182 + 1.8 = 183.8$ ms. The colleague gave the nine almost idle servers 90% of the weight.

</details>

**6.** 10,000 files have a mean size of 4 MB and a standard deviation of 2 MB. Can 200 of them be larger than 24 MB?

<details><summary>Answer</summary>

No. 24 MB is 20 MB above the mean, that is $k = 10$ standard deviations. At most $1/100$ of the files can be that far away: 100 files.

</details>

**7.** You throw a die and get its square in dollars. What do you win on average: more or less than $3.5^2 = 12.25$ dollars?

<details><summary>Answer</summary>

More, by [Jensen's inequality](#jensens-inequality): $x^2$ bends upward. Exactly: $(1 + 4 + 9 + 16 + 25 + 36) / 6 = 91 / 6 \approx 15.17$. The
difference to 12.25 is the variance of a die, 2.92.

</details>

**8.** A client retries until it succeeds. Each try takes 100 ms and succeeds with probability 0.8. How long does it take on average, and how long if the
success probability falls to 0.2 during an outage?

<details><summary>Answer</summary>

$1 / 0.8 = 1.25$ tries, 125 ms. During the outage $1 / 0.2 = 5$ tries, 500 ms, and the service receives 4 times as many requests as before, exactly when
it is weakest.

</details>

**9.** *(Needs [Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts).)* Only 8% of the alerts at night are real. Getting up costs you 10
minutes. A real problem that nobody looks at costs 300 minutes of work the next day. Is it worth getting up for every alert?

<details><summary>Answer</summary>

Ignoring an alert costs $0.08 \cdot 300 + 0.92 \cdot 0 = 24$ minutes on average, getting up costs 10. So yes. It is worth it as long as more than
$10 / 300 = 3.3$ percent of the alerts are real.

</details>

**10.** *(Needs [At least one](../probability/README.md#at-least-one).)* A page calls 100 servers. Each answer is slow with probability 1%, independently. How many
slow answers does a page get on average? What share of the pages gets at least one? Why are the two numbers different?

<details><summary>Answer</summary>

On average $100 \cdot 0.01 = 1$ slow answer per page. At least one: $1 - 0.99^{100} = 0.63$, so 63% of the pages. Some pages get two or three slow
answers. They count several times in the average, but only once in the share.

</details>

**11.** *(Explain it.)* A friend says: "Standard deviation is just a formula somebody made up." Answer in three sentences.

<details><summary>One possible answer</summary>

It is the root of the average squared distance from the mean, so it has the same unit as the data and says how far a typical value is
away. It also gives a guarantee: at most $1/k^2$ of all values can be more than $k$ standard deviations away, because the squared distances have a
fixed total. And it is the measure of spread that follows a simple rule when independent things are added.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is an expected value? Use a cache as the example.</summary>

The average over many repetitions: each value times its probability, added up. With 80% hits of 1 ms and 20% misses of 50 ms it is
$0.8 \cdot 1 + 0.2 \cdot 50 = 10.8$ ms. No single read takes that long; it is what you pay per read in the long run.

</details>

<details><summary>2. When may you add expected values, and when may you add variances?</summary>

Expected values: always, even for dependent quantities. Variances: only if the quantities are independent (or at least uncorrelated). Otherwise add
$2 \thinspace \mathrm{Cov}(X, Y)$. Standard deviations never add for independent quantities.

</details>

<details><summary>3. Why do we square the deviations?</summary>

Without the square they cancel to 0. Compared with absolute values, squares have two advantages: the mean is exactly the centre with the smallest average
square, and variances of independent quantities add up. The price: outliers get a lot of weight.

</details>

<details><summary>4. A service has a mean latency of 100 ms and a standard deviation of 300 ms. What do you conclude?</summary>

The distribution cannot be a bell curve, because latencies can't be negative and one standard deviation below the mean would be −200 ms. There must
be a long tail of very slow requests. The mean is not typical; look at the percentiles.

</details>

<details><summary>5. Why are the scores in attention divided by the square root of the head size?</summary>

A score is a dot product, a sum of $d$ products. If the entries are independent with variance 1, the variance of the sum is $d$ and the scores have the
typical size $\sqrt{d}$. Large scores push the softmax into a corner where one weight is almost 1 and the gradients vanish. Dividing by $\sqrt{d}$ keeps the
size at 1 for every $d$.

</details>

<details><summary>6. Why does one large shared pool of servers need less spare capacity than ten small ones?</summary>

The mean of the total grows with $n$, its standard deviation only with $\sqrt{n}$, if the loads are independent. So the safety margin, measured in percent of the mean, shrinks
by $\sqrt{n}$. If the loads are correlated (the same evening peak everywhere), this advantage disappears.

</details>

<details><summary>7. When do you divide by N − 1?</summary>

When the values are a sample and you estimate the variance of everything they were taken from. The sample is closer to its own mean than to the true
mean, so the sum of squares is too small by the factor $(N - 1) / N$ on average. When you only describe the numbers you have (LayerNorm), divide by $N$.

</details>

<details><summary>8. Your capacity plan puts the average load into the latency formula. What is wrong?</summary>

Latency bends upward with load, so the average latency is higher than the latency at the average load (Jensen's inequality). Compute the latency for each hour and average
those, weighted by the number of requests.

</details>

## Resources

- [Seeing Theory: Basic Probability](https://seeing-theory.brown.edu/basic-probability/index.html): expected value and variance as interactive pictures (Brown University).
- [3Blue1Brown: But what is the Central Limit Theorem?](https://www.youtube.com/watch?v=zeJD6dqJ5lo): why adding random things makes standard deviations grow with a square root.
- [Harvard Statistics 110](https://www.youtube.com/playlist?list=PL2SOU6wwxB0uwwH80KTQ6ht66KWxbzTIo), lectures 9–13: linearity, indicators and variance with many
  surprising examples. Lecture 21: covariance and correlation.
- Next in this repo: [Distributions](../distributions/README.md), then [Averages and tails](../averages_tails/README.md).
