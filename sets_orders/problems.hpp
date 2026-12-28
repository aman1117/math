#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "review/problem.hpp"
#include "sets_orders/history.hpp"

namespace sets_orders {

using namespace lab;
using review::Problem;

constexpr double EXACT = 1e-3;  // for answers that are counted: only the exact number is right

inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }
inline std::string listed(const std::vector<int>& v) {
    std::vector<std::string> s;
    for (const int x : v) s.push_back(std::to_string(x));
    return join(s, ", ");
}

// ---------------------------------------------------------------- sets

inline Problem different_visitors(Random& rng) {
    const int a = pick(rng, 20, 90) * 10, b = pick(rng, 20, 90) * 10, both = pick(rng, 1, std::min(a, b) / 10 - 1) * 10;
    const int x = a + b - both;
    return {
        f("A page has {} different visitors on Monday and {} on Tuesday. {} people came on both days. How many "
          "different people came on the two days together?",
          a, b, both),
        static_cast<double>(x), "people",
        f("Adding the two numbers counts the {} people of both days twice.\n{} + {} − {} = {}", both, a, b, both, x),
        EXACT};
}

inline Problem missing_events(Random& rng) {
    const int both = pick(rng, 200, 900), lost = pick(rng, 3, 60), fake = pick(rng, 3, 60);
    const bool ask_lost = rng.random() < 0.5;
    return {f("A database holds {} orders. A broker holds events for {} different orders. {} order numbers are on both "
              "sides. How many {}?",
              both + lost, both + fake, both, ask_lost ? "orders have no event" : "events belong to no order"),
            static_cast<double>(ask_lost ? lost : fake), "",
            f("Take away what is on both sides:\n{} − {} = {}", ask_lost ? both + lost : both + fake, both,
              ask_lost ? lost : fake),
            EXACT};
}

inline Problem safe_offset(Random& rng) {
    const int first = pick(rng, 10, 90) * 10, run = pick(rng, 0, 3);
    std::vector<int> done;
    for (int k = 0; k < run; ++k) done.push_back(first + k);
    for (int k = run + 1; k <= run + 5; ++k)
        if (rng.random() < 0.6) done.push_back(first + k);
    if (done.empty()) done.push_back(first + run + 1);
    rng.shuffle(done);
    const int x = first + run;
    return {f("A consumer started at message {}. Several workers have finished these messages, in this order: {}. What "
              "is the lowest message that is not finished yet?",
              first, listed(done)),
            static_cast<double>(x), "",
            f("Count up from {} and stop at the first number that is not in the list: {}.\nEverything before it is "
              "safe to report as done. What is finished above it will come again after a crash.",
              first, x),
            1e-6};
}

inline Problem shared_words(Random& rng) {
    const std::vector<std::string> words = {"red", "blue", "fish", "boat"};
    std::map<std::string, int> count[2];
    std::string text[2];
    for (int t = 0; t < 2; ++t) {
        std::vector<std::string> w;
        const int n = pick(rng, 4, 7);
        for (int k = 0; k < n; ++k) {
            w.push_back(rng.choice(words));
            ++count[t][w.back()];
        }
        text[t] = join(w, " ");
    }
    int x = 0;
    std::string how;
    for (const std::string& w : words) {
        const int both = std::min(count[0][w], count[1][w]);
        x += both;
        how += f("\n{}: {} and {} times, shared {}", w, count[0][w], count[1][w], both);
    }
    return {f("How many words do these two answers share, if repeated words count as often as they appear on both "
              "sides?\n  \"{}\"\n  \"{}\"",
              text[0], text[1]),
            static_cast<double>(x), "words",
            "Take the smaller count of every word and add them up." + how + f("\nTogether: {}", x), EXACT};
}

// ---------------------------------------------------------------- relations

