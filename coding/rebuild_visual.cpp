/// Two numbers, four disks, and any two disks may die. Follow this small problem from a line on paper to
/// the Reed-Solomon code of a storage system, one step at a time. Before each answer you can guess.
///
///   step 1  ordinary numbers: two points fix a line
///   step 2  remainders modulo 7: the same, but no number gets too big
///   step 3  remainders modulo 8, a tiny byte: suddenly two lines fit
///   step 4  keep the bits and change what "times" means
///   step 5  real bytes: shift, XOR, and a list of powers
///   step 6  a text on six disks: lose any two
///   step 7  a disk that lies is worse than a disk that is gone
///   step 8  the same curve can hide a secret
///
///     ./run coding/rebuild_visual                 (press Enter to go on)
///     ./run coding/rebuild_visual --data 2 6 --message "any text you like" --lose 0 5
#include "coding/codes.hpp"
#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"

using namespace lab;
using namespace coding;

namespace {

void guess(const std::string& question) {
    print("\n  {} {}", bold("Guess:"), question);
    pause("  [Enter] show me ");
    print();
}

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 88));
}

/// "  label          3     6     9    12": one line of a table; the disks in `lost` show a red cross.
void row(const std::string& label, const std::vector<int>& values, const std::vector<int>& lost = {},
         const std::vector<int>& rebuilt = {}) {
    std::string line = "    " + ljust(label, 14);
    const auto has = [](const std::vector<int>& v, int i) { return std::find(v.begin(), v.end(), i) != v.end(); };
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
        const std::string number = f("{:>6d}", values[static_cast<std::size_t>(i)]);
        line += has(lost, i) ? red("     ✗") : has(rebuilt, i) ? green(number) : number;
    }
    print("{}", line);
}

std::vector<int> line_heights(const Modulo& f, int start, int climb, int n) {
    std::vector<int> y;
    for (int x = 0; x < n; ++x) y.push_back(f.add(start, f.mul(climb, x)));
    return y;
}

/// "4 - 6 = -2, that is 6 modulo 8"
std::string difference(int to, int from, int m) {
    const std::string plain = f("{} - {} = {}", to, from, to - from);
    return to >= from ? plain : plain + f(", that is {} modulo {}", to - from + m, m);
}

/// All products t * s for s = 0, 1, ...: here you can read off a quotient.
void products(int m, int t, int wanted) {
    std::vector<int> s(static_cast<std::size_t>(m)), product;
    std::iota(s.begin(), s.end(), 0);
    std::vector<int> hits;
    for (const int x : s) {
        product.push_back(t * x % m);
        if (product.back() == wanted) hits.push_back(x);
    }
    row("s", s, {}, hits);
    row(f("{} · s", t), product, {}, hits);
}

// ---------------------------------------------------------------- steps 1 to 3: a line in three worlds

void ordinary(int a, int b) {
    const int climb = b - a;
    const std::vector<int> disks = {0, 1, 2, 3}, y = {a, b, a + 2 * climb, a + 3 * climb};
    print("STEP 1: two numbers, four disks. Any two disks may die, and both numbers must survive.\n");
    print("  Read the numbers {} and {} as the heights of a line at x = 0 and x = 1. It climbs {} per step.", a, b,
          climb);
    print("  Two more points of this line go to two more disks:\n");
    row("disk x", disks);
    row("height", y);
    print("\n  Now disks 1 and 2 die:\n");
    row("disk x", disks);
    row("height", y, {1, 2});
    guess("are the two points that are left enough to get everything back?");
    print("  From x = 0 to x = 3 the line climbs {} - {} = {}. That is {} / 3 = {} per step:\n", y[3], a, 3 * climb,
          3 * climb, climb);
    row("height", y, {}, {1, 2});
    print("\n  {}, whichever two points are left. So any two disks are enough.", green("Two points fix a line"));
}

void modulo_7(int a, int b) {
    const Modulo m{7};
    const int climb = m.sub(b, a);
    const std::vector<int> disks = {0, 1, 2, 3}, y = line_heights(m, a, climb, 4);
    print("STEP 2: a disk stores bytes, the numbers 0 to 255. A line does not care about that:\n");
    row("disk x", disks);
    row("height", {200, 10, -180, -370});
    print("\n  So we keep only the remainders of a division. First a small one: remainders modulo 7. There are");
    print("  just seven numbers, 0 to 6, and after 6 comes 0 again. The line of step 1 becomes:\n");
    row("disk x", disks);
    row("height", {a, b, a + 2 * (b - a), a + 3 * (b - a)});
    row("modulo 7", y);
    print("\n  Disks 1 and 2 die again, {} and {} are left.", y[0], y[3]);
    const int rise = m.sub(y[3], y[0]);
    print("  The line climbs {}, in 3 steps.", difference(y[3], y[0], 7));
    guess(f("how much is \"{} divided by 3\" if there are only the numbers 0 to 6?", rise));
    print("  Dividing means: find the number s with 3 · s = {}. Try all seven:\n", rise);
    products(7, 3, rise);
    print("\n  Exactly one fits: s = {}. So the line climbs {} per step, and everything is back:\n",
          green(std::to_string(m.div(rise, 3))), m.div(rise, 3));
    row("modulo 7", y, {}, {1, 2});
}

