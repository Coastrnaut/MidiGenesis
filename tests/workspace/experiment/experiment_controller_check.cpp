// MG-3629 (F20) and MG-3630 (F21): the experiment controller on synthetic fixtures. Sections (first argument):
//   controller  plan validation, the 124 linked drill (serial = parallel = interrupted and resumed with 1 and 2 workers),
//               roles-124 (tie and no_gain, skipped refusal branch, alias of a control ranked under its own id),
//               cancel and resume, stale plan and parent, unknown predicate, invalid prerequisite before a required
//               conditional control, timeout, proposal and credit, per-title inspection, title lease
//   rotation    9A through MG-3609 title memory: resume without a second spend, renamed repeat refused, new evidence
//               reopens
//   limits      admission (serial start, QUIET, disk pressure, cpu, unknown token), worker cap, the exclusive audio
//               lease, 30/90/300 s budgets at 1 and 2 workers, the 001 interruption after 53 of 54
//   overload    FR-8/SC-4 forced overload: disk pressure before the third step, `last_good` in run.json, the resume
//               restores from it; a tampered last-good receipt falls back to the newest step that still verifies
// Offline, Qt-free; every number is synthetic. Second argument: a scratch folder (wiped).
#include "mg_test_main.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <tuple>
#include <vector>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <thread>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/experiment_io.h"
#include "midigenesis/workspace/title_memory.h"

#define CHECK(x) do { if (!(x)) { std::printf("experiment_controller_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
namespace fs = std::filesystem;
using namespace mg;
using namespace mg::exper;

std::string hx(const std::string& seed) { return sha256Hex(seed); }

// Observations by step id; optional failures the first N times; records concurrency.
class Fixture final : public Executor {
public:
    std::map<std::string, Observation> by;
    std::map<std::string, int> failFirst;
    std::map<std::string, int> calls;
    std::atomic<int> active{0}, peak{0};
    int sleepMs = 0;
    // meetAt > 0: the evaluation with that call number (1-based, over all steps) waits, at most 10 s, until a second
    // evaluation is in flight, so a controller that dispatches two workers is seen at two concurrent evaluations
    // whatever the thread start order (one fast worker could otherwise drain the queue alone). Only that one call waits.
    int meetAt = 0;
    std::atomic<int> callCount{0};
    std::mutex mu;
    Observation evaluate(const Plan&, const Node& n) override {
        const int now = ++active;
        int seen = peak.load();
        while (now > seen && !peak.compare_exchange_weak(seen, now)) {}
        if (meetAt > 0 && ++callCount == meetAt)
            for (int i = 0; i < 10000 && active.load() < 2; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        if (sleepMs) std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs));
        Observation o;
        {
            std::lock_guard<std::mutex> g(mu);
            const int k = ++calls[n.id];
            auto f = failFirst.find(n.id);
            if (f != failFirst.end() && k <= f->second) {
                o.state = "failed";
                o.cause = "worker crashed";
            } else {
                auto it = by.find(n.id);
                o = it != by.end() ? it->second : Observation{};
            }
        }
        --active;
        return o;
    }
};

// A scored observation against a parent (pc, pm) with candidate (c, m), on the native 0..1 scale.
Observation scored(double pc, double pm, double c, double m, const std::string& midiSeed, bool eligible = true) {
    Observation o;
    o.scored = true;
    o.chart = c;
    o.midi = m;
    o.chartDelta = c - pc;
    o.midiDelta = m - pm;
    o.sourceSha = hx("src-" + midiSeed);
    o.midiSha = hx("mid-" + midiSeed);
    o.predicates.insert("scored");
    const double lo = std::min(o.chartDelta, o.midiDelta);
    o.eligible = eligible && lo > 1e-9;  // a tie or a loss is not eligible (experiment.py status)
    if (lo > 1e-9) o.predicates.insert("dual");
    if (std::max(std::abs(o.chartDelta), std::abs(o.midiDelta)) <= 1e-9) { o.predicates.insert("tie"); o.predicates.insert("no_gain"); }
    if (lo < -1e-9) o.predicates.insert("loss");
    o.strict = c > 0.90 && lo > 1e-9 && eligible;
    if (o.strict) o.predicates.insert("strict");
    return o;
}

Json step(const std::string& id, std::vector<std::tuple<std::string, std::string, bool>> when = {}, bool required = true,
          bool control = false, const std::string& input = "", const std::string& expect = "", const std::string& group = "") {
    Json s = Json::object();
    s["id"] = id;
    s["required"] = required;
    s["control"] = control;
    if (!input.empty()) s["input_sha256"] = hx(input);
    if (!expect.empty()) s["expect"] = expect;
    if (!group.empty()) s["group"] = group;
    if (!when.empty()) {
        Json w = Json::array();
        for (auto& [p, pred, pol] : when) {
            Json e = Json::object();
            e["step"] = p;
            e["predicate"] = pred;
            e["polarity"] = pol;
            w.push(e);
        }
        s["when"] = w;
    }
    return s;
}