inline Problem how_many_pages(Random& rng) {
    const std::vector<std::string> pages = {"a", "b", "c"};
    std::set<std::string> forms;
    std::vector<std::string> found;
    const int n = pick(rng, 4, 6);
    while (static_cast<int>(found.size()) < n) {
        const std::string page = rng.choice(pages),
                          host = rng.choice(std::vector<std::string>{"shop.com", "Shop.com", "SHOP.com"});
        const std::string url = rng.choice(std::vector<std::string>{"http://", "HTTP://"}) + host +
                                rng.choice(std::vector<std::string>{"", ":80"}) + "/" + page +
                                rng.choice(std::vector<std::string>{"", "#top", "#end"});
        if (std::find(found.begin(), found.end(), url) != found.end()) continue;
        found.push_back(url);
        forms.insert("http://shop.com/" + page);
    }
    return {
        "A crawler rewrites every address: small letters before the path, no :80, nothing after #. How many different "
        "pages are these?\n  " +
            join(found, "\n  "),
        static_cast<double>(forms.size()), "",
        f("After the rewriting only these are left: {}.\nAddresses with the same normal form are one class.",
          join(std::vector<std::string>(forms.begin(), forms.end()), ", ")),
        EXACT};
}

inline Problem which_rule_fails(Random& rng) {
    struct Case {
        std::string relation, right, why;
    };
    const std::vector<Case> cases = {
        {"\"The two warehouses are at most 50 km apart.\"", "transitive",
         "Three warehouses in a line, 40 km from one to the next: the first and the last are 80 km apart."},
        {"\"The two sentences have a similarity score above 0.9.\"", "transitive",
         "Every step may lose a little similarity. After many steps nothing is left of the first sentence."},
        {"\"User a and user b have both confirmed their email address.\"", "reflexive",
         "Somebody who has not confirmed it is not even related to herself. For all the others the relation behaves "
         "well."},
        {"\"Commit a is an ancestor of commit b, or the same commit.\"", "symmetric",
         "If a is an ancestor of b, then b is not an ancestor of a. This is an order, not an equivalence."},
        {"\"The two users have the same birthday and the same city.\"", "none: it is an equivalence",
         "\"Has the same ... as\" always obeys all three rules, because \"=\" does. The pair (birthday, city) is the "
         "normal form."}};
    const Case& c = cases[static_cast<std::size_t>(rng.below(static_cast<i64>(cases.size())))];
    std::vector<std::string> choices = {c.right};
    for (const char* other : {"transitive", "symmetric", "reflexive", "none: it is an equivalence"})
        if (other != c.right) choices.push_back(other);
    return {"Which rule of an equivalence is broken by this relation?\n  " + c.relation, 0, "", c.why, 0.02, choices};
}

inline Problem people_alike(Random& rng) {
    const int years = pick(rng, 4, 10) * 10, regions = pick(rng, 5, 40), k = pick(rng, 3, 60);
    const int n = years * regions * k;
    return {f("A file about {:,} people contains only the year of birth ({} possible values) and the region ({} "
              "possible values). Suppose the people are spread evenly. How many people share the same entry?",
              n, years, regions),
            static_cast<double>(k), "people",
            f("There are {} × {} = {:,} different entries, so there are that many classes.\n{:,} / {:,} = {} people in "
              "each. The file is {}-anonymous.",
              years, regions, years * regions, n, years * regions, k, k)};
}

// ---------------------------------------------------------------- total orders

inline Problem place_in_the_index(Random& rng) {
    std::set<std::pair<int, int>> pairs;
    const int base = pick(rng, 1, 7);
    while (pairs.size() < 5) pairs.insert({base + pick(rng, 0, 2), pick(rng, 1, 20)});
    std::vector<std::pair<int, int>> order(pairs.begin(), pairs.end()), shown = order;
    rng.shuffle(shown);
    const std::size_t at = static_cast<std::size_t>(rng.below(5));
    const auto text = [](const std::vector<std::pair<int, int>>& v) {
        std::vector<std::string> s;
        for (const auto& p : v) s.push_back(f("({}, {})", p.first, p.second));
        return join(s, "  ");
    };
    return {f("An index is sorted by (customer, day). It holds these entries:\n  {}\nAt which place is ({}, {})? Count "
              "from 1.",
              text(shown), order[at].first, order[at].second),
            static_cast<double>(at + 1), "",
            "Sort by the customer. Only for equal customers, look at the day:\n" + text(order) +
                f("\nThe entry has place {}.", at + 1),
            EXACT};
}

