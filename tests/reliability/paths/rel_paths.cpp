// MG-1093 (Round 8 F40-B): path, link, device-name and Unicode cases of the reliability family.
// Contract: specs/1093-mg-1093-path-symlink-device-name-unicode/contracts/path-tests.md. Everything is created under
// the case's own <TEMP>/work folder (TEMP is the per-test folder under <build>/test-temp) and removed on success.
// Links are created with the standard library only; when the system refuses (no privilege, Developer Mode off) the
// link rows are reported SKIPPED and the case exits with the skip code (CTest "Not Run"), never as a pass. No
// privilege, registry or machine-wide setting is touched. A product defect is printed as a FINDING line (rule, input
// as escaped ASCII, outcome) for F08; this feature changes no product source. Source text stays ASCII: non-ASCII
// names are written as UTF-8 byte escapes.
#include <filesystem>
#include <set>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/workspace/archive_import.h"
#include "rel_support.h"

namespace mgrel {
namespace {

namespace pf = mg::platform;

int g_findings = 0;

std::string escapeAscii(const std::string& s) {
    static const char* hex = "0123456789ABCDEF";
    std::string o;
    for (char ch : s) {
        const auto u = static_cast<unsigned char>(ch);
        if (u >= 0x20 && u < 0x7f && ch != '\\') o += ch;
        else {
            o += "\\x";
            o += hex[u >> 4];
            o += hex[u & 15];
        }
    }
    return o;
}

void finding(const std::string& rule, const std::string& input, const std::string& outcome) {
    ++g_findings;
    std::cout << "FINDING " << rule << " " << escapeAscii(input) << " " << outcome << "\n";
}

bool isValidUtf8(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t n = 0;
        if (c < 0x80) n = 0;
        else if (c >= 0xc2 && c <= 0xdf) n = 1;
        else if (c >= 0xe0 && c <= 0xef) n = 2;
        else if (c >= 0xf0 && c <= 0xf4) n = 3;
        else return false;
        if (i + n >= s.size() && n > 0) return false;
        for (std::size_t k = 1; k <= n; ++k)
            if ((static_cast<unsigned char>(s[i + k]) & 0xC0u) != 0x80u) return false;
        i += n + 1;
    }
    return true;
}

// Creates a directory or file link; returns the system's error text, or "" on success. Never changes privileges.
std::string tryLink(const fs::path& target, const fs::path& link, bool directory) {
    std::error_code ec;
    if (directory) fs::create_directory_symlink(target, link, ec);
    else fs::create_symlink(target, link, ec);
    return ec ? ec.message() + " (" + std::to_string(ec.value()) + ")" : std::string();
}

// True when the file system of `dir` treats two letter cases of one name as the same file.
bool caseInsensitiveFs(const fs::path& dir) {
    writeFile(dir / "case-probe.txt", "x");
    std::error_code ec;
    const bool same = fs::exists(dir / "CASE-PROBE.TXT", ec);
    fs::remove(dir / "case-probe.txt", ec);
    return same;
}

std::string mglText() { return mg::mgl::modelExamples().front().text; }

// MG-1093b: an independent copy of the FR-001 device-name rule (spec specs/1113-mg-1093b-shared-file-name-rule): the
// part before the first '.', trailing spaces removed, ASCII letters without case.
bool deviceBaseFull(const std::string& s) {
    std::string base = s.substr(0, s.find('.'));
    while (!base.empty() && base.back() == ' ') base.pop_back();
    std::string up;
    for (char c : base) up += static_cast<char>((c >= 'a' && c <= 'z') ? c - 'a' + 'A' : c);
    static const std::set<std::string> reserved = [] {
        std::set<std::string> r = {"CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$"};
        for (const char* p : {"COM", "LPT"}) {
            for (char d = '0'; d <= '9'; ++d) r.insert(std::string(p) + d);
            for (const char* sup : {"\xC2\xB9", "\xC2\xB2", "\xC2\xB3"}) r.insert(std::string(p) + sup);
        }
        return r;
    }();
    return reserved.count(up) > 0;
}

}  // namespace

