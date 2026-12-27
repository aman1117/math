# Measuring predictions

A model says "fraud", "relevant", "the answer is 12 days", or "I am 90% sure". Is it any good? You need a number, because you can't read a million
predictions. This module builds the numbers that both repos use for their decisions: which payment to block, which search to ship, which of two
language models is better. And it shows what each number hides.

**After this module** you can compute precision, recall, AUC, calibration error, MRR, nDCG, Cohen's kappa and an Elo rating with pen and paper, choose
the one that fits your decision, and name for each of them a useless system that it praises. Every lesson has a part called *Good number, bad system*.

**Before you start:** you need the chance of one thing given another ([Conditional probability](../probability/README.md#conditional-probability)) and
the average squared distance ([Variance](../expectation/README.md#variance)). The lessons on ranking and on ratings also use
[logarithms](../exponents_logs/README.md#logarithms). Quick test: 3 of the 5 blocked payments are fraud, and 4 payments are fraud in total. If you can
say why "3 of 5" and "3 of 4" answer different questions, you are ready.

## In this module

| Lesson | The question it answers |
|---|---|
| [Precision and recall](#precision-and-recall) | The filter stops 75% of all fraud. Is it a good filter? |
| [Thresholds, ROC and AUC](#thresholds-roc-and-auc) | From which score on should I block a payment? |
| [Calibration](#calibration) | The model says 80%. Does it happen 8 times out of 10? |
| [Ranking](#ranking) | Two searches find the same results in a different order. Which one is better? |
| [Comparing answers and texts](#comparing-answers-and-texts) | A judge and a person agree on 90 of 100 answers. Can I trust the judge? |
| [Overfitting and honest tests](#overfitting-and-honest-tests) | Why is a model right 99% of the time on one page and 29% on the next? |
| [Ratings from comparisons](#ratings-from-comparisons) | A beats B, and B beats C. How often will A beat C? |

| File | What it shows |
|---|---|
| `threshold_visual.cpp` | **Step by step in your terminal:** ten payments and one threshold. Precision, recall, the ROC curve, AUC and calibration grow out of counting. Press Enter for each step. |
| `search_score.cpp` | Scores a list of search results by hand, line by line, and merges two lists. Type in your own list. |
| `honest_test.cpp` | A model that learns by heart, and a lucky winner among useless models. Change the amount of data and the number of tries. |
| `scores.hpp` | The formulas of this page as small C++ functions. Copy what you need. |
| `problems.hpp` | Practice problems with new numbers every time (`./run review/today --module metrics`). |
| `metrics_check.cpp` | Checks every formula and every number on this page. |
| `make_figures.cpp` → `images/` | Draws every picture on this page. |

**Suggested order:** the first three lessons use the same ten payments, so take them together and then run `./run metrics/threshold_visual`. The other
four can be read in any order. Do the [mixed practice](#mixed-practice) on another day.

---

## Precision and recall

**The question.** A payment platform is attacked with 195,000 frauds a day, and its filter blocks 146,000 of them. That is 75%. What else must you
know before you call it a good filter? And how could it reach 100% by tomorrow?

**Small example.** Take ten payments. The filter blocked the first five.

| Payment | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Decision | blocked | blocked | blocked | blocked | blocked | allowed | allowed | allowed | allowed | allowed |
| Really | **fraud** | **fraud** | good | **fraud** | good | good | good | **fraud** | good | good |

Every payment belongs to one of four groups. Count them:

| | Blocked | Allowed |
|---|---|---|
| **Fraud** | 3 caught | 1 missed |
| **Good** | 2 false alarms | 4 rightly left alone |

This table is called a **confusion matrix**. Now ask two different questions:

- Of the 5 *blocked* payments, how many are fraud? $3 / 5 = 60$ percent. This is the **precision**.
- Of the 4 *frauds*, how many are blocked? $3 / 4 = 75$ percent. This is the **recall**.

![Ten payments with five blocked ones, then only the blocked ones, then only the frauds](images/two_shares.svg)

**What to look at:** the same three red dots appear in both boxes below. Precision compares them with everything that was blocked, recall with
everything that is fraud.

Back to the question. The platform blocks 292,000 payments a day in total, so its precision is $146 / 292 = 50$ percent: for every thief, one honest
customer is turned away. And a recall of 100% is easy. Block everybody.

**In symbols.** The groups have short names. The second letter says what the system did: *positive* (P) means that it raised the flag, *negative* (N)
that it did not. The first letter says whether that was right: *true* (T) or *false* (F). Here TP = 3, FP = 2, FN = 1 and TN = 4.

```math
\text{precision} = \frac{\text{TP}}{\text{TP} + \text{FP}} = \frac{3}{5}
\qquad
\text{recall} = \frac{\text{TP}}{\text{TP} + \text{FN}} = \frac{3}{4}
\qquad
F_1 = \frac{2\,\text{TP}}{2\,\text{TP} + \text{FP} + \text{FN}} = \frac{6}{9} = 0.67
```

"Precision: the share of the flags that is right. Recall: the share of the real cases that was found." The third number, $F_1$ ("F one"), joins the
two: twice the hits, divided by the flags plus the real cases ($5 + 4$). Recall has other names: *sensitivity* and *true positive rate*. If nothing is
flagged, precision is 0/0. Decide what your program reports then, and write it down.

It also works for lists. A system *found* the set $F$, and the *truth* is the set $T$. Write $F \cap T$ ("F intersect T") for what they have in
common, and $\lvert F \rvert$ for the number of things in $F$:

$$\text{precision} = \frac{\lvert F \cap T \rvert}{\lvert F \rvert} \qquad\qquad \text{recall} = \frac{\lvert F \cap T \rvert}{\lvert T \rvert}$$

So you can use both for the tools that an agent called, for the sources that an answer cites, or for the neighbours that a vector index returned.

**Why it is true** that you need both, and what ties them together.

1. *Each one is blind for one kind of mistake.* The formula of precision does not contain the misses (FN). The formula of recall does not contain the
   false alarms (FP). So a system can make a million mistakes of one kind, and one of the two numbers will not notice.
2. *The number on top is the same.* 60% of the 5 flags and 75% of the 4 frauds are the same 3 payments, so precision · flags = recall · real cases.
   Divide (without a single hit both are 0, and there is nothing to divide):

   $$\frac{\text{precision}}{\text{recall}} = \frac{\text{number of real cases}}{\text{number of flags}} \qquad\qquad \frac{0.60}{0.75} = \frac{4}{5}$$

   If a system flags more than there is, its precision is lower than its recall. If it returns exactly as many as there are, both are equal. That is
   why people quote only the recall of a vector index: it returns 10 neighbours, and there are 10 true ones.
3. *The joined number is strict.* $F_1$ is the [harmonic mean](../statistics/README.md#averages-that-mislead) of the two: 2 divided by the sum of the
   reciprocals (the reciprocal of $x$ is $1/x$). They are $\frac{\text{TP} + \text{FP}}{\text{TP}}$ and $\frac{\text{TP} + \text{FN}}{\text{TP}}$,
   which gives the formula above. A harmonic mean is never more than twice the smaller number. A search that returns everything, with 1% useful
   results, gets $F_1 = 0.02$. The usual average would be 0.505.

**More than two answers.** A router chooses a tool for each request. Write the true tool in the rows and the chosen tool in the columns:

| True tool ↓, chosen tool → | calculator | convert units | read file |
|---|---|---|---|
| calculator | **4** | 0 | 0 |
| convert units | 1 | **2** | 0 |
| read file | 0 | 0 | **3** |

The diagonal is right. The share of all decisions that are right is the **accuracy**: 9 of 10. Every tool has its own recall (look along its row) and
its own precision (look down its column). For "convert units" the recall is 2/3 and the precision 2/2. The cell with the 1 tells you what to repair: a
request about units that looked like arithmetic.

**Good number, bad system.**

| Number | A useless system that scores well |
|---|---|
| accuracy | Call every payment good. If 0.3% are fraud, this is right in 99.7% of all cases, and it stops nothing. |
| recall | Block all ten payments: recall 100%, precision 40%. |
| precision | Block only payment 1: precision 100%, recall 25%. |
| $F_1$ | Block all ten: $8 / 14 = 0.57$. That is not far from the 0.67 of the real filter. |

So report precision and recall *together*, and compare them with a lazy system of this kind.

**Careful.** *"A recall of 75% means that 75% of the blocked customers are thieves."* No, that would be the precision. "Blocked, given fraud" and
"fraud, given blocked" are different questions. The second one also depends on how rare fraud is
([Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts)). And they are not equally easy to measure. For precision you check what
was flagged. For recall you need to know what you missed, and nobody tells you. Check a random sample of the cases that were *not* flagged, or compare
a fast search with a slow, exact one.

**Your turn.** 600 mails arrive, and 60 of them are spam. The filter moves 50 mails to the spam folder; 45 of these are spam. (a) What are precision,
recall and $F_1$? (b) What does the filter "everything is spam" get? (c) Compare the accuracy of the real filter with "nothing is spam".

<details><summary>Answer</summary>

(a) Precision $45 / 50 = 90$ percent, recall $45 / 60 = 75$ percent, $F_1 = 90 / (50 + 60) = 0.82$. (b) Recall 100%, precision $60 / 600 = 10$
percent, $F_1 = 120 / 660 = 0.18$. (c) The real filter makes $5 + 15 = 20$ mistakes, so it is right for 580 of 600 mails: 96.7%. "Nothing is spam" is
right for 540 of 600: 90%. The accuracies are close, although the second filter does nothing.

</details>

**Where it is used.**
[fraud detection: half of the blocked customers are honest](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#2-back-of-the-envelope-estimates) ·
[observability: five alert rules, compared by precision and recall](https://github.com/aman1117/system-design/blob/main/observability/README.md#12-alerting-on-slos-multiwindow-multi-burn-rate) ·
[agents: which tool is mistaken for which](https://github.com/aman1117/ml/blob/main/agents/README.md#5-a-learned-piece-the-tool-router) ·
[rag: are the cited sources right, and is every needed one cited?](https://github.com/aman1117/ml/blob/main/rag/README.md#13-end-to-end-evaluation-and-rag-failure-modes) ·
[search and geo: cutting off word endings finds more and mixes up more](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#2-text-analysis-tokenize-normalize-stem)

---

## Thresholds, ROC and AUC

**The question.** The filter is a model that gives every payment a score between 0 and 1. *You* decide from which score on a payment is blocked. The
shop buys the goods for 48 dollars and sells them for 60. A missed fraud costs it 63 dollars: the goods and a fee of 15. (The 60 dollars go back to
the owner of the card.) A blocked good customer costs 12 dollars, the lost profit. Is 0.5 the right limit, or should it be higher or lower?

**Small example.** The same ten payments, now with their scores:

| Score | 0.95 | 0.90 | 0.80 | 0.70 | 0.65 | 0.35 | 0.30 | 0.20 | 0.10 | 0.05 |
|---|---|---|---|---|---|---|---|---|---|---|
| Really | **fraud** | **fraud** | good | **fraud** | good | good | good | **fraud** | good | good |

Such a limit is called a **threshold**. Move it down and count the mistakes:

| Block from | Blocked | Precision | Recall | False alarms | Misses | Cost in dollars |
|---|---|---|---|---|---|---|
| 0.90 | 2 | 100% | 50% | 0 of 6 | 2 | $2 \cdot 63 = 126$ |
| 0.70 | 4 | 75% | 75% | 1 of 6 | 1 | $63 + 12 = 75$ |
| 0.50 | 5 | 60% | 75% | 2 of 6 | 1 | $63 + 2 \cdot 12 = 87$ |
| 0.20 | 8 | 50% | 100% | 4 of 6 | 0 | $4 \cdot 12 = 48$ |
| 0.05 | 10 | 40% | 100% | 6 of 6 | 0 | $6 \cdot 12 = 72$ |

The low threshold 0.20 is the cheapest, because one miss costs more than four false alarms.

**In symbols.** The **false alarm rate** (or *false positive rate*, FPR) looks at the good payments only:

```math
\text{false alarm rate} = \frac{\text{FP}}{\text{FP} + \text{TN}} \qquad\text{at the threshold } 0.5\text{:}\quad \frac{2}{6} = 33\%
```

"Of everything that should be left alone, the share that was flagged." Now draw one point for every threshold, the false alarm rate to the right and
the recall up. The points form the **ROC curve** (*receiver operating characteristic*, a name from the radar stations of the Second World War). The
area under it is the **AUC**:

```math
\text{AUC} = P(s^{+} > s^{-}) = \frac{\text{pairs in the right order}}{\text{all pairs}} = \frac{19}{24} = 0.79
```

"The chance that a random fraud has a higher score than a random good payment." Here $s^{+}$ ("s plus") is the score of the fraud and $s^{-}$ ("s
minus") the score of the good payment. A tie counts half. A perfect order gives 1, guessing gives 0.5.

![A staircase in a grid of 24 cells, and four smooth ROC curves](images/roc.svg)

**What to look at:** on the left, every cell is one pair of a fraud (row) and a good payment (column). Green pairs are in the right order, and they
are exactly the cells under the path. On the right, better models bend further into the upper left corner: many hits, few false alarms.

The AUC judges the *model*. For the *threshold* you need prices:

```math
p^{\ast} = \frac{\text{cost of a false alarm}}{\text{cost of a false alarm} + \text{cost of a miss}} = \frac{12}{12 + 63} = 0.16
```

"Act if the probability is above $p^{\ast}$: the price of a false alarm, divided by both prices together." ($p^{\ast}$ is read "p star".)

![Precision, recall and false alarm rate for every threshold, and the cost in dollars](images/threshold.svg)

**What to look at:** on the left, a higher threshold only ever lowers recall and the false alarm rate. Precision jumps up and down. On the right, the
calculated threshold (green) sits on the lowest step. The "natural" 0.5 does not.

**Why it is true.**

1. *The area counts pairs.* Go down the list from the highest score to the lowest: one step up for a fraud, one step right for a good payment. That is
   up, up, right, up, right, right, right, up, right, right. The path runs through a grid with 4 rows and 6 columns, so there are 24 cells. When you
   step right over a good payment, the cells below you belong to the frauds that you met before. They stood higher in the list, so they have the
   higher score. So the cells under the path are the pairs in the right order. Column by column: $2 + 3 + 3 + 3 + 4 + 4 = 19$. (If a fraud and a good
   payment have the *same* score, no threshold can separate them. Then the path crosses their cell diagonally, and half of the cell lies below it.
   That is why a tie counts half.)
2. *The prices give the threshold.* Take one payment that is fraud with probability $p$. If you allow it, you lose $63 p$ dollars on average. If you
   block it, you lose $12 (1 - p)$. Blocking is cheaper if $63 p > 12 - 12 p$. Add $12 p$ on both sides: $75 p > 12$, so $p > 12 / 75 = 0.16$. Only
   the ratio of the two prices matters. (More decisions of this kind: [Expected loss](../decisions/README.md#expected-loss).) This step trusts the
   score to be a real probability. The next lesson checks that.
3. *A lower threshold never lowers recall.* It only adds flags. So TP and FP can only grow, while the numbers below them, 4 frauds and 6 good
   payments, stay the same. For precision, the number below grows as well, so precision can go either way.

**The same picture elsewhere.** Every detector has a score, a threshold and two kinds of mistakes:

| System | It acts when | A false alarm | A miss |
|---|---|---|---|
| assistant with documents | the best source is relevant with less than 20%: "I don't know" | refuses a question that it could answer | makes up an answer |
| [failure detector](https://github.com/aman1117/system-design/blob/main/interviews/03-key-value-store.md#64-failures-and-repair) | a server was silent for more than 1.1 s: "dead" | stops using a healthy server | sends requests to a dead one for longer |
| [semantic cache](https://github.com/aman1117/system-design/blob/main/interviews/39-llm-gateway.md#63-caching-prefix-exact-and-semantic) | two questions are similar enough: reuse the answer | gives the answer to a *different* question | pays again for an answer that it had |
| [model router](https://github.com/aman1117/system-design/blob/main/interviews/39-llm-gateway.md#61-routing-fallback-and-hedging-across-providers) | a question looks easy enough for the cheap model | a bad answer to a hard question | pays the expensive model for an easy one |
| cluster scheduler | 55% of the machines look dead: "it must be the network" | waits, although the machines are really gone | restarts thousands of tasks that are still running |
| [design review](https://github.com/aman1117/system-design/blob/main/principal/README.md#5-deciding-under-uncertainty-doors-reversibility-and-the-trade-off-sentence) | an average user has more than 1,000 followers: "decide again" | changes a design that still works | keeps a design that has become too expensive |

**Good number, bad system.**

- *The same score, three different bills.* At the thresholds 0.90, 0.50 and 0.20, $F_1$ is 0.67 every time. The costs are 126, 87 and 48 dollars. It
  does not know your prices.
- *AUC sees only the order.* Another model gives every payment a tenth of the score: 0.095, 0.090 and so on. The order is the same, so the AUC is
  again 0.79. But the rule "block from 0.16 on" now blocks nobody, and that costs $4 \cdot 63 = 252$ dollars.
- *AUC and false alarm rate don't notice that fraud is rare.* Write every good payment 200 times, so that 1 in 300 payments is fraud, as in reality.
  Recall, false alarm rate and AUC stay the same, because they only use shares *inside* the group of the frauds and *inside* the group of the good
  payments. But at the threshold 0.5 there are now 3 hits and 400 false alarms: a precision of 0.7%. For rare things, always ask for the precision at
  the threshold that you will use.

**Careful.** *"The threshold is 0.5, because that is the middle."* The formula gives 0.5 only if both mistakes cost the same.

**Your turn.** An assistant was tested with four thresholds. "Refused" means that it said "I don't know".

| Threshold | Unanswerable questions refused | Answerable questions refused |
|---|---|---|
| 0.15 | 17% | 5% |
| 0.20 | 50% | 16% |
| 0.25 | 100% | 26% |
| 0.30 | 100% | 42% |

(a) Which column is the recall, and which one is the false alarm rate? (b) 10 of 100 questions are unanswerable. A made-up answer is ten times as bad
as a needless refusal. Which threshold do you choose?

<details><summary>Answer</summary>

(a) The assistant should flag the unanswerable ones, so the first column is the recall and the second the false alarm rate. (b) Count 1 for a needless
refusal and 10 for a made-up answer, for 100 questions. At 0.20: half of the 10 unanswerable ones get a made-up answer, $5 \cdot 10 = 50$, and 16% of
the 90 others are refused, 14.4. Together 64.4. The others cost 87.5 (0.15), 23.4 (0.25) and 37.8 (0.30). So 0.25.

</details>

**Where it is used.**
[fraud detection: the threshold comes from the amount and the margin](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#64-the-decision-rules-model-review-thresholds-and-explanations) ·
[rag: when to say "I don't know"](https://github.com/aman1117/ml/blob/main/rag/README.md#12-generation-with-citations-and-abstention) ·
[content moderation: how few false alarms allow automatic removal?](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#62-classifiers-and-thresholds-per-policy) ·
[cluster scheduler: did the machines die, or the network?](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#65-control-plane-state-node-health-and-failure-semantics) ·
[recommendations: a better AUC, and still a worse product](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#14-follow-up-questions)

---

## Calibration

**The question.** A model says: "I am 90% sure." Its answer is wrong. Was the 90% a lie? If one answer can't prove it, what can?

**Small example.** Take the five payments with the highest scores: 0.95, 0.90, 0.80, 0.70 and 0.65. On average the model said 0.80. If that is honest,
about 4 of the 5 are fraud. It is 3. The five lowest scores have the average 0.20, so 1 of 5 should be fraud. It is 1.

| Group | What the model said, on average | What happened | Gap |
|---|---|---|---|
| payments 1 to 5 | 0.80 | 3 of 5 = 0.60 | 0.20 |
| payments 6 to 10 | 0.20 | 1 of 5 = 0.20 | 0 |

The average gap is $(0.20 + 0) / 2 = 0.10$. The high scores promise too much: the model is **overconfident**.

So one wrong answer says nothing about "90%". Many of them do: of 1,000 answers with "90%", about 900 must be right. (Our five payments are far too
few. With 3 instead of 4 frauds, it can still be luck. Use hundreds of cases per group.)

**In symbols.** A model is **calibrated** if, among all cases with the score $q$, the share $q$ really happens:

```math
P(\text{it happens} \mid \text{score} = q) = q \qquad \text{for every } q
```

Two numbers measure how far a model is away from that. $N$ is the number of all cases and $n_b$ the number in group $b$. For case $i$, $p_i$ is the
score, and $y_i$ is 1 if it happened and 0 if not.

```math
\text{ECE} = \sum_b \frac{n_b}{N} \, \big\lvert \, \text{share that happened}_b - \text{average score}_b \, \big\rvert
\qquad\qquad
\text{Brier score} = \frac{1}{N} \sum_{i=1}^{N} (p_i - y_i)^2
```

"The **expected calibration error** is the gap of every group, weighted by the size of the group." Here:
$\frac{5}{10} \cdot 0.20 + \frac{5}{10} \cdot 0 = 0.10$. "The **Brier score** is the average squared distance between the probability and what
happened." Payment 1 adds $(0.95 - 1)^2 = 0.0025$, payment 3 adds $(0.80 - 0)^2 = 0.64$, and all ten give $2.03 / 10 = 0.203$. For both numbers,
smaller is better.

**Why it is true** that a squared error rewards honesty. Something happens in the share $q$ of the cases, and the model says $p$. In the share $q$ the
squared distance is $(1 - p)^2$, in the rest it is $p^2$. The average is

$$q (1 - p)^2 + (1 - q) p^2 = q - 2pq + p^2 = (p - q)^2 + q (1 - q)$$

First multiply out: the terms with $q p^2$ cancel. Then write $p^2 - 2pq$ as $(p - q)^2 - q^2$. Check it with the upper group, if the model had said
0.8 to all five: $0.6 \cdot 0.04 + 0.4 \cdot 0.64 = 0.28$, and $0.2^2 + 0.6 \cdot 0.4 = 0.04 + 0.24 = 0.28$.

The two parts have a meaning:

- $(p - q)^2$ is the squared gap. It is 0 only for $p = q$. So nobody can improve this score by exaggerating: the best answer is the truth.
- $q (1 - q)$ does not depend on what the model says. It is small if the group is almost pure (nearly all fraud, or nearly none). So the Brier score
  rewards two things at once: honest numbers, and groups that are well separated.

The loss of a language model has the same property ([Cross-entropy and perplexity](../information/README.md#cross-entropy-and-perplexity)). And a
shortcut: if a model promises too much in *every* group, its ECE is just the average score minus the overall share. The weighted averages of the
groups add up to the averages of everything.

**Repairing a score.** Often the order of the scores is good, and only the numbers are wrong. Then bend the scale and keep the order:

| Method | What it does | Numbers to fit |
|---|---|---|
| temperature | divides the scores before the [softmax](../exponents_logs/README.md#softmax-temperature-and-log-sum-exp) by $T$ | 1 |
| Platt scaling | puts $a \cdot \text{score} + b$ into a [sigmoid](../functions/README.md#s-curves-and-non-linearity) | 2 |
| isotonic regression | replaces the scores by any staircase that never goes down | many |

**Isotonic regression** needs only a pen. Sort the payments from the lowest score to the highest and write 1 for a fraud and 0 for a good payment.
Whenever a number is lower than the one before it, melt the two into their average:

| | 0.05 | 0.10 | 0.20 | 0.30 | 0.35 | 0.65 | 0.70 | 0.80 | 0.90 | 0.95 |
|---|---|---|---|---|---|---|---|---|---|---|
| fraud? | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 1 |
| new score | 0 | 0 | 0.25 | 0.25 | 0.25 | 0.25 | 0.5 | 0.5 | 1 | 1 |

After the first 1 comes a 0: both become 1/2. The next 0 is lower again: all three become 1/3. One more: four times 1/4. Now 0.25 means what it says,
because one of these four payments is a fraud. (Of all staircases that never go down, this one has the smallest Brier score. That is a theorem, and we
don't prove it here. The check program only compares it with 60,000 others.) But on the data that it was made from, it is honest by construction. Fit
a repair on one part of the data and test it on another ([Overfitting and honest tests](#overfitting-and-honest-tests)).

![Ten groups of predictions before and after a repair, and the staircase for the ten payments](images/calibration.svg)

**What to look at:** on the left, 40,000 predictions of a model that is too sure of itself. The pink bars are the gaps: high scores promise too much,
low scores too little. One temperature brings all ten groups back to the dashed line. On the right, the ten payments and their staircase.

**Good number, bad system.**

- *The average for everybody.* 4 of our 10 payments are fraud. A "model" that says 0.4 to every payment has an ECE of 0. It is perfectly calibrated,
  and it can't tell a thief from a customer: its AUC is 0.5. The Brier score notices it (0.24 against 0.203).
- *Gaps that cancel.* A model predicts 10% clicks for every ad. Old ads get 5% and new ones 15%, equally many of each. Over all ads the ECE is 0, and
  yet the model is wrong for every single group. Check the groups that matter separately.
- *Few groups or many?* With two groups the ECE of the ten payments is 0.10. With one group per payment it is 0.35. Always say how many groups you
  used.

**Careful.** *"The softmax says 0.9, so it is right in 90% of the cases."* A softmax gives positive numbers that add up to 1, and it promises nothing
else. Large networks are often too sure of themselves. And a new version of a model has a new scale: a threshold that was right for the old one must
be chosen again.

**Your turn.** A model predicts whether a text is relevant. 67 texts got a score between 0.2 and 0.4, on average 0.28, and 30% of them were relevant.
102 texts got a score between 0.1 and 0.2, on average 0.14, and 22% were relevant. What is the ECE of these two groups? Does the model promise too
much or too little?

<details><summary>Answer</summary>

The gaps are 0.02 and 0.08. Weighted: $(67 \cdot 0.02 + 102 \cdot 0.08) / 169 = 9.5 / 169 = 0.056$, almost 6 percentage points. In both groups
more texts are relevant than the scores say: the model promises too little, most of all in the second group.

</details>

**Where it is used.**
[evals: is "90% confident" right 90% of the time?](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) ·
[rag: a score that means a probability](https://github.com/aman1117/ml/blob/main/rag/README.md#10-reranking) ·
[ad serving: a wrong click probability is a wrong price](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#62-pctr-and-pcvr-in-the-request-path-features-latency-calibration) ·
[fraud detection: predicted against real fraud, for each tenth of the scores](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#10-observability-and-slos) ·
[replication: does "1 in 100" really happen once in 100?](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning)

---

## Ranking

**The question.** You ask your documents a question, and a search returns five pieces of text. Search A has useful ones at the positions 1, 3 and 5,
search B at 3, 4 and 5. Precision and recall are the same. Are both equally good? Which number shows the difference?

**Small example.** ● is a useful result and ○ a useless one. A fourth useful piece exists, but neither search found it.

| Position | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| Search A | ● | ○ | ● | ○ | ● |
| Search B | ○ | ○ | ● | ● | ● |

- **Precision@5** ("precision at five"): 3 of the 5 shown results are useful. 0.6 for both.
- **Recall@5**: 3 of the 4 useful pieces are in the top five. 0.75 for both.
- **Reciprocal rank**: 1 divided by the position of the first useful result. A gets $1/1 = 1$, B gets $1/3 = 0.33$.
- **DCG**: give every position a weight that falls slowly. Add up the weights of the useful results:

| Position $i$ | 1 | 2 | 3 | 4 | 5 | Sum |
|---|---|---|---|---|---|---|
| Weight $1 / \log_2(i + 1)$ | 1 | 0.631 | 0.500 | 0.431 | 0.387 | |
| Search A | 1 | | 0.500 | | 0.387 | **1.887** |
| Search B | | | 0.500 | 0.431 | 0.387 | **1.318** |
| best possible | 1 | 0.631 | 0.500 | 0.431 | | **2.562** |

Divide by the best possible sum: A gets $1.887 / 2.562 = 0.74$ and B $1.318 / 2.562 = 0.51$. This is the **nDCG**. A is clearly better.

![The weights of five positions as bars, filled where a result is useful](images/ranking.svg)

**What to look at:** the outlines are the same in all three charts. Each list fills the bars where it has a useful result, and DCG is the filled
height in total.

**In symbols.** For one question, let $rel_i$ ("rel i") say how useful the result at position $i$ is: 1 or 0 here, often a grade from 0 to 3. $R$ is
the number of useful things that exist.

```math
\begin{aligned}
\text{precision@}k &= \frac{\text{useful results in the top } k}{k} &\qquad
\text{recall@}k &= \frac{\text{useful results in the top } k}{R} \\[6pt]
\text{DCG@}k &= \sum_{i=1}^{k} \frac{rel_i}{\log_2(i + 1)} &\qquad
\text{nDCG@}k &= \frac{\text{DCG@}k}{\text{DCG@}k \text{ of the best possible order}}
\end{aligned}
```

DCG stands for *discounted cumulative gain*: "add up the gains, with a discount for low positions". The n stands for *normalised*. For many questions,
take the average of the number. The average of the reciprocal ranks is called **MRR** (*mean reciprocal rank*). If the first useful result stands at
position 1, at position 4 and nowhere, it is $(1 + \frac{1}{4} + 0) / 3 = 0.42$. The **hit rate@k** is the share of the questions with at least one
useful result in the top $k$. (If nothing useful exists for a question, recall and nDCG are 0/0. Leave such questions out of the average and count
them separately: did the system say "not found"?)

**Which number fits?**

| What the user needs | Number | Example |
|---|---|---|
| one right result somewhere in a short list | hit rate@k | the words that I want to type are among ten suggestions |
| one right result, as high as possible | MRR | the position of the suggestion that people accept |
| everything that is needed | recall@k | a language model can only use the texts in its prompt |
| the best things first, with grades | nDCG@k | web search |
| the same list as the slow, exact method | recall@k against the exact list | an approximate vector index |

**Why it is true** that only the perfect order gets an nDCG of 1. Take two results in the wrong order: the one with the lower grade $a$ stands in the
top $k$, at a position with the weight $w$. The one with the higher grade $b$ stands somewhere below it, at the smaller weight $v$. (Results below
position $k$, and those that never came back, have the weight 0.) Together they add $a w + b v$ to the sum. Swap them, and they add $b w + a v$. The
difference is

$$(b w + a v) - (a w + b v) = (b - a)(w - v) > 0$$

because both brackets are positive. Now start with any list and keep swapping such pairs. Every swap makes the sum larger, so no order comes back. The
number of orders is limited, so at some point no such pair is left. Then the best results stand at the top, in the right order. So this order has the
largest sum. In search B, moving a useful result from position 3 to position 1 adds $(1 - 0) \cdot (1 - 0.5) = 0.5$.

This argument works for *all* weights that fall. The logarithm is a choice, not a law. It falls slowly: position 3 counts half as much as position 1,
and position 15 a quarter. The reciprocal rank falls much faster, to 1/3 and 1/15. (Some tools use $2^{rel_i} - 1$ instead of $rel_i$, so that top
grades count much more. For the grades 0 and 1 that is the same.)

**Merging two lists: reciprocal rank fusion.** A keyword search returns A, B, C, D, and a vector search returns C, E, B, F. The first one gives scores
such as 14.2, the second one such as 0.71, so you can't add them. Use only the positions:

```math
\text{RRF}(d) = \sum_{\text{lists}} \frac{1}{60 + \text{position of } d \text{ in the list}}
```

| Result | Keyword search | Vector search | Sum |
|---|---|---|---|
| **C** | position 3 | position 1 | $1/63 + 1/61 = 0.0323$ |
| **B** | position 2 | position 3 | $1/62 + 1/63 = 0.0320$ |
| **A** | position 1 | – | $1/61 = 0.0164$ |
| **E** | – | position 2 | $1/62 = 0.0161$ |
| **D** and **F** | position 4 (D) | position 4 (F) | $1/64 = 0.0156$ each |

B is first in neither list, and still it beats A, which is first in one. With the 60, all terms are almost equal: 1/61 is only 3% more than 1/63. So
it matters most *how many* lists contain a result. A result at position $r$ in both lists beats a single first place as long as
$2 / (60 + r) > 1 / 61$. That means $60 + r < 122$, so $r < 62$. The inventors chose 60 in a first experiment and report that the exact value matters
little.

![Six results as bars made of two parts, with the constant 60 and without it](images/fusion.svg)

**What to look at:** on the left all bar pieces have nearly the same length, so two pieces beat one. On the right, without the 60, a first place
counts so much that A overtakes B.

`./run metrics/search_score --results 0 0 1 1 1` scores a list of your own.

**Good number, bad system.**

| Number | A bad search that scores well |
|---|---|
| hit rate, MRR | The question needs *two* texts. One is at position 1, the other one is missing. MRR is 1, because it stops looking after the first hit. |
| recall@100 | It is 100%, but the useful text is at position 97, and the prompt has room for five. Measure with the $k$ that you really use. |
| precision@5 | It is 100%: five copies of the same good paragraph. |
| nDCG@5 | It is 1. The library contains one weak result (grade 1 of 3), and this one is at the top. "The best possible order" does not say how good the library is. |
| recall@10 of an index | It is 100%: exactly the ten nearest vectors. If the vectors are bad, these ten texts are useless. |

**Careful.** *"Precision@5 is only 0.2, so the search is terrible."* If only one useful text exists, 0.2 is the best possible value: at most $R$ of
the $k$ results can be useful. So compare two systems on the same questions, and don't judge a single number by feeling.

**Your turn.** A search returns three results with the grades 3, 0 and 2, in this order. Nothing else useful exists. Compute DCG@3, the best possible
DCG@3 and nDCG@3. How much would it help to swap the last two?

<details><summary>Answer</summary>

$3 \cdot 1 + 0 + 2 \cdot 0.5 = 4$. The best order is 3, 2, 0: $3 + 2 \cdot 0.631 = 4.26$. So nDCG is $4 / 4.26 = 0.94$. The swap adds
$(2 - 0) \cdot (0.631 - 0.5) = 0.26$, and then the order is perfect.

</details>

**Where it is used.**
[rag: did we find the evidence, and how high?](https://github.com/aman1117/ml/blob/main/rag/README.md#11-retrieval-metrics-and-how-sure-we-can-be) ·
[rag: one list from keywords and vectors](https://github.com/aman1117/ml/blob/main/rag/README.md#9-hybrid-search-and-reciprocal-rank-fusion) ·
[typeahead: how high is the suggestion that people accept?](https://github.com/aman1117/system-design/blob/main/interviews/08-typeahead.md#10-observability-and-slos) ·
[vector search: every day, 200 queries against the exact answer](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#10-observability-and-slos) ·
[recommendations: does the top 10 of the big model survive the small one?](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#62-multi-stage-ranking-re-ranking-and-the-latency-budget)

---

## Comparing answers and texts

**The question.** Nobody can read 10,000 answers of a model every day. So a second model, the *judge*, marks them as good or bad. To test the judge, a
person marks 100 answers as well. The two agree on 90. Is the judge good?

**Small example.** Start with ten answers:

| | Judge: good | Judge: bad | Sum |
|---|---|---|---|
| **Person: good** | 5 | 1 | 6 |
| **Person: bad** | 1 | 3 | 4 |
| Sum | 6 | 4 | 10 |

They agree on $5 + 3 = 8$ of 10. But how often would they agree by pure luck? Both say "good" in 60% of the cases. If their marks had nothing to do
with the answers, they would both say "good" in $0.6 \cdot 0.6 = 0.36$ of the cases and both "bad" in $0.4 \cdot 0.4 = 0.16$. Together that is 0.52.
So luck leaves 0.48 open, and they achieved $0.80 - 0.52 = 0.28$ of it: $0.28 / 0.48 = 0.58$.

Now the judge of the question. The person finds 90 of the 100 answers good. A judge who *always* says "good", without reading anything, agrees with
the person on these 90. By luck: $0.9 \cdot 1 + 0.1 \cdot 0 = 0.9$. Nothing is left: $(0.9 - 0.9) / 0.1 = 0$.

![Two bars from 0 to 1, divided into luck, agreement beyond luck, and the rest](images/kappa.svg)

**What to look at:** grey is what luck gives for free. Kappa asks how much of the *rest* is green. The second judge has the longer agreement and no
green at all.

**In symbols.** This number is **Cohen's kappa**, written $\kappa$ (a Greek k):

```math
\kappa = \frac{p_o - p_e}{1 - p_e}
\qquad\qquad
p_e = \sum_c P(\text{first rater says } c) \cdot P(\text{second rater says } c)
```

"The agreement beyond luck, as a share of what luck leaves open." $p_o$ is the *observed* agreement (0.80) and $p_e$ the *expected* one (0.52). The
sum runs over all possible marks $c$. 1 is perfect, 0 is luck, and below 0 is worse than luck. (If both raters give everything the same single mark,
$p_e$ is 1 and kappa is 0/0: such a test says nothing.)

**Why it is true.**

- *The luck part.* "By luck" means that both raters keep their habits, but the marks of one have nothing to do with the marks of the other.
  Independent chances are multiplied ([Independence and when it fails](../probability/README.md#independence-and-when-it-fails)). "Both good" and
  "both bad" can't happen together, so they are added.
- *The division.* If luck already gives 0.9, even a perfect judge is only 0.1 better. Dividing by $1 - p_e$ makes the scale the same for everybody:
  $p_o = 1$ gives 1, and $p_o = p_e$ gives 0.

**Comparing an answer with the right one.** For many questions the right answer is known, and a program can compare the two texts:

| Right answer | Answer of the model | Exact match | After cleaning | Word $F_1$ | Edit distance |
|---|---|---|---|---|---|
| `the lighthouse` | `The lighthouse.` | no | **yes** | 1 | 2 |
| `honey` | `a jar of honey` | no | no | 0.5 | 9 |
| `12 days` | `13 days` | no | no | 0.5 | 1 |
| `the door is not locked` | `the door is locked` | no | no | 0.86 | 4 |
| `calculator` | `calculater` | no | no | 0 | 1 |

- **Exact match** asks if both texts are the same. That is too strict for a missing full stop, so people clean both texts first: lower case, no
  punctuation, no *a*, *an* and *the*, single spaces.
- **Word $F_1$** (or token $F_1$) is precision and recall for words. `a jar of honey` has three words after cleaning, and one is right: precision 1/3.
  The only right word was found: recall 1. So $F_1 = 2 \cdot 1 / (3 + 1) = 0.5$.
- The **edit distance** is the smallest number of characters that you must insert, delete or replace. From `calculater` to `calculator` it is one. It
  is good for typing errors. ([Remember instead of recompute](../complexity/README.md#remember-instead-of-recompute) shows how to compute it.)
- **n-grams** are all pieces of $n$ neighbouring words or characters. They find copies: a test question that shares 8 words in a row with the training
  text was probably copied from it. (A copy in other words is not found.) They also find loops: `ha ha ha ha` has 8 pieces of 4 characters but only 3
  different ones, so $1 - 3/8 = 62.5$ percent are repetitions. For normal sentences this is close to 0. And they can guess: a table that counts which
  character usually follows the last five is a tiny language model. (BLEU and ROUGE, the classic scores for translations and summaries, count the
  n-grams that two texts share.)
- **Top-k accuracy** counts an answer as right if the truth is among the $k$ best guesses. A "top-5 error of 15%" on images means: for 15% of the
  images the right name was not among five guesses.

**Good number, bad system.**

| Number | How it fools you |
|---|---|
| agreement | 90% for a judge who never reads. |
| kappa | 1 for two judges with the same wrong habit, for example that longer answers are better. Agreement is not truth. |
| exact match after cleaning | If the right answer is "a" and the model says "the", both become empty and count as equal. |
| word $F_1$ | 0.86 for "the door is locked" when it is *not* locked. |
| edit distance | 1 for `13 days` instead of `12 days`. One small edit, and the answer is wrong. |
| share of repetitions | 0 for fluent nonsense. |
| top-5 accuracy | 83% for pure guessing if there are only 6 classes. |

**Are two scores on the same scale?** Before you compare or average numbers from two sources, ask what they allow:

| Scale | What has a meaning | Examples |
|---|---|---|
| names | equal or different | tools, "good" and "bad" |
| order | before or after | positions, stars, the marks 1 to 10 of a judge |
| distances | how much more | degrees Celsius, Elo points (last lesson) |
| ratios | how many times as much | milliseconds, bytes, probabilities |

One judge gives a 7, another one an 8. That does not mean that the second one liked the answer more: each has a private scale. The same happens in a
search index that is split over several servers. Every server computes its scores from the word counts of its *own* documents, so a 9.1 from one and
an 8.7 from another can't be sorted together. Give everybody the same scale (here: the word counts of all documents), or use only the order, as
reciprocal rank fusion does.

**Careful.** *"Our kappa is 0.65, and the table says 'substantial', so we are fine."* These words come from a paper of 1977 (Landis and Koch), and its
authors called their own limits "clearly arbitrary". What you need depends on what a wrong mark costs. And show an
[error bar](../statistics/README.md#the-bootstrap): with 40 answers like ours, a kappa of 0.58 is only known to about ±0.26.

**Your turn.** Two reviewers check the same 200 payments. Both say "fraud" for 20 and both say "good" for 150. The first one alone says "fraud" 10
times, the second one alone 20 times. What are the agreement and kappa?

<details><summary>Answer</summary>

They agree on $170 / 200 = 0.85$. The first says "fraud" for $30 / 200 = 0.15$, the second for $40 / 200 = 0.20$. Luck:
$0.15 \cdot 0.20 + 0.85 \cdot 0.80 = 0.03 + 0.68 = 0.71$. So $\kappa = 0.14 / 0.29 = 0.48$. That sounds much less comfortable than 85%, and it should:
of the 50 payments that at least one of them called fraud, they agree on only 20.

</details>

**Where it is used.**
[evals: testing a judge model against a person](https://github.com/aman1117/ml/blob/main/evals/README.md#11-llm-as-a-judge-and-how-to-trust-it) ·
[evals: exact match, word F1 and the trap with "a" and "the"](https://github.com/aman1117/ml/blob/main/evals/README.md#5-metrics-for-one-example-matching-answers) ·
[serving: finding answers that run in circles](https://github.com/aman1117/ml/blob/main/serving/README.md#13-failure-modes-in-production-the-taxonomy) ·
[content moderation: two reviewers for the same post](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#63-review-queues-virality-aware-priority-slas-and-wellbeing) ·
[search and geo: scores from different servers can't be sorted together](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#7-distributed-search-sharding-scatter-gather-global-idf-and-the-tail)

---

## Overfitting and honest tests

**The question.** The small GPT of the `ml` repo guesses the next word of a story. On the pages that it was trained on, 99% of its guesses are right.
On pages of the *same story* that it has never seen, 29% are right. Which number belongs in your report? And where do the other 70 points come from?

**Small example.** You measure how long requests of 1 to 8 KB take. The truth, which you don't know: small ones (1 to 4 KB) take 10 ms, large ones (5
to 8 KB) take 20 ms, and every measurement is off by 2 ms, up or down.

| Size (KB) | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| today, to learn from (ms) | 12 | 12 | 8 | 12 | 22 | 22 | 18 | 22 |
| tomorrow, new data (ms) | 12 | 8 | 12 | 8 | 22 | 18 | 18 | 22 |

Your model may store $d$ numbers: it cuts the sizes into $d$ equal groups and stores the average of each group. With $d = 2$ it stores 11 and 21. Its
average squared error today is $(1 + 1 + 9 + 1 + 1 + 1 + 9 + 1) / 8 = 3$. On the new data it is $(1 + 9 + 1 + 9 + 1 + 9 + 9 + 1) / 8 = 5$. The same
for other values of $d$:

| Stored numbers $d$ | Predictions (ms) | Error on the data it has seen | Error on new data |
|---|---|---|---|
| 1 | 16 for everything | 28 | 30 |
| 2 | 11 and 21 | 3 | **5** |
| 4 | 12, 10, 22, 20 | 2 | 6 |
| 8 | all eight measurements | **0** | 8 |

The left error says: take 8. The right one says: take 2. The model with 8 numbers is perfect on the data that it has seen, because it learned the
noise by heart. This is **overfitting**. The model with one number is too simple for the truth. This is **underfitting**.

![Eight measurements and four staircase models with 1, 2, 4 and 8 steps](images/overfitting.svg)

**What to look at:** the black line is the model. With 8 numbers it runs through every blue dot, and it misses half of the orange squares by 4 ms.

**In symbols.** Let $n$ be the number of points to learn from, $d$ the number of free numbers in the model and $\sigma^2$ the variance of the noise
(here $2^2 = 4$). If the model is able to describe the truth, then on average

```math
\text{error on seen data} = \sigma^2 \Big(1 - \frac{d}{n}\Big)
\qquad\qquad
\text{error on new data} = \sigma^2 \Big(1 + \frac{d}{n}\Big)
```

"Every free number makes the model *look* better by $\sigma^2 / n$ and makes it *worse* by the same amount." For $n = 8$: $d = 2$ gives 3 and 5,
$d = 4$ gives 2 and 6, $d = 8$ gives 0 and 8. These are the numbers of the table. (We chose the noise in the example so that it is exactly typical.
Random noise gives numbers around these.)

**Why it is true.** Look at one group. It has $m = n / d$ points and one true value, and the model stores the average of its $m$ measurements.

1. *The stored number is a little off.* An average of $m$ noisy values has the variance $\sigma^2 / m$
   ([Adding random quantities](../expectation/README.md#adding-random-quantities)).
2. *New data.* A new measurement has its own noise with the variance $\sigma^2$. The error of the stored number has the variance $\sigma^2 / m$. The
   two are independent, so the variances add: $\sigma^2 (1 + 1/m)$. (Both are 0 on average, so this variance is the average squared error.)
3. *Seen data.* The average was made from these very points, so they sit closer to it than to the truth. Their squared distances add up to only
   $(m - 1) \sigma^2$ on average ([N or N minus 1](../expectation/README.md#n-or-n-minus-1)). Per point that is $\sigma^2 (1 - 1/m)$.
4. $1/m = d/n$. That gives both formulas.

The same formulas hold for a straight line and for other [least-squares](../eigen_svd/README.md#least-squares) fits with $d$ coefficients, if the new
points have the same x values. We don't prove that here, but the check program confirms it. For a neural network, $d$ is *not* simply the number of
weights: very large networks can work well with more weights than data. But two things stay true: the error on seen data is too optimistic, and more
data makes the difference smaller.

The formulas also show two ways out: **more data** (a larger $n$) or **less freedom** (a smaller $d$: a smaller model, or
[Regularisation](../optimization/README.md#regularisation) such as weight decay, dropout and early stopping).

![Error on seen and on new data against the size of the model, and the score of the best of many useless models](images/honest_test.svg)

**What to look at:** on the left, the blue curve always falls and never warns you. The orange one falls and then rises again; its lowest point is the
model that you want. On the right, the winner among many useless models looks better and better, above all when there are few questions.

**Three sets for three jobs.**

| Set | Its job | How often you use it |
|---|---|---|
| training set | fit the weights | all the time |
| validation set | choose: the size of the model, the prompt, the threshold, when to stop | often |
| test set | give one honest number for the report | once |

Why is the validation set not enough for the report? Because *choosing uses it up*. Two models guess on two yes/no questions. Each one gets 1 of 2
right on average. There are 16 equally likely results. Keep the better model each time: the better score is 0 in 1 case, 1 in 8 cases and 2 in 7
cases. Its average is $(8 + 14) / 16 = 1.375$ of 2. That is 69% for a model that only guesses.

In general, the best of several scores is never lower than each single one. So its average is never lower than each single average, and with noise it
is higher. With 20 useless models and 100 questions the winner shows 59% on average. On *new* questions it is an ordinary guesser again. (The
[winner's curse](../statistics/README.md#samples-that-lie) is the same effect.) `./run metrics/honest_test --models 100 --questions 30` lets you try
it.

With little data, use **cross-validation**: cut the data into five parts, train on four, test on the fifth, and rotate. Every example is tested once,
by a model that has never seen it.

**The test must look like reality.** A model learns only what occurs in its data. Show our model nothing but the sizes 1 to 4, and it learns "about 11
ms". A validation set with sizes from 1 to 4 agrees. At 7 KB the truth is 20 ms, and no score has warned you. This is **extrapolation**: using a model
outside the range that it was trained on. So split the data in the same way in which the future will differ:

| What can go wrong | How to split |
|---|---|
| the future is different: thieves change their methods | learn from the past, test on the weeks after it |
| new users and new documents are different | all examples of one user or document stay on the same side |
| people say the same thing in other words | test with wordings that no training example used |
| the test text is already in the training data | search for shared n-grams and remove the copies |

Back to the question. The 29% belongs in the report. The other 70 points are text that the model knows by heart. And even 29% is too high: the end of
this story repeats whole sentences from its beginning. Leave
[these copies](https://github.com/aman1117/ml/blob/main/evals/README.md#12-contamination-and-leakage) out of the test, and the model is right 24% of
the time.

**Good number, bad system.**

| Number | How it fools you |
|---|---|
| 100% on training data | A table of all known answers reaches it, like the model with 8 numbers. |
| 100% on validation data | The questions were made from the same templates as the training data. A tool router of the `ml` repo has 100% there, and 93% on a test in which half of the wordings are new. |
| a high test score | The test was used 50 times to choose. Or a clue contains the future: "number of complaints about this card" already counts the complaint about *this* payment. |

**Careful.** *"We never trained on the validation set, so its score is honest."* You used it to choose. Choosing is learning, too.

**Your turn.** A model with 20 free numbers is able to describe the truth. It learns from 100 points, and the noise has the variance 9. (a) Which
errors do you expect on seen and on new data? (b) A colleague reports only the first one. By which factor is he too optimistic? (c) How many points do
you need so that the error on new data is only 1% above the noise?

<details><summary>Answer</summary>

(a) $9 \cdot (1 - 0.2) = 7.2$ and $9 \cdot (1 + 0.2) = 10.8$. (b) $10.8 / 7.2 = 1.5$. (c) $d / n = 0.01$, so $n = 20 / 0.01 = 2{,}000$ points.

</details>

**Where it is used.**
[evals: 99% on known text, 29% on new text](https://github.com/aman1117/ml/blob/main/evals/README.md#1-why-evals-are-the-job) ·
[mlp: training loss and validation loss separate](https://github.com/aman1117/ml/blob/main/mlp/README.md#9-overfitting-and-underfitting) ·
[agents: a perfect validation score that means nothing](https://github.com/aman1117/ml/blob/main/agents/README.md#5-a-learned-piece-the-tool-router) ·
[cnn: trained on the left half, tested on the right half](https://github.com/aman1117/ml/blob/main/cnn/README.md#14-translation-equivariance-vs-invariance-the-key-insight) ·
[fraud detection: clues that already know the answer](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#62-point-in-time-correct-training-data-and-the-bias-of-late-labels)

---

## Ratings from comparisons

**The question.** People see two answers side by side and click on the better one. Model A beat model B in 3 of 4 comparisons. B beat C in 2 of 3. A
and C were never compared. How often would people prefer A to C? Guess a percentage.

**Small example.** Give every model a **strength**, so that wins and losses are in the ratio of the strengths. Start with C = 1.

- B beats C in 2 of 3 comparisons: 2 wins for each loss. So B is twice as strong: 2.
- A beats B in 3 of 4: 3 wins for each loss. So A is three times as strong as B: 6.

A against C is $6 : 1$. A should win $6 / 7 = 86$ percent, although the two never met. The known pairs fit as well: $6 / (6 + 2) = 75$ percent and
$2 / (2 + 1) = 67$ percent.

**In symbols.** Let $s_A$ and $s_B$ be the strengths. It is more convenient to use their logarithms, the **ratings** $r = \ln s$, because then only a
difference counts:

```math
P(A \text{ beats } B) = \frac{s_A}{s_A + s_B} = \frac{1}{1 + e^{-(r_A - r_B)}} = \sigma(r_A - r_B)
```

"The chance to win is the [sigmoid](../functions/README.md#s-curves-and-non-linearity) of the difference between the ratings." This is the
**Bradley–Terry model**. (Divide the top and the bottom of the first fraction by $s_A$, and use $s_B / s_A = e^{-(r_A - r_B)}$.) Here
$r_A = \ln 6 = 1.79$, $r_B = \ln 2 = 0.69$ and $r_C = \ln 1 = 0$. For A against B: $\sigma(1.79 - 0.69) = \sigma(1.10) = 0.75$. Papers write
$y_w \succ y_l$ for "answer $y_w$ is preferred to $y_l$", with w for the winner and l for the loser.

**Elo ratings**, known from chess and named after Arpad Elo, are the same model in another unit: 400 points are odds of 10 to 1, that is 10 wins for
each loss. After every game both ratings move:

```math
P(A \text{ beats } B) = \frac{1}{1 + 10^{-(R_A - R_B)/400}}
\qquad\qquad
R_A \leftarrow R_A + K \cdot \big(\text{result} - P(A \text{ beats } B)\big)
```

"The new rating is the old one plus $K$ times the surprise." The result is 1 for a win, 0 for a loss and ½ for a draw. $K$ is the size of a step; in
chess it is 40 for new players and 10 for the strongest. Take $K = 32$ and the ratings 1600 and 1500. The favourite wins with probability 0.64. If he
wins, he gets $32 \cdot 0.36 = 11.5$ points. If he loses, he loses $32 \cdot 0.64 = 20.5$. The other player gets the opposite.

| Difference in points | 0 | 100 | 200 | 400 | 800 |
|---|---|---|---|---|---|
| Chance to win | 50% | 64% | 76% | 91% | 99% |

![The S-curve of the chance to win with three pairs, and three Elo ratings over 600 games](images/ratings.svg)

**What to look at:** on the left, A against B is 191 points and B against C 120. Added up, 311 points mean 86%. On the right, all three start at 1500.
The games pull the ratings to the dashed lines, where the predicted chances are right. They never stand still.

**Why it is true.**

1. *Along a chain, odds multiply and ratings add.* The odds of A against B are $s_A / s_B$. And
   $\frac{s_A}{s_B} \cdot \frac{s_B}{s_C} = \frac{s_A}{s_C}$, here $3 \cdot 2 = 6$. A logarithm turns the product into a sum: $1.10 + 0.69 = 1.79$.
2. *There is no zero.* Make all strengths five times as large, and every fraction stays the same. In ratings: add the same number to all of them, and
   nothing changes. So 1500 is only a place to start.
3. *The update makes the results more probable.* Good ratings are those that make the observed games as probable as possible
   ([Maximum likelihood](../statistics/README.md#maximum-likelihood)). Let $z = r_A - r_B$. After a win we want $\ln \sigma(z)$ to grow, and its slope
   is $1 - \sigma(z)$. After a loss we want $\ln (1 - \sigma(z))$ to grow, and its slope is $0 - \sigma(z)$. Both times the slope is "result minus
   chance" ([Slopes of sigmoid, tanh, exp and log](../derivatives/README.md#slopes-of-sigmoid-tanh-exp-and-log)). So Elo takes a small step uphill
   after every game.
4. *It moves to the right place.* If A really wins the share $q$ of its games against B, its average change per game is $K (q - P)$. If A is rated too
   low, then $P < q$ and the rating rises. If it is too high, the rating falls. The average change is 0 only when the predicted chance is the real
   one.

**Good number, bad system.**

- *Rock, paper, scissors.* A always beats B, B always beats C, and C always beats A. Everybody wins half of the games, so all three get the same
  rating. The model predicts 50% for each pair and is wrong for each of them. One number per player can't describe a circle.
- *The voters decide what "good" means.* If people, or a judge model, like long and confident answers, a model gains points by talking more, even if
  it is wrong more often. A rating measures preference, not truth.
- *A better rating without getting better.* Add ten bad models that everybody beats, and the ratings of the old ones rise. Never compare ratings from
  two different groups of players.

**Careful.** *"A has 1600 points and B has 800, so A is twice as good."* No. Only the difference counts, and 800 points are odds of 100 to 1. With
2600 and 1800 points it would be exactly the same.

**Your turn.** (a) A reward model gives two answers the ratings 2.0 and 0.5. How often should people prefer the first one? (b) In chess, a player with
1400 points beats one with 1600. $K$ is 20. How many points does he get?

<details><summary>Answer</summary>

(a) $\sigma(1.5) = 1 / (1 + e^{-1.5}) = 1 / 1.223 = 0.82$. (b) His chance was $1 / (1 + 10^{200/400}) = 1 / (1 + 3.16) = 0.24$. He gets
$20 \cdot (1 - 0.24) = 15.2$ points.

</details>

**Where it is used.**
[finetuning: a reward model learns from "this answer is better"](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo) ·
[finetuning: the same model without a separate reward](https://github.com/aman1117/ml/blob/main/finetuning/README.md#10-dpo-derivation-implementation-and-how-it-fails) ·
[evals: people compare answers](https://github.com/aman1117/ml/blob/main/evals/README.md#2-kinds-of-evals)

---

## Common mistakes

| Wrong idea | Why it is wrong | Right idea |
|---|---|---|
| "The model is right in 99.7% of all cases." | With 0.3% fraud, "never fraud" reaches the same. | Show precision and recall next to a lazy baseline. |
| "Recall 75%: three of four alarms are real." | That would be the precision. | Say "of the real cases" or "of the alarms". |
| "The threshold is 0.5." | Only if both mistakes cost the same. | Price of a false alarm / both prices together. |
| "The AUC rose, so we lose less money." | It sees only the order. | Check the cost at your threshold, and the calibration. |
| "It said 90% and was wrong, so it lies." | One case proves nothing. | Collect many cases with 90% and count. |
| "Recall@5 is equal, so both searches are equal." | One has the good results at the top. | Look at MRR or nDCG as well. |
| "They agree in 90% of the cases." | Two lazy raters do that, too. | Kappa: agreement beyond luck. |
| "The training error is 0. Done." | Learning by heart gives 0, too. | Test on data that the model has never seen. |
| "We tried 50 prompts, and the best one has 71%." | It is the luckiest of 50. | Test the winner once on new questions. |
| "1600 points are twice as good as 800." | A rating has no zero. | Only differences count. |

## Mixed practice

These problems are not sorted by lesson. Deciding which idea you need is half of the work. For new numbers and a spaced schedule use
`./run review/today` ([how it works](../review/README.md)).

**1.** *(Finish the last step.)* An alert rang 40 times, and 30 of the alarms were real. In the same months there were 50 real problems. The precision
is $30 / 40 = 75$ percent. So the recall is … .

<details><summary>Answer</summary>

$30 / 50 = 60$ percent. Check with the ratio: $0.75 / 0.60 = 50 / 40$.

</details>

**2.** *(Finish the last two steps.)* Two frauds have the scores 0.9 and 0.4, two good payments have 0.7 and 0.2. That makes $2 \cdot 2 = 4$ pairs. In
the right order are … of them. So the AUC is … .

<details><summary>Answer</summary>

0.9 beats 0.7 and 0.2, and 0.4 beats only 0.2. That is 3 of 4 pairs, so the AUC is 0.75.

</details>

**3.** You try 100 prompts on 100 validation questions. In truth all prompts are equally good: 50%. The best one gets 63 of 100. What do you expect
from it on 100 new questions? And what would the best one have shown with 1,000 validation questions?

<details><summary>Answer</summary>

About 50. The 13 points were luck: with 100 tries the best score is 62.5% on average. With 1,000 questions the best of 100 shows only about 54%. More
questions make the winner more honest.

</details>

**4.** *(Needs [Bayes' rule with counts](../probability/README.md#bayes-rule-with-counts).)* 0.1% of all posts break the rules. A classifier finds 95%
of them, and its false alarm rate is 0.1%. What is its precision? Which false alarm rate do you need so that 99% of the automatic removals are right?

<details><summary>Answer</summary>

Take 100,000 posts: 100 are bad, and 95 are found. Of the 99,900 good ones 0.1% are flagged: 100. So the precision is $95 / 195 = 49$ percent. For
99%, only 1 of 96 flags may be wrong. That is 1 false alarm for 99,900 good posts: about 1 in 100,000, or 0.001%.

</details>

**5.** Search A has an MRR of 0.80 and a recall@5 of 0.60. Search B has an MRR of 0.65 and a recall@5 of 0.85. Which one do you take (a) for a search
box where people click on one result, (b) for an assistant that must combine two sources and reads the top five?

<details><summary>Answer</summary>

(a) A: the first good result stands higher. (b) B: the assistant needs *all* sources in its prompt, and the order inside the five matters less.

</details>

**6.** 100 predictions in three groups: 50 with the average score 0.9, and 40 of them are right. 30 with 0.6, and 18 are right. 20 with 0.3, and 8 are
right. What is the ECE? Would you see the problem if you compared only the overall averages?

<details><summary>Answer</summary>

The shares are 0.8, 0.6 and 0.4, so the gaps are 0.1, 0 and 0.1. ECE = $0.5 \cdot 0.1 + 0.3 \cdot 0 + 0.2 \cdot 0.1 = 0.07$. Overall the model said
$0.45 + 0.18 + 0.06 = 0.69$ on average, and 66 of 100 are right. That gap is only 0.03, because the first group promises too much and the last one too
little.

</details>

**7.** A shop sells software for 60 dollars and keeps 90% of the price as profit. So a blocked good sale costs it 54 dollars, and a missed fraud 21
dollars: the other 6 and the fee of 15. From which probability of fraud on should it block?

<details><summary>Answer</summary>

$54 / (54 + 21) = 0.72$. The shop with a small margin blocks from 0.16 on. Here a lost sale hurts more, and a stolen copy costs almost nothing. So this
shop blocks less.

</details>

**8.** *(Needs [The standard error](../averages_tails/README.md#the-standard-error).)* Classifier X is right in 90% of 400 test cases. Classifier Y is
right in 92% of 400 *other* cases. Is Y better?

<details><summary>Answer</summary>

You can't say. The standard errors are $\sqrt{0.9 \cdot 0.1 / 400} = 0.015$ and $\sqrt{0.92 \cdot 0.08 / 400} = 0.014$, that is 1.5 and 1.4 percentage
points. The difference has the standard error $\sqrt{1.5^2 + 1.4^2} = 2.0$ points. So the 2 points are one standard error: luck does that often. Test
both on the *same* questions, and on more of them.

</details>

**9.** People prefer model A to B in 4 of 5 comparisons and B to C in 3 of 4. What does the Bradley–Terry model predict for A against C? How many Elo
points is that?

<details><summary>Answer</summary>

The odds are $4 : 1$ and $3 : 1$, so A against C has $12 : 1$. A wins $12 / 13 = 92$ percent. In points: $400 \cdot \log_{10} 12 = 432$.

</details>

**10.** A vector index returns 10 neighbours for each of 200 test queries. An exact search says that 1,900 of these 2,000 are true nearest neighbours.
What is recall@10, and what is the precision? A colleague says: "95%, so the answers of our assistant are 95% right." What do you reply?

<details><summary>Answer</summary>

Both are 95%, because 10 are returned and 10 are true. But this compares the index only with an exact search over the same vectors. It says nothing
about whether the ten nearest texts *answer* the question. For that you need questions with known evidence.

</details>

**11.** *(Explain it.)* A colleague says: "Our new model has 100% on the validation set. We can ship it." Answer in three sentences.

<details><summary>One possible answer</summary>

A score of 100% usually means that the validation questions are too similar to the training data, or that some of them are copies. Before we believe
it, we need a test set that looks like the real requests: other wordings, new users, later weeks. And that score must come from questions that we
never used to choose anything.

</details>

## Interview check

Answer out loud before you open the answer.

<details><summary>1. What are precision and recall? When is each of them 100% in a useless system?</summary>

Precision is the share of the flags that is right. Recall is the share of the real cases that was flagged. Flag everything, and the recall is 100%.
Flag only the one case that you are most sure of, and the precision is 100%. So you always need both, or one of them at a fixed value of the other.

</details>

<details><summary>2. Fraud is 0.3% of all payments, and your model has an AUC of 0.95. What do you ask before you switch it on?</summary>

What is the precision at the threshold that we will use? AUC doesn't know how rare fraud is. What do the two mistakes cost, so that we can calculate
the threshold? Are the scores calibrated, also for each kind of customer? Were training and test data split by time, and are the labels of the test
period complete?

</details>

<details><summary>3. Explain AUC without a curve.</summary>

Take one random fraud and one random good payment. AUC is the chance that the fraud has the higher score. 0.5 is guessing and 1 is a perfect order. It
says nothing about the threshold or about the numbers themselves, because only the order counts.

</details>

<details><summary>4. How do you choose a threshold?</summary>

From the prices. Act if the probability is above the cost of a false alarm divided by the sum of both costs. With 12 and 63 dollars that is 0.16. This
needs calibrated scores. If I can't name prices, I fix the thing that must not happen, for example "at most 1 in 100 removals is wrong", and take the
threshold that reaches it on fresh labelled data.

</details>

<details><summary>5. What does "calibrated" mean, and when do you need it?</summary>

Among all cases with a score of 0.7, about 70% really happen. You need it whenever the number itself is used: expected costs, prices, "answer or say I
don't know", or adding scores of several models. You don't need it if only the order counts. To repair it, fit a temperature or a rising staircase on
data that the model was not trained on.

</details>

<details><summary>6. How do you evaluate the search step of an assistant that answers from documents?</summary>

Collect questions and mark the passages that contain the evidence. The main number is recall@k with the k that fits into the prompt, because the model
can't use what it doesn't get. nDCG or MRR show whether the evidence is near the top. For an approximate index, also compare its top 10 with an exact
search. Report error bars: with 57 questions, one question is almost 2 points.

</details>

<details><summary>7. Your language model grades answers. How do you know that the grades are any good?</summary>

A person grades a sample as well, and I compute kappa, not the raw agreement: a judge who always says "good" can agree in 90% of the cases. I also
look for habits: does it prefer the first answer or the longer one? With a few dozen answers the error bar of kappa is wide, so I collect at least a
hundred.

</details>

<details><summary>8. The new ranking model is better offline, and the users like it less. Name three possible reasons.</summary>

A clue contained the future or was computed differently in production. The offline data come from the old system, so they reward imitating it. The
number measured the wrong thing: AUC looks at the order, but the product adds up several predictions, and these are no longer calibrated.

</details>

<details><summary>9. Why do you need a validation set and also a test set?</summary>

I use the validation set to choose. The best of many noisy scores is too high, even if all candidates are equally good. So its score is not honest any
more. The test set is used once, for the final candidate.

</details>

<details><summary>10. People only tell you which of two answers is better. How do you get a ranking of ten models?</summary>

With the Bradley–Terry model or Elo. Every model gets a rating, and the chance to win is the sigmoid of the difference. Choose the ratings that make
the observed votes most probable. Not every pair has to meet, because the odds multiply along a chain. The result is a preference of these voters, it
has no zero, and it fails if A beats B, B beats C and C beats A.

</details>

## Resources

- [MLU-Explain: ROC and AUC](https://mlu-explain.github.io/roc-auc/): move the threshold yourself and watch the curve grow.
- [StatQuest: ROC and AUC, Clearly Explained!](https://www.youtube.com/watch?v=4jRBRDbJemM): the same idea as a video, with a small example.
- [scikit-learn: Probability calibration](https://scikit-learn.org/stable/modules/calibration.html): reliability diagrams, Platt scaling and isotonic
  regression, with pictures for real models.
- [Guo et al. (2017): On Calibration of Modern Neural Networks](https://arxiv.org/abs/1706.04599): why networks became too sure of themselves, and how
  far one temperature gets you.
- [Chatbot Arena: from Elo to Bradley–Terry](https://lmsys.org/blog/2023-12-07-leaderboard/): how 130,000 votes became a ranking of language models.
- Next in this repo: [Information](../information/README.md) for the loss of a language model, and [Deciding from data](../inference/README.md) for
  "is this difference real?".
