#include "midigenesis/core/random.h"

#include "midigenesis/core/portable_math.h"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace mg {

std::uint64_t fnv1a64(std::string_view s) {
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

std::uint64_t splitmix64(std::uint64_t& x) {
    std::uint64_t z = (x += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

static inline std::uint64_t rotl(std::uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

RandomStream::RandomStream(std::uint64_t seed) : seed_(seed) {
    std::uint64_t st = seed;
    for (auto& s : s_) s = splitmix64(st);
}

RandomStream RandomStream::substream(std::string_view name) const {
    std::uint64_t h = fnv1a64(name);
    std::uint64_t mix = seed_ ^ rotl(h, 17) ^ 0xD1B54A32D192ED03ull;
    return RandomStream(splitmix64(mix));
}

std::uint64_t RandomStream::next() {
    const std::uint64_t result = rotl(s_[1] * 5, 7) * 9;
    const std::uint64_t t = s_[1] << 17;
    s_[2] ^= s_[0];
    s_[3] ^= s_[1];
    s_[1] ^= s_[2];
    s_[0] ^= s_[3];
    s_[2] ^= t;
    s_[3] = rotl(s_[3], 45);
    return result;
}

std::uint64_t RandomStream::below(std::uint64_t bound) {
    if (bound == 0) throw std::invalid_argument("RandomStream::below(0)");
    // Rejection sampling: threshold = 2^64 mod bound
    std::uint64_t threshold = (0 - bound) % bound;
    while (true) {
        std::uint64_t r = next();
        if (r >= threshold) return r % bound;
    }
}

int RandomStream::range(int lo, int hi) {
    if (hi < lo) throw std::invalid_argument("RandomStream::range hi < lo");
    return lo + static_cast<int>(below(static_cast<std::uint64_t>(static_cast<std::int64_t>(hi) - lo + 1)));
}

double RandomStream::uniform() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }
double RandomStream::uniform(double lo, double hi) { return lo + (hi - lo) * uniform(); }
bool RandomStream::chance(double p) { return uniform() < p; }

double RandomStream::gaussian(double mean, double stddev) {
    double u1 = uniform();
    double u2 = uniform();
    if (u1 < 1e-300) u1 = 1e-300;
    // RP-179 (C20): portable log/cos so the same seed gives the same samples on every conforming platform.
    return mean + stddev * pmath::boxMuller(u1, u2);
}

int RandomStream::weighted(const std::vector<double>& w) {
    double total = 0;
    for (double x : w)
        if (x > 0 && std::isfinite(x)) total += x;
    if (!(total > 0)) return -1;
    double r = uniform() * total;
    double acc = 0;
    int lastPositive = -1;
    for (std::size_t i = 0; i < w.size(); ++i) {
        if (!(w[i] > 0 && std::isfinite(w[i]))) continue;
        acc += w[i];
        lastPositive = static_cast<int>(i);
        if (r < acc) return static_cast<int>(i);
    }
    return lastPositive;
}

}  // namespace mg
