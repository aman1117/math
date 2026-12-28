/// Draw the pictures used in metrics/README.md (saved to metrics/images/). Every number in them is
/// computed here, with the functions of scores.hpp.
///
///     ./run metrics/make_figures
#include "common/plot.hpp"
#include "common/random.hpp"
#include "metrics/scores.hpp"

using namespace lab;
using namespace lab::plot;
using namespace metrics;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", GREY = "#777777";
const std::string PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_RED = "#f7c1c1", LIGHT = "#e3e3e3";

const Values& SCORE = PAYMENT_SCORES;
const Labels& FRAUD = PAYMENT_IS_FRAUD;

void save(Figure& fig, const std::string& name) { fig.save("metrics/images/" + name + ".svg"); }

Values grid(double lo, double hi, int n) { return linspace(lo, hi, n).vec(); }
template <class F>
Values map(const Values& x, F fn) {
    Values y;
    for (const double v : x) y.push_back(fn(v));
    return y;
}

// ---------------------------------------------------------------- 1. two shares of the same dots

void fig_two_shares() {
    Figure fig(12, 5);
    Axes& ax = fig.axes();
    ax.set_xlim(-0.2, 12.2);
    ax.set_ylim(-0.3, 4.35);
    ax.axis_off();
    const auto dot = [&](double x, double y, bool fraud) {
        ax.circle(x, y, 0.33, fc(fraud ? RED : "white"), ec(fraud ? RED : BLUE), lw(2.2), zorder(3));
    };
    const Groups g = groups_at(SCORE, FRAUD, 0.5);

    ax.rect(0.95, 2.45, 5.25, 1.25, fc(PALE_ORANGE), ec(ORANGE), lw(1.6), rounding(0.18));
    for (std::size_t i = 0; i < SCORE.size(); ++i) {
        const double x = 1.5 + static_cast<double>(i) * 1.05 + (i >= 5 ? 0.45 : 0);
        dot(x, 3.18, FRAUD[i]);
        ax.text(x, 2.67, f("{}", i + 1), ha("center"), va("center"), fontsize(10.5));
    }
    ax.text(3.55, 3.88, "blocked", ha("center"), fontsize(12), color(ORANGE), bold());
    ax.text(9.25, 3.88, "allowed", ha("center"), fontsize(12), color(GREY), bold());
    ax.circle(10.4, 4.13, 0.17, fc(RED), ec(RED));
    ax.text(10.65, 4.13, "fraud", va("center"), fontsize(11));
    ax.circle(11.4, 4.13, 0.17, fc("white"), ec(BLUE), lw(2));
    ax.text(11.65, 4.13, "good", va("center"), fontsize(11));

    ax.rect(0.25, 0.42, 5.25, 0.95, fc(PALE_ORANGE), ec(ORANGE), lw(1.6), rounding(0.18));
    for (int i = 0; i < 5; ++i) dot(0.8 + i * 1.02, 0.9, FRAUD[static_cast<std::size_t>(i)]);
    ax.text(2.9, 1.72, "precision: look only at the blocked ones", ha("center"), fontsize(12), bold());
    ax.text(2.9, 0.0, f("{:.0f} of {:.0f} are fraud: {:.0%}", g.tp, g.flagged(), g.precision()), ha("center"),
            va("center"), fontsize(13));

    ax.rect(7.0, 0.42, 3.15, 0.95, fc(PALE_ORANGE), ec(ORANGE), lw(1.6), rounding(0.18));
    for (int i = 0; i < 4; ++i) dot(i < 3 ? 7.55 + i * 1.02 : 10.95, 0.9, true);
    ax.text(9.25, 1.72, "recall: look only at the frauds", ha("center"), fontsize(12), bold());
    ax.text(10.95, 0.33, "missed", ha("center"), va("center"), fontsize(10.5), color(RED));
    ax.text(9.0, 0.0, f("{:.0f} of {:.0f} are blocked: {:.0%}", g.tp, g.tp + g.fn, g.recall()), ha("center"),
            va("center"), fontsize(13));
    save(fig, "two_shares");
}

