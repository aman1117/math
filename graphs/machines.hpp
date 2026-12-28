#pragma once
/// @file
/// State machines: a table of allowed steps, a machine that finds many words in one pass, and a small
/// regular-expression engine that can search in a slow and in a fast way.

#include <algorithm>
#include <array>
#include <bitset>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/fmt.hpp"

namespace graphs {

/// A state machine as a table: (state, event) -> next state. Pairs that are not in the table are refused.
struct StepTable {
    std::map<std::pair<std::string, std::string>, std::string> next;

    bool allows(const std::string& state, const std::string& event) const { return next.count({state, event}) != 0; }
    /// The state after the event; an event that is not allowed changes nothing.
    std::string after(const std::string& state, const std::string& event) const {
        const auto it = next.find({state, event});
        return it == next.end() ? state : it->second;
    }
    std::string after(std::string state, const std::vector<std::string>& events) const {
        for (const std::string& e : events) state = after(state, e);
        return state;
    }
};

/// The circuit breaker of the README. It opens after two failures in a row. When the waiting time is over,
/// it lets one call through as a test.
inline StepTable breaker() {
    return {{{{"closed", "ok"}, "closed"},
             {{"closed", "fail"}, "one failure"},
             {{"one failure", "ok"}, "closed"},
             {{"one failure", "fail"}, "open"},
             {{"open", "time over"}, "half-open"},
             {{"half-open", "ok"}, "closed"},
             {{"half-open", "fail"}, "open"}}};
}

/// Finds many words at the same time and reads every letter of the text once (Aho and Corasick, 1975).
/// A state is what the machine remembers: the longest end of the text so far that is the beginning of a word.
class WordMachine {
  public:
    explicit WordMachine(const std::vector<std::string>& words) {
        add("", 0);
        for (const std::string& w : words) {
            int v = 0;
            for (const char c : w) {
                int& to = tree_[v][byte(c)];
                if (to < 0) {
                    const int fresh = static_cast<int>(text_.size());
                    to = fresh;
                    const std::string text = text_[v] + c;
                    add(text, 0);  // may move the vectors, so `to` is not used after this line
                    v = fresh;
                } else {
                    v = to;
                }
            }
            found_[v].push_back(w);
        }
        // Breadth first, so that the state to fall back to (it is shorter) is always finished before.
        std::vector<int> order = {0};
        next_ = tree_;
        for (std::size_t i = 0; i < order.size(); ++i) {
            const int v = order[i];
            for (int c = 0; c < 256; ++c) {
                const int child = tree_[v][c];
                const int instead = v == 0 ? 0 : next_[back_[v]][c];  // what the shorter state would do
                if (child < 0) {
                    next_[v][c] = instead;
                    continue;
                }
                back_[child] = instead;
                found_[child].insert(found_[child].end(), found_[instead].begin(), found_[instead].end());
                order.push_back(child);
            }
        }
    }

    int states() const { return static_cast<int>(text_.size()); }
    int next(int state, char c) const { return next_[state][byte(c)]; }
    /// The longest shorter end that is also the beginning of a word.
    int back(int state) const { return back_[state]; }
    bool is_tree_step(int state, char c) const { return tree_[state][byte(c)] >= 0; }
    const std::string& text(int state) const { return text_[state]; }
    /// The words that end in this state.
    const std::vector<std::string>& found(int state) const { return found_[state]; }

