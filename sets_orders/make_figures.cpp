/// Draw the pictures used in sets_orders/README.md (saved to sets_orders/images/). Everything in them
/// is computed here: the sets, the clocks, the lost post, the files a query opens.
///
///     ./run sets_orders/make_figures
#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <set>

#include "common/hash.hpp"
#include "common/plot.hpp"
#include "common/random.hpp"
#include "common/text.hpp"
#include "sets_orders/copies.hpp"
#include "sets_orders/history.hpp"

using namespace lab;
using namespace lab::plot;
using namespace sets_orders;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777",
                  BLACK = "#1a1a1a";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1",
                  PALE_GREY = "#ececec";

void save(Figure& fig, const std::string& name) { fig.save("sets_orders/images/" + name + ".svg"); }

/// A small disc with a name in it.
void token(Axes& ax, double x, double y, const std::string& name, const std::string& fill, const std::string& edge,
           double r = 0.34) {
    ax.circle(x, y, r, fc(fill), ec(edge), lw(1.6), zorder(3));
    ax.text(x, y, name, ha("center"), va("center"), fontsize(11), bold(), zorder(4));
}

// ---------------------------------------------------------------- 1. two sets, and a partition

void fig_sets() {
    const std::set<int> orders = {1, 2, 3, 4, 5}, events = {2, 3, 4, 5, 9};
    std::vector<int> only_orders, both, only_events;
    std::set_difference(orders.begin(), orders.end(), events.begin(), events.end(), std::back_inserter(only_orders));
    std::set_intersection(orders.begin(), orders.end(), events.begin(), events.end(), std::back_inserter(both));
    std::set_difference(events.begin(), events.end(), orders.begin(), orders.end(), std::back_inserter(only_events));

    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    a.set_xlim(-0.6, 9.4);
    a.set_ylim(-1.0, 6.4);
    a.set_aspect_equal();
    a.axis_off();
    a.circle(3.0, 2.8, 2.5, fc(PALE), ec(BLUE), lw(2), alpha(0.6));
    a.circle(5.8, 2.8, 2.5, fc(PALE_ORANGE), ec(ORANGE), lw(2), alpha(0.6));
    a.text(1.9, 5.7, "orders in the database", ha("center"), fontsize(11), color(BLUE), bold());
    a.text(6.9, 5.7, "events in the broker", ha("center"), fontsize(11), color(ORANGE), bold());
    for (std::size_t i = 0; i < only_orders.size(); ++i)
        token(a, 1.7, 2.8 - static_cast<double>(i), std::to_string(only_orders[i]), "white", BLUE);
    for (std::size_t i = 0; i < both.size(); ++i)
        token(a, 4.0 + 0.8 * static_cast<double>(i % 2), 3.2 - 0.8 * static_cast<double>(i / 2),
              std::to_string(both[i]), "white", GREEN);
    for (std::size_t i = 0; i < only_events.size(); ++i)
        token(a, 7.1, 2.8 - static_cast<double>(i), std::to_string(only_events[i]), "white", RED);
    a.text(1.5, -0.35, "O \\ E\nno event sent", ha("center"), va("center"), fontsize(10), color(BLUE));
    a.text(4.4, -0.35, "O ∩ E\nfine", ha("center"), va("center"), fontsize(10), color(GREEN));
    a.text(7.3, -0.35, "E \\ O\nno such order", ha("center"), va("center"), fontsize(10), color(RED));
    a.set_title(f("Both have {} elements, and still two are wrong", orders.size()));

    Axes& b = *ax[1];
    std::array<std::vector<std::string>, 4> shard;
    for (int k = 1; k <= 12; ++k) shard[crc32("user" + std::to_string(k)) % 4].push_back("u" + std::to_string(k));
    b.set_xlim(-0.6, 9.4);
    b.set_ylim(-1.0, 6.4);
    b.set_aspect_equal();
    b.axis_off();
    std::string sizes;
    for (std::size_t s = 0; s < 4; ++s) {
        const double x = 2.3 * static_cast<double>(s);
        b.rect(x, 1.3, 2.1, 3.4, fc(s % 2 ? PALE_ORANGE : PALE), ec(s % 2 ? ORANGE : BLUE), lw(1.6), rounding(0.15));
        b.text(x + 1.05, 4.25, f("shard {}", s), ha("center"), va("center"), fontsize(10.5), bold());
        for (std::size_t i = 0; i < shard[s].size(); ++i)
            token(b, x + 0.6 + 0.9 * static_cast<double>(i % 2), 3.3 - 0.95 * static_cast<double>(i / 2), shard[s][i],
                  "white", GREY, 0.38);
        sizes += (s ? " + " : "") + std::to_string(shard[s].size());
    }
    b.text(4.5, 0.6, "every user is in exactly one shard: " + sizes + " = 12", ha("center"), va("center"),
           fontsize(10.5));
    b.set_title("A partition: hash(user) mod 4");
    save(fig, "sets");
}