// ---------------------------------------------------------------- 2. moving the threshold

void fig_threshold() {
    Figure fig(12, 4.5);
    auto ax = fig.subplots(1, 2);
    const Values t = grid(0, 1, 2001);
    const auto at = [](double limit) { return groups_at(SCORE, FRAUD, limit); };
    Axes& a = *ax[0];
    Values flagged_somebody;
    for (const double x : t)
        if (x <= SCORE[0]) flagged_somebody.push_back(x);
    a.plot(flagged_somebody, map(flagged_somebody, [&](double x) { return at(x).precision(); }), color(BLUE), lw(2.4));
    a.plot(t, map(t, [&](double x) { return at(x).recall(); }), color(GREEN), lw(2.4));
    a.plot(t, map(t, [&](double x) { return at(x).false_alarm_rate(); }), color(RED), lw(2.4));
    a.text(0.42, 0.785, "recall", color(GREEN), bold(), fontsize(12), ha("center"), va("center"));
    a.text(0.5, 0.635, "precision", color(BLUE), bold(), fontsize(12), ha("center"), va("center"));
    a.text(0.5, 0.37, "false alarm rate", color(RED), bold(), fontsize(12), ha("center"), va("center"));
    a.set_xlim(0, 1);
    a.set_ylim(0, 1.05);
    a.yformat([](double v) { return f("{:.0%}", v); });
    a.set_xlabel("threshold: block from this score on");
    a.set_title("Every threshold makes other mistakes");

    Axes& b = *ax[1];
    b.plot(t, map(t, [&](double x) { return at(x).cost(MISS_COSTS, BLOCK_COSTS); }), color("black"), lw(2.4));
    const double limit = break_even(BLOCK_COSTS, MISS_COSTS);
    b.axvline(limit, color(GREEN), ls("--"), lw(1.6));
    b.plot({limit}, {at(limit).cost(MISS_COSTS, BLOCK_COSTS)}, "o", color(GREEN), ms(9), zorder(3));
    b.plot({0.5}, {at(0.5).cost(MISS_COSTS, BLOCK_COSTS)}, "o", color(RED), ms(9), zorder(3));
    b.text(0.22, 36,
           f("{:g} / ({:g} + {:g}) = {:.2f}:\n{:.0f} dollars, the cheapest", BLOCK_COSTS, BLOCK_COSTS, MISS_COSTS,
             limit, at(limit).cost(MISS_COSTS, BLOCK_COSTS)),
           color(GREEN), bold(), fontsize(11), va("center"));
    b.text(0.5, 110, f("0.50: {:.0f} dollars", at(0.5).cost(MISS_COSTS, BLOCK_COSTS)), color(RED), bold(), fontsize(11),
           ha("center"));
    b.set_xlim(0, 1);
    b.set_ylim(0, 320);
    b.set_xlabel("threshold: block from this score on");
    b.set_ylabel("cost of all mistakes (dollars)");
    b.set_title("The middle is not the cheapest");
    save(fig, "threshold");
}

// ---------------------------------------------------------------- 3. ROC: the area counts pairs

