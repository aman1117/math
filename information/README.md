# Information

How surprising is a message? How small can a file become? How wrong is a language model? One unit answers all three questions: the **bit**, the answer
to one fair yes/no question. It measures passwords, compressed files, the weight of a rare word in a search engine, and the loss of almost every model
in the `ml` repo.

**After this module** you can turn a probability into bits, say how small data can get and why not smaller, read every number of a training log (loss,
nats, perplexity, bits per byte), and explain what a KL divergence costs.

**Before you start:** you need logarithms ([Logarithms](../exponents_logs/README.md#logarithms),
[Rules of logarithms](../exponents_logs/README.md#rules-of-logarithms)) and averages with probabilities
([Expected value](../expectation/README.md#expected-value)). Quick test: if $\log_2 8 = 3$ and $\ln 6 = \ln 2 + \ln 3$ make sense to you, you are
ready.

**Two units on this page.** With $\log_2$ the result is in **bits**, with the natural logarithm $\ln$ it is in **nats**. 1 bit is 0.693 nats. The
lessons on games and files use bits. Losses are in nats, as in the `ml` repo, where `log` always means $\ln$.

## In this module

| Lesson | The question it answers |
|---|---|
| [Surprise in bits](#surprise-in-bits) | How many yes/no questions is a piece of news worth? |
| [Entropy](#entropy) | How surprising is a source on average? |
| [Codes and compression](#codes-and-compression) | How small can data get, and why not smaller? |
| [Cross-entropy and perplexity](#cross-entropy-and-perplexity) | What do the numbers of a training log mean? |
| [Kullback-Leibler divergence](#kullback-leibler-divergence) | What does it cost to believe the wrong thing? |
| [Shared information and rare words](#shared-information-and-rare-words) | How much does one thing tell you about another? |

| File | What it shows |
|---|---|
| `guess_visual.cpp` | **Step by step in your terminal:** a guessing game turns into entropy, a code, and the loss of a language model. Press Enter for each step. |
| `huffman.cpp` | The best code for a text of your choice, next to the entropy, which no code can beat. |
| `next_letter.cpp` | A tiny language model: its loss and perplexity on known and on new text. Make it too sure of itself and see what happens. |
| `bits.hpp`, `letter_model.hpp` | The formulas of this page and the tiny model as C++ functions. |
| `story.txt` | The text that the programs use: two sisters play the guessing game. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module information`). |
| `information_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** read a lesson, cover the text, and do its *Your turn*. Run `./run information/guess_visual` after the lesson on KL divergence: it
repeats the first five lessons as one game. Do the [mixed practice](#mixed-practice) on another day.

---

## Surprise in bits

**The question.** A private link ends in 12 random letters and digits. "That is 71 bits", says the design, "so nobody can guess it." What does it mean
that a link *has* 71 bits? A game gives the answer. I think of a number from 1 to 1,000, and you may only ask questions that I answer with yes or no.
How many questions do you need until you are sure? Guess first: about 10, about 100 or about 500?

**Small example.** Start with the numbers 1 to 8. Mine is 6. A good question cuts the list in the middle:

1. "Is it larger than 4?" Yes. 5, 6, 7 and 8 are left.
2. "Is it larger than 6?" No. 5 and 6 are left.
3. "Is it larger than 5?" Yes. It is 6.

Every answer removes half of the list: 8, 4, 2, 1. So 3 questions are enough, whatever the number is. The answer to such a fifty-fifty question is one
**bit** of information. Ten questions are enough for $2^{10} = 1024$ numbers. So 1,000 numbers need 10 questions, not 100.

Now turn the game around. Before the first question, the chance of "it is 6" was $1/8$. To get from 1 to $1/8$ you must halve three times:
$1 \to 1/2 \to 1/4 \to 1/8$. The smaller the chance of something was, the more halvings, and the bigger your **surprise** when it happens:

| What you learn | Its probability | Surprise |
|---|---|---|
| the sun came up | 1 | 0 bits |
| a coin shows heads | 1/2 | 1 bit |
| my number is 6, one of 8 | 1/8 | 3 bits |
| this request failed (1% of them do) | 0.01 | 6.6 bits |
| you and I drew the same one of 1,024 ids | 1/1,024 | 10 bits |

**In symbols.** When something happens that had the probability $p$, its surprise is

```math
\log_2 \frac{1}{p} = -\log_2 p \quad \text{bits}
```

"The base-two logarithm of one over p": how many times must I halve 1 to get $p$? For my number $p = 1/8$, and $\log_2 8 = 3$. Books also call it
*surprisal*, *self-information* or *information content*. It does not have to be a whole number: $p = 0.9$ gives 0.15 bits.

**Naming one of $n$ equally likely things** takes $\log_2 n$ bits, because $p = 1/n$. That is the answer about the link. There are 26 small letters,
26 capital letters and 10 digits, so $62^{12}$ different links. A random one has $12 \cdot \log_2 62 = 12 \cdot 5.954 = 71.45$ bits, because every
random character adds 5.954 bits. With good yes/no questions you could find it in 72 steps.

**Bits and nats.** The `ml` repo uses the natural logarithm: $-\ln p$. The unit is then the **nat** ("natural unit"). It is the same quantity on
another ruler, like inches and centimetres:

```math
1 \text{ bit} = \ln 2 \text{ nats} = 0.693 \text{ nats} \qquad\qquad 1 \text{ nat} = \frac{1}{\ln 2} \text{ bits} = 1.44 \text{ bits}
```

So divide nats by 0.693 to get bits. And back to the probability: $p = 2^{-\text{bits}} = e^{-\text{nats}}$. If a training log shows 1 nat for a
character, the model had given it the probability $e^{-1} = 0.37$. Half a nat means $e^{-0.5} = 0.61$. Nats are popular in machine learning because
the slope of $\ln x$ is simply $1/x$ ([Slopes of sigmoid, tanh, exp and log](../derivatives/README.md#slopes-of-sigmoid-tanh-exp-and-log)). In C++,
`std::log` gives nats and `std::log2` gives bits.

![A list of 8 numbers that is halved three times, and the curve of surprise against probability](images/halving.svg)

**What to look at:** on the left, every answer halves the list. On the right, one curve with two rulers: bits on the left side, nats on the right
side. It is 0 for things that are certain and grows without a limit when $p$ goes to 0.

**Why it is true** that surprise must be a logarithm. We want two things from a measure $s(p)$:

1. The less likely, the more surprising.
2. Independent pieces of news add up. A coin (1 question) and a number from 1 to 8 (3 questions) take 4 questions together.

The probabilities of [independent](../probability/README.md#independence-and-when-it-fails) events multiply: $1/2 \cdot 1/8 = 1/16$. So $s$ must turn
products into sums. A logarithm does that: $\log_2 2 + \log_2 8 = \log_2 16 = 4$.

Could another function do it too? No. Choose the unit so that $s(1/2) = 1$. Then wish 2 gives $s(1/4) = 2$, $s(1/8) = 3$ and so on. What about the
values between them, for example $s(0.3)$? Take ten independent events with this probability:

- By wish 2, all ten together have the surprise $10 \cdot s(0.3)$.
- Their probability is $0.3^{10} = 0.0000059$. That lies between $2^{-18} = 0.0000038$ and $2^{-17} = 0.0000076$.
- So by wish 1, $10 \cdot s(0.3)$ lies between 17 and 18, and $s(0.3)$ lies between 1.7 and 1.8.

A hundred events give the next digit, 1.73, and so on. The two wishes leave no choice: $s(0.3)$ must be $\log_2 (1/0.3) = 1.737$. The same works for
every other probability.

**Why nobody can do it with fewer questions.** With $k$ answers there are only $2^k$ different lists of yes and no. If there are more than $2^k$
things, two of them get the same list, and you can't tell them apart ([The pigeonhole principle](../counting/README.md#the-pigeonhole-principle)). So
$2^k$ must be at least $n$, and $k$ at least $\log_2 n$, however clever the questions are.

**Careful.** *"`password1` has 9 letters and digits, so it has 9 times 5.17 = 47 bits."* Only if a random generator made it. Bits count how many
possibilities were equally likely, not how the result looks. Somebody who takes one of the million most popular passwords has
$\log_2 1{,}000{,}000 = 20$ bits, whatever the length.

**Why 71 bits are safe.** 72 questions may seem few. But a server answers only one kind of question: "Is it exactly this link?" A "no" removes one
link from the list, not half of it. On average an attacker must try half of all links (one bit less): $62^{12} / 2 = 1.6 \cdot 10^{21}$ tries. At a
billion tries per second they take 51,000 years, and every further character makes it 62 times as long.

**Your turn.** (a) A model gives the character that really comes the probability $1/64$. How big is its surprise in bits, and in nats? (b) For another
character the log shows 2.3 nats. Which probability did the model give it?

<details><summary>Answer</summary>

(a) $64 = 2^6$, so 6 bits. In nats: $6 \cdot 0.693 = 4.16$. (b) $e^{-2.3} = 0.10$, so 10%.

</details>

**Where it is used.**
[url shortener: a private link needs 71 bits](https://github.com/aman1117/system-design/blob/main/interviews/01-url-shortener.md#9-security-privacy-and-abuse) ·
[security: the strength of a password in bits](https://github.com/aman1117/system-design/blob/main/security/README.md#2-password-storage-salts-work-factors-and-the-attackers-arithmetic) ·
[partitioning: ids made of 122 random bits](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#12-unique-ids-without-a-central-counter) ·
[finetuning: how surprised is the model by one token](https://github.com/aman1117/ml/blob/main/finetuning/README.md#loss-masking) ·
[rnn: what is a nat](https://github.com/aman1117/ml/blob/main/rnn/README.md#9-interview-check)

---

## Entropy

**The question.** The `state` column of a table holds one of four letters. Half of the rows have A, a quarter B, an eighth C and an eighth D. You
guess the letter of a random row with yes/no questions. For four letters, two questions are always enough. Can you do better on average? By how much?

**Small example.** Don't cut the *list* in the middle, cut the *probability* in the middle. "Is it A?" is a fifty-fifty question. If the answer is no,
"Is it B?" is fifty-fifty again, and so is "Is it C?" after that.

| Letter | Probability | Questions | Surprise |
|---|---|---|---|
| A | 1/2 | 1 | 1 bit |
| B | 1/4 | 2 | 2 bits |
| C | 1/8 | 3 | 3 bits |
| D | 1/8 | 3 | 3 bits |

Eight typical rows are 4 times A, twice B, one C and one D. They need $4 \cdot 1 + 2 \cdot 2 + 3 + 3 = 14$ questions. That is **1.75** per row instead
of 2. Every letter needs exactly as many questions as it has bits of surprise. So 1.75 bits is the *average surprise* of a row.

**In symbols.** The average surprise is called **entropy** and written $H$:

```math
H = \sum_i p_i \log_2 \frac{1}{p_i} = -\sum_i p_i \log_2 p_i \quad \text{bits}
```

"Each surprise times its probability, all added up." It is an [expected value](../expectation/README.md#expected-value). For the four letters:
$\frac{1}{2} \cdot 1 + \frac{1}{4} \cdot 2 + \frac{1}{8} \cdot 3 + \frac{1}{8} \cdot 3 = 1.75$ bits, or $1.75 \cdot 0.693 = 1.21$ nats. An outcome
with $p = 0$ adds nothing, because it never comes. The full name is *Shannon entropy*, after Claude Shannon, who published it in 1948. The four
letters are his own example.

Two extremes:

- **One outcome is certain:** $H = 0$. There is nothing to ask.
- **All $n$ outcomes are equally likely:** $H = \log_2 n$. That is the largest possible value.

![Four boxes with the width p and the height of the surprise, and the entropy of a yes/no answer](images/entropy.svg)

**What to look at:** on the left, the width of a box is a probability and its height a surprise. The entropy is the average height. On the right, a
fair coin tells you most, 1 bit. An answer that you know almost for sure tells you almost nothing.

| Source | Entropy of one symbol |
|---|---|
| a health check that says "ok" in 99 of 100 cases | 0.08 bits |
| a fair coin | 1 bit |
| a character of the story in the `ml` repo, if you only know how often each of its 44 characters occurs | 4.30 bits = 2.98 nats |
| one of 44 characters, all equally likely: the belief of a model that has learned nothing | $\log_2 44 = 5.46$ bits = 3.78 nats |
| a byte of random, encrypted or well compressed data: 256 values, all (almost) equally likely | 8 bits |

You can also go back from an entropy to a number of choices: $2^{1.75} = 3.4$. Guessing our letter is as hard as guessing one of 3.4 equally likely
letters. For a row of attention weights, the same calculation says how many places the row really looks at.

**Why it is true** that equal chances give the largest entropy. Look at the numbers $1/p$ in the example: 2, 4, 8 and 8. Their average, weighted with
the probabilities, is

$$\frac{1}{2} \cdot 2 + \frac{1}{4} \cdot 4 + \frac{1}{8} \cdot 8 + \frac{1}{8} \cdot 8 = 1 + 1 + 1 + 1 = 4$$

This is always the number of outcomes $n$, because each product $p_i \cdot \frac{1}{p_i}$ is 1. A logarithm bends downward, so the average of the
logarithms is at most the logarithm of the average ([Jensen's inequality](../expectation/README.md#jensens-inequality)):

```math
H = \text{average of } \log_2 \frac{1}{p} \ \le\ \log_2 \left( \text{average of } \frac{1}{p} \right) = \log_2 n
```

In the example, $1.75 \le \log_2 4 = 2$. The two sides are equal only if all the $1/p$ are equal, that is for equal chances. (Leave out an outcome
with $p = 0$: it has no $1/p$. The average is then smaller than $n$, so the result still holds.)

**Why you may say "bits per symbol".** Draw two rows independently. The surprise of the pair is the sum of the two surprises (last lesson), and
[expected values add up](../expectation/README.md#linearity-of-expectation). So the pair has the entropy $2H$, and 1,000 independent rows have
$1000 \cdot 1.75 = 1750$ bits.

**Careful.** Two traps:

- *"Four different letters, so 2 bits."* With 97% A and 1% each of B, C and D there are still four letters, but the entropy is 0.24 bits.
- *"Entropy is a property of the file."* It belongs to the probabilities that you put in. If you count single letters, `ABCDABCDABCD…` has 2 bits per
  letter. If you also look at the letter before, you can predict every letter, and 0 bits are left. More context, less surprise: that is how a
  language model gets better. Shannon estimated [in 1951](https://www.princeton.edu/~wbialek/rome/refs/shannon_51.pdf) that English has only about 1
  bit per letter if you know the 100 letters before it.

**Your turn.** A health check says "ok" in 3 of 4 cases. What is the entropy of one answer? How many bits do 1,000 independent answers contain?

<details><summary>Answer</summary>

$\frac{3}{4} \log_2 \frac{4}{3} + \frac{1}{4} \log_2 4 = 0.75 \cdot 0.415 + 0.25 \cdot 2 = 0.311 + 0.5 = 0.811$ bits. 1,000 answers: 811 bits, not
1,000.

</details>

**Where it is used.**
[distributed: the best loss if you only know how often each character occurs](https://github.com/aman1117/ml/blob/main/distributed/README.md#training-under-7-recipes) ·
[llama: the very first loss must be ln 44](https://github.com/aman1117/ml/blob/main/llama/README.md#13-practical-tips-and-debugging) ·
[search_geo: the fewest bits per entry of a postings list](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#3-postings-and-compression-delta--varint-bit-packing) ·
[file sync: encrypted files have almost 8 bits per byte](https://github.com/aman1117/system-design/blob/main/interviews/11-file-sync.md#8-reliability-and-failure-modes) ·
[attention: how spread out is a row of weights](https://github.com/aman1117/ml/blob/main/attention/README.md#15-exercises)

---

## Codes and compression

**The question.** A monitoring system stores the time of every measurement as a 64-bit number. The `observability` module gets this down to 1.89 bits
on average, and every time comes back exactly. How can 64 bits fit into 2? And where is the limit?

**Small example.** Play the game of the last lesson again, but write the answers down: `0` for yes, `1` for no.

| Letter | Share | Answers | Code word | Length |
|---|---|---|---|---|
| A | 1/2 | yes | `0` | 1 |
| B | 1/4 | no, yes | `10` | 2 |
| C | 1/8 | no, no, yes | `110` | 3 |
| D | 1/8 | no, no, no | `111` | 3 |

Eight rows, ABACADAB, become `0 10 0 110 0 111 0 10`. Without the spaces that is `01001100111010`: 14 bits. Two bits per row would need 16, and one
byte per row 64. The **compression ratio** is the size before divided by the size after: $64 / 14 = 4.6$.

You don't need the spaces to read it back. Start on the left: `0` is a complete word, so A. Next comes `1`, which is not a word, then `10`: B. This
works because no word is the beginning of another word. Such a code is called a **prefix code**. UTF-8 is one too: `0`, `110`, `1110` or `11110` at
the start of a byte says how many bytes the character has.

![The tree of questions with a code word at every end, and the budget that the code words use up](images/code_budget.svg)

**What to look at:** on the left, follow the answers from the top to a letter and you read its code word. On the right, the word `0` blocks half of
all longer words, because they would start with it. Short words are expensive.

**In symbols.** Symbol $i$ has the share $p_i$ and a word of the length $\ell_i$ ("ell i"). The average length $\bar{\ell}$ ("ell bar") of any prefix
code obeys

```math
\bar{\ell} = \sum_i p_i \, \ell_i \ \ge\ H
```

"The average length is never smaller than the entropy." For the four letters it is
$\frac{1}{2} \cdot 1 + \frac{1}{4} \cdot 2 + \frac{1}{8} \cdot 3 + \frac{1}{8} \cdot 3 = 1.75$ bits, exactly the entropy, so this code is perfect. The
ideal length of a word is the surprise of its symbol: short names for common things.

**Why it is true.**

*Step 1: there is a budget.* Look at all strings of 3 bits (in general: as many bits as the longest word). There are 8. `0` is the start of 4 of them,
`10` of 2, `110` of 1 and `111` of 1. No string can start with two different words, because then one word would be the beginning of the other. So the
parts don't overlap, and $4 + 2 + 1 + 1$ cannot be more than 8. A word of length $\ell$ takes the share $2^{-\ell}$ of all strings, so for every
prefix code

$$\sum_i 2^{-\ell_i} \le 1$$

(*Kraft's inequality*.) Here $\frac{1}{2} + \frac{1}{4} + \frac{1}{8} + \frac{1}{8} = 1$: everything is spent. If you shorten one word, others must
get longer.

*Step 2: nobody can spend it better than the entropy says.* Write $q_i = 2^{-\ell_i}$ for the share of word $i$. Then $\ell_i = \log_2 (1/q_i)$, and

```math
\begin{aligned}
H - \bar{\ell} &= \sum_i p_i \log_2 \frac{1}{p_i} - \sum_i p_i \log_2 \frac{1}{q_i} \\
&= \sum_i p_i \log_2 \frac{q_i}{p_i} && \text{a difference of logarithms is the logarithm of a ratio} \\
&\le \log_2 \sum_i p_i \cdot \frac{q_i}{p_i} && \text{Jensen, as in the last lesson: average of logs} \le \text{log of the average} \\
&= \log_2 \sum_i q_i \ \le\ \log_2 1 = 0 && p_i \text{ cancels, and by step 1 the } q_i \text{ add up to at most 1}
\end{aligned}
```

So $H$ is at most $\bar{\ell}$.

**How close can you get?** Lengths are whole numbers, so round every surprise up. Then each word takes at most the share $p_i$ of the budget, and the
$p_i$ add up to 1, so it fits. (To find the words, go from the shortest to the longest and give each one the next free place in the picture of the
budget.) Rounding costs less than 1 bit, so the best code has $H \le \bar{\ell} < H + 1$.

**Huffman's method** finds the best code: glue the two rarest symbols together, treat them as one symbol, and repeat until one is left. In the
example: C and D make $1/4$, with B $1/2$, with A 1. Why the two rarest? In a best code, the longest word has a twin that differs only in its last bit
(otherwise you could drop that bit). If the two twins don't belong to the two rarest symbols, swap them, and the average cannot get longer. So the two
rarest can share their word up to the last bit. Glued together they are one symbol, and the same question is left with one symbol less. For the 42
different characters of `story.txt`, Huffman needs 4.38 bits per character. The entropy is 4.34, and equal lengths need 6. Try your own text:
`./run information/huffman --text "..."`.

"Less than 1 bit extra" is still a lot when $H$ is small. Say a value is 0 in 90% of the cases, $+1$ in 5% and $-1$ in 5%. The entropy is 0.57 bits,
but every word has at least 1 bit. The solution: give one name to a whole **group** of values. A group of $k$ independent values has the entropy $kH$,
so its word costs less than $kH + 1$ bits, and that is less than $H + 1/k$ per value. This is what a fraction of a bit means: you pay it only on
average, over many values.

![Surprise and code length for the characters of a story, and the cost per value when groups get one name](images/short_names.svg)

**What to look at:** on the left, common characters (the space, e, t) have short words and rare ones (k, G) long words, always close to their
surprise. On the right, one word per value costs 1.10 bits, groups of three 0.63. The red line is the limit.

**Tricks of real systems.** They all have the same plan: first turn the data into numbers that are small or often equal, then give those short names.

| Trick | Small example | Cost |
|---|---|---|
| **Delta encoding:** store the differences | 1000, 1010, 1020, 1030 → 1000, +10, +10, +10 | small numbers instead of large ones |
| **Varint**, a variable-length integer: 7 bits in every byte, the 8th says "more follows" | 300 has 9 bits → 2 bytes instead of 4 | bits / 7, rounded up, in bytes |
| **Bit packing:** the same small width for a whole block | one of 20 countries → 5 bits instead of 16 bytes | $\log_2 n$ bits, rounded up |
| **Run-length encoding:** value and count | AAAAAABBB → 6 times A, 3 times B | one entry per *run*, so sort first: then there are few runs |
| **Bitmap:** one bit per position | messages 1, 3 and 4 of 8 are done → `10110000` | positions / 8 bytes, always |

Delta encoding and varints go together: in a sorted list of document ids the gaps are small, so most of them fit into one byte. Run lengths beat the
bitmap when there are few runs: for 1,000 positions the bitmap needs 125 bytes, and 2 bytes per run are less for up to 62 runs.

Now the timestamps. The gap between two measurements is almost always the same, so the *change* of the gap is almost always 0. In the module, 640 of
718 changes are 0 and cost 1 bit, the other 78 cost 9 bits: $(640 \cdot 1 + 78 \cdot 9) / 718 = 1.87$ bits. (The first gap is stored in full. With it,
the average is 1.89.)

**Why no program can shrink every file.** There are $2^n$ files of $n$ bits. Shorter files: $1 + 2 + 4 + \dots + 2^{n-1} = 2^n - 1$. That is one too
few. So two files would get the same short version, and you could not get both back. Such a limit, found by counting the cases that must stay
different and taking $\log_2$, is called an **information-theoretic lower bound**. Another one: a filter that wrongly says "maybe" to a share $p$ of
all strangers needs at least $\log_2 (1/p)$ bits per item ([Bloom filters](../sketches/README.md#bloom-filters)).

All of this is about **lossless** compression: every bit comes back. If you may forget something, the limit does not hold. Quantised weights drop
digits, and a sketch counts a billion visitors in 12 KiB with an error of about 1%
([Counting distinct things](../sketches/README.md#counting-distinct-things-hyperloglog)).

**Careful.** *"I zip the zip file again, then it gets even smaller."* After good compression the bits look like coin flips. Look at `01001100111010`:
14 bits, 7 of them ones. A coin has 1 bit of entropy per bit, so nothing is left to remove. Random and encrypted data are like that from the start.

**Your turn.** For the values 0 (90%), $+1$ (5%) and $-1$ (5%): (a) Write down a prefix code with one word per value, and its average length. (b) The
limit is 0.57 bits. How do run lengths help?

<details><summary>Answer</summary>

(a) `0`, `10`, `11`. Average: $0.9 \cdot 1 + 0.1 \cdot 2 = 1.1$ bits. (b) Ten zeros in a row cost 10 bits with this code. "Ten zeros" as one number
costs far less. A run is a group with one name.

</details>

**Where it is used.**
[observability: Gorilla, 1 bit for the usual case](https://github.com/aman1117/system-design/blob/main/observability/README.md#7-storing-time-series-gorilla-compression) ·
[search_geo: gaps, varints and bit packing](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#3-postings-and-compression-delta--varint-bit-packing) ·
[storage_engines: why column stores sort first](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#11-column-stores-oltp-vs-olap) ·
[messaging: bitmap or run lengths for finished messages](https://github.com/aman1117/system-design/blob/main/messaging/README.md#13-retries-poison-messages-dlqs-and-parallelism-on-a-log) ·
[probabilistic: how far filters are above the lower bound](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#5-cuckoo-filters-and-the-rest-of-the-filter-family)

---

## Cross-entropy and perplexity

**The question.** The mini-GPT of the `transformer` module prints `loss/char 3.815` before it has learned anything, and at the end
`0.236 per char = perplexity 1.27`. What do these numbers count? And would a loss of 1.0 be good or bad?

**Small example.** A language model plays the guessing game with the next character. Before each one it gives a probability to *every* possible
character. Then the real one is shown, and we write down the model's surprise about it. Say the text is `cat.`:

| Character that came | Probability the model gave it | Surprise in nats, $-\ln p$ | In bits |
|---|---|---|---|
| `c` | 1/8 | 2.079 | 3 |
| `a` | 1/2 | 0.693 | 1 |
| `t` | 1/4 | 1.386 | 2 |
| `.` | 1/4 | 1.386 | 2 |
| **average** | | **1.386** | **2** |

The average surprise is the **loss**: 1.386 nats per character. That is as much as if every character had been a fair choice among 4, because
$\ln 4 = 1.386$. This number of choices is the **perplexity**: 4.

**In symbols.** For one prediction, let $y$ be the right answer and $p_y$ the probability that the model gave it:

```math
L = -\ln p_y
```

A network gives scores, and [softmax](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp) turns them into the probabilities. For the
scores 2, 1, 0 the first class gets 0.665. If it is the right one, the loss is $-\ln 0.665 = 0.41$ nats. For a text of $T$ tokens, take the average:

```math
L = -\frac{1}{T} \sum_{t=1}^{T} \ln p(x_t \mid x_{\lt t}) \qquad\qquad \text{perplexity} = e^{L}
```

"Minus the average logarithm of the probability that the model gave to each real token $x_t$, when it had seen all tokens before it." Positions that
don't count, such as padding or the user's own question, are left out of the sum and of $T$.

This loss is called **cross-entropy** (with the softmax in front of it also *softmax loss*), because it is a special case of a formula with two
distributions. Reality $p$ decides how *often* each surprise comes. Your belief $q$ decides how *big* it is:

```math
H(p, q) = -\sum_i p_i \ln q_i
```

In training data every position has one right answer. So $p$ is 1 for this answer and 0 for all others, and only one term of the sum is left:
$-\ln q_y$. *Watch the letters:* in the `ml` repo, $p_y$ is the model's probability. In the formula with two distributions, the model is $q$. For
yes/no predictions such as clicks or fraud, let $y$ be 1 for "yes" and 0 for "no", and $\hat{p}$ ("p hat") the predicted chance of "yes". Then the
same formula is $-y \ln \hat{p} - (1 - y) \ln (1 - \hat{p})$, called **log loss** or **logistic loss**. One of the two terms is always 0.

**Why it is true** that this is the right thing to make small.

1. **A small loss means that the model finds the real text likely.** The probability of the whole text is a product, one factor per character
   ([chain rule](../probability/README.md#conditional-probability)):
   $\frac{1}{8} \cdot \frac{1}{2} \cdot \frac{1}{4} \cdot \frac{1}{4} = \frac{1}{256}$. The logarithm turns it into the sum of the table:
   $\ln 256 = 5.545 = 4 \cdot 1.386$. So "smallest loss" and "highest probability for the data" are the same goal
   ([Maximum likelihood](../statistics/README.md#maximum-likelihood)).
2. **The model can't win by lying.** Its probabilities add up to 1, so more for one character is less for the others. Say `e` comes in 70% of the
   cases and `a` in 30%. The average loss is $-0.7 \ln q - 0.3 \ln (1 - q)$ if the model gives `e` the probability $q$:

   | The model says $q =$ | 0.5 | 0.7 | 0.99 |
   |---|---|---|---|
   | average loss (nats) | 0.693 | **0.611** | 1.389 |

   The honest answer wins. In general, the slope of $-p \ln q - (1 - p) \ln (1 - q)$ is $-\frac{p}{q} + \frac{1 - p}{1 - q}$. It is negative for
   $q < p$, 0 at $q = p$ and positive after that. So the lowest point is at the truth. (For more than two answers, see the next lesson.)
3. **$e^L$ is a number of choices.** A model that spreads its belief evenly over $k$ tokens gives each one $1/k$. Its loss is $\ln k$, and
   $e^{\ln k} = k$. For uneven beliefs, $e^L$ is the $k$ that would cost just as much. It does not depend on the unit:
   $e^{\text{nats}} = 2^{\text{bits}}$, here $e^{1.386} = 2^2 = 4$.

![Surprise for each character of a new sentence, and four losses on a scale of nats and choices](images/reading_a_loss.svg)

**What to look at:** on the left, the start of a word is expensive and its end is cheap. After `s` the small model did not expect `l`. On the right,
the same height read in nats (left side) and as a number of choices (right side).

**Reading a training log.** The numbers are from the `ml` repo, whose story has 44 different characters:

| Loss (nats per character) | Typical probability of the right one, $e^{-L}$ | Perplexity $e^L$ | What it means |
|---|---|---|---|
| more than 3.78 | below 2.3% | above 44 | worse than knowing nothing: sure *and* wrong |
| $\ln 44 = 3.78$ | 2.3% | 44 | knows nothing. The first loss should be close to this |
| 2.98 | 5% | 20 | knows only how often each character occurs |
| 1.02 | 36% | 2.8 | a small RNN on the text that it was trained on |
| 0.925 | 40% | 2.5 | the mini-GPT on text that it has never seen |
| 0.24 | 79% | 1.3 | the mini-GPT on the text that it has memorised |

So 1.0 is good on new text and weak on text that the model has already read. A loss says little without two facts: how many choices were there, and
was the text new?

**Try it.** `./run information/next_letter` trains a model that only counts which letter follows which. The further it looks back, the lower its loss
on known text: from 2.99 down to 0.18 nats. On new text the loss is lowest with 2 letters (1.90) and then rises. With `--doubt 0.01` the model is
always sure of itself. Then its loss on new text climbs to 4.89, worse than knowing nothing (3.74).

**Bits per byte: comparing models with different tokens.** Two models of the `tokenizer` module read the same new text, one in characters, one in
pieces of about 3 characters (BPE):

| Tokens | Loss per token | Bytes per token | Bits per byte |
|---|---|---|---|
| characters | 2.332 nats | 1.002 | $2.332 / 0.693 / 1.002 = 3.36$ |
| BPE, 4,096 pieces | 5.984 nats | 3.124 | $5.984 / 0.693 / 3.124 = 2.76$ |

Per token, the second model looks much worse. But it has to guess only a third as often. For the whole text it is less surprised:

```math
\text{bits per byte} = \frac{\text{loss in nats per token} \, / \, \ln 2}{\text{bytes per token}}
```

This is also a file size. The best code for a belief $q$ has words of the length $\log_2 (1/q)$, so a model with 2.76 bits per byte could compress
this text to $2.76 / 8 = 0.35$ of its size. A language model *is* a compressor.

**Careful.** *"The loss went up, so the model makes more mistakes."* Not always. Take four yes/no predictions. Model A gives the right answers 0.6,
0.6, 0.4 and 0.4: two are right, the loss is 0.71. Model B gives them 0.99, 0.99, 0.99 and 0.001: three are right, but the loss is 1.73. The one
confident mistake costs 6.9 nats. That is why the validation loss can rise while the accuracy still improves.

**Your turn.** The model gave the three characters that really came the probabilities 0.5, 0.8 and 0.1. Compute the loss per character in nats and in
bits, and the perplexity.

<details><summary>Answer</summary>

$-\ln 0.5 = 0.693$, $-\ln 0.8 = 0.223$, $-\ln 0.1 = 2.303$. The sum is 3.219, the loss $3.219 / 3 = 1.073$ nats. In bits: $1.073 / 0.693 = 1.55$.
Perplexity: $e^{1.073} = 2.92$.

</details>

**Where it is used.**
[mlp: softmax and cross-entropy for a classifier](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) ·
[transformer: loss and perplexity of a mini-GPT](https://github.com/aman1117/ml/blob/main/transformer/README.md#9-results-and-an-honest-look-at-them) ·
[tokenizer: bits per byte](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#8-bits-per-byte-comparing-models-across-tokenizers) ·
[rag: picking the right passage out of 128](https://github.com/aman1117/ml/blob/main/rag/README.md#infonce-with-in-batch-negatives) ·
[mlp: the validation loss rises, although the accuracy still improves](https://github.com/aman1117/ml/blob/main/mlp/README.md#9-overfitting-and-underfitting)

---

## Kullback-Leibler divergence

**The question.** You squeeze the weights of a language model from 32 bits to 4 bits. It still writes text, but all its probabilities have moved a
little. The `serving` module gives the damage as one number, a **KL divergence** of about 0.1 nats per character. What does this number count? Is 0.1
a lot?

**Small example.** Back to the four letters: A in $1/2$ of the rows, B in $1/4$, C and D in $1/8$ each. But this time you *believe* the opposite: D is
common and A is rare. So you ask "Is it D?" first, then "Is it C?", then "Is it B?"

| Letter | True share $p$ | Your belief $q$ | Questions, if you knew the truth | Questions with your belief |
|---|---|---|---|---|
| A | 1/2 | 1/8 | 1 | 3 |
| B | 1/4 | 1/8 | 2 | 3 |
| C | 1/8 | 1/4 | 3 | 2 |
| D | 1/8 | 1/2 | 3 | 1 |
| **average, weighted with $p$** | | | **1.75** | **2.625** |

The wrong belief costs $2.625 - 1.75 = 0.875$ extra questions per row. This extra cost is the KL divergence. Even "I know nothing", 2 questions for
every letter, would have been cheaper.

**In symbols.**

```math
\mathrm{KL}(p \,\Vert\, q) = \sum_i p_i \ln \frac{p_i}{q_i} = \underbrace{H(p, q)}_{\text{cross-entropy}} - \underbrace{H(p)}_{\text{entropy}}
```

Say "K L of p and q". The first one is reality, the second one is your belief, and the double bar only separates them. In words: the average of
$\ln (p_i / q_i)$, where reality decides how often each term counts. With $\ln$ it is in nats, with $\log_2$ in bits. For the letters:

$$\frac{1}{2} \log_2 4 + \frac{1}{4} \log_2 2 + \frac{1}{8} \log_2 \frac{1}{2} + \frac{1}{8} \log_2 \frac{1}{4} = 1 + 0.25 - 0.125 - 0.25 = 0.875 \text{ bits} = 0.607 \text{ nats}$$

So for every model: **loss = entropy of the text + KL**. The first part is in the text, and no model can avoid it. The second part is the model's own
mistake. Training can only make the second part smaller.

And the 0.1 nats? Take the full model as the truth. Then the small model is 0.1 nats more surprised per character, and the perplexity grows by the
factor $e^{0.1} = 1.105$: about 10% more choices. In the module, such a model has another favourite character at about every tenth position. With 8
bits the KL is below 0.002, and the favourite changes at fewer than 1 in 100 positions.

![Cross-entropy as a function of the belief, and the logarithm below its tangent](images/kl.svg)

**What to look at:** on the left, the blue curve is what you pay for the belief $q$ when the truth is 0.7. The red gap is the KL divergence. It is 0
only at the truth. On the right, the reason: the curve $\ln x$ stays below the line $x - 1$.

**Why it is true** that KL is never negative, and 0 only for the right belief. The curve $\ln x$ and the line $x - 1$ touch at $x = 1$: both are 0
there, and both have the slope 1. The curve bends downward, so everywhere else it lies below the line:

$$\ln x \le x - 1 \quad \text{and equal only at } x = 1$$

Put in $x = q_i / p_i$ for every outcome, multiply by $p_i$ and add up:

```math
-\mathrm{KL}(p \,\Vert\, q) = \sum_i p_i \ln \frac{q_i}{p_i} \ \le\ \sum_i p_i \left( \frac{q_i}{p_i} - 1 \right) = \sum_i q_i - \sum_i p_i = 1 - 1 = 0
```

So KL is at least 0. It is exactly 0 only if every $x$ was 1, that is $q_i = p_i$ everywhere. With the numbers of the example, the terms in the middle
are $-0.375$, $-0.125$, $+0.125$ and $+0.375$, and they cancel. (Outcomes with $p_i = 0$ never come, so leave them out. Then the other $q_i$ may add
up to less than 1, and the result only gets smaller.) This also finishes a point of the last lesson: whatever the number of possible answers, a model
has the smallest loss when it believes the truth.

**Three ways to compare two distributions:**

| Name | Formula | If you swap $p$ and $q$ | Used for |
|---|---|---|---|
| **KL divergence** | $\sum p_i \ln (p_i / q_i)$ | another value | losses; keeping a new model close to the old one |
| **PSI**, population stability index | $\sum (p_i - q_i) \ln (p_i / q_i)$ | the same | alarms: do today's inputs look like last month's? |
| **Total variation** | $\frac{1}{2} \sum \lvert p_i - q_i \rvert$ | the same | how much probability is in the wrong place, from 0 to 1 |

For the letters the total variation is $\frac{1}{2} (\frac{3}{8} + \frac{1}{8} + \frac{1}{8} + \frac{3}{8}) = 0.5$: half of your belief sits on the
wrong letters.

**PSI is KL in both directions, added up:** $\sum p_i \ln (p_i / q_i) + \sum q_i \ln (q_i / p_i) = \sum (p_i - q_i) \ln (p_i / q_i)$, because
$\ln (q_i / p_i) = -\ln (p_i / q_i)$. Two groups that go from 50% and 50% to 60% and 40% give
$0.1 \cdot \ln 1.2 - 0.1 \cdot \ln 0.8 = 0.018 + 0.022 = 0.04$. Many teams look closer above 0.1 and act above 0.25. These limits are a habit, not
mathematics.

**PSI is noisy.** Two samples are never exactly equal, so PSI is above 0 even if nothing has changed. With $k$ groups and samples of $n$ and $m$
requests it is about $(k - 1) (\frac{1}{n} + \frac{1}{m})$ on average
([Yurdakul and Naranjo](https://files.wmich.edu/s3fs-public/attachments/u730/2022/PSIfinal.pdf)). With 10 groups, 80 requests per window and a huge
reference, that is $9 / 80 = 0.11$: a false alarm. (The formula needs about 10 requests or more in every group. With fewer, PSI is larger still.)

![Histogram of PSI values for windows of 80 and 400 requests when nothing has changed](images/psi_noise.svg)

**What to look at:** all these windows come from the *same* distribution as the reference. With 80 requests, more than half of them are above 0.1.
With 400 requests, almost none.

**Careful.** *"KL is the distance between p and q."* A distance is the same in both directions, KL is not. A fair coin that you believe to be 90 to 10
costs you 0.51 nats per toss. A 90-to-10 coin that you believe to be fair costs you 0.37. And if you believe that something is impossible ($q_i = 0$)
and it happens, KL is infinite. That is why programs keep a small minimum under every probability.

**Your turn.** It rains on half of all days, but the forecast always says 25%. How many bits per day does this wrong belief cost?

<details><summary>Answer</summary>

$\frac{1}{2} \log_2 \frac{0.5}{0.25} + \frac{1}{2} \log_2 \frac{0.5}{0.75} = \frac{1}{2} \cdot 1 + \frac{1}{2} \cdot (-0.585) = 0.21$ bits (0.14
nats). The rainy days cost 1 bit more than needed, the dry days save 0.585 bits.

</details>

**Where it is used.**
[serving: how much did quantisation change the predictions?](https://github.com/aman1117/ml/blob/main/serving/README.md#6-quantization) ·
[serving: PSI to detect drift](https://github.com/aman1117/ml/blob/main/serving/README.md#14-drift-detection) ·
[finetuning: keeping the new model close to the old one](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo) ·
[fraud detection: do today's scores have another shape?](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#65-failure-policy-shadow-rollout-and-drift) ·
[llama: total variation between two attention heads](https://github.com/aman1117/ml/blob/main/llama/README.md#5-grouped-query-attention-and-the-kv-cache)

---

## Shared information and rare words

**The question.** You search 319 pieces of text for *attention alibi*. The word *attention* is in 103 of them, *alibi* in 3. Some pieces contain only
one of the two words. How much more should *alibi* count: a little, 4 times or 34 times? (34 is how much rarer it is.)

**Small example.** I think of one of 8 documents, and you get hints:

| Hint | Documents that fit | Documents left | Worth |
|---|---|---|---|
| "it contains *the*" | 8 of 8 | 8 | 0 bits |
| "it contains *server*" | 4 of 8 | 4 | 1 bit: one halving |
| "it contains *raft*" | 1 of 8 | 1 | 3 bits: three halvings |

A word is worth its surprise: how surprising would it be to find it in a random document? Twice as rare means *one bit more*, not twice as much.

**In symbols.** Of $N$ documents, $\mathrm{df}$ contain the word (the **document frequency**). The surprise is called the **inverse document
frequency**:

```math
\mathrm{idf} = \ln \frac{N}{\mathrm{df}} \qquad\qquad \text{in BM25:} \quad \mathrm{idf} = \ln \left( 1 + \frac{N - \mathrm{df} + 0.5}{\mathrm{df} + 0.5} \right) = \ln \frac{N + 1}{\mathrm{df} + 0.5}
```

"The logarithm of one over the share of documents with this word." The version of the search engines only looks different. Write the 1 as
$\frac{\mathrm{df} + 0.5}{\mathrm{df} + 0.5}$ and add the two fractions: $\mathrm{df}$ cancels, and the last form is left. It is the same idea, with
small numbers added so that nothing is divided by 0. For the question: *alibi* is worth $\ln (320 / 3.5) = 4.52$ nats, *attention*
$\ln (320 / 103.5) = 1.13$. That is 4 times as much, not 34 times.

**BM25** is the usual score of a document for a query. It adds up the query words: how rare is the word, times how much does this document use it?

```math
\text{score} = \sum_{\text{words}} \mathrm{idf} \cdot \frac{\mathrm{tf} \cdot (k_1 + 1)}{\mathrm{tf} + k_1 \left( 1 - b + b \cdot \frac{\lvert d \rvert}{\text{avgdl}} \right)}
```

Here $\mathrm{tf}$ (term frequency) is how often the word occurs in the document, $\lvert d \rvert$ the length of the document and avgdl the average
length. Usual settings are $k_1 = 1.2$ and $b = 0.75$. For a document of average length the bracket is 1, and the fraction is
$2.2 \cdot \mathrm{tf} / (\mathrm{tf} + 1.2)$. One occurrence counts 1, two count 1.38, twenty count 2.08, and it never gets above 2.2
([Curves that saturate or blow up](../functions/README.md#curves-that-saturate-or-blow-up)). After the first *alibi*, the next one is hardly a
surprise.

![The value of a word against the number of documents that contain it, and how repetitions count](images/rare_words.svg)

**What to look at:** on the left, a word that is 34 times rarer sits only 4 times higher. On the right, repeating a word 20 times brings about twice
as much as writing it once.

**Pointwise mutual information (PMI): how much does one thing tell about another?** *new* is 1% of all words in a text, *york* 0.1%. If they had
nothing to do with each other, a word pair would be *new york* in 1% of 0.1%, that is 0.001% of the cases. In reality it is 0.05%: 50 times as often
as by chance. PMI is the logarithm of this factor:

```math
\mathrm{PMI}(a, b) = \log_2 \frac{P(a, b)}{P(a) \cdot P(b)} \qquad\qquad \log_2 \frac{0.0005}{0.01 \cdot 0.001} = \log_2 50 = 5.6 \text{ bits}
```

It is 0 for independent things and negative for things that avoid each other. **Mutual information** $I(X; Y)$ is the average PMI over all pairs. Say
it rains on 4 of 8 days, and somebody carries an umbrella on 4 of 8 days, on 3 of the rainy ones and on 1 dry one:

![Rain and umbrella as areas, if they were independent and as they really are](images/together.svg)

**What to look at:** green pairs come more often than by chance, red ones less often. The average is
$\frac{6}{8} \cdot 0.585 - \frac{2}{8} \cdot 1 = 0.19$ bits: seeing the umbrella tells you 0.19 bits about the weather.

**Why it is true.**

1. **Why the values of the words are added.** If words were independent, the share of documents with *all* query words would be the product of the
   shares, and the surprises would add up ([first lesson](#surprise-in-bits)). So the sum of the idf values is the surprise of "a random document
   contains all these words by accident". The higher the score, the harder it is to believe in an accident.
2. **PMI is saved surprise.** $P(a, b) / P(a)$ is the probability of $b$ [given](../probability/README.md#conditional-probability) $a$. So

   $$\mathrm{PMI}(a, b) = \log_2 \frac{P(b \mid a)}{P(b)} = \log_2 \frac{1}{P(b)} - \log_2 \frac{1}{P(b \mid a)}$$

   "The surprise about $b$ before, minus the surprise about $b$ after you have seen $a$." *york* alone has 9.97 bits. After *new* it comes in 5% of
   the cases, 4.32 bits. Saved: 5.6 bits. The formula treats $a$ and $b$ alike, so $b$ tells just as much about $a$.
3. **So mutual information is the drop in entropy:** the average surprise before minus the average surprise after. Without the umbrella, the weather
   has 1 bit. With it, the chances are 3 to 1, which is 0.811 bits (*Your turn* of the [entropy](#entropy) lesson). $1 - 0.811 = 0.19$ bits, as in the
   picture.
4. **It is never negative on average.** Mutual information is the KL divergence between the real pairs and the pairs you would get by chance,
   $\mathrm{KL}(P(x, y) \Vert P(x) P(y))$, and KL is never negative. It is 0 only if the two are independent. That makes it stronger than
   [correlation](../expectation/README.md#covariance-and-correlation): let $X$ be $-1$, 0 or 1 with equal chances, and $Y = X^2$. The correlation is
   0, but the mutual information is 0.92 bits.

**A lower bound that you can train** (InfoNCE). Given a question, a model must find the right one of $N$ passages. A blind guess costs $\ln N$ nats,
the model has the loss $L$. So the question has saved it $\ln N - L$ nats. A question can't tell more about the *place* of its passage than about the
passage itself, so the two share at least $\ln N - L$ nats on average. This is the idea, not a proof. You find the proof in
[Poole and others](https://arxiv.org/abs/1905.06922), section 2.3. Note the limit: with $N = 128$ passages you can never show more than
$\ln 128 = 4.85$ nats.

**Careful.** *"Words that often occur together belong together."* Say *of* is 3% and *the* 6% of all words. By chance alone, *of the* would make up
0.18% of all pairs. If it really makes up 0.5%, that is a factor of 2.8, only 1.5 bits. PMI corrects for that. But it has a weakness of its own: two
misspelled words that occur once each, side by side, get the highest PMI of all. One event proves nothing, so ask for a minimum count.

**Your turn.** Of 1,024 documents, 256 contain *timeout* and 8 contain *raft*. (a) How many bits is each word worth? (b) How many documents contain
both words, if the words are independent?

<details><summary>Answer</summary>

(a) $\log_2 (1024 / 256) = 2$ bits and $\log_2 (1024 / 8) = 7$ bits. (b) Together 9 bits: nine halvings of 1,024 leave 2 documents.

</details>

**Where it is used.**
[rag: BM25, and why rare words count more](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25) ·
[search_geo: a BM25 score step by step](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#5-ranking-from-tf-idf-to-bm25-top-k-with-a-heap-and-wand) ·
[tokenizer: WordPiece joins the pairs that meet more often than by chance](https://github.com/aman1117/ml/blob/main/tokenizer/README.md#10-other-tokenizers) ·
[evals: how much more likely did the question make this answer?](https://github.com/aman1117/ml/blob/main/evals/README.md#scoring-multiple-choice-by-log-likelihood) ·
[rag: InfoNCE and mutual information](https://github.com/aman1117/ml/blob/main/rag/README.md#infonce-with-in-batch-negatives)

---

## Common mistakes

First the whole family in one table, because the names are easy to mix up:

| Name | The question it answers | Example from this page |
|---|---|---|
| surprise, $\log_2 (1/p)$ | How surprising is this one thing? | A: 1 bit, D: 3 bits |
| entropy, $\sum p \log_2 (1/p)$ | How surprising is the source on average? | 1.75 bits |
| cross-entropy, $\sum p \log_2 (1/q)$ | And if I believe $q$ instead of the truth? | 2.625 bits with the opposite belief |
| KL divergence, the difference of the two | How much of that is my own fault? | 0.875 bits |
| perplexity, $2^{\text{bits}} = e^{\text{nats}}$ | How many equal choices would be as surprising? | 6.2 for the wrong belief, 3.4 for the right one |
| mutual information | How much surprise about one thing does another one save? | 0.19 bits for rain and umbrella |

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "There is no 0.3 of a bit." | A value that comes in 81% of the cases has 0.3 bits of surprise. | You pay fractions on average, when many values share one code word. |
| "My password has 12 characters, so it is strong." | Bits come from random choice, not from length. | Count how many passwords were equally likely. |
| "A loss of 1.4 is better than a loss of 2.3." | The first may be per character and the second per token of 3 characters, or one in nats and one in bits. | Compare bits per byte on the same text. |
| "Perplexity 20: the right token is guessed once in 20 times." | Probabilities 1 and 1/400 also give a perplexity of 20, with every second token certain. | It is the size of a fair choice with the same average surprise. |
| "A clever program could compress random data." | There are fewer short files than long ones. | Below the entropy, two files would get the same code. |
| "KL(p, q) = KL(q, p)." | 0.51 against 0.37 nats for the same two coins. | First reality, then belief. |
| "PSI is above 0.1, so the inputs have changed." | With 80 requests and 10 groups, chance alone gives 0.11. | Compare with the noise, $(k - 1)(1/n + 1/m)$. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last two steps.)* A model gave the four characters that came the probabilities 0.5, 0.25, 0.5 and 0.25. The surprises are 0.69,
1.39, 0.69 and 1.39 nats, together 4.16. So the loss is … and the perplexity is … .

<details><summary>Answer</summary>

$4.16 / 4 = 1.04$ nats per character. $e^{1.04} = 2.83$.

</details>

**2.** *(Finish the last step.)* A health check says "ok" in 99 of 100 cases. The surprise of "ok" is $\log_2 (1 / 0.99) = 0.0145$ bits, the surprise
of "failed" is $\log_2 100 = 6.64$ bits. So the entropy of one answer is … .

<details><summary>Answer</summary>

$0.99 \cdot 0.0145 + 0.01 \cdot 6.64 = 0.0144 + 0.0664 = 0.081$ bits. Most of it comes from the rare failure.

</details>

**3.** Is there a prefix code with words of the lengths 1, 2, 3, 3 and 3? With 1, 2, 3, 4 and 4?

<details><summary>Answer</summary>

Check the budget. $\frac{1}{2} + \frac{1}{4} + \frac{3}{8} = 1.125$ is more than 1: impossible.
$\frac{1}{2} + \frac{1}{4} + \frac{1}{8} + \frac{1}{16} + \frac{1}{16} = 1$: possible, for example `0`, `10`, `110`, `1110`, `1111`.

</details>

**4.** Share links should have at least 100 bits. They are made of 64 different characters. How long must they be?

<details><summary>Answer</summary>

One character has $\log_2 64 = 6$ bits. $100 / 6 = 16.7$, so 17 characters (102 bits).

</details>

**5.** An alert is on in 2% of all minutes. An outage happens in 0.1% of all minutes, and then the alert is always on. (a) What is the PMI of "alert"
and "outage"? (b) How likely is an outage when the alert is on?

<details><summary>Answer</summary>

(a) The outage raises the chance of the alert from 0.02 to 1, by the factor 50. $\log_2 50 = 5.6$ bits. (b) PMI works in both directions, so the alert
raises the chance of an outage by the same factor: $50 \cdot 0.1$ percent = 5%. Counting gives the same: of 100,000 minutes, 2,000 have an alert and
100 of these an outage ([Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts)).

</details>

**6.** Your test set has 900 characters of prose with a loss of 0.2 and 100 characters of code with a loss of 3.0. What is the perplexity of the whole
set? Why is it not the average of the two perplexities?

<details><summary>Answer</summary>

Average the losses, weighted with the number of characters: $0.9 \cdot 0.2 + 0.1 \cdot 3.0 = 0.48$ nats
([Averages of averages](../expectation/README.md#averages-of-averages-total-expectation)). Perplexity: $e^{0.48} = 1.62$. The average of the
perplexities is $0.9 \cdot 1.22 + 0.1 \cdot 20.09 = 3.11$. It is larger, because $e^x$ bends upward
([Jensen's inequality](../expectation/README.md#jensens-inequality)).

</details>

**7.** A column has one billion rows and one of 200 countries in each. (a) How large is it with the same number of bits per row? (b) 90% of the rows
are one country, and the rest is spread evenly over the other 199. What is the smallest possible size, if the order of the rows is random?

<details><summary>Answer</summary>

(a) $\log_2 200 = 7.6$, so 8 bits: 1 GB. (b) The surprise of the common country is $\log_2 (1 / 0.9) = 0.152$ bits. Each other one has the probability
$0.1 / 199$ and a surprise of 10.96 bits. $0.9 \cdot 0.152 + 0.1 \cdot 10.96 = 1.23$ bits per row, or 154 MB.

</details>

**8.** Model X has a loss of 3.0 nats per token with 4.5 bytes per token. Model Y has 1.1 nats per character (1 byte). Which one predicts the text
better?

<details><summary>Answer</summary>

X: $3.0 / 0.693 / 4.5 = 0.96$ bits per byte. Y: $1.1 / 0.693 = 1.59$ bits per byte. X is better, although its loss per token is almost three times as
large.

</details>

**9.** Last week half of the fraud scores were "low" and half "high". Today it is 60% and 40%, and PSI is 0.04. Each week has 50 scores. Is this a
signal?

<details><summary>Answer</summary>

With 2 groups and two samples of 50, chance alone gives $(2 - 1) \cdot (\frac{1}{50} + \frac{1}{50}) = 0.04$ on average. So this is exactly what you
see when nothing has changed. With 5,000 scores per week the noise is 0.0004, and 0.04 would be a clear signal.

</details>

**10.** *(Explain it.)* A colleague starts to train a model with 44 characters and is worried: "The first loss is 3.8. Is something broken?" Answer in
three sentences.

<details><summary>One possible answer</summary>

No, this is what it must be. A model that has learned nothing gives each of the 44 characters about the same probability, $1/44$, and is surprised by
$\ln 44 = 3.78$ nats every time. A much larger first loss would be a warning: the model would be sure and wrong before it has seen anything.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What is a bit of information, and what is a nat?</summary>

A bit is the answer to one fair yes/no question. An event of probability $p$ carries $\log_2 (1/p)$ bits: the number of times you must halve 1 to get
$p$. With the natural logarithm the unit is the nat. 1 nat is 1.44 bits.

</details>

<details><summary>2. What is entropy, and when is it largest?</summary>

The average surprise of a source: each surprise times its probability, added up. It is 0 if the result is certain, and largest, $\log_2 n$, if all $n$
results are equally likely. It is also the smallest average number of bits per symbol that a lossless code can reach.

</details>

<details><summary>3. Why are language models trained with −log p of the next token?</summary>

The probability of a text is the product of the probabilities of its tokens. Its logarithm is a sum, and minus the average is the loss. So a small
loss means that the model finds real text likely. And it can't cheat: the loss is lowest when the model says exactly the true probabilities.

</details>

<details><summary>4. What is perplexity? A model has a loss of 1.0 nat per token: what is its perplexity?</summary>

$e^{\text{loss}}$, the number of equally likely choices that would be just as surprising. $e^{1.0} = 2.72$. A model that knows nothing about $V$
tokens has the perplexity $V$.

</details>

<details><summary>5. Why can't you compare the loss per token of two models with different tokenizers? Convert 2.0 nats per token at 4 bytes per token.</summary>

Long tokens are harder to guess, but there are fewer of them. Divide the total surprise by something both agree on, the size of the text in bytes.
$2.0 / 0.693 = 2.89$ bits per token, and $2.89 / 4 = 0.72$ bits per byte.

</details>

<details><summary>6. What is KL divergence, and why is it not a distance?</summary>

The extra surprise you pay on average when the world follows $p$ and you believe $q$: cross-entropy minus entropy. It is never negative, and 0 only
for $q = p$. It is not a distance, because swapping $p$ and $q$ changes the value, and it can be infinite.

</details>

<details><summary>7. What is PSI, how is it related to KL, and what makes it noisy?</summary>

It compares the shares of groups in two samples and is KL in both directions, added up. Small samples differ by chance, so it is about
$(k - 1)(1/n + 1/m)$ even without any change. More groups and smaller windows mean more noise.

</details>

<details><summary>8. You want to compress and encrypt a file. What do you do first, and why?</summary>

Compress first. Encrypted bytes look random: 256 equally likely values, 8 bits of entropy per byte, nothing to remove. The patterns that a compressor
needs are visible only before the encryption.

</details>

<details><summary>9. Why does a column store sort before it compresses?</summary>

Sorting puts equal values next to each other, so there are few runs, and each run is one entry (value, count). In sorted numbers the differences are
small, and small numbers get short codes.

</details>

<details><summary>10. Why is there a logarithm in the weight of a rare word?</summary>

The weight is the surprise of finding the word in a random document, $\ln (N / \mathrm{df})$. Independent hints multiply probabilities, so their
logarithms add up, and the score of a document is a sum over the words. Without the logarithm, one rare word would count more than all the others
together.

</details>

## Resources

- [Christopher Olah: Visual Information Theory](https://colah.github.io/posts/2015-09-Visual-Information/): code lengths, entropy and KL divergence as
  pictures. The best next step.
- [3Blue1Brown: Solving Wordle using information theory](https://www.youtube.com/watch?v=v68zYyaEmEA): a word game played with bits, 30 minutes.
- [David MacKay: Information Theory, Inference, and Learning Algorithms](https://www.inference.org.uk/itila/book.html): free to read on the screen.
  Chapters 4 to 6 are about codes and compression.
- [Claude Shannon: A Mathematical Theory of Communication](https://people.math.harvard.edu/~ctm/home/text/others/shannon/entropy/entropy.pdf): the
  paper of 1948. Our four letters are in section 10.
- Next in this repo: [Gradient of softmax with cross-entropy](../backprop/README.md#gradient-of-softmax-with-cross-entropy) and
  [Calibration](../metrics/README.md#calibration).