// ---- US1: containment -----------------------------------------------------------------------------------------------
void pathsContain() {
    const fs::path w = workRoot("paths_contain");
    std::error_code ec;
    fs::create_directories(w / "root" / "a" / "b", ec);
    fs::create_directories(w / "outside", ec);
    fs::create_directories(w / "rootx" / "a", ec);
    const fs::path root = w / "root";
    struct Row {
        std::string label;
        fs::path path;
        fs::path dir;
        mg::CaseRule rule;
        bool inside;
    };
    using CR = mg::CaseRule;
    std::vector<Row> rows = {
        {"folder itself", root, root, CR::Exact, true},
        {"child", root / "a" / "b", root, CR::Exact, true},
        {"a/../x", root / "a" / ".." / "x", root, CR::Exact, true},
        {"a/../../outside/x", root / "a" / ".." / ".." / "outside" / "x", root, CR::Exact, false},
        {"./a", root / "." / "a", root, CR::Exact, true},
        {"../root/a", root / ".." / "root" / "a", root, CR::Exact, true},
        {"../rootx/a", root / ".." / "rootx" / "a", root, CR::Exact, false},
        {"prefix by characters", w / "rootx" / "a", root, CR::Exact, false},
        {"prefix by characters, insensitive", w / "rootx" / "a", root, CR::Insensitive, false},
        {"trailing separator on folder", root / "a", fs::path(mg::pathToUtf8(root) + "/"), CR::Exact, true},
        {"trailing separator on path", fs::path(mg::pathToUtf8(root / "a") + "/"), root, CR::Exact, true},
        {"parent of folder", w, root, CR::Exact, false},
        {"folder vs its child", root, root / "a", CR::Exact, false},
        {"sibling", w / "outside", root, CR::Exact, false},
        {"missing deep path", root / "new" / "deep" / "x.mid", root, CR::Exact, true},
        {"missing then climb", root / "new" / ".." / ".." / "outside", root, CR::Exact, false},
        {"missing climb deep", root / "n1" / "n2" / ".." / ".." / ".." / "x", root, CR::Exact, false},
        {"letter case, exact (missing)", w / "nx" / "alpha" / "x", w / "nx" / "Alpha", CR::Exact, false},
        {"letter case, insensitive (missing)", w / "nx" / "alpha" / "x", w / "nx" / "Alpha", CR::Insensitive, true},
        {"letter case, insensitive, other folder (missing)", w / "ny" / "alpha", w / "nx" / "Alpha", CR::Insensitive, false},
    };
    if (pf::kWindows) {
        rows.push_back({"backslash child (Windows)", fs::path(mg::pathToUtf8(root) + "\\a\\b"), root, CR::Exact, true});
        rows.push_back({"mixed separators climb (Windows)", fs::path(mg::pathToUtf8(root) + "/a\\..\\..\\outside\\x"), root,
                        CR::Exact, false});
        rows.push_back({"mixed separators stay (Windows)", fs::path(mg::pathToUtf8(root) + "/a\\b/..\\x"), root, CR::Exact,
                        true});
    }
    // An existing folder in another letter case: the file system decides (Windows resolves the stored spelling).
    const bool insensitiveFs = caseInsensitiveFs(w);
    note("case_insensitive_fs", insensitiveFs ? "yes" : "no");
    const fs::path upper = fs::path(mg::pathToUtf8(w) + "/ROOT/a");
    if (pf::kWindows) rows.push_back({"existing folder, other case (Windows)", upper, root, CR::Exact, true});
    else if (!insensitiveFs) rows.push_back({"existing folder, other case (case-sensitive fs)", upper, root, CR::Exact, false});
    else note("row_not_applicable", "existing folder, other case: case-insensitive non-Windows file system");

    // MG-1387: one file or two. Existing files: identity decides. Missing ones: the name, by the file system's own rule.
    expect((mg::caseRuleAt(w / "missing" / "x.wav") == CR::Insensitive) == insensitiveFs, "caseRuleAt agrees with a written probe");
    // Amendment 004: an empty folder, one whose entries have no letters, and one with a usable entry give the same answer.
    fs::create_directories(w / "12" / "34", ec);
    fs::create_directories(w / "empty", ec);
    for (const fs::path& f : {w / "empty" / "x.wav", w / "12" / "x.wav", w / "12" / "34" / "x.wav", root / "x.wav"})
        expect((mg::caseRuleAt(f) == CR::Insensitive) == insensitiveFs, "caseRuleAt in folder " + mg::pathToUtf8(f.parent_path().filename()));
    expect(mg::fullPathName(w / "empty" / ".." / "new.wav") == mg::fullPathName(w / "new.wav"), "full name without climbing parts");
    expect(!mg::fullPathName("not here.wav").empty(), "a missing relative name still has a full name");
    writeFile(w / "outside" / "song.mid", "lower");
    expect(mg::isSameFile(w / "outside" / "song.mid", root / ".." / "outside" / "song.mid"), "one existing file, two spellings");
    expect(mg::isSameFile(w / "outside" / "song.mid", w / "outside" / "SONG.mid") == insensitiveFs, "one existing file, other case");
    if (!insensitiveFs) {  // only here can both files exist
        writeFile(w / "outside" / "SONG.mid", "upper");
        expect(!mg::isSameFile(w / "outside" / "song.mid", w / "outside" / "SONG.mid"), "two existing files that differ in case only");
    }
    expect(mg::isSameFile(w / "new.wav", w / "." / "new.wav"), "one missing file, two spellings");
    expect(mg::isSameFile(w / "new.wav", w / "NEW.wav") == insensitiveFs, "missing names that differ in case only");
    expect(!mg::isSameFile(w / "new.wav", w / "new2.wav"), "two missing files");
    expect(!mg::isSameFile(w / "outside" / "song.mid", w / "new.wav"), "an existing and a missing file");
    fs::create_hard_link(w / "outside" / "song.mid", w / "outside" / "second.mid", ec);
    if (!ec) expect(mg::isSameFile(w / "outside" / "song.mid", w / "outside" / "second.mid"), "a hard link is the same file");
    else note("row_not_applicable", "hard link refused by the system");

    // Relative forms against the current folder (this process only).
    const fs::path before = fs::current_path(ec);
    fs::current_path(w, ec);
    if (!ec) {
        rows.push_back({"relative child", fs::path("root") / "a", root, CR::Exact, true});
        rows.push_back({"relative climb", fs::path("root") / ".." / "outside", root, CR::Exact, false});
        rows.push_back({"relative folder", fs::path("root") / "a", fs::path("root"), CR::Exact, true});
    }
    int checked = 0;
    for (const auto& r : rows) {
        const bool got = mg::isInsideDir(r.path, r.dir, r.rule);
        expect(got == r.inside, "containment row '" + r.label + "': expected " + (r.inside ? "inside" : "outside") +
                                    ", got " + (got ? "inside" : "outside"));
        ++checked;
    }
    fs::current_path(before, ec);
    count("rows", checked);
    expect(checked >= 20, "at least 20 containment rows");
    cleanupOnSuccess(w);
}