void fig_roc() {
    Figure fig(12, 5);
    auto ax = fig.subplots(1, 2, {.width_ratios = {1.25, 1}});
    Axes& a = *ax[0];
    Values yes, no;
    for (std::size_t i = 0; i < SCORE.size(); ++i) (FRAUD[i] ? yes : no).push_back(SCORE[i]);
    int right = 0;
    for (std::size_t r = 0; r < yes.size(); ++r)
        for (std::size_t c = 0; c < no.size(); ++c) {
            const bool ok = yes[r] > no[c];
            right += ok;
            a.rect(static_cast<double>(c), static_cast<double>(r), 1, 1, fc(ok ? PALE_GREEN : "white"), ec("#bbbbbb"),
                   lw(0.8), zorder(1));
        }
    Values x = {0}, y = {0};
    for (const int fraud : FRAUD) {
        x.push_back(x.back() + (fraud ? 0 : 1));
        y.push_back(y.back() + (fraud ? 1 : 0));
    }
    a.plot(x, y, color("black"), lw(3), zorder(4), no_clip());
    a.plot({0, 6}, {0, 4}, color(GREY), ls("--"), lw(1.4), zorder(3));
    a.text(4.5, 1.5, f("{} of 24 pairs are\nin the right order:\nAUC = {:.2f}", right, auc(SCORE, FRAUD)), ha("center"),
           va("center"), fontsize(12), color(GREEN), bold(), zorder(5));
    a.text(0.5, 3.5, "0.20 < 0.80:\nwrong order", ha("center"), va("center"), fontsize(10), color(RED));
    std::vector<std::string> up, across;
    Values up_at, across_at;
    for (std::size_t r = 0; r < yes.size(); ++r) {
        up.push_back(f("{:.2f}", yes[r]));
        up_at.push_back(static_cast<double>(r) + 0.5);
    }
    for (std::size_t c = 0; c < no.size(); ++c) {
        across.push_back(f("{:.2f}", no[c]));
        across_at.push_back(static_cast<double>(c) + 0.5);
    }
    a.set_xticks(across_at, across);
    a.set_yticks(up_at, up);
    a.set_xlim(0, 6);
    a.set_ylim(0, 4.06);
    a.set_xlabel("scores of the 6 good payments (one step right = one false alarm)");
    a.set_ylabel("scores of the 4 frauds (one step up = one hit)");
    a.set_title("Walk down the list: up for a fraud, right for a good payment");

    Axes& b = *ax[1];
    const std::vector<std::pair<double, std::string>> models = {{0, GREY}, {1, ORANGE}, {2, BLUE}, {3, GREEN}};
    for (const auto& [apart, c] : models) {
        Values fa, hit;
        for (double z = 5; z >= -8; z -= 0.02) {
            fa.push_back(1 - normal_cdf(z));
            hit.push_back(1 - normal_cdf(z - apart));
        }
        b.plot(fa, hit, color(c), lw(2.3), ls(apart > 0 ? "-" : "--"));
        const double area = normal_cdf(apart / std::sqrt(2.0));
        const std::vector<Point> where = {{0.57, 0.50}, {0.37, 0.67}, {0.2, 0.79}, {0.115, 0.9}};
        const Point p = where[static_cast<std::size_t>(apart)];
        b.text(p.first, p.second, apart > 0 ? f("{:.2f}", area) : "0.50: guessing", color(c), bold(), fontsize(11.5),
               va("center"));
    }
    b.set_xlim(0, 1);
    b.set_ylim(0, 1.02);
    b.xformat([](double v) { return f("{:.0%}", v); });
    b.yformat([](double v) { return f("{:.0%}", v); });
    b.set_xlabel("false alarm rate");
    b.set_ylabel("recall");
    b.set_title("Four models and their AUC");
    save(fig, "roc");
}

// ---------------------------------------------------------------- 4. calibration

