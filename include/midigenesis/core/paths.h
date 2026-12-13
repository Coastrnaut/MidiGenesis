#pragma once
// Shared path helpers (MG-1025): folder containment and the repository-root finder. Header-only, std::filesystem only
// (Qt-free, network-free). Contract: specs/1025-mg-1025-one-durable-atomic-writer-read/contracts/file-io-paths.md.
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

#include "midigenesis/core/errors.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg {

// Exact: components compare byte for byte. Insensitive: ASCII letters compare without case (other bytes exactly).
enum class CaseRule { Exact, Insensitive };

namespace detail {
inline bool samePathComponent(const std::filesystem::path& a, const std::filesystem::path& b, CaseRule rule) {
    if (rule == CaseRule::Exact) return a == b;
    const std::string x = pathToUtf8(a), y = pathToUtf8(b);
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        auto lo = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        if (lo(x[i]) != lo(y[i])) return false;
    }
    return true;
}
}  // namespace detail

namespace detail {
// MG-1093b FR-007: true when a component of `target` (absolute, lexically normal) is a link whose chain ends at a
// missing path, or is longer than 40 links. weakly_canonical would append the rest of such a path lexically and so
// judge it by where the link sits rather than where it points.
inline bool throughDanglingLink(const std::filesystem::path& target) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path prefix;
    for (const auto& part : target) {
        prefix /= part;
        const auto st = fs::symlink_status(prefix, ec);
        if (ec || !fs::exists(st)) return false;  // the rest does not exist yet: no link below to follow
        if (!fs::is_symlink(st)) continue;
        fs::path hop = prefix;
        for (int n = 0;; ++n) {
            if (n >= 40) return true;
            const fs::path next = fs::read_symlink(hop, ec);
            if (ec) return true;
            hop = (next.is_absolute() ? next : hop.parent_path() / next).lexically_normal();
            const auto hs = fs::symlink_status(hop, ec);
            if (ec || !fs::exists(hs)) return true;  // the chain ends at a missing path
            if (!fs::is_symlink(hs)) break;
        }
    }
    return false;
}
}  // namespace detail

// True when `target` is `dir` itself or lies under it. Both are made absolute (against the current folder) and
// weakly canonical (existing links resolved, so a link inside `dir` that points outside is outside), then compared
// component by component; empty components of `dir` (a trailing separator) are skipped. Never throws. MG-1093b: a
// path through a dangling link (or a chain over 40 links) is outside.
inline bool isInsideDir(const std::filesystem::path& target, const std::filesystem::path& dir, CaseRule rule) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (detail::throughDanglingLink(fs::absolute(target, ec).lexically_normal())) return false;
    const fs::path t = fs::weakly_canonical(fs::absolute(target, ec), ec);
    const fs::path d = fs::weakly_canonical(fs::absolute(dir, ec), ec);
    auto ti = t.begin();
    for (auto di = d.begin(); di != d.end(); ++di, ++ti) {
        if (di->empty()) continue;
        if (ti == t.end() || !detail::samePathComponent(*ti, *di, rule)) return false;
    }
    return true;
}

// How the file system treats letter case at `path`, found by reading only: the nearest existing folder is looked up again
// with the letters of its name in the other case. A name without letters tells nothing, so its parent is asked next;
// without any answer the platform's usual rule holds.
inline CaseRule caseRuleAt(const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path at = fs::weakly_canonical(fs::absolute(path, ec), ec);
    while (!at.empty()) {
        std::string other = pathToUtf8(at.filename());
        bool letters = false;
        for (char& c : other) {
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) continue;
            c = static_cast<char>(c ^ ('a' - 'A'));
            letters = true;
        }
        if (letters && fs::exists(at, ec))
            return fs::equivalent(at, at.parent_path() / pathFromUtf8(other), ec) ? CaseRule::Insensitive : CaseRule::Exact;
        const fs::path parent = at.parent_path();
        if (parent == at) break;
        at = parent;
    }
    return platform::kCaseInsensitiveFileNames ? CaseRule::Insensitive : CaseRule::Exact;
}

// MG-1387: true when both names mean one file; every check that an output is not its own input uses this. Two existing
// files: the file system's identity decides (hard and symbolic links are followed). Exactly one exists: only the same
// full name counts, because another spelling of it would exist too. Neither exists: the full names are compared by
// caseRuleAt (ASCII letters). Never throws.
inline bool isSameFile(const std::filesystem::path& x, const std::filesystem::path& y) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const bool haveX = fs::exists(x, ec), haveY = fs::exists(y, ec);
    if (haveX && haveY) {
        const bool same = fs::equivalent(x, y, ec);
        if (!ec) return same;  // unreadable identity: the names are the best answer left
    }
    const auto full = [&ec](const fs::path& p) {
        return fs::weakly_canonical(fs::absolute(p, ec), ec).lexically_normal().make_preferred();
    };
    const fs::path fx = full(x);
    return detail::samePathComponent(fx, full(y), haveX != haveY ? CaseRule::Exact : caseRuleAt(fx));
}

// The nearest folder at or above `start` (absolute, lexically normal) that holds a regular file named `marker`.
// io.not_found when the file-system root is reached without one (or `start` cannot be made absolute).
inline Result<std::filesystem::path> findRepoRoot(const std::filesystem::path& start, std::string_view marker) {
    namespace fs = std::filesystem;
    using R = Result<fs::path>;
    std::error_code ec;
    fs::path cur = fs::absolute(start, ec);
    if (ec) return R::fail(std::string(err::kIoNotFound), "cannot make '" + pathToUtf8(start) + "' absolute: " + ec.message());
    cur = cur.lexically_normal();
    const fs::path name = pathFromUtf8(std::string(marker));
    while (true) {
        if (fs::is_regular_file(cur / name, ec)) return cur;
        fs::path parent = cur.parent_path();
        if (parent.empty() || parent == cur)
            return R::fail(std::string(err::kIoNotFound),
                           "no '" + std::string(marker) + "' at or above '" + pathToUtf8(start) + "'");
        cur = parent;
    }
}

}  // namespace mg
