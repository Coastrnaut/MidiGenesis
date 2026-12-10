// MG-900: the exact non-negative integers of scripts/experiments/stats.py (math.comb, integer sums, 2 ** n) and
// CPython's conversions of them to float: PyLong_AsDouble (round half to even, OverflowError at 2^1024) and
// long_true_divide (int / int correctly rounded, subnormals included). Plain schoolbook arithmetic on 32-bit limbs;
// the command bounds counts at 10,000, so operands stay below about 20,000 bits. Qt-free, part of mg_core.
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

#include "midigenesis/analysis/experiment_stats.h"

namespace mg::xstats {

PyInt::PyInt(std::uint64_t v) {
    while (v) {
        limbs_.push_back(static_cast<std::uint32_t>(v));
        v >>= 32;
    }
}

void PyInt::trim() {
    while (!limbs_.empty() && limbs_.back() == 0) limbs_.pop_back();
}

PyInt PyInt::comb(std::uint32_t n, std::uint32_t k) {
    if (k > n) return PyInt();
    k = std::min(k, n - k);
    PyInt r(1);
    // r = C(n - k + i, i) after step i: exact at every step
    for (std::uint32_t i = 1; i <= k; ++i) {
        r.mulSmall(n - k + i);
        r.divSmall(i);
    }
    return r;
}

PyInt PyInt::pow2(std::uint32_t n) { return PyInt(1).shiftedLeft(n); }

std::size_t PyInt::bitLength() const {
    if (limbs_.empty()) return 0;
    std::size_t bits = (limbs_.size() - 1) * 32;
    std::uint32_t top = limbs_.back();
    while (top) {
        ++bits;
        top >>= 1;
    }
    return bits;
}

int PyInt::compare(const PyInt& o) const {
    if (limbs_.size() != o.limbs_.size()) return limbs_.size() < o.limbs_.size() ? -1 : 1;
    for (std::size_t i = limbs_.size(); i-- > 0;)
        if (limbs_[i] != o.limbs_[i]) return limbs_[i] < o.limbs_[i] ? -1 : 1;
    return 0;
}

PyInt& PyInt::operator+=(const PyInt& o) {
    if (o.limbs_.size() > limbs_.size()) limbs_.resize(o.limbs_.size(), 0);
    std::uint64_t carry = 0;
    for (std::size_t i = 0; i < limbs_.size(); ++i) {
        const std::uint64_t s = static_cast<std::uint64_t>(limbs_[i]) + (i < o.limbs_.size() ? o.limbs_[i] : 0) + carry;
        limbs_[i] = static_cast<std::uint32_t>(s);
        carry = s >> 32;
        if (!carry && i >= o.limbs_.size()) break;
    }
    if (carry) limbs_.push_back(static_cast<std::uint32_t>(carry));
    return *this;
}

PyInt& PyInt::operator-=(const PyInt& o) {
    if (compare(o) < 0) throw std::logic_error("PyInt: negative difference");
    std::int64_t borrow = 0;
    for (std::size_t i = 0; i < limbs_.size(); ++i) {
        std::int64_t d = static_cast<std::int64_t>(limbs_[i]) - (i < o.limbs_.size() ? o.limbs_[i] : 0) - borrow;
        borrow = d < 0 ? 1 : 0;
        if (d < 0) d += (std::int64_t{1} << 32);
        limbs_[i] = static_cast<std::uint32_t>(d);
        if (!borrow && i >= o.limbs_.size()) break;
    }
    trim();
    return *this;
}

PyInt& PyInt::mulSmall(std::uint32_t m) {
    if (m == 0) {
        limbs_.clear();
        return *this;
    }
    std::uint64_t carry = 0;
    for (auto& l : limbs_) {
        const std::uint64_t p = static_cast<std::uint64_t>(l) * m + carry;
        l = static_cast<std::uint32_t>(p);
        carry = p >> 32;
    }
    if (carry) limbs_.push_back(static_cast<std::uint32_t>(carry));
    return *this;
}

std::uint32_t PyInt::divSmall(std::uint32_t d) {
    if (d == 0) throw std::domain_error("PyInt: division by zero");
    std::uint64_t rem = 0;
    for (std::size_t i = limbs_.size(); i-- > 0;) {
        const std::uint64_t cur = (rem << 32) | limbs_[i];
        limbs_[i] = static_cast<std::uint32_t>(cur / d);
        rem = cur % d;
    }
    trim();
    return static_cast<std::uint32_t>(rem);
}

PyInt PyInt::operator*(const PyInt& o) const {
    PyInt r;
    if (isZero() || o.isZero()) return r;
    r.limbs_.assign(limbs_.size() + o.limbs_.size(), 0);
    for (std::size_t i = 0; i < limbs_.size(); ++i) {
        std::uint64_t carry = 0;
        const std::uint64_t a = limbs_[i];
        for (std::size_t j = 0; j < o.limbs_.size(); ++j) {
            const std::uint64_t cur = a * o.limbs_[j] + r.limbs_[i + j] + carry;
            r.limbs_[i + j] = static_cast<std::uint32_t>(cur);
            carry = cur >> 32;
        }
        std::size_t k = i + o.limbs_.size();
        while (carry) {
            const std::uint64_t cur = static_cast<std::uint64_t>(r.limbs_[k]) + carry;
            r.limbs_[k] = static_cast<std::uint32_t>(cur);
            carry = cur >> 32;
            ++k;
        }
    }
    r.trim();
    return r;
}

PyInt PyInt::shiftedLeft(std::size_t bits) const {
    PyInt r;
    if (isZero()) return r;
    const std::size_t whole = bits / 32, part = bits % 32;
    r.limbs_.assign(whole, 0);
    std::uint32_t carry = 0;
    for (const auto l : limbs_) {
        if (part == 0) {
            r.limbs_.push_back(l);
        } else {
            r.limbs_.push_back((l << part) | carry);
            carry = l >> (32 - part);
        }
    }
    if (carry) r.limbs_.push_back(carry);
    r.trim();
    return r;
}

bool PyInt::lowBitsNonZero(std::size_t bits) const {
    const std::size_t whole = bits / 32, part = bits % 32;
    for (std::size_t i = 0; i < whole && i < limbs_.size(); ++i)
        if (limbs_[i]) return true;
    if (part && whole < limbs_.size()) return (limbs_[whole] & ((std::uint32_t{1} << part) - 1)) != 0;
    return false;
}

std::uint64_t PyInt::topBits(std::size_t shift) const {
    std::uint64_t r = 0;
    const std::size_t bl = bitLength();
    for (std::size_t b = bl; b-- > shift;) {
        const std::uint32_t limb = limbs_[b / 32];
        r = (r << 1) | ((limb >> (b % 32)) & 1u);
    }
    return r;
}

namespace {

// m * 2^e rounded from `bits` significant bits to `keep` bits, half to even (sticky = discarded lower bits not zero).
double roundToDouble(std::uint64_t q, std::size_t qbits, bool sticky, long long e, long long keep) {
    // q has qbits significant bits; value = (q + fraction) * 2^e with fraction > 0 iff sticky
    if (keep < 0) return 0.0;
    const long long drop = static_cast<long long>(qbits) - keep;
    std::uint64_t m = q;
    if (drop > 0) {
        const std::uint64_t guard = (q >> (drop - 1)) & 1u;
        const bool lower = drop > 1 ? (q & ((std::uint64_t{1} << (drop - 1)) - 1)) != 0 : false;
        m = drop >= 64 ? 0 : (q >> drop);
        if (guard && (sticky || lower || (m & 1u))) ++m;
        e += drop;
    }
    return std::ldexp(static_cast<double>(m), static_cast<int>(e));
}

}  // namespace

double PyInt::toDouble() const {
    const std::size_t bl = bitLength();
    if (bl <= 53) return static_cast<double>(topBits(0));
    const std::size_t shift = bl - 54;  // keep 54 bits: 53 plus the guard bit
    const std::uint64_t q = topBits(shift);
    const bool sticky = lowBitsNonZero(shift);
    std::uint64_t m = q >> 1;
    if ((q & 1u) && (sticky || (m & 1u))) ++m;
    long long e = static_cast<long long>(shift) + 1;
    if (m == (std::uint64_t{1} << 53)) {
        m >>= 1;
        ++e;
    }
    if (e + 53 > 1024) throw std::overflow_error("int too large to convert to float");
    return std::ldexp(static_cast<double>(m), static_cast<int>(e));
}

double PyInt::trueDivide(const PyInt& a, const PyInt& b) {
    if (b.isZero()) throw std::domain_error("division by zero");
    if (a.isZero()) return 0.0;
    const std::size_t la = a.bitLength(), lb = b.bitLength();
    if (la <= 53 && lb <= 53) return static_cast<double>(a.topBits(0)) / static_cast<double>(b.topBits(0));
    // q = floor(a * 2^-s / b) with 62 or 63 bits; the value is (q + fraction) * 2^s
    const long long s = static_cast<long long>(la) - static_cast<long long>(lb) - 62;
    PyInt num = s < 0 ? a.shiftedLeft(static_cast<std::size_t>(-s)) : a;
    const PyInt den = s > 0 ? b.shiftedLeft(static_cast<std::size_t>(s)) : b;
    std::uint64_t q = 0;
    for (int bit = 63; bit >= 0; --bit) {
        const PyInt shifted = den.shiftedLeft(static_cast<std::size_t>(bit));
        if (num.compare(shifted) >= 0) {
            num -= shifted;
            q |= std::uint64_t{1} << bit;
        }
    }
    const bool sticky = !num.isZero();
    std::size_t qbits = 0;
    for (std::uint64_t t = q; t; t >>= 1) ++qbits;
    // the value lies in [2^(E-1), 2^E) with E = qbits + s; a normal double keeps 53 bits, a subnormal E + 1074
    const long long E = static_cast<long long>(qbits) + s;
    if (E > 1024) throw std::overflow_error("integer division result too large for a float");
    const long long keep = std::min<long long>(53, E + 1074);
    const double r = roundToDouble(q, qbits, sticky, s, keep);
    if (std::isinf(r)) throw std::overflow_error("integer division result too large for a float");
    return r;
}

std::string PyInt::toString() const {
    if (isZero()) return "0";
    PyInt t = *this;
    std::string out;
    while (!t.isZero()) {
        const std::uint32_t r = t.divSmall(1000000000u);
        std::string chunk = std::to_string(r);
        if (!t.isZero()) chunk.insert(0, 9 - chunk.size(), '0');
        out.insert(0, chunk);
    }
    return out;
}

}  // namespace mg::xstats
