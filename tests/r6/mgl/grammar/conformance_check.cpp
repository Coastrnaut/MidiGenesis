// MG-724 (R6-166) core.r6_mgl_grammar_conformance: the generated MGL grammar table agrees with the lexer and the parser.
//   mg_core_tests r6_mgl_grammar_conformance ROOT
// C1 every lexer keyword is a double-quoted terminal of some production; C2 every double-quoted alphabetic terminal is a
// lexer keyword and no single-quoted identifier value is one; C3 every production has a sentence; C4 every sentence parses
// in its context with 0 errors; C5 the sentences of a production together contain every keyword of its right-hand side;
// C6 every name used in a right-hand side is a production or token class and every production is reachable from a start
// symbol; C7 AST nodes are structs of include/midigenesis/mgl/ast.h; C8 every code occurs as a string literal in
// src/mgl/*.cpp; C9 terminal examples lex to their class and match the pattern; C10 the plan item 004 songs parse and lead their
// statements with first keywords of statement productions. A self-check plants one defect each for C1, C3, C4, C5, C6.
// mg_core only (Qt-free), offline, reads files under ROOT only.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/parser.h"

namespace {

using namespace mg::mgl;
namespace fs = std::filesystem;
using Productions = std::vector<GrammarProduction>;

const std::set<std::string> kTokenClasses = {"Integer", "Decimal", "Fraction", "String", "Identifier", "Symbol", "Keyword"};

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

bool isAlphaWord(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || (c >= '0' && c <= '9'); }) &&
           !(s[0] >= '0' && s[0] <= '9');
}

std::vector<std::string> rhsKeywords(const GrammarProduction& p) {
    std::vector<std::string> out;
    for (const auto& t : grammarRhsTerms(p.rhs))
        if (t.quote == '"' && isAlphaWord(t.text)) out.push_back(t.text);
    return out;
}

// Keyword tokens of a sentence (the sentence text alone, not its context).
std::set<std::string> sentenceKeywords(const std::string& s) {
    std::set<std::string> out;
    for (const auto& t : lex(s).tokens)
        if (t.kind == TokenKind::Keyword) out.insert(t.text);
    return out;
}

// Defects of a table; each line names the rule. `deep` adds C2, C7-C9 (need sources).
std::vector<std::string> checkTable(const Productions& ps, const std::string& astText, const std::string& srcText, bool deep,
                                    int* sentenceCount = nullptr, int* parsedCount = nullptr) {
    std::vector<std::string> d;
    const std::vector<std::string>& lexKw = keywords();
    const std::set<std::string> lexSet(lexKw.begin(), lexKw.end());
    const auto gk = grammarKeywords(ps);
    const std::set<std::string> gSet(gk.begin(), gk.end());
    for (const auto& k : lexKw)
        if (!gSet.count(k)) d.push_back("C1 missing keyword " + k);
    std::set<std::string> names;
    for (const auto& p : ps) names.insert(p.name);
    int sentences = 0, parsed = 0;
    for (const auto& p : ps) {
        for (const auto& t : grammarRhsTerms(p.rhs)) {
            if (deep && t.quote == '"' && isAlphaWord(t.text) && !lexSet.count(t.text))
                d.push_back("C2 keyword terminal is not a lexer keyword " + p.name + " " + t.text);
            if (deep && t.quote == '\'' && lexSet.count(t.text)) d.push_back("C2 identifier value is a lexer keyword " + p.name + " " + t.text);
            if (t.quote == 0 && !names.count(t.text) && !kTokenClasses.count(t.text)) d.push_back("C6 undefined " + t.text + " in " + p.name);
        }
        if (p.sentences.empty()) d.push_back("C3 no sentence " + p.name);
        std::set<std::string> used;
        for (const auto& s : p.sentences) {
            ++sentences;
            const auto r = parseText(grammarSentenceText(p, s));
            if (r.ok()) ++parsed;
            else {
                std::string code = "?";
                for (const auto& diag : r.diagnostics)
                    if (diag.severity == Severity::Error) { code = diag.code; break; }
                d.push_back("C4 sentence does not parse " + p.name + ": " + code + " in '" + s + "'");
            }
            const auto k = sentenceKeywords(s);
            used.insert(k.begin(), k.end());
        }
        for (const auto& k : rhsKeywords(p))
            if (!used.count(k)) d.push_back("C5 keyword not exercised " + p.name + " " + k);
        if (deep) {
            if (!p.ast.empty() && astText.find("struct " + p.ast + " {") == std::string::npos) d.push_back("C7 unknown AST node " + p.ast + " in " + p.name);
            for (const auto* list : {&p.codes, &p.follow})
                for (const auto& c : *list)
                    if (srcText.find("\"" + c + "\"") == std::string::npos) d.push_back("C8 unknown code " + c + " in " + p.name);
        }
    }
    // C6 reachability from the start symbols.
    std::set<std::string> seen;
    std::vector<std::string> todo;
    for (const auto& p : ps)
        if (p.kind == "start") todo.push_back(p.name);
    while (!todo.empty()) {
        const std::string n = todo.back();
        todo.pop_back();
        if (!seen.insert(n).second) continue;
        for (const auto& p : ps)
            if (p.name == n)
                for (const auto& t : grammarRhsTerms(p.rhs))
                    if (t.quote == 0 && names.count(t.text)) todo.push_back(t.text);
    }
    for (const auto& p : ps)
        if (!seen.count(p.name)) d.push_back("C6 unreachable " + p.name);
    if (sentenceCount) *sentenceCount = sentences;
    if (parsedCount) *parsedCount = parsed;
    return d;
}

