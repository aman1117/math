#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "functions/shapes.hpp"
#include "review/problem.hpp"

namespace functions {

using namespace lab;
using review::Problem;

/// A question with choices; the first one is right.
inline Problem choose(const std::string& question, const std::string& solution,
                      const std::vector<std::string>& choices) {
    return {question, 0, "", solution, 0.02, choices};
}
/// Tolerance for a whole number: one more or one less is wrong.
inline double exactly(double whole) { return 0.4 / std::max(1.0, std::abs(whole)); }
/// A number with a real minus sign, and the same as the second part of a sum: "+ 3" or "− 3".
inline std::string num(double v) { return (v < 0 ? "−" : "") + f("{:g}", std::abs(v)); }
inline std::string plus(double v) { return (v < 0 ? "− " : "+ ") + f("{:g}", std::abs(v)); }
/// As a factor: "3" or "(−3)".
inline std::string factor(double v) { return v < 0 ? "(" + num(v) + ")" : num(v); }

inline Problem undo_a_chain(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 9)), b = static_cast<int>(rng.randint(5, 90)),
              x = static_cast<int>(rng.randint(4, 80));
    return {f("A program first multiplies a number by {} and then adds {}. The result is {}. What was the number?", a,
              b, a * x + b),
            static_cast<double>(x), "",
            f("Undo the steps in the opposite order, the last one first:\n{} − {} = {}, then {} / {} = {}", a * x + b,
              b, a * x, a * x, a, x),
            exactly(x)};
}

inline Problem is_it_a_function(Random& rng) {
    const int choice = static_cast<int>(rng.below(4));
    if (choice == 0)
        return choose(
            "A batch task fails half-way and runs again on another machine. For which task is it certain that the "
            "second run writes the same output?",
            "Same input, same output: that is what makes a rule a function. The clock, a random sample and an answer "
            "from outside are hidden inputs that change.",
            {"It counts the words of a file that never changes.", "It adds the time of day to every row.",
             "It keeps a random tenth of the rows.", "It asks a web service for today's exchange rate."});
    if (choice == 1)
        return choose(
            "A cleaning rule turns both answers “a” and “the” into the empty text. What have you lost?",
            "The rule is many-to-one: two inputs share one output, so nobody can say which one it was. Such a function "
            "has no inverse.",
            {"You can't get the original answer back from the cleaned one.",
             "The same answer may be cleaned differently next time.",
             "Two different answers can never be cleaned to the same text.", "The rule is not a function any more."});
    if (choice == 2)
        return choose("f adds 3 to a number, g doubles a number. You did first f, then g. How do you get back?",
                      "Undo the last step first: g was last, so halve. Then undo f.\nCheck with 5: 5 + 3 = 8, 2 × 8 = "
                      "16, 16 / 2 = 8, 8 − 3 = 5.",
                      {"First halve, then subtract 3.", "First subtract 3, then halve.", "First double, then add 3.",
                       "It can't be undone."});
    return choose(
        "Three replicas start empty and apply the same commands in the same order. Which command breaks the promise "
        "that all three end in the same state?",
        "Every step must depend only on the state and the command. A clock is read at a different moment on each "
        "replica. Let the leader read it once and put the time "
        "into the command.",
        {"“set updated_at to the time of my own clock”", "“add 5 to the balance”", "“set the name to Ada”",
         "“delete the row with id 7”"});
}

inline Problem line_from_two_points(Random& rng) {
    const int trips = static_cast<int>(rng.randint(2, 7)), server = static_cast<int>(rng.randint(1, 12)) * 5,
              r1 = static_cast<int>(rng.randint(1, 4)) * 10, r2 = r1 + static_cast<int>(rng.randint(1, 4)) * 10,
              r3 = static_cast<int>(rng.randint(12, 30)) * 10;
    const int y1 = server + trips * r1, y2 = server + trips * r2;
    const double x = line(server, trips, r3);
    return {
        f("A page is ready after {} ms for a user with a round-trip time of {} ms, and after {} ms for a user with {} "
          "ms. How long does it take with a round-trip time of {} "
          "ms?",
          y1, r1, y2, r2, r3),
        x, "ms",
        f("Slope: ({} − {}) / ({} − {}) = {} round trips.\nFixed part: {} − {} × {} = {} ms.\n{} + {} × {} = {:g} ms",
          y2, y1, r2, r1, trips, y1, trips, r1, server, server, trips, r3, x),
        0.005};
}

