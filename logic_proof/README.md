# Logic and proof

Both repos make strong promises: "at most one leader per term", "no acknowledged write is lost", "this lock is safe". Each of these sentences speaks
about *every* case, also about the cases that nobody has tried. A test can't show that. A proof can.

**What is a proof?** A chain of small steps. Every step is either an assumption that is written down, or it follows from the steps before by a rule that you can
check yourself. You don't have to trust anybody. Here is a complete one.

> **Claim.** The hit ratio of a cache falls from 99% to 98% and the traffic stays the same. Then the database gets twice as many reads.
>
> 1. Take any number of reads above 0 and call it $R$. Before, 1% of them were misses. Now it is 2%. So the misses grew from $0.01 \cdot R$ to
>    $0.02 \cdot R$.
> 2. Every miss is one read of the database, a hit is none, and nobody else reads the database. (This is an assumption about the system.)
> 3. $0.02 \cdot R$ divided by $0.01 \cdot R$ is 2. The $R$ cancels, so the answer is 2 for every $R$.

Look at what makes this a proof. It holds for *any* number of reads, because we never chose one. Every step has a reason. And it names its assumption: if
other programs read the database too, step 2 is wrong, and then the answer is less than 2. When you read a proof, ask two questions at every line:
**why?** and **for which cases?** The lessons below give you the tools for claims that are harder than this one.

Some words that you will meet: *let* gives a name to something. *Suppose* adds an assumption for a while. *So*, *hence* and *therefore* mark the next
step. The sign ∎ marks the end of a proof.

**After this module** you can read every proof in this repo and say which tool it uses, write a short proof yourself, and say what a passing test
shows and what it does not show.

