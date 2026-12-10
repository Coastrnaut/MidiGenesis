// mgl-grammar-doc (CTest docs.mgl_grammar_complete, docs.mgl_grammar_complete_negative; MG-149, batch R6-277 /
// MG-853, was scripts/check_mgl_grammar_doc.py).
//
// Checks docs/mgl/grammar.md against the MGL lexer:
//   G1 every reserved keyword of the kKeywords list in src/mgl/lexer.cpp appears in grammar.md as `KEYWORD`
//   G2 every row of the "## Keyword index" table names a lexer keyword (no stale or invented keyword), each once,
//      and the table lists every lexer keyword
//   G3 with --midigenesis, every fenced `mgl` example validates with `midigenesis mgl validate` (exit 0)
//   mg_repo_check mgl-grammar-doc [--root DIR] [--midigenesis EXE] [--self-test] [--work DIR --round N]
// G3 runs the built CLI through the job driver tests/repo_check/drivers/r6-277-jobs.cmake (checks/doc_jobs.h);
// mg_repo_check itself starts no process. Output: 'ERROR G<n> ...' per defect, then
// 'mgl grammar doc: OK keywords=N examples=M validated=V' or a failure summary. Exit 0 OK, 1 defects, 2 missing input.
// --self-test injects one defect per rule into a scratch copy and expects each to be detected
// ('mgl grammar doc selftest: all N defects detected'). Portable standard C++20; no network.
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "checks/doc_jobs.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using std::string;
using std::vector;

const char* const kLexer = "src/mgl/lexer.cpp";
const char* const kDoc = "docs/mgl/grammar.md";

vector<string> lexerKeywords(const string& text) {
    static const std::regex list(R"(kKeywords\s*=\s*\{([\s\S]*?)\};)");
    static const std::regex word(R"x("([A-Z][A-Z0-9_]*)")x");
    std::smatch m;
    if (!std::regex_search(text, m, list)) return {};
    const string body = m[1].str();
    vector<string> out;
    for (std::sregex_iterator it(body.begin(), body.end(), word), end; it != end; ++it) out.push_back((*it)[1].str());
    return out;
}

// ^```(\S*)\s*$ on one line: the info word, or nullopt when the line is no such fence.
std::optional<string> fenceInfo(const string& line) {
    if (line.rfind("```", 0) != 0) return std::nullopt;
    std::size_t i = 3;
    while (i < line.size() && !docjobs::isSpace(line[i])) ++i;
    const string info = line.substr(3, i - 3);
    for (std::size_t k = i; k < line.size(); ++k)
        if (!docjobs::isSpace(line[k])) return std::nullopt;
    // `\S*` is greedy and may contain backticks; "```" alone gives "".
    return info;
}

struct Block {
    int line = 0;
    string text;
};

vector<Block> mglBlocks(const string& doc) {
    vector<Block> blocks;
    std::optional<vector<string>> cur;
    int start = 0, n = 0;
    for (const auto& line : splitLines(doc)) {
        ++n;
        if (!cur) {
            const auto info = fenceInfo(line);
            if (info && *info == "mgl") {
                cur.emplace();
                start = n;
            }
        } else if (py::strip(line) == "```") {
            blocks.push_back({start, docjobs::join(*cur, "\n") + "\n"});
            cur.reset();
        } else {
            cur->push_back(line);
        }
    }
    return blocks;
}

vector<string> indexRows(const string& doc) {
    static const std::regex row(R"(^\|\s*`([A-Z][A-Z0-9_]*)`\s*\|)");
    vector<string> rows;
    bool inside = false;
    for (const auto& line : splitLines(doc)) {
        if (line.rfind("## ", 0) == 0) {
            inside = py::strip(line) == "## Keyword index";
            continue;
        }
        std::smatch m;
        if (inside && std::regex_search(line, m, row)) rows.push_back(m[1].str());
    }
    return rows;
}

struct Result {
    int exitCode = -1;  // >= 0: the check ended early with this exit (missing input)
    vector<string> errors;
    std::size_t keywords = 0, blocks = 0;
};

