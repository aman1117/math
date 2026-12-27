# Numbers in a computer

A computer has only a fixed number of bits for each number. So almost every number is rounded, and every calculation rounds again. Usually nobody
notices. But sometimes a training run prints other numbers on another machine, a formula prints nonsense, or a loss becomes `nan`. This module shows
what happens in the bits, and how you can tell a harmless difference from a bug.

**After this module** you can explain how a `double` stores a number and why 0.1 + 0.2 is not 0.3, find the step in which a formula loses its digits,
write formulas that can't overflow, judge what int8 does to a weight, and solve an equation by search.

**Before you start:** you need powers of two, also with negative exponents ([Exponents](../exponents_logs/README.md#exponents)), binary numbers
([Binary, hexadecimal and other bases](../number_theory/README.md#binary-hexadecimal-and-other-bases)) and relative errors
([Rounding, significant digits and error](../units/README.md#rounding-significant-digits-and-error)). Quick test: if you see why $0.101_2 = 0.625$,
and why 220 instead of 200 is a relative error of 10%, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Floating-point numbers](#floating-point-numbers) | Why is 0.1 + 0.2 not 0.3, and why does JavaScript change large ids? |
| [Rounding errors that grow](#rounding-errors-that-grow) | Two programs print different numbers. When is that a bug? |
| [Overflow, underflow and safe formulas](#overflow-underflow-and-safe-formulas) | Where does `nan` come from, and how do I prevent it? |
| [Few bits: quantisation](#few-bits-quantisation) | What happens to a weight that gets only 8 bits? |
| [Solving equations by search](#solving-equations-by-search) | How do I solve an equation that algebra can't solve? |

| File | What it shows |
|---|---|
| `tiny_float_visual.cpp` | **Step by step in your terminal:** a number format with 6 bits, then the same rules in `double`, `float` and int8. Its seven steps follow the lessons. |
| `butterfly.cpp` | Trains a small network twice; one weight differs in the 16th digit. When do the two runs part, and is that a bug? |
| `lost_digits.cpp` | The same equations solved in three ways: one of them loses all its digits. Change the disks and the repair time. |
| `floats.hpp`, `exact.hpp`, `lost_digits.hpp`, `search.hpp`, `tiny_rnn.hpp` | The parts they use: formats of any size, exact fractions, the two solutions, halving and Newton, the small network. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module numerics`). |
| `numerics_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read the first lesson and then run `./run numerics/tiny_float_visual`. After the second lesson run `./run numerics/lost_digits`
and `./run numerics/butterfly`. Do the [mixed practice](#mixed-practice) on another day.

---

## Floating-point numbers

**The question.** Open the console of your browser and type `0.1 + 0.2`. It answers `0.30000000000000004`. Then type the id `9007199254740993`. It
answers `9007199254740992`: the last digit has changed. Is JavaScript broken? (C++ does exactly the same with a `double`. It only prints fewer digits,
unless you ask for all of them.)

**Small example.** Build a format that is small enough to write down completely. It has 6 bits: 1 for the sign, 3 for the **exponent**, 2 for the
**mantissa** (the digits after the point). A number is 1.mantissa in binary, times a power of two. The exponent code says which power: 011 means
$2^0 = 1$, the next code 100 means $2^1$, and so on. These are all numbers that are not negative:

| Exponent code | Times | 1.00 | 1.01 | 1.10 | 1.11 | Gap |
|---|---|---|---|---|---|---|
| 000 (special) | $2^{-2}$, but 0.00 to 0.11 | 0 | 0.0625 | 0.125 | 0.1875 | 0.0625 |
| 001 | $2^{-2}$ | 0.25 | 0.3125 | 0.375 | 0.4375 | 0.0625 |
| 010 | $2^{-1}$ | 0.5 | 0.625 | 0.75 | 0.875 | 0.125 |
| 011 | $2^0$ | 1 | 1.25 | 1.5 | 1.75 | 0.25 |
| 100 | $2^1$ | 2 | 2.5 | 3 | 3.5 | 0.5 |
| 101 | $2^2$ | 4 | 5 | 6 | 7 | 1 |
| 110 | $2^3$ | 8 | 10 | 12 | 14 | 2 |
| 111 (special) | | infinity | NaN | NaN | NaN | |

The columns are binary: $1.01_2 = 1 + \frac14$, $1.10_2 = 1 + \frac12$, $1.11_2 = 1 + \frac34$. The code 000 has no 1 in front, because otherwise 0
could not be written. (NaN means "not a number", see [the third lesson](#overflow-underflow-and-safe-formulas).)

Now store 1.1, 2.2 and 3.3. Each becomes the **nearest** number in the table: 1.1 → 1, 2.2 → 2 and 3.3 → 3.5. Add the first two: $1 + 2 = 3$. But 3.3
is stored as 3.5. So in this format 1.1 + 2.2 is not 3.3, although every single step was rounded correctly. (In `double` it isn't either: the sum
prints as 3.3000000000000003.)

![All numbers of the 6-bit format on a line, with 1.1, 2.2 and 3.3 moving to their neighbours](images/tiny_format.svg)

**What to look at:** between two powers of two the gaps are equal, and at every power of two they double. Large numbers are rough, small ones are
fine. (The grey lines are the special row. Its gap is the same as in the next row, so at 0.25 nothing doubles.)

**In symbols.** A format with $E$ exponent bits and $m$ mantissa bits stores the sign bit $s$, the exponent code $c$ and the mantissa $f$:

```math
x = (-1)^{s} \cdot 1.f \cdot 2^{\,c - b} \qquad\qquad b = 2^{E - 1} - 1
```

"Minus one to the power $s$, times one point $f$, times two to the power of $c$ minus $b$." The number $b$ is the **bias**: it makes room for negative
powers. Here $E = 3$ and $b = 3$. The number 3.5 is $1.11_2 \cdot 2^1$: $s = 0$, $c = 4$ (100) and $f = 11$. (In the special row it is
$0.f \cdot 2^{1 - b}$.)

Between $2^k$ and $2^{k+1}$ two neighbours are $2^{k - m}$ apart. The gap just above 1 is $\varepsilon = 2^{-m}$ ("epsilon"), the **machine epsilon**.
(Some books use this name for half of it. In C++, `std::numeric_limits<double>::epsilon()` is the gap.) Rounding to the nearest number moves $x$ by at
most half a gap. Measured against $x$:

```math
\frac{\lvert \text{stored} - x \rvert}{\lvert x \rvert} \le \frac{\varepsilon}{2} = 2^{-m-1}
```

"The relative error of one rounding is at most half of epsilon." This holds in the normal rows of the table, here from 0.25 to 14. In the special row
next to 0 the gaps don't shrink any more, so small numbers lose digits: 0.1 becomes 0.125, and that is 25% off. (The numbers in this row, except 0,
are called **subnormal**.) These are the formats of real machines:

| Format | Exponent, mantissa bits | Largest number | Gap above 1 | Decimal digits |
|---|---|---|---|---|
| 6 bits (above) | 3, 2 | 14 | 0.25 | 0.9 |
| fp16 (half precision) | 5, 10 | 65,504 | 0.00098 | 3.3 |
| bf16 | 8, 7 | $3.4 \cdot 10^{38}$ | 0.0078 | 2.4 |
| `float`, fp32 | 8, 23 | $3.4 \cdot 10^{38}$ | $1.2 \cdot 10^{-7}$ | 7.2 |
| `double`, fp64 | 11, 52 | $1.8 \cdot 10^{308}$ | $2.2 \cdot 10^{-16}$ | 16 |

The standard IEEE 754 fixes fp16, `float` and `double`. bf16 ("brain float", from Google) is a `float` that has lost its last 16 bits. The last column
is $(m + 1) \cdot \log_{10} 2$: the number of decimal digits that can tell as many values apart as $m + 1$ binary digits.

**Why it is true.**

*The size of the error.* Between $2^k$ and $2^{k+1}$ the last mantissa bit is worth $2^{k-m}$, so the numbers there are the multiples of $2^{k-m}$.
The nearest multiple is at most half a step away: the error is at most $2^{k-m-1}$. And $x$ is at least $2^k$. Divide, and the $2^k$ cancels:
$2^{-m-1}$. Check it with 2.2: the error is 0.2, and $0.2 / 2.2 = 0.09$. That is 9%, less than the limit of 12.5%. (In the special row the second step
fails: there $x$ can be smaller than $2^k$.)

*Why 0.1 can't be exact.* A stored number is a whole number times a power of two, so it is a fraction with a power of two at the bottom. Suppose
$\frac{1}{10} = \frac{n}{2^j}$. Multiply both sides by $10 \cdot 2^j$: $2^j = 10n$. So 5 would divide a power of two. But a power of two has only the
factor 2. So 0.1 is rounded in *every* binary format, however many bits it has. In binary it never ends: 0.000110011001100..., just as $\frac13$ never
ends in decimal. But $0.5 = \frac12$ and $0.375 = \frac38$ are exact. (This costs memory, too. A time-series database can store only the bits that
changed since the last point. That is about 6 bits for whole numbers that change slowly, but 56 bits for values like 40.3 and 40.4. Their digits never
end, so they differ down to the last bits.)

*And 0.1 + 0.2?* A `double` stores 0.1 a little too large, 0.2 also a little too large, and 0.3 a little too small. The sum of the two stored numbers
lies exactly in the middle between two doubles. The rule for such a tie is "round half to even": take the neighbour whose last bit is 0. That is
0.30000000000000004, and it is not the number that 0.3 was rounded to.

![The doubles next to 0.3, the true 0.3 and the exact sum of the stored 0.1 and 0.2](images/point_three.svg)

**What to look at:** the green diamond (the true 0.3) goes left, the orange one (the exact sum) goes right. Both roundings are correct. The two stored
numbers are neighbours.

*Whole numbers.* A `double` has 53 binary digits (52 stored ones and the 1 in front). So every whole number up to
$2^{53} = 9{,}007{,}199{,}254{,}740{,}992$ is exact. After that the gap is 2: $2^{53} + 1$ is a tie and becomes $2^{53}$. That is what happened to the
id. Ids with 64 bits therefore go to JavaScript as text. For the same reason a `float` counts exactly only to $2^{24} = 16{,}777{,}216$. And a hash
with 64 bits, divided by $2^{64}$, can be rounded up to exactly 1. Feature flags need a number *below* 1, so they use only 53 bits of the hash.

**Careful.** *"Never compare floating-point numbers with `==`."* Two different formulas usually differ in the last digits, so ask whether they are
*close*: $\lvert a - b \rvert \le 10^{-9} \cdot \max(\lvert a \rvert, \lvert b \rvert)$. A fixed limit like $10^{-9}$ alone only fits numbers near 1:
near $10^{10}$ two neighbouring doubles are already $2 \cdot 10^{-6}$ apart. (Near 0 you need a small fixed limit too.) Read test results in the same
way: two values that agree to 15 digits count as equal, and $5 \cdot 10^{-15}$ next to numbers near 1 means 0. It is only rounding dust. But the
*same* calculation, done twice by the same program, should give the same bits. There `==` is the right test.

**Your turn.** (a) What do 5.4 and 0.1 become in the 6-bit format? (b) bf16 has 7 mantissa bits. What is $256 + 0.5$ in bf16? (c) Which of these are
exact in a `double`: 0.75, 0.6, $2^{60}$, $2^{60} + 1$?

<details><summary>Answer</summary>

(a) 5.4 is nearest to 5. 0.1 lies between 0.0625 and 0.125 and is nearer to 0.125. (b) Near $256 = 2^8$ the gap is $2^{8-7} = 2$. So 256.5 is nearer
to 256: the 0.5 disappears. (c) $0.75 = \frac34$ and $2^{60}$ are exact. $0.6 = \frac35$ is not, and $2^{60} + 1$ needs 61 binary digits.

</details>

**Where it is used.**
[unique ids: why ids go to JavaScript as text](https://github.com/aman1117/system-design/blob/main/interviews/04-unique-id-generator.md#1-clarify-the-problem) ·
[distributed: the number formats of model training](https://github.com/aman1117/ml/blob/main/distributed/README.md#2-number-formats) ·
[observability: close numbers share their first bits, so only the rest is stored](https://github.com/aman1117/system-design/blob/main/observability/README.md#7-storing-time-series-gorilla-compression) ·
[feature flags: why a bucket uses 53 bits](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy) ·
[cnn: a gradient check in double precision](https://github.com/aman1117/ml/blob/main/cnn/README.md#checking-it)

---

## Rounding errors that grow

**The question.** Two true stories from the two repos:

1. Train the character network of the `ml` repo twice. In the second run one starting weight is 0.0000000000000002 larger. At step 1,000 the first run
   has a loss of 43.0 (added up over 25 characters), the second 42.7.
2. A file is stored as 14 pieces on 14 disks, and any 4 of them may be lost ([Reed-Solomon](../coding/README.md#reed-solomon-any-k-of-n) 10 + 4).
   Every year 2% of the disks die, and a repair takes 6 hours. For how long is the file safe? One program says $4.0 \cdot 10^{20}$ hours on average.
   Another program solves the same equations and says $1.2 \cdot 10^{21}$ hours, three times as long.

One of these differences is a bug. Which one?

**Small example.** A small rounding error can become large in two ways. Take the 6-bit format again.

- *Adding.* $8 + 1 = 9$ lies in the middle between 8 and 10, and the tie goes to 8 (last bit 0). So $(8 + 1) + 1 = 8$: both ones disappear. But
  $8 + (1 + 1) = 10$ is right. The order of an addition matters.
- *Subtracting.* $1.1 - 1$ should be 0.1. But 1.1 was stored as 1, so the result is 0. The stored 1.1 was 9% wrong, the difference is 100% wrong. The
  subtraction itself made no error. It removed the digits that were right and left the ones that were wrong. This is called **cancellation**.

**In symbols.** Every single operation gives the exact result, rounded once:

```math
\mathrm{computed}(a + b) = (a + b)(1 + \delta) \qquad\qquad \lvert \delta \rvert \le u = \frac{\varepsilon}{2}
```

"The computed sum is the true sum times one plus a tiny $\delta$ (delta)." In a `double`, $u = 1.1 \cdot 10^{-16}$. The same holds for $-$, $\times$,
$\div$ and the square root: IEEE 754 demands it, as long as the result is not too large or too small for the format. And what happens to the errors
that $a$ and $b$ already have?

| Calculation | What it does to the relative errors |
|---|---|
| $a \cdot b$, $a / b$ | adds them |
| $a + b$, both positive | keeps at most the larger of the two |
| $a - b$ | multiplies them by up to $\frac{\lvert a \rvert + \lvert b \rvert}{\lvert a - b \rvert}$ |
| $n$ positive numbers, added one after the other | gives at most about $n \cdot u$ |
| a step that stretches differences by the factor $g$, repeated $n$ times | multiplies them by $g^n$ |

**Why it is true.**

1. *Products.* $(1 + \delta_1)(1 + \delta_2) = 1 + \delta_1 + \delta_2 + \delta_1 \delta_2$, and the last part is far too small to count. Division
   works the same way, because $\frac{1}{1 + \delta} \approx 1 - \delta$.
2. *Sums of positive numbers.* If $a$ is wrong by the share $\delta_1$ and $b$ by $\delta_2$, the sum is wrong by $a \delta_1 + b \delta_2$. As a
   share of $a + b$ that is $\frac{a \delta_1 + b \delta_2}{a + b}$: a weighted average of $\delta_1$ and $\delta_2$, and an average is never larger
   than the larger of the two. So a calculation that only adds, multiplies and divides *positive* numbers is safe. Each operation brings its own $u$,
   and at worst the errors of its two parts add up. If every intermediate result is used once, $n$ operations give at most about $n \cdot u$: for 100
   operations $10^{-14}$. (Squaring again and again is different. It uses the same number twice in each step, so the error doubles each time.)
3. *Differences.* Take two positive numbers $a$ and $b$, each wrong by at most the share $u$. The errors $a \delta_1$ and $b \delta_2$ can point in
   opposite directions. Then they add up to $(a + b)u$, and you divide by the small $a - b$. For $a = 1.0001$ and $b = 1$ the factor is
   $2.0001 / 0.0001 \approx 20{,}000$: four digits are gone. (Such a factor is called the
   **condition number** of a calculation. A [gradient check](../backprop/README.md#checking-a-gradient) subtracts two almost equal losses, so it needs
   `double`.)
4. *Long sums.* Each of the $n - 1$ additions makes a new error of at most $u$ times the running total, and the running total is at most the final
   one. Together: at most $(n - 1) \cdot u$ of the total. (We dropped the products of errors. They are tiny only while $n \cdot u$ is small. But there
   is [a sharper proof](https://hal.science/hal-00840926v1): the limit holds for every $n$.) For ten million additions of 0.1 in `float` the limit is
   $10^7 \cdot 6 \cdot 10^{-8} = 0.6$, that is 60%. In reality the program prints 1,087,937 instead of 1,000,000: 9% too much.

![Relative error of adding 0.1 many times in float, in three ways](images/adding.svg)

**What to look at:** adding one after the other (red) gets worse the more numbers you add. The green method adds in pairs, then pairs of pairs. Each
number then takes part in only about $\log_2 n$ additions, 24 for ten million. (`sum` in `common/nd.hpp` does this with blocks of up to 128 numbers.)
The blue method keeps the lost digits in a second number (compensated summation). (An error below $10^{-9}$ is drawn at $10^{-9}$.)

**The disks: a bug.** The equations for the average time until the data is lost have one line for every number of missing pieces
([Durability: failure against repair](../reliability/README.md#durability-failure-against-repair)). Let $a$ be the rate at which the next disk dies,
and $b$ the rate of the repairs. The next event comes after $1 / (a + b)$ hours on average. With probability $a / (a + b)$ it is a death, otherwise a
finished repair. Call the average time that is left $T$, and multiply everything by $a + b$:

$$(a + b) \cdot T = 1 + a \cdot T_{\text{worse}} + b \cdot T_{\text{better}}$$

(One more piece is missing in $T_{\text{worse}}$, one less in $T_{\text{better}}$. In the last line $T_{\text{worse}} = 0$: the data is lost.)
Elimination, as in school, goes through these lines from the top. The line before has already given $T_{\text{better}} = c \cdot T + d$ with two
numbers $c$ and $d$. Put this in and bring $b \cdot c \cdot T$ to the left side. To get $T$, you must now divide by

$$(a + b) - b \cdot c$$

What then stands in front of $T_{\text{worse}}$ is the $c$ for the next line: $a$ divided by this number. Without rounding, $c$ is always 1. In the
first line nothing is missing, so there is nothing to repair: $b = 0$, the formula gives $a$, and $c = a / a = 1$. With $c = 1$ the next line gives
$(a + b) - b = a$, so again $c = 1$, and so on ([Induction](../logic_proof/README.md#induction)).

But a computer rounds. Repairs are 5,000 to 29,000 times faster than deaths. (With one piece missing, 13 disks can die, each $2.3 \cdot 10^{-6}$ times
per hour, and one repair runs: $a = 0.00003$ and $b = 1/6$.) So $a + b$ and $b \cdot c$ agree in their first 4 digits, and those cancel. If $c$ is
wrong by $\delta$, then $b \cdot c$ is wrong by $b \delta$. Measured against the small result $a$, that is $\frac{b}{a} \delta$. (The rounding of
$a + b$ is magnified in the same way. That is how the first error comes in.) So each line multiplies the error by about $b / a$ and gives it to the
next line:

| Pieces missing | $b / a$ | Error of the elimination | Error with only $+$, $\times$, $\div$ |
|---|---|---|---|
| 1 | 5,563 | $3 \cdot 10^{-13}$ | less than $10^{-15}$ |
| 2 | 12,053 | $3 \cdot 10^{-9}$ | less than $10^{-15}$ |
| 3 | 19,723 | $7 \cdot 10^{-5}$ | less than $10^{-15}$ |
| 4 | 28,927 | 66% | less than $10^{-15}$ |

In the last line $c$ has become 0.99993, and the program calculates

$$0.6666897133 - 0.6666218568 = 0.0000678565$$

The right result is 0.0000230467. The program divides by a number that is almost three times too large, so its time is almost three times too short:
66% are missing. You can see that in advance. All four factors together, times $u$, are 4.2: more than 1, so not a single digit is safe. (Another
order of the same steps gives other nonsense: 71% or 85% are missing. Which one depends on the compiler and the processor: some calculate
$x \cdot y + z$ with one rounding, others with two. And for a repair in 3 hours the time is even negative.)

**A quick test for any formula:** change an input in its 10th digit. If the result changes in its first digits, don't trust it. With 2.000000001%
instead of 2% dead disks per year, the right result changes in its 10th digit, too. The result of the elimination changes in its *first* digit: 37%
are missing instead of 66% (`./run numerics/lost_digits --afr 0.02000000001`).

The best cure is algebra, not more digits. We *know* that $c = 1$, so the program must not calculate it. It only needs the $d$ of every line, and that
is $(1 + b \cdot d_{\text{before}}) / a$. Here you only add, multiply and divide positive numbers
([the ladder](../reliability/README.md#durability-failure-against-repair)), so by point 2 the error is tiny. The sum of all $d$ is the answer:
$1.185822 \cdot 10^{21}$ hours. The second program was right. A method that keeps its rounding errors small like this is called **numerically
stable**.

![Error of both solutions, line by line and for different repair times](images/lost_digits.svg)

**What to look at:** on the left every line of the equations multiplies the red error by its factor. (An error of 0 is drawn at $10^{-16}$, the size
of one rounding.) On the right the elimination is worst for fast repairs, exactly for the systems that you want to build.

**How do we know the true value?** Every `double` is a whole number times a power of two, so it is an exact fraction. With whole numbers of any length
(`exact.hpp`) you can calculate with fractions and never round. That is slow: here the program ends with a fraction of two numbers with about 800
digits each, because it never shortens them. But it is the perfect judge for a formula in `double`.

**The training: not a bug.** Training is a loop: the new weights are calculated from the old ones. Some loops stretch small differences in every step,
and then a difference grows like $g^n$. The smallest example is $x \to 4x(1 - x)$. It keeps every $x$ between 0 and 1. Write $x = \sin^2 \theta$ with
an angle $\theta$ ("theta"). Then $1 - x = \cos^2 \theta$, and with $2 \sin \theta \cos \theta = \sin 2\theta$
([Angles, circles, sine and cosine](../geometry/README.md#angles-circles-sine-and-cosine)):

$$4x(1 - x) = 4 \sin^2 \theta \cos^2 \theta = (2 \sin \theta \cos \theta)^2 = \sin^2 (2 \theta)$$

So each step doubles the angle, and with it every *difference* between two angles. A difference of $10^{-16}$ needs about 53 doublings to become 1,
because $2^{53} \approx 9 \cdot 10^{15}$. The numbers themselves never leave the range from 0 to 1. So after some 50 steps the difference is as large
as the numbers, and the two sequences have nothing in common. Such a loop is called **chaotic**: a tiny difference at the start decides everything
later. For a real network nobody can write such a formula, but we can measure:

![Loss of two training runs, and the largest difference between their weights](images/butterfly.svg)

**What to look at:** on the left you see one line and then, from about step 800, two. On the right the largest difference between two weights grows
from $10^{-15}$ after the first step to 0.1, and then only slowly. At the end the two runs differ by 0.3. They are still relatives: runs from other
random weights differ by 3.5 or more.

`./run numerics/butterfly` prints these numbers for a small copy of the network. (On another machine they will be different. That is the point.) Two
controls show that nothing is wrong. The same start gives the same losses to the last bit. And both runs learn equally well: 0.260 and 0.259 per
character at the end, in the range of six runs from other random weights (0.20 to 0.36).

Not every small difference grows. In the original network of the `ml` repo we changed eleven weights, one at a time. Nine changes moved the loss at
step 1,000 by 0.1 to 2.8. One moved it by less than 0.001, and one changed not a single bit: its difference was rounded away every time. And in the
small copy with 8 memory cells instead of 32 (`--hidden 8`) nothing grows: the two runs stay closer than $10^{-11}$ for all 2,000 steps.

**So when is a different number a bug?**

| What you see | Bug? |
|---|---|
| The same program with the same seed on the same machine prints different numbers. | **Yes, until you know the reason:** uninitialised memory, a race between threads, an order that depends on time. (Some GPU functions are like that. PyTorch [explains it](https://docs.pytorch.org/docs/stable/notes/randomness.html) and has a switch that forbids them.) |
| Two versions already differ in the *first* step (in the loss, or in the weights after it) by more than about $10^{-10}$ of the value (in `double`). | **Yes.** Even a million roundings explain only about $10^6 \cdot u \approx 10^{-10}$, if no digits cancel. |
| After many steps the numbers differ, but the first step agrees, and the averages over several seeds agree. | **No.** Training stretched a difference in the last digit. [Another compiler or CPU](https://github.com/aman1117/ml/blob/main/evals/README.md#suggested-order) is enough for that. |
| One version is clearly worse *on average* over several seeds. | **Yes** (or a worse method). Chaos moves single runs up and down. In the average most of that cancels. |
| A formula gives a clearly different value with exact fractions. | **Yes**, in the method. It loses digits: rearrange it. |

So when you port a training program, compare the first step digit by digit: the loss *and* the weights after it. (The loss of step 1 is calculated
before the weights change. So it can't show a wrong gradient.) After that, compare only averages over several seeds. A test that compares step 1,000
digit by digit fails for correct programs.

**Careful.** *"Rounding errors go up and down, so they cancel."* Random errors do cancel in part: $n$ of them grow like $\sqrt{n}$
([Adding random quantities](../expectation/README.md#adding-random-quantities)). Errors with the same direction don't. Cutting digits off
(**truncation**) always goes in the same direction. A clock that shows whole milliseconds is up to 1 ms behind, so a limit for the difference of two
clocks needs [1 ms more](https://github.com/aman1117/system-design/blob/main/replication/README.md#hybrid-logical-clocks).

In 1991 a Patriot missile battery counted tenths of a second and multiplied by 0.1, cut off to 24 bits and therefore 0.000000095 too small. After 100
hours its clock was 0.34 s wrong, and it looked for an incoming missile more than half a kilometre from its real place. The missile killed 28 soldiers
([the calculation](https://www-users.cse.umn.edu/~arnold/disasters/patriot.html), with the official report).

**Your turn.** (a) A program counts requests in a `float` and adds 1 for each. Where does the count stop, and what is the fix? (b) You port a training
program. At step 1 both versions print the loss 83.30793 (they agree to 14 digits), at step 1,000 they print 10.33 and 10.73. What do you do next?

<details><summary>Answer</summary>

(a) At $2^{24} = 16{,}777{,}216$. There the gap to the next `float` is 2, so adding 1 is a tie that goes back to the even number. Use an integer, or a
`double` up to $2^{53}$. (b) The same loss at step 1 shows only that both networks calculate the same: it comes before the first change of the
weights. So compare the weights after step 1, or the loss of step 2. There a wrong gradient would show. If they agree too, the difference at step
1,000 is chaos. Then run both versions with several seeds, compare the average losses, and check that each version gives the same numbers twice.

</details>

**Where it is used.**
[blob storage: how long 10 + 4 pieces survive](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[rnn: the loss curve of the network from the question](https://github.com/aman1117/ml/blob/main/rnn/README.md#watching-it-learn) ·
[reliability: two rate limiters compared with exact fractions](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms) ·
[estimation: a stable recursion instead of factorials](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins) ·
[payments: rounded amounts go to a rounding account](https://github.com/aman1117/system-design/blob/main/interviews/17-payment-system.md#14-follow-up-questions)

---

## Overflow, underflow and safe formulas

**The question.** A classifier gives three classes the scores 1000, 1001 and 1002. The probabilities should be 0.090, 0.245 and 0.665
([softmax](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp)). The program prints `nan nan nan`. With the scores 0, 1 and 2 it works.
What is the difference? Make a guess.

**Small example.** The largest number of the 6-bit format is 14, the smallest above 0 is 0.0625.

- **Overflow:** $10 + 6 = 16$ is too large. The result is **infinity** (`inf`).
- **Underflow:** $0.25 \cdot 0.25 = 0.0625$ still exists. But $0.25 \cdot 0.25 \cdot 0.25 = 0.015625$ is nearer to 0, so it becomes 0. A product of
  three probabilities of 25% looks impossible.
- **Not a number:** infinity divided by infinity, or 0 divided by 0, has no sensible answer. The result is **NaN** ("not a number", printed as `nan`).

Infinity and NaN need bit patterns of their own. That is why the largest exponent code (111) is reserved for them. Otherwise the format would go up to
28.

A `double` can hold numbers from about $5 \cdot 10^{-324}$ to $1.8 \cdot 10^{308}$. But $e^x$ is too large for every $x$ above 709.8. That is the
answer to the question: $e^{1000}$ is `inf`, the sum of three of them is `inf`, and `inf / inf` is `nan`.

![The range of fp16, bf16, float and double on a logarithmic scale](images/ranges.svg)

**What to look at:** fp16 has a tiny range. A gradient of 0.00000001 becomes 0, and 70,000 becomes infinity. bf16 has the same exponent bits as
`float` and therefore almost the same range. It only has fewer digits. That is why training in fp16 multiplies the loss, and with it all gradients, by
a large number, and divides again before the weights change (**loss scaling**). bf16 doesn't need this.

**In symbols.** Three rewritten formulas. $z_k$ is the score of class $k$, and $M$ is the largest score. $p_i$ are probabilities, and $\eta$ ("eta")
is a small number that you choose:

```math
\mathrm{softmax}(z)_k = \frac{e^{z_k - M}}{\sum_j e^{z_j - M}} \qquad\qquad \ln \prod_{i=1}^{n} p_i = \sum_{i=1}^{n} \ln p_i \qquad\qquad \frac{x}{\lvert x \rvert + \eta}
```

"Subtract the largest score from all scores first." "The logarithm of a product is the sum of the logarithms: add logarithms instead of multiplying
probabilities." "Add a small number before you divide." In the example $M = 1002$. The scores become $-2$, $-1$ and 0, their exponentials 0.135, 0.368
and 1, the sum 1.503, and the shares 0.090, 0.245 and 0.665.

**Why it is true.**

*Softmax stays the same.* $e^{z - M} = e^z / e^M$. So the top and the sum at the bottom are both divided by $e^M$, and it cancels.

*Softmax is now safe.* After subtracting, every score is 0 or negative, so every exponential is at most 1: no overflow. The largest score gives
$e^0 = 1$, so the sum is at least 1: no division by 0. A very low score may get the share 0. Its true share is less than $10^{-300}$, so nothing is
lost. (Attention uses this on purpose: a forbidden position gets the score $-10^9$, and $e^{-10^9}$ is stored as exactly 0.)

*Logarithms avoid the small numbers.* $\ln(a \cdot b) = \ln a + \ln b$ ([Rules of logarithms](../exponents_logs/README.md#rules-of-logarithms)). A
text of 400 tokens with a probability of 5% each has the probability $0.05^{400} \approx 10^{-520}$. A `double` stores 0. Its logarithm is
$400 \cdot \ln 0.05 = -1198.3$, an ordinary number. And because the logarithm always grows with its input, the text with the larger logarithm is the
more probable one. The same works for numbers that are too large. The number of ways to choose 300 of 3,000 things has 422 digits, but its logarithm
is 971.5.

*Why 0/0 must be NaN.* If $x$ goes to 0, then $x / x$ goes to 1, $5x / x$ to 5 and $x^2 / x$ to 0. So "0 divided by 0" can be anything, and no number
would be right. The same is true for `inf - inf`, `0 * inf` and `inf / inf`. But if a positive $x$ goes to 0, then $1 / x$ and $\ln x$ can go only one
way. So $1 / 0$ is `inf`, and $\ln 0$ is `-inf`.

**NaN spreads, and it hides from tests.** Every sum, difference, product or quotient with a NaN is NaN again. That is good: after one bad number, the
average of a million losses is NaN too, and you notice. But the comparisons $<$, $>$ and `==` are false when a NaN takes part, even `x == x`. So
`if (loss > 100) stop();` never stops. Test with `std::isnan(x)`.

**Five more safe forms:**

| Instead of | Write | Because |
|---|---|---|
| $\ln \sum_j e^{z_j}$ | $M + \ln \sum_j e^{z_j - M}$ | $e^{z_j}$ overflows |
| $-\ln(\text{share of class } k)$, the loss | $\ln \sum_j e^{z_j} - z_k$, with the row above | a tiny share is stored as 0, and $\ln 0$ is `-inf` |
| $\ln(1 + x)$ and $e^x - 1$ for tiny $x$ | `std::log1p(x)`, `std::expm1(x)` | $1 + 10^{-17}$ is stored as 1: cancellation |
| $1 - (1 - p)^n$ for tiny $p$ | `-std::expm1(n * std::log1p(-p))` | $1 - p$ rounds $p$ away |
| $x / \sqrt{\text{mean of } x^2}$, $\ln(\text{count} / \text{total})$ | add a small $\eta$ first | a row of zeros gives 0/0, an empty bin $\ln 0$ |

The last row is the $\epsilon$ in layer norms and in many losses. It has nothing to do with the machine epsilon. It must be small compared with normal
values, but not so small that it disappears: in fp16 the number $10^{-8}$ is 0 and protects nothing.

**Too large on the way.** A formula can overflow although its result is small. The chance to wait for one of 1,000 servers contains $1000!$, a number
with 2,568 digits, but in a `double` even $171!$ is infinity. So programs calculate it by adding
[one server at a time](../queueing/README.md#many-servers-and-pooling): then all numbers on the way lie between 0 and 1.

**Careful.** *"The loss is NaN, so the bug is in the loss."* Often not. NaN spreads through the whole network, and the loss is only the place where
you see it. Look for the *first* bad number: check each layer, and each step before. Usual sources: a learning rate that is too high (the weights grow
until something overflows), a softmax without subtracting the maximum, $\ln 0$, and an attention row in which every position is forbidden (masked).

**Your turn.** A language model gives 400 tokens a probability of 5% each. (a) What does a `double` say about the probability of the whole text? (b)
Another text of 400 tokens has the sum of logarithms $-1150$. Which text is more probable, and by what factor?

<details><summary>Answer</summary>

(a) $0.05^{400} \approx 10^{-520}$ is smaller than the smallest `double`: it prints 0. (b) The first text has $400 \cdot \ln 0.05 = -1198.3$. The
second is larger, so it is more probable, by a factor of $e^{1198.3 - 1150} = e^{48.3} \approx 10^{21}$. The program subtracts the logarithms and
never needs the tiny numbers.

</details>

**Where it is used.**
[distributed: why fp16 needs loss scaling](https://github.com/aman1117/ml/blob/main/distributed/README.md#why-fp16-gradients-underflow) ·
[attention: a row in which everything is masked](https://github.com/aman1117/ml/blob/main/attention/README.md#12-practical-tips-and-debugging) ·
[llama: the epsilon in RMSNorm](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm) ·
[evals: a product that avoids the number of ways to choose 300 of 3,000](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance) ·
[mlp: the checklist for a NaN loss](https://github.com/aman1117/ml/blob/main/mlp/README.md#11-practical-tips--debugging-checklist)

---

## Few bits: quantisation

**The question.** A model with 7 billion weights needs 28 GB in `float`. With one byte per weight it needs 7 GB. It can also run faster, because there
is less memory to read. But one byte has only 256 different values. How can that work, and how wrong does each weight become?

**Small example.** Four weights: 0.31, −0.87, 0.02 and 1.00. The largest absolute value is 1. Divide the range from 0 to 1 into 127 equal steps (127
is the largest number of a signed byte), so one step is $s = 1 / 127 = 0.00787$. Store how many steps each weight is, rounded:

| Weight | Weight / step (= weight · 127) | Stored byte | Read back: byte · step (= byte / 127) | Error | Relative error |
|---|---|---|---|---|---|
| 0.31 | 39.37 | 39 | 0.3071 | 0.0029 | 0.9% |
| −0.87 | −110.49 | −110 | −0.8661 | 0.0039 | 0.4% |
| 0.02 | 2.54 | 3 | 0.0236 | 0.0036 | **18%** |
| 1.00 | 127 | 127 | 1.0000 | 0 | 0% |

You store four bytes and one step $s$ for all of them. No error is larger than half a step. But for the small weight half a step is a lot.

**In symbols.** For the weights $w_i$, with $\hat{w}_i$ ("w hat") for the weight that you read back:

```math
s = \frac{\max_i \lvert w_i \rvert}{127} \qquad\qquad q_i = \mathrm{round}\Big(\frac{w_i}{s}\Big) \qquad\qquad \hat{w}_i = s \cdot q_i
```

"The step is the largest absolute value divided by 127. The byte is the number of steps, rounded. Read back, it is the byte times the step." With 4
bits the largest number is 7 instead of 127, and the step is 18 times larger. (If all weights are 0, the step is 0, and $w_i / s$ is 0/0. Then store
zeros without dividing.)

**Why it is true** that no weight moves by more than half a step: no weight is more than 127 steps from 0, so every rounded number fits into the byte.
Rounding changes $w_i / s$ by at most $\frac12$. Multiply by $s$: $\lvert \hat{w}_i - w_i \rvert \le \frac{s}{2}$. For int8 that is at most 1/254, or
0.39%, of the *largest* weight. (Usually less: if the weights are spread evenly over many steps, the typical error is $s / \sqrt{12} \approx 0.29 s$,
the standard deviation of a number that is spread evenly over one step ([Uniform](../distributions/README.md#uniform)). This is an approximation, not
a guarantee.)

Compare it with bf16, a floating-point format with 2 bytes. Its error is at most $2^{-8}$, also 0.39%, of the weight *itself*. So close to the largest
weight, int8 and bf16 are equally exact! For a weight that is 100 times smaller, int8 can be wrong by 39%, and bf16 still by 0.39%.

![Relative error of int8 and bf16 for weights of different size](images/grid_or_float.svg)

**What to look at:** the two dashed limits meet at the largest weight on the right. To the left the int8 limit rises, and below half a step (0.004)
int8 stores 0: 100% wrong. The limit of bf16 is the same everywhere. That is the difference between a *grid* and *floating point*.

**The formats side by side:**

| Storage | Bytes per weight | 7 billion weights | Error |
|---|---|---|---|
| `float` | 4 | 28 GB | relative, at most 0.000006% |
| fp16 / bf16 | 2 | 14 GB | relative, at most 0.05% (above 0.00006) / 0.39% |
| int8 | 1 | 7 GB | absolute, at most 0.39% of the largest weight of the group |
| 4 bits | 0.5 | 3.5 GB | absolute, at most 1/14 (about 7%) of the largest weight of the group |

"Group" matters. One weight of 10 among weights up to 1 makes the step ten times larger, and all other weights lose a digit. So each row, or each
block of 32 weights, gets its own step. The steps don't have to be equal either: the format NF4 puts its 16 values close together where most weights
are.

**Stochastic rounding: never lose small changes.** In bf16 the gap above 1 is 0.0078. A weight of 1 that gets 10,000 updates of 0.0001 stays at
exactly 1: each update is less than half a gap and rounds away. Stochastic rounding looks at the two neighbours of $x$ in the format, lower and upper.
It goes up with probability $p = \frac{x - \text{lower}}{\text{upper} - \text{lower}}$ and down otherwise. On average it gives exactly $x$:

$$\text{lower} \cdot (1 - p) + \text{upper} \cdot p = \text{lower} + p \cdot (\text{upper} - \text{lower}) = x$$

The 10,000 updates then give 2.00 on average, as they should. (A single weight typically ends about 0.09 above or below.) The usual cure is simpler:
calculate with many bits and round only once, at the end. Training in bf16 keeps a `float` copy of all weights and updates that one.

**A grid for money.** Payment systems store 12.34 dollars as the whole number 1,234 cents, exchanges store prices as whole numbers of the smallest
price step. This is quantisation with a step that you choose. Sums of whole numbers are exact, so there is no 0.1 + 0.2 problem. Only a rate (a tax, a
currency) makes fractions. Then one rule says how to round, and one account collects the rest. This is called **fixed point**.

**A grid for whole rows of numbers.** Until now each number was rounded alone (**scalar quantisation**). You can also make a list of typical *rows* of
numbers and store, for each real row, only which typical row is the nearest (**vector quantisation**). A map service wants 672 speeds per week (one
per quarter of an hour) for 1.1 billion street pieces: 740 GB at one byte each. With about 10,000 typical curves, 2 bytes for the number of the curve
and 1 byte for its height, it is 3.3 GB. Vector search cuts 1,024 numbers into 64 pieces of 16 and stores one byte per piece: which of 256 typical
pieces is the nearest ([Nearest neighbours](../geometry/README.md#nearest-neighbours)).

**Careful.** *"int8 is half of bf16, so it is less exact everywhere."* Close to the largest weight of a group they are equally exact. int8 loses for
the small ones. So the question is not "how many bits?", but "how much smaller than the largest weight are the others?".

**Your turn.** The weights of a layer lie between −0.6 and 0.4. (a) Which step does int8 use, and what is the largest error? (b) What is stored for
the weight 0.001? (c) How many GB do 70 billion weights need in int8, and how many in 4 bits?

<details><summary>Answer</summary>

(a) The largest absolute value is 0.6, so $s = 0.6 / 127 = 0.0047$, and the largest error is 0.0024. (b) $0.001 / 0.0047 = 0.21$, rounded 0: this
weight is lost completely. (c) 70 GB and 35 GB.

</details>

**Where it is used.**
[serving: int8 and 4-bit weights, with one step or one per column](https://github.com/aman1117/ml/blob/main/serving/README.md#6-quantization) ·
[distributed: stochastic rounding saves the bf16 run](https://github.com/aman1117/ml/blob/main/distributed/README.md#training-under-7-recipes) ·
[fine-tuning: 16 values placed where the weights are](https://github.com/aman1117/ml/blob/main/finetuning/README.md#qlora-and-nf4-conceptually) ·
[stock exchange: prices as whole numbers](https://github.com/aman1117/system-design/blob/main/interviews/23-stock-exchange.md#3-api-design) ·
[maps: a billion speed curves in 3.3 GB](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#2-back-of-the-envelope-estimates)

---

## Solving equations by search

**The question.** Three objects are requested 2, 1 and 1 times per second. A cache with room for 2 objects keeps the ones that were used last. For how
many seconds does it remember an object after its last request? Guess before you read on.

Say that the cache keeps every object for $T$ seconds after its last request. An object that is requested $\lambda$ times per second is then in the
cache with probability $1 - e^{-\lambda T}$ ([Exponential: waiting without memory](../distributions/README.md#exponential-waiting-without-memory)).
Add these chances up, and you get the average number of objects in the cache. It must be 2:

$$(1 - e^{-2T}) + 2(1 - e^{-T}) = 2$$

(A real cache has no fixed $T$. This is an approximation by Che, and a good one: with the solution, the first object is in the cache for 82.8% of the
time. The exact value is 83.3%.) For three objects algebra can solve the equation: put $y = e^{-T}$, and it becomes $y^2 + 2y - 1 = 0$. For a million
objects with different rates nobody can. So we search.

**Small example.** The left side grows with $T$: the longer the memory, the more objects. At $T = 0$ it is 0, too few. At $T = 2$ it is 2.71, too
many. So the answer lies between 0 and 2. Test the middle, and keep the half that contains the answer:

| Step | Interval | Middle | Objects at the middle | |
|---|---|---|---|---|
| 1 | 0 to 2 | 1 | 2.13 | too many |
| 2 | 0 to 1 | 0.5 | 1.42 | too few |
| 3 | 0.5 to 1 | 0.75 | 1.83 | too few |
| 4 | 0.75 to 1 | 0.875 | 1.99 | too few |
| 5 | 0.875 to 1 | 0.9375 | 2.06 | too many |

After 10 steps the interval is 0.002 wide, after 20 steps 0.000002: $T = 0.88137$ seconds. (Algebra gives $\ln(1 + \sqrt 2) = 0.881374$.) So this
cache forgets an object after less than a second.

![The number of objects in the cache against T, with the halved intervals; and right digits per step for halving and Newton](images/search.svg)

**What to look at:** on the left each bar is half as long as the one before and still contains the red line. On the right halving gains about 3 digits
in 10 steps, at the end as at the start. Newton's method doubles the digits in every step, once it is close.

**In symbols.** Write the equation as $f(x) = 0$, here $f(T) = \text{objects}(T) - 2$. A solution is called a **root** of $f$. **Halving** (its name
is *bisection*) starts with an interval from $\mathrm{lo}$ to $\mathrm{hi}$ in which $f$ changes its sign. **Newton's method** starts with one guess
$x$ and needs the slope $f'(x)$:

```math
\text{error after } n \text{ halvings} \le \frac{\mathrm{hi} - \mathrm{lo}}{2^n} \qquad\qquad x_{\text{new}} = x - \frac{f(x)}{f'(x)}
```

"Every halving cuts the largest possible error in half." "The new guess is the old guess minus the value divided by the slope": go where the tangent
line ([The derivative](../derivatives/README.md#the-derivative)) crosses 0. For $x^2 = 2$ this is
$x - \frac{x^2 - 2}{2x} = \frac{1}{2}\big(x + \frac{2}{x}\big)$, the average of $x$ and $2/x$. Starting with 1 it gives 1.5, then 1.41667, 1.4142157
and 1.4142135623747. Only the last two digits are still wrong. (Are you looking for the lowest point of a loss? There the slope is 0. So solve
"slope = 0": $f$ is then the slope, and $f'$ is the second derivative. This is Newton's method in
[Gradient descent and the step size](../optimization/README.md#gradient-descent-and-the-step-size).)

```cpp
// from search.hpp, shortened. It needs f(lo) < 0 and f(hi) > 0.
for (int i = 0; i < 100; ++i) {
    const double middle = lo + (hi - lo) / 2;
    if (middle == lo || middle == hi) break;  // lo and hi are neighbours: finished
    (f(middle) < 0 ? lo : hi) = middle;
}
```

**Why it is true.**

*Halving can't lose the answer.* At every step $f$ is negative at one end and positive (or 0) at the other. A continuous curve (one that you draw
without lifting the pen) can't go from below 0 to above 0 without crossing 0. So the interval always contains an answer. And if $f$ only grows, like
here, there is exactly one. (Very close to the answer, a rounding error can change the sign of $f$. So the last digits of the answer are only as good
as those of $f$.)

*Newton squares the error.* For $x^2 = a$ and a guess $x > 0$, write $r = \sqrt a$ for the answer. The new guess misses it by

$$\frac{1}{2}\Big(x + \frac{a}{x}\Big) - r = \frac{x^2 + a - 2xr}{2x} = \frac{x^2 - 2xr + r^2}{2x} = \frac{(x - r)^2}{2x}$$

(using $a = r^2$). An error of 0.01 becomes about 0.00004, then 0.0000000004: the number of right digits doubles. For other smooth functions the same
happens close to the answer, if the slope there is not 0. The factor then depends on their curvature
([Small changes](../derivatives/README.md#small-changes-linear-approximation)). Far away nothing is promised.

**Careful.** Three traps:

- *"Newton is faster, so I always use Newton."* It needs the slope, and from a bad start it can run away or in circles. For $x^3 - 2x + 2 = 0$ with
  the start 0 it jumps 0, 1, 0, 1 for ever. Halving is slow but can't fail. Good programs do Newton steps *inside* a halving interval.
- *"I halve until `hi - lo < 1e-20`."* The program never ends. After 54 halvings of the interval from 0 to 2 the ends are neighbouring doubles,
  $10^{-16}$ apart. The middle is rounded to one of them, and nothing changes any more. Stop when the middle equals an end, or after a fixed number of
  steps.
- *"The sign changes, so there is an answer."* $1 / x$ changes its sign at 0, but it jumps and never is 0. Halving then "finds" 0.

**Your turn.** (a) You look for the highest load between 0 and 1 at which the 99th percentile still meets its target, with an error below 0.001. How
many halvings? (b) Newton for $x^2 = 5$, starting with 2: what is the next guess?

<details><summary>Answer</summary>

(a) You need $1 / 2^n < 0.001$, so $2^n > 1000$: 10 halvings, because $2^{10} = 1024$. (b) The average of 2 and $5 / 2$: 2.25. The true root is 2.236.

</details>

**Where it is used.**
[caching: how long does a cache remember?](https://github.com/aman1117/system-design/blob/main/caching/README.md#7-sizing-working-sets-hit-ratio-curves-mattson-and-che) ·
[estimation: the highest load that still meets the target](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins) ·
[observability: the limit that allows daily looks at an experiment](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[evals: Newton's method for one temperature, and a full step that jumped back and forth for ever](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "0.1 is exact, and the addition makes the error." | $1/10$ has no last binary digit, so it is already rounded when you type it. | Rounding happens when a number is stored and after every operation, unless the result fits exactly. |
| "Floating point is random." | The same bits and the same operations always give the same bits. | It is deterministic. Another *order* of operations gives other bits. |
| "A result with 15 digits is right to 15 digits." | The disk formula printed 66% too little, with 15 digits. | Look for subtractions of almost equal numbers, or check with exact fractions. |
| "My port must print the same loss at step 1,000." | Training stretches a difference in the last digit until it is visible. | Compare the first step digit by digit (the loss and the new weights), and later only the averages. |
| "NaN means that somebody divided by 0." | $1/0$ is infinity. NaN comes from 0/0, `inf - inf` or $\ln$ of a negative number. | Find the first `inf` or NaN; everything after it is only infected. |
| "int8 makes every weight a little less exact." | A small weight can become 0, 100% wrong. | A grid limits the absolute error, floating point the relative error. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* fp16 has 10 mantissa bits. 2,049 lies between $2^{11}$ and $2^{12}$, so the gap there is $2^{11 - 10} = 2$. What is
2,049 stored as?

<details><summary>Answer</summary>

It is in the middle between 2,048 and 2,050. The tie goes to the number whose last mantissa bit is 0: 2,048 ($1.0000000000_2 \cdot 2^{11}$).

</details>

**2.** *(Finish the last two steps.)* The largest absolute weight of a group is 0.5. The int8 step is $0.5 / 127 = 0.00394$. So the largest error is …
and the weight 0.1 is stored as … and read back as … .

<details><summary>Answer</summary>

Largest error: half a step, 0.00197. $0.1 / 0.00394 = 25.4$, so 25 is stored. Read back: $25 \cdot 0.5 / 127 = 0.0984$.

</details>

**3.** Your code computes a price in cents: `int(19.99 * 100)`. The result is 1998. Why? And what is the better way?

<details><summary>Answer</summary>

19.99 is stored a little too small, and the product is 1998.9999999999998. `int` cuts off the digits after the point. Round to the nearest whole
number (`std::llround`), or better, store cents as whole numbers from the beginning.

</details>

**4.** A sensor sends timestamps in microseconds since 1970, now about $1.8 \cdot 10^{15}$. (a) Is a `double` exact for them? (b) A log prints them
with 14 significant digits. How large is the error?

<details><summary>Answer</summary>

(a) Yes: they are whole numbers below $2^{53} \approx 9 \cdot 10^{15}$. (b) The number has 16 digits. With 14 of them it is rounded to a multiple of
100, so the error is up to 50 microseconds. ([Powers of ten and powers of two](../notation/README.md#powers-of-ten-and-powers-of-two) shows how to
count the digits.)

</details>

**5.** Each of 10 billion files is lost with probability $10^{-17}$ per year, independently. A program computes `1 - pow(1 - p, n)` and prints 0. Is
the risk 0?

<details><summary>Answer</summary>

No. $1 - 10^{-17}$ is stored as 1, so $p$ is lost in the very first step. The true probability of at least one loss
([At least one](../probability/README.md#at-least-one)) is about $n p = 10^{10} \cdot 10^{-17} = 10^{-7}$. `-std::expm1(n * std::log1p(-p))` gives it.

</details>

**6.** Two workers compute $\ln \sum e^z$ for their halves of a long list of scores and get 5 and 3. What is the value for the whole list?

<details><summary>Answer</summary>

The whole sum is $e^5 + e^3$. Take the larger one out: $\ln(e^5 + e^3) = 5 + \ln(1 + e^{-2}) = 5 + \ln 1.135 = 5.127$. (This is
[log-sum-exp](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp) of 5 and 3.)

</details>

**7.** `while (hi - lo > 1e-18)` with `lo = 1` and `hi = 2`. What happens?

<details><summary>Answer</summary>

It never ends. Near 1 two neighbouring doubles are $2.2 \cdot 10^{-16}$ apart. After 52 halvings `lo` and `hi` are neighbours, the middle is rounded
to one of them, and `hi - lo` stays at $2.2 \cdot 10^{-16}$.

</details>

**8.** The loss is NaN from step 38 on. At step 37 it was 2.3 and looked normal. Where do you look first?

<details><summary>Answer</summary>

For the first bad number, in step 37 or 38: print the largest absolute value of each layer and each gradient. If the weights grow quickly for some
steps, the learning rate is probably too high. If one layer is the first with `inf`, it has an $e^x$ of a large number. If it is $\ln 0$ or 0/0, a
small number is missing in the formula. Everything after the first NaN only shows the infection.

</details>

**9.** A model has 13 billion weights. It is stored in 4 bits, with one step in 16 bits for each group of 32 weights. How many GB is that?

<details><summary>Answer</summary>

The weights need $13 \cdot 10^9 \cdot 0.5$ bytes, that is 6.5 GB. The steps need 2 bytes for each of the $13 \cdot 10^9 / 32$ groups: 0.81 GB.
Together 7.3 GB, or 4.5 bits per weight.

</details>

**10.** *(Explain it.)* A colleague moves a training program from Python to C++. The losses agree at step 1 but not at step 1,000. "The C++ version is
wrong", he says. Answer in three sentences.

<details><summary>One possible answer</summary>

Every `double` calculation rounds, and the two programs add their numbers in a slightly different order, so some last digits differ. Training
stretches such differences until, after some hundred steps, two correct runs give different numbers. Compare the loss and the weights after the first
step digit by digit, and the average final loss over several seeds: if both agree, the C++ version is right.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. How does a double store a number, and why is 0.1 + 0.2 not 0.3?</summary>

One sign bit, 11 bits for a power of two, 52 bits for the digits after "1.". 0.1 and 0.2 have no last binary digit, so both are rounded, and the sum
is rounded again. It ends one step above the double that is nearest to 0.3. Compare such results with a tolerance that fits their size.

</details>

<details><summary>2. Why do large ids go to a browser as text?</summary>

JavaScript numbers are doubles with 53 binary digits. Above $2^{53}$ (about 9 quadrillion) only every second whole number exists, and later only every
fourth. Two different 64-bit ids can become the same number.

</details>

<details><summary>3. What is cancellation? Give an example that you would find in real code.</summary>

You subtract two almost equal numbers. The leading digits, which were right, disappear, and the rounding errors at the end become large compared with
the result. Example: $1 - (1 - p)^n$ for a tiny $p$, or solving balance equations of a system whose repairs are 10,000 times faster than its failures.
Rewrite the formula so that nothing cancels.

</details>

<details><summary>4. Your port of a model prints other losses after 1,000 steps. How do you decide whether it has a bug?</summary>

Compare the first step: the loss, and also the weights after it, because the loss alone can't show a wrong gradient. With the same data and the same
first weights, two `double` versions should agree to about 10 digits. Run the port twice: it must agree with itself to the last bit. Then train both
with several seeds and compare the averages. If all this is fine, the difference is a tiny rounding difference that training has magnified.

</details>

<details><summary>5. Where does NaN come from, and how do you find its source?</summary>

From 0/0, `inf - inf`, `0 * inf`, `inf / inf`, or a logarithm or root of a negative number. Every sum or product with a NaN is NaN again, and
`x > 100` is false for it, so a simple limit doesn't catch it. Look for the first bad value: check every layer, and every step before the loss became
NaN.

</details>

<details><summary>6. Why does softmax subtract the maximum, and why may it do that?</summary>

$e^{1000}$ is too large even for a double. Subtracting the same number from every score divides every exponential by the same factor, which cancels.
With the maximum subtracted, every exponential is at most 1 and the sum is at least 1.

</details>

<details><summary>7. bf16 or int8: which one is more exact?</summary>

For weights close to the largest one of their group, both are off by at most about 0.4%. bf16 keeps this for every weight. int8 is off by the same
absolute amount everywhere, so small weights can be off by 100%. That is why int8 uses one step per row or per block, and why it is used for weights
that are all of a similar size.

</details>

<details><summary>8. Why does training in fp16 need loss scaling, and bf16 not?</summary>

fp16 has 5 exponent bits: everything below $3 \cdot 10^{-8}$ becomes 0, also many small gradients, and everything from 65,520 on becomes infinity.
Loss scaling multiplies the loss, and so all gradients, by a large factor and divides later. bf16 has the 8 exponent bits of a float, so the gradients
don't disappear. Its weakness is precision: small updates are lost, so the master copy of the weights stays in float.

</details>

<details><summary>9. How many steps does bisection need, and when do you prefer Newton?</summary>

One step per binary digit: 10 steps for three decimal digits, about 53 until the ends are neighbouring doubles. It only needs a sign change and a
continuous function. Newton needs the slope but doubles the right digits in each step near the answer. Far away it can jump away, so put it inside a
bisection.

</details>

## Resources

- [What Every Computer Scientist Should Know About Floating-Point Arithmetic](https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html) (David
  Goldberg, 1991): the classic text, with proofs.
- [float.exposed](https://float.exposed/0x3dcccccd): type a number and see its bits, its neighbours and its exact value.
- [A Gentle Introduction to 8-bit Matrix Multiplication](https://huggingface.co/blog/hf-bitsandbytes-integration) (Hugging Face): fp16, bf16 and int8
  in large language models, with pictures.
- [Newton's fractal (which Newton knew nothing about)](https://www.youtube.com/watch?v=-RdOwhmqP5s) (3Blue1Brown): what Newton's method does far away
  from the answer.
- Next in this repo: [Hashing and approximate counting](../sketches/README.md). More on long products that explode or vanish:
  [Vanishing and exploding gradients](../backprop/README.md#vanishing-and-exploding-gradients).
