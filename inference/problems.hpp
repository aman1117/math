#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include "inference/decide.hpp"
#include "review/problem.hpp"

namespace inference {

using namespace lab;
using review::Problem;

// ---------------------------------------------------------------- tests and p-values

inline Problem clean_result(Random& rng) {
    const int n = static_cast<int>(rng.randint(5, 13)), misses = static_cast<int>(rng.below(2));
    const std::string what =
        rng.choice(std::vector<std::string>{"training seeds", "benchmark runs", "test days", "servers"});
    const double ways = misses ? 1 + n : 1, all = std::pow(2, n), x = 200 * ways / all;
    return {f("You compare an old and a new version in pairs, once for each of {} {}. The new version is better for {} "
              "of them. Suppose the change does nothing. What is the two-sided p-value?",
              n, what, misses ? f("{}", n - misses) : std::string("all")),
            x, "%",
            f("If nothing happened, every pair is the toss of a coin: 2^{} = {:,.0f} equally likely results.\nAt least "
              "this extreme on one side: {}. Both sides: {:g}.\n{:g} / {:,.0f} = {:.3g}%",
              n, all, misses ? f("1 + {} = {:g}", n, ways) : std::string("1"), 2 * ways, 2 * ways, all, x)};
}

inline Problem what_p_means(Random& rng) {
    const int p = static_cast<int>(rng.randint(1, 4));
    return {f("An A/B test ends with p = {}%. What does this number say?", p),
            0,
            "",
            f("The p-value is calculated inside a world in which nothing happened. So it says how often such a world "
              "looks like your data ({}% of the time), and not how probable this world is.",
              p),
            0.02,
            {f("If the change did nothing, {}% of such tests would give a result at least this extreme.", p),
             f("The change does nothing with probability {}%.", p),
             f("The change works with probability {}%.", 100 - p), f("The new version is {}% better.", p)}};
}

// ---------------------------------------------------------------- errors, power and sample size

inline Problem runs_needed(Random& rng) {
    const int sd = static_cast<int>(rng.randint(3, 40)),
              part = static_cast<int>(rng.choice(std::vector<int>{2, 4, 5, 8, 10}));
    const double effect = static_cast<double>(sd) / part, x = 16.0 * part * part;
    return {
        f("Single runs of a program vary by {} ms (standard deviation). You want to notice a change of {:g} ms in the "
          "average, with 5% false alarms and 80% power. How many runs do you need per version? (Use the rule with 16.)",
          sd, effect),
        x, "runs", f("16 · σ² / δ² = 16 · {}² / {:g}²\n= 16 · {}² = {:.0f}", sd, effect, part, x), 0.03};
}

inline Problem visitors_needed(Random& rng) {
    const int rate = static_cast<int>(rng.randint(2, 30)),
              lift = static_cast<int>(rng.choice(std::vector<int>{1, 2, 5, 10}));
    const double p = rate / 100.0, effect = p * lift / 100, variance = p * (1 - p),
                 x = std::round(16 * variance / (effect * effect));
    return {f("{}% of the visitors buy something. You want to notice a relative improvement of {}%. How many visitors "
              "does each group need? (Use the rule with 16.)",
              rate, lift),
            x, "visitors",
            f("Variance of one yes/no answer: {:g} · {:g} = {:g}.\nThe effect in absolute terms: {}% of {:g} = "
              "{:g}.\n16 · {:g} / {:g}² = {:,.0f}",
              p, 1 - p, variance, lift, p, effect, variance, effect, x),
            0.03};
}

inline Problem weaker_effect(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 60)) * 100, times = static_cast<int>(rng.randint(2, 6));
    const double x = static_cast<double>(n) * times * times;
    return {f("{:,} users per group are enough to notice an effect of some size. How many users per group do you need "
              "for an effect that is {} times smaller?",
              n, times),
            x, "users",
            f("The number of users grows with 1 / effect². {} times smaller means {}² = {} times as many:\n{:,} · {} = "
              "{:,.0f}",
              times, times, times * times, n, times * times, x)};
}

inline Problem false_wins(Random& rng) {
    const int good = static_cast<int>(rng.randint(2, 40)) * 10, power = static_cast<int>(rng.randint(4, 9)) * 10;
    const double found = good * power / 100.0, wrong = (1000 - good) * 0.05, x = 100 * wrong / (wrong + found);
    return {f("Of 1,000 ideas {} really work. Every idea is tested with 5% false alarms and {}% power. What percentage "
              "of the \"significant\" results is false?",
              good, power),
            x, "%",
            f("Found: {} · {:g} = {:g}. False alarms: {} · 0.05 = {:g}.\n{:g} of {:g} significant results are false: "
              "{:.3g}%",
              good, power / 100.0, found, 1000 - good, wrong, wrong, wrong + found, x)};
}