void fig_calibration() {
    Figure fig(12, 5);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    // An overconfident model: it doubles the log-odds that it should report.
    Generator rng(0);
    Values said, repaired;
    Labels came_true;
    for (int i = 0; i < 40000; ++i) {
        const double z = 1.6 * rng.standard_normal();
        came_true.push_back(rng.random() < win_chance(z));
        said.push_back(win_chance(2 * z));
        repaired.push_back(win_chance(z));
    }
    a.plot({0, 1}, {0, 1}, color(GREY), ls("--"), lw(1.4));
    const auto curve = [&](const Values& scores, const std::string& c, const std::string& mark, bool gaps) {
        Values x, y;
        for (const Bin& b : reliability(scores, came_true, 10)) {
            x.push_back(b.score);
            y.push_back(b.share);
            if (gaps) a.plot({b.score, b.score}, {b.score, b.share}, color(PALE_RED), lw(5), zorder(1));
        }
        a.plot(x, y, mark, color(c), lw(2.2), ms(7), zorder(3));
    };
    curve(said, RED, "o-", true);
    curve(repaired, GREEN, "s", false);
    a.text(0.03, 0.93, f("too sure of itself: error {:.2f}", calibration_error(said, came_true, 10)), color(RED),
           bold(), fontsize(11.5));
    a.text(0.03, 0.86, f("after the repair: error {:.2f}", calibration_error(repaired, came_true, 10)), color(GREEN),
           bold(), fontsize(11.5));
    a.text(0.97, 0.12, "dashed line: honest,\n70% means 70%", color(GREY), fontsize(11), ha("right"), va("center"));
    a.set_xlim(0, 1);
    a.set_ylim(0, 1);
    a.set_xlabel("what the model said (average of the group)");
    a.set_ylabel("how often it happened");
    a.set_title("Ten groups of predictions");

    Axes& b = *ax[1];
    const Values stairs = isotonic(SCORE, FRAUD);
    struct Flat {
        double lo, hi, value;
        int n, frauds;
    };
    std::vector<Flat> flats;
    for (std::size_t i = SCORE.size(); i-- > 0;) {
        if (flats.empty() || flats.back().value != stairs[i]) flats.push_back({SCORE[i], SCORE[i], stairs[i], 0, 0});
        flats.back().hi = SCORE[i];
        ++flats.back().n;
        flats.back().frauds += FRAUD[i];
    }
    for (std::size_t k = 0; k < flats.size(); ++k) {
        const Flat& s = flats[k];
        b.rect(s.lo - 0.02, s.value - 0.022, s.hi - s.lo + 0.04, 0.044, fc(PALE_GREEN), ec(GREEN), lw(1.4), zorder(1));
        if (k > 0)
            b.plot({(flats[k - 1].hi + s.lo) / 2, (flats[k - 1].hi + s.lo) / 2}, {flats[k - 1].value, s.value},
                   color(GREEN), ls(":"), lw(1.4));
        b.text((s.lo + s.hi) / 2, s.value + (k + 1 == flats.size() ? -0.055 : 0.045),
               f("{} of {}: {:g}", s.frauds, s.n, s.value), ha("center"), va(k + 1 == flats.size() ? "top" : "bottom"),
               color(GREEN), bold(), fontsize(11));
    }
    for (std::size_t i = 0; i < SCORE.size(); ++i)
        b.plot({SCORE[i]}, {static_cast<double>(FRAUD[i])}, "o", color(FRAUD[i] ? RED : BLUE),
               mfc(FRAUD[i] ? RED : "white"), mew(2), ms(9), zorder(4), no_clip());
    b.set_xlim(0, 1);
    b.set_ylim(-0.08, 1.08);
    b.set_yticks({0, 0.25, 0.5, 1}, {"0", "0.25", "0.5", "1"});
    b.set_xlabel("old score of the payment");
    b.set_ylabel("1 = fraud, 0 = good; green: new score");
    b.set_title("Melt neighbours until every step goes up");
    save(fig, "calibration");
}

// ---------------------------------------------------------------- 5. position weights

