#pragma once
/// @file
/// Practice problems for this module. Each function fills in fresh numbers and writes the worked
/// solution; ./run review/today mixes them with problems from other modules.

#include <cmath>

#include "number_theory/integers.hpp"
#include "review/problem.hpp"

namespace number_theory {

using review::Problem;

/// Answers here are whole numbers and must be exact: 7 is right, 8 is wrong.
constexpr double EXACT = 1e-4;

inline int pick(Random& rng, int lo, int hi) { return static_cast<int>(rng.randint(lo, hi)); }

/// The steps of base^exponent mod p by hand: "square again and again, then multiply the ones you need".
inline std::string by_squaring(u64 base, u64 exponent, u64 p) {
    std::string squares, sum, product;
    u64 value = base % p;
    for (u64 power = 1; power <= exponent; power *= 2, value = value * value % p) {
        squares += (squares.empty() ? "" : ", ") + f("{}^{} → {}", base, power, value);
        if (!(exponent & power)) continue;
        sum += (sum.empty() ? "" : " + ") + std::to_string(power);
        product += (product.empty() ? "" : " · ") + std::to_string(value);
    }
    const u64 result = pow_mod(base, exponent, p);
    if (exponent == 1) return f("That is {}.", result);
    return f("Square again and again: {}.\n{}.", squares,
             contains(sum, "+") ? f("{} = {}, so multiply {} → {}", exponent, sum, product, result)
                                : f("So the answer is {}", result));
}

// ---------------------------------------------------------------- remainders

inline Problem ring_slot(Random& rng) {
    const int slots = pick(rng, 2, 16) * 8, position = pick(rng, 200, 5000), rounds = position / slots;
    const double x = position % slots;
    return {f("A cache keeps the last {} tokens in a ring with the slots 0 to {}. The token at position p goes to slot "
              "p % {}. In which slot is the token at position {}?",
              slots, slots - 1, slots, position),
            x, "",
            f("Take away full rounds: {} = {} · {} + {}.\nThe remainder is the slot: {:.0f}.", position, rounds, slots,
              position % slots, x),
            EXACT};
}

inline Problem one_server_more(Random& rng) {
    const bool stay = rng.random() < 0.6;
    const int n =
        pick(rng, 2, stay ? 40 : 12);  // for more servers "move" is always about 97%, and a guess would be right
    const double x = 100.0 * (stay ? 1 : n) / (n + 1);
    return {
        f("A key lives on server hash % {}. You add one server and write hash % {}. What percentage of all keys {}?", n,
          n + 1, stay ? "STAYS on its server" : "changes the server"),
        x, "%",
        f("Of {} · {} neighbouring hash values only the first {} have the same remainder twice.\n", n, n + 1, n) +
            (stay ? f("So 1/{} = {:.4g}% of the keys stay.", n + 1, x)
                  : f("So 1/{} of the keys stay and {}/{} = {:.4g}% move.", n + 1, n, n + 1, x)),
        stay ? 0.02 : 0.005};
}

inline Problem grow_partitions(Random& rng) {
    const int g = pick(rng, 2, 6), a = pick(rng, 2, 5), more = pick(rng, 1, 4), b = a + (more == a ? 1 : more),
              from = g * a, to = g * b, block = std::lcm(from, to);
    const double x = 100.0 * from / block;
    return {f("A topic grows from {} to {} partitions; the partition of a key is hash % n. What percentage of the keys "
              "STAYS in its partition?",
              from, to),
            x, "%",
            f("The pair of remainders starts again at the smallest number that {} and {} both divide: {}.\nIn such a "
              "block both remainders are equal only for 0 to {}.\n{} / {} = {:.4g}%",
              from, to, block, from - 1, from, block, x)};
}

inline Problem clock_time(Random& rng) {
    const int start = pick(rng, 0, 23), hours = pick(rng, 25, 400);
    const double x = (start + hours) % 24;
    return {f("It is {}:00. A job takes {} hours. What hour does a 24-hour clock show when it is done (0 to 23)?",
              start, hours),
            x, "",
            f("{} + {} = {} hours after midnight.\n{} = {} · 24 + {:.0f}, so the clock shows {:.0f}:00.", start, hours,
              start + hours, start + hours, (start + hours) / 24, x, x),
            EXACT};
}

// ---------------------------------------------------------------- bases and bits

inline Problem unpack_id(Random& rng) {
    const int worker_bits = pick(rng, 2, 4), counter_bits = pick(rng, 3, 5), time = pick(rng, 3, 60);
    const int worker = pick(rng, 1, (1 << worker_bits) - 1), counter = pick(rng, 0, (1 << counter_bits) - 1);
    const int upper = time * (1 << worker_bits) + worker, id = upper * (1 << counter_bits) + counter;
    return {f("An id holds a time, a worker number and a counter, in this order. The counter has the last {} bits, the "
              "worker the {} bits before it. The id is {:,}. What is the worker number?",
              counter_bits, worker_bits, id),
            static_cast<double>(worker), "",
            f("Throw away the counter: {:,} / {} = {} (rounded down).\nKeep the last {} bits: {} = {} · {} + {}. The "
              "worker is {}.",
              id, 1 << counter_bits, upper, worker_bits, upper, time, 1 << worker_bits, worker, worker),
            EXACT};
}

inline Problem read_hex(Random& rng) {
    const int x = pick(rng, 0x11, 0xfff);
    const std::string digits = f("{:X}", x);
    std::string sum;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        const int d = digits[i] <= '9' ? digits[i] - '0' : digits[i] - 'A' + 10;
        const int place = 1 << (4 * static_cast<int>(digits.size() - 1 - i));
        sum += (i ? " + " : "") + (place == 1 ? f("{}", d) : f("{} · {}", d, place));
    }
    return {f("What is 0x{} in base 10?", digits), static_cast<double>(x), "",
            f("Every digit times the value of its place (A = 10, B = 11, ..., F = 15):\n{} = {}", sum, x), EXACT};
}