  private:
    static int byte(char c) { return static_cast<unsigned char>(c); }
    void add(const std::string& text, int back) {
        std::array<int, 256> none{};
        none.fill(-1);
        tree_.push_back(none);
        text_.push_back(text);
        back_.push_back(back);
        found_.emplace_back();
    }
    std::vector<std::array<int, 256>> tree_, next_;
    std::vector<std::string> text_;
    std::vector<int> back_;
    std::vector<std::vector<std::string>> found_;
};

/// A small regular-expression engine. It knows letters, . (any character), [a-z] (one of these), | (or),
/// ( ) and the repeats * (any number of times), + (at least once) and ? (at most once). It asks whether the
/// WHOLE text fits. Signs with a meaning in larger engines (\d, a{3}, ^, $) are refused, not misread.
///
/// The pattern becomes a graph of places. A search walks over pairs (place in the pattern, place in the
/// text), and there are only size() × (length + 1) of them.
class TextPattern {
  public:
    struct Answer {
        bool fits = false, gave_up = false;
        lab::i64 steps = 0;
    };

    explicit TextPattern(const std::string& pattern) : p_(pattern) {
        either();
        if (at_ != p_.size()) throw std::invalid_argument("can't read the pattern at place " + std::to_string(at_ + 1));
        places_.push_back({Place::End, {}, -1, -1});
    }
    int size() const { return static_cast<int>(places_.size()); }

    /// Tries one way after the other and goes back when a way fails. It marks every pair that it enters.
    /// With `remember` the marks stay for ever, so no pair is tried twice. Without it, a mark is wiped out
    /// when the search goes back: then the marks only stop a repeat like (a*)* from running in circles.
    Answer one_way_after_the_other(const std::string& text, bool remember, lab::i64 limit = 1'000'000'000) const {
        struct Task {
            int place;
            std::size_t i;
            bool go_back;
        };
        const std::size_t width = text.size() + 1;
        std::vector<int> marks(places_.size() * width, 0);
        std::vector<Task> tasks = {{0, 0, false}};
        Answer a;
        while (!tasks.empty()) {
            const Task t = tasks.back();
            tasks.pop_back();
            int& mark = marks[static_cast<std::size_t>(t.place) * width + t.i];
            if (t.go_back) {
                --mark;
                continue;
            }
            if (mark && remember) continue;
            if (++a.steps > limit) return a.gave_up = true, a;
            ++mark;
            if (!remember) tasks.push_back({t.place, t.i, true});
            const Place& p = places_[t.place];
            if (p.kind == Place::End) {
                if (t.i == text.size()) return a.fits = true, a;
            } else if (p.kind == Place::One) {
                if (t.i < text.size() && p.allowed[byte(text[t.i])]) tasks.push_back({t.place + 1, t.i + 1, false});
            } else {
                const bool circle = mark > 1;    // here for the second time, and no character was read since then
                for (const int to : {p.b, p.a})  // a ends on top of the stack: this way is tried first
                    if (to >= 0 && !(circle && to <= t.place)) tasks.push_back({to, t.i, false});
            }
        }
        return a;
    }

    /// All places where a search can be before the first character, and after one more character. The result
    /// depends only on the set and on the character, so these sets are the states of a finite state machine.
    std::vector<int> start() const { return with_free_steps({0}); }
    std::vector<int> next(const std::vector<int>& now, char c) const {
        std::vector<int> then;
        for (const int v : now)
            if (places_[v].kind == Place::One && places_[v].allowed[byte(c)]) then.push_back(v + 1);
        return with_free_steps(then);
    }
    /// Does the text fit if it ends here?
    bool accepts(const std::vector<int>& now) const { return !now.empty() && now.back() == size() - 1; }

    /// Follows all ways at the same time: after every character it knows the set of all possible places.
    Answer all_ways_at_once(const std::string& text) const {
        std::vector<int> now = start();
        Answer a;
        a.steps = static_cast<lab::i64>(now.size());
        for (const char c : text) {
            now = next(now, c);
            a.steps += static_cast<lab::i64>(now.size());
        }
        a.fits = accepts(now);
        return a;
    }