void fig_ranking() {
    Figure fig(12, 4);
    auto ax = fig.subplots(1, 3);
    const std::vector<std::pair<std::string, Values>> lists = {
        {"Search A", {1, 0, 1, 0, 1}}, {"Search B", {0, 0, 1, 1, 1}}, {"The best possible", {1, 1, 1, 1, 0}}};
    const double best = dcg(lists[2].second, 5);
    for (std::size_t k = 0; k < 3; ++k) {
        Axes& a = *ax[k];
        const Values& gains = lists[k].second;
        Values place, weight, filled;
        for (std::size_t i = 0; i < 5; ++i) {
            place.push_back(static_cast<double>(i + 1));
            weight.push_back(position_weight(i + 1));
            filled.push_back(gains[i] * weight.back());
        }
        const std::string c = k == 0 ? BLUE : k == 1 ? ORANGE : GREEN;
        a.bar(place, weight, 0.8, fc("white"), ec("#aaaaaa"), lw(1.2));
        a.bar(place, filled, 0.8, color(c));
        for (std::size_t i = 0; i < 5; ++i)
            a.text(place[i], weight[i] + 0.02, f("{:.2f}", weight[i]), ha("center"), fontsize(10.5),
                   color(gains[i] > 0 ? c : "#999999"));
        a.text(3.3, 0.86, f("DCG = {:.2f}\nnDCG = {:.2f}", dcg(gains, 5), dcg(gains, 5) / best), ha("left"),
               va("center"), fontsize(12.5), color(c), bold());
        a.set_ylim(0, 1.12);
        a.set_xticks(place);
        a.set_xlabel("position in the list");
        if (k == 0) a.set_ylabel("weight of the position");
        a.set_title(lists[k].first);
    }
    save(fig, "ranking");
}

// ---------------------------------------------------------------- 6. reciprocal rank fusion

void fig_fusion() {
    Figure fig(12, 4.2);
    auto ax = fig.subplots(1, 2);
    const std::vector<std::vector<std::string>> lists = {{"A", "B", "C", "D"}, {"C", "E", "B", "F"}};
    int k = 0;
    for (const double constant : {60.0, 0.0}) {
        Axes& a = *ax[k++];
        const auto merged = fuse(lists, constant);
        const double top = merged[0].second;
        for (std::size_t i = 0; i < merged.size(); ++i) {
            const double y = -static_cast<double>(i);
            double from = 0;
            for (std::size_t l = 0; l < 2; ++l) {
                const auto at = std::find(lists[l].begin(), lists[l].end(), merged[i].first);
                if (at == lists[l].end()) continue;
                const auto place = at - lists[l].begin() + 1;
                const double w = 1 / (constant + static_cast<double>(place)) / top;
                a.rect(from, y - 0.36, w, 0.72, fc(l == 0 ? BLUE : ORANGE), ec("white"), lw(1.2));
                if (w > 0.17)
                    a.text(from + w / 2, y, f("place {}", place), color("white"), ha("center"), va("center"),
                           fontsize(10.5));
                from += w;
            }
            a.text(-0.025, y, merged[i].first, ha("right"), va("center"), fontsize(13), bold(), no_clip());
        }
        a.set_xlim(-0.08, 1.05);
        a.set_ylim(-5.6, 0.6);
        a.set_xticks({});
        a.set_yticks({});
        a.spines("left bottom", false);
        a.set_title(constant > 0 ? "1 / (60 + place): two good places beat one first place"
                                 : "1 / place: the first place beats two good places");
        if (constant > 0)
            a.legend({patch_handle("keyword list: A, B, C, D", color(BLUE)),
                      patch_handle("vector list: C, E, B, F", color(ORANGE))},
                     loc("lower right"));
    }
    save(fig, "fusion");
}

// ---------------------------------------------------------------- 7. agreement and luck

