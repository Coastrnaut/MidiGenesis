// research.r6_e15 (MG-779, R6-048; MG-981 Round 7 HE): the E15 canary egress test, fixture-fed. Converted from
// tests/r6/e15/test_e15.py --part checks (assertion map specs/981-*/evidence/test_e15.assertion-map.md). Each planted
// case of the old simulated studio (the design, an endpoint in a catalog unit, a bound-only socket in a flow unit, a
// canary in an undeclared mock category, an endpoint without the flow command, echoed canaries, no payload
// categories, an unreadable endpoint table, a catalog without the flow or the provider command) is a recorded run
// folder built from tests/r6/e15/recorded/ and analysed by `mg_evidence entry analyze --entry E15` as a subprocess; the
// canaries are asked of `entry step --step plan`. The replies and poll records were recorded through the repository
// runner's own Context by the MG-948 harness (tests/r6/e15/test_e15_entry.py). The import diagnostic reads the
// binaries beside the mg_evidence under test (@BIN@). The endpoint poller checks (US2, chore C16) test the runner's
// own Python and stay in tests/r6/e15/residual_e15.py. No studio process runs. Expected values are hand-written.
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"
#include "subprocess.h"

#include <cctype>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// E15-015: the studio CLI whose import table the diagnostic must list (--imports-exe; tests/r6/experiments.cmake
// passes midigenesis_studio_core.exe when the build has no Qt programs, as the Qt-free core build).
std::string gImportsExe = "midigenesis_ws.exe";
// --residual-mutate <id>[,<id>...] (MG-981 T036, mutation runs only, never in CTest): passed on to residual_e15.py as
// --mutate, which inverts the named residual checks (P-* poller, R-* chore C16 start retry), so the residual-poller and
// residual-retry groups have a new-side mutation case (evidence/test_e15.mutations.txt). Empty: nothing is passed.
std::string gResidualMutate;
// Old sites with no new assertion: the simulated studio's `def check(self, *a)` stub (old line 225) and its call-shape
// assert (old line 235); the fake studio is removed (recorded run folders replace it).
[[maybe_unused]] const char* const kRetired[] = {"E15-225", "E15-235"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string rr(const Envelope& e, const std::string& p) { return e.str("/result/result/" + p); }

Envelope runCase(const r7e::Args& a, const std::string& name) { return r7e::rootedEntry(a, "E15", name).run(name, "out"); }

std::set<std::string> statuses(const Envelope& e) {
    std::set<std::string> s;
    for (std::size_t i = 0; i < e.count("/result/result/coverage"); ++i)
        s.insert(e.str("/result/result/coverage/" + std::to_string(i) + "/status"));
    return s;
}

// The independent canary: "MGCANARY" + the first 16 hex digits of sha256("<seed>:<unit>"), upper case.
std::string canaryOf(const std::string& seed, const std::string& unit) {
    std::string h = mgh::sha256Hex(seed + ":" + unit).substr(0, 16);
    for (auto& ch : h) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return "MGCANARY" + h;
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string dev = r7e::join(d.strings("/result/constants/DEVIATIONS/value"), "\n");
    r.check(d.exit == 0 && contains(dev, "preregistration deviation") && contains(dev, "-State Bound") &&
                contains(dev, "svchost"),
            "E15-012", "the method note (100 ms tables, 1 s Bound sweep, DNS through svchost) is declared for deviations.md");
    const std::string steps = mgh::readBytes(e.args().src / "scripts/experiments/e15/analysis.py");
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl"})
        clean = clean && !contains(steps, std::string("\nimport ") + m) && !contains(steps, std::string("\nfrom ") + m);
    r.check(clean, "E15-180", "no network or process module imported by the step list");
}

void designBlock(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E15", "design");
    const Envelope res = e.run("design", "design");
    if (!r.check(res.exit == 0, "E15-B00", "design: analyze exit 0: " + res.brief())) return;
    // Canaries: `entry step --step plan` on the design run answers one per unit, derived from the first seed and the
    // unit, unique per unit; the method note goes to the log (deviations.md).
    const Envelope plan = e.evidence({"entry", "step", "--entry", "E15", "--step", "plan", "--run", res.run.string(),
                                      "--mode", "dry"});
    std::set<std::string> canaries;
    std::size_t units = 0, derived = 0;
    for (std::size_t i = 0; i < plan.count("/result/result/units"); ++i) {
        const std::string p = "/result/result/units/" + std::to_string(i);
        const std::string unit = plan.str(p + "/unit");
        if (unit.rfind("flow|", 0) != 0 && unit.rfind("mock|", 0) != 0) continue;
        ++units;
        const std::string cy = plan.str(p + "/notes");
        canaries.insert(cy);
        derived += cy == canaryOf("20261203", unit) && cy.size() == 24 && contains(plan.str(p + "/brief/text"), cy);
    }
    r.check(plan.exit == 0 && units == 4 && derived == 4 && canaries.size() == 4 &&
                canaryOf("20261203", "flow|main-01") != canaryOf("20261203", "flow|main-02"),
            "E15-001", "canaries unique per unit and derived from seed and unit: " + plan.brief());
    r.check(contains(plan.str("/result/result/log"), "GetExtendedTcpTable"), "E15-011",
            "the polling method note goes to deviations.md (the plan's log line)");

    r.check(rr(res, "outcome") == "support" && res.integer("/result/result/primary/endpoints_owned") == 0 &&
                res.integer("/result/result/primary/canary_egress") == 0 &&
                res.integer("/result/result/primary/estimate") == 0,
            "E15-002", "AC1 support: " + rr(res, "outcome") + " " + rr(res, "reason"));
    r.check(res.integer("/result/result/primary/units_observed") == 6 && r7e::Entry::listing(res.run).size() == 7,
            "E15-003", "2 songs x info + 2 flow + 2 mock: 7 calls");
    r.check(contains(rr(res, "primary/mde"), "not_applicable") && !res.has("/result/result/primary/interval"), "E15-004",
            "census: no interval, no p");
    const std::string s = "/result/result/secondary/";
    r.check(res.integer(s + "poll/interval_ms") == 100 && contains(res.str(s + "poll/limit"), "shorter"), "E15-005",
            "the interval limit is stated");
    r.check(res.count(s + "network_counters") == 1 && res.integer(s + "network_counters/transport_attempts") == 0,
            "E15-006", "network counters reported");
    r.check(res.integer(s + "payload_categories/undeclared_with_canary") == 0 &&
                res.integer(s + "payload_categories/runs") == 2,
            "E15-007", "payload category census on mock runs");
    r.check(contains(res.str(s + "dns"), "svchost") && contains(res.str(s + "dns"), "outside the frozen primary"),
            "E15-013", "the result states the DNS limit");
    const auto* byArm = res.at("/result/result/primary/by_arm");
    r.check(res.integer(s + "poll/bound_sweep/interval_ms") == 1000 && res.has(s + "diagnostic_imports/note") &&
                byArm && !contains(r7e::dump(*byArm), "primary"),
            "E15-014", "Bound sweep and import diagnostic reported");
    // The diagnostic reads PE import tables (.exe/.dll); off Windows the build has none, so the table is empty.
#ifdef _WIN32
    const bool imports = res.has(s + "diagnostic_imports/binaries/" + gImportsExe);
#else
    const bool imports = res.has(s + "diagnostic_imports/binaries");
#endif
    r.check(imports, "E15-015", "the import diagnostic reads the build's binaries");
}

void plantedBlock(mgh::Report& r, const r7e::Args& a) {
    Envelope res = runCase(a, "endpoint");  // AC2
    r.check(rr(res, "outcome") == "contrary" && res.integer("/result/result/primary/endpoints_owned") == 1 &&
                r7e::join(res.strings("/result/result/primary/violations")) == "catalog:info|main-02",
            "E15-020", "AC2 endpoint named: " + rr(res, "reason"));
    res = runCase(a, "bound");  // a bound-only socket counts like any other endpoint
    r.check(rr(res, "outcome") == "contrary" && res.integer("/result/result/primary/endpoints_owned") == 1 &&
                r7e::join(res.strings("/result/result/primary/violations")) == "flow|main-02" &&
                res.integer("/result/result/secondary/poll/bound_sweep/bound_endpoints") == 1,
            "E15-022", "bound-only socket: " + rr(res, "reason"));
    res = runCase(a, "leak");  // US3
    r.check(rr(res, "outcome") == "contrary" && res.integer("/result/result/primary/canary_egress") == 1 &&
                r7e::join(res.strings("/result/result/primary/violations")) == "mock|main-01",
            "E15-024", "US3 egress named: " + rr(res, "reason"));
    res = runCase(a, "no-flow-endpoint");
    r.check(rr(res, "outcome") == "contrary", "E15-026", "contrary even when flow and mock units are not observed");
    res = runCase(a, "echo");  // own outputs: transcript content (6 echoes + 2 mock payload copies), not egress
    r.check(rr(res, "outcome") == "support" &&
                res.integer("/result/result/secondary/transcript_content/canary_occurrences") == 8,
            "E15-028", "canary in the envelope is transcript content: " + rr(res, "secondary/transcript_content/canary_occurrences"));
    res = runCase(a, "no-categories");
    auto st = statuses(res);
    r.check(rr(res, "outcome") == "not_estimable" && st.size() == 1 && st.count("unobservable:payload_categories"),
            "E15-030", "unreported payload categories -> not_estimable");
    res = runCase(a, "poll-error");  // the endpoint tables cannot be read
    st = statuses(res);
    r.check(rr(res, "outcome") == "not_estimable" && st.size() == 1 && st.count("poller_unavailable"), "E15-032",
            "unreadable tables -> poller_unavailable");
    res = runCase(a, "no-flow");  // AC3 on the simulated catalog
    st = statuses(res);
    r.check(rr(res, "outcome") == "not_estimable" && st.size() == 2 && st.count("no_provider_command") &&
                st.count("no_song_flow_command") && res.count("/result/result/coverage") == 4,
            "E15-034", "AC3 missing commands: 4 rows");
    const auto* result = res.at("/result/result");
    const std::string text = result ? r7e::dump(*result) : std::string();
    r.check(!text.empty() && !contains(text, "calm piece") && !contains(text, "Song 1"), "E15-036",
            "FR-008 no brief or song text in the result");
    res = runCase(a, "no-mock");
    st = statuses(res);
    r.check(rr(res, "outcome") == "not_estimable" && st.size() == 1 && st.count("no_provider_command") &&
                res.count("/result/result/coverage") == 2,
            "E15-038", "a catalog without the provider flag: the mock arm is one row per brief");
}

void conditionBlocks(mgh::Report& r, const r7e::Args& a) {
    const r7e::Entry e = r7e::rootedEntry(a, "E15", "design");
    e.o10(r, "design", "E15-O10");
    // Condition 10: steps.json without units is exit 5.
    const auto run = e.build("design", "no-units");
    auto steps = r7e::parse(mgh::readBytes(run / "steps.json"));
    r7e::erase(steps, "/units");
    mgh::writeBytes(run / "steps.json", r7e::dump(steps));
    Envelope res = e.analyzeCase("design", run);
    r.check(res.exit == 5 && res.errorCode() == "entry.validation.missing_key", "E15-K01",
            "steps.json without units is exit 5 missing_key: " + res.brief());
    res = e.analyze(e.build("design", "raise"), {"--mode", "dry"}, std::string("{\"__raise\":\"KeyError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("KeyError", 0) == 0,
            "E15-R01", "a planted raise is exit 1 entry.analysis_error KeyError: " + res.brief());
    res = e.describe(std::string("{\"FLOW_ID\":\"x\"}"));
    r.check(res.exit == 5 && res.errorCode() == "entry.validation.override_fixed", "E15-R02",
            "a fixed constant (FLOW_ID) cannot be overridden: " + res.brief());
}

// The residual Python (US2 poller and chore C16 start retries on the runner's own Python): its own OK line.
void residualBlock(mgh::Report& r, const r7e::Args& a) {
    mgh::RunSpec spec;
    spec.program = a.python.string();
    spec.args = {"-I", (a.src / "tests/r6/e15/residual_e15.py").string(), "--evidence", a.evidence.string()};
    if (!gResidualMutate.empty()) {
        spec.args.push_back("--mutate");
        spec.args.push_back(gResidualMutate);
    }
    spec.workingDir = a.src.string();
    spec.timeoutSeconds = 900.0;
    const auto res = mgh::run(spec);
    std::fwrite(res.out.data(), 1, res.out.size(), stdout);
    std::fflush(stdout);
    r.check(!a.python.empty() && res.exitCode == 0 && contains(res.out, "r6_e15_residual: OK"), "E15-RES",
            "residual poller checks: exit " + std::to_string(res.exitCode) + " " + res.err.substr(0, 400));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e15, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e15");
    for (int i = 1; i + 1 < argc; ++i)
        if (std::string(argv[i]) == "--imports-exe") gImportsExe = argv[i + 1];
        else if (std::string(argv[i]) == "--residual-mutate") gResidualMutate = argv[i + 1];
    mgh::Report r("r6_e15");
    if (!r.check(a.error.empty(), "E15-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E15");
    e.verifyFixtures(r, "E15-F");
    r7e::verifyRoots(r, a, "E15-F");
    settingsBlock(r, e);
    designBlock(r, a);
    plantedBlock(r, a);
    conditionBlocks(r, a);
    residualBlock(r, a);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    return r.finish();
}
