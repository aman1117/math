# Gradients and backpropagation

A neural network learns by asking each of its numbers the same question: *if I change you a little, what happens to the loss?* All the answers
together are the **gradient**. **Backpropagation** finds them all in one walk from the loss back to the inputs.

You have used the results in the [ml](https://github.com/aman1117/ml) repo: $dW = X^\top dZ$, $p - y$, the backward pass of LayerNorm. Here you derive
them yourself. The method is always the same:

1. Write **one single entry** as a sum.
2. Ask where one number is used, and **add up** its effects.
3. **Recognise** the sum as a matrix product.
4. **Measure**: nudge the number, run the calculation again, and compare.

**After this module** you can write the backward pass of a layer on an empty page, explain every transpose and every sum in it, and test it without
trusting yourself.

**Before you start:** you need the chain rule for one variable ([The chain rule](../derivatives/README.md#the-chain-rule)) and the product of two
matrices ([Matrix multiplication](../matrices/README.md#matrix-multiplication)). Quick test: the slope of $(3x + 1)^2$ at $x = 1$ is 24, and the row
$(1, 2)$ times the matrix with the rows $(1, 0)$ and $(3, 1)$ is $(7, 2)$. If you can check both, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Partial derivatives and the gradient](#partial-derivatives-and-the-gradient) | Many weights, one small step: which direction changes the loss most? |
| [The chain rule over many paths](#the-chain-rule-over-many-paths) | One number changes the loss in several ways at once. What is the total? |
| [Jacobians and why reverse mode is cheap](#jacobians-and-why-reverse-mode-is-cheap) | How can one walk back give a million slopes? |
| [Gradient of a matrix product](#gradient-of-a-matrix-product) | Where do the transposes come from? |
| [Gradient of softmax with cross-entropy](#gradient-of-softmax-with-cross-entropy) | Which scores should go up, which down, and how much? |
| [Gradients through normalisation](#gradients-through-normalisation) | What does dividing by a length do to a gradient? |
| [Vanishing and exploding gradients](#vanishing-and-exploding-gradients) | How much of a gradient survives 80 steps? |
| [Checking a gradient](#checking-a-gradient) | How do I test a formula that I derived myself? |

| File | What it shows |
|---|---|
| `network_visual.cpp` | **Step by step in your terminal:** the tiny network below, forwards, backwards, and measured. Press Enter for each step. |
| `measure_gradients.cpp` | Every formula of this module against a measurement. Break one with `--break transpose` and see which line notices. |
| `long_products.cpp` | A gradient on its way back through 50 layers: it vanishes, explodes, or survives. And two ways to clip it. |
| `backward.hpp` | The backward passes, a few lines each. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module backprop`). |
| `backprop_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read a lesson, cover the text, and do its *Your turn*. Run `./run backprop/network_visual` after the lesson on the matrix product
and `./run backprop/measure_gradients` after the last lesson. Do the [mixed practice](#mixed-practice) on another day.

### The tiny network

Most lessons use one small network with fixed numbers. It has three examples (one per row), two inputs, two hidden units and two scores:

```math
Z = XW + b \qquad H = \mathrm{ReLU}(Z) \qquad S = HV + c \qquad L = \frac{1}{2} \sum (S - Y)^2
```

ReLU replaces every negative number by 0. $S$ holds the scores of the network, and $Y$ says what they should be. The loss $L$ is half of the sum of
all squared differences.

![The values of the tiny network above, their gradients below](images/whole_network.svg)

**What to look at:** above, the forward pass. Check one number on paper: hidden unit 2 of example 1 is $1 \cdot 2 + 2 \cdot (-1) + 1 = 1$. Below, each
gradient stands under its value and has the same shape. This page is about where the red numbers come from.

As in the `ml` repo, $dW$ is short for $\partial L / \partial W$: one slope of the loss for each number in $W$. (`ml/mlp` calls the four parameters
$W_1$, $b_1$, $W_2$ and $b_2$.)

---

## Partial derivatives and the gradient

**The question.** A loss depends on two weights: $L = \frac{1}{2} w_1^2 + 2 w_2^2$. Now $w_1 = 3$ and $w_2 = 1$. You may take one tiny step of a fixed
length, in any direction. Which direction raises the loss fastest? At this point the loss reacts more strongly to $w_2$ than to $w_1$. So should you
change only $w_2$? Guess first.

**Small example.** Move one weight at a time and treat the other one as a fixed number:

- Only $w_1$ moves: $L = \frac{1}{2} w_1^2 + 2$. The slope is $w_1 = 3$.
- Only $w_2$ moves: $L = 4.5 + 2 w_2^2$. The slope is $4 w_2 = 4$.

Now compare four steps. All of them have the length 0.01, and the loss starts at 6.5:

| Step | New loss | Change divided by 0.01 |
|---|---|---|
| only $w_1$: $(0.01, 0)$ | 6.530050 | 3.0 |
| only $w_2$: $(0, 0.01)$ | 6.540200 | 4.0 |
| both: $(0.006, 0.008)$ | 6.550146 | **5.0** |
| both: $(0.008, -0.006)$ | 6.500104 | 0.0 |

The mixture beats the best single weight. And in the last direction almost nothing happens.

**In symbols.** The slope for one weight, while all others stand still, is a **partial derivative**. It is written with a round d. All partial
derivatives together form a vector, the **gradient**:

```math
\nabla L = \left( \frac{\partial L}{\partial w_1}, \frac{\partial L}{\partial w_2} \right) = (w_1, 4 w_2) = (3, 4)
```

Read "partial d L by d w one" and "the gradient of L" (the triangle is called nabla). A small step $d = (d_1, d_2)$ changes the loss by $\Delta L$
("delta L"):

```math
\Delta L \approx \frac{\partial L}{\partial w_1} d_1 + \frac{\partial L}{\partial w_2} d_2 = \nabla L \cdot d
```

"Slope times step, added up over all weights." That is a [dot product](../vectors/README.md#the-dot-product). For the third step it gives
$3 \cdot 0.006 + 4 \cdot 0.008 = 0.05$.

**Why it is true.** First the formula. Take the step in two moves.

1. Move only $w_1$. This is a function of one variable, so the loss changes by about slope times step: $3 d_1$.
2. Then move only $w_2$. That adds about $4 d_2$. We measured this slope at the old place and use it at the new one. But if the slopes don't jump, a
   tiny move changes them only a tiny bit.
3. Together: $3 d_1 + 4 d_2$. How good is it? The exact change in the table was 0.050146, so 0.000146 is missing. This rest consists of squares,
   $\frac{1}{2} d_1^2 + 2 d_2^2$. A step 10 times shorter makes it 100 times smaller.

With a million weights you take a million moves, and the argument stays the same.

Now the direction. For the angle $\theta$ between two arrows, $\nabla L \cdot d = \lVert \nabla L \rVert \lVert d \rVert \cos \theta$
([Angles and cosine similarity](../vectors/README.md#angles-and-cosine-similarity)). Both lengths are fixed, so only the angle counts:

- **Along the gradient** the cosine is 1, its largest value. No direction can be better. The slope there is the length of the gradient:
  $\sqrt{3^2 + 4^2} = 5$.
- **Against the gradient** the cosine is −1. This is the fastest way down, and it is where a training step goes
  ([Gradient descent and the step size](../optimization/README.md#gradient-descent-and-the-step-size)).
- **At a right angle** the cosine is 0. The loss stays the same: you walk along a line of equal height.

If the gradient itself is 0, every direction has the slope 0. Then no direction is the steepest one. This happens at a minimum, for example at
$(0, 0)$.

![A map of the loss with the gradient, and the slope in every direction](images/steepest.svg)

**What to look at:** left, the gradient (red) is put together from the two single slopes (orange). It stands at a right angle on the line of equal
height. Right, the slope in every direction is a cosine wave with the height 5. The two single weights are only two points on it.

**The most useful partial derivative: a product.** In $c = f \cdot m$ hold $m$ still. Then $c$ is a straight line in $f$, and its slope is $m$. **The
slope for one factor is the other factor.** An LSTM cell computes $c = f \cdot m + i \cdot g$: it keeps the share $f$ of the memory $m$ and adds the
share $i$ of the new content $g$. With $f = 0.9$, $m = 2$, $i = 0.5$ and $g = 0.4$ the slope is 2 for $f$, 0.9 for $m$, 0.4 for $i$ and 0.5 for $g$.

**Careful.** *"Against the gradient means towards the minimum."* No. From $(3, 1)$ the steepest way down is the direction $(-3, -4)$, but the minimum
at $(0, 0)$ lies in the direction $(-3, -1)$. The gradient knows the slope at one point and nothing else. That is why training needs many small steps.

**Your turn.** A GRU cell mixes new content $n$ with old memory $m$: $h = (1 - z) \cdot n + z \cdot m$. Take $z = 0.25$, $n = 0.8$ and $m = -0.4$.
What are the three partial derivatives? How much does $h$ change if $z$ grows by 0.01?

<details><summary>Answer</summary>

For $n$ it is $1 - z = 0.75$. For $m$ it is $z = 0.25$. For $z$ write $h = n + z (m - n)$: the slope is $m - n = -1.2$. If $z$ grows by 0.01, then $h$
falls by 0.012. It gets a little more of the old −0.4 and a little less of the new 0.8.

</details>

**Where it is used.**
[mlp: nudge one weight and hold the others](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) ·
[mlp: step against the gradient](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) ·
[cnn: which pixels matter for the answer](https://github.com/aman1117/ml/blob/main/cnn/README.md#13-looking-inside-the-trained-cnn) ·
[lstm: the other factor, for every gate](https://github.com/aman1117/ml/blob/main/lstm/README.md#4-backward-pass-bptt-through-an-lstm) ·
[lstm: the mix of the GRU](https://github.com/aman1117/ml/blob/main/lstm/README.md#7-the-gru-a-lighter-gated-cell)

---

## The chain rule over many paths

**The question.** In the [tiny network](#the-tiny-network) the first input goes into both hidden units, and each hidden unit goes into both scores. So
a change of this input reaches the loss in four ways at the same time, and some of them may work against the others. What is the total effect? And
what if there are a billion ways?

**Small example.** Take example 1 alone. Its inputs are $x_1 = 1$ and $x_2 = 2$, both ReLUs are on, and its loss is $\frac{1}{2} (9 + 1) = 5$. Nudge
$x_1$ from 1 to 1.01 and follow the change:

| | Before | After | Change per unit of $x_1$ |
|---|---|---|---|
| $h_1 = x_1 + x_2$ | 3 | 3.01 | 1 |
| $h_2 = 2 x_1 - x_2 + 1$ | 1 | 1.02 | 2 |
| $s_1 = h_1 + h_2 - 1$ | 3 | 3.03 | 3 |
| $s_2 = -h_1 + 2 h_2 + 1$ | 0 | 0.03 | 3 |
| loss | 5 | 5.0609 | about 6 |

Now sort the same change by path. Along one path the slopes are multiplied, as in the chain rule for one variable. The last slope is score minus
target, because $\frac{1}{2} (s - y)^2$ has the slope $s - y$. That is 3 for $s_1$ and −1 for $s_2$.

| Path | Slopes | Effect |
|---|---|---|
| $x_1 \to h_1 \to s_1 \to L$ | $1 \cdot 1 \cdot 3$ | 3 |
| $x_1 \to h_1 \to s_2 \to L$ | $1 \cdot (-1) \cdot (-1)$ | 1 |
| $x_1 \to h_2 \to s_1 \to L$ | $2 \cdot 1 \cdot 3$ | 6 |
| $x_1 \to h_2 \to s_2 \to L$ | $2 \cdot 2 \cdot (-1)$ | −4 |
| **all together** | | **6** |

Multiply along each path, then add over the paths. One path works against the others. That is fine: its minus sign is part of the sum.

**In symbols.** Let $u_1, \dots, u_k$ be the values that use $x$ directly. Then

```math
\frac{\partial L}{\partial x} = \sum_{i=1}^{k} \frac{\partial L}{\partial u_i} \cdot \frac{\partial u_i}{\partial x}
```

"For every user of x: the gradient that arrives there, times the local slope. Add them up." In the example the users of $x_1$ are $h_1$ and $h_2$.
Their gradients are 4 and 1 (see the picture below), so we get $4 \cdot 1 + 1 \cdot 2 = 6$.

**Why it is true.** Nudge $x$ by a small $\delta$ ("delta").

1. Each user $u_i$ moves by about $\delta$ times its slope, because that is what a slope means.
2. For the loss, this is one small step in all $u_i$ at the same time. The [last lesson](#partial-derivatives-and-the-gradient) says what such a step
   does: slope times step, added up over all coordinates.
3. So $L$ changes by $\delta$ times the sum above, plus a rest of the size $\delta^2$. Divide by $\delta$ and let it go to 0. The rest disappears.

**Backpropagation is this rule, used from the end.** Start at the loss. At each number, add up everything that arrives, and only then pass the sum on.

![Four paths from the input to the loss, and the same result by walking back](images/paths.svg)

**What to look at:** left, four products of three slopes. Right, each red arrow carries the gradient at its start times the slope of this connection.
Unit 1 adds up 3 + 1 = 4 and then sends one number to the input. Such a drawing, with an arrow from every value to its users, is called a **computation graph**.

Why does this save work? It takes out common factors: $a c + b c = (a + b) c$. With four paths you save almost nothing. But take ten weight matrices
with 100 rows and 100 columns. There are $100^9 = 10^{18}$ paths from one input to one output, and only $10 \cdot 100 \cdot 100 = 100{,}000$
connections. Backpropagation uses each connection once.

One condition: a number may pass its gradient on only after *everything* that uses it has reported. Going back through the calculation in the opposite
order guarantees this ([DAGs and topological order](../graphs/README.md#dags-topological-order-and-the-critical-path)).

**One number, used many times.** The bias $b_1$ is added to hidden unit 1 of *every* example. These are three paths with the slope 1. The gradients 4,
−1 and 0 arrive there (column 1 of $dZ$), so $db_1 = 4 - 1 + 0 = 3$. It is the sum, not the average. For the same reason an RNN adds over its time
steps, and a CNN over all positions of a filter.

**Careful.** *"A number that is used twice has two gradients."* It has one: the sum. In code, this is the difference between `=` and `+=`. With `=`
the second message overwrites the first one, and nothing warns you. The smallest test is $L = w \cdot w$ at $w = 3$. Each use sends 3, together 6, and
the slope of $w^2$ at 3 is 6.

**Your turn.** Find the gradient of the second input $x_2$ of example 1 in two ways: over the four paths, and backwards with the red numbers of the
picture. Its weight to $h_1$ is 1, and its weight to $h_2$ is −1.

<details><summary>Answer</summary>

Paths: $1 \cdot 1 \cdot 3 + 1 \cdot (-1) \cdot (-1) + (-1) \cdot 1 \cdot 3 + (-1) \cdot 2 \cdot (-1) = 3 + 1 - 3 + 2 = 3$. Backwards: $h_1$ already
has 4 and $h_2$ already has 1, so it is $1 \cdot 4 + (-1) \cdot 1 = 3$. The second way needs only two multiplications, because it uses the work for
$x_1$ again.

</details>

**Where it is used.**
[rnn: the memory acts on the loss now and later](https://github.com/aman1117/ml/blob/main/rnn/README.md#3-training-loss-and-backpropagation-through-time-bptt) ·
[transformer: a residual connection copies the gradient](https://github.com/aman1117/ml/blob/main/transformer/README.md#the-residual-stream-view) ·
[cnn: one filter, used at every position](https://github.com/aman1117/ml/blob/main/cnn/README.md#through-a-convolution) ·
[llama: several query heads share one key head](https://github.com/aman1117/ml/blob/main/llama/README.md#5-grouped-query-attention-and-the-kv-cache) ·
[autograd: the plus in the code](https://github.com/aman1117/ml/blob/main/autograd/README.md#4-a-value-used-twice-adds-its-gradients)

---

## Jacobians and why reverse mode is cheap

**The question.** A model has a million weights, and one run takes 4 ms. To find the slope for one weight, you can nudge it and run the model again.
For all weights that is a million runs: more than an hour. Backpropagation needs the time of about three runs: 12 ms. How can one walk back give a
million answers?

**Small example.** Example 1 of the tiny network again. Write all slopes between two layers into a table, with one row per output and one column per
input:

```math
\underbrace{\begin{bmatrix} 3 & -1 \end{bmatrix}}_{\text{scores to loss}} \quad
\underbrace{\begin{bmatrix} 1 & 1 \\ -1 & 2 \end{bmatrix}}_{\text{hidden units to scores}} \quad
\underbrace{\begin{bmatrix} 1 & 1 \\ 2 & -1 \end{bmatrix}}_{\text{inputs to hidden units}}
```

The −1 in the middle table says: score 2 falls by 1 when hidden unit 1 grows by 1. Now multiply from left to right:

- $(3, -1)$ times the middle table: $3 \cdot 1 + (-1) \cdot (-1) = 4$ and $3 \cdot 1 + (-1) \cdot 2 = 1$. The row $(4, 1)$ holds the gradients of the
  hidden units.
- $(4, 1)$ times the last table: $4 \cdot 1 + 1 \cdot 2 = 6$ and $4 \cdot 1 + 1 \cdot (-1) = 3$. The row $(6, 3)$ holds the gradients of *both*
  inputs.

These were 8 multiplications. You can also multiply the two tables first:

```math
\begin{bmatrix} 1 & 1 \\ -1 & 2 \end{bmatrix} \begin{bmatrix} 1 & 1 \\ 2 & -1 \end{bmatrix} = \begin{bmatrix} 3 & 0 \\ 3 & -3 \end{bmatrix}
\qquad
\begin{bmatrix} 3 & -1 \end{bmatrix} \begin{bmatrix} 3 & 0 \\ 3 & -3 \end{bmatrix} = \begin{bmatrix} 6 & 3 \end{bmatrix}
```

The answer is the same, but it takes $8 + 4 = 12$ multiplications.

**In symbols.** Such a table is called a **Jacobian** $J$. For a step from $x$ to $y$, let the row $dy$ hold the gradients of the outputs. Then the
gradients of the inputs are the row $dx$:

```math
J_{ij} = \frac{\partial y_i}{\partial x_j} \qquad\qquad dx = dy\, J
```

"Row i, column j: how output i changes with input j. The row that arrives, times the table, is the row that goes on." This product has a name: **vector-Jacobian product**.

**Why it is true.** Three facts:

1. **Row times table is the chain rule.** Entry $j$ of the result is $\sum_i dy_i J_{ij}$. In words: the gradient that arrives at output $i$, times
   the local slope, added up over all outputs. That is the [last lesson](#the-chain-rule-over-many-paths), for all inputs at once.
2. **Both ends lead to the same answer.** In a [product of matrices](../matrices/README.md#matrix-multiplication) you may choose which neighbours you
   multiply first.
3. **The work is different.** A row times a table with $n$ rows and $n$ columns needs $n^2$ multiplications, and the result is a row again. A table
   times a table needs $n^3$, and the result is a table again.

Take ten tables with $n = 1000$. From the loss it takes $10 \cdot 1000^2 = 10^7$ multiplications. From the inputs it takes about
$9 \cdot 1000^3 = 9 \cdot 10^9$. That is 900 times as many.

![Three tables multiplied from both ends, and the cost for wider layers](images/tables.svg)

**What to look at:** left, the green way carries a small row all the time, the orange way carries a table. Right, the gap grows with the width of the
layers, because $n^3$ grows faster than $n^2$.

So **start at the end that has fewer numbers**. A loss is *one* number, and a model has millions of inputs and weights. So we start at the loss and
carry one row. This is **reverse mode**, another name for backpropagation. If you have one input and many outputs ("how does the whole simulation
change when I turn this knob?"), start at the input and carry one column. This is **forward mode**.

**Nobody builds the tables.** ReLU and tanh work on each number alone. So their table is 0 outside the diagonal, and row times table is one
multiplication per number. For an activation $f$ with the slope $f'$ ("f prime") that is $dZ = dH \odot f'(Z)$, where $\odot$ means "entry by entry".
For ReLU the slope is 1 (on) or 0 (off). (Exactly at 0 it has a corner and no slope. Programs take 0 there.) And the table of a layer $z = xW$ is its
transposed weight matrix $W^\top$, which the program has anyway.

**What all slopes cost.** Forwards, a layer needs one matrix product. Backwards, it needs two of the same size: one for the gradient of its weights,
and one to pass the gradient on ([next lesson](#gradient-of-a-matrix-product)). Three products instead of one: that is the "about three runs". For a
language model with $N$ weights people write $2N$ operations per token forwards (one multiplication and one addition per weight), $4N$ backwards, $6N$
together. The other price is memory: the slopes depend on the forward values, so the program must keep them until the walk back.

**Careful.** *"All books write the same formula."* Two habits differ. Some write a gradient as a column. Then the same table gives $dx = J^\top dy$
instead of $dx = dy \thinspace J$. The `rnn` and `lstm` folders do this, for example in $dh_{t-1} = W_{hh}^\top da_t$. And some books put the inputs
into the rows of the table, so what they call $J$ is our $J^\top$. The sums are always the same. If two sources differ by a transpose, check this
first ([rows or columns](../matrices/README.md#rows-or-columns)).

**Your turn.** In example 2, ReLU has switched hidden unit 2 off. The row $(-1, 0)$ arrives at the scores. Walk back to the inputs. The two tables are
the same as above. Between them, multiply by the two slopes of ReLU.

<details><summary>Answer</summary>

$(-1, 0)$ times the middle table is $(-1, -1)$. The slopes of ReLU are 1 and 0, so $(-1, 0)$ goes on. Times the last table: $(-1, -1)$. This is row 2
of $dX$ in the [picture of the whole network](#the-tiny-network).

</details>

**Where it is used.**
[rnn: a product of tables, one per time step](https://github.com/aman1117/ml/blob/main/rnn/README.md#5-vanishing-and-exploding-gradients) ·
[attention: the table of a softmax](https://github.com/aman1117/ml/blob/main/attention/README.md#7-the-backward-pass-of-attention) ·
[autograd: every operation is a vector-Jacobian product](https://github.com/aman1117/ml/blob/main/autograd/README.md#6-pullbacks-are-vector-jacobian-products) ·
[autograd: milliseconds against hours, measured](https://github.com/aman1117/ml/blob/main/autograd/README.md#7-reverse-mode-and-forward-mode) ·
[transformer: the cost of training](https://github.com/aman1117/ml/blob/main/transformer/README.md#11-cost-why-long-context-is-expensive)

---

## Gradient of a matrix product

**The question.** Almost every backward pass in the `ml` repo has these two lines: $dW = X^\top dZ$ and $dX = dZ \thinspace W^\top$. Why is something
transposed? Why does $X^\top$ stand on the left, but $W^\top$ on the right? People say "the shapes tell you". But in the tiny network $W$ has 2 rows
and 2 columns, so $dZ \thinspace W$ has the same shape as $dZ \thinspace W^\top$. Which one is right?

**Small example.** Follow one weight: $w_{21}$, in row 2 and column 1 of $W$. It multiplies the *second* input of an example, and the product goes
into the *first* hidden unit. This happens in every example:

| Example | $w_{21}$ is multiplied by | Gradient that arrives at unit 1 | Effect |
|---|---|---|---|
| 1 | 2 | 4 | 8 |
| 2 | 2 | −1 | −2 |
| 3 | −2 | 0 (ReLU is off) | 0 |
| **all together** | | | **6** |

So the gradient of $w_{21}$ is 6. The numbers 2, 2, −2 are column 2 of $X$. The numbers 4, −1, 0 are column 1 of $dZ$.

![One weight with a path through each example, and the same sum as row times column](images/one_weight.svg)

**What to look at:** left, one path per example. Right, the same three products as "row times column". A column of $X$ is a row of $X^\top$.

Now follow one input: the 2 in row 1 of $X$. It goes into both hidden units of *its own* example, with the weights $w_{21} = 1$ and $w_{22} = -1$. The
gradients 4 and 1 arrive there. So its gradient is $4 \cdot 1 + 1 \cdot (-1) = 3$. That is a row of $dZ$ times a row of $W$.

**In symbols.**

```math
Z = XW + b \quad \Rightarrow \quad dW = X^\top dZ \qquad dX = dZ\, W^\top \qquad db = \sum_n dZ_n
```

$dZ_n$ is row $n$ of $dZ$, so $db$ adds up the examples.

**Why it is true.** Write down one entry of $Z$. It is row $n$ of $X$ times column $j$ of $W$, plus the bias:

```math
Z_{nj} = \sum_i X_{ni} W_{ij} + b_j
```

**One weight.** Where does $W_{ij}$ appear? In $Z_{nj}$ for every example $n$, each time with the factor $X_{ni}$, and nowhere else. Add up over these
paths:

```math
\frac{\partial L}{\partial W_{ij}} = \sum_n X_{ni}\, dZ_{nj} = \sum_n (X^\top)_{in}\, dZ_{nj} = (X^\top dZ)_{ij}
```

The step in the middle is the reason for the transpose. A matrix product is a sum like $\sum_n A_{in} B_{nj}$: the summed index stands in the middle.
In $X_{ni}$ it stands on the outside. So we write the same number with swapped indices, and a matrix with swapped indices is called the transpose.

**One input.** $X_{ni}$ appears in $Z_{nj}$ for every hidden unit $j$ of its own row, with the factor $W_{ij}$:

```math
\frac{\partial L}{\partial X_{ni}} = \sum_j dZ_{nj} W_{ij} = \sum_j dZ_{nj} (W^\top)_{ji} = (dZ\, W^\top)_{ni}
```

If the same $X$ feeds two layers, as in LLaMA's SwiGLU block or next to a LoRA adapter, each of them sends back such a product, and the two are added.

**One bias.** $b_j$ appears in $Z_{nj}$ for every example, with the factor 1, so $db_j = \sum_n dZ_{nj}$. This is a case of a general rule. The code
copies the row $b$ to every example (broadcasting), and **what was copied on the way forward is added up on the way back**.

So $dZ \thinspace W^\top$ is right: each row of $dZ$ times the table $W^\top$ of the last lesson. For example 1 it gives $(6, 3)$. The wrong
$dZ \thinspace W$ gives $(5, 7)$, with the same shape and without any error message.

**What it needs.** $dW$ needs $X$. So every layer must keep its input until the walk back. Much of the memory of training goes there.

**Careful.** *"The shapes tell you the formula."* They help you to *remember* it. With $N$ examples, $D$ inputs and $K$ units, $dW$ must have $D$ rows
and $K$ columns, and only $X^\top dZ$ fits. But for a square matrix several products fit, and every RNN has a square matrix. Derive one entry, then
[measure](#checking-a-gradient).

**Your turn.** Attention compares every query with every key: $S = Q K^\top$, that is $S_{ij} = \sum_k Q_{ik} K_{jk}$. Derive $dK$ from one entry
$K_{jk}$. Then try it with one query $Q = (1, 2)$, two keys and $dS = (1, -1)$.

<details><summary>Answer</summary>

$K_{jk}$ appears in $S_{ij}$ for every query $i$, with the factor $Q_{ik}$. So $dK_{jk} = \sum_i dS_{ij} Q_{ik}$. In $dS_{ij}$ the summed index $i$
stands on the outside, so $dS$ is transposed: $dK = dS^\top Q$. (In the same way, $dQ = dS \thinspace K$.) In numbers: key 1 gets
$1 \cdot (1, 2) = (1, 2)$, and key 2 gets $-1 \cdot (1, 2) = (-1, -2)$. (Attention also divides the scores by $\sqrt{d}$. Then $dK$ is divided by
$\sqrt{d}$, too.)

</details>

**Where it is used.**
[mlp: the four lines of every layer](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) ·
[attention: queries, keys and values](https://github.com/aman1117/ml/blob/main/attention/README.md#7-the-backward-pass-of-attention) ·
[finetuning: LoRA, two products in a row](https://github.com/aman1117/ml/blob/main/finetuning/README.md#6-the-backward-passes-and-the-gradient-check) ·
[cnn: a convolution as one product](https://github.com/aman1117/ml/blob/main/cnn/README.md#through-a-convolution) ·
[distributed: why training remembers every input](https://github.com/aman1117/ml/blob/main/distributed/README.md#4-the-memory-anatomy-of-training)

---

## Gradient of softmax with cross-entropy

**The question.** A classifier gives three classes the scores 1.61, 1.10 and 0.69. The second class is the right one. Which scores should go up, which
should go down, and how strongly? Or is it enough to raise the right one?

**Small example.** These scores give round numbers: $e^{1.61} = 5$, $e^{1.10} = 3$ and $e^{0.69} = 2$ (rounded).
[Softmax](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp) divides them by their sum 10. The probabilities are $p = (0.5, 0.3, 0.2)$.
The loss is minus the logarithm of the right probability, $-\ln 0.3 = 1.204$ ([Cross-entropy](../information/README.md#cross-entropy-and-perplexity)).

Raise the first score by 0.01. The 5 becomes $5 \cdot e^{0.01} = 5.050$, the sum becomes 10.050, and the right class falls to $3 / 10.050 = 0.2985$.
The loss rises by 0.005, so the slope is 0.5. Do the same with the other two scores:

| Class | 1 | 2 (right) | 3 |
|---|---|---|---|
| probability | 0.5 | 0.3 | 0.2 |
| measured slope of the loss | 0.5 | −0.7 | 0.2 |

Can you see the rule? It is the probability itself, and 1 less for the right class.

**In symbols.** Write the truth as a vector $y$ with a 1 for the right class and 0 everywhere else, here $(0, 1, 0)$. With the scores $s$:

```math
p = \mathrm{softmax}(s) \qquad L = -\sum_k y_k \ln p_k \qquad \Rightarrow \qquad \frac{\partial L}{\partial s} = p - y
```

"Predicted minus true." A training step goes *against* the gradient. So the right score is pushed up by what is missing to 1, and every wrong score is
pushed down by the probability that it wrongly has.

**Why it is true.** Let $r$ be the right class. Take the logarithm of the fraction first:

```math
L = -\ln \frac{e^{s_r}}{\sum_k e^{s_k}} = -s_r + \ln \sum_k e^{s_k}
```

Now nudge one score $s_j$:

- The first term has the slope −1 if $j$ is the right class, and 0 if not. That is $-y_j$.
- The second term is the logarithm of a sum. Its slope is 1 divided by the sum, times the slope of the sum, $e^{s_j}$. That is the fraction we know as
  $p_j$.

Together $p_j - y_j$.

**The table of softmax alone.** Attention uses softmax without a logarithm behind it. So we also need its
[Jacobian](#jacobians-and-why-reverse-mode-is-cheap). Write $T$ for the sum $\sum_k e^{s_k}$ and use the
[quotient rule](../derivatives/README.md#rules-for-derivatives) for one entry:

```math
\frac{\partial p_i}{\partial s_i} = \frac{e^{s_i}\, T - e^{s_i} e^{s_i}}{T^2} = p_i (1 - p_i) \qquad\qquad \frac{\partial p_i}{\partial s_j} = \frac{0 - e^{s_i} e^{s_j}}{T^2} = -p_i\, p_j \quad (i \ne j)
```

Raising one score raises its own probability and lowers all others. The `ml` repo writes the whole table as $\mathrm{diag}(p) - p p^\top$. Here
$\mathrm{diag}(p)$ is a table with the numbers of $p$ on the diagonal and 0 elsewhere, and entry $(i, j)$ of $p p^\top$ is $p_i p_j$. If a row $g$
arrives, then row times table is

$$ds_j = p_j g_j - \sum_i g_i p_i p_j = p_j \Big( g_j - \sum_i g_i p_i \Big)$$

Test it. The logarithm sends $g = (0, -1/0.3, 0)$, because only the second probability is in the loss. The sum is −1. So the scores get $0.5 \cdot 1$,
then $0.3 \cdot (-3.33 + 1)$ and $0.2 \cdot 1$, that is $(0.5, -0.7, 0.2)$. Again $p - y$.

![The table of slopes of a softmax for small and for large scores](images/softmax_table.svg)

**What to look at:** left, our example. Every row adds up to 0, because raising all scores together changes nothing. Right, the same scores 8 times as
large. The softmax is almost sure, all slopes are near 0, and almost no gradient gets through. Without the division by $\sqrt{d}$, the scores of an
attention head with $d = 64$ would be $\sqrt{64} = 8$ times larger.

**Why softmax and cross-entropy belong together.** A softmax that is sure has tiny slopes, even if it is sure and *wrong*. But then the right
probability $p_r$ is tiny, too, and the logarithm sends the huge factor $-1 / p_r$. The two cancel, and $p - y$ is left. Read the scores of the tiny
network as votes for two classes:

![Predicted probability and truth for the three examples](images/softmax_push.svg)

**What to look at:** each arrow goes from the prediction to the truth. This is the direction in which the score is pushed. The arrow is long when the
model is sure and wrong. When it is sure and right, almost nothing is left to push, and the gap is too small for an arrow.

In the network only this first message changes. It is now $(P - Y) / 3$ instead of $S - Y$, where the 3 comes from averaging the loss over three
examples. (If a mask excludes some rows from the loss, they get 0, and you divide by the number of rows that count.) The walk back from there is the
same code.

**Careful.** *"The squared error of the scores would do the same."* Look at example 3. Its scores $(0, 3)$ are right, but the squared error sends
$(0, 2)$, because 3 is not exactly 1. It punishes the model for being too right. Softmax with cross-entropy sends $(0.05, -0.05)$ and leaves it almost
alone.

**Your turn.** At one position a language model gives four tokens the probabilities 0.1, 0.6, 0.25 and 0.05. The third token is the right one. (a)
What is the gradient of the four scores, and what is the sum of its entries? (b) The fourth token never occurs in the training text. What happens to
its score?

<details><summary>Answer</summary>

(a) It is $(0.1, 0.6, -0.75, 0.05)$. The sum is 0, because the probabilities and the truth both add up to 1. (b) For this token $y$ is 0 at every
position. So its gradient is its probability, which is always positive, and its score is only ever pushed down.

</details>

**Where it is used.**
[mlp: the loss of a classifier](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) ·
[rag: the most similar wrong passage is pushed hardest](https://github.com/aman1117/ml/blob/main/rag/README.md#infonce-with-in-batch-negatives) ·
[tokenizer: tokens that never occur](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#7-vocabulary-size-compression-vs-parameters-vs-rare-tokens) ·
[attention: why scores are divided by √d](https://github.com/aman1117/ml/blob/main/attention/README.md#5-why-divide-by-d_k) ·
[distributed: gradients too small for 16 bits](https://github.com/aman1117/ml/blob/main/distributed/README.md#why-fp16-gradients-underflow)

---

## Gradients through normalisation

**The question.** A search model turns each text into a vector and divides it by its length, so that only the direction counts. How does a gradient go
back through this division? A natural guess: divide the gradient by the length, too. In the `rag` folder the gradient check rejects this formula. What
is missing?

**Small example.** The vector $z = (3, 4)$ has the length 5, so $e = z / 5 = (0.6, 0.8)$. The gradient $de = (2, 1)$ arrives at $e$. Go back in three
steps:

1. How much of it points along $e$? The dot product says $2 \cdot 0.6 + 1 \cdot 0.8 = 2$. So the part along $e$ is $2 \cdot (0.6, 0.8) = (1.2, 1.6)$.
2. Remove this part: $(2, 1) - (1.2, 1.6) = (0.8, -0.6)$.
3. Divide by the length 5: $dz = (0.16, -0.12)$.

Test it with a nudge. The loss $L = 2 e_1 + e_2$ has the gradient $(2, 1)$, and its value is 2. For $z = (3.01, 4)$ the length is 5.0060, and $L$ is
2.0016. The change 0.0016 for a nudge of 0.01 is a slope of 0.16. The guess would have been $2 / 5 = 0.4$.

**In symbols.** With $\lVert z \rVert$ for the length of $z$:

```math
e = \frac{z}{\lVert z \rVert} \qquad \Rightarrow \qquad dz = \frac{de - (de \cdot e)\, e}{\lVert z \rVert}
```

"Take the gradient, remove its part along e, divide by the length." Removing the part along a direction is a
[projection](../vectors/README.md#projection).

**Why it is true.** First without any calculation. Make $z$ longer, but don't turn it. Then $e$ stays the same, and so does the loss: the slope in the
direction of $z$ is 0. A slope in a direction is the [dot product with the gradient](#partial-derivatives-and-the-gradient). So $dz$ must stand at a
right angle to $z$. And it does: $0.16 \cdot 3 - 0.12 \cdot 4 = 0$.

Now one entry. Write $r$ for the length.

1. The slope of the length: $r^2 = \sum_k z_k^2$. Take the slope for $z_j$ on both sides: $2 r \frac{\partial r}{\partial z_j} = 2 z_j$. So
   $\frac{\partial r}{\partial z_j} = z_j / r = e_j$.
2. The slope of $e_i = z_i / r$, with the quotient rule. The symbol $\delta_{ij}$ ("delta i j") is 1 if $i = j$, and 0 if not:

   $$\frac{\partial e_i}{\partial z_j} = \frac{\delta_{ij} r - z_i e_j}{r^2} = \frac{\delta_{ij} - e_i e_j}{r}$$

3. Multiply by the gradient that arrives, and add up over all outputs $i$:

   $$dz_j = \sum_i de_i \frac{\delta_{ij} - e_i e_j}{r} = \frac{1}{r} \Big( de_j - e_j \sum_i de_i e_i \Big)$$

The last sum is the dot product $de \cdot e$, and we have the formula.

**LayerNorm is the same idea, twice.** It subtracts the mean $\mu$ of the $C$ numbers of a token and divides by their standard deviation $\sigma$. The
result is $\hat{x} = (x - \mu) / \sigma$. If the gradient $d$ arrives at $\hat{x}$, then

```math
dx = \frac{1}{\sigma} \Big( d - \mathrm{mean}(d) - \hat{x} \cdot \mathrm{mean}(d \odot \hat{x}) \Big)
```

Go back through its two steps, the last one first:

- **Dividing by σ.** The numbers $u = x - \mu$ have the mean 0, so $\sigma$ is their length divided by $\sqrt{C}$. Up to this constant we divide by a
  length, and the rule from above holds with $\sigma$ in its place: remove the part of $d$ along $\hat{x}$, then divide by $\sigma$. The part along
  $\hat{x}$ is $\hat{x}$ times $(d \cdot \hat{x}) / (\hat{x} \cdot \hat{x})$. The squares of $\hat{x}$ have the mean 1, so
  $\hat{x} \cdot \hat{x} = C$, and the fraction is the mean of $d \odot \hat{x}$.
- **Subtracting the mean.** $u_i = x_i - \frac{1}{C} \sum_k x_k$. The number $x_j$ appears in its own $u_j$ with the factor 1, and in every $u_i$ with
  the factor $-\frac{1}{C}$. Add up over these paths: $dx_j = du_j - \frac{1}{C} \sum_i du_i$. So the mean of the gradient is subtracted. (The removed
  part has the mean 0, like $\hat{x}$, so only the mean of $d$ is left.)

An example: the token $(1, 1, 5, 5)$ has $\mu = 3$ and $\sigma = 2$, so $\hat{x} = (-1, -1, 1, 1)$. The gradient $d = (0, 0, 0, 4)$ arrives: only the
last output matters to the loss. Subtract its mean 1: $(-1, -1, -1, 3)$. The mean of $d \odot \hat{x}$ is 1, so subtract $\hat{x}$: $(0, 0, -2, 2)$.
Divide by 2: $dx = (0, 0, -1, 1)$.

![A gradient split at the unit circle, and the steps of LayerNorm](images/normalise.svg)

**What to look at:** left, only the part of the gradient that turns z survives. Right, each grey step removes a part that LayerNorm would undo anyway:
first a common shift of all numbers, then a common stretch. RMSNorm does not subtract the mean, so its gradient has only the second step.

**Careful.** *"A normalisation only rescales, so it only rescales the gradient."* It also mixes the numbers: only output 4 asked for a change, but
input 3 gets a gradient, too. The scale matters as well. A small $\sigma$ makes the gradient *larger*. In `transformer` the first LayerNorm divides by
about 0.1 and so multiplies the gradient by about 10. And if all numbers of a token are equal, $\sigma$ is 0. So that nobody divides by 0, real code
adds a tiny number, such as $10^{-5}$, to the variance.

**Your turn.** $z = (6, 8)$ is twice as long as before, and the same $de = (2, 1)$ arrives. What is $dz$? What does that mean for long vectors?

<details><summary>Answer</summary>

The direction $e$ is the same, so step 2 gives $(0.8, -0.6)$ again. Now divide by 10: $dz = (0.08, -0.06)$, half as much as before. The longer a
vector is, the smaller its gradient.

</details>

**Where it is used.**
[rag: embeddings of length 1](https://github.com/aman1117/ml/blob/main/rag/README.md#7-the-backward-pass) ·
[transformer: LayerNorm and its two extra terms](https://github.com/aman1117/ml/blob/main/transformer/README.md#7-the-backward-pass-layer-by-layer) ·
[llama: RMSNorm has one term less](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm)

---

## Vanishing and exploding gradients

**The question.** The first character of a text should influence a prediction 80 characters later. To learn this, the gradient must walk back 80
steps. A fresh RNN in the `lstm` folder keeps about 54% of it per step. How much arrives: 5%? 0.1%? Guess.

**Small example.** $0.54^{80}$ is about $4 \cdot 10^{-22}$. Nothing arrives. With a factor a little above 1, the opposite happens:

| Factor per step | after 10 steps | after 50 | after 100 |
|---|---|---|---|
| 0.5 | 0.001 | $9 \cdot 10^{-16}$ | $8 \cdot 10^{-31}$ |
| 0.9 | 0.35 | 0.005 | 0.00003 |
| **1** | **1** | **1** | **1** |
| 1.1 | 2.6 | 117 | 13,781 |

There is no "about 1" here. In the long run, any factor below 1 leads to 0, and with any factor above 1 the product grows without limit. (For a
negative factor only the size counts: −2 grows as fast as 2.)

**In symbols.** On the way back through $n$ layers, the gradient is multiplied by $n$ tables:

```math
g_{\text{first}} = g_{\text{last}} \cdot J_n \cdot J_{n-1} \cdots J_1 \qquad\qquad \lVert g_{\text{first}} \rVert \le q^n \cdot \lVert g_{\text{last}} \rVert
```

The gradient starts at the last layer and arrives at the first one. Here $q$ is the largest factor by which any of these tables can stretch a row. For
a single unit $h_t = \tanh(w h_{t-1})$ each table is one number: the slope of tanh times $w$.

**Why it is true.** Follow the length of the row. By definition of $q$, the first table makes it at most $q$ times as long. The second one makes this
at most $q$ times as long, so together $q^2$. After $n$ tables it is $q^n$. So if $q$ is below 1, the gradient *must* vanish. If $q$ is above 1, it *can*
explode, but it need not: that depends on the directions.

Tanh, ReLU and sigmoid can only make the factors smaller. The slopes of tanh and ReLU are at most 1 and that of a sigmoid is at most $\frac{1}{4}$, so
ten sigmoids in a row multiply the gradient by at most $4^{-10}$, about one millionth. GELU and SiLU, the activations of `transformer` and `llama`,
can also stretch a little: their slopes go up to 1.13 and 1.10. (The largest stretch of a matrix is its
[largest singular value](../eigen_svd/README.md#the-singular-value-decomposition). For one matrix used again and again, as in an RNN, see
[Powers of a matrix](../eigen_svd/README.md#powers-of-a-matrix-and-power-iteration).)

**Against vanishing: a path without a factor.** A residual layer computes $h + F(h)$ instead of $F(h)$: a shortcut plus a branch. For one unit, its
slope is $1 + F'$, so the gradient that goes on is

$$g \cdot (1 + F') = g + g \cdot F'$$

The gradient is passed on *untouched*, and the branch adds its share. Take ten layers with the small slope 0.1. Without the shortcut,
$0.1^{10} = 10^{-10}$ is left. With it, $1.1^{10} = 2.6$. Multiply out $(1 + 0.1)^{10}$ and you get
[one product per path](#the-chain-rule-over-many-paths). One of these paths takes all ten shortcuts, and its product is 1. An LSTM has the same path
through time: $c_t = f_t \odot c_{t-1} + \dots$ multiplies the gradient by $f_t$, and the network can learn to keep it near 1.

![The length of a gradient on its way back through 50 layers](images/depth.svg)

**What to look at:** a measurement with random weights, on a log scale. The solid lines have no shortcuts: a constant factor per layer is a straight
line. The dashed lines have shortcuts, and the length stays between about 1 and 2.

A shortcut does not forbid growth: $1.1^{100}$ is 13,781. So the branches must start small. GPT-2 divides their starting weights by the square root of
the number of residual layers, and the measurement divides its branches in the same way.

**Against exploding: clipping.** If the gradient $g$ of all weights together is longer than a limit $c$, shrink it to the length $c$:

```math
g \leftarrow g \cdot \min\left( 1, \frac{c}{\lVert g \rVert} \right)
```

$(24, 7)$ has the length 25. With the limit 5 it is multiplied by $5 / 25$ and becomes $(4.8, 1.4)$. A simpler way cuts every single number to the
range from −5 to 5. That gives $(5, 5)$.

![A long gradient, clipped in two ways](images/clipping.svg)

**What to look at:** shrinking keeps the direction (green). Cutting each number changes it (orange), because it hits the large numbers more than the
small ones.

**Careful.** *"Clipping helps against vanishing gradients."* Its factor is never larger than 1, so it can only make a gradient shorter. The limit also
depends on the scale of the loss. If you add up four small batches and forget to divide by 4, the gradient is four times as long, and the same limit
cuts far more often.

**Your turn.** A model is spread over two GPUs. The part of the gradient on GPU 1 has the length 3, the part on GPU 2 has the length 4. The limit is 1.
By which factor must each GPU multiply its part?

<details><summary>Answer</summary>

The whole gradient has the length $\sqrt{3^2 + 4^2} = 5$, not 7: squares add up, lengths don't. So the factor is $1/5$ on *both* GPUs. Each GPU only
has to tell the other its sum of squares, one number. If each one clipped its own part, the factors would be $1/3$ and $1/4$, and the direction would
change.

</details>

**Where it is used.**
[rnn: one matrix, used at every step](https://github.com/aman1117/ml/blob/main/rnn/README.md#5-vanishing-and-exploding-gradients) ·
[rnn: both kinds of clipping](https://github.com/aman1117/ml/blob/main/rnn/README.md#gradient-clipping) ·
[lstm: a memory that is added, not multiplied](https://github.com/aman1117/ml/blob/main/lstm/README.md#2-the-core-idea-a-separate-memory-with-an-additive-update) ·
[transformer: the residual stream](https://github.com/aman1117/ml/blob/main/transformer/README.md#the-residual-stream-view) ·
[distributed: what gradient accumulation does to the limit](https://github.com/aman1117/ml/blob/main/distributed/README.md#6-gradient-accumulation)

---

## Checking a gradient

**The question.** You have derived a formula and written 30 lines of C++. Nothing crashes, and the loss goes down. Is the gradient right? What can you
compare it with, if you don't trust your own calculus?

**Small example.** Take $w_{21} = 1$ of the tiny network. Our formula says that its gradient is 6. Set it to 0.9 and to 1.1, and run only the forward
pass:

| $w_{21}$ | 0.9 | 1 | 1.1 |
|---|---|---|---|
| loss | 6.98 | 7.5 | 8.18 |

- **One side:** $(8.18 - 7.5) / 0.1 = 6.8$. Is that 6 or not?
- **Both sides:** $(8.18 - 6.98) / 0.2 = 6$. Exactly our formula.

**In symbols.** The **central difference** nudges a weight $w$ by a small $\varepsilon$ ("epsilon") in both directions:

```math
\frac{\partial L}{\partial w} \approx \frac{L(w + \varepsilon) - L(w - \varepsilon)}{2 \varepsilon}
```

It uses only the forward pass, so a mistake in the backward pass cannot hide in it. To compare a formula $a$ with a measurement $m$, take the **relative
error** $\lVert a - m \rVert / (\lVert a \rVert + \lVert m \rVert)$. It is 0 if they are equal and at most 1.

**Why it is true** that two sides are so much better than one. Near $w$, a smooth curve is a straight line, plus a bend, plus smaller terms
([Small changes](../derivatives/README.md#small-changes-linear-approximation)). With $L'$, $L''$ and $L'''$ for the first three derivatives:

```math
L(w \pm \varepsilon) = L \pm \varepsilon L' + \frac{\varepsilon^2}{2} L'' \pm \frac{\varepsilon^3}{6} L''' + \dots
```

- **One side:** subtract $L$ and divide by $\varepsilon$. You get $L' + \frac{\varepsilon}{2} L''$ and smaller terms. The error shrinks like
  $\varepsilon$.
- **Both sides:** the bend $\frac{\varepsilon^2}{2} L''$ is the same on both sides, so it cancels. You get $L' + \frac{\varepsilon^2}{6} L'''$ and
  smaller terms. The error shrinks like $\varepsilon^2$: a step 10 times smaller makes it 100 times smaller.

In the example, $L = 7.5 + 6 \varepsilon + 8 \varepsilon^2$. One side is off by $8 \varepsilon = 0.8$. Both sides are exact, because a parabola has no
third derivative.

**How small should ε be?** Not as small as possible. A `double` keeps about 16 digits, so a loss near 1 has a rounding error of about $10^{-16}$.
Dividing by $\varepsilon$ makes this error larger. For a function whose values and derivatives are near 1, the total error is roughly

```math
\varepsilon^2 + \frac{10^{-16}}{\varepsilon}
```

The first part falls when $\varepsilon$ gets smaller, the second part grows. They are equal at $\varepsilon^3 = 10^{-16}$, which is
$\varepsilon \approx 5 \cdot 10^{-6}$. So take **$10^{-5}$ in double**. A `float` has only about 7 digits. There the best step is near 0.005, and only
four or five digits come out right. So check gradients in double.

![The error of a measured gradient for different sizes of the nudge](images/step_size.svg)

**What to look at:** from right to left, the error first falls: slowly for one side, fast for both sides. Then rounding takes over, and a smaller step
makes everything worse.

**How close is close enough?** With a good step in double, a right formula gives a relative error of about $10^{-7}$ or less. A typical mistake (a
missing transpose, a forgotten sum) gives between 0.01 and 1. Run `./run backprop/measure_gradients --break transpose` to see it.

**A quick test for millions of weights.** Don't nudge the weights one by one. Nudge *all* of them, in one random direction $d$. By the
[first lesson](#partial-derivatives-and-the-gradient), the slope in this direction is $\nabla L \cdot d$. Two runs test the whole gradient. For
example, let $d$ have the rows $(1, -1)$ and $(2, 1)$, and move $W$ by $\pm 0.01 \cdot d$. The slope is
$5 \cdot 1 + (-3) \cdot (-1) + 6 \cdot 2 + (-6) \cdot 1 = 14$, and the measurement gives 14. The numbers of $d$ must be random. If they were all equal,
you would only test the *sum* of the gradient, and a transposed matrix has the same sum. (If the test fails, it does not tell you *where* the
mistake is.)

**Careful.** *"The loss goes down, so the gradient is right."* Forget the switch of ReLU in the tiny network, and use $dH$ in place of $dZ$. The
gradient of $W$ becomes 7, −2, 10, −8 instead of 5, −3, 6, −6. That is wrong, but it still points roughly uphill, so a step of 0.01 against it lowers
the loss from 7.5 to 6.3. Nothing looks suspicious. Only a measurement finds the bug.

The measurement can be fooled, too:

- **By a kink.** If a ReLU switches between $w - \varepsilon$ and $w + \varepsilon$, the result is wrong. In the example, $\varepsilon = 1$ gives 8
  instead of 6.
- **By a loss that hides mistakes.** The outputs of LayerNorm always add up to 0, and those of softmax to 1. So the right gradient of their plain sum
  is 0, and many wrong formulas give 0, too, for example LayerNorm without its stretch term. Multiply the outputs by random numbers before you add
  them up.
- **By a right gradient of 0.** The formula says 0, and the measurement says perhaps $10^{-12}$, because of rounding. The relative error is then 1,
  although nothing is wrong. So look at the two lengths as well: if both are tiny, the check has passed.

**Your turn.** Your formula says that a slope is 4. You measure $L = 3.0405$ at $w + 0.01$ and $L = 3.0005$ at $w - 0.01$. What do you conclude?

<details><summary>Answer</summary>

The measured slope is $0.04 / 0.02 = 2$. The relative error is $\lvert 4 - 2 \rvert / (4 + 2) = 0.33$, far too large. The formula is wrong. A factor
of exactly 2 is a good hint: perhaps you forgot the $\frac{1}{2}$ in front of a square.

</details>

**Where it is used.**
[mlp: the first gradient check](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) ·
[lstm: every gradient of a cell](https://github.com/aman1117/ml/blob/main/lstm/README.md#4-backward-pass-bptt-through-an-lstm) ·
[transformer: every layer alone, then all together](https://github.com/aman1117/ml/blob/main/transformer/README.md#7-the-backward-pass-layer-by-layer) ·
[cnn: stay away from kinks and ties](https://github.com/aman1117/ml/blob/main/cnn/README.md#17-practical-tips--debugging-checklist) ·
[llama: which checks fail when one line is wrong](https://github.com/aman1117/ml/blob/main/llama/README.md#7-the-backward-pass-layer-by-layer)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The steepest direction is the weight with the largest slope." | (0.006, 0.008) beats (0, 0.01). | It is the gradient: every weight moves in proportion to its slope. |
| "Two uses of a weight give two gradients." | With `=` instead of `+=` one of them is lost. | One gradient: the sum over all uses. |
| "The gradient of a bias is the average over the batch." | 4 − 1 + 0 = 3. | It is the sum. If the loss is an average, the division is already inside the gradients that arrive. |
| "The shapes tell me where the transpose goes." | For a square matrix both versions fit. | Derive one entry, then measure. |
| "A normalisation only rescales the gradient." | 0.16, not 0.4. | It also removes the directions that the normalisation ignores. |
| "Clipping cures vanishing gradients." | It never makes a gradient longer. | Vanishing needs a path with a factor near 1. |
| "The smaller the nudge, the better the check." | At $10^{-12}$ only four digits are right. | About $10^{-5}$ in double. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A weight is used by three examples. It is multiplied by 2, −1 and 3, and the gradients 1, 4 and −2 arrive. The three
effects are 2, −4 and −6. What is the gradient of the weight?

<details><summary>Answer</summary>

The sum: $2 - 4 - 6 = -8$.

</details>

**2.** *(Finish the last two steps.)* The gradient $(8, 6)$ should be clipped to the length 5. Its length is $\sqrt{64 + 36} = 10$. So the factor is …
and the clipped gradient is … .

<details><summary>Answer</summary>

The factor is $5 / 10 = 0.5$, and the clipped gradient is $(4, 3)$. It has the length 5 and the same direction.

</details>

**3.** A query is compared with four passages. Softmax gives them the probabilities 0.15, 0.05, 0.10 and 0.70. The first passage is the right one.
Which score gets the strongest push? Which *wrong* passage is pushed hardest, and how does that compare with passage 2?

<details><summary>Answer</summary>

The gradient is $(-0.85, 0.05, 0.10, 0.70)$. The right score gets the strongest push, upwards. Among the wrong ones it is passage 4: 0.70 against
0.05, 14 times as hard as passage 2. Such a passage is called a hard negative. It teaches the model most.

</details>

**4.** An RNN keeps 80% of the gradient per step. After how many steps is less than 1% left?

<details><summary>Answer</summary>

Solve $0.8^n = 0.01$ with [logarithms](../exponents_logs/README.md#logarithms): $n = \ln 0.01 / \ln 0.8 = 20.6$. So after 21 steps.

</details>

**5.** LoRA computes $h = xA$ and $y = hB$. Take $x = (1, 2)$, let $A$ be the column with the entries 1 and 1, and let $B$ start as the row $(0, 0)$.
The gradient $dy = (1, -2)$ arrives. What are $dB$ and $dA$? Which of the two learns in the first step?

<details><summary>Answer</summary>

$h = 1 + 2 = 3$. So $dB = h^\top dy = 3 \cdot (1, -2) = (3, -6)$. The gradient that goes on to $h$ is $dy B^\top = 0$, so $dA = x^\top dh$ is 0. In
the first step only $B$ learns. After that $B$ is no longer 0, and $A$ learns, too. If both started at 0, then $h = 0$ and both gradients would stay 0
for ever.

</details>

**6.** A layer has 256 inputs and 256 outputs. Its weights are random, with mean 0 and standard deviation 0.05. A gradient walks back through it
(ignore the activation). By which factor does its length change, roughly? What is left after 20 such layers? Which standard deviation would keep the
length?

<details><summary>Answer</summary>

Each entry of $dZ \thinspace W^\top$ is a sum of 256 random terms. [Variances add](../expectation/README.md#adding-random-quantities): the entry has
the variance $0.05^2$ times the squared length of the arriving row. There are 256 such entries, so the squared length changes by the factor
$256 \cdot 0.05^2 = 0.64$, and the length by 0.8. After 20 layers $0.8^{20} = 0.012$ is left, about 1%. To keep the length, $256 \cdot \sigma^2$ must
be 1, so $\sigma = 1/16 = 0.0625$. This is how [starting weights](../optimization/README.md#starting-weights) are chosen.

</details>

**7.** The gradient $(3, 4)$ arrives at the unit vector of $z = (0, 5)$. What goes on to $z$?

<details><summary>Answer</summary>

The unit vector is $(0, 1)$. The part of the gradient along it is $(0, 4)$. Remove it: $(3, 0)$. Divide by the length 5: $(0.6, 0)$. Only turning $z$
can change the loss, and here that means moving it sideways.

</details>

**8.** The number $w$ is used twice: $y = w \cdot (w x + 1)$ with $w = 2$ and $x = 3$. What does each use contribute to the slope of $y$ for $w$?
Check the sum with a central difference and the step 0.1.

<details><summary>Answer</summary>

The outer $w$ is multiplied by $w x + 1 = 7$, so it contributes 7. The inner $w$ is multiplied by $x$ and then by the outer $w$, so it contributes
$3 \cdot 2 = 6$. Together 13. The check: $y = 15.33$ at 2.1 and $y = 12.73$ at 1.9, and $2.6 / 0.2 = 13$.

</details>

**9.** A layer computes $Z = XW$ with 32 examples, 10 inputs and 50 units. Which shape has $dZ$? Which product gives $dW$, and how many
multiplications does it need?

<details><summary>Answer</summary>

$dZ$ has the shape of $Z$: 32 rows and 50 columns. $dW = X^\top dZ$ is $(10, 32)$ times $(32, 50)$, which gives 10 rows and 50 columns, the shape of
$W$. It needs $10 \cdot 32 \cdot 50 = 16{,}000$ multiplications, exactly as many as $XW$.

</details>

**10.** RMSNorm multiplies the $C$ numbers of a token by the scale $r = m^{-1/2}$, where $m$ is the mean of their squares. How does $r$ change when
only one number $x_j$ changes? Derive the slope. Then put in the token $(1, 7)$ and its second number.

<details><summary>Answer</summary>

Hold the other numbers still. Then $m$ has the slope $2 x_j / C$. By the [power rule](../derivatives/README.md#rules-for-derivatives), $m^{-1/2}$ has
the slope $-\frac{1}{2} m^{-3/2}$, and that is $-\frac{1}{2} r^3$. Multiply the two: $-r^3 x_j / C$, the formula in
[llama](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm). In numbers: $m = 25$ and $r = 0.2$, so the slope is
$-0.008 \cdot 7 / 2 = -0.028$. The further one number is from 0, the smaller the scale for *all* numbers of the token. So every output depends on
every input.

</details>

**11.** DPO (Direct Preference Optimization) trains a language model with pairs of answers. The good answer has the score $a$, the bad one the score
$b$. (A score says how likely the model finds an answer, on a log scale and compared with an older model.) The loss is $L = -\ln \sigma(a - b)$, where
$\sigma$ is the sigmoid. What are the slopes for $a$ and for $b$? Compare a pair with $a - b = 0$ and a pair with $a - b = 4$.

<details><summary>Answer</summary>

A sigmoid is a [softmax with two classes](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp): $\sigma(a - b) = e^a / (e^a + e^b)$. So
$L$ is softmax with cross-entropy, and the good answer is the right class. "Predicted minus true" is $\sigma(a - b) - 1$ for $a$ and
$1 - \sigma(a - b)$ for $b$. For the first pair that is −0.5 and 0.5, for the second one −0.018 and 0.018. The good answer goes up and the bad one
goes down, equally strongly. A pair that the model already ranks right teaches it almost nothing
([finetuning](https://github.com/aman1117/ml/blob/main/finetuning/README.md#6-the-backward-passes-and-the-gradient-check)).

</details>

**12.** *(Explain it.)* A friend says: "Backpropagation is just the chain rule." What is missing? Answer in three sentences.

<details><summary>One possible answer</summary>

The chain rule says that the effects of all paths must be added up, but there are far too many paths to follow one by one. Backpropagation starts at
the loss and adds up everything that arrives at a number before it goes on, so it uses each connection only once. Because it starts at the single
number at the end, one walk gives the slopes for all inputs and all weights.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Write the backward pass of a two-layer classifier, with shapes.</summary>

N examples, D inputs, M hidden units, K classes. Forwards: $Z = XW + b$, $H = \mathrm{ReLU}(Z)$, $S = HV + c$, $P = \mathrm{softmax}(S)$. Backwards:

- $dS = (P - Y) / N$, with N rows and K columns
- $dV = H^\top dS$ (M rows, K columns), and $dc$ is the column sum of $dS$
- $dH = dS \thinspace V^\top$, with N rows and M columns
- $dZ$ is $dH$ where $Z$ is positive, and 0 elsewhere
- $dW = X^\top dZ$ (D rows, M columns), and $db$ is the column sum of $dZ$

Every gradient has the shape of its value.

</details>

<details><summary>2. Derive the gradient of softmax with cross-entropy.</summary>

$L = -s_r + \ln \sum_k e^{s_k}$ for the right class $r$. The first term gives −1 for the right score. The second gives $e^{s_j}$ divided by the sum,
which is $p_j$, for every score. Together $p - y$. For an average over N examples, divide by N.

</details>

<details><summary>3. Why does deep learning use reverse mode? When is forward mode better?</summary>

Reverse mode carries one row per *output* through the network, forward mode one column per *input*. A loss is one output, and there are millions of
weights, so one walk back gives all slopes for the price of about two more forward runs. Forward mode is better with few inputs and many outputs. It
also needs no memory for old values.

</details>

<details><summary>4. Why is the gradient of the recurrent matrix of an RNN a sum over the time steps?</summary>

The same matrix is used at every step. Each use is a separate path to the loss, and the effects of all paths are added. It is the same reason why the
gradient of a bias is a sum over the batch, and that of a filter a sum over positions.

</details>

<details><summary>5. Write the backward pass of LayerNorm. Why does it have two extra terms?</summary>

$dx = (d - \mathrm{mean}(d) - \hat{x} \cdot \mathrm{mean}(d \odot \hat{x})) / \sigma$. LayerNorm undoes any common shift and any common stretch of the
numbers. Changes in these two directions cannot change the loss, so the gradient has no part along them, and the two terms remove exactly these parts.

</details>

<details><summary>6. What do residual connections do to the gradient? Do they solve everything?</summary>

A layer $h + F(h)$ passes the gradient on unchanged and adds the share of the branch. So there is always one path without any factor, and the gradient
cannot vanish just because the branches have small slopes. It can still grow. So the branches start small, and normalisation keeps the values in
range.

</details>

<details><summary>7. How does gradient clipping work? Does it help against vanishing gradients?</summary>

Compute the length of the gradient of all weights together. If it is above the limit, multiply everything by limit / length: the direction stays, only
the step gets shorter. It stops a rare huge step from wrecking the weights. It does nothing against vanishing gradients, because it never makes a
gradient longer.

</details>

<details><summary>8. How do you test a backward pass that you wrote by hand?</summary>

Compare it with central differences, in double, with a step near $10^{-5}$, on small random inputs. Look at the relative error: about $10^{-7}$ or
less is right, above 0.01 is a bug. Multiply the outputs by random numbers before summing them, and stay away from the kinks of ReLU and from ties in
max pooling. For a large model, test one random direction with two runs.

</details>

## Resources

- [3Blue1Brown: Backpropagation calculus](https://www.3blue1brown.com/lessons/backpropagation-calculus): the chain rule through a small network, as
  text and video.
- [CS231n: Backpropagation, Intuitions](https://cs231n.github.io/optimization-2/): gradients that flow backwards through small circuits of numbers.
- [CS231n: Gradient checks](https://cs231n.github.io/neural-networks-3/#gradcheck): the practical details of a check, and what can go wrong.
- [Vector, Matrix, and Tensor Derivatives](https://cs231n.stanford.edu/vecDerivs.pdf) (Erik Learned-Miller): seven pages about one habit, writing down
  one single entry before anything else.
- [The Matrix Calculus You Need For Deep Learning](https://explained.ai/matrix-calculus/) (Parr and Howard): the same subject with all intermediate
  steps.
- Next in this repo: [Optimization](../optimization/README.md).