// ---------------------------------------------------------------- 2. classes and a relation that is none

/// The normal form of the README: small letters for scheme and host, no port 80, no fragment.
std::string normal_form(const std::string& url) {
    const std::string whole = url.substr(0, url.find('#'));
    const std::size_t path = whole.find('/', whole.find("//") + 2);
    return replace_all(lower(whole.substr(0, path)), ":80", "") + whole.substr(path);
}

void fig_classes() {
    const std::vector<std::string> found = {"http://Example.com/a", "HTTP://example.com:80/a",
                                            "http://example.com/a#top", "http://example.com/b", "http://EXAMPLE.com/b"};
    std::vector<std::string> forms;
    for (const std::string& u : found)
        if (std::find(forms.begin(), forms.end(), normal_form(u)) == forms.end()) forms.push_back(normal_form(u));

    Figure fig(12, 4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.75, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-0.1, 10.1);
    a.set_ylim(-0.1, 5.4);
    a.axis_off();
    const std::vector<std::string> pale = {PALE, PALE_ORANGE}, strong = {BLUE, ORANGE};
    std::vector<double> centre(forms.size(), 0), members(forms.size(), 0);
    std::vector<std::size_t> cls;
    for (const std::string& u : found)
        cls.push_back(static_cast<std::size_t>(std::find(forms.begin(), forms.end(), normal_form(u)) - forms.begin()));
    const auto row = [](std::size_t i) { return 4.5 - static_cast<double>(i); };
    for (std::size_t i = 0; i < found.size(); ++i) {
        centre[cls[i]] += row(i);
        members[cls[i]] += 1;
    }
    for (std::size_t i = 0; i < found.size(); ++i) {
        const std::size_t c = cls[i];
        a.box(2.2, row(i), 4.2, 0.72, found[i], fc(pale[c]), ec(strong[c]), lw(1.4), mono(), fontsize(10));
        a.arrow({4.4, row(i)}, {5.75, centre[c] / members[c]}, color(strong[c]), lw(1.5), shrink(2));
    }
    for (std::size_t c = 0; c < forms.size(); ++c)
        a.box(7.9, centre[c] / members[c], 4.2, 0.72, forms[c], fc("white"), ec(strong[c]), lw(2.2), mono(),
              fontsize(10), bold());
    a.text(2.2, 5.15, "addresses found", ha("center"), fontsize(11), color(GREY));
    a.text(7.9, 5.15, "normal form", ha("center"), fontsize(11), color(GREY));
    a.set_title(f("{} spellings, {} pages", found.size(), forms.size()));

    Axes& b = *ax[1];
    b.set_xlim(-1.2, 7.2);
    b.set_ylim(-0.6, 5.4);
    b.axis_off();
    b.plot({0.2, 3}, {0.6, 3.9}, color(GREEN), lw(3), zorder(1));
    b.plot({3, 5.8}, {3.9, 0.6}, color(GREEN), lw(3), zorder(1));
    b.plot({0.2, 5.8}, {0.6, 0.6}, color(RED), lw(2.4), ls("--"), zorder(1));
    b.text(3, 0.6, "×", ha("center"), va("center"), fontsize(24), color(RED), bold(), bbox("white", "none", 0.05),
           zorder(2));
    token(b, 0.2, 0.6, "1", "white", BLACK, 0.55);
    token(b, 3, 3.9, "2", "white", BLACK, 0.55);
    token(b, 5.8, 0.6, "3", "white", BLACK, 0.55);
    b.text(0.9, 2.6, "reaches", ha("right"), fontsize(10.5), color(GREEN));
    b.text(5.1, 2.6, "reaches", ha("left"), fontsize(10.5), color(GREEN));
    b.text(3, -0.35, "does not reach", ha("center"), fontsize(10.5), color(RED));
    b.set_title("\"Reaches\" is not transitive");
    save(fig, "classes");
}