void modulo_8(int a, int b) {
    const Modulo m{8};
    const int climb = m.sub(b, a);
    const std::vector<int> disks = {0, 1, 2, 3}, y = line_heights(m, a, climb, 4);
    print("STEP 3: computers prefer powers of 2. Take remainders modulo 8, that is a tiny byte with 3 bits.\n");
    row("disk x", disks);
    row("modulo 8", y);
    print("\n  This time disks 0 and 2 die:\n");
    row("modulo 8", y, {0, 2});
    const int rise = m.sub(y[3], y[1]);
    guess("two points are left, as before. Is that enough?");
    print("  From x = 1 to x = 3 the line climbs {}, in 2 steps. Find s with 2 · s = {}:\n", difference(y[3], y[1], 8),
          rise);
    products(8, 2, rise);
    print("\n  {} The two lines are:\n", red("Two answers!"));
    for (const int s : m.quotients(rise, 2)) row(f("s = {}", s), line_heights(m, m.sub(y[1], s), s, 4), {}, {1, 3});
    print("\n  Both go through the two points that are left, and nobody knows which one was stored. The data");
    print("  is lost. The reason is 2 · 4 = 8 = 0: add 4 to s, and 2 · s does not notice it.");
    print("  Bytes in C++ (uint8_t) have the same hole: 2 · 128 = 256 = 0.");
}

// ---------------------------------------------------------------- steps 4 and 5: another "times"

void new_times() {
    print("STEP 4: keep the 3 bits, but change what \"plus\" and \"times\" mean.\n");
    print("  plus   is XOR:              6 + 3 = 110 ⊕ 011 = 101 = 5, and nothing is ever carried");
    print("  times  is shift and XOR:    3 = 2 ⊕ 1, so 6 · 3 = (6 · 2) ⊕ (6 · 1) = 1100 ⊕ 0110 = 1010");
    print("         4 bits are too many: take away 1011, again with XOR:   1010 ⊕ 1011 = 0001");
    print("  So 6 · 3 = {}. In this world, 3 is \"one divided by 6\".", green("1"));
    guess("in the table of the old times, the rows of 2, 4 and 6 contain zeros. And in the new one?");
    print("            old: modulo 8                          new: shift, XOR, take away 1011\n");
    std::string head = "       ·  ";
    for (int b = 1; b < 8; ++b) head += f("{:>3d}", b);
    print("{}         {}", dim(head), dim(head));
    for (int a = 1; a < 8; ++a) {
        std::string left = dim(f("      {:>2d}  ", a)), right = left;
        for (int b = 1; b < 8; ++b) {
            const int old = a * b % 8, fresh = TINY.mul(a, b);
            left += old == 0 ? red(f("{:>3d}", old)) : old == 1 ? green(f("{:>3d}", old)) : f("{:>3d}", old);
            right += fresh == 1 ? green(f("{:>3d}", fresh)) : f("{:>3d}", fresh);
        }
        print("{}         {}", left, right);
    }
    print("\n  Every row of the new table contains every number exactly once. So \"which s gives a · s = c\" always");
    print("  has exactly one answer: {}.", green("in this world you can divide"));
}

void bytes() {
    const int a = 200, twice = BYTES.mul(2, a);
    print("STEP 5: the same with 8 bits. The number to take away is 1 0001 1101, in hexadecimal 0x11D.\n");
    print("    200         =    1100 1000");
    print("    200 · 2     =  1 1001 0000     nine bits are too many: ⊕ 1 0001 1101");
    print("                =    1000 1101  =  {}", twice);
    print("    200 · 3     =  {} ⊕ 200  =  {}     because 3 = 2 ⊕ 1", twice, BYTES.mul(3, a));
    print("    128 · 2     =  1 0000 0000 ⊕ 1 0001 1101  =  {}, not 0 any more", BYTES.mul(2, 128));
    guess("start with 1 and multiply by 2 again and again. How many different bytes do you meet?");
    std::string list = "   ";
    for (std::size_t i = 0; i < 16; ++i) list += f(" {}", FAST.power[i]);
    print("{} ...", list);
    print("\n  After {} steps you are back at 1, and you have met {} except 0 exactly once.", order(BYTES, 2),
          green("every byte"));
    print("  So every byte is a power of 2, and to multiply you add the exponents, as with logarithms:\n");
    const int sum = FAST.exponent(71) + FAST.exponent(69);
    print("    71 = 2^{}   69 = 2^{}   {} + {} = {} = 255 + {}   71 · 69 = 2^{} = {}", FAST.exponent(71),
          FAST.exponent(69), FAST.exponent(71), FAST.exponent(69), sum, sum - 255, sum - 255, FAST.mul(71, 69));
    print("\n  With one table for the exponents and one for the powers, a product costs three look-ups and one");
    print("  addition.");
}

