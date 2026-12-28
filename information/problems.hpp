#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <bit>
#include <cmath>

#include "review/problem.hpp"

namespace information {

using namespace lab;
using review::Problem;

// ---------------------------------------------------------------- surprise in bits

inline Problem questions_for_n(Random& rng) {
    const int n = static_cast<int>(rng.randint(5, 900)) * (rng.random() < 0.5 ? 1 : 100) + 1;
    const int k = static_cast<int>(std::bit_width(static_cast<unsigned>(n - 1)));
    return {f("One of {:,} servers is broken, and each one is equally suspicious. A test tells you whether the broken "
              "one is in a group that you choose. How many tests do you need so that you ALWAYS find it?",
              n),
            static_cast<double>(k), "tests",
            f("Every test halves what is left, so you need log2 {:,} = {:.3f} tests, rounded up: {}.\nCheck: 2^{} = "
              "{:,} is too small, 2^{} = {:,} is enough.",
              n, std::log2(n), k, k - 1, 1 << (k - 1), k, 1 << k)};
}

inline Problem random_token(Random& rng) {
    const std::vector<std::pair<std::string, int>> alphabets = {{"digits", 10},
                                                                {"hexadecimal digits", 16},
                                                                {"small letters", 26},
                                                                {"letters and digits (62 different ones)", 62},
                                                                {"base64 characters (64 different ones)", 64}};
    const auto& [name, size] = rng.choice(alphabets);
    const int length = static_cast<int>(rng.randint(6, 24));
    const double x = length * std::log2(size);
    return {f("A token consists of {} random {}. How many bits is that?", length, name), x, "bits",
            f("One character is one of {} equally likely ones: log2 {} = {:.3f} bits.\nIndependent characters add up: "
              "{} × {:.3f} = {:.1f} bits.",
              size, size, std::log2(size), length, std::log2(size), x)};
}

inline Problem log_to_probability(Random& rng) {
    const double nats = static_cast<double>(rng.randint(2, 45)) / 10, x = 100 * std::exp(-nats);
    return {f("A training log shows a loss of {:.1f} nats for one token. Which probability had the model given to this "
              "token, in %?",
              nats),
            x, "%", f("The loss is −ln p, so p = e^(−{:.1f}) = {:.4f}, that is {:.3g}%.", nats, x / 100, x)};
}

// ---------------------------------------------------------------- entropy

inline Problem entropy_of_an_answer(Random& rng) {
    const int pct = static_cast<int>(rng.randint(55, 99));
    const double p = pct / 100.0, a = -std::log2(p), b = -std::log2(1 - p), x = p * a + (1 - p) * b;
    return {f("A health check says \"ok\" in {}% of all cases. What is the entropy of one answer, in bits?", pct), x,
            "bits",
            f("Surprise of \"ok\": log2(1/{:.2f}) = {:.3f} bits. Surprise of \"failed\": log2(1/{:.2f}) = {:.3f} "
              "bits.\nThe average: {:.2f} × {:.3f} + {:.2f} × {:.3f} = {:.3f} bits.",
              p, a, 1 - p, b, p, a, 1 - p, b, x)};
}

inline Problem average_questions(Random& rng) {
    const std::vector<std::vector<int>> powers = {{1, 2, 3, 3},    {1, 3, 3, 3, 3},    {2, 2, 2, 3, 3},
                                                  {1, 2, 3, 4, 4}, {2, 2, 3, 3, 3, 3}, {1, 2, 4, 4, 4, 4}};
    std::vector<int> k = rng.choice(powers);
    rng.shuffle(k);
    std::vector<std::string> given, terms;
    double x = 0;
    for (std::size_t i = 0; i < k.size(); ++i) {
        const int n = 1 << k[i];
        given.push_back(f("{} in 1/{}", std::string(1, static_cast<char>('A' + i)), n));
        terms.push_back(f("1/{}·{}", n, k[i]));
        x += static_cast<double>(k[i]) / n;
    }
    return {f("A column holds these codes, with these shares of the rows: {}. With the best yes/no questions, how many "
              "do you need on average to find the code of a random row?",
              join(given, ", ")),
            x, "questions",
            f("A code with the share 1/2 is worth 1 question, 1/4 is worth 2, 1/8 is worth 3, 1/16 is worth 4. Average "
              "them:\n{} = {:.4g}. This is the entropy in bits.",
              join(terms, " + "), x)};
}

inline Problem first_loss(Random& rng) {
    const int v =
        rng.random() < 0.5 ? static_cast<int>(rng.randint(26, 256)) : static_cast<int>(rng.randint(2, 128)) * 1000;
    const double x = std::log(v);
    return {f("A language model has a vocabulary of {:,} tokens and has not learned anything yet. Which loss should "
              "the log show at the first step, in nats per token?",
              v),
            x, "nats",
            f("It gives every token about the same probability, 1/{:,}. The surprise is −ln(1/{:,}) = ln {:,} = {:.3f} "
              "nats, whatever token comes.",
              v, v, v, x)};
}

// ---------------------------------------------------------------- codes and compression

inline Problem usual_case_one_bit(Random& rng) {
    const int zero = static_cast<int>(rng.randint(60, 98)), bits = static_cast<int>(rng.randint(5, 16));
    const double x = zero / 100.0 + (100 - zero) / 100.0 * bits;
    return {f("A code writes the value 0 with 1 bit and every other value with {} bits. {}% of all values are 0. How "
              "many bits does a value need on average?",
              bits, zero),
            x, "bits",
            f("Each length times its share: {:.2f} × 1 + {:.2f} × {} = {:.4g} bits.", zero / 100.0,
              (100 - zero) / 100.0, bits, x)};
}

inline Problem varint_bytes(Random& rng) {
    const int bits = static_cast<int>(rng.randint(5, 40));
    const u64 n = (u64{1} << (bits - 1)) + static_cast<u64>(rng.below(i64{1} << (bits - 1)));
    const int x = (bits + 6) / 7;
    return {f("A varint stores 7 bits of a number in every byte. How many bytes does the number {:,} need?", n),
            static_cast<double>(x), "bytes",
            f("The number needs {} binary digits, because 2^{} ≤ {:,} < 2^{}.\n{} / 7 = {:.2f}, rounded up: {}.", bits,
              bits - 1, n, bits, bits, bits / 7.0, x)};
}

inline Problem packed_column(Random& rng) {
    const int values = static_cast<int>(rng.randint(3, 1500)), rows = static_cast<int>(rng.randint(1, 80)) * 10;
    const int bits = static_cast<int>(std::bit_width(static_cast<unsigned>(values - 1)));
    const double x = rows * bits / 8.0;
    return {
        f("A column has {} million rows. Every row is one of {:,} different strings. You store the strings once and "
          "use the same small number of bits for every row. How many MB do the rows need?",
          rows, values),
        x, "MB",
        f("Bits to name one of {:,} things: log2 {:,} = {:.3f}, rounded up: {}.\n{} million × {} bits / 8 = {:.4g} MB.",
          values, values, std::log2(values), bits, rows, bits, x)};
}

inline Problem code_budget(Random& rng) {
    const int first = static_cast<int>(rng.randint(1, 2)), three = static_cast<int>(rng.randint(1, 3)),
              length = static_cast<int>(rng.randint(4, 9));
    const double left = 1 - std::pow(2.0, -first) - three / 8.0, x = left * std::pow(2.0, length);
    return {f("A prefix code already has one word of {} bit{} and {} word{} of 3 bits. How many words of {} bits can "
              "you still add?",
              first, first > 1 ? "s" : "", three, three > 1 ? "s" : "", length),
            x, "words",
            f("A word of n bits uses up 1/2^n of the budget 1.\nLeft: 1 − 1/{} − {}/8 = {:g}. A word of {} bits costs "
              "1/{}, so {:g} × {} = {:g} of them fit.",
              1 << first, three, left, length, 1 << length, left, 1 << length, x)};
}

// ---------------------------------------------------------------- cross-entropy and perplexity

inline Problem loss_of_three(Random& rng) {
    const std::vector<double> menu = {0.95, 0.9, 0.8, 0.7, 0.6, 0.5, 0.4, 0.3, 0.2, 0.1, 0.05, 0.01};
    double sum = 0;
    std::vector<std::string> given, terms;
    for (int i = 0; i < 3; ++i) {
        const double p = rng.choice(menu);
        sum -= std::log(p);
        given.push_back(f("{:g}", p));
        terms.push_back(f("{:.3f}", -std::log(p)));
    }
    return {f("A language model gave the three tokens that really came the probabilities {}. What is the loss, in nats "
              "per token?",
              join(given, ", ")),
            sum / 3, "nats",
            f("−ln of each one: {}. Together {:.3f}.\nThe loss is the average: {:.3f} / 3 = {:.3f} nats.",
              join(terms, ", "), sum, sum, sum / 3)};
}

inline Problem perplexity_from_loss(Random& rng) {
    const bool in_bits = rng.random() < 0.4;
    const double loss = static_cast<double>(rng.randint(3, 40)) / 10,
                 x = in_bits ? std::pow(2.0, loss) : std::exp(loss);
    return {
        f("A model has a loss of {:.1f} {} per token. What is its perplexity?", loss, in_bits ? "BITS" : "nats"), x, "",
        in_bits
            ? f("Perplexity is the number of equally likely choices with this surprise. In bits: 2^{:.1f} = {:.4g}.",
                loss, x)
            : f("Perplexity is the number of equally likely choices with this surprise. In nats: e^{:.1f} = {:.4g}.",
                loss, x)};
}

inline Problem bits_per_byte(Random& rng) {
    const double loss = static_cast<double>(rng.randint(12, 65)) / 10,
                 bytes = static_cast<double>(rng.randint(20, 50)) / 10, x = loss / std::log(2) / bytes;
    return {
        f("A model has a loss of {:.1f} nats per token. Its tokens have {:.1f} bytes on average. How many bits per "
          "byte is that?",
          loss, bytes),
        x, "bits per byte",
        f("Nats to bits: {:.1f} / 0.693 = {:.3f} bits per token.\nShared by {:.1f} bytes: {:.3f} / {:.1f} = {:.3f}.",
          loss, loss / std::log(2), bytes, loss / std::log(2), bytes, x)};
}

inline Problem reading_a_log(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "From epoch 10 to epoch 40 the validation accuracy rises from 83% to 87%, but the validation loss rises "
            "too, from 0.67 to 0.90. How can both be true?",
            0,
            "",
            "Accuracy only asks whether the best guess is right. The loss asks how surprised the model is. A mistake "
            "made with 99.9% confidence costs 6.9 nats, more than many good answers can make up for.",
            0.02,
            {"The model has become very sure of itself, also where it is wrong.",
             "The accuracy is measured on other data than the loss.", "The learning rate is too small.",
             "A higher loss always means more mistakes, so one number must be wrong."}};
    if (choice == 1)
        return {
            "Model X: 5.2 nats per token, 4 bytes per token. Model Y: 1.6 nats per character, 1 byte per character. "
            "Which one predicts the text better?",
            0,
            "",
            "Per byte: X has 5.2 / 0.693 / 4 = 1.88 bits, Y has 1.6 / 0.693 = 2.31 bits. Losses per token of different "
            "tokenizers can't be compared.",
            0.02,
            {"X, because it has fewer bits per byte.", "Y, because its loss is smaller.", "Both are equal.",
             "X, because long tokens are always better."}};
    return {
        "In the first step a model with 50,000 tokens shows a loss of 25 nats per token. ln 50,000 is 10.8. What does "
        "that tell you?",
        0,
        "",
        "A model that knows nothing should give every token about the same probability and pay ln V. A much larger "
        "first loss means that it starts with strong and wrong opinions, usually because the starting weights are too "
        "large.",
        0.02,
        {"The model starts sure and wrong: check the starting weights.", "Nothing: the first loss is always random.",
         "The vocabulary is too small.", "The model has already learned something."}};
}

