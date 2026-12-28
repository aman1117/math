#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include "coding/codes.hpp"
#include "review/problem.hpp"

namespace coding {

using review::Problem;

/// Most answers here are whole numbers and must be exact: 7 is right, 8 is wrong.
constexpr double EXACT = 1e-4;

inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }

/// "1100 1000": a byte in base 2, with a gap in the middle.
inline std::string byte_text(int x) { return binary(x >> 4, 4) + " " + binary(x & 15, 4); }

// ---------------------------------------------------------------- Hamming distance

inline Problem bits_that_differ(Random& rng) {
    const int a = pick(rng, 0, 255), b = a ^ pick(rng, 1, 255), x = distance(static_cast<u64>(a), static_cast<u64>(b));
    return {f("What is the Hamming distance of these two rows of bits?\n{}\n{}", byte_text(a), byte_text(b)),
            static_cast<double>(x), "",
            f("XOR writes a 1 where they differ: {}.\nCount the ones: {}.", byte_text(a ^ b), x), EXACT};
}

inline Problem what_a_distance_buys(Random& rng) {
    const int d = pick(rng, 3, 13), kind = pick(rng, 0, 2);
    const std::string start = f("Any two code words of a code differ in at least {} places. ", d);
    if (kind == 0)
        return {start + "How many wrong bits, at places that nobody knows, can it always repair?",
                static_cast<double>((d - 1) / 2), "",
                f("With t wrong bits the stored word is t steps away and every other one at least {} − t.\nThe stored "
                  "word is the nearest one if 2t < {}, so t = {}.",
                  d, d, (d - 1) / 2),
                EXACT};
    if (kind == 1)
        return {start + "Some bits are missing, and you know which ones. How many missing bits can it always fill in?",
                static_cast<double>(d - 1), "",
                f("Two code words that agree in all other places would differ only in the missing ones.\nWith fewer "
                  "than {} missing places that is impossible, so {}.",
                  d, d - 1),
                EXACT};
    return {start + "How many flipped bits does it always notice (without repairing them)?", static_cast<double>(d - 1),
            "",
            f("Damage goes unnoticed only if it leads to another code word. That takes at least {} flips.\nSo up to {} "
              "flips are always noticed.",
              d, d - 1),
            EXACT};
}

inline Problem error_or_erasure(Random& rng) {
    const int choice = pick(rng, 0, 2);
    if (choice == 0)
        return {"A disk returns a block with a wrong checksum. What is this for the code that protects the data?",
                0,
                "",
                "The checksum tells you WHICH block is bad. Ignore its content: the value is missing at a known place, "
                "exactly as if the disk were dead.",
                0.02,
                {"An erasure: a missing value at a known place.", "An error: a wrong value at an unknown place.",
                 "Nothing: the block can still be used.", "Two errors, because the checksum is wrong too."}};
    if (choice == 1)
        return {
            "A bad connection flips two bits of a message, and nobody knows where. The code has distance 4. What can "
            "the receiver do?",
            0,
            "",
            "Distance 4 notices up to 3 flips and repairs 1. After 2 flips the word can be equally near to two code "
            "words.",
            0.02,
            {"Notice that something is wrong, but not repair it.", "Repair both bits.",
             "Nothing, the damage stays invisible.", "Repair one of the two bits."}};
    return {"You want to know if two pictures are almost the same. Which numbers do you compare?",
            0,
            "",
            "A perceptual fingerprint changes only a few bits when the picture changes a little. A cryptographic hash "
            "changes half of its bits after every change.",
            0.02,
            {"The Hamming distance of two perceptual fingerprints.", "The Hamming distance of two SHA-256 hashes.",
             "Whether two SHA-256 hashes are equal.", "Whether two perceptual fingerprints are equal."}};
}

// ---------------------------------------------------------------- finite fields

inline Problem byte_product(Random& rng) {
    const int a = pick(rng, 128, 255), factor = pick(rng, 2, 3), twice = BYTES.mul(2, a), x = BYTES.mul(factor, a);
    std::string solution = f("Shift: {} becomes 1 {}. That is 9 bits, so XOR with 1 0001 1101: {} = {}.", byte_text(a),
                             byte_text(a << 1 & 255), byte_text(twice), twice);
    if (factor == 3) solution += f("\n3 = 2 ⊕ 1, so add the number itself: {} ⊕ {} = {}.", twice, a, x);
    return {f("In GF(256) with the pattern 0x11D (1 0001 1101), how much is {} · {}?  ({} is {}.)", factor, a, a,
              byte_text(a)),
            static_cast<double>(x), "", solution, EXACT};
}

