// dispositions and run-honesty (CTest governance.r8_dispositions, governance.r8_run_honesty; MG-1004, F03-a,
// master plan R8F03, acceptance R8F03-AC06 for run-honesty).
// Neither is registered since 2026-12-15 (commit cf1b87619f retired them on purpose, nothing replaced them; MG-4203).
// The two commands below still run by hand.
//
// dispositions: every registered CTest test named `governance.*` has exactly one row in
// tests/governance/dispositions.json (schema mg.r8.dispositions/1): test, invariant, consumers, mutation_group,
// disposition (keep, migrate-to-typed-data, retire-candidate, undecided) and reason; rows sorted by test. The
// registered tests come from a CTest json-v1 list (`ctest --show-only=json-v1`, the planned contract of MG-1005's
// test-census reader; until that lands the CTest driver produces the list itself).
//   mg_repo_check dispositions [--root DIR] --tests FILE [--table REL]
// Output: `MISSING <test>`, `STALE <test>`, `BAD <test>: <field>` (defects), `NO-MUTATION <test>` (informational),
// then `dispositions: OK (...)` (exit 0) or `dispositions: FAILED (N problems)` (exit 1); `error: ...` (exit 2).
//
// run-honesty: a captured runner log is honest when it has at least one case line (after an optional `-- `, a line
// starting `ok ` or `FAIL `), no FAIL case, the expected final check as its last non-empty line, and no retry
// (an `attempt <n>` marker with n >= 2, or a CTest Failed result line followed by a Passed one for the same test).
//   mg_repo_check run-honesty --log FILE --last REGEX
// Output: `NO-ASSERTIONS`, `FAILED-CASE <name>`, `MISSING-LAST-CHECK (last line: ...)`, `RETRY-PASS (...)`, then
// `run-honesty: OK (N case lines)` (exit 0) or `run-honesty: REFUSED (N findings)` (exit 1); `error: ...` (exit 2).
//
// Read-only, portable standard C++20; no process start, no network; never reads out/.
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kDefaultTable = "tests/governance/dispositions.json";
constexpr const char* kSchema = "mg.r8.dispositions/1";
const std::vector<std::string> kDispositions = {"keep", "migrate-to-typed-data", "retire-candidate", "undecided"};

bool startsWith(const std::string& s, const std::string& pre) { return s.rfind(pre, 0) == 0; }

std::string argValue(const Context& ctx, const std::string& name) {
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == name) return ctx.args[i + 1];
    return {};
}
fs::path resolve(const Context& ctx, const std::string& p) {
    const fs::path q = pathFromUtf8(p);
    return q.is_absolute() ? q : ctx.root / q;
}

bool validConsumer(const std::string& c) {
    if (c == "gate" || c == "ci" || c == "ledger-record") return true;
    for (const char* pre : {"preset:", "label:", "test:"})
        if (startsWith(c, pre) && c.size() > std::string(pre).size()) return true;
    return false;
}