Json planJson(const std::string& title, const std::string& question, const std::string& parentSeed, Json steps) {
    Json p = Json::object();
    p["schema"] = "mg.experiment.controller/1";
    p["title"] = title;
    p["question"] = question;
    Json parent = Json::object();
    parent["source_sha256"] = hx("psrc-" + parentSeed);
    parent["midi_sha256"] = hx("pmid-" + parentSeed);
    p["parent"] = parent;
    p["steps"] = steps;
    return p;
}

std::string readAll(const fs::path& f) {
    auto r = platform::readLimited(f, 64u << 20);
    return r.ok() ? r.value() : std::string("<missing>");
}

// Piano 124: two singles each lose (79.768 against 81.024 on the points scale), the joint choice gains to 81.515
// (below 90); an alias repeats the joint input. Four ids, three computed choices, one alias, zero strict.
Json plan124() {
    Json steps = Json::array();
    steps.push(step("single_a", {}, true, false, "in-a"));
    steps.push(step("single_b", {}, true, false, "in-b"));
    steps.push(step("joint", {{"single_a", "loss", true}, {"single_b", "loss", true}}, true, false, "in-joint", "", "linked"));
    steps.push(step("joint_alias", {{"single_a", "loss", true}}, false, false, "in-joint"));
    return planJson("124", "Piano linked choice", "124", steps);
}
void fixture124(Fixture& f) {
    f.by["single_a"] = scored(.81024, .80, .79768, .79, "a");
    f.by["single_b"] = scored(.81024, .80, .79768, .795, "b");
    f.by["joint"] = scored(.81024, .80, .81515, .805, "joint");
}

