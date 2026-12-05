// Python `random.Random` emulation (MG-863, R6-287). Standard C++20 only.
// Algorithm: M. Matsumoto and T. Nishimura, MT19937 (1998), with the init_by_array seeding CPython uses for an
// integer seed (key = the 32-bit words of |seed|), random() = (a >> 5, b >> 6) / 2^53 and _randbelow(n) by
// getrandbits(bit_length(n)) rejection.
#include "pyrandom.h"

#include <stdexcept>

namespace oracle {

namespace {
constexpr int N = 624;
constexpr int M = 397;
constexpr std::uint32_t MATRIX_A = 0x9908b0dfU;
constexpr std::uint32_t UPPER = 0x80000000U;
constexpr std::uint32_t LOWER = 0x7fffffffU;
}  // namespace

void PyRandom::initGenrand(std::uint32_t s) {
    mt_[0] = s;
    for (int i = 1; i < N; ++i) {
        mt_[i] = 1812433253U * (mt_[i - 1] ^ (mt_[i - 1] >> 30)) + static_cast<std::uint32_t>(i);
    }
    mti_ = N;
}

PyRandom::PyRandom(std::uint32_t seed) {
    // init_by_array with key = {seed}, key_length = 1
    initGenrand(19650218U);
    int i = 1;
    int j = 0;
    const std::uint32_t key[1] = {seed};
    const int keyLength = 1;
    for (int k = (N > keyLength ? N : keyLength); k; --k) {
        mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1664525U)) + key[j] + static_cast<std::uint32_t>(j);
        ++i;
        ++j;
        if (i >= N) {
            mt_[0] = mt_[N - 1];
            i = 1;
        }
        if (j >= keyLength) j = 0;
    }
    for (int k = N - 1; k; --k) {
        mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1566083941U)) - static_cast<std::uint32_t>(i);
        ++i;
        if (i >= N) {
            mt_[0] = mt_[N - 1];
            i = 1;
        }
    }
    mt_[0] = 0x80000000U;
}

std::uint32_t PyRandom::next32() {
    std::uint32_t y;
    if (mti_ >= N) {
        int kk = 0;
        for (; kk < N - M; ++kk) {
            y = (mt_[kk] & UPPER) | (mt_[kk + 1] & LOWER);
            mt_[kk] = mt_[kk + M] ^ (y >> 1) ^ ((y & 1U) ? MATRIX_A : 0U);
        }
        for (; kk < N - 1; ++kk) {
            y = (mt_[kk] & UPPER) | (mt_[kk + 1] & LOWER);
            mt_[kk] = mt_[kk + (M - N)] ^ (y >> 1) ^ ((y & 1U) ? MATRIX_A : 0U);
        }
        y = (mt_[N - 1] & UPPER) | (mt_[0] & LOWER);
        mt_[N - 1] = mt_[M - 1] ^ (y >> 1) ^ ((y & 1U) ? MATRIX_A : 0U);
        mti_ = 0;
    }
    y = mt_[mti_++];
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9d2c5680U;
    y ^= (y << 15) & 0xefc60000U;
    y ^= (y >> 18);
    return y;
}

double PyRandom::random() {
    const std::uint32_t a = next32() >> 5;
    const std::uint32_t b = next32() >> 6;
    return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
}

std::uint32_t PyRandom::getrandbits(int k) {
    if (k < 1 || k > 32) throw std::invalid_argument("getrandbits: k out of range");
    return next32() >> (32 - k);
}

std::int64_t PyRandom::randint(std::int64_t a, std::int64_t b) {
    const std::int64_t n = b - a + 1;
    if (n <= 0 || n > 0xffffffffLL) throw std::invalid_argument("randint: empty or too wide range");
    int k = 0;
    for (std::int64_t v = n; v; v >>= 1) ++k;
    std::uint32_t r = getrandbits(k);
    while (static_cast<std::int64_t>(r) >= n) r = getrandbits(k);
    return a + static_cast<std::int64_t>(r);
}

}  // namespace oracle
