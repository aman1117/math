# Error-correcting codes

Disks die, bits flip, packets get lost. A second copy helps, but it costs as much as the data. This module shows how a few extra bytes can repair a
lot of damage, and why this needs numbers in which you can always divide. The same idea works inside object stores, RAID 6, QR codes and shared keys.

The module is one story. Two points fix a line. So store four points of a line on four disks, and any two of them bring the line back. For bytes this
needs a new arithmetic. For more disks it needs curves instead of lines. The last lesson calculates what a repair costs.

**After this module** you can say how many errors a code repairs and how many it only notices, multiply and divide bytes by hand, prove why any 10 of
14 disks are enough, and compare the costs of copies, Reed-Solomon codes and local groups.

**Before you start:** you need XOR ([XOR and parity](../number_theory/README.md#xor-and-parity)) and remainders
([Remainders and modular arithmetic](../number_theory/README.md#remainders-and-modular-arithmetic)). Quick test: if $6 \oplus 3 = 5$ and
$12 \bmod 7 = 5$ make sense to you, you are ready. The lesson on Reed-Solomon also mentions
[linear equations](../matrices/README.md#linear-equations-and-inverses), but its proof does not need them.

## In this module

| Lesson | The question it answers |
|---|---|
| [Hamming distance](#hamming-distance) | Three copies of a block are not equal. How many may be wrong? |
| [Finite fields](#finite-fields) | Why can't lost bytes be rebuilt with `uint8_t` arithmetic? |
| [Polynomials through points](#polynomials-through-points) | Which curve is fixed by exactly 10 points? |
| [Reed-Solomon: any k of n](#reed-solomon-any-k-of-n) | How can data survive any four dead disks with only 1.4 times its size? |
| [The price of repair](#the-price-of-repair) | How much must be read to replace one dead disk? |

| File | What it shows |
|---|---|
| `rebuild_visual.cpp` | **Step by step in your terminal:** from a line on paper to six disks that hold a text. You can guess before each answer. |
| `flips.cpp` | Flips and hides bits in every possible way and shows what several codes can do about it. Change the noise and the number of copies. |
| `any_k_of_n.cpp` | Tries every way to lose m of k + m shards. Two ways to make the extra shards look right and lose data. Change k and m. |
| `codes.hpp` | The small tools behind all programs: arithmetic with ordinary numbers, remainders and bytes, and one function that puts a curve through points in each of them. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module coding`). |
| `coding_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** as listed. Run `./run coding/rebuild_visual` before the second lesson: it is the short version of the whole way. Run it again
after the fourth lesson and explain each step aloud. Do the [mixed practice](#mixed-practice) on another day.

---

## Hamming distance

**The question.** Disks sometimes return wrong bytes without any error message. To be safe, you keep three copies of every block. One day you read all
three, and they are not equal. How many of the three may be wrong so that you still find out what was stored: only one, or even two? And why does the
answer change if every copy carries a small [checksum](../number_theory/README.md#check-digits-and-crc)?

**Small example.** Look at a single bit. It is stored three times, so only two patterns are correct: 000 and 111. You read 010. Count the places where
it differs from each correct pattern: one place from 000, two places from 111. One flipped bit is more likely than two, so you decide for 000. This is
a vote, two against one.

Now let two copies be wrong. 000 was stored, and you read 110. This is nearer to 111, and the vote gives the wrong answer. So the three copies repair
one wrong copy, not two.

With checksums you know *which* copies are bad. Write a question mark there: you read ?0?. Only one correct pattern fits, 000. Now even two bad copies
are no problem. The two kinds of damage have names:

- An **error** is a wrong value at a place that nobody knows.
- An **erasure** is a missing value at a known place: a dead disk, or a block with a wrong checksum.

**In symbols.** The **Hamming distance** of two rows of the same length is the number of places in which they differ. For bits, XOR writes a 1 at
exactly these places. So count the ones, which programs call "popcount":

```math
d_H(a, b) = \mathrm{popcount}(a \oplus b) \qquad\qquad d_H(1010, 1001) = \mathrm{popcount}(0011) = 2
```

"The distance is the number of ones in a XOR b." In C++: `std::popcount(a ^ b)`.

The patterns that may be stored are called **code words**, and all of them together are a **code**. The **distance of the code**, written $d$, is the
smallest Hamming distance between two different code words. For 000 and 111 it is $d = 3$. This one number says what the code can do:

| The code can … | up to | $d = 3$ | $d = 4$ | $d = 5$ |
|---|---|---|---|---|
| notice errors | $d - 1$ | 2 | 3 | 4 |
| repair errors | $\lfloor (d - 1) / 2 \rfloor$ | 1 | 1 | 2 |
| fill in erasures | $d - 1$ | 2 | 3 | 4 |

![Eight patterns of three bits as corners of a cube, and the steps between two code words](images/corners.svg)

**What to look at:** on the left every edge flips one bit, so the Hamming distance is the number of edges on the shortest way. Blue corners are nearer
to 000, orange corners are nearer to 111. On the right, damage moves you step by step away from A. As long as you stay in the blue zone, A is the
nearest code word. For $d = 4$ there is a point in the middle: you see that something is wrong, but not what was stored.

With $d = 3$ you must choose. Either you only notice, up to two flips. Or you repair one flip, and then two flips can lead you to a wrong code word.
With $d = 4$ you can repair one flip *and* notice two: after two flips every code word is at least two steps away, so you never repair by mistake.

**Why it is true.**

1. *Notice.* Fewer than $d$ flips can't turn a code word into another code word. So what you read is not a code word, and you see the damage.
2. *Fill in.* Let fewer than $d$ places be missing. If two code words both agreed with everything you can still read, they would differ only in the
   missing places. That is fewer than $d$ places, which is impossible. So only one code word fits.
3. *Repair.* Let $a$ be the stored word, $r$ what you read, and $b$ any other code word. Let $t$ bits be flipped, with $2t < d$. In every place where
   $a$ and $b$ differ, $r$ differs from at least one of them. So this place is counted in $d_H(a, r) = t$ or in $d_H(r, b)$, and
   $d \le d_H(a, b) \le t + d_H(r, b)$. This means $d_H(r, b) \ge d - t$, and $d - t$ is larger than $t$. So $a$ is $t$ steps away from $r$, and every
   other code word is farther away. Choose the nearest one.
4. *Not more.* Take two code words that differ in exactly $d$ places. Flip all $d$, and you read the other word: nobody notices. Lose all $d$, and
   both words fit. Flip half of them (rounded up), and the wrong word is at least as near as the right one.

So an error costs twice as much as an erasure. That is why storage systems keep a checksum with every piece of data: it turns errors into erasures.
(Both at once: $t$ errors and $e$ erasures can be repaired if $2t + e < d$. Without the $e$ missing places, code words still differ in at least
$d - e$ places. Then use step 3.)

**A cheaper code than three copies.** In 1950 Richard Hamming published a code that repairs one flipped bit with much less. It has 7 places, with the
numbers 1 to 7. Four data bits go to the places 3, 5, 6 and 7. Then fill the places 1, 2 and 4 with one aim: **the XOR of the numbers of all places
that hold a 1 must be 0**.

| Place | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| The data 1011 | | | 1 | | 0 | 1 | 1 |
| Stored | 0 | **1** | 1 | 0 | 0 | 1 | 1 |

The data put ones at the places 3, 6 and 7. In binary $011 \oplus 110 \oplus 111 = 010$, that is 2. So place 2 gets a 1, and the XOR is 0. (The
numbers 1, 2 and 4 are 001, 010 and 100, so with these three places you can bring any XOR to 0.)

Now the bit at place 5 flips. The ones are at 2, 3, 5, 6 and 7, and the XOR of these numbers is 5. The code tells you *where* the error is! It must:
the XOR was 0 before, and the flip has put one number into it or taken one out. For XOR both are the same.

Three extra bits for four data bits, instead of eight. The memory of servers uses [codes of this kind](https://en.wikipedia.org/wiki/ECC_memory),
often with 8 check bits for 64 data bits. Seven are enough to name the place, and the eighth makes the distance 4: repair one flipped bit, notice two.
Run `./run coding/flips` to see all patterns.

**The same distance measures similarity.** SHA-256 can't tell you that two pictures are almost equal: one changed byte changes
[half of all its bits](../number_theory/README.md#hash-functions). For near-copies people use special hash functions that change only a little when
the content changes a little. Their results are called **fingerprints**: SimHash for texts
([Similar sets and vectors](../sketches/README.md#similar-sets-and-vectors-minhash-and-lsh)), PDQ for pictures. Two fingerprints mean "the same thing"
if their Hamming distance is small:

| Fingerprint | Bits | "The same" if at most | Two unrelated ones |
|---|---|---|---|
| SimHash of a web page (Google's crawler) | 64 | 3 bits differ | 32 ± 4 bits differ |
| PDQ of a picture | 256 | 31 bits differ | 128 ± 8 bits differ |

The last column assumes that every bit is like the toss of a coin. Then half of the $n$ bits differ, with a standard deviation of $\sqrt{n} / 2$
([Adding random quantities](../expectation/README.md#adding-random-quantities)). Web pages share many common words, so their fingerprints are nearer
to each other than this. For this reason the web crawler in `system-design` gives rare words more weight.

![How many bits differ between two unrelated fingerprints of 256 bits](images/fingerprints.svg)

**What to look at:** the green zone is 12 standard deviations away from the middle of the blue hill. The chance that two unrelated fingerprints of 256
bits land in it is about $8 \cdot 10^{-38}$.

**Careful.** *"I put the fingerprints of all forbidden pictures into a hash table and look up every upload."* This finds only the distance 0. A
picture that was compressed again has a few other bits, and it passes. You need all fingerprints within distance 31. One comparison of 256 bits is
four XORs and four popcounts, a few nanoseconds. For millions of fingerprints, cut them into [blocks](../counting/README.md#the-pigeonhole-principle):
if few bits differ, some block is almost untouched.

**Your turn.** A code has the four code words 00000, 01011, 10101 and 11110. (a) What is its distance? (b) You read 01111, and at most one bit has
flipped. What was stored? (c) You read 1?1?0 with two missing bits. What was stored?

<details><summary>Answer</summary>

(a) The six pairs differ in 3, 3, 4, 4, 3 and 3 places. The smallest number counts: $d = 3$. (b) 01011, one place away. The others are 4, 3 and 2
places away. (c) 11110. The word 10101 does not fit, because it ends with 1. Two erasures are fine, because $2 \le d - 1$.

</details>

**Where it is used.**
[blob storage: a wrong checksum makes a shard an erasure](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#14-integrity-checksums-end-to-end-scrubbing-and-bit-rot) ·
[content moderation: finding copies of a known picture](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#61-hash-matching-exact-and-perceptual-at-76k-lookupss) ·
[probabilistic: near-copies among 8 billion pages differ in at most 3 bits](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#137-googles-crawler-simhash-at-billions-of-pages) ·
[web crawler: when are two pages the same?](https://github.com/aman1117/system-design/blob/main/interviews/09-web-crawler.md#63-content-dedup-exact-hashes-and-simhash-at-billions-of-pages) ·
[instagram: the check before a photo is published](https://github.com/aman1117/system-design/blob/main/interviews/27-instagram.md#62-the-processing-pipeline-what-to-compute-when-and-for-whom)

---

## Finite fields

**The question.** Two numbers must survive on four disks, and any two disks may die. The idea is simple: *two points fix a line*. Store four points of
one line. Whichever two disks are left, their two points give you the line back. But a disk stores bytes, the whole numbers from 0 to 255. C++ has an
arithmetic for bytes, `uint8_t`: after 255 comes 0. Does the trick work with it? Guess: yes or no?

**Small example.** The data are 3 and 6. Read them as the heights of a line at $x = 0$ and $x = 1$. The line climbs 3 per step, so the next heights
are 9 and 12. Disk 0 stores the height at $x = 0$, disk 1 the height at $x = 1$, and so on. Now try three kinds of numbers:

| | $x = 0$ | $x = 1$ | $x = 2$ | $x = 3$ |
|---|---|---|---|---|
| ordinary numbers | 3 | 6 | 9 | 12 |
| remainders modulo 7 | 3 | 6 | 2 | 5 |
| remainders modulo 8 | 3 | 6 | 1 | 4 |

*Ordinary numbers.* Disks 1 and 2 die. From 3 to 12 the line climbs 9 in 3 steps, that is $9 / 3 = 3$ per step. Everything is back. But these numbers
don't stay small: the data 200 and 10 would give $-180$ and $-370$, and they don't fit into a byte.

*Modulo 7.* Now keep only remainders. There are seven numbers, 0 to 6. Disks 1 and 2 die again. From 3 to 5 the line climbs 2 in 3 steps. How much is
2 divided by 3 here? It is the number $s$ with $3 \cdot s = 2$. Try all seven: only $s = 3$ fits, because $3 \cdot 3 = 9 = 7 + 2$. Everything is back.

*Modulo 8.* This is a tiny byte with 3 bits. Disks 0 and 2 die. From 6 to 4 the line climbs $-2$, which is 6 modulo 8, in 2 steps. So we look for
$2 \cdot s = 6$. The number $s = 3$ fits. But $s = 7$ fits too, because $2 \cdot 7 = 14 = 8 + 6$. The second line is 7, 6, 5, 4. Nobody can say which
one was stored. The data is lost.

![Four disks on a line, in ordinary numbers, modulo 7 and modulo 8](images/three_lines.svg)

**What to look at:** black points are left, empty points must be calculated. Modulo 8, two different lines go through the same two black points.

The reason is $2 \cdot 4 = 8$, and this is 0 modulo 8. Add 4 to $s$, and $2 \cdot s$ does not notice. Two numbers that are not 0 but have the product
0 are called **zero divisors**. Real bytes have them too: $2 \cdot 128 = 256$, which is 0. So the answer to the question is no.

Modulo 7 works because 7 is a prime: [there you can always divide](../number_theory/README.md#public-keys). But 256 is not a prime. The nearest primes
are 251 and 257. With 251, five byte values have no place. With 257, the result can be 256, which does not fit into a byte. So we keep our 256 bytes
and change what "times" means.

**A new "times".** *Plus* is XOR. *Times* works like at school, but nothing is ever carried. Take $6 \cdot 3$ with 3 bits. Because $3 = 2 \oplus 1$,
we need $6 \cdot 2$, which is a shift (1100), and $6 \cdot 1$ (0110). XOR gives 1010. That is one bit too long. So take away a fixed pattern, 1011,
again with XOR: $1010 \oplus 1011 = 0001$. The result is $6 \cdot 3 = 1$. (This is the long division of the
[CRC](../number_theory/README.md#check-digits-and-crc), with the same divisor.)

![The table of products modulo 8, and the table of the new products](images/times_tables.svg)

**What to look at:** on the left the rows of 2, 4 and 6 contain zeros, and they repeat other numbers. On the right every row contains every number
exactly once. So "which $s$ gives $a \cdot s = c$" always has exactly one answer. In this world you can divide.

For bytes the pattern has 9 bits: 1 0001 1101, in hexadecimal `0x11D`. Three products:

- $128 \cdot 2$: the shift gives 1 0000 0000. That is one bit too long, and XOR with the pattern leaves 0001 1101. This is 29, not 0.
- $200 \cdot 2$: 1100 1000 becomes 1 1001 0000, and XOR with the pattern leaves 1000 1101. This is 141.
- $200 \cdot 3 = (200 \cdot 2) \oplus 200 = 141 \oplus 200 = 69$.

**In symbols.** A **field** is a set of numbers in which you can add, subtract, multiply and divide by everything except 0, and these rules hold (the
books call them *axioms*):

| Rule | In symbols | Example with bytes |
|---|---|---|
| order and brackets make no difference | $a + b = b + a$, $(ab)c = a(bc)$, … | $2 \cdot 200 = 200 \cdot 2$ |
| you can multiply out | $a(b + c) = ab + ac$ | $200 \cdot (2 \oplus 1) = 141 \oplus 200$ |
| 0 and 1 change nothing | $a + 0 = a$, $a \cdot 1 = a$ | $5 \oplus 0 = 5$ |
| every number has a negative | $a + (-a) = 0$ | $5 \oplus 5 = 0$: every byte is its own negative |
| every number except 0 has an inverse | $a \cdot a^{-1} = 1$ | $2 \cdot 142 = 1$, so $2^{-1} = 142$ |

Fractions are a field, and so are the remainders modulo a prime. Remainders modulo 256 are not. Our bytes are a **finite field** with 256 elements. It
is called GF(256) or GF($2^8$), read "G F two to the eight". GF stands for Galois field, after the mathematician Évariste Galois.

```math
a + b = a - b = a \oplus b \qquad\qquad a \cdot b = a(x) \, b(x) \bmod \left( x^8 + x^4 + x^3 + x^2 + 1 \right)
```

"Add with XOR. To multiply, read both bytes as polynomials (sums of powers of $x$), multiply them, and keep the remainder." The bits of a byte are the
coefficients of its polynomial: 6 is 110, that is $x^2 + x$, and 3 is $x + 1$. Their product is $x^3 + x^2 + x^2 + x = x^3 + x$, because $1 + 1 = 0$.
That is 1010, as above. And `0x11D` is the polynomial in the formula.

**Why it is true** that you can always divide. Follow it with 3 bits: $a = x^2 + x$ (the 6) and the pattern $g = x^3 + x + 1$ (1011).

1. *The pattern is like a prime.* It is not the product of two smaller polynomials. One of them would have to be $x$ or $x + 1$, and dividing $g$ by
   these leaves the remainder 1 both times. The word for this is **irreducible**. (With the pattern 1010, which is $2 \cdot 5$, the product
   $2 \cdot 5$ would be 0 again.) The same is true for `0x11D`: a product would need a factor of degree 1 to 4, where the **degree** is the highest
   power. There are only 30 such polynomials, and none of them divides it.
2. *So* $g$ *and* $a$ *have no common divisor except 1.* A divisor of $g$ is 1 or $g$ itself, and $g$ is too long to divide $a$. (Here $a$ is any
   number except 0.)
3. *Euclid's algorithm finds the inverse.* Divide with remainder until the remainder is 1, then read the steps
   [backwards](../number_theory/README.md#primes-common-factors-and-full-cycles). This works for polynomials too, because the long division makes the
   degree smaller in every step. Here one step is enough: $x^3 + x + 1 = (x + 1)(x^2 + x) + 1$. So $(x + 1)(x^2 + x)$ differs from a multiple of $g$
   only by 1: its remainder is 1. The inverse of 6 is $x + 1$, that is 3.
4. *No zero divisors.* Let $ab = 0$ and let $a$ be different from 0. Multiply both sides by the inverse of $a$: then $b = 0$.
5. *The other rules* hold for polynomials, and remainders may be taken [at any time](../number_theory/README.md#remainders-and-modular-arithmetic). So
   they hold here too.

**Faster: a table of powers.** Start with 1 and multiply by 2 again and again: 1, 2, 4, 8, 16, 32, 64, 128, 29, 58, 116, 232, 205, … After 255 steps
you are back at 1, and you have met every byte except 0 exactly once. A number whose powers reach everything except 0 is a **generator** (or
*primitive element*). So every byte $a$ except 0 is a power of 2. Its exponent is called $\log a$. To multiply you add exponents, as with
[logarithms](../exponents_logs/README.md#rules-of-logarithms):

```math
a \cdot b = 2^{(\log a + \log b) \bmod 255} \qquad\qquad a^{-1} = 2^{255 - \log a}
```

Example: $71 = 2^{253}$ and $69 = 2^{221}$. The sum is $474 = 255 + 219$, so $71 \cdot 69 = 2^{219} = 86$. That is three look-ups in tables and one
addition, and it is how blob storage multiplies two bytes. (0 has no logarithm, but a product with 0 is 0 anyway.)

**Why 255?** The number of steps until the powers of $a$ come back to 1 is the **order** of $a$. For every byte except 0, $a^{255} = 1$. The proof is
the one of [Fermat's little theorem](../number_theory/README.md#public-keys). Multiply all 255 bytes except 0 by $a$. No two results are equal,
because you can divide by $a$ again, and none is 0. So you get the same 255 bytes in another order, with the same product $P$. This means
$a^{255} \cdot P = P$, and dividing by $P$ gives 1. The order also divides $255 = 3 \cdot 5 \cdot 17$. With the order $e$, the powers are back at 1
after $e$, $2e$, $3e$ steps and so on, and at no other time. They are at 1 after 255 steps, so 255 is a multiple of $e$.

![The powers of 2 with the pattern 0x11D and with the pattern 0x11B](images/powers.svg)

**What to look at:** with `0x11D` the powers of 2 reach every byte once. With `0x11B`, the pattern of the cipher AES, they come back after 51 steps.
That is a field as well, and you can divide in it. But a table of powers of 2 would miss 204 bytes. (There you take the powers of 3.) If 2 is a
generator, the pattern is called **primitive**. `0x11D` is the smallest primitive pattern with 9 bits.

**Squares add up.** Multiply out $(a + b)^2 = a^2 + ab + ab + b^2$. The middle is something plus itself, so it is 0, and $(a + b)^2 = a^2 + b^2$. (The
books call squaring the *Frobenius map*.) Azure's code, which you meet [below](#the-price-of-repair), uses this: one of its extra shards multiplies
the data with fixed bytes $\alpha_j$ ("alpha j"), another one with their squares.

**Careful.** *"GF(256) is GF(256), so every library gives the same result."* The products depend on the pattern. `0x57` times `0x13` is `0xFE` in the
[standard of AES](https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.197-upd1.pdf), but `0xE0` with `0x11D`. (For mathematicians there is only one field
with 256 elements. But bytes are only *names* for its elements, and every pattern gives other names.) If one program writes data and another program
with another pattern repairs it, the result is garbage, without any error message.

**Your turn.** With `0x11D`: (a) How much is $5 \cdot 6$? (b) How much is $150 \cdot 2$? (c) Which byte is 1 divided by 2?

<details><summary>Answer</summary>

(a) $6 = 4 \oplus 2$, so $5 \cdot 6 = 20 \oplus 10 = 30$. (b) 1001 0110 becomes 1 0010 1100, and XOR with 1 0001 1101 leaves 0011 0001, that is 49.
(c) Go backwards from 1. Before the XOR it was 1 0001 1100, and before the shift 1000 1110. That is 142.

</details>

**Where it is used.**
[blob storage: arithmetic on bytes that you can divide](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#4-finite-fields-arithmetic-on-bytes-that-you-can-divide) ·
[blob storage: squares add up, so a simple sum decides if a loss can be repaired](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#6-local-reconstruction-codes-making-the-common-case-cheap) ·
[blob storage: exercise 1, what breaks with the pattern of AES](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#20-exercises) ·
[papers: Reed and Solomon, 1960](https://github.com/aman1117/system-design/blob/main/papers/README.md#blob-storage)

---

## Polynomials through points

**The question.** The Instagram design in the other repo cuts a photo into 10 pieces, called **shards**, and adds 4 extra ones. It says: "two points
fix a line, and in the same way any 10 points fix the curve through all 14". What kind of curve is this? And how can you be sure that no second curve
goes through the same 10 points?

**Small example.** For three points the curve is a parabola, $c_0 + c_1 x + c_2 x^2$. Its heights at $x = 1, 2, 3$ are 2, 3 and 6. The height at
$x = 0$ is lost.

First build three simple parabolas. We call them **switches**, because each one is 1 at one of the points and 0 at the two others:

| Switch | $x = 1$ | $x = 2$ | $x = 3$ | and at $x = 0$ |
|---|---|---|---|---|
| $\frac{(x - 2)(x - 3)}{(1 - 2)(1 - 3)}$ | 1 | 0 | 0 | 3 |
| $\frac{(x - 1)(x - 3)}{(2 - 1)(2 - 3)}$ | 0 | 1 | 0 | −3 |
| $\frac{(x - 1)(x - 2)}{(3 - 1)(3 - 2)}$ | 0 | 0 | 1 | 1 |

The top is 0 at the two other points. The bottom makes the switch 1 at its own point. Now add them up: 2 times the first, 3 times the second and 6
times the third. This is a parabola that goes through all three points. So the lost height at $x = 0$ is $3 \cdot 2 - 3 \cdot 3 + 1 \cdot 6 = 3$.

![Many parabolas through two points, and three switches](images/curves.svg)

**What to look at:** on the left many parabolas go through the two black points. The third point picks one of them. On the right are the three
switches. The squares are their heights at $x = 0$, the weights 3, −3 and 1.

The weights depend only on the *places* of the points, not on their heights. So a program computes them once and uses them for millions of bytes. And
nothing here needs ordinary numbers. Modulo 7 the weights are 3, 4 and 1 (because $-3$ is 4), and the height is
$3 \cdot 2 + 4 \cdot 3 + 1 \cdot 6 = 24$, which is 3 again.

**In symbols.** A **polynomial** with $k$ coefficients is $p(x) = c_0 + c_1 x + \dots + c_{k-1} x^{k-1}$. Its **degree**, the highest power in it, is
below $k$.

> In every field: for $k$ different places $x_1, \dots, x_k$ and any heights $y_1, \dots, y_k$ there is **exactly one** polynomial of degree below $k$
> with $p(x_i) = y_i$ for all $i$.

```math
p(x) = \sum_{i=1}^{k} y_i \prod_{j \ne i} \frac{x - x_j}{x_i - x_j}
```

"Every height times its switch, all added up." The sign $\prod_{j \ne i}$ multiplies one factor for each $j$ except $i$. This is **Lagrange's
formula**. So the curve through all 14 shards has a degree below 10: $c_0 + c_1 x + \dots + c_9 x^9$.

**Why it is true.**

*There is one:* the formula shows it. Every switch is a product of $k - 1$ factors with an $x$, so its degree is $k - 1$. The bottom is never 0,
because the places are different and a field has no zero divisors.

*There is no second one:*

1. *A zero takes one degree away.* Let $p(r) = 0$. Divide $p$ by $x - r$, as in the long division: $p(x) = (x - r) \cdot q(x) + c$ with a constant
   remainder $c$. Put in $x = r$: this gives $0 = 0 + c$. So $p(x) = (x - r) \cdot q(x)$, and the degree of $q$ is one smaller.
2. *The next zero is a zero of q.* Let $s$ be another place with $p(s) = 0$. Then $(s - r) \cdot q(s) = 0$. The first factor is not 0. In a field, a
   product is 0 only if one factor is 0, so $q(s) = 0$. Go on with $q$.
3. *So a polynomial of degree n has at most n zeros.* After $n$ zeros the degree is 0, and what is left is a constant. It is not 0, because it is
   still the number in front of the highest power of $p$. So there is no further zero.
4. *Two curves.* Let two polynomials of degree below $k$ go through the same $k$ points. Their difference is 0 at all $k$ places, but its degree is
   below $k$. By step 3 this is only possible if all its coefficients are 0. So the two polynomials are the same.

We used plus, minus, times and divided by, and nothing else. So this is true for ordinary numbers, for remainders modulo 7 and for bytes in GF(256).
That is why the last lesson was worth the trouble.

**The same as a table.** The heights are mixes of the coefficients: $p(x_i) = 1 \cdot c_0 + x_i \cdot c_1 + x_i^2 \cdot c_2 + \dots$ The numbers in
front form a table, the **Vandermonde matrix**:

```math
\begin{bmatrix} 2 \\ 3 \\ 6 \end{bmatrix} = \begin{bmatrix} 1 & 1 & 1 \\ 1 & 2 & 4 \\ 1 & 3 & 9 \end{bmatrix} \begin{bmatrix} c_0 \\ c_1 \\ c_2 \end{bmatrix} \qquad\qquad V_{ij} = x_i^{\,j} \quad (j = 0, 1, \dots, k - 1)
```

The theorem says that any $k$ rows with different $x$ give the coefficients back. In the language of matrices, these rows are
[independent](../matrices/README.md#independence-and-rank).

**Secret sharing.** The same curve can hide a secret. Three people should be able to open a safe, but only if at least two of them agree. The secret
is 3, and we work modulo 7 again. Take the secret as the height of a line at $x = 0$ and choose the climb by chance (0 to 6, all equally likely), say
3 as well. Ana gets the point $x = 1$ with the height 6, Ben $x = 2$ with 2, and Cem $x = 3$ with 5. (These are the four disks of the last lesson.)

![Seven lines through one point, and the only line through two points](images/secret.svg)

**What to look at:** on the left Ana is alone. For every secret from 0 to 6 there is exactly one line through her point. (The lines look bent, because
0 comes after 6.) On the right Ben has come, and only one line is left.

Two people have two points, so they know the line and its height at 0. One person knows **nothing**, not even a little. Every secret is still
possible, and because the climb was chosen by chance, none of them has become more likely than before. (This needs a field. With ordinary whole
numbers Ben's height would be the secret plus 2 times the climb, and he would know if the secret is even.) In general, take the secret as $c_0$ and
choose $c_1$ to $c_{k-1}$ by chance (0 is allowed). Then $k$ people can open the safe. To $k - 1$ points you can add any secret as the last point, and
exactly one curve fits. Adi Shamir [published this](https://web.mit.edu/6.857/OldStuff/Fall03/ref/Shamir-HowToShareASecret.pdf) in 1979. The program
Vault, which keeps the passwords of other programs, cuts the key that opens it into
[5 shares by default, and any 3 are enough](https://developer.hashicorp.com/vault/docs/commands/operator/init).

**Careful.** *"A quadratic equation has at most two solutions."* Only in a field. Modulo 8 the equation $x^2 = 1$ has four: 1, 3, 5 and 7. Step 2 of
the proof breaks: for $x = 3$ we get $(3 - 1)(3 + 1) = 2 \cdot 4 = 0$, although no factor is 0.

**Your turn.** A secret is shared with a line modulo 11. Ana has the point $x = 2$ with the height 7, Ben has $x = 5$ with 5. What is the secret? What
does Ana know when she is alone?

<details><summary>Answer</summary>

The line climbs $5 - 7 = -2$, that is 9 modulo 11, in 3 steps: $9 / 3 = 3$ per step. Two steps back from Ana: $7 - 2 \cdot 3 = 1$. The secret is 1.
Check with Ben: $1 + 5 \cdot 3 = 16$, which is 5. Alone, Ana knows nothing: each of the 11 secrets fits with exactly one climb.

</details>

**Where it is used.**
[instagram: any 10 points fix the curve through all 14](https://github.com/aman1117/system-design/blob/main/interviews/27-instagram.md#63-storage-layout-and-lifecycle-350-pb-a-year-that-never-goes-away) ·
[blob storage: the Vandermonde matrix and why its rows are independent](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data) ·
[object storage: the numbers a, b and a + b, any two of three](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#63-data-placement-and-erasure-coding-across-azs)

---

## Reed-Solomon: any k of n

**The question.** To survive any four dead disks with copies, you need five copies. That is 5 bytes on disk for every byte of data. Facebook's store
for older photos and videos, f4, cuts the data into 10 pieces, adds 4, and
[survives any four losses](https://www.usenix.org/system/files/conference/osdi14/osdi14-paper-muralidhar.pdf) inside a data centre with 1.4 bytes per
byte. How is this possible? And could somebody clever do it with 1.3, with the same 10 pieces of data?

**Small example.** Two bytes on four disks: 69 ("E") and 101 ("e"). They are the heights of a line at $x = 0$ and $x = 1$. We calculate in GF(256), so
plus and minus are XOR.

- One step of the line: $69 \oplus 101 = 32$.
- At $x = 2$: $69 \oplus 2 \cdot 32 = 69 \oplus 64 = 5$.
- At $x = 3$: $69 \oplus 3 \cdot 32 = 69 \oplus 96 = 37$.

The disks hold 69, 101, 5 and 37. Now both data disks die. From $x = 2$ to $x = 3$ there is $2 \oplus 3 = 1$ step, and the line climbs
$5 \oplus 37 = 32$. Go back to $x = 0$: $5 \oplus 2 \cdot 32 = 69$. One step further: $69 \oplus 32 = 101$. "Ee" is back. The other five ways to lose
two disks work in the same way.

This is a **Reed-Solomon code**, and storing data in this way is called **erasure coding**. Real shards are longer, and there are more of them. Then
every byte position has its own curve:

![A text in four rows of six bytes, and two more rows](images/stripe.svg)

**What to look at:** rows are disks. The green column is one curve with four coefficients. Its first four heights are the data, the next two go to the
extra disks. (The text is the one that the walk-through of blob storage uses.)

**In symbols.** Cut the data into $k$ pieces of the same size, the data **shards**. Add $m$ extra shards, often called *parity shards*. Together there
are $n = k + m$. Then

```math
\text{any } k \text{ of the } n \text{ shards are enough} \qquad\quad \text{bytes on disk per byte of data} = \frac{n}{k} = 1 + \frac{m}{k}
```

"You may lose any $m$ shards, and you pay $n / k$." This is written RS(k, m), so f4 uses RS(10, 4). Watch out: many books write RS(n, k) and call the
same code RS(14, 10).

| Code | $k$ | $m$ | Bytes per byte | Survives any | Where |
|---|---|---|---|---|---|
| three copies | 1 | 2 | 3.00 | 2 | new and popular data |
| one parity disk | 3 | 1 | 1.33 | 1 | [XOR and parity](../number_theory/README.md#xor-and-parity) |
| RS(4, 2) | 4 | 2 | 1.50 | 2 | the picture above |
| RS(6, 3) | 6 | 3 | 1.50 | 3 | [HDFS, the default when coding is switched on](https://hadoop.apache.org/docs/stable/hadoop-project-dist/hadoop-hdfs/HDFSErasureCoding.html) |
| RS(10, 4) | 10 | 4 | 1.40 | 4 | f4 |
| RS(17, 3) | 17 | 3 | 1.18 | 3 | [Backblaze](https://www.backblaze.com/blog/reed-solomon/) |
| RS(10, 8) | 10 | 8 | 1.80 | 8 | an object store that survives a fire in one zone (6 shards) and two more dead disks |

The first two rows belong to the family. With $k = 1$ the curve has degree 0. It is a constant, and all disks hold the same number: copies. With
$m = 1$ the extra shard can be the plain XOR.

![Bytes on disk against the number of losses, for copies and for shards](images/overhead.svg)

**What to look at:** every further copy adds a whole byte per byte. An extra shard adds only $1/k$.

The same subtraction works for databases that ask several copies. If $R$ of $N$ copies must answer, $N - R$ may be down. Aurora keeps 6 copies, and a
read needs 3 of them, so $6 - 3 = 3$ may be lost: a whole zone with 2 copies and one more.

**Why it is true.**

*Any k shards are enough.*

1. At one byte position, the $k$ data bytes are $k$ points with different $x$. They fix one curve of degree below $k$.
2. The extra bytes are more points of the same curve.
3. Whichever $k$ shards are left, they are $k$ points of this curve. By the [last lesson](#polynomials-through-points) only one curve goes through
   them. So you find it again, and with it every lost byte.

The places must be different, and there are only 256 bytes. So this code has at most 256 shards.

*Nobody can do better.* Count the possibilities. Let one shard have $S$ possible contents. Then the data have $S^k$. After $m$ losses, $n - m$ shards
are left, with only $S^{n-m}$ possible contents. They must still tell all possible data apart, so $S^{n-m} \ge S^k$, and this means $n - m \ge k$.
With 10 data shards and any 4 losses you need at least 14 shards: 1.4 is the limit, and 1.3 is impossible. (More data shards help: 20 + 4 is 1.2.)
Codes that reach this limit are called **MDS** (*maximum distance separable*).

The name comes from the [Hamming distance](#hamming-distance). Two different curves of degree below $k$ meet in at most $k - 1$ places. So two stored
columns differ in at least $n - (k - 1) = m + 1$ bytes, and some differ in exactly that many. This is the distance of the code. It fills in $m$
erasures, or it repairs $\lfloor m / 2 \rfloor$ errors at unknown places. A storage system has checksums, so all $m$ shards count. A QR code uses
Reed-Solomon with [the same field, `0x11D`](https://www.thonky.com/qr-code-tutorial/error-correction-coding), but the camera does not know which bytes
are dirty. So it needs [two extra bytes for every wrong one](https://www.qrcode.com/en/about/error_correction.html).

**What the programs really store: the table 1 / (x + y).** In the picture the first column gets the extra bytes 94 and 73. Blob storage stores 15 and
213 instead. Look at Lagrange's formula for an extra disk at the place $x$. The data $d_j$ sit at the places $y_j$:

```math
\begin{aligned}
p(x) &= \sum_j d_j \prod_{i \ne j} \frac{x - y_i}{y_j - y_i} = M(x) \cdot \sum_j \frac{1}{x - y_j} \cdot \frac{d_j}{w_j} \\
M(x) &= \prod_i (x - y_i) \qquad\qquad w_j = \prod_{i \ne j} (y_j - y_i)
\end{aligned}
```

The top is the product of all $x - y_i$, only $x - y_j$ is missing. So it is $M(x)$ divided by $x - y_j$. The bottom $w_j$ does not contain $x$. So
one fixed factor belongs to each shard: $M(x)$ to the extra shard, $w_j$ to the data shard $j$. Fixed factors other than 0 lose nothing, because
everybody can divide by them again. Leave them out, and write plus for minus:

```math
p_i = \sum_j \frac{d_j}{x_i + y_j}
```

Every shard is still a height of one curve, times a fixed factor. So any $k$ of them are still enough. The table of the numbers $1 / (x_i + y_j)$ is a
**Cauchy matrix**. For $x = 4$ and the data at 0, 1, 2, 3 its row is $\frac{1}{4}, \frac{1}{5}, \frac{1}{6}, \frac{1}{7}$, and in GF(256) these are
the bytes 71, 167, 122 and 186. The first extra byte is

```math
71 \cdot 69 \oplus 167 \cdot 101 \oplus 122 \cdot 115 \oplus 186 \cdot 32 = 86 \oplus 234 \oplus 109 \oplus 222 = 15
```

And $108 \cdot 15 = 94$, $108 \cdot 213 = 73$: the same numbers with the fixed factor 108. (Here all four $w_j$ are equal, so one factor is left for
everything.)

**How a decoder works.** Write down how each shard is made: one row of factors per shard. The first $k$ rows are trivial, because the data are stored
as they are (the code is **systematic**, so healthy reads calculate nothing). After a loss, take the rows of $k$ shards that are left. They are $k$
equations for the $k$ data shards. [Invert the table](../matrices/README.md#linear-equations-and-inverses) once and use it for every byte. If disk 1
and the first extra disk die, the row for disk 1 is 166, 210, 245, 4, and

```math
166 \cdot 69 \oplus 210 \cdot 115 \oplus 245 \cdot 32 \oplus 4 \cdot 213 = 246 \oplus 43 \oplus 203 \oplus 115 = 101
```

This is the lost "e".

**Careful.** *"Store the k coefficients of the curve and m heights. That is also any k of n."* The theorem speaks about $k$ *heights*, not about
coefficients. A counterexample modulo 7 with $c_0 + c_1 x + c_2 x^2$: the heights at $x = 1$ and $x = 6$ are $c_0 + c_1 + c_2$ and
$c_0 + 6 c_1 + c_2$, because $6^2 = 36$ is 1. If $c_0$ and $c_2$ are lost, both heights know only the sum $c_0 + c_2$. With bytes the mistake is
harder to see: RS(4, 2) and RS(6, 3) work, but RS(10, 4) with the heights at $x = 10$ to 13 loses data in 15 of 1,001 cases. `./run coding/any_k_of_n`
finds them. It also shows what `uint8_t` would do: 857 of 1,001.

**Your turn.** (a) The data bytes are 10 and 7. Calculate the two extra bytes, as in the small example. (b) Disks 0 and 3 die. Rebuild the 10. (c) You
must survive any 3 losses and may pay 1.25 bytes per byte. How many data shards do you need?

<details><summary>Answer</summary>

(a) One step is $10 \oplus 7 = 13$. $2 \cdot 13 = 26$ and $3 \cdot 13 = 26 \oplus 13 = 23$. So $10 \oplus 26 = 16$ and $10 \oplus 23 = 29$. (b) Left
are 7 at $x = 1$ and 16 at $x = 2$. That is $1 \oplus 2 = 3$ steps, and $7 \oplus 16 = 23$. One step is $23 / 3 = 13$, because $3 \cdot 13 = 23$. Then
$7 \oplus 13 = 10$. (c) $1 + 3 / k \le 1.25$, so $k \ge 12$: RS(12, 3).

</details>

**Where it is used.**
[blob storage: any k of n shards rebuild the data](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data) ·
[object storage: which code survives a lost zone](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#63-data-placement-and-erasure-coding-across-azs) ·
[file sync: 10 unknown pieces need 10 equations](https://github.com/aman1117/system-design/blob/main/interviews/11-file-sync.md#8-reliability-and-failure-modes) ·
[video streaming: 1.4 bytes on disk per byte instead of 3](https://github.com/aman1117/system-design/blob/main/interviews/10-video-streaming.md#2-back-of-the-envelope-estimates) ·
[replication: 6 copies, 3 are enough to read](https://github.com/aman1117/system-design/blob/main/replication/README.md#amazon-aurora-quorums-under-a-relational-database)

---

## The price of repair

**The question.** A disk with 20 TB dies. With three copies, a new disk is filled from another copy, and 20 TB travel over the network. How many TB
travel with RS(10, 4)? Guess: less than 20, because the pieces are small? About 20? Or more?

**Small example.** Take RS(4, 2) and one byte per shard. One byte is lost. Its curve has four coefficients, so you must read four other bytes to find
it: 4 bytes read for 1 byte rebuilt. With RS(10, 4) it is 10 for 1. The dead disk held 20 TB of shards, so **200 TB** travel.

It also takes time. Let 100 other disks help with the repair (the **helpers**). Each of them reads 50 MB/s, together 5 GB/s. Then 20 TB take 4,000 s,
about 1.1 hours. 200 TB take 11 hours, and during these hours the data has
[less protection](../reliability/README.md#durability-failure-against-repair).

**In symbols.** Count in shards. To rebuild one lost shard, this much must travel:

| Code | Shards that travel | Example |
|---|---|---|
| copies | 1 | 1 |
| Reed-Solomon | $k$ | RS(10, 4): 10 |
| local groups | the data shards of one group | Azure: 6 |
| regenerating codes, $d$ helpers | $\frac{d}{d - k + 1}$ | $k = 10$, $d = 13$: $13 / 4 = 3.25$ |

Read the last line as "d divided by d minus k plus 1". It is the least that can travel if each of the $d$ helpers sends only a part of its shard.

![Bytes on disk against shards that travel, for eight codes](images/repair.svg)

**What to look at:** the blue points go up to the left. More data shards make the disks cheaper and every repair more expensive. The two green points
show the ways out.

**Way out 1: local groups.** Most repairs replace a single shard. So Microsoft's Azure storage cuts its 12 data shards into two groups of 6. Each
group gets its own XOR shard, and two more shards run over all 12.

![Two groups of seven shards and two shards over everything](images/groups.svg)

**What to look at:** a lost shard is the XOR of the 6 others in its group. The code pays for 16 shards, like RS(12, 4), but most repairs read 6
instead of 12. The average over all 16 shards is $(14 \cdot 6 + 2 \cdot 12) / 16 = 6.75$.

The price: RS(12, 4) survives any 4 losses. The code with groups survives any 3, and only 1,568 of the 1,820 ways to lose 4, that is 86%. It has the
name LRC(12, 2, 2), for *local reconstruction code*. (The two shards over all 12 multiply the data with fixed bytes $\alpha_j$ and with their squares.
Which bytes are good? If each group has lost two data shards, add the two lost $\alpha$ in each group: the two sums must be different. The squares ask
for nothing more, because [squares add up](#finite-fields).)

**Way out 2: less from each helper.** You can also ask more disks, and take only a part from each. Here are four disks with two numbers each. (The
papers write $\ell = 2$ for two pieces per shard.) Any two disks give all the data back, try it:

| Disk 1 | Disk 2 | Disk 3 | Disk 4 |
|---|---|---|---|
| $a_1 = 3$ | $b_1 = 4$ | $a_1 + b_1 = 7$ | $a_2 + b_1 = 5$ |
| $a_2 = 1$ | $b_2 = 2$ | $a_2 + b_2 = 3$ | $a_1 + a_2 + b_2 = 6$ |

Disk 1 dies. The usual way reads two whole disks, 4 numbers. But one number from each of the three others is enough: 2, 3 and 6. Then
$a_2 = 3 - 2 = 1$ and $a_1 = 6 - 3 = 3$.

![One number from each of three disks rebuilds the fourth](images/three_numbers.svg)

**What to look at:** only the green numbers travel. The unknown $b_1$ is never needed. (For disk 4 one helper must first subtract its two numbers and
send the result. Then three numbers are enough there too.)

Three numbers are 1.5 disks, and the formula says the same: $k = 2$ and $d = 3$ give $3 / (3 - 2 + 1) = 1.5$. Codes that reach this limit without
using more disk are called **regenerating codes**, more exactly MSR codes (*minimum-storage regenerating*).

**Why it is true.** Three small proofs. All of them count possibilities, as in the last lesson.

1. *With "any k of n" you must ask at least k shards.* Suppose $k - 1$ shards were enough to calculate a lost one. Then these $k - 1$ shards would
   know $k$ shards, and so all the data. But they have only $S^{k-1}$ possible contents, and the data have $S^k$. (It is the same as in the
   [secret](#polynomials-through-points): $k - 1$ points say nothing about one more point.)
2. *So groups must give up "any k".* In Azure's group 6 shards determine the seventh. Take these 7 shards and 5 others. That is 12 shards, but one of
   them brings nothing new. They know only as much as 11 shards, and that is not enough. So there are losses of 4 shards that kill the data.
3. *The limit for parts.* Each of $d$ helpers sends a part of the size $\beta$ ("beta"), measured in shards. After the repair, the new shard must
   again work with any $k - 1$ others. Take $k - 1$ of the helpers as these others. They miss exactly one shard of information, so the new shard must
   bring one whole shard that they don't have. What they sent themselves is nothing new for them. So it must come from the other $d - (k - 1)$
   helpers: $(d - k + 1) \cdot \beta \ge 1$. All helpers together send $d \cdot \beta$, and this is at least $\frac{d}{d - k + 1}$. (Parts of
   different sizes don't help. The $d - k + 1$ smallest ones must also bring one whole shard, so the average part is again at least
   $\frac{1}{d - k + 1}$.)

Proof 3 says that nobody can do better. It does not say how to build such a code. For four disks you have seen one. For larger $k$ it is much harder;
[blob storage](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#6-local-reconstruction-codes-making-the-common-case-cheap)
names real ones. They also have a price: many helpers take part in every repair, and each of them reads many small pieces instead of a long one.

**When copies win.** The formulas count bytes only. A file of 4 KB as 10 + 4 shards needs 14 disks and 14 entries in an index. While a disk is dead,
every request for one of its shards reads 10 others (a **degraded read**). So new, small and popular data usually get copies, and large data that is
rarely read gets shards.

**Careful.** *"More extra shards make every repair more expensive."* No. RS(10, 4) and RS(10, 8) both read 10 shards. The price depends on $k$, the
number of data shards. The extra shards cost disk space.

**Your turn.** A disk with 16 TB of data shards dies. How many TB travel with (a) three copies, (b) RS(6, 3), (c) RS(12, 4), (d) Azure's groups, (e) a
regenerating code with $k = 6$ and 8 helpers?

<details><summary>Answer</summary>

(a) 16 TB. (b) $16 \cdot 6 = 96$ TB. (c) $16 \cdot 12 = 192$ TB. (d) $16 \cdot 6 = 96$ TB. (e) $8 / (8 - 6 + 1) = 8/3$ shards for one, so
$16 \cdot 8 / 3 = 42.7$ TB.

</details>

**Where it is used.**
[blob storage: local groups, and codes that read less of each shard](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#6-local-reconstruction-codes-making-the-common-case-cheap) ·
[blob storage: the interview questions about repair traffic (10 and 11)](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#19-interview-check) ·
[object storage: repairs move 1 PB per day](https://github.com/aman1117/system-design/blob/main/interviews/42-object-storage.md#2-back-of-the-envelope-estimates) ·
[blob storage: Azure's groups in practice](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#microsoft-azure-storage-local-reconstruction-codes)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "A code with distance 5 repairs 4 wrong bits." | It notices 4 and repairs 2. | An error costs twice as much as an erasure. |
| "`uint8_t` wraps around, so it is fine for this." | $2 \cdot 128 = 0$: two different lines can go through the same two points. | Dividing needs a field. |
| "In GF(256), $3 + 3 = 6$." | Plus is XOR, so $3 + 3 = 0$. | Every byte is its own negative. |
| "GF(256) is the same in every library." | The pattern can be `0x11D` or `0x11B`. | Writer and reader need the same pattern. |
| "A share of a secret tells a part of the secret." | With one point too few, every secret fits. | Below the limit you know nothing. |
| "RS(10, 4) is safer than three copies, so use it everywhere." | Repairs read 10 times as much, and small files become 14 tiny pieces. | Copies for new and popular data, shards for the rest. |
| "Four extra shards always survive four losses." | Azure's groups fail in 14% of these cases. | This holds for codes with "any k of n" only. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* A store keeps 204,179 different bytes with RS(4, 2). It needs $6 / 4 = 1.5$ bytes on disk per byte. How many bytes
are on disk?

<details><summary>Answer</summary>

$204{,}179 \cdot 1.5 \approx 306{,}269$. (The program in blob storage counts 306,366, because it fills every block up to a multiple of 4 bytes.)

</details>

**2.** *(Finish the last two steps.)* Two fingerprints are 1011 0010 and 1001 0110. Their XOR is 0010 0100. So their distance is … . If "the same"
means at most 3 different bits in 64, these two (all other bits are equal) are … .

<details><summary>Answer</summary>

The distance is 2, the number of ones. $2 \le 3$, so they count as the same.

</details>

**3.** A line modulo 7 goes through the points $x = 1$ with the height 4 and $x = 3$ with the height 0. What is its height at $x = 0$?

<details><summary>Answer</summary>

It climbs $0 - 4 = -4$, that is 3, in 2 steps. We need $2 \cdot s = 3$: $s = 5$, because $2 \cdot 5 = 10 = 7 + 3$. One step back from $x = 1$:
$4 - 5 = -1$, that is 6.

</details>

**4.** RS(10, 4) is spread over three zones, as evenly as possible. One zone burns down. Is the data safe? If not, how many extra shards does a code
with 10 data shards need?

<details><summary>Answer</summary>

14 shards in 3 zones: some zone holds at least $\lceil 14 / 3 \rceil = 5$
([The pigeonhole principle](../counting/README.md#the-pigeonhole-principle)). Five losses are more than 4, so the data is lost. With $m$ extra shards
you need $m \ge \lceil (10 + m) / 3 \rceil$. $m = 5$ works: 15 shards, 5 in each zone. RS(10, 5) costs 1.5 bytes per byte.

</details>

**5.** Data is stored with RS(10, 4), and four of its shards come back with wrong bytes. Can the data be rebuilt (a) if every shard has a checksum,
(b) without checksums? How many wrong shards are possible without checksums?

<details><summary>Answer</summary>

(a) Yes. The four bad shards are known, so they are erasures, and the code survives 4. (b) No. The distance is $4 + 1 = 5$, and that repairs
$\lfloor 4 / 2 \rfloor = 2$ errors at unknown places.

</details>

**6.** Every disk is down for 1% of the time, independently of the others. How often is a block unreadable with three copies, and how often with RS(4,
2)? Both survive any two losses. Guess first which one is better.

<details><summary>Answer</summary>

Three copies: all three must be down, $0.01^3 = 10^{-6}$. RS(4, 2): at least 3 of 6 must be down. There are $\binom{6}{3} = 20$ groups of three
([Choices: combinations](../counting/README.md#choices-combinations)), so this is about $20 \cdot 0.01^3 \cdot 0.99^3 = 1.9 \cdot 10^{-5}$. (Four or
more add almost nothing; see [Bernoulli and binomial](../distributions/README.md#bernoulli-and-binomial).) The copies are about 20 times better: with
6 disks, more things can break. RS(4, 2) needs only half of the space.

</details>

**7.** Solve $x \oplus 2x = 5$ in GF(256).

<details><summary>Answer</summary>

$x \oplus 2x = (1 \oplus 2) \cdot x = 3x$. And $3 \cdot 3 = 6 \oplus 3 = 5$, so $x = 3$. It is the only solution, because you can divide by 3.

</details>

**8.** Two unrelated web pages have random fingerprints of 64 bits. How many bits differ on average, and what is the standard deviation? How many
standard deviations away is a distance of 3?

<details><summary>Answer</summary>

Each bit differs with probability $1/2$ and has the variance $1/4$. For 64 bits the mean is 32 and the variance 16
([Adding random quantities](../expectation/README.md#adding-random-quantities)). So it is $32 \pm 4$, and $(3 - 32) / 4 = -7.25$ standard deviations.

</details>

**9.** You must survive any 4 losses and may use at most 1.25 bytes per byte. What is the smallest number of data shards? How much must then be read
when a disk with 10 TB dies?

<details><summary>Answer</summary>

$1 + 4/k \le 1.25$ gives $k \ge 16$: RS(16, 4). A repair reads 16 shards for one, so 160 TB. Cheap disks make expensive repairs.

</details>

**10.** A key is cut into shares so that any 3 of 5 people can use it. What is the degree of the random curve? Two people lose their shares. Is the
key lost? Two other people sell their shares to a thief. Does the thief know the key?

<details><summary>Answer</summary>

Three points must fix the curve, so its degree is at most 2: a parabola. Three shares are left, and that is exactly enough: the key is not lost. The
thief has two points. He knows nothing.

</details>

**11.** *(Explain it.)* A friend says: "Any four of fourteen disks may die, and I store only 1.4 times my data? That must be compression or magic."
Answer in three sentences.

<details><summary>One possible answer</summary>

It is neither. At every byte position the 10 data bytes are read as 10 points of one curve with 10 coefficients, and the 4 extra bytes are 4 more
points of it. Any 10 points fix such a curve, so whichever 10 disks are left, the curve and all lost points come back. Nothing is saved for free: the
extra 0.4 is the smallest possible price for any four losses, and every repair must read 10 other disks.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. How does Reed-Solomon survive any m lost shards?</summary>

At every byte position the $k$ data bytes are heights of a curve of degree below $k$ at $k$ places. The $m$ extra bytes are its heights at $m$ more
places. Any $k$ points fix such a curve, so any $k$ shards rebuild everything. The cost is $(k + m) / k$ bytes per byte. For 10 + 4 that is 1.4,
against 5 for copies that survive the same losses.

</details>

<details><summary>2. Why not calculate modulo 256? What do real systems use?</summary>

Modulo 256 there are zero divisors, for example $2 \cdot 128 = 0$. So you can't always divide, and different data can give the same surviving shards.
Real systems use the finite field GF(256): plus is XOR, times is a multiplication of polynomials with a remainder, for storage usually modulo `0x11D`.
In practice a product is a few look-ups in tables of powers of 2.

</details>

<details><summary>3. What is the difference between an error and an erasure? What does a checksum buy you?</summary>

An error is a wrong value at an unknown place, an erasure is a missing value at a known place. A code with distance $d$ fills in $d - 1$ erasures but
repairs only half as many errors, because it must also find the place. A checksum on every shard finds the place. So 10 + 4 survives 4 wrong shards
instead of 2.

</details>

<details><summary>4. How do you find slightly changed copies of a known picture? Why not with SHA-256?</summary>

SHA-256 changes half of its bits after any change, so near-copies look unrelated. A perceptual hash such as PDQ changes only a few of its 256 bits.
Compare fingerprints with XOR and popcount and accept up to about 31 different bits. Unrelated pictures differ in 128 ± 8 bits, so accidents are not
the problem. For speed, search for equal or almost equal blocks first.

</details>

<details><summary>5. RS(10, 4) or three copies: how do you decide?</summary>

RS(10, 4) needs 1.4 instead of 3 bytes per byte and survives 4 losses instead of 2. But a repair reads 10 shards for each lost one, a read from a dead
disk needs 10 disks, and a small object becomes 14 tiny pieces. So new, small and popular data get copies. When large data is rarely read any more, a
background job turns the copies into shards.

</details>

<details><summary>6. What do local reconstruction codes buy, and what do they give up?</summary>

A lost shard is rebuilt from its small group, in Azure's code from 6 shards and not from 12, with the same 1.33 bytes per byte. They give up "any k of
n": a group carries one shard of repeated information, so some sets of $k$ shards are not enough. Azure's code survives any 3 losses and 86% of the
losses of 4.

</details>

<details><summary>7. What is the least that a repair must read?</summary>

Whole shards: $k$, because $k - 1$ shards of a code with "any k of n" say nothing about another shard. If every one of $d$ helpers may send only a
part, the limit is $d / (d - k + 1)$ shards. For $k = 10$ and 13 helpers that is 3.25 instead of 10. The price is that all helpers take part and read
many small pieces.

</details>

<details><summary>8. A colleague puts the identity on top of the rows 1, x, x² and so on, and calls it Reed-Solomon. What is wrong?</summary>

The data are then coefficients of the curve, and the extra shards are heights. The theorem "k points fix the curve" is only about heights, so a mix of
both can fail. For 10 + 4 with bytes, 15 of the 1,001 losses of four shards can't be repaired. Use the data as heights, or the table $1 / (x + y)$,
and test every loss in a program.

</details>

<details><summary>9. A key is shared so that any 3 of 5 people can open the safe. Why do two people know nothing, and not two thirds?</summary>

The key is the height of a random parabola at $x = 0$. Two points and any key you like fix exactly one parabola. So every key is still possible, and
none has become more likely than before. This needs a finite field. With ordinary whole numbers, the person at $x = 2$ would know if the key is even:
everything else in her number is a multiple of 2.

</details>

## Resources

- [3Blue1Brown: But what are Hamming codes?](https://www.youtube.com/watch?v=X8jsijhllIA): how a few parity bits find the wrong bit, with good
  pictures.
- [vcubingx: What are Reed-Solomon Codes?](https://www.youtube.com/watch?v=1pQJkt7-R4Q): polynomials through points as a video.
- [H. Peter Anvin: The mathematics of RAID-6](https://www.kernel.org/pub/linux/kernel/people/hpa/raid6.pdf): nine pages about the code in the Linux
  kernel, with the same field and the same generator 2.
- [Reed-Solomon codes for coders](https://en.wikiversity.org/wiki/Reed%E2%80%93Solomon_codes_for_coders): a decoder for *errors*, built step by step
  with QR codes as the example. This page only covers erasures in detail.
- [Dimakis and others: A survey on network codes for distributed storage](https://arxiv.org/abs/1004.4438): the source of the example with three
  numbers.
- Next in this repo: [Reliability](../reliability/README.md) turns "survives any 4 losses" into a number of nines.
