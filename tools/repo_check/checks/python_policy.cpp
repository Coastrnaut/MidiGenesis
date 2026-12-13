// python-policy (CTest governance.r8_no_python_selftest; the tree test governance.r8_no_python is registered only in
// the change where it passes on the tree, FR-009; MG-1084, Round 8 F35-C, R8F35-AC05/AC06).
//
//   mg_repo_check python-policy [--root DIR] [--files FILE] [--exceptions F] [--census F] [--tests LISTING]
//                               [--retirement F] [--self-test]
//
// Python is allowed only in the places of one committed exception list (tests/governance/repo_structure/python_exceptions.tsv,
// tab-separated: pattern, class, approval, active, sha256). A pattern ending in '/' admits every file under that
// folder; any other pattern admits that one path. Approved classes and why:
//   spec-kit          .specify/ scripts (Spec Kit 1.2.4, CLAUDE.md "Spec Kit")
//   daw-host          the Ableton host script (runs inside Ableton, MG-1020)
//   stats-oracle      the stats parity oracle, until governance.r6_stats_parity covers every method (CLAUDE.md)
//   theory-reference  the independent theory reference (CLAUDE.md)
//   citations         citations.py (CLAUDE.md)
//   historical        kept for the record, never run; the row carries the file's sha256 (CRLF -> LF)
//   parked            the documentation system, parked until after the next release candidate; active must be "no"
// Findings (one DEFECT line each):
//   python-file           a tracked .py/.pyw file (any letter case) that no active entry admits
//   python-test           a registered test whose command names a Python interpreter or Python3_EXECUTABLE
//   unapproved-exception  an entry with an unknown class, no approval, or an active parked entry
//   stale-exception       an active entry that admits no tracked file
//   historical-changed    a historical file whose sha256 differs from its row
//   historical-active     a historical file named by a registered test's command
//   census-mismatch       a census exception row (tests/governance/repo_structure/python_census.tsv) that no entry
//                         of the same class admits, or a census historical row with no historical entry
//   retirement-invalid    a retirement row (FR-007) with fewer than 6 columns or an empty reason
// Output: DEFECT lines then "python policy: OK (<files> python files, <entries> entries, <tests> tests)" (exit 0) or
// "python policy: FAIL (<n> findings)" (exit 1); exit 2 when an input cannot be read. Read-only, offline, no Python,
// no process start; it reads only the tracked-file list and the named inputs (never a holdout path).
#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/hash.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kExceptions = "tests/governance/repo_structure/python_exceptions.tsv";
const char* const kCensus = "tests/governance/repo_structure/python_census.tsv";

const std::set<std::string>& approvedClasses() {
    static const std::set<std::string> s = {"spec-kit", "daw-host", "stats-oracle", "theory-reference",
                                            "citations", "historical", "parked"};
    return s;
}

// The census names the Spec Kit class "speckit"; the exception list uses "spec-kit". Same class.
std::string censusClass(const std::string& c) { return c == "speckit" ? "spec-kit" : c; }

struct Entry {
    int line = 0;
    std::string pattern, cls, approval, sha;
    bool active = false;
};

bool admits(const Entry& e, const std::string& path) {
    if (!e.pattern.empty() && e.pattern.back() == '/') return path.rfind(e.pattern, 0) == 0;
    return path == e.pattern;
}

bool isPython(const std::string& path) {
    const std::string l = asciiLower(path);
    const auto ends = [&](const char* s) {
        const std::string e(s);
        return l.size() >= e.size() && l.compare(l.size() - e.size(), e.size(), e) == 0;
    };
    return ends(".py") || ends(".pyw");
}

// Interpreter names, compared with the last path part of a command word in lower case.
bool namesInterpreter(const std::string& word) {
    const std::string l = asciiLower(word);
    if (l.find("python3_executable") != std::string::npos) return true;
    const auto slash = l.find_last_of("/\\");
    const std::string base = slash == std::string::npos ? l : l.substr(slash + 1);
    static const std::set<std::string> names = {"python",     "python.exe",  "python3", "python3.exe",
                                                "pythonw.exe", "py",         "py.exe"};
    return names.count(base) > 0;
}