inline Problem code_length(Random& rng) {
    const u64 bases[] = {16, 32, 62, 64};
    const u64 base = bases[rng.below(4)];
    const int zeros = pick(rng, 5, 13), first = pick(rng, 1, 9);
    u64 wanted = static_cast<u64>(first), codes = base;
    for (int i = 0; i < zeros; ++i) wanted *= 10;
    int length = 1;
    for (; codes < wanted; ++length) codes *= base;
    return {f("You need {:,} different codes, written with {} different characters. How many characters must a code "
              "have at least?",
              wanted, base),
            static_cast<double>(length), "",
            f("{} characters give {}^{} = {:,} codes: not enough.\n{} characters give {:,}: enough. (Or: log({:,}) / "
              "log({}) = {:.2f}, rounded up.)",
              length - 1, base, length - 1, codes / base, length, codes, wanted, base,
              std::log(static_cast<double>(wanted)) / std::log(static_cast<double>(base))),
            EXACT};
}

// ---------------------------------------------------------------- XOR

inline Problem lost_disk(Random& rng) {
    const u64 a = static_cast<u64>(pick(rng, 0, 15)), b = static_cast<u64>(pick(rng, 1, 15)),
              c = static_cast<u64>(pick(rng, 0, 15)), p = a ^ b ^ c;
    return {f("Three disks hold 4 bits each, and a fourth one holds their XOR. Disk B is broken. The others say A = "
              "{}, C = {}, parity = {}. What was on B, read as a number in base 10?",
              binary(a, 4), binary(c, 4), binary(p, 4)),
            static_cast<double>(b), "",
            f("XOR everything that is left: {} ^ {} = {}, and {} ^ {} = {}.\nIn base 10 that is {}.", binary(a, 4),
              binary(c, 4), binary(a ^ c, 4), binary(a ^ c, 4), binary(p, 4), binary(b, 4), b),
            EXACT};
}

// ---------------------------------------------------------------- fixed width

inline Problem wrapped_counter(Random& rng) {
    const int bits = rng.random() < 0.5 ? 8 : 16, size = 1 << bits, at = size - pick(rng, 1, 60),
              more = pick(rng, 61, 200);
    const double x = (at + more) % size;
    return {
        f("An unsigned counter has {} bits and stands at {}. What does it show after {} more events?", bits, at, more),
        x, "",
        f("{} + {} = {}. With {} bits the counter calculates modulo 2^{} = {}.\n{} − {} = {:.0f}", at, more, at + more,
          bits, bits, size, at + more, size, x),
        EXACT};
}

inline Problem signed_byte(Random& rng) {
    const int u = pick(rng, 128, 254);
    return {f("A byte holds 0x{:02X} = {}. What is its value as a signed number (two's complement)?", u, u), u - 256.0,
            "",
            f("It is above 127, so it lies in the negative half of the circle.\nSubtract one full round: {} − 256 = {}",
              u, u - 256),
            EXACT};
}