**Before you start:** you need the signs $\le$ ("at most") and $\ge$ ("at least") from
[Approximately, much less, proportional](../notation/README.md#approximately-much-less-proportional), and the idea that you can count all orders of
some steps ([Orders: permutations and factorials](../counting/README.md#orders-permutations-and-factorials)). Quick test: "at most 5" and "less than
5" differ for exactly one whole number. If you know which one, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [And, or, not, if-then](#and-or-not-if-then) | All bits of a key are set. Was the key added? |
| [For all, there exists](#for-all-there-exists) | Every write is on two machines. Is there a machine that has every write? |
| [Proof by cases and by checking everything](#proof-by-cases-and-by-checking-everything) | Can a cache keep an old value for ever? |
| [Proof by contradiction](#proof-by-contradiction) | Why can't there be two leaders in one term? |
| [Induction](#induction) | Do 1,000 small moves of data keep the load even? |
| [Invariants](#invariants) | How can a lock be safe for any number of threads? |
| ★ [Bounds](#bounds) | How many requests can get through a rate limit in the worst second? |
| [Testing is not proof](#testing-is-not-proof) | 300 runs without an error: what do you know now? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `lock_visual.cpp` | **Step by step in your terminal:** is this lock safe? One claim that is tested, listed, explored and finally proved. |
| `more_memory.cpp` | Is a bigger cache ever worse? The program tries every sequence of requests until one says yes. Change the policy and the size. |
| `burst_bound.cpp` | The most that a rate limiter can let through: the bound, normal traffic, and the attack that reaches the bound. Put in the numbers of your own limiter. |
| `small_systems.hpp` | The small systems that these programs try out: a race, two caches, a lock, a rate limiter, and a model checker of about 15 lines. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module logic_proof`). |
| `logic_proof_check.cpp` | Checks every table and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read the lessons in order, because each one uses the ones before it. Run `./run logic_proof/lock_visual` after the lesson on
invariants. If you have time for one lesson only, take [Bounds](#bounds): the two repos use it most. Do the [mixed practice](#mixed-practice) on
another day.

---

## And, or, not, if-then

**The question.** A [Bloom filter](../sketches/README.md#bloom-filters) remembers keys in very little memory. To add a key, you set 3 bits to 1. To
ask for a key, you look at its 3 bits. You ask for two keys. For the first one, one of its bits is 0. For the second one, all three bits are 1. What
do you know about each key: was it added or not? Guess before you read on.

**Small example.** The filter has 8 bits. Two keys are added: `cat` sets the bits 1, 4 and 6, and `dog` sets the bits 2, 4 and 7. All other bits stay 0.

- Ask for `cow`, which has the bits 1, 2 and 5. Bit 5 is 0. If `cow` had been added, bit 5 would be 1. So `cow` was **certainly never added**.
- Ask for `hen`, which has the bits 1, 2 and 7. All three are 1. But nobody added `hen`: `cat` and `dog` have set these bits together. So "all bits
  are 1" means only **maybe added**.

Both answers come from one rule: "*if* a key was added, *then* all its bits are 1". The rule works in one direction only.

![Eight bits and four keys, and a table with four boxes of which one is empty](images/if_then.svg)

**What to look at:** on the right, every key belongs in one of four boxes. The rule says one thing only: the red box is empty. So if some bit is 0,
one box is left. If all bits are 1, two boxes are left, and you can't tell which.

**In symbols.** A **statement** is a sentence that is either true or false. Let $A$ be "the key was added" and $B$ be "all its bits are 1".

| Written | Say | It is true … | C++ |
|---|---|---|---|
| $\lnot A$ | not A | when A is false | `!a` |
| $A \land B$ | A and B | when both are true | `a && b` |
| $A \lor B$ | A or B | when at least one is true; both is fine too | `a \|\| b` |
| $A \Rightarrow B$ | if A then B; A implies B | always, except when A is true and B is false | `!a \|\| b` |
| $A \Leftrightarrow B$ | A if and only if B ("iff"); A exactly when B | when both are true or both are false | `a == b` |

The rule of the filter is $A \Rightarrow B$. If $A$ is false, it promises nothing, so nobody can break it: that is the whole lower row of boxes in the
picture. From $A \Rightarrow B$ you can make two other sentences:

- The **contrapositive** $\lnot B \Rightarrow \lnot A$: "if some bit is 0, the key was not added". It says the same as the rule. That is why the
  answer for `cow` is certain.
- The **converse** $B \Rightarrow A$: "if all bits are 1, the key was added". It is a different sentence, and here it is false because of `hen`.

**Why it is true** that the contrapositive says the same and the converse does not. Two statements can be true or false in only four ways. Write all
four down. This is a **truth table**:

| A | B | $A \Rightarrow B$ | $\lnot B \Rightarrow \lnot A$ | $B \Rightarrow A$ |
|---|---|---|---|---|
| true | true | true | true | true |
| true | false | **false** | **false** | true |
| false | true | true | true | **false** |
| false | false | true | true | true |

Columns 3 and 4 are equal in every row, so the two sentences always agree. Column 5 is different in two rows. There is no fifth row, so nothing is
left to check: a truth table is already a proof.

The same method proves **De Morgan's rules** for a "not" in front of a bracket:

```math
\lnot (A \land B) = \lnot A \lor \lnot B \qquad\qquad \lnot (A \lor B) = \lnot A \land \lnot B
```

"Not both" means "at least one is missing". "Not even one" means "all are missing". Example: a checkpoint is complete when task 1 *and* task 2 have
answered. So it is not complete when task 1 *or* task 2 has not.

**Necessary and sufficient** are two more names for the same arrow. In $A \Rightarrow B$, the statement $A$ is **sufficient** for $B$ (it is enough),
and $B$ is **necessary** for $A$ (there is no $A$ without $B$). Some databases watch for a certain pattern between transactions, because every wrong
result contains it. The pattern is necessary for a wrong result, but not sufficient. So a database that stops every transaction with this pattern is
safe, but sometimes it stops one that did nothing wrong.

**More forms** that you meet in the repos:

| You read | It means |
|---|---|
| `tenant = 7 AND open OR urgent` | "And" binds tighter than "or", as × binds tighter than +. So this is $(T \land O) \lor U$ and shows the urgent rows of *every* tenant: a data leak. You wanted $T \land (O \lor U)$. |
| "The first rule that matches wins." | `if … else if … else`. A rule counts only when all rules before it did not match. A decision tree works in the same way. |
| "Shared locks go together, all other pairs don't." | A truth table with a single "true": two locks fit on one row only if the first is shared *and* the second is shared. |
| A bitmap index: one bit per row for "open", one for "urgent" | `open & urgent` answers "open and urgent?" for 64 rows with one instruction, and the sign \| does the same for "or". |
| $a \land (b \lor c)$ as a list of groups | $(a \land b) \lor (a \land c)$. Every condition made of "and", "or" and "not" can be written like this (a group may also contain "not a"): at least one group must be completely true. The name is **disjunctive normal form**. |
| "This guarantee is stronger than that one." | An arrow, and arrows form chains. Three promises about the order of reads and writes: strict serializable ⇒ linearizable ⇒ sequential. A store with a stronger promise can always replace one with a weaker promise. |

**Your turn.** Lamport clocks give every event a number. They keep one promise: if event $a$ happened before event $b$, then $L(a) < L(b)$. You see
$L(a) = 3$ and $L(b) = 5$. a) Did $a$ happen before $b$? b) Can $b$ have happened before $a$?

<details><summary>Answer</summary>

a) You can't know. "3 < 5, so $a$ came first" uses the converse. The two events may be on machines that never talked to each other.

b) No. If $b$ had happened before $a$, the promise would give $L(b) < L(a)$, that is $5 < 3$. This is false, so $b$ did not happen before $a$. That is
the contrapositive at work.

</details>

**Where it is used.**
[replication: clocks that work in one direction, and clocks that work in both](https://github.com/aman1117/system-design/blob/main/replication/README.md#9-time-and-order-physical-clocks-lamport-clocks-vector-clocks-hlc) ·
[security: a filter without brackets that shows other customers' rows](https://github.com/aman1117/system-design/blob/main/security/README.md#10-multi-tenant-isolation-tenant-ids-everywhere-row-level-security) ·
[databases: a pattern that is necessary but not sufficient](https://github.com/aman1117/system-design/blob/main/databases/README.md#9-serializable-snapshot-isolation-si-plus-the-missing-read-check) ·
[caching: a hit *exactly when* the distance is at most the size](https://github.com/aman1117/system-design/blob/main/caching/README.md#7-sizing-working-sets-hit-ratio-curves-mattson-and-che) ·
[serving: which tokens may look at which, as and/or of masks](https://github.com/aman1117/ml/blob/main/serving/README.md#4-batching-static-dynamic-continuous)

---

## For all, there exists

**The question.** Your data is stored on three machines A, B and C. A client gets "OK" for a write as soon as 2 of the 3 machines have it. Now one of
the three must become the new main machine. Every write with an "OK" is on two machines. So is there always one machine that has all of them?

**Small example.** Three writes got an "OK". Write 1 is on A and B. Write 2 is on B and C. Write 3 is on C and A.

- "For every write there is a machine that has it." True, there are even two.
- "There is a machine that has every write." **False.** A has no write 2, B has no write 3, C has no write 1.

Whichever machine you choose, a write is lost although the client got an "OK". The two sentences use almost the same words. Only their order is different.

![Two tables of machines and writes, one with gaps and one without](images/every_some.svg)

**What to look at:** on the left every column has two blue boxes, but every row has a gap. On the right every machine stores the
writes *in order and without gaps*. Such a list is called a log. Now the machines can only differ in length, so the longest log contains everything
that the others have. (This holds as long as one main machine writes the list. With several of them one after the other you need more: see
[the Raft proof](#induction).)

**In symbols.** Let $w$ be a write and $m$ a machine.

```math
\forall w \ \exists m : m \text{ has } w \qquad\qquad\qquad \exists m \ \forall w : m \text{ has } w
```

Read the first one aloud: "for all $w$ there exists an $m$ such that $m$ has $w$". The second one: "there exists an $m$ such that for all $w$, $m$ has
$w$". The signs $\forall$ ("for all") and $\exists$ ("there exists") are called **quantifiers**. In C++ they are `std::all_of` and `std::any_of`.

Read from left to right. In the first sentence $m$ is chosen *after* $w$, so every write may have its own machine. In the second one $m$ is chosen
first, and then it has to work for all writes.

"**At most one** leader" also contains a "for all": for all servers $a$ and $b$, if both are leaders, then $a = b$. It does not say that there is a
leader. "**Exactly one**" means at most one *and* at least one.

**Why it is true.** Three facts that you need all the time:

1. *"One for all" is stronger than "for each its own".* If one machine has every write, then for each write there is a machine that has it, namely
   this one. So the second sentence implies the first. The converse is false, as the example shows.
2. *"Not" turns every quantifier around.* "For all" is a long "and". "There exists" is a long "or". Let $S_1$ be "write 1 is stored", and so on. "All
   three are stored" is $S_1 \land S_2 \land S_3$. With [De Morgan](#and-or-not-if-then), "not all are stored" is
   $\lnot S_1 \lor \lnot S_2 \lor \lnot S_3$: there is one that is not stored. In general, for any statement $P(x)$ about $x$:

   $$\lnot \forall x : P(x) \quad \text{is} \quad \exists x : \lnot P(x) \qquad\qquad \lnot \exists x : P(x) \quad \text{is} \quad \forall x : \lnot P(x)$$

3. *So one case is enough to destroy a "for all".* Such a case is called a **counterexample**. No number of good cases can repair the claim.

**A famous counterexample.** "A bigger cache never has more misses." That sounds certain. Now take a cache that throws out the key that came in first
(FIFO) and send it these 12 requests:

![The content of a cache with 3 slots and of one with 4 slots after every request](images/more_memory.svg)

**What to look at:** red requests are misses. The cache with 3 slots has 9 of them, the one with 4 slots has 10. From the 7th to the 11th request,
the bigger cache always throws out exactly the key that is needed next.

The effect is called Belady's anomaly. Run `./run logic_proof/more_memory` to find it yourself: the program tries every sequence of requests. For
these two caches it never happens with 11 requests or fewer.

**Careful.** *"The script says that all backups are fine."* It looked at an empty list. A "for all" over nothing is true, because an empty list has no
counterexample. `std::all_of` returns `true` for an empty range. So check first that the list is not empty.

**Your turn.** "Every shard has a healthy replica" turns out to be false. a) What exactly do you know now? b) Does it mean that no data can be read?

<details><summary>Answer</summary>

a) There is a shard whose replicas are *all* unhealthy. Every quantifier turns around, and the "not" moves to the end: "not (for all shards there
exists a healthy replica)" is "there exists a shard such that for all its replicas: not healthy".

b) No. One such shard is enough to make the sentence false. All the other shards may be fine.

</details>

**Where it is used.**
[caching: the FIFO counterexample as a test](https://github.com/aman1117/system-design/blob/main/caching/README.md#7-sizing-working-sets-hit-ratio-curves-mattson-and-che) ·
[replication: one short run shows that overlapping quorums are not enough](https://github.com/aman1117/system-design/blob/main/replication/README.md#why-r--w--n-is-still-not-linearizable) ·
[api design: compatible with the latest version, or with *every* version](https://github.com/aman1117/system-design/blob/main/api_design/README.md#91-event-contracts-cloudevents-asyncapi-and-schema-registry-compatibility) ·
[postmortems: a health check that is right for one site and fatal for all sites](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#15-facebook-backbone-down-dns-withdrawn-doors-locked-2021-10-04) ·
[principal: a decision that names its own counterexample](https://github.com/aman1117/system-design/blob/main/principal/README.md#5-deciding-under-uncertainty-doors-reversibility-and-the-trade-off-sentence)

---

## Proof by cases and by checking everything

**The question.** One request reads a value through a cache while another one changes it. The reader finds nothing in the cache, reads the database,
and stores the value in the cache. The writer changes the database and then deletes the key from the cache, so that nobody can see the old value. Is
there an order of these steps in which the cache keeps the *old* value after both have finished?

**Small example.** The reader has 3 steps and the writer has 2. Each one keeps its own order, but the steps of the two can mix. That gives only 10
orders ([why 10](../counting/README.md#orders-permutations-and-factorials)). So don't look for a clever idea. Look at all of them.

![Ten rows with the five steps in every possible order; one row is red](images/ten_orders.svg)

**What to look at:** row 3 is the only bad one. The reader has read the old value. Then the writer does both of its steps. Then the reader stores the
old value, and nobody will delete it.

So the claim "this method never leaves an old value behind" is false, and row 3 is the counterexample. Now the repair: a reader who finds nothing gets
a *ticket*. A delete makes all tickets invalid, and only a valid ticket may store a value. Go through the ten rows again. In row 3 the delete comes
after the look, so the ticket is invalid and nothing is stored. No row is bad any more. We looked at *every* row, so this is not a test. It is
a **proof**, for one reader and one writer.

**In symbols.** Let $C_1, \dots, C_n$ be the cases and $P$ the claim.

```math
(C_1 \lor C_2 \lor \dots \lor C_n) \ \text{ and } \ (C_1 \Rightarrow P) \ \text{ and } \ \dots \ \text{ and } \ (C_n \Rightarrow P) \quad \Longrightarrow \quad P
```

"One of the cases always happens. Each of them leads to P. So P is true." In the example $n = 10$, $C_3$ is "the steps happen as in row 3", and $P$ is
"the cache does not hold the old value".

**Why it is true.** Whatever happens, at least one of the cases is true. That is the first bracket. For this case we know that it leads to $P$. So $P$
is true, and we don't even need to know which case it was. This also shows the two jobs of such a proof, and the two ways to get it wrong:

1. Show that the cases cover everything. (Wrong: a case is forgotten.)
2. Show the claim in every case. (Wrong: a case is not really checked.)

So a "never" costs more than a "there is". To find one way from a user to a document you can stop at the first one. To be sure that there is no way,
you must look everywhere
([security: a "no" is the expensive answer](https://github.com/aman1117/system-design/blob/main/security/README.md#8-zanzibar-from-scratch-relation-tuples-rewrites-check-and-expand)).

**A few cases can cover infinitely many situations.** A program synchronises a folder between a laptop and a server. There are endlessly many possible
folders. But if the program remembers the last state that both had, two yes-or-no questions decide what to do. Two questions with two answers make
$2 \cdot 2 = 4$ cases:

| Did the laptop change since then? | Did the server change since then? | Do |
|---|---|---|
| no | no | nothing |
| yes | no | upload |
| no | yes | download |
| yes | yes | keep both and report a conflict |

Every folder in the world is in exactly one row.

**Mirror images need only one proof.** Two threads A and B ask for the same lock. You may say: "let A be the one that comes first". The other case is
the same with the names exchanged. Mathematicians write **without loss of generality** (w.l.o.g.) for this.

**When the list is too long.** The number of orders explodes, but the number of *states* grows much more slowly. Take threads that each run
`x = x + 1` in two steps, read and write:

| Threads | Orders of the steps | Different states |
|---|---|---|
| 2 | 6 | 12 |
| 3 | 90 | 59 |
| 5 | 113,400 | 2,027 |
| 7 | 681,080,400 | 96,679 |

Many orders lead to the same state, and from the same state the same things can happen next. So a program has to visit every state only once:

```cpp
std::vector<State> found = {start};
for (std::size_t i = 0; i < found.size(); ++i)   // the list grows while we walk along it
    for (const State& next : steps(found[i]))
        if (is_new(next)) found.push_back(next);  // and check the claim in every new state
```

This is a **model checker**. Engineers at Amazon used one on the design of
[DynamoDB](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#1-amazon-dynamo--dynamodb-from-a-leaderless-paper-to-a-paxos-per-partition-service).
It found a way to lose data that needs 35 steps. Design reviews, code reviews and long tests had not found it
([Newcombe and others, 2015](https://cacm.acm.org/research/how-amazon-web-services-uses-formal-methods/)).

**Careful.** *"It is proved for two threads, so it is proved."* Only for two. For any number of threads you need an argument like in
[Invariants](#invariants). And a special case can even hide a bug: in a group with one member, "add up the group" and "take the first one" give the
same result, so a test with groups of one passes with the wrong code
([llama: a missing sum that only larger groups show](https://github.com/aman1117/ml/blob/main/llama/README.md#7-the-backward-pass-layer-by-layer)).
Values exactly at a limit are such special cases too
([principal: a price table that is wrong between its steps](https://github.com/aman1117/system-design/blob/main/principal/README.md#21-exercises)).

**Your turn.** Somebody suggests: "Delete the key from the cache first, and change the database after that." In the picture, exchange the two orange
steps. In how many of the 10 rows does the cache now end with the old value?

<details><summary>Answer</summary>

In 6 rows: 2, 3, 4, 5, 7 and 8. The old value stays if the reader reads the database *before* the change and stores the value *after* the delete. If
the delete comes first, there is much more room for that. The idea makes things worse, not better.

</details>

**Where it is used.**
[caching: all 25,200 orders of two readers and two writers](https://github.com/aman1117/system-design/blob/main/caching/README.md#8-ttls-invalidation-and-the-consistency-races) ·
[blob storage: all 1,001 ways to lose 4 of 14 pieces](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data) ·
[architecture: a crash after each of 23 log records](https://github.com/aman1117/system-design/blob/main/architecture/README.md#6-sagas-business-transactions-across-services-without-2pc) ·
[interview, file sync: the four cases of a folder](https://github.com/aman1117/system-design/blob/main/interviews/11-file-sync.md#65-the-client-is-half-the-system) ·
[evals: a counting formula against every possible choice](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance)

---

## Proof by contradiction

**The question.** Five servers choose a leader by voting. Every round of voting has a number, the *term*. In each term a server gives at most one
vote, and a candidate needs 3 votes to become leader. Messages can be late or lost. Servers can crash and come back. Can two different servers both
become leader of term 7? There are endlessly many possible runs, so you can't list them.

**Small example.** Suppose it happened: two different servers both won term 7.

1. Each winner has at least 3 votes of term 7.
2. A vote is for one server only. So these are at least $3 + 3 = 6$ different votes.
3. There are 5 servers, and each of them gave at most one vote in term 7. So there are at most 5 votes.
4. At least 6 votes and at most 5 votes: impossible.

What we supposed leads to nonsense. So it is wrong, and there are never two leaders in one term. We did not look at a single run. Whoever crashed and
whatever got lost, the four steps hold.

![Six votes are needed, but the sixth has nobody to give it](images/six_votes.svg)

**What to look at:** the last vote would need a sixth server, or a server that votes twice.

**In symbols.** To prove a statement $P$, suppose $\lnot P$ and reach something that is certainly false. Then $P$ is true:

```math
(\lnot P \Rightarrow \text{false}) \quad \Longrightarrow \quad P
```

For $n$ servers a majority is $m = \lfloor n/2 \rfloor + 1$ votes ("half of n, rounded down, plus one"). Two winners need $2m$ votes, and that is
always more than $n$. For $n = 5$ it is $2 \cdot 3 = 6$. For $n = 4$ it is also $2 \cdot 3 = 6$.

**Why it is true.** Look at the truth table of "if-then" again. The only forbidden row is "true ⇒ false". So if $\lnot P$ leads to something false,
$\lnot P$ can't be true. Then $P$ is true, because a statement is either true or false.

And why is $2m$ always more than $n$? Rounding down takes away less than 1. So $m$ is more than $n/2 - 1 + 1 = n/2$, and $2m$ is more than $n$.
([More about majorities](../counting/README.md#the-pigeonhole-principle))

**The proof tells you what you must protect.** It used two facts: at most one vote per server and term, and a majority for every winner. Break one of
them and the proof is gone. A server that votes, crashes and *forgets* its vote can vote again in the same term. Then 5 servers give 6 votes, and
there can be two leaders. That is why Raft writes a vote to the disk *before* it answers.

**Impossible for every program.** Contradiction can also show that something can't be done at all. Claim: if a network can lose messages, no sender
can make sure that its message arrives *exactly once*.

Suppose there is a program that can. It sends the message and waits, but no reply comes. This happens in two different worlds:

![Two worlds: the message is lost, or the reply is lost. The sender sees the same](images/same_view.svg)

**What to look at:** compare only the two blue areas. That is all the sender can ever see, and the two are equal.

The sender can't tell the worlds apart, so it does the same in both. If it sends again, the message can arrive twice in world 2. If it gives up, the
message never arrives in world 1. Both decisions break the promise in one of the worlds. So the program does not exist. Real systems send again, and
the *receiver* throws away the second copy.

The trick with **two situations that look the same** is behind most "impossible" results:

- A crashed server looks like a slow one. On this idea Fischer, Lynch and Paterson (1985) built a proof about agreement between servers. If messages
  can be arbitrarily late and one server can crash, no program without random choices can guarantee that the servers ever agree.
- Three servers, and one of them lies. An honest server hears two different stories and can't tell which of the two others is the liar. If liars can
  also lie about what the others have said, surviving $f$ liars needs at least $3f + 1$ servers (Pease, Shostak and Lamport, 1980). The
  [counting behind this number](../counting/README.md#the-pigeonhole-principle) is easier than the full proof.
- Two copies of a database are so far apart that a message takes 40 ms. Client 1 writes $x$ on the first copy and then reads $y$ there. At the same
  moment client 2 writes $y$ on the second copy and then reads $x$ there. Suppose that both finish in less than 40 ms. Then no news of the other
  client has arrived. To each copy it looks as if the other client had done nothing, so both clients read the old value. But in a store that behaves
  like one single copy, one of the two writes came first, say the write of $x$ (the other case is a mirror image). Client 2 reads $x$ only after its
  own write, so it must see the new $x$. Contradiction. So at least one client needs 40 ms or more for its write and its read: in such a store they
  [can't both be fast](https://github.com/aman1117/system-design/blob/main/consensus/README.md#2-consistency-models-precisely).

The first two proofs are long, and here you only see the idea. The third one is complete.

**Careful.** *"I supposed the opposite and got into trouble, so I am done."* You need a statement that is certainly false, like "6 is at most 5". And
suppose the exact opposite: the opposite of "at most one leader" is "there are two different leaders". It is not "there is no leader".

**Your turn.** A search asks 8 shards. Each shard returns its own 10 best documents, and the search takes the best 10 of these 80. Prove that no
document of the true top 10 can be missing. (All scores are different.) Start like this: "Suppose a document of the true top 10 was not returned by
its shard."

<details><summary>Answer</summary>

Call this document $d$. Its shard returned 10 other documents, and all of them are better than $d$. These 10 are documents of the whole collection
too. So at least 10 documents are better than $d$, and $d$ is at best number 11. But we supposed that $d$ is in the top 10. Contradiction. So every
document of the true top 10 is returned.

</details>

**Where it is used.**
[consensus: at most one leader per term](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election) ·
[consensus: two leaders after a forgotten vote](https://github.com/aman1117/system-design/blob/main/consensus/README.md#8-raft-iv-crashes-clients-snapshots-and-membership) ·
[consensus: why no order explains "first 6, then 4"](https://github.com/aman1117/system-design/blob/main/consensus/README.md#3-checking-linearizability-is-this-history-legal) ·
[messaging: exactly once is impossible, exactly one *effect* is not](https://github.com/aman1117/system-design/blob/main/messaging/README.md#8-delivery-semantics-at-most-once-at-least-once-exactly-once) ·
[papers: the impossibility of agreement, and what to check yourself](https://github.com/aman1117/system-design/blob/main/papers/README.md#foundations-and-time)

---

## Induction

**The question.** A cluster grows one server at a time. Every time, each old server gives the new one the same part of its keys: the second server
gets half, the third one gets a third from each, the fourth one a quarter from each, and so on. After 1,000 such steps, is the load still even? Nobody
wants to check 1,000 steps by hand.

**Small example.** There are 12 keys.

- 1 server has all 12.
- Server 2 comes and takes a half: now 6 and 6.
- Server 3 comes and takes a third of each: $2 + 2 = 4$. Now 4, 4 and 4.
- Server 4 comes and takes a quarter of each: $1 + 1 + 1 = 3$. Now 3, 3, 3 and 3.

So far it is even at every step.

![Twelve keys on 1, 2, 3 and 4 servers](images/growing.svg)

**What to look at:** the orange keys have just moved, and all of them moved to the new server. No key ever moves from one old server to another.

**In symbols.** Let $P(n)$ be a statement about the whole number $n$. Here it is "with $n$ servers, each one has $\frac{1}{n}$ of all
keys". **Induction** has two parts, a start and a step:

```math
P(1) \quad \text{and} \quad \big( \, P(n) \Rightarrow P(n + 1) \ \text{ for every } n \ge 1 \, \big) \qquad \Longrightarrow \qquad P(n) \ \text{ for every } n \ge 1
```

"It is true for 1. And whenever it is true for a number, it is true for the next one. So it is true for all numbers."

Here is the proof for the servers:

- **Start.** One server has all keys, that is $\frac{1}{1}$ of them.
- **Step.** Suppose that with $n$ servers each one has $\frac{1}{n}$ of all keys. Server $n + 1$ comes and takes the part $\frac{1}{n+1}$ from each.
  - An old server keeps the rest, $\frac{n}{n+1}$ of what it had: $\frac{1}{n} \cdot \frac{n}{n+1} = \frac{1}{n+1}$.
  - The new server gets $n$ pieces: $n \cdot \frac{1}{n} \cdot \frac{1}{n+1} = \frac{1}{n+1}$.

  So with $n + 1$ servers each one has $\frac{1}{n+1}$ of all keys. ∎

(The sign ∎ means: here the proof ends.) With the numbers of the example and $n = 3$: $\frac{1}{3} \cdot \frac{3}{4} = \frac{1}{4}$, that is 3 of the
12 keys. The sentence after "suppose" is called the **induction hypothesis**. We don't claim that it is true. We only show what follows *if* it is
true. So the answer to the question is yes: the load is even after 1,000 steps and after any other number of steps. (In a real cluster a hash function
chooses the keys that move. Then the shares are equal on average, not exactly.)

**Why it is true** that two parts are enough for infinitely many numbers. The start gives $P(1)$. The step with $n = 1$ gives $P(2)$. The step with
$n = 2$ gives $P(3)$. After 999 uses of the step you are at $P(1000)$, and you can reach every number in this way.

There is a second reason, and it is worth remembering. Suppose $P$ is false for some numbers. Look at the **smallest** one. It is not 1, because of
the start. So there is a number just before it, and that one is fine. But then the step says that the next one is fine too. Contradiction. Many proofs
about systems begin like this: "look at the *first* moment when something goes wrong".

**Time instead of servers.** Let $P(t)$ be "after $t$ commands all replicas are in the same state". Start: after 0 commands they are all empty. (A
chain may begin at any number. This one begins at 0.) Step: if they are in the same state and run the same command, they are in the same state again.
So they agree after a million commands. The step shows what you must protect: every replica runs the same commands in the same order, and no command
uses its own clock or its own random numbers.

**A real proof to read: no acknowledged write is lost.** The Raft algorithm promises this. When the leader of term $T$ has stored an entry of its own
on a majority of the servers, the entry is *committed*, and only then the client gets its "OK". The claim: every later leader has this entry. The
proof below follows section 5.4.3 of the [Raft paper](https://raft.github.io/raft.pdf). It uses two rules of Raft:

- *Vote rule.* A server votes only for a candidate whose log is at least as new as its own: the last entry has a higher term, or the same term and the
  log is at least as long.
- *Same-log rule.* If two logs have the same entry at the same place (from the same term), then everything before it is the same too.

<details><summary>The proof in six steps, with the tool of each step</summary>

| | Step | Tool |
|---|---|---|
| 1 | Suppose the claim is false. Then some later leader does not have the entry. Take the **first** such leader, of term $U$. So all leaders between $T$ and $U$ have the entry. | contradiction, first bad case |
| 2 | A majority stored the entry. A majority voted for the leader of $U$. Two majorities share a server. Call it the voter: it stored the entry *and* voted for the leader of $U$. It stored first, because after a vote in term $U$ it refuses messages of the older term $T$. | [pigeonhole](../counting/README.md#the-pigeonhole-principle) |
| 3 | The voter still had the entry when it voted. Only a leader can make it delete entries, and only entries that the leader does not have. By step 1 all leaders in between had this one. | uses step 1 |
| 4 | By the vote rule, the log of the new leader was at least as new as the voter's. That leaves two cases. | cases |
| 5 | *Case 1: both logs end with an entry of the same term.* The leader of that term wrote both entries, and leaders only append. So by the same-log rule the longer log contains the whole shorter one. The new leader has the longer one (or an equal one), so it has everything that the voter has, also our entry. Contradiction. | uses step 3 |
| 6 | *Case 2: the last entry of the new leader has a higher term than the last entry of the voter.* That term is also higher than $T$, because the voter's log contains our entry of term $T$, and along a log the terms never go down. The leader that wrote it came after $T$ and before $U$. By step 1 it had our entry. By the same-log rule the new leader has everything that was in front of this last entry, also our entry. Contradiction. ∎ | uses step 1 |

Look how many tools of this module work together here. And again the proof is a list of what you must protect: if a server forgets an entry that it
has confirmed (step 2), or votes for an older log (step 4), acknowledged writes can be lost.

"An entry of its own" matters. For an *older* entry that a new leader copies to a majority, the claim is false: the paper shows a counterexample in
its Figure 8.

</details>

**Careful.** You need both parts.

- *Without the step:* "it worked for 1, 2, 3, … 100 servers, so it always works." 100 checks don't reach 101.
- *Without the start:* two servers have 9 and 3 keys, and a third one takes a third of each. Now they have 6, 2 and 4. The step is still true ("*if*
  the load is even, it stays even"), but the load was never even.

**Your turn.** You want to keep one request of a stream as a sample, and you don't know how many requests will come. Keep the first one. When request
number $n + 1$ comes, throw the old one away with probability $\frac{1}{n+1}$ and keep the new one instead. Prove that after $n$ requests each of them
is the kept one with the same probability $\frac{1}{n}$.

<details><summary>Answer</summary>

Start: after 1 request, it is kept with probability 1.

Step: suppose that after $n$ requests each one is the kept one with probability $\frac{1}{n}$. Now request $n + 1$ comes. It is kept with probability
$\frac{1}{n+1}$, by the rule. An old one is still there if it was the kept one *and* was not thrown away. The new random choice does not depend on the
old ones, so the two probabilities are multiplied: $\frac{1}{n} \cdot \frac{n}{n+1} = \frac{1}{n+1}$. So all $n + 1$ requests have the same
probability. ∎

It is the same calculation as for the servers. The method is called *reservoir sampling*.

</details>

**Where it is used.**
[partitioning: a hash function that grows one bucket at a time](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#52-jump-consistent-hash) ·
[probabilistic: a fair sample of a stream](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#9-sampling-a-stream) ·
[consensus: every later leader has the committed entry](https://github.com/aman1117/system-design/blob/main/consensus/README.md#7-raft-iii-safety-the-election-restriction-and-figure-8) ·
[distributed: copies of a model that stay equal for ever](https://github.com/aman1117/ml/blob/main/distributed/README.md#7-data-parallelism-and-the-ring-all-reduce) ·
[transformer: layer after layer, no position sees the future](https://github.com/aman1117/ml/blob/main/transformer/README.md#why-the-causal-mask-makes-parallel-training--generation)

---

## Invariants

**The question.** Hundreds of threads use this lock, again and again, for years:

```cpp
std::atomic<bool> busy = false;

void enter() { while (busy.exchange(true)) {} }  // set busy and get the old value, in one step; true: try again
void leave() { busy = false; }                   // called only by the thread that is inside
```

How can you be sure that two threads are never inside at the same time? You can't list all orders, because they never end.

**Small example.** Follow one run and write down two numbers after every step, with 0 for `false` and 1 for `true`:

| Step | busy | threads inside |
|---|---|---|
| at the start | 0 | 0 |
| A enters: it gets 0 | 1 | 1 |
| B tries: it gets 1 and has to wait | 1 | 1 |
| A leaves | 0 | 0 |
| B tries again: it gets 0 | 1 | 1 |

Compare the two columns. They are always equal. If that is *always* so, the lock is safe: `busy` is never more than 1, so there is never more than one
thread inside.

**In symbols.** An **invariant** is a statement $I$ about the state of a system with two properties:

1. $I$ is true at the start.
2. Every possible step keeps it: if $I$ is true before the step, it is true after the step.

Then $I$ is true in every state that the system can reach. For the lock, $I$ is "threads inside = busy".

**Why it is true.** This is [induction](#induction) over the number of steps. After 0 steps $I$ is true, by property 1. And if it is true after $t$
steps, it is true after $t + 1$ steps, by property 2.

So we only have to look at single steps. The lock has three kinds:

| Step | busy, inside: before | after | Still equal? |
|---|---|---|---|
| a thread tries and gets 0 | 0, 0 | 1, 1 | yes |
| a thread tries and gets 1 | 1, 1 | 1, 1 | yes, nothing changes |
| the thread inside leaves | 1, 1 | 0, 0 | yes |

Three rows replace endless runs. We never used the number of threads, so this holds for 2 threads and for 2 million. ∎

**Prove more than you want.** We want "at most one thread is inside". Why not check this sentence step by step? Because it does not pass the check:

![All eight states of two threads and one flag](images/lock_states.svg)

**What to look at:** these are all 8 states that two threads and one flag can have. "At most one inside" is true in the green *and* in the grey area.
But from the grey area one step leads into the red one. So this sentence alone is not an invariant. "Inside = busy" is only the green area, and the
green arrows never leave it. The stronger sentence is easier to prove, because it also says *why* there is only one.

**The orange arrows are a new feature.** A thread that dies must not block all others for ever. So the lock becomes a *lease*: after 10 seconds it is
free again. That is a fourth kind of step: `busy` goes from 1 to 0 while the thread is still inside. The invariant is broken, and soon two threads are
inside. The proof told you in advance which feature is dangerous.

**Loops have invariants too.** Here a "step" is one round of the loop. In `for (int x : v) best = std::max(best, x);` the **loop invariant** is
"`best` is the largest of the numbers seen so far (and of the start value)". It is true before the first round, every round keeps it, and after the
last round "seen so far" means "all". That is the whole proof that the loop is right.

**Where do invariants come from?** Four patterns cover most of them:

| Pattern | Example |
|---|---|
| **Something is conserved.** | A transfer takes 10 from x and adds 10 to y. So x + y is the same after every complete transfer. If it was 100 and you read 110, you have *proof* that a transfer came between your two reads: you saw the old x and the new y. |
| **Both sides grow together.** | A sketch adds 1 to exactly one counter for every request. So the sum of all counters is the number of requests. |
| **Check and change in one step.** | "Add 2 rooms only if reserved + 2 is at most the total." This step can't break "reserved is at most the total", whoever comes first. With two separate steps somebody can come in between. **Compare-and-set** works in the same way: write only if the version is still the one that you read. |
| **A number that only goes up.** | Every lease gets a higher number. The storage refuses any number below the highest one that it has seen. So a slow old owner can't overwrite the work of a new one. |

**Does it ever finish?** An invariant says that nothing bad happens. It does not say that something good happens: a lock that lets nobody in is safe
too. To prove that something finishes, find a whole number that goes down and can't go below 0. Example: after a crash, a database undoes the changes
of unfinished transactions. It writes every undone change to its log, so it never has to undo it again. If 5 changes are left, 5 successful steps are
enough, even if the machine crashes many times in between.

**Careful.** *"Every replica keeps the balance at 0 or more, so the merged balance is 0 or more."* No. Two replicas both see a balance of 100. Each
one pays out 80 and is right: $100 - 80 = 20$. After the merge it is $100 - 80 - 80 = -60$. An invariant of the parts is not an invariant of the
whole. The repair is to split the money before: each replica may spend at most 50.

**Your turn.** An LRU cache throws out the key that has not been used for the longest time. Two LRU caches get the same requests, one has 3 slots and
one has 4. Prove: every hit in the small one is a hit in the big one too. Hint: find an invariant that begins with "a cache with $k$ slots always
holds …".

<details><summary>Answer</summary>

Invariant: "a cache with $k$ slots always holds the $k$ most recently used different keys" (or all keys, as long as there are fewer).

Start: no key was used yet, and the cache is empty. Step: the requested key becomes the most recent one. If it was in the cache, the $k$ most recent
keys are the same as before, in a new order. If it was not, and the cache is full, exactly the oldest of the $k$ keys drops out of the list, and this
is the key that LRU throws out. (If there is still room, nothing drops out and nothing is thrown out.) So the invariant stays true.

The small cache holds the 3 most recent keys and the big one the 4 most recent. The 3 are among the 4. So every hit in the small cache is a hit in the
big one. ∎

For LRU, more memory is never worse. FIFO has no such invariant, and [12 requests](#for-all-there-exists) are enough to show it.

</details>

**Where it is used.**
[consensus: a lease, a pause, and two owners](https://github.com/aman1117/system-design/blob/main/consensus/README.md#13-leases-locks-and-fencing-tokens) ·
[interview, hotel: never more rooms than the limit](https://github.com/aman1117/system-design/blob/main/interviews/26-hotel-reservation.md#62-concurrency-and-overbooking-one-transaction-one-invariant) ·
[interview, lakehouse: two writers can't both create the next version](https://github.com/aman1117/system-design/blob/main/interviews/34-lakehouse.md#61-the-table-format-a-transaction-log-with-optimistic-concurrency-on-object-storage) ·
[replication: a rule that merging breaks](https://github.com/aman1117/system-design/blob/main/replication/README.md#11-crdts-replicas-that-converge-by-construction) ·
[tokenizer: why merging the oldest pair first never has to go back](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#4-encoding-and-decoding)

---

## Bounds

**The question.** Your rate limiter is a *token bucket*. It holds at most 100 tokens and gets 100 new ones per second. Every request takes one token,
and without a token it is refused. The manual calls this "100 requests per second". How many requests can get through in the worst second? Guess
before you read on.

**Small example.** Take smaller numbers: at most 3 tokens, and 1 new token per second. Watch any 2 seconds.

1. When the 2 seconds begin, there are at most 3 tokens in the bucket.
2. During the 2 seconds at most $1 \cdot 2 = 2$ tokens are added.
3. Every request takes one token. So at most $3 + 2 = 5$ requests get through.

Can it really be 5? Yes: 3 requests at the beginning, one after 1 second, one after 2 seconds. So 5 is exactly the worst case. With the numbers of the
question it is $100 + 100 \cdot 1 = 200$, twice as much as the manual says.

![Requests let through over time for three kinds of traffic, all below a straight line](images/token_bucket.svg)

**What to look at:** no staircase can cross the red line. The orange one, the attack, touches it again and again. So nobody can find a lower line that
also holds.

**In symbols.** Let $N(d)$ be the number of requests that get through in $d$ seconds, $b$ the size of the bucket, and $r$ the number of new tokens per second.

```math
N(d) \le b + r \cdot d
```

"N of d is at most b plus r times d." If $x \le u$ in *every* case, $u$ is an **upper bound** of $x$. If $x \ge l$ in every case, $l$ is
a **lower bound**. A bound is **tight** if some case reaches it.

So "the worst case is 5" is two claims in one, and it needs two proofs: *for all* traffic it is at most 5, and *there is* traffic that reaches 5. For
the second one, play the attacker. If the system can choose something, take its worst choice too: with servers in the US, Europe and Tokyo, a write
takes 80 ms if the leader is in the US and 160 ms if it is in Tokyo
([consensus: the cost of distance](https://github.com/aman1117/system-design/blob/main/consensus/README.md#10-the-cost-of-consensus-latency-throughput-geography)).
As long as each of them can become leader, the bound is 160 ms.

**Why it is true.** The bucket is an example of the most common pattern: split the quantity into parts, take the worst case of each part, and add.
This is allowed because of the rules for inequalities:

| If … | then … | Example |
|---|---|---|
| $x \le y$ and $y \le z$ | $x \le z$ | a chain |
| $x \le u$ and $y \le v$ | $x + y \le u + v$ | at most 3 and at most 2 make at most 5 |
| $x \le u$ and $c > 0$ | $c \cdot x \le c \cdot u$ | at most 5 kg each: 4 of them weigh at most 20 kg |
| $x \le u$ | $-x \ge -u$ | $2 \le 3$, but $-2 \ge -3$: a minus turns the sign around |

The second rule follows from the first, because adding the same number on both sides keeps the order: $x + y \le u + y$, because $x \le u$. And
$u + y \le u + v$, because $y \le v$. Now the chain.

The proof for the bucket: at the beginning there are at most $b$ tokens, because the bucket can't hold more. At most $r \cdot d$ tokens are added. The
number of tokens never goes below 0, so nobody can take more tokens than there were at the beginning plus the added ones. One request takes one token.
Together: $N(d) \le b + r \cdot d$. ∎

**Seven ways to find a bound.** You will meet all of them:

| Way | Why it works | Example |
|---|---|---|
| **Add the worst cases** | the second rule above | Kafka deletes a file 7 days after its last record, and a file can stay open for 7 days. So a record can live about 14 days, not 7. |
| **Number × largest** | $n$ things, each at most $m$, are together at most $n \cdot m$ | 100 addresses, 10 failed logins per hour for each, 6 hours: at most 6,000 wrong passwords can be tried. |
| **A part and the whole** | what is in both lists is in each of them | 148 documents contain one word, 9,918 the other. At most 148 contain both. (It was 84.) |
| **Smallest ≤ average ≤ largest** | see below | 50 counters add up to 20,000. The smallest one is at most 400. |
| **A detour is never shorter** | $\lvert a - c \rvert \le \lvert a - b \rvert + \lvert b - c \rvert$, the **triangle inequality** (proof below) | Two clocks are each at most 4 ms wrong. So they differ by at most 8 ms: go from one clock to the true time and from there to the other one. |
| **Nature sets a limit** | no program can beat it: a lower bound | New York and London are 5,570 km apart. Light in a fibre travels 200 km per ms. A round trip takes at least $2 \cdot 5570 / 200 \approx 56$ ms. |
| **Compare with perfect** | nobody can be better than one who knows the future | In [one test](https://github.com/aman1117/system-design/blob/main/caching/README.md#6-eviction-ii-arc-w-tinylfu-s3-fifo-and-beladys-ceiling), LRU has 39.1% hits, and the best possible policy, which knows the future, has 58.3%. So no smarter policy can win more than 19.2 points. |

*Smallest ≤ average.* Suppose all 50 counters were above the average, 400. Then their sum would be above $50 \cdot 400 = 20{,}000$. But the sum is
exactly 20,000. Contradiction. So the smallest one is at most 400. (In the same way, the largest one is at least 400.) This is how a sketch with few
counters can promise something: a new key takes over the smallest counter, so its count is too high by at most 400.

*A part and the whole, again.* In [the exercise with 8 shards](#proof-by-contradiction) you proved by contradiction that every shard needs to return
only its own best documents. A bound shows it directly:

![Three shards with their best documents, and the merged result](images/top_k.svg)

**What to look at:** take any orange document. At most 2 documents *anywhere* are better, so at most 2 on its own shard are better. So it is among the
best 3 of its shard.

**Chains** prove that one thing comes before another. The database Spanner gives every transaction a time stamp $s$, and it does not finish a
transaction before the moment $s$ has certainly passed. Transaction 2 starts after transaction 1 has finished, and it gets a stamp that is not in the
past:

```math
s_1 \ < \ \text{finish of transaction 1} \ < \ \text{start of transaction 2} \ \le \ s_2
```

So $s_1 < s_2$: the later transaction always has the later stamp, on every machine of the world.

**A sandwich** is a bound from both sides. The Misra-Gries sketch counts $N$ requests with only $k - 1$ counters. If $f$ is the true number of
requests for a key and $c$ is its counter, then

```math
f - \frac{N}{k} \ \le \ c \ \le \ f
```

![True counts inside the range that the sketch promises](images/sandwich.svg)

**What to look at:** the black dots (the truth) are always inside the blue bars. So every key with more than $N/k = 30$ requests has a counter
above 0. No frequent key can be missed. (The proof is in
[Counting frequencies](../sketches/README.md#counting-frequencies-count-min-and-heavy-hitters).)

An absolute value is a sandwich too. "The time stamp $t$ of a message is at most 300 s away from now" means $\lvert \text{now} - t \rvert \le 300$,
and that is $-300 \le \text{now} - t \le 300$: neither too old nor too far in the future.

This also proves the triangle inequality. Let $u = a - b$ and $v = b - c$, so $u + v = a - c$. Every number lies between minus its absolute value and
its absolute value: $-\lvert u \rvert \le u \le \lvert u \rvert$, and the same for $v$. Add the two sandwiches. Then $u + v$ is at most
$\lvert u \rvert + \lvert v \rvert$ and at least minus that number. So $\lvert u + v \rvert \le \lvert u \rvert + \lvert v \rvert$. ∎

**A goal** is best written as a bound. "A new version reaches at most 5% of the customers first" can be checked. "Only a few customers" can't.

**Careful.** Two traps:

- *"The bound tells me what usually happens."* It is the worst case. A sketch promised that no count is wrong by more than 1,000, and the largest
  error in [a test](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#7-heavy-hitters-misra-gries-space-saving-and-cms--heap)
  was 825. If you add many worst cases, the sum assumes that everything goes wrong at the same moment. That is safe, but it can be expensive: a server
  for language models that reserves memory for the longest possible answer of every request may use as little as 20% of it
  ([serving](https://github.com/aman1117/ml/blob/main/serving/README.md#5-pagedattention-the-kv-cache-as-virtual-memory)).
- *"Every part has a limit, so the whole has one."* Only if the *number* of parts has a limit too. A login that ends after 30 minutes without a click
  can live for ever, because every click starts 30 new minutes. It needs a second rule: a maximum age.

**Your turn.** Another limiter counts per clock second: at most 100 requests from 0 s to 1 s, at most 100 from 1 s to 2 s, and so on. a) Find an upper
bound for *any* period of one second, also for one that begins at 0.5 s. b) Is your bound tight?

<details><summary>Answer</summary>

a) A period of one second touches at most two clock seconds. So at most $100 + 100 = 200$ requests get through.

b) Yes. Send 100 requests at 0.99 s and 100 at 1.00 s. All of them are allowed: 200 requests within 0.01 s.

</details>

**Where it is used.**
[reliability: what every rate limiter promises, and the attack that reaches it](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms) ·
[messaging: why "deleted after 7 days" can mean 14](https://github.com/aman1117/system-design/blob/main/messaging/README.md#4-the-log-topics-partitions-offsets-segments-retention-compaction) ·
[partitioning: never wrong by more than n/k](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#8-hot-keys-and-the-celebrity-problem) ·
[Spanner: the chain behind the waiting](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#2-google-spanner-transactions-across-continents-by-bounding-clock-uncertainty) ·
[estimation: no protocol beats the speed of light](https://github.com/aman1117/system-design/blob/main/estimation/README.md#2-latency-numbers-every-engineer-should-know)

---

## Testing is not proof

**The question.** A check runs a consensus program 300 times, with random crashes and lost messages. No run breaks a rule. "The check passed, so the
program is correct." What do you really know now? Guess: a bug shows up in 1 of 1,000 runs. How likely is it that all 300 runs miss it?

**Small example.** One run misses this bug with probability 0.999. All 300 runs miss it with probability $0.999^{300} = 0.74$. So in 3 of 4 cases the
check passes, although the bug is there.

A bug that shows up in 1 of 100 runs is missed with probability $0.99^{300} = 0.049$, about 5%. That one you would probably have seen. So after 300
clean runs you know: there is probably no *frequent* bug. About rare bugs you know almost nothing.

![The probability of only clean runs, for bugs of different frequency](images/clean_runs.svg)

**What to look at:** follow the blue line (300 runs) to the left. The rarer the bug, the more surely all runs are clean. More runs only move the line:
ten times the runs, ten times rarer bugs.

**In symbols.** Let $P(x)$ be "the program is right for the input $x$". A test tries some inputs $x_1, \dots, x_N$. The claim is about all inputs:

```math
P(x_1) \land P(x_2) \land \dots \land P(x_N) \quad \text{does not imply} \quad \forall x : P(x)
```

One failed test refutes the claim. Passed tests only show that bad inputs, if there are any, are not frequent. If every run fails with probability
$p$, independently of the others, then all $N$ runs are clean with probability $(1 - p)^N$. This is less than 5% as soon as $p$ is above $3/N$. So
people say: "0 failures in $N$ runs, so $p$ is below $3/N$, with 95% confidence". For $N = 300$ that is 1%. It is called the
[rule of three](../statistics/README.md#confidence-intervals).

**Why it is true.** First the number. Put $p = 3/N$ into $(1 - p)^N$. For 300 runs you get $0.99^{300} = 0.0490$, for 3,000 runs
$0.999^{3000} = 0.0497$. Two examples are no proof, so here is one for every $N$ from 3 on: $1 - x$ is never more than $e^{-x}$
([The number e](../exponents_logs/README.md#the-number-e-and-the-natural-logarithm)), so $(1 - 3/N)^N \le e^{-3} = 0.0498$. A larger $p$ makes the
result smaller still.

Then the words "does not imply". One counterexample is enough. The claim "a bigger FIFO cache never has more misses" is
[false](#for-all-there-exists), but look how many tests it passes:

- all 678,570 sequences with 11 requests (1 2 1 and 7 9 7 count as one, because the names of the keys do not matter),
- all but 8 of the 4,213,597 sequences with 12 requests,
- 20,000 random sequences with 1,000 requests: every one of them.

Millions of tests pass, and the claim is false. More tests of the wrong kind don't help.

**A proof is not everything either.** Proof and test look at different things:

| | A proof | A test |
|---|---|---|
| speaks about | all cases that fit its assumptions | the cases that you ran |
| looks at | a model on paper | the real code, compiler, disk and network |
| fails you when | an assumption is wrong | the bad case did not come up |

The most famous example is binary search. Jon Bentley's book *Programming Pearls* proved its program correct and tested it. Twenty years later
somebody found that it breaks for arrays with more than a billion elements: the sum in `(low + high) / 2` gets larger than an `int` can hold. The
proof was about whole numbers, but the machine has 32 bits. The same line was in Java for about nine years
([Bloch, 2006](https://research.google/blog/extra-extra-read-all-about-it-nearly-all-binary-searches-and-mergesorts-are-broken/)).

Two sentences to remember, one for each side:

> "Program testing can be used to show the presence of bugs, but never to show their absence!" ([Edsger Dijkstra, 1970](https://www.cs.utexas.edu/~EWD/transcriptions/EWD02xx/EWD249/EWD249.html))
>
> "Beware of bugs in the above code; I have only proved it correct, not tried it." ([Donald Knuth, 1977](https://www-cs-faculty.stanford.edu/~knuth/faq.html))

**How to get more out of tests:**

1. **Compare with something slow and obvious** (a *reference check*). A fast cache with clever lists and a simple one that searches everything must
   agree at every step.
2. **Break it on purpose** (a *negative control*). Remove one rule, and the check must fail. Without one of its voting rules, a Raft check failed in
   51 of 100 runs. So we know that this check can see such bugs. A check that has never failed may be blind.
3. **Check everything** where you can, as in [Proof by cases](#proof-by-cases-and-by-checking-everything).
4. **Replace a million tests by three lines of algebra** where you can. Example: a token bucket can also be stored as one time $F$, the moment when it
   will be full again. (If it is full, $F$ is the time now, $t$.) One new token takes $T$ seconds, so the bucket lacks $(F - t) / T$ of its $b$
   tokens. Then "at least one token is left" is the same as a rule without any tokens:

   $$b - \frac{F - t}{T} \ge 1 \quad \Longleftrightarrow \quad F - t \le (b - 1) \cdot T \quad \Longleftrightarrow \quad F + T - t \le b \cdot T$$

   A program compared both forms 12,000 times, and they always agreed. The three formulas show that they agree for *all* numbers, because each step is
   allowed in both directions. (And every request that gets through moves $F$ by exactly $T$, that is one token less. So the two forms stay in step.)

**Which tool for which claim?**

| The claim says … | To destroy it | To prove it |
|---|---|---|
| "for all", "always", "never" | one counterexample | all cases if they are few, else contradiction or induction |
| "in every run of this system" | one bad run | an invariant, checked for every kind of step |
| "at most …" | one case above it | add up the worst case of every part |
| "at most …, and you can't do better" | a better bound | the bound, *and* a case that reaches it |
| "there is …" | show that every case fails | one example |
| "no program can …" | write one that can | two situations that look the same |

**Write a proof yourself.** Five steps that work for most claims:

1. Write the claim with "for all" and "there is". Write down what you assume.
2. Try the smallest cases by hand. Either you find a counterexample, or you see why it works.
3. Choose a tool from the table.
4. Write one step per line, each with its reason. Words like "clearly" often hide the step that is wrong.
5. Look for the place where you used each assumption. If you never used one, a step is missing, or you have proved more than you wanted.

**Careful.** *"The difference is not significant, so nothing changed."* Two versions of a model are compared, and the test says "not significant". But
the interval for the change goes from −4.6 to +3.7 points. A loss of 4 points is still possible. The test was too small to see it. Absence of evidence
is not evidence of absence.

**Your turn.** Your team ran a crash test 3,000 times without an error. a) What can you say about the failure rate? b) All your servers together crash
and restart 1,000,000 times per year. How many failures per year are still possible?

<details><summary>Answer</summary>

a) It is below $3/3000 = 0.1$ percent, with 95% confidence.

b) Up to $0.001 \cdot 1{,}000{,}000 = 1000$ failures per year. "3,000 clean runs" sounds safe, but it does not rule this out.

</details>

**Where it is used.**
[consensus: what 300 clean runs mean](https://github.com/aman1117/system-design/blob/main/consensus/README.md#7-raft-iii-safety-the-election-restriction-and-figure-8) ·
[messaging: what the random crash tests show, and where the proofs are](https://github.com/aman1117/system-design/blob/main/messaging/README.md#messaging-queues-logs-and-delivery-guarantees-you-can-prove) ·
[projects: a checker that never fails has no teeth](https://github.com/aman1117/system-design/blob/main/projects/README.md#1-the-rules) ·
[interview, rate limiter: two forms of one rule](https://github.com/aman1117/system-design/blob/main/interviews/02-rate-limiter.md#61-which-algorithm-per-rule) ·
[evals: "not significant" is not "no change"](https://github.com/aman1117/ml/blob/main/evals/README.md#14-regression-gates-in-ci)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "If A then B. B is true, so A is true." | All bits of `hen` are 1, but it was never added. | Only the contrapositive is free: B is false, so A is false. |
| "Every write is on some machine, so some machine has every write." | Three writes on three pairs of machines: every machine misses one. | The order of "for all" and "there exists" matters. |
| "I found no counterexample, so there is none." | All sequences of 11 requests are fine, and 8 of those with 12 are not. | Prove it, or say how far you have searched. |
| "It is proved for 2 threads." | A proof by checking everything covers only what was checked. | For any number, use an invariant or induction. |
| "It worked for the first 100 numbers." | Induction needs the step from *every* number to the next. | Show the start and the step. |
| "Each replica keeps the rule, so the merged state keeps it." | 100 − 80 − 80 = −60. | Give each replica its own part of the budget. |
| "The bound is what usually happens." | The promised error was 1,000, the largest real one 825. | A bound is about the worst case. |
| "The check passed, so the check works." | A check that can't fail always passes. | Break one rule on purpose and see it fail. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule
use `./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* Seven servers give at most one vote each. A winner needs 4 votes. Suppose there are two winners. Together they have
$4 + 4 = 8$ votes. But there are at most … votes. So …

<details><summary>Answer</summary>

There are at most 7 votes. 8 votes can't come from 7 servers that vote once. So what we supposed is wrong, and there is at most one winner.

</details>

**2.** *(Finish the last two steps.)* A tree has $d$ levels below the root, and every node above the last level has 2 children. Claim: it has $2^d$
leaves (the nodes of the last level). Start: with $d = 0$ there is only the root, one leaf, and $2^0 = 1$. Step: suppose that a tree with $d$ levels
has $2^d$ leaves. In the next level every leaf gets 2 children. So now there are … leaves, and this is 2 to the power … .

<details><summary>Answer</summary>

$2 \cdot 2^d$ leaves, and this is $2^{d+1}$ ([the rules for powers](../exponents_logs/README.md#exponents)). So the claim is true for $d + 1$. ∎

</details>

**3.** A runbook says: "If the disk is full, all writes fail." a) Today all writes fail. Is the disk full? b) Yesterday a write worked. Was the disk full?

<details><summary>Answer</summary>

a) You can't know. This is the converse. Writes can fail for other reasons, for example a broken network.

b) No. If it had been full, the write would have failed. This is the contrapositive.

</details>

**4.** *(Needs [Counting](../counting/README.md#orders-permutations-and-factorials).)* A checker tries every order of two processes with 5 steps each.
How many orders are there? You add a third process with 5 steps. How many now, and how long does it take with 1 ms per order? What would you do for
four processes?

<details><summary>Answer</summary>

Two processes: $\frac{10!}{5! \cdot 5!} = 252$ orders. Three: $\frac{15!}{5! \cdot 5! \cdot 5!} = 756{,}756$ orders, about 13 minutes. Four processes
have 11,732,745,024 orders, and that takes 136 days. So don't list orders. Visit every *state* once, like a model checker.

</details>

**5.** Every clock in your system is at most 10 ms wrong. Event A has the time stamp 100 ms on one machine, event B has 115 ms on another one. a) Can
you be sure that A happened first? b) How far apart must two stamps be so that you can be sure?

<details><summary>Answer</summary>

a) No. The true time of A can be as late as 110 ms, and the true time of B as early as 105 ms.

b) More than $10 + 10 = 20$ ms. Then there is a chain: true time of A ≤ stamp of A + 10 < stamp of B − 10 ≤ true time of B.

</details>

**6.** A request is allowed if *some* rule allows it and *no* rule denies it. It was refused. What exactly do you know?

<details><summary>Answer</summary>

By De Morgan, "not (some rule allows it and no rule denies it)" is "no rule allows it, or some rule denies it". Both can be true at the same time. So
a new rule that allows the request may not be enough.

</details>

**7.** *(Find the mistake.)* Claim: all servers run the same version. Proof by induction over the number of servers. Start: one server has one
version. Step: suppose that any $n$ servers have the same version. Take $n + 1$ servers. The first $n$ have the same version, and the last $n$ have
the same version. The two groups overlap, so all $n + 1$ servers have the same version.

<details><summary>Answer</summary>

The step fails for $n = 1$. With 2 servers, the first group is server 1 and the second group is server 2. They don't overlap. From 2 to 3 and later
the step is fine, but that does not help: the chain is broken at its first link. When you read an induction, check the step for the smallest number.

</details>

**8.** A job queue counts: 1,000 jobs were added, 950 are done, 40 are waiting, and nothing is running at the moment. Find an invariant. What do the
numbers prove?

<details><summary>Answer</summary>

Invariant: added = waiting + running + done. Adding a job adds 1 on both sides. Starting or finishing a job moves 1 from one place on the right to
another one. Here the right side is $40 + 0 + 950 = 990$, but 1,000 were added. So 10 jobs have disappeared. You have found a bug without reading the
code. (If you read the four numbers at different moments, stop the queue first.)

</details>

**9.** *(Needs [Rates](../units/README.md#rates-amount-time-and-rate).)* Every write must be stored in two regions that are 4,000 km apart before the
user gets an answer. A vendor promises 30 ms per write. Light in a fibre travels 200 km per ms. What do you say?

<details><summary>Answer</summary>

The data must go there and the answer must come back: $2 \cdot 4000 / 200 = 40$ ms. This is a lower bound for every product. So the vendor answers the
user before the second region has the write, or the second region is at most 3,000 km away. Ask which one it is.

</details>

**10.** *(Needs [Probability](../probability/README.md#at-least-one).)* A bug happens once in 2,000,000 operations. The nightly test runs 100,000
operations. a) How likely is it that tonight's test sees the bug? b) The service does 1,000 operations per second. How often does the bug happen per
day?

<details><summary>Answer</summary>

a) About $100{,}000 / 2{,}000{,}000 = 5$ percent (exactly: $1 - (1 - 1/2000000)^{100000} = 4.9$ percent).

b) There are 86,400,000 operations per day, so about 43 times. The test is green on 19 of 20 nights, and the bug happens 43 times on each of these days.

</details>

**11.** *(Write a proof.)* A customer may send at most 100 requests per second. You have 4 gateways that don't talk to each other, and each one lets
the customer send at most 25 per second. Prove that the total limit holds. Which assumption do you use? What happens on a day with a lot of traffic,
when a fifth gateway starts automatically?

<details><summary>Answer</summary>

Every request goes through one of the 4 gateways. Gateway $i$ lets through $x_i \le 25$ requests in a second. Add the four inequalities:
$x_1 + x_2 + x_3 + x_4 \le 4 \cdot 25 = 100$. ∎

The proof uses the number 4. With 5 gateways the bound is 125, and the promise is broken. So the share of a gateway must be computed from the current
number of gateways.

</details>

**12.** *(Explain it.)* A colleague says: "We ran 10,000 random tests, so the lock is proved to be safe." Answer in three sentences.

<details><summary>One possible answer</summary>

10,000 clean tests show that the failure rate is probably below 3 in 10,000, not that it is 0. A lock that is used 1,000 times per second could still
fail about 1,000 times per hour. To prove it, list the kinds of steps and show that each one keeps an invariant such as "threads inside = busy", and
keep the tests for the real code.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What are the converse and the contrapositive of "if a key was added, all its bits are set"?</summary>

Converse: "if all its bits are set, it was added". This is a different sentence and false here, because other keys can have set the bits.
Contrapositive: "if some bit is not set, it was not added". This says the same as the rule, so a Bloom filter is certain when it says "no".

</details>

<details><summary>2. How do you disprove "for all", and how do you disprove "there exists"?</summary>

"For all" with one counterexample. "There exists" is harder: you must show that *every* case fails, and that is a "for all" proof. A "not" turns each
quantifier into the other one.

</details>

<details><summary>3. Why can a Raft term have at most one leader? What must be on disk for this?</summary>

Suppose there are two. Both have a majority of the votes of this term, together more votes than servers. So some server voted twice. But each server
votes at most once per term. For this it must remember its vote after a crash, so the vote is written to disk before the answer is sent.

</details>

<details><summary>4. What is an invariant, and how do you prove that a lock is safe for any number of threads?</summary>

A statement that is true at the start and that no step can break. So it is true in every state that can be reached, by induction over the steps. For
the lock: "the number of threads inside equals busy". Check it for the three kinds of steps: entering, waiting, leaving. The number of threads plays
no role.

</details>

<details><summary>5. What is the difference between a test, a model checker and a proof?</summary>

A test runs some cases on the real code. A model checker visits all states of a small model, so for this size it is a proof, but the real code may
differ from the model. A proof with an invariant or induction covers all sizes, as long as its assumptions hold. Serious systems use all three.

</details>

<details><summary>6. "Our queue delivers every message exactly once." What do you answer?</summary>

Over a network that loses messages this is impossible. A sender that gets no reply can't tell whether the message or the reply was lost. If it sends
again, there may be two copies. If not, there may be none. What a product can do is to deliver at least once and let the receiver throw away copies,
so that the *effect* happens once.

</details>

<details><summary>7. A limiter is set to 100 requests per second with a burst of 100. What is the most that can get through in one second?</summary>

200: at most 100 tokens are in the bucket at the beginning, and at most 100 are added during the second. The bound is tight: wait until the bucket is
full, take everything at once, then take every new token. If the backend can't handle 200, make the burst smaller.

</details>

<details><summary>8. A crash test ran 1,000 times without an error. What do you tell your team?</summary>

With 95% confidence the failure rate is below 3 in 1,000. That is not zero. Then I ask whether the test can fail at all: does it find the bug when we
remove one safety rule on purpose? And I ask for the argument why no run can fail.

</details>

<details><summary>9. The proof is right, but the program is wrong. How can that be?</summary>

A proof is about a model with assumptions: whole numbers without overflow, a disk that keeps what it has confirmed, clocks that are at most so much
wrong. If the real machine breaks one of them, the proof says nothing. So write the assumptions down and test them.

</details>

## Resources

- [Book of Proof](https://richardhammack.github.io/BookOfProof/) by Richard Hammack: a free textbook for exactly this step, from "what is a statement"
  to induction, with many solved exercises.
- [MIT 6.042J, Mathematics for Computer Science](https://ocw.mit.edu/courses/6-042j-mathematics-for-computer-science-spring-2015/): free videos and
  problems. The parts on proofs, induction and state machines fit this module.
- [How Amazon Web Services Uses Formal Methods](https://cacm.acm.org/research/how-amazon-web-services-uses-formal-methods/): what model checking found
  in real systems, told by the engineers.
- [The Raft paper](https://raft.github.io/raft.pdf), section 5.4.3: after this module you can read this proof in the original.
- Next in this repo: [Sets, orders and merging](../sets_orders/README.md), then [Graphs](../graphs/README.md).
