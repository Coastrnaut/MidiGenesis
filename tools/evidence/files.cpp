// See files.h.
#include "files.h"

#include "midigenesis/core/project.h"

#include <fstream>
#include <iterator>
#include <system_error>

namespace mgevidence {

fs::path pathFromUtf8(std::string_view s) {
    return fs::path(std::u8string(s.begin(), s.end()));
}

std::string pathToUtf8(const fs::path& p) {
    const std::u8string u = p.generic_u8string();
    return std::string(u.begin(), u.end());
}

std::string relativeUtf8(const fs::path& p, const fs::path& base) {
    std::error_code ec;
    const fs::path rel = fs::relative(p, base, ec);
    if (ec || rel.empty() || *rel.begin() == "..") return pathToUtf8(p);
    return pathToUtf8(rel);
}

std::optional<std::string> readBytes(const fs::path& p) {
    std::error_code ec;  // libc++ opens a folder and reads 0 bytes; only a regular file has bytes (Windows already refuses)
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) return std::nullopt;
    return data;
}

bool writeBytes(const fs::path& p, std::string_view data) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    out.flush();
    return static_cast<bool>(out);
}

namespace {
void (*g_killPoint)(const std::string&) = nullptr;
}

void setKillPointHook(void (*hook)(const std::string& label)) { g_killPoint = hook; }

void killPoint(const std::string& label) {
    if (g_killPoint) g_killPoint(label);
}

fs::path atomicTemp(const fs::path& p) {
    fs::path tmp = p;
    tmp.replace_filename(fs::path(u8".") += p.filename() += fs::path(u8".tmp"));
    return tmp;
}

bool atomicWrite(const fs::path& p, std::string_view data) {
    const fs::path tmp = atomicTemp(p);
    if (!writeBytes(tmp, data)) return false;
    killPoint("atomic:" + pathToUtf8(p.filename()));
    std::error_code ec;
    fs::rename(tmp, p, ec);
    if (ec) {
        fs::remove(tmp, ec);
        return false;
    }
    return true;
}

std::string sha256(std::string_view data) {
    return mg::sha256Hex(std::string(data));
}

std::string crlfToLf(std::string_view data) {
    std::string out;
    out.reserve(data.size());
    for (std::size_t i = 0; i < data.size(); ++i) {
        if (data[i] == '\r' && i + 1 < data.size() && data[i + 1] == '\n') continue;
        out.push_back(data[i]);
    }
    return out;
}

std::optional<std::string> fileSha256(const fs::path& p) {
    auto b = readBytes(p);
    if (!b) return std::nullopt;
    return sha256(*b);
}

std::optional<std::string> fileSha256Lf(const fs::path& p) {
    auto b = readBytes(p);
    if (!b) return std::nullopt;
    return sha256(crlfToLf(*b));
}

}  // namespace mgevidence
