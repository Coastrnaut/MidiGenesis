#pragma once
// MG-929 (Round 7 G5b): CPython 3.12 random.Random (MT19937) for the ports of experiment code that draws from it
// (E43 control.random and the sign-flip permutation p above 16 values, E06 and E60 make_cases). Same seed, same draws:
// int seeds use init_by_array over the 32-bit words of |n|; str seeds use version 2 seeding (the integer of the UTF-8
// bytes followed by their SHA-512 digest, big-endian). Qt-free, no I/O, deterministic.
// Lives in core (one implementation) so mgl's chart expansion can draw from it without an mgl -> analysis edge;
// include/midigenesis/analysis/py_random.h keeps the old mg::analysis::pyrandom name as an alias.
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mg::pyrandom {

// SHA-512 digest (64 bytes) of `data`.
std::vector<std::uint8_t> sha512(std::string_view data);

class PyRandom {
public:
    explicit PyRandom(std::uint64_t seed);       // random.Random(int)
    explicit PyRandom(std::string_view seed);    // random.Random(str), version 2
    std::uint32_t genrandUint32();
    double random();                              // [0, 1), 53 bits
    std::uint32_t getrandbits(int k);             // 1 <= k <= 32
    std::uint64_t randbelow(std::uint64_t n);     // _randbelow_with_getrandbits, n in [1, 2^32]
    std::uint64_t randrange(std::uint64_t n) { return randbelow(n); }
    template <class T>
    void shuffle(std::vector<T>& x) {
        for (std::size_t i = x.size(); i-- > 1;) {
            const auto j = static_cast<std::size_t>(randbelow(i + 1));
            std::swap(x[i], x[j]);
        }
    }

private:
    void initByArray(const std::vector<std::uint32_t>& key);
    std::uint32_t mt_[624];
    int mti_ = 625;
};

}  // namespace mg::pyrandom