inline Problem fits_in_the_limit(Random& rng) {
    const int first = static_cast<int>(rng.randint(2, 12)) * 50, each = static_cast<int>(rng.randint(8, 45)),
              limit = static_cast<int>(rng.randint(2, 9)) * 1000;
    const double n = std::floor(static_cast<double>(limit - first) / each) + 1;
    return {
        f("A language model needs {} ms until the first token and {} ms for every further token. How many tokens can "
          "it write in {:,} ms at most?",
          first, each, limit),
        n, "tokens",
        f("{} + {}·(n − 1) ≤ {}, so n − 1 ≤ {} / {} = {:.2f}.\nOnly whole tokens count, so n − 1 = {:g} and n = {:g}.",
          first, each, limit, limit - first, each, static_cast<double>(limit - first) / each, n - 1, n),
        exactly(n)};
}

inline Problem fewer_servers(Random& rng) {
    const std::vector<double> factors = {1.25, 1.5, 2, 2.5, 3, 4};
    const double k = rng.choice(factors);
    const int servers = static_cast<int>(rng.randint(1, 20)) * 60, each = static_cast<int>(rng.randint(1, 15)) * 20;
    const double x = servers / k;
    return {f("{:,} servers share a fixed number of connections, {},000 on each. A new version holds {:g},000 on each. "
              "How many servers do you need now?",
              servers, each, each * k),
            x, "servers",
            f("The product stays the same: {:,} × {},000 connections.\nEach server holds {:g} times as many, so you "
              "need {:,} / {:g} = {:g}.",
              servers, each, k, servers, k, x),
            exactly(x)};
}

inline Problem catch_up(Random& rng) {
    const int outage = static_cast<int>(rng.randint(1, 30)), spare = static_cast<int>(rng.randint(1, 16)) * 5;
    const double x = outage / (spare / 100.0);
    return {f("A consumer was down for {} minutes. It can process {}% more messages than arrive. How long does it need "
              "to catch up?",
              outage, spare),
            x, "minutes",
            f("Inverse proportion in the spare capacity: time = outage / spare.\n{} / {:.2f} = {:.4g} minutes. Half "
              "the spare capacity would take twice as long.",
              outage, spare / 100.0, x)};
}

inline Problem four_times_for_half(Random& rng) {
    const int n = static_cast<int>(rng.randint(1, 20)) * 16, k = static_cast<int>(rng.randint(2, 5)),
              before = k * static_cast<int>(rng.randint(1, 6));
    const double x = n * k * k;
    return {f("On a hash ring the unevenness of the load is proportional to 1/√n, where n is the number of tokens per "
              "server. With n = {} it is {}%. How many tokens per server "
              "bring it down to {}%?",
              n, before, before / k),
            x, "tokens",
            f("The unevenness must become {} times smaller, so √n must become {} times larger and n {} × {} = {} times "
              "larger.\n{} × {} = {:g}",
              k, k, k, k, k * k, n, k * k, x),
            exactly(x)};
}

inline Problem longer_context(Random& rng) {
    const std::vector<double> factors = {1.5, 2, 3, 4, 5, 8, 10};
    const double k = rng.choice(factors), gb = static_cast<double>(rng.randint(1, 24)) / 2;
    const int context = static_cast<int>(rng.randint(1, 16)) * 1000;
    const double x = gb * k * k;
    return {f("Attention stores one number for every pair of tokens. For a context of {:,} tokens that takes {:g} GB. "
              "How much does a context of {:,.0f} tokens take?",
              context, gb, context * k),
            x, "GB",
            f("Pairs grow with the square. {:g} times the length, {:g}² = {:g} times the pairs:\n{:g} × {:g} = {:g} GB",
              k, k, k * k, gb, k * k, x)};
}

