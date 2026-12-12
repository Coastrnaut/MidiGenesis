// lab-bin (CTest governance.lab_bin_drop; build proposal B5, ported from scripts/lab_bin_drop.py by MG-859, R6-284):
// the research binary drop. After each merge to main the lead publishes the research-facing executables from the
// Release build tree to out/lab-bin/<short-sha>/ (out/ is gitignored):
//   cmake -P cmake/lab_bin_drop.cmake [-DDRY_RUN=ON] [-DALLOW_STALE=ON] [-DKEEP=10] [-DNO_WINDEPLOYQT=ON] ...
// The front end runs git, windeployqt and the captured commands (CMake execute_process with TIMEOUT); this subcommand
// does the rest:
//   lab-bin prepare --build-dir D --out O --sha S --short H --commit-time T --status F --plan P [--qt-bin Q]
//                   [--keep N] [--allow-stale] [--dry-run] [--preset NAME] [--no-windeployqt] [--timeout SEC]
//       missing or stale executables are refused (exit 2, "lab_bin_drop: REFUSED ..." on stderr); --dry-run prints the
//       plan and writes nothing; otherwise the executables and the non-Qt build DLLs they import are copied (never
//       moved, timestamps kept) into a stage folder and the plan file is written for the front end.
//   lab-bin finish --plan P --captures DIR [--tool-rc RC --tool-out F]
//       records the Qt deploy (windeployqt or the announced env.cmd/env.ps1 fallback), the captured outputs and the
//       sha256 of every exe and DLL in manifest.json (schema mg-lab-bin-drop/1), renames the stage into place, writes
//       LATEST.txt, prunes old drops and prints "lab_bin_drop: OK ...".
//   lab-bin imports FILE      prints the DLL names a PE image imports (normal and delay-load) or "not a PE image".
// Standard C++20 only: no process is started here and no platform API is used.
#include <chrono>
#include <cstdint>
#include <fstream>
#include <map>
#include <set>
#include <iomanip>
#include <iostream>
#include <regex>
#include <sstream>
#include <thread>

#include "checks/golden_util.h"

namespace mg::repo_check {
namespace {

using goldenutil::join;
using goldenutil::nativePath;
using goldenutil::opt;
using goldenutil::flag;

const std::vector<std::string> kExes = {"midigenesis", "midigenesis_ws", "midigenesis_mcp", "mg_qt_tests", "mg_real_run"};  // MG-1081: the paid-run client
struct Capture {
    std::string exe;
    std::vector<std::string> args;
};
const std::vector<Capture> kCaptures = {
    {"midigenesis", {"catalog"}}, {"midigenesis", {"strategies"}}, {"midigenesis_mcp", {"--print-catalog"}}};
const std::string kDirtyExclude = "docs/lab/";
const std::regex kDropName("^[0-9a-f]{7,40}$");
constexpr int kRefused = 2;

struct Refused {
    std::string text;
};
struct Error {
    std::string text;
};

std::string lower(std::string s) {
    for (auto& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

std::string captureKey(const Capture& c) { return c.exe + " " + join(c.args, " "); }

// ------------------------------------------------------------------------------------------------- git status
// Paths named by `git status --porcelain=v1` lines (both sides of a rename).
std::vector<std::string> porcelainPaths(const std::string& text) {
    std::vector<std::string> paths;
    for (const auto& line : splitLines(text)) {
        if (line.size() < 4) continue;
        std::string rest = line.substr(3);
        std::size_t start = 0;
        while (true) {
            const auto arrow = rest.find(" -> ", start);
            std::string part = py::strip(rest.substr(start, arrow == std::string::npos ? std::string::npos : arrow - start));
            if (part.size() >= 2 && part.front() == '"' && part.back() == '"') part = part.substr(1, part.size() - 2);
            paths.push_back(part);
            if (arrow == std::string::npos) break;
            start = arrow + 4;
        }
    }
    return paths;
}

std::vector<std::string> dirtyPaths(const std::string& status) {
    std::vector<std::string> out;
    for (const auto& p : porcelainPaths(status)) {
        std::string q = p;
        for (auto& c : q)
            if (c == '\\') c = '/';
        if (!goldenutil::startsWith(q, kDirtyExclude)) out.push_back(p);
    }
    return out;
}

// ------------------------------------------------------------------------------------------------- PE imports
std::uint32_t u32(const std::string& d, std::size_t o) {
    if (o + 4 > d.size()) throw std::out_of_range("pe");
    return static_cast<std::uint32_t>(static_cast<unsigned char>(d[o])) |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d[o + 1])) << 8 |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d[o + 2])) << 16 |
           static_cast<std::uint32_t>(static_cast<unsigned char>(d[o + 3])) << 24;
}
std::uint16_t u16(const std::string& d, std::size_t o) {
    if (o + 2 > d.size()) throw std::out_of_range("pe");
    return static_cast<std::uint16_t>(static_cast<unsigned char>(d[o]) | static_cast<unsigned char>(d[o + 1]) << 8);
}

