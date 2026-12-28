#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <cmath>
#include <numeric>

#include "review/problem.hpp"
#include "statistics/recipes.hpp"

namespace statistics {

using namespace lab;
using review::Problem;

/// "3, 8, 12" for a list of whole numbers.
inline std::string listed(const Values& v) {
    std::string s;
    for (const double x : v) s += (s.empty() ? "" : ", ") + f("{:g}", x);
    return s;
}

inline Problem median_by_hand(Random& rng) {
    Values v;
    for (int i = 0; i < 6; ++i) v.push_back(static_cast<double>(rng.randint(5, 60)));
    v.push_back(static_cast<double>(rng.randint(40, 200)) * 10);
    rng.shuffle(v);
    const double x = median(v);
    return {f("Seven response times in ms: {}. What does a typical user see: what is the median?", listed(v)), x, "ms",
            f("Sort: {}.\nThe middle one of seven is the fourth: {:g} ms.\n(The mean is {:.0f} ms, because the largest "
              "value drags it up. The median only counts.)",
              listed(sorted(v)), x, average(v)),
            0.004};
}

inline Problem mean_for_a_total(Random& rng) {
    const int millions = static_cast<int>(rng.randint(2, 40)) * 10, mid = static_cast<int>(rng.randint(2, 9)) * 100,
              mean = mid * static_cast<int>(rng.randint(3, 12));
    const double x = millions * 1e6 * mean / 1e9;
    return {f("A store keeps {} million objects. Their median size is {} bytes, their mean size {:,} bytes. How many "
              "GB is that in total (1 GB = 10^9 bytes)?",
              millions, mid, mean),
            x, "GB",
            f("A total needs the mean: number × mean.\n{} · 10^6 × {:,} bytes = {:.4g} · 10^9 bytes = {:.4g} GB\n(With "
              "the median you would plan for {:.4g} GB. The few large objects carry most of the bytes.)",
              millions, mean, x, x, millions * 1e6 * mid / 1e9)};
}

inline Problem percentile_by_counting(Random& rng) {
    Values v;
    double t = static_cast<double>(rng.randint(3, 12));
    for (int i = 0; i < 20; ++i) {
        v.push_back(t);
        t += static_cast<double>(rng.randint(1, i < 14 ? 3 : 30));
    }
    const int percent = std::vector<int>{25, 50, 75, 80, 85, 90, 92, 95}[static_cast<std::size_t>(rng.below(8))],
              place = (percent * 20 + 99) / 100;
    const double x = v[static_cast<std::size_t>(place - 1)];
    return {f("Twenty sorted response times in ms: {}. What is the p{} by the nearest-rank rule?", listed(v), percent),
            x, "ms",
            f("The place: {:.2f} × 20 = {:g}{}.\nThe value at place {} is {:g} ms: {} of 20 requests took that long or "
              "less.",
              percent / 100.0, percent * 0.2, percent % 5 ? f(", rounded up to {}", place) : "", place, x, place),
            0.004};
}

inline Problem enough_requests(Random& rng) {
    const int nines = static_cast<int>(rng.randint(0, 2)), rate = static_cast<int>(rng.randint(1, 20)) * 25;
    const double beyond = std::vector<double>{0.05, 0.01, 0.001}[static_cast<std::size_t>(nines)], n = 100 / beyond,
                 x = n / rate;
    return {f("A service gets {} requests per second. You want at least 100 requests beyond the p{:g}, so that you can "
              "trust it. How many seconds must you collect?",
              rate, 100 * (1 - beyond)),
            x, "s",
            f("A share of {:g} lies beyond this percentile, so you need 100 / {:g} = {:,.0f} requests.\n{:,.0f} / {} "
              "per second = {:.4g} s",
              beyond, beyond, n, n, rate, x)};
}

inline Problem rank_to_percent(Random& rng) {
    const int players = static_cast<int>(rng.randint(2, 90)), rank = static_cast<int>(rng.randint(1, 400)) * 1000;
    const double x = 100 * (1 - rank / (players * 1e6));
    return {f("A game has {} million players. You are at rank {:,}, counted from the best. What percentage of the "
              "players are behind you? (Two decimals.)",
              players, rank),
            x, "%",
            f("{:,} / {:,} = {:.4f}% are at your rank or better.\nBehind you: 100% − {:.4f}% = {:.2f}%", rank,
              players * 1000000, 100 - x, 100 - x, x),
            0.0006};
}

inline Problem average_speed(Random& rng) {
    const int slow = static_cast<int>(rng.randint(2, 12)) * 5, fast = slow * static_cast<int>(rng.randint(2, 8));
    const double x = 2.0 / (1.0 / slow + 1.0 / fast);
    return {f("A job reads one half of its data at {} MB/s and the other half, of the same size, at {} MB/s. What is "
              "the average speed for the whole job?",
              fast, slow),
            x, "MB/s",
            f("Equal sizes, so the time must stay the same: the harmonic mean.\n2 / (1/{} + 1/{}) = {:.4g} MB/s\n(The "
              "usual average, {:g} MB/s, forgets that the slow half takes {} times as long.)",
              fast, slow, x, (slow + fast) / 2.0, fast / slow)};
}

inline Problem typical_factor(Random& rng) {
    const double a = static_cast<double>(rng.randint(2, 9)) / 10, b = static_cast<double>(rng.randint(10, 60)) / 100,
                 x = std::sqrt(a * b);
    return {f("A gradient passes two layers. The first multiplies its size by {:g}, the second by {:g}. What is the "
              "typical factor per layer?",
              a, b),
            x, "",
            f("Factors are multiplied, so the product must stay the same: the geometric mean.\n{:g} × {:g} = {:.4g}, "
              "and √{:.4g} = {:.4g}",
              a, b, a * b, a * b, x)};
}

inline Problem which_total(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "Version B converts better than version A on Friday and on Saturday. In the total of both days A is "
            "better. Which explanation is possible?",
            0,
            "",
            "A total is weighted by the version's own users. If B got most of its users on a bad day, its total is "
            "pulled down (Simpson's paradox).",
            0.02,
            {"B got a larger part of its users on the day on which everybody buys less.",
             "One of the numbers must be wrong.", "B is better only by chance.",
             "The two days must have had the same number of users."}};
    if (choice == 1)
        return {"Ten servers report their average latency. How do you get the average over all requests?",
                0,
                "",
                "The total time is the sum of (requests × average) over the servers. Divide it by the number of all "
                "requests.",
                0.02,
                {"Weight each server's average by its number of requests.", "Average the ten averages.",
                 "Take the median of the ten averages.", "Take the harmonic mean of the ten averages."}};
    return {
        "A change raises the share of buyers by 6 percentage points, but only among the 10% of the users who see it. "
        "What do you measure if you compare ALL users?",
        0,
        "",
        "0.1 × 6 + 0.9 × 0 = 0.6 points. The other 90% dilute the effect, so compare only the users who could see the "
        "change.",
        0.02,
        {"An effect of 0.6 points.", "An effect of 6 points.", "An effect of 60 points.",
         "No effect at all, exactly 0."}};
}

