// Platform seam, Windows implementation (MG-986). Compiled only when WIN32 (src/CMakeLists.txt). Each function keeps
// the behaviour of the inline Windows code it replaces (campaign.cpp, tools/ledger/process.cpp, mg_job_run).
#include "midigenesis/core/platform.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winver.h>

namespace mg::platform {

namespace {

constexpr UINT kErrorModeFlags = SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX;

// UTF-8 with lone surrogates encoded as 3-byte sequences (WTF-8) -> UTF-16. Invalid bytes become U+FFFD.
std::wstring widen(std::string_view s) {
    std::wstring w;
    w.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        char32_t cp = 0xFFFD;
        size_t n = 1;
        if (c < 0x80) {
            cp = c;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
            cp = (static_cast<char32_t>(c & 0x1F) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3F);
            n = 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) {
            cp = (static_cast<char32_t>(c & 0x0F) << 12) | (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 6) |
                 (static_cast<unsigned char>(s[i + 2]) & 0x3F);
            n = 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < s.size()) {
            cp = (static_cast<char32_t>(c & 0x07) << 18) | (static_cast<char32_t>(static_cast<unsigned char>(s[i + 1]) & 0x3F) << 12) |
                 (static_cast<char32_t>(static_cast<unsigned char>(s[i + 2]) & 0x3F) << 6) | (static_cast<unsigned char>(s[i + 3]) & 0x3F);
            n = 4;
        }
        i += n;
        if (cp >= 0x10000) {
            cp -= 0x10000;
            w.push_back(static_cast<wchar_t>(0xD800 + (cp >> 10)));
            w.push_back(static_cast<wchar_t>(0xDC00 + (cp & 0x3FF)));
        } else {
            w.push_back(static_cast<wchar_t>(cp));
        }
    }
    return w;
}

// UTF-16 -> UTF-8 (lone surrogates as WTF-8 3-byte sequences).
std::string narrow(std::wstring_view w) {
    std::string out;
    out.reserve(w.size());
    for (size_t i = 0; i < w.size(); ++i) {
        char32_t cp = static_cast<char32_t>(w[i]);
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < w.size() && w[i + 1] >= 0xDC00 && w[i + 1] <= 0xDFFF) {
            cp = 0x10000 + ((cp - 0xD800) << 10) + (static_cast<char32_t>(w[i + 1]) - 0xDC00);
            ++i;
        }
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

}  // namespace

std::optional<std::string> getEnv(std::string_view name) {
    wchar_t* buf = nullptr;
    size_t len = 0;
    if (_wdupenv_s(&buf, &len, widen(name).c_str()) != 0 || buf == nullptr) {
        std::free(buf);
        return std::nullopt;
    }
    std::string v = narrow(buf);
    std::free(buf);
    return v;
}

bool setEnv(std::string_view name, std::string_view value) {
    return _wputenv_s(widen(name).c_str(), widen(value).c_str()) == 0;
}

bool unsetEnv(std::string_view name) {
    return _wputenv_s(widen(name).c_str(), L"") == 0;
}

void suppressErrorDialogs() {
    SetErrorMode(kErrorModeFlags);
}

std::string mathRuntime() {
    for (const wchar_t* name : {L"ucrtbase.dll", L"ucrtbased.dll"}) {
        const HMODULE module = GetModuleHandleW(name);
        if (!module) continue;
        const std::string label = name[7] == L'd' ? "ucrtbased" : "ucrtbase";
        // The version resource of the loaded module itself. GetFileVersionInfoW is not used: for a process without a
        // Windows 10 compatibility manifest it reports system DLLs as 6.2 (the version lie), while Python reports the
        // real file version, and the pins compare the two strings.
        const HRSRC res = FindResourceW(module, MAKEINTRESOURCEW(VS_VERSION_INFO), MAKEINTRESOURCEW(16) /* RT_VERSION */);
        const HGLOBAL loaded = res ? LoadResource(module, res) : nullptr;
        const auto* bytes = loaded ? static_cast<const unsigned char*>(LockResource(loaded)) : nullptr;
        const DWORD size = res ? SizeofResource(module, res) : 0;
        const VS_FIXEDFILEINFO* info = nullptr;
        for (DWORD at = 0; bytes && at + sizeof(VS_FIXEDFILEINFO) <= size; at += 4) {
            DWORD signature = 0;
            std::memcpy(&signature, bytes + at, sizeof signature);
            if (signature == 0xFEEF04BDu) {
                info = reinterpret_cast<const VS_FIXEDFILEINFO*>(bytes + at);
                break;
            }
        }
        if (!info) return label + " unknown";
        return label + " " + std::to_string(HIWORD(info->dwFileVersionMS)) + "." + std::to_string(LOWORD(info->dwFileVersionMS)) + "." +
               std::to_string(HIWORD(info->dwFileVersionLS)) + "." + std::to_string(LOWORD(info->dwFileVersionLS));
    }
    return "ucrtbase unknown";
}

bool errorDialogsSuppressed() {
    return (GetErrorMode() & kErrorModeFlags) == kErrorModeFlags;
}

std::tm utcCalendar(std::time_t t) {
    std::tm tm{};
    gmtime_s(&tm, &t);
    return tm;
}

CpuTimes processCpuTimes() {
    CpuTimes t;
    FILETIME created, exited, kernel, user;
    if (GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        auto toSec = [](const FILETIME& f) {
            return static_cast<double>((static_cast<std::uint64_t>(f.dwHighDateTime) << 32) | f.dwLowDateTime) * 1e-7;
        };
        t.userSeconds = toSec(user);
        t.kernelSeconds = toSec(kernel);
        t.source = "GetProcessTimes";
        return t;
    }
    t.source = "GetProcessTimes failed";
    return t;
}

std::optional<std::string> quoteArgument(std::string_view a) {
    // Inside double quotes the shell keeps & | < > ^ literally; % and " cannot be protected (MG-837 plan K1).
    std::string q = "\"";
    size_t bs = 0;
    for (char c : a) {
        if (c == '\0' || c == '\r' || c == '\n' || c == '"' || c == '%') return std::nullopt;
        if (c == '\\') {
            ++bs;
            continue;
        }
        q.append(bs, '\\');
        bs = 0;
        q.push_back(c);
    }
    q.append(bs * 2, '\\');  // backslashes before the closing quote are doubled (C runtime argument rules)
    q.push_back('"');
    return q;
}

PipeResult runShellPipe(const std::string& commandLine) {
    PipeResult res;
    std::FILE* p = _wpopen(widen("\"" + commandLine + "\"").c_str(), L"rb");
    if (!p) return res;
    char buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) res.out.append(buf, n);
    res.exitCode = _pclose(p);
    return res;
}

}  // namespace mg::platform