// ---- US1: links -----------------------------------------------------------------------------------------------------
void pathsLinks() {
    const fs::path w = workRoot("paths_links");
    std::error_code ec;
    fs::create_directories(w / "root" / "a", ec);
    fs::create_directories(w / "outside", ec);
    const fs::path root = w / "root";
    if (const auto err = tryLink(w / "outside", root / "escape", true); !err.empty()) {
        skip("symbolic link creation refused by the system: " + err);
        return;
    }
    int rows = 0;
    expect(!mg::isInsideDir(root / "escape" / "song.mid", root, mg::CaseRule::Exact), "link to an outside folder is outside");
    expect(!mg::isInsideDir(root / "escape", root, mg::CaseRule::Exact), "the outside link itself resolves outside");
    ++rows;
    if (const auto err = tryLink(root / "a", root / "inner", true); err.empty()) {
        expect(mg::isInsideDir(root / "inner" / "x.mid", root, mg::CaseRule::Exact), "link to an inside folder is inside");
        ++rows;
    } else {
        expect(false, "second link refused after the first succeeded: " + err);
    }
    // Chain: c1 -> c2 -> outside.
    if (tryLink(w / "outside", root / "c2", true).empty() && tryLink(root / "c2", root / "c1", true).empty()) {
        expect(!mg::isInsideDir(root / "c1" / "x.mid", root, mg::CaseRule::Exact), "a chain of two links ending outside is outside");
        ++rows;
    } else {
        expect(false, "chain links refused after the first succeeded");
    }
    // Dangling: dead -> <w>/missing (outside the folder, target absent). The rule must not crash; an "inside" answer
    // is a finding: a write through the link lands outside once the target exists.
    if (tryLink(w / "missing", root / "dead", true).empty()) {
        const bool in = mg::isInsideDir(root / "dead" / "x.mid", root, mg::CaseRule::Exact);
        note("dangling_link", in ? "inside" : "outside");
        // MG-1093b FR-007: a path through a dangling link is outside (MG-1093 finding 1).
        expect(!in, "a path through a dangling folder link is judged outside");
        if (in) finding("containment", "root/dead/x.mid (dead -> ../missing)", "inside: a dangling link to an outside folder is not resolved");
        expect(!mg::isInsideDir(root / "dead" / "x.mid", root, mg::CaseRule::Insensitive), "dangling link outside in the case-insensitive mode too");
        ++rows;
        // The atomic writer must not create the missing target folder through the link.
        const auto s = pf::saveAtomic(root / "dead" / "x.mid", "x");
        expect(!s.ok(), "writing through a dangling folder link fails");
        expect(!fs::exists(w / "missing", ec), "the missing link target was not created");
    } else {
        expect(false, "dangling link refused after the first succeeded");
    }
    count("link_rows", rows);
    count("findings", g_findings);
    cleanupOnSuccess(w);
}

