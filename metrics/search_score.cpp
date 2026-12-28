/// How good is a list of search results? Score your own list by hand, step by step: precision, recall,
/// reciprocal rank and nDCG. Then merge two lists that have scores on different scales.
///
///     ./run metrics/search_score
///     ./run metrics/search_score --results 0 0 1 1 1              the same results, but lower down
///     ./run metrics/search_score --results 3 0 2 --missing 1 --k 3  grades from 0 to 3
///     ./run metrics/search_score --constant 0                     a first place beats everything
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "metrics/scores.hpp"

using namespace lab;
using namespace metrics;

namespace {

std::string number(double x) { return f("{:g}", x); }

void score_one_list(const Values& gains, const Values& missing, std::size_t k) {
    const std::size_t shown = std::min(k, gains.size());
    print("1. One list. The numbers say how useful each result is (0 = not at all).\n");
    print("  {:>8s} {:>7s} {:>18s} {:>9s} {:>8s}", "position", "useful", "1 / log2(pos + 1)", "adds", "so far");
    double sum = 0;
    for (std::size_t i = 0; i < shown; ++i) {
        const double w = position_weight(i + 1);
        sum += gains[i] * w;
        print("  {:>8d} {:>7s} {:>18.3f} {:>9.3f} {:>8.3f}  {}", i + 1, number(gains[i]), w, gains[i] * w, sum,
              gains[i] > 0 ? green(bar(gains[i] * w, std::max(1.0, *std::max_element(gains.begin(), gains.end())), 30))
                           : "");
    }
    const double found = useful_in_top(gains, k),
                 all = useful_in_top(gains, gains.size()) + useful_in_top(missing, missing.size());
    Values best = gains;
    best.insert(best.end(), missing.begin(), missing.end());
    std::sort(best.begin(), best.end(), std::greater<>());
    if (all == 0) {
        print("\n  Nothing useful exists for this question, so recall and nDCG are 0 / 0. Leave such questions out of");
        print("  the average and count them separately: did the system say \"not found\"?");
        return;
    }
    print("\n  {} useful results exist. {} of them did not come back at all.\n", number(all),
          number(useful_in_top(missing, missing.size())));
    print("  precision@{} = {}  = {:.2f}   how much rubbish must I read?", k,
          ljust(f("{} useful / {} places", number(found), k), 27), found / static_cast<double>(k));
    print("  recall@{}    = {}  = {:.2f}   did we find everything?", k,
          ljust(f("{} useful / {} that exist", number(found), number(all)), 27), found / all);
    const double rr = reciprocal_rank(gains);
    print("  1 / rank    = {}  = {:.2f}   how high is the first useful one?",
          ljust(rr > 0 ? f("1 / {:.0f}, the first useful one", 1 / rr) : "no useful result", 27), rr);
    print("  DCG@{}       = {:.3f}, best possible {:.3f}", k, dcg(gains, k), dcg(best, k));
    print("  nDCG@{}      = {}  = {}   are the good ones at the top?", k,
          ljust(f("{:.3f} / {:.3f}", dcg(gains, k), dcg(best, k)), 27), bold(f("{:.2f}", ndcg(gains, missing, k))));

    print("\n  The same results in another order. If somebody looks at the whole list, precision and");
    print("  recall don't change. nDCG does.\n");
    Values order = gains;
    std::sort(order.begin(), order.end(), std::greater<>());
    const double top = ndcg(order, missing, k);
    std::string text;
    for (const double g : order) text += number(g) + " ";
    print("    best order   {}  nDCG {:.2f}  {}", text, top, bar(top, 1, 30));
    std::reverse(order.begin(), order.end());
    text.clear();
    for (const double g : order) text += number(g) + " ";
    print("    worst order  {}  nDCG {:.2f}  {}", text, ndcg(order, missing, k), bar(ndcg(order, missing, k), 1, 30));
}

void merge_two_lists(const std::vector<std::string>& keyword, const std::vector<std::string>& vector_search,
                     double constant) {
    print("\n2. Two lists. A keyword search and a vector search answer the same question. Their scores can't");
    print("   be compared, so use only the positions: each list gives 1 / ({:g} + position).\n", constant);
    const auto part = [&](const std::vector<std::string>& list, const std::string& name) {
        const auto at = std::find(list.begin(), list.end(), name);
        return at == list.end() ? 0.0 : 1 / (constant + static_cast<double>(at - list.begin() + 1));
    };
    const auto place = [&](const std::vector<std::string>& list, const std::string& name) {
        const auto at = std::find(list.begin(), list.end(), name);
        return at == list.end() ? std::string("–") : f("{}", at - list.begin() + 1);
    };
    const auto merged = fuse({keyword, vector_search}, constant);
    print("  {:>6s} {:>9s} {:>9s} {:>10s}", "result", "keyword", "vector", "sum");
    for (const auto& [name, sum] : merged) {
        const int a = static_cast<int>(std::lround(40 * part(keyword, name) / merged[0].second)),
                  b = static_cast<int>(std::lround(40 * part(vector_search, name) / merged[0].second));
        print("  {:>6s} {:>9s} {:>9s} {:>10.5f}  {}{}", name, place(keyword, name), place(vector_search, name), sum,
              blue(repeat("█", a)), yellow(repeat("▒", b)));
    }
    print("\n  Blue comes from the keyword list, yellow from the vector list.");
    print("  With a large constant, being in both lists counts most. With --constant 0 a single first");
    print("  place (1) is worth as much as two second places (1/2 + 1/2).");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Score a list of search results by hand, and merge two lists.");
    const Values gains =
        args.reals("--results", {1, 0, 1, 0, 1}, "how useful the results are, from the top of the list");
    const Values missing = args.reals("--missing", {1}, "useful things that exist but did not come back");
    const i64 k = args.integer("--k", 5, "how many results somebody looks at");
    const std::string keyword = args.str("--keyword", "A B C D", "the results of the keyword search, best first");
    const std::string vector_search = args.str("--vector", "C E B F", "the results of the vector search, best first");
    const double constant = args.real("--constant", 60, "the constant in 1 / (constant + position)");
    args.done();
    const auto is_grade = [](double g) { return g >= 0 && g <= 100; };  // false for "not a number", too
    if (gains.empty() || !std::all_of(gains.begin(), gains.end(), is_grade) ||
        !std::all_of(missing.begin(), missing.end(), is_grade)) {
        eprint("Give at least one result, and say with a number from 0 to 100 how useful each one is.");
        return 2;
    }
    if (k < 1 || k > 1000 || !(constant >= 0 && constant <= 1e6)) {
        eprint("--k 1 to 1000, --constant 0 to 1e6");
        return 2;
    }
    score_one_list(gains, missing, static_cast<std::size_t>(k));
    merge_two_lists(split(keyword), split(vector_search), constant);
}
