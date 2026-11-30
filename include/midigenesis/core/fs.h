#pragma once
// UTF-8 std::string -> filesystem path (std::filesystem::u8path is deprecated in C++20).
#include <filesystem>
#include <string>

namespace mg {
inline std::filesystem::path pathFromUtf8(const std::string& s) {
    return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
}
inline std::string pathToUtf8(const std::filesystem::path& p) {
    auto u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}
}  // namespace mg
