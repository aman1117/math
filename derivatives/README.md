# Derivatives

A derivative answers one question: **if I change this number a little, how much does the result change?** A network in training asks it about every single
weight. A designer asks it about the size of a batch, the number of servers, or the time between two backups.

**After this module** you can say what a slope at one point is, work out the slope of the formulas in both repos by hand, check the result with two function
calls, use shortcuts like "ten times 0.01% is about 0.1%" and say how wrong they are, and tell when a slope of 0 really means "best".

**Before you start:** you need the slope of a straight line ([Straight lines](../functions/README.md#straight-lines)) and the powers of $e$ with their
inverse, the natural logarithm ([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). Quick test: if you see why $y = 5 + 3x$
grows by 0.3 when $x$ grows by 0.1, you are ready.

This module stays with one input and one output. [Gradients and backpropagation](../backprop/README.md) goes on from here to a million weights.

## In this module

| Lesson | The question it answers |
|---|---|
| [Limits](#limits) | What is 0/0, if both sides shrink towards 0 together? |
| [The derivative](#the-derivative) | I change one number a little. How far does the result move? |
| [Rules for derivatives](#rules-for-derivatives) | How do I get the slope of a formula from the slopes of its parts? |
| [The chain rule](#the-chain-rule) | A moves B, and B moves C. How strongly does A move C? |
| [Slopes of sigmoid, tanh, exp and log](#slopes-of-sigmoid-tanh-exp-and-log) | Why does a unit that is "full" stop learning? |
| [Small changes: linear approximation](#small-changes-linear-approximation) | When may I write $1 - np$ for $(1 - p)^n$, and how wrong is it? |
| [Curvature, minima and convexity](#curvature-minima-and-convexity) | Where is the best value, and what does it cost to miss it a little? |

| File | What it shows |
|---|---|
| `derivative_visual.cpp` | **Step by step in your terminal:** change one number a little and watch the output. Step 3 belongs to lesson 3, and so on. |
| `slope_check.cpp` | A gradient check in miniature. Choose a curve and a point, and see its slope by formula and by measurement, for every step size. `--wrong` puts a bug into the formula. |
| `shortcuts.cpp` | How wrong is $1 - np$? For your own $n$ and $p$, and then 14 shortcuts of this kind with real numbers. |
| `slopes.hpp` | The curves and their slopes. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module derivatives`). |
| `derivatives_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom, because each lesson uses the one before it. After lesson 2, for example, run
`./run derivatives/derivative_visual --step 2`. Do the [mixed practice](#mixed-practice) on another day.

---

## Limits

**The question.** A client tries a request at most 3 times. Each try fails with probability $p$. On average it needs $\frac{1 - p^3}{1 - p}$ tries, and your
dashboard shows this number. One night the service is completely down. Now $p = 1$, and the dashboard shows `nan`. Which number should it show? Guess: 0, 1, 3 or
infinity?

**Small example.** Don't step on $p = 1$. Walk towards it:

| $p$ | 0.9 | 0.99 | 0.999 | 0.9999 | 1 |
|---|---|---|---|---|---|
| $1 - p^3$ | 0.271 | 0.0297 | 0.002997 | 0.00029997 | 0 |
| $1 - p$ | 0.1 | 0.01 | 0.001 | 0.0001 | 0 |
| average number of tries | 2.71 | 2.9701 | 2.9970 | 2.9997 | 0/0 |

Both numbers go to 0. But they go together, and the upper one is always about 3 times as large. So the average number of tries goes to **3**. That makes sense:
if every try fails, the client makes all three. At $p = 1$ itself the formula has no value, only a hole. The number that fits into the hole is called
the **limit**.

**In symbols.**

```math
\lim_{p \to 1} \frac{1 - p^3}{1 - p} = 3 \qquad\qquad \lim_{B \to \infty} \frac{B}{c + B/W} = W
```

Read the first one aloud: "the limit of this fraction, as p goes to 1, is 3". It is a promise. *You* choose a tolerance, for example $3 \pm 0.3$. Then *I* name a
distance, here 0.1: every $p$ that is closer to 1 than this distance gives a value inside your tolerance. (Here $p$ can only come from below, because a probability is never larger than 1.) However small your
tolerance is, I can always answer. The value at $p = 1$ itself plays no role.

The second one is about size. A producer sends requests of $B$ megabytes. Each request costs a fixed $c = 1$ ms, plus its time on a link of $W = 100$ MB/s. The
fraction is the throughput. The part $B \to \infty$ ("B goes to infinity") means that $B$ grows without end. The promise changes a little: from some size on, the throughput
stays inside your tolerance of $W$, for ever. Infinity is not a number that you put in.

![A curve with a hole, a curve that flattens below 100, and dots that settle at 0.368](images/limits.svg)

**What to look at:** green is your tolerance, blue is my answer to it. In the middle the curve comes as close to the dashed line as you like and never touches it. Such a
line is called a horizontal **asymptote**, and the curve **saturates**. The right picture is explained below.

**Why it is true.**

*The hole.* Multiply out $(1 - p)(1 + p + p^2)$. You get $1 + p + p^2 - p - p^2 - p^3$, and only $1 - p^3$ is left. So for every $p$ except 1 you may cancel $1 - p$:

$$\frac{1 - p^3}{1 - p} = 1 + p + p^2$$

On the right nothing is divided any more. When $p$ goes to 1, each of the three terms goes to 1, so the sum goes to 3. With at most $k$ tries there are $k$ terms, and
the limit is $k$. Remember the trick: **cancel what goes to 0, then look.** The whole next lesson uses it.

Before you cancel, 0/0 tells you nothing. For $h \to 0$ both $\frac{2h}{h}$ and $\frac{5h}{h}$ become 0/0, but their limits are 2 and 5. That is why 0/0 is called an *indeterminate form*.

*The ceiling.* Divide the top and the bottom by the part that grows, $B$. The top becomes 1, the bottom becomes $\frac{c}{B} + \frac{1}{W}$. Now $\frac{c}{B}$ goes to 0, so the
fraction goes to $1 / \frac{1}{W} = W$.

*The rule that we used.* Limits may be added, multiplied, and divided (if the lower one is not 0). If $a$ is within 0.01 of $A$ and $b$ is within 0.01 of $B$, then
$a + b$ is within 0.02 of $A + B$. You want 0.001? Then bring both within 0.0005. Products and quotients work in the same way: small errors in the parts give a small error
in the result.

**Two forces against each other.** One server dies, and $n$ others are left. Each second, each of them pings one of its $n$ neighbours, chosen at random. How likely is it
that nobody pings the dead one? One server misses it with probability $1 - \frac1n$, all of them with $(1 - \frac1n)^n$. For larger $n$ each factor comes closer to 1, but there are more
factors. Neither side wins:

$$\lim_{n \to \infty} \Big(1 - \frac1n\Big)^n = \frac1e = 0.368$$

To see it, use that $(1 + \frac1m)^m$ goes to $e$ ([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). Put $m = n - 1$. Then
$1 - \frac1n = \frac{m}{m + 1}$, which is 1 divided by $1 + \frac1m$. So $(1 - \frac1n)^n$ is 1 divided by $(1 + \frac1m)^m \cdot (1 + \frac1m)$. The first factor goes to $e$, the second to 1.
So in a large group the dead server is found with probability 63% in every second. That takes $1 / 0.632 = 1.58$ seconds on average
([Geometric](../distributions/README.md#geometric-waiting-for-a-success)). The size of the group hardly matters: with 10 others it is 1.54 seconds, with a million 1.58.

**More limits from the two repos:**

| Formula | Goes to | What it means |
|---|---|---|
| $\frac{N}{N + 1}$ for $N \to \infty$ | 1 | [hash mod N](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#3-partition-by-hash-and-the-mod-n-trap): one new server in a large cluster moves almost every key |
| $\frac{2.2 t}{t + 1.2}$ for $t \to \infty$ | 2.2 | [BM25](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25): the credit for a word that occurs $t$ times. It never passes 2.2 |
| $N + N f$ for $f \to 1$ | $2N$ | [sliding-window counter](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms): lets almost twice the limit through. Nothing special happens at $f = 1$ here, so you can simply put it in |
| $\tanh z$ for $z \to -\infty$ | $-1$ | [LSTM](https://github.com/aman1117/ml/blob/main/lstm/README.md#cell-state-vs-hidden-state): however negative a memory cell is, it never shows less than −1 to the outside |
| events to repeat after a crash, for an interval → 0 | not 0 | [stream processing](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#12-fault-tolerance-checkpoints-and-exactly-once): the events that are on their way always remain |

**Careful.** *"Eventually consistent means consistent soon."* It is a limit: the probability that a read sees the last write goes to 1 as time passes. A limit says
where a value goes, not when it gets there. 75%, 91%, 97% and more than 99% after 0, 1, 2 and 4 ms keep this promise. A system that needs a week keeps it, too. Always ask how fast.

**Your turn.** An object is cut into pieces, and $m$ parity shards are added: extra pieces that can replace lost ones. All pieces lie in three zones. The object must survive the loss of a zone and
one more disk. The best code then stores $\frac{3m - 3}{2m - 3}$ bytes for each byte of data. (a) Compute it for $m = 3$ and $m = 6$. (b) Which number does it come closer and closer to when $m$
grows, without ever reaching it?

<details><summary>Answer</summary>

(a) $6 / 3 = 2$ and $15 / 9 = 1.67$. (b) Divide the top and the bottom by $m$: $\frac{3 - 3/m}{2 - 3/m}$. For $m \to \infty$ this goes to $\frac32$. It always stays above 1.5, and
only very wide stripes come close: $m = 100$ gives 1.508.

</details>

**Where it is used.**
[reliability: how many tries, also for p = 1](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[messaging: larger batches, up to the speed of the link](https://github.com/aman1117/system-design/blob/main/messaging/README.md#15-throughput-and-latency-batching-linger-and-the-end-to-end-path) ·
[replication: 1.58 periods to find a crash](https://github.com/aman1117/system-design/blob/main/replication/README.md#swim-probe-a-few-ask-others-suspect-gossip) ·
[replication: how eventual is eventual](https://github.com/aman1117/system-design/blob/main/replication/README.md#7-probabilistically-bounded-staleness-how-eventual-is-eventual) ·
[blob storage: the overhead that wide stripes approach](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#19-interview-check)

---

## The derivative

**The question.** You train a network. One of its weights is 3 at the moment. Should it become larger or smaller? And does it matter much? Nobody gives you a formula. But you
may change the weight and run the network again, as often as you like. What do you do?

**Small example.** Change this one number a little and watch the output. Our network is as small as possible: one weight $w$, the input 2, and the right answer 10. It
predicts $2w$, and its loss is the squared error $L(w) = (2w - 10)^2$. At $w = 3$ it predicts 6. The error is $-4$ and the loss is 16.

| New weight | 3.1 | 3.01 | 3.001 | 2.999 | 2.99 |
|---|---|---|---|---|---|
| loss | 14.44 | 15.8404 | 15.984004 | 16.016004 | 16.1604 |
| change of the loss | $-1.56$ | $-0.1596$ | $-0.015996$ | $+0.016004$ | $+0.1604$ |
| divided by the change of the weight | $-15.6$ | $-15.96$ | $-15.996$ | $-16.004$ | $-16.04$ |

From both sides the last row settles at $-16$. This one number answers both questions:

- **The sign says which way.** Minus means: more weight, less loss. So make the weight larger.
- **The size says how strongly.** The loss moves 16 times as far as the weight. A step of $+0.01$ changes the loss by about $-16 \cdot 0.01 = -0.16$.

![Lines through one point of a curve and a second point that comes closer, and the quotient as a line with a hole](images/nudge.svg)

**What to look at:** on the left, the closer the second point, the better the line fits the curve at $w = 3$. On the right, the last row of the table for many steps $h$. At $h = 0$
there is 0/0, a hole, and only $-16$ fits into it.

**In symbols.** Call the step $h$. The **derivative** of $f$ at the place $x$ is

```math
f'(x) = \lim_{h \to 0} \frac{f(x + h) - f(x)}{h}
```

"f prime of x is the limit, as h goes to 0, of the change of the output divided by the change of the input." The fraction is called a **difference quotient**. It is the slope of the
straight line through two points of the curve. Its limit is the slope of the line that only touches the curve, the **tangent**.

- *Other names:* slope, rate of change, and in machine learning **gradient**.
- *Other spellings:* $\frac{df}{dx}$ ("d f d x"). If there are many inputs and only one of them moves, the d is round: $\frac{\partial L}{\partial w}$. The code of the ml repo
  calls it `dW`.
- *The unit* is output per input. A backlog in messages, over time in seconds, has a derivative in messages per second.

**Why it is true** that the quotient settles. It is the trick from the [last lesson](#limits): cancel what goes to 0.

1. At $w = 3 + h$ the error is $2(3 + h) - 10 = -4 + 2h$.
2. Its square, the new loss, is $16 - 16h + 4h^2$.
3. Take away the old loss 16. The change is $-16h + 4h^2$.
4. Divide by $h$. This is allowed, because $h$ is small but not 0. You get $-16 + 4h$.
5. Now let $h$ go to 0: $-16$.

The table agrees: $h = 0.1$ gives $-16 + 0.4 = -15.6$. The part $4h$ comes from the bend of the curve, and it disappears in the limit. The same five steps for any $w$ give
$8w - 40$. So the derivative is a function again, with one slope for each place: $-16$ at $w = 3$, 0 at $w = 5$ (the best weight), and $+8$ at $w = 6$.

**Not every function has a slope everywhere.** Put the curve under a microscope:

![A smooth curve that becomes a straight line when you zoom in, and a corner that stays a corner](images/zoom.svg)

**What to look at:** each orange box is the next picture. Above, the closer you look, the straighter the curve, until you can't tell it from its tangent (dashed). That is what "it has a derivative"
means, and such a function is called **differentiable**. Below, the corner of ReLU, the function $\max(0, x)$,
stays a corner. From the left the slope is 0, from the right it is 1, so at the corner there is no single answer.

This decides what a machine can learn. A hard switch gives 0 below a threshold and 1 above it. Its slope is 0 everywhere except at the jump, where it has none. Nudge a weight in front of
it, and nothing moves. So training gets no hint in which direction to go. This is why the
[gates of an LSTM](https://github.com/aman1117/ml/blob/main/lstm/README.md#why-sigmoid-for-gates-and-tanh-for-content) are smooth, and why attention
[mixes all values](https://github.com/aman1117/ml/blob/main/attention/README.md#4-the-general-form-attentionq-k-v) with soft weights and does not simply choose one. In
general, a slope of 0 says: "a small change here has no effect". The [key bias](https://github.com/aman1117/ml/blob/main/llama/README.md#6-no-biases-tied-or-untied-embeddings) of attention, for example, never
changes the output, so its gradient is exactly 0.

**Average speed and speed right now.** A request counter only goes up. `rate(requests[5m])` is its increase divided by the time. That is a difference quotient with $h = 5$ minutes, so it is the
*average* slope of these 5 minutes, not the slope right now. Monitoring can't let $h$ go to 0, because it has only one sample every 15 seconds or so. If the input is a whole number, the smallest possible step
is 1. Then the plain difference $f(n) - f(n - 1)$ takes the place of the derivative: the
[gaps between document ids](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#3-postings-and-compression-delta--varint-bit-packing),
or, one level higher, the [change of the gaps between timestamps](https://github.com/aman1117/system-design/blob/main/observability/README.md#7-storing-time-series-gorilla-compression). See
[Differences and running totals](../sequences_sums/README.md#differences-and-running-totals).

**Check any slope with two calls.** You can measure a slope without any calculus. Take a real, small step (a **finite difference**):

```cpp
double one_side   = (f(x + h) - f(x)) / h;
double both_sides = (f(x + h) - f(x - h)) / (2 * h);   // better; the ml repo says "central difference"
```

Take $f(w) = w^3$ at $w = 1$. Its slope there is 3. Multiply out: $(1 + h)^3 = 1 + 3h + 3h^2 + h^3$ and $(1 - h)^3 = 1 - 3h + 3h^2 - h^3$. One side gives $3 + 3h + h^2$. With
both sides the $3h^2$ cancels, and you get $3 + h^2$. For $h = 0.1$ that is 3.31 against 3.01. So should $h$ be as small as possible?

![Two ways to measure a slope, and their errors for steps from 1 down to 10 to the power −16](images/finite_difference.svg)

**What to look at:** on the right, go from right to left, so the step gets smaller. First the error falls, because over a short step the curve hardly bends. Then it grows again, and the lines
jump up and down: now the error from rounding is larger than the error from the bend. (The two background colours belong to the green line.)

Why does it grow? A `double` keeps about 16 digits, so values near 1 are wrong by about $10^{-16}$, and so is their difference. Dividing by a small $h$ makes this error large: about $10^{-16} / h$.
With $h = 10^{-12}$ only 4 digits are right. With $h = 10^{-17}$ the computer says that the slope is 0, because $1 + 10^{-17}$ is stored as 1. With both sides and $h = 10^{-5}$ you
get 10 right digits. This is why almost every `gradient_check` program in the ml repo uses both sides, `double`, and a step of $10^{-5}$. How to test a whole network:
[Checking a gradient](../backprop/README.md#checking-a-gradient). Try other curves with `./run derivatives/slope_check --curve tanh --at 0.5`.

**Careful.** *"The slope is −16, so one more unit of weight lowers the loss by 16."* From $w = 3$ to $w = 4$ the loss falls from 16 to 4, which is only 12. The slope belongs to one point. On the way to
$w = 4$ the curve bends and becomes flatter. The slope is a good prediction only for a small step.

**Your turn.** After a bad deployment a backlog grows like $f(t) = \frac{t^2}{4}$ messages, with $t$ in seconds. (a) A dashboard shows the average growth over the first
60 seconds. Which number? (b) How fast does the
backlog really grow at $t = 60$ s? Use the five steps.

<details><summary>Answer</summary>

(a) $f(60) = 900$, so $900 / 60 = 15$ messages per second.

(b) $\frac{(60 + h)^2}{4} = 900 + 30h + \frac{h^2}{4}$. Take away 900 and divide by $h$: $30 + \frac{h}{4}$. For $h \to 0$ that is 30 messages per second. The dashboard shows half of the real speed, because it
also looks back at the quiet start.

</details>

**Where it is used.**
[mlp: "if I nudge this weight up a tiny bit"](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) ·
[evals: in which direction to move the temperature](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) ·
[observability: from a counter to requests per second](https://github.com/aman1117/system-design/blob/main/observability/README.md#3-metric-types-and-the-math-they-allow) ·
[messaging: how fast the lag of a consumer group grows](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) ·
[networking: a video call watches the slope of the delay, not the lost packets](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers)

---

## Rules for derivatives

**The question.** The loss in the mlp module is $\frac12 (\hat y - y)^2$: *half* of the squared error. The $\frac12$ does not change which weights are best. So why does everybody write it?

**Small example.** Call the error $d$ and take $d = 3$. Make it a little larger, 3.01:

| | at 3 | at 3.01 | change / 0.01 |
|---|---|---|---|
| $d^2$ | 9 | 9.0601 | 6.01 |
| $\frac12 d^2$ | 4.5 | 4.53005 | 3.005 |

So $d^2$ has the slope 6, which is $2 \cdot 3$. And $\frac12 d^2$ has the slope 3, the error itself. The square brings in a factor of 2, and the $\frac12$ takes it out again. That is the whole
reason.

But where does the 2 come from? Draw $x^2$ as a real square and make its side a little longer:

![A square with two new strips, a cube with three new slabs, a rectangle with one strip for each side](images/rules.svg)

**What to look at:** the square gets **two** strips and a tiny corner. The cube gets **three** slabs. If both sides of a rectangle grow, each of them brings its own strip. (The strips are
drawn too thick, so that you can see them.)

**In symbols.** Let $u$ and $v$ be functions of $x$, with the slopes $u'$ and $v'$. Let $c$ be a fixed number.

| Rule | Slope | Example |
|---|---|---|
| constant | $(c)' = 0$ | $(7)' = 0$ |
| factor | $(c u)' = c u'$ | $(\frac12 d^2)' = \frac12 \cdot 2d = d$ |
| sum | $(u + v)' = u' + v'$ | $(x + x^2)' = 1 + 2x$ |
| power | $(x^n)' = n x^{n-1}$ | $(0.044715 x^3)' = 3 \cdot 0.044715 x^2$, a part of the GELU gradient |
| product | $(u v)' = u' v + u v'$ | $(x \cdot x)' = 1 \cdot x + x \cdot 1 = 2x$ |
| quotient | $(\frac{u}{v})' = \frac{u' v - u v'}{v^2}$ | $(\frac{x}{x + 1})' = \frac{1 \cdot (x + 1) - x \cdot 1}{(x + 1)^2} = \frac{1}{(x + 1)^2}$ |
| pieces | the slope of the piece where you are | ReLU: 1 for $z > 0$, 0 for $z < 0$ |

Say the power rule as "the power comes to the front, and goes down by one". It also works if $n$ is negative or a fraction:

- $\frac1x = x^{-1}$ has the slope $-x^{-2} = -\frac{1}{x^2}$,
- $\sqrt x = x^{1/2}$ has the slope $\frac12 x^{-1/2} = \frac{1}{2 \sqrt x}$,
- $u^{-1/2}$, the scale factor of RMSNorm, has the slope $-\frac12 u^{-3/2}$.

Say the product rule as "slope of the first times the second, plus the first times slope of the second".

**Why it is true.** Follow the changes, and divide by $h$ at the end.

- *Factor and sum.* If $u$ moves by 0.02 and $v$ by 0.05, then $u + v$ moves by 0.07, and $3u$ moves by 0.06. Changes add up and scale, so slopes do, too.
- *Product.* Let $u = 4$ grow by 0.1 and $v = 3$ by 0.2. Then $4.1 \cdot 3.2 = 13.12$. The change is $1.12 = 0.1 \cdot 3 + 4 \cdot 0.2 + 0.1 \cdot 0.2$: two strips and a corner. In
  general it is $\Delta u \cdot v + u \cdot \Delta v + \Delta u \cdot \Delta v$, where $\Delta u$ ("delta u") is the change of $u$. Divide by $h$ and let it go to 0. The strips give $u' v$ and $u v'$. The
  corner gives $u' \cdot \Delta v$, and that goes to 0, because $\Delta v$ does.
- *Power.* $x^2 = x \cdot x$ has the slope $1 \cdot x + x \cdot 1 = 2x$. Then $x^3 = x^2 \cdot x$ has the slope $2x \cdot x + x^2 \cdot 1 = 3x^2$. Each further factor $x$ adds one more $x^{n-1}$. So there
  are $n$ of them. (You have seen this before. The average number of tries, $\frac{1 - p^3}{1 - p}$, is the difference quotient of $p^3$ at the place 1. That is why its limit is 3.)
- *Quotient.* Nudge both, and bring the two fractions to the same denominator:

  $$\frac{u + \Delta u}{v + \Delta v} - \frac{u}{v} = \frac{\Delta u \cdot v - u \cdot \Delta v}{v (v + \Delta v)}$$

  Divide by $h$ and let it go to 0. The top becomes $u' v - u v'$, and the bottom becomes $v^2$. (All this only where $v$ is not 0.)
- *Negative powers and roots.* The quotient rule with $u = 1$ and $v = x$ gives $(\frac1x)' = \frac{0 \cdot x - 1 \cdot 1}{x^2} = -\frac{1}{x^2}$. For the root, multiply out
  $(\sqrt{x + h} - \sqrt x)(\sqrt{x + h} + \sqrt x)$. Only $(x + h) - x = h$ is left. So the difference quotient of the root is $\frac{1}{\sqrt{x + h} + \sqrt x}$, and for $x > 0$ it goes to $\frac{1}{2 \sqrt x}$.
  All other powers follow in the [lesson on e](#slopes-of-sigmoid-tanh-exp-and-log).
- *Pieces.* Max pooling passes on the largest of four numbers. Nudge a loser, and the maximum does not move: slope 0. Nudge the winner, and the maximum moves with it: slope 1. So the whole
  gradient goes to the winner. (Exactly at the corner of ReLU there is no slope. The programs of the ml repo use 0 there.)

**What the first rules are good for.** Much of deep learning needs only "factor" and "sum", which together are called *linearity*:

- *Many GPUs.* The loss of a batch is the average of the losses of its examples, so its slope is the average of their slopes. Eight GPUs can take one eighth of the batch each and average their
  gradients. The result is the same as on one GPU, up to rounding.
- *Loss scaling.* Multiply the loss by 65,536, and every gradient becomes 65,536 times larger. In 16-bit numbers this saves tiny gradients from being rounded to 0. Divide at the end.
- *Residual connections.* $x + F(x)$ has the slope $1 + F'(x)$. The 1 is a path on which no layer can weaken the signal.
- *Dividing by a small number.* $x / 0.1$ is $10 x$, so its slope is 10. This is why a gradient
  [becomes 10 times larger](https://github.com/aman1117/ml/blob/main/transformer/README.md#the-residual-stream-view) on its way back through a LayerNorm that divides by 0.1.

**Careful.** *"The slope of a product is the product of the slopes."* Take $x \cdot x$. Both slopes are 1, and their product is 1. But $x^2$ has the slope $2x$. At $x = 3$ that is 6, not 1.

**Your turn.** A system stores events and takes a snapshot after every $N$ events. Per event this costs $W(N) = \frac{N}{2} + \frac{50}{N}$ units of work. Find the slope $W'(N)$. What is it at $N = 5$, 10
and 20, and what do the three signs tell you?

<details><summary>Answer</summary>

$\frac{N}{2}$ has the slope $\frac12$. $\frac{50}{N} = 50 N^{-1}$ has the slope $-\frac{50}{N^2}$. So $W'(N) = \frac12 - \frac{50}{N^2}$. That is $-1.5$ at 5, 0 at 10,
and $+0.375$ at 20. At 5 a larger $N$ saves
work, at 20 a smaller one does. At 10 neither helps: this is the best value.

</details>

**Where it is used.**
[mlp: the slope of half a squared error](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) ·
[transformer: a product and a cube in the GELU gradient](https://github.com/aman1117/ml/blob/main/transformer/README.md#7-the-backward-pass-layer-by-layer) ·
[llama: a product and a negative power in RMSNorm](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm) ·
[cnn: only the winner of max pooling gets the gradient](https://github.com/aman1117/ml/blob/main/cnn/README.md#through-max-pooling) ·
[distributed: scale the loss, scale all gradients](https://github.com/aman1117/ml/blob/main/distributed/README.md#why-fp16-gradients-underflow) ·
[lstm: why adding protects a gradient](https://github.com/aman1117/ml/blob/main/lstm/README.md#2-the-core-idea-a-separate-memory-with-an-additive-update)

---

## The chain rule

**The question.** The weight of a network does not touch the loss directly. The weight changes the prediction, the prediction changes the error, and the error changes the
loss. You raise the weight by 0.01. How far
does the loss move at the end of this chain? And can you know it without running the network a second time?

**Small example.** Take the small network from [The derivative](#the-derivative) again: $w = 3$, the input 2, the right answer 10. Follow the nudge:

| | at $w = 3$ | at $w = 3.01$ | moves by | compared with the row above |
|---|---|---|---|---|
| weight $w$ | 3 | 3.01 | $+0.01$ | |
| prediction $\hat y = 2w$ | 6 | 6.02 | $+0.02$ | 2 times as far |
| error $d = \hat y - 10$ | $-4$ | $-3.98$ | $+0.02$ | just as far |
| loss $L = d^2$ | 16 | 15.8404 | $-0.1596$ | about $-8$ times as far |

Every step has its own simple slope: 2, then 1, then $2d = -8$. Multiply them: $2 \cdot 1 \cdot (-8) = -16$. That is the slope that we measured before, and now we did not have to run anything twice.

You know this from gear wheels. If B turns twice as fast as A, and C turns 3 times as fast as B, then C turns 6 times as fast as A.

**In symbols.**

```math
\frac{dL}{dw} = \frac{dL}{d\hat y} \cdot \frac{d\hat y}{dw} \qquad\qquad \big( f(g(x)) \big)' = f'(g(x)) \cdot g'(x)
```

"How far L moves per w is how far L moves per y hat, times how far y hat moves per w." The second form says the same about a function inside a function: the slope of the
outer one, *taken at the inner value*, times the slope
of the inner one. In the example the outer function is the square. Its slope $2d$ is taken at $d = -4$, not at $w = 3$.

**Why it is true.** First with numbers. The weight moves by 0.01, so the error moves by 0.02. For this step the loss moves by $-0.1596$, which is $-7.98$ times 0.02, not
exactly $-8$ times. So for each unit of $w$ the loss
moves by $-7.98 \cdot 2 = -15.96$. With a smaller nudge the $-7.98$ comes closer to $-8$, and the rest stays the same. The limit is $-16$. Now in general:

1. Nudge $x$ by $h$. The inner value moves by $k = (g' + \text{a small error}) \cdot h$. That is what a slope means, and the error goes to 0 together with $h$.
2. The outer value moves by $(f' + \text{another small error}) \cdot k$. When $h$ goes to 0, $k$ goes to 0 as well, and with it this error.
3. Put $k$ from step 1 into step 2 and divide by $h$. You get $(f' + \text{small}) \cdot (g' + \text{small})$. In the limit both errors are gone, and $f' \cdot g'$ is left.

**Walk backwards.** You can multiply the local slopes from either end:

![A chain of four values, a nudge that runs forwards, and slopes that run backwards](images/chain.svg)

**What to look at:** blue runs forwards. A nudge is multiplied by one local slope after the other. Red runs backwards. It starts with a 1 at the loss and multiplies by
the same three slopes. Each red box says how strongly the
loss reacts to the value above it.

Backwards is better if there are many weights. Give the network a second number to learn, the bias $b$, so that $\hat y = 2w + b$ (with $b = 0$ for now). A nudge of $b$
moves $\hat y$ by the same amount, so this local slope is 1. The
loss has the slope $-8 \cdot 1 = -8$ for $b$ and $-8 \cdot 2 = -16$ for $w$. The $-8$ was calculated once and used twice. The list of both slopes, $(-16, -8)$, is called
the **gradient** of the loss, written $\nabla L$ ("nabla L" or "grad L").

So there is one rule for every step: **slope that arrives from behind, times local slope.** This is the core of backpropagation. [Gradients and backpropagation](../backprop/README.md) applies it to whole
networks, where numbers become matrices and one value is used in several places.

**Long chains.** A recurrent network repeats one step again and again. So the slope between two distant moments has one factor for each step between them. If every factor
is at most 0.9, then after 20 steps at most $0.9^{20} = 0.12$ of
the signal is left ([Vanishing and exploding gradients](../backprop/README.md#vanishing-and-exploding-gradients)).

**Careful.** *"Take both slopes at x."* For $(2w - 10)^2$ at $w = 3$, somebody takes the slope of the square at 3, which is 6, times 2, and gets 12. Even the sign is wrong. The square never sees the 3. It
sees the $-4$.

**Your turn.** Two layers: $u = 3 w_1$, then $\hat y = w_2 u$, and the loss is $\frac12 (\hat y - 1)^2$. At the moment $w_1 = 0.5$ and $w_2 = 2$. Walk forwards, then
backwards. What is the slope of the loss for $w_2$, and what is it for $w_1$? Which number
do you use twice?

<details><summary>Answer</summary>

Forwards: $u = 1.5$, $\hat y = 3$, loss 2. Backwards: the slope for $\hat y$ is the error, $3 - 1 = 2$. For $w_2$ the local slope is $u$, so $2 \cdot 1.5 = 3$. For $u$
the local slope is $w_2$, so $2 \cdot 2 = 4$. For $w_1$ the
local slope is 3, so $4 \cdot 3 = 12$. The error, 2, is used twice: for $w_2$ and for $u$.

</details>

**Where it is used.**
[mlp: the worked example, from the loss back to each weight](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) ·
[rnn: one factor for each step in time](https://github.com/aman1117/ml/blob/main/rnn/README.md#5-vanishing-and-exploding-gradients) ·
[rag: six steps back through an encoder](https://github.com/aman1117/ml/blob/main/rag/README.md#7-the-backward-pass) ·
[finetuning: from the DPO loss to the scores](https://github.com/aman1117/ml/blob/main/finetuning/README.md#6-the-backward-passes-and-the-gradient-check) ·
[llama: undo the last step first](https://github.com/aman1117/ml/blob/main/llama/README.md#33-backward)

---

## Slopes of sigmoid, tanh, exp and log

**The question.** An old network has 10 layers, and each layer ends with a sigmoid. Its last layers learn, its first ones hardly do. Look only at the sigmoid: a nudge
goes in, and a smaller nudge comes out. How much of it
survives in the best case? All of it, half, or a quarter? And after ten of them?

**Small example.** Nudge the input $z$ by 0.01 and watch the output $a = \sigma(z)$:

| $z$ | output $a$ | the output moves by | measured slope | $a (1 - a)$ |
|---|---|---|---|---|
| 0 | 0.5 | 0.0025 | 0.250 | 0.250 |
| 2 | 0.881 | 0.00105 | 0.105 | 0.105 |
| 6 | 0.9975 | 0.0000245 | 0.00245 | 0.00247 |

Even in the best case only a quarter survives. After 10 layers that is at most $0.25^{10}$, one part in a million. The last column shows something practical: you can
calculate the slope from the *output* alone, and
the forward pass has the output already. The same works for tanh, with $1 - a^2$: at $z = 0.5$ the output is $a = 0.4621$, and the slope is $1 - 0.4621^2 = 0.786$.

**In symbols.**

| Function | Slope | In words | Largest slope |
|---|---|---|---|
| $e^x$ | $e^x$ | the slope is the height | grows without end |
| $\ln x$ | $\frac1x$ | the larger $x$, the flatter | grows without end near 0 |
| $a = \sigma(z)$ | $a (1 - a)$ | the output, times what is missing to 1 | $\frac14$, at $z = 0$ |
| $a = \tanh z$ | $1 - a^2$ | 1 minus the squared output | 1, at $z = 0$ |
| $\ln \sigma(z)$ | $1 - \sigma(z) = \sigma(-z)$ | what is missing to 1 | almost 1, for very negative $z$ |

(The rnn and lstm modules call the output of tanh $h$. So there you find $1 - h^2$.)

![Sigmoid and tanh, their slopes over the input, and their slopes over the output](images/s_slopes.svg)

**What to look at:** on the left, both curves are flat at both ends. In the middle, tanh lets through up to 4 times as much as the sigmoid. On the right there is no $z$
any more. The slope depends only on the output, and
close to the ends of its range it is almost 0.

**Why it is true.** Everything follows from $e^x$.

1. *The slope of the exponential function is its own value.* Nudge $x$ by $h$. Then $e^{x+h} - e^x = e^x (e^h - 1)$. The factor $e^x$ stands in front, and only
   $\frac{e^h - 1}{h}$ is left. For small positive $h$,
   [The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm) puts $e^h$ between two fences, $1 + h$ and $\frac{1}{1 - h}$. Take away 1 and divide by $h$:

   $$1 \le \frac{e^h - 1}{h} \le \frac{1}{1 - h}$$

   For $h = 0.01$ that is between 1 and 1.0101. Both fences go to 1, so what stands between them has to go to 1, too. (For negative $h$ the fences only change places.)
2. *The logarithm* is $e^y$ read backwards: input and output change places. So "up divided by sideways" becomes "sideways divided by up", and the slope is turned upside down. At the point where $e^y$ has
   the height $x$, its slope is $x$. So the logarithm has the slope $\frac1x$ there.
3. *Sigmoid.* Write $a = (1 + e^{-z})^{-1}$ and use the chain rule. The outer slope is $-(1 + e^{-z})^{-2}$, the inner slope is $-e^{-z}$. Together:

   $$\sigma'(z) = \frac{e^{-z}}{(1 + e^{-z})^2} = \frac{1}{1 + e^{-z}} \cdot \frac{e^{-z}}{1 + e^{-z}} = a \cdot (1 - a)$$

   This is at most $\frac14$, because $a (1 - a) = \frac14 - (a - \frac12)^2$: a quarter, minus something that is never negative.
4. *Tanh* is $\frac{s}{c}$ with $s = e^z - e^{-z}$ and $c = e^z + e^{-z}$. These two are each other's slopes: $s' = c$ and $c' = s$. So the quotient rule gives $\frac{c \cdot c - s \cdot s}{c^2} = 1 - a^2$.
5. *The logarithm of a sigmoid.* Chain rule: $\frac1a \cdot a (1 - a) = 1 - a$.

Two results on the way. With $x^n = e^{n \ln x}$ the chain rule gives $e^{n \ln x} \cdot \frac{n}{x} = n x^{n-1}$. That is the [power rule](#rules-for-derivatives) for
every power, also for 0.7 (and $x > 0$). And $2^x = e^{x \ln 2}$ has
the slope $0.693 \cdot 2^x$. Only for the base $e$ is the extra factor 1.

![Tangents of the exponential function that all go one step to the side, and tangents of the logarithm](images/exp_log.svg)

**What to look at:** on the left, every orange triangle is 1 wide and as high as the curve. So the slope is the height. On the right, the logarithm never stops growing,
but at $x = 5$ it grows only $\frac15$ as fast as at $x = 1$.

**What it means for learning.** A tanh unit with the output 0.99 passes on only $1 - 0.99^2 = 0.02$ of a nudge. Such a unit is **saturated**, and the weights in front of
it learn almost nothing. So how can a model learn from an answer
that is *completely* wrong? Its sigmoid is saturated as well. The logarithm in the loss repairs it:

![The pull of an example for two different losses](images/pull.svg)

**What to look at:** the right answer has the score $z$. At $z = -6$ the model is sure of the wrong answer. With the loss $-\ln \sigma(z)$ the slope still has almost full
strength. With a squared error it is 400 times weaker. On the far right
both slopes go to 0. For example, DPO trains a chat model on pairs of a better and a worse answer. Pairs that the model already ranks clearly right hardly change it any more.

**Careful.** *"The slope of the sigmoid is z(1 − z)."* At $z = 2$ this gives $-2$, although the curve goes up everywhere. The formula needs the *output* $a$. Many
programs have a function like `return x * (1 - x);`. It is right
if it receives the output, and wrong if it receives $z$. Always check which one arrives.

**Your turn.** Exercise 1 of the mlp module: change the activation of its worked example from tanh to sigmoid. There $z_1 = 0.5$, then $\hat y = 0.8 a + 0.1$ with
$a = \sigma(z_1)$, and the loss is $\frac12 (\hat y - 0.5)^2$. With tanh the slope of the
loss for $z_1$ is $-0.0191$. What is it with a sigmoid ($\sigma(0.5) = 0.622$)?

<details><summary>Answer</summary>

Forwards: $\hat y = 0.8 \cdot 0.622 + 0.1 = 0.598$, so the error is $+0.098$. Backwards: 0.098 for $\hat y$. Times 0.8 for $a$: 0.0784. Times $0.622 \cdot 0.378 = 0.235$
for $z_1$: **$+0.0184$**. The sign has changed. With tanh the prediction was a
little too low, now it is too high.

</details>

**Where it is used.**
[mlp: the slope of each activation](https://github.com/aman1117/ml/blob/main/mlp/README.md#3-activation-functions) and [exercise 1](https://github.com/aman1117/ml/blob/main/mlp/README.md#13-exercises) ·
[rnn: most memory units are saturated](https://github.com/aman1117/ml/blob/main/rnn/README.md#looking-inside-what-the-memory-h_t-looks-like) ·
[lstm: the slope of each gate](https://github.com/aman1117/ml/blob/main/lstm/README.md#4-backward-pass-bptt-through-an-lstm) ·
[finetuning: how strongly a preference pair pulls](https://github.com/aman1117/ml/blob/main/finetuning/README.md#from-the-rlhf-objective-to-a-classification-loss) ·
[llama: a product rule with a sigmoid inside](https://github.com/aman1117/ml/blob/main/llama/README.md#4-swiglu-and-why-83)

---

## Small changes: linear approximation

**The question.** A page needs 10 services, and each of them works 99.99% of the time. Your target for the page is 99.9%. Can you reach it? Answer in your head.

**Small example.** Start with two services that each fail 1% of the time, because larger numbers are easier to see. If they fail
[independently](../probability/README.md#independence-and-when-it-fails), both work with probability $0.99^2 = (1 - 0.01)^2 = 1 - 0.02 + 0.0001$. It is the square from [Rules](#rules-for-derivatives) again: two
strips, and a corner so small that you can forget it. The shortcut is $1 - 2 \cdot 0.01 = 0.98$. The truth is 0.9801.

Now the ten services. Each takes away 0.01%, so together they take away about 10 · 0.01% = 0.1%. That leaves 99.9%. The whole budget is gone, and nothing else may go
wrong. The exact value is $0.9999^{10} = 0.99900045$. The
shortcut misses it by less than one part in a million.

**In symbols.** Near a point, replace the curve by its tangent:

```math
f(x + h) \approx f(x) + f'(x) \cdot h
```

"The new value is about the old value plus slope times step." This is a **linear approximation**, also called a *first-order* approximation. With the slopes of the last lessons, at the place 0:

| For $x$ near 0 | write | main part of the error | example: $x = 0.1$ |
|---|---|---|---|
| $e^x$ | $1 + x$ | $+\frac12 x^2$ | 1.1052, not 1.1 |
| $1 - e^{-x}$ | $x$ | $-\frac12 x^2$ | 0.0952, not 0.1 |
| $\ln(1 + x)$ | $x$ | $-\frac12 x^2$ | 0.0953, not 0.1 |
| $\frac{1}{1 + x}$ | $1 - x$ | $+x^2$ | 0.9091, not 0.9 |
| $\sqrt{1 + x}$ | $1 + \frac{x}{2}$ | $-\frac18 x^2$ | 1.0488, not 1.05 |
| $(1 + x)^n$ | $1 + n x$ | $+\frac{n(n-1)}{2} x^2$ | $1.1^3 = 1.331$, not 1.3 |

Every error contains $x^2$. So if $x$ becomes 10 times smaller, the error becomes about 100 times smaller. The last row is called the *binomial approximation*. With
$n = -1$ and $n = \frac12$ it gives the two rows above it.

**Why it is true.** *How large can the error be?* On the tangent you walk with a fixed slope. On the curve the slope changes on the way, say by at most $M$ for each unit.
After a distance $t$ the two slopes differ by at most $M t$. So the gap between curve
and tangent grows with a speed of at most $M t$. A gap that grows with *exactly* this speed is $\frac{M}{2} t^2$, because that has the slope $M t$. So after the step $h$:

$$\text{error} \le \frac{M}{2} h^2$$

For $e^{-x}$ with $x \ge 0$ the slope is $-e^{-x}$. It changes by at most 1 for each unit, so $1 - x$ is wrong by at most $\frac12 x^2$. (We used this sentence: "if two
cars start together and one is never faster, it never gets ahead". For cars it is obvious. The
exact proof for functions needs the mean value theorem, and we leave it out.)

*For chances you know even more.* The truth always lies between the two shortcuts:

$$1 - np \le (1 - p)^n \le e^{-np}$$

On the left, you lose the share $p$ in each of $n$ steps, but each time from a rest that has become smaller. So together you lose at most $np$. On the right, $1 - p$ is
at most $e^{-p}$ (the lower fence from the last lesson, for $-p$), and you multiply $n$ of them. The two ends are at
most $\frac12 (np)^2$ apart. So **the product $np$ has to be small**, not only $p$. (And if the steps are not independent? You still lose at most $np$: that is the
[union bound](../probability/README.md#not-or-and).)

The right side is close to the truth as long as each single $p$ is small: for $p$ up to 0.1 it is too high by at most $0.2 p$, whatever $n$ is. That is why it stands in so many formulas. In a
[Bloom filter](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#3-bloom-filters) with $m$ bits,
$kn$ writes leave a bit at 0 with probability $(1 - \frac1m)^{kn} \approx e^{-kn/m}$. The factors may even be different, because exponents add up:
$(1 - p_1)(1 - p_2) \cdots \approx e^{-(p_1 + p_2 + \dots)}$. This turns the
[birthday problem](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#12-unique-ids-without-a-central-counter) into a single exponential.

![Better and better curves for the exponential function, a shortcut that becomes negative, and two errors on log axes](images/small_changes.svg)

**What to look at:** on the left, each further term follows the curve a little longer (see Taylor below). In the middle, each step fails with only 1%, and still the
orange shortcut is useless at $n = 100$. The other shortcut, $e^{-np}$ (green), is hidden under the truth (blue). On the right, the steeper the line, the faster the error disappears.

**When is it good enough?** If you write $x$ for $1 - e^{-x}$, your result is too high by a share of about $\frac{x}{2}$:

| $x$ | 0.01 | 0.1 | 0.5 | 1 | 2 |
|---|---|---|---|---|---|
| $1 - e^{-x}$ | 0.00995 | 0.0952 | 0.393 | 0.632 | 0.865 |
| $x$ is too high by | 0.5% | 5% | 27% | 58% | 131% |

Up to 0.1 it is fine for almost everything. Beyond 0.5 it is only a first guess. Two sections of system-design show what happens when somebody forgets this: a formula for
[lost writes](https://github.com/aman1117/system-design/blob/main/replication/README.md#18-interview-check) says 27% where the truth is about 20%, and a
[break-even rate](https://github.com/aman1117/system-design/blob/main/principal/README.md#21-exercises) comes out as 1.17 instead of 1.81.

**The same idea in other places.** In each row one part is much smaller than another, so only the large part, the *dominant term*, is kept. `./run derivatives/shortcuts` puts real numbers in.

| Exact | Shortcut | Good if |
|---|---|---|
| $1 - e^{-T/M}$, [data loss within a time T](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) | $\frac{T}{M}$ | the mean time $M$ to a loss is much longer than $T$ |
| $1 - (1 - 2^{-f})^{2b}$, [a false match in a cuckoo filter](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#5-cuckoo-filters-and-the-rest-of-the-filter-family) | $\frac{2b}{2^f}$ | the fingerprints have many bits |
| $\ln \frac{1 + \alpha}{1 - \alpha}$, [width of a bucket of a sketch](https://github.com/aman1117/system-design/blob/main/observability/README.md#5-histograms-and-quantile-sketches) | $2 \alpha$ | $\alpha$ is small: $\ln(1 + \alpha)$ gives $\alpha$, and $-\ln(1 - \alpha)$ gives another $\alpha$ |
| $\frac{\lambda}{1 + \lambda T}$, [questions of a busy resolver](https://github.com/aman1117/system-design/blob/main/networking/README.md#2-dns-names-caching-and-ttls) | $\frac1T$ | $\lambda T$ is much larger than 1. Then you may forget the 1 |
| $\frac{N}{2} (\frac{N}{L} + 1)$, [rows read by paging through a table](https://github.com/aman1117/system-design/blob/main/api_design/README.md#4-pagination-offset-vs-keyset-and-cursors-that-cant-lie) | $\frac{N^2}{2L}$ | there are many pages |
| $\frac{4s}{\pi c} - \frac{s^2}{\pi c^2}$, [a moving user changes the map cell](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#20-exercises) | $\frac{4s}{\pi c}$ | a step $s$ is much shorter than a cell $c$ |
| $\sqrt{2MC} - C$, [the best time between two checkpoints](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#63-checkpointing-size-frequency-and-tiers) | $\sqrt{2MC}$ | a save $C$ is much shorter than the time $M$ between two failures |
| $\frac{H(q)}{q}$, [bits for each entry of a rare word](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#3-postings-and-compression-delta--varint-bit-packing) | $\log_2 \frac1q + 1.44$ | the word stands in a small share $q$ of the documents |
| $S (1 - (1 - \frac{p}{S})^g)$, [copies of a chat message](https://github.com/aman1117/system-design/blob/main/interviews/06-chat-system.md#61-the-connection-tier-routing-a-message-to-the-right-socket) | $pg$, or $S$ | the group is small, or huge. In between both are bad: 197 copies, not 300 |

Some shortcuts are only true for enormous numbers. If you throw $n$ balls into $n$ bins, the fullest bin holds about $\frac{\ln n}{\ln \ln n}$ of them. For $n = 10{,}000$ that says 4.1, but
[the truth](https://github.com/aman1117/system-design/blob/main/networking/README.md#8-the-power-of-two-choices-and-why-least-loaded-herds) is almost 7. The parts that were left out are still large.

**Better than a line: Taylor.** The tangent has the right value and the right slope. Add a term $c h^2$, so that the slope also *changes* as it should. The slope of
$c h^2$ is $2ch$, and this grows by $2c$ for each unit. The slope of the curve grows by $f''(x)$ for each unit
("f double prime", the slope of the slope, see the [next lesson](#curvature-minima-and-convexity)). So $c$ has to be $\frac12 f''(x)$:

```math
f(x + h) \approx f(x) + f'(x)\, h + \frac{1}{2} f''(x)\, h^2
```

You can go on: the next term is $\frac16 f''' h^3$, then $\frac{1}{24}$ of the fourth slope times $h^4$. The numbers below the line are $2! = 1 \cdot 2$,
$3! = 1 \cdot 2 \cdot 3$ and $4! = 24$. For $e^x$ at the place 0 all slopes are 1. This gives a sum that never ends, a **power series**:

```math
e^x = 1 + x + \frac{x^2}{2!} + \frac{x^3}{3!} + \frac{x^4}{4!} + \dots
```

Try it for $x = 1$: $1 + 1 + 0.5 + 0.1667 + 0.0417 + 0.0083 = 2.7167$, and $e = 2.7183$. If you stop early, the error is at most the next term, times $e^x$ if $x$ is
positive. (The reason is the sentence about the two cars again, once for each term. We leave out the details.) For every $x$ the factorial $n!$ grows faster than $x^n$, so this error goes to 0. Stopping a
sum early when the rest is tiny is called **truncation**. [Truncated backpropagation](https://github.com/aman1117/ml/blob/main/rnn/README.md#truncated-bptt) does it with the far-away steps of a text.

**Why a gradient check nudges both ways.** $f(x + h)$ and $f(x - h)$ both contain the same $\frac12 f'' h^2$. In the difference it cancels. What is left, divided by $2h$,
is $f'(x)$ plus $\frac16 f''' h^2$. One side alone keeps the error $\frac12 f'' h$. For $w^3$ at $w = 1$ we have $f''' = 6$, so the
error is $h^2$, exactly as we saw in [The derivative](#the-derivative).

**Careful.** *"The risk p is tiny, so 1 − np is fine."* Overwrite random keys, 2,000 times, in a table with 1,000 keys. Each write misses a given key with probability
$1 - 0.001$. The shortcut says that a share of $1 - 2000 \cdot 0.001 = -1$ is never overwritten. A negative share! The
truth is $0.999^{2000} = 0.135$, and here $e^{-2} = 0.135$ is the right shortcut
([a storage engine](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#10-write-read-and-space-amplification-the-rum-conjecture-measured) keeps
13.5% of its first values in this way). Look
at $np$, not at $p$.

**Your turn.** With $n$ random ids of 64 bits, the chance that at least two are equal is about $1 - e^{-x}$ with $x = n^2 / 2^{65}$, and $2^{65} = 3.69 \cdot 10^{19}$.
(a) How large is it for a million ids and for a billion? (b) How wrong is the shortcut $x$ for a billion ids? (c) Why do a thousand times more ids make a repeat
a million times more likely?

<details><summary>Answer</summary>

(a) $10^{12} / (3.69 \cdot 10^{19}) = 2.7 \cdot 10^{-8}$ for a million, and $10^{18} / (3.69 \cdot 10^{19}) = 0.027$, or 2.7%, for a billion. (b) It is too high by a
share of $\frac{x}{2}$, that is 1.4%: 0.0271 instead of 0.0267. (c) $x$ contains $n^2$, and $1000^2$ is a million. As long as $x$ is small, the chance is
simply $x$.

</details>

**Where it is used.**
[estimation: ten dependencies use up the budget](https://github.com/aman1117/system-design/blob/main/estimation/README.md#101-the-nines) ·
[interviews: why random 64-bit ids are not enough](https://github.com/aman1117/system-design/blob/main/interviews/04-unique-id-generator.md#61-choosing-the-scheme) ·
[architecture: lost writes grow like a line, until the line bends](https://github.com/aman1117/system-design/blob/main/architecture/README.md#11-multi-region-active-passive-active-active-and-data-residency) ·
[observability: a ratio becomes a line near its mean](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[mlp: why the check nudges to both sides](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part)

---

## Curvature, minima and convexity

**The question.** A training job saves its state from time to time. A save costs 2 minutes. About every 100 minutes the job crashes and has to repeat everything since the
last save. The best time between two saves is 20 minutes. But your scheduler only offers 15 or 30. How much worse is that: 5%, 25% or
50%?

**Small example.** With $t$ minutes between two saves, the lost share of the time is $W(t) = \frac{2}{t} + \frac{t}{200}$: one save per interval, and every 100 minutes half an interval to repeat, on average.

| $t$ in minutes | 10 | 15 | 20 | 30 | 40 |
|---|---|---|---|---|---|
| saving, $\frac{2}{t}$ | 20% | 13.3% | 10% | 6.7% | 5% |
| repeating, $\frac{t}{200}$ | 5% | 7.5% | 10% | 15% | 20% |
| lost together | 25% | 20.8% | **20%** | 21.7% | 25% |
| slope, in points per minute | $-1.5$ | $-0.39$ | 0 | $+0.28$ | $+0.38$ |

The rules give the slope $W'(t) = -\frac{2}{t^2} + \frac{1}{200}$. It starts negative, passes 0 and becomes positive. So the curve falls, is flat for a moment, and rises.
The bottom is where the slope is 0. With 15 minutes you lose 20.8% instead of 20%. That
is only 4% more. With 30 minutes it is 8% more.

![Lost time with its lowest point, the slope of this curve, and the extra cost near the best value](images/minimum.svg)

**What to look at:** the slope on the left is the height in the middle. It passes 0 exactly at the best value. On the right, the curve near the best value is almost flat:
if you miss it by 10%, you pay half a percent more.

**In symbols.** The slope has a slope, too. It is called the **second derivative**, written $f''(x)$ ("f double prime") or $\frac{d^2 f}{dx^2}$, and it says how strongly
the curve bends. Here $W''(t) = \frac{4}{t^3}$, which is always positive. At a point where the slope is 0:

| Second derivative | The slope goes | The point is |
|---|---|---|
| $f'' > 0$ | from − to + | a **minimum**, a valley |
| $f'' < 0$ | from + to − | a **maximum**, a hill |
| $f'' = 0$ | anything is possible | look at the slope on both sides |

Books call these the first- and the second-derivative test. Near a minimum $x^\ast$ ("x star"), a small miss $\delta$ ("delta") costs

```math
f(x^\ast + \delta) \approx f(x^\ast) + \frac{1}{2} f''(x^\ast)\, \delta^2
```

"Half the bend, times the miss squared."

**Why it is true.**

1. *At the lowest point the slope is 0.* Suppose it were $-0.5$ there. Then a small step to the right would lead lower. But we already stand at the lowest point. If it
   were $+0.5$, a small step to the left would lead lower. So only 0 is left. At a highest point it is the same. (You need room on both sides. If the best value lies at the end of the
   allowed range, the slope there does not have to be 0: [Finding a minimum](../optimization/README.md#finding-a-minimum).)
2. *If the second derivative is positive, it is a valley.* A positive second derivative means that the slope is growing. It is 0 here. So it was negative just before, and
   it is positive just after. The curve comes down, then goes up.
3. *The bottom is flat.* Take Taylor's formula from the [last lesson](#small-changes-linear-approximation). The middle part, slope times step, is 0. Only the square is
   left, and the square of a small number is tiny.

With numbers: $W''(20) = \frac{4}{8000} = 0.0005$. A miss of 2 minutes costs $\frac12 \cdot 0.0005 \cdot 2^2 = 0.001$, which is 0.1 points on top of the 20. For every
cost of the form $\frac{a}{t} + bt$ this becomes a rule that is easy to remember:

> **Miss the best value by 10%, and you pay about half a percent more. Miss it by 20%, and you pay about 2% more.** (Half of $0.1^2$, half of $0.2^2$.)

So take a round number, and spend your time on something else. (The exact rule, also for large misses: [Bowls, saddles and flat regions](../optimization/README.md#bowls-saddles-and-flat-regions).)
The same holds for a Bloom filter. With 10 bits per key, 7 hash functions are best and give 0.82% false
alarms. With 5 it is 0.94%, with 9 it is 0.91%.

**One valley, or several?**

![A valley, a hill, a step and a curve with two valleys, all with flat places](images/slope_zero.svg)

**What to look at:** every orange line has the slope 0. Only in the first picture can you be sure that it marks the best point.

If the second derivative is never negative, *everywhere*, the curve never bends downward. It is called **convex**. Then a point with slope 0 is the lowest point of all,
and there is no second valley. The reason: the slope never falls. So to the left of this point it is never positive, and to the right it is never
negative. The curve can't come down again. (If the second derivative is never positive, the curve never bends upward.
It is called **concave**, and a point with slope 0 is the highest of all.)

For the same reason a convex curve never goes below any of its tangents. To the right of the touching point its slope is at least the slope of the line, to the left it is
at most that. So on both sides the curve can only move away upward. The tangent of $e^x$ at 0 is $1 + x$, so $e^x \ge 1 + x$ for every $x$.
[Jensen's inequality](../expectation/README.md#jensens-inequality) uses this
as well. In the evals module, the second derivative of the loss for $\beta = 1/T$ ($T$ is the temperature of the model) is an average of variances, and a variance is never negative. So this loss has only one valley.

**What "second-order" means.** The slope says in which direction to go, but not how far. A second-order method also uses the bend:

- *Newton's method* goes against the slope by "slope divided by second derivative". If the curve is a parabola, this step lands exactly at the bottom
  ([Solving equations by search](../numerics/README.md#solving-equations-by-search)).
- *GPTQ* rounds the weights of a trained model to 3 or 4 bits, so that the output of each layer changes as little as possible. Without rounding this change is 0, its
  lowest value, so its slope is 0 there. A rounding error $\delta$ then costs $\frac12 f'' \delta^2$, and the second
  derivatives say which errors hurt most. For many weights they form a table, the **Hessian** ([Symmetric matrices and quadratic bowls](../eigen_svd/README.md#symmetric-matrices-and-quadratic-bowls)).

**Careful.** *"The slope is 0, so I have found the best value."* It can also be the worst one. An answer that is "yes" with probability $p$ has the
[variance](../expectation/README.md#variance) $p (1 - p)$. Its slope $1 - 2p$ is 0 at $p = \frac12$, and there the answer is *most* uncertain. And a cost curve can have a
flat step in the middle, like $x^3$ at 0. Look at the slope on both sides, or at the second derivative.

**Your turn.** One server needs the time 1 for a job. A cluster of $n$ servers needs $0.049 + g(n)$ with $g(n) = \frac{0.95}{n} + 0.001 n$, because the servers also wait
for each other. (a) Find the best $n$ with the derivative. (b) How do you know that it is a minimum of $g$, and the only one? (c) With the best $n$ the
cluster is 9.04 times as fast as one server. You can only buy 25 servers. Guess: is it now 9% slower than that, or 1%?

<details><summary>Answer</summary>

(a) $g'(n) = -\frac{0.95}{n^2} + 0.001$. This is 0 for $n^2 = 950$, so $n = 30.8$. (b) $g''(n) = \frac{1.9}{n^3}$ is positive for every $n > 0$. So $g$ is convex and has
one valley. (c) 1%: the cluster is 8.93 times as fast as one server. The top of a hill is as flat as the bottom of a valley.

</details>

**Where it is used.**
[interviews: how often should a training job save its state](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#63-checkpointing-size-frequency-and-tiers) ·
[architecture: how often to take a snapshot](https://github.com/aman1117/system-design/blob/main/architecture/README.md#5-event-sourcing-and-cqrs-from-scratch) ·
[storage engines: the best number of hash functions, and why one or two more hardly matter](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#8-bloom-filters-and-the-lsm-read-path) ·
[estimation: where the throughput of a cluster has its peak](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) ·
[evals: slope and curvature of the temperature fit](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) ·
[serving: GPTQ and its second-order information](https://github.com/aman1117/ml/blob/main/serving/README.md#6-quantization)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The limit is the value at that point." | The number of tries at p = 1 is 0/0, but its limit is 3. | The limit is what the neighbours agree on. |
| "The slope tells me the change for one whole step." | Slope −16, but one step changes the loss by −12. | It holds for small steps. The curve bends. |
| "The smaller the step, the better the measured slope." | With a step of 10⁻¹⁷ the computer finds the slope 0. | Both sides, a step of about 10⁻⁵, `double`. |
| "The slope of a product is the product of the slopes." | x · x has the slope 2x, not 1. | One strip for each side: u'v + uv'. |
| "Take the outer slope at x." | The square in (2w − 10)² sees −4, not 3. | Take it at the inner value. |
| "The slope of the sigmoid is z(1 − z)." | At z = 2 this is negative. | a(1 − a), with the output a. |
| "p is small, so 1 − np is fine." | 2,000 steps with 0.1% give −1. | The product np must be small. |
| "Slope 0 means the best value." | Peaks and steps have the slope 0, too. | Check both sides, or the second derivative. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule
use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A cost is $f(x) = 4x^3$. The power rule gives $f'(x) = 4 \cdot 3x^2 = 12x^2$. How steep is it at $x = 2$? And by about how much does the cost grow when $x$ goes from 2 to 2.01?

<details><summary>Answer</summary>

$12 \cdot 4 = 48$. The cost grows by about $48 \cdot 0.01 = 0.48$. (Exactly: 0.4824.)

</details>

**2.** *(Finish the last two steps.)* A neuron predicts $\hat y = wx + b$ with $w = 2$, $x = 3$ and $b = 1$. The right answer is 5, and the loss is
$\frac12 (\hat y - 5)^2$. Forwards: $\hat y = 7$. Backwards: the slope for $\hat y$ is $7 - 5 = 2$. So the slope for $b$ is … and the slope for $w$ is … . Should $w$ go up or down?

<details><summary>Answer</summary>

For $b$: $2 \cdot 1 = 2$. For $w$: $2 \cdot x = 6$. The slope is positive: more weight, more loss. So $w$ should go down.

</details>

**3.** A page needs 30 services. Each of them is up 99.99% of the time. In your head: how many hours per year is the page down? (A year has about 8,760 hours.)

<details><summary>Answer</summary>

30 · 0.01% = 0.3% of the time. 0.3% of 8,760 hours is about 26 hours. The product $np = 0.003$ is tiny, so the shortcut is good: the exact value is 26.2 hours and the shortcut says 26.3.

</details>

**4.** A colleague checks a backward pass with `(f(x + h) - f(x)) / h` and `h = 1e-12`, and says: "By my formula the slope is 3, but I measure 3.0003. My formula must be wrong." What do you answer?

<details><summary>Answer</summary>

The formula is probably right. The step is too small. Rounding errors of about $10^{-16}$ are divided by $10^{-12}$, so an error of $10^{-4}$ is normal. Nudge to both
sides with $h = 10^{-5}$. Then about 10 digits are right.

</details>

**5.** You give random 40-bit ids to 100,000 objects. How likely is it that at least two of them are equal? ($2^{40} = 1.1 \cdot 10^{12}$.)

<details><summary>Answer</summary>

There are about $\frac{n^2}{2} = 5 \cdot 10^9$ pairs ([Counting links and pairs](../counting/README.md#counting-links-and-pairs)). Each pair is equal with probability
$1 / (1.1 \cdot 10^{12})$. So $x = 5 \cdot 10^9 / (1.1 \cdot 10^{12}) = 0.0045$. This is small, so the chance is about the same number: 0.45%.

</details>

**6.** A service gets 500 requests per second, and this grows by 20 every month. A response has 40 KB, and this grows by 1 KB every month. How fast does the bandwidth
grow at the moment, in KB/s per month? How many percent per month is that?

<details><summary>Answer</summary>

Bandwidth is a product, so take the product rule: $20 \cdot 40 + 500 \cdot 1 = 800 + 500 = 1{,}300$ KB/s per month. The bandwidth now is $500 \cdot 40 = 20{,}000$ KB/s,
so that is 6.5%. Look: it is the 4% of the requests plus the 2.5% of the size. In a product, small growth rates add up.

</details>

**7.** A cache with $C$ GB costs $3C$ dollars per month for memory and $\frac{1200}{C}$ dollars for the reads that miss it. (a) What is the best size? (b) You can only
buy 16 GB or 32 GB. Which one, and how much more than the best do you pay?

<details><summary>Answer</summary>

(a) The slope is $3 - \frac{1200}{C^2}$. It is 0 for $C^2 = 400$, so 20 GB, and both parts cost 60 dollars. (b) 16 GB costs $48 + 75 = 123$ dollars, only 2.5% more
than 120. 32 GB costs $96 + 37.5 = 133.5$ dollars, 11% more. Take 16.

</details>

**8.** In a recurrent network a unit computes $h = \tanh(w h_{\text{old}} + x)$ with $w = 1$ and a new input $x$ in every step. Its output is 0.9 at each of 5 steps. How much of a nudge of the first $h_{\text{old}}$ arrives
after 5 steps? What if its outputs were close to 0?

<details><summary>Answer</summary>

Each step multiplies the nudge by $(1 - 0.9^2) \cdot w = 0.19$. After 5 steps $0.19^5 = 0.00025$ is left, almost nothing. Close to 0 the slope of tanh is 1, so almost all of it arrives.

</details>

**9.** To make a model less (or more) sure of itself, you multiply all its scores by a number $\beta$ ("beta"). At $\beta = 1$ the slope of the loss for $\beta$ is
$+1.1$. Should $\beta$ go up or down? Was the model too sure or not sure enough?

<details><summary>Answer</summary>

The slope is positive, so a larger $\beta$ makes the loss larger. $\beta$ should go down. Smaller scores lie closer together, so the model becomes less sure. It was too
sure. (The temperature is $\frac{1}{\beta}$, and it goes up.)

</details>

**10.** Your measured slope has an error of $10^{-2}$ with the step $10^{-1}$, and an error of $10^{-6}$ with the step $10^{-3}$. On a
[log-log plot](../exponents_logs/README.md#log-scales-and-log-log-plots) this is a straight line. How steep is it, and did you nudge to one side or to both?

<details><summary>Answer</summary>

The step became 100 times smaller and the error 10,000 times smaller. $10{,}000 = 100^2$, so on the log-log plot the line has the slope 2, and the error is like $h^2$. You nudged to both sides.

</details>

**11.** *(Explain it.)* A friend asks: "What is a derivative, and why does training a network need it?" Answer in three sentences.

<details><summary>One possible answer</summary>

It says how far the output moves for each unit that you move the input, if the move is very small. For the loss of a network its sign tells you whether a weight should go
up or down, and its size tells you how much this weight matters. Training calculates it for every weight, moves every weight a little in
the good direction, and repeats.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is a derivative? Use a weight and a loss as the example.</summary>

Change the weight by a tiny amount and look how much the loss changes. The quotient "change of the loss / change of the weight" settles at one number when the change goes
to 0. That is the derivative. A negative one means that a larger weight lowers the loss. Its size says how strongly the loss reacts.

</details>

<details><summary>2. How do you test a gradient that you derived by hand? Why both sides, and why not the smallest possible step?</summary>

Compare it with $\frac{f(x + h) - f(x - h)}{2h}$. With one side the error is about as large as $h$. With both sides the bend of the curve cancels, and the error is about
as large as $h^2$. A very small step makes rounding errors of $10^{-16}$ large, because they are divided by $h$. In `double`, $h = 10^{-5}$ gives about 10 right digits.

</details>

<details><summary>3. Why can't you train a gate that is exactly 0 or 1?</summary>

Its slope is 0 everywhere except at the jump. A small change of any weight in front of it changes nothing, so the gradient is 0 and gives no direction. A sigmoid is a
soft version of the switch. It has a slope everywhere, so gradient descent can move it.

</details>

<details><summary>4. Explain the chain rule. Why does backpropagation go backwards?</summary>

If the prediction moves twice as far as the weight, and the loss moves −8 times as far as the prediction, then the loss moves −16 times as far as the weight: slopes along
a chain are multiplied. There is one loss and there are millions of weights. Going backwards, the slope of the loss for a late value is calculated once and then
used for everything in front of it.

</details>

<details><summary>5. Sigmoid, tanh, ReLU: how much of a gradient do they let through?</summary>

The sigmoid at most $\frac14$, tanh at most 1, and both almost nothing when they are saturated. ReLU lets everything through if its input is positive, and nothing if it
is negative. After 10 sigmoid layers at most $0.25^{10}$, a millionth, is left. That is one reason why deep networks moved to ReLU and its relatives.

</details>

<details><summary>6. Ten dependencies with 99.99% each. What is the availability of the whole? How good is your shortcut, and when does it break?</summary>

About 100% − 10 · 0.01% = 99.9%. The shortcut $1 - np$ is never too high, and it is too low by at most $\frac12 (np)^2$, here 0.0000005. It breaks when $np$ comes near 1,
even if $p$ is tiny. Then use $e^{-np}$.

</details>

<details><summary>7. The best interval between two checkpoints is 20 minutes, but you can only choose 15 or 30. What do you lose, and why so little?</summary>

4% or 8% more lost time than with the best interval. At the best value the slope is 0, so the first thing that counts is the square of the miss. For a cost
$\frac{a}{t} + bt$, a miss of 10% costs half a percent.

</details>

<details><summary>8. When does a slope of 0 guarantee the best value of all?</summary>

If the function is convex, that is, if its second derivative is never negative. Then the slope never falls, so there is only one valley. Without convexity a slope of 0
can be a valley, a hill or a step, and a valley doesn't have to be the deepest one. The loss of a neural network is not convex.

</details>

## Resources

- [3Blue1Brown: The paradox of the derivative](https://www.3blue1brown.com/lessons/derivatives): slope at one point, with moving pictures. A later chapter draws the
  [product rule and the chain rule](https://www.3blue1brown.com/lessons/chain-rule-and-product-rule).
- [Calculus Made Easy](https://calculusmadeeasy.org/) by Silvanus P. Thompson (1910): short, friendly and free. Chapter II, "On different degrees of smallness", is about the small corner of the square.
- [MIT 18.01SC Single Variable Calculus](https://ocw.mit.edu/courses/18-01sc-single-variable-calculus-fall-2010/): a complete course with videos, problems and solutions.
- [CS231n: Gradient checks](https://cs231n.github.io/neural-networks-3/#gradcheck): practical advice for measuring gradients of real networks.
- Next in this repo: [Integrals](../integrals/README.md) or, for machine learning, [Gradients and backpropagation](../backprop/README.md).
