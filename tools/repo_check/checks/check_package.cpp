// check-package (MG-856; was scripts/check_package.py, MG-123 package verifier): checks an installed
// MidiGenesis tree and writes the package report (manifest).
//   mg_repo_check check-package <install-prefix> [--manifest OUT.json] [--source TEXT] [--launch [--no-gui]]
//                               [--launch-results FILE] [--launch-plan]
//   mg_repo_check check-package --self-test
// Rules: required executables, Qt runtime DLLs, platform and SQLite plugins, VC++ runtime (OD-2), notices and license
// texts exist; no excluded component (MG-133 review), SoundFont, model weights, PDB or developer path in a shipped
// config file; the Qt third-party attribution page (OD-3) covers every shipped Qt DLL and plugin. The report lists
// every file with size and SHA-256 and is byte-identical to the former Python output for the same tree and argument.
// This program starts no process: cmake/check_package.cmake extracts a ZIP and runs the clean-PATH launch checks
// (`--launch-plan` prints the table when the static checks pass; `--launch-results` reads what the driver recorded).
// Exit 0 when every check passes, 1 otherwise, 2 usage.
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "checks/pe_imports.h"
#include "checks/release_util.h"

namespace mg::repo_check {
namespace {

namespace fs = std::filesystem;
using rel::ReleaseCase;

const std::vector<std::string> kRequired = {
    "bin/midigenesis.exe",
    "bin/midigenesis_studio.exe",
    // Owner decision 2026-12-01 ("Add both tools, keep DLLs"): workspace CLI and MCP server ship in the package.
    "bin/midigenesis_ws.exe",
    "bin/midigenesis_mcp.exe",
    // RP-178 F8-04: every program a user guide tells the user to run ships (workspace MCP server, visualiser host).
    "bin/midigenesis_ws_mcp.exe",
    "bin/midigenesis_visualhost.exe",
    "bin/Qt6Core.dll",
    "bin/Qt6Gui.dll",
    "bin/Qt6Widgets.dll",
    "bin/Qt6Multimedia.dll",
    "bin/Qt6Network.dll",
    "bin/Qt6Sql.dll",
    "bin/vcruntime140.dll",
    "bin/msvcp140.dll",
    "bin/extensions/sample_extension/extension.json",
    "bin/extensions/sample_extension/sample_extension.exe",
    "share/midigenesis/LICENSE",
    "share/midigenesis/README.md",
    "share/midigenesis/THIRD_PARTY_NOTICES.md",
    "share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt",
    "share/midigenesis/licenses/FFmpeg-LGPL-2.1-or-later.txt",
    "share/midigenesis/licenses/Qt-third-party-attributions.html",
    "share/midigenesis/licenses/GNU-FDL-1.3.txt",
};
// Components excluded after the MG-133 license review (unused by the studio; unreviewed notices).
const std::set<std::string> kForbiddenNames = {"opengl32sw.dll", "d3dcompiler_47.dll", "qsqlibase.dll", "qsqlmimer.dll",
                                               "qsqloci.dll",    "qsqlodbc.dll",       "qsqlpsql.dll"};
// MG-2096: test-only libraries (test frameworks used only by the test programs). A lower-case file name that starts with
// one of the first prefixes and ends with ".dll", or starts with one of the shared-object prefixes, is refused.
const std::vector<std::string> kTestOnlyDllPrefixes = {"qt6test", "qt5test", "qt6quicktest", "qt5quicktest", "gtest", "gmock",
                                                       "catch2", "boost_unit_test_framework", "boost_prg_exec_monitor"};
const std::vector<std::string> kTestOnlySoPrefixes = {"libqt6test.so", "libqt5test.so"};
bool isTestOnlyLibrary(const std::string& lowerName) {
    const auto starts = [&](const std::string& p) { return lowerName.rfind(p, 0) == 0; };
    const bool dll = lowerName.size() >= 4 && lowerName.compare(lowerName.size() - 4, 4, ".dll") == 0;
    for (const auto& p : kTestOnlyDllPrefixes)
        if (dll && starts(p)) return true;
    for (const auto& p : kTestOnlySoPrefixes)
        if (starts(p)) return true;
    return false;
}
const std::vector<std::string> kRequiredGlobs = {"plugins/platforms/qwindows*.dll", "plugins/sqldrivers/qsqlite*.dll"};
const std::set<std::string> kForbiddenSuffixes = {".sf2", ".sf3", ".sfz", ".onnx", ".safetensors", ".gguf", ".pt",
                                                  ".bin", ".ckpt", ".pdb", ".ilk"};
// Developer paths in a shipped config file: the Qt installation and any home folder (generic markers; the former
// list named one developer's home folder).
const std::vector<std::string> kDevMarkers = {"C:\\Qt\\", "C:/Qt/", "\\Users\\", "/Users/"};
// Clean-PATH launch checks (relative to bin/); the studio smoke test shows a window and is skipped with --no-gui.
const std::vector<std::vector<std::string>> kLaunch = {
    {"midigenesis.exe", "--version"},
    {"midigenesis.exe", "catalog"},
    {"midigenesis_ws.exe", "--version"},
    {"midigenesis_mcp.exe", "--version"},
    {"midigenesis_ws_mcp.exe", "--version"},
    // The visualiser host has no --version; started without arguments it prints its usage and exits 2, which proves
    // that it and its Qt DLLs load (a missing DLL exits 0xC0000135 instead).
    {"midigenesis_visualhost.exe"},
    {"midigenesis_studio.exe", "--smoke-test"},
    {"midigenesis_studio.exe", "--smoke-roll", "--no-gl"},  // MG-2329: the piano roll draws without OpenGL
};
const std::set<std::string> kGui = {"midigenesis_studio.exe"};
int expectedExit(const std::string& exe) { return exe == "midigenesis_visualhost.exe" ? 2 : 0; }
// Config/data files the runtime reads; docs (README, notices) may legitimately mention default install folders.
const std::set<std::string> kTextSuffixes = {".json", ".conf", ".ini"};

std::string lastPart(const std::string& rel) {
    const auto p = rel.find_last_of('/');
    return p == std::string::npos ? rel : rel.substr(p + 1);
}

std::string argValue(const std::vector<std::string>& args, const std::string& name) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == name) return args[i + 1];
    return "";
}