struct Result {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

Result evaluateDispositions(const Context& ctx) {
    Result r;
    auto fail = [&](const std::string& why) {
        r.exit = kExitError;
        r.lines.push_back("error: " + why);
        return r;
    };
    const std::string testsArg = argValue(ctx, "--tests");
    if (testsArg.empty()) return fail("--tests FILE (a ctest --show-only=json-v1 list) is required");
    std::string tableRel = argValue(ctx, "--table");
    if (tableRel.empty()) tableRel = kDefaultTable;

    std::string err;
    const auto list = readJson(resolve(ctx, testsArg), &err);
    if (!list) return fail("cannot read " + testsArg + ": " + err);
    if ((*list)["kind"].asString() != "ctestInfo" || (*list)["version"]["major"].asInt(-1) != 1 ||
        !(*list)["tests"].isArray())
        return fail(testsArg + " is not a CTest json-v1 list (kind ctestInfo, version 1)");
    std::set<std::string> registered;
    for (const mg::Json& t : (*list)["tests"].asArray()) {
        const std::string name = t["name"].asString();
        if (startsWith(name, "governance.")) registered.insert(name);
    }
    if (registered.empty()) return fail(testsArg + " lists no governance tests (an empty list proves nothing)");

    const auto table = readJson(resolve(ctx, tableRel), &err);
    if (!table) return fail("cannot read " + tableRel + ": " + err);

    std::vector<std::string> problems, noMutation;
    auto bad = [&](const std::string& where, const std::string& field) {
        problems.push_back("BAD " + where + ": " + field);
    };
    if ((*table)["schema"].asString() != kSchema) bad(tableRel, std::string("schema (must be ") + kSchema + ")");
    std::map<std::string, std::string> rows;  // test -> disposition
    if (!(*table)["rows"].isArray()) {
        bad(tableRel, "rows (must be an array)");
    } else {
        std::string prev;
        for (const mg::Json& row : (*table)["rows"].asArray()) {
            const std::string test = row["test"].asString();
            if (test.empty() || !startsWith(test, "governance.")) {
                bad(tableRel, "test (a row without a governance.* test name)");
                continue;
            }
            if (rows.count(test)) bad(test, "test (duplicate row)");
            if (!prev.empty() && test < prev) bad(test, "order (rows must be sorted by test)");
            prev = test;
            if (trim(row["invariant"].asString()).empty()) bad(test, "invariant (empty)");
            if (trim(row["reason"].asString()).empty()) bad(test, "reason (empty)");
            if (!row["consumers"].isArray() || row["consumers"].asArray().empty()) {
                bad(test, "consumers (must be a non-empty list)");
            } else {
                for (const mg::Json& c : row["consumers"].asArray())
                    if (!validConsumer(c.asString()))
                        bad(test, "consumers ('" + c.asString() +
                                      "' is not gate, ci, ledger-record or preset:/label:/test:<name>)");
            }
            const std::string mut = trim(row["mutation_group"].asString());
            if (mut.empty()) bad(test, "mutation_group (empty; use none when no planted case exists)");
            else if (mut == "none") noMutation.push_back(test);
            const std::string disp = row["disposition"].asString();
            bool known = false;
            for (const auto& d : kDispositions) known = known || d == disp;
            if (!known)
                bad(test, "disposition ('" + disp + "' is not keep, migrate-to-typed-data, retire-candidate or undecided)");
            rows[test] = disp;
        }
    }
    for (const auto& t : registered)
        if (!rows.count(t)) problems.push_back("MISSING " + t);
    for (const auto& [t, d] : rows)
        if (!registered.count(t)) problems.push_back("STALE " + t);

    for (const auto& t : noMutation) r.lines.push_back("NO-MUTATION " + t);
    for (const auto& p : problems) r.lines.push_back(p);
    if (!problems.empty()) {
        r.exit = kExitDefects;
        r.lines.push_back("dispositions: FAILED (" + std::to_string(problems.size()) + " problems)");
        return r;
    }
    std::map<std::string, int> per;
    for (const auto& [t, d] : rows) ++per[d];
    std::string counts;
    for (const auto& d : kDispositions) counts += (counts.empty() ? "" : ", ") + d + " " + std::to_string(per[d]);
    r.lines.push_back("dispositions: OK (" + std::to_string(rows.size()) + " tests, " + counts + "; " +
                      std::to_string(noMutation.size()) + " without a mutation group)");
    return r;
}

int runDispositions(const Context& ctx) {
    const Result r = evaluateDispositions(ctx);
    for (const auto& l : r.lines) std::cout << l << "\n";
    std::cout.flush();
    return r.exit;
}

// ---- run-honesty ----

Result evaluateHonesty(const Context& ctx) {
    Result r;
    auto fail = [&](const std::string& why) {
        r.exit = kExitError;
        r.lines.push_back("error: " + why);
        return r;
    };
    const std::string logArg = argValue(ctx, "--log");
    const std::string lastArg = argValue(ctx, "--last");
    if (logArg.empty() || lastArg.empty()) return fail("--log FILE and --last REGEX are required");
    std::regex last;
    try {
        last = std::regex(lastArg);
    } catch (const std::regex_error&) {
        return fail("--last is not a valid regular expression: " + lastArg);
    }
    const auto text = readText(resolve(ctx, logArg));
    if (!text) return fail("cannot read " + logArg);

    std::vector<std::string> findings;
    std::istringstream in(*text);
    std::string line, lastLine;
    int cases = 0;
    const std::regex attempt(R"(\battempt ([0-9]+)\b)");
    const std::regex ctestResult(R"(Test +#[0-9]+: +(\S+) .*?(Passed|\*\*\*Failed))");
    std::set<std::string> failedTests;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!trim(line).empty()) lastLine = trim(line);
        std::string body = line;
        if (startsWith(body, "-- ")) body = body.substr(3);
        if (startsWith(body, "ok ")) ++cases;
        if (startsWith(body, "FAIL ")) {
            ++cases;
            findings.push_back("FAILED-CASE " + trim(body.substr(5)));
        }
        std::smatch m;
        if (std::regex_search(line, m, attempt) && std::stoi(m[1].str()) >= 2)
            findings.push_back("RETRY-PASS (attempt " + m[1].str() + " recorded)");
        if (std::regex_search(line, m, ctestResult)) {
            if (m[2].str() == "Passed" && failedTests.count(m[1].str()))
                findings.push_back("RETRY-PASS (" + m[1].str() + " failed, then passed)");
            else if (m[2].str() != "Passed")
                failedTests.insert(m[1].str());
        }
    }
    if (cases == 0) findings.insert(findings.begin(), "NO-ASSERTIONS");
    if (lastLine.empty() || !std::regex_search(lastLine, last))
        findings.push_back("MISSING-LAST-CHECK (last line: " + (lastLine.empty() ? std::string("<empty log>") : lastLine) +
                           ")");
    r.lines = findings;
    if (!findings.empty()) {
        r.exit = kExitDefects;
        r.lines.push_back("run-honesty: REFUSED (" + std::to_string(findings.size()) + " findings)");
        return r;
    }
    r.lines.push_back("run-honesty: OK (" + std::to_string(cases) + " case lines)");
    return r;
}

