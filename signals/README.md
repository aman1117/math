# Signals, filters and control

A **signal** is a list of numbers in a fixed order: the pixels in one row of a photo, the load of a server minute by minute. This module asks three
questions about signals. What can a small filter find in them? Which waves are they made of? And what happens when a system measures a signal and
reacts to it?

**After this module** you can calculate a convolution by hand, say how far a stack of filters sees, explain why one network recognises a shape in a
new place and another one doesn't, take a few numbers apart into waves, and explain why an autoscaler swings and what calms it.

**Before you start:** the first two lessons need the [dot product](../vectors/README.md#the-dot-product). The lessons on waves also need the cosine
([Angles, circles, sine and cosine](../geometry/README.md#angles-circles-sine-and-cosine)). Quick test: if $(1, 2, 1) \cdot (3, 0, 4) = 7$ makes sense
to you, and you know that the cosine of half a turn is −1, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Convolution](#convolution) | How can three numbers find an edge, and how far does a stack of filters see? |
| [Shift the input, shift the output](#shift-the-input-shift-the-output) | Why does one network recognise a shape in a new place and another one doesn't? |
| [Waves](#waves) | Two regions have the same daily rhythm. When do they help each other? |
| [The Fourier idea](#the-fourier-idea) | What stays the same in a picture when every byte has changed? |
| [Feedback control](#feedback-control) | Why does an autoscaler swing up and down for ever, and what calms it? |

| File | What it shows |
|---|---|
| `signals_visual.cpp` | **Step by step in your terminal:** a filter slides over seven pixels, a pattern moves, two waves cancel, four numbers fall apart into waves, an autoscaler swings. Press Enter for each step. |
| `control_loop.cpp` | A controller that sees old numbers. Change `--gain` and `--delay` and watch it settle, swing or explode. Then two senders share a line. |
| `find_rhythm.cpp` | Finds the day and the week in noisy traffic. Try `--noise 800`, or your own numbers with `--x`. |
| `signals.hpp`, `picture.hpp`, `traffic.hpp` | The ideas of this page as short C++ functions, and the made-up pictures and traffic. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module signals`). |
| `signals_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read a lesson, cover the text, and do its *Your turn*. `./run signals/signals_visual` has one or two steps for each lesson. Run
`./run signals/find_rhythm` after the lesson on Fourier and `./run signals/control_loop` after the last one. If you came for system design, you can
start with [Feedback control](#feedback-control): it does not need the others. Do the [mixed practice](#mixed-practice) on another day.

---

## Convolution

**The question.** Here is one row of a photo, seven pixels, written as brightness: 2, 2, 2, 8, 8, 8, 2. A program should find the places where the
picture gets brighter. It may only multiply and add, and it owns only three numbers. Which three numbers would you give it?

**Small example.** Take −1, 0, 1. Lay them on the first three pixels, multiply in pairs and add. Then move one place to the right and do the same
again, until the end of the row:

| Starts at place | Pixels under the three numbers | Times −1, 0, 1 and added | Result |
|---|---|---|---|
| 0 | 2, 2, 2 | −2 + 0 + 2 | 0 |
| 1 | 2, 2, 8 | −2 + 0 + 8 | **6** |
| 2 | 2, 8, 8 | −2 + 0 + 8 | **6** |
| 3 | 8, 8, 8 | −8 + 0 + 8 | 0 |
| 4 | 8, 8, 2 | −8 + 0 + 2 | **−6** |

The three numbers ask the same question at every place: "is it brighter on my right than on my left?" The answer is 0 where nothing changes, positive
where it gets brighter, and negative where it gets darker. (Such a difference between neighbours is also called a *finite difference*. It is a slope
without the division: [The derivative](../derivatives/README.md#the-derivative).)

Other numbers do another job. With $\frac{1}{3}, \frac{1}{3}, \frac{1}{3}$ you get 2, 4, 6, 8, 6. Each result is the average of three neighbours, so
the hard step from 2 to 8 becomes a soft one. A [moving average](../statistics/README.md#moving-and-exponential-averages) is such a filter.

![A filter of three numbers slides over seven pixels, and the results of two filters](images/sliding.svg)

**What to look at:** on the left, only the place of the orange numbers changes, never the numbers. On the right, the same row went through two
filters: one smooths, the other one reports changes.

**In symbols.** Let $x_0, \dots, x_{n-1}$ be the signal and $w_0, \dots, w_{k-1}$ the numbers that slide, the **weights**:

```math
y_i = \sum_{u=0}^{k-1} w_u \, x_{i+u}
```

"Result number i: every weight times the pixel that lies under it when the weights start at place i, all added up." Here $n = 7$, $k = 3$ and
$w = (-1, 0, 1)$, so $y_1 = -1 \cdot 2 + 0 \cdot 2 + 1 \cdot 8 = 6$. Every result is a [dot product](../vectors/README.md#the-dot-product). The list
of weights is called a **filter** or a **kernel**, and the list of results a **feature map**. A picture has rows and columns, so its filter is a small
square, and there are two sums:

```math
y_{i,j} = \sum_{u} \sum_{v} w_{u,v} \; x_{i+u,\,j+v}
```

Four more words, each with our seven pixels. (The first two rows use the filter −1, 0, 1.)

| Word | What it does | Result |
|---|---|---|
| **zero padding** | writes $p$ zeros at both ends first, here $p = 1$ | 2, 0, 6, 6, 0, −6, −8: as long as the input, but now the border looks like an edge |
| **stride** | moves $s$ places at a time, here $s = 2$ | 0, 6, −6 |
| **max pooling** | has no weights; keeps the largest number of each block, here blocks of 2 | 2, 8, 8 (the last pixel has no partner and is dropped) |
| **average pooling** | keeps the average of each block | 2, 5, 8 |

A window of $k$ on $n$ pixels fits at $\left\lfloor \frac{n + 2p - k}{s} \right\rfloor + 1$ places. (The brackets mean "round down". The proof is in
[Fenceposts and windows](../counting/README.md#fenceposts-and-windows).) To keep fewer numbers for the same stretch, as stride and pooling do, is
called **downsampling**. Metrics systems do it, too: they replace 30 samples (five minutes) by their minimum, maximum, sum and count. These are 4
numbers instead of 30, 7.5 times fewer. Why is the average not enough? 29 samples of 20 ms and one of 500 ms have the average 36 ms. The peak is gone.
The maximum still shows it.

**Why it is true** that two filters in a row are one longer filter, and that a stack of small filters sees far.

Take the filter (1, 1): it adds two neighbours. Use it twice. Three neighbours $x_0, x_1, x_2$ first become $x_0 + x_1$ and $x_1 + x_2$, and then
$(x_0 + x_1) + (x_1 + x_2) = x_0 + 2 x_1 + x_2$. So the two filters together are the one filter (1, 2, 1).

Now take any two filters, first $a$ with $k$ weights and then $b$ with $m$ weights. The second one reads the results $y$ of the first one and gives
$z$. Put one formula into the other:

```math
z_i = \sum_v b_v \, y_{i+v} = \sum_v \sum_u b_v \, a_u \, x_{i+u+v}
```

Collect everything that is multiplied by the same pixel $x_{i+r}$. These are all pairs whose places add up to $r$:

```math
z_i = \sum_r c_r \, x_{i+r} \qquad \text{with} \qquad c_r = \sum_{u+v=r} a_u \, b_v
```

This is one filter with the weights $c_r$. Its last place is $(k - 1) + (m - 1)$, so it has $k + m - 1$ weights. In words: **every further filter
widens the view by its own width minus 1**, if all of them move one place at a time. Three filters of width 3 see $3 + 2 + 2 = 7$ pixels. The part of
the input that one result can see is called its **receptive field**.

![Three layers of filters above seven inputs, and a stack with a step of 2 above eight inputs](images/receptive_field.svg)

**What to look at:** follow the lines from the top down. On the left, every layer adds 2 inputs. The blue numbers count the ways from an input to the
top: the middle counts 7 times, the border only once. On the right, neighbours are 2 inputs apart after the pooling, so the last filter adds twice as
much.

*What this is good for.* Three filters of 3 × 3 have 27 weights and see 7 × 7 pixels. One filter of 7 × 7 has 49. The three small ones also leave room
for a bend like ReLU between them. They need it: without a bend they are only one filter, as we have just seen
([S-curves and non-linearity](../functions/README.md#s-curves-and-non-linearity)). You can count in the same way in a language model whose layers look
31 tokens back: with two layers, information travels 62 tokens.

**Convolution or cross-correlation?** The pairs with $u + v = r$ are the pairs $a_u, b_{r-u}$. When $u$ goes up, $r - u$ goes down, so one of the two
lists is read backwards. *This* sum is what mathematicians call the **convolution** of $a$ and $b$, written $a \ast b$ ("a convolved with b"). You
know it from school. The digits 1, 2, 3 and 1, 1 give 1, 3, 5, 3, and $123 \cdot 11 = 1353$. Sliding without reading backwards, as in the first
example, is called **cross-correlation**. Deep-learning libraries do exactly this and call it convolution. For learning it makes no difference: a
network that reads the filter backwards learns (1, 0, −1) instead of (−1, 0, 1), and the results are the same. It does make a difference when you copy
weights into another program, and in the backward pass, where the true convolution appears.

**Careful.** *"A large result means that the filter has found its pattern."* Take (1, 2, 1) as a detector for a single bright pixel. On 0, 5, 0 it
gives 10. On the flat grey 8, 8, 8 it gives 32. Brightness alone wins. So detectors have weights that add up to 0: (−1, 2, −1) gives 10 for the bright
pixel and 0 for every flat part.

**Your turn.** (a) Slide the filter (1, −2, 1) over 1, 2, 3, 4, 4, 4, 1. On which parts is the result 0? (b) A network has two filters of width 5,
then a pooling of 2, then a filter of width 3. How many neighbouring inputs can one result see?

<details><summary>Answer</summary>

(a) 0, 0, −1, 0, −3. It is 0 on flat parts and also on the even slope 1, 2, 3, 4. This filter reacts only where the *slope* changes: it calculates the
difference of two differences ([Differences and running totals](../sequences_sums/README.md#differences-and-running-totals)).

(b) $1 + 4 + 4 = 9$ after the two filters. The pooling adds 1, which gives 10, and from there on every step counts twice. So the last filter adds
$2 \cdot 2 = 4$: 14 inputs.

</details>

**Where it is used.**
[cnn: a filter on a picture, cell by cell](https://github.com/aman1117/ml/blob/main/cnn/README.md#2-the-convolution-operation) ·
[cnn: how much of the picture one unit sees](https://github.com/aman1117/ml/blob/main/cnn/README.md#7-receptive-field-seeing-more-with-depth) ·
[llama: why two layers reach 62 tokens back](https://github.com/aman1117/ml/blob/main/llama/README.md#9-generation-with-a-sliding-kv-cache) ·
[metrics monitoring: 30 samples become 4 numbers](https://github.com/aman1117/system-design/blob/main/interviews/16-metrics-monitoring.md#2-back-of-the-envelope-estimates) ·
[ad clicks: 500 times fewer rows per day](https://github.com/aman1117/system-design/blob/main/interviews/18-ad-click-aggregator.md#2-back-of-the-envelope-estimates)

---

## Shift the input, shift the output

**The question.** A network learns to tell six shapes apart: bars, a cross, a square. In all training pictures the shape is in the left half. Then you
test it with shapes in the right half. One network has its own weights for every pixel. It gets 17% right, and with six shapes that is blind guessing.
Another network uses sliding filters. It gets 97.7% right, with 25 times fewer weights. What does it know that the first one doesn't?

**Small example.** One bright pixel, the number 5, stands at place 2. Then it moves two places to the right:

| | Bright pixel at place 2 | Bright pixel at place 4 |
|---|---|---|
| input | 0, 0, **5**, 0, 0, 0, 0 | 0, 0, 0, 0, **5**, 0, 0 |
| a neuron with one weight per place: 0, 1, 2, 1, 0, 0, 0 | 10 | 0 |
| the filter 1, 2, 1, sliding | 5, 10, 5, 0, 0 | 0, 0, 5, 10, 5 |
| the largest result of the filter | 10 | 10 |

The neuron has learned "bright at place 2". At place 4 it is blind, and it has to learn the same thing again for every place. The filter finds the
pixel both times, and its results move along with the input. The largest result does not change at all.

![A bright pixel at two places, seen by a neuron with fixed weights and by a sliding filter](images/shift.svg)

**What to look at:** the orange weights stay where they are, so on the right they miss the pixel. The green results move by two places, just like the
blue pixel.

**In symbols.** Write $S$ for "move everything $d$ places to the right". At place $i$ you then find what was $d$ places further left. Let $f$ be the
sliding filter and $g$ the rule "take the largest result of the filter". Here $d = 2$.

```math
(Sx)_i = x_{i-d} \qquad\qquad f(Sx) = S f(x) \quad \text{(equivariant)} \qquad\qquad g(Sx) = g(x) \quad \text{(invariant)}
```

"First move, then filter" gives the same as "first filter, then move". Such a rule is called **equivariant**: the output moves in the same way as the
input. A rule is **invariant** if the output does not notice the move. (A move is also called a *translation*. So the books say "translation
equivariant".)

**Why it is true.** *The filter.* Think of an endless row first, so that there is no border. Put the moved signal into the formula of the last lesson:

```math
\sum_u w_u \, (Sx)_{i+u} = \sum_u w_u \, x_{i+u-d} = y_{i-d}
```

The first step is the definition of $S$. For the second step, look at the sum in the middle: it is the formula for $y$, with $i - d$ in the place of
$i$. So the new result at place $i$ is the old result at place $i - d$. That is the old result, moved by $d$. This works for one reason: the weight
$w_u$ has no $i$ in it. It is the same at every place (**weight sharing**). The neuron has one weight per place, and there the step fails.

*The largest result.* On an endless row nothing falls off the end, so the same numbers stand at other places after the move. A maximum, a sum or an
average does not ask for places. So a network forgets the place in two steps: filters that move along, and then a maximum or an average over all
places (**global pooling**).

*There is no other way.* Take the endless row again, and signals in which only finitely many numbers are not 0. Take any rule for them that is
equivariant and **linear** (scaling an input scales the output, and adding two inputs adds the outputs). Give it the signal with a single 1 at place
0, and call the answer $h$. Then a 1 at place 5 must give the same $h$, moved by 5. But every signal is a sum of single numbers: $x_0$ at place 0,
$x_1$ at place 1 and so on. So its output is a sum of moved copies of $h$, each one times its number, and at place $n$ this sum is
$\sum_j x_j h_{n-j}$. That is the convolution of $x$ and $h$. **A linear layer that treats all places alike is always a convolution.**

**Two more places where this decides everything.**

*Blocks of a file.* A backup program cuts a file into blocks and uploads only the blocks that it does not have yet. Then somebody inserts one letter
at the front.

![Two ways to cut a text into blocks, before and after a letter is inserted](images/blocks.svg)

**What to look at:** the rule "every 4 letters" counts from the start, and now everything is one place further away: all blocks are new. The rule
"after every vowel" looks only at the letters themselves, so its cuts move along with the text. It is equivariant, and only one block is new.

Real programs cut where the last few bytes fulfil a certain condition (*content-defined chunking*). In a test, 16 bytes were inserted in the middle of
a file of 1 MiB. Such a program could keep at least 98.8% of the file. With fixed blocks it was 50%.

*Positions in a text.* In many language models the score of two words depends on the words and on the distance $m - n$ of their positions, but not on
$m$ or $n$ alone. Move both by 1,000, and $(m + 1000) - (n + 1000) = m - n$: the score is invariant. So a sentence gets the same attention at position
0 and at position 1,000. The usual method is called **RoPE**, rotary position embedding:
[Rotations and complex numbers](../geometry/README.md#rotations-and-complex-numbers) shows how it works.

**Careful.** *"A picture network does not care where the object is."* Only if nothing breaks the chain:

- *A step of 2.* Keep only every second result. The bright pixel at place 2 gives 5, 5, 0. At place 3 it gives 0, 10, 0. That is not the old list
  moved; it is another list. Only moves by a multiple of the step are safe.
- *Own weights at the end.* A network with sliding filters, but with one weight per place in its last layer, got only 18.5% in the test above.
- *The border.* A real picture ends somewhere. If the bright pixel stands at place 0, the filter never has it in the middle, and the largest result is
  5, not 10. With padding the filter fits there, but the zeros of the padding do not move along.

**Your turn.** Everything in the input moves three places to the right, and nothing falls off the end. Which of these rules are equivariant, which are
invariant, and which are neither? (a) double every number, (b) the sum of all numbers, (c) the number at place 3, (d) the place of the largest number,
(e) the list read backwards.

<details><summary>Answer</summary>

(a) Equivariant. (b) Invariant. (c) Neither: another number stands at place 3 now. (d) Equivariant: the place grows by 3, as much as the input has
moved. (e) Neither: the backwards list moves to the *left*.

</details>

**Where it is used.**
[cnn: why one weight per pixel is a bad idea](https://github.com/aman1117/ml/blob/main/cnn/README.md#1-why-not-just-use-an-mlp-on-the-pixels) ·
[cnn: trained on the left half, tested on the right half](https://github.com/aman1117/ml/blob/main/cnn/README.md#14-translation-equivariance-vs-invariance-the-key-insight) ·
[llama: the score sees only the distance](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset) ·
[file sync: one new block instead of half a file](https://github.com/aman1117/system-design/blob/main/interviews/11-file-sync.md#61-chunking-and-delta-sync)

---

## Waves

**The question.** A service runs in two regions. In each region the load goes up and down once a day: 600 requests per second on average, 1,000 at the
top and 200 at the bottom. In region B everything happens 12 hours later than in region A. One fleet of servers works for both regions. What is the
highest total load: 2,000, 1,600 or 1,200? And if B is only 8 hours later?

**Small example.** Look every 6 hours and start at a peak of region A:

| Hours after a peak of A | 0 | 6 | 12 | 18 | 24 |
|---|---|---|---|---|---|
| region A | 1,000 | 600 | 200 | 600 | 1,000 |
| region B, 12 hours later | 200 | 600 | 1,000 | 600 | 200 |
| together | 1,200 | 1,200 | 1,200 | 1,200 | 1,200 |

The total does not move at all, because A is always as far above its average as B is below. If both regions had the same clock, the total would swing
between 400 and 2,000. The users and the requests are the same. Only the *time* of the peaks is different.

**In symbols.** A wave can be described with four numbers. The load of region A after $t$ hours is

```math
x(t) = m + a \cos\left( 2 \pi \cdot \frac{t - t_0}{T} \right)
```

"The mean, plus the amplitude times the cosine of an angle that turns evenly." The fraction counts the turns since the peak at $t_0$. Times $2\pi$ it
becomes an angle, because a full turn is $2\pi \approx 6.28$ radians. At $t = 6$ this is a quarter of a turn. The cosine of a quarter turn is 0, so
the load is 600.

| Symbol | Name | Region A |
|---|---|---|
| $m$ | mean | 600 per second |
| $a$ | **amplitude**: how far it swings to each side | 400 per second |
| $T$ | **period**: the time until it repeats. If the signal runs over places and not over time, it is called the **wavelength** | 24 hours |
| $f = 1/T$ | **frequency**: how often it repeats per unit of time | 1/24 per hour |
| $t_0$ | the time of a peak. Written as an angle it is called the **phase** | 0 (for B: 12 hours, half a turn) |

![Two waves that are 8 hours apart, and the total load for three time differences](images/regions.svg)

**What to look at:** on the left, the two waves differ only in the time of their peaks. On the right, the same two regions together: the difference in
time alone decides whether the total swings a lot, a little or not at all.

**Why it is true** that two waves with the same period always add up to one wave with this period.

1. Think of an arrow that turns evenly, like the hand of a clock. The cosine is its shadow on a horizontal line. So every wave is the shadow of a
   turning arrow, and the amplitude is the length of the arrow. (Two means simply add up, so leave them out here.)
2. Put the second arrow at the tip of the first one. The two shadows add up, and the sum is the shadow of the long arrow from the start to the end.
3. Both arrows turn at the same speed. So the whole figure turns like a stiff piece of wire, and the long arrow keeps its length. Its shadow is again
   a wave, with the same period. (If its length is 0, the two waves cancel.)

How long is the long arrow? Let both arrows have the length $a$, with the angle $\delta$ ("delta", at most half a turn) between them. The sum points
exactly into the middle. Each arrow is $\delta / 2$ away from the middle, so it adds $a \cos(\delta / 2)$ in this direction. The parts to the side
cancel. Together:

```math
\text{amplitude of the sum} = 2 a \cos\left( \frac{\delta}{2} \right)
```

| B is later by | $\delta$ | $2 \cos(\delta / 2)$ | The total swings by | Highest total |
|---|---|---|---|---|
| 0 hours | 0° | 2 | ± 800 | 2,000 |
| 6 hours | 90° | 1.41 | ± 566 | 1,766 |
| 8 hours | 120° | 1 | ± 400 | 1,600 |
| 12 hours | 180° | 0 | 0 | 1,200 |

So 8 hours already help a lot: both regions together swing no more than one of them alone.

![Turning arrows: the sum turns in one piece, the sum of two arrows, three arrows around the clock](images/arrows.svg)

**What to look at:** on the left, the triangle keeps its shape while it turns. In the middle, both arrows give the same part to the green sum. The
right side belongs to the next paragraph.

**Whole turns add up to zero.** Take a wave that makes $j$ full turns on $N$ places, with $j$ between 1 and $N - 1$, and draw its $N$ arrows from one
point. Now turn the picture by the angle between two neighbours. Every arrow lands on the next one, and the last one lands on the first, because the
wave makes whole turns. So the picture is the same as before, and the sum of all arrows is the same, too. But this sum was turned with the picture, by
$j / N$ of a turn. That is more than nothing and less than a full turn, and only an arrow of length 0 looks the same after it. So the sum is 0. In
other words: **over whole periods, the ups and downs of a wave cancel exactly.**

**Seasonality.** A shop gets 100 orders on a weekday and 200 on a day of the weekend. You measure for 10 days. If you start on a Monday, there are 2
weekend days inside, and the average is 120 orders per day. If you start on a Saturday, there are 4, and it is 140. Nothing has changed except the
calendar. In 14 days every day of the week occurs exactly twice, so the average is 128.6 for every start. In an A/B test both groups live through the
same days, so the calendar alone does not favour one of them. But a new design may help on weekdays and hurt at the weekend. Then a test of 10 days
gives the weekend the wrong weight. That is why such tests run for whole weeks.

**Waves as positions.** RoPE tells a language model where a token stands: it turns a pair of numbers by a fixed angle $\theta$ ("theta") per position.
A full turn takes $2\pi / \theta$ positions. That is the wavelength of this pair:

| $\theta$, in radians per position | 1 | 0.1 | 0.01 | 0.0001 |
|---|---|---|---|---|
| wavelength, in positions | 6.3 | 63 | 628 | 62,832 |

![Three waves with different wavelengths over the positions of a text](images/wavelengths.svg)

**What to look at:** three positions, 10, 11 and 73. The fast wave tells 10 from 11, but 10 and 73 look alike. The slow wave tells 10 from 73, but 10
and 11 look alike. Every wave alone confuses some positions. All of them together don't.

**Careful.** *"1,002 instead of 1,000 is an error of 0.2%. That does not matter."* For an angle $\varphi$ ("phi") it matters a lot. A wave forgets
full turns: $\cos(\varphi + 2\pi) = \cos \varphi$, so only the rest after the last full turn counts. $\cos 1000 = 0.56$, but $\cos 1002 = -0.99$. In
the number format [bf16](../numerics/README.md#floating-point-numbers), neighbouring numbers near 1,000 are 4 apart, so 1,002 is rounded to 1,000.
That is why programs calculate such angles with more digits.

**Your turn.** *Three* regions have the same daily wave (600 on average, ± 400), 8 hours apart. What is the highest total load? Test your answer at a
peak of region A and at its lowest point.

<details><summary>Answer</summary>

1,800, at every moment. The three arrows stand evenly around the clock, so the three waves cancel, and the three means are left.

At a peak of A, the other two are a third of a turn away from their peaks. The cosine of 120° is −0.5, so each has $600 - 200 = 400$:
$1000 + 400 + 400 = 1800$. At the lowest point of A they are 60° away from their peaks, and the cosine is 0.5: $200 + 800 + 800 = 1800$.

</details>

**Where it is used.**
[transformer: positions written as waves](https://github.com/aman1117/ml/blob/main/transformer/README.md#2-from-characters-to-vectors-token-and-position-embeddings) ·
[llama: from 6.3 to 54,000 positions per turn](https://github.com/aman1117/ml/blob/main/llama/README.md#34-frequencies-decay-and-context-extension) ·
[llama: angles in bf16 are wrong](https://github.com/aman1117/ml/blob/main/llama/README.md#13-practical-tips-and-debugging) ·
[serving: a text that repeats with the period 11](https://github.com/aman1117/ml/blob/main/serving/README.md#13-failure-modes-in-production-the-taxonomy) ·
[experiments: why tests run for whole weeks](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#64-the-statistics-service-variance-ratio-metrics-cuped-and-peeking)

---

## The Fourier idea

**The question.** Somebody uploads a forbidden picture for the second time. It is a little smaller now, and it was saved with a lower quality. The
file has completely different bytes, so a checksum does not find it. But a *perceptual hash* of only 256 bits finds it. What in the picture has not
changed?

**Small example.** Take four pixels: 3, 3, 11, 7. Here are four patterns. Ask for each one: "how much of you is in these pixels?" The answer is the
dot product with the pattern, divided by the dot product of the pattern with itself. (This is a [projection](../vectors/README.md#projection).)

| Pattern | In words | How much |
|---|---|---|
| 1, 1, 1, 1 | flat | $(3 + 3 + 11 + 7) / 4 = 6$ |
| 1, 0, −1, 0 | a slow wave, one turn on four places | $(3 - 11) / 2 = -4$ |
| 0, 1, 0, −1 | the same wave, a quarter of a turn later | $(3 - 7) / 2 = -2$ |
| 1, −1, 1, −1 | the fastest wave, two turns on four places | $(3 - 3 + 11 - 7) / 4 = 1$ |

Now go back. Take the first pattern 6 times, the second −4 times, the third −2 times and the fourth once, and add. The first pixel is
$6 - 4 + 0 + 1 = 3$, the third one is $6 + 4 + 0 + 1 = 11$, and the other two are right as well. So 6, −4, −2, 1 is just another way to write the same
four pixels. Nothing is lost.

Then forget the last number, the part of the fastest wave. What is left is 2, 4, 10, 8. Every pixel is wrong by 1, but the shape is still there: dark
on the left, bright on the right.

![Four patterns with their amounts, and their sum](images/recipe.svg)

**What to look at:** the grey lines are the waves, the bars are their values at the four places. Add the four bars of one place, and you have the
pixel.

**In symbols.** For a list of $N$ numbers ($N$ even), wave number $k$ makes $k$ full turns on the $N$ places:

```math
x_t = a_0 + \sum_{k=1}^{N/2} \left( a_k \cos \frac{2 \pi k t}{N} + b_k \sin \frac{2 \pi k t}{N} \right)
\qquad\qquad
a_k = \frac{x \cdot c_k}{c_k \cdot c_k}
```

"The signal is its mean plus a sum of waves, and the weight of each wave is the projection of the signal on it." Here $c_k$ is the list of the $N$
cosine values of wave $k$. For $b_k$ take the sine values. In the example $N = 4$, $a_0 = 6$, $a_1 = -4$, $b_1 = -2$ and $a_2 = 1$. The list of all
weights is the **Fourier transform** of the signal (in full: the *discrete* Fourier transform, DFT).

A cosine and a sine with the same $k$ are together one wave ([Waves](#waves)). Their arrows stand at a right angle, so by Pythagoras its amplitude is
$\sqrt{a_k^2 + b_k^2}$. We call this the **height** of wave $k$. For the slow wave of our pixels it is $\sqrt{16 + 4} = 4.5$.

Libraries return [complex numbers](../geometry/README.md#rotations-and-complex-numbers) and leave out the division. For our pixels they are 24,
$-8 + 4j$, 4 and $-8 - 4j$. The first and the third one divided by $N$ are 6 and 1. The second one divided by $N/2$ is $-4 + 2j$: the cosine weight
−4, and the sine weight −2 with the opposite sign. The fourth one is the mirror image of the second and says nothing new.

**Why it is true** that this works for every list of $N$ numbers. (We take an even $N$. For an odd one the last wave is number $(N - 1) / 2$, and the
proof is the same.)

1. *Different patterns are at a right angle: their dot product is 0.* In the example you can check all six pairs by hand, for instance
   $1 \cdot 1 + 0 \cdot (-1) + (-1) \cdot 1 + 0 \cdot (-1) = 0$. In general, take two arrows of length 1 at the angles $\alpha + \beta$ and
   $\alpha - \beta$ ("alpha" and "beta"). As in [Waves](#waves), their sum has the direction $\alpha$ and the length $2 \cos \beta$. (If $\cos \beta$
   is negative, it points the other way.) The shadows say: $\cos(\alpha + \beta) + \cos(\alpha - \beta) = 2 \cos \alpha \cos \beta$. So the product of
   two waves with $k$ and $m$ turns is half the sum of two waves with $k + m$ and $k - m$ turns. For different $k$ and $m$ up to $N/2$ these are whole
   turns, never 0 and always fewer than $N$. So each of the two adds up to 0 over the whole list, and the dot product is 0. The same works with sines.
   (A cosine and a sine with the same $k$ give a sine with $2k$ turns, which adds up to 0, and a sine with 0 turns, which is 0 everywhere.)
2. *N patterns at right angles are enough.* There are exactly $N$ of them: the flat one, the fastest one (its sine is 0 at every place), and a cosine
   and a sine for each $k$ between them. Subtract from the signal its part along each pattern. The rest is at a right angle to all $N$ patterns. If it
   were not 0, we would have $N + 1$ vectors at right angles. Such vectors are independent. Take one of them: a mix of the others has the dot product
   0 with it, but its dot product with itself is not 0. So the mix is another vector. But in a space of $N$ dimensions there is no room for $N + 1$
   independent vectors ([Independence and rank](../matrices/README.md#independence-and-rank)). So the rest is 0, and the signal *is* the sum of its
   parts.

This is a complete proof for lists, and a computer has only lists. For smooth curves you need infinitely many waves, and the theorem needs some
conditions on the curve. We do not prove that here.

**What does it cost to leave out a wave?** Exactly its own size. The error is the wave itself, so the mean squared error (MSE) is the mean of its
squares. Without 1, −1, 1, −1 it is 1. Without 0, −2, 0, 2 it would be $(0 + 4 + 0 + 4) / 4 = 2$. If you leave out both, it is $1 + 2 = 3$, because
right angles mean Pythagoras. So leave out the smallest waves first. JPEG does this with blocks of 8 × 8 pixels. In photos the fast waves are small,
and most of them are rounded to 0. The error of a picture is often given in **decibels** (dB), ten times the base-10
[logarithm](../exponents_logs/README.md#logarithms) of a ratio:

$$\text{PSNR} = 10 \log_{10} \frac{255^2}{\text{MSE}}$$

This is the *peak signal-to-noise ratio*, and 255 is the largest possible brightness. An MSE of 1 gives 48 dB, 10 gives 38 dB, 100 gives 28 dB. Higher
is better, and 10 dB less means ten times the squared error.

**Back to the question.** A smaller copy with a lower quality has lost its fast waves: fine lines and sharp edges. The slow waves are the large bright
and dark areas, and they are almost the same. The hash PDQ shrinks every picture to 64 × 64 pixels, takes 16 × 16 of the slowest waves, and writes one
bit for each: is its weight above the median, the middle one of all 256? A [cryptographic hash](../number_theory/README.md#hash-functions) is the
opposite: change one bit of the file, and about half of the hash changes.

![A picture, a rough smaller copy and another picture, each with its 256 bits](images/fingerprint.svg)

**What to look at:** the copy was saved so roughly that 94% of its wave weights became 0. You can see it at the edges of the mountain. But only 8 of
the 256 bits are different. For another picture it is 138, about half, as if you had tossed coins. (The pictures are made of formulas, and the hash is
a short copy of PDQ: `picture.hpp`.)

JPEG and PDQ use a close relative, the **discrete cosine transform** (DCT). It takes only cosines, with 0, ½, 1, 1½, … turns. The reason is the
border. Fourier waves repeat after $N$ places, so for the row 0, 1, …, 7 they must also copy the jump from 7 back to 0. That needs all of them, with
the heights 2.6, 1.4, 1.1 and 0.5. For the cosines with half turns, one wave does almost all the work: 3.2, then 0.3 and 0.1.

**The fast way.** In the small example you can share work. First add and subtract in pairs: $3 + 11 = 14$, $3 + 7 = 10$, $3 - 11 = -8$, $3 - 7 = -4$.
Then $14 + 10 = 24$ and $14 - 10 = 4$. Now divide: $24/4 = 6$, $-8/2 = -4$, $-4/2 = -2$, $4/4 = 1$. These are 6 additions and subtractions. One
pattern after the other needs 8. That is not much of a gain, but it grows. Split a longer list into its even and its odd places, again and again, and
you have the **fast Fourier transform** (FFT). (This is easiest if $N$ is a power of two.) Putting the halves together costs about $N$ steps per
round, and there are $\log_2 N$ rounds, as in [merge sort](../complexity/README.md#sorting-and-merging). So it needs about $N \log_2 N$ steps instead
of $N^2$: for a million numbers 20 million instead of a million million.

*And what has it to do with convolution?* A filter adds up moved copies of a wave, and the sum of such copies is one wave with the same period
([Waves](#waves)). So **a wave that goes into a filter comes out as the same wave**, only smaller or larger, and a bit moved. The filter
$\frac{1}{4}, \frac{1}{2}, \frac{1}{4}$ leaves the flat pattern as it is and turns the fastest wave into
$\frac{1}{4} - \frac{1}{2} + \frac{1}{4} = 0$. Smoothing means: remove the fast waves. So a long convolution can be done in three steps: take both
lists apart, multiply wave by wave, and add up again. (Multiply the complex numbers of the libraries. The one of the filter says how much the filter
stretches this wave and how far it moves it. And first put zeros at the end of both lists, because waves start again after $N$ places.)

![Two weeks of noisy traffic, and the height of each wave in it](images/rhythm.svg)

**What to look at:** the program that made the right side knows nothing about days or weeks. Three waves stand out of the noise: a day, a week and
half a week. (The week is not a perfect wave, so it needs a second one.) Together with the mean they are the orange curve.

**Careful.** *"So the FFT makes every convolution faster."* Only for long filters. A filter of width 1,000 on a million numbers costs 1,000 million
products if you slide it, and about 60 million steps with three transforms. But a filter of width 3 costs only 3 million products. That is why
libraries slide small filters, or save products in another way: *Winograd's* trick calculates two results of a filter of width 3 with 4 products
instead of 6.

**Your turn.** Take 5, 1, 1, 1 apart into the four patterns. Then leave out the fastest wave. Which pixels do you get, and what is the PSNR?

<details><summary>Answer</summary>

Flat: $8 / 4 = 2$. The slow wave: $(5 - 1) / 2 = 2$. A quarter later: $(1 - 1) / 2 = 0$. The fastest: $(5 - 1 + 1 - 1) / 4 = 1$. Check the first
pixel: $2 + 2 + 0 + 1 = 5$.

Without the fastest wave: 4, 2, 0, 2. Every pixel is wrong by 1, so the MSE is 1 and the PSNR is 48 dB. A single bright pixel needs slow *and* fast
waves. If the fast ones are missing, the pixel gets wider, and weak waves appear around it. You see this in a JPEG around letters.

</details>

**Where it is used.**
[cnn: FFT and Winograd, next to one large matrix product](https://github.com/aman1117/ml/blob/main/cnn/README.md#10-im2col-convolution-as-one-matrix-multiply) ·
[video streaming: did the new encoder make it worse?](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#14-follow-up-questions) ·
[content moderation: 256 bits find a picture again](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#61-hash-matching-exact-and-perceptual-at-76k-lookupss)

---

## Feedback control

**The question.** An autoscaler looks at its dashboard once a minute. 100 servers are needed and 50 are running, so it orders 50. New servers need
more than a minute until they show up. So at the next look the dashboard still says 50. What does the autoscaler do now? And how many servers will
there be in the next ten minutes?

**Small example.** It sees the same gap again, and orders another 50. Follow the numbers. The dashboard always shows the number of one minute ago:

| Minute | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| servers, with the ones that are starting | 50 | 100 | 150 | 150 | 100 | 50 | 50 | 100 |
| the dashboard says | 50 | 50 | 100 | 150 | 150 | 100 | 50 | 50 |
| correction | +50 | +50 | 0 | −50 | −50 | 0 | +50 | +50 |

In minute 6 everything is as in minute 0, so it goes on like this for ever. Every single decision is right for the number that the autoscaler *sees*.
But the number is old, and so the same gap is filled twice.

Now correct only half of the gap: 50, 75, 100, 112.5, 112.5, 106, 100, 97, … It goes too far once (this is called **overshoot**), swings a little and
settles at 100. With a quarter of the gap: 50, 62.5, 75, 84, 91, 95, 97, … It never goes above 100.

![A feedback loop with an old number in it, and the number of servers for three strengths of correction](images/delay.svg)

**What to look at:** the delay is the same for all three curves. Only the size of the correction is different, and the *smallest* one is the first to
stay near the target.

**In symbols.** Let $x_t$ be the number of servers at step $t$, with the ones that are starting. $T$ is the target, $g$ the **gain** (the share of the
gap that is corrected per step) and $d$ the **delay** in steps:

```math
x_{t+1} = x_t + g \, (T - x_{t-d})
```

"The next value is this value plus the share g of the gap that you see, and what you see is d steps old." In the table $T = 100$, $g = 1$ and $d = 1$.
Measure, compare with the target, correct, measure again: this circle is called a **feedback loop**. Here it pushes back towards the target. That is
*negative feedback*. *Positive feedback* pushes further in the same direction:
[popular places](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#12-what-great-looks-like-senior-vs-staff-vs-principal)
are shown more often, get more clicks and become more popular still
([Feedback, growth and epidemics](../stochastic/README.md#feedback-growth-and-epidemics)).

**Why it is true** that the delay makes it swing. Take $d = 1$ and write $e_t = T - x_t$ for the gap. Subtract both sides of the rule from $T$, and
you get $e_{t+1} = e_t - g e_{t-1}$: the next gap is this gap minus the correction.

*Full correction,* $g = 1$. One step later the rule says $e_{t+2} = e_{t+1} - e_t$. Put in $e_{t+1} = e_t - e_{t-1}$, and only $e_{t+2} = -e_{t-1}$ is
left. So after three steps the gap is as large as before, but on the other side. After six steps it is the same again. It can never end.

*Any gain.* Watch one more number, made of two gaps in a row: $Q_t = e_t^2 - e_t e_{t-1} + g e_{t-1}^2$. One step later it is

```math
\begin{aligned}
Q_{t+1} &= (e_t - g \, e_{t-1})^2 - (e_t - g \, e_{t-1}) \, e_t + g \, e_t^2 \\
&= g \, e_t^2 - g \, e_t e_{t-1} + g^2 e_{t-1}^2 = g \, Q_t
\end{aligned}
```

Every step multiplies $Q$ by $g$. (In the table $Q$ is 2,500 in every minute.) For $g > \frac{1}{4}$ you can also write it with two squares,
$Q_t = (e_t - \frac{1}{2} e_{t-1})^2 + (g - \frac{1}{4}) e_{t-1}^2$, so $Q$ is small only if both gaps are small. Now read it: with $g$ below 1, $Q$
shrinks to 0, and the gaps with it. With $g = 1$ it stays, and the loop swings for ever. With $g$ above 1 it grows, and the swings grow without a
limit.

*A small gain,* $g \le \frac{1}{4}$. Take a positive gap; a negative one is the mirror image. Then every gap is at least half as large as the one
before. At the start both gaps are equal, so it is true. If it is true now, then $e_{t-1} \le 2 e_t$, so the next gap is at least
$e_t - \frac{1}{4} \cdot 2 e_t = \frac{1}{2} e_t$, and it is true again ([Induction](../logic_proof/README.md#induction)). So the gap never changes
its side: there is no swing at all. And the gap goes to 0. The older gap is never the smaller one, so every step takes away at least the share $g$ of
the gap now.

**Longer delays need smaller steps.** The two limits for other delays:

| Delay $d$, in steps | 0 | 1 | 2 | 5 | 10 |
|---|---|---|---|---|---|
| no overshoot up to $g = \frac{d^d}{(d+1)^{d+1}}$ | 1 | 0.25 | 0.15 | 0.067 | 0.035 |
| settles below $g = 2 \cos \frac{\pi d}{2d + 1}$ | 2 | 1 | 0.62 | 0.28 | 0.15 |

The first limit follows as above. Say that every gap so far is at least $\frac{d}{d+1}$ of the one before. Then the gap from $d$ steps ago is at most
$\left( \frac{d+1}{d} \right)^d$ times the gap now. The correction is $g$ times that. With $g$ up to the limit, this is at most $\frac{1}{d+1}$ of the
gap now. So at least $\frac{d}{d+1}$ is left, and the statement is true again. (For $d = 0$, read $0^0$ as 1.) Two theorems say the rest. Above the
first limit the loop always overshoots (Ladas, Philos and Sficas, 1989). And it settles if the gain is below the second limit, and only then (Levin
and May, 1976). We tested both with a program, but do not prove them here.

A rule that is easy to remember, and safe for every delay from one step on: keep gain times delay at or below one quarter, and the loop is calm. (The
first limit times $d$ is $(1 - \frac{1}{n})^n$ with $n = d + 1$. This grows from 0.25 towards $1/e = 0.37$, see
[The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm).) And a loop near the second limit swings once in $4d + 2$ steps: 6
in our table, and a little more than four times the delay if the delay is long. So if a graph goes up and down every 20 minutes, look for a delay of
about 5 minutes.

**Three cures.**

1. *Take smaller steps.* This is called **damping**. A video service that moves its traffic to
   [the better of two networks](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#12-what-great-looks-like-senior-vs-staff-vs-principal)
   moves only a part of it each time. A taxi app
   [smooths its prices](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#64-surge-pricing-from-streams).
2. *Wait until you see the result.* The pause between two decisions, the **cool-down**, must be longer than the whole delay: the start of a server
   plus the age of the numbers.
3. *Count what you have already ordered.* 50 running plus 50 starting is 100, so there is no gap, and the delay is gone from the loop. A navigation
   system counts the drivers whom it has already sent to a detour.

Try them: `./run signals/control_loop --gain 0.25`, or with `--wait`, or with `--count-orders`.

The autoscaler of Kubernetes has some caution built in, too. By default it ignores differences of up to 10%. And before it removes anything, it takes
the highest number that it wanted in the last 5 minutes.

**One limit or two?** A news feed handles accounts with more than 1,000,000 followers
[in a special way](https://github.com/aman1117/system-design/blob/main/interviews/05-news-feed.md#61-fan-out-on-write-on-read-or-hybrid-and-where-exactly-the-line-is).
One account has, in thousands, 990, 1003, 996, 1001, 998, 1004, 985. With the single limit 1,000 it is switched 6 times. With two limits, "on at
1,000, off at 800", it is switched once. This is called **hysteresis**: between the limits, the state depends on where you came from. Why it helps:
between "on" and "off" the number has to travel the whole distance of 200, and a number that only moves by ± 15 around 1,000 never gets there.

![A number that crosses a limit again and again, with one limit and with two](images/hysteresis.svg)

**What to look at:** the orange bars show when the switch is on. One limit gives many short pieces. Two limits give one long piece.

**How do you find a limit that nobody tells you?** A sender does not know how fast the line is. So it adds a little as long as all goes well, and when
packets get lost it halves its speed. This is **additive increase, multiplicative decrease** (AIMD). Classic TCP adds one packet per round trip. A
database can find out in the same way
[how many queries at once](https://github.com/aman1117/system-design/blob/main/interviews/02-rate-limiter.md#variants-to-practice) it can take. The
surprise is that AIMD is also *fair*. Two senders start with 80 and 20 on a line of 100. Both add 10 per step, and both halve when the total is above
100:

| | Start | After 1 cut | 2 cuts | 3 cuts | 4 cuts |
|---|---|---|---|---|---|
| sender 1 | 80 | 45 | 37.5 | 33.75 | 31.9 |
| sender 2 | 20 | 15 | 22.5 | 26.25 | 28.1 |
| difference | 60 | 30 | 15 | 7.5 | 3.75 |

Follow the first two cuts by hand. 80 and 20 are 100 together, not above it, so both add: 90 and 30. That is 120 and too much, so both halve: 45 and
15. Now they can add three times, up to 75 and 45, and then they halve again.

Adding the same to both does not change the difference. Halving both halves it. So after $n$ cuts it is $60 / 2^n$. The two speeds come as close as
you like, although the senders never talk to each other. (Chiu and Jain showed this in 1989. It needs the same rhythm for both: a TCP connection with
longer round trips adds less often and gets less.) If the senders *multiplied* their speeds when all goes well, 80 and 20 would stay 4 to 1 for ever.

![Two senders over time, and the same path in a plane with a fair line](images/share.svg)

**What to look at:** on the right, adding moves the point along a diagonal, parallel to the fair line. Halving moves it straight towards the corner
$(0, 0)$, and so closer to the fair line.

**A gap that never closes.** Again 100 servers are needed, but now 10 of them crash every minute. The autoscaler orders half of the gap, this time
without a delay. The fleet settles where orders and crashes are equal: half of the gap is 10, so the gap is 20, and the fleet stays at 80 for ever.
The cure is a second part, a share of the [running total](../sequences_sums/README.md#differences-and-running-totals) of all gaps so far. If the loop
settles, this total no longer changes, and that is only possible when the gap is 0. With a tenth of the total added to each order, the fleet falls to
85 and then comes back to 100. The first part is *proportional* to the gap, the second one is an *integral* (a running total). So this is called a
**PI controller**. It also makes the budget of an advertisement last until the evening.

**Careful.** *"Let us look every 10 seconds instead of every minute, then we react faster."* The data are still a minute old. So the delay is now 6
steps instead of 1. With a gain of 0.5 the loop was fine (the limit was 1). Now the limit is 0.24, and it explodes. If you look more often, you must
correct less each time.

**Your turn.** An autoscaler adds one server when the average CPU load is above 70%. It removes one when the load is below 60%. Now 4 servers run at
72%. What will happen? Which lower limit would work?

<details><summary>Answer</summary>

The work is $4 \cdot 72 = 288$ points. On 5 servers this is $288 / 5 = 57.6$ percent each, below 60%. So the autoscaler removes the new server, the
load is 72% again, and so on for ever.

The step from 4 to 5 servers alone moves the load from 70% to $70 \cdot 4 / 5 = 56$ percent. The lower limit must be below that, for example 50%. The
distance between the two limits must be larger than the noise *and* larger than the effect of your own action.

</details>

**Where it is used.**
[cluster scheduler: three autoscalers that must not fight](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#7-scaling-and-evolution) ·
[maps: every driver gets the same detour](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#63-eta-from-live-probe-data) ·
[networking: a sender looks for the speed of the line](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) ·
[ticket booking: how many people per second may enter](https://github.com/aman1117/system-design/blob/main/interviews/14-ticket-booking.md#61-the-virtual-waiting-room-admission-control-and-fairness) ·
[ad serving: a PI controller spends a budget](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#64-budget-pacing-across-a-distributed-fleet)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "A large result means that the filter found its pattern." | With (1, 2, 1), flat grey 8, 8, 8 gives 32 and one bright pixel gives 10. | Use weights that add up to 0. |
| "A CNN does not care where the object is." | With a step of 2, a move by 1 gives a different list. | Filters move along. Only a maximum or an average over all places forgets the place. |
| "Two waves together swing twice as much." | 12 hours apart they cancel. | The phase decides: anything between 0 and 2 times. |
| "1,002 instead of 1,000 is a small error." | As an angle it is a third of a turn. | Only the rest after the last full turn counts. |
| "The FFT makes every convolution faster." | A filter of width 3 on a million numbers: about 20 times as many steps as sliding. | It pays for long filters. |
| "A faster reaction makes a system calmer." | A full correction with old numbers never settles. | The older the numbers, the smaller the steps. |
| "One limit is enough." | Seven measurements near the limit switch it 6 times. | Two limits, further apart than the noise and than the effect of your own action. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* The filter (−1, 1) slides over 3, 3, 10, 10. The first two results are $-3 + 3 = 0$ and $-3 + 10 = 7$. The third one
is … .

<details><summary>Answer</summary>

$-10 + 10 = 0$. The filter reports the jump from 3 to 10, and nothing else.

</details>

**2.** *(Finish the last two steps.)* In RoPE, one pair of numbers turns by 0.05 radians per token. A full turn is 6.28 radians. So a full turn takes
… tokens, and in a text of 1,000 tokens the pair makes … turns.

<details><summary>Answer</summary>

$6.28 / 0.05 = 126$ tokens, and $1000 / 126 = 8$ turns.

</details>

**3.** A team replaces a filter of 5 × 5 weights by two filters of 3 × 3 in a row. How many weights are saved? Does the network still see as much?
What must stand between the two filters?

<details><summary>Answer</summary>

$2 \cdot 9 = 18$ instead of 25 weights, 28% fewer. The view is the same: $3 + 2 = 5$ in each direction. Between them stands a bend such as ReLU.
Without it, the two filters together are only one filter of 5 × 5, and you can't even build every 5 × 5 filter in this way.

</details>

**4.** A browser loads a page over six connections, each with a window of 10 packets (so many may be on their way at once). Another browser uses one
connection with a window of 60. One packet gets lost, and the connection that lost it halves its window. How much of the total window is left in each
case?

<details><summary>Answer</summary>

Six connections: $50 + 5 = 55$ of 60, that is $\frac{11}{12}$ or 92%. One connection: 30 of 60, 50%. A single loss hurts a single large window much
more (in [an exercise in networking](https://github.com/aman1117/system-design/blob/main/networking/README.md#21-exercises) you can measure it).

</details>

**5.** Service A takes 1 or 2 ms, each with probability 1/2. Then service B takes 1, 2 or 3 ms, each with probability 1/3, independently of A. How
likely is each total time? Which operation of this module is it?

<details><summary>Answer</summary>

Each of the 6 pairs has the probability $\frac{1}{2} \cdot \frac{1}{3} = \frac{1}{6}$
([Independence and when it fails](../probability/README.md#independence-and-when-it-fails)). One pair gives 2 ms, two pairs give 3 ms, two give 4 ms
and one gives 5 ms: $\frac{1}{6}, \frac{2}{6}, \frac{2}{6}, \frac{1}{6}$. You added products over all pairs with the same *sum*. That is the
convolution of the two lists of probabilities.

</details>

**6.** You have one number per hour and want to remove the daily rhythm with a moving average. How wide must the window be? What does the same window
do to a rhythm of 8 hours? And to one of 36 hours?

<details><summary>Answer</summary>

24 numbers. Then the window always holds one full turn of the daily wave, and its average is 0. A wave of 8 hours makes 3 full turns inside, so it
disappears as well. A wave of 36 hours makes only two thirds of a turn. It does not disappear, it only gets smaller. (A program says that 41% of its
height is left.)

</details>

**7.** The old video encoder reached a PSNR of 40 dB, the new one reaches 37 dB with files of the same size. How much larger is the mean squared
error?

<details><summary>Answer</summary>

3 dB is a factor of $10^{3/10} = 2$ ([Logarithms](../exponents_logs/README.md#logarithms)). The squared error has doubled, so the typical error of a
pixel is $\sqrt{2} = 1.4$ times as large.

</details>

**8.** The numbers on a dashboard are 2 minutes old. A controller acts every 30 seconds and corrects half of the gap each time. Will it settle? Name
three ways to repair it.

<details><summary>Answer</summary>

The delay is 4 steps. The limit is $2 \cos \frac{4 \pi}{9} = 0.35$, so with 0.5 it explodes. Correct less: 0.08 per step is calm. Or act only once in
5 steps, when the result of the last action is visible. Or add what you have already changed to the number on the dashboard.

</details>

**9.** Two senders have the speeds 90 and 10. Each one adds 5 per step, and both halve when the total is above 100. After how many cuts is the
difference below 1? Does it help to add faster?

<details><summary>Answer</summary>

Every cut halves the difference of 80. We need $80 / 2^n < 1$, so $n > \log_2 80 = 6.3$: 7 cuts. Adding faster does not change the number of cuts. But
the cuts come sooner, so it takes less time.

</details>

**10.** A log file is stored in blocks, and new lines are sometimes inserted near the start. Which rule keeps most of the old blocks? (a) A new block
after every 10,000 lines. (b) A new block at the first line of every day.

<details><summary>Answer</summary>

(b). Whether a line starts a new day depends on the line and the one before it, not on its distance from the start. So the cuts move along with the
text (equivariant), and only the block with the insertion changes. With (a), all blocks after the insertion change.

</details>

**11.** *(Explain it.)* A colleague says: "Our autoscaler swings up and down. It should look more often." Answer in three sentences.

<details><summary>One possible answer</summary>

Looking more often does not make the data newer, so the autoscaler will correct the same gap even more often before it sees the first effect. The
swings will get larger, not smaller. It should correct less per look, or wait until its last order is visible, or count the servers that are still
starting.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What does a convolution layer calculate, and what is the difference between convolution and cross-correlation?</summary>

It slides a small list of weights over the input. At every place it multiplies the weights with the numbers under them and adds up. In mathematics, a
convolution reads one of the two lists backwards; without that it is a cross-correlation. Libraries calculate the cross-correlation. For learning it
does not matter, because the network simply learns the weights in the other order.

</details>

<details><summary>2. Why do networks use three filters of 3 × 3 instead of one of 7 × 7?</summary>

Both see 7 × 7 pixels, because every further filter adds its width minus 1: $3 + 2 + 2$. The three small ones need 27 weights instead of 49, and there
is room for two more bends. The price: they cannot copy every possible 7 × 7 filter, and the middle of the view counts more than the border.

</details>

<details><summary>3. Equivariant or invariant: what is the difference, and where does a CNN get each one?</summary>

Equivariant: move the input, and the output moves in the same way. That comes from using the same weights at every place. Invariant: move the input,
and the output stays the same. That comes from a maximum or an average over all places. A last layer with one weight per place destroys it.

</details>

<details><summary>4. You insert 16 bytes in the middle of a large file. Why does a sync program upload half of the file with one method and a single block with another?</summary>

Fixed blocks are cut by the distance from the start, and after the insertion every later byte has a new distance. Content-defined blocks are cut where
the bytes themselves fulfil a condition, so the cuts move along with the content, and only the block with the insertion is new.

</details>

<details><summary>5. Why does a language model describe a position with many waves and not with one?</summary>

One fast wave tells neighbours apart but repeats after about 6 positions. One slow wave does not repeat, but neighbours look the same. With
wavelengths from 6 to tens of thousands of positions, every position has its own pattern, like the hands of a clock.

</details>

<details><summary>6. Why does a perceptual hash survive a smaller size and a lower quality, but SHA-256 does not?</summary>

A perceptual hash keeps only the slowest waves of the picture, one bit per wave: is its weight above the median? A smaller size and a lower quality
change mostly the fast waves. Then compare the number of different bits with a limit, for PDQ 31 of 256. SHA-256 is made so that one changed bit of
the file changes about half of the hash.

</details>

<details><summary>7. What has the Fourier transform to do with convolution, and when is it worth it?</summary>

A filter turns a wave into the same wave, only smaller or larger and a bit moved. So in terms of waves a convolution is one multiplication per wave.
With the FFT the whole job costs about $N \log N$ steps, whatever the length of the filter. This pays for long filters. For filters of 3 × 3, sliding
or Winograd's trick is faster.

</details>

<details><summary>8. The number of your servers goes up and down every 20 minutes, although the traffic is constant. What do you check, and what do you change?</summary>

I look for a delay of about a quarter of that, 5 minutes: the start time of servers plus the age of the metrics. Then the loop probably corrects the
same gap several times. I would count servers that are still starting, make the cool-down longer than this delay, and correct only a part of the gap.
I would also check whether two autoscalers work against each other.

</details>

<details><summary>9. Why does TCP add a little but cut by half?</summary>

It does not know the speed of the line, so it has to try. Too fast is worse than too slow, because everybody loses packets. So it goes up carefully
and down quickly. The combination is also fair: adding the same keeps the difference between two connections, halving halves it, so the two come
closer and closer. (CUBIC, the default in Linux, Windows and Apple systems today, goes up along a curve and cuts to 70%.)

</details>

<details><summary>10. What is hysteresis, and how far apart should the two limits be?</summary>

Two limits instead of one: switch on above the upper one, switch off below the lower one, and keep the state between them. The distance must be larger
than the noise of the signal, and larger than the change that your own action causes. If one more server moves the load from 70% to 56%, the lower
limit must be below 56%.

</details>

## Resources

- [Image Kernels, explained visually](https://setosa.io/ev/image-kernels/): choose a filter of 3 × 3 weights, move over a photo, and see every
  product.
- [3Blue1Brown: But what is a convolution?](https://www.youtube.com/watch?v=KuXjwB4LzSA): dice, whole numbers, pictures and the FFT, all with the same
  sum.
- [An Interactive Introduction to Fourier Transforms](https://www.jezzamon.com/fourier/): draw a line and watch it being rebuilt from waves, without a
  formula.
- [Computing Receptive Fields of Convolutional Neural Networks](https://distill.pub/2019/computing-receptive-fields/): the full formula with steps and
  padding, for real networks.
- [Åström and Murray: Feedback Systems](https://fbswiki.org/wiki/index.php/Feedback_Systems:_An_Introduction_for_Scientists_and_Engineers): a free
  textbook on control. Its first chapter shows feedback in machines, computers and nature.
- Next in this repo: [Decisions](../decisions/README.md).
