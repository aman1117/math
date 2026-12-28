/// Draw the pictures used in information/README.md (saved to information/images/). Every number in
/// them is computed here.
///
///     ./run information/make_figures
#include "common/plot.hpp"
#include "common/random.hpp"
#include "information/letter_model.hpp"

using namespace information;
using namespace lab::plot;

namespace {

const std::string BLUE = "#1f5fbf", ORANGE = "#d9730d", GREEN = "#2e7d32", RED = "#c62828", PURPLE = "#7b3fa0",
                  GREY = "#777777";
const std::string PALE = "#dbe8fb", PALE_ORANGE = "#fde5cc", PALE_GREEN = "#cfe8cf", PALE_PURPLE = "#eadcf3",
                  PALE_GREY = "#f0f0f0", PALE_RED = "#f7c1c1";

/// The bag of the README: A, B, C, D with these shares.
const Dist BAG = {0.5, 0.25, 0.125, 0.125};
const std::vector<std::string> NAMES = {"A", "B", "C", "D"}, SHARE = {"1/2", "1/4", "1/8", "1/8"},
                               STRONG = {BLUE, ORANGE, GREEN, PURPLE},
                               LIGHT = {PALE, PALE_ORANGE, PALE_GREEN, PALE_PURPLE};

void save(Figure& fig, const std::string& name) { fig.save("information/images/" + name + ".svg"); }

Text story() { return split_text(read_file(repo_path("information/story.txt"))); }

// ---------------------------------------------------------------- 1. halving, and the surprise curve

void fig_halving() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2, {{1.15, 1}});
    Axes& a = *ax[0];
    a.set_xlim(-3.7, 12.2);
    a.set_ylim(-0.2, 7.6);
    a.axis_off();
    const std::vector<std::pair<int, int>> left = {{1, 8}, {5, 8}, {5, 6}, {6, 6}};
    const std::vector<std::string> question = {"", "larger than 4?\nyes", "larger than 6?\nno", "larger than 5?\nyes"};
    for (int r = 0; r < 4; ++r) {
        const double y = 6 - 2 * r;
        const auto [lo, hi] = left[r];
        for (int i = 1; i <= 8; ++i) {
            const bool open = lo <= i && i <= hi;
            a.rect(i - 1, y, 0.9, 1.1, fc(open ? (r == 3 ? PALE_GREEN : PALE) : PALE_GREY),
                   ec(open ? (r == 3 ? GREEN : BLUE) : "#d5d5d5"), lw(open ? 1.6 : 0.8));
            a.text(i - 0.55, y + 0.55, f("{}", i), ha("center"), va("center"), fontsize(12),
                   color(open ? "black" : "#bbbbbb"));
        }
        a.text(-0.35, y + 0.55, question[r], ha("right"), va("center"), fontsize(10.5));
        a.text(8.3, y + 0.55, r == 3 ? "1 left: 3 bits" : f("{} left", hi - lo + 1), va("center"), fontsize(11),
               color(r == 3 ? GREEN : BLUE), bold());
    }
    a.set_title("Every answer halves what is left");
    Axes& b = *ax[1];
    std::vector<double> ps, bits;
    for (double p = 0.0045; p <= 1.0001; p += 0.0015) {
        ps.push_back(std::min(p, 1.0));
        bits.push_back(surprise(ps.back()));
    }
    b.plot(ps, bits, color(BLUE), lw(2.4));
    const std::vector<std::tuple<double, std::string, double, double>> marks = {
        {1, "p = 1: 0 bits", -4, 17},
        {0.5, "p = 1/2: 1 bit", 9, 7},
        {0.25, "p = 1/4: 2 bits", 9, 6},
        {0.125, "p = 1/8: 3 bits", 10, 4},
        {0.01, f("p = 0.01: {:.1f} bits, or {:.1f} nats", surprise(0.01), surprise(0.01) * LN2), 11, -3}};
    for (const auto& [p, name, dx, dy] : marks) {
        b.plot({p}, {surprise(p)}, "o", color(ORANGE), ms(8), zorder(3));
        b.text(p, surprise(p), name, offset(dx, dy), ha(p == 1 ? "right" : "left"), fontsize(10.5));
    }
    b.set_xlim(-0.02, 1.03);
    b.set_ylim(-0.2, 8);
    b.set_xlabel("probability p of what happened");
    b.set_ylabel("surprise in bits: log₂(1/p)", color(BLUE));
    b.set_title("The rarer, the more surprising");
    Axes& nats = b.twinx();
    nats.set_ylim(-0.2 * LN2, 8 * LN2);
    nats.set_yticks({0, 1, 2, 3, 4, 5});
    nats.set_ylabel("the same in nats: ln(1/p)", color(GREEN));
    save(fig, "halving");
}