inline Problem lost_rows(Random& rng) {
    const int page = pick(rng, 5, 12) * 5, newer = pick(rng, 1, page - 2), fits = page - newer, lost = pick(rng, 1, 40),
              ties = fits + lost;
    return {f("A list shows {} rows per page, newest first. The next page asks for rows that are older than the time "
              "of the last row shown. {} rows are newer than 12:00, and {} rows have exactly the time 12:00. How many "
              "rows are never shown?",
              page, newer, ties),
            static_cast<double>(lost), "rows",
            f("Page 1 shows the {} newer rows and {} − {} = {} of the rows from 12:00. Page 2 begins after 12:00.\n{} "
              "− {} = {} rows are lost. With the pair (time, id) nothing is lost.",
              newer, page, newer, fits, ties, fits, lost),
            EXACT};
}

inline Problem which_query(Random& rng) {
    const std::vector<std::vector<std::string>> names = {
        {"customer", "day"}, {"country", "city"}, {"sensor", "time"}, {"user", "score"}, {"shop", "product"}};
    const std::vector<std::string>& n = rng.choice(names);
    return {
        f("A table has one index, on ({}, {}). For which condition does the index NOT help to jump to the right rows?",
          n[0], n[1]),
        0,
        "",
        f("The index is one list, sorted by {} first. The rows with one {} are spread over the whole list, one piece "
          "per {}.\nThe other three conditions describe one piece.",
          n[0], n[1], n[0]),
        0.02,
        {f("one fixed {}, any {}", n[1], n[0]), f("one fixed {}, any {}", n[0], n[1]),
         f("one fixed {} and one fixed {}", n[0], n[1]), f("one fixed {} and a range of {}", n[0], n[1])}};
}

// ---------------------------------------------------------------- partial orders

inline Clock random_clock(Random& rng, int n, int most) {
    Clock c;
    do {  // not all 0: every version and every message has at least one event behind it
        c.clear();
        for (int i = 0; i < n; ++i) c.push_back(pick(rng, 0, most));
    } while (std::count(c.begin(), c.end(), 0) == n);
    return c;
}

inline Problem before_or_not(Random& rng) {
    const Clock v = random_clock(rng, 3, 5);
    Clock w = v;
    if (rng.random() < 0.5) {
        for (int& x : w) x += pick(rng, 0, 2);  // often comparable, otherwise almost every pair would be concurrent
        if (w == v) ++w[0];
    } else {
        while (w == v) w = random_clock(rng, 3, 5);
    }
    const bool swap = rng.random() < 0.5;
    const Clock &a = swap ? w : v, &b = swap ? v : w;
    const Relation r = compare(a, b);
    const std::vector<std::string> all = {"The first is older. It can be deleted.",
                                          "The second is older. It can be deleted.", "They are concurrent. Keep both."};
    const std::size_t right = r == Relation::before ? 0 : r == Relation::after ? 1 : 2;
    std::vector<std::string> choices = {all[right]};
    for (std::size_t i = 0; i < 3; ++i)
        if (i != right) choices.push_back(all[i]);
    return {f("Two versions of a document have the clocks {} and {}. What do you know?", repr(a), repr(b)),
            0,
            "",
            r == Relation::concurrent ? "Compare entry by entry. Each clock is larger in at least one place, so "
                                        "neither version contains the other."
                                      : "Compare entry by entry. No entry of the older clock is larger, so its past "
                                        "lies inside the past of the other one.",
            0.02,
            choices};
}