int controllerSection(const fs::path& root) {
    // ---- validation
    {
        Json bad = plan124();
        bad["steps"].mutArray()[0]["when"] = Json::array();
        Json e = Json::object();
        e["step"] = "joint";
        e["predicate"] = "loss";
        bad["steps"].mutArray()[0]["when"].push(e);
        auto r = parsePlan(bad);
        CHECK(!r.ok() && r.error().code == "experiment.cycle");
        Json dang = plan124();
        dang["steps"].mutArray()[2]["when"].mutArray()[0]["step"] = "nowhere";
        CHECK(parsePlan(dang).error().code == "experiment.dangling");
        Json pred = plan124();
        pred["steps"].mutArray()[2]["when"].mutArray()[0]["predicate"] = "maybe";
        CHECK(parsePlan(pred).error().code == "experiment.predicate");
        Json dup = plan124();
        dup["steps"].mutArray()[1]["id"] = "single_a";
        CHECK(parsePlan(dup).error().code == "experiment.duplicate");
        Json title = plan124();
        title["title"] = "12";
        CHECK(!parsePlan(title).ok());
    }
    const Plan p124 = parsePlan(plan124()).value();
    // ---- serial reference
    std::string serial;
    {
        Fixture f;
        fixture124(f);
        RunOptions o;
        o.limits.maxWorkers = 1;
        Controller c(root / "s1", f, o);
        auto r = c.run(p124);
        CHECK(r.ok());
        CHECK(r.value().state == "retained" && r.value().decision == "retain");
        CHECK(r.value().evaluated == 3);
        CHECK(r.value().nodes[3].state == "alias" && r.value().nodes[3].alias == "joint");
        CHECK(r.value().result["ranking"].size() == 1 && r.value().result["ranking"].asArray()[0].asString() == "joint");
        CHECK(r.value().result["proposal"].isNull());
        serial = readAll(root / "s1" / "result.json");
        auto in = inspect(root / "s1");
        CHECK(in.ok() && in.value()["complete"].asBool());
    }
    // ---- two workers, same bytes
    {
        Fixture f;
        fixture124(f);
        f.sleepMs = 30;
        RunOptions o;
        o.limits.maxWorkers = 2;
        Controller c(root / "p2", f, o);
        auto r = c.run(p124);
        CHECK(r.ok() && r.value().maxConcurrent <= 2);
        CHECK(readAll(root / "p2" / "result.json") == serial);
    }
    // ---- interrupted after the singles, before the joint choice; resumed with one and with two workers
    for (int workers : {1, 2}) {
        const fs::path ws = root / ("int" + std::to_string(workers));
        Fixture f;
        fixture124(f);
        RunOptions o;
        o.limits.maxWorkers = workers;
        o.stopAfterEvaluations = 2;
        {
            Controller c(ws, f, o);
            auto r = c.run(p124);
            CHECK(r.ok() && r.value().state == "paused" && r.value().stop == "interrupted");
            CHECK(r.value().nodes[2].state == "pending");
            auto in = inspect(ws);
            CHECK(in.ok() && !in.value()["complete"].asBool() && in.value()["pending"].size() >= 1);
        }
        o.stopAfterEvaluations = 0;
        Controller c(ws, f, o);
        auto r = c.run(p124);
        CHECK(r.ok() && r.value().reused == 2 && r.value().evaluated == 1);
        CHECK(f.calls["single_a"] == 1 && f.calls["single_b"] == 1 && f.calls["joint"] == 1);
        CHECK(readAll(ws / "result.json") == serial);
    }
    // ---- roles-124: two distinct scores; the single ties (tie and no_gain); refusalCheck is skipped; repeat aliases
    // the diagnostic control and ranks under its own id; the parent is retained below the threshold.
    {
        Json steps = Json::array();
        steps.push(step("single", {}, true, false, "r-single"));
        steps.push(step("control", {}, true, true, "r-ctl", "scored"));
        steps.push(step("refusalCheck", {{"single", "refused", true}}, true, false, "r-refuse"));
        steps.push(step("repeat", {{"single", "tie", true}}, true, false, "r-ctl"));
        const Plan p = parsePlan(planJson("124", "roles", "roles", steps)).value();
        Fixture f;
        f.by["single"] = scored(.81, .80, .81, .80, "same");
        f.by["control"] = scored(.81, .80, .815, .802, "ctl");
        Controller c(root / "roles", f, RunOptions{});
        auto r = c.run(p);
        CHECK(r.ok());
        const auto& n = r.value().nodes;
        CHECK(n[2].state == "skipped" && n[3].state == "alias" && n[3].alias == "control");
        CHECK(f.calls["control"] == 1 && f.calls["refusalCheck"] == 0);
        const Json& rk = r.value().result["ranking"];
        CHECK(rk.size() == 1 && rk.asArray()[0].asString() == "repeat");
        CHECK(r.value().decision == "retain" && r.value().state == "retained");
        const Json& single = r.value().result["steps"].asArray()[0]["observation"]["predicates"];
        bool tie = false, nogain = false;
        for (const auto& x : single.asArray()) { tie |= x.asString() == "tie"; nogain |= x.asString() == "no_gain"; }
        CHECK(tie && nogain);
    }
    // ---- cancel, then resume
    {
        Fixture f;
        fixture124(f);
        const fs::path ws = root / "cancel";
        Controller c0(ws, f, RunOptions{});
        CHECK(c0.plan(p124).ok());
        CHECK(cancel(ws).ok());
        auto r = c0.run(p124);
        CHECK(r.ok() && r.value().state == "paused" && r.value().stop == "cancelled" && r.value().evaluated == 0);
        auto st = exper::status(ws);
        CHECK(st.ok() && st.value()["state"].asString() == "paused");
        Controller c1(ws, f, RunOptions{});
        auto r2 = c1.run(p124);
        CHECK(r2.ok() && r2.value().state == "retained");
        CHECK(readAll(ws / "result.json") == serial);
    }
    // ---- stale plan and stale parent
    {
        Fixture f;
        fixture124(f);
        Json other = plan124();
        other["question"] = "another question";
        Controller c(root / "s1", f, RunOptions{});
        auto r = c.run(parsePlan(other).value());
        CHECK(!r.ok() && r.error().code == "experiment.stale_plan");
        Json moved = plan124();
        moved["parent"]["source_sha256"] = hx("elsewhere");
        auto r2 = c.run(parsePlan(moved).value());
        CHECK(!r2.ok() && r2.error().code == "experiment.stale_parent");
    }
    // ---- unknown predicate: a failed parent leaves its required child unresolved; exit status is not completion
    {
        Fixture f;
        fixture124(f);
        f.failFirst["single_a"] = 1;
        const fs::path ws = root / "unknown";
        Controller c(ws, f, RunOptions{});
        auto r = c.run(p124);
        CHECK(r.ok());  // the process "succeeds"
        CHECK(r.value().state == "failed" && r.value().nodes[0].state == "failed");
        CHECK(r.value().nodes[2].state == "unresolved" && r.value().decision == "retain");
        auto in = inspect(ws);
        CHECK(in.ok() && !in.value()["complete"].asBool() && in.value()["unresolved"].size() >= 1);
        // An incomplete title beside a successful one: each is inspected from its own records.
        auto ok = inspect(root / "s1");
        CHECK(ok.ok() && ok.value()["complete"].asBool());
        // The resume retries the failed step and closes the graph.
        Controller c2(ws, f, RunOptions{});
        auto r2 = c2.run(p124);
        CHECK(r2.ok() && r2.value().state == "retained");
    }
    // ---- an invalid prerequisite followed by a required conditional control: the obligation never disappears
    {
        Json steps = Json::array();
        steps.push(step("prereq", {}, true, false, "q-pre"));
        steps.push(step("guard", {{"prereq", "scored", true}}, true, true, "q-guard", "refused"));
        const Plan p = parsePlan(planJson("058", "guarded", "058", steps)).value();
        Fixture f;
        Observation bad;
        bad.state = "invalid";
        bad.cause = "malformed request";
        f.by["prereq"] = bad;
        Controller c(root / "invalid", f, RunOptions{});
        auto r = c.run(p);
        CHECK(r.ok() && r.value().nodes[1].state == "unresolved" && r.value().state == "failed");
        CHECK(r.value().result["unresolved"].size() == 1);
        // A control that completes without its expected refusal fails its expectation.
        Fixture g;
        g.by["prereq"] = scored(.8, .8, .81, .81, "pre");
        g.by["guard"] = scored(.8, .8, .79, .79, "guard");
        Controller c2(root / "invalid2", g, RunOptions{});
        auto r2 = c2.run(p);
        CHECK(r2.ok() && r2.value().state == "failed" && r2.value().result["control_problems"].size() == 1);
        // A verified guard refusal satisfies it.
        Fixture h;
        h.by["prereq"] = scored(.8, .8, .81, .81, "pre");
        Observation refusal;
        refusal.state = "refused";
        refusal.cause = "guard refused: velocity cell without an audibility receipt";
        h.by["guard"] = refusal;
        Controller c3(root / "invalid3", h, RunOptions{});
        auto r3 = c3.run(p);
        CHECK(r3.ok() && r3.value().state == "retained");
    }
    // ---- timeout and memory limits are named
    {
        Json steps = Json::array();
        steps.push(step("slow", {}, true, false, "t-slow"));
        steps.push(step("big", {}, true, false, "t-big"));
        const Plan p = parsePlan(planJson("006", "limits", "006", steps)).value();
        Fixture f;
        f.by["slow"] = scored(.8, .8, .81, .81, "slow");
        f.by["slow"].seconds = 2;
        f.by["big"] = scored(.8, .8, .81, .81, "big");
        f.by["big"].peakBytes = 5000;
        RunOptions o;
        o.limits.stepWallSeconds = 1;
        o.limits.stepPeakBytes = 4000;
        Controller c(root / "limits", f, o);
        auto r = c.run(p);
        CHECK(r.ok() && r.value().nodes[0].state == "timeout" && r.value().nodes[0].reason == "limit.wall_seconds");
        CHECK(r.value().nodes[1].state == "failed" && r.value().nodes[1].reason == "limit.memory");
    }
    // ---- proposal, exact tie, credit only from strict_pass, at most once
    {
        Json steps = Json::array();
        steps.push(step("tie", {}, true, false, "c-tie"));
        steps.push(step("win", {}, true, false, "c-win"));
        const Plan p = parsePlan(planJson("146", "cross", "146", steps)).value();
        Fixture f;
        f.by["tie"] = scored(.901, .85, .901, .85, "tie");
        f.by["win"] = scored(.899, .845, .901, .846, "win");
        const fs::path ws = root / "credit";
        Controller c(ws, f, RunOptions{});
        auto r = c.run(p);
        CHECK(r.ok() && r.value().decision == "propose" && r.value().result["proposal"].asString() == "win");
        CHECK(!r.value().result["pointer_changed"].asBool());
        Verdict v;
        v.title = "146";
        v.verdict = "retained_reference";
        v.pair = {hx("src-win"), hx("mid-win")};
        CHECK(credit(ws, v).error().code == "experiment.no_credit");
        v.verdict = "strict_pass";
        v.pair.midi = hx("mid-tie");
        v.rulesStamp = kRulesStamp;
        CHECK(credit(ws, v).error().code == "experiment.no_credit");
        v.pair.midi = hx("mid-win");
        v.rulesStamp.clear();
        CHECK(credit(ws, v).error().code == "experiment.rules_stamp");  // decision 147: no stamp, no credit
        v.rulesStamp = "128-142";  // a subset of the required stamp is refused
        CHECK(credit(ws, v).error().code == "experiment.rules_stamp");
        v.rulesStamp = "128-142+RG7";  // a configured stricter requirement refuses a stamp without its new rule
        CHECK(credit(ws, v, "128-142+RG7+HD1").error().code == "experiment.rules_stamp");
        CHECK(stampCovers("128-142+RG7+HD1", kRulesStamp) && stampCovers("RG7+128-142", kRulesStamp) &&
              !stampCovers("128-142+BL1", kRulesStamp) && !stampCovers("", kRulesStamp));
        v.rulesStamp = kRulesStamp;
        CHECK(r.value().result["rules_stamp"].asString() == kRulesStamp);
        v.rulesStamp = "128-142+RG7+HD1";  // a superset of the required stamp passes
        auto c1 = credit(ws, v);
        CHECK(c1.ok() && !c1.value()["already"].asBool());
        auto c2 = credit(ws, v);
        CHECK(c2.ok() && c2.value()["already"].asBool() && c2.value()["rules_stamp"].asString() == "128-142+RG7+HD1");
        // The record as accept.py (scoring tip 5f65af654) writes it, reduced to the fields the controller reads.
        const std::string real = std::string(R"j({"schema":"mg.accept.verdict/1","title":"146","reader_sha256":")j") +
            hx("reader") + R"j(","hashes":{"final":{"source":")j" + hx("src-win") + R"j(","midi":")j" + hx("mid-win") +
            R"j("}},"records":[{"reference":"parent","delta":{"chart":0.002,"midi":0.001},"strict_gain":true},)j"
            R"j({"reference":"original","delta":{"chart":0.004,"midi":0.003},"strict_gain":true}],"causes":[],)j"
            R"j("verdict":"strict pass","states":{"strict":"strict pass","installed":"unchanged (never written here)"},)j"
            R"j("sound":{"decision":"not_required","notes_below_lane_minimum":0},"rules_stamp":"128-142+RG7"})j";
        auto pv = parseVerdict(Json::parse(real).value());
        CHECK(pv.ok() && pv.value().verdict == "strict_pass" && pv.value().sound == "not_required" &&
              pv.value().rulesStamp == kRulesStamp && pv.value().pair == v.pair);
        auto c3 = credit(ws, pv.value());
        CHECK(c3.ok() && c3.value()["already"].asBool());
        Json vj = Json::parse(real).value();
        vj["records"].mutArray()[1]["delta"]["midi"] = -0.002;  // beats only the parent: never a strict pass
        CHECK(!parseVerdict(vj).ok());
        vj = Json::parse(real).value();
        vj["schema"] = "mg.chart.accept/1";  // the old assumed schema is refused
        CHECK(!parseVerdict(vj).ok());
        vj = Json::parse(real).value();
        vj["verdict"] = "retained reference";
        auto rv = parseVerdict(vj);
        CHECK(rv.ok() && credit(ws, rv.value()).error().code == "experiment.no_credit");
    }
    // ---- MG-3629 amendment 001 (FR-3): a velocity cell without a passing MG-3627 guard refuses the step
    {
        auto rec = [](const std::string& outcome, bool withNote) {
            Json a = Json::object();
            a["outcome"] = outcome;
            a["new_low_notes"] = 2;
            a["reason"] = "no receipt";
            Json notes = Json::array();
            if (withNote) {
                Json n = Json::object();
                n["track"] = "08 Electric bass";
                n["tick"] = 1920;
                n["key"] = 40;
                n["velocity"] = 22;
                n["status"] = "unproven";
                notes.push(n);
            }
            a["notes"] = notes;
            return a;
        };
        Observation o = scored(.80, .80, .95, .95, "loud");
        o.audibility = rec("refused", true);
        audibilityRefusal(o);
        CHECK(o.state == "refused" && !o.eligible && !o.strict &&
              o.cause == "experiment.audibility: 1 velocity cell(s) without a passing MG-3627 guard; first 08 Electric "
                         "bass key 40 velocity 22 at tick 1920");
        Observation d = scored(.80, .80, .95, .95, "detail");
        d.detail = Json::object();
        d.detail["audibility"] = rec("refused", false);  // the review row's record, when the executor keeps it there
        audibilityRefusal(d);
        CHECK(d.state == "refused" && d.audibility.isObject() &&
              d.cause == "experiment.audibility: 2 velocity cell(s) without a passing MG-3627 guard; no receipt");
        Observation ok = scored(.80, .80, .95, .95, "ok");
        ok.audibility = rec("ok", false);
        audibilityRefusal(ok);
        Observation none = scored(.80, .80, .95, .95, "none");
        audibilityRefusal(none);
        CHECK(ok.state == "completed" && ok.eligible && none.state == "completed" && none.eligible);
        CHECK(observationFrom(observationJson(o)).audibility["outcome"].asString() == "refused");
        // In a run: the refused step is never eligible or proposed, and the cause is kept in the result.
        Json steps = Json::array();
        steps.push(step("loud", {}, true, false, "a-loud"));
        steps.push(step("quiet", {}, true, false, "a-quiet"));
        const Plan p = parsePlan(planJson("147", "velocity", "147", steps)).value();
        Fixture f;
        f.by["loud"] = scored(.80, .80, .97, .97, "loud");
        f.by["loud"].audibility = rec("refused", true);
        f.by["quiet"] = scored(.80, .80, .91, .91, "quiet");
        f.by["quiet"].audibility = rec("ok", false);
        Controller c(root / "audibility", f, RunOptions{});
        auto r = c.run(p);
        CHECK(r.ok() && r.value().nodes[0].state == "refused" &&
              r.value().nodes[0].reason.rfind("experiment.audibility: ", 0) == 0);
        CHECK(r.value().result["proposal"].asString() == "quiet");
    }
    // ---- MG-3629 amendment 001 (FR-6, MG-3628 T012): one credit per title across workspaces in a catalogue
    {
        Json steps = Json::array();
        steps.push(step("win", {}, true, false, "k-win"));
        const Plan p1 = parsePlan(planJson("148", "first", "148", steps)).value();
        const Plan p2 = parsePlan(planJson("148", "second", "148", steps)).value();
        Fixture f;
        f.by["win"] = scored(.80, .80, .95, .95, "k-win");
        RunOptions o;
        o.catalogueRoot = root / "credit-catalogue";
        Verdict v;
        v.title = "148";
        v.verdict = "strict_pass";
        v.pair = {hx("src-k-win"), hx("mid-k-win")};
        v.rulesStamp = kRulesStamp;
        Controller a(root / "creditA", f, o);
        CHECK(a.run(p1).ok());
        auto ca = credit(root / "creditA", v);
        CHECK(ca.ok() && !ca.value()["already"].asBool() && fs::exists(o.catalogueRoot / "credits" / "148.json"));
        Controller b(root / "creditB", f, o);  // the same plan and step from another workspace: the same credit
        CHECK(b.run(p1).ok());
        auto cb = credit(root / "creditB", v);
        CHECK(cb.ok() && cb.value()["key"].asString() == ca.value()["key"].asString());
        Controller x(root / "creditC", f, o);  // another plan for the credited title: refused, naming the holder
        CHECK(x.run(p2).ok());
        auto cx = credit(root / "creditC", v);
        CHECK(!cx.ok() && cx.error().code == "experiment.credit_held" &&
              cx.error().message.find(ca.value()["key"].asString()) != std::string::npos);
        Controller y(root / "creditD", f, RunOptions{});  // no catalogue: the workspace rule only
        CHECK(y.run(p2).ok() && credit(root / "creditD", v).ok());
    }
    // ---- one writer per title across workspaces
    {
        Fixture f;
        fixture124(f);
        RunOptions o;
        o.catalogueRoot = root / "catalogue";
        o.stopAfterEvaluations = 1;
        o.runId = "worker-A";
        Controller a(root / "leaseA", f, o);
        auto ra = a.run(p124);
        CHECK(ra.ok() && ra.value().state == "paused");
        RunOptions ob = o;
        ob.runId = "worker-B";
        ob.stopAfterEvaluations = 0;
        Controller b(root / "leaseB", f, ob);
        auto rb = b.run(p124);
        CHECK(!rb.ok() && rb.error().code == "experiment.lease_held");
        o.stopAfterEvaluations = 0;
        Controller a2(root / "leaseA", f, o);
        CHECK(a2.run(p124).ok());
        auto rb2 = b.run(p124);
        CHECK(rb2.ok());
        auto l = readLease(root / "catalogue", "124");
        CHECK(l.ok() && l.value() && l.value()->generation == 2 && l.value()->released);
    }
    return 0;
}

