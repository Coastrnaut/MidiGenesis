// retired-checks (CTest governance.r6_retired_checks_recorded; MG-867, R6-291): keeps the record of the retired Round
// 3-5 migration audits and R1/R2 frozen-history checks consistent.
//
//   mg_repo_check retired-checks [--root DIR] [--files FILE] [--self-test]
//
// Reads docs/lab/engineering/rounds/round6/retired-checks.md (one table row per retired CTest name: name, script,
// verdict, exit, output sha256, output, commit, script blob) and reports a defect when
//   - the set of recorded names is not the retired set (count and sha256 of the sorted names; this file names no
//     retired check, so it never trips its own reference scan), or a name is recorded twice;
//   - a field is empty or malformed (verdict pass|fail, integer exit, 64-hex sha256, output under
//     .autonomy/evidence/MG-867/retired/, 40-hex commit and script blob, script under scripts/ ending in .py);
//   - a stored output that is present no longer has the recorded sha256 in its LF text (owner 2026-12-05:
//     .autonomy/evidence/ is local only, not in git, so an absent output is not checked);
//   - a retired script still exists;
//   - a tracked file outside docs/lab/, specs/ and .autonomy/ names a retired script (its file stem as a whole word)
//     or a retired CTest name (the full name as a whole word).
// Output: DEFECT lines, then `retired checks: N records, M scripts, K defects`. Exit 0 OK, 1 defects, 2 unreadable
// record page. Read-only, offline, no process start.
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "repo_check.h"
#include "ledger/sha256.h"