// ---------------------------------------------------------------- 2. entropy as an average height

void fig_entropy() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    double x = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        const double s = surprise(BAG[i]);
        a.rect(x, 0, BAG[i], s, fc(LIGHT[i]), ec(STRONG[i]), lw(1.6));
        a.text(x + BAG[i] / 2, s + 0.1, NAMES[i], ha("center"), fontsize(12), color(STRONG[i]), bold());
        a.text(x + BAG[i] / 2, s / 2 - 0.12, f("{}·{:g}\n= {:g}", SHARE[i], s, BAG[i] * s), ha("center"), va("center"),
               fontsize(10));
        x += BAG[i];
    }
    const double h = entropy(BAG);
    a.axhline(h, color(RED), ls("--"), lw(2));
    a.text(0.02, h + 0.08, f("average height: {:.2f} bits = entropy", h), fontsize(11), color(RED), bold());
    a.set_xlim(0, 1);
    a.set_ylim(0, 3.6);
    a.set_xticks({0, 0.5, 0.75, 0.875, 1}, {"0", "1/2", "3/4", "7/8", "1"});
    a.set_xlabel("width = probability");
    a.set_ylabel("height = surprise (bits)");
    a.set_title("Four letters: each area is probability times surprise");
    Axes& b = *ax[1];
    std::vector<double> qs, hs;
    for (int k = 0; k <= 400; ++k) {
        qs.push_back(k / 400.0);
        hs.push_back(entropy(k / 400.0));
    }
    b.plot(qs, hs, color(BLUE), lw(2.4));
    const std::vector<std::tuple<double, std::string, double, double, std::string>> marks = {
        {0.5, "fair coin: 1 bit", 0, 8, "center"},
        {0.75, f("3 of 4: {:.2f} bits", entropy(0.75)), 9, 3, "left"},
        {0.99, f("99 of 100: {:.2f} bits", entropy(0.99)), -9, -3, "right"}};
    for (const auto& [q, name, dx, dy, side] : marks) {
        b.plot({q}, {entropy(q)}, "o", color(ORANGE), ms(8), zorder(3));
        b.text(q, entropy(q), name, offset(dx, dy), ha(side), fontsize(10.5));
    }
    b.set_xlim(0, 1.12);
    b.set_ylim(0, 1.18);
    b.set_xticks({0, 0.25, 0.5, 0.75, 1});
    b.set_xlabel("probability of \"yes\"");
    b.set_ylabel("entropy of one yes/no answer (bits)");
    b.set_title("The more certain the answer, the less it tells you");
    save(fig, "entropy");
}

// ---------------------------------------------------------------- 3. the question tree and the budget of code words

