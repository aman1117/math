# Sequences and sums

A sequence is a list of numbers in a fixed order: the calls in round 1, 2, 3, the memory of a network after each word, the version numbers
of a row. This module answers two questions about such lists. **What do they add up to?** And **where do they go?** Some settle, some run
away, and some are useful because they only go up.

**After this module** you can add up a long list of page reads, retries or storage levels with one short formula, and prove that formula.
You can say where a loop settles, read any time window from a counter with one subtraction, and explain why version numbers and watermarks
must never go down.

**Before you start:** you need the $\Sigma$ sign ([Sums and products](../notation/README.md#sums-and-products)) and powers
([Exponents](../exponents_logs/README.md#exponents)). The third lesson also uses the natural logarithm
([The number e and the natural logarithm](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). Quick test: if
$0.2^3 = 0.008$ and $\sum_{k=1}^{4} k = 10$ make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Adding 1 + 2 + ... + n](#adding-1--2----n) | Why does reading a table page by page cost 250 times the table? |
| [Geometric sums](#geometric-sums) | 20% of the calls fail and are sent again. How much more load is that? |
| [Harmonic sums](#harmonic-sums) | How can a cache for 1% of the products answer 62% of the views? |
| [Recurrences and fixed points](#recurrences-and-fixed-points) | The next value is made from the last one. Where does that end? |
| [Differences and running totals](#differences-and-running-totals) | How many requests came between two moments, with one subtraction? |
| ★ [Monotone sequences and limits](#monotone-sequences-and-limits) | What can you do with a number that only goes up? And what does "approaches" mean? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `sums_visual.cpp` | **Step by step in your terminal:** all six lessons in eight small steps. Press Enter for each step. Steps 2 to 4 take your own failure rate and number of tries. |
| `retry_load.cpp` | A service whose clients retry, second by second. Change the failure rate and the number of tries, and watch the load settle or run away. |
| `watermark.cpp` | Late clicks from phones: how long should a job wait before it publishes a count? |
| `sums.hpp` | The formulas of this page as short C++ functions. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module sequences_sums`). |
| `sequences_sums_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom. Take your time for [Geometric sums](#geometric-sums): retries, backoff, storage levels and moving
averages are all the same sum. Run `./run sequences_sums/sums_visual` after that lesson. Do the [mixed practice](#mixed-practice) on another
day.

---

## Adding 1 + 2 + ... + n

**The question.** A customer exports a table with 10,000 rows through your API, in pages of 20 rows. To find a page, the database starts at
the first row, counts forward, and throws away everything before the page (`OFFSET`). The customer gets 10,000 rows. How many rows does the
database read: 10,000? Twice as many? More?

**Small example.** Take only 100 rows, so 5 pages. Page 1 reads 20 rows. Page 2 reads 40 and throws 20 away. Page 3 reads 60, page 4 reads
80, and page 5 reads all 100. Write this list twice, the second time backwards, and add each column:

| | page 1 | page 2 | page 3 | page 4 | page 5 |
|---|---|---|---|---|---|
| forwards | 20 | 40 | 60 | 80 | 100 |
| backwards | 100 | 80 | 60 | 40 | 20 |
| **together** | **120** | **120** | **120** | **120** | **120** |

Every column gives 120, so five columns give 600 rows. But we wrote the list twice. The sum is half of it: **300 rows**, three times the
table.

The real export has 500 pages. The first one reads 20 rows, the last one 10,000. That makes $500 \cdot 10{,}020 / 2 = 2{,}505{,}000$ rows,
about **250 times the table**.

![Two staircases that fill a rectangle, and the sums for 10, 20 and 40 steps](images/staircase.svg)

**What to look at:** on the left, the blue staircase is 1 + 2 + 3 + 4 + 5. The orange one is the same list backwards. Together they fill a
rectangle, and a rectangle is easy to count. On the right, twice as many steps cost almost four times as much.

**In symbols.** A list that grows by the same step every time is an **arithmetic sequence**. Here the step is 20. Its sum is

```math
a_1 + a_2 + \dots + a_n = n \cdot \frac{a_1 + a_n}{2}
```

Read it aloud: "how many there are, times the average of the first and the last". In the example there are $n = 5$ numbers, the first one is
$a_1 = 20$ ("a one"), the last one is $a_5 = 100$, and $5 \cdot 60 = 300$. The most common list starts at 1 and has the step 1:

```math
1 + 2 + 3 + \dots + n = \frac{n(n+1)}{2}
```

For $n = 5$ this is $5 \cdot 6 / 2 = 15$. It is our example again, because 300 rows are 15 pages of 20 rows.

The numbers of such a list lie on a [straight line](../functions/README.md#straight-lines). A storage bill that rises by the same amount
every year is one, and so is the number of feature flags that nobody deletes. What you have paid in total is then the *sum* of the list, and
that grows much faster than the list itself.

**Why it is true.** Go one column to the right in the table. The upper number grows by one step, and the lower number shrinks by one step.
So the column sum does not change. It is $a_1 + a_n$ in the first column, so it is $a_1 + a_n$ in all $n$ columns. All columns together are
$n \cdot (a_1 + a_n)$. This counts every number of the list twice, so half of it is the sum. We only used that you may add numbers in any
order and in any groups ([Sums and products](../notation/README.md#sums-and-products)).

**Why nested loops are slow.** The inner loop runs 0, then 1, then 2, up to $n - 1$ times:

```cpp
for (int i = 0; i < n; ++i)
    for (int j = 0; j < i; ++j) work();   // 0 + 1 + 2 + ... + (n - 1) calls
```

Our formula gives $n(n-1)/2$ calls. For a large $n$ that is about $n^2 / 2$: ten times as many steps cost about a hundred times as much. The
same sum hides in every design where each step starts again from the beginning: a page that counts from row 1, an agent that sends the whole
conversation with every call, a language model without a cache that reads its whole text again for every new token. The cure is always the
same: remember the place where you were. (The number $n(n-1)/2$ also counts pairs:
[Counting links and pairs](../counting/README.md#counting-links-and-pairs).)

**The average of a ramp** (a list that rises evenly). Divide the sum by $n$. The average of 1, 2, ..., $n$ is $(n + 1)/2$, the middle between
the first and the last.

- A consumer saves its position after every 10 records and crashes at a random moment. Then it repeats 1, 2, ... or 10 records, all equally
  likely: 5.5 on average.
- A language model that reads a window of 32 characters sees only 16.5 of them on average while it predicts.
- A disk fills evenly from 0 to 66 TB during a year. You pay for 33 TB on average
  ([The average of a function](../integrals/README.md#the-average-of-a-function)).

**A total of totals.** "In any groups" is useful by itself. A counter that is too hot for one server is split into 16 counters. A reader
adds the 16 partial sums and gets the same total.

**Careful.** *"20 steps cost twice as much as 10 steps."* 1 + ... + 10 is 55, but 1 + ... + 20 is 210. Check the ends of the list, too: 1 +
2 + ... + n is $n(n+1)/2$, but 0 + 1 + ... + (n − 1) is $n(n-1)/2$.

**Your turn.** 100 clients lose their connection at the same moment. All of them call again after one second, together. Each time the server
accepts 5 calls and refuses the rest. The refused clients wait one second and call again, together. How many calls does the server get until
everybody is in?

<details><summary>Answer</summary>

The rounds have 100, 95, 90, ..., 5 calls. These are $100 / 5 = 20$ numbers. The average of the first and the last is $(100 + 5)/2 = 52.5$.
So the server gets $20 \cdot 52.5 = 1050$ calls, more than ten per client. A crowd that always comes back together is called a *herd*. With
[random delays](../randomness/README.md#jitter) it breaks up, and the simulation behind the third link below counts only about 400 calls.

</details>

**Where it is used.**
[api design: reading a table page by page](https://github.com/aman1117/system-design/blob/main/api_design/README.md#4-pagination-offset-vs-keyset-and-cursors-that-cant-lie) ·
[agents: every step sends the whole conversation again](https://github.com/aman1117/ml/blob/main/agents/README.md#3-the-loop-react) ·
[reliability: a herd that makes 1,050 calls](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[architecture: how many events an average load replays](https://github.com/aman1117/system-design/blob/main/architecture/README.md#5-event-sourcing-and-cqrs-from-scratch) ·
[messaging: how many records a crash repeats](https://github.com/aman1117/system-design/blob/main/messaging/README.md#8-delivery-semantics-at-most-once-at-least-once-exactly-once)

---

## Geometric sums

**The question.** A service fails on 20% of all calls. Its clients do not give up at once: they try up to four times. How much load do the
retries add: 20%, more or less? And what if the clients never give up?

**Small example.** 1000 users click.

- 1000 first calls arrive. 20% of them fail: 200.
- So 200 second calls arrive, and 40 of them fail.
- 40 third calls arrive, and 8 fail.
- 8 fourth calls arrive. 1.6 of them fail on average, and these users see an error.

Together these are 1000 + 200 + 40 + 8 = 1248 calls: 24.8% more.

Four numbers are easy to add. Here is a trick that also works for four hundred. Call the sum $S$. Multiply every number by 0.2. Each number
becomes the *next* one, so you get the same list, moved by one place. Now subtract:

```
      S = 1000 + 200 + 40 + 8
0.2 · S =        200 + 40 + 8 + 1.6
-------------------------------------  subtract
0.8 · S = 1000                - 1.6   =  998.4
      S = 998.4 / 0.8                 =  1248
```

Everything in the middle cancels. Only the two ends are left: the first number, and the first number that is *missing* in the list.

![Two lines of numbers, moved by one place, and what is left after subtracting](images/cancel.svg)

**What to look at:** the grey boxes stand in both lines, so they cancel. Blue is the first term, orange is the first missing term.

**And if nobody ever gives up?** Then the list has no end: after 8 come 1.6, 0.32, 0.064 and so on. The first missing number moves farther
and farther to the right, and it shrinks to nothing. Only 1000 is left: $S = 1000 / 0.8 = 1250$. Endless retries cost only 25% more.

**In symbols.** A list in which every number is the one before it times the same number $r$ is a **geometric sequence**. The number $r$ is
its **ratio**, here $r = 0.2$. For a list that starts with 1 and has $n$ numbers:

```math
\begin{aligned}
1 + r + r^2 + \dots + r^{n-1} &= \frac{1 - r^n}{1 - r} && \text{the list ends } (r \neq 1) \\[4pt]
1 + r + r^2 + r^3 + \dots &= \frac{1}{1 - r} && \text{the list never ends } (-1 < r < 1)
\end{aligned}
```

Read it aloud: "one minus the first missing term, divided by one minus the ratio". With $r = 0.2$ and $n = 4$ this is
$(1 - 0.0016) / 0.8 = 1.248$ calls per user, so 1248 calls for 1000 users.

The list has $n$ numbers, but the last exponent is $n - 1$. That is easy to get wrong. This form needs no counting:

> **Sum = (first term − first missing term) / (1 − ratio).** If the list never ends and the ratio lies between −1 and 1, take 0 for the
> missing term.

For a ratio above 1, turn both differences around. The waits of a webhook sender double: 1, 2, 4, ..., 256 minutes. The first missing wait
is 512. So all waits together take $(512 - 1) / (2 - 1) = 511$ minutes, about 8.5 hours.

**Why it is true.** The same three steps with letters:

1. Write down the sum: $S = 1 + r + r^2 + \dots + r^{n-1}$.
2. Multiply every term by $r$: $r S = r + r^2 + \dots + r^{n-1} + r^n$.
3. Subtract. The terms from $r$ to $r^{n-1}$ stand in both lines and cancel: $S - r S = 1 - r^n$.

The left side is $(1 - r) \cdot S$. Divide by $1 - r$. This is allowed because $r$ is not 1. (If $r = 1$, all $n$ terms are 1, and the sum
is $n$.)

For the list without an end we need one more fact: if $r$ lies between −1 and 1, the missing term $r^n$ comes as close to 0 as you like.
Take $r = 0.2$. Then $1/r = 5 = 1 + 4$. [Bernoulli's inequality](../exponents_logs/README.md#exponential-growth) says $5^n \ge 1 + 4n$, and
that grows above every number. So $0.2^n = 1/5^n \le 1/(1 + 4n)$ falls below every positive number. Every other $r$ between 0 and 1 works in
the same way, because $1/r$ is $1 + h$ with some $h > 0$. A negative $r$ only changes the sign, not the size. And for $r = 0$ the missing
term is 0 at once.

So with more and more terms the sum comes as close to $1/(1 - r)$ as you like. This number is what we *mean* by the sum of a list without an
end. Such a list with plus signs is called an **infinite series**. Its sum is the [limit](#monotone-sequences-and-limits) of the sums so far.

![Pieces that fill half of the gap each time, and sums for four ratios](images/geometric_sum.svg)

**What to look at:** on the left, every new piece (dark) fills exactly half of the gap. So the gap never becomes 0, but it becomes smaller
than anything you can name. On the right, the closer the ratio is to 1, the higher the limit, and the more terms you need to get there.

How many terms? After $n$ terms the gap to the limit is $\frac{1}{1 - r} - \frac{1 - r^n}{1 - r} = \frac{r^n}{1 - r}$. So the share that is
still missing is exactly $r^n$. For $r = 0.9$ that is 35% after 10 terms and 1% after 44 terms.

**One sum, five places.**

| What is added | Ratio | Result |
|---|---|---|
| **Retries.** Every call fails with probability $p$, and nobody gives up. | $p$ | $\frac{1}{1 - p}$ calls per request: 1.01 at 1%, 2 at 50%, 10 at 90% |
| **Backoff.** Every wait is twice as long as the last one. A new TCP connection also doubles its data in every round trip. | 2 | $2^n - 1$: one less than the next term |
| **Levels.** Every level of a storage engine holds 10 times as much as the level above it. | 1/10, counted from the largest level | 1 + 0.1 + 0.01 + ... = 1.11: all upper levels together add 11% |
| **Guesses.** A small model guesses 4 tokens, and a large model checks them all in one pass. Each guess is right with probability 0.8. | 0.8 | $1 + 0.8 + \dots + 0.8^4 = 3.36$ tokens per pass |
| **Memory.** Momentum or an exponential average keeps 90% of its old value in every step. | 0.9 | the weights 1 + 0.9 + 0.81 + ... add up to 10 |

*Why do retries and guesses give the same sum?* Round 3 only happens if rounds 1 and 2 went on: the call failed, or the guess was right. The
probability of that is $r^2$. The average number of rounds is the sum of all these probabilities
([Linearity of expectation](../expectation/README.md#linearity-of-expectation)). It assumes that every round goes on with the same
probability, whatever happened before. In a real outage a retry fails more often than a first call, and then the load is even higher.

*Why does the last level hold almost everything?* In a growing geometric list the last term decides:

![All earlier levels stacked next to the last one, for the ratios 2 and 10](images/last_level.svg)

**What to look at:** when the levels double, all earlier ones together are one less than the last one: 31 and 32. With a factor of 10 they
are hardly visible, and the last level has 90% of everything.

*What are the weights of an [exponential average](../statistics/README.md#moving-and-exponential-averages)?* In every step it keeps 90% of its
old value and adds 10% of the new one. So the value from $k$ steps ago counts with $0.1 \cdot 0.9^k$. All weights together are
$0.1 \cdot 10 = 1$, as it must be for an average. After only $n$ steps they add up to $1 - 0.9^n$, which is less than 1. The optimizer Adam
divides by exactly this number ([Momentum and Adam](../optimization/README.md#momentum-and-adam)).

**Sometimes you need only the list, not its sum.** On the way back through $L$ sigmoid layers the slopes multiply a gradient by at most 0.25
each, so by at most $0.25^L$ together. In a good latency histogram every bucket is 2% wider than the one before it, so that the error is
about 1% at 10 ms and also at 10 s. Such lists grow or fade like the curves in
[Exponential growth](../exponents_logs/README.md#exponential-growth).

**Three relatives** that you may meet:

- $r + 2r^2 + 3r^3 + \dots = \frac{r}{(1 - r)^2}$, for $0 < r < 1$, is one way to the
  [average length of a queue](../queueing/README.md#why-waiting-explodes-near-full-load). To prove it, write $2r^2$ as $r^2 + r^2$, $3r^3$
  as $r^3 + r^3 + r^3$ and so on, and add in rows. (That is allowed also without an end, because no number is negative.) Row 1 is
  $r + r^2 + r^3 + \dots = \frac{r}{1 - r}$. Row 2 starts at $r^2$, so it is $r$ times row 1. Row 3 is $r$ times row 2. The rows are a
  geometric list again, and their sum is $\frac{r}{1 - r} \cdot \frac{1}{1 - r}$.
- $p_0 + p_1 z + p_2 z^2 + \dots$ is called a **generating function**. It is the average of $z^K$ when $K$ is random and $p_k$ is the
  probability of $K = k$. Say that $K$ counts how many of $g$ people are online, each with probability $p$, independently. Then $z^K$ is a
  product with one factor per person: $z$ if online, 1 if not, on average $1 - p + pz$. The averages of independent factors may be
  multiplied, so the average of $z^K$ is $(1 - p + pz)^g$. Put these people on $S$ random servers. A given server hosts none of $K$ people
  with probability $(1 - 1/S)^K$. So with $z = 1 - 1/S$ the formula is the probability that this server needs no copy of a message.
- $x + x^2 + 2x^4 + 4x^8 + \dots$ appears inside [HyperLogLog](../sketches/README.md#counting-distinct-things-hyperloglog). It is not geometric,
  and no short formula is known. A program adds terms until nothing changes: six of them for $x = 0.5$.

**Careful.** Two wrong ideas:

- *"A sum without an end is infinite."* 1 + 1/2 + 1/4 + ... never passes 2. What counts is how fast the terms shrink.
- *"The answer is always 1/(1 − r)."* Only between −1 and 1. For $r = 2$ the formula says −1, but 1 + 2 + 4 + ... passes every number. In
  2010 every failed query at Facebook caused new queries to the same database, at least one on average. So the ratio was 1 or more, and the
  sum had no limit. The site was down for about 2.5 hours. To end the loop, the engineers had to stop all traffic to the database.

**Your turn.** (a) During an incident 50% of all calls fail. Each client tries at most three times. How many calls per request arrive? (b) A
database index has 10 million pages on its lowest level. Every page above them points to 500 pages. How many pages do all higher levels have
together?

<details><summary>Answer</summary>

(a) $1 + 0.5 + 0.25 = 1.75$. With the formula: the first missing term is 0.125, so $(1 - 0.125) / 0.5 = 1.75$.

(b) The next level has $10{,}000{,}000 / 500 = 20{,}000$ pages, the one above it 40, and then one page is enough. As a sum without an end:
the first term is 20,000 and the ratio is 1/500, so $20{,}000 / (1 - 1/500) \approx 20{,}040$ pages. That is 0.2% of the lowest level. With
16 KB per page it is about 320 MB. This fits into memory, so a lookup needs only one read from the disk.

</details>

**Where it is used.**
[reliability: the average number of attempts](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[serving: tokens per pass in speculative decoding](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding) ·
[storage engines: why levels need only 1.11 times the space](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#7-compaction-leveled-vs-tiered-and-the-life-of-a-tombstone) ·
[cnn: momentum makes the steps 10 times as long](https://github.com/aman1117/ml/blob/main/cnn/README.md#12-training) ·
[post-mortem: the repair loop that could not stop](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#1-facebook-a-cache-repair-loop-overloaded-its-own-database-2010-09-23)

---

## Harmonic sums

**The question.** A shop has 100,000 products. The second most popular product gets half as many views as the first one, the third gets a
third, the fourth a quarter, and so on. This pattern is common, and it is called
[Zipf's law](../distributions/README.md#zipf-pareto-and-the-8020-rule). Your cache has room for the best 1,000 products, 1% of all. Which
share of the views can it answer: 1%, 10% or 60%?

**Small example.** Only four products. Count the views in units of the best one:

$$1 + \frac{1}{2} + \frac{1}{3} + \frac{1}{4} = \frac{12 + 6 + 4 + 3}{12} = \frac{25}{12} \approx 2.08$$

The best product gets 12 of 25 views, that is 48%. The best two get 18 of 25, that is 72%. So a cache for *half* of the products answers
almost three quarters of the views.

For the shop we need the same sum twice: up to 1/1000 for the products in the cache, and up to 1/100,000 for all of them. The trick of the
last lesson does not help. These terms have no common ratio, so nothing cancels. But there is a very good approximation.

**In symbols.** The sum of the first $n$ terms is the **harmonic number** $H_n$ ("H n"):

```math
H_n = 1 + \frac{1}{2} + \frac{1}{3} + \dots + \frac{1}{n} = \sum_{k=1}^{n} \frac{1}{k} \approx \ln n + 0.577
```

"Add up one over k, for k from 1 to n. The result is about the natural logarithm of n, plus 0.577." The number 0.5772... is always the same.
It is Euler's constant (also called the Euler–Mascheroni constant), written $\gamma$ ("gamma").

| $n$ | 4 | 10 | 100 | 1,000 | 100,000 | 1,000,000,000 |
|---|---|---|---|---|---|---|
| $H_n$ | 2.083 | 2.929 | 5.187 | 7.485 | 12.090 | 21.300 |
| $\ln n + 0.577$ | 1.963 | 2.880 | 5.182 | 7.485 | 12.090 | 21.300 |

Now the question. The cache answers $7.485 / 12.090 = 0.62$ of the views, **62%** with 1% of the products.

Ten times as many terms add only $\ln 10 = 2.3$ to the sum. So each time the cache becomes ten times larger, it gains about the same:
$2.3 / 12.09$, that is 19 percentage points.

![Bars above the curve 1/x with their corners moved to the left, and the share of views for five cache sizes](images/harmonic.svg)

**What to look at:** on the left, bar $k$ is 1 wide and $1/k$ high, and the orange corners are the parts of the bars above the curve. On the
right, the horizontal axis goes up in factors of 10, and the line is almost straight.

**Why it is true.** *First: the sum has no limit, but it is slow.* Leave the 1 alone. Cut the rest into blocks, each one twice as long as
the block before it:

$$1 \qquad \frac{1}{2} \qquad \frac{1}{3} + \frac{1}{4} \qquad \frac{1}{5} + \frac{1}{6} + \frac{1}{7} + \frac{1}{8} \qquad \dots$$

Look at the block from 1/5 to 1/8. Each of its four terms is at least 1/8, so the block is at least $4 \cdot \frac{1}{8} = \frac{1}{2}$.
Each term is less than 1/4, so the block is less than $4 \cdot \frac{1}{4} = 1$. This works for every block, because twice as many terms are
half as large. So each doubling of $n$ adds between 1/2 and 1. (The first blocks are 0.50, 0.58 and 0.63, later ones about $\ln 2 = 0.69$.)
You can double as often as you like, so the sum passes every number. But it only counts doublings, and a number that counts doublings is a
logarithm. Nicole Oresme found this proof around 1350.

*Second: where the 0.577 comes from.* Look at the left picture. All bars together have the area $H_n$. The area below the curve $1/x$, from
1 to the end of the last bar at $n + 1$, is $\ln(n + 1)$. (This fact is proved in
[Sums and integrals](../integrals/README.md#sums-and-integrals).) So $H_n$ is $\ln(n + 1)$ plus the orange corners. Move all corners to the
left, into the first square. They do not overlap, because corner $k$ takes exactly the heights from $1/(k+1)$ to $1/k$. So together they are
smaller than the square, which has the area 1. Every new bar adds a small corner. A number that only goes up and never passes 1 must settle
somewhere ([Monotone sequences and limits](#monotone-sequences-and-limits)). A computer finds where: at 0.5772. And for a large $n$ there is
no visible difference between $\ln(n + 1)$ and $\ln n$: it is $\ln(1 + 1/n)$, and that goes to $\ln 1 = 0$.

**Where 1/k comes from.** Popularity is only one source:

| What happens | Why 1/k | The sum |
|---|---|---|
| A cluster grows from 1 to $n$ buckets, one at a time. | With jump hashing a key moves into bucket number $k$ with probability $1/k$. | $H_n$ rounds of the loop on average: 7.5 for 1,000 buckets |
| Three disks fail at random moments, after 50 years on average. An old disk is as good as a new one ([no memory](../distributions/README.md#exponential-waiting-without-memory)), and nobody repairs them. | With three disks the first failure comes after 50/3 years on average. With two left, the next one takes 50/2 more, and the last one 50. | $50 \cdot H_3 = 91.7$ years on average until all are dead ([order statistics](../distributions/README.md#the-fastest-the-slowest-the-k-th)) |
| $N$ servers sit at random places on a hash ring. | Random arcs behave like these lifetimes. (We checked this by simulation and don't prove it here.) | On average the longest arc is $H_N$ times the mean arc: 2.93 times for 10 servers |
| A model gives the same weight to every character that it can see. | In row $k$ the previous character gets $1/k$. | $(H_{10} - 1)/9 = 0.21$ on average over the rows 2 to 10 |

**Steeper or flatter.** Often popularity falls like $1/k^\alpha$ with another exponent $\alpha$ ("alpha"). The sum is then called a
*generalised* harmonic number, $H(n, \alpha) = \sum_{k=1}^{n} k^{-\alpha}$. Use the blocks again. The next block has 2 times as many terms,
and each one is about $2^\alpha$ times smaller. So each block is about $2^{1 - \alpha}$ times the one before it. The blocks are a
*geometric* list!

| $\alpha$ | Ratio of the blocks | The sum | A cache of fixed size while the shop grows |
|---|---|---|---|
| 0.8 | 1.15 | no limit; grows like $n^{0.2} / 0.2$ | loses quickly: 1,000 products answer 34% of the views among $10^5$, but only 5% among $10^9$ |
| 1 | 1 | no limit; grows like $\ln n$ | loses slowly: 62%, then 35% |
| 1.2 | 0.87 | never passes 5.6 | hardly loses: at least 77%, however large the shop is |

In general, for $0 < \alpha < 1$ the sum grows like $n^{1 - \alpha} / (1 - \alpha)$. That is the area under the curve $1/x^\alpha$ from 0 to $n$
([Sums and integrals](../integrals/README.md#sums-and-integrals)).

**Careful.** *"The terms go to 0, so the sum settles."* Here the terms go to 0, and still the sum passes every number: it passes 10 after
12,367 terms and 20 after 272 million. It is not enough that the terms shrink. They must shrink fast enough, for example by a fixed factor
as in the last lesson.

**Your turn.** A news feed has $10^8$ posts with the popularity pattern of the shop. Which share of all reads goes to the one most popular
post? (You need $\ln 10^8 = 18.4$.)

<details><summary>Answer</summary>

The best post has the weight 1. All posts together weigh $18.4 + 0.6 = 19.0$. So the best post gets $1/19$ of all reads, about 5%. One post
lives on one server, so adding servers does not help: one key cannot be split by hashing.

</details>

**Where it is used.**
[caching: the hit ratio of a cache for the top keys](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget) ·
[partitioning: rounds of the loop in jump hash](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#52-jump-consistent-hash) ·
[partitioning: the longest arc of a ring](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#4-consistent-hashing-the-ring-and-virtual-nodes) ·
[transformer: equal attention would give 21% to the previous character](https://github.com/aman1117/ml/blob/main/transformer/README.md#3-self-attention-with-the-causal-mask) ·
[probabilistic: random numbers for a sample from a stream](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#9-sampling-a-stream)

---

## Recurrences and fixed points

**The question.** One cell of an LSTM, a network with a memory, keeps 90% of its old value in every step and adds 0.2. It starts at 0. After
1,000 steps it has received $1000 \cdot 0.2 = 200$ in total. Is its value now about 200, about 20 or about 2?

**Small example.** Follow the cell for three steps:

- $0.9 \cdot 0 + 0.2 = 0.2$
- $0.9 \cdot 0.2 + 0.2 = 0.38$
- $0.9 \cdot 0.38 + 0.2 = 0.542$

After 10 steps it is at 1.30, after 50 steps at 1.99, and it never passes 2. Why 2? At the value 2 the cell loses 10% of 2, that is 0.2, and
it gets 0.2. Loss and gain are equal, so nothing changes any more. A cell that starts at 5 goes to 2 as well, from above: 4.7, 4.43, 4.187
and so on.

**In symbols.** A rule that makes the next value from the last one is called a **recurrence**: $x_{t+1} = f(x_t)$, "the next x is f of the
last x". In C++ it is a loop with `x = f(x);`. A value that the rule does not change is a **fixed point** or a **steady state**. We write it
$x^\ast$ ("x star"), and $x^\ast = f(x^\ast)$. The most useful rule keeps a part $a$ of the old value and adds $b$. It is called a
**linear recurrence**:

```math
\begin{aligned}
x_{t+1} &= a\,x_t + b && \text{the rule: keep } a = 0.9, \text{ add } b = 0.2 \\
x^\ast &= \frac{b}{1 - a} && \text{the fixed point: } 0.2 / 0.1 = 2 \\
x_t - x^\ast &= a^t \,(x_0 - x^\ast) && \text{the distance to it after } t \text{ steps}
\end{aligned}
```

To find a fixed point, write the same letter on both sides and solve: $x = 0.9x + 0.2$, so $0.1x = 0.2$ and $x = 2$. The third line says
that the *distance* to the fixed point is multiplied by $a$ in every step. At the start it is $0 - 2 = -2$. After 10 steps it is
$-2 \cdot 0.9^{10} = -0.70$, so the cell is at 1.30.

**Why it is true.** The fixed point obeys the rule, too: $x^\ast = a x^\ast + b$. Subtract this line from $x_{t+1} = a x_t + b$. The $b$
cancels:

$$x_{t+1} - x^\ast = a \cdot (x_t - x^\ast)$$

So one step multiplies the distance by $a$, and $t$ steps multiply it by $a^t$. The factor $a$ alone decides where the loop ends:

| $a$ | The distance to the fixed point | The values |
|---|---|---|
| from 0 up to, but without, 1 | shrinks (for 0 it is gone after one step) | settle at $x^\ast$ |
| between −1 and 0 | shrinks, and changes its side in every step | jump around $x^\ast$ and settle there |
| exactly 1 | there is no fixed point (if $b$ is not 0) | grow by $b$ per step: an [arithmetic sequence](#adding-1--2----n) |
| exactly −1 | stays the same, and changes its side in every step | jump between two values for ever |
| above 1 or below −1 | grows | run away |

One start is special: a loop that starts exactly *at* the fixed point stays there, whatever $a$ is. Its distance is 0, and 0 times $a$ is 0.

![Three starts that end at 2, and three factors with the same start](images/fixed_point.svg)

**What to look at:** on the left, the start does not matter: all three cells end at 2. On the right, everything is the same except the
factor. 0.9, 1 and 1.1 look almost equal, but only one of them settles.

There is a second proof, called **unrolling**: put the rule into itself.

$$x_3 = a x_2 + b = a (a x_1 + b) + b = a \big( a (a x_0 + b) + b \big) + b = a^3 x_0 + b \cdot (1 + a + a^2)$$

If $a$ lies between −1 and 1, the start fades like $a^t$, and what remains is a [geometric sum](#geometric-sums): $b$ times
$\frac{1}{1 - a}$. You also see what the cell remembers: an input from $k$ steps ago still counts with the weight $a^k$. All these weights
together are $\frac{1}{1 - a} = 10$, as if the last 10 inputs counted fully and the older ones not at all. So people say that the cell
remembers about 10 steps.

*Retries are a recurrence, too.* The calls of this second are 1000 new ones plus 20% of the calls of the last second. So $x = 1000 + 0.2x$,
and the load settles at 1250. Watch it with `./run sequences_sums/retry_load --tries 0`.

**Folds: a rule that also reads something.** Often every step reads a new input $e_t$: new state = f(old state, next event).

$$s_t = f(s_{t-1}, e_t)$$

A recurrent network works like this: it makes its new memory from the old memory and the next word. A bank account does, too. Start at 0 and
read +100, −80, +50. The balance is 100, then 20, then 70. Programmers call this a **fold** or a *reduce*. In C++ it is
`std::accumulate(events.begin(), events.end(), start, f)`, and written out it is $f(f(f(s_0, e_1), e_2), e_3)$: the function is applied to
its own result again and again.

This has a strong consequence: **the list of events is enough.** Everybody who replays the same list from the same start with the same $f$
gets the same state. But $f$ must use nothing else: no clock and no random numbers. So a database can rebuild a table from its log, a stock
exchange its order book, and copies of a server stay equal. To save time with 5,000 events, keep the state after event 4,990 (a *snapshot*)
and replay only the last ten. In general the order of the events matters. When it does not matter is the question of
[Commutative, associative, idempotent](../sets_orders/README.md#commutative-associative-idempotent).

**A list that reads itself.** A language model reads all tokens so far, writes one more, and appends it to its own input. The word for this
is **autoregressive**. The second token cannot be calculated before the first one is known. That is why a server normally needs one run of
the model for every new token. (The guesses of a small model in [Geometric sums](#geometric-sums) are a way around this.) A *definition* can
use itself, too: in a tokenizer, a token is either one byte or two older tokens glued together. This is called a **recursive definition**.
It works because every step goes back to something smaller, and single bytes are the end.

**No formula?** Most recurrences have no short formula for step $t$. Then just run the loop. An example is a call centre with $k$ operators.
Calls come at random, and a caller who finds all operators busy hangs up. The probability of that is calculated by adding one operator at a
time: $B_k = \frac{w B_{k-1}}{k + w B_{k-1}}$, starting with $B_0 = 1$. Here $w$ is the work that arrives: calls per minute times minutes
per call. (The lesson [Many servers and pooling](../queueing/README.md#many-servers-and-pooling) explains it and writes $a$ for $w$.)

**Careful.** *"There is a fixed point, so the loop ends there."* A retry budget lets each service in a chain send at most $1.1 c + 10$ calls
when it gets $c$ calls. The fixed point is −100. But 1000 calls become 1110, 1231, 1364, 1511 and 1672 after five services. The factor 1.1
is above 1, so every step leads *away* from the fixed point.

And a warning about words: the *folds* of "5-fold cross-validation" are something else. There a fold is one of five equal parts of the data
([Overfitting and honest tests](../metrics/README.md#overfitting-and-honest-tests)).

**Your turn.** A table holds login sessions. Every hour 20% of them expire and 500 new ones come in. The table is empty now. How many
sessions are there after three hours, and how many in the long run?

<details><summary>Answer</summary>

After one hour 500. Then $0.8 \cdot 500 + 500 = 900$, then $0.8 \cdot 900 + 500 = 1220$. In the long run $x = 0.8x + 500$, so $0.2x = 500$
and $x = 2500$.

Check with the distance: it starts at −2500, and after three hours it is $-2500 \cdot 0.8^3 = -1280$. And $2500 - 1280 = 1220$.

</details>

**Where it is used.**
[lstm: keep a part of the memory and add something](https://github.com/aman1117/ml/blob/main/lstm/README.md#2-the-core-idea-a-separate-memory-with-an-additive-update) ·
[rnn: the memory after every character](https://github.com/aman1117/ml/blob/main/rnn/README.md#2-the-equations) ·
[reliability: a retry budget through five services](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[architecture: the balance is a fold over all events](https://github.com/aman1117/system-design/blob/main/architecture/README.md#5-event-sourcing-and-cqrs-from-scratch) ·
[estimation: Erlang's formula, one server at a time](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins)

---

## Differences and running totals

**The question.** A server counts its requests in one number that goes up by 1 with every request. A dashboard shows "requests in the last
two hours" as *last value minus first value*: 252,232. In truth there were 721,112. Nobody counted wrong. What happened? And can you still
get the right number from the same counter values?

**Small example.** Read the counter every 15 seconds: 100, 130, 170, 20, 50. Look at the **differences** between neighbours: +30, +40, −150,
+30.

A count of requests cannot go down. So between 170 and 20 the server was restarted, and its counter began again at 0. Since then it has
counted 20 requests. Replace −150 by +20 and add: $30 + 40 + 20 + 30 = 120$ requests. "Last minus first" gives $50 - 100 = -50$.

![A counter with a restart, and the added differences](images/counter.svg)

**What to look at:** the blue counter falls at the restart. The green line is built from the differences, and it does not notice. The
dashboard of the question had three restarts in two hours. Differences give 718,395, almost the truth. Only the requests between the last
reading and each crash are lost, so 120 is "at least 120". Read often: if the new counter has already passed the old value at the next
reading, you see no fall and miss the restart.

**In symbols.** Take a list $x_1, x_2, x_3, \dots$ (A counter also has a reading before the first step. Call it $x_0$, here 100.) There are
two opposite operations:

- The **difference** $d_i = x_i - x_{i-1}$ says how much was added in step $i$.
- The **running total** $P_j = x_1 + x_2 + \dots + x_j$ says how much has come in up to step $j$, with $P_0 = 0$. Other names are
  *cumulative sum* and *prefix sum*.

Take the requests per minute 3, 1, 4, 1, 5, 9, 2, 6:

| $j$ | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|---|
| $x_j$ | | 3 | 1 | 4 | 1 | 5 | 9 | 2 | 6 |
| $P_j$ | 0 | 3 | 4 | **8** | 9 | 14 | **23** | 25 | 31 |

Two rules make them useful:

```math
\begin{aligned}
(x_1 - x_0) + (x_2 - x_1) + \dots + (x_n - x_{n-1}) &= x_n - x_0 && \text{all differences together: last minus first} \\
x_{a+1} + x_{a+2} + \dots + x_b &= P_b - P_a && \text{any window: one subtraction}
\end{aligned}
```

The minutes 4 to 6 had $1 + 5 + 9 = 15$ requests. With the table: $a = 3$, $b = 6$, and $P_6 - P_3 = 23 - 8 = 15$.

![Requests per minute above their running total, with the window from minute 4 to 6](images/running_total.svg)

**What to look at:** the orange bars above and the orange arrow below are the same 15 requests.

**Why it is true.** *The first rule.* Take a counter without a restart: 100, 130, 170, 190. The differences are
$(130 - 100) + (170 - 130) + (190 - 170)$. Every number in the middle appears twice: with a plus where one step ends, and with a minus where
the next step starts. So it cancels. Only the last and the first number are left: $190 - 100 = 90$. This is a **telescoping sum**, named
after the old telescopes whose tubes slide into each other. The trick of the [geometric sum](#geometric-sums) was a telescope, too.

*The second rule.* $P_6$ contains the minutes 1 to 6, and $P_3$ contains the minutes 1 to 3. Subtract, and the minutes 1 to 3 cancel. The
minutes 4 to 6 are left. Nothing in this argument depends on the numbers 3 and 6.

So the two operations undo each other. They are for lists what the derivative and the integral are for curves
([Undoing the derivative](../integrals/README.md#undoing-the-derivative)). In C++, `std::partial_sum` makes a running total (without the 0
at the start), and `std::adjacent_difference` undoes it.

*What do you save?* A month has 43,200 minutes. A program that checks an error budget looks at many windows in that month. With a running
total every window costs one subtraction, whether it is five minutes or three days long.

**Moving sums.** "The last five minutes", refreshed every minute, is a window that moves. Add the new value and drop the oldest one:

$$S_t = S_{t-1} + x_t - x_{t-5}$$

Divide by 5, and you have a moving average. "10 of the last 20 calls failed" is a moving average as well: write 1 for a failed call and 0
for a good one. You have to store the values inside the window, so people keep small buckets: two minutes that are refreshed every 10
seconds need 12 buckets.

![One bad day in a moving sum of 28 days](images/moving_sum.svg)

**What to look at:** a moving sum has a hard edge. One bad day counts fully for 28 days, and then it disappears in one step. An
[exponential average](../statistics/README.md#moving-and-exponential-averages) forgets slowly instead.

**Differences of differences.** A server reports its numbers at 100, 110, 120 and 131 seconds. The differences are 10, 10, 11. *Their*
differences are 0 and 1. A regular clock gives almost only zeros here, and zeros need almost no space. (An
[arithmetic sequence](#adding-1--2----n) has the same difference everywhere, so all its second differences are 0.) Databases for metrics
store times in this way. With a similar trick for the values, Facebook's Gorilla needed 1.37 bytes per point on average instead of 16.

**Things that come and go.** Give every change a sign and add: the balance now is the balance at the start, plus everything that came in,
minus everything that went out.

- *Tokens.* A rate limiter has 20 tokens left. In one second it gets 100 new ones and the client uses 60, so $20 + 100 - 60 = 60$ are left
  (never more than its limit). See [Rate limits and bursts](../queueing/README.md#rate-limits-and-bursts).
- *A cursor* stands at position 118 of a shared text. Somebody inserts 2 characters before it, and it moves to 120. Somebody deletes 5
  characters before it, and it moves to 115.
- *A page* that is read with `OFFSET` is shifted by the rows inserted before it, minus the rows deleted before it. Above 0 you see rows
  twice, below 0 you miss some.
- *A file* is cut into blocks of a fixed size. One byte inserted at the start moves every later byte by one place, so in general every block
  changes.

**Careful.** *"I add the counters of all servers, and then I look for restarts."* Server A shows 100, 130, 20, so it restarted once. Server
B shows 500, 560, 640. A got 50 requests and B got 140, together 190. But the added counters are 600, 690, 660. The fall by 30 looks as if
everything had restarted, and +660 is counted: 750 requests in total. So take the differences of each server first, and add them afterwards.

**Your turn.** Orders per hour: 4, 7, 2, 9, 5. Make the running total. Then use it to find the number of orders in the hours 2 to 4.

<details><summary>Answer</summary>

The running total is 0, 4, 11, 13, 22, 27. The hours 2 to 4 had $P_4 - P_1 = 22 - 4 = 18$ orders. Check: $7 + 2 + 9 = 18$.

The typical mistake is $P_4 - P_2 = 11$. That drops hour 2 as well ([Fenceposts and windows](../counting/README.md#fenceposts-and-windows)).

</details>

**Where it is used.**
[observability: a counter that restarted three times](https://github.com/aman1117/system-design/blob/main/observability/README.md#3-metric-types-and-the-math-they-allow) ·
[storage engines: regular times need almost no space](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#12-indexes-beyond-the-b-tree-and-compression) ·
[fraud detection: attempts in the last 10 minutes, in buckets](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#61-the-online-feature-store-velocity-counters-over-sliding-windows) ·
[collaborative editor: where a cursor goes](https://github.com/aman1117/system-design/blob/main/interviews/20-collaborative-editor.md#64-presence-cursors-and-fan-out) ·
[principal: the month in which building beats buying](https://github.com/aman1117/system-design/blob/main/principal/README.md#10-cost-modelling-and-tco)

---

## Monotone sequences and limits

**The question.** A cache holds the profile of a user. The database sends it every change, but the network mixes the messages up and sends
some of them twice. The cache receives version 1, then 3, 2, 4, and 3 again. At the end it must hold version 4. It cannot ask the database,
and it does not want to store old messages. What is the least it has to remember?

**Small example.** One number is enough: the largest version so far. A message is taken only if its version is larger.

| version that arrives | 1 | 3 | 2 | 4 | 3 |
|---|---|---|---|---|---|
| largest so far | 1 | 3 | 3 | 4 | 4 |
| | take it | take it | too old | take it | too old |

Shuffle the messages as you like. At the end the number is always 4, and version 4 was taken.

**In symbols.** A sequence is **monotone** (or *monotonic*) if it never turns around. (It may also only go down. Here we need the ones that go
up.)

- *Never down:* $x_{t+1} \ge x_t$, for example 1, 3, 3, 4, 4.
- *Always up:* $x_{t+1} > x_t$, for example 1, 2, 3, 4. This is called **strictly increasing**. Version numbers are made like this: plus 1
  for every change.

The second row of the table is a **running maximum**: $M_t = \max(M_{t-1}, x_t)$, "the larger one of the old maximum and the new value".

**Why it is true** that one number is enough:

1. $M$ never goes down, because the larger one of $M$ and something else is at least $M$. (It starts at 0, below every version.)
2. So "too old" is final. If $v \le M$ today, then $v \le M$ for ever. The cache never regrets a decision.
3. The newest version is larger than all the others. So when it arrives for the first time, it is larger than $M$, and it is taken. After
   that nothing is larger than $M$.

Point 2 is why systems love numbers that only go up: **old news about them stays true.** Somebody told you an hour ago that the version is
at least 7. It is still at least 7. An hour-old message about the length of a queue tells you almost nothing about now.

| The number that only goes up | What it decides |
|---|---|
| the term of a Raft leader | a message with a lower term comes from a leader that was replaced |
| the request number of a client | not larger than the last one: this request is a repetition |
| the number that comes with a lock (a *fencing token*) | the storage refuses a smaller number: that lock has expired |
| the version of a row | a change from A to B and back to A looks like no change, but the version went up by 2 |
| the offset in a log | it is never used again, so it always names the same record |

**Numbers without gaps** say even more. After 57 comes 58. If 60 comes, two messages are missing. And if the last message is number 60 and
you have read up to 52, there are $60 - 52 = 8$ unread ones. Nobody has to count them.

**A promise that only grows: the watermark.** A job counts clicks in windows of 5 seconds. The clicks come late and mixed up. Their times
are 2, 5, 4, 9, 7, 3, 12 and 10 seconds. When may the job close the window from 0 to 5 and publish the count? It can never be sure. A file
has a last line, but a stream has none. So the job decides to wait 3 seconds. Its **watermark** is the newest time so far, minus 3. It
promises: "every click that still comes is at least this new". When the watermark reaches the end of a window, the window is closed. After
the click from second 9 the watermark is 6, so the window from 0 to 5 closes.

![Clicks, the newest time so far and the watermark](images/watermark.svg)

**What to look at:** the dots jump, the blue line (a running maximum) only goes up. The green watermark follows 3 seconds behind it, so it
only goes up, too. That is why a closed window never has to be opened again.

The promise can be broken: the click from second 3 came too late. If the job waits longer, it loses fewer clicks, but every count comes
later. Try it: `./run sequences_sums/watermark --wait 0.5`. A job with several inputs uses the smallest of their watermarks, because only
that one is a safe [lower bound](../logic_proof/README.md#bounds) for all of them.

**How mixed up is a list?** Count the **descents**, the places where a number is followed by a smaller one. The versions 1, 3, 2, 4, 3 have
two. A monotone list has none. Ids that many machines make at the same time are often *k-sorted*: no id is more than $k$ places (or $k$
milliseconds) away from where it belongs. That is good enough for an index, but it does not prove who was first. And after a crash, a
database must hold a **prefix** of its writes: the first $j$ of them, never number 8 without number 7.

**Does it settle?** Now a sequence that goes up in smaller and smaller steps. When $W$ GPUs add up their gradients in a ring, each one sends
$2(W - 1)/W$ times its own data. That is 1 for two GPUs, 1.5 for four, 1.75 for eight and 1.98 for 128. It never reaches 2, but the distance
to 2 is exactly $2/W$, and that becomes as small as you like. We say that the **limit** is 2:

```math
\lim_{n \to \infty} x_n = L
```

"The limit of x n, as n goes to infinity, is L." It means: *name any distance, however small. From some n on, all terms are closer to L than
that.* For the distance 0.1, all rings with more than 20 GPUs are close enough.

![A sequence that enters a band around its limit, and two sums that only go up](images/limits.svg)

**What to look at:** on the left, the dots enter the green band and never leave it. A narrower band only moves the dotted line to the right.
On the right, two sums go up in smaller and smaller steps. One has a ceiling, the other one has none.

*How do you find a limit?* Ask what is left when $n$ is huge. Say that 5% of the work can only be done by one server at a time. Then $n$
servers are $\frac{n}{1 + 0.05 (n - 1)}$ times as fast as one. Divide the top and the bottom by $n$: $\frac{1}{1/n + 0.05 (1 - 1/n)}$. For a
huge $n$ both $1/n$ are almost 0, and $1/0.05 = 20$ is left. A million servers are not even 20 times as fast. And $e^{-\infty} = 0$ is short
for a limit, too: $e^{-x}$ comes as close to 0 as you like when $x$ grows. That is how attention hides a word: a score of minus infinity
gives it the weight 0. [Limits](../derivatives/README.md#limits) has more.

**Why must it settle?** This is the most useful fact about such lists:

> **A sequence that never goes down and never passes some ceiling has a limit.**

Proof with the list 1, 1.5, 1.75, 1.875, ..., which never reaches 2. (If a list has negative numbers, first add one large number to all of
them. That moves the limit, and nothing else.) Write the numbers as decimals and look at the whole number before the point. It can never go
down, and it cannot pass 2. So it changes only a few times, and then it is fixed for ever. From that moment on, look at the
first digit after the point. It cannot go down any more either, because everything before it is fixed. It cannot pass 9. So at some moment
it is fixed, too. Then comes the second digit, and so on. One digit after the other freezes, from left to right. The frozen digits spell the
limit: when three digits after the point are frozen, all later numbers are at most 0.001 away from it, and so on. (Here the digits are
1.999..., which is another way to write 2.)

This fact gave us the area 0.577 in [Harmonic sums](#harmonic-sums), and it gives the number
[e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm).

**Careful.** Three wrong ideas:

- *"It only goes up, so it goes to infinity."* Not if there is a ceiling.
- *"The steps get smaller and smaller, so it settles."* Not without a ceiling: look at 1 + 1/2 + 1/3 + ... in the picture.
- *"Time only goes up, so the clock is a good version number."* Time does, but clocks are corrected, and then they can jump back. In C++
  `std::chrono::system_clock` may go back. `std::chrono::steady_clock` never does, but its values mean nothing on another machine. Use a
  counter.

**Your turn.** Events arrive with these times (in seconds): 10, 14, 12, 19, 16, 23. The job waits 5 seconds. (a) What is the watermark after
each event? (b) After which event does the window from 10 to 15 close? (c) How many descents are there?

<details><summary>Answer</summary>

(a) The newest time so far is 10, 14, 14, 19, 19, 23. The watermark is 5 less: 5, 9, 9, 14, 14, 18.

(b) After the event of second 23. There the watermark jumps from 14 to 18 and passes 15. The event of second 12 came before that, so it is
counted.

(c) Two: from 14 to 12, and from 19 to 16.

</details>

**Where it is used.**
[stream processing: when is a window complete?](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#9-watermarks-when-is-a-window-complete) ·
[consensus: terms tell an old leader that it was replaced](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election) ·
[messaging: sequence numbers stop duplicates](https://github.com/aman1117/system-design/blob/main/messaging/README.md#10-the-idempotent-producer-retries-without-duplicates) ·
[architecture: old copies cannot overwrite new rows](https://github.com/aman1117/system-design/blob/main/architecture/README.md#12-migrations-strangler-fig-expandcontract-and-dual-writes-vs-cdc) ·
[distributed: what each GPU sends in a ring](https://github.com/aman1117/ml/blob/main/distributed/README.md#7-data-parallelism-and-the-ring-all-reduce)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "Twice the steps, twice the cost." | 1 + ... + 10 = 55, but 1 + ... + 20 = 210. | If every step repeats all earlier ones, the cost grows with the square. |
| "20% failures are 20% more load." | The retries fail, too: 200, 40, 8, ... | $\frac{1}{1 - p}$ calls per request, if nobody gives up. |
| "A sum without an end is infinite." | 1 + 1/2 + 1/4 + ... never passes 2. | It has a limit if the ratio lies between −1 and 1. |
| "The terms go to 0, so the sum settles." | 1 + 1/2 + 1/3 + ... passes every number. | The terms must shrink fast enough. |
| "It has a fixed point, so it ends there." | $1.1x + 10$ runs away from its fixed point. | The factor must lie between −1 and 1. |
| "Last value minus first value is the increase." | After a restart the counter begins again at 0. | Add the differences, and count a fall as a restart. |
| "The clock only goes up." | Clocks are corrected and can jump back. | Compare version numbers. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* Eleven waits double: 1, 2, 4, ..., 1024 seconds. The first missing wait is 2048. So all waits together take
(2048 − 1) / (2 − 1) = … seconds.

<details><summary>Answer</summary>

2047 seconds, about 34 minutes.

</details>

**2.** *(Finish the last two steps.)* The prompt of an agent grows by 500 tokens in every step: 500, 1000, 1500, ..., 10,000. These are 20
prompts. The average of the first and the last one is … tokens. So all prompts together have … tokens.

<details><summary>Answer</summary>

$(500 + 10{,}000) / 2 = 5250$ tokens on average, so $20 \cdot 5250 = 105{,}000$ tokens. If every step sent only its new part, it would be
10,000.

</details>

**3.** At the full minutes a counter shows 900, 960, 40, 100, 30, 90. How many requests came in, at least? And how often did the server
restart, at least?

<details><summary>Answer</summary>

The differences are +60, then a fall (count 40), +60, another fall (count 30), +60. Together at least $60 + 40 + 60 + 30 + 60 = 250$ requests
and at least two restarts. "Last minus first" would say −810.

</details>

**4.** Gradient descent changes a weight $w$ to $w - \eta \cdot 10 w$ in every step. It starts at $w = 1$. What happens for the learning
rate $\eta = 0.15$, and what for $\eta = 0.21$?

<details><summary>Answer</summary>

The rule is $w \to (1 - 10 \eta) \cdot w$, a recurrence with the fixed point 0. For 0.15 the factor is −0.5: 1, −0.5, 0.25, −0.125. The
weight jumps from side to side and settles at 0. For 0.21 the factor is −1.1: 1, −1.1, 1.21, −1.331. It explodes. See
[Gradient descent and the step size](../optimization/README.md#gradient-descent-and-the-step-size).

</details>

**5.** *(You need [Minimum, maximum and clamping](../functions/README.md#minimum-maximum-and-clamping).)* A client waits $\min(60, 2^k)$
seconds before retry number $k = 0, 1, 2, \dots, 9$. How long do these ten waits take together?

<details><summary>Answer</summary>

Without the limit: 1, 2, 4, 8, 16, 32, 64, ... The first six stay below 60 and add up to $64 - 1 = 63$ seconds. The other four are cut to
60, so 240 seconds. Together 303 seconds, about five minutes.

</details>

**6.** A storage tree has many levels, and every level is 4 times as large as the level above it. How many times as large as its last level is
the whole tree? Which share of the data is in the last level?

<details><summary>Answer</summary>

Start at the last level and go up: $1 + \frac{1}{4} + \frac{1}{16} + \dots = \frac{1}{1 - 1/4} = \frac{4}{3}$, so 1.33 times. The last level
holds $3/4$, that is 75%.

</details>

**7.** *(You need [Logarithms](../exponents_logs/README.md#logarithms).)* An exponential average keeps 90% of its old value in every step.
After how many steps has it forgotten 99% of the value it started with?

<details><summary>Answer</summary>

After $n$ steps $0.9^n$ of the start is left. Solve $0.9^n = 0.01$: $n = \ln 0.01 / \ln 0.9 = 43.7$, so 44 steps.

</details>

**8.** *(You need [Units and conversions](../units/README.md#units-and-conversions).)* A new TCP connection sends 14,600 bytes in its first
round trip and twice as much in each later one. A round trip takes 50 ms. How long does a file of 1 MB take? (Don't count the time to open
the connection.)

<details><summary>Answer</summary>

The file is $1{,}000{,}000 / 14{,}600 = 68.5$ times as large as the first load. After 6 round trips $1 + 2 + 4 + \dots + 32 = 63$ such loads
have arrived, after 7 round trips 127. So it takes 7 round trips, $7 \cdot 50 = 350$ ms. More bandwidth would not help: the time is spent
waiting.

</details>

**9.** A dashboard shows the slowest request of the day so far. A million requests come in a random order. How often does the displayed
number change, on average?

<details><summary>Answer</summary>

Look at request number $k$. It changes the display if it is the slowest of the first $k$. Each of these $k$ requests is equally likely to be
the slowest, so the probability is $1/k$. Add up the probabilities
([Linearity of expectation](../expectation/README.md#linearity-of-expectation)): $H_{1{,}000{,}000} \approx 13.8 + 0.6 = 14.4$. Only 14
changes in a million requests.

</details>

**10.** A job reads two partitions and counts per minute. The newest event of partition A is from 12:05:30, the newest one of B is from
12:04:10. The job waits 20 seconds. Which minutes are complete? What happens if B becomes silent?

<details><summary>Answer</summary>

The two watermarks are 12:05:10 and 12:03:50. The job uses the smaller one, 12:03:50. So all minutes up to 12:03 are complete, but the
minute from 12:03 to 12:04 is not. If B becomes silent, its watermark stops, and no window closes any more. That is why real systems ignore
an input that has been silent for some time.

</details>

**11.** *(Explain it.)* A colleague says: "Our error rate went from 1% to 50%, and at the same moment the traffic doubled. Somebody is
attacking us!" Answer in three sentences.

<details><summary>One possible answer</summary>

The extra traffic is our own. When half of the calls fail and clients try again until it works, every request needs $1/(1 - 0.5) = 2$ calls
instead of 1.01. A budget for retries, for example 10% of the normal calls, would limit the load to 1.1 times.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Why is paging with OFFSET bad for a full export? Give the formula.</summary>

Page $k$ reads $k$ pages of rows and throws $k - 1$ of them away. With $N$ rows and $L$ rows per page the sum is $L + 2L + \dots + N$: that
is $N/L$ numbers with the average $(L + N)/2$, about $N^2 / (2L)$ rows. For 10,000 rows in pages of 20 the database reads 2.5 million rows.
Remember the last key instead of the position, and every page costs the same.

</details>

<details><summary>2. Derive the sum 1 + r + r² + … with n terms. When may you use 1/(1 − r)?</summary>

Multiply the sum $S$ by $r$: every term becomes the next one. Subtract: everything in the middle cancels, and $S - rS = 1 - r^n$. So
$S = (1 - r^n)/(1 - r)$. If $r$ lies between −1 and 1, $r^n$ goes to 0, and the endless sum is $1/(1 - r)$. For $r = 1$ the sum is $n$. For
$r \ge 1$ the sums grow without limit, and for $r \le -1$ they jump up and down and never settle.

</details>

<details><summary>3. The failure rate of a service goes from 1% to 50%. What happens to its load, and what do you do?</summary>

With endless retries the load goes from 1.01 to 2 times the normal load, with at most three tries to 1.75 times. In practice it is worse,
because more load causes more failures: a loop. Limit the retries with a budget, for example 10%, retry in one place only, and add random
delays so that the clients do not come back together.

</details>

<details><summary>4. Why does the last level of an LSM-tree hold about 90% of the data?</summary>

Every level is 10 times as large as the one above it. Seen from the last level the sizes are 1, 1/10, 1/100 and so on. Their sum is
$1/(1 - 1/10) = 10/9$, and the last level is 1 of that: 90%. So all other levels cost only 11% more space.

</details>

<details><summary>5. A cache for 1% of the keys answers 62% of the requests. How is that possible, and what happens when the number of keys grows?</summary>

The popularity follows Zipf's law: key number $k$ gets $1/k$ of the views of the best key. The top 1,000 of 100,000 keys have
$H_{1000} / H_{100000} = 7.49 / 12.09$ of all views. When the number of keys grows, the upper sum stays the same and the lower one grows
like a logarithm. So the hit ratio falls slowly, although nobody changed the code: 35% with a billion keys.

</details>

<details><summary>6. What is a fixed point, and when does a system really end there?</summary>

A value that the update rule does not change: $x = f(x)$. For $x \to ax + b$ it is $b/(1 - a)$, the point where the loss equals the gain.
Every step multiplies the distance to it by $a$. So the system goes there if $a$ lies between −1 and 1. For $a > 1$ or $a < -1$ it runs away,
although the fixed point exists.

</details>

<details><summary>7. A graph "requests per hour" shows a negative number. What happened, and how do you fix it?</summary>

The process restarted and its counter began again at 0, so "last minus first" is wrong. Add the differences of neighbouring readings. A fall
means a restart, and then the new reading itself is the increase. Do this for each server first, and add the servers afterwards, because in
a sum of counters one restart hides in the growth of the others.

</details>

<details><summary>8. What is a watermark, and why must it never go down?</summary>

A promise of a stream job: "all events that still come are at least this new". Usually it is the newest event time so far minus a waiting
time. A running maximum minus a constant only goes up. So a window that was closed and published stays closed. A longer wait loses fewer
late events but delays every result.

</details>

<details><summary>9. Why do distributed systems compare version numbers and not timestamps?</summary>

A version number only goes up, so "older than what I have" is final, in every order of arrival and also for repeated messages. Clocks of
different machines disagree, and a clock can jump back when it is corrected. Then a newer change can carry an older time and get lost.

</details>

## Resources

- [BetterExplained: Techniques for adding the numbers 1 to 100](https://betterexplained.com/articles/techniques-for-adding-the-numbers-1-to-100/):
  the first lesson again, in four different ways.
- [3Blue1Brown: What does it feel like to invent math?](https://www.youtube.com/watch?v=XFDM1ip5HdU): what it means that an endless sum has
  a value, in moving pictures. It also shows a strange kind of distance for which 1 + 2 + 4 + ... = −1 makes sense.
- [Mathematics for Computer Science](https://courses.csail.mit.edu/6.042/spring18/mcs.pdf) (MIT, free PDF), chapter 14: geometric and
  harmonic sums with full proofs, and a stack of books that hangs over the edge of a table.
- [AWS: Exponential Backoff and Jitter](https://aws.amazon.com/blogs/architecture/exponential-backoff-and-jitter/): the herd of the first
  lesson in a simulation, and how random delays break it up.
- [Streaming 102](https://www.oreilly.com/radar/the-world-beyond-batch-streaming-102/) by Tyler Akidau: watermarks with animated pictures.
- Next in this repo: [Counting](../counting/README.md), and [How fast is it? Counting work](../complexity/README.md) for what loops cost.