bool hasFlag(const std::vector<std::string>& args, const std::string& name) {
    return std::find(args.begin(), args.end(), name) != args.end();
}

// (root / sub).glob("plugins/<dir>/<pattern>") non-empty (case-insensitive on Windows).
bool globExists(const fs::path& base, const std::string& g) {
    const auto slash = g.find_last_of('/');
    const fs::path dir = base / pathFromUtf8(g.substr(0, slash));
    const std::string pat = g.substr(slash + 1);
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return false;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::string n = utf8(it->path().filename());
        if (rel::windowsHost()) n = py::lowerAscii(n);
        if (rel::fnmatchcase(n, rel::windowsHost() ? py::lowerAscii(pat) : pat)) return true;
    }
    return false;
}

struct Launch {
    std::string exe;
    std::vector<std::string> args;
    std::string exitRaw;
    std::string stderrText;
};

std::string unescape(std::string_view s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            const char n = s[++i];
            out += n == 'n' ? '\n' : n == 'r' ? '\r' : n == 't' ? '\t' : n;
        } else {
            out += s[i];
        }
    }
    return out;
}

std::vector<Launch> readResults(const fs::path& p) {
    std::vector<Launch> out;
    const std::string text = rel::readBytes(p).value_or("");
    std::size_t i = 0;
    while (i < text.size()) {
        auto e = text.find('\n', i);
        if (e == std::string::npos) e = text.size();
        std::string line = text.substr(i, e - i);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        i = e + 1;
        std::vector<std::string> f;
        std::size_t a = 0;
        while (true) {
            const auto t = line.find('\t', a);
            f.push_back(line.substr(a, t == std::string::npos ? std::string::npos : t - a));
            if (t == std::string::npos) break;
            a = t + 1;
        }
        if (f[0] == "L" && f.size() >= 3) {
            Launch l;
            l.exitRaw = f[1];
            l.exe = f[2];
            l.args.assign(f.begin() + 3, f.end());
            out.push_back(l);
        } else if (f[0] == "E" && !out.empty() && f.size() >= 2) {
            out.back().stderrText = unescape(line.substr(2));
        }
    }
    return out;
}

