#pragma once
// MG-922 (Round 7 G4): CPython 3.12 random.Random for the seeded case sets the experiment pipeline draws
// (scripts/experiments/e06 and e60 `make_cases`: random.Random(f"{SEED}|...")). Exact MT19937 with CPython's seeding:
//  - a str seed (version 2) becomes int.from_bytes(s.encode() + sha512(s.encode()).digest(), "big");
//  - an int seed is used as abs(seed);
//  - init_by_array over the 32-bit words of that integer, least significant word first;
// and genrand_uint32, getrandbits(k <= 64), _randbelow by rejection, randrange(stop), randrange(start, stop) and shuffle.
// The repository-check copy (tools/repo_check/checks/py_random.h) has the int seed only and stays outside mg_core.
// Header-only, portable standard C++20, Qt-free.
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mg::analysis::pyrandom {

// SHA-512 (FIPS 180-4) of a byte string, as 64 raw bytes.
inline std::array<std::uint8_t, 64> sha512(const std::string& data) {
    static constexpr std::uint64_t K[80] = {
        0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL, 0x3956c25bf348b538ULL,
        0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL, 0xd807aa98a3030242ULL, 0x12835b0145706fbeULL,
        0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL, 0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL,
        0xc19bf174cf692694ULL, 0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL,
        0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL, 0x983e5152ee66dfabULL,
        0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL, 0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL,
        0x06ca6351e003826fULL, 0x142929670a0e6e70ULL, 0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL,
        0x53380d139d95b3dfULL, 0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
        0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL, 0xd192e819d6ef5218ULL,
        0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL, 0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL,
        0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL, 0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL,
        0x682e6ff3d6b2b8a3ULL, 0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
        0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL, 0xca273eceea26619cULL,
        0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL, 0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL,
        0x113f9804bef90daeULL, 0x1b710b35131c471bULL, 0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL,
        0x431d67c49c100d4cULL, 0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL};
    std::uint64_t h[8] = {0x6a09e667f3bcc908ULL, 0xbb67ae8584caa73bULL, 0x3c6ef372fe94f82bULL, 0xa54ff53a5f1d36f1ULL,
                          0x510e527fade682d1ULL, 0x9b05688c2b3e6c1fULL, 0x1f83d9abfb41bd6bULL, 0x5be0cd19137e2179ULL};
    std::vector<std::uint8_t> m(data.begin(), data.end());
    const std::uint64_t bitLen = static_cast<std::uint64_t>(data.size()) * 8u;
    m.push_back(0x80);
    while (m.size() % 128 != 112) m.push_back(0);
    for (int k = 0; k < 8; ++k) m.push_back(0);  // high 64 bits of the 128-bit length
    for (int k = 7; k >= 0; --k) m.push_back(static_cast<std::uint8_t>(bitLen >> (8 * k)));
    const auto rotr = [](std::uint64_t x, int n) { return (x >> n) | (x << (64 - n)); };
    for (std::size_t off = 0; off < m.size(); off += 128) {
        std::uint64_t w[80];
        for (int t = 0; t < 16; ++t) {
            w[t] = 0;
            for (int k = 0; k < 8; ++k) w[t] = (w[t] << 8) | m[off + static_cast<std::size_t>(t) * 8 + static_cast<std::size_t>(k)];
        }
        for (int t = 16; t < 80; ++t) {
            const std::uint64_t s0 = rotr(w[t - 15], 1) ^ rotr(w[t - 15], 8) ^ (w[t - 15] >> 7);
            const std::uint64_t s1 = rotr(w[t - 2], 19) ^ rotr(w[t - 2], 61) ^ (w[t - 2] >> 6);
            w[t] = w[t - 16] + s0 + w[t - 7] + s1;
        }
        std::uint64_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int t = 0; t < 80; ++t) {
            const std::uint64_t S1 = rotr(e, 14) ^ rotr(e, 18) ^ rotr(e, 41);
            const std::uint64_t ch = (e & f) ^ (~e & g);
            const std::uint64_t t1 = hh + S1 + ch + K[t] + w[t];
            const std::uint64_t S0 = rotr(a, 28) ^ rotr(a, 34) ^ rotr(a, 39);
            const std::uint64_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint64_t t2 = S0 + maj;
            hh = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }
        h[0] += a;
        h[1] += b;
        h[2] += c;
        h[3] += d;
        h[4] += e;
        h[5] += f;
        h[6] += g;
        h[7] += hh;
    }
    std::array<std::uint8_t, 64> out{};
    for (int i = 0; i < 8; ++i)
        for (int k = 0; k < 8; ++k) out[static_cast<std::size_t>(i * 8 + k)] = static_cast<std::uint8_t>(h[i] >> (56 - 8 * k));
    return out;
}

