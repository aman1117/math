/// Checks every formula and every number of coding/README.md. Fields, codes and losses are small enough to
/// try everything, so most checks list all cases.
///
///     ./run coding/coding_check
#include <cmath>
#include <map>
#include <set>

#include "coding/codes.hpp"
#include "common/check.hpp"
#include "common/hash.hpp"
#include "common/random.hpp"

using namespace lab;
using namespace coding;

namespace {

bool near(double a, double b, double tolerance = 1e-9) { return std::abs(a - b) <= tolerance; }

using List = std::vector<int>;

// ---------------------------------------------------------------- 1. Hamming distance

/// Does the code keep all promises of the table for its distance d, and does it fail one step later?
bool keeps_promises(const std::vector<u64>& words, int length) {
    const int d = smallest_distance(words), repair = (d - 1) / 2;
    bool ok = true, one_flip_more_fails = false, one_gap_more_fails = false;
    for (const u64 stored : words)
        for (u64 pattern = 1; pattern < u64{1} << length; ++pattern) {
            const int size = std::popcount(pattern);
            const std::vector<u64> best = nearest(words, stored ^ pattern);
            const bool repaired = best.size() == 1 && best[0] == stored,
                       filled = fitting(words, stored, pattern).size() == 1;
            if (size <= d - 1) ok &= std::find(words.begin(), words.end(), stored ^ pattern) == words.end() && filled;
            if (size <= repair) ok &= repaired;
            if (size == repair + 1) one_flip_more_fails |= !repaired;
            if (size == d) one_gap_more_fails |= !filled;
        }
    return ok && one_flip_more_fails && one_gap_more_fails;
}

/// t errors and e erasures at once, for every pattern: right whenever 2t + e < d?
bool repairs_mixed_damage(const std::vector<u64>& words, int length) {
    const int d = smallest_distance(words);
    for (const u64 stored : words)
        for (u64 gaps = 0; gaps < u64{1} << length; ++gaps)
            for (u64 flips = 0; flips < u64{1} << length; ++flips) {
                if ((flips & gaps) || 2 * std::popcount(flips) + std::popcount(gaps) >= d) continue;
                std::vector<u64> known;  // only the places that can still be read
                for (const u64 w : words) known.push_back(w & ~gaps);
                const std::vector<u64> best = nearest(known, (stored ^ flips) & ~gaps);
                if (best.size() != 1 || best[0] != (stored & ~gaps)) return false;
            }
    return true;
}

void hamming(Checks& checks) {
    checks.section("1. Hamming distance");
    const std::vector<u64> three = {0b000, 0b111};
    checks.report("010 is nearer to 000 (1 against 2), 110 is nearer to 111",
                  distance(0b010, 0) == 1 && distance(0b010, 7) == 2 && nearest(three, 0b110) == std::vector<u64>{7});
    checks.report("?0? fits only 000", fitting(three, 0, 0b101) == std::vector<u64>{0});
    checks.report("1010 and 1001 differ in 2 places", distance(0b1010, 0b1001) == 2 && (0b1010 ^ 0b1001) == 0b0011);
    std::vector<u64> hamming7, hamming8;
    for (int data = 0; data < 16; ++data) {
        hamming7.push_back(hamming_word(data));
        hamming8.push_back(hamming_word_with_parity(data));
    }
    bool table = true;
    for (const int copies : {3, 4, 5})
        table &= smallest_distance({0, (u64{1} << copies) - 1}) == copies &&
                 keeps_promises({0, (u64{1} << copies) - 1}, copies);
    checks.report("the table for d = 3, 4, 5: all patterns, and one step more fails", table);
    checks.report("Hamming's codes keep the same promises",
                  smallest_distance(hamming7) == 3 && smallest_distance(hamming8) == 4 && keeps_promises(hamming7, 7) &&
                      keeps_promises(hamming8, 8));
    bool noticed = true;
    for (const u64 w : hamming8)
        for (int p = 0; p < 8; ++p)
            for (int q = 0; q < p; ++q) {
                const u64 read = w ^ (u64{1} << p | u64{1} << q);
                noticed &= distance(nearest(hamming8, read)[0], read) == 2;
            }
    checks.report("d = 4: after two flips every code word is two steps away or more", noticed);
    checks.report("errors and erasures together: 2t + e < d",
                  repairs_mixed_damage(hamming7, 7) && repairs_mixed_damage({0, 31}, 5));
    bool triangle = true;
    for (u64 a = 0; a < 64; ++a)
        for (u64 b = 0; b < 64; ++b)
            for (u64 r = 0; r < 64; ++r) triangle &= distance(a, b) <= distance(a, r) + distance(r, b);
    checks.report("d(a, b) ≤ d(a, r) + d(r, b) for all rows of 6 bits", triangle);

    const u64 word = hamming_word(0b1011);
    checks.report("data 1011 is stored as 0110011, because 3 ⊕ 6 ⊕ 7 = 2",
                  places_text(word, 7) == "0110011" && (3 ^ 6 ^ 7) == 2 && xor_of_places(word) == 0);
    checks.report("after a flip at place 5 the places 2, 3, 5, 6, 7 give 5",
                  (0b010 ^ 0b011 ^ 0b101 ^ 0b110 ^ 0b111) == 5 && xor_of_places(word ^ 1u << 4) == 5);
    bool named = true;
    for (const u64 w : hamming7)
        for (int p = 1; p <= 7; ++p) named &= xor_of_places(w ^ u64{1} << (p - 1)) == p;
    checks.report("the XOR names the wrong place for all 16 words and 7 places", named);
    checks.report("64 data bits need 7 check bits, and one parity bit makes 8",
                  (1 << 7) >= 64 + 7 + 1 && (1 << 6) < 64 + 6 + 1);

    double p256 = 1, inside = 0;
    for (int i = 0; i < 256; ++i) p256 /= 2;
    double ways = p256;
    for (int k = 0; k <= 31; ways = ways * (256 - k) / (k + 1), ++k) inside += ways;
    checks.report("unrelated fingerprints: 32 ± 4 and 128 ± 8 bits, 31 is 12 standard deviations away",
                  near(std::sqrt(64) / 2, 4) && near(std::sqrt(256) / 2, 8) && near((128 - 31) / 8.0, 12, 0.2));
    checks.report("at most 31 of 256 by chance: 8 · 10^-38", near(inside / 1e-38, 8.28, 0.01), f("{:.2g}", inside));
    double changed = 0;
    for (int i = 0; i < 200; ++i) {
        const std::string a = sha256("picture " + std::to_string(i)), b = sha256("picturf " + std::to_string(i));
        for (std::size_t c = 0; c < 32; ++c) changed += distance(static_cast<u8>(a[c]), static_cast<u8>(b[c])) / 200.0;
    }
    checks.report("one changed letter changes half of the 256 bits of SHA-256", near(changed, 128, 3),
                  f("{:.1f} on average", changed));

    const std::vector<u64> four = {0b00000, 0b01011, 0b10101, 0b11110};
    List pairs;
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = i + 1; j < 4; ++j) pairs.push_back(distance(four[i], four[j]));
    checks.report("your turn: distances 3, 3, 4, 4, 3, 3", pairs == List{3, 3, 4, 4, 3, 3});
    checks.report("your turn: 01111 → 01011 (the others: 4, 3, 2), 1?1?0 → 11110",
                  nearest(four, 0b01111) == std::vector<u64>{0b01011} && distance(four[0], 15) == 4 &&
                      distance(four[2], 15) == 3 && distance(four[3], 15) == 2 &&
                      fitting(four, 0b10100, 0b01010) == std::vector<u64>{0b11110});
}