// DLL names a PE file imports (normal and delay-load), or nullopt when the file is not a readable PE image.
std::optional<std::vector<std::string>> peImports(const fs::path& path) {
    const auto data = readText(path);
    if (!data) return std::nullopt;
    const std::string& d = *data;
    try {
        if (d.size() < 2 || d.compare(0, 2, "MZ") != 0) return std::nullopt;
        const std::size_t pe = u32(d, 0x3C);
        if (pe + 4 > d.size() || d.compare(pe, 4, std::string("PE\0\0", 4)) != 0) return std::nullopt;
        const std::size_t coff = pe + 4;
        const std::size_t nsec = u16(d, coff + 2), optSize = u16(d, coff + 16), opt = coff + 20;
        const std::size_t dd = opt + (u16(d, opt) == 0x20B ? 112 : 96);
        struct Section {
            std::uint64_t va, size, raw;
        };
        std::vector<Section> sections;
        for (std::size_t i = 0; i < nsec; ++i) {
            const std::size_t s = opt + optSize + 40 * i;
            const std::uint32_t vsize = u32(d, s + 8), va = u32(d, s + 12), rawsize = u32(d, s + 16), rawptr = u32(d, s + 20);
            sections.push_back({va, std::max(vsize, rawsize), rawptr});
        }
        const auto off = [&](std::uint64_t rva) -> std::optional<std::size_t> {
            for (const auto& s : sections)
                if (s.va <= rva && rva < s.va + s.size) return static_cast<std::size_t>(rva - s.va + s.raw);
            return std::nullopt;
        };
        const auto cstr = [&](std::uint64_t rva) -> std::optional<std::string> {
            const auto o = off(rva);
            if (!o) return std::nullopt;
            const auto end = d.find('\0', *o);
            if (end == std::string::npos) throw std::out_of_range("pe");
            std::string s = d.substr(*o, end - *o);
            for (auto& c : s)
                if (static_cast<unsigned char>(c) > 0x7F) c = '?';
            return s;
        };
        std::vector<std::string> names;
        const std::uint32_t impRva = u32(d, dd + 8 * 1);
        auto o = impRva ? off(impRva) : std::nullopt;
        while (o && *o + 20 <= d.size()) {
            if (d.compare(*o, 20, std::string(20, '\0')) == 0) break;
            if (auto n = cstr(u32(d, *o + 12)); n && !n->empty()) names.push_back(*n);
            *o += 20;
        }
        const std::uint32_t dlRva = u32(d, dd + 8 * 13);
        o = dlRva ? off(dlRva) : std::nullopt;
        while (o && *o + 32 <= d.size()) {
            const std::uint32_t attrs = u32(d, *o), nameRva = u32(d, *o + 4);
            if (d.compare(*o, 32, std::string(32, '\0')) == 0) break;
            if (attrs & 1)  // RVA-based descriptor (all modern linkers)
                if (auto n = cstr(nameRva); n && !n->empty()) names.push_back(*n);
            *o += 32;
        }
        return names;
    } catch (const std::out_of_range&) {
        return std::nullopt;
    }
}

bool isQtDll(const std::string& name) { return goldenutil::startsWith(lower(name), "qt6"); }

// Non-Qt DLLs from the build directory the executables import (transitively); every non-Qt DLL when an executable
// cannot be parsed (conservative). Second: whether Qt is needed.
std::pair<std::vector<fs::path>, bool> buildDllsNeeded(const fs::path& buildDir, const std::vector<fs::path>& exes) {
    std::map<std::string, fs::path> local, chosen;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(buildDir, ec)) {
        const std::string name = utf8(e.path().filename());
        if (e.is_regular_file(ec) && lower(utf8(e.path().extension())) == ".dll" && !isQtDll(name)) local[lower(name)] = e.path();
    }
    bool qtNeeded = false;
    std::vector<fs::path> todo = exes;
    std::set<std::string> seen;
    while (!todo.empty()) {
        const fs::path f = todo.back();
        todo.pop_back();
        const std::string key = lower(utf8(f.filename()));
        if (!seen.insert(key).second) continue;
        const auto imports = peImports(f);
        if (!imports) {
            chosen.insert(local.begin(), local.end());
            qtNeeded = true;
            continue;
        }
        for (const auto& n : *imports) {
            if (isQtDll(n)) {
                qtNeeded = true;
            } else if (local.count(lower(n)) && !chosen.count(lower(n))) {
                chosen[lower(n)] = local[lower(n)];
                todo.push_back(local[lower(n)]);
            }
        }
    }
    std::vector<fs::path> out;
    for (const auto& [k, p] : chosen) out.push_back(p);
    return {out, qtNeeded};
}