int runHonesty(const Context& ctx) {
    const Result r = evaluateHonesty(ctx);
    for (const auto& l : r.lines) std::cout << l << "\n";
    std::cout.flush();
    return r.exit;
}

// ---- self-tests ----

std::string ctestList(const std::vector<std::string>& names, const std::string& kind = "ctestInfo") {
    std::string s = "{\"kind\":\"" + kind + "\",\"version\":{\"major\":1,\"minor\":0},\"tests\":[";
    for (std::size_t i = 0; i < names.size(); ++i) s += (i ? "," : "") + std::string("{\"name\":\"") + names[i] + "\"}";
    return s + "]}\n";
}
std::string row(const std::string& test, const std::string& disp = "keep", const std::string& mut = "planted",
                const std::string& consumers = "\"gate\",\"ci\"", const std::string& inv = "planted invariant",
                const std::string& reason = "planted reason") {
    return "{\"test\":\"" + test + "\",\"invariant\":\"" + inv + "\",\"consumers\":[" + consumers +
           "],\"mutation_group\":\"" + mut + "\",\"disposition\":\"" + disp + "\",\"reason\":\"" + reason + "\"}";
}
std::string tableText(const std::vector<std::string>& rows) {
    std::string s = std::string("{\"schema\":\"") + kSchema + "\",\"rows\":[";
    for (std::size_t i = 0; i < rows.size(); ++i) s += (i ? "," : "") + rows[i];
    return s + "]}\n";
}

void selfTestDispositions(Cases& c, const Context&) {
    TempTree t("dispositions");
    auto runOn = [&]() {
        Context sub;
        sub.root = t.root();
        sub.args = {"--tests", "list.json"};
        return runCaptured(&runDispositions, sub);
    };
    t.write("list.json", ctestList({"governance.a", "governance.b", "governance.b", "docs.x", "core.y"}));
    t.write(kDefaultTable, tableText({row("governance.a"), row("governance.b", "undecided", "none")}));
    const auto ok = runOn();
    c.expect("complete table accepted, duplicates in the list counted once, docs/core ignored",
             ok.exit == kExitOk &&
                 ok.contains("dispositions: OK (2 tests, keep 1, migrate-to-typed-data 0, retire-candidate 0, "
                             "undecided 1; 1 without a mutation group)") &&
                 ok.contains("NO-MUTATION governance.b"));
    t.write("list.json", ctestList({"governance.a", "governance.b", "governance.c"}));
    const auto missing = runOn();
    c.expect("missing row refused", missing.exit == kExitDefects && missing.contains("MISSING governance.c"));
    t.write("list.json", ctestList({"governance.a"}));
    const auto stale = runOn();
    c.expect("stale row refused", stale.exit == kExitDefects && stale.contains("STALE governance.b"));
    t.write("list.json", ctestList({"governance.a", "governance.b"}));
    t.write(kDefaultTable, tableText({row("governance.a"), row("governance.a"), row("governance.b")}));
    const auto dup = runOn();
    c.expect("duplicate row refused", dup.exit == kExitDefects && dup.contains("BAD governance.a: test (duplicate row)"));
    t.write(kDefaultTable, tableText({row("governance.b"), row("governance.a")}));
    const auto order = runOn();
    c.expect("out-of-order row refused", order.exit == kExitDefects && order.contains("BAD governance.a: order"));
    t.write(kDefaultTable, tableText({row("governance.a", "retire"), row("governance.b")}));
    const auto disp = runOn();
    c.expect("unknown disposition refused", disp.exit == kExitDefects && disp.contains("BAD governance.a: disposition"));
    t.write(kDefaultTable, tableText({row("governance.a", "keep", "p", "\"gate\"", " "), row("governance.b")}));
    const auto inv = runOn();
    c.expect("empty invariant refused", inv.exit == kExitDefects && inv.contains("BAD governance.a: invariant"));
    t.write(kDefaultTable, tableText({row("governance.a", "keep", "p", "\"gate\"", "i", ""), row("governance.b")}));
    const auto reason = runOn();
    c.expect("empty reason refused", reason.exit == kExitDefects && reason.contains("BAD governance.a: reason"));
    t.write(kDefaultTable, tableText({row("governance.a", "keep", "p", ""), row("governance.b")}));
    const auto noCons = runOn();
    c.expect("empty consumers refused", noCons.exit == kExitDefects && noCons.contains("BAD governance.a: consumers"));
    t.write(kDefaultTable, tableText({row("governance.a", "keep", "p", "\"label:\""), row("governance.b")}));
    const auto badCons = runOn();
    c.expect("bad consumer form refused",
             badCons.exit == kExitDefects && badCons.contains("BAD governance.a: consumers ('label:'"));
    t.write(kDefaultTable, tableText({row("governance.a", "keep", " "), row("governance.b")}));
    const auto noMut = runOn();
    c.expect("empty mutation group refused", noMut.exit == kExitDefects && noMut.contains("BAD governance.a: mutation_group"));
    t.write(kDefaultTable, tableText({row("governance.a"), row("governance.b")}));
    t.write("list.json", ctestList({"governance.a"}, "somethingElse"));
    const auto kind = runOn();
    c.expect("non-json-v1 list is an input error", kind.exit == kExitError && kind.contains("is not a CTest json-v1 list"));
    t.write("list.json", ctestList({"docs.x"}));
    const auto none = runOn();
    c.expect("zero governance tests is an input error", none.exit == kExitError && none.contains("lists no governance tests"));
    t.write("list.json", ctestList({"governance.a", "governance.b"}));
    t.remove(kDefaultTable);
    const auto noTable = runOn();
    c.expect("missing table is an input error", noTable.exit == kExitError && noTable.contains("error: cannot read"));
    t.remove("list.json");
    const auto noList = runOn();
    c.expect("missing list is an input error", noList.exit == kExitError && noList.contains("error: cannot read list.json"));
}

