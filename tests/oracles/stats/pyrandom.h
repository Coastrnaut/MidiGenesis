// Python `random.Random` emulation for the independent statistics oracles (MG-863, R6-287).
// Standard C++20 only; shares no code with the product. Reproduces the call results of CPython's Mersenne Twister
// (init_by_array seeding of a small non-negative integer, random(), getrandbits(k <= 32), randint) so the oracles
// build exactly the datasets the former Python oracles built.
#pragma once

#include <array>
#include <cstdint>

namespace oracle {

class PyRandom {
public:
    explicit PyRandom(std::uint32_t seed);
    std::uint32_t next32();                          // genrand_uint32
    double random();                                 // genrand_res53
    std::uint32_t getrandbits(int k);                // 1 <= k <= 32
    std::int64_t randint(std::int64_t a, std::int64_t b);  // a + _randbelow(b - a + 1)

private:
    std::array<std::uint32_t, 624> mt_{};
    int mti_ = 625;
    void initGenrand(std::uint32_t s);
};

}  // namespace oracle
