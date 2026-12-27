# Matrices

A matrix looks like a table of numbers. It is better to see it as a **function**: one list of numbers goes in, another list comes out. Almost every
layer of a neural network contains such a function. Every erasure code in `system-design` is one, and so is every rotation in LLaMA.

These functions have one special property: they respect adding and scaling. Everything in this module follows from that one property: the rule for
multiplying matrices, why the brackets don't matter but the order does, when a function can be undone, and how LoRA (a cheap way to fine-tune a big
model) changes 16.8 million numbers while it trains only 65,536.

**After this module** you can multiply matrices by hand and say why the rule must be as it is, solve a small system of equations, say what "rank 8"
means, and check any line of `ml` code by its shapes.

**Before you start:** you need the $\Sigma$ sign ([Sums and products](../notation/README.md#sums-and-products)), functions that run one after the
other ([What a function is](../functions/README.md#what-a-function-is)) and the [dot product](../vectors/README.md#the-dot-product). Quick test: if
$(1, 2) \cdot (3, 4) = 1 \cdot 3 + 2 \cdot 4 = 11$ is clear to you, you are ready.

**Rows first.** The `ml` repo stores one example per *row* and writes $x W + b$. This module does the same. Most textbooks, and the `rnn` and `lstm`
modules, write a vector as a *column* and use $W x + b$. It is the same table, flipped. [Rows or columns?](#rows-or-columns) shows how to translate.
Until then every vector is a row.

## In this module

| Lesson | The question it answers |
|---|---|
| [A matrix is a function](#a-matrix-is-a-function) | How many tests do you need until you know a layer for every input? |
| [Matrix multiplication](#matrix-multiplication) | Which single layer does the work of two? |
| [Transpose, reshape and broadcasting](#transpose-reshape-and-broadcasting) | Two ways to the right shape: which one gives the right numbers? |
| [Special matrices](#special-matrices) | Does a network notice when you scramble all the pixels? |
| [Linear equations and inverses](#linear-equations-and-inverses) | Two of four disks die. Is the data gone? |
| [Independence and rank](#independence-and-rank) | How can half of a matrix be missing when all its numbers are there? |
| [Outer products and low-rank matrices](#outer-products-and-low-rank-matrices) | How can 65,536 numbers change 16.8 million? |
| [Check any expression by its shapes](#check-any-expression-by-its-shapes) | What comes out of `(B, T, C) @ (C, 3C)`, and does it fit at all? |

| File | What it shows |
|---|---|
| `matrix_visual.cpp` | **Step by step in your terminal:** a closed box becomes a table, two boxes become a product, a box is undone, a box loses information. Press Enter for each step. |
| `shapes.cpp` | Checks a line such as `(B, T, C) @ (C, 3C)` by its shapes, says why it fits, and suggests a repair if it doesn't. |
| `low_rank.cpp` | LoRA in numbers: storage, work and measured time for any width and rank, and which tables a low rank can copy. |
| `shape_rules.hpp` | The shape rules as a small library. The check compares them with the real matrix code. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module matrices`). |
| `matrices_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the lessons build on each other, so take them from top to bottom, one per day. Run `./run matrices/matrix_visual` after the
second lesson and again after the sixth. Keep `./run matrices/shapes` open while you read the `ml` repo.

---

## A matrix is a function

**The question.** Somebody gives you one layer of a neural network as a closed box: `layer(x)` takes 2 numbers and returns 3. You know that it
computes $x W + b$, but not which numbers are in $W$ and $b$. How many calls do you need until you can predict its answer for *every* input? There are
infinitely many inputs. Guess first.

**Small example.** Start with a box from daily work. A shop gets page views and orders, and each of them causes work in the backend:

| | cache reads | database reads | messages |
|---|---|---|---|
| **1 page view** | 3 | 1 | 0 |
| **1 order** | 1 | 4 | 2 |

With 10 page views and 2 orders per second the backend gets

- $10 \cdot 3 + 2 \cdot 1 = 32$ cache reads per second,
- $10 \cdot 1 + 2 \cdot 4 = 18$ database reads per second,
- $10 \cdot 0 + 2 \cdot 2 = 4$ messages per second.

So the input $(10, 2)$ gives the output $(32, 18, 4)$. In other words: 10 times the first row plus 2 times the second row.

Now forget the table, and find it again by testing the shop. Send one page view and nothing else, the input $(1, 0)$. The answer is $(3, 1, 0)$: the
first row. Send one order and nothing else, $(0, 1)$. The answer is $(1, 4, 2)$: the second row. After two tests you can predict every mix.

**In symbols.** A **matrix** is a table of numbers. Call this one $W$. Its **shape** is (rows, columns), here $(2, 3)$, say "two by three". $W_{ij}$
is the number in row $i$ and column $j$, so $W_{22} = 4$: one order causes 4 database reads. (Maths counts from 1, C++ from 0.) The input is a row
$x = (10, 2)$. The product of a row and a matrix is defined like this:

```math
y = x W \qquad\text{means}\qquad y_j = \sum_i x_i W_{ij}
```

"Output $j$ is each input times its number in column $j$, all added up." For the database reads: $y_2 = 10 \cdot 1 + 2 \cdot 4 = 18$. You can read the
table in two directions, and you need both:

- **Row $i$** says what one unit of input $i$ causes.
- **Column $j$** says how strongly output $j$ depends on each input. $y_j$ is the [dot product](../vectors/README.md#the-dot-product) of $x$ and
  column $j$. In a network, column $j$ holds the weights of neuron $j$.

The shop respects adding and scaling. Two groups of users together cause the sum of their loads. Three times the traffic causes three times the load.
A function $f$ with this property is called **linear** (a *linear map*):

```math
f(u + v) = f(u) + f(v) \qquad\qquad f(c\,u) = c\,f(u) \qquad\qquad \text{for all inputs } u, v \text{ and all numbers } c
```

**Why it is true** that "matrix" and "linear function" are two names for the same thing.

*Every matrix is linear.* Each term of $(u + v) W$ is $(u_i + v_i) W_{ij} = u_i W_{ij} + v_i W_{ij}$, so the sum falls into the two parts $uW$ and
$vW$. And a factor $c$ stands in every term, so it can move in front of the sum.

*Every linear function is a matrix.* This half is the surprising one. Take any linear $f$ with 2 inputs. The two test inputs $e_1 = (1, 0)$ and
$e_2 = (0, 1)$ are called the **basis vectors**. Every input is a mix of them, for example $(10, 2) = 10 \cdot e_1 + 2 \cdot e_2$. So

```math
\begin{aligned}
f(x) &= f(x_1 e_1 + x_2 e_2) && \text{every input is a mix of the basis vectors} \\
&= f(x_1 e_1) + f(x_2 e_2) && f \text{ respects adding} \\
&= x_1 f(e_1) + x_2 f(e_2) && f \text{ respects scaling}
\end{aligned}
```

Only two answers are left, $f(e_1)$ and $f(e_2)$. Write them under each other as the rows of a table $W$. Then the last line says: $x_1$ times the
first row plus $x_2$ times the second row. That is $xW$. With more inputs there are more basis vectors, and the argument stays the same.

> **Row $i$ of the matrix is what the function does to basis vector $i$.**

In machine learning a basis vector is called a *one-hot vector* ([Vectors](../vectors/README.md#vectors)). One-hot times a table picks one row of it.
That is how a token id becomes an embedding.

![A grid before and after a matrix, with the two basis vectors as arrows](images/basis.svg)

**What to look at:** the matrix here has the rows $(2, 1)$ and $(-1, 1)$. The function moves the whole plane, straight lines stay straight, and the
two thick arrows decide everything. The green point was 2 blue arrows and 1 orange arrow away from zero, and it still is.

**The bias.** The shop also runs health checks: 5 cache reads per second, even without any traffic. Then the load is $x W + b$ with $b = (5, 0, 0)$. A
linear function plus a fixed shift is called **affine** (an *affine map*). One more test finds $b$: send nothing at all, the input $(0, 0)$. Then
subtract $b$ from the other answers to get the rows. That answers the question: 2 inputs need **3 calls**, and $n$ inputs need $n + 1$. (Fewer are
never enough. Each output has its own 2 weights and 1 bias, that is 3 unknown numbers, and one call gives only one equation for them. With 2 equations
for 3 unknowns there is never exactly one solution, as [Linear equations and inverses](#linear-equations-and-inverses) shows.)

**The same table, read backwards.** A cache read needs 1 ms of CPU time, a database read 2 ms, a message 1 ms. What does *one page view* cost? Go
along its row: $3 \cdot 1 + 1 \cdot 2 + 0 \cdot 1 = 5$ ms. One order costs $1 \cdot 1 + 4 \cdot 2 + 2 \cdot 1 = 11$ ms. So traffic runs forwards
through the table, from inputs to outputs, and costs run backwards through the same table, from outputs to inputs. The backward function is called the
**adjoint** (or the transpose) of the forward one. Backpropagation works like this: the "cost" of a number is how fast the loss changes when that
number changes. One case is worth remembering. If the forward function only *copies*, $x \to (x, x)$, then the backward function *adds* the costs of
the two copies.

**Careful.** *"`nn.Linear` is a linear function."* With its bias it is affine, not linear. A linear function must send 0 to 0 (put $c = 0$ into the
second rule), but this one sends 0 to $b$. In the shop: $(10, 2)$ gives $(37, 18, 4)$, and twice the traffic gives $(69, 36, 8)$, not $(74, 36, 8)$.
In school $y = ax + b$ is also called "linear"; here it is called affine.

**Your turn.** A layer with 2 inputs and 2 outputs answers `layer(0, 0)` = (1, −1), `layer(1, 0)` = (3, 0) and `layer(0, 1)` = (2, 4). What is
`layer(2, 3)`?

<details><summary>Answer</summary>

The bias is $b = (1, -1)$. Subtract it from the other two answers: row 1 is $(2, 1)$ and row 2 is $(1, 5)$. Then
$2 \cdot (2, 1) + 3 \cdot (1, 5) = (7, 17)$, plus the bias: $(8, 16)$.

</details>

**Where it is used.**
[mlp: a whole layer in one formula](https://github.com/aman1117/ml/blob/main/mlp/README.md#1-the-neuron) ·
[transformer: three matrices turn each token into a query, a key and a value](https://github.com/aman1117/ml/blob/main/transformer/README.md#3-self-attention-with-the-causal-mask) ·
[blob storage: 8 test bytes are enough to know "times a" for all 256 bytes, so 65,536 checks replace 16.8 million](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#4-finite-fields-arithmetic-on-bytes-that-you-can-divide) ·
[distributed: a copy forwards becomes a sum backwards](https://github.com/aman1117/ml/blob/main/distributed/README.md#10-tensor-parallelism-megatron-lm) ·
[vector search: a matrix that turns old embeddings into new ones](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#65-re-embedding-on-a-model-upgrade)

---

## Matrix multiplication

**The question.** A network has two layers and no activation between them: first $x W_1$, then the result times $W_2$. The `mlp` module says that this
is no better than one layer. So one matrix must be able to do the work of both. How would you find its numbers, if nobody told you a rule?

**Small example.** The shop again. Its table $A$ turns traffic into operations. A second table $B$ turns operations into resources:

```math
A = \begin{bmatrix} 3 & 1 & 0 \\ 1 & 4 & 2 \end{bmatrix} \begin{array}{l} \leftarrow \text{page view} \\ \leftarrow \text{order} \end{array}
\qquad\qquad
B = \begin{bmatrix} 1 & 0 \\ 2 & 3 \\ 1 & 1 \end{bmatrix} \begin{array}{l} \leftarrow \text{cache read} \\ \leftarrow \text{database read} \\ \leftarrow \text{message} \end{array}
```

The columns of $B$ are CPU time in ms and disk accesses: one database read takes 2 ms and 3 disk accesses. Which table goes from traffic to resources
directly? The last lesson tells you how to find the table of *any* linear function: send in the basis vectors.

- One page view: $(1, 0) \to (3, 1, 0) \to 3 \cdot (1, 0) + 1 \cdot (2, 3) + 0 \cdot (1, 1) = (5, 3)$.
- One order: $(0, 1) \to (1, 4, 2) \to 1 \cdot (1, 0) + 4 \cdot (2, 3) + 2 \cdot (1, 1) = (11, 14)$.

These are the two rows of the new table. We call it the **product** $AB$:

```math
A B = \begin{bmatrix} 3 & 1 & 0 \\ 1 & 4 & 2 \end{bmatrix} \begin{bmatrix} 1 & 0 \\ 2 & 3 \\ 1 & 1 \end{bmatrix} = \begin{bmatrix} 5 & 3 \\ 11 & 14 \end{bmatrix}
```

Test it with 10 page views and 2 orders. In two steps: $(10, 2) \to (32, 18, 4) \to (72, 58)$. In one step:
$10 \cdot (5, 3) + 2 \cdot (11, 14) = (72, 58)$. The same.

![A graph from traffic over operations to resources, and the same product as tables](images/paths.svg)

**What to look at:** three paths lead from *order* to *CPU time*. Multiply along each path and add the three results: 11 ms. On the right you see the
same calculation: write $B$ above and to the right of $A$, and every cell of $AB$ lies where a row of $A$ meets a column of $B$. (A missing line on
the left is a 0 in the table.)

**In symbols.**

```math
(AB)_{ij} = \sum_k A_{ik} B_{kj}
```

"The cell (books say *entry*) in row $i$ and column $j$ is row $i$ of $A$ times column $j$ of $B$, added up over everything in the middle." For $i$ =
order and $j$ = CPU time, $k$ runs over cache reads, database reads and messages: $1 \cdot 1 + 4 \cdot 2 + 2 \cdot 1 = 11$.

**Shapes.** $(n, k)$ times $(k, m)$ gives $(n, m)$. The two inner sizes must be equal, and then they disappear: $(2, 3)(3, 2) \to (2, 2)$. Each of the
$n \cdot m$ cells needs $k$ multiplications and almost as many additions, so the whole product costs about $2 n k m$ operations
([FLOPs](../complexity/README.md#counting-steps)).

**Why it is true.** Nobody had to choose this rule. It is the only one that fits:

1. "First $A$, then $B$" is a linear function. A sum stays a sum when it goes through $A$, and again when it goes through $B$. The same holds for a
   factor.
2. So it has a matrix, and row $i$ of that matrix is what happens to basis vector $e_i$ (last lesson).
3. The first step turns $e_i$ into row $i$ of $A$, the numbers $A_{i1}, A_{i2}, \dots$
4. The second step turns this row into the numbers $\sum_k A_{ik} B_{kj}$, one for each $j$. That is the rule.

A product of matrices means *one function after the other*. Three facts follow from this.

**The brackets don't matter.** $(AB)C = A(BC)$, because both mean "first $A$, then $B$, then $C$": every input $x$ becomes first $xA$, then $(xA)B$,
then $((xA)B)C$. This is called **associativity**. But the brackets do change the amount of work. LoRA computes $x A B$ with $x$ of shape $(1, 4096)$,
$A$ of shape $(4096, 8)$ and $B$ of shape $(8, 4096)$:

| | Multiplications |
|---|---|
| $(xA)B$ | $4096 \cdot 8 + 8 \cdot 4096 = 65{,}536$ |
| $x(AB)$, with $AB$ already computed | $4096 \cdot 4096 = 16{,}777{,}216$ |

The answer is the same, but the first way needs 256 times fewer multiplications. (Using one matrix $d$ times is written $W^d$. What happens for a
large $d$ is the topic of [Powers of a matrix](../eigen_svd/README.md#powers-of-a-matrix-and-power-iteration).)

**The order matters.** $AB$ is "first $A$, then $B$", and $BA$ is "first $B$, then $A$". Let $S$ stretch everything to twice the width, and let $T$
turn it by a quarter turn to the left:

```math
S = \begin{bmatrix} 2 & 0 \\ 0 & 1 \end{bmatrix} \quad T = \begin{bmatrix} 0 & 1 \\ -1 & 0 \end{bmatrix} \qquad
S T = \begin{bmatrix} 0 & 2 \\ -1 & 0 \end{bmatrix} \qquad T S = \begin{bmatrix} 0 & 1 \\ -2 & 0 \end{bmatrix}
```

![The letter F, stretched and turned in both orders](images/order.svg)

**What to look at:** stretch first and the letter becomes wide, then it lies down: it is 4 high. Turn first and the *height* of the letter gets
stretched: it is 6 long. Often the other order does not even exist: $(2, 3)(3, 4)$ fits, $(3, 4)(2, 3)$ does not.

**Sums can be split.** $x(A + B) = xA + xB$ (**distributivity**). This is how a LoRA adapter is merged into a weight matrix after training:
$x W_0 + x \Delta W$ becomes $x (W_0 + \Delta W)$. ($\Delta W$, "delta W", is the change of $W$.)

**Four ways to look at one product.** The formula is always the same, only grouped differently:

| Look at | What it says | Where you meet it |
|---|---|---|
| one cell | row $i$ of $A$ times column $j$ of $B$ | attention: query $i$ against key $j$ |
| one row | row $i$ of $AB$ is row $i$ of $A$, times $B$ | a batch: every example goes through the layer alone |
| one column | column $j$ of $AB$ is $A$, times column $j$ of $B$ | [one product on several GPUs](#special-matrices) |
| one $k$ | $AB$ is a sum of tables, one for each $k$ | [low-rank matrices](#outer-products-and-low-rank-matrices) |

**Careful.** *"To multiply two matrices, multiply the cells that lie on top of each other."* That is another operation, the *element-wise* product
$A \odot B$. It does not mean "one function after the other". In this repo `A * B` is element-wise and `matmul(A, B)` is the matrix product. In NumPy
and PyTorch they are `A * B` and `A @ B`.

**Your turn.** Compute $AB$ and $BA$ for the two matrices below. How many multiplications does a product of the shapes $(100, 64)$ and $(64, 10)$
need?

```math
A = \begin{bmatrix} 1 & 2 \\ 0 & 1 \end{bmatrix} \qquad B = \begin{bmatrix} 3 & 0 \\ 1 & 1 \end{bmatrix}
```

<details><summary>Answer</summary>

```math
AB = \begin{bmatrix} 1 \cdot 3 + 2 \cdot 1 & 1 \cdot 0 + 2 \cdot 1 \\ 0 \cdot 3 + 1 \cdot 1 & 0 \cdot 0 + 1 \cdot 1 \end{bmatrix} = \begin{bmatrix} 5 & 2 \\ 1 & 1 \end{bmatrix}
\qquad
BA = \begin{bmatrix} 3 & 6 \\ 1 & 3 \end{bmatrix}
```

The order matters. The second question: $100 \cdot 64 \cdot 10 = 64{,}000$ multiplications, for a result of the shape $(100, 10)$.

</details>

**Where it is used.**
[mlp: two linear layers are only one](https://github.com/aman1117/ml/blob/main/mlp/README.md#2-why-multiple-layers-and-why-non-linearity) ·
[attention: all queries against all keys in one product](https://github.com/aman1117/ml/blob/main/attention/README.md#4-the-general-form-attentionq-k-v) ·
[cnn: a sliding window as one product](https://github.com/aman1117/ml/blob/main/cnn/README.md#10-im2col-convolution-as-one-matrix-multiply) ·
[finetuning: merging an adapter](https://github.com/aman1117/ml/blob/main/finetuning/README.md#merging) ·
[LLM serving: 2 operations per weight and token, 140 billion for a 70B model](https://github.com/aman1117/system-design/blob/main/interviews/24-llm-serving-platform.md#2-back-of-the-envelope-estimates)

---

## Transpose, reshape and broadcasting

**The question.** The `transformer` code holds a batch of `B` texts with `T` tokens each and `C` numbers per token. It must cut this table into `nh`
heads, so that every head gets `hs = C / nh` numbers of *every* token. The code takes two steps: `reshape({B, T, nh, hs})`, and then
`permute({0, 2, 1, 3})`, which swaps the two axes in the middle. (An *axis* is one of the directions in which an array counts. Here they are texts,
tokens, heads and numbers.) Why not `reshape({B, nh, T, hs})` at once? The shape would be the same. Is the short way as good, or is it wrong?

**Small example.** One table with 2 rows and 3 columns, and two ways to get 3 rows and 2 columns:

```math
A = \begin{bmatrix} 1 & 2 & 3 \\ 4 & 5 & 6 \end{bmatrix}
\qquad \text{reshape to } (3, 2)\text{: } \begin{bmatrix} 1 & 2 \\ 3 & 4 \\ 5 & 6 \end{bmatrix}
\qquad \text{transpose: } A^\top = \begin{bmatrix} 1 & 4 \\ 2 & 5 \\ 3 & 6 \end{bmatrix}
```

The same shape, but different tables. The computer keeps the numbers in one long line, row after row: 1 2 3 4 5 6. **Reshape** keeps this line and
only cuts it into rows at other places. (Laying the pixels of an image end to end in one long row is a reshape too.) **Transpose** turns rows into
columns. Read row after row, the numbers now come as 1 4 2 5 3 6.

Now the heads. Two tokens have 4 numbers each: 1 2 3 4 and 5 6 7 8. Head 0 should get the first half of each token: 1 2 and 5 6.

![A table of two tokens, cut into two heads in a wrong and in a right way](images/heads.svg)

**What to look at:** the colour says which token a number belongs to. On the left head 0 is all blue: it got the whole of token 0 and nothing else. On
the right each head has a blue and an orange row. Both results have the same shape, so no error message will warn you. The short way is wrong.

**In symbols.** Four ideas:

- **Transpose:** cell $(i, j)$ of $A^\top$ is $A_{ji}$. Say "A transposed", or simply "A flipped". Row $i$ becomes column $i$.
- **Tensor:** an array with any number of axes. The shape `(2, 3, 4)` means 2 tables with 3 rows and 4 columns, so $2 \cdot 3 \cdot 4 = 24$ numbers.
  The shape `(3,)`, with this odd comma, is a plain list of 3 numbers. Multiply all sizes with each other and with the bytes per number, and you know
  how much memory it needs. The last index moves fastest: entry `[i, j, k]` lies at the position $12 i + 4 j + k$. The numbers 12, 4 and 1 are the
  **strides**: how far you jump when one index grows by 1. (NumPy and PyTorch can transpose without moving a number: they only swap the strides.)
- **Broadcasting:** $Z_{ij} = (XW)_{ij} + b_j$. The table has many rows, the bias is a single row, and it is used for every row. The rule: write the
  two shapes under each other, aligned at the right. Two sizes fit if they are equal, or if one of them is 1 or missing. The array with the 1, or
  without this axis, is then repeated along it. The same rule holds for everything that works cell by cell: adding, subtracting, dividing and the
  element-wise product $\odot$.
- **Stack** (or batch): in a product only the last two axes are matrices. The axes before them say how many matrices there are: `(B, T, C) @ (C, m)`
  gives `(B, T, m)`.

![A bias added to every row, a mean subtracted from every row, and a stack of tables times one matrix](images/broadcasting.svg)

**What to look at:** the dashed cells are not stored, they are only used again. The shape `(3,)` fills the *last* axis, so it acts as a row. For one
number per row you need the shape `(2, 1)`.

**Why it is true** that $(AB)^\top = B^\top A^\top$: flipping a product turns the order around. Cell $(i, j)$ of $(AB)^\top$ is cell $(j, i)$ of $AB$:

```math
\big((AB)^\top\big)_{ij} = \sum_k A_{jk} B_{ki} = \sum_k B_{ki} A_{jk} = \sum_k (B^\top)_{ik} (A^\top)_{kj} = (B^\top A^\top)_{ij}
```

The second step swaps two ordinary numbers, the third uses the definition of $\top$ twice. The shapes agree: $(n, k)(k, m)$ flipped must be $(m, n)$,
and only $(m, k)(k, n)$ gives that.

<a id="rows-or-columns"></a>**Rows or columns?** Apply this rule to a layer. $y = xW$ becomes $y^\top = W^\top x^\top$. The numbers are the same, only the
vectors stand upright and the matrix is flipped. That is the whole difference between the two styles:

| | Vectors are rows | Vectors are columns |
|---|---|---|
| Used in | `mlp`, `transformer`, `rag`, `finetuning` | `rnn`, `lstm`, `blob_storage`, most textbooks |
| One layer | $x W + b$ | $W x + b$ |
| Shape of $W$ | (inputs, outputs) | (outputs, inputs) |
| One neuron is | a column of $W$ | a row of $W$ |
| Basis vector $i$ goes to | row $i$ of $W$ | column $i$ of $W$ |
| First $A$, then $B$ | $x A B$, read from left to right | $B A x$, read from right to left |
| One score | $q k^\top$ | $q^\top k$ |

To translate a formula, flip every matrix and turn the order around. Two places mix the styles. The `attention` module starts with columns and changes
to rows in its section 4. And in PyTorch the data are rows, but [`nn.Linear`](https://docs.pytorch.org/docs/stable/generated/torch.nn.Linear.html)
stores its weight as (outputs, inputs) and computes $x W^\top + b$.

**A matrix can move to the other side of a dot product.** $(xW) \cdot y = x \cdot (y W^\top)$, because both are the product $x W y^\top$ with other
brackets. In the shop: load times cost is $(32, 18, 4) \cdot (1, 2, 1) = 72$ ms, and traffic times cost per request is $(10, 2) \cdot (5, 11) = 72$
ms. So the table "read backwards" from the first lesson is $W^\top$, and this is why gradients flow back through $W^\top$.

**The order of the rows.** In $XW$ every row goes through alone. Shuffle the rows of $X$, and the rows of the result are shuffled in the same way
(**equivariant**). A sum over the rows does not change at all (**invariant**). Attention is such a sum, weighted by content only. So without position
numbers it cannot tell "dog bites man" from "man bites dog".

**Careful.** *"To subtract the mean of each row, subtract an array of N means."* `(N, D) - (N,)` aligns `N` with `D`. If they differ, you get an
error. If they are equal by chance, you get no error and a wrong result: every mean is subtracted from a *column*. If `D` is 1, you get no error
either, but a big table of the shape `(N, N)`. Keep the axis: `(N, 1)`.

**Your turn.** (a) An array has the shape `(2, 3, 4)`. At which position in memory is entry `[1, 2, 3]`, counted from 0? (b) Which of these can be
added to an array of the shape `(8, 32, 64)`: `(64,)`, `(32, 1)`, `(8, 32)`? (c) Translate $h = W_1 x + b$, $y = W_2 h$ into the row style.

<details><summary>Answer</summary>

(a) $1 \cdot 12 + 2 \cdot 4 + 3 = 23$, the last of the 24 places. (b) `(64,)` and `(32, 1)` fit. `(8, 32)` does not: aligned at the right, 32 meets 64
and 8 meets 32. (c) $h = x W_1^\top + b$ and $y = h W_2^\top$. If the matrices are stored in the row style from the start, it is simply
$h = x W_1 + b$ and $y = h W_2$.

</details>

**Where it is used.**
[transformer: one wide table becomes several heads](https://github.com/aman1117/ml/blob/main/transformer/README.md#4-multi-head-attention) ·
[transformer: why word order needs extra numbers](https://github.com/aman1117/ml/blob/main/transformer/README.md#2-from-characters-to-vectors-token-and-position-embeddings) ·
[rnn: the same layer with columns](https://github.com/aman1117/ml/blob/main/rnn/README.md#2-the-equations) ·
[llama: a rotation moves to the other side of a score](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset) ·
[LLM serving: the cache of one token is a tensor with 327,680 bytes](https://github.com/aman1117/system-design/blob/main/interviews/24-llm-serving-platform.md#2-back-of-the-envelope-estimates)

---

## Special matrices

**The question.** Take a set of photos and scramble the pixels of every photo in the same way: pixel 1 goes to place 517, pixel 2 goes to place 3, and
so on. No person can recognise anything any more. Now train an MLP on the scrambled photos. How much worse is it than an MLP trained on the normal
photos?

**Small example.** A photo with 3 pixels, $x = (5, 7, 9)$, and one neuron with the weights 1, 2 and 3. Its output is
$5 \cdot 1 + 7 \cdot 2 + 9 \cdot 3 = 46$. Now scramble: pixel 1 moves to place 2, pixel 2 to place 3 and pixel 3 to place 1. The photo becomes
$(9, 5, 7)$. Let every weight move along with its pixel: 3, 1, 2. The output is $9 \cdot 3 + 5 \cdot 1 + 7 \cdot 2 = 46$ again.

So for every set of weights there is a scrambled set that gives the same answers on the scrambled photos. The MLP is **not worse at all**. A person
needs to see which pixels are neighbours. An MLP never knew that. (Training finds the scrambled weights just as easily: random starting weights have
no order that could be destroyed, and every gradient is scrambled in the same way.)

Scrambling respects adding and scaling, so it is a matrix. Row 1 says where pixel 1 goes:

```math
x P = \begin{bmatrix} 5 & 7 & 9 \end{bmatrix} \begin{bmatrix} 0 & 1 & 0 \\ 0 & 0 & 1 \\ 1 & 0 & 0 \end{bmatrix} = \begin{bmatrix} 9 & 5 & 7 \end{bmatrix}
\qquad\qquad
P P^\top = \begin{bmatrix} 1 & 0 & 0 \\ 0 & 1 & 0 \\ 0 & 0 & 1 \end{bmatrix} = I
```

$P^\top$ moves every pixel back, so $P$ followed by $P^\top$ changes nothing. That gives the whole argument in one line:
$(xP)(P^\top W) = x (P P^\top) W = x W$. The scrambled photo with the scrambled weights is the same as before.

**In symbols.** Some kinds of matrices turn up again and again. For a mask, read cell $(i, j)$ as "may token $i$ look at token $j$?"

| Name | How it looks | What it does | Example |
|---|---|---|---|
| **identity** $I$ | 1 on the diagonal, 0 elsewhere | nothing: $x I = x$ | "each token sees itself" |
| **diagonal** $\mathrm{diag}(d)$ | 0 except on the diagonal | scales each number alone: $x_i d_i$ | the slopes of $\tanh$ in an RNN |
| **permutation** $P$ | one 1 in every row and column | changes the order | scrambled pixels |
| **orthogonal** $Q$ | square, rows of length 1, at right angles to each other | turns or mirrors, keeps all lengths | the rotations with which LLaMA marks positions (RoPE) |
| **triangular** | 0 above the diagonal (or 0 below it) | row $i$ uses only columns up to $i$ (or from $i$ on) | the causal mask |
| **band** | 0 far away from the diagonal | only near neighbours count | a window of the last 8 tokens |
| **Toeplitz** | the same number along each diagonal | only the difference $i - j$ counts | positions in RoPE, convolution |
| **block-diagonal** | small matrices along the diagonal | groups that never mix | two chats packed into one sequence |
| **sparse** | almost only 0 | store and use only the rest | about 14 of 2,048 word features |

![Ten small matrices drawn as coloured cells](images/zoo.svg)

**What to look at:** blue is positive, orange is negative, white is 0. With a little practice you recognise the kind of a matrix by its pattern before
you read a single number.

**Why it is true** that $Q^\top$ undoes $Q$, for every matrix whose rows have length 1 and are at right angles to each other. Cell $(i, j)$ of
$Q Q^\top$ is row $i$ of $Q$ times column $j$ of $Q^\top$, and that column is row $j$ of $Q$. A row times itself is its squared length, 1. Two
different rows are at right angles, so their dot product is 0. The result has 1 on the diagonal and 0 elsewhere: $Q Q^\top = I$.

(If $Q$ is square, $Q^\top Q = I$ holds too: what undoes a square matrix from one side also undoes it from the other side. The
[next lesson](#linear-equations-and-inverses) shows why.)

Such a matrix keeps every length, because the squared length of $xQ$ is $(xQ)(xQ)^\top = x Q Q^\top x^\top = x x^\top$, the squared length of $x$.
Permutations are one example. Rotations by an angle $\theta$ ("theta") are another:

```math
R = \begin{bmatrix} \cos\theta & \sin\theta \\ -\sin\theta & \cos\theta \end{bmatrix} \qquad \text{row 1 is where } (1, 0) \text{ goes, row 2 is where } (0, 1) \text{ goes}
```

(Books with column vectors have the minus sign in the other corner.) The angles themselves are the topic of
[Rotations and complex numbers](../geometry/README.md#rotations-and-complex-numbers).

**Blocks multiply like numbers.** Cut a matrix into blocks, and the rule for products still holds. (Written in one line, $[B_1 ; B_2]$ means $B_1$ on
top of $B_2$.)

```math
\begin{bmatrix} A_1 & A_2 \end{bmatrix} \begin{bmatrix} B_1 \\ B_2 \end{bmatrix} = A_1 B_1 + A_2 B_2
\qquad\qquad
A \begin{bmatrix} B_1 & B_2 \end{bmatrix} = \begin{bmatrix} A B_1 & A B_2 \end{bmatrix}
```

The first rule is the sum over $k$, done in two parts: first the $k$ of block 1, then the $k$ of block 2. The second holds because column $j$ of a
product needs only column $j$ of the right matrix. This is how several GPUs share one product:

![One product split by columns and by rows over two GPUs](images/split.svg)

**What to look at:** split by columns, every GPU finishes some of the outputs. Split by rows, every GPU has a part of *each* output, and the parts
must be added over the network (an *all-reduce*).

**Scale here, unscale there.** Multiply column 5 of one matrix by 50 and divide row 5 of the next matrix by 50. The product stays the same, because
$(V D)(D^{-1} W) = V (D D^{-1}) W = V W$. ($D^{-1}$ has $1/50$ where $D$ has 50.) The
[`serving` module](https://github.com/aman1117/ml/blob/main/serving/README.md#6-quantization) uses this to build a hard case for *quantisation*
(storing the weights with fewer bits).

**Careful.** *"For a diagonal matrix, left or right makes no difference."* It does. On the left it scales the rows, on the right the columns:

```math
\begin{bmatrix} 2 & 0 \\ 0 & 10 \end{bmatrix} \begin{bmatrix} 1 & 1 \\ 1 & 1 \end{bmatrix} = \begin{bmatrix} 2 & 2 \\ 10 & 10 \end{bmatrix}
\qquad\qquad
\begin{bmatrix} 1 & 1 \\ 1 & 1 \end{bmatrix} \begin{bmatrix} 2 & 0 \\ 0 & 10 \end{bmatrix} = \begin{bmatrix} 2 & 10 \\ 2 & 10 \end{bmatrix}
```

**Your turn.** Two chats of 3 tokens each are packed into one sequence of 6 tokens. Every token may look at itself and at earlier tokens *of its own
chat*. How many of the 36 cells of the mask are 1? How many would it be for a single chat of 6 tokens?

<details><summary>Answer</summary>

One chat of 3 tokens has the mask 1 0 0 / 1 1 0 / 1 1 1, with $1 + 2 + 3 = 6$ ones. The packed mask has two such blocks on its diagonal and 0
elsewhere: 12 ones. A single chat of 6 tokens has $1 + 2 + \dots + 6 = 21$ ones. The 9 missing cells are tokens of chat 2 looking at chat 1.

</details>

**Where it is used.**
[cnn: an MLP cannot see that two pixels are neighbours](https://github.com/aman1117/ml/blob/main/cnn/README.md#1-why-not-just-use-an-mlp-on-the-pixels) ·
[distributed: one matrix on several GPUs, by columns and by rows](https://github.com/aman1117/ml/blob/main/distributed/README.md#10-tensor-parallelism-megatron-lm) ·
[attention: masks as tables of 0 and 1](https://github.com/aman1117/ml/blob/main/attention/README.md#6-masking) ·
[finetuning: packed chats need a block-diagonal mask](https://github.com/aman1117/ml/blob/main/finetuning/README.md#packing) ·
[agents: adding about 14 rows instead of multiplying all 2,048](https://github.com/aman1117/ml/blob/main/agents/README.md#5-a-learned-piece-the-tool-router)

---

## Linear equations and inverses

**The question.** Four disks store two numbers $a$ and $b$, with some reserve. Disk 1 holds $a$, disk 2 holds $b$, disk 3 holds $a + b$, and disk 4
holds $a + 2b$. Two disks die. Does it matter *which* two? (An *erasure code* stores a little more than the data, so that some disks may die. Those in
`blob_storage` work like this, with bytes instead of ordinary numbers.)

**Small example.** The worst case first: disks 1 and 2 are dead, so neither number is stored directly any more. The other two disks say

$$a + b = 10 \qquad\qquad a + 2b = 17$$

Subtract the first equation from the second: $b = 7$. Put this into the first: $a = 3$. The data is back. The other five cases work too, so it does
not matter which two disks die.

Now a worse design: disk 4 holds $2a + 2b$. With the same two disks dead we know $a + b = 10$ and $2a + 2b = 20$. Subtract twice the first equation
from the second: $0 = 0$. The second equation only repeats the first. $a = 3$ and $b = 7$ fits, but $a = 4$ and $b = 6$ fits too. The data is lost,
although there are two equations for two unknowns.

**In symbols.** The unknowns usually stand in a column, so this lesson uses columns. Each row of the matrix says how one of the two living disks is
made:

```math
\underbrace{\begin{bmatrix} 1 & 1 \\ 1 & 2 \end{bmatrix}}_{G} \begin{bmatrix} a \\ b \end{bmatrix} = \begin{bmatrix} 10 \\ 17 \end{bmatrix}
\qquad\text{so}\qquad
\begin{bmatrix} a \\ b \end{bmatrix} = \underbrace{\begin{bmatrix} 2 & -1 \\ -1 & 1 \end{bmatrix}}_{G^{-1}} \begin{bmatrix} 10 \\ 17 \end{bmatrix} = \begin{bmatrix} 3 \\ 7 \end{bmatrix}
```

$G^{-1}$ ("G inverse") is the matrix that undoes $G$: $G^{-1} G = I$. A matrix that has an inverse is called **invertible**, one without is called
**singular**. For a $2 \times 2$ matrix a single number decides, the **determinant**:

```math
\det \begin{bmatrix} p & q \\ r & t \end{bmatrix} = pt - qr
\qquad\qquad
\begin{bmatrix} p & q \\ r & t \end{bmatrix}^{-1} = \frac{1}{pt - qr} \begin{bmatrix} t & -q \\ -r & p \end{bmatrix}
```

The good design has the determinant $1 \cdot 2 - 1 \cdot 1 = 1$, the bad one $1 \cdot 2 - 1 \cdot 2 = 0$.

![Two lines that cross, the same line twice, and a parallelogram that slides](images/equations.svg)

**What to look at:** each equation is a line, and a solution is a point on both lines. On the left they cross once. In the middle both equations are
the same line, so every point of it fits. On the right the blue shape becomes the orange one and then the green one, and the area never changes. Part
4 of the proof uses this.

**Why it is true** that a determinant other than 0 means exactly one solution.

1. *Elimination never changes the solutions.* You may multiply an equation by a number other than 0, add a multiple of one equation to another, or
   swap two equations. Each step can be undone by a step of the same kind. So no solution gets lost and no new one appears.
2. *Do it with letters.* The equations are $p a + q b = u$ and $r a + t b = v$. Take $t$ times the first minus $q$ times the second, and $b$
   disappears. Take $p$ times the second minus $r$ times the first, and $a$ disappears:

   $$(pt - qr) \cdot a = tu - qv \qquad\qquad (pt - qr) \cdot b = pv - ru$$

   If $pt - qr$ is not 0, divide by it: at most one solution is possible, and putting it into the equations shows that it fits. (These two lines *are*
   the formula for the inverse.) If $pt - qr = 0$, then $a = q$, $b = -p$ makes both left sides 0. You can add it to any solution and get another one.
   So there is never exactly one solution: there are infinitely many, or none at all (two parallel lines). (If $p$ and $q$ are both 0, use $a = t$,
   $b = -r$ instead. If all four numbers are 0, every $a$ and $b$ will do.)
3. *Bigger systems go the same way.* Clear the first column below the first row, then the second column below the second row, and so on. The numbers
   on the diagonal that you divide by are the **pivots**. If you find a 0 there, first swap in a lower row without a 0 in this column. If every column
   has one, you can read off the last unknown, then the one before it, and so on: exactly one solution. A column without a pivot leaves its unknown
   free. So with fewer equations than unknowns there is never exactly one solution. The determinant of a bigger square matrix is the product of its
   pivots, with a minus sign for every swap, and 0 if a pivot is missing.
4. *What the determinant measures.* The rows of a 2 × 2 matrix are the sides of a parallelogram. Adding a multiple of one row to the other slides one
   side along itself. The base and the height stay the same, so the **area** stays the same. In the picture $(3, 1)$ and $(1, 2)$ become $(3, 1)$ and
   $(0, 5/3)$, and then $(3, 0)$ and $(0, 5/3)$: a rectangle with the area $3 \cdot 5/3 = 5$. That is the product of the pivots, and it equals
   $3 \cdot 2 - 1 \cdot 1$. For a 3 × 3 matrix it is a volume. This is also why the order of the elimination steps does not matter: the area belongs
   to the matrix, not to the steps. Determinant 0 means that the parallelogram is flat. (A determinant can also be negative. Swap the two rows, and
   $5$ becomes $-5$. The area is the number without its sign.)

**The inverse by elimination.** Write $G$ and $I$ next to each other and eliminate until the left half is $I$. Then the right half is $G^{-1}$. This
is **Gauss-Jordan elimination**:

```math
\left[\begin{array}{rr|rr} 1 & 1 & 1 & 0 \\ 1 & 2 & 0 & 1 \end{array}\right]
\;\to\;
\left[\begin{array}{rr|rr} 1 & 1 & 1 & 0 \\ 0 & 1 & -1 & 1 \end{array}\right]
\;\to\;
\left[\begin{array}{rr|rr} 1 & 0 & 2 & -1 \\ 0 & 1 & -1 & 1 \end{array}\right]
```

It works because all steps together are one matrix $E$ that multiplies from the left: every step makes new rows as mixes of the old rows, and that is
what a factor on the left does. It turned $G$ into $I$, so $E G = I$ and $E$ is the inverse. The same steps turned $I$ into $E I = E$.

*The inverse works from both sides.* The reversed steps turn $I$ back into $G$, so the matrix of the reversed steps is $G$ itself. It undoes $E$, and
that means $G E = I$. And there is no second inverse. Suppose some $F$ has $F G = I$ for a square $G$. If $G x = 0$, then $x = F G x = 0$. So no
unknown is free, and elimination works. Then $F = F (G E) = (F G) E = E$.

**Any two of four.** An erasure code cuts the data into $k$ pieces (*shards*) and stores more than $k$ of them. It survives a loss if $k$ of the rows
that are left have a determinant other than 0. Determinants of smaller square pieces of a matrix are called its **minors**. Our four disks have the
rows $(1, 0)$, $(0, 1)$, $(1, 1)$ and $(1, 2)$. (The `blob_storage` module writes such a table as $[I ; C]$: the rows of $I$ keep the data itself, the
rows of $C$ are the reserve.) The six pairs have the determinants 1, 1, 2, −1, −1 and 1. None is 0, and that is why it does not matter which two disks
die.

**Careful.** *"To solve equations, compute the inverse and multiply."* For one right side that is more work and more rounding than elimination. The
inverse pays when the same matrix is used again and again: an erasure decoder inverts one small matrix and then uses it for millions of bytes. Also,
elimination subtracts, and subtracting two almost equal numbers loses digits
([Rounding errors that grow](../numerics/README.md#rounding-errors-that-grow)).

**Your turn.** A cluster has 9 CPUs. A task of user A needs 1 CPU and $2/9$ of the memory. A task of user B needs 3 CPUs and almost no memory. The
scheduler wants to use all CPUs, and it wants A's share of the memory to equal B's share of the CPUs: $2x/9 = y/3$ for $x$ tasks of A and $y$ tasks of
B. Find $x$ and $y$.

<details><summary>Answer</summary>

The equations are $x + 3y = 9$ and $2x/9 = y/3$. Multiply the second by 9: $2x = 3y$. Put this into the first: $x + 2x = 9$, so $x = 3$ and $y = 2$.
The determinant of $x + 3y = 9$, $2x - 3y = 0$ is $1 \cdot (-3) - 3 \cdot 2 = -9$, not 0, so this is the only solution.

</details>

**Where it is used.**
[blob storage: any k of n shards rebuild the data](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data) ·
[blob storage: a determinant decides which four losses can be repaired](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#6-local-reconstruction-codes-making-the-common-case-cheap) ·
[blob storage: the time until data is lost, one equation per state](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[cluster scheduler: a fair share as two equations](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#63-quotas-and-fairness-admission-then-drf)

---

## Independence and rank

**The question.** In the `attention` module the score of a pair uses a $128 \times 128$ matrix. That is 16,384 numbers, and practically none of them
is 0. But the README says that the matrix "can only react to 64 directions". How can half of a matrix be missing when all its numbers are there?

**Small example.** Three minutes of traffic:

| | requests | successes | failures |
|---|---|---|---|
| minute 1 | 3 | 2 | 1 |
| minute 2 | 5 | 3 | 2 |
| minute 3 | 8 | 5 | 3 |

Requests are successes plus failures, so column 1 is the sum of columns 2 and 3. Two columns are enough to know the whole table. Now look at the rows:
row 3 is the sum of rows 1 and 2, so two rows are enough as well. Is it chance that both answers are 2?

Now call the table $M$ and see it as a function, $x \to xM$. Whatever you put in, the first output is the sum of the other two. The output $(1, 0, 0)$
never comes out.

**In symbols.** Four words:

- A **mix** (the books say *linear combination*) of vectors is $c_1 v_1 + c_2 v_2 + \dots$ with any numbers $c_1, c_2, \dots$ All mixes together are
  what the vectors can **reach** (their *span*).
- Vectors are **independent** if none of them is a mix of the others. (The vector $(0, \dots, 0)$ never counts as independent: it is a mix with all
  numbers 0.)
- The **rank** of a matrix is the largest number of independent columns. For the table above it is 2.
- A **basis** is a set of independent vectors that reaches everything you want to describe: enough, and none too many.

To find the rank, eliminate and count the pivots. (The steps can be undone, so they do not change the rank.) Here two rows survive:

```math
\begin{bmatrix} 3 & 2 & 1 \\ 5 & 3 & 2 \\ 8 & 5 & 3 \end{bmatrix} \to
\begin{bmatrix} 3 & 2 & 1 \\ 0 & -\frac{1}{3} & \frac{1}{3} \\ 0 & -\frac{1}{3} & \frac{1}{3} \end{bmatrix} \to
\begin{bmatrix} 3 & 2 & 1 \\ 0 & -\frac{1}{3} & \frac{1}{3} \\ 0 & 0 & 0 \end{bmatrix}
```

And the rule that explains the question:

```math
\mathrm{rank}(AB) \le \min\big(\mathrm{rank}(A),\ \mathrm{rank}(B)\big)
```

"A product has at most the rank of its weakest factor."

![A grid of points after a matrix of rank 2 and after a matrix of rank 1](images/rank.svg)

**What to look at:** rank 2 tilts the grid but keeps all 25 points apart. Rank 1 pushes the whole plane onto one line, and points of the same colour
land on the same spot. Nobody can undo that: a square matrix has an inverse exactly when its rank is full.

**Why it is true.** Three steps.

*Step 1: from r vectors you can never mix more than r independent ones.* Take three mixes of only two vectors: $s_i = m_{i1} b_1 + m_{i2} b_2$ for
$i = 1, 2, 3$. We look for numbers $c_1, c_2, c_3$ with $c_1 s_1 + c_2 s_2 + c_3 s_3 = 0$. It is enough to make the total amount of $b_1$ and the
total amount of $b_2$ zero:

```math
c_1 m_{11} + c_2 m_{21} + c_3 m_{31} = 0 \qquad\qquad c_1 m_{12} + c_2 m_{22} + c_3 m_{32} = 0
```

These are 2 equations for 3 unknowns. There are at most 2 pivots, so at least one unknown is free. Set it to 1 and solve for the others. So one of the
three mixes can be written with the other two: they are not independent. The same works for $r + 1$ mixes of $r$ vectors. (It also follows that all
bases of the same space have the same number of vectors. That number is called its **dimension**.)

*Step 2: rows and columns give the same number.* Let $r$ be the largest number of independent columns, and put $r$ such columns side by side into a
thin table $C$. Every other column is a mix of them, or it would be one more independent column. (Could an *old* column be a mix that needs the new
one? No: solve for the new one, and it would be a mix of the old ones.) Write the numbers of these mixes into a table $R$. Then $M = CR$:

```math
\begin{bmatrix} 3 & 2 & 1 \\ 5 & 3 & 2 \\ 8 & 5 & 3 \end{bmatrix} = \begin{bmatrix} 2 & 1 \\ 3 & 2 \\ 5 & 3 \end{bmatrix} \begin{bmatrix} 1 & 1 & 0 \\ 1 & 0 & 1 \end{bmatrix}
```

Now read the same product by rows: every row of $M$ is a mix of the $r$ rows of $R$. By step 1, at most $r$ of them are independent. So there are
never more independent rows than columns. Flip the table and repeat the argument: never more columns than rows. So the two numbers are equal, and the
two answers in the example were no chance.

*Step 3: a product is not better than its factors.* Every row of $AB$ is a mix of the rows of $B$, and those are mixes of $\mathrm{rank}(B)$
independent rows. By step 1, the rank of $AB$ is at most $\mathrm{rank}(B)$. Every column of $AB$ is a mix of the columns of $A$, so the rank is at
most $\mathrm{rank}(A)$ too.

This answers the question. The $128 \times 128$ matrix is a product of the shapes $(128, 64)$ and $(64, 128)$. Everything that goes in must pass
through a list of 64 numbers in the middle, and what does not fit in there is gone. The big table may show 16,384 numbers, but its rank is at most 64.

**Three short consequences.**

- An invertible matrix never changes the rank. $\mathrm{rank}(AB) \le \mathrm{rank}(A)$, and because $A = (AB)B^{-1}$, also
  $\mathrm{rank}(A) \le \mathrm{rank}(AB)$.
- Tables side by side have at most the *sum* of their ranks: three blocks of rank 8 give at most 24. For two blocks it is exactly the sum if 0 is the
  only vector that both can reach.
- $k$ unknowns need $k$ independent equations. In an erasure code the $k$ surviving rows must have rank $k$.

**Careful.** *"No number is 0 and no two rows are equal, so the rank is full."* The traffic table is a counterexample. The opposite trap: measured
numbers always contain a little noise, and noise gives almost every table full rank. So in practice people ask how many directions are *large*. That
is the topic of [the singular value decomposition](../eigen_svd/README.md#the-singular-value-decomposition).

**Your turn.** Three numbers $a$, $b$, $c$ are stored on five disks: $a$, $b$, $c$, $a + b + c$ and $b + c$. Only disks 1, 4 and 5 survive. Three
equations, three unknowns: can you get the data back?

<details><summary>Answer</summary>

No. The rows are $(1, 0, 0)$, $(1, 1, 1)$ and $(0, 1, 1)$. The second is the sum of the other two, so the rank is only 2. You know $a$ and $b + c$,
but you cannot separate $b$ from $c$.

</details>

**Where it is used.**
[attention: what "low rank" means for a score](https://github.com/aman1117/ml/blob/main/attention/README.md#3-the-idea-of-attention) ·
[finetuning: how many directions a real fine-tune uses, and why three blocks of rank 8 give at most 24](https://github.com/aman1117/ml/blob/main/finetuning/README.md#is-a-full-fine-tunes-update-really-low-rank) ·
[blob storage: k independent shards rebuild the data](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data)

---

## Outer products and low-rank matrices

**The question.** A $4096 \times 4096$ weight matrix has 16.8 million numbers. LoRA changes all of them, but it trains and stores only 65,536 numbers.
How can so few numbers describe so many changes?

**Small example.** Build a table from two lists, like a multiplication table. Multiply every number of the column with every number of the row:

```math
\begin{bmatrix} 1 \\ 2 \\ 3 \end{bmatrix} \begin{bmatrix} 4 & 5 \end{bmatrix} = \begin{bmatrix} 4 & 5 \\ 8 & 10 \\ 12 & 15 \end{bmatrix}
```

Here 5 numbers describe 6. Two lists of 4,096 numbers describe 16.8 million. The price is that such a table is very regular: all rows are multiples of
$(4, 5)$, so its [rank](#independence-and-rank) is 1. For more freedom, add a second table of the same kind:

```math
\begin{bmatrix} 4 & 5 \\ 8 & 10 \\ 12 & 15 \end{bmatrix} + \begin{bmatrix} 1 \\ 0 \\ 1 \end{bmatrix} \begin{bmatrix} 1 & -1 \end{bmatrix} = \begin{bmatrix} 5 & 4 \\ 8 & 10 \\ 13 & 14 \end{bmatrix}
```

LoRA with rank 8 adds up 8 such tables.

![Two tables of rank 1 and their sum as a product of two thin matrices](images/outer.svg)

**What to look at:** follow the colours. The two columns stand side by side in $A$, the two rows lie under each other in $B$, and the ordinary product
$AB$ is the sum of the blue and the orange table.

**In symbols.** A column times a row is called an **outer product**. For two lists $u$ and $v$ it is written $u \otimes v$ (read: u outer v):

```math
(u \otimes v)_{ij} = u_i v_j
```

"The cell in row $i$ and column $j$ is number $i$ of $u$ times number $j$ of $v$." If $u$ and $v$ are columns, it is $u v^\top$; if they are rows, it
is $u^\top v$. (A row times a column, the other way round, gives a single number: the dot product, or *inner* product.) A product with $r$ in the
middle is a sum of $r$ outer products:

```math
A B = \sum_{k=1}^{r} (\text{column } k \text{ of } A) \otimes (\text{row } k \text{ of } B) \qquad\qquad A\text{: } (n, r) \quad B\text{: } (r, m)
```

It needs $r (n + m)$ numbers instead of $n \cdot m$. LoRA describes the change of a weight matrix like this: $\Delta W = \frac{\alpha}{r} A B$, where
$\alpha / r$ ("alpha over r") is a fixed scale. For $n = m = 4096$ and $r = 8$ that is $8 \cdot 8192 = 65{,}536$ numbers instead of
$4096^2 = 16{,}777{,}216$: 0.39%.

![A square next to two thin strips, and the share of numbers for different widths](images/lora.svg)

**What to look at:** on the left everything is drawn to scale for a small layer. On the right the saving grows with the width of the layer, because
$n \cdot m$ grows with the square of the width and $r (n + m)$ only in proportion to it.

**Why it is true.** The rule for products says that cell $(i, j)$ of $AB$ is $\sum_k A_{ik} B_{kj}$. Keep $k$ fixed and look at one term for all $i$
and $j$: it is number $i$ of column $k$ of $A$ times number $j$ of row $k$ of $B$. That is an outer product. Adding over $k$ gives the whole matrix.

So these are three names for the same thing: "rank at most $r$", "a product with $r$ in the middle" and "a sum of $r$ outer products". Such a product
has rank at most $r$ by the [rule for products](#independence-and-rank). And the other way round, a matrix of rank $r$ *is* such a product: that was
$M = CR$ in step 2 of the last lesson.

**Why gradients are outer products.** One example $x$ goes through $y = xW$. Let $g_j$ be the slope of the loss for output $j$. The weight $W_{ij}$
reaches the loss only through $y_j$, and there it is multiplied by $x_i$. So its slope is $x_i g_j$, for every pair of an input and an output. The
gradient of the whole matrix is $x \otimes g$, and a batch adds one such table per example. More in
[Gradient of a matrix product](../backprop/README.md#gradient-of-a-matrix-product).

**Ratings.** Give every member and every film $r$ numbers: how much the member likes action, how much action the film has, and so on. A rating is the
dot product of the two lists, so the whole table is $R \approx U V^\top$, with one row of $U$ per member and one row of $V$ per film. This is **matrix
factorisation**. It is only an approximation: real taste has more sides, and most ratings are missing.
[The best low-rank approximation](../eigen_svd/README.md#the-best-low-rank-approximation) shows which thin tables fit best.

**Careful.** *"LoRA can learn any change, it only takes longer."* No. With 8 in the middle the rank never gets above 8. The change $\Delta W = I$, for
example, adds every input to its own output. It needs the full rank 4,096, and no amount of training reaches it. LoRA works because useful changes
often need only a few directions. That is an observation, not a theorem. Run `./run matrices/low_rank` to see which tables a low rank can copy.

**Your turn.** A layer has 768 inputs and 3,072 outputs. How many numbers does LoRA with $r = 16$ train? Which share of the full matrix is that? How
many multiplications does one example need for $(xA)B$?

<details><summary>Answer</summary>

$16 \cdot (768 + 3072) = 61{,}440$ numbers. The full matrix has $768 \cdot 3072 = 2{,}359{,}296$, so it is 2.6%. The work for one example is
$768 \cdot 16 + 16 \cdot 3072 = 61{,}440$ multiplications too: every stored number is used once per example.

</details>

**Where it is used.**
[finetuning: LoRA](https://github.com/aman1117/ml/blob/main/finetuning/README.md#5-lora-the-low-rank-update) ·
[rnn: the gradient of a weight matrix as a sum of outer products](https://github.com/aman1117/ml/blob/main/rnn/README.md#3-training-loss-and-backpropagation-through-time-bptt) ·
[transformer: the slope of the softmax is a diagonal matrix minus an outer product](https://github.com/aman1117/ml/blob/main/transformer/README.md#why-divide-by-d_k) ·
[recommendations: user and item vectors from a table of who watched what](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#61-candidate-generation-two-tower--ann-collaborative-filtering-and-heuristics)

---

## Check any expression by its shapes

A shape is like a type in C++. The compiler does not check it for you, but you can do it with a pencil, before you run anything. The method works for
almost every line of matrix code in the `ml` repo:

1. **Write the shape under every name.** Use letters, not numbers: `B` texts in a batch, `T` tokens, `C` numbers per token.
2. **For `X @ Y`, look at the last two axes.** The last size of `X` must equal the second-to-last size of `Y`. Both disappear. The rows of `X` and the
   columns of `Y` stay. (A plain list is a row on the left and a column on the right, and its missing axis stays missing: `(N, C) @ (C,)` gives
   `(N,)`.)
3. **All axes before them are a stack.** Align them at the right. Each pair must be equal, or one of the two is 1 or missing.
4. **For `+ - * /`** align *all* axes at the right, with the same rule.
5. **A reshape** must keep the number of values. A transpose or `permute` keeps the sizes and changes their order.
6. **The result** must have the shape that you need next.

**Example:** `x @ W_qkv` with the shapes `(B, T, C) @ (C, 3C)`. The last two axes are `(T, C)` and `(C, 3C)`. The inner sizes are `C` and `C`. They
fit and disappear, and `(T, 3C)` stays. The stack is `B` on the left and nothing on the right. So the result is `(B, T, 3C)`: three lists of `C`
numbers per token, for the query, the key and the value.

![Attention as a chain of shapes](images/shapes.svg)

**What to look at:** the whole attention layer, one operation per arrow. The red text says what happens to the sizes. `nh` is the number of heads and
`hs` the size of a head, so `nh` times `hs` is `C`.

**A size of 1 saves a copy.** LLaMA lets `g` query heads share one key head. The scores are `(B, kv, g, T, hs) @ (B, kv, 1, hs, T)`. The inner sizes
`hs` disappear, the 1 is repeated `g` times, and the result is `(B, kv, g, T, T)`. The keys are stored only once.

**It also works backwards.** You forgot the formula for the gradient of $Z = XW$? It must have the shape of $W$, (inputs, outputs). You have $X$ with
(examples, inputs) and $dZ$ with (examples, outputs). Only $X^\top dZ$ gives the right shape.

**What the shapes can't tell you.** If a line is right, its shapes fit. The [converse](../logic_proof/README.md#and-or-not-if-then) is false: shapes
can fit and the line is still wrong. The [two heads](#transpose-reshape-and-broadcasting) above are an example. A forgotten transpose of a square
matrix is another. So test your code with sizes that are all different, for example `B = 2`, `T = 5`, `C = 12` and 3 heads. Then a mix-up cannot hide
behind two equal numbers.

Let the program check a line for you. It knows the rules above and suggests a repair:

```bash
./run matrices/shapes "(B, T, C) @ (C, 3C)"
./run matrices/shapes "(N, D) - (N,)"
./run matrices/shapes "(B, T, C) @ (C, 4C)" --sizes "B=16 T=32 C=64"
```

**Where it is used.**
[transformer: a table with every shape of the model](https://github.com/aman1117/ml/blob/main/transformer/README.md#6-shapes-and-parameter-count) ·
[mlp: the shape trick for gradients](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) ·
[llama: one key head for several query heads](https://github.com/aman1117/ml/blob/main/llama/README.md#5-grouped-query-attention-and-the-kv-cache)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The order of a product does not matter." | Stretch and turn: the F is 4 high or 6 long. | The order of the matrices is the order of the steps. |
| "`A * B` multiplies matrices." | It multiplies cell by cell. | Use `matmul(A, B)`, in Python `A @ B`. |
| "Reshape to $(3, 2)$ is the transpose." | 1 2 / 3 4 / 5 6 is not 1 4 / 2 5 / 3 6. | Reshape keeps the reading order, transpose changes it. |
| "To flip $AB$, flip both factors: $A^\top B^\top$." | The shapes usually don't even fit. | The order turns around: $B^\top A^\top$. |
| "Two equations for two unknowns: solved." | $a + b = 10$ and $2a + 2b = 20$ say the same. | The equations must be independent: determinant not 0. |
| "A table without zeros has full rank." | Requests = successes + failures. | Count independent rows or columns. |
| "Twice the input of a layer gives twice the output." | The bias does not double. | $xW + b$ is affine, only $xW$ is linear. |
| "The shapes fit, so the code is right." | The wrong heads have the right shape. | Fitting shapes are necessary, not sufficient. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A box answers $f(0, 0) = 2$, $f(1, 0) = 5$ and $f(0, 1) = 1$, and it computes $xW + b$. So $b = 2$, the first weight
is $5 - 2 = 3$ and the second is $1 - 2 = -1$. What is $f(4, 2)$?

<details><summary>Answer</summary>

$4 \cdot 3 + 2 \cdot (-1) + 2 = 12$.

</details>

**2.** *(Finish the last two steps.)* $x$ has the shape $(1, 1000)$, $A$ has $(1000, 10)$ and $B$ has $(10, 1000)$. For $(xA)B$ the first product
needs $1000 \cdot 10 = 10{,}000$ multiplications. The second needs … , so together it is … . If $AB$ is already computed, $x(AB)$ needs … .

<details><summary>Answer</summary>

The second product needs $10 \cdot 1000 = 10{,}000$, together 20,000. With the ready matrix it is $1000 \cdot 1000 = 1{,}000{,}000$, 50 times more.

</details>

**3.** Your code says `scores = matmul(q, k)`, and both arrays have the shape `(B, nh, T, hs)`. It stops with an error about the shapes. What is
missing, and which shape do you expect?

<details><summary>Answer</summary>

The inner sizes are `hs` and `T`. A score is a dot product of `hs` numbers, so `hs` must meet `hs`. Swap the last two axes of `k`:
`(B, nh, T, hs) @ (B, nh, hs, T)` gives `(B, nh, T, T)`, one score per pair of tokens. (If `T` and `hs` happen to be equal, there is no error message,
only wrong scores.)

</details>

**4.** *(Needs [Choices: combinations](../counting/README.md#choices-combinations).)* A code stores 4 data shards on 6 disks, and it should survive
every loss of 2 disks. How many determinants must be different from 0?

<details><summary>Answer</summary>

One for each way to choose the 4 surviving disks out of 6: $\binom{6}{4} = \binom{6}{2} = 15$. Each choice gives a $4 \times 4$ matrix that must be
invertible.

</details>

**5.** Three disks hold $a + b$, $a - b$ and $2a$. One disk dies. Can you always get $a$ and $b$ back?

<details><summary>Answer</summary>

Yes. The rows are $(1, 1)$, $(1, -1)$ and $(2, 0)$. The three pairs have the determinants $-1 - 1 = -2$, $0 - 2 = -2$ and $0 + 2 = 2$, never 0. All
three rows together are dependent ($2a$ is the sum of the other two). That is exactly the reserve.

</details>

**6.** *(Needs [Units and conversions](../units/README.md#units-and-conversions).)* A model keeps a tensor of the shape `(2, 80, 8, 128)` for every
token of a chat, with 2 bytes per number. How much memory does a chat of 4,000 tokens need?

<details><summary>Answer</summary>

$2 \cdot 80 \cdot 8 \cdot 128 = 163{,}840$ numbers, times 2 bytes is 327,680 bytes per token. Times 4,000 tokens: 1,310,720,000 bytes, about 1.31 GB
for one chat.

</details>

**7.** *(Needs [Exponents](../exponents_logs/README.md#exponents).)* An RNN without its $\tanh$ multiplies its memory in every step by
$W = 0.9 \cdot Q$, where $Q$ is orthogonal. How long is the memory vector after 50 steps, compared with the start?

<details><summary>Answer</summary>

$Q$ keeps every length, so each step multiplies the length by exactly 0.9. After 50 steps: $0.9^{50} \approx 0.005$, that is 0.5% of the start. With
1.1 instead of 0.9 it would be $1.1^{50} \approx 117$ times as long.

</details>

**8.** A monitoring table has the columns requests $r$, successes $s$, failures $f = r - s$, total cost $2s + 5f$ and failure rate $f / r$. How many
columns must you store if you may rebuild the others only by scaling and adding columns?

<details><summary>Answer</summary>

Three. $r$ and $s$ give $f$ and the cost, because these are mixes with fixed numbers. The rate divides one column by another. That is not a mix, so it
counts as a new independent column. (Of course a program could compute it. Rank only knows scaling and adding.)

</details>

**9.** In a paper you read $h_t = W_{xh} x_t + W_{hh} h_{t-1}$, with 44 inputs and a memory of 100 numbers, both as columns. Which shapes do the two
matrices have? Write the same step for rows.

<details><summary>Answer</summary>

The output has 100 numbers, so $W_{xh}$ is $(100, 44)$ and $W_{hh}$ is $(100, 100)$. For rows, flip every matrix and turn the order around:
$h_t = x_t W_{xh}^\top + h_{t-1} W_{hh}^\top$. The flipped matrices have the shapes $(44, 100)$ and $(100, 100)$.

</details>

**10.** The gradient of a weight matrix with 768 inputs and 768 outputs is computed from a batch of 32 examples (one row per example). What is the
largest rank it can have?

<details><summary>Answer</summary>

At most 32. Each example adds one outer product, a table of rank 1, and 32 such tables give at most rank 32. As a product: $X^\top dZ$ has the shapes
$(768, 32)(32, 768)$, with 32 in the middle.

</details>

**11.** *(Explain it.)* A friend says: "Matrix multiplication is a strange rule that somebody invented." Answer in three sentences.

<details><summary>One possible answer</summary>

A matrix is a function, and row $i$ says what the function does to the $i$-th test input. The product of two matrices is the matrix of "first one
function, then the other". If you follow each test input through both functions, you get exactly the rule "row times column", so there is no other
choice.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is a matrix, if it is more than a table?</summary>

A function from lists to lists that respects adding and scaling. Such a function is known completely when you know what it does to the basis vectors,
and these answers are the rows of the table (the columns, if vectors are written as columns).

</details>

<details><summary>2. Why are two linear layers without an activation no better than one?</summary>

$(xW_1)W_2 = x(W_1 W_2)$: one function after the other is again linear, so a single matrix does the same. With biases it stays affine. Only a bend
between the layers makes depth useful.

</details>

<details><summary>3. (xA)B or x(AB): what is equal and what is not?</summary>

The result is equal, up to rounding. The work is not. With a narrow middle (LoRA: 4096, 8, 4096) the first way needs 65,536 multiplications per
example and the second 16.8 million. For serving, the adapter is often merged: then $W_0 + \Delta W$ is one matrix of the old size and costs nothing
extra.

</details>

<details><summary>4. What does Q Kᵀ compute, which shape does it have, and why is K flipped?</summary>

$Q$ is $(n, d)$ and $K$ is $(m, d)$, one query or key per row. $QK^\top$ is $(n, m)$, and cell $(i, j)$ is the dot product of query $i$ and key $j$.
The flip puts the keys into columns, so that "row times column" is "query times key" and the two sizes $d$ meet in the middle.

</details>

<details><summary>5. What is the difference between reshape and transpose? Give a bug that no error message shows.</summary>

Reshape keeps the numbers in the same order and only cuts the line at other places. Transpose changes the order. A direct reshape of `(B, T, C)` to
`(B, nh, T, hs)` gives the right shape, but every head gets whole tokens instead of a piece of each token. Right: reshape to `(B, T, nh, hs)`, then
swap the two axes in the middle.

</details>

<details><summary>6. When do k surviving shards give back the data?</summary>

When their $k$ rows of the generator matrix are independent: rank $k$, or determinant not 0. Then the $k \times k$ matrix has an inverse, and the data
is the inverse times the surviving shards. A good code (called MDS) guarantees this for every choice of $k$ shards.

</details>

<details><summary>7. What does "rank 8" mean in LoRA, and what is the risk?</summary>

The change of the weights is a product with 8 numbers in the middle, or a sum of 8 outer products. It needs $8(n + m)$ numbers instead of $nm$. The
risk: a change that needs more than 8 directions cannot be learned, however long you train.

</details>

<details><summary>8. How do you split one matrix product over two GPUs, and what must be sent?</summary>

By columns of the weights: each GPU needs the whole input and finishes half of the outputs, so nothing has to be added. By rows: each GPU needs half
of the input and gets a partial sum of every output, and the partial sums must be added with an all-reduce. Megatron splits the first matrix of an MLP
by columns and the second by rows. Then the halves fit together, and the forward pass needs only one all-reduce.

</details>

<details><summary>9. A paper writes W x, the code writes x W. Is one of them wrong?</summary>

No. The paper uses columns, the code rows. $(Wx)^\top = x^\top W^\top$, so the code stores the flipped matrix, and a chain of steps reads from left to
right instead of from right to left.

</details>

## Resources

- 3Blue1Brown, [Linear transformations and matrices](https://www.3blue1brown.com/lessons/linear-transformations/) and
  [Matrix multiplication as composition](https://www.3blue1brown.com/lessons/matrix-multiplication/): the first two lessons as moving pictures. He
  uses columns, so his basis vectors go to the *columns* and he reads products from right to left.
- [Interactive Linear Algebra](https://textbooks.math.gatech.edu/ila/) by Dan Margalit and Joseph Rabinoff: a free textbook with pictures that you can
  move. Good for more about elimination, independence and rank.
- Gilbert Strang, [A 2020 Vision of Linear Algebra](https://ocw.mit.edu/courses/res-18-010-a-2020-vision-of-linear-algebra-spring-2020/) (MIT): short
  videos. "Elimination and Factorization A = CR" explains the factorisation that our lesson on rank uses.
- NumPy, [Broadcasting](https://numpy.org/doc/stable/user/basics.broadcasting.html): the official rule with many small examples. PyTorch uses the same
  rule.
- Next in this repo: [Inside a matrix](../eigen_svd/README.md) (what happens when a matrix is applied again and again) and
  [Gradients and backpropagation](../backprop/README.md).