namespace mg::repo_check {
namespace {

using std::string;
using std::vector;

const char* const RECORD = "docs/lab/engineering/rounds/round6/retired-checks.md";
const char* const OUTPUT_DIR = ".autonomy/evidence/MG-867/retired/";
const size_t kExpectedNames = 17;
const size_t kExpectedScripts = 7;
// sha256 of the 17 retired CTest names, sorted, joined with "\n" (the set the owner decision of 2026-12-04 retired).
const char* const kExpectedNamesSha256 = "fcdcb574bb9aa357b78cb33ee7c092d7d7f1986591bba249d212843420449ba5";
const char* const HISTORICAL[] = {"docs/lab/", "specs/", ".autonomy/"};

struct Row {
    int line = 0;
    string name, script, verdict, exit, sha, output, commit, blob;
};

bool isHex(const string& s, size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
bool isInt(const string& s) {
    size_t i = s.size() > 1 && s[0] == '-' ? 1 : 0;
    if (i >= s.size()) return false;
    for (; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}
bool isWordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
           static_cast<unsigned char>(c) >= 0x80;
}
string lfText(const string& s) {
    string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) out.push_back(s[i]);
    return out;
}
string stem(const string& script) {
    string base = script.substr(script.rfind('/') == string::npos ? 0 : script.rfind('/') + 1);
    const auto dot = base.rfind('.');
    return dot == string::npos ? base : base.substr(0, dot);
}

// Whole-word occurrences of `word` in `text`: first line number per hit line.
vector<int> wholeWordLines(const string& text, const string& word) {
    vector<int> lines;
    size_t at = 0;
    while ((at = text.find(word, at)) != string::npos) {
        const bool before = at > 0 && isWordChar(text[at - 1]);
        const size_t end = at + word.size();
        const bool after = end < text.size() && isWordChar(text[end]);
        if (!before && !after) {
            const int line = static_cast<int>(std::count(text.begin(), text.begin() + static_cast<long long>(at), '\n')) + 1;
            if (lines.empty() || lines.back() != line) lines.push_back(line);
        }
        at = end;
    }
    return lines;
}

struct Result {
    bool readable = true;
    size_t records = 0, scripts = 0;
    vector<string> defects;
};

Result evaluate(const fs::path& root, const vector<string>& files) {
    Result r;
    auto defect = [&](const string& file, int line, const string& text) {
        r.defects.push_back(file + ":" + std::to_string(line) + " " + text);
    };
    const auto page = readText(root / pathFromUtf8(RECORD));
    if (!page) {
        r.readable = false;
        r.defects.push_back(string(RECORD) + ":0 record page missing or unreadable");
        return r;
    }
    vector<Row> rows;
    for (const auto& tr : markdownTableRows(*page)) {
        if (tr.cells.empty() || tr.cells[0] == "CTest name") continue;
        Row row;
        row.line = tr.line;
        if (tr.cells.size() != 8) {
            defect(RECORD, tr.line, "row has " + std::to_string(tr.cells.size()) + " cells, expected 8 (a malformed record)");
            continue;
        }
        row.name = trim(tr.cells[0]);
        row.script = trim(tr.cells[1]);
        row.verdict = trim(tr.cells[2]);
        row.exit = trim(tr.cells[3]);
        row.sha = trim(tr.cells[4]);
        row.output = trim(tr.cells[5]);
        row.commit = trim(tr.cells[6]);
        row.blob = trim(tr.cells[7]);
        rows.push_back(row);
    }
    std::map<string, int> seen;
    std::set<string> scripts;
    vector<string> names;
    for (const auto& row : rows) {
        if (seen.count(row.name)) defect(RECORD, row.line, row.name + ": recorded twice");
        ++seen[row.name];
        names.push_back(row.name);
        auto bad = [&](const string& field, const string& why) {
            defect(RECORD, row.line, row.name + ": " + field + " " + why + " (a malformed record)");
        };
        if (row.name.empty()) bad("name", "is empty");
        if (row.script.rfind("scripts/", 0) != 0 || row.script.size() < 12 ||
            row.script.compare(row.script.size() - 3, 3, ".py") != 0)
            bad("script", "'" + row.script + "' is not a scripts/*.py path");
        if (row.verdict != "pass" && row.verdict != "fail") bad("verdict", "'" + row.verdict + "' is not pass or fail");
        if (!isInt(row.exit)) bad("exit", "'" + row.exit + "' is not an integer");
        if (!isHex(row.sha, 64)) bad("output sha256", "'" + row.sha + "' is not 64 hex digits");
        if (row.output.rfind(OUTPUT_DIR, 0) != 0 || row.output.size() <= std::string(OUTPUT_DIR).size())
            bad("output", "'" + row.output + "' is not under " + OUTPUT_DIR);
        if (!isHex(row.commit, 40)) bad("commit", "'" + row.commit + "' is not a 40 hex commit id");
        if (!isHex(row.blob, 40)) bad("script blob", "'" + row.blob + "' is not a 40 hex blob id");
        if (!row.script.empty()) scripts.insert(row.script);
        if (row.output.rfind(OUTPUT_DIR, 0) == 0 && isHex(row.sha, 64)) {
            const auto out = readText(root / pathFromUtf8(row.output));
            if (!out) {
                // local evidence not available (not in git): checked where present
            } else if (mgledger::sha256Hex(lfText(*out)) != row.sha)
                defect(row.output, 0, row.name + ": stored output sha256 " + mgledger::sha256Hex(lfText(*out)) +
                                          " differs from the recorded " + row.sha);
        }
    }
    vector<string> sorted = names;
    std::sort(sorted.begin(), sorted.end());
    sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
    string joined;
    for (size_t i = 0; i < sorted.size(); ++i) joined += (i ? "\n" : "") + sorted[i];
    if (sorted.size() != kExpectedNames || mgledger::sha256Hex(joined) != kExpectedNamesSha256)
        defect(RECORD, 0, std::to_string(sorted.size()) + " distinct names recorded; expected the " +
                              std::to_string(kExpectedNames) +
                              " retired CTest names (a retired check has no recorded result, or an unknown name is "
                              "recorded)");
    if (scripts.size() != kExpectedScripts)
        defect(RECORD, 0, std::to_string(scripts.size()) + " scripts recorded, expected " + std::to_string(kExpectedScripts));
    std::error_code ec;
    for (const auto& s : scripts)
        if (fs::exists(root / pathFromUtf8(s), ec)) defect(s, 0, "retired script still exists");
    // reference scan
    vector<string> words;
    for (const auto& s : scripts) words.push_back(stem(s));
    for (const auto& n : sorted) words.push_back(n);
    for (const auto& f : files) {
        bool historical = false;
        for (const char* h : HISTORICAL) historical = historical || f.rfind(h, 0) == 0;
        if (historical) continue;
        const auto text = readText(root / pathFromUtf8(f));
        if (!text || text->find('\0') != string::npos) continue;
        for (const auto& w : words)
            for (int line : wholeWordLines(*text, w))
                defect(f, line, "names the retired '" + w + "' (a remaining check still references a retired one)");
    }
    r.records = rows.size();
    r.scripts = scripts.size();
    return r;
}

int report(const Result& r) {
    for (const auto& d : r.defects) std::cout << "DEFECT " << d << "\n";
    std::cout << "retired checks: " << r.records << " records, " << r.scripts << " scripts, " << r.defects.size()
              << " defects\n";
    if (!r.readable) return kExitError;
    return r.defects.empty() ? kExitOk : kExitDefects;
}

int run(const Context& ctx) {
    if (!ctx.args.empty()) {
        std::cout << "retired-checks: unknown argument " << ctx.args.front() << "\n";
        return kExitError;
    }
    return report(evaluate(ctx.root, listFiles(ctx.root, ctx.files)));
}

// Planted cases on a copy of the record page and its stored outputs in a temporary tree.
void selfTest(Cases& c, const Context& ctx) {
    const auto page = readText(ctx.root / pathFromUtf8(RECORD));
    if (!page) {
        c.expect("record page readable", false, RECORD);
        return;
    }
    vector<string> outputs;
    for (const auto& tr : markdownTableRows(*page))
        if (tr.cells.size() == 8 && tr.cells[0] != "CTest name") outputs.push_back(trim(tr.cells[5]));
    string firstName, firstScript, firstOutput, firstSha;
    for (const auto& tr : markdownTableRows(*page))
        if (tr.cells.size() == 8 && tr.cells[0] != "CTest name") {
            firstName = trim(tr.cells[0]);
            firstScript = trim(tr.cells[1]);
            firstSha = trim(tr.cells[4]);
            firstOutput = trim(tr.cells[5]);
            break;
        }
    // Owner 2026-12-05: the stored outputs are local only (.autonomy/evidence/ is not in git). The fixture copies the
    // outputs present here; when the first one is absent it plants one and records its sha256 in the fixture page, so
    // the hash and line-ending cases still have a present output to check.
    string fixturePage = *page;
    std::optional<string> plantedFirst;
    if (!readText(ctx.root / pathFromUtf8(firstOutput)) && !firstSha.empty()) {
        plantedFirst = string("planted retired-check output\nsecond line\n");
        const auto at = fixturePage.find(firstSha);
        if (at != string::npos) fixturePage.replace(at, firstSha.size(), mgledger::sha256Hex(*plantedFirst));
    }
    auto build = [&](TempTree& t) {
        t.write(RECORD, fixturePage);
        vector<string> files = {RECORD};
        for (const auto& o : outputs) {
            if (o == firstOutput && plantedFirst) t.write(o, *plantedFirst);
            else if (const auto text = readText(ctx.root / pathFromUtf8(o))) t.write(o, *text);
            files.push_back(o);
        }
        return files;
    };
    auto has = [](const Result& r, const string& needle) {
        for (const auto& d : r.defects)
            if (d.find(needle) != string::npos) return true;
        return false;
    };
    {
        TempTree t("retired-clean");
        const Result r = evaluate(t.root(), build(t));
        c.expect("clean copy passes", r.defects.empty() && r.records == kExpectedNames && r.scripts == kExpectedScripts,
                 r.defects.empty() ? "" : r.defects.front());
    }
    {
        TempTree t("retired-missing-row");
        auto files = build(t);
        string p = fixturePage;
        const auto at = p.find("| " + firstName + " |");
        p.erase(at, p.find('\n', at) - at + 1);
        t.write(RECORD, p);
        c.expect("missing row", has(evaluate(t.root(), files), "a retired check has no recorded result"));
    }
    {
        TempTree t("retired-hash");
        auto files = build(t);
        t.write(firstOutput, readText(t.root() / pathFromUtf8(firstOutput)).value_or(string()) + "edited\n");
        c.expect("output hash mismatch", has(evaluate(t.root(), files), firstName + ": stored output sha256"));
    }
    {
        TempTree t("retired-crlf");
        auto files = build(t);
        string o = lfText(readText(t.root() / pathFromUtf8(firstOutput)).value_or(string())), crlf;
        for (char ch : o) {
            if (ch == '\n') crlf += '\r';
            crlf += ch;
        }
        t.write(firstOutput, crlf);
        c.expect("crlf checkout of an output accepted", evaluate(t.root(), files).defects.empty());
    }
    for (const auto& [label, from, to] :
         vector<std::tuple<string, string, string>>{{"malformed commit", " | 90d6852d4b5414047f331ab16eabcf3048beb0bf |", " |  |"},
                                                    {"malformed exit", " | pass | 0 |", " | pass | zero |"},
                                                    {"malformed verdict", " | pass | 0 |", " | maybe | 0 |"}}) {
        TempTree t("retired-malformed");
        auto files = build(t);
        string p = fixturePage;
        p.replace(p.find(from), from.size(), to);
        t.write(RECORD, p);
        c.expect(label, has(evaluate(t.root(), files), "(a malformed record)"));
    }
    {
        TempTree t("retired-script");
        auto files = build(t);
        t.write(firstScript, "print('old')\n");
        c.expect("retired script present", has(evaluate(t.root(), files), "retired script still exists"));
    }
    const string stemWord = stem(firstScript);
    {
        TempTree t("retired-live-ref");
        auto files = build(t);
        t.write("tests/x/CMakeLists.txt", "add_test(NAME a COMMAND python " + firstScript + ")\n");
        t.write("scripts/user.py", "import " + stemWord + "\n");
        t.write("tests/y.cmake", "set(T " + firstName + ")\n");
        files.insert(files.end(), {"tests/x/CMakeLists.txt", "scripts/user.py", "tests/y.cmake"});
        const Result r = evaluate(t.root(), files);
        c.expect("live reference (CMake)", has(r, "tests/x/CMakeLists.txt:1 names the retired '" + stemWord + "'"));
        c.expect("live reference (import)", has(r, "scripts/user.py:1 names the retired"));
        c.expect("live reference (test name)", has(r, "tests/y.cmake:1 names the retired '" + firstName + "'"));
    }
    {
        TempTree t("retired-hist-ref");
        auto files = build(t);
        for (const char* rel : {"docs/lab/notes.md", "specs/001-x/spec.md", ".autonomy/evidence/X/log.txt"}) {
            t.write(rel, "ran " + firstScript + " for " + firstName + "\n");
            files.push_back(rel);
        }
        t.write("tools/x.cpp", "// my_" + stemWord + "_helper and " + firstName + "_more are other words\n");
        files.push_back("tools/x.cpp");
        const Result r = evaluate(t.root(), files);
        c.expect("historical and partial-word references accepted", r.defects.empty(),
                 r.defects.empty() ? "" : r.defects.front());
    }
    {
        TempTree t("retired-no-page");
        c.expect("record page missing is an input error", !evaluate(t.root(), {}).readable);
    }
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(retired_checks, "retired-checks",
              "MG-867: record of the retired migration audits and frozen-history checks; no live reference to them",
              mg::repo_check::run, mg::repo_check::selfTest);
