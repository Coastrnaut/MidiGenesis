// SHA-256 and CRC-32 (forwards to mg_core since MG-1026) and the tiny PNG writer of batch R6-271 (MG-847); see shot_util.h.
#include "shot_util.h"

#include "midigenesis/core/hash.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>

namespace mg::repo_check::shot {
namespace {

void be32(std::string& out, std::uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<char>((v >> s) & 0xFF));
}

}  // namespace

std::string sha256Hex(std::string_view bytes) { return mg::sha256Hex(std::string(bytes)); }  // MG-1026: product hash

std::optional<std::string> sha256File(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    const std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return sha256Hex(data);
}

std::uint32_t crc32(std::string_view bytes) { return mg::crc32(bytes); }  // MG-1026: shared CRC-32

std::string tinyPng(int seed, int w, int h) {
    std::string rows;
    for (int y = 0; y < h; ++y) {
        rows.push_back('\0');
        for (int x = 0; x < w; ++x) {
            rows.push_back(static_cast<char>((seed * 37 + x * 11 + y * 5) % 256));
            rows.push_back(static_cast<char>((seed * 13 + x) % 256));
            rows.push_back(static_cast<char>((y * 70 + seed) % 256));
        }
    }
    // zlib stream: header, stored blocks, Adler-32.
    std::string z = "\x78\x01";
    std::size_t off = 0;
    do {
        const std::size_t n = std::min<std::size_t>(65535, rows.size() - off);
        const bool last = off + n >= rows.size();
        z.push_back(static_cast<char>(last ? 1 : 0));
        z.push_back(static_cast<char>(n & 0xFF));
        z.push_back(static_cast<char>((n >> 8) & 0xFF));
        z.push_back(static_cast<char>(~n & 0xFF));
        z.push_back(static_cast<char>((~n >> 8) & 0xFF));
        z.append(rows, off, n);
        off += n;
    } while (off < rows.size());
    std::uint32_t a = 1, b = 0;
    for (unsigned char c : rows) {
        a = (a + c) % 65521;
        b = (b + a) % 65521;
    }
    be32(z, (b << 16) | a);
    auto chunk = [](const std::string& tag, const std::string& data) {
        std::string out;
        be32(out, static_cast<std::uint32_t>(data.size()));
        out += tag + data;
        be32(out, crc32(tag + data));
        return out;
    };
    std::string ihdr;
    be32(ihdr, static_cast<std::uint32_t>(w));
    be32(ihdr, static_cast<std::uint32_t>(h));
    ihdr += std::string("\x08\x02\x00\x00\x00", 5);
    return std::string("\x89PNG\r\n\x1a\n", 8) + chunk("IHDR", ihdr) + chunk("IDAT", z) + chunk("IEND", "");
}

}  // namespace mg::repo_check::shot