void fig_kappa() {
    Figure fig(12, 3.7);
    Axes& ax = fig.axes();
    ax.set_xlim(-0.42, 1.27);
    ax.set_ylim(-0.65, 1.6);
    ax.axis_off();
    const std::vector<std::pair<std::string, Agreement>> judges = {
        {"a judge who reads:\n8 of 10 the same", agreement({{5, 1}, {1, 3}})},
        {"a judge who always\nsays \"good\":\n90 of 100 the same", agreement({{90, 0}, {10, 0}})}};
    for (std::size_t j = 0; j < judges.size(); ++j) {
        const Agreement& g = judges[j].second;
        const double y = 1.0 - static_cast<double>(j) * 1.15;
        ax.rect(0, y - 0.24, g.by_luck, 0.48, fc(LIGHT), ec("#888888"), lw(1.2));
        ax.rect(g.by_luck, y - 0.24, 1 - g.by_luck, 0.48, fc("white"), ec("#888888"), lw(1.2));
        if (g.seen > g.by_luck + 1e-9) {
            ax.rect(g.by_luck, y - 0.24, g.seen - g.by_luck, 0.48, fc(GREEN), ec("#888888"), lw(1.2));
            ax.text((g.by_luck + g.seen) / 2, y, f("{:.2f}\nbeyond luck", g.seen - g.by_luck), color("white"), bold(),
                    ha("center"), va("center"), fontsize(11));
        }
        ax.text(g.by_luck / 2, y, f("agreement by luck: {:.2f}", g.by_luck), ha("center"), va("center"),
                fontsize(11.5));
        ax.arrow({g.by_luck, y + 0.33}, {1, y + 0.33}, arrowstyle("<->"), color(BLUE), lw(1.6), shrink(0));
        ax.text((g.by_luck + 1) / 2, y + 0.40, f("what luck leaves open: {:.2f}", 1 - g.by_luck), color(BLUE),
                ha(j == 0 ? "center" : "right"), fontsize(11), offset(j == 0 ? 0 : 26, 0));
        ax.text(
            1.03, y,
            f("κ = {:.2f} / {:.2f}\n   = {:.2f}", std::max(0.0, g.seen - g.by_luck), 1 - g.by_luck, g.kappa() + 0.0),
            va("center"), fontsize(13), bold(), color(g.kappa() > 0.01 ? GREEN : RED));
        ax.text(-0.03, y, judges[j].first, ha("right"), va("center"), fontsize(11.5));
    }
    for (const double v : {0.0, 0.5, 1.0}) ax.text(v, -0.55, f("{:g}", v), ha("center"), fontsize(10), color(GREY));
    save(fig, "kappa");
}

// ---------------------------------------------------------------- 8. learning by heart

const Values SEEN = {12, 12, 8, 12, 22, 22, 18, 22}, FRESH = {12, 8, 12, 8, 22, 18, 18, 22};

void fig_overfitting() {
    Figure fig(12.6, 4.1);
    auto ax = fig.subplots(1, 4);
    const std::vector<std::pair<std::size_t, std::string>> models = {
        {1, "1 number: too simple"}, {2, "2 numbers: just right"}, {4, "4 numbers"}, {8, "8 numbers: by heart"}};
    const Values size = {1, 2, 3, 4, 5, 6, 7, 8};
    for (std::size_t k = 0; k < models.size(); ++k) {
        Axes& a = *ax[k];
        const std::size_t d = models[k].first, width = 8 / d;
        const Values model = group_averages(SEEN, d);
        for (std::size_t g = 0; g < d; ++g) {
            const double from = 0.5 + static_cast<double>(g * width), to = from + static_cast<double>(width);
            a.plot({from, to}, {model[g * width], model[g * width]}, color("black"), lw(3), zorder(2));
            if (g > 0)
                a.plot({from, from}, {model[g * width - 1], model[g * width]}, color("black"), lw(1), ls(":"),
                       zorder(1.5));
        }
        a.plot(map(size, [](double x) { return x - 0.19; }), SEEN, "o", color(BLUE), ms(7.5), zorder(3));
        a.plot(map(size, [](double x) { return x + 0.19; }), FRESH, "s", color(ORANGE), mfc("white"), mew(1.8), ms(6),
               zorder(3));
        a.set_xlim(0.3, 8.7);
        a.set_ylim(4, 28);
        a.set_xticks(size);
        a.set_xlabel("size of the request (KB)");
        if (k == 0) a.set_ylabel("response time (ms)");
        a.set_title(models[k].second, fontsize(12));
        a.text(0.6, 26.3, f("error on seen data: {:.0f}", squared_error(model, SEEN)), color(BLUE), bold(),
               fontsize(11));
        a.text(0.6, 24.4, f("error on new data: {:.0f}", squared_error(model, FRESH)), color(ORANGE), bold(),
               fontsize(11));
    }
    save(fig, "overfitting");
}