void selfTestHonesty(Cases& c, const Context&) {
    TempTree t("run_honesty");
    auto runOn = [&](const std::string& log, const std::string& last = "all [0-9]+ cases ok") {
        t.write("run.log", log);
        Context sub;
        sub.root = t.root();
        sub.args = {"--log", "run.log", "--last", last};
        return runCaptured(&runHonesty, sub);
    };
    const auto honest = runOn("-- ok   first\nok second\nx.cmake: all 2 cases ok\n");
    c.expect("honest log accepted", honest.exit == kExitOk && honest.contains("run-honesty: OK (2 case lines)"));
    const auto empty = runOn("");
    c.expect("empty log refused", empty.exit == kExitDefects && empty.contains("NO-ASSERTIONS") &&
                                      empty.contains("MISSING-LAST-CHECK (last line: <empty log>)"));
    const auto early = runOn("starting\nx.cmake: all 0 cases ok\n");
    c.expect("no case lines refused", early.exit == kExitDefects && early.contains("NO-ASSERTIONS"));
    const auto failed = runOn("-- ok   a\n-- FAIL b; condition\nx.cmake: all 2 cases ok\n");
    c.expect("failed case refused despite the final line",
             failed.exit == kExitDefects && failed.contains("FAILED-CASE b; condition"));
    const auto misleading = runOn("-- ok   a\nOK\n");
    c.expect("misleading OK refused", misleading.exit == kExitDefects && misleading.contains("MISSING-LAST-CHECK (last line: OK)"));
    const auto retry = runOn("attempt 1\n-- FAIL a\nattempt 2\n-- ok   a\nx.cmake: all 1 cases ok\n");
    c.expect("pass on attempt 2 refused", retry.exit == kExitDefects && retry.contains("RETRY-PASS (attempt 2 recorded)"));
    const auto ctestRetry = runOn("-- ok   a\n1/1 Test #7: governance.x ....***Failed  0.1 sec\n"
                                  "1/1 Test #7: governance.x ....   Passed  0.1 sec\nx.cmake: all 1 cases ok\n");
    c.expect("CTest failed-then-passed refused",
             ctestRetry.exit == kExitDefects && ctestRetry.contains("RETRY-PASS (governance.x failed, then passed)"));
    const auto badRegex = runOn("-- ok   a\n", "([");
    c.expect("invalid --last is an input error", badRegex.exit == kExitError && badRegex.contains("not a valid regular"));
    Context sub;
    sub.root = t.root();
    sub.args = {"--log", "absent.log", "--last", "x"};
    const auto absent = runCaptured(&runHonesty, sub);
    c.expect("missing log is an input error", absent.exit == kExitError && absent.contains("error: cannot read absent.log"));
}

}  // namespace

MG_REPO_CHECK(dispositions, "dispositions",
              "MG-1004: every registered governance test has one disposition row (invariant, consumers, mutation group)",
              runDispositions, selfTestDispositions);
MG_REPO_CHECK(run_honesty, "run-honesty",
              "MG-1004 (R8F03-AC06): a runner log has case lines, no failed case, the final check last and no retry pass",
              runHonesty, selfTestHonesty);

}  // namespace mg::repo_check
