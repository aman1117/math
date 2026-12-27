# Reliability

Everything breaks sometimes: disks, servers, networks, and the plans of people. This module is the arithmetic of staying up
anyway. How many minutes may a "99.99%" service be down? What is a second copy really worth? When must somebody wake up? And if 2%
of all disks die every year, how can a file on them live for billions of years?

**After this module** you can turn nines into minutes, calculate chains and copies, buy the right number of spare servers, read a
burn-rate alarm, stop a retry storm, and derive how long data survives. You can also name the one assumption that makes most of
these numbers too good.

**Before you start:** you need independent events
([Independence and when it fails](../probability/README.md#independence-and-when-it-fails)), expected values
([Expected value](../expectation/README.md#expected-value)) and rates
([Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate)). The last lesson also uses
[waiting without memory](../distributions/README.md#exponential-waiting-without-memory). Quick test: two coins both show heads
with probability 1/4, and something that works in 1 of 5 cases needs 5 tries on average. If both make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Availability and nines](#availability-and-nines) | How long may a "99.99%" service be down? |
| [Series and parallel](#series-and-parallel) | Why do ten good services make one bad product, and what does a second copy bring? |
| [Spare capacity: N+1 and zones](#spare-capacity-n1-and-zones) | How many servers must I buy so that one of three buildings may burn down? |
| [Failures that come together](#failures-that-come-together) | Why is a second copy worth less than the formula says? |
| [Error budgets and burn rates](#error-budgets-and-burn-rates) | 2% of the requests fail. Should somebody wake up? |
| [Retries and storms](#retries-and-storms) | Why can a polite "try again" keep a service down? |
| [Durability: failure against repair](#durability-failure-against-repair) | How do bad disks reach "eleven nines", and should I believe it? |

| File | What it shows |
|---|---|
| `race_visual.cpp` | **Step by step in your terminal:** two disks, a race between the next death and the repair, and how long a file lives. Press Enter for each step. |
| `states.cpp` | Lists every up/down state of a small system with a shared database, and what the formula says if you draw the wrong picture. |
| `retry_storm.cpp` | A server stops for 10 seconds and never comes back. Change the load, the attempts or the retry budget and save it. |
| `models.hpp` | The formulas of this page as short functions, and the two simulations. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module reliability`). |
| `reliability_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first two lessons, then [Failures that come together](#failures-that-come-together), because it corrects
them. The next three in any order. Read the last one slowly, together with `./run reliability/race_visual`.

---

## Availability and nines

**The question.** A link shortener promises to work 99.99% of the time ("four nines"). That sounds almost perfect. How long may it
be down in a whole year? Guess first: a few seconds, about an hour, or about a day?

**Small example.** The log of one server for 30 days, that is 720 hours:

| | up | down | up | down | up | down |
|---|---|---|---|---|---|---|
| Hours | 300 | 2 | 150 | 6 | 258 | 4 |

- Up: $300 + 150 + 258 = 708$ hours. Down: $2 + 6 + 4 = 12$ hours.
- **Availability** is the share of the time in which it was up: $708 / 720 = 0.983$, or 98.3%.
- It failed 3 times. On average it ran $708 / 3 = 236$ hours before a failure, and a repair took $12 / 3 = 4$ hours.

Now the question, the other way round. 99.99% up leaves 0.01% for being down. A year has $365 \cdot 24 \cdot 60 = 525{,}600$
minutes, and $0.0001 \cdot 525{,}600 = 52.6$ minutes. So: about an hour, for the whole year.

![The log of a server above, three average cycles below](images/cycle.svg)

**What to look at:** above, what happened. Below, three equal cycles made of the averages. The green parts have the same total
length in both rows, and so do the red parts. So the availability is the same.

**In symbols.** With the *mean time to failure* MTTF (236 hours), the *mean time to repair* MTTR (4 hours) and a period $T$ (720
hours):

```math
A = \frac{\text{time up}}{\text{total time}} = \frac{\text{MTTF}}{\text{MTTF} + \text{MTTR}} \qquad\qquad \text{allowed downtime} = (1 - A) \cdot T
```

"Availability is the average time up, divided by the average length of a whole cycle": $236 / 240 = 0.983$. The whole cycle, from
one failure to the next, is called MTBF, *mean time between failures*. (Many data sheets write MTBF and mean MTTF. When repairs
are short, the two are almost equal.) The usual promises:

| Availability | Down per year | Down per 30 days |
|---|---|---|
| 99% (two nines) | 3.65 days | 7.2 h |
| 99.9% (three nines) | 8.76 h | 43.2 min |
| 99.95% | 4.38 h | 21.6 min |
| 99.99% (four nines) | 52.6 min | 4.3 min |
| 99.999% (five nines) | 5.3 min | 26 s |

(Some pages in the two repos count 365.25 days per year. That changes the results by 0.07%.) You can also count requests instead
of minutes: 99.99% of 2.5 million requests per day leave room for 250 failures.

![Allowed downtime per year for five promises, on a logarithmic scale](images/nines.svg)

**What to look at:** each further nine divides the downtime by 10. The orange line is one incident that a person solves in 25
minutes. Four nines have room for two of them per year, five nines not even for one. Such a system must repair itself.

**Why it is true.** Take $n$ cycles. The time up is $n$ times the average time up, because an average is the total divided by $n$.
The same holds for the time down. So the availability is

$$\frac{n \cdot \text{MTTF}}{n \cdot \text{MTTF} + n \cdot \text{MTTR}}$$

and $n$ cancels. In the log: $3 \cdot 236 / (3 \cdot 240) = 708 / 720$. How irregular the failures are does not matter. For a
promise about the future, read "average" as "average over a very long time"
([Cycles: renewal-reward](../stochastic/README.md#cycles-renewal-reward)).

One consequence is worth remembering. Divide top and bottom by MTTF: $A = 1 / (1 + \text{MTTR} / \text{MTTF})$. Only the *ratio*
of the two times matters. **Repairing twice as fast helps exactly as much as failing half as often**, and it is often much
cheaper.

**Careful.** *"The disk has an MTTF of 1,000,000 hours, so it lasts 114 years."* No disk does. The number describes a crowd: of
1,000 such disks one dies every 1,000 hours, about every six weeks. That is 0.88% of them per year. And data sheets are
optimistic: in a [study of about 100,000 disks](https://www.usenix.org/legacy/events/fast07/tech/schroeder/schroeder.pdf) 2–4% per
year were common.

**Your turn.** The training of Llama 3 on about 16,000 GPUs was interrupted 466 times in 54 days. (a) How long is it from one
interruption to the next? (b) Suppose that each one costs 10 minutes. How available is the training?

<details><summary>Answer</summary>

(a) $54 \cdot 24 / 466 = 2.8$ hours. (b) Lost: $466 \cdot 10 = 4660$ minutes, or 77.7 of the 1296 hours. $1 - 77.7 / 1296 = 0.94$,
so 94%. The GPUs are not bad: spread over 16,000 of them it is one interruption per GPU in 5 years. Many reliable parts together
fail often.

</details>

**Where it is used.**
[url shortener: 52.6 minutes a year for redirects](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#1-clarify-the-problem) ·
[reliability: why four nines leave no time for a human](https://github.com/aman1117/system-design/blob/main/reliability/README.md#1-failure-is-normal-the-arithmetic-of-staying-up) ·
[estimation: the table of nines per year, month, week and day](https://github.com/aman1117/system-design/blob/main/estimation/README.md#101-the-nines) ·
[estimation: MTTF and MTTR](https://github.com/aman1117/system-design/blob/main/estimation/README.md#104-mttf-mttr-and-retries) ·
[distributed training: one interruption every 2.8 hours](https://github.com/aman1117/ml/blob/main/distributed/README.md#16-failure-modes-at-scale)

---

## Series and parallel

**The question.** Every request to your API first passes a rate limiter. The limiter and the API are each up 99.9% of the time.
When the limiter is down, no request gets through. Do your users still see 99.9%? And what changes with a second limiter?

**Small example.** Take bad servers, so that we can count. A and B are each up 90% of the time and fail independently of each
other. Draw 100 hours as a square with 10 columns and 10 rows. A is down in the last column, B in the last row.

| | A up | A down |
|---|---|---|
| **B up** | 81 h | 9 h |
| **B down** | 9 h | 1 h |

- You need **both** (a chain, "in series"): 81 good hours. That is worse than each part.
- **One is enough** (copies, "in parallel"): $81 + 9 + 9 = 99$ good hours. That is better than each part.

![A square of 100 hours for two servers, once for a chain and once for copies](images/series_parallel.svg)

**What to look at:** it is the same square twice. On the left one failure is enough to lose the hour, on the right it takes both.

**In symbols.** For parts with the availabilities $A_1, A_2, \dots, A_n$:

```math
A_{\text{series}} = A_1 \cdot A_2 \cdots A_n \qquad\qquad A_{\text{parallel}} = 1 - (1 - A_1)(1 - A_2) \cdots (1 - A_n)
```

"In a chain the shares of time up multiply. With copies the shares of time down multiply." For A and B: $0.9 \cdot 0.9 = 0.81$ and
$1 - 0.1 \cdot 0.1 = 0.99$.

Back to the question: $0.999 \cdot 0.999 = 0.998$. Your users see 99.8%, and the downtime grows from 8.8 to 17.5 hours a year. Two
limiters, of which one is enough, are both down only $0.001 \cdot 0.001 = 0.000001$ of the time. The chain is back at 99.9%.

**Why it is true.** *Chain:* take 1,000,000 hours. A is up in 999,000 of them. "Independent" means that knowing A tells you
nothing about B. So B is up in 99.9% of *these* hours as well: $0.999 \cdot 999{,}000 = 998{,}001$. Every further part takes its
share of what is left. No factor is larger than 1, so a chain is never better than its worst part.

*Copies:* the system is down only while all copies are down. Being down is independent too, so now the shares of time down
multiply. The system is up for the rest of the time: 1 minus the product ([Not, or, and](../probability/README.md#not-or-and)).

**A shortcut for chains.** Small downtimes almost add up: ten services at 99.9% are down about 10 times 0.1%, that is 1% of the
time. (Exactly 0.996%; [At least one](../probability/README.md#at-least-one) shows why.)

**When you need some of them.** Three database nodes decide by majority, so 2 of 3 must be up. With 90% each:

- all three up: $0.9^3 = 0.729$
- exactly two up: 3 choices for the node that is down, each $0.9^2 \cdot 0.1 = 0.081$, together $0.243$

These cases can't happen at the same time, so add them: 97.2%. In general, if at least $k$ of $n$ equal and
independent parts must be up:

```math
A_{k \text{ of } n} = \sum_{j=k}^{n} \binom{n}{j} A^j (1 - A)^{n-j}
```

"Add the cases with exactly $j$ parts up." $\binom{n}{j}$, read "n choose j", counts the ways to pick these $j$ parts
([Choices: combinations](../counting/README.md#choices-combinations)). Often you need no probability at all: a system that needs
$k$ of $n$ pieces survives $n - k$ losses.

| System | Pieces | Needed | Losses it survives |
|---|---|---|---|
| File with 3 copies | 3 | 1 | 2 |
| Majority of 5 nodes | 5 | 3 | 2 |
| Kafka message that 2 brokers have confirmed | 2 | 1 | 1 |
| [Reed-Solomon](../coding/README.md#reed-solomon-any-k-of-n) 10 + 4 | 14 | 10 | 4 |
| Reed-Solomon 10 + 8 in 3 zones, after a zone with 6 pieces burned down | 12 | 10 | 2 |

The same count keeps automation from doing harm: a location may switch itself off only while at least $k$ others are healthy. This
is a
[lesson of Facebook's outage of 2021](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#how-to-say-it-the-20-second-pattern).

![Availability of long chains, and downtime of copies and majorities](images/many_parts.svg)

**What to look at:** on the left, 50 services at 99.9% each make a product that works 95% of the time. On the right, every copy
brings two more nines. A majority of 3 is much better than one server, but not as good as two plain copies: it needs two nodes,
not one.

**Careful.** *"We have two copies, so nothing can stop us."* Look for the part that both copies need: the load balancer, the DNS
name, the database. It is in series with the pair. A 99.9% load balancer in front of two 99% servers gives
$0.999 \cdot 0.9999 = 0.9989$: now the load balancer decides. And "independent" is a strong word.
[Failures that come together](#failures-that-come-together) is about it.

**Your turn.** A request needs a gateway (99.99%), one of two app servers (99% each) and a database (99.95%), all independent. How
available is the whole? Which part do you improve first?

<details><summary>Answer</summary>

The pair: $1 - 0.01^2 = 0.9999$. The chain: $0.9999 \cdot 0.9999 \cdot 0.9995 = 0.9993$. With the shortcut: 0.01% + 0.01% + 0.05%
= 0.07% down, about 6 hours a year. The database causes 5 of these 7 parts, so start there. A third app server would save only 1
of the 7.

</details>

**Where it is used.**
[rate limiter: it must not take the API down](https://github.com/aman1117/system-design/blob/main/interviews/02-rate-limiter.md#64-failure-semantics-the-limiter-must-not-take-the-api-down) ·
[architecture: what every required service costs](https://github.com/aman1117/system-design/blob/main/architecture/README.md#1-monolith-modular-monolith-microservices-what-a-boundary-costs) ·
[monitoring: the path of an alarm is a chain](https://github.com/aman1117/system-design/blob/main/interviews/16-metrics-monitoring.md#65-querying-percentiles-and-keeping-alerting-alive) ·
[estimation: series, copies and quorums](https://github.com/aman1117/system-design/blob/main/estimation/README.md#102-composition) ·
[object storage: two more disks after a zone is gone](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#63-data-placement-and-erasure-coding-across-azs)

---

## Spare capacity: N+1 and zones

**The question.** At peak you need 18 servers. They run in three zones (separate buildings with their own power), 6 in each. One
zone may die at the worst moment, and nobody should notice. A third of the servers can disappear, so you buy a third more: 24. Is
that enough?

**Small example.** 24 servers are 8 per zone. One zone dies, 16 servers are left, and you need 18. Not enough!

Start from the end instead. After the loss, two zones must do the work of 18 servers, so 9 each. You don't know which zone will
die, so every zone needs 9. That is $3 \cdot 9 = 27$ servers: half more than 18, not a third more. At a normal peak they are 67%
busy ($18 / 27$).

![Three zones before and after a loss, and the price for different numbers of zones](images/zones.svg)

**What to look at:** the black frames are what you bought, the colours are the work: blue is a zone's own work, orange and red
come from the lost zone. With 8 per zone the red part does not fit. On the right: more zones make the same safety cheaper, and the
simple guess is always too low.

**In symbols.** $N$ is the number of servers that the peak needs (18), and $z$ is the number of zones (3):

```math
\text{servers} = N \cdot \frac{z}{z - 1}
```

"N times z over z minus one." The factor is 2 for two zones, 1.5 for three, 1.33 for four, 1.25 for five.

Servers come in whole numbers, and single machines break too. So round up in each zone and add $k$ spares ("N + k"):
$z \cdot \lceil N / (z - 1) \rceil + k$. The brackets mean "round up"
([Floor, ceiling and rounding](../functions/README.md#floor-ceiling-and-rounding)). A rate limiter that needs 13 gateways, in 3
zones and with 2 spares: $3 \cdot \lceil 13 / 2 \rceil + 2 = 3 \cdot 7 + 2 = 23$. (Without the spares, zones
of 7, 7 and 6 would be enough, too. Equal zones are simpler.)

**Why it is true.** Make all zones equally large. After the loss, $z - 1$ zones share the work of $N$ servers, so each needs
$N / (z - 1)$. Every zone can be among the survivors, so all $z$ zones get this size. Multiply by $z$. With unequal zones you
can't get below this number: the largest zone holds at least $1/z$ of all servers, and it may be the one that dies.

And where is the mistake in "a third more"? You don't lose a third of what you *need*. You lose a third of what you *bought*, and
that is more. If you buy $x N$ servers, $(1 - 1/z) \cdot x N$ are left, and this must be $N$. So
$x = 1 / (1 - 1/z) = z / (z - 1)$. The extra part is $1 / (z - 1)$: a half for three zones, not a third.

The same factor tells you how busy the others get. Four regions run at 60%, one dies: 60% times 4/3 is 80%. If the result is above
100%, the survivors fall too, one after the other: a *cascading failure*.

**N + 1** is the same formula, with every machine as its own zone: $z = N + 1$ machines are $N \cdot (N + 1) / N = N + 1$. One
spare survives one failure. Two spares survive a failure while another machine is being updated.

**Two policies.** The factor keeps the survivors at their planned load, for example 60% busy. If you accept 85% for the hours
until the zone is back, you need fewer servers. Both are fine, but say which one you use. AWS uses the first: with three zones it
[buys 50% more](https://aws.amazon.com/builders-library/static-stability-using-availability-zones/).

**Careful.** *"Two spares are always enough."* With 60 servers that are each broken 1% of the time, more than two are broken
together in 2.2% of all hours ([Bernoulli and binomial](../distributions/README.md#bernoulli-and-binomial)). With 1,000 servers,
10 are broken on average. Large fleets plan their spares in percent.

**Your turn.** A service needs 40 servers at peak and must survive the loss of one zone. How many do you buy (a) with 2 zones, (b)
with 5 zones? How busy is a server at a normal peak?

<details><summary>Answer</summary>

(a) $40 \cdot 2/1 = 80$ servers, each 50% busy. (b) $40 \cdot 5/4 = 50$ servers, each 80% busy. The same safety costs 30 servers
less, because with five zones you lose less at once.

</details>

**Where it is used.**
[principal: 128 or 90 servers, depending on the policy](https://github.com/aman1117/system-design/blob/main/principal/README.md#11-capacity-planning-and-forecasting) ·
[rate limiter: 23 gateways instead of 13](https://github.com/aman1117/system-design/blob/main/interviews/02-rate-limiter.md#2-back-of-the-envelope-estimates) ·
[typeahead: 60% busy becomes 80%](https://github.com/aman1117/system-design/blob/main/interviews/08-typeahead.md#2-back-of-the-envelope-estimates) ·
[feature flags: a region dies and no reserve was bought](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#8-reliability-and-failure-modes) ·
[serving: N + 1 for a model server](https://github.com/aman1117/ml/blob/main/serving/README.md#10-load-testing-and-capacity-planning)

---

## Failures that come together

**The question.** Two copies of a database are each down 1% of the time. The formula says that both are down
$0.01 \cdot 0.01 = 0.0001$ of the time, 53 minutes a year. But both copies get the same configuration push, and a bad push stops
both. How much time with bad pushes makes the formula worthless: a day per month? An hour? Four minutes?

**Small example.** Look at 10,000 hours, a bit more than a year.

- Each copy is down for 100 hours for its own reasons. In 1% of these hours the other one is down too: 1 hour.
- In addition, bad pushes stop both copies at the same moment, for 10 hours in total. That is 0.1% of the time.
- Both down: $1 + 10 = 11$ hours. The formula promised 1.

Now add a third copy. All three down for their own reasons: $0.01^3 \cdot 10{,}000 = 0.01$ hours. Bad pushes: still 10 hours. The
third copy saves one hour of eleven.

**In symbols.** $p$ is the share of time in which a copy is down for its own reasons (0.01), $c$ the share of time in which a
**common cause** stops all copies (0.001), and $n$ the number of copies (2):

```math
P(\text{all down}) = c + (1 - c) \, p^n \approx c + p^n
```

"The common cause, plus the independent failures in the rest of the time."

**Why it is true.** Split the time into two cases. In the share $c$ the common cause is at work, and all copies are down. In the
rest, $1 - c$, the copies fail independently, and all are down in the share $p^n$ of it. Add the two cases
([Conditional probability](../probability/README.md#conditional-probability) calls this total probability). Here:
$0.001 + 0.999 \cdot 0.0001 = 0.0011$, that is 11 hours of 10,000.

The second part is never negative. So the result can't be smaller than $c$, whatever $n$ is. **The common cause is a floor, and no
number of copies goes below it.** It is the larger part as soon as $c \gt p^n$. For our two copies that means $c \gt 0.0001$: 4.3
minutes in 30 days. This answers the question.

![Downtime against the number of copies, and how long data stays reachable at Google](images/common_cause.svg)

**What to look at:** on the left the blue line falls by a factor of 100 with every copy, while the orange one stays on the floor.
On the right Google's own calculation for its data centres: how long does a piece of data stay reachable? Blue: as if servers
failed independently. Orange: with the failures as they really came. A third copy should make the time 2,700 times longer. With
the real failures it is 46 times.

The same [study](https://static.usenix.org/event/osdi10/tech/full_papers/Ford.pdf) counted how often failures come together: in
37% of all server failures, another server failed within two minutes.

**Draw a shared thing once.** This habit avoids most mistakes. Whatever several copies use is *one* box in series. Two app servers
(99%) with one database (99.9%): $0.999 \cdot (1 - 0.01^2) = 0.9989$, down 9.6 hours a year. If you draw the database twice, once
per app server, the same formula promises 1.1 hours. `./run reliability/states` lists all up/down states and shows both answers.

Typical shared things: the power line, the rack, the DNS, the configuration, the version of the software, a certificate that
expires, the person who types a command. And the *load*: when one copy dies, the others get its traffic and may die of it.

**Careful.** *"Three copies protect us from a bad release."* Copies protect against things that break one at a time. A release
that reaches all copies in the same minute is one failure of everything. Give it to one copy, wait, then go on. That turns a
common cause back into a single failure.

**Your turn.** Three copies are each down 1% of the time for their own reasons. One network switch connects all of them, and it is
broken 0.02% of the time. How often are all three unreachable (a) now, (b) with a fourth copy, (c) with a second, independent
switch instead?

<details><summary>Answer</summary>

(a) $0.0002 + 0.01^3 = 0.000201$, or 106 minutes a year. (b) $0.0002 + 0.01^4 = 0.00020001$: practically the same. (c) Both
switches are broken $0.0002^2 = 0.00000004$ of the time. Together with the copies: $0.00000104$, or 33 seconds a year. Work on the
floor, not on the small part.

</details>

**Where it is used.**
[reliability: both replicas get the same bad push (question 2)](https://github.com/aman1117/system-design/blob/main/reliability/README.md#19-interview-check) ·
[estimation: the independence trap](https://github.com/aman1117/system-design/blob/main/estimation/README.md#103-the-independence-trap-negative-control) ·
[blob storage: ten nodes die at the same time](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[reliability: cells cut the common cause into pieces](https://github.com/aman1117/system-design/blob/main/reliability/README.md#14-cells-shuffle-sharding-and-static-stability) ·
[postmortems: what 19 large outages have in common](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#patterns-across-outages)

---

## Error budgets and burn rates

**The question.** You promised that 99.9% of all requests succeed, counted over 30 days. In the night the error rate jumps to 2%.
98% still work. Do you wake somebody up? Guess: how long can this go on before the promise for the whole month is broken?

**Small example.** A service gets 1,000 requests per hour. In 30 days (720 hours) that is 720,000 requests.

- 0.1% of them may fail: 720 requests. This is the **error budget**. Spent evenly, it is 1 request per hour.
- Now 2% fail: 20 per hour. That is 20 times as fast as planned. The **burn rate** is 20.
- After $720 / 20 = 36$ hours the budget of the whole month is gone.

So yes, wake somebody up: every hour costs $20 / 720$, or 2.8%, of the budget.

**In symbols.** The promise is called SLO, *service level objective*: 0.999. (What you measure, here the share of good requests,
is the SLI, *service level indicator*.) With the error rate $e$ (0.02), the period $T$ (720 hours) and a time window $w$ (1 hour):

```math
\text{burn rate } B = \frac{e}{1 - \text{SLO}} \qquad \text{budget used in } w = B \cdot \frac{w}{T} \qquad \text{budget empty after } \frac{T}{B}
```

"The burn rate is the error rate divided by the allowed error rate": $0.02 / 0.001 = 20$. One hour uses $20 \cdot 1 / 720 = 0.028$
of the budget. With burn rate 1 the budget lasts exactly for the period.

**Why it is true.** Let $r$ requests arrive per hour. The budget is $(1 - \text{SLO}) \cdot r \cdot T$ requests. In $w$ hours
$e \cdot r \cdot w$ requests fail. Divide the second by the first: the traffic $r$ cancels, and $B \cdot w / T$ is left. So the
rule is the same for small and large services. The budget is empty when this share is 1, that is after $w = T / B$. (We assumed
steady traffic. An hour with little traffic costs less.)

**Where 14.4 comes from.** You will meet this number in many alarm rules. Google's
[SRE workbook](https://sre.google/workbook/alerting-on-slos/) recommends calling a person when 2% of a 30-day budget are used
within one hour. Solve "used = $B \cdot w / T$" for $B$:

| Budget used | Within | Burn rate | Error rate, if 0.1% is allowed | What to do |
|---|---|---|---|---|
| 2% | 1 hour | $0.02 \cdot 720 / 1 = 14.4$ | 1.44% | call a person |
| 5% | 6 hours | $0.05 \cdot 720 / 6 = 6$ | 0.6% | call a person |
| 10% | 3 days | $0.10 \cdot 720 / 72 = 1$ | 0.1% | write a ticket |

How fast is the first alarm? It watches the average error rate of the last hour. When the rate jumps to $e$, this average is
$e \cdot t$ after $t$ hours (in the first hour). It reaches 0.0144 after $t = 0.0144 / e$ hours: 52 seconds for a total outage, 43
minutes for 2% errors. With 1% errors it never rings. The 6-hour rule does, after 3.6 hours. (Real rules add a second, short
window, so that the alarm stops soon after the repair.)

![How long an error budget lasts, and how fast an alarm rings](images/burn_rate.svg)

**What to look at:** on the left the burn rate is the steepness: 20 times as steep, empty 20 times as soon. On the right (both
axes are logarithmic) ten times the error rate means a tenth of the time. Wherever you are on the red line, the same 2% of the
budget are gone when the alarm rings.

**The budget in minutes.** 0.1% of 30 days are 43.2 minutes of *total* outage. If only 10% of the requests fail, the same budget
lasts 432 minutes. And a "failed" request need not be an error. Count every answer that takes longer than 500 ms as failed, and
you have an alarm for slowness, with the same arithmetic.

**Careful.** *"For five minutes the error rate was above 0.1%, so we broke our promise."* No. Five minutes at 0.2% use
$2 \cdot 5 / 43{,}200 = 0.0002$ of the budget, that is 0.02%. The promise is about the whole month. An alarm that rings every time
the line is crossed teaches people to ignore it.

**Your turn.** A model server promises 99% good answers. In a load test 819 of 895 valid requests were good. What is the burn
rate? How long would a 30-day budget last at this rate?

<details><summary>Answer</summary>

Error rate: $(895 - 819) / 895 = 0.085$. Allowed: 0.01. The burn rate is 8.5. The budget lasts $720 / 8.5 = 85$ hours, about 3.5
days.

</details>

**Where it is used.**
[observability: burn-rate alarms with two windows](https://github.com/aman1117/system-design/blob/main/observability/README.md#12-alerting-on-slos-multiwindow-multi-burn-rate) ·
[observability: a budget that may be spent on releases](https://github.com/aman1117/system-design/blob/main/observability/README.md#11-slis-slos-and-error-budgets) ·
[serving: 8.5 times the budget in a load test](https://github.com/aman1117/ml/blob/main/serving/README.md#12-slis-slos-and-error-budgets) ·
[key-value store: 14.4 for one hour, 6 for six](https://github.com/aman1117/system-design/blob/main/interviews/03-key-value-store.md#10-observability-and-slos)

---

## Retries and storms

**The question.** One click goes through five services in a row and ends at a database. Every service tries a failed call up to 3
times. Now the database is dead. How many calls does it get for this *one* click? 3? 15?

**Small example.** Begin at the bottom. Service 5 calls the database 3 times and then reports an error to service 4. Service 4
sees the error and tries again, 3 times in total, and each time service 5 calls the database 3 times: $3 \cdot 3 = 9$ calls. Every
service above multiplies by 3 again: 3, 9, 27, 81, **243**.

Now one service alone, and a database that fails half of the time. What does a request with up to 3 attempts cost? The first
attempt always happens. The second happens if the first one failed (0.5), the third if both failed (0.25). On average that is
$1 + 0.5 + 0.25 = 1.75$ calls.

![Calls that multiply from layer to layer, and calls per request against the error rate](images/layers.svg)

**What to look at:** on the left the width is the number of calls. On the right: with few errors, retries cost almost nothing. The
lines rise exactly when the database is already in trouble.

**In symbols.** A request is tried at most $k$ times (3), each attempt fails with probability $p$ (0.5) independently of the
others, and $d$ services stand in a row (5):

```math
\text{calls per request} = 1 + p + p^2 + \dots + p^{k-1} = \frac{1 - p^k}{1 - p} \qquad \text{success} = 1 - p^k \qquad \text{worst case, } d \text{ layers} = k^d
```

(For $p = 1$ every term is 1, so the sum is $k$. That is the worst case.) With $p = 0.01$ and 3 attempts you pay 1% more calls,
and only one request in a million fails. That is why everybody likes retries.

**Why it is true.** Attempt number $j + 1$ happens only if the first $j$ attempts failed: probability $p^j$. Count 1 for every
attempt that happens. Expected values add up ([Linearity of expectation](../expectation/README.md#linearity-of-expectation)), so
the average number of calls is the sum of these probabilities. For the short form call the sum $S$. In $S - pS$ everything in the
middle cancels and $1 - p^k$ is left ([Geometric sums](../sequences_sums/README.md#geometric-sums)). The layers: every call that
reaches a service becomes $k$ calls to the next one. So multiply by $k$ in each layer
([Exponential growth](../exponents_logs/README.md#exponential-growth)).

**How a storm feeds itself.** So far $p$ was a fixed number. In an overload $p$ depends on the load, and the load depends on $p$.
Take a server that can do 100 calls per second. 70 new requests arrive per second. A client waits one second and then sends the
request again, up to 4 times in total. The server does not know that the client has left, so it does the old work too. Compare two
states:

| | Good state | Storm |
|---|---|---|
| The queue is | short | longer than 1 second |
| Attempts that fail | none | all, because every answer comes too late |
| Calls per second | 70 | $4 \cdot 70 = 280$ |
| The server can do 100, so the queue | stays short | keeps growing |

Both states keep themselves alive. A short stop of the server is enough to get from the first to the second. Afterwards nothing is
broken any more, but the service stays down. This is a **metastable failure**. The test is one multiplication:

> A storm can feed itself if the load times the number of attempts is more than the server can do.

So without other protection, 4 attempts are safe only below 25% load. Or you limit the retries: with a **retry budget** of 10% (at
most one retry per ten new requests) on average at most $1.1 \cdot 70 = 77$ calls arrive per second. That is less than 100, so the
queue drains.

![Calls per second and answered requests during and after a short stop](images/storm.svg)

**What to look at:** after the stop (grey) the red service gets 280 calls per second and never again answers in time. Without
retries, or with a budget, it is back 20 to 30 seconds after the stop. Try `./run reliability/retry_storm`: even a stop of 2
seconds starts the storm.

**Careful.** *"Our clients wait longer and longer between the attempts (exponential backoff), so this can't happen to us."*
Waiting moves the calls to later, it does not remove them, and clients that failed together come back together. You also need
random waiting times ([Jitter](../randomness/README.md#jitter)) and a limit on the number of retries.

**Your turn.** Three layers, each with up to 3 retries after the first attempt. The database is down. How many calls per click (a)
as described, (b) if only the top layer retries, (c) if every layer has a retry budget of 10%?

<details><summary>Answer</summary>

(a) 3 retries are 4 attempts: $4^3 = 64$. This is the example in Google's
[SRE book](https://sre.google/sre-book/addressing-cascading-failures/). (b) 4. (c) On average at most $1.1^3 = 1.33$.

</details>

**Where it is used.**
[reliability: 243 calls, and what a budget changes](https://github.com/aman1117/system-design/blob/main/reliability/README.md#3-retries-backoff-jitter-budgets-and-amplification) ·
[reliability: a service that stays down after the trigger is gone](https://github.com/aman1117/system-design/blob/main/reliability/README.md#7-metastable-failures-when-the-overload-outlives-the-trigger) ·
[postmortems: the AWS outage of December 2021](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#17-aws-network-congestion-sustained-by-retries-2021-12-07) ·
[estimation: second requests against slow servers are load too](https://github.com/aman1117/system-design/blob/main/estimation/README.md#94-hedges-are-load-too-the-hedge-storm)

---

## Durability: failure against repair

**The question.** A file has copies on several disks, and about 2% of all disks die per year. Amazon S3 is
[designed](https://docs.aws.amazon.com/AmazonS3/latest/userguide/DataDurability.html) for a durability of 99.999999999% per year
("eleven nines"): of 100 billion files it may lose one. How can normal disks do that? Guess: how much longer does a file live with
three copies than with two? 1.5 times? 10 times? More?

**Small example.** Take terrible disks, so that we can calculate by hand. A disk dies after 100 days on average, and a repair (a
new copy on another disk) takes 1 day on average. The file has two copies.

1. *Wait.* Two disks can die, so the first death comes after $100 / 2 = 50$ days on average.
2. *Race.* One copy is left. Either the repair is done first, or the second disk dies first. Repairs come at a rate of 1 per day,
   deaths at a rate of 0.01 per day. Each side wins in proportion to its rate, so the death wins $0.01 / 1.01$ of the races, that
   is 1 of 101. A race lasts $1 / 1.01 = 0.99$ days on average.
3. *Again and again.* If you lose 1 race in 101, you need 101 rounds on average. One round is the waiting and the race:
   $101 \cdot 50.99 = 5150$ days, about 14 years.

Without any repair the file would live for $50 + 100 = 150$ days. The disks are the same. The repair makes the difference.

![Three disks over time, with their dead periods, until all three are dead together](images/race.svg)

**What to look at:** three even worse disks (they live 10 days, a repair takes 2), so that a whole life fits into the picture. One
red bar is harmless, two at the same time are dangerous. The data is lost at the first moment when all three are red.

**In symbols.** The rate $\lambda$ ("lambda") says how often one disk dies: 0.01 per day. The rate $\mu$ ("mew") says how fast a
repair is done: 1 per day. The average waiting time is 1 divided by the rate, so $1 / \lambda$ is the MTTF and $1 / \mu$ the MTTR.
MTTDL means *mean time to data loss*. For $r$ copies, if repairs are much faster than deaths:

```math
\text{MTTDL} \approx \frac{\mu^{r-1}}{r \, \lambda^r} = \frac{\text{MTTF}^{\,r}}{r \cdot \text{MTTR}^{\,r-1}}
```

Two copies: $\mu / (2\lambda^2) = 1 / 0.0002 = 5000$ days, close to the exact 5150. Three copies:
$\mu^2 / (3\lambda^3) = 1 / 0.000003 = 333{,}333$ days, about 900 years.

**Why it is true.** A disk that dies at random is like an alarm clock that can ring at any moment. We need two facts about such
clocks from [Exponential: waiting without memory](../distributions/README.md#exponential-waiting-without-memory). If several
clocks run, their rates add up: the first one rings after 1/(sum of the rates) on average. And each clock is the first one with
probability (its rate)/(sum of the rates).

*Two copies.* This is the example with letters. The wait: two clocks with the rate $\lambda$, so $\frac{1}{2\lambda}$. The race:
the rates $\lambda$ and $\mu$. It lasts $\frac{1}{\lambda + \mu}$, and you lose it with probability
$\frac{\lambda}{\lambda + \mu}$. An event with probability $q$ needs $1/q$ tries on average (the
[start-again trick](../expectation/README.md#averages-of-averages-total-expectation)), so there are
$\frac{\lambda + \mu}{\lambda}$ rounds. Rounds times time per round:

```math
\text{MTTDL} = \frac{\lambda + \mu}{\lambda} \left( \frac{1}{2\lambda} + \frac{1}{\lambda + \mu} \right) = \frac{\lambda + \mu}{2\lambda^2} + \frac{1}{\lambda} = \frac{3\lambda + \mu}{2\lambda^2}
```

With numbers: $1.03 / 0.0002 = 5150$. Next to $\mu$ the $3\lambda$ is tiny. Drop it, and $\mu / (2\lambda^2)$ is left.

*Three copies.* Now you climb a ladder, and every repair throws you one step down.

![A ladder from three copies to data loss, with the rates of deaths and repairs](images/ladder.svg)

**What to look at:** red arrows are deaths, green arrows are repairs. With two copies left the green clock is 50 times faster than
the red one, with one copy left 200 times.

Let $T_i$ be the average time to climb from $i$ lost copies to $i + 1$ for the first time, all falls included.

- $T_0$: three disks can die, so $T_0 = \frac{1}{3\lambda} = 33.3$ days.
- $T_1$: two disks can die (rate $2\lambda$), one repair runs (rate $\mu$). Something happens after $\frac{1}{2\lambda + \mu}$.
  With probability $\frac{\mu}{2\lambda + \mu}$ it is the repair. Then you must climb the first step again ($T_0$), and after that
  you are where you started ($T_1$ once more):

  $$T_1 = \frac{1}{2\lambda + \mu} + \frac{\mu}{2\lambda + \mu} (T_0 + T_1)$$

  Multiply both sides by $2\lambda + \mu$ and subtract $\mu T_1$. What is left is $2\lambda T_1 = 1 + \mu T_0$, so
  $T_1 = 34.333 / 0.02 = 1716.7$ days.
- $T_2$: one disk can die (rate $\lambda$), two repairs run (rate $2\mu$). The same steps give $\lambda T_2 = 1 + 2\mu T_1$, so
  $T_2 = 3434.33 / 0.01 = 343{,}433$ days.

Together $33 + 1717 + 343{,}433 = 345{,}183$ days, or 946 years. The third copy made the life of the file 67 times longer.

*The general product.* There is a quick way to see the size of such a number. Repairs win almost every race. So when the data is
lost, it is almost always by the straight way up, without a repair in between. The first death comes at the rate $3\lambda$. Then
deaths must win two races in a row. Their chances are $\frac{2\lambda}{2\lambda + \mu}$ and $\frac{\lambda}{\lambda + 2\mu}$. Next
to $\mu$ the $\lambda$ is tiny, so that is about $\frac{2\lambda}{\mu}$ and $\frac{\lambda}{2\mu}$. Multiply:

$$\text{losses per day} \approx 3\lambda \cdot \frac{2\lambda}{\mu} \cdot \frac{\lambda}{2\mu} = \frac{3\lambda^3}{\mu^2}$$

One divided by this rate is the MTTDL from above. The same for $n$ pieces of which any $f$ may be lost ($r$ copies: $n = r$ and
$f = r - 1$; Reed-Solomon 10 + 4: $n = 14$ and $f = 4$):

```math
\text{loss rate} \approx n\lambda \cdot \frac{(n-1)\lambda}{1\mu} \cdot \frac{(n-2)\lambda}{2\mu} \cdots \frac{(n-f)\lambda}{f\mu} \qquad\qquad \text{MTTDL} = \frac{1}{\text{loss rate}}
```

"One of $n$ disks dies, and then $f$ times in a row the next death beats all running repairs." Every step contains the factor
$\lambda / \mu$: 1/100 in the example, about 1/18,000 for real disks with a repair in one day. That is what one more copy is
worth. More exactly, divide the MTTDL of $r + 1$ copies by that of $r$ copies: $\frac{r}{r+1} \cdot \frac{\mu}{\lambda}$. From two
to three copies this is $\frac{2}{3} \cdot 100 = 67$, as you saw. (We assumed that all missing pieces are rebuilt at the same
time. If only one repair runs, the numbers 1, 2, ..., $f$ in front of $\mu$ disappear, and three copies lose data twice as often.)

**With real disks.** 2% per year means $\lambda = 0.02$ per year. This is a careful number:
[Backblaze](https://ir.backblaze.com/news/news-details/2026/Backblaze-Publishes-2025-Drive-Stats-Report-13-Years-of-Data-Show-a-Growing-Healthier-Drive-Fleet/default.aspx)
measured 1.36% on its 344,000 disks in 2025. With three copies:

| A repair takes | $\mu$ per year | Losses per year, $3\lambda^3 / \mu^2$ | Nines |
|---|---|---|---|
| 1 day | 365 | $1.8 \times 10^{-10}$ | 9.7 |
| 6 hours | 1,460 | $1.1 \times 10^{-11}$ | 10.9 |
| 1 hour | 8,760 | $3.1 \times 10^{-13}$ | 12.5 |

A repair in a little less than 6 hours gives the eleven nines. (Count nines with $-\log_{10}$ of the loss, see
[Logarithms](../exponents_logs/README.md#logarithms).) Because $\mu$ is squared, a repair that is 24 times faster loses
$24^2 = 576$ times less. AWS [describes](https://aws.amazon.com/s3/faqs/) its design with the same two rates: "a function of
storage device failure rates and the rate at which S3 can detect failure and then re-replicate data".

**Which assumption makes eleven nines?** Look at the result from the other side. Each disk is dead for about the share
$\lambda / \mu$ of the time: its repair time divided by its life ([first lesson](#availability-and-nines)). The file is lost when
one disk dies while the two others are already dead. One disk dies $\lambda$ times per year. At that moment the two others are
dead with probability $\frac{\lambda}{\mu} \cdot \frac{\lambda}{\mu}$ ([second lesson](#series-and-parallel)). Each of the three
disks can be the last one, so the loss rate is $3 \cdot \lambda \cdot \frac{\lambda}{\mu} \cdot \frac{\lambda}{\mu}$. It is the
same formula, and now you see where it is weak: we multiplied. That is allowed only if the disks die **independently** of each
other. All the nines come from this one word.

**Why real losses are larger.** Many real failures have one cause that hits all copies:

- *Common causes.* A power cut, a fire, a series of disks with the same fault. You saw Google's numbers in
  [Failures that come together](#failures-that-come-together).
- *Software.* A bug that deletes or damages a file does it to every copy.
- *People.* In 2017 GitLab
  [lost six hours of changes](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#6-gitlab-wrong-host-delete-backups-that-did-not-work-2017-01-31)
  in its database. No disk had died. Somebody had deleted the data on the wrong server.

Such events don't have to win a race. They come at their own rate $c$, and rates add up: loss rate
$\approx \frac{3\lambda^3}{\mu^2} + c$. If something destroys all copies of a file only once in a million years, then
$c = 10^{-6}$ per year, and the file has 6 nines, whatever the disks do.

![Nines against repair time for several schemes, with a limit at six nines](images/repair_speed.svg)

**What to look at:** the straight lines are the model with independent disks. With more copies they are steeper: a faster repair
helps more. The red line is the limit that one rare event for all copies sets. Above it, the model promises more than you will
get.

So read "eleven nines" as a statement about disks. AWS says itself that its durability "does not protect against accidental or
malicious deletes". Against the rest you need other buildings, old versions, a delayed delete, and a backup that you have tested.

**Computing it.** With real disks the two rates are more than 10,000 times apart. A normal equation solver subtracts numbers that
are almost equal, step after step. For Reed-Solomon 10 + 4 with a repair in 6 hours, its result in double precision is
[mostly rounding error](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means),
on every processor. Change the 2% in the 10th digit, and you get a completely different answer. The typical error is more than
100%, and about half of the answers are even negative. The rule of the ladder, $(n - i) \lambda T_i = 1 + i \mu T_{i-1}$, only
adds, multiplies and divides positive numbers, so almost no digits are lost. `system-design/blob_storage/durability.hpp` works
this way. [Rounding errors that grow](../numerics/README.md#rounding-errors-that-grow) explains the trap.

**Careful.** *"The MTTDL is 5.6 billion years, so my data is safe for billions of years."* This number (three copies, repair in
one day) belongs to *one* group of three disks. With a billion groups you lose one every 5.6 years. Real disks also get old, and a
repair has a fixed length, while our clocks have no memory. Use the formula to compare designs, not to predict the future. (The
title of a [well-known paper](https://www.usenix.org/legacy/events/hotstorage10/tech/full_papers/Greenan.pdf) calls it "mean time
to meaningless".)

**Your turn.** You keep two copies. 2% of the disks die per year, and a repair takes one day. (a) How often does one pair lose its
file? (b) You have 1,000,000 pairs. How many losses per year? (c) You make the repair 10 times faster. What changes for two
copies, and what would change for three?

<details><summary>Answer</summary>

(a) $2\lambda^2 / \mu = 2 \cdot 0.0004 / 365 = 2.2 \times 10^{-6}$ per year. (b) 2.2 per year. (c) Two copies: 10 times fewer
losses, because $\mu$ appears once. Three copies: 100 times fewer, because $\mu$ is squared.

</details>

**Where it is used.**
[blob storage: what eleven nines actually means](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[estimation: replicas, repair time and random placement](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss) ·
[Amazon S3: durability as a process](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#6-amazon-s3-durability-as-a-process-strong-consistency-as-an-upgrade) ·
[object storage: the lost zone decides, not the disks](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#63-data-placement-and-erasure-coding-across-azs) ·
[instagram: repair time is a durability knob](https://github.com/aman1117/system-design/blob/main/interviews/27-instagram.md#63-storage-layout-and-lifecycle-350-pb-a-year-that-never-goes-away)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "99.9% is almost always up." | It is 43 minutes down every month. | Turn every percentage into minutes. |
| "An MTTF of 1,000,000 hours means 114 years." | No disk lives that long. | It is a rate for a crowd: 0.88% die per year. |
| "Two copies at 99% give 99.99%." | Only if nothing can stop both together. | Add the common cause $c$. It is a floor. |
| "One of three zones can die, so buy a third more." | You lose a third of what you bought. | Buy $z/(z-1)$ times as much: half more. |
| "The error rate is only 2%." | With 99.9% promised it is 20 times too much. | Look at the burn rate. |
| "Retries make us more reliable." | Not in an overload: they are the overload. | Retry in one layer, with a budget and jitter. |
| "Eleven nines: my data can't be lost." | The number is about disks that die independently. | Bugs and people need versions and backups. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule
use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A service promises 99.5%. So it may be down 0.5% of the time. 30 days have 43,200 minutes. How
long may it be down in 30 days?

<details><summary>Answer</summary>

$0.005 \cdot 43{,}200 = 216$ minutes, or 3.6 hours.

</details>

**2.** *(Finish the last two steps.)* Four services in a row are up 99.95% each. Small downtimes add up: $4 \cdot 0.05 = 0.2$
percent. So the chain is up … % of the time and down … hours a year.

<details><summary>Answer</summary>

99.8%. A year has 8,760 hours: $0.002 \cdot 8760 = 17.5$ hours. (Exactly 17.51 hours: $0.9995^4 = 0.998001$.)

</details>

**3.** A video service needs 100 servers at peak. It runs in 4 regions of the same size and must survive the loss of one. How many
servers do you buy? How busy are they at a normal peak?

<details><summary>Answer</summary>

Three regions must carry everything: $100 / 3 = 33.3$, so 34 per region and $4 \cdot 34 = 136$ servers. Busy: $100 / 136$, or 74%.

</details>

**4.** *(Needs [Expected value](../expectation/README.md#expected-value) and
[Rates](../units/README.md#rates-amount-time-and-rate).)* You run 100,000 disks with an MTTF of 1,000,000 hours. How many disks do
you replace per week, on average?

<details><summary>Answer</summary>

One disk fails 1/1,000,000 times per hour. A week has 168 hours: $100{,}000 \cdot 168 / 1{,}000{,}000 = 16.8$ disks. If the real
rate is 2% per year, it is $100{,}000 \cdot 0.02 / 52 = 38$.

</details>

**5.** *(Needs [Logarithms](../exponents_logs/README.md#logarithms).)* A server is up 95% of the time. How many independent copies
do you need for 99.9999%? Would you believe the result?

<details><summary>Answer</summary>

All $n$ copies are down $0.05^n$ of the time. We need $0.05^n \le 10^{-6}$. Take logarithms with base 10: $1.301 \cdot n \ge 6$,
so $n \ge 4.6$, and that means 5 copies. Not in real life: a common cause that is active for more than 32 seconds a year already
breaks the promise.

</details>

**6.** Google's workbook on alarms says about a service with 10 requests per hour and a promise of 99.9%: one failed request is a
"1,000x burn rate" and used "13.9% of the 30-day error budget". One of the two numbers is wrong. Which one?

<details><summary>Answer</summary>

One of 10 requests is an error rate of 10%. The burn rate is $0.1 / 0.001 = 100$, not 1,000. The second number fits to 100: in one
hour the budget used is $100 \cdot 1 / 720 = 0.139$. It pays to check a formula from two sides, also in good books.

</details>

**7.** Each deployment makes 5% of the requests fail for 4 minutes. You promise 99.9% over 30 days. How many deployments fit into
the budget, if nothing else goes wrong?

<details><summary>Answer</summary>

The budget is 43.2 minutes of total outage. One deployment costs $0.05 \cdot 4 = 0.2$ such minutes. $43.2 / 0.2 = 216$
deployments, about 7 per day.

</details>

**8.** A database can do 300 queries per second. A web application sends 280 per second. If there is no answer within one second,
it sends the query a second time. The network is gone for 10 seconds. Afterwards the database does not come back. Why not? How far
must the traffic fall?

<details><summary>Answer</summary>

After the break every query waits longer than one second, so each is sent twice: $2 \cdot 280 = 560$ per second, more than 300.
The queue can't shrink. It shrinks only if twice the traffic is less than 300, so below 150 per second. (This example comes from
the [paper](https://sigops.org/s/conferences/hotos/2021/papers/hotos21-s11-bronson.pdf) that gave metastable failures their name.)

</details>

**9.** You replace three copies by Reed-Solomon 4 + 2: 6 pieces, any 4 are enough. Both survive 2 losses. Disks and repair time
stay the same. Which one loses data more often, and by what factor?

<details><summary>Answer</summary>

Three copies: $3\lambda \cdot \frac{2\lambda}{\mu} \cdot \frac{\lambda}{2\mu} = \frac{3\lambda^3}{\mu^2}$. Six pieces:
$6\lambda \cdot \frac{5\lambda}{\mu} \cdot \frac{4\lambda}{2\mu} = \frac{60\lambda^3}{\mu^2}$. That is 20 times as often: more
disks can start the trouble, and more disks can finish it. In return you store 1.5 times the data instead of 3 times.

</details>

**10.** *(Explain it.)* Your manager says: "We have three servers with 99% each, so we have six nines." Answer in three sentences.

<details><summary>One possible answer</summary>

Six nines means that all three are down together for only 32 seconds a year, and that is right only if nothing can stop them
together. But they get the same releases, use the same database and sit behind the same load balancer, and each of these is one
box in series with all three. So let us list what they share, estimate how often it fails, and spend our money there, because that
number is the floor.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What does 99.99% mean in minutes, and what follows for the design?</summary>

$0.0001 \cdot 525{,}600 = 52.6$ minutes a year, 4.3 minutes a month. That is less than a person needs to wake up, log in and
understand the problem. So detection and repair must be automatic, and a bad release must be rolled back automatically.

</details>

<details><summary>2. Your service calls ten others, each 99.9%. How available can it be, and what can you do?</summary>

$0.999^{10} = 0.990$, if they fail independently: about 87 hours down a year. Make some of them optional (show the page without
recommendations), use cached answers, or run copies of the weakest ones. An optional service leaves the product, so it costs
nothing any more.

</details>

<details><summary>3. Two replicas at 99% each. Is the pair at 99.99%?</summary>

Only if they fail independently. Add the common causes: $P(\text{both down}) \approx 0.01^2 + c$. As soon as shared things (a
config push, the network, a bug) stop both for more than 4.3 minutes a month, $c$ is the larger part. More replicas don't help
against $c$; staged releases and separate zones do.

</details>

<details><summary>4. Why do three zones need 50% extra capacity and not 33%?</summary>

After the loss the other two must carry everything, so each zone must be built for half of the peak: 3 times 50% is 150%. In
general $z/(z-1)$. With two zones it is 200%, which is a good reason for three. If you allow the survivors to run hotter for some
hours, you need less.

</details>

<details><summary>5. Where does the burn rate 14.4 in alarm rules come from?</summary>

From "2% of a 30-day budget in one hour": $0.02 \cdot 720 / 1 = 14.4$. At this speed the whole budget is gone after
$720 / 14.4 = 50$ hours. The alarm needs an error rate of $14.4 \cdot 0.1$, that is 1.44%, for a promise of 99.9%. A second rule
with a longer window finds slow problems.

</details>

<details><summary>6. The cause of an outage is repaired, but the service stays down. What do you suspect, and what do you do?</summary>

A metastable failure: retries keep the load above the capacity. Every answer comes too late, so every request uses all its
attempts. Load times attempts is larger than what the servers can do. Get out by reducing the load: switch retries off, reject
requests early, empty the queue, then let the traffic back in slowly. Prevent it with retry budgets and by not working on requests
whose client has left.

</details>

<details><summary>7. How do three copies on disks that die 2% per year reach eleven nines?</summary>

Data is lost only if two more disks die before the repairs are done. The rate is about
$3\lambda \cdot \frac{2\lambda}{\mu} \cdot \frac{\lambda}{2\mu} = 3\lambda^3/\mu^2$. With $\lambda = 0.02$ per year and a repair
in 6 hours ($\mu = 1460$ per year) it is $1.1 \times 10^{-11}$ per year, almost eleven nines. All of this assumes that disks die
independently.

</details>

<details><summary>8. Would you add a fourth copy or make the repair faster?</summary>

First ask what really destroys data here. If it is disks: a fourth copy brings a factor of $\frac{3}{4} \cdot \mu / \lambda$, many
thousands, and costs a third more storage. With three copies, a repair that is 10 times faster brings a factor of 100 and costs
only network and planning. If it is bugs, people or a whole building, neither helps: use another region, versions, delayed
deletes and tested backups.

</details>

## Resources

- [Google SRE book: Embracing Risk](https://sre.google/sre-book/embracing-risk/): why 100% is the wrong goal, availability per
  request, and what an error budget is for.
- [Google SRE workbook: Alerting on SLOs](https://sre.google/workbook/alerting-on-slos/): six alarm rules, from bad to good, with
  burn rates (and the slip of problem 6).
- [AWS: Timeouts, retries and backoff with jitter](https://aws.amazon.com/builders-library/timeouts-retries-and-backoff-with-jitter/):
  the 243 calls, token buckets for retries, and why jitter.
- [Ford et al., Availability in Globally Distributed Storage Systems](https://static.usenix.org/event/osdi10/tech/full_papers/Ford.pdf)
  (OSDI 2010): one year of real failures at Google, and what they do to the model of the last lesson.
- Next in this repo: [Markov chains](../stochastic/README.md#markov-chains) for the ladder in general, and
  [Why waiting explodes near full load](../queueing/README.md#why-waiting-explodes-near-full-load) for the queue behind a storm.
