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

// The answer about two names (MG-4870). Unknown: the system could not say; a place that guards a file counts it as Yes.
enum class SameFile { No, Yes, Unknown };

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

// Asks the file system whether two existing names are one file; `ec` is set when it cannot say. Only a test gives another one.
using FileIdentityQuestion = bool (*)(const std::filesystem::path&, const std::filesystem::path&, std::error_code&);

// MG-4869: the first name in `path` that the system itself would change, or nothing: Windows takes a blank or a point at the end
// of a folder's name away, and then the folder is made under another name than the one that is asked for later.
inline std::string nameTheSystemChanges(const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    fs::path prefix;
    for (const auto& part : path) {
        prefix /= part;
        if (part.empty() || part == "." || part == ".." || part == path.root_name() || part == path.root_directory()) continue;
        std::error_code ec;
        const fs::path full = fs::absolute(prefix, ec);
        if (!ec && full.filename() != part) return pathToUtf8(part);
    }
    return {};
}
inline std::string changedNameText(const std::string& name) {
    return "a folder name can't end with a blank or a point here: '" + name + "'; choose another name; nothing was created";
}

// Whether a folder at or above `target` is the folder `dir`, by the file system's identity: a network path or a mapped drive
// is another spelling of the same place. Existing links in `target` are resolved first, so a link inside `dir` that points
// outside is outside. A `target` that does not exist yet is judged by the folders above it. Unknown when `dir` or the
// nearest existing folder cannot be examined; folders further up that cannot (a server's name) are passed. Never throws.
inline SameFile compareFolders(const std::filesystem::path& target, const std::filesystem::path& dir, FileIdentityQuestion ask = nullptr) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::exists(dir, ec)) return ec ? SameFile::Unknown : SameFile::No;
    const fs::path full = fs::absolute(target, ec);
    if (ec) return SameFile::Unknown;
    fs::path at = fs::weakly_canonical(full, ec);
    if (ec || at.empty()) at = full.lexically_normal();
    for (bool nearest = true; !at.empty();) {
        const bool there = fs::exists(at, ec);
        const bool same = there && !ec && (ask ? ask(at, dir, ec) : fs::equivalent(at, dir, ec));
        if (same && !ec) return SameFile::Yes;
        if (nearest && ec) return SameFile::Unknown;
        nearest = nearest && !there;
        const fs::path parent = at.parent_path();
        if (parent == at) break;
        at = parent;
    }
    return SameFile::No;
}

// True when `target` is `dir` itself or lies under it. Both are made absolute (against the current folder) and
// weakly canonical (existing links resolved, so a link inside `dir` that points outside is outside), then compared
// component by component; empty components of `dir` (a trailing separator) are skipped. Never throws. MG-1093b: a
// path through a dangling link (or a chain over 40 links) is outside. MG-4870: names that differ are asked by identity too.
// Unknown when a place cannot be examined.
inline SameFile compareInside(const std::filesystem::path& target, const std::filesystem::path& dir, CaseRule rule, FileIdentityQuestion ask = nullptr) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (detail::throughDanglingLink(fs::absolute(target, ec).lexically_normal())) return SameFile::No;
    const fs::path t = fs::weakly_canonical(fs::absolute(target, ec), ec);
    const fs::path d = fs::weakly_canonical(fs::absolute(dir, ec), ec);
    auto ti = t.begin();
    for (auto di = d.begin(); di != d.end(); ++di, ++ti) {
        if (di->empty()) continue;
        if (ti == t.end() || !detail::samePathComponent(*ti, *di, rule)) return compareFolders(target, dir, ask);
    }
    return SameFile::Yes;
}

// Every caller refuses on true, so a place that cannot be examined counts as inside.
inline bool isInsideDir(const std::filesystem::path& target, const std::filesystem::path& dir, CaseRule rule, FileIdentityQuestion ask = nullptr) {
    return compareInside(target, dir, rule, ask) != SameFile::No;
}

// The full name of `p` with links followed where the drive can do that; some drives (memory drives, for example) cannot,
// and then the absolute name without "." and ".." is used. Never throws.
inline std::filesystem::path fullPathName(const std::filesystem::path& p) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path name = fs::absolute(p, ec);
    if (ec || name.empty()) name = p;
    const fs::path resolved = fs::weakly_canonical(name, ec);
    if (!ec && !resolved.empty()) name = resolved;
    return name.lexically_normal().make_preferred();
}