inline Problem find_the_exponent(Random& rng) {
    const std::vector<std::pair<double, std::string>> powers = {
        {1, "a line through 0"},    {2, "a square"},           {3, "a cube"},
        {-1, "inverse proportion"}, {-2, "an inverse square"}, {0.5, "a square root"}};
    const auto [p, name] = rng.choice(powers);
    const int k = static_cast<int>(rng.choice(std::vector<int>{2, 4})), x1 = static_cast<int>(rng.randint(1, 20)) * 10;
    const double y1 = static_cast<double>(rng.randint(1, 20)) * 16, y2 = y1 * std::pow(k, p);
    return {
        f("Input {} gives the output {:g}, input {} gives {:.5g}. You believe in a power law, output = c · input^p. "
          "What is p?",
          x1, y1, x1 * k, y2),
        p, "",
        f("The input became {} times as large, the output {:.5g} / {:g} = {:.4g} times.\n{}^p = {:.4g}, so p = {}: {}.",
          k, y2, y1, y2 / y1, k, y2 / y1, num(p), name)};
}

inline Problem waves_of_work(Random& rng) {
    const int workers = static_cast<int>(rng.randint(3, 60)) * 7, tasks = static_cast<int>(rng.randint(20, 99)) * 50,
              minutes = static_cast<int>(rng.randint(1, 6));
    const double waves = std::ceil(static_cast<double>(tasks) / workers), x = waves * minutes;
    return {f("{:,} tasks take {} minute{} each. A task can't be split. {} workers start together. After how many "
              "minutes is everything done?",
              tasks, minutes, minutes == 1 ? "" : "s", workers),
            x, "minutes",
            f("{:,} / {} = {:.3f}, and there are no broken tasks: round up to {:g} waves.\n{:g} × {} = {:g} minutes",
              tasks, workers, static_cast<double>(tasks) / workers, waves, waves, minutes, x),
            exactly(x)};
}

inline Problem survive_a_zone(Random& rng) {
    const int zones = static_cast<int>(rng.randint(2, 4)), need = static_cast<int>(rng.randint(5, 120));
    const double share = static_cast<double>(need) / (zones - 1), per_zone = std::ceil(share), x = zones * per_zone;
    return {f("Your traffic needs {} servers. They stand in {} zones, the same number in each zone. If one whole zone "
              "fails, the other{} must still be enough. How many servers do "
              "you buy?",
              need, zones, zones == 2 ? "" : "s"),
            x, "servers",
            f("After the loss {} zone{} must have {} servers together: {} / {} = {:.4g} each{}.\n{} zones × {:g} = "
              "{:g} servers",
              zones - 1, zones == 2 ? "" : "s", need, need, zones - 1, share,
              share < per_zone ? f(", so {:g}, because a zone can't have a part of a server", per_zone) : "", zones,
              per_zone, x),
            exactly(x)};
}

inline Problem rounding_in_cpp(Random& rng) {
    const int choice = static_cast<int>(rng.below(3));
    if (choice == 0)
        return choose(
            "What is -7 / 2 in C++ (two integers), and what is the floor of −3.5?",
            "C++ cuts off the part after the point, so it rounds towards zero: −3. The floor is the largest whole "
            "number that is not above −3.5: −4.",
            {"-7 / 2 is −3, the floor is −4.", "Both are −4.", "Both are −3.", "-7 / 2 is −4, the floor is −3."});
    if (choice == 1)
        return choose("a and b are positive integers in C++. Which expression is a / b rounded up?",
                      "Adding b − 1 lifts every number over the next step, but not a number that is already on a "
                      "step.\nTest: a = 8, b = 4 must give 2, a = 9 must give 3.",
                      {"(a + b - 1) / b", "(a + b) / b", "a / b + 1", "(a + 1) / b"});
    return choose("Computers usually round 2.5 to 2 and 3.5 to 4. Why don't they round every half up?",
                  "A half is exactly in the middle. Always going up adds +0.5 each time, and long sums drift upwards. "
                  "Going to the even neighbour goes up half of the time and down half of "
                  "the time.",
                  {"Always going up would make long sums too large.", "Even numbers need fewer bits.",
                   "2.5 can't be stored exactly.", "It is an old mistake that nobody dares to change."});
}