// ---------------------------------------------------------------- step 6: Reed-Solomon

std::string as_text(const std::vector<int>& shard) {
    std::string s;
    for (const int c : shard) s += c >= 32 && c < 127 ? std::string(1, static_cast<char>(c)) : "·";
    return s;
}

void shard_line(int x, int k, const std::vector<int>& shard, bool lost, bool rebuilt) {
    std::string numbers;
    for (std::size_t i = 0; i < std::min<std::size_t>(shard.size(), 8); ++i) numbers += f("{:>5d}", shard[i]);
    if (shard.size() > 8) numbers += " ...";
    const std::string line = f("    x = {}   {}", x, numbers) + (x < k ? "   " + as_text(shard) : "");
    print("{}", lost ? red(f("    x = {}       ✗", x)) : rebuilt ? green(line) : line);
}

void reed_solomon(const std::string& message, const std::vector<int>& lost) {
    const int k = 4, n = 6;
    std::vector<std::vector<int>> shards = cut(message, k);
    print("STEP 6: a text on six disks. Any two disks may die.\n");
    print("  Cut the text into {} pieces (shards), one per row:\n", k);
    for (int x = 0; x < k; ++x) shard_line(x, k, shards[static_cast<std::size_t>(x)], false, false);
    print("\n  Look at one column. It is {} points, and {} points fix one curve c0 + c1·x + c2·x² + c3·x³.", k, k);
    print("  Its heights at x = 4 and x = 5 go to two more disks. Every column has its own curve:\n");
    const std::vector<int> data_places = {0, 1, 2, 3};
    const auto column = [&](const std::vector<int>& places, std::size_t c) {
        std::vector<int> y;
        for (const int x : places) y.push_back(shards[static_cast<std::size_t>(x)][c]);
        return y;
    };
    for (int x = k; x < n; ++x) {
        std::vector<int> shard;
        const std::vector<int> w = weights(FAST, data_places, x);
        for (std::size_t c = 0; c < shards[0].size(); ++c)
            shard.push_back(weighted_sum(FAST, w, column(data_places, c)));
        shards.push_back(shard);
    }
    for (int x = k; x < n; ++x) shard_line(x, k, shards[static_cast<std::size_t>(x)], false, false);
    const auto is_lost = [&](int x) { return std::find(lost.begin(), lost.end(), x) != lost.end(); };
    print("\n  Now disks {} and {} die:\n", lost[0], lost[1]);
    std::vector<int> left;
    for (int x = 0; x < n; ++x) {
        shard_line(x, k, shards[static_cast<std::size_t>(x)], is_lost(x), false);
        if (!is_lost(x)) left.push_back(x);
    }
    guess("four points are left in every column. What do you have to calculate?");
    for (const int x : lost) {
        const std::vector<int> w = weights(FAST, left, x), y = column(left, 0);
        std::vector<std::string> terms;
        for (std::size_t i = 0; i < w.size(); ++i) terms.push_back(f("{} · {}", w[i], y[i]));
        print("  The height at x = {} is a fixed mix of the four that are left. First column:", x);
        print("    {}  =  {}", join(terms, " ⊕ "), green(std::to_string(weighted_sum(FAST, w, y))));
        std::vector<int> rebuilt;
        for (std::size_t c = 0; c < shards[0].size(); ++c) rebuilt.push_back(weighted_sum(FAST, w, column(left, c)));
        print("  The factors {} stay the same for all columns:",
              join({f("{}", w[0]), f("{}", w[1]), f("{}", w[2]), f("{}", w[3])}, ", "));
        shard_line(x, k, rebuilt, false, true);
        print();
    }
    print("  6 disks for the data of 4: 1.5 bytes on disk per byte. Three copies also survive two losses,");
    print("  but they cost 3 bytes per byte.\n");
    const int p0 = shards[4][0], p1 = shards[5][0];
    print("  (system-design/blob_storage stores {} and {} in the first column, not {} and {}: the same numbers",
          FAST.div(p0, 108), FAST.div(p1, 108), p0, p1);
    print("  without the fixed factor 108. The README explains why such a factor changes nothing.)");
}