std::vector<fs::path> qtImporters(const std::vector<fs::path>& exes) {
    std::vector<fs::path> out;
    for (const auto& e : exes) {
        const auto imp = peImports(e);
        if (!imp || std::any_of(imp->begin(), imp->end(), isQtDll)) out.push_back(e);
    }
    return out;
}

std::optional<fs::path> findQtBin(const fs::path& buildDir, const std::optional<std::string>& explicitDir) {
    std::error_code ec;
    if (explicitDir) {
        const fs::path p = fs::absolute(pathFromUtf8(*explicitDir), ec);
        return fs::is_directory(p, ec) ? std::optional<fs::path>(p) : std::nullopt;
    }
    for (const auto& cache : {buildDir.parent_path() / "CMakeCache.txt", buildDir / "CMakeCache.txt"}) {
        const auto text = goldenutil::readBytes(cache);
        if (!text) continue;
        for (const auto& line : splitLines(*text)) {
            if (!goldenutil::startsWith(line, "Qt6_DIR:")) continue;
            const auto eq = line.find('=');
            const fs::path qt6 = pathFromUtf8(py::strip(eq == std::string::npos ? "" : line.substr(eq + 1)));
            const fs::path cand = fs::weakly_canonical(qt6 / ".." / ".." / ".." / "bin", ec);
            if (!ec && fs::is_directory(cand, ec)) return cand;
        }
    }
    return std::nullopt;
}

// ------------------------------------------------------------------------------------------------------ helpers
// file_clock -> system_clock. libc++ has no std::chrono::clock_cast; it offers file_clock::to_sys instead.
std::chrono::system_clock::time_point toSystemClock(const fs::file_time_type& t) {
#if defined(_LIBCPP_VERSION)
    return std::chrono::time_point_cast<std::chrono::system_clock::duration>(std::chrono::file_clock::to_sys(t));
#else
    return std::chrono::clock_cast<std::chrono::system_clock>(t);
#endif
}
[[maybe_unused]] std::int64_t unixTime(const fs::file_time_type& t) {
    const auto sys = toSystemClock(t);
    return std::chrono::duration_cast<std::chrono::seconds>(sys.time_since_epoch()).count();
}
double unixTimeExact(const fs::file_time_type& t) {
    const auto sys = toSystemClock(t);
    return std::chrono::duration<double>(sys.time_since_epoch()).count();
}

// UTC "YYYY-MM-DDTHH:MM:SS" (+ ".ffffff" when micro) from a system-clock time.
std::string utcText(std::chrono::system_clock::time_point tp, bool micro) {
    using namespace std::chrono;
    const auto us = duration_cast<microseconds>(tp.time_since_epoch()).count();
    auto secs = us / 1000000;
    auto frac = us % 1000000;
    if (frac < 0) {
        frac += 1000000;
        secs -= 1;
    }
    const sys_days day{days{secs >= 0 ? secs / 86400 : (secs - 86399) / 86400}};
    const year_month_day ymd{day};
    const long long sod = secs - static_cast<long long>(day.time_since_epoch().count()) * 86400;
    std::ostringstream o;
    o << std::setfill('0') << std::setw(4) << static_cast<int>(ymd.year()) << "-" << std::setw(2)
      << static_cast<unsigned>(ymd.month()) << "-" << std::setw(2) << static_cast<unsigned>(ymd.day()) << "T"
      << std::setw(2) << sod / 3600 << ":" << std::setw(2) << sod / 60 % 60 << ":" << std::setw(2) << sod % 60;
    if (micro) o << "." << std::setw(6) << frac;
    o << "Z";
    return o.str();
}

std::string gText(double v) {  // Python f"{v:g}"
    std::ostringstream o;
    o << v;
    return o.str();
}

// The last n code points of UTF-8 text (Python str[-n:]).
std::string tailChars(const std::string& s, std::size_t n) {
    std::size_t count = 0, i = s.size();
    while (i > 0 && count < n) {
        --i;
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) ++count;
    }
    return s.substr(i);
}

std::string randomTag() {
    static std::uint64_t seed =
        static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()) ^ 0x9E3779B97F4A7C15ull;
    seed ^= seed << 13;
    seed ^= seed >> 7;
    seed ^= seed << 17;
    std::ostringstream o;
    o << std::hex << (seed & 0xFFFFFFull);
    return o.str();
}

fs::path exePath(const fs::path& buildDir, const std::string& name) {
    std::error_code ec;
    const fs::path win = buildDir / pathFromUtf8(name + ".exe");
    if (fs::exists(win, ec)) return win;
    const fs::path plain = buildDir / pathFromUtf8(name);
    return fs::exists(plain, ec) ? plain : win;
}

