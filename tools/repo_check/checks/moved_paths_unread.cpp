// moved-paths-unread (CTest governance.r8_moved_paths_unread and governance.r8_moved_paths_unread_selftest, MG-1113,
// F43-B): files moved out of docs/ by a reader-migration wave keep their bytes and lose every old-path reader.
// For each row of each wave table:
// 1. `resource`, `relinked` and `extract` rows: the old path is gone, the new path exists and its sha256 equals new_sha256 (the
//    working copy may carry CRLF line ends, so the LF-normalized bytes also count); a `resource` row also needs
//    base_sha256 == new_sha256 (an unchanged move); a `relinked` row needs them to differ (only its own path or a
//    relative link was updated; the reviewer reads the diff). A `living` row is data that features keep editing (the
//    research register, whose rows name the record file that holds them now): its hashes record the move, and only the
//    old and new paths are checked.
// 2. No file under src, include, tools, tests, cmake, scripts or .github (or the root CMake files and .gitattributes)
//    names a moved old path. The wave tables and the moved files themselves are not searched.
// 3. `no-reader` rows (new path `-`) are not moved and are only listed for MG-1125.
// 4. `retired` rows (new path and new_sha256 `-`, MG-3459) are pages whose content stands in another place, named in the
//    fourth column: the page is gone and rule 2 holds for its path. One exemption (lead ruling, fix round 1, 2026-12-14):
//    a file whose exact current bytes (or their LF-normalized form, as in rule 1) match a sha256 pinned for its path in a
//    `*.frozen.json` contract may still name a retired page, because a frozen file cannot change (seam-metrics.frozen.json
//    pins src/analysis/metric_interval.cpp, whose comment names a page retired by MG-3459). Pins are read from every
//    object member of a frozen contract whose name is a repository path and whose value is a sha256. The exempted hit is
//    printed as an ALLOWED line; with one byte changed, or without a pin, the file is a defect as before.
//   mg_repo_check moved-paths-unread [--root DIR] [--table TSV]...
// Tables (default: every specs/1113-mg-1113-reader-migration-resource-moves/waves/W*.tsv): lines starting with '#' are
// comments; columns `old_path<TAB>new_path<TAB>kind<TAB>readers<TAB>base_sha256<TAB>new_sha256` (a `retired` row has the
// place of its content in the fourth column).
// Reads only; starts no process. Exit 0 no defects, 1 defects, 2 input error.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kWaveDir = "specs/1113-mg-1113-reader-migration-resource-moves/waves";
const std::vector<std::string> kSearchRoots = {"src/", "include/", "tools/", "tests/", "cmake/", "scripts/", ".github/"};
const std::set<std::string> kSearchFiles = {"CMakeLists.txt", "CMakePresets.json", ".gitattributes"};
constexpr std::size_t kMaxSearchBytes = 4u * 1024u * 1024u;

struct Row {
    std::string table;
    int line = 0;
    std::string oldPath, newPath, kind, baseSha, newSha;
};

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

bool isSha(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

bool readTable(const fs::path& p, const std::string& name, std::vector<Row>* rows, std::string* error) {
    const auto text = readText(p);
    if (!text) {
        *error = "cannot read " + name;
        return false;
    }
    int n = 0;
    for (const auto& raw : splitLines(*text)) {
        ++n;
        if (raw.empty() || raw[0] == '#') continue;
        std::vector<std::string> c;
        std::size_t start = 0;
        for (std::size_t i = 0; i <= raw.size(); ++i)
            if (i == raw.size() || raw[i] == '\t') {
                c.push_back(raw.substr(start, i - start));
                start = i + 1;
            }
        const bool ok = c.size() == 6 && !c[0].empty() &&
                        ((c[2] == "no-reader" && c[1] == "-") ||
                         (c[2] == "retired" && c[1] == "-" && !c[3].empty() && isSha(c[4]) && c[5] == "-") ||
                         ((c[2] == "resource" || c[2] == "relinked" || c[2] == "living" || c[2] == "extract") && !c[1].empty() && c[1] != "-" && !c[3].empty() &&
                          isSha(c[4]) && isSha(c[5])));
        if (!ok) {
            *error = name + ":" + std::to_string(n) +
                     ": bad row (old_path, new_path, resource|relinked|living|extract|retired|no-reader, readers, base_sha256, new_sha256)";
            return false;
        }
        rows->push_back({name, n, c[0], c[1], c[2], c[4], c[5]});
    }
    return true;
}

// Path -> sha256 values pinned by the *.frozen.json contracts of the tree (rule 4 exemption).
void collectPins(const mg::Json& j, std::map<std::string, std::set<std::string>>* pins) {
    if (j.isObject()) {
        for (const auto& [k, v] : j.asObject()) {
            if (v.isString() && isSha(v.asString()) && k.find('/') != std::string::npos) (*pins)[k].insert(v.asString());
            collectPins(v, pins);
        }
    } else if (j.isArray()) {
        for (const auto& v : j.asArray()) collectPins(v, pins);
    }
}

std::string lfOnly(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) out.push_back(s[i]);
    return out;
}

