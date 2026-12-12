// docs-reads (CTest governance.r8_reader_docs_reads, MG-1022, Round 8 F07-4, R8F07-AC04 part): the research readers
// of the studio take their inputs from explicit options and name no path under docs/. This check scans the reader
// sources for a string literal that starts with `docs/` (a hard-coded docs path) and reports each one:
//   DEFECT <file>:<line> docs path literal "<literal>"
// MG-1042 FR-011: the kit sources (every .cpp, .h and .hpp file under tools/evidence/kit/, read from the folder on each
// run, so a new kit file is covered without an edit here) are scanned the same way.
// Pass line: `docs reads: <n> files, 0 docs literals (<r> readers, <k> under tools/evidence/kit)`. A comment that cites a docs file is not a literal and is
// allowed. A wider product scan belongs to F42 (R8F42-AC02). Exit 2 when a scanned file cannot be read or
// the kit folder holds no source file.
//   mg_repo_check docs-reads [--self-test]
#include <array>
#include <iostream>
#include <string_view>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

// The reader files of MG-1022 (its spec, Clarifications): the corpus library and the three studio command files.
constexpr std::array<std::string_view, 7> kReaderFiles = {
    "src/analysis/corpus_attributes.cpp", "src/analysis/corpus_holdout.cpp",      "src/analysis/corpus_taxonomy.cpp",
    "include/midigenesis/analysis/corpus.h", "src/cli/studio/studio_corpus.cpp", "src/cli/studio/studio_stats_power.cpp",
    "src/cli/studio/studio_theory_fixtures.cpp"};

// The kit source folder (MG-1042 FR-011), scanned with its subfolders.
constexpr std::string_view kKitFolder = "tools/evidence/kit";

constexpr std::string_view kNeedle = "\"docs/";

// Every `"docs/...` literal of one text: (line, literal without the quotes).
std::vector<std::pair<int, std::string>> docsLiterals(std::string_view text) {
    std::vector<std::pair<int, std::string>> found;
    int line = 1;
    std::size_t lineStart = 0;
    for (std::size_t at = text.find(kNeedle); at != std::string_view::npos; at = text.find(kNeedle, at + 1)) {
        for (std::size_t i = lineStart; i < at; ++i)
            if (text[i] == '\n') ++line;
        lineStart = at;
        const std::size_t begin = at + 1;
        std::size_t end = begin;
        while (end < text.size() && text[end] != '"' && text[end] != '\n') ++end;
        found.emplace_back(line, std::string(text.substr(begin, end - begin)));
    }
    return found;
}

// Every C++ source under the kit folder, as sorted repository-relative paths.
std::vector<std::string> kitFiles(const fs::path& root) {
    std::vector<std::string> files;
    for (const auto& rel : walkFiles(root / pathFromUtf8(kKitFolder)))
        if (rel.ends_with(".cpp") || rel.ends_with(".h") || rel.ends_with(".hpp"))
            files.push_back(std::string(kKitFolder) + "/" + rel);
    return files;
}

int run(const Context& ctx) {
    std::vector<std::string> files(kReaderFiles.begin(), kReaderFiles.end());
    const auto kit = kitFiles(ctx.root);
    if (kit.empty()) {
        std::cout << "docs reads: no source file under " << kKitFolder << "\n";
        return kExitError;
    }
    files.insert(files.end(), kit.begin(), kit.end());
    Reporter rep;
    std::size_t literals = 0;
    for (const auto& rel : files) {
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "docs reads: cannot read " << rel << "\n";
            return kExitError;
        }
        for (const auto& [line, literal] : docsLiterals(*text)) {
            ++literals;
            rep.defect(rel, line, "docs path literal \"" + literal + "\"");
        }
    }
    const int rc = rep.finish();
    std::cout << "docs reads: " << files.size() << " files, " << literals << " docs literals (" << kReaderFiles.size()
              << " readers, " << kit.size() << " under " << kKitFolder << ")\n";
    return rc;
}

