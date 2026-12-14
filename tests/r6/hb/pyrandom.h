// MG-971 (the platform plan HB): a test-only reimplementation of CPython's random.Random for non-negative integer seeds
// (MT19937 with init_by_array over the 32-bit words of the seed, getrandbits, _randbelow by rejection, randrange,
// randint, choice), so a converted test draws the same points as the old Python harness for any count. It is an
// independent reference written from the published algorithm (Matsumoto and Nishimura 1998; CPython
// Modules/_randommodule.c and Lib/random.py) and never links the product's statistics code (T1).
// pyrandomSelfCheck() compares it with draws recorded once from CPython 3.12
// (specs/971-mg-971-convert-orchestrator-journal-release/evidence/pyrandom-draws.txt); any mismatch fails the program.
#pragma once

#include "report.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace hb {

class PyRandom {
public:
    explicit PyRandom(std::uint64_t seed) {
        std::vector<std::uint32_t> key;
        do {
            key.push_back(static_cast<std::uint32_t>(seed & 0xffffffffu));
            seed >>= 32;
        } while (seed != 0);
        initByArray(key);
    }

    std::uint32_t next32() {
        if (index_ >= kN) twist();
        std::uint32_t y = mt_[index_++];
        y ^= (y >> 11);
        y ^= (y << 7) & 0x9d2c5680u;
        y ^= (y << 15) & 0xefc60000u;
        y ^= (y >> 18);
        return y;
    }

    // getrandbits(k) for 1 <= k <= 32 (the only widths the converted tests need).
    std::uint32_t getrandbits(int k) { return next32() >> (32 - k); }

    // _randbelow_with_getrandbits: k = n.bit_length(); draw k bits until the value is below n.
    std::uint64_t randbelow(std::uint64_t n) {
        int k = 0;
        for (std::uint64_t t = n; t; t >>= 1) ++k;
        std::uint64_t r = getrandbits(k);
        while (r >= n) r = getrandbits(k);
        return r;
    }

    std::uint64_t randrange(std::uint64_t n) { return randbelow(n); }
    std::int64_t randint(std::int64_t a, std::int64_t b) {
        return a + static_cast<std::int64_t>(randbelow(static_cast<std::uint64_t>(b - a + 1)));
    }
    // random(): 53 bits from two draws, (a >> 5) * 2^26 + (b >> 6), divided by 2^53 (MG-973, the drift study).
    double random() {
        const std::uint32_t a = next32() >> 5;
        const std::uint32_t b = next32() >> 6;
        return (static_cast<double>(a) * 67108864.0 + static_cast<double>(b)) * (1.0 / 9007199254740992.0);
    }
    template <typename T>
    const T& choice(const std::vector<T>& v) {
        return v[static_cast<std::size_t>(randbelow(v.size()))];
    }

private:
    static constexpr int kN = 624;
    static constexpr int kM = 397;

    void initGenrand(std::uint32_t s) {
        mt_[0] = s;
        for (int i = 1; i < kN; ++i)
            mt_[i] = 1812433253u * (mt_[i - 1] ^ (mt_[i - 1] >> 30)) + static_cast<std::uint32_t>(i);
        index_ = kN;
    }

