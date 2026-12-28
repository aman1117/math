/// Checks every formula and every number of information/README.md: by hand, by listing all cases, or
/// by simulation. If the text says it, this program computes it.
#include <bit>

#include "common/check.hpp"
#include "common/nd.hpp"
#include "common/random.hpp"
#include "information/letter_model.hpp"

using namespace information;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

/// A random distribution over n outcomes.
Dist random_dist(Generator& rng, int n) {
    std::vector<double> w;
    for (int i = 0; i < n; ++i) w.push_back(rng.standard_exponential());
    return shares(w);
}

/// How many questions the halving strategy needs to find `secret` among 1..n.
int questions(int n, int secret) {
    int lo = 1, hi = n, asked = 0;
    for (; lo < hi; ++asked) {
        const int middle = (lo + hi) / 2;
        (secret > middle ? lo : hi) = secret > middle ? middle + 1 : middle;
    }
    return asked;
}

/// The smallest average length over ALL prefix codes for p. Kraft's budget says exactly which lists
/// of lengths are possible, so it is enough to try every list. (n words never need more than n − 1 bits.)
double best_code_by_trying_all(const Dist& p, int longest) {
    double best = 1e300;
    std::vector<int> length(p.size(), 1);
    while (true) {
        double budget = 0;
        for (const int l : length) budget += std::pow(2.0, -l);
        if (budget <= 1 + 1e-12) best = std::min(best, average_length(p, length));
        std::size_t i = 0;
        while (i < length.size() && length[i] == longest) length[i++] = 1;
        if (i == length.size()) return best;
        ++length[i];
    }
}

/// How many of the strings of `bits` bits start with each word, and whether one starts with two.
bool words_share_no_string(const std::vector<std::string>& word, int bits, std::vector<int>& starts) {
    starts.assign(word.size(), 0);
    for (int s = 0; s < 1 << bits; ++s) {
        std::string text;
        for (int b = bits - 1; b >= 0; --b) text += (s >> b & 1) ? '1' : '0';
        int hits = 0;
        for (std::size_t i = 0; i < word.size(); ++i)
            if (text.starts_with(word[i])) {
                ++starts[i];
                ++hits;
            }
        if (hits > 1) return false;
    }
    return true;
}

/// Seven bits per byte; the eighth says "more follows".
std::vector<int> varint(u64 n) {
    std::vector<int> bytes;
    for (; n >= 128; n >>= 7) bytes.push_back(static_cast<int>(n & 127) | 128);
    bytes.push_back(static_cast<int>(n));
    return bytes;
}

/// Mutual information in bits of a table of joint probabilities.
double mutual_information(const std::vector<Dist>& joint) {
    Dist row(joint.size(), 0.0), column(joint[0].size(), 0.0);
    for (std::size_t x = 0; x < joint.size(); ++x)
        for (std::size_t y = 0; y < column.size(); ++y) {
            row[x] += joint[x][y];
            column[y] += joint[x][y];
        }
    double sum = 0;
    for (std::size_t x = 0; x < joint.size(); ++x)
        for (std::size_t y = 0; y < column.size(); ++y)
            if (joint[x][y] > 0) sum += joint[x][y] * std::log2(joint[x][y] / (row[x] * column[y]));
    return sum;
}

const Dist LETTERS = {0.5, 0.25, 0.125, 0.125}, OPPOSITE = {0.125, 0.125, 0.25, 0.5};