// ---------------------------------------------------------------- comparing two groups

inline Problem two_shares(Random& rng) {
    const int n = static_cast<int>(rng.choice(std::vector<int>{200, 400, 500, 1000, 2000})),
              both = static_cast<int>(rng.randint(10, 50));  // the common share in percent
    const int gap = static_cast<int>(rng.randint(1, 5)), a = n * (both - gap) / 100, b = n * (both + gap) / 100;
    const Comparison c = compare_shares(a, n, b, n);
    const double p = both / 100.0;
    return {
        f("{:,} of {:,} visitors buy with page A, and {:,} of {:,} others buy with page B. What is the z-score of the "
          "difference?",
          a, n, b, n),
        c.z(), "",
        f("Together {:,} of {:,} buy: {}%. One yes/no answer has the variance {:g} · {:g} = {:.4g}.\nStandard error of "
          "the difference: √({:.4g} · 2 / {:,}) = {:.3g} points.\nThe difference is {} points: z = {} / {:.3g} = "
          "{:.3g}",
          a + b, 2 * n, both, p, 1 - p, p * (1 - p), p * (1 - p), n, 100 * c.se, 2 * gap, 2 * gap, 100 * c.se, c.z()),
        0.03};
}

inline Problem disagreements(Random& rng) {
    const int root = static_cast<int>(rng.randint(5, 12)), m = root * root;
    int b = static_cast<int>(rng.randint(m / 2 + 1, m * 4 / 5));
    const int a = m - b, same = static_cast<int>(rng.randint(2, 30)) * 25;
    const double x = static_cast<double>(b - a) / root;
    return {f("Two models answer the same questions. On {} questions both are right or both are wrong. On {} only "
              "model B is right, on {} only model A. What is the z-score of McNemar's test?",
              same, b, a),
            x, "",
            f("Only the {} questions with one right answer count. If the models were equally good, each would be the "
              "toss of a coin.\nA sum of {} tosses with +1 or −1 has the standard deviation √{} = {}.\nz = ({} − {}) / "
              "{} = {:.3g}",
              m, m, m, root, b, a, root, x),
            0.03};
}

inline Problem few_users(Random& rng) {
    const int middle = static_cast<int>(rng.randint(2, 5));  // clicks of an average user
    const int d = static_cast<int>(rng.randint(0, 2)), e = static_cast<int>(rng.randint(1, middle));
    const std::vector<int> clicks = {middle - e, middle + d, middle - d, middle + e};
    const int squares = 2 * (d * d + e * e);
    const double x = 100 * std::sqrt(squares) / 40;
    return {f("Four users open 10 pages each. They click {}, {}, {} and {} times, so the click rate is {}%. What is "
              "the honest standard error of this rate, in percentage points?",
              clicks[0], clicks[1], clicks[2], clicks[3], 10 * middle),
            x, "points",
            f("Only the users are independent, not the 40 page views. An average user clicks {} times.\nDistances of "
              "the users: {:+d}, {:+d}, {:+d}, {:+d}. The squares add up to {}.\n√{} / 40 views = {:.3g} points",
              middle, -e, d, -d, e, squares, squares, x),
            0.03};
}

// ---------------------------------------------------------------- less noise

inline Problem cuped_users(Random& rng) {
    const int rho = static_cast<int>(rng.randint(6, 19)) * 5, n = static_cast<int>(rng.randint(2, 40)) * 50000;
    const double r = rho / 100.0, x = std::round(n * (1 - r * r));
    return {f("A test needs {:,} users per group. Last month's value of each user has a correlation of {:g} with this "
              "month's. How many users per group do you need if you subtract what last month predicts (CUPED)?",
              n, r),
            x, "users",
            f("The variance that is left: 1 − ρ² = 1 − {:g}² = {:.4g}.\nThe number of users is proportional to the "
              "variance: {:,} · {:.4g} = {:,.0f}",
              r, 1 - r * r, n, 1 - r * r, x)};
}

