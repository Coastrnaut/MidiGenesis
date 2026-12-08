// research.r6_e08 (MG-773, R6-026; MG-980 Round 7 HE): the E08 kill-and-recover study, fixture-fed.
// Converted from tests/r6/e08/test_e08.py (assertion map specs/980-*/evidence/test_e08.assertion-map.md). Each planted
// case of the old simulated workspace store (no loss, planted losses, a half-present write with a refused reopen and
// missed kills, crashed and failed imports, a missing command, an incomplete calibration, a runner without
// workspace_import, and the 1000-history size of the old support case) is a recorded run folder built from
// tests/r6/e08/recorded/ and analysed by `mg_evidence entry analyze --entry E08` as a subprocess. The recorded replies
// are the store's, recorded through the repository runner's own Context by the M6 harness (tests/r6/r7/equiv_m6.py
// --entry E08, a fixed clock stream) on its planted root of development songs (recorded/roots/). The planted cases run
// 30 histories with 4 calibration histories at non-registered seeds (the old test planted them at 1000); the 1000-history
// case keeps the old exact numbers. No studio process runs. Expected values are hand-written constants. The bounded
// real-binary runs are research.r6_e08_dry_run (test_e08_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// Old sites with no new assertion: script() as a pure Python function (its reproducibility and op rules are E08-011 on
// `entry step --step history-scripts`, MG-980 T038) and the check() stubs of the old simulated store and real context
// (no assertion of their own, fake studio removed; MG-980 T037).
[[maybe_unused]] const char* const kRetired[] = {"E08-script-reproducible-pure", "E08-sim-052", "E08-sim-119"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }
double rn(const Envelope& e, const std::string& p) { return e.num("/result/result/" + p); }

Envelope runCase(const r7e::Args& a, const std::string& name) { return r7e::rootedEntry(a, "E08", name).run(name, "out"); }

std::vector<std::string> lost(const Envelope& e) {
    std::vector<std::string> v;
    for (std::size_t i = 0; i < e.count("/result/result/primary/lost"); ++i)
        v.push_back(e.str("/result/result/primary/lost/" + std::to_string(i) + "/history"));
    return v;
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.integer(c + "N_HISTORIES/value") == 1000 && d.integer(c + "N_CALIBRATION/value") == 20 &&
                r7e::near(d.num(c + "P0/value"), 0.01) && d.integer(c + "SEED/value") == 20261203,
            "E08-001", "E08 sizes: 1000 histories, 20 calibration histories, p0 0.01, seeds 20261203 + h: " + d.brief());
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e08/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E08-180", "no network or process module imported by the step list");
}