// ---------------------------------------------------------------- step 7: errors

void a_disk_that_lies() {
    const std::vector<int> places = {0, 1, 2, 3}, truth = {69, 101, 5, 37};
    std::vector<int> read = truth;
    read[2] = 44;
    print("STEP 7: two bytes on four disks, 69 and 101 and two more points of their line. Disk 2 returns 44");
    print("  instead of 5, without any error message.\n");
    row("disk x", places);
    row("stored", truth);
    row("read", read);
    guess("can you find out which disk is wrong? You only see the last row.");
    print("  Draw a line through every pair of disks. How many of the four disks lie on it?\n");
    for (const auto& pair : choices(4, 2)) {
        std::vector<int> y;
        int agree = 0;
        const std::vector<int> heights = {read[static_cast<std::size_t>(pair[0])],
                                          read[static_cast<std::size_t>(pair[1])]};
        for (const int x : places) {
            y.push_back(height(FAST, pair, heights, x));
            agree += y.back() == read[static_cast<std::size_t>(x)];
        }
        print("    disks {} and {}:  line {:>3d} {:>3d} {:>3d} {:>3d}   {}", pair[0], pair[1], y[0], y[1], y[2], y[3],
              agree == 3 ? green("3 disks agree") : "2 disks agree");
    }
    print("\n  Only one line has three disks on it: 69 101 5 37. So disk 2 is wrong, and 5 is right.");
    print("  With two wrong disks this fails, because then every line may have only two disks on it. If a");
    print("  checksum tells you WHICH disks are bad, two bad disks are no problem: ignore them and draw the");
    print("  line through the other two. One wrong disk that nobody knows costs as much as two lost disks.");
}

// ---------------------------------------------------------------- step 8: a secret

void a_secret(int secret) {
    const Modulo m{7};
    const int climb = 3;
    const std::vector<int> y = line_heights(m, secret, climb, 4);
    print("STEP 8: a key for three people. Any two of them can open the safe, one alone can't. (Modulo 7 again.)\n");
    print("  The secret is {}: the height at x = 0. The climb is chosen by chance from 0 to 6, here {}. Everybody",
          secret, climb);
    print("  gets one point:  Ana (x = 1) gets {}   Ben (x = 2) gets {}   Cem (x = 3) gets {}", y[1], y[2], y[3]);
    guess(f("what does Ana know about the secret, now that she has the {}?", y[1]));
    print("  She tries every secret:\n");
    for (int s = 0; s < 7; ++s) {
        print("    secret {}  →  the climb is {}{}", s, difference(y[1], s, 7),
              s == secret ? green("   (the truth)") : "");
    }
    print("\n  All seven secrets are still possible, each with exactly one climb. She knows {}.", green("nothing"));
    print("  When Ben adds his point, two points fix the line, and with it the height at x = 0.");
    print("  With bytes instead of 0 to 6 you can share a real key, one byte after the other.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "From a line through two points to Reed-Solomon codes.");
    const std::vector<i64> data = args.integers("--data", {3, 6}, "steps 1 to 3: the two numbers (0 to 6)");
    const std::string message = args.str("--message", "Erasure codes save $$$!", "step 6: the text to store");
    const std::vector<i64> lose = args.integers("--lose", {1, 4}, "step 6: the two disks that die (0 to 5)");
    args.done();
    const auto between = [](const std::vector<i64>& v, i64 lo, i64 hi) {
        return v.size() == 2 && std::min(v[0], v[1]) >= lo && std::max(v[0], v[1]) <= hi;
    };
    if (!between(data, 0, 6) || !between(lose, 0, 5) || lose[0] == lose[1] || message.empty()) {
        eprint("need two data numbers from 0 to 6, two different disks from 0 to 5, and a text");
        return 2;
    }
    const int a = static_cast<int>(data[0]), b = static_cast<int>(data[1]);
    std::vector<int> lost = {static_cast<int>(lose[0]), static_cast<int>(lose[1])};
    std::sort(lost.begin(), lost.end());
    ordinary(a, b);
    next_step();
    modulo_7(a, b);
    next_step();
    modulo_8(a, b);
    next_step();
    new_times();
    next_step();
    bytes();
    next_step();
    reed_solomon(message, lost);
    next_step();
    a_disk_that_lies();
    next_step();
    a_secret(a);
    print("\nNow read \"Reed-Solomon: any k of n\" in coding/README.md and explain to somebody why any four of the");
    print("six disks are enough.");
}