// ---------------------------------------------------------------- 3. pairs in one line

void fig_pairs_in_order() {
    std::vector<std::pair<int, int>> index;  // (customer, day)
    for (int day = 1; day <= 8; ++day)
        for (int customer = 1; customer <= 5; ++customer) index.push_back({customer, day});
    std::sort(index.begin(), index.end());

    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1, 1.35}});
    Axes& a = *ax[0];
    std::vector<double> x, y;
    for (const auto& [customer, day] : index) {
        x.push_back(day);
        y.push_back(customer);
    }
    a.plot(x, y, color("#bbbbbb"), lw(1.3), zorder(1));
    for (const auto& [customer, day] : index) {
        const std::string c = customer == 3 ? BLUE : day == 3 ? ORANGE : "#c9c9c9";
        a.plot({static_cast<double>(day)}, {static_cast<double>(customer)}, "o", color(c),
               ms(customer == 3 || day == 3 ? 11 : 7), zorder(2));
    }
    a.set_xlim(0.4, 8.6);
    a.set_ylim(0.4, 5.6);
    a.invert_y();
    a.set_xticks({1, 2, 3, 4, 5, 6, 7, 8});
    a.set_yticks({1, 2, 3, 4, 5});
    a.set_xlabel("day");
    a.set_ylabel("customer");
    a.set_title("The line of all (customer, day) pairs");

    Axes& b = *ax[1];
    b.set_xlim(-0.6, 40.6);
    b.set_ylim(-0.2, 5.1);
    b.axis_off();
    int pieces = 0;
    for (std::size_t i = 0; i < index.size(); ++i) {
        const double at = static_cast<double>(i);
        const auto [customer, day] = index[i];
        b.rect(at, 3.0, 1, 0.8, fc(customer == 3 ? BLUE : "#f1f1f1"), ec("#b5b5b5"), lw(0.7));
        b.rect(at, 0.7, 1, 0.8, fc(day == 3 ? ORANGE : "#f1f1f1"), ec("#b5b5b5"), lw(0.7));
        pieces += day == 3 && (i == 0 || index[i - 1].second != 3);
    }
    b.text(0, 4.15, "customer = 3", fontsize(11.5), color(BLUE), bold());
    b.text(8.6, 4.15, "one piece: jump to it, read 8 entries, stop", fontsize(10.5));
    b.text(0, 1.85, "day = 3", fontsize(11.5), color(ORANGE), bold());
    b.text(8.6, 1.85, f("{} pieces: the order does not help, read all {} entries", pieces, index.size()),
           fontsize(10.5));
    b.text(0, 0.15, "place 1 in the index", fontsize(9.5), color(GREY));
    b.text(40, 0.15, "place 40", ha("right"), fontsize(9.5), color(GREY));
    b.set_title("The same line, stretched out: this is the index");
    save(fig, "pairs_in_order");
}

// ---------------------------------------------------------------- 4. the lost post

struct Post {
    std::string time;
    int id;
};

/// Pages of three, newest first. The cursor is the last time shown, with or without the id.
std::vector<int> page_of(const std::vector<Post>& posts, bool with_id) {
    std::vector<int> page(posts.size(), 0);
    std::string time = "99:99";
    int id = 1000;
    for (int p = 1; p <= 4; ++p) {
        int shown = 0;
        std::size_t last = posts.size();
        for (std::size_t i = 0; i < posts.size() && shown < 3; ++i) {
            const bool older =
                with_id ? std::pair(posts[i].time, posts[i].id) < std::pair(time, id) : posts[i].time < time;
            if (older) {
                page[i] = p;
                last = i;
                ++shown;
            }
        }
        if (last < posts.size()) {
            time = posts[last].time;
            id = posts[last].id;
        }
    }
    return page;
}