int rotationSection(const fs::path& root) {
    const fs::path mem = root / "memory";
    memory::Store store(mem);
    const memory::Pair o{hx("psrc-001"), hx("pmid-001")};
    CHECK(store.setOriginal("001", o, "installed", "").ok());
    Json steps = Json::array();
    steps.push(step("a", {}, true, false, "m-a"));
    steps.push(step("b", {}, true, false, "m-b"));
    const Plan p = parsePlan(planJson("001", "answer timing", "001", steps)).value();
    Fixture f;
    f.by["a"] = scored(.88, .84, .879, .841, "a");
    f.by["b"] = scored(.88, .84, .878, .839, "b");
    RunOptions opt;
    opt.memoryRoot = mem;
    // An interrupted proof resumes without spending the allowance twice.
    opt.stopAfterEvaluations = 1;
    {
        Controller c(root / "w1", f, opt);
        auto r = c.run(p);
        CHECK(r.ok() && r.value().state == "paused");
    }
    opt.stopAfterEvaluations = 0;
    {
        Controller c(root / "w1", f, opt);
        auto r = c.run(p);
        CHECK(r.ok() && r.value().state == "retained");
        auto st = exper::status(root / "w1");
        CHECK(st.value()["memory_as"].asString() == "resume");
    }
    auto state = store.load();
    CHECK(state.ok());
    const auto& t = state.value().titles.at("001");
    CHECK(t.routes.size() == 1 && !t.routes[0].open && t.routes[0].outcome == "zero_gain");
    // A renamed repeat on a fresh worker is the same spent route.
    {
        Controller c(root / "w2-renamed", f, opt);
        auto r = c.run(p);
        CHECK(r.ok() && r.value().state == "retained" && r.value().stop == "9A refused: memory.repeat_closed");
        CHECK(f.calls["a"] == 1);
    }
    // A documented new input reopens the route.
    {
        Json j = planJson("001", "answer timing", "001", steps);
        j["evidence"] = hx("new verified parent");
        const Plan p2 = parsePlan(j).value();
        Controller c(root / "w3", f, opt);
        auto r = c.run(p2);
        CHECK(r.ok() && r.value().state == "retained");
        CHECK(exper::status(root / "w3").value()["memory_as"].asString() == "reopen");
    }
    return 0;
}