inline Problem true_weights(Random& rng) {
    const int rare = static_cast<int>(rng.randint(1, 10)), high = static_cast<int>(rng.randint(5, 60)),
              low = static_cast<int>(rng.randint(1, 9));
    const double x = rare / 100.0 * high + (1 - rare / 100.0) * low / 10.0;
    return {
        f("A classifier marks {}% of all posts as suspicious. You check 1,000 posts of each kind: {}% of the "
          "suspicious ones break the rules, and {:g}% of the others. What percentage of all posts breaks the rules?",
          rare, high, low / 10.0),
        x, "%",
        f("Give each group its true share, not its share of the sample:\n{:g} · {}% + {:g} · {:g}% = {:.3g}%",
          rare / 100.0, high, 1 - rare / 100.0, low / 10.0, x)};
}

// ---------------------------------------------------------------- chi-square

inline Problem wrong_split(Random& rng) {
    const int half = static_cast<int>(rng.randint(2, 60)) * 5000,
              off = static_cast<int>(std::lround(std::sqrt(half) * static_cast<double>(rng.randint(5, 40)) / 10));
    const double x = 2.0 * off * off / half;
    return {
        f("A test was planned with two equal groups. The log shows {:,} and {:,} users. What is chi-square? (A fair "
          "split is above 10.83 in 0.1% of all tests.)",
          half + off, half - off),
        x, "",
        f("Expected are {:,} in each group, and both counts are {:,} away.\n{:,}² / {:,} + {:,}² / {:,} = {:.4g}\n{}",
          half, off, off, half, off, half, x,
          x > 10.83 ? "That is above 10.83: do not trust this test."
                    : "That is below 10.83: no reason to doubt the split."),
        0.03};
}

inline Problem even_hash(Random& rng) {
    const int e = static_cast<int>(rng.randint(2, 20)) * 10, a = static_cast<int>(rng.randint(1, e / 3)),
              b = static_cast<int>(rng.randint(0, e / 3));
    const Values seen = {static_cast<double>(e + a), static_cast<double>(e - b), static_cast<double>(e - a),
                         static_cast<double>(e + b)};
    const double x = chi_square(seen);
    return {f("A hash function spreads {} keys over 4 servers: {:g}, {:g}, {:g} and {:g}. What is chi-square?", 4 * e,
              seen[0], seen[1], seen[2], seen[3]),
            x, "",
            f("Expected are {} per server. Distances: {}, {}, {}, {}.\n({} + {} + {} + {}) / {} = {:.3g}\n(A fair hash "
              "gives 3 on average, and more than 7.8 in 5% of all cases.)",
              e, a, -b, -a, b, a * a, b * b, a * a, b * b, e, x),
            0.03};
}

// ---------------------------------------------------------------- many tests at once

inline Problem lucky_winner(Random& rng) {
    const int m = static_cast<int>(rng.randint(3, 60)), level = static_cast<int>(rng.choice(std::vector<int>{1, 5}));
    const double x = 100 * (1 - std::pow(1 - level / 100.0, m));
    return {f("You test {} independent changes that all do nothing. The limit is p < {}%. How likely is at least one "
              "\"significant\" result?",
              m, level),
            x, "%",
            f("One test stays quiet with probability {:g}. All {} stay quiet with {:g}^{} = {:.3g}.\nAt least one does "
              "not: 1 − {:.3g} = {:.3g}%",
              1 - level / 100.0, m, 1 - level / 100.0, m, 1 - x / 100, 1 - x / 100, x)};
}

inline Problem sorted_list(Random& rng) {
    Values p;
    while (p.size() < 5) {
        const double v = static_cast<double>(rng.randint(1, 60)) / 1000;
        bool clear = std::find(p.begin(), p.end(), v) == p.end();
        for (int k = 1; k <= 5; ++k) clear &= std::abs(v - 0.01 * k) > 0.0005;  // nobody likes a tie with a limit
        if (clear) p.push_back(v);
    }
    std::sort(p.begin(), p.end());
    const auto wins = accepted(p, Rule::benjamini_hochberg);
    const auto x = static_cast<double>(std::count(wins.begin(), wins.end(), true));
    std::string steps;
    for (int k = 1; k <= 5; ++k)
        steps += f("{}{:.3f} {} {:.2f}", k > 1 ? ", " : "", p[static_cast<std::size_t>(k - 1)],
                   p[static_cast<std::size_t>(k - 1)] <= 0.01 * k ? "≤" : ">", 0.01 * k);
    return {
        f("Five tests gave the p-values {:.3f}, {:.3f}, {:.3f}, {:.3f} and {:.3f}. How many results does the "
          "Benjamini–Hochberg rule accept at 5%?",
          p[0], p[1], p[2], p[3], p[4]),
        x, "",
        f("Compare place k with k · 5% / 5:\n{}.\n{}", steps,
          x > 0 ? f("The LAST place that is below its limit counts, and everything before it is accepted too: {:g}.", x)
                : std::string("No place is below its limit, so no result is accepted: 0."))};
}

