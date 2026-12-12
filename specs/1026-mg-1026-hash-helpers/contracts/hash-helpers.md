# Contract: hash helpers (MG-1026)

## include/midigenesis/core/hash.h (namespace mg)
```text
inline constexpr std::uint64_t kMgFnvBasis = 1469598103934665603ull;
inline constexpr std::uint64_t kStdFnvBasis = 14695981039346656037ull;
inline constexpr std::uint64_t kFnvPrime = 1099511628211ull;
constexpr std::uint64_t fnv1a64Update(std::uint64_t h, std::string_view bytes);
constexpr std::uint64_t fnv1a64(std::string_view bytes, std::uint64_t basis);   // overload; fnv1a64(text) keeps kMgFnvBasis
std::uint32_t crc32Update(std::uint32_t crc, const unsigned char* data, std::size_t size);  // crc starts at 0
std::uint32_t crc32(std::string_view bytes);
std::string sha256HexLf(std::string_view text);
```
Plus the existing `sha256Hex`, `sha256File` from core/project.h.

## Published values (typed in tests)
- SHA-256: "" e3b0c442...b855, "abc" ba7816bf...15ad, 448-bit 248d6a61...06c1, 896-bit cf5b16a7...e9d1,
  1e6 x "a" cdc76e5c...c0  (full strings in the test)
- CRC-32("123456789") = 0xcbf43926
- FNV-1a 64 standard: "" 0xcbf29ce484222325, "a" 0xaf63dc4c8601ec8c

## CTest
| Test | Covers |
|---|---|
| core.util_hash_vectors | FR-001, FR-011, SC-001 |
| core.util_hash_large_file (RUN_SERIAL) | FR-001, SC-001 |
| core.util_hash_errors | FR-002, SC-001 |
| core.util_crc_fnv | FR-005, FR-006, SC-004 |
| governance.r8_oracle_contamination | FR-004, FR-007, FR-008, SC-002, SC-003 |
| existing caller tests | FR-003, FR-009, SC-004 |
