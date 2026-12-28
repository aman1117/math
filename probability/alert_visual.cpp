/// Follow 100,000 minutes of a service through an alert, one step at a time, and watch Bayes' rule
/// grow out of plain counting.
///
///   step 1  how many of the minutes are broken?
///   step 2  which of them does the alert see?
///   step 3  how often does it fire although all is well?
///   step 4  the pager rings: is something really broken?
///   step 5  the same counts written as a formula
///   step 6  odds: one multiplication instead of the formula
///   step 7  what would make the alert better?
///
///     ./run probability/alert_visual                    (press Enter to go to the next step)
///     ./run probability/alert_visual --broken 5         a service that is broken 5% of the time
///     ./run probability/alert_visual --false-alarms 0.1 --catches 60
#include <cmath>

#include "common/args.hpp"
#include "common/random.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "probability/chance.hpp"

using namespace lab;

namespace {

constexpr double MINUTES = 100000;

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// 4 digits, but no 5e+04: from 10,000 on the number is written out.
std::string number(double x) { return f(x < 9999.5 ? "{:.4g}" : "{:,.0f}", x); }

/// All alerts as dots, 40 in a row: the real ones first.
void draw_alerts(double real, double wrong) {
    const double per_dot = std::max(1.0, std::ceil((real + wrong) / 120));
    const auto dots = [&](double alerts) {
        return alerts < 0.5 ? 0 : std::max(1, static_cast<int>(std::lround(alerts / per_dot)));
    };
    const int good = dots(real), bad = dots(wrong);
    std::string line = "  ";
    for (int i = 0; i < good + bad; ++i) {
        line += i < good ? red("●") : dim("○");
        if ((i + 1) % 40 == 0 || i + 1 == good + bad) {
            print("{}", line);
            line = "  ";
        }
    }
    print("\n  {} real alerts, {} false alarms. One dot is {}.", red("●"), dim("○"),
          per_dot > 1 ? f("about {:.0f} alerts", per_dot) : "one alert");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Bayes' rule with counts: how much can you trust an alert?");
    const double b = args.real("--broken", 0.1, "percent of all minutes in which the service is broken") / 100;
    const double h = args.real("--catches", 90, "percent of the broken minutes in which the alert fires") / 100;
    const double w =
        args.real("--false-alarms", 1, "percent of the healthy minutes in which it fires by mistake") / 100;
    const i64 seed = args.integer("--seed", 1, "another seed gives other simulated minutes");
    args.done();
    if (!(b > 0 && b < 1 && h > 0 && h <= 1 && w > 0 && w <= 1)) {
        eprint(
            "need --broken above 0 and below 100, --catches and --false-alarms above 0 and at most 100 (all in "
            "percent)");
        return 2;
    }
    const double broken = MINUTES * b, healthy = MINUTES - broken, real = broken * h, wrong = healthy * w,
                 alerts = real + wrong;
    const std::string answer = f("{:.1%}", real / alerts);

    print("STEP 1: take {:,.0f} minutes of a service, about ten weeks. It is broken {:g}% of the time.\n", MINUTES,
          100 * b);
    print("  healthy  {:>8,.0f}  {}", healthy, green(bar(healthy, MINUTES, 50)));
    print("  broken   {:>8,.0f}  {}", broken, red(broken / MINUTES < 0.01 ? "▏" : bar(broken, MINUTES, 50)));
    print("\n  An alert looks at the service once a minute. Before you go on, guess: when it fires,");
    print("  how likely is it that something is really broken?");
    next_step();

    print("STEP 2: the {:,.0f} broken minutes. The alert catches {:g}% of them.\n", broken, 100 * h);
    print("  alert fires  {:>8,.0f}  {}", real, red(bar(real, broken, 50)));
    print("  no alert     {:>8,.0f}  {}", broken - real, dim(bar(broken - real, broken, 50)));
    next_step();

    print("STEP 3: the {:,.0f} healthy minutes. The alert fires by mistake in {:g}% of them.\n", healthy, 100 * w);
    print("  no alert     {:>8,.0f}  {}", healthy - wrong, green(bar(healthy - wrong, healthy, 50)));
    print("  alert fires  {:>8,.0f}  {}", wrong, yellow(bar(wrong, healthy, 50)));
    if (w <= 0.05 && b <= 0.2 && wrong >= 1)
        print("\n  {:g}% is a small share, but it is a small share of a very large number.", 100 * w);
    next_step();

    print("STEP 4: the pager rings. All you know is: this is one of the minutes with an alert.\n");
    draw_alerts(real, wrong);
    print("\n  {:,.0f} real alerts + {:,.0f} false alarms = {:,.0f} alerts.", real, wrong, alerts);
    print("  Something is really broken in {:,.0f} of {:,.0f} = {}.", real, alerts, bold(answer));
    Random rng(seed);
    int fired = 0, true_alarms = 0;
    for (int i = 0; i < static_cast<int>(MINUTES); ++i) {
        const bool is_broken = rng.random() < b;
        if (rng.random() < (is_broken ? h : w)) {
            ++fired;
            true_alarms += is_broken;
        }
    }
    print("  (A simulation of {:,.0f} random minutes: {:,} of {:,} alerts were real, {:.1%}.)", MINUTES, true_alarms,
          fired, fired ? static_cast<double>(true_alarms) / fired : 0.0);
    next_step();

    print("STEP 5: divide every count by {:,.0f} and you have Bayes' rule.\n", MINUTES);
    const std::string below = "P(broken) · P(alert | broken) + P(healthy) · P(alert | healthy)";
    print("                      {}", center("P(broken) · P(alert | broken)", utf8_len(below)));
    print("  P(broken | alert) = {}", repeat("─", static_cast<long long>(utf8_len(below)) + 2));
    print("                      {}\n", below);
    print("                    = {:g} · {:g} / ({:g} · {:g} + {:g} · {:g})", b, h, b, h, 1 - b, w);
    print("                    = {:g} / {:g} = {}", b * h, b * h + (1 - b) * w,
          bold(f("{:.1%}", probability::bayes(b, h, w))));
    print("\n  Above the line: the real alerts. Below the line: all alerts.");
    next_step();

    print("STEP 6: odds. Compare the two groups directly instead of dividing by the total.\n");
    print("  before the alert   broken : healthy = {:>7,.0f} : {:<7,.0f} = 1 : {}", broken, healthy,
          number(healthy / broken));
    print("  the alert keeps    {:g}% of the left side and {:g}% of the right side: a factor of {}", 100 * h, 100 * w,
          number(h / w));
    print("  after the alert    broken : healthy = {:>7,.0f} : {:<7,.0f} = 1 : {}", real, wrong, number(wrong / real));
    const double twice = real * h / (real * h + wrong * w);
    print("\n  A second signal of the same quality fires too, independent of the first one inside both groups:");
    print("  multiply by {} again. Now it is {} : {}, that is {}.", number(h / w), number(real * h), number(wrong * w),
          bold(f("{:.1%}", twice)));
    print("  (Two alerts on the same metric are not independent. They are one signal, seen twice.)");
    next_step();

    print("STEP 7: how could this alert become more trustworthy? Change one thing at a time.\n");
    print("  {:44s} {:>8s} {:>8s} {:>10s}", "", "real", "false", "share real");
    const auto row = [](const std::string& what, double base, double hit, double wrongly) {
        print("  {:44s} {:>8,.0f} {:>8,.0f} {:>10.1%}", what, MINUTES * base * hit, MINUTES * (1 - base) * wrongly,
              probability::bayes(base, hit, wrongly));
    };
    const double better = 1 - (1 - h) / 10;
    row("as it is", b, h, w);
    if (h < 1) row(f("it catches {:.4g}% instead of {:.4g}%", 100 * better, 100 * h), b, better, w);
    row(f("false alarms in {:.4g}% instead of {:.4g}%", w * 10, 100 * w), b, h, w / 10);
    row("two independent signals must fire", b, h * h, w * w);
    if (b <= 0.02) {
        print("\n  Catching more of the few broken minutes changes little. Fewer false alarms change a lot,");
        print("  because almost all minutes are healthy.");
    } else {
        print("\n  Compare this with --broken 0.1: the rarer the problem, the more the false alarms decide.");
    }
    print("\nNow read \"Bayes' rule with counts\" in probability/README.md again and explain it to someone.");
}
