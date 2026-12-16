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
//    fourth column: the page is gone and rule 2 holds for its path. Every occurrence of a gone path in a file is a
//    defect, not only the first. One exception (Codex final gate ruling (a), steer 86737a5ac and 23e3b23de): the
//    comment on line 4 of src/analysis/metric_interval.cpp, a seam-frozen measure source, may name the retired page of
//    the W2.tsv row whose base_sha256 is kExceptionRowSha (matched by value, so a reordered table still matches). It is
//    allowed only when the line is a `//` comment and the file's bytes, CR removed, equal the effective pin of
//    seam-metrics.frozen.json for that path: the code map of the last deviation that has one, and only when that
//    deviation also carries fixture_reports_sha256 (as tests/r6/seams/seam_contract_frozen.cmake reads it). A missing,
//    invalid or different pin allows nothing; any other occurrence in the file is a defect. The allowed hit prints one
//    ALLOWED line (source:line, retired path, contract, effective digest, reason).
//   mg_repo_check moved-paths-unread [--root DIR] [--table TSV]...
// Tables (default: every specs/1113-mg-1113-reader-migration-resource-moves/waves/W*.tsv): lines starting with '#' are
// comments; columns `old_path<TAB>new_path<TAB>kind<TAB>readers<TAB>base_sha256<TAB>new_sha256` (a `retired` row has the
// place of its content in the fourth column).
// Reads only; starts no process. Exit 0 no defects, 1 defects, 2 input error.
#include <algorithm>
#include <iostream>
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

// The one rule-4 exception (see the header).
constexpr const char* kExceptionSource = "src/analysis/metric_interval.cpp";
constexpr int kExceptionLine = 4;
constexpr const char* kExceptionTable = "specs/1113-mg-1113-reader-migration-resource-moves/waves/W2.tsv";
constexpr const char* kExceptionRowSha = "7509ef84b15d4607065bc497050aaf1105b276164a5cc2c0c85c86246f88a1a4";
constexpr const char* kExceptionContract = "docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json";
constexpr const char* kExceptionReason =
    "seam-frozen measure source (MG-756 seam contract): its comment keeps the page name it had at the freeze";

// The effective pin of `rel` in the frozen seam contract: the code map of the last deviation that has one, and only
// when that deviation carries a fixture_reports_sha256; "" when there is none or it is not a sha256.
std::string effectivePin(const fs::path& root, const std::string& rel) {
    std::string error;
    const auto j = readJson(root / pathFromUtf8(kExceptionContract), &error);
    if (!j || !j->isObject() || !(*j)["deviations"].isArray()) return "";
    const mg::Json* last = nullptr;
    for (const auto& d : (*j)["deviations"].asArray())
        if (d.isObject() && d.contains("code")) last = &d; // any `code` key, as accepted_code in seam_contract_frozen.cmake
    if (!last) return "";
    const mg::Json& fx = (*last)["fixture_reports_sha256"];
    if (!fx.isString() || !isSha(fx.asString())) return "";
    if (!(*last)["code"].isObject()) return ""; // a non-object code map grants nothing
    const mg::Json& pin = (*last)["code"][rel];
    return pin.isString() && isSha(pin.asString()) ? pin.asString() : "";
}

std::string withoutCr(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char ch : s)
        if (ch != '\r') out.push_back(ch);
    return out;
}

