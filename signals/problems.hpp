#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "review/problem.hpp"
#include "signals/signals.hpp"

namespace signals {

using namespace lab;
using review::Problem;

inline double pick(Random& rng, std::initializer_list<double> from) { return rng.choice(std::vector<double>(from)); }
/// "−6" with a real minus sign, for texts.
inline std::string signed_text(double x) { return (x < 0 ? "−" : "") + f("{:g}", std::abs(x)); }
inline std::string listed(const List& v) {
    std::string s;
    for (const double x : v) s += (s.empty() ? "" : ", ") + signed_text(x);
    return s;
}

// ---------------------------------------------------------------- convolution

inline Problem slide_by_hand(Random& rng) {
    List x, w;
    for (int i = 0; i < 6; ++i) x.push_back(static_cast<double>(rng.randint(0, 9)));
    for (int i = 0; i < 3; ++i) w.push_back(static_cast<double>(rng.randint(-3, 3)));
    if (w[0] == 0) w[0] = 1;
    if (w[2] == 0) w[2] = -1;
    const auto at = static_cast<std::size_t>(rng.randint(0, 3));
    const List y = slide(x, w);
    std::string sum;
    for (std::size_t u = 0; u < 3; ++u) sum += (u ? " + " : "") + f("({}) · {:g}", signed_text(w[u]), x[at + u]);
    return {
        f("The filter ({}) slides over the numbers {}. Places count from 0. What is the result at place {}?", listed(w),
          listed(x), at),
        y[at], "",
        f("At place {} the filter lies on the numbers {}.\nMultiply in pairs and add: {} = {}.\nAll results: {}.", at,
          listed(List(x.begin() + static_cast<std::ptrdiff_t>(at), x.begin() + static_cast<std::ptrdiff_t>(at) + 3)),
          sum, signed_text(y[at]), listed(y)),
        0.005};
}

inline Problem how_far_does_it_see(Random& rng) {
    std::vector<Layer> layers;
    std::string text, steps = "Start with 1 input.";
    int seen = 1, apart = 1;
    for (int l = static_cast<int>(rng.randint(3, 5)); l > 0; --l) {
        const bool pooling = rng.below(3) == 0;
        const Layer layer = pooling ? Layer{2, 2} : Layer{2 * static_cast<int>(rng.randint(1, 3)) + 1, 1};
        layers.push_back(layer);
        text += (text.empty() ? "" : ", ") +
                (pooling ? std::string("a pooling of 2 with step 2") : f("a filter of width {}", layer.width));
        seen += (layer.width - 1) * apart;
        steps += f("\n{}: + {} × {} = {} inputs", pooling ? "Pooling" : f("Width {}", layer.width), layer.width - 1,
                   apart, seen);
        apart *= layer.step;
        if (pooling) steps += f("; from here on neighbours are {} inputs apart", apart);
    }
    return {f("A network looks at a row of numbers through these layers, in this order: {}. How many neighbouring "
              "inputs can one final result see?",
              text),
            static_cast<double>(receptive_field(layers)), "inputs",
            steps + "\nEvery layer adds its width minus 1, times the distance of its neighbours in the input.", 0.005};
}

inline Problem two_filters_in_one(Random& rng) {
    const auto draw = [&] { return static_cast<double>(rng.randint(1, 9)); };
    const List a = {draw(), draw()}, b = {draw(), draw()}, c = combine(a, b);
    return {f("A signal first goes through the filter ({}) and then through the filter ({}). Together they are one "
              "filter with three weights. What is its middle weight?",
              listed(a), listed(b)),
            c[1], "",
            f("Collect the pairs of weights whose places add up to 1: {:g} · {:g} + {:g} · {:g} = {:g}.\nThe whole "
              "filter is ({}).",
              a[0], b[1], a[1], b[0], c[1], listed(c)),
            0.005};
}

inline Problem smaller_history(Random& rng) {
    const int seconds = static_cast<int>(pick(rng, {5, 10, 15, 20, 30})),
              minutes = static_cast<int>(pick(rng, {5, 10, 15, 30, 60})), kept = static_cast<int>(rng.randint(4, 6));
    const double raw = minutes * 60.0 / seconds, x = raw / kept;
    return {f("A metrics system measures one number every {} seconds. For old data it keeps only {} numbers for every "
              "{} minutes. How many times fewer numbers does it store then?",
              seconds, kept, minutes),
            x, "",
            f("{} minutes have {} · 60 / {} = {:g} numbers.\n{:g} / {} = {:.4g} times fewer. Keep at least the "
              "minimum, the maximum, the sum and the count of each block: an average alone hides every peak.",
              minutes, minutes, seconds, raw, raw, kept, x)};
}

// ---------------------------------------------------------------- shift

inline Problem moves_or_stays(Random& rng) {
    const std::string start = "Everything in a list moves 4 places to the right, and nothing falls off the end. ";
    const std::string both =
        "\nEquivariant: the output moves in the same way as the input. Invariant: the output does not change.";
    switch (rng.below(6)) {
        case 0:
            return {start + "What happens to the average of all numbers?",
                    0,
                    "",
                    "The same numbers stand at other places, and an average does not ask for places." + both,
                    0.02,
                    {"Nothing: it is invariant.", "It moves along: it is equivariant.", "It grows by 4.",
                     "It depends on the filter."}};
        case 1:
            return {
                start + "What happens to the results of a filter that slides over the list?",
                0,
                "",
                "The filter uses the same weights at every place, so it finds the same thing 4 places later." + both,
                0.02,
                {"They move 4 places to the right as well: equivariant.", "They stay the same: invariant.",
                 "They become 4 times larger.", "They are something new, because other weights are used."}};
        case 2:
            return {start + "What happens to a neuron that has its own weight for every place?",
                    0,
                    "",
                    "The numbers now meet other weights, so the sum is a different one. What it has learned for one "
                    "place does not help at another place.",
                    0.02,
                    {"It gives an unrelated new number.", "It gives the same number: invariant.",
                     "Its output moves 4 places.", "It gives 4 times the old number."}};
        case 3:
            return {start + "What happens to the PLACE of the largest number?",
                    0,
                    "",
                    "The largest number moves along with the others, so its place grows by 4." + both,
                    0.02,
                    {"It grows by 4: equivariant.", "It stays the same: invariant.", "It becomes 4.",
                     "It can be anywhere."}};
        case 4:
            return {
                "A filter slides over a list, but only every third result is kept. For which moves of the input do the "
                "kept results simply move along?",
                0,
                "",
                "After a move by 3, 6, 9 the kept results are the old ones, one, two or three places later. After a "
                "move by 1 other results are kept.",
                0.02,
                {"Only for moves by 3, 6, 9, ... places.", "For all moves.", "For no move at all.",
                 "Only for moves by 1 place."}};
        default:
            return {
                "One line is inserted near the start of a long text file. Which way to cut the file into blocks keeps "
                "most of the old blocks?",
                0,
                "",
                "A cut that depends only on the letters near it moves along with them. A cut that counts bytes or "
                "lines from the start changes every later block.",
                0.02,
                {"Cut where the last few bytes have a certain pattern.", "Cut after every 4 MB.",
                 "Cut the file into 100 equal parts.", "Cut after every 1,000 lines."}};
    }
}

inline Problem blocks_to_upload(Random& rng) {
    const int block = static_cast<int>(pick(rng, {2, 4, 8})), blocks = static_cast<int>(rng.randint(20, 200)),
              before = static_cast<int>(rng.randint(2, blocks - 5));
    const double at = block * (before + 0.5), x = blocks - before + 1;
    return {f("A sync program cuts a file of {} MB into fixed blocks of {} MB, counted from the start. You insert 10 "
              "bytes at the position {:g} MB. How many blocks does the program have to upload? (The file now needs one "
              "more, very short block.)",
              block * blocks, block, at),
            x, "blocks",
            f("The first {:g} / {} = {:g} blocks: {} whole blocks lie before the insertion and stay the same.\nEvery "
              "later byte is 10 places further away from the start, so all other blocks are new: {} − {} = {}, and the "
              "short one: {}.",
              at, block, at / block, before, blocks, before, blocks - before, blocks - before + 1),
            0.004};
}

// ---------------------------------------------------------------- waves

inline Problem load_at_a_time(Random& rng) {
    const int mean = static_cast<int>(rng.randint(5, 30)) * 100, swing = static_cast<int>(rng.randint(1, 4)) * 100,
              peak = static_cast<int>(rng.randint(12, 20)), later = static_cast<int>(pick(rng, {4, 6, 8, 12}));
    const Wave w{static_cast<double>(mean), static_cast<double>(swing), 24, static_cast<double>(peak)};
    const double x = w.at(peak + later);
    return {f("The load of a service is a wave with a period of 24 hours: {:,} requests per second on average, ± {}. "
              "The peak is at {}:00. What is the load {} hours after the peak? (cos 60° = 0.5, cos 90° = 0, cos 120° = "
              "−0.5, cos 180° = −1)",
              mean, swing, peak, later),
            x, "requests per second",
            f("{} of 24 hours are {}/24 of a turn, that is {}°.\nThe cosine of {}° is {}.\nLoad: {:,} + {} · ({}) = "
              "{:,.0f} requests per second.",
              later, later, later * 15, later * 15, signed_text(round_to(std::cos(TURN * later / 24), 6)), mean, swing,
              signed_text(round_to(std::cos(TURN * later / 24), 6)), x),
            0.004};
}

inline Problem two_regions_together(Random& rng) {
    const int mean = static_cast<int>(rng.randint(5, 30)) * 100, swing = static_cast<int>(rng.randint(1, 4)) * 100,
              later = static_cast<int>(pick(rng, {4, 6, 8, 12}));
    const double half = TURN * later / 24 / 2, x = 2 * mean + 2 * swing * std::cos(half);
    return {f("Two regions have the same daily wave: {:,} requests per second on average, ± {}. In the second region "
              "everything happens {} hours later. What is the highest load of both together? (cos 30° = 0.866, cos 45° "
              "= 0.707, cos 60° = 0.5, cos 90° = 0)",
              mean, swing, later),
            x, "requests per second",
            f("The means add up: {:,}.\n{} hours are {}° of a turn. The amplitude of the sum is 2 · {} · cos({}°) = "
              "{:.0f}.\nHighest load: {:,} + {:.0f} = {:,.0f} requests per second.",
              2 * mean, later, later * 15, swing, later * 7.5, 2 * swing * std::cos(half), 2 * mean,
              2 * swing * std::cos(half), x),
            0.004};
}

inline Problem positions_per_turn(Random& rng) {
    const double speed = static_cast<double>(rng.randint(1, 60)) * pick(rng, {0.01, 0.001}), x = TURN / speed;
    return {f("In a language model, one pair of numbers turns by {:g} radians per position. After how many positions "
              "has it made one full turn? (A full turn is 6.283 radians.)",
              speed),
            x, "positions",
            f("The angle after m positions is {:g} · m. It is a full turn when {:g} · m = 6.283.\nm = 6.283 / {:g} = "
              "{:,.4g} positions. This is the wavelength of the pair.",
              speed, speed, speed, x)};
}

inline Problem weekend_in_the_test(Random& rng) {
    // at the weekend 1.5 to 3 times as many, so that the answer is clearly not the average over whole weeks
    const int weekday = static_cast<int>(rng.randint(5, 30)) * 10,
              weekend = weekday * static_cast<int>(rng.randint(3, 6)) / 2, days = static_cast<int>(rng.randint(8, 13));
    int free_days = 0;
    for (int d = 0; d < days; ++d) free_days += (d + 5) % 7 >= 5;  // day 0 is a Saturday
    const double x = (free_days * weekend + (days - free_days) * weekday) / static_cast<double>(days);
    return {f("A shop gets {} orders on every weekday and {} on every Saturday and Sunday. You count for {} days, "
              "starting on a Saturday. What average per day do you find? (Over whole weeks it is {:.1f}.)",
              weekday, weekend, days, (2 * weekend + 5 * weekday) / 7.0),
            x, "orders",
            f("{} days from a Saturday contain {} days of a weekend and {} weekdays.\n({} · {} + {} · {}) / {} = "
              "{:.1f} orders.\nOnly whole weeks give every day its right weight.",
              days, free_days, days - free_days, free_days, weekend, days - free_days, weekday, days, x),
            0.005};
}

// ---------------------------------------------------------------- waves inside a signal

inline Problem amount_of_a_wave(Random& rng) {
    List x;
    for (int i = 0; i < 4; ++i) x.push_back(static_cast<double>(rng.randint(0, 20)));
    const int which = static_cast<int>(rng.below(4));
    const std::vector<List> patterns = {{1, 1, 1, 1}, {1, 0, -1, 0}, {0, 1, 0, -1}, {1, -1, 1, -1}};
    const List& p = patterns[static_cast<std::size_t>(which)];
    const double product = std::inner_product(p.begin(), p.end(), x.begin(), 0.0),
                 own = std::inner_product(p.begin(), p.end(), p.begin(), 0.0);
    return {f("How much of the pattern ({}) is in the four numbers {}?", listed(p), listed(x)), product / own, "",
            f("Multiply in pairs and add: {}.\nThe pattern times itself is {:g}.\n{} / {:g} = {}.",
              signed_text(product), own, signed_text(product), own, signed_text(product / own)),
            0.004};
}

inline Problem decibels(Random& rng) {
    if (rng.below(2) == 0) {
        const int mse = static_cast<int>(rng.randint(2, 200));
        const double x = psnr(mse);
        return {f("Pixels have a brightness from 0 to 255. A video encoder makes a mean squared error of {}. What is "
                  "the PSNR in decibels? (You can type log10(...) in the answer.)",
                  mse),
                x, "dB", f("PSNR = 10 · log10(255² / {}) = 10 · log10({:,.1f}) = {:.1f} dB", mse, 65025.0 / mse, x),
                0.005};
    }
    const int drop = static_cast<int>(rng.randint(1, 20)), from = static_cast<int>(rng.randint(35, 50));
    const double x = std::pow(10, drop / 10.0);
    return {f("The PSNR of a video falls from {} dB to {} dB. How many times as large is the mean squared error now?",
              from, from - drop),
            x, "",
            f("Decibels are 10 times a base-10 logarithm. A fall by {} dB is a factor of 10^({}/10) = {:.4g}.", drop,
              drop, x)};
}

// ---------------------------------------------------------------- loops

inline Problem old_dashboard(Random& rng) {
    const int start = static_cast<int>(rng.randint(2, 30)) * 10, gap = static_cast<int>(rng.randint(1, 8)) * 80;
    const double gain = pick(rng, {0.25, 0.5, 1});
    const List x = delayed_loop(start, start + gap, gain, 1, 3);
    return {f("{} servers are needed and {} are there. Every minute an autoscaler corrects {:g}% of the gap that it "
              "sees. But its dashboard is one minute old. How many servers are there after 3 minutes (with the ones "
              "that are starting)?",
              start + gap, start, 100 * gain),
            x[3], "servers",
            f("Minute 0: it sees {}, corrects {:+g}, now {:g}.\nMinute 1: it still sees {}, corrects {:+g}, now "
              "{:g}.\nMinute 2: it sees {:g}, corrects {:+g}, now {:g}.\nWithout the delay it would never be above {}.",
              start, x[1] - x[0], x[1], start, x[2] - x[1], x[2], x[1], x[3] - x[2], x[3], start + gap),
            0.004};
}

inline Problem old_numbers(Random& rng) {
    switch (rng.below(4)) {
        case 0:
            return {
                "An autoscaler swings up and down. It looks once a minute, and its data are one minute old. Somebody "
                "lets it look every 10 seconds, with the same gain. The data are still one minute old. What happens?",
                0,
                "",
                "The delay is now 6 steps instead of 1. The same gap is corrected several times before the first "
                "effect is visible.",
                0.02,
                {"The swings get larger.", "It settles faster.", "Nothing changes.", "It becomes exact."}};
        case 1:
            return {
                "The number of servers goes up and down with a period of 20 minutes, although the traffic is constant. "
                "Where do you look first?",
                0,
                "",
                "A loop near its limit swings once in about four times its delay. A quarter of 20 minutes is 5 "
                "minutes.",
                0.02,
                {"A delay of about 5 minutes, such as the start time of a server.", "A delay of about 80 minutes.",
                 "The clock of the servers.", "A wave of 20 minutes in the traffic."}};
        case 2:
            return {
                "Which change does NOT calm an autoscaler that swings because its data are old?",
                0,
                "",
                "A larger correction with old data makes every swing larger. The other three are the usual cures.",
                0.02,
                {"Correct a larger part of the gap in each step.", "Correct a smaller part of the gap in each step.",
                 "Wait longer between two decisions.", "Also count the servers that are still starting."}};
        default:
            return {
                "With a delay of 2 steps a loop settles for a gain below 0.62. Now the delay grows to 10 steps. What "
                "about a gain of 0.5?",
                0,
                "",
                "The limit falls with the delay, for 10 steps to 0.15. A gain of 0.5 is far above it.",
                0.02,
                {"The loop explodes: the limit is much lower now.", "The loop is fine: 0.5 is below 0.62.",
                 "The loop is calm: a longer delay smooths.", "The gain does not matter with a long delay."}};
    }
}

inline Problem fair_after_cuts(Random& rng) {
    const int high = static_cast<int>(rng.randint(60, 95)), low = 100 - high,
              cuts = static_cast<int>(rng.randint(2, 6));
    const double x = (high - low) / std::pow(2, cuts);
    return {f("Two senders share a line. Sender 1 has the speed {}, sender 2 has {}. Both add the same amount per "
              "step, and both halve their speed when the line is too full. How large is the difference of their speeds "
              "after {} cuts?",
              high, low, cuts),
            x, "",
            f("The difference is {} − {} = {}.\nAdding the same to both does not change it. Every cut halves it: {} / "
              "2^{} = {:.4g}.",
              high, low, high - low, high - low, cuts, x)};
}

inline Problem lower_limit(Random& rng) {
    const int n = static_cast<int>(rng.randint(2, 10)), up = static_cast<int>(rng.randint(12, 18)) * 5;
    const double x = up * static_cast<double>(n) / (n + 1);
    return {f("An autoscaler adds one server when the average load is above {}%. It removes one when the load is below "
              "a lower limit. The load of {} servers has just passed {}%. Below which value must the lower limit be, "
              "so that the new server is not removed again at once?",
              up, n, up),
            x, "%",
            f("The work is {} · {} = {} points. On {} servers that is {} / {} = {:.4g}% each.\nThe lower limit must be "
              "below this, or the autoscaler switches back and forth for ever.",
              n, up, n * up, n + 1, n * up, n + 1, x),
            0.005};
}

inline Problem gap_that_stays(Random& rng) {
    const int gap = static_cast<int>(rng.randint(1, 5)) * 20, target = static_cast<int>(rng.randint(6, 20)) * 50;
    const double gain = pick(rng, {0.1, 0.2, 0.25, 0.4, 0.5}), leak = std::round(gain * gap), x = target - gap;
    return {f("{} servers are needed. Every minute {:g} servers crash, and an autoscaler orders {:g}% of the gap. At "
              "which number does the fleet settle?",
              target, leak, 100 * gain),
            x, "servers",
            f("It settles where orders and crashes are equal: {:g} · gap = {:g}, so the gap is {}.\n{} − {} = {:g} "
              "servers. A second part that adds up all gaps so far (the I in \"PI controller\") would close the gap.",
              gain, leak, gap, target, gap, x),
            0.004};
}

inline std::vector<review::Kind> problems() {
    return {{"signals#convolution", "slide-by-hand", slide_by_hand},
            {"signals#convolution", "how-far-does-it-see", how_far_does_it_see},
            {"signals#convolution", "two-filters-in-one", two_filters_in_one},
            {"signals#convolution", "smaller-history", smaller_history},
            {"signals#shift-the-input-shift-the-output", "moves-or-stays", moves_or_stays},
            {"signals#shift-the-input-shift-the-output", "blocks-to-upload", blocks_to_upload},
            {"signals#waves", "load-at-a-time", load_at_a_time},
            {"signals#waves", "two-regions-together", two_regions_together},
            {"signals#waves", "positions-per-turn", positions_per_turn},
            {"signals#waves", "weekend-in-the-test", weekend_in_the_test},
            {"signals#the-fourier-idea", "amount-of-a-wave", amount_of_a_wave},
            {"signals#the-fourier-idea", "decibels", decibels},
            {"signals#feedback-control", "old-dashboard", old_dashboard},
            {"signals#feedback-control", "old-numbers", old_numbers},
            {"signals#feedback-control", "fair-after-cuts", fair_after_cuts},
            {"signals#feedback-control", "lower-limit", lower_limit},
            {"signals#feedback-control", "gap-that-stays", gap_that_stays}};
}

}  // namespace signals