void fig_lost_post() {
    const std::vector<Post> posts = {{"10:05", 7}, {"10:04", 6}, {"10:04", 5},
                                     {"10:04", 4}, {"10:03", 3}, {"10:02", 2}};
    Figure fig(11, 4.3);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        Axes& a = *ax[k];
        const std::vector<int> page = page_of(posts, k == 1);
        a.set_xlim(-0.2, 10.2);
        a.set_ylim(-0.75, 6.2);
        a.axis_off();
        for (std::size_t i = 0; i < posts.size(); ++i) {
            const double y = 5.2 - 0.95 * static_cast<double>(i) - (i >= 3 ? 0.45 : 0);
            const std::string edge = page[i] == 1   ? BLUE
                                     : page[i] == 2 ? GREEN
                                                    : RED,
                              fill = page[i] == 1   ? PALE
                                     : page[i] == 2 ? PALE_GREEN
                                                    : PALE_RED;
            a.box(3, y, 4.6, 0.74, f("{}   post {}", posts[i].time, posts[i].id), fc(fill), ec(edge), lw(1.5),
                  fontsize(11));
            a.text(5.6, y, page[i] ? f("page {}", page[i]) : "never shown", va("center"), fontsize(11), color(edge),
                   bold());
        }
        const double cut = 5.2 - 0.95 * 2.5 - 0.24;
        a.plot({0.2, 9.9}, {cut, cut}, color(GREY), ls("--"), lw(1.4));
        a.text(9.9, cut + 0.12, k == 0 ? "cursor: 10:04" : "cursor: (10:04, 5)", ha("right"), fontsize(10.5),
               color(GREY));
        a.set_title(k == 0 ? "The cursor is a time" : "The cursor is a pair (time, id)");
    }
    save(fig, "lost_post");
}

// ---------------------------------------------------------------- 5. and 6. happened before, and cuts

/// Where the nine events of the README stand in the pictures.
const std::map<std::string, double> TIME = {{"a1", 0.7}, {"b1", 1.0}, {"c1", 1.5}, {"b2", 2.3}, {"a2", 3.1},
                                            {"b3", 3.6}, {"c2", 4.9}, {"c3", 6.0}, {"a3", 7.2}};
double at(const Event& e) { return TIME.at(e.name()); }
double line_of(const Event& e) { return 2.0 - e.server; }
std::string text_of(const Clock& c) {
    return "[" + std::to_string(c[0]) + ", " + std::to_string(c[1]) + ", " + std::to_string(c[2]) + "]";
}

void server_lines(Axes& ax, double end) {
    for (int s = 0; s < 3; ++s) {
        ax.plot({0.2, end}, {2.0 - s, 2.0 - s}, color("#9a9a9a"), lw(1.5), zorder(1));
        ax.text(0.05, 2.0 - s, std::string(1, static_cast<char>('A' + s)), ha("right"), va("center"), fontsize(13),
                bold());
    }
}

void fig_happened_before() {
    const History h = readme_history();
    const int me = h.find("c2");
    const std::vector<bool> past = h.past(me);
    Figure fig(12, 5);
    Axes& ax = fig.axes();
    ax.set_xlim(-0.2, 10.6);
    ax.set_ylim(-0.75, 2.75);
    ax.axis_off();
    // The past of c2 is the beginning of every line: a band from the left edge to its last event.
    for (int s = 0; s < 3; ++s) {
        double last = 0;
        for (int x = 0; x < h.size(); ++x)
            if (past[x] && h.events[x].server == s) last = std::max(last, at(h.events[x]));
        ax.rect(0.2, 2.0 - s - 0.17, last + 0.17 - 0.2, 0.34, fc(PALE), ec("none"), zorder(0.5));
        ax.text(7.95, 2.0 - s,
                f("{} of 3 events of {} in the past of c2", h.events[me].clock[s], static_cast<char>('A' + s)),
                va("center"), fontsize(10.5), color(BLUE));
    }
    server_lines(ax, 7.7);
    for (int x = 0; x < h.size(); ++x) {
        const Event& e = h.events[x];
        const std::string c = x == me ? BLACK : past[x] ? BLUE : h.happened_before(me, x) ? GREEN : ORANGE;
        if (e.sender >= 0)
            ax.arrow({at(h.events[e.sender]), line_of(h.events[e.sender])}, {at(e), line_of(e)}, color("#555555"),
                     lw(1.6), shrink(8), zorder(2));
        ax.plot({at(e)}, {line_of(e)}, "o", color(c), ms(x == me ? 14 : 11), zorder(3));
        const bool below = e.server == 2 || e.name() == "b2";
        ax.text(at(e), line_of(e) + (below ? -0.22 : 0.22), e.name() + "  " + text_of(e.clock), ha("center"),
                va(below ? "top" : "bottom"), fontsize(10.5), color(c), bold());
    }
    ax.text(0.2, -0.62, "time →", va("center"), fontsize(10), color(GREY));
    ax.legend({line_handle("before c2", "o", color(BLUE), ms(9)), line_handle("after c2", "o", color(GREEN), ms(9)),
               line_handle("neither: concurrent with c2", "o", color(ORANGE), ms(9))},
              loc("lower center"), ncol(3), no_frame(), fontsize(10.5));
    ax.set_title("The clock of c2 counts its past: 1 event of A, 3 of B, 2 of C", bold());
    save(fig, "happened_before");
}