namespace detail {
// How the file system treats letter case at `path`, found by reading only: 1 Insensitive, 0 Exact, -1 no folder answered.
// The nearest existing folder answers for itself: one of its entries is looked up with the letters of its name in the
// other case (Windows keeps this rule per folder). A folder without a usable entry is looked up the same way in the
// folder above it, and so on. Never throws.
inline int caseAnswerAt(const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    // -1: this name tells nothing; 0: Exact; 1: Insensitive.
    const auto ask = [](const fs::path& existing) {
        fs::path::string_type other = existing.filename().native();
        bool letters = false;
        for (auto& c : other) {
            if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) continue;
            c = static_cast<fs::path::value_type>(c ^ ('a' - 'A'));
            letters = true;
        }
        if (!letters) return -1;
        std::error_code ec;
        const fs::path flipped = existing.parent_path() / fs::path(other);
        if (!fs::exists(flipped, ec)) return !ec && fs::exists(existing, ec) ? 0 : -1;
        const bool same = fs::equivalent(existing, flipped, ec);
        return ec ? -1 : same ? 1 : 0;
    };
    std::error_code ec;
    fs::path at = fullPathName(path);
    while (!at.empty() && !fs::is_directory(at, ec)) {
        const fs::path parent = at.parent_path();
        at = parent == at ? fs::path() : parent;
    }
    if (!at.empty()) {
        fs::directory_iterator entry(at, fs::directory_options::skip_permission_denied, ec);
        for (; !ec && entry != fs::directory_iterator(); entry.increment(ec))
            if (const int answer = ask(entry->path()); answer >= 0) return answer;
    }
    while (!at.empty()) {
        if (const int answer = ask(at); answer >= 0) return answer;
        const fs::path parent = at.parent_path();
        if (parent == at) break;
        at = parent;
    }
    return -1;
}
}  // namespace detail

// How the file system treats letter case at `path`, found by reading only (detail::caseAnswerAt); without any answer the
// platform's usual rule holds. Never throws.
inline CaseRule caseRuleAt(const std::filesystem::path& path) {
    const int answer = detail::caseAnswerAt(path);
    if (answer >= 0) return answer == 1 ? CaseRule::Insensitive : CaseRule::Exact;
    return platform::kCaseInsensitiveFileNames ? CaseRule::Insensitive : CaseRule::Exact;
}

// MG-4721: true when `a` is `b`, lies inside `b`, or holds `b` (b lies inside a): the two folders overlap, so replacing
// one can lose the other. Links are resolved as isInsideDir does. overlapCaseRule: letter case is ignored on Windows
// always, and elsewhere wherever the drive at either path ignores it or cannot tell (refuse more, never less). Never throws.
inline CaseRule overlapCaseRule(const std::filesystem::path& a, const std::filesystem::path& b) {
    if constexpr (platform::kCaseInsensitiveFileNames) {
        return CaseRule::Insensitive;
    } else {
        return detail::caseAnswerAt(a) == 0 && detail::caseAnswerAt(b) == 0 ? CaseRule::Exact : CaseRule::Insensitive;
    }
}

inline bool overlapsDir(const std::filesystem::path& a, const std::filesystem::path& b) {
    const CaseRule rule = overlapCaseRule(a, b);
    return isInsideDir(a, b, rule) || isInsideDir(b, a, rule);
}

// MG-4721 (FR-002, J4721b N1): folder identity as the file system reports it (fs::equivalent), so another path to the
// same folder (a UNC or admin-share path, a mapped or subst drive, a bind mount) counts as the same folder. A pair the
// file system gives no answer for is skipped (the path-part check of overlapsDir still applies). Never throws.
namespace detail {
inline bool sameFolderId(const std::filesystem::path& a, const std::filesystem::path& b) {
    std::error_code ec;
    const bool same = std::filesystem::equivalent(a, b, ec);
    return !ec && same;
}

inline std::filesystem::path absoluteNormal(const std::filesystem::path& p) {
    std::error_code ec;
    const std::filesystem::path abs = std::filesystem::absolute(p, ec);
    return ec ? std::filesystem::path{} : abs.lexically_normal();
}

// `t` exists and is `dir` or a folder above it.
inline bool identityHolds(const std::filesystem::path& t, const std::filesystem::path& dir) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path x = absoluteNormal(t);
    fs::path d = absoluteNormal(dir);
    if (x.empty() || d.empty() || !fs::exists(x, ec) || !fs::exists(d, ec)) return false;
    while (true) {
        if (sameFolderId(x, d)) return true;
        const fs::path up = d.parent_path();
        if (up.empty() || up == d) return false;
        d = up;
    }
}