void check_surprise(Checks& checks) {
    checks.section("1. Surprise in bits");
    bool three = true, rounded = true;
    for (int s = 1; s <= 8; ++s) three &= questions(8, s) == 3;
    for (int n = 2; n <= 1100; ++n) {
        int worst = 0;
        for (int s = 1; s <= n; ++s) worst = std::max(worst, questions(n, s));
        rounded &= worst == static_cast<int>(std::ceil(std::log2(n) - 1e-12));
    }
    checks.report("3 questions for each of 8 numbers; log2 n rounded up for every n up to 1,100", three && rounded);
    checks.report("1,000 numbers: 10 questions are enough, 9 are not",
                  questions(1000, 1000) <= 10 && (1 << 9) < 1000 && (1 << 10) == 1024);
    checks.report("the table: 0, 1, 3, 6.6 and 10 bits; p = 0.9 gives 0.15",
                  near(surprise(1), 0) && near(surprise(0.5), 1) && near(surprise(0.125), 3) &&
                      near(surprise(0.01), 6.6, 0.05) && near(surprise(1.0 / 1024), 10) &&
                      near(surprise(0.9), 0.15, 5e-3));
    const double link = 12 * std::log2(62);
    checks.report(
        "12 of 62 characters: 71.45 bits or 72 questions, 5.954 per character",
        near(link, 71.45, 5e-3) && std::ceil(link) == 72 && near(std::log2(62), 5.954, 5e-4) && 26 + 26 + 10 == 62);
    checks.report("half of all links are 1.6e21 tries: 51,000 years at a billion per second",
                  near(std::pow(62, 12) / 2 / 1e21, 1.6, 0.05) &&
                      near(std::pow(2, link - 1), std::pow(62, 12) / 2, 1e12) &&
                      near(std::pow(62, 12) / 2 / 1e9 / (365.25 * 86400) / 1000, 51, 0.5));
    checks.report("1 bit = 0.693 nats, 1 nat = 1.44 bits", near(LN2, 0.693, 5e-4) && near(1 / LN2, 1.44, 5e-3));
    checks.report("back to the probability: 1 nat 0.37, half a nat 0.61",
                  near(std::exp(-1), 0.37, 5e-3) && near(std::exp(-0.5), 0.61, 5e-3));
    bool adds = true;
    for (double p = 0.05; p < 1; p += 0.05)
        for (double q = 0.05; q < 1; q += 0.05) adds &= near(surprise(p * q), surprise(p) + surprise(q));
    checks.report("surprises of independent events add up: 1 + 3 = 4 for 1/16", adds && near(surprise(1.0 / 16), 4));
    const double ten = std::pow(0.3, 10);
    checks.report("0.3^10 = 0.0000059 lies between 2^-18 and 2^-17",
                  near(ten, 0.0000059, 5e-8) && std::pow(2, -18) < ten && ten < std::pow(2, -17) &&
                      near(std::pow(2, -18), 0.0000038, 5e-8) && near(std::pow(2, -17), 0.0000076, 5e-8));
    checks.report("a hundred events: between 173 and 174; exactly 1.737 per event",
                  std::floor(100 * surprise(0.3)) == 173 && near(surprise(0.3), 1.737, 5e-4));
    checks.report("a random password of 9 of 36: 47 bits; one of the million most popular: 20",
                  near(std::log2(36), 5.17, 5e-3) && near(9 * std::log2(36), 47, 0.5) && near(std::log2(1e6), 20, 0.1));
    checks.report("your turn: 1/64 is 6 bits or 4.16 nats; 2.3 nats is 10%",
                  near(surprise(1.0 / 64), 6) && near(6 * LN2, 4.16, 5e-3) && near(std::exp(-2.3), 0.10, 5e-3));
}

void check_entropy(Checks& checks, Generator& rng) {
    checks.section("2. Entropy");
    checks.report("the four letters: 14 questions for 8 rows, 1.75 bits, 1.21 nats",
                  4 * 1 + 2 * 2 + 3 + 3 == 14 && near(entropy(LETTERS), 1.75) && near(1.75 * LN2, 1.21, 5e-3));
    double asked = 0;
    for (int i = 0; i < 200000; ++i) {
        const double u = rng.random();
        asked += u < 0.5 ? 1 : u < 0.75 ? 2 : 3;
    }
    checks.report("200,000 simulated rows need 1.75 questions each", near(asked / 200000, 1.75, 0.01),
                  f("{:.3f}", asked / 200000));
    checks.report("99 of 100: 0.08 bits; fair coin: 1; random byte: 8",
                  near(entropy(0.99), 0.08, 5e-3) && near(entropy(0.5), 1) && near(entropy(Dist(256, 1.0 / 256)), 8));
    checks.report("44 equal characters: 5.46 bits, 3.78 nats", near(std::log2(44), 5.46, 5e-3) &&
                                                                   near(std::log(44), 3.78, 5e-3) &&
                                                                   near(entropy(Dist(44, 1.0 / 44)), std::log2(44)));
    const std::string story =
        repo_path("../ml/rnn/input.txt");  // the text of the ml repo, if it is cloned next to this one
    if (file_exists(story)) {
        std::map<char, double> count;
        for (const char c : read_file(story)) ++count[c];
        std::vector<double> n;
        for (const auto& [c, k] : count) n.push_back(k);
        checks.report(
            "the story of the ml repo: 44 characters, 4.30 bits = 2.98 nats",
            count.size() == 44 && near(entropy(shares(n)), 4.30, 5e-3) && near(entropy(shares(n)) * LN2, 2.979, 5e-4),
            f("{:.4f} nats", entropy(shares(n)) * LN2));
    }
    checks.report("2^1.75 = 3.4 equally likely choices", near(std::pow(2, 1.75), 3.4, 0.05));
    double average = 0;
    for (const double p : LETTERS) average += p * (1 / p);
    bool below = true, always_n = true, pairs = true;
    for (int run = 0; run < 2000; ++run) {
        const int n = static_cast<int>(rng.integers(2, 12));
        const Dist p = random_dist(rng, n), q = random_dist(rng, 5);
        double mean_inverse = 0;
        for (const double x : p) mean_inverse += x * (1 / x);
        always_n &= near(mean_inverse, n);
        below &= entropy(p) <= std::log2(n) + 1e-12;
        Dist both;
        for (const double x : p)
            for (const double y : q) both.push_back(x * y);
        pairs &= near(entropy(both), entropy(p) + entropy(q));
    }
    checks.report("the average of 1/p is the number of outcomes, so H is at most log2 n (2,000 random cases)",
                  near(average, 4) && always_n && below);
    checks.report("an outcome with p = 0 changes nothing: the entropy stays below log2 of the others",
                  near(entropy({0.5, 0.25, 0.25, 0}), entropy({0.5, 0.25, 0.25})) &&
                      entropy({0.5, 0.25, 0.25, 0}) <= std::log2(3));
    checks.report("entropies of independent things add up; 1,000 rows: 1,750 bits",
                  pairs && near(1000 * entropy(LETTERS), 1750));
    checks.report("97%, 1%, 1%, 1%: 0.24 bits", near(entropy(Dist{0.97, 0.01, 0.01, 0.01}), 0.24, 5e-3));
    std::map<std::string, double> after;  // which letter follows which in ABCDABCD...
    for (int i = 0; i < 400; ++i) ++after[std::string{"ABCD"[i % 4], "ABCD"[(i + 1) % 4]}];
    checks.report("ABCDABCD...: 2 bits per letter, 0 if you know the letter before",
                  near(entropy(Dist(4, 0.25)), 2) && after.size() == 4);
    checks.report("your turn: 0.311 + 0.5 = 0.811 bits", near(std::log2(4.0 / 3), 0.415, 5e-4) &&
                                                             near(0.75 * std::log2(4.0 / 3), 0.311, 5e-4) &&
                                                             near(entropy(0.75), 0.811, 5e-4));
}

