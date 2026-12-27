# Optimization

To optimise means to find the best value of something that you may choose: the number of groups in a search index, the time between two backups, or
all 67,000 weights of a network. This module starts with one number and a pencil. It ends with the rules that train every model of the ml repo.

**After this module** you can find the best point of a trade-off by hand, see before you start a program that its learning rate is too large,
calculate a step of Adam, and explain why the first weights of a network are described by a *standard deviation*.

**Before you start:** you need the slope of a curve ([The derivative](../derivatives/README.md#the-derivative)) and the gradient
([Partial derivatives and the gradient](../backprop/README.md#partial-derivatives-and-the-gradient)). Four lessons (stochastic gradients, schedules,
regularisation, starting weights) also use the standard deviation. For them, read [Averages and spread](../expectation/README.md) up to
[Adding random quantities](../expectation/README.md#adding-random-quantities). Quick test: the slope of $x^2$ at $x = 3$ is 6, and the sum of two
coins of ±1 has the variance 2. If you can say why, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Finding a minimum](#finding-a-minimum) | How many groups, how many hashes, how often a snapshot? |
| [Gradient descent and the step size](#gradient-descent-and-the-step-size) | How can a step downhill make the loss explode? |
| [Bowls, saddles and flat regions](#bowls-saddles-and-flat-regions) | The gradient is 0. Are we done? |
| [Stochastic gradients](#stochastic-gradients) | How can 32 examples replace a million? |
| [Momentum and Adam](#momentum-and-adam) | How can one learning rate suit every weight? |
| [Learning-rate schedules](#learning-rate-schedules) | Why start slowly, and why slow down again? |
| [Regularisation](#regularisation) | How can it help to hold a model back? |
| [Starting weights](#starting-weights) | Why are random weights described by a standard deviation, and why by this one? |
| [Optimising under a constraint](#optimising-under-a-constraint) | How do I split a fixed budget? |

| File | What it shows |
|---|---|
| `starting_weights_visual.cpp` | **Step by step in your terminal:** why the first weights are random, and why a standard deviation describes them. Press Enter for each step. |
| `step_size.cpp` | Gradient descent with a learning rate that you choose. Predict: does it arrive, jump or explode? |
| `optimizers.cpp` | A race of SGD, momentum, AdaGrad and Adam down a narrow valley. Then noisy gradients, with and without a schedule. |
| `deep_signal.cpp` | How large the numbers and the gradients are in every layer of a deep network, for a standard deviation that you choose. |
| `optimizers.hpp`, `nets.hpp`, `examples.hpp` | The small functions behind these programs. `optimizers.hpp` has the same rules and names as [the optimizers of the ml repo](https://github.com/aman1117/ml/blob/main/autograd/README.md#optimizers-optimhpp). |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module optimization`). |
| `optimization_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom. Do you mainly want to know about the starting weights? That lesson stands on its own. Read
[Adding random quantities](../expectation/README.md#adding-random-quantities), then [Starting weights](#starting-weights), and run
`./run optimization/starting_weights_visual`. Do the [mixed practice](#mixed-practice) on another day.

---

## Finding a minimum

**The question.** You want to find the nearest of 10,000 stored vectors without comparing with all of them. So you sort them into groups of equal
size. A query is first compared with the centre of every group, and then with all vectors of the best group. How many groups do you make: 10, 100 or
1,000? Guess first.

**Small example.** Count the comparisons for one query:

| Groups | With the centres | With the vectors of one group | Together |
|---|---|---|---|
| 10 | 10 | 1,000 | 1,010 |
| 100 | 100 | 100 | **200** |
| 1,000 | 1,000 | 10 | 1,010 |

More groups make the first cost larger and the second one smaller. The sum is smallest in between, and there both costs are *equal*.

**In symbols.** Let $x$ be the number that you may choose. One cost falls with $x$, the other one grows:

```math
f(x) = \frac{a}{x} + b x \qquad\Rightarrow\qquad x^\ast = \sqrt{\frac{a}{b}} \qquad f(x^\ast) = 2 \sqrt{a b}
```

"The best x, called x star, is the root of a over b. The lowest cost is two times the root of a times b." Here $a = 10000$ and $b = 1$, so
$x^\ast = 100$ and the cost is 200. This is the **square-root rule**. The function $f$ is called the cost, the loss or the **objective**. The place of
its minimum is its [argmin](../notation/README.md#max-min-and-argmax).

**Why it is true.** Call the two costs $u = a/x$ and $v = b x$.

1. Their product never changes: $u \cdot v = a b$. In the table: $10 \cdot 1000 = 100 \cdot 100 = 1000 \cdot 10$.
2. For any two numbers, $(u + v)^2 = (u - v)^2 + 4 u v$. Multiply out both sides to check it.
3. The part $4 u v$ is fixed. So the sum is smallest when $(u - v)^2$ is smallest. A square is never below 0, and it is 0 when $u = v$.
4. From $a/x = b x$ follows $x^2 = a/b$. The sum is then $\sqrt{4 a b} = 2 \sqrt{a b}$.

Steps 2 and 3 are known as the **AM–GM inequality**: for positive numbers, $\frac{u + v}{2} \ge \sqrt{u v}$.

**The general way: look for the slope 0.** At a minimum inside the allowed range the slope must be 0. If it were positive, a small step to the left
would be lower. If it were negative, a small step to the right. For our cost, $f'(x) = -\frac{a}{x^2} + b = 0$ gives $x^2 = a/b$ again.

In words: one more group costs $b = 1$ comparison and saves about $a/x^2$. With 50 groups it saves 4, with 100 groups 1, with 200 groups only a
quarter. Go on as long as the next step saves more than it costs. (Textbooks say: *marginal cost equals marginal benefit*.)

![Two costs and their sum, and the saving of one more group](images/square_root_rule.svg)

**What to look at:** on the left, the black sum has its lowest point where the two coloured costs cross. On the right the same question, asked step by
step: more groups pay off until the blue saving falls to the orange cost.

**Careful.** *"The slope is 0, so this is the minimum."* It can also be a maximum, or a flat place like the one of $x^3$ at 0
([Curvature, minima and convexity](../derivatives/README.md#curvature-minima-and-convexity) shows how to tell them apart). And the best point can lie
at the end of the range: if at most 64 groups are allowed, 64 is best, although the slope is not 0 there. So compare all points with slope 0, all
corners of the curve and both ends. If $x$ must be a whole number, look at the whole numbers on both sides.

**No formula? Try them all.** A Bloom filter with 10 bits per key and $k$ hash functions says a wrong "maybe" with the probability
$(1 - e^{-k/10})^k$. Only small whole numbers $k$ make sense, so calculate every one:

| $k$ | 1 | 4 | 6 | 7 | 8 | 10 | 15 |
|---|---|---|---|---|---|---|---|
| wrong "maybe" | 9.5% | 1.18% | 0.84% | **0.82%** | 0.85% | 1.02% | 2.27% |

With few cases, trying them all is a proof. For a number with decimals you can try a grid of points (**grid search**), and then a finer grid around
the best one.

**Three relatives:**

| Situation | Rule | Example |
|---|---|---|
| One answer for a whole range, with the smallest worst error | make the errors at both ends equal | a request took 40 to 60 ms: answer 48. It is 20% above 40 and 20% below 60. |
| A sum of independent choices | take the cheaper option for each one alone | push or pull, decided for every single follower |
| Two options | find where they cost the same ([Break-even points](../decisions/README.md#break-even-points)) | copy the small table to all workers, or shuffle both tables |

**Your turn.** An event log is replayed from its last snapshot. With a snapshot every $N$ events, the work per event is $50/N$ for writing snapshots
and $N/2$ for replaying. Which $N$ is best, and what does it cost? What does $N = 20$ cost?

<details><summary>Answer</summary>

$a = 50$ and $b = 1/2$, so the best $N$ is $\sqrt{100} = 10$. Both parts cost 5, together 10. With $N = 20$ it is $2.5 + 10 = 12.5$. Twice the best
value costs only 25% more: the bottom is flat. More about that in [Bowls, saddles and flat regions](#bowls-saddles-and-flat-regions).

</details>

**Where it is used.**
[rag: how many clusters for 100,000 vectors](https://github.com/aman1117/ml/blob/main/rag/README.md#8-vector-indexes-exact-ivf-pq-hnsw) ·
[distributed: how many layers between two checkpoints](https://github.com/aman1117/ml/blob/main/distributed/README.md#5-activation-checkpointing) ·
[architecture: how often to take a snapshot](https://github.com/aman1117/system-design/blob/main/architecture/README.md#5-event-sourcing-and-cqrs-from-scratch) ·
[caching: memory cost against database cost](https://github.com/aman1117/system-design/blob/main/caching/README.md#12-the-cost-model-ram-dollars-vs-database-dollars) ·
[observability: one answer for a whole bucket](https://github.com/aman1117/system-design/blob/main/observability/README.md#5-histograms-and-quantile-sketches)

---

## Gradient descent and the step size

**The question.** The mlp module starts three runs at the same point. With the learning rate 0.02 the loss falls slowly. With 0.15 it falls to almost
0. With 0.205 it *rises*, from 17 to 83 in 25 steps, although every step goes downhill. How can that be, and where exactly is the limit?

**Small example.** One weight $w$ and the loss $L = w^2$. Its slope is $2w$. Start at $w = 4$ and always step against the slope:
$w \leftarrow w - \eta \cdot 2w$. The number $\eta$ ("eta") is the **learning rate** or step size.

| $\eta$ | One step multiplies $w$ by | $w$ after 0, 1, 2, 3 steps | |
|---|---|---|---|
| 0.25 | 0.5 | 4, 2, 1, 0.5 | arrives, always on the same side |
| 0.5 | 0 | 4, 0, 0, 0 | arrives in one step |
| 0.75 | −0.5 | 4, −2, 1, −0.5 | jumps over the minimum, but arrives |
| 1 | −1 | 4, −4, 4, −4 | never arrives |
| 1.25 | −1.5 | 4, −6, 9, −13.5 | explodes |

Look at the last row. The slope at 4 is 8, so the step is 10 long, but the minimum is only 4 away. The direction is right and the length is wrong. The
step ends at −6, where the slope is even steeper, so the next step is longer still.

**In symbols.** Take a loss $L = \frac{1}{2} a w^2$. Its slope is $a w$, so one step is

```math
w \leftarrow w - \eta \frac{dL}{dw} = (1 - \eta a) \, w \qquad \text{it arrives exactly when} \qquad 0 < \eta < \frac{2}{a}
```

"The new w is w minus eta times the slope." The number $a$ is the [curvature](../derivatives/README.md#curvature-minima-and-convexity): it says how
fast the slope changes. In the example $a = 2$, so the limit is 1. The best choice is $\eta = 1/a$: one step.

![Three walks on a parabola, and the factor of one step](images/step_size.svg)

**What to look at:** the arrows in the top row. On the left each step is shorter than the one before. On the right it is longer. Below, the black line
shows the factor of one step for every learning rate: under the dashed line the distance shrinks, above it the distance grows.

**Why it is true** for a parabola: after $t$ steps, $w$ has been multiplied $t$ times by the same number, so $w_t = (1 - \eta a)^t \cdot w_0$. This
goes to 0 exactly when the number lies between −1 and 1. And $-1 < 1 - \eta a < 1$ is the same as $0 < \eta a < 2$.

**And for any other loss?** Suppose the slope changes by at most $a$ when $w$ changes by 1. You stand where the slope is $g$, and walk the distance
$d = \eta g$ downhill.

1. On the way the slope may become smaller, but after the distance $t$ it is still at least $g - a t$, and at the end at least $g - a d$. So its
   average on the way is at least $g - \frac{1}{2} a d$.
2. The loss falls by distance times average slope, so by at least $d \cdot (g - \frac{1}{2} a d)$. Put in $d = \eta g$: at least
   $\eta g^2 \cdot (1 - \frac{1}{2} \eta a)$.
3. The bracket is positive exactly when $\eta < 2/a$. Then every step lowers the loss, as long as $g$ is not 0.

It is the same limit, for every shape. (Test it with $w = 4$ and $\eta = 0.25$: $g = 8$, $d = 2$, and the loss falls by $2 \cdot (8 - 2) = 12$, from
16 to 4.) A loss that is never below 0 can't lose a fixed amount again and again. So the falls go to 0, and with them the slopes: with such an $\eta$,
gradient descent always comes to a flat place. (This place can be endlessly far away. On the loss $e^{-w}$ the weight moves on for ever, but more and
more slowly.) Which kind of flat place? That is the [next lesson](#bowls-saddles-and-flat-regions).

**Two weights: the steep one sets the limit, the flat one sets the speed.** The loss in the mlp module is $\frac{1}{2}(w_1^2 + 10 w_2^2)$, with the
curvatures 1 and 10. Both weights share one $\eta$. The steep weight $w_2$ needs $\eta < 2/10$: that is why 0.205 explodes. But with 0.15, the flat
weight $w_1$ shrinks only by the factor 0.85 per step. The largest curvature divided by the smallest, here 10, is the **condition number**. With 1,000
instead of 10, $w_1$ needs thousands of steps. The [optimizers](#momentum-and-adam) help here.

**If you know the curvature,** take $\eta = 1/a$. The step is then slope divided by curvature, and on a parabola it arrives at once. This is *Newton's
method* ([Solving equations by search](../numerics/README.md#solving-equations-by-search)). On other losses the full step can jump too far, even across
the valley. The evals module then halves the step until the loss falls. For one number the curvature is easy to calculate. For a million weights it is a
table with a million rows and columns, which is too much.

**If new data arrives every hour,** you don't start again. Take a few steps on the new examples from the weights that you have. This is called
*online* learning.

**Careful.** *"The loss goes up, so my gradient is wrong."* Perhaps, but first divide the learning rate by 10. If the loss falls now, the gradient is
probably right, and only the step was too long.

**Your turn.** The loss is $3w^2$ and you start at $w = 2$. Which learning rates arrive? What does $\eta = 0.3$ do in the first two steps?

<details><summary>Answer</summary>

The slope is $6w$, so $a = 6$ and the limit is $2/6 = 0.33$. The rate 0.3 is just below it. One step multiplies $w$ by $1 - 0.3 \cdot 6 = -0.8$: from
2 to −1.6 to 1.28. It jumps over the minimum every time, but it arrives.

</details>

**Where it is used.**
[mlp: the three learning rates](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) ·
[mlp: exercise 5, the rates 0.01, 0.5 and 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#13-exercises) ·
[evals: Newton's method for one temperature](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) ·
[ad serving: a click model that is trained further every hour](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#62-pctr-and-pcvr-in-the-request-path-features-latency-calibration)

---

## Bowls, saddles and flat regions

**The question.** LoRA adds the product of two small matrices, $A B$, to a big weight matrix. The finetuning module starts with a random $A$ and with
$B = 0$. Why not with two zeros? Then training would never start. There is no error message, the loss just stays where it is. But it is not at its
minimum. What kind of place is this?

**Small example.** Shrink $A$ and $B$ to one number each. Their product should become 1, so the loss is $L = \frac{1}{2}(AB - 1)^2$. The two slopes
are $dA = (AB - 1) \cdot B$ and $dB = (AB - 1) \cdot A$. (As in the mlp module, $dA$ is short for $\partial L / \partial A$, the slope when only $A$
changes.)

| Start | $L$ | $dA$ | $dB$ | What happens |
|---|---|---|---|---|
| $A = 0$, $B = 0$ | 0.5 | 0 | 0 | nothing, for ever |
| $A = 1$, $B = 0$ | 0.5 | 0 | −1 | $B$ grows, then $A$ moves too, and the product becomes 1 |
| $A = 1$, $B = 1$ | 0 | 0 | 0 | nothing: this is a goal |

The first and the last row both have only slopes of 0. Look around the point (0, 0):

- go to (0.5, 0.5): $L = \frac{1}{2}(0.25 - 1)^2 = 0.28$, *lower* than 0.5,
- go to (0.5, −0.5): $L = \frac{1}{2}(-0.25 - 1)^2 = 0.78$, *higher* than 0.5.

Down in one direction and up in another: this is a **saddle point**, like the middle of a saddle on a horse, or the highest point of a road between
two mountains.

![A loss with a saddle seen from above, and three training curves](images/saddle.svg)

**What to look at:** on the left, green is low and violet is high. At the red point both meet. On the right, the orange run starts only a thousandth
away from the red point. It looks finished for 50 steps, and then it falls.

**In symbols.** A place where all slopes are 0 is a **stationary point**. The curvature in all directions tells you its kind:

| Curvature | Kind |
|---|---|
| upwards in every direction | local minimum, a bowl |
| downwards in every direction | local maximum |
| upwards in some directions, downwards in others | saddle point |
| 0 in some directions, the others all upwards or all downwards | not decided yet, look further |

The best kind of loss has only one bowl. A function is **convex** if a straight line between any two of its points never runs below the curve. For the
point in the middle this means

```math
L\left(\frac{u + v}{2}\right) \le \frac{L(u) + L(v)}{2}
```

"The loss halfway between u and v is at most the average of their losses."

(In [Curvature, minima and convexity](../derivatives/README.md#curvature-minima-and-convexity), convex means that the second derivative is never negative.
For a smooth curve both mean the same. This is how the old meaning gives the new one: the curve never goes below its tangent in the middle. So the
average of its two ends is at least the average of the tangent there, and that is the height in the middle.)

**Why it is true** that a convex loss has no wrong valleys. Let $w$ be a local minimum: nothing *near* it is lower. Suppose that somewhere far away
there is a lower point $v$.

1. Walk in a straight line from $w$ to $v$. Convex means: on the way the loss is never above the straight line from $L(w)$ to $L(v)$.
2. This line goes down from its first step on, because $L(v)$ is lower.
3. So right next to $w$ there are lower points. But $w$ was a local minimum. The two can't both be true.

So there is no lower $v$: in a convex loss every local minimum is the best point. Fitting a line, logistic regression and finding the best $1/T$ for a
temperature $T$ are such problems.

**The loss of a network is not convex.** The small example shows it. The points (1, 1) and (−1, −1) both have the loss 0. Halfway between them is
(0, 0) with the loss 0.5, which is more than the average 0. Large networks have the same problem: exchange two hidden neurons together with their
weights, and the loss is the same. Halfway between these two versions both neurons are equal, and
[two equal neurons do the work of one](#starting-weights).

**How do you leave a saddle?** Only the exact point holds you, and the few starts that run exactly into it (here the line $A = -B$). Start at (0.001,
0.001) with $\eta = 0.1$. Every step multiplies both numbers by about 1.1. For 58 steps the loss hardly moves (from 0.5 to 0.45). After 23 more it is
below 0.01. A loss curve with a long flat part and a sudden fall often looks like this. Random first weights and the noise of small batches both keep
you away from the exact point.

With many weights, saddles are the normal case. A flat place is a minimum only if *every* direction goes up, and among a million directions one way
down is enough to leave. (This is an idea, not a proof.)

**A flat bottom is good news.** Near a minimum the loss grows only with the *square* of your mistake
([Curvature, minima and convexity](../derivatives/README.md#curvature-minima-and-convexity)). For the [square-root rule](#finding-a-minimum) you can
say exactly how little a mistake costs. Choose $c$ times the best $x$. Then one cost is multiplied by $c$ and the other one is divided by $c$, so the
total becomes $\frac{1}{2}(c + \frac{1}{c})$ times as large. Twice the best value costs 25% more, and 1.2 times the best value only 1.7% more. The
Bloom filter from above behaves the same: 0.94% with 5 hash functions and 0.91% with 9, instead of 0.82% with 7.

**Careful.** *"The loss has stopped falling, so the training is finished."* It may be waiting next to a saddle.

**Your turn.** $L(w) = w^4 - 2w^2$ has the slope $4w^3 - 4w = 4w(w - 1)(w + 1)$. Find all places with slope 0. Which kind are they? Where does
gradient descent with small steps end if it starts at 0.1?

<details><summary>Answer</summary>

The slope is 0 at −1, 0 and 1. The loss is −1 at both ends and 0 in the middle. So −1 and 1 are two equally good minima, and 0 is a local maximum. At
0.1 the slope is about −0.4. It is negative, so $w$ grows and ends at 1. From −0.1 it would end at −1: the start decides.

</details>

**Where it is used.**
[finetuning: why B = 0 and A random](https://github.com/aman1117/ml/blob/main/finetuning/README.md#initialization-why-b--0-and-a-random) ·
[mlp: noise helps to leave bad spots](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) ·
[evals: a loss with one valley and no second one](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) ·
[probabilistic: the minimum is flat, 5 or 9 hashes are fine too](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#3-bloom-filters)

---

## Stochastic gradients

**The question.** The exact gradient is an average over all training examples. With a million examples, every step costs a million calculations. The
training loops of the ml repo use 32 random examples per step instead. How can so few examples be enough?

**Small example.** Fit one number $w$ to four data points: 1, 3, 5 and 7. The loss of one example $x$ is $\frac{1}{2}(w - x)^2$, so its slope is
$w - x$. At $w = 8$ the four slopes are 7, 5, 3 and 1. The exact gradient is their average, 4. Now take only two random examples. There are six
possible batches:

| Slopes in the batch | 7, 5 | 7, 3 | 7, 1 | 5, 3 | 5, 1 | 3, 1 | average of all six |
|---|---|---|---|---|---|---|---|
| Gradient of the batch | 6 | 5 | 4 | 4 | 3 | 2 | **4** |

One batch can be wrong by 2. But on average the batches are exactly right, and all six agree on the most important thing: $w$ is too large.

**In symbols.** Look at one weight; a network does the same for all its weights at once. Let $g_i$ be the gradient of example $i$, let $\nabla L$
("the gradient of L") be the average of all of them, and $\sigma$ their standard deviation. For a random batch of $B$ examples:

```math
g = \frac{1}{B} \sum_{i \in \text{batch}} g_i \qquad\qquad \mathbb{E}[g] = \nabla L \qquad\qquad \mathrm{std}(g) \approx \frac{\sigma}{\sqrt{B}}
```

"The gradient of a batch is right on average, and its typical error is sigma divided by the root of the batch size." An estimate that is right on
average is called **unbiased**. Following such noisy gradients is **stochastic gradient descent**, SGD for short. *Stochastic* means random.

**Why it is true.**

- *Right on average.* Each of the $B$ places of the batch is equally likely to hold any example. So the expected gradient at one place is the average
  of all $g_i$, which is the exact gradient. The average of $B$ such places has the same expected value
  ([Linearity of expectation](../expectation/README.md#linearity-of-expectation)).
- *Its typical error.* The average of $B$ independent values has a standard deviation that is $\sqrt{B}$ times smaller
  ([Adding random quantities](../expectation/README.md#adding-random-quantities)).

Test it: the four slopes have the variance 5, so the rule promises $5/2 = 2.5$. The six batches have the variance $10/6 = 1.67$, a little less. The
reason: two *different* examples describe the data a little better than two independent draws. For a batch of 32 out of a million you can't see this
difference.

![Gradients of random batches, and the loss for the same amount of work](images/small_batches.svg)

**What to look at:** on the left, single examples often point the wrong way (above the dotted line). Batches of 64 hardly ever do. On the right, both
runs read the same number of examples. (The exact method takes steps with the rate 1, the noisy one with 0.1.) When the exact method has made its
first step, after 10,000 examples, the small batches have almost finished. At the end they keep jumping, and the exact method wins.

**Why not a larger batch?** Four times as many examples cost four times the work, but they only halve the noise. With a million examples, one exact
step costs as much as 31,250 steps with 32 examples. Far from the minimum a rough direction is good enough, so many rough steps win.

**Careful.** *"Then I can take the examples in the order of the file."* No: the proof needs *random* batches. If the file is sorted, the first batch
of the example says 6 and the last one says 2, in every round. That is why a training loop shuffles the data in every **epoch** (one pass over all
examples).

**When a batch of 32 does not fit into memory,** calculate 4 batches of 8 and add up their gradients. The sum is 4 times the average, so divide each
loss by 4. If you forget it, every step of SGD is 4 times too long. (Adam, in the next lesson, hardly notices.) This is called *gradient accumulation*.

**A slope through a random choice.** A chat model writes a random answer $y$ and gets a reward $r(y)$ for it. How do you follow a slope through a
random choice? The average reward is $\sum_y \pi(y) \cdot r(y)$, where $\pi(y)$ ("pi of y") is the probability of the answer. The slope of a logarithm
is $(\ln \pi)' = \pi' / \pi$, so $\pi' = \pi \cdot (\ln \pi)'$. Put this into the slope of the average reward:

$$\sum_y \pi'(y) \cdot r(y) = \sum_y \pi(y) \cdot r(y) \cdot (\ln \pi(y))' = \mathbb{E}\big[r(y) \cdot (\ln \pi(y))'\big]$$

This is an expected value again, so random answers give an unbiased estimate of it. Write an answer, multiply its reward by the slope of the logarithm
of its probability, and average. This is the **policy gradient** of reinforcement learning. A test with numbers: answer A has the probability
$p = 0.25$ and the reward 1, answer B has the reward 0. The average reward is $p$, so its slope for $p$ is 1. By sampling: A comes in 25% of the cases and
gives $1 \cdot \frac{1}{0.25} = 4$, B gives 0. The average is 1.

**Your turn.** The gradients of single examples have the standard deviation 8. How large is the typical error of a batch of 64? How large must the
batch be for half of this error?

<details><summary>Answer</summary>

$8 / \sqrt{64} = 1$. Half of the error needs four times as many examples: 256.

</details>

**Where it is used.**
[mlp: the training loop in one picture](https://github.com/aman1117/ml/blob/main/mlp/README.md#8-training-loop-in-one-picture) ·
[distributed: gradient accumulation and the forgotten division](https://github.com/aman1117/ml/blob/main/distributed/README.md#6-gradient-accumulation) ·
[distributed: many GPUs average their gradients](https://github.com/aman1117/ml/blob/main/distributed/README.md#7-data-parallelism-and-the-ring-all-reduce) ·
[finetuning: learning from rated answers](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo)

---

## Momentum and Adam

**The question.** One weight of a network has gradients around 10, another one around 0.01. With the learning rate 0.1, the first one moves by 1 per
step and the second one by 0.001: a thousand times slower. Adam moves both by about the learning rate. It remembers only two extra numbers per weight.
How does it do that?

**Small example.** *First idea: remember the last gradients.* Keep a velocity $v$. In every step take 90% of the old one and add the new gradient:

| Gradients | $v$ after 1, 2, 3, 4 steps | After many steps |
|---|---|---|
| always 1 | 1, 1.9, 2.71, 3.44 | 10 |
| 1, −1, 1, −1, … | 1, −0.1, 0.91, −0.18 | between −0.53 and 0.53 |

Steps that agree build up speed, up to 10 times. A zig-zag mostly cancels. This is **momentum**.

*Second idea: divide by the usual size.* Adam keeps two running averages for each weight: $m$ of its gradient, and $v$ of its squared gradient. Take a
weight with the gradients 2 and then 4:

| | Step 1, gradient 2 | Step 2, gradient 4 |
|---|---|---|
| $m$: 90% old, 10% new gradient | 0.2 | 0.58 |
| corrected: divided by $1 - 0.9^t$ | 0.2 / 0.1 = 2 | 0.58 / 0.19 = 3.053 |
| $v$: 99.9% old, 0.1% new square | 0.004 | 0.02 |
| corrected: divided by $1 - 0.999^t$ | 0.004 / 0.001 = 4 | 0.02 / 0.002 = 10 |
| step, in units of the learning rate | $2 / \sqrt{4} = 1$ | $3.053 / \sqrt{10} = 0.965$ |

Another weight has the gradients 0.002 and 0.004, a thousand times smaller. Then the corrected $m$ is a thousand times smaller, and the root of the
corrected $v$ too. The steps are the same: 1 and 0.965 learning rates.

**In symbols.** With the gradient $g$ in step $t = 1, 2, 3, \dots$ and the letters of the mlp module:

```math
\begin{aligned}
m &\leftarrow \beta_1 m + (1 - \beta_1) \, g & \hat{m} &= \frac{m}{1 - \beta_1^t} \\
v &\leftarrow \beta_2 v + (1 - \beta_2) \, g^2 & \hat{v} &= \frac{v}{1 - \beta_2^t} \\
w &\leftarrow w - \eta \, \frac{\hat{m}}{\sqrt{\hat{v}} + \epsilon}
\end{aligned}
```

"The step is the learning rate times m hat, divided by the root of v hat": the usual gradient, divided by the usual *size* of the gradient. The common
values are $\beta_1 = 0.9$ ("beta one") and $\beta_2 = 0.999$. The tiny $\epsilon = 10^{-8}$ avoids a division by 0.

**Why it is true** that $m$ and $v$ need a correction. Both start at 0. Write out what is in $m$ after $t$ steps:

$$m = 0.1 \cdot g_t + 0.1 \cdot 0.9 \cdot g_{t-1} + 0.1 \cdot 0.9^2 \cdot g_{t-2} + \dots + 0.1 \cdot 0.9^{t-1} \cdot g_1$$

1. This looks like a weighted average, but the weights of an average must add up to 1. These add up to
   $0.1 \cdot (1 + 0.9 + \dots + 0.9^{t-1}) = 1 - 0.9^t$ ([Geometric sums](../sequences_sums/README.md#geometric-sums)).
2. After the first step that is only 0.1, so $m$ is 10 times too small. For $v$ it is 0.001, so $v$ is 1,000 times too small.
3. Divide by the sum of the weights, and they add up to 1. So $\hat{m}$ is a true average of all gradients so far, and $\hat{v}$ of all squares. New
   ones count more than old ones.
4. After many steps $0.9^t$ is almost 0 and the correction disappears.

Without it, the first step would be $0.2 / \sqrt{0.004} = 3.2$ learning rates long. (HyperLogLog repairs its count in the same way: a raw value that
is wrong by a known factor is multiplied by a constant, see [Counting distinct things](../sketches/README.md#counting-distinct-things-hyperloglog).)

**And why does the size of the gradient cancel?** Multiply all gradients by a positive number $c$. Then $\hat{m}$ becomes $c$ times as large,
$\hat{v}$ becomes $c^2$ times as large, and its root $c$ times. In the fraction $c$ cancels. (The tiny $\epsilon$ is not multiplied, but it only matters
for gradients that are almost as tiny.)

![Running averages with and without correction, and the length of the steps](images/bias_correction.svg)

**What to look at:** on the left, $m$ needs about 30 steps to reach the true value 1, and $v$ needs thousands. On the right you see what this would do
to the steps: too long for the first 1,000 steps. The correction removes it completely.

**The family.** All of them are in `optimizers.hpp`, one line of code for each line here:

| Name | One step | Good to know |
|---|---|---|
| `SGD` | $w \leftarrow w - \eta g$ | |
| `SGD` with momentum $\mu$ ("mew") | $v \leftarrow \mu v + g$, then $w \leftarrow w - \eta v$ | the cnn module writes $v \leftarrow \mu v - \eta g$ and $w \leftarrow w + v$: the same steps, as long as $\eta$ stays the same |
| AdaGrad (rnn, lstm) | $m \leftarrow m + g^2$, then $w \leftarrow w - \eta g / \sqrt{m + 10^{-8}}$ | a *sum* of squares only grows, so the steps shrink: with equal gradients 1, 0.71, 0.58, … |
| `Adam` | see above | an average forgets, so the steps don't shrink by themselves |
| `AdamW` | $w \leftarrow (1 - \eta \lambda) w$, then the step of Adam | see [Regularisation](#regularisation) |

Be careful with the letter $v$: for momentum it is the velocity, for Adam the average square.

**How much does it help?** Remember the valley problem of [the steep and the flat weight](#gradient-descent-and-the-step-size). In
`./run optimization/optimizers` the valley is 100 times steeper across than along. With the best of 51 learning rates for each, SGD needs 195 steps,
momentum 59 and Adam 57. (A finer search brings SGD down to 157, but the others only to 56 and 54.) In a valley that is 1,000 times steeper, SGD needs
1,134 steps and momentum only 81.

![Three paths down a narrow valley, and their losses](images/valley.svg)

**What to look at:** after a few jumps at the start, the grey path of SGD goes straight, but in tiny steps. The orange and the blue path swing from side
to side at first, and then they move along the valley with long steps.

<details><summary>For the curious: why is momentum so much faster?</summary>

Look at one direction with the curvature $a$, where the gradient is $a w$. Put $v$ into the step of $w$, and you get one equation for three
neighbours:

$$w_{t+1} = (1 + \mu - \eta a) \cdot w_t - \mu \cdot w_{t-1}$$

Try $w_t = r^t$. It works if $r^2 - (1 + \mu - \eta a) \cdot r + \mu = 0$. The product of the two solutions of such an equation is its last number,
here $\mu$. If there is no real solution, there are two [complex ones](../geometry/README.md#rotations-and-complex-numbers) of the same size, so each
has the size $\sqrt{\mu}$. That means: $w$ swings, and shrinks by the factor $\sqrt{\mu}$ per step, *whatever the curvature is*. With $\mu = 0.9$ this
factor is 0.95.

There is no real solution as long as $\eta a$ lies between $(1 - \sqrt{\mu})^2$ and $(1 + \sqrt{\mu})^2$. For $\mu = 0.9$ these are 0.0026 and 3.8. So
a direction that is 1,400 times flatter than the steepest one is just as fast. Plain gradient descent would multiply it by 0.999 per step.

</details>

**Careful.** *"Adam never moves a weight by more than the learning rate."* If the gradient is always the same, the step is exactly $\eta$. If it is
only noise, the steps are much shorter. But after a long time with the gradient 0 (a rare word, for example), a steady gradient makes steps of up to
6.6 learning rates. The red curve above shows them: $v$ remembers the quiet time much longer than $m$ does.

**Your turn.** (a) The first gradient of a weight is −0.5 and $\eta = 0.01$. What does Adam do? (b) With $\mu = 0.99$ and a gradient that is always
the same, how many times longer than a plain step does the step become?

<details><summary>Answer</summary>

(a) $\hat{m} = -0.5$ and $\sqrt{\hat{v}} = 0.5$, so the fraction is −1 and the weight grows by 0.01. The size of the gradient does not matter in the
first step, only its sign. (b) $1 + 0.99 + 0.99^2 + \dots = 1 / (1 - 0.99) = 100$ times.

</details>

**Where it is used.**
[mlp: Adam with the numbers of a first step](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) ·
[autograd: the optimizers as code](https://github.com/aman1117/ml/blob/main/autograd/README.md#optimizers-optimhpp) ·
[cnn: momentum](https://github.com/aman1117/ml/blob/main/cnn/README.md#12-training) ·
[distributed: m and v need twice the memory of the weights](https://github.com/aman1117/ml/blob/main/distributed/README.md#4-the-memory-anatomy-of-training) ·
[finetuning: a step has the size of the learning rate](https://github.com/aman1117/ml/blob/main/finetuning/README.md#the-αr-scaling)

---

## Learning-rate schedules

**The question.** The mini-GPT of the transformer module trains for 2,000 steps. Its learning rate climbs for 100 steps, and then it falls along a
curve to a tenth of its highest value. Why not use the best learning rate from the first step to the last?

**Small example.** Fit $w$ to the data 1, 3, 5, 7 again. The best $w$ is 4. Take one example per step, in the order 7, 1, 5, 3, and then again. Start
at $w = 0$. Compare a constant rate of 0.5 with the rate $1/t$ in step $t$:

| Step $t$ | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Example | 7 | 1 | 5 | 3 | 7 | 1 | 5 | 3 |
| $w$ with $\eta = 0.5$ | 3.5 | 2.25 | 3.63 | 3.31 | 5.16 | 3.08 | 4.04 | 3.52 |
| $w$ with $\eta = 1/t$ | 7 | 4 | 4.33 | 4 | 4.6 | 4 | 4.14 | 4 |

With the constant rate, every example pulls $w$ half of the way to itself, and $w$ never settles. With $1/t$ the pulls become weaker, and $w$ is
exactly the average of all examples so far.

**In symbols.** This is the schedule of the mini-GPT. The highest rate is $\eta$, and $p$ is the progress after the warmup, from 0 to 1:

```math
\eta_t = \eta \cdot \frac{t}{100} \quad \text{(warmup, 100 steps)} \qquad\qquad \eta_t = \eta \cdot \left(0.1 + 0.9 \cdot \frac{1 + \cos(\pi p)}{2}\right) \quad \text{(after that)}
```

"One plus the cosine, divided by two" is 1 at $p = 0$, a half at $p = 0.5$ and 0 at $p = 1$
([Angles, circles, sine and cosine](../geometry/README.md#angles-circles-sine-and-cosine)). With $\eta = 0.003$ the rate is 0.0015 in step 50, 0.003
in step 100, 0.00165 halfway through the rest, and 0.0003 at the end. The attention and rag modules let it fall to (almost) 0:
$\eta_t = \frac{\eta}{2} (1 + \cos(\pi p))$.

**Why it is true** that a constant rate never settles. Let $d$ be the distance of $w$ from the best value. One step multiplies $d$ by $1 - \eta$ and
adds noise: $\eta$ times a random number with the variance $\sigma^2$. Let $V$ be the variance of $d$. Variances add up:

1. After one step the variance is $(1 - \eta)^2 V + \eta^2 \sigma^2$.
2. In every step the first part shrinks, so the start is forgotten. After many steps nothing changes any more:
   $V = (1 - \eta)^2 V + \eta^2 \sigma^2$.
3. Bring $V$ to one side: $V \cdot (2 \eta - \eta^2) = \eta^2 \sigma^2$, and divide by $\eta$: $V = \frac{\eta}{2 - \eta} \sigma^2$.

This is never 0. For the example ($\sigma^2 = 5$) and $\eta = 0.1$ the typical distance is $\sqrt{V} = 0.51$, for ever. A smaller rate makes less
noise, but it also travels more slowly, because the distance only shrinks by the factor $1 - \eta$. So use a large rate first, to travel, and a small
one later, to settle.

![The schedule of the mini-GPT, and three ways to reach the best weight](images/schedule.svg)

**What to look at:** on the left, the steep line in the orange band is the warmup. On the right, the orange run is fast and then stays noisy. The grey
run is quiet but late. The blue run has a schedule and beats both at the end.

Don't let the rate fall too fast either. If all rates together add up to 2, a weight whose gradients are 1 can never travel farther than 2. And with
Adam there is one more reason to slow down: it divides by the size of the gradient, so small gradients near the minimum do not make small steps for
long. Only a smaller $\eta$ does.

**Why start slowly?** There are two reasons:

- *Adam's first steps are partly random.* After one step $\hat{m} / \sqrt{\hat{v}}$ is exactly 1 or −1 for *every* weight, even if its gradient is
  nothing but noise. Later such a weight moves only 0.23 learning rates per step. Warmup makes the first, random steps short.
- *The start is often steep,* and a steep loss allows only small steps ($\eta < 2/a$). This is an experience from many trainings, not a theorem.

**A larger batch wants a larger rate.** Take $k$ small steps from almost the same point: together they move $w$ by $\eta \cdot (g_1 + \dots + g_k)$.
Now put the $k$ batches into one. It makes only one step, with the *average* of these gradients. To get equally far it needs the rate $k \cdot \eta$.
This is the **linear scaling rule** for SGD. It must end somewhere, because $k \cdot \eta$ has to stay below $2/a$, and the curvature does not care
about the batch size. Goyal et al. (2017) used it for ImageNet, with a warmup, up to batches of about 8,000 images.

**Careful.** *"The loss dropped at the moment when the learning rate fell. So a small rate from the start would have been better."* No. The drop is
the noise that disappears. The large rate had done the travelling before.

**Your turn.** The rate climbs for 100 steps to 0.004 and then falls along a cosine to 0 in step 1,100. What is it in the steps 25, 100, 600 and
1,100?

<details><summary>Answer</summary>

Step 25: a quarter of the warmup, 0.001. Step 100: 0.004. Step 600 is halfway through the remaining 1,000 steps, $p = 0.5$: 0.002. Step 1,100: 0.

</details>

**Where it is used.**
[transformer: warmup and cosine](https://github.com/aman1117/ml/blob/main/transformer/README.md#8-training) ·
[attention: cosine decay](https://github.com/aman1117/ml/blob/main/attention/README.md#9-training-the-seq2seq-models) ·
[finetuning: warmup and cosine over 500 steps](https://github.com/aman1117/ml/blob/main/finetuning/README.md#7-sft-results-full-vs-lora-rank-and-how-low-rank-a-fine-tune-really-is)

---

## Regularisation

**The question.** The mlp module trains a network with 67,000 weights on only 60 points. Then it adds a small punishment for large weights. The result
on the 60 points gets *worse*: 98% right instead of 100%. But on new points the loss falls from 0.90 to 0.47. How can it help to hold a model back?

**Small example.** You want to know a number. The truth is 2, but you can measure it only once, and the measurement is noisy: you read 1 or 3, both
equally likely. Compare three ways to answer:

| Your answer | If you read 1 | If you read 3 | Average squared error |
|---|---|---|---|
| the reading itself | 1 | 3 | (1 + 1) / 2 = 1 |
| 0.8 times the reading | 0.8 | 2.4 | (1.44 + 0.16) / 2 = **0.8** |
| 0.5 times the reading | 0.5 | 1.5 | (2.25 + 0.25) / 2 = 1.25 |

The second answer is wrong on average: it says 1.6 instead of 2. And still it is the best one. It accepts a small systematic error and gets less noise
in return. The weights of a trained network are such noisy readings: they contain the truth, and the accidents of 60 points.

**In symbols.** **L2 regularisation** adds a price for large weights to the loss. $\lambda$ ("lambda") sets how strong it is:

```math
L_{\text{total}} = L + \frac{\lambda}{2} \sum_i w_i^2 \qquad\Rightarrow\qquad w \leftarrow (1 - \eta \lambda) \, w - \eta g
```

"Every step first makes each weight a little smaller, by the share eta times lambda, and then follows the gradient." (The slope of
$\frac{\lambda}{2} w^2$ is $\lambda w$.) That is why it is also called **weight decay**.

What does this do to the best weight? Suppose that the loss alone is a bowl $\frac{a}{2} (w - \hat{w})^2$ with its lowest point at $\hat{w}$. With the
price, the slope is 0 where $a (w - \hat{w}) + \lambda w = 0$, so $w = \frac{a}{a + \lambda} \cdot \hat{w}$. Take $\lambda = 1$. A weight that the
data holds tightly ($a = 9$) keeps 90%. A weight that the data hardly cares about ($a = 0.1$) keeps 9%. So the price removes what the data does not
support.

**Why it is true** that a little shrinking always helps against noise. The truth is $\theta$ ("theta"), the noise has the mean 0 and the variance
$s^2$. We answer $c$ times the reading.

1. The error is $c \cdot (\theta + \text{noise}) - \theta = c \cdot \text{noise} - (1 - c) \cdot \theta$.
2. Its average square is $E(c) = (1 - c)^2 \theta^2 + c^2 s^2$, because the mixed term is 0 on average. The first part is the square of the systematic
   error, the **bias**. The second part is the **variance**.
3. Its slope is $E'(c) = -2(1 - c) \theta^2 + 2 c s^2$. At $c = 1$ this is $2 s^2$, which is positive. So if you go down from $c = 1$, the error falls
   at first. Always, whatever the truth is.
4. The slope is 0 at $c = \frac{\theta^2}{\theta^2 + s^2}$. With $\theta = 2$ and $s = 1$ this is $4/5 = 0.8$: the best row of the table.

The best $c$ depends on the truth, and that is what you don't know. So nobody can calculate the best $\lambda$. You try several, and choose with data
that was not used for training ([Overfitting and honest tests](../metrics/README.md#overfitting-and-honest-tests)).

![A wild and a calm curve through ten points, and the error for every strength of the penalty](images/regularisation.svg)

**What to look at:** on the left, the red curve goes through all ten points, and between them it is nonsense. Its largest weight has the size 345. The green
curve misses the points a little and is close to the truth. On the right, the error on the ten points only grows with $\lambda$. The error on new
points first falls and then grows.

**Four ways to hold a model back:**

| Tool | What you do |
|---|---|
| Weight decay | see above |
| **Early stopping** | keep the weights from the step with the lowest loss on validation data |
| **Dropout** | in training, set each number to 0 with the probability $p$, and divide the others by $1 - p$ |
| A price around another point | $\frac{\lambda}{2} \sum_i F_i (\theta_i - \theta^\ast_i)^2$ holds the weights $\theta_i$ near the old ones $\theta^\ast_i$, so that a model does not forget its old task. $F_i$ says how important weight $i$ was. |

**Early stopping works like weight decay.** Gradient descent that starts at 0 has reached the share $1 - (1 - \eta a)^t$ of $\hat{w}$ after $t$ steps.
With $\eta = 0.1$ and 10 steps, that is 100% for $a = 9$, 65% for $a = 1$ and 10% for $a = 0.1$. What the data holds tightly is learned first, and the
rest is still small when you stop.

**Dropout keeps the average.** A neuron gives 3, and $p = 0.25$. In a quarter of the cases it becomes 0, otherwise $3 / 0.75 = 4$. On average that is
$0.75 \cdot 4 = 3$, as before. So when the model is *used*, you simply switch dropout off. Why does it hold the model back? The noise of this neuron
has the variance $\frac{p}{1 - p} \cdot 3^2 = 3$. In a sum $\sum_i w_i x_i$ the variances add up to $\frac{p}{1 - p} \sum_i w_i^2 x_i^2$, and with a
squared loss this is added to the average loss. It is again a price for large weights. (On the way back, the gradient is multiplied by the same zeros
and factors as on the way forward.)

**Adam needs its own version, AdamW.** With plain L2, the term $\lambda w$ becomes a part of the gradient, and
[Adam cancels the size of the gradient](#momentum-and-adam). Two weights, 10 and 1, have no other gradient, and $\eta = \lambda = 0.1$. Adam with L2
moves both by one learning rate, to 9.9 and 0.9: the small one lost 10%. AdamW shrinks the weights outside of the division: 9.9 and 0.99, so both lost
1%.

**Careful.** *"More regularisation makes a better model."* Look at the third row of the first table: too much is worse than nothing. And with a lot of
data there is little noise, so little regularisation is needed.

**Your turn.** A weight has the value 5 and the gradient 2. With $\eta = 0.1$ and $\lambda = 0.5$, what is it after one step of SGD with weight decay?

<details><summary>Answer</summary>

First shrink it. The share is $0.1 \cdot 0.5 = 0.05$, so $5 \cdot 0.95 = 4.75$ is left. Then follow the gradient: $4.75 - 0.1 \cdot 2 = 4.55$.

</details>

**Where it is used.**
[mlp: overfitting, and five ways against it](https://github.com/aman1117/ml/blob/main/mlp/README.md#9-overfitting-and-underfitting) ·
[autograd: why AdamW and not Adam with L2](https://github.com/aman1117/ml/blob/main/autograd/README.md#optimizers-optimhpp) ·
[llama: when to stop](https://github.com/aman1117/ml/blob/main/llama/README.md#8-training-results-and-the-ablation-honest) ·
[finetuning: a price for leaving the old weights](https://github.com/aman1117/ml/blob/main/finetuning/README.md#8-catastrophic-forgetting) ·
[finetuning: IPO, a squared loss that stops a margin from growing](https://github.com/aman1117/ml/blob/main/finetuning/README.md#what-happened)

---

## Starting weights

**The question.** The mlp module of the ml repo draws every first weight at random, with the mean 0 and the **standard deviation** $\sqrt{2/n}$. Here
$n$ is the number of inputs of a neuron. Three questions are hidden in this sentence:

1. Why random numbers at all?
2. Why is their size given as a standard deviation, and not simply as "small numbers between −1 and 1"?
3. Why exactly $\sqrt{2/n}$?

A guess for the second one: a neuron has 100 inputs, each +1 or −1. Its 100 weights are also +1 or −1, tossed with a coin. How large is their weighted
sum, usually: about 1, about 10 or about 100?

**Why random?** Give two neurons of a layer the same first weights, both for their inputs and for their output. They read the same inputs, so they
calculate the same result, and the next layer uses it in the same way. So they get the same gradient, and the same step. They stay twins for ever, and
two neurons do the work of one. With zeros it is worse: in a network with tanh or ReLU no weight moves at all, because it starts
[on a saddle](#bowls-saddles-and-flat-regions). A tiny network that learns XOR with two hidden neurons shows it. After 3,000 steps, these are the two
input weights of each neuron:

| First weights | Neuron 1 | Neuron 2 | Loss |
|---|---|---|---|
| all 0.5 | 1.75, 1.75 | 1.75, 1.75 | 0.335 |
| all 0 | 0, 0 | 0, 0 | 0.500 |
| random | 1.28, 1.28 | 1.00, 1.00 | 0.000 |

So the weights must be different, and random numbers are the easiest way to get different ones. But now you can no longer say "the weight is 0.3".
Every weight is another number. You can only choose how they are *spread*: where their centre is, and how far from it they typically are. The centre
is 0, because there is no reason to prefer plus or minus. The typical distance from the centre is the
[standard deviation](../expectation/README.md#standard-deviation). That is the number we still have to choose.

**Small example.** One neuron with four inputs: 1, −1, 1 and 1. Toss a coin for each weight: +1 or −1. The output is
$z = w_1 x_1 + w_2 x_2 + w_3 x_3 + w_4 x_4$, a sum of four terms that are each +1 or −1. There are $2 \cdot 2 \cdot 2 \cdot 2 = 16$ equally likely
ways:

| $z$ | −4 | −2 | 0 | 2 | 4 | together |
|---|---|---|---|---|---|---|
| How many of the 16 ways | 1 | 4 | 6 | 4 | 1 | 16 |
| Their squares, added up | 16 | 16 | 0 | 16 | 16 | 64 |

- The average of $z$ is 0. That says nothing about its size, because plus and minus cancel.
- The average *square* is $64 / 16 = 4$. This is the variance.
- Its root is the standard deviation: a typical $z$ has the size $\sqrt{4} = 2$. Not 1, and not 4.

The inputs had the size 1 and the weights had the size 1, but the output has the size $\sqrt{4}$. With 100 inputs it is $\sqrt{100} = 10$, which
answers the guess. To repair it, make the weights smaller. Toss between $+\frac{1}{2}$ and $-\frac{1}{2}$: every $z$ is halved, and the output has the
size 1, like the input.

![All 16 sums of four coins, and the size of the sum for more inputs](images/sum_of_weights.svg)

**What to look at:** on the left, the light band reaches one standard deviation to both sides. On the right, more inputs make the output larger, like
$\sqrt{n}$. Weights that are $\sqrt{n}$ times smaller hold it at 1, for every $n$.

**Now stack the layers.** The output of one layer is the input of the next one, so the same factor comes again and again. With four inputs per neuron:

| Size of the numbers after | weights ±1 | weights ±1/2 | weights ±1/4 |
|---|---|---|---|
| 1 layer | 2 | 1 | 0.5 |
| 2 layers | 4 | 1 | 0.25 |
| 10 layers | 1,024 | 1 | 0.001 |
| 50 layers | $10^{15}$ | 1 | $10^{-15}$ |

If the numbers explode, the first training step explodes too. If they fade to 0, no information arrives at the end, and
[the gradient fades as well](../backprop/README.md#vanishing-and-exploding-gradients). Only one size works, and it depends on the number of inputs.

**In symbols.** A neuron has $n$ inputs $x_i$ (the **fan-in**) and random weights $w_i$ with the mean 0:

```math
z = \sum_{i=1}^{n} w_i x_i \qquad\Rightarrow\qquad \mathrm{Var}(z) = n \cdot \mathrm{Var}(w) \cdot \mathbb{E}[x^2]
```

"The variance of the output is the number of inputs, times the variance of one weight, times the average square of the inputs." In the example this is
$4 \cdot 1 \cdot 1 = 4$. The output is as large as the input exactly when $n \cdot \mathrm{Var}(w) = 1$. The standard deviation is the root of the
variance, so

```math
\mathrm{std}(w) = \frac{1}{\sqrt{n}}
```

**Why it is true.** Three steps:

1. *One term.* The weight has the mean 0 and does not depend on the input. So $w_i x_i$ has the mean 0, and its variance is its average square:
   $\mathbb{E}[w_i^2 x_i^2] = \mathbb{E}[w_i^2] \cdot \mathbb{E}[x_i^2] = \mathrm{Var}(w) \cdot \mathbb{E}[x^2]$.
2. *Two terms do not disturb each other.* When you square the sum, mixed products appear, such as $w_1 x_1 \cdot w_2 x_2$. The average of this one is
   $\mathbb{E}[w_1] \cdot \mathbb{E}[w_2] \cdot \mathbb{E}[x_1 x_2]$. The first two factors are 0, so it is 0. (The inputs may even depend on each
   other.)
3. *All terms.* So the [variances add up](../expectation/README.md#adding-random-quantities), and $n$ equal terms give
   $n \cdot \mathrm{Var}(w) \cdot \mathbb{E}[x^2]$.

**So why a standard deviation?** Look at what is in the formula, and at what is *not* in it. You could say a lot about a pile of random weights: the
largest one, their average size, the shape of their distribution. The formula needs none of this. Only the variance appears, the square of the
standard deviation. Here are four ways to draw 100 weights, for inputs of ±1:

| Weights | Largest | Average size | Standard deviation | Typical size of $z$ |
|---|---|---|---|---|
| a coin: −1 or 1 | 1 | 1 | **1** | 10 |
| evenly between −1 and 1 | 1 | 0.5 | **0.58** | 5.8 |
| evenly between −1.73 and 1.73 | 1.73 | 0.87 | **1** | 10 |
| a bell curve | no limit | 0.8 | **1** | 10 |

The first two rows are both "random numbers between −1 and 1", but one output is almost twice as large as the other. The three rows with the standard
deviation 1 look completely different, and their outputs are equally large. So the standard deviation is not a habit of statisticians. It is the one
number about the first weights that decides how large the signal becomes. (Programs usually draw from a bell curve. For the size of the signal, the
coin would do as well.)

**ReLU needs twice the variance: He's rule.** ReLU replaces every negative $z$ by 0. Go back to the 16 ways: the squares were 64 together, and the
negative columns hold 32 of them, exactly half. That is no accident. In all four rows of the last table, a weight is as likely to be $w$ as $-w$. So
turn the signs of all weights around: this case is just as likely, and $z$ becomes $-z$. Both sides are equally heavy, and after ReLU only half of the
average square is left. To make up for it, double the variance:

```math
\frac{1}{2} \cdot n \cdot \mathrm{Var}(w) = 1 \qquad\Rightarrow\qquad \mathrm{std}(w) = \sqrt{\frac{2}{n}}
```

This answers the third question (He et al., 2015). Without the 2, every layer multiplies the size by $\sqrt{1/2} = 0.71$, and after 30 layers only
0.00003 is left.

**The gradient needs the other number: Xavier's rule.** On the way back, each layer calculates $dA_{\text{prev}} = dZ \cdot W^\top$. One entry of it
is a sum over all *outputs* of the layer. So by the same proof, the gradient keeps its size when $n_{\text{out}} \cdot \mathrm{Var}(w) = 1$. (Here the
proof has a small gap. $dZ$ was calculated from an output that came through the same weights, so it does depend on them a little. The second picture
below measures the gradient: the rule is good all the same.) So without ReLU, the signal asks for $1/n_{\text{in}}$ and the gradient for
$1/n_{\text{out}}$. Xavier Glorot and Yoshua Bengio (2010) took the middle:

$$\mathrm{Var}(w) = \frac{2}{n_{\text{in}} + n_{\text{out}}}$$

Many programs, also the mlp module, use the shorter $1/n_{\text{in}}$ and still call it Xavier. That is fine: if the signal is right in every layer,
the gradient is wrong by only *one* factor in the whole network, not by one factor per layer. (The widths cancel: the outputs of one layer are the
inputs of the next.)

![Histograms of the numbers in a deep tanh network for three sizes of the weights](images/layers.svg)

**What to look at:** a network with tanh and 200 neurons per layer, before any training. Grey: weights of half the right size, and after 10 layers all
numbers are almost 0. Green: the right size. The numbers stay spread out (tanh always squeezes a little). Red: four times too large. Most numbers sit
close to −1 or 1, where the [slope of tanh](../derivatives/README.md#slopes-of-sigmoid-tanh-exp-and-log) is almost 0. Does the gradient fade then?
No, it explodes. The numbers in between still let it through, and then it is multiplied by weights that are far too large. In every layer it becomes
about 1.5 times as large, and after 10 layers about 70 times. (Try it:
`./run optimization/deep_signal --activation tanh --layers 10 --width 200 --std 0.283`.)

![The size of the signal and of the gradient in 50 layers with ReLU, for four rules](images/depth.svg)

**What to look at:** the axis has steps of 100,000. Only the green lines stay at 1, forward and backward. Even $\sqrt{3/n}$ instead of $\sqrt{2/n}$
makes the numbers 25,000 times too large after 50 layers.

**What the repos use:**

| Where | First weights | Standard deviation |
|---|---|---|
| mlp with tanh | bell curve | $\sqrt{1/n}$ |
| mlp and cnn with ReLU | bell curve | $\sqrt{2/n}$ |
| `Linear` of the autograd engine, and of PyTorch | evenly between $-1/\sqrt{n}$ and $1/\sqrt{n}$ | $\sqrt{1/(3n)}$ |
| mini-GPT | bell curve | 0.02 |

The third row is a surprise. A number that is [evenly spread](../distributions/README.md#uniform) between $-b$ and $b$ has the standard deviation
$b / \sqrt{3}$. So this default is *smaller* than Xavier's rule, and with ReLU the signal shrinks to 0.41 of its size in every layer. With two or
three layers this does no harm, and [LayerNorm](../expectation/README.md#standardising) repairs the size in every block of a transformer. In a deep
network without such layers, set the first weights yourself. The mini-GPT needs the rule in one more place: it adds up the outputs of $2L$ layers, so
it makes them $\sqrt{2L}$ times smaller.

**Careful.** *"Small numbers like 0.01 are always safe."* With 100 inputs and the standard deviation 0.01, one layer multiplies the size by
$0.01 \cdot \sqrt{100} = 0.1$. After 10 layers a ten-billionth is left. He et al. saw this in practice: with 0.01 everywhere, networks with more than
8 convolution layers were hard to train. "Small" means nothing without the number of inputs.

All of this is only about the *start*. After the first steps the weights are no longer independent random numbers, and the training decides how large
they become. The biases may start at 0: the neurons are already different.

**Your turn.** (a) A convolution layer has 3 input channels and filters of 3 × 3, and ReLU follows. Which standard deviation do its first weights
need? (b) A layer has 256 inputs, weights with the standard deviation 0.1, and no activation function. What happens to the signal in 10 such layers?

<details><summary>Answer</summary>

(a) One output adds up $3 \cdot 3 \cdot 3 = 27$ products, so $n = 27$ and the standard deviation is $\sqrt{2/27} = 0.27$. (b) One layer multiplies the
size by $0.1 \cdot \sqrt{256} = 1.6$. Ten layers: $1.6^{10} = 110$. The signal explodes, although 0.1 looks small.

</details>

**Where it is used.**
[mlp: He and Xavier initialization](https://github.com/aman1117/ml/blob/main/mlp/README.md#initialization) ·
[cnn: the first weights of a convolution](https://github.com/aman1117/ml/blob/main/cnn/README.md#12-training) ·
[autograd: how Linear draws its weights](https://github.com/aman1117/ml/blob/main/autograd/README.md#layers-nnhpp) ·
[transformer: a sum of 2L updates, divided by the root of 2L](https://github.com/aman1117/ml/blob/main/transformer/README.md#8-training)

---

## Optimising under a constraint

**The question.** A web crawler can make 10 visits a day to two pages. Page 1 changes 9 times a day, page 2 once a day. How do you split the visits,
so that your copies are up to date as much of the time as possible? The first idea is 9 to 1, like the changes. Is it a good one?

**Small example.** First a case for pencil and paper. Two servers share 6 units of load. Server 1 costs $x^2$, the older server 2 costs $2y^2$, and
$x + y = 6$ must hold.

| Split $x$, $y$ | 6, 0 | 5, 1 | 4, 2 | 3, 3 | 2, 4 |
|---|---|---|---|---|---|
| Cost $x^2 + 2y^2$ | 36 | 27 | **24** | 27 | 36 |

The best split is 4 and 2. What is special about it? Look at the slopes. They say what a little more load costs:

- at 4, 2: server 1 has the slope $2x = 8$, and server 2 has $4y = 8$. They are equal.
- at 3, 3: the slopes are 6 and 12. Move a little load from server 2 to server 1. This saves 12 per unit and costs 6. So 3, 3 was not the best split.

**In symbols.** You look for the smallest $f(x, y)$, but the budget $g(x, y) = B$ must hold. At the best point there is one number $\lambda$
("lambda") with

```math
\frac{\partial f}{\partial x} = \lambda \, \frac{\partial g}{\partial x} \qquad \text{and} \qquad \frac{\partial f}{\partial y} = \lambda \, \frac{\partial g}{\partial y}
```

"For each unit of budget, both places cost the same, and this price is lambda." $\lambda$ is called the **Lagrange multiplier**. In the example
$g = x + y$, so both slopes of $g$ are 1, and $\lambda = 8$. (It is the letter of weight decay, and the same idea: there $\lambda$ is the price of
large weights.)

**Why it is true.** Take a tiny piece $\varepsilon$ ("epsilon") of the budget away from $y$ and give it to $x$.

1. One unit of $x$ uses $\partial g / \partial x$ of the budget (this must not be 0) and changes the cost by $\partial f / \partial x$. So the piece
   $\varepsilon$ changes the cost by $\varepsilon$ times the fraction $\frac{\partial f / \partial x}{\partial g / \partial x}$.
2. At $y$ it is the same with $y$ instead of $x$, and with a minus sign, because $y$ gives the piece away.
3. If the two fractions are different, then one of the two directions, towards $x$ or towards $y$, makes the total smaller, and the budget still
   holds. So the point was not the best one.
4. So at the best point the fractions are equal. Call their value $\lambda$.

With a thousand places, the same argument works for every pair. Like "slope 0", it only finds candidates. If every cost is a bowl and the budget is a
plain sum, the candidate is the best point.

**What $\lambda$ tells you.** It is the price of the budget. One more unit of load raises the lowest cost by about 8. Check it with 0.1 units: the
best split of 6.1 costs 24.8, which is 0.8 more. Economists call $\lambda$ the **shadow price**.

**Back to the crawler.** A page that changes $c$ times a day at random and is visited $v$ times a day, at equal distances, is up to date for the share
$\frac{v}{c}(1 - e^{-c/v})$ of the time.

| Visits to page 1, page 2 | 9, 1 | 5, 5 | 7, 3 |
|---|---|---|---|
| Up to date, average of both | 0.632 | 0.685 | **0.707** |

At 9 to 1, a little more visiting is worth 0.029 per visit on page 1, but 0.264 on page 2: nine times as much. So move visits to page 2 until both are
worth the same. That happens close to 7 to 3. Page 1 changes so fast that a new copy is soon old again.

![A budget line that touches a level curve, and the freshness for every split of the visits](images/budget.svg)

**What to look at:** on the left, every curve connects splits with the same cost. The blue budget line *touches* the green curve in the best point.
At every other point it crosses a curve, and on one side of the crossing the cost is lower, so you can still improve. On the right, the split 9 to 1 is
even worse than 5 to 5.

**The same idea in other places:**

| Situation | The budget | What is equal at the best point |
|---|---|---|
| Bloom filters for the levels of a storage engine | memory | error rate divided by number of keys, $p_j / n_j$ |
| Bids for ads | money per day | what the last dollar brings, in every auction |
| Number of weights $N$ and of training tokens $D$ | compute, $6 N D = C$ | what one percent more of $N$ or of $D$ improves |

**Budgets without slopes.** Sometimes the budget is only a sum or a product that must hold, and you choose by what you need:

- The 63 bits of an ID are split into time, machine and counter. A bit that you move doubles one capacity and halves another.
- Workers times examples per worker times accumulation steps is the batch size. Twice as many workers: half as many accumulation steps.
- Cores times seconds times speed is the work. To read 200 TB in 10 seconds with 1 GB/s per core you need 20,000 cores. Half the time: twice the
  cores.
- One limit for several machines, such as the credit of a customer: give each machine its own share. If the shares add up to the limit, each machine
  can check alone.

**Where softmax comes from.** RLHF looks for new probabilities $\pi(y)$ of the answers $y$. They should bring a high reward $r(y)$, but stay near the
old probabilities $\pi_{\text{ref}}(y)$. It maximises the average reward minus $\beta$ times the
[KL divergence](../information/README.md#kullback-leibler-divergence):
$\sum_y \pi(y) \cdot r(y) - \beta \sum_y \pi(y) \cdot \ln \frac{\pi(y)}{\pi_{\text{ref}}(y)}$. The budget is that all $\pi(y)$ add up to 1. So the
slope must be the same number $\lambda$ for every answer:

$$r(y) - \beta \ln \frac{\pi(y)}{\pi_{\text{ref}}(y)} - \beta = \lambda \qquad\Rightarrow\qquad \pi(y) = \frac{1}{Z} \cdot \pi_{\text{ref}}(y) \cdot e^{r(y) / \beta}$$

Everything that is the same for all answers went into $Z$, the number that makes the sum 1. For two answers that were equally likely, with the rewards
1 and 0 and $\beta = 1$, the new probabilities are 73% and 27% (2.72 to 1). In the ratio of two answers $Z$ cancels, and that is the trick of DPO.

**Careful.** *"Following the law is very important, so give it the weight 10."* With a weight, enough good points in other places can buy a violation.
A constraint first removes all forbidden options. Only then does the objective choose between the rest. Four more things to know:

- A budget that is not used up has the price $\lambda = 0$.
- A place can also get nothing at all, if even its first unit is worth less than the others.
- If all costs and limits are straight lines (**linear programming**), there are no slopes to make equal. The best point is a corner, where limits
  meet. Check the corners. In the cluster scheduler, two users share 9 CPUs and 18 GB. The largest share of each user, of the CPUs or of the memory,
  must be the same for both. These shares grow until the CPUs are used up.
- If the future is uncertain, plan a few steps ahead, do only the first one, and plan again. A video player can choose its next segment like this
  (*model predictive control*).

**Your turn.** Server 2 is replaced by one that costs $3y^2$, and there are 8 units of load. What is the best split, and what is the price of a little
more load?

<details><summary>Answer</summary>

The slopes must be equal: $2x = 6y$, so $x = 3y$. With $x + y = 8$ this gives $y = 2$ and $x = 6$. The cost is $36 + 12 = 48$. Both slopes are 12, so
$\lambda = 12$ per unit.

</details>

**Where it is used.**
[web crawler: visits as a budget](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#64-recrawl-policy-freshness-is-a-budget-allocation-problem) ·
[storage engines: which level gets more filter bits](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#8-bloom-filters-and-the-lsm-read-path) ·
[ad serving: the price of a budget](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#64-budget-pacing-across-a-distributed-fleet) ·
[finetuning: from RLHF to DPO](https://github.com/aman1117/ml/blob/main/finetuning/README.md#from-the-rlhf-objective-to-a-classification-loss) ·
[cluster scheduler: two users, two limits](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#63-quotas-and-fairness-admission-then-drf)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "Slope 0 means minimum." | Saddles, maxima and flat steps have slope 0 too. | Look at the curvature, and at the ends of the range. |
| "The loss rises, so the gradient is wrong." | A step that is too long rises on the other side. | The limit is $2/a$. Divide the learning rate by 10 and look again. |
| "A small batch gives a wrong direction." | It is right on average. Only the noise is larger, by $1/\sqrt{B}$. | Take the smallest batch whose noise does not hurt. |
| "Adam needs no learning rate, it adapts." | Its step *is* about the learning rate. | Adam removes the size of the gradient, not the choice of $\eta$. |
| "Weight decay and L2 are the same." | With Adam, L2 goes through the division. | For Adam use AdamW. |
| "First weights of 0.01 are always small enough." | They can be far too small, or too large. | The right size is $\sqrt{1/n}$, or $\sqrt{2/n}$ with ReLU. |
| "Give more budget to the part that needs it most." | The next unit may bring little there. | Give it to the part where the next unit brings most. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A cost is $\frac{200}{x} + 2x$. Its two parts are equal at $x = 10$, and there each part is 20. What is the lowest
cost?

<details><summary>Answer</summary>

$20 + 20 = 40$. The formula says the same: $2 \sqrt{200 \cdot 2} = 40$.

</details>

**2.** *(Finish the last two steps.)* A layer with ReLU has 400 inputs. By He's rule a weight has the variance $2/400 = 0.005$. So its standard
deviation is … . If somebody takes the standard deviation 0.1 instead, every layer multiplies the signal by … .

<details><summary>Answer</summary>

$\sqrt{0.005} = 0.071$. With 0.1 the factor is $\sqrt{400 \cdot 0.1^2 / 2} = \sqrt{2} = 1.41$. After 20 layers the signal is 1,000 times too large.

</details>

**3.** The loss is $5w^2$, the learning rate is 0.25 and you start at $w = 1$. Where are you after three steps? Which learning rate would arrive in
one step?

<details><summary>Answer</summary>

The slope is $10w$, so $a = 10$ and the limit is 0.2. One step multiplies $w$ by $1 - 2.5 = -1.5$: −1.5, 2.25, −3.375. It explodes. The best rate is
$1/10 = 0.1$.

</details>

**4.** *(Needs [Adding random quantities](../expectation/README.md#adding-random-quantities).)* For one weight, the gradients of single examples have
the mean 0.2 and the standard deviation 2. How large must the batch be, so that the typical error is as small as the gradient itself?

<details><summary>Answer</summary>

$2 / \sqrt{B} = 0.2$, so $\sqrt{B} = 10$ and $B = 100$. With a batch of 4 the typical error is 1, five times as large as the gradient, and many steps
go in the wrong direction. They are still right on average.

</details>

**5.** A colleague measures the loss in cents instead of dollars. All gradients become 100 times larger. What happens to a training with SGD, and to
one with Adam?

<details><summary>Answer</summary>

For SGD it is the same as a learning rate that is 100 times larger, so it probably explodes. Adam does not notice it: the size of the gradient
cancels.

</details>

**6.** *(Needs [Uniform](../distributions/README.md#uniform).)* The first weights are drawn evenly between −0.25 and 0.25. The network has 10 layers
with 64 neurons each and no activation function. Does the signal grow or fade?

<details><summary>Answer</summary>

The standard deviation is $0.25 / \sqrt{3} = 0.144$. One layer multiplies the size by $0.144 \cdot \sqrt{64} = 1.15$, and ten layers by
$1.155^{10} = 4.2$. It grows slowly. The right limit would be ±0.22.

</details>

**7.** *(Needs [Variance](../expectation/README.md#variance).)* A neuron gives 10, and dropout has $p = 0.2$. Which values can come out in training?
What are their mean and their standard deviation?

<details><summary>Answer</summary>

0 with the probability 0.2, and $10 / 0.8 = 12.5$ with the probability 0.8. The mean is $0.8 \cdot 12.5 = 10$. The squared distances are 100 and 6.25,
so the variance is $0.2 \cdot 100 + 0.8 \cdot 6.25 = 25$ and the standard deviation is 5.

</details>

**8.** *(Needs [Rules for derivatives](../derivatives/README.md#rules-for-derivatives).)* A Count-Min sketch needs a number of counters that is
proportional to $\frac{c}{\ln c}$, and you may choose $c > 1$. Which $c$ is best? How much worse is $c = 2$?

<details><summary>Answer</summary>

By the quotient rule the slope is $\frac{\ln c - 1}{(\ln c)^2}$. It is 0 when $\ln c = 1$, so $c = e = 2.718$, and the value there is $e / 1 = 2.718$.
For $c = 2$ it is $2 / 0.693 = 2.885$, only 6% more. The bottom is flat.

</details>

**9.** *(Needs [Slopes of sigmoid, tanh, exp and log](../derivatives/README.md#slopes-of-sigmoid-tanh-exp-and-log).)* The llama module says that the
curve $a \cdot \sigma(a)$ has its lowest point at $a = -1.278$ with the height −0.278. The digits agree. Is that an accident?

<details><summary>Answer</summary>

No. The slope is $\sigma(a) + a \cdot \sigma(a) \cdot (1 - \sigma(a))$. Take out $\sigma(a)$, which is never 0. What is left must be 0:
$1 + a - a \cdot \sigma(a) = 0$. So at the lowest point the height $a \cdot \sigma(a)$ is exactly $a + 1$.

</details>

**10.** A storage engine has three levels with 1, 10 and 100 million keys. Every level has a Bloom filter with an error rate of 1%. The memory stays
the same. Which levels should get more bits per key?

<details><summary>Answer</summary>

At the best point, error rate divided by number of keys is equal on all levels. So the rates should be in the ratio 1 to 10 to 100: the small levels
get *more* bits per key and the largest level fewer. With the same memory, the rates 0.013%, 0.13% and 1.28% are possible. A key that does not exist
then costs 0.014 wasted reads instead of 0.03.

</details>

**11.** *(Explain it.)* A friend asks: "Why does everybody write down the standard deviation of the first weights? Why not just say: take small random
numbers?" Answer in three or four sentences.

<details><summary>One possible answer</summary>

A neuron adds many random weights, multiplied by its inputs. How large this sum is depends on only one property of the weights, their standard
deviation, because variances add up and nothing else about the weights enters. If it is too large, the numbers grow in every layer until they explode.
If it is too small, they fade to 0. The right value, $1/\sqrt{n}$ or $\sqrt{2/n}$, depends on the number of inputs, so "small" is not an answer.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Why not start with all weights at zero?</summary>

All neurons of a layer would calculate the same, get the same gradient and stay equal for ever. With zeros it is even worse: every gradient of a
weight has a factor 0 in it (with tanh or ReLU), so no weight moves. The start is a saddle point. Random weights make the neurons different.

</details>

<details><summary>2. Why are the first weights described by a standard deviation, and where does the root of 2/n come from?</summary>

A neuron adds $n$ random terms, and the size of such a sum depends only on the variance of the terms:
$\mathrm{Var}(z) = n \cdot \mathrm{Var}(w) \cdot \mathbb{E}[x^2]$. To keep the size, $\mathrm{Var}(w) = 1/n$. ReLU throws away half of the squares, so
the variance must be twice as large: $2/n$. The standard deviation is its root.

</details>

<details><summary>3. What happens if the learning rate is too high or too low?</summary>

Too low: the loss falls, but slowly. Too high: every step jumps over the minimum and lands farther away than before, so the loss explodes. For a loss
with the curvature $a$ the limit is $2/a$, and $1/a$ is the best. With many weights the steepest direction sets the limit and the flattest one sets
the speed.

</details>

<details><summary>4. Batch, mini-batch or stochastic gradient descent?</summary>

All examples per step: exact, but expensive. One example: cheap, but very noisy. A mini-batch of 32 or more is the usual compromise. All of them are
right on average. The noise falls with the root of the batch size while the work grows with the batch size, so small batches make faster progress per
example.

</details>

<details><summary>5. How does Adam differ from SGD, and what does its bias correction do?</summary>

SGD steps by the learning rate times the gradient. Adam keeps a running average $m$ of the gradient and $v$ of its square, and steps by
$\hat{m} / \sqrt{\hat{v}}$ learning rates, so the size of the gradient cancels. Both averages start at 0 and are too small at first. Dividing by
$1 - \beta^t$, the sum of the weights in the average, repairs that.

</details>

<details><summary>6. Is weight decay the same as L2 regularisation?</summary>

For SGD yes: the slope $\lambda w$ of the penalty shrinks each weight by the share $\eta \lambda$ per step. For Adam no: the penalty would pass
through the division by $\sqrt{\hat{v}}$, and large and small weights would lose about the same amount. AdamW shrinks the weights outside of the
division, so every weight loses the same share.

</details>

<details><summary>7. Why warm up the learning rate, and why let it fall later?</summary>

Warmup: Adam's first steps have the full length for every weight, even if its gradient is only noise, and the loss is often steep at the start.
Falling: with a constant rate the noise of the batches keeps the weights jumping around the minimum. For a loss with the curvature 1 their variance
stays at $\frac{\eta}{2 - \eta} \sigma^2$. A smaller rate at the end lets them settle.

</details>

<details><summary>8. How often should an event store take a snapshot?</summary>

If a snapshot costs $C$ and a load replays $N/2$ events on average, with $r$ loads per event, then the work per event is
$\frac{C}{N} + \frac{r N}{2}$. One part falls and one grows, so the best point is where they are equal: $N = \sqrt{2C/r}$. The bottom is flat: twice
this value costs only 25% more.

</details>

<details><summary>9. You have a fixed budget for many things. How do you split it?</summary>

So that the last unit of budget brings the same gain everywhere. If it did not, you could move a little from the worse place to the better one. This
common gain is the Lagrange multiplier, the price of the budget. Often the result is surprising: the part with the largest need does not always get
the most.

</details>

## Resources

- [Initializing neural networks](https://www.deeplearning.ai/ai-notes/initialization/index.html) (deeplearning.ai): choose weights that are zero, too
  small or too large, and watch a small network train in your browser.
- [Why Momentum Really Works](https://distill.pub/2017/momentum/) (Distill): move the sliders for step size and momentum. The proof in the lesson
  above is worked out there in full.
- [Gradient descent, how neural networks learn](https://www.3blue1brown.com/lessons/gradient-descent) (3Blue1Brown): the idea in moving pictures.
- [Stanford CS231n: Neural Networks Part 3](https://cs231n.github.io/neural-networks-3/): momentum, AdaGrad, learning rates and what to watch while a
  network trains.
- [He et al. (2015)](https://arxiv.org/abs/1502.01852), section 2.2: the original derivation of $\sqrt{2/n}$. It is short, and you know every step of
  it now.
- Next in this repo: [Vanishing and exploding gradients](../backprop/README.md#vanishing-and-exploding-gradients), then
  [Overfitting and honest tests](../metrics/README.md#overfitting-and-honest-tests).