// One evaluation of root; G3 results come from jobs (ids prefixed by ns, files under the job work folder).
Result check(const fs::path& root, const std::optional<string>& midigenesis, docjobs::Jobs& jobs, const string& ns) {
    Result res;
    bool okLex = false, okDoc = false;
    const string lex = docjobs::universal(docjobs::readBytes(root / kLexer, &okLex));
    const string doc = docjobs::universal(docjobs::readBytes(root / kDoc, &okDoc));
    std::error_code ec;
    if (!okLex || !okDoc || !fs::is_regular_file(root / kLexer, ec) || !fs::is_regular_file(root / kDoc, ec)) {
        std::cout << "mgl grammar doc: cannot read input: " << (okLex ? kDoc : kLexer) << "\n";
        res.exitCode = kExitError;
        return res;
    }
    const auto kws = lexerKeywords(lex);
    if (kws.empty()) {
        std::cout << "mgl grammar doc: no kKeywords list found in " << kLexer << "\n";
        res.exitCode = kExitError;
        return res;
    }
    for (const auto& kw : kws)
        if (doc.find("`" + kw + "`") == string::npos)
            res.errors.push_back(string("ERROR G1 ") + kDoc + ": lexer keyword " + kw + " is not documented (expected `" + kw + "`)");
    const std::set<string> kwSet(kws.begin(), kws.end());
    std::set<string> seen;
    for (const auto& r : indexRows(doc)) {
        if (!kwSet.count(r)) res.errors.push_back(string("ERROR G2 ") + kDoc + ": keyword index row `" + r + "` is not a lexer keyword");
        if (seen.count(r)) res.errors.push_back(string("ERROR G2 ") + kDoc + ": keyword index row `" + r + "` is listed twice");
        seen.insert(r);
    }
    for (const auto& kw : kws)
        if (!seen.count(kw)) res.errors.push_back(string("ERROR G2 ") + kDoc + ": keyword index has no row for " + kw);
    const auto blocks = mglBlocks(doc);
    if (midigenesis) {
        int i = 0;
        for (const auto& b : blocks) {
            ++i;
            const string id = ns + "g3-" + std::to_string(i);
            bool fresh = false;
            const fs::path dir = jobs.enabled() ? jobs.scratch(ns + "mgl", &fresh) : fs::path();
            const fs::path plan = dir / ("example_" + std::to_string(i) + ".mgl");
            if (jobs.enabled() && !jobs.has(id)) docjobs::writeBytes(plan, b.text);
            const auto r = jobs.get(id, dir, {*midigenesis, "mgl", "validate", utf8(plan)}, 120);
            if (!r) continue;
            if (r->timeout || r->startFailed) {
                res.errors.push_back(string("ERROR G3 ") + kDoc + ":" + std::to_string(b.line) + ": cannot run midigenesis: " + r->rcText);
                continue;
            }
            if (r->exit != 0) {
                const string both = py::strip(docjobs::universal(docjobs::decodeReplace(r->out) + docjobs::decodeReplace(r->err)));
                auto detail = splitLines(both);
                if (detail.size() > 3) detail.resize(3);
                res.errors.push_back(string("ERROR G3 ") + kDoc + ":" + std::to_string(b.line) + ": example does not validate (exit " +
                                     std::to_string(r->exit) + "): " + docjobs::join(detail, " / "));
            }
        }
    }
    res.keywords = kws.size();
    res.blocks = blocks.size();
    return res;
}

struct Options {
    std::optional<string> midigenesis;
    docjobs::Jobs jobs;
};

Options parse(const Context& ctx) {
    vector<string> args = ctx.args;
    Options o;
    o.jobs = docjobs::Jobs::fromArgs(args);
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == "--midigenesis") o.midigenesis = args[++i];
    return o;
}

int needDriver() {
    std::cout << "mgl-grammar-doc: program runs need the CMake driver (--work)\n";
    return kExitError;
}

