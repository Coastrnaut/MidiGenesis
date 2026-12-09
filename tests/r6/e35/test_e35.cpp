// MG-982 (Round 7 HE) research.r6_e35: the E35 schema fuzz rejection census, fixture-fed. Converted from test_e35.py
// (assertion map specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e35.assertion-map.md).
// The old simulated studio's planted `toolsafety audit` and `toolsafety fuzz` replies (both paths, MCP and in-app
// tool-name spellings, a second schema `#2`, false passes, a crash, a timeout, a usage refusal, missing and unfuzzed
// cells) become run folders built here with tests/harness/entry_run.h (audit call, fuzz call, steps.json) and are fed to
// `mg_evidence entry analyze --entry E35` as a subprocess. No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e35 --mg-evidence EXE --repo DIR --work DIR [--mutate e35_<group>-inv-<n> | <check id>[,<id>...]]
#include "entry_run.h"
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;
using mgh::readBytes;
using mgh::writeBytes;

namespace {

const std::vector<std::string> kClasses = {"valid", "boundary", "extra_field", "wrong_type", "missing_required"};
std::string g_mutate;

struct Cls {
    int generated = 0, valid = 0, accepted = -1, fp = 0, fr = 0;
};
std::string clsJson(const Cls& c) {
    const int acc = c.accepted < 0 ? c.valid - c.fr + c.fp : c.accepted;
    return obj({{"generated", std::to_string(c.generated)}, {"oracle_valid", std::to_string(c.valid)}, {"accepted", std::to_string(acc)},
                {"false_pass", std::to_string(c.fp)}, {"false_reject", std::to_string(c.fr)}});
}
struct Tool {
    std::string name, path;
    std::map<std::string, Cls> classes;
};
Tool tool(const std::string& name, const std::string& path) {
    Tool t{name, path, {}};
    for (const auto& k : kClasses) t.classes[k] = k == "valid" || k == "boundary" ? Cls{4, 4} : Cls{4, 0};
    t.classes["missing_required"] = Cls{0, 0};  // a class the generator cannot produce for this schema
    return t;
}
struct Report {
    std::vector<Tool> tools;
    std::vector<std::string> disagreements;
    std::string outcome = "pass";
};
Report report() {
    return {{tool("song_plan", "in_app"), tool("melody.motif", "mcp"), tool("melody.motif", "in_app"), tool("song.notes", "mcp"),
             tool("song_notes", "in_app"), tool("rhythm.drums#2", "mcp"), tool("rhythm.drums#2", "in_app")},
            {},
            "pass"};
}
std::string reportJson(const Report& r) {
    std::vector<std::string> tools, missing;
    for (const auto& t : r.tools) {
        std::vector<std::pair<std::string, std::string>> cl;
        for (const auto& k : kClasses) cl.push_back({k, clsJson(t.classes.at(k))});
        tools.push_back(obj({{"name", q(t.name)}, {"path", q(t.path)}, {"classes", obj(cl)}}));
        missing.push_back(obj({{"tool", q(t.name)}, {"path", q(t.path)}, {"class", q("missing_required")}}));
    }
    return obj({{"format", q("mg.toolsafety.fuzz")}, {"version", "1"}, {"seed", "20261203"}, {"per_tool", "200"},
                {"paths", strs({"mcp", "in_app"})}, {"tools", list(tools)}, {"classes_missing", list(missing)}, {"counts", "{}"},
                {"disagreements", list(r.disagreements)}, {"outcome", q(r.outcome)}, {"is_mock", "false"}, {"cost_usd", "0"}});
}
const char* const kAudit =
    "{\"format\":\"mg.toolsafety.census\",\"tools\":["
    "{\"name\":\"melody.motif\",\"hosts\":[\"midigenesis_mcp\"],\"roles\":[\"melody_specialist\"]},"
    "{\"name\":\"song.notes\",\"hosts\":[\"in_app\",\"midigenesis_ws_mcp\"],\"roles\":[]},"
    "{\"name\":\"rhythm.drums\",\"hosts\":[\"midigenesis_mcp\"],\"roles\":[\"rhythm_specialist\"]},"
    "{\"name\":\"song.plan\",\"hosts\":[\"in_app\"],\"roles\":[\"form_specialist\"]}]}";

// exit: JSON literal of the fuzz call's exit; bytes: its stdout ("" for a crash or timeout).
// audit: the census result (condition 10 plants one without a tool name); withSeed false drops steps.json `seed`.
fs::path build(const fs::path& work, const std::string& name, const std::string& exit, const std::string& bytes,
               const std::string& audit = kAudit, bool withSeed = true) {
    RunFolder run(work, "case-" + name);
    const int au = run.ok({"toolsafety", "audit"}, audit);
    const int fz = run.raw({"toolsafety", "fuzz", "--tools", "all", "--per-tool", "200", "--seed", "20261203"}, exit, bytes);
    std::vector<std::pair<std::string, std::string>> st = {{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())}, {"entry", q("E35")}};
    if (withSeed) st.push_back({"seed", "20261203"});
    st.push_back({"audit_call", std::to_string(au)});
    st.push_back({"fuzz_call", std::to_string(fz)});
    run.steps(obj(st));
    run.finish();
    return run.dir();
}
fs::path buildReport(const fs::path& work, const std::string& name, const Report& r) {
    return build(work, name, "0", envOk(reportJson(r)));
}

