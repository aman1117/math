/// From a guessing game to the loss of a language model, one step at a time.
///
///   step 1  find one of 8 numbers with yes/no questions: every answer halves what is left
///   step 2  a small chance is many halvings: surprise, in bits
///   step 3  four letters that are not equally common: the average surprise is the entropy
///   step 4  write the answers down as 0 and 1: a code, and compression
///   step 5  play with the wrong belief: cross-entropy, and the extra cost (KL divergence)
///   step 6  a language model plays the same game: loss, nats, perplexity
///
///     ./run information/guess_visual                       (press Enter to go to the next step)
///     ./run information/guess_visual --secret 3 --draws 100000
#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "information/letter_model.hpp"

using namespace information;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 74));
}

/// The numbers 1 to 8; those that are already excluded are shown as dots.
std::string candidates(int lo, int hi) {
    std::string s;
    for (int i = 1; i <= 8; ++i) s += i < lo || i > hi ? dim(" · ") : green(f(" {} ", i));
    return s;
}

void step_halving(int secret) {
    print("STEP 1: I think of a number from 1 to 8. You may only ask yes/no questions.\n");
    print("  Before you go on: how many questions do you need to be sure?\n");
    int lo = 1, hi = 8, asked = 0;
    print("  {:<28}{}   {} left", "", candidates(lo, hi), hi - lo + 1);
    while (lo < hi) {
        const int middle = (lo + hi) / 2;
        const bool yes = secret > middle;
        (yes ? lo : hi) = yes ? middle + 1 : middle;
        ++asked;
        print("  {:<20} {:<7}{}   {} left", f("\"Larger than {}?\"", middle), yes ? "yes" : "no", candidates(lo, hi),
              hi - lo + 1);
    }
    print("\n  {} questions, whatever the number is. Each answer removes half: 8, 4, 2, 1.", bold(f("{}", asked)));
    print("  One such fifty-fifty answer is one {}. Ten of them are enough for 1,024 numbers.", bold("bit"));
}

void step_surprise() {
    print("STEP 2: turn it around. How surprising is something that had the chance p?\n");
    print("  Count how many times you must halve 1 to get p.\n");
    print("  {:<34} {:>8} {:>7} {:>7}", "what you learn", "p", "bits", "nats");
    const std::vector<std::tuple<std::string, std::string, double>> news = {
        {"the sun came up", "1", 1},
        {"heads", "1/2", 0.5},
        {"your number is 6 (one of 8)", "1/8", 1.0 / 8},
        {"a request failed (1% do)", "0.01", 0.01},
        {"we have the same id (1 of 1,024)", "1/1024", 1.0 / 1024}};
    for (const auto& [what, chance, p] : news)
        print("  {:<34} {:>8} {:>7.2f} {:>7.2f}   {}", what, chance, surprise(p) + 0.0, -std::log(p) + 0.0,
              bar(surprise(p), 10, 20));
    print("\n  In a formula: surprise = log2(1/p) = -log2 p, measured in {}.", bold("bits"));
    print("  The ml repo uses the natural logarithm, -ln p. The unit is then the {}.", bold("nat"));
    print("  1 bit = {:.3f} nats, just as 1 inch = 2.54 cm: another ruler, the same length.", LN2);
}

/// Four letters, their true shares, and the number of questions each one needs if you ask in the
/// order A?, B?, C? (good) or D?, C?, B? (made for the opposite shares).
const std::string LETTERS = "ABCD";
const Dist TRUTH = {0.5, 0.25, 0.125, 0.125};
const std::vector<int> GOOD = {1, 2, 3, 3}, WRONG = {3, 3, 2, 1};

void step_entropy(const std::vector<i64>& drawn) {
    print("STEP 3: a bag of letters. Half are A, a quarter B, an eighth C, an eighth D.\n");
    print("  I draw one, you ask. Two questions are always enough for four letters. But you can do");
    print("  better: first \"Is it A?\", then \"Is it B?\", then \"Is it C?\"\n");
    print("  {:>6} {:>7} {:>11} {:>17}", "letter", "share", "questions", "surprise (bits)");
    for (std::size_t i = 0; i < 4; ++i)
        print("  {:>6} {:>7} {:>11} {:>17.0f}", LETTERS[i], std::vector<std::string>{"1/2", "1/4", "1/8", "1/8"}[i],
              GOOD[i], surprise(TRUTH[i]));
    double total = 0;
    for (const i64 i : drawn) total += GOOD[static_cast<std::size_t>(i)];
    print("\n  I drew {:,} letters. You needed {:.3f} questions on average, not 2.", drawn.size(),
          total / static_cast<double>(drawn.size()));
    print("  Exactly: 1/2·1 + 1/4·2 + 1/8·3 + 1/8·3 = {}. The average surprise is called {}.",
          green(f("{:.2f}", entropy(TRUTH))), bold("entropy"));
}