// ---------------------------------------------------------------- 2. finite fields

/// The rules of a field, tried on all triples. An arithmetic without inverses fails in the last line.
template <class A>
bool is_field(const A& f, int size) {
    for (int a = 0; a < size; ++a) {
        bool negative = false, inverse = a == 0;
        if (f.add(a, 0) != a || f.mul(a, 1) != a) return false;
        for (int b = 0; b < size; ++b) {
            negative |= f.add(a, b) == 0;
            inverse |= f.mul(a, b) == 1;
            if (f.add(a, b) != f.add(b, a) || f.mul(a, b) != f.mul(b, a)) return false;
            const int sum = f.add(a, b), product = f.mul(a, b);
            for (int c = 0; c < size; ++c)
                if (f.add(sum, c) != f.add(a, f.add(b, c)) || f.mul(product, c) != f.mul(a, f.mul(b, c)) ||
                    f.mul(c, sum) != f.add(f.mul(c, a), f.mul(c, b)))
                    return false;
        }
        if (!negative || !inverse) return false;
    }
    return true;
}

/// Remainder of a long division in which subtracting is XOR.
int polynomial_mod(int a, int b) {
    while (std::bit_width(static_cast<unsigned>(a)) >= std::bit_width(static_cast<unsigned>(b)))
        a ^= b << (std::bit_width(static_cast<unsigned>(a)) - std::bit_width(static_cast<unsigned>(b)));
    return a;
}
/// No divisor with a degree from 1 to half of its own. `tried` counts the candidates.
bool irreducible(int pattern, int& tried) {
    tried = 0;
    for (int q = 2;
         2 * (std::bit_width(static_cast<unsigned>(q)) - 1) <= std::bit_width(static_cast<unsigned>(pattern)) - 1;
         ++q, ++tried)
        if (polynomial_mod(pattern, q) == 0) return false;
    return true;
}
/// The product of two polynomials, not reduced.
int polynomial_times(int a, int b) {
    int r = 0;
    for (; b > 0; b >>= 1, a <<= 1) r ^= b & 1 ? a : 0;
    return r;
}

template <class A>
List line(const A& f, int start, int climb) {
    List y;
    for (int x = 0; x < 4; ++x) y.push_back(f.add(start, f.mul(climb, x)));
    return y;
}

