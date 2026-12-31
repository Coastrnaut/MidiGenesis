// MG-2689 Qt-free check: every statement of the built-in MGL grammar is either shown by the model reference (both texts: the
// lint-clean one people, MCP clients and plan prompts get, and the older one kept for earlier prompt versions) or on the recorded grammar-page-only list and described by docs/mgl/grammar.md
// (specs/2689-mg-2689-extends-mg-724-machine-readable-mgl-text-grammar-generated-f). Usage: model_reference_statements_check
// REPO. Prints one line per statement and text, then "mgl_model_reference_statements: OK" only when main passes and the four
// planted inputs (an extra statement, a list entry the page does not describe, a stale list entry, a list entry that is no
// statement) are each rejected.
#include "mg_test_main.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/reference_coverage.h"

namespace {
using namespace mg::mgl;

struct Statement {
    std::string production, keyword;
};

// The alternatives of the `statement` production, each with the first quoted keyword of its own production.
std::vector<Statement> statementKeywords(const std::vector<GrammarProduction>& productions) {
    std::vector<Statement> out;
    for (const auto& p : productions) {
        if (p.name != "statement") continue;
        for (const auto& term : grammarRhsTerms(p.rhs)) {
            if (term.quote != 0) continue;
            Statement s{term.text, ""};
            for (const auto& q : productions)
                if (q.name == term.text)
                    for (const auto& t : grammarRhsTerms(q.rhs))
                        if (t.quote != 0 && s.keyword.empty() && !t.text.empty() && std::isalpha(static_cast<unsigned char>(t.text[0])))
                            s.keyword = t.text;  // the leading word, quoted either way ('SCALE' is read as a word)
            out.push_back(s);
        }
    }
    return out;
}

std::string firstWord(const std::string& line) {
    std::size_t a = line.find_first_not_of(' ');
    if (a == std::string::npos) return "";
    std::size_t b = line.find_first_of(" ;{", a);
    return line.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

// Shown as a statement: inside a ```mgl fence a line whose first word is the keyword; outside, a rule line ("- ") whose
// first word, ignoring backticks, is the keyword.
bool shownInReference(const std::string& text, const std::string& keyword) {
    std::istringstream in(text);
    std::string line;
    bool fence = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("```", 0) == 0) {
            fence = !fence && line.rfind("```mgl", 0) == 0;
            continue;
        }
        if (fence && firstWord(line) == keyword) return true;
        if (!fence && line.rfind("- ", 0) == 0) {
            std::string rest = line.substr(2);
            std::erase(rest, '`');
            if (firstWord(rest) == keyword) return true;
        }
    }
    return false;
}

// Described: a line that starts (after spaces) with the production name, then spaces, '=', spaces, the quoted keyword.
bool describedOnPage(const std::string& page, const std::string& production, const std::string& keyword) {
    std::istringstream in(page);
    std::string line;
    while (std::getline(in, line)) {
        std::size_t at = line.find_first_not_of(' ');
        if (at == std::string::npos || line.compare(at, production.size(), production) != 0) continue;
        at = line.find_first_not_of(' ', at + production.size());
        if (at == std::string::npos || line[at] != '=') continue;
        at = line.find_first_not_of(' ', at + 1);
        if (at == std::string::npos) continue;
        if (line.compare(at, keyword.size() + 2, "\"" + keyword + "\"") == 0 || line.compare(at, keyword.size() + 2, "'" + keyword + "'") == 0) return true;
    }
    return false;
}

// One line per statement; failures start with "FAIL".
std::vector<std::string> verdicts(const std::vector<Statement>& statements, const std::string& reference, const std::string& page,
                                  const std::vector<GrammarPageOnlyStatement>& list) {
    std::vector<std::string> out;
    const auto onList = [&](const std::string& k) {
        for (const auto& e : list)
            if (e.keyword == k) return true;
        return false;
    };
    for (const auto& s : statements) {
        const bool shown = shownInReference(reference, s.keyword), listed = onList(s.keyword);
        if (shown && listed) out.push_back("FAIL stale " + s.keyword + ": on the grammar-page-only list but the model reference shows it");
        else if (shown) out.push_back("statement " + s.keyword + " reference");
        else if (listed && describedOnPage(page, s.production, s.keyword)) out.push_back("statement " + s.keyword + " grammar_page");
        else if (listed)
            out.push_back("FAIL not_on_page " + s.keyword + ": on the grammar-page-only list but docs/mgl/grammar.md has no `" + s.production + " = \"" + s.keyword +
                          "\"` line");
        else
            out.push_back("FAIL missing " + s.keyword + ": not in the model reference and not on the grammar-page-only list (docs/mgl/grammar.md)");
    }
    for (const auto& e : list) {
        bool known = false;
        for (const auto& s : statements) known = known || s.keyword == e.keyword;
        if (!known) out.push_back("FAIL unknown_entry " + e.keyword + ": on the grammar-page-only list but no statement of the grammar");
    }
    return out;
}

