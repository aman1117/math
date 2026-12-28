/// Checks every formula and every number of number_theory/README.md: by hand, by listing all cases, or
/// by simulation. If the text says it, this program computes it.
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <set>
#include <utility>

#include "common/check.hpp"
#include "common/random.hpp"
#include "number_theory/integers.hpp"

using namespace lab;
using namespace number_theory;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

/// Of the hash values 0 to lcm(from, to) - 1: how many have the same remainder twice?
i64 keys_that_stay(i64 from, i64 to) {
    i64 stay = 0;
    for (i64 h = 0; h < std::lcm(from, to); ++h) stay += h % from == h % to;
    return stay;
}

std::vector<u64> digits_of(u64 x, u64 base) {
    std::vector<u64> d;  // the last digit first
    for (; x > 0; x /= base) d.push_back(x % base);
    return d;
}
u64 value_of(const std::vector<u64>& digits, u64 base) {
    u64 x = 0;
    for (std::size_t i = digits.size(); i-- > 0;) x = x * base + digits[i];
    return x;
}

/// The inverse of splitmix64, step by step backwards: this proves that no two inputs collide.
u64 unmix(u64 y) {
    const auto undo_shift = [](u64 v, int s) {
        u64 x = v;
        for (int i = 0; i < 64 / s; ++i) x = v ^ (x >> s);
        return x;
    };
    const auto undo_factor = [](u64 v, u64 odd) {
        u64 inverse = odd;  // right in the last 3 bits; every round of Newton's method doubles the number of right bits
        for (int i = 0; i < 5; ++i) inverse *= 2 - odd * inverse;
        return v * inverse;
    };
    y = undo_factor(undo_shift(y, 31), 0x94d049bb133111ebULL);
    y = undo_factor(undo_shift(y, 27), 0xbf58476d1ce4e5b9ULL);
    return undo_shift(y, 30);
}

/// Four Feistel rounds on 16 bits, forwards and backwards.
u64 round_key(u64 half, int round) { return splitmix64(half * 4 + static_cast<u64>(round) + 77) >> 56; }
u64 scramble(u64 x) {
    u64 left = x >> 8, right = x & 255;
    for (int r = 0; r < 4; ++r) left = std::exchange(right, left ^ round_key(right, r));
    return left << 8 | right;
}
u64 unscramble(u64 x) {
    u64 left = x >> 8, right = x & 255;
    for (int r = 4; r-- > 0;) right = std::exchange(left, right ^ round_key(left, r));
    return left << 8 | right;
}

void remainders(Checks& checks) {
    checks.section("1. Remainders");
    checks.report("17 = 3 · 5 + 2, 15 = 1 · 12 + 3, 47 · 38 ends in 6",
                  17 / 5 == 3 && 17 % 5 == 2 && 15 % 12 == 3 && 47 * 38 % 10 == 6 && 7 * 8 % 10 == 6);
    bool one = true, any_time = true;
    for (i64 n = 1; n <= 12; ++n)
        for (i64 a = -50; a <= 50; ++a) {
            int fits = 0;
            for (i64 q = -60; q <= 60; ++q) fits += a - q * n >= 0 && a - q * n < n;
            one &= fits == 1 && a == floordiv(a, n) * n + floormod(a, n);
            for (i64 b = -50; b <= 50; ++b)
                any_time &= floormod(a + b, n) == (floormod(a, n) + floormod(b, n)) % n &&
                            floormod(a * b, n) == floormod(a, n) * floormod(b, n) % n;
        }
    checks.report("exactly one quotient and one remainder for every number from −50 to 50", one);
    checks.report("sums and products: you may take remainders at any time", any_time);

    int useful = 0;
    for (int h = 0; h < 12; ++h) useful += h % 3 != h % 4 && h % 4 == 3;
    checks.report("3 → 4 servers: 3 of 12 stay, 9 move, 6 of them between old servers",
                  keys_that_stay(3, 4) == 3 && useful == 3);
    bool rule = true, general = true;
    for (i64 n = 1; n <= 80; ++n) rule &= keys_that_stay(n, n + 1) == n && std::lcm(n, n + 1) == n * (n + 1);
    for (i64 n = 1; n <= 30; ++n)
        for (i64 m = 1; m <= 30; ++m) {
            general &= keys_that_stay(n, m) == std::min(n, m);
            for (i64 x = 0; x < 1000; ++x) general &= (x % n == 0 && x % m == 0) == (x % std::lcm(n, m) == 0);
        }
    checks.report("N → N + 1: exactly N of N(N + 1) hash values stay (N up to 80)", rule);
    checks.report("N → M: the first min(N, M) of lcm(N, M) stay (all pairs up to 30)", general);
    checks.report("10 → 11 moves 90.9%, 12 → 13 moves 92.3%, doubling moves 50%",
                  near(10 / 11.0, 0.909, 5e-4) && near(12 / 13.0, 0.923, 5e-4) && keys_that_stay(12, 24) * 2 == 24);
    bool doubled = true;
    int moved = 0;
    for (u64 key = 0; key < 20000; ++key) {
        const u64 h = splitmix64(key);
        doubled &= h % 24 == h % 12 || h % 24 == h % 12 + 12;
        moved += h % 10 != h % 11;
    }
    checks.report("after doubling, a key of partition r is in r or r + N", doubled);
    checks.report("20,000 hashed keys from 10 to 11 servers", near(moved / 20000.0, 10 / 11.0, 0.01),
                  f("{:.1%} move", moved / 20000.0));
    checks.report("table: 199 % 32 = 7; 37 = block 2, place 5; second 754 → 720; 10 numbers for 4 workers: 2 missing",
                  199 % 32 == 7 && 37 / 16 == 2 && 37 % 16 == 5 && 754 - 754 % 60 == 720 && floormod(-10, 4) == 2 &&
                      40 % 10 == 0 && (31 + 1) % 32 == 0);
    checks.report(
        "table: 4,099 = 10 · 409 + 9; 224 / 16 = 14; 190 degrees east = −170",
        4099 / 10 == 409 && 4099 % 10 == 9 && 224 % 16 == 0 && 224 / 16 == 14 && (190 + 180) % 360 - 180 == -170);
    int minus_seven = -7;
    checks.report("C++: −7 / 3 = −2 and −7 % 3 = −1, but mathematics says 2",
                  minus_seven / 3 == -2 && minus_seven % 3 == -1 && floormod(minus_seven, 3) == 2 &&
                      (minus_seven % 3 + 3) % 3 == 2);
    checks.report("your turn: 22:00 + 50 h = midnight; from 8 to 12 servers 1/3 stay",
                  (22 + 50) % 24 == 0 && keys_that_stay(8, 12) * 3 == std::lcm(8, 12));
}