void fields(Checks& checks) {
    checks.section("2. Finite fields");
    const Modulo m7{7}, m8{8}, m256{256};
    checks.report("the line 3, 6: 9, 12, modulo 7: 2, 5, modulo 8: 1, 4", line(m7, 3, 3) == List{3, 6, 2, 5} &&
                                                                              line(m8, 3, 3) == List{3, 6, 1, 4} &&
                                                                              3 + 2 * 3 == 9 && 3 + 3 * 3 == 12);
    checks.report("data 200 and 10 give −180 and −370", 200 + 2 * (10 - 200) == -180 && 200 + 3 * (10 - 200) == -370);
    checks.report("3 · s = 2 modulo 7 has one answer, 2 · s = 6 modulo 8 has two",
                  m7.quotients(2, 3) == List{3} && m8.quotients(6, 2) == List{3, 7} && m8.sub(4, 6) == 6);
    const List other = line(m8, 7, 7);
    checks.report("the second line 7, 6, 5, 4 agrees at x = 1 and x = 3",
                  other == List{7, 6, 5, 4} && other[1] == 6 && other[3] == 4);
    checks.report("zero divisors: 2 · 4 modulo 8, 2 · 128 modulo 256",
                  m8.mul(2, 4) == 0 && m256.mul(2, 128) == 0 && static_cast<u8>(2 * 128) == 0);
    const auto prime = [](int n) {
        for (int d = 2; d * d <= n; ++d)
            if (n % d == 0) return false;
        return n > 1;
    };
    bool between = false;
    for (int n = 252; n < 257; ++n) between |= prime(n);
    checks.report("the primes next to 256 are 251 and 257", prime(251) && prime(257) && !between);
    checks.report("6 · 3: 1100 ⊕ 0110 = 1010, ⊕ 1011 = 1",
                  (0b1100 ^ 0b0110) == 0b1010 && (0b1010 ^ 0b1011) == 1 && TINY.mul(6, 3) == 1);
    bool shuffled = true;
    std::set<int> rows_with_zero;
    for (int a = 1; a < 8; ++a) {
        std::set<int> seen;
        for (int b = 1; b < 8; ++b) {
            seen.insert(TINY.mul(a, b));
            if (m8.mul(a, b) == 0) rows_with_zero.insert(a);
        }
        shuffled &= seen == std::set<int>{1, 2, 3, 4, 5, 6, 7};
    }
    checks.report("tables: zeros only in the rows 2, 4, 6; in the new table every row has every number once",
                  shuffled && rows_with_zero == std::set<int>{2, 4, 6});
    checks.report("128 · 2 = 29, 200 · 2 = 141, 200 · 3 = 141 ⊕ 200 = 69",
                  BYTES.mul(128, 2) == 29 && BYTES.mul(200, 2) == 141 && BYTES.mul(200, 3) == 69 && (141 ^ 200) == 69 &&
                      (0x100 ^ 0x11D) == 29);

    checks.report("all rules of a field hold for GF(256), tried on all 16.7 million triples", is_field(FAST, 256));
    checks.report("also for GF(8) and for remainders modulo 2, 3, 5, 7, 11, 13",
                  is_field(TINY, 8) && is_field(Modulo{2}, 2) && is_field(Modulo{3}, 3) && is_field(Modulo{5}, 5) &&
                      is_field(m7, 7) && is_field(Modulo{11}, 11) && is_field(Modulo{13}, 13));
    checks.report("not for remainders modulo 8 and modulo 256", !is_field(m8, 8) && !is_field(m256, 256));
    bool same = true, squares = true, zero = true;
    for (int a = 0; a < 256; ++a)
        for (int b = 0; b < 256; ++b) {
            same &= FAST.mul(a, b) == BYTES.mul(a, b);
            squares &= BYTES.mul(a ^ b, a ^ b) == (BYTES.mul(a, a) ^ BYTES.mul(b, b));
            zero &= (BYTES.mul(a, b) == 0) == (a == 0 || b == 0);
        }
    checks.report("the two tables give the same products as shift and XOR, for all pairs", same);
    checks.report("squares add up: (a + b)² = a² + b², for all pairs", squares);
    checks.report("a product is 0 only if a factor is 0", zero);
    int tried = 0, tried_small = 0;
    checks.report("0x11D has no divisor among the 30 polynomials of degree 1 to 4",
                  irreducible(0x11D, tried) && tried == 30);
    checks.report("1011 divided by x or by x + 1 leaves 1",
                  polynomial_mod(0b1011, 0b10) == 1 && polynomial_mod(0b1011, 0b11) == 1);
    checks.report("0x11B and 1011 are irreducible too, 0x11C is not",
                  irreducible(0x11B, tried) && irreducible(0b1011, tried_small) && !irreducible(0x11C, tried));
    checks.report("x³ + x + 1 = (x + 1)(x² + x) + 1, so 1/6 = 3",
                  (polynomial_times(0b011, 0b110) ^ 1) == 0b1011 && TINY.inverse(6) == 3);

    const List start = {1, 2, 4, 8, 16, 32, 64, 128, 29, 58, 116, 232, 205};
    checks.report("the powers of 2 begin 1, 2, 4, ..., 116, 232, 205",
                  std::equal(start.begin(), start.end(), FAST.power.begin()));
    checks.report("2 is a generator: 255 different powers, then 1 again",
                  order(BYTES, 2) == 255 && std::set<int>(FAST.power.begin(), FAST.power.begin() + 255).size() == 255 &&
                      FAST.power[255] == 1);
    checks.report("71 = 2^253, 69 = 2^221, 474 = 255 + 219, 71 · 69 = 86",
                  FAST.exponent(71) == 253 && FAST.exponent(69) == 221 && 253 + 221 == 255 + 219 &&
                      FAST.power[219] == 86 && BYTES.mul(71, 69) == 86);
    bool inverse = true, fermat = true, divides = true;
    for (int a = 1; a < 256; ++a) {
        inverse &= BYTES.mul(a, FAST.power[static_cast<std::size_t>(255 - FAST.exponent(a))]) == 1 &&
                   FAST.div(1, a) == BYTES.inverse(a);
        fermat &= BYTES.power(a, 255) == 1;
        divides &= 255 % order(BYTES, a) == 0;
    }
    checks.report("1/a = 2^(255 − log a), and 1/2 = 142", inverse && BYTES.inverse(2) == 142);
    checks.report("a^255 = 1 for all 255 bytes, and every order divides 255 = 3 · 5 · 17",
                  fermat && divides && 3 * 5 * 17 == 255);
    std::set<int> reached;
    for (int i = 0; i < 255; ++i) reached.insert(AES_BYTES.power(2, i));
    checks.report("with 0x11B, 2 comes back after 51 steps and misses 204 bytes; 3 is a generator",
                  order(AES_BYTES, 2) == 51 && 255 - reached.size() == 204 && order(AES_BYTES, 3) == 255);
    int smallest = 0;
    for (int pattern = 0x100; pattern < 0x200 && !smallest; ++pattern)
        if (irreducible(pattern, tried) && order(Bits{8, pattern}, 2) == 255) smallest = pattern;
    checks.report("0x11D is the smallest primitive pattern with 9 bits", smallest == 0x11D);
    checks.report("0x57 · 0x13 = 0xFE in AES, 0xE0 here",
                  AES_BYTES.mul(0x57, 0x13) == 0xFE && BYTES.mul(0x57, 0x13) == 0xE0);
    checks.report("your turn: 5 · 6 = 20 ⊕ 10 = 30, 150 · 2 = 49, 1/2 = 142",
                  BYTES.mul(5, 6) == 30 && (20 ^ 10) == 30 && BYTES.mul(150, 2) == 49 && (1 ^ 0x11D) == 2 * 142);
}