inline Problem percentile_from_buckets(Random& rng) {
    const int edge = static_cast<int>(rng.randint(1, 10)) * 20, first = static_cast<int>(rng.randint(80, 92)) * 10,
              second = 970 - first, percent = rng.below(2) ? 95 : 90, place = percent * 10;
    const bool low = place <= first;
    const double x =
        low ? edge * static_cast<double>(place) / first : edge + edge * static_cast<double>(place - first) / second;
    return {f("A histogram of 1,000 requests: 0–{} ms: {}, {}–{} ms: {}, {}–{} ms: 30. Which p{} do you read from it, "
              "if the values of a bucket are spread evenly?",
              edge, first, edge, 2 * edge, second, 2 * edge, 4 * edge, percent),
            x, "ms",
            f("The place is {:.2f} × 1000 = {}.\n", percent / 100.0, place) +
                (low ? f("It lies in the first bucket: {} × {}/{} = {:.4g} ms", edge, place, first, x)
                     : f("It lies in the second bucket: {} + {} × ({} − {})/{} = {:.4g} ms", edge, edge, place, first,
                         second, x))};
}

inline Problem alarm_delay(Random& rng) {
    const int window = std::vector<int>{10, 30, 60, 120, 360}[static_cast<std::size_t>(rng.below(5))],
              jump = static_cast<int>(rng.randint(2, 20));
    const double limit = static_cast<double>(rng.randint(2, 9)) / 10 * jump, x = window * limit / jump;
    return {f("The error rate jumps from 0% to {}% and stays there. An alarm looks at the average of the last {} "
              "minutes and rings at {:g}%. After how many minutes does it ring?",
              jump, window, limit),
            x, "minutes",
            f("After t minutes, t of the {} minutes in the window are bad: the average is {} × t / {}.\nIt reaches "
              "{:g} at t = {} × {:g} / {} = {:.4g} minutes",
              window, jump, window, limit, window, limit, jump, x)};
}