void fig_code_budget() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    const std::vector<std::string> word = code_words(huffman_lengths(BAG));
    Axes& a = *ax[0];
    a.set_xlim(-0.4, 8.3);
    a.set_ylim(-0.3, 7.6);
    a.axis_off();
    const std::vector<Point> ask = {{2.2, 6.4}, {4.0, 4.4}, {5.8, 2.4}};
    const std::vector<Point> leaf = {{0.8, 4.4}, {2.6, 2.4}, {4.4, 0.4}, {7.2, 0.4}};
    const auto edge = [&](Point from, Point to, const std::string& text, bool yes) {
        a.arrow({from.first, from.second - 0.45}, {to.first, to.second + 0.45}, color(GREY), lw(1.4), arrowstyle("-"),
                shrink(0));
        a.text((from.first + to.first) / 2 + (yes ? -0.2 : 0.2), (from.second + to.second) / 2, text,
               ha(yes ? "right" : "left"), va("center"), fontsize(10.5), color(GREY));
    };
    for (std::size_t q = 0; q < 3; ++q) {
        edge(ask[q], leaf[q], "yes: 0", true);
        edge(ask[q], q < 2 ? ask[q + 1] : leaf[3], "no: 1", false);
        a.box(ask[q].first, ask[q].second, 1.25, 0.9, f("{}?", NAMES[q]), fc("white"), ec(GREY), fontsize(12));
    }
    for (std::size_t i = 0; i < 4; ++i)
        a.box(leaf[i].first, leaf[i].second, 1.5, 0.9, NAMES[i] + " = " + word[i], fc(LIGHT[i]), ec(STRONG[i]),
              fontsize(12), bold());
    a.set_title("The answers on the way to a letter are its code word");
    Axes& b = *ax[1];
    b.set_xlim(-1.35, 8.1);
    b.set_ylim(-0.95, 3.9);
    b.axis_off();
    for (int row = 0; row < 3; ++row) {
        const int cells = 2 << row;
        const double w = 8.0 / cells, y = 2.6 - 1.05 * row;
        for (int c = 0; c < cells; ++c) {
            std::string text;
            for (int bit = row; bit >= 0; --bit) text += (c >> bit & 1) ? '1' : '0';
            std::string face = "white", border = "#cccccc", ink = "#aaaaaa";
            bool strong = false;
            for (std::size_t i = 0; i < 4; ++i) {
                if (text == word[i]) {
                    face = LIGHT[i];
                    border = STRONG[i];
                    ink = "black";
                    strong = true;
                } else if (text.starts_with(word[i])) {
                    face = LIGHT[i];
                    border = "white";
                    ink = STRONG[i];
                }
            }
            b.rect(c * w + 0.03, y, w - 0.06, 0.95, fc(face), ec(border), lw(strong ? 2.2 : 0.8),
                   alpha(strong ? 1 : 0.55));
            if (strong)
                b.text(c * w + w / 2, y + 0.475,
                       NAMES[static_cast<std::size_t>(std::find(word.begin(), word.end(), text) - word.begin())] +
                           " = " + text,
                       ha("center"), va("center"), fontsize(row == 2 ? 10 : 12), bold());
            else
                b.text(c * w + w / 2, y + 0.475, text, ha("center"), va("center"), fontsize(10), color(ink));
        }
        b.text(-0.15, y + 0.475, f("{} bit{}", row + 1, row ? "s" : ""), ha("right"), va("center"), fontsize(10.5));
    }
    double at = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        b.arrow({at + 0.05, 0.25}, {at + 8 * BAG[i] - 0.05, 0.25}, color(STRONG[i]), arrowstyle("<->"), lw(1.5),
                shrink(0));
        b.text(at + 4 * BAG[i], -0.02, SHARE[i], ha("center"), va("top"), fontsize(11), color(STRONG[i]), bold());
        at += 8 * BAG[i];
    }
    b.text(4, -0.55, "1/2 + 1/4 + 1/8 + 1/8 = 1: the budget is used up", ha("center"), va("top"), fontsize(11),
           color(RED), bold());
    b.set_title("A word blocks everything that starts with it");
    save(fig, "code_budget");
}

// ---------------------------------------------------------------- 4. real letters, and groups