// ---------------------------------------------------------------- 3. polynomials through points

/// The value of c[0] + c[1] x + c[2] x² + ...
template <class A>
int value(const A& f, const List& c, int x) {
    int y = 0;
    for (std::size_t i = c.size(); i-- > 0;) y = f.add(f.mul(y, x), c[i]);
    return y;
}

/// Calls use(c) for all lists of k numbers from 0 to size - 1.
template <class Use>
void all_lists(int size, int k, const Use& use) {
    List c(static_cast<std::size_t>(k), 0);
    while (true) {
        use(c);
        std::size_t i = 0;
        while (i < c.size() && ++c[i] == size) c[i++] = 0;
        if (i == c.size()) return;
    }
}

/// Every list of k heights at the given places belongs to exactly one polynomial of degree below k.
template <class A>
bool exactly_one(const A& f, int size, const List& places) {
    std::map<List, int> count;
    const int k = static_cast<int>(places.size());
    all_lists(size, k, [&](const List& c) {
        List heights;
        for (const int x : places) heights.push_back(value(f, c, x));
        ++count[heights];
    });
    std::size_t lists = 1;
    for (int i = 0; i < k; ++i) lists *= static_cast<std::size_t>(size);
    return count.size() == lists;  // as many different results as polynomials: each result comes once
}

/// The largest number of zeros of a polynomial whose highest power is x^degree.
template <class A>
int most_zeros(const A& f, int size, int degree) {
    int most = 0;
    all_lists(size, degree + 1, [&](const List& c) {
        if (c.back() == 0) return;
        int zeros = 0;
        for (int x = 0; x < size; ++x) zeros += value(f, c, x) == 0;
        most = std::max(most, zeros);
    });
    return most;
}

void polynomials(Checks& checks) {
    checks.section("3. Polynomials through points");
    const Ordinary plain;
    const std::vector<double> places = {1, 2, 3}, heights = {2, 3, 6}, w = weights(plain, places, 0.0);
    checks.report("weights 3, −3, 1 and the height 3 at x = 0",
                  near(w[0], 3) && near(w[1], -3) && near(w[2], 1) && near(height(plain, places, heights, 0.0), 3));
    bool switches = true, coefficients = true;
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j) switches &= near(weights(plain, places, places[j])[i], i == j);
    for (double x = -2; x < 6; x += 0.5)
        coefficients &= near(height(plain, places, heights, x), 3 - 2 * x + x * x, 1e-9);
    checks.report("each switch is 1 at its point and 0 at the others", switches);
    checks.report("the parabola is 3 − 2x + x²", coefficients);
    const Modulo m7{7}, m8{8}, m11{11};
    checks.report("modulo 7: weights 3, 4, 1, and 24 is 3", weights(m7, {1, 2, 3}, 0) == List{3, 4, 1} &&
                                                                3 * 2 + 4 * 3 + 1 * 6 == 24 &&
                                                                height(m7, {1, 2, 3}, {2, 3, 6}, 0) == 3);
    checks.report(
        "exactly one polynomial for any heights: modulo 5 and 7, GF(8), all cases",
        exactly_one(Modulo{5}, 5, {0, 2, 3, 4}) && exactly_one(m7, 7, {1, 2, 5}) && exactly_one(TINY, 8, {0, 3, 6}));
    checks.report("not modulo 8", !exactly_one(m8, 8, {1, 3}));
    checks.report("at most n zeros: all polynomials modulo 5 and 7 and in GF(8)",
                  most_zeros(Modulo{5}, 5, 3) == 3 && most_zeros(m7, 7, 1) == 1 && most_zeros(m7, 7, 2) == 2 &&
                      most_zeros(m7, 7, 3) == 3 && most_zeros(TINY, 8, 2) == 2 && most_zeros(TINY, 8, 3) == 3);
    List roots;
    for (int x = 0; x < 8; ++x)
        if (m8.mul(x, x) == 1) roots.push_back(x);
    checks.report("modulo 8, x² = 1 has the solutions 1, 3, 5, 7, and 2 · 4 = 0",
                  roots == List{1, 3, 5, 7} && m8.mul(3 - 1, 3 + 1) == 0);
    bool vandermonde = true;
    for (std::size_t r = 0; r < 3; ++r)
        vandermonde &= near(1 * 3 + places[r] * -2 + places[r] * places[r] * 1, heights[r]);
    Matrix v;
    for (int x = 0; x < 16; ++x) v.push_back({1, x, BYTES.power(x, 2), BYTES.power(x, 3)});
    for (const auto& pick : choices(16, 4)) {
        Matrix rows;
        for (const int r : pick) rows.push_back(v[static_cast<std::size_t>(r)]);
        vandermonde &= rank(FAST, rows) == 4;
    }
    checks.report("the Vandermonde table gives 2, 3, 6; any 4 of 16 rows in GF(256) are independent", vandermonde);

    checks.report("shares of the secret 3: 6, 2, 5", line(m7, 3, 3) == List{3, 6, 2, 5});
    bool nothing = true;  // for each pair of shares, every secret fits with exactly one parabola
    for (int y1 = 0; y1 < 7; ++y1)
        for (int y2 = 0; y2 < 7; ++y2) {
            List fits(7, 0);
            all_lists(7, 3, [&](const List& c) {
                if (value(m7, c, 1) == y1 && value(m7, c, 2) == y2) ++fits[static_cast<std::size_t>(c[0])];
            });
            nothing &= fits == List(7, 1);
        }
    for (int s = 0; s < 7; ++s) nothing &= m7.add(s, m7.sub(6, s)) == 6;
    checks.report("one point less than needed: every secret fits exactly once (lines and parabolas)", nothing);
    bool leak = true;
    for (int secret = 0; secret < 10; ++secret)
        for (int climb = 0; climb < 10; ++climb) leak &= (secret + 2 * climb) % 2 == secret % 2;
    checks.report("with whole numbers the point x = 2 tells if the secret is even", leak);
    checks.report("your turn: 9 / 3 = 3 modulo 11, the secret is 1", m11.sub(5, 7) == 9 && m11.div(9, 3) == 3 &&
                                                                         height(m11, {2, 5}, {7, 5}, 0) == 1 &&
                                                                         m11.add(1, m11.mul(5, 3)) == 5);
}

