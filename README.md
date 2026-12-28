# The maths behind machine learning and system design

This is a book you can run. It explains every piece of mathematics that is used in two other repos,
[ml](https://github.com/aman1117/ml) (deep learning and LLMs from scratch) and
[system-design](https://github.com/aman1117/system-design) (system design from scratch), starting from school maths.

Every lesson answers one real question from those repos. It starts with numbers small enough to check by hand, then gives the formula in
words and symbols, then says **why it is true**, and links to the exact places where it is used. Every figure is drawn and every number is
checked by a small C++ program next to the text.

> **Example.** *Why do the starting weights of a neural network have a "standard deviation"?* Because a neuron adds many random numbers, and
> the standard deviation is the measure of size that follows a simple rule when things are added.
> [Standard deviation](expectation/README.md#standard-deviation) proves what it guarantees, [Adding random quantities](expectation/README.md#adding-random-quantities) proves the rule, and
> [mlp: Initialization](https://github.com/aman1117/ml/blob/main/mlp/README.md#initialization) uses it.

## Three ways to use this book

**1. You are stuck on a formula in one of the other repos.** Look up the section you are reading:

- [Where the maths is used: ml](where_used/ml.md)
- [Where the maths is used: system-design](where_used/system-design.md), [interviews, papers and case studies](where_used/interviews.md)
- [Every symbol](SYMBOLS.md): what it means and how to say it

**2. You want the most useful part first.** We went through both repos and wrote down every single use of mathematics: 8,168 uses in 1,553
sections. The [core route](#the-core-route) has the 36 lessons (of 262) that cover 43% of them.

**3. You want to understand all of it.** Go through the modules below in order. Each one names what you need before.

## The core route

The whole book is long: about 426,000 words. You don't have to read all of it. These 36 lessons are 9% of the text and explain 43% of all the
maths that we found in the two repos. In the modules they have a ★.

| Module | Lessons |
|---|---|
| Reading maths | 1. [Sums and products](notation/README.md#sums-and-products)<br>2. [Max, min and argmax](notation/README.md#max-min-and-argmax)<br>3. [Percent and percentage points](notation/README.md#percent-and-percentage-points)<br>4. [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| Units, rates and estimates | 5. [Units and conversions](units/README.md#units-and-conversions)<br>6. [Rates: amount, time and rate](units/README.md#rates-amount-time-and-rate)<br>7. [Ratios and amplification](units/README.md#ratios-and-amplification)<br>8. [Peaks, averages and headroom](units/README.md#peaks-averages-and-headroom)<br>9. [Cost models](units/README.md#cost-models)<br>10. [Rounding, significant digits and error](units/README.md#rounding-significant-digits-and-error) |
| Functions and their shapes | 11. [What a function is](functions/README.md#what-a-function-is)<br>12. [Straight lines](functions/README.md#straight-lines)<br>13. [Inverse proportion](functions/README.md#inverse-proportion)<br>14. [Quadratic and power-law growth](functions/README.md#quadratic-and-power-law-growth)<br>15. [Floor, ceiling and rounding](functions/README.md#floor-ceiling-and-rounding)<br>16. [Minimum, maximum and clamping](functions/README.md#minimum-maximum-and-clamping)<br>17. [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| Exponents and logarithms | 18. [Exponents](exponents_logs/README.md#exponents)<br>19. [Logarithms](exponents_logs/README.md#logarithms) |
| Sequences and sums | 20. [Monotone sequences and limits](sequences_sums/README.md#monotone-sequences-and-limits) |
| Counting | 21. [Multiply choices, add cases](counting/README.md#multiply-choices-add-cases)<br>22. [The pigeonhole principle](counting/README.md#the-pigeonhole-principle) |
| Logic and proof | 23. [Bounds](logic_proof/README.md#bounds) |
| Sets, orders and merging | 24. [Sets and their operations](sets_orders/README.md#sets-and-their-operations)<br>25. [Total orders](sets_orders/README.md#total-orders)<br>26. [Commutative, associative, idempotent](sets_orders/README.md#commutative-associative-idempotent) |
| Whole numbers and remainders | 27. [Remainders and modular arithmetic](number_theory/README.md#remainders-and-modular-arithmetic) |
| Probability | 28. [Not, or, and](probability/README.md#not-or-and)<br>29. [Independence and when it fails](probability/README.md#independence-and-when-it-fails) |
| Averages and spread | 30. [Expected value](expectation/README.md#expected-value) |
| Distributions | 31. [Uniform](distributions/README.md#uniform) |
| Many repetitions: averages and tails | 32. [The standard error](averages_tails/README.md#the-standard-error) |
| Queues | 33. [Load, service time and utilisation](queueing/README.md#load-service-time-and-utilisation)<br>34. [Little's law](queueing/README.md#littles-law) |
| Describing data | 35. [Mean and median](statistics/README.md#mean-and-median)<br>36. [Percentiles](statistics/README.md#percentiles) |

**How long does it take?** About 39,000 words. With pen and paper, at 100 words per minute, that is six and a half hours: one lesson of about ten
minutes on 36 days. The practice comes on top.

Practise only what you have read. After lesson 5:

```bash
./run review/today --core 5      # mixed problems from the lessons 1 to 5
```

## Modules

### Language and numbers

| Module | What it is about | Lessons |
|---|---|---|
| [Reading maths](notation/README.md) | Read any formula aloud: $\Sigma$, subscripts, argmax, percent, powers of ten. | 7 |
| [Units, rates and estimates](units/README.md) | Rates, units, cost models and back-of-the-envelope estimates. | 8 |
| [Functions and their shapes](functions/README.md) | Straight lines, inverse proportion, rounding, clamping, S-curves, weighted averages. | 9 |
| [Exponents and logarithms](exponents_logs/README.md) | Growth, decay, logarithms, log scales, softmax. | 8 |
| [Sequences and sums](sequences_sums/README.md) | $1 + 2 + \dots + n$, geometric and harmonic sums, recurrences, running totals. | 6 |
| [Counting](counting/README.md) | How many ways, how many pairs, why two majorities always meet. | 7 |

### Discrete structures

| Module | What it is about | Lessons |
|---|---|---|
| [Logic and proof](logic_proof/README.md) | If-then, for all, induction, invariants, bounds, and what a test can't prove. | 8 |
| [Sets, orders and merging](sets_orders/README.md) | Sets, sorting keys, happens-before, idempotence, merges that always agree. | 7 |
| [Graphs](graphs/README.md) | Trees, cycles and deadlocks, critical paths, shortest paths, state machines. | 6 |
| [How fast is it? Counting work](complexity/README.md) | Big-O, halving, amortized cost, greedy choices, limits of parallel speed-up. | 8 |
| [Whole numbers and remainders](number_theory/README.md) | Remainders, bits, XOR, primes, hash functions, public keys, CRC. | 8 |

### Linear algebra

| Module | What it is about | Lessons |
|---|---|---|
| [Vectors](vectors/README.md) | Lists with a length and a direction: dot product, angle, projection. | 6 |
| [Matrices](matrices/README.md) | A matrix as a function, matrix products, shapes, rank, low-rank tricks. | 7 |
| [Inside a matrix: eigenvectors, SVD, least squares](eigen_svd/README.md) | What a matrix does again and again, its main directions, least squares. | 6 |
| [Error-correcting codes](coding/README.md) | Finite fields and Reed-Solomon: how lost data comes back. | 5 |

### Change

| Module | What it is about | Lessons |
|---|---|---|
| [Derivatives](derivatives/README.md) | Slopes, the chain rule, small-change shortcuts, minima. | 7 |
| [Integrals](integrals/README.md) | Areas, averages of functions, infinite tails. | 5 |
| [Gradients and backpropagation](backprop/README.md) | Gradients, many-path chain rule, the gradients of a neural network by hand. | 8 |
| [Optimization](optimization/README.md) | Step sizes, Adam, regularisation, starting weights, budgets. | 9 |

### Chance

| Module | What it is about | Lessons |
|---|---|---|
| [Probability](probability/README.md) | At least one, independence, Bayes with counts, birthdays, balls into bins. | 8 |
| [Averages and spread](expectation/README.md) | Averages, variance, standard deviation, and why they add up. | 10 |
| [Distributions](distributions/README.md) | Binomial, Poisson, exponential, normal, lognormal, Zipf, and the slowest of many. | 12 |
| [Many repetitions: averages and tails](averages_tails/README.md) | Why averages settle, error bars, and guarantees for rare events. | 6 |
| [Random numbers and simulation](randomness/README.md) | Seeds, shuffles, Monte Carlo, simulating a system. | 7 |
| [Processes that unfold in time](stochastic/README.md) | Arrivals, renewal cycles, random walks, Markov chains, feedback. | 7 |
| [Queues](queueing/README.md) | Utilisation, Little's law, why waiting explodes, rate limits, fairness. | 8 |
| [Reliability](reliability/README.md) | Nines, redundancy, error budgets, retries, durability. | 7 |

### Data

| Module | What it is about | Lessons |
|---|---|---|
| [Describing data](statistics/README.md) | Median and percentiles, misleading averages, confidence intervals, bootstrap. | 10 |
| [Deciding from data](inference/README.md) | p-values, sample size, A/B tests, cause or coincidence. | 9 |
| [Measuring predictions](metrics/README.md) | Precision, recall, ROC, calibration, ranking, honest evaluation. | 7 |
| [Information](information/README.md) | Bits of surprise, entropy, compression, cross-entropy, KL divergence. | 6 |

### Computers, space and decisions

| Module | What it is about | Lessons |
|---|---|---|
| [Numbers in a computer](numerics/README.md) | Floating point, rounding, overflow, quantisation. | 5 |
| [Hashing and approximate counting](sketches/README.md) | Consistent hashing, Bloom filters, Count-Min, HyperLogLog, MinHash. | 8 |
| [Geometry](geometry/README.md) | Angles, rotations, maps, space-filling curves, nearest neighbours. | 6 |
| [Signals, filters and control](signals/README.md) | Convolution, waves, Fourier, feedback control. | 5 |
| [Decisions](decisions/README.md) | Expected loss, break-even, trade-offs, bandits, auctions. | 6 |

### What needs what

An arrow means "read this first". The colours are the parts from above.

```mermaid
%%{init: {"themeVariables": {"fontSize": "19px"}, "flowchart": {"nodeSpacing": 14, "rankSpacing": 34, "padding": 6}}}%%
flowchart LR
    notation["Reading maths"]
    units["Units, rates,<br/>estimates"]
    functions["Functions"]
    exponents_logs["Exponents,<br/>logarithms"]
    sequences_sums["Sequences,<br/>sums"]
    counting["Counting"]
    logic_proof["Logic, proof"]
    sets_orders["Sets, orders"]
    graphs["Graphs"]
    complexity["Counting work"]
    number_theory["Remainders"]
    vectors["Vectors"]
    matrices["Matrices"]
    eigen_svd["Eigenvectors,<br/>SVD"]
    coding["Error-correcting<br/>codes"]
    derivatives["Derivatives"]
    integrals["Integrals"]
    backprop["Backpropagation"]
    optimization["Optimization"]
    probability["Probability"]
    expectation["Averages,<br/>spread"]
    distributions["Distributions"]
    averages_tails["Averages,<br/>tails"]
    randomness["Random numbers"]
    stochastic["Processes<br/>in time"]
    queueing["Queues"]
    reliability["Reliability"]
    statistics["Describing data"]
    inference["Deciding<br/>from data"]
    metrics["Measuring<br/>predictions"]
    information["Information"]
    numerics["Numbers in<br/>a computer"]
    sketches["Hashing,<br/>sketches"]
    geometry["Geometry"]
    signals["Signals"]
    decisions["Decisions"]
    notation --> units
    units --> functions
    functions --> exponents_logs
    exponents_logs --> sequences_sums
    exponents_logs --> counting
    counting --> logic_proof
    logic_proof --> sets_orders
    logic_proof --> graphs
    sequences_sums --> complexity
    exponents_logs --> number_theory
    notation --> vectors
    functions --> matrices
    vectors --> matrices
    matrices --> eigen_svd
    number_theory --> coding
    matrices --> coding
    exponents_logs --> derivatives
    derivatives --> integrals
    matrices --> backprop
    derivatives --> backprop
    backprop --> optimization
    expectation --> optimization
    counting --> probability
    probability --> expectation
    expectation --> distributions
    expectation --> averages_tails
    number_theory --> randomness
    distributions --> randomness
    averages_tails --> randomness
    distributions --> stochastic
    sequences_sums --> queueing
    expectation --> queueing
    distributions --> reliability
    averages_tails --> statistics
    distributions --> inference
    averages_tails --> inference
    expectation --> metrics
    expectation --> information
    number_theory --> numerics
    expectation --> sketches
    number_theory --> geometry
    vectors --> geometry
    geometry --> signals
    statistics --> decisions
    classDef p0 fill:#dbeafe,stroke:#64748b,color:#111
    class notation,units,functions,exponents_logs,sequences_sums,counting p0
    classDef p1 fill:#e0e7ff,stroke:#64748b,color:#111
    class logic_proof,sets_orders,graphs,complexity,number_theory p1
    classDef p2 fill:#fef3c7,stroke:#64748b,color:#111
    class vectors,matrices,eigen_svd,coding p2
    classDef p3 fill:#fde2e2,stroke:#64748b,color:#111
    class derivatives,integrals,backprop,optimization p3
    classDef p4 fill:#dcfce7,stroke:#64748b,color:#111
    class probability,expectation,distributions,averages_tails,randomness,stochastic,queueing,reliability p4
    classDef p5 fill:#cffafe,stroke:#64748b,color:#111
    class statistics,inference,metrics,information p5
    classDef p6 fill:#f3e8ff,stroke:#64748b,color:#111
    class numerics,sketches,geometry,signals,decisions p6
```

**What to look at:** two roads run through the book. One goes over vectors, matrices and derivatives to backpropagation: machine learning. The
other goes over counting and probability to averages, distributions and queues: system design. They meet in *Optimization*.

For machine learning the shortest way is: vectors, matrices, derivatives, backprop, expectation, optimization, information, metrics.
For system design: units, exponents_logs, counting, probability, expectation, distributions, queueing, reliability.

## How to learn from it

1. **One lesson a day** beats a module on Sunday. Do the *Your turn* with the page covered.
2. **Practise every day, mixed.** After a module, add it to your practice program:

   ```bash
   ./run review/today --read expectation     # "I have read this module"
   ./run review/today                        # ten problems, new numbers every time
   ```

   It brings problems back after days and weeks and mixes the modules. [How it works](review/README.md).
3. **Explain it** to somebody, in your own words.

The shape of the lessons and this plan come from research on learning mathematics. [METHOD.md](METHOD.md) shows the evidence, how strong it is, and
where it stops.

## Setup

You need a C++20 compiler and [CMake](https://cmake.org/download/) 3.20 or newer. Nothing else.

| System | Install |
|---|---|
| macOS | `xcode-select --install`, then `brew install cmake` |
| Debian, Ubuntu | `sudo apt install g++ cmake` (GCC 11 or newer; Clang 15 or newer works too) |
| Windows | [Visual Studio 2022](https://visualstudio.microsoft.com/) with "Desktop development with C++" (it includes CMake) |

```bash
git clone https://github.com/aman1117/math && cd math
./run expectation/dice_visual      # one program: folder/name (press Enter for the next step)
./run checks                       # check every formula and number in this book
./run checks queueing vectors      # just some modules
```

On Windows, use PowerShell and `.\run.ps1` instead of `./run`, with the same arguments. The links into the other repos are checked too if you
clone them next to this one.

## What is in a module

| File | What it is |
|---|---|
| `README.md` | The lessons, common mistakes, mixed practice, an interview check, resources. |
| `*_visual.cpp` | A walkthrough in your terminal, one step at a time. |
| other `*.cpp` | Small experiments. Change a number and see what happens. |
| `*_check.cpp` | Checks every formula and every number of the text: by hand, by listing all cases, or by simulation. |
| `problems.hpp` | Practice problems with new numbers every time. |
| `make_figures.cpp` → `images/` | Draws every picture from real computations. |

`common/` is the small library they share (random numbers, matrices, figures, ...). CI runs all checks on Linux, macOS and Windows after every change, and checks every
link and every formula.

**Text and code stay together.** The numbers of a text are typed a second time in its check program. So the docs check compares the two: every number
of a README (whole numbers below 100 are skipped) must also be in the check. If you change one side only, it fails. The numbers that no check contains yet
are listed in `tools/unchecked_numbers.txt`: years, steps in the middle of a calculation, and results quoted from the other repos.

**Code style.** `clang-format` with the rules of this repository, one statement per line. CI uses version 23.1.4; other versions may differ in small things:

```bash
clang-format -i $(git ls-files '*.cpp' '*.hpp')
```

Found a mistake, or a sentence that is hard to understand? Please [open an issue](https://github.com/aman1117/math/issues).