int run(const Context& ctx) {
    Options o = parse(ctx);
    const Result res = check(ctx.root, o.midigenesis, o.jobs, "");
    if (res.exitCode >= 0) return res.exitCode;
    if (o.jobs.missingDriver()) return needDriver();
    if (o.jobs.pending()) return o.jobs.flush();
    for (const auto& e : res.errors) std::cout << e << "\n";
    if (!res.errors.empty()) {
        std::cout << "mgl grammar doc: FAILED " << res.errors.size() << " defects (keywords=" << res.keywords
                  << " examples=" << res.blocks << ")\n";
        return kExitDefects;
    }
    std::cout << "mgl grammar doc: OK keywords=" << res.keywords << " examples=" << res.blocks
              << " validated=" << (o.midigenesis ? res.blocks : 0) << "\n";
    return kExitOk;
}

// re.sub(rf"`{victim}`", victim.lower(), doc)
string lowerTicked(const string& doc, const string& victim) {
    string low = victim;
    for (auto& ch : low)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return docjobs::replaceAll(doc, "`" + victim + "`", low);
}

string replaceFirst(const string& s, const string& from, const string& to) {
    const auto at = s.find(from);
    return at == string::npos ? s : s.substr(0, at) + to + s.substr(at + from.size());
}

// Self-test: in the driver run (--work and --midigenesis) all four cases, otherwise G1/G2 only (the global
// `mg_repo_check self-test` has no driver).
void selfTest(Cases& c, const Context& ctx) {
    Options o = parse(ctx);
    const string lex = docjobs::universal(docjobs::readBytes(ctx.root / kLexer));
    const string doc = docjobs::universal(docjobs::readBytes(ctx.root / kDoc));
    const auto kws = lexerKeywords(lex);
    if (kws.empty()) {
        c.expect("lexer keywords", false, "no kKeywords list in the repository lexer");
        return;
    }
    const bool withG3 = o.midigenesis && o.jobs.enabled();
    const string victim = std::find(kws.begin(), kws.end(), "LENGTH") != kws.end() ? "LENGTH" : kws.front();
    struct Plant {
        string rule, lex, doc;
    };
    vector<Plant> plants = {
        {"G1", lex, lowerTicked(doc, victim)},
        {"G2", lex, replaceFirst(doc, "| `VOICING` |", "| `VOICING` |\n| `SWING` | invented |")},
        {"G2", replaceFirst(lex, "\"VOICING\"}", "\"VOICING\", \"ZEBRA\"}"), doc + "\nThe `ZEBRA` keyword.\n"},
    };
    if (withG3) plants.push_back({"G3", lex, replaceFirst(doc, "```mgl\nMGL 1\n", "```mgl\nMGL 1\nTRACK {\n")});
    std::optional<TempTree> temp;
    if (!o.jobs.enabled()) temp.emplace("mgl_grammar");
    const fs::path base = o.jobs.enabled() ? o.jobs.work() / "self" : temp->root();
    vector<std::pair<string, bool>> verdicts;
    int idx = 0;
    for (const auto& p : plants) {
        ++idx;
        const fs::path t = base / ("case" + std::to_string(idx));
        docjobs::writeBytes(t / kLexer, p.lex);
        docjobs::writeBytes(t / kDoc, p.doc);
        const Result res = check(t, withG3 ? o.midigenesis : std::nullopt, o.jobs, "case" + std::to_string(idx) + "-");
        bool hit = false;
        for (const auto& e : res.errors) hit = hit || e.rfind("ERROR " + p.rule + " ", 0) == 0;
        verdicts.emplace_back(p.rule, hit);
    }
    if (o.jobs.pending()) std::exit(o.jobs.flush());  // the driver runs the G3 validations and calls again
    int detected = 0;
    for (const auto& [rule, hit] : verdicts) {
        if (hit) ++detected;
        else std::cout << "selftest: injected " << rule << " defect not detected\n";
        c.expect("injected " + rule, hit);
    }
    if (detected == static_cast<int>(verdicts.size()))
        std::cout << "mgl grammar doc selftest: all " << detected << " defects detected\n";
    else
        std::cout << "mgl grammar doc selftest: " << detected << "/" << verdicts.size() << " defects detected\n";
}

}  // namespace

MG_REPO_CHECK(mgl_grammar_doc, "mgl-grammar-doc", "MG-149: grammar reference names every lexer keyword, examples validate",
              run, selfTest);

}  // namespace mg::repo_check