// ---------------------------------------------------------------- 4. Reed-Solomon

/// Store data with a code, lose every set of m shards, rebuild with the inverse table, compare.
bool rebuilds_everything(const Matrix& code, int k, int m, Random& rng) {
    List data;
    for (int i = 0; i < k; ++i) data.push_back(static_cast<int>(rng.below(256)));
    List stored;
    for (const auto& row : code) stored.push_back(weighted_sum(FAST, row, data));
    for (const auto& lost : choices(k + m, m)) {
        List left;
        for (int i = 0; i < k + m; ++i)
            if (std::find(lost.begin(), lost.end(), i) == lost.end())
                left.push_back(stored[static_cast<std::size_t>(i)]);
        const Matrix back = inverse(FAST, without(code, lost));
        for (std::size_t j = 0; j < data.size(); ++j)
            if (weighted_sum(FAST, back[j], left) != data[j]) return false;
    }
    return true;
}

void reed_solomon(Checks& checks, Random& rng) {
    checks.section("4. Reed-Solomon");
    const List four = {69, 101, 5, 37};
    checks.report("69 and 101: one step is 32, further points 5 and 37",
                  (69 ^ 101) == 32 && (69 ^ BYTES.mul(2, 32)) == 5 && (69 ^ BYTES.mul(3, 32)) == 37 &&
                      BYTES.mul(2, 32) == 64 && BYTES.mul(3, 32) == 96);
    bool all_six = true;
    for (const auto& pair : choices(4, 2))
        for (int x = 0; x < 4; ++x)
            all_six &=
                height(FAST, pair, {four[static_cast<std::size_t>(pair[0])], four[static_cast<std::size_t>(pair[1])]},
                       x) == four[static_cast<std::size_t>(x)];
    checks.report("every pair of the four disks gives everything back", all_six && choices(4, 2).size() == 6);
    const auto text = cut("Erasure codes save $$$!", 4);
    const List column = {text[0][0], text[1][0], text[2][0], text[3][0]};
    const Matrix curve = curve_code(4, 2), cauchy = cauchy_code(4, 2);
    checks.report("the first column 69, 101, 115, 32 gets 94 and 73",
                  column == List{69, 101, 115, 32} && text[0].size() == 6 &&
                      weighted_sum(FAST, curve[4], column) == 94 && weighted_sum(FAST, curve[5], column) == 73);
    checks.report("blob storage: 1/4, 1/5, 1/6, 1/7 = 71, 167, 122, 186", cauchy[4] == List{71, 167, 122, 186});
    checks.report("86 ⊕ 234 ⊕ 109 ⊕ 222 = 15, and the other one is 213",
                  BYTES.mul(71, 69) == 86 && BYTES.mul(167, 101) == 234 && BYTES.mul(122, 115) == 109 &&
                      BYTES.mul(186, 32) == 222 && (86 ^ 234 ^ 109 ^ 222) == 15 &&
                      weighted_sum(FAST, cauchy[5], column) == 213);
    checks.report("108 · 15 = 94 and 108 · 213 = 73", BYTES.mul(108, 15) == 94 && BYTES.mul(108, 213) == 73);
    const Matrix back = inverse(FAST, without(cauchy, {1, 4}));
    checks.report("the row for disk 1 is 166, 210, 245, 4: 246 ⊕ 43 ⊕ 203 ⊕ 115 = 101",
                  back[1] == List{166, 210, 245, 4} && BYTES.mul(166, 69) == 246 && BYTES.mul(210, 115) == 43 &&
                      BYTES.mul(245, 32) == 203 && BYTES.mul(4, 213) == 115 && (246 ^ 43 ^ 203 ^ 115) == 101);

    bool rebuilt = true;
    for (const auto& [k, m] : {std::pair{4, 2}, {6, 3}, {10, 4}})
        rebuilt &=
            rebuilds_everything(curve_code(k, m), k, m, rng) && rebuilds_everything(cauchy_code(k, m), k, m, rng);
    checks.report("RS(4, 2), RS(6, 3), RS(10, 4): every loss of m shards is rebuilt, for both tables",
                  rebuilt && choices(14, 4).size() == 1001);
    checks.report("one loss more is always fatal",
                  fatal_losses(FAST, curve, 3).size() == choices(6, 3).size() &&
                      fatal_losses(FAST, cauchy_code(6, 3), 4).size() == choices(9, 4).size());
    // Every stored shard of the Cauchy code is a height of one curve, times a fixed factor.
    bool factors = true;
    const int k = 10;
    List places(k), data, heights;
    std::iota(places.begin(), places.end(), 0);
    for (int j = 0; j < k; ++j) {
        int w = 1;
        for (int i = 0; i < k; ++i)
            if (i != j) w = FAST.mul(w, i ^ j);
        data.push_back(static_cast<int>(rng.below(256)));
        heights.push_back(FAST.mul(w, data.back()));
    }
    const Matrix ten = cauchy_code(k, 4);
    for (int x = k; x < k + 4; ++x) {
        int all = 1;
        for (int i = 0; i < k; ++i) all = FAST.mul(all, x ^ i);
        factors &= FAST.mul(all, weighted_sum(FAST, ten[static_cast<std::size_t>(x)], data)) ==
                   height(FAST, places, heights, x);
    }
    checks.report("1 / (x + y) is the curve code with one fixed factor per shard (10 + 4)", factors);

    checks.report("bytes per byte: 3, 1.33, 1.5, 1.5, 1.4, 1.18, 1.8",
                  near(3 / 1.0, 3) && near(4 / 3.0, 1.33, 5e-3) && near(6 / 4.0, 1.5) && near(9 / 6.0, 1.5) &&
                      near(14 / 10.0, 1.4) && near(20 / 17.0, 1.18, 5e-3) && near(18 / 10.0, 1.8));
    checks.report("20 + 4 costs 1.2; Aurora can lose 6 − 3 = 3 copies", near(24 / 20.0, 1.2) && 6 - 3 == 3);
    const Matrix copies = curve_code(1, 2);
    checks.report("k = 1: all three shards are equal", copies == Matrix{{1}, {1}, {1}});
    Matrix parity = identity(3);
    parity.push_back({1, 1, 1});
    checks.report("m = 1: the plain XOR survives any loss", fatal_losses(FAST, parity, 1).empty());
    int lightest = 99;  // the difference of two stored columns is a stored column too, so look at all columns except 0
    for (int a = 0; a < 256; ++a)
        for (int b = 0; b < 256; ++b)
            if (a || b) {
                const Matrix two = {{1, 0}, {0, 1}, weights(FAST, {0, 1}, 2), weights(FAST, {0, 1}, 3)};
                int weight = 0;
                for (const auto& row : two) weight += weighted_sum(FAST, row, {a, b}) != 0;
                lightest = std::min(lightest, weight);
            }
    checks.report("the distance of 2 + 2 is m + 1 = 3, over all 65,536 columns", lightest == 3);
    bool found = true;  // one wrong byte at an unknown place: only one line has three disks on it
    for (std::size_t bad = 0; bad < 4; ++bad)
        for (int wrong = 0; wrong < 256; ++wrong) {
            List read = four;
            if (wrong == four[bad]) continue;
            read[bad] = wrong;
            std::set<List> good;
            for (const auto& pair : choices(4, 2)) {
                List y;
                int agree = 0;
                for (int x = 0; x < 4; ++x) {
                    y.push_back(
                        height(FAST, pair,
                               {read[static_cast<std::size_t>(pair[0])], read[static_cast<std::size_t>(pair[1])]}, x));
                    agree += y.back() == read[static_cast<std::size_t>(x)];
                }
                if (agree >= 3) good.insert(y);
            }
            found &= good == std::set<List>{four};
        }
    checks.report("one unknown error in 2 + 2 is repaired, whatever and wherever it is", found);
    checks.report("50 wrong bytes in a QR code need 100 extra ones", 100 / 2 == 50);

    checks.report("data as coefficients: 0 of 15 and 0 of 84 losses are fatal, but 15 of 1,001",
                  fatal_losses(FAST, careless_code(4, 2), 2).empty() &&
                      fatal_losses(FAST, careless_code(6, 3), 3).empty() &&
                      fatal_losses(FAST, careless_code(10, 4), 4).size() == 15);
    const Modulo m7{7};
    checks.report("the counterexample modulo 7: x = 1 and x = 6 know only c0 + c2",
                  m7.mul(6, 6) == 1 && rank(m7, {{0, 1, 0}, {1, 1, 1}, {1, 6, 1}}) == 2);
    Matrix wrapped = identity(10);  // uint8_t: whole-number weights; only odd determinants can be undone modulo 256
    std::vector<double> at(10);
    std::iota(at.begin(), at.end(), 0.0);
    for (int x = 10; x < 14; ++x) {
        wrapped.emplace_back();
        for (const double w : weights(Ordinary{}, at, static_cast<double>(x)))
            wrapped.back().push_back(static_cast<int>(floormod(static_cast<i64>(std::llround(w)), 2)));
    }
    checks.report("with uint8_t, 857 of 1,001 losses are fatal", fatal_losses(Modulo{2}, wrapped, 4).size() == 857);
    checks.report("your turn: 10 and 7 get 16 and 29, one step is 23 / 3 = 13",
                  height(FAST, {0, 1}, {10, 7}, 2) == 16 && height(FAST, {0, 1}, {10, 7}, 3) == 29 &&
                      BYTES.mul(2, 13) == 26 && BYTES.mul(3, 13) == 23 && (7 ^ 16) == 23 &&
                      height(FAST, {1, 2}, {7, 16}, 0) == 10);
    checks.report("your turn: 1.25 bytes per byte and 3 losses need k = 12", near(15 / 12.0, 1.25) && 14 / 11.0 > 1.25);
}