void check_codes(Checks& checks, Generator& rng) {
    checks.section("3. Codes and compression");
    const std::vector<int> length = huffman_lengths(LETTERS);
    const std::vector<std::string> word = code_words(length);
    checks.report("Huffman gives 0, 10, 110, 111", word == std::vector<std::string>{"0", "10", "110", "111"});
    std::string bits, back;
    for (const char c : std::string("ABACADAB")) bits += word[static_cast<std::size_t>(c - 'A')];
    for (const std::size_t i : decode(bits, word)) back += static_cast<char>('A' + i);
    checks.report("ABACADAB: 14 bits, 7 of them ones, and back again",
                  bits == "01001100111010" && std::count(bits.begin(), bits.end(), '1') == 7 && back == "ABACADAB");
    checks.report("ratio 64 / 14 = 4.6", near(64 / 14.0, 4.6, 0.05));
    std::vector<int> starts;
    checks.report("of the 8 strings of 3 bits, 4 + 2 + 1 + 1 start with a word, none with two",
                  words_share_no_string(word, 3, starts) && starts == std::vector<int>{4, 2, 1, 1});
    bool best = true, at_least = true, less_than_one = true, rounding_fits = true;
    for (int run = 0; run < 60; ++run) {
        const Dist p = random_dist(rng, static_cast<int>(rng.integers(2, 6)));
        const double huffman = average_length(p, huffman_lengths(p)),
                     all = best_code_by_trying_all(p, static_cast<int>(p.size()) - 1);
        double budget = 0, rounded = 0;
        for (const double x : p) {
            budget += std::pow(2.0, -std::ceil(surprise(x)));
            rounded += x * std::ceil(surprise(x));
        }
        best &= near(huffman, all);
        at_least &= huffman >= entropy(p) - 1e-12;
        less_than_one &= huffman < entropy(p) + 1 && rounded < entropy(p) + 1;
        rounding_fits &= budget <= 1 + 1e-12;
    }
    checks.report("Huffman is the best of ALL prefix codes (60 random cases, every list of lengths tried)", best);
    checks.report("never below the entropy, less than 1 bit above it, rounded surprises fit the budget",
                  at_least && less_than_one && rounding_fits);
    std::map<char, double> seen;
    for (const char c : read_file(repo_path("information/story.txt"))) ++seen[c];
    std::vector<double> count;
    for (const auto& [c, n] : seen) count.push_back(n);
    const Dist p = shares(count);
    checks.report("story.txt: 42 characters, Huffman 4.38, entropy 4.34, equal lengths 6",
                  count.size() == 42 && near(average_length(p, huffman_lengths(count)), 4.38, 5e-3) &&
                      near(entropy(p), 4.34, 5e-3) && std::ceil(std::log2(42)) == 6);
    const Dist mostly = {0.9, 0.05, 0.05};
    Dist group = {1};
    std::vector<double> per_value;
    bool between = true;
    for (int k = 1; k <= 6; ++k) {
        Dist longer;
        for (const double g : group)
            for (const double m : mostly) longer.push_back(g * m);
        group = longer;
        per_value.push_back(average_length(group, huffman_lengths(group)) / k);
        between &= per_value.back() >= entropy(mostly) - 1e-12 && per_value.back() < entropy(mostly) + 1.0 / k;
    }
    checks.report("90/5/5: entropy 0.57, one word per value 1.10, groups of three 0.63",
                  near(entropy(mostly), 0.57, 5e-3) && near(per_value[0], 1.1) && near(per_value[2], 0.63, 5e-3));
    checks.report("groups of k cost between H and H + 1/k per value", between, f("groups of 6: {:.3f}", per_value[5]));
    checks.report("300 as a varint: 9 bits, 2 bytes (AC 02)",
                  varint(300) == std::vector<int>{0xAC, 0x02} && std::bit_width(300u) == 9);
    bool sevens = true;
    for (u64 n = 1; n < 5000000; n = n * 3 / 2 + 1)
        sevens &= varint(n).size() == static_cast<std::size_t>((std::bit_width(n) + 6) / 7);
    checks.report("a varint needs bits / 7 bytes, rounded up", sevens);
    checks.report("20 countries: 5 bits; 1,000 positions: bitmap 125 bytes, 62 runs of 2 bytes 124",
                  std::ceil(std::log2(20)) == 5 && 1000 / 8 == 125 && 62 * 2 < 125 && 63 * 2 > 125);
    checks.report("timestamps: (640·1 + 78·9) / 718 = 1.87 bits, with the first gap of 14 bits 1.89",
                  near((640 + 78 * 9) / 718.0, 1.87, 5e-3) && near((14 + 640 + 78 * 9) / 719.0, 1.89, 5e-3));
    bool one_too_few = true;
    for (int n = 1; n < 40; ++n) {
        u64 shorter = 0;
        for (int k = 0; k < n; ++k) shorter += u64{1} << k;
        one_too_few &= shorter == (u64{1} << n) - 1;
    }
    checks.report("files shorter than n bits: 2^n − 1", one_too_few);
    checks.report("the first bits of UTF-8 bytes form a prefix code",
                  words_share_no_string({"0", "10", "110", "1110", "11110"}, 8, starts) && utf8_char_len("é", 0) == 2 &&
                      (static_cast<unsigned char>("é"[0]) >> 5) == 0b110);
    checks.report("your turn: 0.9·1 + 0.1·2 = 1.1 bits", near(0.9 * 1 + 0.1 * 2, 1.1));
}