std::string lineText(const std::string& text, std::size_t at) {
    const auto b = text.rfind('\n', at);
    const std::size_t start = b == std::string::npos ? 0 : b + 1;
    const auto e = text.find('\n', at);
    return text.substr(start, (e == std::string::npos ? text.size() : e) - start);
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
    // The excepted retired path: the W2.tsv retired row with the recorded base_sha256 (none when it is not there).
    std::string exceptionPath;
    for (const auto& r : rows)
        if (r.kind == "retired" && r.table == kExceptionTable && r.baseSha == kExceptionRowSha) exceptionPath = r.oldPath;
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
        std::string pin;  // the effective digest when this file's bytes equal it, else ""
        bool excepted = false;  // the exception covers one occurrence only
        if (f == kExceptionSource && !exceptionPath.empty()) {
            const std::string want = effectivePin(ctx.root, f);
            if (!want.empty() && mg::sha256Hex(withoutCr(*text)) == want) pin = want;
        }
        for (const Row* r : gone) {
            for (std::size_t at = text->find(r->oldPath); at != std::string::npos; at = text->find(r->oldPath, at + 1)) {
                const int line =
                    1 + static_cast<int>(std::count(text->begin(), text->begin() + static_cast<std::ptrdiff_t>(at), '\n'));
                if (!excepted && !pin.empty() && r->kind == "retired" && r->oldPath == exceptionPath && line == kExceptionLine) {
                    std::string l = lineText(*text, at);
                    l.erase(0, l.find_first_not_of(" \t"));
                    if (startsWith(l, "//")) {
                        std::cout << "ALLOWED " << f << ":" << line << " names the retired page " << r->oldPath << " (contract "
                                  << kExceptionContract << ", effective sha256 " << pin << ", reason: " << kExceptionReason
                                  << ")\n";
                        excepted = true;
                        continue;
                    }
                }
                rep.defect(f, line, r->kind == "retired" ? "names the retired page " + r->oldPath
                                                         : "names the moved path " + r->oldPath + " (now " + r->newPath + ")");
            }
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
        // The one rule-4 exception: line 4 of the seam-frozen source, pinned by the effective seam contract pin.
        TempTree t("moved_unread_frozen");
        plantClean(t);
        const std::string page = "docs/lab/notes/families.md";
        const std::string row = page + "\t-\tretired\tdocs/lab/notes/studies.md\t" + kExceptionRowSha + "\t-\n";
        t.write(kExceptionTable, "docs/lab/notes/other.md\t-\tretired\tdocs/lab/notes/studies.md\t" + mg::sha256Hex("o\n") +
                                     "\t-\n" + row);  // the row is not the first: it is matched by its hash
        const std::string src = kExceptionSource;
        const std::string body = "// one\n// two\n// three\n// see " + page + "\nint x = 0;\n";
        const std::string fx = mg::sha256Hex("fixture reports");
        const auto deviation = [&](const std::string& text, bool withFixture) {
            return "{\"code\": {\"" + src + "\": \"" + mg::sha256Hex(text) + "\"}" +
                   (withFixture ? ", \"fixture_reports_sha256\": \"" + fx + "\"" : std::string()) + "}";
        };
        const auto contract = [&](const std::string& deviations) {
            t.write(kExceptionContract, "{\"schema\": \"x\", \"deviations\": [{\"reason\": \"no code map\"}, " + deviations + "]}\n");
        };
        const std::string allowed = "ALLOWED " + src + ":4 names the retired page " + page + " (contract " + kExceptionContract +
                                    ", effective sha256 " + mg::sha256Hex(body) + ", reason: ";
        const std::string defect4 = "DEFECT " + src + ":4 names the retired page " + page;
        t.write(src, body);
        contract(deviation(body, true));
        const Outcome exact = runOn(t);
        c.expect("frozen-exception-exact-match-passes", exact.exit == kExitOk && exact.contains(allowed) &&
                                                            exact.contains("0 defects"));
        t.write(src, "// one\r\n// two\r\n// three\r\n// see " + page + "\r\nint x = 0;\r\n");
        c.expect("frozen-exception-crlf-working-copy-passes", runOn(t).exit == kExitOk);
        t.write(src, body + "\n");
        const Outcome changed = runOn(t);
        c.expect("frozen-exception-changed-bytes-fail", changed.exit == kExitDefects && changed.contains(defect4) &&
                                                             !changed.contains("ALLOWED"));
        t.write(src, body);
        t.write("src/analysis/metric_pitch.cpp", body);
        const Outcome copy = runOn(t);
        c.expect("frozen-exception-unpinned-copy-fails",
                 copy.exit == kExitDefects && copy.contains("DEFECT src/analysis/metric_pitch.cpp:4 names the retired page " + page) &&
                     copy.contains(allowed));
        t.remove("src/analysis/metric_pitch.cpp");
        contract(deviation(body, true) + ", " + deviation("newer measure code\n", true));
        c.expect("frozen-exception-stale-pin-fails", runOn(t).contains(defect4));
        contract(deviation(body, true) + ", {\"code\": null, \"fixture_reports_sha256\": \"" + fx + "\"}");
        const Outcome nullCode = runOn(t);
        c.expect("frozen-exception-later-null-code-grants-nothing",
                 nullCode.exit == kExitDefects && nullCode.contains(defect4) && !nullCode.contains("ALLOWED"));
        contract(deviation(body, false));
        c.expect("frozen-exception-pin-without-fixture-hash-fails", runOn(t).contains(defect4));
        t.remove(kExceptionContract);
        t.write("docs/lab/contracts/other.frozen.json", "{\"deviations\": [" + deviation(body, true) + "]}\n");
        const Outcome unrelated = runOn(t);
        c.expect("frozen-exception-unrelated-contract-fails", unrelated.exit == kExitDefects && unrelated.contains(defect4));
        t.remove("docs/lab/contracts/other.frozen.json");
        const std::string code = "// one\n// two\n// three\nconst char* kPage = \"" + page + "\";\n";
        t.write(src, code);
        contract(deviation(code, true));
        const Outcome exec = runOn(t);
        c.expect("frozen-exception-executable-reference-fails", exec.exit == kExitDefects && exec.contains(defect4));
        const std::string twice = body + "// and again " + page + "\n";
        t.write(src, twice);
        contract(deviation(twice, true));
        const Outcome second = runOn(t);
        c.expect("frozen-exception-second-occurrence-fails",
                 second.exit == kExitDefects && second.contains("DEFECT " + src + ":6 names the retired page " + page) &&
                     second.contains("ALLOWED " + src + ":4") && !second.contains(defect4));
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
