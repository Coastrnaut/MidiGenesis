#pragma once
// Shared hash helpers (MG-1026, Round 8 F08-4). Part of mg_core: no Qt, header-only.
//   FNV-1a 64: two offset bases are in use and both stay. kMgFnvBasis is the value the project has used since MG-001
//   (it differs from the published basis; every stored id and seed derived with it keeps its value). kStdFnvBasis is the
//   published FNV-1a 64 offset basis (MGL motif identities). mg::fnv1a64(text) in core/random.h keeps kMgFnvBasis.
//   CRC-32: the reflected 0xEDB88320 polynomial (zip, PNG); crc32Update(0, ...) starts a new value.
//   SHA-256: sha256Hex / sha256File live in core/project.h; sha256HexLf hashes text with each CR directly before LF
//   dropped (a lone CR is kept).
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "midigenesis/core/project.h"
#include "midigenesis/core/text.h"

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

namespace detail {
constexpr std::array<std::uint32_t, 256> makeCrc32Table() {
    std::array<std::uint32_t, 256> t{};
    for (std::uint32_t i = 0; i < 256; ++i) {
        std::uint32_t c = i;
        for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        t[i] = c;
    }
    return t;
}
inline constexpr std::array<std::uint32_t, 256> kCrc32Table = makeCrc32Table();
}  // namespace detail

// crc starts at 0; returns the CRC-32 of every byte passed so far.
inline std::uint32_t crc32Update(std::uint32_t crc, const unsigned char* data, std::size_t size) {
    std::uint32_t c = crc ^ 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) c = detail::kCrc32Table[(c ^ data[i]) & 0xffu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

inline std::uint32_t crc32(std::string_view bytes) {
    return crc32Update(0, reinterpret_cast<const unsigned char*>(bytes.data()), bytes.size());
}

inline std::string sha256HexLf(std::string_view text) { return sha256Hex(text::crlfToLf(text)); }

}  // namespace mg
