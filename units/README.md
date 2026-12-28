# Units, rates and estimates

How many servers? How many terabytes? What does it cost? In a system-design interview you answer these questions with a few multiplications. The
arithmetic is easy. What goes wrong is the units: somebody reads bits as bytes, "per day" as "per second", or an average as a peak.

This module teaches one method that protects you from these mistakes, also under pressure. Every lesson uses it:

> 1. **Write** every number with its unit.
> 2. **Cancel:** multiply and divide until only the unit you want is left.
> 3. **Round** early: one or two digits and a power of ten.
> 4. **Check** the size of the result by a second route.

**After this module** you can turn a vague question into servers, bytes and dollars in a few minutes. You can also say how wrong your numbers may be,
and which guess matters most.

**Before you start:** you need powers of ten ([Powers of ten and powers of two](../notation/README.md#powers-of-ten-and-powers-of-two)) and percent
([Percent and percentage points](../notation/README.md#percent-and-percentage-points)). Quick test: if $10^8 \cdot 10^2 / 10^5 = 10^5$ and "30% is
0.3" make sense to you, you are ready. In this module 1 KB is 1,000 bytes and 1 MB is 1,000 KB.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Units and conversions](#units-and-conversions) | How long does it take to copy 300 GB at 60 Mbit/s? |
| ★ [Rates: amount, time and rate](#rates-amount-time-and-rate) | A cable becomes ten times as fast. Does the data arrive ten times earlier? |
| ★ [Ratios and amplification](#ratios-and-amplification) | How can saving 16 kB write 7.8 MB to disk? |
| ★ [Peaks, averages and headroom](#peaks-averages-and-headroom) | Six servers can carry the average load. How many do you buy? |
| ★ [Cost models](#cost-models) | What do a million tokens cost on a rented GPU? |
| [Budgets: splitting a total](#budgets-splitting-a-total) | Ten calls of 30 ms each: do they fit into 200 ms? |
| ★ [Rounding, significant digits and error](#rounding-significant-digits-and-error) | A day does not have 100,000 seconds. When does that matter? |
| [Fermi estimates](#fermi-estimates) | How large is the network of a video site, from two numbers? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `estimate_visual.cpp` | **Step by step in your terminal:** one complete estimate, from the first number to the check. Press Enter for each step. |
| `cancel.cpp` | A calculator that carries units. Type the factors of your own estimate and see what cancels. |
| `guesses.cpp` | Multiplies rough guesses and shows how wrong the product usually is. |
| `units.hpp`, `day.hpp` | A C++ number that carries its unit, and a made-up day with a peak. The programs use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module units`). |
| `units_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** one lesson a day. Cover the text and do its *Your turn*. Run `./run units/estimate_visual` before the last lesson. After that, do
one estimate a day from the [43 interview problems](https://github.com/aman1117/system-design/blob/main/interviews/README.md#7-the-43-problems).

---

## Units and conversions

**The question.** On 31 January 2017 an engineer at GitLab deleted about 300 GB of the production database by mistake. The best copy was on another
machine, and its disks could only send about 60 Mbit/s. How long does it take to copy 300 GB at 60 Mbit/s? Guess first: one and a half hours, or
eleven?

**Small example.** Take 6 MB and a link of 2 Mbit/s. A large B means byte. "bit" means bit, and many texts write only a small b. One byte has 8 bits.

- Bytes to bits: 6 MB times 8 bits per byte is 48 Mbit.
- The link sends 2 Mbit in every second. So it needs $48 / 2 = 24$ s.

Now the same for GitLab. This time every number keeps its unit, above or below a line:

![Four fractions: bytes, bits and seconds are struck out, hours are left](images/cancel.svg)

**What to look at:** a unit that stands once above and once below a line is struck out. Only hours are left: 11.1 h. Whoever forgets the 8 promises
1.4 h. (It really took [about 18 hours](https://about.gitlab.com/blog/postmortem-of-database-outage-of-january-31/). The report does not say exactly
how much was copied. But 11 has the right size, and 1.4 has not.)

**In symbols.** Every conversion gives you a fraction that is worth 1:

```math
1\ \text{B} = 8\ \text{bit} \quad\text{so}\quad \frac{8\ \text{bit}}{1\ \text{B}} = 1 \qquad\qquad 1\ \text{h} = 3{,}600\ \text{s} \quad\text{so}\quad \frac{1\ \text{h}}{3{,}600\ \text{s}} = 1
```

"Eight bits per byte is one." You may multiply by such a fraction, or by the same fraction upside down. Take the one that cancels. In the picture the
speed of the link stands upside down, because we divide by it.

These numbers are worth knowing by heart:

| | Exactly | In your head |
|---|---|---|
| 1 day | 86,400 s | $10^5$ s (16% too much) |
| 1 month of 30 days | 2,592,000 s | $2.6 \cdot 10^6$ s |
| 1 year | 31,536,000 s | $3 \cdot 10^7$ s (5% too little) |
| 1 million per day | 11.6 per second | 12 per second |
| 1 month on a cloud bill | 730 h | a year has 8,760 h; divide by 12 |
| 1 Gbit/s | 125 MB/s | divide bits by 8 |
| 1 s | 1,000 ms = $10^6$ µs = $10^9$ ns | |

**Why it is true** that units cancel like numbers. Four small steps:

1. "300 GB" is a product: 300 times the amount "1 GB".
2. 8 bits and 1 byte are the same amount of data. So the fraction has the same thing above and below the line, and its value is 1.
3. Multiplying by 1 changes nothing. The data stay the same, they only get another name.
4. In a product you may change the order. So you can write the B of "300 GB" exactly above the other B, and B / B = 1. In the same way you cancel the
   7 in $\frac{5 \cdot 7}{7 \cdot 3} = \frac{5}{3}$.

Adding is different. You can't add 5 s and 3 MB, and here is the reason. A true statement about the world stays true when you measure in another unit.
Write the 5 s as 5,000 ms. The "sum" was $5 + 3$ and is now $5{,}000 + 3$, although nothing has changed in the world. So it never meant anything. This
gives a test for every formula: **both sides of an equation, and all parts of a sum, must have the same unit.** The test is called **dimensional
analysis**. C++ does this test for times: with `std::chrono`, `5s + 3` does not compile.

**A strong trick: let the units find the formula.** You send data at 10 Gbit/s, and the first answer comes back after 80 ms. How many bytes have you
sent by then? You want an amount. You have bit/s and s. Only multiplying removes the seconds: $10^{10} \cdot 0.08 = 8 \cdot 10^8$ bit. Divide by 8
bits per byte: 100 MB.

**Careful.** *"The units are right, so the answer is right."* No. Units find a wrong formula. They don't see a wrong number, and they don't see a
missing factor that has no unit: 3 copies, a peak of 3 times the average, or the 2 between one multiply-add and its two operations. Give counts a unit
too: users, posts, tokens. A training loss of 26.8 *per 25 characters* and one of 1.07 *per character* are the same loss.

**Your turn.** A monitoring system watches 10 million series. Each series sends one value every 10 s, and a value takes 16 bytes. How many bytes is
that per day?

<details><summary>Answer</summary>

One series sends $86{,}400 / 10 = 8{,}640$ values per day. $10^7$ series × 8,640 values per series and day × 16 bytes per value: series cancel, values
cancel, bytes per day are left. $10^7 \cdot 8{,}640 \cdot 16 = 1.4 \cdot 10^{12}$ bytes, that is 1.4 TB per day. Check your own chains with the
calculator:

```bash
./run units/cancel "10 M series" "8640 value/series/day" "16 B/value"
```

</details>

**Where it is used.**
[postmortems: GitLab's night with 60 Mbit/s](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#6-gitlab-wrong-host-delete-backups-that-did-not-work-2017-01-31) ·
[estimation: bits, bytes and rules of thumb with their error](https://github.com/aman1117/system-design/blob/main/estimation/README.md#3-powers-of-two-units-and-rules-of-thumb) ·
[observability: 1.4 TB of measurements a day](https://github.com/aman1117/system-design/blob/main/observability/README.md#7-storing-time-series-gorilla-compression) ·
[distributed: a training run that needs 3.8 years on one GPU](https://github.com/aman1117/ml/blob/main/distributed/README.md#1-why-distributed-training-the-two-walls) ·
[tokenizer: from loss per token to bits per byte](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#8-bits-per-byte-comparing-models-across-tokenizers)

---

## Rates: amount, time and rate

**The question.** You send 1 MB from New York to London through a cable that carries 1 Gbit/s. The last byte arrives after 36 ms. You rent a cable
that is ten times as fast. When does the last byte arrive now: after 4 ms, 18 ms or 29 ms?

**Small example.** A worker resizes 120 pictures in 60 seconds. A **rate** says how much happens in one unit of time.

- Its rate is $120 / 60 = 2$ pictures per second.
- In 5 minutes it does $2 \cdot 300 = 600$ pictures.
- For 900 pictures it needs $900 / 2 = 450$ s.
- For one picture it needs $1 / 2 = 0.5$ s.

Four questions, one formula. Now the cable. Two different times add up:

- **Pushing** the data into the cable. What a cable carries per second is its **bandwidth**. 1 MB is 8 Mbit, and $8 / 1{,}000 = 0.008$ s. This is size
  divided by bandwidth: 8 ms.
- **Travelling.** Light in glass covers about 200 km in one millisecond, and London is about 5,600 km away. $5{,}600 / 200 = 28$ ms. This is distance
  divided by speed.

Together 36 ms. The fast cable shortens only the first part: $0.8 + 28 = 28.8$ ms.

![The way of 1 MB from New York to London, drawn as a band over time, for two cables](images/link.svg)

**What to look at:** the blue band is the data on its way. More bandwidth makes the band thinner, but not steeper: its slope is the speed of light in
glass.

**In symbols.** One formula in three forms:

```math
\text{amount} = \text{rate} \times \text{time} \qquad\qquad \text{rate} = \frac{\text{amount}}{\text{time}} \qquad\qquad \text{time} = \frac{\text{amount}}{\text{rate}}
```

"Amount is rate times time": 600 pictures = 2 pictures per second × 300 s. For a single piece the last form says $T = 1 / f$. The **period** $T$ (how
long one takes, 0.5 s) is one over the **frequency** $f$ (how many per second, 2). Many formulas in both repos are this one:

| You look for | Formula | Example |
|---|---|---|
| time of a transfer | size / bandwidth | 14 GB of model weights at 2 TB/s: 7 ms |
| delay over a distance | distance / speed | 5,600 km at 200 km/ms: 28 ms |
| waiting for round trips | number × round trip | 8 round trips of 40 ms: 320 ms |
| average rate | total / time | $7 \cdot 10^{12}$ messages a day: 81 million per second; 842 calls in 0.1 s: 8,420 per second |
| highest rate, one at a time | 1 / time for one | a commit waits 100 ms: at most 10 per second |
| growing backlog | (rate in − rate out) × time | $(1{,}500 - 1{,}000)$ events per second for 20 s: 10,000 events |
| time to catch up | backlog / (rate out − rate in) | $10{,}000 / (1{,}000 - 800) = 50$ s |
| how long a store lasts | amount / rate | 800 entries, 80 new ones per day: 10 days |
| failures per machine and time | events / (machines × time) | 419 failures of 16,384 GPUs in 54 days: one per 50,700 GPU-hours |
| growth per step (slope) | change of output / change of input | 100 ms more per round trip make a page 600 ms slower: it makes 6 round trips |
| the cheaper side | compare two rates | an author posts 0.4 times a day, a follower looks 10 times a day: do the work when somebody posts |

"Per" does not have to mean time: 3 lost orders per 1,000 orders is a rate too. And look at the backlog. If the rate in is larger than the rate out,
or just as large, you never catch up, however long you wait.

**Why it is true.** First let the rate stay the same. "2 pictures per second" means that every second adds 2. After 3 seconds you have
$2 + 2 + 2 = 2 \cdot 3$. Adding the same number again and again is multiplying, so amount = rate × time. Divide both sides by the time, and you get
the second form. Divide by the rate instead, and you get the third. Put 1 for the amount, and one piece takes 1 / rate.

What if the rate changes all the time? Then the **average rate** is *defined* as total / time. So average rate × time = total is exactly true,
whatever happened in between. That is why a daily average is enough to compute the storage of a year. It only hides the busiest moment
([Peaks, averages and headroom](#peaks-averages-and-headroom)). How to add up a changing rate:
[Area and accumulation](../integrals/README.md#area-and-accumulation).

And why do the two times of the cable add up? Follow the last byte. First it waits until all bytes before it are in the cable (size / bandwidth). Then
it travels (distance / speed). One happens after the other.

**Careful.** *"The service finishes 2,000 requests per second, so one request takes 0.5 ms."* No. 0.5 ms is the time *between two finished requests*.
100 workers that need 50 ms for each request also finish 2,000 per second. Only a single worker needs 1 / rate for one piece. How many requests are
inside at once is [Little's law](../queueing/README.md#littles-law).

**Your turn.** A part of a database, 410 GB, must move to another machine. The copy may use only 100 MB/s, so that the users notice nothing. How long
does it take? What rate do you need, in Gbit/s, to finish in 10 minutes?

<details><summary>Answer</summary>

$410 \cdot 10^9 / (100 \cdot 10^6) = 4{,}100$ s, that is 68 minutes. For 10 minutes: $410 \cdot 10^9 / 600 = 683 \cdot 10^6$ bytes per second. Times
8: 5.5 Gbit/s, more than half of a network card of 10 Gbit/s.

</details>

**Where it is used.**
[networking: New York–London and back takes at least 56 ms](https://github.com/aman1117/system-design/blob/main/networking/README.md#1-what-happens-when-you-type-a-url-count-the-round-trips) ·
[serving: 7 ms to read all weights once](https://github.com/aman1117/ml/blob/main/serving/README.md#2-inference-math-2n-flops-the-kv-cache-memory-bandwidth) ·
[partitioning: moving a fifth of the data takes 8.3 hours](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#6-how-many-partitions-fixed-dynamic-or-proportional-to-nodes) ·
[stream processing: a burst fills a queue, and then it drains](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#14-backpressure) ·
[reliability: 10,000 servers lose about 9 a day](https://github.com/aman1117/system-design/blob/main/reliability/README.md#1-failure-is-normal-the-arithmetic-of-staying-up)

---

## Ratios and amplification

**The question.** In October 2021 the game platform Roblox was down for 73 hours. One of the reasons was a small database inside the system. It saved
at most 16 kB of new data at a time, and every time it also wrote its list of free pages, 7.8 MB
([Roblox's report](https://about.roblox.com/newsroom/2022/01/roblox-return-to-service-10-28-10-31-2021)). How many bytes went to disk for one useful
byte: 5, 50 or 500?

**Small example.** A **ratio** says how many times one number fits into another. Use the same unit for both: 7,800 kB / 16 kB ≈ 490. So almost 500,
and more when less than 16 kB was saved. The ratio of the work that is done to the work that was asked for is called an **amplification factor**.

Often it grows in steps. One page view calls 4 services, and each service asks the database 3 times. That makes $4 \cdot 3 = 12$ queries.

![A tree with 12 queries under one page view, and two squares of very different size](images/amplification.svg)

**What to look at:** on the left, the factors multiply from level to level. On the right, both squares are drawn to scale: the small one is the data,
the large one is what was written with it.

A ratio also takes you from a case you know to a new one.

- 3 servers carry 12,000 requests per second. How many do you need for 20,000? $3 \cdot \frac{20{,}000}{12{,}000} = 5$. More load, more servers:
  **direct proportion**.
- 4 workers need 6 hours for a job. How long do 12 workers need? $6 \cdot \frac{4}{12} = 2$ hours. More workers, less time: **inverse proportion**.

**In symbols.** Let $y_1$ belong to $x_1$, and $y_2$ to $x_2$. The number $k$ stays the same:

```math
\text{direct: } y = k \cdot x \quad\text{so}\quad y_2 = y_1 \cdot \frac{x_2}{x_1} \qquad\qquad \text{inverse: } y = \frac{k}{x} \quad\text{so}\quad y_2 = y_1 \cdot \frac{x_1}{x_2}
```

"Twice the $x$ gives twice the $y$", and "twice the $x$ gives half the $y$". For the workers, $x_1 = 4$, $y_1 = 6$ hours and $x_2 = 12$. Here
$k = 4 \cdot 6 = 24$ worker-hours: the size of the job.

**Why it is true.** *Direct:* $y_1 = k x_1$ and $y_2 = k x_2$. Divide the second equation by the first, and $k$ cancels:
$\frac{y_2}{y_1} = \frac{x_2}{x_1}$. That is why you can scale a known case without knowing $k$. *Inverse:* both products are the same $k$, so
$x_2 y_2 = x_1 y_1$. Divide both sides by $x_2$.

*The chain:* 4 calls with 3 queries each are 4 groups of 3, and that is $4 \cdot 3$. It also works with averages. The total number of queries is the
number of calls times the average number per call, because this is how an average is made. But it must be the average *per call*, see *Careful*.

**Ratios that you will meet again and again:**

| Ratio | Meaning | Example |
|---|---|---|
| fan-out | copies per event | 2,315 posts per second × 200 followers = 463,000 timeline entries per second |
| bytes per item | memory = count × bytes per item | $7 \cdot 10^9$ weights × 2 B = 14 GB; $10^8$ vectors × 768 numbers × 4 B = 307 GB; the 600 million links that get most of the clicks (the **working set**) × 300 B = 180 GB of cache |
| imbalance | largest / average | The fullest machine holds 1.42 times the average. All machines must be that large, so you pay 42% more. |
| share | part / whole | 20 TB of pictures in 20.03 TB of new data: 99.85%. A hash value at a quarter of its range sits at 90 of the 360 degrees of a ring. |
| two times | one time / another | A new version goes to the next group after 60 minutes. A fault is noticed after 30 on average. Ratio 2: most faults never reach the next group. |

**Careful.** *"Twice the servers, twice the throughput."* Only if nothing is fixed and nothing is shared. Test a proportion at zero: a request with 0
bytes still takes 1 ms, so its time is not proportional to its size. That is a [straight line](../functions/README.md#straight-lines) that does not
start at 0. What sharing costs: [Limits of parallel speed-up](../complexity/README.md#limits-of-parallel-speed-up). And an average fan-out hides the
extreme: one post of an account with 100 million followers makes 100 million entries.

*"A user has 200 followers on average, so a post makes 200 copies on average."* That holds if posting often has nothing to do with having many
followers. Take two users: one has 10 followers and posts once, the other has 1,000 followers and posts 9 times. The average user has 505 followers.
But the 10 posts make $10 + 9{,}000 = 9{,}010$ copies, 901 per post. The chain needs followers per *post*, not per *user*, and famous people usually
post more. So the 463,000 in the table is a first guess, and probably too low.

**Your turn.** A storage system keeps 3 copies of everything. Each copy writes the data once to a log, and then about 10 times more while it sorts its
files in the background. Users write 200 MB/s. How much do all disks write together?

<details><summary>Answer</summary>

Inside one copy the writes *add*: $1 + 10 = 11$. The copies *multiply*: $3 \cdot 11 = 33$. So $200 \cdot 33 = 6{,}600$ MB/s, that is 6.6 GB/s. These
are the numbers of the
[key-value store interview](https://github.com/aman1117/system-design/blob/main/interviews/03-key-value-store.md#2-back-of-the-envelope-estimates).
There this factor decides how fast the disks wear out.

</details>

**Where it is used.**
[postmortems: Roblox and the list of free pages](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#16-roblox-73-hours-on-one-consul-cluster-2021-10-28) ·
[news feed: one post, 200 timeline entries](https://github.com/aman1117/system-design/blob/main/interviews/05-news-feed.md#2-back-of-the-envelope-estimates) ·
[serving: memory of a conversation, number by number](https://github.com/aman1117/ml/blob/main/serving/README.md#2-inference-math-2n-flops-the-kv-cache-memory-bandwidth) ·
[storage engines: write amplification, measured](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#10-write-read-and-space-amplification-the-rum-conjecture-measured) ·
[partitioning: imbalance is a line on the bill](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#15-principal-level-lens)

---

## Peaks, averages and headroom

**The question.** A URL shortener gets 10 billion clicks a day. On average that is $10^{10} / 86{,}400 = 115{,}741$ clicks per second. One server can
answer 20,000 clicks per second. So 6 servers are enough. Are they? How many would you buy?

**Small example.** Cut the day into four parts. Two regions are busy at different times (requests per second):

| | 0–6 h | 6–12 h | 12–18 h | 18–24 h | average | peak | peak / average |
|---|---|---|---|---|---|---|---|
| Region A | 10 | 20 | 60 | 30 | 30 | 60 | 2 |
| Region B | 60 | 30 | 10 | 20 | 30 | 60 | 2 |
| **Together** | 70 | 50 | 70 | 50 | 60 | 70 | 1.17 |

Region A alone needs machines for 60, not for its average of 30. But both regions together need machines for 70, not for $60 + 60 = 120$. Their peaks
come at different times.

![Bars for region A, region B and both together](images/regions.svg)

**What to look at:** in the third picture, one region is quiet while the other is busy. The red line would be needed only if both peaks came together.

**In symbols.** The **peak factor** $k$ is the peak divided by the average. A server can do $c$. It should be busy at most a share $u$ of the time,
the **target utilisation**:

```math
\text{servers} = \left\lceil \frac{k \cdot \text{average}}{c \cdot u} \right\rceil
```

"Peak factor times average, divided by what one server may do, rounded up." (The brackets mean
[round up](../functions/README.md#floor-ceiling-and-rounding).) For the shortener $k = 3$, $c = 20{,}000$ and $u = 0.7$:
$347{,}222 / 14{,}000 = 24.8$, so 25 servers, not 6. The 30% that stay free are called **headroom**. You need it, because
[waiting explodes near full load](../queueing/README.md#why-waiting-explodes-near-full-load). Spare machines for failures come on top
([Spare capacity: N+1 and zones](../reliability/README.md#spare-capacity-n1-and-zones)).

![The load of one day against the capacity of 6 and of 25 servers](images/headroom.svg)

**What to look at:** the red area. 6 servers fail every evening, although "on average" they are strong enough. (This day is made up. Real days often
look like a wave too: [Waves](../signals/README.md#waves).)

**Why it is true.** Three facts, each with a short reason:

1. **The peak is never below the average.** If every value were below the average, the average would be below itself. So $k \ge 1$.
2. **The peak of a sum is at most the sum of the peaks.** Take any moment. Region A is at most at its own peak, 60. Region B is at most at its own
   peak, 60. So together they are at most at 120. This holds for *every* moment, so it also holds for the busiest one. In letters, with $a_t$ and
   $b_t$ for the loads at time $t$:

   $$\max_t \left(a_t + b_t\right) \le \max_t a_t + \max_t b_t$$

3. **So a mixture is flatter.** Averages add up exactly: $30 + 30 = 60$. Peaks add up to at most 120. So the peak factor of the mixture is at most
   $120 / 60 = 2$, like the parts, and it is smaller if the peaks come at different times. (If the parts have different peak factors, the mixture is
   never above the larger one. With 2 and 5: $2 \cdot 30 + 5 \cdot 30 = 210$ is less than $5 \cdot 60 = 300$.)

**Peak or average?** Ask: *does it pile up?*

| Use the **peak** for what must keep up | Use the **average** for what piles up |
|---|---|
| servers, connections, network links | storage, wear of the disks, traffic on the monthly bill |

**How large is the peak factor?** The shorter the moment you look at, the higher the peak. The first line is measured. The others are assumptions of
the interview designs:

| | peak / average |
|---|---|
| WhatsApp in 2014: 19 billion messages a day, 342,000 per second at the peak ([source](https://highscalability.com/how-whatsapp-grew-to-nearly-500-million-users-11000-cores-an/)) | 1.6 |
| most designs, with users all over the world | 2 to 3 |
| ride-hailing in one city, Friday night | 3 to 5 |
| job scheduler, first minute of every hour | 6.6 |
| stock exchange, when it opens | 47 |

**Careful.** *"We run at 60% on average, so 40% is free."* With $k = 2$ the evening would need 120%. An average over a day says nothing about a
minute.

**Safety margins** are the same idea for a limit that you don't know exactly: stay away from it by a factor. A timeout is set to 1.5 times the slowest
normal answer. A leader's lease lasts only 0.9 of the time in which the others promise not to choose a new leader. And a data sheet shows the *highest
possible* speed of a chip. A training run may reach only 40% of it, its **efficiency**. So plan with 40%.

**Your turn.** Autocomplete: 5 billion searches a day, 6 requests per search, peak factor 3. One server answers 50,000 requests per second and should
be at most 60% busy. How many servers?

<details><summary>Answer</summary>

Average: $5 \cdot 10^9 \cdot 6 / 86{,}400 = 347{,}000$ requests per second. Peak: 1.04 million. One server may do $50{,}000 \cdot 0.6 = 30{,}000$. So
$1{,}040{,}000 / 30{,}000 = 34.7$, that is 35 servers, before spares.

</details>

**Where it is used.**
[estimation: from the peak to a number of machines](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) ·
[principal: what each part of the headroom costs](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) ·
[job scheduler: 30% of the hourly jobs start at minute 0](https://github.com/aman1117/system-design/blob/main/interviews/19-job-scheduler.md#2-back-of-the-envelope-estimates) ·
[key-value store: the peak sizes the CPUs, the average wears out the disks](https://github.com/aman1117/system-design/blob/main/interviews/03-key-value-store.md#2-back-of-the-envelope-estimates) ·
[ride-hailing: a city has a higher peak factor than the world](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#2-back-of-the-envelope-estimates)

---

## Cost models

**The question.** You rent a GPU for 2 dollars an hour. For one user it writes 140 tokens per second. Somebody else sells a million tokens for 50
cents. Can you be cheaper, with the same GPU?

**Small example.** Let the units lead. You have dollars per hour and tokens per second. You want dollars per token.

- Tokens per hour: $140 \cdot 3{,}600 = 504{,}000$, about half a million.
- 2 dollars for half a million tokens: 3.97 dollars per million. Much too expensive.
- Now many users share the GPU, and it writes 2,500 tokens per second, 9 million per hour. $2 / 9 = 0.22$ dollars per million. Cheaper than 50 cents!
- But only if it always has work. If it is busy 25% of the time, the tokens also pay for the idle hours: $2 / (9 \cdot 0.25) = 0.89$ dollars.

The GPU costs the same in all three cases. The only question is how many tokens share its hour. (Small prices are given per 1,000 or per million
pieces, so that nobody has to write 0.00000397 dollars. For ads, the price of 1,000 views is called CPM.)

**In symbols.** Most bills have two parts. The **fixed cost** $F$ is there even if nobody comes. The **variable cost** $v$ is the price of one more
unit. For $n$ units:

```math
C(n) = F + v \cdot n \qquad\qquad \frac{C(n)}{n} = v + \frac{F}{n}
```

"The total is fixed plus variable times number. One unit costs the variable part plus its share of the fixed part." A shop system costs 600 dollars a
month even without orders ($F$), and 2 dollars for every 1,000 orders ($v = 0.2$ cents):

- 10,000 orders: $600 + 20 = 620$ dollars. That is 6.2 cents per order.
- 1,000,000 orders: $600 + 2{,}000 = 2{,}600$ dollars. That is 0.26 cents per order.

![Cost per order falling with the number of orders, and a price that falls in steps](images/cost.svg)

**What to look at:** on the left, the orange share of the fixed cost almost disappears, and the 0.2 cents stay. On the right, the next GB costs what
its step says (blue). The average (orange) follows slowly.

**Why it is true.** Divide both parts of $C(n)$ by $n$. The variable part gives $v \cdot n / n = v$. The fixed part gives $F / n$: ten times as many
units, a tenth of the share. So the cost of one unit falls towards $v$ and never below it. Sharing a fixed cost like this is called **amortising**.
You meet it in many places:

- **Batching.** Every request to a message broker costs a fixed 1 ms. Put 16 KB into a request instead of 1 KB, and 16 times as many bytes share this
  millisecond: one connection carries 14 MB/s instead of 1 MB/s. (Not 16, because the bytes themselves need time too.)
- **Hardware you buy.** 1.5 million dollars, used for 36 months: about 42,000 dollars per month. (Accountants call this straight-line depreciation.)
- **Waste.** If only 60% of the runs of an AI agent solve the task, a solved task costs the price of one run divided by 0.6. The idle GPU above is the
  same: divide by the useful share.

**Prices in steps (tiers).** Cloud traffic to the internet gets cheaper with volume. (List prices of 2024, rounded: the first 10 TB of a month cost 9
cents per GB, the next 40 TB 8.5, the next 100 TB 7, all the rest 5.) Every GB pays the price of its own step, as with income tax. For 1 PB, that is
1,000,000 GB:

```math
10{,}000 \cdot 0.09 + 40{,}000 \cdot 0.085 + 100{,}000 \cdot 0.07 + 850{,}000 \cdot 0.05 = 53{,}800 \text{ dollars}
```

The next GB costs 5 cents, the **marginal cost**. The average GB costs 5.4 cents. Using 9 cents for everything gives 90,000 dollars, 67% too much.

**Careful.** *"Storage costs 2.3 cents per GB."* Read the unit again: 2.3 cents per GB **and month**. Keep one GB for three years and you pay 36
times, together 83 cents. And whatever you add this month stays on every bill that follows.

**Your turn.** A service answers 10,000 requests per second and writes 1 KB of log for each one. The log service takes 50 cents per GB. What do the
logs cost in a month of 30 days? And if you keep only 5% of them?

<details><summary>Answer</summary>

$10{,}000 \cdot 1 = 10{,}000$ KB/s, that is 10 MB/s. A month has 2,592,000 s, so that is 25.9 million MB, or 25,900 GB. Times 0.50: about 13,000
dollars per month. With 5% it is 650 dollars. This is why large systems keep only a sample of their logs.

</details>

**Where it is used.**
[serving: dollars per million tokens](https://github.com/aman1117/ml/blob/main/serving/README.md#1-what-serving-is-latency-throughput-cost) ·
[principal: price steps, and which line of a bill is the largest](https://github.com/aman1117/system-design/blob/main/principal/README.md#10-cost-modelling-and-tco) ·
[messaging: larger batches, 90 times the throughput](https://github.com/aman1117/system-design/blob/main/messaging/README.md#15-throughput-and-latency-batching-linger-and-the-end-to-end-path) ·
[URL shortener: a whole bill, line by line](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#11-cost) ·
[LLM platform: with GPUs that are always busy, a token costs a quarter](https://github.com/aman1117/system-design/blob/main/interviews/24-llm-serving-platform.md#11-cost).

When is a higher fixed cost worth it? Divide the extra cost by the saving per month, and you have the **payback time**: 819,000 dollars more at the
start and 5,750 dollars less per month need 142.4 months, almost 12 years. More in [Break-even points](../decisions/README.md#break-even-points).

---

## Budgets: splitting a total

**The question.** A page with recommendations must be ready after 200 ms. In one of its steps it asks ten sources for suggestions, and each source may
take 30 ms. Ten times 30 is already 300 ms. Is the page impossible?

**Small example.** Three calls take 20, 30 and 40 ms.

- One after the other: $20 + 30 + 40 = 90$ ms.
- All at the same time: 40 ms. You wait for the slowest one. The others are ready before.
- With 10 ms of work before the calls and 5 ms after them: $10 + 40 + 5 = 55$ ms.

So the ten sources cost 30 ms, not 300, if the page asks them at the same time. Here is the whole page:

![Steps of a page as bars on a time axis that ends at 200 ms](images/budget.svg)

**What to look at:** the blue bars wait for each other, so their lengths add up. The ten orange bars run at the same time, so only the longest one
counts. The grey part is **slack**: time that belongs to no step. A budget is also spent on the way. After 130 ms, the next service may not get 200 ms
again, but only the 70 ms that are left.

**In symbols.** For steps that take $t_1, \dots, t_n$ (here 20, 30 and 40):

```math
\text{one after the other: } t_1 + t_2 + \dots + t_n \qquad\qquad \text{at the same time: } \max(t_1, t_2, \dots, t_n)
```

"The sum of all times" or "the largest time". And if you want to split a total $B$ by weights $w_1, \dots, w_n$, then part number $i$ gets

```math
B \cdot \frac{w_i}{w_1 + w_2 + \dots + w_n}
```

"The total times its own weight, divided by all weights." With equal weights everybody gets $B / n$. Four customers with the weights 1, 1, 2 and 4
share $B = 800$ requests per second. The weights add up to 8, so the customers get 100, 100, 200 and 400.

**Why it is true.** *One after the other:* step 2 starts when step 1 ends, so it ends at $t_1 + t_2$. Step 3 starts there and ends at
$t_1 + t_2 + t_3$. And so on. *At the same time:* all calls start together, and call $i$ ends at $t_i$. "All are ready" becomes true when the last one
is ready, and that is the largest $t_i$.

The largest time is never more than the sum, because no time is negative. So doing things together never takes longer, as long as they don't slow each
other down. If some steps wait for several others, follow the longest chain:
[the critical path](../graphs/README.md#dags-topological-order-and-the-critical-path).

*Shares:* add up all parts. The numbers above the line add up to $w_1 + \dots + w_n$, and exactly this stands below the line. So all parts together
are $B$: nothing is lost, and nothing is given twice.

**Whole things leave a remainder.** 10 servers for the weights 5, 3 and 1 would be 5.56, 3.33 and 1.11. Round down to 5, 3 and 1. One server is left.
Give it to the largest remainder: 6, 3 and 1. And if every part has a limit, divide and round up: 200,000 writes per second, at most 10,000 per
counter, need 20 counters.

**A budget from a rate.** A news feed copies every post into the timelines of all followers. All machines together make 1.39 million copies per
second. One single post may use 10% of them for 5 seconds. So its author may have $0.1 \cdot 1{,}390{,}000 \cdot 5 \approx 700{,}000$ followers: share
× rate × time. Authors with more followers need another way.

**Careful.** *"Every step keeps its time in 99 of 100 cases, so the page does too."* Averages add up, but such promises don't. If 4 steps are late
independently of each other, at least one is late with probability $1 - 0.99^4 = 0.04$, in 4 of 100 cases
([Percentiles and tail latency](../averages_tails/README.md#percentiles-and-tail-latency)). That is what the slack is for.

A second trap: a fixed split wastes what a part does not use. A customer may send 100 requests per second, 10 through each of 10 gateways. It sends
150. Half of them always go to one gateway, the other 75 are spread over all ten, 7.5 each. The one gateway gets $75 + 7.5 = 82.5$ and lets 10
through. The other nine get 7.5 each and let everything through. Together:
$10 + 9 \cdot 7.5 = 77.5$, not 100.

**Your turn.** A fraud check has 100 ms. Reading the request takes 3 ms. Then two lookups run at the same time, 5 ms and 15 ms. Then rules 3 ms, a
small model 1 ms, a larger model 8 ms, writing the reasons 2 ms, and the network 15 ms. How much slack is left?

<details><summary>Answer</summary>

$3 + 15 + 3 + 1 + 8 + 2 + 15 = 47$ ms, so 53 ms are left. The lookup of 5 ms costs nothing extra: it is over long before the one of 15 ms. Making it
faster helps nobody.

</details>

**Where it is used.**
[recommendations: the 200 ms of the picture](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#5-high-level-design) ·
[video calls: 132 ms from mouth to ear](https://github.com/aman1117/system-design/blob/main/interviews/32-video-conferencing.md#5-high-level-design) ·
[estimation: 30 thumbnails in 560 ms or in 18 ms](https://github.com/aman1117/system-design/blob/main/estimation/README.md#2-latency-numbers-every-engineer-should-know) ·
[API design: 237 calls one after the other, or 4 rounds](https://github.com/aman1117/system-design/blob/main/api_design/README.md#12-rest-vs-grpc-vs-graphql-and-the-n1-problem) ·
[principal: how many followers are too many](https://github.com/aman1117/system-design/blob/main/principal/README.md#4-the-estimation-drill)

---

## Rounding, significant digits and error

**The question.** A day has 86,400 seconds. In an interview you say "about 100,000". That is 16% too much. Does it matter? And if five numbers in your
calculation are 16% too large, is the result five times 16%, so 80%, too large?

**Small example.** The truth is 200 requests per second. Your estimate says 220.

- The **absolute error** is $220 - 200 = 20$ requests per second. It has a unit.
- The **relative error** is $20 / 200 = 0.1$, so 10%. It has no unit, and you can compare it with other errors.

If the truth were 20,000, the same 20 would be only 0.1%.

**In symbols.** Let $x$ be the truth (200) and $\hat{x}$ ("x hat") the estimate (220). The bars mean "without the minus sign":

```math
\text{absolute error} = \lvert \hat{x} - x \rvert \qquad\qquad \text{relative error} = \frac{\lvert \hat{x} - x \rvert}{\lvert x \rvert}
```

"The absolute error is the distance between estimate and truth. The relative error is this distance divided by the truth." This is how errors travel
through a calculation ("100 ± 5" means here: at most 5 away from 100):

| Calculation | What adds up | Example |
|---|---|---|
| $x \cdot y$ or $x / y$ | the relative errors, if they are small | 10% and 5% give about 15% |
| $x + y$ | the absolute errors | 100 ± 5 plus 200 ± 10 is 300 ± 15 |
| $x - y$ | the absolute errors, but the result is small | 1,000 ± 10 minus 980 ± 10 is 20 ± 20 |

The last row is a trap: both numbers are right to 1%, but their difference is right only to 100%.

**Why it is true.** *Product:* one factor is 20% too large, the other 10%. Then $1.2 \cdot 1.1 = 1.32$: that is 20% + 10% and a small corner of 2%. In
general, for errors $a$ and $b$, multiply out:

```math
(1 + a)(1 + b) = 1 + a + b + ab
```

If $a$ and $b$ are small, $ab$ is much smaller. *Division:* a divisor that is too large by $b$ makes the result too small by about $b$, because
$\frac{1}{1 + b} \approx 1 - b$ ([Small changes](../derivatives/README.md#small-changes-linear-approximation)). *Sum:*
$(x + a) + (y + b) = (x + y) + (a + b)$. We only changed the order. *Difference:* in the worst case one number is too large and the other too small,
so the errors add up again.

![A rectangle with two strips and a small corner, and two curves that drift apart](images/errors.svg)

**What to look at:** on the left, the corner is so small that you can forget it. On the right, many such corners come together: five factors of 1.16
make 2.1, not 1.8.

So the answer to the question: one rounding of 16% hardly ever changes a decision. Five of them in the same direction double the result. If errors are
large, multiply the factors. Don't add the percentages.

**How many digits?** The **significant digits** of a number are those that carry information, counted from the first one that is not 0. 115,741 has
six. $1.2 \cdot 10^5$ has two. Rounding to two significant digits moves a number by at most 5%: it is at least 1.0 (times a power of ten), and
rounding moves it by at most 0.05. With one digit it is at most 33% (1.5 becomes 2). Your assumptions, like "100 clicks per link", are good to one
digit. So six digits in the result tell the reader nothing. Keep two while you calculate, and say one or two at the end. Measuring in steps is
rounding too: a clock that ticks every 10 ms is wrong by up to 10 ms.

**Ranges and factors.** A guess is often wrong by a factor, not by a few percent. "Within a factor of 2" means between half and double the truth. Or
you know a lowest and a highest value for each number. Then calculate twice: once with everything that makes the result small, once with everything
that makes it large. That is how an LLM platform gets "14,000 to 22,600 GPUs". Clocks work in the same way. If every clock is at most 4 ms wrong, two
clocks can disagree by 8 ms. So a database that orders its writes by time waits for about twice the clock error before it confirms a write.

**Careful.** *"An error of 1% is good, an error of a million is bad."* You can't say without the other number. A counter that is at most 1,000,000 too
high is fine for an ad with 10 million clicks (10%) and useless for an ad with 50. And if the truth is close to 0, the relative error explodes. That
is why a gradient check divides by the size of both numbers, $\frac{\lvert a - b \rvert}{\lvert a \rvert + \lvert b \rvert}$
([Checking a gradient](../backprop/README.md#checking-a-gradient)).

**Your turn.** You estimate storage as users × posts per user × bytes per post. Each of the three numbers can be wrong by up to 20%, in both
directions. How far off can the storage be?

<details><summary>Answer</summary>

All three too small: $0.8^3 = 0.51$. All three too large: $1.2^3 = 1.73$. So your result lies between 0.51 and 1.73 times the truth. Adding the
percentages says ±60%. That is about the right size, but the range is not symmetric.

</details>

**Where it is used.**
[estimation: the error of every rule of thumb](https://github.com/aman1117/system-design/blob/main/estimation/README.md#3-powers-of-two-units-and-rules-of-thumb) ·
[principal: 2x is on target, 10x is the right size](https://github.com/aman1117/system-design/blob/main/principal/README.md#4-the-estimation-drill) ·
[probabilistic: an error of a million, good or bad?](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch) ·
[consensus: waiting for twice the clock error](https://github.com/aman1117/system-design/blob/main/consensus/README.md#14-distributed-transactions-2pc-3pc-spanner-and-calvin) ·
[cnn: how close are two gradients?](https://github.com/aman1117/ml/blob/main/cnn/README.md#checking-it)

---

## Fermi estimates

**The question.** "Design a video site as large as YouTube. How much network does it need?" You have a pen and five minutes. You remember one number:
people watch [a billion hours a day](https://blog.youtube/news-and-events/you-know-whats-cool-billion-hours/). What do you do?

You build the answer from a few rough numbers. This is called a **Fermi estimate**, after the physicist Enrico Fermi, who was famous for it. It uses
all four moves of this module.

**Small example.** First something smaller, the URL shortener: 100 million new links a day, and 100 clicks per link. How many clicks per second?

1. **Write:** $10^8$ links per day, $10^2$ clicks per link, 86,400 seconds per day.
2. **Cancel:** links per day × clicks per link = clicks per day. Divided by seconds per day: clicks per second.
3. **Round:** $10^8 \cdot 10^2 / 10^5 = 10^{8 + 2 - 5} = 10^5$ clicks per second. (Exactly: 115,741.)
4. **Check:** Bitly, a large real service, reports more than 100 billion clicks and more than 2 billion new links *per year*
   ([its own page](https://bitly.com/pages/about/), December 2026). That is about 3,200 clicks per second. So your service is more than 30 times as
   large as Bitly. The interviewer may want that, but say it. And clicks per link? $100 / 2 = 50$, close to your 100. Good.

**In symbols.** An estimate $R$ is a product of factors with units, and its unit is the product of their units:

```math
R = f_1 \cdot f_2 \cdot \ldots \cdot f_n
```

Here $f_1$ is $10^8$ links per day, $f_2$ is 100 clicks per link, and $f_3$ is one day per 86,400 seconds. In your head the powers of ten do most of
the work: when you multiply, add the exponents; when you divide, subtract them.

**Why it is true** that rough guesses give a useful answer. Errors rarely all point in the same direction. Let us count. You multiply 5 guesses, and
each one is wrong by a factor of 2, either too high or too low. That makes $2^5 = 32$ cases. If one guess is too high and another too low, they
cancel: $2 \cdot \frac{1}{2} = 1$.

| Guesses that are too high | 0 | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| How many cases | 1 | 5 | 10 | 10 | 5 | 1 |
| The result is off by | ÷ 32 | ÷ 8 | ÷ 2 | × 2 | × 8 | × 32 |

In 20 of the 32 cases the product of five guesses is as good as a single guess. Only 2 cases are terrible.

![Bars for the 32 cases, and the usual and the worst error for up to ten guesses](images/guesses.svg)

**What to look at:** on the right, the worst possible error grows very fast, but the usual error grows slowly. (Here each guess is wrong by a random
factor of at most 2. Why it grows so slowly: [Adding random quantities](../expectation/README.md#adding-random-quantities).)

This counts all 32 cases as equally likely. So it needs two conditions. A guess must be too low as easily as too high: if you are an optimist every
time, nothing cancels. And one wrong guess must not pull the others with it. Try it with `./run units/guesses`.

### Complete estimate 1: a URL shortener

The numbers come from
[the interview design](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#2-back-of-the-envelope-estimates). You know:
100 million new links a day, 100 clicks per link, a peak of 3 times the average. A stored link takes 500 B, and we keep 3 copies. An answer takes 500
B. One server should get at most 14,000 clicks per second (70% of 20,000).

| You want | Chain | In your head | Exactly |
|---|---|---|---|
| new links per second | $10^8$ links/day ÷ 86,400 s/day | 1,000 | 1,157 |
| clicks per second | × 100 clicks/link | 100,000 | 115,741 |
| at the peak | × 3 | 300,000 | 347,222 |
| servers | ÷ 14,000 clicks/s per server | about 20 | 25 |
| network at the peak | clicks/s × 500 B/click × 8 bit/B | 1.2 Gbit/s | 1.4 Gbit/s |
| storage per year | $10^8$ links/day × 500 B/link × 365 days/year × 3 | 60 TB | 55 TB |

Never stop at the numbers. **Say what follows from them.** One network card is enough, so the network is no problem. The clicks are easy, and a cache
can answer most of them. The links grow by 55 TB every year, and one machine holds only a few TB. So storage decides this design. (The interview buys
45 servers instead of 25, so that one of three regions may fail.)

**Ask the same five questions in every interview:**

1. **How often?** Events per day ÷ $10^5$ s is the average rate.
2. **How often at the peak?** Times 3, if you know nothing better.
3. **How many machines?** Peak ÷ what one machine may do.
4. **How many bytes?** Network: peak × bytes × 8. Disks: average × bytes × time × copies.
5. **So what?** Name the part that runs out first. Then check the size by a second route.

`./run units/estimate_visual` shows this estimate step by step. Change a number and see what moves.

### Complete estimate 2: a video site

Now the question from the beginning, with the numbers of
[the interview design](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#2-back-of-the-envelope-estimates). You
know: 1 billion hours a day. You guess: 2 Mbit/s for an average viewer, because many people watch on a phone.

**Route 1, count the bits of a day.** Hours cancel, then seconds:

```math
10^9\ \frac{\text{h}}{\text{day}} \cdot 3{,}600\ \frac{\text{s}}{\text{h}} \cdot 2 \cdot 10^6\ \frac{\text{bit}}{\text{s}} = 7.2 \cdot 10^{18}\ \frac{\text{bit}}{\text{day}}
```

Divide by 86,400 seconds per day: $8.3 \cdot 10^{13}$ bit/s, or 83 Tbit/s.

**Route 2, count the people.** A billion hours, spread over the 24 hours of a day, are $10^9 / 24 = 42$ million people who watch at the same moment.
Each one needs 2 Mbit/s. Together: 83 Tbit/s again. This way you need no seconds at all.

**From outside.** The ITU, the telecom agency of the United Nations, estimates that all internet users together moved about $7.3 \cdot 10^{21}$ bytes
in 2024 ([source](https://www.itu.int/itu-d/reports/statistics/2024/11/10/ff24-internet-traffic/)). That is
$7.3 \cdot 10^{21} \cdot 8 / 31{,}536{,}000$ bit/s, about 1,850 Tbit/s. So our site would carry 4.5% of everything. For the largest video site in the
world this is possible. If we had mixed up bits and bytes, we would get 36%, and nobody should believe that.

![Two chains of boxes that meet at 83 Tbit/s, and a check with the traffic of the whole internet](images/two_routes.svg)

**What to look at:** routes 1 and 2 start from the same fact, so together they find a slip in the arithmetic. Only the grey route starts somewhere
else. It can also find a wrong assumption.

**What follows:** the evening needs twice the average, about 170 Tbit/s. If one server sends 40 Gbit/s, that is more than 4,000 servers only for
sending. And uploads? 500 hours of video per minute are 30,000 hours per hour. That is as if 30,000 uploads ran at every moment, each as fast as the
video plays. At 10 Mbit/s each that is 0.3 Tbit/s. The site sends 280 times as much as it receives. So this design is about delivery: put copies close
to the viewers.

### Which guess matters?

A chat app has 500 million users, and 30% of them are online: 150 million open connections. One connection takes 32 KB of memory. A server has 32 GB
for connections and should be at most 70% full, so it holds 700,000 of them. That makes 215 servers
([interview design](https://github.com/aman1117/system-design/blob/main/interviews/06-chat-system.md#2-back-of-the-envelope-estimates)). Now change
one guess at a time, as far as it could be wrong. This is called a **sensitivity analysis**:

![Four bars around 215 servers; the bar for memory per connection is the longest](images/sensitivity.svg)

**What to look at:** the longest bar. Memory per connection could be half or double, and the number of servers follows it.

- **In a product, the least certain factor decides.** Every factor has the same power: write 1.1 in front of one of them, and you can move it to the
  front of the whole product. So 10% more of *any* factor is 10% more of the result. (If you divide by it, the result gets $1 / 1.1 = 0.91$ times as
  large, 9% less.) Look for the guess that you know least, and measure that one first.
- **In a sum, the largest part decides.** 10% of a part is 10% of *that part*, not of the total. The URL shortener costs 52,600 dollars a month:
  16,500 for storage, 11,500 for the cache, 11,300 for traffic, 7,000 for statistics and 6,300 for servers. Storage that is 10% cheaper saves 1,650
  dollars, 3.1% of the bill. Servers that are 10% cheaper save only 1.2%.

Some small estimates of the same kind:

| Question | Estimate |
|---|---|
| 200 million places are spread evenly over 120 degrees of latitude. How many lie in a band of 0.018 degrees? | $2 \cdot 10^8 \cdot 0.018 / 120 = 30{,}000$ |
| Servers are 60% busy, and the load grows by 20% per quarter. How busy are they after two quarters? | $60 \cdot 1.2 \cdot 1.2 = 86$ percent |
| Every process reserves ids for 60 s and renews every 10 s. How long may the store of the ids be down? | at least $60 - 10 = 50$ s |
| How long should a cluster wait before it elects a new leader? | much longer than a round trip (20 ms), much shorter than the time between two failures (months): some hundred ms |

**Careful.** *"I checked it: I did the calculation again."* Then you make the same mistake again. A second route must calculate in another way, or you
repeat your slip. To find a wrong *assumption*, it must also start from another fact. Jon Bentley tells a famous case
([1984](https://gwern.net/doc/math/1984-bentley.pdf)): how much water flows out of the Mississippi in a day? One man multiplies width, depth and speed
of the river near the sea. Another multiplies the area that the river drains by the rain that falls on it. Both get about half a cubic mile.

**Your turn.** A news feed has 500 million users. Each one loads the feed 10 times a day, and one load is 20 KB. The peak is 3 times the average. How
many Gbit/s does it need at the peak? Do it in your head. Then check it by a second route.

<details><summary>Answer</summary>

Route 1, from loads: $5 \cdot 10^9$ loads per day, divided by $10^5$: 50,000 per second. Peak: 150,000. Times 20 KB: 3 GB/s. Times 8: 24 Gbit/s.
(Exactly: 28.)

Route 2, from people: one user loads 200 KB a day. All of them load $5 \cdot 10^8 \cdot 2 \cdot 10^5 = 10^{14}$ bytes, 100 TB a day. Divided by $10^5$
s: 1 GB/s, that is 8 Gbit/s on average and 24 at the peak.

Both routes use the same guesses. So together they find a slip in the arithmetic, not a wrong guess.

What follows: a few network cards are enough, so the text of a feed is no problem. (Its pictures are: the interview design finds 370 Gbit/s.)

</details>

**Where it is used.**
[URL shortener](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#2-back-of-the-envelope-estimates),
[video site](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#2-back-of-the-envelope-estimates) and
[chat](https://github.com/aman1117/system-design/blob/main/interviews/06-chat-system.md#2-back-of-the-envelope-estimates): the three estimates of this lesson ·
[principal: the same work inside a whole interview](https://github.com/aman1117/system-design/blob/main/principal/README.md#8-a-worked-45-minute-interview-design-a-news-feed) ·
[blob storage: does the index of 1 PB fit into memory?](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#7-chunking-fixed-size-blocks-vs-content-defined-chunking)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "60 Mbit/s is 60 MB per second." | A byte has 8 bits. | It is 7.5 MB/s. |
| "A faster cable makes small messages faster." | Most of their time is distance / speed. | Bandwidth helps large transfers. For small ones use fewer or shorter round trips. |
| "1 / rate is how long one request takes." | 100 workers finish 2,000 per second and need 50 ms each. | It is the time between two finished requests. |
| "The average load gives the number of servers." | The evening is 3 times as busy. | Peak / (capacity × target utilisation), rounded up. |
| "Storage needs the peak too." | Bytes pile up over the whole day. | What must keep up: peak. What piles up: average. |
| "Ten parallel calls take ten times as long." | They run at the same time. | You wait for the slowest. |
| "Five errors of 16% make 80%." | $1.16^5 = 2.1$ | Multiply the factors. |
| "115,741 is more exact than 120,000." | The input was "about 100 clicks". | One or two digits. |
| "I calculated it twice, so it is right." | That is the same mistake twice. | A second route from another fact. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A link carries 400 Mbit/s. That is $400 / 8 = 50$ MB/s. How long does a file of 3 GB take?

<details><summary>Answer</summary>

3 GB is 3,000 MB. $3{,}000 / 50 = 60$ s.

</details>

**2.** *(Finish the last two steps.)* A service gets 2 billion requests a day. In your head: $2 \cdot 10^9 / 10^5 = 20{,}000$ per second on average.
The peak factor is 3, so the peak is … . One server may get 3,000 per second, so you need … servers.

<details><summary>Answer</summary>

60,000 per second, and $60{,}000 / 3{,}000 = 20$ servers. With the exact day you get $69{,}444 / 3{,}000 = 23.1$, so 24 servers. Rounding the day has
cost you 4 servers. That is fine in an interview, but not when you really buy them.

</details>

**3.** The hit ratio of a cache rises from 90% to 95%. By how many percentage points does it rise? What happens to the load of the database behind the
cache?

<details><summary>Answer</summary>

By 5 percentage points ([Percent and percentage points](../notation/README.md#percent-and-percentage-points)). The database sees only the misses. They
fall from 10% to 5%, and $5 / 10 = 0.5$: the load of the database is cut in half.

</details>

**4.** A server has 64 GiB of memory. Half of it is for connections, and one connection takes 32 KiB. How many connections fit? (Use powers of two.)

<details><summary>Answer</summary>

32 GiB is $2^5 \cdot 2^{30} = 2^{35}$ bytes, and 32 KiB is $2^5 \cdot 2^{10} = 2^{15}$ bytes. $2^{35} / 2^{15} = 2^{20} = 1{,}048{,}576$, about a
million ([Powers of ten and powers of two](../notation/README.md#powers-of-ten-and-powers-of-two)).

</details>

**5.** You must bring 100 TB to another city. The network gives you 1 Gbit/s. Or you put the disks into a car and drive for 5 hours. What is faster?

<details><summary>Answer</summary>

$10^{14} \cdot 8 / 10^9 = 800{,}000$ s, more than 9 days. The car wins easily. Its bandwidth is $8 \cdot 10^{14}$ bit in 18,000 s, that is 44 Gbit/s
(without the time to copy the data to the disks and back).

</details>

**6.** In a chat app 463,000 messages are sent per second at the peak. A message goes to 1.5 people on average. Every person sends back two receipts,
"delivered" and "read". How many receipts per second?

<details><summary>Answer</summary>

$463{,}000 \cdot 1.5 \cdot 2 = 1.39$ million receipts per second. That is 3 receipts for every message.

</details>

**7.** A training job uses 16,384 GPUs. One GPU fails on average once in 50,000 hours, almost 6 years. How often does the job lose a GPU?

<details><summary>Answer</summary>

16,384 GPUs collect 16,384 GPU-hours in every hour. $50{,}000 / 16{,}384 = 3.05$ h: a failure every three hours. A job that runs for weeks has to save
its work often.

</details>

**8.** A hosted queue costs 0.40 dollars per million messages. Your own servers would cost 900 dollars a month, plus 0.04 dollars per million
messages. What do both cost for 1 billion messages a month, and for 3 billion?

<details><summary>Answer</summary>

1 billion is 1,000 million. Hosted: 400 dollars. Own: $900 + 40 = 940$ dollars. For 3 billion: 1,200 and $900 + 120 = 1{,}020$ dollars. The fixed cost
is worth it only for large numbers. Where exactly the two meet: [Break-even points](../decisions/README.md#break-even-points).

</details>

**9.** The sound of a video call goes through these steps: recording 25 ms, sending 5 ms, network 20 ms, server 2 ms, network 20 ms, buffer 40 ms,
playing 20 ms. It should arrive within 150 ms. How much slack is there? Now the call crosses the Atlantic, and 38 ms are added. Is that still fine?

<details><summary>Answer</summary>

$25 + 5 + 20 + 2 + 20 + 40 + 20 = 132$ ms, so the slack is 18 ms. Across the Atlantic it takes 170 ms: 20 ms too long. You can't make the light
faster, so the time has to come from another step, for example the buffer.

</details>

**10.** Two counters show 10,000,000 and 9,900,000 page views. Both can be wrong by 1%. Did the second page really have fewer views?

<details><summary>Answer</summary>

You can't say. The errors are up to 100,000 and 99,000, and in a difference they add up: 100,000 ± 199,000. The error is larger than the difference.

</details>

**11.** *(Explain it.)* A friend asks: "Why do you multiply by 3 for the servers, but not for the disks?" Answer in three sentences.

<details><summary>One possible answer</summary>

The 3 is the peak factor: in the busiest hour there is three times as much traffic as on average. Servers must keep up with the busiest hour, or the
users wait. Disks collect the bytes of the whole day, and that is average rate times time, whatever the evening looks like.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. One billion requests a day. How many per second, on average and at the peak?</summary>

$10^9 / 10^5 = 10^4$, so about 10,000 per second (exactly 11,574). With a peak factor of 3 it is about 35,000. Say which peak you mean: the evening of
every day, or a special event that can be 10 times the average.

</details>

<details><summary>2. For which numbers do you use the peak, and for which the average?</summary>

The peak for everything that must keep up at every moment: servers, connections, network links. The average for everything that piles up: storage,
disk wear, the traffic on the bill.

</details>

<details><summary>3. "Our calls to Europe are slow. Let us buy a ten times faster line." What do you answer?</summary>

First split the time into size / bandwidth and distance / speed. For a small message almost everything is distance: at least 56 ms for New York to
London and back. A faster line does not change that. Fewer round trips or a server in Europe do. For large files the faster line is right.

</details>

<details><summary>4. What is an amplification factor? When do such factors multiply, and when do they add?</summary>

It is the work that is done divided by the work that was asked for. Factors multiply when each result of one step causes several of the next (3
copies, and 11 writes in each copy: 33). They add when they are separate parts of the same step (1 write to the log plus 10 writes for sorting: 11).

</details>

<details><summary>5. A machine costs 2 dollars an hour. What does one request cost? What else do you have to know?</summary>

How many requests it answers per second, and how busy it really is. Price per hour / (requests per second × 3,600 × utilisation). A machine that is
busy a quarter of the time makes every request four times as expensive.

</details>

<details><summary>6. How do you check an estimate when you have no data?</summary>

Come from another side with a fact you know: per person, from a real service, from the size of the whole market. Check the units as well. Repeating
the same calculation only repeats the same mistake.

</details>

<details><summary>7. Your design needs 215 servers. Which of your assumptions would you test first?</summary>

The one that I know least, because in a product every factor has the same influence. For open connections it is the memory per connection: 16 KB or 64
KB means 108 or 429 servers. A small load test gives the answer.

</details>

<details><summary>8. Why does one platform for ten teams need fewer machines than ten separate ones?</summary>

The peak of a sum is at most the sum of the peaks, and it is lower if the teams are busy at different times. Random swings also cancel in a large sum
([Adding random quantities](../expectation/README.md#adding-random-quantities)). The first advantage disappears if all teams have the same evening
peak.

</details>

<details><summary>9. How exact does an estimate have to be?</summary>

Exact enough for the decision. 140 or 160 servers is the same design, 15 or 1,500 is a different one. So within a factor of 2 is good, and the right
power of ten (the right order of magnitude) is often enough. Say one or two digits.

</details>

## Resources

- [Jon Bentley: The back of the envelope](https://gwern.net/doc/math/1984-bentley.pdf) (Communications of the ACM, March 1984). Five pages, the
  classic text for programmers: the Mississippi, and a mail system that needed 120 seconds in every minute.
- [Napkin Math](https://github.com/sirupsen/napkin-math) by Simon Hørup Eskildsen. Measured speeds and prices of today's machines, and
  [problems to practise on](https://sirupsen.com/napkin).
- [Jeff Dean: Designs, Lessons and Advice from Building Large Distributed Systems](https://www.cs.cornell.edu/projects/ladis2009/talks/dean-keynote-ladis2009.pdf)
  (2009). The slides with "Numbers Everyone Should Know" and the 30 thumbnails.
- [Street-Fighting Mathematics](https://ocw.mit.edu/courses/18-098-street-fighting-mathematics-january-iap-2008/) (MIT). Dimensional analysis and good
  guessing, far beyond this module.
- In the other repo: the [estimation cheat sheet](https://github.com/aman1117/system-design/blob/main/interviews/README.md#5-estimation-cheat-sheet),
  with speeds, sizes and prices worth knowing by heart. Next in this repo: [Functions and their shapes](../functions/README.md).