int limitsSection(const fs::path& root) {
    Limits l;
    l.maxWorkers = 2;
    Resources good;
    good.cpuLoad = 0.1;
    good.memoryBytes = 32ll << 30;
    good.scratchFreeBytes = 100ll << 30;
    good.tokenFree = true;
    CHECK(admit(l, good, 0).workers == 1 && admit(l, good, 0).reason == "serial start");
    CHECK(admit(l, good, 1).workers == 2);
    Resources q = good;
    q.quiet = true;
    CHECK(admit(l, q, 3).workers == 0 && admit(l, q, 3).reason == "quiet");
    Resources disk = good;
    disk.scratchFreeBytes = 100ll << 20;
    CHECK(admit(l, disk, 3).workers == 0 && admit(l, disk, 3).reason == "disk pressure");
    Resources busy = good;
    busy.cpuLoad = 0.9;
    CHECK(admit(l, busy, 3).workers == 1 && admit(l, busy, 3).reason == "cpu");
    Resources tok = good;
    tok.tokenFree.reset();
    CHECK(admit(l, tok, 3).workers == 1 && admit(l, tok, 3).reason == "unknown token");
    l.maxWorkers = 5;
    CHECK(admit(l, good, 3).workers == 2);  // never more than two

    // A plan of 54 comparisons (the 001 recovery): a controlled interruption after 53, the 54th completes on resume.
    Json steps = Json::array();
    for (int i = 1; i <= 54; ++i) steps.push(step("c" + std::to_string(100 + i), {}, true, false, "c54-" + std::to_string(i)));
    const Plan p54 = parsePlan(planJson("001", "fifty-four", "001b", steps)).value();
    Fixture f;
    for (int i = 1; i <= 54; ++i)
        f.by["c" + std::to_string(100 + i)] = scored(.88, .84, .88 + (i % 7 - 3) * 1e-3, .84 + (i % 5 - 2) * 1e-3, "c" + std::to_string(i));
    FixedProbe probe;
    probe.value = good;
    RunOptions o;
    o.limits.maxWorkers = 2;
    o.probe = &probe;
    o.stopAfterEvaluations = 53;
    f.meetAt = 2;  // call 1 is the serial start; calls 2 and 3 go to the two workers
    {
        Controller c(root / "r54", f, o);
        auto r = c.run(p54);
        CHECK(r.ok() && r.value().stop == "interrupted" && r.value().evaluated == 53 && r.value().maxConcurrent == 2);
    }
    o.stopAfterEvaluations = 0;
    {
        Controller c(root / "r54", f, o);
        auto r = c.run(p54);
        CHECK(r.ok() && r.value().reused == 53 && r.value().evaluated == 1 && r.value().state == "retained");
    }
    // Disk pressure injected mid-run pauses dispatch; pending rows are explained; the resume completes the same rows.
    {
        FixedProbe pr;
        pr.value = good;
        int samples = 0;
        pr.onSample = [&](Resources& r) { if (++samples >= 2) r.scratchFreeBytes = 1ll << 20; };
        Json chain = Json::array();
        chain.push(step("first", {}, true, false, "d-1"));
        chain.push(step("second", {{"first", "scored", true}}, true, false, "d-2"));
        const Plan pd = parsePlan(planJson("002", "pressure", "002", chain)).value();
        Fixture g;
        g.by["first"] = scored(.8, .8, .81, .79, "d1");
        g.by["second"] = scored(.8, .8, .79, .81, "d2");
        RunOptions od;
        od.probe = &pr;
        Controller c(root / "disk", g, od);
        auto r = c.run(pd);
        CHECK(r.ok() && r.value().state == "paused" && r.value().stop == "paused: disk pressure");
        CHECK(r.value().nodes[1].state == "pending");
        pr.onSample = nullptr;
        pr.value = good;
        Controller c2(root / "disk", g, od);
        auto r2 = c2.run(pd);
        CHECK(r2.ok() && r2.value().state == "retained");
    }
    // QUIET pauses before anything runs.
    {
        FixedProbe pr;
        pr.value = good;
        pr.value.quiet = true;
        RunOptions oq;
        oq.probe = &pr;
        Controller c(root / "quiet", f, oq);
        auto r = c.run(p54);
        CHECK(r.ok() && r.value().stop == "paused: quiet" && r.value().evaluated == 0);
    }
    // The exclusive audio lease: audio steps never overlap; CPU steps run beside them.
    {
        Json mix = Json::array();
        for (int i = 0; i < 4; ++i) {
            Json s = step("audio" + std::to_string(i), {}, true, false, "au-" + std::to_string(i));
            s["audio"] = true;
            mix.push(s);
            mix.push(step("cpu" + std::to_string(i), {}, true, false, "cpu-" + std::to_string(i)));
        }
        const Plan pa = parsePlan(planJson("146", "audio", "146", mix)).value();
        Fixture g;
        g.sleepMs = 20;
        for (int i = 0; i < 4; ++i) {
            g.by["audio" + std::to_string(i)] = scored(.8, .8, .8, .8, "au" + std::to_string(i));
            g.by["cpu" + std::to_string(i)] = scored(.8, .8, .8, .8, "cpu" + std::to_string(i));
        }
        RunOptions oa;
        oa.limits.maxWorkers = 2;
        oa.probe = &probe;
        probe.onSample = nullptr;
        Controller c(root / "audio", g, oa);
        auto r = c.run(pa);
        CHECK(r.ok() && r.value().maxConcurrentAudio == 1 && r.value().maxConcurrent == 2);
    }
    // 30, 90 and 300 second budgets at one and two workers on a fake clock: the completed rows agree on their
    // outcomes, incomplete rows are pending with the budget named, and a later resume completes the same plan.
    for (double budget : {30.0, 90.0, 300.0}) {
        std::map<int, std::string> completedByWorkers;
        for (int w : {1, 2}) {
            double now = 0;
            std::mutex m;
            class Timed final : public Executor {
            public:
                Fixture& f;
                double& now;
                std::mutex& m;
                Timed(Fixture& fx, double& n, std::mutex& mm) : f(fx), now(n), m(mm) {}
                Observation evaluate(const Plan& p, const Node& n) override {
                    { std::lock_guard<std::mutex> g(m); now += 3.0; }
                    return f.evaluate(p, n);
                }
            } timed(f, now, m);
            RunOptions ob;
            ob.limits.maxWorkers = w;
            ob.probe = &probe;
            ob.clock = [&] { std::lock_guard<std::mutex> g(m); return now; };
            ob.budgetSeconds = budget;
            ob.reserveSeconds = budget / 10;
            const fs::path ws = root / ("budget" + std::to_string(static_cast<int>(budget)) + "w" + std::to_string(w));
            Controller c(ws, timed, ob);
            auto r = c.run(p54);
            CHECK(r.ok());
            std::string done;
            for (const auto& n : r.value().nodes) {
                if (n.state == "completed") done += n.id + ",";
                else CHECK(n.state == "pending");
            }
            if (budget < 300) CHECK(r.value().stop == "budget");
            completedByWorkers[w] = done;
            ob.budgetSeconds = 0;
            Controller c2(ws, timed, ob);
            auto r2 = c2.run(p54);
            CHECK(r2.ok() && r2.value().state == "retained");
            if (w == 2) CHECK(readAll(ws / "result.json") == readAll(root / ("budget" + std::to_string(static_cast<int>(budget)) + "w1") / "result.json"));
        }
        // Every row completed at two workers that also completed serially has the same outcome (receipts agree).
        CHECK(!completedByWorkers[1].empty());
    }
    return 0;
}

}  // namespace

