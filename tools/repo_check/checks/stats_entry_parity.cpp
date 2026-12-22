// stats-entry-parity (CTest backlog.r8_526.ac01 / backlog.r8_526.ac02; MG-2799, extends MG-905). The C++ experiment
// entries (tools/evidence/entries/eNN.cpp) use the validated statistics methods of scripts/experiments/validated_methods.json.
// By CLAUDE.md scripts/experiments/stats.py stays the parity oracle until parity covers every method. This check ties
// that retirement to parity coverage, per entry:
//   tests/governance/repo_structure/stats_entry_parity.tsv   entry, methods, uncovered (one row per entry naming a method)
//
//   mg_repo_check stats-entry-parity [--root DIR] [--self-test]
//
// An entry uses a method when its source names the validated id as a quoted string (entries log every statistics call
// as {function, method} with these ids). A method is covered when its id is a "method" value of
// tests/oracles/stats_methods/parity/cases.json; no alias is assumed.
// Defects: entry-record (row differs from the computed one), entry-unknown (entry names a method, no row), entry-stale
// (row, entry names none or is absent), entry-duplicate, retired-early (stats.py absent while an entry uses an uncovered
// method, a validated id has no parity case, or tests/governance/repo_structure/stats_oracle_coverage.tsv has a row
// with parity "-").
// Output: DEFECT lines, one "UNCOVERED <id>: <entries or ->" line per validated id without a case, then
// "stats entry parity: OK (<e> entries, <m> methods, <u> without a parity case, <o> oracle functions uncovered; every
// method covered: yes|no)" (exit 0) or "stats entry parity: FAIL (<d> defects)" (exit 1); exit 2 when an input cannot be
// read. Read-only, offline, no process start, no Python.
#include <filesystem>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kRecord = "tests/governance/repo_structure/stats_entry_parity.tsv";
const char* const kOracle = "tests/governance/repo_structure/stats_oracle_coverage.tsv";
const char* const kValidated = "scripts/experiments/validated_methods.json";
const char* const kCases = "tests/oracles/stats_methods/parity/cases.json";
const char* const kStats = "scripts/experiments/stats.py";
const char* const kEntries = "tools/evidence/entries";

std::vector<std::string> cells(const std::string& line) {
    std::vector<std::string> out(1);
    for (char ch : line) {
        if (ch == '\t') out.emplace_back();
        else if (ch != '\r') out.back().push_back(ch);
    }
    return out;
}

std::string join(const std::set<std::string>& s) {
    std::string r;
    for (const auto& x : s) r += (r.empty() ? "" : ";") + x;
    return r.empty() ? "-" : r;
}

