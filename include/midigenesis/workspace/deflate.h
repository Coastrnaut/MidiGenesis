#pragma once
// MG-3851: an in-house DEFLATE writer and reader (RFC 1951, "DEFLATE Compressed Data Format Specification version 1.3")
// for compact portable archives (ZIP method 8, PKWARE APPNOTE 4.4.5). Owner decision 321: no compression library and no
// download. Part of mg_core: no Qt, no network.
//
// Writer: LZ77 over a 32 KiB window (3-byte hash chains of at most 64 steps, matches of 3 to 258 bytes) and one final
// fixed-Huffman block. Deterministic: the same input always gives the same bytes.
// Reader: stored, fixed-Huffman and dynamic-Huffman blocks. The output is bounded by the declared size; any malformed
// stream is refused with ws.archive.deflate and a short reason (reserved block type, stored length check, bad code
// lengths, bad symbol, distance too far back, stream ends early, more data than declared, less data than declared,
// trailing bytes after the stream).
#include <cstdint>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"

namespace mg::ws {

inline constexpr const char* kDeflateError = "ws.archive.deflate";

std::string deflateBytes(std::string_view input);
Result<std::string> inflateBytes(std::string_view stream, std::uint64_t declaredSize);

}  // namespace mg::ws
