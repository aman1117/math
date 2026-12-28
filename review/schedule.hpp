#pragma once
/// @file
/// When does a kind of problem come back? A right answer moves it one box up, a wrong one back to
/// the start; every box waits longer than the one before (Leitner's card boxes).
///
/// Spacing itself is well supported by research, the exact number of days is not: these intervals
/// are a reasonable choice, not a law (see ../METHOD.md).

#include <algorithm>
#include <chrono>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "common/json.hpp"
#include "common/text.hpp"

namespace review {

using namespace lab;

inline const std::vector<int> WAIT_DAYS = {1, 3, 7, 16, 35, 70};

struct Card {
    int box = 0;  ///< index into WAIT_DAYS
    i64 due = 0;  ///< day number on which it comes back
    int right = 0, wrong = 0;
};

/// Day number since 1970-01-01.
inline i64 today_number() {
    return std::chrono::duration_cast<std::chrono::hours>(std::chrono::system_clock::now().time_since_epoch()).count() /
           24;
}

struct Progress {
    std::set<std::string> read;         ///< modules the learner has read
    std::map<std::string, Card> cards;  ///< by "module/kind"

    void answered(const std::string& id, bool right, i64 day) {
        const bool first = !cards.contains(id);
        Card& c = cards[id];
        (right ? c.right : c.wrong)++;
        c.box = right ? std::min<int>(c.box + (first ? 0 : 1), static_cast<int>(WAIT_DAYS.size()) - 1) : 0;
        c.due = day + WAIT_DAYS[static_cast<std::size_t>(c.box)];
    }

    static Progress load(const std::string& path) {
        Progress p;
        if (!file_exists(path)) return p;
        const Json j = Json::parse(read_file(path));
        for (const Json& m : j["read"].items()) p.read.insert(m.str());
        for (const auto& [id, c] : j["cards"].members())
            p.cards[id] = {static_cast<int>(c["box"].integer()), c["due"].integer(),
                           static_cast<int>(c["right"].integer()), static_cast<int>(c["wrong"].integer())};
        return p;
    }
    void save(const std::string& path) const {
        Json j = Json::object(), all = Json::object();
        for (const auto& [id, c] : cards)
            all[id] = Json::object({{"box", c.box}, {"due", c.due}, {"right", c.right}, {"wrong", c.wrong}});
        j["read"] = Json(std::vector<std::string>(read.begin(), read.end()));
        j["cards"] = all;
        write_file(path, j.pretty() + "\n");
    }
};

/// The part of "module/kind" before the slash.
inline std::string module_of(const std::string& id) { return id.substr(0, id.find('/')); }

/// Today's list: what is due (longest overdue first), then a few new kinds, `count` in total.
inline std::vector<std::string> pick(const Progress& p, const std::vector<std::string>& known, i64 day, int count,
                                     int fresh) {
    std::vector<std::string> due, unseen;
    for (const std::string& id : known) {
        if (!p.read.contains(module_of(id))) continue;
        const auto it = p.cards.find(id);
        if (it == p.cards.end())
            unseen.push_back(id);
        else if (it->second.due <= day)
            due.push_back(id);
    }
    std::stable_sort(due.begin(), due.end(),
                     [&](const auto& a, const auto& b) { return p.cards.at(a).due < p.cards.at(b).due; });
    if (static_cast<int>(due.size()) > count) due.resize(static_cast<std::size_t>(count));
    for (const std::string& id : unseen)
        if (static_cast<int>(due.size()) < count && fresh-- > 0) due.push_back(id);
    return due;
}

/// Reorder so that neighbours come from different modules wherever possible: always take the next
/// one from the module with the most left, except the module that was just used.
inline std::vector<std::string> interleave(const std::vector<std::string>& ids) {
    std::vector<std::pair<std::string, std::vector<std::string>>> piles;
    for (const std::string& id : ids) {
        const auto it =
            std::find_if(piles.begin(), piles.end(), [&](const auto& x) { return x.first == module_of(id); });
        if (it == piles.end())
            piles.push_back({module_of(id), {id}});
        else
            it->second.push_back(id);
    }
    std::vector<std::string> out;
    std::string last;
    while (out.size() < ids.size()) {
        auto best = piles.end();
        for (auto it = piles.begin(); it != piles.end(); ++it)
            if (!it->second.empty() && it->first != last &&
                (best == piles.end() || it->second.size() > best->second.size()))
                best = it;
        if (best == piles.end())  // only the last module is left
            best = std::find_if(piles.begin(), piles.end(), [](const auto& x) { return !x.second.empty(); });
        last = best->first;
        out.push_back(best->second.front());
        best->second.erase(best->second.begin());
    }
    return out;
}

}  // namespace review