// ---- US2: allowed root, no parent scan ------------------------------------------------------------------------------
void pathsRoot() {
    const fs::path w = workRoot("paths_root");
    std::error_code ec;
    const fs::path root = w / "root";
    fs::create_directories(root, ec);
    fs::create_directories(w / "outside", ec);
    const std::string text = mglText();
    writeFile(root / "song.mgl", text);
    writeFile(w / "above.mgl", text);
    writeFile(w / "outside" / "far.mgl", text);
    std::string linkErr = tryLink(w / "outside", root / "linkdir", true);
    if (linkErr.empty()) linkErr = tryLink(w / "outside" / "far.mgl", root / "linkfile.mgl", false);

    auto listNames = [&](const fs::path& r) -> std::set<std::string> {
        mg::mcp::WorkspaceConfig cfg;
        cfg.roots = {r};
        auto ws = mg::mcp::WorkspaceSessions::create(cfg);
        if (!ws.ok()) {
            expect(false, "workspace over " + mg::pathToUtf8(r) + " refused: " + ws.error().code);
            return {};
        }
        auto sessions = std::move(ws).take();
        auto sid = sessions->openSession();
        if (!sid.ok()) {
            expect(false, "openSession: " + sid.error().code);
            return {};
        }
        auto listed = sessions->listProjects(sid.value());
        if (!listed.ok()) {
            expect(false, "listProjects: " + listed.error().code);
            return {};
        }
        std::set<std::string> names;
        for (const auto* e : listed.value()) names.insert(e->name);
        return names;
    };
    const auto names = listNames(root);
    for (const auto& n : names) note("listed", n);
    expect(names == std::set<std::string>{"song.mgl"}, "exactly the in-root project is listed");
    expect(listNames(fs::path(mg::pathToUtf8(root) + "/../root")) == names, "a root spelled with .. lists the same projects");

    auto refused = [&](const fs::path& r, const std::string& label) {
        mg::mcp::WorkspaceConfig cfg;
        cfg.roots = {r};
        auto ws = mg::mcp::WorkspaceSessions::create(cfg);
        expect(!ws.ok() && ws.error().code == "mcp.workspace.bad_root", label + " root is refused with mcp.workspace.bad_root");
    };
    refused(fs::path("root"), "relative");
    refused(fs::path("\\\\nohost.invalid\\share"), "network (UNC)");
    refused(w.root_path(), "whole drive");
    refused(w / "missing", "missing");

    count("listed", static_cast<long long>(names.size()));
    if (!linkErr.empty()) {
        skip("link rows not run, symbolic link creation refused by the system: " + linkErr);
        return;
    }
    count("link_entries", 2);
    cleanupOnSuccess(w);
}