// `t` (or, when it does not exist, its nearest existing folder) or a folder above it is `dir`: `t` lies inside `dir`.
inline bool identityInside(const std::filesystem::path& t, const std::filesystem::path& dir) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path x = absoluteNormal(t);
    const fs::path d = absoluteNormal(dir);
    if (x.empty() || d.empty() || !fs::exists(d, ec)) return false;
    while (true) {
        if (fs::exists(x, ec) && sameFolderId(x, d)) return true;
        const fs::path up = x.parent_path();
        if (up.empty() || up == x) return false;
        x = up;
    }
}
}  // namespace detail

// True when `t` and `dir` are one folder, `t` holds `dir`, or `t` lies inside `dir`, by folder identity: `t` (when it
// exists) is compared with `dir` and every folder above it, and `t` (or its nearest existing folder) and every folder
// above it with `dir`. A missing `t` beside `dir` holds nothing.
inline bool holdsByIdentity(const std::filesystem::path& t, const std::filesystem::path& dir) {
    return detail::identityHolds(t, dir) || detail::identityInside(t, dir);
}

// MG-1387, MG-4870: whether both names mean one file. Two existing files: the file system's identity decides (hard and
// symbolic links, network paths and short names are followed). Exactly one exists: only the same full name counts, because
// another spelling of it would exist too. Neither exists: the full names are compared by caseRuleAt (ASCII letters); names
// that differ are still one new file when the names below their nearest existing folders are equal and those folders are one
// (a network path). When a name cannot be examined or the identity is not known, an equal full name is Yes and any other one
// Unknown. Never throws.
inline SameFile compareFiles(const std::filesystem::path& x, const std::filesystem::path& y, FileIdentityQuestion ask = nullptr) {
    namespace fs = std::filesystem;
    std::error_code ex, ey, ec;
    const bool haveX = fs::exists(x, ex), haveY = fs::exists(y, ey);
    bool known = !ex && !ey;
    if (haveX && haveY) {
        const bool same = ask ? ask(x, y, ec) : fs::equivalent(x, y, ec);
        if (!ec) return same ? SameFile::Yes : SameFile::No;
        known = false;
    }
    fs::path fx = fullPathName(x), fy = fullPathName(y);
    const CaseRule rule = haveX != haveY ? CaseRule::Exact : caseRuleAt(fx);
    if (detail::samePathComponent(fx, fy, rule)) return SameFile::Yes;
    if (!known) return SameFile::Unknown;
    if (haveX || haveY) return SameFile::No;
    while (detail::samePathComponent(fx.filename(), fy.filename(), rule) && fx.has_relative_path() && fy.has_relative_path()) {
        fx = fx.parent_path();
        fy = fy.parent_path();
        const bool upX = fs::exists(fx, ex), upY = fs::exists(fy, ey);
        if (ex || ey) return SameFile::Unknown;
        if (upX != upY) return SameFile::No;
        if (!upX) continue;
        const bool same = ask ? ask(fx, fy, ec) : fs::equivalent(fx, fy, ec);
        return ec ? SameFile::Unknown : same ? SameFile::Yes : SameFile::No;
    }
    return SameFile::No;
}

// Known to be one file.
inline bool isSameFile(const std::filesystem::path& x, const std::filesystem::path& y) { return compareFiles(x, y) == SameFile::Yes; }

// One file, or not known: every check that keeps an output from replacing a file that is read uses this (MG-4870).
inline bool mayBeSameFile(const std::filesystem::path& x, const std::filesystem::path& y) { return compareFiles(x, y) != SameFile::No; }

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