bool failsWith(const std::vector<std::string>& lines, const std::string& kind, const std::string& keyword) {
    for (const auto& l : lines)
        if (l.rfind("FAIL " + kind + " " + keyword + ":", 0) == 0) return true;
    return false;
}

std::string readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

}  // namespace

MG_TEST_MAIN_ARGS(model_reference_statements_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: model_reference_statements_check REPO\n");
        return 2;
    }
    const std::string page = readFile(std::string(argv[1]) + "/docs/mgl/grammar.md");
    const std::string reference = modelReferenceLintClean();
    const auto statements = statementKeywords(grammarProductions());
    const auto& list = referenceGrammarPageOnly();
    int failures = 0;
    if (statements.empty() || page.empty()) {
        std::printf("FAIL the grammar table or docs/mgl/grammar.md gave no statement\n");
        ++failures;
    }
    const std::pair<const char*, std::string> texts[] = {{"lint-clean reference", reference}, {"earlier reference", modelReference()}};
    for (const auto& [name, text] : texts) {
        int reference_n = 0, page_n = 0;
        std::printf("%s\n", name);
        for (const auto& line : verdicts(statements, text, page, list)) {
            std::printf("%s\n", line.c_str());
            if (line.rfind("FAIL", 0) == 0) ++failures;
            reference_n += line.ends_with(" reference");
            page_n += line.ends_with(" grammar_page");
        }
        std::printf("%d statements: %d reference, %d grammar_page\n", static_cast<int>(statements.size()), reference_n, page_n);
        // The recorded numbers: whoever adds a statement decides where it is shown, and changes them here.
        if (statements.size() != 19 || reference_n != 14 || page_n != 5) {
            std::printf("FAIL count: 19 statements, 14 reference and 5 grammar_page expected\n");
            ++failures;
        }
    }
    // A rule line naming the order of statements shows none of them.
    if (shownInReference("- One statement per line, in this order: TEMPO, KEY, SECTION\n", "TEMPO")) {
        std::printf("FAIL the order line counts as showing TEMPO\n");
        ++failures;
    }
    // Planted inputs, on copies.
    auto extra = statements;
    extra.push_back({"foo", "FOO"});
    if (!failsWith(verdicts(extra, reference, page, list), "missing", "FOO")) {
        std::printf("FAIL the planted extra statement FOO is not rejected\n");
        ++failures;
    }
    std::string noScale;  // the page without its `scale = "SCALE" ...` grammar line
    {
        std::istringstream in(page);
        for (std::string line; std::getline(in, line);)
            if (!describedOnPage(line, "scale", "SCALE")) noScale += line + "\n";
    }
    if (!failsWith(verdicts(statements, reference, noScale, list), "not_on_page", "SCALE")) {
        std::printf("FAIL the page without its scale line is not rejected\n");
        ++failures;
    }
    auto stale = list;
    stale.push_back({"TEMPO", "planted"});
    if (!failsWith(verdicts(statements, reference, page, stale), "stale", "TEMPO")) {
        std::printf("FAIL the stale list entry TEMPO is not rejected\n");
        ++failures;
    }
    auto unknown = list;
    unknown.push_back({"BAZ", "planted"});
    if (!failsWith(verdicts(statements, reference, page, unknown), "unknown_entry", "BAZ")) {
        std::printf("FAIL the list entry BAZ, which is no statement, is not rejected\n");
        ++failures;
    }
    if (failures) std::printf("mgl_model_reference_statements: %d failures\n", failures);
    else std::printf("mgl_model_reference_statements: OK\n");
    return failures ? 1 : 0;
}
