/// Walk around a clock, one step at a time, until you arrive at the secret keys of the internet.
///
///   step 1  division with remainder is a walk around a clock
///   step 2  hash % n puts keys on servers; add one server and watch the keys move
///   step 3  why so few stay: two clocks that run together
///   step 4  jump around the clock: which jumps visit every hour?
///   step 5  multiply instead of adding: the hours are shuffled (Fermat's little theorem)
///   step 6  two people agree on a secret while everybody listens (Diffie-Hellman)
///   step 7  a lock that needs one key to close and another one to open (RSA)
///
///     ./run number_theory/clock_visual                 (press Enter to go to the next step)
///     ./run number_theory/clock_visual --servers 4 --message 9
#include <algorithm>

#include "common/args.hpp"
#include "common/term.hpp"
#include "common/text.hpp"
#include "number_theory/integers.hpp"

using namespace lab;
using namespace number_theory;

namespace {

void next_step() {
    pause("\n  [Enter] next step ");
    print("\n{}\n", repeat("=", 78));
}

/// Each server gets its own colour, so that a moving key is easy to see.
std::string server(i64 n) {
    static const std::vector<std::string (*)(std::string_view)> paint = {cyan, yellow, green, magenta, blue, red};
    return paint[static_cast<std::size_t>(n) % paint.size()]("server " + std::to_string(n));
}

/// "3 6 2 5 1 4": the numbers of a list with spaces between them.
std::string row(const std::vector<i64>& v) {
    std::vector<std::string> s;
    for (const i64 x : v) s.push_back(std::to_string(x));
    return join(s, " ");
}

void division() {
    print("STEP 1: walk 17 steps around a clock with 5 hours.\n");
    std::string steps = "  steps  ", hours = "  hour   ";
    for (int i = 0; i <= 17; ++i) {
        if (i > 0 && i % 5 == 0) {
            steps += "│";
            hours += "│";
        }
        steps += f("{:>3d}", i);
        hours += i == 17 ? green(f("{:>3d}", i % 5)) : f("{:>3d}", i % 5);
    }
    print("{}\n{}\n", steps, hours);
    print("  You pass 3 full rounds and stop at hour 2:  17 = 3 · 5 + {}.", green("2"));
    print("  3 is the quotient (17 / 5 in C++) and 2 is the remainder (17 % 5, \"17 modulo 5\").");
    print("  A remainder forgets how many rounds you walked. 2, 7, 12 and 17 all stop at the same hour.");
}

void servers(i64 n) {
    print("STEP 2: {} servers. A key with the hash value h lives on server h % {}.\n", n, n);
    print("  Now you add one server and write h % {}. The new server should take over a share of", n + 1);
    print("  1/{} of the keys. Guess first: how many of the first {} hash values change their server?", n + 1,
          n * (n + 1));
    pause("\n  [Enter] show me ");
    print("\n  {:>4s}   {:<10s}   {:<10s}", "h", f("h % {}", n), f("h % {}", n + 1));
    for (i64 h = 0; h < n * (n + 1); ++h)
        print("  {:>4d}   {}  →  {}   {}", h, server(h % n), server(h % (n + 1)),
              h % n == h % (n + 1) ? green("stays") : red("moves"));
    print("\n  Only {} of {} stay. {} of the keys move, although 1/{} would be enough.", n, n * (n + 1),
          bold(f("{:.0f}%", 100.0 * static_cast<double>(n) / static_cast<double>(n + 1))), n + 1);
    print("  At h = {} the whole table starts again, because {} is a multiple of {} and of {}.", n * (n + 1),
          n * (n + 1), n, n + 1);
}

void two_clocks(i64 n) {
    print("STEP 3: why only {}? Let two clocks run together, one with {} hours and one with {}.\n", n, n, n + 1);
    print("  Write every number into the cell (hour of the first clock, hour of the second clock):\n");
    out("  {:>10s}", "");
    for (i64 c = 0; c <= n; ++c) out("{:>5s}", "%" + std::to_string(n + 1) + "=" + std::to_string(c));
    print();
    for (i64 r = 0; r < n; ++r) {
        out("  {:>10s}", f("% {} = {}", n, r));
        for (i64 c = 0; c <= n; ++c) {
            i64 h = 0;
            while (h % n != r || h % (n + 1) != c) ++h;
            out("{}", r == c ? green(f("{:>5d}", h)) : f("{:>5d}", h));
        }
        print();
    }
    print("\n  {} numbers, {} cells, and every cell gets exactly one of them. A key stays only in a cell", n * (n + 1),
          n * (n + 1));
    print("  where both clocks show the same hour (green). That is {} cells of {}, a share of 1/{}.", n, n * (n + 1),
          n + 1);
    print("  In general 1/(n+1) stay and n/(n+1) move: the more servers you have, the worse it gets.");
}

void jumps() {
    print("STEP 4: a clock with 12 hours. Jump by the same number of hours again and again.\n");
    for (const i64 skip : {4, 5}) {
        const std::vector<i64> seen = walk(12, skip);
        std::string dial;
        for (i64 h = 0; h < 12; ++h)
            dial += std::find(seen.begin(), seen.end(), h) != seen.end() ? green(" ●") : dim(" ·");
        print("  jump by {}:  {}   {:>2d} of 12 hours: {}", skip, dial, seen.size(), row(seen));
    }
    print("\n  4 divides 4 and 12, so the walk only sees multiples of 4. Only 1 divides both 5 and 12, and");
    print("  this walk sees everything. All possible jumps:\n");
    std::string a = "  jump                   ", b = "  largest common divisor ", c = "  hours visited          ";
    for (i64 skip = 1; skip < 12; ++skip) {
        const i64 g = std::gcd(skip, i64{12});
        a += f("{:>5d}", skip);
        b += f("{:>5d}", g);
        c += g == 1 ? green(f("{:>5d}", 12 / g)) : f("{:>5d}", 12 / g);
    }
    print("{}\n{}\n{}\n", a, b, c);
    print("  A table with a prime number of slots, such as 7, has no such trap: every jump visits all of it.");
    print("  Jump by 3 with 7 slots: {}.", row(walk(7, 3)));
}

void multiply() {
    print("STEP 5: 7 hours, and now multiply every hour from 1 to 6 by 3.\n");
    std::vector<i64> x, y;
    for (i64 i = 1; i < 7; ++i) {
        x.push_back(i);
        y.push_back(3 * i % 7);
    }
    print("  x            {}", row(x));
    print("  3x mod 7     {}", row(y));
    print("\n  The same six numbers in another order! (They are the stops of the walk you just saw.)");
    print("  So both rows have the same product:   3^6 · (1·2·3·4·5·6)  =  1·2·3·4·5·6   (mod 7).");
    print("  Cancel 1·2·3·4·5·6 on both sides:     {}. Check: 3^6 = 729 = 104 · 7 + 1.", green("3^6 = 1   (mod 7)"));
    print("  (You may cancel a number here only if it has no common factor with 7. None of 1 to 6 has one.)\n");
    std::string powers;
    for (u64 a = 1; a < 7; ++a) powers += f("  {}^6 = {}", a, pow_mod(a, 6, 7));
    print("  The same works for every number that 7 does not divide:\n  {}", powers);
    print("\n  Fermat's little theorem: a^(p-1) = 1 (mod p) for every prime p that does not divide a.");
}

void agree_on_a_secret() {
    constexpr u64 p = 23, g = 5, a = 6, b = 15;
    const u64 A = pow_mod(g, a, p), B = pow_mod(g, b, p);
    print("STEP 6: Alice and Bob need a common secret, but everybody can read their messages.\n");
    print("  Public, for everybody:   p = {}, g = {}\n", p, g);
    print("  Alice picks a = {}         {}      sends  5^{} mod 23 = {}", red(std::to_string(a)), dim("(tells nobody)"),
          a, bold(std::to_string(A)));
    print("  Bob picks   b = {}        {}      sends  5^{} mod 23 = {}\n", red(std::to_string(b)),
          dim("(tells nobody)"), b, bold(std::to_string(B)));
    print("  Alice computes  {}^{}  mod 23 = {}", B, a, green(std::to_string(pow_mod(B, a, p))));
    print("  Bob computes     {}^{} mod 23 = {}      the same number: both are 5^(6·15)\n", A, b,
          green(std::to_string(pow_mod(A, b, p))));
    print("  Nobody has to calculate 5^15 = 30,517,578,125. Square again and again, and keep remainders:");
    print("      5² = 25 → {}    5⁴ → {}² → {}    5⁸ → {}² → {}", pow_mod(g, 2, p), pow_mod(g, 2, p), pow_mod(g, 4, p),
          pow_mod(g, 4, p), pow_mod(g, 8, p));
    print("      15 = 8 + 4 + 2 + 1, so 5^15 → 16 · 4 · 2 · 5 = 640 → {}\n", B);
    std::string listener = "  A listener knows 23, 5, 8 and 19 and tries every exponent:  ";
    for (u64 x = 1; x <= a; ++x) listener += f("{}→{} ", x, pow_mod(g, x, p));
    print("{} {}", listener, red("found a = 6"));
    print("  With 23 that is easy. Real primes have 2048 bits or more: the two partners need about 2000 squarings,");
    print("  and nobody knows a way back that ends in our lifetime.");
}

void two_keys(u64 message) {
    constexpr u64 p = 3, q = 11, n = p * q, e = 3;
    constexpr u64 d = static_cast<u64>(inverse_mod(e, (p - 1) * (q - 1)));
    print("STEP 7: a lock with two keys. Take two primes, 3 and 11.\n");
    print("  Public:   n = 3 · 11 = {}   and   e = {}", n, e);
    print("  Secret:   d = {}, because e · d = {} leaves the remainder 1 when divided by (3-1) · (11-1) = {}\n",
          red(std::to_string(d)), e * d, (p - 1) * (q - 1));
    const u64 c = pow_mod(message, e, n);
    print("  Message {}.   Lock it with e:   {}^{} mod {} = {}", bold(std::to_string(message)), message, e, n,
          yellow(std::to_string(c)));
    print("  {}            Open it with d:   {}^{} mod {} = {}\n", repeat(" ", std::to_string(message).size()), c, d, n,
          green(std::to_string(pow_mod(c, d, n))));
    print("  Does it work for every message? All 33 of them:\n");
    int back = 0;
    for (const u64 first : {0, 11, 22}) {
        std::string m = "    message  ", locked = "    locked   ", opened = "    opened   ";
        for (u64 x = first; x < first + 11; ++x) {
            const u64 y = pow_mod(x, e, n), z = pow_mod(y, d, n);
            back += z == x;
            m += f("{:>4d}", x);
            locked += yellow(f("{:>4d}", y));
            opened += green(f("{:>4d}", z));
        }
        print("{}\n{}\n{}\n", m, locked, opened);
    }
    print("  {} of 33 come back. Everybody can lock, only the owner of d can open. Turn it around and it is", back);
    print("  a signature: only the owner can calculate s = m^d, and everybody can check that s^e = m.");
    print("  Our lock is a toy: from n = 33 anybody finds 3 and 11, and then d. Real n have 2048 bits or more.");
}

}  // namespace

int main(int argc, char** argv) {
    Args args(argc, argv, "From the clock on the wall to the keys of the internet, step by step.");
    const i64 n = args.integer("--servers", 3, "servers before one is added (2 to 5)");
    const i64 message = args.integer("--message", 4, "the message that is locked with RSA (0 to 32)");
    args.done();
    if (n < 2 || n > 5 || message < 0 || message > 32) {
        eprint("Use 2 to 5 servers and a message from 0 to 32.");
        return 2;
    }
    division();
    next_step();
    servers(n);
    next_step();
    two_clocks(n);
    next_step();
    jumps();
    next_step();
    multiply();
    next_step();
    agree_on_a_secret();
    next_step();
    two_keys(static_cast<u64>(message));
    print("\nNow read \"Public keys\" in number_theory/README.md again. The proof is step 5, used twice.");
}
