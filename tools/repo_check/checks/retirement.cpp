// retirement (CTest governance.r8_retirement, governance.r8_retirement_selftest; MG-1087, Round 8 F03-c, master plan
// R8F03, acceptance R8F03-AC01).
//
// The record of retired and relabelled governance tests: tests/governance/retirement.json (schema mg.r8.retirement/1)
// holds `retired` rows (test, former_disposition retire-candidate, historical_paths, protects, replacement, approved,
// retired_by) and `relabels` rows (from, to, reason, relabelled_by). A retired test is unregistered and has no row in
// the MG-1004 disposition table (tests/governance/dispositions.json, registered tests only). An absent historical path
// of a retired row is never a defect (R8F03-AC01: no failure solely from a removed historical path); the invariant it
// protected must still be checked by a registered replacement whose disposition is keep or migrate-to-typed-data.
//   mg_repo_check retirement [--root DIR] [--files LIST] --tests FILE [--table REL] [--dispositions REL]
// Output: `BAD <where>: <field>`, `STILL-REGISTERED <test>`, `STALE-DISPOSITION <test>`, `UNGUARDED <test>: <why>`,
// `MISSING-TARGET <test>`, `STALE-REFERENCE <file>: <name>`, then `retirement: FAILED (N problems)` (exit 1) or
// `retirement: OK (R retired, L relabelled, A historical paths absent)` (exit 0); `error: ...` (exit 2).
// STALE-REFERENCE: a retired name or relabel `from` still named (whole word) in CMakePresets.json, cmake/**,
// .github/workflows/**, tests/**/CMakeLists.txt or tests/**/*.cmake (the gate/preset regexes and acceptance strings);
// docs/, specs/ and out/ are never read.
//
// Owner rule: real retirements start at X06 with research/owner disposition; the committed table is empty. Read-only,
// portable standard C++20; no process start, no network.
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kDefaultTable = "tests/governance/retirement.json";
constexpr const char* kDefaultDispositions = "tests/governance/dispositions.json";
constexpr const char* kSchema = "mg.r8.retirement/1";

bool startsWith(const std::string& s, const std::string& pre) { return s.rfind(pre, 0) == 0; }
bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

fs::path resolve(const Context& ctx, const std::string& p) {
    const fs::path q = pathFromUtf8(p);
    return q.is_absolute() ? q : ctx.root / q;
}

