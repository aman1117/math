/// A tiny search engine. Every text becomes a list of word counts, and so does your query. Which text
/// is the closest? The answer depends on how you measure: dot product, cosine or distance.
///
///     ./run vectors/search
///     ./run vectors/search --query "slow database" --paste 1
///     ./run vectors/search --query "how do i enable mfa"       a high cosine and the wrong answer
#include <algorithm>
#include <functional>
#include <map>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "vectors/random_vectors.hpp"

using namespace lab;

namespace {

struct Text {
    std::string words;
    ArrD counts;  // one number per word of the vocabulary: how often the text contains it
    double dot = 0, length = 0, cosine = 0, distance = 0, unit_distance = 0;
};

/// Names of the texts from best to worst.
std::string ranking(const std::vector<Text>& texts, const std::function<bool(const Text&, const Text&)>& better) {
    std::vector<std::size_t> order(texts.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(),
                     [&](std::size_t i, std::size_t j) { return better(texts[i], texts[j]); });
    std::vector<std::string> names;
    for (const std::size_t i : order) names.push_back(f("{}", i + 1));
    return join(names, " > ");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Rank texts by dot product, cosine and distance.");
    const std::string query = lower(args.str("--query", "cache miss", "the words you search for"));
    const i64 paste = args.integer("--paste", 10, "text 1 is pasted this many times, one copy after the other");
    args.done();
    if (paste < 1 || paste > 1000000) return eprint("--paste must be between 1 and 1,000,000"), 2;

    std::vector<Text> texts;
    for (const char* t : {"a cache stores the answer of a slow query", "a cache miss goes to the database",
                          "the queue holds jobs until a worker is free", "the database reads a slow query from disk",
                          "how do i disable mfa"})
        texts.push_back({t, {}});

    // The vocabulary gives every word its place in the list.
    std::map<std::string, i64> place;
    for (const Text& t : texts)
        for (const std::string& w : split(t.words)) place.emplace(w, static_cast<i64>(place.size()));
    for (const std::string& w : split(query)) place.emplace(w, static_cast<i64>(place.size()));
    const auto count = [&](const std::string& words) {
        ArrD v({static_cast<i64>(place.size())});
        for (const std::string& w : split(words)) v[place[w]] += 1;
        return v;
    };
    const ArrD q = count(query);
    if (norm(q) == 0) return eprint("the query needs at least one word"), 2;

    print("query: \"{}\". Every text is a list of {} word counts. Text 1 is pasted {}.\n", query, place.size(),
          paste > 1 ? f("{} times", paste) : "once");
    print("  {:44s} {:>5s} {:>7s} {:>7s} {:>6s} {:>9s} {:>16s}", "text", "dot", "length", "cosine", "angle", "distance",
          "distance if both");
    print("  {:44s} {:>5s} {:>7s} {:>7s} {:>6s} {:>9s} {:>16s}", "", "", "", "", "", "", "have length 1");
    for (std::size_t i = 0; i < texts.size(); ++i) {
        Text& t = texts[i];
        t.counts = count(t.words) * static_cast<double>(i == 0 ? paste : 1);
        t.dot = dot(q, t.counts);
        t.length = norm(t.counts);
        t.cosine = t.dot / (t.length * norm(q));
        t.distance = norm(t.counts - q);
        t.unit_distance = norm(t.counts / t.length - q / norm(q));
        print("  {} {:42s} {:>5g} {:>7.1f} {:>7.2f} {:>5.0f}° {:>9.1f} {:>16.2f}", i + 1, t.words, t.dot, t.length,
              t.cosine, vectors::degrees(std::clamp(t.cosine, -1.0, 1.0)), t.distance, t.unit_distance);
    }
    const auto close = [](double a, double b) {
        return std::abs(a - b) < 1e-9;
    };  // equal up to rounding: keep the order of the list
    print("\n  best first, by");
    print("    dot product                {}",
          ranking(texts, [&](const Text& a, const Text& b) { return !close(a.dot, b.dot) && a.dot > b.dot; }));
    print("    distance                   {}", ranking(texts, [&](const Text& a, const Text& b) {
              return !close(a.distance, b.distance) && a.distance < b.distance;
          }));
    print("    cosine                     {}", green(ranking(texts, [&](const Text& a, const Text& b) {
              return !close(a.cosine, b.cosine) && a.cosine > b.cosine;
          })));
    print("    distance if length is 1    {}", green(ranking(texts, [&](const Text& a, const Text& b) {
              return !close(a.unit_distance, b.unit_distance) && a.unit_distance < b.unit_distance;
          })));
    print("\n  The dot product likes long texts, the plain distance likes short ones. The cosine ignores the length:");
    print("  change --paste and its column does not move. After scaling to length 1 the distance gives the same");
    print("  order as the cosine, because (distance)² = 2 − 2 · cosine.");
}
