# Functions and their shapes

A function is a machine: something goes in, one thing comes out, and the same input always gives the same output. Many formulas in both repos are one
of nine simple shapes, or two of them put together. If you can name the shape, you know what happens when the load doubles, and what happens at both
ends, before you calculate anything.

**After this module** you can read a sentence about a system or a model ("the work is shared by *n* machines", "everybody talks to everybody", "the
cache answers 95%"), say which curve describes it, and say what happens at both ends. You can also explain why a neural network needs a bend between
its layers, and why `tanh` is a good one for some jobs.

**Before you start:** you should be able to read a formula with letters
([Letters, subscripts and decorations](../notation/README.md#letters-subscripts-and-decorations)), know what a percentage point is
([Percent and percentage points](../notation/README.md#percent-and-percentage-points)), and calculate with rates
([Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate)). Quick test: 20 workers finish 2 tasks per minute each. If you see at
once that 600 tasks take 15 minutes, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [What a function is](#what-a-function-is) | Which rules can I repeat, chain and undo? |
| ★ [Straight lines](#straight-lines) | A fixed start plus the same for each one: which change helps whom? |
| ★ [Inverse proportion](#inverse-proportion) | Why does each further improvement save less than the one before? |
| ★ [Quadratic and power-law growth](#quadratic-and-power-law-growth) | What does "everybody with everybody" cost at twice the size? |
| ★ [Floor, ceiling and rounding](#floor-ceiling-and-rounding) | Why do 499 workers need as long as 334? |
| ★ [Minimum, maximum and clamping](#minimum-maximum-and-clamping) | Why does a queue grow although there is enough capacity in total? |
| [Curves that saturate or blow up](#curves-that-saturate-or-blow-up) | Why are 4 points of hit ratio worth a factor of 5? |
| [S-curves and non-linearity](#s-curves-and-non-linearity) | What does a bend add to a neural network, and why `tanh`? |
| ★ [Weighted averages and interpolation](#weighted-averages-and-interpolation) | Where between two values lies the average of a mix? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `shapes_visual.cpp` | **Step by step in your terminal:** a sentence about a real system, a moment to guess the shape, then the numbers. Press Enter for each step. |
| `which_shape.cpp` | Type in a few measurements. The program says which shape fits, and what each shape predicts far away from your points. |
| `one_bend.cpp` | Straight layers against one bend: 200,000 random networks try to get an alarm right, a number goes round in a loop, straight pieces copy a wave. |
| `shapes.hpp` | The shapes as C++ functions, one line each. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module functions`). |
| `functions_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** start with the overview below. Then read one lesson, cover the text, and do its *Your turn*. Run `./run functions/shapes_visual`
after the first three lessons, and `./run functions/one_bend` together with the lesson on S-curves. Do the [mixed practice](#mixed-practice) on
another day.

### The shapes at a glance

![Nine small curves, each with a sentence and a note at both ends](images/gallery.svg)

**What to look at:** only the two ends of each curve. They are the fastest way to tell shapes apart. A line and a square both grow, but only the line
keeps its pace. Saturation and an S-curve both end flat, but only the S-curve also *starts* flat.

| You read, hear or measure | Shape | The input doubles. The output … | Small end → large end |
|---|---|---|---|
| "a fixed start, then the same for each one" | [line](#straight-lines) $a + bx$ | adds $bx$ once more, $a$ stays | $a$ → grows for ever at the same pace |
| "a fixed amount of work is shared" | [inverse proportion](#inverse-proportion) $k/x$ | halves | explodes → close to 0, never 0 |
| "everybody with everybody" | [power](#quadratic-and-power-law-growth) $x^2$ | becomes 4 times as large | almost nothing → faster and faster |
| "only whole ones" | [staircase](#floor-ceiling-and-rounding) $\lceil x \rceil$ | about doubles, in jumps | 1 even for a tiny piece → climbs in jumps |
| "the slowest part decides" | [minimum](#minimum-maximum-and-clamping) $\min(bx, c)$ | doubles, until the limit is reached | a line → flat at $c$ |
| "the tenth one hardly helps" | [saturation](#curves-that-saturate-or-blow-up) $x/(x+k)$ | almost doubles at first, later hardly changes | almost a line → flat below a ceiling |
| "almost full" | [blow-up](#curves-that-saturate-or-blow-up) $1/(1-x)$ | doubles when the *gap* $1 - x$ halves | 1 → explodes at $x = 1$ |
| "a soft yes or no" | [S-curve](#s-curves-and-non-linearity) $\sigma(x)$, $\tanh(x)$ | reacts in the middle, not at the ends | flat → flat |
| "a mix of two" | [weighted average](#weighted-averages-and-interpolation) $a + t(b - a)$ | moves from $a$ towards $b$ as $t$ grows | all $a$ → all $b$ |

Two more shapes have their own module: "each step multiplies" is [exponential growth](../exponents_logs/README.md#exponential-growth), and "each
doubling adds the same" is a [logarithm](../exponents_logs/README.md#logarithms).

**How to use the table.** Say the sentence. Name the shape. Say both ends aloud. Only then calculate. If you have measurements instead of a sentence,
double the input and look at the factor of the output. Or let the program do it:

```bash
./run functions/which_shape --x 1 2 4 8 --y 12 6 3 1.5
```

---

## What a function is

**The question.** A database stores user number $k$ on server $k \bmod 2$: even numbers on server 0, odd numbers on server 1. You buy a third server
and change the rule to $k \bmod 3$. How many of the users must move to another server: a third, half, or more?

($k \bmod 3$, "k mod 3", is the remainder when you divide $k$ by 3:
[Remainders and modular arithmetic](../number_theory/README.md#remainders-and-modular-arithmetic).)

**Small example.** Write down both rules for the users 0 to 11:

| user $k$ | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| $k \bmod 2$ | 0 | 1 | 0 | 1 | 0 | 1 | 0 | 1 | 0 | 1 | 0 | 1 |
| $k \bmod 3$ | 0 | 1 | 2 | 0 | 1 | 2 | 0 | 1 | 2 | 0 | 1 | 2 |
| moves? | | | yes | yes | yes | yes | | | yes | yes | yes | yes |

8 of 12 users move: two thirds. But the new server needs only one third of the users. Now do the same job with *two* rules, one after the other. The
first rule never changes: user $k$ belongs to partition $k \bmod 6$. The second rule is a small table:

| partition | 0 | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| server, before | 0 | 1 | 0 | 1 | 0 | 1 |
| server, after | 0 | 1 | 0 | 1 | **2** | **2** |

User 7 is in partition $7 \bmod 6 = 1$, so on server 1, before and after. Only the users of the partitions 4 and 5 move: 4, 5, 10 and 11. That is 4 of
12, exactly the third that the new server needs, and now every server has 4 users.

**In symbols.** Every rule and every table above is a **function**: it gives each allowed input exactly one output, always the same one.

```math
f(k) = k \bmod 6 \qquad (g \circ f)(k) = g(f(k))
```

Read "f of k", and "g after f, of k". Here $f$ turns a user into a partition, and $g$ turns a partition into a server: $g(f(7)) = g(1) = 1$. Putting
one function behind another is called **composition**. A function does not need a formula. A table is a function, and so is a `std::map`. Even a log
of changes is one: it sends each key to the last value written for it
([log compaction](https://github.com/aman1117/system-design/blob/main/messaging/README.md#4-the-log-topics-partitions-offsets-segments-retention-compaction)
keeps exactly this).

| Word | Meaning | Example |
|---|---|---|
| **domain** | all allowed inputs | the users 0 to 11 |
| **range** (some books: *image*) | the outputs that occur | the partitions 0 to 5 |
| **many-to-one** | two inputs share an output | users 1 and 7 are both in partition 1 |
| **one-to-one** (injective) | different inputs give different outputs | user → e-mail address, if no two users share one |
| **onto** (surjective) | every possible output is used | no partition is empty |
| **bijection** | one-to-one and onto: a perfect pairing | token ↔ token id |
| **inverse** $f^{-1}$ ("f inverse") | the function that undoes $f$ | token id → token |
| **identity** | gives back its input | a hash that returns the number itself: a bad hash |
| **increasing** | a larger input never gives a smaller output, so the order is kept (**monotone** means: only up, or only down) | cache size → hits of an LRU cache |
| **deterministic** | the output depends on the inputs and on nothing else | not `rand()`, not `now()` |
| **interleaving** | two lists merged into one, each in its own order | a, b and x, y → a, x, y, b ([how many are there?](../counting/README.md#orders-permutations-and-factorials)) |

![Three diagrams with arrows: many-to-one, a bijection, and two arrows from one input](images/function.svg)

**What to look at:** try to follow the arrows backwards. On the left partition 1 does not know which user you came from. In the middle every arrow
works in both directions. On the right one call has two results, so `now()` is not a function of its (empty) input.

**Why it is true** that a function can be undone exactly when it is one-to-one. To undo means to read the table from the output back to the input. If
the users 1 and 7 share partition 1, then "which user is in partition 1?" has two answers, and a function may give only one. If no two inputs share an
output, every output points back to exactly one input, and the table read backwards is a function again. (It has an answer only for outputs that
occur: there is no token for an id that nobody gave away.)

For a chain, undo the *last* step first. You put on socks and then shoes; you take off the shoes first. Let $f(x) = x + 3$ and $g(x) = 2x$. Then 5
becomes 8 and then 16. The way back: $16 / 2 = 8$, then $8 - 3 = 5$. In letters, if both steps can be undone:

$$(g \circ f)^{-1} = f^{-1} \circ g^{-1} \quad \text{because} \quad f^{-1}(g^{-1}(g(f(x)))) = f^{-1}(f(x)) = x$$

**Careful.** *"A function in my program is a function."* Only if the same arguments always give the same result. `now()` and `rand()` have hidden
inputs: the clock and the state of the generator. This matters as soon as something runs twice, on a second replica or after a crash. The cure: make
the hidden input visible, and pass the time or the seed as an argument. A second trap: $f^{-1}(x)$ is not $1 / f(x)$. For $g(x) = 2x$ the inverse
gives $g^{-1}(6) = 3$, but $1 / g(6) = 1/12$.

**Your turn.** Let $f(x) = 2x + 3$ and $g(x) = x^2$. (a) Compute $g(f(1))$ and $f(g(1))$. (b) Find $f^{-1}(11)$. (c) Can $g$ be undone?

<details><summary>Answer</summary>

(a) $g(f(1)) = g(5) = 25$ and $f(g(1)) = f(1) = 5$. The order matters. (b) Undo the last step first: $11 - 3 = 8$, then $8 / 2 = 4$. (c) Not for all
numbers, because $g(2) = g(-2) = 4$. If you allow only $x \ge 0$, yes: the inverse is the square root. A smaller domain can make a function
one-to-one.

</details>

**Where it is used.**
[partitioning: keep "key → partition" and "partition → node" apart](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#1-why-partition-the-limits-of-one-machine) ·
[consensus: the same commands in the same order give the same state](https://github.com/aman1117/system-design/blob/main/consensus/README.md#1-why-consensus-one-decision-many-machines-any-of-them-may-fail) ·
[stream processing: a failed task may simply run again](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#3-fault-tolerance-by-re-execution-stragglers-and-backup-tasks) ·
[search: the index and the query must go through the same chain](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#2-text-analysis-tokenize-normalize-stem) ·
[tokenizer: decoding undoes encoding](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#4-encoding-and-decoding)

---

## Straight lines

**The question.** A page needs 5 round trips to the server, and the server works for 20 ms. For a user nearby a round trip takes 10 ms, for a user on
another continent 300 ms. You make the server twice as fast. How much faster does the page get for each of them?

**Small example.**

| Round trip | 5 round trips | + server | = page | with a server twice as fast | with 4 round trips |
|---|---|---|---|---|---|
| 10 ms | 50 ms | 20 ms | **70 ms** | 60 ms | 60 ms |
| 300 ms | 1,500 ms | 20 ms | **1,520 ms** | 1,510 ms | 1,220 ms |

The faster server saves 10 ms for everybody. The user nearby notices it (14%), the user far away does not (0.7%). One round trip less saves the far
user 300 ms.

**In symbols.** Call the round-trip time $x$ and the time of the page $y$:

```math
y = a + b x \qquad a = 20\ \text{ms}, \quad b = 5
```

"y is a plus b times x." The number $a$ is the **intercept**: the value at $x = 0$, the fixed part. The number $b$ is the **slope**: how much $y$
grows when $x$ grows by 1. A negative slope means that $y$ falls. The line $y = x$ (start 0, slope 1) is often drawn as a reference: on it the output
equals the input. You find the slope from any two points, as "change of y divided by change of x":

$$b = \frac{y_2 - y_1}{x_2 - x_1} = \frac{1520 - 70}{300 - 10} = \frac{1450}{290} = 5$$

![A line with intercept and slope triangle, and three lines for three versions of the page](images/lines.svg)

**What to look at:** on the left the intercept (green) is where the line starts, and the slope (orange) is how steep it is. On the right a faster
server moves the whole line down by 10 ms. One round trip less makes the line flatter, and that helps more the farther away you are.

**Both ends.** At $x = 0$ only the fixed part $a$ is left. For large $x$ only the slope matters: of the 1,520 ms the server is responsible for 20.

**Why it is true** that any two points give the same slope: write both points with the formula and subtract. The fixed part cancels:

$$y_2 - y_1 = (a + b x_2) - (a + b x_1) = b \cdot (x_2 - x_1)$$

Divide by $x_2 - x_1$ (not 0: the points are different), and $b$ is left, whichever points you took. So on a line, equal steps in $x$ give equal steps
in $y$, everywhere. That is how you recognise a line in a table of measurements: take equal steps in $x$ and look at the *differences* of $y$.

**Solving for x.** For which users is the page ready within 250 ms? You may do the same thing to both sides (read $\Rightarrow$ as "so"; each step also
works backwards):

```math
20 + 5x \le 250 \;\Rightarrow\; 5x \le 230 \;\Rightarrow\; x \le 46\ \text{ms}
```

Inequalities have one special rule: when you multiply or divide by a *negative* number, the sign turns round. 2 is smaller than 3, but $-2$ is larger
than $-3$. Example: a disk has 500 GB free and logs take 8 GB per day. For how long are at least 100 GB free? $500 - 8t \ge 100$, so $-8t \ge -400$,
so $t \le 50$ days.

**Lines with a corner.** "The first 100 GB are free, each further GB costs 2 cents": up to 100 GB the slope is 0, then it is 2. A curve made of
straight pieces is called **piecewise linear**. One corner sounds harmless, but it can do something that no straight line can: see
[S-curves and non-linearity](#s-curves-and-non-linearity).

**Careful.** *"Linear means: twice the input, twice the output."* Only if $a = 0$. Then $y = bx$ is **proportional** to $x$. Here a round trip of 10
ms gives 70 ms, but 20 ms gives 120 ms, not 140. The word "linear" is used for both. In linear algebra it always means the strict version without $a$,
and a line with a fixed part is called **affine** there. A second trap: a line that fits today does not have to go on for ever. "30 TB now and 1 TB
more each month" gives $30 + 36 \cdot 1 = 66$ TB in three years *if* nothing else changes.

**Your turn.** A language model needs 200 ms until the first token and 20 ms for each further token. (a) How long does an answer of 101 tokens take?
(b) How many tokens fit into 5 seconds?

<details><summary>Answer</summary>

(a) $200 + 20 \cdot 100 = 2{,}200$ ms. (b) $200 + 20 (n - 1) \le 5000$, so $n - 1 \le 240$, so at most 241 tokens.

</details>

**Where it is used.**
[networking: the slope of each line is its number of round trips](https://github.com/aman1117/system-design/blob/main/networking/README.md#1-what-happens-when-you-type-a-url-count-the-round-trips) ·
[serving: first token plus a fixed time per token](https://github.com/aman1117/ml/blob/main/serving/README.md#1-what-serving-is-latency-throughput-cost) ·
[messaging: a queue grows along a straight line](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) ·
[replication: alert on the slope of the lag, not only on its size](https://github.com/aman1117/system-design/blob/main/replication/README.md#replication-lag-is-a-queue) ·
[consensus: an inequality says how different two clocks may run (the question on lease reads)](https://github.com/aman1117/system-design/blob/main/consensus/README.md#19-interview-check)

---

## Inverse proportion

**The question.** A chat app keeps 150 million connections open. One server holds 100,000 of them. You improve the software, and now a server holds
200,000. That saves 750 servers. You do the same again: another 100,000 connections more per server. How many servers do you save this time?

**Small example.**

| Connections per server | 100,000 | 200,000 | 300,000 | 400,000 | 500,000 |
|---|---|---|---|---|---|
| Servers | 1,500 | 750 | 500 | 375 | 300 |
| Saved by this step | | 750 | 250 | 125 | 75 |

The same improvement saves 750 servers the first time and 250 the second time. Now multiply each column: $100{,}000 \cdot 1{,}500 = 150$ million, and
$500{,}000 \cdot 300 = 150$ million. The *product* never changes.

**In symbols.**

```math
y = \frac{k}{x} \qquad \text{which says the same as} \qquad x \cdot y = k
```

"y is k divided by x." The number $k$ (here 150 million) is the fixed amount that is shared. We say that $y$ is **inversely proportional** to $x$ and
write $y \propto 1/x$ ("proportional to one over x").

![Three rectangles of equal area under a falling curve, and bars that get shorter](images/inverse.svg)

**What to look at:** each rectangle is as wide as the connections per server and as high as the number of servers. All have the same area. If one
becomes twice as wide, it must become half as high.

**Why it is true** that doubling $x$ halves $y$, wherever you are:

$$\frac{k}{2x} = \frac{1}{2} \cdot \frac{k}{x}$$

So the first doubling saves half of everything. *All* later improvements together can only save the other half.

**Both ends.** For $x$ close to 0, $y$ explodes: with one connection per server you need 150 million servers. (At $x = 0$ there is no answer, because
nobody can divide by 0.) For very large $x$, $y$ gets as small as you like but never 0, because a fraction whose top is not 0 is never 0.

**Reciprocals.** $1/x$ is called the **reciprocal** of $x$. "Time per item" and "items per time" are reciprocals: 7 ms per token means
$1 / 0.007 \approx 143$ tokens per second. That is why 50% more speed does not mean 50% less time. It means $1 / 1.5 = 0.67$ of the time, 33% less.

**Two relatives** with other powers of $x$:

| Shape | Twice the input multiplies the output by | To halve the output you need | Example |
|---|---|---|---|
| $k / x$ | 1/2 | 2 times the input | servers for a fixed load |
| $k / x^2$ (inverse square) | 1/4 | 1.41 times | data loss with 3 copies: repair 24 times faster, and losses become $24^2 = 576$ times rarer |
| $k / \sqrt{x}$ (inverse square root) | 0.71 | 4 times | uneven load on a hash ring; the error of an average |

**A trade-off.** Often one cost falls like $1/x$ while another one grows with $x$. A login token that lives for $x$ seconds is renewed every $x$
seconds, so each user causes $1/x$ renewals per second. But a token that you have cancelled still works for up to $x$ seconds. For 10 million users a
lifetime of one minute means 166,667 renewals per second, a day means 116. How to find the best place in the middle:
[Finding a minimum](../optimization/README.md#finding-a-minimum).

**Careful.** *"It falls, so it is inverse proportion."* The line $10 - x$ falls too, but it reaches 0 at $x = 10$, and $k/x$ never does. Test the
product: only if $x \cdot y$ stays the same is it inverse proportion.

**Your turn.** A consumer was down for 60 seconds. It can process 10% more messages than arrive. So in every second it catches up on 0.1 s of the
messages that wait, and it needs $60 / 0.1 = 600$ s. (a) How long with 20% and with 40% spare capacity? (b) How much spare capacity catches up in 60
s?

<details><summary>Answer</summary>

(a) 300 s and 150 s: twice the spare capacity, half the time. (b) Call the spare capacity $h$. Then $60 / h = 60$ gives $h = 1$, that is 100%: twice
the capacity that you normally need.

</details>

**Where it is used.**
[estimation: four times the connections per server, a quarter of the servers](https://github.com/aman1117/system-design/blob/main/estimation/README.md#42-example-2-a-chat-app) ·
[messaging: catch-up time is outage divided by spare capacity](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) ·
[security: token lifetime against renewals](https://github.com/aman1117/system-design/blob/main/security/README.md#4-refresh-tokens-rotation-and-reuse-detection) ·
[partitioning: four times the tokens, half the imbalance](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#4-consistent-hashing-the-ring-and-virtual-nodes) ·
[estimation: repair time squared](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss)

---

## Quadratic and power-law growth

**The question.** In a video call everybody sends a stream to everybody else. With 5 people that makes 20 streams. How many are there with 10 people:
40? And with 80?

**Small example.** Each of the $n$ people sends to $n - 1$ others. That makes $n (n - 1)$ streams:

| People $n$ | 5 | 10 | 20 | 40 | 80 |
|---|---|---|---|---|---|
| Streams $n (n - 1)$ | 20 | 90 | 380 | 1,560 | 6,320 |
| Compared with the column before | | 4.50 times | 4.22 times | 4.11 times | 4.05 times |

Twice the people, about *four* times the streams. The factor comes closer and closer to 4.

**In symbols.** $n (n - 1) = n^2 - n$. A sum of the powers $1, n, n^2, n^3, \dots$ (a few of them, each multiplied by a fixed number) is called a
**polynomial**. If the highest power is $n^2$ it is **quadratic**, if it is $n^3$ it is **cubic**. A single power is a **power law**:

```math
y = c \cdot x^{p}
```

"y is c times x to the power of p." The number $p$ is the **exponent**. You know some of them already: $p = 1$ is a line through 0, $p = -1$ is
inverse proportion, $p = 1/2$ is the square root.

**Why it is true** that doubling always multiplies a power law by the same number:

$$c \cdot (2x)^p = c \cdot 2^p \cdot x^p = 2^p \cdot y$$

The first step is a [rule for powers](../exponents_logs/README.md#exponents), for example $(2x)^2 = 2x \cdot 2x = 2^2 \cdot x^2$. The factor $2^p$
contains no $x$, so doubling has the same effect at every size. For $p = 2$ it is 4, for $p = 3$ it is 8. If you believe in a power law, you can read
this backwards and *measure* the exponent. A job takes 3 s for 1 GB and 24 s for 2 GB. That is 8 times as long, and $8 = 2^3$, so $p = 3$. (In a plot
with two logarithmic axes $p$ is the slope: [Log scales and log-log plots](../exponents_logs/README.md#log-scales-and-log-log-plots).)

**The highest power wins.** In 2019 one search pattern (a regular expression) took Cloudflare's service down for 27 minutes. For a text with $n$
letters after the "=", the critical part of the pattern needs 23 steps for $n = 1$, 33 for $n = 2$, 45 for $n = 3$ and 555 for $n = 20$. These four
numbers from [Cloudflare's report](https://blog.cloudflare.com/details-of-the-cloudflare-outage-on-july-2-2019/) fit $n^2 + 7n + 15$:

| $n$ | $n^2$ | $7n$ | constant | together | share of $n^2$ |
|---|---|---|---|---|---|
| 1 | 1 | 7 | 15 | 23 | 4% |
| 20 | 400 | 140 | 15 | 555 | 72% |
| 1,000 | 1,000,000 | 7,000 | 15 | 1,007,015 | 99.3% |

![A square of 16 cells next to one of 64, and the shares of three terms](images/powers.svg)

**What to look at:** on the left, a square with twice the side contains four of the small squares. On the right, how $n^2 + 7n + 15$ is made up: at
the small end the constant is the largest part, at the large end almost everything is $n^2$.

**Both ends.** Divide the formula by $n^2$: $1 + 7/n + 15/n^2$. For large $n$ the last two parts go to 0, because they are inverse proportion and
inverse square. The part that is left is called the **dominant term**. That is why people say "it is quadratic" and forget the rest, why
[Big-O](../complexity/README.md#big-o) keeps only the highest power, and why the factor in the video call goes to 4. For small $n$ it is the other way
round: there the constant decides.

**Solving for x.** In the [ml repo](https://github.com/aman1117/ml/blob/main/lstm/README.md#5-training-on-the-same-text-as-the-rnn) an RNN for 44
different characters, with $H$ hidden units, has $H^2 + 89H + 44$ parameters. Which $H$ gives 62,444 parameters? Take away 44: $H^2 + 89H = 62{,}400$.
Now **complete the square**: $(H + 44.5)^2$ is $H^2 + 89H + 44.5^2$, so add $44.5^2 = 1980.25$ to both sides:

$$(H + 44.5)^2 = 64{,}380.25 \quad \Rightarrow \quad H + 44.5 = 253.7 \quad \Rightarrow \quad H \approx 209$$

(The number $-253.7$ has the same square, but then $H$ would be negative.) The same steps with letters give the formula from school: for $a \ne 0$,
$ax^2 + bx + c = 0$ has the solutions $x = \frac{-b \pm \sqrt{b^2 - 4ac}}{2a}$, one with plus and one with minus, if the number under the root is not
negative. The same trick finds the top of a hill: $a (1 - a) = \frac{1}{4} - (a - \frac{1}{2})^2$. That is a quarter minus something that is never
negative, so $a(1 - a)$ is at most 1/4, at $a = 1/2$. You will meet it again in
[Slopes of sigmoid, tanh, exp and log](../derivatives/README.md#slopes-of-sigmoid-tanh-exp-and-log).

**Careful.** *"Quadratic is always worse."* Compare $n^2$ with $100n$. For $n = 10$ the square is ten times *smaller* (100 against 1,000), and only
after $n = 100$ it loses. So a quadratic step passes every small test and fails with the first large customer. And quadratic is not "exponential": for
$n = 20$, $n^2 = 400$, but $2^n$ is more than a million ([Exponential growth](../exponents_logs/README.md#exponential-growth)).

**Your turn.** An export reads a table page by page, and for every page the database reads all earlier rows again. With $N$ rows and 20 rows per page
that makes about $N^2 / 40$ rows: 2.5 million for $N = 10{,}000$. How many for 30,000 rows, and how many for 100,000?

<details><summary>Answer</summary>

3 times the rows: $3^2 = 9$ times the work, 22.5 million. 10 times the rows: 100 times the work, 250 million. You don't need the formula again, only
the exponent.

</details>

**Where it is used.**
[networking: streams of a video call](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) ·
[attention: twice the context, four times the weights](https://github.com/aman1117/ml/blob/main/attention/README.md#10-cost-onm-time-and-memory) ·
[distributed: a term with s and a term with s² in the memory of a layer](https://github.com/aman1117/ml/blob/main/distributed/README.md#4-the-memory-anatomy-of-training) ·
[API design: the export that works in the demo](https://github.com/aman1117/system-design/blob/main/api_design/README.md#4-pagination-offset-vs-keyset-and-cursors-that-cant-lie) ·
[case studies: the search pattern at Cloudflare](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#10-cloudflare-one-waf-regex-exhausted-cpu-worldwide-2019-07-02)

---

## Floor, ceiling and rounding

**The question.** A job has 1,000 tasks of one minute each. 100 workers need 10 minutes. You rent 400 workers. Do they need 2.5 minutes? And what do
you gain if you rent 499?

**Small example.** Nobody can do half a task, so the work goes in waves. With 400 workers: 400 tasks in the first minute, 400 in the second, and the
last 200 still need a whole third minute.

| Workers | 100 | 334 | 400 | 499 | 500 | 999 | 1,000 | 5,000 |
|---|---|---|---|---|---|---|---|---|
| 1,000 / workers | 10 | 2.99 | 2.5 | 2.004 | 2 | 1.001 | 1 | 0.2 |
| Minutes | 10 | 3 | 3 | 3 | 2 | 2 | 1 | 1 |

From 334 to 499 workers nothing changes: you pay for 165 workers and gain nothing. The 500th worker saves a whole minute.

**In symbols.**

```math
\text{minutes} = \left\lceil \frac{1000}{w} \right\rceil \qquad \lceil 2.5 \rceil = 3 \qquad \lfloor 2.5 \rfloor = 2 \qquad \lceil 2 \rceil = \lfloor 2 \rfloor = 2
```

$\lceil x \rceil$ is the **ceiling** of $x$: the smallest whole number that is not below $x$ ("round up"). $\lfloor x \rfloor$ is the **floor** of
$x$: the largest whole number that is not above $x$ ("round down"). Use the ceiling when something must be *enough* (servers, blocks, minutes). Use
the floor when you count what is *complete* (full minutes, windows that fit into an image). Floor always goes down, also below 0:
$\lfloor -1.5 \rfloor = -2$.

![Minutes as a staircase over the number of workers, and floor and ceiling as steps](images/staircase.svg)

**What to look at:** on the left the grey curve is what you hope for, the blue stairs are what you get. They meet only where 1,000 can be divided
without a remainder. (At 334 workers they almost touch: 2.99 and 3.) On the right a filled dot belongs to the step, an empty dot does not.

**Both ends.** Rounding up adds less than 1. For small numbers that is a lot: 0.2 servers of work become 1, five times as many. For large numbers you
hardly see it: 83.3 become 84, less than 1% more.

**Why it is true** that whole numbers are enough to round up. In C++, where `/` cuts off the remainder, $\lceil a/b \rceil$ is `(a + b - 1) / b`, for
whole numbers $a \ge 0$ and $b \ge 1$ (and as long as the sum still fits into the type). Divide $a$ by $b$ and write $a = q \cdot b + r$, with a
remainder $r$ from 0 to $b - 1$:

- $r = 0$: then $a/b = q$, and the ceiling is $q$. On the other side $a + b - 1 = q \cdot b + (b - 1)$. The extra $b - 1$ is not enough for another
  whole $b$, so the result is $q$ too.
- $r \ge 1$: then the ceiling is $q + 1$. On the other side $a + b - 1 = (q + 1) \cdot b + (r - 1)$, and $r - 1$ is again too small for another $b$,
  so the result is $q + 1$ too.

In words: adding $b - 1$ lifts every number over the next step, except the numbers that already stand on one.

**The same tool in other places:**

| Job | Formula | Example |
|---|---|---|
| Share $N$ things evenly among $m$ owners | each gets $\lfloor N/m \rfloor$ or $\lceil N/m \rceil$ | 24 partitions, 5 consumers: four get 5, one gets 4 |
| Round up to a multiple of $c$ | $c \cdot \lceil x/c \rceil$ | 10,922 to a multiple of 256: $256 \cdot 43 = 11{,}008$ |
| Number of a time window | $\lfloor t / 60 \rfloor$ | second 754 lies in minute 12 (the first one is minute 0) |
| Smallest majority of $n$ | $\lfloor n/2 \rfloor + 1$ | 3 of 4, and 3 of 5 |
| Newest version that a reader may see | the largest version not above $s$ | versions 3, 7, 12: a reader at $s = 10$ sees 7 |
| What is left over (a **sawtooth**) | $x - \lfloor x \rfloor$ | 2.75 → 0.75: it climbs towards 1, falls to 0, and starts again |

**Rounding a half.** 2.5 is exactly in the middle between 2 and 3. If you always round up, long sums become too large: $0.5 + 1.5 + 2.5 + 3.5 = 8$,
but $1 + 2 + 3 + 4 = 10$. That is why floating-point arithmetic goes to the **even** neighbour: $0 + 2 + 2 + 4 = 8$. In C++ `std::nearbyint(2.5)` does
that and gives 2 (in the usual rounding mode), but `std::round(2.5)` gives 3, because it always moves halves away from 0.

**Steps are dangerous.** A condition like "more threads than the limit" is a step too. For a long time nothing happens, and then everything happens at
once. In 2020 each front-end server of AWS Kinesis kept threads for every other server. A small addition of servers pushed *all* of them over the
limit of the operating system.

**Careful.** *"I round up every part, to be on the safe side."* Ten small services need 0.2 servers each. If you round each one, you buy 10 servers.
If you add first, you need $\lceil 2 \rceil = 2$. Add first, and round once at the end (unless the parts really can't share a machine). Two traps in
C++: `-3 / 2` is $-1$, because `/` cuts towards 0, but the floor of $-1.5$ is $-2$. And `std::ceil(0.1 * 3 * 10)` is 4, not 3, because the computer's
$0.1 \cdot 3$ is a tiny bit more than 0.3 ([Floating-point numbers](../numerics/README.md#floating-point-numbers)).

**Your turn.** Memory is handed out in blocks of 16 tokens. A text has 1,000 tokens. How many blocks does it need, and how many places stay empty? How
many places can a text waste at most?

<details><summary>Answer</summary>

$1000 / 16 = 62.5$, so 63 blocks. They hold $63 \cdot 16 = 1008$ tokens, so 8 places stay empty. The worst case is a last block with one token: 15
wasted places.

</details>

**Where it is used.**
[stream processing: 1,000 tasks on 400 workers](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#3-fault-tolerance-by-re-execution-stragglers-and-backup-tasks) ·
[networking: one byte more, one round trip more](https://github.com/aman1117/system-design/blob/main/networking/README.md#3-tcp-handshakes-slow-start-and-why-bytes-cost-round-trips) ·
[estimation: why 58 servers of work become 89](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) ·
[cnn: how large is the output of a convolution](https://github.com/aman1117/ml/blob/main/cnn/README.md#5-padding-stride-and-the-output-size) ·
[case studies: the thread limit at Kinesis](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#12-aws-kinesis-adding-capacity-crossed-a-thread-limit-2020-11-25)

---

## Minimum, maximum and clamping

**The question.** Two consumers read from a queue. Each can process 2,500 messages per second. Consumer A receives 4,000 per second, consumer B
receives 1,000. Together 5,000 arrive, and together they can process 5,000. Does the queue grow?

**Small example.** Look at each consumer alone:

- A: $4{,}000 - 2{,}500 = 1{,}500$ messages too many, every second. They pile up.
- B: $1{,}000 - 2{,}500 = -1{,}500$. B has time to spare. But a queue can't be shorter than empty, so this counts as 0, not as $-1{,}500$.

Together the queue grows by $1{,}500 + 0 = 1{,}500$ messages per second, although the totals are equal.

**In symbols.** $\max(a, b)$ is the larger of two numbers and $\min(a, b)$ the smaller one. "Only if it is positive" is written with max. It is called
the **positive part**, $x^+$ ("x plus"):

```math
x^+ = \max(0, x) \qquad (4000 - 2500)^+ + (1000 - 2500)^+ = 1500 + 0 = 1500
```

The same function has a second name in neural networks: **ReLU** ("rectified linear unit"). The whole family:

| Name | Formula | Example |
|---|---|---|
| Positive part, ReLU | $\max(0, x)$ | 3 → 3, but $-3$ → 0 |
| Cap | $\min(x, c)$ | keep at most 2,500 characters: 9,000 → 2,500 |
| **Clamp** to a range from $l$ to $h$, with $l \le h$ | $\min(h, \max(l, x))$, in C++ `std::clamp(x, l, h)` | from 0 to 1: 1.7 → 1, $-0.2$ → 0, 0.4 → 0.4 |
| **Absolute value**: the size without the sign | $\lvert x \rvert = \max(x, -x)$ | $\lvert -3 \rvert = 3$; the distance between $a$ and $b$ is $\lvert a - b \rvert$ |
| Running maximum | $m \leftarrow \max(m, x)$ ("m becomes") | arrivals 10, 50, 20, 30 → 10, 50, 50, 50 |
| Best of several overestimates | $\min(c_1, c_2, c_3)$ | 9, 7 and 12 are all at least the true count, so 7 is the closest ([Count-Min](../sketches/README.md#counting-frequencies-count-min-and-heavy-hitters)) |
| A formula by cases | $y - x$ if $y \ge x$, otherwise $y$ | a counter that restarts at 0: 100, 130, 20, 50 grew by $30 + 20 + 30 = 80$ |

![Load and capacity of two consumers, a line that becomes flat, and ReLU with clamp](images/min_max.svg)

**What to look at:** on the left the grey box of B can't cover the red box of A. In the middle two limits give a line with one corner: left of the
corner larger batches help, right of it they don't. On the right ReLU has one corner and clamp has two.

**Why it is true** that spare capacity in one place does not cancel a lack in another. For all numbers $x$ and $y$:

```math
\max(0,\ x + y) \;\le\; \max(0, x) + \max(0, y)
```

The right side is at least 0, because neither part is negative. It is also at least $x + y$, because $\max(0, x) \ge x$ and $\max(0, y) \ge y$. So it
is at least the larger of these two, and that is the left side.

When are both sides equal? If no number is negative, both sides are $x + y$. If no number is positive, both are 0. But if one is positive and the
other negative, the left side is smaller, because the negative number takes something away there, and on the right it counts as 0. For $+1{,}500$ and
$-1{,}500$ that is 0 on the left and 1,500 on the right. A dashboard with totals shows you the left side. The users feel the right side.

**When min and when max?** Ask whether the numbers are *limits* or *needs*.

- **Limits: min.** Data goes from a disk (500 MB/s) through a CPU (300 MB/s) over a network (125 MB/s). Everything must pass every stage, so the
  slowest one decides: $\min(500, 300, 125) = 125$ MB/s. It is the **bottleneck**. A faster disk changes nothing.
- **Needs: max.** The data needs 33 shards, the writes need 15. One set of shards serves both, so you need $\max(33, 15) = 33$. The need that decides
  is called the **binding constraint**.

**Both ends.** $\min(bx, c)$ is a line at the small end and flat at the large end. ReLU is flat on the left and a line on the right. Clamp is flat at
both ends: remember it when you see the S-curves.

**Careful.** *"The peaks are 80 and 90, so the peak of both together is 170."* Only if they come at the same time. At every moment each part is at
most its own maximum. So the maximum of a sum is never larger than the sum of the maxima, and often it is much smaller. A running maximum has its own
trap: it never goes down again. One event with a date in the year 2099 makes a stream processor believe that everything else is late.

**Your turn.** Service A needs 80 servers in the morning and 20 in the evening. Service B needs 30 in the morning and 90 in the evening. How many
servers do you buy if each service has its own, and how many if they share?

<details><summary>Answer</summary>

Separate: $\max(80, 20) + \max(30, 90) = 80 + 90 = 170$. Shared: 110 in the morning and 110 in the evening, so 110. Sharing saves 60 servers, because
the peaks don't meet.

</details>

**Where it is used.**
[messaging: the lag of a group is a sum of positive parts](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) ·
[consensus: round trips or network card, whichever is smaller](https://github.com/aman1117/system-design/blob/main/consensus/README.md#10-the-cost-of-consensus-latency-throughput-geography) ·
[serving: is the GPU waiting for memory or for arithmetic?](https://github.com/aman1117/ml/blob/main/serving/README.md#2-inference-math-2n-flops-the-kv-cache-memory-bandwidth) ·
[partitioning: the number of shards is a maximum of needs](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#1-why-partition-the-limits-of-one-machine) ·
[finetuning: PPO clamps how far one batch may move the model](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo)

---

## Curves that saturate or blow up

**The question.** A cache answers 95% of all reads. The rest goes to the database. After some work the cache answers 99%. That is only 4 points more.
How much less work does the database get?

**Small example.** Take 1,000 reads and count the ones that miss the cache:

| Hit ratio | 0% | 50% | 80% | 90% | 95% | 99% |
|---|---|---|---|---|---|---|
| Misses of 1,000 | 1,000 | 500 | 200 | 100 | 50 | 10 |
| 1,000 / misses | 1 | 2 | 5 | 10 | 20 | 100 |

From 95% to 99% the misses fall from 50 to 10. The database gets **5 times** less work. The last row also has bad news: if a cache with a hit ratio of
99% restarts empty, the database suddenly gets 100 times its usual load.

Now the opposite shape. A search engine gives a page credit for containing the search word $x$ times. A common rule (BM25, here in its simplest form)
is $x / (x + 1.2)$:

| Occurrences $x$ | 0 | 1 | 2 | 5 | 10 | 20 | 100 |
|---|---|---|---|---|---|---|---|
| Credit | 0 | 0.45 | 0.63 | 0.81 | 0.89 | 0.94 | 0.99 |

The first occurrence earns 0.45. The *ten* occurrences from 10 to 20 earn 0.05 together.

**In symbols.**

```math
B(x) = \frac{1}{1 - x} \quad (0 \le x < 1) \qquad\qquad S(x) = \frac{x}{x + k} \quad (x \ge 0,\ k > 0)
```

$B$ **blows up**: at $x = 1$ stands a wall, and the curve climbs along it without end. $S$ **saturates**: it has a ceiling at 1 and never gets there.
A straight line that a curve comes closer and closer to is called an **asymptote**. The wall is a vertical one, the ceiling a horizontal one. The
number $k$ is the **half-way point**, because $S(k) = k / (2k) = 1/2$. Here $k = 1.2$.

![A curve that climbs along a wall, and a curve that flattens below a ceiling](images/saturate.svg)

**What to look at:** on the left, equal steps in $x$ cost more and more the nearer you are to the wall. On the right, compare the two orange steps:
one occurrence at the beginning, ten at the end.

**Why it is true.** Both are [inverse proportion](#inverse-proportion) in disguise. Don't look at the value, look at the **gap** to the limit.

- *Blow-up.* The gap to the wall is $g = 1 - x$, and $B = 1/g$. Half the gap, twice the result. From 95% to 99% the gap shrinks from 5% to 1%, so the
  result grows 5 times. And there is no largest value: to get above any number $M$, make the gap smaller than $1/M$.
- *Saturation.* The gap to the ceiling is $1 - \frac{x}{x + k} = \frac{(x + k) - x}{x + k} = \frac{k}{x + k}$. It is never 0, so the ceiling is never
  reached. But for large $x$ it falls like $k/x$, so you get as close as you like.

**Both ends.** The other end is quiet for both. For $x$ close to 0, $B(x) \approx 1 + x$, because $(1 + x)(1 - x) = 1 - x^2$ is almost 1. At 10% it is
1.11. For $x$ much smaller than $k$, the bottom $x + k$ is almost $k$, so $S(x) \approx x/k$: almost a straight line.

**Diminishing returns.** What does one more unit bring? To subtract two fractions, give them the same bottom:

$$S(x + 1) - S(x) = \frac{x + 1}{x + 1 + k} - \frac{x}{x + k} = \frac{(x + 1)(x + k) - x(x + 1 + k)}{(x + 1 + k)(x + k)} = \frac{k}{(x + 1 + k)(x + k)}$$

On top, $x^2 + kx + x + k$ minus $x^2 + x + kx$ leaves only $k$. When $x$ grows, the bottom grows, so each unit brings less than the one before. Such
a curve is called **concave**: it bends downward. How far should you go? 50% of the ceiling needs $x = k$, 80% needs $4k$, 90% needs $9k$ and 99%
needs $99k$. The last 9 points cost ten times as much as everything before.

Splitting is also different on such a curve: $S(5) + S(5) = 2 \cdot 0.806 = 1.61$, but $S(10) = 0.89$. The
[reads that a cache with an expiry time lets through](https://github.com/aman1117/system-design/blob/main/networking/README.md#12-cdns-edge-caching-cache-keys-ttls-invalidation-and-the-origin-shield)
saturate, too, when its traffic grows. That is why two caches with half of the traffic each let more reads through than one cache that gets
everything.

**Three uses worth knowing.**

- *Batching.* A batch costs 1 ms, plus 0.01 ms for each message in it. The speed $b / (1 + 0.01b)$ saturates when the batch size $b$ grows (see *Your
  turn*).
- *A part that never shrinks.* The curve $a + k/x$ falls to $a$, not to 0. If each of $N$ GPUs holds $4 + 12/N$ bytes per parameter, that is 16 for
  one GPU, 7 for four, and never less than 4, however many you buy.
- *Reserving.* If 46% of the machines that you reserve stay unused, you must reserve $1 / (1 - 0.46) = 1.85$ times what you use.

**Careful.** *"From 80% to 90% load is a small step: 10 points."* If time grows like $1 / (1 - \text{load})$, it doubles, from 5 to 10. Near a wall
count the gap, not the points. This is what happens in a queue with random arrivals:
[Why waiting explodes near full load](../queueing/README.md#why-waiting-explodes-near-full-load).

**Your turn.** A batch costs 1 ms plus 0.01 ms per message. (a) How many messages per ms do you send with batches of 1, 100 and 1,000 messages? (b)
What is the ceiling, and which batch size reaches half of it?

<details><summary>Answer</summary>

(a) $1 / 1.01 = 0.99$, then $100 / 2 = 50$, then $1000 / 11 = 90.9$. (b) A message always costs at least 0.01 ms, so the ceiling is 100 per ms.
Multiply the top and the bottom by 100: $\frac{b}{1 + 0.01b} = \frac{100b}{100 + b} = 100 \cdot \frac{b}{b + 100}$. So $k = 100$: a batch of 100
messages reaches half. There the fixed cost (1 ms) and the cost of the messages (1 ms) are equal.

</details>

**Where it is used.**
[interviews: 95% → 99% cuts the load of the origin 5 times](https://github.com/aman1117/system-design/blob/main/interviews/README.md#6-building-blocks-menu) ·
[estimation: the hockey stick of response times](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick) ·
[rag: BM25 lets repeated words saturate](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25) ·
[databases: why 50 connections are no better than 20](https://github.com/aman1117/system-design/blob/main/databases/README.md#11-connection-pooling-why-5000-connections-is-a-bug) ·
[papers: the memory per GPU that never shrinks](https://github.com/aman1117/system-design/blob/main/papers/README.md#ml-systems)

---

## S-curves and non-linearity

**The question.** A neural network multiplies its inputs by weights and adds them up, layer after layer. But between two layers every number goes
through a strange extra step: `tanh`, ReLU or GELU. Remove this step, and how many layers is a network with 100 layers really worth? And if the step
is so important: why `tanh`, and not any other curve?

**Small example.** *Part 1: two straight layers are one straight layer.* Layer 1 computes $u = 2x + 1$. Layer 2 computes $y = 3u - 4$.

| $x$ | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| $u = 2x + 1$ | 1 | 3 | 5 | 7 |
| $y = 3u - 4$ | $-1$ | 5 | 11 | 17 |
| one layer: $6x - 1$ | $-1$ | 5 | 11 | 17 |

One layer does the same job. The second layer added nothing. A third one would add nothing either, and a network with 100 such layers is worth exactly
**one**.

*Part 2: something a straight layer can't do.* Two replicas vote 0 ("no") or 1 ("yes"). We want an alarm when they disagree. (Programmers call this
XOR.)

| votes $x_1, x_2$ | 0, 0 | 1, 0 | 0, 1 | 1, 1 |
|---|---|---|---|---|
| alarm wanted | 0 | 1 | 1 | 0 |
| $s = x_1 + x_2$ | 0 | 1 | 1 | 2 |

When $s$ goes from 0 to 1, the answer must go *up*. From 1 to 2 it must go *down* again. A straight line never turns round. (Giving the two votes
different weights does not help either: see proof 2 below.)

*Part 3: one bend is enough.* Use the [positive part](#minimum-maximum-and-clamping) $\max(0, s - 1)$, "how much more than one", and take it away
twice:

| $s$ | 0 | 1 | 2 |
|---|---|---|---|
| $\max(0, s - 1)$ | 0 | 0 | 1 |
| $y = s - 2 \max(0, s - 1)$ | 0 | 1 | 0 |

That is the alarm. One neuron with a bend did what no number of straight layers can do. (In an ordinary layer a second neuron passes $s$ on. It may
have the same bend, because $s$ is never negative, and then $\max(0, s) = s$.)

![Four points that no straight cut separates, a line with one bend, and the strip it makes](images/one_bend.svg)

**What to look at:** on the left every straight cut leaves at least one point on the wrong side. In the middle the straight line with the smallest
squared errors answers "0.5" every time; the bent line goes up and down again. On the right the bend has turned one cut into a *strip* between two
cuts, and the two alarms lie inside.

**What "non-linear" means.** On a straight line one more unit of input has the same effect everywhere: in part 1, +1 in $x$ always gives +6 in $y$. A
function is **non-linear** if the effect depends on where you are: in part 3, the step from 0 to 1 raises $y$ and the step from 1 to 2 lowers it. That
is all. It does not mean "complicated": ReLU is just two straight pieces with a corner.

**In symbols.** These are the bends of the ml repo. They are called **activation functions**:

| Name | Formula | Far left | At 0 | Far right | Job |
|---|---|---|---|---|---|
| **Sigmoid** $\sigma$ ("sigma") | $\frac{1}{1 + e^{-x}}$ | 0 | 1/2 | 1 | "how much?": a gate, a share, a probability from a score |
| **tanh** ("tanch", or "tan h") | $\frac{e^x - e^{-x}}{e^x + e^{-x}}$ | $-1$ | 0 | 1 | "what?": content that can be plus or minus, a state that runs in a loop |
| **ReLU** (rectified linear unit) | $\max(0, x)$ | 0 | 0 | like $x$ | the usual choice in plain networks |
| **GELU** (Gaussian error linear unit) | $x \cdot \Phi(x)$ | 0 | 0 | like $x$ | between the layers of GPT-2 |
| **SiLU** (sigmoid linear unit, also: swish) | $x \cdot \sigma(x)$ | 0 | 0 | like $x$ | between the layers of LLaMA |

Here $e \approx 2.718$ ([The number e and the natural logarithm](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)), and $\Phi(x)$
("phi of x") is the probability that a number from a bell curve lies below $x$
([The normal distribution](../distributions/README.md#the-normal-distribution)). Some values:

| $x$ | $-4$ | $-2$ | $-1$ | 0 | 1 | 2 | 4 |
|---|---|---|---|---|---|---|---|
| $\sigma(x)$ | 0.02 | 0.12 | 0.27 | 0.5 | 0.73 | 0.88 | 0.98 |
| $\tanh(x)$ | $-0.999$ | $-0.96$ | $-0.76$ | 0 | 0.76 | 0.96 | 0.999 |

![Sigmoid and tanh on the left, ReLU, GELU and SiLU on the right](images/s_curves.svg)

**What to look at:** sigmoid and tanh are flat at *both* ends. They are soft versions of a clamp. ReLU, GELU and SiLU are flat only on the left. On
the right they go on for ever, almost like $y = x$. GELU and SiLU round off the corner of ReLU and dip a little below 0 (down to $-0.17$ and $-0.28$).

**Why it is true.** Four small proofs.

*1. Straight layers collapse.* With letters: layer 1 is $u = ax + b$ and layer 2 is $y = cu + d$. Put $u$ in:

$$y = c(ax + b) + d = (ca) x + (cb + d)$$

A number times $x$ plus a number: one layer. For many inputs the numbers become matrices, and the same step works:
$W_2 (W_1 x + b_1) + b_2 = (W_2 W_1) x + (W_2 b_1 + b_2)$, see [Matrix multiplication](../matrices/README.md#matrix-multiplication). Merge the first
two of 100 layers, then the result with the third, and so on, until one is left.

*2. No straight layer solves the alarm.* One straight layer computes $w_1 x_1 + w_2 x_2 + b$. Where this is 0 lies a straight line, the *cut*: on one
side the value is positive, on the other side negative. Suppose there were weights that give a positive number for an alarm, and 0 or less otherwise.
(Another limit than 0 changes nothing: subtract it from $b$.) The four votes then say:

| Votes | Condition |
|---|---|
| 0, 0 (quiet) | $b \le 0$ |
| 1, 1 (quiet) | $w_1 + w_2 + b \le 0$ |
| 1, 0 (alarm) | $w_1 + b > 0$ |
| 0, 1 (alarm) | $w_2 + b > 0$ |

Add the first two lines: $w_1 + w_2 + 2b \le 0$. Add the last two: $w_1 + w_2 + 2b > 0$. The same number can't be both. So such weights don't exist,
and no training can find them. By proof 1 a hundred straight layers can't do it either.

*3. A bend stops the collapse.* With $\max(0, ax + b)$ between the layers the result keeps a corner (if no weight is 0), and a straight line has none.
Take $y = 3 \max(0, 2x + 1) - 4$ at $x = -2, -1, 0, 1$: the results are $-4, -4, -1, 5$. The steps are 0, 3 and 6. On a straight line they would be
equal.

*4. With enough bends you can copy any curve.* Say the curve goes through the points (0, 0), (1, 2), (2, 1) and (3, 1). Its straight pieces have the
slopes 2, $-1$ and 0. Give each piece one ReLU that switches on where the piece begins. Its weight is the *change* of the slope there:

$$y = 2 \max(0, x) - 3 \max(0, x - 1) + 1 \max(0, x - 2)$$

First the slope is 2, then $2 - 3 = -1$, then $-1 + 1 = 0$. Check it at $x = 3$: $6 - 6 + 1 = 1$. In this way a sum of ReLUs draws every line with
corners. (If the curve does not start at 0, add its first value as a constant, the *bias*.) And with enough short pieces such a line follows a smooth
curve as closely as you like:

![A wave copied with 4, 8 and 16 straight pieces](images/pieces.svg)

**What to look at:** each blue dot, except the last one, is made by one neuron. Twice as many of them make the largest error 3 to 4 times smaller:
0.21, 0.070, 0.019. `./run functions/one_bend` goes on to 64 pieces.

This is the idea behind the **universal approximation theorem**. Take a continuous curve (one without jumps) between two points of the x axis, both
points included. One hidden layer (a layer between input and output) with enough neurons can copy it as closely as you like. For one input we have
proved almost all of it. The missing piece is a fact about such curves: you can make the steps so small that the curve hardly changes within any of
them. The ends matter. The curve $1/x$ has no jump between 0 and 1, but there is no value at 0, and close to 0 it is higher than any sum of ReLUs.

For many inputs the theorem was proved by Cybenko in 1989 for S-curves, and by Leshno, Lin, Pinkus and Schocken in 1993 for every continuous bend that
is not a polynomial. We do not prove that here. Note what it does *not* say: not how many neurons you need, and not that training will find them.

**Why tanh?** Any bend stops the collapse. Five properties make `tanh` a good one for some jobs:

1. **It is bounded**: its values stay between two fixed numbers. A recurrent network feeds its state back in, step after step. Start with 0.1 and
   multiply by 1.5 each time: 333 after 20 steps, 64 million after 50. Put a tanh around each step and the number settles at 0.86. It can never
   get past 1.
2. **It has both signs.** New content must be able to push a memory up *or* down. A sigmoid is always positive. It can say "how much", but not "in
   which direction".
3. **Its middle is 0.** No input, no output: $\tanh(0) = 0$. A sigmoid answers 0.5 to nothing at all, and the next layer has to learn to ignore that.
4. **Near 0 it is almost the line** $y = x$. Small signals pass unchanged: $\tanh(0.1) = 0.0997$. The sigmoid passes on only a quarter of a small
   change: from 0 to 0.1 it moves by 0.025.
5. **It is smooth.** Training follows the slope, and tanh has a slope everywhere.

Sigmoid and tanh are the same curve, only stretched and moved. To see it, multiply the top and the bottom of tanh by $e^{-x}$, and then split the
fraction:

$$\tanh(x) = \frac{1 - e^{-2x}}{1 + e^{-2x}} = \frac{2 - (1 + e^{-2x})}{1 + e^{-2x}} = \frac{2}{1 + e^{-2x}} - 1 = 2 \sigma(2x) - 1$$

So the choice in an LSTM is a choice of range: sigmoid for the gates ("how much of it?"), tanh for the content ("what?").

![A number in a loop with and without tanh, and how much tanh reacts to one more unit](images/why_tanh.svg)

**What to look at:** left, properties 1 and 4: at first both lines run together, then tanh holds the number back. Right, the price: near 0 one more
unit of input changes the output by 0.76, but from 3 to 4 by only 0.004.

**And why not always tanh?** Because of that price. $\tanh(3) = 0.995$ and $\tanh(4) = 0.9993$: the network can hardly tell 3 from 4. The slope there
is almost 0, and training multiplies the slopes of all layers
([Vanishing and exploding gradients](../backprop/README.md#vanishing-and-exploding-gradients)). The right side of ReLU, GELU and SiLU never becomes
flat. So deep networks *without* a loop use those, and tanh stays where numbers must be bounded: in RNNs, LSTMs and GRUs.

**Careful.** *"Any curve that is not a line will do."* Almost. Take $x^2$ as the bend, in a network with one hidden layer. However many neurons you
add, a sum of terms like $(ax + b)^2$ is again $Ax^2 + Bx + C$: one single parabola. It solves the alarm, since $(x_1 - x_2)^2$ is 0, 1, 1, 0. But it
can never follow a curve with two hills. This is why the theorem says "not a polynomial".

**Your turn.** Layer 1: $u = 4x - 2$. Layer 2: $y = 0.5u + 3$. (a) Write both as one layer. (b) Now put a ReLU between them and compute $y$ for
$x = 0, 1, 2$. Are the three points still on a line?

<details><summary>Answer</summary>

(a) $y = 0.5 (4x - 2) + 3 = 2x + 2$. (b) $u = -2, 2, 6$ becomes $0, 2, 6$, so $y = 3, 4, 6$. The steps are +1 and +2, so it is not a line any more:
the ReLU changed the answer for $x = 0$ from 2 to 3.

</details>

**Where it is used.**
[mlp: why the network needs an activation](https://github.com/aman1117/ml/blob/main/mlp/README.md#2-why-multiple-layers-and-why-non-linearity) and [which one](https://github.com/aman1117/ml/blob/main/mlp/README.md#3-activation-functions) ·
[rnn: tanh around every step](https://github.com/aman1117/ml/blob/main/rnn/README.md#2-the-equations) ·
[lstm: sigmoid for gates, tanh for content](https://github.com/aman1117/ml/blob/main/lstm/README.md#why-sigmoid-for-gates-and-tanh-for-content) ·
[transformer: GELU, and how a tanh imitates it](https://github.com/aman1117/ml/blob/main/transformer/README.md#gelu) ·
[finetuning: a sigmoid turns a difference of scores into a preference](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo)

---

## Weighted averages and interpolation

**The question.** A language model is tested with 216 questions. It gets 24.0% of 192 new questions right. The other 24 questions were, by accident,
in its training text, and there it gets 66.7%. What is the score over all questions: about 45%, the middle?

**Small example.** Count the right answers: 46 of 192 and 16 of 24. Together 62 of 216, that is **28.7%**. It is much closer to 24.0%, because eight
times as many questions were new.

Now divide first and add later:

$$\frac{192}{216} \cdot 0.240 + \frac{24}{216} \cdot 0.667 = 0.889 \cdot 0.240 + 0.111 \cdot 0.667 = 0.213 + 0.074 = 0.287$$

The shares 0.889 and 0.111 are the **weights**. They add up to 1.

**In symbols.**

```math
\bar{x} = \sum_i w_i x_i \qquad \text{with} \quad w_i \ge 0 \quad \text{and} \quad \sum_i w_i = 1
```

"x bar is each value times its weight, all added up." If you have counts $n_i$ instead of weights, divide each count by the sum of all counts. This is
called **normalising**: $w_i = n_i / \sum_j n_j$. For two values one number $t$ is enough, the weight of the second value:

$$(1 - t) \cdot a + t \cdot b = a + t \cdot (b - a)$$

"Start at a and go the share t of the way to b." This is **linear interpolation**, in C++20 `std::lerp(a, b, t)`. In the example $t = 0.111$, so
$0.240 + 0.111 \cdot 0.427 = 0.287$.

![A seesaw with a heavy and a light weight, and a value read between two entries of a table](images/weighted.svg)

**What to look at:** on the left the average is the place where the seesaw is in balance. The heavy block is near, the light one 8 times as far away.
On the right the same formula reads a value between two known points.

**Both ends.** $t = 0$ gives $a$ and $t = 1$ gives $b$. In between you never leave the range.

**Why it is true** that a weighted average never leaves the range of its values. Replace every $x_i$ by the largest one, $M$. The sum can't get
smaller, because no weight is negative. And the new sum is $\sum_i w_i M = M \cdot \sum_i w_i = M$, because the weights add up to 1. So
$\bar{x} \le M$. In the same way $\bar{x}$ is at least the smallest value. We used both conditions, and without them it fails: with $t = 1.5$ you land
beyond $b$. That is no longer interpolation but **extrapolation**, a guess outside of what you know.

**The same formula everywhere:**

| Where | Weights | Example |
|---|---|---|
| Attention | made by a softmax, so they add up to 1 | $0.67 h_1 + 0.24 h_2 + 0.09 h_3$ |
| Memory of a GRU | keep $z$, renew $1 - z$ | $z = 0.9$: 0.9 · old + 0.1 · new |
| Reading a table between entries | how far you are between them | 10 → 3 and 20 → 5, so 14 → $3 + 0.4 \cdot 2 = 3.8$ |
| Scaling to the range 0 to 1 | interpolation backwards: $t = (x - a) / (b - a)$ | 14 between 10 and 20 is 0.4 |

**Weights that do not add up to 1** give a weighted *sum*. It is not an average, and it can leave the range. The weights can be prices: "1 for a
sequential page, 4 for a random page" gives a cost. Or they say how much still counts. A rate limiter asks how many requests came in the last 60
seconds. The last minute had 84, and the first 15 s of this minute had 36. Three quarters of the last minute lie within the 60 seconds. If its requests
were spread evenly, that makes $0.75 \cdot 84 + 1 \cdot 36 = 99$.

**Careful.** *"The average got better, so the system got better."* In an outage 30% of the requests fail after 2 ms. The others still take 100 ms. The
average latency falls from 100 ms to $0.7 \cdot 100 + 0.3 \cdot 2 = 70.6$ ms. Nothing became faster: only the *weights* changed. Always look at the
groups one by one ([Averages that mislead](../statistics/README.md#averages-that-mislead)).

**Your turn.** Shard 1 answered 1,000 requests, 20 ms on average. Shard 2 answered 9,000 requests, 40 ms on average. (a) What is the overall average?
(b) What must each shard send you so that you can calculate it?

<details><summary>Answer</summary>

(a) $(1000 \cdot 20 + 9000 \cdot 40) / 10{,}000 = 38$ ms. (b) Its average *and* its count, or the sum of its times and the count. The averages alone
only tell you that the answer lies between 20 and 40.

</details>

**Where it is used.**
[attention: the context is a weighted average](https://github.com/aman1117/ml/blob/main/attention/README.md#3-the-idea-of-attention) ·
[evals: a clean score and a contaminated one](https://github.com/aman1117/ml/blob/main/evals/README.md#12-contamination-and-leakage) ·
[partitioning: shards send sums and counts](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#10-cross-shard-queries-joins-and-transactions) ·
[reliability: the sliding-window counter](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms) ·
[observability: fast errors make the average look good](https://github.com/aman1117/system-design/blob/main/observability/README.md#2-what-to-measure-golden-signals-red-and-use)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "Linear means twice the input, twice the output." | A round trip of 10 ms gave 70 ms, 20 ms gave 120 ms. | Only the variable part doubles. The fixed part stays. |
| "The second improvement saves as much as the first." | 750 servers, then 250, then 125. | With $k/x$ each step saves less than the one before. |
| "It works in the test with 10 users, so it is fine." | $n^2$ is harmless for small $n$. | Ask what happens at ten times the size: 100 times the work. |
| "I round up every part, to be on the safe side." | Ten services with 0.2 servers each: 10 servers or 2? | Add first, round once. |
| "The total capacity is enough, so no queue grows." | 4,000 and 1,000 for two consumers with 2,500 each. | Look at each part alone. Spare time can't be sent to another machine. |
| "90% instead of 80% load is only 10 points more." | $1 / (1 - x)$ goes from 5 to 10. | Near a wall look at the gap: it halved. |
| "More layers always make a network stronger." | $3 (2x + 1) - 4 = 6x - 1$. | Without a bend between them, all layers together are one layer. |
| "The average of 24.0% and 66.7% is 45%." | The groups have 192 and 24 questions. | Weight each value by the size of its group. |

## Mixed practice

These problems are not sorted by lesson. Deciding which shape you are looking at is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A request needs 3 round trips of 40 ms and 30 ms of work: $30 + 3 \cdot 40 = 150$ ms. For a user with a round trip of
80 ms it takes … ms.

<details><summary>Answer</summary>

$30 + 3 \cdot 80 = 270$ ms. Not 300: only the variable part doubles.

</details>

**2.** *(Finish the last two steps.)* Layer 1: $u = 5x - 1$. Layer 2: $y = 2u + 3$. So $y = 2(5x - 1) + 3 = 10x - 2 + 3$, which is … . If you add 20
more layers of this kind, the network is worth … layer(s).

<details><summary>Answer</summary>

$10x + 1$, and one layer. Without a bend, straight layers collapse.

</details>

**3.** Somebody measured four systems at $x = 1, 2, 4, 8$. Name each shape and give a formula: (a) 12, 6, 3, 1.5 (b) 5, 7, 11, 19 (c) 3, 12, 48, 192
(d) 0.5, 0.667, 0.8, 0.889.

<details><summary>Answer</summary>

(a) Each doubling halves: inverse proportion, $12/x$. (b) $x$ grows by 1, 2 and 4, and the output by 2, 4 and 8, always twice as much: a line with
slope 2, $3 + 2x$. (c) Each doubling multiplies by 4: a square, $3x^2$. (d) It rises, but less and less, towards 1: saturation, $x / (x + 1)$. Check
with `./run functions/which_shape --x 1 2 4 8 --y 0.5 0.667 0.8 0.889`.

</details>

**4.** Which shape is it, and what happens at both ends? (a) "Every microservice calls every other one once a minute." (b) "10 billion rows are split
over $n$ shards." (c) "The model turns a score into the probability of a click." (d) "The tenth review hardly changes anybody's mind." (e) "We store
files in blocks of 4 KB."

<details><summary>Answer</summary>

(a) $n(n-1)$, a square: almost nothing for 2 services, and at ten times the services about 100 times the calls. (b) $k/n$: one shard holds everything;
with many shards each one is small, but never empty. (c) An S-curve: flat at 0 for very low scores, flat at 1 for very high ones. (d) Saturation: the
first reviews count a lot, then comes a ceiling. (e) A staircase: a file of 1 byte still takes 4 KB, and then the blocks climb one by one.

</details>

**5.** The hit ratio of a cache rises from 90% to 98%. By how many percentage points does it rise? By how much does the load of the database fall?

<details><summary>Answer</summary>

8 points. The gap shrinks from 10% to 2%, so the database gets 5 times less, that is 80% less.
([Percent and percentage points](../notation/README.md#percent-and-percentage-points).)

</details>

**6.** You send an object over a connection of 100 Mbit/s. Before the data flows you need 2 round trips of 50 ms. How long does an object of 1 MB
take? At which size is half of the time spent waiting?

<details><summary>Answer</summary>

Bytes and bits first: 1 MB is 8 Mbit, so $8 / 100 = 0.08$ s = 80 ms ([Units and conversions](../units/README.md#units-and-conversions)). The time is a
line with a fixed part: $100 + 80 = 180$ ms. Half is waiting when the transfer also takes 100 ms: $80 \cdot x = 100$, so $x = 1.25$ MB.

</details>

**7.** Your traffic needs 58 servers. They stand in 3 zones, and the other two must be enough if one zone fails. How many servers do you buy? How many
if the traffic needs 59?

<details><summary>Answer</summary>

Two zones must hold 58, so 29 each: $3 \cdot \lceil 58 / 2 \rceil = 87$. With 59 it is $3 \cdot \lceil 29.5 \rceil = 90$: one more server of work,
three more servers.

</details>

**8.** A backup reads from a disk at 400 MB/s, compresses at 900 MB/s without making the data smaller, and sends it over a network of 1 Gbit/s. How
fast is it? What does a disk with twice the speed change?

<details><summary>Answer</summary>

1 Gbit/s is 125 MB/s. $\min(400, 900, 125) = 125$ MB/s. A faster disk changes nothing, because it is not the bottleneck.

</details>

**9.** A model writes each token correctly with probability $p$, independently of the others. An answer counts only if all 20 tokens are correct, so
the score is $p^{20}$. Compute it for $p$ = 0.90, 0.95 and 0.99. Which shape is that, and why can progress look sudden?

<details><summary>Answer</summary>

0.12, 0.36 and 0.82. It is a power law in $p$ with the exponent 20: almost flat at 0 for a long time, then very steep. A model that improves slowly
and evenly per token seems to learn the task all at once. The jump comes from the way you count.

</details>

**10.** The new version of a service gets 30% of the traffic. The old version answers in 50 ms, the new one in 80 ms, on average. What is the average
over all requests? Which share for the new version gives 65 ms?

<details><summary>Answer</summary>

$50 + 0.3 \cdot (80 - 50) = 59$ ms. Backwards: $t = (65 - 50) / (80 - 50) = 0.5$, so half of the traffic.

</details>

**11.** *(Explain it.)* A friend removes all activation functions from his network, "because they cost time and are only decoration". Answer in three
sentences.

<details><summary>One possible answer</summary>

Without them each layer only multiplies and adds, and two such layers can always be written as one, so his deep network is now a single layer. A
single layer can only make one straight cut, and there are simple problems, such as "exactly one of two", that no straight cut solves. One bend
between the layers is enough to change that, and with many bends a network can follow any curve without jumps.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is a function, and why do replicas and retries care?</summary>

A rule that gives each allowed input exactly one output, always the same. If the next state depends only on the state and the command, then replicas
that apply the same commands in the same order end in the same state, and a failed task can simply run again. A clock or a random number inside a step
breaks this, because it is a hidden input.

</details>

<details><summary>2. "Latency is linear in the number of round trips, so half the round trips give half the latency." What is missing?</summary>

The intercept. Latency is a fixed part plus round trips times distance, and only the second part halves. Far away the fixed part hardly matters and
the sentence is almost right. Nearby it is wrong.

</details>

<details><summary>3. A team doubled the capacity of each server and halved the fleet. They plan the same project again and promise the same saving. Your comment?</summary>

The number of servers is inversely proportional to the capacity per server. The second doubling halves what is left, so it saves half as much as the
first one: 1,500 → 750 → 375. The work for the engineers is probably not smaller.

</details>

<details><summary>4. Every server of a fleet talks to every other one. What happens at ten times the size, and what do you do about it?</summary>

There are $n (n - 1)$ connections, or half of that if one connection serves both directions. In both cases that becomes about 100 times as many. Each
server alone has 10 times as many threads or sockets, which can cross a fixed limit on all servers at the same moment. Limit $n$: split the fleet into
independent cells, or put a broker in the middle, so that each server has only a few connections.

</details>

<details><summary>5. Why is it so much harder to go from 99% to 99.9% than from 90% to 91%?</summary>

Look at the gap. From 90% to 91% it shrinks from 10 to 9, a tenth less. From 99% to 99.9% it shrinks from 1 to 0.1, ten times less. Everything that
depends on the gap, for example the load behind a cache or the number of failures, changes by the same factor.

</details>

<details><summary>6. Why does a neural network need a non-linear function between its layers? You have one minute.</summary>

Two straight layers $c(ax + b) + d$ are again a straight layer, so 100 of them are worth one. One straight layer makes one straight cut, and it can't
solve "exactly one of two": the conditions for the four cases contradict each other. With one bend, $s - 2 \max(0, s - 1)$ solves it. With enough
bends a network can copy any continuous curve between two points, ends included, as closely as you like.

</details>

<details><summary>7. Why does an LSTM use sigmoid for its gates and tanh for its content?</summary>

A gate is a share, "how much of the old memory do we keep?", so it must lie between 0 and 1: sigmoid. Content must be able to push a memory up or
down, so it needs both signs and a middle at 0: tanh. Both are bounded, so one step can't write a huge number. The price is that both are flat at the
ends, where learning gets slow.

</details>

<details><summary>8. The dashboard says: total capacity 5,000, total load 5,000. The queue grows. How can that be?</summary>

The load is not spread evenly. One consumer gets 4,000 and can do 2,500, the other gets 1,000 and is idle most of the time. The queue grows by the sum
of the positive parts, not by the positive part of the sum. Look at each partition or consumer alone, and spread the load better.

</details>

<details><summary>9. When do you take the minimum of several numbers, and when the maximum?</summary>

If they are limits of stages that all the work must pass through, the smallest limit decides: minimum. If they are needs that the same machines must
satisfy, the largest need decides: maximum. In both cases it is worth working only on the number that decides.

</details>

## Resources

- [TensorFlow Playground](https://playground.tensorflow.org/): choose the data set "Exclusive or" and the activation "Linear", press play, and watch
  it fail. Then change the activation to "Tanh".
- [Christopher Olah: Neural Networks, Manifolds, and Topology](https://colah.github.io/posts/2014-03-NN-Manifolds-Topology/): how layers with tanh
  stretch and bend the plane until a straight cut is enough. The pictures of the first half need no more than this module.
- [3Blue1Brown: But what is a neural network?](https://www.youtube.com/watch?v=aircAruvnKk): weights, a bias and a sigmoid as pictures, 19 minutes.
- [Desmos graphing calculator](https://www.desmos.com/calculator): type `x/(x+k)` and move the slider for `k`. Do the same with every formula of this
  page.
- Next in this repo: [Exponents and logarithms](../exponents_logs/README.md), the two shapes that are missing here.