// ---- US3: device names ----------------------------------------------------------------------------------------------
void pathsDeviceNames() {
    const fs::path w = workRoot("paths_device_names");  // nothing is created: names only pass through the rules
    struct Row {
        std::string name;
        bool documentedExport;
        bool documentedImport;
    };
    std::vector<Row> rows;
    std::vector<std::string> bases = {"CON", "PRN", "AUX", "NUL"};
    for (int d = 1; d <= 9; ++d) {
        bases.push_back("COM" + std::to_string(d));
        bases.push_back("LPT" + std::to_string(d));
    }
    for (const auto& b : bases) {
        std::string lower, mixed;
        for (std::size_t i = 0; i < b.size(); ++i) {
            const char c = b[i];
            const char lo = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
            lower += lo;
            mixed += i == 0 ? c : lo;
        }
        rows.push_back({b, true, true});
        rows.push_back({lower + ".mid", true, true});
        rows.push_back({mixed + ".tar.mid", true, true});
    }
    // The import rule also documents components ending in a dot or a space.
    rows.push_back({"song.", false, true});
    rows.push_back({"song ", false, true});
    rows.push_back({"CON.", false, true});
    // Neither rule documents these.
    for (const std::string n : {"CONIN$", "CONOUT$", "conin$.mid", "COM0", "LPT0.mid", "CON .mid", "nul .txt",
                                "COM\xC2\xB9", "LPT\xC2\xB2.mid", "com\xC2\xB3", "AUX..mid", "CLOCK$"})
        rows.push_back({n, false, false});

    int documented = 0;
    for (const auto& r : rows) {
        const std::string out = mg::exporter::safeFileName(r.name);
        const auto imp = mg::ws::validateArchiveEntryName(r.name);
        const bool importRefused = !imp.ok() && imp.error().code == "ws.archive.path";
        // MG-1093b FR-001..FR-003 (findings 3 and 4): the export result is never a device name, and a device name (or a
        // component ending in a dot or space) is refused by the import rule; CLOCK$ and AUX..mid's export stay ordinary.
        expect(!deviceBaseFull(out) && out.find_first_of("\\/:*?\"<>|") == std::string::npos,
               "export rule makes '" + escapeAscii(r.name) + "' safe (got '" + escapeAscii(out) + "')");
        const bool mustRefuse = deviceBaseFull(r.name) || r.name.back() == '.' || r.name.back() == ' ';
        expect(importRefused == mustRefuse, "import rule " + std::string(mustRefuse ? "refuses" : "accepts") + " '" + escapeAscii(r.name) + "'");
        documented += 2;
        if (!r.documentedExport) note("export", escapeAscii(r.name) + " -> " + escapeAscii(out));
        // The two rules must agree: an exported name has to be importable.
        const auto back = mg::ws::validateArchiveEntryName(out);
        expect(back.ok(), "export result '" + escapeAscii(out) + "' of '" + escapeAscii(r.name) + "' imports again");
        if (!back.ok()) finding("shared_rule", r.name, "export gives '" + escapeAscii(out) + "' which the import rule refuses");
    }
    count("rows", static_cast<long long>(rows.size()));
    count("documented_checks", documented);
    count("findings", g_findings);
    cleanupOnSuccess(w);
}

// ---- US4: Unicode names ---------------------------------------------------------------------------------------------
namespace {
const std::vector<std::pair<std::string, std::string>>& unicodeNames() {
    static const std::vector<std::pair<std::string, std::string>> names = {
        {"nfc", "caf\xC3\xA9"},
        {"nfd", "cafe\xCC\x81"},
        {"cjk", "\xE9\x9F\xB3\xE6\xA5\xBD"},
        {"cyrillic", "\xD0\xBF\xD0\xB5\xD1\x81\xD0\xBD\xD1\x8F"},
        {"emoji", "song\xF0\x9F\x8E\xB5"},
        {"rlm", "\xE2\x80\x8Fsong"},
        {"hangul_jamo", "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB"},
        {"devanagari", "\xE0\xA4\x97\xE0\xA5\x80\xE0\xA4\xA4"},
        {"hebrew", "\xD7\xA9\xD7\x99\xD7\xA8"},
    };
    return names;
}
}  // namespace