void check_cross_entropy(Checks& checks) {
    checks.section("4. Cross-entropy and perplexity");
    const Dist given = {1.0 / 8, 1.0 / 2, 1.0 / 4, 1.0 / 4};
    double nats = 0, product = 1;
    for (const double p : given) {
        nats -= std::log(p);
        product *= p;
    }
    checks.report("cat.: 2.079 + 0.693 + 1.386 + 1.386 = 5.545 nats, 1.386 each, perplexity 4",
                  near(std::log(8), 2.079, 5e-4) && near(LN2, 0.693, 5e-4) && near(nats, 5.545, 5e-4) &&
                      near(nats / 4, 1.386, 5e-4) && near(std::exp(nats / 4), 4));
    checks.report("the same as the probability of the whole text, 1/256; 2 bits per character",
                  near(product, 1.0 / 256) && near(-std::log(product), nats) && near(nats / 4 / LN2, 2) &&
                      near(std::pow(2, 2), std::exp(nats / 4)));
    const ArrD p = softmax(ArrD::of({2, 1, 0}));
    checks.report("scores 2, 1, 0: probability 0.665, loss 0.41 nats",
                  near(p[0], 0.665, 5e-4) && near(-std::log(p[0]), 0.41, 5e-3));
    const Dist one_hot = {0, 1, 0};
    checks.report("with one right answer, cross-entropy is −ln of its probability",
                  near(cross_entropy(one_hot, {0.2, 0.7, 0.1}) * LN2, -std::log(0.7)));
    const auto cost = [](double truth, double q) { return cross_entropy({truth, 1 - truth}, {q, 1 - q}) * LN2; };
    checks.report("70% truth: saying 0.5, 0.7, 0.99 costs 0.693, 0.611, 1.389", near(cost(0.7, 0.5), 0.693, 5e-4) &&
                                                                                    near(cost(0.7, 0.7), 0.611, 5e-4) &&
                                                                                    near(cost(0.7, 0.99), 1.389, 5e-4));
    bool lowest = true, slope = true;
    for (double truth = 0.1; truth < 0.95; truth += 0.1)
        for (double q = 0.01; q < 0.995; q += 0.01) {
            lowest &= cost(truth, q) >= cost(truth, truth) - 1e-12;
            slope &=
                near((cost(truth, q + 1e-6) - cost(truth, q - 1e-6)) / 2e-6, -truth / q + (1 - truth) / (1 - q), 1e-3);
        }
    checks.report("the honest probability always costs least, and the slope is −p/q + (1 − p)/(1 − q)",
                  lowest && slope);
    const std::vector<std::vector<double>> log = {
        {std::log(44), 0.023, 44}, {2.979, 0.05, 20}, {1.02, 0.36, 2.8}, {0.925, 0.40, 2.5}, {0.236, 0.79, 1.3}};
    bool table = true;
    for (const auto& row : log)
        table &= near(std::exp(-row[0]), row[1], 5e-3) && near(std::exp(row[0]), row[2], row[2] > 10 ? 0.5 : 0.05);
    checks.report("reading a log: 2.3%, 5%, 36%, 40%, 79% and perplexities 44, 20, 2.8, 2.5, 1.3", table);
    const double letters = 2.332 / LN2 / 1.002, pieces = 5.984 / LN2 / 3.124;
    checks.report("bits per byte: 3.36 for characters, 2.76 for BPE, a file of 35%",
                  near(letters, 3.36, 5e-3) && near(pieces, 2.76, 5e-3) && near(pieces / 8, 0.35, 5e-3));
    const auto loss = [](const std::vector<double>& right) {
        double s = 0;
        for (const double x : right) s -= std::log(x);
        return s / static_cast<double>(right.size());
    };
    checks.report("two right of four: loss 0.71; three right of four: 1.73, with one mistake of 6.9",
                  near(loss({0.6, 0.6, 0.4, 0.4}), 0.71, 5e-3) && near(loss({0.99, 0.99, 0.99, 0.001}), 1.73, 5e-3) &&
                      near(-std::log(0.001), 6.9, 0.05));
    checks.report("your turn: 1.073 nats, 1.55 bits, perplexity 2.92",
                  near(loss({0.5, 0.8, 0.1}), 1.073, 5e-4) && near(loss({0.5, 0.8, 0.1}) / LN2, 1.55, 5e-3) &&
                      near(std::exp(loss({0.5, 0.8, 0.1})), 2.92, 5e-3));

    const Text story = split_text(read_file(repo_path("information/story.txt")));
    const auto model = [&](int back, double doubt) { return LetterModel(story.known, back, doubt, story.alphabet); };
    double total = 0;
    for (const double x : model(3, 1).next("the older sis")) total += x;
    checks.report("the letter model: probabilities of all next characters add up to 1", near(total, 1));
    std::vector<double> known, fresh;
    for (int k = 0; k <= 6; ++k) {
        known.push_back(model(k, 1).loss(story.known));
        fresh.push_back(model(k, 1).loss(story.fresh));
    }
    checks.report("looking back further: always better on known text, best at 2 characters on new text",
                  std::is_sorted(known.rbegin(), known.rend()) &&
                      std::min_element(fresh.begin(), fresh.end()) - fresh.begin() == 2,
                  f("new text {:.2f}, {:.2f}, {:.2f}, {:.2f}", fresh[1], fresh[2], fresh[3], fresh[6]));
    checks.report("known text 2.99 to 0.18, new text at best 1.90",
                  near(known[0], 2.99, 5e-3) && near(known[6], 0.18, 5e-3) && near(fresh[2], 1.90, 5e-3));
    checks.report("a model that is too sure of itself is worse than knowing nothing: 4.89 > 3.74",
                  near(model(6, 0.01).loss(story.fresh), 4.89, 5e-3) &&
                      near(std::log(static_cast<double>(story.alphabet.size())), 3.74, 5e-3));
    checks.report("log loss of a yes/no prediction: one of the two terms is 0",
                  near(cross_entropy({1, 0}, {0.8, 0.2}) * LN2, -std::log(0.8)) &&
                      near(cross_entropy({0, 1}, {0.8, 0.2}) * LN2, -std::log(1 - 0.8)));
}

