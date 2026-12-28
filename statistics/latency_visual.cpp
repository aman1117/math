/// From a list of raw response times to an honest report, one step at a time.
///
///   step 1  ten response times: the mean and the median tell different stories
///   step 2  sort and count: p50, p90, p99
///   step 3  three rules for the same percentile, and when the difference matters
///   step 4  how many requests does a p99.9 need?
///   step 5  a histogram: small enough to send, easy to merge, and what it forgets
///   step 6  what "95% confidence" promises: twenty test sets, twenty intervals, one truth
///   step 7  the bootstrap: an error bar for a median, without any formula
///
///     ./run statistics/latency_visual                 (press Enter to go to the next step)
///     ./run statistics/latency_visual --seed 7
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "statistics/recipes.hpp"

using namespace lab;
using namespace statistics;

namespace {

/// The ten requests of the README, in the order in which they arrived (milliseconds).
const Values TEN = {17, 90, 14, 20, 15, 300, 12, 18, 25, 15};
/// A service with a long tail: the median is 50 ms, the true p99 322 ms and the true p99.9 592 ms.
const double MEDIAN = 50, SIGMA = 0.8;

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 86));
}

double true_percentile(double q) { return MEDIAN * std::exp(SIGMA * normal_quantile(q)); }

Values requests(Generator& rng, int n) {
    Values v(static_cast<std::size_t>(n));
    for (double& x : v) x = MEDIAN * std::exp(SIGMA * rng.standard_normal());
    return v;
}

void step_mean_and_median() {
    print("STEP 1: ten requests. How long does a request take?\n");
    for (const double x : TEN) print("  {:>4.0f} ms  {}", x, x > 50 ? red(bar(x, 300, 60)) : blue(bar(x, 300, 60)));
    const double m = average(TEN), mid = median(TEN);
    print("\n  mean   = all added up, divided by 10 = {:>5.1f} ms  {}", m, red(bar(m, 300, 60)));
    print("  median = the middle after sorting    = {:>5.1f} ms  {}", mid, green(bar(mid, 300, 60)));
    print("\n  Eight of the ten requests are faster than the mean. Nobody had a 53 ms request.");
    Values worse = TEN;
    *std::max_element(worse.begin(), worse.end()) = 3000;
    print("  Now let the slowest one take 3,000 ms: mean {}, median still {}.", red(f("{:.1f} ms", average(worse))),
          green(f("{:.1f} ms", median(worse))));
    print("  The median says what a typical user sees. The mean says how much work there was in total.");
}

void step_sort_and_count() {
    print("STEP 2: sort them and count from the fast end.\n");
    const Values s = sorted(TEN);
    print("  {:>5s} {:>8s} {:>22s}", "place", "value", "at or below this value");
    for (std::size_t i = 0; i < s.size(); ++i) {
        const std::string mark = i == 4   ? green("  <- p50: half of the requests are done")
                                 : i == 8 ? yellow("  <- p90: nine of ten are done")
                                 : i == 9 ? red("  <- p99: 0.99 × 10 = 9.9, round up: place 10")
                                          : "";
        print("  {:>5d} {:>5.0f} ms {:>21.0f}%  {}{}", i + 1, s[i], 10.0 * static_cast<double>(i + 1),
              bar(static_cast<double>(i + 1), 10, 20), mark);
    }
    print("\n  To find the percentile p90: multiply 0.90 by the number of values, round up, and take the");
    print("  value at that place. Nothing about the sizes was used, only the order.");
}

void step_three_rules(Generator& rng) {
    print("STEP 3: three tools, one list, three answers.\n");
    const Values few = sorted(TEN), many = sorted(requests(rng, 10000));
    print("  {:<44s} | {:>8s} {:>8s} | {:>8s} {:>8s}", "", "10 requests", "", "10,000 requests", "");
    print("  {:<44s} | {:>8s} {:>8s} | {:>8s} {:>8s}", "rule for the place", "p50", "p90", "p50", "p90");
    const auto row = [&](const std::string& name, double (*rule)(const Values&, double)) {
        print("  {:<44s} | {:>8.1f} {:>8.1f} | {:>8.2f} {:>8.2f}", name, rule(few, 0.5), rule(few, 0.9),
              rule(many, 0.5), rule(many, 0.9));
    };
    row("nearest rank: q·N, rounded up", nearest_rank);
    row("inclusive: 1 + q·(N − 1), then interpolate", linear_inclusive);
    row("exclusive: q·(N + 1), then interpolate", linear_exclusive);
    print("\n  With ten requests the p90 is 90, 111 or 279 ms, and none of the tools is broken: the rules");
    print("  choose between place 9 (90 ms) and place 10 (300 ms), and there is nothing in between.");
    print("  With 10,000 requests the neighbours are close together and all rules agree.");
}

void step_how_many(Generator& rng) {
    const double truth = true_percentile(0.999);
    print("STEP 4: the true p99.9 of this service is {} ms. Measure it with N requests, six times each.\n",
          green(f("{:.0f}", truth)));
    for (const int n : {1000, 10000, 100000}) {
        print("  N = {:>7,}: about {:,} of them should be slower than the true p99.9", n, n / 1000);
        for (int run = 0; run < 6; ++run) {
            const Values v = requests(rng, n);
            const double seen = quick_percentile(v, 0.999);
            const auto above = std::count_if(v.begin(), v.end(), [&](double x) { return x > truth; });
            print("     {:>4d} above, measured p99.9 = {:>5.0f} ms ({:>+4.0f}%)  {}", above, seen,
                  100 * (seen / truth - 1),
                  std::abs(seen / truth - 1) > 0.15 ? red(bar(seen, 1200, 40)) : green(bar(seen, 1200, 40)));
        }
        print();
    }
    print("  With 1,000 requests a single slow one decides. Rule of thumb: collect at least 100 values");
    print("  beyond the percentile, so 10,000 requests for a p99 and 100,000 for a p99.9.");
}

