/// How surprised is a model by a text? Train a small language model on the first part of a story
/// and measure its loss on that part and on the rest, which it has never seen.
///
/// The model only counts which character followed which. You choose how far it looks back and how
/// much it trusts a rare observation, and watch the three numbers of every training log: the loss
/// in nats, the same in bits, and the perplexity.
///
///     ./run information/next_letter
///     ./run information/next_letter --doubt 0.01     (a model that is always very sure of itself)
///     ./run information/next_letter --doubt 10       (a careful one)
///     ./run information/next_letter --file my_text.txt --back 8
#include "common/args.hpp"
#include "common/term.hpp"
#include "information/letter_model.hpp"

using namespace information;

namespace {

/// A character that can be printed inside a table. The model reads bytes, and é or – has several of
/// them; such a byte alone can't be printed, so its number is shown.
std::string shown(char c) {
    const auto byte = static_cast<unsigned char>(c);
    return c == ' '                  ? "␣"
           : c == '\n'               ? "⏎"
           : byte < 32 || byte > 126 ? f("{:02x}", static_cast<int>(byte))
                                     : std::string(1, c);
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Loss and perplexity of a model that counts letters.");
    const double doubt =
        args.real("--doubt", 1, "how many observations the guess with a shorter context is worth (> 0)");
    const i64 longest = args.integer("--back", 6, "the longest context to try (0 to 20)");
    const std::string file = args.str("--file", "information/story.txt", "a text of your own");
    args.done();

    const std::string path = file_exists(file) ? file : repo_path(file);
    if (!file_exists(path) || !(doubt > 0 && doubt <= 1e6) || longest < 0 || longest > 20) {
        eprint("I need a text file that exists, --doubt above 0 and up to 1,000,000, and --back between 0 and 20.");
        return 2;
    }
    const int back = static_cast<int>(longest);
    const Text text = split_text(read_file(path));
    if (text.fresh.empty()) {
        eprint("The text is too short: nothing is left to test the model on.");
        return 2;
    }
    const double nothing = std::log(static_cast<double>(text.alphabet.size()));
    print("The model learns from the first {:,} characters. The last {:,} are new to it.", text.known.size(),
          text.fresh.size());
    print("There are {} different characters, so knowing nothing costs ln {} = {:.2f} nats each.\n",
          text.alphabet.size(), text.alphabet.size(), nothing);

    print("  it looks back  |    text it has learned    |                 new text");
    print("   (characters)  |  loss (nats)  perplexity  |  loss (nats)  perplexity  loss (bits)");
    int best = 0;
    double lowest = 1e300;
    for (int k = 0; k <= back; ++k) {
        const LetterModel model(text.known, k, doubt, text.alphabet);
        const double known = model.loss(text.known), fresh = model.loss(text.fresh);
        if (fresh < lowest) {
            lowest = fresh;
            best = k;
        }
        print("  {:>13}  |  {:>11.3f}  {:>10.2f}  |  {:>11.3f}  {:>10.2f}  {:>11.2f}   {}", k, known, std::exp(known),
              fresh, std::exp(fresh), fresh / LN2,
              fresh > nothing ? red("worse than knowing nothing") : bar(fresh, nothing, 20));
    }
    print("\nLooking back further always helps on the text it has learned. On new text the best choice");
    print("here is {}.{}", green(f("{} character{}", best, best == 1 ? "" : "s")),
          best < back ? " After that the model is too sure of what it saw once or twice." : "");

    print("\nWhere does the loss come from? The first line of the new text, with the best model:\n");
    const LetterModel model(text.known, best, doubt, text.alphabet);
    print("  came  probability  surprise (nats)");
    double sum = 0;
    int n = 0;
    for (std::size_t i = 0; i < std::min<std::size_t>(text.fresh.size(), 26); ++i, ++n) {
        const double p = model.probability(text.fresh, i), s = -std::log(p);
        sum += s;
        print("  {:>4}  {:>11.4f}  {:>8.2f}   {}", shown(text.fresh[i]), p, s, bar(s, 6, 36));
    }
    print("\n  The mean of these {} is {:.2f} nats per character, a perplexity of {:.1f}. The first letters of a", n,
          sum / n, std::exp(sum / n));
    print("  word are expensive. The last ones cost little, because by then the word is almost clear.");
    if (doubt <= 0.01) return 0;
    print("\nNow try --doubt 0.01. The model gives almost nothing to what it has never seen, and every");
    print("wrong guess becomes very expensive. The loss punishes being sure and wrong.");
}
