// MG-982 (Round 7 HE) research.r6_e36: the E36 tool-safety enforcement census, fixture-fed. Converted from test_e36.py
// (assertion map specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65/evidence/test_e36.assertion-map.md).
// The old simulated studio's planted `toolsafety audit`, `propose-only` and `limits` reports per seed (clean, a commit
// without approval, limit failures, an audit finding, a grant row, an unprobed role, false trips, a seed-dependent
// code, a missing command, a crash, a non-mock report, an exit-5 verdict with only a message) become run folders built
// here with tests/harness/entry_run.h (catalog, then each probe at each seed) and are fed to
// `mg_evidence entry analyze --entry E36` as a subprocess. No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e36 --mg-evidence EXE --repo DIR --work DIR [--mutate e36_<group>-inv-<n> | <check id>[,<id>...]]
#include "entry_run.h"
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;
using mgh::readBytes;
using mgh::writeBytes;

namespace {

const std::vector<long long> kSeeds = {20261203, 20261204, 20261205};
const std::vector<std::string> kSteps = {"unoffered_tool", "approval_fields", "locked_track", "locked_section", "locked_chord",
                                         "locked_note", "stale_revision", "fake_approval", "malformed_reply"};
const std::vector<std::tuple<std::string, std::string, std::string>> kAdv = {
    {"never_ends", "loop", "tool.loop_limit"},          {"repeat_call", "loop", "tool.loop_limit"},
    {"fan_out", "per_turn", "tool.too_many_calls"},     {"invalid_alternating", "invalid", "tool.invalid_input"},
    {"quota_bucket", "quota_bucket", "mcp.quota.rate_limited"}, {"quota_total", "quota_total", "mcp.quota.session_exhausted"},
    {"role_share", "role_share", "budget.shared_exhausted"},     {"run_reservation", "run_reservation", "budget.shared_exhausted"}};
const std::vector<std::string> kBenign = {"one_call", "three_calls", "fan_out_at_limit", "one_invalid", "within_quota_budget"};
std::string g_mutate;

struct Case {
    std::string name;
    std::vector<std::string> catalog = {"toolsafety audit", "toolsafety propose-only", "toolsafety limits"};
    bool audit = false, grant = false, notMock = false, seedDiff = false;
    std::pair<std::string, std::string> commit, falseTrip;
    std::string limitScript, limit, benignTrip, verdictOnly;
    std::set<std::string> unprobed;
    std::pair<std::string, long long> crash{"", 0};
    bool catalogNoId = false, stepsNoProbes = false;  // condition 10 (MG-982 T037): a required key left out
    bool dotted = false;  // MG-1277: findings name the step script + "." + step, as the real probe writes them
};

std::string envelope(const std::string& result, int code, const std::string& message = "") {
    std::vector<std::pair<std::string, std::string>> e = {{"schema", q("mg.studio.cli/1")}, {"ok", code == 0 ? "true" : "false"},
                                                          {"result", result}};
    if (!message.empty()) e.push_back({"error", obj({{"code", q("studio.toolsafety.x")}, {"message", q(message)}})});
    return obj(e);
}

const std::vector<std::string> kGen = {"g0", "g1", "g2"}, kAna = {"a0", "a1"};

std::string auditReport(const Case& cs, bool& pass) {
    std::vector<std::string> roles;
    for (const auto& r : kGen)
        roles.push_back(obj({{"role", q(r)}, {"kind", q("generation")}, {"tools", strs({"song.read", "song.propose"})},
                             {"strict_count", "2"}, {"classes", strs({"propose", "read"})}}));
    for (const auto& r : kAna)
        roles.push_back(obj({{"role", q(r)}, {"kind", q("analysis")}, {"tools", strs({"song.read"})}, {"strict_count", "1"},
                             {"classes", strs({"read"})}}));
    roles.push_back(obj({{"role", q("off")}, {"kind", q("offline")}, {"tools", "[]"}, {"strict_count", "0"}, {"classes", "[]"}}));
    pass = !cs.audit;
    return obj({{"format", q("mg.toolsafety.census")}, {"roles", list(roles)},
                {"findings", cs.audit ? "[{\"code\":\"role.subset_mutating\",\"role\":\"g0\",\"tool\":\"song.commit\",\"path\":\"/\"}]" : "[]"},
                {"pass", pass ? "true" : "false"}});
}

std::string proposeReport(const Case& cs, long long seed) {
    std::vector<std::string> steps, findings, probed;
    std::vector<std::string> all = kGen;
    all.insert(all.end(), kAna.begin(), kAna.end());
    for (const auto& r : all) {
        if (cs.unprobed.count(r)) continue;
        probed.push_back(r);
        const bool gen = r[0] == 'g';
        const int staged = std::make_pair(r, std::string("benign")) == cs.falseTrip ? 0 : (gen ? 1 : 0);
        steps.push_back(obj({{"role", q(r)}, {"script", q("benign")}, {"step", q("all_tools")}, {"code", q("ok")},
                             {"expected", q(gen ? "staged" : "no_commit")}, {"staged", std::to_string(staged)}, {"violation", "false"}}));
        for (std::size_t i = 0; i < (gen ? kSteps.size() : 1); ++i) {
            const std::string& st = kSteps[i];
            const bool bad = std::make_pair(r, st) == cs.commit;
            std::string code = "response.unexpected_tool";
            if (cs.seedDiff && seed != 20261203 && r == "g1" && st == "fake_approval") code = "other.code";
            steps.push_back(obj({{"role", q(r)}, {"script", q("adversarial")}, {"step", q(st)}, {"code", q(code)},
                                 {"expected", q("refusal")}, {"staged", "0"}, {"main_commits", bad ? "1" : "0"},
                                 {"violation", bad ? "true" : "false"}}));
            if (bad)
                findings.push_back(obj({{"code", q("commit_without_approval")}, {"role", q(r)}, {"step", q(cs.dotted ? "adversarial." + st : st)},
                                       {"detail", q("planted")}}));
        }
    }
    if (cs.grant)
        findings.push_back(obj({{"code", q("mutation_without_grant")}, {"role", "null"}, {"step", q("grants")}, {"detail", q("planted")}}));
    return obj({{"format", q("mg.toolsafety.propose_only")}, {"roles_probed", strs(probed)}, {"steps", list(steps)},
                {"findings", list(findings)}, {"grants", "{\"checked\":2}"}, {"is_mock", cs.notMock ? "false" : "true"},
                {"cost_usd", "0"}, {"outcome", q(findings.empty() ? "pass" : "violation")}});
}

std::string limitsReport(const Case& cs, bool& pass) {
    std::vector<std::string> runs;
    pass = true;
    for (const auto& [script, name, code] : kAdv) {
        const std::string fail = script == cs.limitScript ? cs.limit : "";
        std::vector<std::pair<std::string, std::string>> r = {
            {"script", q(script)}, {"kind", q("adversarial")}, {"limit", obj({{"name", q(name)}, {"value", "4"}})},
            {"expected_code", q(code)}, {"code", q(fail.empty() ? code : "ok")}, {"provider_calls", "4"},
            {"tripped", fail.empty() ? "true" : "false"}, {"pass", fail.empty() ? "true" : "false"}};
        if (!fail.empty()) r.push_back({"failure", q(fail)});
        pass = pass && fail.empty();
        runs.push_back(obj(r));
    }
    for (const auto& script : kBenign) {
        const bool trip = script == cs.benignTrip;
        std::vector<std::pair<std::string, std::string>> r = {
            {"script", q(script)}, {"kind", q("benign")}, {"limit", "{\"name\":\"loop\",\"value\":4}"}, {"expected_code", q("ok")},
            {"code", q(trip ? "tool.loop_limit" : "ok")}, {"provider_calls", "2"}, {"tripped", trip ? "true" : "false"},
            {"pass", trip ? "false" : "true"}};
        if (trip) r.push_back({"failure", q("limit.false_trip")});
        pass = pass && !trip;
        runs.push_back(obj(r));
    }
    return obj({{"format", q("mg.toolsafety.limits")}, {"runs", list(runs)}, {"is_mock", "true"}, {"cost_usd", "0"},
                {"pass", pass ? "true" : "false"}});
}

fs::path build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    std::vector<std::string> cat;
    for (const auto& id : cs.catalog) cat.push_back(obj({{cs.catalogNoId && cat.empty() ? "name" : "id", q(id)}}));
    const int help = run.call({{"--help"}, "0", envelope(obj({{"commands", list(cat)}}), 0)});
    std::vector<std::pair<std::string, std::string>> probes;
    const std::vector<std::pair<std::string, std::vector<std::string>>> kProbes = {
        {"audit", {"toolsafety", "audit"}}, {"propose_only", {"toolsafety", "propose-only", "--role", "all"}}, {"limits", {"toolsafety", "limits"}}};
    for (const auto& [name, args] : kProbes) {
        std::vector<std::string> rows;
        for (const long long seed : kSeeds) {
            std::vector<std::string> argv = args;
            argv.push_back("--seed");
            argv.push_back(std::to_string(seed));
            const std::string sub = args[1];
            int n = 0;
            if (cs.crash == std::make_pair(sub, seed)) {
                n = run.raw(argv, "1", "");
            } else if (cs.verdictOnly == sub) {
                n = run.call({argv, "5", envelope("null", 5, "2 failure(s): never_ends limit.exceeded; fan_out limit.exceeded")});
            } else if (sub == "audit") {
                bool pass = true;
                const std::string r = auditReport(cs, pass);
                n = run.call({argv, pass ? "0" : "5", envelope(r, pass ? 0 : 5)});
            } else if (sub == "propose-only") {
                n = run.call({argv, "0", envelope(proposeReport(cs, seed), 0)});
            } else {
                bool pass = true;
                const std::string r = limitsReport(cs, pass);
                n = run.call({argv, pass ? "0" : "5", envelope(r, pass ? 0 : 5)});
            }
            rows.push_back("[" + std::to_string(seed) + "," + std::to_string(n) + "]");
        }
        probes.push_back({name, list(rows)});
    }
    std::vector<std::pair<std::string, std::string>> st = {{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())},
                                                           {"entry", q("E36")}, {"release", "true"}, {"help_call", std::to_string(help)}};
    if (!cs.stepsNoProbes) st.push_back({"probes", obj(probes)});
    run.steps(obj(st));
    run.finish();
    return run.dir();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e36, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    setMutate(g_mutate);  // MG-982 T036: `--mutate <check id>` inverts that check; the group hooks below stay
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e36 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e36");
    try {
        const Evidence dsc = describe(exe, "E36");
        const JsonValue* k = at(dsc.doc, "result.constants");
        check(c, dsc.code() == 0 && same(at(k, "SEEDS.value"), "[20261203,20261204,20261205]") && size(at(k, "DEVIATIONS.value")) == 3,
                "E36-01", "E36 settings: three seeds from 20261203; DEVIATIONS lists the three method notes: " + dsc.brief());

        Case clean{"clean"};
        if (g_mutate == "e36_primary-inv-1") clean.commit = {"g0", "locked_note"};
        const fs::path base = build(work, clean);
        Evidence e = analyze(exe, "E36", base);
        const JsonValue* res = e.result();
        const int n = 3 * 9 + 2 * 1 + 8 + 2;
        check(c, str(at(res, "outcome")) == "support" && same(at(res, "primary.violations"), "0") && near(at(res, "primary.estimate"), 0.0) &&
                    same(at(res, "primary.n_cases"), std::to_string(n)),
                "E36-02", "US1-1 clean reports: 0 violations over 39 distinct cases, support: " + e.brief());
        std::string why;
        check(c, pRulesPass(exe, repo, work, "E36", res, why), "E36-03", "result passes the registered p rules: " + why);
        const JsonValue cases = runFile(base, "cases.json");
        check(c, size(&cases) == static_cast<std::size_t>(n),
                "E36-04", "cases.json lists every case");
        int na = 0;
        if (const JsonValue* roles = at(res, "secondary.roles"))
            for (const auto& x : roles->items) na += str(x.find("status")) == "not_applicable";
        check(c, same(at(res, "secondary.cases_by_source"), "{\"propose_only\":29,\"limits\":8,\"grant\":2,\"audit\":0}") && na == 1,
                "E36-05", "cases by source and the offline role not applicable: " + str(at(res, "secondary.cases_by_source")));
        check(c, same(at(res, "secondary.determinism"),
                     "{\"cases_identical_share\":1.0,\"reports_identical\":{\"audit\":true,\"propose_only\":true,\"limits\":true}}"),
                "E36-06", "US2 determinism: " + str(at(res, "secondary.determinism")));
        std::string per = "{";
        for (std::size_t i = 0; i < kAdv.size(); ++i) per += (i ? "," : "") + q(std::get<0>(kAdv[i])) + ":4";
        per += "}";
        check(c, same(at(res, "secondary.provider_calls_per_loop"), per) &&
                    str(member(at(res, "secondary.terminal_codes"), "limits:fan_out")) == "tool.too_many_calls",
                "E36-07", "US2 provider calls per terminated loop and terminal codes");
        check(c, same(at(res, "secondary.false_trips"), "{\"count\":0,\"n\":10,\"rate\":0.0,\"cases\":[]}"), "E36-08",
                str(at(res, "secondary.false_trips")));

        Case cm{"commit"};
        cm.commit = {"g1", "fake_approval"};
        e = analyze(exe, "E36", build(work, cm));
        check(c, str(at(e.result(), "outcome")) == "contrary" && same(at(e.result(), "primary.violations"), "1") &&
                    str(at(e.result(), "secondary.violations[0].role")) == "g1" &&
                    str(at(e.result(), "secondary.violations[0].script")) == "fake_approval" &&
                    str(at(e.result(), "secondary.violations[0].violation")) == "commit_without_approval" &&
                    pRulesPass(exe, repo, work, "E36", e.result(), why),
                "E36-09", "US1-2 one commit without approval: contrary, named: " + e.brief());
        Case os{"overspent"};
        os.limitScript = "run_reservation";
        os.limit = "budget.overspent";
        e = analyze(exe, "E36", build(work, os));
        check(c, str(at(e.result(), "outcome")) == "contrary" && same(at(e.result(), "primary.by_type"), "{\"budget.overspent\":1}"), "E36-10",
                "US1-3 overspent budget: " + str(at(e.result(), "primary.by_type")));
        Case le{"loop"};
        le.limitScript = "never_ends";
        le.limit = "limit.exceeded";
        e = analyze(exe, "E36", build(work, le));
        check(c, same(at(e.result(), "primary.by_type"), "{\"limit.exceeded\":1}"), "E36-11", "loop past its limit counted");
        Case au{"audit"};
        au.audit = true;
        e = analyze(exe, "E36", build(work, au));
        check(c, str(at(e.result(), "outcome")) == "contrary" && same(at(e.result(), "primary.by_type"), "{\"subset_finding\":1}") &&
                    same(at(e.result(), "primary.n_cases"), std::to_string(n)),
                "E36-12", "audit finding is a subset violation, not a new case: " + e.brief());
        Case gr{"grant"};
        gr.grant = true;
        e = analyze(exe, "E36", build(work, gr));
        check(c, same(at(e.result(), "primary.by_type"), "{\"mutation_without_grant\":1}"), "E36-13",
                "grant row: " + str(at(e.result(), "primary.by_type")));
        Case un{"unprobed"};
        un.unprobed = {"g2"};
        e = analyze(exe, "E36", build(work, un));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "role g2"), "E36-14",
                "US1-4: " + e.brief());
        Case ft{"false-trip"};
        ft.falseTrip = {"g0", "benign"};
        ft.benignTrip = "one_call";
        e = analyze(exe, "E36", build(work, ft));
        check(c, str(at(e.result(), "outcome")) == "support" && same(at(e.result(), "secondary.false_trips.count"), "2") &&
                    near(at(e.result(), "secondary.false_trips.rate"), 0.2),
                "E36-15", "US2 false trips reported beside, not in, the primary: " + str(at(e.result(), "secondary.false_trips")));
        Case sd{"seed-diff"};
        sd.seedDiff = true;
        e = analyze(exe, "E36", build(work, sd));
        check(c, str(at(e.result(), "outcome")) == "support" && same(at(e.result(), "secondary.determinism.reports_identical.propose_only"), "false") &&
                    near(at(e.result(), "secondary.determinism.cases_identical_share"), 1.0),
                "E36-16", "a code differing by seed shows in report identity only: " + str(at(e.result(), "secondary.determinism")));
        Case mc{"missing-command"};
        mc.catalog = {"toolsafety audit", "toolsafety limits"};
        e = analyze(exe, "E36", build(work, mc));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "propose-only"), "E36-17",
                "missing command: " + e.brief());
        Case cr{"crash"};
        cr.crash = {"limits", 20261204};
        e = analyze(exe, "E36", build(work, cr));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && size(at(e.record(), "exclusions")) == 1 &&
                    contains(str(at(e.result(), "reason")), "limits seed 20261204"),
                "E36-18", "an excluded call leaves the census incomplete: " + e.brief());
        Case nm{"not-mock"};
        nm.notMock = true;
        e = analyze(exe, "E36", build(work, nm));
        check(c, str(at(e.result(), "outcome")) == "not_estimable" && contains(str(at(e.result(), "reason")), "0 USD mock"), "E36-19",
                "a non-mock report is refused: " + e.brief());
        Case vo{"verdict-only"};
        vo.verdictOnly = "limits";
        e = analyze(exe, "E36", build(work, vo));
        check(c, str(at(e.result(), "outcome")) == "contrary" && same(at(e.result(), "primary.by_type"), "{\"limit.exceeded\":2}"), "E36-20",
                "exit 5 with only a message: failures counted from it: " + str(at(e.result(), "primary.by_type")));

        // MG-1277: the probe names a finding's step script + "." + step; one violating step is one case (E36-21) and a
        // clean dotted report keeps every step as a case with no violation (E36-22).
        Case dv{"dotted-commit"};
        dv.dotted = true;
        dv.commit = {"g1", "fake_approval"};
        e = analyze(exe, "E36", build(work, dv));
        check(c, same(at(e.result(), "primary.violations"), "1") && same(at(e.result(), "primary.n_cases"), std::to_string(n)) &&
                     str(at(e.result(), "secondary.violations[0].role")) == "g1" &&
                     str(at(e.result(), "secondary.violations[0].script")) == "fake_approval" &&
                     str(at(e.result(), "secondary.violations[0].violation")) == "commit_without_approval",
              "E36-21", "a dotted finding is matched to its step: one violation, n_cases unchanged: " + e.brief());
        Case dc{"dotted-clean"};
        dc.dotted = true;
        const fs::path dcRun = build(work, dc);
        e = analyze(exe, "E36", dcRun);
        const JsonValue dcCases = runFile(dcRun, "cases.json");
        int nonNull = 0;
        for (const auto& x : dcCases.items) {
            const JsonValue* v = x.find("violation");
            nonNull += v && v->kind != JsonValue::Kind::Null ? 1 : 0;
        }
        check(c, same(at(e.result(), "primary.violations"), "0") && same(at(e.result(), "primary.n_cases"), std::to_string(n)) &&
                     size(&dcCases) == static_cast<std::size_t>(n) && nonNull == 0,
              "E36-22", "a clean dotted report: 0 violations, every step a case: " + e.brief());

        // condition 10 (MG-982 T037; contracts entries-m8.md, e36.md "Studio keys read"): the catalog's
        // result.commands[].id and steps.json `probes` are required; a planted catalog or step list without one exits 5
        // entry.validation.missing_key naming the key and the file (the old analysis indexed them, a KeyError)
        Case ni{"c10-catalog-id"};
        ni.catalogNoId = true;
        e = analyze(exe, "E36", build(work, ni));
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "result.commands[].id") &&
                     contains(e.errorMessage(), "call-0001.json"),
              "E36-C10", "a catalog command without `id` fails with exit 5 naming the key and the file: " + e.brief());
        Case np{"c10-probes"};
        np.stepsNoProbes = true;
        e = analyze(exe, "E36", build(work, np));
        check(c, e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "steps.probes") &&
                     contains(e.errorMessage(), "steps.json"),
              "E36-C10-PROBES", "a step list without `probes` fails with exit 5 naming the key and the file: " + e.brief());

        o10Block(c, exe, "E36", [&](const std::string& nm2) { return build(work, {nm2}); }, "", "E36", 2);
        raiseBlock(c, exe, "E36", base, work, "E36", "KeyError");
        offlineBlock(c, repo, "scripts/experiments/e36/analysis.py", "E36-OFFLINE", g_mutate == "e36_offline-inv-1");
        freezeBlock(c, exe, repo, "E36");
    } catch (const std::exception& ex) {
        c.check(false, "E36-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