// ---------------------------------------------------------------- Kullback-Leibler divergence

inline Problem wrong_belief(Random& rng) {
    const int truth = static_cast<int>(rng.randint(1, 9)) * 10;
    int belief = truth;
    while (std::abs(belief - truth) < 20) belief = static_cast<int>(rng.randint(1, 19)) * 5;
    const double p = truth / 100.0, q = belief / 100.0, a = std::log2(p / q), b = std::log2((1 - p) / (1 - q)),
                 x = p * a + (1 - p) * b;
    return {f("It rains on {}% of all days, but you believe that it rains on {}%. How many bits of extra surprise does "
              "this wrong belief cost you per day?",
              truth, belief),
            x, "bits",
            f("KL: the average of log2(truth / belief), weighted with the truth.\n{:.2f} × log2({:.2f}/{:.2f}) + "
              "{:.2f} × log2({:.2f}/{:.2f}) = {:.2f} × {:.3f} + {:.2f} × {:.3f} = {:.3f} bits.",
              p, p, q, 1 - p, 1 - p, 1 - q, p, a, 1 - p, b, x),
            0.03};
}

inline Problem psi_two_groups(Random& rng) {
    const int before = static_cast<int>(rng.randint(3, 17)) * 5;
    int now = before;
    while (std::abs(now - before) < 8) now = static_cast<int>(rng.randint(5, 95));
    const double e = before / 100.0, a = now / 100.0,
                 x = (a - e) * std::log(a / e) + (e - a) * std::log((1 - a) / (1 - e));
    return {
        f("Last month {}% of the requests came from phones and {}% from computers. This month it is {}% and {}%. What "
          "is the population stability index (PSI)?",
          before, 100 - before, now, 100 - now),
        x, "",
        f("For each group: (now − before) × ln(now / before).\nPhones: {:.2f} × ln({:.2f}/{:.2f}) = {:.4f}. Computers: "
          "{:.2f} × ln({:.2f}/{:.2f}) = {:.4f}.\nTogether {:.4g}. (Common limits: look above 0.1, act above 0.25.)",
          a - e, a, e, (a - e) * std::log(a / e), e - a, 1 - a, 1 - e, (e - a) * std::log((1 - a) / (1 - e)), x),
        0.03};
}

