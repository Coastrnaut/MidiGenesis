// generated-out-of-docs (CTest governance.r8_generated_out_of_docs and governance.r8_generated_out_of_docs_selftest,
// MG-1112, Round 8 F43-A): generators write outside docs/, so docs/ holds no generated page. Two rules:
// 1. Recount: a file under docs/ whose first 10 lines hold a line starting (after blanks and an optional "<!--") with
//    "Generated", "Auto-generated", "This file is generated" or "Do not edit" (case-sensitive, so prose such as
//    "generated reports" is not a marker) is a defect unless the table lists it as a residual with its reason.
// 2. Moves: every moved or untracked row's old path is gone from the tree, a moved row's new path exists, and no file
//    under src, include, tools, tests, cmake, scripts or .github (or the root CMake files and .gitattributes) names an old path (a folder row covers every path
//    below it). The table itself and the moved files are not searched.
//   mg_repo_check generated-out-of-docs [--root DIR] [--table TSV]
// Table (default tools/repo_check/data/generated-out-of-docs.tsv): `old_path<TAB>new_path<TAB>status`, status
// `moved`, `untracked` (new path `-`, written on demand outside the tree) or `residual:<reason>` (stays under docs/).
// A row `old_path<TAB>file<TAB>recorded:<n>:<reason>` lets that one file name the old path exactly n times, because a
// committed result or constant holds the old name. Any other number is a defect that gives the line numbers (an extra
// one may be a real read); so is a row whose file no longer names it or whose old path did not move.
// A folder row ends with '/'. Lines starting with '#' are comments. Reads only; starts no process.
// Exit 0 no defects, 1 defects, 2 input error.
#include <algorithm>
#include <iostream>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kDefaultTable = "tools/repo_check/data/generated-out-of-docs.tsv";
const std::vector<std::string> kSearchRoots = {"src/", "include/", "tools/", "tests/", "cmake/", "scripts/", ".github/"};
const std::set<std::string> kSearchFiles = {"CMakeLists.txt", "CMakePresets.json", ".gitattributes"};
const std::vector<std::string> kMarkers = {"Generated", "Auto-generated", "This file is generated", "Do not edit"};
constexpr std::size_t kMaxSearchBytes = 4u * 1024u * 1024u;

struct Row {
    int line = 0;
    std::string oldPath, newPath, status;
    bool folder() const { return !oldPath.empty() && oldPath.back() == '/'; }
};

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

bool hasMarker(std::string_view text) {
    std::size_t pos = 0;
    for (int n = 0; n < 10 && pos <= text.size(); ++n) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(pos, end - pos);
        while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) line.remove_prefix(1);
        if (startsWith(line, "<!--")) {
            line.remove_prefix(4);
            while (!line.empty() && line.front() == ' ') line.remove_prefix(1);
        }
        for (const auto& m : kMarkers)
            if (startsWith(line, m)) return true;
        if (end == text.size()) break;
        pos = end + 1;
    }
    return false;
}

// `recorded:<n>:<reason>`: n, from 1 to 9999 without a leading zero; 0 when the status is not written that way.
int recordedCount(std::string_view status) {
    if (!startsWith(status, "recorded:")) return 0;
    status.remove_prefix(9);
    const std::size_t colon = status.find(':');
    if (colon == std::string_view::npos || colon == 0 || colon > 4 || colon + 1 == status.size() || status[0] == '0') return 0;
    int n = 0;
    for (const char c : status.substr(0, colon)) {
        if (c < '0' || c > '9') return 0;
        n = n * 10 + (c - '0');
    }
    return n;
}

std::optional<std::vector<Row>> readTable(const fs::path& p, std::string* error) {
    const auto text = readText(p);
    if (!text) {
        *error = "cannot read " + utf8(p);
        return std::nullopt;
    }
    std::vector<Row> rows;
    int n = 0;
    for (const auto& raw : splitLines(*text)) {
        ++n;
        if (raw.empty() || raw[0] == '#') continue;
        std::vector<std::string> cells;
        std::size_t start = 0;
        for (std::size_t i = 0; i <= raw.size(); ++i)
            if (i == raw.size() || raw[i] == '\t') {
                cells.push_back(raw.substr(start, i - start));
                start = i + 1;
            }
        if (cells.size() != 3 || cells[0].empty() || cells[1].empty() ||
            !(cells[2] == "moved" || cells[2] == "untracked" || startsWith(cells[2], "residual:") || startsWith(cells[2], "recorded:")) ||
            (startsWith(cells[2], "recorded:") && (recordedCount(cells[2]) == 0 || cells[1] == "-")) ||
            (cells[2] == "moved" && cells[1] == "-") || (startsWith(cells[2], "residual:") && cells[2].size() == 9)) {
            *error = utf8(p) + ":" + std::to_string(n) + ": bad row (old_path, new_path, moved|untracked|residual:<reason>|recorded:<n>:<reason>)";
            return std::nullopt;
        }
        rows.push_back({n, cells[0], cells[1], cells[2]});
    }
    return rows;
}