    void initByArray(const std::vector<std::uint32_t>& key) {
        initGenrand(19650218u);
        int i = 1;
        std::size_t j = 0;
        const int len = static_cast<int>(key.size());
        for (int k = (kN > len ? kN : len); k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1664525u)) + key[j] + static_cast<std::uint32_t>(j);
            ++i;
            ++j;
            if (i >= kN) {
                mt_[0] = mt_[kN - 1];
                i = 1;
            }
            if (j >= key.size()) j = 0;
        }
        for (int k = kN - 1; k; --k) {
            mt_[i] = (mt_[i] ^ ((mt_[i - 1] ^ (mt_[i - 1] >> 30)) * 1566083941u)) - static_cast<std::uint32_t>(i);
            ++i;
            if (i >= kN) {
                mt_[0] = mt_[kN - 1];
                i = 1;
            }
        }
        mt_[0] = 0x80000000u;
        index_ = kN;
    }

    void twist() {
        for (int i = 0; i < kN; ++i) {
            const std::uint32_t y = (mt_[i] & 0x80000000u) | (mt_[(i + 1) % kN] & 0x7fffffffu);
            mt_[i] = mt_[(i + kM) % kN] ^ (y >> 1) ^ ((y & 1u) ? 0x9908b0dfu : 0u);
        }
        index_ = 0;
    }

    std::array<std::uint32_t, kN> mt_{};
    int index_ = kN;
};

// The CPython draws of evidence/pyrandom-draws.txt (MG-971 T005), checked with ids <prefix>-1 .. <prefix>-5.
inline bool pyrandomSelfCheck(mgh::Report& rep, const std::string& prefix) {
    struct Row {
        std::uint64_t seed;
        std::uint32_t bits[3];
        std::uint64_t ranges[3];
    };
    const Row rows[] = {{1u, {577090037u, 2444712010u, 3639700191u}, {1u, 8u, 137u}},
                        {2u, {4106135923u, 3707026329u, 4070888059u}, {6u, 55u, 978u}},
                        {3u, {1022050301u, 2545373330u, 2337446730u}, {1u, 15u, 243u}},
                        {20261203u, {3781886026u, 539230937u, 192042622u}, {1u, 56u, 901u}}};
    const std::uint64_t ns[3] = {7u, 60u, 1000u};
    bool all = true;
    int n = 0;
    for (const auto& r : rows) {
        PyRandom g(r.seed);
        bool ok = true;
        for (auto b : r.bits) ok = ok && g.getrandbits(32) == b;
        for (int k = 0; k < 3; ++k) ok = ok && PyRandom(r.seed).randrange(ns[k]) == r.ranges[k];
        all = rep.check(ok, prefix + "-" + std::to_string(++n),
                        "test-only generator differs from the recorded CPython draws for seed " +
                            std::to_string(r.seed)) && all;
    }
    const int kill[56] = {18, 8,  31, 31, 80, 74, 42, 30, 60, 74, 58, 61, 34, 14, 27, 47, 67, 24, 87,
                          93, 22, 18, 100, 92, 49, 96, 84, 15, 71, 70, 2, 10, 74, 68, 71, 43, 88, 82,
                          27, 59, 49, 82, 5,  53, 35, 10, 46, 71, 9,  64, 32, 35, 79, 18, 12, 72};
    bool killOk = true;
    for (int s = 1; s <= 56; ++s)
        killOk = killOk && static_cast<int>(PyRandom(static_cast<std::uint64_t>(s)).randrange(100)) + 1 == kill[s - 1];
    all = rep.check(killOk, prefix + "-" + std::to_string(++n),
                    "kill-point draws for 100 labels differ from the recorded CPython draws") && all;
    return all;
}

// random() against values recorded once from CPython 3.12 (repr of the first three draws for three seeds); one check
// with the caller's id (MG-973).
inline bool pyrandomFloatSelfCheck(mgh::Report& rep, const std::string& id) {
    struct Row {
        std::uint64_t seed;
        double v[3];
    };
    const Row rows[] = {{1u, {0.13436424411240122, 0.8474337369372327, 0.763774618976614}},
                        {20261203u, {0.8805389562662652, 0.044713406977040626, 0.17485911630308304}},
                        {20261214u, {0.09202870953605446, 0.34215568059891466, 0.8814916166512639}}};
    bool ok = true;
    for (const auto& r : rows) {
        PyRandom g(r.seed);
        for (double v : r.v) ok = ok && g.random() == v;
    }
    return rep.check(ok, id, "test-only random() differs from the recorded CPython draws");
}

}  // namespace hb