inline Problem backlog_growth(Random& rng) {
    const int capacity = static_cast<int>(rng.randint(10, 40)) * 100;
    std::vector<int> load;
    for (int i = 0; i < 3; ++i) load.push_back(static_cast<int>(rng.randint(2, 60)) * 100);
    load[static_cast<std::size_t>(rng.below(3))] = capacity + static_cast<int>(rng.randint(1, 20)) * 100;
    double x = 0;
    std::vector<std::string> parts;
    for (const int l : load) {
        x += relu(l - capacity);
        parts.push_back(f("max(0, {} − {}) = {:g}", l, capacity, relu(l - capacity)));
    }
    return {f("Three consumers can process {:,} messages per second each. They receive {:,}, {:,} and {:,} per second. "
              "By how many messages per second does the backlog grow?",
              capacity, load[0], load[1], load[2]),
            x, "",
            f("Spare time of one consumer can't help another one, so every negative number counts as 0:\n{}\nTogether "
              "{:g} per second.",
              join(parts, "\n"), x)};
}

inline Problem slowest_stage(Random& rng) {
    const int disk = static_cast<int>(rng.randint(2, 40)) * 50, cpu = static_cast<int>(rng.randint(2, 40)) * 25,
              gbit = static_cast<int>(rng.randint(1, 10));
    const double net = gbit * 125.0, x = std::min({static_cast<double>(disk), static_cast<double>(cpu), net});
    return {f("A backup reads from a disk at {:,} MB/s, compresses at {:,} MB/s and sends the data over a network of "
              "{} Gbit/s. The data doesn't get smaller. How many MB/s "
              "arrive?",
              disk, cpu, gbit),
            x, "MB/s",
            f("First the same unit: {} Gbit/s = {} × 1,000 / 8 = {:g} MB/s.\nThe slowest stage decides: min({}, {}, "
              "{:g}) = {:g} MB/s. Making another stage faster changes "
              "nothing.",
              gbit, gbit, net, disk, cpu, net, x)};
}

inline Problem less_load_behind_the_cache(Random& rng) {
    const std::vector<std::pair<int, int>> pairs = {{80, 90}, {80, 95}, {90, 95}, {90, 97}, {90, 98}, {92, 98},
                                                    {95, 99}, {96, 98}, {97, 99}, {70, 85}, {60, 90}, {50, 90}};
    const auto [before, after] = rng.choice(pairs);
    const int reads = static_cast<int>(rng.randint(1, 50)) * 10;
    const double x = static_cast<double>(100 - before) / (100 - after);
    return {f("{},000 reads per second go to a cache. Its hit ratio rises from {}% to {}%. How many times smaller does "
              "the load of the database behind it become?",
              reads, before, after),
            x, "times",
            f("Look at the gap to 100%: {}% of the reads missed before, {}% miss now.\n{} / {} = {:.4g}. The number of "
              "reads doesn't matter.",
              100 - before, 100 - after, 100 - before, 100 - after, x)};
}

inline Problem batch_size(Random& rng) {
    // These times divide 1,000 µs, so the answer is a whole number of messages.
    const int fixed = static_cast<int>(rng.randint(1, 20)),
              micro = rng.choice(std::vector<int>{10, 20, 25, 40, 50, 100}),
              share = rng.choice(std::vector<int>{50, 80, 90});
    const double half = fixed * 1000.0 / micro, x = half * share / (100.0 - share);
    return {f("Sending a batch costs {} ms plus {} µs for each message in it. Large batches come close to a highest "
              "possible speed of 1 message per {} µs. Which batch size "
              "reaches {}% of that speed?",
              fixed, micro, micro, share),
            x, "messages",
            f("Speed = b / ({} ms + {} µs · b): saturation, b / (b + k) of the highest speed, with k = {:,} µs / {} µs "
              "= {:.4g}.\nk messages reach one half; {}% needs {:g}·k = "
              "{:.4g}.",
              fixed, micro, fixed * 1000, micro, half, share, share / (100.0 - share), x)};
}

