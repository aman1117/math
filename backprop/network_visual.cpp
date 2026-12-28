/// Walk through the tiny network of the README, forwards and backwards, one step at a time. Blue
/// numbers are computed forwards, red ones backwards.
///
///   step 1  forward: three examples become three pairs of scores and one loss
///   step 2  nudge one input and watch the change travel to the loss on four paths
///   step 3  the same answer backwards: add up at every number, then go on
///   step 4  one weight is used by all examples: its gradient, then all of them as a matrix product
///   step 5  another loss: only the first message changes
///   step 6  measure every gradient by nudging, without any formula
///   step 7  one step against the gradient: does the loss go down?
///
///     ./run backprop/network_visual                  (press Enter to go to the next step)
///     ./run backprop/network_visual --weight 1 2     another weight in step 4: row 1, column 2
///     ./run backprop/network_visual --rate 0.1       a larger step in step 7
#include "backprop/backward.hpp"
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace backprop;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

std::string value(double x) { return ansi("36;1", f("{:g}", x)); }
std::string grad(double x) { return ansi("31;1", f("{:g}", x)); }
/// A factor inside a product: negative numbers in brackets.
std::string factor(double x) { return x < 0 ? f("({:g})", x) : f("{:g}", x); }

struct Block {
    std::string name;
    ArrD m;
    bool backward = false;
    i64 row = -1, col = -1;  // a row or column to mark
};

/// Several matrices next to each other, each under its name.
void show(const std::vector<Block>& blocks, int decimals = 0) {
    std::size_t width = decimals ? static_cast<std::size_t>(decimals) + 4 : 4;
    for (const Block& b : blocks)
        for (i64 i = 0; i < b.m.size(); ++i) width = std::max(width, f("{:.{}f}", b.m[i], decimals).size() + 1);
    std::string head = "  ";
    i64 rows = 0;
    for (const Block& b : blocks) {
        const i64 cols = b.m.dim(-1);
        head += "  " + bold(center(b.name, static_cast<std::size_t>(cols) * width + 1));
        rows = std::max(rows, b.m.ndim() == 1 ? 1 : b.m.dim(0));
    }
    print("{}", std::string_view(head));
    for (i64 r = 0; r < rows; ++r) {
        std::string line = "  ";
        for (const Block& b : blocks) {
            const ArrD m = b.m.ndim() == 1 ? b.m.reshape({1, b.m.size()}) : b.m;
            line += "  ";
            for (i64 k = 0; k < m.dim(1); ++k) {
                if (r >= m.dim(0)) {
                    line += repeat(" ", width);
                    continue;
                }
                const std::string text = f("{:{}.{}f}", m(r, k) + 0.0, width, decimals);
                const bool marked = b.row == r || b.col == k;
                line += marked ? ansi(b.backward ? "7;31" : "7;36", text) : ansi(b.backward ? "31" : "36", text);
            }
            line += " ";
        }
        print("{}", std::string_view(line));
    }
}

void forward_step(const Net& net, const Values& v) {
    print("STEP 1: forward. Every row is one example.\n");
    print("     Z = X W + b            H = ReLU(Z)            S = H V + c\n");
    show({{"X", X}, {"W", net.W}, {"b", net.b}, {"Z", v.Z}, {"H", v.H}});
    print();
    show({{"H", v.H}, {"V", net.V}, {"c", net.c}, {"S", v.S}, {"Y (right answer)", Y}});
    print("\n  One number by hand, example 1 and hidden unit 2:  1·2 + 2·(-1) + 1 = {}.", value(v.Z(0, 1)));
    print("  ReLU replaces negative numbers by 0: this unit is off for example 2, unit 1 for example 3.");
    print("\n  S is what the network says, Y is what it should say. The loss is half the sum of all");
    print("  squared differences:  ½ · (9 + 1 + 1 + 0 + 0 + 4) = {}", value(squared_error(v.S, Y)));
}

