# Geometry

How far is it from Paris to Vancouver? Who is the nearest driver? Which of a billion vectors is closest to my question? These are all questions about
space. This module starts with one arrow and one angle. It ends with the indexes that answer "what is near me?", for maps and for language models.

**After this module** you can turn degrees into kilometres, explain why LLaMA turns its queries and keys, make one sortable key out of two
coordinates, and say exactly when a search for the nearest neighbour may stop.

**Before you start:** you need the length of a vector ([Length and distance](../vectors/README.md#length-and-distance)), the dot product and its link
to the angle ([Angles and cosine similarity](../vectors/README.md#angles-and-cosine-similarity)), and binary numbers for the fourth lesson
([Binary, hexadecimal and other bases](../number_theory/README.md#binary-hexadecimal-and-other-bases)). Quick test: if "the arrow (3, 4) has the
length 5" and "6 is 110 in binary" make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Angles, circles, sine and cosine](#angles-circles-sine-and-cosine) | A driver moves 40 m in the direction 30°. How far east is that, and how far north? |
| [Rotations and complex numbers](#rotations-and-complex-numbers) | How can a language model see that two words are 2 places apart, wherever they stand? |
| [Distances on a map](#distances-on-a-map) | How many degrees are one kilometre? And how far is Paris from Vancouver? |
| [Grids, quadtrees and space-filling curves](#grids-quadtrees-and-space-filling-curves) | How can one sorted list keep the neighbours on a map together? |
| [Shapes: boxes, polygons and hexagons](#shapes-boxes-polygons-and-hexagons) | Is my address inside the delivery zone? And why are map cells often hexagons? |
| [Nearest neighbours](#nearest-neighbours) | How do I find the closest of 100 million vectors without looking at all of them? |

| File | What it shows |
|---|---|
| `map_visual.cpp` | **Step by step in your terminal:** an arrow and its angle, two turned arrows, two cities, a geohash, two curves through a map, a delivery zone, and your nearest neighbour. Choose your own cities and your own place. Press Enter for each step. |
| `curves.cpp` | How many pieces of a sorted list does a square on the map need? Move the square, change its size, and guess before you look. |
| `nearest.cpp` | Two ways to skip most of the points: a few cells that can miss, and a tree that never misses. Give the points 2 numbers each, then 32, and compare. |
| `geo.hpp` | The formulas of this module as small C++ functions. All programs here use them. |
| `examples.hpp` | The shops, cafés and vectors in the pictures. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module geometry`). |
| `geometry_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** take the first three lessons in order, because each one uses the one before. The other three only need a look back now and then.
After each lesson, do its *Your turn* with the text covered, and run the matching step of `./run geometry/map_visual`. Do the
[mixed practice](#mixed-practice) on another day.

---

## Angles, circles, sine and cosine

**The question.** A test program moves drivers over a map. One of them drives 40 m in the direction 30° north of east. The program stores x (metres to
the east) and y (metres to the north). What must it add to each of them? 30° is one third of the way from east to north. So is it one third of 40 m,
about 13 m, to the north?

**Small example.** Take a step of length 1 first. You don't need a calculator for it:

- Draw the step as an arrow, and draw its mirror image below the line to the east. The two arrows have 60° between them, and both have the length 1.
  Connect their tips. The two other angles of this triangle are equal, so they are 60°, too, and all three sides are 1 long. The line to the east cuts
  the new side in half. So the tip is exactly 0.5 to the north.
- Pythagoras gives the rest: $\sqrt{1^2 - 0.5^2} = \sqrt{0.75} \approx 0.866$ to the east.
- The real step is 40 times as long: **34.6 m to the east and 20 m to the north.**

It is half of the 40 m, not a third. The height does not grow evenly with the angle.

![An arrow at 30 degrees with its two shadows, and the sine and cosine curves over two full turns](images/circle.svg)

**What to look at:** left, the blue and the orange line are the two parts of the step. The green arc is the angle, measured along the circle. Right,
the arrow turns on and on. The height (orange) grows fast at first and slowly at the top. After a full turn, everything repeats.

**In symbols.** Take the circle with the radius 1 around $(0, 0)$, the **unit circle**. Start at its right end and walk along it, turning left,
through the angle $\theta$ ("theta"). The point where you arrive is $(\cos\theta, \sin\theta)$. That is what the two words mean: **the cosine is how
far to the right, the sine is how far up.** With another radius $r$, both become $r$ times as long:

```math
x = r \cos\theta \qquad y = r \sin\theta
```

(You may know this from a triangle with a right angle: the cosine is the short side next to the angle divided by the long side, the sine is the other
short side divided by the long side. That is the same, but a triangle only works up to 90°. The circle works for every angle.)

In the example, $r = 40$ m and $\theta = 30^\circ$. The pair $(r, \theta)$ says "how far, and in which direction". These are the **polar coordinates**
of the point.

| Angle | 0° | 30° | 45° | 60° | 90° | 180° | 270° |
|---|---|---|---|---|---|---|---|
| in radians | 0 | π/6 | π/4 | π/3 | π/2 | π | 3π/2 |
| cosine | 1 | 0.866 | 0.707 | 0.5 | 0 | −1 | 0 |
| sine | 0 | 0.5 | 0.707 | 0.866 | 1 | 0 | −1 |

**Radians.** A full turn is 360 degrees, or 2π ≈ 6.28 **radians**. A radian has a simple meaning: it measures the angle by the length of the walk on
the circle with radius 1. So on a circle with radius $r$, the walk is $r \theta$ long. One radian is 57.3°. All C++ functions want radians:
`std::cos(60)` is −0.95, the cosine of 60 *radians*. Write `std::cos(60 * std::numbers::pi / 180)`.

**Back to the angle.** $\arcsin$ ("arc sine") asks "which angle has this sine?": the arc sine of 0.5 is 30°. (150° has the same sine, but the answer
is always between −90° and 90°.) $\arccos$ asks the same for the cosine, and answers from 0° to 180°. For any point $(x, y)$ except $(0, 0)$,
`std::atan2(y, x)` gives the direction, in radians.

**Why it is true.** Four facts carry the whole module.

1. *Pythagoras.* The point is 1 away from the middle, so $\cos^2\theta + \sin^2\theta = 1$. (The short form $\cos^2\theta$ means: take the cosine,
   then square it.)
2. *Symmetry.* One more full turn ends at the same point: $\sin(\theta + 2\pi) = \sin\theta$. Functions that repeat like this are called **periodic**.
   Now walk the other way round. You arrive at the mirror image below: $\cos(-\theta) = \cos\theta$ (an **even** function) and
   $\sin(-\theta) = -\sin\theta$ (an **odd** one). And if you swap "right" and "up", $\theta$ becomes $90^\circ - \theta$: the sine of 30° is the
   cosine of 60°.
3. *The difference formula.*

   $$\cos(a - b) = \cos a \cos b + \sin a \sin b$$

   Draw two arrows of length 1 at the angles $a$ and $b$, and calculate their dot product twice. From the lists: multiply in pairs and add. This is
   the right side. From the picture: for arrows of length 1, the dot product is the cosine of the angle between them
   ([Angles and cosine similarity](../vectors/README.md#angles-and-cosine-similarity)), and this angle is $a - b$. (Or $b - a$, or a full turn more or
   less. By fact 2, the cosine is the same.) This is the left side. Test it with 90° and 30°: 0 · 0.866 + 1 · 0.5 = 0.5, the cosine of 60°.
4. *Double angles.* Put $-b$ in place of $b$: $\cos(a + b) = \cos a \cos b - \sin a \sin b$. With two equal angles and fact 1, this gives

   $$\cos 2a = \cos^2 a - \sin^2 a = 1 - 2 \sin^2 a$$

   For the sine, swap "right" and "up" first: $\sin(a + b)$ is the cosine of $(90^\circ - a) - b$. Fact 3 turns this into
   $\sin a \cos b + \cos a \sin b$. So $\sin 2a = 2 \sin a \cos a$.

**Positions as clocks.** The first Transformer tells the model where a token stands by adding a list of sines and cosines. Each pair
$(\sin wp, \cos wp)$ belongs to the position $p$. It is the hand of a clock that starts at the top and turns by $w$ per position. In the dot product
of the positions $p$ and $q$, one clock adds

$$\sin wp \sin wq + \cos wp \cos wq = \cos\big(w (p - q)\big)$$

*Where* the two tokens stand has disappeared. Only their distance is left. Take $w = 10^\circ$. The positions 3 and 5 stand at 30° and 50°, the
positions 103 and 105 at 1,030° and 1,050°. Both times the difference is 20°, and the clock adds 0.94.

![Six clock faces for the positions 3 and 5, and 103 and 105, and a table of dot products with constant diagonals](images/clock_hands.svg)

**What to look at:** in the second row all hands point somewhere else, but the red angles are the same. Right, every diagonal has one colour. After
the one in the middle, the darkest stripe is at the distance 36: after 36 positions the first clock has made 4 full turns and the second one 1, and
both look as if nothing had happened. That is why real models use many different speeds.

**Things that repeat** fit on a circle, too.

- *A day.* A usual model of traffic is $r(t) = \bar{r} \thinspace \big(1 + 0.6 \sin(2\pi t / 1440 - \pi/2)\big)$, with $t$ in minutes and the average
  $\bar{r}$ ("r bar"). A day has 1,440 minutes, so after one day the angle has grown by exactly $2\pi$. At midnight the sine is −1 and the traffic is
  40% of the average. At noon it is 160%. The quiet hours are the time for
  [copying videos to the caches](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#7-netflix-streaming-control-plane-in-the-cloud-bytes-inside-the-isp).
- *A timer.* 2,000 cache keys are written in the same second and live for 20 s. They expire together, are loaded again together, and expire together
  again: a [load spike every 20 s](https://github.com/aman1117/system-design/blob/main/caching/README.md#10-avalanches-cold-starts-and-penetration).
- *A ring.* Consistent hashing bends the range of a hash function into a circle. A key belongs to the next server clockwise
  ([Consistent hashing](../sketches/README.md#consistent-hashing)).

**More shapes from a radius and an angle.** If both grow together, you get a spiral, like the three arms of the training data in
[mlp](https://github.com/aman1117/ml/blob/main/mlp/README.md#2-why-multiple-layers-and-why-non-linearity). A
[radar chart](https://github.com/aman1117/system-design/blob/main/principal/README.md#1-what-system-design-interviews-actually-grade) gives each of
its seven scores its own direction, and the score is the radius. (Don't compare the areas: they change when you change the order of the scores.) And
all points at the distance $r$ from the middle form a circle. With 3 or with 768 numbers per point they form a **sphere**. An embedding of length 1
lives on such a sphere. In a small step it can only move sideways, at a right angle to its own arrow ([Projection](../vectors/README.md#projection)).

**A trick with double angles.** A driver goes $s$ metres in a random direction, so he moves $s \lvert \cos\theta \rvert$ to the east or west. Over a
full turn, $\lvert \cos\theta \rvert$ is $2/\pi \approx 0.64$ on average
([The average of a function](../integrals/README.md#the-average-of-a-function)). For the sine it is the same, because it is the same curve, shifted.
What about the product? $\lvert \sin\theta \cos\theta \rvert = \frac{1}{2} \lvert \sin 2\theta \rvert$, and this is the same curve once more, only
faster and half as high. So its average is $1/\pi \approx 0.32$. These two numbers are all you need to say how often a moving driver changes the map
cell.

**Careful.** *"x is always the cosine."* That depends on where the angle starts. In mathematics, 0° is on the right, and you turn left. A compass, a
clock and most pictures of hash rings start at the top and turn right. There, x is $r \sin\theta$ and y is $r \cos\theta$: on a compass, 90° is east.
Always ask: where is 0, and which way does it turn?

**Your turn.** (a) Another driver goes 50 m in the direction 120° (from east, turning left). What must be added to x and to y? (b) A service has 1,000
requests per second on average and follows the traffic model from above. How many requests per second come at 06:00, and how many at 12:00?

<details><summary>Answer</summary>

(a) 120° is the mirror image of 60° on the other side of north. So the cosine is −0.5 and the sine 0.866: x changes by −25 m (to the west) and y by
43.3 m.

(b) At 06:00, $t = 360$ and the angle is $\pi/2 - \pi/2 = 0$. The sine is 0: 1,000 requests per second. At 12:00 the angle is $\pi - \pi/2 = \pi/2$.
The sine is 1: 1,600 per second.

</details>

**Where it is used.**
[search and geo: how often does a moving driver change the map cell?](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#15-moving-objects-indexing-drivers) ·
[transformer: positions as sines and cosines](https://github.com/aman1117/ml/blob/main/transformer/README.md#2-from-characters-to-vectors-token-and-position-embeddings) ·
[llama: the same formula inside every score](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset) ·
[partitioning: servers and keys on a ring](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#4-consistent-hashing-the-ring-and-virtual-nodes)

---

## Rotations and complex numbers

**The question.** In LLaMA, every token has a query and a key (two vectors), and nobody writes the position into them. Instead, the model *turns*
both, by an angle that grows with the position. Put the same sentence at the positions 0 to 9 and at the positions 1,000 to 1,009, and all attention
scores between its words come out the same. Why does turning do that?

**Small example.** Take one pair of numbers, and a quarter turn (to the left) per position. A quarter turn moves $(x, y)$ to $(-y, x)$: "2 to the
right and 1 up" becomes "2 up and 1 to the left". The query is $q = (2, 1)$ and the key is $k = (1, 4)$:

| Position | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| the query, turned | (2, 1) | (−1, 2) | (−2, −1) | (1, −2) |
| the key, turned | (1, 4) | (−4, 1) | (−1, −4) | (4, −1) |

The score is the dot product of the two:

- query at position 1, key at 2: (−1)(−1) + 2 · (−4) = 1 − 8 = **−7**
- query at position 2, key at 3: (−2) · 4 + (−1)(−1) = −8 + 1 = **−7**
- query at position 1, key at 3: (−1) · 4 + 2 · (−1) = −4 − 2 = **−6**

One place further on, both arrows look different, and the score is the same. It only changes when the *distance* changes.

![Query and key as arrows for three pairs of positions, and a table of all scores](images/quarter_turns.svg)

**What to look at:** the pale arrows are q and k before the turn. In the first two pictures the dark arrows point to different places, but the angle
between them is the same. In the third picture it is not. Right, every diagonal has the same number.

**In symbols.** A turn to the left by any angle $\theta$ moves $(x, y)$ to

```math
\begin{aligned}
x' &= x \cos\theta - y \sin\theta \\
y' &= x \sin\theta + y \cos\theta
\end{aligned}
\qquad\text{or}\qquad
\begin{bmatrix} x' \\ y' \end{bmatrix} = R(\theta) \begin{bmatrix} x \\ y \end{bmatrix}, \quad
R(\theta) = \begin{bmatrix} \cos\theta & -\sin\theta \\ \sin\theta & \cos\theta \end{bmatrix}
```

"New x: x times the cosine minus y times the sine." For 90° the cosine is 0 and the sine is 1, and you get $(-y, x)$. The turn *back* has the minus
sign in the other corner. That is the same table with rows and columns swapped, the
[transpose](../matrices/README.md#transpose-reshape-and-broadcasting): $R(-\theta) = R(\theta)^\top$. In this way `llama`
[turns the gradients back](https://github.com/aman1117/ml/blob/main/llama/README.md#33-backward). (You also get this second table if you write vectors
as rows, as in [Special matrices](../matrices/README.md#special-matrices).)

Turn the query by $m$ steps and the key by $n$ steps, and the score is

```math
\big(R(m\theta)\, q\big) \cdot \big(R(n\theta)\, k\big) = q \cdot \big(R((n - m)\theta)\, k\big)
```

"The same as if the query had not moved and the key had turned by the difference." This method is called **RoPE**, rotary position embedding.

**Why it is true.**

*The turning formula.* A turn moves $(1, 0)$ to $(\cos\theta, \sin\theta)$: that is what the two words mean. It moves $(0, 1)$ to the point a quarter
turn further, $(-\sin\theta, \cos\theta)$. Every arrow is a mix of these two: $x$ times the first plus $y$ times the second. Now turn the whole sheet
of paper. The recipe does not change, only the two ingredients. Write it out, entry by entry, and you have the formula.

![The arrow (2, 1) on squared paper, before and after the paper turns](images/turn.svg)

**What to look at:** the black arrow is "2 blue + 1 orange" before the turn and after it.

*The score.*

1. If you turn the whole sheet, no length changes, and no angle between two arrows. The dot product depends only on the two lengths and the angle
   between them. So it does not change, either.
2. Turns add up: first by $a$, then by $b$ is a turn by $a + b$.
3. The query was turned by $m\theta$, the key by $n\theta$. Now turn the whole sheet *back* by $m\theta$. The score stays the same (step 1). The query
   is back at $q$. The key is now turned by $n\theta - m\theta$ (step 2). This is the right side of the formula. Only the difference $n - m$ is left.

**One number for a point.** Write the point $(x, y)$ as $z = x + jy$. What is $j$? Read it as an instruction: *make a quarter turn to the left*. So
$j$ times 1 is the point $(0, 1)$. Do it twice, and you have made a half turn, which takes 1 to −1:

$$j \cdot j = -1$$

No number on a line can do this. A turn in the plane can. That is all that is "imaginary" about it. Such numbers are called **complex numbers**.
(Engineers and the `llama` module write $j$, mathematicians write $i$.) You calculate as usual and replace $j^2$ by −1:
$j (x + jy) = jx + j^2 y = -y + jx$. This is the quarter turn of the example. And with any angle:

$$(x + jy)(\cos\theta + j \sin\theta) = (x \cos\theta - y \sin\theta) + j (x \sin\theta + y \cos\theta)$$

These are exactly the two lines of the turning formula. So one multiplication does the whole turn. In C++ it is `std::complex<double>`.

**Euler's formula** gives the number $\cos\theta + j \sin\theta$ a short name:

```math
e^{j\theta} = \cos\theta + j \sin\theta
```

What has $e$ to do with a turn? Think of a very small angle $t$, in radians. The point $z$ moves almost straight, at a right angle to its arrow, and
the way is $t$ times as long as the arrow. "At a right angle" means $j$. So the new point is about $z + j t z = (1 + jt) z$. A large turn is many
small ones: multiply $n$ times by $1 + j\theta/n$. For ordinary numbers, $(1 + x/n)^n$ becomes $e^x$ when $n$ grows
([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). So we give the result of these steps the same name,
$e^{j\theta}$.

![One small step at a right angle, and a quarter turn made of 2, 4, 16 and 200 steps](images/euler.svg)

**What to look at:** left, one step. It is a little too long, because it goes straight. Right, more and smaller steps follow the circle better and
better.

Do the steps really end at the exact turn? Let $t = \theta/n$ be the angle that one step should have.

- *The length.* By Pythagoras, one step makes the arrow $\sqrt{1 + t^2}$ times as long. The lesson on $e$ also shows that $1 + x \le e^x$. So
  $1 + t^2 \le e^{t^2}$, and all $n$ steps together make the arrow at most $e^{\theta^2/(2n)}$ times as long.
- *The angle.* In the left picture, the arc is shorter than the red step $t$, but longer than its own sine, which is $t / \sqrt{1 + t^2}$. The root is
  at most $1 + t^2/2$ (square both to see it). And $1 / (1 + u) > 1 - u$, because $(1 + u)(1 - u) = 1 - u^2 < 1$. So the sine is more than
  $t \cdot (1 - t^2/2) = t - t^3/2$. Each step loses less than $t^3/2$, and all of them together less than $\theta^3/(2n^2)$.

When $n$ grows, both mistakes disappear. (For a turn to the right, everything is mirrored.) For a quarter turn in 200 steps, the arrow is 0.6% too
long and the angle 0.002° too small.

So every complex number except 0 can be written as $z = r e^{j\theta}$. Here $r$ is the length of its arrow, called the **size**
$\lvert z \rvert = \sqrt{x^2 + y^2}$, and $\theta$ is its angle. To multiply by $z$ means: stretch by $r$ and turn by $\theta$. So sizes multiply, and
angles add up.

**The mirror image.** $\bar{z} = x - jy$ ("z bar", the **conjugate**) is the point mirrored at the horizontal line. It turns the other way. Multiply
$a + jb$ by the conjugate of $c + jd$, and you get $(ac + bd) + j(bc - ad)$. The part without $j$, the **real part** $\mathrm{Re}(\dots)$, is the dot
product! So write each pair as one complex number, and the score is the real part of this product. The conjugate turns back, turns add up, and the
proof fits in one line:

```math
z_q\, e^{jm\theta} \cdot \overline{z_k\, e^{jn\theta}} = z_q\, \overline{z_k} \cdot e^{j(m - n)\theta}
```

**Many pairs, many speeds.** A head with $d$ numbers has $d/2$ pairs. The whole score is the sum over all pairs, so it sees only the distance, too.
Pair $i$ (counted from 0) turns by $10{,}000^{-2i/d}$ radians per position. The first pair needs 2π ≈ 6.3 positions for a full turn, the last one more
than 50,000 (for $d = 128$). Fast pairs separate close neighbours, but they soon repeat. Slow pairs tell far-away tokens apart: like the second hand
and the hour hand of a clock.

**Turning a picture.** For a half turn the cosine is −1 and the sine is 0, so $(x, y)$ becomes $(-x, -y)$. Both signs change. That is what two mirrors
do: left ↔ right, then top ↔ bottom. So "flip the kernel both ways" and "turn the kernel by 180°" are the same thing. *One* mirror is not a turn: a
mirrored R stays a mirrored R, however you turn it.

![A 3 by 3 kernel, mirrored once and twice, and a stroke behind one and two mirrors](images/mirrors.svg)

**What to look at:** after two mirrors, the 1 and the 9 have changed places. The stroke comes back after two mirrors. After one mirror it leans the
other way. So mirroring is a bad way to make more training data if / and \ are two different classes.

**Careful.** *"A positive angle turns to the left."* Only if y points up. In images and on screens, y counts the rows from the top. There the same
formula turns to the right.

**Your turn.** One pair makes a quarter turn per position. The query is (3, 1), the key is (2, 0). (a) What is the score if the query is at position 0
and the key at 1? (b) And at the positions 5 and 6? (c) What is $j^3$?

<details><summary>Answer</summary>

(a) The key at position 1 is (0, 2). The score is 3 · 0 + 1 · 2 = 2. (b) At position 5 the query has made one full turn and a quarter: (−1, 3). At
position 6 the key has made one full turn and a half: (−2, 0). The score is 2 + 0 = 2, the same, because the distance is 1 both times. (c) Three
quarter turns to the left are one quarter turn to the right: $j^3 = -j$.

</details>

**Where it is used.**
[llama: the turn, with tables and with complex numbers](https://github.com/aman1117/ml/blob/main/llama/README.md#31-the-idea) ·
[llama: the score sees only the distance](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset) ·
[transformer: RoPE next to other ways to write a position](https://github.com/aman1117/ml/blob/main/transformer/README.md#2-from-characters-to-vectors-token-and-position-embeddings) ·
[cnn: a kernel turned by 180°](https://github.com/aman1117/ml/blob/main/cnn/README.md#cross-correlation-vs-convolution) ·
[cnn: which changes of a picture keep its label?](https://github.com/aman1117/ml/blob/main/cnn/README.md#15-data-augmentation)

---

## Distances on a map

**The question.** A user stands in the centre of Paris, at the latitude 48.86° and the longitude 2.35°. You want everything in a square that reaches 1
km in each of the four directions. The database knows only degrees. How many degrees are 1 km to the north? And 1 km to the east: the same number?

(The **latitude** $\varphi$, "phi", says how far north of the equator you are. The **longitude** $\lambda$, "lambda", says how far east of Greenwich
in London. South and west are negative.)

**Small example.**

- *North.* The way around the Earth over both poles is about 40,000 km long, and it is 360°. So one degree of latitude is 40,000 / 360 = 111 km, and 1
  km is 1/111 = **0.0090°**.
- *East.* The way around the Earth along the latitude of Paris is shorter. It is only cos 48.86° = 0.658 times as long as the equator. So one degree
  of longitude is 0.658 · 111 = 73 km, and 1 km is 1/73 = **0.0137°**.

Written in degrees, your square is 1.5 times as wide as high.

![The Earth cut in half with a right-angled triangle to Paris, and one map cell in five cities](images/latitude.svg)

**What to look at:** left, the orange line is the radius of the circle on which Paris turns. It is shorter than the radius of the Earth. Right, the
same cell in degrees gets narrower towards the pole. Its height does not change.

**In symbols.** $R = 6{,}371$ km is the radius of the Earth, and $\Delta\varphi$ ("delta phi") and $\Delta\lambda$ are the differences of latitude and
longitude. There are two formulas.

*For short ways*, up to a few hundred kilometres and not close to a pole, treat the Earth as flat ($\varphi$ is the latitude halfway between the two
places):

```math
d \approx \sqrt{(111.2 \cdot \Delta\varphi)^2 + (111.2 \cdot \cos\varphi \cdot \Delta\lambda)^2} \ \text{ km, with the differences in degrees}
```

*For all ways*, the **haversine formula**:

```math
h = \sin^2 \frac{\Delta\varphi}{2} + \cos\varphi_1 \cos\varphi_2 \sin^2 \frac{\Delta\lambda}{2} \qquad\qquad d = 2 R \arcsin \sqrt{h}
```

"Halve both differences, take the sine, square it. Multiply the east part by both cosines. Add. Then take the root and the arc sine, and multiply by
the diameter of the Earth."

Now with real cities. London is at 51.51° and −0.13°. From Paris that is 2.65° to the north, or 294.7 km, and 2.48° to the west. Halfway, at 50.18°,
the cosine is 0.640, so this is 2.48 · 111.2 · 0.640 = 176.5 km. Pythagoras: $\sqrt{294.7^2 + 176.5^2} = 343.5$ km. The published distance is 344 km.

| From, to | Flat | Haversine | Published |
|---|---|---|---|
| Paris, London | 344 km | 344 km | 344 km |
| Paris, Rome | 1,107 km | 1,105 km | 1,107 km |
| Paris, New York | 6,094 km | 5,837 km | 5,853 km |
| Paris, Vancouver | 9,142 km | 7,923 km | 7,945 km |
| San Francisco, Amsterdam | 10,128 km | 8,772 km | 8,795 km |

(City centres from Wikipedia, published distances from [timeanddate.com](https://www.timeanddate.com/worldclock/distances.html?n=195).) The haversine
formula is at most 0.3% away here, and about 0.6% in the worst case (a short way to the north at the equator). The reason is the shape of the Earth:
it is slightly flat, with a radius of 6,357 km at the poles and 6,378 km at the equator, and the published numbers respect that. The flat formula
fails for long ways.

**Why it is true.**

*One degree to the north.* You walk on a circle with the radius $R$. The walk is $R$ times the angle in radians: 6,371 · π/180 = 111.2 km. (Some texts
use 111.32 km, the value for one degree along the equator.)

*One degree to the east.* Look at the left picture. The point at the angle $\varphi$ on a circle with radius $R$ is $R \cos\varphi$ away from the
axis. This is the radius of your circle when you walk east. So your circle, and every degree of it, is $\cos\varphi$ times as long as at the equator.

*Short ways.* A small piece of a large sphere is almost flat, and north and east are at a right angle. So Pythagoras works. (The haversine formula
agrees: for small angles $\sin x \approx x$, and $2R\sqrt{h}$ turns into the flat formula. See
[Small changes](../derivatives/README.md#small-changes-linear-approximation).)

*All ways.* The shortest way runs along a circle around the *middle* of the Earth, a **great circle**. (We take this as given. Pull a string tight on
a globe, and you see it.) So we need the angle $\delta$ ("delta") between the two places, seen from the middle of the Earth.

1. Take $R$ as the unit of length. A place is $\sin\varphi$ above the plane of the equator and $\cos\varphi$ away from the axis. The longitude is its
   angle around the axis. So its coordinates are $(\cos\varphi \cos\lambda, \ \cos\varphi \sin\lambda, \ \sin\varphi)$.
2. Two places are two arrows of length 1. The cosine of the angle between them is their dot product. Put the terms with the longitudes together, and
   the [difference formula](#angles-circles-sine-and-cosine) makes them short:

   $$\cos\delta = \cos\varphi_1 \cos\varphi_2 \cos\Delta\lambda + \sin\varphi_1 \sin\varphi_2$$

   This is the *spherical law of cosines*.

3. The double angle says $\cos\Delta\lambda = 1 - 2 \sin^2(\Delta\lambda/2)$. Put it in. The terms without the 2 are
   $\cos\varphi_1 \cos\varphi_2 + \sin\varphi_1 \sin\varphi_2 = \cos\Delta\varphi$, and this is $1 - 2 \sin^2(\Delta\varphi/2)$. Together,
   $\cos\delta = 1 - 2h$.
4. For the same reason, $\cos\delta = 1 - 2 \sin^2(\delta/2)$. Compare: $h = \sin^2(\delta/2)$. The angle $\delta$ is at most 180°, so $\delta/2$ is
   at most 90°. There the sine is not negative, and the arc sine gives the angle back: $\delta = 2 \arcsin\sqrt{h}$. The way along the surface is
   $R\delta$.

Why not stop at step 2 and take the angle from its cosine? For close places the cosine is almost 1, and the digits you need are lost. The largest
32-bit number below 1 is 0.99999994, and this cosine already means 2.2 km. So with 32-bit numbers, step 2 knows nothing between 0 and 2.2 km. Two
places 500 m apart come out as 0 m apart, or sometimes as 2.2 km. The haversine formula works with the small numbers themselves.

**Careful.** *"The straight line on the map is the shortest way."* Paris and Vancouver lie on almost the same latitude, so on the map you would fly
straight to the west. The shortest way goes far to the north, over Greenland, and saves 1,200 km.

![The two ways from Paris to Vancouver on a flat map and on a globe](images/globe.svg)

**What to look at:** the orange line is straight on the map and bent on the globe. For the blue one it is the other way round.

A second trap: 179° east and 179° west are only 2° apart. The haversine formula knows that, because the sine repeats. For the flat formula, first
[bring the difference back into the range from −180° to 180°](../number_theory/README.md#remainders-and-modular-arithmetic).

**Three circles find a place.** An app does not show a private address, but it shows "5.0 km away". Ask it from three points of a map: (0, 0), (8, 0)
and (0, 6), and it always says 5. Each answer is a circle:

$$x^2 + y^2 = 25 \qquad (x - 8)^2 + y^2 = 25 \qquad x^2 + (y - 6)^2 = 25$$

Subtract the second from the first. The squares cancel, and only a straight line is left: $16x - 64 = 0$, so $x = 4$. The first minus the third gives
$y = 3$. The secret address is (4, 3). This is called **trilateration**, and it is why apps
[round distances](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#9-security-privacy-and-abuse) near private
places.

**More uses of the same cosine:**

| You want | Formula | Example |
|---|---|---|
| the width of a map cell | width at the equator · cos φ | a [geohash](#grids-quadtrees-and-space-filling-curves) cell with 6 characters: 1,223 m at the equator, 805 m in Paris |
| the width of a map tile on the ground ($2^{\text{zoom}}$ tiles go once around the Earth) | $40{,}075 \text{ km} / 2^{\text{zoom}} \cdot \cos \varphi$ | zoom 14 at 40° north: 2.446 · 0.766 = 1.87 km |
| the surface of a sphere | 4πR² | the Earth: 510 million km². Divided by the 6 · 4¹² S2 cells of level 12 (see below): 5.07 km² per cell |

*Why 4πR²?* Put a paper tube around the equator, as high as the sphere. It is 2πR around and 2R high, so its area is 4πR². Cut tube and sphere into
thin rings at the same heights. At the latitude φ, the ring of the sphere is shorter by the factor cos φ. But its surface is tilted, so it is wider by
the factor 1/cos φ. The two cancel in every ring.

Cells made of degrees shrink to nothing at the poles. Google's **S2** avoids this. It puts the globe into a cube, projects every point from the middle
onto one of the six faces, and divides the faces into squares: each into four, again and again, once per level. (Near the edges of a face the squares
are made larger, because they come out smaller on the globe.) Then the largest and the smallest cells of one level differ only by a factor of about 2.

**Your turn.** (a) Helsinki is at 60.17° north, and the cosine is 0.497. How wide is a geohash cell with 6 characters there? How many degrees of
longitude are 1 km? (b) New York and London are 5,570 km apart. Light in a glass fibre covers about 200 km per millisecond. What is the shortest
possible time for a request and its answer?

<details><summary>Answer</summary>

(a) 1,223 · 0.497 = 608 m, half as wide as at the equator. One degree of longitude is 111.2 · 0.497 = 55.3 km, so 1 km is 1/55.3 = 0.018°. That is
twice as many degrees as to the north.

(b) There and back is 11,140 km. 11,140 / 200 = 56 ms ([Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate)). No server can
be faster than that.

</details>

**Where it is used.**
[search and geo: how tall and how wide is the search box?](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#10-why-near-me-needs-its-own-index) ·
[search and geo: the haversine formula as the last filter](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#11-geohash-a-z-order-curve-you-can-read) ·
[proximity service: a cell of 805 m by 611 m in Paris](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#65-caching-what-is-cacheable) ·
[maps: how many tiles cover a city?](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#64-the-tile-pyramid-and-the-cdn) ·
[latency numbers: the lower limit between two cities](https://github.com/aman1117/system-design/blob/main/interviews/README.md#52-latency-numbers)

---

## Grids, quadtrees and space-filling curves

**The question.** A database keeps its rows sorted by one key. It is fast when the rows you want stand next to each other. But a place has two
coordinates. If you sort by latitude, "near Paris" becomes a band around the whole planet. Can you give every place *one* number, so that neighbours
on the map are neighbours in the list?

**Small example.** Take a tiny map with 4 columns and 4 rows. The cell in the column x = 2 and the row y = 1 needs a number. Write both in binary: x =
10, y = 01. Now take the bits in turn, y first: 0 (y), 1 (x), 1 (y), 0 (x). This gives 0110 = **6**. Do the same for all 16 cells:

| | x = 0 | x = 1 | x = 2 | x = 3 |
|---|---|---|---|---|
| **y = 3** | 10 | 11 | 14 | 15 |
| **y = 2** | 8 | 9 | 12 | 13 |
| **y = 1** | 2 | 3 | **6** | **7** |
| **y = 0** | 0 | 1 | **4** | **5** |

The quarter at the bottom right has the numbers 4, 5, 6, 7. That is one unbroken piece of the sorted list, so one read is enough. It works for each of
the four quarters. Follow the numbers with your finger: you draw a mirrored Z, and four of them form a larger one. (Count the rows from the top, and
it is a normal Z.) So this is called **Z-order**, or Morton order. To take the bits in turn is called *interleaving*.

**In symbols.** Let $x_b$ be the bit number $b$ of $x$, counted from the right and starting at 0. Then

```math
z = \sum_b \left( x_b \cdot 2^{2b} + y_b \cdot 2^{2b+1} \right)
```

"Bit $b$ of x goes to the place $2b$, and bit $b$ of y to the place next to it." For the cell (2, 1) the ones are $x_1$ and $y_0$: $2^2 + 2^1 = 6$.

**A geohash is the same thing for the globe.** Every bit is the answer to one question, and longitude comes first. For Paris (48.86° north, 2.35°
east):

| Question | Answer | Bit |
|---|---|---|
| East of 0°? | yes | 1 |
| North of 0°? | yes | 1 |
| East of 90°? | no | 0 |
| North of 45°? | yes | 1 |
| East of 45°? | no | 0 |

11010 is 26. The geohash alphabet has 32 characters: the digits, and the letters without a, i, l and o. Start counting at 0, and number 26 is **u**.
Five more questions give the next character. The centre of Paris is `u09tvw`, and every place in the same cell has a geohash that starts like this.

**Why it is true** that every quarter of the map, and every quarter of a quarter, is one unbroken piece of the list. The first two bits tell you the
quarter of the map. The next two bits tell you the quarter of that quarter, and so on. So all cells with the same first $2k$ bits (the same *prefix*)
form one square. Their other bits run through everything from 00…0 to 11…1, and nobody else has these numbers. So the numbers of the square have no
gap.

![Three maps: two bits choose a quarter, two more a quarter of it, two more a single cell](images/quadrants.svg)

**What to look at:** follow the cell x = 5, y = 3 of a map with 8 × 8 cells. The more bits you know, the smaller the square, and the shorter the
orange piece of the list below it. A short prefix is a large square.

**A better curve.** A line that visits every cell of a map is called a **space-filling curve**. The Z-order curve is one of them. A square that does
not fit its pattern breaks into several pieces. How many depends on the curve. The **Hilbert curve** also fills one quarter after the other, but it
never jumps.

![The Z-order curve and the Hilbert curve on 64 cells, with the same red square](images/curves.svg)

**What to look at:** both curves start at the green dot. The long orange lines are jumps. The same red square needs 5 reads on the left and 3 on the
right.

*Why does the Hilbert curve never jump?* Build it from small to large. The smallest one visits 4 cells: up, right, down. It starts at the bottom left
and ends at the bottom right. For the next size, put four copies into the quarters: bottom left, top left, top right, bottom right. Mirror the first
copy at one diagonal and the last copy at the other. Now the first one ends directly below the start of the second one, the second one ends next to
the third one, and the third one ends directly above the start of the last one. There is no jump inside a copy and none between two copies. And the
new curve starts at the bottom left and ends at the bottom right again, so you can repeat this as often as you like
([Induction](../logic_proof/README.md#induction)).

*How many pieces does a square with the side q need?* A new piece begins whenever the curve comes into the square. So count how often it crosses the
border, on average over all places where the square can be.

1. Take one step of the curve, for example to the next cell on the right. The border cuts it if the left or the right side of the square lies exactly
   between the two cells. For each side there are $q$ places of the square (higher or lower). Together: $2q$ places.
2. A map with $N$ cells has about $N$ steps. So there are about $2qN$ pairs of a step and a place of the square that cuts it. There are also about $N$
   places, if the map is much larger than the square. Divide: an average square is crossed $2q$ times.
3. The curve comes in as often as it goes out (unless it starts or ends inside). So it comes in $q$ times: **about q pieces for Hilbert.**
4. A jump over $L$ cells (columns plus rows) counts almost like $L$ single steps. (Over $a$ columns and $b$ rows, exactly $2q(a + b) - 2ab$ places cut
   it, as long as both are at most $q$.) How long are the steps of the Z-order curve? In binary, half of all numbers end in 0. Add 1, and only
   this last bit changes. It belongs to x, so the step is 1 long. A quarter of all numbers end in 01, and this becomes 10: y grows by 1 and x falls by
   1, so the step is 2 long. Go on like this, and the next lengths are 2, 4, 4, 8, 8 and so on, each half as frequent as the one before. The average
   length is $\frac12 + \frac12 + \frac14 + \frac14 + \frac18 + \frac18 + \dots = 2$ ([Geometric sums](../sequences_sums/README.md#geometric-sums)).
   So: **almost 2q pieces for Z-order.**

![The lengths of the steps on the Z-order curve, and the average number of key ranges for both curves](images/ranges.svg)

**What to look at:** left, half of all steps are jumps. Right, the measured averages on a map with 256 × 256 cells. Hilbert lies on the line q,
Z-order just below the line 2q. Guess your own case first, then run `./run geometry/curves`.

**Cells that adapt.** A fixed grid has the same cell size for a city and for a desert. A **quadtree** starts with one square and splits it into four
as long as it holds more than, for example, 16 points. At depth $d$ there is room for $4^d$ squares, but only crowded areas go deep. The way down the
tree (which quarter, which quarter of it, …) is the same list of bits as the Z-order number.

![The same 900 points in a fixed grid and in a quadtree](images/quadtree.svg)

**What to look at:** left, one cell has 160 points and 44 cells have none. Right, with fewer cells, no cell has more than 16 points.

**A table is a map, too.** Sort the rows of a table by the mixed bits of two columns with many different values (customer and product), and cut the
list into $N$ files. If every file were an exact square of the map, they would form $\sqrt{N}$ rows and $\sqrt{N}$ columns, and a filter on one column
would hit one row of them: 55 of 3,000 files. Real files begin and end somewhere in the pattern, so it is more. In a simulation it was 114 files for
one column and 78 for the other. Compare: sorted by the customer alone, the filter "customer = 7" opens 1 or 2 files, but the filter "product = 12"
all 3,000. Mixing the bits is good for both and perfect for neither.

**Careful.** Two traps:

- *"Near on the map means near in the list."* Often, but not always. In the small example, the cells (1, 1) and (2, 1) touch, but their numbers are 3
  and 6. At Greenwich, two points 1.4 m apart on both sides of 0° have the geohashes `gcpuzgrb` and `u10hb520`: not even the first character is the
  same. So a search always reads the neighbouring cells, too. The other direction is not safe, either: a jump of the Z-order curve is only one step in
  the list. What you can trust is the prefix. The same first bits mean the same square.
- *"Then sort the cells row by row. A q × q square also needs only q pieces."* True for one cell size. But the key of a real place has very fine rows,
  for example one per metre. Then a square of 1 km needs 1,000 pieces, and you can't change that. On a curve, every larger square of the pattern is
  one piece as well. You choose the cell size *when you search*, and a few cells are enough.

**Your turn.** On a map with 8 × 8 cells: (a) What is the Z-order number of the cell x = 5, y = 3? (b) And of its two neighbours on the left, x = 4
and x = 3? What do you notice?

<details><summary>Answer</summary>

(a) x = 101, y = 011. The bits in turn, y first: 01 10 11 = 27. (b) x = 4 is 100: 01 10 10 = 26. x = 3 is 011: 00 11 11 = 15. The first neighbour is
next to it in the list, the second one is far away. Between x = 3 and x = 4 lies the middle of the map. The cell (3, 3) is the last one of the quarter
at the bottom left. Then the curve jumps down to (4, 0), which has the number 16, and needs ten more steps to (4, 3).

</details>

**Where it is used.**
[search and geo: a geohash, bit by bit](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#11-geohash-a-z-order-curve-you-can-read) ·
[search and geo: Z-order against Hilbert](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#13-s2-h3-and-the-hilbert-curve) ·
[proximity service: which index for places?](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#61-the-spatial-index) ·
[maps: one key names a tile and all tiles inside it](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#4-data-model-and-storage-choice) ·
[lakehouse: one sort order for two columns](https://github.com/aman1117/system-design/blob/main/interviews/34-lakehouse.md#62-layout-partitioning-vs-clustering-data-skipping-and-compaction)

---

## Shapes: boxes, polygons and hexagons

**The question.** A restaurant delivers inside a zone that somebody drew on a map. Your program has the corners of the zone and the position of a
customer. Is the customer inside? A person sees it at once. But how can a program see it, if it only has a list of corners? And there are 100,000
zones.

**Small example.** The zone has the shape of an L, with the corners (0, 0), (6, 0), (6, 2), (2, 2), (2, 5) and (0, 5), in kilometres. Stand at a
point, walk to the right, and count how often you cross the border:

- A = (1, 4): once, at x = 2.
- B = (4, 3): never.
- D = (−1, 0.8): twice, at x = 0 and at x = 6.

A is inside. B and D are outside. **An odd number means inside.** The point C = (7, 1.75) does not even need the walk: all corners have an x between 0
and 6, so x = 7 must be outside.

![An L-shaped zone with four points and their walks to the right, and another zone on a grid of cells](images/inside.svg)

**What to look at:** left, the crosses are the borders you count. Right, a faster way for many customers. In a green cell the answer is always yes, in
a white cell always no. Only in the yellow cells you need the exact test.

**In symbols.** Let the point be $(x, y)$. The edge from $(x_1, y_1)$ to $(x_2, y_2)$ counts if one end is above the point and the other one is not,
and if the place where you cross it is on your right:

```math
(y_1 > y) \ne (y_2 > y) \qquad\text{and}\qquad x < x_1 + \frac{y - y_1}{y_2 - y_1} (x_2 - x_1)
```

"How far up the edge am I, as a share? Go the same share to the side." In C++, each such edge changes the answer once:

```cpp
bool inside = false;
for (std::size_t i = 0, j = n - 1; i < n; j = i++)
    if ((y[i] > py) != (y[j] > py) && px < x[i] + (py - y[i]) / (y[j] - y[i]) * (x[j] - x[i])) inside = !inside;
```

**Why it is true.**

1. Far to the right you are outside, because the zone ends somewhere.
2. Between two crossings you don't touch the border. So you stay on the same side of it.
3. At a crossing you change the side: from inside to outside, or back.
4. Now go back from the far end to your point. Start with "outside" and change once for each crossing. After an odd number of changes you are inside.

One thing we take as given: a closed line that does not cross itself has exactly two sides. (This is the *Jordan curve theorem*.) What if you walk
exactly through a corner? The rule "above, or not above" decides it. If the border goes on from below to above there, only one of the two edges
counts. If it only touches your line from one side, both count or none, and nothing changes. (For a point exactly *on* the border, both answers are
possible.)

**Cheap questions first.** The exact test looks at every corner. So ask something cheaper before:

| Question | Test | Example |
|---|---|---|
| Is a point in a box? | x and y are both in their range | C is not in the box from 0 to 6 and from 0 to 5 |
| Do two boxes overlap? | they overlap in x *and* in y ([Overlapping intervals](../sets_orders/README.md#overlapping-intervals)) | if two boxes overlap only in x, one lies above the other |
| How far is a point from a box? | the gap in x is max(x₀ − x, 0, x − x₁), the same for y, then Pythagoras | from (9, 9) to the box of the zone: gaps 3 and 4, distance 5 |

The last one is right because the closest point of a box has the closest x and the closest y, and the two choices don't disturb each other.

**Cover a circle with cells.** "Everything within r" is a circle, but the index has rectangles. **If a cell is at least r wide and r high, the 3 × 3
cells around you always contain the circle.** You stand somewhere in the middle cell. Going r to the left takes you at most into the next cell, never
through it. The same is true for right, up and down. The price: nine cells have the area 9r², the circle has only πr² = 3.14 r². So you read at least
2.9 times as much as you need. In Paris, with r = 500 m and cells of 805 m by 611 m, it is 5.6 times as much.

![A circle covered with 9, 22 and 69 cells](images/cover.svg)

**What to look at:** smaller cells follow the circle better, so you read less that you don't need. But more cells mean more pieces of the list. The
best size lies in between.

**A circle and a density.** (Why πr²? Cut the disc into thin slices like a cake, and put them side by side, one up, one down. This is almost a
rectangle. It is r high, and half of the way around wide: πr.) If there are ρ ("rho") places per km², a circle holds about πr²ρ of them. In a city
centre with 2,000 places per km², a radius of 2 km gives 25,000 results. In the country, with 1 per km², it gives 13. So turn it around, and choose
the radius from the density: r = √(N / (πρ)) for N results.

**Which shape should a cell have?** Walk once around a shape with n equal corners. You turn by 360° in total, so by 360°/n at each corner, and the
inner angle is 180° − 360°/n. Where the cells of a grid meet, the inner angles must add up to 360°. In a regular triangle they are 60° (6 of them
fit), in a square 90° (4), in a hexagon 120° (3). Pentagons have 108°, and three of them leave a gap. Shapes with more than six corners have more than
120°, and then three don't fit. So there are only these three regular grids.

![Squares and hexagons with their neighbours, rings of hexagons, and three pentagons with a gap](images/hexagons.svg)

**What to look at:** a square has neighbours at two different distances. A hexagon has six neighbours, all equally far away (1 in the picture, that is
√3 times its side).

Hexagons have more to offer:

- *Rings are easy to count.* Ring number $k$ is a large hexagon with $k$ steps along each of its 6 sides, so it has $6k$ cells. With the middle, that
  is $1 + 6 (1 + 2 + \dots + k) = 1 + 3k(k + 1)$: 7 cells for one ring, 19 for two
  ([Adding 1 + 2 + ... + n](../sequences_sums/README.md#adding-1--2----n)).
- *They have the shortest border.* A hexagon with the side $s$ consists of 6 triangles. Its area is $2.6 s^2$ and its border $6s$. So for the area 1,
  the border is 3.72. A square needs 4, a triangle 4.56. This matters for things that move. Someone who goes $s$ metres in a random direction crosses
  $\frac{2}{\pi} s B$ borders on average, where $B$ is the length of all borders per area. (A step crosses a wall if it starts in the strip beside the
  wall that is $s \lvert \cos\theta \rvert$ wide, and the average of $\lvert \cos\theta \rvert$ is $2/\pi$. This is a form of the **Cauchy–Crofton
  formula**.) For squares with the side $c$, $B = 2/c$: each cell has four sides and shares each one with a neighbour. With steps of 40 m and cells of
  500 m this makes 0.10 crossings per step. For hexagons of the same area it is 7% less.

**Why a globe of hexagons has 12 pentagons.** Uber's H3 covers the Earth with hexagons. At each of its 16 sizes, exactly 12 cells are pentagons.
Nobody can avoid them. It follows from **Euler's polyhedron formula**. For every net of lines on a sphere that hangs together,

$$\text{corners} - \text{edges} + \text{faces} = 2$$

(a cube, blown up to a ball, has 8 − 12 + 6 = 2).

1. *Why 2?* Take away edges, one after the other, but only edges between two different faces. Each time, two faces become one: one edge less, one face
   less. The result does not change. And nothing falls apart, because the rest of the way around the face still connects both ends. Go on until there
   is only one face. Now the edges contain no closed loop, because a loop would have an inside and an outside, and that makes two faces. They form a
   [tree](../graphs/README.md#trees), and a tree with $V$ corners has $V - 1$ edges: $V - (V - 1) + 1 = 2$.
2. *Count.* Let there be $P$ pentagons and $H$ hexagons, and three cells at every corner. All cells together have $5P + 6H$ sides. Every edge belongs
   to 2 cells and every corner to 3. So there are $(5P + 6H)/2$ edges and $(5P + 6H)/3$ corners.
3. *Put it in.* Corners minus edges is $-(5P + 6H)/6$. Add the faces, $P + H$. The hexagons cancel, and $P/6 = 2$ is left. So $P = 12$, whatever $H$
   is. A classic football has 12 pentagons and 20 hexagons.

**Lines of equal height.** A shape can also come from a function. All points where $f(x, y)$ has one fixed value form a **contour line** (or *level
set*), as on a hiking map. For $x^2 + y^2$ these are circles. In a
[picture of a loss with two weights](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning), every ring is one
value of the loss.

**Careful.** *"Hexagons are always the better cells."* They don't fit into each other: 7 small hexagons cover a large one only roughly. Four small
squares fill a large square exactly, so squares are better for keys and prefixes. Also, on a globe hexagons can't all be equally large: at each of the
16 sizes of H3, the largest hexagons have up to twice the area of the smallest.

**Your turn.** (a) Is (3, 1) inside the L-shaped zone? Count the crossings to the right, and then to the left. (b) How many hexagons can you reach
with at most 3 steps from cell to cell? (c) A delivery route is 30 km long. How large is the area within 1 km of it?

<details><summary>Answer</summary>

(a) To the right: one border, x = 6. To the left: one border, x = 0. Both are odd: inside. Every direction gives the same answer. (b)
$1 + 3 \cdot 3 \cdot 4 = 37$, with your own cell. (c) A strip of 30 km by 2 km, and a half disc at each end: 60 + π · 1² ≈ 63 km² (if the route is
straight or bends only gently).

</details>

**Where it is used.**
[proximity service: "restaurants that deliver to me"](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#14-follow-up-questions) ·
[search and geo: the 3 × 3 block and its price](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#11-geohash-a-z-order-curve-you-can-read) ·
[search and geo: 110 hexagons and 12 pentagons](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#13-s2-h3-and-the-hilbert-curve) ·
[ride hailing: smooth a price over 7 or 19 cells](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#64-surge-pricing-from-streams) ·
[proximity service: 25,000 places or 13](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#2-back-of-the-envelope-estimates)

---

## Nearest neighbours

**The question.** You have stored 100 million texts as vectors with 768 numbers each: 307 GB. A question comes in, also as a vector, and you want the
closest text. At 100 GB per second, reading everything takes about 3 seconds. You have 10 milliseconds. Which vectors can you leave out, and what do
you risk?

**Small example.** Eight points in two groups. Each group has a centre, the average of its points:

- group 1: (1, 2), (1, 4), (2, 4), (4, 2), with the centre (2, 3)
- group 2: (6, 3), (8, 1), (8, 5), (10, 3), with the centre (8, 3)

Your question is q = (4.5, 4). To save work, compare *squared* distances. The root would not change the order.

1. Compare q with the two centres only: 2.5² + 1² = 7.25 and 3.5² + 1² = 13.25. Group 1 is closer. Open only this group.
2. The best point in it is (4, 2), with 0.5² + 2² = 4.25.
3. Now look into group 2, just to check. The point (6, 3) has 1.5² + 1² = **3.25**. It is closer!

The fast answer was wrong. The nearest point was just across the border between the two groups.

**In symbols.** With the centres $c_1, \dots, c_K$, a point $x$ belongs to the group

```math
j(x) = \underset{j}{\mathrm{argmin}} \ \lVert x - c_j \rVert
```

"the number $j$ of the closest centre" ([Max, min and argmax](../notation/README.md#max-min-and-argmax)). All places with the same closest centre form
a **Voronoi cell**. An index of this kind is called **IVF** ("inverted file"): one list of vectors per centre. A search opens the lists of the
`nprobe` closest centres. With $n$ vectors in $K$ lists of about the same length, this costs $K + \text{nprobe} \cdot n/K$ comparisons. For 100
million vectors, 10,000 lists and 10 opened lists, that is 10,000 + 100,000. So you skip 99.9% of the work.

![Voronoi cells with a query near a border, and a walk from cell to cell](images/voronoi.svg)

**What to look at:** left, the query lies in the blue cell, but its nearest point (green) lies next door. So a search opens more than one cell. Right,
another idea: start anywhere and walk from neighbour to neighbour.

**Why it is true.**

*The borders between cells are straight.* The point $x$ is equally far from $a$ and $b$ if $\lVert x - a \rVert^2 = \lVert x - b \rVert^2$. Multiply
out both sides. The term $x \cdot x$ appears on both and cancels:

$$2 (b - a) \cdot x = b \cdot b - a \cdot a$$

This has no squares of $x$ any more, so it is a straight line. (For points with three numbers it is a plane, with more a *hyperplane*.) In the
example, $a = (2, 3)$ and $b = (8, 3)$: $12 x_1 = 73 - 13$. The border is the line $x_1 = 5$, halfway between the two centres.

*Walking finds the closest centre.* You stand at the centre $p$, and $p$ is not the closest one to $q$.

1. Go straight from $p$ to $q$. You start in the cell of $p$ and end in another cell. So you must leave your cell, through a border with some
   neighbour $p'$.
2. This border is a part of the line (or plane) halfway between $p$ and $p'$. A straight way can cross it only once. So $q$ lies on the other side: it
   is closer to $p'$ than to $p$.
3. So as long as you are not at the closest centre, at least one neighbour is closer. Go to the closest of them. The distance gets smaller with every
   step, so you never come back to a place. There are only finitely many places, so the walk ends, and it can only end at the closest one.

This is the idea of graph indexes such as **HNSW**. But with 768 numbers, a point has far too many neighbours, so each point keeps only $M$ links, for
example 16. Then step 3 is no longer sure, and the walk can get stuck. Three things help:

- The search remembers the `ef` best points it has seen, not only one, and continues from all of them.
- The links go in different directions. A new link is kept only if its point is closer to you than to every neighbour that you already keep (the
  **relative neighbourhood rule**). Otherwise a crowd would take all the links. DiskANN weakens this rule with a number α > 1: a point is left out
  only if a kept neighbour is at least α times closer to it than you are. So more long links stay, and the walk needs fewer steps.
- There are upper layers with fewer points and longer links. The walk starts there with large steps and goes down when it comes near: first the
  motorway, then the small streets.

*Where do the centres come from?* From **k-means**. Start with any $K$ centres and repeat two steps: (1) every point goes to the closest centre, (2)
every centre moves to the average of its points. (A centre without points stays where it is.)

![Four pictures of k-means: a bad start, two rounds, and the end](images/k_means.svg)

**What to look at:** all three centres start close together, at the top. The number below each picture is the total of all squared distances between
the points and their centres. It never goes up.

Why? In step 1 every point takes the smallest distance it can get. In step 2 every group takes the centre with the smallest total of squares, and that
is the average ([Variance](../expectation/README.md#variance)). There are only finitely many ways to form groups, so the total can't fall forever. And
when it stays the same, no centre has moved, because a group has only one best centre. So the process must stop. But it does not always stop at the
*best* solution. Four points at (0, 0), (0, 1), (10, 0), (10, 1), and the centres (5, 0) and (5, 1): nothing moves any more, and the total is 100. The
best groups have a total of 1. So good programs try several starts. To move the centres takes long, so it is done offline. To find the closest centre
for one new point is fast, so it can be done
[while the user waits](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#16-netflix-personalization-offline-nearline-and-online-computation-with-fallbacks).

**A vector in 64 bytes.** 1,024 numbers of 4 bytes are 4,096 bytes per vector. **Product quantisation** (PQ) needs 64. Cut the vector into 64 pieces
with 16 numbers each. For every piece, k-means finds 256 typical pieces (the *centroids*). Store only the number of the closest one: one byte. You
keep only 64 · 256 = 16,384 typical pieces in memory, but the codes can name 256⁶⁴ different vectors
([Multiply choices, add cases](../counting/README.md#multiply-choices-add-cases)).

It is also fast, because a squared distance is a sum over all entries. So it splits into pieces without any error:

```math
\lVert x - y \rVert^2 = \lVert x_{(1)} - y_{(1)} \rVert^2 + \lVert x_{(2)} - y_{(2)} \rVert^2 + \dots + \lVert x_{(64)} - y_{(64)} \rVert^2
```

For one question $y$, calculate the distance of each of its pieces to all 256 typical pieces, once. After that, every stored vector costs only 64
table look-ups. The one mistake is that each piece of $x$ was moved to its typical piece.

![One vector with 8 numbers, cut into 4 pieces, and each piece replaced by the centre of its cell](images/pieces.svg)

**What to look at:** four small maps, one per piece. The blue dot is replaced by the orange square. The squared lengths of the four red lines add up
to 74.9, and the exact answer is 78.1. For the best few candidates, programs look up the full vectors and calculate again.

**When may a search stop?** Drivers are stored in a grid of square cells. You look into your own cell, then into the ring around it, then into the
next ring. You found one. Is it the nearest?

![A grid with rings around you, a point found in a corner of ring 1 and a nearer one in ring 3](images/rings.svg)

**What to look at:** you stand near the right side of your cell. The orange point was found first, but the green one is nearer, although it lies two
rings further out.

The rule: **stop when the best distance so far is not larger than the distance from you to the edge of the searched block.** Everything outside is at
least that far away. For the $k$ nearest, use the $k$-th best distance.

**Boxes that fit the points.** A **k-d tree** (k is the number of dimensions) cuts the points at the middle one: first by x, then each half by y, then
by x again. At the end every box holds a few points. The search opens the closest box first, then the next one
([how far is a point from a box?](#shapes-boxes-polygons-and-hexagons)). It stops when the next box is farther away than the best point so far. A
quadtree is searched in the same way.

![A map of cafés cut into boxes, and the three boxes that a search opens](images/k_d_tree.svg)

**What to look at:** left, the boxes are small where the points are crowded. Right, the circle goes through the nearest café. The search has opened
exactly the boxes that this circle touches. It could not skip any of them, because a nearer café could have been inside.

This answer is always right. But look what happens to 10,000 random points when each point has more numbers (`./run geometry/nearest --groups 0`):

| Numbers per point | 2 | 4 | 8 | 16 | 32 |
|---|---|---|---|---|---|
| Points that the search must measure | 0.1% | 0.5% | 6% | 67% | 100% |

With many numbers, almost all points are equally far away ([High dimensions](../vectors/README.md#high-dimensions)). Then the circle touches every
box. That is why vector indexes give up the guarantee and accept a few misses.

**Careful.** *"The nearest one is the best one."* The nearest in *which* sense? A driver 300 m away can be on the other side of a river, 15 minutes by
car. And for vectors with different lengths, the largest dot product is not always the smallest distance. If all stored vectors are equally long, both
always give the same order.

**Your turn.** (a) Six points on a line: 1, 2, 3, 10, 11, 12. Start k-means with the centres 1 and 2, and continue until nothing moves. (b) You store
1 billion vectors with product quantisation in 32 pieces. How much memory do the codes need?

<details><summary>Answer</summary>

(a) The point 1 goes to centre 1. All others go to centre 2, and it moves to 38 / 5 = 7.6. Now 1, 2 and 3 are closer to centre 1 (3 is 2 away from 1,
but 4.6 away from 7.6). The centres move to 2 and 11. Now nothing changes any more.

(b) One byte per piece: 32 bytes per vector, together 32 GB.

</details>

**Where it is used.**
[rag: exact search, IVF, PQ and HNSW, measured](https://github.com/aman1117/ml/blob/main/rag/README.md#8-vector-indexes-exact-ivf-pq-hnsw) ·
[search and geo: walking through a graph of vectors](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#83-hnsw-a-navigable-small-world-graph-with-a-skip-list-hierarchy) ·
[search and geo: cells of vectors, and what they miss](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#84-ivf-and-product-quantization) ·
[vector search interview: 2 billion vectors in 128 GB](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#2-back-of-the-envelope-estimates) ·
[ride hailing: the five nearest drivers in two rings](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#61-the-supply-index-250k-writess-that-may-forget)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "`std::cos(60)` is 0.5." | It is −0.95, the cosine of 60 radians. | Multiply degrees by π/180 first. |
| "One degree is 111 km." | To the north, yes. To the east it is 73 km in Paris and 0 at the pole. | Multiply by the cosine of the latitude. |
| "The straight line on the map is the shortest way." | From Paris to Vancouver it is 1,200 km longer. | Use the haversine formula for long ways. |
| "Near places have similar geohashes." | At Greenwich, two points 1.4 m apart share not one character. | The same prefix means near. But near places can have any prefix, so read the neighbouring cells, too. |
| "I found 5 drivers, so I can stop." | A point in a corner of ring 1 can be farther away than one in ring 3. | Compare with the edge of the searched block. |
| "A cell has 8 equal neighbours." | In a square grid, 4 are 1.41 times as far away as the others. | Hexagons have 6 equal neighbours. |
| "k-means finds the best groups." | With a bad start it can stop at a total of 100 when 1 is possible. | Try several starts and keep the best total. |
| "RoPE adds the position to the vector." | It adds nothing. It turns queries and keys, and their lengths stay the same. | The positions show only in the angle *between* a query and a key. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* Oslo lies almost at 60° north, where the cosine is 0.5. One degree of latitude is 111.2 km. So one degree of
longitude in Oslo is … km.

<details><summary>Answer</summary>

111.2 · 0.5 = 55.6 km.

</details>

**2.** *(Finish the last two steps.)* You need the Z-order number of the cell x = 6, y = 1 on a map with 8 × 8 cells. In binary, x = 110 and y = 001.
The bits in turn, y first, are …, and the number is … .

<details><summary>Answer</summary>

01 01 10, and 16 + 4 + 2 = 22.

</details>

**3.** 1 million drivers send their position every 4 s and drive 10 m/s. The map cells are squares of 500 m. How many position updates arrive per
second, and in how many of them has the driver changed the cell?

<details><summary>Answer</summary>

1,000,000 / 4 = 250,000 updates per second ([Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate)). A step is
$s = 4 \cdot 10 = 40$ m long, and it crosses $\frac{2}{\pi} \cdot 40 \cdot \frac{2}{500} = 0.10$ borders on average. So about 25,000 of the updates
change the cell. (Steps that cross two borders at a corner make it 0.2 percentage points less.)

</details>

**4.** In a RoPE head with 128 numbers, pair $i$ turns by $10{,}000^{-2i/128}$ radians per position. How many positions does the first pair ($i = 0$)
need for a full turn, and how many the last one ($i = 63$)?

<details><summary>Answer</summary>

A full turn is $2\pi$ radians. The first pair turns by 1 radian per position: 6.3 positions. The last one turns by $10{,}000^{-126/128} = 0.0001155$
radians ([Exponents](../exponents_logs/README.md#exponents)): $2\pi / 0.0001155 \approx 54{,}400$ positions.

</details>

**5.** Drop a point at random into a square with the side 2. What is the probability that it is less than 1 away from the middle? How could a program
use this to find π?

<details><summary>Answer</summary>

The circle has the area π · 1² and the square has the area 4, so the probability is π/4 = 0.785 (compare areas:
[Counting equally likely outcomes](../probability/README.md#counting-equally-likely-outcomes)). Drop many points, take the share that lies in the
circle, and multiply by 4 ([Monte Carlo](../randomness/README.md#monte-carlo)).

</details>

**6.** A user in a city centre looks for ramen. There are 12 ramen shops per km², and you want to read about 60. Which radius do you choose?

<details><summary>Answer</summary>

$r = \sqrt{60 / (\pi \cdot 12)} = \sqrt{1.59} \approx 1.26$ km. The user in a village with 0.1 shops per km² would need 13.8 km.

</details>

**7.** You search within 1 km. The geohash cells with 5 characters are 4.9 km wide and high (at the equator), those with 6 characters 1.2 km by 0.61
km. Which ones can you use for a 3 × 3 block? How many times as much as you need do you read?

<details><summary>Answer</summary>

Only 5 characters. The smaller cells are only 0.61 km high, and the circle could reach through the next cell into the one after it. The block has the
area 9 · 4.9² = 216 km², the circle π · 1² = 3.14 km²: you read 69 times as much as you need. It is better to list the smaller cells that the circle
really touches.

</details>

**8.** Two ships on the equator report the longitudes 179.9° east and 179.9° west. Your flat formula says that they are 40,000 km apart. What went
wrong, and what is the truth?

<details><summary>Answer</summary>

It used the difference 179.9 − (−179.9) = 359.8°. The short way around is 360 − 359.8 = 0.2°, that is 22 km. Bring the difference into the range from
−180° to 180° first ([Remainders and modular arithmetic](../number_theory/README.md#remainders-and-modular-arithmetic)).

</details>

**9.** A search has found a point at the distance 5. The next unopened cell is a box whose closest corner is 3 to the east and 4.5 to the north of
you. Must you open it?

<details><summary>Answer</summary>

No. The closest point of the box is that corner, and it is $\sqrt{9 + 20.25} = 5.4$ away. Everything in the box is farther away than the 5 you have.

</details>

**10.** A table has 10,000 files and is sorted by the mixed bits of two columns. A query filters on one of them. How many files does it read in the
best case, if every file is an exact square of the map? And if the table is sorted by the mixed bits of *four* columns?

<details><summary>Answer</summary>

Two columns: the files form a square of 100 × 100, and the filter hits one row: 100 files. Four columns: the files form a box with 10 files along each
of the four directions. Fixing one column leaves 10 · 10 · 10 = 1,000 files. Every additional column makes the others worse. (Real files don't fit the
pattern exactly, and the numbers are up to about twice as large.)

</details>

**11.** *(Explain it.)* A friend says: "The square root of −1 does not exist, so complex numbers are nonsense." Answer in three sentences.

<details><summary>One possible answer</summary>

On a line it is true: no number times itself gives −1. But read multiplication by −1 as a half turn, and ask which movement, done twice, makes a half
turn: a quarter turn does. Points of a plane that are multiplied with this rule are the complex numbers, and one multiplication by $e^{j\theta}$ turns
a point by the angle θ.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. How do you calculate the distance between two pairs of latitude and longitude?</summary>

Up to a few hundred kilometres: turn the differences into kilometres (111 km per degree of latitude, 111 km times the cosine of the latitude per
degree of longitude) and use Pythagoras. For longer ways: the haversine formula, which gives the angle between the two places as seen from the middle
of the Earth. It is right to about half a percent, because the Earth is slightly flat.

</details>

<details><summary>2. Why does RoPE give a model relative positions?</summary>

It turns the query by m steps and the key by n steps. A dot product depends only on the lengths and on the angle between the two arrows. The lengths
don't change, and the angle changes by (n − m) steps. So the score knows how far apart the tokens are, but not where they stand.

</details>

<details><summary>3. How does a geohash work, and what is its weak point?</summary>

Halve longitude and latitude in turn, write 1 for the upper half and 0 for the lower half, and write five bits as one character. All places with the
same prefix lie in one cell, so a cell is one range of a sorted index. The weak point: two places on both sides of a cell border can have completely
different geohashes. So you always read the neighbouring cells. And the cells get narrow towards the poles.

</details>

<details><summary>4. Z-order or Hilbert: what is the difference for a database?</summary>

Both turn two coordinates into one key, and both keep every square of the pattern (a quarter, a quarter of a quarter, …) in one range. But the Z-order
curve jumps, and the Hilbert curve only goes to a neighbour. On average, a square of q × q cells needs almost 2q ranges on Z-order and only about q on
Hilbert, so half as many jumps on the disk. Z-order is easier to calculate: it only mixes bits.

</details>

<details><summary>5. Geohash, quadtree, S2 or H3: when do you use which?</summary>

Geohash: any sorted store, simple keys that people can read. Quadtree: in memory, when the points are very unevenly spread and rarely move. S2: keys
for the whole globe with little distortion, and areas covered by few cells. H3: counting and smoothing per cell, because all six neighbours are
equally far away.

</details>

<details><summary>6. 100,000 delivery zones, one customer. Which restaurants deliver?</summary>

Cover every zone with cells before, and store "cell → zones". At query time, look up the cell of the customer. Cells that lie completely inside a zone
answer at once. For cells on a border, do the exact test: walk to the right and count how often you cross the border. Odd means inside.

</details>

<details><summary>7. You search the 5 nearest drivers ring by ring. When can you stop?</summary>

When the fifth-best distance is not larger than the distance from you to the edge of the searched block. "Found 5" is not enough: you may stand near
the side of your cell, and a driver two rings further out can be nearer than one in the opposite corner of ring 1.

</details>

<details><summary>8. How does IVF-PQ search a billion vectors, and what does it lose?</summary>

k-means divides the vectors into cells, and a query opens only a few of them. The vectors are stored as short codes: cut into pieces, and each piece
replaced by the number of a typical piece. A distance is then a sum of table look-ups. It loses neighbours in cells that were not opened, and some
precision in the distances. Opening more cells helps with the first, and calculating again with the full vectors helps with the second.

</details>

<details><summary>9. HNSW always walks to a closer point. Why can it still miss the nearest one?</summary>

The walk is only sure to succeed if every point is linked to all its neighbours in the Voronoi sense. With hundreds of dimensions these are far too
many, so each point keeps only M links. Then the walk can reach a point whose links are all farther away, although a closer point exists. A larger
list of candidates (`ef`) makes this rare.

</details>

<details><summary>10. Why do k-d trees work for maps, but not for embeddings?</summary>

On a map, the circle through the nearest point touches a few boxes, and the search can skip all others. With hundreds of numbers per point, almost all
points are about equally far away. The circle touches almost every box, and the tree reads everything. So embeddings need an index that may miss a
little: cells from k-means, or a graph.

</details>

## Resources

- [3Blue1Brown: Euler's formula in 3.14 minutes](https://www.3blue1brown.com/lessons/eulers-formula-dynamically): why "at a right angle to where you
  are" leads to a circle, with animations.
- [EleutherAI: Rotary Embeddings](https://blog.eleuther.ai/rotary-embeddings/): RoPE from the idea to the code, by people who trained with it.
- [Movable Type Scripts: latitude and longitude](https://www.movable-type.co.uk/scripts/latlong.html): type in two places and get distance, direction
  and midpoint, with every formula.
- [Red Blob Games: Hexagonal grids](https://www.redblobgames.com/grids/hexagons/): the best page about hexagons, all pictures are interactive, with
  C++ code.
- [S2: the cell hierarchy](https://s2geometry.io/devguide/s2cell_hierarchy): how Google numbers the globe with six Hilbert curves.
- Next in this repo: [Signals, filters and control](../signals/README.md), where sines and cosines describe sounds and seasons, and
  [Similar sets and vectors](../sketches/README.md#similar-sets-and-vectors-minhash-and-lsh), another way to find neighbours.