std::vector<std::pair<std::string, fs::path>> existingDrops(const fs::path& out) {
    std::vector<std::pair<std::string, fs::path>> drops;
    std::error_code ec;
    if (!fs::is_directory(out, ec)) return drops;
    for (const auto& e : fs::directory_iterator(out, ec)) {
        const std::string name = utf8(e.path().filename());
        if (!e.is_directory(ec) || !std::regex_match(name, kDropName) || !fs::is_regular_file(e.path() / "manifest.json", ec))
            continue;
        std::string created;
        if (const auto text = goldenutil::readBytes(e.path() / "manifest.json"))
            if (const auto v = py::loads(*text); v && v->isObj())
                if (const auto c = v->get("created_utc"); c.isStr()) created = c.str();
        drops.emplace_back(created, e.path());
    }
    std::sort(drops.begin(), drops.end(), [](const auto& a, const auto& b) {
        return a.first != b.first ? a.first < b.first : utf8(a.second.filename()) < utf8(b.second.filename());
    });
    return drops;
}

std::vector<fs::path> prunePlan(const fs::path& out, const std::string& current, long long keep) {
    std::vector<fs::path> others;
    for (const auto& [c, d] : existingDrops(out))
        if (utf8(d.filename()) != current) others.push_back(d);
    const long long budget = std::max(keep - 1, 0LL);  // the current drop always counts as one kept drop
    if (static_cast<long long>(others.size()) <= budget) return {};
    others.resize(others.size() - static_cast<std::size_t>(budget));
    return others;
}

void copyKeepTime(const fs::path& src, const fs::path& dst) {
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
    fs::last_write_time(dst, fs::last_write_time(src));
}