void nudge_step(const Net& net) {
    print("STEP 2: take example 1 alone and nudge its first input from 1 to 1.01. What does the loss do?");
    print("  Before you go on: x1 feeds both hidden units, and both feed both scores. Guess the sign.\n");
    const ArrD before = X.slice(0, 1), y = Y.slice(0, 1);
    ArrD after = before;
    after(0, 0) = 1.01;
    const Values a = forward(net, before), b = forward(net, after);
    print("            {:>8s} {:>9s} {:>9s} {:>12s}", "before", "after", "change", "per unit");
    const auto line = [](const char* name, double from, double to) {
        print("    {:6s}  {:8.4f} {:9.4f} {:+9.4f} {:+12.2f}", name, from, to, to - from, (to - from) / 0.01);
    };
    line("x1", before(0, 0), after(0, 0));
    line("h1", a.H(0, 0), b.H(0, 0));
    line("h2", a.H(0, 1), b.H(0, 1));
    line("s1", a.S(0, 0), b.S(0, 0));
    line("s2", a.S(0, 1), b.S(0, 1));
    line("loss", squared_error(a.S, y), squared_error(b.S, y));

    print("\n  The change reached the loss on four paths. On each path, multiply the slopes:\n");
    const ArrD dS = squared_error_grad(a.S, y);
    double total = 0;
    for (int j = 0; j < 2; ++j)
        for (int k = 0; k < 2; ++k) {
            const double w = net.W(0, j), u = net.V(j, k), d = dS(0, k), effect = w * u * d;
            total += effect;
            print("    x1 → h{} → s{} → loss     {:>4s} · {:>4s} · {:>4s}  = {:>3}", j + 1, k + 1, factor(w), factor(u),
                  factor(d), rjust(f("{:g}", effect), 3));
        }
    print("    {}\n    together{}{}", repeat("─", 48), repeat(" ", 38), grad(total));
    print("\n  The nudge measured {:.2f}, the paths say {:g}. The small rest disappears for smaller nudges.",
          (squared_error(b.S, y) - squared_error(a.S, y)) / 0.01, total);
    print("  One path works against the others, and that is fine: effects are added, with their signs.");
}

void backward_step(const Net& net) {
    print("STEP 3: the same answer, but starting at the loss. Every number adds up what arrives,");
    print("  and only then passes ONE number on.\n");
    const ArrD x = X.slice(0, 1);
    const Values v = forward(net, x);
    const Grads g = backward(net, x, v, squared_error_grad(v.S, Y.slice(0, 1)));
    print("    ds1 = 3 - 0 = {}          ds2 = 0 - 1 = {}               (score minus target)", grad(g.S(0, 0)),
          grad(g.S(0, 1)));
    print("    dh1 = 1·3 + (-1)·(-1) = {}     both ways from h1 to the loss", grad(g.H(0, 0)));
    print("    dh2 = 1·3 + 2·(-1)    = {}     both ways from h2 to the loss", grad(g.H(0, 1)));
    print("    dx1 = 1·4 + 2·1       = {}     through h1 and through h2", grad(g.X(0, 0)));
    print("    dx2 = 1·4 + (-1)·1    = {}     almost free: dh1 and dh2 were already there", grad(g.X(0, 1)));
    print("\n  Same 6 as before. With 4 paths this saves little. But take 10 weight matrices of 100 × 100:");
    print("  a path picks one of 100 units in each of the 9 layers in between, so there are 100^9 paths");
    print("  from one input to one output. There are only 10 · 100 · 100 = 100,000 connections, and");
    print("  backpropagation walks over every connection once.");
}

void weight_step(const Net& net, const Values& v, const Grads& g, i64 row, i64 col) {
    print("STEP 4: all three examples, and one weight: w{}{} = {}.\n", row + 1, col + 1, value(net.W(row, col)));
    print("  It is used once per example. It multiplies input {} of the example, and the result goes", row + 1);
    print("  into hidden unit {}. So look at column {} of X and at column {} of dZ:\n", col + 1, row + 1, col + 1);
    show({{"X", X, false, -1, row}, {"Z", v.Z}, {"dH", g.H, true}, {"dZ", g.Z, true, -1, col}});
    print("\n  (dZ is dH with a 0 wherever ReLU was off.)\n");
    std::string sum_text;
    for (i64 n = 0; n < 3; ++n) sum_text += (n ? " + " : "") + factor(X(n, row)) + "·" + factor(g.Z(n, col));
    print("    dw{}{} = {} = {}\n", row + 1, col + 1, std::string_view(sum_text), grad(g.W(row, col)));
    print("  A column times a column is what a matrix product does, if X is transposed. All at once:\n");
    show(
        {{"Xᵀ", X.t(), false, row}, {"dZ", g.Z, true, -1, col}, {"dW = Xᵀ dZ", g.W, true}, {"db = Σ rows", g.b, true}});
    print("\n  The bias is added to every example, too (times 1), so its gradient is the column sum of dZ.");
}

