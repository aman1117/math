# Inside a matrix: eigenvectors, SVD, least squares

Send many arrows through a matrix. Almost all of them come out turned and stretched. But in a few special directions the matrix does something much simpler: it only
stretches. If you know these directions and their stretch factors, you know what the matrix does after one step, after a hundred steps, and which part of it you can throw away.

Many questions in both repos are about exactly this. Why does the memory of an RNN fade? How does a search engine rank billions of pages? What does "low-rank" mean in LoRA? How do you draw 128
numbers on flat paper? And which line do you draw through the traffic of the last months?

**After this module** you can find the special directions of a small matrix by hand, and say whether a step that is repeated many times fades or explodes. You can explain PCA, low-rank updates
and PageRank with one picture each. And you can fit a trend line and prove that no other line fits better.

**Before you start:** you need matrices ([A matrix is a function](../matrices/README.md#a-matrix-is-a-function), [Matrix multiplication](../matrices/README.md#matrix-multiplication))
and two ideas about arrows ([The dot product](../vectors/README.md#the-dot-product), [Projection](../vectors/README.md#projection)). Quick test: the matrix with the rows $(2, 2)$
and $(1, 3)$ turns the column $(3, 0)$ into $(6, 3)$, and $(1, -2)$ stands at a right angle to $(2, 1)$. If you see why, you are ready.

**Columns.** In this module every vector is a column, and the matrix stands on its left: $Mv$. The `rnn` folder and most books do the same. To save space, the text writes a column lying
down, such as $(3, 0)$. The `matrices` module uses rows; [Rows or columns](../matrices/README.md#rows-or-columns) translates between the two.

## In this module

| Lesson | The question it answers |
|---|---|
| [Eigenvectors](#eigenvectors) | Which mix of pages does a crawler find in the long run? |
| [Powers of a matrix and power iteration](#powers-of-a-matrix-and-power-iteration) | The same matrix, 59 times in a row: does a memory explode or fade? |
| [Symmetric matrices and quadratic bowls](#symmetric-matrices-and-quadratic-bowls) | A text has 128 numbers, but only 2 fit on paper. Which 2? |
| [The singular value decomposition](#the-singular-value-decomposition) | How long can the output of a layer get at most? |
| [The best low-rank approximation](#the-best-low-rank-approximation) | How close can two thin tables come to a large weight update? |
| [Least squares](#least-squares) | When do we need new machines, if the points don't lie on a line? |

| File | What it shows |
|---|---|
| `stretch_visual.cpp` | **Step by step in your terminal:** a crawler, a turning arrow, a fading memory, PageRank, a circle that becomes an ellipse. Press Enter for each step. |
| `update_rank.cpp` | LoRA in small: which rank does a full fine-tune have, and which rank does the task need? Change the task, the noise and the data. |
| `trend.cpp` | Fits a line to your own numbers, shows every miss, and says when the line reaches your limit. |
| `by_hand.hpp`, `fine_tune.hpp` | The recipes of the lessons as short functions, and the small fine-tuning experiment. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module eigen_svd`). |
| `eigen_svd_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the lessons build on each other, so take them from top to bottom, one per day. Run `./run eigen_svd/stretch_visual` after the second lesson and again after the last one.
Before the fifth lesson, make a guess: a task needs a change of rank 4, and a full fine-tune learns it from 200 noisy examples. Which rank does its update have? Then run `./run eigen_svd/update_rank`.

**The whole module in one table:**

| You have | You want to know | Look at |
|---|---|---|
| one matrix, used again and again | Does it fade or explode? Which direction wins? | [eigenvalues](#eigenvectors) and their [powers](#powers-of-a-matrix-and-power-iteration) |
| a symmetric matrix: the spread of data, the curvature of a loss | What are the main directions? | [its eigenvectors](#symmetric-matrices-and-quadratic-bowls): they are at right angles |
| any matrix, used once | How strong is it at most? How many directions does it use? | [singular values](#the-singular-value-decomposition) |
| a large table | Which small table comes closest? | [the largest singular values](#the-best-low-rank-approximation) |
| more measurements than unknowns | Which answer misses the least? | [least squares](#least-squares) |

---

## Eigenvectors

**The question.** A web crawler starts on 3 list pages and follows all links, level by level. Every list page leads to 2 new list pages and 1 new article. Every article leads to 2 new list
pages and 3 new articles. What share of the new pages are articles after many levels? And how many times as large is each level as the one before? Guess both numbers.

**Small example.** Write one level as a column, (list pages, articles), and see it as an arrow in the plane. The step to the next level is a matrix $M$. Its first column is what one list page brings, its second column is what
one article brings:

```math
M = \begin{bmatrix} 2 & 2 \\ 1 & 3 \end{bmatrix} \qquad\qquad M \begin{bmatrix} 3 \\ 0 \end{bmatrix} = \begin{bmatrix} 6 \\ 3 \end{bmatrix} \qquad\qquad M \begin{bmatrix} 6 \\ 3 \end{bmatrix} = \begin{bmatrix} 18 \\ 15 \end{bmatrix}
```

| Level | 0 | 1 | 2 | 3 | 4 |
|---|---|---|---|---|---|
| List pages | 3 | 6 | 18 | 66 | 258 |
| Articles | 0 | 3 | 15 | 63 | 255 |
| Share of articles | 0% | 33% | 45% | 49% | 49.7% |
| Times as large as the level before | | 3 | 3.7 | 3.9 | 3.98 |

The share goes to one half, and the growth goes to 4. Why these two numbers? Look for a mix that the step does not change:

- One list page and one article: $M$ times $(1, 1)$ is $(2 + 2, 1 + 3) = (4, 4)$. The mix is the same as before. Only the amount is different: 4 times.
- There is a second arrow of this kind: $M$ times $(2, -1)$ is $(4 - 2, 2 - 3) = (2, -1)$. It does not change at all, so its factor is 1. (No level has −1 articles. But as a *part* of a level it is useful.)

The start is the sum of the two: $(3, 0) = (1, 1) + (2, -1)$. On every level the first part is multiplied by 4 and the second part by 1. So level $n$ is $4^n \cdot (1, 1) + (2, -1)$, that is
$4^n + 2$ list pages and $4^n - 1$ articles. Level 10 has 1,048,578 and 1,048,575. Nobody had to multiply ten matrices.

![The start and the next two levels, each split into a blue and an orange part](images/split.svg)

**What to look at:** the blue part becomes 4 times as long on every level. The orange part stays as it is. So their sum, the black arrow, turns towards the blue direction.

![Four arrows before and after the matrix, and the turn for every direction](images/directions.svg)

**What to look at:** left, the matrix turns the grey arrows, but not the blue and the orange one. Right, the same question for *every* direction: how far is it turned? The curve is 0 in two
places. So there are two special directions, and no others.

**In symbols.** An arrow $v$ that is not zero, and that the matrix only stretches, is an **eigenvector** of the matrix. The stretch factor $\lambda$ ("lambda") is its **eigenvalue**:

```math
M v = \lambda v
```

"M times v is lambda times v." (*Eigen* is German for "own": these are the matrix's own directions.) Here $\lambda_1 = 4$ belongs to $v_1 = (1, 1)$, and $\lambda_2 = 1$ to
$v_2 = (2, -1)$. Twice an eigenvector is an eigenvector, too, so only its direction counts. A factor between 0 and 1 makes the arrow shorter, 0 makes it vanish, and a negative factor turns it around.

For a $2 \times 2$ matrix you find them with one quadratic equation:

```math
\begin{bmatrix} a & b \\ c & d \end{bmatrix} \qquad \lambda^2 - (a + d)\,\lambda + (ad - bc) = 0 \qquad\qquad v = \begin{bmatrix} b \\ \lambda - a \end{bmatrix}
```

For $M$ this is $\lambda^2 - 5 \lambda + 4 = 0$, so $\lambda = \frac{5 \pm \sqrt{25 - 16}}{2}$: 4 or 1. The directions are $(2, 4 - 2)$ and $(2, 1 - 2)$. (If this recipe gives $(0, 0)$, take
$(\lambda - d, c)$ instead. If that is $(0, 0)$, too, the matrix stretches every arrow in the same way.) A quick check: the two eigenvalues add up to $a + d$, which is called the **trace**. Their product is the determinant $ad - bc$.
Here $4 + 1 = 2 + 3$ and $4 \cdot 1 = 2 \cdot 3 - 2 \cdot 1$. (Multiply out $(\lambda - \lambda_1)(\lambda - \lambda_2) = 0$ and compare it with the equation, and you see why.)

**Why it is true.**

1. *Where the equation comes from.* Write $M v = \lambda v$ as $(M - \lambda I) v = 0$. Here $I$ is the matrix that changes nothing. So the matrix $M - \lambda I$ sends an arrow that is not zero to zero. Nobody can undo that, so its
   [determinant](../matrices/README.md#linear-equations-and-inverses) must be 0: $(a - \lambda)(d - \lambda) - bc = 0$. Multiply out, and you have the equation. It has at most two solutions.
2. *Where the direction comes from.* With $v = (s, t)$ the first row of $(M - \lambda I) v = 0$ says $(a - \lambda) s + b t = 0$, and $s = b$, $t = \lambda - a$ solves it. All other solutions are multiples of this one. The second
   row says nothing new, because the determinant is 0. So each eigenvalue has one direction, and a $2 \times 2$ matrix has at most two. (The only exception is $\lambda I$, which stretches every arrow in the same way.)
3. *Two eigenvalues, two directions.* One direction cannot be multiplied by 4 and by 1 at the same time. So different eigenvalues have different directions, and two different directions
   [reach every arrow](../matrices/README.md#independence-and-rank) of the plane. Every start $x$ can be split: $x = c_1 v_1 + c_2 v_2$.
4. *Each part goes its own way.* A matrix [respects adding and scaling](../matrices/README.md#a-matrix-is-a-function):

   $$M (c_1 v_1 + c_2 v_2) = c_1 M v_1 + c_2 M v_2 = \lambda_1 c_1 v_1 + \lambda_2 c_2 v_2$$

   Every further step multiplies the two parts by $\lambda_1$ and $\lambda_2$ once more. After $n$ steps the factors are $\lambda_1^n$ and $\lambda_2^n$.

So **in its own directions, a matrix is nothing but a list of numbers.** Books write the three moves "split, stretch, put together" as a product, $M = E D E^{-1}$. The columns of $E$ are the
eigenvectors, $D$ has the eigenvalues on its diagonal, and you read from right to left. This is called **diagonalising** the matrix. A square matrix with $n$ rows works
in the same way if it has $n$ independent directions. ($n$ different eigenvalues are enough for that. We don't prove it here.)

**Careful.** *"Every matrix has directions that it only stretches."* A quarter turn has none, because it turns every arrow. Its equation is $\lambda^2 + 1 = 0$, and no ordinary number solves
it. [Complex numbers](../geometry/README.md#rotations-and-complex-numbers) do: $\lambda = \pm i$. You need only one fact about them here. For $\lambda = p \pm q i$ the size
$\lvert \lambda \rvert = \sqrt{p^2 + q^2}$ is the average stretch per step, and the rest is turning. Other matrices have too few directions: the one with the rows $(1, 1)$ and $(0, 1)$ keeps only
the direction $(1, 0)$. Try them: `./run eigen_svd/stretch_visual --matrix 0 -1 1 0`.

**Your turn.** Two data centres share 900 sessions. Every minute 20% of the sessions in A move to B, and 10% of the sessions in B move to A. (a) Write this step as a matrix. (b) Which split
stays the same from minute to minute? (c) What does the second eigenvalue tell you?

<details><summary>Answer</summary>

(a) The first column says what happens to a session in A: 0.8 stay, 0.2 go to B. So the rows are $(0.8, 0.1)$ and $(0.2, 0.9)$.

(b) $\lambda^2 - 1.7 \lambda + 0.7 = 0$ gives 1 and 0.7. For $\lambda = 1$ the direction is $(0.1, 1 - 0.8) = (0.1, 0.2)$: twice as many in B as in A. So 300 and 600.

(c) For 0.7 the direction is $(0.1, -0.1)$: too many in A and too few in B. This part shrinks to 70% every minute. After 10 minutes only $0.7^{10} = 3$ percent of any wrong split is
left. (More about such steps: [Steady states and balance](../stochastic/README.md#steady-states-and-balance).)

</details>

**Where it is used.**
[rnn: the largest eigenvalue sets the growth per step](https://github.com/aman1117/ml/blob/main/rnn/README.md#5-vanishing-and-exploding-gradients) ·
[search: PageRank, the share of time that a random surfer spends on each page](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#161-google-1998-barrels-hit-lists-and-pagerank) ·
[rag: two directions make a map of 319 texts](https://github.com/aman1117/ml/blob/main/rag/README.md#infonce-with-in-batch-negatives)

---

## Powers of a matrix and power iteration

**The question.** An experiment in the `rnn` module multiplies a memory by the same $64 \times 64$ matrix in every time step. In a single step this matrix can make a memory up to 1.77 times as long. It is
used 59 times, and $1.77^{59}$ is more than $10^{14}$. How long can a memory of length 1 be after the 59 steps: huge, about 1, or almost 0?

**Small example.** A matrix with four numbers shows the same effect. Start with the memory $(0, 1)$:

```math
W = \begin{bmatrix} 0.9 & 1 \\ 0 & 0.5 \end{bmatrix}
```

| Step | 0 | 1 | 2 | 3 | 4 | 10 | 59 |
|---|---|---|---|---|---|---|---|
| Memory | (0, 1) | (1, 0.5) | (1.4, 0.25) | (1.51, 0.13) | (1.48, 0.06) | (0.87, 0.00) | (0.005, 0) |
| Length | 1 | 1.12 | 1.42 | 1.52 | 1.49 | 0.87 | 0.005 |

First the memory gets longer. Then it fades, and only 0.005 is left. The large matrix in the `rnn` module ends at 0.005 as well.

The eigenvectors explain both halves of this story. $W$ stretches $(1, 0)$ by 0.9 and $(1, -0.4)$ by 0.5. Split the start:

$$(0, 1) = 2.5 \cdot (1, 0) - 2.5 \cdot (1, -0.4)$$

Both parts are long, but they point almost against each other and cancel. The second part fades fast, by 0.5 per step. So for a moment the first part stands alone, and the memory is longer than at
the start. Then the first part fades, too, by 0.9 per step: $2.5 \cdot 0.9^{59} = 0.005$.

![The path of the memory in the plane, and its length on a log scale](images/long_run.svg)

**What to look at:** left, the start is the sum of the blue and the orange arrow. The black points first move out to the right and then slide back to 0. Right, the red line multiplies the largest
possible stretch 59 times. The real length soon runs parallel to the green line instead: the largest eigenvalue decides.

**In symbols.** The size of the largest eigenvalue is called the **spectral radius** $\rho$ ("rho"):

```math
\rho(W) = \max_i \lvert \lambda_i \rvert \qquad\qquad W^n x \approx \lambda_1^n \, c_1 v_1 \quad \text{for large } n
```

"In the long run, every step multiplies the length by rho." ($W^n x$ is the arrow $x$ after $n$ steps.) Here $\rho = 0.9$.

| $\rho$ | In the long run | You meet it as |
|---|---|---|
| below 1 | every start fades to 0 | a vanishing gradient. Or, as something good, a **stable** system: every disturbance dies out |
| exactly 1 | usually it neither fades nor explodes | shares that only move around, as with the data centres |
| above 1 | almost every start explodes | an exploding gradient, NaN |

**Why it is true.** From the last lesson: $W^n x = \lambda_1^n c_1 v_1 + \lambda_2^n c_2 v_2$. Put the power of the larger eigenvalue in front:

$$W^n x = \lambda_1^n \left( c_1 v_1 + c_2 \left( \frac{\lambda_2}{\lambda_1} \right)^n v_2 \right)$$

The fraction is smaller than 1 in size, so its power goes to 0 ([Exponential decay](../exponents_logs/README.md#exponential-decay-and-half-life)). Inside the brackets only $c_1 v_1$ is left. This
proves two things at once: the *length* is multiplied by $\lvert \lambda_1 \rvert$ per step, and the *direction* becomes $v_1$, unless the start has no such part ($c_1 = 0$). (If $\lambda_1$ is negative, the arrow also
turns around in every step. But it stays on the line of $v_1$.)

With more rows there are more terms, and each of them loses against the first one. Two cases are missing in this proof. If two *different* eigenvalues share the largest size (a complex pair, or 2 and −2), the arrow
does not settle on one direction. But on average its length is still multiplied by $\rho$ per step. And if a matrix has too few directions, extra factors such as $n$ appear in front of $\rho^n$. For $\rho$ below 1 the
product still goes to 0. We don't prove these two cases here.

**Power iteration.** The second fact is a recipe. To find the eigenvector with the largest eigenvalue, start with a random arrow, multiply, bring it back to length 1, and repeat:

```cpp
for (int k = 0; k < steps; ++k) {
    x = matmul(M, x);
    x /= norm(x);  // only the direction counts
}
```

No equation and no determinant, only "matrix times column". For the crawler the wrong part becomes 4 times smaller per step, compared with the right part. After 10 steps it is a millionth.

**PageRank.** Google's first answer to "which web page is important?" was: the one on which a surfer is most often, if the surfer clicks random links for ever
([the same story as a random walk](../stochastic/README.md#steady-states-and-balance)). Take three pages. A links to B and C, B links to C, and C links to A. Each column of $P$ says where the readers of one page go:

```math
P = \begin{bmatrix} 0 & 0 & 1 \\ 0.5 & 0 & 0 \\ 0.5 & 1 & 0 \end{bmatrix} \qquad\qquad P \begin{bmatrix} 0.4 \\ 0.2 \\ 0.4 \end{bmatrix} = \begin{bmatrix} 0.4 \\ 0.2 \\ 0.4 \end{bmatrix} \qquad\qquad x_{t+1} = d\,P x_t + \frac{1 - d}{n}
```

The shares $(0.4, 0.2, 0.4)$ do not change with a click: they are an eigenvector with the eigenvalue 1. The real web has corners without a way out. So in the last formula the surfer follows a link only with
the probability $d = 0.85$ and jumps to a random one of the $n$ pages otherwise. That adds $(1 - d) / n$ to every share. Then the shares settle at 0.388, 0.215 and 0.397.

![Three pages with links, and their shares after each click](images/pagerank.svg)

**What to look at:** left, the area of a circle is the rank of the page. C gets clicks from two pages and wins, but A is close behind, because it gets *all* the readers of C. Right, the shares jump
at first and then settle.

How can this work for billions of pages? Multiply again and again. One step needs one multiplication per link, because all other cells of $P$ are 0. And few steps are enough. Call the final
shares $x^\ast$ ("x star"). A step does not change them. Subtract them from the step above, and the jumps disappear, because they are the same for both:

$$x_{t+1} - x^\ast = d \cdot P (x_t - x^\ast)$$

Every column of $P$ adds up to 1, so $P$ only passes the errors from page to page. Their total (the sum of their sizes) never grows. Then $d$ makes it smaller, by at least 15% per step. (The change from one step to
the next shrinks in the same way. So the shares do come to rest, and final shares exist.) After 50 steps at most
$0.85^{50} = 0.0003$ of the error is left, for 3 pages and for 3 billion. The authors of PageRank needed about 52 steps for 322 million links ([section 4 of their paper](https://www.cis.upenn.edu/~mkearns/teaching/NetworkedLife/pagerank.pdf)). (A page
without links is usually treated as if it linked to every page.)

**Time that does not come in steps.** The language models of the Mamba family let a memory fade for a time $\Delta$ ("delta") that depends on the input. One cell keeps $e^{-a \Delta}$ of its value. For many cells
together, the numbers $-a$ stand in a matrix $A$, and the factor is the **matrix exponential**:

```math
e^{A \Delta} = I + A \Delta + \frac{(A \Delta)^2}{2} + \frac{(A \Delta)^3}{6} + \dots \qquad\qquad e^{A \Delta} v = e^{\lambda \Delta} v \quad \text{if } A v = \lambda v
```

Eigenvectors make it easy again: on $v$ every $A$ is just the number $\lambda$, and the sum is the ordinary $e^{\lambda \Delta}$ ([Taylor](../derivatives/README.md#small-changes-linear-approximation)). In Mamba $A$ is diagonal, so every cell is a special direction of its own. With
$\lambda = -0.1$ and $\Delta = 2$ a cell keeps $e^{-0.2} = 82$ percent. The memory fades if every $\lambda$ is negative.

**Careful.** Two wrong ideas, one in each direction:

- *"One step can stretch by 1.4, so 59 steps can stretch by 1.4 to the power 59."* That is only an upper limit. The best direction for the first step is usually not the best one for the second.
- *"The eigenvalues are below 1, so nothing ever grows."* The memory grew by half before it faded. What one step can do at most is a different number:
  a [singular value](#the-singular-value-decomposition).

**Your turn.** (a) Which of these two matrices fades in the long run? (b) With $\rho = 0.95$, after how many steps is 1% of a memory left?

```math
\begin{bmatrix} 0.5 & 3 \\ 0 & 0.8 \end{bmatrix} \qquad\qquad \begin{bmatrix} 0.9 & 0.3 \\ 0.3 & 0.9 \end{bmatrix}
```

<details><summary>Answer</summary>

(a) The first one, although it contains a 3. With a 0 below the diagonal the equation is $(0.5 - \lambda)(0.8 - \lambda) = 0$, so the eigenvalues are 0.5 and 0.8. The second one turns $(1, 1)$ into
$(1.2, 1.2)$. So $\rho = 1.2$ and it explodes, although every number in it is below 1. The numbers in a matrix can mislead you about the long run, the eigenvalues can't.

(b) $0.95^n = 0.01$, so $n = \ln 0.01 / \ln 0.95 \approx 90$ steps.

</details>

**Where it is used.**
[rnn: one step against the long run, measured](https://github.com/aman1117/ml/blob/main/rnn/README.md#5-vanishing-and-exploding-gradients) ·
[lstm: Mamba's memory](https://github.com/aman1117/ml/blob/main/lstm/README.md#11-from-lstms-to-llms-why-this-matters-for-an-ai-engineer) ·
[papers: PageRank by power iteration](https://github.com/aman1117/system-design/blob/main/papers/README.md#search-and-geo) ·
[search: how Google used it in 1998](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#161-google-1998-barrels-hit-lists-and-pagerank)

---

## Symmetric matrices and quadratic bowls

**The question.** The `rag` module describes each of 319 texts by 128 numbers. Then it draws every text as one point on flat paper, so only 2 numbers per text can stay. Which two would
you keep: the first two of the 128?

**Small example.** Four texts have two numbers each, and only *one* number per text may stay. The mean is already subtracted:

| Text | 1 | 2 | 3 | 4 | Average square |
|---|---|---|---|---|---|
| first number $x$ | −3 | −1 | 1 | 3 | $20 / 4 = 5$ |
| second number $y$ | −2 | 0 | 2 | 0 | $8 / 4 = 2$ |
| the mix $2x + y$ | −8 | −2 | 4 | 6 | $120 / 4 = 30$ |
| the mix $x - 2y$ | 1 | −1 | −3 | 3 | $20 / 4 = 5$ |

The texts should stay as far apart as possible. So the average square, the [variance](../expectation/README.md#variance), should be large. For the mixes we must be fair: $2x + y$ is the dot
product with the arrow $(2, 1)$, and the squared length of this arrow is 5. For an arrow of length 1, divide by 5: $30 / 5 = 6$ and $5 / 5 = 1$.

So the best single number is not $x$ (spread 5) and not $y$ (spread 2). It is the mix $2x + y$, with a spread of **6**. All the spread together is $5 + 2 = 7$, and also $6 + 1 = 7$. One number keeps
$6 / 7 = 86$ percent.

Where does the direction $(2, 1)$ come from? The [covariance](../expectation/README.md#covariance-and-correlation) of $x$ and $y$ is $(6 + 0 + 2 + 0) / 4 = 2$. Put it into a table with the two variances:

```math
S = \begin{bmatrix} 5 & 2 \\ 2 & 2 \end{bmatrix} \qquad\qquad S \begin{bmatrix} 2 \\ 1 \end{bmatrix} = \begin{bmatrix} 12 \\ 6 \end{bmatrix} = 6 \begin{bmatrix} 2 \\ 1 \end{bmatrix} \qquad\qquad S \begin{bmatrix} 1 \\ -2 \end{bmatrix} = \begin{bmatrix} 1 \\ -2 \end{bmatrix}
```

The best and the worst direction are the eigenvectors of $S$, and the spreads 6 and 1 are its eigenvalues.

![Four points with their shadows on the main direction, and the spread for every direction](images/main_axes.svg)

**What to look at:** left, the blue shadows are farther apart than on any other line. Right, the spread for every direction. The top and the bottom of the curve are exactly 90° apart, and this
is no accident.

**In symbols.** A matrix is **symmetric** if it equals its transpose: $S_{ij} = S_{ji}$. For an arrow $u$ of length 1:

```math
\text{spread along } u = u^\top S u = 5 u_1^2 + 2 \cdot 2\,u_1 u_2 + 2 u_2^2
```

"u transposed, times S, times u" is a single number. (An expression that contains only squares and products of two unknowns is a **quadratic form**.) If the points are the rows of a table $X$ with
mean 0, then $S = X^\top X / N$.

**Principal component analysis** (PCA) is the recipe for many numbers: subtract the mean, build $S$, and take the eigenvectors with the largest eigenvalues as new axes. So the `rag` module does not keep two of
the 128 numbers. It keeps two mixes of all of them. The share of the spread that stays is the sum of their eigenvalues divided by the sum of all. There it is only 17%.

**Why it is true.**

1. *The formula.* The shadow of a point $p$ on $u$ is $p \cdot u$. Its square is $(u^\top p)(p^\top u) = u^\top (p p^\top) u$. Now average over all points. The two $u$ are the same for every point, and what is
   averaged in the middle, $p p^\top$, gives $S$.
2. *The best direction is an eigenvector.* Let $u$ be a direction with the largest spread. (There is one: the directions form a closed circle, or a sphere, and the spread has no jumps.) Turn $u$ a little towards an
   arrow $z$ that stands at a right angle to it, from $u$ to $u + t z$. Multiply out: $(u + t z) \cdot S (u + t z) = u \cdot S u + 2t (z \cdot S u) + t^2 (z \cdot S z)$. (The two mixed terms are equal, because $S$ is symmetric.) The length of the arrow also changes only by a term with $t^2$. So at the
   start the spread changes at the rate $2 (z \cdot S u)$. But at the top of a curve [the slope is 0](../derivatives/README.md#curvature-minima-and-convexity). So $z \cdot S u = 0$, for every $z$ at a right angle to $u$. This means that $Su$ has no part across $u$. It lies on the line of $u$: $S u = \lambda u$. And
   the spread is $u \cdot S u = \lambda$, the eigenvalue itself.
3. *The next one stands at a right angle.* Take any $z$ at a right angle to $u$. A matrix can [move to the other side of a dot product](../matrices/README.md#transpose-reshape-and-broadcasting) if you flip it, and flipping does not change $S$.
   So $(S z) \cdot u = z \cdot (S u) = \lambda (z \cdot u) = 0$. The directions at a right angle to $u$ stay among themselves. Look for the best one *there*. By step 2 it is an eigenvector again, and so on. (No other two directions keep more *together*, either: that is
   the budget in step 4 of the [low-rank lesson](#the-best-low-rank-approximation).)

So a symmetric matrix with $n$ rows always has $n$ eigenvectors at right angles to each other, and all its eigenvalues are ordinary numbers. This is the **spectral theorem**.

**The same matrix as a bowl.** Close to its lowest point, a loss with two weights usually looks like a bowl: $L(w) = \frac{1}{2} w^\top S w$, plus a constant, if you measure the weights $w$ from the lowest point. The numbers in
$S$ are now second derivatives: $S_{ij}$ says how much the slope for weight $i$ changes when weight $j$ grows by 1. This table is called the **Hessian**. The number $u^\top S u$ is the [curvature](../derivatives/README.md#curvature-minima-and-convexity) in the direction $u$. So our $S$ is also a bowl. It is steepest along
$(2, 1)$, with curvature 6, and flattest along $(1, -2)$, with curvature 1.

![A bowl with its two main axes and a zigzag path, and a saddle](images/bowl.svg)

**What to look at:** left, the path jumps from side to side in the steep direction and moves slowly in the flat one. Right, the matrix has one negative eigenvalue. The middle is not the lowest point: the
height goes up in one direction and down in the other. This is a **saddle**.

The gradient of the bowl is $S w$. (Check its first number: the slope of $\frac{1}{2} (5 w_1^2 + 4 w_1 w_2 + 2 w_2^2)$ for $w_1$ is $5 w_1 + 2 w_2$, row 1 of $S$ times $w$.) A training step with the step size $\eta$ ("eta") goes
from $w$ to $w - \eta S w$. In the picture both weights change in every step. But along an eigenvector the step is one
multiplication, by $1 - \eta \lambda$. For $\eta = 0.3$ the factors are $1 - 0.3 \cdot 6 = -0.8$ (it changes sides in every step) and $1 - 0.3 \cdot 1 = 0.7$. Above $\eta = 2 / 6$ the first factor is below $-1$, and training
explodes. So the rule from [Gradient descent and the step size](../optimization/README.md#gradient-descent-and-the-step-size) holds for every bowl, also for a tilted one: the steepest direction limits the step size, the flattest one
decides how long you wait. Their ratio, here 6, is the **condition number**. If all eigenvalues are positive, the matrix is called **positive definite**, and there is only one lowest point.

**Careful.** *"PCA finds the most important numbers."* It finds the largest spread, and spread depends on the unit. Write a latency in ms and not in s, and its variance becomes a million times as large. Then the first
direction is usually just "latency". If the columns have different units, [standardise](../expectation/README.md#standardising) them first. And a map that keeps 17% is a shadow: two texts that touch each other
on paper can be far apart in truth.

**Your turn.** (a) The spread of some points has the matrix with the rows $(5, 4)$ and $(4, 5)$. What are the main directions, and how much does the first one keep? (b) $x^2$ and $y^2$ both bend upward. Is
$f(x, y) = x^2 + 4xy + y^2$ a bowl?

<details><summary>Answer</summary>

(a) $(1, 1)$ becomes $(9, 9)$, and $(1, -1)$ becomes $(1, -1)$. So the eigenvalues are 9 and 1, and the first direction keeps $9 / 10 = 90$ percent.

(b) No. Try $(1, -1)$: $1 - 4 + 1 = -2$. That is below $f(0, 0) = 0$. The matrix has the rows $(1, 2)$ and $(2, 1)$, because $4xy = 2xy + 2yx$. Its eigenvalues are 3 and −1: a saddle. Looking only along the two axes is not enough.

</details>

**Where it is used.**
[rag: a map of 319 texts, and how honest it is](https://github.com/aman1117/ml/blob/main/rag/README.md#infonce-with-in-batch-negatives) ·
[mlp: the steepest direction limits the learning rate](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) ·
[serving: GPTQ rounds weights with the help of the Hessian](https://github.com/aman1117/ml/blob/main/serving/README.md#6-quantization)

---

## The singular value decomposition

**The question.** A layer computes $y = A x$. The input has the length 1. How long can the output get at most, and for which input? Eigenvalues don't answer this. They speak only about
arrows that keep their direction, and the longest output may point somewhere else. A layer with 3 inputs and 2 outputs has no eigenvalues at all.

**Small example.** Take a matrix with four numbers and send *all* arrows of length 1 through it:

```math
A = \begin{bmatrix} 1.2 & 0.4 \\ 1.1 & 1.2 \end{bmatrix}
```

The tips of these arrows form a circle. The results form an ellipse. Two arrows are enough to know it:

- $A$ times $(0.8, 0.6)$ is $(0.96 + 0.24, 0.88 + 0.72) = (1.2, 1.6)$. Its length is $\sqrt{1.44 + 2.56} = 2$. This is the long half axis.
- $A$ times $(-0.6, 0.8)$ is $(-0.72 + 0.32, -0.66 + 0.96) = (-0.4, 0.3)$. Its length is $\sqrt{0.16 + 0.09} = 0.5$. This is the short half axis.

So no output is longer than 2. Now look at the angles. The two inputs stand at a right angle: $0.8 \cdot (-0.6) + 0.6 \cdot 0.8 = 0$. The two outputs do, too: $1.2 \cdot (-0.4) + 1.6 \cdot 0.3 = 0$. The matrix takes a cross of two
arrows and gives back a cross of two arrows, turned and stretched.

![A circle that is turned, stretched and turned again](images/circle.svg)

**What to look at:** follow the blue and the orange arrow from left to right. First both are turned onto the axes, then the picture is stretched along the axes, then it is turned to its final place. The last picture
is what $A$ does in one step.

**In symbols.** The input directions are called $v_i$, the output directions $u_i$, all of length 1. The stretch factors $\sigma_i$ ("sigma") are the **singular values**, the largest first:

```math
A v_i = \sigma_i u_i \qquad\qquad A = U \Sigma V^\top = \begin{bmatrix} 0.6 & -0.8 \\ 0.8 & 0.6 \end{bmatrix} \begin{bmatrix} 2 & 0 \\ 0 & 0.5 \end{bmatrix} \begin{bmatrix} 0.8 & 0.6 \\ -0.6 & 0.8 \end{bmatrix}
```

"Input direction i goes to output direction i, sigma i times as long." The columns of $U$ are the $u_i$, the rows of $V^\top$ are the $v_i$, and $\Sigma$ ("capital sigma", here a matrix, not a sum) has the singular values on its diagonal.
Read the product from right to left: **turn, stretch, turn**. This is the **singular value decomposition**, SVD. (A turn may include a mirror.) Every matrix of every shape has one. The number of singular values that
are not 0 is the [rank](../matrices/README.md#independence-and-rank). (In measured data almost none is exactly 0. Then people count the *large* ones, as in the [next lesson](#the-best-low-rank-approximation).)

The singular values give you two sizes ("norms") of a matrix:

| Name | Formula | For $A$ | It answers |
|---|---|---|---|
| **spectral norm** | $\lVert A \rVert_2 = \sigma_1$, the largest $\lVert A x \rVert$ for $\lVert x \rVert = 1$ | 2 | How strong is it at most? |
| **Frobenius norm** | $\lVert A \rVert_F = \sqrt{\sum_{i,j} A_{ij}^2} = \sqrt{\sigma_1^2 + \sigma_2^2 + \dots}$ | $\sqrt{4.25} = 2.06$ | How large are all its numbers together? |

Check the second one: $1.44 + 0.16 + 1.21 + 1.44 = 4.25$, and $2^2 + 0.5^2 = 4.25$.

**Why it is true.** Where do the right angles come from?

1. *Look at squared lengths.* $\lVert A x \rVert^2 = (A x) \cdot (A x) = x \cdot (A^\top A x)$. The matrix $A^\top A$ is symmetric for every $A$ of any shape: flip the product, and you get $A^\top A$ again. So the [last lesson](#symmetric-matrices-and-quadratic-bowls) gives us eigenvectors $v_1, v_2, \dots$ of
   $A^\top A$ at right angles. For a $v$ of length 1 the eigenvalue is $v \cdot (A^\top A v) = \lVert A v \rVert^2$, a squared length. So it is never negative, and we call it
   $\sigma^2$.
2. *The outputs stand at right angles, too.* $(A v_1) \cdot (A v_2) = v_1 \cdot (A^\top A v_2) = \sigma_2^2 (v_1 \cdot v_2) = 0$. The length of $A v_i$ is $\sigma_i$, so $A v_i = \sigma_i u_i$ with an arrow $u_i$ of length 1. (If
   $\sigma_i = 0$, any missing direction will do for $u_i$.)
3. *Every other input is a mix.* $x = c_1 v_1 + c_2 v_2$ with the shadows $c_i = v_i \cdot x$. So $A x = \sigma_1 c_1 u_1 + \sigma_2 c_2 u_2$. In words: measure the shadows (that is $V^\top x$), stretch each one ($\Sigma$), build the output from the $u_i$ ($U$). This is
   the product $U \Sigma V^\top x$. The outputs are mixes of the $u_i$ with $\sigma_i > 0$ and of nothing else, so the number of these is the rank.
4. *Nothing is stretched more than the first direction.* For length 1 we have $c_1^2 + c_2^2 = 1$ by Pythagoras. So $\lVert A x \rVert^2 = \sigma_1^2 c_1^2 + \sigma_2^2 c_2^2 \le \sigma_1^2 (c_1^2 + c_2^2) = \sigma_1^2$. More rows and columns only
   add more terms of the same kind.

With our numbers: $A^\top A$ has the rows $(2.65, 1.8)$ and $(1.8, 1.6)$. Times $(0.8, 0.6)$ it gives $(3.2, 2.4)$, which is 4 times as long. So $\sigma_1 = \sqrt{4} = 2$. The sum of all squared entries does not change when you turn
the columns or the rows, because a turn keeps every length. So it is the same for $A$ and for $\Sigma$.

**Two matrices in a row.** The stretch of a product is at most the product of the stretches:

```math
\lVert A B \rVert_2 \le \lVert A \rVert_2 \, \lVert B \rVert_2
```

(A norm with this property is called **submultiplicative**.) The reason: $B$ makes $x$ at most $\lVert B \rVert_2$ times as long, and then $A$ makes the result at most $\lVert A \rVert_2$ times as long. This explains
[vanishing gradients](../backprop/README.md#vanishing-and-exploding-gradients). If every matrix in a long product stretches by at most $q$, and $q$ is below 1, then $n$ of them stretch by at most $q^n$, and the product *must* fade. If they can stretch by more than 1, it *can* explode, but it need not: see the
[memory](#powers-of-a-matrix-and-power-iteration) that faded.

**Eigenvalue or singular value?**

| | Eigenvalues | Singular values |
|---|---|---|
| They answer | which arrows keep their direction, and by what factor? | which arrows grow most, in whatever direction? |
| They exist for | square matrices. They can be negative or complex | every matrix. They are never negative |
| They tell you about | many steps | one step |
| For $W$ from the lesson on powers | 0.9 and 0.5 | 1.40 and 0.32 |

For a symmetric matrix they are the same numbers, except for minus signs.

**Careful.** *"The norm of a matrix is always the same thing."* The `rnn` module measures a table of slopes by its largest stretch (spectral). The `attention` and `finetuning` modules mean the root of the sum of all squares
(Frobenius), and gradient clipping does the same with all gradients together. The spectral norm is never the larger one, because $\sigma_1^2 \le \sigma_1^2 + \sigma_2^2 + \dots$ If a text says "at most", it means the
spectral norm. If it says "squares", it means Frobenius.

**PCA with one SVD.** Let the points be the rows of a table $X$, with mean 0. The $v_i$ of $X$ are the eigenvectors of $X^\top X$. That is $N$ times the matrix $S$ of the [last lesson](#symmetric-matrices-and-quadratic-bowls), so
the $v_i$ are the main directions, and the spread along $v_i$ is $\sigma_i^2 / N$. For the four texts $\sigma_1^2 = 24$ and $\sigma_2^2 = 4$, and divided by 4 texts these are the spreads 6 and 1. So a program needs one SVD of $X$ and never builds $S$.

**How a program finds them.** `svd()` in `common/linalg.hpp` gives all of them. If you need only the largest one, use [power iteration](#powers-of-a-matrix-and-power-iteration) with $A^\top A$: multiply by $A$, then by $A^\top$, and repeat.

**Your turn.** (a) What are the singular values and the eigenvalues of the matrix with the rows $(0, 2)$ and $(3, 0)$? (b) One neuron without a bias is a matrix with a single row, for example $(3, 4)$. How large can its output get for an input
of length 1?

<details><summary>Answer</summary>

(a) $(1, 0)$ becomes $(0, 3)$, and $(0, 1)$ becomes $(2, 0)$. Right angles before and after, so the singular values are the lengths 3 and 2. The eigenvalues solve $\lambda^2 = 6$: they are $\pm 2.45$. In one step the matrix can
stretch by 3. In the long run it stretches by 2.45 per step, because the two factors take turns: $\sqrt{3 \cdot 2} = 2.45$.

(b) The output is the dot product of the weights and the input. It is largest if the input points along the weights, $x = (0.6, 0.8)$, and then it is 5, the length of the weights. This is the only singular value.

</details>

**Where it is used.**
[rnn: how much one matrix can stretch a gradient](https://github.com/aman1117/ml/blob/main/rnn/README.md#5-vanishing-and-exploding-gradients) ·
[finetuning: the singular values of a real update](https://github.com/aman1117/ml/blob/main/finetuning/README.md#is-a-full-fine-tunes-update-really-low-rank) ·
[attention: the size of a table of slopes](https://github.com/aman1117/ml/blob/main/attention/README.md#5-why-divide-by-d_k) ·
[rag: PCA with one SVD](https://github.com/aman1117/ml/blob/main/rag/README.md#infonce-with-in-batch-negatives)

---

## The best low-rank approximation

**The question.** A full fine-tune in the `finetuning` module changed a matrix with $128 \times 384 = 49{,}152$ numbers. Two thin tables with rank 8, as in LoRA, hold only $8 \cdot (128 + 384) = 4{,}096$. Suppose you must squeeze the finished change into rank 8.
Which matrix of rank 8 is closest to it, and how much gets lost?

**Small example.** Squeeze the matrix of the last lesson into rank 1. The SVD has already cut it into two tables, one for each direction. Each table is a factor times an
[outer product](../matrices/README.md#outer-products-and-low-rank-matrices):

```math
\begin{bmatrix} 1.2 & 0.4 \\ 1.1 & 1.2 \end{bmatrix} = \underbrace{2 \begin{bmatrix} 0.6 \\ 0.8 \end{bmatrix} \begin{bmatrix} 0.8 & 0.6 \end{bmatrix}}_{\text{keep}} + \underbrace{0.5 \begin{bmatrix} -0.8 \\ 0.6 \end{bmatrix} \begin{bmatrix} -0.6 & 0.8 \end{bmatrix}}_{\text{drop}} = \begin{bmatrix} 0.96 & 0.72 \\ 1.28 & 0.96 \end{bmatrix} + \begin{bmatrix} 0.24 & -0.32 \\ -0.18 & 0.24 \end{bmatrix}
```

Keep the first table and drop the second. The error is the dropped table. Its squares are $0.0576 + 0.1024 + 0.0324 + 0.0576 = 0.25$, so its length is **0.5: exactly the singular value that we dropped**. We keep 4 of 4.25, that is 94% of the
squares.

Can another table of rank 1 come closer? Try the average row, twice: $(1.15, 0.8)$ and $(1.15, 0.8)$. The squares of its error are $0.0025 + 0.16 + 0.0025 + 0.16 = 0.325$. That is worse. In fact, nothing is better than 0.25.

**In symbols.** Sum up the $r$ largest directions:

```math
A_r = \sum_{i=1}^{r} \sigma_i \, u_i v_i^\top \qquad\qquad \lVert A - A_r \rVert_F = \sqrt{\sigma_{r+1}^2 + \sigma_{r+2}^2 + \dots}
```

"Keep the r largest stretches. The error is made of the dropped ones." No matrix of rank $r$ or less comes closer to $A$ (**Eckart-Young theorem**, 1936). The *share kept* is $(\sigma_1^2 + \dots + \sigma_r^2)$ divided by the sum of all $\sigma_i^2$.

**Why it is true.** Let $B$ be any matrix of rank $r$ or less. We show that its error cannot be smaller.

1. *What B can do.* All rows of $B$ are mixes of only $r$ arrows. We may take arrows $w_1, \dots, w_r$ of length 1 at right angles. (Start with any $r$ arrows. Subtract from each one its projections on those before it, and scale the rest to length 1. The mixes stay the same.)
2. *The best that is possible in each row.* The closest mix to a row of $A$ is its [projection](../vectors/README.md#projection) on these arrows: the sum of its $r$ shadows. By Pythagoras, the squared miss is the squared length of the row minus the squares of its $r$ shadows. The
   shadows of all rows on $w$ are the entries of $A w$. So for the whole table:

   $$\lVert A - B \rVert_F^2 \ge \lVert A \rVert_F^2 - \left( \lVert A w_1 \rVert^2 + \dots + \lVert A w_r \rVert^2 \right)$$

3. *How large can the bracket be?* The last lesson said $\lVert A w \rVert^2 = \sigma_1^2 (v_1 \cdot w)^2 + \sigma_2^2 (v_2 \cdot w)^2 + \dots$ Add this up over the $r$ arrows. The bracket is $\sigma_1^2 p_1 + \sigma_2^2 p_2 + \dots$, where $p_i$ is the sum of the squared shadows of $v_i$
   on the arrows $w_1, \dots, w_r$.
4. *A budget.* The squared shadows of one arrow $w$ on all $v_i$ add up to its squared length, 1. There are $r$ such arrows, so all $p_i$ together are $r$. And no $p_i$ is larger than 1, because the shadow of $v_i$ is never longer than $v_i$. It is as if you had $r$ coins for the
   squares $\sigma_1^2 \ge \sigma_2^2 \ge \dots$, and at most one coin fits on each. The best you can do is to put them on the $r$ largest. So the bracket is at most $\sigma_1^2 + \dots + \sigma_r^2$, and the error is at least the sum of the other squares. $A_r$ has exactly this error.

**What the directions mean.** Here is a made-up week of traffic, a table with 7 days and 24 hours:

![A week of traffic, its copies with one and two directions, and the rest](images/week.svg)

**What to look at:** one direction can only say "a typical day, times how busy each day is". So Saturday looks like a pale Monday. The second direction adds what is different at the weekend. What is left after two directions is noise.

**What rank does an update have?** Measured tables contain some noise, so their rank is almost always full. The useful question is: how many directions hold 90% of the squares? For the fine-tuned matrix it is about 37 of 128, and for random numbers it would be about 94. So
the change is concentrated, but the best copy of rank 8 still loses more than 10% of the squares. And yet LoRA with rank 8 reached the same accuracy there. How can both be true? Try it in small. Here a task needs a change of rank 4, and the model learns it from 200
noisy examples:

![Singular values of a full update, and the error on new examples for every rank](images/spectrum.svg)

**What to look at:** left, the full update has four large singular values and then a long tail, although the task needs only four directions. Right, the error on new examples is smallest at rank 4: 1.07, against 1.47 for the full update. The tail has learned
the noise of the 200 examples.

LoRA does not copy a finished update. It looks for the best change *among* those of rank $r$. In the picture both come out almost the same. With little data they don't: for a task of rank 1 and only 80 examples, the full update has the error 5.90,
its best copy with rank 1 has 2.57, and LoRA with rank 1 has 1.07. Try it: `./run eigen_svd/update_rank --needed 1 --examples 80`. (This is a model with one layer. It shows one possible reason, not a proof for language models.)

**Careful.** *"90% of the squares are kept, so the error is 10%."* The squares of the error are 10%. Its length is $\sqrt{0.1} = 32$ percent of the length of $A$. In the example we kept 94% of the squares, and the error is still $0.5 / 2.06 = 24$ percent.

**Your turn.** An update $\Delta W$ ("delta W", the change of the weights) has the singular values 6, 3 and 2. (a) How long is it (Frobenius norm)? (b) How large is the error of the best copy with rank 1, and with rank 2? (c) Which rank do you need to keep 90% of the squares?

<details><summary>Answer</summary>

(a) $\sqrt{36 + 9 + 4} = \sqrt{49} = 7$. (b) Rank 1 drops 3 and 2, so the error is $\sqrt{13} = 3.6$. Rank 2 drops only the 2, so the error is 2. (c) Rank 1 keeps $36 / 49 = 73$ percent, rank 2 keeps $45 / 49 = 92$ percent. So you need rank 2.

</details>

**Where it is used.**
[finetuning: is a full fine-tune's update really low-rank?](https://github.com/aman1117/ml/blob/main/finetuning/README.md#is-a-full-fine-tunes-update-really-low-rank) ·
[finetuning: LoRA](https://github.com/aman1117/ml/blob/main/finetuning/README.md#5-lora-the-low-rank-update) ·
[recommendations: a short list of numbers for every user and every video](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#61-candidate-generation-two-tower--ann-collaborative-filtering-and-heuristics)

---

## Least squares

**The question.** The peak traffic of the last four months was 11, 10, 15 and 16 thousand requests per second. Your cluster can take 30 thousand. New machines take months to arrive. In which month will you need them? The points don't lie on a line, so which
line do you believe?

**Small example.** Call the months $t = 0, 1, 2, 3$. Here are three lines. Test each one by its misses, "measured minus line". A miss is also called a **residual**:

| Line | Misses | Squares of the misses | Reaches 30 in month |
|---|---|---|---|
| through the last two points: $13 + t$ | −2, −4, 0, 0 | $4 + 16 = 20$ | 17 |
| through the first and the last point: $11 + \frac{5}{3} t$ | 0, −2.67, 0.67, 0 | $7.11 + 0.44 \approx 7.56$ | 11.4 |
| $10 + 2t$ | 1, −2, 1, 0 | $1 + 4 + 1 = 6$ | 10 |

The answers differ by up to seven months. **Least squares** chooses the line with the smallest sum of squares, and that is $10 + 2t$. (To fit a line like this is called **linear regression**.) How do you find it without trying? Measure everything from the middle. The mean of $t$ is 1.5, and the mean of $y$ is 13:

| | | | | | Sum |
|---|---|---|---|---|---|
| $t - 1.5$ | −1.5 | −0.5 | 0.5 | 1.5 | |
| $y - 13$ | −2 | −3 | 2 | 3 | |
| product | 3 | 1.5 | 1 | 4.5 | **10** |
| $(t - 1.5)^2$ | 2.25 | 0.25 | 0.25 | 2.25 | **5** |

The slope is $10 / 5 = 2$ thousand requests per second per month. The line goes through the middle $(1.5, 13)$, so it starts at $13 - 2 \cdot 1.5 = 10$.

![Four points with the squares of their misses, and three lines with their dates](images/trend.svg)

**What to look at:** left, every miss is drawn as a real square. No other line makes the total area smaller than 6. Right, small differences between the lines become months when you follow them far enough.

**In symbols.** For one line:

```math
\text{slope} = \frac{\sum_i (t_i - \bar{t})(y_i - \bar{y})}{\sum_i (t_i - \bar{t})^2} = \frac{\mathrm{Cov}(t, y)}{\mathrm{Var}(t)} \qquad\qquad \text{start} = \bar{y} - \text{slope} \cdot \bar{t}
```

"The slope is the covariance divided by the variance of t." ($\bar{t}$, "t bar", is the mean of $t$, and $\bar{y}$ that of $y$.) For any number of unknowns, write one row per measurement. The unknowns, here start and slope, form a column $\beta$ ("beta"):

```math
\underbrace{\begin{bmatrix} 1 & 0 \\ 1 & 1 \\ 1 & 2 \\ 1 & 3 \end{bmatrix}}_{A} \beta \approx \underbrace{\begin{bmatrix} 11 \\ 10 \\ 15 \\ 16 \end{bmatrix}}_{y} \qquad\qquad A^\top A \, \beta = A^\top y \qquad\qquad \begin{bmatrix} 4 & 6 \\ 6 & 14 \end{bmatrix} \begin{bmatrix} 10 \\ 2 \end{bmatrix} = \begin{bmatrix} 52 \\ 88 \end{bmatrix}
```

On the left, four equations for two unknowns: no $\beta$ solves them all. The equations in the middle, the **normal equations**, give the $\beta$ with the smallest $\lVert y - A \beta \rVert^2$. On the right they are filled with our numbers.

How good is the line? Compare it with the flat line at the mean, whose squares are $4 + 9 + 4 + 9 = 26$:

```math
R^2 = 1 - \frac{\text{squares of the misses}}{\text{squares around the mean}} = 1 - \frac{6}{26} = 0.77
```

"R squared: the line explains 77% of the variation." (Its long name is *coefficient of determination*.) For a straight line $R^2$ is the square of the [correlation](../expectation/README.md#covariance-and-correlation): $0.877^2 = 0.77$.

**Why it is true.** See the four measurements as *one* arrow $y$ with 4 numbers. The columns of $A$ are two more arrows, $(1, 1, 1, 1)$ and $(0, 1, 2, 3)$. All lines $a + bt$ together are all mixes of these two: a flat sheet. The measured arrow lies outside of the sheet.
Which point of the sheet is closest to it?

![An arrow above a flat sheet with the shortest way to it, and the sum of squares as a bowl](images/closest.svg)

**What to look at:** left, the same idea with only three measurements, so that it can be drawn. The red arrow holds the three misses. Any other point of the sheet is farther away. Right, for our four months: the sum of squares for every start and slope. It is
a [bowl](#symmetric-matrices-and-quadratic-bowls), so there is only one lowest point.

1. *A right angle is best.* Suppose the misses $r = y - A \beta$ stand at a right angle to the sheet. Any other line is $A \beta$ plus some arrow $s$ inside the sheet, and its misses are $r - s$. Since $r$ and $s$ are at a right angle, Pythagoras gives
   $\lVert r - s \rVert^2 = \lVert r \rVert^2 + \lVert s \rVert^2$. That is larger, unless $s = 0$.
2. *A right angle as an equation.* It is enough that $r$ stands at a right angle to both columns of $A$. In one line: $A^\top r = 0$. Put in $r = y - A \beta$, and you have $A^\top A \beta = A^\top y$. ("Normal" is another word for "at a right angle".)
3. *Test it.* The misses are $(1, -2, 1, 0)$. With $(1, 1, 1, 1)$ the dot product is $1 - 2 + 1 + 0 = 0$, with $(0, 1, 2, 3)$ it is $0 - 2 + 2 + 0 = 0$.
4. *Is there only one answer?* If $A^\top A d = 0$ for some $d$, then $\lVert A d \rVert^2 = d \cdot (A^\top A d) = 0$, so $A d = 0$. If the columns of $A$ are independent, only $d = 0$ can do that. So: yes, if no column is a mix of the others. (And there always is an answer then: a square matrix that sends
   only 0 to 0 [has an inverse](../matrices/README.md#linear-equations-and-inverses).)
5. *The formula for the slope b.* The first equation says that the misses add up to 0, so the line goes through the middle. Then a miss is $(y_i - \bar{y}) - b (t_i - \bar{t})$. The second equation says that the products of the misses with $t_i$ add up to 0.
   Because of the first one, the products with $t_i - \bar{t}$ do so, too. So the sum of $(t_i - \bar{t})(y_i - \bar{y})$ is $b$ times the sum of $(t_i - \bar{t})^2$, and that is the formula.
6. *Why R² is the squared correlation.* The line minus the mean, $b (t_i - \bar{t})$, is an arrow of the sheet. So it stands at a right angle to the misses, and Pythagoras splits the squares around the mean: $26 = 6 + 2^2 \cdot 5$.
   So $R^2 = 20 / 26 = b^2 \cdot \mathrm{Var}(t) / \mathrm{Var}(y)$. Put in $b = \mathrm{Cov}(t, y) / \mathrm{Var}(t)$, and you get the squared covariance divided by both variances.

**Why squares?** Squares belong to right angles, that is Pythagoras. So there is a formula, and exactly one answer, as for the [variance](../expectation/README.md#variance). And if the noise is independent, bell-shaped and equally strong for every point, this is also the line that [makes the measured points most likely](../statistics/README.md#maximum-likelihood). The price: a single
outlier (a point far away from the others) has a lot of power.

**More than straight lines.** "Linear" means linear in the *unknowns*. Choose the columns of $A$, and least squares fits much more:

| You want to fit | So do this | Used in |
|---|---|---|
| growth of a few percent per month | fit a line to $\ln y$. A slope of $b$ means a factor of $e^b$ per month | [principal: a forecast from 36 months](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) |
| the seasons as well | add a column for each calendar month: 1 in this month, 0 otherwise. Such a column is an **indicator** or **dummy variable** | the same forecast |
| a power law $y = c \cdot x^k$ | fit $\ln y$ against $\ln x$. [The slope is the exponent](../exponents_logs/README.md#log-scales-and-log-log-plots) | [tokenizer: −0.95 for token counts](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#7-vocabulary-size-compression-vs-parameters-vs-rare-tokens), [papers: scaling laws](https://github.com/aman1117/ml/blob/main/papers/README.md#transformers-and-modern-llm-architecture) |
| throughput of $n$ nodes (one node = 1), $X = \frac{n}{1 + \sigma (n - 1) + \kappa n (n - 1)}$ | turn it around: $\frac{n}{X} - 1 = \sigma (n - 1) + \kappa n (n - 1)$. Two columns, and two unknown costs $\sigma$ and $\kappa$ ("kappa") | [estimation: does adding nodes still help?](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) |

A trap with the seasons: the 12 month columns add up to the column of ones. So the columns are dependent, and step 4 fails. "Level + 5, every month − 5" predicts exactly the same. The repair in this forecast is one more rule: the 12 numbers must add up to 0. (Or leave one month out, and compare the others with it.)

**Work with what is left.** Often the residual is the interesting part:

- *Remove an influence.* A judge likes long answers. Fit "appeal ∼ log length" (read: explain the appeal by a line in the log of the length), subtract the line, and
  [judge by the rest](https://github.com/aman1117/ml/blob/main/evals/README.md#19-exercises). [CUPED](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) makes A/B tests less noisy in this way: it
  subtracts what the weeks before the test already predict, and the variance falls by the share $R^2$.
- *Learn a correction.* [Maps](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#63-eta-from-live-probe-data) add up the times of all roads and train a model only on the residual, "real time minus sum".
- *Do it again and again.* **Gradient boosting** fits a small tree to the residual, adds a small part $\eta$ of it to the prediction, computes the new residual, and repeats. The prediction $\hat{y}$ ("y hat") is $\eta f_1(x) + \eta f_2(x) + \dots$, a sum over all trees. Uber's
  [delivery times](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#15-uber-michelangelo-one-platform-from-feature-pipelines-to-monitored-predictions) are predicted like this.

(The *residual life* in queueing is something else: the time that a running service still needs when you arrive. See [The inspection paradox](../stochastic/README.md#the-inspection-paradox).)

**In code.** `lstsq(A, y)` in `common/linalg.hpp` solves this for any $A$ with independent columns. It does not build $A^\top A$. That would square the condition number (for a table: its largest singular value divided by its smallest)
and lose digits ([Rounding errors that grow](../numerics/README.md#rounding-errors-that-grow)).

**Careful.** *"A high R² means a good forecast."* It only says how well the line fits the months that you measured. It knows nothing about month 10. And one bad month can turn the line: if an outage makes the last peak 4 and not 16, the
slope becomes −1.6, and your traffic seems to shrink. Look at the points before you believe a slope. Try it with your own numbers: `./run eigen_svd/trend --y 11 10 15 4`.

**Your turn.** WebRTC wants to know whether a queue is building up. Three groups of packets, $t = 0, 1, 2$, had the delays 20, 26 and 26 ms. Fit a line. What does it say, and how large is $R^2$?

<details><summary>Answer</summary>

The means are 1 and 24. The products are $(-1) \cdot (-4) + 0 \cdot 2 + 1 \cdot 2 = 6$, and the squares $(t - 1)^2$ add up to $1 + 0 + 1 = 2$. The slope is 3 ms per group and the start is $24 - 3 = 21$ ms. The delay grows, so a queue is filling up, and the sender should slow down.
The misses are −1, 2 and −1, with the squares 6. Around the mean the squares are $16 + 4 + 4 = 24$. So $R^2 = 1 - 6/24 = 0.75$.

</details>

**Where it is used.**
[principal: growth and seasons from noisy history](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) ·
[networking: a trend line through packet delays](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) ·
[video conferencing: the slope decides when to send less](https://github.com/aman1117/system-design/blob/main/interviews/32-video-conferencing.md#62-simulcast-svc-per-subscriber-layer-selection-and-congestion-control) ·
[ride hailing: a learned correction of the arrival time](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#14-follow-up-questions)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "Every matrix has directions that only stretch." | A quarter turn turns every arrow. | Up to $n$ independent directions, sometimes none. A symmetric matrix always has all $n$. |
| "All numbers are below 1, so it fades." | $0.9$ and $0.3$ in both rows: 1.2 times per step. | Look at the largest eigenvalue. |
| "One step stretches by 1.4, so 59 steps by $1.4^{59}$." | The memory ended at 0.005. | Singular values limit one step, eigenvalues decide the long run. |
| "PCA finds the important numbers." | In ms the variance is a million times as large as in s. | It finds the largest spread. Bring the columns to one scale first. |
| "Both slices bend upward, so it is a bowl." | $x^2 + 4xy + y^2$ is −2 at $(1, -1)$. | All eigenvalues must be positive. |
| "90% of the squares kept, so 10% error." | The length of the error is $\sqrt{0.1} = 32$ percent. | Squares are not lengths. |
| "The full update has a high rank, so LoRA cannot work." | Most of the tail can be noise. | Ask what the task needs, not what the update has. |
| "A high $R^2$ means a good forecast." | It only describes the points you have. | Test the line on months that it has not seen. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule
use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A matrix has the rows $(4, 1)$ and $(2, 3)$. Its eigenvalues add up to $4 + 3 = 7$, and their product is $12 - 2 = 10$. Which two numbers are they?

<details><summary>Answer</summary>

5 and 2. Check: $(1, 1)$ becomes $(5, 5)$, and $(1, -2)$ becomes $(2, -4)$.

</details>

**2.** *(Finish the last two steps.)* An update has the singular values 12, 4 and 3. The squares are 144, 16 and 9, together 169. You keep only the first direction. So the share of the squares that you keep is … , and the length of the error is … .

<details><summary>Answer</summary>

$144 / 169 = 85$ percent. The error is $\sqrt{16 + 9} = 5$. That is $5 / 13 = 38$ percent of the length, although you kept 85% of the squares.

</details>

**3.** You measure one server at 100, 200, 300 and 400 requests per second. The CPU shows 31%, 38%, 51% and 60%. How much CPU does the server need without any traffic, and how much does one request per second cost? At which rate does it reach 80%?

<details><summary>Answer</summary>

The means are 250 and 45. The products are $(-150)(-14) + (-50)(-7) + 50 \cdot 6 + 150 \cdot 15 = 5000$, the squares are $50{,}000$. So the slope is 0.1 percentage points per request per second, and the start is $45 - 25 = 20$ percent. It reaches 80% at
$(80 - 20) / 0.1 = 600$ requests per second, far outside of what you measured. Test it before you rely on it.

</details>

**4.** *(Needs [Exponents](../exponents_logs/README.md#exponents).)* An RNN should still have 10% of a memory after 200 steps. Count only the long-run factor. How large must the spectral radius be at least?

<details><summary>Answer</summary>

$\rho^{200} = 0.1$, so $\rho = 0.1^{1/200} = 0.9886$. A change of only 0.01 decides everything: $0.9786^{200} = 0.013$ and $0.9986^{200} = 0.76$. This is one reason why plain RNNs are hard to train, and why LSTMs have a path with a factor near 1.

</details>

**5.** Three layers without activations stretch an arrow by at most 2, 0.9 and 0.5. By how much can they stretch it together, at most? Can the real number be smaller?

<details><summary>Answer</summary>

At most $2 \cdot 0.9 \cdot 0.5 = 0.9$. It can be much smaller: the direction in which the first layer pushes its output need not be the one that the second layer stretches most.

</details>

**6.** A loss has the curvature 50 in its steepest direction and 0.5 in its flattest one. (a) Which step sizes explode? (b) You take $\eta = 0.02$. After how many steps has the flat direction only 1% of its distance left?

<details><summary>Answer</summary>

(a) All above $2 / 50 = 0.04$. (b) Each step multiplies the flat part by $1 - 0.02 \cdot 0.5 = 0.99$, so you need $\ln 0.01 / \ln 0.99 \approx 458$ steps. The steep part is gone after the first one, because $1 - 0.02 \cdot 50 = 0$.

</details>

**7.** *(Needs [Outer products and low-rank matrices](../matrices/README.md#outer-products-and-low-rank-matrices).)* You fine-tune one weight matrix with plain gradient descent: 5 steps, 4 examples per step, one input row per example. What is the largest rank that the change can have?

<details><summary>Answer</summary>

Each example adds one outer product, so one step changes the matrix by at most rank 4. Five steps together give at most rank 20, whatever the size of the matrix is. With thousands of steps this limit disappears, and only the singular values tell you how many directions matter.

</details>

**8.** You describe servers by latency (in ms), error rate (as a share) and CPU (as a share), and run PCA. The first direction holds 99.99% of the spread, and it is "latency". Your colleague concludes that only latency matters. What do you answer?

<details><summary>Answer</summary>

The latencies are numbers such as 200 ± 50, the shares lie between 0 and 1. PCA sees a variance of 2,500 against less than 1. That is the unit, not the importance. Divide every column by its standard deviation first, then run PCA again.

</details>

**9.** You add a page D to the three pages of the PageRank example. A links to D, too, but D has no links. You compute $x_{t+1} = 0.85 \cdot P x_t + 0.15 / 4$ again and again. What goes wrong with the sum of the shares?

<details><summary>Answer</summary>

The column of D contains only zeros. So 85% of D's share disappears in every step, and the shares add up to less than 1. The surfer is stuck. The repair: from a page without links the surfer jumps to a random page, so the column of D becomes $(0.25, 0.25, 0.25, 0.25)$.

</details>

**10.** You fit quarterly revenue with 5 columns: a column of ones and one column for each quarter. The solver stops with "the matrix is singular". Why, and how do you repair it?

<details><summary>Answer</summary>

The four quarter columns add up to the column of ones, so the columns are dependent. Level + 10 and all quarters − 10 give the same prediction. Leave one quarter out (the others are then compared with it), or demand that the four quarter numbers add up to 0.

</details>

**11.** *(Explain it.)* A friend says: "Eigenvectors are a trick for exams." Answer in three sentences.

<details><summary>One possible answer</summary>

A matrix usually turns and stretches arrows, but along its eigenvectors it only multiplies by a number. So if you split any start into these directions, a hundred steps of a complicated machine become a few numbers to the power 100. That tells you whether a network
forgets, which web page wins, and which step size makes a training run explode.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is an eigenvector? Give an example from a real system.</summary>

A direction that a matrix does not turn, only stretch; the factor is the eigenvalue. PageRank: the matrix passes the readers of each page along its links. The ranks are the shares that one more click does not change, so they are an eigenvector with the
eigenvalue 1.

</details>

<details><summary>2. Which number of the recurrent matrix decides whether an RNN forgets, and which one limits a single step?</summary>

In the long run the spectral radius, the size of the largest eigenvalue: below 1 everything fades, above 1 it can explode. A single step is limited by the largest singular value, which can be much larger. In the `rnn` module the two are 0.9 and 1.77. The slope of tanh is at
most 1, so it never makes a single step stronger.

</details>

<details><summary>3. How would you compute PageRank for billions of pages, and why does it need only about 50 steps?</summary>

Power iteration: start with equal shares, pass them along the links, add the random jumps, repeat. Each step costs one multiplication per link and runs well in parallel. The error shrinks by at least 15% per step, whatever the size of the web, because following links
only moves errors around and the factor 0.85 makes them smaller. $0.85^{50}$ is 0.0003.

</details>

<details><summary>4. What does the SVD say about a matrix, in words?</summary>

Every matrix turns, stretches along the axes, and turns again. The stretch factors are the singular values. The largest one is the most that the matrix can stretch an arrow. The number of them that are not 0 is the rank. And their squares add up to the sum
of all squared entries.

</details>

<details><summary>5. "The update of a fine-tune is low-rank." How do you test this sentence?</summary>

Subtract the old weights from the new ones, compute the singular values, and ask how many directions hold 90% of the sum of squares. Compare with a random matrix of the same shape. In the `finetuning` module it is about 37 of 128, against 94: concentrated, but not of
rank 8. That does not speak against LoRA: a part of the full update may not be needed for the task.

</details>

<details><summary>6. What is PCA, and what can go wrong?</summary>

Subtract the mean and take the directions with the largest spread, the eigenvectors of the covariance matrix. They stand at right angles, and the eigenvalues say how much spread each one holds. Three problems: columns with different units, a map that keeps only a small
share of the spread, and structure that has little spread but matters.

</details>

<details><summary>7. Why does the best trend line leave misses that add up to 0?</summary>

The measurements are one long arrow, and all possible lines form a flat sheet. The shortest way to the sheet meets it at a right angle. One arrow of the sheet is $(1, 1, \dots, 1)$, and the dot product of the misses with it is their sum. The same argument for all columns gives
the normal equations.

</details>

<details><summary>8. A colleague predicts next year's traffic with a straight line, R² = 0.95. What do you ask?</summary>

How many points, over which time, and are there outliers such as an outage? Does the traffic grow by a fixed amount or by a fixed percentage? For a percentage, fit the logarithm. Are there seasons? How well would the same method have predicted the last six
months from the data before them?

</details>

## Resources

- 3Blue1Brown, [Eigenvectors and eigenvalues](https://www.3blue1brown.com/lessons/eigenvalues/): the same idea as moving pictures. He uses columns, as this module does.
- Setosa, [Eigenvectors and eigenvalues](https://setosa.io/ev/eigenvectors-and-eigenvalues/) and [Principal component analysis](https://setosa.io/ev/principal-component-analysis/): drag the arrows and the points and watch the special directions move.
- Bryan and Leise, [The linear algebra behind Google](https://www.rose-hulman.edu/~bryan/googleFinalVersionFixed.pdf): PageRank from small webs to the proof that it always settles.
- Steve Brunton, [Singular value decomposition: overview](https://www.youtube.com/watch?v=gXbThCXjZFM): the first of a long series of videos, with images and real data.
- Margalit and Rabinoff, [The method of least squares](https://textbooks.math.gatech.edu/ila/least-squares.html): the arrow and the sheet as pictures that you can turn with the mouse.
- Next in this repo: [Gradients and backpropagation](../backprop/README.md) and [Gradient descent and the step size](../optimization/README.md#gradient-descent-and-the-step-size).
