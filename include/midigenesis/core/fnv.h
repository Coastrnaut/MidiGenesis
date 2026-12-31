#pragma once
// The one FNV-1a 64 byte routine and its two starting values (MG-1026). It stands apart from core/hash.h, which includes the
// song model, so that mg_platform, the library below mg_core, can use it too. Everybody else includes core/hash.h.
#include <cstdint>
#include <string_view>

namespace mg {

inline constexpr std::uint64_t kMgFnvBasis = 1469598103934665603ull;
inline constexpr std::uint64_t kStdFnvBasis = 14695981039346656037ull;
inline constexpr std::uint64_t kFnvPrime = 1099511628211ull;

constexpr std::uint64_t fnv1a64Update(std::uint64_t h, std::string_view bytes) {
    for (char c : bytes) {
        h ^= static_cast<unsigned char>(c);
        h *= kFnvPrime;
    }
    return h;
}

constexpr std::uint64_t fnv1a64(std::string_view bytes, std::uint64_t basis) { return fnv1a64Update(basis, bytes); }

}  // namespace mg
