# Counting

How many time series does one more label create? How many connections do 200 servers need? Can two majorities miss each other? Counting answers such
questions without writing down the whole list.

The formulas in this module are short. The difficult part is to choose the right one, because most mistakes in counting are correct calculations with
the wrong tool. So the [practice](#mixed-practice) starts with a short [decision path](#which-tool-a-decision-path): three questions that lead you to
the tool.

**After this module** you can count combinations, orders, groups and links, prove that two majorities always share a node, and say which tool a new
problem needs.

**Before you start:** you need powers like $2^{10}$ ([Exponents](../exponents_logs/README.md#exponents)), the signs $\lfloor x \rfloor$ and
$\lceil x \rceil$ for rounding down and up ([Floor, ceiling and rounding](../functions/README.md#floor-ceiling-and-rounding)), and the idea of a set
([Sets and intervals](../notation/README.md#sets-and-intervals)). Quick test: if $2^3 \cdot 5 = 40$ and $\lfloor 7/2 \rfloor = 3$ make sense to you,
you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Multiply choices, add cases](#multiply-choices-add-cases) | How many time series does one more label create? |
| [Orders: permutations and factorials](#orders-permutations-and-factorials) | In how many orders can two requests mix, and how many of them lose data? |
| [Choices: combinations](#choices-combinations) | How likely is it that two customers get the same 5 of 100 workers? |
| [Counting links and pairs](#counting-links-and-pairs) | What happens to the connections when the number of servers doubles? |
| ★ [The pigeonhole principle](#the-pigeonhole-principle) | Why can two majorities never miss each other? |
| [Inclusion and exclusion](#inclusion-and-exclusion) | How can 86 and 37 make 101? |
| [Fenceposts and windows](#fenceposts-and-windows) | Are there 28,231 or 28,232 ports? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `counting_visual.cpp` | **Step by step in your terminal:** seven small lists, and the formula that is the length of each. You can guess before each answer. |
| `interleavings.cpp` | Lists every order in which the steps of a few requests can mix, and marks the ones that lose an update. Change the number of requests. |
| `quorums.cpp` | Tries every pair of groups of nodes and looks for two that miss each other. Change the number of nodes and the size of the groups. |
| `ways.hpp` | The lists behind the formulas: all picks, all mixed orders, all groups. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module counting`). |
| `counting_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first four lessons build on each other. The last three can be read in any order. Run `./run counting/counting_visual` after
the third lesson, and again at the end. Do the [mixed practice](#mixed-practice) on another day.

---

## Multiply choices, add cases

**The question.** A program measures its response times and stores them as time series (lists of numbers over time). It needs 14 series for every
combination of its labels: 50 services, 20 instances, 30 endpoints and 8 status codes. Now somebody adds one more label, the region, with 6 values.
How many series does this add: 6, or more? Guess first.

**Small example.** Take only 2 services, A and B, and 3 status codes. Write down every combination:

| | 200 | 404 | 500 |
|---|---|---|---|
| **A** | A/200 | A/404 | A/500 |
| **B** | B/200 | B/404 | B/500 |

2 rows with 3 cells: $2 \cdot 3 = 6$ combinations. Now add a label with 2 regions, eu and us. Each of the 6 combinations exists twice now, once per
region: $6 \cdot 2 = 12$. The new label did not *add* its 2 values. It *multiplied* everything that was there before.

A second metric measures the free space of 4 disks, so it has 4 series. A series belongs to the first metric or to the second one, never to both. Here
we add: $12 + 4 = 16$ series.

![A tree with 12 ends and a second tree with 4 ends](images/choices_tree.svg)

**What to look at:** every new choice splits all branches again, so the number of ends is multiplied. The second metric is a tree of its own. Its ends
are added.

**In symbols.** You make $k$ choices one after the other, with $n_1, n_2, \dots, n_k$ options. The number of combinations is

```math
n_1 \cdot n_2 \cdots n_k = \prod_{i=1}^{k} n_i
```

(The sign $\prod$ means "multiply them all", see [Sums and products](../notation/README.md#sums-and-products).) This is the **rule of product**: "this
choice *and* that choice: multiply". In the example $n_1 = 2$, $n_2 = 3$ and $n_3 = 2$. The **rule of sum** is for separate cases: "this case *or*
that case: add".

If every choice has the same number of options $n$, the product is the power $n^k$. A string of 8 bits is 8 choices with 2 options each, so there are
$2^8 = 256$ of them. They can write the numbers from 0 to 255. In general, $k$ bits can write the numbers from 0 to $2^k - 1$.

Back to the question. Before, there were $14 \cdot 50 \cdot 20 \cdot 30 \cdot 8 = 3{,}360{,}000$ series. Now there are 6 times as many: 20,160,000.
One label added almost 17 million series. (This is an upper limit: a combination that never occurs creates no series.)

**Why it is true.** Adding is right if every thing belongs to exactly one case. Then you count every thing exactly once. The rule of product follows
from that:

1. Sort the combinations by the first choice. You get $n_1$ cases that don't overlap.
2. Every case has $n_2$ members, one for each second choice. Add them up: $n_2 + n_2 + \dots + n_2$ with $n_1$ terms. That is $n_1 \cdot n_2$.
3. Now see the first two choices as *one* choice with $n_1 \cdot n_2$ options, and repeat steps 1 and 2 with the third choice:
   $n_1 \cdot n_2 \cdot n_3$. Go on until the last choice.

Look at step 2 again. It only needs that the *number* of second options is the same in every case. The options themselves may be different. The next
lesson uses this.

**Both rules together.** A small neural network has 256 inputs, 128 hidden neurons and 6 outputs. How many numbers does it learn? Each number belongs
to the first layer *or* to the second. Inside a layer it is a weight *or* a bias. A weight belongs to one input *and* one neuron. Every "or" becomes a
plus and every "and" a product:

$$(256 \cdot 128 + 128) + (128 \cdot 6 + 6) = 32{,}896 + 774 = 33{,}670$$

**Factors multiply, too.** The pages of a file are not full, so it needs 1.44 times the space. Every record has unused room: 1.37 times. Some pages hold
no records: 1.02 times. Each factor works on the result of the one before, so the file is $1.44 \cdot 1.37 \cdot 1.02 = 2.01$ times as large as its
data ([storage engines](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#10-write-read-and-space-amplification-the-rum-conjecture-measured)).

**Careful.** *"A signature has 64 characters with 16 options each, so a thief has to try all combinations."* Only if all characters must be right at
once. Some programs compare two signatures from left to right and stop at the first difference. Then a guess with a right first character takes a tiny
bit longer. So the thief can find the first character alone in 16 tries, then the second one in 16 tries, and so on. The choices have become separate
cases: $64 \cdot 16 = 1{,}024$ tries. The product, $16^{64}$, is a number with 78 digits.

**Your turn.** One GraphQL request asks for 100 users, for 100 posts of each user, for 100 comments on each post, and for the author of each comment.
How many objects does it ask for?

<details><summary>Answer</summary>

An object is a user, a post, a comment or an author: four cases. There are 100 users, $100 \cdot 100$ posts, $100 \cdot 100 \cdot 100$ comments, and
one author for each comment. Together $100 + 10{,}000 + 1{,}000{,}000 + 1{,}000{,}000 = 2{,}010{,}100$ objects, for one request.

</details>

**Where it is used.**
[observability: one label multiplies the number of series](https://github.com/aman1117/system-design/blob/main/observability/README.md#6-cardinality-the-bill-nobody-sees-coming) ·
[cnn: parameters of dense and convolution layers](https://github.com/aman1117/ml/blob/main/cnn/README.md#11-parameter-count-and-flops) ·
[api design: 64 · 16 guesses instead of 16 to the power of 64](https://github.com/aman1117/system-design/blob/main/api_design/README.md#7-webhooks-done-right) ·
[tokenizer: how many characters fit into the free bits of UTF-8](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#2-unicode-and-utf-8-text-is-bytes) ·
[databases: a join of 2,000 and 500 rows, with 2,000 · 500 or with 2,000 + 500 steps](https://github.com/aman1117/system-design/blob/main/databases/README.md#3-query-execution-plans-statistics-and-joins)

---

## Orders: permutations and factorials

**The question.** Two requests, A and B, want to add 1 to the same counter at the same moment. Each one needs two steps: it *reads* the number, then
it *writes* the number plus 1. The steps of A and B can mix. How many orders of the four steps are possible? And in how many of them does one update
disappear? Guess: is a lost update the exception or the rule?

**Small example.** First three things without any rule: A, B and C. For the first place you have 3 options. For the second place 2 are left, whatever
you took first. For the last place 1 is left. So there are $3 \cdot 2 \cdot 1 = 6$ orders: ABC, ACB, BAC, BCA, CAB, CBA.

Now the four steps "A reads", "A writes", "B reads", "B writes". Without any rule there are $4 \cdot 3 \cdot 2 \cdot 1 = 24$ orders. But a request
always reads before it writes. Take one possible order. Swap the two steps of A, or the two steps of B, or both. Together that makes a group of 4
orders, and only the one you started with is possible. So the 24 orders fall into $24 / 4 = 6$ groups with one possible order each.

![The six possible orders, and the counter at the end of each](images/interleavings.svg)

**What to look at:** only in the first two rows does the second request read *after* the first one has written. In the other four rows both requests
read 0 and both write 1. A lost update is not the exception: 4 of 6 orders are wrong.

**In symbols.** An order of $n$ different things is called a **permutation**. The number of permutations is

```math
n! = n \cdot (n - 1) \cdots 2 \cdot 1
```

Read it as "n factorial". For $n = 3$ it is 6, for $n = 4$ it is 24. And $0! = 1$, because there is one way to order nothing. Two variants:

- **Only the first $k$ places.** Stop after $k$ factors: $n \cdot (n - 1) \cdots (n - k + 1) = \frac{n!}{(n - k)!}$. A file has 14 pieces and loses 3
  of them, one after the other: this can happen in $14 \cdot 13 \cdot 12 = 2{,}184$ ways.
- **Mixing two processes.** They have $a$ and $b$ steps, and each one keeps its own order. The number of **interleavings** is
  $\frac{(a + b)!}{a! \cdot b!}$. For the counter $a = b = 2$, so it is $\frac{24}{2 \cdot 2} = 6$. With more processes, divide by the factorial of
  each of them.

**Why it is true.** For $n!$ and for the first $k$ places it is the rule of product: every choice removes one option, whichever one you took. Dividing
$n!$ by $(n - k)!$ cancels the last $n - k$ factors.

For mixing, count too many and then correct:

1. Write down all $(a + b)!$ orders of all steps.
2. Put two orders into the same group if they differ only in this: the steps of the first process are rearranged among their own places, and those of
   the second process among theirs.
3. The first process can be rearranged in $a!$ ways, the second one in $b!$ ways. So every group has $a! \cdot b!$ members.
4. In every group exactly one order has both processes in their right order. So the number of possible orders is the number of groups: $(a + b)!$
   divided by $a! \cdot b!$.

Remember this trick: **count too many, then divide by how often you counted each thing.** The next lesson is built on it.

**Factorials grow very fast.** $10!$ is 3,628,800 and $15!$ is more than a trillion. So a checker that tries all orders of some database transactions
is fine for 4 of them (24 orders) and hopeless for 15. 52 playing cards have about $8 \cdot 10^{67}$ orders, and a fair
[shuffle](../randomness/README.md#shuffles-and-fair-samples) gives each of them the same chance.

**Factorials without orders.** With 1, 2, 3 or 4 broken disks under repair at the same time, the repair is 1, 2, 3 or 4 times as fast. The formula for
the average time until data is lost multiplies these four speeds, so it contains $1 \cdot 2 \cdot 3 \cdot 4 = 4! = 24$. The $k!$ in the formulas for
[many servers](../queueing/README.md#many-servers-and-pooling) has the same reason.

**Careful.** *"4 of 6 orders are wrong, so two thirds of my tests will fail."* No. We counted what is *possible*, not how often it happens. In a test,
one request is usually finished long before the next one starts, and then everything is right. So the bug passes the tests and appears on the day with
the most traffic.

**Your turn.** A taxi has 3 stops left, in a fixed order. A new passenger adds two stops: first the pickup, and at some later point the drop-off. In
how many ways can the two stops be added to the route?

<details><summary>Answer</summary>

Two lists are mixed and each keeps its order: 3 old stops and 2 new ones. $\frac{5!}{3! \cdot 2!} = \frac{120}{12} = 10$ ways. With $n$ old stops
there are $\frac{(n + 2)!}{n! \cdot 2!} = \frac{(n + 2)(n + 1)}{2}$ ways.

It is the same number for a cache reader with 3 steps and a writer with 2 steps. One of these 10 orders leaves an old value in the cache:
`./run counting/interleavings` lists them all.

</details>

**Where it is used.**
[caching: the one bad order out of 10](https://github.com/aman1117/system-design/blob/main/caching/README.md#8-ttls-invalidation-and-the-consistency-races) ·
[databases: a test that tries all orders of 3 or 4 transactions](https://github.com/aman1117/system-design/blob/main/databases/README.md#4-transactions-and-acid-precisely) ·
[consensus: why it is hard to check many overlapping operations](https://github.com/aman1117/system-design/blob/main/consensus/README.md#3-checking-linearizability-is-this-history-legal) ·
[networking: every server prefers the table slots in its own order](https://github.com/aman1117/system-design/blob/main/networking/README.md#9-consistent-hashing-for-affinity-ring-bounded-loads-maglev) ·
[blob storage: factorials in the time until data is lost](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means)

---

## Choices: combinations

**The question.** A service has 100 workers. Each customer is served by only 5 of them, chosen at random (**shuffle sharding**). One day a customer
sends a request that crashes every worker it reaches, so all 5 workers of this customer go down. How likely is it that another customer has exactly
the same 5? Guess: 1 in 20, 1 in a thousand, or even less than 1 in a million?

**Small example.** 4 workers, A to D, and 2 of them for each customer. Pick one after the other: $4 \cdot 3 = 12$ ways.

| AB | AC | AD | BC | BD | CD |
|---|---|---|---|---|---|
| BA | CA | DA | CB | DB | DC |

But for the customer, AB and BA are the same two workers. Every column of the table is *one* group, written in both orders. Each group was counted
twice, so there are $12 / 2 = 6$ groups.

**In symbols.** The number of groups of $k$ things out of $n$ things is

```math
\binom{n}{k} = \frac{n \cdot (n - 1) \cdots (n - k + 1)}{k!} = \frac{n!}{k! \, (n - k)!}
```

Read it as "n choose k". It is also called the **binomial coefficient**, and one such group is a **combination**. In the example $n = 4$ and $k = 2$:
the top is $4 \cdot 3 = 12$ and the bottom is $2! = 2$. Now the question:

$$\binom{100}{5} = \frac{100 \cdot 99 \cdot 98 \cdot 97 \cdot 96}{5 \cdot 4 \cdot 3 \cdot 2 \cdot 1} = 75{,}287{,}520$$

All groups are equally likely, so another customer has exactly the same 5 workers with a chance of 1 in 75 million.

**Why it is true.** Count the ordered picks in two ways:

1. Pick one after the other. That is $n \cdot (n - 1) \cdots (n - k + 1)$, as in the last lesson.
2. First choose the group, *and* then put its $k$ members in order. By the rule of product that is $\binom{n}{k} \cdot k!$.

Both count the same list, so the two numbers are equal. Divide by $k!$ and you have the formula. Two facts follow:

- $\binom{n}{k} = \binom{n}{n - k}$, because choosing 5 workers to take is the same as choosing 95 workers to leave.
- All groups of all sizes together are $2^n$, because each of the $n$ things is either in the group or not. For 4 workers:
  $1 + 4 + 6 + 4 + 1 = 16 = 2^4$.

**Four ways to pick.** Two questions decide which formula you need. Does the order matter? May the same thing come twice?

![Four tables of letter pairs; different cells count in each](images/four_ways.svg)

**What to look at:** all four pictures show the same 9 cells, with the first letter as the row and the second as the column. Only the blue cells
count. "Every letter only once" removes the diagonal. "Order makes no difference" removes the half below the diagonal.

| Pick $k$ of $n$ | The same thing may come twice | Every thing only once |
|---|---|---|
| **Order matters** | $n^k$ (here $3^2 = 9$) | $\frac{n!}{(n - k)!}$ (here $3 \cdot 2 = 6$) |
| **Order makes no difference** | $\binom{n + k - 1}{k}$ (here $\binom{4}{2} = 6$) | $\binom{n}{k}$ (here $\binom{3}{2} = 3$) |

One formula is new. A group in which things may come twice is a **multiset**. It is known when you know how often each thing comes. (This is also how
you count duplicates: a thing that comes $c$ times has $c - 1$ copies too many.) Write it with stars and bars: one star for every pick, and bars that
separate the letters A, B and C. So `★★||` is AA, `★||★` is AC and `|★★|` is BB. Every multiset gives one row of 2 stars and 2 bars, and every such
row gives one multiset. The row has 4 places, and you choose 2 of them for the stars: $\binom{4}{2} = 6$. In general there are $k$ stars and $n - 1$
bars, so $n + k - 1$ places.

**More than two groups.** Choosing splits $n$ things into two groups: taken and left. If you split them into groups of sizes $k_1, k_2, k_3, \dots$,
the same argument gives $\frac{n!}{k_1! \cdot k_2! \cdot k_3! \cdots}$, the **multinomial coefficient**. Two readers with 3 steps and two writers with
2 steps mix in $\frac{10!}{3! \cdot 3! \cdot 2! \cdot 2!} = 25{,}200$ orders.

**A trick for programs.** Don't compute the factorials: $21!$ is too large for 64 bits. Multiply and divide in turn, as `binomial()` in `ways.hpp`
does: `for (i = 1; i <= k; ++i) r = r * (n - k + i) / i;`. After step $i$ the value is $\binom{n - k + i}{i}$, a whole number, so the division never
leaves a remainder.

**Careful.** *"So two customers almost never share a worker."* That is a different question. They almost never share *all 5*. The groups that avoid
your 5 workers are chosen from the other 95: $\binom{95}{5} = 57{,}940{,}519$. That is only 77% of all groups. The other 23% of the customers share at
least one worker with you. They can still work, but only if their clients try again on another worker.

**Your turn.** A cluster has 5 servers and works as long as 3 of them are up. a) In how many ways can exactly 3 servers be down? b) In how many of the
$2^5 = 32$ combinations of "up" and "down" does the cluster not work?

<details><summary>Answer</summary>

a) $\binom{5}{3} = 10$. b) It does not work if 3, 4 or 5 servers are down. These cases are separate, so add:
$\binom{5}{3} + \binom{5}{4} + \binom{5}{5} = 10 + 5 + 1 = 16$. (The 32 combinations are not equally likely. How to include that is explained in
[Bernoulli and binomial](../distributions/README.md#bernoulli-and-binomial).)

</details>

**Where it is used.**
[reliability: how rarely two customers share a whole shard](https://github.com/aman1117/system-design/blob/main/reliability/README.md#14-cells-shuffle-sharding-and-static-stability) ·
[consensus: how often a cluster loses its majority](https://github.com/aman1117/system-design/blob/main/consensus/README.md#4-cap-pacelc-flp-and-quorums) ·
[blob storage: all 1,001 ways to lose 4 of 14 pieces are tested](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data) ·
[probabilistic: sorted buckets need one bit less per item](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#5-cuckoo-filters-and-the-rest-of-the-filter-family) ·
[evals: the chance that at least one of k samples is right](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance)

---

## Counting links and pairs

**The question.** In November 2020 a part of Amazon's cloud had errors for 17 hours. In the front-end fleet of a service called Kinesis, every server
kept threads for every other server. A small number of new servers was enough to push *all* servers over their limit for threads. The real fleet had
many thousands of servers. Take smaller numbers: one thread for each other server, and a fleet that grows from 100 to 200 servers. How many threads
are there in the whole fleet, before and after? Guess the factor.

**Small example.** 5 servers. Make a table: one row for each server that keeps threads, one column for each server it talks to. That is
$5 \cdot 5 = 25$ cells. No server talks to itself, so the 5 cells on the diagonal stay empty. $25 - 5 = 20$ threads, which is $5 \cdot 4$: each of 5
servers has 4.

If one connection serves both directions, "1–2" and "2–1" are the same connection. Then only one half of the table counts: $20 / 2 = 10$ connections.

![Five connected servers, the same links in a table, and the growth of the number of threads](images/links.svg)

**What to look at:** the 10 lines on the left are the 10 blue cells in the middle. The white cells are the same links, seen from the other end. On the
right: twice the servers, four times the threads.

**In symbols.** For $n$ nodes (servers, people, ids), and for two groups with $m$ and $n$ members:

```math
\underbrace{n \, (n - 1)}_{\text{who to whom}} \qquad\qquad \underbrace{\binom{n}{2} = \frac{n \, (n - 1)}{2}}_{\text{pairs, links}} \qquad\qquad \underbrace{m \cdot n}_{\text{every client to every server}}
```

Threads go from one server to another, so the first formula answers the question: $100 \cdot 99 = 9{,}900$ before and $200 \cdot 199 = 39{,}800$
after. Each server has twice as many (199 instead of 99), and there are twice as many servers, so the fleet has 4 times as many. For large $n$, people
write $n^2/2$ for the number of pairs, because $n - 1$ is almost $n$.

Pairs appear in many questions. 1,000 random ids make $1000 \cdot 999 / 2 = 499{,}500$ pairs, and every pair can collide
([The birthday problem](../probability/README.md#the-birthday-problem)). Somebody who watches 20 videos in one session makes $20 \cdot 19 / 2 = 190$
pairs of videos that were watched together, and a
[recommender](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#61-candidate-generation-two-tower--ann-collaborative-filtering-and-heuristics)
counts them.

**Why it is true.** Stand at one server. It has $n - 1$ links, one to each other server. All $n$ servers together see $n(n - 1)$ ends of links. Every
link has two ends, so this counts every link twice. Half of it is the number of links.

**Count one thing in two ways.** The proof counted the ends of the links per server, and then per link. This is called **double counting**. Both
results must be equal, and that alone can prove surprising things:

- **Followers.** Every "follow" has two ends: somebody who follows and somebody who is followed. So all "I follow" numbers together equal all "follows
  me" numbers together. If people follow 200 accounts on average, they also have 200 followers on average, even if one account has 100 million. (For
  links in general this is the **handshake lemma**, see [Nodes, edges and degrees](../graphs/README.md#nodes-edges-and-degrees).)
- **Frequent items.** An algorithm reads $N$ items with only $k - 1$ counters, one per kind of item. When a new kind comes and all counters are in
  use, it drops the new item and takes 1 away from every counter. That cancels $k$ items at once. How often can this happen? In total it cannot cancel
  more than the $N$ items that it has read. So there are at most $N / k$ such steps.
- **Waiting.** Add up how long each customer stays in a shop, or add up how many are inside in each minute. The next picture shows that both totals
  are the same.

![Three customers as rows, six minutes as columns](images/two_ways.svg)

**What to look at:** every blue cell is one customer during one minute. By rows or by columns, there are 10. This picture is the whole idea behind
[Little's law](../queueing/README.md#littles-law).

**Careful.** *"Twice the servers, twice the connections."* That is true if everybody talks to one centre. If everybody talks to everybody, it is 4
times. So large fleets are cut into cells: 200 servers in 10 cells of 20 need only $10 \cdot 20 \cdot 19 = 3{,}800$ threads.

**Your turn.** 10 people are in a video call. Every camera makes a stream of 1.5 Mb/s (megabits per second). a) Everybody sends directly to everybody
else. How many streams are there, and how much must one person upload? b) Everybody sends one stream to a server, and the server passes it on. What
changes?

<details><summary>Answer</summary>

a) A stream goes *from* one person *to* another: $10 \cdot 9 = 90$ streams. One person uploads 9 of them: $9 \cdot 1.5 = 13.5$ Mb/s, too much for many
homes. b) One person uploads one stream, 1.5 Mb/s. The server now sends all 90 streams: 135 Mb/s.

</details>

**Where it is used.**
[case studies: how added servers stopped Kinesis](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#12-aws-kinesis-adding-capacity-crossed-a-thread-limit-2020-11-25) ·
[networking: who sends what in a video call](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) ·
[networking: M × N connections, and how to avoid them](https://github.com/aman1117/system-design/blob/main/networking/README.md#8-the-power-of-two-choices-and-why-least-loaded-herds) ·
[estimation: why adding nodes can make a system slower](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) ·
[probabilistic: at most N/k cancelling steps](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#7-heavy-hitters-misra-gries-space-saving-and-cms--heap)

---

## The pigeonhole principle

**The question.** 5 servers store your data. A write is finished as soon as 3 of them have it. Later somebody reads and asks 3 servers, maybe other
ones. Nobody remembers which servers took part in the write. Can it happen that none of the three has the new value?

**Small example.** The write is on servers 1, 2 and 3. The reader tries to avoid them. Only servers 4 and 5 are left, and the reader needs three. So
the third one must be 1, 2 or 3. It cannot happen. But a reader who asks only 2 servers can be unlucky: 4 and 5 both have the old value.

Say the same with tickets. Every server that stores the write gets a ticket W. Every server that is asked gets a ticket R. That is $3 + 3 = 6$ tickets
for 5 servers, so some server has two.

![Tickets on servers for three choices of N, W and R](images/tickets.svg)

**What to look at:** in the first two rows there are more tickets than nodes, so one node must take two, wherever you put them. In the last row all
tickets fit on different nodes. Then the read can miss the write.

**In symbols.** Put $n$ things into $m$ boxes. If $n > m$, some box holds at least two things. More exactly:

```math
\text{some box holds at least } \left\lceil \frac{n}{m} \right\rceil \text{ things, and some box holds at most } \left\lfloor \frac{n}{m} \right\rfloor
```

This is the **pigeonhole principle**: 10 pigeons sleep in 9 holes, so two of them share a hole. For the servers, let $N$ be the number of nodes (a
node is one server), $W$ the number of nodes that store a write, and $R$ the number of nodes that a read asks:

```math
R + W > N \quad \Longrightarrow \quad \text{every read shares at least } R + W - N \text{ nodes with every write}
```

Here $N = 5$ and $R = W = 3$: they share at least $3 + 3 - 5 = 1$ node. A group that is large enough to decide something is called a **quorum**. The
most common one is the **majority**, more than half of the nodes: $\lfloor N/2 \rfloor + 1$. That is 2 of 3, 3 of 4, 3 of 5, 4 of 7.

**Why it is true.** Three proofs, from simple to general.

*First: boxes.* Suppose every box held fewer than $n/m$ things. Then all $m$ boxes together would hold fewer than $m \cdot \frac{n}{m} = n$ things.
But there are $n$. So some box holds at least $n/m$ things, and because things are whole, at least $n/m$ rounded up. The second half is the same
argument with "more" instead of "fewer".

*Second: two majorities always share a node.* Let $A$ and $B$ be two majorities of the same $N$ nodes.

1. Every node in $A$ gets a red ticket. Every node in $B$ gets a blue ticket.
2. Each group has more than $N/2$ members. So there are more than $N/2 + N/2 = N$ tickets.
3. More than $N$ tickets on $N$ nodes: some node has at least two.
4. These two have different colours, because every node got at most one ticket of each colour. So this node has a red *and* a blue ticket. It is in
   $A$ and in $B$.

*Third: any R and W.* Now there are $R + W$ tickets, and a node has at most two: one W and one R. Let $x$ be the number of nodes with two tickets.
Take one ticket away from each of these $x$ nodes. Now no node has more than one, so at most $N$ tickets are left: $R + W - x \le N$. This means
$x \ge R + W - N$.

And the condition is exact. A write that is stored on exactly $W$ nodes leaves $N - W$ nodes with the old value. If $R + W \le N$, these are at least
$R$ nodes, and a reader who asks only those sees only old data. `./run counting/quorums` tries all pairs of groups for up to 10 nodes and finds the
same numbers without any formula.

**How many nodes for $f$ failures?** The same argument answers a famous question. Up to $f$ of the $N$ nodes may fail, and you want two things:

- **Go on.** The $f$ failed nodes may be silent. So no step may wait for more than $N - f$ answers.
- **Never disagree.** An honest node never supports two different decisions. So two groups can't decide different things if they share an honest node.
  Two groups of $N - f$ nodes share at least $(N - f) + (N - f) - N = N - 2f$ nodes.

| Failed nodes … | Among the shared nodes you need … | So | Nodes for $f = 1, 2, 3$ |
|---|---|---|---|
| only stop (they never lie) | one node: $N - 2f \ge 1$ | $N \ge 2f + 1$ | 3, 5, 7 |
| may also lie | one *honest* node, even if $f$ of the shared nodes are liars: $N - 2f \ge f + 1$ | $N \ge 3f + 1$ | 4, 7, 10 |

![Two groups that share one liar, and two groups that share a liar and an honest node](images/liars.svg)

**What to look at:** with 3 nodes, the two groups share only node 2. If it lies, it can say "yes" to one side and "no" to the other, and the two sides
decide differently. With 4 nodes the groups share two nodes, and at most one of them is a liar.

With $2f + 1$ nodes, a group of $N - f = f + 1$ nodes is exactly a majority. Failures in which a node may say anything are called **Byzantine**. We
have proved that groups of $N - f$ nodes are safe with $3f + 1$ nodes. With fewer nodes they are not: two groups can then share $f$ nodes or fewer, and
all of these can be liars. That *no other method* can work with fewer nodes, if messages may be late, is a harder theorem. We don't prove it here;
[Castro and Liskov](https://www.usenix.org/legacy/events/osdi99/full_papers/castro/castro_html/node3.html) give the idea in one paragraph.

**The same principle in other places.** Find the things and the boxes, and the rest is easy:

| Things | Boxes | What must happen |
|---|---|---|
| 14 pieces of a file | 3 zones | Some zone has at least $\lceil 14/3 \rceil = 5$ pieces. A code that survives the loss of 4 can't survive the loss of this zone. ([blob storage](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means)) |
| 3 changed bits | 4 blocks of a fingerprint | At least one block has no changed bit, so near-copies of a page can be found with an exact search for one block. ([probabilistic](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#137-googles-crawler-simhash-at-billions-of-pages)) |
| 3 long connections | 10 servers | At most 3 servers have work, so at least 7 are idle. ([networking](https://github.com/aman1117/system-design/blob/main/networking/README.md#6-proxies-and-load-balancers-l4-vs-l7)) |
| 24 partitions | 5 consumers | Somebody has at least 5, somebody has at most 4. If the work is shared evenly, everybody has 4 or 5. So at least 4 partitions must move to a fifth consumer who is new. ([messaging](https://github.com/aman1117/system-design/blob/main/messaging/README.md#6-consumer-groups-and-rebalancing)) |
| 60,000 login attempts | 20,000 addresses | Some address makes at least 3. But nobody needs more than 3, so a limit of 10 per hour stops nobody. ([security](https://github.com/aman1117/system-design/blob/main/security/README.md#14-abuse-at-the-edge-ddos-bots-and-credential-stuffing)) |
| 100,000 events | 100 counters | The smallest counter is at most 1,000. ([probabilistic](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#7-heavy-hitters-misra-gries-space-saving-and-cms--heap)) |
| 4,097 ids in one millisecond | 4,096 free numbers | One number would be used twice, so the generator must wait. ([partitioning](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#12-unique-ids-without-a-central-counter)) |
| $C + 1$ keys, used in a loop | $C$ places in a cache | One key is always missing. If the cache removes the key that was not used for the longest time, that is always the next key in the loop: 0% hits. ([caching](https://github.com/aman1117/system-design/blob/main/caching/README.md#16-interview-check)) |
| 5 votes | "yes" and "no" | One answer has at least 3 votes. With two answers, an odd number of votes always gives a majority. |
| $W - 1$ lost disks | $W$ copies | One copy is left. All 3 copies survive 2 losses; 2 copies (a majority of 3) survive only 1. ([messaging](https://github.com/aman1117/system-design/blob/main/messaging/README.md#9-replication-isr-acks-mininsyncreplicas-high-watermark-leader-epochs)) |
| all texts of 1,234 digits | the $2^{4096}$ states of 128 numbers with 32 bits | Two different texts end in the same state, so a memory of fixed size must forget. A trained network forgets much earlier: the one in this experiment fails at 15 digits. ([attention](https://github.com/aman1117/ml/blob/main/attention/README.md#2-the-bottleneck-problem)) |

**Careful.** Two traps:

- *"If R + W is more than N, a read returns the newest value."* It *meets a node* that has the newest finished write. The reader must still recognise
  it, for example by a version number. And a write that is not finished yet can be seen by one reader and missed by the next one.
- *"4 nodes are safer than 3."* A majority of 4 is 3, so still only one node may fail, or the system stops. For this question the fourth node brings
  nothing.

**Your turn.** The Aurora database keeps 6 copies of all data and waits for 4 of them on every write. a) How many copies must a read ask, so that it
always meets the newest finished write? b) In how many nodes do two writes meet, at least? c) How many copies may be lost so that writes still work?

<details><summary>Answer</summary>

a) $R + 4 > 6$, so $R = 3$. b) $4 + 4 - 6 = 2$ nodes. So two writes can't both finish without meeting. c) A write needs 4 copies, so 2 may be lost.
The 6 copies are spread over 3 zones with 2 in each: a whole zone can fail and writes go on.

</details>

**Where it is used.**
[replication: the condition R + W > N](https://github.com/aman1117/system-design/blob/main/replication/README.md#6-leaderless-replication-n-r-w) ·
[consensus: the fact that carries every safety proof](https://github.com/aman1117/system-design/blob/main/consensus/README.md#4-cap-pacelc-flp-and-quorums) ·
[consensus: 2f + 1 and 3f + 1 servers](https://github.com/aman1117/system-design/blob/main/consensus/README.md#1-why-consensus-one-decision-many-machines-any-of-them-may-fail) ·
[replication: 4 of 6 and 3 of 6 in Aurora](https://github.com/aman1117/system-design/blob/main/replication/README.md#amazon-aurora-quorums-under-a-relational-database)

---

## Inclusion and exclusion

**The question.** The system-design repo has a reading list of papers. 86 of its rows point to finished code. 37 of its rows describe a job for the
reader. Every row has at least one of the two. $86 + 37 = 123$, but the list has only 101 rows. Who is wrong?

**Small example.** On Monday Ana, Ben, Cem and Dana visit a page: 4 people. On Tuesday Cem, Dana and Eva visit it: 3 people. $4 + 3 = 7$, but only 5
different people came. Cem and Dana were counted twice, once per day. Take them away once: $4 + 3 - 2 = 5$.

Now the list. 22 rows have both, code *and* a job. So $86 + 37 - 22 = 101$. Nobody is wrong.

![Two overlapping circles, and three circles in which every part is counted](images/overlap.svg)

**What to look at:** on the left, the 22 rows in the middle belong to both circles. On the right, the numbers say how often the formula has counted
each part so far. After the third step every part is counted exactly once.

**In symbols.** $\lvert A \rvert$ is the number of things in the set $A$. The set $A \cup B$ ("A or B", the *union*) has everything that is in at
least one of the two. The set $A \cap B$ ("A and B", the *intersection*) has everything that is in both.

```math
\lvert A \cup B \rvert = \lvert A \rvert + \lvert B \rvert - \lvert A \cap B \rvert
```

"The number in A or B is the number in A plus the number in B, minus the number in both." This is called **inclusion and exclusion**. For three sets:

```math
\lvert A \cup B \cup C \rvert = \lvert A \rvert + \lvert B \rvert + \lvert C \rvert - \lvert A \cap B \rvert - \lvert A \cap C \rvert - \lvert B \cap C \rvert + \lvert A \cap B \cap C \rvert
```

**Why it is true.** Follow *one* thing and count how often the formula counts it. The result must always be 1.

- *Two sets.* A thing that is only in $A$ is counted once, in $\lvert A \rvert$. A thing in both sets is counted $1 + 1 - 1 = 1$ time.
- *Three sets.* In exactly one set: 1. In exactly two sets: $2 - 1 = 1$. In all three: $3 - 3 + 1 = 1$.
- *Any number of sets.* Add the single sets, subtract all pairs, add all triples, and so on. A thing that is in $m$ of the sets, $m \ge 1$, is counted
  $\binom{m}{1} - \binom{m}{2} + \binom{m}{3} - \dots$ times. This is always 1, and here is the reason. Take all groups that can be made from these
  $m$ sets, the empty group too. Every group has a partner: put the first set in if it is not there, or take it out if it is. For $m = 2$ the partners
  are { } and {1}, and also {2} and {1, 2}. One of two partners has an even size, the other an odd size. So there are as many odd groups as even
  groups:

  $$\binom{m}{1} + \binom{m}{3} + \dots = 1 + \binom{m}{2} + \binom{m}{4} + \dots$$

  The 1 is the empty group. Take the pairs, the fours and so on away from both sides, and only this 1 is left on the right.

**Turn it around.** If you know the union, you get the overlap: $\lvert A \cap B \rvert = \lvert A \rvert + \lvert B \rvert - \lvert A \cup B \rvert$.
Two uses:

- **Quorums in one line.** $R$ readers and $W$ writers are together at most $N$ nodes, so the union is at most $N$. Then the overlap is at least
  $R + W - N$. This is the result of the [last lesson](#the-pigeonhole-principle).
- **Counting distinct users.** A small summary of a large set, like [HyperLogLog](../sketches/README.md#counting-distinct-things-hyperloglog), can
  estimate the size of a set and of a union, but not of an intersection. The formula gives the missing number.

**Many sets with small overlaps.** Every later term is then much smaller than the one before. The first term alone, the plain sum, is a good estimate.
It is never too small, because it counts every thing at least once. If each of 333 groups is lost with probability $p$, then the chance to lose at
least one of them is at most $333p$ (see [Not, or, and](../probability/README.md#not-or-and)).

**Careful.** Two traps:

- *"I know how many posts contain 'cat' and how many contain 'dog', so I know how many contain both."* No. With 300 and 200 posts the overlap can be
  anything from 0 to 200. You need one more number.
- *"Then I estimate all three numbers and subtract."* Only if the overlap is large. Say two sets have 1,000,000 members each, their true overlap is
  5,000, and every estimate is wrong by up to 1%. That is 10,000 for each set and 20,000 for the union. Then the error can be larger than the answer.

**Your turn.** Of 10,000 requests, 300 failed and 500 were slow. 120 requests failed *and* were slow. How many requests were fine?

<details><summary>Answer</summary>

With a problem: $300 + 500 - 120 = 680$. Fine: $10{,}000 - 680 = 9{,}320$.

</details>

**Where it is used.**
[papers: the 101 rows](https://github.com/aman1117/system-design/blob/main/papers/README.md#ml-systems) ·
[probabilistic: users who visited both pages](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog) ·
[search and geo: a step across a corner is subtracted once](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#15-moving-objects-indexing-drivers) ·
[estimation: the chance to lose one of 333 groups](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss) ·
[cluster scheduler: savings that can't be added](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#11-cost)

---

## Fenceposts and windows

**The question.** When a Linux server opens a connection, it takes a free port number from 32768 to 60999, both included. Every connection to the same
service needs its own number. How many can be open at the same time: 28,231 or 28,232?

**Small example.** Take smaller numbers, from 3 to 7. The list 3, 4, 5, 6, 7 has 5 numbers. But $7 - 3 = 4$. The difference counts the *gaps* between
the numbers. It is like a fence: 5 posts have 4 gaps between them. So the list has $7 - 3 + 1 = 5$ numbers, and there are
$60{,}999 - 32{,}768 + 1 = 28{,}232$ ports.

The same + 1 appears when a window moves. A row has 10 cells, numbered from 0 to 9. A window of 4 cells moves 2 cells at a time. It can start at 0, 2,
4 and 6. At 8 it would run over the end. The last start is $10 - 4 = 6$, and from 0 to 6 there are $6 / 2 = 3$ steps. 3 steps connect 4 places, like 3
gaps and 4 posts.

![Five posts with four gaps, and four places for a window](images/fenceposts.svg)

**What to look at:** on the left, blue counts the posts and orange counts the gaps. On the right, the blue rows are the places where the window fits.
The red one runs over the end.

**In symbols.** All these formulas are the same idea:

| What you count | How many | Example |
|---|---|---|
| whole numbers from $a$ to $b$, both included | $b - a + 1$ | 3 to 7: 5 |
| whole numbers from $a$ up to, but without, $b$ | $b - a$ | 3 up to 8: 5 |
| gaps between $n$ posts | $n - 1$ | 5 posts: 4 gaps |
| places for a window of $k$ cells on $n$ cells, with step $s$ | $\left\lfloor \frac{n - k}{s} \right\rfloor + 1$ | $\left\lfloor \frac{10 - 4}{2} \right\rfloor + 1 = 4$ |
| multiples of $m$ from 1 to $n$ | $\left\lfloor \frac{n}{m} \right\rfloor$ | multiples of 5 up to 23: 4 |
| runs of neighbours in a sorted list with $j$ jumps | $j + 1$ | 4 5 6, 9 10, 14: 2 jumps, 3 runs |

Read the window formula as "n minus k, divided by s, rounded down, plus one". It needs a window that fits: $k \le n$. Otherwise there are 0 places. Test
this first in C++, because there `(3 - 5) / 4 + 1` is 1.

**Why it is true.**

1. *Numbers.* Subtract $a - 1$ from every number of the list. The list $a, \dots, b$ becomes $1, \dots, b - a + 1$, and it is as long as before. A
   list that counts up from 1 ends with its own length.
2. *Gaps.* Give every post the gap on its left. Only the first post gets none. So there is one gap less than posts. (In a closed ring the first post
   also gets one, so there are as many gaps as posts.)
3. *Windows.* A window is known by its start. The last cell of the window is start + $k - 1$, and it must not be behind the last cell $n - 1$. So the
   start is at most $n - k$. The possible starts are 0, and the multiples of $s$ up to $n - k$. By the next point there are
   $\left\lfloor \frac{n - k}{s} \right\rfloor$ such multiples. The start at 0 is the + 1.
4. *Multiples.* They are $m, 2m, 3m, \dots$ The largest one that fits is $q \cdot m$ with $q \cdot m \le n$. So $q$ is $n / m$, rounded down.

**More about windows.**

- **Padding.** Image layers often add $p$ empty cells at both ends. Then $n$ becomes $n + 2p$. A window of 7 pixels with step 2 on 224 pixels with
  $p = 3$ has $\left\lfloor \frac{224 + 6 - 7}{2} \right\rfloor + 1 = 111 + 1 = 112$ places.
- **The last window may be shorter.** A text of 3,641 characters is cut into
  [chunks](https://github.com/aman1117/ml/blob/main/rag/README.md#4-chunking) of 1,000, and each chunk repeats the last 200 characters of the one
  before. The first chunk brings 200 + 800 characters, every other one 800 new ones. So you need $\left\lceil \frac{3641 - 200}{800} \right\rceil = 5$
  chunks. Round *up*, because the rest needs a chunk too.
- **How many windows contain one event?** Windows of 10 s start every 5 s. An event is in all windows that started in the last 10 s: $10 / 5 = 2$. In
  general, an interval of length $L$ (with one end included) contains at most $\left\lceil \frac{L}{m} \right\rceil$ multiples of $m$. So an outage of
  12 s hits a job that runs every 60 s at most once.
- **The busiest second.** Number the requests by time. If request $i$ is the oldest one in the last second before request $j$, then that second has
  $j - i + 1$ requests. The largest of these numbers shows whether a
  [rate limiter](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms) kept its limit.

**Careful.** Two traps:

- *"101 words in 5 seconds: that is 5/101 seconds per word."* If the clock starts at the first word, there are only 100 waits. $5 / 100 = 0.05$ s.
- *"A list of 20 values ends at index 20."* In C++ the first index is 0, so the last one is 19. In July 2024 the security software CrowdStrike looked
  for a 21st value in a list of 20, inside the Windows kernel. About 8.5 million computers crashed.

A good habit against both traps: use ranges that include the start and exclude the end, like `begin()` and `end()` in C++. Then the length is simply
$b - a$, and the next range starts exactly where this one ends. A message queue does this: after the records 1000 to 1009 it asks for 1010, and
$1010 - 1000 = 10$ records are done.

**Your turn.** A sender repeats a failed delivery. The first try is at time 0. The waits between the tries are 1, 2, 4, …, 256 minutes, and then 10
times 6 hours. How many tries is that?

<details><summary>Answer</summary>

The waits are $2^0, 2^1, \dots, 2^8$ minutes: $8 - 0 + 1 = 9$ waits. With the 10 long ones there are 19 waits. Waits are gaps, tries are posts: 20
tries.

</details>

**Where it is used.**
[cnn: the output size of a convolution](https://github.com/aman1117/ml/blob/main/cnn/README.md#5-padding-stride-and-the-output-size) ·
[serving: why the time per word divides by n − 1](https://github.com/aman1117/ml/blob/main/serving/README.md#1-what-serving-is-latency-throughput-cost) ·
[networking: 28,232 ports, and how a proxy uses them up](https://github.com/aman1117/system-design/blob/main/networking/README.md#3-tcp-handshakes-slow-start-and-why-bytes-cost-round-trips) ·
[stream processing: in how many windows is one event](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#8-windows-tumbling-sliding-session) ·
[case studies: the 21st of 20 values](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#19-crowdstrike-a-content-update-crashed-windows-hosts-2024-07-19)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "One more label with 6 values adds 6 series." | Every old series exists 6 times now. | A new choice multiplies. |
| "100 · 99 · 98 · 97 · 96 groups of 5 workers." | Every group was counted 120 times, once per order. | If the order makes no difference, divide by $5! = 120$. |
| "4 of 6 orders are wrong, so 67% of the runs fail." | The orders are not equally likely. | Counting says what is possible, not how often. |
| "Twice the servers, twice the connections." | Every server also gets twice as many partners. | $n(n - 1)/2$ grows 4 times. |
| "4 servers survive 2 failures." | A majority of 4 is 3. | $f$ failures need $2f + 1$ servers, and $3f + 1$ if servers may lie. |
| "86 rows and 37 rows are 123 rows." | 22 rows are in both groups. | Subtract the overlap once. |
| "101 words in 5 seconds are 5/101 seconds per word." | The first word comes at time 0, so there are only 100 waits. | $n$ posts have $n - 1$ gaps. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

### Which tool? A decision path

Before you calculate, write down **one example** of the thing that you count, for instance "workers 3, 17, 20, 64 and 90". Then ask three questions
about your example.

![A tree of questions that leads to the counting tools](images/decision_path.svg)

**What to look at:** start at the top. Yellow boxes are questions, green boxes are formulas, and blue boxes say how to put several cases together. The
two orange boxes on the right are for special questions.

1. **Do cases overlap?** Is there an "or" in the question? If no thing can belong to two cases, count each case and add. If one thing can belong to
   two cases, use [inclusion and exclusion](#inclusion-and-exclusion).
2. **Does the order matter?** Swap two parts of your example. If you now have a *different* thing, the order matters.
3. **May things repeat?** Try to write an example with the same part twice. Is it allowed?

Questions 2 and 3 lead to one of the [four ways to pick](#choices-combinations). Two kinds of questions have their own tool: "must it happen?"
([pigeonhole](#the-pigeonhole-principle)) and "from … to …", gaps and windows ([fenceposts](#fenceposts-and-windows)).

**Last check:** make the numbers tiny, for example $n = 3$ and $k = 2$, and write down the whole list. Is it as long as your formula says? This finds
almost every wrong choice.

### Problems

**1.** *(Finish the last step.)* Every customer gets 3 of 8 workers. Swapping two workers changes nothing, so the order makes no difference, and no
worker comes twice. One after the other there are $8 \cdot 7 \cdot 6 = 336$ ways, and every group was counted $3! = 6$ times. How many groups are
there?

<details><summary>Answer</summary>

$336 / 6 = 56$, which is $\binom{8}{3}$.

</details>

**2.** *(Finish the last two steps.)* A window of 4 samples moves over 20 samples, 3 at a time. The last possible start is $20 - 4 = 16$. From 0 to 16
there are … steps of 3, so there are … places.

<details><summary>Answer</summary>

$16 / 3$ rounded down is 5 steps. 5 steps connect 6 places: 0, 3, 6, 9, 12 and 15.

</details>

**3.** *(Only choose the tool. Don't calculate.)*

- a) How many passwords with 8 lower-case letters are there?
- b) 12 servers are running, and you take 3 of them out for a test. How many choices do you have?
- c) In how many orders can 6 database migrations run?
- d) 400 machines need a new kernel, 250 need new disk firmware. Both need a restart. How many machines must restart?
- e) 1,000 users each pick one of 900 time slots. Can everybody have a slot alone?
- f) A job runs every 5 minutes. How often does it run from 10:00 to 11:00, both included?

<details><summary>Answer</summary>

- a) Swapping two letters gives another password, and letters may repeat: $26^8$.
- b) Swapping changes nothing, no server twice: $\binom{12}{3}$.
- c) Swapping gives another order, no repetition, and all 6 are used: $6!$.
- d) "Or", and one machine can need both: inclusion and exclusion. You also need the number of machines that need both.
- e) "Must it happen?": pigeonhole. No, some slot has at least two users.
- f) "From … to …": fenceposts. $60 / 5 + 1 = 13$.

</details>

**4.** You run 7 copies of a database, and every write waits for 5 of them. How many copies must a read ask, so that it always meets the newest
finished write? How many copies may be down so that writes still work, and how many so that reads still work?

<details><summary>Answer</summary>

**Path:** "always", so pigeonhole. $R + 5 > 7$, so $R = 3$. Writes need 5 of 7 copies: 2 may be down. Reads need 3 of 7: 4 may be down.

</details>

**5.** *(Needs [Logarithms](../exponents_logs/README.md#logarithms).)* A bucket holds 4 numbers from 0 to 15, stored in sorted order. Equal numbers
are allowed. How many different buckets are there, and how many bits do you need to say which one you have? How many bits do 4 separate numbers need?

<details><summary>Answer</summary>

**Path:** the numbers are sorted, so the order makes no difference, and repetition is allowed. $\binom{16 + 4 - 1}{4} = \binom{19}{4} = 3{,}876$
buckets. $\log_2 3{,}876 \approx 11.9$, so 12 bits are enough. 4 separate numbers need $4 \cdot 4 = 16$ bits. Sorting saves 4 bits per bucket, one per
number. The
[cuckoo filter](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#5-cuckoo-filters-and-the-rest-of-the-filter-family) uses
this.

</details>

**6.** 30 servers are all connected with each other. You split them into 3 cells of 10 servers, with no connections between the cells. How many
connections are there before and after?

<details><summary>Answer</summary>

**Path:** a connection is a pair, the order makes no difference, no server is connected with itself. Before: $30 \cdot 29 / 2 = 435$. After: 3
separate cases, so add: $3 \cdot 10 \cdot 9 / 2 = 135$.

</details>

**7.** *(Needs [Rates: amount, time and rate](../units/README.md#rates-amount-time-and-rate).)* A test program tries every order of some steps. It
manages 1 million orders per second. How long does it need for 10 steps, and how long for 15?

<details><summary>Answer</summary>

**Path:** the order matters, no step comes twice, all are used: $n!$. For 10 steps: $3{,}628{,}800 / 10^6 \approx 3.6$ s. For 15 steps:
$15! \approx 1.31 \cdot 10^{12}$, so $1.31 \cdot 10^6$ s, which is about 15 days.

</details>

**8.** A search engine knows that 30,000 pages contain "cat", 20,000 contain "dog", and 45,000 contain at least one of the words. How many contain
both? What could you say without the third number?

<details><summary>Answer</summary>

**Path:** "or", and the cases overlap. $30{,}000 + 20{,}000 - 45{,}000 = 5{,}000$. Without the third number only this: at most 20,000 pages contain
both, because no more pages contain "dog".

</details>

**9.** A tokenizer cuts a number with 6 digits into pieces of any length, for example 123|45|6. How many ways are there?

<details><summary>Answer</summary>

**Path:** first fenceposts, then choices. 6 digits have 5 gaps. Every gap is cut or not, and the order matters (a cut in gap 1 is not a cut in gap 2):
$2^5 = 32$. The [tokenizer](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#9-tokenization-failure-modes) shows all $2^3 = 8$ shapes of
numbers with 4 digits.

</details>

**10.** A program shuffles 25 cards. Its random numbers depend only on a start value (a seed) with 64 bits. Can every order of the cards come out?

<details><summary>Answer</summary>

**Path:** "can every", so pigeonhole. There are $2^{64} \approx 1.8 \cdot 10^{19}$ seeds, and every seed gives one order. But there are
$25! \approx 1.6 \cdot 10^{25}$ orders. Seeds are the things, orders are the boxes: most boxes stay empty. Fewer than one order in 800,000 can ever
come out.

</details>

**11.** A file is cut into 14 pieces so that any 10 of them are enough to rebuild it. How many zones do you need, so that you can lose a whole zone
and still have the file?

<details><summary>Answer</summary>

**Path:** "must", so pigeonhole. You may lose 4 pieces, so no zone may have more than 4. With 3 zones some zone has at least $\lceil 14/3 \rceil = 5$.
With 4 zones the fullest one has $\lceil 14/4 \rceil = 4$. You need 4 zones.

</details>

**12.** *(Explain it.)* A colleague says: "We add a fourth server to our cluster of 3. Then 2 of them can fail." Answer in three sentences.

<details><summary>One possible answer</summary>

A majority of 4 servers is 3, so still only one server can fail. If 2 of 4 servers were enough to decide, two groups of 2 without a common server
could decide different things. For two failures you need 5 servers, because then 3 are left, and any two groups of 3 share a server.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Why can two majorities of the same nodes never miss each other?</summary>

Each majority has more than half of the nodes, so together they have more members than there are nodes. By the pigeonhole principle some node is
counted twice, and a group counts each node only once. So this node is in both groups.

</details>

<details><summary>2. What does R + W > N guarantee, and what does it not guarantee?</summary>

Every read group shares at least $R + W - N$ nodes with every write group, so a read meets at least one node with the newest finished write. The
reader still needs a version number to recognise it. The rule says nothing about writes that are not finished, or about writes that went to nodes
outside the $N$.

</details>

<details><summary>3. Why do you need 2f + 1 nodes for crashes and 3f + 1 if nodes may lie?</summary>

You can wait for only $N - f$ answers, because $f$ nodes may be silent. Two such groups share at least $N - 2f$ nodes. For crashes one shared node is
enough: $N - 2f \ge 1$. If nodes may lie, $f$ of the shared nodes can be liars and you need one honest node more: $N - 2f \ge f + 1$.

</details>

<details><summary>4. A developer wants to add the user id as a label to a metric. What do you say?</summary>

The number of time series is the product of the numbers of label values. A label with 1,000 values can make 1,000 times as many series, and memory and
cost grow with them. Questions about single users belong in logs or traces, where a user id is just one more field.

</details>

<details><summary>5. You see k things out of n. How do you decide between n!/(n−k)! and "n choose k"?</summary>

Write down one example and swap two of its parts. If it is now a different thing (first and second place), the order matters: $n!/(n - k)!$. If it is
still the same (a group of workers), every group was counted $k!$ times, so divide by $k!$.

</details>

<details><summary>6. A fleet in which every server talks to every other server doubles. What happens, and what do you do?</summary>

Each server keeps twice as many connections, and the fleet has about 4 times as many, because $n(n - 1)$ grows with the square. A limit per server can
then be reached on all servers at the same time. Cut the fleet into cells of a fixed size, or let the servers talk through a hub, and set an alarm on
the number of connections per server.

</details>

<details><summary>7. A window of size k moves with step s over n cells. How many places are there, and where does the + 1 come from?</summary>

$\lfloor (n - k)/s \rfloor + 1$. The division counts the steps from the first to the last possible start. The steps are gaps, the places are posts,
and there is one post more than gaps.

</details>

<details><summary>8. You know the number of visitors of page A and of page B. How many people visited at least one of them?</summary>

You can't say exactly. It is between the larger of the two numbers (one group contains the other) and their sum (no overlap). You need the number of
people who visited both, or a sketch that can be merged and gives the union directly.

</details>

<details><summary>9. Why does a test not find a race between two requests?</summary>

A race needs a special order of the steps. Two processes with 10 steps each can mix in $\binom{20}{10} = 184{,}756$ orders, and a test usually sees
only the easy ones, in which one request finishes before the other starts. For small cases a program can list all orders. Then "no bad order found" is
a proof for this small case.

</details>

## Resources

- [Seeing Theory: Compound Probability](https://seeing-theory.brown.edu/compound-probability/index.html): build sets and their overlaps, and see all
  permutations and combinations of a few marbles (Brown University).
- [Discrete Mathematics: An Open Introduction, chapter Counting](https://discrete.openmathbooks.org/dmoi3/ch_counting.html): a free book with many
  exercises, also on stars and bars (Oscar Levin).
- [MIT: Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/): a free course on proofs,
  graphs, counting and probability, with a textbook.
- [Why numbering should start at zero](https://www.cs.utexas.edu/~EWD/transcriptions/EWD08xx/EWD831.html): one page by Edsger Dijkstra on ranges that
  include the start and exclude the end.
- Next in this repo: [Logic and proof](../logic_proof/README.md), then [Probability](../probability/README.md), which divides one count by another.