inline Problem clock_after_message(Random& rng) {
    Clock own = random_clock(rng, 3, 9), message = random_clock(rng, 3, 9);
    const int me = pick(rng, 0, 2), sender = (me + pick(rng, 1, 2)) % 3;
    own[static_cast<std::size_t>(me)] = pick(rng, 1, 9);
    message[static_cast<std::size_t>(me)] =
        pick(rng, 0, own[static_cast<std::size_t>(me)]);  // nobody knows more events of a server than the server itself
    message[static_cast<std::size_t>(sender)] = pick(rng, 1, 9);  // sending is an event too
    Clock now = larger_entries(own, message);
    ++now[static_cast<std::size_t>(me)];
    const int x = now[0] + now[1] + now[2];
    return {f("The servers A, B and C use vector clocks. Server {} has the clock {}. A message of server {} with the "
              "clock {} arrives there. What is the sum of the three numbers of the new clock?",
              static_cast<char>('A' + me), repr(own), static_cast<char>('A' + sender), repr(message)),
            static_cast<double>(x), "",
            f("Take the larger number in every place: {}.\nThen add 1 for the event itself, in the place of {}: {}. "
              "The sum is {}.",
              repr(larger_entries(own, message)), static_cast<char>('A' + me), repr(now), x),
            EXACT};
}

inline Problem versions_to_keep(Random& rng) {
    std::set<Clock> all;
    while (all.size() < 4) all.insert(random_clock(rng, 2, 5));
    std::vector<Clock> v(all.begin(), all.end());
    rng.shuffle(v);
    std::vector<std::string> shown, keep;
    std::string how;
    for (const Clock& c : v) {
        shown.push_back(repr(c));
        const auto above = std::find_if(v.begin(), v.end(), [&](const Clock& d) { return c != d && at_most(c, d); });
        if (above == v.end())
            keep.push_back(repr(c));
        else
            how += f("\n{} is older than {}: delete it.", repr(c), repr(*above));
    }
    return {f("A server holds four versions of the same value, with the clocks {}. How many of them must it keep?",
              join(shown, ", ")),
            static_cast<double>(keep.size()), "",
            "Keep every version that is not older than another one." + how + f("\nLeft: {}.", join(keep, ", ")), EXACT};
}

// ---------------------------------------------------------------- commutative, associative, idempotent

inline Problem counted_twice(Random& rng) {
    const int messages = pick(rng, 2, 15) * 100, pct = pick(rng, 1, 20), each = pick(rng, 1, 5);
    const int x = messages * each * (100 + pct) / 100;
    return {f("Every message says \"+{}\", and the server adds it. {:,} messages were sent, and {}% of them arrived "
              "twice because of retries. What does the counter show?",
              each, messages, pct),
            static_cast<double>(x), "",
            f("Sent: {:,} × {} = {:,}. Adding is not idempotent, so {}% count again: {:,} × 1.{:02d} = {:,}.\nWith an "
              "id per message (count every id once) the counter would show {:,}.",
              messages, each, messages * each, pct, messages * each, pct, x, messages * each),
            2e-3};
}

inline Problem safe_operation(Random& rng) {
    struct Case {
        std::string right, why;
    };
    const std::vector<Case> cases = {
        {"keep the largest value seen so far", "The maximum is commutative, associative and idempotent."},
        {"insert the message id into a set and show its size",
         "The union with a set is commutative, associative and idempotent."},
        {"keep the smallest value seen so far", "The minimum is commutative, associative and idempotent."},
        {"replace the stored value only if the message has a larger version number",
         "\"The larger version wins\" is a maximum: commutative, associative and idempotent."}};
    const std::vector<std::string> wrong = {
        "add the value to a total (a repeat counts twice)",
        "store the value that arrived last (a late message puts an old value back)",
        "replace the stored value by the average of itself and the new one (the order changes the result)"};
    const Case& c = cases[static_cast<std::size_t>(rng.below(static_cast<i64>(cases.size())))];
    std::vector<std::string> choices = {c.right};
    for (const std::string& w : wrong) choices.push_back(w.substr(0, w.find(" (")));
    return {
        "Messages can arrive late, in any order, and more than once. Which receiver always ends with the same result "
        "as if every message had come once and in order?",
        0,
        "",
        c.why + "\nThe others: " + join(wrong, "; ") + ".",
        0.02,
        choices};
}

