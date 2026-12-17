// MG-3633 (F24): experiment reporting (core.experiment_report). The six 124 runs report one title, 48 results and
// zero new strict titles with the forecast withheld; the 001 recovery reports 54 computed choices, one measurement
// exclusion, 53 comparable and 53 cache hits as reuse (54 fresh evaluations, not 107); partitions add up; unknown
// denominators stay unknown; a credited title counts once; a question charged twice is flagged; transitions without
// evidence are listed. With the argument edit_size: owner decision 144, the edit-size fields never change a ranking,
// a proposal, a state or a verdict (core.experiment_edit_size_neutral). Synthetic, offline, Qt-free.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/experiment_report.h"
#include "midigenesis/workspace/replay_cache.h"
#include "midigenesis/workspace/title_memory.h"

#define CHECK(x) do { if (!(x)) { std::printf("experiment_report_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::exper;

std::string hx(const std::string& s) { return sha256Hex(s); }

class Synthetic final : public Executor {
public:
    std::string excluded, invalid, strictStep;
    bool withEdit = false;  // decision 144: attach an edit size to every scored step
    Observation evaluate(const Plan&, const Node& n) override {
        Observation o;
        if (n.id == invalid) {
            o.state = "invalid";
            o.cause = "malformed request";
            return o;
        }
        o.scored = true;
        const double k = static_cast<double>(std::hash<std::string>{}(n.id) % 97) * 1e-5;
        o.chart = 0.80 + k;
        o.midi = 0.79 + k;
        o.chartDelta = -0.001 + k;
        o.midiDelta = -0.002 + k;
        o.predicates = {"scored"};
        o.sourceSha = hx("s-" + n.id);
        o.midiSha = hx("m-" + n.id);
        o.seconds = 0.5;
        o.scratchBytes = 1000 + static_cast<std::int64_t>(n.id.size());
        if (n.id == excluded) o.measurementExcluded = true;
        if (withEdit) {
            Json e = Json::object();
            const std::int64_t k5 = static_cast<std::int64_t>(n.id.size());
            e["notes_changed"] = 4 + k5;
            e["pitch"] = 1;
            e["onset"] = 2;
            e["length"] = 0;
            e["velocity"] = 1 + k5;
            Json lanes = Json::array();
            lanes.push("bass");
            lanes.push(n.id == strictStep ? "keys" : "bass");
            e["lanes_touched"] = lanes;
            o.editSize = e;
        }
        if (n.id == strictStep) {
            o.chart = 0.901;
            o.chartDelta = 0.002;
            o.midiDelta = 0.001;
            o.eligible = true;
            o.strict = true;
            o.predicates.insert("strict");
            o.predicates.insert("dual");
        }
        return o;
    }
};

Plan planOf(const std::string& title, const std::string& question, int steps, const std::string& evidence = "") {
    Json s = Json::array();
    for (int i = 1; i <= steps; ++i) {
        Json st = Json::object();
        st["id"] = "c" + std::to_string(i);
        st["input_sha256"] = hx(title + question + std::to_string(i));
        s.push(st);
    }
    Json p = Json::object();
    p["schema"] = "mg.experiment.controller/1";
    p["title"] = title;
    p["question"] = question;
    p["parent"]["source_sha256"] = hx("ps" + title);
    p["parent"]["midi_sha256"] = hx("pm" + title);
    if (!evidence.empty()) p["evidence"] = evidence;
    p["steps"] = s;
    return parsePlan(p).value();
}

std::int64_t num(const Json& j, const char* a, const char* b) { return j[a][b].asInt(-1); }

Json stripEdit(Json result) {
    for (auto& s : result.mutObject()["steps"].mutArray())
        if (s["observation"].isObject()) s.mutObject()["observation"].mutObject().erase("edit_size");
    return result;
}

