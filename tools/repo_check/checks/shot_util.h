#pragma once
// Byte helpers of the screenshot-inventory check (batch R6-271, MG-847): a std-only SHA-256 (FIPS 180-4) and the tiny
// RGB PNG writer of its synthetic self-test captures (zlib stream with stored blocks, CRC-32, Adler-32). Standard
// C++20 only; no subcommand is registered here.
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace mg::repo_check::shot {

std::string sha256Hex(std::string_view bytes);
// SHA-256 of a file's bytes; nullopt when it cannot be read.
std::optional<std::string> sha256File(const std::filesystem::path& p);
std::uint32_t crc32(std::string_view bytes);
// The 6x4 RGB image of screenshot_inventory.py tiny_png(seed): every pixel differs by seed and position.
std::string tinyPng(int seed, int w = 6, int h = 4);

}  // namespace mg::repo_check::shot