bool isInteger(const std::string& s) {
    if (s.empty()) return false;
    std::size_t i = s[0] == '-' ? 1 : 0;
    if (i == s.size()) return false;
    return std::all_of(s.begin() + static_cast<std::ptrdiff_t>(i), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

struct Result {
    std::vector<std::string> problems;
    std::vector<py::Value> entries;
    long long total = 0;
};

Result staticChecks(const fs::path& root) {
    Result r;
    std::error_code ec;
    for (const auto& q : kRequired)
        if (!fs::is_regular_file(root / pathFromUtf8(q), ec)) r.problems.push_back("missing " + q);
    for (const auto& g : kRequiredGlobs)
        if (!globExists(root / "bin", g) && !globExists(root, g)) r.problems.push_back("missing " + g);
    auto files = rel::walkRel(root);
    rel::sortPathOrder(files);
    for (const auto& f : files) {
        const std::string name = lastPart(f);
        const std::string lname = py::lowerAscii(name);
        const std::string suf = py::lowerAscii(pySuffix(name));
        if (kForbiddenNames.count(lname)) r.problems.push_back("excluded component shipped: " + f);
        if (kForbiddenSuffixes.count(suf)) r.problems.push_back("forbidden file shipped: " + f);
        if (isTestOnlyLibrary(lname)) r.problems.push_back("test-only library shipped: " + f);
        const auto data = rel::readBytes(root / pathFromUtf8(f)).value_or("");
        if (kTextSuffixes.count(suf) || name == "qt.conf")
            for (const auto& m : kDevMarkers)
                if (data.find(m) != std::string::npos) r.problems.push_back("developer path " + m + " in " + f);
        auto e = py::Value::object();
        e.set("path", rel::str(f));
        e.set("bytes", rel::num(static_cast<long long>(data.size())));
        e.set("sha256", rel::str(rel::sha256Hex(data)));
        r.total += static_cast<long long>(data.size());
        r.entries.push_back(e);
    }
    for (auto& p : rel::qtAttributionProblems(root)) r.problems.push_back(std::move(p));
    return r;
}

// Python repr() of the launch list
std::string launchesRepr(const std::vector<Launch>& ls) {
    std::string out = "[";
    for (std::size_t i = 0; i < ls.size(); ++i) {
        if (i) out += ", ";
        out += "{'command': [" + py::reprString(ls[i].exe);
        for (const auto& a : ls[i].args) out += ", " + py::reprString(a);
        out += "], 'exit_code': " + (isInteger(ls[i].exitRaw) ? ls[i].exitRaw : py::reprString(ls[i].exitRaw)) + "}";
    }
    return out + "]";
}

// MG-3785: the DLLs that keep a program of the package from starting: needed at its start, by the program or by a DLL of the package,
// neither in its folder nor part of Windows. One text for the FAIL line; empty when none is found.
std::string missingDlls(const fs::path& bin, const std::string& exe) {
    std::map<std::string, fs::path> here;
    std::error_code ec;
    for (fs::directory_iterator it(bin, ec), end; !ec && it != end; it.increment(ec)) here[py::lowerAscii(utf8(it->path().filename()))] = it->path();
    const char* const root = std::getenv("SystemRoot");  // NOLINT(concurrency-mt-unsafe): single-threaded tool
    const fs::path system = fs::path(root && *root ? root : "C:/Windows") / "System32";
    const auto partOfWindows = [&](const std::string& name) {
        std::error_code e;
        return name.rfind("api-ms-win-", 0) == 0 || name.rfind("ext-ms-", 0) == 0 || fs::exists(system / pathFromUtf8(name), e);
    };
    std::string text;
    std::set<std::string> seen = {py::lowerAscii(exe)};
    std::vector<std::string> todo = {py::lowerAscii(exe)};
    for (std::size_t i = 0; i < todo.size(); ++i) {
        const std::string user = todo[i];
        const auto needed = pe::imports(rel::readBytes(here[user]).value_or(""), false);
        if (!needed) continue;
        for (const auto& n : *needed) {
            const std::string name = py::lowerAscii(n);
            if (!seen.insert(name).second) continue;
            if (here.count(name)) todo.push_back(name);
            else if (!partOfWindows(name)) text += (text.empty() ? "" : ", ") + n + (i == 0 ? "" : " (needed by " + user + ")");
        }
    }
    return text;
}

// The end of the FAIL line for a program that Windows ended or never started; empty for an ordinary exit code.
std::string statusText(const fs::path& bin, const Launch& l) {
    constexpr long long kFirstStatus = 0xC0000000LL, kDllNotFound = 0xC0000135LL;
    const long long code = isInteger(l.exitRaw) ? std::stoll(l.exitRaw) : 0;
    if (code < kFirstStatus) return "";
    std::ostringstream hex;
    hex << std::uppercase << std::hex << std::setw(8) << std::setfill('0') << code;
    std::string text = "[status 0x" + hex.str();
    if (code == kDllNotFound) {
        text += ": a DLL it needs was not found";
        if (const std::string names = missingDlls(bin, l.exe); !names.empty()) text += ": " + names;
    }
    return text + "]";
}

int run(const Context& ctx);

int checkPackage(const std::vector<std::string>& args) {
    std::string prefix;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (a == "--manifest" || a == "--source" || a == "--launch-results") {
            ++i;
            continue;
        }
        if (a.rfind("--", 0) == 0) continue;
        if (prefix.empty()) prefix = a;
    }
    if (prefix.empty()) {
        std::cout << "usage: mg_repo_check check-package <install-prefix> [--manifest OUT.json] [--source TEXT] [--launch [--no-gui]] "
                     "[--launch-results FILE] [--launch-plan]\n";
        return kExitError;
    }
    const fs::path root = rel::argPath(prefix);
    const bool launch = hasFlag(args, "--launch"), noGui = hasFlag(args, "--no-gui");
    Result r = staticChecks(root);
    if (hasFlag(args, "--launch-plan")) {
        if (!r.problems.empty()) return kExitDefects;
        for (const auto& l : kLaunch) {
            if (noGui && kGui.count(l[0])) continue;
            std::string line = std::to_string(expectedExit(l[0]));
            for (const auto& x : l) line += "\t" + x;
            std::cout << line << "\n";
        }
        return kExitOk;
    }
    std::vector<Launch> launches;
    const std::string resultsArg = argValue(args, "--launch-results");
    if (launch && r.problems.empty() && !resultsArg.empty()) {
        launches = readResults(rel::argPath(resultsArg));
        for (const auto& l : launches) {
            const bool ok = isInteger(l.exitRaw) && std::stoll(l.exitRaw) == expectedExit(l.exe);
            if (!ok) {
                std::string cmd = l.exe + " ";
                for (std::size_t k = 0; k < l.args.size(); ++k) cmd += (k ? " " : "") + l.args[k];
                std::string message = py::cpPrefix(rel::decodeReplace(l.stderrText), 300);
                if (const std::string status = statusText(root / "bin", l); !status.empty()) {
                    message.erase(message.find_last_not_of(" \t\r\n") + 1);
                    message += (message.empty() ? "" : " ") + status;
                }
                r.problems.push_back(cmd + " exited " + l.exitRaw + ": " + message);
            }
        }
        const auto planned = std::count_if(kLaunch.begin(), kLaunch.end(), [&](const auto& l) { return !noGui || !kGui.count(l[0]); });
        if (launches.size() != static_cast<std::size_t>(planned))
            r.problems.push_back(std::to_string(launches.size()) + " of " + std::to_string(planned) + " programs were started");
    }
    const std::string source = argValue(args, "--source").empty() ? prefix : argValue(args, "--source");
    auto report = py::Value::object();
    report.set("schema", rel::str("midigenesis.package-manifest"));
    report.set("version", rel::num(1));
    report.set("source", rel::str(source));
    report.set("file_count", rel::num(static_cast<long long>(r.entries.size())));
    report.set("total_bytes", rel::num(r.total));
    auto lv = py::Value::array();
    for (const auto& l : launches) {
        auto o = py::Value::object();
        auto cmd = py::Value::array();
        cmd.push(rel::str(l.exe));
        for (const auto& a : l.args) cmd.push(rel::str(a));
        o.set("command", cmd);
        o.set("exit_code", isInteger(l.exitRaw) ? rel::num(std::stoll(l.exitRaw)) : rel::str(l.exitRaw));
        lv.push(o);
    }
    report.set("launch_checks", lv);
    report.set("clean_path_launch", py::Value::boolean(launch));
    report.set("gui_launch_skipped", py::Value::boolean(launch && noGui));
    auto pv = py::Value::array();
    for (const auto& p : r.problems) pv.push(rel::str(p));
    report.set("problems", pv);
    report.set("files", py::Value::array(r.entries));
    const std::string manifest = argValue(args, "--manifest");
    if (!manifest.empty()) rel::writeTextPlatform(rel::argPath(manifest), py::dumps(report, 2) + "\n");
    for (const auto& p : r.problems) std::cout << "FAIL: " << p << "\n";
    std::cout << r.entries.size() << " files, " << r.total << " bytes; launches: " << launchesRepr(launches)
              << "; problems: " << r.problems.size() << "\n";
    return r.problems.empty() ? kExitOk : kExitDefects;
}

// ---- planted cases (the former package test of tests/scripts/test_qt_attribution.py, plus the rules above)
void completePackage(const fs::path& d) {
    rel::plantQtFixture(d);
    for (const auto& q : kRequired) {
        const fs::path p = d / "pkg" / pathFromUtf8(q);
        std::error_code ec;
        if (!fs::exists(p, ec)) py::writeText(p, "x");
    }
    rel::plantQtPage(d);
}

std::vector<ReleaseCase> cases() {
    const std::vector<std::string> args = {"{dir}/pkg", "--manifest", "{dir}/manifest.json"};
    std::vector<ReleaseCase> v;
    v.push_back({"package_complete_passes", [](const fs::path& d, const fs::path&) { completePackage(d); }, args, 0, {"problems: 0"}});
    for (const char* q : {"bin/midigenesis_ws_mcp.exe", "bin/midigenesis_visualhost.exe", "bin/midigenesis_ws.exe", "bin/midigenesis_mcp.exe",
                          "bin/vcruntime140.dll", "share/midigenesis/licenses/GNU-FDL-1.3.txt"}) {
        const std::string rq(q);
        v.push_back({"package_missing_" + lastPart(rq), [rq](const fs::path& d, const fs::path&) {
                         completePackage(d);
                         std::error_code ec;
                         fs::remove(d / "pkg" / pathFromUtf8(rq), ec);
                     },
                     args, 1, {"missing " + rq}});
    }
    v.push_back({"package_uncovered_plugin", [](const fs::path& d, const fs::path&) {
                     completePackage(d);
                     py::writeText(d / "pkg/plugins/imageformats/qgif.dll", "MZ");
                 },
                 args, 1, {"qgif.dll"}});
    v.push_back({"package_missing_platform_plugin", [](const fs::path& d, const fs::path&) {
                     completePackage(d);
                     std::error_code ec;
                     fs::remove(d / "pkg/plugins/platforms/qwindows.dll", ec);
                     rel::plantQtPage(d);
                 },
                 args, 1, {"missing plugins/platforms/qwindows*.dll"}});
    v.push_back({"package_excluded_component", [](const fs::path& d, const fs::path&) {
                     completePackage(d);
                     py::writeText(d / "pkg/bin/opengl32sw.dll", "x");
                 },
                 args, 1, {"excluded component shipped: bin/opengl32sw.dll"}});
    v.push_back({"package_forbidden_suffix", [](const fs::path& d, const fs::path&) {
                     completePackage(d);
                     py::writeText(d / "pkg/bin/midigenesis.pdb", "x");
                     py::writeText(d / "pkg/share/soundfonts/General.sf2", "x");
                 },
                 args, 1, {"forbidden file shipped: bin/midigenesis.pdb", "forbidden file shipped: share/soundfonts/General.sf2"}});
    v.push_back({"package_developer_qt_path", [](const fs::path& d, const fs::path&) {
                     completePackage(d);
                     py::writeText(d / "pkg/bin/qt.conf", "[Paths]\nPrefix=C:/Qt/6.11.1\n");
                 },
                 args, 1, {"developer path C:/Qt/ in bin/qt.conf"}});
    v.push_back({"package_missing_attribution_page", [](const fs::path& d, const fs::path&) {
                     completePackage(d);
                     std::error_code ec;
                     fs::remove(d / "pkg/share/midigenesis/licenses/Qt-third-party-attributions.html", ec);
                 },
                 args, 1, {"Qt-third-party-attributions.html"}});
    return v;
}

// MG-2096 planted cases: test-only libraries fail the check, a look-alike name does not. Kept apart from cases() so the
// planted parity set of MG-856 is unchanged.
std::vector<ReleaseCase> testLibraryCases() {
    const std::vector<std::string> args = {"{dir}/pkg", "--manifest", "{dir}/manifest.json"};
    const auto plant = [](std::vector<std::string> files) {
        return [files](const fs::path& d, const fs::path&) {
            completePackage(d);
            for (const auto& f : files) py::writeText(d / "pkg" / pathFromUtf8(f), "MZ");
        };
    };
    std::vector<ReleaseCase> v;
    for (const char* f : {"bin/Qt6Test.dll", "bin/qt6testd.dll", "bin/gtest.dll", "plugins/x/Qt6Test.dll"}) {
        std::string name = std::string("package_test_library_") + f;
        for (char& ch : name)
            if (ch == '/' || ch == '.') ch = '_';
        v.push_back({name, plant({f}), args, 1, {std::string("test-only library shipped: ") + f}});
    }
    v.push_back({"package_test_libraries_two", plant({"bin/gtest.dll", "bin/gmock.dll"}), args, 1,
                 {"test-only library shipped: bin/gmock.dll", "test-only library shipped: bin/gtest.dll"}});
    v.push_back({"package_test_library_lookalike", plant({"bin/latest.dll"}), args, 0, {"problems: 0"}, {"test-only library"}});
    return v;
}

// The bytes of a small program file that only names the DLLs it needs, at the start and later.
std::string plantedProgram(const std::vector<std::string>& needed, const std::vector<std::string>& later) {
    const auto put = [](std::string& s, std::size_t at, std::uint32_t v, int bytes) {
        for (int i = 0; i < bytes; ++i) s[at + static_cast<std::size_t>(i)] = static_cast<char>((v >> (8 * i)) & 0xFF);
    };
    constexpr std::uint32_t kPe = 0x40, kOpt = kPe + 24, kSection = kOpt + 240, kRaw = 0x200, kVa = 0x1000, kSize = 0x1000;
    std::string f(kRaw + kSize, '\0');
    f.replace(0, 2, "MZ");
    put(f, 0x3C, kPe, 4);
    f.replace(kPe, 2, "PE");
    put(f, kPe + 6, 1, 2);       // one section
    put(f, kPe + 20, 240, 2);    // size of the optional header
    put(f, kOpt, 0x20B, 2);      // 64 bit
    put(f, kSection + 8, kSize, 4);
    put(f, kSection + 12, kVa, 4);
    put(f, kSection + 16, kSize, 4);
    put(f, kSection + 20, kRaw, 4);
    const std::uint32_t laterAt = 0x400;
    std::uint32_t nameAt = 0x800;
    const auto name = [&](const std::string& n) {
        const std::uint32_t at = nameAt;
        f.replace(kRaw + at, n.size(), n);
        nameAt += static_cast<std::uint32_t>(n.size()) + 1;
        return kVa + at;
    };
    put(f, kOpt + 112 + 8 * 1, kVa, 4);
    for (std::uint32_t i = 0; i < needed.size(); ++i) put(f, kRaw + 20 * i + 12, name(needed[i]), 4);
    put(f, kOpt + 112 + 8 * 13, kVa + laterAt, 4);
    for (std::uint32_t i = 0; i < later.size(); ++i) {
        put(f, kRaw + laterAt + 32 * i, 1, 4);
        put(f, kRaw + laterAt + 32 * i + 4, name(later[i]), 4);
    }
    return f;
}

// Launch-result cases (new: the driver records launches; no Python counterpart takes results, so these are not planted
// for the parity run).
std::vector<ReleaseCase> launchCases() {
    std::vector<ReleaseCase> v;
    const auto results = [](const std::string& visualExit) {
        return [visualExit](const fs::path& d, const fs::path&) {
            completePackage(d);
            std::string t;
            for (const auto& l : kLaunch) {
                if (kGui.count(l[0])) continue;
                const std::string ex = l[0] == "midigenesis_visualhost.exe" ? visualExit : "0";
                t += "L\t" + ex;
                for (const auto& x : l) t += "\t" + x;
                t += "\nE\t" + std::string(ex == "0" || ex == "2" ? "" : "usage: missing\\targument\\n") + "\n";
            }
            py::writeText(d / "results.txt", t);
        };
    };
    const std::vector<std::string> args = {"{dir}/pkg", "--launch", "--no-gui", "--launch-results", "{dir}/results.txt", "--manifest",
                                           "{dir}/manifest.json"};
    v.push_back({"launch_results_pass", results("2"), args, 0,
                 {"launches: [{'command': ['midigenesis.exe', '--version'], 'exit_code': 0}", "{'command': ['midigenesis_visualhost.exe'], 'exit_code': 2}"},
                 {},
                 [](const fs::path& d) -> std::string {
                     const std::string m = rel::readBytes(d / "manifest.json").value_or("");
                     if (m.find("\"clean_path_launch\": true") == std::string::npos) return "manifest lacks clean_path_launch";
                     if (m.find("\"gui_launch_skipped\": true") == std::string::npos) return "manifest lacks gui_launch_skipped";
                     return "";
                 }});
    v.push_back({"launch_unexpected_exit", results("0"), args, 1, {"FAIL: midigenesis_visualhost.exe  exited 0: "}});
    v.push_back({"launch_crash_code", results("3221225477"), args, 1,
                 {"midigenesis_visualhost.exe  exited 3221225477: usage: missing\targument [status 0xC0000005]\n"}});
    // MG-3785: no readable list of DLLs, then a program whose missing DLLs can be named. Present, system and later-loaded ones aren't.
    v.push_back({"launch_missing_dll", results("3221225781"), args, 1,
                 {"midigenesis_visualhost.exe  exited 3221225781: usage: missing\targument [status 0xC0000135: a DLL it needs was not found]\n"}});
    v.push_back({"launch_missing_dll_named", [results](const fs::path& d, const fs::path& r) {
                     results("3221225781")(d, r);
                     py::writeText(d / "pkg/bin/midigenesis_visualhost.exe",
                                   plantedProgram({"MG_Here.dll", "api-ms-win-crt-heap-l1-1-0.dll", "mg_gone.dll"}, {"mg_later.dll"}));
                     py::writeText(d / "pkg/bin/mg_here.dll", plantedProgram({"mg_gone.dll", "mg_deep.dll", "mg_here.dll"}, {}));
                 },
                 args, 1, {"[status 0xC0000135: a DLL it needs was not found: mg_gone.dll, mg_deep.dll (needed by mg_here.dll)]\n"}, {"mg_later"}});
    v.push_back({"launch_records_missing", [results](const fs::path& d, const fs::path& r) {
                     results("2")(d, r);
                     const std::string t = rel::readBytes(d / "results.txt").value_or("");
                     py::writeText(d / "results.txt", t.substr(0, t.rfind("L\t")));
                 },
                 args, 1, {"FAIL: 5 of 6 programs were started\n"}});
    v.push_back({"launch_plan_lists_programs", [](const fs::path& d, const fs::path&) { completePackage(d); },
                 {"{dir}/pkg", "--launch-plan", "--no-gui"}, 0, {"2\tmidigenesis_visualhost.exe", "0\tmidigenesis.exe\tcatalog"},
                 {"midigenesis_studio.exe"}});
    v.push_back({"launch_plan_refused_on_problems", [](const fs::path& d, const fs::path&) {
                     completePackage(d);
                     py::writeText(d / "pkg/bin/opengl32sw.dll", "x");
                 },
                 {"{dir}/pkg", "--launch-plan"}, 1, {}, {"midigenesis.exe"}});
    return v;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return rel::plantCases(cases(), *dir, ctx.root, "check-package");
    return checkPackage(ctx.args);
}

void selfTest(Cases& c, const Context& ctx) { rel::checkPackageCases(c, ctx.root); }

}  // namespace

namespace rel {
const std::vector<std::string>& packageRequired() { return kRequired; }
const std::vector<std::vector<std::string>>& packageLaunchCommands() { return kLaunch; }
void checkPackageCases(Cases& cases, const fs::path& repo) {
    runCases(cases, ::mg::repo_check::cases(), repo, &::mg::repo_check::run);
    runCases(cases, launchCases(), repo, &::mg::repo_check::run);
    runCases(cases, testLibraryCases(), repo, &::mg::repo_check::run);  // MG-2096
}
}  // namespace rel

MG_REPO_CHECK(check_package, "check-package", "MG-123 installed package rules and package report (manifest)", run, selfTest);

}  // namespace mg::repo_check