// The 1-based line of every occurrence of `path` in `text`.
std::vector<int> linesNaming(const std::string& text, const std::string& path) {
    std::vector<int> out;
    int line = 1;
    std::size_t from = 0;
    for (std::size_t at = text.find(path); at != std::string::npos; at = text.find(path, at + path.size())) {
        line += static_cast<int>(std::count(text.begin() + static_cast<std::ptrdiff_t>(from), text.begin() + static_cast<std::ptrdiff_t>(at), '\n'));
        from = at;
        out.push_back(line);
    }
    return out;
}

bool covered(const Row& r, const std::string& path) {
    return r.folder() ? startsWith(path, r.oldPath) : path == r.oldPath;
}

int run(const Context& ctx) {
    std::string tableRel = optionValue(ctx, "--table");
    const fs::path table = tableRel.empty() ? ctx.root / pathFromUtf8(kDefaultTable) : pathFromUtf8(tableRel);
    std::string error;
    const auto rows = readTable(table, &error);
    if (!rows) {
        std::cerr << "error: " << error << "\n";
        return kExitError;
    }
    Reporter rep;
    const std::vector<std::string> files = listFiles(ctx.root, ctx.files);
    const std::set<std::string> present(files.begin(), files.end());
    const std::string tableName = tableRel.empty() ? kDefaultTable : relPosix(ctx.root, table);

    // 1. recount of generated-marker files under docs/
    int generated = 0, residual = 0;
    for (const auto& f : files) {
        if (!startsWith(f, "docs/")) continue;
        const auto text = readText(ctx.root / pathFromUtf8(f));
        if (!text || !hasMarker(*text)) continue;
        ++generated;
        const Row* hit = nullptr;
        for (const auto& r : *rows)
            if (covered(r, f)) hit = &r;
        if (hit && startsWith(hit->status, "residual:")) {
            ++residual;
            std::cout << "RESIDUAL " << f << " (" << hit->status.substr(9) << ")\n";
        } else {
            rep.defect(f, 1, "generated page under docs/ (its generator must write outside docs/, or list it as a residual)");
        }
    }
    // 2. moved rows: old path gone, new path present, no reader of the old path
    std::vector<const Row*> moved;
    for (const auto& r : *rows) {
        if (startsWith(r.status, "residual:") || startsWith(r.status, "recorded:")) continue;
        moved.push_back(&r);
        for (const auto& f : files)
            if (covered(r, f)) {
                rep.defect(f, 0, "moved generated path still in the tree (" + tableName + ":" + std::to_string(r.line) + ")");
                break;
            }
        if (r.status == "moved") {
            bool found = false;
            if (r.folder()) {
                for (const auto& f : files) found = found || startsWith(f, r.newPath);
            } else {
                found = present.count(r.newPath) > 0;
            }
            if (!found) rep.defect(r.newPath, 0, "new path of " + r.oldPath + " is missing");
        }
    }
    // a file that keeps a recorded old name names it exactly as often as the row says, and the old path must be a moved one
    for (const auto& r : *rows) {
        if (!startsWith(r.status, "recorded:")) continue;
        bool isMoved = false;
        for (const Row* m : moved) isMoved = isMoved || m->oldPath == r.oldPath;
        const auto text = present.count(r.newPath) ? readText(ctx.root / pathFromUtf8(r.newPath)) : std::nullopt;
        const std::vector<int> at = text ? linesNaming(*text, r.oldPath) : std::vector<int>{};
        const int want = recordedCount(r.status);
        if (!isMoved || at.empty()) {
            rep.defect(tableName, r.line, "recorded row no longer needed: " + r.newPath + " does not name a moved " + r.oldPath);
        } else if (static_cast<int>(at.size()) != want) {
            std::string lines;
            for (const int l : at) lines += (lines.empty() ? "" : ", ") + std::to_string(l);
            rep.defect(r.newPath, at.back(), "names the recorded old path " + r.oldPath + " " + std::to_string(at.size()) + " times, the row says " +
                                                 std::to_string(want) + " (lines " + lines + ")");
        }
    }
    const auto recordedName = [&](const std::string& file, const std::string& oldPath) {
        for (const auto& r : *rows)
            if (startsWith(r.status, "recorded:") && r.newPath == file && r.oldPath == oldPath) return true;
        return false;
    };
    for (const auto& f : files) {
        bool searched = kSearchFiles.count(f) > 0;
        for (const auto& root : kSearchRoots) searched = searched || startsWith(f, root);
        if (!searched || f == tableName) continue;
        bool movedFile = false;
        for (const Row* r : moved)
            if (r->status == "moved" && (r->folder() ? startsWith(f, r->newPath) : f == r->newPath)) movedFile = true;
        if (movedFile) continue;
        std::error_code ec;
        const auto size = fs::file_size(ctx.root / pathFromUtf8(f), ec);
        if (ec || size > kMaxSearchBytes) continue;
        const auto text = readText(ctx.root / pathFromUtf8(f));
        if (!text) continue;
        for (const Row* r : moved) {
            const std::size_t at = text->find(r->oldPath);
            if (at == std::string::npos || recordedName(f, r->oldPath)) continue;
            const int line = 1 + static_cast<int>(std::count(text->begin(), text->begin() + static_cast<std::ptrdiff_t>(at), '\n'));
            rep.defect(f, line, "names the moved generated path " + r->oldPath + " (now " + r->newPath + ")");
        }
    }
    std::cout << "generated-out-of-docs: " << generated << " generated pages under docs/, " << residual << " residual, "
              << moved.size() << " moved rows, " << rep.count() << " defects\n";
    return rep.finish();
}

