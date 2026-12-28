/// Change one number a little and watch the output. One step for each lesson of derivatives/README.md:
///
///   step 1  walk towards 0/0: how many tries does a client need if every try fails?
///   step 2  nudge one weight, find its slope, and follow the slope downhill
///   step 3  a rectangle whose sides both grow: two strips and a corner that disappears
///   step 4  one nudge through a chain of steps, forwards and backwards
///   step 5  how much of a nudge gets through a sigmoid and through a tanh
///   step 6  a shortcut for small numbers, and where it breaks
///   step 7  what it costs to miss the best value a little
///
///     ./run derivatives/derivative_visual                       (press Enter to go to the next step)
///     ./run derivatives/derivative_visual --step 2 --weight 6   one step, from another place
///     ./run derivatives/derivative_visual --step 2 --rate 0.26  a step that is too large
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "derivatives/slopes.hpp"

using namespace lab;
using namespace derivatives;

namespace {

void heading(int step, const std::string& text) {
    print("{}\n{}\n", repeat("=", 86), bold(f("STEP {}: {}", step, text)));
}
/// A number with a real minus sign, at least `width` characters wide. (x + 0.0 turns −0 into 0.)
std::string num(double x, const std::string& spec, std::size_t width) {
    return rjust(replace_all(f(spec, x + 0.0), "-", "−"), width);
}

void towards_a_hole(int tries) {
    heading(1, f("a client tries at most {} times. Each try fails with probability p.", tries));
    print("  The average number of tries is (1 − p^{}) / (1 − p). If the service is down, p = 1 and this", tries);
    print("  is 0/0. What should the dashboard show? Walk towards p = 1, but don't step on it:\n");
    print("  {:>10s} {:>14s} {:>12s} {:>14s}", "p", f("1 − p^{}", tries), "1 − p", "the quotient");
    for (const double gap : {0.5, 0.1, 0.01, 0.001, 0.0001}) {
        const double p = 1 - gap, top = 1 - std::pow(p, tries);
        print("  {:>10g} {:>14.6g} {:>12g} {:>14.5f}  {}", p, top, gap, top / gap, blue(bar(top / gap, tries, 24)));
    }
    print("  {:>10d} {:>14d} {:>12d} {:>14s}", 1, 0, 0, red("       0/0"));
    print("\n  Both numbers go to 0, but together. Their quotient goes to {}: the {}.", green(f("{}", tries)),
          bold("limit"));
    print("  And that is what really happens: if every try fails, the client makes all {}.", tries);
}

void nudge_a_weight(double w, const TinyNet& net, double rate) {
    heading(2, "should this weight go up or down, and does it matter?");
    print("  The network predicts weight × {:g}. The right answer is {:g}. The loss is the squared error.", net.x,
          net.y);
    print("  Now the weight is {:g}: it predicts {:g}, and the loss is {:g}. Change the weight a little:\n", w,
          net.predict(w), net.loss(w));
    print("  {:>12s} {:>14s} {:>18s} {:>26s}", "new weight", "loss", "change of loss", "change / your nudge");
    for (const double h : {0.1, 0.01, 0.001, -0.001, -0.01, -0.1})
        print("  {:>12g} {:>14.6f} {} {}", w + h, net.loss(w + h), num(net.loss(w + h) - net.loss(w), "{:+.6f}", 18),
              num((net.loss(w + h) - net.loss(w)) / h, "{:.3f}", 26));
    const double s = net.slope(w);
    print("\n  Before you go on: which number does the last column settle at?");
    pause("\n  [Enter] show it ");
    print("\n  {}. This is the {} at weight {:g}.", green(num(s, "{:g}", 1)), bold("derivative"), w);
    if (s != 0) {
        print("  The sign says: a larger weight makes the loss {}. So go {}.", s < 0 ? "smaller" : "larger",
              s < 0 ? "up" : "down");
        print("  The size says: the loss moves {:g} times as far as the weight.", std::abs(s));
    } else {
        print("  A slope of 0: a small change has no effect. {}",
              net.x == 0 ? "The input is 0, so this weight never matters." : "You are at the bottom already.");
    }
    print("\n  Now use it. Again and again, move the weight against its slope, by {:g} × slope:\n", rate);
    print("  {:>6s} {:>12s} {:>14s} {:>12s}", "", "weight", "loss", "slope");
    const double start = net.loss(w);
    double at = w;
    for (int k = 0; k <= 6; ++k) {
        if (std::abs(at) > 1e9) {
            print("  {:>6s} the weight is above a billion now", f("move {}", k));
            break;
        }
        print("  {:>6s} {} {:>14.6f} {}  {}", k ? f("move {}", k) : "start", num(at, "{:.4f}", 12), net.loss(at),
              num(net.slope(at), "{:.4f}", 12), blue(bar(std::min(net.loss(at), start), start, 24)));
        at -= rate * net.slope(at);
    }
    if (s == 0)
        print("\n  Without a slope there is no move.");
    else if (net.loss(at) < start)
        print("\n  That is how a network learns: slope, small move, slope, small move.");
    else
        print("\n  {}: each one jumps over the bottom and does not land lower. Try a smaller --rate.",
              red("The moves are too large"));
}

void growing_rectangle() {
    heading(3, "u = 4 grows by 0.1 and v = 3 grows by 0.2. How much does u·v grow?");
    print("                4           0.1");
    print("        ┌───────────────┬─────────┐");
    print("    0.2 │  {}  │  {}   │", green("4·0.2 = 0.8"), red("0.02"));
    print("        ├───────────────┼─────────┤");
    print("        │               │         │");
    print("     3  │   4·3 = 12    │ {}   │", yellow("0.1·3"));
    print("        │               │ {}   │", yellow("= 0.3"));
    print("        └───────────────┴─────────┘\n");
    print("  Two strips and a corner: 0.3 + 0.8 + 0.02 = 1.12. Check: 4.1 × 3.2 = {:.2f} = 12 + 1.12.\n", 4.1 * 3.2);
    print("  Now make the nudge h smaller. u moves by 1·h and v by 2·h. Divide everything by h:\n");
    print("  {:>8s} {:>18s} {:>18s} {:>12s} {:>16s}", "h", "strip: 1·v", "strip: u·2", "corner", "together");
    for (const double h : {0.1, 0.01, 0.001, 0.0001})
        print("  {:>8g} {:>18g} {:>18g} {:>12g} {:>16g}", h, 1 * 3.0, 4 * 2.0, 1 * h * 2, 3 + 8 + 2 * h);
    print("\n  The strips stay, the corner disappears. That is the {}: slope of u times v,", bold("product rule"));
    print("  plus u times slope of v. For u = v = x you get x + x = 2x: the famous 2 is two strips.");
}

void chain(double w, const TinyNet& net) {
    heading(4, "the weight is far away from the loss. Follow the nudge.");
    const double h = 0.01, p = net.predict(w), d = p - net.y, p2 = net.predict(w + h), d2 = p2 - net.y;
    print("  {:<22s} {:>10s} {:>12s} {:>12s} {:>22s}", "forwards", "now", f("+{:g}", h), "moves by",
          "× the step before");
    const auto row = [&](const std::string& name, double a, double b, double before) {
        print("  {:<22s} {} {} {} {}", name, num(a, "{:g}", 10), num(b, "{:.6g}", 12), num(b - a, "{:+.4f}", 12),
              before == 0 ? "" : num((b - a) / before, "{:.2f}", 22));
    };
    row("weight w", w, w + h, 0);
    row(f("prediction = {}·w", num(net.x, "{:g}", 1)), p, p2, h);
    row(f("error = prediction − {:g}", net.y), d, d2, p2 - p);
    row("loss = error²", d * d, d2 * d2, d2 - d);
    const std::string input = num(net.x, "{:g}", 1), slope = num(net.slope(w), "{:g}", 1);
    print("\n  Each step has its own simple slope: {}, 1 and 2 × error = {}. (The last quotient comes closer", input,
          num(2 * d, "{:g}", 1));
    print("  to it when the nudge gets smaller.) Now walk {} and multiply by these slopes:\n", bold("backwards"));
    print("    loss               {}", red("1"));
    print("    error              1 × 2·({}) = {}", num(d, "{:g}", 1), red(num(2 * d, "{:g}", 1)));
    print("    prediction         {} × 1 = {}", num(2 * d, "{:g}", 1), red(num(2 * d, "{:g}", 1)));
    print("    weight             {} × {} = {}", num(2 * d, "{:g}", 1), input, red(slope));
    print("\n  {} is the slope that we measured in step 2, but nothing had to run twice.", green(slope));
    print("  This is backpropagation: slope that arrives from behind × local slope.");
}

void s_curves() {
    heading(5, "a nudge goes into a unit. How much of it comes out?");
    const Curve &s = curve("sigmoid"), &t = curve("tanh");
    print("  {:>6s} | {:>8s} {:>10s} {:<20s} | {:>8s} {:>8s}", "input", "sigmoid", "a(1 − a)", "", "tanh", "1 − a²");
    for (int z = -6; z <= 6; z += 2)
        print("  {} | {:>8.4f} {:>10.4f} {} | {} {:>8.4f} {}", num(z, "{:g}", 6), s.value(z), s.slope(z),
              blue(bar(s.slope(z), 1, 20, "█", " ")), num(t.value(z), "{:.4f}", 8), t.slope(z),
              yellow(bar(t.slope(z), 1, 20)));
    print("\n  The sigmoid lets through at most a quarter, tanh at most everything. At both ends the units");
    print("  are \"full\": almost nothing gets through, and the weights in front of them stop learning.");
    print("  Ten sigmoids in a row, in the best case: 0.25^10 = {:.1e} of the nudge is left.", std::pow(0.25, 10));
    print("  You need only the {} a of the unit for its slope, not its input.", bold("output"));
}

void shortcut() {
    heading(6, "n steps, each fails with p = 0.1%. How likely is at least one failure?");
    const double p = 0.001;
    print("  Exact: 1 − (1 − p)^n. In your head: n·p. How long does that work?\n");
    print("  {:>8s} {:>12s} {:>12s} {:>16s}", "n", "n·p", "exact", "n·p is too high by");
    for (const double n : {1.0, 10.0, 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0}) {
        const double x = n * p, exact = -std::expm1(n * std::log1p(-p)), off = x / exact - 1;
        print("  {:>8,.0f} {:>11.1f}% {:>11.2f}% {:>15.1f}%   {}", n, 100 * x, 100 * exact, 100 * off,
              off < 0.06 ? green(bar(off, 1.4, 30)) : red(bar(off, 1.4, 30)));
    }
    print("\n  The probability p is always tiny. What counts is n·p: the shortcut is too high by about half");
    print("  of it. 10% becomes 9.5%. At n = 2,000 it promises 200%, and that is not a probability.");
    print("  With e^(−n·p) you are safe: 1 − e^(−2) = {:.1f}%.", -100 * std::expm1(-2));
}

void flat_bottom() {
    const Checkpoint job;
    heading(7, "a job saves its state every t minutes. A save costs 2 min, a crash comes every 100 min.");
    print("  Lost time: 2/t for saving, plus t/200 for work that has to be repeated.\n");
    print("  {:>6s} {:>9s} {:>10s} {:>9s} {:>22s} {:>14s}", "t", "saving", "repeating", "lost", "slope (points/min)",
          "extra cost");
    for (const double t : {10, 15, 18, 20, 22, 25, 30, 40}) {
        const double extra = job.waste(t) / job.waste(job.best()) - 1;
        const std::string line = f("  {:>6.0f} {:>8.1f}% {:>9.1f}% {:>8.1f}% {} {:>13.1f}%", t, 100 * job.save / t,
                                   100 * t / (2 * job.between_failures), 100 * job.waste(t),
                                   num(100 * job.slope(t), "{:+.2f}", 22), 100 * extra);
        print("{}   {}", t == job.best() ? green(line) : line, blue(bar(extra, 0.25, 25)));
    }
    print("\n  The slope goes from − through 0 to +: down, flat, up. The lowest point is at 20 minutes.");
    print("  Around it the curve is flat. With 18 or 22 minutes, 10% off, you pay only about half a percent");
    print("  more. The reason: at the bottom the slope is 0, so only the {} of the miss counts,", bold("square"));
    print("  and the square of a small number is tiny.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Change one number a little and watch the output: one step for each lesson.");
    const int only = static_cast<int>(args.integer("--step", 0, "show only this step, 1 to 7"));
    const double w = args.real("--weight", 3, "steps 2 and 4: the weight of the small network");
    TinyNet net;
    net.x = args.real("--input", net.x, "steps 2 and 4: its input");
    net.y = args.real("--target", net.y, "steps 2 and 4: the right answer");
    const double rate = args.real("--rate", 0.1, "step 2: how far to follow the slope");
    const int tries = static_cast<int>(args.integer("--tries", 3, "step 1: how often the client tries"));
    args.done();
    if (only < 0 || only > 7 || tries < 1 || tries > 1000) {
        eprint("--step must be from 1 to 7, and --tries from 1 to 1000");
        return 2;
    }
    if (!(rate > 0) || !(std::abs(w) <= 1e6) || !(std::abs(net.x) <= 1e6) || !(std::abs(net.y) <= 1e6)) {
        eprint("--rate must be above 0, and --weight, --input and --target from -1000000 to 1000000");
        return 2;
    }
    for (int step = 1; step <= 7; ++step) {
        if (only && step != only) continue;
        if (step == 1) towards_a_hole(tries);
        if (step == 2) nudge_a_weight(w, net, rate);
        if (step == 3) growing_rectangle();
        if (step == 4) chain(w, net);
        if (step == 5) s_curves();
        if (step == 6) shortcut();
        if (step == 7) flat_bottom();
        if (!only && step < 7) pause("\n  [Enter] next step ");
        print();
    }
    print("Now explain one of the steps to somebody, without looking at the numbers.");
}
