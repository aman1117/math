# Vectors: a list and an arrow

A vector is a list of numbers. It is also an arrow. The code sees the list, and you picture the arrow. The free CPU and memory of a machine,
the weights of a neuron, the word counts of a text, all gradients of a network, the 768 numbers that stand for a text (its *embedding*): all
of them are vectors. This module shows both views side by side all the time, because a question that is hard in one view is often easy in the
other.

**After this module** you can measure how long a vector is and how far apart two vectors are, say in plain words what a dot product means,
prove it, and explain why 1,000 dimensions are so different from the two on your paper.

**Before you start:** you need subscripts such as $x_i$
([Letters, subscripts and decorations](../notation/README.md#letters-subscripts-and-decorations)), the $\Sigma$ sign
([Sums and products](../notation/README.md#sums-and-products)) and square roots. Quick test: if $\sum_{i=1}^{2} w_i x_i = 11$ for
$w = (1, 2)$ and $x = (3, 4)$ makes sense to you, you are ready. Only the last lesson needs a little more: the idea of a
[standard deviation](../expectation/README.md#standard-deviation).

## In this module

| Lesson | The question it answers |
|---|---|
| [Vectors](#vectors) | How do I calculate with a whole list of numbers as one thing? |
| [Length and distance](#length-and-distance) | How large is a step with a million numbers, and how far apart are two texts? |
| [The dot product](#the-dot-product) | Which machine fits this task? Why does "multiply and add" measure similarity? |
| [Angles and cosine similarity](#angles-and-cosine-similarity) | How do I compare two texts if one is much longer? |
| [Projection](#projection) | Which part of an arrow goes in a given direction, and what is left? |
| [High dimensions](#high-dimensions) | What changes when a vector has 1,000 entries and not 2? |

| File | What it shows |
|---|---|
| `arrows_visual.cpp` | **Step by step in your terminal:** the list on the left, the arrow on the right. Add, measure, compare, turn and split arrows. Press Enter for each step. |
| `search.cpp` | A tiny search engine. Change the query, or paste a text ten times, and compare dot product, distance and cosine. |
| `high_dimensions.cpp` | **Predict, then measure:** angles and distances of random vectors in 2, 10, 100 and 1,000 dimensions. |
| `random_vectors.hpp` | The random arrows and points behind the last lesson. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module vectors`). |
| `vectors_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read a lesson, cover the text, and do its *Your turn*. Run `./run vectors/arrows_visual` after the lesson on
projection. Start the last lesson with a guess, on paper. Do the [mixed practice](#mixed-practice) on another day.

**The whole module in one table.** Every idea exists twice:

| You want to | With the list, the code does this | With the arrow, you see this |
|---|---|---|
| [add](#vectors) two vectors | add entry by entry | walk along one arrow, then along the other |
| [multiply](#vectors) by 3 | multiply every entry by 3 | the same direction, 3 times as long |
| [measure](#length-and-distance) the size | square, add, take the root | how long the arrow is |
| [compare](#the-dot-product) two vectors | multiply in pairs, add | how far they point the same way |
| [compare only the directions](#angles-and-cosine-similarity) | the same, divided by both lengths | the angle between them |
| [split](#projection) a vector | one dot product and one subtraction | the shadow on a line, and the rest |

---

## Vectors

**The question.** A machine has 10 CPUs and 24 GiB of memory free. Two kinds of tasks are waiting. A web task needs 2 CPUs and 2 GiB, a
cache task needs 1 CPU and 8 GiB. How many of each fill the machine completely, so that nothing is left over? Try to guess the mix.

**Small example.** Write every need as a list of two numbers, always in the same order: first CPUs, then GiB. So a web task is $(2, 2)$, a
cache task is $(1, 8)$ and the free space is $(10, 24)$.

- Only web tasks: 5 of them use all 10 CPUs. 14 GiB are left, and nobody can use them without a CPU.
- Only cache tasks: 3 of them use all 24 GiB. 7 CPUs are left.
- 4 web tasks and 2 cache tasks:

  $$4 \cdot (2, 2) + 2 \cdot (1, 8) = (8, 8) + (2, 16) = (10, 24)$$

Nothing is left. The calculation went entry by entry: CPUs were never mixed with GiB.

![Two tasks and the free space of a machine, as lists on the left and as arrows on the right](images/fill_the_machine.svg)

**What to look at:** the same calculation twice. On the left, each row is an ordinary sum. On the right, a task is an arrow (CPUs to the
right, GiB up), and placing a task means to continue at the tip of the last arrow. Only the right mix ends in the corner.

**In symbols.** A **vector** $x = (x_1, x_2, \dots, x_n)$ is a list of $n$ numbers in a fixed order. Each number is an **entry**, and $n$ is
the **dimension**. Books write this as $x \in \mathbb{R}^n$ (read: x is in R n), which means exactly "a list of n real numbers". Here
$n = 2$. An embedding of a text has $n = 768$, for example. There are two operations:

```math
x + y = (x_1 + y_1, \dots, x_n + y_n) \qquad c\,x = (c\,x_1, \dots, c\,x_n)
```

Use both, and you get a **linear combination** (also called a *weighted sum*) of the vectors $v_1, \dots, v_k$:

```math
y = c_1 v_1 + c_2 v_2 + \dots + c_k v_k
```

"Multiply each vector by its own number, then add them all up." The numbers $c_1, \dots, c_k$ are called **weights**. In the example,
$v_1 = (2, 2)$ has the weight $c_1 = 4$ and $v_2 = (1, 8)$ has the weight $c_2 = 2$. A table of numbers is added in the same way, cell by
cell. That is how the
[Count-Min sketches](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch) of two
servers are merged.

**Why it is true** that the list and the arrow always agree:

1. Start at zero and walk along $x$, then along $y$. Steps to the right only add up with steps to the right: $x_1 + y_1$. Steps up only add
   up with steps up: $x_2 + y_2$. So you arrive exactly at the point that the list $x + y$ names.
2. Numbers can be added in any order: $x_1 + y_1 = y_1 + x_1$. So if you walk along $y$ first and then along $x$, you arrive at the same
   point.
3. Take a positive number $c$. The arrow $c\thinspace x$ goes $c$ times as far to the right and $c$ times as far up. That is the same
   picture, only $c$ times as large, so the arrow still points in the same direction. With a negative $c$, right becomes left and up becomes
   down: it points the opposite way. (With $c = 0$ no arrow is left.)

No step needed $n = 2$. With three numbers you also walk forward. With 768 numbers nobody can draw the arrow, but every entry is still added
on its own. So a rule that we prove from the entries is true in every dimension. The picture in your head is a different matter: the
[last lesson](#high-dimensions) shows where it is wrong.

You can subtract, too. The difference $y - x$ is the arrow from the tip of $x$ to the tip of $y$, because $x + (y - x) = y$.

**One-hot vectors: a choice, written as a vector.** How does a program write "the word is *dog*"? With a 1 in the place of the word and a 0
everywhere else. For three words: cat is $(1, 0, 0)$, dog is $(0, 1, 0)$, fish is $(0, 0, 1)$. These are **one-hot** vectors. Books write
$e_1, e_2, e_3$ and call them *standard basis vectors*. Two facts make them useful:

- Every list is a linear combination of them: $(5, 0, 7) = 5 e_1 + 0 e_2 + 7 e_3$.
- As weights, they pick. Take a table with one row per word and use $(0, 1, 0)$ as weights of the rows: 0 · row 1 + 1 · row 2 + 0 · row 3 =
  row 2. So "multiply the one-hot vector by the table" and "look up a row" are the same calculation. Programs look up, because it is
  cheaper. In a language model the row is called the **embedding** of the word.

![A one-hot vector picks a row of a table; three one-hot arrows; three learned arrows](images/one_hot.svg)

**What to look at:** left, every row except one is multiplied by 0. In the middle, each word has its own direction, and all words are
equally far apart: a one-hot vector knows nothing about meaning. Right, the rows of the table. They are learned, so similar words can get
similar arrows.

**Two more words you will meet.**

- **Concatenation** writes one vector below the other: $[x; y]$ for $x = (1, 2)$ and $y = (7, 8, 9)$ is $(1, 2, 7, 8, 9)$. Nothing is added.
  The dimensions add up: 2 + 3 = 5.
- A function works **entry by entry** (or *coordinate-wise*) if every result needs only its own entry. ReLU does: it replaces every negative
  number by 0, so $(3, -1, 2)$ becomes $(3, 0, 2)$. Then four machines can each take a quarter of the list, and together they get exactly the
  same result as one machine.

**Careful.** *"I can use the number of the word: cat = 1, dog = 2, fish = 3."* Then a dog would be the average of a cat and a fish, because
$(1 + 3) / 2 = 2$. An id is a name, not an amount. One-hot vectors don't make this claim.

**Your turn.** Another machine has 14 CPUs and 28 GiB free. You place 3 web tasks and 1 cache task. What is left? Can you see from the
answer how to fill the machine completely?

<details><summary>Answer</summary>

$(14, 28) - 3 \cdot (2, 2) - 1 \cdot (1, 8) = (14 - 6 - 1, 28 - 6 - 8) = (7, 14)$. This is exactly half of the machine. So the same tasks
once more fill it: 6 web tasks and 2 cache tasks.

</details>

**Where it is used.**
[cluster scheduler: machines and tasks as vectors](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#61-multi-dimensional-bin-packing-and-scoring) ·
[transformer: "what the token is" plus "where it is"](https://github.com/aman1117/ml/blob/main/transformer/README.md#2-from-characters-to-vectors-token-and-position-embeddings) ·
[lstm: the gates read two vectors, one written below the other](https://github.com/aman1117/ml/blob/main/lstm/README.md#3-the-lstm-equations) ·
[distributed: every GPU updates its own slice of the weights](https://github.com/aman1117/ml/blob/main/distributed/README.md#9-zero-and-fsdp-shard-the-model-states) ·
[recommendations: several predictions become one value](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#62-multi-stage-ranking-re-ranking-and-the-latency-budget)

---

## Length and distance

**The question.** In every training step, a network gets one number per weight that says how to change it. Together these millions of
numbers are the *gradient*. Now and then such a step is far too large and ruins the model. So the program looks at *one* number, the size of
the whole step, and shortens the step if this number is above a limit. Take a tiny network with two weights and the gradient $(3, 4)$. How
large is this step: 7, 5 or 4?

**Small example.** All three answers are in use, because they answer different questions:

- $3 + 4 = 7$: how much changes in total? This is also the way of a taxi that drives 3 blocks east and 4 blocks north.
- $\sqrt{3^2 + 4^2} = \sqrt{25} = 5$: how long is the arrow? This is the way of a bird.
- $4$: how much does the entry with the largest change move?

If nobody says which one, the length is meant: 5. To shorten the step to the limit 1, divide every entry by 5. The result is $(0.6, 0.8)$.
Its length is $\sqrt{0.36 + 0.64} = 1$, and it still points in the same direction.

For the **distance** between two points, subtract first and then measure. From $(1, 1)$ to $(4, 5)$ the difference is $(3, 4)$, so the
distance is 5.

![Three calculations with the list (3, 4), the arrow, and all arrows of size 1](images/norms.svg)

**What to look at:** left, three calculations with the same list. In the middle, what they measure. Right, all arrows that have the size 1:
a diamond for the total, a circle for the length, a square for the largest entry. Follow the dashed line. It reaches the diamond first and
the square last.

**In symbols.** The double bars are read "the norm of x". *Norm* is another word for size.

| Name | Formula | For $(3, -4)$ | It answers |
|---|---|---|---|
| Euclidean norm, L2, **length** | $\lVert x \rVert = \sqrt{x_1^2 + x_2^2 + \dots + x_n^2}$ | 5 | How long is the arrow? |
| Manhattan norm, L1 | $\lVert x \rVert_1 = \lvert x_1 \rvert + \lvert x_2 \rvert + \dots + \lvert x_n \rvert$ | 7 | How much in total? |
| maximum norm, L∞ ("L infinity") | $\lVert x \rVert_\infty = \max_i \lvert x_i \rvert$ | 4 | How bad is the worst entry? |

The distance between $x$ and $y$ is $\lVert x - y \rVert$. With the L1 norm it is called the *Manhattan distance*, the way of the taxi. All
points with a distance of at most $r$ from a query form a circle around it (a ball in three or more dimensions), and to find them is a
*radius query*. For a table of numbers, the double bars in the two repos mean the same: read the table as one long vector. (Some books mean
[another size](../eigen_svd/README.md#the-singular-value-decomposition) there.)

A vector of length 1 is a **unit vector**. You get one from every vector except $(0, \dots, 0)$ by **normalising**, that is by dividing by
the length: $\hat{x} = x / \lVert x \rVert$ (read: x hat). This works because a factor goes straight through. Multiply every entry by $c$,
and every square is multiplied by $c^2$, so the length is multiplied by $\lvert c \rvert$.

**Why it is true** that the root of the squares is the length. First for two numbers, then for as many as you like.

*Two numbers: Pythagoras.* Put four copies of the triangle with the short sides 3 and 4 into the corners of a square with the side 7. The
hole in the middle has four equal sides, the long sides of the triangles. Call their length $c$. The hole is a square, too: at each of its
corners two triangles take away one small angle each, and the two small angles of a right-angled triangle are 90° together. So 90° of the
straight 180° are left. Now count the area of the large square in two ways:

```math
7^2 = 4 \cdot \frac{3 \cdot 4}{2} + c^2 \quad\Rightarrow\quad 49 = 24 + c^2 \quad\Rightarrow\quad c^2 = 25 = 3^2 + 4^2
```

With letters: $(a + b)^2 = 2ab + c^2$. Multiply out the left side: $a^2 + 2ab + b^2 = 2ab + c^2$. Subtract $2ab$ on both sides, and
$a^2 + b^2 = c^2$ is left.

![Four triangles in a square, and an arrow in a tall box](images/pythagoras.svg)

**What to look at:** left, the area counted in two ways. Right, the arrow (3, 4, 12). The green line on the floor is 5 long. Together with
the green line that goes straight up it makes a second right-angled triangle, and the arrow is its long side.

*Three numbers.* The arrow $(3, 4, 12)$ goes 3 and 4 along the floor and 12 up. Its shadow on the floor has the length 5. "Up" is at a right
angle to every line on the floor, so Pythagoras works again, now with 5 and 12: $\sqrt{5^2 + 12^2} = \sqrt{3^2 + 4^2 + 12^2} = 13$.

*And so on.* Every further number goes at a right angle to everything before it. So it adds one more square under the same root. In more
than three dimensions nobody can check this with a ruler. There the formula is our *definition* of length, and it is a good one, because the
same step works every time.

**Which size is the largest?** Always: largest entry ≤ length ≤ total.

- Square the total: $(\lvert x_1 \rvert + \lvert x_2 \rvert)^2 = x_1^2 + x_2^2 + 2 \lvert x_1 \rvert \lvert x_2 \rvert$. More entries give
  more mixed terms like the last one. None of them is negative, so the total is at least the length.
- The square of the largest entry is only one of the terms under the root. So the length is at least the largest entry.

If only one entry is not 0, all three are equal. If all $n$ entries are equal, the total is $\sqrt{n}$ times the length: $(5, 5, 5, 5)$ has
the total 20 and the length 10. That is why it matters that the error of a Count-Min sketch grows with the total of all counts, and the
error of a Count sketch only with their length.

**Careful.** *"Every entry is tiny, so the vector is short."* One million gradients of 0.01 each have the length
$\sqrt{1{,}000{,}000 \cdot 0.01^2} = \sqrt{100} = 10$. In general, $n$ entries of size $s$ make the length $s \sqrt{n}$. To compare vectors
of different dimensions, divide the length by $\sqrt{n}$. This gives the root of the average square.
[RMSNorm](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm) brings it to 1, so a token with 64 entries then has the length
$\sqrt{64} = 8$. (After that, the layer multiplies every entry by a learned number.) The
[standard deviation](../expectation/README.md#standard-deviation) is the same root, taken of the distances from the mean.

**Your turn.** The gradient is $(2, -6, 3)$ and the limit for its length is 1. Compute all three sizes and the shortened gradient.

<details><summary>Answer</summary>

Total: 2 + 6 + 3 = 11. Length: $\sqrt{4 + 36 + 9} = \sqrt{49} = 7$. Largest entry: 6. The length is above the limit, so divide by 7:
$(2/7, -6/7, 3/7) \approx (0.29, -0.86, 0.43)$.

</details>

**Where it is used.**
[rnn: shorten a gradient that is too long](https://github.com/aman1117/ml/blob/main/rnn/README.md#gradient-clipping) ·
[search: "the closest vector" is Pythagoras with 768 squares](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#82-vector-search-why-exact-k-nn-does-not-scale) ·
[probabilistic: errors that grow with the total or with the length](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch) ·
[distributed: "the same gradients", measured by the largest difference](https://github.com/aman1117/ml/blob/main/distributed/README.md#6-gradient-accumulation) ·
[training platform: a gradient of unusual length points to a broken GPU](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#64-failure-detection-automatic-restart-stragglers-and-bad-gpus)

---

## The dot product

**The question.** A task needs 2 tenths of a machine's CPU and 1 tenth of its memory. Machine A has 6 tenths of its CPU and 2 tenths of its
memory free. Machine B has it the other way round: 2 and 6. Both have 8 tenths free, and the task fits into both. Which machine should take
it? And which *single number* would tell a program?

**Small example.** As vectors: the task is $t = (2, 1)$, the machines are $A = (6, 2)$ and $B = (2, 6)$. Multiply in pairs and add:

- Machine A: $2 \cdot 6 + 1 \cdot 2 = 12 + 2 = 14$
- Machine B: $2 \cdot 2 + 1 \cdot 6 = 4 + 6 = 10$

A has the higher score, and A is the right choice. After the task, A has $(4, 1)$ left. B would have $(0, 5)$ left: half of its memory is
free, but no CPU to use it.

![Multiply in pairs and add for two machines, and the three arrows](images/dot_product.svg)

**What to look at:** left, the calculation. Right, the task points almost in the same direction as A. Both machines have equally long
arrows, so only the direction can make the difference. The dashed lines connect the tips: the tip of the task is closer to the tip of A.

**In symbols.** For two vectors $a$ and $b$ with $n$ entries each:

```math
a \cdot b = \sum_{i=1}^{n} a_i b_i = a_1 b_1 + a_2 b_2 + \dots + a_n b_n
```

"a dot b: multiply in pairs, add everything up." The result is one number, not a vector. Papers also write $a^\top b$ (read: a transposed b)
or $\langle a, b \rangle$. In C++ it is a loop:

```cpp
double s = 0;
for (std::size_t i = 0; i < a.size(); ++i) s += a[i] * b[i];
```

It costs $n$ multiplications and about as many additions.

Three rules follow directly from the sum. The order does not matter: $a \cdot b = b \cdot a$. Sums and factors go through:
$a \cdot (3b + c) = 3 (a \cdot b) + a \cdot c$ holds for all vectors. And a vector with itself gives its squared length:
$a \cdot a = \lVert a \rVert^2$.

The same sum has many jobs:

| Job | $a$ | $b$ | The result |
|---|---|---|---|
| a bill | prices | amounts | what you pay |
| a **neuron** | weights $(0.5, 0.5, 0.5)$ | inputs $(1, 2, 3)$ | 3. Add the bias 1 (a fixed number), and the neuron gives $w \cdot x + b = 4$ |
| a filter in a CNN | 9 weights | 9 pixels | how much the picture looks like the filter here |
| search, attention | a query | a key | how well the two fit |

**Why it is true** that the dot product measures how well two arrows are aligned. Look at their *tips*. If two arrows of fixed lengths point
the same way, their tips are close together. If they point in different directions, the tips are far apart. So let us calculate the distance
between the tips from the lists.

1. One entry. Multiply out the square: $(a_i - b_i)^2 = a_i^2 + b_i^2 - 2 a_i b_i$.
2. Add this up over all entries. The first terms give the squared length of $a$, the second ones that of $b$, and the last ones the dot
   product:

   $$\lVert a - b \rVert^2 = \lVert a \rVert^2 + \lVert b \rVert^2 - 2 (a \cdot b)$$

3. Test it. Task and A: $5 + 40 - 2 \cdot 14 = 17$, and directly $(2 - 6)^2 + (1 - 2)^2 = 16 + 1 = 17$. Task and B:
   $5 + 40 - 2 \cdot 10 = 25$, and directly $(2 - 2)^2 + (1 - 6)^2 = 0 + 25 = 25$.
4. Read it. When an arrow turns, its length stays the same. So on the right side only $a \cdot b$ can change, and it has a minus sign. **The
   larger the dot product, the closer the tips.** That is what "aligned" means.

Where is zero? At a right angle, Pythagoras says $\lVert a - b \rVert^2 = \lVert a \rVert^2 + \lVert b \rVert^2$. Compare this with step 2:
the dot product must be 0. Now turn the arrows towards each other. The tips come closer, and the dot product becomes positive. Turn them
away from each other, and it becomes negative.

| $a \cdot b$ | Angle | The arrows |
|---|---|---|
| positive | less than 90° | point partly the same way |
| 0 | 90° | are **orthogonal**: they have nothing in common |
| negative | more than 90° | point partly against each other |

The [next lesson](#angles-and-cosine-similarity) finds the exact formula with the angle.

**Two relatives.**

- **Multiply in pairs, but don't add.** The result $a \odot b$ (read: a times b, entry by entry; also called the **Hadamard product**) is a
  vector again. Gates work like this. The gate $(1, 0, 0.5)$ times the memory $(2, 5, -4)$ is $(2, 0, -2)$: the first number is kept, the
  second is erased, the third is halved.
- **A table in the middle.** In $a^\top W b = \sum_i \sum_j a_i W_{ij} b_j$ (a **bilinear form**) every pair of entries gets its own weight.
  So entry 1 of $a$ may match entry 2 of $b$, if the model has learned that this is a match. Example: $a = (1, 2)$, $b = (3, 4)$, and the
  only weight that is not 0 is $W_{12} = 10$. The score is $1 \cdot 10 \cdot 4 = 40$. This is the "general" score of
  [attention](https://github.com/aman1117/ml/blob/main/attention/README.md#3-the-idea-of-attention).

**Careful.** *"The largest dot product is the best match."* An empty machine $C = (10, 10)$ gets $2 \cdot 10 + 1 \cdot 10 = 30$ and beats A,
although A has the better shape for the task. A long arrow wins against everybody. The dot product mixes two things: how long the arrows
are, and how well they are aligned. It is a fair comparison only between arrows of the same length.

**Your turn.** A neuron has the weights $(2, -1, 3)$ and the bias $-4$. What does it give for the input $(1, 2, 2)$? And find an input, not
all zeros, that is orthogonal to the weights.

<details><summary>Answer</summary>

$2 \cdot 1 - 1 \cdot 2 + 3 \cdot 2 = 2 - 2 + 6 = 6$. With the bias: $6 - 4 = 2$. Orthogonal means that the dot product is 0. For example
$(1, 2, 0)$, because $2 - 2 + 0 = 0$. There are many others.

</details>

**Where it is used.**
[mlp: the neuron](https://github.com/aman1117/ml/blob/main/mlp/README.md#1-the-neuron) ·
[cnn: 9 pixels and 9 weights become one number](https://github.com/aman1117/ml/blob/main/cnn/README.md#2-the-convolution-operation) ·
[transformer: every query scores every key](https://github.com/aman1117/ml/blob/main/transformer/README.md#3-self-attention-with-the-causal-mask) ·
[lstm: the gates multiply entry by entry](https://github.com/aman1117/ml/blob/main/lstm/README.md#2-the-core-idea-a-separate-memory-with-an-additive-update) ·
[cluster scheduler: "alignment" as a score](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#61-multi-dimensional-bin-packing-and-scoring)

---

## Angles and cosine similarity

**The question.** A search engine counts words. Text A contains "cache" 4 times and "queue" 3 times. Text B is text A pasted twice, so it
has 8 and 6. Text C contains "queue" 5 times and no "cache". The dot product of A with itself is 16 + 9 = 25, but the dot product of A with
B is 32 + 18 = 50. So is B more similar to A than A itself? Which number would say "A and B are about the same thing"?

**Small example.** Divide the dot product by both lengths. The lengths of A, B and C are 5, 10 and 5.

- A and B: $50 / (5 \cdot 10) = 1$
- A and C: $15 / (5 \cdot 5) = 0.6$

Pasting a text twice doubles the dot product, but it doubles the length, too. The two cancel.

![Word counts as lists, as arrows, and as arrows of length 1](images/cosine.svg)

**What to look at:** left, the last row does not notice that B is twice as long. In the middle, B has exactly the direction of A. Right, all
arrows are scaled to length 1. Now only the direction is left, and the red line shows how different two directions are.

**In symbols.** Let $\theta$ ("theta") be the angle between the arrows $a$ and $b$. Then

```math
\cos \theta = \frac{a \cdot b}{\lVert a \rVert \, \lVert b \rVert}
```

"The cosine of the angle is the dot product, divided by both lengths." This number is called the **cosine similarity**. In a right-angled
triangle, the cosine of an angle is the short side next to it divided by the long side.
[Angles, circles, sine and cosine](../geometry/README.md#angles-circles-sine-and-cosine) extends this to angles above 90°. The cosine goes
from 1 down to −1:

| Angle | 0° | 45° | 60° | 90° | 120° | 180° |
|---|---|---|---|---|---|---|
| Cosine | 1 | 0.71 | 0.5 | 0 | −0.5 | −1 |

For A and C the cosine 0.6 means 53°. In the last lesson, the task and machine A are 8° apart, the task and machine B 45°. A vector of zeros
has no direction and no cosine, so check for the length 0 before you divide.

**Why it is true.** In the last lesson we calculated the distance between the tips from the *lists*. Now we calculate the same distance from
the *picture*, with the angle. Then we compare.

![A triangle of two arrows, cut into two right-angled triangles by its height](images/law_of_cosines.svg)

**What to look at:** the dashed line goes from the tip of b straight down to a. It cuts the large triangle into two right-angled triangles
with the same height h.

1. The dashed line meets $a$ at the distance $\lVert b \rVert \cos \theta$ from the start. That is what a cosine is. In the picture:
   $5 \cdot 0.8 = 4$.
2. Pythagoras in the orange triangle: $h^2 = \lVert b \rVert^2 - (\lVert b \rVert \cos \theta)^2$. In the picture: $25 - 16 = 9$.
3. Pythagoras in the blue triangle. Its short sides are $h$ and the rest of $a$, so

   $$\lVert a - b \rVert^2 = h^2 + (\lVert a \rVert - \lVert b \rVert \cos \theta)^2$$

   In the picture: $9 + (6 - 4)^2 = 13$.
4. Put in $h^2$ from step 2 and multiply out the bracket. The square of $\lVert b \rVert \cos \theta$ appears once with a minus and once
   with a plus, so it disappears:

   $$\lVert a - b \rVert^2 = \lVert a \rVert^2 + \lVert b \rVert^2 - 2 \lVert a \rVert \lVert b \rVert \cos \theta$$

   This is the **law of cosines**: Pythagoras with a correction for the angle. In the picture: $36 + 25 - 2 \cdot 6 \cdot 5 \cdot 0.8 = 13$.
5. From the lists we had $\lVert a \rVert^2 + \lVert b \rVert^2 - 2 (a \cdot b)$ for the same distance. Both are right. So the last terms
   are equal, and $a \cdot b = \lVert a \rVert \lVert b \rVert \cos \theta$. Divide by both lengths, and you have the formula.

What if the dashed line does not meet the arrow $a$ itself? With an angle above 90° it meets the line of $a$ behind the start, and the
cosine is negative. With a long $b$ it can also meet the line beyond the tip of $a$, and then the bracket in step 3 is negative. Its square
is right in both cases, so the steps stay the same. And in 768 dimensions? Two arrows always lie in one flat sheet, like two pencils held
together at one end. In this sheet, the picture is exactly right.

**Normalised search.** Scale every vector to length 1 once, when you store it. Then both lengths in the formula are 1, and the dot product
*is* the cosine. For two such vectors $u$ and $v$ the distance formula becomes

```math
\lVert u - v \rVert^2 = 1 + 1 - 2\, (u \cdot v) = 2 - 2 \cos \theta
```

So a smaller distance always means a larger cosine. "Nearest", "largest dot product" and "largest cosine" give the same order. Try
`./run vectors/search`.

**Why the cosine never leaves the range from −1 to 1**, even if nobody can draw the angle: a squared length is never negative. So
$2 - 2 (u \cdot v) \ge 0$, which means $u \cdot v \le 1$. The same with $u + v$ gives $2 + 2 (u \cdot v) \ge 0$, which means
$u \cdot v \ge -1$. Multiply by both lengths, and you have it for all vectors:
$\lvert a \cdot b \rvert \le \lVert a \rVert \lVert b \rVert$. It is called the **Cauchy-Schwarz inequality**. With it, you can prove that a
detour is never shorter than the direct way (the **triangle inequality**):
$\lVert a + b \rVert^2 = \lVert a \rVert^2 + \lVert b \rVert^2 + 2 (a \cdot b) \le (\lVert a \rVert + \lVert b \rVert)^2$. And you may know
such a cosine already: a [correlation](../expectation/README.md#covariance-and-correlation) is the cosine between two lists after the mean
of each was subtracted.

**Careful.** Two different traps:

- *"A cosine of 0.5 is halfway between the same and unrelated."* No, it is 60°, two thirds of the way to 90°. And 0.9 is still 26°. The
  curve is flat at the top.
- *"A high cosine means the same meaning."* The questions "how do i enable mfa" and "how do i disable mfa" share 4 of their 5 words. The
  cosine of their word counts is $4 / (\sqrt{5} \cdot \sqrt{5}) = 0.8$, and the right answers are opposite. The cosine compares the lists
  that you gave it, nothing else.

![An arrow turns away from another one, and its dot product follows a cosine curve](images/turning.svg)

**What to look at:** both arrows have the length 5, and b turns away from a. The dot product falls from 25 to −25, slowly at first and
fastest around 90°. The dotted line is what you would get if it fell by the same amount for every degree.

**Your turn.** What is the cosine between $(1, 2, 2)$ and $(2, 1, 2)$? Then scale both to length 1. How far apart are the tips?

<details><summary>Answer</summary>

The dot product is 2 + 2 + 4 = 8. Both lengths are $\sqrt{9} = 3$. The cosine is $8/9 \approx 0.89$, an angle of 27°. The distance between
the scaled tips is $\sqrt{2 - 2 \cdot 8/9} = \sqrt{2/9} \approx 0.47$.

</details>

**Where it is used.**
[rag: a long text does not win only because it is long](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25) ·
[rag: every text vector gets the length 1, so a dot product is a cosine](https://github.com/aman1117/ml/blob/main/rag/README.md#6-dense-retrieval-and-contrastive-learning) ·
[cnn: a filter reacts to patches that point its way](https://github.com/aman1117/ml/blob/main/cnn/README.md#3-kernels-are-pattern-detectors) ·
[transformer: neighbouring positions get similar vectors](https://github.com/aman1117/ml/blob/main/transformer/README.md#2-from-characters-to-vectors-token-and-position-embeddings) ·
[LLM gateway: when a cache may answer a similar question](https://github.com/aman1117/system-design/blob/main/interviews/39-llm-gateway.md#63-caching-prefix-exact-and-semantic)

---

## Projection

**The question.** A search model divides every text vector by its length, so that all vectors have the length 1. Take the vector
$e = (0.6, 0.8)$. Training pulls it with the arrow $g = (5, 0)$, which has the length 5. But then the model divides by the length again. How
much of the pull has an effect: all 5, or less? Guess a number.

**Small example.** Split $g$ into a part *along* $e$ and a part *across* it.

1. How far does $g$ go in the direction of $e$? The dot product says it: $g \cdot e = 5 \cdot 0.6 + 0 \cdot 0.8 = 3$.
2. Written as an arrow, this part is $3e = (1.8, 2.4)$. It only makes $e$ longer, and the division undoes that. This part is wasted.
3. The rest is $g - 3e = (5 - 1.8, 0 - 2.4) = (3.2, -2.4)$. Its length is $\sqrt{10.24 + 5.76} = 4$. This part turns $e$.
4. Is the rest really at a right angle to $e$? The dot product is $3.2 \cdot 0.6 - 2.4 \cdot 0.8 = 1.92 - 1.92 = 0$. Yes.

So only 4 of the 5 count (for a small step). And $3^2 + 4^2 = 5^2$: Pythagoras again.

![The vector g split into a part along e and a part across it](images/projection.svg)

**What to look at:** the blue arrow is the shadow of g on the line of e, if the light falls at a right angle to this line. The dashed lines
go to two other points of the line. Both are longer than the red one.

**In symbols.** For a unit vector $u$, the **projection** $p$ of $x$ onto $u$ (in full: the *orthogonal* projection) and the rest $r$ are

```math
p = (x \cdot u)\, u \qquad r = x - p
```

"How much of u is in x, times u." In the example $x = g$, $u = e$ and $x \cdot u = 3$. If the direction is given by a vector $a$ that does
not have the length 1, divide by its squared length:

```math
p = \frac{x \cdot a}{a \cdot a}\, a
```

One of the two lengths corrects the dot product. The other one turns $a$ into a unit vector.

**Why it is true** that the projection is the point of the whole line that is closest to $x$:

1. The rest is at a right angle to the line: $r \cdot u = x \cdot u - (x \cdot u)(u \cdot u) = 0$, because $u \cdot u = 1$.
2. Every point of the line can be written as $t u$ with some number $t$. Write $s = x \cdot u$ for the number that belongs to the
   projection. To go from $t u$ to $x$, first walk along the line to $s u$, then walk across: $x - t u = (s - t) u + r$.
3. These two parts are at a right angle, so Pythagoras gives $\lVert x - t u \rVert^2 = (s - t)^2 + \lVert r \rVert^2$.
4. The first term is never negative, and it is 0 only for $t = s$. So every other point of the line is farther away from $x$.

In the picture, the two grey points have $t = 1$ and $t = 5$. Both are 2 away from $s = 3$, so both distances are
$\sqrt{2^2 + 4^2} \approx 4.47$.

**A projection that you know already: the mean.** Project $x = (2, 4, 9)$ onto $a = (1, 1, 1)$. The factor is $(2 + 4 + 9) / 3 = 5$, and
that is the mean. So $(5, 5, 5)$ is the closest of all vectors with three equal entries, and the rest $(-3, -1, 4)$ are the distances from
the mean that a [variance](../expectation/README.md#variance) squares. LayerNorm subtracts the mean of every token and then divides by its
spread, so it removes exactly the part $(5, 5, 5)$. In its backward pass, two parts of the gradient disappear: the part along
$(1, \dots, 1)$ and the part along the token itself, because LayerNorm undoes every shift and every change of length.

**The border of a neuron.** A neuron fires if $w \cdot x + b$ is positive. All points $x$ with the same $w \cdot x$ have the same shadow on
$w$, so they lie on a straight line at a right angle to $w$. The border $w \cdot x + b = 0$ is one of these lines. It is called the
**decision boundary**. In three dimensions it is a plane, in more dimensions a **hyperplane**. One step of length 1 in the direction of $w$
is $w / \lVert w \rVert$, and it raises the score by $w \cdot w / \lVert w \rVert = \lVert w \rVert$. So a point with the score
$w \cdot x + b$ is $(w \cdot x + b) / \lVert w \rVert$ away from the border. A minus sign means that it lies on the other side.

![The straight border of a neuron with the weights (3, 4)](images/border.svg)

**What to look at:** the score is the same everywhere on a dashed line. The point (4, 2) has the score 3 · 4 + 4 · 2 − 10 = 10. The weights
have the length 5, so the point is 10 / 5 = 2 away from the border. One neuron can never draw a curve. For that you need
[several layers with a bend in between](../functions/README.md#s-curves-and-non-linearity).

**Careful.** *"The dot product with a is the length of the shadow on a."* Only if $a$ has the length 1. With $(6, 8)$ in place of
$(0.6, 0.8)$ you get 30, not 3.

**Your turn.** Which point on the line through $(0, 0)$ and $(3, 4)$ is the closest to $(7, 1)$? How far away is it?

<details><summary>Answer</summary>

The factor is $(7 \cdot 3 + 1 \cdot 4) / (3^2 + 4^2) = 25 / 25 = 1$. So the closest point is $(3, 4)$ itself. The rest is $(4, -3)$ with the
length 5. Check the right angle: $4 \cdot 3 - 3 \cdot 4 = 0$.

</details>

**Where it is used.**
[rag: the gradient of a vector with length 1](https://github.com/aman1117/ml/blob/main/rag/README.md#7-the-backward-pass) ·
[llama: the same step in RMSNorm](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm) ·
[transformer: the two parts that LayerNorm removes](https://github.com/aman1117/ml/blob/main/transformer/README.md#7-the-backward-pass-layer-by-layer) ·
[mlp: why one layer draws only straight borders](https://github.com/aman1117/ml/blob/main/mlp/README.md#2-why-multiple-layers-and-why-non-linearity)

---

## High dimensions

**The question.** Two arrows point in random directions. In 2 dimensions the angle between them can be anything: every angle from 0° to 180°
is equally likely. The embedding of a text often has around 1,000 dimensions. What do you expect there? **Predict first.** Copy this table
and fill in your guesses, or run `./run vectors/high_dimensions`, which asks you for them. (A random point: every entry is drawn on its own
from the same [bell curve](../distributions/README.md#the-normal-distribution). The distances are measured from one more random point, the
*query*.)

| Dimensions | 90% of all angles lie between | The farthest of 1,000 random points is … times as far away as the nearest |
|---|---|---|
| 2 | 9° and 171° | about 75 |
| 10 | ? | ? |
| 100 | ? | ? |
| 1,000 | ? | ? |

**Small example.** Make it so small that we can list everything. Every entry is +1 or −1, decided by a coin. Take four entries, and compare
with $a = (1, 1, 1, 1)$. An entry that agrees adds 1 to the dot product, an entry that disagrees subtracts 1. All these vectors have the
length $\sqrt{4} = 2$, so the cosine is the dot product divided by 4. There are $2^4 = 16$ vectors:

| Entries that agree | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|
| How many of the 16 vectors | 1 | 4 | 6 | 4 | 1 |
| Cosine | 1 | 0.5 | 0 | −0.5 | −1 |
| Angle | 0° | 60° | 90° | 120° | 180° |

The middle is crowded, and the ends are almost empty. Now take 100 entries. About 50 agree, and 50 ± 5 is usual
([the square-root rule](../expectation/README.md#adding-random-quantities)). With 55 that agree and 45 that disagree, the cosine is
$10 / 100 = 0.1$, and that is still an angle of 84°. With 10,000 entries, 5,000 ± 50 is usual, and the cosine is about 0.01.

<details><summary>Open this after your guess: the measurement</summary>

| Dimensions | 90% of all angles lie between | The farthest is … times as far away as the nearest |
|---|---|---|
| 2 | 9° and 171° | about 75 |
| 10 | 59° and 121° | 4.1 |
| 100 | 81° and 99° | 1.5 |
| 1,000 | 87° and 93° | 1.1 |

![Random arrows at their true angle to a fixed arrow, in 2, 10, 100 and 1,000 dimensions](images/random_angles.svg)

**What to look at:** every blue line is a random arrow, drawn at its true angle to the orange one. In 2 dimensions they go everywhere. In
1,000 dimensions they all stand at almost 90°. Two random arrows are almost orthogonal, and random points are all almost equally far away.
(The last column is measured, not proved. In 2 dimensions it depends on the points: others usually give 70 to 90. The other rows hardly
change.)

</details>

**In symbols.** For two random directions in $n$ dimensions, the cosine is 0 on average, and its typical size (the root of the average
square) is

```math
\sqrt{\mathbb{E}[\cos^2 \theta]} = \frac{1}{\sqrt{n}}
```

Read $\mathbb{E}$ as "the average of". For $n = 100$ this is 0.1, and for $n = 1{,}000$ it is 0.032, which is about 2° away from a right
angle.

**Why it is true:**

1. Scale both arrows to length 1. Then turn the whole space until the first arrow $a$ points along the first axis: $a = (1, 0, \dots, 0)$. A
   turn changes no length and no angle, and a random direction is still a random direction afterwards.
2. Now $\cos \theta = a \cdot b = 1 \cdot b_1 + 0 \cdot b_2 + \dots = b_1$. The cosine is just the first entry of $b$.
3. The length of $b$ is 1, so $b_1^2 + b_2^2 + \dots + b_n^2 = 1$. The $n$ squares share a fixed total of 1.
4. In a random direction, no axis is special. So all $n$ squares have the same average, and this average must be $1/n$.

So the average of $\cos^2 \theta$ is $1/n$, and its root is $1/\sqrt{n}$. (And $\cos \theta$ itself is 0 on average, because $b$ and $-b$
are equally likely.) A random arrow has only its length 1 to give away. In 1,000 dimensions, your direction has to share it with 999 others.

**And the distances?** The squared distance between two random points is a sum of $n$ independent terms $(a_i - b_i)^2$. The sum grows like
$n$, but its spread grows only like $\sqrt{n}$ ([Adding random quantities](../expectation/README.md#adding-random-quantities)). So compared
with the sum, the spread shrinks like $1/\sqrt{n}$, and the root of the sum, the distance, behaves in the same way. All distances come out
almost the same, and "the nearest" loses its meaning. This is one form of the **curse of dimensionality**.

![Distances from a query to 1,000 points, without groups and with groups](images/random_distances.svg)

**What to look at:** each dot is a point at its distance from the query (200 of the 1,000 points are drawn). Left, the nearest and the
farthest point move together. A search tree that wants to skip the far regions finds nothing to skip. Right, the points form 20 groups. The
query's own group stays much nearer, also for n = 1,000. Real embeddings form groups, and that is why a fast index can work.

**What you can do with it.**

- **Add vectors without losing them.** A token vector plus a position vector is still two messages. In 1,000 dimensions, a random arrow has
  only about 3% of its length in the direction of another one, so the two hardly disturb each other.
- **Random projection.** Replace a long vector $x$ by $k$ dot products with random arrows, each divided by $\sqrt{k}$. The entries of the
  arrows are independent, with mean 0 and variance 1. Then the square of one dot product is $\lVert x \rVert^2$ on average, because
  variances add. So the $k$ results together tell you the length of $x$. They tell you every distance, too, because the results for $x - y$
  are the results for $x$ minus those for $y$. For bell-curve entries the typical error is $1/\sqrt{2k}$: 7% for $k = 100$ and 2% for
  $k = 1{,}000$, however many entries $x$ had. (One square has a spread of $\sqrt{2}$ times its average, the average of $k$ squares only
  $\sqrt{2/k}$ times, and taking the root halves a small error. The theorem behind this is the *Johnson-Lindenstrauss lemma*. The book in
  the [resources](#resources) proves it.)
- **One bit per random arrow.** Keep only the *sign* of each dot product. Two vectors get different signs if the border of the random arrow
  (a *random hyperplane* through zero) falls between them. In the flat sheet of the two arrows this border is a line in a random direction,
  so it falls between them for $\theta$ out of 180°. At 45°, one quarter of the bits differ. So counting different bits measures the angle.
  This is the idea of SimHash ([Similar sets and vectors](../sketches/README.md#similar-sets-and-vectors-minhash-and-lsh)).
- **Cut off the end.** To keep the first 1,024 of 3,072 entries is a projection, too. Pythagoras says what you lose: the squared length of
  the part that you cut. If all entries are equally important, that is two thirds. So do it only with
  [models that were trained for it](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#65-re-embedding-on-a-model-upgrade).

![Distances before and after a random projection, and the error for different k](images/random_projection.svg)

**What to look at:** left, every dot is a pair of points. On the dashed line the distance has not changed. 20 numbers are too few, 1,000 are
plenty. Right, the three markers lie on top of each other: it does not matter whether the vectors had 100, 1,000 or 10,000 numbers before.

**Careful.** *"A cosine of 0.1 is almost zero, so it means nothing."* That depends on $n$. In 2 dimensions it means nothing. In 1,000
dimensions it is 3 times the typical size 0.032, and only about 1 in 650 random pairs gets that far. But real vectors are not random arrows.
Texts about different things still share common words, and
[probabilistic](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#10-similarity-minhash-lsh-and-simhash) measures
an average cosine of 0.80 between unrelated documents. So measure some pairs that you know are unrelated before you choose a limit.

**Your turn.** An embedding has 1,600 entries. Two texts have the cosine 0.25. If unrelated texts were random arrows, how unusual would this
be? And with 4 entries instead of 1,600?

<details><summary>Answer</summary>

The typical size is $1 / \sqrt{1600} = 1/40 = 0.025$. So 0.25 is 10 times the typical size: this is no coincidence. With 4 entries the
typical size is $1/\sqrt{4} = 0.5$, and 0.25 is completely ordinary.

</details>

**Where it is used.**
[rag: an index that is fast for grouped vectors and useless for random ones](https://github.com/aman1117/ml/blob/main/rag/README.md#8-vector-indexes-exact-ivf-pq-hnsw) ·
[search: why trees end up reading everything](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#82-vector-search-why-exact-k-nn-does-not-scale) ·
[vector search interview: choosing an index](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#61-the-ann-index-hnsw-vs-ivf-pq-vs-diskann-with-memory-math) ·
[finetuning: 200 numbers along random directions move a whole model](https://github.com/aman1117/ml/blob/main/finetuning/README.md#5-lora-the-low-rank-update)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "An id is a number, so I can calculate with it." | Dog = 2 would be the average of cat = 1 and fish = 3. | An id is a name. Use a one-hot vector or an embedding. |
| "Tiny entries, short vector." | A million entries of 0.01 have the length 10. | The length grows with the root of the dimension. |
| "Lengths add up." | $(3, 0) + (0, 4)$ has the length 5, not 7. | The direct way is shorter than the detour. Lengths add up only if both arrows point the same way. |
| "The largest dot product is the best match." | A long arrow wins against everybody. | Compare directions with the cosine, or give all vectors the length 1. |
| "A cosine of 0.5 is half the way." | It is 60° of 90°. | The cosine does not fall evenly: slowly near 0°, fast near 90°. |
| "The dot product is the length of the shadow." | With $(6, 8)$ you get 30, with $(0.6, 0.8)$ you get 3. | Divide by the length of the direction. |
| "Two random arrows can have any angle." | True in 2 dimensions. In 1,000 dimensions, 90% of all angles are between 87° and 93°. | The typical cosine is $1/\sqrt{n}$. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* The vectors $(2, 3, 6)$ and $(6, 2, 3)$ have the dot product 12 + 6 + 18 = 36. Both have the length
$\sqrt{49} = 7$. What is the cosine?

<details><summary>Answer</summary>

$36 / (7 \cdot 7) = 36/49 \approx 0.73$, an angle of 43°.

</details>

**2.** *(Finish the last two steps.)* You want the point on the line of $(3, 4)$ that is closest to $(5, 10)$. The dot product is 15 + 40 =
55, and $(3, 4)$ with itself gives 25. So the factor is … and the closest point is … .

<details><summary>Answer</summary>

$55/25 = 2.2$, and the closest point is $2.2 \cdot (3, 4) = (6.6, 8.8)$. The rest is $(-1.6, 1.2)$, so the distance is 2.

</details>

**3.** You store 1 million vectors with 768 numbers of 4 bytes each. A query is compared with all of them. How many multiplications is that?
The server reads 100 GB per second from memory. How long does it take at least to read all vectors?

<details><summary>Answer</summary>

One dot product needs 768 multiplications, so there are 768 million. The data is $10^6 \cdot 768 \cdot 4 = 3.07$ GB. At 100 GB/s this takes
0.03 s ([Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate)). For 100 million vectors it is 3 s, and then you need
an index.

</details>

**4.** The arrows $(3, -2, 1)$ and $(1, 2, 1)$: how long is their sum? Find a way without adding them.

<details><summary>Answer</summary>

The dot product is 3 − 4 + 1 = 0, so they are orthogonal, and Pythagoras works: $14 + 6 = 20$, and the length is $\sqrt{20} \approx 4.47$.
Check: the sum is $(4, 0, 2)$, and 16 + 4 = 20.

</details>

**5.** A model has 4 million weights. A typical gradient of one weight is 0.002. How long is the gradient vector? The limit is 1. How much
smaller does each entry become?

<details><summary>Answer</summary>

$0.002 \cdot \sqrt{4{,}000{,}000} = 0.002 \cdot 2000 = 4$. The program divides every entry by 4. The direction stays the same.

</details>

**6.** You describe a server by (latency in ms, share of failed requests). A healthy server is $(200, 0.01)$. Server X shows $(230, 0.01)$,
server Y shows $(201, 0.09)$. Which one is farther away from healthy? Do you trust the answer?

<details><summary>Answer</summary>

By distance: X is 30 away, Y only about 1. But Y fails 9 times as often as usual, so Y is the sick one. The calculation added ms² to
something without a unit, and the milliseconds have the larger numbers ([Units and conversions](../units/README.md#units-and-conversions)).
Divide every entry by its usual spread first, for example by 20 ms and 0.01. Then X is $30/20 = 1.5$ away, and Y is
$\sqrt{0.05^2 + 8^2} \approx 8$ away.

</details>

**7.** You want the most similar pair among 10,000 texts, and you compare every text with every other one. One comparison takes 1 µs. How
long does it take? What happens with 10 times as many texts?

<details><summary>Answer</summary>

There are $10{,}000 \cdot 9{,}999 / 2 \approx 50$ million pairs
([Counting links and pairs](../counting/README.md#counting-links-and-pairs)), so it takes 50 s. With 10 times as many texts there are 100
times as many pairs: 5,000 s, more than an hour.

</details>

**8.** Your embeddings have 256 entries. Three texts have the cosines 0.05, −0.08 and 0.41 with your query. Suppose that unrelated texts are
like random arrows. Which text deserves a look?

<details><summary>Answer</summary>

The third one. The typical size for random arrows is $1/\sqrt{256} = 1/16 \approx 0.06$. The first two are ordinary, but 0.41 is more than 6
times that.

</details>

**9.** A shop scores its items for a user with (user vector) · (item vector). Popular items have learned long vectors. A colleague gives all
item vectors the length 1, "because then a dot product is a cosine". What changes in the list that users see?

<details><summary>Answer</summary>

The order changes. The length was the bonus for popular items, and now only the direction counts: small items that fit the user move up.
This can be good or bad, but it is a change of the product, not of the speed. To scale the *user* vector would change nothing, because it
divides all scores of this user by the same number.

</details>

**10.** A neuron with two inputs that are 0 or 1 has the weights $(1, 1)$ and the bias $-1.5$. It says yes if its score is positive. Which
logical operation is it? Now show that no weights and no bias can make a neuron say yes exactly when *one* of the two inputs is 1 (exclusive
or).

<details><summary>Answer</summary>

The scores are −1.5 for $(0, 0)$, −0.5 for $(1, 0)$ and $(0, 1)$, and 0.5 for $(1, 1)$: it is AND
([And, or, not, if-then](../logic_proof/README.md#and-or-not-if-then)).

For exclusive or, suppose there were such weights. The score is a weighted sum plus a fixed number, so the score in the middle between two
points is the average of their scores. The point $(0.5, 0.5)$ is the middle between the two yes points, so its score is the average of two
positive numbers: positive. It is also the middle between the two no points $(0, 0)$ and $(1, 1)$, so its score is the average of two
numbers that are not positive. Both cannot be true. One straight border is not enough.

</details>

**11.** *(Explain it.)* A friend says: "A dot product is just multiply and add. Why should that measure similarity?" Answer in three
sentences.

<details><summary>One possible answer</summary>

Take two arrows with fixed lengths and look at the distance between their tips. If you multiply out the squares, the squared distance is
both squared lengths minus twice the dot product, so the dot product is large exactly when the tips are close, that is when the arrows point
the same way. A long arrow also makes it large, so divide by both lengths if you only want to compare directions.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is a vector? Give one example from machine learning and one from system design.</summary>

A list of numbers in a fixed order that you can add and scale entry by entry. You can also picture it as an arrow with a length and a
direction. Machine learning: an embedding, or all gradients of a model. System design: the free CPU, memory and disk of a machine.

</details>

<details><summary>2. What does the dot product tell you, and why?</summary>

How well two arrows are aligned, multiplied by both lengths. The squared distance between the tips is
$\lVert a \rVert^2 + \lVert b \rVert^2 - 2 (a \cdot b)$. With fixed lengths, a larger dot product means that the tips are closer together.
The exact formula is $a \cdot b = \lVert a \rVert \lVert b \rVert \cos \theta$.

</details>

<details><summary>3. Your vector database offers cosine, dot product and Euclidean distance. All your embeddings have the length 1. Which one do you choose?</summary>

It does not matter for the order: the squared distance is $2 - 2 \cos \theta$, and the dot product is the cosine. Take the fastest one,
usually the dot product. If the vectors do not have the length 1, the choice matters: the dot product prefers long vectors.

</details>

<details><summary>4. Why do people clip a gradient by its norm and not entry by entry?</summary>

Clipping by norm divides all entries by the same number, so the step becomes shorter but keeps its direction. Clipping entry by entry
changes the direction: with the limit 1, $(10, 1)$ becomes $(1, 1)$ and turns by almost 40°.

</details>

<details><summary>5. Two random embeddings have 768 dimensions. Which cosine do you expect?</summary>

About 0, give or take $1/\sqrt{768} \approx 0.036$. The $n$ squared entries of a unit vector share a total of 1, so each one is $1/n$ on
average. Real embeddings are not random: measure the cosine of unrelated texts before you set a limit.

</details>

<details><summary>6. Why does a cluster index fail on random vectors and work on real embeddings?</summary>

In many dimensions, all random points are almost equally far away, so no cluster can be skipped safely. Real embeddings form groups: the
neighbours of a query are clearly nearer than the rest, and it is enough to open a few clusters.

</details>

<details><summary>7. What does a linear classifier do geometrically?</summary>

It draws one straight border (a hyperplane) at a right angle to its weight vector. The score divided by the length of the weights is the
distance from this border, with a sign for the side. It cannot separate classes that need a curved border.

</details>

<details><summary>8. How can you make vectors with 10,000 numbers shorter without looking at the data?</summary>

Replace each vector by its dot products with $k$ random arrows (random projection). All lengths and distances survive with a typical error
of $1/\sqrt{2k}$. For 5% you need $k = 200$, whatever the original dimension was.

</details>

## Resources

- [3Blue1Brown: Vectors](https://www.3blue1brown.com/lessons/vectors) and
  [Dot products and duality](https://www.3blue1brown.com/lessons/dot-products): the list and the arrow, with animations.
- [Immersive Math, chapter 3: The dot product](https://immersivemath.com/ila/ch03_dotproduct/ch03.html): a free book in which you can move
  every arrow in the pictures.
- [Interactive Linear Algebra, section 6.1](https://textbooks.math.gatech.edu/ila/dot-product.html): dot products and orthogonality, more
  formal (Georgia Tech).
- [Foundations of Data Science](https://www.cs.cornell.edu/jeh/book.pdf), chapter 2: the geometry of high dimensions and random projection,
  with full proofs (free PDF).
- Next in this repo: [Matrices](../matrices/README.md), then [Nearest neighbours](../geometry/README.md#nearest-neighbours).
