# How fast is it? Counting work

A program is fast with 100 rows and useless with a million. Often the code has no mistake: nobody counted. This module counts. How many steps
does a loop need? How does this number grow with the data? And what does one step cost? With these three answers you can predict the speed of a
system before you build it.

**After this module** you can count the steps and the bytes of a loop, write down how they grow (Big-O), and say when the growth decides and when
the price of one step decides. You can prove that halving finds one entry among 200 million with 28 looks, that an array which doubles is cheap
on average, and that a simple rule finds the best order of work. And you can say how much faster a thousand machines are at most.

**Before you start:** you need logarithms ([Logarithms](../exponents_logs/README.md#logarithms)) and two sums
([Adding 1 + 2 + ... + n](../sequences_sums/README.md#adding-1--2----n) and [Geometric sums](../sequences_sums/README.md#geometric-sums)). Quick
test: if $\log_2 8 = 3$ and $1 + 2 + 4 + 8 = 16 - 1$ make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Counting steps](#counting-steps) | How much work is one answer, in operations and in bytes? |
| [Big-O](#big-o) | The data grows 10 times. What happens to the work? |
| [Halving: logarithmic time](#halving-logarithmic-time) | Why are 28 looks enough for 200 million entries? |
| [Amortized cost](#amortized-cost) | One append copies half a million records. Why is appending still cheap? |
| [Sorting and merging](#sorting-and-merging) | What does order cost, and when can you do without it? |
| [Remember instead of recompute](#remember-instead-of-recompute) | Which answers should a program keep, so that it never computes them twice? |
| [Greedy choices](#greedy-choices) | When is the best next step also part of the best plan? |
| [Limits of parallel speed-up](#limits-of-parallel-speed-up) | How much faster can a thousand workers be? |

| File | What it shows |
|---|---|
| `work_visual.cpp` | **Step by step in your terminal:** one step for each lesson. Press Enter for each step. You can choose the number to search for, the two words and the share of work that cannot be divided. |
| `race.cpp` | A simple method against a clever one, with a stopwatch, on your machine: two ways to join tables, two ways to search. |
| `growing_array.cpp` | How often does a growing array copy its records? How much does a database write when it cleans up? Try your own growth factor and your own limit. |
| `counted.hpp` | The algorithms of this page, written so that they count their own steps. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module complexity`). |
| `complexity_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read the first four lessons in this order, the others as you like. After each lesson press Enter once more in
`./run complexity/work_visual`. Run `./run complexity/race` after the third lesson. Do the [mixed practice](#mixed-practice) on another day.

In all lessons a **step** is one small action that takes the same time however large the data is: one comparison, one addition, one copy of a
record.

---

## Counting steps

**The question.** A language model has learned 7 billion numbers, its *weights*. It writes a text one *token* (a piece of a word) at a time, and
for every token it uses every weight once. The GPU can do 312 trillion multiplications and additions per second. How many tokens per second does
one user get? Guess: about 20,000, about 2,000 or about 140?

**Small example.** One layer of such a model turns some input numbers into some output numbers. Take 3 inputs and 2 outputs. Every output has its
own weight for every input, so there are $2 \cdot 3 = 6$ weights:

```cpp
for (int i = 0; i < 2; ++i)          // every output
    for (int j = 0; j < 3; ++j)      // every input
        y[i] += w[i][j] * x[j];      // 1 multiplication, 1 addition
```

The innermost line runs 6 times, once for each weight. Each run is 2 operations. That makes 12 operations: **2 for each weight**.

So 7 billion weights need 14 billion operations per token. At 312 trillion per second this takes 0.045 ms, and one user would get 22,000 tokens
per second.

But we have counted only the arithmetic. The weights must also come out of the memory of the GPU. Each one has 2 bytes, so every token needs 14
GB. The memory delivers 2 TB per second, and that makes 7 ms per token. The arithmetic and the reading run at the same time, so the slower one
decides: about **140 tokens per second**. The arithmetic units wait more than 99% of the time. (These are the numbers of an NVIDIA A100.)

**Count the operations, and count the bytes.**

![Seven squares in a row, a rectangle of 12 squares, and a staircase of 10 squares](images/loops.svg)

**What to look at:** every square is one run of the innermost line. Two loops after each other make one longer row. A loop inside a loop makes a
rectangle, or a staircase if the inner loop grows.

**In symbols.** Let $n_s$ be the number of times that step $s$ runs, and let $c_s$ be the cost of one run. The whole cost is

```math
C = \sum_s n_s \cdot c_s
```

In words: for each kind of step, how often it runs times what one run costs, all added up. The small layer has one kind of step, with $n = 6$
runs and $c = 2$ operations. With two kinds of steps the formula shows where the cost is. A video app scores 5,000 videos with a small model, 0.1
million operations each. The best 500 go to a large model, 200 million operations each:

```math
C = 5000 \cdot 0.1 + 500 \cdot 200 = 500 + 100{,}000 = 100{,}500 \text{ million operations}
```

The large model sees a tenth of the videos and causes 99.5% of the cost.

How often does a line run? Four shapes of loops cover almost everything:

| Shape | Steps | Small example | Real example |
|---|---|---|---|
| one loop | $n$ | 4 | read a whole log to find one key |
| one loop after another | $m + n$ | $3 + 4 = 7$ | walk along two sorted lists together (at most) |
| a loop inside a loop | $m \cdot n$ | $3 \cdot 4 = 12$ | compare every click with every user |
| the inner loop grows: 1, 2, ..., $n$ | $\frac{n(n+1)}{2}$ | $1 + 2 + 3 + 4 = 10$ | read page 1, then pages 1 and 2, ... |

**Why it is true** that loops after each other add and loops inside each other multiply. Draw one square for each run of the innermost line, as
in the picture.

1. The inner loop alone makes a row of $n$ squares.
2. The outer loop makes $m$ such rows. A rectangle with $m$ rows of $n$ squares has $m \cdot n$ squares. That is what multiplying means.
3. Two loops after each other are two rows. Put them end to end, and you get $m + n$ squares.
4. If the inner loop grows by one each time, you get a staircase. Two equal staircases fill a rectangle of $n \cdot (n + 1)$ squares, so one of
   them has half ([Adding 1 + 2 + ... + n](../sequences_sums/README.md#adding-1--2----n)).

For the layer, the rectangle is "outputs × inputs", and each square is one weight. The loops visit it exactly once. That is why every layer of
this kind, large or small, needs 2 operations per weight.

**Three more things to count.**

- **A whole training run.** Forward costs 2 operations per weight. Backward needs two products of the same size, so 4 more
  ([Gradient of a matrix product](../backprop/README.md#gradient-of-a-matrix-product)). With $N$ weights and $D$ tokens of text this makes
  $6 \cdot N \cdot D$. For 405 billion weights and 15 trillion tokens it is $3.6 \cdot 10^{25}$ operations.
- **Memory.** Count what must be kept, times its size. A rate limiter that keeps the time of each of the last 100 requests needs
  $100 \cdot 8 = 800$ bytes per user. Another one keeps a single time: 8 bytes.
- **Bytes in the network.** 4 GPUs have a list of numbers each, and in the end every GPU needs the sum of all 4 lists. They stand in a **ring**
  and send only to the next neighbour. Each cuts its list into 4 pieces. 3 rounds add the pieces up, 3 more rounds hand out the results, and in
  every round every GPU sends one piece. That is 6 quarters, or 1.5 lists. With $W$ GPUs it is $2 (W - 1) / W$ lists: 1.998 for a thousand GPUs,
  and never 2. So from 4 to a thousand GPUs, the traffic of each one grows only by a third.

**Careful.** *"Fewer weights, less work."* Not if a weight is used many times. In one small image network, the first layer has only 72 weights.
But it uses each of them at 256 places of the image: $72 \cdot 256 = 18{,}432$ multiplications. The last layer has 1,536 weights, uses each one
once, and needs 1,536 multiplications. And read the unit: some papers count a multiplication together with its addition as *one* operation (a
MAC, "multiply-accumulate"). Speeds are given in **FLOP/s**: floating-point operations, that is, single additions and multiplications, per
second. So double the MACs first, or you will buy half of the machines that you need.

**Your turn.** A layer has 1,000 inputs and 500 outputs, and each weight has 2 bytes. (a) How many operations does one list of inputs need, and
how many bytes of weights does the GPU read? (b) 64 users ask at the same time, and their 64 lists go through the layer together. How many
operations and how many bytes now?

<details><summary>Answer</summary>

(a) There are $500 \cdot 1000 = 500{,}000$ weights, so 1 million operations and 1 MB.

(b) 64 million operations, but still 1 MB: the weights are read once and used 64 times. That is why a model server puts the requests of many
users together. How far this goes: [Limits of parallel speed-up](#limits-of-parallel-speed-up).

</details>

**Where it is used.**
[serving: 2 operations per weight, and the memory that decides](https://github.com/aman1117/ml/blob/main/serving/README.md#2-inference-math-2n-flops-the-kv-cache-memory-bandwidth) ·
[cnn: few weights, many multiplications](https://github.com/aman1117/ml/blob/main/cnn/README.md#8-the-full-forward-pass) ·
[distributed: why one GPU would need years](https://github.com/aman1117/ml/blob/main/distributed/README.md#1-why-distributed-training-the-two-walls) ·
[recommendations: few videos, expensive model](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#2-back-of-the-envelope-estimates) ·
[storage engines: one read goes through the whole log](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#3-the-simplest-database-an-append-only-log)

---

## Big-O

**The question.** Two tables have $n$ rows each: orders and customers. You need the customer of every order. Plan A compares every order with
every customer. Plan B puts the customers into a hash table and looks up each order. One step of plan B computes a hash and jumps through memory.
That costs as much as 50 simple comparisons. Which plan is better for 10 rows? And for 10,000 rows?

**Small example.** Count both plans in comparisons. Plan A needs $n \cdot n$. Plan B needs $n$ steps to fill the table and $n$ steps to look up,
and each step is worth 50: $2n \cdot 50 = 100n$.

| $n$ | Plan A: $n^2$ | Plan B: $100n$ | Better |
|---|---|---|---|
| 10 | 100 | 1,000 | A, 10 times |
| 100 | 10,000 | 10,000 | equal |
| 200 | 40,000 | 20,000 | B, 2 times |
| 10,000 | 100,000,000 | 1,000,000 | B, 100 times |

Look at the step from 100 to 200 rows. Plan A costs 4 times as much, plan B only 2 times. This difference wins in the end, however expensive a
step of plan B is. **Big-O** is a way to write down only this: how the cost *grows*. Plan A is $O(n^2)$, say "big O of n squared". Plan B is
$O(n)$.

The 50 is not invented. On our machine `./run complexity/race` measures about 0.15 ns for one comparison (the processor compares several rows at
once) and about 10 ns for one step of the hash table. Plan B starts to win between 128 and 256 rows.

![Two crossing curves for the join, and a curve that stays below another one from n = 9 on](images/big_o.svg)

**What to look at:** on the left, the price of a step decides before the crossing, and the growth decides after it. On the right, the definition:
from $n = 9$ on the blue curve never gets above the red one again.

**In symbols.** Let $f(n)$ be the cost for $n$ items. We write $f(n) = O(g(n))$ if there are two fixed numbers $C$ and $n_0$ ("n zero") with

```math
f(n) \le C \cdot g(n) \quad \text{for every } n \ge n_0
```

In words: "from the size $n_0$ on, $f$ is never more than $C$ times $g$". For plan B, $f(n) = 100n$ and $g(n) = n$, so $C = 100$ and $n_0 = 1$ do
it. Take the search pattern that stopped Cloudflare's network for 27 minutes in 2019, with $n^2 + 7n + 15$ steps for a text of $n$ letters
([Quadratic and power-law growth](../functions/README.md#quadratic-and-power-law-growth)). It is $O(n^2)$, for example with $C = 2$ and
$n_0 = 9$: there $81 + 63 + 15 = 159$ is below $81 + 81 = 162$. It stays below, because each further letter adds 7 to $7n + 15$, but at least 19
to $n^2$. (The "=" is only a habit. Read it as "is".)

| Class | Name | Twice as many items mean | Example |
|---|---|---|---|
| $O(1)$ | constant | the same cost | look up a key in a hash table |
| $O(\log n)$ | logarithmic | one or a few steps more | [halving](#halving-logarithmic-time) |
| $O(n)$ | linear | 2 times the cost | read everything once |
| $O(n \log n)$ | "n log n" | a little more than 2 times | [sorting](#sorting-and-merging) |
| $O(n^2)$ | quadratic | 4 times | every item with every item |
| $O(2^n)$ | exponential | the *square* of the cost | try every subset |

**Why it is true** that only the fastest growing part counts, and that a fixed factor does not count.

1. **Small parts.** For $n \ge 1$ we have $n \le n^2$ and $1 \le n^2$. So $n^2 + 7n + 15 \le n^2 + 7n^2 + 15n^2 = 23n^2$. That is the definition
   with $C = 23$ and $n_0 = 1$. The same works for every sum of powers: replace each power by the highest one, and add up the factors in front.
   (Leave out parts with a minus. They only make the cost smaller.) The part with the highest power is called the **dominant term**. It decides
   the class.
2. **Factors.** If $f(n) \le C \cdot g(n)$, then $3 f(n) \le 3C \cdot g(n)$. So a factor changes only the $C$ in the definition, not the class.
   It does not change the growth either. Let the cost be $c \cdot n^2$. Double the data: $c \cdot (2n)^2 = 4 \cdot c \cdot n^2$. The 4 comes from
   the square, and $c$ is still just $c$. A faster machine makes $c$ smaller, but it cannot change the 4. The factor belongs to the machine, the
   growth belongs to the method.
3. **The growth wins.** Plan A costs $a \cdot n^2$ and plan B costs $b \cdot n$. Plan B is better as soon as $a \cdot n^2 > b \cdot n$. Divide
   both sides by $a \cdot n$: $n > b / a$. Such a point always exists, however large $b$ is.

**When the constant wins.** Read point 3 the other way round: *below* $b / a$ the "bad" plan is the better one. This is not rare.

- **Little data.** A search over 319 texts compares the question with all 319 of them in 5 µs. No index can save much there.
- **A jump against a scan.** A hard disk needs about 10 ms to jump to another place. In the same time it reads 2 MB that lie side by side. So an
  index that needs 3 jumps is as slow as reading 6 MB.
- **Databases know this.** PostgreSQL counts 1 for the next page of a table (a block of 8 KB) and 4 for a page somewhere else. An index finds $m$
  rows on $m$ different pages. The whole table has 1,000 pages. So it compares $4m$ with 1,000, and from 250 rows on it reads everything.

**Five more things you will read.**

- *Two sizes.* One layer of a language model needs $12 \cdot T \cdot d^2 + 2 \cdot T^2 \cdot d$ multiplications for a text of $T$ tokens with $d$
  numbers each. You can't drop either part before you know which one is larger. They are equal at $T = 6d$. So write $O(T d^2 + T^2 d)$.
- *On average.* A hash table with at least as many buckets as keys looks at 2 keys or fewer per search, on average. That is **expected** $O(1)$.
  In the worst case all keys share one bucket, and it is $O(n)$ ([Hashing as fair throwing](../sketches/README.md#hashing-as-fair-throwing)).
- *The size of the answer.* A search index keeps a list for every word: the documents that contain it. It reads only the lists of the words in
  the question. So its cost follows the number of hits, not the number of all documents. Such a method is called **output-sensitive**.
- *Plus a constant.* $\log_2 n + O(1)$ means: $\log_2 n$ plus something that stays below a fixed number for every $n$.
- *Equal in the end.* $f \sim g$ ("f is asymptotically equal to g") means that $f(n) / g(n)$ comes as close to 1 as you like, if $n$ is large
  enough. Here the factor counts: $n^2 + 7n + 15 \sim n^2$, but $2n^2$ is not.

**Careful.** *"This step is O(1), so it is fast."* It only means that the cost does not grow with $n$. A question to a server on another
continent is $O(1)$, and takes 150 ms. And $O$ is an upper limit. It is true that $100n$ is $O(n^2)$, but useless. Give the smallest class that
fits.

**Your turn.** Every server of a fleet keeps one thread for each *other* server. (a) How many threads does one server of 1,000 have, and how many
do all of them have together? (b) The fleet doubles. What happens to both numbers? Write them in Big-O.

<details><summary>Answer</summary>

(a) 999 threads, and $1000 \cdot 999 = 999{,}000$ together. (b) 1,999 is 2 times as many, and $2000 \cdot 1999 = 3{,}998{,}000$ is 4 times as
many. So it is $O(n)$ for one server and $O(n^2)$ for the fleet. In November 2020 this stopped Amazon Kinesis for many hours: new servers were
added, and that pushed *every* server over its limit of threads.

</details>

**Where it is used.**
[databases: four joins, and how their work grows](https://github.com/aman1117/system-design/blob/main/databases/README.md#3-query-execution-plans-statistics-and-joins) ·
[partitioning: find a server in O(1), O(log N) or O(N)](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#54-choosing) ·
[rag: 319 texts need no index](https://github.com/aman1117/ml/blob/main/rag/README.md#8-vector-indexes-exact-ivf-pq-hnsw) ·
[transformer: when the square of the length takes over](https://github.com/aman1117/ml/blob/main/transformer/README.md#11-cost-why-long-context-is-expensive) ·
[estimation: threads that grow with the fleet](https://github.com/aman1117/system-design/blob/main/estimation/README.md#136-aws-kinesis-november-2020-a-resource-that-grew-with-the-fleet-postmortem)

---

## Halving: logarithmic time

**The question.** A map service has 200 million places. Their keys stand in one long sorted list. You are looking for one of them. You may look
at any position of the list, but every look costs time. How many looks do you need? Guess: a million, a thousand or 28?

**Small example.** Here are 15 sorted numbers. Find the first one that is at least 34.

```
2   3   5   8   12   17   21   23   30   34   41   47   53   60   71
```

1. Look at the middle one, 23. It is too small. The list is sorted, so all numbers before it are too small as well. 7 numbers are left.
2. The middle of these 7 is 47. It is large enough. So the first one is 47 or stands before it. Before it, 3 numbers are left.
3. The middle of these 3 is 34. Large enough. Only 30 is left before it.
4. 30 is too small. So the answer is 34.

4 looks for 15 numbers. This is **binary search**. Count the places where the answer can still be. At the start there are 16: any of the 15
numbers, or "none of them". Then 8, 4, 2 and 1.

![Five rows of cells, and in each row half of the cells become grey](images/halving.svg)

**What to look at:** the coloured part is what we still don't know. Every look removes half of it, wherever the answer is.

**In symbols.** For $n$ sorted entries, in the worst case:

```math
\text{looks} = \lceil \log_2 (n + 1) \rceil
```

In words: "how often can I halve $n + 1$ until 1 is left, rounded up" ([Logarithms](../exponents_logs/README.md#logarithms)). For 15 entries it
is $\log_2 16 = 4$. For a thousand it is 10, for a million 20, for a billion 30. The question asked for 200 million: **28**. A thousand times as
much data costs only 10 looks more.

**Why it is true.**

*It is always enough.* At the start there are $n + 1$ possible places. A look at the middle splits them into two halves, and the answer removes
one half. So after $k$ looks at most $(n + 1) / 2^k$ places are left (rounded up, if a half is not a whole number). As soon as $2^k \ge n + 1$,
one place is left, and the search is over.

*No method that only compares can do it with fewer.* A look has two possible results, "too small" or "large enough". So 3 looks have at most
$2 \cdot 2 \cdot 2 = 8$ different results. But there are 16 possible places. At least two places give exactly the same results
([The pigeonhole principle](../counting/README.md#the-pigeonhole-principle)), and no method can tell which of the two is right. In general you
need $2^k \ge n + 1$. (If you know how the keys are spread, you can aim better than at the middle. Nobody opens a dictionary in the middle to
find a word with W.)

**When the constant wins.** A billion keys are in a file on a hard disk, 200 keys per page. That is 5 million pages. Halving jumps from page to
page: 23 jumps of 10 ms make 0.23 s. A **B-tree** uses all 200 keys of a page. One jump tells it which of 200 parts is the right one, not only
which of 2. It needs 4 jumps, 0.04 s. Both are $O(\log n)$, because

```math
\log_{200} n = \frac{\log_2 n}{\log_2 200} \approx \frac{\log_2 n}{7.6}
```

The base of the logarithm is only a constant factor. Big-O drops it. Your users don't.

![Time to find one record on a hard disk with three methods, for files from 10 KB to 1 TB](images/jumps.svg)

**What to look at:** for small files the orange line is the lowest: read everything. It is the only method here that is $O(n)$. For large files
the tree wins. Halving makes the most jumps, because it reads a whole page and uses one key of it.

Memory has jumps, too. This is one run of `./run complexity/race`:

| Numbers in the list | 15 | 8,191 | 33,554,431 |
|---|---|---|---|
| Looks | 4 | 13 | 25 |
| Time of the search | 8 ns | 29 ns | 1,500 ns |
| Time of one look | 2 ns | 2 ns | 60 ns |

From the second to the third list the looks double, but the time grows about 50 times. The long list does not fit into the caches of the
processor, so many looks wait for the main memory. And in very short lists, up to about 30 numbers, reading from the front was faster than
halving.

**The same idea in other places.** Wherever one question removes a fixed share of what is left, you will find a logarithm.

| Name | What it does | Cost | Used for |
|---|---|---|---|
| Bisection | halves any range in which the answer to a question changes once, from "no" to "yes" | $\log_2$ of the number of candidates | the smallest pool that is large enough; the first bad change in a batch; a position written as bits; [solving equations](../numerics/README.md#solving-equations-by-search) |
| Doubling search | tries 1, 2, 4, 8, ... until it is past the answer, then halves | about $2 \log_2$ of the distance | finding the ids of a short list in a long one; a search radius that is large enough |
| B-tree | each page tells which of 200 parts is the right one | $\log_{200} n$ jumps | database indexes ([Trees](../graphs/README.md#trees)) |
| Merkle tree | compares two hashes per level and follows the one that differs | $2 \cdot 14 + 1 = 29$ hashes for 50,000 keys, if each block at the bottom has about 3 keys | finding the one key in which two copies differ |
| Skip list | a sorted list with fast lanes: one entry in four, by chance, also stands in the next lane | about $4 \log_4 n$ on average: 53 for 100 million | leaderboards, the newest data of an [LSM-tree](#amortized-cost) |
| Fenwick tree | keeps the sums of blocks of 1, 2, 4, 8, ... neighbours | at most $\log_2 (n + 1)$ additions for the sum of the first $k$ entries, for any $k$ | how many players are better than me? |
| Segment tree | keeps the largest value of each half, each quarter, each eighth, ... of the list | at most $2 \log_2 n$ blocks for any range (if $n \ge 2$) | the best completion of a prefix |
| Trie | one level per letter | the length of the word, whatever $n$ is | completing a word; prompts that start in the same way |
| Adding in pairs | $W$ machines add their numbers in pairs, then the pairs in pairs, and send the sum back the same way | $2 \lceil \log_2 W \rceil$ rounds: 20 for 1,000 | adding up the gradients of many GPUs |
| Two levels | finds the block, then the entry: $\sqrt{n}$ blocks with $\sqrt{n}$ entries each | $2\sqrt{n}$, no logarithm: 632 for 100,000 | vector indexes, skip pointers |

**From a product to a sum.** A signature has 64 digits with 16 possible values each. That makes $16^{64}$ signatures, far too many to try. But
suppose the checker compares digit by digit and stops at the first wrong one. Then the time of its answer tells you how many digits are right.
Now you can find one digit after the other, with at most 16 tries for each: $64 \cdot 16 = 1024$ tries. A question that gives a hint after each
part turns a product into a sum. That is good for a search and bad for a password.

**Careful.** *"Halving works for every list."* Only if one look decides about everything on one side. Look for 9 in the list 3, 9, 1, 7, 5. The
middle is 1, too small, so you throw away the left half, and the 9 with it.

**Your turn.** You want the smallest number of database connections for which fewer than 1% of the requests have to wait. It is somewhere from 1
to 128. One load test takes 10 minutes. (a) How long does it take to test 1, 2, 3, ... in the worst case? (b) And with halving? (c) What must be
true, so that halving works?

<details><summary>Answer</summary>

(a) Up to 127 tests, more than 21 hours. (If 127 fails, it must be 128.) (b) 128 candidates, $\log_2 128 = 7$ tests, 70 minutes. (c) One more
connection must never make the waiting worse. Then "fewer than 1% wait" is "no, no, ..., no, yes, yes, ...": it changes only once.

</details>

**Where it is used.**
[databases: from reading every page to reading four](https://github.com/aman1117/system-design/blob/main/databases/README.md#2-indexes-from-read-every-page-to-read-four-pages) ·
[storage engines: B-tree pages with hundreds of keys](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#9-btrees-pages-fan-out-splits-and-the-buffer-pool) ·
[search: 148 ids in a list of 9,918](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#4-boolean-and-phrase-queries-intersecting-postings-fast) ·
[leaderboard: the rank of a player among 100 million](https://github.com/aman1117/system-design/blob/main/interviews/21-leaderboard.md#61-which-data-structure-gives-a-rank) ·
[API design: a signature guessed digit by digit](https://github.com/aman1117/system-design/blob/main/api_design/README.md#7-webhooks-done-right)

---

## Amortized cost

**The question.** You append a million records to a growing array, like `std::vector`. When the array is full, a larger one is needed, and *all*
records must be copied into it. Rule 1 makes the new array 1,000 places larger. Rule 2 makes it twice as large. How many copies does each rule
make in total? Guess.

**Small example.** Rule 2, with room for one record at the start. A step is one write: the new record, or the copy of an old one.

| Append number | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|
| Copies | 0 | 1 | 2 | 0 | 4 | 0 | 0 | 0 | 8 |
| Steps | 1 | 2 | 3 | 1 | 5 | 1 | 1 | 1 | 9 |

These are 24 steps for 9 appends, 2.7 on average. The expensive appends come less and less often. Now a million records:

- Rule 1: $1000 + 2000 + \dots + 999{,}000 = 499{,}500{,}000$ copies. That is **500** per record.
- Rule 2: $1 + 2 + 4 + \dots + 524{,}288 = 1{,}048{,}575$ copies. That is **1** per record.

![Bars for the steps of 34 appends, and the total number of copies with both rules](images/doubling.svg)

**What to look at:** on the left, the tall bars are rare, and the average (green) never passes 3. On the right, 20,000 records are enough to see
that rule 1 bends upward.

**In symbols.** The **amortized cost** of an operation is the cost of a long series, shared equally:

```math
\text{amortized cost} = \frac{\text{cost of } n \text{ operations together}}{n}
```

With rule 2 it is below 3 for every $n$. So an append is **amortized** $O(1)$. With rule 1 it grows like $n / 2000$, so it is $O(n)$.

**Why it is true.** Two proofs that the average stays below 3.

*Add everything up.* The copies are $1 + 2 + 4 + \dots + 2^k$, where $2^k$ is the size of the last array that was copied. It was full, and then
one more record came. So $2^k < n$. The sum is one less than its next term, $2^{k+1} - 1$
([Geometric sums](../sequences_sums/README.md#geometric-sums)), so it is less than $2n$. The $n$ new records need $n$ writes. Together: less than
$3n$ steps.

*Save for later.* Every append pays 3 coins. One coin pays for its own write. Two go into a savings box. Now an array with 16 places is full.
Since the last move, 8 new records came in, and they put $8 \cdot 2 = 16$ coins into the box. Copying 16 records costs 16 coins. It is the same
for every size: at least half of the records in a full array are new, and each new one brings the coins for two copies. So the box always has
enough, and 3 coins per append pay for everything.

The second proof is the one to remember. It shows what is needed: **between two expensive steps there must be enough cheap ones, and the more
expensive the step, the more of them.** Rule 1 fails here. Only 1,000 new records pay for the next move, but the number of copies grows each
time.

**A database that cleans up.** Many databases never change a record in its place. They append the new version, and the old one becomes garbage.
When a share $d$ of the files is garbage, they copy the living records into new files. Take 100 MB of living data and $d = 0.5$, half. A cleaning
starts when there are 100 MB of garbage. By then 100 MB of new data have come in, and the cleaning copies 100 MB. So every new byte is written
twice. The same for any $d$: when the cleaning starts, the $L$ living bytes are the share $1 - d$ of the files. So the files have
$\frac{L}{1 - d}$ bytes, and $L \cdot \frac{d}{1 - d}$ of them are garbage. As many new bytes have come in, and $L$ bytes are copied. That makes
$\frac{1 - d}{d}$ copies for each new byte, and with the byte itself:

```math
\text{bytes written for each new byte} = 1 + \frac{1 - d}{d} = \frac{1}{d}
```

This number is called **write amplification**. (It can be much worse: a store that rewrites whole files to change 1.5 GB of rows can write 2 TB,
1,300 times as much.) It is 2 for $d = 0.5$ and 5 for $d = 0.2$. With $d = 0.8$ it is only 1.25, but then the files are $\frac{1}{1 - d} = 5$
times as large as the living data.

![Size of the files over time, and the two prices for every d](images/cleaning.svg)

**What to look at:** on the left, the files grow from 100 to 200 MB, again and again. Each drop copies the blue part. On the right, you can save
writes or space, but not both.

**Small pieces, merged.** An **LSM-tree**, the storage of many databases, writes many small sorted files and merges them later: for example 4
small ones into a medium one, 4 medium ones into a large one, and so on. A record is copied only when its file is merged, and then its file
becomes 4 times as large. With 500 small files that can happen at most 4 times, because $\log_4 500 \approx 4.5$. So each record is copied at
most 4 times, not 500 times. Search indexes and vector indexes take in new data in the same way.

**Two more ways to share a cost.**

- *One expensive step for a whole batch.* A disk needs 1 ms to make a write safe. If 50 transactions share this step, it costs 0.02 ms for each
  ([Cost models](../units/README.md#cost-models)). Memory can be shared in the same way: if 64 weights of a model share one scale (a common
  factor) of 32 bits, each of them pays half a bit.
- *Count what can happen to one item.* You always want to know the largest of the last 100 values. Keep a list of candidates. A new value throws
  out all smaller candidates before it, sometimes many at once. (They are smaller and also older, so they can never be the largest again.) But
  every value comes in once and goes out at most once. So $n$ values need at most $2n$ steps, however long the window is.

**When the constant wins.** Every growth factor above 1 is amortized $O(1)$, because the copies are always a geometric sum. But a factor of 1.1
makes about 10 copies per record, and a factor of 2 only one or two. Right after a move, 9% of the places are empty with the first, and 50% with
the second. Big-O calls them equal. The choice between copies and memory is yours: `./run complexity/growing_array --factor 1.1`.

**Careful.** *"An append is O(1), so no append is slow."* One of our million appends copies 524,288 records. The amortized cost is a promise
about the sum, not about one step. If every single step must be fast, as in a stock exchange, make the array large enough before you start
(`reserve`). It is also not a statement about luck. Nothing here is random: the limit holds in every run.

**Your turn.** A store cleans its files as soon as 25% of them is garbage. (a) How many bytes does it write for each new byte? (b) How large do
the files become, compared with the living data?

<details><summary>Answer</summary>

(a) $1 / 0.25 = 4$: the new byte and 3 copies. (b) $1 / 0.75 \approx 1.33$ times as large. Check it with
`./run complexity/growing_array --dead 0.25`.

</details>

**Where it is used.**
[storage engines: cleaning a log, and the curve behind it](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#4-a-hash-index-bitcask) ·
[storage engines: two ways to merge files](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#7-compaction-leveled-vs-tiered-and-the-life-of-a-tombstone) ·
[caching: the hand of the CLOCK clears only bits that a hit has set](https://github.com/aman1117/system-design/blob/main/caching/README.md#5-eviction-i-fifo-lru-clock-and-lfu-in-o1) ·
[object storage: bytes copied for each byte that is freed](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#64-background-work-scrubbing-repair-garbage-collection-and-lifecycle) ·
[serving: a step that many users share](https://github.com/aman1117/ml/blob/main/serving/README.md#3-prefill-vs-decode-ttft-and-tpot)

---

## Sorting and merging

**The question.** A search engine has given a score to each of 1 million documents. The user sees only the best 10. The simple way is to sort all
scores and to take the first 10. This needs almost 19 million comparisons. How few are enough, if you want only the best 10? Guess.

**Small example.** Everything in this lesson is built from **merging**: two sorted lists become one. Take [2, 5, 9] and [3, 4, 10]. Compare the
first numbers of what is left, and move the smaller one to the result. (If they are equal, take either one.)

| Compare | Smaller one | Result so far |
|---|---|---|
| 2 and 3 | 2 | 2 |
| 5 and 3 | 3 | 2 3 |
| 5 and 4 | 4 | 2 3 4 |
| 5 and 10 | 5 | 2 3 4 5 |
| 9 and 10 | 9 | 2 3 4 5 9 |
| only 10 is left | | 2 3 4 5 9 10 |

5 comparisons for 6 numbers. Every comparison moves one number to its place, and the last number needs none. So two lists with $m$ and $n$
numbers need at most $m + n - 1$ comparisons.

This is also a way to sort. A single number is a sorted list. Merge single numbers into pairs, pairs into fours, fours into eights. For the 8
numbers in the picture this takes $4 + 6 + 7 = 17$ comparisons. With all pairs it would be 28 comparisons. The method is called **merge sort**.

![Eight single numbers are merged into pairs, fours and one sorted list](images/merge_sort.svg)

**What to look at:** there are only 3 rounds, because 8 can be halved 3 times. No round needs more than 8 comparisons.

**In symbols.** For $n$ items:

```math
\text{comparisons} \le n \cdot \lceil \log_2 n \rceil
```

In words: "the number of items times the number of rounds". For 8 items this is at most $8 \cdot 3 = 24$, and we needed 17. For a million it is
at most 20 million. So sorting is $O(n \log n)$.

**Why it is true.**

*Merge sort needs no more.* Each round makes the sorted pieces twice as long. After $k$ rounds they have $2^k$ items, so $\lceil \log_2 n \rceil$
rounds are enough. Within a round every comparison moves one item to its place, so a round needs fewer than $n$ comparisons.

*No method that only compares can be much better.* 8 different numbers can stand in $8! = 40{,}320$ orders
([Orders](../counting/README.md#orders-permutations-and-factorials)). A comparison has two possible results, so 15 comparisons have at most
$2^{15} = 32{,}768$ different results together. That is less than 40,320. So two different orders give the same results, and the method moves
both in the same way. But they need different moves, so one of them ends up wrong. 8 numbers need at least 16 comparisons in the worst case. For
$n$ numbers you need $2^k \ge n!$. The larger half of the factors of $n!$ are at least $n/2$ each, so $n! \ge (n/2)^{n/2}$ and
$k \ge \frac{n}{2} \log_2 \frac{n}{2}$. This grows like $n \log n$, too.

**The best 10 without sorting.** A **heap** is a tree of numbers, filled level by level, in which no number is larger than the two below it. So
the smallest is always on top. If you replace the top, the new number sinks: as long as it is larger than one of the two below it, it changes
places with the smaller of them. A tree with $k$ numbers has about $\log_2 k$ levels, so this takes $O(\log k)$ steps.

This merges many lists at once: keep the first number of every list in the heap, take the smallest one out, and put in the next number of the
same list. And it finds the best 10. Keep the best 10 scores so far in a heap. The weakest of them is on top. Ask every new score one question:
are you larger than the top? If not, forget it. If yes, it replaces the top.

![Four sorted lists merged with a heap, and the comparisons per score for sorting and for a heap of ten](images/heap.svg)

**What to look at:** on the left, the smallest number of all lists is always on top, so four numbers in the heap are enough. On the right,
sorting needs more and more comparisons for each score. The heap of 10 needs about one.

One run with a million random scores took 1,000,583 comparisons instead of 18.7 million. (Fewer than 999,990 comparisons are impossible: every
score that is not one of the best 10 must lose at least one comparison.) Only 131 scores ever entered the heap. Why so few? The first 10 always
enter. After them, score number $i$ is one of the best 10 *so far* with probability $10 / i$, if the order is random. Add this up for all scores,
and you get about 125 ([Harmonic sums](../sequences_sums/README.md#harmonic-sums)). In the worst case every score is better than all before it.
Then all of them enter, and the cost is $O(n \log k)$ for the best $k$. The top of the heap is the 10th largest score, so a heap finds the $k$-th
largest number as well.

| Task | Idea | Cost |
|---|---|---|
| Merge $k$ sorted lists with $n$ items together | a heap with one item of each list | $O(n \log k)$ |
| Sort more data than fits into memory (*external sort*) | sort pieces that fit, write them to disk, merge the pieces | every item is written and read twice |
| The next page from 64 sorted shards (parts of the data on different servers) | take only the first $L$ items after the last page from each, and merge | $64 L$ items, however deep the page is |
| The newest 1,000 lines that match | the data is sorted by time, so read from the newest and stop early | only the part that you read |
| Data that is almost sorted: no item is more than $k$ places away from its right place | a heap with $k + 1$ items | $O(n \log k)$ |
| The most frequent pair, while the counts change | a heap; an entry that comes out with an old count is thrown away (*lazy deletion*) | $O(\log n)$ for each change |

What you sort *by* is your own decision. An ad system does not sort by the price per click. It sorts by price times click rate, the money that it
expects from one view.

**When the constant wins.** Sorting functions switch to a "bad" method for small pieces. The `std::sort` of GCC leaves pieces of up to 16 numbers
to insertion sort (move each number to the left until it fits), which is $O(n^2)$ but has very cheap steps. And jumps decide again: a web crawler
has 1.8 million new addresses and wants to know which of them are among the 1.6 billion known ones. For each known address, a sorted file of 12.5
GB contains a hash of 8 bytes. One jump of 10 ms for each address takes 5 hours. Sorting the new ones and reading the whole file once next to
them takes about a minute. The second way reads almost 900 times as many entries.

**Careful.** *"To find the best of all, take the best of each part."* For documents this is right. If a document is one of the best 10 of all, at
most 9 beat it, so at most 9 beat it in its own part, and its part sends it. But it is wrong for *sums*. Server 1 counted 10 clicks for x and 9
for y. Server 2 counted 10 for z and 9 for y. Each one sends its best, x and z, both with 10. The true winner is y with 18.

**Your turn.** 64 sorted files with 1 million numbers each should become one sorted file. (a) You merge two files at a time, in rounds. How many
rounds, and at most how many comparisons? (b) Your colleague puts all numbers together and sorts them. Compare.

<details><summary>Answer</summary>

(a) $64 = 2^6$, so 6 rounds with fewer than 64 million comparisons each: at most 384 million. (A heap with 64 entries does it in one round. Then
every number is read only once, which matters on a disk.) (b) $\log_2(64 \text{ million}) \approx 26$ rounds, up to 1.66 billion comparisons.
That is 4 times as many, because the order that was already there is thrown away.

</details>

**Where it is used.**
[search: the best 10 of a million, with a heap](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#5-ranking-from-tf-idf-to-bm25-top-k-with-a-heap-and-wand) ·
[stream processing: merge sorted runs that don't fit into memory](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#2-mapreduce-map-shuffle-reduce) ·
[storage engines: many sorted files read as one](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#6-sstables-and-lsm-trees) ·
[tokenizer: a heap finds the most frequent pair](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#making-training-fast-incremental-pair-counts) ·
[web crawler: sort and scan instead of a jump per address](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#62-url-dedup-normalization-the-bloom-filters-real-semantics-traps)

---

## Remember instead of recompute

**The question.** A chat model writes an answer of 1,000 tokens, one after another. To choose the next token it looks at all tokens before it.
The simplest program sends the whole text through the model again for every new token. How many tokens go through the model in total? Guess:
1,000, 10,000 or 500,000?

**Small example.** Take 4 tokens. The first pass has 1 token, the second 2, then 3, then 4. Together: $1 + 2 + 3 + 4 = 10$. But the second pass
computes for token 1 exactly what the first pass has already computed. If the program keeps these numbers, every pass has only one new token.
Together: 4.

For 1,000 tokens it is $1000 \cdot 1001 / 2 = 500{,}500$ against 1,000.

![Two staircases of eight rows: without a cache every old token is computed again, with a cache it is remembered](images/cache.svg)

**What to look at:** every row is one pass. The blue squares are new work. The orange ones are the same work again.

The numbers that the model keeps are called the *key* and the *value* of a token, so this memory is called the **KV cache**.

**In symbols.** You are asked many questions, and some come again. If you keep every answer:

```math
\begin{aligned}
\text{time} &= \text{different questions} \cdot \text{time for one} \\
\text{memory} &= \text{different questions} \cdot \text{size of one answer}
\end{aligned}
```

Without the memory, every repeated question costs its time again. In the example there are 10 questions, but only 4 different ones. The price is
the memory. LLaMA-2 with 7 billion weights keeps half a megabyte for one token. A text of 1,000 tokens needs half a gigabyte, for each user.
Keeping the answers of a function is called **memoization**.

**Why it is true** that a stored answer is as good as a new one. A stored answer stays right as long as nothing changes that it depends on. In
such a model a token may look only at itself and at the tokens *before* it. So the key and the value of token 3 are computed from tokens 1, 2 and
3, in every layer. Token 4 can't change them, and no later token can. The same computation with the same inputs gives the same numbers. (In some
models the key also contains the place of the token in a window of fixed length. When the window moves, all places change, and every stored key
becomes useless.)

Not everything becomes free. The new token is still compared with every stored key: $1 + 2 + 3 + \dots$ comparisons, which is $O(n^2)$ for the
whole text. Without the cache, *every* pass makes all these comparisons again, and that is $O(n^3)$: 167 million instead of 500,500 for 1,000
tokens.

**A second example: how far is a typing error?** Somebody types "sytem". How many letters must change to get "system"? The **edit distance** is
the smallest number of steps, where a step deletes, inserts or replaces one letter. Steps at different letters don't disturb each other, so you
can do them from left to right. Then look only at what happens to the *last* letters. There are three ways:

- delete the last letter of the first word, and solve the rest,
- insert the last letter of the second word, and solve the rest,
- keep the last letter if both words end with the same one (free), or replace it, and solve the rest.

Let $D(i, j)$ be the distance between the first $i$ letters of the first word $a$ and the first $j$ letters of the second word $b$. Then

```math
D(i, j) = \min \bigl( D(i - 1, j) + 1, \quad D(i, j - 1) + 1, \quad D(i - 1, j - 1) + [a_i \ne b_j] \bigr)
```

The bracket is 1 if the last letters $a_i$ and $b_j$ are different, and 0 if they are equal. At the edges, $D(i, 0) = i$ (delete everything) and
$D(0, j) = j$ (insert everything). A function that calls itself with smaller inputs is called **recursive**.

Written directly as a function, this formula makes 5,479 calls for our two short words. But there are only $6 \cdot 7 = 42$ *different*
questions: 0 to 5 letters of one word, 0 to 6 of the other. So write the answers into a table, small ones first. For two words with 20 letters it
is $21 \cdot 21 = 441$ cells instead of $3.9 \cdot 10^{14}$ calls. Solving a large question from a table of smaller ones is called **dynamic
programming**.

![The table for sytem and system with the cheapest path, and the three ways into a cell](images/edit_distance.svg)

**What to look at:** follow the green cells. They go down the diagonal while the letters are equal, and take one step to the right where the "s"
is missing. The answer stands in the last cell: 1.

*Why may you use the best answers of the smaller questions?* Suppose the cheapest way for the whole words ends with "delete the last letter".
What comes before is a way for the rest. If there were a cheaper way for the rest, you could put it in its place, and the whole would become
cheaper, too. But it was the cheapest already. So the rest is always solved in the best way.

**The same idea in other places.**

| What is kept | What it saves |
|---|---|
| for every word, the list of documents that contain it (*inverted index*) | a search reads 2 or 3 lists, not all documents |
| a table of partial products for one question | a vector score becomes 16 look-ups instead of 128 multiplications |
| the count of every pair of neighbours | a tokenizer glues the most frequent pair together, again and again: it corrects the few counts that change and does not count the whole text again |
| the next and the previous item of each item (*linked list*) | two neighbours are glued together without moving all others |
| every state that a search has already seen | the search never enters a state twice: 10 operations have $10!$ orders, but only $2^{10}$ sets of finished ones |
| the gradients of the later layers | one backward pass is enough for all weights ([Jacobians and why reverse mode is cheap](../backprop/README.md#jacobians-and-why-reverse-mode-is-cheap)) |
| for every access, the number of different keys since the last use of this key, itself included (*stack distance*) | one pass over the log gives the hit rate of an LRU cache ("least recently used" goes out first) of *any* size: a hit is an access whose distance is at most the size |
| for every road, the best path that ends there (*Viterbi algorithm*) | 100 GPS points with 5 possible roads each: $100 \cdot 5 \cdot 5$ steps, not $5^{100}$ paths |

**When the constant wins.** Memory is not free.

- *Cheap answers.* One jump into the main memory takes about 100 ns, and a processor does hundreds of additions in this time. So don't store what
  is cheap to compute.
- *The price of memory.* A web crawler asks for every new page if a similar one is known. With 20 tables (1.6 TB) it must check 47 candidates,
  with 4 tables (320 GB) 610,000. The design with 4 tables is better: these candidates lie side by side, only 4.9 MB in all, and the memory costs
  a fifth.
- *Forget on purpose.* [Training](https://github.com/aman1117/ml/blob/main/distributed/README.md#5-activation-checkpointing) keeps the output of
  each of 36 layers for the way back. If you keep only every 6th and compute the others again when you need them, 12 are enough at any moment: 6
  kept ones and 6 of the part that you are working on. The price is at most one more way forward, a third more work.

**Careful.** *"The cache gives the same answer as the function."* Only if its key contains *everything* that the answer depends on. A test
program for language models stored answers under the weights, the question and the settings. Then somebody changed the code that draws the random
tokens. The key was still the same, so the program silently returned the old answers. Now the version of the code is part of the key.

**Your turn.** A user sends a question of 2,000 tokens, and the model answers with 400. How many tokens go through the model (a) without a cache,
(b) with one?

<details><summary>Answer</summary>

(a) The first token of the answer needs a pass with 2,000 tokens, the last one a pass with 2,399. The average is 2,199.5, and there are 400
passes: 879,800 tokens. (b) 2,000 once, then one token for each of the other 399 passes: 2,399. That is 367 times fewer.

</details>

**Where it is used.**
[transformer: the KV cache, and what stays quadratic](https://github.com/aman1117/ml/blob/main/transformer/README.md#10-generation-sampling-and-the-kv-cache) ·
[tokenizer: correct the counts instead of counting again](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#making-training-fast-incremental-pair-counts) ·
[consensus: a search that skips the states it has seen](https://github.com/aman1117/system-design/blob/main/consensus/README.md#3-checking-linearizability-is-this-history-legal) ·
[llama: the time per token stays the same, however long the text is](https://github.com/aman1117/ml/blob/main/llama/README.md#9-generation-with-a-sliding-kv-cache) ·
[evals: the cache key that missed something](https://github.com/aman1117/ml/blob/main/evals/README.md#3-anatomy-of-an-eval-harness)

---

## Greedy choices

**The question.** Two harmful posts wait for one reviewer. Post A is seen by 6 people per minute, and its review takes 10 minutes. Post B is seen
by 4 people per minute, and its review takes 2 minutes. A post disappears when its review is finished. Which one should be first, so that as few
people as possible see a harmful post?

**Small example.** Count the people.

- A first: A disappears after 10 minutes, $6 \cdot 10 = 60$ people. B has to wait and disappears after 12 minutes, $4 \cdot 12 = 48$ people.
  Together **108**.
- B first: B disappears after 2 minutes, $4 \cdot 2 = 8$ people. A disappears after 12 minutes, $6 \cdot 12 = 72$ people. Together **80**.

B first, although A does more harm. What counts is the harm per minute *of work*: A has $6 / 10 = 0.6$, B has $4 / 2 = 2$. Now post C arrives
with 3 people per minute and a review of 3 minutes: $3 / 3 = 1$. The rule "largest number first" gives the order B, C, A. Here are all orders:

| Order | A B C | A C B | B A C | **B C A** | C A B | C B A |
|---|---|---|---|---|---|---|
| People | 153 | 159 | 125 | **113** | 147 | 119 |

A method that always takes the choice that looks best right now, and never comes back to it, is called **greedy**. Here greedy finds the best
order of all.

![The harm of both orders as areas: the red part is the harm while a post waits](images/swap.svg)

**What to look at:** the areas are people. Blue and orange are the same on both sides. Only the red area changes: the harm of the post that has
to wait.

**In symbols.** Post $i$ does harm $h_i$ per minute, and its review takes $t_i$ minutes. If post $i$ is finished at the time $F_i$, the total
harm is $\sum_i h_i \cdot F_i$. It is smallest if you take the posts in the order of

```math
\frac{h_i}{t_i}, \quad \text{the largest first}
```

In words: "harm per minute, divided by the minutes of work". This is **Smith's rule** from 1956.

**Why it is true.** The proof is an **exchange argument**: take any plan that breaks the rule, and show that one small swap makes it better. (A
plan is an order of the posts. A break between two reviews would only make everything later.)

1. If a plan breaks the rule, then somewhere two posts stand directly after each other, first $x$, then $y$, with $h_x / t_x < h_y / t_y$. (If
   this happened nowhere, the numbers would never go up from one post to the next. That is the order of the rule.)
2. Swap these two. All other posts finish at the same time as before, because $x$ and $y$ together need the same time in both orders.
3. $y$ is finished $t_x$ minutes earlier. That saves $h_y \cdot t_x$. And $x$ is finished $t_y$ minutes later. That costs $h_x \cdot t_y$.
4. Multiply $h_x / t_x < h_y / t_y$ by both times: $h_x \cdot t_y < h_y \cdot t_x$. So the swap saves more than it costs.

So a plan that breaks the rule is never the best one. There are only finitely many plans, so there is a best one, and it follows the rule. (With
equal numbers a swap changes nothing.) For A before B, the swap saves $4 \cdot 10 = 40$ and costs $6 \cdot 2 = 12$. That is the step from 108 to 80.

**When greedy fails.** Two riders want a car. Driver 1 is 1 minute from rider 1 and 2 minutes from rider 2. Driver 2 is 2 minutes from rider 1
and 10 minutes from rider 2. Greedy gives rider 1 the nearest driver, and rider 2 has to wait 10 minutes: 11 minutes together. The other pairs
need only $2 + 2 = 4$. The first choice took away what somebody else needed more.

![Riders and drivers with the greedy and the best pairs, and boxes filled in two orders](images/greedy_fails.svg)

**What to look at:** on the left, one minute saved for rider 1 costs rider 2 eight minutes. On the right, the same four parcels need 3 boxes or 2.

**Packing.** Boxes have room for 10. The parcels 4, 5, 5, 6 come one after another, and each goes into the first box with enough room. That needs
3 boxes. With the largest first, 6, 5, 5, 4, it needs 2. "Largest first" is a good rule, but it is not always the best either: 5, 4, 3, 3, 3, 2
need 3 boxes that way, although 5 + 3 + 2 and 4 + 3 + 3 fill two. Nobody knows a method that is always best *and* fast. The question "do these
parcels fit into 5 boxes?" is **NP-complete**: a fast method for it would also solve thousands of other hard problems, and most experts believe
that there is none.

But "first box with room" has a guarantee: it never needs more than twice as many boxes as the best packing. Why? At most one box is half full or
less. (If two were, the parcels of the later one would have fitted into the earlier one.) So with $b$ boxes, at least $b - 1$ of them are more
than half full. The parcels fill more than $(b - 1)/2$ boxes, and the best packing needs at least that many. So $b - 1$ is less than twice the
best number, and $b$ is at most twice the best number.

| Greedy rule | Always the best? |
|---|---|
| Cache: throw out the key whose next use is farthest away (*Belady*) | Yes, another swap proves it. But the rule must know the future, so real caches can only be compared with it. |
| One worker, waiting tasks with deadlines: the earliest deadline first | Yes. If any order meets all deadlines, this one does. The same swap of two neighbours proves it. |
| 10 parts of the data on 4 servers: two servers get 3 parts, two get 2. Give the third part to those that hold the most already. | Yes, it moves the fewest parts. |
| Fill a piece of text with whole sentences until the next one does not fit | Yes, it gives the fewest pieces. |
| An idle worker takes the next task, or the least loaded server takes the next customer | No: for the tasks 1, 1, 2 two workers need 3 minutes instead of 2. But it is never worse than twice the best time. All workers are busy until the task that ends last begins, so it begins no later than the best time. And alone it takes no longer than the best time. |
| Take the most valuable item *per size* until nothing fits (*knapsack*) | No: sizes 6, 5, 5 with values 7, 5, 5 and room for 10. It takes 7, the best is $5 + 5 = 10$. |
| Tokenizer: merge the most frequent pair, again and again | No: two merges turn `aaabaab` into 4 tokens, but 3 are possible. (It has another advantage: a small vocabulary is the start of every larger one.) |
| Write a text: always take the most likely next word | No: a first word with probability 0.6 may lead to at most $0.6 \cdot 0.5 = 0.30$, and one with 0.4 to $0.4 \cdot 0.9 = 0.36$. |
| Walk through a graph, always to the neighbour that is closest to the goal | No: it can get stuck. So vector indexes follow several paths at once. |

**Skip what cannot win.** You look for the best 10 documents, and the 10th best so far has 7.2 points. The next document contains only words that
can give 5.1 points at most. You need not compute its score. This is called **pruning** (or *branch and bound*, if you search through whole
plans). Unlike a greedy choice it never changes the result, because it drops only what is proven to lose. In the search engine of the
system-design repo, only 13.4% of the matching documents had to be scored. The same thought tells a map when to stop: if the 10th nearest café is
300 m away and everything outside the searched area is at least 400 m away, the search is over.

**Backwards from the end.** The last possible start is the deadline minus the time that you need. If your database is full in 14 months and
moving takes 6, start before month 8 is over. With several steps, go backwards from the last one.

**Careful.** *"The rule was right for my examples, so it is right."* For A, B and C the rule "shortest review first" also gives B, C, A. Now take
post D with 100 people per minute and 3 minutes, and E with 1 person per minute and 2 minutes. Shortest first: $1 \cdot 2 + 100 \cdot 5 = 502$
people. D first: $100 \cdot 3 + 1 \cdot 5 = 305$. If you have no proof, compare your rule with *all* orders of small random examples. A wrong
rule usually fails quickly. And check if you need a rule at all: finding the best pairs for 150 riders and drivers takes about
$150^3 \approx 3.4$ million steps, a few milliseconds.

**Your turn.** Three posts: X (10 people per minute, 5 minutes), Y (1 person, 1 minute), Z (12 people, 8 minutes). (a) Which order is the best?
(b) How many people is that? (c) What happens with "most people first" and with "shortest first"?

<details><summary>Answer</summary>

(a) $10 / 5 = 2$, $1 / 1 = 1$ and $12 / 8 = 1.5$. So X, Z, Y. (b) X is finished after 5 minutes, Z after 13, Y after 14: $50 + 156 + 14 = 220$
people. (c) Z, X, Y gives $96 + 130 + 14 = 240$. Y, X, Z gives $1 + 60 + 168 = 229$.

</details>

**Where it is used.**
[content moderation: which case first](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#63-review-queues-virality-aware-priority-slas-and-wellbeing) ·
[caching: the best possible rule, if you knew the future](https://github.com/aman1117/system-design/blob/main/caching/README.md#6-eviction-ii-arc-w-tinylfu-s3-fifo-and-beladys-ceiling) ·
[ride hailing: the nearest driver is not the best one](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#62-matching-nearest-is-not-best) ·
[tokenizer: merge the most frequent pair](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#3-the-bpe-training-algorithm) ·
[cluster scheduler: fit all tasks on few machines](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#61-multi-dimensional-bin-packing-and-scoring)

---

## Limits of parallel speed-up

**The question.** A job takes 100 minutes on one machine. 95 of these minutes can be divided among many machines. 5 minutes cannot: at the end
one machine has to put the results together. You rent 1,000 machines. How many times faster is the job? Guess: 1,000 times, 500 times or 20
times?

**Small example.**

| Machines | The part that is divided | The part that is not | Total | Times faster |
|---|---|---|---|---|
| 1 | 95 min | 5 min | 100 min | 1 |
| 2 | 47.5 min | 5 min | 52.5 min | 1.9 |
| 10 | 9.5 min | 5 min | 14.5 min | 6.9 |
| 100 | 0.95 min | 5 min | 5.95 min | 16.8 |
| 1,000 | 0.095 min | 5 min | 5.095 min | 19.6 |

The 5 minutes stay, whatever you do. So the job can never be more than $100 / 5 = 20$ times as fast. 100 machines already give 16.8, and the next
900 add only 2.8.

**In symbols.** The **speed-up** is the old time divided by the new time. Let $s$ be the share of the work that cannot be divided, a number
between 0 and 1, here $s = 0.05$. With $n$ workers:

```math
S(n) = \frac{1}{s + \frac{1 - s}{n}} < \frac{1}{s}
```

In words: "one, divided by the share that stays plus the rest shared by $n$". This is **Amdahl's law**. For 10 machines it gives
$1 / (0.05 + 0.095) \approx 6.9$.

**Why it is true.** Call the old time 1. It has two parts, $s$ and $1 - s$. The first part stays. The second part takes at best $(1 - s)/n$, if
all workers are busy all the time. So the new time is $s + (1 - s)/n$, and the speed-up is 1 divided by it. The second part is always more than
0, so the new time is always more than $s$, and the speed-up is less than $1/s$. With more and more workers it comes as close to $1/s$ as you
like.

**One part made faster.** The same thought works for *any* improvement. A part takes the share $f$ of the time, and you make it $k$ times as
fast. The new time is $(1 - f) + f/k$. A payment call takes 70% of a checkout. If it becomes twice as fast, the checkout takes
$0.3 + 0.35 = 0.65$ of the old time and is 1.54 times as fast. Even if the call took no time at all, the checkout would be only
$1 / 0.3 \approx 3.3$ times as fast. So measure first, and then work on the largest part.

**How well are the workers used?** Divide the speed-up by the number of workers. This is the **efficiency**. In one test 8 processes trained a
model 4.7 times as fast as one process: $4.7 / 8 = 0.59$, less than 60%. It also works in the other direction: 10 seconds of work on 4 threads
with an efficiency of 70% take $10 / (4 \cdot 0.7) \approx 3.6$ seconds.

**More workers can make it slower.** Often the workers must also talk to each other. Suppose each worker needs 0.1 minutes to talk to each other
worker. Then the job takes

```math
5 + \frac{95}{n} + 0.1 \cdot (n - 1) \text{ minutes}
```

The second part falls with $n$, but the third part rises. With 8 workers the job is 5.7 times as fast, with 32 it is 9.0 times, with 64 only 7.8
times, and with 128 only 5.4 times. In general, let $\sigma$ ("sigma") be the share that is not divided, our $s$ from above, and $\kappa$
("kappa") the share of the old time that one talk takes. Divide the old time by the new time, and multiply top and bottom by $n$:

```math
X(n) = \frac{n}{1 + \sigma (n - 1) + \kappa \thinspace n (n - 1)}
```

This is the **universal scalability law**. Here $\sigma = 0.05$ and $\kappa = 0.001$. Without talking, for $\kappa = 0$, it is Amdahl's law.

*Where is the top?* Only $95/n$ and $0.1 \cdot n$ depend on $n$. Their product is always 9.5. For two positive numbers $a$ and $b$ we have
$(\sqrt{a} - \sqrt{b})^2 \ge 0$, and this means $a + b \ge 2 \sqrt{ab}$, with "=" only if $a = b$. So the sum is smallest where both parts are
equal: $95/n = 0.1 \cdot n$, so $n^2 = 950$ and $n \approx 31$. With letters, the best number of workers is $\sqrt{(1 - \sigma) / \kappa}$.

![Minutes of the job for 1 to 1,000 workers, and the speed-up with and without talking](images/speed_up.svg)

**What to look at:** on the left, the red part never shrinks. On the right, the blue curve only becomes flat, but the orange one comes down
again. If you add workers there, the job gets slower.

It is a model, not a law of nature. In practice you measure the speed for a few sizes and choose $\sigma$ and $\kappa$ so that the curve fits.
Then you know where the top will be before you pay for it.

**Two limits at the same time.** Back to the model of the [first lesson](#counting-steps). One step reads 14 GB of weights, 7 ms, for one user or
for many. The arithmetic takes 0.045 ms for each user. Both run at the same time, so the slower one decides:

```math
\text{time of a step} = \max \left( 7 \text{ ms}, \quad \text{users} \cdot 0.045 \text{ ms} \right)
```

![Time of one step against the number of tokens in it: flat up to 156 tokens, then rising](images/two_limits.svg)

**What to look at:** up to 156 users, one more user costs no extra time. After that the arithmetic decides, and the time grows with every user.
(We left out the [KV cache](#remember-instead-of-recompute) of each user, which must be read as well. For a text of 1,000 tokens that is half a
gigabyte, or 0.26 ms, more than the arithmetic. So in a real server every user costs some time from the start, and with long texts the memory
always decides.) If you draw speed instead of time, the picture looks like a roof. That is why it is called the **roofline model**.

**When the constant wins.** Starting 100 machines takes time, too. A job that needs 10 seconds on one laptop does not need a cluster. And no
number of machines replaces a better method. Suppose you compare the fingerprint of every image with 10 million known ones. Cut the fingerprints
into 16 parts and keep one table for each part, and only 42,000 comparisons are left. That is 240 times fewer.

**Careful.** *"Amdahl says that 1,000 machines are useless."* It says so for a job that stays the same. Often the work grows with the machines.
Let each of 1,000 machines work 95 minutes on *its own* data, and then come the 5 minutes at the end. That is 100 minutes. One machine would need
$1000 \cdot 95 + 5 = 95{,}005$ minutes, so this is 950 times as fast (**Gustafson's law**). Ask first: do you want the same job sooner, or a
larger job in the same time?

**Your turn.** A training step spends 80% of its time on matrix products. How much faster is the step (a) if everything *else* takes no time at
all, (b) if instead only the matrix products become twice as fast?

<details><summary>Answer</summary>

(a) $1 / 0.8 = 1.25$ times. (b) $1 / (0.2 + 0.4) \approx 1.67$ times. The larger part is worth more, even if you only halve its time.

</details>

**Where it is used.**
[estimation: why a larger cluster can be slower](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) ·
[distributed: 8 processes are not 8 times as fast](https://github.com/aman1117/ml/blob/main/distributed/README.md#8-ddp-internals-and-real-processes-on-this-cpu) ·
[observability: which call is worth making faster](https://github.com/aman1117/system-design/blob/main/observability/README.md#9-distributed-tracing) ·
[LLM serving: memory or arithmetic?](https://github.com/aman1117/system-design/blob/main/interviews/24-llm-serving-platform.md#2-back-of-the-envelope-estimates) ·
[content moderation: 240 times fewer comparisons](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#61-hash-matching-exact-and-perceptual-at-76k-lookupss)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The speed of the chip decides." | The arithmetic for a token takes 0.045 ms. Reading the weights takes 7 ms. | Count operations *and* bytes. The slower one decides. |
| "O(n) is always better than O(n²)." | For 10 rows, comparing all pairs is 10 times as cheap as the hash table. | For large $n$ the growth decides, for small $n$ the price of a step. |
| "The base of the logarithm does not matter." | A file on a disk: 23 jumps with base 2, 4 jumps with base 200. | Big-O drops the base. The disk does not. |
| "Amortized $O(1)$ means that no step is slow." | One append copies 524,288 records. | It is a promise about the sum of all steps. |
| "For the best 10 I have to sort." | 18.7 million comparisons, and 1.0 million are enough. | Keep the best 10 in a heap. |
| "A cache can be old, but not wrong." | The key missed one thing, and the answers came from another program version. | Put into the key everything that can change the answer. |
| "The best next step leads to the best plan." | Rider 1 takes the nearest driver, and rider 2 waits 10 minutes. | Prove it with a swap, or compare with all plans on small examples. |
| "Twice as many machines, half the time." | If 5% cannot be divided, 20 times is the limit. | Look for the part that only one worker can do. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A sorted list has 1,000,000 entries. Halving needs $\log_2 1{,}000{,}001$ looks, rounded up. You know that
$2^{10} = 1024$. So $2^{20}$ is a little more than a million, and you need … looks.

<details><summary>Answer</summary>

20 looks.

</details>

**2.** *(Finish the last two steps.)* An array starts with one place and doubles when it is full. You append 1,000 records. The copies are
$1 + 2 + 4 + \dots + 512 = 1024 - 1 = 1023$. With the 1,000 new records that makes … steps, and for each append … steps on average.

<details><summary>Answer</summary>

2,023 steps, and 2.02 per append. As promised, less than 3.

</details>

**3.** Every evening a report adds up the sales of all days since January 1. So it reads one number on day 1, two numbers on day 2, and 365 on
the last day. How many numbers does it read in the year? How would you change it?

<details><summary>Answer</summary>

$365 \cdot 366 / 2 = 66{,}795$ ([Adding 1 + 2 + ... + n](../sequences_sums/README.md#adding-1--2----n)). Remember the total of yesterday and add
one number: 365 in the whole year, 183 times fewer.

</details>

**4.** You join 2,000 orders with 500 customers. Comparing two rows costs 1. Putting a row into a hash table, or looking one up, costs 50. Which
plan is cheaper, and how many times?

<details><summary>Answer</summary>

All pairs: $2000 \cdot 500 = 1{,}000{,}000$. Hash table: $(500 + 2000) \cdot 50 = 125{,}000$. The hash table is 8 times cheaper.

</details>

**5.** *(Needs [Harmonic sums](../sequences_sums/README.md#harmonic-sums).)* A program tries 1,000 settings in a random order. Each time one of
them is better than all before, it saves this one to disk. How often does it save on average: about 500 times, 32 times or 7 times?

<details><summary>Answer</summary>

About 7 times. Setting number $i$ is the best of the first $i$ with probability $1/i$, because each of them is equally likely to be the best. The
sum $1 + \frac{1}{2} + \frac{1}{3} + \dots + \frac{1}{1000}$ is 7.5. It is the heap of the search engine with room for only one score.

</details>

**6.** *(Needs [The pigeonhole principle](../counting/README.md#the-pigeonhole-principle).)* A friend thinks of one word in a dictionary with 3
million words. You may ask questions that he answers with yes or no. Are 20 questions enough? How many do you need, and what do you ask?

<details><summary>Answer</summary>

20 answers have $2^{20} \approx 1{,}050{,}000$ different results, fewer than 3 million words. So at least two words would give the same answers,
and you could not tell them apart. 21 answers are not enough either. $2^{22} \approx 4{,}190{,}000$ is enough: 22 questions. Open the dictionary
in the middle and ask: "Does your word come after this one?" Then go on with the right half.

</details>

**7.** A search runs on 16 shards. (a) The user wants the best 10 results. How many results do the shards send together? (b) A robot asks for
page 1,001, the results 10,001 to 10,010. How many now?

<details><summary>Answer</summary>

(a) 10 from each shard, 160 together. (b) The page could come entirely from one shard, so each one must send its best 10,010:
$16 \cdot 10{,}010 = 160{,}160$ results for 10 that are shown. That is why search engines limit the depth, or let you continue from the last
result with a cursor.

</details>

**8.** You have coins of 1, 3 and 4 cents and want to pay 6 cents with as few coins as possible. (a) What does the rule "always the largest coin
that fits" give? (b) What is best? (c) How does a program find the best answer for every amount?

<details><summary>Answer</summary>

(a) $4 + 1 + 1$, three coins. (b) $3 + 3$, two coins. (c) With a table. Let $c(n)$ be the smallest number of coins for $n$ cents. The last coin
is 1, 3 or 4, so $c(n) = 1 + \min( c(n-1), c(n-3), c(n-4) )$, without the coins that are larger than $n$. Start with $c(0) = 0$: the values for
1, 2, ..., 6 cents are 1, 2, 1, 1, 2, 2.

</details>

**9.** With 8 threads a program is 4 times as fast as with one. Suppose that Amdahl's law is the only reason. Which share of the work cannot be
divided? And how fast can the program become with any number of threads?

<details><summary>Answer</summary>

The new time is a quarter: $s + (1 - s)/8 = \frac{1}{4}$. Multiply by 8: $8s + 1 - s = 2$, so $s = \frac{1}{7}$, about 14%. The limit is
$1/s = 7$ times. Even 16 threads would make it only 5.1 times as fast.

</details>

**10.** *(Explain it.)* A colleague says: "The service is slow. This loop is $O(n^2)$, so we need a better algorithm." What do you ask before you
agree?

<details><summary>One possible answer</summary>

How large is $n$? For 20 items the loop makes 400 steps, less than a microsecond, and then the loop is not the problem. What does one step cost?
If each step asks a database, even an $O(n)$ loop is too slow. And which share of the time does the loop take? If it is 5%, the best algorithm in
the world saves 5%. So measure first. If $n$ is large or will grow, he is right.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What does O(n log n) tell you, and what does it not tell you?</summary>

It tells you how the cost grows: twice the data costs a little more than twice as much. It says nothing about the price of a step. So it does not
tell you the time, and not from which size on the method is better than an $O(n^2)$ one. For little data or for jumps on a disk, the price of a
step decides. Give both: the class, and one measured time.

</details>

<details><summary>2. Halving needs 30 looks for a billion keys. Why does a database index need only 4 reads?</summary>

A page holds about 200 keys, and one read brings all of them. So each read picks one of 200 parts instead of one of 2, and
$\log_{200} 10^9 \approx 3.9$. Both are $O(\log n)$, the base makes a factor of 7.6. On a hard disk each read costs about 10 ms, so this factor
is what the user feels. The upper pages are usually in memory, and then only one read is left.

</details>

<details><summary>3. Why is appending to a std::vector cheap, although it sometimes copies everything? When do you still call reserve?</summary>

The array grows by a factor, for example 2. Then, after a copy of 1,000 records, there is room for about 1,000 more, so the next copy is far
away. For $n$ appends, all copies together are fewer than $2n$, and each append costs less than 3 steps on average. With "1,000 places more" this
would not work. Call `reserve` when you know the size, or when no single append may be slow.

</details>

<details><summary>4. How do you find the 10 best of a billion scores on 100 machines?</summary>

Every machine keeps its best 10 in a heap: about one comparison per score, and no sorting. It sends 10 scores, and one machine picks the best 10
of these 1,000. This is right because a score that is among the best 10 of all is among the best 10 on its machine. It would be wrong for sums
that are spread over the machines, like clicks per address. First bring all counts of one address to the same machine.

</details>

<details><summary>5. What does a KV cache save, and what does it cost?</summary>

Without it, all old tokens go through the model again for every new one: $n(n+1)/2$ tokens instead of $n$. The keys and values of old tokens
never change, because a token looks only backwards. It costs memory for each user, for example half a megabyte per token in LLaMA-2 with 7
billion weights. And it does not make a new token free: it is still compared with all keys, so the time of a step grows slowly with the text.

</details>

<details><summary>6. When do you trust a greedy algorithm?</summary>

When I can prove it with a swap: every plan that breaks the rule can be improved by exchanging two neighbours. If I have no proof, I compare it
with an exact method on many small random cases. If it fails there, I look for a guarantee, for example "never more than twice the best", or I
use the exact method if it is cheap enough.

</details>

<details><summary>7. You doubled the number of servers, and the cluster became slower. How is that possible?</summary>

Every server talks to all others, for example to hold locks, to pass on changes or to check who is alive. This work grows with the square of the
number of servers, while the useful work only gets divided. After $\sqrt{(1 - \sigma)/\kappa}$ servers the talking wins ($\sigma$ is the share
that cannot be divided, $\kappa$ the share of the time for one talk). Use fewer and larger servers, or cut the cluster into cells that don't talk
to each other.

</details>

<details><summary>8. A GPU does 312 trillion operations per second, and a token needs 14 billion. Why do you not get 22,000 tokens per second?</summary>

All weights must be read for every token: 14 GB at 2 TB per second take 7 ms, so one user gets at most about 140 tokens per second. The
arithmetic waits. Put many users into one step: the weights are read once for all of them. Only with about 150 users does the arithmetic take as
long as this reading. (The KV cache of each user must be read, too. So every user costs a little time.)

</details>

## Resources

- [VisuAlgo: sorting](https://visualgo.net/en/sorting) and [heaps](https://visualgo.net/en/heap): watch merge sort and a heap work, step by step,
  with your own numbers.
- [Jeff Erickson: Algorithms](https://jeffe.cs.illinois.edu/teaching/algorithms/): a free textbook. Read the chapters on recursion, dynamic
  programming and greedy algorithms. It has many exchange arguments.
- [MIT 6.006, Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/): a whole course with videos
  and notes: cost of steps, sorting, heaps, dynamic programming.
- [Use The Index, Luke: anatomy of an index](https://use-the-index-luke.com/sql/anatomy): how the tree of a database finds a row, and why an
  index can still be slow.
- Next in this repo: [Queues](../queueing/README.md) for what happens when work arrives almost as fast as you can do it, and
  [Hashing and approximate counting](../sketches/README.md) for answers that are almost right and cost much less.
