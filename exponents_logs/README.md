# Exponents and logarithms

An exponent counts how often you multiply. A logarithm asks the question backwards: *how often must I multiply to get there?*
These two ideas are behind most formulas of both repos: how fast traffic and retries grow, why an index finds one of a billion
rows in four page reads, how old data is forgotten, what a chart with a log axis really shows, and how a network turns scores
into probabilities.

**After this module** you can calculate with powers in your head, say every logarithm as a question in plain words, switch
between the bases 2, $e$ and 10, and work out a softmax by hand.

**Before you start:** you need powers of ten
([Powers of ten and powers of two](../notation/README.md#powers-of-ten-and-powers-of-two)) and the idea that a function can be undone
([What a function is](../functions/README.md#what-a-function-is)). Quick test: if $10^2 \cdot 10^3 = 10^5$ is no surprise, and you
know what undoes "times 3", you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Exponents](#exponents) | What does "to the power of −0.8" mean? |
| [Exponential growth](#exponential-growth) | Is 4% a month the same as 48% a year? |
| ★ [Logarithms](#logarithms) | How can four page reads find one of a billion rows? |
| [Rules of logarithms](#rules-of-logarithms) | Why does training code add logarithms instead of multiplying probabilities? |
| [The number e and the natural logarithm](#the-number-e-and-the-natural-logarithm) | Where does 2.718… come from, and why does all ML code use it? |
| [Exponential decay and half-life](#exponential-decay-and-half-life) | How can one number remember the recent past and forget the rest? |
| [Log scales and log-log plots](#log-scales-and-log-log-plots) | How do I read a chart whose axis goes 1, 10, 100? |
| [Softmax, temperature and log-sum-exp](#softmax-temperature-and-log-sum-exp) | How do scores become probabilities? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `doubling_visual.cpp` | **Step by step in your terminal:** start with 1, double it again and again, and meet all eight lessons on the way. Press Enter for each step. |
| `growth.cpp` | Growth or decay by p percent per step, the doubling time, retries through a stack of layers, and the waits of a backoff. Change the numbers. |
| `softmax.cpp` | Your own scores and temperature. Add 1,000 to every score and watch the simple formula break. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module exponents_logs`). |
| `exponents_logs_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** each lesson uses the ones before it. Run `./run exponents_logs/doubling_visual` after
[Rules of logarithms](#rules-of-logarithms), and once more at the end. Do the [mixed practice](#mixed-practice) on another day.

---

## Exponents

**The question.** In a cache, a few keys get most of the requests. A common model says: the key with popularity rank $r$ (1 is the
most popular) gets requests in proportion to $r^{-0.8}$. "Multiply $r$ by itself minus 0.8 times" makes no sense. So what does it
mean, and who decided that? Guess first: is $100^{-0.8}$ a negative number, a small number or a large number?

**Small example.** Start where nothing is strange. $2^3$ (say "two to the power of three") means $2 \cdot 2 \cdot 2 = 8$. The 2 is
the **base**. The 3 is the **exponent**: it counts the factors. So all we do is count factors:

- Multiply: $2^3 \cdot 2^2 = (2 \cdot 2 \cdot 2) \cdot (2 \cdot 2) = 2^5 = 32$. Three factors and two factors are five.
- Divide: $2^5 / 2^2 = 2^3 = 8$. Two of the five factors cancel.
- Power of a power: $(2^3)^2 = (2 \cdot 2 \cdot 2) \cdot (2 \cdot 2 \cdot 2) = 2^6 = 64$. Two groups of three are six.

Now walk down the stairs. Every step takes one factor away, so it divides by 2:

| $2^3$ | $2^2$ | $2^1$ | $2^0$ | $2^{-1}$ | $2^{-2}$ | $2^{-3}$ |
|---|---|---|---|---|---|---|
| 8 | 4 | 2 | 1 | 1/2 | 1/4 | 1/8 |

Nothing forces you to stop at $2^1$. A negative exponent means "divide that often". The result is small, but never negative.

And *between* the steps? Half a step must be a factor that, used twice, makes one full factor of 2. That is $\sqrt{2} \approx 1.41$,
because $1.41 \cdot 1.41 \approx 2$. So $2^{1/2} = \sqrt{2}$.

Back to the question. $100^{0.8} = (10^2)^{0.8} = 10^{1.6}$: one full factor of 10 and 0.6 of the next one. A calculator says
$10^{0.6} = 3.98$, so this is $10 \cdot 3.98 = 39.8$. The minus sign turns it over: $100^{-0.8} = 1 / 39.8 \approx 0.025$. The key
with rank 100 gets 2.5% of the requests of the most popular key.

![The curve of powers of two, and requests falling with the popularity rank](images/powers.svg)

**What to look at:** on the left, one step to the right always doubles the value, also where the exponent is negative. Half a step
always multiplies by 1.41. On the right, the question: the second key gets 57% of the requests of the first, the tenth 16%.

**In symbols.** For positive bases $a$ and $b$ and any exponents $m$ and $n$ (in the two rules with a root, $n$ is 1, 2, 3, …):

```math
\begin{aligned}
a^m \cdot a^n &= a^{m+n} &\qquad \frac{a^m}{a^n} &= a^{m-n} &\qquad (a^m)^n &= a^{m \cdot n} &\qquad (a \cdot b)^n &= a^n \cdot b^n \\[6pt]
a^0 &= 1 & a^{-n} &= \frac{1}{a^n} & a^{1/n} &= \sqrt[n]{a} & a^{m/n} &= \big(\sqrt[n]{a}\big)^m
\end{aligned}
```

"Multiplying powers of the same base adds the exponents, dividing subtracts them, a power of a power multiplies them." The sign
$\sqrt[n]{a}$ (say "the n-th root of a") is the positive number that gives $a$ when you multiply $n$ copies of it: $\sqrt[3]{8} = 2$.

**Why it is true.** For the exponents 1, 2, 3, … we counted the factors, and that is the whole proof. For 0, $-3$ or $\frac{1}{3}$ nobody can
count factors. Here people *chose* a meaning. But if we want to keep the first rule, only one choice is possible:

1. **Zero.** $2^0 \cdot 2^3$ must be $2^{0+3} = 2^3$. Only the number 1 does that. So $2^0 = 1$.
2. **Negative.** $2^{-3} \cdot 2^3$ must be $2^0 = 1$. So $2^{-3} = 1/8$.
3. **Fractions.** $2^{1/3} \cdot 2^{1/3} \cdot 2^{1/3}$ must be $2^1$. So $2^{1/3}$ is the third root of 2. For $2^{1/2}$ there seem
   to be two choices, because $-\sqrt{2}$ times itself is 2 as well. But $2^{1/2} = 2^{1/4} \cdot 2^{1/4}$ is a number times itself,
   and that is never negative.

Does the rule then hold for *every* pair of fractions? Try $2^{1/2} \cdot 2^{1/3}$. Cut both into sixths, with the small factor
$b = 2^{1/6}$. Six of them make 2. So three of them make $2^{1/2}$, because $b^3 \cdot b^3 = b^6 = 2$. And two of them make
$2^{1/3}$, because $b^2 \cdot b^2 \cdot b^2 = b^6 = 2$. Together that is five: $b^5 = 2^{5/6}$, and indeed
$\frac{1}{2} + \frac{1}{3} = \frac{5}{6}$. With a common denominator you are back to counting factors. That works for all fractions,
and for the other rules too. (An exponent that is not a fraction, such as $\sqrt{2}$, can be squeezed between fractions as tightly as
you like.) Why must the base be positive? Because $0^{-1}$ would be $\frac{1}{0}$, and $(-4)^{1/2}$ would be a number that gives $-4$
when you multiply it by itself. Neither exists.

**Powers of two.** With $n$ bits you can write $2^n$ different values, because every extra bit doubles the number of patterns
([Multiply choices, add cases](../counting/README.md#multiply-choices-add-cases)). The largest value is $2^n - 1$, because counting
starts at 0: a 4-bit counter stops at 15. These are worth knowing by heart:

| $2^4$ | $2^7$ | $2^8$ | $2^{10}$ | $2^{16}$ | $2^{17}$ | $2^{32}$ | $2^{64}$ |
|---|---|---|---|---|---|---|---|
| 16 | 128 | 256 | 1,024 | 65,536 | 131,072 | ≈ 4.3 billion | $\approx 1.8 \cdot 10^{19}$ |
| 4-bit weights | 7 data bits | one byte | about a thousand | 16-bit numbers | a "128k" context | 32-bit integers | 64-bit hashes |

- **Big powers in your head.** $2^{10} \approx 10^3$. So $2^{64} = 2^4 \cdot (2^{10})^6 \approx 16 \cdot 10^{18}$. The exact value is 15%
  larger: 1,024 is 2.4% more than 1,000, and we made that error six times.
- **Different bases? Give them the same one.** A webhook signature has 64 characters with 16 choices each. That is
  $16^{64} = (2^4)^{64} = 2^{256}$: 256 bits. And there are $62^7$ short links with 7 letters or digits. 62 is a little less than
  $64 = 2^6$, so that is a little less than $2^{42}$.
- **Scaling by a power of two is exact.** A computer stores a number as digits times a power of two. Multiplying by $2^{16}$ changes
  only that power. No digit is lost, so dividing brings back the old number exactly, as long as it fits
  ([Floating-point numbers](../numerics/README.md#floating-point-numbers)).
  [Training with 16-bit numbers](https://github.com/aman1117/ml/blob/main/distributed/README.md#3-mixed-precision-and-loss-scaling) uses this.

**Careful.** *"Adding powers adds the exponents."* No: $2^3 + 2^2 = 8 + 4 = 12$, not 32. The rules are about *multiplying* powers.

**Your turn.** An upload can break at any moment, and every second is equally risky. It survives one minute with probability 0.98.
With what probability does a part of 40 seconds survive? (Hint: cut the minute into pieces of 20 seconds.)

<details><summary>Answer</summary>

Let $s$ be the probability to survive 20 seconds. Three such pieces make a minute, so $s^3 = 0.98$ and $s = 0.98^{1/3} = 0.9933$. The
part needs two pieces: $s^2 = 0.98^{2/3} = 0.9866$. So 1.3% of the parts fail. "To the power of 2/3" simply means "for two thirds of
a minute".

</details>

**Where it is used.**
[blob storage: how often a 40-second part of an upload fails](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#10-multipart-and-resumable-uploads-presigned-urls) ·
[estimation: powers of two as powers of ten](https://github.com/aman1117/system-design/blob/main/estimation/README.md#3-powers-of-two-units-and-rules-of-thumb) ·
[api design: how many signatures an attacker would have to try](https://github.com/aman1117/system-design/blob/main/api_design/README.md#7-webhooks-done-right) ·
[caching: requests fall like a negative power of the rank](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget) ·
[llama: rotation speeds as negative, fractional powers](https://github.com/aman1117/ml/blob/main/llama/README.md#31-the-idea)

---

## Exponential growth

**The question.** Your traffic grows by 4% every month. "That is 12 times 4, so 48% a year", says a colleague. Is the true number
smaller, equal or larger? And when will you need twice as many servers?

**Small example.** Call today's traffic 100.

- After one month: $100 + 4 = 104$.
- After two months: 4% of 104 is 4.16, so $104 + 4.16 = 108.16$. Not 108: the extra 0.16 is growth on the growth.
- Every month is "times 1.04". After 12 months: $100 \cdot 1.04^{12} = 160$.

So it is **60%, not 48%**. You don't need a calculator for the power. Square three times: $1.04^2 = 1.082$, $1.04^4 = 1.170$,
$1.04^8 = 1.369$. Then $1.04^{12} = 1.04^8 \cdot 1.04^4 = 1.369 \cdot 1.170 \approx 1.60$.

**In symbols.**

```math
x_t = x_0 \cdot (1 + r)^t
```

"The value after $t$ steps is the start value times the growth factor, once for every step." Here $x_0 = 100$ (say "x zero") is the
value at the start, $r = 0.04$ is the growth per step, $1 + r = 1.04$ is the **growth factor**, and $t = 12$ is the number of steps.

| | Each step | After $t$ steps | Here, after a year |
|---|---|---|---|
| **linear** | *adds* the same amount $d$ | $x_0 + d \cdot t$ | $100 + 4 \cdot 12 = 148$ |
| **exponential** | *multiplies* by the same factor | $x_0 \cdot (1 + r)^t$ | $100 \cdot 1.04^{12} = 160$ |

To go from a long period to a short one, take a root. "Almost 100 times in four years" is $100^{1/4} \approx 3.2$ times per year. "Ten
times in 36 months" is $10^{1/36} = 1.066$, that is 6.6% per month.

![Adding 4 a month against multiplying by 1.04, and a tree of retries](images/growth.svg)

**What to look at:** on the left, both lines start together, but the blue one doubles every 17.7 months: 100, 200, 400. On the right,
three tries in each of five layers: every row has three times as many calls as the row above.

**Doubling time.** $1.04^{17} = 1.95$ and $1.04^{18} = 2.03$. So traffic doubles in a little less than 18 months. The **rule of 70** gives
almost the same without a calculator: divide 70 by the percentage, $70 / 4 = 17.5$ months. (The lesson
on [e](#the-number-e-and-the-natural-logarithm) shows where the 70 comes from.)

**Why it is true.** There are three claims in this lesson.

1. **It is a power.** 4% more than $x$ is $x + 0.04 x = 1.04 x$. So a step is a multiplication, always by the same number. Twelve equal
   factors are a twelfth power.
2. **Every doubling takes equally long.** Wait $D$ more steps: $x_0 \cdot 1.04^{t + D} = x_0 \cdot 1.04^t \cdot 1.04^D$. The last factor does
   not depend on $t$. If it is 2 once, it is 2 always. From 200 to 400 takes as long as from 100 to 200.
3. **Multiplying beats adding:** $(1 + r)^t \ge 1 + r t$ for every $r \ge -1$ and $t = 1, 2, 3, \dots$ After one step both sides are
   equal. Now suppose that it is true after $t$ steps, so the value is at least $1 + r t$. The next step multiplies by $1 + r$, which is
   not negative. So the new value is at least

   $$(1 + r t)(1 + r) = 1 + r (t + 1) + r^2 t$$

   The part $r^2 t$ is the growth on the growth, and it is never negative. So the claim is also true after $t + 1$ steps, and in the
   same way after every later step ([Induction](../logic_proof/README.md#induction)). This is **Bernoulli's inequality**. We need it
   again for the number $e$.

**Retries multiply.** A click goes through five layers to a database that is down. Every layer tries three times. The database gets
$3 \cdot 3 \cdot 3 \cdot 3 \cdot 3 = 3^5 = 243$ calls for one click, exactly when it is weakest. The same growth can help you, too: an index page
that points to 200 pages reaches $200^3 = 8$ million pages in three steps. And every random bit in a password doubles the work of an
attacker.

**Backoff** uses doubling to be patient. Before retry number $n = 0, 1, 2, \dots$ (the first retry is number 0) wait

```math
\text{wait}_n = \min(\text{cap},\ \text{base} \cdot 2^n)
```

With a base of 1 s and no cap, ten retries wait $1 + 2 + 4 + \dots + 512 = 1023$ s. So ten retries cover an outage of 17 minutes
([Geometric sums](../sequences_sums/README.md#geometric-sums)). The cap is a maximum. Without it the 20th wait would last $2^{19}$ s, six
days. If many clients fail together, add [jitter](../randomness/README.md#jitter), or they all come back together.

**Careful.** *"Exponential means fast."* It means *the same factor in every step*. Growth of 0.1% a day is also exponential, and it
needs almost two years to double. And $n^2$ is not exponential: there the variable is the base, not the exponent
([Quadratic and power-law growth](../functions/README.md#quadratic-and-power-law-growth)). But stacked exponents really explode:
`9**9**9` in Python means $9^{(9^9)} = 9^{387{,}420{,}489}$, a number with 370 million digits.

**Your turn.** You store 10 TB, and it grows by 60% a year. How much is it after five years? First guess with "5 times 60%".

<details><summary>Answer</summary>

Adding gives 300% more: 40 TB. Multiplying gives $1.6^2 = 2.56$, $1.6^4 = 2.56^2 = 6.55$ and $1.6^5 = 6.55 \cdot 1.6 = 10.5$. So it is
105 TB, more than twice the guess.

</details>

**Where it is used.**
[reliability: retries through five layers, and backoff](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[principal: a capacity forecast with 4% growth a month](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) ·
[networking: TCP doubles its window in every round trip](https://github.com/aman1117/system-design/blob/main/networking/README.md#3-tcp-handshakes-slow-start-and-why-bytes-cost-round-trips) ·
[key-value store interview: ten times in 36 months](https://github.com/aman1117/system-design/blob/main/interviews/03-key-value-store.md#2-back-of-the-envelope-estimates) ·
[agents: why the calculator tool limits exponents](https://github.com/aman1117/ml/blob/main/agents/README.md#4-designing-tools-the-agent-computer-interface)

---

## Logarithms

**The question.** A table has one billion rows. Its index is a tree: every page points to 200 pages below it, and the lowest pages
hold 200 rows each. How many pages must the database read to find one row? And how many for a *trillion* rows, 1,000 times as many?
Guess both.

**Small example.** One billion rows, 200 per page, fill 5 million pages. Start at the top page and count how often you must multiply by
200 until there are enough pages:

$$1 \to 200 \to 40{,}000 \to 8{,}000{,}000$$

Three times. So the search goes three steps down from the top page and reads **4 pages**. A trillion rows fill 5 billion pages. One more
step gives 1.6 billion, which is not enough, and another one 320 billion. That is 5 steps and **6 pages**: 1,000 times more rows cost
only two more reads.

![An index tree with 1, 200, 40,000 and 8,000,000 pages](images/tree_levels.svg)

**What to look at:** the width of the tree explodes, but the number of steps stays tiny. The logarithm counts the steps.

**In symbols.** "How many times must I multiply by $b$ to get from 1 to $x$?" The answer is called the **logarithm** of $x$ with base $b$:

```math
\log_b x = y \quad\text{means}\quad b^y = x
```

Here $x$ must be positive, and the base $b$ must be positive and not 1 (the proof below shows why). The two undo each other:
$\log_b(b^y) = y$ and $b^{\log_b x} = x$. Say "log base two of eight is three". Whenever you see a logarithm, read it as this
question:

| The question | Written | Answer |
|---|---|---|
| How many times must I double 1 to get 8? | $\log_2 8$ | 3 |
| How many times can I halve 1,024 until 1 is left? | $\log_2 1024$ | 10 |
| How many times must I multiply 1 by 10 to get a million? | $\log_{10} 1{,}000{,}000$ | 6, the number of zeros |
| And to get 0.001? | $\log_{10} 0.001$ | $-3$: I must *divide* 3 times |
| How many times must I double 1 to get 10? | $\log_2 10$ | 3.32: 3 doublings give 8, and 0.32 of a step is the missing factor 1.25 |
| How many times must I multiply 1 by $b$ to get 1? | $\log_b 1$ | 0 |

**Whole steps.** A search cannot go 2.91 steps down. So you round up, which is written $\lceil 2.91 \rceil = 3$ (say "ceiling", see
[Floor, ceiling and rounding](../functions/README.md#floor-ceiling-and-rounding)):

- **Levels of a tree.** Pages read: $1 + \lceil \log_{200} 5{,}000{,}000 \rceil = 1 + \lceil 2.91 \rceil = 4$.
- **Bits to name $n$ things:** $\lceil \log_2 n \rceil$. For 4,998 brands, $2^{12} = 4096$ patterns are too few and $2^{13} = 8192$ are enough. So 13 bits.
- **Halvings.** A [Merkle tree](../graphs/README.md#trees) (a tree of hashes) proves that an entry is in a log of 1,000 entries with at most
  $\lceil \log_2 1000 \rceil = 10$ hashes. For 10 billion entries it needs at most 34.

**Which base is meant?** That depends on the subject:

| Base | It counts | How it is written | Where you meet it |
|---|---|---|---|
| 2 | doublings, halvings, bits | $\log_2$, in books on algorithms often just $\log$ | algorithms, hashing, information |
| $e \approx 2.718$ | [growth in tiny steps](#the-number-e-and-the-natural-logarithm) | $\ln$, but `log` in C++, Python and NumPy, and usually $\log$ in ML papers | calculus, losses, ML code |
| 10 | zeros, "nines" | $\log_{10}$ | axes of charts, durability |
| any other | levels, buckets | $\log_{200}$, $\log_\gamma$ ("gamma") | index trees, histograms with growing buckets |

**To switch,** divide by the logarithm of the new base. Any base will do for the two logarithms, as long as it is the same:

```math
\log_b x = \frac{\ln x}{\ln b} = \frac{\log_2 x}{\log_2 b} = \frac{\log_{10} x}{\log_{10} b}
```

So $\log_{200} 5{,}000{,}000 = \ln 5{,}000{,}000 / \ln 200 = 15.42 / 5.30 = 2.91$ on any calculator. And a loss in natural units ("nats")
becomes bits when you divide it by $\ln 2 = 0.693$.

![One length measured with three rulers](images/rulers.svg)

**What to look at:** the distance from 1 to 1,000,000 is always the same. Only the unit changes: 19.93 doublings, 13.82 factors of $e$, or
6 factors of ten. One factor of ten is as long as 3.32 doublings. So 8 binary digits are worth only $8 / 3.32 = 2.4$ decimal digits.

**Why it is true.**

1. **There is exactly one answer.** For $b > 1$, $b^y$ goes up when $y$ goes up, from almost 0 to as large as you like, without a gap. So
   every positive $x$ is reached, and only once. Zero and negative numbers are never reached: they have no logarithm. (For a base between 0
   and 1, $b^y$ goes *down* when $y$ goes up, and the rest is the same. The base 1 is useless, because $1^y$ is always 1.)
2. **You may switch the base,** because it is a change of units, like metres and feet. From 1 to 5,000,000 is 22.25 doublings. One factor
   of 200 is 7.64 doublings. So $22.25 / 7.64 = 2.91$ factors of 200 fit in. The same with letters: let $y = \log_b x$, so $b^y = x$. Write
   both numbers as powers of 2, $b = 2^{\log_2 b}$ and $x = 2^{\log_2 x}$. Then

   $$2^{y \cdot \log_2 b} = b^y = x = 2^{\log_2 x}$$

   The base is the same and the value is the same, so by point 1 the exponents are the same: $y \cdot \log_2 b = \log_2 x$. Divide by
   $\log_2 b$ (it is not 0, because $b$ is not 1). With $e$ or 10 instead of 2 the proof is the same.
3. **It grows slowly.** If $b^y = x$, then $b^{y+1} = b \cdot x$. So the number must become $b$ times as large to add 1 to the logarithm.

**Solve for an exponent.** When does traffic that grows by 4% a month double? $1.04^t = 2$ asks: how many times must I multiply by 1.04 to
get 2? That is a logarithm with the unusual base 1.04, so $t = \ln 2 / \ln 1.04 = 0.693 / 0.0392 = 17.7$ months. In the same way,
$0.99^n = 0.5$ gives $n = \ln 0.5 / \ln 0.99 = 69$: a page that waits for 69 calls, each slow with probability 1%, is slow half of the
time.

**Counting nines.** For a small probability, ask how often you must *divide* by ten: $-\log_{10} 0.001 = 3$. A hit ratio of 99.9% misses
$10^{-3}$ of the requests: three nines. A failure detector that shows the suspicion level 8 says that so much silence has a chance
of $10^{-8}$ ([Availability and nines](../reliability/README.md#availability-and-nines)).

**The logarithm of a logarithm.** $\ln \ln n$ asks twice. For $n = 10^9$: $\ln n = 20.7$ and $\ln 20.7 = 3.0$. For any number of servers or
users you will ever have, it stays below 4. You meet it in load balancing ([Two choices](../sketches/README.md#two-choices)).

**Careful.** *"`std::log(1024)` is 10."* It is 6.93, because `log` is the natural logarithm in C++, and also in Python and NumPy. In
PostgreSQL `log` has base 10. If you mean bits, write `std::log2`. (In $O(\log n)$ the base does not matter: another base only multiplies
by a constant, and [Big-O](../complexity/README.md#big-o) ignores constants.)

**Your turn.** TCP first sends 14,600 bytes and doubles that in every round trip: 1, 2, 4, 8, … portions. After $k$ round trips, $2^k - 1$
portions have arrived. How many round trips does a page of 1 MB need?

<details><summary>Answer</summary>

$1{,}000{,}000 / 14{,}600 = 68.5$ portions. You need $2^k - 1 \ge 68.5$, so $2^k \ge 69.5$. $2^6 = 64$ is too small and $2^7 = 128$ is
enough: 7 round trips. As a formula: $\lceil \log_2 69.5 \rceil = \lceil 6.12 \rceil = 7$.

</details>

**Where it is used.**
[databases: the height of an index](https://github.com/aman1117/system-design/blob/main/databases/README.md#2-indexes-from-read-every-page-to-read-four-pages) ·
[security: at most ten hashes prove one entry of a thousand](https://github.com/aman1117/system-design/blob/main/security/README.md#16-audit-logs-and-transparency-hash-chains-and-merkle-trees) ·
[replication: a suspicion level that counts zeros](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning) ·
[observability: which growing bucket holds a latency](https://github.com/aman1117/system-design/blob/main/observability/README.md#5-histograms-and-quantile-sketches) ·
[tokenizer: from nats to bits](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#8-bits-per-byte-comparing-models-across-tokenizers)

---

## Rules of logarithms

**The question.** A language model reads a text of 1,000 characters and gives every correct character the probability 1/4. The probability
of the whole text is the product of 1,000 such numbers. Your program prints 0. It has to: the smallest positive `double` is about
$5 \cdot 10^{-324}$, and the product is much smaller. How can training code still tell a good model from a bad one?

**Small example.** Take only two characters, with the probabilities $\frac{1}{2}$ and $\frac{1}{4}$. Together that is
$\frac{1}{2} \cdot \frac{1}{4} = \frac{1}{8}$. Now ask "how many halvings?" three times. The answers are 1, 2 and 3. And $1 + 2 = 3$:
**multiplying the numbers adds the halvings.** So for the long text just count halvings: $1000 \cdot 2 = 2000$. That is an ordinary number.
And a better model needs fewer halvings.

The other rules work in the same way:

- Divide: $32 / 4 = 8$. In doublings: $5 - 2 = 3$.
- Power: $8^2 = 64$. In doublings: $2 \cdot 3 = 6$.
- Turn over: $1/8$ is 3 halvings, so $-3$ doublings.

**In symbols.** For positive $x$ and $y$, any number $k$ and any base (the same one everywhere):

```math
\log(x \cdot y) = \log x + \log y \qquad \log\frac{x}{y} = \log x - \log y \qquad \log(x^k) = k \cdot \log x \qquad \log\frac{1}{x} = -\log x
```

"A product becomes a sum. A ratio becomes a difference. A power becomes a factor. Turning a number over changes the sign."

![Two rulers with doublings at equal distances](images/slide_rule.svg)

**What to look at:** the second ruler starts where the first one shows 8. Go two doublings further, to its 4, and read 32 on the first
ruler. This tool is called a slide rule. Engineers multiplied with it until pocket calculators came in the 1970s.

**Why it is true.** Write both numbers as powers of the base: $x = b^u$ and $y = b^v$. By definition, $u = \log x$ and $v = \log y$. Now use
the [rules for exponents](#exponents):

1. $x \cdot y = b^u \cdot b^v = b^{u + v}$. The exponent of the product is $u + v$, so $\log(x \cdot y) = u + v$.
2. $x / y = b^{u - v}$. So the logarithm of the ratio is $u - v$.
3. $x^k = (b^u)^k = b^{k \cdot u}$. So $\log(x^k) = k \cdot u$.
4. $1 / x = x^{-1}$. This is rule 3 with $k = -1$.

So these are the rules for exponents again, seen from the side of the exponent.

**What you can now read:**

| In the repos | Rule | In words |
|---|---|---|
| $-\ln\frac{1}{C} = \ln C$ | turn over | the loss of a blind guess among $C$ classes |
| $\log_2(26^8) = 8 \cdot \log_2 26 = 37.6$ | power | each random letter adds the same 4.7 bits |
| $\ln(10 k) = \ln k + 2.30$ | product | if popularity falls like 1/rank, ten times more cached keys always add the same share of hits |
| $\log \pi - \log \pi_{\text{ref}} = \log\frac{\pi}{\pi_{\text{ref}}}$ | ratio | two models give an answer the probabilities $\pi$ ("pi") and $\pi_{\text{ref}}$; the difference of the logs compares them |
| $\log(x_0 \cdot g^t) = \log x_0 + t \cdot \log g$ | product, power | growth becomes a straight line |
| $\frac{e^s}{Q} = e^{s - \ln Q}$ | ratio | dividing by $Q$ is subtracting $\ln Q$ from the score $s$ |
| $\lambda \cdot e^u = e^{\ln \lambda + u}$ | product | adding $u$ to $\ln \lambda$ ("lambda") multiplies $\lambda$, which stays positive |
| $\log p \le 0$ for $p \le 1$ | sign | every further token can only lower the sum of log-probabilities, so a plain sum prefers short answers |

**A fair way to compare.** Twice as much is $\ln 2 = +0.69$, half as much is $\ln \frac{1}{2} = -0.69$, no change is $\ln 1 = 0$. In percent
the same two steps look different: +100% and −50%. This is why drift monitors and fine-tuning use log ratios.

**Careful.** *"The log of a sum is the sum of the logs."* No: $\log_2(8 + 8) = \log_2 16 = 4$, but $\log_2 8 + \log_2 8 = 6$. Only *products*
become sums. For the log of a sum there is no shortcut. It even has its own name,
[log-sum-exp](#softmax-temperature-and-log-sum-exp).

**Your turn.** Which password is harder to guess: 8 random lowercase letters, or 4 random words from a list of 7,776? How many times
harder? ($\log_2 26 = 4.70$ and $\log_2 7776 = 12.92$.)

<details><summary>Answer</summary>

Letters: $\log_2(26^8) = 8 \cdot 4.70 = 37.6$ bits. Words: $\log_2(7776^4) = 4 \cdot 12.92 = 51.7$ bits. The words win by 14.1 bits. Every bit
doubles the work, so they are $2^{14.1} \approx 17{,}500$ times harder.

</details>

**Where it is used.**
[rnn: the probability of a text becomes a sum](https://github.com/aman1117/ml/blob/main/rnn/README.md#3-training-loss-and-backpropagation-through-time-bptt) ·
[mlp: the loss of a random guess](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) ·
[security: how many bits a password has](https://github.com/aman1117/system-design/blob/main/security/README.md#2-password-storage-salts-work-factors-and-the-attackers-arithmetic) ·
[caching: ten times more cache, the same 19 points](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget) ·
[recommendation interview: correct a score by subtracting a logarithm](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#61-candidate-generation-two-tower--ann-collaborative-filtering-and-heuristics)

---

## The number e and the natural logarithm

**The question.** A Bloom filter is a row of bits. It has 1,000 of them, all 0. You pick a random bit and set it to 1, and you do this 1,000
times. What share of the bits is still 0 at the end: almost none, a third, or half?

**Small example.** Follow one bit. Each time, it is missed with probability $1 - \frac{1}{1000} = 0.999$. It is missed all 1,000 times with
probability $0.999^{1000} = 0.368$. So on average more than a third of the bits are still 0. Is that special for 1,000? Try other sizes,
always with as many picks as bits. The second row does the opposite: it *grows* by $\frac{1}{n}$ in each of $n$ steps.

| $n$ | 1 | 2 | 4 | 10 | 100 | 1,000 | 1,000,000 |
|---|---|---|---|---|---|---|---|
| shrink: $(1 - \frac{1}{n})^n$ | 0 | 0.25 | 0.316 | 0.349 | 0.366 | 0.3677 | 0.36788 |
| grow: $(1 + \frac{1}{n})^n$ | 2 | 2.25 | 2.441 | 2.594 | 2.705 | 2.7169 | 2.71828 |

Read the second row as growth of 100% in total, cut into $n$ equal parts. In one step it doubles. In two steps of 50% it is $1.5^2 = 2.25$,
because the second step also grows what the first one added. More and smaller steps help less and less. The result settles at a number
that is called $e = 2.71828\ldots$, and the first row settles at $1/e = 0.36788$.

![The two rows of the table as curves, and three exponential curves near 0](images/number_e.svg)

**What to look at:** on the left, both rows settle quickly: with 365 steps you see no difference any more. On the right, every curve $b^x$
goes through 1 at $x = 0$. With the base 2 it is too flat there, with 4 it is too steep. With $e$ the slope is exactly 1, so the curve
touches the line $1 + x$.

**In symbols.**

```math
e = \lim_{n \to \infty} \Big(1 + \frac{1}{n}\Big)^n \approx 2.71828 \qquad\qquad e^x = \lim_{n \to \infty} \Big(1 + \frac{x}{n}\Big)^n
```

Here $\lim$ ("limit") is the value that the numbers come as close to as you like when $n$ grows ([Limits](../derivatives/README.md#limits)).
In words: $e^x$ is what a growth of $x$ in total makes out of 1 when it happens in very many tiny steps. In the filter, $x = -1$. Code
writes `exp(x)`.

The **natural logarithm** is the logarithm with base $e$, written $\ln x$ (say "L N of x"). Its question is: how much growth in tiny steps
leads from 1 to $x$? For example $\ln 2 = 0.693$: a growth of 69% in tiny steps doubles.

**Why it is true.**

1. **The numbers settle.** They only go up, and they never pass 4 (proof below). A list that only goes up under a ceiling must settle
   somewhere ([Monotone sequences and limits](../sequences_sums/README.md#monotone-sequences-and-limits)).
2. **The same $e$ works for every $x$.** Take $x = 2$ and $n = 2000$: $(1 + \frac{2}{2000})^{2000} = 1.001^{2000} = (1.001^{1000})^2$, almost
   $e^2$. For any $x > 0$, $n = x \cdot m$ steps give $\big((1 + \frac{1}{m})^m\big)^x$. (If $m$ is not a whole number, one more small argument is
   needed. We leave it out.) Shrinking works too, because $0.999 \cdot 1.001 = 0.999999$. One step is only a millionth away from $1 / 1.001$, and
   1,000 steps together are at most a thousandth away: $0.999999^{1000} \ge 1 - \frac{1000}{1{,}000{,}000}$, by Bernoulli's inequality. So
   $0.999^{1000}$ is almost $1 / e$. With more steps the distance goes to 0.
3. **For a small $x$, $e^x$ is almost $1 + x$.** Cutting growth into steps never makes it smaller, so $e^x \ge 1 + x$ (Bernoulli's inequality
   again). The same with $-x$ says $e^{-x} \ge 1 - x$. For $x < 1$ both sides are positive. Turn them over, and you have $e^x$ between two fences:

   $$1 + x \le e^x \le \frac{1}{1 - x}$$

   For $x = 0.01$ the fences are 1.0100 and 1.0101. This is what makes this logarithm *natural*: for a small change, **$\ln$ is the
   relative change itself**. $\ln 1.04 = 0.039$, about 4%. With base 2 you would get 0.057, and nobody sees the 4% in that.

<details><summary>Proof that the numbers settle (you only need Bernoulli's inequality)</summary>

Let $a_n = (1 + \frac{1}{n})^n$.

**They go up.** Divide one number by the one before it and sort the factors:

$$\frac{a_{n+1}}{a_n} = \Big(1 + \frac{1}{n}\Big) \cdot \left(\frac{1 + \frac{1}{n+1}}{1 + \frac{1}{n}}\right)^{n+1} = \frac{n+1}{n} \cdot \Big(1 - \frac{1}{(n+1)^2}\Big)^{n+1}$$

The large fraction is $\frac{n+2}{n+1} \cdot \frac{n}{n+1} = \frac{n^2 + 2n}{(n+1)^2} = \frac{(n+1)^2 - 1}{(n+1)^2}$. That is where the
$1 - \frac{1}{(n+1)^2}$ comes from. By Bernoulli's inequality the last power is at least
$1 - \frac{n+1}{(n+1)^2} = 1 - \frac{1}{n+1} = \frac{n}{n+1}$. So the product is at least $\frac{n+1}{n} \cdot \frac{n}{n+1} = 1$, which means
$a_{n+1} \ge a_n$.

**They stay below 4.** Turn $a_n$ over: $\frac{1}{a_n} = \big(\frac{n}{n+1}\big)^n = \big(1 - \frac{1}{n+1}\big)^n$. For an even $n = 2m$ this is the
square of $\big(1 - \frac{1}{2m+1}\big)^m$. By Bernoulli's inequality that is at least $1 - \frac{m}{2m+1}$, which is more than $\frac{1}{2}$. So
$\frac{1}{a_n}$ is more than $\frac{1}{4}$, and $a_n$ is less than 4. For an odd $n$, $a_n$ is not larger than $a_{n+1}$, which is less than 4.

</details>

**What follows from point 3:**

- **The rule of 70.** The doubling time is $\ln 2 / \ln(1 + r) \approx 0.693 / r$, or 69.3 divided by the percentage. For growth of a few
  percent, 70 is even a little closer.
- **Many small risks.** $(1 - p)^n \approx e^{-p n}$, because $\ln(1 - p) \approx -p$. After 700 picks, a share of $e^{-0.7} = 0.50$ of the
  bits is still 0. The chance that *something* happens is $1 - e^{-p n}$ ([At least one](../probability/README.md#at-least-one)).
- **Simple slopes.** At every point the slope of $e^x$ is its own value
  ([Slopes of sigmoid, tanh, exp and log](../derivatives/README.md#slopes-of-sigmoid-tanh-exp-and-log)). With another base, every gradient in
  a neural network would carry an extra factor. That is why ML code uses $e$ and $\ln$.

**Values worth knowing:** $\ln 2 = 0.69$, $\ln 10 = 2.30$, $\ln 100 = 4.61$, $e^{-1} = 0.37$, $e^{-2} = 0.14$, $e^{-3} = 0.05$. Together with
the [rules](#rules-of-logarithms) they are enough for most formulas. An untrained model that guesses among 44 characters has the loss
$\ln 44 = 3.78$. And backwards: a loss $L$ stands for the probability $e^{-L}$. So a loss of 19.4 for one character means
$4 \cdot 10^{-9}$: the model was almost sure of something else
([finetuning](https://github.com/aman1117/ml/blob/main/finetuning/README.md#loss-masking) meets exactly this case).

**Careful.** *"One plus x is the same as e to the x."* Only for a small $x$: at $x = 1$ they are 2 and 2.72. In $(1 - p)^n \approx e^{-pn}$
the single risk $p$ must be small, not $pn$. How large the error is:
[Small changes: linear approximation](../derivatives/README.md#small-changes-linear-approximation).

**Your turn.** How many random picks does it take until only about 10% of the 1,000 bits are still 0?

<details><summary>Answer</summary>

You want $e^{-x} = 0.1$. How much shrinking is that? $x = \ln 10 = 2.30$. Each pick shrinks by $\frac{1}{1000}$, so you need
$2.30 \cdot 1000 = 2300$ picks. Check: $0.999^{2300} = 0.100$.

</details>

**Where it is used.**
[probabilistic: the false alarms of a Bloom filter](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#3-bloom-filters) ·
[replication: a crash is found after 1.58 periods](https://github.com/aman1117/system-design/blob/main/replication/README.md#swim-probe-a-few-ask-others-suspect-gossip) ·
[estimation: why the p99 is 4.6 times the mean](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick) ·
[transformer: what the first loss should be](https://github.com/aman1117/ml/blob/main/transformer/README.md#14-practical-tips-and-debugging)

---

## Exponential decay and half-life

**The question.** A search box suggests popular searches. A search from last month should count less than one from today. Storing every
search with its time needs too much memory. Can *one number* per search text do the job?

**Small example.** Decide that a search loses half of its weight in 7 days. This time is the **half-life**. One text was searched 1,000 times
on day 0, 300 times on day 7 and 100 times on day 14. What is its score on day 14?

The long way remembers everything:

| Searches | Age on day 14 | Weight | Counts as |
|---|---|---|---|
| 1,000 | 14 days | 1/4 | 250 |
| 300 | 7 days | 1/2 | 150 |
| 100 | 0 days | 1 | 100 |
| | | **score** | **500** |

The short way remembers one number. Day 0: 1,000. Day 7: halve it and add 300, that is $500 + 300 = 800$. Day 14: halve it and add 100, that
is $400 + 100 = 500$. The same result, and nothing else was stored.

![A half-life curve, and the score made of three shrinking layers](images/decay.svg)

**What to look at:** on the left, every week takes away half of what is *left*. It never reaches zero. On the right, the three groups of
searches shrink by the same factor at the same time. So it is enough to know their total, the black line.

**In symbols.** What is left after the time $t$ can be written in two ways:

```math
w(t) = 2^{-t/H} = e^{-t/\tau} \qquad\text{with}\qquad H = \tau \cdot \ln 2 \approx 0.69\,\tau
```

$H$ is the half-life: after it, 50% is left. $\tau$ ("tau") is the **time constant**: after it, $1/e$ is left, 37%. Both describe the same
curve, because $2 = e^{\ln 2}$, and so $2^{-t/H} = e^{-t \cdot \ln 2 / H}$. For $H = 7$ days, $\tau$ is 10.1 days. The one-number update is

```math
s \leftarrow s \cdot 2^{-\Delta t / H} + c
```

"Shrink the old score $s$ for the time $\Delta t$ (say "delta t") since the last update, then add the new count $c$." On day 14 that was
$s = 800$, $\Delta t = 7$ days and $c = 100$. With an update every hour the factor is $2^{-1/168} = 0.9959$, because a week has 168 hours.

| Time | $H$ | $2H$ | $3H$ | $10H$ | $\tau$ | $2\tau$ | $3\tau$ | $5\tau$ |
|---|---|---|---|---|---|---|---|---|
| Left | 50% | 25% | 12.5% | 0.1% | 37% | 14% | 5% | 0.7% |

When is only 1% left? Ask how many halvings make 1/100: $\log_2 100 = 6.6$ half-lives. In the other unit it is $\ln 100 = 4.6$ time constants.

**Why it is true** that one number is enough. Look at any old search with the age $a$. Its weight is $2^{-a/H}$. A time $\Delta t$ later its age
is $a + \Delta t$, and its weight is

$$2^{-(a + \Delta t)/H} = 2^{-a/H} \cdot 2^{-\Delta t/H}$$

because adding exponents multiplies powers. The factor $2^{-\Delta t/H}$ does not contain the age $a$. It is the same for a search from
yesterday and for one from last year. So one multiplication of the *total* updates every single weight at once.

Could another curve do this? It would have to shrink all ages by one common factor. So each day multiplies every weight by the same number
$q$, and after $n$ days the weight is $q^n$. That is an exponential again. With weights such as 1, 1/2, 1/3, 1/4 you would have to keep the
whole list.

**The memory of a moving average.** Monitors and optimizers often use

$$\text{avg} \leftarrow \beta \cdot \text{avg} + (1 - \beta) \cdot x$$

with a number $\beta$ ("beta") a little below 1. A value from $k$ steps ago then has the weight $(1 - \beta) \cdot \beta^k$, and
$\beta^k = e^{-k/\tau}$ with $\tau = -1/\ln\beta \approx 1/(1 - \beta)$ steps (the [small-change rule](#the-number-e-and-the-natural-logarithm)
again). So $\beta = 0.9$ remembers about 10 steps, 0.99 about 100 and 0.999 about 1,000
([Moving and exponential averages](../statistics/README.md#moving-and-exponential-averages)). If the values come at irregular times, use
$\beta = e^{-\Delta t/\tau}$.

**It does not have to be time.** A signal that keeps 54% per step is down to $0.54^{80} \approx 4 \cdot 10^{-22}$ after 80 steps. A request that
needs 50 independent services, each up 99.9% of the time, finds all of them up only 95% of the time: $0.999^{50} = 0.95$. And with every
4.8 bits more per key, a Bloom filter gives only a tenth of the false alarms.

**Careful.** *"Half is gone after a week, so everything is gone after two."* That is a straight line. Exponential decay takes half of what is
*left*, so 25% remains. (A queue that is emptied at a fixed rate really does fall along a straight line. It is not exponential decay.)

**Your turn.** A fraud check keeps one counter per card: $c \leftarrow c \cdot e^{-\Delta t/\tau} + 1$ for every payment, with $\tau = 10$ minutes. The
counter is at 8. The next payment comes 20 minutes later. What is the new value? And what is the half-life?

<details><summary>Answer</summary>

$\Delta t / \tau = 2$, so the old value shrinks to $8 \cdot e^{-2} = 8 \cdot 0.135 = 1.08$. Plus the new payment: 2.08. The half-life is
$0.693 \cdot 10 = 6.9$ minutes.

</details>

**Where it is used.**
[typeahead interview: a decayed count with a half-life of 7 days](https://github.com/aman1117/system-design/blob/main/interviews/08-typeahead.md#62-ranking-and-freshness-a-slow-accurate-base-plus-a-fast-overlay) ·
[fraud interview: one number and a timestamp](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#61-the-online-feature-store-velocity-counters-over-sliding-windows) ·
[networking: how a load balancer forgets old latencies](https://github.com/aman1117/system-design/blob/main/networking/README.md#7-load-balancing-algorithms-and-the-slow-server-test) ·
[lstm: what is left of a signal after 80 steps](https://github.com/aman1117/ml/blob/main/lstm/README.md#1-the-problem-a-vanilla-rnn-forgets) ·
[training platform interview: old usage counts less and less](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#62-quotas-fair-share-and-preemption)

---

## Log scales and log-log plots

**The question.** A chart shows two latencies: 100 ns for the main memory and 150 ms for a packet to Europe and back. The bar for 150 ms is
15 cm long. How long is the bar for 100 ns on an ordinary axis?

**Small example.** 150 ms is 1,500,000 times 100 ns. So the short bar is 15 cm divided by 1,500,000, that is 0.0001 mm. Nobody can see that.

Now draw a different axis. Put 1, 10, 100 and 1,000 at *equal* distances, at 0, 1, 2 and 3 steps. The position of a number is then
its $\log_{10}$:

- 2 sits at $\log_{10} 2 = 0.30$, almost a third of the way from 1 to 10.
- 5 sits at 0.70.
- The middle between 1 and 10 is not 5.5. It is $10^{0.5} = \sqrt{10} \approx 3.2$. In general, the middle between $a$ and $b$ is $\sqrt{a b}$, their
  geometric mean, because half of $\log a + \log b$ is $\log \sqrt{a b}$.

From 1 to 2 is as far as from 500 to 1,000, because both are "times 2". On such a **log axis**, *equal distances mean equal factors*.

![Five latencies on an ordinary axis and on a log axis](images/log_axis.svg)

**What to look at:** above, three of the five points lie on top of each other at zero. Below, you can read all five. From the main memory
(100 ns) to the SSD (150 µs) it is a little more than three factors of ten.

**In symbols.** Two kinds of curves become straight lines on such axes:

```math
\begin{aligned}
y = c \cdot b^x \quad&\Rightarrow\quad \log y = \log c + x \cdot \log b && \text{only the y axis logarithmic: a straight line} \\
y = c \cdot x^k \quad&\Rightarrow\quad \log y = \log c + k \cdot \log x && \text{both axes logarithmic: a straight line with slope } k
\end{aligned}
```

"Exponential growth or decay is straight when only the y axis is logarithmic. A power law is straight on **log-log** axes, and **its slope is
the exponent**." To read the slope, count factors of ten:

```math
k = \frac{\log_{10}(y_2 / y_1)}{\log_{10}(x_2 / x_1)} = \frac{\text{factors of ten up}}{\text{factors of ten to the right}}
```

![The same three functions on three kinds of axes](images/three_axes.svg)

**What to look at:** the same three functions in all three charts. The thick lines are the straight ones. The exponential is straight only in
the middle. The square is straight only on the right, where it is twice as steep as $10 \cdot x$.

**Why it is true.** Take the logarithm of both sides of $y = c \cdot x^k$. The product becomes a sum: $\log y = \log c + \log(x^k)$. The power
becomes a factor: $\log y = \log c + k \cdot \log x$. A log axis shows $\log y$ and $\log x$, so call them $Y$ and $X$: $Y = \log c + k X$. That is
a [straight line](../functions/README.md#straight-lines) with the slope $k$. For $y = c \cdot b^x$ the same two steps give the first formula.

With numbers: $y = 3 x^2$ at $x = 1, 10, 100$ is $3, 300, 30{,}000$. The logarithms of $x$ are 0, 1, 2, and those of $y$ are 0.48, 2.48, 4.48. One
step to the right, always two steps up. It also works backwards: a straight line $Y = A + k X$ means $y = 10^A \cdot x^k$. So a straight line on
log-log axes *is* a power law.

**How to read a chart with log axes:**

| You see | It means | Example |
|---|---|---|
| straight, log-log, slope 1 | $y$ is proportional to $x$ | twice as many events take twice as long to replay |
| straight, log-log, slope $-1$ | ten times more $x$, a tenth of $y$ | with ten times more errors, an alert fires in a tenth of the time |
| straight, log-log, slope $-0.95$ | ten times more $x$, $10^{0.95} = 8.9$ times less $y$ | how often a token occurs against its rank |
| straight, only y logarithmic | every step multiplies by the same factor | a gradient against the distance |
| straight, only x logarithmic | ten times more $x$ always *adds* the same to $y$ | hits against the size of a cache, if popularity falls like 1/rank |
| the same curve, moved sideways | $x$ was multiplied by a constant | lost writes for different gaps between writes |
| flat first, then straight | a sum: $20 + d$ is about 20 first and about $d$ later | rows read when you skip $d$ rows and read 20 |

**Buckets of equal width on a log axis** have edges such as 1, 1.02, 1.0404, 1.0612, … Each edge is 2% above the one before. So every bucket is
equally precise in percent, for microseconds and for hours. That is why latency histograms use them
([Quantile sketches](../sketches/README.md#quantile-sketches)).

**Careful.** *"The two lines are close together, so the values are almost equal."* On a log axis, a third of the way to the next factor of ten
is already a factor of 2. Read the labels and count factors. A log axis also has no 0, so the *length* of a bar means nothing there. And do not
believe in a power law before you see a straight line over two or three factors of ten: over a short range almost every curve looks straight.

**Your turn.** On log-log axes, the yearly risk to lose data goes up in a straight line: $10^{-12}$ if a repair takes 1 hour, $10^{-10}$ if it
takes 10 hours. What is the slope? What is the risk at 100 hours?

<details><summary>Answer</summary>

Two factors of ten up for one factor of ten to the right: the slope is 2, so the risk grows like the *square* of the repair time. 100 hours are
one more factor of ten to the right, so two more up: $10^{-8}$.

</details>

**Where it is used.**
[estimation: nine factors of ten on one axis](https://github.com/aman1117/system-design/blob/main/estimation/README.md#2-latency-numbers-every-engineer-should-know) ·
[tokenizer: Zipf's law is a straight line](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#7-vocabulary-size-compression-vs-parameters-vs-rare-tokens) ·
[blob storage: durability against repair time](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[observability: ten times the errors, a tenth of the time](https://github.com/aman1117/system-design/blob/main/observability/README.md#12-alerting-on-slos-multiwindow-multi-burn-rate) ·
[rnn: a vanishing gradient is a falling line](https://github.com/aman1117/ml/blob/main/rnn/README.md#5-vanishing-and-exploding-gradients)

---

## Softmax, temperature and log-sum-exp

**The question.** A network looks at a picture and gives three classes the **scores** 2, 1 and 0 (another name is **logits**). We need
probabilities: positive numbers that add up to 1. First idea: divide every score by their sum. Try it with 2, 1, 0, and then with 2, 0, $-2$.
What goes wrong?

**Small example.** With 2, 1, 0 the third class gets the probability 0, as if it were impossible. With 2, 0, $-2$ the sum is 0, and you can't
divide at all. So first turn every score $z$ into $e^z$. That is positive for every $z$, and a higher score always gives a larger number. Then
divide by the sum.

| Class | Score $z$ | $e^z$ | Share |
|---|---|---|---|
| A | 2 | 7.39 | $7.39 / 11.11 = 0.665$ |
| B | 1 | 2.72 | $2.72 / 11.11 = 0.245$ |
| C | 0 | 1.00 | $1.00 / 11.11 = 0.090$ |
| sum | | 11.11 | 1 |

Each point of score is worth a factor of $e$: A gets 2.72 times the share of B, and B gets 2.72 times the share of C.

![Three scores, their exponentials and their shares](images/softmax.svg)

**What to look at:** the score 0 is no problem any more, because $e^0 = 1$ is positive. The last step only changes the scale: the bars in the
second and the third chart have the same shape.

**In symbols.** For the scores $z_1, \dots, z_n$:

```math
p_k = \mathrm{softmax}(z)_k = \frac{e^{z_k}}{\sum_{j=1}^{n} e^{z_j}}
```

"The share of class $k$ is $e$ to the power of its score, divided by the sum of $e$ to the power of every score." Here $z_1 = 2$, the sum is
11.11 and $p_1 = 0.665$.

**Why it is true** that this is a good choice, and that only differences count:

1. **Adding a constant changes nothing.** Add 3 to every score: 5, 4, 3. Every $e^{z+3} = e^z \cdot e^3$ becomes 20.1 times as large, and so does
   the sum. The factor cancels:

   $$\frac{e^{z_k + c}}{\sum_j e^{z_j + c}} = \frac{e^c \cdot e^{z_k}}{e^c \cdot \sum_j e^{z_j}} = \frac{e^{z_k}}{\sum_j e^{z_j}}$$

   So only the *differences* between scores matter. That is what we want, because a network has no natural zero for its scores.
2. **Only an exponential can do that.** If only differences count, then equal differences must always mean equal factors, also for half a point or a
   tenth of a point. Call the factor for one point $g$. Then two points are $g^2$, and half a point is $\sqrt{g}$, as in the lesson on
   [exponents](#exponents). So the number for the score $z$ is $g^z$ (times a constant that cancels). The base $g$ is a free choice. $e$ gives the
   simplest gradient, $p - y$, where $y$ is 1 for the correct class and 0 for the others
   ([Gradient of softmax with cross-entropy](../backprop/README.md#gradient-of-softmax-with-cross-entropy)). Another base is only another temperature
   (see below): $2^z = e^{z / 1.44}$.
3. **This is why code subtracts the maximum.** Take the scores 1002, 1001, 1000. $e^{1002}$ is larger than the largest `double`, which is about
   $e^{709.8}$. The computer gets infinity divided by infinity, and that is "not a number" (NaN). By point 1 you may subtract 1002 from every
   score first. The scores are then 0, $-1$, $-2$, the exponentials 1, 0.368, 0.135, and the shares again 0.665, 0.245, 0.090. This is not an
   approximation. The largest exponential is now exactly 1, so nothing can overflow, and the sum is never 0
   ([Overflow, underflow and safe formulas](../numerics/README.md#overflow-underflow-and-safe-formulas)).

**Temperature.** Divide the scores by a positive number $T$ before the softmax:

| $T$ | Scores divided by $T$ | $e$ to the power | Shares |
|---|---|---|---|
| 0.5 (cold) | 4, 2, 0 | 54.6, 7.39, 1 | **0.867**, 0.117, 0.016 |
| 1 | 2, 1, 0 | 7.39, 2.72, 1 | **0.665**, 0.245, 0.090 |
| 2 (hot) | 1, 0.5, 0 | 2.72, 1.65, 1 | **0.506**, 0.307, 0.186 |

$T = 0.5$ doubles all differences, so the best score wins more clearly. $T = 2$ halves them, so the shares move together. The order never changes,
and therefore the best class stays the best. That is how one temperature can make an overconfident model more honest without changing any of
its answers.

You can also start from the probabilities. Because $e^{z/T} = (e^z)^{1/T}$, **raise every share to the power $1/T$ and divide by the new sum**.
$T = 0.5$ squares the shares: 0.443, 0.060, 0.008. Their sum is 0.511, and the result is again 0.867, 0.117, 0.016.

![Three shares against the temperature](images/temperature.svg)

**What to look at:** on the left (cold) the best score gets everything: that is [argmax](../notation/README.md#max-min-and-argmax). (Two equal
best scores would get one half each.) On the right (hot) all three go to 1/3: a blind guess.

**Log-sum-exp.** The logarithm of the sum in the denominator has its own name:

```math
\mathrm{logsumexp}(z) = \ln \sum_j e^{z_j} = m + \ln \sum_j e^{z_j - m} \qquad\text{with } m = \max_j z_j
```

The second form takes the factor $e^m$ out of the sum, and the logarithm turns that product into $m + \dots$. For 2, 1, 0 it is $\ln 11.11 = 2.41$, a
little more than the largest score. It always lies between $m$ and $m + \ln n$, because the sum contains $e^m$ and has $n$ terms that are not larger
than $e^m$. So it is a *soft maximum*. You meet it in three places:

- **In the loss.** If A is correct, the loss is $-\ln p_A = \mathrm{logsumexp}(z) - z_A = 2.41 - 2 = 0.41$ (the logarithm of a ratio is a
  difference).
- **In safe code.** The form with $m$ can't overflow, for the same reason as above.
- **In pieces.** The scores 2 and 1 give $\ln 10.11 = 2.31$, the score 0 gives 0. Joined: $\ln(e^{2.31} + e^0) = 2.41$. So several workers can
  each take a part of a long list, and you combine their results.

**Two classes: the sigmoid and the log-odds.** For two scores $z$ and 0, the first share is

```math
p = \frac{e^z}{e^z + 1} = \frac{1}{1 + e^{-z}} = \sigma(z) \qquad\text{and backwards}\qquad z = \ln\frac{p}{1 - p}
```

The function $\sigma$ ("sigma") is the **sigmoid** ([S-curves and non-linearity](../functions/README.md#s-curves-and-non-linearity)). So a sigmoid is
a softmax with two classes, and $z$ is the *difference* of their scores. The way back is the **logit** or **log-odds**. The two shares $p$ and $1 - p$
are in the ratio $e^z$ to 1, so the **odds** $\frac{p}{1 - p}$ are $e^z$, and the logarithm gives $z$: $p = 0.9$ means odds of 9 to 1, and
$\ln 9 = 2.2$. Independent pieces of evidence multiply the odds ([Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts)), so in
log-odds they simply add up. Search ranking and explanations of fraud scores use this.

**What does the result ignore?** Two similar ideas are easy to mix up:

| | Add the same number to all | Multiply all by the same positive number |
|---|---|---|
| softmax | nothing changes | changes: that is a temperature |
| a ratio, such as $x / \mathrm{rms}(x)$ in RMSNorm, $m / \sqrt{v}$ in Adam, or clock error / time between writes | changes | nothing changes |

**Switch a choice off:** give it the score $-\infty$. $e^{-\infty} = 0$, so its share is exactly 0, and the others share the rest.

**Careful.** *"Softmax says 0.9, so the model is right 90% of the time."* Softmax only guarantees positive numbers that add up to 1. Whether 0.9
is honest is a different question ([Calibration](../metrics/README.md#calibration)).

**Your turn.** Two characters have the scores 2 and 0. What is the probability of the first one at $T = 1$, $T = 0.5$ and $T = 2$? And if both
scores were 100 higher?

<details><summary>Answer</summary>

$T = 1$: $7.39 / (7.39 + 1) = 0.88$. $T = 0.5$: the scores become 4 and 0, $54.6 / 55.6 = 0.98$. $T = 2$: they become 1 and 0,
$2.72 / 3.72 = 0.73$. With 102 and 100 the difference is still 2, so nothing changes.

</details>

**Where it is used.**
[mlp: from scores to probabilities to the loss](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) ·
[rnn: temperature when sampling text](https://github.com/aman1117/ml/blob/main/rnn/README.md#4-inference-sampling-text) ·
[attention: forbidden positions get minus infinity](https://github.com/aman1117/ml/blob/main/attention/README.md#6-masking) ·
[transformer: why the key bias never learns](https://github.com/aman1117/ml/blob/main/transformer/README.md#7-the-backward-pass-layer-by-layer) ·
[evals: one temperature makes a model more honest](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "4% a month is 48% a year." | $1.04^{12} = 1.60$. | Growth multiplies. Use a power. |
| "A negative exponent gives a negative number." | $2^{-3} = 1/8$. | It means "divide that often". |
| "`log` in my code has base 2." | `std::log(1024)` is 6.93. | In C++, Python and NumPy it is $\ln$. Divide by $\ln 2$, or call `log2`. |
| "The log of a sum is the sum of the logs." | $\log_2(8 + 8) = 4$, not 6. | Only products become sums. |
| "After two half-lives everything is gone." | 1/4 is left. | Every half-life takes half of what is left. |
| "Close lines on a log chart mean almost equal values." | A small gap can be a factor of 2. | Read the labels, count factors. |
| "Subtracting the maximum changes the softmax a little." | The factor cancels exactly. | Same shares, and no overflow. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule
use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A model has a loss of 2.08 nats per token. "Nats" means base $e$. To get bits, divide by $\ln 2 = 0.693$. So
the loss is … bits.

<details><summary>Answer</summary>

$2.08 / 0.693 = 3.0$ bits. The model is as unsure as somebody who guesses among $2^3 = 8$ equal choices.

</details>

**2.** *(Finish the last two steps.)* Two scores are 1 and 0. The exponentials are 2.72 and 1. Their sum is … and the shares are … and … .

<details><summary>Answer</summary>

The sum is 3.72. The shares are $2.72 / 3.72 = 0.73$ and $1 / 3.72 = 0.27$.

</details>

**3.** A disk is 40% full. The data grows by 5% a month. After how many months is it 80% full?

<details><summary>Answer</summary>

From 40% to 80% is a factor of 2, one doubling. Rule of 70: $70 / 5 = 14$ months. Exactly: $\ln 2 / \ln 1.05 = 14.2$ months. (Not
$40 / 5 = 8$: these are 5% *of the current amount*, not 5
[percentage points](../notation/README.md#percent-and-percentage-points).)

</details>

**4.** You need different codes for 500 million links, made of the 62 letters and digits. How many characters must a code have at least? And how
many bits would a binary number need?

<details><summary>Answer</summary>

How many times must you multiply by 62 to reach 500 million? $\ln(5 \cdot 10^8) / \ln 62 = 20.03 / 4.13 = 4.85$, rounded up to 5 characters
([ceiling](../functions/README.md#floor-ceiling-and-rounding)). Check: $62^5$ is 916 million. In bits: $\log_2(5 \cdot 10^8) = 28.9$, so 29.

</details>

**5.** A client waits 0.5 s before its first retry and doubles the wait every time, up to a cap of 30 s. How long do the first eight waits take
together?

<details><summary>Answer</summary>

0.5, 1, 2, 4, 8, 16, then 32 is cut to 30, and 30 again. Together 91.5 s. (The cap is a
[minimum of two numbers](../functions/README.md#minimum-maximum-and-clamping).)

</details>

**6.** On log-log axes, a straight line goes through the points $(10, 500)$ and $(1000, 50)$. How does $y$ depend on $x$, and what is $y$ at
$x = 100{,}000$?

<details><summary>Answer</summary>

One factor of ten down for two to the right: the slope is $-\frac{1}{2}$. So $y = c / \sqrt{x}$. From 1,000 to 100,000 are two more factors of ten
to the right, so one more down: $y = 5$.

</details>

**7.** Every layer of a network loses 3% of a signal. How much is left after 100 layers? Estimate it in your head.

<details><summary>Answer</summary>

$0.97^{100} \approx e^{-0.03 \cdot 100} = e^{-3} = 0.05$, so about 5%. Exactly it is 4.8%.

</details>

**8.** A model gives three tokens the probabilities 0.6, 0.3 and 0.1. You sample with $T = 0.5$. What are the new probabilities?

<details><summary>Answer</summary>

$1/T = 2$: square them, 0.36, 0.09, 0.01, and divide by the sum 0.46. The result is 0.78, 0.20, 0.02. You don't need the scores.

</details>

**9.** A monitor shows $\text{avg} \leftarrow 0.9 \cdot \text{avg} + 0.1 \cdot x$. The latency was 100 ms for a long time. Then it jumps to 200 ms and stays
there. What does the monitor show after 10 more values?

<details><summary>Answer</summary>

The old level still has the weight $0.9^{10} = 0.35$, the new level has the other 0.65. That is a
[weighted average](../functions/README.md#weighted-averages-and-interpolation): $0.35 \cdot 100 + 0.65 \cdot 200 = 165$ ms.

</details>

**10.** You want the forget gate $\sigma(b)$ of an LSTM to start at 0.99. Which bias $b$ do you need?

<details><summary>Answer</summary>

Go backwards with the log-odds: $b = \ln\frac{0.99}{0.01} = \ln 99 = 4.6$.

</details>

**11.** *(Explain it.)* A friend asks: "What is a logarithm, and why does everybody use it?" Answer in three sentences.

<details><summary>One possible answer</summary>

It answers the question how many times you must multiply, for example how many doublings lead from 1 to a million (about 20). It turns
multiplying into adding, so tiny probabilities, huge numbers and growth become easy to handle. And because it grows so slowly, everything that
costs "one step per halving" stays cheap even for billions of items.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Why does a B-tree need only four levels for a billion rows?</summary>

Every level multiplies the number of pages by the fan-out, for example 200. A billion rows fill 5 million leaf pages, and $200^3$ is 8 million. So
three steps down from the root are enough: $1 + \lceil \log_{200} 5{,}000{,}000 \rceil = 4$ pages. A thousand times more rows add only two
levels.

</details>

<details><summary>2. Traffic grows by 4% a month. When does it double, and how do you know?</summary>

After about 17.5 months, by the rule of 70. Exactly it is $\ln 2 / \ln 1.04 = 17.7$. The rule works because $\ln(1 + r) \approx r$ for small $r$, and
$\ln 2 = 0.693$. The growth per year is 60%, not 12 times 4%.

</details>

<details><summary>3. Each of five layers tries a call up to three times. What happens when the database at the bottom fails?</summary>

It gets $3^5 = 243$ calls for each user request, because the tries of every layer multiply. Retry in one layer only, back off with doubling waits, a
cap and jitter, and limit all retries with a budget.

</details>

<details><summary>4. Why does training code add log-probabilities instead of multiplying probabilities?</summary>

The product of thousands of probabilities is smaller than the smallest number a computer can store, so it becomes 0. The logarithm turns the product
into a sum of ordinary numbers. It also keeps the order: a larger probability has a larger logarithm. So the best model stays the best.

</details>

<details><summary>5. Why do we subtract the largest score before a softmax? Does it change the result?</summary>

$e^z$ overflows for scores above about 709 in double precision and above about 88 in single precision. Subtracting the same number from every score
divides the numerator and the denominator by the same factor, so mathematically nothing changes. After it, the largest exponential is 1.

</details>

<details><summary>6. What does temperature do when a language model samples text? Can it change the most likely token?</summary>

It divides the scores. Below 1 the differences grow and the likely tokens get even more probability. Above 1 the distribution becomes flatter. The
order of the scores stays the same, so the most likely token never changes.

</details>

<details><summary>7. "Recent events should count more." Why is exponential decay the usual choice?</summary>

All weights shrink by the same factor in the same time, so one number per key and a timestamp are enough: multiply the old value by
$2^{-\Delta t/H}$ and add the new event. With most other shapes you would have to store the events. The price is that there is no sharp window:
very old events never disappear completely.

</details>

<details><summary>8. A chart shows a straight line. What do you ask first?</summary>

Which axes are logarithmic. With ordinary axes it is linear growth. If only the y axis is logarithmic, it is exponential: every step multiplies by the
same factor. If both are logarithmic, it is a power law, and the slope is the exponent. If only the x axis is logarithmic, it is a logarithm: ten
times more x always adds the same.

</details>

## Resources

- [3Blue1Brown: Logarithm Fundamentals](https://www.3blue1brown.com/lessons/ldm-logarithms): a live lesson about the rules and what they mean.
- [3Blue1Brown: What's so special about Euler's number e?](https://www.3blue1brown.com/lessons/eulers-number): why the slope of $e^x$ is $e^x$, with pictures.
- [BetterExplained: Demystifying the Natural Logarithm](https://betterexplained.com/articles/demystifying-the-natural-logarithm-ln/): ln as the time that growth needs.
- [3Blue1Brown: Transformers, the section on softmax](https://www.3blue1brown.com/lessons/gpt/#softmax): softmax and temperature inside a language model.
- [AWS: Exponential Backoff and Jitter](https://aws.amazon.com/blogs/architecture/exponential-backoff-and-jitter/): why doubling the waits is not enough.
- Next in this repo: [Sequences and sums](../sequences_sums/README.md), and [Information](../information/README.md) for the logarithm of a probability.
