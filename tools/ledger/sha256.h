// SHA-256 (FIPS 180-4) of bytes and files, lowercase hex (MG-837, R6-261). Standard C++ only.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace mgledger {

std::string sha256Hex(std::string_view data);
std::optional<std::string> sha256File(const std::filesystem::path& p);

}  // namespace mgledger
