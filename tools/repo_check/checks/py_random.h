#pragma once
// MG-866: CPython's random.Random(int seed) for ported checks that redraw seeded fixtures (draw-targets). Exact
// Mersenne Twister MT19937 with CPython's seeding: init_by_array over the 32-bit words of abs(seed) (least significant
// word first), genrand_uint32, getrandbits(k), _randbelow by rejection, randrange(start, stop) and choice.
// Header-only, portable standard C++20.
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace mg::repo_check::pyrandom {

class Random {
public:
    explicit Random(long long seed) {
        unsigned long long a = seed < 0 ? static_cast<unsigned long long>(-(seed + 1)) + 1ULL : static_cast<unsigned long long>(seed);
        std::vector<std::uint32_t> key;
        while (a) {
            key.push_back(static_cast<std::uint32_t>(a & 0xffffffffULL));
            a >>= 32;
        }
        if (key.empty()) key.push_back(0);
        initByArray(key);
    }

    std::uint32_t genrandUint32() {
        static constexpr std::uint32_t mag01[2] = {0x0U, 0x9908b0dfU};
        std::uint32_t y;
        if (mti_ >= kN) {
            int kk = 0;
            for (; kk < kN - kM; ++kk) {
                y = (mt_[kk] & kUpper) | (mt_[kk + 1] & kLower);
                mt_[kk] = mt_[kk + kM] ^ (y >> 1) ^ mag01[y & 0x1U];
            }
            for (; kk < kN - 1; ++kk) {
                y = (mt_[kk] & kUpper) | (mt_[kk + 1] & kLower);
                mt_[kk] = mt_[kk + (kM - kN)] ^ (y >> 1) ^ mag01[y & 0x1U];
            }
            y = (mt_[kN - 1] & kUpper) | (mt_[0] & kLower);
            mt_[kN - 1] = mt_[kM - 1] ^ (y >> 1) ^ mag01[y & 0x1U];
            mti_ = 0;
        }
        y = mt_[mti_++];
        y ^= (y >> 11);
        y ^= (y << 7) & 0x9d2c5680U;
        y ^= (y << 15) & 0xefc60000U;
        y ^= (y >> 18);
        return y;
    }

    // getrandbits(k) for 0 <= k <= 64.
    unsigned long long getrandbits(int k) {
        if (k < 0 || k > 64) throw std::invalid_argument("getrandbits: k out of range");
        if (k == 0) return 0;
        if (k <= 32) return genrandUint32() >> (32 - k);
        // CPython fills 32-bit words least significant first; the last word keeps its top bits.
        unsigned long long r = genrandUint32();
        const int rest = k - 32;
        const unsigned long long hi = genrandUint32() >> (32 - rest);
        return r | (hi << 32);
    }

    // _randbelow_with_getrandbits(n), n >= 1.
    unsigned long long randbelow(unsigned long long n) {
        if (n == 0) return 0;
        int k = 0;
        for (unsigned long long t = n; t; t >>= 1) ++k;  // n.bit_length()
        unsigned long long r = getrandbits(k);
        while (r >= n) r = getrandbits(k);
        return r;
    }

    // randrange(start, stop) with step 1.
    long long randrange(long long start, long long stop) {
        if (stop <= start) throw std::invalid_argument("empty range for randrange()");
        return start + static_cast<long long>(randbelow(static_cast<unsigned long long>(stop - start)));
    }

    // Index chosen by choice(seq) for a sequence of length n.
    std::size_t choiceIndex(std::size_t n) {
        if (n == 0) throw std::out_of_range("Cannot choose from an empty sequence");
        return static_cast<std::size_t>(randbelow(n));
    }
    template <class Seq>
    const typename Seq::value_type& choice(const Seq& seq) {
        return seq[choiceIndex(seq.size())];
    }

private:
    static constexpr int kN = 624;
    static constexpr int kM = 397;
    static constexpr std::uint32_t kUpper = 0x80000000U;
    static constexpr std::uint32_t kLower = 0x7fffffffU;

    void initGenrand(std::uint32_t s) {
        mt_[0] = s;
        for (mti_ = 1; mti_ < kN; ++mti_)
            mt_[mti_] = 1812433253U * (mt_[mti_ - 1] ^ (mt_[mti_ - 1] >> 30)) + static_cast<std::uint32_t>(mti_);
    }

    void initByArray(const std::vector<std::uint32_t>& key) {
        initGenrand(19650218U);
        int i = 1;
        std::size_t j = 0;
        const std::size_t len = key.size();
        for (std::size_t k = (kN > len ? kN : len); k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1664525U)) + key[j] + static_cast<std::uint32_t>(j);
            ++i;
            ++j;
            if (i >= kN) {
                mt_[0] = mt_[kN - 1];
                i = 1;
            }
            if (j >= len) j = 0;
        }
        for (int k = kN - 1; k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1566083941U)) - static_cast<std::uint32_t>(i);
            ++i;
            if (i >= kN) {
                mt_[0] = mt_[kN - 1];
                i = 1;
            }
        }
        mt_[0] = 0x80000000U;
        mti_ = kN;
    }

    std::array<std::uint32_t, kN> mt_{};
    int mti_ = kN + 1;
};

}  // namespace mg::repo_check::pyrandom