inline Problem exponential_step(Random& rng) {
    const double beta = static_cast<double>(rng.randint(5, 9)) / 10;
    const int old = static_cast<int>(rng.randint(5, 40)) * 5, fresh = old * static_cast<int>(rng.randint(2, 9));
    const double x = beta * old + (1 - beta) * fresh;
    return {f("A load balancer keeps an exponential average of the latency: new average = {:g} × old average + {:g} × "
              "new value. It stands at {} ms. The next request takes {} ms. What is the average now?",
              beta, round_to(1 - beta, 1), old, fresh),
            x, "ms",
            f("{:g} × {} + {:g} × {} = {:g} + {:g} = {:.4g} ms", beta, old, round_to(1 - beta, 1), fresh, beta * old,
              (1 - beta) * fresh, x)};
}

inline Problem age_of_an_average(Random& rng) {
    const int steps = static_cast<int>(rng.randint(3, 60));  // the share of the new value is 1/steps
    const double beta = round_to(1 - 1.0 / steps, 3), x = beta / (1 - beta);
    return {f("A loss is smoothed with an exponential average that keeps the share β = {:g} of the old average. How "
              "many steps old are its data on average?",
              beta),
            x, "steps",
            f("β / (1 − β) = {:g} / {:.4g} = {:.4g} steps.\n(So a curve that is still falling looks worse than it is.)",
              beta, 1 - beta, x),
            0.005};
}

inline Problem how_many_orders(Random& rng) {
    const int k = static_cast<int>(rng.randint(3, 6)), top = static_cast<int>(rng.randint(10, 80)) * k;
    Values seen = {static_cast<double>(top)};
    while (static_cast<int>(seen.size()) < k) {
        const double id = static_cast<double>(rng.randint(1, top - 1));
        if (std::find(seen.begin(), seen.end(), id) == seen.end()) seen.push_back(id);
    }
    rng.shuffle(seen);
    const double x = top * (1 + 1.0 / k) - 1;
    return {f("A shop numbers its orders 1, 2, 3, ... You have seen {} of today's numbers at random: {}. What is the "
              "unbiased estimate of the number of orders?",
              k, listed(seen)),
            x, "orders",
            f("The largest number is m = {}. On average one gap of size m/k − 1 lies above it.\nm · (1 + 1/k) − 1 = {} "
              "× (1 + 1/{}) − 1 = {:.4g}",
              top, top, k, x),
            0.0005};
}

