// docs-reads (CTest governance.r8_reader_docs_reads, MG-1022, Round 8 F07-4, R8F07-AC04 part): the research readers
// of the studio take their inputs from explicit options and name no path under docs/. This check scans the reader
// sources for a string literal that starts with `docs/` (a hard-coded docs path) and reports each one:
//   DEFECT <file>:<line> docs path literal "<literal>"
// Pass line: `docs reads: <n> files, 0 docs literals`. A comment that cites a docs file is not a literal and is
// allowed. A wider product scan belongs to F42 (R8F42-AC02). Exit 2 when a scanned file cannot be read.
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

int scan(const fs::path& root, const std::vector<std::string_view>& files) {
    Reporter rep;
    std::size_t literals = 0;
    for (const auto rel : files) {
        const auto text = readText(root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "docs reads: cannot read " << rel << "\n";
            return kExitError;
        }
        for (const auto& [line, literal] : docsLiterals(*text)) {
            ++literals;
            rep.defect(std::string(rel), line, "docs path literal \"" + literal + "\"");
        }
    }
    const int rc = rep.finish();
    if (rc == kExitOk) std::cout << "docs reads: " << files.size() << " files, 0 docs literals\n";
    else std::cout << "docs reads: " << files.size() << " files, " << literals << " docs literal(s)\n";
    return rc;
}

int run(const Context& ctx) { return scan(ctx.root, std::vector<std::string_view>(kReaderFiles.begin(), kReaderFiles.end())); }

void selfTest(Cases& c, const Context& ctx) {
    // The real reader files pass.
    {
        const auto o = runCaptured(run, ctx);
        c.expect("real-tree-passes", o.exit == kExitOk && o.contains("docs reads: 7 files, 0 docs literals"),
                 "the reader files name no docs path");
    }
    // A planted copy of a reader with one docs literal fails, naming the file, the line and the literal.
    {
        TempTree t("docs-reads");
        const auto original = readText(ctx.root / pathFromUtf8(kReaderFiles[4]));
        std::string planted = original ? *original : std::string();
        planted += "\nconstexpr const char* kPlanted = \"docs/lab/x.md\";\n";
        t.write(kReaderFiles[4], planted);
        int plantedLine = 1;
        for (char ch : planted)
            if (ch == '\n') ++plantedLine;
        --plantedLine;  // the text ends with a newline: the literal is on the last line
        for (std::size_t i = 0; i < kReaderFiles.size(); ++i)
            if (i != 4) {
                const auto other = readText(ctx.root / pathFromUtf8(kReaderFiles[i]));
                t.write(kReaderFiles[i], other ? *other : std::string());
            }
        Context planted_ctx = ctx;
        planted_ctx.root = t.root();
        const auto o = runCaptured(run, planted_ctx);
        c.expect("planted-literal-caught",
                 o.exit == kExitDefects &&
                     o.contains("DEFECT " + std::string(kReaderFiles[4]) + ":" + std::to_string(plantedLine) +
                                " docs path literal \"docs/lab/x.md\""),
                 "the planted literal is reported with file, line and literal");
    }
    // A comment citing a docs file without a string literal is allowed.
    {
        const auto lits = docsLiterals("// see docs/lab/x.md\nint a;\n");
        c.expect("comment-allowed", lits.empty());
    }
    // An unreadable reader file is exit 2.
    {
        TempTree t("docs-reads-missing");
        Context missing = ctx;
        missing.root = t.root();
        const auto o = runCaptured(run, missing);
        c.expect("missing-file-exit-2", o.exit == kExitError);
    }
}

}  // namespace

MG_REPO_CHECK(docs_reads, "docs-reads",
              "MG-1022: the studio research readers name no docs/ path (inputs are explicit options)", run, selfTest);

}  // namespace mg::repo_check
