// research-map-readers (CTest governance.r8_research_map_readers and its _selftest, MG-1122, F43-D7): before research
// moves, merges or retires the files of its second map (research files outside docs/lab/paper), no engineering code reads
// them from the working tree, and the protected set keeps its bytes.
// Inputs (default: the files of specs/1122-mg-1122-research-files-outside-paper/):
//   map-rows.tsv      path<TAB>action<TAB>target<TAB>map_target; action merge|move|retire|keep. keep rows are not searched.
//   reader-table.tsv  path<TAB>reader<TAB>kind<TAB>source<TAB>test; kind is one of
//                       fixture  the reader now reads a byte-unchanged copy: `source` is `<tests path>@<sha256>` (CR
//                                before LF ignored); the reader may name the old path only in comments
//                       planted  the reader writes its own planted copy of the path inside a temporary root
//                       route    a product (src/ or include/) or tool reader handed to the feature named in `source`
//                       cite     the reader names the path in prose (message, docstring, help text), it opens nothing
//                       pin      the reader reads the path only as git objects at recorded revisions (git show/log)
//                       none     (reader `none`) no engineering code reads the row: research's alone (spec US2)
//                     Every searched map row has at least one reader row (a reader, or `none`): a row with none is a defect.
//   protected.sha256  `<sha256>  <path>` lines (spec FR-006); each file must keep these bytes (CR before LF ignored).
// Every line under src, include, tools, tests, cmake, scripts and .github (and the root CMake files) that names a searched
// row path is classified: pin (`<hex>:path`, a pinned git object), cite (comment line, or a data file .json .tsv .csv
// .txt .md .hex .jsonl, or after `//` or ` #` on the line), listed (the file has a reader-table row for the path), or open: a defect. A reader-table row whose
// file no longer names the path (planted, route, cite) is stale: a defect. A fixture row's reader must not name the path
// outside comments, and its source must exist with the recorded sha256. A searched row naming a protected path is refused.
//   mg_repo_check research-map-readers [--root DIR] [--rows TSV] [--readers TSV] [--protected FILE] [--table]
// --table also prints each unlisted open read as a draft reader-table row (`TABLE <path><TAB><reader><TAB>-`), for the
// reviewer to classify.
// Reads only; starts no process. Exit 0 no defects, 1 defects, 2 input error.
#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kSpec = "specs/1122-mg-1122-research-files-outside-paper/";
const std::vector<std::string> kRoots = {"src/", "include/", "tools/", "tests/", "cmake/", "scripts/", ".github/"};
const std::set<std::string> kRootFiles = {"CMakeLists.txt", "CMakePresets.json"};
const std::set<std::string> kDataExt = {".json", ".jsonl", ".tsv", ".csv", ".txt", ".md", ".hex"};

struct Row {
    std::string path, action;
};
struct Reader {
    std::string kind, source;
    bool seen = false;
};

std::vector<std::string> cells(const std::string& line) {
    std::vector<std::string> out;
    std::size_t a = 0;
    for (;;) {
        const std::size_t b = line.find('\t', a);
        out.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a));
        if (b == std::string::npos) return out;
        a = b + 1;
    }
}

std::string noCr(const std::string& s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) o += s[i];
    return o;
}

bool commentLine(const std::string& line) {
    const std::string t = trim(line);
    return t.rfind("//", 0) == 0 || t.rfind("#", 0) == 0 || t.rfind("*", 0) == 0 || t.rfind("/*", 0) == 0;
}

bool isHex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }

// true when every occurrence of path on the line is written `<7..40 hex>:path`
bool pinnedOnly(const std::string& line, const std::string& path) {
    for (std::size_t at = line.find(path); at != std::string::npos; at = line.find(path, at + 1)) {
        if (at == 0 || line[at - 1] != ':') return false;
        std::size_t n = 0;
        while (at >= n + 2 && isHex(line[at - 2 - n])) ++n;
        if (n < 7 || n > 40) return false;
    }
    return true;
}