// Owner decision 144: the edit-size fields are reporting only. Rankings, proposals, states and verdicts are identical
// with and without them; the report differs only in its edit_size section.
int editSizeNeutral(const fs::path& root) {
    const Plan p = planOf("146", "edit size neutral", 5);
    Synthetic plain, edited;
    plain.strictStep = edited.strictStep = "c3";
    edited.withEdit = true;
    Controller a(root / "plain", plain, RunOptions{});
    Controller b(root / "edited", edited, RunOptions{});
    auto ra = a.run(p);
    auto rb = b.run(p);
    if (!ra.ok() || !rb.ok()) return 1;
    const Json& ja = ra.value().result;
    const Json& jb = rb.value().result;
    if (!(ja["ranking"] == jb["ranking"]) || ra.value().decision != rb.value().decision || ra.value().state != rb.value().state)
        return 2;
    if (!(stripEdit(jb) == ja) || jb == ja) return 3;  // the edit size is present and is the only difference
    auto pa = readJson(root / "plain" / "proposal.json");
    auto pb = readJson(root / "edited" / "proposal.json");
    if (!pa.ok() || !pb.ok() || !(pa.value() == pb.value())) return 4;
    Verdict v;
    v.title = "146";
    v.verdict = "strict_pass";
    v.sound = "pending";
    v.rulesStamp = kRulesStamp;
    v.pair = {hx("s-c3"), hx("m-c3")};
    auto ca = credit(root / "plain", v);
    auto cb = credit(root / "edited", v);
    if (!ca.ok() || !cb.ok() || !(ca.value() == cb.value())) return 5;
    ReportInput ia, ib;
    ia.workspaces = {root / "plain"};
    ib.workspaces = {root / "edited"};
    auto repA = buildReport(ia);
    auto repB = buildReport(ib);
    if (!repA.ok() || !repB.ok()) return 6;
    Json xa = repA.value(), xb = repB.value();
    if (xa["edit_size"]["steps"].size() != 0 || xb["edit_size"]["steps"].size() != 5) return 7;
    const Json& tot = xb["edit_size"]["chains"].asArray().at(0)["edit_size_total"];
    // notes_changed = 5 steps x (4 + 2); points = 100 x the sum of chart deltas
    if (tot["notes_changed"].asInt() != 30 || tot["pitch"].asInt() != 5 || tot["onset"].asInt() != 10 ||
        tot["length"].asInt() != 0 || tot["velocity"].asInt() != 15 || tot["lanes_touched"].size() != 2)
        return 8;
    const double ppc = tot["points_per_100_changes"].asDouble();
    if (std::abs(ppc - 100.0 * tot["chart_points"].asDouble() / 30.0) > 1e-9) return 9;
    xa.mutObject().erase("edit_size");
    xb.mutObject().erase("edit_size");
    // Wall, CPU and first-eligible times are measured per process and differ between any two runs.
    for (const char* k : {"evaluations", "cache_hits", "reused_receipts", "peak_step_scratch_bytes"})
        if (!(xa["resources"][k] == xb["resources"][k])) return 11;
    xa.mutObject().erase("resources");
    xb.mutObject().erase("resources");
    if (!(xa == xb)) return 10;
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(experiment_report_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path root = fs::path(argv[1]) / "report";
    std::error_code ec;
    fs::remove_all(root, ec);
    if (argc > 2 && std::string(argv[2]) == "edit_size") {
        const int rc = editSizeNeutral(root);
        if (rc != 0) {
            std::printf("experiment_report_check: FAIL edit_size step %d\n", rc);
            return 1;
        }
        std::printf("experiment_report_check: OK\n");
        return 0;
    }

    // ---- six 124 runs: one title, 48 results, zero new strict titles
    {
        const Plan p = planOf("124", "linked piano", 8);
        Synthetic ex;
        ReportInput in;
        for (int r = 1; r <= 6; ++r) {
            const fs::path ws = root / ("124-run" + std::to_string(r));
            Controller c(ws, ex, RunOptions{});
            CHECK(c.run(p).ok());
            in.workspaces.push_back(ws);
        }
        in.engineerHours = 3.0;
        in.elapsedHours = 1.5;
        auto rep = buildReport(in);
        CHECK(rep.ok());
        const Json& j = rep.value();
        CHECK(num(j, "titles", "unique_titles") == 1);
        CHECK(num(j, "denominators", "raw_observations") == 48);
        CHECK(num(j, "requests", "distinct_requests") == 8 && num(j, "requests", "correlated_repeats") == 40);
        CHECK(num(j, "titles", "first_time_strict") == 0);
        CHECK(j["rates"]["first_time_strict_per_engineer_hour"].asDouble(-1) == 0.0);
        CHECK(j["rates"]["forecast"].asString() == "withheld: the rate of new strict titles is zero");
        CHECK(j["charged_twice"].size() == 0);
    }
    // ---- 001 recovery: 54 computed, one measurement exclusion, 53 comparable; 53 cache hits are reuse
    {
        const Plan p = planOf("001", "recovery", 54);
        Synthetic ex;
        ex.excluded = "c17";
        ReplayCache cache(root / "001-cache");
        CachingExecutor exec(ex, cache, [](const Plan& plan, const Node& n) {
            ReplayKey k;
            k.sourceSha = hx("cand" + n.inputDigest);
            k.referenceMidiSha = hx("ref");
            k.planSha = plan.digest;
            k.settingsSha = hx("set");
            k.protectionSha = hx("prot");
            k.toolchainSha = hx("tool");
            k.reader = "Review34";
            k.parentSha = hx("parent");
            return k;
        });
        RunOptions first;
        first.stopAfterEvaluations = 53;
        Controller c1(root / "001-first", exec, first);
        CHECK(c1.run(p).value().stop == "interrupted");
        Controller c2(root / "001-resume", exec, RunOptions{});
        CHECK(c2.run(p).ok());
        ReportInput in;
        in.workspaces = {root / "001-first", root / "001-resume"};
        auto rep = buildReport(in);
        CHECK(rep.ok());
        const Json& j = rep.value();
        CHECK(num(j, "attributes", "computed_choices") == 54);
        CHECK(num(j, "attributes", "measurement_excluded") == 1 && num(j, "attributes", "comparable") == 53);
        CHECK(num(j, "resources", "cache_hits") == 53);
        CHECK(num(j, "resources", "evaluations") == 107 && num(j, "resources", "fresh_evaluations") == 54);
        CHECK(num(j, "requests", "unique") == 54);
        CHECK(j["requests"]["unique_by_state"]["completed"].asInt() == 54);
        CHECK(j["rates"]["first_time_strict_per_engineer_hour"].asString() == "unknown");
        CHECK(j["rates"]["forecast"].asString() == "withheld: a denominator is unknown");
    }
    // ---- partitions with a preflight rejection and a pending request; one credited title counts once
    {
        const Plan p = planOf("146", "cross", 4);
        Synthetic ex;
        ex.invalid = "c2";
        ex.strictStep = "c3";
        const fs::path ws = root / "146";
        RunOptions stop;
        stop.stopAfterEvaluations = 3;
        Controller c(ws, ex, stop);
        auto r = c.run(p);
        CHECK(r.ok() && r.value().state == "paused");
        Controller cAll(root / "146-full", ex, RunOptions{});
        auto rf = cAll.run(p);
        CHECK(rf.ok());
        // Fake the F19 verdict for the proposal of a separate clean run.
        Synthetic ok;
        ok.strictStep = "c3";
        Controller cOk(root / "146-ok", ok, RunOptions{});
        auto ro = cOk.run(p);
        CHECK(ro.ok() && ro.value().decision == "propose");
        Verdict v;
        v.title = "146";
        v.verdict = "strict_pass";
        v.sound = "pending";
        v.rulesStamp = kRulesStamp;
        v.pair = {hx("s-c3"), hx("m-c3")};
        CHECK(credit(root / "146-ok", v).ok());
        ReportInput in;
        in.workspaces = {ws, root / "146-ok"};
        in.engineerHours = 2.0;
        in.elapsedHours = 4.0;
        in.qaHours = 1.0;
        in.transitions = {{"146", "entered", hx("credit")}, {"058", "rotated", ""}};
        auto rep = buildReport(in);
        CHECK(rep.ok());
        const Json& j = rep.value();
        CHECK(num(j, "requests", "unique") + num(j, "requests", "aliases") + num(j, "requests", "preflight_rejected") ==
              num(j, "requests", "distinct_requests"));
        CHECK(num(j, "denominators", "unique_qualifying_titles") == 1);
        CHECK(num(j, "titles", "first_time_strict") == 1 && num(j, "titles", "audio_qualified") == 0);
        CHECK(j["rates"]["first_time_strict_per_engineer_hour"].asDouble() == 0.5);
        CHECK(j["rates"]["remaining_elapsed_hours_at_measured_rate"].asDouble() > 0);
        CHECK(j["titles"]["transitions"]["without_evidence"].size() == 1);
        in.startingStrict = {"146"};
        auto again = buildReport(in);
        CHECK(again.ok() && num(again.value(), "titles", "first_time_strict") == 0);
    }
    // ---- the same question charged twice through a new branch is flagged; a documented reopening is not
    {
        const fs::path mem = root / "memory";
        memory::Store store(mem);
        CHECK(store.setOriginal("060", memory::Pair{hx("ps060"), hx("pm060")}, "installed", "").ok());
        Synthetic ex;
        RunOptions o;
        o.memoryRoot = mem;
        Controller a(root / "060-a", ex, o);
        CHECK(a.run(planOf("060", "Bridge answer", 3)).ok());
        Controller b(root / "060-b", ex, o);
        CHECK(b.run(planOf("060", "bridge  ANSWER", 3, hx("new parent evidence"))).ok());
        ReportInput in;
        in.workspaces = {root / "060-a", root / "060-b"};
        auto rep = buildReport(in);
        CHECK(rep.ok() && rep.value()["charged_twice"].size() == 0);
        // A copied branch with its own route and no reopening is a second charge.
        fs::copy(root / "060-b", root / "060-c", fs::copy_options::recursive, ec);
        auto run = readJson(root / "060-c" / "run.json").value();
        run["route"] = "R99";
        run["memory_as"] = "follow_up";
        CHECK(writeJson(root / "060-c" / "run.json", run).ok());
        in.workspaces.push_back(root / "060-c");
        auto rep2 = buildReport(in);
        CHECK(rep2.ok() && rep2.value()["charged_twice"].size() == 1);
    }
    // ---- a step revoked in the title memory (Music's revoked.tsv, imported) is never credited
    {
        const fs::path mem = root / "memory-revoked";
        memory::Store store(mem);
        CHECK(store.setOriginal("146", memory::Pair{hx("ps146"), hx("pm146")}, "installed", "").ok());
        memory::Step step;
        step.digests = {hx("s-c3"), hx("m-c3")};
        step.parent = {hx("ps146"), hx("pm146")};
        step.status = "valid";
        CHECK(store.addStep("146", step).ok());
        CHECK(store.revokeStep("146", step.digests, "revoked.tsv: listening found a clash").ok());
        Synthetic ex;
        ex.strictStep = "c3";
        RunOptions o;
        o.memoryRoot = mem;
        Controller c(root / "146-revoked", ex, o);
        auto r = c.run(planOf("146", "revoked step", 4));
        CHECK(r.ok() && r.value().decision == "propose");
        Verdict v;
        v.title = "146";
        v.verdict = "strict_pass";
        v.sound = "not_required";
        v.rulesStamp = kRulesStamp;
        v.pair = {hx("s-c3"), hx("m-c3")};
        auto cr = credit(root / "146-revoked", v);
        CHECK(!cr.ok() && cr.error().code == "experiment.revoked");
    }
    std::printf("experiment_report_check: OK\n");
    return 0;
}