void fig_short_names() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    const std::string all = read_file(repo_path("information/story.txt"));
    std::map<char, double> seen;
    for (const char c : all) ++seen[c];
    std::vector<double> count;
    std::string letter;
    for (const auto& [c, n] : seen) {
        letter += c;
        count.push_back(n);
    }
    const Dist p = shares(count);
    const std::vector<int> length = huffman_lengths(count);
    Axes& a = *ax[0];
    a.fill_between(std::vector<double>{0, 12.5}, std::vector<double>{0, 12.5}, std::vector<double>{1, 13.5},
                   color(PALE), alpha(0.9), label("at most 1 bit above it"));
    a.plot({0, 12.5}, {0, 12.5}, color(GREY), ls("--"), lw(1.4), label("length = surprise"));
    std::vector<double> x, y;
    for (std::size_t i = 0; i < p.size(); ++i) {
        x.push_back(surprise(p[i]));
        y.push_back(length[i]);
    }
    a.plot(x, y, "o", color(BLUE), ms(6.5), zorder(3));
    for (const auto& [c, name, dx, dy, side] :
         std::vector<std::tuple<char, std::string, double, double, std::string>>{{' ', "space", -4, 8, "center"},
                                                                                 {'e', "e", 8, -10, "center"},
                                                                                 {'t', "t", 0, 8, "center"},
                                                                                 {'d', "d", 8, -10, "center"},
                                                                                 {'w', "w", 0, 8, "center"},
                                                                                 {'?', "?", 0, 8, "center"},
                                                                                 {'k', "k", 0, 8, "center"},
                                                                                 {'G', "G", 0, 8, "center"}})
        if (const auto i = letter.find(c); i != std::string::npos)
            a.text(x[i], y[i], name, offset(dx, dy), ha(side), fontsize(11), color(BLUE), bold());
    a.set_xlim(1.5, 12.3);
    a.set_ylim(1.5, 12.3);
    a.set_xlabel("surprise of the character, log₂(1/p) (bits)");
    a.set_ylabel("length of its code word (bits)");
    a.set_title(f("The story: {:.2f} bits per character, entropy {:.2f}", average_length(p, length), entropy(p)));
    a.legend(loc("lower right"));
    Axes& b = *ax[1];
    const Dist source = {0.9, 0.05, 0.05};
    const double h = entropy(source);
    std::vector<double> ks, bits, above;
    Dist group = {1};
    for (int k = 1; k <= 7; ++k) {  // the probabilities of all 3^k groups of k values
        Dist longer;
        for (const double g : group)
            for (const double s : source) longer.push_back(g * s);
        group = std::move(longer);
        ks.push_back(k);
        bits.push_back(average_length(group, huffman_lengths(group)) / k);
    }
    std::vector<double> fine;
    for (double k = 1; k <= 7.3; k += 0.05) {
        fine.push_back(k);
        above.push_back(h + 1 / k);
    }
    b.plot(fine, above, color(GREY), ls("--"), lw(1.4));
    b.text(2.55, h + 1 / 2.4 + 0.02, "never above: entropy + 1/k", fontsize(10.5), color(GREY));
    b.axhline(h, color(RED), lw(2));
    b.text(7.3, h - 0.035, f("entropy: {:.2f} bits, never below", h), ha("right"), va("top"), fontsize(10.5),
           color(RED), bold());
    b.plot(ks, bits, "o-", color(BLUE), lw(2), ms(7), zorder(3));
    b.text(1, bits[0], f("one word\nper value:\n{:.2f}", bits[0]), ha("right"), va("center"), offset(-9, 0),
           fontsize(10.5), color(BLUE), bold());
    b.text(3, bits[2], f("groups of 3: {:.2f}", bits[2]), offset(2, 9), fontsize(10.5), color(BLUE), bold());
    b.set_xlim(-0.35, 7.4);
    b.set_xticks({1, 2, 3, 4, 5, 6, 7});
    b.set_ylim(0.4, 1.65);
    b.set_xlabel("k: how many values get one common code word");
    b.set_ylabel("bits per value");
    b.set_title("A value that comes 90% of the time: give names to groups");
    save(fig, "short_names");
}

// ---------------------------------------------------------------- 5. reading a loss