inline Problem pairs_of_successes(Random& rng) {
    const int n = static_cast<int>(rng.randint(5, 12)), c = static_cast<int>(rng.randint(3, n - 1));
    const double x = c * (c - 1.0) / (n * (n - 1.0)), plug = static_cast<double>(c) * c / (n * n);
    return {f("An agent solved a task in {} of {} independent runs. What is the unbiased estimate of the probability "
              "that two runs in a row succeed?",
              c, n),
            x, "",
            f("Count pairs of different runs: {}·{}/2 = {} are both successful, out of {}·{}/2 = {}.\n{} / {} = "
              "{:.4g}\n(Squaring {}/{} gives {:.3f}, which is too high on average.)",
              c, c - 1, c * (c - 1) / 2, n, n - 1, n * (n - 1) / 2, c * (c - 1) / 2, n * (n - 1) / 2, x, c, n, plug),
            0.005};
}

inline Problem loss_of_a_text(Random& rng) {
    double p[3];
    for (double& x : p) x = static_cast<double>(rng.randint(5, 95)) / 100;
    const double x = -(std::log(p[0]) + std::log(p[1]) + std::log(p[2])) / 3;
    return {f("A language model gave the three tokens that really came next the probabilities {:g}, {:g} and {:g}. "
              "What is its loss, the average of −ln p?",
              p[0], p[1], p[2]),
            x, "",
            f("−ln {:g} = {:.3f}, −ln {:g} = {:.3f}, −ln {:g} = {:.3f}\nAverage: {:.4g}. (The smaller the loss, the "
              "more probable is the text under the model: maximum likelihood.)",
              p[0], -std::log(p[0]), p[1], -std::log(p[1]), p[2], -std::log(p[2]), x)};
}

inline Problem how_much_more_likely(Random& rng) {
    const int n = static_cast<int>(rng.randint(5, 12)), c = static_cast<int>(rng.randint(n / 2 + 1, n - 1));
    const double p = static_cast<double>(c) / n,
                 x = std::exp(log_likelihood(p, c, n - c) - log_likelihood(0.5, c, n - c));
    return {f("A new retry logic worked in {} of {} tests. How many times more probable is this result with the best "
              "success probability than with 0.5?",
              c, n),
            x, "times",
            f("The best p is the share of successes, {}/{} = {:.4g}.\n{:.4g}^{} × {:.4g}^{} = {:.4g}, and 0.5^{} = "
              "{:.4g}\nThe ratio is {:.4g}. (The number of possible orders is the same in both and cancels.)",
              c, n, p, p, c, 1 - p, n - c, std::exp(log_likelihood(p, c, n - c)), n, std::pow(0.5, n), x),
            0.03};
}

inline Problem error_bar_of_a_share(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 40)) * 50, percent = static_cast<int>(rng.randint(20, 80));
    const double p = percent / 100.0, x = 100 * 1.96 * std::sqrt(p * (1 - p) / n);
    return {f("A model answers {}% of {:,} random test questions correctly. What is the ± of its 95% interval, in "
              "percentage points?",
              percent, n),
            x, "points",
            f("Standard error: √({:g} × {:g} / {:,}) = {:.4f}\n1.96 × {:.4f} = {:.4f}, that is ± {:.3g} points", p,
              round_to(1 - p, 2), n, x / 196, x / 196, x / 100, x)};
}

inline Problem no_failure_seen(Random& rng) {
    const int n = static_cast<int>(rng.randint(10, 200)) * 10;  // from 100 on, 3/n and the exact answer agree within 2%
    const double x = 300.0 / n;
    return {
        f("{:,} random test runs, not one failure. What is the upper end of the 95% interval for the failure "
          "probability, in percent?",
          n),
        x, "%",
        f("(1 − p)^{:,} = 0.05 gives p ≈ 3/{:,} (the rule of three)\n= {:.4g}%. (The runs do not show that p is 0.)", n,
          n, x),
        0.03};
}

