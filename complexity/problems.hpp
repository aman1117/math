#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "complexity/counted.hpp"
#include "review/problem.hpp"

namespace complexity {

using namespace lab;
using review::Problem;

inline int number(Random& rng, int from, int to) { return static_cast<int>(rng.randint(from, to)); }
inline int one_of(Random& rng, const std::vector<int>& items) { return rng.choice(items); }

/// Counts that were rounded up: 28 is right, and the 27.6 before rounding is not.
constexpr double EXACT = 0.005;

// ---------------------------------------------------------------- counting steps

inline Problem layer_operations(Random& rng) {
    const int in = number(rng, 2, 40) * 100, out = number(rng, 1, 20) * 100, users = number(rng, 2, 32);
    const double weights = static_cast<double>(in) * out, x = 2 * weights * users / 1e6;
    return {f("A layer has {:,} inputs and {:,} outputs, and one weight for every pair. {} users send one list of "
              "inputs each. How many MILLION operations (multiplications and additions) "
              "does the layer need?",
              in, out, users),
            x, "million",
            f("A loop inside a loop: {:,} × {:,} = {:,.0f} weights.\nEach weight needs 1 multiplication and 1 addition "
              "per user: 2 × {:,.0f} × {} = {:,.0f}\nThat is {:.4g} million.",
              out, in, weights, weights, users, 2 * weights * users, x)};
}

inline Problem read_the_weights(Random& rng) {
    const int billions = one_of(rng, {3, 7, 8, 13, 34, 70}), bytes = number(rng, 1, 2);
    const double speed = number(rng, 5, 40) / 10.0, gb = billions * bytes, x = 1000 * speed / gb;
    return {f("A language model has {} billion weights of {} byte{} each. For every token the GPU must read all of "
              "them once. Its memory delivers {:.1f} TB per second. At most how many tokens per "
              "second can one user get?",
              billions, bytes, bytes == 1 ? "" : "s", speed),
            x, "tokens/s",
            f("Bytes per token: {} billion × {} = {:g} GB.\nTime per token: {:g} GB / {:g} GB/s = {:.4g} ms.\nTokens "
              "per second: {:g} / {:g} = {:.4g}\n(The arithmetic is usually much faster and waits.)",
              billions, bytes, gb, gb, 1000 * speed, gb / speed, 1000 * speed, gb, x)};
}

inline Problem cheap_then_expensive(Random& rng) {
    const int many = number(rng, 2, 20) * 1000, few = number(rng, 1, 10) * 50, small = number(rng, 1, 5),
              large = number(rng, 10, 90) * 10;
    const double a = static_cast<double>(many) * small, b = static_cast<double>(few) * large, x = 100 * b / (a + b);
    return {f("A small model scores {:,} products, {} million operations each. The best {} go to a large model, {} "
              "million operations each. Which share of all operations does the large model need, in %?",
              many, small, few, large),
            x, "%",
            f("How often × what one costs, for both kinds of steps:\nsmall: {:,} × {} = {:,.0f} million\nlarge: {} × "
              "{} = {:,.0f} million\nShare: {:,.0f} / {:,.0f} = {:.4g}%",
              many, small, a, few, large, b, b, a + b, x)};
}

inline Problem reads_everything_again(Random& rng) {
    const int days = number(rng, 20, 730);
    const double x = days * (days + 1) / 2.0;
    return {f("Every day one new file arrives, and a job reads ALL files since day 1 again. How many files does it "
              "read in {} days?",
              days),
            x, "files",
            f("The inner loop grows: 1 + 2 + ... + {0}. This is a staircase, half of a rectangle:\n{0} × {1} / 2 = "
              "{2:,.0f}\n(A running total would read {0} files.)",
              days, days + 1, x),
            0.001};
}

// ---------------------------------------------------------------- Big-O

inline Problem more_data(Random& rng) {
    const int power = number(rng, 1, 3), k = number(rng, 2, 10), seconds = number(rng, 2, 60);
    const double factor = std::pow(k, power), x = seconds * factor;
    const std::string sign = std::vector<std::string>{"", "²", "³"}[static_cast<std::size_t>(power - 1)];
    return {f("A program is O(n{}), and its largest term decides already. For today's data it takes {} seconds. How "
              "many seconds will it take for {} times as much data?",
              sign, seconds, k),
            x, "s",
            f("{} times the data: the cost grows {} times.\n{} s × {:g} = {:,g} s\nThe price of one step cancels: it "
              "is the same before and after.",
              k, power == 1 ? f("{}", k) : f("{}{} = {:g}", k, sign, factor), seconds, factor, x)};
}

inline Problem where_they_cross(Random& rng) {
    const int cheap = number(rng, 1, 4), half = number(rng, 5, 60),
              price = cheap * half;  // so the plans meet at a whole number
    return {f("Plan A compares all pairs: n² steps of {} ns. Plan B uses a hash table: 2n steps of {} ns. For how many "
              "rows n do both plans take the same time?",
              cheap, price),
            2.0 * half, "rows",
            f("They are equal when {} n² = 2 × {} n. Divide by n:\nn = {} / {} = {}\nWith more rows plan B is faster. "
              "With fewer rows the \"bad\" plan is the better one.",
              cheap, price, 2 * price, cheap, 2 * half),
            EXACT};
}

inline Problem scan_or_jump(Random& rng) {
    const int jump = number(rng, 4, 12), mb = number(rng, 10, 30) * 10, jumps = number(rng, 2, 8);
    const double x = jump * jumps * mb / 1000.0;
    return {f("A hard disk needs {} ms to jump to another place, and then reads {} MB per second. An index finds a "
              "record with {} jumps. Up to which file size (in MB) is it faster to read the whole file? (Leave out "
              "the jump to the start of the file.)",
              jump, mb, jumps),
            x, "MB",
            f("The jumps take {} × {} ms = {} ms.\nIn this time the disk reads {} MB/s × {:.3f} s = {:.4g} MB.", jumps,
              jump, jumps * jump, mb, jumps * jump / 1000.0, x)};
}

inline Problem what_big_o_says(Random& rng) {
    const int n = number(rng, 2, 40) * 10;
    switch (number(rng, 0, 2)) {
        case 0:
            return {
                f("Method A is O(n²), method B is O(n log n). You have {} items. Which one is faster?", n),
                0,
                "",
                "Big-O says how the cost grows. It drops the price of a step.\nFor few items the price of a step "
                "decides: that is why sort functions use an O(n²) method for small pieces.",
                0.02,
                {"You cannot know: measure both", "B, because n log n is smaller than n²", "A, because it is simpler"}};
        case 1:
            return {f("A program with cost 5n² + {}n + 1000 is ...", n),
                    0,
                    "",
                    f("The dominant term is 5n². For n ≥ 1 the whole cost is at most (5 + {} + 1000) n², so it is "
                      "O(n²).\nIt is also O(n³), but that says less. It is not O(n): no fixed multiple of n stays "
                      "above 5n².",
                      n),
                    0.02,
                    {"O(n²)", "O(n)", "O(5n²), which is slower than O(n²)", "O(1000)"}};
        default:
            return {f("A look into a hash table with {} million keys is O(1). What does that mean?", n),
                    0,
                    "",
                    "O(1) means that the cost does not grow with the number of keys.\nIt can still be a slow step, for "
                    "example a jump on a disk or a question to another server.",
                    0.02,
                    {"The time does not grow with the number of keys", "It takes one processor instruction",
                     "It is faster than every O(log n) method", "It takes less than 1 ms"}};
    }
}

// ---------------------------------------------------------------- halving

inline Problem looks_for_a_key(Random& rng) {
    const double n = number(rng, 1, 9) * std::pow(10, number(rng, 2, 9));
    const int x = looks_needed(n);
    return {f("A sorted list has {:,.0f} entries. How many looks does binary search need at most?", n),
            static_cast<double>(x), "looks",
            f("How often can you halve {:,.0f} until 1 is left? log2 = {:.2f}, rounded up: {}\nWithout a calculator: "
              "1,000 is about 2^10, so every factor of 1,000 costs 10 looks.",
              n, std::log2(n + 1), x),
            EXACT};
}

inline Problem pages_of_a_tree(Random& rng) {
    const int keys = number(rng, 2, 10) * 50;
    const double n = number(rng, 1, 9) * std::pow(10, number(rng, 5, 11));
    const int x = levels(n, keys);
    return {f("A database index has {:,.0f} keys, {} on every page. How many pages does it read from top to bottom to "
              "find one key?",
              n, keys),
            static_cast<double>(x), "pages",
            f("One page tells which of {0} parts is the right one. So you need the smallest k with {0}^k ≥ "
              "{1:,.0f}.\nlog2(n) / log2({0}) = {2:.2f}, rounded up: {3}\n(Halving would need {4} looks.)",
              keys, n, std::log(n) / std::log(keys), x, looks_needed(n)),
            EXACT};
}

inline Problem load_tests(Random& rng) {
    const int k = number(rng, 4, 11), minutes = number(rng, 3, 30), n = 1 << k;
    const double x = k * minutes;
    return {f("You look for the smallest number of servers that passes a load test. {:,} are certainly enough, and "
              "more servers never make it worse. One test takes {} minutes. How many minutes do you "
              "need with halving?",
              n, minutes),
            x, "min",
            f("{:,} candidates, and every test removes half of them: log2({:,}) = {} tests.\n{} × {} min = {:g} "
              "min\n(One after the other: up to {:,} min.)",
              n, n, k, k, minutes, x, (n - 1) * minutes),
            EXACT};
}

// ---------------------------------------------------------------- amortized cost

inline Problem copies_while_growing(Random& rng) {
    const int n = number(rng, 10, 5000);
    const double x = static_cast<double>(append_all(n, twice).copied);
    return {
        f("An array starts with room for 1 record. When a new record does not fit, all records are copied into an "
          "array of twice the size. You append {:,} records. How many copies is that in total?",
          n),
        x, "copies",
        f("The array is too small when it holds 1, 2, 4, ..., {:,.0f} records. Each time all of them are copied.\nThe "
          "sum is one less than the next power of two: {:,.0f} - 1 = {:,.0f}\nFewer than 2 copies per record.",
          (x + 1) / 2, x + 1, x),
        EXACT};
}

inline Problem clean_the_files(Random& rng) {
    const int pct = number(rng, 5, 80);
    const double d = pct / 100.0, x = 1 / d;
    return {f("A database appends every change and cleans its files as soon as {}% of them is garbage: it copies "
              "everything that is still valid. How many bytes does it write for each new byte, the new "
              "byte included?",
              pct),
            x, "bytes",
            f("When the cleaning starts, {} of 100 bytes are garbage: they made room for {} new bytes.\nThe other {} "
              "are copied. So each new byte causes {} / {} = {:.4g} copies.\nWith the byte itself: 1 + {:.4g} = 1 / "
              "{:.2f} = {:.4g}",
              pct, pct, 100 - pct, 100 - pct, pct, (1 - d) / d, (1 - d) / d, d, x)};
}

inline Problem share_a_step(Random& rng) {
    const int fixed = number(rng, 2, 60) * 5, batch = number(rng, 2, 50), own = number(rng, 1, 9);
    const double x = static_cast<double>(fixed) / batch + own;
    return {
        f("Opening a safe connection takes {} ms. Then each request on it takes {} ms. A client sends {} requests on "
          "every connection. What does one request cost on average?",
          fixed, own, batch),
        x, "ms",
        f("The expensive step is shared by {} requests: {} / {} = {:.4g} ms.\nTogether with its own {} ms: {:.4g} ms",
          batch, fixed, batch, static_cast<double>(fixed) / batch, own, x)};
}

// ---------------------------------------------------------------- sorting and merging

inline Problem merge_the_files(Random& rng) {
    const int k = number(rng, 2, 9), millions = number(rng, 1, 20), files = 1 << k;
    const double x = static_cast<double>(k) * files * millions;
    return {f("{} sorted files with {} million numbers each are merged into one, always two files at a time. At most "
              "how many MILLION comparisons does that take?",
              files, millions),
            x, "million",
            f("{} files need log2({}) = {} rounds.\nEvery round moves all {} × {} = {:,} million numbers, with at most "
              "one comparison for each.\n{} × {:,} = {:,.0f} million",
              files, files, k, files, millions, files * millions, k, files * millions, x),
            EXACT};
}

inline Problem deep_page(Random& rng) {
    const int shards = number(rng, 4, 64), page = number(rng, 2, 200), size = one_of(rng, {10, 20, 50});
    const double x = static_cast<double>(shards) * page * size;
    return {f("Search results are spread over {} shards. A page shows {} results. A user jumps straight to page {}. "
              "How many results must the shards send together to the server that merges them?",
              shards, size, page),
            x, "results",
            f("The page ends with result number {} × {} = {:,}. All of them could come from one shard.\nSo every shard "
              "sends its best {:,}: {} × {:,} = {:,.0f}",
              page, size, page * size, page * size, shards, page * size, x)};
}

inline Problem best_of_parts(Random& rng) {
    const int k = number(rng, 5, 50);
    if (rng.randint(0, 1) == 0)
        return {
            f("Every shard sends its {0} best-scored documents, and a server merges them. Is the merged top {0} always "
              "the true top {0}? (Each document is on one shard.)",
              k),
            0,
            "",
            f("Take a document of the true top {0}. At most {1} documents beat it anywhere, so at most {1} on its own "
              "shard.\nSo it is among the best {0} there, and its shard sends it.",
              k, k - 1),
            0.02,
            {"Yes, always", "Only if the shards have the same size", "No, the best documents can all be on one shard"}};
    return {f("Clicks are counted on every server separately. Every server sends its {0} most clicked links with their "
              "counts, and one server adds them up. Is this always the true top {0}?",
              k),
            0,
            "",
            f("A link that is number {} on every server is never sent, but its sum can be the largest of all.\nThe "
              "argument for documents needs that each item is on ONE server only.",
              k + 1),
            0.02,
            {"No, a link can be just below the limit everywhere and still win", "Yes, always",
             "Yes, if every server has more than one link"}};
}

// ---------------------------------------------------------------- remember instead of recompute

inline Problem tokens_without_cache(Random& rng) {
    const int prompt = number(rng, 1, 40) * 100, answer = number(rng, 2, 20) * 50;
    const double x = static_cast<double>(answer) * prompt + answer * (answer - 1) / 2.0;
    return {f("A user sends {:,} tokens, and a language model answers with {:,} tokens. It has NO cache: for every new "
              "token the whole text so far goes through the model. How many tokens go through the "
              "model in total?",
              prompt, answer),
            x, "tokens",
            f("The first pass has {:,} tokens, the last one {:,}. The average is {:,.1f}.\n{:,} passes × {:,.1f} = "
              "{:,.0f}\nWith a cache it is {:,} once and then 1 per pass: {:,}",
              prompt, prompt + answer - 1, prompt + (answer - 1) / 2.0, answer, prompt + (answer - 1) / 2.0, x, prompt,
              prompt + answer - 1)};
}

inline Problem spell_check(Random& rng) {
    const int a = number(rng, 4, 14), b = number(rng, 4, 14), words = number(rng, 2, 50) * 10'000;
    const double x = (a + 1.0) * (b + 1.0) * words / 1e6;
    return {f("A spell checker computes the edit distance between a typed word of {} letters and each of {:,} "
              "dictionary words of {} letters, with a table. One cell takes 1 ns. How many ms does the check "
              "take?",
              a, words, b),
            x, "ms",
            f("The table has one row for 0 to {} letters and one column for 0 to {} letters: {} × {} = {} cells.\n{} "
              "ns × {:,} words = {:.4g} ms",
              a, b, a + 1, b + 1, (a + 1) * (b + 1), (a + 1) * (b + 1), words, x)};
}

// ---------------------------------------------------------------- greedy choices

inline Problem who_goes_first(Random& rng) {
    std::vector<Post> posts;
    for (const char* name : {"A", "B", "C"})
        posts.push_back({name, static_cast<double>(number(rng, 1, 20)), static_cast<double>(number(rng, 1, 12))});
    const std::vector<Post> asked = posts;
    std::stable_sort(posts.begin(), posts.end(),
                     [](const Post& x, const Post& y) { return x.urgency() > y.urgency(); });
    const double x = people_reached(posts);
    std::string list, steps;
    double clock = 0;
    for (const Post& p : asked)
        list +=
            f("{}{}: {:g} people per minute, {:g} min of work", list.empty() ? "" : "; ", p.name, p.views, p.minutes);
    for (const Post& p : posts) {
        clock += p.minutes;
        steps += f("{}{:g} × {:g}", steps.empty() ? "" : " + ", p.views, clock);
    }
    return {f("Three harmful posts wait for one reviewer. {}. A post is seen until its review is finished. In the best "
              "order, how many people see a harmful post?",
              list),
            x, "people",
            f("Largest \"people per minute of work\" first: {} {:.2f}, {} {:.2f}, {} {:.2f}.\nPeople × minutes until "
              "finished: {} = {:g}",
              posts[0].name, posts[0].urgency(), posts[1].name, posts[1].urgency(), posts[2].name, posts[2].urgency(),
              steps, x),
            EXACT};
}

inline Problem nearest_driver(Random& rng) {
    const int a = number(rng, 1, 5), x = number(rng, 1, 3), c = number(rng, 1, 6), y = number(rng, x + 2, 15);
    return {f("Rider 1 is {} min from driver 1 and {} min from driver 2. Rider 2 is {} min from driver 1 and {} min "
              "from driver 2. Rider 1 asks first and gets the nearest driver, rider 2 gets the other "
              "one. How many minutes do they wait together MORE than with the best pairs?",
              a, a + x, c, c + y),
            static_cast<double>(y - x), "min",
            f("Nearest first: {} + {} = {} min.\nThe other pairs: {} + {} = {} min.\nThe difference is {} min. The "
              "first choice saved {} min and cost {}.",
              a, c + y, a + c + y, a + x, c, a + x + c, y - x, x, y),
            EXACT};
}

inline Problem trust_greedy(Random& rng) {
    const int k = number(rng, 3, 9);
    switch (number(rng, 0, 2)) {
        case 0:
            return {
                f("{} tasks with deadlines wait for one worker. Which rule meets all deadlines whenever any order can?",
                  k),
                0,
                "",
                "Take an order that meets all deadlines, with two neighbours where the later deadline comes first. "
                "Swap them.\nThe earlier deadline is now finished earlier, and the later one is finished where the "
                "earlier one was, so before both deadlines.\nSwap until all are sorted: no deadline is ever missed.",
                0.02,
                {"the earliest deadline first", "the shortest task first", "the longest task first"}};
        case 1:
            return {f("You pay {} cents with coins of 1, {} and {} cents and always take the largest coin that fits. "
                      "Is this the smallest number of coins?",
                      2 * k, k, 2 * k - 2),
                    0,
                    "",
                    f("Greedy: {} + 1 + 1, three coins. Better: {} + {}, two coins.\nThe largest coin first can block "
                      "a better way.",
                      2 * k - 2, k, k),
                    0.02,
                    {"No, two coins are enough", "Yes, taking the largest coin is always best"}};
        default:
            return {f("A text generator always takes the most likely next word, {} times. Does it find the most likely "
                      "sentence of {} words?",
                      k, k),
                    0,
                    "",
                    "Not always. A first word with probability 0.6 can lead to weak second words (0.6 × 0.5 = "
                    "0.30),\nand a first word with 0.4 to a strong one (0.4 × 0.9 = 0.36).",
                    0.02,
                    {"Not always: a weaker start can have a better continuation",
                     "Yes, a product of the largest factors is the largest product"}};
    }
}

// ---------------------------------------------------------------- limits of parallel speed-up

inline Problem more_machines(Random& rng) {
    const int pct = number(rng, 1, 30), n = one_of(rng, {4, 8, 10, 16, 20, 32, 50, 64, 100, 500});
    const double s = pct / 100.0, x = speed_up(n, s);
    return {f("{}% of a job cannot be divided. The rest is shared equally by {} machines. How many times faster is the "
              "job than on one machine?",
              pct, n),
            x, "times",
            f("The new time, if the old one is 1: {:.2f} + {:.2f} / {} = {:.5g}\n1 / {:.5g} = {:.4g} times. More "
              "machines can never give more than 1 / {:.2f} = {:.4g}.",
              s, 1 - s, n, 1 / x, 1 / x, x, s, 1 / s)};
}

inline Problem one_part_faster(Random& rng) {
    const int pct = number(rng, 10, 90), k = number(rng, 2, 10);
    const double share = pct / 100.0, x = 1 / (1 - share + share / k);
    return {f("A database call takes {}% of the time of a request. You make this call {} times as fast. How many times "
              "as fast is the whole request?",
              pct, k),
            x, "times",
            f("The rest stays: {:.2f}. The call shrinks to {:.2f} / {} = {:.4g}.\nNew time: {:.4g} of the old one. 1 / "
              "{:.4g} = {:.4g} times as fast.\nIf the call took no time at all: 1 / {:.2f} = {:.4g} times.",
              1 - share, share, k, share / k, 1 / x, 1 / x, x, 1 - share, 1 / (1 - share))};
}

inline Problem best_number_of_workers(Random& rng) {
    const int best = number(rng, 4, 30), seconds = one_of(rng, {1, 2, 3, 5, 6});
    const double work = static_cast<double>(best) * best * seconds;
    return {f("A job has {:,.0f} seconds of work that can be divided. But every worker also needs {} second{} to talk "
              "to each other worker, so with n workers the job takes {:,.0f} / n + {} × (n - 1) seconds. With how "
              "many workers is it the fastest?",
              work, seconds, seconds == 1 ? "" : "s", work, seconds),
            static_cast<double>(best), "workers",
            f("The product of {:,.0f} / n and {} n is always the same. So their sum is smallest when both are "
              "equal:\n{:,.0f} / n = {} n, so n² = {:,.0f} and n = {}\nWith more workers the talking costs more than "
              "they help.",
              work, seconds, work, seconds, work / seconds, best),
            EXACT};
}

inline std::vector<review::Kind> problems() {
    return {{"complexity#counting-steps", "layer-operations", layer_operations},
            {"complexity#counting-steps", "read-the-weights", read_the_weights},
            {"complexity#counting-steps", "cheap-then-expensive", cheap_then_expensive},
            {"complexity#counting-steps", "reads-everything-again", reads_everything_again},
            {"complexity#big-o", "more-data", more_data},
            {"complexity#big-o", "where-they-cross", where_they_cross},
            {"complexity#big-o", "scan-or-jump", scan_or_jump},
            {"complexity#big-o", "what-big-o-says", what_big_o_says},
            {"complexity#halving-logarithmic-time", "looks-for-a-key", looks_for_a_key},
            {"complexity#halving-logarithmic-time", "pages-of-a-tree", pages_of_a_tree},
            {"complexity#halving-logarithmic-time", "load-tests", load_tests},
            {"complexity#amortized-cost", "copies-while-growing", copies_while_growing},
            {"complexity#amortized-cost", "clean-the-files", clean_the_files},
            {"complexity#amortized-cost", "share-a-step", share_a_step},
            {"complexity#sorting-and-merging", "merge-the-files", merge_the_files},
            {"complexity#sorting-and-merging", "deep-page", deep_page},
            {"complexity#sorting-and-merging", "best-of-parts", best_of_parts},
            {"complexity#remember-instead-of-recompute", "tokens-without-cache", tokens_without_cache},
            {"complexity#remember-instead-of-recompute", "spell-check", spell_check},
            {"complexity#greedy-choices", "who-goes-first", who_goes_first},
            {"complexity#greedy-choices", "nearest-driver", nearest_driver},
            {"complexity#greedy-choices", "trust-greedy", trust_greedy},
            {"complexity#limits-of-parallel-speed-up", "more-machines", more_machines},
            {"complexity#limits-of-parallel-speed-up", "one-part-faster", one_part_faster},
            {"complexity#limits-of-parallel-speed-up", "best-number-of-workers", best_number_of_workers}};
}

}  // namespace complexity
