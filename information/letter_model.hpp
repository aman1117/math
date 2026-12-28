#pragma once
/// @file
/// A language model that you can understand completely: it counts which character followed which
/// characters in a text. Its loss is measured exactly as for the large models of the ml repo.

#include <map>
#include <set>
#include <string>

#include "common/text.hpp"
#include "information/bits.hpp"

namespace information {

/// The text of this module, split at a paragraph: the model learns from the first part, and the
/// second part is new to it.
struct Text {
    std::string known, fresh, alphabet;
};
inline Text split_text(const std::string& all) {
    Text t;
    const std::size_t three_quarters = all.size() * 3 / 4, gap = all.find("\n\n", three_quarters);
    const std::size_t cut = gap == std::string::npos ? three_quarters : gap + 2;
    t.known = all.substr(0, cut);
    t.fresh = all.substr(cut);
    const std::set<char> different(all.begin(), all.end());
    t.alphabet.assign(different.begin(), different.end());
    return t;
}

class LetterModel {
  public:
    /// back   how many characters the model looks back (0: it only knows how often each one occurs)
    /// doubt  how many observations the guess with one character less is worth. Small: the model
    ///        trusts the little it has seen. Large: it is careful.
    LetterModel(const std::string& text, int back, double doubt, std::string alphabet)
        : back_(static_cast<std::size_t>(back)), doubt_(doubt), alphabet_(std::move(alphabet)) {
        for (std::size_t i = 0; i < text.size(); ++i)
            for (std::size_t k = 0; k <= back_ && k <= i; ++k) {
                ++times_[text.substr(i - k, k + 1)];  // these characters and the one that followed
                ++seen_[text.substr(i - k, k)];
            }
    }

    /// The probability that the model gave to character i of the text, before it saw it.
    double probability(const std::string& text, std::size_t i) const {
        double p = 1 / static_cast<double>(alphabet_.size());  // knowing nothing: all are equally likely
        for (std::size_t k = 0; k <= back_ && k <= i; ++k) {
            const std::string context = text.substr(i - k, k);
            p = (of(times_, context + text[i]) + doubt_ * p) / (of(seen_, context) + doubt_);
        }
        return p;
    }
    /// Mean surprise per character, in nats: the loss.
    double loss(const std::string& text) const {
        double nats = 0;
        for (std::size_t i = 0; i < text.size(); ++i) nats -= std::log(probability(text, i));
        return nats / static_cast<double>(text.size());
    }
    /// The probability of every possible next character, in the order of alphabet().
    Dist next(const std::string& text) const {
        Dist p;
        for (const char c : alphabet_) p.push_back(probability(text + c, text.size()));
        return p;
    }
    const std::string& alphabet() const { return alphabet_; }

  private:
    using Counts = std::map<std::string, int>;
    static double of(const Counts& counts, const std::string& key) {
        const auto it = counts.find(key);
        return it == counts.end() ? 0 : it->second;
    }

    std::size_t back_;
    double doubt_;
    std::string alphabet_;
    Counts times_, seen_;
};

}  // namespace information