inline Problem two_layers_in_one(Random& rng) {
    const auto some = [&](int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)) * (rng.below(2) ? 1 : -1); };
    const int a = some(2, 9), b = some(1, 9), c = some(2, 9), d = some(1, 20);
    const double x = c * b + d;
    return {f("Layer 1 computes u = {}x {}. Layer 2 computes y = {}u {}. Without a bend between them, one layer y = "
              "A·x + B does the same. What is B?",
              num(a), plus(b), num(c), plus(d)),
            x, "",
            f("Put u into the second line: y = {}·({}x {}) {} = {}x {} {}.\nSo B = {} (and A = {}). Two straight "
              "layers are one straight layer.",
              num(c), num(a), plus(b), plus(d), num(c * a), plus(c * b), plus(d), num(x), num(c * a)),
            exactly(x)};
}

inline Problem with_a_bend(Random& rng) {
    const int a = static_cast<int>(rng.randint(2, 6)), b = static_cast<int>(rng.randint(1, 9)),
              c = static_cast<int>(rng.randint(2, 6)), d = static_cast<int>(rng.randint(1, 9)),
              in = static_cast<int>(rng.randint(-5, 5));
    const double u = a * in - b, y = c * relu(u) + d;
    return {f("Layer 1 computes u = {}x − {}. Then comes a ReLU, max(0, u). Layer 2 multiplies by {} and adds {}. What "
              "comes out for x = {}?",
              a, b, c, d, num(in)),
            y, "",
            f("u = {} · {} − {} = {}\nReLU: max(0, {}) = {:g}\n{} · {:g} + {} = {:g}", a, factor(in), b, num(u), num(u),
              relu(u), c, relu(u), d, y),
            exactly(y)};
}

inline Problem which_bend(Random& rng) {
    const int choice = static_cast<int>(rng.below(4));
    if (choice == 0)
        return choose("A gate decides which share of an old memory is kept. Which function should produce it?",
                      "A share lies between 0 and 1, and that is the range of the sigmoid. tanh could give a negative "
                      "share, ReLU a share of 500%.",
                      {"sigmoid: its output lies between 0 and 1", "tanh: its output lies between −1 and 1",
                       "ReLU: its output is never negative", "none: any number is a share"});
    if (choice == 1)
        return choose(
            "A recurrent network feeds its state back in, hundreds of times. The state should be able to go up and "
            "down and must not explode. Which function fits best between the "
            "steps?",
            "tanh has both signs, is centred at 0 and never leaves the range −1 to 1. The sigmoid is always positive. "
            "ReLU and a straight line can grow without limit in a loop.",
            {"tanh", "sigmoid", "ReLU", "no function"});
    if (choice == 2)
        return choose(
            "Somebody removes the activation functions from a network with 12 layers. What can the network still "
            "compute?",
            "A straight layer after a straight layer is again a straight layer. Merge them one after the other: one is "
            "left.",
            {"Exactly what a network with one layer can compute.", "The same as before, only less exactly.",
             "Nothing: the output is always 0.", "Curves with up to 12 corners."});
    return choose("The input of a tanh grows from 5 to 50. What happens to the output?",
                  "tanh(5) = 0.9999 and tanh(50) = 1.0000. The curve is flat there, so the network can hardly see the "
                  "difference and hardly learns from it.",
                  {"Almost nothing: it is already very close to 1.", "It grows ten times.", "It grows from 0.5 to 1.",
                   "It jumps to infinity."});
}

inline Problem overall_score(Random& rng) {
    const int n1 = static_cast<int>(rng.randint(8, 40)) * 25, n2 = static_cast<int>(rng.randint(1, 6)) * 25,
              p1 = static_cast<int>(rng.randint(3, 12)) * 4, p2 = static_cast<int>(rng.randint(15, 24)) * 4;
    const double x = static_cast<double>(n1 * p1 + n2 * p2) / (n1 + n2);
    return {f("A model answers {}% of {:,} new questions correctly, and {}% of {} questions that were in its training "
              "data. What is its score over all questions?",
              p1, n1, p2, n2),
            x, "%",
            f("Weight each score by its number of questions:\n({} × {} + {} × {}) / ({} + {}) = {:.4g}%\nThe plain "
              "middle, {:g}%, would be wrong: the groups have different sizes.",
              n1, p1, n2, p2, n1, n2, x, (p1 + p2) / 2.0)};
}