inline Problem psi_noise(Random& rng) {
    const int groups = static_cast<int>(rng.randint(5, 20)), n = static_cast<int>(rng.randint(8, 40)) * 25,
              m = static_cast<int>(rng.randint(8, 40)) *
                  25;  // 10 or more in a group: with fewer the formula is too low
    const double x = (groups - 1) * (1.0 / n + 1.0 / m);
    return {f("You compare {} requests of today with {} requests of last month in {} groups. Nothing has changed. "
              "About which PSI do you see on average, by chance alone?",
              n, m, groups),
            x, "",
            f("(groups − 1) × (1/n + 1/m) = {} × (1/{} + 1/{}) = {:.4g}.{}", groups - 1, n, m, x,
              x > 0.1 ? " That is above the usual limit of 0.1: a false alarm." : ""),
            0.03};
}

inline Problem which_direction(Random& rng) {
    if (rng.random() < 0.5)
        return {"Reality is p, your model believes q. For some outcome q is 0 but p is 0.01. What is KL(p, q)?",
                0,
                "",
                "The term p·ln(p/q) divides by 0. In words: you called something impossible, and it happens. That is "
                "why programs keep a small minimum under every probability.",
                0.02,
                {"Infinite.", "0, because this outcome is rare.", "0.01.", "Negative."}};
    return {
        "A model has the loss 1.9 nats per token on a text whose entropy is 1.4 nats per token. What is true?",
        0,
        "",
        "Loss = entropy + KL. The entropy is in the text, no model can avoid it. The rest is the mistake of the model.",
        0.02,
        {"Its KL divergence is 0.5 nats, and no training can bring the loss below 1.4.",
         "With more training the loss can reach 0.", "Its KL divergence is 3.3 nats.",
         "The model is better than the text."}};
}