bool isMgId(const std::string& s) {
    if (!startsWith(s, "MG-") || s.size() < 4) return false;
    for (std::size_t i = 3; i < s.size(); ++i)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

bool safeRelPath(const std::string& p) {
    if (p.empty() || p[0] == '/' || p.find('\\') != std::string::npos || p.find(':') != std::string::npos) return false;
    std::size_t start = 0;
    while (start <= p.size()) {
        const std::size_t end = p.find('/', start);
        const std::string part = p.substr(start, end == std::string::npos ? std::string::npos : end - start);
        if (part.empty() || part == "..") return false;
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return true;
}

bool nameChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' ||
           c == '-';
}
// The name as a whole word: not preceded or followed by a letter, digit, '_', '.' or '-'.
bool namesWord(const std::string& text, const std::string& name) {
    for (std::size_t at = text.find(name); at != std::string::npos; at = text.find(name, at + 1)) {
        const bool before = at > 0 && nameChar(text[at - 1]);
        const std::size_t after = at + name.size();
        const bool next = after < text.size() && nameChar(text[after]);
        if (!before && !next) return true;
    }
    return false;
}

bool scannedFile(const std::string& rel) {
    if (rel == kDefaultTable || rel == kDefaultDispositions) return false;
    if (startsWith(rel, "docs/") || startsWith(rel, "specs/") || startsWith(rel, "out/")) return false;
    if (rel == "CMakePresets.json") return true;
    if (startsWith(rel, "cmake/")) return true;
    if (startsWith(rel, ".github/workflows/")) return true;
    if (startsWith(rel, "tests/") && (endsWith(rel, "/CMakeLists.txt") || endsWith(rel, ".cmake"))) return true;
    return false;
}

struct Result {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

Result evaluate(const Context& ctx) {
    Result r;
    auto fail = [&](const std::string& why) {
        r.exit = kExitError;
        r.lines.push_back("error: " + why);
        return r;
    };
    const std::string testsArg = optionValue(ctx, "--tests");
    if (testsArg.empty()) return fail("--tests FILE (a ctest --show-only=json-v1 list) is required");
    std::string tableRel = optionValue(ctx, "--table");
    if (tableRel.empty()) tableRel = kDefaultTable;
    std::string dispRel = optionValue(ctx, "--dispositions");
    if (dispRel.empty()) dispRel = kDefaultDispositions;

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
    const auto disp = readJson(resolve(ctx, dispRel), &err);
    if (!disp) return fail("cannot read " + dispRel + ": " + err);
    std::map<std::string, std::string> dispositions;  // test -> disposition
    if ((*disp)["rows"].isArray())
        for (const mg::Json& row : (*disp)["rows"].asArray()) dispositions[row["test"].asString()] = row["disposition"].asString();

    std::vector<std::string> problems;
    auto bad = [&](const std::string& where, const std::string& field) { problems.push_back("BAD " + where + ": " + field); };
    if ((*table)["schema"].asString() != kSchema) bad(tableRel, std::string("schema (must be ") + kSchema + ")");

    struct Retired {
        std::string test, protects, replacement;
        std::vector<std::string> paths;
    };
    std::vector<Retired> retired;
    std::set<std::string> retiredNames;
    if (!(*table)["retired"].isArray()) {
        bad(tableRel, "retired (must be an array)");
    } else {
        std::string prev;
        for (const mg::Json& row : (*table)["retired"].asArray()) {
            Retired x;
            x.test = row["test"].asString();
            if (!startsWith(x.test, "governance.") || x.test.size() <= 11) {
                bad(tableRel, "retired test (a row without a governance.* test name)");
                continue;
            }
            if (retiredNames.count(x.test)) bad(x.test, "test (duplicate retired row)");
            if (!prev.empty() && x.test < prev) bad(x.test, "order (retired rows must be sorted by test)");
            prev = x.test;
            if (row["former_disposition"].asString() != "retire-candidate")
                bad(x.test, "former_disposition (must be retire-candidate)");
            if (!row["historical_paths"].isArray() || row["historical_paths"].asArray().empty()) {
                bad(x.test, "historical_paths (must be a non-empty list)");
            } else {
                for (const mg::Json& p : row["historical_paths"].asArray()) {
                    if (!safeRelPath(p.asString()))
                        bad(x.test, "historical_paths ('" + p.asString() + "' is not a relative path without '..')");
                    else
                        x.paths.push_back(p.asString());
                }
            }
            x.protects = trim(row["protects"].asString());
            x.replacement = trim(row["replacement"].asString());
            if (x.protects.empty()) bad(x.test, "protects (empty; use none when purely historical)");
            if (x.protects == "none" && !x.replacement.empty()) bad(x.test, "replacement (must be empty when protects is none)");
            if (!x.protects.empty() && x.protects != "none" && x.replacement.empty())
                bad(x.test, "replacement (required: the registered test that still checks the invariant)");
            if (trim(row["approved"].asString()).empty()) bad(x.test, "approved (empty approval reference)");
            if (!isMgId(row["retired_by"].asString())) bad(x.test, "retired_by (must be an MG id)");
            retiredNames.insert(x.test);
            retired.push_back(x);
        }
    }
    struct Relabel {
        std::string from, to;
    };
    std::vector<Relabel> relabels;
    std::set<std::string> fromNames;
    if (!(*table)["relabels"].isArray()) {
        bad(tableRel, "relabels (must be an array)");
    } else {
        std::string prev;
        for (const mg::Json& row : (*table)["relabels"].asArray()) {
            Relabel x{row["from"].asString(), row["to"].asString()};
            if (!startsWith(x.from, "governance.") || !startsWith(x.to, "governance.") || x.from == x.to) {
                bad(tableRel, "relabel (from and to must be different governance.* names)");
                continue;
            }
            if (fromNames.count(x.from)) bad(x.from, "from (duplicate relabel row)");
            if (!prev.empty() && x.from < prev) bad(x.from, "order (relabel rows must be sorted by from)");
            prev = x.from;
            if (retiredNames.count(x.from)) bad(x.from, "from (both retired and relabelled)");
            if (trim(row["reason"].asString()).empty()) bad(x.from, "reason (empty)");
            if (!isMgId(row["relabelled_by"].asString())) bad(x.from, "relabelled_by (must be an MG id)");
            fromNames.insert(x.from);
            relabels.push_back(x);
        }
    }

    long long absent = 0;
    for (const Retired& x : retired) {
        if (registered.count(x.test)) problems.push_back("STILL-REGISTERED " + x.test);
        if (dispositions.count(x.test)) problems.push_back("STALE-DISPOSITION " + x.test);
        for (const std::string& p : x.paths)
            if (!fs::exists(ctx.root / pathFromUtf8(p))) ++absent;  // counted, never a defect (R8F03-AC01)
        if (x.protects == "none" || x.replacement.empty()) continue;
        if (x.replacement == x.test || retiredNames.count(x.replacement)) {
            problems.push_back("UNGUARDED " + x.test + ": replacement " + x.replacement + " is retired");
        } else if (!registered.count(x.replacement)) {
            problems.push_back("UNGUARDED " + x.test + ": replacement " + x.replacement + " is not registered");
        } else {
            const auto it = dispositions.find(x.replacement);
            const std::string d = it == dispositions.end() ? std::string("missing") : it->second;
            if (d != "keep" && d != "migrate-to-typed-data")
                problems.push_back("UNGUARDED " + x.test + ": replacement " + x.replacement + " has disposition " + d);
        }
    }
    for (const Relabel& x : relabels) {
        if (registered.count(x.from)) problems.push_back("STILL-REGISTERED " + x.from);
        if (dispositions.count(x.from)) problems.push_back("STALE-DISPOSITION " + x.from);
        if (!registered.count(x.to)) problems.push_back("MISSING-TARGET " + x.to);
    }
    std::set<std::string> gone = retiredNames;
    gone.insert(fromNames.begin(), fromNames.end());
    if (!gone.empty()) {
        for (const std::string& rel : listFiles(ctx.root, ctx.files)) {
            if (!scannedFile(rel)) continue;
            const auto text = readText(ctx.root / pathFromUtf8(rel));
            if (!text) continue;
            for (const std::string& name : gone)
                if (namesWord(*text, name)) problems.push_back("STALE-REFERENCE " + rel + ": " + name);
        }
    }

    r.lines = problems;
    if (!problems.empty()) {
        r.exit = kExitDefects;
        r.lines.push_back("retirement: FAILED (" + std::to_string(problems.size()) + " problems)");
        return r;
    }
    r.lines.push_back("retirement: OK (" + std::to_string(retired.size()) + " retired, " + std::to_string(relabels.size()) +
                      " relabelled, " + std::to_string(absent) + " historical paths absent)");
    return r;
}

int runRetirement(const Context& ctx) {
    const Result r = evaluate(ctx);
    for (const auto& l : r.lines) std::cout << l << "\n";
    std::cout.flush();
    return r.exit;
}

// ---- self-test ----

std::string ctestList(const std::vector<std::string>& names, const std::string& kind = "ctestInfo") {
    std::string s = "{\"kind\":\"" + kind + "\",\"version\":{\"major\":1,\"minor\":0},\"tests\":[";
    for (std::size_t i = 0; i < names.size(); ++i) s += (i ? "," : "") + std::string("{\"name\":\"") + names[i] + "\"}";
    return s + "]}\n";
}
std::string dispTable(const std::vector<std::pair<std::string, std::string>>& rows) {
    std::string s = "{\"schema\":\"mg.r8.dispositions/1\",\"rows\":[";
    for (std::size_t i = 0; i < rows.size(); ++i)
        s += (i ? "," : "") + std::string("{\"test\":\"") + rows[i].first + "\",\"disposition\":\"" + rows[i].second + "\"}";
    return s + "]}\n";
}
std::string retiredRow(const std::string& test, const std::string& replacement = "governance.rc1_invariant",
                       const std::string& protects = "RC1 release record names the frozen candidate",
                       const std::string& former = "retire-candidate", const std::string& path = "docs/lab/rc1/old-notes.md",
                       const std::string& approved = "planted approval", const std::string& by = "MG-1087") {
    return "{\"test\":\"" + test + "\",\"former_disposition\":\"" + former + "\",\"historical_paths\":[\"" + path +
           "\"],\"protects\":\"" + protects + "\",\"replacement\":\"" + replacement + "\",\"approved\":\"" + approved +
           "\",\"retired_by\":\"" + by + "\"}";
}
std::string relabelRow(const std::string& from, const std::string& to, const std::string& by = "MG-1087") {
    return "{\"from\":\"" + from + "\",\"to\":\"" + to + "\",\"reason\":\"planted rename\",\"relabelled_by\":\"" + by + "\"}";
}
std::string table(const std::vector<std::string>& retired, const std::vector<std::string>& relabels = {},
                  const std::string& schema = kSchema) {
    std::string s = "{\"schema\":\"" + schema + "\",\"retired\":[";
    for (std::size_t i = 0; i < retired.size(); ++i) s += (i ? "," : "") + retired[i];
    s += "],\"relabels\":[";
    for (std::size_t i = 0; i < relabels.size(); ++i) s += (i ? "," : "") + relabels[i];
    return s + "]}\n";
}

void selfTestRetirement(Cases& c, const Context&) {
    TempTree t("retirement");
    auto runOn = [&]() {
        Context sub;
        sub.root = t.root();
        sub.args = {"--tests", "list.json"};
        return runCaptured(&runRetirement, sub);
    };
    const std::string old = "governance.old_rc1_text";
    const std::string inv = "governance.rc1_invariant";
    t.write("CMakePresets.json", "{\"configurePresets\": []}\n");
    t.write("tests/CMakeLists.txt", "add_test(NAME governance.rc1_invariant COMMAND x)\n");
    t.write(kDefaultDispositions, dispTable({{inv, "keep"}, {"governance.undecided_one", "undecided"}}));
    t.write("list.json", ctestList({inv, "governance.undecided_one", "docs.x"}));

    // R8F03-AC01: the old RC1 Markdown file is gone (never written here), its reading test retired and unregistered,
    // the invariant still checked by a registered keep replacement
    t.write(kDefaultTable, table({retiredRow(old)}));
    const auto ok = runOn();
    c.expect("AC01: removed historical path, retired test, kept replacement -> OK with 1 absent path",
             ok.exit == kExitOk && ok.contains("retirement: OK (1 retired, 0 relabelled, 1 historical paths absent)"));
    t.write("docs/lab/rc1/old-notes.md", "old RC1 notes\n");
    const auto present = runOn();
    c.expect("a historical path still present is not a defect",
             present.exit == kExitOk && present.contains("retirement: OK (1 retired, 0 relabelled, 0 historical paths absent)"));
    t.remove("docs/lab/rc1/old-notes.md");
    t.write(kDefaultTable, table({retiredRow(old, "", "none")}));
    const auto none = runOn();
    c.expect("purely historical (protects none) needs no replacement", none.exit == kExitOk);

    // AC01 negative: the critical invariant must still be checked separately
    t.write(kDefaultTable, table({retiredRow(old, "governance.not_registered")}));
    const auto unreg = runOn();
    c.expect("unregistered replacement refused", unreg.exit == kExitDefects &&
                                                     unreg.contains("UNGUARDED " + old + ": replacement governance.not_registered is not registered"));
    t.write(kDefaultTable, table({retiredRow(old, "governance.undecided_one")}));
    const auto undecided = runOn();
    c.expect("replacement with disposition undecided refused",
             undecided.exit == kExitDefects && undecided.contains("has disposition undecided"));
    t.write(kDefaultTable, table({retiredRow(old, old)}));
    const auto self = runOn();
    c.expect("self replacement refused", self.exit == kExitDefects && self.contains("is retired"));
    t.write(kDefaultTable, table({retiredRow("governance.a_retired", inv), retiredRow(old, "governance.a_retired")}));
    const auto chain = runOn();
    c.expect("replacement that is itself retired refused",
             chain.exit == kExitDefects && chain.contains("UNGUARDED " + old + ": replacement governance.a_retired is retired"));

    // still registered / stale disposition
    t.write(kDefaultTable, table({retiredRow(old)}));
    t.write("list.json", ctestList({inv, "governance.undecided_one", old}));
    const auto still = runOn();
    c.expect("retired test still registered refused", still.exit == kExitDefects && still.contains("STILL-REGISTERED " + old));
    t.write("list.json", ctestList({inv, "governance.undecided_one"}));
    t.write(kDefaultDispositions, dispTable({{inv, "keep"}, {old, "retire-candidate"}, {"governance.undecided_one", "undecided"}}));
    const auto staleDisp = runOn();
    c.expect("retired test keeping a disposition row refused",
             staleDisp.exit == kExitDefects && staleDisp.contains("STALE-DISPOSITION " + old));
    t.write(kDefaultDispositions, dispTable({{inv, "keep"}, {"governance.undecided_one", "undecided"}}));

    // relabels and stale references
    t.write(kDefaultTable, table({}, {relabelRow("governance.old_name", inv)}));
    const auto rel = runOn();
    c.expect("relabel accepted", rel.exit == kExitOk && rel.contains("retirement: OK (0 retired, 1 relabelled, 0 historical paths absent)"));
    t.write("list.json", ctestList({inv, "governance.undecided_one", "governance.old_name"}));
    const auto relStill = runOn();
    c.expect("relabel old name still registered refused",
             relStill.exit == kExitDefects && relStill.contains("STILL-REGISTERED governance.old_name"));
    t.write("list.json", ctestList({inv, "governance.undecided_one"}));
    t.write(kDefaultDispositions, dispTable({{inv, "keep"}, {"governance.old_name", "keep"}, {"governance.undecided_one", "undecided"}}));
    const auto relDisp = runOn();
    c.expect("relabel old name keeping a disposition row refused",
             relDisp.exit == kExitDefects && relDisp.contains("STALE-DISPOSITION governance.old_name"));
    t.write(kDefaultDispositions, dispTable({{inv, "keep"}, {"governance.undecided_one", "undecided"}}));
    t.write(kDefaultTable, table({}, {relabelRow("governance.old_name", "governance.new_missing")}));
    const auto target = runOn();
    c.expect("relabel target not registered refused",
             target.exit == kExitDefects && target.contains("MISSING-TARGET governance.new_missing"));
    t.write(kDefaultTable, table({}, {relabelRow("governance.old_name", inv)}));
    t.write("CMakePresets.json", "{\"testPresets\": [{\"filter\": {\"include\": {\"name\": \"^governance.old_name$\"}}}]}\n");
    const auto stalePreset = runOn();
    c.expect("preset filter naming an old name refused",
             stalePreset.exit == kExitDefects && stalePreset.contains("STALE-REFERENCE CMakePresets.json: governance.old_name"));
    t.write("CMakePresets.json", "{\"testPresets\": [{\"filter\": {\"include\": {\"name\": \"governance.old_name_two\"}}}]}\n");
    t.write("docs/lab/history.md", "governance.old_name was renamed\n");
    t.write("cmake/gate_steps.cmake", "set(x \"governance.old_name.extra\")\n");
    const auto word = runOn();
    c.expect("whole-word match only; docs/ never scanned", word.exit == kExitOk);
    t.write("tests/r6/area.cmake", "set_tests_properties(governance.old_name PROPERTIES LABELS x)\n");
    const auto staleReg = runOn();
    c.expect("registration file naming an old name refused",
             staleReg.exit == kExitDefects && staleReg.contains("STALE-REFERENCE tests/r6/area.cmake: governance.old_name"));
    t.remove("tests/r6/area.cmake");

    // BAD rows
    auto badCase = [&](const std::string& name, const std::string& text, const std::string& needle) {
        t.write(kDefaultTable, text);
        const auto o = runOn();
        c.expect(name, o.exit == kExitDefects && o.contains(needle));
    };
    badCase("wrong schema", table({}, {}, "mg.r8.retirement/0"), "BAD tests/governance/retirement.json: schema");
    badCase("former disposition not retire-candidate", table({retiredRow(old, inv, "p", "keep")}),
            "BAD " + old + ": former_disposition");
    badCase("historical path with ..", table({retiredRow(old, inv, "p", "retire-candidate", "../x.md")}),
            "BAD " + old + ": historical_paths");
    badCase("replacement given for none", table({retiredRow(old, inv, "none")}), "BAD " + old + ": replacement (must be empty");
    badCase("replacement missing for an invariant", table({retiredRow(old, "")}), "BAD " + old + ": replacement (required");
    badCase("empty approval", table({retiredRow(old, inv, "p", "retire-candidate", "d.md", "")}), "BAD " + old + ": approved");
    badCase("retired_by not an MG id", table({retiredRow(old, inv, "p", "retire-candidate", "d.md", "a", "R8")}),
            "BAD " + old + ": retired_by");
    badCase("unsorted retired rows", table({retiredRow("governance.z_old"), retiredRow(old)}), "BAD " + old + ": order");
    badCase("duplicate retired row", table({retiredRow(old), retiredRow(old)}), "BAD " + old + ": test (duplicate");
    badCase("both retired and relabelled", table({retiredRow(old)}, {relabelRow(old, inv)}), "BAD " + old + ": from (both");
    badCase("relabel without MG id", table({}, {relabelRow("governance.old_name", inv, "x")}),
            "BAD governance.old_name: relabelled_by");

    // input errors
    t.write(kDefaultTable, table({}));
    t.write("list.json", ctestList({"docs.x"}));
    const auto noGov = runOn();
    c.expect("list without governance tests is an input error", noGov.exit == kExitError && noGov.contains("lists no governance tests"));
    t.write("list.json", ctestList({inv}, "other"));
    const auto kind = runOn();
    c.expect("non-json-v1 list is an input error", kind.exit == kExitError && kind.contains("is not a CTest json-v1 list"));
    t.write("list.json", ctestList({inv}));
    t.remove(kDefaultTable);
    const auto noTable = runOn();
    c.expect("missing table is an input error", noTable.exit == kExitError && noTable.contains("error: cannot read tests/governance/retirement.json"));
    t.write(kDefaultTable, table({}));
    t.remove(kDefaultDispositions);
    const auto noDisp = runOn();
    c.expect("missing disposition table is an input error", noDisp.exit == kExitError && noDisp.contains("error: cannot read tests/governance/dispositions.json"));
    t.remove("list.json");
    const auto noList = runOn();
    c.expect("missing list is an input error", noList.exit == kExitError && noList.contains("error: cannot read list.json"));
}

}  // namespace

MG_REPO_CHECK(retirement, "retirement",
              "MG-1087 (R8F03-AC01): retired/relabelled governance tests are unregistered, keep their invariant guarded "
              "and are no longer named in gate/preset/registration files",
              runRetirement, selfTestRetirement);

}  // namespace mg::repo_check