inline Problem divide_modulo(Random& rng) {
    const int p = rng.choice(std::vector<int>{5, 7, 11, 13, 17}), b = pick(rng, 2, p - 1), a = pick(rng, 1, p - 1),
              x = Modulo{p}.div(a, b);
    return {f("Work with remainders modulo {}. How much is {} divided by {}? (A whole number from 0 to {}.)", p, a, b,
              p - 1),
            static_cast<double>(x), "",
            f("Look for the number s with {} · s = {} modulo {}.\ns = {} fits: {} · {} = {} = {} · {} + {}. It is the "
              "only one, because {} is a prime.",
              b, a, p, x, b, x, b * x, b * x / p, p, a, p),
            EXACT};
}

inline Problem how_many_lines(Random& rng) {
    const int m = rng.choice(std::vector<int>{8, 12, 16, 20, 24, 32, 256}), steps = pick(rng, 2, 7),
              g = std::gcd(steps, m), rise = g * pick(rng, 1, m / g - 1);
    return {f("The heights of a line are stored modulo {}. Two points are left, {} steps apart, and the line climbs {} "
              "between them. How many different lines go through both points? (Count the s from 0 to {} with "
              "{} · s = {} modulo {}.)",
              m, steps, rise, m - 1, steps, rise, m),
            static_cast<double>(g), "",
            g == 1
                ? f("{} and {} have no common divisor except 1. So {} · s takes every value exactly once: 1 line.",
                    steps, m, steps)
                : f("The largest common divisor of {} and {} is {}. Adding {} / {} = {} to s adds {} · {}, a multiple "
                    "of {}: nothing changes.\nSo {} different s fit, and nobody knows which line was stored.",
                    steps, m, g, m, g, m / g, steps, m / g, m, g),
            EXACT};
}

inline Problem add_exponents(Random& rng) {
    const int i = pick(rng, 100, 254), j = pick(rng, 100, 254), x = (i + j) % 255 == 0 ? 0 : (i + j) % 255;
    return {f("In GF(256) the powers of 2 come back to 1 after 255 steps. Which exponent e from 0 to 254 fits: 2^{} · "
              "2^{} = 2^e?",
              i, j),
            static_cast<double>(x), "",
            f("Exponents add up: {} + {} = {}.\n255 steps are a full round, so take the remainder modulo 255: {}.", i,
              j, i + j, x),
            EXACT};
}

// ---------------------------------------------------------------- polynomials through points

inline Problem two_shares(Random& rng) {
    const int p = rng.choice(std::vector<int>{7, 11, 13}), x1 = pick(rng, 1, 3), x2 = x1 + pick(rng, 1, 3),
              secret = pick(rng, 0, p - 1), climb = pick(rng, 1, p - 1);
    const Modulo m{p};
    const int y1 = m.add(secret, m.mul(climb, x1)), y2 = m.add(secret, m.mul(climb, x2)), rise = m.sub(y2, y1);
    const auto reduced = [&](int x) {
        return x >= 0 && x < p ? f("{}", x) : f("{}, that is {} modulo {}", x, floormod(x, p), p);
    };
    return {f("A secret is the height at x = 0 of a line modulo {}. Ana has the point x = {} with the height {}, Ben "
              "has x = {} with {}. What is the secret?",
              p, x1, y1, x2, y2),
            static_cast<double>(secret), "",
            f("From Ana to Ben the line climbs {} − {} = {}, in {} step{}.\nOne step is {} divided by {}, that is {}, "
              "because {} · {} = {}.\n{} step{} back from Ana: {} − {} · {} = {}.",
              y2, y1, reduced(y2 - y1), x2 - x1, x2 - x1 == 1 ? "" : "s", rise, x2 - x1, climb, x2 - x1, climb,
              reduced((x2 - x1) * climb), x1, x1 == 1 ? "" : "s", y1, x1, climb, reduced(y1 - x1 * climb)),
            EXACT};
}

inline Problem lost_height(Random& rng) {
    const int a = pick(rng, 1, 20), b = pick(rng, 1, 20), c = pick(rng, 1, 20), x = 3 * a - 3 * b + c;
    return {f("A parabola has the heights {}, {} and {} at x = 1, 2 and 3. What is its height at x = 0?", a, b, c),
            static_cast<double>(x), "",
            f("The three switches have the values 3, −3 and 1 at x = 0.\n3 · {} − 3 · {} + 1 · {} = {}", a, b, c, x),
            EXACT};
}