inline Problem sliding_window(Random& rng) {
    const int before = static_cast<int>(rng.randint(10, 30)) * 4, now = static_cast<int>(rng.randint(5, 60)),
              second = static_cast<int>(rng.randint(1, 11)) * 5;
    const double x = before * (1 - second / 60.0) + now;
    return {f("A rate limiter counts requests per clock minute. The last minute had {}, this minute has {} so far, and "
              "it is {} seconds old. The limiter estimates the last 60 "
              "seconds and assumes that the requests of the last minute were spread evenly. What is its estimate?",
              before, now, second),
            x, "requests",
            f("{} of the 60 seconds before now still belong to the last minute: a share of {:.4g}.\n{} × {:.4g} + {} = "
              "{:.4g}",
              60 - second, 1 - second / 60.0, before, 1 - second / 60.0, now, x)};
}

inline Problem between_two_entries(Random& rng) {
    const int x0 = static_cast<int>(rng.randint(1, 9)) * 10, tenths = static_cast<int>(rng.randint(1, 9)),
              y0 = static_cast<int>(rng.randint(5, 40)), rise = static_cast<int>(rng.randint(1, 8)) * 5;
    const double x = mix(y0, y0 + rise, tenths / 10.0);
    return {f("A table has the entries {} → {} and {} → {}. What do you read at {} if you interpolate linearly?", x0,
              y0, x0 + 10, y0 + rise, x0 + tenths),
            x, "",
            f("{} is {}/10 of the way from {} to {}, so take {}/10 of the way from {} to {}:\n{} + {:.1f} × {} = {:g}",
              x0 + tenths, tenths, x0, x0 + 10, tenths, y0, y0 + rise, y0, tenths / 10.0, rise, x),
            0.005};
}