bool searched(const std::string& f) {
    if (f.rfind(kSpec, 0) == 0) return false;
    if (kRootFiles.count(f)) return true;
    for (const auto& r : kRoots)
        if (f.rfind(r, 0) == 0) return true;
    return false;
}

int run(const Context& ctx) {
    const std::string rowsOpt = optionValue(ctx, "--rows"), readersOpt = optionValue(ctx, "--readers"),
                      protOpt = optionValue(ctx, "--protected");
    const fs::path rowsPath = rowsOpt.empty() ? ctx.root / pathFromUtf8(std::string(kSpec) + "map-rows.tsv") : pathFromUtf8(rowsOpt);
    const fs::path readersPath =
        readersOpt.empty() ? ctx.root / pathFromUtf8(std::string(kSpec) + "reader-table.tsv") : pathFromUtf8(readersOpt);
    const fs::path protPath = protOpt.empty() ? ctx.root / pathFromUtf8(std::string(kSpec) + "protected.sha256") : pathFromUtf8(protOpt);
    const auto rowsText = readText(rowsPath), readersText = readText(readersPath), protText = readText(protPath);
    if (!rowsText || !readersText || !protText) {
        std::cerr << "research-map-readers: cannot read " << utf8(!rowsText ? rowsPath : !readersText ? readersPath : protPath) << "\n";
        return kExitError;
    }
    const bool table = std::find(ctx.args.begin(), ctx.args.end(), "--table") != ctx.args.end();
    Reporter rep;
    // protected set
    std::set<std::string> prot;
    int protN = 0;
    for (const auto& line : splitLines(*protText)) {
        if (line.empty() || line[0] == '#') continue;
        const std::size_t sp = line.find("  ");
        if (sp != 64) {
            std::cerr << "research-map-readers: bad protected line: " << line << "\n";
            return kExitError;
        }
        const std::string sha = line.substr(0, 64), p = line.substr(66);
        prot.insert(p);
        ++protN;
        const auto bytes = readText(ctx.root / pathFromUtf8(p));
        if (!bytes)
            rep.defect(p, 0, "protected file missing (spec FR-006)");
        else if (mg::sha256Hex(*bytes) != sha && mg::sha256Hex(noCr(*bytes)) != sha)
            rep.defect(p, 0, "protected file changed (sha256 differs from protected.sha256)");
    }
    // map rows
    std::vector<Row> rows;
    for (const auto& line : splitLines(*rowsText)) {
        if (line.empty() || line[0] == '#' || line.rfind("path\t", 0) == 0) continue;
        const auto c = cells(line);
        if (c.size() < 4 || (c[1] != "merge" && c[1] != "move" && c[1] != "retire" && c[1] != "keep")) {
            std::cerr << "research-map-readers: bad map row: " << line << "\n";
            return kExitError;
        }
        if (asciiLower(c[0]).find("holdout") != std::string::npos) continue;
        if (c[1] != "keep" && prot.count(c[0])) rep.defect(c[0], 0, "map row refused: protected path (route to MG-1123/MG-1124)");
        rows.push_back({c[0], c[1]});
    }
    // reader table
    std::map<std::pair<std::string, std::string>, Reader> readers;
    std::set<std::string> noneRows;
    for (const auto& line : splitLines(*readersText)) {
        if (line.empty() || line[0] == '#' || line.rfind("path\t", 0) == 0) continue;
        const auto c = cells(line);
        if (c.size() < 5 || (c[2] != "fixture" && c[2] != "planted" && c[2] != "route" && c[2] != "cite" && c[2] != "pin" && c[2] != "none")) {
            std::cerr << "research-map-readers: bad reader row: " << line << "\n";
            return kExitError;
        }
        if (c[2] == "none") {
            if (c[1] != "none") {
                std::cerr << "research-map-readers: a none row names reader none: " << line << "\n";
                return kExitError;
            }
            noneRows.insert(c[0]);
            continue;
        }
        readers[{c[0], c[1]}] = Reader{c[2], c[3]};
    }
    std::set<std::string> searchedRows;
    for (const auto& r : rows)
        if (r.action != "keep") searchedRows.insert(r.path);
    int pins = 0, cites = 0, listed = 0;
    for (const auto& f : listFiles(ctx.root, ctx.files)) {
        if (!searched(f) || asciiLower(f).find("holdout") != std::string::npos) continue;
        const auto text = readText(ctx.root / pathFromUtf8(f));
        if (!text || text->find("docs/lab/") == std::string::npos) continue;
        const bool data = kDataExt.count(pathFromUtf8(f).extension().string()) > 0 && pathFromUtf8(f).filename() != "CMakeLists.txt";
        int n = 0;
        for (const auto& line : splitLines(*text)) {
            ++n;
            if (line.find("docs/lab/") == std::string::npos) continue;
            for (const auto& p : searchedRows) {
                const std::size_t at = line.find(p);
                if (at == std::string::npos) continue;
                // a longer path that only starts with p (docs/lab/a.md vs docs/lab/a.md.bak) is not p
                const std::size_t end = at + p.size();
                if (end < line.size() && (std::isalnum(static_cast<unsigned char>(line[end])) || line[end] == '_' || line[end] == '-'))
                    continue;
                auto it = readers.find({p, f});
                const std::string before = line.substr(0, at);
                const bool comment = data || commentLine(line) || before.find("//") != std::string::npos ||
                                     before.find(" #") != std::string::npos;
                if (it != readers.end() && it->second.kind != "fixture") {
                    it->second.seen = true;
                    ++listed;
                } else if (pinnedOnly(line, p)) {
                    ++pins;
                } else if (comment) {
                    ++cites;
                } else {
                    rep.defect(f, n, "reads the working-tree " + p + " (repoint to a fixture or pin, or list it in reader-table.tsv)");
                    if (table) std::cout << "TABLE " << p << "\t" << f << "\t-\n";
                }
            }
        }
    }
    for (const auto& [key, r] : readers) {
        if (!searchedRows.count(key.first)) {
            rep.defect(key.second, 0, "reader row for " + key.first + ", which is not a searched map row");
            continue;
        }
        if (r.kind == "fixture") {
            const std::size_t at = r.source.rfind('@');
            const std::string p = at == std::string::npos ? r.source : r.source.substr(0, at);
            const std::string sha = at == std::string::npos ? "" : r.source.substr(at + 1);
            const auto bytes = readText(ctx.root / pathFromUtf8(p));
            if (p.rfind("tests/", 0) != 0 || sha.size() != 64)
                rep.defect(key.second, 0, "fixture source must be <tests path>@<sha256>: " + r.source);
            else if (!bytes)
                rep.defect(p, 0, "fixture copy of " + key.first + " missing");
            else if (mg::sha256Hex(*bytes) != sha && mg::sha256Hex(noCr(*bytes)) != sha)
                rep.defect(p, 0, "fixture copy of " + key.first + " changed bytes (sha256 differs)");
            ++listed;
        } else if (!r.seen) {
            rep.defect(key.second, 0, "stale reader row: no longer names " + key.first);
        }
    }
    std::set<std::string> withReader = noneRows;
    for (const auto& kv : readers) withReader.insert(kv.first.first);
    for (const auto& p : searchedRows)
        if (!withReader.count(p)) rep.defect(p, 0, "map row has no reader-table row (name its readers or `none`)");
    for (const auto& p : noneRows)
        if (!searchedRows.count(p)) rep.defect(p, 0, "none row for a path that is not a searched map row");
    std::cout << "research-map-readers: " << rows.size() << " rows (" << searchedRows.size() << " searched), " << protN
              << " protected, " << noneRows.size() << " without readers, " << listed << " listed, " << pins << " pins, " << cites << " cite-only, " << rep.count() << " defects\n";
    return rep.finish();
}