// Rows of a tab-separated file: comment lines (#) and empty lines are skipped; the first row whose first cell is
// a header word given by `header` is skipped too.
std::vector<std::pair<int, std::vector<std::string>>> rows(const std::string& text, const std::string& header) {
    std::vector<std::pair<int, std::vector<std::string>>> out;
    int n = 0;
    for (const auto& line : splitLines(text)) {
        ++n;
        if (trim(line).empty() || trim(line)[0] == '#') continue;
        std::vector<std::string> cells;
        std::size_t start = 0;
        while (true) {
            const auto tab = line.find('\t', start);
            cells.push_back(trim(line.substr(start, tab == std::string::npos ? std::string::npos : tab - start)));
            if (tab == std::string::npos) break;
            start = tab + 1;
        }
        if (!header.empty() && cells[0] == header) continue;
        out.push_back({n, cells});
    }
    return out;
}

int run(const Context& ctx) {
    const auto opt = [&](const char* name, const char* fallback) {
        const std::string v = optionValue(ctx, name);
        return v.empty() ? std::string(fallback) : v;
    };
    const std::string excRel = opt("--exceptions", kExceptions);
    const std::string censusRel = opt("--census", kCensus);
    const std::string testsArg = optionValue(ctx, "--tests");
    const std::string retirementArg = optionValue(ctx, "--retirement");
    const auto at = [&](const std::string& rel) {
        const fs::path p = pathFromUtf8(rel);
        return p.is_absolute() ? p : ctx.root / p;
    };
    if (ctx.files && !readText(*ctx.files)) {
        std::cout << "python policy: ERROR cannot read the file list " << utf8(*ctx.files) << "\n";
        return kExitError;
    }
    const auto excText = readText(at(excRel));
    const auto censusText = readText(at(censusRel));
    if (!excText || !censusText) {
        std::cout << "python policy: ERROR cannot read " << (!excText ? excRel : censusRel) << "\n";
        return kExitError;
    }
    const auto files = listFiles(ctx.root, ctx.files);
    Reporter rep;

    // The exception list.
    std::vector<Entry> entries;
    for (const auto& [line, c] : rows(*excText, "pattern")) {
        Entry e;
        e.line = line;
        e.pattern = c.size() > 0 ? c[0] : "";
        e.cls = c.size() > 1 ? c[1] : "";
        e.approval = c.size() > 2 ? c[2] : "";
        e.active = c.size() > 3 && c[3] == "yes";
        e.sha = c.size() > 4 ? c[4] : "";
        if (!approvedClasses().count(e.cls) || e.approval.empty() || e.approval == "-" || (e.cls == "parked" && e.active))
            rep.defect(excRel, line, "[unapproved-exception] " + e.pattern + " (class " + e.cls + ")");
        else if (e.cls == "historical" && e.sha.size() != 64)
            rep.defect(excRel, line, "[unapproved-exception] " + e.pattern + " historical row without a sha256");
        entries.push_back(e);
    }

    // Tracked Python files.
    int pyFiles = 0;
    std::map<std::size_t, int> used;  // entry index -> files admitted
    for (const auto& f : files) {
        if (!isPython(f)) continue;
        ++pyFiles;
        bool ok = false;
        for (std::size_t i = 0; i < entries.size(); ++i) {
            const auto& e = entries[i];
            if (!e.active || !admits(e, f)) continue;
            ok = true;
            ++used[i];
            if (e.cls == "historical") {
                const auto t = readText(ctx.root / pathFromUtf8(f));
                if (!t || mg::sha256Hex(mg::text::crlfToLf(*t)) != e.sha)
                    rep.defect(f, 1, "[historical-changed] sha256 differs from " + excRel + ":" + std::to_string(e.line));
            }
        }
        if (!ok) rep.defect(f, 1, "[python-file] no active entry of " + excRel + " admits this file");
    }
    for (std::size_t i = 0; i < entries.size(); ++i)
        if (entries[i].active && !used.count(i))
            rep.defect(excRel, entries[i].line, "[stale-exception] " + entries[i].pattern + " admits no tracked file");

    // Census agreement (FR-011).
    for (const auto& [line, c] : rows(*censusText, "path")) {
        if (c.size() < 2) continue;
        std::string want;
        if (c[1] == "exception") want = censusClass(c.size() > 2 ? c[2] : "");
        else if (c[1] == "historical") want = "historical";
        else continue;  // native and pending rows are the census's own business
        bool ok = false;
        for (const auto& e : entries)
            if (e.active && e.cls == want && admits(e, c[0])) ok = true;
        if (!ok) rep.defect(censusRel, line, "[census-mismatch] " + c[0] + " is census " + c[1] + " (" + want +
                                                 ") but no active " + want + " entry admits it");
    }

    // Registered tests.
    int tests = 0;
    if (!testsArg.empty()) {
        std::string err;
        const auto listing = readCtestListing(at(testsArg), &err);
        if (!listing) {
            std::cout << "python policy: ERROR " << err << "\n";
            return kExitError;
        }
        for (const auto& t : (*listing)["tests"].asArray()) {
            ++tests;
            const std::string name = t["name"].asString();
            const mg::Json command = ctestRealCommand(t["command"]);
            if (!command.isArray()) continue;
            bool interp = false;
            for (const auto& w : command.asArray()) {
                const std::string word = w.asString();
                if (namesInterpreter(word)) interp = true;
                for (const auto& e : entries)
                    if (e.cls == "historical" && word.find(e.pattern) != std::string::npos)
                        rep.defect(testsArg, 1, "[historical-active] test " + name + " runs " + e.pattern);
            }
            if (interp) rep.defect(testsArg, 1, "[python-test] test " + name + " names a Python interpreter");
        }
    }

    // Retirement record (FR-007).
    if (!retirementArg.empty()) {
        const auto text = readText(at(retirementArg));
        if (!text) {
            std::cout << "python policy: ERROR cannot read " << retirementArg << "\n";
            return kExitError;
        }
        for (const auto& [line, c] : rows(*text, "file"))
            if (c.size() < 6 || c[4].empty() || c[4] == "-")
                rep.defect(retirementArg, line, "[retirement-invalid] row needs 6 columns and a reason");
    }

    if (rep.count() == 0) {
        std::cout << "python policy: OK (" << pyFiles << " python files, " << entries.size() << " entries, " << tests
                  << " tests)\n";
        return kExitOk;
    }
    rep.finish();
    std::cout << "python policy: FAIL (" << rep.count() << " findings)\n";
    return kExitDefects;
}