// ---- self-test on planted roots ----

Outcome runOn(const TempTree& t) {
    Context k;
    k.root = t.root();
    return runCaptured(&run, k);
}

void plantClean(const TempTree& t) {
    t.write(kDefaultTable,
            "# planted\n"
            "docs/old/page.md\ttests/resources/generated/page.md\tmoved\n"
            "docs/old/cards/\ttests/resources/generated/cards/\tmoved\n"
            "docs/gone.md\t-\tuntracked\n"
            "docs/views/ledger.md\t-\tresidual:amendment-b-pending\n");
    t.write("tests/resources/generated/page.md", "Generated by a tool from docs/old/page.md.\n");
    t.write("tests/resources/generated/cards/a.md", "Generated card\n");
    t.write("docs/views/ledger.md", "# View\n\nGenerated by `mg_ledger evidence`; do not edit.\n");
    t.write("docs/guide.md", "# Guide\n\nThe generated reports are listed in the ledger.\nDo not  panic.\n");
    t.write("tools/x/reader.cpp", "const char* kPage = \"tests/resources/generated/page.md\";\n");
}

void selfTest(Cases& c, const Context&) {
    {
        TempTree t("gen_out_clean");
        plantClean(t);
        const Outcome o = runOn(t);
        c.expect("clean-passes", o.exit == kExitOk && o.contains("RESIDUAL docs/views/ledger.md (amendment-b-pending)") &&
                                     o.contains("1 generated pages under docs/, 1 residual, 3 moved rows, 0 defects"));
        c.expect("prose-not-a-marker", !o.contains("docs/guide.md"));
    }
    {
        TempTree t("gen_out_marker");
        plantClean(t);
        t.write("docs/new.md", "<!-- Generated by a tool -->\n# New\n");
        t.write("docs/late.md", "# Late\n\n\n\n\n\n\n\n\n\nGenerated on line 11, not a header marker\n");
        const Outcome o = runOn(t);
        c.expect("marker-file-fails", o.exit == kExitDefects && o.contains("DEFECT docs/new.md:1 generated page under docs/"));
        c.expect("marker-after-line-10-ignored", !o.contains("docs/late.md"));
    }
    {
        TempTree t("gen_out_old_present");
        plantClean(t);
        t.write("docs/old/cards/b.md", "Generated card\n");
        t.write("docs/gone.md", "text\n");
        const Outcome o = runOn(t);
        c.expect("old-folder-path-present-fails", o.contains("DEFECT docs/old/cards/b.md:0 moved generated path still in the tree"));
        c.expect("old-untracked-path-present-fails", o.contains("DEFECT docs/gone.md:0 moved generated path still in the tree"));
    }
    {
        TempTree t("gen_out_new_missing");
        plantClean(t);
        t.remove("tests/resources/generated/page.md");
        const Outcome o = runOn(t);
        c.expect("new-path-missing-fails", o.exit == kExitDefects &&
                                               o.contains("DEFECT tests/resources/generated/page.md:0 new path of docs/old/page.md is missing"));
    }
    {
        TempTree t("gen_out_reader");
        plantClean(t);
        t.write("tests/a/check.cmake", "# header\nfile(READ \"${ROOT}/docs/old/cards/a.md\" x)\n");
        t.write("docs/notes.md", "Mentions docs/old/page.md in prose only.\n");
        const Outcome o = runOn(t);
        c.expect("old-path-reader-fails", o.exit == kExitDefects &&
                                              o.contains("DEFECT tests/a/check.cmake:2 names the moved generated path docs/old/cards/"));
        c.expect("docs-mentions-not-readers", !o.contains("docs/notes.md"));
    }
    {
        TempTree t("gen_out_recorded");
        plantClean(t);
        const std::string table =
            "docs/old/page.md\ttests/resources/generated/page.md\tmoved\n"
            "docs/old/page.md\ttools/x/reader.cpp\trecorded:2:the committed result holds the old name\n";
        t.write(kDefaultTable, table + "docs/views/ledger.md\t-\tresidual:amendment-b-pending\n");
        const std::string two = "const char* kName = \"docs/old/page.md\";\nconst char* kAgain = \"docs/old/page.md\";\n";
        t.write("tools/x/reader.cpp", two);
        c.expect("recorded-exact-number-passes", runOn(t).exit == kExitOk);
        t.write("tools/x/reader.cpp", two + "int x;\nauto text = readText(\"docs/old/page.md\");\n");
        const Outcome extra = runOn(t);
        c.expect("recorded-one-extra-fails",
                 extra.exit == kExitDefects && extra.contains("DEFECT tools/x/reader.cpp:4 names the recorded old path docs/old/page.md 3 times, "
                                                              "the row says 2 (lines 1, 2, 4)"));
        t.write("tools/x/reader.cpp", "int x;\nconst char* kName = \"docs/old/page.md\";\n");
        const Outcome missing = runOn(t);
        c.expect("recorded-one-missing-fails", missing.exit == kExitDefects && missing.contains("1 times, the row says 2 (lines 2)"));
        t.write("tools/x/reader.cpp", two);
        t.write("tools/x/other.cpp", "const char* kName = \"docs/old/page.md\";\n");
        c.expect("recorded-row-covers-one-file", runOn(t).contains("DEFECT tools/x/other.cpp:1 names the moved generated path"));
        t.remove("tools/x/other.cpp");
        t.write("tools/x/reader.cpp", "int x;\n");
        c.expect("stale-recorded-row-fails", runOn(t).contains("recorded row no longer needed: tools/x/reader.cpp"));
    }
    {
        TempTree t("gen_out_bad_table");
        t.write(kDefaultTable, "docs/a.md\t-\tmoved\n");
        c.expect("moved-without-new-path-is-input-error", runOn(t).exit == kExitError);
        t.write(kDefaultTable, "docs/a.md\t-\tresidual:\n");
        c.expect("residual-without-reason-is-input-error", runOn(t).exit == kExitError);
        for (const char* bad : {"recorded:", "recorded:reason only", "recorded:0:reason", "recorded:2:", "recorded:2x:reason"}) {
            t.write(kDefaultTable, "docs/a.md\ttools/x/reader.cpp\t" + std::string(bad) + "\n");
            c.expect("recorded-without-number-or-reason-is-input-error", runOn(t).exit == kExitError);
        }
        t.remove(kDefaultTable);
        c.expect("missing-table-is-input-error", runOn(t).exit == kExitError);
    }
}

}  // namespace

MG_REPO_CHECK(generated_out_of_docs, "generated-out-of-docs",
              "MG-1112: no generated page under docs/ except named residuals; moved generated paths have no reader",
              run, selfTest);

}  // namespace mg::repo_check