void fig_reading_a_loss() {
    Figure fig(12.5, 4.8);
    auto ax = fig.subplots(1, 2, {{1.45, 1}});
    const Text t = story();
    const LetterModel model(t.known, 2, 1, t.alphabet);
    const std::string sentence = "The train was slow";
    const std::size_t from = t.fresh.find(sentence);
    Axes& a = *ax[0];
    std::vector<double> at, cost;
    std::vector<std::string> names, paint;
    double sum = 0;
    for (std::size_t i = 0; i < sentence.size(); ++i) {
        const double nats = -std::log(model.probability(t.fresh, from + i));
        at.push_back(static_cast<double>(i));
        cost.push_back(nats);
        sum += nats;
        names.push_back(sentence[i] == ' ' ? "␣" : std::string(1, sentence[i]));
        paint.push_back(nats > 2 ? ORANGE : BLUE);
    }
    const double loss = sum / static_cast<double>(sentence.size());
    a.bar(at, cost, 0.75, colors(paint));
    a.axhline(loss, color(RED), ls("--"), lw(2));
    a.text(7.5, loss + 0.1, f("the loss is\nthe average:\n{:.2f} nats", loss), ha("center"), fontsize(11), color(RED),
           bold());
    a.set_xticks(at, names, fontsize(12));
    a.set_xlim(-0.7, 17.7);
    a.set_xlabel("the character that really came");
    a.set_ylabel("its surprise −ln p (nats)");
    a.set_title("A small model reads a new sentence");
    Axes& b = *ax[1];
    const std::vector<std::tuple<double, std::string, std::string>> marks = {
        {std::log(44), "knows nothing:\n44 equal choices", GREY},
        {2.979, "knows only how often\neach character occurs", PURPLE},
        {0.925, "mini-GPT, new text", ORANGE},
        {0.236, "mini-GPT, memorised text", GREEN}};
    for (const auto& [nats, meaning, c] : marks) {
        b.plot({0, 0.12}, {nats, nats}, color(c), lw(4));
        b.text(0.15, nats, f("{:.2f}", nats), va("center"), fontsize(11), color(c), bold());
        b.text(0.32, nats, meaning, va("center"), fontsize(10.5), color(c));
    }
    b.set_xlim(0, 1);
    b.set_ylim(0, 4.1);
    b.set_xticks({});
    b.set_ylabel("loss (nats per character)");
    b.set_title("One scale, two ways to read it");
    Axes& c = b.twinx();
    c.set_ylim(0, 4.1);
    std::vector<double> where;
    std::vector<std::string> choices;
    for (const int k : {1, 2, 3, 5, 10, 20, 44}) {
        where.push_back(std::log(k));
        choices.push_back(f("{}", k));
    }
    c.set_yticks(where, choices);
    c.set_ylabel("perplexity: as unsure as among … choices");
    save(fig, "reading_a_loss");
}

// ---------------------------------------------------------------- 6. the price of a wrong belief

void fig_kl() {
    Figure fig(12, 4.6);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double truth = 0.7, h = entropy(truth) * LN2;
    const auto cost = [&](double q) { return cross_entropy({truth, 1 - truth}, {q, 1 - q}) * LN2; };
    std::vector<double> qs, cs;
    for (double q = 0.02; q <= 0.9951; q += 0.0025) {
        qs.push_back(q);
        cs.push_back(cost(q));
    }
    a.fill_between(qs, cs, h, color(PALE_RED), alpha(0.7));
    a.plot(qs, cs, color(BLUE), lw(2.4));
    a.axhline(h, color(GREEN), lw(2));
    a.text(0.03, h - 0.05, f("entropy {:.2f}: nobody can avoid it", h), va("top"), fontsize(10.5), color(GREEN),
           bold());
    a.plot({truth}, {h}, "o", color(GREEN), ms(9), zorder(3));
    a.text(truth, h - 0.05, "honest: q = 0.7", ha("center"), va("top"), fontsize(10.5));
    for (const double q : {0.2, 0.95})
        a.arrow({q, h + 0.01}, {q, cost(q) - 0.01}, color(RED), arrowstyle("<->"), lw(1.8), shrink(0));
    a.text(0.24, 1.23, "KL: the extra cost\nof a wrong belief", va("center"), fontsize(10.5), color(RED), bold());
    a.text(0.17, 1.62, "cross-entropy: what you pay", fontsize(10.5), color(BLUE), bold());
    a.set_xlim(0, 1);
    a.set_ylim(0.3, 1.9);
    a.set_xlabel("q: the chance of \"yes\" that you believe in");
    a.set_ylabel("average surprise (nats)");
    a.set_title("\"Yes\" really comes 70% of the time");
    Axes& b = *ax[1];
    std::vector<double> xs, ln, line;
    for (double x = 0.12; x <= 3.4; x += 0.01) {
        xs.push_back(x);
        ln.push_back(std::log(x));
        line.push_back(x - 1);
    }
    b.fill_between(xs, ln, line, color(PALE_RED), alpha(0.7));
    b.plot(xs, line, color(ORANGE), lw(2.2));
    b.plot(xs, ln, color(BLUE), lw(2.4));
    b.plot({1}, {0}, "o", color(GREEN), ms(9), zorder(3));
    b.text(1.05, -0.12, "they touch only at x = 1", va("top"), fontsize(10.5), color(GREEN), bold());
    b.text(2.35, 1.5, "the line x − 1", ha("right"), fontsize(11), color(ORANGE), bold());
    b.text(2.75, 0.86, "the curve ln x", va("top"), ha("left"), fontsize(11), color(BLUE), bold());
    b.set_xlim(0, 3.5);
    b.set_ylim(-2.1, 2.4);
    b.set_xlabel("x");
    b.set_title("Why KL is never negative: ln x stays below x − 1");
    save(fig, "kl");
}