// ---- planted cases ----

Outcome runTree(const TempTree& t, std::vector<std::string> args) {
    Context ctx;
    ctx.root = t.root();
    ctx.files = t.root() / "files.txt";
    ctx.args = std::move(args);
    return runCaptured(&run, ctx);
}

void selfTest(Cases& c, const Context&) {
    const std::string hist = "old = 1\n";
    const std::string histSha = mg::sha256Hex(hist);
    const std::string exc = "pattern\tclass\tapproval\tactive\tsha256\n"
                            ".specify/\tspec-kit\tCLAUDE.md Spec Kit\tyes\t-\n"
                            "tools/daw/ableton/\tdaw-host\tMG-1020\tyes\t-\n"
                            "docs/lab/old.py\thistorical\tMG-1082 census\tyes\t" + histSha + "\n"
                            "manual/\tparked\towner 2026-12-10\tno\t-\n";
    const std::string census = "path\tclass\tsuccessor\treason\n"
                               ".specify/a.py\tspeckit\tspeckit\tSpec Kit\n"
                               "docs/lab/old.py\thistorical\t-\trecord\n";
    const auto tree = [&](const std::string& tag, std::vector<std::pair<std::string, std::string>> extra,
                          const std::string& excText, const std::string& censusText) {
        auto t = std::make_unique<TempTree>(tag);
        std::vector<std::pair<std::string, std::string>> files = {
            {".specify/a.py", "x = 1\n"}, {"tools/daw/ableton/b.py", "y = 1\n"}, {"docs/lab/old.py", hist}};
        for (auto& e : extra) files.push_back(e);
        std::string list;
        for (const auto& [rel, text] : files) {
            t->write(rel, text);
            list += rel + "\n";
        }
        t->write("files.txt", list);
        t->write("tests/governance/repo_structure/python_exceptions.tsv", excText);
        t->write("tests/governance/repo_structure/python_census.tsv", censusText);
        return t;
    };
    const auto listing = [](const std::string& name, const std::string& cmd) {
        return R"({"kind":"ctestInfo","version":{"major":1,"minor":0},"backtraceGraph":{"commands":[],"files":[],"nodes":[]},)"
               R"("tests":[{"name":")" + name + R"(","command":[)" + cmd + R"(],"properties":[]}]})";
    };
    {
        auto t = tree("pp_clean", {}, exc, census);
        t->write("tests.json", listing("governance.native", R"("C:/b/mg_repo_check.exe","x")"));
        const auto o = runTree(*t, {"--tests", "tests.json"});
        c.expect("clean", o.exit == kExitOk && o.contains("python policy: OK (3 python files, 4 entries, 1 tests)"),
                 "the planted clean tree must pass");
    }
    struct Plant {
        const char* name;
        std::vector<std::pair<std::string, std::string>> extra;
        std::string exc, census, test, needle;
    };
    const std::vector<Plant> plants = {
        {"python-file", {{"scripts/tool.py", ""}}, exc, census, "", "DEFECT scripts/tool.py:1 [python-file]"},
        {"python-file-pyw-case", {{"src/Run.PYW", ""}}, exc, census, "", "DEFECT src/Run.PYW:1 [python-file]"},
        {"python-test-python3", {}, exc, census, R"("python3","x.py")", "[python-test] test governance.planted"},
        {"python-test-path", {}, exc, census, R"("C:/Py/python.exe","-I")", "[python-test] test governance.planted"},
        {"python-test-variable", {}, exc, census, R"("${Python3_EXECUTABLE}")", "[python-test] test governance.planted"},
        {"historical-active", {}, exc, census, R"("mg.exe","docs/lab/old.py")", "[historical-active] test governance.planted runs docs/lab/old.py"},
        {"unapproved-exception", {{"scripts/x.py", ""}}, exc + "scripts/\thelpers\tnone\tyes\t-\n", census, "",
         "[unapproved-exception] scripts/ (class helpers)"},
        {"parked-active", {{"manual/conf.py", ""}}, exc.substr(0, exc.find("manual/")) + "manual/\tparked\towner\tyes\t-\n",
         census, "", "[unapproved-exception] manual/ (class parked)"},
        {"stale-exception", {}, exc + "tools/gone/\tdaw-host\tMG-1020\tyes\t-\n", census, "",
         "[stale-exception] tools/gone/ admits no tracked file"},
        {"census-mismatch", {}, exc, census + "scripts/experiments/stats.py\texception\tstats-oracle\toracle\n", "",
         "[census-mismatch] scripts/experiments/stats.py"},
    };
    for (const auto& p : plants) {
        auto t = tree(std::string("pp_") + p.name, p.extra, p.exc, p.census);
        std::vector<std::string> args;
        if (!p.test.empty()) {
            t->write("tests.json", listing("governance.planted", p.test));
            args = {"--tests", "tests.json"};
        }
        const auto o = runTree(*t, args);
        c.expect(p.name, o.exit == kExitDefects && o.contains(p.needle), std::string("expected: ") + p.needle);
    }
    {
        auto t = tree("pp_hist_changed", {}, exc, census);
        t->write("docs/lab/old.py", "old = 2\n");
        const auto o = runTree(*t, {});
        c.expect("historical-changed", o.exit == kExitDefects && o.contains("DEFECT docs/lab/old.py:1 [historical-changed]"),
                 "a changed historical file must fail");
    }
    {
        auto t = tree("pp_retire", {}, exc, census);
        t->write("retire.tsv", "file\tline\tremoved_text\tlast_commit\treason\tkeeping_test\nCMakeLists.txt\t3\tx\tabc\t\t-\n");
        const auto o = runTree(*t, {"--retirement", "retire.tsv"});
        c.expect("retirement-invalid", o.exit == kExitDefects && o.contains("retire.tsv:2 [retirement-invalid]"),
                 "a retirement row without a reason must fail");
    }
    {
        auto t = tree("pp_err", {}, exc, census);
        t->remove("tests/governance/repo_structure/python_exceptions.tsv");
        c.expect("missing-exceptions-exits-2", runTree(*t, {}).exit == kExitError, "a missing exception list must exit 2");
    }
}

}  // namespace

MG_REPO_CHECK(python_policy, "python-policy", "Python only in the approved places of the exception list (MG-1084)",
              run, selfTest);

}  // namespace mg::repo_check