void fig_cuts() {
    const History h = readme_history();
    Figure fig(12, 3.9);
    auto ax = fig.subplots(1, 2);
    int k = 0;
    for (const Clock& cut : {Clock{1, 3, 1}, Clock{1, 2, 2}}) {
        Axes& a = *ax[k++];
        a.set_xlim(-0.35, 7.9);
        a.set_ylim(-0.95, 2.55);
        a.axis_off();
        std::vector<double> xs, ys;
        for (int s = 0; s < 3; ++s) {  // the line runs between the last event taken and the first one left out
            double in = 0.3, outside = 7.7;
            for (const Event& e : h.events) {
                if (e.server != s) continue;
                if (e.number <= cut[s])
                    in = std::max(in, at(e));
                else
                    outside = std::min(outside, at(e));
            }
            const double x = in + std::min(0.45, (outside - in) / 2);
            const double bend = s == 0 ? 0.12 : 0.3;  // keeps clear of the message a1 → b2 and of the names
            xs.push_back(x);
            xs.push_back(x);
            ys.push_back(2.0 - s + bend);
            ys.push_back(2.0 - s - bend);
        }
        std::vector<Point> area = {{0.2, 2.45}, {xs[0], 2.45}};
        for (std::size_t i = 0; i < xs.size(); ++i) area.push_back({xs[i], ys[i]});
        area.push_back({xs.back(), -0.45});
        area.push_back({0.2, -0.45});
        a.polygon(area, fc(PALE), ec("none"), zorder(0.4));
        xs.insert(xs.begin(), xs[0]);
        ys.insert(ys.begin(), 2.45);
        xs.push_back(xs.back());
        ys.push_back(-0.45);
        a.plot(xs, ys, color(BLUE), lw(2.2), zorder(2.5));
        server_lines(a, 7.7);
        for (const Event& e : h.events) {
            const bool inside = e.number <= cut[e.server];
            if (e.sender >= 0) {
                const Event& s = h.events[e.sender];
                const bool sent = s.number <= cut[s.server], bad = inside && !sent, on_the_way = sent && !inside;
                a.arrow({at(s), line_of(s)}, {at(e), line_of(e)},
                        color(bad          ? RED
                              : on_the_way ? GREEN
                                           : "#8a8a8a"),
                        lw(bad || on_the_way ? 2.8 : 1.4), shrink(7), zorder(2));
            }
            a.plot({at(e)}, {line_of(e)}, "o", color(inside ? BLUE : "#b5b5b5"), ms(9), zorder(3));
            const bool below = e.server == 2 || e.name() == "b2" || e.name() == "b3";
            a.text(at(e), line_of(e) + (below ? -0.17 : 0.17), e.name(), ha("center"), va(below ? "top" : "bottom"),
                   fontsize(10.5), color(inside ? BLUE : GREY));
        }
        const bool ok = h.consistent(cut);
        a.text(3.9, -0.78,
               ok ? "the message of b3 is still on its way: possible"
                  : "c2 received a message that b3 has not sent yet: impossible",
               ha("center"), va("center"), fontsize(10.5), color(ok ? GREEN : RED), bold());
        a.set_title(f("The cut ({}, {}, {}) is {}", cut[0], cut[1], cut[2], ok ? "consistent" : "not consistent"));
    }
    save(fig, "cuts");
}

// ---------------------------------------------------------------- 7. what breaks which counter

using Operation = std::function<double(double, double)>;

double fold(const std::vector<double>& v, const Operation& op) {
    double x = v[0];
    for (std::size_t i = 1; i < v.size(); ++i) x = op(x, v[i]);
    return x;
}

