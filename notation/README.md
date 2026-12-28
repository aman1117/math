# Reading maths

A formula is a short program. It has variables, lists, loops and functions, just like C++. Only the spelling is different, and many books
never explain the spelling. This module does. Nothing here is difficult: most of it is new names for things that you use every day.

**After this module** you can read any formula of the two repos aloud, say what every sign in it means, and write it as a loop in C++. And
back: you can write a loop as a formula.

Here is your goal. This formula ranks the search results in the
[rag module](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25):

```math
\mathrm{score}(q, d) = \sum_{t \in q} \mathrm{idf}(t) \cdot \frac{\mathrm{tf}(t, d) \cdot (k_1 + 1)}{\mathrm{tf}(t, d) + k_1 \cdot \left(1 - b + b \cdot \dfrac{\lvert d \rvert}{\text{avgdl}}\right)}
```

If it looks like noise now, that is normal. At the end, in problem 10 of the [mixed practice](#mixed-practice), you will write it as a loop.

**Before you start:** this is the first module. You need school arithmetic and a little C++, nothing else. Quick test: if you know what
`for (int i = 0; i < 3; ++i) s += x[i];` does, you are ready.

Do you only want to look up one sign? [SYMBOLS.md](../SYMBOLS.md) lists every symbol of both repos.

## In this module

| Lesson | The question it answers |
|---|---|
| [Letters, subscripts and decorations](#letters-subscripts-and-decorations) | What do the small numbers, the hats and the Greek letters mean? |
| ★ [Sums and products](#sums-and-products) | How do I read $\Sigma$, and which loop is it? |
| [Sets and intervals](#sets-and-intervals) | Does the last value belong to it or not? |
| ★ [Max, min and argmax](#max-min-and-argmax) | How large is the winner, and which one is it? |
| [Approximately, much less, proportional](#approximately-much-less-proportional) | How wrong is "about", and what may I leave out? |
| ★ [Percent and percentage points](#percent-and-percentage-points) | The hit ratio fell from 99% to 98%. Is that 1% or 100%? |
| ★ [Powers of ten and powers of two](#powers-of-ten-and-powers-of-two) | How do I divide 6 TB by 200 MB/s without counting zeros? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `read_aloud_visual.cpp` | **Step by step in your terminal:** seven formulas, read aloud and then calculated one round at a time. Step 3 belongs to lesson 3, and so on. |
| `formula_loops.cpp` | Choose a formula of the two repos. See it as maths, as a sentence and as C++, and watch its loop run with your numbers. |
| `percent_changes.cpp` | Percent against percentage points, chains of changes, and what it takes to undo a fall. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module notation`). |
| `notation_check.cpp` | Checks every formula and every number on this page, and that [SYMBOLS.md](../SYMBOLS.md) is complete. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom, because each lesson uses only signs from the lessons before it. After lesson 3, for example, run
`./run notation/read_aloud_visual --step 3`. Do the [mixed practice](#mixed-practice) on another day.

---

## Letters, subscripts and decorations

**The question.** The first formula of the ml repo describes one neuron: $z = w_1 x_1 + w_2 x_2 + \dots + w_n x_n + b$. How do you say it
aloud? And is $w_1 x_1$ one name or two?

**Small example.** Take a neuron with three inputs:

- the inputs are $x_1 = 1$, $x_2 = 2$ and $x_3 = 3$,
- the weights are $w_1 = 2$, $w_2 = 0.5$ and $w_3 = -1$,
- one more number, the bias, is $b = 4$.

Put the numbers in the place of the names. Two names side by side are multiplied:

$$z = 2 \cdot 1 + 0.5 \cdot 2 + (-1) \cdot 3 + 4 = 2 + 1 - 3 + 4 = 4$$

The same line in C++:

```cpp
const double x[] = {1, 2, 3}, w[] = {2, 0.5, -1}, b = 4;
const double z = w[0] * x[0] + w[1] * x[1] + w[2] * x[2] + b;   // 4
```

So $w_1 x_1$ is two names. Say "w one times x one". The three dots mean "and so on, in the same way".

**In symbols.** Seven rules are enough to read the letters in both repos.

1. **A letter is a variable**: a name for a number, a list or a table. Most names have only one letter, so nobody writes the sign for
   "times": $w x$ means $w \cdot x$. Names with several letters stand upright: $\text{tf}$, $\ln$, $\max$.
2. **Small and below is an index.** $x_2$ ("x two" or "x sub two") is the second number of the list $x$. Maths usually counts from 1 and C++ from 0,
   so $x_2$ is `x[1]`. The index can be a letter: $x_i$ ("x i") is any one of them. It can also be a small calculation: $h_{t-1}$ is the value one step before $h_t$.
3. **Two indices choose one cell of a table.** $W_{ij}$ ("W i j") is row $i$, column $j$. It is not $i$ times $j$. Some sections write $W[i, j]$ instead.
4. **Small and above is a power.** $x^2$ ("x squared") is $x \cdot x$. See [Exponents](../exponents_logs/README.md#exponents). The exceptions are the marks in the table below.
5. **A mark makes a new name.** $\hat{x}$ ("x hat") and $x$ are two different variables, like `x_hat` and `x`.
6. **A function with brackets is a call.** $f(x)$ ("f of x") is `f(x)`. Short functions often lose their brackets: $\ln x$, $\cos x$. And $P(\text{like})$ ("P of like") is the
   [probability](../probability/README.md#counting-equally-likely-outcomes) of the event in the brackets.
7. **The equals sign is not a command.** $a = b$ says that both sides *are* the same number. A command has an arrow: $w \leftarrow w - g$ is `w = w - g;`.

![The parts of a symbol, and one cell of a table](images/anatomy.svg)

**What to look at:** on the left, the place of a small sign tells you its job: on top a new name, above a power, below an index. On the right, $W_{23}$ is not
"W twenty-three". It is the cell where row 2 and column 3 meet.

These are the marks you will meet. None of them has a fixed meaning, but each one has a usual meaning:

| Mark | Say | Usual meaning | Example from the repos |
|---|---|---|---|
| $\hat{f}$ | f hat | an estimate or a prediction; without the hat it is the truth | $\hat{f}(x)$ is the count that a sketch (a small counter that is only roughly right) reports, $f(x)$ is the real count |
| $\bar{s}$ | s bar | the average of all $s_i$ | the mean score of a test |
| $\tilde{h}$ | h tilde | a changed or not yet final version of $h$ | the new memory that a GRU cell proposes |
| $y^\ast$ | y star | the best one, or the true one | $n^\ast$ is the best number of servers |
| $p'$ | p prime | a second version of $p$; for a function, $f'$ is its [slope](../derivatives/README.md#the-derivative) | a probability before it is corrected |
| $\overrightarrow{h}$ | h arrow | a direction | the state after reading from left to right |
| $W^\top$ | W transposed | rows and columns are swapped ([Transpose](../matrices/README.md#transpose-reshape-and-broadcasting)) | $W^\top$ is used when gradients flow back |

**Greek letters** are ordinary variable names, because 26 letters are not enough. You need these:

| Letter | Say | Letter | Say | Letter | Say |
|---|---|---|---|---|---|
| $\alpha$ | alpha | $\theta$ | theta (THEE-ta or THAY-ta) | $\sigma$, $\Sigma$ | sigma |
| $\beta$ | beta (BEE-ta or BAY-ta) | $\kappa$ | kappa | $\tau$ | tau (rhymes with "now") |
| $\gamma$ | gamma | $\lambda$ | lambda (LAM-da) | $\varphi$, $\Phi$ | phi (rhymes with "my") |
| $\delta$, $\Delta$ | delta | $\mu$ | mu ("mew") | $\chi$ | chi ("kai") |
| $\varepsilon$ | epsilon | $\pi$, $\Pi$ | pi ("pie") | $\psi$, $\Psi$ | psi ("sigh") |
| $\eta$ | eta (EE-ta or AY-ta) | $\rho$ | rho (rhymes with "go") | | |

**What is calculated first?** Powers, then "times" and "divided by", then plus and minus. So $2x^2 + 1$ is `2 * (x * x) + 1`. A long fraction line and a root work like
brackets: $\frac{a + b}{c}$ is `(a + b) / c`. This order is an agreement that saves brackets, like driving on one side of the road.

**Three signs that do not calculate:**

- $a \Vert b$ joins two texts: "a followed by b". The audit log of the security module is a chain of hashes, $h_i = H(h_{i-1} \Vert e_i)$. In C++, with strings: `h[i] = H(h[i - 1] + e[i]);`.
- `early* on-time late*` is a pattern. Here the star means "any number of times, also zero times" ([State machines](../graphs/README.md#state-machines)).
- M/M/1 is the name of a queue: how the requests arrive, how long the work takes, how many servers there are. Nothing is divided ([Queues](../queueing/README.md#why-waiting-explodes-near-full-load)).

**Why it is true** that the letters themselves do not matter. School writes a straight line as $m x + c$. A neuron with one input is $w x + b$. Is that the same formula?

1. To calculate a formula, you first put a number in the place of every name. Only then do you multiply and add.
2. Rename a letter: write the new name at *every* place where the old one stood. The same number now goes to the same places.
3. So after step 1 you have exactly the same line of numbers, and the same result: $2 \cdot 3 + 4 = 10$ for $w = m = 2$, $x = 3$, $b = c = 4$.

There is one condition: the new name must be free. Rename $b$ to $x$ and you get $w x + x = 2 \cdot 3 + 3 = 9$. One name now stands for two numbers. You
know this bug from C++. So yes, it is the same formula, and the letter you see is only a habit of the author. What counts is the sentence that introduces it.

**Careful.** *"Lambda is the arrival rate."* In the chapters about queues, yes. In the mlp module $\lambda$ is the strength of weight decay, and on a map it is the longitude. When you meet a
letter, look for its introduction in the text nearby. [SYMBOLS.md](../SYMBOLS.md#greek-letters) shows all its meanings.

**Your turn.** Read this aloud, calculate it, and write it in C++: $\hat y_2 = \sigma(w_1 x_{21} + w_2 x_{22} + b)$. The table $x$ has the row $x_{21} = 1$, $x_{22} = 2$.
The weights are $w_1 = 1$, $w_2 = -2$, and $b = 3$. Here $\sigma$ is a function, and you need only one value of it: $\sigma(0) = 0.5$.

<details><summary>Answer</summary>

"y hat two equals sigma of: w one times x two one, plus w two times x two two, plus b." It is the prediction for example 2.

Inside the brackets: $1 \cdot 1 + (-2) \cdot 2 + 3 = 0$. So $\hat{y}_2 = \sigma(0) = 0.5$.

In C++: `y_hat[1] = sigma(w[0] * x[1][0] + w[1] * x[1][1] + b);`

</details>

**Where it is used.**
[mlp: the neuron](https://github.com/aman1117/ml/blob/main/mlp/README.md#1-the-neuron) ·
[attention: a hat-like wave, arrows, a star and a bar in one block](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder) ·
[probabilistic: the estimate and the truth](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch) ·
[security: a chain of hashes](https://github.com/aman1117/system-design/blob/main/security/README.md#16-audit-logs-and-transparency-hash-chains-and-merkle-trees) ·
[observability: an experiment with eight Greek letters](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change)

---

## Sums and products

**The question.** The finetuning module trains a chat model. Every character $t$ has a loss $\ell_t$ ("l t", a handwritten l): a number that says how badly the model predicted it.
Only the characters of the *answer* may count. With this short name the formula is

```math
L = \frac{\sum_t m_t \, \ell_t}{\sum_t m_t}
```

A tiny chat has 5 characters with the losses 4, 6, 0.3, 0.1 and 0.2. The first two are the question, the last three are the answer. What is $L$? Guess
first: is it above 1 or below 1?

**Small example.** The big sign is a Greek S, for "sum". It says: calculate what stands to the right of it once for every $t$, and add up
the results. $m_t$ is a switch: 1 if the character counts, 0 if not.

| $t$ | 1 | 2 | 3 | 4 | 5 | added up |
|---|---|---|---|---|---|---|
| loss $\ell_t$ | 4 | 6 | 0.3 | 0.1 | 0.2 | 10.6 |
| switch $m_t$ | 0 | 0 | 1 | 1 | 1 | **3** |
| $m_t \ell_t$ | 0 | 0 | 0.3 | 0.1 | 0.2 | **0.6** |

So $L = 0.6 / 3 = 0.2$. The plain average of all five is $10.6 / 5 = 2.12$, more than ten times as much. The zeros switch the question off: a
0 or 1 in front of a term is an `if`.

**In symbols.**

```math
\sum_{i=1}^{n} x_i = x_1 + x_2 + \dots + x_n \qquad\qquad \prod_{i=1}^{n} x_i = x_1 \cdot x_2 \cdots x_n
```

Read it aloud: "the sum of x i, for i from 1 to n" and "the product of x i, for i from 1 to n". Both signs are loops:

```cpp
double sum = 0, product = 1;
for (int i = 0; i < n; ++i) {   // maths counts 1, 2, ..., n; C++ counts 0, 1, ..., n - 1
    sum += x[i];
    product *= x[i];
}
```

![A formula with a sum sign next to its loop](images/formula_to_loop.svg)

**What to look at:** the same number and colour mark the same thing on both sides. The start stands below the sign, the last value on top of it, and that last value is included.

What stands below the sign tells you which rounds the loop makes:

| Sign | Say | Loop |
|---|---|---|
| $\sum_{i=1}^{n}$ | for i from 1 to n | `for (int i = 1; i <= n; ++i)` |
| $\sum_i$ | over all i | all values that make sense, for example all questions of a test |
| $\sum_{k \ge W}$ | over all k from W upwards | `for (int k = W; k <= N; ++k)`, where N is the largest possible value |
| $\sum_{t \in q}$ | over all t in q | `for (const auto& t : q)` |
| $\sum_{i < j}$ | over all pairs with i less than j | two loops; every pair is taken once |
| $\sum_a \sum_b$ | over all a, and for each a over all b | a loop inside a loop |

- **Where does the sum end?** It takes the product or fraction to its right and stops at the next plus or minus. So $\sum_i w_i x_i + b$ adds $b$ once, after the loop. With brackets,
  $\sum_i (w_i x_i + b)$, it is added in every round. (A minus directly behind the sign belongs to the term: $\sum_i -x_i$ adds up the numbers $-x_i$.)
- **Switches have their own signs.** $[h > 0]$, also written $\mathbb{1}[h > 0]$, is 1 if the statement is true and 0 if not: `h > 0 ? 1 : 0`. And $\delta_{ij}$ ("delta i j", the Kronecker
  delta) is `i == j ? 1 : 0`. So $\sum_j \delta_{ij} x_j = x_i$: the loop visits every $x_j$ and keeps only one.

**Why it is true** that you may rearrange sums. Three rules cover almost everything in the two repos.

1. *Any order, any groups.* You may swap two neighbours, $2 + 3 = 3 + 2$, and you may choose what to add first, $(2 + 3) + 4 = 2 + (3 + 4)$. By swapping neighbours you can reach every order, so
   the order never matters. (If a sum has no end, this is safe as long as no term is negative.) That is why $\sum_i (x_i + y_i) = \sum_i x_i + \sum_i y_i$. It is also why two sum signs can change
   places: a table can be added row by row or column by column. In the picture both ways give 24, because both add the same 12 numbers.
2. *A common factor may go outside.* $5 \cdot 2 + 5 \cdot 3 + 5 \cdot 4 = 5 \cdot (2 + 3 + 4) = 45$. In general $\sum_i c \cdot x_i = c \cdot \sum_i x_i$, if $c$ does not depend on $i$.
3. *The sum of nothing is 0, the product of nothing is 1.* Cut a list into two parts. Then total = part 1 + part 2, wherever you cut. Cut at the very end: part 1 is the whole
   list and part 2 is empty. So total = total + (empty sum), and only 0 can do that. For products, total = total · (empty product), and only 1 can do that for every list. This is why the
   loops above start with 0 and with 1.

![A table added by rows and by columns, and which cells a sign visits](images/nested_sum.svg)

**What to look at:** on the left, blue and orange reach the same 24. On the right, the small text below the sign chooses the cells of the table.

**Careful.** *"The sum of the products is the product of the sums."* Take $x = (1, 2)$ and $y = (3, 4)$. The sum of the products is $1 \cdot 3 + 2 \cdot 4 = 11$. The product of
the sums is $3 \cdot 7 = 21$, because it also contains $1 \cdot 4$ and $2 \cdot 3$. In the same way $3^2 + 4^2 = 25$, but $(3 + 4)^2 = 49$. So always ask what comes first: in
$\sum_c \big( \sum_{i \in c} d_i \big)^2$ you add inside each group, then square, then add the groups.

**Your turn.** A topic has 12 partitions, and each one brings $\lambda = 1000$ messages per second. Five consumers own $n_c = 3, 3, 2, 2, 2$ of them. One consumer can process $\mu = 2500$ messages per second.
The backlog grows by $\sum_c \max(0, \lambda n_c - \mu)$ messages per second. Say it aloud, then calculate it. Together the consumers can do 12,500 per second, more than the 12,000 that arrive. So does the backlog grow?

<details><summary>Answer</summary>

"The sum over all consumers c of the larger of 0 and lambda times n c minus mu."

The two consumers with 3 partitions fall behind by $3000 - 2500 = 500$ each. The others have $2000 - 2500 = -500$, and the larger of 0 and $-500$ is 0. The sum is
$500 + 500 + 0 + 0 + 0 = 1000$ messages per second. So the backlog grows, although the total capacity is large enough. The max stands *inside* the sum: free time of one consumer does not help another one.

```cpp
double growth = 0;
for (const double n : {3, 3, 2, 2, 2}) growth += std::max(0.0, 1000 * n - 2500);
```

Does a sixth consumer help? Then everybody owns 2 partitions: `./run notation/formula_loops --formula lag --values 2 2 2 2 2 2`.

</details>

**Where it is used.**
[finetuning: the loss with a mask](https://github.com/aman1117/ml/blob/main/finetuning/README.md#loss-masking) ·
[messaging: how fast a backlog grows](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) ·
[cnn: two sums in a row](https://github.com/aman1117/ml/blob/main/cnn/README.md#2-the-convolution-operation) ·
[estimation: a chain of services is a product](https://github.com/aman1117/system-design/blob/main/estimation/README.md#102-composition) ·
[attention: the Kronecker delta in a gradient](https://github.com/aman1117/ml/blob/main/attention/README.md#7-the-backward-pass-of-attention)

---

## Sets and intervals

**The question.** Anna books a hotel room: she arrives on day 3 and leaves on day 6. Ben wants the same room from day 6 to day 8. How many nights does Anna pay for, 3 or 4? And is there a night that
both of them need? The database of the hotel interview asks for `night >= checkin AND night < checkout`. Why does only one of the two signs have a "="?

**Small example.** Anna sleeps there in the nights 3, 4 and 5. That is $6 - 3 = 3$ nights. Ben needs the nights 6 and 7, that is $8 - 6 = 2$. No night is
taken twice, and no night between them stays empty.

Now use "=" on both sides. Anna gets the nights 3, 4, 5 and 6: one night too many. Ben gets 6, 7 and 8. Night 6 is booked twice.

**In symbols.** An **interval** is a range of numbers. A square bracket keeps the end point, a round bracket leaves it out:

| Written | Say | Means |
|---|---|---|
| $[a, b)$ | from a, included, to b, not included | $a \le x < b$ |
| $[a, b]$ | from a to b, both included | $a \le x \le b$ |
| $(a, b]$ | from a, not included, to b, included | $a < x \le b$ |
| $(a, b)$ | between a and b, without the ends | $a < x < b$ |
| $[a, \infty)$ | from a upwards | $x \ge a$ |

Anna has $[3, 6)$ and Ben has $[6, 8)$. The sign $\infty$ ("infinity") is not a number. It says "there is no end", so its bracket is always round. In code it is
still useful: a request that never got an answer has the response time $+\infty$, and a closed road has the cost $+\infty$, so every other route is better.

![Four kinds of intervals, and the nights of two guests](images/intervals.svg)

**What to look at:** a full dot belongs to the interval, an empty dot does not. On the right, only the version with one open end gives every night to exactly one guest.

A **set** is a collection without order and without repeats. Its signs are:

| Written | Say | C++ |
|---|---|---|
| $S = \lbrace 3, 4, 5 \rbrace$ | S is the set of 3, 4 and 5 | `std::set<int> S = {3, 4, 5};` |
| $4 \in S$, $6 \notin S$ | 4 is in S, 6 is not in S | `S.contains(4)`, `!S.contains(6)` |
| $\lvert S \rvert = 3$ | the size of S is 3 | `S.size()` |
| $\lbrace x \in S : x > 3 \rbrace$ | all x in S with x greater than 3 | a loop with an `if` inside |
| $0..v$ | the whole numbers from 0 to v, both included | `for (int i = 0; i <= v; ++i)` |
| $x \in \mathbb{R}$ | x is a real number | `double x` |

The two bars around a *number* mean something else: $\lvert -5 \rvert = 5$, its distance from 0. So look at what stands between them. (More about sets: [Sets and their operations](../sets_orders/README.md#sets-and-their-operations).)

**Why it is true** that half-open intervals fit together. Two short proofs.

1. *Counting is a subtraction.* Let $a$ and $b$ be whole numbers, $a \le b$. The whole numbers in $[a, b)$ are $a, a + 1, a + 2, \dots, b - 1$. Subtract $a$ from each one:
   $0, 1, 2, \dots, b - a - 1$. These are the positions of a C++ array with $b - a$ elements. So there are exactly $b - a$ of them. For Anna: $6 - 3 = 3$.
2. *No gap and no overlap.* Cut the range from $a$ to $c$ at a point $b$. Take any $x$ in $[a, c)$. Either $x < b$ or $x \ge b$, never both and never neither. In the first case $x$
   lies in $[a, b)$ and not in $[b, c)$, in the second case it is the other way round. So every $x$ has exactly one home. With closed intervals the point $b$ has two homes, with open ones it has none.

That is why ranges of keys, time windows, blocks of a log and slices of an array are almost always written $[a, b)$.

**Careful.** *"Whether 1 itself is included makes no practical difference."* A feature flag gives every user a number $u$ in $[0, 1)$ and switches the feature on if $u < p$. At 100% the test is $u < 1$, which is true for
everybody. If some user could get $u = 1$, this user would never see the feature, not even at 100%. It happens: divide the largest 64-bit hash by $2^{64}$ and a `double` rounds the result up to
exactly 1. The repo keeps only 53 bits to avoid it.

**Your turn.** A log is stored in blocks of offsets: $[0, 500)$, $[500, 1200)$ and $[1200, 1500)$. How many records does the second block hold? Which block holds the offset 1200? A reader has finished the second block. Where does it continue?

<details><summary>Answer</summary>

$1200 - 500 = 700$ records. The offset 1200 is not in the second block (round bracket), but in the third one (square bracket). The reader continues at 1200: with half-open blocks the
end of one block *is* the start of the next one, so there is no "+ 1" to forget.

</details>

**Where it is used.**
[hotel reservation: the nights of a booking](https://github.com/aman1117/system-design/blob/main/interviews/26-hotel-reservation.md#62-concurrency-and-overbooking-one-transaction-one-invariant) ·
[partitioning: which keys belong to a partition](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#2-partition-by-key-range) ·
[logging platform: blocks of a log without gap or overlap](https://github.com/aman1117/system-design/blob/main/interviews/35-logging-platform.md#62-ingestion-kafka-as-the-write-ahead-log-parsing-and-pii-scrubbing) ·
[architecture: a bucket below 1 for every user](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy) ·
[consensus: an operation that never answered ends at infinity](https://github.com/aman1117/system-design/blob/main/consensus/README.md#3-checking-linearizability-is-this-history-legal)

---

## Max, min and argmax

**The question.** A store spreads its keys over three servers without a central list. For every key, each server calculates a score with a hash function, and the server with the highest score keeps the
key. The key `user:42` gets the scores 0.31, 0.87 and 0.55. Now server 3 fails. Does this key have to move? Guess, and give a reason.

**Small example.** Three keys and their scores:

| Key | Server 1 | Server 2 | Server 3 | Largest score | Server that keeps it |
|---|---|---|---|---|---|
| `user:42` | 0.31 | **0.87** | 0.55 | 0.87 | 2 |
| `user:43` | **0.90** | 0.12 | 0.47 | 0.90 | 1 |
| `user:44` | 0.20 | 0.35 | **0.66** | 0.66 | 3 |

Cross out the column of server 3. In the first two rows the bold number is still there and still the largest: these keys stay. Only the third key must move, to server 2.

**In symbols.** The last two columns are two different questions about the same row $s_1, s_2, s_3$:

```math
\max_i s_i = 0.87 \qquad\qquad \arg\max_i s_i = 2
```

Read it aloud: "the max over i of s i" and "the arg max over i of s i". The **max** is the largest *value*. The **argmax** is the *place* where it stands: the $i$ that wins. $\min$ and $\arg\min$ do the same
for the smallest value: a database estimates the cost of several plans and takes the $\arg\min$, the cheapest one. One loop finds the value and the place:

```cpp
double best = -INFINITY;                  // the largest of nothing
int where = -1;
for (int i = 0; i < n; ++i)
    if (s[i] > best) { best = s[i]; where = i; }
```

- **A condition below the sign** filters first: $\max_{v \le 7} v$ looks only at the $v$ up to 7. A database reads the newest version of a row that is not newer than its snapshot in exactly this way.
- **Ties.** If two values are equally large, there is one max but two places. The loop above keeps the first one, because it uses `>` and not `>=`. Say which rule you use, or two programs will disagree.
- **Top-k** means the $k$ largest instead of only one. An **argsort** lists the places of all values in sorted order.
- **The peak of a running total** is $\max_t \sum_{i \le t} \Delta_i$: add the changes one by one and remember the largest total. (Before the first change it is 0: the empty sum.)
  A program that takes 40, takes 30, gives back 50 and takes 60 MB has 40, 70, 20 and 80 MB in use. The peak is 80 MB. (`./run notation/formula_loops --formula peak`)

![The same four scores, divided by 2, and after a softmax](images/argmax.svg)

**What to look at:** the max is a height, the argmax is a place on the axis below. When the scores are divided by 2, the height changes and the place does not. The same happens in a
[softmax](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp), which turns scores into positive shares that add up to 1.

**Why it is true** that only the keys of the failed server move. A score depends only on the key and on its own server, so a failure changes no other score. Let server $j$ be the winner. That means:
$s_j \ge s_i$ for every server $i$. Remove any other server. The inequality still holds for all servers that are left, so $j$ still wins. The winner only changes if the winner itself is
removed. Two more facts follow from the same inequality:

- **The max of several groups is the max of their maxima.** Let $m$ be the largest of the group winners. It is one of the numbers. And every number is at most as large as its own group winner, which is
  at most $m$. So $m$ is the max of everything. That is why every shard may look for its own maximum, and one last comparison is enough.
- **A function that keeps the order keeps the argmax.** If larger inputs always give larger outputs, then $s_j \ge s_i$ gives $g(s_j) \ge g(s_i)$, so $j$ still wins. Dividing by a positive number, adding 5 and
  $e^s$ keep the order. A minus sign turns it around: $\arg\max_i (-s_i) = \arg\min_i s_i$.

**Careful.** *"I can start the loop with best = 0."* This works until all values are negative. A language model scores the answers A, B and C with the logarithms of probabilities, for example $-4.2$, $-1.3$ and $-2.7$. No
value is larger than 0, so the loop finds no winner. The max of nothing must be the number that never wins: $-\infty$. It plays the same role as 0 for a sum and 1 for a product. For $\min$ it is $+\infty$.

**Your turn.** A web page opens three connections at the same time. The last bytes arrive after (120, 340), (95, 410) and (200, 180) ms. When is the page complete? Does it matter which two files share a
connection, if the six times stay the same?

<details><summary>Answer</summary>

The connections finish after $\max(120, 340) = 340$, 410 and 200 ms. The page is complete when the last one is: $\max(340, 410, 200) = 410$ ms. The max of the groups is the max of all six numbers, so
for these six times it does not matter how the files are grouped. (It *does* matter for the time when the first useful part arrives.)

</details>

**Where it is used.**
[partitioning: the highest score keeps the key](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#51-rendezvous-highest-random-weight-hashing) ·
[evals: which answer does the model prefer?](https://github.com/aman1117/ml/blob/main/evals/README.md#scoring-multiple-choice-by-log-likelihood) ·
[evals: a temperature never changes the argmax](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) ·
[networking: why the whole page finishes at the same time](https://github.com/aman1117/system-design/blob/main/networking/README.md#5-http11-http2-http3-and-head-of-line-blocking) ·
[distributed: the peak of the memory](https://github.com/aman1117/ml/blob/main/distributed/README.md#5-activation-checkpointing)

---

## Approximately, much less, proportional

**The question.** You test a new design on two groups of users. 10,000 users per group are enough to see an effect of 2 percentage points. Now you want to see an effect of only 1 point. The
observability module says that the number of users is $n \propto 1/\delta^2$, where $\delta$ is the smallest effect you can see. How many users do you need: 20,000? More?

**Small example.** Three signs say "not exactly". Each one says something different.

- **About:** $2^{10} = 1024 \approx 1000$. The difference is 24, that is 2.3% of 1024.
- **Much less:** a disk fails once in 1,000 hours, and a repair takes 10 hours. The rates are $\lambda = 0.001$ and $\mu = 0.1$ per hour.
  Two rates [add up](../distributions/README.md#exponential-waiting-without-memory), so on average the first of the two happens after $1 / (\lambda + \mu) = 1 / 0.101 = 9.90$ hours.
  Leave $\lambda$ out: $1 / 0.1 = 10$ hours. That is only 1% wrong, because $\lambda$ is 100 times smaller than $\mu$.
- **Proportional:** half the effect needs four times the users, every time.

| $\delta$ (points) | 4 | 2 | 1 | 0.5 |
|---|---|---|---|---|
| users $n$ | 2,500 | 10,000 | **40,000** | 160,000 |
| $n \cdot \delta^2$ | 40,000 | 40,000 | 40,000 | 40,000 |

So the answer is 40,000. The last row shows what "proportional" means: this product never changes.

**In symbols.**

| Sign | Say | Means |
|---|---|---|
| $a \approx b$ | a is about b | the difference does not matter here; a good text says how large it is |
| $a \ll b$, $b \gg a$ | a is much less than b, b is much greater than a | $a$ is so small that $a + b \approx b$ |
| $y \propto x$ | y is proportional to x | $y = c \cdot x$ with a fixed number $c$ that is not named |
| $a \pm b$ | a plus or minus b | the range from $a - b$ to $a + b$: $0.78 \pm 0.1$ goes from 0.68 to 0.88 |
| $a < b$, $a \le b$ | a is less than b, a is at most b | with $\le$ they may be equal; $x > c$ skips the row $c$ itself, $x \ge c$ reads it again |
| $\sim$ | about; or: is drawn from | $\sim 5$ ms is "about 5 ms"; $u \sim \text{Uniform}(0, 1)$ is "u is a random number between 0 and 1" |

![How much is missing without the small part, and four times the users for half the effect](images/much_less.svg)

**What to look at:** on the left, the orange part is hardly visible when it is 100 times smaller. On the right, every halving of the effect multiplies the bar by 4, whatever the constant is.

**Why it is true** that you may leave out the small part. Let $a$ and $b$ be positive. Use $b$ in the place of $a + b$. What is missing is $a$.
As a share of the exact value that is $\frac{a}{a + b}$, and because $a + b$ is larger than $b$,

$$\frac{a}{a + b} < \frac{a}{b}$$

So the relative error is always smaller than $a / b$. If $a$ is 1% of $b$, you lose less than 1%. (If the small part is negative, the error is a little *larger* than its share: $100 - 1 = 99$, and
$1 / 99 = 1.01$%.) In a fraction it is just as good: $1 / b$ is larger than $1 / (a + b)$ by the factor $\frac{a + b}{b} = 1 + \frac{a}{b}$, in the example
by 1.01. "Much less" has no fixed limit. It depends on how exact you must be: 10 times smaller costs up to 10%, 100 times smaller up to 1%.

**Try both ends of a formula.** After a miss, a copy stays in the cache for some time. In this time $x$ more requests arrive on average, and all of them are hits. One miss and $x$ hits: the hit ratio is $\frac{x}{1 + x}$.

- If $x \gg 1$, leave out the 1: about $\frac{x}{x} = 1$, nearly always a hit. For $x = 99$ it is 99%.
- If $x \ll 1$, leave out the $x$ below the line: about $x$, nearly always a miss. For $x = 0.01$ it is 1%.

These two **limiting cases** explain why popular photos load fast and old photos do not
([Instagram interview](https://github.com/aman1117/system-design/blob/main/interviews/27-instagram.md#64-serving-cdn-url-design-responsive-images-and-private-media)).

**And why the constant does not matter.** If $y = c \cdot x$, then

$$\frac{y_2}{y_1} = \frac{c \cdot x_2}{c \cdot x_1} = \frac{x_2}{x_1}$$

The unknown $c$ cancels. So one measured case is enough to calculate all others. In the question, $\frac{n_2}{n_1} = \frac{\delta_1^2}{\delta_2^2} = \frac{2^2}{1^2} = 4$.

There is one case where you can find the constant: when all values must add up to 1. The rag module gives every word a weight $w_j \propto v_j$ with $\sum_j w_j = 1$. Then $1 = \sum_j c \cdot v_j = c \cdot \sum_j v_j$, so
$c = 1 / \sum_j v_j$ and

$$w_j = \frac{v_j}{\sum_i v_i}$$

"Each value divided by the total." You will meet this step again and again.

**Careful.** *"A very small number can always be left out."* Only if it is *added* to a large one. In $\lambda / \mu$ or $1000 \cdot \lambda$ it decides everything. And if the large parts cancel, only the small part is left: $(b + a) - b = a$.

**Your turn.** The time between two failures of a cluster is $\propto 1 / N$ for $N$ machines. One machine fails once in 50,000 hours. How often does a cluster of 1,000 machines fail? And three words have the values $v = (4, 2, 2)$. What are their weights?

<details><summary>Answer</summary>

1,000 times as many machines, so the time is 1,000 times shorter: $50{,}000 / 1{,}000 = 50$ hours, about every second day.

The total is 8, so the weights are $4/8 = 0.5$, $2/8 = 0.25$ and $2/8 = 0.25$. They add up to 1.

</details>

**Where it is used.**
[observability: how many users an experiment needs](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[blob storage: failures are much rarer than repairs](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[rag: weights proportional to the rarity of a word](https://github.com/aman1117/ml/blob/main/rag/README.md#6-dense-retrieval-and-contrastive-learning) ·
[caching: what happens to a key that is almost never requested](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) ·
[ML training platform: more machines, more failures](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#12-what-great-looks-like-senior-vs-staff-vs-principal)

---

## Percent and percentage points

**The question.** A dashboard shows that the hit ratio of a cache fell from 99% to 98%. "Only one percent", says a colleague. The cache gets 100,000 requests per second. How many percent more
work does the database get: 1%? 2%? More?

**Small example.** Count the requests per second. The database sees only the misses.

| | Before | After | Change |
|---|---|---|---|
| hit ratio | 99% | 98% | 1 percentage point less |
| hits | 99,000 | 98,000 | 1% less |
| misses, the work of the database | 1,000 | 2,000 | **100% more** |

It is one event, and all three sentences are true. The database gets twice the load.

**In symbols.** Percent means "per hundred": 27% is $27/100 = 0.27$. Three calculations use it:

- a **share**: $\frac{\text{part}}{\text{whole}}$. 1,000 misses of 100,000 requests are 0.01, that is 1%.
- a **relative change**: $\frac{\text{new} - \text{old}}{\text{old}} = \frac{\text{new}}{\text{old}} - 1$. For the misses $\frac{2000}{1000} - 1 = 1$, that is +100%.
- a difference of two percentages, counted in **percentage points**: $98 - 99 = -1$ point.

Every sentence about a change is a factor. Translate it first, then calculate:

| Words | Factor |
|---|---|
| 27% more | 1.27 |
| 20% less | 0.8 |
| twice as much, or 100% more | 2 |
| three times as much, or 200% more | 3 |
| a tenth, or 90% less | 0.1 |
| 5% *of* it | 0.05 |

For tiny shares people use **parts per million**: 1 ppm is $1/1{,}000{,}000$. A clock that drifts by 200 ppm is wrong by $0.0002 \cdot 86{,}400 = 17$ seconds after one day.

![One hundred requests before and after, and plus 50 percent followed by minus 50 percent](images/percent.svg)

**What to look at:** on the left, one orange square becomes two. The blue area hardly changes, the orange one doubles. On the right, the second 50% is taken from a larger number than the first.

**Why it is true** that percent changes multiply and do not add. Write a change of $r$ as a fraction, for example $r = 0.5$ for +50%.

1. The value $v$ grows by $r v$. The new value is $v + r v = (1 + r) \cdot v$, because $v$ is a common factor.
2. The next change $s$ is taken from the *new* value. So the result is $(1 + s) \cdot (1 + r) \cdot v$.
3. Each change is one factor. A chain of changes is a product.

For +50% and then −50%: $1.5 \cdot 0.5 = 0.75$. A quarter is lost, not nothing. In a product the order does not matter, so −50% and then +50% gives the same. Two rules follow directly:

- **Undo a fall of 20%:** you need the factor $1 / 0.8 = 1.25$, a rise of 25%. To undo −50% you need +100%, to undo −90% you need +900%.
- **A share of a share:** 10% of 5% is $0.1 \cdot 0.05 = 0.005$, that is 0.5%. With people: of 1,000 users, 5% are 50, and 10% of these 50 are 5. The word "of" means "times".

**Careful.** *"The server is 75% busy and gets 27% more requests, so it is 102% busy."* The 27% are taken from the *requests*, not from the capacity: $0.75 \cdot 1.27 = 0.95$. It is 95% busy. Whenever you read a percentage, ask: percent of what?

**Your turn.** A job sends 18,000 records over the network. With a small change it sends 1,327. How much less is that, in percent? How many times less? And an error rate rises from 0.02% to 2%. Is that much?

<details><summary>Answer</summary>

$1 - 1327 / 18000 = 0.926$, so about 93% less. $18000 / 1327 = 13.6$, so about 14 times less.

The error rate rises by 1.98 percentage points, which sounds small. But $2 / 0.02 = 100$: there are 100 times as many errors.

</details>

**Where it is used.**
[caching: the value of one point](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) ·
[estimation: percent or percentage points?](https://github.com/aman1117/system-design/blob/main/estimation/README.md#3-powers-of-two-units-and-rules-of-thumb) ·
[estimation: extra requests on a busy server](https://github.com/aman1117/system-design/blob/main/estimation/README.md#94-hedges-are-load-too-the-hedge-storm) ·
[stream processing: 93% fewer records](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#2-mapreduce-map-shuffle-reduce) ·
[evals: error bars in points](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number)

---

## Powers of ten and powers of two

**The question.** You add a node to a database, and 6 TB must be copied to it. To protect the users, the copy may use only 200 MB per second. How long does it take: minutes, hours or days?

**Small example.** Write each number as something between 1 and 10, times a power of ten. The small number above counts the tens that are multiplied: $10^3 = 10 \cdot 10 \cdot 10 = 1000$.

- 6 TB is 6 million million bytes: $6 \cdot 10^{12}$.
- 200 MB is 200 million bytes: $2 \cdot 10^{8}$.
- Divide the front numbers: $6 / 2 = 3$. Subtract the exponents: $12 - 8 = 4$.

The copy takes $3 \cdot 10^4 = 30{,}000$ seconds. Divide by 3,600: about 8.3 hours. No zeros were counted.

**In symbols.** This way of writing is called **scientific notation**:

```math
x = m \cdot 10^{e} \quad (1 \le m < 10) \qquad\qquad 10^a \cdot 10^b = 10^{a + b} \qquad \frac{10^a}{10^b} = 10^{a - b}
```

"To multiply, add the exponents. To divide, subtract them." A negative exponent makes a small number: $10^{-3} = 1/1000 = 0.001$. Programs write an `e` for "times ten to the power of": `4.69e22` is $4.69 \cdot 10^{22}$, and
`3.8e-10` is $3.8 \cdot 10^{-10}$. (A number that starts with `0x` is something else: it is written with 16 digits, see [Binary, hexadecimal and other bases](../number_theory/README.md#binary-hexadecimal-and-other-bases).) Two numbers are **one order of magnitude** apart if one is about 10 times the other.

Large units have short names. There are two families, one based on 1,000 and one based on $2^{10} = 1024$:

| Name | Say | Bytes | Name | Say | Bytes | Larger by |
|---|---|---|---|---|---|---|
| kB, often KB | kilobyte | $10^3$ | KiB | kibibyte | $2^{10}$ | 2.4% |
| MB | megabyte | $10^6$ | MiB | mebibyte | $2^{20}$ | 4.9% |
| GB | gigabyte | $10^9$ | GiB | gibibyte | $2^{30}$ | 7.4% |
| TB | terabyte | $10^{12}$ | TiB | tebibyte | $2^{40}$ | 10.0% |
| PB | petabyte | $10^{15}$ | PiB | pebibyte | $2^{50}$ | 12.6% |
| EB | exabyte | $10^{18}$ | EiB | exbibyte | $2^{60}$ | 15.3% |

In the other direction: milli (m) is $10^{-3}$, micro (µ) is $10^{-6}$, nano (n) is $10^{-9}$.

![Times from a cache read to a year on one axis, and the growing gap between the prefixes](images/powers.svg)

**What to look at:** on the left, almost 17 orders of magnitude fit on one line, because each step multiplies. On the right, the gap between the two families is small for KiB and large for EiB.

**Why it is true** that the exponents add. Count the tens:

$$10^2 \cdot 10^3 = (10 \cdot 10) \cdot (10 \cdot 10 \cdot 10) = 10^5$$

Two tens and three tens are five tens. In a division, every ten below cancels one ten above: $10^5 / 10^2 = 10^3$. If there are more tens below, some are left there: $10^2 / 10^5 = 1 / 10^3$. The rule gives $10^{2 - 5} = 10^{-3}$. So a negative
exponent *must* mean "one divided by", or the rule would break. And $10^3 / 10^3 = 1$, so $10^0 = 1$: the product of nothing again. (More in [Exponents](../exponents_logs/README.md#exponents).)

**Why the exponent decides** which number is larger. Compare $m \cdot 10^a$ with $k \cdot 10^b$. The front numbers are at least 1 and always below 10. So the first number is at least $10^a$, and the second one is less than $10^{b+1}$. If $a$ is larger than $b$, it is at
least $b + 1$. Then the first number wins, whatever stands in front: $2 \cdot 10^{-14}$ is larger than $8 \cdot 10^{-31}$.

**Why the gap grows.** $2^{10} = 1024 = 1.024 \cdot 10^3$. With three such factors, $2^{30} = 1.024^3 \cdot 10^9 = 1.074 \cdot 10^9$. Every step to the next prefix brings one more factor of 1.024.

**Careful.** *"My new 1 TB disk has only 931 GB. Somebody took 69 GB."* Nothing is missing. The disk has $10^{12}$ bytes, and $10^{12} / 2^{30} = 931$. The maker counts in GB. Some systems, Windows for example,
count in GiB but write GB. Also, `16 KB` in a configuration file usually means 16,384 bytes. If 5% matter to you, look it up.

**Your turn.** Amazon S3 is designed for 11 nines of durability: a stored object gets lost with a probability of $10^{-11}$ per year. You store 10 million objects. How many do you lose per year on average, and how long does it take to lose one? Which is larger, 1.3e-8 or 5e-9?

<details><summary>Answer</summary>

10 million is $10^7$. So $10^7 \cdot 10^{-11} = 10^{-4}$ objects per year. One object is lost in $1 / 10^{-4} = 10^4 = 10{,}000$ years on average.

1.3e-8 is larger: $-8$ is larger than $-9$. Written out, 0.000000013 against 0.000000005.

</details>

**Where it is used.**
[partitioning: how long does it take to move 6 TB?](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#6-how-many-partitions-fixed-dynamic-or-proportional-to-nodes) ·
[estimation: powers of two, units and rules of thumb](https://github.com/aman1117/system-design/blob/main/estimation/README.md#3-powers-of-two-units-and-rules-of-thumb) ·
[blob storage: what 11 nines mean](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[distributed: 4.69e22 operations for one training run](https://github.com/aman1117/ml/blob/main/distributed/README.md#1-why-distributed-training-the-two-walls) ·
[serving: operations per byte](https://github.com/aman1117/ml/blob/main/serving/README.md#2-inference-math-2n-flops-the-kv-cache-memory-bandwidth)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The sum sign is advanced mathematics." | It is a `for` loop with `+=`. | Say the loop aloud: start, end, what is added. |
| "The symbol $W_{23}$ is number 23 of a list." | Two indices belong to a table. | Row 2, column 3. |
| "The average $\frac{1}{n} \sum_i s_i$ is `1 / n * sum`." | For whole numbers, `1 / n` is 0 in C++ as soon as n is 2 or more. | `sum / n`, and at least one of them a `double`. |
| "The power $2^{10}$ is `2 ^ 10`." | In C++ `^` is XOR, and the result is 8. | `1 << 10`, or `std::pow(2, 10)`. |
| "The end is never included." | $\sum_{i=1}^{n}$ includes $n$; $[a, b)$ leaves out $b$. | Look at the sign, not at a habit. |
| "The same letter means the same thing everywhere." | $\sigma$ is a function in one module and a spread in the next one. | Look for the sentence that introduces it. |
| "+50% and −50% cancel." | $1.5 \cdot 0.5 = 0.75$. | Percent changes are factors. |
| "A small number may be left out." | In a product it decides the result. | Only if it is added to something much larger. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. This is the first module, so two of them (7 and 9) use school maths in the place of an earlier module. For new numbers and a
spaced schedule use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* $\sum_{i=1}^{4} i^2 = 1 + 4 + 9 + 16 = \dots$

<details><summary>Answer</summary>

The sum is 30. Here $i$ is not an index but the number itself. In C++: `for (int i = 1; i <= 4; ++i) s += i * i;`

</details>

**2.** *(Finish the last two steps.)* Three services in a chain are up 99%, 99.9% and 99.99% of the time. The product is $0.99 \cdot 0.999 \cdot 0.9999 = 0.9889$. So the chain is up … % and down … % of the time.

<details><summary>Answer</summary>

Up 98.89%, down 1.11%. The weakest service alone is down 1% of the time. The other two add only 0.11 percentage points.

</details>

**3.** A test release goes to 5% of the users. 2% of their requests fail. What share of *all* requests fails because of it? (Every user sends equally many requests.)

<details><summary>Answer</summary>

A share of a share: $0.05 \cdot 0.02 = 0.001$, that is 0.1%, one request in a thousand.

</details>

**4.** Write this loop as a formula. Then calculate it for the counts 12, 8, 9 and 11, when 10 are expected each time.

```cpp
double x = 0;
for (int i = 0; i < k; ++i) x += (O[i] - E[i]) * (O[i] - E[i]) / E[i];
```

<details><summary>Answer</summary>

$\sum_{i=1}^{k} \frac{(O_i - E_i)^2}{E_i}$. With the numbers: $(4 + 4 + 1 + 1) / 10 = 1$. This is the famous
[chi-square](../inference/README.md#chi-square-do-the-counts-fit) sum. It compares observed counts with expected ones.

</details>

**5.** An int8 model needs 1 byte per number, the fp32 original needs 4. How many percent less memory is that? A colleague writes "300% smaller". What did he do?

<details><summary>Answer</summary>

$1 - 1/4 = 0.75$, so 75% less. He took the change from the *small* model: the original is 300% larger than the int8 model. Nothing can be more than 100% smaller, because then less than nothing is left.

</details>

**6.** A model scores three answers with logarithms of probabilities: $-6$, $-5$ and $-9$. The answers have 2, 1 and 6 words. Which one is the argmax? Which one is the argmax of the scores *per word*?

<details><summary>Answer</summary>

The largest of $-6, -5, -9$ is $-5$: the argmax is 2. Per word the scores are $-3$, $-5$ and $-1.5$: the argmax is 3. Dividing all scores by the *same* positive number never changes the winner. Here each one
is divided by its own number, so the order can change.

</details>

**7.** *(School maths.)* You drive 60 km at 30 km/h and then 60 km at 60 km/h. The average speed is $\frac{\sum_i d_i}{\sum_i t_i}$, all distances divided by all times. Is it 45 km/h?

<details><summary>Answer</summary>

The times are 2 hours and 1 hour. So $120 / 3 = 40$ km/h, not 45. You spend more time at the slow speed. A fraction of two sums is not the average of the fractions. See
[Averages that mislead](../statistics/README.md#averages-that-mislead).

</details>

**8.** A GPU does 312 TFLOP/s ($10^{12}$ operations each) and reads 2 TB/s from its memory. How many operations can it do for each byte that it reads?

<details><summary>Answer</summary>

$\frac{312 \cdot 10^{12}}{2 \cdot 10^{12}} = 156$. The powers of ten are equal, so they cancel completely. If a program does fewer than 156 operations per byte, the GPU waits for its memory.

</details>

**9.** *(School maths.)* The length of the arrow from $(0, 0)$ to $(3, 4)$ is $\sqrt{\sum_i x_i^2}$. Calculate it. Is it the same as $\sum_i \lvert x_i \rvert$?

<details><summary>Answer</summary>

$\sqrt{9 + 16} = 5$, by Pythagoras. The other sum is $3 + 4 = 7$: the way along the streets instead of the straight line. Both are used, see [Length and distance](../vectors/README.md#length-and-distance).

</details>

**10.** Now the formula from the top of this page. Read it aloud. Write it as a loop. Then calculate it for a query with two words: $\mathrm{idf} = 2$ and 1, $\mathrm{tf} = 3$ and 0, and a
text $d$ of average length. Use $k_1 = 1.2$.

<details><summary>Answer</summary>

"The score of q and d is the sum, over all words t in the query q, of idf of t times a fraction. Above the line: tf of t and d, times k one plus one. Below the line: tf of t and d, plus k one times: one minus b
plus b times the length of d over the average length."

```cpp
double score = 0;
for (const auto& t : q)
    score += idf(t) * tf(t, d) * (k1 + 1) / (tf(t, d) + k1 * (1 - b + b * length(d) / avgdl));
```

The text has the average length, so $\lvert d \rvert / \text{avgdl} = 1$ and the inner bracket is $1 - b + b = 1$. The first word gives $2 \cdot \frac{3 \cdot 2.2}{3 + 1.2} = 3.14$. The second word does not occur in the text and gives 0. The score is 3.14.

You have just read the formula that many search engines use.

</details>

**11.** The requests in a rate limiter are counted in the window $(t - 60, t]$, in seconds. It is now $t = 100$. Which of the requests at 40, 41, 99.5 and 100 count?

<details><summary>Answer</summary>

$(40, 100]$: 41, 99.5 and 100. The request at 40 is exactly 60 seconds old and does not count any more. The request that arrives just now does.

</details>

**12.** *(Explain it.)* A friend says: "I can't read formulas. You need talent for that." Answer in three sentences.

<details><summary>One possible answer</summary>

A formula is a short program in another spelling: letters are variables, small numbers below are indices, and the big sigma is a loop. Nobody can read a new spelling before somebody explains it. Put small numbers in the place of the letters,
say the loop aloud, and it becomes an ordinary calculation.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Read the softmax formula aloud. Why does it need two different indices?</summary>

$p_k = \frac{e^{z_k}}{\sum_j e^{z_j}}$: "p k equals e to the z k, divided by the sum over j of e to the z j". $k$ is the class I ask about, and it stays fixed. $j$ is the loop variable of the sum and runs over all
classes. With one letter for both, the same name would stand for two things.

</details>

<details><summary>2. Why do most systems use ranges that include the start but not the end?</summary>

The length is end minus start. The end of one range is the start of the next one, so every key or time has exactly one home. An empty range is simply start = end. With both ends included, keys on a border belong to two ranges.

</details>

<details><summary>3. The hit ratio of your cache falls from 99% to 98%. Do you wake somebody up?</summary>

Probably. It is one percentage point, but the misses double, so the database gets twice the load. If it has less than half of its capacity free, it will fall behind. I always translate a hit ratio into misses per second.

</details>

<details><summary>4. What is the sum of an empty list, and what is the product? Why does it matter in code?</summary>

0 and 1: the values that change nothing. For max it is minus infinity, for min plus infinity. They are the right start values for a loop, and they make it safe to split the work: an empty shard then changes nothing in the final result.

</details>

<details><summary>5. An experiment needs n users, and n is proportional to one over delta squared. What do you tell a team that wants to see an effect half as large?</summary>

Four times the users, or four times the time with the same traffic. The constant does not matter for the comparison. It is often cheaper to reduce the noise than to wait four times as long.

</details>

<details><summary>6. When may you drop a term from a formula?</summary>

When it is added to something much larger. The relative error is then below the ratio of the two: 1% if the term is 100 times smaller. I say the ratio aloud, so that others can check it. I may never drop a small *factor*, and I am careful if a term is negative or if the large terms cancel.

</details>

<details><summary>7. A customer bought 1 PB and your tool shows 0.89. Where is the rest?</summary>

It is a difference of units. 1 PB is $10^{15}$ bytes, and 1 PiB is $2^{50}$ bytes, 12.6% more. $10^{15} / 2^{50} = 0.888$. The tool shows PiB. At this size the difference is over 100 TB, so contracts and dashboards must use the same unit.

</details>

<details><summary>8. How do you read a formula that you have never seen?</summary>

First I find out what is known and what is asked. Then I look for the sentence that introduces each letter. I read from the outside to the inside: fraction, sum, what is added. I put in tiny numbers, for example a list with two
elements. Finally I write the loop and compare its result with my calculation.

</details>

## Resources

- [Math as code](https://github.com/Experience-Monks/math-as-code): the common symbols next to JavaScript, with a Python version. Good for a second explanation.
- [Edsger W. Dijkstra: Why numbering should start at zero](https://www.cs.utexas.edu/~EWD/transcriptions/EWD08xx/EWD831.html): a short note from 1982 that compares the four kinds of intervals.
- [Maths is Fun: Sigma notation](https://www.mathsisfun.com/algebra/sigma-notation.html): more small sums, in very simple English.
- [NIST: Prefixes for binary multiples](https://physics.nist.gov/cuu/Units/binary.html): where KiB, MiB and GiB come from, and why kB and KiB were mixed up.
- [Detexify](https://detexify.kirelabs.org/): draw a sign that you don't know, and it tells you its name.
- Next in this repo: [Units, rates and estimates](../units/README.md), then [Functions and their shapes](../functions/README.md).