void bases(Checks& checks) {
    checks.section("2. Binary, hexadecimal and other bases");
    checks.report("1101 = 13 = 6 · 2 + 1, and back",
                  0b1101 == 13 && digits_of(13, 2) == std::vector<u64>{1, 0, 1, 1} && 523 == 5 * 100 + 2 * 10 + 3);
    checks.report("91 = 5 · 16 + 2 · 4 + 3 = 0101 10 11, and the shard comes back",
                  5 * 16 + 2 * 4 + 3 == 91 && binary(91, 8) == "01011011" && 91 / 4 == 22 && 22 % 4 == 2);
    checks.report("91 << 2 = 364, 91 >> 2 = 22, 91 & 3 = 3",
                  91 << 2 == 364 && 91 >> 2 == 22 && (91 & ((1 << 2) - 1)) == 3);
    Random rng(1);
    bool back = true, masks = true;
    for (int i = 0; i < 20000; ++i) {
        const u64 x = rng.getrandbits(50), base = static_cast<u64>(rng.randint(2, 64));
        const auto d = digits_of(x, base);
        back &= value_of(d, base) == x && std::all_of(d.begin(), d.end(), [&](u64 v) { return v < base; });
        const int k = static_cast<int>(rng.randint(0, 49));
        const u64 power = u64{1} << k;
        masks &= (x & (power - 1)) == x % power && x >> k == x / power && (x % 1024) << k == (x % 1024) * power;
    }
    checks.report("digits by division and back, for 20,000 numbers in bases 2 to 64", back);
    checks.report("masks and shifts are remainders, quotients and products", masks);
    constexpr u64 id = (u64{1387263000} << 23) + (u64{1341} << 10) + 905;
    checks.report("the id of the picture: 11,637,205,501,278,089",
                  id == 11637205501278089ULL && id >> 23 == 1387263000 && (id >> 10) % 8192 == 1341 &&
                      id % 1024 == 905 && 41 + 13 + 10 == 64);
    checks.report("shard and counter together stay below one unit of time",
                  ((1 << 13) - 1) * (1 << 10) + (1 << 10) - 1 == (1 << 23) - 1);
    bool sorted = true;
    for (int i = 0; i < 20000; ++i) {
        const u64 t1 = rng.getrandbits(40), t2 = t1 + 1 + rng.getrandbits(10);
        sorted &= (t1 << 23 | rng.getrandbits(23)) < (t2 << 23 | rng.getrandbits(23));
    }
    checks.report("a later time gives a larger id, whatever the rest is", sorted);
    const u64 V = 50257, pair = 1234 * V + 4321;
    checks.report("two word numbers in one: a · V + b", pair / V == 1234 && pair % V == 4321);
    checks.report("0xB3 = 179 = 1011 0011, 62^7 = 3.5 · 10^12, \"Hi!\" = SGkh",
                  0xB3 == 179 && binary(179, 8) == "10110011" && near(std::pow(62, 7) / 1e12, 3.52, 5e-3) &&
                      base64("Hi!") == "SGkh");
    checks.report("26 · 5 = 130 bits, 300 = 2 · 128 + 44, 1 day 2:03:04 = 93,784 s, 110.1 = 6.5",
                  26 * 5 == 130 && 300 == 2 * 128 + 44 && ((24 + 2) * 60 + 3) * 60 + 4 == 93784 && 4 + 2 + 0.5 == 6.5);
    checks.report("300 needs 9 bits; its top 3 bits are 100: 256 to 319",
                  std::bit_width(300u) == 9 && std::floor(std::log2(300)) + 1 == 9 && 300 >> 6 == 4 && 4 << 6 == 256 &&
                      (5 << 6) - 1 == 319);
    checks.report("13 is odd; bit 19 is bit 3 of byte 2; 12 & −12 = 4",
                  (13 & 1) == 1 && 19 >> 3 == 2 && (19 & 7) == 3 && (12 & -12) == 4);
    const auto reversed = [](int x) { return (x & 1) << 2 | (x & 2) | x >> 2; };
    checks.report("1, 2, 3 with the bits reversed: 4, 2, 6", reversed(1) == 4 && reversed(2) == 2 && reversed(3) == 6);
    checks.report("your turn: 0x2A = 42; 2,859 = time 22, shard 2, counter 11",
                  0x2A == 42 && 2859 % 16 == 11 && 2859 / 16 % 8 == 2 && 2859 / 128 == 22);
}