// ---------------------------------------------------------------- 7. PSI without any change

void fig_psi_noise() {
    Figure fig(9.5, 4.2);
    Axes& ax = fig.axes();
    Generator rng(0);
    const int bins = 10, windows = 20000;
    const Dist same(bins, 1.0 / bins);
    std::vector<double> edges;
    for (double e = 0; e <= 0.4001; e += 0.005) edges.push_back(e);
    const std::vector<std::tuple<int, std::string>> sizes = {{400, GREEN}, {80, ORANGE}};
    for (const auto& [n, c] : sizes) {
        std::vector<double> values;
        double sum = 0;
        for (int w = 0; w < windows; ++w) {
            std::vector<double> count(bins, 0.0);
            for (int i = 0; i < n; ++i) ++count[static_cast<std::size_t>(rng.integers(0, bins))];
            for (double& k : count) k = std::max(k, 0.01);  // a small floor, so that an empty bin is not infinite
            values.push_back(psi(shares(count), same));
            sum += values.back();
        }
        ax.hist(values, edges, density(), color(c), alpha(0.75),
                label(f("{:,} requests in a window: {:.3f} on average", n, sum / windows)));
    }
    for (const auto& [x, name] :
         std::vector<std::pair<double, std::string>>{{0.1, "0.1: \"look\""}, {0.25, "0.25: \"act\""}}) {
        ax.axvline(x, color(RED), ls("--"), lw(1.8));
        ax.text(x + 0.005, 22, name, fontsize(10.5), color(RED), bold());
    }
    ax.set_xlim(0, 0.4);
    ax.set_ylim(0, 44);
    ax.set_yticks({});
    ax.set_xlabel("PSI of a window against the reference (10 bins)");
    ax.set_ylabel("how often");
    ax.set_title("Nothing has changed, and still the PSI is not 0", bold());
    ax.legend(loc("upper right"));
    save(fig, "psi_noise");
}

// ---------------------------------------------------------------- 8. rare words, and repeated words