// ---------------------------------------------------------------- peeking

inline Problem betting_money(Random& rng) {
    const int heads = static_cast<int>(rng.randint(5, 13)), tails = static_cast<int>(rng.randint(0, 4));
    const double x = std::pow(1.5, heads) * std::pow(0.5, tails);
    return {f("You bet 1 dollar against \"this change does nothing\". Every pair that the new version wins multiplies "
              "your money by 1.5, every pair it loses by 0.5. It wins {} and loses {}. How many dollars do you have?",
              heads, tails),
            x, "dollars",
            f("1.5^{} · 0.5^{} = {:.4g}\n{}", heads, tails, x,
              x >= 20 ? "That is at least 20, so you may stop and call it significant, however often you have looked."
                      : "That is less than 20. Go on: 20 dollars are needed for 5% false alarms at any time."),
            0.03};
}

inline Problem another_week(Random& rng) {
    const int p = static_cast<int>(rng.randint(6, 12)), days = static_cast<int>(rng.randint(7, 21));
    return {f("A test was planned for {} days. At the end p = {}%. A colleague says: \"Almost! Let it run for the same "
              "time again, and then we decide with p < 5%.\" What is wrong?",
              days, p),
            0,
            "",
            "With a small p-value the test would have ended at the first look. So there are two looks, and each of "
            "them can give a false alarm. For two equal portions of data that makes 8.3% instead of 5%.",
            0.02,
            {"These are two looks at the test, so useless changes win in more than 5% of all cases.",
             "Nothing: more data always make a test better.",
             "The second half of the data is not independent of the first half.",
             f("After {} days p can only become larger.", days)}};
}

// ---------------------------------------------------------------- cause or coincidence

inline Problem who_chose(Random& rng) {
    const int heavy = static_cast<int>(rng.randint(8, 20)), light = static_cast<int>(rng.randint(1, 5)),
              gain = static_cast<int>(rng.randint(0, 3)), on = static_cast<int>(rng.randint(6, 9));
    const double with = (on * (heavy + gain) + (10 - on) * (light + gain)) / 10.0,
                 without = ((10 - on) * heavy + on * light) / 10.0, x = with - without;
    return {f("Heavy users order {} times a month, light users {}. A new feature really {}. {} of 10 heavy users "
              "switch it on, but only {} of 10 light users. How large does the effect look if you compare users with "
              "and without the feature?",
              heavy, light == 1 ? std::string("once") : f("{} times", light),
              gain ? f("brings everybody {} more", gain) : std::string("changes nothing"), on, 10 - on),
            x, "orders",
            f("With: ({} · {} + {} · {}) / 10 = {:g}. Without: ({} · {} + {} · {}) / 10 = {:g}.\nThe comparison says "
              "{:g}, the truth is {}. The rest comes from who switched it on.",
              on, heavy + gain, 10 - on, light + gain, with, 10 - on, heavy, on, light, without, x, gain)};
}

inline Problem kept_lines(Random& rng) {
    const int errors = static_cast<int>(rng.randint(5, 80)), kept = static_cast<int>(rng.randint(10, 90)),
              rate = static_cast<int>(rng.choice(std::vector<int>{10, 20, 50, 100}));
    const double all = errors + static_cast<double>(kept) * rate, x = 100 * errors / all;
    return {f("A log system keeps all errors, but only 1 of {} normal lines. It kept {} errors and {} normal lines. "
              "What percentage of the original lines were errors?",
              rate, errors, kept),
            x, "%",
            f("Every kept line stands for 1 / probability lines: an error for 1, a normal line for {}.\n{} + {} · {} = "
              "{:,.0f} lines. {} / {:,.0f} = {:.3g}%",
              rate, errors, kept, rate, all, errors, all, x)};
}

