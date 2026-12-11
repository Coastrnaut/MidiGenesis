// stats-oracle-coverage (CTest governance.r8_stats_oracle_coverage / governance.r8_stats_oracle_coverage_selftest;
// MG-1083e, Round 8 slice e of MG-1083). The tests/r6/stats Python tests are tests of the stats parity oracle
// (scripts/experiments/stats.py, imported in-process) and stay Python under lead rule T4 and CLAUDE.md until
// governance.r6_stats_parity covers every method. This check keeps the record of how far the native three-way parity
// (governance.r6_stats_parity_native, tests/oracles/stats_methods/parity/cases.json) reaches into the functions they call:
//   tests/governance/repo_structure/stats_oracle_coverage.tsv   function, tests, parity, note (one row per called stats.py function)
//
//   mg_repo_check stats-oracle-coverage [--root DIR] [--files FILE] [--coverage F] [--self-test]
//
// A called function is a name defined by `def <name>(` at the start of a line of stats.py and written as `S.<name>(` or
// `stats.<name>(` in a tracked tests/r6/stats/test_*.py. Parity methods are the `"method": "<name>"` values of cases.json.
// Defects: coverage-unknown (called, no row), coverage-stale (row, not called), coverage-method (parity name not in the
// cases), coverage-duplicate (two rows), coverage-tests (tests column differs from the calling files).
// Output: DEFECT lines, then "stats oracle coverage: OK (<n> functions: <c> covered, <u> not covered; every method
// covered: yes|no)" (exit 0) or "stats oracle coverage: FAIL (<d> defects)" (exit 1); exit 2 when an input cannot be
// read. Read-only, offline, no process start, no Python.
#include <filesystem>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kCoverage = "tests/governance/repo_structure/stats_oracle_coverage.tsv";
const char* const kStats = "scripts/experiments/stats.py";
const char* const kCases = "tests/oracles/stats_methods/parity/cases.json";
const char* const kTestPrefix = "tests/r6/stats/test_";

std::vector<std::string> cells(const std::string& line) {
    std::vector<std::string> out(1);
    for (char ch : line) {
        if (ch == '\t') out.emplace_back();
        else if (ch != '\r') out.back().push_back(ch);
    }
    return out;
}

bool isSliceTest(const std::string& f) {
    if (f.rfind(kTestPrefix, 0) != 0 || f.size() < 3 || f.compare(f.size() - 3, 3, ".py") != 0) return false;
    return f.find('/', std::string(kTestPrefix).size()) == std::string::npos;
}

std::string base(const std::string& f) {
    const auto s = f.rfind('/');
    return s == std::string::npos ? f : f.substr(s + 1);
}

struct Scan {
    std::vector<std::string> lines;
    int defects = 0;
    int exit = kExitOk;
    void defect(const std::string& kind, const std::string& where, const std::string& detail) {
        lines.push_back("DEFECT " + kind + " " + where + ": " + detail);
        ++defects;
    }
};

