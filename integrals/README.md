# Integrals

The requests per second of a service go up and down all day. In the evening you want to know how many requests there were. An **integral** answers
this question: it adds up something that changes all the time. The same tool tells you how long a queue gets, how fresh a copy is on average, how to
add a billion numbers without adding them, and how many writes you lose when a region dies.

**After this module** you can turn a changing rate into a total, with a loop or with a single subtraction. You can read the strange sign for it aloud,
take the average of a curve, replace a long sum by an area, and tell when a tail that never ends has a finite area.

**Before you start:** the first lesson needs only rates ([Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate)). From the
second lesson on you need the derivative, the slope at one point ([The derivative](../derivatives/README.md#the-derivative)), and $e^x$ with its
inverse $\ln x$ ([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)). Quick test: if "200 requests per second for a
minute are 12,000 requests" is clear to you, start. If you also know that $x^2$ has the slope $2x$, you are ready for the whole module.

## In this module

| Lesson | The question it answers |
|---|---|
| [Area and accumulation](#area-and-accumulation) | The rate changes all day. How many requests were there in total? |
| [Undoing the derivative](#undoing-the-derivative) | How do I get an exact area without adding up anything? |
| [The average of a function](#the-average-of-a-function) | What is the average level of something that rises and falls? |
| [Sums and integrals](#sums-and-integrals) | How do I add a billion terms with ten additions? |
| [Infinite tails and numerical areas](#infinite-tails-and-numerical-areas) | When does an endless tail have a finite area? And what if there is no formula? |

| File | What it shows |
|---|---|
| `area_visual.cpp` | **Step by step in your terminal:** a day of requests, a queue, a thin strip, fresh copies, a billion terms, endless tails. Each step has a moment to guess. |
| `early_refresh.cpp` | Refresh a cached value before it expires. Change the traffic or the setting, and compare two areas with a simulation. |
| `strips.cpp` | How many strips does an area need? Choose a curve and watch the error of four rules disappear. |
| `areas.hpp` | The rules that add up strips, and the curves of this page. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module integrals`). |
| `integrals_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom, one lesson a day. After lesson 1 run `./run integrals/area_visual --lesson 1`, after lesson 2 the same with
`--lesson 2`, and so on. Do the [mixed practice](#mixed-practice) on another day.

---

## Area and accumulation

**The question.** Your dashboard shows the requests per second of one day. At night it is 100. At 8:00 it begins to climb, from 12:00 to 20:00 it
stays at 500, and at midnight it is back at 100. You pay for every million requests. How many came on that day? "Rate times time" needs *one* rate,
and here the rate does not stand still. Guess first: 5 million, 25 million or 45 million?

**Small example.** Cut the day into pieces and take the easy ones first. An hour has 3,600 seconds.

| Time | Requests per second | Requests |
|---|---|---|
| 0:00 to 8:00 | 100 | $100 \cdot 8 \cdot 3{,}600 = 2.88$ million |
| 8:00 to 12:00 | climbs from 100 to 500 | ? |
| 12:00 to 20:00 | 500 | $500 \cdot 8 \cdot 3{,}600 = 14.40$ million |
| 20:00 to 24:00 | falls in a straight line from 500 to 100, so 300 on average | $300 \cdot 4 \cdot 3{,}600 = 4.32$ million |

(On a straight line the average is the middle: what is above 300 in the first two hours is missing in the last two.)

The climb needs a trick. Read the dashboard once per hour:

| Time | 8:00 | 9:00 | 10:00 | 11:00 | 12:00 |
|---|---|---|---|---|---|
| requests per second | 100 | 125 | 200 | 325 | 500 |

The rate only goes up. So between 8:00 and 9:00 it was never below 100 and never above 125. This gives two limits for the number of requests:

- **at least** $(100 + 125 + 200 + 325) \cdot 3{,}600 = 2.70$ million,
- **at most** $(125 + 200 + 325 + 500) \cdot 3{,}600 = 4.14$ million.

![A day of requests cut into four areas, and the climb between two staircases](images/day.svg)

**What to look at:** on the left, every product is an **area**, as wide as the time and as high as the rate. Only the orange piece has no simple
shape. On the right is this piece: the black curve runs above the blue bars and below the orange ones.

Is 2.70 to 4.14 million not good enough? Then read the dashboard more often:

| One strip is | 1 hour | 15 minutes | 1 minute | 1 second |
|---|---|---|---|---|
| at least | 2,700,000 | 3,183,750 | 3,348,017 | 3,359,800 |
| at most | 4,140,000 | 3,543,750 | 3,372,017 | 3,360,200 |

Both rows run towards the same number, 3.36 million. So the whole day has $2.88 + 3.36 + 14.40 + 4.32 = 24.96$ million requests.

**In symbols.** Let $r(t)$ ("r of t") be the rate at the time $t$. The area under its curve, from the time $a$ to the time $b$, is written

```math
\int_a^b r(t)\,dt
```

"The **integral** of r of t, from a to b." The sign ∫ is a long S. Leibniz chose it in 1675, for "sum". Read it like a loop: $dt$ ("d t") is the width
of one very thin strip, $r(t)$ is its height, so $r(t) \thinspace dt$ is its area, the requests of this short moment. The ∫ adds up all strips from
$a$ to $b$:

```cpp
const double dt = (b - a) / n;
double area = 0;
for (int i = 0; i < n; ++i) area += r(a + i * dt) * dt;   // height times width
```

The integral is the number that this loop settles at when $n$ grows and the strips get thinner. For the climb the curve is $r(t) = 100 + 25 t^2$, with
$t$ in hours after 8:00. (Check it: at 10:00 this is $100 + 25 \cdot 2^2 = 200$, as in the table.) From $t = 0$ to $t = 4$ the loop gives 933.3 for a
large $n$. The unit of an area is height times width, here (requests per second) times hours. An hour has 3,600 seconds, so that is
$933.3 \cdot 3{,}600 = 3.36$ million requests.

Two rules follow from "height times width, added up". Areas side by side add up: from $a$ to $c$ is the same as from $a$ to $b$ plus from $b$ to $c$.
And where a curve runs below 0, its height is negative, so its area counts as minus.

**Why it is true** that both rows run towards the same number. Look at the difference between "at most" and "at least", the orange pieces:

![The orange pieces pushed together into one column, for strips of an hour and of 15 minutes](images/squeeze.svg)

**What to look at:** push all orange pieces to the side. Each one begins at the height where the one before it ended, so they stand exactly on top of
each other. Together they are one column, as wide as a single strip.

1. In each strip the true number of requests lies between *lowest rate times width* and *highest rate times width*. So the true total lies between the
   two sums.
2. The difference between the sums is the column. It is always $500 - 100 = 400$ per second high, however many strips you take. It is as wide as one
   strip.
3. For strips of an hour the difference is $400 \cdot 3{,}600 = 1.44$ million. For strips of a second it is 400. With thinner strips it gets as small
   as you like. So only one number fits between all the "at least" sums and all the "at most" sums. This number is the integral.
4. What if the curve goes up *and* down? Cut it at its tops and bottoms. Each piece only rises or only falls, and the column works for each piece.
   This covers every curve in this module.

**A queue is an area, too.** Now let the requests be jobs, and let your workers finish 400 of them per second. When is the queue longest?

![Arrivals and capacity over a day, and the queue below](images/backlog.svg)

**What to look at:** above the dashed line more comes in than goes out. The orange area piles up in the queue. The green area is spare capacity, and
it works the queue off. The queue is empty when the green area is as large as the orange one.

Most of the orange area is a rectangle: 100 too many per second, for 8 hours, are 2.88 million. With the two corners it is 3.15 million. Three things
surprise many people:

- The queue is longest at **21:00**, not in the rush. It grows as long as more comes in than goes out, even while the arrivals are already falling.
- The workers can do 400 per second, and the average of the whole day is only 289. Still the queue grows for more than nine hours. An average does not
  tell you *when* the jobs come.
- The spare time of the morning is lost. An empty queue cannot get shorter, so nobody can work ahead.

If both rates stand still, the areas are rectangles, and you are back at the [water tank](../queueing/README.md#backlogs-queues-as-water-tanks). If
they change, a straight line misleads you. In 2018
[GitHub](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#8-github-43-seconds-of-partition-24-hours-of-degradation-2018-10-21)
had database copies that were hours behind. The team drew a straight line to see when they would catch up. But the working day began in Europe and in
the US, more was written, and the spare capacity shrank. It took longer than the line had promised.

**The same area under other names:**

| Height of the curve | Width | The area is |
|---|---|---|
| requests inside a system, $n(t)$ | seconds | the time that all requests together spend inside: one side of [Little's law](../queueing/README.md#littles-law) |
| servers that you have | months | server-months |
| views per hour of a bad post | hours until a reviewer looks | how often it is seen before it is removed |
| memory of a function in GB | seconds | GB-seconds, the unit on the bill of AWS Lambda |
| chance per millisecond, a [density](../distributions/README.md#probabilities-densities-and-cumulative-curves) | milliseconds | a probability. For some densities the area has a name of its own: *error function*, *incomplete gamma function* ([last lesson](#infinite-tails-and-numerical-areas)) |

Servers and requests inside change in jumps. Such a curve is called a **step function**. Here the strips are exact, and they need not be equally wide.
[A simulator](https://github.com/aman1117/system-design/blob/main/estimation/README.md#files) goes from event to event and does
`area += inside * (now - last_event)`.

**Careful.** *"I add up all points of the chart, and that is the number of requests."* A chart with one point for every 5 minutes has 288 points per
day. Here their sum is about 83,200. With one point per minute the sum would be five times as large, for the same day! A sum of heights is still a
height. Multiply by the width of a strip, 300 s: $83{,}200 \cdot 300 = 24.96$ million.

**Your turn.** A queue is empty. Within 10 minutes the arrivals climb in a straight line from 800 to 1,200 jobs per second. The workers finish 1,000
per second. (a) How many jobs arrive in these 10 minutes, and how many could the workers finish? (b) How long is the queue at the end? Draw it.

<details><summary>Answer</summary>

(a) 1,000 per second on average, for 600 s: 600,000 jobs. The workers could finish exactly as many. (b) Still not 0. In the first 5 minutes the
workers have too little to do, and this time is lost. In the last 5 minutes the area above the capacity is a triangle, 300 s wide and 200 high:
$300 \cdot 200 / 2 = 30{,}000$ jobs.

</details>

**Where it is used.**
[estimation: Little's law, proved with an area](https://github.com/aman1117/system-design/blob/main/estimation/README.md#5-littles-law-the-one-formula-you-cant-get-wrong) ·
[principal: 7,794 server-months bought, 6,048 needed](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) ·
[content moderation: how often a post is seen before a reviewer looks](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#63-review-queues-virality-aware-priority-slas-and-wellbeing) ·
[stream processing: a burst fills a queue, spare capacity empties it](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#14-backpressure)

---

## Undoing the derivative

**The question.** A popular value in a cache expires. Until the new one is there, every request asks the database for it. With 500 requests per second
and 0.2 s for the new value, the database gets the same question about 100 times. So each request may refresh the value a little *before* it expires,
with a chance that rises towards the end. This method is called **XFetch**. When $u$ seconds are left, the chance is $e^{-u/0.2}$. So the 500 requests
per second start refreshes at a rate of $500 \cdot e^{-u/0.2}$ per second. Suppose the first refresh starts when 1 second is left. It takes 0.2 s. How
many *other* requests start the same refresh in the meantime, on average?

At $u = 1$ the rate is 3.4 per second, at $u = 0.8$ it is 9.2. So the answer lies between $3.4 \cdot 0.2 = 0.7$ and $9.2 \cdot 0.2 = 1.8$. We want it
exactly, and without a loop.

**Small example.** Take a curve whose areas you know from school. After $t$ seconds, messages arrive at a rate of $2t$ per second. The area up to $t$
is a triangle, $t$ wide and $2t$ high.

| $t$ in seconds | 0 | 1 | 2 | 3 | 4 |
|---|---|---|---|---|---|
| height of the curve, $2t$ | 0 | 2 | 4 | 6 | 8 |
| area so far, $t \cdot 2t / 2 = t^2$ | 0 | 1 | 4 | 9 | 16 |

The area so far is $t^2$. And the slope of $t^2$ is $2t$ ([Rules for derivatives](../derivatives/README.md#rules-for-derivatives)). That is the curve
we started with! Is it an accident? Stand at $t = 3$ and go on for a short time:

| Go on for | 1 s | 0.1 s | 0.01 s |
|---|---|---|---|
| new area | 7 | 0.61 | 0.0601 |
| new area, divided by the time | 7 | 6.1 | 6.01 |

The new area is one thin strip. It is about 6 high, because the curve is 6 high at this place. So **the slope of the area is the height of the
curve.**

Turn this sentence round, and you have a machine for areas: *find a function whose slope is the curve.* For $2t$ it is $t^2$. The area from 1 to 3 is
"up to 3" minus "up to 1", so $3^2 - 1^2 = 8$. (Check it: this piece is 2 wide and 4 high on average.)

![A strip under the line 2t, the slope of the area, and a strip under any curve](images/strip.svg)

**What to look at:** the *height* on the left is the *slope* in the middle. On the right is any curve: the new strip holds the brown rectangle ("low")
and fits into the dashed one ("high").

**In symbols.** Let $F$ be a function with the slope $f$, so $F'(x) = f(x)$ ("F prime of x is f of x"). Then

```math
\int_a^b f(x)\,dx = F(b) - F(a)
```

"The area under f from a to b is F at the end minus F at the start." The curve must have a value everywhere between $a$ and $b$, and there $F$ must
have this slope everywhere. In the example $f(x) = 2x$, $F(x) = x^2$, $a = 1$ and $b = 3$. This is the **fundamental theorem of calculus**. $F$ is
called an **antiderivative** of $f$. (Books also say *indefinite integral* for $F$ and *definite integral* for the area.) To find one, read the table
of slopes backwards:

| Curve $f(x)$ | Antiderivative $F(x)$ | Check: the slope of $F$ |
|---|---|---|
| a fixed number $c$ | $c x$ | $c$ |
| $x^n$, but not for $n = -1$ | $\frac{x^{n+1}}{n+1}$ | $\frac{(n+1) x^n}{n+1} = x^n$ |
| $\frac1x$, for $x > 0$ | $\ln x$ | $\frac1x$ |
| $e^{kx}$, but not for $k = 0$ | $\frac1k e^{kx}$ | $\frac1k \cdot k e^{kx} = e^{kx}$ |
| $c \cdot f(x) + g(x)$ | $c \cdot F(x) + G(x)$, where $G$ has the slope $g$ | sums and factors go straight through |

You never have to trust an antiderivative. Take its slope and look. (The slopes of $\ln x$ and $e^{kx}$ come from the lessons on
[exp and log](../derivatives/README.md#slopes-of-sigmoid-tanh-exp-and-log) and the [chain rule](../derivatives/README.md#the-chain-rule).)

- *The climb of lesson 1.* $100 + 25 t^2$ has the antiderivative $100 t + \frac{25}{3} t^3$. At $t = 4$ this is $400 + 533.3 = 933.3$, at $t = 0$ it
  is 0. So the area is 933.3. One line instead of 14,400 strips.
- *The cache.* The curve is $500 e^{-5u}$, because $u / 0.2 = 5u$. With $k = -5$ its antiderivative is $-100 e^{-5u}$. End minus start, from $u = 0.8$
  to $u = 1$:

  $$\int_{0.8}^{1} 500 \thinspace e^{-5u} \thinspace du = -100 \thinspace e^{-5} + 100 \thinspace e^{-4} = -0.67 + 1.83 = 1.16$$

  While the first refresh is running, 1.16 others start one, too, on average. (The time runs from $u = 1$ down to $u = 0.8$. The strips are the same
  in both directions.)

**Why it is true.** Three steps.

1. *The slope of the area is the height.* Let $A(x)$ be the area from $a$ to $x$. Move the end to $x + h$. The new piece is one strip of the width
   $h$. Let *low* and *high* be the lowest and the highest point of the curve in this strip. The strip holds a rectangle of the height *low* and fits
   into one of the height *high*. Divide its area by $h$:

   $$\text{low} \le \frac{A(x + h) - A(x)}{h} \le \text{high}$$

   In the middle stands the difference quotient of $A$. Now let $h$ go to 0. If the curve does not jump at $x$, then *low* and *high* both go to
   $f(x)$. What stands between them must go there, too. (A strip on the left of $x$ works in the same way.) So $A'(x) = f(x)$. For the curve $2t$ at
   $t = 3$ and $h = 0.01$ the three numbers are 6, 6.01 and 6.02.
2. *Every function with the slope f does the job.* Let $F$ be one. The difference $D = F - A$ has the slope $f - f = 0$ everywhere, so it never
   changes. It is a fixed number $c$, and $F(x) = A(x) + c$. In $F(b) - F(a)$ the $c$ cancels. What is left is $A(b) - A(a)$, and $A(a) = 0$, because
   there is no strip yet. So it is $A(b)$, the whole area. (If the curve jumps somewhere, cut it there and add the pieces.)
3. *Why does "slope 0 everywhere" mean "never changes"?* It sounds obvious, but a slope belongs to a single point. Suppose $D$ rises on its way from
   $a$ to $b$, say by 1. Cut the way into halves. In at least one half $D$ rises by $\frac12$ or more, because two smaller rises cannot add up to 1.
   Cut this half again: in a quarter of the way it rises by at least $\frac14$. Go on like this. The *average* slope in each piece is at least
   $1 / (b - a)$. The pieces close in on one point $p$, like a binary search. From $p$ to at least one end of each piece the average slope is just as
   large, because two flatter parts cannot make a steeper whole. So however close you look, the slope at $p$ is not 0. That is a contradiction. $D$
   cannot rise, and for the same reason it cannot fall.

You know the same fact for lists. If you add up all differences, you get "last minus first"
([Differences and running totals](../sequences_sums/README.md#differences-and-running-totals)). Each thin strip is one small difference of $F$.

**Why the cache pays for 2.7 refreshes.** In general $\lambda$ ("lambda") requests come per second, a refresh takes $\delta$ ("delta") seconds, and
$\beta$ ("beta") is a setting: a larger $\beta$ starts earlier. (Above they were 500, 0.2 and 1.) The rate of starts is
$\lambda e^{-u/(\delta\beta)}$. If the first refresh starts when $g$ seconds are left, and it is finished before the value expires, the average number
of others is

$$\int_{g-\delta}^{g} \lambda \thinspace e^{-u/(\delta\beta)} \thinspace du = \lambda\delta\beta \thinspace e^{-g/(\delta\beta)} \cdot \big( e^{1/\beta} - 1 \big)$$

The step is the same as above: $-\lambda\delta\beta \thinspace e^{-u/(\delta\beta)}$ is an antiderivative, and going back by $\delta$ multiplies
$e^{-g/(\delta\beta)}$ by $e^{1/\beta}$.

Now look at the part in front of the bracket. It is an area as well: the number of starts that were to be expected *before* the first one came. (Take
the area from $g$ up to a very large $u$, where $e^{-u/(\delta\beta)}$ is practically 0.) How large is it, on average? The requests come at random
moments. If $x$ starts were to be expected so far, the chance that there was none is $e^{-x}$
([Poisson](../distributions/README.md#poisson-counting-rare-events)). This is an
[exponential wait](../distributions/README.md#exponential-waiting-without-memory) with the mean 1, only measured in expected starts instead of
seconds. So on average the part in front is 1, and $e^{1/\beta} - 1$ others start. With the first one that makes $e^{1/\beta}$ calls for one refresh:
2.72 for $\beta = 1$ and 1.65 for $\beta = 2$. The number of requests per second has disappeared.

![The rate of starts before the end, and the calls per refresh for three amounts of traffic](images/refresh.svg)

**What to look at:** on the left, blue is what was to be expected before the first refresh, orange is what comes while it runs. On the right,
simulated refreshes with three very different amounts of traffic lie on the same curve. (With very little traffic the formula fails, because the value
often expires before anybody comes. Try `./run integrals/early_refresh --rate 2`.)

**Careful.** *"The area is F(b)."* Only if $F(a) = 0$. The curve $e^{-t}$ is always above 0. Its antiderivative is $-e^{-t}$, and at $t = 2$ this is
$-0.135$. A negative area under a positive curve? No, you forgot the start: $-0.135 - (-1) = 0.865$. A second trap: $\frac{1}{x^2}$ has the
antiderivative $-\frac1x$, and from $-1$ to 1 this gives $-1 - 1 = -2$. Nonsense again, because in between, at 0, the curve has no value.

**Your turn.** A bad post gets 1,000 views per hour, and this rate doubles every hour. A reviewer looks at it after 3 hours. (a) How many views does
it have by then? (b) How many would it be if the reviewer came one hour earlier? (Doubling every hour is $2^t = e^{0.693 t}$.)

<details><summary>Answer</summary>

The rate is $1000 \cdot e^{0.693 t}$. With $k = 0.693$ the antiderivative is $\frac{1000}{0.693} e^{0.693 t} = 1443 \cdot 2^t$. (a)
$1443 \cdot (8 - 1)$, about 10,100 views. (b) $1443 \cdot (4 - 1)$, about 4,330. One hour earlier means less than half of the harm.

</details>

**Where it is used.**
[caching: how many requests refresh the same value](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) ·
[caching interview: derive the number of duplicates](https://github.com/aman1117/system-design/blob/main/caching/README.md#16-interview-check) ·
[security: a removed friend who can still read](https://github.com/aman1117/system-design/blob/main/security/README.md#9-the-new-enemy-problem-and-zookies)

---

## The average of a function

**The question.** A crawler keeps a copy of a page and comes back once a day. The page changes at random moments, once a day on average. Right after
the visit the copy is fresh for sure. One day later it is still fresh only with a chance of 37%. During how much of the time is the copy fresh? The
middle between 100% and 37% is 68%. Is that the answer?

**Small example.** First something with straight lines. A database writes a log that grows by 1 GB per minute. Every 10 minutes the log is saved and
emptied. How much disk does it use on average?

- In 10 minutes the log climbs from 0 to 10 GB. The area under this line is a triangle, $10 \cdot 10 / 2 = 50$, in GB times minutes.
- Spread this area evenly over the 10 minutes: $50 / 10 = 5$ GB.

After that the same picture starts again, so 5 GB is the average of the whole day. This shape is called a **sawtooth**. You find it wherever something
grows and is reset: the age of a cached value, or the work that a crash would destroy, counted since the last backup. Another one: a program asks
every $\Delta$ seconds ("delta") whether a job is finished
([polling](https://github.com/aman1117/system-design/blob/main/api_design/README.md#6-long-running-operations-202-an-operation-resource-and-polling)).
The job can finish at any moment, so its result waits $\frac{\Delta}{2}$ on average.

Now the crawler. After $t$ days the copy is fresh with the chance $e^{-t}$
([Exponential: waiting without memory](../distributions/README.md#exponential-waiting-without-memory)). The area from 0 to 1 is
$-e^{-1} - (-1) = 0.632$ ([last lesson](#undoing-the-derivative)), and the width is 1 day. So the copy is fresh during **63%** of the time, not 68%.
If the crawler comes only once a week, it is $(1 - e^{-7}) / 7 = 0.14$.

![A sawtooth and a falling curve, each with its average level](images/average.svg)

**What to look at:** the orange area above the green line is as large as the white area that is missing below it. The average is the level that you
get if you make the area flat, like sand. On the right the curve falls quickly at first, so its average lies below the middle.

**In symbols.**

```math
\bar f = \frac{1}{b - a} \int_a^b f(x)\,dx
```

"f bar, the **average value** of f from a to b, is the area divided by the width." For the crawler $f(t) = e^{-t}$, $a = 0$ and $b = 1$. If $x$ is a
time, people say **time average**. The $L$ in [Little's law](../queueing/README.md#littles-law) is one: the area under the number of requests inside,
divided by the time that you watched.

**Why it is true** that this deserves the name "average". The average of $n$ numbers is their sum divided by $n$. So cut the width into $n$ equal
strips, and look at the curve once in each strip, at the moments $x_1, \dots, x_n$. One strip is $h = (b - a) / n$ wide. That is the same as
$\frac1n = \frac{h}{b - a}$. Put this in:

$$\frac{f(x_1) + f(x_2) + \dots + f(x_n)}{n} = \frac{1}{b - a} \cdot \big( f(x_1) h + f(x_2) h + \dots + f(x_n) h \big)$$

On the left is an ordinary average. In the bracket is the loop of lesson 1, strips with the height $f(x_i)$ and the width $h$. With more and more
moments the bracket becomes the area. So the average of a curve is what ordinary averages settle at. For the crawler, 4 moments (the middle of each
quarter of the day) give 0.6305, and 24 give 0.6321.

For the same reason it is what you meet at a *random* moment. If every moment is equally likely ([Uniform](../distributions/README.md#uniform)), the
expected value of $f$ is its average.

**Whole weeks.** A shop has 100 orders on each weekday, and 170 on Saturday and on Sunday. Nothing ever changes. Two teams measure the average, each
for 10 days:

![Orders of three weeks with two windows of ten days, and the average for every first day](images/weeks.svg)

**What to look at:** both windows are 10 days long, but the red one holds two weekend days and the green one four. On the right, with 7 or 14 days it
does not matter on which day you start.

The reason is short. Move a window of 7 days by one day. On the right a Tuesday comes in, on the left a Tuesday drops out. The sum stays the same. So
the average over a **whole period** does not depend on the start. With 10 days, a comparison of "before" and "after" can show +12%, from 114 to 128
orders, although nothing has happened. A test with two groups at the same time has a milder form of this problem: if the change works differently at
weekends, 10 days count the weekend too much or too little. This is why experiments run for whole weeks.

**An average over all directions.** A driver moves a short way in a random direction $\theta$ ("theta"). Only the part $\lvert\cos\theta\rvert$ of it
goes sideways. (The bars drop a minus sign: left or right does not matter here.) How much is that on average? You need the area under
$\lvert\cos\theta\rvert$ for a full turn. No formula is necessary: there is another movement that has exactly this speed.

![A point that runs round a circle, and the size of cos θ over a full turn](images/circle.svg)

**What to look at:** on the left a point runs round a circle with the radius 1 and the speed 1. Its blue arrow is the black radius, turned by a
quarter. So the arrow goes up as far as the radius goes to the right: both orange lines are $\cos\theta$ long. On the right are these speeds, up or
down, and their areas are the ways up and down.

One round takes the time $2\pi$, because the circle is $2\pi$ long. (This is why a full turn is the angle $2\pi$:
[radians](../geometry/README.md#angles-circles-sine-and-cosine).) In this time the point goes up by 2 and down by 2, so the area is 4. The average is
$\frac{4}{2\pi} = \frac{2}{\pi} = 0.64$.

**Careful.** *"The average lies in the middle between start and end."* That is true for a straight line, but not in general. A curve that bends upward
runs below the straight line between its ends, so its average is lower. A second trap: an average over *time* is not an average over *requests*.
During one half of the day 100 requests per second come, and 10 are inside. During the other half 900 per second come, and 50 are inside. The average
over time is 30. But the average request arrives when $(100 \cdot 10 + 900 \cdot 50) / 1000 = 46$ are inside.

**Your turn.** A fraud is often reported only weeks later. Of the frauds that happened $a$ days ago, the share $F(a)$ has been reported by now. $F$
rises in a straight line from 0% to 40% on day 14, and then in a straight line to 75% on day 30. You train a model on the last 30 days, and every day
had about the same number of frauds. Which share of them is known, on average?

<details><summary>Answer</summary>

The first piece is a triangle: $14 \cdot 40 / 2 = 280$. The second one is 16 days wide and $(40 + 75) / 2 = 57.5$ high on average: 920. Together that
is 1,200, in percent times days. Divided by 30 days: **40%**. The model learns that the other 60% were good payments.

</details>

**Where it is used.**
[web crawler: how fresh is a copy](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#64-recrawl-policy-freshness-is-a-budget-allocation-problem) ·
[fraud detection: labels that come too late](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#62-point-in-time-correct-training-data-and-the-bias-of-late-labels) ·
[observability: experiments run for whole weeks](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) ·
[search_geo: how often a driver leaves a map cell](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#15-moving-objects-indexing-drivers) ·
[stream processing: half an interval to repeat after a crash](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#12-fault-tolerance-checkpoints-and-exactly-once)

---

## Sums and integrals

**The question.** A cache holds the one million most popular of a billion keys. The key with the rank $r$ is read $\frac1r$ times as often as the best
one ([Zipf's law](../distributions/README.md#zipf-pareto-and-the-8020-rule)). Which share of the reads does the cache answer? You need
$1 + \frac12 + \frac13 + \dots$ twice, up to a million and up to a billion. A loop with a billion steps takes about a second, and your planning tool
asks this question a thousand times. Can you get the sum with ten additions?

**Small example.** Draw each term as a bar, 1 wide and $\frac1r$ high. Its area is the term. Put the middle of the bar at $r$. The four bars for 1/2,
1/3, 1/4 and 1/5 then reach from 1.5 to 5.5.

- The bars together: $0.5 + 0.333 + 0.25 + 0.2 = 1.283$.
- The area under the curve $\frac1x$ from 1.5 to 5.5: $\ln 5.5 - \ln 1.5 = 1.299$, because $\ln x$ has the slope $\frac1x$.

That is almost the same. Farther to the right the curve is flatter, and the match gets better quickly:

| Rank $r$ | 1 | 2 | 3 | 5 | 10 |
|---|---|---|---|---|---|
| the bar, $\frac1r$ | 1 | 0.5 | 0.33333 | 0.2 | 0.1 |
| the area from $r - \frac12$ to $r + \frac12$ | 1.09861 | 0.51083 | 0.33647 | 0.20067 | 0.10008 |

So add the first ten terms one by one, and take *one* area for all the others:

- $1 + \frac12 + \dots + \frac{1}{10} = 2.9290$
- the area from 10.5 to 1,000,000,000.5 is $\ln(1{,}000{,}000{,}000.5 / 10.5) = 18.3719$

Together 21.3009. The true sum is 21.3005. In the same way the first million terms give 14.3931. So the cache answers $14.3931 / 21.3009 = 67.6$% of
the reads.

![Bars to the right, to the left and in the middle of the curve 1/x](images/sum_area.svg)

**What to look at:** the same four bars, three times. If each bar begins at its number, the bars stick out above the curve (red). If each bar ends at
its number, the curve sticks out above the bars (orange). With the number in the middle each bar has a corner of both kinds, and they almost cancel.

**In symbols.**

```math
\sum_{r=a}^{b} f(r) \;\approx\; \int_{a - 1/2}^{b + 1/2} f(x)\,dx
```

"The sum of f of r, for r from a to b, is about the area under f from half a step before a to half a step after b." For Zipf's law with an exponent
$\alpha$ ("alpha"), $f(x) = x^{-\alpha}$. For $\alpha = 1$ the area is $\ln(b + \frac12) - \ln(a - \frac12)$. For any other $\alpha$ use the
antiderivative $\frac{x^{1 - \alpha}}{1 - \alpha}$.

**Why it is true.**

1. *One bar* (the right picture). In the middle of its top the bar is exactly as high as the curve. Our curve falls, so on the left it is higher than
   the bar, and on the right it is lower. If the curve were a straight line, the two corners would be equal. So the error comes only from the *bend*
   of the curve, and it is about $\frac{1}{24} f''(r)$. ($f''$ is the [second derivative](../derivatives/README.md#curvature-minima-and-convexity).
   Where the 24 comes from is shown in the [next lesson](#infinite-tails-and-numerical-areas), together with Simpson's rule.) For $\frac1x$ this is
   $\frac{1}{12 r^3}$: 0.00008 for $r = 10$, as in the table.
2. *Two fences.* If you do not like the word "about", use the other two pictures. If $f$ falls, then

   $$\int_a^{b+1} f(x) \thinspace dx \le f(a) + f(a + 1) + \dots + f(b) \le f(a) + \int_a^b f(x) \thinspace dx$$

   The first part is the left picture: the bars stand above the curve. The second part is the middle picture: without the first bar, all others fit
   below the curve. This is always true.
3. *The area under 1/x is a logarithm.* The slope of $\ln x$ is $\frac1x$, so the area from 1 to $n$ is $\ln n - \ln 1 = \ln n$. You can also see it:

![Three pieces of equal area under 1/x, and the logarithm](images/log_area.svg)

**What to look at:** the piece from 2 to 4 is twice as wide and half as high as the piece from 1 to 2, so it has the same area. The piece from 4 to 8
has it again. Every doubling adds the same, and this is what a logarithm does.

With the fences you know for sure that $1 + \frac12 + \dots + \frac1n$ lies between $\ln(n + 1)$ and $1 + \ln n$. The sum grows for ever, but only as
slowly as a logarithm ([Harmonic sums](../sequences_sums/README.md#harmonic-sums)).

**More sums that are almost areas:**

| Sum | Area under | About | Where you meet it |
|---|---|---|---|
| $1 + 2 + \dots + n$ | $x$ | $\frac{n^2}{2}$ | two nested loops, `j` runs up to `i` |
| $1^2 + 2^2 + \dots + n^2$ | $x^2$ | $\frac{n^3}{3}$ | three nested loops, `j` and `k` run up to `i` |
| $1 + \frac12 + \dots + \frac1n$ | $\frac1x$ | $\ln n + 0.577$ | popular keys |
| $\ln 1 + \ln 2 + \dots + \ln n$ | $\ln x$ | $n \ln n - n$ | how many comparisons a sort needs (*Your turn*) |

(The 0.577 is what all red corners of the left picture add up to, if you begin with the bar for 1. The lesson on
[harmonic sums](../sequences_sums/README.md#harmonic-sums) shows why they never add up to more than 1.)

**The other direction.** Sometimes a crowd of things is easier as an area. The leaf pages of a B-tree are between half full and full. After many
random inserts, pages with the fill $x$ turn up with the density $\frac{1}{x^2}$. So full pages are 4 times as rare as half-full ones, for two reasons
with a factor of 2 each. A split turns one full page into two half-full ones, so in the same time twice as many pages start half full as become full.
And a full page gets twice as many of the new keys as a half-full one, so it stays at its level for half the time. (In between, both reasons give a
factor $\frac1x$. We leave out the proof.) The area under $\frac{1}{x^2}$ from $\frac12$ to 1 is $-1 - (-2) = 1$, as it must be for a density. The
average fill is the area under $x \cdot \frac{1}{x^2} = \frac1x$ from $\frac12$ to 1. That is $\ln 1 - \ln \frac12 = \ln 2 = 0.69$, and not 0.75.

**Careful.** *"An area can replace every sum."* Only where the curve changes little within one step. The first term of Zipf's law is 1, but its area,
from 0.5 to 1.5, is 1.0986. That is 10% too much. So add the first terms one by one.

**Your turn.** A sort of $n$ different numbers must be able to tell all $n!$ orders apart, so in the worst case it needs at least $\log_2(n!)$
comparisons ([Sorting and merging](../complexity/README.md#sorting-and-merging)). How many is that for a million numbers? You need: $x \ln x - x$ has
the slope $\ln x$, $\ln 1{,}000{,}000 = 13.816$, and $\log_2 y = 1.443 \cdot \ln y$.

<details><summary>Answer</summary>

Check the antiderivative first, with the product rule: $1 \cdot \ln x + x \cdot \frac1x - 1 = \ln x$. A logarithm turns the product $n!$ into the sum
$\ln 1 + \ln 2 + \dots + \ln n$. This is about the area under $\ln x$ from 1 to $n$. End minus start: $n \ln n - n - (0 - 1)$. The last 1 is nothing
next to a million, so take $n \ln n - n = 1{,}000{,}000 \cdot (13.816 - 1) = 12.8$ million. Times 1.443: **18.5 million** comparisons. (The rough
formula $n \log_2 n$ says 19.9 million.)

</details>

**Where it is used.**
[caching: hit ratios for a billion keys](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget) ·
[storage engines: why the pages of a B-tree are 69% full](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#9-btrees-pages-fan-out-splits-and-the-buffer-pool) ·
[unique ids: the same 69% for random keys](https://github.com/aman1117/system-design/blob/main/interviews/04-unique-id-generator.md#65-what-the-id-does-to-storage-and-ordering)

---

## Infinite tails and numerical areas

**The question.** Region A sends a copy of every write to region B. A copy needs 0.5 s on average, but the delays are very different: most are short,
a few take many seconds, and nobody has measured the exact curve. 1,000 writes come per second. Suddenly region A is gone. How many writes are lost,
on average? Do you have to measure the curve first?

**Small example.** Four writes needed 0.2, 0.2, 0.4 and 1.2 s. The average is $2.0 / 4 = 0.5$ s. Now count in another way. For each moment $s$, which
share of the writes needed longer than $s$?

| $s$ from … to | 0 to 0.2 | 0.2 to 0.4 | 0.4 to 1.2 | together |
|---|---|---|---|---|
| share that needed longer | 4/4 | 2/4 | 1/4 | |
| width times share | $0.2 \cdot 1 = 0.2$ | $0.2 \cdot 0.5 = 0.1$ | $0.8 \cdot 0.25 = 0.2$ | **0.5** |

It is 0.5 again. **The average is the area under the curve "longer than s".**

Now the region. A write that was sent $s$ seconds before the crash is lost if it needs longer than $s$. In a short time $ds$ there were
$1000 \thinspace ds$ writes, and of these the share "longer than s" is lost. Add this up over all $s$: 1,000 times the area, so $1000 \cdot 0.5 = 500$
writes. You need the average delay and nothing else.

![Four delays as bars, and two kinds of delays with the same average](images/tail_mean.svg)

**What to look at:** on the left each delay is a bar, a quarter high. Count the area by rows, and you get the average. Count it by columns, and you
get the table. On the right two very different kinds of delays have the same area, so on average they lose the same number of writes.

**In symbols.** For a quantity $X$ that is never negative, and for a count $N$:

```math
\mathbb{E}[X] = \int_0^\infty P(X > s)\,ds \qquad\qquad \mathbb{E}[N] = P(N \ge 1) + P(N \ge 2) + P(N \ge 3) + \dots
```

"The average of X is the area under its tail." $P(X > s)$ is the probability that $X$ is larger than $s$. The sign ∞ means: take the area up to $b$,
then let $b$ grow without end ([Limits](../derivatives/README.md#limits)). The second formula is the same for whole numbers: between $j - 1$ and $j$
the tail is flat, so each strip is 1 wide and $P(N \ge j)$ high. A client tries at most 3 times, and each try fails with probability $p = 0.5$,
whatever happened before. Try number $j$ happens only if the $j - 1$ tries before it have failed, so with probability $p^{j-1}$. That makes
$1 + 0.5 + 0.25 = 1.75$ tries on average.

**Why it is true.** Walk along the axis in thin steps $ds$, and count a step if the delay is longer than $s$. For one write, the counted steps
together are exactly as long as its delay. Now take the average over all writes. The step at $s$ is counted for the share $P(X > s)$ of the writes,
and averages may be added ([Linearity of expectation](../expectation/README.md#linearity-of-expectation)). So the average delay is the sum of all
$P(X > s) \thinspace ds$, and that is the area. (The same walk gives the average of $X^2$. Now the step at $s$ counts $2s \thinspace ds$, because
$s^2$ grows by that much. So it is the area under $2s \cdot P(X > s)$.)

**When is the area of an endless tail finite?** Cut the tail into pieces, each ten times as wide as the one before:

| Area under | 1 to 10 | 10 to 100 | 100 to 1,000 | all pieces together |
|---|---|---|---|---|
| $\frac{1}{x^2}$ | 0.9 | 0.09 | 0.009 | 1 |
| $\frac1x$ | 2.30 | 2.30 | 2.30 | no limit |
| $x^{-0.8}$ | 2.92 | 4.63 | 7.35 | no limit |

Take the curve $x^{-\alpha}$ and go to the next piece. It is 10 times as wide and $10^\alpha$ times as low, so its area is $10^{1 - \alpha}$ times the
area before. That is a [geometric sum](../sequences_sums/README.md#geometric-sums). It is finite if the factor is below 1:

> **From $x = 1$ on, the tail $x^{-\alpha}$ has a finite area if $\alpha > 1$, and an infinite one if $\alpha \le 1$.**

The area of an exponential tail $e^{-t/\tau}$ (read $\tau$ as "tau") is always finite: $-\tau e^{-t/\tau}$ is an antiderivative, so the area from 0 to
∞ is $0 - (-\tau) = \tau$. But suppose that every session lasts at least 1 minute, and the share $\frac1t$ of them lasts longer than $t$ minutes. Then
the average session is *infinitely* long, and your measured average keeps growing, the longer you measure
([Zipf, Pareto](../distributions/README.md#zipf-pareto-and-the-8020-rule)).

![The curves 1/x and 1/x² look alike, but only one area stays finite](images/endless.svg)

**What to look at:** on the left both curves go to 0, and the picture does not tell you which area is finite. On the right you walk farther and
farther: the red line climbs for ever, by 4.6 for each factor of 100.

**No formula? Take strips, but with better tops.** Which share of a [bell curve](../distributions/README.md#the-normal-distribution) lies between 0
and 1 standard deviation above the mean? That is the area under $\varphi(z) = \frac{1}{\sqrt{2\pi}} e^{-z^2/2}$ ("phi of z"). It has no antiderivative
that you could write with powers, roots, $e$, $\ln$ and sine. (Liouville proved in the 1830s that there are such curves. That the bell is one of them
follows from his theorem. We do not prove it here.) So let the computer add up strips. The top of a strip can be better than flat at the left edge:

| Top of the strip from $x$ to $x + h$ | Its area | The bell from 0 to 1 with 2 strips | Twice the strips: the error is about |
|---|---|---|---|
| flat, as high as the left edge | $h \cdot f(x)$ | 0.3755 | 2 times smaller |
| a straight line across (**trapezoid rule**) | $h \cdot \frac{f(x) + f(x + h)}{2}$ | 0.3363 | 4 times smaller |
| flat, as high as the middle (**midpoint rule**) | $h \cdot f(x + \frac{h}{2})$ | 0.3439 | 4 times smaller |
| two parts midpoint, one part trapezoid (**Simpson's rule**) | $\frac{h}{6} \big( f(x) + 4 f(x + \frac{h}{2}) + f(x + h) \big)$ | 0.34136 | 16 times smaller |
| the true area | | 0.34134 | |

(The last column needs a smooth curve and narrow strips. A jump or a corner spoils it: try `./run integrals/strips --curve jump`.)

With Simpson's rule even *one* strip is good, and you can do it by hand. The bell is 0.3989 high at 0, 0.3521 at 0.5 and 0.2420 at 1:
$\frac16 (0.3989 + 4 \cdot 0.3521 + 0.2420) = 0.34155$. Both sides of the mean together: 68.3%, the famous number.

All these rules multiply heights by weights and add up: $\int f \approx \sum_i w_i f(x_i)$. Many books call the distance between two neighbouring
points $h$, and that is only half a strip. Then Simpson's rule reads $\frac{h}{3} (f_0 + 4 f_1 + 2 f_2 + 4 f_3 + \dots + 4 f_{n-1} + f_n)$, with an
even $n$. The replication module of system-design checks its formula for late heartbeats in this way. (A heartbeat is a short message, "I am alive",
that a server sends every second or so.)

**Where does this mix come from?** Look at a curve that bends. The straight line across is wrong in one direction, the flat top in the other
direction, and the first error is twice as large as the second one. So two parts of the flat top and one part of the straight line cancel both errors.

![One strip with two tops, the errors for more and more strips, and the tail of the bell curve](images/rules.svg)

**What to look at:** on the left, the red part is twice as large as the two green corners together. In the middle, a steeper line means that the error
disappears faster: with 16 strips Simpson's rule has 8 right digits. The right picture belongs to "The far tail" below.

<details><summary>The calculation: why "twice", and why 4 and 16 times smaller (you can skip it at the first reading)</summary>

Put the middle of a strip at 0. Close to it the curve is about $f(0) + f'(0) \thinspace t + \frac12 f''(0) \thinspace t^2$
([Taylor](../derivatives/README.md#small-changes-linear-approximation)). For the first two parts, a straight line, midpoint and trapezoid are both
exact. Only the bend $\frac12 f'' t^2$ makes an error:

- *The true area* under the bend: $\frac16 f'' t^3$ is an antiderivative, and from $-\frac{h}{2}$ to $\frac{h}{2}$ this gives $\frac{1}{24} f'' h^3$.
- *Midpoint* sees the height 0. It misses all of it: $-\frac{1}{24} f'' h^3$. (With $h = 1$ this is the error of one bar in the
  [last lesson](#sums-and-integrals).)
- *Trapezoid* sees the height $\frac18 f'' h^2$ at both edges and gets $\frac18 f'' h^3$. That is too much, by $+\frac{2}{24} f'' h^3$.

The second error is twice the first one, with the other sign, so Simpson's mix cancels them. The next part of the curve, with $t^3$, makes no error at
all, because its left half is minus its right half. So the first error of Simpson's rule comes from $t^4$, and in one strip it contains $h^5$.

Now make the strips half as wide. For midpoint and trapezoid the error of one strip contains $h^3$, so it becomes 8 times smaller. But there are twice
as many strips. Together: $8 / 2 = 4$ times smaller. For Simpson's rule it is $32 / 2 = 16$ times. (For the left edge it is $4 / 2 = 2$ times, because
there already the slope makes an error, $\frac12 f' h^2$ in each strip.)

</details>

**The far tail.** The
[phi detector](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning) measures the
silence since the last heartbeat. How likely is a healthy server to be silent for even longer? If the silence is $z$ standard deviations above the
mean, that is the area to the right of $z$, without end. (The detector is named after its alarm level, another phi. It counts the zeros: level 8 means
a chance of $10^{-8}$.) Where can a program stop adding strips? Let $z$ be a positive number, and look at the part to the right of it. There every $x$
is at least $z$, so $\varphi(x)$ is at most $\frac{x}{z} \varphi(x)$. And $x \thinspace \varphi(x)$ has the antiderivative $-\varphi(x)$. So the
whole tail is smaller than $\frac{\varphi(z)}{z}$. At $z = 5.61$ this says $1.04 \cdot 10^{-8}$, and the truth is $1.01 \cdot 10^{-8}$. So an alarm
of level 8 comes at 5.61 standard deviations. A healthy server sets it off only once in 100 million heartbeats, if the bell curve is right. At
$z = 15$ less than $10^{-50}$ is left, so stop there.

In C++ the library does the work:

```cpp
double tail = 0.5 * std::erfc(z / std::sqrt(2.0));   // chance to be more than z standard deviations above the mean
```

`erfc` is the *complementary error function*: the area under $\frac{2}{\sqrt\pi} e^{-t^2}$ to the right of its argument. This is the same bell, only
$\sqrt2$ times narrower, so $z$ is divided by $\sqrt2$. The whole area under this curve is 2, so the result is halved. Do not calculate "1 minus the
share below z" instead: at $z = 9$ a `double` gives 0, although the tail is $1.1 \cdot 10^{-19}$.

The [chi-square test](../inference/README.md#chi-square-do-the-counts-fit) needs a relative, the *incomplete gamma function*: the area under
$t^{a-1} e^{-t}$ to the right of a point. Its p-value is this area to the right of $\frac{\chi^2}{2}$, divided by the whole area, and $a$ is half the
number of degrees of freedom. For one degree of freedom it is again an `erfc`. In the observability module, two groups that should have been equally
large gave $\chi^2 = 38.7$, and `erfc(sqrt(38.7 / 2))` is $4.9 \cdot 10^{-10}$. So something in this experiment is broken.

**Careful.** *"The curve goes to 0, so its area is finite."* The curve $\frac1x$ goes to 0, too, and its area passes every number. A second trap waits
for programs: *"100 strips from −1,000 to 1,000 are plenty for a bell curve."* The strips are 20 wide, with their middles at −10, 10, 30 and so on,
and there the bell is practically 0. So the program answers 0 instead of 1. First find out where the curve is not 0.

**Your turn.** A call lasts longer than $t$ seconds with the chance $e^{-t}$. That is 1 s on average. The client gives up after 2 s. (a) How long does
a call hold a thread, on average? (Cut the tail at 2.) (b) On a bad day the chance is $\frac{1}{1 + t}$. How long is it now, with the timeout and
without it? ($\ln(1 + t)$ has the slope $\frac{1}{1 + t}$.)

<details><summary>Answer</summary>

(a) The area from 0 to 2: $1 - e^{-2} = 0.86$ s. (b) With the timeout $\ln 3 - \ln 1 = 1.10$ s. Without it the area up to $b$ is $\ln(1 + b)$, and
this has no limit: the average is infinite. A timeout turns an infinite average into a small one.

</details>

**Where it is used.**
[architecture: writes lost when a region dies](https://github.com/aman1117/system-design/blob/main/architecture/README.md#11-multi-region-active-passive-active-active-and-data-residency) ·
[reliability: how many tries a call needs on average](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[replication: a chance of 1 in 100 million, checked with strips](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning) ·
[observability: a p-value of 4.9e-10 stops an experiment](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The sum of all points of the chart is the number of requests." | With one point per minute instead of every 5 minutes, the sum is 5 times as large. | Height times width. Look at the unit. |
| "The queue is longest when the most jobs arrive." | The rush began at 12:00. The queue was longest at 21:00. | It grows until the arrivals fall below the capacity. |
| "The average load is below the capacity, so there is no queue." | 289 against 400 per second, and still 3 million jobs wait. | Look at the area above the capacity. |
| "The area is F(b)." | For e to the power −t this gives a negative area. | F(b) − F(a). |
| "The average lies in the middle between start and end." | The copy is fresh for 63% of the time, not 68%. | Area divided by width. |
| "Ten days are more data than seven, so they are better." | 114 or 128 orders, although nothing changes. | Whole periods. |
| "The curve goes to 0, so the area is finite." | Under 1/x each factor of 10 adds 2.3, for ever. | It must fall fast enough. For a power of x: faster than 1/x. |
| "There is no formula, so I can't know the area." | With Simpson's rule, 16 strips give 8 digits of the bell curve. | Middles for a quick estimate, Simpson's rule for many digits. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* An autoscaler runs 10 servers from 0:00 to 8:00, 40 servers from 8:00 to 20:00 and 20 servers until midnight. That is
$80 + 480 + 80 = 640$ server-hours. A fixed fleet of 40 servers needs … server-hours, which is … % more.

<details><summary>Answer</summary>

$40 \cdot 24 = 960$ server-hours, 50% more.

</details>

**2.** *(Finish the last two steps.)* After a bad deployment, errors arrive at a rate of $3 t^2$ per second. The function $t^3$ has this slope. So
from $t = 2$ to $t = 5$ there are $5^3 - 2^3 = \dots$ errors, and that is … errors per second on average.

<details><summary>Answer</summary>

$125 - 8 = 117$ errors. Divided by 3 seconds: 39 per second. (The middle between start and end, $(12 + 75) / 2 = 43.5$, is too high.)

</details>

**3.** A cache keeps every value for 60 s. The original changes at random, once in 5 minutes on average. The reads come evenly. Which share of them
gets the right value? Can you also estimate it in your head?

<details><summary>Answer</summary>

After $t$ seconds the value is right with the chance $e^{-t/300}$. The area from 0 to 60 is $300 \cdot (1 - e^{-0.2}) = 54.38$. Divided by 60: 90.6%.
In your head: take the middle, after 30 s. $e^{-0.1}$ is about $1 - 0.1 + 0.005 = 0.905$
([Small changes](../derivatives/README.md#small-changes-linear-approximation)). That is the midpoint rule with a single strip.

</details>

**4.** At noon 200 jobs per second more arrive than the workers can finish. One hour before and one hour after noon it is exactly as many as they can
finish. At 11:00 the queue is empty. From then on the excess is $200 (1 - x^2)$ per second, $x$ hours after noon. When is the queue longest, how long
is it then, and when is it empty again?

<details><summary>Answer</summary>

The excess is the slope of the queue. So the queue is longest where the excess falls through 0
([Curvature, minima and convexity](../derivatives/README.md#curvature-minima-and-convexity)): at 13:00. An antiderivative is
$200 (x - \frac{x^3}{3})$. From $x = -1$ to $x = 1$ this is $133.3 - (-133.3) = 266.7$, in (jobs per second) times hours. Times 3,600: 960,000 jobs.
It is empty when the area from the start is 0 again, that is when $x - \frac{x^3}{3}$ is back at $-\frac23$. Try $x = 2$: $2 - \frac83 = -\frac23$. So
at 14:00. Two hours to fill, one hour to empty.

</details>

**5.** You send the same request to two servers and take the faster answer. An answer takes longer than $t$ ms with the chance $e^{-t/10}$, and the
servers are independent. How long do you wait on average? How long would it be with one server?

<details><summary>Answer</summary>

You wait longer than $t$ only if *both* take longer: $e^{-t/10} \cdot e^{-t/10} = e^{-t/5}$
([The fastest, the slowest, the k-th](../distributions/README.md#the-fastest-the-slowest-the-k-th)). The area under this tail is 5 ms. With one server
it is 10 ms.

</details>

**6.** A cache holds the best 10,000 of a million keys. Compare two worlds: the popularity falls like $\frac1r$, or it falls like $\frac{1}{\sqrt r}$.
Which share of the reads does the cache answer in each? ($2 \sqrt x$ has the slope $\frac{1}{\sqrt x}$.)

<details><summary>Answer</summary>

For $\frac1r$ use $\ln n + 0.577$ ([Harmonic sums](../sequences_sums/README.md#harmonic-sums)): $9.79 / 14.39 = 68$%. For $\frac{1}{\sqrt r}$ the sums
are about $2 \sqrt n$, so the share is $\sqrt{10{,}000 / 1{,}000{,}000} = 10$%. The same cache, and a completely different result. Measure the
exponent before you promise a hit ratio.

</details>

**7.** A service gets 1,000 requests per second from Monday to Friday and 400 at weekends. A report compares the last 30 days with the 30 days before,
and it says: "The traffic fell by almost 5%." What could have happened?

<details><summary>Answer</summary>

Maybe nothing. 30 days are 4 weeks and 2 days. The two extra days can be weekdays in one period and a weekend in the other:
$(22 \cdot 1000 + 8 \cdot 400) / 30 = 840$ against $(20 \cdot 1000 + 10 \cdot 400) / 30 = 800$. That is 4.8% less. Compare 28 days with 28 days.

</details>

**8.** Your monitoring was broken. You know the request rate at three moments only: 300 per second at 10:00, 450 at 10:10 and 480 at 10:20. Estimate
the number of requests in these 20 minutes, first with straight lines, then with Simpson's rule.

<details><summary>Answer</summary>

One strip between two points is 600 s wide. Straight lines: $600 \cdot \frac{300 + 450}{2} + 600 \cdot \frac{450 + 480}{2} = 504{,}000$. Simpson's
rule: $\frac{600}{3} \cdot (300 + 4 \cdot 450 + 480) = 516{,}000$. The curve bends downward, so the straight lines run below it.

</details>

**9.** All calls take at least 1 second. The share of calls that take longer than $t$ seconds is (a) $\frac{1}{t^2}$, (b) $\frac{1}{\sqrt t}$. What is
the average time of a call? What is it with a timeout of 100 s?

<details><summary>Answer</summary>

In both cases the first second counts fully: 1. (a) From 1 on, $-\frac1t$ has the slope $\frac{1}{t^2}$, so the tail adds $0 - (-1) = 1$. The average
is 2 s. With the timeout it is $1 + 1 - 0.01 = 1.99$ s, almost the same. (b) The tail adds $2 \sqrt b - 2$ up to $b$, and that has no limit. With the
timeout it is $1 + 20 - 2 = 19$ s. The first service hardly notices the timeout, the second one needs it.

</details>

**10.** *(Explain it.)* A friend asks: "An area is a size and a slope is a direction. How can one undo the other?" Answer in three sentences.

<details><summary>One possible answer</summary>

Let the area grow to the right, and ask how fast it grows. At each moment one thin strip is added, and it is as high as the curve, so the speed of the
growth is the height of the curve. If I know a function that grows with exactly this speed, then its total growth from start to end is the whole area.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What does the sign ∫ mean? Explain it to a programmer.</summary>

A `for` loop that adds height times width for very many, very thin strips under a curve. If the height is a rate, for example requests per second, and
the width is a time, the result is an amount. The exact value is what the loop settles at when the strips get thinner.

</details>

<details><summary>2. Your workers can finish 400 jobs per second, and the average load is 289 per second. At 21:00 customers complain that their jobs are hours old. How can that be?</summary>

The jobs do not come evenly. During the day more than 400 per second arrive, and the area above the capacity piles up. The queue grows until the
arrivals fall below 400, so it is longest after the rush, not in it. It is empty only when the spare capacity has worked off the same area. More
workers during the day help, a better average does not.

</details>

<details><summary>3. Why is an integral the opposite of a derivative?</summary>

Let the area grow to the right by a tiny width $h$. The new piece is a strip that is about as high as the curve. So its area divided by $h$ is the
height of the curve: the slope of the area is the curve itself. That is why you can look for a function with the given slope and subtract its value at
the start from its value at the end.

</details>

<details><summary>4. With XFetch, requests refresh a cached value before it expires. Why does each refresh cost about 2.7 calls, and why does the traffic not matter?</summary>

The starts come at a rate that grows exponentially towards the end. The first one comes when about one start was to be expected, so with more traffic
it simply comes earlier. While it runs for $\delta$ seconds, the rate grows by the factor $e^{1/\beta}$, and the area in this time is
$e^{1/\beta} - 1$ on average. Together with the first one that is $e = 2.72$ for $\beta = 1$. A larger $\beta$ gives fewer calls, but refreshes
earlier. With very little traffic the value expires before anybody comes.

</details>

<details><summary>5. You renew a copy every I hours. The original changes at random, λ times per hour on average. How fresh is the copy?</summary>

After $t$ hours it is fresh with probability $e^{-\lambda t}$. The average over the interval is the area divided by the width:
$\frac{1 - e^{-\lambda I}}{\lambda I}$. If the original changes once per interval on average, that is 63%. If $\lambda I$ is small, it is about
$1 - \frac{\lambda I}{2}$.

</details>

<details><summary>6. How do you calculate the best possible hit ratio of a cache for a billion keys that follow Zipf's law?</summary>

It is the sum of the weights of the cached keys divided by the sum of all weights. I add the first terms one by one, because the curve is steep there,
and take one area for the rest: from half a step before the first to half a step after the last term. For the exponent 1 this area is a logarithm. The
result is right to four digits after ten additions.

</details>

<details><summary>7. A region dies, and it copied its writes to another region asynchronously. How many writes do you lose on average? What do you have to know?</summary>

The write rate times the average delay, for example 1,000 per second times 0.5 s, so 500 writes. A write from $s$ seconds ago is lost if its delay is
longer than $s$. Adding up the probability "longer than s" over all $s$ gives the average delay, whatever the distribution is. The shape matters only
for the bad cases.

</details>

<details><summary>8. Can something that never takes infinitely long have an infinite average?</summary>

Yes. If the share of sessions that last longer than $t$ falls like $\frac1t$, every single session is finite, but the area under the tail grows
without limit, by the same amount for each factor of 10. The measured average then never settles. In practice I use a timeout or a limit, because it
cuts the tail off, and I report percentiles.

</details>

<details><summary>9. There is no formula for the area that you need. What do you do, and how do you know that the result is good?</summary>

I add up strips with the midpoint rule or Simpson's rule. Then I double the number of strips. For a smooth curve the error should fall by a factor of
4 or 16, so the change tells me how far off I am. I test the code with a curve whose area I know. For an endless tail I show that the part I cut off
is small enough.

</details>

## Resources

- [3Blue1Brown: Integration and the fundamental theorem of calculus](https://www.3blue1brown.com/lessons/integration): a car, its speed and the way it
  goes, with moving pictures. The next chapter, [What does area have to do with slope?](https://www.3blue1brown.com/lessons/area-and-slope), is about
  the average of a function.
- [MIT 18.01SC, Unit 3: The definite integral and its applications](https://ocw.mit.edu/courses/18-01sc-single-variable-calculus-fall-2010/pages/unit-3-the-definite-integral-and-its-applications/):
  videos and problems with solutions about rectangles, the fundamental theorem, averages and numerical integration.
- [Paul's Online Notes: Area problem](https://tutorial.math.lamar.edu/Classes/CalcI/AreaProblem.aspx): one area with left edges, right edges and
  middles, calculated step by step.
- [Optimal Probabilistic Cache Stampede Prevention](https://cseweb.ucsd.edu/~avattani/papers/cache_stampede.pdf) by Vattani, Chierichetti and
  Lowenstein (2015): the paper behind the early refresh.
- Next in this repo: [Gradients and backpropagation](../backprop/README.md) or, for system design, [Queues](../queueing/README.md).