void replaceDir(const fs::path& src, const fs::path& dst) {
    std::error_code ec;
    std::optional<fs::path> old;
    if (fs::exists(dst, ec)) {
        old = dst.parent_path() / pathFromUtf8(".old-" + utf8(dst.filename()) + "-" + randomTag());
        fs::rename(dst, *old);
    }
    for (int attempt = 0; attempt < 10; ++attempt) {  // antivirus may hold a just-run executable briefly
        fs::rename(src, dst, ec);
        if (!ec) break;
        if (attempt == 9) {
            if (old) fs::rename(*old, dst);
            throw fs::filesystem_error("cannot rename the stage into place", src, dst, ec);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    if (old) fs::remove_all(*old, ec);
}

void writeAtomic(const fs::path& path, const std::string& text) {
    const fs::path tmp = path.parent_path() / pathFromUtf8("." + utf8(path.filename()) + "." + randomTag() + ".tmp");
    if (!writeText(tmp, text)) throw Error{"cannot write " + nativePath(tmp)};
    fs::rename(tmp, path);
}

bool isPe(const fs::path& f, std::string& err) {
    std::ifstream in(f, std::ios::binary);
    if (!in) {
        err = "cannot open " + nativePath(f);
        return false;
    }
    char b[2] = {0, 0};
    in.read(b, 2);
    if (in.gcount() == 2 && b[0] == 'M' && b[1] == 'Z') return true;
    err = "not a Windows executable (no MZ header); not started";
    return false;
}

long long toInt(const std::string& s, long long def) {
    try {
        std::size_t used = 0;
        const long long v = std::stoll(s, &used);
        return used == s.size() ? v : def;
    } catch (...) {
        return def;
    }
}

std::vector<std::string> names(const std::vector<fs::path>& ps) {
    std::vector<std::string> out;
    for (const auto& p : ps) out.push_back(utf8(p.filename()));
    return out;
}

// --------------------------------------------------------------------------------------------------- prepare
int prepare(const Context& ctx) {
    const auto& a = ctx.args;
    for (const char* need : {"--build-dir", "--out", "--sha", "--short", "--commit-time", "--status"})
        if (!opt(a, need)) throw Error{std::string("lab-bin prepare: ") + need + " is required"};
    std::error_code ec;
    const fs::path buildDir = fs::absolute(pathFromUtf8(*opt(a, "--build-dir")), ec);
    const fs::path out = fs::absolute(pathFromUtf8(*opt(a, "--out")), ec);
    const std::string sha = *opt(a, "--sha"), shortSha = *opt(a, "--short");
    const long long commitTime = toInt(*opt(a, "--commit-time"), 0);
    const auto dirty = dirtyPaths(goldenutil::readBytes(pathFromUtf8(*opt(a, "--status"))).value_or(""));
    const std::string preset = opt(a, "--preset").value_or("windows-msvc-release");
    const long long keep = toInt(opt(a, "--keep").value_or("10"), 10);
    const bool dryRun = flag(a, "--dry-run"), allowStale = flag(a, "--allow-stale"), noDeploy = flag(a, "--no-windeployqt");

    std::vector<fs::path> exes;
    std::vector<std::string> missing, stale;
    for (const auto& n : kExes) exes.push_back(exePath(buildDir, n));
    for (const auto& p : exes)
        if (!fs::is_regular_file(p, ec)) missing.push_back(utf8(p.filename()));
    if (!missing.empty()) throw Refused{"missing executables in " + nativePath(buildDir) + ": " + join(missing, ", ")};
    for (const auto& p : exes)
        if (unixTimeExact(fs::last_write_time(p)) < static_cast<double>(commitTime)) stale.push_back(utf8(p.filename()));
    if (!stale.empty() && !allowStale)
        throw Refused{"stale executables (older than HEAD " + shortSha + " commit time): " + join(stale, ", ") +
                      "; rebuild Release or pass --allow-stale"};
    const auto [dlls, qtNeeded] = buildDllsNeeded(buildDir, exes);
    const auto qtBin = findQtBin(buildDir, opt(a, "--qt-bin"));
    const fs::path target = out / pathFromUtf8(shortSha);
    const auto prune = prunePlan(out, shortSha, keep);
    std::vector<std::string> pruneNames = names(prune);

    if (dryRun) {
        std::cout << "lab_bin_drop: dry run (nothing written)\n";
        std::cout << "commit " << sha << " short " << shortSha << " dirty=" << (dirty.empty() ? "false" : "true") << " ("
                  << dirty.size() << " paths outside docs/lab/)\n";
        std::cout << "build dir " << nativePath(buildDir) << " preset " << preset << "\n";
        for (const auto& p : exes) {
            const auto t = toSystemClock(fs::last_write_time(p));
            const std::string n = utf8(p.filename());
            std::cout << "  exe " << n << " " << fs::file_size(p) << " bytes mtime " << utcText(t, false)
                      << (std::find(stale.begin(), stale.end(), n) != stale.end() ? " STALE" : "") << "\n";
        }
        for (const auto& p : dlls) std::cout << "  dll " << utf8(p.filename()) << " " << fs::file_size(p) << " bytes\n";
        const bool tool = qtBin && fs::is_regular_file(*qtBin / "windeployqt.exe", ec);
        const std::string method = !qtNeeded ? "not-needed" : (tool && !noDeploy) ? "windeployqt" : qtBin ? "env-script" : "none";
        std::cout << "qt bin " << (qtBin ? nativePath(*qtBin) : "None") << " deploy " << method << "\n";
        std::cout << "target " << nativePath(target) << (fs::exists(target, ec) ? " (replaces existing)" : "") << "\n";
        std::vector<std::string> keys;
        for (const auto& c : kCaptures) keys.push_back(captureKey(c));
        std::cout << "captures: " << join(keys, ", ") << "\n";
        std::cout << "LATEST.txt -> " << shortSha << "\n";
        std::cout << "prune " << prune.size() << ": " << (pruneNames.empty() ? "-" : join(pruneNames, ", ")) << "\n";
        return kExitOk;
    }
    const auto planPath = opt(a, "--plan");
    if (!planPath) throw Error{"lab-bin prepare: --plan is required unless --dry-run"};

    fs::create_directories(out);
    const fs::path stage = out / pathFromUtf8(".tmp-" + shortSha + "-" + randomTag());
    fs::remove_all(stage, ec);
    fs::create_directory(stage);
    std::vector<fs::path> staged;
    for (const auto& p : exes) {
        copyKeepTime(p, stage / p.filename());
        staged.push_back(stage / p.filename());
    }
    for (const auto& p : dlls) copyKeepTime(p, stage / p.filename());
    const auto targets = qtImporters(staged);
    // Qt deploy decision: the front end runs windeployqt only when run_tool=1.
    std::string runTool = "0", deployNote;
    const fs::path tool = qtBin ? *qtBin / "windeployqt.exe" : fs::path();
    if (!targets.empty()) {
        if (!noDeploy && qtBin && fs::is_regular_file(tool, ec)) runTool = "1";
        else if (!noDeploy) deployNote = std::string("windeployqt.exe not found") + (qtBin ? "" : " (Qt bin directory unknown)");
        else deployNote = "disabled (--no-windeployqt)";
    }
    std::vector<std::string> targetPaths;
    for (const auto& t : targets) targetPaths.push_back(nativePath(t));
    std::vector<std::pair<std::string, std::string>> plan = {
        {"stage", nativePath(stage)},
        {"target", nativePath(target)},
        {"out", nativePath(out)},
        {"sha", sha},
        {"short", shortSha},
        {"status", *opt(a, "--status")},
        {"preset", preset},
        {"stale", join(stale, "|")},
        {"executables", join(names(staged), "|")},
        {"build_dlls", join(names(dlls), "|")},
        {"qt_bin", qtBin ? nativePath(*qtBin) : ""},
        {"qt_plugins", qtBin ? nativePath(qtBin->parent_path() / "plugins") : ""},
        {"targets", join(names(targets), "|")},
        {"target_paths", join(targetPaths, "|")},
        {"run_tool", runTool},
        {"tool", runTool == "1" ? nativePath(tool) : ""},
        {"deploy_note", deployNote},
        {"timeout", opt(a, "--timeout").value_or("60")},
        {"prune", join([&] {
             std::vector<std::string> v;
             for (const auto& p : prune) v.push_back(nativePath(p));
             return v;
         }(), "|")},
        {"captures", std::to_string(kCaptures.size())},
    };
    for (std::size_t i = 0; i < kCaptures.size(); ++i) {
        const auto& c = kCaptures[i];
        fs::path f = stage / pathFromUtf8(c.exe + ".exe");
        if (!fs::is_regular_file(f, ec)) f = stage / pathFromUtf8(c.exe);
        std::string err;
        const bool pe = isPe(f, err);
        const std::string n = std::to_string(i);
        plan.emplace_back("capture" + n + "_key", captureKey(c));
        plan.emplace_back("capture" + n + "_exe", nativePath(f));
        plan.emplace_back("capture" + n + "_args", join(c.args, "|"));
        plan.emplace_back("capture" + n + "_run", pe ? "1" : "0");
        plan.emplace_back("capture" + n + "_note", err);
    }
    if (!goldenutil::writePlan(pathFromUtf8(*planPath), plan)) throw Error{"cannot write the plan " + *planPath};
    std::cout << "lab_bin_drop: staged " << nativePath(stage) << "\n";
    return kExitOk;
}

// ---------------------------------------------------------------------------------------------------- finish
std::vector<std::string> bars(const std::string& s) { return s.empty() ? std::vector<std::string>{} : goldenutil::splitOn(s, '|'); }

// One captured command's record from the front end's files <i>.rc (exit code or CMake's result text), <i>.out, <i>.err.
py::Value captureRecord(const goldenutil::Plan& plan, const fs::path& dir, std::size_t i, const std::string& timeout) {
    const std::string n = std::to_string(i);
    py::Value rec = py::Value::object();
    const auto get = [&](const std::string& k) {
        const auto it = plan.find("capture" + n + "_" + k);
        return it == plan.end() ? std::string() : it->second;
    };
    if (get("run") != "1") {
        rec.set("status", py::Value::string("unavailable"));
        rec.set("error", py::Value::string(get("note")));
        return rec;
    }
    const std::string rcText = py::strip(goldenutil::readBytes(dir / (n + ".rc")).value_or("missing result"));
    const std::string out = goldenutil::readBytes(dir / (n + ".out")).value_or("");
    const std::string err = goldenutil::readBytes(dir / (n + ".err")).value_or("");
    const long long rc = toInt(rcText, -9999);
    if (rc == 0 && rcText == "0") {
        rec.set("status", py::Value::string("ok"));
        rec.set("stdout", py::Value::string(out));
    } else if (rcText.find("timeout") != std::string::npos) {
        rec.set("status", py::Value::string("unavailable"));
        rec.set("error", py::Value::string("timeout after " + gText(std::stod(timeout.empty() ? "60" : timeout)) + " s"));
    } else if (rc != -9999 || rcText == "-9999") {
        rec.set("status", py::Value::string("unavailable"));
        rec.set("error", py::Value::string("exit " + rcText + ": " + tailChars(py::strip(err.empty() ? out : err), 2000)));
    } else {  // the program could not be started: CMake's result text
        rec.set("status", py::Value::string("unavailable"));
        rec.set("error", py::Value::string(rcText));
    }
    return rec;
}

void writeEnvScripts(const fs::path& stage, const std::string& qtBin, const std::string& plugins, std::vector<std::string>& written) {
    if (qtBin.empty()) return;
    writeText(stage / "env.cmd", "@rem Puts the Qt runtime on PATH for this lab-bin drop (windeployqt was not used).\r\n"
                                 "@set \"PATH=%~dp0;" + qtBin + ";%PATH%\"\r\n@set \"QT_PLUGIN_PATH=" + plugins + "\"\r\n");
    writeText(stage / "env.ps1", "# Puts the Qt runtime on PATH for this lab-bin drop (windeployqt was not used). Dot-source it.\n"
                                 "$env:PATH = \"$PSScriptRoot;" + qtBin + ";$env:PATH\"\n$env:QT_PLUGIN_PATH = \"" + plugins + "\"\n");
    written = {"env.cmd", "env.ps1"};
}

int finish(const Context& ctx) {
    const auto planPath = opt(ctx.args, "--plan");
    if (!planPath) throw Error{"lab-bin finish: --plan is required"};
    const auto planOpt = goldenutil::readPlan(pathFromUtf8(*planPath));
    if (!planOpt) throw Error{"cannot read the plan " + *planPath};
    const auto& plan = *planOpt;
    const auto P = [&](const std::string& k) {
        const auto it = plan.find(k);
        return it == plan.end() ? std::string() : it->second;
    };
    const fs::path stage = pathFromUtf8(P("stage")), target = pathFromUtf8(P("target")), out = pathFromUtf8(P("out"));
    const fs::path capDir = pathFromUtf8(opt(ctx.args, "--captures").value_or(P("stage")));
    std::error_code ec;
    try {
        // Qt deploy record
        py::Value deploy = py::Value::object();
        const auto targets = bars(P("targets"));
        if (targets.empty()) {
            deploy.set("method", py::Value::string("not-needed"));
        } else {
            deploy.set("qt_bin", P("qt_bin").empty() ? py::Value::null() : py::Value::string(P("qt_bin")));
            deploy.set("targets", goldenutil::strList(targets));
            bool done = false;
            if (P("run_tool") == "1") {
                const std::string rcText = py::strip(opt(ctx.args, "--tool-rc").value_or("not run"));
                const std::string toolOut = opt(ctx.args, "--tool-out") ? goldenutil::readBytes(pathFromUtf8(*opt(ctx.args, "--tool-out"))).value_or("") : "";
                if (rcText == "0") {
                    deploy.set("method", py::Value::string("windeployqt"));
                    done = true;
                } else if (rcText.find("timeout") != std::string::npos) {
                    deploy.set("windeployqt_error", py::Value::string("windeployqt timed out after " +
                                                                      gText(std::max(std::stod(P("timeout").empty() ? "60" : P("timeout")), 300.0)) + " seconds"));
                } else if (toInt(rcText, -9999) != -9999) {
                    deploy.set("windeployqt_error", py::Value::string("exit " + rcText + ": " + tailChars(py::strip(toolOut), 2000)));
                } else {
                    deploy.set("windeployqt_error", py::Value::string(rcText));
                }
            } else {
                deploy.set("windeployqt_error", py::Value::string(P("deploy_note")));
            }
            if (!done) {
                std::vector<std::string> written;
                writeEnvScripts(stage, P("qt_bin"), P("qt_plugins"), written);
                deploy.set("env_scripts", goldenutil::strList(written));
                deploy.set("method", py::Value::string(written.empty() ? "none" : "env-script"));
            }
        }
        // captures
        py::Value captures = py::Value::object();
        const auto nCap = static_cast<std::size_t>(toInt(P("captures"), 0));
        int ok = 0;
        for (std::size_t i = 0; i < nCap; ++i) {
            const auto rec = captureRecord(plan, capDir, i, P("timeout"));
            if (rec.get("status").str() == "ok") ++ok;
            captures.set(P("capture" + std::to_string(i) + "_key"), rec);
        }
        // hashes of every exe and DLL in the stage
        py::Value hashes = py::Value::object();
        std::size_t files = 0;
        for (const auto& e : fs::recursive_directory_iterator(stage)) {
            if (!e.is_regular_file()) continue;
            const std::string ext = lower(utf8(e.path().extension()));
            if (ext != ".exe" && ext != ".dll") continue;
            const auto data = readText(e.path());
            if (!data) throw Error{"cannot read " + nativePath(e.path())};
            std::string rel = utf8(fs::relative(e.path(), stage));
            for (auto& c : rel)
                if (c == '\\') c = '/';
            hashes.set(rel, py::Value::string(goldenutil::sha(*data)));
            ++files;
        }
        const auto dirty = dirtyPaths(goldenutil::readBytes(pathFromUtf8(P("status"))).value_or(""));
        std::vector<std::string> dirtyHead(dirty.begin(), dirty.begin() + std::min<std::size_t>(dirty.size(), 200));
        py::Value m = py::Value::object();
        m.set("schema", py::Value::string("mg-lab-bin-drop/1"));
        m.set("commit", py::Value::string(P("sha")));
        m.set("short_sha", py::Value::string(P("short")));
        m.set("dirty", py::Value::boolean(!dirty.empty()));
        m.set("dirty_paths", goldenutil::strList(dirtyHead));
        m.set("dirty_excludes", goldenutil::strList({kDirtyExclude}));
        m.set("build_preset", py::Value::string(P("preset")));
        m.set("created_utc", py::Value::string(utcText(std::chrono::system_clock::now(), true)));
        m.set("stale_executables", goldenutil::strList(bars(P("stale"))));
        m.set("executables", goldenutil::strList(bars(P("executables"))));
        m.set("build_dlls", goldenutil::strList(bars(P("build_dlls"))));
        m.set("qt_deploy", deploy);
        m.set("sha256", hashes);
        m.set("captures", captures);
        if (!writeText(stage / "manifest.json", py::dumps(goldenutil::sortedKeys(m), 1, true) + "\n"))
            throw Error{"cannot write " + nativePath(stage / "manifest.json")};
        replaceDir(stage, target);
        writeAtomic(out / "LATEST.txt", P("short") + "\n");
        const auto prune = bars(P("prune"));
        for (const auto& d : prune) fs::remove_all(pathFromUtf8(d), ec);
        std::cout << "lab_bin_drop: OK " << nativePath(target) << " files=" << files << " deploy=" << deploy.get("method").str()
                  << " captures=" << ok << "/" << nCap << " dirty=" << (dirty.empty() ? "false" : "true")
                  << " pruned=" << prune.size() << "\n";
    } catch (...) {
        fs::remove_all(stage, ec);
        throw;
    }
    fs::remove_all(stage, ec);
    return kExitOk;
}

int run(const Context& ctx) {
    const std::string action = ctx.args.empty() ? std::string() : ctx.args[0];
    try {
        if (action == "prepare") return prepare(ctx);
        if (action == "finish") return finish(ctx);
        if (action == "imports") {
            if (ctx.args.size() < 2) throw Error{"lab-bin imports FILE"};
            const auto imp = peImports(pathFromUtf8(ctx.args[1]));
            if (!imp) {
                std::cout << "not a PE image\n";
                return kExitDefects;
            }
            for (const auto& n : *imp) std::cout << n << "\n";
            return kExitOk;
        }
    } catch (const Refused& r) {
        std::cerr << "lab_bin_drop: REFUSED " << r.text << "\n";
        return kRefused;
    } catch (const Error& e) {
        std::cerr << "lab_bin_drop: ERROR " << e.text << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "lab_bin_drop: ERROR " << e.what() << "\n";
        return 1;
    }
    std::cout << "usage: mg_repo_check lab-bin prepare ... | finish ... | imports FILE (run cmake -P cmake/lab_bin_drop.cmake)\n";
    return kExitError;
}

void selfTest(Cases& cs, const Context&) {
    cs.expect("porcelain_paths", porcelainPaths(" M README.txt\nR  old.txt -> docs/lab/new.txt\n?? \"docs/lab/with space.md\"\n") ==
                                     std::vector<std::string>{"README.txt", "old.txt", "docs/lab/new.txt", "docs/lab/with space.md"});
    cs.expect("dirty_excludes_docs_lab", dirtyPaths(" M docs/lab/a.md\n M README.txt\n") == std::vector<std::string>{"README.txt"});
    TempTree t("labbin");
    t.write("fake.exe", "not a PE");
    cs.expect("pe_imports_not_pe", !peImports(t.root() / "fake.exe").has_value());
    cs.expect("utc_text", utcText(std::chrono::system_clock::time_point(std::chrono::seconds(1767225600)), false) ==
                              "2026-01-01T00:00:00Z");
    cs.expect("g_text", gText(10) == "10" && gText(2.5) == "2.5");
    // capture records: ok, exit failure, timeout, not started
    goldenutil::Plan plan = {{"capture0_run", "1"}, {"capture1_run", "1"}, {"capture2_run", "1"}, {"capture3_run", "0"},
                       {"capture3_note", "not a Windows executable (no MZ header); not started"}};
    t.write("c/0.rc", "0\n");
    t.write("c/0.out", "out of catalog\n");
    t.write("c/1.rc", "3");
    t.write("c/1.err", "bad command\n");
    t.write("c/2.rc", "Process terminated due to timeout");
    const fs::path c = t.root() / "c";
    const auto r0 = captureRecord(plan, c, 0, "5"), r1 = captureRecord(plan, c, 1, "5"), r2 = captureRecord(plan, c, 2, "5"),
               r3 = captureRecord(plan, c, 3, "5");
    cs.expect("capture_ok", r0.get("status").str() == "ok" && r0.get("stdout").str() == "out of catalog\n");
    cs.expect("capture_exit", r1.get("status").str() == "unavailable" && r1.get("error").str() == "exit 3: bad command");
    cs.expect("capture_timeout", r2.get("error").str() == "timeout after 5 s");
    cs.expect("capture_not_started", r3.get("error").str().find("not a Windows executable") != std::string::npos);
    // prune keeps the newest and never the current drop
    for (const char* n : {"aaaaaaa", "bbbbbbb", "ccccccc"})
        t.write(std::string("o/") + n + "/manifest.json", std::string("{\"created_utc\": \"2026-01-0") + std::string(1, static_cast<char>(n[0] - 'a' + '1')) + "T00:00:00Z\"}");
    t.write("o/notadrop/x", "");
    cs.expect("prune_keep3", names(prunePlan(t.root() / "o", "ddddddd", 3)) == std::vector<std::string>{"aaaaaaa"});
    cs.expect("prune_keep0", names(prunePlan(t.root() / "o", "ddddddd", 0)).size() == 3);
}

}  // namespace

MG_REPO_CHECK(lab_bin, "lab-bin", "research binary drop to out/lab-bin/<short-sha>/ (build proposal B5)", run, selfTest);

}  // namespace mg::repo_check