void fig_rare_words() {
    Figure fig(12, 4.4);
    auto ax = fig.subplots(1, 2);
    Axes& a = *ax[0];
    const double N = 319;
    std::vector<double> df, plain, smooth;
    for (double d = 1; d <= N; d += 0.5) {
        df.push_back(d);
        plain.push_back(std::log(N / d));
        smooth.push_back(std::log((N + 1) / (d + 0.5)));
    }
    a.plot(df, plain, color(GREY), ls("--"), lw(1.6), label("ln(N / df)"));
    a.plot(df, smooth, color(BLUE), lw(2.4), label("BM25: ln((N + 1) / (df + 0.5))"));
    for (const auto& [name, d] :
         std::vector<std::pair<std::string, double>>{{"alibi", 3}, {"im2col", 12}, {"attention", 103}}) {
        const double v = std::log((N + 1) / (d + 0.5));
        a.plot({d}, {v}, "o", color(ORANGE), ms(8), zorder(3));
        a.text(d, v, f("{}: in {:g}, worth {:.2f}", name, d, v), offset(9, 3), fontsize(10.5));
    }
    a.set_xlim(-4, 325);
    a.set_ylim(0, 5.9);
    a.set_xlabel("df: how many of the 319 texts contain the word");
    a.set_ylabel("idf: the surprise (nats)");
    a.set_title("A rare word tells more");
    a.legend(loc("upper right"));
    Axes& b = *ax[1];
    const double k1 = 1.2;
    const auto part = [&](double tf) { return tf * (k1 + 1) / (tf + k1); };
    std::vector<double> tfs, ys;
    for (double t = 0; t <= 20.01; t += 0.05) {
        tfs.push_back(t);
        ys.push_back(part(t));
    }
    b.plot({0, 2.6}, {0, 2.6}, color(GREY), ls("--"), lw(1.6));
    b.text(2.7, 2.52, "if every repetition counted in full", va("center"), fontsize(10.5), color(GREY));
    b.axhline(k1 + 1, color(RED), ls("--"), lw(1.6));
    b.text(20, k1 + 1 + 0.04, "never more than 2.2", ha("right"), fontsize(10.5), color(RED));
    b.plot(tfs, ys, color(BLUE), lw(2.4));
    for (const int t : {1, 2, 5, 20}) {
        b.plot({static_cast<double>(t)}, {part(t)}, "o", color(ORANGE), ms(8), zorder(3));
        b.text(t, part(t), f("{}×: {:.2f}", t, part(t)), offset(t == 20 ? -6 : 8, -13), ha(t == 20 ? "right" : "left"),
               fontsize(10.5));
    }
    b.set_xlim(0, 20.5);
    b.set_ylim(0, 2.75);
    b.set_xticks({0, 1, 2, 5, 10, 15, 20});
    b.set_xlabel("tf: how often the word occurs in this text");
    b.set_ylabel("how much it counts");
    b.set_title("The first occurrence tells most");
    save(fig, "rare_words");
}

// ---------------------------------------------------------------- 9. mutual information

void fig_together() {
    Figure fig(10.5, 4.7);
    auto ax = fig.subplots(1, 2);
    const double real[2][2] = {{3.0 / 8, 1.0 / 8}, {1.0 / 8, 3.0 / 8}};  // [rain, dry][umbrella, none]
    const std::vector<std::string> weather = {"rain", "dry"}, person = {"umbrella", "no umbrella"};
    double mutual = 0;
    for (int panel = 0; panel < 2; ++panel) {
        Axes& a = *ax[panel];
        a.set_xlim(-0.12, 1.06);
        a.set_ylim(-0.1, 1.12);
        a.set_aspect_equal();
        a.axis_off();
        for (int w = 0; w < 2; ++w) {
            double y = 1;
            for (int u = 0; u < 2; ++u) {
                const double p = panel ? real[w][u] : 0.25, h = p / 0.5, bits = std::log2(p / 0.25);
                y -= h;
                if (panel) mutual += p * bits;
                a.rect(w * 0.5, y, 0.5, h, fc(panel ? (bits > 0 ? PALE_GREEN : PALE_RED) : (u ? PALE_GREY : PALE)),
                       ec("#444444"), lw(1.3));
                a.text(w * 0.5 + 0.25, y + h / 2,
                       person[u] + f("\n{}", panel ? f("{:g} of 8 days", p * 8) : "2 of 8 days") +
                           (panel ? f("\nPMI {}{:.2f} bits", bits > 0 ? "+" : "−", std::abs(bits)) : ""),
                       ha("center"), va("center"), fontsize(10.5));
            }
            a.text(w * 0.5 + 0.25, 1.03, weather[w], ha("center"), fontsize(12), bold());
        }
        a.set_title(panel ? f("In reality: they share {:.2f} bits on average", mutual)
                          : "If they had nothing to do with each other");
    }
    save(fig, "together");
}

}  // namespace

int main() {
    fig_halving();
    fig_entropy();
    fig_code_budget();
    fig_short_names();
    fig_reading_a_loss();
    fig_kl();
    fig_psi_noise();
    fig_rare_words();
    fig_together();
    print("9 figures saved to information/images/");
}