void pathsUnicode() {
    const fs::path w = workRoot("paths_unicode");
    std::error_code ec;
    const fs::path u = w / "u", uroot = w / "uroot";
    fs::create_directories(u, ec);
    fs::create_directories(uroot, ec);
    int roundTrips = 0;
    for (const auto& [label, name] : unicodeNames()) {
        const fs::path p = u / mg::pathFromUtf8(name + ".mid");
        const std::string content = "content of " + label + " " + name;
        const auto s = pf::saveAtomic(p, content);
        expect(s.ok(), label + ": saved through the atomic writer");
        const auto r = pf::readLimited(p, 1 << 20);
        expect(r.ok() && r.value() == content, label + ": read back byte for byte by the saved name");
        if (s.ok() && r.ok() && r.value() == content) ++roundTrips;
        writeFile(uroot / mg::pathFromUtf8(name + ".mgl"), mglText());
    }
    // Folder listing: every saved name is stored as given (Windows of record); elsewhere a normalizing file system is
    // reported, not failed.
    const auto stored = listing(u);
    for (const auto& [label, name] : unicodeNames()) {
        const bool found = std::find(stored.begin(), stored.end(), name + ".mid") != stored.end();
        if (!found) {
            if (pf::kWindows) expect(false, label + ": listed under the saved name");
            else note("stored_name_differs", label);
        }
    }
    // Project save and load under two of the names.
    for (const std::string& name : {unicodeNames()[2].second, unicodeNames()[4].second}) {
        const fs::path p = u / mg::pathFromUtf8(name + ".mgproj");
        const auto song = revisionSong(7);
        expect(mg::saveProject(mg::pathToUtf8(p), song).ok(), escapeAscii(name) + ": project saved");
        const auto back = mg::loadProject(mg::pathToUtf8(p));
        expect(back.ok() && mg::projectText(back.value()) == mg::projectText(song), escapeAscii(name) + ": project loads unchanged");
    }
    // The MCP project listing returns every .mgl name byte for byte.
    mg::mcp::WorkspaceConfig cfg;
    cfg.roots = {uroot};
    auto ws = mg::mcp::WorkspaceSessions::create(cfg);
    expect(ws.ok(), "workspace over the Unicode folder");
    if (ws.ok()) {
        auto sessions = std::move(ws).take();
        auto sid = sessions->openSession();
        auto listed = sid.ok() ? sessions->listProjects(sid.value()) : decltype(sessions->listProjects("")){mg::Error{"x", "x"}};
        expect(listed.ok(), "MCP listing of the Unicode folder");
        if (listed.ok()) {
            std::set<std::string> got;
            for (const auto* e : listed.value()) got.insert(e->name);
            for (const auto& [label, name] : unicodeNames()) {
                const bool found = got.count(name + ".mgl") > 0;
                if (!found) {
                    if (pf::kWindows) expect(false, label + ": MCP listing names the project as saved");
                    else note("mcp_name_differs", label);
                }
            }
            count("mcp_listed", static_cast<long long>(got.size()));
        }
    }
    count("names", static_cast<long long>(unicodeNames().size()));
    count("round_trips", roundTrips);
    expect(roundTrips >= 8, "at least 8 Unicode names round-trip");
    cleanupOnSuccess(w);
}

void pathsUnicodeCut() {
    const fs::path w = workRoot("paths_unicode_cut");  // names only pass through the rule
    auto repeat = [](const std::string& s, int n) {
        std::string o;
        for (int i = 0; i < n; ++i) o += s;
        return o;
    };
    const std::vector<std::pair<std::string, std::string>> inputs = {
        {"2-byte x60", repeat("\xC3\xA9", 60)},
        {"2-byte x60 after 1 ASCII", "a" + repeat("\xC3\xA9", 60)},
        {"3-byte x50", repeat("\xE9\x9F\xB3", 50)},
        {"3-byte x40 after 2 ASCII", "ab" + repeat("\xE9\x9F\xB3", 40)},
        {"4-byte x40", repeat("\xF0\x9F\x8E\xB5", 40)},
        {"4-byte x40 after 3 ASCII", "abc" + repeat("\xF0\x9F\x8E\xB5", 40)},
        {"mixed", repeat("a\xC3\xA9\xE9\x9F\xB3\xF0\x9F\x8E\xB5", 12)},
    };
    int split = 0;
    for (const auto& [label, in] : inputs) {
        const std::string out = mg::exporter::safeFileName(in);
        note("cut", label + " in=" + std::to_string(in.size()) + " out=" + std::to_string(out.size()));
        expect(out.size() <= 100, label + ": result is at most 100 bytes");
        expect(isValidUtf8(out), label + ": result is valid UTF-8 (MG-1093b FR-004)");
        expect(mg::ws::validateArchiveEntryName(out).ok(), label + ": result imports again");
        if (!isValidUtf8(out)) {
            ++split;
            finding("unicode_cut", label, "cut@100 splits a UTF-8 sequence (result " + std::to_string(out.size()) +
                                              " bytes, last bytes " + escapeAscii(out.substr(out.size() > 3 ? out.size() - 3 : 0)) + ")");
        }
    }
    // MG-1093b acceptance (spec US2): exact cut points.
    expect(mg::exporter::safeFileName("a" + repeat("\xC3\xA9", 60)) == "a" + repeat("\xC3\xA9", 49), "a + 49 two-byte characters (99 bytes)");
    expect(mg::exporter::safeFileName("abc" + repeat("\xF0\x9F\x8E\xB5", 40)) == "abc" + repeat("\xF0\x9F\x8E\xB5", 24),
           "3 ASCII + 24 four-byte characters (99 bytes)");
    expect(mg::exporter::safeFileName(std::string(99, 'a') + " b") == std::string(99, 'a'), "a cut leaving a trailing space trims it");
    count("inputs", static_cast<long long>(inputs.size()));
    count("split", split);
    count("findings", g_findings);
    cleanupOnSuccess(w);
}