// ---------------------------------------------------------------- 9. the sweet spot, and the lucky winner

void fig_honest_test() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    Generator rng(1);
    const std::size_t n = 64;
    const double noise = 2;
    const auto measure = [&] {
        Values y(n);
        for (std::size_t i = 0; i < n; ++i)
            y[i] = 10 + 10 * (static_cast<double>(i) + 0.5) / static_cast<double>(n) +
                   noise * rng.standard_normal();  // grows from 10 to 20 ms
        return y;
    };
    Values d, seen, fresh;
    for (std::size_t numbers = 1; numbers <= n; numbers *= 2) {
        double s = 0, t = 0;
        const int repeats = 3000;
        for (int r = 0; r < repeats; ++r) {
            const Values train = measure(), test = measure(), model = group_averages(train, numbers);
            s += squared_error(model, train) / repeats;
            t += squared_error(model, test) / repeats;
        }
        d.push_back(static_cast<double>(numbers));
        seen.push_back(s);
        fresh.push_back(t);
    }
    a.axhline(noise * noise, color(GREY), ls(":"), lw(1.5));
    a.plot(d, fresh, "o-", color(ORANGE), lw(2.4), ms(7));
    a.plot(d, seen, "o-", color(BLUE), lw(2.4), ms(7));
    a.text(27, 6.25, "new data", color(ORANGE), bold(), fontsize(12), ha("right"));
    a.text(25, 1.35, "data it has seen", color(BLUE), bold(), fontsize(12), ha("right"));
    a.text(1.0, 3.75, "4: noise that nobody\ncan predict", color(GREY), fontsize(10.5), va("top"));
    a.text(1.25, 11.6, "too simple", fontsize(11.5), va("center"));
    a.text(44, 9.6, "learns the\nnoise by heart", fontsize(11.5), ha("center"));
    const std::size_t best = static_cast<std::size_t>(std::min_element(fresh.begin(), fresh.end()) - fresh.begin());
    a.plot({d[best]}, {fresh[best]}, "o", color(GREEN), ms(11), zorder(4));
    a.text(d[best], fresh[best] + 0.75, "best", color(GREEN), bold(), fontsize(11.5), ha("center"));
    a.set_xscale("log", 2);
    a.set_xticks(d, {"1", "2", "4", "8", "16", "32", "64"});
    a.set_xlim(0.9, 75);
    a.set_ylim(0, 13.5);
    a.set_xlabel("numbers that the model may store (it sees 64 points)");
    a.set_ylabel("mean squared error");
    a.set_title("Only one of the two curves tells you when to stop");

    Axes& b = *ax[1];
    const Values tried = {1, 2, 3, 5, 7, 10, 20, 30, 50, 70, 100, 200, 300, 500, 1000};
    const std::vector<std::pair<int, std::string>> sets = {{30, RED}, {100, ORANGE}, {1000, BLUE}};
    for (const auto& [questions, c] : sets) {
        const Values y =
            map(tried, [q = questions](double m) { return 100 * score_of_the_best(static_cast<int>(m), q, 0.5); });
        b.plot(tried, y, color(c), lw(2.4));
        b.text(1080, y.back(), f("{:,} questions", questions), color(c), bold(), fontsize(11), va("center"), no_clip());
    }
    b.axhline(50, color(GREEN), ls("--"), lw(2));
    b.text(1080, 50, "on new questions", color(GREEN), bold(), fontsize(11), va("center"), no_clip());
    b.set_xscale("log");
    b.set_xlim(1, 1000);
    b.set_ylim(47, 82);
    b.set_xticks({1, 10, 100, 1000}, {"1", "10", "100", "1,000"});
    b.yformat([](double v) { return f("{:g}%", v); });
    b.set_xlabel("useless models tried (each one is right half of the time)");
    b.set_ylabel("score of the winner");
    b.set_title("The best of many guessers looks clever");
    save(fig, "honest_test");
}