int run(const Context& ctx) {
    std::vector<std::string> tables = optionValues(ctx, "--table");
    const std::vector<std::string> files = listFiles(ctx.root, ctx.files);
    if (tables.empty()) {
        const std::string prefix = std::string(kWaveDir) + "/W";
        for (const auto& f : files)
            if (startsWith(f, prefix) && f.size() > 4 && f.substr(f.size() - 4) == ".tsv") tables.push_back(f);
        if (tables.empty()) {
            std::cerr << "error: no wave table under " << kWaveDir << "\n";
            return kExitError;
        }
    }
    std::vector<Row> rows;
    std::set<std::string> tableNames;
    for (const auto& t : tables) {
        const fs::path p = fs::path(pathFromUtf8(t)).is_absolute() ? pathFromUtf8(t) : ctx.root / pathFromUtf8(t);
        const std::string name = relPosix(ctx.root, p);
        tableNames.insert(name);
        std::string error;
        if (!readTable(p, name, &rows, &error)) {
            std::cerr << "error: " << error << "\n";
            return kExitError;
        }
    }
    Reporter rep;
    const std::set<std::string> present(files.begin(), files.end());
    std::vector<const Row*> moved;
    std::vector<const Row*> gone;  // paths no file may name: moved and retired rows
    std::set<std::string> newPaths;
    int noReader = 0;
    for (const auto& r : rows) {
        if (r.kind == "no-reader") {
            ++noReader;
            continue;
        }
        gone.push_back(&r);
        if (r.kind == "retired") {
            if (present.count(r.oldPath)) rep.defect(r.oldPath, 0, "retired page is back in the tree (" + r.table + ":" + std::to_string(r.line) + ")");
            continue;
        }
        moved.push_back(&r);
        newPaths.insert(r.newPath);
        const std::string where = r.table + ":" + std::to_string(r.line);
        if (present.count(r.oldPath)) rep.defect(r.oldPath, 0, "moved path still in the tree (" + where + ")");
        if (!present.count(r.newPath)) {
            rep.defect(r.newPath, 0, "new path of " + r.oldPath + " is missing (" + where + ")");
            continue;
        }
        if (r.kind == "resource" && r.baseSha != r.newSha)
            rep.defect(r.newPath, 0, "resource row changes bytes (base_sha256 != new_sha256, " + where + ")");
        if (r.kind == "relinked" && r.baseSha == r.newSha)
            rep.defect(r.newPath, 0, "relinked row with unchanged bytes is a resource row (" + where + ")");
        if (r.kind == "living") continue;
        const auto bytes = readText(ctx.root / pathFromUtf8(r.newPath));
        if (!bytes || (mg::sha256Hex(*bytes) != r.newSha && mg::sha256Hex(lfOnly(*bytes)) != r.newSha))
            rep.defect(r.newPath, 0, "sha256 differs from new_sha256 (" + where + ")");
    }
    std::map<std::string, std::set<std::string>> frozenPins;
    for (const auto& f : files) {
        if (f.size() < 12 || f.substr(f.size() - 12) != ".frozen.json") continue;
        std::string error;
        const auto j = readJson(ctx.root / pathFromUtf8(f), &error);
        if (!j) {
            std::cerr << "error: " << error << "\n";
            return kExitError;
        }
        collectPins(*j, &frozenPins);
    }
    // Cheap pre-filter: a file is searched row by row only when it names an old path's parent folder.
    std::set<std::string> parents;
    for (const Row* r : gone) parents.insert(r->oldPath.substr(0, r->oldPath.rfind('/') + 1));
    for (const auto& f : files) {
        bool searched = kSearchFiles.count(f) > 0;
        for (const auto& root : kSearchRoots) searched = searched || startsWith(f, root);
        if (!searched || tableNames.count(f) || newPaths.count(f)) continue;
        std::error_code ec;
        const auto size = fs::file_size(ctx.root / pathFromUtf8(f), ec);
        if (ec || size > kMaxSearchBytes) continue;
        const auto text = readText(ctx.root / pathFromUtf8(f));
        if (!text) continue;
        bool maybe = false;
        for (const auto& parent : parents) maybe = maybe || text->find(parent) != std::string::npos;
        if (!maybe) continue;
        const auto pin = frozenPins.find(f);
        const bool frozen = pin != frozenPins.end() &&
                            (pin->second.count(mg::sha256Hex(*text)) > 0 || pin->second.count(mg::sha256Hex(lfOnly(*text))) > 0);
        for (const Row* r : gone) {
            const std::size_t at = text->find(r->oldPath);
            if (at == std::string::npos) continue;
            const int line = 1 + static_cast<int>(std::count(text->begin(), text->begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            if (frozen && r->kind == "retired") {
                std::cout << "ALLOWED " << f << ":" << line << " names the retired page " << r->oldPath
                          << " (bytes pinned by a *.frozen.json contract)\n";
                continue;
            }
            rep.defect(f, line, r->kind == "retired" ? "names the retired page " + r->oldPath
                                                     : "names the moved path " + r->oldPath + " (now " + r->newPath + ")");
        }
    }
    std::cout << "moved-paths-unread: " << tables.size() << " wave tables, " << moved.size() << " moved rows, " << noReader
              << " no-reader rows, " << rep.count() << " defects (" << gone.size() - moved.size() << " retired pages)\n";
    return rep.finish();
}

// ---- self-test on planted roots ----

Outcome runOn(const TempTree& t) {
    Context k;
    k.root = t.root();
    return runCaptured(&run, k);
}

const std::string kData = "{\"id\": \"S1\"}\n";

void plantClean(const TempTree& t) {
    const std::string sha = mg::sha256Hex(kData);
    t.write(std::string(kWaveDir) + "/W1.tsv",
            "# base 0000 wave W1\n"
            "docs/lab/reg/S1.json\ttools/x/data/S1.json\tresource\ttools/x/reader.cpp\t" + sha + "\t" + sha + "\n"
            "docs/lab/orphan.json\t-\tno-reader\t\t\t\n");
    t.write("tools/x/data/S1.json", kData);
    t.write("docs/lab/orphan.json", "{}\n");
    t.write("tools/x/reader.cpp", "const char* kReg = \"tools/x/data\";\n");
}

void selfTest(Cases& c, const Context&) {
    {
        TempTree t("moved_unread_clean");
        plantClean(t);
        const Outcome o = runOn(t);
        c.expect("clean-passes", o.exit == kExitOk && o.contains("1 wave tables, 1 moved rows, 1 no-reader rows, 0 defects"));
    }
    {
        TempTree t("moved_unread_old");
        plantClean(t);
        t.write("docs/lab/reg/S1.json", kData);
        c.expect("old-path-present-fails", runOn(t).contains("DEFECT docs/lab/reg/S1.json:0 moved path still in the tree"));
    }
    {
        TempTree t("moved_unread_missing");
        plantClean(t);
        t.remove("tools/x/data/S1.json");
        c.expect("new-path-missing-fails", runOn(t).contains("DEFECT tools/x/data/S1.json:0 new path of docs/lab/reg/S1.json is missing"));
    }
    {
        TempTree t("moved_unread_bytes");
        plantClean(t);
        t.write("tools/x/data/S1.json", "{\"id\": \"S2\"}\n");
        c.expect("changed-bytes-fail", runOn(t).contains("DEFECT tools/x/data/S1.json:0 sha256 differs from new_sha256"));
    }
    {
        TempTree t("moved_unread_crlf");
        plantClean(t);
        t.write("tools/x/data/S1.json", "{\"id\": \"S1\"}\r\n");
        c.expect("crlf-working-copy-passes", runOn(t).exit == kExitOk);
    }
    {
        TempTree t("moved_unread_reader");
        plantClean(t);
        t.write("tests/a/check.cmake", "# header\nfile(READ \"${ROOT}/docs/lab/reg/S1.json\" x)\n");
        t.write("docs/notes.md", "Prose names docs/lab/reg/S1.json.\n");
        const Outcome o = runOn(t);
        c.expect("old-path-reader-fails", o.exit == kExitDefects && o.contains("DEFECT tests/a/check.cmake:2 names the moved path docs/lab/reg/S1.json"));
        c.expect("docs-mentions-not-readers", !o.contains("docs/notes.md"));
    }
    {
        TempTree t("moved_unread_relinked");
        plantClean(t);
        const std::string base = mg::sha256Hex("link to the old path\n"), now = mg::sha256Hex(kData);
        const auto table = [&](const std::string& kind, const std::string& from) {
            t.write(std::string(kWaveDir) + "/W1.tsv", "docs/lab/reg/S1.json\ttools/x/data/S1.json\t" + kind +
                                                           "\ttools/x/reader.cpp\t" + from + "\t" + now + "\n");
        };
        table("relinked", base);
        c.expect("relinked-row-passes", runOn(t).exit == kExitOk);
        table("resource", base);
        c.expect("changed-resource-row-fails", runOn(t).contains("resource row changes bytes"));
        table("relinked", now);
        c.expect("unchanged-relinked-row-fails", runOn(t).contains("relinked row with unchanged bytes"));
        table("living", base);
        t.write("tools/x/data/S1.json", "edited later\n");
        c.expect("edited-living-row-passes", runOn(t).exit == kExitOk);
        t.write("docs/lab/reg/S1.json", "back again\n");
        c.expect("living-row-old-path-fails", runOn(t).contains("moved path still in the tree"));
    }
    {
        TempTree t("moved_unread_retired");
        plantClean(t);
        const std::string sha = mg::sha256Hex("# Note\n");
        const std::string page = "docs/lab/notes/zoom.md";
        t.write(std::string(kWaveDir) + "/W2.tsv", page + "\t-\tretired\tspecs/435-zoom/research.md\t" + sha + "\t-\n");
        const Outcome clean = runOn(t);
        c.expect("retired-page-passes", clean.exit == kExitOk && clean.contains("0 defects (1 retired pages)"));
        t.write("docs/other.md", "Prose names " + page + ".\n");
        c.expect("docs-may-name-a-retired-page", runOn(t).exit == kExitOk);
        t.write("src/gui/zoom.cpp", "// rules\n// see " + page + "\n");
        const Outcome named = runOn(t);
        c.expect("program-names-retired-page-fails",
                 named.exit == kExitDefects && named.contains("DEFECT src/gui/zoom.cpp:2 names the retired page " + page));
        // Rule 4 exemption: a file whose exact bytes are pinned by a *.frozen.json contract may name the page.
        const std::string frozenText = "// rules\n// see " + page + "\n";
        const std::string contract = "docs/lab/contracts/zoom.frozen.json";
        t.write(contract, "{\"schema\": \"x\", \"deviations\": [{\"code\": {\"src/gui/zoom.cpp\": \"" +
                              mg::sha256Hex(frozenText) + "\"}}]}\n");
        const Outcome pinned = runOn(t);
        c.expect("frozen-pinned-file-may-name-retired-page",
                 pinned.exit == kExitOk && pinned.contains("ALLOWED src/gui/zoom.cpp:2 names the retired page " + page));
        t.write("src/gui/zoom.cpp", "// rules!\n// see " + page + "\n");
        const Outcome changed = runOn(t);
        c.expect("frozen-file-with-one-byte-changed-fails",
                 changed.exit == kExitDefects && changed.contains("DEFECT src/gui/zoom.cpp:2 names the retired page " + page));
        t.write("src/gui/other.cpp", frozenText);
        const Outcome unpinned = runOn(t);
        c.expect("unpinned-file-with-pinned-bytes-fails",
                 unpinned.contains("DEFECT src/gui/other.cpp:2 names the retired page " + page));
        t.remove("src/gui/other.cpp");
        t.remove(contract);
        t.remove("src/gui/zoom.cpp");
        t.write(page, "# Note\n");
        const Outcome back = runOn(t);
        c.expect("retired-page-back-fails",
                 back.exit == kExitDefects && back.contains("DEFECT " + page + ":0 retired page is back in the tree"));
        t.remove(page);
        t.write(std::string(kWaveDir) + "/W2.tsv", page + "\t-\tretired\t\t" + sha + "\t-\n");
        c.expect("retired-row-without-place-is-input-error", runOn(t).exit == kExitError);
        t.write(std::string(kWaveDir) + "/W2.tsv", page + "\t-\tretired\tspecs/435-zoom/research.md\t-\t-\n");
        c.expect("retired-row-without-hash-is-input-error", runOn(t).exit == kExitError);
    }
    {
        TempTree t("moved_unread_bad");
        t.write(std::string(kWaveDir) + "/W1.tsv", "docs/a.json\ttools/a.json\tresource\t\tx\ty\n");
        c.expect("bad-row-is-input-error", runOn(t).exit == kExitError);
        t.remove(std::string(kWaveDir) + "/W1.tsv");
        c.expect("no-table-is-input-error", runOn(t).exit == kExitError);
    }
}

}  // namespace

MG_REPO_CHECK(moved_paths_unread, "moved-paths-unread",
              "MG-1113: files moved by a reader-migration wave keep their bytes and no reader names the old path",
              run, selfTest);

}  // namespace mg::repo_check
