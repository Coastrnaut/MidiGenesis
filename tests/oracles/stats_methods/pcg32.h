// PCG32 (XSH RR 64/32) of mg_oracle_stats_methods (MG-1048), written from O'Neill 2014 ("PCG: A family of simple fast
// space-efficient statistically good algorithms for random number generation", HMC-CS-2014-0905, section 6.3.1 and the
// minimal C implementation it describes). The Monte Carlo bootstrap draws from it; it is a different generator family
// from the product's, so Monte Carlo agreement does not rest on a shared stream (PROTOCOL.md).
#pragma once

#include <cstdint>

namespace sm {

class Pcg32 {
public:
    // Seeding as published: state 0, increment (stream << 1) | 1, one step, add the seed, one step.
    Pcg32(std::uint64_t seed, std::uint64_t stream);
    std::uint32_t next();
    // Uniform integer in [0, bound) without modulo bias: draws below 2^32 mod bound are rejected (bound >= 1).
    std::uint32_t below(std::uint32_t bound);

private:
    std::uint64_t state_ = 0;
    std::uint64_t inc_ = 1;
};

}  // namespace sm