void check_kl(Checks& checks, Generator& rng) {
    checks.section("5. Kullback-Leibler divergence");
    checks.report("the wrong belief: 2.625 questions instead of 1.75, 0.875 more",
                  near(cross_entropy(LETTERS, OPPOSITE), 2.625) &&
                      near(0.5 * 3 + 0.25 * 3 + 0.125 * 2 + 0.125 * 1, 2.625) && near(kl(LETTERS, OPPOSITE), 0.875));
    checks.report("knowing nothing costs 2 questions; the wrong belief is like 6.2 equal choices",
                  near(cross_entropy(LETTERS, Dist(4, 0.25)), 2) && near(std::pow(2, 2.625), 6.2, 0.05));
    checks.report(
        "term by term 1 + 0.25 − 0.125 − 0.25 = 0.875 bits = 0.607 nats",
        near(0.5 * std::log2(4) + 0.25 * std::log2(2) + 0.125 * std::log2(0.5) + 0.125 * std::log2(0.25), 0.875) &&
            near(0.875 * LN2, 0.607, 5e-4));
    checks.report("0.1 nats: 10% more choices", near(std::exp(0.1), 1.105, 5e-4));
    bool below = true;
    for (double x = 0.01; x < 20; x += 0.01)
        below &= std::log(x) <= x - 1 + 1e-15 && (near(x, 1, 1e-6) || std::log(x) < x - 1);
    checks.report("ln x stays below x − 1 and touches it only at 1", below && near(std::log(1), 0));
    double middle = 0;
    std::vector<double> terms;
    for (std::size_t i = 0; i < 4; ++i) {
        terms.push_back(LETTERS[i] * (OPPOSITE[i] / LETTERS[i] - 1));
        middle += terms.back();
    }
    checks.report("the middle terms are −0.375, −0.125, 0.125, 0.375 and cancel",
                  terms == std::vector<double>{-0.375, -0.125, 0.125, 0.375} && near(middle, 0));
    bool positive = true, split = true, both = true, limits = true, zero = true;
    for (int run = 0; run < 3000; ++run) {
        const int n = static_cast<int>(rng.integers(2, 7));
        const Dist p = random_dist(rng, n), q = random_dist(rng, n);
        positive &= kl(p, q) > 0;
        zero &= near(kl(p, p), 0);
        split &= near(cross_entropy(p, q), entropy(p) + kl(p, q));
        both &= near(psi(p, q), (kl(p, q) + kl(q, p)) * LN2) && near(psi(p, q), psi(q, p));
        double largest = 0;  // the largest difference of probability over all events
        for (int event = 0; event < 1 << n; ++event) {
            double d = 0;
            for (int i = 0; i < n; ++i)
                if (event >> i & 1) d += p[static_cast<std::size_t>(i)] - q[static_cast<std::size_t>(i)];
            largest = std::max(largest, d);
        }
        limits &= near(total_variation(p, q), largest) && total_variation(p, q) <= 1;
    }
    checks.report("KL is positive for different and 0 for equal distributions (3,000 random pairs)", positive && zero);
    checks.report("also if the belief gives something to outcomes that never come",
                  near(kl({0.5, 0.5, 0}, {0.4, 0.4, 0.2}), std::log2(1.25)));
    checks.report("cross-entropy = entropy + KL", split);
    checks.report("PSI is KL in both directions, added up", both);
    checks.report("total variation is the largest difference that any event can have",
                  limits && near(total_variation(LETTERS, OPPOSITE), 0.5) && near(total_variation({0, 1}, {1, 0}), 1));
    checks.report("50/50 to 60/40: PSI 0.018 + 0.022 = 0.04", near(0.1 * std::log(1.2), 0.018, 5e-4) &&
                                                                  near(-0.1 * std::log(0.8), 0.022, 5e-4) &&
                                                                  near(psi({0.6, 0.4}, {0.5, 0.5}), 0.04, 1e-3));
    const auto noise = [&](int groups, int n, int m,
                           int runs) {  // average PSI of samples from one distribution, and the share above 0.1
        double sum = 0, above = 0;
        const auto sample = [&](int size) {
            std::vector<double> c(static_cast<std::size_t>(groups), 0.0);
            for (int i = 0; i < size; ++i) ++c[static_cast<std::size_t>(rng.integers(0, groups))];
            for (double& x : c) x = std::max(x, 0.01);
            return shares(c);
        };
        for (int r = 0; r < runs; ++r) {
            const double v = psi(sample(n), m ? sample(m) : Dist(static_cast<std::size_t>(groups), 1.0 / groups));
            sum += v;
            above += v > 0.1;
        }
        return std::pair(sum / runs, above / runs);
    };
    const auto small = noise(10, 80, 0, 8000), large = noise(10, 400, 0, 4000), two = noise(10, 500, 250, 4000);
    checks.report("no change, 10 groups, 80 requests: PSI about 9/80 = 0.11, more than half above 0.1",
                  near(small.first, 9 / 80.0, 0.015) && small.second > 0.5,
                  f("{:.3f}, {:.0%} above", small.first, small.second));
    checks.report("400 requests: 9/400 and almost nothing above 0.1",
                  near(large.first, 9 / 400.0, 2e-3) && large.second < 0.001, f("{:.4f}", large.first));
    checks.report("two samples: (k − 1)(1/n + 1/m)", near(two.first, 9 * (1 / 500.0 + 1 / 250.0), 4e-3),
                  f("{:.4f} vs {:.4f}", two.first, 9 * (1 / 500.0 + 1 / 250.0)));
    const auto ten_each = noise(20, 200, 200, 4000), few_each = noise(20, 50, 50, 4000);
    checks.report("the formula is close with 10 requests per group and much too low with 2.5",
                  near(ten_each.first / 0.19, 1, 0.1) && few_each.first > 1.5 * 0.76,
                  f("{:.3f} for 0.19, {:.2f} for 0.76", ten_each.first, few_each.first));
    checks.report("not symmetric: 0.51 and 0.37 nats", near(kl({0.5, 0.5}, {0.9, 0.1}) * LN2, 0.51, 5e-3) &&
                                                           near(kl({0.9, 0.1}, {0.5, 0.5}) * LN2, 0.37, 5e-3));
    checks.report("an impossible thing that happens costs infinitely much", std::isinf(kl({0.5, 0.5}, {1, 0})));
    checks.report("your turn: 0.5 − 0.29 = 0.21 bits, 0.14 nats",
                  near(kl({0.5, 0.5}, {0.25, 0.75}), 0.21, 5e-3) && near(std::log2(0.5 / 0.75), -0.585, 5e-4) &&
                      near(kl({0.5, 0.5}, {0.25, 0.75}) * LN2, 0.14, 5e-3));
}