void fig_faults() {
    struct Row {
        std::string name;
        std::vector<double> v;  // three messages
        Operation op;
    };
    const std::vector<Row> rows = {
        {"add: 5, 3, 2", {5, 3, 2}, [](double x, double y) { return x + y; }},
        {"keep the newest total: 5, 8, 10", {5, 8, 10}, [](double, double y) { return y; }},
        {"average of two: 4, 8, 3", {4, 8, 3}, [](double x, double y) { return (x + y) / 2; }},
        {"keep the larger total: 5, 8, 10", {5, 8, 10}, [](double x, double y) { return std::max(x, y); }}};
    const std::vector<std::string> faults = {"as sent", "last two\nswapped", "last two\ngrouped", "second one\ntwice",
                                             "second one\nagain, late"};
    Figure fig(12, 4.5);
    Axes& ax = fig.axes();
    ax.set_xlim(-4.1, 9.1);
    ax.set_ylim(-0.1, 5.35);
    ax.axis_off();
    for (std::size_t c = 0; c < faults.size(); ++c)
        ax.text(static_cast<double>(c) + 0.5, 4.2, faults[c], ha("center"), va("bottom"), fontsize(10));
    const std::vector<std::string> laws = {"commutative", "associative", "idempotent"};
    for (std::size_t l = 0; l < laws.size(); ++l)
        ax.text(5.95 + 1.15 * static_cast<double>(l), 4.2, laws[l], ha("center"), va("bottom"), fontsize(10), bold());
    for (std::size_t r = 0; r < rows.size(); ++r) {
        const auto& [name, v, op] = rows[r];
        const double y = 3 - static_cast<double>(r);
        ax.text(-0.15, y + 0.45, name, ha("right"), va("center"), fontsize(11));
        const std::vector<double> results = {fold(v, op), fold({v[0], v[2], v[1]}, op), op(v[0], op(v[1], v[2])),
                                             fold({v[0], v[1], v[1], v[2]}, op), fold({v[0], v[1], v[2], v[1]}, op)};
        for (std::size_t c = 0; c < results.size(); ++c) {
            const bool same = results[c] == results[0];
            ax.rect(static_cast<double>(c) + 0.04, y + 0.04, 0.92, 0.82,
                    fc(c == 0 ? PALE_GREY
                       : same ? PALE_GREEN
                              : PALE_RED),
                    ec(c == 0 ? GREY
                       : same ? GREEN
                              : RED),
                    lw(1.2), rounding(0.08));
            ax.text(static_cast<double>(c) + 0.5, y + 0.45, f("{:g}", results[c]), ha("center"), va("center"),
                    fontsize(12.5), bold(),
                    color(c == 0 ? BLACK
                          : same ? GREEN
                                 : RED));
        }
        // Test the three laws on all numbers from 0 to 6.
        bool com = true, ass = true, ide = true;
        for (double p = 0; p <= 6; ++p) {
            ide &= op(p, p) == p;
            for (double q = 0; q <= 6; ++q) {
                com &= op(p, q) == op(q, p);
                for (double s = 0; s <= 6; ++s) ass &= op(op(p, q), s) == op(p, op(q, s));
            }
        }
        const std::vector<bool> has = {com, ass, ide};
        for (std::size_t l = 0; l < has.size(); ++l)
            ax.text(5.95 + 1.15 * static_cast<double>(l), y + 0.45, has[l] ? "yes" : "no", ha("center"), va("center"),
                    fontsize(12), bold(), color(has[l] ? GREEN : RED));
    }
    ax.set_title("Which accidents change the result? Green: the same result. Red: another one.", bold());
    save(fig, "faults");
}

// ---------------------------------------------------------------- 8. the least upper bound