int run(const Context& ctx) {
    const std::string coverage = [&] {
        const std::string v = optionValue(ctx, "--coverage");
        return v.empty() ? std::string(kCoverage) : v;
    }();
    auto read = [&](const std::string& rel) { return readText(ctx.root / pathFromUtf8(rel)); };
    const auto covText = read(coverage);
    const auto statsText = read(kStats);
    const auto casesText = read(kCases);
    for (const auto& [name, text] : {std::pair<std::string, const std::optional<std::string>*>{coverage, &covText},
                                     {kStats, &statsText}, {kCases, &casesText}}) {
        if (!*text) {
            std::cout << "ERROR cannot read " << name << "\n";
            return kExitError;
        }
    }
    Scan r;

    // stats.py top-level functions
    std::set<std::string> defs;
    {
        const std::regex rx(R"(^def ([A-Za-z_][A-Za-z0-9_]*)\()");
        for (const auto& l : splitLines(*statsText)) {
            std::smatch m;
            if (std::regex_search(l, m, rx)) defs.insert(m[1].str());
        }
    }
    // parity methods
    std::set<std::string> methods;
    {
        const std::regex rx(R"rx("method"\s*:\s*"([^"]+)")rx");
        for (auto it = std::sregex_iterator(casesText->begin(), casesText->end(), rx); it != std::sregex_iterator(); ++it)
            methods.insert((*it)[1].str());
    }
    // calls of the slice-e tests
    std::map<std::string, std::set<std::string>> called;
    {
        const std::regex rx(R"((^|[^A-Za-z0-9_.])(S|stats)\.([A-Za-z_][A-Za-z0-9_]*)\()");
        std::vector<std::string> files;
        if (ctx.files) {
            files = listFiles(ctx.root, ctx.files);
        } else {  // only the slice folder is read (no repository walk)
            std::error_code ec;
            for (const auto& e : std::filesystem::directory_iterator(ctx.root / pathFromUtf8("tests/r6/stats"), ec))
                if (e.is_regular_file(ec)) files.push_back("tests/r6/stats/" + utf8(e.path().filename()));
        }
        for (const auto& f : files) {
            if (!isSliceTest(f)) continue;
            const auto t = read(f);
            if (!t) {
                std::cout << "ERROR cannot read " << f << "\n";
                return kExitError;
            }
            for (auto it = std::sregex_iterator(t->begin(), t->end(), rx); it != std::sregex_iterator(); ++it) {
                const std::string name = (*it)[3].str();
                if (defs.count(name)) called[name].insert(base(f));
            }
        }
    }
    // the record
    std::set<std::string> rows;
    int covered = 0, uncovered = 0;
    bool header = true;
    int n = 0;
    for (const auto& raw : splitLines(*covText)) {
        ++n;
        const std::string line = trim(raw);
        if (line.empty() || line[0] == '#') continue;
        if (header) {
            header = false;
            continue;
        }
        const auto c = cells(raw);
        const std::string where = coverage + ":" + std::to_string(n);
        if (c.size() < 4 || trim(c[0]).empty()) {
            r.defect("coverage-method", where, "expected function, tests, parity, note");
            continue;
        }
        const std::string fn = trim(c[0]), tests = trim(c[1]), parity = trim(c[2]);
        if (!rows.insert(fn).second) {
            r.defect("coverage-duplicate", fn, "more than one coverage row");
            continue;
        }
        const auto it = called.find(fn);
        if (it == called.end()) {
            r.defect("coverage-stale", fn, "no tests/r6/stats test calls this stats.py function");
            continue;
        }
        std::string want;
        for (const auto& t : it->second) want += (want.empty() ? "" : ";") + t;
        if (tests != want) r.defect("coverage-tests", fn, "tests '" + tests + "', calling files '" + want + "'");
        if (parity == "-") {
            ++uncovered;
        } else if (!methods.count(parity)) {
            r.defect("coverage-method", fn, "parity method '" + parity + "' is not in " + std::string(kCases));
        } else {
            ++covered;
        }
    }
    for (const auto& [fn, files] : called)
        if (!rows.count(fn)) r.defect("coverage-unknown", fn, "called by a tests/r6/stats test but has no coverage row");

    for (const auto& l : r.lines) std::cout << l << "\n";
    if (r.defects) {
        std::cout << "stats oracle coverage: FAIL (" << r.defects << " defects)\n";
        return kExitDefects;
    }
    std::cout << "stats oracle coverage: OK (" << rows.size() << " functions: " << covered << " covered, " << uncovered
              << " not covered; every method covered: " << (uncovered == 0 ? "yes" : "no") << ")\n";
    return kExitOk;
}

// ---------------------------------------------------------------------------------------------------------------
// self-test (planted trees; nothing planted is ever committed)

struct Planted {
    std::string stats = "def wilson(k, n):\n    pass\n\ndef tost(a):\n    pass\n    def inner(x):\n        pass\n";
    std::string cases = "{\"entries\": [{\"rows\": [{\"method\": \"wilson_ci\"}]}]}\n";
    std::map<std::string, std::string> tests = {
        {"tests/r6/stats/test_a.py", "import stats as S\nS.wilson(1, 2)\nS.py\nX.tost(1)\n"},
        {"tests/r6/stats/test_b.py", "import stats\nstats.wilson(3, 4)\nstats.tost([1])\nS.inner(2)\n"}};
    std::string coverage = "# comment\nfunction\ttests\tparity\tnote\nwilson\ttest_a.py;test_b.py\twilson_ci\tcovered\n"
                           "tost\ttest_b.py\t-\tnot in the parity cases\n";
};

Outcome runPlanted(const Planted& p) {
    TempTree t("stats_oracle_coverage");
    t.write(kStats, p.stats);
    t.write(kCases, p.cases);
    for (const auto& [rel, text] : p.tests) t.write(rel, text);
    t.write("tests/r6/stats/r7/test_nested.py", "S.wilson(9, 9)\n");  // below the slice folder: not a slice-e test
    t.write(kCoverage, p.coverage);
    Context k;
    k.root = t.root();
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    {
        const auto o = runPlanted(Planted{});
        c.expect("clean-pass",
                 o.exit == kExitOk &&
                     o.contains("stats oracle coverage: OK (2 functions: 1 covered, 1 not covered; every method covered: no)"),
                 "a consistent planted tree passes");
    }
    auto expectDefect = [&](const char* name, const Planted& p, const std::string& needle) {
        const auto o = runPlanted(p);
        c.expect(name, o.exit == kExitDefects && o.contains(needle) && o.contains("stats oracle coverage: FAIL"), needle);
    };
    {
        Planted p;
        p.tests["tests/r6/stats/test_c.py"] = "S.extra(1)\n";
        p.stats += "def extra(x):\n    pass\n";
        expectDefect("unknown", p, "DEFECT coverage-unknown extra");
    }
    {
        Planted p;
        p.stats += "def gone(x):\n    pass\n";
        p.coverage += "gone\ttest_a.py\t-\tx\n";
        expectDefect("stale", p, "DEFECT coverage-stale gone");
    }
    {
        Planted p;
        p.coverage = "function\ttests\tparity\tnote\nwilson\ttest_a.py;test_b.py\twilson_score\tx\ntost\ttest_b.py\t-\tx\n";
        expectDefect("method", p, "DEFECT coverage-method wilson");
    }
    {
        Planted p;
        p.coverage += "tost\ttest_b.py\t-\tagain\n";
        expectDefect("duplicate", p, "DEFECT coverage-duplicate tost");
    }
    {
        Planted p;
        p.coverage = "function\ttests\tparity\tnote\nwilson\ttest_a.py\twilson_ci\tx\ntost\ttest_b.py\t-\tx\n";
        expectDefect("tests", p, "DEFECT coverage-tests wilson");
    }
    {
        Planted p;
        p.coverage = "function\ttests\tparity\tnote\nwilson\ttest_a.py;test_b.py\twilson_ci\tx\ntost\ttest_b.py\twilson_ci\tx\n";
        const auto o = runPlanted(p);
        c.expect("all-covered", o.exit == kExitOk && o.contains("every method covered: yes"), "every row covered prints yes");
    }
    {
        TempTree t("stats_oracle_coverage_err");
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("unreadable-input", o.exit == kExitError && o.contains("ERROR cannot read " + std::string(kCoverage)),
                 "a missing data file exits 2");
    }
}

}  // namespace

MG_REPO_CHECK(stats_oracle_coverage, "stats-oracle-coverage",
              "the stats.py functions the tests/r6/stats oracle tests call each name their native parity coverage (MG-1083e)",
              run, selfTest);

}  // namespace mg::repo_check