void parity(Checks& checks) {
    checks.section("3. XOR and parity");
    constexpr u64 A = 0b1010, B = 0b0110, C = 0b0111, P = A ^ B ^ C;
    checks.report("1010 ⊕ 0110 = 1100, parity 1011, and every disk comes back",
                  (A ^ B) == 0b1100 && P == 0b1011 && (A ^ C) == 0b1101 && (A ^ C ^ P) == B && (B ^ C ^ P) == A &&
                      (A ^ B ^ P) == C);
    bool rules = true;
    for (int a = 0; a < 256; ++a)
        for (int k = 0; k < 256; ++k) {
            rules &= (a ^ k ^ k) == a && (a ^ 0) == a && (a ^ a) == 0;
            for (int bit = 0; bit < 8; ++bit) rules &= ((a ^ k) >> bit & 1) == ((a >> bit & 1) + (k >> bit & 1)) % 2;
        }
    checks.report("all rules, for all pairs of bytes: XOR is addition modulo 2 in every place", rules);
    Random rng(2);
    bool counts = true;
    for (int i = 0; i < 2000; ++i) {
        const int n = static_cast<int>(rng.randint(1, 12));
        u64 x = 0;
        std::vector<int> ones(16, 0);
        for (int j = 0; j < n; ++j) {
            const u64 row = rng.getrandbits(16);
            x ^= row;
            for (int bit = 0; bit < 16; ++bit) ones[static_cast<std::size_t>(bit)] += static_cast<int>(row >> bit & 1);
        }
        for (int bit = 0; bit < 16; ++bit)
            counts &= static_cast<int>(x >> bit & 1) == ones[static_cast<std::size_t>(bit)] % 2;
    }
    checks.report("the XOR of many rows says if the number of ones in a column is odd", counts);
    int fits = 0;
    for (u64 a = 0; a < 16; ++a)
        for (u64 b = 0; b < 16; ++b) fits += (a ^ b) == (C ^ P);
    checks.report("two lost disks: 16 pairs fit, also 0000 and 1100", fits == 16 && (C ^ P) == 0b1100);
    const auto differ = [](double a, double b) { return std::bit_cast<u64>(a) ^ std::bit_cast<u64>(b); };
    const u64 near_ints = differ(120, 121), near_decimals = differ(40.3, 40.4);
    checks.report("120 and 121 differ in 1 bit; 40.3 and 40.4 in 23 bits, spread over 45 places",
                  std::popcount(near_ints) == 1 && std::popcount(near_decimals) == 23 &&
                      64 - std::countl_zero(near_decimals) - std::countr_zero(near_decimals) == 45);
    const u64 p1 = 0b1010, p2 = 0b0110, k = 0b0111, h = 0b0011;
    checks.report("a key used twice disappears; a flipped bit of c flips the same bit of p",
                  ((p1 ^ k) ^ (p2 ^ k)) == (p1 ^ p2) && (((p1 ^ k) ^ 0b0100) ^ k) == (p1 ^ 0b0100));
    checks.report("two places per item: i → j → i", (0b0101 ^ h ^ h) == 0b0101);
    checks.report("your turn: the lost packet is 0111", (0b1100 ^ 0b0101) == 0b1001 && (0b1001 ^ 0b1110) == 0b0111 &&
                                                            (0b1100 ^ 0b0101 ^ 0b0111 ^ 0b1110) == 0);
}

void fixed_width(Checks& checks) {
    checks.section("4. Fixed-width integers");
    const auto as_signed = [](int u, int bits) { return u < 1 << (bits - 1) ? u : u - (1 << bits); };
    checks.report("4 bits: 15 + 1 → 0, 13 + 6 → 3, 5 + (−2) → 3",
                  (15 + 1) % 16 == 0 && (13 + 6) % 16 == 3 && as_signed(0b1110, 4) == -2 && (5 + 0b1110) % 16 == 3 &&
                      as_signed(15, 4) == -1 && as_signed(8, 4) == -8);
    bool adder = true, negate = true, lowest = true, nibble = true;
    for (int a = 0; a < 256; ++a) {
        negate &= as_signed((~a + 1) & 255, 8) == (a == 128 ? -128 : -as_signed(a, 8)) &&
                  as_signed(a, 8) == static_cast<std::int8_t>(a);
        for (int b = 0; b < 256; ++b) {
            const int sum = as_signed(a, 8) + as_signed(b, 8);
            if (sum >= -128 && sum <= 127) adder &= as_signed((a + b) & 255, 8) == sum;
        }
    }
    for (int x = 1; x < 65536; ++x) lowest &= (x & -x) == 1 << std::countr_zero(static_cast<unsigned>(x));
    for (int n = 0; n < 16; ++n) nibble &= (n ^ 8) - 8 == as_signed(n, 4);
    checks.report("8 bits: one adder is right for signed numbers too (all pairs that fit); 4 bits: 7 + 1 → −8",
                  adder && as_signed((7 + 1) % 16, 4) == -8);
    checks.report("8 bits: −x = ~x + 1, and the signed value is what the compiler says", negate);
    checks.report("x & −x is the lowest 1 (all numbers up to 65,535); 0110 & 1010 = 0010",
                  lowest && (0b0110 & 0b1010) == 0b0010);
    checks.report("32 bits: −2,147,483,648 to 2,147,483,647, unsigned up to 4,294,967,295",
                  -(i64{1} << 31) == INT32_MIN && (i64{1} << 31) - 1 == INT32_MAX && (u64{1} << 32) - 1 == UINT32_MAX);
    const auto newer = [](u32 a, u32 b) { return static_cast<i32>(a - b) > 0; };
    checks.report("transaction 100 is 396 steps after 4,294,967,000",
                  u32{100} - 4294967000u == 396 && newer(100, 4294967000u) && !newer(4294967000u, 100));
    Random rng(3);
    bool circle = true;
    for (int i = 0; i < 100000; ++i) {
        const u32 b = rng.next_u32(), steps = 1 + (rng.next_u32() >> 1) % (0x7fffffffu - 1);
        circle &= newer(b + steps, b) && !newer(b - steps, b);
    }
    checks.report("comparing on the circle is right for every distance below 2^31", circle);
    checks.report("4 bits, seen from 2: 15 is 3 steps back, 10 is exactly opposite",
                  (2 - 15 + 16) % 16 == 3 && (10 - 2) % 16 == 8 && (2 - 10 + 16) % 16 == 8);
    checks.report("clearing the top bit: 0 or more, also for −2^31",
                  (INT32_MIN & 0x7fffffff) == 0 && (-973932308 & 0x7fffffff) > 0);
    checks.report("4-bit weights: (n ^ 8) − 8, so 15 → 7 → −1 and 7 → 15 → 7",
                  nibble && (15 ^ 8) == 7 && (7 ^ 8) == 15);
    const auto fold = [](i64 n) { return n >= 0 ? 2 * n : -2 * n - 1; };
    bool folded = true;
    for (i64 z = 0; z < 1000; ++z) folded &= fold(z % 2 ? -(z + 1) / 2 : z / 2) == z;
    checks.report("zigzag: 0, −1, 1, −2, 2 → 0, 1, 2, 3, 4, one to one",
                  folded && fold(-1) == 1 && fold(1) == 2 && fold(-2) == 3 && fold(2) == 4);
    u64 views = 4294967300ULL;
    checks.report("32 bits of 4,294,967,300 are 4", static_cast<u32>(views) == 4 && views % (u64{1} << 32) == 4);
    u8 counter = 250;
    for (int event = 0; event < 10; ++event) ++counter;
    checks.report("your turn: 250 + 10 → 4; 0xF6 = 246 → −10",
                  counter == 4 && 0xF6 == 246 && as_signed(0xF6, 8) == -10);
}

