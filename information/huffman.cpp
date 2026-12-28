/// Short names for common things: build the best code for a text (Huffman's method), and compare its
/// size with the entropy, which no code can beat.
///
///     ./run information/huffman
///     ./run information/huffman --text "aaaaaaaaaaaaaaabbbc"       (few letters, very uneven)
///     ./run information/huffman --text "abcdefghabcdefgh"          (all equally common)
///     ./run information/huffman --file information/README.md
#include "common/args.hpp"
#include "common/dict.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "information/bits.hpp"

using namespace information;

int main(int argc, char** argv) {
    Args args(argc, argv, "Huffman's code for the characters of a text, next to the entropy.");
    const std::string typed = args.str("--text", "", "a text of your own");
    const std::string file = args.str("--file", "information/story.txt", "or a file");
    const int rows = static_cast<int>(args.integer("--rows", 12, "how many characters to list"));
    args.done();

    const std::string path = file_exists(file) ? file : repo_path(file);
    if (typed.empty() && !file_exists(path)) {
        eprint("There is no file {}.", file);
        return 2;
    }
    const std::vector<std::string> text = utf8_chars(typed.empty() ? read_file(path) : typed);
    const auto counts = most_common(tally(text));
    if (counts.size() < 2) {
        eprint("I need a text with at least two different characters.");
        return 2;
    }
    std::vector<double> count;
    for (const auto& [c, n] : counts) count.push_back(static_cast<double>(n));
    const Dist p = shares(count);
    const std::vector<int> length = huffman_lengths(count);
    const std::vector<std::string> word = code_words(length);

    print("{:,} characters, {} different ones. The most common get the shortest words:\n", text.size(), counts.size());
    print("  {:>9} {:>8} {:>16}   {:<14} {:>5}", "character", "share", "surprise (bits)", "code word", "bits");
    const std::size_t n = counts.size(), top = std::min<std::size_t>(n, static_cast<std::size_t>(std::max(rows, 1)));
    for (std::size_t i = 0; i < n; ++i) {
        if (i == top && n > top + 1) print("  {:>9}", "...");
        if (i >= top && i + 1 < n) continue;  // the list ends with the rarest character
        const std::string& c = counts[i].first;
        print("  {:>9} {:>8.1%} {:>16.2f}   {:<14} {:>5}",
              c == " "    ? "space"
              : c == "\n" ? "new line"
                          : c,
              p[i], surprise(p[i]), word[i], length[i]);
    }

    const double characters = static_cast<double>(text.size()),
                 stored = 8 * static_cast<double>(join(text, "").size()) / characters;
    const double fixed = std::ceil(std::log2(static_cast<double>(n))), code = average_length(p, length), h = entropy(p);
    print("\n  bits per character");
    print("  {:<36} {:>6.2f}  {}", "as stored (UTF-8)", stored, bar(stored, stored, 32));
    print("  {:<36} {:>6.2f}  {}", f("the same length for all {}", n), fixed, bar(fixed, stored, 32));
    print("  {:<36} {:>6.2f}  {}", "Huffman: short names for common ones", code, green(bar(code, stored, 32)));
    print("  {:<36} {:>6.2f}  {}", "entropy: the limit", h, red(bar(h, stored, 32)));

    std::string bits;
    for (const std::string& c : text)
        for (std::size_t i = 0; i < n; ++i)
            if (counts[i].first == c) bits += word[i];
    std::string back;
    for (const std::size_t i : decode(bits, word)) back += counts[i].first;
    print("\n  The text starts with \"{}\". Its first bits are",
          replace_all(
              join({text.begin(), text.begin() + static_cast<std::ptrdiff_t>(std::min<std::size_t>(text.size(), 12))},
                   ""),
              "\n", " "));
    print("  {}", bits.substr(0, 48));
    print("  Reading all {:,} bits from left to right gives the same text back: {}", bits.size(),
          back == join(text, "") ? green("yes") : red("NO"));
    print("  {:.1%} of the bits are ones.{}",
          static_cast<double>(std::count(bits.begin(), bits.end(), '1')) / static_cast<double>(bits.size()),
          code - h < 0.1 ? " Good compression leaves bits that look like coin flips." : "");
    if (code - h >= 0.1)
        print(
            "\n  The code is {:.2f} bits above the limit: every word costs at least 1 bit, even for a character\n  "
            "with {:.2f} bits of surprise. Names for whole groups of characters would bring it closer.",
            code - h, surprise(p[0]));
    print("\n  This code looks at one character at a time. It does not know that \"th\" is usually followed by \"e\".");
    print("  A model that does has less surprise, so it could compress further: ./run information/next_letter");
}