// ---------------------------------------------------------------- shared information and rare words

inline Problem rare_word(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 90)) * 1000, df = static_cast<int>(rng.randint(2, 900));
    const double x = std::log(static_cast<double>(n) / df);
    return {f("{:,} of {:,} documents contain the word \"timeout\". What is its idf, ln(N / df)?", df, n), x, "nats",
            f("The surprise of finding the word in a random document:\nln({:,} / {:,}) = ln {:.4g} = {:.3f} nats.", n,
              df, static_cast<double>(n) / df, x)};
}

inline Problem both_words(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 5)), b = static_cast<int>(rng.randint(2, 6)),
              extra = static_cast<int>(rng.randint(1, 6));
    const int n = 1 << (a + b + extra);
    return {f("Of {:,} documents, {:,} contain the word \"cache\" and {:,} contain \"raft\". How many contain both, if "
              "the two words have nothing to do with each other?",
              n, n >> a, n >> b),
            static_cast<double>(1 << extra), "documents",
            f("\"cache\" is worth log2({:,} / {:,}) = {} bits, \"raft\" {} bits. For independent words the bits add "
              "up: {}.\n{} halvings of {:,} leave {}.",
              n, n >> a, a, b, a + b, a + b, n, 1 << extra)};
}

inline Problem pmi_of_a_pair(Random& rng) {
    const int a = static_cast<int>(rng.randint(1, 8)), b = static_cast<int>(rng.randint(1, 8));
    const int times =
        static_cast<int>(rng.randint(3, std::min(60, 90 / a)));  // both together can't be more common than B alone
    const double pa = a / 100.0, pb = b / 1000.0, both = pa * pb * times, x = std::log2(times);
    return {f("An error A appears in {:.2g}% of all requests, an error B in {:.2g}%. Both together appear in {:.4g}%. "
              "What is the pointwise mutual information of A and B, in bits?",
              100 * pa, 100 * pb, 100 * both),
            x, "bits",
            f("By chance alone they would meet in {:.2g}% of {:.2g}%, that is {:.4g}% of the requests.\nIn reality it "
              "is {} times as often: log2 {} = {:.3f} bits.",
              100 * pa, 100 * pb, 100 * pa * pb, times, times, x),
            0.03};
}