void step_code() {
    const std::vector<std::string> word = code_words(GOOD);
    print("STEP 4: write every yes as 0 and every no as 1. The answers become a code.\n");
    for (std::size_t i = 0; i < 4; ++i) print("  {}  {}", LETTERS[i], cyan(word[i]));
    const std::string message = "ABACADAB";
    std::string bits, spaced;
    for (const char c : message) {
        bits += word[LETTERS.find(c)];
        spaced += word[LETTERS.find(c)] + " ";
    }
    print("\n  {} becomes {}", message, cyan(bits));
    print("  {} bits for {} letters, {:.2f} each. Two bits per letter would need {}.", bits.size(), message.size(),
          static_cast<double>(bits.size()) / static_cast<double>(message.size()), 2 * message.size());
    print("\n  Read it back from the left. No comma is needed, because no word is the beginning of");
    print("  another one: {}", spaced);
    std::string back;
    for (const std::size_t i : decode(bits, word)) back += LETTERS[i];
    print("  {}. Short names for common things: that is compression.", back);
}

void step_wrong_belief(const std::vector<i64>& drawn) {
    const Dist believed = {0.125, 0.125, 0.25, 0.5};
    print("STEP 5: the same bag, but you believe the opposite: D is common, A is rare.\n");
    print("  So you ask \"Is it D?\" first, then \"Is it C?\", then \"Is it B?\"\n");
    double good = 0, wrong = 0;
    for (const i64 i : drawn) {
        good += GOOD[static_cast<std::size_t>(i)];
        wrong += WRONG[static_cast<std::size_t>(i)];
    }
    const double n = static_cast<double>(drawn.size()), h = entropy(TRUTH), ce = cross_entropy(TRUTH, believed);
    print("  believing the truth  {:.3f} questions  {}", good / n, green(bar(good / n, 3, 36)));
    print("  believing the wrong  {:.3f} questions  {}", wrong / n, red(bar(wrong / n, 3, 36)));
    print("\n  The bag decides how often each letter comes. Your belief decides what it costs.");
    print("  Exactly: 1/2·3 + 1/4·3 + 1/8·2 + 1/8·1 = {}: the {}.", bold(f("{:.3f}", ce)), bold("cross-entropy"));
    print("  {:.3f} = {:.3f} (nobody can avoid it) + {} (the price of your wrong belief).", ce, h,
          red(f("{:.3f}", kl(TRUTH, believed))));
    print("  The second part is the {}. It is 0 only if your belief is right.", bold("Kullback-Leibler divergence"));
}

void step_language_model() {
    const Text story = split_text(read_file(repo_path("information/story.txt")));
    const LetterModel model(story.known, 3, 1, story.alphabet);
    const std::string text = "the older sister";
    print("STEP 6: a language model plays the same game with the next character of a text.\n");
    print("  This small one has read a story and counted what follows which three characters.");
    print("  We show it \"{}\" one character at a time:\n", text);
    print("  {:<18} {:>5} {:>13} {:>9} {:>7}", "it has seen", "came", "it gave that", "nats", "bits");
    double nats = 0;
    for (std::size_t i = 4; i < text.size(); ++i) {
        const double p = model.probability(text, i);
        nats -= std::log(p);
        print("  {:<18} {:>5} {:>12.1%}  {:>8.2f} {:>7.2f}   {}", "\"" + text.substr(0, i) + "\"",
              f("{}", text[i] == ' ' ? "␣" : std::string(1, text[i])), p, -std::log(p), surprise(p),
              bar(surprise(p), 6, 24));
    }
    const double n = static_cast<double>(text.size() - 4), loss = nats / n;
    print("\n  The {} is the average surprise: {:.2f} nats per character ({:.2f} bits).", bold("loss"), loss,
          loss / LN2);
    print("  {} = e^loss = {:.2f}: on average it was as unsure as in a fair choice among", bold("perplexity"),
          std::exp(loss));
    print("  {:.2f} characters. Knowing nothing would give ln {} = {:.2f} nats, perplexity {}.", std::exp(loss),
          story.alphabet.size(), std::log(static_cast<double>(story.alphabet.size())), story.alphabet.size());
    print("\n  It has read these words before, so this is easy. ./run information/next_letter tests");
    print("  it on new text.");
    print("\nNow read \"Cross-entropy and perplexity\" in information/README.md and explain a training");
    print("log to somebody.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Surprise, entropy, codes, cross-entropy and perplexity, built from yes/no questions.");
    const i64 secret = args.integer("--secret", 6, "the number to guess in step 1 (1 to 8)");
    const i64 draws = args.integer("--draws", 10000, "how many letters are drawn in steps 3 and 5 (1 to 10,000,000)");
    const i64 seed = args.integer("--seed", 1, "another seed draws other letters");
    args.done();
    if (secret < 1 || secret > 8 || draws < 1 || draws > 10000000) {
        eprint("--secret must be between 1 and 8, and --draws between 1 and 10,000,000.");
        return 2;
    }
    Random rng(seed);
    const std::vector<i64> drawn = rng.choices(std::vector<i64>{0, 1, 2, 3}, TRUTH, static_cast<int>(draws));

    step_halving(static_cast<int>(secret));
    next_step();
    step_surprise();
    next_step();
    step_entropy(drawn);
    next_step();
    step_code();
    next_step();
    step_wrong_belief(drawn);
    next_step();
    step_language_model();
}
