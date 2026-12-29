// MG-4218 file identity, Windows implementation (include/midigenesis/core/file_identity.h). Compiled only when WIN32
// (src/CMakeLists.txt).
#include "midigenesis/core/file_identity.h"

#include <cstdio>
#include <cwctype>
#include <system_error>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace mg::platform {

std::optional<std::string> fileIdentity(const std::filesystem::path& path, bool* complete) {
    if (complete) *complete = true;  // the volume serial and file id are never given again while the file exists
    HANDLE h = ::CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                             FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return std::nullopt;
    std::optional<std::string> out;
    char buf[96];
    FILE_ID_INFO id{};
    BY_HANDLE_FILE_INFORMATION info{};
    if (::GetFileType(h) == FILE_TYPE_DISK && ::GetFileInformationByHandleEx(h, FileIdInfo, &id, sizeof(id))) {
        std::string hex;
        for (BYTE b : id.FileId.Identifier) {
            std::snprintf(buf, sizeof(buf), "%02x", static_cast<unsigned>(b));
            hex += buf;
        }
        std::snprintf(buf, sizeof(buf), "%016llx:", static_cast<unsigned long long>(id.VolumeSerialNumber));
        out = std::string(buf) + hex;
    } else if (::GetFileInformationByHandle(h, &info)) {
        std::snprintf(buf, sizeof(buf), "%08lx:%08lx%08lx", static_cast<unsigned long>(info.dwVolumeSerialNumber),
                      static_cast<unsigned long>(info.nFileIndexHigh), static_cast<unsigned long>(info.nFileIndexLow));
        out = buf;
    }
    ::CloseHandle(h);
    return out;
}

namespace {
// `p` with its short names (C:/Users/RUNNER~1) written in full, as far as it exists; the rest as written. Links are not followed.
std::filesystem::path withLongNames(const std::filesystem::path& p) {
    std::filesystem::path head = p, tail;
    while (!head.empty()) {
        const std::wstring wide = std::filesystem::path(head).make_preferred().wstring();
        if (const DWORD n = ::GetLongPathNameW(wide.c_str(), nullptr, 0); n > 0) {
            std::wstring out(n, L'\0');
            const DWORD got = ::GetLongPathNameW(wide.c_str(), out.data(), n);
            if (got == 0 || got >= n) return p;
            out.resize(got);
            return tail.empty() ? std::filesystem::path(out) : std::filesystem::path(out) / tail;
        }
        const std::filesystem::path up = head.parent_path();
        if (up == head) break;
        if (!head.filename().empty()) tail = tail.empty() ? head.filename() : head.filename() / tail;
        head = up;
    }
    return p;
}
}  // namespace

std::string comparablePath(const std::filesystem::path& path) {
    if (path.empty()) return {};
    std::error_code ec;
    std::filesystem::path abs = std::filesystem::absolute(path, ec);
    if (ec) abs = path;
    // Short-paths audit: the short and the long name of one folder are one place (no false "this song was moved").
    std::wstring w = withLongNames(abs.lexically_normal()).lexically_normal().generic_wstring();
    while (w.size() > 3 && w.back() == L'/') w.pop_back();
    for (auto& c : w) c = static_cast<wchar_t>(std::towlower(c));
    const std::u8string u = std::filesystem::path(w).u8string();
    return std::string(u.begin(), u.end());
}

}  // namespace mg::platform