void selfTest(Cases& c, const Context&) {
    TempTree t("research_map_readers");
    const std::string spec = kSpec;
    const std::string body = "one\ntwo\n";
    const std::string sha = mg::sha256Hex(body);
    t.write("docs/lab/paper/deviations.md", "record\n");
    t.write(spec + "protected.sha256", "# p\n" + mg::sha256Hex(std::string("record\n")) + "  docs/lab/paper/deviations.md\n");
    t.write(spec + "map-rows.tsv",
            "path\taction\ttarget\tmap_target\ndocs/lab/a/notes.md\tretire\t-\tDelete\ndocs/lab/b.md\tmerge\tdocs/lab/paper/x.md\tT1\n"
            "docs/lab/c.md\tmove\t-\tDelete (hand-off: x)\ndocs/lab/keep.md\tkeep\t-\tRecord 1\n");
    const std::string table = "path\treader\tkind\tsource\ttest\n"
                              "docs/lab/a/notes.md\ttests/a/check.cpp\tfixture\ttests/fixtures/lab/notes.md@" + sha + "\tt.a\n"
                              "docs/lab/b.md\ttools/x/plant.cpp\tplanted\t-\tt.b\n";
    t.write(spec + "reader-table.tsv", table + "docs/lab/c.md\tnone\tnone\t-\t-\n");
    t.write("docs/lab/a/notes.md", body);
    t.write("tests/fixtures/lab/notes.md", body);
    t.write("tests/a/check.cpp", "// copy of docs/lab/a/notes.md\nauto s = readText(root / \"tests/fixtures/lab/notes.md\");\n");
    t.write("tools/x/plant.cpp", "write(tmp / \"docs/lab/b.md\", \"x\");\n");
    t.write("src/y.cpp", "const char* k = \"598407af0:docs/lab/b.md\";\n");
    t.write("tests/z.json", "{\"see\": \"docs/lab/b.md\"}\n");
    t.write("tests/k.cpp", "auto s = readText(root / \"docs/lab/keep.md\");\n");
    const auto go = [&] {
        Context k;
        k.root = t.root();
        return runCaptured(&run, k);
    };
    const Outcome clean = go();
    c.expect("clean-passes", clean.exit == kExitOk && clean.contains("1 without readers, 2 listed, 1 pins, 2 cite-only, 0 defects"));
    t.write("tests/r.cpp", "auto s = readText(root / \"docs/lab/a/notes.md\");\n");
    c.expect("open-read-fails", go().contains("DEFECT tests/r.cpp:1 reads the working-tree docs/lab/a/notes.md"));
    Context tk;
    tk.root = t.root();
    tk.args = {"--table"};
    c.expect("table-drafts-row", runCaptured(&run, tk).contains("TABLE docs/lab/a/notes.md\ttests/r.cpp\t-"));
    t.remove("tests/r.cpp");
    t.write("tests/fixtures/lab/notes.md", "one\nTWO\n");
    c.expect("fixture-bytes-fail", go().contains("fixture copy of docs/lab/a/notes.md changed bytes"));
    t.write("tests/fixtures/lab/notes.md", body);
    t.write("tools/x/plant.cpp", "write(tmp / \"elsewhere.md\", \"x\");\n");
    c.expect("stale-row-fails", go().contains("stale reader row: no longer names docs/lab/b.md"));
    t.write("tools/x/plant.cpp", "write(tmp / \"docs/lab/b.md\", \"x\");\n");
    t.write(spec + "reader-table.tsv", table);
    c.expect("row-without-reader-fails", go().contains("DEFECT docs/lab/c.md:0 map row has no reader-table row"));
    t.write(spec + "reader-table.tsv", table + "docs/lab/c.md\tnone\tnone\t-\t-\n");
    t.write("docs/lab/paper/deviations.md", "record changed\n");
    c.expect("protected-change-fails", go().contains("protected file changed"));
    t.write("docs/lab/paper/deviations.md", "record\n");
    t.write(spec + "map-rows.tsv", "docs/lab/paper/deviations.md\tretire\t-\tDelete\n");
    t.write(spec + "reader-table.tsv", "path\treader\tkind\tsource\ttest\n");
    c.expect("protected-row-refused", go().contains("map row refused: protected path"));
}

}  // namespace

MG_REPO_CHECK(research_map_readers, "research-map-readers",
              "MG-1122: no engineering code reads research's second-map files from the working tree; protected set unchanged",
              run, selfTest);

}  // namespace mg::repo_check