void check_shared(Checks& checks, Generator& rng) {
    checks.section("6. Shared information and rare words");
    const auto idf = [](double N, double df) { return std::log(1 + (N - df + 0.5) / (df + 0.5)); };
    checks.report("8 documents: 0, 1 and 3 bits",
                  near(std::log2(8 / 8.0), 0) && near(std::log2(8 / 4.0), 1) && near(std::log2(8 / 1.0), 3));
    bool same = true;
    for (double N = 1; N < 400; N += 7)
        for (double df = 0; df <= N; df += 3) same &= near(idf(N, df), std::log((N + 1) / (df + 0.5)));
    checks.report("the idf of BM25 is ln((N + 1) / (df + 0.5))", same);
    checks.report("alibi 4.52, attention 1.13: 4 times, though it is 34 times rarer",
                  near(idf(319, 3), 4.52, 5e-3) && near(idf(319, 103), 1.13, 5e-3) &&
                      near(idf(319, 3) / idf(319, 103), 4, 0.05) && near(103 / 3.0, 34, 0.5));
    const auto part = [](double tf, double length) { return tf * 2.2 / (tf + 1.2 * (1 - 0.75 + 0.75 * length)); };
    checks.report(
        "repetitions count 1, 1.38, 2.08 and never more than 2.2",
        near(part(1, 1), 1) && near(part(2, 1), 1.38, 6e-3) && near(part(20, 1), 2.08, 5e-3) && part(1e6, 1) < 2.2);
    checks.report("PMI of new york: factor 50, 5.6 bits = 9.97 − 4.32",
                  near(0.0005 / (0.01 * 0.001), 50) && near(std::log2(50), 5.64, 5e-3) &&
                      near(surprise(0.001), 9.97, 5e-3) && near(surprise(0.0005 / 0.01), 4.32, 5e-3) &&
                      near(9.97 - 4.32, 5.64, 0.011));
    const std::vector<Dist> umbrella = {{3.0 / 8, 1.0 / 8}, {1.0 / 8, 3.0 / 8}};
    checks.report("umbrella: 6/8 · 0.585 − 2/8 · 1 = 0.19 bits = 1 − 0.811",
                  near(mutual_information(umbrella), 0.19, 5e-3) &&
                      near(6 / 8.0 * std::log2(1.5) - 2 / 8.0, mutual_information(umbrella)) &&
                      near(1 - entropy(0.75), mutual_information(umbrella)) && near(std::log2(1.5), 0.585, 5e-4));
    bool never_negative = true, drop = true, independent = true;
    for (int run = 0; run < 2000; ++run) {
        const Dist cells = random_dist(rng, 12);
        std::vector<Dist> joint(3), apart(3);
        Dist column(4, 0.0);
        double after = 0;
        for (std::size_t x = 0; x < 3; ++x) {
            joint[x].assign(cells.begin() + static_cast<std::ptrdiff_t>(4 * x),
                            cells.begin() + static_cast<std::ptrdiff_t>(4 * x + 4));
            const double row = std::accumulate(joint[x].begin(), joint[x].end(), 0.0);
            after += row * entropy(shares(joint[x]));
            for (std::size_t y = 0; y < 4; ++y) column[y] += joint[x][y];
        }
        const Dist a = random_dist(rng, 3);
        for (std::size_t x = 0; x < 3; ++x)
            for (const double c : column) apart[x].push_back(a[x] * c);
        never_negative &= mutual_information(joint) >= 0;
        drop &= near(mutual_information(joint), entropy(column) - after);
        independent &= near(mutual_information(apart), 0);
    }
    checks.report(
        "mutual information: never negative, 0 for independent things, the drop in entropy (2,000 random tables)",
        never_negative && drop && independent);
    const ArrD x = ArrD::of({-1, 0, 1});
    const std::vector<Dist> square = {{0, 1.0 / 3}, {1.0 / 3, 0}, {0, 1.0 / 3}};  // X = -1, 0, 1 and Y = X² = 0 or 1
    checks.report("X and X²: 0.92 bits although the correlation is 0",
                  near(mutual_information(square), 0.92, 5e-3) && near(mean(x * x * x) - mean(x) * mean(x * x), 0));

    // Pick the right one of N passages: with the best possible scores, ln N − loss stays below the mutual information.
    const std::vector<Dist> pairs = {{0.4, 0.05, 0.05}, {0.05, 0.4, 0.05}};
    const Dist passage = {0.45, 0.45, 0.10};
    const double shared = mutual_information(pairs) * LN2;
    std::vector<double> bound;
    for (const int N : {2, 8, 64}) {
        double loss = 0;
        const int runs = 20000;
        for (int r = 0; r < runs; ++r) {
            const std::size_t q = rng.random() < 0.5 ? 0 : 1,
                              right = static_cast<std::size_t>(rng.choice(shares(pairs[q])));
            const auto score = [&](std::size_t p) {
                return pairs[q][p] / passage[p];
            };  // P(q, p) / P(p): any factor that depends only on q cancels
            double all = score(right);
            for (int i = 1; i < N; ++i) all += score(static_cast<std::size_t>(rng.choice(passage)));
            loss -= std::log(score(right) / all);
        }
        bound.push_back(std::log(N) - loss / runs);
    }
    checks.report("ln N − loss is a lower bound that gets better with N",
                  bound[0] < bound[1] && bound[1] < bound[2] && bound[2] <= shared + 0.01,
                  f("{:.3f}, {:.3f}, {:.3f} ≤ {:.3f} nats", bound[0], bound[1], bound[2], shared));
    checks.report("128 passages: at most 4.85 nats", near(std::log(128), 4.85, 5e-3));
    checks.report("of the: 0.18% by chance, factor 2.8, 1.5 bits", near(0.03 * 0.06, 0.0018) &&
                                                                       near(0.005 / 0.0018, 2.8, 0.05) &&
                                                                       near(std::log2(0.005 / 0.0018), 1.5, 0.05));
    checks.report("two words that occur once, side by side, get the highest PMI, log2 N",
                  near(std::log2((1 / 1000.0) / (1 / 1000.0 / 1000)), std::log2(1000)));
    checks.report("your turn: 2 + 7 = 9 bits leave 2 of 1,024 documents",
                  near(std::log2(1024 / 256.0) + std::log2(1024 / 8.0), 9) && 1024 >> 9 == 2 &&
                      near(1024 * (256 / 1024.0) * (8 / 1024.0), 2));
}