void common_factors(Checks& checks) {
    checks.section("5. Primes, common factors and full cycles");
    checks.report("the five walks of the table",
                  walk(6, 2) == std::vector<i64>{0, 2, 4} && walk(6, 3) == std::vector<i64>{0, 3} &&
                      walk(6, 4) == std::vector<i64>{0, 4, 2} && walk(6, 5) == std::vector<i64>{0, 5, 4, 3, 2, 1} &&
                      walk(7, 2) == std::vector<i64>{0, 2, 4, 6, 1, 3, 5});
    bool size = true, distinct = true, prime = true, power_of_two = true;
    for (i64 m = 2; m <= 80; ++m)
        for (i64 s = 1; s < m; ++s) {
            const auto w = walk(m, s);
            size &= static_cast<i64>(w.size()) == m / std::gcd(s, m);
            distinct &= std::set<i64>(w.begin(), w.end()).size() == w.size();
            if (is_prime(static_cast<u64>(m))) prime &= static_cast<i64>(w.size()) == m;
            if (std::has_single_bit(static_cast<u64>(m)) && s % 2) power_of_two &= static_cast<i64>(w.size()) == m;
        }
    checks.report("a walk visits M / gcd(jump, M) slots, none of them twice (all tables up to 80)", size && distinct);
    checks.report("prime size: every jump works; size 2^k: every odd jump works", prime && power_of_two);
    checks.report("gcd(48, 18) = 6 in the steps 12, 6, 0",
                  48 % 18 == 12 && 18 % 12 == 6 && 12 % 6 == 0 && euclid(48, 18).gcd == 6);
    bool combination = true, key_fact = true;
    for (i64 a = 1; a <= 60; ++a)
        for (i64 b = 1; b <= 60; ++b) {
            const Combination c = euclid(a, b);
            combination &= c.gcd == std::gcd(a, b) && a * c.x + b * c.y == c.gcd;
            for (i64 n = 1; n <= 60; ++n)
                if (a * b % n == 0 && std::gcd(a, n) == 1) key_fact &= b % n == 0;
        }
    checks.report("a x + b y = gcd for all pairs up to 60; 3 · 5 − 2 · 7 = 1", combination && 3 * 5 - 2 * 7 == 1);
    checks.report("the key fact, for all a, b, n up to 60", key_fact);
    bool every_cell = true;
    const auto cells = [](int m, int n) {
        std::set<std::pair<int, int>> seen;
        for (int h = 0; h < m * n; ++h) seen.insert({h % m, h % n});
        return static_cast<int>(seen.size());
    };
    for (int m = 1; m <= 25; ++m)
        for (int n = 1; n <= 25; ++n) every_cell &= cells(m, n) == std::lcm(m, n);
    checks.report("coprime m and n: every pair of remainders exactly once; 4 and 6: 12 of 24",
                  every_cell && cells(3, 4) == 12 && cells(4, 6) == 12);
    std::set<int> eights, many, prime_buckets;
    for (int i = 0; i < 5000; ++i) {
        eights.insert(8 * i % 256);
        many.insert(256 * i % 256);
        prime_buckets.insert(256 * i % 257);
    }
    checks.report("multiples of 8 use 32 of 256 buckets, multiples of 256 only bucket 0, but all 257 of 257",
                  eights.size() == 32 && many.size() == 1 && prime_buckets.size() == 257);
    bool places = true;
    for (u64 h1 = 0; h1 < 31; ++h1)
        for (u64 h2 = 1; h2 < 31; ++h2) {
            std::set<u64> p;
            for (u64 i = 0; i < 7; ++i) p.insert((h1 + i * h2) % 31);
            places &= p.size() == 7;
        }
    checks.report("7 places from two hashes in a table with 31 places are always different", places);
    bool full = true;
    for (const u64 m : {8, 16, 64})
        for (u64 a = 1; a < m; ++a)
            for (u64 c = 0; c < m; ++c) {
                std::set<u64> seen;
                for (u64 x = 0; seen.insert(x).second;) x = (a * x + c) % m;
                full &= (seen.size() == m) == (c % 2 == 1 && a % 4 == 1);
            }
    checks.report("x → a x + c visits all 2^k numbers exactly if c is odd and a − 1 a multiple of 4 (2^k = 8, 16, 64)",
                  full && 2862933555777941757ULL % 4 == 1);
    std::vector<i64> good;
    for (i64 s = 1; s < 12; ++s)
        if (std::gcd(s, i64{12}) == 1) good.push_back(s);
    checks.report("your turn: 1, 5, 7, 11; jump 8 sees 0, 8, 4",
                  good == std::vector<i64>{1, 5, 7, 11} && walk(12, 8) == std::vector<i64>{0, 8, 4});
}

