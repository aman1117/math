# Sets, orders and merging

Networks lose messages, repeat them and deliver them in the wrong order. Three simple ideas keep systems correct anyway: **sets** (what is there, and
what is missing?), **orders** (what came first, if there is a first at all?) and **merging** (how do two copies become one?). The same ideas tell you
which queries an index can answer, when a retry is safe, and which files a query can skip.

**After this module** you can say what two data sets have in common and what is missing, choose a sort key that never loses a row, decide from two
vector clocks whether one version replaces another and prove that this test is right, and tell whether an operation survives retries, late messages
and partial results.

**Before you start:** you need set braces and intervals ([Sets and intervals](../notation/README.md#sets-and-intervals)), "and", "or" and "not"
([And, or, not, if-then](../logic_proof/README.md#and-or-not-if-then)) and the maximum of some numbers
([Max, min and argmax](../notation/README.md#max-min-and-argmax)). Quick test: if $3 \in \lbrace 1, 3 \rbrace$ and $\max(4, 7) = 7$ make sense to you,
you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Sets and their operations](#sets-and-their-operations) | Two systems should hold the same things. What is missing, and where? |
| [Relations and equivalence](#relations-and-equivalence) | When do two different spellings mean the same thing? |
| ★ [Total orders](#total-orders) | Why does a list lose rows when two of them have the same time? |
| [Partial orders and happens-before](#partial-orders-and-happens-before) | Is one version older than the other, or did neither know about the other? |
| ★ [Commutative, associative, idempotent](#commutative-associative-idempotent) | Which operations survive retries, late messages and partial results? |
| [Merges that always agree](#merges-that-always-agree) | How can copies agree without a leader? |
| [Overlapping intervals](#overlapping-intervals) | Do two bookings clash? Which files can a query skip? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `clocks_visual.cpp` | **Step by step in your terminal:** three servers, their messages and their vector clocks. You decide which event came first, then you see why the clocks are always right. Press Enter for each step. |
| `broken_counter.cpp` | One tiny counter behind a network that repeats and delays messages. Four ways to count: two survive. |
| `skip_files.cpp` | How many files a query must open when the rows are sorted, almost sorted or mixed. |
| `history.hpp`, `copies.hpp` | The two small worlds behind them: events with vector clocks, and three copies of a counter on a bad network. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module sets_orders`). |
| `sets_orders_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read a lesson, cover the text, and do its *Your turn*. Run `./run sets_orders/clocks_visual` after the lesson on partial orders
and `./run sets_orders/broken_counter` after the next one. Do the [mixed practice](#mixed-practice) on another day.

---

## Sets and their operations

**The question.** A shop saves every order in its database and then sends an event about it to a message broker. Sometimes a server crashes between
the two steps. Tonight there are 5 orders in the database and 5 events in the broker. Is everything fine? Guess first.

**Small example.** A **set** is a collection of different things. It only says what is inside. There is no order, and nothing is inside twice. Here
are the order numbers on both sides:

- orders in the database: $O = \lbrace 1, 2, 3, 4, 5 \rbrace$
- events in the broker: $E = \lbrace 2, 3, 4, 5, 9 \rbrace$

Both sets have 5 elements, and still two things are wrong. Order 1 has no event, so nobody will pack it. Event 9 talks about an order that does not
exist. So compare the elements, not the sizes:

| Operation | Written | Say | Result |
|---|---|---|---|
| union: in at least one of them | $O \cup E$ | "O union E" | 1, 2, 3, 4, 5, 9 |
| intersection: in both | $O \cap E$ | "O intersection E" | 2, 3, 4, 5 |
| difference: in the first, not in the second | $O \setminus E$ | "O without E" | 1 |
| the other difference | $E \setminus O$ | "E without O" | 9 |

Two sets are equal exactly when both differences are empty. That is the test for two systems that should agree. (Some books write $O - E$ for the
difference.)

![Two overlapping sets, and users divided over four shards](images/sets.svg)

**What to look at:** on the left, the outer parts are the two differences: a missing event and a false one. On the right, 12 users are divided over 4
shards. Nobody is missing and nobody is there twice, so the four sizes add up to 12.

**In symbols.** $\lvert A \rvert$ is the number of elements of $A$, "the size of A". $\emptyset$ is the empty set. $A \subseteq B$ ("A is a subset of
B") means that every element of $A$ is also in $B$. For all finite sets $A$ and $B$:

```math
\lvert A \cup B \rvert = \lvert A \rvert + \lvert B \rvert - \lvert A \cap B \rvert
```

"The size of the union is the sum of the two sizes, minus what was counted twice." Here: $5 + 5 - 4 = 6$.

**Why it is true.** Look at one element at a time. It is in $A$ or not, and it is in $B$ or not, so there are only four kinds of elements. How much
does one element of each kind add to the two sides of the formula?

| in $A$? | in $B$? | left side | right side |
|---|---|---|---|
| yes | yes | 1 | $1 + 1 - 1 = 1$ |
| yes | no | 1 | $1 + 0 - 0 = 1$ |
| no | yes | 1 | $0 + 1 - 0 = 1$ |
| no | no | 0 | $0 + 0 - 0 = 0$ |

Every kind adds the same to both sides, so the totals are equal. You can prove *every* rule about sets in this way, because union is "or",
intersection is "and", and difference is "and not". Two uses:

- $T \cap F \subseteq T$: what is in $T$ and in $F$ is in $T$. So if the condition "belongs to my company" ($T$) is joined with "and", no filter $F$
  that a user types can bring in rows of another company.
- Two groups of 3 out of 5 servers share at least one server: $\lvert A \cap B \rvert = 3 + 3 - \lvert A \cup B \rvert \ge 6 - 5 = 1$. See
  [The pigeonhole principle](../counting/README.md#the-pigeonhole-principle).

**Careful.** *"100 different visitors on Monday and 80 on Tuesday make 180 different visitors."* Only if nobody came twice. If 30 came on both days,
it is $100 + 80 - 30 = 150$. Numbers of *different* things can't be added up. Keep the sets, or small summaries of them that can be merged
([HyperLogLog](../sketches/README.md#counting-distinct-things-hyperloglog)).

**Partitions.** Often you want sizes that *do* add up. Then cut a set $D$ into pieces $P_1, \dots, P_k$ so that every element is in exactly one piece:

$$P_1 \cup P_2 \cup \dots \cup P_k = D \qquad P_i \cap P_j = \emptyset \text{ for } i \ne j$$

"Nothing is missing" and "nothing is there twice": this is a **partition** of $D$. Sets without a common element are called **disjoint**. (Many books
also want every piece to have at least one element.) Now the sizes, sums and counts of the pieces add up to those of the whole. Every function gives
you a partition: `hash(user) % 4` gives each user exactly one number, so put all users with the same number together. That is the difference between
dividing data over shards and copying it to replicas.

**Small tools** that come back again and again:

| Tool | Example | Used in |
|---|---|---|
| all pairs (Cartesian product): $\lvert A \times B \rvert = \lvert A \rvert \cdot \lvert B \rvert$ | 3 versions that write and 3 that read: 9 pairs must work | [api_design: versions](https://github.com/aman1117/system-design/blob/main/api_design/README.md#9-versioning-and-compatibility-changing-an-api-you-cant-change) |
| Jaccard index: $\lvert A \cap B \rvert / \lvert A \cup B \rvert$ | $O$ and $E$ are $4 / 6 = 0.67$ alike | [MinHash](../sketches/README.md#similar-sets-and-vectors-minhash-and-lsh) |
| multiset or "bag": it counts how often a thing is there. Shared: the smaller count of each | "the cat the" and "the the the" share 2 words. Two bags are equal if nothing is lost and nothing is doubled | [evals: words two answers share](https://github.com/aman1117/ml/blob/main/evals/README.md#5-metrics-for-one-example-matching-answers) |
| smallest missing number (also "mex") | messages 100, 101 and 103 are finished. Everything before 102 may be reported as done | [messaging: which offset is safe](https://github.com/aman1117/system-design/blob/main/messaging/README.md#13-retries-poison-messages-dlqs-and-parallelism-on-a-log) |
| bit mask: one bit per element | `a \| b` is the union, `a & b` the intersection, `(a & b) == a` tests $A \subseteq B$ | [vector search: who may see which document](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#62-partitioning-multi-tenancy-and-filtered-search) |
| disjoint writes: $W_1 \cap W_2 = \emptyset$ | two transactions read the same 2 rows, and each changes a different one. No row is written twice, so nobody notices the conflict | [databases: write skew](https://github.com/aman1117/system-design/blob/main/databases/README.md#5-the-anomalies-one-interleaving-at-a-time) |
| remove, then add: $(F \setminus R) \cup A$ | the files of a table after one commit | [stream_processing: the log is the table](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#61-the-log-is-the-table) |
| count different things in a time window; nested sets | the keys a, b, a, c, a are 3 different ones. An LRU cache for 3 keys always holds everything that one for 2 keys holds | [caching: all sizes in one pass](https://github.com/aman1117/system-design/blob/main/caching/README.md#7-sizing-working-sets-hit-ratio-curves-mattson-and-che) |

**Your turn.** The database holds 1,000 orders, and the broker has events for 990 different orders. 970 order numbers are on both sides. How many
orders have no event? How many events have no order? How many different numbers are there in total?

<details><summary>Answer</summary>

Orders without an event: $1000 - 970 = 30$. Events without an order: $990 - 970 = 20$. In total $1000 + 990 - 970 = 1020$ different numbers. Check:
$970 + 30 + 20 = 1020$.

</details>

**Where it is used.**
[messaging: orders without events, events without orders](https://github.com/aman1117/system-design/blob/main/messaging/README.md#12-the-dual-write-problem-the-transactional-outbox-and-cdc) ·
[partitioning: dividing is not copying](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#1-why-partition-the-limits-of-one-machine) ·
[security: a filter that can only remove rows](https://github.com/aman1117/system-design/blob/main/security/README.md#10-multi-tenant-isolation-tenant-ids-everywhere-row-level-security) ·
[distributed: every GPU gets its own share of the data](https://github.com/aman1117/ml/blob/main/distributed/README.md#8-ddp-internals-and-real-processes-on-this-cpu)

---

## Relations and equivalence

**The question.** A web crawler has stored a billion addresses. Now it finds `HTTP://Example.com:80/a`. Is this a new page? The store already contains
`http://example.com/a`. That is another string, but the same page. How can the crawler notice it without comparing the new address with a billion old
ones?

**Small example.** Rewrite every address with three rules: small letters before the path, no `:80` (the standard port of http), nothing after `#`.

| Address found | Rewritten |
|---|---|
| `http://Example.com/a` | `http://example.com/a` |
| `HTTP://example.com:80/a` | `http://example.com/a` |
| `http://example.com/a#top` | `http://example.com/a` |
| `http://example.com/b` | `http://example.com/b` |
| `http://EXAMPLE.com/b` | `http://example.com/b` |

Five strings, but only two pages. The crawler stores the rewritten address, the **normal form**. The question "same page?" has become "same string?",
and a hash table answers that with one lookup. (A normal form can also have several parts. Two logins belong to the same account if company, login
service and user number are all equal. An equal email address is not enough.)

![Five addresses with two normal forms, and three servers where one link is broken](images/classes.svg)

**What to look at:** on the left, everything with the same normal form belongs together. On the right is a relation for which this can't work: 1
reaches 2 and 2 reaches 3, but 1 does not reach 3.

**In symbols.** A **relation** says for every pair whether the two belong together. Write $a \sim b$ and read "a is related to b". A relation is an
**equivalence** if three rules hold for all $a$, $b$ and $c$:

| Rule | In symbols | In words |
|---|---|---|
| reflexive | $a \sim a$ | everything is related to itself |
| symmetric | $a \sim b$ gives $b \sim a$ | the direction does not matter |
| transitive | $a \sim b$ and $b \sim c$ give $a \sim c$ | a chain connects its two ends |

Let $N(a)$ be the normal form of $a$. Then "same page" is the relation $a \sim b \iff N(a) = N(b)$, where $\iff$ is read "exactly when". It obeys the
three rules because "is equal to" does. Everything that is related to $a$ is the **class** of $a$. The example has two classes, with 3 and with 2
members.

**Why it is true** that an equivalence always cuts everything into separate classes, so that the classes are a
[partition](#sets-and-their-operations):

1. *Nothing is left out.* By the reflexive rule $a \sim a$, so $a$ is in its own class.
2. *Two classes never overlap a little.* Suppose the classes of $a$ and $b$ share an element $c$. Then $a \sim c$ and $b \sim c$. The symmetric rule
   turns the second one around: $c \sim b$. The transitive rule joins them: $a \sim b$. Now take any $x$ in the class of $b$, so $b \sim x$. Together
   with $a \sim b$, the transitive rule gives $a \sim x$. So $x$ is in the class of $a$ as well. In the same way everything in the class of $a$ is in
   the class of $b$. The two classes are one and the same.

So every element is in exactly one class. Choose one member of each class as its name, for example the smallest one, and you have a normal form.
Equivalence, partition and normal form are three descriptions of the same thing. That saves work: for $n$ addresses you need $n$ lookups and not
$n(n - 1)/2$ comparisons ([Counting links and pairs](../counting/README.md#counting-links-and-pairs)).

**Careful.** *"Every version works with the one before it, so all versions work together."* "Works with" is not transitive. Version 1 of a message has
the email address in field 3. Version 2 drops field 3. Version 3 uses field 3 for a phone number. Neighbours understand each other, but version 3
reads the email address in an old message as a phone number. More relations that look like an equivalence and are not:

| Relation | Broken rule | What happens |
|---|---|---|
| server $a$ reaches server $b$ | transitive | server 1 could not hear the leader and started one election after another, and the cluster accepted no writes (Cloudflare, 2020) |
| $a$ can read what $b$ wrote | symmetric | "new readers understand old data" and "old readers understand new data" are two different promises |
| $a$ and $b$ are similar, or near each other | transitive | many small steps lead far away |

**Relations as tables.** A relation is a set of pairs, so you can store it: the row (readme, viewer, carol) says that carol may see the document. Swap
the columns, and you have the **inverse relation**. "Document contains word" becomes "word is in documents", and that is a search index.

**Hiding in a class.** People whose published data look the same form a class. If every class has at least $k$ members, the data is **k-anonymous**:
nobody can tell you from at least $k - 1$ others. Example: to check your password against a list of a billion leaked ones, the client sends only the first 5
hexadecimal digits of its hash. There are $16^5 = 1{,}048{,}576$ possible beginnings, so each one fits about $10^9 / 1{,}048{,}576 \approx 954$ leaked
passwords. The limit of the idea: if all $k$ people in a class share the same secret, the secret is out anyway.

**Pictures.** A picture can be turned in 4 ways (by 0, 90, 180 or 270 degrees) and also mirrored: $4 \cdot 2 = 8$ versions of the same picture. Hash
all 8 and keep the smallest hash. That is a normal form which finds turned and mirrored copies.

**Your turn.** A metrics system receives the labels `{service="a", pod="b"}` and `{pod="b", service="a"}`. They mean the same series. Give a normal
form. And: is "the two towns are at most 10 km apart" an equivalence?

<details><summary>Answer</summary>

Sort the labels by name and write them in one fixed format. Then hash this text. For the towns: no. Put three towns in a line, 8 km from each one to
the next. The first is related to the second and the second to the third, but the first and the third are 16 km apart. The transitive rule is broken.

</details>

**Where it is used.**
[web crawler: rewrite an address before you look it up](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#62-url-dedup-normalization-the-bloom-filters-real-semantics-traps) ·
[metrics: sorted labels give one series one name](https://github.com/aman1117/system-design/blob/main/interviews/16-metrics-monitoring.md#4-data-model-and-storage-choice) ·
[api_design: compatible with the last version, but not with all](https://github.com/aman1117/system-design/blob/main/api_design/README.md#91-event-contracts-cloudevents-asyncapi-and-schema-registry-compatibility) ·
[consensus: 1 reaches 2, 2 reaches 3, 1 does not reach 3](https://github.com/aman1117/system-design/blob/main/consensus/README.md#outage-cloudflare-november-2020-a-half-failed-switch-and-etcd) ·
[security: check a password without sending it](https://github.com/aman1117/system-design/blob/main/security/README.md#14-abuse-at-the-edge-ddos-bots-and-credential-stuffing)

---

## Total orders

**The question.** An app shows posts three at a time, newest first. For the next page it sends the time of the last post it has shown, and the server
answers with older posts. Nobody adds or deletes anything. Still, one post is never shown. How can that happen?

**Small example.** Six posts, each with its time and its id: 10:05 (7), 10:04 (6), 10:04 (5), 10:04 (4), 10:03 (3), 10:02 (2).

- Page 1 shows the posts 7, 6 and 5. The last time is 10:04.
- Page 2 asks for "older than 10:04" and gets the posts 3 and 2.
- **Post 4 is lost.** Its time is exactly 10:04. It did not fit on page 1, and it is not older than 10:04. ("10:04 or older" is no way out: page 2
  would show 6, 5 and 4, its last time is 10:04 again, and so every page after it is the same.)

The time alone leaves ties. So compare pairs (time, id). The last post shown is (10:04, 5). After it come (10:04, 4), (10:03, 3) and (10:02, 2).
Nothing is lost and nothing comes twice.

![The same six posts with two kinds of cursor](images/lost_post.svg)

**What to look at:** a cursor that is only a time can't say on which side of the line post 4 belongs. A pair can.

**In symbols.** Compare the first entries. Only if they are equal, compare the second ones:

```math
(a, b) < (c, d) \iff a < c \;\text{ or }\; (a = c \text{ and } b < d)
```

So (10:04, 4) < (10:04, 5): the times are equal, and 4 < 5. Words in a dictionary are sorted like this, so it is called the **lexicographic order**.
It works for three or more entries too. C++ compares `std::pair`, `std::tuple` and `std::string` in this way.

An order is **total** if two rules hold: (1) of two different things, always exactly one comes first; (2) chains work: $x < y$ and $y < z$ give
$x < z$. (Nothing comes before itself, so $<$ is called a *strict* total order.)

**Why it is true** that pairs are in a total order if each of the two columns is:

1. *One always comes first.* Take two different pairs. If $a \ne c$, the first entries decide. If $a = c$, then $b \ne d$, because the pairs are
   different, and the second entries decide.
2. *Chains work.* Let $(a, b) < (c, d)$ and $(c, d) < (e, f)$. Then $a \le c \le e$. If $a < e$, the first entries decide and we are done. If $a = e$,
   then $c$ lies between two equal values, so $a = c = e$. Now both comparisons were decided by the second entries: $b < d$ and $d < f$, so $b < f$.
   Done.

Two posts never have the same id, so they never have the same pair. In a total order every other post comes either before the last one shown (you have
seen it) or after it (it is still to come). There is no third place where a post could get lost.

**Three consequences.**

- *An index can jump to the beginning of its key.* An index on (customer, day) is one long list in this order. All days of one customer stand next to
  each other. One day of all customers is spread over the whole list.
- *Keys with the same beginning stand together.* That is why Google's table of web pages
  [writes host names backwards](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#3-google-bigtable-on-gfs-and-colossus-an-lsm-tree-over-a-replicated-file-system):
  `com.cnn.www` and `com.cnn.edition` are neighbours, `www.cnn.com` and `edition.cnn.com` are not.
- *No ties, one result.* A list without ties can be sorted in only one way, so every machine gets the same result. A tokenizer that merges "the most
  frequent pair" needs a rule for equal counts: it takes the smallest $(-\text{count}, \text{pair})$. The minus sign puts the largest count first.

![A line through all pairs of customer and day, and the same line as an index](images/pairs_in_order.svg)

**What to look at:** the grey line visits all pairs in order. Customer 3 is one piece of it. Day 3 is cut into 5 pieces, so this index does not help
to find it.

**Careful.** *"File 10 comes after file 9."* Not as text. The first different character decides, and `'1' < '9'`, so `"10" < "9"`. Write numbers in
keys with leading zeros: `"09" < "10"`.

**One number per change.** Number all writes 1, 2, 3, … and you have the simplest total order. A cache accepts a value only if its version is larger
than the version it has, so an old value that arrives late can't replace a new one. Copies that apply the same changes in the order of their numbers
end in the same state. See [Monotone sequences and limits](../sequences_sums/README.md#monotone-sequences-and-limits).

**Two famous promises** of databases are about orders:

- **Serializable:** transactions that ran at the same time gave a result that they could also have given one after the other, in *some* order.
  Example: two transactions both read $x = 0$, and then each writes $x + 1$. The result is 1. One after the other gives 2, in both orders. No order
  explains the 1, so this run was not serializable. Three transactions have $3! = 6$ orders
  ([Orders: permutations and factorials](../counting/README.md#orders-permutations-and-factorials)).
- **Linearizable:** there is one order of all operations that explains every answer, *and* an operation that ended before another one began comes
  first. So whoever starts to read after a write has ended must see that write, or a newer one.

| Three more ideas | Example | Used in |
|---|---|---|
| there is always room between two numbers: if $a < b$, then $a < \frac{a + b}{2} < b$ | put a new layer between the layers 1 and 2 by giving it the place 1.5. (A `double` runs out after 52 insertions just behind 1, so real systems store longer fractions.) | [replication: Figma](https://github.com/aman1117/system-design/blob/main/replication/README.md#figma-multiplayer-without-ot) |
| order by urgency | repair the data with 1 copy left before the data with 2 copies left | [papers: the Google File System](https://github.com/aman1117/system-design/blob/main/papers/README.md#blob-storage) |
| count the pairs in the wrong order (inversions) to measure disorder | 1, 3, 2, 4 has 1 such pair of 6: 3 before 2 | [ticket queue: were people let in in order?](https://github.com/aman1117/system-design/blob/main/interviews/14-ticket-booking.md#10-observability-and-slos) |

**Your turn.** An index on (country, city) holds (IN, Pune), (DE, Ulm), (IN, Agra) and (DE, Bonn). Write it in order. Which of these can it find with
one jump: all of India; every city called Pune; all cities in India that start with P?

<details><summary>Answer</summary>

(DE, Bonn), (DE, Ulm), (IN, Agra), (IN, Pune). All of India: yes, it is one piece. Every Pune: no, the places are spread over all countries. India
with P: yes, one piece inside the piece of India.

</details>

**Where it is used.**
[api_design: a cursor that loses no rows](https://github.com/aman1117/system-design/blob/main/api_design/README.md#4-pagination-offset-vs-keyset-and-cursors-that-cant-lie) ·
[databases: what an index on two columns can find](https://github.com/aman1117/system-design/blob/main/databases/README.md#2-indexes-from-read-every-page-to-read-four-pages) ·
[tokenizer: a fixed rule for equal counts](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#3-the-bpe-training-algorithm) ·
[caching: refuse a value with an old version](https://github.com/aman1117/system-design/blob/main/caching/README.md#8-ttls-invalidation-and-the-consistency-races) ·
[consensus: which order does each model promise?](https://github.com/aman1117/system-design/blob/main/consensus/README.md#2-consistency-models-precisely)

---

## Partial orders and happens-before

**The question.** Two versions of the same shopping cart reach a server. One has the tag $[2, 0]$, the other $[1, 1]$. The tag counts how many changes
this version contains from each of two servers. Is one version just an old copy of the other, so that you may delete it? Or did two people change the
cart without knowing about each other? And what about $[1, 1]$ and $[2, 1]$?

**Small example.** Three servers A, B and C do things and send each other messages. Every event gets a **vector clock**: a list with one number per
server. Two rules:

1. For every event, add 1 to your own number.
2. A message carries the clock of its sender. Whoever receives it first takes the larger number in every place, and then follows rule 1.

![Nine events of three servers with their vector clocks](images/happened_before.svg)

**What to look at:** time runs to the right, and the arrows are messages. The event $b_2$ receives the message of $a_1$. The larger numbers of
$[0, 1, 0]$ and $[1, 0, 0]$ are $[1, 1, 0]$, plus 1 for B gives $[1, 2, 0]$. The light bands show $c_2$ and everything that happened before it.

Now decide for each pair: did the first event happen *before* the second one, *after* it, or neither? You may follow lines and arrows only in the
direction of time.

| Pair | Clocks |
|---|---|
| $a_1$ and $b_3$ | $[1, 0, 0]$ and $[1, 3, 0]$ |
| $a_2$ and $b_3$ | $[2, 0, 0]$ and $[1, 3, 0]$ |
| $b_1$ and $c_3$ | $[0, 1, 0]$ and $[1, 3, 3]$ |
| $c_1$ and $a_2$ | $[0, 0, 1]$ and $[2, 0, 0]$ |
| $a_3$ and $c_1$ | $[3, 3, 3]$ and $[0, 0, 1]$ |

<details><summary>Answers</summary>

Before ($a_1$, $b_2$, $b_3$). Neither: there is no way from $a_2$ to $b_3$ or back. Before ($b_1$, $b_2$, $b_3$, $c_2$, $c_3$). Neither. After.

Compare this with the clocks. If the first event came before, none of its numbers is larger. If neither came first, each clock is larger in at least one
place.

</details>

**In symbols.** $a \to b$ ("a happened before b") means that there is a way from $a$ to $b$ along the lines and the arrows. Clocks are compared entry
by entry:

```math
V \le W \iff V_i \le W_i \text{ for every } i \qquad\qquad a \to b \iff V(a) \le V(b) \text{ and } V(a) \ne V(b)
```

For $a_1$ and $b_3$: $1 \le 1$, $0 \le 3$ and $0 \le 0$, so $a_1 \to b_3$. If neither $a \to b$ nor $b \to a$, the events are **concurrent**: neither
can have influenced the other.

On clocks, $\le$ obeys three rules: $x \le x$; if $x \le y$ and $y \le x$, then $x = y$; and chains work ($x \le y$ and $y \le z$ give $x \le z$). An
order with these three rules is a **partial order**. The rules do not say that any two things can be compared, and here some pairs can't.

Back to the carts. $[2, 0]$ and $[1, 1]$ are each larger in one place, so the changes are concurrent: keep both and merge them. $[1, 1] \le [2, 1]$,
so the first one is old and can go. (A tag that counts only the changes of one stored value is called a **version vector**. It is compared in the same
way.)

**Why it is true** that comparing entry by entry is *exactly* "happened before".

*Step 1: a clock counts the past.* Let the past of $e$ be the event $e$ itself and everything that happened before it. Then the $i$-th number of the
clock, $V(e)_i$, is the number of events of server $i$ in the past of $e$. For $c_2$ the past is $a_1$; $b_1, b_2, b_3$; $c_1, c_2$, and the clock is
$[1, 3, 2]$. Why is that always so?

- The past contains the *first* events of every server, without a gap: if $b_3$ is in it, then so are $b_1$ and $b_2$, because they come before $b_3$.
  So "3 events of B" says exactly which three.
- An event without a message adds only itself to the past of the event before it on the same line: rule 1.
- An event with a message joins two pasts and adds itself. "The first event of B" and "the first 3 events of B" together are "the first 3 events of
  B": the larger number. That is rule 2.

So if the clocks were right up to now, the next one is right too. The first one is right (it counts itself). By
[induction](../logic_proof/README.md#induction) all of them are right.

*Step 2: smaller clock, smaller past.* By step 1, $V(a) \le V(b)$ says: for every server, the past of $b$ contains at least as many of its first
events as the past of $a$. "The first 2" is always contained in "the first 3", so the past of $a$ is a subset of the past of $b$.

*Step 3: both directions.*

- Let $a \to b$. Then $a$ and everything that happened before $a$ also happened before $b$. So the past of $a$ is a subset of the past of $b$, and
  $V(a) \le V(b)$. The clocks are not equal, because $b$ is in its own past but not in the past of $a$: no arrow goes back in time.
- Let $V(a) \le V(b)$ and $V(a) \ne V(b)$. Then the past of $a$ is a subset of the past of $b$. The event $a$ is in its own past, so it is in the past
  of $b$. And $a \ne b$, so $a \to b$. Done.

**A shortcut** from step 1: $a$ is event number $V(a)_i$ of its own server $i$. So $a \to b$ exactly when $V(a)_i \le V(b)_i$ for this *one* number
(and $a \ne b$).

**Careful.** *"One number per event would do: equal numbers mean 'neither'."* No. In the picture $c_1$ is concurrent with $a_1$ and also with $a_2$,
so all three would need the same number. But $a_1$ came before $a_2$, so these two need different ones. A timestamp is such a number. If the larger
timestamp wins, one of two independent changes silently disappears. With real clocks it is worse: if the clock of B is 5 ms behind, a change that B
made *after* reading the value of A can get the smaller time and lose.

**Snapshots.** To save the state of all servers, you must choose for each one which of its events are already included. Such a choice is a **cut**. It
is **consistent** if it contains no effect without its cause: with every event it also contains everything that happened before it. Stream processors
save their state along such cuts.

![A consistent cut and a cut that contains the arrival of a message but not its sending](images/cuts.svg)

**What to look at:** on the left a message has left but not arrived. That is possible (save it with the snapshot). On the right it has arrived but not
left. If you restart from there, it is sent and counted a second time. Each server can contribute 0 to 3 events, so there are $4 \cdot 4 \cdot 4 = 64$
cuts through this picture. Only 25 of them are consistent.

**More partial orders:**

| Order | Two things that can't be compared | Used in |
|---|---|---|
| entry by entry: a task fits on a machine if *every* resource is enough, and a stay can be sold if *every* night has a free room | free (10 CPUs, 160 GB) and wanted (16 CPUs, 8 GB): it does not fit, and it is not larger either | [cluster scheduler](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#61-multi-dimensional-bin-packing-and-scoring) |
| logs: "is the beginning of" | 1 2 3 and 1 2 4: two histories, neither continues the other | [GitHub, 2018](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#8-github-43-seconds-of-partition-24-hours-of-degradation-2018-10-21) |
| isolation levels: "forbids at least as much" | snapshot isolation and lock-based repeatable read: each allows an error that the other forbids | [databases: the names lie](https://github.com/aman1117/system-design/blob/main/databases/README.md#6-isolation-levels-in-real-databases-the-names-lie) |

Two words you will meet. The **maximal** elements are those with nothing above them. A store keeps exactly the maximal versions: from $[1, 0]$,
$[2, 0]$ and $[1, 1]$ it keeps the last two. And a **linear extension** puts all events in one line so that no arrow points back
([DAGs, topological order and the critical path](../graphs/README.md#dags-topological-order-and-the-critical-path)). A test for linearizability
searches for such a line that also explains every answer.

**Your turn.** Three versions of a document have the clocks $P = [3, 1, 0]$, $Q = [2, 1, 0]$ and $R = [2, 2, 1]$. Which ones must be kept? A person
reads what is left, merges it and saves the result through the first server. What is the clock of the new version?

<details><summary>Answer</summary>

$Q \le P$, so $Q$ is old and can go. $P$ and $R$ are concurrent ($3 > 2$, but $1 < 2$): keep both. The merged version takes the larger numbers,
$[3, 2, 1]$, and adds 1 for the first server: $[4, 2, 1]$. It is above $P$ and above $R$, so it replaces both everywhere.

</details>

**Where it is used.**
[replication: vector clocks, checked on 117,000 pairs](https://github.com/aman1117/system-design/blob/main/replication/README.md#9-time-and-order-physical-clocks-lamport-clocks-vector-clocks-hlc) ·
[replication: two versions of a shopping cart](https://github.com/aman1117/system-design/blob/main/replication/README.md#10-concurrent-writes-siblings-and-version-vectors) ·
[stream_processing: snapshots that count nothing twice](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#12-fault-tolerance-checkpoints-and-exactly-once) ·
[unique ids: a reply with a smaller id than its message](https://github.com/aman1117/system-design/blob/main/interviews/04-unique-id-generator.md#65-what-the-id-does-to-storage-and-ordering)

---

## Commutative, associative, idempotent

**The question.** Three workers have counted likes: 5, 3 and 2. Each one sends its number to a server, which adds them up. On the way three kinds of
accidents can happen. The messages change their order, some of them are added up on the way, or one is sent again because the answer got lost. Which
of the three makes the result wrong?

**Small example.** The right total is 10.

| What happens on the way | The server computes | Result |
|---|---|---|
| nothing | $5 + 3 + 2$ | 10 |
| another order | $5 + 2 + 3$ | 10 |
| 3 and 2 are added up on the way | $5 + (3 + 2)$ | 10 |
| the 3 arrives twice | $5 + 3 + 3 + 2$ | **13** |

Adding survives the first two accidents, but not the third. Other ways to count have other weak points. Let one worker send its running total 5, 8, 10
instead:

- The server keeps the *newest* message, the one that arrived last. A repeated 8 does no harm: 5, 8, 8, 10 gives 10. But in the order 5, 10, 8 the
  counter ends at 8.
- The server keeps the *larger* total. 5, 10, 8 gives 10, and 5, 8, 10, 8 gives 10. No accident can break it.

![Four operations, four accidents](images/faults.svg)

**What to look at:** each of the first three rows lacks exactly one of the three properties on the right, and each one breaks. Only the last row has
all three, and it survives everything. A surprise is the average: it is commutative, and still a swap changes the result. With more than two values,
swapping needs the associative rule too (step 2 below).

**In symbols.** Write $a \oplus b$ ("a combined with b") for any operation that makes one value out of two. In the table above it is $+$. (In other
books $\oplus$ often means XOR.)

| Property | Rule | Protects against |
|---|---|---|
| **commutative** | $a \oplus b = b \oplus a$ | another order |
| **associative** | $(a \oplus b) \oplus c = a \oplus (b \oplus c)$ | other groups: partial results |
| **idempotent** | $a \oplus a = a$ | the same thing twice |

For an action $f$ on some state $x$, idempotent means $f(f(x)) = f(x)$: "doing it twice is the same as doing it once". "Set the status to shipped" is
idempotent, "add 5" is not. Two actions commute if $f(g(x)) = g(f(x))$: "add 10" and "subtract 5" do, "set to 105" and "set to 95" do not. "Delete the
key" is idempotent and commutes with other deletes. That is why
[a cache entry is deleted after a write](https://github.com/aman1117/system-design/blob/main/caching/README.md#3-read-and-write-patterns-who-fills-the-cache-who-invalidates-it),
and not updated.

**Why it is true** that these small rules, about two or three values, are enough for a thousand messages:

1. *Groups.* The associative rule moves brackets until all of them start on the left:
   $a \oplus (b \oplus (c \oplus d)) = (a \oplus b) \oplus (c \oplus d) = ((a \oplus b) \oplus c) \oplus d$. This works for any length. Say the last
   operation is $X \oplus W$, and $W$ is a group. First bring $W$ itself into the form that reads from left to right. It then ends with one single value
   $d$, so $W = Y \oplus d$. The rule takes $d$ out: $X \oplus (Y \oplus d) = (X \oplus Y) \oplus d$. The group that is left, $Y$, is shorter. Go on like this
   until none is left. So every grouping gives the same as reading from left to right.
2. *Order.* You can turn any order into any other one by swapping neighbours again and again. This is what bubble sort does. To swap two neighbours,
   put them in brackets (step 1) and use the commutative rule. So every order gives the same.
3. *Repeats.* If a value arrives twice, bring the two copies next to each other (step 2), put them in brackets (step 1), and $a \oplus a = a$ removes
   one. Repeat until every value is there once.

So each rule lets the result forget something. With the associative rule it depends only on the *list* of values. With the commutative rule as well,
only on the *bag*: which values, and how often. With all three, only on the [set](#sets-and-their-operations) of values.

**Careful.** *"'Set the total to 8' is idempotent, so I can repeat it at any time."* Directly after the first time, yes. But a retry can be late: set
8, set 10, set 8 again, and the counter is back at 8. Step 3 needed all three rules. Setting a value is idempotent but not commutative. The repair:
send a version number with the value, and accept only a larger version. Now "the larger one wins", and that has all three properties.

**How to make an operation idempotent:**

| Recipe | Example | Why it works |
|---|---|---|
| send the result, not the change | "the status is shipped", "row 17 is now 40", not "+2" | $f(f(x)) = f(x)$, if nothing newer came in between |
| give every message an id (an *idempotency key*) and remember the ids | the count is the number of different ids | $S \cup \lbrace m \rbrace \cup \lbrace m \rbrace = S \cup \lbrace m \rbrace$ |
| number the versions, accept only newer ones | accept if $v > v_{\text{stored}}$ | the maximum forgets order and repeats |
| one number per sender, keep the larger one | the counter of the [next lesson](#merges-that-always-agree) | the maximum again |

If no answer comes back, the sender can't know whether the message or the answer was lost, so it must send again. That is why a network can promise
"at least once", but not "exactly once". With an idempotent effect, "at least once" looks the same as "exactly once". Corrections work like this too.
If 50 partitions have moved, a client with an old map that asks for all of them
[pays exactly 50 redirects](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#7-request-routing-how-a-request-finds-its-partition):
the first question about a partition repairs its entry, and asking again changes nothing.

**Folds and monoids.** Combining a list from left to right, starting with some value $e$, is called a **fold**. If the operation is associative and
$e$ changes nothing ($e \oplus a = a \oplus e = a$), the operation together with $e$ is a **monoid**: adding with 0, the maximum with $-\infty$, the
union with $\emptyset$, joining texts with `""`. Then every machine can fold its own part, even an empty one, and the parts are combined later. In
C++, `std::accumulate` always goes from left to right. [`std::reduce`](https://en.cppreference.com/w/cpp/algorithm/reduce) may group and reorder as it
likes, so it needs an associative and commutative operation.

An average is not associative: $(4, 8)$ first and then 3 gives 4.5, $(8, 3)$ first gives 4.75, and the truth is 5. Carry the pair (sum, count)
instead: $(12, 2) \oplus (3, 1) = (15, 3)$, and divide at the very end. Histograms can be merged in the same way, bucket by bucket. For a median or a
[p99](../averages_tails/README.md#percentiles-and-tail-latency) there is no such trick: 1, 2, 9 and 0, 2, 3 have the same median 2, but together with
a 10 their medians are 5.5 and 2.5.

Sketches of the parts of a data set can be merged too, and the third property tells you how careful you must be.
[Bloom filters](../sketches/README.md#bloom-filters) are merged with "or" and
[HyperLogLogs](../sketches/README.md#counting-distinct-things-hyperloglog) with the maximum, so merging the same part twice changes nothing.
[Count-Min sketches](../sketches/README.md#counting-frequencies-count-min-and-heavy-hitters) are added, so every part
[may be merged only once](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#12-choosing-a-sketch-in-an-interview).

**Three more words:**

- *Distributive:* $a(b + c) = ab + ac$. Read backwards it says that a common factor needs only one multiplication:
  $s x_1 + s x_2 + s x_3 = s (x_1 + x_2 + x_3)$. It also solves $2T^2 d = 12 T d^2$: take the common factor $2Td$ out of both sides, and $T = 6d$ is
  left.
- *No way back:* from a sum you can subtract an old part. From a maximum you can't: 7 can be $\max(7, 5)$ or $\max(7, 6)$. So a sliding window that
  uses a maximum must keep its pieces.
- *Additive:* $f(x + y) = f(x) + f(y)$. The increase of a counter is not additive if counters can restart. One goes from 90 to 100, the other one
  restarts and goes from 95 to 5: increases of 10 and 5. Their sum goes from 185 to 105 and looks like one restart with an increase of 105. So
  [take the increase of each counter first](https://github.com/aman1117/system-design/blob/main/observability/README.md#3-metric-types-and-the-math-they-allow)
  and add afterwards.

**Your turn.** Which of the three properties does each operation have: the minimum, subtraction, joining two texts, XOR? And what happens if a message
arrives twice at a receiver that uses XOR?

<details><summary>Answer</summary>

| Operation | Commutative | Associative | Idempotent |
|---|---|---|---|
| minimum | yes | yes | yes |
| subtraction | no: $5 - 3 \ne 3 - 5$ | no: $(5 - 3) - 2 = 0$, $5 - (3 - 2) = 4$ | no: $5 - 5 = 0$ |
| joining texts | no: `"ab"` is not `"ba"` | yes | no: `"aa"` is not `"a"` |
| XOR | yes | yes | no: 5 XOR 5 is 0 |

With XOR the second copy cancels the first one, as if the message had never come ([XOR and parity](../number_theory/README.md#xor-and-parity)).

</details>

**Where it is used.**
[api_design: a payment that is sent twice](https://github.com/aman1117/system-design/blob/main/api_design/README.md#3-idempotency-keys-making-retry-the-post-safe) ·
[messaging: what "exactly once" really means](https://github.com/aman1117/system-design/blob/main/messaging/README.md#8-delivery-semantics-at-most-once-at-least-once-exactly-once) ·
[stream_processing: which results a mapper may combine](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#2-mapreduce-map-shuffle-reduce) ·
[agents: which tool calls may be repeated](https://github.com/aman1117/ml/blob/main/agents/README.md#4-designing-tools-the-agent-computer-interface) ·
[leaderboard: write the new total, never an increment](https://github.com/aman1117/system-design/blob/main/interviews/21-leaderboard.md#64-correctness-idempotency-ordering-rebuild)

---

## Merges that always agree

**The question.** Three data centres count the likes of one post. Each one counts its own users and tells the others from time to time. Messages come
late, come twice, or arrive through the third one. There is no leader. Still, all three must end with the same, exact total. What should they send,
and what should the receiver do with it?

**Small example.** Adding what arrives fails, as you have seen. So keep one number per data centre, as a list [A, B, C]. Each one increases only its
own number and sends the whole list. The receiver takes the larger number in every place. Watch C, which has counted 2 likes itself:

| What arrives at C | C's list | Total |
|---|---|---|
| nothing yet | $[0, 0, 2]$ | 2 |
| $[4, 0, 0]$ from A | $[4, 0, 2]$ | 6 |
| $[5, 3, 0]$ from A, which has heard from B | $[5, 3, 2]$ | 10 |
| $[4, 0, 0]$ again, late | $[5, 3, 2]$ | 10 |

The order does not matter, and a repeated message changes nothing.

**In symbols.** Merging is written $x \sqcup y$ and read "x join y". In a partial order, the **join** of $x$ and $y$ is their **least upper bound**.
It has two properties:

- It is above both: $x \le x \sqcup y$ and $y \le x \sqcup y$. ("Nothing is lost.")
- It is the lowest such thing: if $x \le z$ and $y \le z$, then $x \sqcup y \le z$. ("Nothing is invented.")

For numbers the join is the larger one, for sets it is the union, and for lists it is the larger number in every place:
$[4, 0, 2] \sqcup [5, 3, 0] = [5, 3, 2]$. (Why? A list above both needs at least 5, 3 and 2 in the three places, and $[5, 3, 2]$ has no more than
that.) A partial order in which any two things have a join is called a **join semilattice**. (In this lesson "above" and "below" include "equal".)

![The join of two lists as a corner, and three copies that end with the same total](images/join.svg)

**What to look at:** on the left, "above" means at least as large in both places: to the right and up. Everything above both points fills a corner
region, and the join is its lowest point. On the right, many messages come twice and some are lost. The blue copies all end at the true 75.
The red ones add what arrives and end at 62, 81 and 94.

**Why it is true** that the copies agree.

*Part 1: a join is commutative, associative and idempotent.* The definition only asks *which* things lie below, not in what order or how often you
name them. "Above $x$ and $y$" is the same as "above $y$ and $x$": commutative. The lowest thing above $x$ and $x$ is $x$: idempotent. And by the two
properties, $z$ is above $x \sqcup y$ exactly when it is above $x$ and above $y$. So $(a \sqcup b) \sqcup c$ and $a \sqcup (b \sqcup c)$ are both the
lowest thing above all of $a$, $b$ and $c$. There is only one such thing, because two of them would each be below the other. So they are equal:
associative.

*Part 2: a copy that has heard from everybody holds the right list.* Take the list of each data centre right after its last own like (or its first list,
all 0, if it never had one), and let $F$ be the join of these lists. Here $F = [5, 3, 2]$. This is the true list: only A changes the first place, so
nobody ever has more there than A itself after its last like, and that is the number of all likes of A. The same holds for B and C.

- **Every list is always below** $F$. At the start all lists are 0. The list of a data centre only goes up, so after each of its own likes it is below
  its last own list, and that one is below $F$. And if two lists are below $F$, then so is their join, because it is the *lowest* thing above them.
- **A copy that has received the last list of every data centre**, directly or through others, is above all of them. So it is above $F$, again because
  $F$ is the lowest such thing.
- Below $F$ and above $F$ means equal to $F$. Done.

We used only one fact about counting: every change moves the list *up*. So any data can be merged like this if you find a way to store it that only
grows. Types that are built in this way are called **CRDTs** (conflict-free replicated data types).

| You want | Store | Merge | Read |
|---|---|---|---|
| "read up to message 1042" | the number | the larger one | the number |
| a counter that only grows (G-counter) | one number per copy | the larger one in every place | the sum |
| a counter that goes up and down (PN-counter) | two such lists: plus and minus | both | the difference of the sums |
| a set you only add to | the set | the union | the set |
| a set with removals (OR-set) | every addition gets its own tag; keep all tags and all removed tags | two unions | a thing is in if one of its tags is not removed |
| one value, the newest wins (LWW register) | (time, copy, value) | the larger pair (time, copy) | the value; a concurrent change is lost |

**The other direction** is true as well. If an operation has the three properties, call $x \le y$ when $x \sqcup y = y$ ("y already contains x").
Idempotent gives $x \le x$. Commutative says that two different things can't both be below each other. Associative makes chains work. So this is a
partial order, and the operation is its join. So three small rules tell you whether your merge function is a join. (And make sure that every local
change moves the state up.)

<details><summary>The five short calculations</summary>

- $x \le x$, because $x \sqcup x = x$ (idempotent).
- If $x \le y$ and $y \le x$, then $y = x \sqcup y = y \sqcup x = x$ (commutative).
- If $x \le y$ and $y \le z$, then $x \sqcup z = x \sqcup (y \sqcup z) = (x \sqcup y) \sqcup z = y \sqcup z = z$, so $x \le z$ (associative).
- $x \sqcup y$ is above $x$: $x \sqcup (x \sqcup y) = (x \sqcup x) \sqcup y = x \sqcup y$. Swap $x$ and $y$, and the same line shows that it is above
  $y$.
- It is the lowest such thing. Let $z$ be above both. Then $(x \sqcup y) \sqcup z = x \sqcup (y \sqcup z) = x \sqcup z = z$, so $x \sqcup y \le z$.

</details>

**Careful.** Two wrong ideas:

- *"I delete the item from the set, and the union does the rest."* You have {book, mug} and delete the mug. Then an old copy {book, mug} arrives, and
  the mug is back. Deleting moves the state *down*. Store the deletion as something new that is added: "the mug with tag 7 was removed".
- *"All copies agree, so the result is allowed."* One item is left, and two shops each sell it. The copies will agree perfectly that $-1$ items are
  left. A rule about all copies together needs somebody who decides.

**Growing up to a fixed point.** The group *eng* contains ann and everybody in *sre*. The group *sre* contains carol and everybody in *eng*. Who is in
*eng*? The two rules use each other. Start with empty groups and apply both rules again and again:

| Round | eng | sre |
|---|---|---|
| 0 | nobody | nobody |
| 1 | ann | carol |
| 2 | ann, carol | carol, ann |
| 3 | no change | no change |

A state that the rules don't change is a **fixed point**. The rounds must end, because the groups only grow and there are only so many people. There
are other fixed points: put mallory into both groups, and both rules are satisfied. But nobody ever gave mallory access. Our result is the **least**
fixed point: the empty start lies inside every fixed point, and the rules are **monotone** (more people in, never fewer people out), so every round
stays inside every fixed point. See [Reachability and cycles](../graphs/README.md#reachability-and-cycles).

**When there is no join: text.** Two people edit "cat" at the same time. One types s at place 3 (after 3 letters), the other types b at place 0. Do
both exactly as typed. First s, then b: "cats", then "bcats". First b, then s at place 3: "bcat", then "bcast". Two different texts! The second edit
must be adjusted to the first one: once the b is there, the s belongs at place 4. "a, then b adjusted to a" must give the same text as "b, then a
adjusted to b". This rule is called **TP1** ("transformation property 1"). Drawn with arrows it is a square in which both ways end in the same corner,
a **commuting diagram**.

**Your turn.** Copy 1 has the list $[7, 2, 0]$ and copy 2 has $[5, 4, 1]$. What is the merged list, and what is the total? What total do you get if
you add the lists instead? Is one of the two just an old version of the other?

<details><summary>Answer</summary>

$[7, 4, 1]$ with the total 12. Adding would give $[12, 6, 1]$ and the total 19: the likes that both copies knew are counted twice. Neither is old:
$7 > 5$, but $2 < 4$. They are concurrent, and the join is above both.

</details>

**Where it is used.**
[replication: types that merge by themselves](https://github.com/aman1117/system-design/blob/main/replication/README.md#11-crdts-replicas-that-converge-by-construction) ·
[chat: "read up to" on several devices](https://github.com/aman1117/system-design/blob/main/interviews/06-chat-system.md#63-delivery-guarantees-offline-users-and-multi-device-sync) ·
[architecture: copy live data while it changes](https://github.com/aman1117/system-design/blob/main/architecture/README.md#12-migrations-strangler-fig-expandcontract-and-dual-writes-vs-cdc) ·
[security: groups that contain each other](https://github.com/aman1117/system-design/blob/main/security/README.md#8-zanzibar-from-scratch-relation-tuples-rewrites-check-and-expand) ·
[collaborative editor: two people type at once](https://github.com/aman1117/system-design/blob/main/interviews/20-collaborative-editor.md#5-high-level-design)

---

## Overlapping intervals

**The question.** A flat is booked from the 12th to the 15th. A new guest asks for the 14th to the 16th. The two stays clash. There are 13 ways in
which two intervals can lie relative to each other: before, touching, inside, equal and so on. How many `if`s do you need to test for a clash? Guess
first.

**Small example.** The old stay is $[12, 15)$: the nights of the 12th, 13th and 14th. The guest leaves on the 15th, so the end does not count.

| New stay | Clash? | Why |
|---|---|---|
| $[10, 12)$ | no | it ends when the old one starts |
| $[15, 17)$ | no | it starts when the old one ends |
| $[14, 16)$ | yes | both need the night of the 14th |
| $[13, 14)$ | yes | it lies inside |
| $[11, 20)$ | yes | it covers the old stay |

There are only two ways *not* to clash: the new stay is over when the old one starts, or it starts when the old one is over. So one line of code is
enough.

**In symbols.** For two stays $[a_1, a_2)$ and $[b_1, b_2)$ that are not empty:

```math
\text{they overlap} \iff a_1 < b_2 \text{ and } b_1 < a_2 \qquad\qquad \text{common part} = [\max(a_1, b_1),\, \min(a_2, b_2))
```

"Each one starts before the other one ends." For $[12, 15)$ and $[14, 16)$: $12 < 16$ and $14 < 15$, so they overlap. The common part is $[14, 15)$,
one night. If the end of the common part is not larger than its start, there is no common part.

![All 13 positions of two intervals](images/overlaps.svg)

**What to look at:** only 4 of the 13 positions have no clash, and in all of them one stay is over when the other one starts. It is easier to describe
these four and turn the answer around.

**Why it is true.**

- **If they share a night** $x$, **the test says yes.** From $a_1 \le x < b_2$ follows $a_1 < b_2$. From $b_1 \le x < a_2$ follows $b_1 < a_2$.
- **If the test says yes, they share a night.** Take the later start $x = \max(a_1, b_1)$. Both $a_1$ and $b_1$ are smaller than $a_2$: the first
  because the stay is not empty, the second by the test. In the same way both are smaller than $b_2$. So $x < a_2$ and $x < b_2$, and $x$ is not
  before either start. The night $x$ is in both stays.

So no case can be missing, although we never listed the 13 positions. By [De Morgan's rule](../logic_proof/README.md#and-or-not-if-then) you can also
read the test as the opposite of the two cases without a clash: "not ($a_2 \le b_1$ or $b_2 \le a_1$)" is the same as $b_1 < a_2$ and $a_1 < b_2$.

**Which sign?** Half-open intervals $[\text{start}, \text{end})$ fit together without a gap and without an overlap, and their length is simply end
minus start. That is why code uses them for bookings, byte ranges and windows. But the smallest and the largest value in a file are both *in* the
file, so $[\min, \max]$ is closed. Closed intervals overlap even if they share only an end point, so there the test uses $\le$.

**Skipping files.** A table is stored in many files, and each file knows its smallest and largest value. A query for all values from $u$ to $v$ opens
a file only if $\min \le v$ and $\max \ge u$. This never loses a row: if the file contains a value $x$ that matches, then $\min \le x \le v$ and
$\max \ge x \ge u$, so the test says yes. It is one-sided, like a [Bloom filter](../sketches/README.md#bloom-filters): "no" is certain, "yes" means
"look inside". For a single key $k$ the test is $\min \le k \le \max$. A database that keeps its rows in many files also uses it to decide
[when it may forget that a key was deleted](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#7-compaction-leveled-vs-tiered-and-the-life-of-a-tombstone).

![Files of a sorted and of an unsorted table](images/skip_files.svg)

**What to look at:** the same rows and the same query on both sides. In sorted files the intervals are short and 3 files are enough. In random order
almost every file contains small and large values, and nothing can be skipped. Try `./run sets_orders/skip_files --mess 50`.

**Careful.** *"The one-line test always works."* Not for empty intervals. $[13, 13)$ is a stay of zero nights and clashes with nobody, but $12 < 13$
and $13 < 15$. Check start < end first.

**Many intervals.** To find out whether any two of $n$ bookings clash, sort them by their start and compare only neighbours. Why is that enough? If no
neighbours clash, each stay is over when the next one starts, and all later ones start even later. The same pass joins intervals that overlap, for
example clicks with a pause limit of 30 minutes into one visit. (For joining, compare with the latest end so far, and not only with the neighbour: in
$[0, 10)$, $[1, 2)$, $[5, 6)$ the last two are neighbours without a clash, but the first one covers both.)

| More uses of intervals | Example | Used in |
|---|---|---|
| which blocks does a range touch? | blocks of 4 MB, counted from 0, and the bytes from 6 to 14 MB: the blocks 1, 2 and 3 | [blob_storage: range requests](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#15-in-front-of-the-blobs-cdn-range-requests-and-video) |
| cover a long interval with large ready-made pieces | 7 days up to 14:25 = 6 days + 23 hours + 60 minutes: 89 pieces, not 10,080 minutes | [probabilistic: question 19](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#16-interview-check) |
| a clock that is only sure within ± ε | two times are certainly in order only if their intervals do not overlap, so a commit waits about 2ε | [replication: TrueTime](https://github.com/aman1117/system-design/blob/main/replication/README.md#9-time-and-order-physical-clocks-lamport-clocks-vector-clocks-hlc) |
| cut points divide a line into pieces | readers use the snapshots 10 and 20. Of the versions 4, 7, 12 and 25 they can see only the newest one in $(0, 10]$, in $(10, 20]$ and after 20. Version 4 can go | [storage_engines: old versions](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#snapshots-and-sequence-numbers-mvcc-on-an-lsm-tree) |
| moving the borders of a partition | thirds become 50/25/25: the users in $[1/3, 1/2)$ and $[2/3, 3/4)$ change, $1/6 + 1/12 = 25$% | [feature flags](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#61-evaluation-semantics-and-deterministic-bucketing) |
| one guest needs one unbroken interval | three free nights in three different rooms are no stay | [hotel](https://github.com/aman1117/system-design/blob/main/interviews/26-hotel-reservation.md#61-modelling-multi-night-inventory) |
| longest common beginning of two lists | leader 1 2 3 4, follower 1 2 5: cut the follower after 2 | [message queue](https://github.com/aman1117/system-design/blob/main/interviews/15-distributed-message-queue.md#62-replication-isr-acks-high-watermark-leader-epochs) |

**Your turn.** A query asks for $20 \le x \le 30$. Four files have the smallest and largest values (1, 19), (18, 22), (25, 60) and (31, 40). Which
ones must be opened? And must a file with (10, 90) contain a match?

<details><summary>Answer</summary>

(1, 19): $19 < 20$, skip. (18, 22): $18 \le 30$ and $22 \ge 20$, open. (25, 60): open. (31, 40): $31 > 30$, skip. The file with (10, 90) must be
opened, but it may contain only 10 and 90. The test never misses a match, but it can open a file for nothing.

</details>

**Where it is used.**
[databases: a rule that forbids double bookings](https://github.com/aman1117/system-design/blob/main/databases/README.md#10-contention-who-waits-who-aborts-who-lies) ·
[stream_processing: read fewer files](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#64-reading-less-data-skipping-z-order-and-joins) ·
[stream_processing: when two visits become one](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#8-windows-tumbling-sliding-session) ·
[messaging: two workers with the same message](https://github.com/aman1117/system-design/blob/main/messaging/README.md#3-queue-semantics-ack-visibility-timeout-redelivery-dlq) ·
[rag: does a chunk cover half of the evidence?](https://github.com/aman1117/ml/blob/main/rag/README.md#3-an-eval-set-before-anything-else)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "Both sides have 5 entries, so they agree." | $\lbrace 1, 2 \rbrace$ and $\lbrace 2, 3 \rbrace$ have the same size. | Compare the two differences. Both must be empty. |
| "Unique users per hour add up to unique users per day." | Somebody who comes in two hours is counted twice. | Merge the sets (or sketches of them), then count. |
| "Similar things form groups." | "Similar" is not transitive. | Only an equivalence gives clean classes. Use a normal form. |
| "Sort by time and remember the last time." | Rows with the same time get lost. | Sort by (time, id): a total order. |
| "The smaller timestamp came first." | One number can't say "neither". | Compare vector clocks entry by entry. |
| "It is idempotent, so a late retry is safe." | Set 8, set 10, set 8 again. | A version number, or an operation with all three properties. |
| "Average the averages of the parts." | The average is not associative. | Carry (sum, count) and divide at the end. |
| "All copies agree, so the value is allowed." | Two shops sell the last item. | Rules about all copies need one place that decides. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* Two versions have the clocks $[3, 1, 4]$ and $[3, 2, 4]$. Entry by entry: $3 \le 3$, $1 \le 2$, $4 \le 4$, and the
clocks are not equal. So the first version …

<details><summary>Answer</summary>

… happened before the second one. It is an old version, and it can be deleted.

</details>

**2.** *(Finish the last two steps.)* A query asks for $250 \le x \le 300$. The first file has the values from 100 to 240: $240 < 250$, so skip it.
The second one has 235 to 260, so … . The third one has 290 to 400, so … .

<details><summary>Answer</summary>

Second: $235 \le 300$ and $260 \ge 250$, open it. Third: $290 \le 300$ and $400 \ge 250$, open it.

</details>

**3.** Every night a job adds yesterday's clicks to a total, and it merges yesterday's HyperLogLog registers into the registers of the month by
keeping the larger value. One night the job crashes at the end and runs a second time. Which of the two results is wrong? How do you repair it?

<details><summary>Answer</summary>

The total is wrong: adding is not idempotent, so one day counts twice. The registers are right: the maximum is idempotent. Repair: store one row per
day and *write* the clicks of that day into it. The month is the sum of the rows. Running the job twice writes the same row twice.

</details>

**4.** Two transactions with 3 steps each run at the same time. In how many ways can their steps mix? To test for serializability, you compare the
result of a mixture with the results of running the transactions one after the other, in every order. How many orders are there for 2 transactions,
and how many for 4?

<details><summary>Answer</summary>

Choose which 3 of the 6 places belong to the first transaction: $\binom{6}{3} = 20$ mixtures
([Choices: combinations](../counting/README.md#choices-combinations)). Two transactions have $2! = 2$ orders, four have $4! = 24$.

</details>

**5.** A colleague tests half-open bookings for a clash with `!(a2 < b1 || b2 < a1)`. A guest who arrives on the day when the other one leaves gets a
refusal. Find the mistake.

<details><summary>Answer</summary>

There is no clash if $a_2 \le b_1$ or $b_2 \le a_1$: "ends at the same moment as the other one starts" is fine. The code uses `<` and calls this case
a clash. By [De Morgan](../logic_proof/README.md#and-or-not-if-then) the opposite of the right condition is $b_1 < a_2$ and $a_1 < b_2$.

</details>

**6.** Two copies merge values with "keep mine, unless the other one has a larger timestamp". Both have a value with the timestamp 100, but the values
are different. What happens, and which property is missing?

<details><summary>Answer</summary>

Each copy keeps its own value, for ever. The merge is not commutative: with equal timestamps, $x \oplus y = x$ but $y \oplus x = y$. Break the tie
with a fixed rule: compare (timestamp, copy number). That is a total order, so "the larger one" is always the same one.

</details>

**7.** A new feature is on for users whose hash falls into $[0, 0.10)$. Tomorrow it will be $[0, 0.25)$. How many percent of the users lose the
feature, and how many get it? What if somebody types $[0.50, 0.75)$ instead?

<details><summary>Answer</summary>

$[0, 0.10) \subseteq [0, 0.25)$, so nobody loses it, and 15% get it. The interval $[0.50, 0.75)$ does not overlap with $[0, 0.10)$: all 10% who have
the feature lose it, and 25% get it.

</details>

**8.** Five shards each report how many *different* users searched for "rain" today. May you add the five numbers? The answer depends on how the data
is divided. Explain.

<details><summary>Answer</summary>

If the shards are divided by user, yes: every user is in exactly one shard, so the five sets have no element in common. If they are divided by
document or by time, the same user can be in several shards, and the sum is too large. Then you need the union.

</details>

**9.** A consumer has finished the messages 40, 41, 43, 44 and 46. Up to where may it report "done"? It crashes right after that. Which finished
messages come again, and what must be true for them?

<details><summary>Answer</summary>

The smallest missing number is 42, so it may report "everything before 42". After the restart 43, 44 and 46 come a second time. Their effect must be
idempotent, for example by remembering their ids.

</details>

**10.** *(Explain it.)* A friend says: "My endpoint runs `SET balance = 17`. That is idempotent, so I need no idempotency key." Answer in three
sentences.

<details><summary>One possible answer</summary>

The statement is idempotent, but repeating it is harmless only if nothing else happened between the two copies of the request. If another request sets
the balance to 30 first, a late retry puts it back to 17 and destroys the newer change. So send a version (or a key), and let the server refuse a
request that it has already done or that is older than what it has.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What does "idempotent" mean? Is a second DELETE that answers 404 still idempotent?</summary>

Doing it twice has the same effect as doing it once: $f(f(x)) = f(x)$. It is about the state of the server, not about the answer. After one or two
DELETEs the thing is gone, so yes, DELETE is idempotent even if the second answer is 404. Creating something with POST is not: two requests make two
things, unless they carry the same idempotency key.

</details>

<details><summary>2. Which three properties make a merge safe on a bad network, and what does each one protect against?</summary>

Commutative: messages in another order. Associative: other groups, for example partial results or a detour through another server. Idempotent: the
same message twice. Together the result depends only on the *set* of updates that arrived. Adding lacks the third one, "the last one wins" by arrival
lacks the first, averaging lacks the second. The maximum and the union have all three.

</details>

<details><summary>3. How do you see from two vector clocks that two writes are in conflict? Why is that exact?</summary>

Compare entry by entry. If no entry of $V$ is larger, $V$ is older or equal. If each clock is larger in some place, the writes are concurrent. It is
exact because a clock counts the past: entry $i$ says how many of the first events of server $i$ this event knows. "No entry is larger" means that one
past lies inside the other. And since an event is in its own past, it then happened before the other one.

</details>

<details><summary>4. Your list API uses "created_at < last_seen" as its cursor. What is the bug?</summary>

Rows with the same `created_at` as the last row of a page are never shown if they did not fit on it. The order has ties, so it is not total. Sort by
(created_at, id), send both in the cursor, and compare the pair. The index needs both columns too.

</details>

<details><summary>5. You have an index on (tenant, created_at). Which queries does it make fast?</summary>

Those that fix the tenant, with or without a range of `created_at`: their rows are one piece of the index. "All rows of yesterday for all tenants" is
spread over the whole index. It needs an index that begins with `created_at`.

</details>

<details><summary>6. How do you get "exactly once" when the network can only promise "at least once"?</summary>

Make the effect idempotent, so that a repeat changes nothing. Either the operation is so by nature (set a value, insert into a set), or you give each
request a unique id and store the id in the same transaction as the effect. If requests can also overtake each other, add a version and refuse older
ones.

</details>

<details><summary>7. Why can sketches of 1,440 minutes be merged into one day, but p99 values can't be averaged?</summary>

The registers of a HyperLogLog are merged with the maximum, which is commutative, associative and idempotent, and the merged sketch is exactly the
sketch of all the data together. The p99 is one position in a sorted list. Two such positions don't tell you the position in the combined list. Merge
histograms or quantile sketches, and take the percentile at the end.

</details>

<details><summary>8. When would you not use a CRDT?</summary>

When a rule spans several copies: "the balance is never negative", "this name exists once", "at most 100 seats". Each copy can accept a change that is
fine on its own, and the merge breaks the rule. Such decisions need one order of all requests: a leader or consensus. Also when the extra data (one
entry per copy, marks for deleted things) costs too much.

</details>

<details><summary>9. Write a test for two bookings that clash. How do you know that you forgot no case?</summary>

`a.start < b.end && b.start < a.end` for half-open intervals that are not empty. There are only two ways not to clash: one ends before the other
starts, or the other way round. The test is the opposite of "one of these two". If it says yes, the later of the two starts is a moment that lies in
both.

</details>

## Resources

- [Martin Kleppmann: Logical time](https://www.youtube.com/watch?v=x-D8iFU1d-o): Lamport clocks and vector clocks, a lecture of the University of
  Cambridge. Section 4.1 of the [lecture notes](https://www.cl.cam.ac.uk/teaching/2122/ConcDisSys/dist-sys-notes.pdf) also explains a clock as a set
  of past events.
- [Leslie Lamport: Time, Clocks, and the Ordering of Events in a Distributed System](https://lamport.azurewebsites.net/pubs/time-clocks.pdf) (1978):
  the paper that defined "happened before". The first four pages are enough.
- [Use The Index, Luke: concatenated indexes](https://use-the-index-luke.com/sql/where-clause/the-equals-operator/concatenated-keys): the
  lexicographic order at work in a database, compared with a telephone book.
- [Jepsen: consistency models](https://jepsen.io/consistency/models): a map of the promises that databases make. It is a picture of a partial order.
- [crdt.tech](https://crdt.tech/): what CRDTs are, with papers and libraries.
- Next in this repo: [Graphs](../graphs/README.md), then [How fast is it? Counting work](../complexity/README.md).