void check_the_rest(Checks& checks) {
    checks.section("7. Common mistakes, mixed practice, interview check");
    checks.report("81% has 0.3 bits; probabilities 1 and 1/400 give perplexity 20",
                  near(surprise(0.81), 0.3, 5e-3) && near(std::exp(std::log(400) / 2), 20));
    checks.report("1: 4.16 / 4 = 1.04 nats, perplexity 2.83",
                  near(6 * LN2, 4.16, 5e-3) && near(std::exp(6 * LN2 / 4), 2.83, 5e-3));
    checks.report("2: 0.0144 + 0.0664 = 0.081 bits",
                  near(surprise(0.99), 0.0145, 5e-5) && near(0.99 * surprise(0.99), 0.0144, 5e-5) &&
                      near(0.01 * surprise(0.01), 0.0664, 5e-5) && near(entropy(0.99), 0.081, 5e-4));
    checks.report("3: 1.125 is too much, 1 is possible",
                  near(0.5 + 0.25 + 3 / 8.0, 1.125) && near(0.5 + 0.25 + 0.125 + 2 / 16.0, 1) &&
                      code_words({1, 2, 3, 4, 4}) == std::vector<std::string>{"0", "10", "110", "1110", "1111"});
    checks.report("4: 17 characters of 6 bits, 102 bits", std::ceil(100 / 6.0) == 17 && 17 * 6 == 102);
    checks.report("5: factor 50, 5.6 bits, 5%",
                  near(1 / 0.02, 50) && near(50 * 0.001, 0.05) && near(100 / 2000.0, 0.05));
    checks.report("6: 0.48 nats, perplexity 1.62; the average of the perplexities is 3.11",
                  near(0.9 * 0.2 + 0.1 * 3, 0.48) && near(std::exp(0.48), 1.62, 5e-3) &&
                      near(0.9 * std::exp(0.2) + 0.1 * std::exp(3), 3.11, 5e-3) && near(std::exp(0.2), 1.22, 5e-3) &&
                      near(std::exp(3), 20.09, 5e-3));
    const double other = surprise(0.1 / 199), row = 0.9 * surprise(0.9) + 0.1 * other;
    checks.report("7: 8 bits or 1 GB; 1.23 bits or 154 MB",
                  std::ceil(std::log2(200)) == 8 && near(std::log2(200), 7.6, 0.05) &&
                      near(surprise(0.9), 0.152, 5e-4) && near(other, 10.96, 5e-3) && near(row, 1.23, 5e-3) &&
                      near(row * 1e9 / 8 / 1e6, 154, 0.5));
    checks.report("8: 0.96 against 1.59 bits per byte",
                  near(3.0 / LN2 / 4.5, 0.96, 5e-3) && near(1.1 / LN2, 1.59, 5e-3));
    checks.report("9: noise 0.04 with 50 scores, 0.0004 with 5,000",
                  near(1 / 50.0 + 1 / 50.0, 0.04) && near(2 / 5000.0, 0.0004));
    checks.report("interview: perplexity 2.72; 2.89 bits per token, 0.72 bits per byte",
                  near(std::exp(1), 2.72, 5e-3) && near(2.0 / LN2, 2.89, 5e-3) && near(2.0 / LN2 / 4, 0.72, 5e-3));
}

}  // namespace

int main() {
    Checks checks("Information");
    Generator rng(0);
    check_surprise(checks);
    check_entropy(checks, rng);
    check_codes(checks, rng);
    check_cross_entropy(checks);
    check_kl(checks, rng);
    check_shared(checks, rng);
    check_the_rest(checks);
    return checks.finish();
}