inline Problem combine_averages(Random& rng) {
    const int n1 = pick(rng, 2, 9) * 10, n2 = pick(rng, 1, 9) * 100, a1 = pick(rng, 10, 90), a2 = pick(rng, 100, 400);
    const double x = static_cast<double>(n1 * a1 + n2 * a2) / (n1 + n2);
    return {f("Server 1 had {} requests with an average of {} ms. Server 2 had {} requests with an average of {} ms. "
              "What is the average over all requests?",
              n1, a1, n2, a2),
            x, "ms",
            f("Averages can't be merged, but sums and counts can:\n(sum, count) = ({:,}, {}) and ({:,}, {}), together "
              "({:,}, {}).\n{:,} / {} = {:.4g} ms",
              n1 * a1, n1, n2 * a2, n2, n1 * a1 + n2 * a2, n1 + n2, n1 * a1 + n2 * a2, n1 + n2, x),
            5e-3};
}

// ---------------------------------------------------------------- merges

inline Problem merged_counter(Random& rng) {
    const Clock a = random_clock(rng, 3, 30), b = random_clock(rng, 3, 30), m = larger_entries(a, b);
    const int x = m[0] + m[1] + m[2];
    return {f("Three data centres count likes, one number for each. Two copies of the list are {} and {}. What total "
              "does the merged list show?",
              repr(a), repr(b)),
            static_cast<double>(x), "likes",
            f("Every number only grows, so the larger one in every place is the newer one: {}.\nTheir sum is {}. "
              "(Adding the two lists would count shared likes twice.)",
              repr(m), x),
            EXACT};
}

inline Problem lowest_above(Random& rng) {
    const int kind = static_cast<int>(rng.below(3));
    if (kind == 0) {
        std::vector<int> all = {1, 2, 3, 4, 5, 6, 7, 8, 9}, a = rng.sample(all, pick(rng, 2, 4)),
                         b = rng.sample(all, pick(rng, 2, 4));
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        std::set<int> u(a.begin(), a.end());
        u.insert(b.begin(), b.end());
        return {f("Sets of numbers are ordered by \"is contained in\". How many elements does the join (the least "
                  "upper bound) of these two sets have?\n  first set: {}\n  second set: {}",
                  listed(a), listed(b)),
                static_cast<double>(u.size()), "elements",
                f("The smallest set that contains both is the union: {}. It has {} elements.",
                  listed(std::vector<int>(u.begin(), u.end())), u.size()),
                EXACT};
    }
    if (kind == 1) {
        const int a = pick(rng, 1000, 1500), b = pick(rng, 1000, 1500);
        return {f("A chat stores \"read up to message n\". Your phone sends {}, your laptop sends {}, and the message "
                  "of the phone arrives a second time. What must the server store at the end?",
                  a, b),
                static_cast<double>(std::max(a, b)), "",
                f("The join of two numbers is the larger one, in any order and with any repeats: {}.", std::max(a, b)),
                1e-6};
    }
    const Clock a = random_clock(rng, 2, 20), b = random_clock(rng, 2, 20), m = larger_entries(a, b);
    return {f("Lists are compared entry by entry. What is the sum of the two numbers in the join (the least upper "
              "bound) of {} and {}?",
              repr(a), repr(b)),
            static_cast<double>(m[0] + m[1]), "",
            f("The lowest list that is above both takes the larger number in every place: {}. The sum is {}.", repr(m),
              m[0] + m[1]),
            EXACT};
}

// ---------------------------------------------------------------- intervals

inline Problem nights_in_common(Random& rng) {
    const int a1 = pick(rng, 7, 16), a2 = a1 + pick(rng, 2, 8), b1 = a1 + pick(rng, -6, 7), b2 = b1 + pick(rng, 2, 8);
    const int x = std::max(0, std::min(a2, b2) - std::max(a1, b1));
    return {f("One stay is from day {} to day {}, another one from day {} to day {}. (The guest leaves on the last "
              "day, so that night does not count.) How many nights do they have in common?",
              a1, a2, b1, b2),
            static_cast<double>(x), "nights",
            f("Later start: {}. Earlier end: {}.\n{}", std::max(a1, b1), std::min(a2, b2),
              x > 0 ? f("{} − {} = {} night{}", std::min(a2, b2), std::max(a1, b1), x, x == 1 ? "" : "s")
                    : "One stay is over before the other one starts: 0 nights, no clash."),
            EXACT};
}