bool anyStartsWith(const std::vector<std::string>& d, const std::string& prefix) {
    return std::any_of(d.begin(), d.end(), [&](const std::string& s) { return s.rfind(prefix, 0) == 0; });
}

GrammarProduction* find(Productions& ps, const std::string& name) {
    for (auto& p : ps)
        if (p.name == name) return &p;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_grammar_conformance, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_grammar_conformance ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };
    const std::string astText = readFile(root / "include/midigenesis/mgl/ast.h");
    std::string srcText;
    for (const auto& e : fs::directory_iterator(root / "src/mgl"))
        if (e.path().extension() == ".cpp") srcText += readFile(e.path());
    if (astText.empty() || srcText.empty()) {
        std::fprintf(stderr, "r6_mgl_grammar_conformance: cannot read ast.h or src/mgl under %s\n", root.string().c_str());
        return 2;
    }

    const Productions& ps = grammarProductions();
    int sentences = 0, parsed = 0;
    for (const auto& d : checkTable(ps, astText, srcText, true, &sentences, &parsed)) fail(d);
    const auto gk = grammarKeywords(ps);
    std::size_t covered = 0;
    for (const auto& k : keywords())
        if (std::find(gk.begin(), gk.end(), k) != gk.end()) ++covered;

    // C9 terminal examples.
    for (const auto& t : grammarTerminals()) {
        if (t.examples.empty()) fail("C9 terminal without example " + t.name);
        std::regex re;
        try {
            re = std::regex(t.pattern, std::regex::ECMAScript);
        } catch (const std::regex_error&) {
            fail("C9 invalid pattern for " + t.name);
            continue;
        }
        for (const auto& ex : t.examples) {
            const auto r = lex(ex);
            if (!r.ok() || r.tokens.size() != 2 || tokenKindName(r.tokens[0].kind) != t.name)
                fail("C9 example '" + ex + "' does not lex to one " + t.name + " token");
            if (!std::regex_match(ex, re)) fail("C9 example '" + ex + "' does not match the " + t.name + " pattern");
        }
    }

    // C10 plan item 004 songs.
    std::set<std::string> statementLeads;
    for (const auto& p : ps)
        if (p.kind == "statement" || p.kind == "start") {
            const auto k = rhsKeywords(p);
            if (!k.empty()) statementLeads.insert(k.front());
        }
    int songs = 0, songsOk = 0;
    const fs::path songDir = root / "tests/fixtures/r6/main/songs";
    std::vector<fs::path> files;
    if (fs::is_directory(songDir))
        for (const auto& e : fs::directory_iterator(songDir))
            if (e.path().extension() == ".mgl") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (const auto& f : files) {
        ++songs;
        const std::string text = readFile(f);
        const auto r = parseText(text);
        bool ok = r.ok();
        if (!ok) fail("C10 song does not parse " + f.filename().string());
        // A statement starts at the first token and after every token that closes a top-level statement; approximate it
        // by keywords at brace depth 0 that are statement keywords of the parser.
        const auto lx = lex(text);
        int depth = 0;
        for (std::size_t i = 0; i < lx.tokens.size(); ++i) {
            const auto& t = lx.tokens[i];
            if (t.kind == TokenKind::LBrace) ++depth;
            else if (t.kind == TokenKind::RBrace) --depth;
            else if (depth == 0 && t.kind == TokenKind::Keyword && t.loc.column == 1 && !statementLeads.count(t.text)) {
                ok = false;
                fail("C10 statement keyword " + t.text + " of " + f.filename().string() + " leads no statement production");
            }
        }
        if (ok) ++songsOk;
    }
    if (songs != 24) fail("C10 expected 24 R6-004 songs, found " + std::to_string(songs));

    // Self-check: one planted defect per rule.
    int planted = 0, detected = 0;
    auto plant = [&](const std::string& label, const std::string& prefix, const std::function<void(Productions&)>& mutate) {
        ++planted;
        Productions copy = ps;
        mutate(copy);
        const auto d = checkTable(copy, astText, srcText, false);
        if (anyStartsWith(d, prefix)) ++detected;
        else fail("planted defect not detected: " + label);
    };
    plant("missing keyword VOICING", "C1 missing keyword VOICING", [](Productions& c) {
        for (auto& p : c) {
            std::string& r = p.rhs;
            for (auto pos = r.find("\"VOICING\""); pos != std::string::npos; pos = r.find("\"VOICING\"")) r.replace(pos, 9, "'VOICING'");
        }
    });
    plant("production without sentence", "C3 no sentence tempo", [](Productions& c) {
        if (auto* p = find(c, "tempo")) p->sentences.clear();
    });
    plant("sentence that does not parse", "C4 sentence does not parse tempo", [](Productions& c) {
        if (auto* p = find(c, "tempo")) p->sentences.push_back("TEMPO AT");
    });
    plant("keyword not exercised", "C5 keyword not exercised tempo BPM", [](Productions& c) {
        if (auto* p = find(c, "tempo")) p->sentences = {"TEMPO 90"};
    });
    plant("dangling non-terminal", "C6 undefined no_such_rule", [](Productions& c) {
        if (auto* p = find(c, "tempo")) p->rhs += " , [ no_such_rule ]";
    });

    if (failures) {
        std::fprintf(stderr, "r6_mgl_grammar_conformance: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_grammar_conformance: OK keywords %zu/%zu productions %zu sentences %d parsed %d/%d songs %d/%d planted %d/%d\n",
                covered, keywords().size(), ps.size(), sentences, parsed, sentences, songsOk, songs, detected, planted);
    return 0;
}