inline Problem steps_ahead(Random& rng) {
    const int last = 65536 - pick(rng, 1, 90), now = pick(rng, 0, 90), ahead = now + 65536 - last;
    return {f("Packets carry a 16-bit number that starts again at 0 after 65,535. The newest packet so far is {:,}. "
              "Now packet {} arrives. How many packets later is it?",
              last, now),
            static_cast<double>(ahead), "",
            f("({} − {:,}) mod 65,536 = {} + 65,536 − {:,} = {}.\nThat is less than half of the circle, so the packet "
              "is newer.",
              now, last, now, last, ahead),
            EXACT};
}

// ---------------------------------------------------------------- common factors

inline Problem slots_visited(Random& rng) {
    const int g = pick(rng, 1, 12), slots = g * pick(rng, 3, 12), jump = g * pick(rng, g == 1 ? 2 : 1, slots / g - 1),
              d = std::gcd(slots, jump);  // a jump of 1 is no question
    return {f("A table has {} slots. A search starts anywhere and always jumps {} slots further, around the table. How "
              "many different slots can it reach?",
              slots, jump),
            static_cast<double>(slots / d), "",
            f("The largest number that divides {} and {} is {}.\nThe walk closes after {} / {} = {} slots.{}", jump,
              slots, d, slots, d, slots / d, d == 1 ? " They are coprime, so it sees everything." : ""),
            EXACT};
}

inline Problem start_together(Random& rng) {
    const int g = pick(rng, 2, 6), a = g * pick(rng, 2, 9);
    int b = a;
    while (b == a) b = g * pick(rng, 2, 9) + (rng.random() < 0.3 ? 1 : 0);
    const int d = std::gcd(a, b), x = std::lcm(a, b);
    return {f("One job starts every {} minutes, another one every {} minutes. Now they start together. After how many "
              "minutes do they start together again?",
              a, b),
            static_cast<double>(x), "minutes",
            f("The smallest number that {} and {} both divide is wanted.\nTheir largest common divisor is {}, so it is "
              "{} · {} / {} = {}.",
              a, b, d, a, b, d, x),
            EXACT};
}

// ---------------------------------------------------------------- hashes

inline Problem rolling_hash(Random& rng) {
    const int a = pick(rng, 1, 9), b = pick(rng, 0, 9), c = pick(rng, 0, 9), d = pick(rng, 0, 9),
              next = 100 * b + 10 * c + d;
    const int hash = (100 * a + 10 * b + c) % 97, left = hash - 3 * a, rest = (left + 97) % 97;
    return {f("A rolling hash reads a window of 3 digits as a number and keeps the remainder modulo 97. The text is "
              "{}{}{}{}. The first window has the hash {}. What is the hash of the second window?",
              a, b, c, d, hash),
            static_cast<double>(next % 97), "",
            f("100 leaves the remainder 3, so the first digit counted {} · 3. Take it away: {} − {} = {}{}.\nMove one "
              "place and add the {}: {} · 10 + {} = {}, and modulo 97 that is {}.\n(Check: the window is {}{}{}, and "
              "{} = {} · 97 + {}.)",
              a, hash, 3 * a, left, left < 0 ? f(", which is {} modulo 97", rest) : "", d, rest, d, rest * 10 + d,
              next % 97, b, c, d, next, next / 97, next % 97),
            EXACT};
}

inline Problem first_collision_after(Random& rng) {
    const int half = pick(rng, 8, 31);
    const double x = 1.25 * std::pow(2.0, half);
    return {f("A service names its files by a good hash that is cut to {} bits. After about how many files do you "
              "expect the first two different files with the same name?",
              2 * half),
            x, "files",
            f("n files make about n²/2 pairs, so the first collision comes after about 1.25 · √(2^{}) files.\n1.25 · "
              "2^{} = {:,.0f}. Only half of the bits count. (With 1.18 instead of 1.25 it is the point where the "
              "chance reaches 50%.)",
              2 * half, half, x),
            0.07};
}

