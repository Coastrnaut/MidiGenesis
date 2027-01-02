// See files.h.
#include "files.h"

#include "cli.h"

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

namespace {

bool (*g_listFault)(const fs::path&) = nullptr;

std::string rootName(const fs::path& root) {
    const std::string name = pathToUtf8(root.filename());
    return name.empty() || name == "." ? pathToUtf8(root) : name;
}

[[noreturn]] void refuseList(const std::string& message) { throw EvidenceError(kExitIo, "evidence.io.list", message); }

bool isGone(const fs::path& p) {
    std::error_code ec;
    return fs::symlink_status(p, ec).type() == fs::file_type::not_found;
}

void listInto(std::vector<ListedEntry>& out, const fs::path& root, const fs::path& folder, bool deep,
              const std::function<bool(const std::string&)>& leaveOut) {
    const auto refuse = [&] {
        refuseList(folder == root ? "cannot list all of the folder " + rootName(root)
                                  : "cannot list all of the folder " + pathToUtf8(folder.lexically_relative(root)) + " in " + rootName(root));
    };
    std::error_code ec;
    fs::directory_iterator it(folder, ec);
    if (ec) {
        if (folder != root && isGone(folder)) return;  // removed since its name was read
        refuse();
    }
    for (const fs::directory_iterator end; it != end; it.increment(ec)) {
        const fs::path path = it->path();
        if (g_listFault && g_listFault(path)) refuse();
        const std::string rel = pathToUtf8(path.lexically_relative(root));
        if (leaveOut && leaveOut(rel)) continue;
        std::error_code other;
        const fs::file_type target = it->status(other).type(), self = it->symlink_status(other).type();
        if ((target == fs::file_type::none || target == fs::file_type::not_found || self == fs::file_type::none) && isGone(path)) continue;
        if (target == fs::file_type::none || target == fs::file_type::not_found || self == fs::file_type::none)
            refuseList("cannot tell whether " + rel + " in " + rootName(root) + " is a file or a folder");
        out.push_back({path, target == fs::file_type::regular, target == fs::file_type::directory});
        if (deep && self == fs::file_type::directory) listInto(out, root, path, deep, leaveOut);
    }
    if (ec) refuse();  // an error in the middle also ends the loop
}

std::vector<ListedEntry> listFrom(const fs::path& root, bool deep, const std::function<bool(const std::string&)>& leaveOut) {
    std::vector<ListedEntry> out;
    std::error_code ec;
    const auto kind = fs::status(root, ec).type();
    if (kind == fs::file_type::not_found) return out;
    if (kind != fs::file_type::directory) refuseList(rootName(root) + " cannot be read as a folder");
    listInto(out, root, root, deep, leaveOut);
    return out;
}

}  // namespace

void setListFaultHook(bool (*hook)(const fs::path& entry)) { g_listFault = hook; }

std::vector<ListedEntry> listAll(const fs::path& root, const std::function<bool(const std::string& rel)>& leaveOut) {
    return listFrom(root, true, leaveOut);
}

std::vector<ListedEntry> listFolder(const fs::path& folder) { return listFrom(folder, false, {}); }

std::string bytesOrRefuse(const fs::path& p, const std::string& what) {
    auto b = readBytes(p);
    if (!b) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + what);
    return std::move(*b);
}

std::string sha256OrRefuse(const fs::path& p, const std::string& what) {
    const auto h = fileSha256(p);
    if (!h) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + what);
    return *h;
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