// ---- MG-1093b US1: export then import over every case input ----------------------------------------------------------
void pathsRoundTrip() {
    const fs::path w = workRoot("paths_round_trip");  // names only pass through the rules
    std::vector<std::string> names;
    std::vector<std::string> bases = {"CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$", "CLOCK$"};
    for (const char* p : {"COM", "LPT"}) {
        for (char d = '0'; d <= '9'; ++d) bases.push_back(std::string(p) + d);
        for (const char* sup : {"\xC2\xB9", "\xC2\xB2", "\xC2\xB3"}) bases.push_back(std::string(p) + sup);
    }
    for (const auto& b : bases) {
        std::string lower, mixed;
        for (std::size_t i = 0; i < b.size(); ++i) {
            const char c = b[i];
            const char lo = (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
            lower += lo;
            mixed += i == 0 ? c : lo;
        }
        for (const std::string& n : {b, lower + ".mid", mixed + ".tar.mid", b + " .mid", lower + "   .txt", b + "."}) names.push_back(n);
    }
    auto repeat = [](const std::string& s, int n) {
        std::string o;
        for (int i = 0; i < n; ++i) o += s;
        return o;
    };
    for (const std::string& n :
         {std::string(), std::string("song."), std::string("song "), std::string("AUX..mid"), std::string("a\x7f" "b"), std::string("x\xff\xfey"),
          std::string("\xC3"), std::string("caf\xC3\xA9\xE9"), repeat("\xC3\xA9", 60), "a" + repeat("\xC3\xA9", 60), repeat("\xE9\x9F\xB3", 50),
          "ab" + repeat("\xE9\x9F\xB3", 40), repeat("\xF0\x9F\x8E\xB5", 40), "abc" + repeat("\xF0\x9F\x8E\xB5", 40),
          repeat("a\xC3\xA9\xE9\x9F\xB3\xF0\x9F\x8E\xB5", 12), std::string(99, 'a') + " b", std::string(99, 'a') + ".b",
          "CON." + std::string(120, 'x'), std::string("../evil/..\\name:*?.mid"), std::string("  _CON_  ")})
        names.push_back(n);
    int accepted = 0;
    for (const auto& n : names) {
        const std::string out = mg::exporter::safeFileName(n);
        const auto back = mg::ws::validateArchiveEntryName(out);
        expect(back.ok(), "export of '" + escapeAscii(n) + "' -> '" + escapeAscii(out) + "' imports again" +
                              (back.ok() ? std::string() : ": " + back.error().message));
        expect(!deviceBaseFull(out), "export of '" + escapeAscii(n) + "' is not a device name");
        expect(isValidUtf8(out) && out.size() <= 101, "export of '" + escapeAscii(n) + "' is valid UTF-8 of at most 101 bytes");
        if (back.ok()) ++accepted;
    }
    expect(names.size() >= 150, "round trip covers at least 150 names");
    count("names", static_cast<long long>(names.size()));
    count("accepted", accepted);
    cleanupOnSuccess(w);
}

}  // namespace mgrel