inline Problem repeated_word(Random& rng) {
    const int tf = static_cast<int>(rng.randint(2, 25));
    const double idf = static_cast<double>(rng.randint(8, 60)) / 10, part = 2.2 * tf / (tf + 1.2), x = idf * part;
    return {f("A query word has the idf {:.1f} and occurs {} times in a document of average length. How many points "
              "does it add to the BM25 score? (k1 = 1.2, so tf counts as 2.2·tf / (tf + 1.2))",
              idf, tf),
            x, "",
            f("{} occurrences count as 2.2 × {} / {:.1f} = {:.3f}, not as {}.\n{:.1f} × {:.3f} = {:.4g}.", tf, tf,
              tf + 1.2, part, tf, idf, part, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"information#surprise-in-bits", "questions-for-n", questions_for_n},
            {"information#surprise-in-bits", "random-token", random_token},
            {"information#surprise-in-bits", "log-to-probability", log_to_probability},
            {"information#entropy", "entropy-of-an-answer", entropy_of_an_answer},
            {"information#entropy", "average-questions", average_questions},
            {"information#entropy", "first-loss", first_loss},
            {"information#codes-and-compression", "usual-case-one-bit", usual_case_one_bit},
            {"information#codes-and-compression", "varint-bytes", varint_bytes},
            {"information#codes-and-compression", "packed-column", packed_column},
            {"information#codes-and-compression", "code-budget", code_budget},
            {"information#cross-entropy-and-perplexity", "loss-of-three", loss_of_three},
            {"information#cross-entropy-and-perplexity", "perplexity-from-loss", perplexity_from_loss},
            {"information#cross-entropy-and-perplexity", "bits-per-byte", bits_per_byte},
            {"information#cross-entropy-and-perplexity", "reading-a-log", reading_a_log},
            {"information#kullback-leibler-divergence", "wrong-belief", wrong_belief},
            {"information#kullback-leibler-divergence", "psi-two-groups", psi_two_groups},
            {"information#kullback-leibler-divergence", "psi-noise", psi_noise},
            {"information#kullback-leibler-divergence", "which-direction", which_direction},
            {"information#shared-information-and-rare-words", "rare-word", rare_word},
            {"information#shared-information-and-rare-words", "both-words", both_words},
            {"information#shared-information-and-rare-words", "pmi-of-a-pair", pmi_of_a_pair},
            {"information#shared-information-and-rare-words", "repeated-word", repeated_word}};
}

}  // namespace information