// ---------------------------------------------------------------- 5. the price of repair

void repair(Checks& checks, Random& rng) {
    checks.section("5. The price of repair");
    const auto parts = [](double d, double k) { return d / (d - k + 1); };
    checks.report("a disk with 20 TB: 200 TB for RS(10, 4)", 20 * 10 == 200);
    checks.report("100 helpers with 50 MB/s: 1.1 hours for 20 TB, 11 hours for 200 TB",
                  near(20e12 / (100 * 50e6) / 3600, 1.1, 0.02) && near(20e12 / (100 * 50e6), 4000) &&
                      near(200e12 / (100 * 50e6) / 3600, 11, 0.2));
    checks.report("d / (d − k + 1): 13 / 4 = 3.25, 3 / 2 = 1.5, and k helpers send k shards",
                  near(parts(13, 10), 3.25) && near(parts(3, 2), 1.5) && near(parts(10, 10), 10));

    bool unequal =
        true;  // parts of different sizes: scale them so that the d - k + 1 smallest ones bring just one shard
    for (int run = 0; run < 2000; ++run) {
        const int k = static_cast<int>(rng.randint(1, 12)), d = k + static_cast<int>(rng.randint(0, 6));
        std::vector<double> part;
        for (int i = 0; i < d; ++i) part.push_back(rng.random() + 0.01);
        std::sort(part.begin(), part.end());
        const double smallest = std::accumulate(part.begin(), part.begin() + (d - k + 1), 0.0),
                     all = std::accumulate(part.begin(), part.end(), 0.0);
        unequal &= all / smallest >= parts(d, k) - 1e-9;
    }
    checks.report("parts of different sizes never send less than d / (d − k + 1)", unequal);

    const Matrix azure = local_groups_code();
    List data, stored;
    for (int i = 0; i < 12; ++i) data.push_back(static_cast<int>(rng.below(256)));
    for (const auto& row : azure) stored.push_back(weighted_sum(FAST, row, data));
    bool group = true;
    for (int g = 0; g < 2; ++g) {
        List members;
        for (int j = 0; j < 6; ++j) members.push_back(6 * g + j);
        members.push_back(12 + g);
        for (const int lost : members) {
            int sum = 0;
            for (const int other : members)
                if (other != lost) sum ^= stored[static_cast<std::size_t>(other)];
            group &= sum == stored[static_cast<std::size_t>(lost)];
        }
    }
    checks.report("a lost shard of a group is the XOR of the 6 others", group);
    checks.report("the average over 16 shards is 6.75",
                  near((14 * 6 + 2 * 12) / 16.0, 6.75) && near(16 / 12.0, 1.33, 5e-3));
    checks.report("Azure's code survives any 1, 2 or 3 losses", fatal_losses(FAST, azure, 1).empty() &&
                                                                    fatal_losses(FAST, azure, 2).empty() &&
                                                                    fatal_losses(FAST, azure, 3).empty());
    const auto fatal = fatal_losses(FAST, azure, 4);
    checks.report("and 1,568 of 1,820 losses of 4, that is 86%",
                  choices(16, 4).size() == 1820 && 1820 - fatal.size() == 1568 && near(1568 / 1820.0, 0.86, 5e-3) &&
                      near(252 / 1820.0, 0.14, 5e-3));
    bool sums_decide = true;  // two data shards lost in each group, for good and bad choices of the fixed bytes
    int equal_sums = 0;
    for (int run = 0; run < 20; ++run) {
        List alpha;
        for (const i64 i : rng.sample_indices(255, 12)) alpha.push_back(static_cast<int>(i) + 1);
        Matrix code = local_groups_code();
        for (std::size_t j = 0; j < 12; ++j) {
            code[14][j] = alpha[j];
            code[15][j] = FAST.mul(alpha[j], alpha[j]);
        }
        for (const auto& first : choices(6, 2))
            for (const auto& second : choices(6, 2)) {
                const List lost = {first[0], first[1], second[0] + 6, second[1] + 6};
                const int u = alpha[static_cast<std::size_t>(lost[0])] ^ alpha[static_cast<std::size_t>(lost[1])],
                          v = alpha[static_cast<std::size_t>(lost[2])] ^ alpha[static_cast<std::size_t>(lost[3])];
                equal_sums += u == v;
                sums_decide &= (rank(FAST, without(code, lost)) == 12) == (u != v);
            }
    }
    checks.report("two lost per group come back exactly if the two sums differ", sums_decide && equal_sums > 0,
                  f("{} of 4,500 cases with equal sums", equal_sums));
    Matrix seven;  // a whole group and 5 other shards: 12 shards that know only 11
    for (const int i : {0, 1, 2, 3, 4, 5, 12, 6, 7, 8, 9, 10}) seven.push_back(azure[static_cast<std::size_t>(i)]);
    checks.report("a whole group and 5 more shards know only 11 shards", rank(FAST, seven) == 11);

    // Four disks with two numbers each. A row holds the factors of a1, a2, b1, b2.
    const std::vector<Matrix> disks = {{{1, 0, 0, 0}, {0, 1, 0, 0}},
                                       {{0, 0, 1, 0}, {0, 0, 0, 1}},
                                       {{1, 0, 1, 0}, {0, 1, 0, 1}},
                                       {{0, 1, 1, 0}, {1, 1, 0, 1}}};
    bool any_two = true;
    for (const auto& pair : choices(4, 2)) {
        Matrix rows = disks[static_cast<std::size_t>(pair[0])];
        for (const auto& row : disks[static_cast<std::size_t>(pair[1])]) rows.push_back(row);
        any_two &= rank(Modulo{101}, rows) == 4 && rank(FAST, rows) == 4;
    }
    checks.report("four disks with two numbers each: any two give all four numbers", any_two);
    bool three = true;
    for (int run = 0; run < 100; ++run) {
        const i64 a1 = rng.below(100), a2 = rng.below(100), b1 = rng.below(100), b2 = rng.below(100);
        const i64 p1 = a1 + b1, p2 = a2 + b2, q1 = a2 + b1, q2 = a1 + a2 + b2;
        three &= p2 - b2 == a2 && q2 - p2 == a1;         // disk 1 from b2, p2, q2
        three &= p2 - a2 == b2 && q1 - a2 == b1;         // disk 2 from a2, p2, q1
        three &= a1 + b1 == p1 && q2 - a1 == p2;         // disk 3 from a1, b1, q2
        three &= p2 + (b1 - b2) == q1 && a1 + p2 == q2;  // disk 4 from a1, p2 and the difference b1 - b2
    }
    checks.report("each of the four disks can be rebuilt from three numbers", three);
    checks.report("the example: 7, 3, 5, 6, then a2 = 3 − 2 and a1 = 6 − 3",
                  3 + 4 == 7 && 1 + 2 == 3 && 1 + 4 == 5 && 3 + 1 + 2 == 6 && 3 - 2 == 1 && 6 - 3 == 3);
    checks.report("your turn: 96, 192, 96 and 42.7 TB",
                  16 * 6 == 96 && 16 * 12 == 192 && near(16 * parts(8, 6), 42.7, 0.05));
}