void fig_join() {
    Figure fig(12, 4.7);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1, 1.15}});
    Axes& a = *ax[0];
    const std::pair<double, double> x = {4, 1}, y = {2, 3},
                                    top = {std::max(x.first, y.first), std::max(x.second, y.second)};
    a.rect(x.first, x.second, 6.5 - x.first, 5.5 - x.second, fc(PALE), ec("none"), zorder(0.4));
    a.rect(y.first, y.second, 6.5 - y.first, 5.5 - y.second, fc(PALE_ORANGE), ec("none"), zorder(0.5));
    a.rect(top.first, top.second, 6.5 - top.first, 5.5 - top.second, fc(PALE_GREEN), ec("none"), zorder(0.6));
    for (double i = 0; i <= 6; ++i)
        for (double j = 0; j <= 5; ++j) a.plot({i}, {j}, "o", color("#b9b9b9"), ms(3), zorder(1));
    a.arrow({x.first, x.second}, {top.first, top.second}, color(BLUE), lw(2), shrink(8), zorder(2));
    a.arrow({y.first, y.second}, {top.first, top.second}, color(ORANGE), lw(2), shrink(8), zorder(2));
    a.plot({x.first}, {x.second}, "o", color(BLUE), ms(11), zorder(3));
    a.plot({y.first}, {y.second}, "o", color(ORANGE), ms(11), zorder(3));
    a.plot({top.first}, {top.second}, "o", color(GREEN), ms(13), zorder(3));
    a.text(x.first, x.second - 0.25, "x = [4, 1]", ha("center"), va("top"), fontsize(11), color(BLUE), bold());
    a.text(y.first - 0.15, y.second + 0.12, "y = [2, 3]", ha("right"), va("bottom"), fontsize(11), color(ORANGE),
           bold());
    a.text(top.first + 0.2, top.second + 0.2, f("join = [{:g}, {:g}]", top.first, top.second), va("bottom"),
           fontsize(11), color(GREEN), bold());
    a.text(5.25, 4.75, "above both", ha("center"), va("center"), fontsize(10), color(GREEN));
    a.text(3, 4.75, "above y", ha("center"), va("center"), fontsize(10), color(ORANGE));
    a.text(5.25, 2, "above x", ha("center"), va("center"), fontsize(10), color(BLUE));
    a.set_xlim(-0.4, 6.5);
    a.set_ylim(-0.4, 5.5);
    a.set_xticks({0, 1, 2, 3, 4, 5, 6});
    a.set_yticks({0, 1, 2, 3, 4, 5});
    a.set_xlabel("first number: likes counted by A");
    a.set_ylabel("second number: likes counted by B");
    a.set_title("The join is the lowest point above both");

    Axes& b = *ax[1];
    const Run good = run_copies(Rule::larger, 5), bad = run_copies(Rule::add, 5);
    std::vector<double> t(good.truth.size());
    for (std::size_t i = 0; i < t.size(); ++i) t[i] = static_cast<double>(i);
    const double top_total = std::max({bad.shown[0].back(), bad.shown[1].back(), bad.shown[2].back()});
    for (std::size_t s = 0; s < 3; ++s) {
        b.step(t, bad.shown[s], where("post"), color(RED), lw(1.3), s == 0 ? label("add what arrives") : alpha(1));
        b.text(100, bad.shown[s].back(), std::to_string(bad.shown[s].back()), va("center"), fontsize(10.5), color(RED));
    }
    for (std::size_t s = 0; s < 3; ++s)
        b.step(t, good.shown[s], where("post"), color(BLUE), lw(1.7),
               s == 0 ? label("larger number in every place") : alpha(1));
    b.step(t, good.truth, where("post"), color(GREEN), lw(2), ls("--"), label("true total"));
    b.text(100, good.shown[0].back(), std::to_string(good.shown[0].back()) + ", all three", va("center"),
           fontsize(10.5), color(BLUE), bold());
    b.axvline(60, color(GREY), ls(":"), lw(1.3));
    b.text(61, 8, "the last like", fontsize(10), color(GREY));
    b.set_xlim(0, 118);
    b.set_xticks({0, 20, 40, 60, 80, 100});
    b.set_ylim(0, top_total * 1.12);
    b.set_xlabel("time");
    b.set_ylabel("total that a copy shows");
    b.set_title("Three copies on a bad network");
    b.legend(loc("upper left"));
    save(fig, "join");
}

// ---------------------------------------------------------------- 9. all positions of two intervals