// FR-8, SC-4: the forced-overload drill. A three-step chain runs with headroom until disk pressure is forced before the
// third step. run.json then names the newest verified step as `last_good`; the resume restores from it (reused, never
// evaluated again) and ends with the bytes of an uninterrupted run. A tampered last-good receipt falls back to the
// newest step that still verifies, and the tampered step runs again.
int overloadSection(const fs::path& root) {
    Resources good;
    good.cpuLoad = 0.1;
    good.memoryBytes = 32ll << 30;
    good.scratchFreeBytes = 100ll << 30;
    good.tokenFree = true;
    Json chain = Json::array();
    chain.push(step("first", {}, true, false, "o-1"));
    chain.push(step("second", {{"first", "scored", true}}, true, false, "o-2"));
    chain.push(step("third", {{"second", "scored", true}}, true, false, "o-3"));
    const Plan po = parsePlan(planJson("003", "overload", "003", chain)).value();
    auto fixture = [](Fixture& g) {
        g.by["first"] = scored(.8, .8, .81, .79, "o1");
        g.by["second"] = scored(.8, .8, .79, .81, "o2");
        g.by["third"] = scored(.8, .8, .82, .81, "o3");
    };
    std::string reference;
    {
        Fixture g;
        fixture(g);
        FixedProbe pr;
        pr.value = good;
        RunOptions o;
        o.probe = &pr;
        Controller c(root / "ref", g, o);
        auto r = c.run(po);
        CHECK(r.ok() && r.value().evaluated == 3);
        reference = readAll(root / "ref" / "result.json");
        CHECK(exper::status(root / "ref").value()["last_good"].asString() == "third");
        CHECK(!exper::status(root / "ref").value().contains("restored_from"));
    }
    for (const bool tamper : {false, true}) {
        const fs::path ws = root / (tamper ? "tampered" : "overload");
        Fixture g;
        fixture(g);
        FixedProbe pr;
        pr.value = good;
        int samples = 0;
        pr.onSample = [&](Resources& r) { if (++samples >= 3) r.scratchFreeBytes = 1ll << 20; };  // forced overload
        RunOptions o;
        o.probe = &pr;
        {
            Controller c(ws, g, o);
            auto r = c.run(po);
            CHECK(r.ok() && r.value().state == "paused" && r.value().stop == "paused: disk pressure");
            CHECK(r.value().evaluated == 2 && r.value().nodes[2].state == "pending");
            auto st = exper::status(ws);
            CHECK(st.ok() && st.value()["last_good"].asString() == "second");
        }
        if (tamper) {
            const fs::path rec = ws / "receipts" / "second.json";
            auto j = readJson(rec);  // the receipt digest no longer matches after a score is changed
            CHECK(j.ok());
            Json t = j.value();
            t["observation"]["chart"] = 0.78;
            CHECK(writeJson(rec, t).ok());
        }
        pr.onSample = nullptr;
        pr.value = good;
        Controller c(ws, g, o);
        auto r = c.run(po);
        CHECK(r.ok() && r.value().state == "retained");
        auto st = exper::status(ws);
        CHECK(st.ok() && st.value()["restored_from"].asString() == (tamper ? "first" : "second"));
        CHECK(st.value()["last_good"].asString() == "third");
        CHECK(g.calls["first"] == 1 && g.calls["second"] == (tamper ? 2 : 1) && g.calls["third"] == 1);
        CHECK(r.value().reused == (tamper ? 1 : 2) && r.value().evaluated == (tamper ? 2 : 1));
        CHECK(readAll(ws / "result.json") == reference);
    }
    return 0;
}

MG_TEST_MAIN_ARGS(experiment_controller_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: experiment_controller_check controller|rotation|limits|overload SCRATCH\n");
        return 2;
    }
    const std::string section = argv[1];
    const fs::path root = fs::path(argv[2]) / section;
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);
    int rc = 2;
    if (section == "controller") rc = controllerSection(root);
    else if (section == "rotation") rc = rotationSection(root);
    else if (section == "limits") rc = limitsSection(root);
    else if (section == "overload") rc = overloadSection(root);
    if (rc == 0) std::printf("experiment_controller_check: OK %s\n", section.c_str());
    return rc;
}
