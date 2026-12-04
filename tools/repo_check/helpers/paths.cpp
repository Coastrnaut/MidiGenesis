// Paths and text rules shared by every check (MG-836). The text rules reproduce Python's so ported checks report the
// same line numbers.
#include <system_error>

#include "repo_check.h"

namespace mg::repo_check {

fs::path pathFromUtf8(std::string_view s) {
    return fs::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
}

std::string utf8(const fs::path& p) {
    const std::u8string u = p.generic_u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

std::string relPosix(const fs::path& root, const fs::path& p) {
    std::error_code ec;
    fs::path rel = p.lexically_relative(root);
    if (rel.empty()) rel = p;
    return utf8(rel);
}

std::optional<fs::path> findRoot(const fs::path& start) {
    std::error_code ec;
    fs::path cur = fs::absolute(start, ec);
    if (ec) return std::nullopt;
    cur = cur.lexically_normal();
    while (true) {
        if (fs::is_regular_file(cur / "CMakePresets.json", ec)) return cur;
        fs::path parent = cur.parent_path();
        if (parent.empty() || parent == cur) return std::nullopt;
        cur = parent;
    }
}

std::string pySuffix(std::string_view path) {
    const auto slash = path.find_last_of('/');
    std::string_view name = slash == std::string_view::npos ? path : path.substr(slash + 1);
    const auto dot = name.find_last_of('.');
    if (dot == std::string_view::npos || dot == 0 || dot + 1 == name.size()) return {};
    return std::string(name.substr(dot));
}

std::vector<std::string> splitLines(std::string_view t) {
    std::vector<std::string> out;
    std::string cur;
    bool pending = false;  // a line has started (Python drops only a final empty remainder)
    const auto push = [&]() {
        out.push_back(cur);
        cur.clear();
        pending = false;
    };
    for (std::size_t i = 0; i < t.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(t[i]);
        if (c == '\n' || c == 0x0B || c == 0x0C || c == 0x1C || c == 0x1D || c == 0x1E) {
            push();
            continue;
        }
        if (c == '\r') {
            if (i + 1 < t.size() && t[i + 1] == '\n') ++i;
            push();
            continue;
        }
        if (c == 0xC2 && i + 1 < t.size() && static_cast<unsigned char>(t[i + 1]) == 0x85) {  // U+0085 NEL
            ++i;
            push();
            continue;
        }
        if (c == 0xE2 && i + 2 < t.size() && static_cast<unsigned char>(t[i + 1]) == 0x80 &&
            (static_cast<unsigned char>(t[i + 2]) == 0xA8 || static_cast<unsigned char>(t[i + 2]) == 0xA9)) {
            i += 2;  // U+2028 LS, U+2029 PS
            push();
            continue;
        }
        cur.push_back(static_cast<char>(c));
        pending = true;
    }
    if (pending) out.push_back(cur);
    return out;
}

std::string asciiLower(std::string_view s) {
    std::string out(s);
    for (auto& ch : out)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return out;
}

std::string trim(std::string_view s) {
    const char* ws = " \t\r\n\v\f";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string_view::npos) return {};
    const auto e = s.find_last_not_of(ws);
    return std::string(s.substr(b, e - b + 1));
}

}  // namespace mg::repo_check