// ---------------------------------------------------------------- the practice

void practice(Checks& checks) {
    checks.section("6. Mixed practice");
    checks.report("204,179 bytes with RS(4, 2): about 306,269", near(204179 * 1.5, 306268.5));
    checks.report("fingerprints 1011 0010 and 1001 0110 differ in 2 bits",
                  distance(0b10110010, 0b10010110) == 2 && (0b10110010 ^ 0b10010110) == 0b00100100);
    checks.report("the line through (1, 4) and (3, 0) modulo 7 starts at 6",
                  height(Modulo{7}, {1, 3}, {4, 0}, 0) == 6 && Modulo{7}.quotients(3, 2) == List{5});
    int extra = 1;
    while (extra < (10 + extra + 2) / 3) ++extra;
    checks.report("10 data shards in 3 zones: 4 extra shards are too few, 5 are enough",
                  (14 + 2) / 3 == 5 && extra == 5);
    checks.report("four wrong shards of RS(10, 4): 4 with checksums, 2 without", (5 - 1) / 2 == 2);
    double down = 0;
    for (const auto& [ways, n] : {std::pair{20.0, 3}, {15.0, 4}, {6.0, 5}, {1.0, 6}})
        down += ways * std::pow(0.01, n) * std::pow(0.99, 6 - n);
    checks.report("disks down 1% of the time: 1e-6 against 1.9e-5, about 20 times",
                  near(std::pow(0.01, 3), 1e-6) && near(20 * 1e-6 * std::pow(0.99, 3), 1.9e-5, 5e-7) &&
                      near(down / 1e-6, 20, 0.6),
                  f("{:.3g}", down));
    List solutions;
    for (int x = 0; x < 256; ++x)
        if ((x ^ BYTES.mul(2, x)) == 5) solutions.push_back(x);
    checks.report("x ⊕ 2x = 5 has the one solution 3", solutions == List{3} && BYTES.mul(3, 3) == 5);
    checks.report("64 random bits: 32 ± 4, and 3 is 7.25 standard deviations below",
                  near(std::sqrt(64 / 4.0), 4) && near((3 - 32) / 4.0, -7.25));
    checks.report("1.25 bytes per byte and 4 losses: k = 16, and 160 TB for 10 TB",
                  near(20 / 16.0, 1.25) && 19 / 15.0 > 1.25 && 16 * 10 == 160);
}

}  // namespace

int main() {
    Checks checks("Coding");
    Random rng(1);
    hamming(checks);
    fields(checks);
    polynomials(checks);
    reed_solomon(checks, rng);
    repair(checks, rng);
    practice(checks);
    return checks.finish();
}