inline Problem what_95_means(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return {
            "A test reports a 95% confidence interval from 61% to 79%. What does the 95% say?",
            0,
            "",
            "The truth stands still, the interval depends on the sample. The 95% describes the recipe over many tests.",
            0.02,
            {"If the whole test is repeated often, about 95% of the intervals contain the truth.",
             "The truth lies between 61% and 79% with probability 95%.",
             "95% of the single results lie between 61% and 79%.",
             "The next test will give a value between 61% and 79% with probability 95%."}};
    if (choice == 1)
        return {"You want a 95% interval that is half as wide. What do you do?",
                0,
                "",
                "The standard error is σ/√n. Half the error needs four times the data.",
                0.02,
                {"Collect four times as many data.", "Collect twice as many data.", "Resample the data twice as often.",
                 "Use 90% instead of 95%."}};
    return {
        "15 of 15 answers are right. The simple recipe (share ± 1.96 standard errors) gives 100% ± 0. What is wrong?",
        0,
        "",
        "The standard error is computed from the measured share, and for 15 of 15 it is 0. The Wilson interval says "
        "80% to 100%.",
        0.02,
        {"The recipe fails for shares near 0 or 1 with few data; use the Wilson interval.",
         "Nothing: the model is always right.", "The interval must be 100% ± 1.96%.",
         "1.96 must be replaced by 2.576."}};
}

inline Problem missing_in_a_resample(Random& rng) {
    const int n = static_cast<int>(rng.randint(3, 40));
    const double x = 100 * std::pow(1 - 1.0 / n, n);
    return {f("You bootstrap a sample of {} values: you draw {} times with putting back. With which probability (in "
              "percent) is the largest value missing in a resample?",
              n, n),
            x, "%",
            f("One draw misses it with probability 1 − 1/{}. All {} draws are independent:\n(1 − 1/{})^{} = {:.4g}%. "
              "(For large samples this is 1/e = 36.8%.)",
              n, n, n, n, x)};
}

inline Problem what_to_resample(Random& rng) {
    if (rng.below(2))
        return {
            "An experiment has 5,000 users with 60,000 page views. You want an error bar for the click rate per page "
            "view with the bootstrap. What do you draw with putting back?",
            0,
            "",
            "Page views of the same user are alike. The users are the independent units, so draw users and take all "
            "their page views along.",
            0.02,
            {"Users, each with all of their page views.", "Single page views.", "Single clicks.", "Days."}};
    return {"You have 100 response times. Which number can you NOT get a useful error bar for with the bootstrap?",
            0,
            "",
            "A resample can never contain a value above the largest one in the sample. The p99.9 of 100 values is that "
            "largest value, so the bootstrap can't show how far off it is.",
            0.02,
            {"The p99.9.", "The median.", "The mean.", "The share of requests below 50 ms."}};
}

inline Problem kept_share(Random& rng) {
    const int keep = std::vector<int>{1, 2, 5, 10, 20}[static_cast<std::size_t>(rng.below(5))],
              percent = static_cast<int>(rng.randint(10, 90));
    const double q = percent / 100.0, w = keep / 100.0, x = 100 * q / (q + (1 - q) / w);
    return {f("A fraud model was trained with all fraud cases but only {}% of the good payments. For a payment it says "
              "{}%. What is the real probability of fraud, in percent?",
              keep, percent),
            x, "%",
            f("In the training data the odds are {} : {}. In reality there are {:g} times as many good payments: {} : "
              "{:g}.\n{} / ({} + {:g}) = {:.4g}%",
              percent, 100 - percent, 1 / w, percent, (100 - percent) / w, percent, percent, (100 - percent) / w, x)};
}

inline Problem median_with_cut_off(Random& rng) {
    const int cut = static_cast<int>(rng.randint(2, 6)) * 10, open = static_cast<int>(rng.randint(1, 3));
    Values done(static_cast<std::size_t>(cut - 1));
    std::iota(done.begin(), done.end(), 1.0);
    rng.shuffle(done);
    done.resize(static_cast<std::size_t>(7 - open));
    done = sorted(done);
    const double x = done[3];
    return {f("Seven jobs run with a time limit of {} minutes. The finished ones took {} minutes, {} {} stopped at the "
              "limit. What is the median running time of all seven jobs?",
              cut, listed(done), open, open == 1 ? "was" : "were"),
            x, "minutes",
            f("The stopped jobs belong to the end of the sorted list as \"more than {}\".\nThe middle one of seven is "
              "the fourth: {:g} minutes. (The median of only the finished jobs would be {:g}.)",
              cut, x, median(done)),
            0.004};
}