void hashes(Checks& checks) {
    checks.section("6. Hash functions");
    checks.report("cab 21, cat 39, bae 21 (a collision), abd 27, bee 61",
                  word_hash("cab", 10, 97) == 21 && word_hash("cat", 10, 97) == 39 && word_hash("bae", 10, 97) == 21 &&
                      word_hash("abd", 10, 97) == 27 && word_hash("bee", 10, 97) == 61 && 3 * 100 + 1 * 10 + 20 == 330);
    checks.report("rolling from cab to abd by hand",
                  (312 - 300) * 10 + 4 == 124 && 100 % 97 == 3 && ((21 - 3 * 3) * 10 + 4) % 97 == 27 && 124 % 97 == 27);
    constexpr u64 M = (u64{1} << 61) - 1;
    Random rng(4);
    std::string text;
    for (int i = 0; i < 400; ++i) text += static_cast<char>('a' + rng.below(26));
    const u64 base = 1000 + rng.getrandbits(50), leaving = pow_mod(base, 47, M);
    bool rolls = true;
    const auto direct = [&](std::size_t at) {
        u64 v = 0;
        for (std::size_t i = at; i < at + 48; ++i) v = (mul_mod(v, base, M) + static_cast<u64>(text[i])) % M;
        return v;
    };
    u64 h = direct(0);
    for (std::size_t at = 1; at + 48 <= text.size(); ++at) {
        h = (h + M - mul_mod(static_cast<u64>(text[at - 1]), leaving, M)) % M;
        h = (mul_mod(h, base, M) + static_cast<u64>(text[at + 47])) % M;
        rolls &= h == direct(at);
    }
    checks.report("rolling a 48-byte window modulo 2^61 − 1 equals hashing it again", rolls);
    bool sure = true;
    for (const u64 a : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37}) sure &= passes_miller_rabin(M, a);
    checks.report("2^61 − 1 is a prime (for 64-bit numbers these 12 rounds are a proof)", sure);
    checks.report("48 bytes: chance at most 47 / 2^61 = 2 · 10^−17", near(47 / std::pow(2, 61) * 1e17, 2.04, 5e-3));
    u32 java = 0;
    for (const char c : std::string("cat")) java = java * 31 + static_cast<u32>(c);
    checks.report("Java's hash of \"cat\" with B = 31 and M = 2^32: 98262",
                  java == (99 * 31 + 97) * 31 + 116 && java == 98262);
    std::vector<int> bad_bases;
    for (int B = 0; B < 97; ++B)
        if ((3 * B * B + B + 2) % 97 == (2 * B * B + B + 5) % 97) bad_bases.push_back(B);
    checks.report("cab and bae collide only for the bases 10 and 87, the zeros of B² − 3",
                  bad_bases == std::vector<int>{10, 87} && 10 * 10 - 3 == 97 && (87 * 87 - 3) % 97 == 0);
    int worst = 0;
    for (int t = 0; t < 400; ++t) {  // two texts of length 6 modulo the prime 1009: how many bases are bad?
        std::vector<u64> s(6), u(6);
        for (std::size_t i = 0; i < 6; ++i) {
            s[i] = static_cast<u64>(rng.below(1009));
            u[i] = static_cast<u64>(rng.below(1009));
        }
        int bad = 0;
        for (u64 B = 0; B < 1009; ++B) {
            u64 x = 0, y = 0;
            for (std::size_t i = 0; i < 6; ++i) {
                x = (x * B + s[i]) % 1009;
                y = (y * B + u[i]) % 1009;
            }
            bad += x == y;
        }
        worst = std::max(worst, bad);
    }
    checks.report("two texts of 6 letters collide for at most 5 of 1,009 bases (400 random pairs)",
                  worst <= 5 && worst >= 2, f("most: {}", worst));

    double changed = 0;
    bool one_way_carry = true, invertible = true;
    for (int i = 0; i < 2000; ++i) {
        const u64 x = rng.getrandbits(64), product = x * 0x9e3779b97f4a7c15ULL;
        invertible &= unmix(splitmix64(x)) == x;
        for (int bit = 0; bit < 64; ++bit) {
            changed += std::popcount(splitmix64(x) ^ splitmix64(x ^ u64{1} << bit)) / (2000 * 64.0);
            const u64 diff = product ^ (x ^ u64{1} << bit) * 0x9e3779b97f4a7c15ULL;
            one_way_carry &= std::countr_zero(diff) == bit;
        }
    }
    checks.report("SplitMix64: one flipped input bit changes 32 of 64 output bits", near(changed, 32, 0.1),
                  f("{:.2f}", changed));
    checks.report("a product: flipping input bit i never changes an output bit below i", one_way_carry);
    checks.report("every step of SplitMix64 can be undone, so nothing collides", invertible);
    std::set<u64> top;
    for (u64 k = 0; k < 10000; ++k) top.insert((256 * k * 0x9e3779b97f4a7c15ULL + 12345) >> 56);
    checks.report("multiples of 256 fill all 256 buckets if you take the top bits of the product", top.size() == 256);

    bool window = true;
    std::vector<u64> table(256);
    for (u64& g : table) g = rng.getrandbits(64) | 1;
    for (std::size_t back = 0; back < 80; ++back) {  // change the byte that came `back` steps before the last one
        std::string file = rng.randbytes(80), other = file;
        other[79 - back] = static_cast<char>(other[79 - back] + 1);
        u64 x = 0, y = 0;
        for (std::size_t i = 0; i < 80; ++i) {
            x = (x << 1) + table[static_cast<u8>(file[i])];
            y = (y << 1) + table[static_cast<u8>(other[i])];
        }
        window &= back < 64 ? static_cast<std::size_t>(std::countr_zero(x ^ y)) >= back : x == y;
    }
    checks.report("h = (h << 1) + G[byte]: bit j knows only the last j + 1 bytes, after 64 steps a byte is forgotten",
                  window);

    double any = 0, given = 0;
    for (int run = 0; run < 300; ++run) {
        any += (first_collision("check " + std::to_string(run) + " text ", 16).second + 1) / 300.0;
        given += (first_match("text ", short_hash("goal " + std::to_string(run), 12), 12) + 1) / 300.0;
    }
    checks.report("16 bits: the first collision after about 1.25 · 2^8 = 321 texts", near(any, 1.2533 * 256, 40),
                  f("{:.0f}", any));
    checks.report("12 bits: a given hash after about 2^12 = 4,096 texts", near(given, 4096, 900), f("{:.0f}", given));
    checks.report("64 bits: 5 billion texts; 256 bits: 4 · 10^38 texts, 10^21 years",
                  near(1.2533 * std::pow(2, 32) / 1e9, 5.38, 5e-3) &&
                      near(1.2533 * std::pow(2, 128) / 1e38, 4.26, 5e-3) &&
                      near(1.2533 * std::pow(2, 128) / 1e10 / 86400 / 365.25 / 1e21, 1.35, 5e-3));
    checks.report("SHA-256 of \"abc\" is the value of the standard",
                  hex(sha256("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const std::string key(20, '\x0b'), message = "Hi There";  // test case 1 of RFC 4231
    checks.report(
        "HMAC-SHA256 gives the tag of the standard",
        hex(hmac(sha256, key, message)) == "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
    const u64 L = 0b0110, R = 0b1011, F = 0b0101;
    checks.report("one Feistel round by hand: (0110, 1011) → (1011, 0011) and back",
                  (L ^ F) == 0b0011 && (0b0011 ^ F) == L && R == 0b1011);
    bool back = true, walks_back = true;
    std::set<u64> results, small;
    for (u64 x = 0; x < 65536; ++x) {
        results.insert(scramble(x));
        back &= unscramble(scramble(x)) == x;
        if (x >= 50000) continue;
        u64 y = scramble(x);
        while (y >= 50000) y = scramble(y);
        small.insert(y);
        u64 z = unscramble(y);
        while (z >= 50000) z = unscramble(z);
        walks_back &= z == x;
    }
    checks.report("four rounds on 16 bits: all 65,536 results are different, and all come back",
                  results.size() == 65536 && back);
    checks.report("cycle walking keeps 0 to 49,999 inside the range, one to one", small.size() == 50000 && walks_back);
    checks.report("10^10 phone numbers at 10^10 hashes per second: 1 second", near(1e10 / 1e10, 1));
    checks.report("your turn: 40 bits collide after 1.3 million links; 2^40 is almost a million times more",
                  near(1.2533 * std::pow(2, 20) / 1e6, 1.31, 5e-3) &&
                      near(std::pow(2, 40) / (1.2533 * std::pow(2, 20)) / 1e6, 0.84, 5e-3));
    double unequal = 1, texts = 0;
    while (unequal > 0.5) unequal *= 1 - texts++ / 65536;  // the chance that all texts have different hashes of 16 bits
    checks.report("a chance of 50% is reached at 1.18 · 2^(b/2) texts", near(texts, 1.1774 * 256, 1.5),
                  f("{:.0f} of {:.0f}", texts, 1.1774 * 256));
}

void public_keys(Checks& checks) {
    checks.section("7. Public keys");
    checks.report(
        "p = 23, g = 5: 8 and 19 travel, both sides get 2",
        pow_mod(5, 6, 23) == 8 && pow_mod(5, 15, 23) == 19 && pow_mod(19, 6, 23) == 2 && pow_mod(8, 15, 23) == 2);
    checks.report("by hand: 5², 5⁴, 5⁸ → 2, 4, 16 and 640 = 27 · 23 + 19",
                  25 % 23 == 2 && 2 * 2 % 23 == 4 && 4 * 4 % 23 == 16 && 16 * 4 * 2 * 5 == 640 && 640 == 27 * 23 + 19);
    bool agree = true;
    for (u64 p = 3; p < 60; ++p)
        if (is_prime(p))
            for (u64 g = 2; g < p; ++g)
                for (u64 a = 1; a < 12; ++a)
                    for (u64 b = 1; b < 12; ++b)
                        agree &= pow_mod(pow_mod(g, a, p), b, p) == pow_mod(pow_mod(g, b, p), a, p);
    checks.report("both sides always agree (all primes below 60)", agree);

    checks.report(
        "n = 33, e = 3, d = 7: 4 → 31 → 4, and −128 = −4 · 33 + 4",
        pow_mod(4, 3, 33) == 31 && pow_mod(31, 7, 33) == 4 && 3 * 7 % 20 == 1 && -4 * 33 + 4 == -128 && 31 - 33 == -2);
    bool fermat = true, shuffle = true, roots = true;
    for (u64 p = 3; p < 200; ++p) {
        if (!is_prime(p)) continue;
        for (u64 a = 1; a < p; ++a) {
            fermat &= pow_mod(a, p - 1, p) == 1;
            std::set<u64> products;
            for (u64 x = 1; x < p; ++x) products.insert(a * x % p);
            shuffle &= products.size() == p - 1 && !products.count(0);
            if (a * a % p == 1) roots &= a == 1 || a == p - 1;
        }
    }
    checks.report("multiplying by a shuffles 1 to p − 1 (all primes below 200)", shuffle);
    checks.report("Fermat: a^(p−1) leaves 1 (all primes below 200, all a)", fermat);
    checks.report("the example: 3, 6, 2, 5, 1, 4; 720 · 3⁶ and 720 agree; 729 = 104 · 7 + 1",
                  3 * 2 % 7 == 6 && 3 * 3 % 7 == 2 && 3 * 4 % 7 == 5 && 3 * 5 % 7 == 1 && 3 * 6 % 7 == 4 &&
                      1 * 2 * 3 * 4 * 5 * 6 == 720 && 720 * 729 % 7 == 720 % 7 && 720 % 7 != 0 && 729 == 104 * 7 + 1);
    bool all_back = true, inverse = true;
    int keys = 0;
    for (const u64 p : {2, 3, 5, 7, 11, 13, 17, 19})
        for (const u64 q : {3, 5, 11, 17, 23}) {
            if (p == q) continue;
            const u64 n = p * q, phi = (p - 1) * (q - 1);
            for (u64 e = 2; e < phi; ++e) {
                if (std::gcd(e, phi) != 1) continue;
                const u64 d = static_cast<u64>(inverse_mod(static_cast<i64>(e), static_cast<i64>(phi)));
                ++keys;
                inverse &= e * d % phi == 1;
                if (keys % 5 == 0)
                    for (u64 m = 0; m < n; ++m) all_back &= pow_mod(pow_mod(m, e, n), d, n) == m;
            }
        }
    checks.report("RSA gives every message back, also multiples of p and q", all_back, f("{} toy keys", keys / 5));
    checks.report("the inverse exists for every e that is coprime to (p−1)(q−1); 7 · 3 − 20 = 1",
                  inverse && 7 * 3 - 20 == 1 && inverse_mod(3, 20) == 7 && 20 == 6 * 3 + 2);
    bool signs = true;
    for (u64 m = 0; m < 33; ++m) signs &= pow_mod(pow_mod(m, 7, 33), 3, 33) == m;
    checks.report("a signature made with d is checked with e (all 33 messages)", signs);
    bool fooled = true, caught = false;
    for (u64 a = 2; a < 561; ++a)
        if (std::gcd(a, u64{561}) == 1) {
            fooled &= pow_mod(a, 560, 561) == 1;
            caught |= !passes_miller_rabin(561, a);
        }
    checks.report("561 = 3 · 11 · 17 passes Fermat's test for every coprime a, but not Miller-Rabin",
                  fooled && caught && 3 * 11 * 17 == 561);
    double most = 0;
    bool primes_pass = true;
    for (u64 n = 9; n < 1500; n += 2) {
        u64 passed = 0;
        for (u64 a = 1; a < n; ++a) passed += passes_miller_rabin(n, a);
        if (is_prime(n))
            primes_pass &= passed == n - 1;
        else
            most = std::max(most, static_cast<double>(passed) / static_cast<double>(n - 1));
    }
    checks.report("Miller-Rabin: primes always pass, other odd numbers for at most 1/4 of all a (up to 1,500)",
                  primes_pass && most <= 0.25, f("at most {:.1%}", most));
    checks.report("modulo a prime only 1 and −1 have the square 1", roots);
    checks.report("ML-KEM-768: 768 numbers of 12 bits and 32 bytes are 1,184 bytes",
                  768 * 12 / 8 + 32 == 1184 && 3 * 256 == 768);
    checks.report("your turn: d = 11, and 23 opens to 5", inverse_mod(3, 32) == 11 && pow_mod(23, 11, 51) == 5 &&
                                                              pow_mod(5, 3, 51) == 23 && 529 % 51 == 19 &&
                                                              361 % 51 == 4 && 304 % 51 == 51 - 2 && 51 - 46 == 5);
}

void check_digits(Checks& checks) {
    checks.section("8. Check digits and CRC");
    checks.report("52787 has the sum 30, 52887 has 31, 25787 has 24",
                  luhn_sum("52787") == 30 && luhn_sum("52887") == 31 && luhn_sum("25787") == 24 && 5 + 4 + 7 + 7 == 23);
    const auto D = [](int d) { return d > 4 ? 2 * d - 9 : 2 * d; };
    std::vector<int> doubled, extra;
    for (int d = 0; d < 10; ++d) {
        doubled.push_back(D(d));
        extra.push_back(D(d) - d);
    }
    checks.report("doubling: 0, 2, 4, 6, 8, 1, 3, 5, 7, 9, and D(a) − a: 0, 1, 2, 3, 4, −4, −3, −2, −1, 0",
                  doubled == std::vector<int>{0, 2, 4, 6, 8, 1, 3, 5, 7, 9} &&
                      extra == std::vector<int>{0, 1, 2, 3, 4, -4, -3, -2, -1, 0});
    int valid = 0;
    i64 missed_digit = 0, missed_swap = 0, zero_nine = 0;
    for (int x = 0; x < 100000; ++x) {
        const std::string s = f("{:05d}", x);
        if (!luhn_ok(s)) continue;
        ++valid;
        for (std::size_t i = 0; i < 5; ++i) {
            std::string t = s;
            for (char c = '0'; c <= '9'; ++c)
                if (c != s[i]) {
                    t[i] = c;
                    missed_digit += luhn_ok(t);
                }
            if (i == 4 || s[i] == s[i + 1]) continue;
            t = s;
            std::swap(t[i], t[i + 1]);
            missed_swap += luhn_ok(t);
            zero_nine += std::min(s[i], s[i + 1]) == '0' && std::max(s[i], s[i + 1]) == '9';
        }
    }
    checks.report("all 5-digit numbers: exactly one in ten is valid", valid == 10000);
    checks.report("no single wrong digit is missed", missed_digit == 0);
    checks.report("a swap of neighbours is missed only for 09 and 90", missed_swap == zero_nine && zero_nine > 0);

    checks.report("the division by hand: 1101 → CRC 001, and 1101001 leaves 000",
                  xor_remainder(0b1101000, 7, 0b1011) == 1 && xor_remainder(0b1101001, 7, 0b1011) == 0);
    bool short_damage = true, long_damage = true;
    for (int n = 1; n <= 16; ++n) {  // every damage of exactly n bits: the first and the last bit are wrong
        const u64 inner = n <= 2 ? 1 : u64{1} << (n - 2), ends = n == 1 ? 1 : (u64{1} << (n - 1)) | 1;
        u64 missed = 0;
        for (u64 i = 0; i < inner; ++i) missed += xor_remainder((ends | i << 1) << 5, n + 5, 0b100000111) == 0;
        if (n <= 8)
            short_damage &= missed == 0;
        else
            long_damage &= missed * (n == 9 ? 128 : 256) == inner;
    }
    checks.report("8-bit CRC, all damage of up to 8 bits: never missed", short_damage);
    checks.report("8-bit CRC, longer damage: missed once in 128 (9 bits) or 256 times (more)", long_damage);
    checks.report("two wrong bits, 7 places apart, are missed by the divisor 1011",
                  xor_remainder(0b10000001, 8, 0b1011) == 0);
    checks.report("CRC-32 of \"123456789\" is cbf43926, the value of the standard", crc32("123456789") == 0xcbf43926u);
    Random rng(5);
    bool noticed = true;
    for (int i = 0; i < 30000; ++i) {
        std::string file = rng.randbytes(200), damaged = file;
        const std::size_t at = static_cast<std::size_t>(rng.below(196));
        const u64 flips = 1 + static_cast<u64>(rng.below(0xffffffffLL));
        for (std::size_t j = 0; j < 4; ++j)
            damaged[at + j] = static_cast<char>(static_cast<unsigned char>(damaged[at + j]) ^
                                                static_cast<unsigned char>(flips >> (8 * j) & 255));
        noticed &= crc32(file) != crc32(damaged);
    }
    checks.report("CRC-32 notices every damage inside 4 neighbouring bytes (30,000 random cases)", noticed);
    checks.report("2^32 = 4.3 billion", near(std::pow(2, 32) / 1e9, 4.29, 5e-3));
    checks.report("your turn: 19463 is valid; 1 in 10 of 5 million is 500,000",
                  luhn_ok("19463") && luhn_sum("19460") == 17 && 5000000 / 10 == 500000);
}

void practice(Checks& checks) {
    checks.section("9. Mixed practice and interview check");
    checks.report("1. 1,000 = 15 · 64 + 40", 1000 % 64 == 40);
    checks.report("2. id 1,234: counter 18, worker 6, time 4",
                  1234 % 32 == 18 && 38 % 8 == 6 && 38 / 8 == 4 && (4 * 8 + 6) * 32 + 18 == 1234);
    checks.report(
        "3. 62^6 = 5.7 · 10^10 is too small for 10^12, 62^7 is enough; 12 / 1.79 = 6.7",
        near(std::pow(62, 6) / 1e10, 5.68, 5e-3) && std::pow(62, 7) > 1e12 && near(12 / std::log10(62), 6.7, 0.01));
    checks.report("4. packet 4 is 10 after 65,530", (4 - 65530 + 65536) % 65536 == 10);
    checks.report("5. 6 → 8 partitions: 75% move; 6 → 12: half",
                  keys_that_stay(6, 8) == 6 && std::lcm(6, 8) == 24 && keys_that_stay(6, 12) * 2 == 12);
    const double pairs = 1e7 * 1e7 / 2, expected = pairs / std::pow(2, 48);
    checks.report("6. 10 million names of 48 bits: 0.18 collisions expected, probability 16%",
                  near(expected, 0.178, 5e-4) && near(1 - std::exp(-expected), 0.163, 5e-4),
                  f("{:.3f}", 1 - std::exp(-expected)));
    checks.report("7. 64 slots, jump 12: 16 slots, 48 stay unseen", walk(64, 12).size() == 16 && 64 - 16 == 48);
    checks.report("8. disk B was 0110", (0b1001 ^ 0b0011) == 0b1010 && (0b1010 ^ 0b1100) == 0b0110);
    checks.report("9. 2^1000 leaves 2 when divided by 7",
                  pow_mod(2, 1000, 7) == 2 && 1000 == 166 * 6 + 4 && 16 % 7 == 2);
    checks.report("10. 3 million / 10 = 300,000", 3000000 / 10 == 300000);
    checks.report("41 bits of milliseconds are 69.7 years", near(std::pow(2, 41) / 1000 / 86400 / 365.25, 69.7, 0.02));
    checks.report("600,000 rounds with two hashes each: about a million times the work", 600000 * 2 == 1200000);
}

}  // namespace

int main() {
    Checks checks("Number theory");
    remainders(checks);
    bases(checks);
    parity(checks);
    fixed_width(checks);
    common_factors(checks);
    hashes(checks);
    public_keys(checks);
    check_digits(checks);
    practice(checks);
    return checks.finish();
}
