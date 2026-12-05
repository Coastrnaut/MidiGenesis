#pragma once
// Shared support of the governance core batch R6-272 (MG-848): Python-compatible file listing order, the C++ comment
// and string strippers of the ported scripts, and planted-case support (`--plant DIR` and `--self-test` run the same
// plants). Header-only, so the batch adds no entry to a shared source list. Portable standard C++20; no process
// start, no network. No subcommand is registered here.
#include <algorithm>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check::gov {

namespace fs = std::filesystem;

// ---------------------------------------------------------------------------------------------- paths and listing

inline std::string lowerAscii(std::string_view s) {
    std::string out(s);
    for (auto& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

// Python PurePath.suffix of the last component (".txt" for "a.h.txt", "" for ".gitignore").
inline std::string suffix(const fs::path& p) { return pySuffix(utf8(p.filename())); }

// Python sorted() of Paths on Windows: case-folded path parts compared as lists.
inline bool pyPathLess(const std::string& a, const std::string& b) {
    std::size_t i = 0, j = 0;
    while (true) {
        const std::size_t ea = a.find('/', i), eb = b.find('/', j);
        const std::string pa = lowerAscii(std::string_view(a).substr(i, ea == std::string::npos ? std::string::npos : ea - i));
        const std::string pb = lowerAscii(std::string_view(b).substr(j, eb == std::string::npos ? std::string::npos : eb - j));
        if (pa != pb) return pa < pb;
        if (ea == std::string::npos || eb == std::string::npos) return ea == std::string::npos && eb != std::string::npos;
        i = ea + 1;
        j = eb + 1;
    }
}

// sorted(d.rglob("*")) restricted to regular files: absolute paths in Python's Windows order.
inline std::vector<fs::path> rglobFiles(const fs::path& d) {
    std::vector<std::pair<std::string, fs::path>> found;
    std::error_code ec;
    if (!fs::is_directory(d, ec)) return {};
    for (fs::recursive_directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        if (it->is_regular_file(e2)) found.emplace_back(relPosix(d, it->path()), it->path());
    }
    std::sort(found.begin(), found.end(), [](const auto& x, const auto& y) { return pyPathLess(x.first, y.first); });
    std::vector<fs::path> out;
    out.reserve(found.size());
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}

// sorted(d.glob(pattern)) for "*<ext>" patterns (not recursive); Windows globbing ignores case.
inline std::vector<fs::path> globExt(const fs::path& d, std::string_view ext) {
    std::vector<std::pair<std::string, fs::path>> found;
    std::error_code ec;
    if (!fs::is_directory(d, ec)) return {};
    const std::string lext = lowerAscii(ext);
    for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = utf8(it->path().filename());
        if (name.size() >= lext.size() && lowerAscii(name.substr(name.size() - lext.size())) == lext)
            found.emplace_back(name, it->path());
    }
    std::sort(found.begin(), found.end(), [](const auto& x, const auto& y) { return pyPathLess(x.first, y.first); });
    std::vector<fs::path> out;
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}

inline std::string rel(const fs::path& root, const fs::path& p) { return relPosix(root, p); }

// Path.read_text (universal newlines); empty string when unreadable (callers that must fail check existence first).
inline std::string readUniversal(const fs::path& p) { return py::readText(p).value_or(std::string()); }

inline std::string joinLines(const std::vector<std::string>& lines) {
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) out += '\n';
        out += lines[i];
    }
    return out;
}

inline bool isIdent(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
           static_cast<unsigned char>(c) >= 0x80;
}

// ---------------------------------------------------------------------------------------------- planted cases

struct Plant {
    std::string name;
    // Writes the planted tree under dst; repo is the real repository (source of copied inputs).
    std::function<void(const fs::path& dst, const fs::path& repo)> make;
    int wantExit = 1;
    std::vector<std::string> needles;  // each must occur in the output (case-insensitive when ci)
    std::vector<std::string> args;     // extra subcommand arguments
    bool ci = false;
};

inline bool writeFile(const fs::path& root, std::string_view relPath, std::string_view text) {
    return py::writeText(root / pathFromUtf8(relPath), text);
}

inline bool copyFile(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    return fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
}

// `--plant DIR`: every plant written to DIR/<name>/ (args, when any, one per line in DIR/<name>.args).
inline int writePlants(const std::vector<Plant>& plants, const fs::path& dir, const fs::path& repo, std::string_view label) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    for (const auto& p : plants) {
        const fs::path dest = dir / p.name;
        fs::remove_all(dest, ec);
        fs::create_directories(dest, ec);
        p.make(dest, repo);
        if (!p.args.empty()) {
            std::string a;
            for (const auto& x : p.args) a += x + "\n";
            py::writeText(dir / (p.name + ".args"), a);
        }
    }
    std::cout << label << ": " << plants.size() << " planted cases written\n";
    return kExitOk;
}

// `--self-test`: every plant in a temporary folder, judged by its expected exit code and needles.
inline int runPlants(Cases& cases, const std::vector<Plant>& plants, const fs::path& repo, RunFn run) {
    int detected = 0;
    for (const auto& p : plants) {
        TempTree t(p.name);
        p.make(t.root(), repo);
        Context planted;
        planted.root = t.root();
        planted.args = p.args;
        const auto o = runCaptured(run, planted);
        std::string all = joinLines(o.lines);
        if (p.ci) all = lowerAscii(all);
        bool ok = o.exit == p.wantExit;
        std::string missing;
        for (const auto& n : p.needles) {
            const std::string needle = p.ci ? lowerAscii(n) : n;
            if (all.find(needle) == std::string::npos) {
                ok = false;
                missing = n;
            }
        }
        if (ok && p.wantExit != 0) ++detected;
        cases.expect(p.name, ok,
                     "exit " + std::to_string(o.exit) + " (want " + std::to_string(p.wantExit) + ")" +
                         (missing.empty() ? std::string() : ", missing '" + missing + "'") + "\n" + all);
    }
    return detected;
}

// Finds `--plant DIR` in the subcommand arguments.
inline std::optional<fs::path> plantDir(const Context& ctx) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == "--plant") return pathFromUtf8(ctx.args[i + 1]);
    return std::nullopt;
}

inline bool hasArg(const Context& ctx, std::string_view a) {
    return std::find(ctx.args.begin(), ctx.args.end(), a) != ctx.args.end();
}

}  // namespace mg::repo_check::gov