inline Problem which_bias(Random& rng) {
    const std::vector<std::string> names = {"Survivorship: only those who are still there are counted.",
                                            "Coordinated omission: the client pauses while the server is slow.",
                                            "Leakage: the data already contain the answer.",
                                            "Winner's curse: the best of many noisy scores is too high.",
                                            "Censoring: unfinished cases are counted as finished or thrown away."};
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"A yearly survey asks all current customers how happy they are. The result is excellent every year.",
         "Unhappy customers have left and are not asked."},
        {"A load test sends the next request when the last answer has arrived. Its p99 is far better than what users "
         "see.",
         "During a stall the client sends nothing, so the slow requests are missing."},
        {"A model predicts whether a user clicks. One input is \"clicks on this item today\", computed when the day "
         "was over. It is excellent offline and poor in production.",
         "The input contains the click that is to be predicted."},
        {"You try 50 prompts on 100 questions, choose the best one and report its score. New questions give a lower "
         "score.",
         "The maximum of 50 noisy numbers is higher than the truth. Test the winner on new questions."},
        {"A fraud model counts every payment without a complaint as good, also the payments of last week.",
         "Complaints arrive weeks later. The recent payments are unfinished cases, not good ones."}};
    const auto i = static_cast<std::size_t>(rng.below(static_cast<i64>(cases.size())));
    std::vector<std::string> choices = {names[i]};
    for (std::size_t k = 1; k < 4; ++k) choices.push_back(names[(i + k) % names.size()]);
    return {cases[i].first + " Which problem is it?", 0, "", cases[i].second, 0.02, choices};
}

inline std::vector<review::Kind> problems() {
    return {{"statistics#mean-and-median", "median-by-hand", median_by_hand},
            {"statistics#mean-and-median", "mean-for-a-total", mean_for_a_total},
            {"statistics#percentiles", "percentile-by-counting", percentile_by_counting},
            {"statistics#percentiles", "enough-requests", enough_requests},
            {"statistics#percentiles", "rank-to-percent", rank_to_percent},
            {"statistics#averages-that-mislead", "average-speed", average_speed},
            {"statistics#averages-that-mislead", "typical-factor", typical_factor},
            {"statistics#averages-that-mislead", "which-total", which_total},
            {"statistics#histograms", "percentile-from-buckets", percentile_from_buckets},
            {"statistics#moving-and-exponential-averages", "alarm-delay", alarm_delay},
            {"statistics#moving-and-exponential-averages", "exponential-step", exponential_step},
            {"statistics#moving-and-exponential-averages", "age-of-an-average", age_of_an_average},
            {"statistics#estimators-bias-and-variance", "how-many-orders", how_many_orders},
            {"statistics#estimators-bias-and-variance", "pairs-of-successes", pairs_of_successes},
            {"statistics#maximum-likelihood", "loss-of-a-text", loss_of_a_text},
            {"statistics#maximum-likelihood", "how-much-more-likely", how_much_more_likely},
            {"statistics#confidence-intervals", "error-bar-of-a-share", error_bar_of_a_share},
            {"statistics#confidence-intervals", "no-failure-seen", no_failure_seen},
            {"statistics#confidence-intervals", "what-95-means", what_95_means},
            {"statistics#the-bootstrap", "missing-in-a-resample", missing_in_a_resample},
            {"statistics#the-bootstrap", "what-to-resample", what_to_resample},
            {"statistics#samples-that-lie", "kept-share", kept_share},
            {"statistics#samples-that-lie", "median-with-cut-off", median_with_cut_off},
            {"statistics#samples-that-lie", "which-bias", which_bias}};
}

}  // namespace statistics