void other_loss_step(const Net& net, const Values& v, const Grads& old) {
    print("STEP 5: read the scores as votes for class 1 and class 2, and use softmax + cross-entropy.\n");
    const ArrD P = softmax(v.S);
    const Grads g = backward(net, X, v, cross_entropy_grad(v.S, Y));
    show({{"S", v.S}, {"P = softmax(S)", P}, {"Y", Y}, {"P - Y", P - Y, true}}, 3);
    print("\n  Example 1 is sure and wrong: a strong push. Example 2 is undecided. Example 3 is sure and");
    print("  right: almost nothing to learn. (The squared error sends example 3 a 2: it complains that");
    print("  the score 3 is not exactly 1.)\n");
    print("  The loss is an average over 3 examples, so dS = (P - Y) / 3. Everything after this first");
    print("  message is the same code as before:\n");
    show({{"dW before", old.W, true}, {"dW now", g.W, true}, {"dV before", old.V, true}, {"dV now", g.V, true}}, 3);
}

void measure_step(Net& net, const Grads& g) {
    print("STEP 6: no formulas. Nudge each of the 12 parameters by ±0.01, run the network, and compare.");
    print("  (With the squared error again.)\n");
    print("    {:>9s} {:>10s} {:>10s} {:>12s} {:>12s}", "parameter", "loss at +", "loss at -", "measured", "backprop");
    const auto loss = [&] { return squared_error(forward(net, X).S, Y); };
    const auto rows = [&](const std::string& name, ArrD& p, const ArrD& dp) {
        for (i64 i = 0; i < p.size(); ++i) {
            const double old = p[i];
            p[i] = old + 0.01;
            const double up = loss();
            p[i] = old - 0.01;
            const double down = loss();
            p[i] = old;
            const std::string index = p.ndim() == 2 ? f("{}{}", i / 2 + 1, i % 2 + 1) : f("{}", i + 1);
            print("    {:>9s} {:10.4f} {:10.4f} {:12.4f} {:12.4f}  {}", name + index, up, down, (up - down) / 0.02,
                  dp[i], std::abs((up - down) / 0.02 - dp[i]) < 1e-9 ? green("equal") : red("DIFFERENT"));
        }
    };
    rows("w", net.W, g.W);
    rows("b", net.b, g.b);
    rows("v", net.V, g.V);
    rows("c", net.c, g.c);
    print("\n  That took 24 runs for 12 numbers. Backpropagation needs one run and one walk back, for any");
    print("  number of weights.");
}

void update_step(Net net, const Grads& g, double rate) {
    print("STEP 7: move every parameter a little against its gradient:  w = w - {} · dw\n", factor(rate));
    const double before = squared_error(forward(net, X).S, Y);
    show({{"W", net.W}, {"dW", g.W, true}, {"new W", net.W - g.W * rate}}, 2);
    net.W -= g.W * rate;
    net.b -= g.b * rate;
    net.V -= g.V * rate;
    net.c -= g.c * rate;
    const Values v = forward(net, X);
    const double after = squared_error(v.S, Y);
    print();
    show({{"new S", v.S}, {"Y", Y}}, 2);
    print("\n  loss: {} → {}   {}", value(before), value(round_to(after, 3)),
          after < before    ? green("it went down")
          : after == before ? "nothing has moved"
                            : red(rate < 0 ? "it went UP: a negative rate walks WITH the gradient"
                                           : "it went UP: the step was too large"));
    if (rate == 0.02) print("  Try --rate 0.1. Why does a larger step make it worse? See the module optimization.");
    print("\nNow read \"Gradient of a matrix product\" in backprop/README.md again, and derive dV on paper.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "The tiny network, forwards and backwards, one step at a time.");
    const std::vector<i64> at = args.integers("--weight", {2, 1}, "row and column of the weight to watch in step 4");
    const double rate = args.real("--rate", 0.02, "how far step 7 moves");
    args.done();
    if (!(std::abs(rate) <= 1000)) {
        eprint("--rate must lie between -1000 and 1000. Useful values here are 0.01 to 0.1.");
        return 2;
    }
    if (at.size() != 2 || at[0] < 1 || at[0] > 2 || at[1] < 1 || at[1] > 2) {
        eprint("--weight needs a row and a column, each 1 or 2, for example: --weight 1 2");
        return 2;
    }
    Net net;
    const Values v = forward(net, X);
    const Grads g = backward(net, X, v, squared_error_grad(v.S, Y));

    forward_step(net, v);
    next_step();
    nudge_step(net);
    next_step();
    backward_step(net);
    next_step();
    weight_step(net, v, g, at[0] - 1, at[1] - 1);
    next_step();
    other_loss_step(net, v, g);
    next_step();
    measure_step(net, g);
    next_step();
    update_step(net, g, rate);
}
