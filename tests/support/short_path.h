// Windows' short (8.3) name of an existing path, for tests of two spellings of one folder: a person with a long user name
// gets paths such as C:/Users/RUNNER~1/... from the temp folder, while other places name the same folder in full. Tests only.
#pragma once

#include <filesystem>
#include <optional>
#include <string>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mgtest {

// The short form of `existing`, or nullopt when the disk keeps no short names there, or off Windows. The caller then
// skips its check and says so.
inline std::optional<std::filesystem::path> shortFormOf(const std::filesystem::path& existing) {
#if defined(_WIN32)
    const std::wstring wide = std::filesystem::path(existing).make_preferred().wstring();
    const DWORD n = ::GetShortPathNameW(wide.c_str(), nullptr, 0);
    if (n == 0) return std::nullopt;
    std::wstring out(n, L'\0');
    const DWORD got = ::GetShortPathNameW(wide.c_str(), out.data(), n);
    if (got == 0 || got >= n) return std::nullopt;
    out.resize(got);
    if (out == wide) return std::nullopt;  // no part of it has a short name here
    return std::filesystem::path(out);
#else
    (void)existing;
    return std::nullopt;
#endif
}

}  // namespace mgtest
