// removed-pages (CTest governance.removed_pages_in_history and governance.removed_pages_selftest, MG-1123): every page
// that the documentation cleanup took out of the tree can still be read from the git history. Each cleanup wave has a
// page table with the path, the commit that holds the old text and the git blob id of that text. A blob id is the hash
// of the content, so an equal id at commit:path proves that the old text is there unchanged.
// This program starts no process. The driver tests/governance/repo_structure/removed_pages.cmake runs it twice:
//   mg_repo_check removed-pages [--root DIR] --queries FILE    writes one line `<commit>:<path>` for each page
//   mg_repo_check removed-pages [--root DIR] --objects FILE    compares the answers of `git cat-file --batch-check`
// Rows whose blob column is `-` are pages that stayed. A missing commit or page is a defect. In a shallow clone the
// driver does not compare at all and the test shows as skipped. Two pages name a commit that only the branch
// research/paper holds (4dfaf356b): opportunities-b.md and paper-code-mismatches.md, whose last text was never here.
// Exit 0 no defects, 1 defects, 2 input error.
#include <algorithm>
#include <iostream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

// Columns are counted from 0. commitColumn -1: one commit for the whole table, the first 40-digit id of its first line.
struct Table {
    std::string path;
    int commitColumn, blobColumn;
};
const std::string kCleanup = "specs/3459-mg-3459-docs-wave-2-pages/";
const std::vector<Table> kTables = {
    {kCleanup + "pages.tsv", -1, 5},
    {kCleanup + "amendments/001-pages.tsv", -1, 4},
    {kCleanup + "amendments/003-pages.tsv", -1, 4},
    {kCleanup + "amendments/004-pages.tsv", -1, 4},
    {kCleanup + "amendments/006-pages.tsv", 1, 3},
    {"specs/1099-mg-1099-documentation-consolidation-below-40-docs/removed-lab-files.tsv", 7, 3},
    {kCleanup + "amendments/008-pages.tsv", -1, 4}};

struct Page {
    std::string table;
    int line = 0;
    std::string path, commit, blob;
};

bool isId(const std::string& s) {
    return s.size() == 40 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
}

std::vector<std::string> cells(const std::string& line) {
    std::vector<std::string> out(1);
    for (char ch : line) {
        if (ch == '\t')
            out.emplace_back();
        else
            out.back().push_back(ch);
    }
    return out;
}

std::string firstId(const std::string& line) {
    for (std::size_t i = 0; i + 40 <= line.size(); ++i)
        if (isId(line.substr(i, 40))) return line.substr(i, 40);
    return {};
}

bool readTables(const fs::path& root, std::vector<Page>* pages, std::string* error) {
    for (const auto& table : kTables) {
        const auto text = readText(root / pathFromUtf8(table.path));
        if (!text) {
            *error = "cannot read " + table.path;
            return false;
        }
        const auto lines = splitLines(*text);
        const std::string base = lines.empty() ? "" : firstId(lines[0]);
        int n = 0;
        for (const auto& line : lines) {
            ++n;
            if (line.empty() || line[0] == '#' || line.rfind("path\t", 0) == 0) continue;
            const auto c = cells(line);
            const bool wide = static_cast<int>(c.size()) > std::max(table.commitColumn, table.blobColumn);
            if (wide && c[table.blobColumn] == "-") continue;
            Page p{table.path, n, c[0], "", ""};
            if (wide) {
                p.blob = c[table.blobColumn];
                p.commit = table.commitColumn < 0 ? base : c[table.commitColumn];
            }
            if (p.path.empty() || !isId(p.commit) || !isId(p.blob)) {
                *error = table.path + ":" + std::to_string(n) + ": a row needs a path, a commit id and a blob id";
                return false;
            }
            pages->push_back(p);
        }
    }
    return true;
}