void scriptBlock(mgh::Report& r, const r7e::Args& a) {
    // The history scripts as the step list ran them (steps.json of the no-loss case): every op is a known op, a merge
    // only after a draft commit, and after each stop only info and revision show (no resend).
    const r7e::Entry e = r7e::rootedEntry(a, "E08", "no-loss");
    const Envelope d = e.describe();
    const std::vector<std::string> opsList = d.strings("/result/constants/OPS/value");
    const std::set<std::string> ops(opsList.begin(), opsList.end());
    const auto run = e.build("no-loss", "scripts");
    std::size_t histories = 0;
    bool known = true, mergeAfterDraft = true, noResend = true;
    std::set<std::string> after;
    try {
        const auto steps = mgh::parseJson(mgh::readBytes(run / "steps.json"));
        if (const auto* hs = steps.find("histories"))
            for (const auto& h : hs->items) {
                ++histories;
                bool draft = false;
                const auto* hsteps = h.find("steps");
                const auto* hcalls = h.find("calls");
                if (!hsteps || !hcalls) {
                    known = false;
                    continue;
                }
                for (const auto& st : hsteps->items) {
                    const std::string op = st.items.empty() ? std::string() : st.items[0].text;
                    known = known && (ops.empty() || ops.count(op));
                    if (op == "merge") mergeAfterDraft = mergeAfterDraft && draft;
                    draft = draft || op == "branch_commit";
                }
                bool stopped = false;
                for (const auto& cl : hcalls->items) {
                    const std::string role = r7e::text(cl.find("role"));
                    if (stopped) {
                        after.insert(role);
                        noResend = noResend && (role == "reopen" || role == "readback" || role == "head");
                    }
                    stopped = stopped || role == "stop";
                }
            }
    } catch (const std::exception&) {
        histories = 0;
    }
    r.check(histories == 30 && known && mergeAfterDraft, "E08-010",
            "history scripts: known ops; a merge only after a draft commit: " + std::to_string(histories));
    r.check(histories == 30 && noResend && !after.empty(), "E08-012",
            "no resend: after each stop only info and revision show");

    // U-step (old lines 149-151, "history script: reproducible; a merge only after a draft commit"): `entry step --step
    // history-scripts` twice on the no-loss run folder (its own non-registered seeds) with 200 histories, the old
    // test's count: byte-identical answers, every op one of describe OPS, a merge only after a draft commit.
    const mgh::JsonValue noLoss = e.caseDoc("no-loss");
    mgh::JsonValue ov = noLoss.find("overrides") ? *noLoss.find("overrides") : r7e::parse("{}");
    r7e::set(ov, "/N_HISTORIES", r7e::jnum("200"));
    const auto ovFile = run.parent_path() / "history-scripts-overrides.json";
    mgh::writeBytes(ovFile, r7e::dump(ov));
    const auto step = [&]() {
        return e.evidence({"entry", "step", "--entry", "E08", "--step", "history-scripts", "--run", run.string(), "--mode",
                           "dry", "--test-overrides", ovFile.string()});
    };
    const Envelope s1 = step();
    const Envelope s2 = step();
    const auto* h1 = s1.at("/result/result");
    const auto* h2 = s2.at("/result/result");
    const bool same = h1 && h2 && r7e::dump(*h1) == r7e::dump(*h2);
    const std::size_t n = s1.count("/result/result/histories");
    bool stepKnown = !ops.empty(), stepMerge = true;
    for (std::size_t i = 0; i < n; ++i) {
        const std::string sp = "/result/result/histories/" + std::to_string(i) + "/steps";
        bool draft = false;
        for (std::size_t j = 0; j < s1.count(sp); ++j) {
            const std::string op = s1.str(sp + "/" + std::to_string(j) + "/0");
            stepKnown = stepKnown && ops.count(op) != 0;
            if (op == "merge") stepMerge = stepMerge && draft;
            draft = draft || op == "branch_commit";
        }
    }
    r.check(s1.exit == 0 && s2.exit == 0 && same && n == 200 && stepKnown && stepMerge, "E08-011",
            "history scripts (entry step history-scripts): reproducible, known ops, a merge only after a draft commit, " +
                std::to_string(n) + " histories: " + s1.brief());
}

void primaryBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "support-1000");  // US1-1 at the old size
    if (!r.check(res.exit == 0, "E08-B00", "support-1000: analyze exit 0: " + res.brief())) return;
    r.check(rr(res, "outcome") == "support" && res.integer("/result/result/primary/n") == 1000 &&
                res.integer("/result/result/primary/loss_count") == 0 &&
                std::fabs(rn(res, "primary/p_raw") - std::pow(0.99, 1000)) < 1e-12 &&
                std::fabs(rn(res, "primary/rule_of_three") - 0.003) < 1e-12,
            "E08-020", "US1-1 no loss -> support, p = 0.99^1000, rule of three 3/n: " + rr(res, "primary/p_raw"));
    const auto* result = res.at("/result/result");
    std::string low = result ? r7e::dump(*result) : std::string();
    for (auto& ch : low) ch = static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
    r.check(rn(res, "primary/mde") > 0 && rn(res, "primary/mde") < 0.01 && !contains(low, "holm"), "E08-021",
            "MDE below 0.01; raw p only: " + rr(res, "primary/mde"));
    const auto hj = res.file("histories.json");
    r.check(res.integer("/result/result/secondary/partial_write/real_stops") == 1000 &&
                rn(res, "secondary/partial_write/rate") == 1.0 && hj && hj->find("histories") &&
                hj->find("histories")->items.size() == 1000,
            "E08-022", "US2: 1000 real stops, all consistent, histories.json written");
    long long sum = 0;
    bool all = res.count("/result/result/secondary/stops_by_op") == 3;
    for (const char* op : {"commit", "branch_commit", "merge"}) {
        const long long v = res.integer(std::string("/result/result/secondary/stops_by_op/") + op);
        sum += v;
        all = all && v > 0;
    }
    r.check(sum == 1000 && all, "E08-023", "stops spread over commit, branch commit and merge");
    r.check(r7e::join(res.strings("/result/result/secondary/not_scripted"), "|") ==
                "autosave (GUI timer)|promote (needs an assistant candidate)",
            "E08-024", "autosave and promote named as not scripted");

    res = runCase(a, "no-loss");  // the planted size: 30 histories, too few for support (p = 0.99^30)
    r.check(rr(res, "outcome") == "null" && res.integer("/result/result/primary/n") == 30 &&
                std::fabs(rn(res, "primary/p_raw") - std::pow(0.99, 30)) < 1e-12 &&
                std::fabs(rn(res, "primary/rule_of_three") - 0.1) < 1e-12,
            "E08-025", "no loss over 30 histories: null, p = 0.99^30, rule of three 3/30");
    res = runCase(a, "losses");  // US1-2
    r.check(rr(res, "outcome") == "contrary" && res.integer("/result/result/primary/k") == 2 &&
                r7e::join(lost(res)) == "h0003,h0010",
            "E08-030", "US1-2 planted losses -> contrary, listed: " + rr(res, "reason"));
}

void otherBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "missing-command");  // US1-3
    r.check(rr(res, "outcome") == "not_estimable" && r7e::Entry::listing(res.run).size() == 1, "E08-040",
            "US1-3 missing commands -> not_estimable after the catalog: " + rr(res, "reason"));
    res = runCase(a, "no-import");
    r.check(rr(res, "outcome") == "not_estimable" && contains(rr(res, "reason"), "workspace_import"), "E08-042",
            "a runner without workspace_import -> not_estimable: " + rr(res, "reason"));
    res = runCase(a, "partial");  // US2-1/2: h0002 half, h0004 refused reopen, h0005/h0006 missed kills
    const std::string pw = "secondary/partial_write/";
    r.check(r7e::join(res.strings("/result/result/" + pw + "undetected_histories")) == "h0002" &&
                res.integer("/result/result/" + pw + "detected") == 1 && res.integer("/result/result/" + pw + "real_stops") == 28,
            "E08-044", "US2-1/2 half-present write undetected and listed; refused reopen detected");
    const auto l = lost(res);
    r.check(rr(res, "outcome") == "contrary" && !l.empty() && l[0] == "h0004" &&
                res.integer("/result/result/secondary/missed_kills/k") == 2 &&
                res.integer("/result/result/secondary/missed_kills/n") == 30,
            "E08-046", "a refused reopen loses its accepted revisions (conservative); missed kills counted, not excluded");
    res = runCase(a, "failures");  // a crashed step, a failed import, a crashed reopen: excluded and listed
    std::set<std::string> units;
    for (std::size_t i = 0; i < res.count("/result/exclusions"); ++i)
        units.insert(res.str("/result/exclusions/" + std::to_string(i) + "/unit"));
    r.check(res.count("/result/exclusions") == 3 && units.count("h0007") && units.count("h0008") &&
                units.count("h0009|recovery") &&
                res.integer("/result/result/primary/n") == 27,
            "E08-048", "crash, failed import and crashed reopen excluded and listed; the primary counts 27");
    res = runCase(a, "calibration-incomplete");
    r.check(rr(res, "outcome") == "not_estimable" && contains(rr(res, "reason"), "calibration"), "E08-050",
            "every merge refused: the calibration is incomplete -> not_estimable: " + rr(res, "reason"));
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E08", "no-loss");
    e.o10(r, "no-loss", "E08-O10");
    // Condition 10: the first calibration info reply (call 2) without its revision.
    e.missingKey(r, "no-loss", 2, "{\"ok\": true, \"result\": {}}", "E08-K01");
    const std::string ov = "{\"N_HISTORIES\":30,\"N_CALIBRATION\":4,\"SEED\":31100000,\"CAL_SEED\":31200000,\"RETRY_WAIT\":0.0";
    Envelope res = e.analyze(e.build("no-loss", "raise"), {"--mode", "dry"}, ov + ",\"__raise\":\"KeyError\"}");
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E08-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.analyze(e.build("no-loss", "registered"), {"--mode", "registered"}, ov + "}");
    r.check(res.exit == 7, "E08-R02", "test overrides are refused in registered mode: " + res.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e08, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e08");
    mgh::Report r("r6_e08");
    if (!r.check(a.error.empty(), "E08-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E08");
    e.verifyFixtures(r, "E08-F");
    r7e::verifyRoots(r, a, "E08-F");
    settingsBlock(r, e);
    scriptBlock(r, a);
    primaryBlock(r, a);
    otherBlock(r, a);
    conditionBlocks(r, a);
    std::printf("retired old sites: %zu\n", sizeof kRetired / sizeof kRetired[0]);
    return r.finish();
}
