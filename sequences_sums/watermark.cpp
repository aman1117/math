/// When may a job close a minute and publish its count, although some clicks arrive late? Clicks come from
/// phones, mixed up. The job remembers the newest click time so far. That number only goes up, so
/// "newest so far minus a waiting time" only goes up too: the watermark. How long should it wait?
///
///     ./run sequences_sums/watermark                 wait 2 seconds
///     ./run sequences_sums/watermark --wait 0.2      less patience
///     ./run sequences_sums/watermark --clicks 20000 --seed 7
#include "common/args.hpp"
#include "common/term.hpp"
#include "sequences_sums/sums.hpp"

using namespace lab;
using namespace sequences_sums;

namespace {

/// Share of the clicks that are not older than the watermark when they arrive.
double in_time(const std::vector<Event>& clicks, double wait) {
    double newest = -1e9;
    int ok = 0;
    for (const Event& e : clicks) {
        ok += e.time >= newest - wait;
        newest = std::max(newest, e.time);
    }
    return static_cast<double>(ok) / static_cast<double>(clicks.size());
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "Late clicks and a number that only goes up.");
    const double wait =
        args.real("--wait", 2, "how many seconds the watermark stays behind the newest click (0 to 1000)");
    const i64 many = args.integer("--clicks", 5000, "how many clicks (20 to 1,000,000)");
    const i64 seed = args.integer("--seed", 1, "another seed, other delays");
    args.done();
    if (!(wait >= 0 && wait <= 1000) || many < 20 || many > 1000000) {
        print("--wait must be between 0 and 1000, and --clicks between 20 and 1,000,000");
        return 2;
    }
    const int n = static_cast<int>(many);
    Random rng(seed);
    const std::vector<Event> clicks = phone_clicks(n, rng);
    List times;
    for (const Event& e : clicks) times.push_back(e.time);
    const List newest = largest_so_far(times);

    // Show the arrivals around the first phone that was offline for a while.
    std::size_t first = 0;
    while (first + 1 < clicks.size() && clicks[first].arrival - clicks[first].time < 2) ++first;
    const std::size_t from = first > 8 ? first - 8 : 0, to = std::min(clicks.size(), from + 14);
    print("Clicks in the order in which they arrive. The watermark is the newest click time minus {:g} s.", wait);
    print(
        "It says: \"I do not expect older clicks any more\". So everything before it may be counted and published.\n");
    print("{:>10} {:>12} {:>14} {:>11}", "arrived", "happened", "newest so far", "watermark");
    for (std::size_t i = from; i < to; ++i) {
        const double mark = i == 0 ? -1e9 : newest[i - 1] - wait;  // what the job knew before this click came
        print("{:>8.2f} s {:>10.2f} s {:>12.2f} s {:>9.2f} s   {}", clicks[i].arrival, times[i], newest[i],
              newest[i] - wait,
              times[i] < mark                     ? red("LATE: older than the watermark")
              : i > 0 && times[i] < newest[i - 1] ? yellow("out of order, but in time")
                                                  : green("in order"));
    }

    const int down = descents(times), drops = descents(newest);
    print("\nOf {:,} clicks, {:,} are older than the click before them. The newest time so far went down {} times.", n,
          down, drops);
    print("That is why a closed minute never has to be opened again.\n");

    print("How long should the job wait?\n");
    print("{:>9} {:>14} {:>14}", "wait", "in time", "late");
    for (const double w : {0.0, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0}) {
        const double share = in_time(clicks, w);
        print("{:>7.2f} s {:>13.2f}% {:>14,}   {}", w, share * 100, std::lround((1 - share) * n), bar(share, 1, 40));
    }
    print(
        "\nThe first second buys most of it. The last few clicks need up to 15 seconds more: phones without a "
        "network.");
    print("Every count comes later by the waiting time. So the choice is: early, or complete.");
}