  private:
    struct Place {
        enum Kind { One, Step, End } kind;  ///< One: reads one character and goes on. Step: goes to a or to b.
        std::bitset<256> allowed;
        int a, b;
    };
    static std::size_t byte(char c) { return static_cast<unsigned char>(c); }
    /// These places and all others that can be reached from them without reading a character, sorted.
    std::vector<int> with_free_steps(std::vector<int> open) const {
        std::vector<int> set;
        std::vector<char> in(places_.size(), 0);
        while (!open.empty()) {
            const int v = open.back();
            open.pop_back();
            if (in[v]) continue;
            in[v] = 1;
            set.push_back(v);
            const Place& p = places_[v];
            if (p.kind != Place::Step) continue;
            if (p.b >= 0) open.push_back(p.b);
            open.push_back(p.a);
        }
        std::sort(set.begin(), set.end());
        return set;
    }
    bool sees(char c) const { return at_ < p_.size() && p_[at_] == c; }
    void refuse(char c, const std::string& unknown) const {
        if (unknown.find(c) != std::string::npos)
            throw std::invalid_argument(std::string("this small engine does not know ") + c +
                                        ", only letters . [a-z] | ( ) * + ?");
    }
    /// Puts a place in front of the part that begins at `where`. The arrows inside this part move with it.
    /// Arrows from earlier places that end at `where` now lead to the new place, and that is right.
    void insert(std::size_t where, const Place& place) {
        for (std::size_t k = where; k < places_.size(); ++k)
            for (int* to : {&places_[k].a, &places_[k].b}) *to += *to >= static_cast<int>(where);
        places_.insert(places_.begin() + static_cast<std::ptrdiff_t>(where), place);
    }

    void either() {
        const std::size_t begin = places_.size();
        sequence();
        if (!sees('|')) return;
        ++at_;
        // step(first, second)  first ...  step(end)  second ...
        insert(begin, {Place::Step, {}, static_cast<int>(begin) + 1, 0});
        const std::size_t jump = places_.size();
        places_.push_back({Place::Step, {}, 0, -1});
        places_[begin].b = static_cast<int>(places_.size());
        either();
        places_[jump].a = static_cast<int>(places_.size());
    }
    void sequence() {
        while (at_ < p_.size() && !sees('|') && !sees(')')) {
            const std::size_t begin = places_.size();
            single();
            while (sees('*') || sees('+') || sees('?')) {
                const char sign = p_[at_++];
                const int first = static_cast<int>(begin);
                if (sign == '+') {
                    places_.push_back({Place::Step, {}, first, size() + 1});
                    continue;
                }
                insert(begin, {Place::Step, {}, first + 1, 0});
                if (sign == '*') places_.push_back({Place::Step, {}, first, -1});
                places_[begin].b = static_cast<int>(places_.size());
            }
        }
    }
    void single() {
        const char c = p_[at_++];
        std::bitset<256> allowed;
        if (c == '(') {
            either();
            if (!sees(')')) throw std::invalid_argument("a bracket is not closed");
            ++at_;
            return;
        }
        if (c == '*' || c == '+' || c == '?') throw std::invalid_argument("nothing to repeat");
        refuse(c, "\\{}^$");
        if (c == '.')
            allowed.set();
        else if (c == '[') {
            const bool others = sees('^');
            at_ += others;
            while (at_ < p_.size() && !sees(']')) {
                refuse(p_[at_], "\\");
                const std::size_t from = byte(p_[at_]);
                const bool range = at_ + 2 < p_.size() && p_[at_ + 1] == '-' && p_[at_ + 2] != ']';
                const std::size_t to = range ? byte(p_[at_ + 2]) : from;
                for (std::size_t k = from; k <= to; ++k) allowed.set(k);
                at_ += range ? 3 : 1;
            }
            if (!sees(']')) throw std::invalid_argument("a [ is not closed");
            ++at_;
            if (others) allowed.flip();
        } else {
            allowed.set(byte(c));
        }
        places_.push_back({Place::One, allowed, -1, -1});
    }

    std::string p_;
    std::size_t at_ = 0;
    std::vector<Place> places_;
};

}  // namespace graphs
