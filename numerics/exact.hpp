#pragma once
/// @file
/// Exact arithmetic: whole numbers of any length, and fractions of them. Nothing is ever rounded, so
/// a result can judge the same calculation in double. The price: numbers get longer with every
/// multiplication, and everything is slow.
///
///     const Fraction third = Fraction(1) / Fraction(3);          // exactly 1/3
///     (third + third + third == Fraction(1))                      // true, unlike with double
///     Fraction::of(0.1)                                           // the double 0.1, a fraction with
///                                                                 // the bottom 2^55

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/fmt.hpp"

namespace numerics {

using namespace lab;

/// A whole number of any length: a sign and digits in base 2^32, lowest first, no leading zeros.
class BigInt {
  public:
    BigInt(i64 v = 0) {  // NOLINT: whole numbers convert on purpose
        negative_ = v < 0;
        for (u64 m = negative_ ? 0 - static_cast<u64>(v) : static_cast<u64>(v); m; m >>= 32)
            d_.push_back(static_cast<u32>(m));
    }

    bool is_zero() const { return d_.empty(); }
    bool is_negative() const { return negative_; }
    int bit_length() const {
        if (d_.empty()) return 0;
        int n = 0;
        for (u32 top = d_.back(); top; top >>= 1) ++n;
        return static_cast<int>(d_.size() - 1) * 32 + n;
    }
    BigInt operator-() const {
        BigInt r = *this;
        r.negative_ = !d_.empty() && !negative_;
        return r;
    }

    friend BigInt operator+(const BigInt& a, const BigInt& b) {
        if (a.negative_ == b.negative_) return BigInt(add(a.d_, b.d_), a.negative_);
        const int c = compare(a.d_, b.d_);  // different signs: subtract the shorter from the longer
        return c >= 0 ? BigInt(subtract(a.d_, b.d_), a.negative_) : BigInt(subtract(b.d_, a.d_), b.negative_);
    }
    friend BigInt operator-(const BigInt& a, const BigInt& b) { return a + -b; }
    friend BigInt operator*(const BigInt& a, const BigInt& b) {
        std::vector<u32> r(a.d_.size() + b.d_.size(), 0);  // the method from school, with digits of 32 bits
        for (std::size_t i = 0; i < a.d_.size(); ++i) {
            u64 carry = 0;
            for (std::size_t j = 0; j < b.d_.size(); ++j) {
                carry += static_cast<u64>(a.d_[i]) * b.d_[j] + r[i + j];
                r[i + j] = static_cast<u32>(carry);
                carry >>= 32;
            }
            r[i + b.d_.size()] = static_cast<u32>(carry);
        }
        return BigInt(std::move(r), a.negative_ != b.negative_);
    }
    BigInt shifted_left(int bits) const {
        std::vector<u32> r(static_cast<std::size_t>(bits / 32), 0);
        u64 carry = 0;
        for (const u32 x : d_) {
            carry |= static_cast<u64>(x) << (bits % 32);
            r.push_back(static_cast<u32>(carry));
            carry >>= 32;
        }
        if (carry) r.push_back(static_cast<u32>(carry));
        return BigInt(std::move(r), negative_);
    }
    /// Divide by a small number, dropping the remainder.
    BigInt divided_by(u32 small, u32* remainder = nullptr) const {
        std::vector<u32> q(d_.size());
        u64 rest = 0;
        for (std::size_t i = d_.size(); i-- > 0;) {
            rest = rest << 32 | d_[i];
            q[i] = static_cast<u32>(rest / small);
            rest %= small;
        }
        if (remainder) *remainder = static_cast<u32>(rest);
        return BigInt(std::move(q), negative_);
    }

    /// Compare without the sign: -1, 0 or 1.
    static int compare_size(const BigInt& a, const BigInt& b) { return compare(a.d_, b.d_); }
    friend bool operator==(const BigInt& a, const BigInt& b) { return a.negative_ == b.negative_ && a.d_ == b.d_; }
    friend bool operator<(const BigInt& a, const BigInt& b) {
        if (a.negative_ != b.negative_) return a.negative_;
        return a.negative_ ? compare(a.d_, b.d_) > 0 : compare(a.d_, b.d_) < 0;
    }

    std::string str() const {
        if (d_.empty()) return "0";
        std::vector<std::string> parts;
        BigInt rest = *this;
        rest.negative_ = false;
        while (!rest.is_zero()) {
            u32 r = 0;
            rest = rest.divided_by(1000000000, &r);
            parts.push_back(std::to_string(r));
        }
        std::string s = negative_ ? "-" : "";
        for (std::size_t i = parts.size(); i-- > 0;)
            s += i + 1 == parts.size() ? parts[i] : std::string(9 - parts[i].size(), '0') + parts[i];
        return s;
    }

