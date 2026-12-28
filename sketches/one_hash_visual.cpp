/// One hash function, five tricks: watch each of them with real names, one step at a time.
///
///   step 1  a hash is a die that remembers: every name gets a spot between 0 and 1
///   step 2  buckets: find a name without looking at the others
///   step 3  a ring: add a server and almost nobody moves
///   step 4  a Bloom filter: "certainly not" or "maybe"
///   step 5  the smallest hash counts how many different visitors came
///   step 6  the smallest hash of two sets tells how similar they are
///
///     ./run sketches/one_hash_visual                   (press Enter to go to the next step)
///     ./run sketches/one_hash_visual --hashes 1        a Bloom filter that tests too little
///     ./run sketches/one_hash_visual --hashes 12       a Bloom filter that is too full
#include <set>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "sketches/tiny.hpp"

using namespace sketches;
using Names = std::vector<std::string>;

namespace {

constexpr int WIDTH = 60;  // characters for the line from 0 to 1
const Names FIRST = {"ana", "ben", "cleo", "dan", "eva", "finn", "gita", "hugo"};

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// The line from 0 to 1 with a mark at each of the given spots.
std::string line_with(const std::vector<std::pair<double, std::string>>& marks, const std::string& background = "·") {
    std::vector<std::string> cells(WIDTH, background);
    for (const auto& [u, mark] : marks) cells[static_cast<std::size_t>(bucket(u, WIDTH))] = mark;
    return "|" + join(cells, "") + "|";
}

void step_die() {
    print("STEP 1: a hash function is a die that remembers.\n");
    print("  It turns a name into a number between 0 and 1. The number looks random,");
    print("  but the same name gets the same number every time, on every computer.\n");
    for (const std::string& n : FIRST) print("  {:<5s} {:.3f}  {}", n, spot(n), line_with({{spot(n), green("●")}}));
    print("  {:<5s} {:.3f}  {}  {}", "ana", spot("ana"), line_with({{spot("ana"), green("●")}}),
          bold("the same spot again"));
    print("\n  Another seed is another die. With seed 1 ana gets {:.3f} and ben {:.3f}.", spot("ana", 1),
          spot("ben", 1));
}

void step_buckets() {
    print("STEP 2: cut the line into 8 equal pieces, the buckets. Each name goes where its number falls.\n");
    std::vector<Names> held(8);
    for (const std::string& n : FIRST) held[static_cast<std::size_t>(bucket(spot(n), 8))].push_back(n);
    for (std::size_t b = 0; b < held.size(); ++b)
        print("  bucket {}   {}", b, held[b].empty() ? dim("empty") : join(held[b], ", "));
    const double u = spot("zoe");
    print("\n  Is zoe in the table? Her number is {:.3f}, and 8 × {:.3f} = {:.2f}, so look into bucket {} only.", u, u,
          8 * u, bucket(u, 8));
    print("  There is just {}. So the answer is no, after {} instead of eight.",
          held[static_cast<std::size_t>(bucket(u, 8))][0], green("one comparison"));
    print("  Some buckets are empty and some hold two names, but 8 names in 8 buckets are always");
    print("  1 name per bucket on average. That is why a lookup takes about one step.");
}

void step_ring() {
    print("STEP 3: servers own points on the same line. A name belongs to the next server on its right.");
    print("        After the last server the line starts again at 0: it is a ring.\n");
    const std::map<double, std::string> three = {{0.20, "A"}, {0.50, "B"}, {0.80, "C"}};
    std::map<double, std::string> four = three;
    four[0.65] = "D";
    const auto owner = [](const std::map<double, std::string>& servers, double u) {
        const auto next = servers.lower_bound(u);
        return next == servers.end() ? servers.begin()->second : next->second;
    };
    const auto show = [&](const std::map<double, std::string>& servers) {
        std::vector<std::pair<double, std::string>> marks;
        for (const std::string& n : FIRST) marks.emplace_back(spot(n), "●");
        for (const auto& [at, name] : servers) marks.emplace_back(at, name == "D" ? red(name) : bold(name));
        return line_with(marks);
    };
    print("  three servers  {}", show(three));
    print("  D joins        {}\n", show(four));
    int moved = 0;
    for (const std::string& n : FIRST) {
        const std::string before = owner(three, spot(n)), after = owner(four, spot(n));
        moved += before != after;
        print("  {:<5s} {:.3f}  {} → {}  {}", n, spot(n), before, after, before == after ? "" : red("moves"));
    }
    print("\n  {} of 8 names moved, and only to the new server. The others did not notice.", moved);
    int stay = 0;
    for (int h = 0; h < 12; ++h) stay += h % 3 == h % 4;
    print("  With \"hash number mod 3\" → \"mod 4\" only {} of 12 numbers keep their server.", stay);
}

void step_bloom(int bits, int hashes, int keys) {
    print("STEP 4: a Bloom filter with {} bits. Each name sets {} of them.\n", bits, hashes);
    std::vector<u64> seeds;
    for (int s = 1; s <= hashes; ++s) seeds.push_back(static_cast<u64>(s));
    Bloom filter(bits, seeds);
    const auto drawn = [&] {
        std::string s;
        for (const bool b : filter.bits) s += b ? green("█") : dim("·");
        return s;
    };
    for (int i = 0; i < keys; ++i) {
        const std::string name =
            i < static_cast<int>(FIRST.size()) ? FIRST[static_cast<std::size_t>(i)] : f("member {}", i + 1);
        filter.add(name);
        if (i < 4 || i == keys - 1)
            print("  add {:<10s} {}", name, drawn());
        else if (i == 4)
            print("  ...");
    }
    const double ones = filter.share_of_ones();
    print("\n  {:.0%} of the bits are 1 now.", ones);
    print("  A name that was added finds all its bits set: the filter never forgets anybody.");
    int maybe = 0;
    const int strangers = 20000;
    for (int i = 0; i < strangers; ++i) maybe += filter.maybe(f("stranger {}", i));
    const std::string chance = green(f("{:.1%}", std::pow(ones, hashes)));
    if (hashes == 1)
        print("  A stranger gets one random bit. It is 1 with probability {}.", chance);
    else
        print("  A stranger gets {} random bits. All of them are 1 with probability {:.2f}^{} = {}.", hashes, ones,
              hashes, chance);
    print("  Test: {:,} strangers asked, {} got a wrong \"maybe\".", strangers,
          bold(f("{:.1%}", static_cast<double>(maybe) / strangers)));
    print("  Formula for {} keys: (1 − e^(−{}·{}/{}))^{} = {:.1%}", keys, hashes, keys, bits, hashes,
          std::pow(1 - std::exp(-static_cast<double>(hashes * keys) / bits), hashes));
    print("  Best number of hashes for {:.1f} bits per key: {:.1f} × ln 2 = {:.1f}. Try --hashes 1 and --hashes 12.",
          static_cast<double>(bits) / keys, static_cast<double>(bits) / keys,
          static_cast<double>(bits) / keys * std::log(2));
}

/// The first 24 binary digits of u, with the leading zeros in green.
std::string in_binary(double u) {
    std::string s;
    bool leading = true;
    for (int i = 0; i < 24; ++i) {
        u *= 2;
        const bool one = u >= 1;
        if (one) {
            u -= 1;
            leading = false;
        }
        s += one ? "1" : leading ? green("0") : "0";
    }
    return "0." + s;
}

void step_smallest() {
    print("STEP 5: visitors arrive. Remember only the smallest number you have seen.\n");
    print("  {:>10s}  {:>12s}  {:<28s} {:>12s}", "visitors", "smallest", "in binary", "1 / smallest");
    double least = 1;
    i64 next = 1;
    for (i64 v = 1; v <= 1 << 20; ++v) {
        least = std::min(least, spot(static_cast<u64>(v)));
        if (v != next) continue;
        print("  {:>10,}  {:>12.8f}  {} {:>13,.0f}", v, least, in_binary(least), 1 / least);
        next *= 4;
    }
    print("\n  n random numbers between 0 and 1 have a smallest one of about 1/n.");
    print("  So the leading zeros count the visitors: 10 zeros mean about 2^10 = 1,024 of them.");
    double again = least;
    for (i64 v = 1; v <= 1 << 20; ++v) again = std::min(again, spot(static_cast<u64>(v)));
    print("  All of them come a second time: the smallest number is {}. Old visitors bring old",
          again == least ? bold("still the same") : red("another one"));
    print("  numbers, so only DIFFERENT visitors count. (One smallest number is a bad estimate:");
    print("  HyperLogLog averages thousands of them. See ./run sketches/count_distinct.)");
}

void step_similar() {
    print("STEP 6: two texts, as sets of words. Which word has the smallest number?\n");
    const std::set<std::string> a = {"the", "cat", "sat", "on", "mat"}, b = {"the", "cat", "sat", "on", "sofa"};
    print("  A = the cat sat on the mat        B = the cat sat on the sofa");
    print("  4 words in both, 6 different words in total: similarity 4/6 = {:.2f}\n", 4.0 / 6);
    const auto first_word = [](const std::set<std::string>& s, u64 seed) {
        return *std::min_element(s.begin(), s.end(),
                                 [&](const auto& x, const auto& y) { return spot(x, seed) < spot(y, seed); });
    };
    for (u64 seed = 1; seed <= 6; ++seed) {
        const std::string x = first_word(a, seed), y = first_word(b, seed);
        print("  hash function {}   smallest in A: {:<5s} smallest in B: {:<5s} {}", seed, x, y,
              x == y ? green("equal") : red("different"));
    }
    int equal = 0;
    for (u64 seed = 1; seed <= 1000; ++seed) equal += min_hash(a, seed) == min_hash(b, seed);
    print("\n  1,000 hash functions: equal in {} of all cases.", bold(f("{:.1%}", equal / 1000.0)));
    print("  Each of the 6 words is equally likely to have the smallest number. If it is one of the 4");
    print("  common words, both texts find the same one. So P(equal) = 4/6 = the similarity.");
    print(
        "\nNow read \"Similar sets and vectors: MinHash and LSH\" in sketches/README.md again and explain it to "
        "someone.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "One hash function, five tricks: buckets, rings, filters, counting, similarity.");
    const i64 bits = args.integer("--bits", 64, "size of the Bloom filter in step 4");
    const i64 hashes = args.integer("--hashes", 3, "hash functions of the Bloom filter");
    const i64 keys = args.integer("--keys", 16, "names added to the Bloom filter");
    args.done();
    if (bits < 1 || bits > 200 || hashes < 1 || hashes > 100 || keys < 1 || keys > 100000) {
        eprint("Use 1 to 200 bits, 1 to 100 hash functions and 1 to 100,000 keys.");
        return 2;
    }
    step_die();
    next_step();
    step_buckets();
    next_step();
    step_ring();
    next_step();
    step_bloom(static_cast<int>(bits), static_cast<int>(hashes), static_cast<int>(keys));
    next_step();
    step_smallest();
    next_step();
    step_similar();
}