inline Problem files_to_open(Random& rng) {
    const int lo = pick(rng, 30, 60), hi = lo + pick(rng, 5, 20);
    std::string shown, how;
    int x = 0;
    for (int k = 0; k < 5; ++k) {
        const int from = pick(rng, 1, 85), to = from + pick(rng, 3, 25);
        const bool open = from <= hi && to >= lo;
        shown += f("{}{} to {}", k ? ", " : "", from, to);
        x += open;
        how += f("\n{} to {}: {}", from, to,
                 open      ? "open"
                 : to < lo ? f("{} < {}, skip", to, lo)
                           : f("{} > {}, skip", from, hi));
    }
    return {f("Five files know their smallest and largest value: {}. A query asks for all values from {} to {}, both "
              "included. How many files must it open?",
              shown, lo, hi),
            static_cast<double>(x), "",
            "Open a file if its smallest value is not above the range and its largest value is not below it." + how,
            EXACT};
}

inline Problem who_loses_it(Random& rng) {
    const int a = pick(rng, 1, 8) * 5, b1 = pick(rng, 0, 8) * 5, b2 = b1 + pick(rng, 1, 8) * 5;
    const int stay = std::max(0, std::min(a, b2) - b1), x = a - stay;
    return {f("Every user has a fixed number between 0% and 100%, spread evenly. A feature is on for the users in [0%, "
              "{}%). Then somebody changes the range to [{}%, {}%). What share of all users loses the feature?",
              a, b1, b2),
            static_cast<double>(x), "%",
            stay ? f("[{}%, {}%) is in both ranges, so {}% keep it.\n{}% − {}% = {}% lose it.", b1, std::min(a, b2),
                     stay, a, stay, x)
                 : f("The two ranges do not overlap, so everybody who had it loses it: {}%.", a),
            EXACT};
}

inline std::vector<review::Kind> problems() {
    return {{"sets_orders#sets-and-their-operations", "different-visitors", different_visitors},
            {"sets_orders#sets-and-their-operations", "missing-events", missing_events},
            {"sets_orders#sets-and-their-operations", "safe-offset", safe_offset},
            {"sets_orders#sets-and-their-operations", "shared-words", shared_words},
            {"sets_orders#relations-and-equivalence", "how-many-pages", how_many_pages},
            {"sets_orders#relations-and-equivalence", "which-rule-fails", which_rule_fails},
            {"sets_orders#relations-and-equivalence", "people-alike", people_alike},
            {"sets_orders#total-orders", "place-in-the-index", place_in_the_index},
            {"sets_orders#total-orders", "lost-rows", lost_rows},
            {"sets_orders#total-orders", "which-query", which_query},
            {"sets_orders#partial-orders-and-happens-before", "before-or-not", before_or_not},
            {"sets_orders#partial-orders-and-happens-before", "clock-after-message", clock_after_message},
            {"sets_orders#partial-orders-and-happens-before", "versions-to-keep", versions_to_keep},
            {"sets_orders#commutative-associative-idempotent", "counted-twice", counted_twice},
            {"sets_orders#commutative-associative-idempotent", "safe-operation", safe_operation},
            {"sets_orders#commutative-associative-idempotent", "combine-averages", combine_averages},
            {"sets_orders#merges-that-always-agree", "merged-counter", merged_counter},
            {"sets_orders#merges-that-always-agree", "lowest-above", lowest_above},
            {"sets_orders#overlapping-intervals", "nights-in-common", nights_in_common},
            {"sets_orders#overlapping-intervals", "files-to-open", files_to_open},
            {"sets_orders#overlapping-intervals", "who-loses-it", who_loses_it}};
}

}  // namespace sets_orders
