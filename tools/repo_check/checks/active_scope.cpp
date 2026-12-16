// active-scope (CTest governance.active_scope, governance.active_scope_negative): MG-138 removed specialized
// neural-model scope must not reappear in active paths. Port of scripts/scope_check.py (MG-836) with the same
// folders, file names, suffixes, exclusions, allowlist and output; the term list is read from
// tools/repo_check/data/removed-model-terms.txt (also read by the docs-check subcommand), so no source file names the terms.
// Output: one `SCOPE <path>:<line> <term>` line per hit, then a summary. Exit 0 clean, 1 violations, 2 IO error.
#include <algorithm>
#include <iostream>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kTermsFile = "tools/repo_check/data/removed-model-terms.txt";

const std::vector<std::string> kIncludeDirs = {"src", "include", "plugins", "scripts", "tests", "cmake", ".github",
                                               "docs/guides", "docs/licenses", "docs/lab/engineering/research", "tools/repo_check/data/research",
                                               "docs/architecture", "examples"};
const std::vector<std::string> kIncludeFiles = {"README.md", "CLAUDE.md", "CMakeLists.txt", "CMakePresets.json"};
const std::set<std::string> kTextSuffixes = {".cpp", ".h", ".hpp", ".c", ".py", ".ps1", ".cmake", ".txt",
                                             ".json", ".md", ".yml", ".yaml", ".in"};
// Generated historical views and the term list itself are excluded; everything else needs a justified allowlist entry.
const std::set<std::string> kExcluded = {
    "docs/lab/engineering/reports/feature-evidence.md",  // generated index of all features incl. round-1 history
    // Generated from the ledger by mg_ledger (backlog --write, baseline report); they list the titles of the round-1
    // features MG-070..075 and of the backlog items that extend them. They moved under tests/resources/generated with
    // the generated-pages move (MG-1112), which brought them into the scanned folders.
    "tests/resources/generated/engineering/backlog/backlog.md",
    "tests/resources/generated/engineering/rounds/round2/baseline.md",
    kTermsFile,                                          // must name the banned terms
    // The Python check and its harness named the terms; excluded as before so the parity run beside them (before their
    // deletion in the same commit, MG-836) compares like with like.
    "scripts/scope_check.py",
    "tests/scripts/test_scope_check.py",
};
const std::vector<std::pair<std::string, std::string>> kAllowlist = {
    {"CLAUDE.md", "states the removal rule for agents"},
    {"docs/lab/engineering/research/round2-musical-intelligence.md", "round-2 policy statement naming the removed scope"},
    {"tests/fixtures/style-bands/literature/C13.json",
     "pinned literature record (sha256 in pins.json) quoting a paper that compares outputs of a removed model family"},
};

std::optional<std::vector<std::string>> loadTerms(const fs::path& root) {
    const auto text = readText(root / kTermsFile);
    if (!text) return std::nullopt;
    std::vector<std::string> terms;
    for (const auto& line : splitLines(*text)) {
        const std::string t = asciiLower(trim(line));
        if (!t.empty()) terms.push_back(t);
    }
    return terms;
}

bool allowlisted(const std::string& rel) {
    return std::any_of(kAllowlist.begin(), kAllowlist.end(), [&](const auto& a) { return a.first == rel; });
}

int run(const Context& ctx) {
    const auto terms = loadTerms(ctx.root);
    if (!terms || terms->empty()) {
        std::cout << "cannot read the term list " << kTermsFile << "\n";
        return kExitError;
    }
    std::vector<std::string> candidates;
    for (const auto& rel : listFiles(ctx.root, ctx.files)) {
        const bool inDir = std::any_of(kIncludeDirs.begin(), kIncludeDirs.end(),
                                       [&](const std::string& d) { return rel.rfind(d + "/", 0) == 0; });
        const bool inFiles = std::find(kIncludeFiles.begin(), kIncludeFiles.end(), rel) != kIncludeFiles.end();
        if ((inDir && kTextSuffixes.count(asciiLower(pySuffix(rel)))) || inFiles) candidates.push_back(rel);
    }
    std::vector<std::string> problems;
    int scanned = 0;
    for (const auto& rel : candidates) {
        if (kExcluded.count(rel) || allowlisted(rel) || ("/" + rel).find("/build/") != std::string::npos ||
            rel.rfind(".claude/", 0) == 0)
            continue;
        ++scanned;
        const auto text = readText(ctx.root / pathFromUtf8(rel));
        if (!text) {
            std::cout << "cannot read " << rel << "\n";
            return kExitError;
        }
        int n = 0;
        for (const auto& line : splitLines(*text)) {
            ++n;
            const std::string low = asciiLower(line);
            for (const auto& t : *terms)
                if (low.find(t) != std::string::npos) problems.push_back("SCOPE " + rel + ":" + std::to_string(n) + " " + t);
        }
    }
    for (const auto& p : problems) std::cout << p << "\n";
    if (!problems.empty()) {
        std::cout << problems.size() << " active-scope violation(s) in " << scanned << " files scanned\n";
        return kExitDefects;
    }
    std::cout << "active scope clean (" << scanned << " files scanned; " << kAllowlist.size()
              << " allowlisted with justification)\n";
    return kExitOk;
}

