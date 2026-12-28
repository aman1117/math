# Whole numbers and remainders

Computers count with whole numbers of a fixed size, and much of what a system does with them is division with a remainder. Which server owns this key?
Which slot comes next? Which bits hold the time? Did this file arrive unchanged? Who signed this token? This module starts with the clock on the wall
and ends with the calculation behind every `https://` address.

**After this module** you can say how many keys move when `hash % n` changes, read and build packed ids, explain how one extra disk replaces any lost
one, say exactly what a hash promises, and prove why RSA gives the message back.

**Before you start:** you need powers ([Exponents](../exponents_logs/README.md#exponents)) and rounding down
([Floor, ceiling and rounding](../functions/README.md#floor-ceiling-and-rounding)). Quick test: if $2^{10} = 1024$ and $\lfloor 17 / 5 \rfloor = 3$
make sense to you, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| ★ [Remainders and modular arithmetic](#remainders-and-modular-arithmetic) | I add one server. Why do almost all keys move? |
| [Binary, hexadecimal and other bases](#binary-hexadecimal-and-other-bases) | How can one 64-bit number hold a time, a shard and a counter? |
| [XOR and parity](#xor-and-parity) | How can one extra disk replace any lost one? |
| [Fixed-width integers](#fixed-width-integers) | The counter is full and starts again at 0. Which number is older now? |
| [Primes, common factors and full cycles](#primes-common-factors-and-full-cycles) | Which jumps visit every slot of a table? |
| [Hash functions](#hash-functions) | What does a hash promise, and what not? |
| [Public keys](#public-keys) | How do two strangers agree on a secret while everybody listens? |
| [Check digits and CRC](#check-digits-and-crc) | How does a computer notice a wrong digit or a flipped bit? |

★ is a lesson of the [core route](../README.md#the-core-route): read these first if you have little time.

| File | What it shows |
|---|---|
| `clock_visual.cpp` | **Step by step in your terminal:** from a walk around a clock to Diffie-Hellman and RSA. Press Enter for each step. |
| `moved_keys.cpp` | How many keys move from `hash % 10` to `hash % 11`, or between any two sizes: counted and measured. |
| `hash_work.cpp` | How well different hashes mix, and how long it takes to find a collision. |
| `integers.hpp` | The few functions that all programs here share: powers modulo m, Euclid's algorithm, Luhn, CRC. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module number_theory`). |
| `number_theory_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** from top to bottom, because later lessons use the earlier ones. If you are short of time: remainders, binary numbers and hash
functions are used most. Run `./run number_theory/clock_visual` before the lesson on public keys: it shows the whole way there. Do the
[mixed practice](#mixed-practice) on another day.

---

## Remainders and modular arithmetic

**The question.** Three cache servers share all keys: a key lives on server `hash(key) % 3`. You add a fourth server and write `% 4`. The new server
should take over a quarter of the keys. How many keys change their server? Guess: 25%, 50% or 75%?

**Small example.** First the operation itself. Share 17 sweets among 5 children: everybody gets 3, and 2 are left over, because $17 = 3 \cdot 5 + 2$.
The 3 is the **quotient** (`17 / 5` in C++), the 2 is the **remainder** (`17 % 5`). A clock does the same. 15 hours after midnight it shows 3, because
$15 = 1 \cdot 12 + 3$: it forgets the full rounds and keeps the rest.

Now the servers. A hash is just a whole number, and a good hash is spread evenly, so we can count hash values instead of keys. Here are the values 0
to 11:

| hash value | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `% 3` | **0** | **1** | **2** | 0 | 1 | 2 | 0 | 1 | 2 | 0 | 1 | 2 |
| `% 4` | **0** | **1** | **2** | 3 | 0 | 1 | 2 | 3 | 0 | 1 | 2 | 3 |

Only 0, 1 and 2 keep their server. At 12 both rows start again, because 12 is a multiple of 3 and of 4. So of every 12 hash values 3 stay and 9 move:
**75% of the keys move**, two thirds of them from one old server to another, for nothing.

![Hash values 0 to 11 on three and on four servers, and the share of moved keys for up to 30 servers](images/mod_n_moves.svg)

**What to look at:** on the left the green frames: the same server before and after. On the right the same count for other sizes. The dots are 20,000
hashed keys, the line is the formula from below. The bigger the system, the more keys move.

**In symbols.** For every whole number $a$ and every whole number $n > 0$ there is exactly one quotient $q$ and one remainder $r$ with

```math
a = q \cdot n + r, \qquad 0 \le r < n, \qquad q = \lfloor a / n \rfloor, \qquad r = a \bmod n
```

In words: the number $a$ is $q$ times $n$, plus a rest $r$ that is smaller than $n$. The quotient $q$ is $a / n$, rounded down. For 17 and 5: $q = 3$
and $r = 2$. Read $a \bmod n$ as "a modulo n" or "a mod n". Two numbers with the same remainder are called **congruent**: $15 \equiv 3 \pmod{12}$, "15
is congruent to 3 modulo 12". This is the same as saying that $n$ divides their difference, because the equal rests cancel. We write
$12 \mid (15 - 3)$, "12 **divides** 15 minus 3", when nothing is left over.

**Why it is true.** You need these three facts in the whole module.

1. **There is only one remainder.** Take $n$ away until less than $n$ is left: that is $r$. (For a negative $a$, add $n$ until you reach 0 or more.)
   Two different answers between 0 and $n - 1$ would both be congruent to $a$, so $n$ would divide their difference. But the difference is smaller
   than $n$ and not 0, and $n$ divides no such number.
2. **You may take remainders at any time.** Let $a = q n + r$ and $b = p n + s$. Then

   $$a + b = (q + p) \cdot n + (r + s) \qquad a \cdot b = (q p n + q s + p r) \cdot n + r s$$

   The first parts are multiples of $n$, so only $r + s$ and $r s$ decide the remainder. Example modulo 10: $47 \cdot 38$ ends in 6, because
   $7 \cdot 8 = 56$ does.
3. **One server more moves $N / (N + 1)$ of the keys.** A key with the hash $h$ stays if both remainders are the same number $r$. Then $h - r$ is a
   multiple of $N$, so $h - r = k N$ for some whole number $k$. It is also a multiple of $N + 1$. Now write $k = k (N + 1) - k N$: both parts are
   multiples of $N + 1$, so $k$ is one too, and $h - r$ is a multiple of $N (N + 1)$. So in every block of $N (N + 1)$ hash values only the first $N$
   stay, one for each $r$:

   $$\text{stay} = \frac{N}{N (N + 1)} = \frac{1}{N + 1} \qquad \text{move} = 1 - \frac{1}{N + 1} = \frac{N}{N + 1}$$

   For $N = 3$ that is 1/4 and 3/4, as counted. From 10 to 11 servers 91% of the keys move, from 12 to 13 Kafka partitions 92%.

**Other changes.** Doubling is better: from $N$ to $2N$ the pattern repeats after $2N$ values and the first $N$ stay, so only half of the keys move. A
key of partition $r$ stays there or goes to $r + N$. In general, from $N$ to $M$ servers, $h - r$ must be a common multiple of $N$ and $M$. All of
these are multiples of the smallest one, the **least common multiple** $\mathrm{lcm}(N, M)$: a remainder would be an even smaller common multiple. So
in every block of $\mathrm{lcm}(N, M)$ hash values the first $\min(N, M)$ stay. Try `./run number_theory/moved_keys --from 12 --to 16`. If you want to
move only what is necessary, use [consistent hashing](../sketches/README.md#consistent-hashing).

**What people do with a remainder:**

| Job | Calculation | Example |
|---|---|---|
| choose one of $n$ buckets | $h \bmod n$ | a word goes to bucket `crc32(word) % 2048` |
| go round in a circle | $(i + 1) \bmod n$ | after slot 31 of 32 comes slot 0; token 199 sits in slot $199 \bmod 32 = 7$ |
| cut into blocks of $s$ | block $\lfloor p / s \rfloor$, place $p \bmod s$ | position 37 with $s = 16$: block 2, place 5 |
| do something every $k$-th time | $i \bmod k = 0$ | a checkpoint at version 40, the next one at 50 |
| round a time down | $t - t \bmod 60$ | second 754 belongs to the minute that starts at second 720 |
| fill up to a multiple of $W$ | $(-n) \bmod W$ are missing | 10 numbers for 4 workers: add 2 |
| give $M$ things to $n$ servers in turn | all get $\lfloor M / n \rfloor$, and $M \bmod n$ of them get one more | 4,099 slots, 10 servers: nine get 410, one gets 409 |
| does it fit without a rest? | $n \mid a$ | 224 pixels are exactly 14 patches of 16 pixels |
| bring an angle back into its range | $((x + 180) \bmod 360) - 180$ | 190 degrees east is $-170$, that is 170 degrees west |

**Careful.** *"`%` in C++ is the remainder from mathematics."* Only if no number is negative. C++ rounds the quotient towards 0: `-7 / 3` is `-2`, so
`-7 % 3` is `-1`. In mathematics the remainder is never negative: $-7 = -3 \cdot 3 + 2$, so it is 2. A hash in a signed `int` can be negative, and
then `hash % n` is a wrong array index. Use unsigned numbers, or write `(x % n + n) % n`.

**Your turn.** (a) It is 22:00 and a job takes 50 hours. What does the clock show when it is done? (b) You grow from 8 to 12 servers in one step. What
share of the keys stays?

<details><summary>Answer</summary>

(a) $(22 + 50) \bmod 24 = 72 \bmod 24 = 0$: midnight. (b) The two remainders repeat after 24 values, because 24 is the smallest number that 8 and 12
both divide. They are equal only for 0 to 7. So $8 / 24 = 1/3$ of the keys stay, and two thirds move.

</details>

**Where it is used.**
[partitioning: the mod-N trap](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#3-partition-by-hash-and-the-mod-n-trap) ·
[messaging: why 12 to 13 partitions moves 92% and 12 to 24 only half](https://github.com/aman1117/system-design/blob/main/messaging/README.md#5-partitioning-and-ordering-the-key-is-the-design) ·
[llama: the token at position 199 goes to slot 7 of 32](https://github.com/aman1117/ml/blob/main/llama/README.md#9-generation-with-a-sliding-kv-cache) ·
[serving: block and slot of a token in the paged cache](https://github.com/aman1117/ml/blob/main/serving/README.md#5-pagedattention-the-kv-cache-as-virtual-memory) ·
[distributed: which chunk a worker sends around the ring](https://github.com/aman1117/ml/blob/main/distributed/README.md#7-data-parallelism-and-the-ring-all-reduce)

---

## Binary, hexadecimal and other bases

**The question.** In 2011 Instagram gave every photo a 64-bit number as its id. From the id alone, every server could tell *when* the photo was made
and *on which shard* it was stored, without asking a database. How can one number hold several numbers?

**Small example.** You already know the trick. The number 523 holds a 5, a 2 and a 3, because every place is worth ten times the place to its right:
$523 = 5 \cdot 100 + 2 \cdot 10 + 3$. Computers do the same with twos:

```math
1101_2 = 1 \cdot 8 + 1 \cdot 4 + 0 \cdot 2 + 1 \cdot 1 = 13
```

(The small 2 says "written in base 2". In C++ it is `0b1101`.) The way back is division with a remainder: $13 = 6 \cdot 2 + 1$, $6 = 3 \cdot 2 + 0$,
$3 = 1 \cdot 2 + 1$, $1 = 0 \cdot 2 + 1$. Read the four remainders from last to first: 1101.

Now put three small numbers into one byte: time 5, shard 2, counter 3. The counter gets the last 2 bits, the shard the next 2 bits, the time the rest:

```math
5 \cdot 16 + 2 \cdot 4 + 3 = 91 \qquad\qquad 91 = 0101 \; 10 \; 11_2
```

To get the shard back, first throw away the counter, $\lfloor 91 / 4 \rfloor = 22$, and then keep the last 2 bits, $22 \bmod 4 = 2$.

![Three fields in one byte, and three fields in a 64-bit id](images/packed_id.svg)

**What to look at:** the colours. Every field owns its places and nobody else writes there. The real id is the same picture with 41, 13 and 10 bits.

**In symbols.** A number $x$ with the digits $d_{L-1}, \dots, d_1, d_0$ in base $b$ is

```math
x = \sum_{i=0}^{L-1} d_i \cdot b^i, \qquad 0 \le d_i < b
```

"Every digit times the value of its place, all added up. A digit is always smaller than the base." For 13 we had $b = 2$ and $L = 4$ digits. In base 2
the computer has very fast instructions for this:

| C++ | What it calculates | For $x = 91$, $k = 2$ |
|---|---|---|
| `x << k` (shift left) | $x \cdot 2^k$ | 364 |
| `x >> k` (shift right) | $\lfloor x / 2^k \rfloor$ | 22 |
| `x & ((1 << k) - 1)` | $x \bmod 2^k$: the last $k$ bits | 3 |

The number $2^k - 1$ is written with $k$ ones, here 11. It is called a **mask**, because `&` keeps only the bits under its ones.

**Why it is true** that packing loses nothing:

1. **There is only one way to write a number.** All places except the last are worth a multiple of $b$. So the last digit must be $x \bmod b$, nothing
   else fits. Take it away, divide by $b$, and the same argument fixes the next digit. The number gets smaller every time, so this ends.
2. **The fields can't touch each other.** In the big id the counter is below $2^{10}$ and the shard below $2^{13}$. Together they are at most
   $(2^{13} - 1) \cdot 2^{10} + (2^{10} - 1) = 2^{23} - 1$, less than one unit of time, which is $2^{23}$. So $\lfloor \text{id} / 2^{23} \rfloor$ is
   the time, exactly.
3. **Ids sort by time.** For the same reason the id with the later time is always larger, whatever the shard and the counter are. (Leaderboards use
   this too: the score in front, the time behind it.)

The sizes of the fields don't have to be powers of two. With $V$ words in a vocabulary, `a * V + b` holds two word numbers, and `/ V` and `% V` give
them back.

**The bases you meet:**

| Base | Why this one | Example |
|---|---|---|
| 4 | one digit names one quarter of a square | every zoom level of a map adds one digit to the name of a tile |
| 16, hexadecimal, `0x`, digits 0–9 and A–F | one digit is exactly 4 bits, two digits are one byte | `0xB3` $= 11 \cdot 16 + 3 = 179 = 1011 \thinspace 0011_2$ |
| 62: digits and letters | short codes for links | 7 characters give $62^7 = 3.5 \cdot 10^{12}$ codes |
| 64: letters, digits and two signs | one character is 6 bits, so 3 bytes become 4 characters: 33% longer | "Hi!" becomes `SGkh` |
| 32: letters and digits that don't look alike | one character is 5 bits | 128 bits fit into 26 characters ($26 \cdot 5 = 130$) |
| 128: one byte with 7 bits, the eighth bit says "more follows" | small numbers need one byte only (a **varint**) | $300 = 2 \cdot 128 + 44$ needs two |
| mixed: 24, 60, 60 | places may have different sizes | 1 day 2:03:04 is $((24 + 2) \cdot 60 + 3) \cdot 60 + 4 = 93{,}784$ s |
| 2, for fractions | the places after the point are worth 1/2, 1/4, 1/8 | $110.1_2 = 6.5$, but 0.1 never ends ([Floating-point numbers](../numerics/README.md#floating-point-numbers)) |

With $L$ digits you can write $b^L$ different numbers. The other way round, $x$ needs $\lfloor \log_2 x \rfloor + 1$ bits
([Logarithms](../exponents_logs/README.md#logarithms)): 300 needs 9.

**Bit tricks you will read in code:**

| You want | Write | Example |
|---|---|---|
| is $x$ odd? | the last bit: `x & 1` | 13 = 1101 is odd |
| bit $p$ of a bitmap made of bytes | byte `p >> 3`, bit `p & 7` | bit 19 is bit 3 of byte 2 |
| a histogram bucket for a latency | keep the top bits: `x >> (length - 3)` | 300 has 9 bits, its top 3 are 100: the bucket from 256 to 319 |
| the lowest 1 | `x & -x` ([why](#fixed-width-integers)) | 12 = 1100 gives 4 = 0100 |
| growing ids, spread over servers that own ranges | write the bits in reverse order | 1, 2, 3 (001, 010, 011) become 4, 2, 6 |
| one key for two coordinates | take the bits of both in turn | [Grids, quadtrees and space-filling curves](../geometry/README.md#grids-quadtrees-and-space-filling-curves) |

**Careful.** *"The token is base64, so its content is hidden."* Base 64 is only another way to write the same bytes, like hexadecimal. Everybody can
turn it back. Hiding needs a key.

**Your turn.** (a) What is `0x2A` in base 10? (b) An id ends with 3 bits for the shard and then 4 bits for a counter. Take the id 2,859 apart.

<details><summary>Answer</summary>

(a) $2 \cdot 16 + 10 = 42$. (b) The counter is the last 4 bits: $2859 = 178 \cdot 16 + 11$, so 11. The shard is the next 3 bits:
$178 = 22 \cdot 8 + 2$, so 2. The time is 22. Check: $(22 \cdot 8 + 2) \cdot 16 + 11 = 2859$.

</details>

**Where it is used.**
[databases: Instagram's ids that contain the shard](https://github.com/aman1117/system-design/blob/main/databases/README.md#instagram-logical-shards-and-ids-that-encode-the-shard-2011) ·
[id generator: time, region, worker and sequence in one number](https://github.com/aman1117/system-design/blob/main/interviews/04-unique-id-generator.md#64-clocks-that-go-backwards) ·
[URL shortener: a counter becomes a 7-character code](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#61-minting-codes-unique-short-not-sequential-no-bottleneck) ·
[tokenizer: how UTF-8 spreads a code point over bytes](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#2-unicode-and-utf-8-text-is-bytes) ·
[API design: reading a message byte by byte in hexadecimal](https://github.com/aman1117/system-design/blob/main/api_design/README.md#9-versioning-and-compatibility-changing-an-api-you-cant-change)

---

## XOR and parity

**The question.** Three disks hold your data. You buy one more disk of the same size. Can you store something on it so that *any* one of the four
disks may break and nothing is lost? A copy of one disk is not enough, because another one may break.

**Small example.** Compare two rows of bits. Write 1 where they differ and 0 where they are equal. This is **XOR** ("exclusive or"), written $\oplus$,
in C++ `^`:

```math
1010 \oplus 0110 = 1100
```

Let the three disks hold $A = 1010$, $B = 0110$ and $C = 0111$. On the fourth disk store the XOR of all three: $1010 \oplus 0110 = 1100$, and
$1100 \oplus 0111 = 1011$. So $P = 1011$.

Now disk B breaks. XOR everything that is left: $1010 \oplus 0111 = 1101$, and $1101 \oplus 1011 = 0110$. That is $B$. The same works for every other
disk.

**In symbols.** For single bits, XOR is addition modulo 2, and for longer numbers it does this in every place separately, without carries:

```math
a \oplus b = (a + b) \bmod 2 \qquad\qquad a \oplus 0 = a \qquad a \oplus a = 0 \qquad (a \oplus k) \oplus k = a
```

"XOR with the same value twice, and you are back where you started."

**Why it is true.** Look at one column of bits. Modulo 2, an even number is 0 and an odd number is 1. So the XOR of many bits tells you if the number
of ones is odd (1) or even (0). This is called the **parity**. Addition doesn't care about the order, so XOR doesn't either. And $a + a = 2a$ is
always even, which gives $a \oplus a = 0$.

The parity disk therefore makes the number of ones in every column even. If one bit of the column is missing, it can only be the one that makes the
column even again. That is the XOR of the rest.

![Four disks with an even number of ones in each row, and the repair of a lost disk](images/parity.svg)

**What to look at:** here every column of the text is a row. On the left all counts are even. On the right the count without disk B tells you each of
its bits.

**The same rule in four other places:**

| Where | Calculation | What it is good for |
|---|---|---|
| a group of packets in a video call | $P = x_1 \oplus x_2 \oplus \dots \oplus x_n$ | one extra packet replaces any lost one, without asking again |
| encryption with a stream of secret bits $k$ | $c = p \oplus k$ and $c \oplus k = p$ | the same step encrypts and decrypts the message $p$ |
| storing measurements | $v_i \oplus v_{i-1}$ | equal bits become 0, so similar neighbours need little space |
| a filter with two possible places per item | $j = i \oplus h$ and $i = j \oplus h$ | from each place you find the other one, without the original item |

![Two pairs of similar numbers as 64 bits, and their XOR](images/xor_floats.svg)

**What to look at:** 120 and 121 differ in a single bit, so one bit and its position say everything. 40.3 and 40.4 are even closer, but 0.1 never ends
in base 2, and the 23 bits that differ are spread over 45 places. That is why monitoring systems like whole numbers.

**Careful.** Two wrong ideas:

- *"One parity disk also saves me when two disks break."* If A and B are lost, you only know $A \oplus B = C \oplus P = 1100$. The pair 0000 and 1100
  fits as well as the true pair, and so do 14 others. One equation can't give two unknowns. For more losses you need more and different equations:
  [Reed-Solomon](../coding/README.md#reed-solomon-any-k-of-n).
- *"XOR with a secret makes a message safe."* Not if you use the same secret bits twice:
  $c_1 \oplus c_2 = p_1 \oplus k \oplus p_2 \oplus k = p_1 \oplus p_2$. The key has disappeared, and whoever knows one message can read the other. And
  even once, whoever flips a bit of $c$ flips the same bit of $p$, and nobody notices. So real systems add a tag ([HMAC](#hash-functions)).

**Your turn.** The packets 1100 and 0101 arrive, the third one is lost, and the parity packet is 1110. What was in the third packet?

<details><summary>Answer</summary>

$1100 \oplus 0101 = 1001$ and $1001 \oplus 1110 = 0111$. Check: the columns of 1100, 0101, 0111 and 1110 have 2, 4, 2 and 2 ones, all even.

</details>

**Where it is used.**
[blob storage: the XOR of two datacentres instead of a third copy](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) ·
[networking: parity packets for video](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) ·
[observability: Gorilla compression](https://github.com/aman1117/system-design/blob/main/observability/README.md#7-storing-time-series-gorilla-compression) ·
[security: what happens when the same secret bits are used twice](https://github.com/aman1117/system-design/blob/main/security/README.md#11-cryptography-for-system-designers-hash-mac-signature-aead) ·
[probabilistic: the two buckets of a cuckoo filter](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#5-cuckoo-filters-and-the-rest-of-the-filter-family)

---

## Fixed-width integers

**The question.** PostgreSQL gives every transaction a number with 32 bits. After number 4,294,967,295 the counter starts again at the beginning. You
see transaction 100 and transaction 4,294,967,000. Which one is older?

**Small example.** Take a tiny integer with 4 bits. It can hold 0 to 15. $15 + 1 = 16$ is $1 \thinspace 0000$ in binary, but the fifth bit has no
place and is lost: you get 0. So numbers with 4 bits live on a clock with 16 hours, and $13 + 6 = 19$ becomes 3.

Where are the negative numbers? One step back from 0 is 1111. So 1111 is a good name for $-1$, 1110 for $-2$, and so on down to 1000 for $-8$. This is
called **two's complement**. You can calculate with it: $5 + (-2)$ is $0101 + 1110 = 1 \thinspace 0011$, the fifth bit is lost, and 0011 is 3.

![Sixteen numbers on a circle with their unsigned and signed names, and the half that is older than 2](images/number_circle.svg)

**What to look at:** on the left the same 16 points have two names. Unsigned numbers jump between 15 and 0, signed numbers between 7 and $-8$. On the
right a counter that has wrapped around: 15 is a larger number than 2, but it is only three steps back, so it is *older*. Number 10 is exactly
opposite, there nobody can tell.

**In symbols.** An integer with $w$ bits calculates modulo $2^w$. A bit pattern with the unsigned value $u$ has the signed value

```math
s = \begin{cases} u & \text{if } u < 2^{w-1} \\ u - 2^w & \text{otherwise} \end{cases} \qquad\qquad -x = \mathord{\sim}x + 1
```

"The upper half of the circle counts as negative: subtract one full round." The second formula says how to change a sign: flip all bits (`~`), then
add 1. For 32 bits the unsigned numbers end at 4,294,967,295 and the signed ones run from $-2{,}147{,}483{,}648$ to $2{,}147{,}483{,}647$.

To compare two numbers $a$ and $b$ of a counter that wraps, look at the shortest way around the circle. In C++, with unsigned `a` and `b`: a is newer
if `int32_t(a - b) > 0`.

**Why it is true.**

- **One adder is enough for both.** Losing the high bits means keeping the remainder modulo $2^w$ ([masks](#binary-hexadecimal-and-other-bases)), and
  remainders may be taken at any time ([fact 2](#remainders-and-modular-arithmetic)). The two names $u$ and $u - 2^w$ are congruent, so a sum comes
  out right under both names, as long as the true result fits. (With 4 signed bits, $7 + 1$ is 8, which has no name there. You get $-8$.)
- **Changing the sign.** In $x + \mathord{\sim}x$ every place has exactly one 1. So the sum is $11 \dots 1 = 2^w - 1$, and
  $\mathord{\sim}x + 1 = 2^w - x$, which is congruent to $-x$.
- **The lowest 1.** Take $x = 0110$. Flipped it is 1001, and adding 1 gives 1010. The zeros at the end became ones, and the $+1$ turns them back and
  stops at the place of the lowest 1. Above it all bits are opposite. So `x & -x` keeps exactly that 1: $0110$ and $1010$ share only $0010$.
- **Comparing.** If $a$ comes $d$ steps after $b$ and $d < 2^{w-1}$, then $a - b$ is $d$ in the lower half of the circle, so it is positive as a
  signed number. If $a$ comes $d$ steps *before* $b$, the difference is $2^w - d$ in the upper half: negative.

For the question: $100 - 4{,}294{,}967{,}000 \equiv 396 \pmod{2^{32}}$. So 100 is 396 steps *ahead*, and 4,294,967,000 is older. This only works while
all numbers in use fit into one half of the circle. A row that is more than 2.1 billion transactions old would suddenly look new. That is why
PostgreSQL must mark old rows as "always old" (VACUUM) in time.

An old program that reads only 32 bits of a 64-bit counter sees $n \bmod 2^{32}$: 4,294,967,300 becomes 4.

**Three small tricks:**

| Problem | Trick |
|---|---|
| A signed hash is negative, but you need a partition number. | Clear the top bit: `h & 0x7fffffff`. (`abs` fails for $-2^{31}$, because $+2^{31}$ does not fit.) |
| Weights have only 4 bits. How do you read them back? | `(n ^ 8) - 8`: flip the top bit, then subtract its value. 15 → 7 → $-1$, and 7 → 15 → 7. |
| $-1$ is 11…1, so a varint would need the most bytes for it. | Fold the numbers ("zigzag"): 0, $-1$, 1, $-2$, 2 become 0, 1, 2, 3, 4. |

**Careful.** *"Integers wrap around when they overflow."* In C++ this is only true for unsigned integers. When a *signed* sum doesn't fit, the
behaviour is undefined: the compiler may assume that it never happens, and remove a test like `if (x + 1 < x)`. Do wrap-around calculations with
unsigned numbers.

**Your turn.** (a) A counter has 8 bits and stands at 250. What does it show after 10 more events? (b) What does the byte `0xF6` mean as a signed
number?

<details><summary>Answer</summary>

(a) $260 \bmod 256 = 4$. (b) `0xF6` is $15 \cdot 16 + 6 = 246$, more than 127, so subtract one round: $246 - 256 = -10$.

</details>

**Where it is used.**
[databases: what happens when transaction ids run out](https://github.com/aman1117/system-design/blob/main/databases/README.md#8-mvcc-and-snapshot-isolation-readers-never-wait) ·
[messaging: Kafka makes the hash positive](https://github.com/aman1117/system-design/blob/main/messaging/README.md#5-partitioning-and-ordering-the-key-is-the-design) ·
[serving: two 4-bit weights in one byte](https://github.com/aman1117/ml/blob/main/serving/README.md#6-quantization) ·
[API design: folding signed numbers](https://github.com/aman1117/system-design/blob/main/api_design/README.md#9-versioning-and-compatibility-changing-an-api-you-cant-change) ·
[id generator: why the start of the clock is never moved](https://github.com/aman1117/system-design/blob/main/interviews/04-unique-id-generator.md#7-scaling-and-evolution)

---

## Primes, common factors and full cycles

**The question.** A load balancer keeps a table with $M$ slots. Every server looks for free slots in its own order: it starts somewhere and then jumps
`skip` slots further, again and again, around the table. In a table with 6 slots and skip 2 it only ever sees 3 slots. If those are taken, it searches
forever. Which tables and which jumps are safe?

**Small example.** Start at slot 0 and write down where you land:

| Slots | Jump | Visited slots | How many |
|---|---|---|---|
| 6 | 2 | 0, 2, 4, then 0 again | 3 |
| 6 | 3 | 0, 3, then 0 again | 2 |
| 6 | 4 | 0, 4, 2, then 0 again | 3 |
| 6 | 5 | 0, 5, 4, 3, 2, 1 | 6: all |
| 7 | 2 | 0, 2, 4, 6, 1, 3, 5 | 7: all |

The bad jumps have a common divisor with 6: the numbers 4 and 6 are both divisible by 2, and you see $6 / 2 = 3$ slots.

![Walks with a fixed jump around tables with 12 and 13 slots](images/jumps.svg)

**What to look at:** jumps 3 and 4 divide 12, so the walk closes early. Jump 5 reaches everything. With 13 slots, a prime number, no jump closes
early.

**In symbols.** The **greatest common divisor** $\gcd(a, b)$ is the largest number that divides both. If it is 1, the two numbers are called
**coprime**. A **prime** is a number above 1 that only 1 and itself divide: 2, 3, 5, 7, 11, 13 and so on.

```math
\text{visited slots} = \frac{M}{\gcd(s, M)}
```

"Slots divided by the largest common divisor of jump and slots." If $M$ is a prime, every jump $s$ from 1 to $M - 1$ is coprime to it and visits
everything.

**Why it is true.** Four steps. The third one is used again and again, also for public keys.

1. **Euclid's algorithm.** $\gcd(a, b) = \gcd(b, a \bmod b)$, repeated until the second number is 0. Then the first one is the answer. For 48 and 18:
   $48 \bmod 18 = 12$, $18 \bmod 12 = 6$, $12 \bmod 6 = 0$, so the answer is 6. It works because a number that divides $a$ and $b$ also divides
   $a - q b = a \bmod b$, and the other way round. The common divisors never change.
2. **Backwards.** Read the steps from the end. For 7 and 5 we have $7 = 1 \cdot 5 + 2$ and $5 = 2 \cdot 2 + 1$, so
   $1 = 5 - 2 \cdot 2 = 5 - 2 \cdot (7 - 5) = 3 \cdot 5 - 2 \cdot 7$. In the same way you always find whole numbers $x$ and $y$ with
   $a x + b y = \gcd(a, b)$.
3. **The key fact.** *If n divides a product and is coprime to one factor, it divides the other factor.* Proof: let $n$ divide $a b$, and let
   $\gcd(a, n) = 1$. By step 2 there are $x$ and $y$ with $a x + n y = 1$. Multiply by $b$: $(a b) x + n (b y) = b$. Both parts on the left are
   multiples of $n$, so $b$ is one too.
4. **The walk.** After $k$ jumps you stand on slot $k s \bmod M$. You are back at 0 when $M$ divides $k s$. Divide both by $g = \gcd(s, M)$: now
   $M / g$ divides $k \cdot (s / g)$. The numbers $M / g$ and $s / g$ are coprime: if both had a divisor $t$ above 1, then $g t$ would divide $s$ and
   $M$, but $g$ is the largest number that does. By step 3, $M / g$ divides $k$. So the walk closes after $k = M / g$ jumps and not earlier. Until
   then no slot comes twice, because two visits after $i$ and $j$ jumps would close the walk after only $j - i$ jumps.

**Two clocks at once.** Write every number into a table: its row is the remainder modulo $m$, its column the remainder modulo $n$.

![The numbers 0 to 11 in a table of remainders, once for 3 and 4 and once for 4 and 6](images/remainder_grid.svg)

**What to look at:** 3 and 4 are coprime, and every cell gets exactly one number. 4 and 6 are both even, so an even number can never sit in an odd
column: half of the cells stay empty. The green cells are the keys that stay when 3 servers become 4.

> **If $m$ and $n$ are coprime, every pair of remainders occurs exactly once among the numbers 0 to $m n - 1$.** (Chinese remainder theorem)

Proof: two numbers in the same cell differ by a multiple of $m$ and of $n$, so by a multiple of $m n$ (step 3). Below $m n$ that is impossible. So
$m n$ numbers sit in $m n$ cells, never two together, and every cell is full. For $N$ and $N + 1$ servers this is the first lesson again: $N$ of the
$N (N + 1)$ cells have equal remainders.

**What this means for systems:**

| Situation | Rule |
|---|---|
| a table in which every key or server has its own jump | take a prime number of slots |
| a table with $2^k$ slots, because `&` is faster than `%` | take odd jumps: they are coprime to $2^k$ |
| keys with a pattern, such as multiples of 8 in 256 buckets | only $256 / 8 = 32$ buckets are used, and multiples of 256 all land in bucket 0: mix the keys first ([Hash functions](#hash-functions)) |
| a Bloom filter needs $k$ places for each key | two hashes are enough: walk $(h_1 + i \cdot h_2) \bmod m$ for $i = 0, \dots, k - 1$ |
| a random-number generator $x \to (a x + c) \bmod 2^{64}$ | it visits all $2^{64}$ numbers if $c$ is odd and $a - 1$ is a multiple of 4 (a theorem of Hull and Dobell, 1962; we only tested small cases) |
| is this number with 300 digits a prime? | don't try divisors, use the Miller-Rabin test ([Public keys](#public-keys)) |

**Careful.** *"The size of a hash table must be a prime."* What you need is that size and jump are coprime. A prime size gives you this for every
jump. A size of $2^k$ with odd jumps works just as well.

**Your turn.** A table has 12 slots. Which jumps from 1 to 11 visit all of them? How many slots does jump 8 see?

<details><summary>Answer</summary>

The numbers that are coprime to 12: 1, 5, 7 and 11. Jump 8: $\gcd(8, 12) = 4$, so $12 / 4 = 3$ slots (0, 8, 4).

</details>

**Where it is used.**
[networking: why the Maglev table has a prime size](https://github.com/aman1117/system-design/blob/main/networking/README.md#9-consistent-hashing-for-affinity-ring-bounded-loads-maglev) ·
[storage engines: k places from one hash](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#8-bloom-filters-and-the-lsm-read-path) ·
[probabilistic: multiples of 256 in 256 buckets](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#2-hashing-the-raw-material) ·
[partitioning: the generator inside jump hash](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#52-jump-consistent-hash)

---

## Hash functions

**The question.** A backup server receives a file block of 4 MB together with its name. The name is 32 bytes long: the SHA-256 hash of the block. The
server hashes what arrived, compares 32 bytes, and is sure that all 4 million bytes are unchanged. But there are far more blocks than names. So many
different blocks must have the same name! Why does nobody worry?

**Small example.** A **hash function** turns data of any length into a number of a fixed size, always the same number for the same data. Let us build
a tiny one. Let a = 1, b = 2, c = 3 and so on, read a word as a number in base 10, and keep the remainder modulo 97:

- "cab" is 312, and $312 \bmod 97 = 21$.
- "cat" is $3 \cdot 100 + 1 \cdot 10 + 20 = 330$, and $330 \bmod 97 = 39$.
- "bae" is 215, and $215 \bmod 97 = 21$: the same as "cab". This is a **collision**.

With 97 possible results, two of any 98 different words must collide ([The pigeonhole principle](../counting/README.md#the-pigeonhole-principle)).

This hash can **roll**. Move a window of three letters over the text "cabd". The first window is "cab" = 312, the next one is "abd" = 124. Don't start
again: take away the c (300), move one place to the left (times 10), add the d (4). With remainders, $100 \equiv 3$, so

```math
(312 - 300) \cdot 10 + 4 = 124 \qquad\qquad (21 - 3 \cdot 3) \cdot 10 + 4 = 124 \equiv 27 \pmod{97}
```

and 124 mod 97 is indeed 27. A step costs the same for a window of 3 letters or of 1,000.

**In symbols.** For a text with the letters $s_1, s_2, \dots, s_n$, a base $B$ and a modulus $M$:

```math
h = \left( s_1 B^{n-1} + s_2 B^{n-2} + \dots + s_{n-1} B + s_n \right) \bmod M
```

"Every letter times a power of the base, all added up, then the remainder." We had $B = 10$, $M = 97$, $n = 3$. Java's `String.hashCode` is this
**polynomial hash** with $B = 31$ and $M = 2^{32}$.

**Why it is true** that different texts rarely collide, if $M$ is a prime above every letter number and the base is drawn at random. Take two
different texts of the same length and subtract their hashes. For "cab" and "bae" the letters differ by 1, 0 and $-3$, so $B^2 - 3$ is left. The texts
collide exactly when this is 0 modulo $M$. With $B = 10$ it is 97: that was our bad luck. Of the 97 possible bases only 10 and 87 have this problem.
In general a polynomial in $B$ is left, with $n - 1$ as its highest power or less. At least one of the numbers in front of its powers is not 0 modulo
$M$, because at least one letter is different and both letters are smaller than $M$. Such a polynomial has at most $n - 1$ zeros, also modulo a prime
([Polynomials through points](../coding/README.md#polynomials-through-points)). So at most $n - 1$ of the $M$ possible bases are bad. For windows of
48 bytes and the prime $M = 2^{61} - 1$ the chance is at most $47 / 2^{61} \approx 2 \cdot 10^{-17}$.

**What a hash can promise.** Take the cheapest one that promises what you need:

| Promise | Meaning | You need it for |
|---|---|---|
| repeatable | the same number on every machine and in every run (`std::hash` promises it only within one run) | sharding, files, sketches |
| well mixed | flip one input bit, and every output bit changes with chance 1/2 | buckets, sampling, Bloom filters |
| collision resistant | nobody can find two inputs with the same hash | names of blocks, fingerprints |
| one-way | nobody can find an input for a given hash, except by trying | fixing a value in advance, key chains |
| keyed | only somebody with the secret key can compute it | webhooks, cursors, tokens |

**Mixing.** Multiplying modulo $2^{64}$ is fast, but it only mixes in one direction: a carry moves to the left, so output bit $j$ depends only on the
input bits 0 to $j$.

![For three hashes: how often each output bit changes when one input bit is flipped](images/avalanche.svg)

**What to look at:** every row flips one input bit. In the middle everything left of the diagonal is white: the high input bits have no effect on the
low output bits. SplitMix64 (right) multiplies twice and moves the top bits down in between (`x ^= x >> 30`). Every step can be undone, so two
different numbers never collide.

So take the *top* bits of a product, not `% 256`. (The rolling hash of many backup tools, `h = (h << 1) + G[byte]`, needs the same care: its lowest
bit knows only the last byte, its top bit the last 64 bytes.) With a random odd $a$ and a random $c$, `(a * x + c) >> 32` is a different cheap hash
for every choice of $a$ and $c$ (**multiply-shift**). A Count-Min sketch takes one for each row.

**Finding collisions.** Let a hash have $b$ bits and no weakness. Then every try is like drawing one of $2^b$ numbers.

- To hit a *given* hash (a second text for the same name), each try has the chance $2^{-b}$. This takes about $2^b$ tries
  ([Geometric: waiting for a success](../distributions/README.md#geometric-waiting-for-a-success)).
- To find *any two* equal hashes, all pairs count, and $n$ texts make about $n^2 / 2$ pairs. The first collision comes after about
  $1.25 \cdot 2^{b/2}$ texts on average, and a chance of 50% is reached a little earlier, at $1.18 \cdot 2^{b/2}$ texts
  ([The birthday problem](../probability/README.md#the-birthday-problem)).

![Number of texts to try against the length of the hash, measured and calculated](images/hash_work.svg)

**What to look at:** the dots are real searches (`./run number_theory/hash_work`). The scale is logarithmic. The blue line rises half as fast as the
red one, so for collisions only half of the bits count.

This answers the question. A 64-bit hash has its first collision after about 5 billion texts. For SHA-256 it takes about $4 \cdot 10^{38}$ texts, and
ten billion hashes per second would need $10^{21}$ years. Collisions exist, but nobody can find one. MD5 and SHA-1 are weaker than their length says:
real collisions were built in 2004 and in 2017. Use them against accidents, never against people.

**With a secret key.** Everybody can compute a SHA-256, so it does not tell you *who* sent something. **HMAC** hashes a secret key together with the
message: $t = \mathrm{HMAC}_k(m)$. The receiver knows the same key $k$, computes the tag $t$ again and compares. Without the key you would have to
guess 256 bits. (Don't hash key + message yourself: with SHA-256, somebody could add text at the end and still compute the right hash. HMAC hashes
twice to prevent this.)

**Patterns you will meet:**

| Pattern | What it gives you |
|---|---|
| the name is $H(\text{content})$ | equal content has equal names, and every change is noticed |
| a chain $h_i = H(h_{i-1}, \text{block}_i)$ | the last hash stands for everything before it |
| a key chain $K_{i+1} = H(K_i)$ | whoever gets $K_5$ can compute all later keys, but no earlier one |
| publish $H(s)$ today and the long random $s$ tomorrow | everybody can check that you did not change $s$ in between |
| $H(0, \text{leaf})$ but $H(1, \text{left}, \text{right})$ | nobody can present an inner node of a [Merkle tree](../graphs/README.md#trees) as a leaf |
| `crc32(word) % 32768`, or `crc32(id)` as a seed | a number for every word without a word list, and random numbers that every example can repeat |

**A scramble that can be undone.** Public ids should look random but never collide. A **Feistel round** cuts a number into two halves and turns
$(L, R)$ into $(R, L \oplus F_k(R))$, with any keyed hash $F_k$. Example: $L = 0110$, $R = 1011$ and $F_k(R) = 0101$ give $(1011, 0011)$. The way
back: the first half *is* $R$, so compute $F_k(R)$ again and XOR once more, $0011 \oplus 0101 = 0110$. Nobody ever has to invert $F_k$. Several rounds
mix both halves. If the result is too large for your range, scramble it again until it fits ("cycle walking"). This ends, because repeating a
one-to-one scramble always leads back to the start, and the start fits.

**Careful.** *"A hash can't be reversed, so hashed phone numbers are anonymous."* Nobody can calculate backwards, but everybody can try all inputs.
There are only $10^{10}$ phone numbers with ten digits, and one fast GPU computes that many SHA-256 hashes in about a second. For identifiers use a
secret key (HMAC). For passwords add a random **salt** and use a slow hash.

**Your turn.** (a) What is the toy hash of "bee" (base 10, modulo 97)? (b) A service cuts SHA-256 to 40 bits. After how many links do you expect the
first collision?

<details><summary>Answer</summary>

(a) "bee" is 255, and $255 = 2 \cdot 97 + 61$: the hash is 61. (b) $1.25 \cdot 2^{20} \approx 1.3$ million links. That is early, although $2^{40}$ is
almost a million times larger.

</details>

**Where it is used.**
[probabilistic: what a hash must do before you count with it](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#2-hashing-the-raw-material) ·
[blob storage: a rolling hash finds the places to cut a file](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#7-chunking-fixed-size-blocks-vs-content-defined-chunking) ·
[security: why password hashes must be slow](https://github.com/aman1117/system-design/blob/main/security/README.md#2-password-storage-salts-work-factors-and-the-attackers-arithmetic) ·
[chat system: key chains in a group](https://github.com/aman1117/system-design/blob/main/interviews/06-chat-system.md#64-groups-presence-and-typing-the-traffic-you-didnt-plan-for) ·
[rag: a number for every word](https://github.com/aman1117/ml/blob/main/rag/README.md#6-dense-retrieval-and-contrastive-learning)

---

## Public keys

**The question.** Two phones have never met. All their messages go through a server that can read everything. Can they agree on a secret number that
the server does not know, although it sees every single message? Guess: possible or impossible?

**Small example.** Everybody may know two numbers, $p = 23$ and $g = 5$.

1. Alice picks a secret, $a = 6$, and sends $5^6 \bmod 23 = 8$.
2. Bob picks a secret, $b = 15$, and sends $5^{15} \bmod 23 = 19$.
3. Alice takes Bob's 19 to the power of her secret: $19^6 \bmod 23 = 2$.
4. Bob takes Alice's 8 to the power of his secret: $8^{15} \bmod 23 = 2$. The same number!

The server saw 23, 5, 8 and 19, but not the 2. So it is possible. This is the **Diffie-Hellman** key exchange.

You can do it by hand, because you may take remainders at any time. Square again and again: $5^2 = 25 \equiv 2$, $5^4 \equiv 2^2 = 4$,
$5^8 \equiv 4^2 = 16$. Now $5^6 = 5^4 \cdot 5^2 \equiv 4 \cdot 2 = 8$, and
$5^{15} = 5^8 \cdot 5^4 \cdot 5^2 \cdot 5 \equiv 16 \cdot 4 \cdot 2 \cdot 5 = 640 = 27 \cdot 23 + 19$. An exponent with 2,048 bits needs only about
2,048 squarings and at most as many multiplications.

![The messages of a key exchange, and the powers of 5 modulo 97](images/diffie_hellman.svg)

**What to look at:** on the left, only the two blue numbers travel. On the right, the way from $x$ to $5^x$ is easy, but the dots show no pattern that
would lead back from a height to its $x$.

**RSA: a lock with two keys.** Take two primes, 3 and 11. Publish $n = 33$ and $e = 3$. Keep $d = 7$ secret. It fits because $e \cdot d = 21$ leaves
the remainder 1 when you divide it by $(3 - 1) \cdot (11 - 1) = 20$.

- Lock (encrypt) the message 4: $4^3 = 64 = 33 + 31$, so send 31.
- Open (decrypt) it: $31^7 \bmod 33$. Since $31 \equiv -2$, this is $(-2)^7 = -128 = -4 \cdot 33 + 4$. The message is 4 again.

**In symbols.** Read $m^e$ as "m to the power e".

```math
\begin{aligned}
\text{Diffie-Hellman:} \quad & A = g^a \bmod p, \quad B = g^b \bmod p, \quad \text{secret} = B^a \bmod p = A^b \bmod p = g^{ab} \bmod p \\
\text{RSA:} \quad & n = p \cdot q, \quad e \cdot d \equiv 1 \pmod{(p-1)(q-1)}, \quad c = m^e \bmod n, \quad m = c^d \bmod n
\end{aligned}
```

Here $p$ and $q$ are two different primes, and the message $m$ is a number from 0 to $n - 1$. (Real systems lock only a short key this way. A faster
cipher does the rest.)

A **signature** is the same lock used the other way round. The owner computes $s = m^d \bmod n$, where $m$ is the hash of a document. Everybody can
check that $s^e \bmod n = m$, but only the owner of $d$ can make $s$.

**Why it is true.**

*Diffie-Hellman* is one line: $(g^a)^b = g^{ab} = (g^b)^a$, and remainders may be taken at any time.

*Fermat's little theorem* does the work in RSA: **if $p$ is a prime that does not divide $a$, then $a^{p-1} \equiv 1 \pmod p$.** Here is the proof
with $p = 7$ and $a = 3$.

1. Multiply the numbers 1 to 6 by 3 and take remainders modulo 7: 3, 6, 2, 5, 1, 4. These are the same six numbers in another order. That is no
   accident: they are the stops of a walk with jump 3 around 7 slots, and it visits [every slot once](#primes-common-factors-and-full-cycles).
2. So both lists have the same product:
   $(3 \cdot 1)(3 \cdot 2)(3 \cdot 3)(3 \cdot 4)(3 \cdot 5)(3 \cdot 6) \equiv 1 \cdot 2 \cdot 3 \cdot 4 \cdot 5 \cdot 6$.
3. Collect the six threes: $3^6 \cdot 720 \equiv 720$. In other words, 7 divides $720 \cdot (3^6 - 1)$.
4. The prime 7 divides none of the numbers 1 to 6, so by the [key fact](#primes-common-factors-and-full-cycles) it does not divide their product 720
   either. So it must divide the other factor, $3^6 - 1$ (key fact again). That means $3^6 \equiv 1$. Check: $729 = 104 \cdot 7 + 1$.

With $p$ and $a$ instead of 7 and 3 every step is the same.

![Multiplying by 3 modulo 7 shuffles the numbers 1 to 6, and the powers of 3 return to 1](images/fermat.svg)

**What to look at:** on the left every number is hit exactly once, so the product can't change. On the right you see the result: after 6
multiplications you are back at 1.

*RSA gives the message back.* Opening $c$ gives the remainder of $(m^e)^d = m^{ed}$, because remainders may be taken at any time. The rule for $d$
says $e d = 1 + k (p - 1)(q - 1)$ for some whole number $k$. In the example, $21 = 1 + 1 \cdot 2 \cdot 10$.

1. Look at the remainder modulo $p$. If $p$ does not divide $m$, then $m^{ed} = m \cdot (m^{p-1})^{k (q-1)} \equiv m \cdot 1 = m$ by Fermat.
2. If $p$ divides $m$, then $m^{ed}$ and $m$ both have the remainder 0. Equal again.
3. The same is true modulo $q$. So $m^{ed} - m$ is a multiple of $p$ and of $q$. They are two different primes, so it is a multiple of $p q = n$ (key
   fact).
4. So $m^{ed}$ and $m$ have the same remainder modulo $n$. And $m$ is smaller than $n$, so this remainder is $m$ itself.

**The secret** $d$ **exists** whenever $e$ is coprime to $(p-1)(q-1)$. Read Euclid's algorithm backwards: $20 = 6 \cdot 3 + 2$ and
$3 = 1 \cdot 2 + 1$, so $1 = 3 - 2 = 3 - (20 - 6 \cdot 3) = 7 \cdot 3 - 20$. There is the 7. It is called the **inverse** of 3 modulo 20: multiplying
by 7 undoes multiplying by 3. Modulo a prime, every number except 0 has an inverse, so there you can always divide.

**What makes the real ones safe.** Not the formulas. Our toy is broken in a second: $33 = 3 \cdot 11$, so everybody finds 20 and then $d = 7$. And
whoever sees the 8 tries $5^1, 5^2, \dots$ and stops at $5^6$. The safety comes from size:

- **RSA:** multiplying two primes takes microseconds. Finding them again from $n$ is a problem for which nobody knows a fast method. In 2026 a number
  with 896 bits was split; it took [ten days on up to 2,048 GPUs](https://saweis.net/posts/rsa-896.html). Real keys have at least 2,048 bits, for
  which NIST estimates about $2^{112}$ steps.
- **Diffie-Hellman:** finding $a$ from $g^a \bmod p$ is called the **discrete logarithm**. For small numbers you write all powers into a table and
  look it up. (Storage systems multiply bytes with such a table: [Finite fields](../coding/README.md#finite-fields).) For a $p$ with 2,048 bits nobody
  can. Most systems today use the same idea with points on an elliptic curve (X25519). There, numbers with 256 bits are enough to force an attacker to
  about $2^{128}$ steps.
- **This is experience, not a theorem.** Nobody has proved that a fast method is impossible. A large quantum computer would have one. So browsers add
  ML-KEM, which rests on another problem: linear equations with small errors. Its usual public key has 1,184 bytes: 768 numbers of 12 bits, and 32
  bytes to rebuild the equations.
- **Finding large primes** is easy: draw an odd number $n$ and test it with Fermat. If $a^{n-1} \bmod n$ is not 1 for some $a$ from 1 to $n - 1$, then
  $n$ is not a prime. A few numbers like 561 pass although they are not prime. The **Miller-Rabin** test closes this gap: it also looks for a number
  that is not 1 or $-1$ but has the square 1. A prime $p$ has no such number: if it divides $x^2 - 1 = (x - 1)(x + 1)$, it divides one of the two
  factors. A number that is not a prime passes one round with a chance of at most 1/4 (we only tested this up to 1,500), and you do many rounds.
- **Real RSA adds random filling** ("padding") to the message, because this textbook version always locks equal messages in the same way. Use a
  library.

**Careful.** *"Diffie-Hellman protects me from the server in the middle."* Only if the server just listens. It could also *change* messages: do one
key exchange with Alice, another one with Bob, and pass the messages on after reading them. So Alice must know that the 19 really comes from Bob. TLS
solves this with a signature and a certificate.

**Your turn.** Take the primes 3 and 17 and $e = 3$. (a) Find $d$. (b) Open the message $c = 23$.

<details><summary>Answer</summary>

(a) $(3 - 1)(17 - 1) = 32$, and $3 \cdot 11 = 33 = 32 + 1$, so $d = 11$. (b) $n = 51$. $23^2 = 529 \equiv 19$, $23^4 \equiv 19^2 = 361 \equiv 4$,
$23^8 \equiv 16$. Then $23^{11} = 23^8 \cdot 23^2 \cdot 23 \equiv 16 \cdot 19 \cdot 23$. With $16 \cdot 19 = 304 \equiv -2$ this is $-46 \equiv 5$.
Check: $5^3 = 125 = 2 \cdot 51 + 23$.

</details>

**Where it is used.**
[networking: the key share in the first TLS message](https://github.com/aman1117/system-design/blob/main/networking/README.md#4-tls-2-rtts-then-1-then-0) ·
[security: who can sign a token and who can check it](https://github.com/aman1117/system-design/blob/main/security/README.md#3-sessions-vs-tokens-and-verifying-a-jwt-without-getting-owned) ·
[API design: why a public key must never be used as an HMAC secret](https://github.com/aman1117/system-design/blob/main/api_design/README.md#157-security-incident-class-jwt-alg-none-and-key-confusion) ·
[chat system: messages that the server can't read](https://github.com/aman1117/system-design/blob/main/interviews/06-chat-system.md#9-security-privacy-and-abuse)

---

## Check digits and CRC

**The question.** Your logs contain card numbers, which must be removed, and order numbers, which must stay. Both have 16 digits. How can a program
tell them apart without a list of all cards?

**Small example.** The last digit of a card number is a **check digit**. We compute one for the short number 5278. Go from right to left. Leave the
check digit $x$ alone, double the next digit, leave the next one, and so on. If a doubled digit is above 9, subtract 9 (**Luhn's rule**):

| digit | 5 | 2 | 7 | 8 | $x$ |
|---|---|---|---|---|---|
| doubled? | no | yes | no | yes | no |
| counts as | 5 | 4 | 7 | $16 - 9 = 7$ | $x$ |

The sum is $5 + 4 + 7 + 7 = 23$. Together with $x$ it must end in 0, so $x = 7$ and the full number is 52787. Type 52**8**87 by mistake, and the sum
is 31: an error. Swap the first two digits, 25787, and the sum is 24: an error.

**In symbols.** Let $d_1, d_2, d_3, \dots$ be the digits from right to left, and let $D(d)$ be the doubled digit, minus 9 if it is above 9:

```math
d_1 + D(d_2) + d_3 + D(d_4) + \dots \equiv 0 \pmod{10}
```

"The sum of all digits, every second one doubled, is a multiple of 10."

**Why it is true** that typing errors are noticed:

- **One wrong digit: always.** Doubling sends 0, 1, …, 9 to 0, 2, 4, 6, 8, 1, 3, 5, 7, 9. These are ten different results. So a wrong digit changes
  the sum by at least 1 and at most 9, and it no longer ends in 0.
- **Two neighbours swapped: almost always.** Swapping $a$ and $b$ changes the sum by $(D(a) - a) - (D(b) - b)$. The values $D(a) - a$ for the digits 0
  to 9 are 0, 1, 2, 3, 4, $-4$, $-3$, $-2$, $-1$, 0. Modulo 10 they are all different, except for 0 and 9. So only 09 and 90 can be mixed up.
- **A random number passes one time in ten**, because for any first digits exactly one last digit fits. So the check removes 90% of the false alarms,
  not all of them.

**The same idea for bits.** A file is a row of bits, and its check value is also a remainder: the **cyclic redundancy check** (CRC). The division is
even simpler than at school, because subtracting is XOR and nothing is ever carried. Take the message 1101 and the divisor 1011, and append three
zeros to the message. Then put the divisor under the first 1 and XOR, again and again:

![A long division with XOR, and the share of errors that an 8-bit CRC misses](images/crc.svg)

**What to look at:** on the left the remainder 001 replaces the three zeros, and 1101001 is sent. The receiver divides again; the remainder must be 0.
On the right the share of missed errors for a CRC with 8 bits. The length counts from the first wrong bit to the last one. Up to 8 bits nothing is
missed, 9 bits are missed once in 128 times, and longer damage once in 256 times.

In symbols, bits are the coefficients of a polynomial: 1101 is $x^3 + x^2 + 1$ and the divisor 1011 is $g(x) = x^3 + x + 1$. Coefficients are added
modulo 2, so $1 + 1 = 0$. With $r$ check bits,

```math
\text{CRC}(x) = m(x) \cdot x^r \bmod g(x)
```

**Why it works.** What is sent is a multiple of $g$. Damage flips some bits, which is an XOR with an error pattern $E$. So the receiver's remainder is
the remainder of $E$ alone, and an error is missed only if $E$ itself is a multiple of $g$. Now multiply $g$ by any other row of bits. The first 1 of
the result comes only from the first 1 of both, and its last 1 only from the last 1 of both, so nothing can cancel them. From its first 1 to its last
1, a multiple of $g$ is therefore never shorter than $g$, which starts and ends with a 1 and has $r + 1$ bits. **Damage inside $r$ neighbouring bits
is always noticed.** (Wrong bits that are far apart can be missed, even if there are only two: 1000 0001 is a multiple of 1011.) Longer random damage
goes unnoticed about once in $2^r$ times: for CRC-32, once in 4.3 billion. This also helps in another way: GitHub's tokens end with a CRC-32, so a
program that searches for leaked tokens almost never takes a random text for one.

**Careful.** *"The CRC is right, so nobody has changed the file."* A CRC contains no secret. Whoever changes the file can compute a new CRC and write
that too. It protects you from broken cables and disks, not from people:

| Check | Notices | But |
|---|---|---|
| check digit | typing errors | 1 of 10 random numbers passes |
| CRC-32, 4 bytes | flipped bits, half-written records | not a change on purpose |
| [SHA-256](#hash-functions), 32 bytes | every change, if you got the hash from a safe place | not who sent it |
| [HMAC](#hash-functions) | every change by somebody without the key | everybody who can check can also make it |
| [signature](#public-keys) | every change, and who signed | slower than the others |

**Your turn.** (a) Find the check digit of 1946. (b) A log contains 5 million random 16-digit numbers. How many of them look like a card to Luhn's
rule?

<details><summary>Answer</summary>

(a) From the right: 6 is doubled, $12 - 9 = 3$; 4 stays; 9 is doubled, $18 - 9 = 9$; 1 stays. The sum is $3 + 4 + 9 + 1 = 17$, and 3 are missing to
20: the number is 19463. (b) One in ten: about 500,000. So use the rule together with the name of the field or the first digits.

</details>

**Where it is used.**
[observability: removing card numbers from logs](https://github.com/aman1117/system-design/blob/main/observability/README.md#the-logging-platform-agent-buffer-indexer-tiers) ·
[storage engines: where recovery stops reading a damaged log](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#5-crash-safety-the-write-ahead-log-fsync-checksums-and-torn-writes) ·
[blob storage: finding silent damage on disks](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#14-integrity-checksums-end-to-end-scrubbing-and-bit-rot) ·
[security: GitHub tokens end with a checksum](https://github.com/aman1117/system-design/blob/main/security/README.md#197-github-token-formats-built-for-secret-scanning)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "One server more moves only a few keys." | With `hash % n` it moves $n / (n + 1)$ of them. | Use consistent hashing, or a fixed number of logical shards. |
| "`x % n` is always between 0 and n − 1." | In C++, `-7 % 3` is `-1`. | Use unsigned numbers, or `(x % n + n) % n`. |
| "Base64 hides the content." | It is only another way to write bytes. | Encryption needs a key. |
| "A larger number is a newer number." | A 32-bit counter starts again at 0. | Compare the difference on the circle. |
| "One parity disk survives two failures." | One equation can't give two unknowns. | More losses need more equations: Reed-Solomon. |
| "64 bits are plenty for unique hashes." | The first collision comes after about 5 billion values, not $2^{64}$. | Only half of the bits count against collisions. |
| "A hash is one-way, so hashed data is anonymous." | Phone numbers can all be tried in a second. | Use a key for identifiers, salt and a slow hash for passwords. |
| "The checksum is right, so the file is genuine." | An attacker computes a new checksum. | Use HMAC or a signature. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A ring buffer has 64 slots, and position $p$ goes to slot `p % 64`. $1000 = 15 \cdot 64 + 40$. In which slot is
position 1,000?

<details><summary>Answer</summary>

In slot 40, the remainder.

</details>

**2.** *(Finish the last two steps.)* An id ends with 3 bits for the worker and 5 bits for a counter. The id is 1,234. First,
$1234 = 38 \cdot 32 + 18$, so the counter is 18. Then $38 = 4 \cdot 8 + 6$, so the worker is … and the time is … .

<details><summary>Answer</summary>

Worker 6, time 4. Check: $(4 \cdot 8 + 6) \cdot 32 + 18 = 1234$.

</details>

**3.** You want to store $10^{12}$ different links with codes made of the 62 letters and digits. How many characters does a code need?

<details><summary>Answer</summary>

$L$ characters give $62^L$ codes. $62^6 = 5.7 \cdot 10^{10}$ is too small, $62^7 = 3.5 \cdot 10^{12}$ is enough: 7 characters. With
[logarithms](../exponents_logs/README.md#logarithms): $12 / \log_{10} 62 = 12 / 1.79 = 6.7$, rounded up.

</details>

**4.** Packets carry a 16-bit number. You have just seen number 65,530. Now number 4 arrives. Is it newer or older, and by how many packets?

<details><summary>Answer</summary>

$(4 - 65{,}530) \bmod 65{,}536 = 10$. That is less than half of the circle (32,768), so the packet is newer, 10 packets later.

</details>

**5.** A topic grows from 6 to 8 partitions. What share of the keys moves? What if it grows from 6 to 12?

<details><summary>Answer</summary>

The remainders modulo 6 and 8 repeat after 24, and only 0 to 5 agree. So $6/24 = 1/4$ stay and 75% move. Doubling to 12: the pattern repeats after 12,
6 of 12 stay, half of the keys move.

</details>

**6.** You name pictures by the first 48 bits of their SHA-256. You have 10 million pictures. How likely is it that two different pictures share a
name?

<details><summary>Answer</summary>

There are about $(10^7)^2 / 2 = 5 \cdot 10^{13}$ pairs, and each pair collides with probability $2^{-48} = 3.6 \cdot 10^{-15}$. The expected number of
collisions is 0.18, so the probability of at least one is $1 - e^{-0.18} \approx 0.16$, that is 16%
([The birthday problem](../probability/README.md#the-birthday-problem)). Far too high. Keep the whole hash.

</details>

**7.** A hash table has 64 slots. If a slot is taken, the search jumps 12 slots further. How many slots can it reach? What would you change?

<details><summary>Answer</summary>

$\gcd(12, 64) = 4$, so only $64 / 4 = 16$ slots. The search can fail while 48 slots are free. Use an odd jump: it is coprime to 64 and reaches all of
them.

</details>

**8.** Three data disks and a parity disk. Disk B is broken, the others hold $A = 1001$, $C = 0011$ and $P = 1100$. What was on disk B?

<details><summary>Answer</summary>

$1001 \oplus 0011 = 1010$ and $1010 \oplus 1100 = 0110$.

</details>

**9.** What is the remainder of $2^{1000}$ when you divide it by 7? No computer.

<details><summary>Answer</summary>

By Fermat, $2^6 \equiv 1 \pmod 7$. And $1000 = 166 \cdot 6 + 4$, so $2^{1000} = (2^6)^{166} \cdot 2^4 \equiv 1 \cdot 16 \equiv 2$.

</details>

**10.** A card filter deletes every 16-digit number that passes Luhn's rule. A log file has 3 million order numbers with 16 random digits. How many of
them will be deleted by mistake, on average?

<details><summary>Answer</summary>

Each one passes with probability 1/10. By [linearity](../expectation/README.md#linearity-of-expectation) that is $3{,}000{,}000 / 10 = 300{,}000$.

</details>

**11.** *(Explain it.)* A friend says: "My public key is public. So everybody can sign in my name." Answer in three sentences.

<details><summary>One possible answer</summary>

The public key $e$ can only *check* a signature: it takes the signature to the power $e$ and compares the result with the document's hash. To *make* a
signature you need the secret $d$ with $e d \equiv 1$ modulo $(p-1)(q-1)$, and for that you must know the two primes $p$ and $q$. Everybody knows
their product $n$, but nobody knows a method that finds two large primes from their product in a reasonable time.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. Why is hash(key) % N a bad way to choose a cache server, and what do you do instead?</summary>

When $N$ changes to $N + 1$, a key stays only if both remainders are equal, and that is true for one key in $N + 1$. From 10 to 11 servers 91% of the
keys move, the cache is almost empty, and the database gets the whole load. Consistent hashing moves only the new server's share, 9%. The other
solution is a fixed number of logical shards, for example 16,384, and a table that says which server owns which shard.

</details>

<details><summary>2. What is inside a Snowflake-style id, and why is the time at the front?</summary>

A timestamp in milliseconds, a worker or shard number and a counter, each in its own bits. Because the time has the highest places, comparing two ids
compares their times first: ids are sorted by time, which is good for B-trees and for paging. With 41 bits of milliseconds the time lasts 69.7 years
from the chosen start.

</details>

<details><summary>3. How does a disk array with one parity disk survive a failure? Why only one?</summary>

The parity disk stores the XOR of all data disks, so every column of bits has an even number of ones. A missing bit is the one that makes the column
even again. With two missing disks there is one equation for two unknowns. For more failures you need independent equations, as in Reed-Solomon codes.

</details>

<details><summary>4. A C++ service computes partition = hash % n and sometimes reads partitions[-3]. What happened?</summary>

The hash is stored in a signed type and is sometimes negative, and in C++ the remainder then is negative too. Make the hash unsigned, or clear the top
bit. Don't use `abs`: the smallest negative number has no positive partner.

</details>

<details><summary>5. CRC, SHA-256, HMAC, signature: when do you use which?</summary>

CRC against accidents, such as flipped bits and half-written records: 4 bytes, very fast. SHA-256 as a name for content: nobody can find two contents
with the same name. HMAC if both sides share a secret and you want to know that the message comes from one of them. A signature if many people must
check it but only one may make it, because checking needs only the public key.

</details>

<details><summary>6. SHA-256 is one-way. Why is it still wrong for passwords?</summary>

One-way means that nobody can calculate backwards. But an attacker can try likely passwords, and one GPU tries about ten billion per second. A random
salt per user stops him from testing one guess against all users, and a slow hash (Argon2, bcrypt, PBKDF2 with 600,000 rounds) makes each guess about
a million times more expensive.

</details>

<details><summary>7. Explain Diffie-Hellman in one minute. What does it not protect against?</summary>

Both sides know $g$ and $p$. Each picks a secret exponent and sends $g$ to this power, modulo $p$. Each takes the number it receives to its own secret
power, and both get $g^{ab}$. A listener would have to find the exponent from the power, and for large numbers nobody knows how. It does not protect
against somebody who changes the messages and plays Bob for Alice and Alice for Bob. So the messages must be signed.

</details>

<details><summary>8. Why does Maglev use a table with a prime number of slots?</summary>

Every server walks through the table with its own jump. The walk visits $M / \gcd(\text{jump}, M)$ slots. For a prime $M$ the greatest common divisor
is always 1, so every server can reach every slot and always finds a free one.

</details>

<details><summary>9. What is transaction id wraparound in PostgreSQL?</summary>

Transaction ids have 32 bits and are compared on a circle: the 2.1 billion before the current one are the past, the others the future. A row that is
older than that would suddenly look like it comes from the future and disappear. VACUUM marks old rows as frozen, which means "always in the past". If
vacuuming falls too far behind, the database stops accepting new transactions to protect the data.

</details>

## Resources

- [Computerphile: Secret Key Exchange (Diffie-Hellman)](https://www.youtube.com/watch?v=NmM9HA2MQGI): the idea in nine minutes. The maths is in a
  second video.
- [3Blue1Brown: How secure is 256 bit security?](https://www.youtube.com/watch?v=S9JGmA5_unY): what $2^{256}$ guesses would mean, in five minutes.
- [Julia Evans: Examples of problems with integers](https://jvns.ca/blog/2023/01/18/examples-of-problems-with-integers/): overflow, negative
  remainders and byte order in real programs.
- [Ross Williams: A painless guide to CRC error detection algorithms](https://www.zlib.net/crc_v3.txt): from the long division to the fast table code.
- [Crypto 101](https://www.crypto101.io/): a free book about ciphers, hashes, message tags and signatures, and how they are broken.
- Next in this repo: [Error-correcting codes](../coding/README.md), which repair what this module only detects, and
  [Hashing and approximate counting](../sketches/README.md).
