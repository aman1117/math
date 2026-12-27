# Decisions

The other modules of this book calculate: how likely, how many, how long. This one uses such numbers to choose. Block a payment or let it through?
Rent a server or reserve it? How many spare machines? Which headline next? The answer is almost never "the more likely case" or "the average". You put
a price on both possible mistakes and compare.

**After this module** you can turn two costs into a threshold, find the point from which option B is cheaper, say how much spare capacity pays off,
cross out options that nobody needs, decide how much to try out, and explain why some auctions make honesty the best plan.

**Before you start:** you need the average of an uncertain amount ([Expected value](../expectation/README.md#expected-value)), straight lines
([Straight lines](../functions/README.md#straight-lines)) and percentiles ([Percentiles](../statistics/README.md#percentiles)). Quick test: a loss of
75 dollars that happens with probability 0.2 costs 15 dollars on average, and if $10 h = 672$, then $h = 67.2$. If both make sense to you, you are
ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Expected loss](#expected-loss) | This payment is fraud with a probability of 40%. Do I block it? |
| [Break-even points](#break-even-points) | Rent a server by the hour or sign for three years? Build or buy? |
| [Too much or too little: the newsvendor](#too-much-or-too-little-the-newsvendor) | How many machines should wait for work that may not come? |
| [Trade-off curves and Pareto choices](#trade-off-curves-and-pareto-choices) | No option wins everywhere. Which ones can I cross out at once? |
| [Explore or exploit](#explore-or-exploit) | One video did well 30 times, a new one 3 times. Which one do I show next? |
| [Games and auctions](#games-and-auctions) | A click is worth 2 dollars to me. What do I bid? |

| File | What it shows |
|---|---|
| `one_more_visual.cpp` | **Step by step in your terminal:** how many machines should be ready? One machine at a time, until the newsvendor rule appears. Press Enter for each step. |
| `bandit.cpp` | Five rules learn which video is better. Change the rates, the number of viewers and the share of random views. |
| `auction.cpp` | Second price against first price: which bid brings the most? Change your value and the number of rivals. |
| `rules.hpp` | The rules of this module as small C++ functions. All programs here use them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module decisions`). |
| `decisions_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** take the first three lessons in order, because the same comparison comes back in each of them. Run
`./run decisions/one_more_visual` after the third one, and `./run decisions/bandit` together with the fifth. Do the [mixed practice](#mixed-practice)
on another day.

Every lesson ends with a **decision**: what to choose, the numbers behind it, and what would change it. The last part is the most useful one. Prices
get old quickly. The sentence "it turns around at 40%" doesn't.

---

## Expected loss

**The question.** A customer orders shoes for 60 dollars. Your model says that this payment is fraud with a probability of 40%. So it is more likely
to be honest than not. Do you block it or let it through? Decide before you read on.

**Small example.** The shop buys these shoes for 42 dollars, so it earns 18 dollars with an honest customer. What does each of the two possible
mistakes cost, compared with the right choice?

- *You let a thief through.* The shoes are gone: 42 dollars. The owner of the stolen card gets his 60 dollars back, and the bank takes a fee of 15
  dollars for this. Together you lose $42 + 15 = 57$ dollars.
- *You block an honest customer.* You miss the profit of 18 dollars.

Take 100 such payments. If the model is right, 40 of them are fraud on average, and 60 are honest:

| All 100 payments | Mistakes | Cost |
|---|---|---|
| let them through | 40 thieves, 57 dollars each | 2,280 dollars |
| block them | 60 honest customers, 18 dollars each | **1,080 dollars** |

Block them, although most of the blocked customers are honest. Now take 100 payments with only 10% fraud. Letting them through costs
$10 \cdot 57 = 570$ dollars, blocking them $90 \cdot 18 = 1{,}620$. These should pass. Somewhere between 10% and 40% the better choice changes.

**In symbols.** The **expected loss** of a choice is what it costs on average: each possible loss times its probability, added up. Let $p$ be the
probability of fraud, $M$ the cost of a missed fraud (57) and $W$ the cost of a wrong block (18):

```math
\text{let it through: } \; p \cdot M
\qquad
\text{block it: } \; (1 - p) \cdot W
\qquad
\text{block if } \; p > p^{\ast} = \frac{W}{W + M} = \frac{18}{18 + 57} = 0.24
```

"Block if $p$ is above $p^\ast$ ('p star'): the cost of a wrong block, divided by both costs together." Such a border is called a **threshold**. At
$p = 0.4$ the two averages are 22.80 and 10.80 dollars per payment.

![Average loss of both choices, for shoes and for a game key](images/threshold.svg)

**What to look at:** the thick line is the cheaper choice at every $p$. For shoes the lines cross at 24%. A game key costs the shop only 6 of the 60
dollars, so a missed fraud costs 21 and a wrong block 54, and the lines cross at 72%. The same customer with 40% is blocked on the left and welcome on
the right.

**Why it is true.**

1. Blocking is cheaper if $(1 - p) \cdot W < p \cdot M$.
2. Multiply out: $W - pW < pM$. Add $pW$ on both sides: $W < p \cdot (W + M)$.
3. Divide by $W + M$. It is positive, so the sign stays: $W / (W + M) < p$.

There is only one such point, because with growing $p$ the first loss only rises and the second one only falls.

*Why compare averages at all?* Because you decide a million times. The bill at the end of the year is the number of payments times the average loss,
and luck hardly plays a role ([The law of large numbers](../averages_tails/README.md#the-law-of-large-numbers)). Whoever takes the smaller expected
loss every time gets the smaller bill.

*Where does 50% come from?* Put $W = M$ into the formula and you get 1/2. So "take the more likely case" is right only if both mistakes cost the same.

**The same two costs in other places.** (For the posts any unit will do. The harm grows with the number of readers.)

| Do you ... | You don't, but you should: $M$ | You do, but you shouldn't: $W$ | Do it above |
|---|---|---|---|
| block a payment for shoes? | 57 dollars | 18 dollars | 24% |
| block a payment for a game key? | 21 dollars | 54 dollars | 72% |
| hide a post with 100 readers until a person has checked it? | 1 | 10 | 91% |
| hide the same post when it has 100,000 readers? | 1,000 | 10 | 1% |

**A list of risks** uses the same product, "likelihood times impact". A fire in the data centre (1% a year, 5 million dollars) costs 50,000 dollars a
year on average, a table deleted by mistake (30%, 100,000 dollars) costs 30,000. So look at the fire first, and pay at most 50,000 dollars a year to
get rid of it.

**The same average, another risk.** You keep 10 million blocks of data on 1,000 machines, three copies of each. A power failure kills 10 machines at
the same moment. A block is lost if all three copies were on them.

- *Each block on three random machines.* The 10 dead machines contain 120 groups of three, and all 1,000 machines contain 166,167,000
  ([combinations](../counting/README.md#choices-combinations)). So a block is lost with probability $120 / 166{,}167{,}000$, and of 10 million blocks
  7.2 are lost on average. Almost every such failure destroys some.
- *Fixed groups of three machines.* There are only 333 groups, and each one dies with this same small probability. So a group dies in one of 4,158
  failures. But then all its 30,030 blocks are gone.

The averages are equal: $30{,}030 / 4{,}158 = 7.2$. So the expected number of lost blocks can't decide. Ask what one *event* costs: the night shift,
the search for old backups, the letters to the customers. Most of this is the same for 7 blocks and for 30,000, so it is better to pay it rarely. That
is why many operators prefer the groups ([Cidon and others, 2013](https://www.usenix.org/conference/atc13/technical-sessions/presentation/cidon)).

![Blocks lost so far, for random machines and for fixed groups](images/same_average.svg)

**What to look at:** both lines climb equally fast on average. The blue one means a bad day after almost every failure. The orange one means two very
bad days in 10,000 failures.

And a loss that ends the company? You can't repeat it a million times, so its average tells you nothing. First cross out every choice that can ruin
you. Then compare averages.

**Careful.** Two traps:

- *"A missed fraud costs the 60 dollars and the fee."* No. The 60 dollars came and went again. If you block the thief, you keep the shoes and earn
  nothing. If you don't, you lose the shoes and the fee. The difference is 57. With 75 the border falls to 19% (a common shortcut), and you send away
  good customers. A cost is always a difference between two choices, so measure both from the same zero.
- *"The model says 0.4, so 40 of 100 are fraud."* Only if the model is **calibrated** ([Calibration](../metrics/README.md#calibration)). Many models
  return a score that is good for sorting and for nothing else. If "0.4" happens to mean 10%, this rule blocks the wrong people.

**The decision.** Block shoes above 24% and game keys above 72%. *What would change it:* the profit; the price (for shoes of 1,000 dollars, again with
30% profit, the fee hardly matters, and the border is 30%); and most of all a third choice. You can ask the customer's bank to check him. Suppose the
bank then carries the risk, and 10% of the honest customers give up at this step. At $p = 0.4$ that costs $0.6 \cdot 0.1 \cdot 18 = 1.08$ dollars
instead of 10.80. A better option beats a better threshold.

**Your turn.** You send a text message, and the provider doesn't answer in time. From your logs you know that 90% of such messages were delivered
anyway. Do you send it again? (a) It is a login code. A lost code costs 100 cents, because the user calls the support. A second code costs 1 cent. (b)
It is an advertisement. A lost one costs 1 cent, a second one 5 cents, because it annoys the customer.

<details><summary>Answer</summary>

"Doing it" means sending again. That is wrong if the first message has arrived. (a) $p^\ast = 1 / (1 + 100) = 0.01$. The message is lost with
probability 0.1. That is above the threshold: send again. (b) $p^\ast = 5 / (5 + 1) = 0.83$. Now 0.1 is far below it: don't. The same timeout, two
decisions.

</details>

"Act now or wait?" is a question about expected losses, too. Try it: [problem 3](#mixed-practice).

**Where it is used.**
[fraud detection: a threshold made of money](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#64-the-decision-rules-model-review-thresholds-and-explanations) ·
[content moderation: posts with many readers get a lower threshold](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#62-classifiers-and-thresholds-per-policy) ·
[notification system: duplicates or losses, decided for each kind of message](https://github.com/aman1117/system-design/blob/main/interviews/07-notification-system.md#61-delivery-semantics-duplicates-vs-losses-decided-per-category) ·
[blob storage: fixed groups lose data rarely, but then a lot (question 23)](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#19-interview-check) ·
[principal: which risks deserve a monthly look](https://github.com/aman1117/system-design/blob/main/principal/README.md#14-risk-influence-and-the-organization)

---

## Break-even points

**The question.** A cloud server costs 10 cents per hour if you rent it by the hour. If you sign a contract for three years, it costs only 4 cents.
But then you pay for *every* hour, also at night. You need the server 50 hours a week. Which one is cheaper?

**Small example.** A week has 168 hours.

| | used 50 hours a week | used all 168 hours |
|---|---|---|
| by the hour | $50 \cdot 10 = 500$ cents | $168 \cdot 10 = 1{,}680$ cents |
| three-year contract | $168 \cdot 4 = 672$ cents | $168 \cdot 4 = 672$ cents |

For office hours the "cheap" contract costs a third more. For a server that never sleeps it saves 60%. So there must be a number of hours $h$ at which
both cost the same: $10 h = 672$, so $h = 67.2$. That is 40% of the week.

**In symbols.** Each option has a fixed cost $F$ and a cost $v$ for each unit ([Cost models](../units/README.md#cost-models)). Option B has the higher
fixed cost and the lower cost per unit. Set both totals equal and solve for the number of units $x$:

```math
F_A + v_A x = F_B + v_B x
\qquad\Rightarrow\qquad
x^{\ast} = \frac{F_B - F_A}{v_A - v_B} = \frac{672 - 0}{10 - 0} = 67.2 \text{ hours}
```

"The **break-even point** is the extra fixed cost, divided by the saving per unit." Below it A is cheaper, above it B. For the contract the length of
the week cancels: $4 / 10 = 0.4$. The contract wins if you use the server more than 40% of the time.

![Cost of a server by share of use, and the debt of building over the months](images/break_even.svg)

**What to look at:** on the left, follow the lowest line. It changes from orange to blue at 40%. The one-year contract is never the lowest. It is for
servers that you may not need for three years. The right side is explained below.

**Why it is true.** B starts with a debt of $F_B - F_A$. Every unit pays back $v_A - v_B$, always the same positive amount. After $x$ units you have
paid back $(v_A - v_B) \cdot x$. The debt is gone exactly when this equals $F_B - F_A$. Before that A is ahead. After that B is ahead, and it stays
ahead, because every further unit adds to the lead. So there is one point, and one clear winner on each side.

**One division, many decisions.** The sources of these numbers are linked below:

| You pay | You save | It pays off from |
|---|---|---|
| 1 dollar to encode one hour of video in a smaller format | 0.00027 dollars per hour that somebody watches | 3,700 watched hours |
| 3 minutes to restart a training job without its slow GPU | 10% of every minute that is left | 30 minutes of remaining work |
| 0.000041 dollars a month to keep an object in memory | 0.30 dollars a month for each read per second that the database is spared | 0.00014 reads per second: one every 2 hours |
| 1 million dollars a year for a spare zone ([reliability](https://github.com/aman1117/system-design/blob/main/reliability/README.md#17-principal-level-lens)) | 7.9 hours of downtime a year | 127,000 dollars per hour of downtime |

With more than two options, compute every total for your own number of units and take the lowest.

**When the costs are not straight lines** the division fails, but the method stays: write down both costs, set them equal, solve, and test one point
on each side. Example: a search may return only a share $s$ of the $n$ items. Walking through the index needs about $300 / s$ comparisons (the fewer
items are allowed, the more you walk past). Comparing with every allowed item needs $s n$. They are equal if $300 / s = s n$, so $s^2 = 300 / n$ and
$s^\ast = \sqrt{300 / n}$. For 3,000 items that is 0.32, for 100 million it is 0.0017. If the filter lets less than this through, don't use the index.

**Build or buy?** A vendor sells a service for 45,000 dollars a month. Your own version would take three people one year: 750,000 dollars. After that
1.5 people and some servers keep it running for 39,250 dollars a month. After the first year you have paid 750,000 instead of
$12 \cdot 45{,}000 = 540{,}000$ dollars. That is a debt of 210,000. Every further month pays back $45{,}000 - 39{,}250 = 5{,}750$. So it takes
$210{,}000 / 5{,}750 = 36.5$ months more, and building pays off in month 49. (If you can wait for a year. If you must pay the vendor in the meantime,
the debt is 750,000, and it takes until month 143.)

Now change one number. If two people are needed instead of 1.5, your version costs 49,667 a month, more than the vendor. It never pays off. Look at
the right side of the picture again: half a person decides.

**Careful.** *"We have already spent 500,000 dollars on our own version, so we must finish it."* This money is gone, whatever you choose. It stands on
both sides of the comparison and cancels. Count only what is still ahead. If finishing costs 300,000 dollars and then saves 5,000 a month, you need 60
months. Would you start such a project today? If not, don't finish it. (Money that is gone is called **sunk cost**.)

**The decision.** Sign for three years for every server that you will use more than 40% of these three years, and rent the rest by the hour. And buy
the service: month 49 is far away, and a small mistake in the plan moves it to "never". *What would change it:* for the server, how long you need it.
40% of three years are 14.4 months. So for a server that runs day and night the contract has paid off after 14.4 months, even if you never use it
again. For the service, the price. If the vendor takes 40% more, 63,000 dollars a month, then building is cheaper from the start.

**Your turn.** Your own rate limiter costs 11,000 dollars a month, for any number of requests. A vendor takes 60 cents per million requests. (a) From
how many requests a month is your own cheaper? (b) You have 10 million requests a day. What do you do?

<details><summary>Answer</summary>

(a) $11{,}000 / 0.60 = 18{,}333$ million, so about 18 billion requests a month. (b) 300 million requests a month cost 180 dollars at the vendor. Buy.
You are 60 times below the break-even point, so no small mistake in the numbers can change this.

</details>

**Where it is used.**
[principal: contracts, build or buy](https://github.com/aman1117/system-design/blob/main/principal/README.md#10-cost-modelling-and-tco) ·
[caching: how often must an object be read?](https://github.com/aman1117/system-design/blob/main/caching/README.md#12-the-cost-model-ram-dollars-vs-database-dollars) ·
[video streaming: only popular videos get the better format](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#11-cost) ·
[training platform: when to throw out a slow GPU](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#64-failure-detection-automatic-restart-stragglers-and-bad-gpus) ·
[search and geo: use the index or compare with everything?](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#85-filtered-vector-search-pre-filter-post-filter-or-filter-during-traversal)

---

## Too much or too little: the newsvendor

**The question.** Every morning you start virtual machines for the test jobs of the day. On average five are needed. How many do you start: fewer than
five, five, or more?

**Small example.** This is what the last ten days needed, sorted: **2, 3, 3, 4, 4, 5, 5, 6, 8, 10**. The average is 5.

An idle machine costs 1 dollar a day. A missing machine costs 7 dollars, because a developer waits. Start with five machines, and then ask again and
again: is *one more* worth it?

| Machine | Needed on | Saves | Idle on | Costs | Worth it? |
|---|---|---|---|---|---|
| number 6 | 3 days (6, 8, 10) | $3 \cdot 7 = 21$ | 7 days | 7 | yes, +14 |
| number 7 | 2 days (8, 10) | 14 | 8 days | 8 | yes, +6 |
| number 8 | 2 days (8, 10) | 14 | 8 days | 8 | yes, +6 |
| number 9 | 1 day (10) | 7 | 9 days | 9 | no, −2 |
| number 10 | 1 day (10) | 7 | 9 days | 9 | no, −2 |

So start **eight**. That is 60% more than the average, and most of the time some machines have nothing to do. But the ten days cost 46 dollars instead
of 72. (With five machines, 9 are missing in the ten days and 9 are idle: $9 \cdot 7 + 9 \cdot 1 = 72$. With eight it is
$2 \cdot 7 + 32 \cdot 1 = 46$.)

**In symbols.** Let $D$ be the demand, the number that is needed, and $Q$ the number that you prepare. Let $c_u$ ("c under") be the cost of one too
few, and $c_o$ ("c over") the cost of one too many:

```math
\text{take the smallest } Q \text{ with} \quad P(D \le Q) \;\ge\; \frac{c_u}{c_u + c_o} = \frac{7}{7 + 1} = 0.875
```

"Have so much that it is enough with this probability: the cost of too few, divided by both costs." The fraction is called the **critical ratio**.
Check it: seven machines are enough on 8 of 10 days, 0.8, not yet. Eight are enough on 9 of 10 days, 0.9. So $Q = 8$. In other words, $Q$ is a
[percentile](../statistics/README.md#percentiles) of the demand, here the 87.5th. The average does not appear at all.

The name comes from a **newsvendor**, who buys newspapers in the morning. If he buys too few, he misses sales. If he buys too many, he has waste paper
in the evening.

![Ten days and eleven machines as a grid, and the total cost for every number of machines](images/one_more.svg)

**What to look at:** on the left, each column is one machine, and each blue cell a day that needs it. A column is worth its money if its blue part is
higher than the red line. On the right, the total cost is lowest at eight. It rises quickly to the left and slowly to the right: if you are not sure,
take a few more.

**Why it is true.** Suppose you have $Q$ machines and think about one more.

1. The new one is needed exactly if the demand is larger than $Q$. Write $F = P(D \le Q)$. Then this has the probability $1 - F$.
2. If it is needed, it saves $c_u$. If not, it costs $c_o$. On average it brings $(1 - F) \cdot c_u - F \cdot c_o = c_u - F \cdot (c_u + c_o)$.
3. This is positive exactly while $F < c_u / (c_u + c_o)$.
4. With every machine that you add, $F$ can only grow: what was enough for a day is still enough. So the gain of the next machine can only get
   smaller. After the first "no" there is never a "yes" again.

Step 4 is the reason why you may stop at the first "no". You have found the best number of all, not only a good one.

**The same rule for the third time.** "Do it if the chance that it is right is higher than the cost of doing it wrongly, divided by both costs":

| Decision | It is right if | Do it above |
|---|---|---|
| block a payment for shoes | it is fraud | $18 / (18 + 57) = 0.24$ |
| sign a contract for a server (4 cents wasted, or 6 cents saved) | you use the server | $4 / (4 + 6) = 0.4$ |
| start one more machine | it is needed | $1 / (1 + 7) = 0.125$ |

**A hotel with more bookings than rooms** asks the same question for one more booking. It has 100 rooms, and each guest comes with probability 95%. A
guest brings 200 dollars. A guest without a room costs 1,000 dollars: a taxi, another hotel, an apology. (A guest who stays away changes nothing.) So
accept the next booking while the house is already full with a chance below $200 / (200 + 1{,}000) = 1/6 = 16.7$ percent:

| Bookings so far | 100 | 101 | 102 | 103 | 104 |
|---|---|---|---|---|---|
| chance that 100 or more of them come | 0.6% | 3.6% | 11.0% | 23.7% | 40.1% |

After 102 bookings accept one more, after 103 stop. The best limit is 103 bookings for 100 rooms. (The table
counts yes and no answers of independent guests: [Bernoulli and binomial](../distributions/README.md#bernoulli-and-binomial). If a conference is
cancelled, many guests stay away together, and the table is wrong.)

**The hard part is the two costs.** Ask two questions.

- *What really happens?* On a large test platform, a job without a machine makes a developer wait 45 seconds, until a new one has started. At 100
  dollars an hour that is 1.25 dollars. A machine that is idle for the same 45 seconds costs 0.001 dollars. The critical ratio is 0.9992: be ready for
  all but one of 1,250 moments. How much [headroom](../units/README.md#peaks-averages-and-headroom) a fleet needs is the same question: an overload
  against idle servers.
- *Until when?* Both costs count until you can decide again. You may add a three-year contract next month, but you can't give one back. So "too few"
  costs one month at the high price, and "too many" costs three years. That is why you sign only for the load that you are sure of, even if you expect
  growth.

**Careful.** *"Plan for the average."* With five machines, somebody waits on 3 of 10 days. If both mistakes cost the same, the ratio is 1/2, and the
right number is the *median*. A second trap: ten days can't show you a 99.9th percentile. The rarer the moment you prepare for, the more data you need
([Percentiles and tail latency](../averages_tails/README.md#percentiles-and-tail-latency)).

**The decision.** Start eight machines. *What would change it:* the cost of waiting. If a missing machine costs 2 dollars instead of 7, the ratio is
0.67 and five are enough. If it costs 30, take all ten. And best of all: machines that start in 2 seconds instead of 45. Then a missing one costs
almost nothing.

**Your turn.** GPUs must be ordered nine months ahead. Your forecast: you will need 100 (30% likely), 150 (40%), 200 (20%) or 300 (10%). A GPU too
many costs 20,000 dollars, one too few costs 30,000, because you must rent one somewhere else. How many do you order? And if a missing GPU costs
300,000 dollars, because you lose customers?

<details><summary>Answer</summary>

The ratio is $30 / (30 + 20) = 0.6$. 100 GPUs are enough with probability 0.3, 150 with $0.3 + 0.4 = 0.7$. So order 150. With 300,000 dollars the
ratio is $300 / 320 = 0.94$. 200 GPUs are enough with probability 0.9, and that is not enough any more. Order 300. The forecast is the same. Only the
cost of being wrong has changed.

</details>

**Where it is used.**
[hotel reservation: how many guests may be overbooked?](https://github.com/aman1117/system-design/blob/main/interviews/26-hotel-reservation.md#62-concurrency-and-overbooking-one-transaction-one-invariant) ·
[CI platform: how many idle machines are worth paying for](https://github.com/aman1117/system-design/blob/main/interviews/28-ci-cd-platform.md#12-what-great-looks-like-senior-vs-staff-vs-principal) ·
[estimation: GPUs with a long delivery time (question 25)](https://github.com/aman1117/system-design/blob/main/estimation/README.md#16-interview-check) ·
[principal: how much to sign for when growth is uncertain (question 9)](https://github.com/aman1117/system-design/blob/main/principal/README.md#20-interview-check)

---

## Trade-off curves and Pareto choices

**The question.** A storage engine is the part of a database that puts data on disk. Somebody gave five of them the same work and measured three
costs. Smaller is better. Which ones can you cross out *before* you know what the database is for? (You don't have to know how they work.)

| Engine | Writes: bytes written per byte of data | Space: bytes on disk per byte of data | Range: disk reads for 20 neighbours |
|---|---|---|---|
| A: log | 2.2 | 2.54 | 38 |
| B: LSM tree, tiered | 6.7 | 2.55 | 14 |
| C: LSM tree, leveled | 15.8 | 1.41 | 6.5 |
| D: B+tree, in place | 34.7 | 2.01 | 1.5 |
| E: B+tree, copy on write | 286 | 2.01 | 1.5 |

**Small example.** Look at the first two costs only.

- *A against B:* A writes less and needs a little less space. Nobody who cares about these two would take B. Cross it out.
- *C against D and E:* C writes less and needs less space. Cross out D and E.
- *A against C:* A writes less, C needs less space. You can't say which is better without knowing the job.

A and C are left. Now add the third cost. D reads a range with 1.5 disk reads, and C needs 6.5. So C does not beat D everywhere any more, and D is
back. B is back, too, because A needs 38 reads and B only 14. But E stays out: D is equal in two columns and better in the first.

**In symbols.** Write $a_1, a_2, a_3$ for the costs of option $a$, and $b_1, b_2, b_3$ for those of $b$.

```math
a \text{ dominates } b
\quad\Longleftrightarrow\quad
a_i \le b_i \text{ for every } i, \quad\text{and}\quad a_j < b_j \text{ for at least one } j
```

"Nowhere worse, and somewhere better." An option that nobody dominates is called **Pareto-optimal**, after the economist Vilfredo Pareto. There you
can improve one cost only by making another one worse. All these options together are the **Pareto front**, or the **trade-off curve**. This is why a
route planner shows you several trips: one arrives earlier, another one has fewer changes.

![Five storage engines by writes and space, with a grey area behind A and C](images/engines.svg)

**What to look at:** everything in the grey area is beaten by A or C in *both* costs of the picture. B and D lie in it. Only the third number, written
next to the points, saves them.

**Why it is true** that you never need a dominated option. Whatever you care about, a higher cost never makes you happier. Go from $b$ to $a$ and
change one number at a time. Every step leaves you as happy as before or happier. So $a$ is at least as good for you, and for everybody else. You can
cross out $b$ before the discussion begins.

But look at the table twice before you cross something out. *Is a column missing?* Engine E needs no repair after a crash, and its readers never wait
for the writer. *Is every number fair?* E was measured with one change at a time. If the job lets it collect 1,000 changes, it writes 34.0 bytes
instead of 286, a little less than D. Then E is back, and D is out.

**How do you choose on the curve?** There are three ways.

1. **A limit.** A language model serves many users at once. A larger batch gives more tokens per second in total, but every user waits longer for his
   next token. In the small model of the serving module it is about 0.08 ms with 4 users in the batch, 0.2 ms with 16 and 0.8 ms with 64. If the limit
   is 0.5 ms, take 16: the largest of these batches that keeps the limit.
2. **A price.** Translate everything into one unit, dollars or points, and add up: a **weighted sum**. If all weights are above 0, the winner lies on
   the front, because an option that dominates it would have a better sum. But weights are opinions. So say when the answer flips. Two databases are
   compared for payments. Without the criterion "room to grow" the first one leads by 17 points. In that criterion the second one gets 3 points more
   for every unit of weight. So it wins if the weight is above $17 / 3 = 5.67$, and today it is 3. This is the **flip point**, a break-even point
   for opinions
   ([principal](https://github.com/aman1117/system-design/blob/main/principal/README.md#6-decision-matrices-and-sensitivity-what-would-have-to-be-true)).
3. **The knee.** Look at what the next step buys. A program counts events in windows of 5 seconds, but some events from phones arrive late. How long
   should it wait for them?

| Wait | 0 s | 0.5 s | 2 s | 8 s | 16 s |
|---|---|---|---|---|---|
| events counted in time | 95.79% | 98.07% | 98.47% | 99.42% | 100% |
| bought per extra second | | 4.6 points | 0.27 points | 0.16 points | 0.07 points |

After half a second, the next second buys 17 times less. A place where the curve bends like this is called the **knee**. The rule behind it is the one
of the machines in the last lesson: stop when the next step is not worth its price.

![Completeness by waiting time, and tail latency by extra requests](images/knee.svg)

**What to look at:** on the left the table as a curve. On the right **hedging**: if a request has no answer after a while, send a second copy and take
the first answer. (A simulation. 2% of the requests meet a pause of 100 to 500 ms, as in
[reliability](https://github.com/aman1117/system-design/blob/main/reliability/README.md#11-hedged-requests-and-tail-tolerance).) A copy after 25 ms
costs 2% more requests and brings the p99 (99% of the requests are faster) from 300 to 35 ms. A copy after 12 ms costs 29% more requests, for only 12
ms less.

**A better point, or a better curve?** Turning a knob (a timeout, a batch size, the buffer of a video call) moves you *along* the curve: one cost
falls, another one rises. A better method moves the *whole curve*. To see which one you have, compare at the same value of one cost. Two methods that
detect crashed servers are both set to 3.6 false alarms per server and hour. The fixed timeout needs 1.60 s to notice a crash, the adaptive one 1.14
s. That is a better curve.

**Careful.** *"Give every criterion a weight and add up. The best total wins."* Three traps:

- *A limit is not a weight.* A low price can't make up for lost data. Cross out first what breaks a limit, then add up. (The
  [rubric](https://github.com/aman1117/system-design/blob/main/interviews/README.md#114-the-self-grading-rubric) of the interviews has both: a minimum
  for the single marks and one for the total.)
- *Two criteria for the same thing count twice.* "Room to grow" and "works in several regions" reward the same databases.
- *A good compromise may never win.* Take the costs (0, 10), (6, 6) and (10, 0) and any positive weights $v$ and $w$. The totals are $10w$, $6v + 6w$
  and $10v$. The average of the two outer totals is $5v + 5w$, and at least one of them is not above this average. So one of them is always below
  $6v + 6w$, and the middle never wins. But it is the only option with both costs below 7. If you need that, say it as a limit.

**The decision.** Wait half a second: 98% of the events are counted at once, and the others are added later. *What would change it:* a bill, which
must count every event. Then the limit is 100%, and you wait 16 seconds or correct the bill at night. For the engines: a log (A) if you mostly write,
a B+tree (D) if you mostly read ranges, and nobody has to discuss E, unless it may collect its changes.

**Your turn.** An index for similar pictures has five settings. (Recall is the share of the true nearest neighbours that it finds.)

| Setting | Recall | Time per search | Memory per picture |
|---|---|---|---|
| P | 78% | 0.011 ms | 512 bytes |
| Q | 86% | 0.048 ms | 512 bytes |
| R | 97% | 0.34 ms | 512 bytes |
| S: compare with everything | 100% | 1.44 ms | 512 bytes |
| T: compressed | 46% | 0.5 ms | 16 bytes |

(a) Which setting is dominated if only recall and time count? (b) And if memory counts, too? (c) You need a recall of at least 95%. What do you take?

<details><summary>Answer</summary>

(a) T: P, Q and R all find more in less time. (b) None. Nobody needs less memory than T. (c) R and S keep the limit, and R is four times faster. Take
R.

</details>

**Where it is used.**
[storage engines: the measured table](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#10-write-read-and-space-amplification-the-rum-conjecture-measured) ·
[stream processing: how long to wait for late events](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#9-watermarks-when-is-a-window-complete) ·
[serving: the largest batch that keeps the limit](https://github.com/aman1117/ml/blob/main/serving/README.md#4-batching-static-dynamic-continuous) ·
[rag: recall against time against memory](https://github.com/aman1117/ml/blob/main/rag/README.md#8-vector-indexes-exact-ivf-pq-hnsw) ·
[replication: false alarms against speed](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning)

---

## Explore or exploit

**The question.** Your app can show one of two videos. 40 people have seen video A, and 30 of them watched it to the end: 75%. Video B is new. 5
people have seen it, and 3 watched it to the end: 60%. Which video does the next person get?

**Small example.** First a case in which *we* know the truth: 60% of all people would finish the first video, 40% the second. You don't know that. You
show each video to one person, and then you stay with the better one for ever.

| First video | Second video | Probability | You stay with |
|---|---|---|---|
| finished | not finished | $0.6 \cdot 0.6 = 0.36$ | the first, right |
| not finished | finished | $0.4 \cdot 0.4 = 0.16$ | the second, **wrong** |
| both finished or both not | | $0.24 + 0.24 = 0.48$ | a coin decides, wrong in half of the cases |

Together $0.16 + 0.24 = 0.40$. In 40% of all cases you stay with the worse video, and you will never notice, because you never show the other one
again. Every 1,000 viewers then finish 200 videos fewer.

So test longer. But a long test is not free either, because half of its viewers get the worse video:

![Finished views lost for eight lengths of the test](images/test_length.svg)

**What to look at:** too little and too much again, as with the machines. For 1,000 viewers, 50 per video is about right. But this number depends on
the difference between the videos (0.2), and that is exactly what you don't know before the test. To see a difference of 0.02 you need about 100 times
as many viewers ([Errors, power and sample size](../inference/README.md#errors-power-and-sample-size)). So good rules decide again after every single
view.

**In symbols.** Each option $k$ has a true rate $\mu_k$ ("mew k") that you don't know. The best one is $\mu^\ast$. The gap is
$\Delta_k = \mu^\ast - \mu_k$ ("delta k"), and $n_k$ says how often you have shown the option. The rate that you have *seen* so far is written with a
hat: $\hat{\mu}_k$ ("mew hat k"). Then

```math
\text{regret} = \sum_k \Delta_k \, n_k
\qquad\qquad
\text{score}_k = \underbrace{\hat{\mu}_k}_{\text{what you saw}} + \underbrace{\sqrt{\frac{2 \ln t}{n_k}}}_{\text{what you don't know}}
```

"The **regret** is the gap times the number of views, added up over all options": what you lose against somebody who knew the best one from the start.
50 views of the worse video cost $0.2 \cdot 50 = 10$. The score on the right belongs to one of these four rules:

| Rule | The next view goes to | Problem |
|---|---|---|
| **greedy** | the best rate so far | can stay with the wrong option for ever |
| **ε-greedy** ("epsilon") | a random option in a share $\varepsilon$ of the views, otherwise the best so far | never stops paying for random views |
| **UCB** (upper confidence bound) | the highest score: observed rate plus a bonus for few views | too careful if all rates are small |
| **Thompson sampling** | a draw: one believable rate for each option, the highest wins | needs a probability model |

Here $t$ is the number of all views so far. (UCB shows every option once before it starts, so $n_k$ is never 0.) In our question $t = 45$. Video A
gets $0.75 + 0.44 = 1.19$ and video B $0.60 + 1.23 = 1.83$. **UCB shows B.** (A score may be larger than 1. It is only used to compare.)

![How believable each rate is, for both videos](images/beliefs.svg)

**What to look at:** how believable is each rate, after what you have seen
([Updating beliefs with data](../inference/README.md#updating-beliefs-with-data))? (Before the first view, all rates from 0 to 1 were equally
believable.) Thompson sampling draws one rate from each curve and shows the video with the higher one. B wins 20% of the draws. So B gets every fifth
view, exactly as often as it is plausible that B is better.

Greedy asks "which one looks best?". The two good rules ask "which one *could* be the best?".

**Why it is true** that the UCB rule wastes only few views. The bonus is chosen so that the true rate almost always lies within "observed rate ±
bonus". Suppose that it does, and suppose that the rule shows the worse video, although it is worse by $\Delta$.

1. Then the worse video had the higher score. The score of the better one is at least $\mu^\ast$, because the truth is not above observed plus bonus.
2. The score of the worse one is its observed rate plus its bonus. The observed rate is at most the true rate plus the bonus. So the score is at most
   $(\mu^\ast - \Delta) + 2 \cdot \text{bonus}$.
3. Together: $\mu^\ast - \Delta + 2 \cdot \text{bonus} \ge \mu^\ast$, so its bonus is at least $\Delta / 2$.
4. But the bonus shrinks with every view of this video. $\sqrt{2 \ln t / n} \ge \Delta / 2$ is only possible while $n \le 8 \ln t / \Delta^2$.

So after $t$ views the worse video was shown at most about $8 \ln t / \Delta^2$ times. For $\Delta = 0.2$ that is 1,842 times in 10,000 views and
2,763 times in a million. **A hundred times as many viewers, but the limit for the wasted views grows only 1.5 times.** That is what a
[logarithm](../exponents_logs/README.md#logarithms) does.

What does "almost always" mean? By [Hoeffding's inequality](../averages_tails/README.md#exponentially-small-tails) the observed rate of $n$ views is
off by $b$ in one direction with a probability of at most $e^{-2nb^2}$. For our bonus this is $e^{-4 \ln t} = 1/t^4$. We leave out how these rare
exceptions are added up. The result: on average at most 4.3 more views of the worse video, for any $t$ (Auer, Cesa-Bianchi and Fischer, 2002).

![Finished views lost so far, for five rules](images/regret.svg)

**What to look at:** the straight lines never stop losing. The red one is an average over two kinds of runs: 71% of them lose almost nothing, and 29%
stay with the wrong video and lose 2,000 views. UCB and Thompson sampling become almost flat. Try other rates with
`./run decisions/bandit --rates 0.05 0.04`.

**When the situation matters.** A video player chooses the picture quality again and again. The best choice depends on the state $s$ (the network, the
buffer), and it changes the next state. A rule for this is called a **policy**, written $\pi(a \mid s)$: "the probability of action $a$ in state $s$".
Learning it by trying is **reinforcement learning**. Our two videos are the simplest case, with only one state. It is called a **multi-armed bandit**,
after the slot machines ("one-armed bandits") in a casino.

**Careful.** *"A bandit is a faster A/B test."* It answers another question. A test asks "is B better, and how sure are we?". A bandit asks "how do we
lose the least while we learn?". It gives the options very different numbers of views, and an option that starts with bad luck is hardly shown again,
so its average stays too low. If you want to use the data later, store for every view how likely it was. This probability is called the
**propensity**.

**The decision.** A headline lives for six hours and gets 10,000 readers. Use Thompson sampling. If the true click rates are 5% and 4%, it loses 17 of
about 500 clicks on average, and showing both equally often loses 50. (UCB loses 42, because its bonus is made for rates that can lie anywhere between
0 and 1.) *What would change it:* a choice that stays for years, like a new checkout page. Then run a test with two equal halves first, because
certainty is worth more than 33 clicks. Results that come days later: the rule learns too late. Rates that change with time: old views must count less
and less.

**Your turn.** (a) The rule "10% at random" plays with two videos of 60% and 40%. How many finished views does it lose per 1,000 viewers in the long
run? (b) After 100 views, A has 42 finished of 70 and B has 12 of 30. Which one does UCB show next? ($\ln 100 = 4.6$)

<details><summary>Answer</summary>

(a) 100 views are random, and half of these show the worse video: $50 \cdot 0.2 = 10$ finished views, again and again, for ever. (b) A:
$0.60 + \sqrt{9.2 / 70} = 0.60 + 0.36 = 0.96$. B: $0.40 + \sqrt{9.2 / 30} = 0.40 + 0.55 = 0.95$. It shows A, but only just. If the next person doesn't
finish A, it is B's turn.

</details>

**Where it is used.**
[recommendations: how new items get a chance](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#64-impression-logging-labels-feedback-loops-and-exploration) ·
[experimentation platform: headlines with Thompson sampling (variant 2)](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#variants-to-practice) ·
[ad serving: a small boost for new ads](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#62-pctr-and-pcvr-in-the-request-path-features-latency-calibration) ·
[fraud detection: let a few suspicious payments through, to learn](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#63-feedback-loops-blocked-transactions-never-get-labels) ·
[video streaming: a learned policy for the picture quality](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#62-adaptive-bitrate-segments-and-the-players-algorithm)

---

## Games and auctions

**The question.** There is one place for an ad, and several companies want it. A click is worth 2 dollars to you. Everybody bids secretly. The highest
bid wins, but the winner pays only the *second-highest* bid. What do you bid: less than 2 to save money, exactly 2, or more to win more often?

**Small example.** You don't know the bids of the others. So try all cases. Only the highest of them matters:

| Highest bid of the others | You bid 1 | You bid 2 | You bid 3 |
|---|---|---|---|
| 0.50 | you win and pay 0.50: **+1.50** | the same: **+1.50** | the same: **+1.50** |
| 1.50 | you lose: 0 | you pay 1.50: **+0.50** | the same: **+0.50** |
| 2.50 | 0 | 0 | you pay 2.50: **−0.50** |

Compare the columns. In no row is the middle one worse than the others, and in some rows it is better. Bid what the click is worth, whatever the
others do.

**In symbols.** When your result also depends on what others choose, mathematicians call the situation a **game**. Let $v$ be your value, $b$ your bid
and $c$ the highest bid of the others:

```math
\text{gain}(b) = \begin{cases} v - c & \text{if } b > c \\ 0 & \text{if } b < c \end{cases}
\qquad\qquad
\text{gain}(v) = \max(v - c, \, 0) \;\ge\; \text{gain}(b) \text{ for every } b
```

"If you win, you gain your value minus the price. With an honest bid you win exactly when that is good for you." (At $b = c$ chance decides, and you
get one of these two results.) A choice that is at least as good as every other one, whatever the others do, is called a **dominant strategy**. A rule
that makes honesty dominant is called **strategy-proof**, or truthful.

![Gain for each highest rival bid, and average gain for each own bid](images/second_price.svg)

**What to look at:** on the left the green line is the honest bid. A lower bid misses the orange gains, a higher bid adds the red losses. The right
side is about the next rule, below.

**Why it is true.** Your bid decides *whether* you win. It does not decide *what* you pay: $b$ does not appear in $v - c$. So there are two cases.

1. $c < v$. Winning brings $v - c > 0$, losing brings 0. The best possible result is to win. The bid $v$ does that. A higher one would bring the same.
2. $c > v$. Winning brings $v - c < 0$. The best possible result is to lose. The bid $v$ does that.

(If $c = v$, both results bring 0.) So the bid $v$ gets the best possible result in every case, and no other bid can do better.

**Pay your own bid: the first-price auction.** Now an honest bid brings nothing, even if you win. You must bid less, and how much less depends on the
others. Suppose there is one rival. His value lies somewhere between 0 and 4 dollars, every value equally likely, and he bids half of it. So his bid
lies somewhere between 0 and 2, and you never need more than 2. A bid $b$ beats his with probability $b / 2$ and then brings $v - b$. On average:

$$\frac{b}{2} \cdot (v - b)$$

This is a parabola. It is 0 at $b = 0$ and at $b = v$, so its top is in the middle, at $b = v / 2$. Your best answer to "half" is "half", and the same
is true for him if your value is just as random for him. When nobody can gain by changing his own choice alone, we have a **Nash equilibrium**. It is
weaker than a dominant strategy, because it needs the right guess about the others.

With $n$ bidders who all bid the same share of their value, you must beat $n - 1$ others, and the chance for that is proportional to $b^{n-1}$. The
product $b^{n-1} \cdot (v - b)$ is largest where its slope is 0 ([Finding a minimum](../optimization/README.md#finding-a-minimum)):
$(n - 1)(v - b) = b$, so $b = \frac{n - 1}{n} v$. The more rivals you have, the closer you go to your value: half of it against one rival, three
quarters against three. Try it: `./run decisions/auction --rivals 3`.

Is the first price better for the seller, because winners pay their own bid? Of two random values between 0 and 4 the larger one is $8/3$ on average
and the smaller one $4/3$ ([The fastest, the slowest, the k-th](../distributions/README.md#the-fastest-the-slowest-the-k-th)). With the first price
the seller gets half of the larger value, with the second price the smaller value: 1.33 dollars in both cases. People react to a rule, so never
compare two rules at the same bids.

**Several places for ads.** Three ads, two places. The first place gets all of an ad's clicks, the second only the share $\alpha_2 = 0.5$ ("alpha
two", the position factor).

| Ad | Bid per click | Chance of a click | Score = bid × chance |
|---|---|---|---|
| A | 2.00 dollars | 5% | 0.100 |
| B | 3.00 dollars | 3% | 0.090 |
| C | 1.00 dollar | 4% | 0.040 |

A gets the first place and B the second. There are two ways to continue "second price":

- **GSP** (generalised second price): pay the smallest bid that keeps your place. A needs a score of 0.090, so it pays $0.090 / 0.05 = 1.80$ dollars
  per click. B pays $0.040 / 0.03 = 1.33$.
- **VCG** (named after Vickrey, Clarke and Groves): pay what the others lose because you are there. Without A, B would be first and C second. That is
  worth $0.090 + 0.5 \cdot 0.040 = 0.110$ dollars per page. With A, they get only $0.5 \cdot 0.090 = 0.045$. So A pays 0.065 per page, and
  $0.065 / 0.05 = 1.30$ dollars per click. Because of B, C loses the second place, worth $0.5 \cdot 0.040 = 0.020$ dollars per page. B gets
  $0.5 \cdot 0.03 = 0.015$ clicks per page there, so it pays $0.020 / 0.015 = 1.33$ again.

With one place both are the simple second-price auction. With several places honesty stays dominant in VCG, but not in GSP. The reason for VCG: your
gain is the value of the page for all ads together, minus what the others would get without you. Your bid can't change the second number. And if you
bid honestly, the auction makes the first number as large as possible.

**Careful.** *"GSP is a second-price auction, so I bid my true value."* Let 2 dollars be A's true value. The first place brings
$0.05 \cdot (2.00 - 1.80) = 0.010$ dollars per page. If A bids less and takes the second place, a click costs only $0.040 / 0.05 = 0.80$ dollars, and
the place brings $0.05 \cdot 0.5 \cdot (2.00 - 0.80) = 0.030$. Three times as much, for a lie.

**Only one bidder?** Then the second price is 0. So the seller sets a lowest price $r$, the **reserve price**. If every value between 0 and 1 dollar
is equally likely for the bidder, he accepts with probability $1 - r$, and the seller earns $r (1 - r)$ on average. That is the same parabola: best at
$r = 1/2$. With two such bidders the best reserve is still 1/2 (Myerson, 1981), and it raises the income from 0.33 to 0.42 dollars.

**Three more rules from the interviews.**

| Rule | What it does | With numbers |
|---|---|---|
| **clearing price**, when a stock exchange opens | one price for everybody: the one at which most shares change hands | buyers want 300 shares up to 101, 200 up to 100, 400 up to 99; sellers offer 200 from 98, 250 from 99, 300 from 100. Possible trades: 200 at 98, 450 at 99, **500 at 100**, 300 at 101. The price is 100. |
| **fair sharing** of CPUs and memory (DRF) | the next task goes to the user with the smallest share of the resource that he uses most | A user really needs 3 of the 9 CPUs for each task, and he gets 2 tasks. If he claims 4 CPUs, he reaches his fair share sooner and gets only 1.5. Lying does not pay. |
| **Shapley values**, to explain a score | add the reasons in every possible order, and take the average of what each one adds | A payment has 10% risk. Because of a new device it would be 30%, because of a high amount 20%, with both it is 70%. The device adds 20 or 50, so 35 on average. The amount adds 40 or 10, so 25. Together exactly the 60 points. |

**The decision.** One place, second price: bid 2.00 dollars. You don't have to know anything about the others. *What would change it:* the first
price. Then bid 1.00 against one such rival and 1.50 against three. Several places with GSP: bid less than your value. A budget that is empty at noon:
multiply all your bids by the same factor below 1, so that you buy the cheapest clicks of the whole day.

**Your turn.** (a) Second price. The thing is worth 5 dollars to you, and the others bid 3 and 4. What do you bid, and what do you gain? And if they
bid 3 and 6? (b) First price, one rival, and all values between 0 and 10 are equally likely. Yours is 6. What do you bid, how often do you win, and
what do you gain on average?

<details><summary>Answer</summary>

(a) Bid 5. You win, pay 4 and gain 1. Against 6 you lose and gain 0. With a bid of 7 you would win and pay 6 for something that is worth 5. (b) Bid
half, 3 dollars. The rival bids half, too, so you win if his value is below 6, that is in 60% of the cases. The average gain is
$0.6 \cdot (6 - 3) = 1.80$ dollars.

</details>

**Where it is used.**
[ad serving: GSP, VCG, first price and reserve prices](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#63-the-auction-gsp-vs-vcg-vs-first-price-reserves-and-quality) ·
[stock exchange: one price at the opening (question 9)](https://github.com/aman1117/system-design/blob/main/interviews/23-stock-exchange.md#14-follow-up-questions) ·
[cluster scheduler: fair sharing that can't be cheated](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#63-quotas-and-fairness-admission-then-drf) ·
[fraud detection: reasons for a score](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#64-the-decision-rules-model-review-thresholds-and-explanations)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "40% fraud means that it is probably honest. Let it through." | A missed fraud costs three times as much as a wrong block. | Compare the expected losses. 50% is right only if both mistakes cost the same. |
| "The same expected loss is the same risk." | 7 lost blocks every time, or 30,030 once in 4,158 times. | Ask what one event costs, and whether you survive it. |
| "The server for 4 cents is cheaper than the one for 10." | You pay for every hour, used or not. | Find the break-even point, then look on which side you are. |
| "We have invested so much, we must finish." | This money is gone in both cases. | Compare only what is still ahead. |
| "Plan for the average." | Too few and too many rarely cost the same. | Take the percentile that the critical ratio tells you. |
| "Add up weighted points, the best total wins." | Limits can't be balanced, and a good compromise may never win. | First cross out what breaks a limit or is dominated. |
| "The best one so far is the best one." | After two or three results, luck decides. | Give uncertain options a chance: a bonus, or a random draw. |
| "I only pay the second price, so I can bid more." | You then win things that cost more than they are worth. | Bid exactly your value. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* An alert may wake somebody at night. A false alarm costs 50 dollars, a missed outage 950 dollars. Wake the person if
the chance of a real outage is above $50 / (50 + 950) =$ … .

<details><summary>Answer</summary>

0.05, so 5%. Most of these calls will be false alarms, and that is all right.

</details>

**2.** *(Finish the last two steps.)* You need extra GPUs next month: at least one with a chance of 90%, at least two with 60%, at least three with
35%, four with 10%. A GPU too many costs 3, one too few costs 7. One more is worth it if it is needed with a chance above $3 / (3 + 7) =$ … . So you
order … GPUs.

<details><summary>Answer</summary>

0.3. The third one is needed with 35%, the fourth only with 10%. Order three.

</details>

**3.** A network switch has a fault. Your logs say that 9 of 10 such faults are gone within 10 minutes. Moving to the spare system means one hour of
slow service, in any case. Do you move now, or do you wait 10 minutes first? How large must the chance of a long fault be to move at once?

<details><summary>Answer</summary>

Moving now costs 60 slow minutes. Waiting costs 10 minutes, and in 1 of 10 cases 60 more: $10 + 0.1 \cdot 60 = 16$ minutes. Wait. Moving at once is
better only if $10 + 60 q > 60$, so if $q > 5/6$. In 2020 an automatic system at Cloudflare moved at once because of a fault that was over after six
minutes. The move led to more than six hours of slow service
([postmortems](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#11-cloudflare-a-half-failed-switch-etcd-and-an-eager-failover-2020-11-02)).

</details>

**4.** *(Needs [Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts).)* 0.1% of all posts break the rules. A classifier finds 95%
of them, and it also flags 1% of the good posts. Removing a good post costs 1, leaving a bad one costs 5. Should a program remove every flagged post?
What if it flags only 0.1% of the good posts?

<details><summary>Answer</summary>

The threshold is $1 / (1 + 5) = 0.17$. Of 100,000 posts, 95 bad ones and 999 good ones are flagged. So a flagged post is bad with probability
$95 / 1094 = 0.087$. That is below the threshold: let a person look at it. With 0.1% it is $95 / (95 + 99.9) = 0.49$: remove it.

</details>

**5.** Last year you needed at least 40 servers in 95% of the hours, at least 60 in 70%, at least 80 in 45%, at least 100 in 25%, and at least 150 in
2%. How many do you put under a three-year contract (40% of the price per hour)? And if only one-year contracts are possible (62% of the price)?

<details><summary>Answer</summary>

Ask for each server: is it needed more often than the break-even share? Number 80 is needed 45% of the time, more than 40%, and number 100 only 25%.
So sign for at least 80 and fewer than 100. With 62%, number 60 is worth it (70%) and number 80 is not (45%): at least 60 and fewer than 80. Rent the
rest by the hour. This is the newsvendor rule, too: sign up to the 60th percentile of the load, or up to the 38th.

</details>

**6.** A model says that ad X is clicked with a chance of 2%. X bids 4 dollars. Ad Y bids 1.50 dollars and has 4%. There is one place, and the winner
pays the second price per click. Who wins, and what does he pay? What does he pay if the model overestimates X's chance and says 2.5%?

<details><summary>Answer</summary>

The scores are $4 \cdot 0.02 = 0.08$ and $1.5 \cdot 0.04 = 0.06$. X wins and pays $0.06 / 0.02 = 3$ dollars per click. With 2.5% it pays
$0.06 / 0.025 = 2.40$. The place earns 20% less, only because a probability was wrong. That is why ad systems watch their calibration like a price.

</details>

**7.** After 300 views UCB has seen: headline A 20 clicks in 100 views, B 26 in 100, C 22 in 100. Which one is next? Then B gets 100 more views with
24 clicks. Which one is next now? ($\ln 300 = 5.70$, $\ln 400 = 5.99$)

<details><summary>Answer</summary>

All three have the same number of views, so the same bonus. The best rate wins: B. Afterwards B has $50 / 200 = 0.25$ and the bonus
$\sqrt{2 \cdot 5.99 / 200} = 0.24$: together 0.49. The other bonus is $\sqrt{2 \cdot 5.99 / 100} = 0.35$: A has 0.55, C has 0.57. C is next, although
B still looks better.

</details>

**8.** *(Needs [At least one](../probability/README.md#at-least-one).)* A bet: with probability 40% you get three times your stake, otherwise it is
gone. You put in everything you have, ten times in a row. What do you have on average at the end? How likely is it that you have anything?

<details><summary>Answer</summary>

One bet multiplies your money by $0.4 \cdot 3 = 1.2$ on average, so ten bets by $1.2^{10} = 6.2$. That sounds wonderful. But you must win ten times:
$0.4^{10} = 0.0001$. In 9,999 of 10,000 cases you have nothing. The average comes from one incredibly rich case. For a bet that you can't repeat again
and again, the average is a bad guide. Put in only a small part each time.

</details>

**9.** Four settings for the second copy of a slow request:

| Second copy | never | after 25 ms | after 17.5 ms | after 12 ms |
|---|---|---|---|---|
| extra requests | 0% | 2% | 5% | 29% |
| p99 | 300 ms | 35 ms | 28 ms | 23 ms |

Is any of them dominated? Your servers can carry 10% more requests. Which one do you take? What would you say to somebody who wants the last one?

<details><summary>Answer</summary>

None is dominated: every step to the right costs more requests and saves time. Within the limit of 10%, "after 17.5 ms" has the best p99. If extra
requests cost money, "after 25 ms" is the knee: the next step buys 7 ms for 3% more requests. The last setting pays 24% more requests for 5 ms, and it
adds this load exactly when the servers are slow already.

</details>

**10.** *(Needs [The normal distribution](../distributions/README.md#the-normal-distribution).)* The load of tomorrow's peak hour is a bell curve:
1,000 servers on average, with a standard deviation of 100. A missing server costs 19 times as much as an idle one. How many do you prepare? (95% of a
bell curve lies below 1.645 standard deviations above its middle.)

<details><summary>Answer</summary>

The critical ratio is $19 / 20 = 0.95$, so $1000 + 1.645 \cdot 100 = 1{,}165$ servers. The headroom is 16.5%. With a better forecast, a standard
deviation of 50, only 1,083 are needed. A good forecast is worth money.

</details>

**11.** *(Explain it.)* A manager says: "We only block payments that are more likely fraud than not. Everything else would be unfair to our
customers." Answer in three sentences.

<details><summary>One possible answer</summary>

This rule treats both mistakes as equally expensive, but a missed fraud costs us 57 dollars and a wrong block 18. With these numbers the cheapest
border is 24%, not 50%. If a blocked customer is worth more to us than the 18 dollars of this sale, for example because he never comes back, then let
us put that into the number instead of the rule: at 57 dollars the border would indeed be 50%.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Your fraud model returns a probability. Where do you set the threshold?</summary>

Not at 0.5. I compare the expected losses: letting it through costs $p$ times the goods and the fee, blocking costs $1 - p$ times the lost profit. So
the border is the cost of a wrong block, divided by both costs: 24% for shoes with 30% profit, 72% for digital goods with 90%. It moves with the price
and the profit, and it needs calibrated probabilities. A cheap third step, a check by the bank, is often better than both.

</details>

<details><summary>2. When does a three-year contract for a server pay off?</summary>

If the server is used for more than the share "contract price divided by the price per hour" of the three years, for example 40%. I look at each
server of the fleet separately: the first ones are always busy, the last ones only at the peak. I sign for those above the break-even share, and only
for load that I am sure of, because I can add a contract next month but not give one back.

</details>

<details><summary>3. Build or buy? Which number do you look at first?</summary>

The people who must keep it running, because that cost never ends. In the example building costs 210,000 dollars more after a year and then saves
5,750 a month, so it pays off in month 49. With half a person more it never does. I say how far the numbers can move before the answer changes, and I
ignore what has already been spent.

</details>

<details><summary>4. How much spare capacity do you keep?</summary>

I compare the cost of one machine too few with the cost of one too many, for the time until I can decide again. The critical ratio $c_u / (c_u + c_o)$
tells me which percentile of the demand to cover. If a missing machine costs 7 times as much as an idle one, it is the 87.5th percentile, not the
average. If the percentile is very high, I look for a way to make "too few" cheaper, like machines that start faster.

</details>

<details><summary>5. Two designs are each better at something. How do you decide?</summary>

First I cross out designs that are dominated, worse or equal in everything. Then I apply the hard limits, like durability or a latency goal. For the
rest I say what one unit of each cost is worth to us, or I look for the knee, where the next step buys much less. At the end I name the flip point:
"A, unless we expect five times the writes".

</details>

<details><summary>6. Why should a recommender sometimes show items that it does not believe in?</summary>

Because it only learns about what it shows. An item with bad luck at the start never gets a second chance, and the model never finds out that it was
wrong. A small, controlled share of exploration fixes this: Thompson sampling or a bonus for few views, with the probability of every view in the log.
If 5% of the views explore and are 30% worse, that costs 1.5% of the engagement.

</details>

<details><summary>7. A/B test or bandit?</summary>

A bandit if the choice is short-lived, results come at once, and I only want to lose as little as possible: headlines, thumbnails. A test with equal
halves if the decision stays, if I need to know how sure we are, or if several metrics matter. A bandit loses less while it runs, but its data are
uneven and need the stored propensities.

</details>

<details><summary>8. Why is honesty the best plan in a second-price auction, and not in a first-price auction?</summary>

With the second price my bid decides whether I win, not what I pay. If I bid my value, I win exactly when the price is below it. A lower bid misses
good deals, a higher one buys bad ones, whatever the others do. With the first price an honest winner gains nothing, so everybody bids less than the
value, and the best bid depends on the others.

</details>

<details><summary>9. You have made a decision. How do you present it?</summary>

In one sentence with four parts: what we choose and what it gives us, what it costs, why we accept that, and what would change our mind. For example:
"We buy the service for 45,000 dollars a month. Our own version would pay off only after four years, and never if it needs half a person more. We
decide again if the price rises by a third."
([principal: the trade-off sentence](https://github.com/aman1117/system-design/blob/main/principal/README.md#5-deciding-under-uncertainty-doors-reversibility-and-the-trade-off-sentence))

</details>

## Resources

- [Easley and Kleinberg: Networks, Crowds, and Markets, chapter 9](https://www.cs.cornell.edu/home/kleinber/networks-book/networks-book-ch09.pdf):
  auctions with very little mathematics, from second price to the winner's curse (free draft of the book).
- [Lilian Weng: The Multi-Armed Bandit Problem and Its Solutions](https://lilianweng.github.io/posts/2018-01-23-multi-armed-bandit/): ε-greedy, UCB
  and Thompson sampling on one page, with code.
- [Russo and others: A Tutorial on Thompson Sampling](https://arxiv.org/abs/1707.02038): many worked examples, and when it does *not* work.
- [Gallego: The Newsvendor Problem](http://www.columbia.edu/~gmg2/4000/pdf/lect_07.pdf): lecture notes with the same rule for bell curves, Poisson
  counts and more (Columbia University).
- This is the last module of the book. Keep your [daily practice](../review/README.md) going, and use the numbers in the
  [interviews](https://github.com/aman1117/system-design/blob/main/interviews/README.md).