// ---- planted cases (the former tests/scripts/test_scope_check.py), terms taken from the data file ----

std::string capitalised(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 'a' + 'A');
    return s;
}

std::string upper(std::string s) {
    for (auto& ch : s)
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    return s;
}

void selfTest(Cases& c, const Context& ctx) {
    const auto termsOpt = loadTerms(ctx.root);
    c.expect("terms", termsOpt && termsOpt->size() >= 10, "term list missing or too short");
    if (!termsOpt || termsOpt->size() < 10) return;
    const auto& terms = *termsOpt;
    std::string termsText;
    for (const auto& t : terms) termsText += t + "\n";

    const auto plant = [&](TempTree& t) {
        t.write(kTermsFile, termsText);
        t.write("src/ok.cpp", "int composeSong();\n");
    };
    const auto runOn = [&](const TempTree& t) {
        Context planted;
        planted.root = t.root();
        return runCaptured(&run, planted);
    };
    {
        TempTree t("scope_clean");
        plant(t);
        const auto o = runOn(t);
        c.expect("clean-tree-passes", o.exit == 0 && o.contains("active scope clean"), "clean tree did not pass");
    }
    struct Violation {
        const char* name;
        std::string rel, text, term;
    };
    const std::vector<Violation> violations = {
        {"model-name-in-source", "src/x.cpp", "// uses " + capitalised(terms[0]) + " here\n", terms[0]},
        {"adapter-class-in-header", "include/midigenesis/y.h", "class " + capitalised(terms[8]) + ";\n", terms[8]},
        {"tokenizer-call", "src/z.cpp", "mg::ai::" + capitalised(terms[9]) + " cfg; auto back = " + terms[11] + "t, cfg);\n",
         terms[9]},
        {"json-data-entry", "tests/fixtures/extra.json", "{\"name\": \"" + capitalised(terms[6]) + " RealTime\"}\n", terms[6]},
        {"user-docs", "docs/guides/g.md", "Try " + upper(terms[3]) + " for infill.\n", terms[3]},
    };
    for (const auto& v : violations) {
        TempTree t("scope_bad");
        plant(t);
        t.write(v.rel, v.text);
        const auto o = runOn(t);
        c.expect(v.name, o.exit == 1 && o.contains("SCOPE " + v.rel + ":1 " + v.term),
                 "expected exit 1 and a SCOPE line naming " + v.rel);
    }
    {
        TempTree t("scope_allowed");
        plant(t);
        t.write("specs/001-x/spec.md", capitalised(terms[0]) + " history\n");
        t.write("docs/lab/engineering/rounds/archive/old.json", "{\"name\": \"" + upper(terms[1]) + "\"}\n");
        t.write(".autonomy/log.txt", terms[5] + "\n");
        t.write("CLAUDE.md","LABEL = \"real " + capitalised(terms[0]) + " inference\"\n");
        t.write("src/build/generated.cpp", "// " + terms[0] + "\n");
        const auto o = runOn(t);
        c.expect("excluded-and-allowlisted-paths-pass", o.exit == 0, "excluded or allowlisted path was flagged");
    }
    {
        TempTree t("scope_tokenize");
        plant(t);
        t.write("src/lexer.cpp", "std::vector<Token> tokenize(std::string_view src);\n");
        const auto o = runOn(t);
        c.expect("tokenize-identifier-is-not-a-false-positive", o.exit == 0, "generic tokenize( was flagged");
    }
    {
        TempTree t("scope_noterms");
        t.write("src/ok.cpp", "int x;\n");
        const auto o = runOn(t);
        c.expect("missing-term-list-is-an-error", o.exit == 2, "missing term list did not exit 2");
    }
}

}  // namespace

MG_REPO_CHECK(active_scope, "active-scope", "MG-138 removed neural-model scope absent from active paths", run, selfTest);

}  // namespace mg::repo_check