void step_histogram(Generator& rng) {
    print("STEP 5: two servers count their requests in buckets instead of storing them.\n");
    const Values edges = {0, 5, 10, 25, 50, 100, 250, 500, 1000, 2500};
    Values a = requests(rng, 6000), b = requests(rng, 4000);
    for (double& x : b) x *= 1.5;  // the second server is slower
    Buckets ha(edges), hb(edges);
    for (const double x : a) ha.add(x);
    for (const double x : b) hb.add(x);
    Buckets both = ha;
    both.merge(hb);
    print("  {:>16s} {:>9s} {:>9s} {:>9s}", "bucket", "server A", "server B", "A + B");
    for (std::size_t i = 0; i < both.counts.size(); ++i)
        print("  {:>16s} {:>9,.0f} {:>9,.0f} {:>9,.0f}  {}", f("{:g}–{:g} ms", edges[i], edges[i + 1]), ha.counts[i],
              hb.counts[i], both.counts[i], blue(bar(both.counts[i], both.total() / 2, 40)));
    Values all = a;
    all.insert(all.end(), b.begin(), b.end());
    print("\n  Nine numbers per server, and adding them gives the histogram of all 10,000 requests.");
    print("  Reading percentiles from it:\n");
    print("  {:>6s} {:>18s} {:>12s}", "", "from the buckets", "exact");
    for (const double q : {0.5, 0.9, 0.99})
        print("  {:>6s} {:>15.0f} ms {:>9.0f} ms", f("p{:g}", 100 * q), both.quantile(q), quick_percentile(all, q));
    print("\n  A bucket forgets where in it a value was, so an answer can be wrong by up to one bucket");
    print("  width. The p99 suffers most: its bucket is 250 ms wide.");
}

void step_confidence(Generator& rng) {
    print("STEP 6: a model answers 70% of ALL possible questions correctly. You can't know that. You test");
    print("it on 100 random questions and report an interval. Twenty teams do the same:\n");
    const double truth = 0.70;
    const auto column = [](double share) { return static_cast<int>(std::lround((share - 0.5) * 150)); };
    print("  {:>7s}  {:^17s}  50%{}70%{}90%", "right", "95% interval", repeat(" ", column(truth) - 4),
          repeat(" ", column(0.9) - column(truth) - 3));
    int missed = 0;
    for (int team = 0; team < 20; ++team) {
        const double right = static_cast<double>(rng.binomial(100, truth));
        const Interval i = simple_interval(right, 100);
        std::vector<std::string> line(62, " ");
        for (int c = column(i.lo); c <= column(i.hi); ++c) line[static_cast<std::size_t>(std::clamp(c, 0, 61))] = "─";
        line[static_cast<std::size_t>(column(truth))] = "│";
        const bool hit = i.contains(truth);
        missed += !hit;
        const std::string drawn = join(line, "");
        print("  {:>3.0f}/100  {:>5.1f}% to {:>5.1f}%  {}{}", right, 100 * i.lo, 100 * i.hi, hit ? drawn : red(drawn),
              hit ? "" : red("misses"));
    }
    print("\n  {} of these 20 intervals {} the truth. In the long run it is 1 in 20.", missed,
          missed == 1 ? "misses" : "miss");
    print("  The truth stands still, the intervals jump. \"95%\" describes the recipe: it catches the truth");
    print("  in 95 of 100 repetitions. Your own interval either caught it or not, and you can't see which.");
}

void step_bootstrap(Generator& rng) {
    print("STEP 7: how sure is the median of our ten requests? There is no simple formula. So let the");
    print("sample play the role of the world: draw ten values from the ten, with putting back.\n");
    for (int i = 0; i < 6; ++i) {
        const Values r = sorted(resample(TEN, rng));
        std::string text;
        for (const double x : r) text += f("{:>4.0f}", x);
        print("  {}   median {}", text, green(f("{:.1f}", median(r))));
    }
    const Values medians = bootstrap(TEN, [](const Values& v) { return median(v); }, 10000, rng);
    const Interval i = middle_95(medians);
    print("\n  Some values appear twice, others not at all. After 10,000 such resamples the middle 95% of");
    print("  the medians go from {} to {} ms. That is the error bar.", green(f("{:.1f}", i.lo)),
          green(f("{:.1f}", i.hi)));
    print("\n  An honest report of these ten requests: \"median {:.1f} ms, 95% interval {:.1f} to {:.1f} ms; ten",
          median(TEN), i.lo, i.hi);
    print("  requests are far too few for a p99\".");
    print("\nNow read \"Percentiles\" and \"Confidence intervals\" in statistics/README.md again and explain them");
    print("to someone.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "From raw response times to percentiles, a histogram and an error bar.");
    const i64 seed = args.integer("--seed", 1, "another seed gives other samples");
    args.done();
    Generator rng(static_cast<u64>(seed));
    step_mean_and_median();
    next_step();
    step_sort_and_count();
    next_step();
    step_three_rules(rng);
    next_step();
    step_how_many(rng);
    next_step();
    step_histogram(rng);
    next_step();
    step_confidence(rng);
    next_step();
    step_bootstrap(rng);
}