class Random {
public:
    // random.Random(str): version-2 seeding.
    explicit Random(const std::string& seed) {
        std::vector<std::uint8_t> bytes(seed.begin(), seed.end());
        const auto d = sha512(seed);
        bytes.insert(bytes.end(), d.begin(), d.end());
        // the big-endian integer's 32-bit words, least significant first, leading zero words dropped
        std::vector<std::uint32_t> key;
        for (std::size_t end = bytes.size(); end > 0;) {
            const std::size_t start = end >= 4 ? end - 4 : 0;
            std::uint32_t w = 0;
            for (std::size_t i = start; i < end; ++i) w = (w << 8) | bytes[i];
            key.push_back(w);
            end = start;
        }
        while (key.size() > 1 && key.back() == 0) key.pop_back();
        if (key.empty()) key.push_back(0);
        initByArray(key);
    }
    // random.Random(int).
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

    unsigned long long getrandbits(int k) {
        if (k < 0 || k > 64) throw std::invalid_argument("getrandbits: k out of range");
        if (k == 0) return 0;
        if (k <= 32) return genrandUint32() >> (32 - k);
        const unsigned long long lo = genrandUint32();
        const unsigned long long hi = genrandUint32() >> (64 - k);
        return lo | (hi << 32);
    }

    unsigned long long randbelow(unsigned long long n) {
        if (n == 0) return 0;
        int k = 0;
        for (unsigned long long t = n; t; t >>= 1) ++k;
        unsigned long long r = getrandbits(k);
        while (r >= n) r = getrandbits(k);
        return r;
    }

    long long randrange(long long stop) { return randrange(0, stop); }
    long long randrange(long long start, long long stop) {
        if (stop <= start) throw std::invalid_argument("empty range for randrange()");
        return start + static_cast<long long>(randbelow(static_cast<unsigned long long>(stop - start)));
    }

    template <class T>
    void shuffle(std::vector<T>& x) {
        for (std::size_t i = x.size(); i-- > 1;) {
            const std::size_t j = static_cast<std::size_t>(randbelow(i + 1));
            std::swap(x[i], x[j]);
        }
    }

private:
    static constexpr int kN = 624;
    static constexpr int kM = 397;
    static constexpr std::uint32_t kUpper = 0x80000000U;
    static constexpr std::uint32_t kLower = 0x7fffffffU;

    void initGenrand(std::uint32_t s) {
        mt_[0] = s;
        for (mti_ = 1; mti_ < kN; ++mti_)
            mt_[static_cast<std::size_t>(mti_)] = 1812433253U * (mt_[static_cast<std::size_t>(mti_ - 1)] ^ (mt_[static_cast<std::size_t>(mti_ - 1)] >> 30)) + static_cast<std::uint32_t>(mti_);
    }

    void initByArray(const std::vector<std::uint32_t>& key) {
        initGenrand(19650218U);
        std::size_t i = 1, j = 0;
        const std::size_t len = key.size();
        for (std::size_t k = (static_cast<std::size_t>(kN) > len ? static_cast<std::size_t>(kN) : len); k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1664525U)) + key[j] + static_cast<std::uint32_t>(j);
            ++i;
            ++j;
            if (i >= static_cast<std::size_t>(kN)) {
                mt_[0] = mt_[kN - 1];
                i = 1;
            }
            if (j >= len) j = 0;
        }
        for (std::size_t k = kN - 1; k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1566083941U)) - static_cast<std::uint32_t>(i);
            ++i;
            if (i >= static_cast<std::size_t>(kN)) {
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

}  // namespace mg::analysis::pyrandom