// Copies every scanned file of the real tree into a planted tree.
void copyScanned(const Context& ctx, const TempTree& t) {
    std::vector<std::string> files(kReaderFiles.begin(), kReaderFiles.end());
    const auto kit = kitFiles(ctx.root);
    files.insert(files.end(), kit.begin(), kit.end());
    for (const auto& rel : files) t.write(rel, readText(ctx.root / pathFromUtf8(rel)).value_or(""));
}

void selfTest(Cases& c, const Context& ctx) {
    // The real reader files pass.
    {
        const auto o = runCaptured(run, ctx);
        c.expect("real-tree-passes", o.exit == kExitOk && o.contains(", 0 docs literals (7 readers, "),
                 "the reader and kit files name no docs path");
    }
    // A planted copy of a reader with one docs literal fails, naming the file, the line and the literal.
    {
        TempTree t("docs-reads");
        const auto original = readText(ctx.root / pathFromUtf8(kReaderFiles[4]));
        std::string planted = original ? *original : std::string();
        planted += "\nconstexpr const char* kPlanted = \"docs/lab/x.md\";\n";
        int plantedLine = 1;
        for (char ch : planted)
            if (ch == '\n') ++plantedLine;
        --plantedLine;  // the text ends with a newline: the literal is on the last line
        copyScanned(ctx, t);
        t.write(kReaderFiles[4], planted);
        Context planted_ctx = ctx;
        planted_ctx.root = t.root();
        const auto o = runCaptured(run, planted_ctx);
        c.expect("planted-literal-caught",
                 o.exit == kExitDefects &&
                     o.contains("DEFECT " + std::string(kReaderFiles[4]) + ":" + std::to_string(plantedLine) +
                                " docs path literal \"docs/lab/x.md\""),
                 "the planted literal is reported with file, line and literal");
    }
    // MG-1042 FR-011: the planted kit source, put into the kit folder and into a new subfolder of it, is reported both
    // times with the file and line of its literal (line 4 of the fixture).
    {
        const auto planted = readText(ctx.root / "tests/evidence/kit/planted/planted_docs_reader.cpp.txt");
        c.expect("kit-fixture-read", planted.has_value(), "tests/evidence/kit/planted/planted_docs_reader.cpp.txt");
        for (const std::string rel : {"tools/evidence/kit/planted_docs_reader.cpp",
                                      "tools/evidence/kit/planted_folder/planted_docs_reader.cpp"}) {
            TempTree t("docs-reads-kit");
            copyScanned(ctx, t);
            t.write(rel, planted.value_or(""));
            Context kit_ctx = ctx;
            kit_ctx.root = t.root();
            const auto o = runCaptured(run, kit_ctx);
            c.expect("kit-planted-literal-caught " + rel,
                     o.exit == kExitDefects &&
                         o.contains("DEFECT " + rel + ":4 docs path literal \"docs/lab/planted/briefs.md\"") &&
                         o.contains(", 1 docs literals ("),
                     "the planted kit literal is reported with file, line and literal");
        }
    }
    // A tree whose kit folder is gone is exit 2, never a pass over the readers alone.
    {
        TempTree t("docs-reads-no-kit");
        for (const auto rel : kReaderFiles) t.write(rel, "int a;\n");
        Context noKit = ctx;
        noKit.root = t.root();
        const auto o = runCaptured(run, noKit);
        c.expect("missing-kit-exit-2", o.exit == kExitError && o.contains("no source file under tools/evidence/kit"));
    }
    // A comment citing a docs file without a string literal is allowed.
    {
        const auto lits = docsLiterals("// see docs/lab/x.md\nint a;\n");
        c.expect("comment-allowed", lits.empty());
    }
    // An unreadable reader file is exit 2.
    {
        TempTree t("docs-reads-missing");
        t.write("tools/evidence/kit/a.cpp", "int a;\n");
        Context missing = ctx;
        missing.root = t.root();
        const auto o = runCaptured(run, missing);
        c.expect("missing-file-exit-2", o.exit == kExitError && o.contains("docs reads: cannot read "));
    }
}

}  // namespace

MG_REPO_CHECK(docs_reads, "docs-reads",
              "MG-1022, MG-1042: the studio research readers and the kit sources name no docs/ path (inputs are explicit)",
              run, selfTest);

}  // namespace mg::repo_check