void fig_overlaps() {
    const double a1 = 3, a2 = 7;
    // Each end of the second interval is before a1, at a1, inside, at a2 or after a2.
    std::vector<std::pair<double, double>> apart, together;
    for (const double b1 : {1.0, a1, 4.4, a2, 8.0})
        for (const double b2 : {2.2, a1, 5.6, a2, 9.0}) {
            if (b1 >= b2) continue;
            (b1 < a2 && a1 < b2 ? together : apart).push_back({b1, b2});
        }
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    const auto panel = [&](Axes& ax, const std::vector<std::pair<double, double>>& cases, const std::string& c,
                           const std::string& pale, const std::string& title) {
        const double n = 9, step = (n - 1) / static_cast<double>(cases.size() - 1);
        ax.set_xlim(0.4, 9.6);
        ax.set_ylim(-1.35, n + 0.9);
        ax.axis_off();
        ax.rect(a1, -0.2, a2 - a1, n + 0.1, fc("#f0f0f0"), ec("none"), zorder(0.4));
        ax.rect(a1, n - 0.1, a2 - a1, 0.55, fc("#9a9a9a"), ec("none"), zorder(1));
        ax.text((a1 + a2) / 2, n + 0.17, "the old booking", ha("center"), va("center"), fontsize(10.5), color("white"),
                bold(), zorder(2));
        for (std::size_t i = 0; i < cases.size(); ++i) {
            const auto [b1, b2] = cases[i];
            const double y = n - 1 - step * static_cast<double>(i);
            if (cases.size() == 4)
                ax.text((a1 + a2) / 2, y + 0.27,
                        std::vector<std::string>{"ends earlier", "ends exactly at the start",
                                                 "starts exactly at the end", "starts later"}[i],
                        ha("center"), va("center"), fontsize(10));
            ax.rect(b1, y, b2 - b1, 0.55, fc(pale), ec(c), lw(1.6), zorder(1));
            const double lo = std::max(a1, b1), hi = std::min(a2, b2);
            if (lo < hi) ax.rect(lo, y, hi - lo, 0.55, fc(c), ec("none"), alpha(0.45), zorder(1.5));
        }
        ax.text(a1, -0.4, "start", ha("center"), va("top"), fontsize(10), color(GREY));
        ax.text(a2, -0.4, "end", ha("center"), va("top"), fontsize(10), color(GREY));
        ax.set_title(title);
    };
    panel(*ax[0], apart, GREEN, PALE_GREEN,
          f("{} positions without a clash: one is over when the other starts", apart.size()));
    panel(*ax[1], together, RED, PALE_RED, f("{} positions with a clash", together.size()));
    save(fig, "overlaps");
}

// ---------------------------------------------------------------- 10. skipping files

void fig_skip_files() {
    const int files = 24, per_file = 50;
    const double lo = 400, hi = 470;
    Random rng(2);
    std::vector<double> rows(static_cast<std::size_t>(files) * per_file);
    for (double& x : rows) x = rng.uniform(0, 1000);
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    for (int k = 0; k < 2; ++k) {
        std::vector<double> order = rows;
        if (k == 0) std::sort(order.begin(), order.end());
        Axes& a = *ax[k];
        a.axhspan(lo, hi, color("#ffe9a8"), alpha(0.9), zorder(0.4));
        int opened = 0;
        for (int i = 0; i < files; ++i) {
            const auto [first, last] =
                std::minmax_element(order.begin() + i * per_file, order.begin() + (i + 1) * per_file);
            const bool open = *first <= hi && *last >= lo;
            opened += open;
            a.rect(i + 0.2, *first, 0.6, *last - *first, fc(open ? ORANGE : "#cfd8e3"), ec("none"), zorder(2));
        }
        if (k == 0) a.text(0.4, hi + 14, f("query: {:g} to {:g}", lo, hi), fontsize(10), color("#7a5b00"));
        a.set_xlim(0, files);
        a.set_ylim(0, 1040);
        a.set_xticks({0.5, 5.5, 11.5, 17.5, 23.5}, {"1", "6", "12", "18", "24"});
        a.set_xlabel("file");
        if (k == 0) a.set_ylabel("smallest to largest value in the file");
        a.set_title(
            f("{}: open {} of {} files", k == 0 ? "Rows sorted by the value" : "Rows in random order", opened, files));
    }
    save(fig, "skip_files");
}

}  // namespace

int main() {
    fig_sets();
    fig_classes();
    fig_pairs_in_order();
    fig_lost_post();
    fig_happened_before();
    fig_cuts();
    fig_faults();
    fig_join();
    fig_overlaps();
    fig_skip_files();
    print("10 figures saved to sets_orders/images/");
}