// ---------------------------------------------------------------- 10. ratings

void fig_ratings() {
    Figure fig(12, 4.8);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const Values x = grid(-600, 600, 241);
    a.plot(x, map(x, elo_chance), color("black"), lw(2.4));
    const double ab = 400 * std::log10(3.0), bc = 400 * std::log10(2.0), ac = ab + bc;
    const auto mark = [&](double points, const std::string& text, const std::string& c, double dx, double dy,
                          const std::string& side) {
        a.plot({points}, {elo_chance(points)}, "o", color(c), ms(9), zorder(4));
        a.text(points + dx, elo_chance(points) + dy, text, color(c), bold(), fontsize(11), va("center"), ha(side));
    };
    mark(bc, f("B beats C: {:.0%}\n({:.0f} points)", elo_chance(bc), bc), BLUE, -22, 0.07, "right");
    mark(ab, f("A beats B: {:.0%}\n({:.0f} points)", elo_chance(ab), ab), ORANGE, 26, -0.075, "left");
    mark(ac, f("A beats C: {:.0%}\n({:.0f} points, predicted)", elo_chance(ac), ac), GREEN, -24, 0.095, "right");
    a.axhline(0.5, color("#cccccc"), lw(1));
    a.set_xlim(-600, 600);
    a.set_ylim(0, 1.06);
    a.set_xticks({-400, -200, 0, 200, 400});
    a.yformat([](double v) { return f("{:.0%}", v); });
    a.set_xlabel("own rating minus the rating of the opponent (points)");
    a.set_ylabel("chance to win");
    a.set_title("Differences add up, and the curve gives the chance");

    Axes& b = *ax[1];
    // The three players of the README: strengths 6, 2 and 1, so A beats B in 3 of 4 games.
    const Values strength = {6, 2, 1};
    Values truth;
    double middle = 0;
    for (const double s : strength) middle += 400 * std::log10(s) / 3;
    for (const double s : strength) truth.push_back(1500 + 400 * std::log10(s) - middle);
    Values rating(3, 1500.0), game = {0};
    std::vector<Values> path = {{1500}, {1500}, {1500}};
    Generator rng(5);
    for (int g = 1; g <= 600; ++g) {
        const std::size_t i = static_cast<std::size_t>(rng.integers(3)),
                          j = (i + 1 + static_cast<std::size_t>(rng.integers(2))) % 3;
        const double won = rng.random() < strength[i] / (strength[i] + strength[j]) ? 1 : 0,
                     step = 16 * (won - elo_chance(rating[i] - rating[j]));
        rating[i] += step;
        rating[j] -= step;
        game.push_back(g);
        for (std::size_t k = 0; k < 3; ++k) path[k].push_back(rating[k]);
    }
    const std::vector<std::string> names = {"A", "B", "C"}, cs = {GREEN, ORANGE, BLUE};
    for (std::size_t k = 0; k < 3; ++k) {
        b.axhline(truth[k], color(cs[k]), ls("--"), lw(1.4));
        b.plot(game, path[k], color(cs[k]), lw(1.8));
        b.text(612, truth[k], f("{}: {:.0f}", names[k], truth[k]), color(cs[k]), bold(), fontsize(11.5), va("center"),
               no_clip());
    }
    b.set_xlim(0, 600);
    b.set_ylim(1250, 1800);
    b.set_xlabel("games played");
    b.set_ylabel("Elo rating");
    b.set_title("All start at 1500; the games pull them apart");
    save(fig, "ratings");
}

}  // namespace

int main() {
    fig_two_shares();
    fig_threshold();
    fig_roc();
    fig_calibration();
    fig_ranking();
    fig_fusion();
    fig_kappa();
    fig_overfitting();
    fig_honest_test();
    fig_ratings();
    print("10 figures saved to metrics/images/");
}