inline Problem shares_of_a_key(Random& rng) {
    const int need = pick(rng, 2, 6), people = need + pick(rng, 1, 6);
    if (pick(rng, 0, 1))
        return {f("A key is the height at x = 0 of a random polynomial of degree at most {} in a finite field. {} "
                  "people get one point each. How many of them may lose their point, if the others must still be able "
                  "to find the key?",
                  need - 1, people),
                static_cast<double>(people - need), "",
                f("A polynomial of degree at most {} has {} coefficients, so {} points fix it.\n{} − {} = {}", need - 1,
                  need, need, people, need, people - need),
                EXACT};
    return {
        f("A key is the height at x = 0 of a random polynomial of degree at most {} in a finite field. {} people get "
          "one point each. How many of them can meet and still know nothing about the key?",
          need - 1, people),
        static_cast<double>(need - 1), "",
        f("{} points fix the polynomial. With {}, every key still fits with exactly one polynomial.", need, need - 1),
        EXACT};
}

// ---------------------------------------------------------------- Reed-Solomon

inline Problem bytes_on_disk(Random& rng) {
    const int k = pick(rng, 4, 20), m = pick(rng, 2, 6), data = pick(rng, 2, 90);
    const double x = static_cast<double>(data) * (k + m) / k;
    return {f("{} PB of data are cut into {} data shards with {} extra shards, RS({}, {}). How many PB of disk do you "
              "need?",
              data, k, m, k, m),
            x, "PB",
            f("Bytes per byte: ({} + {}) / {} = {:.4g}.\n{} · {} / {} = {:.4g} PB. Copies that survive the same {} "
              "losses would need {} PB.",
              k, m, k, static_cast<double>(k + m) / k, data, k + m, k, x, m, data * (m + 1))};
}

inline Problem two_more_disks(Random& rng) {
    const int a = pick(rng, 1, 63), b = a ^ pick(rng, 1, 63), at = pick(rng, 2, 3), step = a ^ b,
              x = height(FAST, {0, 1}, {a, b}, at);
    std::string product = at == 2 ? f("2 · {} = {}", step, 2 * step)
                                  : f("3 · {} = {} ⊕ {} = {}", step, 2 * step, step, BYTES.mul(3, step));
    return {f("Two data bytes, {} and {}, are the heights of a line at x = 0 and x = 1 in GF(256). Which byte goes to "
              "the disk at x = {}? ({} is {}, {} is {}.)",
              a, b, at, a, byte_text(a), b, byte_text(b)),
            static_cast<double>(x), "",
            f("One step is {} ⊕ {} = {}.\n{}\n{} ⊕ {} = {}", a, b, step, product, a, BYTES.mul(at, step), x), EXACT};
}

inline Problem a_zone_is_gone(Random& rng) {
    const int zones = pick(rng, 3, 6), each = pick(rng, 2, 5), more = pick(rng, 0, 4),
              m = std::min(each + more, zones * each - 2), k = zones * each - m, x = m - each;
    return {f("RS({}, {}) is spread evenly over {} zones. One whole zone burns down. How many more disks may die "
              "without any data being lost?",
              k, m, zones),
            static_cast<double>(x), "",
            f("{} shards in {} zones: {} per zone.\nThe code survives {} losses, and the zone has used {} of them. {} "
              "− {} = {}",
              k + m, zones, each, m, each, m, each, x),
            EXACT};
}

inline Problem rotten_shards(Random& rng) {
    const int k = pick(rng, 4, 20), m = pick(rng, 2, 9);
    const bool known = pick(rng, 0, 2) == 0;
    return {
        f("Data is stored with RS({}, {}). Some shards come back with wrong bytes, {}. How many wrong shards can "
          "always be repaired?",
          k, m, known ? "and a checksum tells you which ones" : "and there are no checksums"),
        static_cast<double>(known ? m : m / 2), "",
        known ? f("Shards with a wrong checksum are erasures. The code fills in as many as it has extra shards: {}.", m)
              : f("The distance of the code is {} + 1 = {}. Errors at unknown places cost twice as much as erasures: "
                  "{} / 2, rounded down, is {}.",
                  m, m + 1, m, m / 2),
        EXACT};
}

// ---------------------------------------------------------------- the price of repair