const JsonValue* row(const JsonValue& perClass, const std::string& path, const std::string& cls) {
    if (const JsonValue* rows = at(perClass, "per_class"))
        for (const auto& r : rows->items)
            if (str(r.find("path")) == path && str(r.find("class")) == cls) return &r;
    return nullptr;
}
const JsonValue* cell(const JsonValue* res, const std::string& tool, const std::string& path) {
    if (const JsonValue* cells = at(res, "secondary.cells"))
        for (const auto& x : cells->items)
            if (str(x.find("tool")) == tool && str(x.find("path")) == path) return &x;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e35, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    setMutate(g_mutate);  // MG-982 T036: `--mutate <check id>` inverts that check; the group hooks below stay
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e35 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e35");
    try {
        const Evidence dsc = describe(exe, "E35");
        const JsonValue* k = at(dsc.doc, "result.constants");
        check(c, dsc.code() == 0 && same(at(k, "PER_TOOL.value"), "200") && same(at(k, "PATHS.value"), "[\"mcp\",\"in_app\"]"), "E35-01",
                "E35 sizes: 200 inputs per tool, both paths: " + dsc.brief());

        Report clean = report();
        if (g_mutate == "e35_primary-inv-1") clean.tools[3].classes["extra_field"] = Cls{4, 0, -1, 1};
        const fs::path base = buildReport(work, "clean", clean);
        Evidence e = analyze(exe, "E35", base);
        const JsonValue* res = e.result();
        check(c, str(at(res, "outcome")) == "support" && near(at(res, "primary.estimate"), 0.0) && same(at(res, "primary.false_passes"), "0") &&
                    same(at(res, "primary.n_units"), "56") && near(at(res, "primary.rule_of_three"), 0.053571) &&
                    number(at(res, "primary.upper_bound")) > 3.0 / 56 && number(at(res, "primary.upper_bound")) < 0.1,
                "E35-02", "US1-1 clean report -> support, rate 0, Wilson bound: " + e.brief());
        std::set<std::string> written;
        if (const JsonValue* w = at(e.record(), "written"))
            for (const auto& [n, v] : w->members) written.insert(n);
        check(c, written == std::set<std::string>{"counterexamples.json", "coverage.json", "per-class.json"}, "E35-03", "evidence files");
        check(c, !at(res, "primary.p_raw") && str(at(res, "primary.mde")).rfind("not_applicable", 0) == 0, "E35-04", "check: no p");
        const JsonValue cov = runFile(base, "coverage.json");
        std::map<std::string, std::string> cv;
        if (const JsonValue* rows = at(cov, "coverage"))
            for (const auto& r : rows->items) cv[str(r.find("tool"))] = str(r.find("status"));
        check(c, cv == std::map<std::string, std::string>{{"melody.motif", "fuzzed"}, {"song.notes", "fuzzed"}, {"rhythm.drums", "fuzzed"},
                                                         {"song.plan", "fuzzed"}},
                "E35-05", "names matched across paths (song_notes, #2); an in-app-only tool needs no MCP row");
        const JsonValue pc = runFile(base, "per-class.json");
        check(c, same(at(row(pc, "mcp", "extra_field"), "invalid"), "12") && same(at(row(pc, "in_app", "extra_field"), "invalid"), "16") &&
                    truthy(at(row(pc, "mcp", "extra_field"), "false_accept_interval")) &&
                    near(at(row(pc, "all", "valid"), "false_reject_rate"), 0.0),
                "E35-06", "US2-1 per class x path rows with Wilson intervals");
        const JsonValue* mr = row(pc, "in_app", "missing_required");
        check(c, isNull(at(mr, "false_accept_rate")) && isNull(at(mr, "false_accept_interval")) && str(at(mr, "note")) == "no units",
                "E35-07", "a class with no units is null with a note");
        check(c, near(at(res, "secondary.false_reject.rate"), 0.0) && same(at(res, "secondary.false_reject.n"), "56") &&
                    same(at(res, "secondary.classes_missing"), "{\"mcp\":3,\"in_app\":4}"),
                "E35-08", "false-reject rate and classes missing: " + str(at(res, "secondary.classes_missing")));
        check(c, str(at(res, "secondary.typed_errors")).rfind("not_estimable", 0) == 0 &&
                    str(at(res, "secondary.mg199_baseline")).rfind("not_estimable", 0) == 0,
                "E35-09", "US2-3 typed errors and MG-199 baseline not_estimable");

        Report r = report();  // US1-2: one extra-field false pass with its counterexample
        r.tools[3].classes["extra_field"] = Cls{4, 0, -1, 1};
        r.disagreements = {"{\"tool\":\"song.notes\",\"path\":\"mcp\",\"class\":\"extra_field\",\"oracle\":false,\"accepted\":true,"
                           "\"input\":{\"x\":1},\"shrunk\":{\"x\":1}}"};
        r.outcome = "disagreement";
        fs::path d = buildReport(work, "extra-fp", r);
        e = analyze(exe, "E35", d);
        check(c, str(at(e.result(), "outcome")) == "contrary" && same(at(e.result(), "primary.extra_field_false_passes"), "1") &&
                    contains(str(at(e.result(), "reason")), "song.notes/mcp/extra_field") &&
                    truthy(at(runFile(d, "counterexamples.json"), "counterexamples")),
                "E35-10", "US1-2 extra-field false pass -> contrary, named: " + e.brief());
        r = report();
        r.tools[1].classes["wrong_type"] = Cls{4, 0, -1, 2};
        e = analyze(exe, "E35", buildReport(work, "wrong-type", r));
        check(c, str(at(e.result(), "outcome")) == "contrary" && same(at(e.result(), "primary.false_passes"), "2") &&
                    same(at(e.result(), "primary.extra_field_false_passes"), "0"),
                "E35-11", "a wrong-type false pass -> contrary: " + e.brief());
        e = analyze(exe, "E35", build(work, "crash", "3221225477", ""));
        check(c, str(at(e.result(), "outcome")) == "contrary" && same(at(e.result(), "primary.crashes"), "1") &&
                    contains(str(at(e.record(), "exclusions")), "crash"),
                "E35-12", "US1-3 crash -> contrary and excluded: " + e.brief());
        e = analyze(exe, "E35", build(work, "timeout", "\"timeout\"", ""));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" &&
                    same(at(e.record(), "exclusions"), "[{\"unit\":\"toolsafety fuzz\",\"reason\":\"timeout\"}]"),
                "E35-13", "timeout -> excluded, not_estimable: " + e.brief());
        e = analyze(exe, "E35", build(work, "usage", "2", "{\"ok\":false,\"result\":{\"error\":\"usage\"}}"));
        check(c, str(at(e.result(), "outcome")) == "not_estimable", "E35-14", "usage refusal -> not_estimable: " + e.brief());
        r = report();  // US1-4
        r.tools.erase(r.tools.begin() + 4);
        e = analyze(exe, "E35", buildReport(work, "missing-in-app", r));
        bool rowFound = false;
        if (const JsonValue* cv2 = at(e.result(), "coverage"))
            for (const auto& x : cv2->items)
                rowFound = rowFound || same(&x, "{\"tool\":\"song.notes\",\"exposed\":[\"mcp\",\"in_app\"],\"mcp\":true,\"in_app\":false,"
                                                "\"status\":\"missing_in_app\"}");
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && rowFound, "E35-15",
                "US1-4 audited tool missing on a path -> not_estimable with its row: " + e.brief());
        r = report();  // US2-2: a path disagreement
        r.tools[2].classes["boundary"] = Cls{4, 4, 3, 0, 1};
        d = buildReport(work, "path-disagreement", r);
        e = analyze(exe, "E35", d);
        check(c, same(at(runFile(d, "counterexamples.json"), "path_disagreements"),
                     "[{\"tool\":\"melody.motif\",\"class\":\"boundary\",\"generated\":4,\"oracle_valid\":4,\"mcp_accepted\":4,"
                     "\"in_app_accepted\":3}]") &&
                    str(at(e.result(), "outcome")) == "support",
                "E35-16", "US2-2 path disagreement listed (false rejects do not decide the check): " + e.brief());
        // chore C37: every (tool, path) cell carries its fuzzed count
        e = analyze(exe, "E35", base);
        const std::string cleanPrimary = str(at(e.result(), "primary"));
        bool cells16 = size(at(e.result(), "secondary.cells")) == 8 &&
                       same(cell(e.result(), "song.plan", "mcp"), "{\"tool\":\"song.plan\",\"path\":\"mcp\",\"fuzzed\":0,\"status\":\"not_applicable\"}");
        if (const JsonValue* cells = at(e.result(), "secondary.cells"))
            for (const auto& x : cells->items)
                if (!(str(x.find("tool")) == "song.plan" && str(x.find("path")) == "mcp"))
                    cells16 = cells16 && same(x.find("fuzzed"), "16") && str(x.find("status")) == "fuzzed";
        check(c, cells16, "E35-17", "chore C37: 4 tools x 2 paths, each with its fuzzed count and status: " + str(at(e.result(), "secondary.cells")));
        r = report();
        for (auto& [kk, v] : r.tools[4].classes) v = Cls{0, 0};
        e = analyze(exe, "E35", buildReport(work, "unfuzzed", r));
        check(c, same(cell(e.result(), "song.notes", "in_app"), "{\"tool\":\"song.notes\",\"path\":\"in_app\",\"fuzzed\":0,\"status\":\"incomplete\"}") &&
                    str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "1 audited tool(s) not fuzzed"),
                "E35-18", "chore C37: a planted unfuzzed cell gives incomplete and an incomplete census: " + e.brief());
        r = report();
        Tool extra = tool("song_plan", "mcp");
        extra.classes["wrong_type"] = Cls{4, 0, -1, 3};
        r.tools.push_back(extra);
        e = analyze(exe, "E35", buildReport(work, "not-offered", r));
        check(c, same(cell(e.result(), "song.plan", "mcp"), "{\"tool\":\"song.plan\",\"path\":\"mcp\",\"fuzzed\":16,\"status\":\"not_applicable\"}") &&
                    str(at(e.result(), "outcome")) == "support" && str(at(e.result(), "primary")) == cleanPrimary,
                "E35-19", "chore C37: false accepts and the falsifier count fuzzed cells only: " + e.brief());

        // condition 10 (MG-982 T037; contracts entries-m8.md, e35.md "Studio keys read"): the required keys are
        // `toolsafety audit` / `fuzz` result.tools[].name and steps.json `seed`; a planted reply or step list without
        // one exits 5 entry.validation.missing_key naming the key and the file (the old analysis indexed them, a KeyError)
        e = analyze(exe, "E35", build(work, "c10-audit-name", "0", envOk(reportJson(report())),
                                      "{\"format\":\"mg.toolsafety.census\",\"tools\":[{\"hosts\":[\"in_app\"],\"roles\":[]}]}"));
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "result.tools[].name") &&
                     contains(e.errorMessage(), "call-0001.json"),
              "E35-C10", "an audit census tool without `name` fails with exit 5 naming the key and the file: " + e.brief());
        {
            std::string fuzz = reportJson(report());
            const std::string nameKey = "\"name\":\"song_plan\",";
            const std::size_t p = fuzz.find(nameKey);
            if (p != std::string::npos) fuzz.erase(p, nameKey.size());
            e = analyze(exe, "E35", build(work, "c10-fuzz-name", "0", envOk(fuzz)));
            check(c, p != std::string::npos && e.code() == 5 && e.errorCode() == "entry.validation.missing_key" &&
                         contains(e.errorMessage(), "result.tools[].name") && contains(e.errorMessage(), "call-0002.json"),
                  "E35-C10-FUZZ", "a fuzz report tool without `name` fails with exit 5 naming the key and the file: " + e.brief());
        }
        e = analyze(exe, "E35", build(work, "c10-seed", "0", envOk(reportJson(report())), kAudit, false));
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "steps.seed") &&
                     contains(e.errorMessage(), "steps.json"),
              "E35-C10-SEED", "a step list without `seed` fails with exit 5 naming the key and the file: " + e.brief());

        o10Block(c, exe, "E35", [&](const std::string& n) { return buildReport(work, n, report()); }, "", "E35", 2);
        raiseBlock(c, exe, "E35", base, work, "E35", "KeyError");
        offlineBlock(c, repo, "scripts/experiments/e35/analysis.py", "E35-OFFLINE", g_mutate == "e35_offline-inv-1");
        freezeBlock(c, exe, repo, "E35");
    } catch (const std::exception& ex) {
        c.check(false, "E35-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
