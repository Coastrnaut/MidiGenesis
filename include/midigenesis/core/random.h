#pragma once
// Deterministic, platform-independent random streams (MG-019).
// std::uniform_*_distribution is implementation-defined, so all sampling is implemented here.
#include <cstdint>
#include <string_view>
#include <vector>

namespace mg {

std::uint64_t fnv1a64(std::string_view s);
std::uint64_t splitmix64(std::uint64_t& state);

// xoshiro256** seeded through SplitMix64.
class RandomStream {
public:
    explicit RandomStream(std::uint64_t seed = 0);
    // Child stream derived from this stream's seed and a stable name; independent of draw order.
    RandomStream substream(std::string_view name) const;
    std::uint64_t seed() const { return seed_; }

    std::uint64_t next();
    std::uint64_t below(std::uint64_t bound);         // unbiased [0, bound), bound > 0
    int range(int lo, int hiInclusive);               // unbiased [lo, hi]
    double uniform();                                 // [0, 1) with 53-bit resolution
    double uniform(double lo, double hi);
    bool chance(double p);
    double gaussian(double mean = 0.0, double stddev = 1.0);  // Box-Muller, deterministic
    // Weighted choice; returns -1 if no positive finite weight.
    int weighted(const std::vector<double>& weights);
    template <class T>
    void shuffle(std::vector<T>& v) {
        for (std::size_t i = v.size(); i > 1; --i) {
            std::size_t j = static_cast<std::size_t>(below(i));
            std::swap(v[i - 1], v[j]);
        }
    }

private:
    std::uint64_t seed_;
    std::uint64_t s_[4];
};

}  // namespace mg