inline Problem which_shape(Random& rng) {
    struct Case {
        std::string sentence, right, ends;
    };
    static const std::vector<Case> cases = {
        {"The answer comes after 4 round trips and 15 ms of work on the server. How does the time depend on the "
         "round-trip time?",
         "straight line",
         "Small end: 15 ms, the fixed part. Large end: it grows for ever, 4 ms for each ms of the round trip."},
        {"A tariff has a basic fee and then a price per GB. How does the bill depend on the GB?", "straight line",
         "Small end: the basic fee. Large end: it grows for ever at the same pace."},
        {"10 billion rows are split evenly over n shards. How does the size of a shard depend on n?",
         "inverse proportion", "Small end: one shard holds everything. Large end: close to 0, but never 0."},
        {"Access tokens live for t seconds and are then renewed. How does the number of renewals per second depend on "
         "t?",
         "inverse proportion", "Small end: it explodes. Large end: close to 0, but a stolen token lives long."},
        {"Every server of a fleet keeps a connection to every other server. How does the number of connections depend "
         "on the number of servers?",
         "square", "Small end: almost nothing. Large end: ten times the servers, a hundred times the connections."},
        {"An export reads page after page, and every page skips all earlier rows again. How does the work depend on "
         "the number of rows?",
         "square", "Small end: harmless in the demo. Large end: ten times the rows, a hundred times the work."},
        {"Memory is handed out in blocks of 16 tokens. How does the number of blocks depend on the number of tokens?",
         "staircase", "Small end: 1 block, even for one token. Large end: it climbs in jumps of one."},
        {"A database node serves 5,000 reads per second, and you can only buy whole nodes. How does the number of "
         "nodes depend on the reads per second?",
         "staircase", "Small end: 1 node, even for one read. Large end: it climbs in jumps of one."},
        {"Larger batches are faster, until the network card is full. How does the throughput depend on the batch size?",
         "minimum of two lines", "Small end: a line. Large end: flat, the network card decides."},
        {"Repeated words count, but the twentieth hardly more than the tenth. How does the credit depend on the number "
         "of occurrences?",
         "saturation, x/(x + k)", "Small end: almost a line. Large end: flat below a ceiling."},
        {"All reads that miss the cache go to the database. How many times more reads would it get without the cache, "
         "depending on the hit ratio?",
         "blow-up, 1/(1 − x)",
         "Small end: 1, the cache does nothing. Large end: it explodes as the hit ratio goes to 100%."},
        {"A server is busy for a share x of the time, and requests arrive at random. How does the response time depend "
         "on x?",
         "blow-up, 1/(1 − x)", "Small end: the pure service time. Large end: it explodes as x goes to 100%."},
        {"A model turns a score, any number from very negative to very positive, into a probability. How does the "
         "probability depend on the score?",
         "S-curve", "Small end: flat at 0. Large end: flat at 1."},
        {"A share t of the traffic goes to the new version, the rest to the old one. How does the average latency "
         "depend on t?",
         "weighted average of two values",
         "At t = 0 it is the old latency, at t = 1 the new one, and it never lies outside of the two."},
    };
    const Case& c = rng.choice(cases);
    // Two pairs look so alike that offering both would not be fair.
    const auto alike = [](const std::string& a, const std::string& b) {
        return (a.starts_with("minimum") && b.starts_with("saturation")) ||
               (a.starts_with("straight") && b.starts_with("weighted"));
    };
    std::vector<std::string> choices = {c.right}, others;
    for (const Case& o : cases)
        if (o.right != c.right && !alike(o.right, c.right) && !alike(c.right, o.right) &&
            std::find(others.begin(), others.end(), o.right) == others.end())
            others.push_back(o.right);
    rng.shuffle(others);
    choices.insert(choices.end(), others.begin(), others.begin() + 3);
    return choose(c.sentence, c.ends, choices);
}

inline std::vector<review::Kind> problems() {
    return {{"functions#the-shapes-at-a-glance", "which-shape", which_shape},
            {"functions#what-a-function-is", "undo-a-chain", undo_a_chain},
            {"functions#what-a-function-is", "is-it-a-function", is_it_a_function},
            {"functions#straight-lines", "line-from-two-points", line_from_two_points},
            {"functions#straight-lines", "fits-in-the-limit", fits_in_the_limit},
            {"functions#inverse-proportion", "fewer-servers", fewer_servers},
            {"functions#inverse-proportion", "catch-up", catch_up},
            {"functions#inverse-proportion", "four-times-for-half", four_times_for_half},
            {"functions#quadratic-and-power-law-growth", "longer-context", longer_context},
            {"functions#quadratic-and-power-law-growth", "find-the-exponent", find_the_exponent},
            {"functions#floor-ceiling-and-rounding", "waves-of-work", waves_of_work},
            {"functions#floor-ceiling-and-rounding", "survive-a-zone", survive_a_zone},
            {"functions#floor-ceiling-and-rounding", "rounding-in-cpp", rounding_in_cpp},
            {"functions#minimum-maximum-and-clamping", "backlog-growth", backlog_growth},
            {"functions#minimum-maximum-and-clamping", "slowest-stage", slowest_stage},
            {"functions#curves-that-saturate-or-blow-up", "less-load-behind-the-cache", less_load_behind_the_cache},
            {"functions#curves-that-saturate-or-blow-up", "batch-size", batch_size},
            {"functions#s-curves-and-non-linearity", "two-layers-in-one", two_layers_in_one},
            {"functions#s-curves-and-non-linearity", "with-a-bend", with_a_bend},
            {"functions#s-curves-and-non-linearity", "which-bend", which_bend},
            {"functions#weighted-averages-and-interpolation", "overall-score", overall_score},
            {"functions#weighted-averages-and-interpolation", "sliding-window", sliding_window},
            {"functions#weighted-averages-and-interpolation", "between-two-entries", between_two_entries}};
}

}  // namespace functions