int run(const Context& ctx) {
    auto read = [&](const std::string& rel) { return readText(ctx.root / pathFromUtf8(rel)); };
    const auto record = read(kRecord), oracle = read(kOracle), cases = read(kCases);
    for (const auto& [name, text] : {std::pair<std::string, const std::optional<std::string>*>{kRecord, &record},
                                     {kOracle, &oracle}, {kCases, &cases}}) {
        if (!*text) {
            std::cout << "ERROR cannot read " << name << "\n";
            return kExitError;
        }
    }
    std::string jsonError;
    const auto validated = readJson(ctx.root / pathFromUtf8(kValidated), &jsonError);
    if (!validated) {
        std::cout << "ERROR cannot read " << kValidated << ": " << jsonError << "\n";
        return kExitError;
    }
    std::set<std::string> ids;
    if ((*validated)["methods"].isObject())
        for (const auto& [key, value] : (*validated)["methods"].asObject()) {
            (void)value;
            ids.insert(key);
        }
    std::set<std::string> parity;
    {
        const std::regex rx(R"rx("method"\s*:\s*"([^"]+)")rx");
        for (auto it = std::sregex_iterator(cases->begin(), cases->end(), rx); it != std::sregex_iterator(); ++it)
            parity.insert((*it)[1].str());
    }
    int oracleOpen = 0;
    {
        bool header = true;
        for (const auto& raw : splitLines(*oracle)) {
            const std::string line = trim(raw);
            if (line.empty() || line[0] == '#') continue;
            if (header) {
                header = false;
                continue;
            }
            const auto c = cells(raw);
            if (c.size() >= 3 && trim(c[2]) == "-") ++oracleOpen;
        }
    }
    // entries: E<nn> -> ids named
    std::map<std::string, std::set<std::string>> uses;
    {
        std::error_code ec;
        std::set<std::string> files;
        for (const auto& e : fs::directory_iterator(ctx.root / pathFromUtf8(kEntries), ec)) {
            std::error_code ec2;
            const std::string name = utf8(e.path().filename());
            if (e.is_regular_file(ec2) && std::regex_match(name, std::regex(R"(e[0-9]+\.cpp)"))) files.insert(name);
        }
        for (const auto& f : files) {
            const auto t = read(std::string(kEntries) + "/" + f);
            if (!t) {
                std::cout << "ERROR cannot read " << kEntries << "/" << f << "\n";
                return kExitError;
            }
            std::set<std::string> named;
            for (const auto& id : ids)
                if (t->find("\"" + id + "\"") != std::string::npos) named.insert(id);
            if (!named.empty()) uses["E" + f.substr(1, f.size() - 5)] = named;
        }
    }
    std::set<std::string> noCase;
    for (const auto& id : ids)
        if (!parity.count(id)) noCase.insert(id);

    Reporter rep;
    std::set<std::string> rows;
    bool header = true;
    bool entryOpen = false;
    int n = 0;
    for (const auto& raw : splitLines(*record)) {
        ++n;
        const std::string line = trim(raw);
        if (line.empty() || line[0] == '#') continue;
        if (header) {
            header = false;
            continue;
        }
        const auto c = cells(raw);
        if (c.size() < 3 || trim(c[0]).empty()) {
            rep.defect(kRecord, n, "entry-record: expected entry, methods, uncovered");
            continue;
        }
        const std::string entry = trim(c[0]);
        if (!rows.insert(entry).second) {
            rep.defect(kRecord, n, "entry-duplicate " + entry + ": more than one row");
            continue;
        }
        const auto it = uses.find(entry);
        if (it == uses.end()) {
            rep.defect(kRecord, n, "entry-stale " + entry + ": the entry names no validated method");
            continue;
        }
        std::set<std::string> open;
        for (const auto& id : it->second)
            if (noCase.count(id)) open.insert(id);
        const std::string wantMethods = join(it->second), wantOpen = join(open);
        if (trim(c[1]) != wantMethods || trim(c[2]) != wantOpen)
            rep.defect(kRecord, n,
                       "entry-record " + entry + ": recorded '" + trim(c[1]) + "' / '" + trim(c[2]) + "', computed '" +
                           wantMethods + "' / '" + wantOpen + "'");
    }
    for (const auto& [entry, named] : uses) {
        if (!rows.count(entry)) rep.defect(kRecord, 0, "entry-unknown " + entry + ": names " + join(named) + " but has no row");
        for (const auto& id : named)
            if (noCase.count(id)) entryOpen = true;
    }
    const bool allCovered = noCase.empty() && oracleOpen == 0 && !entryOpen;
    std::error_code ec;
    if (!fs::exists(ctx.root / pathFromUtf8(kStats), ec) && !allCovered)
        rep.defect(kStats, 0,
                   "retired-early: stats.py is gone while " + std::to_string(noCase.size()) +
                       " validated methods have no parity case and " + std::to_string(oracleOpen) +
                       " oracle functions are uncovered (it stays the parity oracle until every method is covered)");
    for (const auto& id : noCase) {
        std::set<std::string> who;
        for (const auto& [entry, named] : uses)
            if (named.count(id)) who.insert(entry);
        rep.raw("UNCOVERED " + id + ": " + join(who));
    }
    if (rep.lines().size() > noCase.size()) {  // defects besides the UNCOVERED lines
        for (const auto& l : rep.lines()) std::cout << l << "\n";
        std::cout << "stats entry parity: FAIL (" << rep.lines().size() - noCase.size() << " defects)\n";
        return kExitDefects;
    }
    for (const auto& l : rep.lines()) std::cout << l << "\n";
    std::cout << "stats entry parity: OK (" << uses.size() << " entries, " << ids.size() << " methods, " << noCase.size()
              << " without a parity case, " << oracleOpen << " oracle functions uncovered; every method covered: "
              << (allCovered ? "yes" : "no") << ")\n";
    return kExitOk;
}

// ---------------------------------------------------------------------------------------------------------------
// self-test (planted trees; nothing planted is ever committed)

struct Planted {
    std::string validated = "{\"methods\": {\"wilson_ci\": {}, \"tost\": {}}}\n";
    std::string cases = "{\"entries\": [{\"rows\": [{\"method\": \"wilson_ci\"}]}]}\n";
    std::map<std::string, std::string> entries = {
        {"tools/evidence/entries/e01.cpp", "log(\"wilson\", \"wilson_ci\");\n"},
        {"tools/evidence/entries/e02.cpp", "log(\"tost\", \"tost\"); log(\"w\", \"wilson_ci\");\n"},
        {"tools/evidence/entries/e03.cpp", "// no statistics\n"}};
    std::string oracle = "function\ttests\tparity\tnote\nwilson\ttest_a.py\twilson_ci\tcovered\n";
    std::string record = "# planted\nentry\tmethods\tuncovered\nE01\twilson_ci\t-\nE02\ttost;wilson_ci\ttost\n";
    bool stats = true;
};

Outcome runPlanted(const Planted& p) {
    TempTree t("stats_entry_parity");
    t.write(kValidated, p.validated);
    t.write(kCases, p.cases);
    for (const auto& [rel, text] : p.entries) t.write(rel, text);
    t.write("tools/evidence/entries/entries.h", "\"tost\"\n");  // not an entry file
    t.write(kOracle, p.oracle);
    t.write(kRecord, p.record);
    if (p.stats) t.write(kStats, "def wilson(k, n):\n    pass\n");
    Context k;
    k.root = t.root();
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    {
        const auto o = runPlanted(Planted{});
        c.expect("open-pass",
                 o.exit == kExitOk && o.contains("UNCOVERED tost: E02") &&
                     o.contains("stats entry parity: OK (2 entries, 2 methods, 1 without a parity case, 0 oracle functions "
                                "uncovered; every method covered: no)"),
                 "gaps open, stats.py kept: passes and lists the gap");
    }
    auto expectDefect = [&](const char* name, const Planted& p, const std::string& needle) {
        const auto o = runPlanted(p);
        c.expect(name, o.exit == kExitDefects && o.contains(needle) && o.contains("stats entry parity: FAIL"), needle);
    };
    {
        Planted p;  // AC-1: the guard reverted would let this pass
        p.stats = false;
        expectDefect("retired-early-entry", p, "retired-early");
    }
    {
        Planted p;  // every entry covered, but an oracle function is open
        p.cases = "{\"rows\": [{\"method\": \"wilson_ci\"}, {\"method\": \"tost\"}]}\n";
        p.record = "entry\tmethods\tuncovered\nE01\twilson_ci\t-\nE02\ttost;wilson_ci\t-\n";
        p.oracle += "bca\ttest_b.py\t-\tx\n";
        p.stats = false;
        expectDefect("retired-early-oracle", p, "1 oracle functions are uncovered");
    }
    {
        Planted p;  // a validated id without a case that no entry names still blocks retirement
        p.validated = "{\"methods\": {\"wilson_ci\": {}, \"kendall_tau_b\": {}}}\n";
        p.entries.erase("tools/evidence/entries/e02.cpp");
        p.record = "entry\tmethods\tuncovered\nE01\twilson_ci\t-\n";
        p.stats = false;
        expectDefect("retired-early-unused", p, "retired-early");
    }
    {
        Planted p;
        p.cases = "{\"rows\": [{\"method\": \"wilson_ci\"}, {\"method\": \"tost\"}]}\n";
        p.record = "entry\tmethods\tuncovered\nE01\twilson_ci\t-\nE02\ttost;wilson_ci\t-\n";
        p.stats = false;
        const auto o = runPlanted(p);
        c.expect("all-covered-retired", o.exit == kExitOk && o.contains("every method covered: yes"),
                 "every method covered: stats.py may be gone");
    }
    {
        Planted p;  // AC-2: the row hides the entry's uncovered method
        p.record = "entry\tmethods\tuncovered\nE01\twilson_ci\t-\nE02\ttost;wilson_ci\t-\n";
        expectDefect("record", p, "entry-record E02");
    }
    {
        Planted p;
        p.record = "entry\tmethods\tuncovered\nE01\twilson_ci\t-\n";
        expectDefect("unknown", p, "entry-unknown E02");
    }
    {
        Planted p;
        p.record += "E03\twilson_ci\t-\n";
        expectDefect("stale", p, "entry-stale E03");
    }
    {
        Planted p;
        p.record += "E01\twilson_ci\t-\n";
        expectDefect("duplicate", p, "entry-duplicate E01");
    }
    {
        TempTree t("stats_entry_parity_err");
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("unreadable-input", o.exit == kExitError && o.contains("ERROR cannot read " + std::string(kRecord)),
                 "a missing data file exits 2");
    }
}

}  // namespace

MG_REPO_CHECK(stats_entry_parity, "stats-entry-parity",
              "stats.py retirement waits for parity coverage of every method each C++ entry uses (MG-2799)", run,
              selfTest);

}  // namespace mg::repo_check