int run(const Context& ctx) {
    const std::string queries = optionValue(ctx, "--queries"), objects = optionValue(ctx, "--objects");
    if (queries.empty() == objects.empty()) {
        std::cerr << "error: give either --queries FILE or --objects FILE\n";
        return kExitError;
    }
    std::vector<Page> pages;
    std::string error;
    if (!readTables(ctx.root, &pages, &error)) {
        std::cerr << "error: " << error << "\n";
        return kExitError;
    }
    if (!queries.empty()) {
        std::string out;
        for (const auto& p : pages) out += p.commit + ":" + p.path + "\n";
        if (!writeText(pathFromUtf8(queries), out)) {
            std::cerr << "error: cannot write " << queries << "\n";
            return kExitError;
        }
        return kExitOk;
    }
    const auto text = readText(pathFromUtf8(objects));
    const auto answers = text ? splitLines(*text) : std::vector<std::string>{};
    if (answers.size() != pages.size()) {
        std::cerr << "error: " << answers.size() << " answers for " << pages.size() << " pages\n";
        return kExitError;
    }
    Reporter rep;
    for (std::size_t i = 0; i < pages.size(); ++i) {
        const Page& p = pages[i];
        // `<blob id> blob <size>`, or `<query> missing`
        const std::string want = p.blob + " blob ";
        if (answers[i].compare(0, want.size(), want) != 0)
            rep.defect(p.table, p.line, p.path + " is not in the history as recorded (commit " + p.commit +
                                            ", blob " + p.blob + "; git says: " + answers[i] + ")");
    }
    if (rep.count() == 0)
        std::cout << "removed pages: OK, " << pages.size() << " pages of " << kTables.size() << " tables\n";
    return rep.finish();
}

void selfTest(Cases& c, const Context&) {
    const std::string commit(40, 'a'), other(40, 'b'), blob(40, '1'), blob2(40, '2');
    TempTree t("removed_pages");
    const std::string head = "# page table. Base commit " + commit + ": the old text\n";
    t.write(kTables[0].path, head + "docs/a.md\tMG-1\tretire\tgone\tsum\t" + blob + "\ndocs/b.md\t-\tkeep\tstays\t-\t-\n");
    for (std::size_t i = 1; i < 4; ++i) t.write(kTables[i].path, head);
    t.write(kTables[4].path, "# pages\ndocs/c.md\t" + other + "\tsum\t" + blob2 + "\n");
    t.write(kTables[6].path, head);
    t.write(kTables[5].path, "path\tgroup\tone\ttwo\tsame\tcommit\tlast\tuse\n");
    auto runWith = [&](std::vector<std::string> args) {
        Context k;
        k.root = t.root();
        k.args = std::move(args);
        return runCaptured(&run, k);
    };
    const fs::path q = t.root() / "queries.txt", o = t.root() / "objects.txt";
    c.expect("queries", runWith({"--queries", utf8(q)}).exit == kExitOk &&
                            readText(q).value_or("") == commit + ":docs/a.md\n" + other + ":docs/c.md\n");
    auto compare = [&](const std::string& answers) {
        t.write("objects.txt", answers);
        return runWith({"--objects", utf8(o)});
    };
    const Outcome ok = compare(blob + " blob 12\n" + blob2 + " blob 3\n");
    c.expect("clean", ok.exit == kExitOk && ok.contains("removed pages: OK, 2 pages of " + std::to_string(kTables.size()) + " tables"));
    c.expect("missing-page", compare(commit + ":docs/a.md missing\n" + blob2 + " blob 3\n").exit == kExitDefects);
    c.expect("other-content", compare(blob2 + " blob 12\n" + blob2 + " blob 3\n").contains("docs/a.md is not in the history"));
    c.expect("folder-is-no-page", compare(blob + " tree 12\n" + blob2 + " blob 3\n").exit == kExitDefects);
    c.expect("too-few-answers", compare(blob + " blob 12\n").exit == kExitError);
    c.expect("no-mode", runWith({}).exit == kExitError);
    t.write(kTables[4].path, "docs/c.md\tnot-an-id\tsum\t" + blob2 + "\n");
    c.expect("bad-commit-id", runWith({"--queries", utf8(q)}).exit == kExitError);
    t.remove(kTables[4].path);
    c.expect("table-missing", runWith({"--queries", utf8(q)}).exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(removed_pages, "removed-pages",
              "MG-1123: every page the documentation cleanup removed is still in the git history, unchanged", run, selfTest);

}  // namespace mg::repo_check
