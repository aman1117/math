# Every symbol

You are reading the [ml](https://github.com/aman1117/ml) or the [system-design](https://github.com/aman1117/system-design) repo and a sign stops you? Look it up here: how to say it, what it means,
and which lesson explains it. The tables list every mathematical sign that occurs in the Markdown files of the two repos. `./run notation/notation_check` compares them.

Three hints before you search:

- **One sign, many meanings.** A letter means what the text around it says. The tables show the meanings that really occur, each with a place where you can see it.
- **You can search this page** for a word ("lambda", "hat", "is in") or for the sign itself (λ, ∈, ≈).
- The first lessons of [Reading maths](notation/README.md) explain how the signs work together.

**Jump to:** [Formula to C++](#from-formula-to-c) · [Greek letters](#greek-letters) · [Latin letters](#latin-letters-with-several-meanings) · [Marks on a letter](#marks-on-a-letter) ·
[Calculating](#calculating) · [Named functions](#named-functions) · [Comparing](#comparing) · [Sets and logic](#sets-and-logic) · [Probability and statistics](#probability-and-statistics) ·
[Vectors and matrices](#vectors-and-matrices) · [Slopes and areas](#slopes-and-areas) · [Growth](#growth) · [Numbers and units](#numbers-and-units) · [Abbreviations](#abbreviations)

## From formula to C++

The most common formulas of both repos as code. `x` is a `std::vector<double>` with `n` elements. Maths counts from 1, C++ from 0.

| Formula | Say | C++ |
|---|---|---|
| $x_i$ | x i | `x[i]`; the first one, $x_1$, is `x[0]` |
| $W_{ij}$ | W i j | `W[i][j]` |
| $w \leftarrow w - g$ | w becomes w minus g | `w = w - g;` |
| $\sum_{i=1}^{n} x_i$ | the sum of x i, for i from 1 to n | `double s = 0; for (double v : x) s += v;` |
| $\prod_{i=1}^{n} x_i$ | the product of x i, for i from 1 to n | `double p = 1; for (double v : x) p *= v;` |
| $\frac{1}{n} \sum_i x_i$ | one over n times the sum of x i | `s / n`, never `1 / n * s`: for whole numbers `1 / n` is 0 |
| $\max_i x_i$ | the max over i of x i | `*std::max_element(x.begin(), x.end())` |
| $\arg\max_i x_i$ | the arg max over i of x i | `std::max_element(x.begin(), x.end()) - x.begin()` |
| $[h > 0]$ | 1 if h is above 0, else 0 | `h > 0 ? 1 : 0` |
| $x \in [a, b)$ | x is in the range from a, included, to b, not included | `a <= x && x < b` |
| $\lbrace x \in S : x > 3 \rbrace$ | all x in S with x above 3 | `for (int x : S) if (x > 3) out.insert(x);` |
| $\lvert S \rvert$ | the size of S | `S.size()` |
| $x^n$ | x to the n | `std::pow(x, n)`, never `x ^ n`: that is XOR |
| $\lceil a / b \rceil$ | a over b, rounded up | `(a + b - 1) / b` for positive whole numbers |
| $a \bmod b$ | a mod b | `a % b` if a is not negative |
| $a \oplus b$ | a XOR b | `a ^ b` |
| $x \cdot y$ (lists) | x dot y | `std::inner_product(x.begin(), x.end(), y.begin(), 0.0)` |
| $a \Vert b$ (texts) | a followed by b | `a + b` for two `std::string` |
| $4.7 \cdot 10^{-6}$ | 4.7 times ten to the minus six | `4.7e-6` |

Explained in [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations), [Sums and products](notation/README.md#sums-and-products), [Sets and intervals](notation/README.md#sets-and-intervals) and [Max, min and argmax](notation/README.md#max-min-and-argmax).

## Greek letters

Letters that are not here (for example ζ, ν, ξ, ω) are not used in the two repos.

| Letter | Say | Means | Where | Lesson |
|---|---|---|---|---|
| $\alpha$ | α, alpha | how steeply the popularity of keys falls: the key of rank $r$ gets the weight $1/r^\alpha$ | [caching 1](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget) | [Zipf, Pareto and the 80/20 rule](distributions/README.md#zipf-pareto-and-the-8020-rule) |
| $\alpha$ | α, alpha | the false alarms that a test may give, for example 5% | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change), [evals 7](https://github.com/aman1117/ml/blob/main/evals/README.md#many-comparisons) | [Errors, power and sample size](inference/README.md#errors-power-and-sample-size) |
| $\alpha$ | α, alpha | attention weight $\alpha_{tj}$: how much step $t$ looks at input $j$ | [attention 3](https://github.com/aman1117/ml/blob/main/attention/README.md#3-the-idea-of-attention) | [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| $\alpha$ | α, alpha | strength of a LoRA update, used as $\alpha / r$ | [finetuning 5](https://github.com/aman1117/ml/blob/main/finetuning/README.md#the-αr-scaling) | [Outer products and low-rank matrices](matrices/README.md#outer-products-and-low-rank-matrices) |
| $\alpha$ | α, alpha | waiting time for one message, next to β, the speed of the link | [distributed 7](https://github.com/aman1117/ml/blob/main/distributed/README.md#7-data-parallelism-and-the-ring-all-reduce) | [Rates: amount, time and rate](units/README.md#rates-amount-time-and-rate) |
| $\alpha$ | α, alpha | share of the guessed tokens that are accepted | [serving 7](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding) | [Sampling from a model](randomness/README.md#sampling-from-a-model) |
| $\alpha$ | α, alpha | largest relative error of a quantile sketch | [observability 5](https://github.com/aman1117/system-design/blob/main/observability/README.md#5-histograms-and-quantile-sketches) | [Quantile sketches](sketches/README.md#quantile-sketches) |
| $\alpha$ | α, alpha | correction constant $\alpha_m$ of HyperLogLog | [probabilistic 8](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog) | [Counting distinct things: HyperLogLog](sketches/README.md#counting-distinct-things-hyperloglog) |
| $\alpha$ | α, alpha | weight of one of two scores that are mixed | [interview 33, 6.4](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#64-hybrid-retrieval-fusion-and-reranking) | [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| $\alpha$ | α, alpha | share of clicks that the ad position $k$ gets, $\alpha_k$ | [interview 37, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#63-the-auction-gsp-vs-vcg-vs-first-price-reserves-and-quality) | [Games and auctions](decisions/README.md#games-and-auctions) |
| $\alpha$ | α, alpha | fixed bytes $\alpha_j$ of an error-correcting code | [blob_storage 6](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#6-local-reconstruction-codes-making-the-common-case-cheap) | [Finite fields](coding/README.md#finite-fields) |
| $\alpha$ | α, alpha | with β: two limits for the number of turns of a pair of numbers, α = 1 and β = 32 (YaRN) | [llama 3.4](https://github.com/aman1117/ml/blob/main/llama/README.md#34-frequencies-decay-and-context-extension) | [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| $\alpha$ | α, alpha | how fast the loss falls when a model gets more parameters, $N^{-\alpha}$ | [transformer 15](https://github.com/aman1117/ml/blob/main/transformer/README.md#15-from-this-folder-to-chatgpt-why-this-matters-for-an-ai-engineer) | [Quadratic and power-law growth](functions/README.md#quadratic-and-power-law-growth) |
| $\alpha$ | α, alpha | above 1: a search graph keeps more long shortcuts (DiskANN) | [interview 33, 6.1](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#61-the-ann-index-hnsw-vs-ivf-pq-vs-diskann-with-memory-math) | [Nearest neighbours](geometry/README.md#nearest-neighbours) |
| $\beta$ | β, beta | the misses that a test may have; $1 - \beta$ is its power | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Errors, power and sample size](inference/README.md#errors-power-and-sample-size) |
| $\beta$ | β, beta | memory of a running average in Adam, $\beta_1$ and $\beta_2$ | [mlp 7](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) | [Momentum and Adam](optimization/README.md#momentum-and-adam) |
| $\beta$ | β, beta | learned shift after a normalisation, next to γ | [transformer 5](https://github.com/aman1117/ml/blob/main/transformer/README.md#layernorm), [llama 2](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm) | [Standardising](expectation/README.md#standardising) |
| $\beta$ | β, beta | how strongly a fine-tuned model is held near the old one | [finetuning 9](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo) | [Kullback-Leibler divergence](information/README.md#kullback-leibler-divergence) |
| $\beta$ | β, beta | one over the temperature, $\beta = 1/T$ | [evals 10](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $\beta$ | β, beta | speed of a link in bytes per second, next to α | [distributed 7](https://github.com/aman1117/ml/blob/main/distributed/README.md#7-data-parallelism-and-the-ring-all-reduce) | [Rates: amount, time and rate](units/README.md#rates-amount-time-and-rate) |
| $\beta$ | β, beta | how early a cached value is refreshed | [caching 9](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) | [Exponential: waiting without memory](distributions/README.md#exponential-waiting-without-memory) |
| $\beta$ | β, beta | spare servers: $\beta \sqrt{a}$ more than the load $a$ | [estimation 7](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins) | [Many servers and pooling](queueing/README.md#many-servers-and-pooling) |
| $\beta$ | β, beta | weight of the quality of an ad in an auction | [interview 37, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#63-the-auction-gsp-vs-vcg-vs-first-price-reserves-and-quality) | [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| $\gamma$ | γ, gamma | learned scale after a normalisation | [transformer 5](https://github.com/aman1117/ml/blob/main/transformer/README.md#layernorm), [llama 2](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm) | [Standardising](expectation/README.md#standardising) |
| $\gamma$ | γ, gamma | number of tokens that are guessed at once | [serving 7](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding) | [Geometric sums](sequences_sums/README.md#geometric-sums) |
| $\gamma$ | γ, gamma | ratio between two neighbouring bucket borders | [observability 5](https://github.com/aman1117/system-design/blob/main/observability/README.md#5-histograms-and-quantile-sketches) | [Quantile sketches](sketches/README.md#quantile-sketches) |
| $\gamma$ | γ, gamma | Euler's constant, 0.577 | [caching 9](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) | [Harmonic sums](sequences_sums/README.md#harmonic-sums) |
| $\gamma$ | γ, gamma | weight of the chance that a user hides an ad | [interview 37, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#63-the-auction-gsp-vs-vcg-vs-first-price-reserves-and-quality) | [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| $\delta$ | δ, delta | smallest effect that an experiment should see | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Errors, power and sample size](inference/README.md#errors-power-and-sample-size) |
| $\delta$ | δ, delta | $\delta_{ij}$, the Kronecker delta: 1 if $i = j$, else 0 | [attention 7](https://github.com/aman1117/ml/blob/main/attention/README.md#7-the-backward-pass-of-attention) | [Sums and products](notation/README.md#sums-and-products) |
| $\delta$ | δ, delta | time to calculate a cached value again | [caching 9](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate) | [Little's law](queueing/README.md#littles-law) |
| $\delta$ | δ, delta | how often the error of a sketch may be larger than promised | [probabilistic 6](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch) | [Counting frequencies: Count-Min and heavy hitters](sketches/README.md#counting-frequencies-count-min-and-heavy-hitters) |
| $\delta$ | δ, delta | how much a clock may run too fast or too slow, $1 \pm \delta$ | [consensus 20](https://github.com/aman1117/system-design/blob/main/consensus/README.md#20-exercises) | [Rounding, significant digits and error](units/README.md#rounding-significant-digits-and-error) |
| $\delta$ | δ, delta | a small change of a number | [autograd 4](https://github.com/aman1117/ml/blob/main/autograd/README.md#4-a-value-used-twice-adds-its-gradients) | [The derivative](derivatives/README.md#the-derivative) |
| $\Delta$ | Δ, capital delta | a change: $\Delta W$ is $W$ after minus $W$ before. $\Delta W$ is one thing, not a product | [finetuning 5](https://github.com/aman1117/ml/blob/main/finetuning/README.md#5-lora-the-low-rank-update) | [Differences and running totals](sequences_sums/README.md#differences-and-running-totals) |
| $\Delta$ | Δ, capital delta | a length of time: between two polls, or the delay of a pipeline, $\Delta_{\text{lag}}$ | [api_design 6](https://github.com/aman1117/system-design/blob/main/api_design/README.md#6-long-running-operations-202-an-operation-resource-and-polling), [interview 29, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#63-feature-store-onlineoffline-consistency-and-point-in-time-correct-joins) | [The average of a function](integrals/README.md#the-average-of-a-function) |
| $\Delta$ | Δ, capital delta | learned step size $\Delta_t$ of a state-space model | [lstm 11](https://github.com/aman1117/ml/blob/main/lstm/README.md#11-from-lstms-to-llms-why-this-matters-for-an-ai-engineer) | [Exponential decay and half-life](exponents_logs/README.md#exponential-decay-and-half-life) |
| $\varepsilon$, $\epsilon$ | ε, epsilon (two shapes of one letter) | a tiny number that prevents a division by zero | [llama 2](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm), [mlp 7](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) | [Overflow, underflow and safe formulas](numerics/README.md#overflow-underflow-and-safe-formulas) |
| $\varepsilon$, $\epsilon$ | ε, epsilon (two shapes of one letter) | a small step for checking a gradient | [mlp 6](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part) | [Checking a gradient](backprop/README.md#checking-a-gradient) |
| $\varepsilon$, $\epsilon$ | ε, epsilon (two shapes of one letter) | allowed error of a sketch, as a share of all events | [probabilistic 6](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch) | [Counting frequencies: Count-Min and heavy hitters](sketches/README.md#counting-frequencies-count-min-and-heavy-hitters) |
| $\varepsilon$, $\epsilon$ | ε, epsilon (two shapes of one letter) | room above the average load, $1 + \varepsilon$ | [networking 9](https://github.com/aman1117/system-design/blob/main/networking/README.md#9-consistent-hashing-for-affinity-ring-bounded-loads-maglev) | [Consistent hashing](sketches/README.md#consistent-hashing) |
| $\varepsilon$, $\epsilon$ | ε, epsilon (two shapes of one letter) | largest possible error of a clock | [replication 9](https://github.com/aman1117/system-design/blob/main/replication/README.md#9-time-and-order-physical-clocks-lamport-clocks-vector-clocks-hlc) | [Overlapping intervals](sets_orders/README.md#overlapping-intervals) |
| $\varepsilon$, $\epsilon$ | ε, epsilon (two shapes of one letter) | share of decisions that are made at random | [interview 38, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#63-feedback-loops-blocked-transactions-never-get-labels) | [Explore or exploit](decisions/README.md#explore-or-exploit) |
| $\varepsilon$, $\epsilon$ | ε, epsilon (two shapes of one letter) | how far one update may move the model (PPO) | [finetuning 9](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo) | [Minimum, maximum and clamping](functions/README.md#minimum-maximum-and-clamping) |
| $\eta$ | η, eta (EE-ta or AY-ta) | learning rate, the size of a training step | [mlp 7](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning) | [Gradient descent and the step size](optimization/README.md#gradient-descent-and-the-step-size) |
| $\theta$ | θ, theta (THEE-ta or THAY-ta) | an angle | [llama 3.1](https://github.com/aman1117/ml/blob/main/llama/README.md#31-the-idea), [probabilistic 10](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#10-similarity-minhash-lsh-and-simhash) | [Angles, circles, sine and cosine](geometry/README.md#angles-circles-sine-and-cosine) |
| $\theta$ | θ, theta (THEE-ta or THAY-ta) | the parameters of a model, $\theta_i$ | [finetuning 8](https://github.com/aman1117/ml/blob/main/finetuning/README.md#8-catastrophic-forgetting) | [Regularisation](optimization/README.md#regularisation) |
| $\theta$ | θ, theta (THEE-ta or THAY-ta) | the quantity that you estimate | [evals 6](https://github.com/aman1117/ml/blob/main/evals/README.md#the-bootstrap) | [The bootstrap](statistics/README.md#the-bootstrap) |
| $\theta$ | θ, theta (THEE-ta or THAY-ta) | factor that removes known noise from an experiment | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Less noise: pairs, strata and control variates](inference/README.md#less-noise-pairs-strata-and-control-variates) |
| $\theta$ | θ, theta (THEE-ta or THAY-ta) | score that a document must beat to enter the top k | [search_geo 5](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#5-ranking-from-tf-idf-to-bm25-top-k-with-a-heap-and-wand) | [Sorting and merging](complexity/README.md#sorting-and-merging) |
| $\kappa$ | κ, kappa | how much two judges agree beyond chance | [evals 11](https://github.com/aman1117/ml/blob/main/evals/README.md#11-llm-as-a-judge-and-how-to-trust-it) | [Comparing answers and texts](metrics/README.md#comparing-answers-and-texts) |
| $\kappa$ | κ, kappa | cost of keeping every pair of servers in step | [estimation 12](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) | [Limits of parallel speed-up](complexity/README.md#limits-of-parallel-speed-up) |
| $\lambda$ | λ, lambda (LAM-da) | arrivals per second | [estimation 5](https://github.com/aman1117/system-design/blob/main/estimation/README.md#5-littles-law-the-one-formula-you-cant-get-wrong), [messaging 7](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) | [Load, service time and utilisation](queueing/README.md#load-service-time-and-utilisation) |
| $\lambda$ | λ, lambda (LAM-da) | failures per hour | [blob_storage 3](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) | [Durability: failure against repair](reliability/README.md#durability-failure-against-repair) |
| $\lambda$ | λ, lambda (LAM-da) | strength of weight decay, or of another penalty that is added to a loss | [mlp 9](https://github.com/aman1117/ml/blob/main/mlp/README.md#9-overfitting-and-underfitting), [finetuning 8](https://github.com/aman1117/ml/blob/main/finetuning/README.md#8-catastrophic-forgetting) | [Regularisation](optimization/README.md#regularisation) |
| $\lambda$ | λ, lambda (LAM-da) | weight between relevant and new results | [rag 10](https://github.com/aman1117/ml/blob/main/rag/README.md#10-reranking) | [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| $\lambda$ | λ, lambda (LAM-da) | longitude, the east-west angle on the globe | [search_geo 11](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#11-geohash-a-z-order-curve-you-can-read) | [Distances on a map](geometry/README.md#distances-on-a-map) |
| $\lambda$ | λ, lambda (LAM-da) | factor on all bids of a campaign, so that its budget lasts all day | [interview 37, 6.4](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#64-budget-pacing-across-a-distributed-fleet) | [Feedback control](signals/README.md#feedback-control) |
| $\lambda$ | λ, lambda (LAM-da) | how many rounds a rumour runs, $\lambda \ln n$ | [replication 14](https://github.com/aman1117/system-design/blob/main/replication/README.md#swim-probe-a-few-ask-others-suspect-gossip) | [Feedback, growth and epidemics](stochastic/README.md#feedback-growth-and-epidemics) |
| $\mu$ | μ, mu ("mew") | mean, average | [transformer 5](https://github.com/aman1117/ml/blob/main/transformer/README.md#layernorm), [replication 14](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning) | [Expected value](expectation/README.md#expected-value) |
| $\mu$ | μ, mu ("mew") | how much one server can do per second | [estimation 6](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick), [messaging 7](https://github.com/aman1117/system-design/blob/main/messaging/README.md#7-consumer-lag-backpressure-and-the-insurmountable-backlog) | [Load, service time and utilisation](queueing/README.md#load-service-time-and-utilisation) |
| $\mu$ | μ, mu ("mew") | repairs per hour | [blob_storage 3](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means) | [Durability: failure against repair](reliability/README.md#durability-failure-against-repair) |
| $\mu$ | μ, mu ("mew") | momentum: how much of the last step is kept | [cnn 12](https://github.com/aman1117/ml/blob/main/cnn/README.md#12-training) | [Momentum and Adam](optimization/README.md#momentum-and-adam) |
| $\mu$ | μ, mu ("mew") | micro, one millionth: 5 µs | [distributed 20](https://github.com/aman1117/ml/blob/main/distributed/README.md#20-exercises) | [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| $\mu$ | μ, mu ("mew") | value of one more dollar of budget | [interview 37, 6.4](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#64-budget-pacing-across-a-distributed-fleet) | [Optimising under a constraint](optimization/README.md#optimising-under-a-constraint) |
| $\pi$ | π, pi ("pie") | 3.14159..., half the way around a circle of radius 1 | [transformer 2](https://github.com/aman1117/ml/blob/main/transformer/README.md#2-from-characters-to-vectors-token-and-position-embeddings), [search_geo 15](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#15-moving-objects-indexing-drivers) | [Angles, circles, sine and cosine](geometry/README.md#angles-circles-sine-and-cosine) |
| $\pi$ | π, pi ("pie") | a policy: $\pi(y \mid x)$ is the probability of the answer $y$ for the question $x$ | [finetuning 9](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo), [interview 38, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#63-feedback-loops-blocked-transactions-never-get-labels) | [Conditional probability](probability/README.md#conditional-probability) |
| $\rho$ | ρ, rho (rhymes with "go") | utilisation: the share of the time that a server is busy | [estimation 6](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick) | [Load, service time and utilisation](queueing/README.md#load-service-time-and-utilisation) |
| $\rho$ | ρ, rho (rhymes with "go") | correlation of two quantities, from −1 to 1 | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Covariance and correlation](expectation/README.md#covariance-and-correlation) |
| $\rho$ | ρ, rho (rhymes with "go") | new probability divided by old probability | [finetuning 9](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo) | [Ratios and amplification](units/README.md#ratios-and-amplification) |
| $\rho$ | ρ, rho (rhymes with "go") | place of the first 1 in a hash value | [probabilistic 8](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog) | [Counting distinct things: HyperLogLog](sketches/README.md#counting-distinct-things-hyperloglog) |
| $\rho$ | ρ, rho (rhymes with "go") | places per square kilometre | [interview 13, 6.2](https://github.com/aman1117/system-design/blob/main/interviews/13-proximity-service.md#62-density-choosing-the-radius) | [Shapes: boxes, polygons and hexagons](geometry/README.md#shapes-boxes-polygons-and-hexagons) |
| $\sigma$ | σ, sigma | the sigmoid function, $\sigma(z) = 1/(1 + e^{-z})$. Usually a bracket stands behind it. But $\sigma(1 - \sigma)$ is a product, short for $\sigma(z) \cdot (1 - \sigma(z))$ | [mlp 3](https://github.com/aman1117/ml/blob/main/mlp/README.md#3-activation-functions), [lstm 3](https://github.com/aman1117/ml/blob/main/lstm/README.md#3-the-lstm-equations), [llama 4](https://github.com/aman1117/ml/blob/main/llama/README.md#4-swiglu-and-why-83) | [S-curves and non-linearity](functions/README.md#s-curves-and-non-linearity) |
| $\sigma$ | σ, sigma | standard deviation: the typical distance from the mean. $\sigma^2$ is the variance | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change), [evals 6](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number) | [Standard deviation](expectation/README.md#standard-deviation) |
| $\sigma$ | σ, sigma | share of the work that only one server at a time can do | [estimation 12](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) | [Limits of parallel speed-up](complexity/README.md#limits-of-parallel-speed-up) |
| $\sigma$ | σ, sigma | load of the classes 1 to $k$ in a queue with priorities, $\sigma_k$ | [estimation 17](https://github.com/aman1117/system-design/blob/main/estimation/README.md#17-exercises) | [Order, priority and fairness](queueing/README.md#order-priority-and-fairness) |
| $\sigma$ | σ, sigma | with a lognormal distribution: the standard deviation of the *logarithm* of the value | [networking 15](https://github.com/aman1117/system-design/blob/main/networking/README.md#15-real-time-media-webrtc-sfus-simulcast-and-jitter-buffers) | [Lognormal: products of many factors](distributions/README.md#lognormal-products-of-many-factors) |
| $\sigma$ | σ, sigma | $\sigma_1, \sigma_2, \dots$: the singular values of a matrix, the factors by which it stretches space | [finetuning 7](https://github.com/aman1117/ml/blob/main/finetuning/README.md#is-a-full-fine-tunes-update-really-low-rank) | [The singular value decomposition](eigen_svd/README.md#the-singular-value-decomposition) |
| $\sigma$ | σ, sigma | with τ: two correction terms in HyperLogLog | [probabilistic 8](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#8-hyperloglog) | [Counting distinct things: HyperLogLog](sketches/README.md#counting-distinct-things-hyperloglog) |
| $\tau$ | τ, tau (rhymes with "now") | temperature: how sharp the probabilities are | [rag 6](https://github.com/aman1117/ml/blob/main/rag/README.md#infonce-with-in-batch-negatives), [transformer 10](https://github.com/aman1117/ml/blob/main/transformer/README.md#10-generation-sampling-and-the-kv-cache) | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $\tau$ | τ, tau (rhymes with "now") | how fast old values are forgotten, $e^{-t/\tau}$ | [networking 7](https://github.com/aman1117/system-design/blob/main/networking/README.md#7-load-balancing-algorithms-and-the-slow-server-test) | [Exponential decay and half-life](exponents_logs/README.md#exponential-decay-and-half-life) |
| $\tau$ | τ, tau (rhymes with "now") | time between two checkpoints | [interview 31, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/31-ml-training-platform.md#63-checkpointing-size-frequency-and-tiers) | [Finding a minimum](optimization/README.md#finding-a-minimum) |
| $\tau$ | τ, tau (rhymes with "now") | average time until one more copy is lost, $\tau_k$ | [estimation 11](https://github.com/aman1117/system-design/blob/main/estimation/README.md#11-durability-math-how-likely-is-data-loss) | [Markov chains](stochastic/README.md#markov-chains) |
| $\tau$ | τ, tau (rhymes with "now") | length of a time window | [caching 7](https://github.com/aman1117/system-design/blob/main/caching/README.md#7-sizing-working-sets-hit-ratio-curves-mattson-and-che) | [Sets and their operations](sets_orders/README.md#sets-and-their-operations) |
| $\tau$ | τ, tau (rhymes with "now") | in τ-bench only a name: a benchmark for agents | [evals 8](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance) | – |
| $\varphi$, $\phi$ | φ, phi (rhymes with "my"; two shapes of one letter) | how suspicious the silence of a server is | [replication 14](https://github.com/aman1117/system-design/blob/main/replication/README.md#phi-accrual-an-adaptive-timeout-with-a-meaning) | [Logarithms](exponents_logs/README.md#logarithms) |
| $\varphi$, $\phi$ | φ, phi (rhymes with "my"; two shapes of one letter) | latitude, the north-south angle on the globe | [search_geo 11](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#11-geohash-a-z-order-curve-you-can-read) | [Distances on a map](geometry/README.md#distances-on-a-map) |
| $\varphi$, $\phi$ | φ, phi (rhymes with "my"; two shapes of one letter) | correlation of two yes/no answers | [architecture 13](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy) | [Covariance and correlation](expectation/README.md#covariance-and-correlation) |
| $\varphi$, $\phi$ | φ, phi (rhymes with "my"; two shapes of one letter) | the weights of a reward model, $r_\phi$ | [finetuning 9](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo) | [Maximum likelihood](statistics/README.md#maximum-likelihood) |
| $\Phi$ | Φ, capital phi | $\Phi(x)$ is the share of a bell curve below $x$ | [transformer 5](https://github.com/aman1117/ml/blob/main/transformer/README.md#gelu) | [The normal distribution](distributions/README.md#the-normal-distribution) |
| $\chi^2$ | χ², chi squared ("kai") | how far observed counts are from the expected ones | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change), [interview 30, 6.2](https://github.com/aman1117/system-design/blob/main/interviews/30-experimentation-platform.md#62-exposure-logging-triggering-and-sample-ratio-mismatch) | [Chi-square: do the counts fit?](inference/README.md#chi-square-do-the-counts-fit) |
| $\psi$ | ψ, psi ("sigh") | share of the questions on which two models disagree | [evals 7](https://github.com/aman1117/ml/blob/main/evals/README.md#how-many-examples) | [Comparing two groups](inference/README.md#comparing-two-groups) |
| $\Psi$ | Ψ, capital psi | number of parameters in the ZeRO paper | [distributed 4](https://github.com/aman1117/ml/blob/main/distributed/README.md#4-the-memory-anatomy-of-training) | [Units and conversions](units/README.md#units-and-conversions) |
| $\Sigma$, $\Pi$ | capital sigma, capital pi | as large signs, $\sum$ and $\prod$: "add all" and "multiply all" | [estimation 10.2](https://github.com/aman1117/system-design/blob/main/estimation/README.md#102-composition) | [Sums and products](notation/README.md#sums-and-products) |

## Latin letters with several meanings

Every letter can be used for anything. These ones really change their meaning from section to section.

| Letter | Means | Where | Lesson |
|---|---|---|---|
| $B$ | batch: how many examples are processed at once | [attention 1](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder) | [Transpose, reshape and broadcasting](matrices/README.md#transpose-reshape-and-broadcasting) |
| $B$ | in $A B$: the second of two thin matrices (LoRA) | [finetuning 5](https://github.com/aman1117/ml/blob/main/finetuning/README.md#5-lora-the-low-rank-update) | [Outer products and low-rank matrices](matrices/README.md#outer-products-and-low-rank-matrices) |
| $C$ | number of classes | [mlp 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) | [Surprise in bits](information/README.md#surprise-in-bits) |
| $C$ | channels: numbers per position | [llama 2](https://github.com/aman1117/ml/blob/main/llama/README.md#2-rmsnorm) | [Transpose, reshape and broadcasting](matrices/README.md#transpose-reshape-and-broadcasting) |
| $C$ | capacity, work per second | [stream_processing 12](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#12-fault-tolerance-checkpoints-and-exactly-once) | [Backlogs: queues as water tanks](queueing/README.md#backlogs-queues-as-water-tanks) |
| $c$ | number of servers | [estimation 7](https://github.com/aman1117/system-design/blob/main/estimation/README.md#7-queueing-ii-mmc-erlang-c-and-why-pooling-wins) | [Many servers and pooling](queueing/README.md#many-servers-and-pooling) |
| $c$ | context vector: a weighted average of all hidden states | [attention 1](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder) | [Weighted averages and interpolation](functions/README.md#weighted-averages-and-interpolation) |
| $c$ | long-term memory of an LSTM cell | [lstm 2](https://github.com/aman1117/ml/blob/main/lstm/README.md#2-the-core-idea-a-separate-memory-with-an-additive-update) | [Recurrences and fixed points](sequences_sums/README.md#recurrences-and-fixed-points) |
| $c$ | side of one square on a map grid | [search_geo 15](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#15-moving-objects-indexing-drivers) | [Shapes: boxes, polygons and hexagons](geometry/README.md#shapes-boxes-polygons-and-hexagons) |
| $c$ | any fixed number, for example one that is added to all scores | [llama 6](https://github.com/aman1117/ml/blob/main/llama/README.md#6-no-biases-tied-or-untied-embeddings) | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $d$, $D$ | dimension: how many numbers a vector has | [attention 5](https://github.com/aman1117/ml/blob/main/attention/README.md#5-why-divide-by-d_k) | [Vectors](vectors/README.md#vectors) |
| $d$, $D$ | a document; $\lvert d \rvert$ is its length | [rag 5](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25) | [Shared information and rare words](information/README.md#shared-information-and-rare-words) |
| $E$ | with a bracket behind it, $E[X]$: expected value | [estimation 8](https://github.com/aman1117/system-design/blob/main/estimation/README.md#8-queueing-iii-variance-matters-pollaczek-khinchine-and-kingman) | [Expected value](expectation/README.md#expected-value) |
| $E$ | table with one vector per word (embedding) | [rag 6](https://github.com/aman1117/ml/blob/main/rag/README.md#6-dense-retrieval-and-contrastive-learning) | [Vectors](vectors/README.md#vectors) |
| $E$ | $E_i$: an expected count, next to $O_i$, an observed one | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Chi-square: do the counts fit?](inference/README.md#chi-square-do-the-counts-fit) |
| $e$ | 2.718..., the base of natural growth | [mlp 3](https://github.com/aman1117/ml/blob/main/mlp/README.md#3-activation-functions) | [The number e and the natural logarithm](exponents_logs/README.md#the-number-e-and-the-natural-logarithm) |
| $e$ | inside of a number, as in 4.69e22: "times ten to the power of" | [distributed 1](https://github.com/aman1117/ml/blob/main/distributed/README.md#1-why-distributed-training-the-two-walls) | [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| $e$ | $e_i$: event or entry number $i$ | [security 16](https://github.com/aman1117/system-design/blob/main/security/README.md#16-audit-logs-and-transparency-hash-chains-and-merkle-trees) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $f$ | any function | [mlp 1](https://github.com/aman1117/ml/blob/main/mlp/README.md#1-the-neuron) | [What a function is](functions/README.md#what-a-function-is) |
| $f$ | number of failures that a system survives | [consensus 1](https://github.com/aman1117/system-design/blob/main/consensus/README.md#1-why-consensus-one-decision-many-machines-any-of-them-may-fail) | [The pigeonhole principle](counting/README.md#the-pigeonhole-principle) |
| $H$ | a hash function, $H(x)$ | [security 16](https://github.com/aman1117/system-design/blob/main/security/README.md#16-audit-logs-and-transparency-hash-chains-and-merkle-trees) | [Hash functions](number_theory/README.md#hash-functions) |
| $H$ | sum of the weights of all keys | [caching 1](https://github.com/aman1117/system-design/blob/main/caching/README.md#1-why-caches-work-locality-zipf-and-the-hit-ratio-budget) | [Harmonic sums](sequences_sums/README.md#harmonic-sums) |
| $h$ | hit ratio of a cache | [caching 4](https://github.com/aman1117/system-design/blob/main/caching/README.md#4-the-hit-ratio-math-latency-backend-load-and-the-value-of-one-point) | [Expected value](expectation/README.md#expected-value) |
| $h$ | hidden state: the memory of a network | [rnn 2](https://github.com/aman1117/ml/blob/main/rnn/README.md#2-the-equations) | [Recurrences and fixed points](sequences_sums/README.md#recurrences-and-fixed-points) |
| $h$ | hash value of a key | [partitioning 3](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#3-partition-by-hash-and-the-mod-n-trap) | [Remainders and modular arithmetic](number_theory/README.md#remainders-and-modular-arithmetic) |
| $i$, $j$ | an index: which element, which row, which column | [cnn 2](https://github.com/aman1117/ml/blob/main/cnn/README.md#2-the-convolution-operation) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $J$ | table of all slopes of a layer (Jacobian) | [autograd 6](https://github.com/aman1117/ml/blob/main/autograd/README.md#6-pullbacks-are-vector-jacobian-products) | [Jacobians and why reverse mode is cheap](backprop/README.md#jacobians-and-why-reverse-mode-is-cheap) |
| $J$ | $J(A, B)$: how similar two sets are (Jaccard) | [probabilistic 10](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#10-similarity-minhash-lsh-and-simhash) | [Similar sets and vectors: MinHash and LSH](sketches/README.md#similar-sets-and-vectors-minhash-and-lsh) |
| $j$ | in $e^{j\varphi}$: the number with $j^2 = -1$ | [llama 3.1](https://github.com/aman1117/ml/blob/main/llama/README.md#31-the-idea) | [Rotations and complex numbers](geometry/README.md#rotations-and-complex-numbers) |
| $k$ | how many of the best are kept (top-k) | [rag 11](https://github.com/aman1117/ml/blob/main/rag/README.md#11-retrieval-metrics-and-how-sure-we-can-be) | [Ranking](metrics/README.md#ranking) |
| $k$ | how many parts are enough to rebuild the data | [blob_storage 5](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data) | [Reed-Solomon: any k of n](coding/README.md#reed-solomon-any-k-of-n) |
| $L$ | loss: how wrong a model is | [mlp 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) | [Cross-entropy and perplexity](information/README.md#cross-entropy-and-perplexity) |
| $L$ | average number of things inside of a system | [estimation 5](https://github.com/aman1117/system-design/blob/main/estimation/README.md#5-littles-law-the-one-formula-you-cant-get-wrong) | [Little's law](queueing/README.md#littles-law) |
| $L$ | number of layers or levels | [storage_engines 7](https://github.com/aman1117/system-design/blob/main/storage_engines/README.md#7-compaction-leveled-vs-tiered-and-the-life-of-a-tombstone) | [Trees](graphs/README.md#trees) |
| $\ell$ | script l: share of users that got lost | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Chi-square: do the counts fit?](inference/README.md#chi-square-do-the-counts-fit) |
| $\ell$ | number of small pieces of a shard | [blob_storage 6](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#6-local-reconstruction-codes-making-the-common-case-cheap) | [The price of repair](coding/README.md#the-price-of-repair) |
| $M$ | memory bandwidth: how many bytes a processor reads per second | [serving 2](https://github.com/aman1117/ml/blob/main/serving/README.md#2-inference-math-2n-flops-the-kv-cache-memory-bandwidth) | [Rates: amount, time and rate](units/README.md#rates-amount-time-and-rate) |
| $M$ | links of every point in a search graph (HNSW) | [search_geo 8.3](https://github.com/aman1117/system-design/blob/main/search_geo/README.md#83-hnsw-a-navigable-small-world-graph-with-a-skip-list-hierarchy) | [Nearest neighbours](geometry/README.md#nearest-neighbours) |
| $N$, $n$ | how many: examples, keys, users, servers | [mlp 1](https://github.com/aman1117/ml/blob/main/mlp/README.md#1-the-neuron) | [Sums and products](notation/README.md#sums-and-products) |
| $N$, $R$, $W$ | copies of a key, copies that are read, copies that must confirm a write | [replication 6](https://github.com/aman1117/system-design/blob/main/replication/README.md#6-leaderless-replication-n-r-w) | [The pigeonhole principle](counting/README.md#the-pigeonhole-principle) |
| $p$ | a probability | [estimation 9.2](https://github.com/aman1117/system-design/blob/main/estimation/README.md#92-fan-out-amplification) | [Not, or, and](probability/README.md#not-or-and) |
| $p$ | model output: the probability of each class | [mlp 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $q$ | the other probability, $1 - p$ | [evals 7](https://github.com/aman1117/ml/blob/main/evals/README.md#how-many-examples) | [Not, or, and](probability/README.md#not-or-and) |
| $q$ | a quantile, for example 0.99 | [estimation 9.2](https://github.com/aman1117/system-design/blob/main/estimation/README.md#92-fan-out-amplification) | [Percentiles](statistics/README.md#percentiles) |
| $q$, $k$, $v$ | query, key and value vector of attention | [attention 4](https://github.com/aman1117/ml/blob/main/attention/README.md#4-the-general-form-attentionq-k-v) | [The dot product](vectors/README.md#the-dot-product) |
| $R$ | success rate or ratio of two totals | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Averages that mislead](statistics/README.md#averages-that-mislead) |
| $R$ | $R(\theta)$, $R_m$: a rotation | [llama 3.2](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset) | [Rotations and complex numbers](geometry/README.md#rotations-and-complex-numbers) |
| $r$ | rate, for example tokens per second | [reliability 8](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms) | [Rate limits and bursts](queueing/README.md#rate-limits-and-bursts) |
| $r$ | rank of a matrix | [finetuning 5](https://github.com/aman1117/ml/blob/main/finetuning/README.md#5-lora-the-low-rank-update) | [Independence and rank](matrices/README.md#independence-and-rank) |
| $T$ | number of tokens or time steps | [attention 1](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder) | [Transpose, reshape and broadcasting](matrices/README.md#transpose-reshape-and-broadcasting) |
| $T$ | temperature | [evals 10](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time) | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $T$ | a length of time, for example a time to live | [networking 12](https://github.com/aman1117/system-design/blob/main/networking/README.md#12-cdns-edge-caching-cache-keys-ttls-invalidation-and-the-origin-shield) | [Cycles: renewal-reward](stochastic/README.md#cycles-renewal-reward) |
| $t$ | time, or the number of a time step | [rnn 2](https://github.com/aman1117/ml/blob/main/rnn/README.md#2-the-equations) | [Recurrences and fixed points](sequences_sums/README.md#recurrences-and-fixed-points) |
| $t$ | a word (term) of a query | [rag 5](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25) | [Shared information and rare words](information/README.md#shared-information-and-rare-words) |
| $t$ | number of a term: a period with at most one leader | [consensus 1](https://github.com/aman1117/system-design/blob/main/consensus/README.md#1-why-consensus-one-decision-many-machines-any-of-them-may-fail) | [Monotone sequences and limits](sequences_sums/README.md#monotone-sequences-and-limits) |
| $V$ | number of different tokens (vocabulary) | [attention 1](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder) | [Multiply choices, add cases](counting/README.md#multiply-choices-add-cases) |
| $V$ | $V(a)$: vector clock of the event $a$ | [replication 9](https://github.com/aman1117/system-design/blob/main/replication/README.md#9-time-and-order-physical-clocks-lamport-clocks-vector-clocks-hlc) | [Partial orders and happens-before](sets_orders/README.md#partial-orders-and-happens-before) |
| $W$ | weights of a layer | [mlp 1](https://github.com/aman1117/ml/blob/main/mlp/README.md#1-the-neuron) | [A matrix is a function](matrices/README.md#a-matrix-is-a-function) |
| $W$ | average time inside of a system | [estimation 5](https://github.com/aman1117/system-design/blob/main/estimation/README.md#5-littles-law-the-one-formula-you-cant-get-wrong) | [Little's law](queueing/README.md#littles-law) |
| $W$ | length of a time window | [reliability 8](https://github.com/aman1117/system-design/blob/main/reliability/README.md#8-rate-limiting-algorithms) | [Fenceposts and windows](counting/README.md#fenceposts-and-windows) |
| $W$ | watermark: no older event is expected | [stream_processing 9](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#9-watermarks-when-is-a-window-complete) | [Monotone sequences and limits](sequences_sums/README.md#monotone-sequences-and-limits) |
| $x$, $y$ | input and correct output of a model | [mlp 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) | [What a function is](functions/README.md#what-a-function-is) |
| $z$ | scores before the softmax (logits) | [mlp 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we) | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $z$ | z-score: distance from the mean in standard deviations | [observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change) | [Standardising](expectation/README.md#standardising) |
| $z$ | number of zones | [estimation 12](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom) | [Spare capacity: N+1 and zones](reliability/README.md#spare-capacity-n1-and-zones) |

## Marks on a letter

| Written | Say | Means | Lesson |
|---|---|---|---|
| $x_i$ | x i, x sub i | element number $i$ of a list | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $W_{ij}$, $x[i, j]$ | W i j | row $i$, column $j$ of a table | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $h_{t-1}$, $x_{< t}$ | h t minus one; x before t | the value one step earlier; *all* values before step $t$ ([evals 9](https://github.com/aman1117/ml/blob/main/evals/README.md#9-likelihood-evals-perplexity-bits-per-byte-multiple-choice)) | [Recurrences and fixed points](sequences_sums/README.md#recurrences-and-fixed-points) |
| $W_\bullet$ | W dot | the same statement for every index ([lstm 3](https://github.com/aman1117/ml/blob/main/lstm/README.md#3-the-lstm-equations)) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $a[0{:}H]$ | a from 0 to H | the elements 0 to H − 1 of a list ([lstm 3](https://github.com/aman1117/ml/blob/main/lstm/README.md#3-the-lstm-equations)) | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $\hat{x}$, $\widehat{\text{count}}$ | x hat | an estimate or a prediction ([mlp 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we), [probabilistic 6](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch)); also a corrected ([mlp 7](https://github.com/aman1117/ml/blob/main/mlp/README.md#7-gradient-descent-actually-learning)) or rescaled ([transformer 5](https://github.com/aman1117/ml/blob/main/transformer/README.md#layernorm)) version of x | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $\bar{x}$ | x bar | the average of all $x_i$ ([evals 6](https://github.com/aman1117/ml/blob/main/evals/README.md#6-error-bars-how-sure-is-one-number)) | [Expected value](expectation/README.md#expected-value) |
| $\overline{z}$ | z bar, the conjugate of z | for complex numbers: the point mirrored at the horizontal axis ([llama 3.2](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset)) | [Rotations and complex numbers](geometry/README.md#rotations-and-complex-numbers) |
| $\tilde{h}$ | h tilde | a changed or not yet final version of h ([lstm 7](https://github.com/aman1117/ml/blob/main/lstm/README.md#7-the-gru-a-lighter-gated-cell)) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $x^\ast$, x∗ | x star | the best value ([estimation 12](https://github.com/aman1117/system-design/blob/main/estimation/README.md#12-capacity-planning-and-headroom)) or the true one ([attention 1](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder)) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| early\* on-time late\* | star | in a pattern: zero or more of the thing before the star ([stream_processing 10](https://github.com/aman1117/system-design/blob/main/stream_processing/README.md#10-triggers-allowed-lateness-side-outputs-and-accumulation)) | [State machines](graphs/README.md#state-machines) |
| $x'$, x′ | x prime | a second version of x | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $f'(x)$ | f prime of x | the slope of f at x ([mlp 3](https://github.com/aman1117/ml/blob/main/mlp/README.md#3-activation-functions)) | [The derivative](derivatives/README.md#the-derivative) |
| $D^{+}$ | D plus | the positive part: $D$ if it is above 0, else 0 ([replication 5](https://github.com/aman1117/system-design/blob/main/replication/README.md#last-writer-wins-loses-writes-and-the-math-says-how-many)) | [Minimum, maximum and clamping](functions/README.md#minimum-maximum-and-clamping) |
| $\overrightarrow{h}$, $\overleftarrow{h}$ | h with an arrow | read from left to right, and from right to left ([attention 1](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder)) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $W^\top$, Wᵀ | W transposed | rows and columns swapped ([mlp 6](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part)) | [Transpose, reshape and broadcasting](matrices/README.md#transpose-reshape-and-broadcasting) |
| $A^{-1}$ | A inverse | undoes A; for a number it is $1/a$ ([blob_storage 5](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data)) | [Linear equations and inverses](matrices/README.md#linear-equations-and-inverses) |
| $F^{-1}$ | F inverse | the function read backwards: which input gives this output? ([estimation 9.2](https://github.com/aman1117/system-design/blob/main/estimation/README.md#92-fan-out-amplification)) | [What a function is](functions/README.md#what-a-function-is) |
| $\underbrace{a + b}_{\text{name}}$ | a plus b, called "name" | only a label below a part of the formula ([lstm 2](https://github.com/aman1117/ml/blob/main/lstm/README.md#2-the-core-idea-a-separate-memory-with-an-additive-update)) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $dW$ | d W | in the ml repo one name, short for the gradient of the loss with respect to W ([mlp 6](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part)) | [Gradient of a matrix product](backprop/README.md#gradient-of-a-matrix-product) |
| † | dagger | there is a note below the table ([caching 9](https://github.com/aman1117/system-design/blob/main/caching/README.md#9-stampedes-coalescing-leases-xfetch-and-stale-while-revalidate)) | – |
| § | section | "section 9" | – |

## Calculating

| Written | Say | Means | Lesson |
|---|---|---|---|
| $a + b$, $a - b$, − | plus, minus | add, subtract | – |
| $a \cdot b$, $a \times b$, $ab$, × | a times b | multiply. "5×" is "5 times as much". $3 \times 4$ can also be the size of a table: 3 rows, 4 columns | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $\frac{a}{b}$, $a / b$, $a \div b$, ÷ | a over b, a divided by b | divide. A long line is also a bracket for what stands above and below it | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $a \pm b$, ∓ | a plus or minus b | the range from $a - b$ to $a + b$. ∓ goes with ±: minus where the other one is plus | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $x^n$ | x to the n | n factors of x multiplied: $x^3 = x \cdot x \cdot x$ | [Exponents](exponents_logs/README.md#exponents) |
| $\sqrt{x}$, √ | the root of x | the number whose square is x, and which is not negative: $\sqrt{9} = 3$, not −3 | [Exponents](exponents_logs/README.md#exponents) |
| $e^x$, $\exp(x)$ | e to the x | 2.718... to the power x | [The number e and the natural logarithm](exponents_logs/README.md#the-number-e-and-the-natural-logarithm) |
| $\ln x$ | l n of x, the natural log of x | which power of $e$ gives x? | [The number e and the natural logarithm](exponents_logs/README.md#the-number-e-and-the-natural-logarithm) |
| $\log x$ | log x | in the ml repo the same as $\ln x$ ([mlp 5](https://github.com/aman1117/ml/blob/main/mlp/README.md#5-loss-how-wrong-are-we)); on bytes that form a field: the power of 2 that gives x ([blob_storage 4](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#4-finite-fields-arithmetic-on-bytes-that-you-can-divide)) | [Logarithms](exponents_logs/README.md#logarithms) |
| $\log_2 x$, $\log_{10} x$ | log base 2 of x | which power of 2 (of 10) gives x? | [Logarithms](exponents_logs/README.md#logarithms) |
| $\sum_i x_i$, Σ | the sum of x i | add all | [Sums and products](notation/README.md#sums-and-products) |
| $\prod_i x_i$ | the product of x i | multiply all | [Sums and products](notation/README.md#sums-and-products) |
| $\dots$, $\cdots$, $\vdots$, … | and so on | continue in the same way; $\vdots$ is used in columns | [Sums and products](notation/README.md#sums-and-products) |
| $\max$, $\min$ | max, min | the largest, the smallest value | [Max, min and argmax](notation/README.md#max-min-and-argmax) |
| $\arg\max$, $\arg\min$ | arg max, arg min | the place of the largest, the smallest value | [Max, min and argmax](notation/README.md#max-min-and-argmax) |
| $\lvert x \rvert$ | the absolute value of x | x without its minus sign: the distance from 0 | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $\lceil x \rceil$, ⌈x⌉ | the ceiling of x | round up to a whole number | [Floor, ceiling and rounding](functions/README.md#floor-ceiling-and-rounding) |
| $\lfloor x \rfloor$, ⌊x⌋ | the floor of x | round down to a whole number | [Floor, ceiling and rounding](functions/README.md#floor-ceiling-and-rounding) |
| $a \bmod n$ | a mod n | the remainder of $a / n$ | [Remainders and modular arithmetic](number_theory/README.md#remainders-and-modular-arithmetic) |
| $n!$ | n factorial | $1 \cdot 2 \cdot 3 \cdots n$: in how many orders n things can stand | [Orders: permutations and factorials](counting/README.md#orders-permutations-and-factorials) |
| $\binom{n}{k}$ | n choose k | in how many ways k of n things can be chosen | [Choices: combinations](counting/README.md#choices-combinations) |
| $a \oplus b$, ⊕ | a XOR b | bit by bit: 1 where the two bits are different | [XOR and parity](number_theory/README.md#xor-and-parity) |
| $a \odot b$ | a times b, element by element | multiply two tables cell by cell | [Transpose, reshape and broadcasting](matrices/README.md#transpose-reshape-and-broadcasting) |
| $a \Vert b$ | a followed by b | two texts joined ([security 16](https://github.com/aman1117/system-design/blob/main/security/README.md#16-audit-logs-and-transparency-hash-chains-and-merkle-trees)). Bars on *both* sides are a length, see [Vectors](#vectors-and-matrices) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $[c]$, $\mathbb{1}[c]$ | 1 if c, else 0 | 1 if the statement c is true, 0 if not ([agents 5](https://github.com/aman1117/ml/blob/main/agents/README.md#5-a-learned-piece-the-tool-router), [interview 38, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/38-fraud-detection.md#63-feedback-loops-blocked-transactions-never-get-labels)) | [Sums and products](notation/README.md#sums-and-products) |
| $\delta_{ij}$ | delta i j | 1 if $i = j$, else 0 | [Sums and products](notation/README.md#sums-and-products) |
| $a \leftarrow b$, ← | a becomes b | an assignment, as in C++ `a = b;` | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $a \mathrel{+}= b$ | add b to a | as in C++ `a += b;` ([lstm 4](https://github.com/aman1117/ml/blob/main/lstm/README.md#4-backward-pass-bptt-through-an-lstm)) | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $\sin$, $\cos$ | sine, cosine | height and horizontal position of a point on a circle | [Angles, circles, sine and cosine](geometry/README.md#angles-circles-sine-and-cosine) |
| $\arcsin$, $\arccos$ | arc sine, arc cosine | which angle has this sine, this cosine? | [Angles, circles, sine and cosine](geometry/README.md#angles-circles-sine-and-cosine) |

## Named functions

Names with several letters stand upright in a formula. You read them like a function call in C++.

| Written | Means | Lesson |
|---|---|---|
| $f(x)$ | f of x: the output of the function f for the input x | [What a function is](functions/README.md#what-a-function-is) |
| $x \mapsto a x$ | "x is mapped to a x": a function without a name, like a lambda in C++ | [What a function is](functions/README.md#what-a-function-is) |
| $\xrightarrow{\text{hash}}$ | the thing on the left is turned into the thing on the right by the step above the arrow ([agents 5](https://github.com/aman1117/ml/blob/main/agents/README.md#5-a-learned-piece-the-tool-router)) | [What a function is](functions/README.md#what-a-function-is) |
| $\mathrm{softmax}(z)$ | turns scores into positive shares that add up to 1 | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $\mathrm{logsumexp}(z)$ | $\ln \sum_i e^{z_i}$, a smooth version of the max | [Softmax, temperature and log-sum-exp](exponents_logs/README.md#softmax-temperature-and-log-sum-exp) |
| $\mathrm{sigmoid}(x)$, $\tanh(x)$ | S-curves from 0 to 1, and from −1 to 1. $\tanh$ is said "tanch" | [S-curves and non-linearity](functions/README.md#s-curves-and-non-linearity) |
| $\mathrm{ReLU}(x)$ | $\max(0, x)$ | [Minimum, maximum and clamping](functions/README.md#minimum-maximum-and-clamping) |
| $\mathrm{GELU}(x)$, $\mathrm{SiLU}(x)$ | smooth curves that are close to ReLU | [S-curves and non-linearity](functions/README.md#s-curves-and-non-linearity) |
| $\mathrm{clip}(x, a, b)$ | x, but at least a and at most b | [Minimum, maximum and clamping](functions/README.md#minimum-maximum-and-clamping) |
| $\mathrm{round}(x)$ | the nearest whole number | [Floor, ceiling and rounding](functions/README.md#floor-ceiling-and-rounding) |
| $\mathrm{mean}$, $\mathrm{var}$, $\mathrm{std}$, $\mathrm{sd}$ | average, variance, standard deviation | [Standard deviation](expectation/README.md#standard-deviation) |
| $\mathrm{rms}(x)$ | root mean square: square all, take the average, then the root | [Standard deviation](expectation/README.md#standard-deviation) |
| $\mathrm{LN}$, $\mathrm{BN}$ | layer normalisation, batch normalisation: bring numbers to mean 0 and spread 1 | [Standardising](expectation/README.md#standardising) |
| $\mathrm{onehot}(y)$ | a list of zeros with a single 1 at place y | [Vectors](vectors/README.md#vectors) |
| $\mathrm{diag}(v)$ | a matrix with the numbers of v on the diagonal and 0 elsewhere | [Special matrices](matrices/README.md#special-matrices) |
| $\mathrm{rank}(W)$ | how many really different directions a matrix has | [Independence and rank](matrices/README.md#independence-and-rank) |
| $\mathrm{Re}(z)$ | the real part of a complex number ([llama 3.2](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset)) | [Rotations and complex numbers](geometry/README.md#rotations-and-complex-numbers) |
| $\mathrm{tf}$, $\mathrm{idf}$ | how often a word occurs in a text; how rare it is in all texts ([rag 5](https://github.com/aman1117/ml/blob/main/rag/README.md#5-sparse-retrieval-tf-idf-and-bm25)) | [Shared information and rare words](information/README.md#shared-information-and-rare-words) |
| $\mathrm{sim}(a, b)$ | how similar two texts are, usually a cosine ([rag 10](https://github.com/aman1117/ml/blob/main/rag/README.md#10-reranking)) | [Angles and cosine similarity](vectors/README.md#angles-and-cosine-similarity) |
| $\mathrm{KL}(p \Vert q)$ | "K L of p and q": extra bits you pay if you believe q but p is true. Not symmetric ([serving 14](https://github.com/aman1117/ml/blob/main/serving/README.md#14-drift-detection)) | [Kullback-Leibler divergence](information/README.md#kullback-leibler-divergence) |
| $\mathrm{TV}(p, q)$ | total variation: the share of the probability on which p and q disagree ([serving 7](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding)) | [Sampling from a model](randomness/README.md#sampling-from-a-model) |

## Comparing

| Written | Say | Means | Lesson |
|---|---|---|---|
| $a = b$ | a equals b | both sides are the same number: a statement, not a command | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $a \ne b$, ≠ | a is not equal to b | they are different | [Letters, subscripts and decorations](notation/README.md#letters-subscripts-and-decorations) |
| $a \approx b$, ≈ | a is about b | the difference does not matter here | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $a < b$, $a > b$ | less than, greater than | the two are not equal | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $a \le b$, $a \ge b$, ≤, ≥ | at most, at least | they may be equal | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $a \ll b$, $a \gg b$, ≪, ≫ | much less than, much greater than | the small one may be left out of a sum | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $a \lesssim b$, ≳ | less than or about; greater than or about | an estimate that is not sharp ([interview 33, 6.1](https://github.com/aman1117/system-design/blob/main/interviews/33-vector-search-rag.md#61-the-ann-index-hnsw-vs-ivf-pq-vs-diskann-with-memory-math)) | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $y \propto x$, ∝ | y is proportional to x | $y = c \cdot x$ with a constant that is not named | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $\sim 5$, ~5 | about 5 | roughly | [Approximately, much less, proportional](notation/README.md#approximately-much-less-proportional) |
| $x \sim p$ | x is drawn from p | x is a random value with the distribution p ([serving 7](https://github.com/aman1117/ml/blob/main/serving/README.md#7-speculative-decoding)) | [Making any distribution from uniform numbers](randomness/README.md#making-any-distribution-from-uniform-numbers) |
| $a \equiv b$, ≡ | a is equivalent to b | the same remainder ([blob_storage 4](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#4-finite-fields-arithmetic-on-bytes-that-you-can-divide)); in a text: "is treated as the same as" | [Remainders and modular arithmetic](number_theory/README.md#remainders-and-modular-arithmetic) |
| $a \succ b$ | a is preferred to b | a judge likes a better than b ([finetuning 9](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo)) | [Ratings from comparisons](metrics/README.md#ratings-from-comparisons) |

## Sets and logic

| Written | Say | Means | Lesson |
|---|---|---|---|
| $\lbrace 3, 4, 5 \rbrace$ | the set of 3, 4 and 5 | a collection without order and repeats | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $\lbrace x \in S : x > 3 \rbrace$ | all x in S with x above 3 | a set with a condition; the colon means "with" | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $x \in S$, ∈, ∉ | x is in S, x is not in S | element of the set | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $\lvert S \rvert$ | the size of S | number of elements of a set, or length of a text or list ([databases 3](https://github.com/aman1117/system-design/blob/main/databases/README.md#3-query-execution-plans-statistics-and-joins)) | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $\emptyset$ | the empty set | the set without elements ([consensus 7](https://github.com/aman1117/system-design/blob/main/consensus/README.md#7-raft-iii-safety-the-election-restriction-and-figure-8)) | [Sets and their operations](sets_orders/README.md#sets-and-their-operations) |
| $A \cup B$, ∪ | A union B | everything that is in A or in B | [Sets and their operations](sets_orders/README.md#sets-and-their-operations) |
| $A \cap B$ | A intersection B | everything that is in both | [Sets and their operations](sets_orders/README.md#sets-and-their-operations) |
| $a \sqcup b$ | a merged with b, the join of a and b | the smallest state that contains both ([replication 11](https://github.com/aman1117/system-design/blob/main/replication/README.md#11-crdts-replicas-that-converge-by-construction)) | [Merges that always agree](sets_orders/README.md#merges-that-always-agree) |
| $[a, b]$, $[a, b)$, $(a, b]$, $(a, b)$ | from a to b | an interval. Square bracket: the end belongs to it. Round bracket: it does not | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $0..v$ | 0 to v | the whole numbers 0, 1, ..., v, both ends included ([partitioning 5.2](https://github.com/aman1117/system-design/blob/main/partitioning/README.md#52-jump-consistent-hash): "buckets 0..n-1") | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $\infty$, ∞ | infinity | there is no end, for example the time of an answer that never came ([consensus 3](https://github.com/aman1117/system-design/blob/main/consensus/README.md#3-checking-linearizability-is-this-history-legal)); also the start value of a min | [Sets and intervals](notation/README.md#sets-and-intervals) |
| $\mathbb{R}$, $\mathbb{R}^D$ | the real numbers; R D | any number; a list of D numbers ([agents 5](https://github.com/aman1117/ml/blob/main/agents/README.md#5-a-learned-piece-the-tool-router)) | [Vectors](vectors/README.md#vectors) |
| $a \Rightarrow b$ | a implies b, so b | if a is true, then b is true. Between two formulas: "it follows" | [And, or, not, if-then](logic_proof/README.md#and-or-not-if-then) |
| $a \iff b$, $a \Leftrightarrow b$, iff | exactly when, if and only if | both are true or both are false | [And, or, not, if-then](logic_proof/README.md#and-or-not-if-then) |
| a ∧ b, a ∨ b, ¬ a | and, or, not | as in C++, where you may also write `and`, `or`, `not` ([interview 37, 6.1](https://github.com/aman1117/system-design/blob/main/interviews/37-ad-serving.md#61-retrieval-matching-a-user-against-millions-of-targeting-expressions)) | [And, or, not, if-then](logic_proof/README.md#and-or-not-if-then) |
| $a \to b$, → | a leads to b | many uses: "becomes" ($0.5 \to 0.470$), "goes towards" ($\tau \to 0$), "is sent to", sizes of a layer ($128 \to V$) | [What a function is](functions/README.md#what-a-function-is) |
| $a \to b$ (events) | a happened before b | a can have influenced b ([replication 9](https://github.com/aman1117/system-design/blob/main/replication/README.md#9-time-and-order-physical-clocks-lamport-clocks-vector-clocks-hlc)) | [Partial orders and happens-before](sets_orders/README.md#partial-orders-and-happens-before) |
| ↔ | in both directions | New York ↔ London | – |
| a ⨝ b | a join b | two tables combined where a key is equal ([interview 17, 4](https://github.com/aman1117/system-design/blob/main/interviews/17-payment-system.md#4-data-model-and-storage-choice)) | [Relations and equivalence](sets_orders/README.md#relations-and-equivalence) |
| ∎ | end of the proof | the proof is complete ([probabilistic 9](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#9-sampling-a-stream)) | [Induction](logic_proof/README.md#induction) |

## Probability and statistics

| Written | Say | Means | Lesson |
|---|---|---|---|
| $P(A)$ | the probability of A | how often A happens, from 0 to 1 | [Counting equally likely outcomes](probability/README.md#counting-equally-likely-outcomes) |
| $P(A \mid B)$, $p(y \mid x)$ | the probability of A given B | only the cases in which B is true are counted ([architecture 13](https://github.com/aman1117/system-design/blob/main/architecture/README.md#13-feature-flags-and-dynamic-configuration-release-without-a-deploy)) | [Conditional probability](probability/README.md#conditional-probability) |
| $\mathbb{E}[X]$, $E[X]$ | the expected value of X | the average over many repetitions | [Expected value](expectation/README.md#expected-value) |
| $\mathbb{E}_{x \sim p}[\dots]$ | the average when x is drawn from p | the small text says what is random ([finetuning 9](https://github.com/aman1117/ml/blob/main/finetuning/README.md#9-rlhf-a-reward-model-and-ppo)) | [Expected value](expectation/README.md#expected-value) |
| $\mathrm{Var}(X)$, $\sigma^2$ | the variance of X | the average squared distance from the mean | [Variance](expectation/README.md#variance) |
| $\mathrm{Cov}(X, Y)$, $\sigma_{XY}$ | the covariance of X and Y | do they move together? | [Covariance and correlation](expectation/README.md#covariance-and-correlation) |
| $c_s$, $c_a$ | c s, c a | spread divided by mean, for service times and for the gaps between arrivals ([estimation 8](https://github.com/aman1117/system-design/blob/main/estimation/README.md#8-queueing-iii-variance-matters-pollaczek-khinchine-and-kingman)) | [Variability costs time](queueing/README.md#variability-costs-time) |
| $\mathcal{N}(0, 1)$ | the normal distribution with mean 0 and variance 1 | a bell curve. The second number is the variance: $\mathcal{N}(0, 0.02^2)$ has the standard deviation 0.02 ([transformer 8](https://github.com/aman1117/ml/blob/main/transformer/README.md#8-training)) | [The normal distribution](distributions/README.md#the-normal-distribution) |
| $\mathrm{Binomial}(n, p)$ | binomial n p | number of successes in n independent tries, each with the chance p ([evals 7](https://github.com/aman1117/ml/blob/main/evals/README.md#7-comparing-two-models-paired-tests-and-how-many-examples-you-need)) | [Bernoulli and binomial](distributions/README.md#bernoulli-and-binomial) |
| $F(x)$, $F^{-1}(q)$ | F of x, F inverse of q | share of values up to x; the value that has the share q below it ([estimation 9.2](https://github.com/aman1117/system-design/blob/main/estimation/README.md#92-fan-out-amplification)) | [Probabilities, densities and cumulative curves](distributions/README.md#probabilities-densities-and-cumulative-curves) |
| $z_q$, $z_{1-\alpha/2}$ | z q | the place on a bell curve that has the share q below it, for example 1.96 ([observability 16](https://github.com/aman1117/system-design/blob/main/observability/README.md#16-experiments-measuring-the-effect-of-a-change)) | [The normal distribution](distributions/README.md#the-normal-distribution) |
| p-value | p value | how often chance alone gives a difference at least this large | [Tests and p-values](inference/README.md#tests-and-p-values) |
| $\binom{n}{k}$ | n choose k | number of groups of k out of n | [Choices: combinations](counting/README.md#choices-combinations) |
| p50, p99, p99.9 | p 50, p 99, p 99.9 | half (99%, 99.9%) of all values are at or below this one ([observability 4](https://github.com/aman1117/system-design/blob/main/observability/README.md#4-percentiles-and-why-you-cannot-average-them)) | [Percentiles](statistics/README.md#percentiles) |
| M/M/1, M/D/1, M/G/1, M/M/c, G/G/1 | M M one | the name of a queue: how arrivals come / how long the service takes / how many servers. M = random without memory, D = always the same, G = anything ([estimation 6](https://github.com/aman1117/system-design/blob/main/estimation/README.md#6-queueing-i-mm1-and-the-hockey-stick)) | [Why waiting explodes near full load](queueing/README.md#why-waiting-explodes-near-full-load) |
| pass@k, recall@k | pass at k | k is the number of tries ([evals 8](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance)), or of results that you look at ([rag 11](https://github.com/aman1117/ml/blob/main/rag/README.md#11-retrieval-metrics-and-how-sure-we-can-be)) | [Ranking](metrics/README.md#ranking) |
| pass^k | pass to the k | *all* k tries at a task succeed. If the tries are independent, this is a real power, $p^k$ ([evals 8](https://github.com/aman1117/ml/blob/main/evals/README.md#8-passk-passk-and-sampling-variance)) | [Independence and when it fails](probability/README.md#independence-and-when-it-fails) |

## Vectors and matrices

| Written | Say | Means | Lesson |
|---|---|---|---|
| $(N, D)$ | N by D | shape of a table: N rows, D columns. $(D,)$ is a list with D numbers | [Transpose, reshape and broadcasting](matrices/README.md#transpose-reshape-and-broadcasting) |
| $x \cdot y$, $x^\top y$, $\langle x, y \rangle$ | x dot y | the dot product: multiply pairs, add all ([interview 29, 6.1](https://github.com/aman1117/system-design/blob/main/interviews/29-recommendation-system.md#61-candidate-generation-two-tower--ann-collaborative-filtering-and-heuristics)) | [The dot product](vectors/README.md#the-dot-product) |
| ⟨1 CPU, 4 GB⟩ | the pair 1 CPU, 4 GB | a list with a fixed order ([interview 43, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#63-quotas-and-fairness-admission-then-drf)) | [Vectors](vectors/README.md#vectors) |
| $\lVert x \rVert$, $\lVert x \rVert_2$ | the length of x, the two-norm of x | $\sqrt{\sum_i x_i^2}$ | [Length and distance](vectors/README.md#length-and-distance) |
| $\lVert x \rVert_1$ | the one-norm of x | $\sum_i \lvert x_i \rvert$ ([probabilistic 6](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#6-count-min-sketch-and-count-sketch)) | [Length and distance](vectors/README.md#length-and-distance) |
| $X W$ | X W | matrix product: rows of X times columns of W | [Matrix multiplication](matrices/README.md#matrix-multiplication) |
| a table in square brackets | matrix | a table of numbers that is used as one thing ([cnn 3](https://github.com/aman1117/ml/blob/main/cnn/README.md#3-kernels-are-pattern-detectors), [distributed 10](https://github.com/aman1117/ml/blob/main/distributed/README.md#10-tensor-parallelism-megatron-lm)) | [A matrix is a function](matrices/README.md#a-matrix-is-a-function) |
| $I$ | I, the identity | the matrix that changes nothing | [Special matrices](matrices/README.md#special-matrices) |
| $[a ; b]$, $[I; C]$ | a and b, one after the other | two lists joined; two tables, one below the other ([attention 1](https://github.com/aman1117/ml/blob/main/attention/README.md#1-seq2seq-the-encoder-decoder), [blob_storage 5](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#5-reed-solomon-any-k-of-n-shards-rebuild-the-data)) | [Special matrices](matrices/README.md#special-matrices) |
| $R(\theta)$ | the rotation by theta | a matrix that turns a vector ([llama 3.2](https://github.com/aman1117/ml/blob/main/llama/README.md#32-why-rotate-the-score-only-sees-the-offset)) | [Rotations and complex numbers](geometry/README.md#rotations-and-complex-numbers) |
| $e^{j\varphi}$ | e to the j phi | the point on the unit circle at the angle $\varphi$ ([llama 3.1](https://github.com/aman1117/ml/blob/main/llama/README.md#31-the-idea)) | [Rotations and complex numbers](geometry/README.md#rotations-and-complex-numbers) |
| GF(256) | G F 256 | arithmetic with the 256 bytes in which you can always divide ([blob_storage 4](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#4-finite-fields-arithmetic-on-bytes-that-you-can-divide)) | [Finite fields](coding/README.md#finite-fields) |

## Slopes and areas

This is called *calculus*. You need it for training a model, and for quantities that change with time.

| Written | Say | Means | Lesson |
|---|---|---|---|
| $f'(x)$, $\frac{dy}{dx}$ | f prime of x; d y by d x | the slope: how much y changes if x changes a little | [The derivative](derivatives/README.md#the-derivative) |
| $\frac{d^2 y}{dx^2}$ | d two y by d x squared | how fast the slope changes ([evals 10](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time)) | [Curvature, minima and convexity](derivatives/README.md#curvature-minima-and-convexity) |
| $\frac{\partial L}{\partial w}$, $\partial L / \partial w$ | d L by d w, the partial derivative | the slope if only w changes and everything else stays ([mlp 6](https://github.com/aman1117/ml/blob/main/mlp/README.md#6-backpropagation-the-important-part)) | [Partial derivatives and the gradient](backprop/README.md#partial-derivatives-and-the-gradient) |
| $\nabla L$ | nabla L, the gradient of L | the list of all slopes of L ([distributed 6](https://github.com/aman1117/ml/blob/main/distributed/README.md#6-gradient-accumulation)) | [Partial derivatives and the gradient](backprop/README.md#partial-derivatives-and-the-gradient) |
| $\int_0^T n(t) dt$ | the integral of n of t, from 0 to T | the area under the curve n between 0 and T ([estimation 5](https://github.com/aman1117/system-design/blob/main/estimation/README.md#5-littles-law-the-one-formula-you-cant-get-wrong)) | [Area and accumulation](integrals/README.md#area-and-accumulation) |
| $\Delta t$ | delta t | a piece of time, for example the time since the last event | [Differences and running totals](sequences_sums/README.md#differences-and-running-totals) |

## Growth

How does the work grow when the input grows? (Θ and Ω, two relatives of the big O, do not occur in the two repos.)

| Written | Say | Means | Lesson |
|---|---|---|---|
| $O(n)$ | O of n, order n | at most proportional to n, for large n | [Big-O](complexity/README.md#big-o) |
| $O(1)$ | O of 1 | the same work, however large the input is | [Big-O](complexity/README.md#big-o) |
| $O(\log n)$ | O of log n | one or a few steps more when n doubles | [Halving: logarithmic time](complexity/README.md#halving-logarithmic-time) |
| $O(n \log n)$ | O of n log n | sorting | [Sorting and merging](complexity/README.md#sorting-and-merging) |
| $O(n^2)$ | O of n squared | every pair is touched | [Counting steps](complexity/README.md#counting-steps) |
| amortized | amortized | the average cost per step, when a few steps are expensive | [Amortized cost](complexity/README.md#amortized-cost) |

## Numbers and units

| Written | Say | Means | Lesson |
|---|---|---|---|
| 4.69e22, $4.69 \cdot 10^{22}$ | 4.69 times ten to the 22 | a number with its size as a power of ten | [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| $10^{-3}$, 10⁻³ | ten to the minus three | one thousandth | [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| % | percent | per hundred | [Percent and percentage points](notation/README.md#percent-and-percentage-points) |
| points | percentage points | the difference of two percentages | [Percent and percentage points](notation/README.md#percent-and-percentage-points) |
| ppm | parts per million | one millionth; 200 ppm = 0.02% | [Percent and percentage points](notation/README.md#percent-and-percentage-points) |
| 3×, 3x | three times as much | a factor, not "three times more" | [Percent and percentage points](notation/README.md#percent-and-percentage-points) |
| k, M, G, T, P, E | kilo, mega, giga, tera, peta, exa | $10^3$, $10^6$, $10^9$, $10^{12}$, $10^{15}$, $10^{18}$ | [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| Ki, Mi, Gi, Ti | kibi, mebi, gibi, tebi | $2^{10}$, $2^{20}$, $2^{30}$, $2^{40}$ | [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| m, µ, n | milli, micro, nano | $10^{-3}$, $10^{-6}$, $10^{-9}$ | [Powers of ten and powers of two](notation/README.md#powers-of-ten-and-powers-of-two) |
| B, b: GB/s, Gb/s | byte, bit | 1 byte = 8 bits. Networks count in bits, disks in bytes | [Units and conversions](units/README.md#units-and-conversions) |
| 0x78 | hexadecimal 78 | a number in base 16: $7 \cdot 16 + 8 = 120$ | [Binary, hexadecimal and other bases](number_theory/README.md#binary-hexadecimal-and-other-bases) |
| 180°, $180^\circ$ | 180 degrees | half a turn | [Angles, circles, sine and cosine](geometry/README.md#angles-circles-sine-and-cosine) |
| 99.99%, "four nines" | four nines | the share of the time that a system works | [Availability and nines](reliability/README.md#availability-and-nines) |
| #GPUs | the number of GPUs | how many ([distributed 13](https://github.com/aman1117/ml/blob/main/distributed/README.md#13-3d-4d-parallelism-how-real-runs-are-laid-out)) | – |

## Abbreviations

| Written | Means | Lesson |
|---|---|---|
| e.g. | for example | – |
| i.e. | that is, in other words | – |
| cf. | compare with | – |
| vs | against, compared with | – |
| et al. | and other authors | – |
| a.k.a. | also known as | – |
| iff | if and only if, exactly when | [And, or, not, if-then](logic_proof/README.md#and-or-not-if-then) |
| w.r.t., wrt | with respect to: "the derivative of L w.r.t. w" asks what happens when only w changes | [Partial derivatives and the gradient](backprop/README.md#partial-derivatives-and-the-gradient) |
| sd, std | standard deviation | [Standard deviation](expectation/README.md#standard-deviation) |
| SE | standard error: the typical error of an average | [The standard error](averages_tails/README.md#the-standard-error) |
| CI | confidence interval. In texts about builds: continuous integration | [Confidence intervals](statistics/README.md#confidence-intervals) |
| CDF | cumulative distribution function: the share of values up to x | [Probabilities, densities and cumulative curves](distributions/README.md#probabilities-densities-and-cumulative-curves) |
| s.t. | subject to: the conditions that the solution must meet ([interview 43, 6.3](https://github.com/aman1117/system-design/blob/main/interviews/43-cluster-scheduler.md#63-quotas-and-fairness-admission-then-drf)). In other texts also "such that" | [Optimising under a constraint](optimization/README.md#optimising-under-a-constraint) |
| MDE | minimum detectable effect | [Errors, power and sample size](inference/README.md#errors-power-and-sample-size) |
| cv | coefficient of variation: the standard deviation divided by the mean ([estimation 8](https://github.com/aman1117/system-design/blob/main/estimation/README.md#8-queueing-iii-variance-matters-pollaczek-khinchine-and-kingman)) | [Standardising](expectation/README.md#standardising) |
| RSE | relative standard error: the standard error divided by the value itself ([interview 40, 6.5](https://github.com/aman1117/system-design/blob/main/interviews/40-content-moderation.md#65-measuring-prevalence-by-sampling)) | [The standard error](averages_tails/README.md#the-standard-error) |
| NLL | negative log-likelihood | [Maximum likelihood](statistics/README.md#maximum-likelihood) |
| nat, bit | units of information, with $\ln$ and with $\log_2$ | [Surprise in bits](information/README.md#surprise-in-bits) |
| FPR | false positive rate: the share of false alarms among all cases that should give no alarm ([probabilistic 3](https://github.com/aman1117/system-design/blob/main/probabilistic/README.md#3-bloom-filters)) | [Thresholds, ROC and AUC](metrics/README.md#thresholds-roc-and-auc) |
| AUC | area under the curve that shows hits against false alarms | [Thresholds, ROC and AUC](metrics/README.md#thresholds-roc-and-auc) |
| ECE | expected calibration error: how far the confidence of a model is from its share of right answers ([evals 10](https://github.com/aman1117/ml/blob/main/evals/README.md#10-calibration-is-90-confident-right-90-of-the-time)) | [Calibration](metrics/README.md#calibration) |
| PSI | population stability index: how far a distribution has moved ([serving 14](https://github.com/aman1117/ml/blob/main/serving/README.md#14-drift-detection)) | [Kullback-Leibler divergence](information/README.md#kullback-leibler-divergence) |
| RRF | reciprocal rank fusion: mixes several result lists by adding $1 / (60 + \text{rank})$ ([rag 9](https://github.com/aman1117/ml/blob/main/rag/README.md#9-hybrid-search-and-reciprocal-rank-fusion)) | [Ranking](metrics/README.md#ranking) |
| MRR, nDCG | two scores for the order of search results | [Ranking](metrics/README.md#ranking) |
| EWMA | exponentially weighted moving average | [Moving and exponential averages](statistics/README.md#moving-and-exponential-averages) |
| MTTF, MTBF | mean time to failure, mean time between failures | [Availability and nines](reliability/README.md#availability-and-nines) |
| MTTR | mean time to repair | [Availability and nines](reliability/README.md#availability-and-nines) |
| AFR | annualised failure rate: the share of the disks that fail in one year ([blob_storage 3](https://github.com/aman1117/system-design/blob/main/blob_storage/README.md#3-durability-what-11-nines-actually-means)) | [Durability: failure against repair](reliability/README.md#durability-failure-against-repair) |
| MTTDL | mean time to data loss | [Durability: failure against repair](reliability/README.md#durability-failure-against-repair) |
| SLI, SLO | measured quality of a service, and the promised one | [Error budgets and burn rates](reliability/README.md#error-budgets-and-burn-rates) |
| QPS | queries per second | [Rates: amount, time and rate](units/README.md#rates-amount-time-and-rate) |
| IOPS | reads and writes per second | [Rates: amount, time and rate](units/README.md#rates-amount-time-and-rate) |
| RTT | round-trip time: there and back | [Rates: amount, time and rate](units/README.md#rates-amount-time-and-rate) |
| FLOP, FLOPs, TFLOP/s | one calculation with a floating-point number; several of them; $10^{12}$ of them per second | [Counting steps](complexity/README.md#counting-steps) |

**In papers, but not in the two repos.** You will meet these when you follow the links to the original articles.

| Written | Means | Lesson |
|---|---|---|
| w.h.p. | with high probability: the chance that it fails goes to 0 when n grows | [Exponentially small tails](averages_tails/README.md#exponentially-small-tails) |
| w.p. | with probability | [Counting equally likely outcomes](probability/README.md#counting-equally-likely-outcomes) |
| i.i.d. | independent and identically distributed: every value comes from the same source and does not depend on the others | [Independence and when it fails](probability/README.md#independence-and-when-it-fails) |
| a.s. | almost surely: with probability 1 | [The law of large numbers](averages_tails/README.md#the-law-of-large-numbers) |
| w.l.o.g. | without loss of generality: we look at one case, the other cases work in the same way | [Proof by cases and by checking everything](logic_proof/README.md#proof-by-cases-and-by-checking-everything) |
| LHS, RHS | left-hand side, right-hand side of an equation | – |
| QED | the end of a proof, like ∎ | – |
| := | is defined as | – |