inline Problem repair_traffic(Random& rng) {
    const int disk = pick(rng, 4, 30), k = pick(rng, 4, 20), m = pick(rng, 2, 5), x = disk * k;
    return {f("A disk with {} TB of shards dies. The data is stored with RS({}, {}). How many TB must be read from "
              "other disks to rebuild it?",
              disk, k, m),
            static_cast<double>(x), "TB",
            f("Every lost byte is a height of a curve with {} coefficients, so {} other bytes must be read.\n{} · {} = "
              "{} TB. The {} extra shards make no difference.",
              k, k, disk, k, x, m),
            EXACT};
}

inline Problem repair_hours(Random& rng) {
    const int disk = pick(rng, 2, 12) * 2, k = pick(rng, 4, 17), helpers = pick(rng, 2, 20) * 10,
              speed = pick(rng, 2, 10) * 10;
    const double x = disk * 1e6 * k / (static_cast<double>(helpers) * speed) / 3600;
    return {f("A disk with {} TB dies, and the code has {} data shards. {} disks help, and each of them reads {} MB "
              "per second for the repair. How many hours does it take?",
              disk, k, helpers, speed),
            x, "hours",
            f("Read {} · {} = {} TB, that is {:,} MB.\nTogether the helpers read {:,} MB per second: {:,.0f} seconds, "
              "or {:.4g} hours.",
              disk, k, disk * k, disk * k * 1000000, helpers * speed, x * 3600, x)};
}

inline Problem parts_from_helpers(Random& rng) {
    const int k = pick(rng, 4, 16), m = pick(rng, 2, 6), d = k + m - 1;
    const double x = static_cast<double>(d) / (d - k + 1);
    return {f("A regenerating code has {} data and {} extra shards. One shard is lost, and all {} other disks help. "
              "How much must travel, at least? (All parts together, in shards. It need not be a whole number.)",
              k, m, d),
            x, "shards",
            f("The limit is d / (d − k + 1) with d = {} helpers:\n{} / ({} − {} + 1) = {} / {} = {:.4g}. Plain "
              "Reed-Solomon needs {}.",
              d, d, d, k, d, d - k + 1, x, k)};
}

inline Problem local_repair(Random& rng) {
    const int size = pick(rng, 3, 8), groups = pick(rng, 2, 4), global = pick(rng, 1, 3), k = size * groups,
              n = k + groups + global;
    const double x = static_cast<double>((k + groups) * size + global * k) / n;
    return {f("{} data shards form {} groups of {}. Every group has one XOR shard of its own, and {} more shard{} over "
              "all data. One of the {} shards dies, each one with the same chance. How many shards are read on average "
              "to rebuild it?",
              k, groups, size, global, global == 1 ? " runs" : "s run", n),
            x, "shards",
            f("{} shards belong to a group: read the {} others of the group.\n{} belong{} to no group: read {} data "
              "shards.\n({} · {} + {} · {}) / {} = {:.4g}",
              k + groups, size, global, global == 1 ? "s" : "", k, k + groups, size, global, k, n, x)};
}

inline std::vector<review::Kind> problems() {
    return {{"coding#hamming-distance", "bits-that-differ", bits_that_differ},
            {"coding#hamming-distance", "what-a-distance-buys", what_a_distance_buys},
            {"coding#hamming-distance", "error-or-erasure", error_or_erasure},
            {"coding#finite-fields", "byte-product", byte_product},
            {"coding#finite-fields", "divide-modulo", divide_modulo},
            {"coding#finite-fields", "how-many-lines", how_many_lines},
            {"coding#finite-fields", "add-exponents", add_exponents},
            {"coding#polynomials-through-points", "two-shares", two_shares},
            {"coding#polynomials-through-points", "lost-height", lost_height},
            {"coding#polynomials-through-points", "shares-of-a-key", shares_of_a_key},
            {"coding#reed-solomon-any-k-of-n", "bytes-on-disk", bytes_on_disk},
            {"coding#reed-solomon-any-k-of-n", "two-more-disks", two_more_disks},
            {"coding#reed-solomon-any-k-of-n", "a-zone-is-gone", a_zone_is_gone},
            {"coding#reed-solomon-any-k-of-n", "rotten-shards", rotten_shards},
            {"coding#the-price-of-repair", "repair-traffic", repair_traffic},
            {"coding#the-price-of-repair", "repair-hours", repair_hours},
            {"coding#the-price-of-repair", "parts-from-helpers", parts_from_helpers},
            {"coding#the-price-of-repair", "local-repair", local_repair}};
}

}  // namespace coding