inline Problem which_check(Random& rng) {
    const int choice = static_cast<int>(rng.below(4));
    if (choice == 0)
        return {
            "A partner sends you messages about payments. You want to be sure that nobody else can invent such a "
            "message. The two of you share a secret. What do you use?",
            0,
            "",
            "HMAC mixes the secret into the hash. Everybody can compute a CRC or a plain SHA-256, so they prove "
            "nothing about the sender.",
            0.02,
            {"HMAC", "SHA-256 of the message", "CRC-32", "base 64"}};
    if (choice == 1)
        return {
            "A database writes records to a log. After a power cut the last record may be half-written. What is the "
            "cheapest check that finds this?",
            0,
            "",
            "This is an accident, not an attack. A CRC needs 4 bytes and is very fast.",
            0.02,
            {"CRC-32", "a signature", "HMAC", "a Luhn check digit"}};
    if (choice == 2)
        return {
            "Thousands of customers must be able to check that a program really comes from you, but none of them may "
            "be able to make such a proof. What do you use?",
            0,
            "",
            "Checking needs only the public key; making the signature needs the secret one. With HMAC everybody who "
            "can check can also forge.",
            0.02,
            {"a signature", "HMAC", "SHA-256", "CRC-32"}};
    return {"You publish SHA-256(phone number) instead of the phone number. Why is this not anonymous?",
            0,
            "",
            "A hash can't be calculated backwards, but there are only 10 billion phone numbers with ten digits. A "
            "computer tries all of them.",
            0.02,
            {"Anybody can hash all possible phone numbers and compare.", "SHA-256 can be reversed with a big computer.",
             "The hash contains the last digits.", "Two people may have the same hash."}};
}

// ---------------------------------------------------------------- public keys

inline Problem shared_key(Random& rng) {
    const u64 primes[] = {11, 13, 17, 19, 23, 29};
    u64 p = 0, g = 0, b = 0, A = 1, key = 1;
    while (A == 1 || A == p - 1 || key == 1 || key == A) {  // the powers of 1 and of p - 1 = -1 give the answer away
        p = primes[rng.below(6)];
        g = static_cast<u64>(pick(rng, 2, 6));
        b = static_cast<u64>(pick(rng, 4, 11));
        A = pow_mod(g, static_cast<u64>(pick(rng, 3, 9)), p);
        key = pow_mod(A, b, p);
    }
    return {f("Diffie-Hellman with p = {} and g = {}. Your secret is {}, and the other side sends you {}. What is the "
              "common secret?",
              p, g, b, A),
            static_cast<double>(key), "",
            f("Take what you received to the power of your secret: {}^{} mod {}.\n{}", A, b, p, by_squaring(A, b, p)),
            EXACT};
}

inline Problem private_exponent(Random& rng) {
    const i64 primes[] = {3, 5, 7, 11, 13, 17, 19, 23};
    i64 p = 0, q = 0, e = 0;
    i64 phi = 1, d = 0;
    while (p == q || e >= phi || std::gcd(e, phi) != 1 || d == e) {  // d = e would be no secret
        p = primes[rng.below(8)];
        q = primes[rng.below(8)];
        e = primes[rng.below(5)];
        phi = (p - 1) * (q - 1);
        if (std::gcd(e, phi) == 1) d = inverse_mod(e, phi);
    }
    std::string tries;
    for (i64 k = 1; k * phi + 1 <= e * d; ++k) tries += (k > 1 ? ", " : "") + std::to_string(k * phi + 1);
    return {f("A toy RSA key uses the primes {} and {} and the public exponent e = {}. What is the secret exponent d "
              "(between 1 and {})?",
              p, q, e, phi),
            static_cast<double>(d), "",
            f("e · d must leave the remainder 1 when divided by {} · {} = {}.\nTry the multiples of {} plus 1 until {} "
              "divides one of them: {}.\n{} = {} · {}, so d = {}.",
              p - 1, q - 1, phi, phi, e, tries, e * d, e, d, d),
            EXACT};
}

inline Problem big_power(Random& rng) {
    const u64 primes[] = {5, 7, 11, 13};
    const u64 p = primes[rng.below(4)], a = static_cast<u64>(pick(rng, 2, static_cast<int>(p) - 2)),
              n = static_cast<u64>(pick(rng, 50, 3000)), rest = n % (p - 1);
    return {f("What is the remainder of {}^{} when you divide it by the prime {}? (No computer.)", a, n, p),
            static_cast<double>(pow_mod(a, n, p)), "",
            f("Fermat: {}^{} leaves the remainder 1. {} = {} · {} + {}, so only {}^{} is left.\n{}", a, p - 1, n,
              n / (p - 1), p - 1, rest, a, rest, rest == 0 ? "That is 1." : by_squaring(a, rest, p)),
            EXACT};
}

// ---------------------------------------------------------------- check digits