  private:
    BigInt(std::vector<u32> digits, bool negative) : d_(std::move(digits)) {
        while (!d_.empty() && d_.back() == 0) d_.pop_back();
        negative_ = negative && !d_.empty();
    }
    static int compare(const std::vector<u32>& a, const std::vector<u32>& b) {
        if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
        for (std::size_t i = a.size(); i-- > 0;)
            if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        return 0;
    }
    static std::vector<u32> add(const std::vector<u32>& a, const std::vector<u32>& b) {
        std::vector<u32> r;
        u64 carry = 0;
        for (std::size_t i = 0; i < std::max(a.size(), b.size()) || carry; ++i) {
            carry += (i < a.size() ? a[i] : 0ull) + (i < b.size() ? b[i] : 0ull);
            r.push_back(static_cast<u32>(carry));
            carry >>= 32;
        }
        return r;
    }
    static std::vector<u32> subtract(const std::vector<u32>& a, const std::vector<u32>& b) {  // needs a >= b
        std::vector<u32> r(a.size());
        i64 borrow = 0;
        for (std::size_t i = 0; i < a.size(); ++i) {
            i64 x = static_cast<i64>(a[i]) - (i < b.size() ? static_cast<i64>(b[i]) : 0) - borrow;
            borrow = x < 0;
            r[i] = static_cast<u32>(x + (borrow << 32));
        }
        return r;
    }

    std::vector<u32> d_;
    bool negative_ = false;
};

/// n / d with d > 0. It is not shortened: the calculations here are short, so the numbers stay small
/// enough, and "exact" needs no gcd.
struct Fraction {
    BigInt n, d;

    Fraction(i64 whole = 0) : n(whole), d(1) {}  // NOLINT: whole numbers convert on purpose
    explicit Fraction(BigInt whole) : n(std::move(whole)), d(1) {}
    Fraction(BigInt top, BigInt bottom) : n(std::move(top)), d(std::move(bottom)) {
        if (d.is_zero()) throw std::domain_error("a fraction with the bottom 0");
        if (d.is_negative()) {
            n = -n;
            d = -d;
        }
    }
    /// Exactly the number that a double holds: a whole number times a power of 2.
    static Fraction of(double x) {
        if (!std::isfinite(x)) throw std::domain_error("only a finite number is a fraction");
        int e = 0;
        const double m = std::frexp(x, &e);  // x = m · 2^e with 53 bits in m
        const BigInt whole(static_cast<i64>(std::ldexp(m, 53)));
        e -= 53;
        return e >= 0 ? Fraction(whole.shifted_left(e)) : Fraction(whole, BigInt(1).shifted_left(-e));
    }

    friend Fraction operator+(const Fraction& a, const Fraction& b) { return {a.n * b.d + b.n * a.d, a.d * b.d}; }
    friend Fraction operator-(const Fraction& a, const Fraction& b) { return {a.n * b.d - b.n * a.d, a.d * b.d}; }
    friend Fraction operator*(const Fraction& a, const Fraction& b) { return {a.n * b.n, a.d * b.d}; }
    friend Fraction operator/(const Fraction& a, const Fraction& b) { return {a.n * b.d, a.d * b.n}; }
    friend bool operator==(const Fraction& a, const Fraction& b) { return a.n * b.d == b.n * a.d; }
    friend bool operator<(const Fraction& a, const Fraction& b) { return a.n * b.d < b.n * a.d; }

    /// The nearest double.
    double value() const {
        if (n.is_zero()) return 0;
        // Scale so that the quotient has 63 or 64 bits, then divide bit by bit.
        const int shift = 63 - (n.bit_length() - d.bit_length());
        BigInt rest = n.is_negative() ? -n : n, bottom = d;
        if (shift > 0)
            rest = rest.shifted_left(shift);
        else
            bottom = bottom.shifted_left(-shift);
        u64 q = 0;
        for (int i = 63; i >= 0; --i) {
            const BigInt part = bottom.shifted_left(i);
            if (BigInt::compare_size(part, rest) <= 0) {
                rest = rest - part;
                q |= 1ull << i;
            }
        }
        if (!rest.is_zero()) q |= 1;  // "a little more than q": decides between two neighbours in the middle
        const double x = std::ldexp(static_cast<double>(q), -shift);
        return n.is_negative() ? -x : x;
    }
};

/// n choose k, exactly.
inline BigInt choose_exact(int n, int k) {
    BigInt r = 1;
    for (int i = 1; i <= k; ++i) r = (r * BigInt(n - k + i)).divided_by(static_cast<u32>(i));  // always a whole number
    return r;
}

}  // namespace numerics
