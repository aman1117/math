# Graphs

A graph is dots and lines: some things, and which of them are connected. Roads connect crossings. Locks connect transactions that wait for each other.
Operations connect the numbers inside a neural network. Once you see the graph in a problem, you can ask the same few questions. What can I reach from
here? Is there a circle? In which order? What is the shortest way? A few methods, each about ten lines of code, answer them.

**After this module** you can say how much memory a graph needs and find one wrong value among a billion with 61 hashes. You can find garbage and
deadlocks, put jobs into a right order, and name the chain that decides how long they take. You can find a fastest route by hand and *prove* that it is
the fastest. And you can describe a protocol or a text pattern as a machine with a few states.

**Before you start:** you need powers and logarithms, in the sense of "how often can I halve it?" ([Logarithms](../exponents_logs/README.md#logarithms)).
The proofs use [Proof by contradiction](../logic_proof/README.md#proof-by-contradiction) and [Induction](../logic_proof/README.md#induction). Quick test: if
$2^{10} = 1024$, $\log_2 1024 = 10$ and "the smallest of 7, 3 and 5 is 3" make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Nodes, edges and degrees](#nodes-edges-and-degrees) | Does the road map of the whole world fit into one computer? |
| [Trees](#trees) | How do you find one wrong value among a billion by sending only 2 KB? |
| [Reachability and cycles](#reachability-and-cycles) | Which memory can be freed, and which transactions wait for ever? |
| [DAGs, topological order and the critical path](#dags-topological-order-and-the-critical-path) | How long does a build take if you have as many machines as you like? |
| [Shortest paths](#shortest-paths) | How can you be sure that no route is faster, without trying them all? |
| [State machines](#state-machines) | How can one short text pattern stop the servers of a whole company? |

| File | What it shows |
|---|---|
| `graph_visual.cpp` | **Step by step in your terminal:** seven small graphs, solved by hand, one step at a time. You can guess before each answer. |
| `city_search.cpp` | Dijkstra and A&ast; on a city map in your terminal. Change how good the guess is, and see when the search gets fast and when it gets wrong. |
| `pattern_race.cpp` | One text pattern against longer and longer texts. Put in your own pattern and find out whether it explodes. |
| `graph.hpp` | A graph and its searches: breadth first, depth first, topological order, critical path, Dijkstra and A&ast;. |
| `trees.hpp`, `machines.hpp` | A tree of hashes and a prefix tree. State machines and a small regular-expression engine. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module graphs`). |
| `graphs_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the lessons build on each other, so take them from top to bottom. After each lesson do its steps in `./run graphs/graph_visual`
(the third lesson has two steps, every other lesson has one). Do the [mixed practice](#mixed-practice) on another day.

---

## Nodes, edges and degrees

**The question.** You want to plan routes for the whole world. Its road map has about 500 million crossings. Does it fit into the memory of one
computer? Guess: a few gigabytes, a few terabytes, or much more?

**Small example.** Here is a map with 7 places and 9 roads.

![Seven places connected by nine roads, and the same map as a table with 18 blue cells](images/road_map.svg)

**What to look at:** on the left, the number in a circle says how many roads end there. On the right, a blue cell means "there is a road". Every road is
*one* line on the left and *two* cells on the right, because you can drive in both directions.

There are two ways to store this map:

- **A table** with a row and a column for every place. That is $7 \cdot 7 = 49$ cells, and 31 of them are empty.
- **A list for every place**, for example "S: A, B, E". All lists together have $3 + 3 + 3 + 3 + 3 + 1 + 2 = 18$ entries: twice the number of roads.

Now the world. It has about 1.1 billion one-way roads (a road for both directions counts as two). So on average only 2.2 of them leave a crossing. Take
12 bytes for each road and 12 bytes for each crossing. The lists need $13.2 + 6 = 19.2$ GB, and that fits into one ordinary server. The table would have
$(5 \cdot 10^8)^2 = 2.5 \cdot 10^{17}$ cells. Even with one *bit* per cell that is 31 million GB.

So the number of crossings is not the problem. What counts is how many roads each one has.

**In symbols.** A **graph** $G = (V, E)$ is a set $V$ of **nodes** (other names: *vertices*, *points*) and a set $E$ of **edges** (other names: *links*,
*arcs*). Every edge connects two nodes. The **degree** of a node $v$, written $\deg(v)$, is the number of edges that end at it. $\lvert E \rvert$ is
the number of edges, $\lvert V \rvert$ the number of nodes.

```math
\sum_{v \in V} \deg(v) = 2 \, \lvert E \rvert
```

"Add the degrees of all nodes, and you get two times the number of edges." On the map: $18 = 2 \cdot 9$. (This is called the **handshake lemma**:
every handshake needs two hands.)

If an edge has a direction, draw an arrow and write $u \to v$. Then the graph is **directed**. "Ana follows Ben", "service A calls service B" and "a
payment can go from *open* to *paid*" are arrows. A node now has arrows that leave it and arrows that arrive.

More words that you will meet:

| Word | Meaning | On the small map |
|---|---|---|
| **path** | edges one after the other, from one node to another | S–B–D–T |
| **distance** in steps | the number of edges of the shortest path | from S to T: 3 |
| **diameter** | the largest distance between two nodes | 4, from E to T |
| **connected component** | a group of nodes that can all reach each other, and nobody else | the whole map. Without the road S–E there are two |
| **complete graph** | every node is linked with every other one | 7 places would need $7 \cdot 6 / 2 = 21$ roads ([why](../counting/README.md#counting-links-and-pairs)) |
| **cut** | the edges between two parts of the graph | only two roads, A–C and B–D, join the left and the right part |

Three examples. Link two accounts when they share a phone or an address. A connected component is then a group that may work together, even if its first
and its last account share nothing
([fraud detection](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#7-scaling-and-evolution)). And a small cut is a
good place to divide work. Route planners cut a road map along rivers and mountains, because only a few roads cross them
([maps](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#61-shortest-paths-at-continental-scale)). 128 machines in
two data centres pass data around in a ring. Sorted by data centre, only 2 links of the ring go from one to the other. If the data centres alternate,
all 128 do ([training platform](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#variants-to-practice)).

**Why a few long links are enough.** A vector index finds the stored vectors that are nearest to a given one. It links every vector with about 32
others. A search starts somewhere and walks along the links, each time a bit nearer to its goal. There are 100 million vectors. Why does the walk not
take thousands of steps?

![A ring with and without long links, and the number of steps for more and more long links](images/small_world.svg)

**What to look at:** in the first ring everybody knows only the neighbours, and the goal is 12 steps away. Five long links make it 5 steps. On the right, a
ring of 1,000 nodes, each linked with the two nearest ones on both sides. Without long links the average distance is 125 steps. 100 long links are only
5% more links, and the average falls to 11.

On a ring, every step reaches the same number of new nodes, so the reach grows like a straight line. With links in random directions, every step
*multiplies* the reach. A graph in which every node has only a few links, but is only a few steps away from every other one, is called a **small
world**. If the index lies on a disk, every step is one read, so fewer steps mean a faster answer
([vector search](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#61-the-ann-index-hnsw-vs-ivf-pq-vs-diskann-with-memory-math)).

**Why it is true.**

- *The degrees.* Put a ticket on each end of every edge and count the tickets in two ways. By edges: 2 tickets each, together $2 \lvert E \rvert$. By nodes:
  $\deg(v)$ tickets at the node $v$. These are the same tickets, so the two numbers are equal. (An arrow leaves one node and arrives at one. So all
  leaving arrows together are $\lvert E \rvert$, and all arriving arrows too.)
- *The steps.* Suppose no node has more than $k$ links. After one step you can be at $k$ nodes at most, after two steps at $k \cdot k$, after $h$ steps
  at $k^h$. With $k = 32$, five steps reach at most $1 + 32 + 32^2 + \dots + 32^5 = 34.6$ million nodes. So among 100 million vectors some are at least
  6 steps away, however clever the links are. Links in random directions come *close* to this limit. That is only measured here, not proved. With 50,000
  nodes and 16 random links for each of them, the limit says at least 4 steps, and the farthest node was 5 steps away.

**Careful.** *"A has a link to B, so I can get from B to A."* Not if links are arrows. In one experiment every new vector was linked only to older ones.
From the starting point nothing newer could be reached, and the search found 0% of the right answers
([search and geo](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#83-hnsw-a-navigable-small-world-graph-with-a-skip-list-hierarchy)).

**Your turn.** (a) You have 9 servers. Can you connect them so that every server has a cable to exactly 3 others? (b) An index has 100 million vectors. Each
one keeps a list with the numbers of 32 neighbours, 4 bytes per number. How much memory do the lists take?

<details><summary>Answer</summary>

(a) No. That would be $9 \cdot 3 = 27$ ends of cables. Every cable has two ends, so the number of ends is always even. With 10 servers it works: 15 cables.

(b) $10^8 \cdot 32 \cdot 4 = 1.28 \cdot 10^{10}$ bytes, 12.8 GB.

</details>

**Where it is used.**
[maps: the road network of the world in the memory of one server](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#2-back-of-the-envelope-estimates) ·
[recommendations: 12.8 GB of links](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#2-back-of-the-envelope-estimates) ·
[search and geo: an index that is a small world](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#83-hnsw-a-navigable-small-world-graph-with-a-skip-list-hierarchy) ·
[case studies: a social network stored as objects and typed edges](https://github.com/aman1117/system-design/blob/main/case_studies/architectures.md#4-meta-memcache-and-tao-a-cache-in-front-of-mysql-that-became-a-graph-store) ·
[video calls: everybody sends to everybody](https://github.com/aman1117/system-design/blob/main/interviews/32-video-conferencing.md#61-media-topology-and-sfu-capacity)

---

## Trees

**The question.** Two data centres each hold a copy of the same table with a billion values. One write got lost, so one value is different. Nobody knows
which one. How much data must they exchange to find it? Guess: 100 GB, 1 GB, or 2 KB?

**Small example.** Take 8 values. Copy 1 computes a **hash** of every value: a short fingerprint of the text, here with the function SHA-256. Equal
texts have equal hashes, and nobody can find two different texts with the same hash ([Hash functions](../number_theory/README.md#hash-functions)). Then
it joins the hashes in pairs and hashes every pair again, until only one hash is left. Copy 2 does the same.

![Two trees of hashes that differ in one value and in the four hashes above it](images/merkle.svg)

**What to look at:** these are the first four digits of the real hashes (with one extra byte in front of each text, explained below). One wrong value
changes its own hash and the hashes above it, and nothing else.

Copy 1 sends its top hash. It is different, so copy 1 sends the two hashes below. The left one is equal. So all four values below it are equal, and
nobody has to look at them. Go on where it is red: $1 + 2 + 2 + 2 = 7$ hashes, and the wrong value is found.

With 8 values you save almost nothing. But twice as many values cost only one more round with 2 hashes. A billion is about $2^{30}$, so
$1 + 2 \cdot 30 = 61$ hashes are enough. With 32 bytes each that is 2 KB. Such a tree of hashes is called a **Merkle tree**.

**In symbols.** A **tree** is a graph with one special node, the **root**, and exactly one path from the root to every other node (without turning
back). The node above is the *parent*, the nodes directly below are the *children*. A node without children is a **leaf**, the others are *inner nodes*.
The **depth** of a node is the number of steps from the root. The number of children per node is the **branching factor** $b$, also called *fan-out*.

```math
\begin{aligned}
\text{leaves of a full tree with depth } D &= b^D && 2^3 = 8 \\
\text{depth that is enough for } n \text{ leaves} &= \lceil \log_b n \rceil && \lceil \log_2 8 \rceil = 3 \\
\text{edges} &= \text{nodes} - 1 && 14 = 15 - 1 \\
\text{nodes, if every inner node has at least 2 children} &\le 2n - 1 && 15 \le 2 \cdot 8 - 1 \\
\text{hashes that find } d \text{ wrong values} &\le 1 + 2 d D && 7 \le 1 + 2 \cdot 1 \cdot 3
\end{aligned}
```

"With $b$ children per node, $D$ steps lead to $b$ to the power $D$ leaves. Backwards, $n$ leaves need the logarithm of $n$ to the base $b$, rounded up."
(*Full* means: every inner node has all its $b$ children, and all leaves have the same depth. The last line is for hashes in pairs, $b = 2$.)

**Why it is true.**

- *Leaves.* The root is 1 node. Every level has $b$ times as many nodes as the level above. After $D$ levels that is $b \cdot b \cdots b = b^D$. This is
  enough for $n$ leaves if $b^D \ge n$, so if $D \ge \log_b n$. Rounding up gives the smallest whole number.
- *Edges.* Every node except the root has exactly one edge that leads up to its parent. So there is one edge less than nodes.
- *At most* $2n - 1$ *nodes.* Let there be $n$ leaves and $m$ inner nodes. Count the children: every inner node has at least 2, so there are at least $2m$.
  But the children are all nodes except the root, that is $n + m - 1$. So $2m \le n + m - 1$. Take $m$ away on both sides: $m \le n - 1$. Together
  $n + m \le 2n - 1$.
- *Equal hashes, equal values.* If two nodes have the same hash, then the same text was hashed, so both children have the same hashes. Repeat this with the
  children, down to the values.
- *Hashes to send.* A wrong value changes one node per level: those on its way to the root. So $d$ wrong values make at most $d$ red nodes on each
  level. Every red node costs 2 hashes in the next round, and there are $D$ such rounds. Add 1 for the root.

**Wide trees: how a database finds one row.** An index is a tree, too. Every node is a page of 8 or 16 KB with hundreds of pointers. One billion rows
with 100 rows per page fill 10 million leaf pages. How many levels do you need above them?

| Pointers per page | 2 | 16 | 100 | 500 |
|---|---|---|---|---|
| Levels above 10 million leaves, $\lceil \log_b 10^7 \rceil$ | 24 | 6 | 4 | 3 |

So with 500 pointers, $3 + 1 = 4$ pages lead from the root to any of the billion rows. This is called a **B-tree**. All its leaves have the same depth,
so every look-up costs the same. This stays true when rows are added. A page that gets too full is split into two halves, and its parent gets one more
child. If the *root* is split, a new root is put on top. So the tree grows at the top, and all leaves get one level deeper at the same moment. Databases
that never overwrite a page copy the way from the leaf to the root for every change: about as many pages as the tree has levels, not the whole tree
([storage engines](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#9-btrees-pages-fan-out-splits-and-the-buffer-pool)).

**Trees of letters.** A search box suggests words while you type. Its words are stored in a **prefix tree** (or *trie*, say "try"):

![A prefix tree for six words with one letter per step, and the same tree with chains merged](images/prefix_tree.svg)

**What to look at:** green nodes are the ends of words. The red way is what somebody has typed so far: *car*. All words that begin with *car* hang below
this node. On the right, chains without a fork became one step.

A look-up visits as many nodes as you have typed letters, even if there are millions of words. And how large is the tree on the right? Every leaf is the
end of a word. So $n$ words make at most $n$ leaves, and at most $n - 1$ forks. (The proof above still works: a node with only one child adds 1 on both
sides.) The ends of words, the forks and the root are together at most $n + (n - 1) + 1 = 2n$ nodes
([typeahead](https://github.com/aman1117/system-design/blob/main/interviews/08-typeahead.md#2-back-of-the-envelope-estimates)).

**Which nodes first?** Two orders are used everywhere:

- **Children first.** The hash of a node needs the hashes of its children. In the same way, the ten best words below a node are the best ones from the
  lists of its children and its own word. So finish all children before their parent. (This is called *post-order*.)
- **Parent first.** A key unlocks the keys below it, a folder passes its permissions on. (This is called *pre-order*.) In this order everything below a
  node comes directly after it, in one block. A shared text editor uses this to skip a letter together with everything that was typed after it
  ([replication](https://github.com/aman1117/system-design/blob/main/replication/README.md#12-collaborative-text-rga-vs-operational-transformation)).

**A proof that something is in the list.** You know only the top hash 5881 of copy 1. Somebody claims that "fay has 60" is its 6th value. Ask for
three hashes: 2f0c, a1af and 0164. These are the **siblings** on the way up (a sibling is the other child of the same parent). You hash "fay has 60"
yourself, join it with the first one and hash, join with the second one and hash, then the third. (The place in the list tells you which one stands on
the left.) If you get 5881, the claim is true. (Compare all 64 digits of the real hash. With only four, somebody could try other values until the result
fits.) A list with $n$ values needs at most $\lceil \log_2 n \rceil$ hashes for this: 20 for a million.

If you want to compute these hashes yourself: put a byte 0 in front of a value, and a byte 1 in front of two joined hashes (32 bytes each). Without this
byte, somebody could show you two joined hashes and claim that they are a value ([Hash functions](../number_theory/README.md#hash-functions)).

**More trees:**

| Tree | A node is … | What you get |
|---|---|---|
| request trace | one call. Its parent is the caller | the numbers of the parents turn a list of records into one tree ([observability](https://github.com/aman1117/system-design/blob/main/observability/README.md#9-distributed-tracing)) |
| call tree | a service. Its children are the services that it needs | the availability, children first: its own value times those of its children, if they fail independently ([architecture](https://github.com/aman1117/system-design/blob/main/architecture/README.md#1-monolith-modular-monolith-microservices-what-a-boundary-costs)) |
| filter or formula | "and", "or", "=". Its parts are the children | the filter of a user is joined to "only your own company" as a tree, not as a text. So a bracket in it can't end the other filter ([security](https://github.com/aman1117/system-design/blob/main/security/README.md#10-multi-tenant-isolation-tenant-ids-everywhere-row-level-security)) |
| keys | a key that unlocks the keys below | destroy the key of one customer, and everything below is unreadable ([security](https://github.com/aman1117/system-design/blob/main/security/README.md#12-encryption-at-rest-kms-envelope-encryption-rotation-and-crypto-shredding)) |
| folders | a folder | a file at depth $d$ needs $d$ look-ups ([object storage](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#variants-to-practice)) |

**Careful.** Two traps:

- *"It is a tree, so it is fast."* Put 1, 2, 3, …, 1000 into a simple search tree (smaller to the left, larger to the right). Every node gets only one
  child, and the tree is a chain of depth 999. In random order the depth is about 21. A tree is fast only if it is **balanced**. B-trees are, whatever
  the order.
- *"A Merkle tree always saves data."* If many values differ, almost every node is red ([Balls into bins](../probability/README.md#balls-into-bins)
  tells you how many). Then you send the whole tree *and* the values.

**Your turn.** 100,000 people watch a live video. One server can send the stream to 50 others, or to 50 viewers. How many steps lead from the first
server to a viewer, and how many servers do you need?

<details><summary>Answer</summary>

$50^2 = 2{,}500$ is too small and $50^3 = 125{,}000$ is enough, so 3 steps. The last servers must feed all viewers: $100{,}000 / 50 = 2{,}000$ servers.
They are fed by $2{,}000 / 50 = 40$ servers, and these by 1. Together 2,041 servers, and none sends more than 50 copies.

</details>

**Where it is used.**
[replication: find the keys that differ, with hash trees](https://github.com/aman1117/system-design/blob/main/replication/README.md#anti-entropy-with-merkle-trees-hours-to-days) ·
[security: prove that a log was never changed](https://github.com/aman1117/system-design/blob/main/security/README.md#16-audit-logs-and-transparency-hash-chains-and-merkle-trees) ·
[storage engines: four pages for a billion rows](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#9-btrees-pages-fan-out-splits-and-the-buffer-pool) ·
[search and geo: an answer for every keystroke](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#9-typeahead-answering-every-keystroke) ·
[video calls: one speaker, 100,000 viewers](https://github.com/aman1117/system-design/blob/main/interviews/32-video-conferencing.md#64-cascaded-sfus-meeting-placement-and-large-meetings)

---

## Reachability and cycles

**The question.** A program uses seven blocks of memory, A to G. Some blocks hold pointers to others. Only A is still used by the program itself. Which
blocks can be freed? `std::shared_ptr` counts how many pointers point to a block and frees it when the count is 0. Is counting enough?

**Small example.** Draw an arrow when a block holds a pointer to another one: A → B, A → C, B → D, C → D, D → E, E → B, F → G and G → F.

*What can I reach from A?* Keep a waiting line, a **queue**, and put A into it. Then repeat: take the node that has waited longest, follow its arrows,
and put every node that is *new* at the end of the line.

![Six pictures of a breadth-first search that starts at A](images/bfs_steps.svg)

**What to look at:** orange nodes wait, the green one is taken now, blue ones are finished. In step 5 the arrow from E leads back to B. But B is known
already, so nothing happens. Without this check the search would run around B, D, E for ever.

The search reaches B, C, D and E, but not F and G. No way leads to them, so nobody can ever use them again. They are **garbage**. But they point at each
other, so each of them has the count 1 and is never freed. Counting is not enough. (In C++, one of the two pointers should be a `std::weak_ptr`.
Languages with a garbage collector search instead. They mark everything that can be reached and free the rest: *mark and sweep*.)

This method is called **breadth-first search** (BFS). You also get the distances: B and C are 1 step away from A, D is 2 steps away, E 3
([why](#shortest-paths)).

*Is there a circle?* Now an arrow means "waits for". Seven transactions want locks in a database, and T1 waits for locks of T2 and T3. Who will wait for
ever? In this **wait-for graph** go *deep*: follow one arrow, then an arrow from there, and so on. Go back only when nothing new is left. If some nodes
are still new at the end, start again at one of them.

![Six pictures of a depth-first search that finds the circle T3, T5, T6](images/dfs_steps.svg)

**What to look at:** the orange chain is the current path, and the green node is its end. Grey nodes are finished: everything behind them has been
searched. In step 3 an arrow leads to the grey T4. That is harmless, only a second way to T4. In step 6 an arrow leads to T3, and T3 is still on the
path. This closes a circle.

T3, T5 and T6 wait for each other: a **deadlock**. T1 and T7 are not on the circle, but they wait for it, so they never finish either. The database
cancels one transaction of the circle, and then all the others can go on. This method is called **depth-first search** (DFS).

**In symbols.** $u \leadsto v$ ("v can be reached from u") means that there is a path from $u$ to $v$ along the arrows. The path may be empty, so
$u \leadsto u$ is always true.

```math
\begin{aligned}
R(s) &= \{ v \in V : s \leadsto v \} && R(A) = \{A, B, C, D, E\} \\
\text{garbage} &= V \setminus R(\text{roots}) && \{F, G\} \\
\text{cycle} & : \ v \to \dots \to v && T_3 \to T_5 \to T_6 \to T_3
\end{aligned}
```

"R of s is everything that can be reached from s. The *roots* are the blocks that the program itself uses, here only A. Garbage is all the rest. A
**cycle** is a path with at least one arrow that ends where it began."

The relation $\leadsto$ is **transitive**: if it contains "a to b" and "b to c", it also contains "a to c". The arrows plus everything that follows from
them by this rule are called the **transitive closure** of $\to$. ($\leadsto$ also contains "a to a" for every node.) "Happened before" in a distributed
system is another example ([Partial orders and happens-before](../sets_orders/README.md#partial-orders-and-happens-before)).

Both searches take every node at most once and follow every arrow at most once. That is $O(\lvert V \rvert + \lvert E \rvert)$ steps
([Big-O](../complexity/README.md#big-o)).

**Why it is true.**

*Breadth-first search finds everything that can be reached, and nothing else.*

1. Nothing else: a node gets into the line only because an arrow of a found node leads to it. So there is a path to it.
2. Everything: suppose some node can be reached but is never found. Walk along a path from $s$ to it, and stop at the first node $y$ that was not found.
   The node $x$ just before $y$ was found. So at some time $x$ was taken, and then all its arrows were followed, also $x \to y$. So $y$ was found.
   Contradiction. ∎

*Depth-first search meets a node of its own path exactly when there is a cycle.*

1. The path is a chain of arrows. If an arrow from its end leads back to a node of the path, this part of the chain is a cycle.
2. Now suppose there is a cycle. Let $v$ be the first of its nodes that the search enters, and let $u$ be the node just before $v$ on the cycle, so
   $u \to v$. When the search enters $v$, all other nodes of the cycle are new. It leaves $v$ only after it has entered everything that can be reached
   from there through new nodes (as in step 2 above). So it enters $u$ while $v$ is still on the path, and then it meets the arrow $u \to v$. ∎

*A rule that makes deadlocks impossible.* Number all locks, and let everybody ask for them **in increasing order**. Let $m(X)$ be the largest number
among the locks that the transaction $X$ holds (0 if it holds none). When $X$ waits for the lock $r$, and $Y$ holds it, then

$$m(X) < r \le m(Y)$$

The first part is the rule: $X$ asks only for larger numbers. The second part is true because $Y$ holds $r$. So $m$ grows along every "waits for" arrow.
After one round on a cycle you would be back at the start with a larger number than before. That is impossible, so there is no cycle. ∎

**The same two questions elsewhere:**

| Arrow | Question |
|---|---|
| document → folder → group → group → person | *Can I get from the document to Carol?* Then she may read it. Groups may contain each other, so the search must notice its own path. ([security](https://github.com/aman1117/system-design/blob/main/security/README.md#8-zanzibar-from-scratch-relation-tuples-rewrites-check-and-expand)) |
| service → what it needs | *Is there a cycle?* The monitoring runs on the network that it watches. When the network fails, nobody can see why. ([postmortems](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#the-recovery-dependency-cycle)) |
| event – event, if less than a fixed gap lies between them | *Which events belong together?* They form a session. One late event in the gap can join two sessions. ([stream processing](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#8-windows-tumbling-sliding-session)) |
| result → the data it was computed from | *What can I reach from a lost part?* At most this has to be computed again. ([stream processing](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#4-dataflow-engines-spark-and-the-dag)) |
| page → the pages it links to | A simple crawler works like BFS. The links of one site stand together, so it asks the same server again and again. ([web crawler](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#61-the-url-frontier-priority-and-politeness-at-once)) |

**Try, and take it back.** Depth-first search also solves puzzles: choose a step, go on from there, and undo the choice if it leads nowhere. This is called
**backtracking**. A program that checks the answers of a database works like this. It looks for an order of the operations that explains every answer
([consensus](https://github.com/aman1117/system-design/blob/main/consensus/README.md#3-checking-linearizability-is-this-history-legal)).

**Careful.** *"The search comes to a node that it has seen before, so there is a cycle."* No. T4 had been seen before, and two ways to T4 are no cycle.
Only a node on the *current path* closes one. A program with a single mark "seen" reports deadlocks that do not exist.

**Your turn.** Six transactions: P waits for Q. Q waits for R and S. S waits for U. U waits for Q. V waits for R. R waits for nobody. Who finishes
without help? Where is the cycle? Which one would you cancel?

<details><summary>Answer</summary>

R finishes, and then V. The cycle is Q → S → U → Q. P waits for Q, so P is stuck too. Cancel any one of Q, S and U, and the others can finish.
Cancelling P would not help: it is not on the cycle.

</details>

**Where it is used.**
[databases: cycles in the wait-for graph](https://github.com/aman1117/system-design/blob/main/databases/README.md#7-two-phase-locking-serializability-by-waiting) ·
[blob storage: count the references, or search for them](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#9-reference-counting-garbage-collection-and-the-dedup-race) ·
[ticket booking: lock the seats in the order of their numbers](https://github.com/aman1117/system-design/blob/main/interviews/14-ticket-booking.md#62-seat-holds-with-a-ttl-without-double-sale) ·
[cluster scheduler: two jobs that each hold half of the GPUs](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#64-scheduler-architecture-throughput-and-gang-scheduling) ·
[file sync: blocks that no file needs any more](https://github.com/aman1117/system-design/blob/main/interviews/11-file-sync.md#64-block-storage-dedup-scope-and-garbage-collection)

---

## DAGs, topological order and the critical path

**The question.** A build server runs six jobs, and some of them need the result of others. All jobs together take 21 minutes, but you have as many
machines as you like. How long does the build take? And which job would you make faster?

**Small example.** An arrow means "must be finished before".

```mermaid
flowchart LR
    checkout["checkout<br/>2 min"] --> lint["lint<br/>3 min"]
    checkout --> compile["compile<br/>5 min"]
    compile --> test["test<br/>6 min"]
    compile --> package["package<br/>4 min"]
    lint --> deploy["deploy<br/>1 min"]
    test --> deploy
    package --> deploy
```

*First an order.* Count for every job how many inputs are missing. Take a job with 0. Every job behind its arrows now misses one input less. Repeat.

![Six pictures: the jobs are taken one after the other and the numbers of missing inputs go down](images/order_steps.svg)

**What to look at:** orange jobs have all their inputs. After *checkout* there are two of them, so you may choose. That is why there are several right
orders. The number at *deploy* goes down from 3 to 0. Only then can it run.

*Then the time.* Every job starts as soon as its last input is ready.

| Job | It can start when … | Start | End |
|---|---|---|---|
| checkout | at once | 0 | 2 |
| lint | checkout is ready | 2 | 5 |
| compile | checkout is ready | 2 | 7 |
| test | compile is ready | 7 | 13 |
| package | compile is ready | 7 | 11 |
| deploy | lint (5), test (13) and package (11) are ready | 13 | 14 |

The build takes 14 minutes.

![Two time charts: the critical path has 14 minutes, and 12 minutes after the tests became faster](images/critical_path.svg)

**What to look at:** the red jobs form a chain without a gap. The grey parts are free time: *lint* could take 8 minutes longer, and nobody would notice.
On the right, the tests are 4 minutes faster. The build gains only 2 minutes, because now another chain is the longest.

**In symbols.** A directed graph without cycles is a **directed acyclic graph**, or **DAG** ("acyclic" means "without a cycle"). A **topological order**
is a list of all nodes in which every arrow points forward. With $\mathrm{pos}(v)$ for the place of $v$ in the list:

```math
u \to v \quad \Longrightarrow \quad \mathrm{pos}(u) < \mathrm{pos}(v)
```

"If there is an arrow from u to v, then u stands before v."

Let $t_v$ be the time that job $v$ needs. If it starts as early as possible, it ends at the time

```math
T(v) = t_v + \max_{u \to v} T(u)
```

"Its own time, plus the end of the slowest job that it waits for." (If it waits for nobody, the maximum is 0.) For *deploy*: $1 + \max(5, 13, 11) = 14$.
Compute the $T(v)$ in a topological order, and you always have the numbers that you need. The largest $T(v)$ is the length of the longest path (add the
times of its jobs). This path is called the **critical path**.

**Why it is true.**

*A topological order exists exactly when there is no cycle.*

1. In such an order, the place grows along every arrow. On a cycle it would have to be larger than itself. So there is no cycle. (You know this argument
   from the numbered locks in the [last lesson](#reachability-and-cycles).)
2. Now let there be no cycle. Then some node has no arriving arrow. Why? Suppose that every node has one. Start anywhere and walk backwards along
   arriving arrows. After as many steps as there are nodes you have visited one node more than there are, so one of them twice
   ([The pigeonhole principle](../counting/README.md#the-pigeonhole-principle)). That is a cycle. Contradiction. So put a node without arriving arrows
   first and remove it. All its own arrows point forward, and the rest has no cycle either. Repeat until nothing is left
   ([Induction](../logic_proof/README.md#induction)). ∎

So if the counting method gets stuck, and every job that is left still misses an input, then there is a cycle. This is how tools find a "circular
dependency".

*No plan is faster than the longest path, and our plan is exactly that fast.*

1. The jobs of a path run one after the other. So every plan needs at least the time of every path.
2. In our plan a job starts at the moment when its last input is ready. Begin at the job that ends last. Go back to its last input, then to the last
   input of that one, and so on until time 0. This is a path without a gap, so our plan takes exactly as long as *this* path. And no path is longer than
   the longest one. ∎

**Backwards through a neural network.** A program computes $a = w \cdot x$, then $c = a + b$, then $L = a \cdot c$:

```mermaid
flowchart LR
    w["w = 2"] --> a["a = w · x = 6"]
    x["x = 3"] --> a
    a --> c["c = a + b = 7"]
    b["b = 1"] --> c
    a --> L["L = a · c = 42"]
    c --> L
```

To learn how $L$ reacts to $w$, gradients travel *against* the arrows. In $L = a \cdot c$, one more $a$ gives $c = 7$ more, and one more $c$ gives $a = 6$
more. In $a = w \cdot x$, one more $w$ gives $x = 3$ more. A node may pass its gradient on only when everything that uses the node has reported. So walk
through a topological order backwards: L, c, a, w. Then $a$ gets 7 directly from $L$ and 6 through $c$, together 13, and $w$ gets $13 \cdot 3 = 39$. If
$a$ goes before $c$, only the 7 has arrived, and $w$ gets 21. That is wrong, and no error message tells you
([autograd](https://github.com/aman1117/ml/blob/main/autograd/README.md#5-why-the-reverse-order-works)).

**One cell of a spreadsheet changes.** Which cells must be computed again? Only those that can be reached from it along the arrows "is used by". And in
which order? In a topological order, so every cell is computed once, from finished inputs. All other cells keep their values
([collaborative editor, variant 2](https://github.com/aman1117/system-design/blob/main/interviews/20-collaborative-editor.md#variants-to-practice)).

**Can this be explained one after the other?** Databases use arrows, too: $T_1 \to T_2$ means "T1 must come before T2", for example because T1 read a
value before T2 changed it. These arrows form the *serialisation graph*. A mixed run is fine if all its transactions can be put into one line that
respects every arrow. By the first proof this works exactly when there is no cycle. The smallest cycle is $T_1 \to T_2 \to T_1$: each of the two read
something that the other one then changed
([databases](https://github.com/aman1117/system-design/blob/main/databases/README.md#9-serializable-snapshot-isolation-si-plus-the-missing-read-check)).

**A pipeline of GPUs.** A large model is cut into 3 stages, one per GPU, and the data into 4 pieces. A piece can enter a stage when it has left the
stage before *and* when the piece in front of it is gone.

![A grid of twelve jobs, and the same jobs in a time table with idle GPUs](images/pipeline.svg)

**What to look at:** on the left, every way from the first job to the last goes 3 steps to the right and 2 steps down. So all paths have 6 jobs, and
every job is critical. On the right, the same jobs in time: every GPU works for 4 steps and waits for 2.

In general, $m$ pieces and $p$ stages take $m + p - 1$ steps, and every GPU works in $m$ of them. So the idle part is $\frac{p - 1}{m + p - 1}$. Here it is
$2/6$. With $p = 4$ and $m = 8$ it is $3/11$, about 27 percent. More pieces make it smaller.

**A path limits the speed, however many machines you have.** A recurrent network reads 1,000 words one after the other. It is often drawn with a loop,
because it uses its own last result. Draw one copy of it for every word, and the loop becomes a chain
([rnn](https://github.com/aman1117/ml/blob/main/rnn/README.md#unrolling)). Step $t$ needs step $t - 1$, so the longest path has 1,000 steps. In a
transformer every word looks directly at every earlier word: one step
([why transformers](https://github.com/aman1117/ml/blob/main/transformer/README.md#1-why-transformers)).

**Careful.** *"Make the slowest job faster, and everything gets faster."* Only if it lies on the critical path. And even then only until another path is
the longest one: 4 minutes less for the tests were 2 minutes less for the build. (If you do not have enough machines, the sum of all jobs counts, too.
See
[Limits of parallel speed-up](../complexity/README.md#limits-of-parallel-speed-up).)

**Your turn.** A web page first checks the login (4 ms). Then it makes three calls at the same time: recommendations (43 ms), catalogue (12 ms) and cart
(9 ms). When all three are back, it asks for the prices (12 ms). Then it needs 3 ms to build the page. (a) How long does the page take? (b) What do you
gain if the catalogue becomes twice as fast? (c) And the recommendations?

<details><summary>Answer</summary>

(a) $4 + 43 + 12 + 3 = 62$ ms. (b) Nothing. The page waits for the recommendations anyway. (c) $43 / 2 = 21.5$ ms less: 40.5 ms.

</details>

**Where it is used.**
[observability: which call made the request slow?](https://github.com/aman1117/system-design/blob/main/observability/README.md#9-distributed-tracing) ·
[autograd: why the reverse order works](https://github.com/aman1117/ml/blob/main/autograd/README.md#5-why-the-reverse-order-works) ·
[distributed: the idle part of a pipeline](https://github.com/aman1117/ml/blob/main/distributed/README.md#11-pipeline-parallelism) ·
[CI/CD: a workflow is a DAG of jobs](https://github.com/aman1117/system-design/blob/main/interviews/28-ci-cd-platform.md#1-clarify-the-problem) ·
[feature flags: flags that depend on flags must not form a loop](https://github.com/aman1117/system-design/blob/main/interviews/36-feature-flags.md#61-evaluation-semantics-and-deterministic-bucketing)

---

## Shortest paths

**The question.** This is the map of the first lesson, now with the minutes for every road (the first picture below). What is the fastest way from S to
T? Find one with your eyes. And how could you be sure that no way is faster, without trying them all?

**Small example.** The method of **Dijkstra** ("DIKE-stra") keeps one number for every place: the best time that is known so far. At the start it is 0
for S and ∞ ("no way known") for all others. Then repeat:

1. Among the places that are not final, take the one with the smallest time. This time is **final** now.
2. Look at its neighbours. Is the way through this place faster than what they had? Then write down the better time, and from where it came.

When T is taken, you are done.

![Dijkstra's method on the map, one picture per step](images/dijkstra_steps.svg)

**What to look at:** A gets 4 minutes first. In step 2 a better way through B appears: 3. T gets 12 first and then 10. So a number may still change
until its place is *taken* (green).

T got its 10 minutes from D, D its 7 from C, C from A, A from B, and B from S. Read this backwards: the fastest way is S–B–A–C–D–T with 10 minutes. It
has 5 roads. The ways with the fewest roads, S–B–D–T and S–A–C–T, take 11 and 13 minutes.

**In symbols.** The number on an edge is its **weight** or **cost**, $w(u, v)$. Let $d(v)$ be the best time known for $v$. When $u$ is taken, every
neighbour $v$ of $u$ gets

```math
d(v) \leftarrow \min \big( d(v), \ d(u) + w(u, v) \big)
```

"The old time, or the time to u plus the road from u to v, whichever is smaller." For A in step 2: $\min(4, 1 + 2) = 3$. A program finds the smallest
time quickly with a heap ([Sorting and merging](../complexity/README.md#sorting-and-merging)).

**Why it is true** that a time is final when its place is taken. First with the numbers of step 4. S, B and E are final, and A is taken with 3 minutes.
Could there be a faster way to A that we have not seen yet? It starts at S. At some point it leaves the final places and enters a place that is not
final. All these places have a time of at least 3, because 3 was the smallest. So this way has already used 3 minutes when it gets there. The rest of it
can't win any time back.

Now in general:

1. Suppose all times that are final so far are right. (At the start only S is, with 0. So this is [Induction](../logic_proof/README.md#induction).) Now
   $u$ is taken. Look at any way from S to $u$.
2. It begins at a final place and ends at $u$, which was not final before. Let $y$ be the first place on it that was not final, and $x$ the place just
   before $y$.
3. When $x$ was taken, $y$ got a time of at most $d(x) + w(x, y)$. No way reaches $x$ earlier than $d(x)$, because this time is right. So our way needs
   at least $d(x) + w(x, y) \ge d(y)$ minutes to reach $y$.
4. The method took $u$ and not $y$. So $d(y) \ge d(u)$.
5. The rest of the way, from $y$ to $u$, takes 0 minutes or more.

So no way to $u$ is faster than $d(u)$. And $d(u)$ is the time of a real way. ∎ Look at point 5: it needs that **no road has a negative cost**.

**A guess that saves work: A&ast;.** Dijkstra also took E, although E lies in the wrong direction. The search does not know where T is. So tell it. No
road is faster than 1 km per minute, so a place that is 10 km away from T in a straight line needs *at least* 10 minutes. Call this number $h(v)$:

| Place | S | A | B | C | D | E | T |
|---|---|---|---|---|---|---|---|
| $h(v)$: straight line to T in km, so minutes at least | 8 | 6 | 7 | 3 | 3 | 10 | 0 |

Now always take the place with the smallest $d(v) + h(v)$: "the time so far, plus the least that is still missing". This is the method **A&ast;** ("A
star").

![The method A star on the same map, one picture per step](images/a_star_steps.svg)

**What to look at:** every circle shows $d + h$. E has 2 + 10 = 12, but T is reached with 10. So E is never taken. The answer is the same.

![Three maps of a city with a river: the area that was searched without a guess, with an honest guess and with a guess that is too large](images/city.svg)

**What to look at:** the orange crossings were taken. An honest guess needs 382 of them instead of 2,570 and finds the same way. A guess that is too
large is even faster, but its way is not the best one. Try other numbers with `./run graphs/city_search --guess 1.5`.

*Why is the answer still right?* Give every road a new cost: the old cost, minus the progress that the road makes towards T.

$$w'(u, v) = w(u, v) - \big( h(u) - h(v) \big)$$

The road S–B costs $1 - (8 - 7) = 0$: it goes straight to the goal. The road S–E costs $2 - (8 - 10) = 4$: the wrong direction costs double.

1. Add up the new costs along a way from S to T. Every $h$ in the middle comes once with plus and once with minus, so it disappears. What is left is the old
   cost $- h(S) + h(T)$. So *every* way from S to T changes by the same amount, here by $-8$. The fastest one stays the fastest.
2. A&ast; takes the places in the same order as Dijkstra with the new costs, because the new time of $v$ is $d(v) + h(v) - h(S)$.
3. Dijkstra is right if no new cost is negative: $h(u) \le w(u, v) + h(v)$. For straight lines that is true: the straight line from $u$ to T is never longer
   than the way to $v$ and then the straight line from $v$ to T. ∎

In general the guess must never be larger than the true rest of the way. Such a guess is called **admissible** ("allowed"). The closer it is to the
truth, the less work there usually is. With $h = 0$ everywhere, A&ast; is Dijkstra.

*Why is that enough?* If point 3 fails for some road, a place may be taken too early. It is taken again when a better time is found. Suppose now that T
comes next, but its time is not the best one. Walk along a fastest way from S to T, up to the first place $v$ that was not yet taken with its best time.
The place before it was, so $v$ already has its best time and waits. (If there were a faster way to $v$, the whole way would be faster, too.) And $h(v)$
is not too large, so $d(v) + h(v)$ is at most the time of the fastest way. The number of T is larger. So $v$ comes next, and not T. Contradiction. ∎

**One loop, four searches.** You now know four methods, and they are the same loop. Only one line is different:

| Which waiting node is taken next? | Method | What it finds |
|---|---|---|
| the one that has waited longest | breadth-first search | the ways with the fewest edges |
| the newest one | depth-first search | cycles, but no shortest ways |
| the one with the smallest $d(v)$ | Dijkstra | the cheapest ways |
| the one with the smallest $d(v) + h(v)$ | A&ast; | the same, with less work |

(To find cycles, depth-first search needs two more things. A node that is found again while it waits becomes the newest one. And the search must note
when it leaves a node.)

Why does the first one find the fewest edges? Let every edge cost 1. When a node with $d(v) = k$ is taken, its new neighbours get $k + 1$. Nobody in the
line has more than that, because all of them were found from nodes with at most $k$. So the end of the line is the right place for the new ones, and the
node that has waited longest always has the smallest $d(v)$.
For equal costs, breadth-first search *is* Dijkstra's method.

**The idea in other places:**

- **The nearest restaurants.** Cut the map into boxes. Put boxes and restaurants into one queue, sorted by the smallest distance that is possible. When
  a box comes out, put its content in. When a *restaurant* comes out, it is certainly the next nearest one, because everything that still waits is at
  least as far away
  ([search and geo](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#12-quadtrees-cells-that-adapt-to-density)).
- **Keep only the best few: beam search.** A program writes a text word by word. The first word is "A" with probability 0.6 or "B" with 0.4. After A the
  best next word has 0.5, after B it has 0.9. If you always take the best word, you get $0.6 \cdot 0.5 = 0.30$. If you keep the best *two* beginnings,
  you find $0.4 \cdot 0.9 = 0.36$. This is fast, but it promises nothing: the best text may have been dropped early. Vector indexes also search like
  this. They stop when the nearest vector that still waits is farther away than the worst one they keep. With 10 candidates they find 74% of the right
  neighbours, with 80 candidates 98%
  ([search and geo](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#83-hnsw-a-navigable-small-world-graph-with-a-skip-list-hierarchy)).
- **Shortcuts.** C–D–T takes 4 minutes. Add a road C–T with 4 minutes that remembers what it stands for. No distance changes, but a search needs fewer
  steps. Map services compute such shortcuts for a whole continent in advance. Then one search looks at about 370 crossings instead of 9.4 million
  ([maps](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#61-shortest-paths-at-continental-scale)).
- **More than a place.** For an electric car, the rest of the way also depends on the battery. So let a node be a pair (place, battery). The graph gets
  larger, the method stays the same
  ([maps, variant 2](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#variants-to-practice)).
- **Pairs.** Driver 1 is 1 minute away from Ana and 2 from Ben. Driver 2 is 2 minutes away from Ana and 10 from Ben. If Ana gets the nearest driver, Ben
  waits 10 minutes: 11 together. The best pairs need $2 + 2 = 4$. This **assignment problem** can be solved with one shortest-path search per person
  ([ride hailing](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#62-matching-nearest-is-not-best)). If the edges also
  carry amounts, it is called **min-cost flow**
  ([cluster scheduler](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#61-multi-dimensional-bin-packing-and-scoring)).

**Careful.** *"Costs can be negative, too. A car that rolls downhill charges its battery."* Then Dijkstra can be wrong. Take S → A with cost 2, S → B
with 3 and B → A with −2. Dijkstra takes A with 2 and calls it final. But S → B → A costs only 1. For such graphs use the slower method of Bellman and
Ford: it goes through all edges again and again until nothing gets better. (If the costs of a cycle add up to less than 0, that never happens: every
round makes the way cheaper, and there is no cheapest one.)

**Your turn.** The road C–D is closed. (a) Do the steps of Dijkstra again. What is the fastest way now? (b) Is the answer of A&ast; with the old $h$
still right? (c) Now somebody builds a motorway on which you drive 2 km per minute. Is $h$ still allowed?

<details><summary>Answer</summary>

(a) S 0, B 1, E 2, A 3, C 6, D 8. T gets 12 through C and then 11 through D. The fastest way is S–B–D–T with 11 minutes.

(b) Yes. Closed roads and traffic jams only make ways longer. So a guess that was never too large is still never too large.

(c) No. With 2 km per minute, 10 km can take only 5 minutes. Divide all $h(v)$ by 2, and the guess is allowed again.

</details>

**Where it is used.**
[maps: routes over a whole continent](https://github.com/aman1117/system-design/blob/main/interviews/41-maps-navigation.md#61-shortest-paths-at-continental-scale) ·
[ride hailing: 15,000 arrival times per second](https://github.com/aman1117/system-design/blob/main/interviews/12-ride-hailing.md#14-follow-up-questions) ·
[proximity service: the nearest places without choosing a radius](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#62-density-choosing-the-radius) ·
[networking: the internet brings you to the site with the fewest networks on the way](https://github.com/aman1117/system-design/blob/main/networking/README.md#11-global-traffic-dns-based-gslb-anycast-and-failover) ·
[attention: beam search](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder)

---

## State machines

**The question.** The servers of Cloudflare stand between many websites and their visitors. On 2 July 2019 they were almost 100% busy for 27 minutes, all
over the world, and every website behind them showed an error page. The reason was one new text pattern in a rule against attacks. How can one line of
text do that? We first need a simple idea: a machine that remembers only in which *state* it is.

**Small example.** A service calls another service. If the other one is down, more and more calls only make it worse. So put a **circuit breaker** in
between. After two failures in a row it stops all calls. After 5 seconds it lets one call through as a test.

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Closed
    Closed --> Closed: works
    Closed --> OneFailure: fails
    OneFailure --> Closed: works
    OneFailure --> Open: fails
    Open --> HalfOpen: 5 s are over
    HalfOpen --> Closed: works
    HalfOpen --> Open: fails
```

(The black dot points to the first state. *Closed* means that the calls go through, as in an electric circuit.) Follow nine events with your finger:

| Event | (start) | works | fails | works | fails | fails | 5 s are over | fails | 5 s are over | works |
|---|---|---|---|---|---|---|---|---|---|---|
| State after it | Closed | Closed | OneFailure | Closed | OneFailure | **Open** | HalfOpen | **Open** | HalfOpen | Closed |

The breaker does not store its history. One of four words is enough to know what to do next.

**In symbols.** A **finite state machine** (or *finite automaton*) has a finite set of states, a start state $q_0$, and a table $\delta$ ("delta") that
names the next state:

```math
q_{t+1} = \delta(q_t, x_t)
```

"The next state depends on the state now and on the event, and on nothing else." In the example $\delta(\text{OneFailure}, \text{fails}) = \text{Open}$.

The states are the nodes of a directed graph, and every entry of the table is an arrow with an event on it. So you can use the tools of this module. A
state that can't be reached from the start is dead code. A state from which no way leads on is a trap. A social network punishes accounts in steps:
*good*, *warned*, *limited*, *suspended*, *terminated*. Its graph has a way back to *good* from every state, because punishments expire and wrong ones
can be taken back
([content moderation](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#64-enforcement-ladders-appeals-and-policy-versioning)).

**A machine that reads a text.** Now let the events be letters. Some states are *accepting*: if the text ends there, it fits the pattern. Such patterns
are written as **regular expressions**:

| Write | Meaning | Fits | Does not fit |
|---|---|---|---|
| `a*` | any number of a's, also none | the empty text, `a`, `aaa` | `b` |
| `a+` | at least one a | `a`, `aaa` | the empty text |
| `a?` | one a or none | the empty text, `a` | `aa` |
| `a\|b` | a or b | `a`, `b` | `ab` |
| `.` | any one character | `a`, `7`, `=` | `ab` |
| `[a-z]` | one of these letters | `k` | `K` |

The pattern ` ?[a-z]+` says: "perhaps a space, then at least one letter". A tokenizer cuts a text into words with patterns like this one
([tokenizer](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#5-pre-tokenization-the-regex)). As a machine:

```mermaid
stateDiagram-v2
    direction LR
    [*] --> Start
    Start --> Space: space
    Start --> Word: letter
    Space --> Word: letter
    Word --> Word: letter
    Word --> [*]: the text ends, it fits
```

If there is no arrow for a character, the text does not fit. Every character is one step, so a text with $n$ characters takes $n$ steps. Every pattern
that is made of the signs in the table can be turned into such a machine. You will see why at the end of this lesson.

**Many words in one pass.** A filter looks for 20,000 forbidden words. Do not read every text 20,000 times. Put all words into one
[prefix tree](#trees), and let the machine remember one thing: *the longest end of the text so far that is the beginning of a word*.

![A machine for the words cab and abc reads c, a, b, c and finds both words](images/two_words.svg)

**What to look at:** in a double circle a word is found. After c, a, b the machine has found *cab*. Then it reads another c. No word begins with *cabc*.
But the last two letters, *ab*, are the beginning of *abc*. So the machine jumps to the other branch and has found *abc*. It never goes back in the
text. (Its name is *Aho–Corasick automaton*. A
[logging platform](https://github.com/aman1117/system-design/blob/main/interviews/35-logging-platform.md#5-high-level-design) checks 20,000 rules per line like this.)

**Why it is true** that the state is all you have to remember. Suppose two different histories lead to the same state $q$. Now the same event $x$
happens in both. Both go to $\delta(q, x)$, so they are in the same state again. The same is true for the next event, and for every event after it
([Induction](../logic_proof/README.md#induction)). So: **same state, same future.** ∎ Three things follow:

- *After a crash.* Store the state, and you can go on. Or store the list of events and run through it again: you come to the same state. A half-finished
  trip booking over three services (a *saga*) continues like this
  ([architecture](https://github.com/aman1117/system-design/blob/main/architecture/README.md#6-sagas-business-transactions-across-services-without-2pc)),
  and so does the run of an agent ([LLM gateway](https://github.com/aman1117/system-design/blob/main/interviews/39-llm-gateway.md#5-high-level-design)).
- *Smaller machines.* Two states with the same future can be merged into one. Then a dictionary shares not only the beginnings of its words, but also
  the endings
  ([typeahead](https://github.com/aman1117/system-design/blob/main/interviews/08-typeahead.md#61-the-serving-structure-cache-the-top-k-at-every-node)).
- *What a machine can't do.* Suppose a machine with $k$ states could check brackets of any depth. Let it read 1, 2, …, $k + 1$ opening brackets. These
  are $k + 1$ situations, but there are only $k$ states. So for two different numbers $i$ and $j$ it is in the same state
  ([The pigeonhole principle](../counting/README.md#the-pigeonhole-principle)). Same state, same future: after $i$ closing brackets it says "correct" in
  both cases. For $j$ opening brackets that is wrong. Contradiction. ∎ So JSON with lists inside lists needs more than states: it needs a stack.

**Back to the pattern that stopped the servers.** Many programs do not build a machine. They try one way after the other and go back when it fails. Take
the pattern `(a+)+b`, "groups of a's, then a b", and a text of $n$ letters a *without* a b. In how many ways can you cut the letters into groups? There
are $n - 1$ gaps between them, and each one is cut or not: $2^{n-1}$ ways
([Multiply choices, add cases](../counting/README.md#multiply-choices-add-cases)). Nothing helps, because there is no b. But the program tries them all:

| Letters in the text | 10 | 20 | 30 |
|---|---|---|---|
| steps, if it forgets what it has tried | 5,116 | 5.2 million | 5.4 billion |
| steps, if it remembers | 41 | 81 | 121 |

![Steps for two patterns with and without a memory](images/pattern_steps.svg)

**What to look at:** on the left, one more letter means twice the work (the scale is logarithmic). On the right, the core of the real pattern of 2019,
`.*.*=.*`. Its work grows "only" with the square of the length, but it ran for every request.

The cure is the idea of this whole module. The program walks through a graph. A node is a pair (place in the pattern, place in the text). This pattern has
5 places: *read an a*, *one more a?*, *one more group?*, *read a b* and *the end*. So there are only $5 \cdot (n + 1)$ pairs. The slow program comes to
the same pairs again and again, because it does not mark what it has seen:

```cpp
bool fits(int p, std::size_t i) {      // p: place in the pattern, i: place in the text
    if (tried[p][i]) return false;     // this line turns 5.4 billion steps into 121
    tried[p][i] = true;
    ...                                // try every way that goes on from here
}
```

Same state, same future: if it failed from here before, it fails again. Test your own patterns: `./run graphs/pattern_race --pattern "([a-z]+)*@"`.

**Every pattern is a machine.** Libraries such as [RE2](https://github.com/google/re2) go one step further. They follow all ways at the same time, a
breadth-first search, and remember only the *set* of places where they can be now. The next letter turns this set into the next set, and nothing else
counts. So the set is a state. A pattern with 5 places has at most $2^5 = 32$ sets, and for `(a+)+b` only 4 of them occur. So every pattern made of the
signs above can be turned into a finite state machine. That is why these libraries can *guarantee* a time that grows only linearly with the text. (Some
libraries have more signs, such as `\1` for "the first group once more". A finite machine can't remember a text of any length, so RE2 refuses them.)

**Careful.** *"Three flags are enough: paid, refunded, disputed."* Three yes/no flags make $2^3 = 8$ combinations, and nobody has thought about all of
them. What is "refunded, but not paid"? Write down the allowed states and the allowed arrows instead. A late message "succeeded" has no arrow in the
state *refunded*. So it is refused, and it can't move a payment backwards
([payment system](https://github.com/aman1117/system-design/blob/main/interviews/17-payment-system.md#5-high-level-design)).

**Your turn.** A client may send the same payment twice, because it did not get an answer the first time. So it adds a key to the request, and the
server stores a state for every key: *new*, *running* or *done*. What does the server do, and what is the state afterwards? (1) A request with key k1.
(2) The same request again, while the first one is still running. (3) The first one finishes. (4) The same request again. (5) The key k1 with another
amount.

<details><summary>Answer</summary>

1. *new* → *running*. Start the payment.
2. Stays *running*. Answer "still in progress" (HTTP 409). Do not start a second payment.
3. *running* → *done*. Store the answer.
4. Stays *done*. Send the stored answer again. The card is charged only once.
5. Stays *done*. Refuse it (HTTP 422): the same key, but another request.

Every pair (state, event) has an answer. That is the use of the table: you can't forget a case.

</details>

**Where it is used.**
[reliability: circuit breakers](https://github.com/aman1117/system-design/blob/main/reliability/README.md#4-circuit-breakers) ·
[API design: a request that may be repeated](https://github.com/aman1117/system-design/blob/main/api_design/README.md#3-idempotency-keys-making-retry-the-post-safe) ·
[consensus: follower, candidate, leader](https://github.com/aman1117/system-design/blob/main/consensus/README.md#5-raft-i-terms-and-leader-election) ·
[agents: a model that can only write valid JSON](https://github.com/aman1117/ml/blob/main/agents/README.md#2-the-tool-calling-protocol) ·
[postmortems: the pattern of 2 July 2019](https://github.com/aman1117/system-design/blob/main/case_studies/postmortems.md#10-cloudflare-one-waf-regex-exhausted-cpu-worldwide-2019-07-02)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "500 million nodes are too much for one computer." | Memory grows with the number of edges. | Count edges. Multiply nodes by the average degree. |
| "A tree is always fast." | Sorted input can make it a chain. | Only a balanced tree has about $\log_b n$ levels. |
| "Every block has a pointer to it, so nothing is garbage." | Two blocks can hold each other. | Search from the roots. What you don't reach is garbage. |
| "I have seen this node before, so there is a cycle." | It may be finished: a second way to the same place. | Only a node on the current path closes a cycle. |
| "Make the slowest job faster." | It may have free time. | Make a job on the critical path faster, then look again. |
| "The first way to T that turns up is the fastest." | T had 12 minutes first, and 10 later. | A time is final when its place is *taken*. |
| "A larger guess makes A&ast; better." | A guess that is too large can lead to a wrong answer. | Guess as high as you can prove, and never higher. |
| "This event can't happen in this state." | Late and double messages do happen. | Every pair (state, event) needs an answer. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* You are in the middle of Dijkstra's method. The smallest time that is not final belongs to C: 6 minutes. D has 9
minutes so far. The road from C to D takes 1 minute, so the way through C takes $6 + 1 = 7$. What is the new time of D? Is it final?

<details><summary>Answer</summary>

$\min(9, 7) = 7$. It is not final yet. C is final now. D becomes final when it is taken itself.

</details>

**2.** *(Finish the last two steps.)* An index has 50 million leaf pages and 400 pointers per page. $400^2 = 160{,}000$ is too small, $400^3 = 64$
million is enough. So there are … levels above the leaves, and a look-up reads … pages.

<details><summary>Answer</summary>

3 levels above the leaves. With the leaf itself a look-up reads 4 pages.

</details>

**3.** You install *app*. It needs *web* and *log*. *web* needs *net* and *log*. *net* needs *log*. In which order do you install the four? Then a new
version of *log* needs *net*. What happens?

<details><summary>Answer</summary>

*log* needs nothing: first. Then *net*, *web*, *app*. This is the only order. With the new version there is a cycle, log → net → log. Now every package
waits for another one, so there is no order at all, and the installer must refuse the new version.

</details>

**4.** Function f locks the mutex a and then b. Function g locks b and then a. When do they wait for each other for ever? How do you make it impossible?

<details><summary>Answer</summary>

f holds a and waits for b, while g holds b and waits for a: a cycle with two nodes. Let all functions lock in the same order, for example by address.
Then "waits for" always leads to somebody with a larger lock, and there can be no cycle. (In C++, `std::scoped_lock lock(a, b);` takes both without a
deadlock.)

</details>

**5.** *(Needs [Counting links and pairs](../counting/README.md#counting-links-and-pairs).)* 400 servers tell each other their news. At first everybody
is connected with everybody. Then every server keeps only 8 connections. How many connections are there before and after? In how many steps can a piece
of news reach all servers, at best?

<details><summary>Answer</summary>

Before: $400 \cdot 399 / 2 = 79{,}800$. After: $400 \cdot 8 / 2 = 1{,}600$. After 2 steps at most $1 + 8 + 64 = 73$ servers know it, after 3 steps at
most 585. So it takes at least 3 steps, instead of 1. (One of the 8 connections leads back to where the news came from. If you count only the 7 others,
you get $1 + 8 + 56 + 392 = 457$ servers after 3 steps. That is still enough.)

</details>

**6.** A video is cut into 60 pieces, and 60 machines encode them at the same time. 59 pieces take 100 s, a difficult one takes 400 s. Joining them
takes 20 s more. How long does it take? You cut the difficult piece into 4 parts of 100 s and add 3 machines. And now?

<details><summary>Answer</summary>

Joining waits for the slowest piece: $400 + 20 = 420$ s. Afterwards: $100 + 20 = 120$ s. The sum of all work is the same as before. Only the critical
path became shorter.
([video streaming](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#61-the-transcoding-pipeline-at-300000-cores))

</details>

**7.** *(Needs [Powers of ten and powers of two](../notation/README.md#powers-of-ten-and-powers-of-two).)* Two copies of $2^{20}$ values differ in 100
of them. How many hashes are certainly enough to find them all? How many bytes are that, with 32 bytes per hash? Compare it with one hash for every
value.

<details><summary>Answer</summary>

$1 + 2 \cdot 100 \cdot 20 = 4{,}001$ hashes, 128 KB. (The upper levels do not have 100 nodes, so in truth it is never more than 2,855.) One hash for every
value: $2^{20} \cdot 32 = 2^{25}$ bytes, 34 MB. That is 260 times as much.

</details>

**8.** You search routes for trucks, and the cost is litres of fuel. Which guesses for A&ast; are allowed? (a) The straight line times the *average*
consumption per km. (b) The straight line times the *lowest* consumption per km of all roads. (c) 0.

<details><summary>Answer</summary>

(b) and (c). They are never larger than the truth. (a) is too large when the rest of the way has roads with low consumption. (c) is allowed but useless:
it is Dijkstra.

</details>

**9.** One of these patterns can explode on a long text without an `@`: `[a-z]+@`, `([a-z]+)*@`, `([a-z]|[0-9])+@`. Which one, and why?

<details><summary>Answer</summary>

The second one: a repeat inside a repeat. The same letters can be cut into groups in $2^{n-1}$ ways. In the first one there is only one group. In the
third one every character fits only one of the two sides, so there is only one way to read the text. Try it with `./run graphs/pattern_race`.

</details>

**10.** You read a binary number from left to right, one bit at a time, and want to know if it can be divided by 3. Three states are enough. What must
the machine remember? Test it with 1101, which is 13.

<details><summary>Answer</summary>

The remainder of the number so far: 0, 1 or 2 ([Remainders](../number_theory/README.md#remainders-and-modular-arithmetic)). A new bit $x$ turns the
number $a$ into $2a + x$, so the remainder $r$ becomes the remainder of $2r + x$. For 1101, start with 0. The first bit gives $2 \cdot 0 + 1 = 1$, the
second $2 \cdot 1 + 1 = 3$, so 0, the third $2 \cdot 0 + 0 = 0$, the fourth $2 \cdot 0 + 1 = 1$. The remainder is 1, and $13 = 4 \cdot 3 + 1$. The
number can have a million bits, and the machine still needs three states.

</details>

**11.** Driver 1 is 2 minutes away from rider A and 3 minutes from rider B. Driver 2 is 3 minutes away from A and 9 minutes from B. What do you get if
every rider takes the nearest free driver, A first? What is the best?

<details><summary>Answer</summary>

A takes driver 1 (2 minutes), and B must take driver 2 (9 minutes): 11. The best: A takes driver 2 and B takes driver 1, $3 + 3 = 6$.

</details>

**12.** *(Explain it.)* Service A holds a lock in the database and waits for an HTTP answer from service B. B waits for the same lock. A colleague says:
"That is no problem, our database detects deadlocks." Answer in three sentences.

<details><summary>One possible answer</summary>

The database sees only one arrow, "B waits for the lock of A", and that is no cycle. The second arrow, "A waits for the answer of B", goes through the
network, and the database knows nothing about it. So the cycle is real, but nobody finds it: use timeouts, and never wait for another service while you
hold a lock.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. How does a database find a deadlock, and what does it do then?</summary>

It keeps a graph with an arrow from every waiting transaction to the ones that hold the lock. A depth-first search looks for an arrow back to the
current path: that is a cycle. The database cancels one transaction of the cycle, its locks become free, and the others go on. The cancelled one must be
tried again by the application.

</details>

<details><summary>2. How do you prevent deadlocks completely?</summary>

Number the locks and take them only in increasing order. Then everybody waits for a transaction whose largest lock has a higher number than their own
largest one. Such a chain can never come back to its start. The price: you must know all locks before you begin.

</details>

<details><summary>3. What does a Merkle tree give you, and when does it not help?</summary>

One hash stands for all data. Two copies find $d$ differences with at most $1 + 2dD$ hashes, where $D$ is the depth of the tree. A single value is
proved with $\log_2 n$ hashes. It does not help when a large part of the data differs, because then almost every hash must be sent.

</details>

<details><summary>4. Reference counting or searching from the roots: compare them.</summary>

Counting is cheap and frees memory at once, but it misses blocks that hold each other, and one wrong count leaks or destroys data. A search from the
roots finds exactly what is still needed, but it must read everything. Storage systems use both: counting for every day, and a search now and then as a
check.

</details>

<details><summary>5. A request takes 800 ms and calls 12 services. Which one do you optimise?</summary>

One on the critical path. Start at the end of the request, go to the call that ended last, from there to the last one that ended before it started, and
so on. Everything else ran in parallel and has free time. After every improvement look at the path again, because it may be another one now.

</details>

<details><summary>6. Why is Dijkstra's method right? When is it wrong?</summary>

When a place with the smallest time $d$ is taken, every other way to it must first enter some place that is not final, and that costs at least $d$
already. The rest of such a way can't make it cheaper, as long as no cost is negative. With negative costs this last sentence is false, and so is the
method.

</details>

<details><summary>7. What makes a good guess for A*?</summary>

It is never larger than the true rest of the way, so the answer stays right, and it is as close to it as possible, so that little work is left. Straight
line divided by the highest speed is the classic example. For real maps it is weak, because few roads allow the highest speed. So map services compute
shortcuts in advance.

</details>

<details><summary>8. A webhook says "payment succeeded", but you have already refunded the payment. What does your code do?</summary>

It looks into the table of allowed steps. There is no arrow from *refunded* to *succeeded*, so the state does not change. The update runs with a
condition ("set succeeded only where the state is processing"), so it is safe even if two messages come at the same time. The message is written to the
log.

</details>

<details><summary>9. How can a regular expression take down a service? What do you do about it?</summary>

An engine that tries one way after the other can visit the same situation exponentially often, for example with a repeat inside a repeat. One user text
of 40 characters is enough. Use an engine with a linear guarantee, limit the time per match, limit the length of the input, and test patterns for their
running time before they are deployed.

</details>

## Resources

- [Red Blob Games: Introduction to the A&ast; algorithm](https://www.redblobgames.com/pathfinding/a-star/introduction.html): breadth-first search,
  Dijkstra and A&ast; on a map that you can change with the mouse. The best next step after this module.
- [Russ Cox: Regular expression matching can be simple and fast](https://swtch.com/~rsc/regexp/regexp1.html): how patterns become machines, with about
  400 lines of C.
- [MIT 6.006: Introduction to Algorithms](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/pages/lecture-notes/), lectures 9 to
  14: breadth-first and depth-first search, Bellman and Ford, and Dijkstra, as short notes with proofs.
- [Cloudflare: Details of the outage on July 2, 2019](https://blog.cloudflare.com/details-of-the-cloudflare-outage-on-july-2-2019/): the story of the
  pattern. The appendix follows every single step.
- Next in this repo: [How fast is it? Counting work](../complexity/README.md), then [Gradients and backpropagation](../backprop/README.md), which walks
  through a graph backwards.
