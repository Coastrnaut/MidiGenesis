// Repository file list and file reading (MG-836). The list normally comes from `git ls-files` written by the CTest
// driver; planted temporary trees are walked with the pruning rules of the former scripts/ file-list helper (removed by MG-869).
#include <algorithm>
#include <fstream>
#include <iterator>
#include <set>
#include <system_error>

#include "repo_check.h"

namespace mg::repo_check {
namespace {
const std::set<std::string> kAnyLevelSkip = {".git", "node_modules", "__pycache__", ".venv", "venv", ".vs",
                                             ".mypy_cache", ".pytest_cache"};
const std::set<std::string> kTopLevelSkip = {"build", "out", ".claude"};
}  // namespace

std::optional<std::string> readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::string s((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) return std::nullopt;
    return s;
}

bool writeText(const fs::path& p, std::string_view text) {
    std::error_code ec;
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return static_cast<bool>(out);
}

std::vector<std::string> walkFiles(const fs::path& root) {
    std::set<std::string> out;
    std::error_code ec;
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        const fs::directory_entry& e = *it;
        const std::string name = utf8(e.path().filename());
        std::error_code ec2;
        if (e.is_directory(ec2)) {
            const bool top = it.depth() == 0;
            if (kAnyLevelSkip.count(name) || (top && kTopLevelSkip.count(name))) it.disable_recursion_pending();
            continue;
        }
        if (e.is_regular_file(ec2)) out.insert(relPosix(root, e.path()));
    }
    return {out.begin(), out.end()};
}

std::vector<std::string> listFiles(const fs::path& root, const std::optional<fs::path>& listFile) {
    if (!listFile) return walkFiles(root);
    std::set<std::string> out;
    const auto text = readText(*listFile);
    if (!text) return walkFiles(root);
    std::string cur;
    const auto flush = [&]() {
        while (!cur.empty() && cur.back() == '\r') cur.pop_back();
        if (!cur.empty()) {
            std::error_code ec;
            if (fs::is_regular_file(root / pathFromUtf8(cur), ec)) out.insert(cur);
        }
        cur.clear();
    };
    for (char c : *text) {
        if (c == '\0' || c == '\n')
            flush();
        else
            cur.push_back(c);
    }
    flush();
    return {out.begin(), out.end()};
}

std::optional<mg::Json> readJson(const fs::path& p, std::string* error) {
    const auto text = readText(p);
    if (!text) {
        if (error) *error = "cannot read " + utf8(p);
        return std::nullopt;
    }
    auto parsed = mg::Json::parse(*text);
    if (!parsed.ok()) {
        if (error) *error = "malformed JSON in " + utf8(p) + ": " + parsed.error().message;
        return std::nullopt;
    }
    return std::move(parsed).value();
}

}  // namespace mg::repo_check