inline Problem check_digit(Random& rng) {
    std::string body;
    for (int i = 0; i < 4; ++i) body += static_cast<char>('0' + pick(rng, i == 0 ? 1 : 0, 9));
    const int sum = luhn_sum(body + "0"), x = (10 - sum % 10) % 10;
    std::string parts;
    for (std::size_t i = 0; i < body.size(); ++i) {  // from right to left; the digit next to the check digit is doubled
        const int d = body[body.size() - 1 - i] - '0';
        parts += (i ? " + " : "") + std::to_string(i % 2 ? d : d > 4 ? 2 * d - 9 : 2 * d);
    }
    return {f("Which check digit must follow {}? (Luhn: from right to left leave the check digit, double the next "
              "digit, leave the next one, and so on. Subtract 9 from a doubled digit above 9. The sum must end in 0.)",
              body),
            static_cast<double>(x), "",
            f("From right to left, without the check digit: {} = {}.\nThe next number that ends in 0 is {}, so the "
              "check digit is {}.",
              parts, sum, sum + x, x),
            EXACT};
}

inline Problem crc_by_hand(Random& rng) {
    const u64 g = rng.random() < 0.5 ? 0b1011 : 0b1101;
    u64 message = 0;
    while (xor_remainder(message << 3, 9, g) == 0)
        message = static_cast<u64>(pick(rng, 8, 63));  // a remainder of 0 would be easy to guess
    const int width = message < 16 ? 4 : message < 32 ? 5 : 6;
    std::string steps;
    u64 rest = message << 3;
    for (int i = width + 2; i >= 3; --i)
        if (rest >> i & 1) {
            steps += f("{} ^ {}", binary(rest, i + 1), ljust(binary(g, 4), static_cast<std::size_t>(i + 1), '0'));
            rest ^= g << (i - 3);
            steps += f(" = {}\n", binary(rest, i + 1));
        }
    return {f("Compute a CRC with 3 bits. Message {}, divisor {}. Append 000, then put the divisor under the first 1 "
              "and XOR until only 3 bits are left. What are these 3 bits, read as a number in base 10?",
              binary(message, width), binary(g, 4)),
            static_cast<double>(rest), "", f("{}The last 3 bits are {} = {}.", steps, binary(rest, 3), rest), EXACT};
}

inline Problem false_alarms(Random& rng) {
    const int bits = pick(rng, 4, 8) * 4, millions = pick(rng, 1, 90) * 100;
    const double x = millions * 1e6 / std::pow(2.0, bits);
    return {f("Your tokens end with a checksum of {} bits. A scanner looks at {:,} million random texts of the same "
              "length. How many of them have a correct checksum by chance, on average?",
              bits, millions),
            x, "",
            f("A random checksum is right with probability 1/2^{} = 1/{:,}.\n{:,} million / {:,} = {}", bits,
              i64{1} << bits, millions, i64{1} << bits, x < 1000 ? f("{:.4g}", x) : f("{:,.0f}", x))};
}

inline std::vector<review::Kind> problems() {
    return {{"number_theory#remainders-and-modular-arithmetic", "ring-slot", ring_slot},
            {"number_theory#remainders-and-modular-arithmetic", "one-server-more", one_server_more},
            {"number_theory#remainders-and-modular-arithmetic", "grow-partitions", grow_partitions},
            {"number_theory#remainders-and-modular-arithmetic", "clock-time", clock_time},
            {"number_theory#binary-hexadecimal-and-other-bases", "unpack-id", unpack_id},
            {"number_theory#binary-hexadecimal-and-other-bases", "read-hex", read_hex},
            {"number_theory#binary-hexadecimal-and-other-bases", "code-length", code_length},
            {"number_theory#xor-and-parity", "lost-disk", lost_disk},
            {"number_theory#fixed-width-integers", "wrapped-counter", wrapped_counter},
            {"number_theory#fixed-width-integers", "signed-byte", signed_byte},
            {"number_theory#fixed-width-integers", "steps-ahead", steps_ahead},
            {"number_theory#primes-common-factors-and-full-cycles", "slots-visited", slots_visited},
            {"number_theory#primes-common-factors-and-full-cycles", "start-together", start_together},
            {"number_theory#hash-functions", "rolling-hash", rolling_hash},
            {"number_theory#hash-functions", "first-collision", first_collision_after},
            {"number_theory#hash-functions", "which-check", which_check},
            {"number_theory#public-keys", "shared-key", shared_key},
            {"number_theory#public-keys", "private-exponent", private_exponent},
            {"number_theory#public-keys", "big-power", big_power},
            {"number_theory#check-digits-and-crc", "check-digit", check_digit},
            {"number_theory#check-digits-and-crc", "crc-by-hand", crc_by_hand},
            {"number_theory#check-digits-and-crc", "false-alarms", false_alarms}};
}

}  // namespace number_theory