inline Problem other_ranking(Random& rng) {
    const int shown = static_cast<int>(rng.choice(std::vector<int>{60, 70, 75, 80, 90})),
              wanted = static_cast<int>(rng.randint(1, 5)) * 10;
    const int rate_a = static_cast<int>(rng.randint(2, 20)), rate_b = static_cast<int>(rng.randint(2, 40)),
              a = 10 * shown * rate_a / 100, b = 10 * (100 - shown) * rate_b / 100;
    const double wa = static_cast<double>(wanted) / shown, wb = (100.0 - wanted) / (100 - shown), x = a * wa + b * wb;
    return {f("The old ranking shows video A with probability {}% and video B with {}%. In 1,000 views, A got {} "
              "clicks and B got {}. How many clicks would a ranking get that shows A with {}% and B with {}%?",
              shown, 100 - shown, a, b, wanted, 100 - wanted),
            x, "clicks",
            f("Weight each click by new probability / old probability:\nA: {} / {} = {:.3g}, B: {} / {} = {:.3g}.\n{} "
              "· {:.3g} + {} · {:.3g} = {:.4g}",
              wanted, shown, wa, 100 - wanted, 100 - shown, wb, a, wa, b, wb, x),
            0.03};
}

// ---------------------------------------------------------------- updating beliefs

inline Problem few_reviews(Random& rng) {
    const int c = static_cast<int>(rng.randint(1, 6)) * 5, usual = static_cast<int>(rng.randint(34, 42));
    int n, stars;  // tenths of a star
    do {           // only averages that whole stars can give: one review is never 4.7
        n = static_cast<int>(rng.randint(1, 30));
        stars = static_cast<int>(rng.below(3) ? rng.randint(usual + 4, 50) : rng.randint(22, usual - 4));
    } while (std::abs(std::round(stars * n / 10.0) / n - stars / 10.0) > 0.049);
    const double x = shrunk(stars / 10.0, n, usual / 10.0, c);
    return {f("A new shop has an average of {:.1f} stars from {} review{}. The average of all shops is {:.1f}. Pull "
              "the new shop towards it with {} imaginary reviews. What is the result?",
              stars / 10.0, n, n == 1 ? "" : "s", usual / 10.0, c),
            x, "stars",
            f("({} · {:.1f} + {} · {:.1f}) / ({} + {}) = {:.4g} / {} = {:.3g}", c, usual / 10.0, n, stars / 10.0, c, n,
              c * usual / 10.0 + n * stars / 10.0, c + n, x),
            0.005};
}

inline Problem rate_from_clicks(Random& rng) {
    const int yes = static_cast<int>(rng.randint(0, 12)), no = static_cast<int>(rng.randint(yes ? 0 : 2, 12));
    const Beta b = Beta{}.after(yes, no);
    return {f("At first you find every click rate from 0 to 1 equally plausible. Then {} of {} visitors click. What "
              "click rate do you expect for the next visitor?",
              yes, yes + no),
            100 * b.mean(), "%",
            f("Beta(1, 1) becomes Beta(1 + {}, 1 + {}).\nIts mean is (successes + 1) / (tries + 2) = {} / {} = {:.3g}%",
              yes, no, yes + 1, yes + no + 2, 100 * b.mean())};
}

inline std::vector<review::Kind> problems() {
    return {{"inference#tests-and-p-values", "clean-result", clean_result},
            {"inference#tests-and-p-values", "what-p-means", what_p_means},
            {"inference#errors-power-and-sample-size", "runs-needed", runs_needed},
            {"inference#errors-power-and-sample-size", "visitors-needed", visitors_needed},
            {"inference#errors-power-and-sample-size", "weaker-effect", weaker_effect},
            {"inference#errors-power-and-sample-size", "false-wins", false_wins},
            {"inference#comparing-two-groups", "two-shares", two_shares},
            {"inference#comparing-two-groups", "disagreements", disagreements},
            {"inference#comparing-two-groups", "few-users", few_users},
            {"inference#less-noise-pairs-strata-and-control-variates", "cuped-users", cuped_users},
            {"inference#less-noise-pairs-strata-and-control-variates", "true-weights", true_weights},
            {"inference#chi-square-do-the-counts-fit", "wrong-split", wrong_split},
            {"inference#chi-square-do-the-counts-fit", "even-hash", even_hash},
            {"inference#many-tests-at-once", "lucky-winner", lucky_winner},
            {"inference#many-tests-at-once", "sorted-list", sorted_list},
            {"inference#peeking", "betting-money", betting_money},
            {"inference#peeking", "another-week", another_week},
            {"inference#cause-or-coincidence", "who-chose", who_chose},
            {"inference#cause-or-coincidence", "kept-lines", kept_lines},
            {"inference#cause-or-coincidence", "other-ranking", other_ranking},
            {"inference#updating-beliefs-with-data", "few-reviews", few_reviews},
            {"inference#updating-beliefs-with-data", "rate-from-clicks", rate_from_clicks}};
}

}  // namespace inference
