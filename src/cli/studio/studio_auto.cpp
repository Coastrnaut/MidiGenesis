// MG-767 (R6-096): the studio `auto` group - headless autonomous runs with JSON in and out.
//   studio auto run --project P --provider offline|mock (--plan FILE | --mock-script FILE) [--brief FILE]
//                   [--budget JSON] [--stop JSON] [--arm loop|best-of-n|single|resample|greedy] [--n N] [--seed N]
//                   [--continue-run N] --json
//   studio auto status|log|curve|faults|stop --project P --run N --json
//   studio auto album-status --project P --album-run N --json   (MG-1596)
//   studio auto album --project P --album-brief FILE [--scripts FILE] --provider offline|mock [--budget JSON] [--stop JSON]
//                     [--passes N] [--album-patience N] [--seed N] --json   (MG-768, the autonomous album loop)
// The handler only parses, calls the public mg_core API (mg::orch::AutonomyLoop with the MG-761 stop rules, the MG-762
// decision log, the MG-763 taxonomy locator and the MG-764 archive selector) and serialises the result; the dependency
// points from mg_studio_cli to mg_core only. Each run opens an autonomous session on a new draft branch auto/run-<n>,
// records the person's start with the budget as limits, and appends a closing `run_end` decision record (outcome,
// counters, state check, fault counts per taxonomy code, anytime curve) that the inspection commands read. A stop
// verdict is result.outcome with exit 0. Offline only: providers other than offline and mock are refused before
// anything is written, nothing is sent anywhere, 0 USD. No command or flag of the group promotes. Contract:
// docs/lab/engineering/rounds/round6/contracts/auto-cli.md (specs/767-mg-767-studio-cli-for-autonomous-runs).
#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "studio_core.h"
#include "studio_provider.h"

#include "midigenesis/analysis/auto_trace.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/composer/album_bible_arm.h"
#include "midigenesis/composer/album_loop_view.h"
#include "midigenesis/composer/autonomous_album.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/autonomy_faults.h"
#include "midigenesis/orchestration/autonomy_log.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/orchestration/autonomy_select.h"
#include "midigenesis/orchestration/autonomy_stop.h"
#include "midigenesis/orchestration/revision_arms.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/album_record.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr std::size_t kMaxInputBytes = 1024u * 1024u;
constexpr const char* kBranchPrefix = "auto/run-";
constexpr const char* kRunEndKind = "run_end";

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::string strParam(const Json& p, const char* key) { return p[key].isString() ? p[key].asString() : std::string(); }

Result<std::string> readInput(const std::string& path, const std::string& what) {
    auto t = readText(path, kMaxInputBytes + 1);
    if (!t.ok()) return Result<std::string>::fail("studio.io." + what, "cannot read the " + what + " file: " + t.error().message);
    if (t.value().size() > kMaxInputBytes) return Result<std::string>::fail("studio.io." + what, "the " + what + " file is larger than 1 MiB");
    return t.value();
}

Result<Json> jsonText(const Json& p, const char* key, const std::string& what) {
    if (!p.contains(key)) return Json(JsonObject{});
    if (p[key].isObject()) return p[key];
    auto j = Json::parse(p[key].asString());
    if (!j.ok() || !j.value().isObject()) return Result<Json>::fail("studio.parse." + what, "--" + what + " must be a JSON object");
    return j.value();
}

// ---------------- run bookkeeping ----------------

struct Services {
    std::unique_ptr<orch::SessionService> sessions;
    std::unique_ptr<ws::RequestJournal> journal;
    std::unique_ptr<orch::AutonomousMode> autonomy;
    std::unique_ptr<orch::DecisionLog> log;
    std::unique_ptr<orch::AutonomyLoop> loop;
};

Result<Services> services(Invocation& inv) {
    if (!inv.store || !inv.ids) return Result<Services>::fail("studio.host.no_persistent_store", "the auto commands need a persistent project");
    Services s;
    std::function<ws::UtcTime()> clock = inv.now;
    s.sessions = std::make_unique<orch::SessionService>(*inv.store, *inv.ids, clock ? orch::SessionService::Clock(clock) : orch::SessionService::Clock());
    s.journal = std::make_unique<ws::RequestJournal>(*inv.store, *inv.ids, clock ? ws::RequestJournal::Clock(clock) : ws::RequestJournal::Clock());
    s.autonomy = std::make_unique<orch::AutonomousMode>(inv.service, *s.sessions, *s.journal, *inv.ids,
                                                        clock ? orch::AutonomousMode::Clock(clock) : orch::AutonomousMode::Clock());
    s.log = std::make_unique<orch::DecisionLog>(*inv.store, *inv.ids, clock ? orch::DecisionLog::Clock(clock) : orch::DecisionLog::Clock());
    s.loop = std::make_unique<orch::AutonomyLoop>(inv.service, *s.sessions, *s.autonomy);
    return s;
}

// The run numbers of the workspace: branch auto/run-<n> per run.
Result<int> lastRunNumber(Invocation& inv) {
    auto b = inv.service.branches();
    if (!b.ok()) return Result<int>(b.error());
    int last = 0;
    for (const auto& r : b.value())
        if (r.name.rfind(kBranchPrefix, 0) == 0) {
            const std::string tail = r.name.substr(std::string(kBranchPrefix).size());
            if (!tail.empty() && tail.size() < 7 && std::all_of(tail.begin(), tail.end(), [](char c) { return c >= '0' && c <= '9'; }))
                last = std::max(last, std::stoi(tail));
        }
    return last;
}

Result<int> runParam(const Json& p) {
    const Json& v = p["run"];
    std::int64_t n = 0;
    if (v.isInt()) n = v.asInt();
    else if (v.isString()) {
        auto j = Json::parse(v.asString());
        if (j.ok() && j.value().isInt()) n = j.value().asInt();
    }
    if (n < 1) return Result<int>::fail("studio.usage.run", "--run must be a run number from 1");
    return static_cast<int>(n);
}

// The autonomous session of run n (its draft branch auto/run-n). Errors: orch.auto.run_unknown.
Result<ws::SessionId> sessionOfRun(Invocation& inv, orch::SessionService& sessions, int n) {
    const std::string branch = kBranchPrefix + std::to_string(n);
    auto snap = inv.service.snapshot(branch);
    if (!snap.ok()) return Result<ws::SessionId>::fail("orch.auto.run_unknown", "no autonomous run " + std::to_string(n) + " in this workspace");
    auto list = sessions.list();
    if (!list.ok()) return Result<ws::SessionId>(list.error());
    for (const auto& r : list.value())
        if (r.mode == ws::SessionMode::Autonomous && r.branch.str() == snap.value().branch.id.str()) return r.id;
    return Result<ws::SessionId>::fail("orch.auto.run_unknown", "run " + std::to_string(n) + " has no autonomous session");
}

// MG-1137: the album session of album run n (its draft branch auto-album/run-n). Errors: orch.auto.run_unknown.
Result<ws::SessionId> sessionOfAlbumRun(Invocation& inv, orch::SessionService& sessions, int n) {
    const std::string branch = std::string(composer::kAlbumBranchPrefix) + std::to_string(n);
    auto snap = inv.service.snapshot(branch);
    if (!snap.ok())
        return Result<ws::SessionId>::fail("orch.auto.run_unknown",
                                           "no autonomous album run " + std::to_string(n) + " (" + branch + ") in this workspace");
    auto list = sessions.list();
    if (!list.ok()) return Result<ws::SessionId>(list.error());
    for (const auto& r : list.value())
        if (r.mode == ws::SessionMode::Autonomous && r.branch.str() == snap.value().branch.id.str()) return r.id;
    return Result<ws::SessionId>::fail("orch.auto.run_unknown", "album run " + std::to_string(n) + " (" + branch + ") has no autonomous session");
}

// The run_end record of the session's newest run (nullopt while the run has none).
std::optional<orch::DecisionRecord> lastRunEnd(const std::vector<orch::DecisionRecord>& records) {
    for (auto it = records.rbegin(); it != records.rend(); ++it)
        if (it->step["kind"].asString() == kRunEndKind) return *it;
    return std::nullopt;
}

// Fault counts of a finished loop run: the code of every locate step plus every classified failure step.
std::map<std::string, int> runFaultCounts(const orch::LoopRun& run) {
    std::vector<orch::TaxonomyFault> located;
    for (const auto& s : run.steps)
        if (s.kind == "locate" && s.fault["code"].isString()) {
            orch::TaxonomyFault f;
            f.code = s.fault["code"].asString();
            located.push_back(f);
        }
    return orch::countFaults(run, located);
}

Json curveJson(const orch::LoopRun& run) {
    Json pts = Json::array();
    for (const auto& a : run.anytime)
        pts.push(Json(JsonObject{{"iteration", Json(a.iteration)}, {"evaluations", Json(a.evaluations)}, {"provider_calls", Json(a.providerCalls)},
                                 {"cost_micros", Json(a.costMicros)}, {"best_satisfied", Json(a.bestSatisfied)}, {"hard_total", Json(a.hardTotal)},
                                 {"best_revision", Json(a.bestRevision)}, {"regressions_refused", Json(a.regressionsRefused)}}));
    return pts;
}

// A stop policy for the `single` arm: one realisation and check, no repair.
class SingleStop : public orch::StopPolicy {
public:
    std::string name() const override { return "single"; }
    std::optional<std::string> stop(const orch::LoopProgress& p) override {
        if (p.best && p.best->satisfiedHard == p.best->hardTotal) return std::string("satisfied");
        return std::string("max_iterations");
    }
};

struct Budget {
    std::int64_t evaluations = 64, requests = 10, seconds = 3600, costMicros = 0;
};

Result<Budget> budgetFrom(const Json& b) {
    Budget out;
    for (const auto& [k, v] : b.asObject()) {
        if (k != "evaluations" && k != "requests" && k != "seconds" && k != "cost_micros")
            return Result<Budget>::fail("studio.parse.budget", "unknown budget field '" + k + "' (evaluations, requests, seconds, cost_micros)");
        if (!v.isInt()) return Result<Budget>::fail("studio.parse.budget", "budget field '" + k + "' must be a whole number");
    }
    if (b.contains("evaluations")) out.evaluations = b["evaluations"].asInt();
    if (b.contains("requests")) out.requests = b["requests"].asInt();
    if (b.contains("seconds")) out.seconds = b["seconds"].asInt();
    if (b.contains("cost_micros")) out.costMicros = b["cost_micros"].asInt();
    if (out.costMicros != 0 || out.requests < 0 || out.requests > 10000 || out.seconds < 1 || out.seconds > 604800 || out.evaluations < 1)
        return Result<Budget>::fail("orch.auto.budget_cap",
                                    "the budget must keep cost_micros = 0, requests 0..10,000, seconds 1..604,800 and evaluations >= 1 "
                                    "(offline and mock runs spend nothing)");
    return out;
}

Result<orch::StopRules> stopFrom(const Json& s) {
    orch::StopRules r;
    for (const auto& [k, v] : s.asObject()) {
        if (k == "fixed_point" || k == "fresh_samples") {  // MG-2715
            if (!v.isBool()) return Result<orch::StopRules>::fail("studio.parse.stop", "stop field '" + k + "' must be true or false");
            continue;
        }
        if (k != "patience" && k != "margin" && k != "max_iterations" && k != "repeat_fail" && k != "revision_cap")
            return Result<orch::StopRules>::fail("studio.parse.stop", "unknown stop field '" + k +
                                                                          "' (patience, margin, max_iterations, repeat_fail, fixed_point, revision_cap, fresh_samples)");
        if (!v.isNumber()) return Result<orch::StopRules>::fail("studio.parse.stop", "stop field '" + k + "' must be a number");
    }
    if (s.contains("patience")) r.patience = static_cast<int>(s["patience"].asInt());
    if (s.contains("margin")) r.margin = s["margin"].asDouble();
    if (s.contains("max_iterations")) r.maxIterations = static_cast<int>(s["max_iterations"].asInt());
    if (s.contains("repeat_fail")) r.repeatFail = static_cast<int>(s["repeat_fail"].asInt());  // MG-1958: off unless set
    // MG-2715: off unless set; the evaluation budget that fresh samples need is the run's --budget evaluations.
    if (s.contains("fixed_point")) r.fixedPoint = s["fixed_point"].asBool();
    if (s.contains("revision_cap")) r.revisionCap = static_cast<int>(s["revision_cap"].asInt());
    if (s.contains("fresh_samples")) r.freshSamples = s["fresh_samples"].asBool();
    orch::StopRules checked = r;
    if (checked.freshSamples) checked.evaluationBudget = 1;  // set from --budget before the run
    if (auto bad = orch::validateStopRules(checked)) return Result<orch::StopRules>::fail("orch.auto.loop.options", "stop rules: " + *bad);
    return r;
}

Result<std::int64_t> intParam(const Json& p, const char* key, std::int64_t def, std::int64_t lo, std::int64_t hi, const std::string& usage) {
    if (!p.contains(key)) return def;
    std::int64_t v = 0;
    if (p[key].isInt()) v = p[key].asInt();
    else {
        auto j = Json::parse(p[key].asString());
        if (!j.ok() || !j.value().isInt()) return Result<std::int64_t>::fail("studio.usage." + std::string(key), usage);
        v = j.value().asInt();
    }
    if (v < lo || v > hi) return Result<std::int64_t>::fail("studio.usage." + std::string(key), usage);
    return v;
}

std::string planTextOfScript(const orch::MockScript& s) {
    if (!s.planText.empty()) return s.planText;
    for (const auto& r : s.responses)
        if (r.failure.kind == ai::FailureKind::None && !r.text.empty()) return r.text;
    return {};
}

Json runResult(int n, const std::string& arm, const orch::LoopRun& run, const std::string& outcome, const std::string& branch) {
    Json j = Json::object();
    j["run"] = n;
    j["arm"] = arm;
    j["provider"] = run.providerLabel;
    j["outcome"] = outcome;
    j["branch"] = branch;
    j["final_revision"] = run.finalRevision.empty() ? Json() : Json(run.finalRevision);
    j["iterations"] = run.iterations;
    j["evaluations"] = run.evaluations;
    j["provider_requests"] = run.providerRequests;
    j["cost_micros"] = 0;
    j["state_check"] = run.stateCheck ? run.stateCheck->toJson() : Json();
    j["log_run"] = run.logRun;
    j["main_unchanged"] = run.mainBefore == run.mainAfter;
    j["counts"] = run.counts.toJson();  // MG-1958
    return j;
}

// MG-4237 (FR-012): a hint of the old rule goes to standard error only, never into the answer's warnings: E29, E31 and
// E32 store and hash the exact JSON answer, and standard error is not stored.
void keyHint(Invocation& inv, const std::string& line) {
    if (inv.err) *inv.err << "note: " << line << "\n";
}

// MG-4237: --key-recheck of auto run, auto album and auto revise. Absent = estimate-v1, so recorded experiment scripts
// (E29, E31, E32) give today's result and record unedited; exit 2 before anything is written for any other value.
Result<orch::KeyRecheckRule> keyRecheckParam(const Json& p) {
    if (!p.contains("key_recheck")) return orch::KeyRecheckRule::EstimateV1;
    if (auto r = orch::keyRecheckRuleFromFlag(strParam(p, "key_recheck"))) return *r;
    return Error{"studio.usage.key_recheck", "--key-recheck must be estimate-v1 or scale-share-v2; nothing was written"};
}

// ---------------- auto run ----------------

R cmdAutoRun(Invocation& inv) {
    const Json& p = inv.params;
    // flags first (exit 2), then files and JSON (exit 3/4), then provider (7) and budget (9); nothing is written before.
    const bool hasPlan = p.contains("plan"), hasScript = p.contains("mock_script");
    if (hasPlan == hasScript) return R::fail("studio.usage.plan_source", "give exactly one plan source: --plan FILE or --mock-script FILE");
    const std::string arm = p.contains("arm") ? strParam(p, "arm") : "loop";
    auto nParam = intParam(p, "n", 8, 1, 64, "--n must be a whole number from 1 to 64 (best-of-n)");
    if (!nParam.ok()) return R(nParam.error());
    std::optional<int> continueRun;
    if (p.contains("continue_run")) {
        auto c = intParam(p, "continue_run", 1, 1, 999999, "--continue-run must be a run number from 1");
        if (!c.ok()) return R(c.error());
        continueRun = static_cast<int>(c.value());
    }
    // MG-1256: optional novelty guard of the archive selector (absent = off and the result unchanged).
    const bool noveltyFlag = p.contains("novelty_guard");
    const std::string noveltyGuard = noveltyFlag ? strParam(p, "novelty_guard") : "off";
    if (noveltyGuard != "on" && noveltyGuard != "off") return R::fail("studio.usage.novelty_guard", "--novelty-guard must be on or off");
    auto keyRecheck = keyRecheckParam(p);  // MG-4237
    if (!keyRecheck.ok()) return R(keyRecheck.error());
    const std::string provider = strParam(p, "provider");
    if (provider != "offline")
        if (auto no = refusedAsPrivate(inv)) return R(*no);  // MG-4338
    auto budgetJson = jsonText(p, "budget", "budget");
    if (!budgetJson.ok()) return R(budgetJson.error());
    auto stopJson = jsonText(p, "stop", "stop");
    if (!stopJson.ok()) return R(stopJson.error());
    std::optional<analysis::AdherenceTargets> brief;
    std::string briefId;  // MG-1958
    if (p.contains("brief")) {
        auto t = readInput(strParam(p, "brief"), "brief");
        if (!t.ok()) return R(t.error());
        auto b = analysis::adherenceTargetsFromText(t.value());
        if (!b.ok()) return R::fail("studio.parse.brief", "the brief is not a brief targets file: " + b.error().code + " " + b.error().message);
        brief = b.value();
        briefId = sha256Hex(t.value());  // MG-1958: the brief this run is for
    }
    std::string planText;
    std::optional<orch::MockScript> script;
    if (hasPlan) {
        auto t = readInput(strParam(p, "plan"), "plan");
        if (!t.ok()) return R(t.error());
        planText = t.value();
        if (planTextHoldsKey(planText)) return R::fail("ws.plan.key_text", keyIssueText("plan text"));  // MG-5023: the run makes versions from it
        if (briefId.empty()) briefId = sha256Hex(t.value());
    } else {
        auto t = readInput(strParam(p, "mock_script"), "mock_script");
        if (!t.ok()) return R(t.error());
        if (planTextHoldsKey(t.value())) return R::fail("ws.plan.key_text", keyIssueText("plan text"));  // its answers are plan texts
        if (briefId.empty()) briefId = sha256Hex(t.value());
        auto j = Json::parse(t.value());
        if (!j.ok()) return R::fail("studio.parse.mock_script", "the mock script is not valid JSON: " + j.error().message);
        auto s = orch::mockScriptFromJson(j.value());
        if (!s.ok()) return R::fail("studio.parse.mock_script", s.error().message);
        script = s.value();
    }
    if (provider != "offline" && provider != "mock")
        return R::fail("orch.auto.provider_refused", "provider '" + provider + "' is refused: the auto group runs offline or on the mock only; nothing was sent or written");
    if ((provider == "mock") != hasScript)
        return R::fail("studio.usage.provider", "--provider mock goes with --mock-script, --provider offline with --plan");
    auto budget = budgetFrom(budgetJson.value());
    if (!budget.ok()) return R(budget.error());
    auto rules = stopFrom(stopJson.value());
    if (!rules.ok()) return R(rules.error());
    const std::uint64_t seed = inv.seed.value_or(1);

    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    Services& S = sv.value();

    // ---- the run's session: a new autonomous session on a new draft branch, or the one of --continue-run ----
    int n = 0;
    ws::SessionId session;
    std::string branch;
    if (continueRun) {
        auto sid = sessionOfRun(inv, *S.sessions, *continueRun);
        if (!sid.ok()) return R(sid.error());
        auto v = S.sessions->load(sid.value());
        if (!v.ok()) return R(v.error());
        if (v.value().record.status != ws::SessionStatus::Active)
            return R::fail("orch.auto.limit", "the person stopped run " + std::to_string(*continueRun) + "; start a new run");
        auto st = S.autonomy->status(sid.value());
        if (!st.ok()) return R(st.error());
        if (st.value().usage.stopped != orch::AutonomyStop::None)
            return R::fail("orch.auto.limit", "run " + std::to_string(*continueRun) + " reached its " + std::string(orch::autonomyStopName(st.value().usage.stopped)) + " limit");
        n = *continueRun;
        session = sid.value();
        branch = kBranchPrefix + std::to_string(n);
    } else {
        auto last = lastRunNumber(inv);
        if (!last.ok()) return R(last.error());
        n = last.value() + 1;
        branch = kBranchPrefix + std::to_string(n);
        auto b = inv.service.createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user());
        if (!b.ok()) return R(b.error());
        orch::DurableSessionConfig cfg;
        cfg.mode = ws::SessionMode::Autonomous;
        cfg.branch = branch;
        cfg.brief = "studio auto run " + std::to_string(n) + " (" + arm + ")";
        cfg.seed = seed;
        auto dag = orch::planSongDag({{"song", 1, 1}});
        if (!dag.ok()) return R(dag.error());
        auto created = S.sessions->create(cfg, dag.value(), orch::TaskActor::user());
        if (!created.ok()) return R(created.error());
        session = created.value().record.id;
        orch::AutonomyLimits limits{budget.value().requests, budget.value().seconds, 0};
        auto started = S.autonomy->start(session, limits, orch::AcceptancePolicy::StageValid, orch::TaskActor::user(), "studio auto run");
        if (!started.ok()) return R(started.error());
    }

    // ---- loop wiring per arm ----
    std::unique_ptr<ai::ScriptedModelProvider> mock;
    orch::LoopOptions o;
    if (script) {
        mock = script->provider();
        o = script->options(mock.get());
    } else {
        o.planText = planText;
    }
    if (brief) o.brief = brief;
    o.briefId = briefId;
    o.seed = seed;
    o.keyRecheck = keyRecheck.value();  // MG-4237
    // MG-1544: a new run makes a new song with the pad and bass guard; a continued run keeps the setting of its song.
    if (p["guard_pad_bass"].isBool()) o.guardPadBass = p["guard_pad_bass"].asBool();
    else if (!continueRun) o.guardPadBass = true;
    else if (auto head = inv.service.snapshot(branch); head.ok()) o.guardPadBass = gen::padBassGuardOf(head->envelope.score).on;
    o.maxIterations = rules.value().maxIterations;
    o.log = S.log.get();
    orch::TaxonomyLocator locator;
    o.locator = &locator;
    orch::ArchiveSettings archiveSettings;
    archiveSettings.noveltyGuard = noveltyGuard == "on";
    orch::ArchiveSelector archive(archiveSettings);
    orch::GreedySelector greedy;
    orch::StopRules sr = rules.value();
    sr.evaluationBudget = static_cast<int>(budget.value().evaluations);
    orch::RuleStopPolicy rulePolicy(sr);
    SingleStop single;
    o.stop = &rulePolicy;
    o.selector = &archive;
    std::vector<Json> candidates;  // best-of-n records
    std::optional<std::uint64_t> bestSeed;  // best-of-n only: a version was made
    if (arm == "greedy") o.selector = &greedy;
    else if (arm == "resample") o.arm = orch::LoopArm::Resample;
    else if (arm == "single") o.stop = &single;
    else if (arm == "best-of-n") {
        // N independent realisations with seeds seed..seed+N-1; the best by the loop's lexicographic order is staged
        // through a single-arm run at its seed.
        const std::string text = script ? planTextOfScript(*script) : planText;
        auto parsed = mgl::parseText(text);
        const auto head = inv.service.snapshot(branch);
        if (!head.ok()) return R(head.error());
        std::optional<orch::LoopEvaluation> bestEval;
        if (parsed.ok()) {
            analysis::AdherenceTargets targets;
            if (brief) targets = *brief;
            else if (auto ip = analysis::instrumentPlanFromMgl(text); ip.ok()) targets = ip.value().targets;
            for (std::int64_t i = 0; i < nParam.value(); ++i) {
                mgl::CompileOptions co;
                co.seed = seed + static_cast<std::uint64_t>(i);
                co.guardPadBass = o.guardPadBass;  // MG-1544: as the kept song is made
                auto c = mgl::compile(*parsed.document, co);
                Json rec = Json(JsonObject{{"seed", Json(static_cast<std::int64_t>(co.seed))}});
                if (!c.ok()) {
                    rec["code"] = "compile_refused";
                    candidates.push_back(rec);
                    continue;
                }
                keepSongRights(*c.composition, head->envelope.score);  // MG-4351: as the kept song is made, so its revision is the same
                auto e = orch::evaluateLoopSong(mgl::Project{*parsed.document, *c.composition}, targets, o.located, o.recurrenceCeiling);
                if (!e.ok()) return R(e.error());
                rec["satisfied"] = e.value().satisfiedHard;
                rec["hard_total"] = e.value().hardTotal;
                rec["revision"] = e.value().revision;
                gen::addEngineSwaps(rec, mgl::engineSwaps(c));
                candidates.push_back(rec);
                if (!bestEval || orch::betterLexicographic(e.value(), *bestEval)) {
                    bestEval = e.value();
                    bestSeed = co.seed;
                }
            }
        }
        if (bestSeed) o.seed = *bestSeed;
        o.stop = &single;
    } else if (arm != "loop") {
        return R::fail("studio.usage.arm", "--arm must be loop, best-of-n, single, resample or greedy");
    }

    auto run = S.loop->run(session, o);
    if (!run.ok()) return R(run.error());
    const orch::LoopRun& lr = run.value();
    for (const auto& s : lr.steps)  // MG-4237: told to the person on standard error, never recorded or answered
        if (!s.hint.empty()) keyHint(inv, "iteration " + std::to_string(s.iteration) + ": " + s.hint);
    std::string outcome = lr.outcome;
    for (const auto& s : lr.steps)
        if (s.kind == "stop" && s.code == "orch.session.closed") outcome = "cancelled";

    // ---- closing record: best-of-n candidates, then run_end ----
    const auto counts = runFaultCounts(lr);
    // MG-4262: the swaps of the final song, in every arm. Best-of-n gives their number too, also 0 (MG-4274);
    // the other arms do not, because the registered experiment E29 records their answers.
    const auto addSwaps = [&](Json& j) {
        if (bestSeed) gen::addEngineSwaps(j, lr.engineSwaps);
        else gen::addEngineSwapList(j, lr.engineSwaps);
    };
    if (lr.logRun > 0) {
        int seq = static_cast<int>(lr.steps.size());
        for (const auto& c : candidates) {
            orch::LoopStep cs;
            cs.index = seq++;
            cs.iteration = 0;
            cs.kind = "candidate";
            cs.seed = static_cast<std::uint64_t>(c["seed"].asInt());
            cs.revisionOut = c["revision"].asString();
            cs.evaluation = c;
            if (auto a = S.log->append(session, lr.logRun, cs, lr.providerLabel, Json(JsonObject{{"evaluations", Json(lr.evaluations)},
                                                                                                    {"provider_requests", Json(lr.providerRequests)},
                                                                                                    {"cost_micros", Json(0)}}));
                !a.ok())
                return R(a.error());
        }
        orch::LoopStep end;
        end.index = seq;
        end.iteration = lr.iterations;
        end.kind = kRunEndKind;
        end.reason = outcome;
        end.revisionOut = lr.finalRevision;
        Json summary = runResult(n, arm, lr, outcome, branch);
        summary["faults"] = orch::faultCountsJson(counts);
        summary["curve"] = curveJson(lr);
        addSwaps(summary);
        end.evaluation = summary;
        if (auto a = S.log->append(session, lr.logRun, end, lr.providerLabel,
                                   Json(JsonObject{{"evaluations", Json(lr.evaluations)}, {"provider_requests", Json(lr.providerRequests)}, {"cost_micros", Json(0)}}));
            !a.ok())
            return R(a.error());
    }
    Json out = runResult(n, arm, lr, outcome, branch);
    // MG-1256: rows of the archive selector's last archive (empty for arms that do not use it); MG-4124: when the run
    // ended before any selection, the archive of the song it kept.
    if (noveltyFlag) {
        out["novelty_guard"] = noveltyGuard;
        Json rows = Json::array();
        if (o.selector == &archive)
            for (const auto& e : archive.lastReport().entries) {
                Json r = Json::object();
                r["revision"] = e.revision;
                r["satisfied"] = e.satisfied;
                r["hard_total"] = e.hardTotal;
                r["chebyshev"] = e.chebyshev;
                r["novelty"] = e.novelty ? Json(*e.novelty) : Json();
                r["novelty_decided"] = e.noveltyDecided;
                rows.push(r);
            }
        out["archive"] = rows;
        bool decided = false;
        for (const auto& s : lr.steps)
            if (s.kind == "select" && s.reason == orch::kSelectBetterNovelty) decided = true;
        out["selection_decided_by_novelty"] = decided;
    }
    if (arm == "best-of-n") {
        Json cj = Json::array();
        for (auto& c : candidates) cj.push(c);
        out["candidates"] = cj;
    }
    addSwaps(out);
    for (auto& w : lr.songWarnings()) inv.warnings.push_back(std::move(w));
    return out;
}

// ---------------- inspection and stop ----------------

struct RunRecords {
    int n = 0;
    ws::SessionId session;
    std::vector<orch::DecisionRecord> records;
};

Result<RunRecords> runRecords(Invocation& inv, Services& S) {
    auto n = runParam(inv.params);
    if (!n.ok()) return Result<RunRecords>(n.error());
    auto sid = sessionOfRun(inv, *S.sessions, n.value());
    if (!sid.ok()) return Result<RunRecords>(sid.error());
    auto recs = S.log->read(sid.value());
    if (!recs.ok()) return Result<RunRecords>(recs.error());
    return RunRecords{n.value(), sid.value(), recs.value()};
}

R cmdAutoStatus(Invocation& inv) {
    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    auto rr = runRecords(inv, sv.value());
    if (!rr.ok()) return R(rr.error());
    auto end = lastRunEnd(rr.value().records);
    if (!end) return R::fail("orch.auto.run_unknown", "run " + std::to_string(rr.value().n) + " has no finished loop run");
    Json j = end->step["evaluation"];
    j.mutObject().erase("curve");
    j.mutObject().erase("faults");
    auto v = sv.value().sessions->load(rr.value().session);
    if (!v.ok()) return R(v.error());
    j["stopped_by_person"] = v.value().record.status == ws::SessionStatus::Cancelled;
    return j;
}

R cmdAutoLog(Invocation& inv) {
    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    const Json& p = inv.params;
    // MG-1137: exactly one of --run (auto/run-N) and --album-run (auto-album/run-N); the trace flags are song-run only.
    const bool albumRun = p.contains("album_run");
    if (albumRun == p.contains("run")) return R::fail("studio.usage.run", "give exactly one of --run and --album-run");
    RunRecords rrv;
    if (albumRun) {
        if (p.contains("trace") || p.contains("trace_budget") || p.contains("census_runs"))
            return R::fail("studio.usage.trace", "--trace, --trace-budget and --census-runs apply to --run only");
        Json q = Json::object();
        q["run"] = p["album_run"];
        auto n = runParam(q);
        if (!n.ok()) return R::fail("studio.usage.run", "--album-run must be an album run number from 1");
        auto sid = sessionOfAlbumRun(inv, *sv.value().sessions, n.value());
        if (!sid.ok()) return R(sid.error());
        auto recs = sv.value().log->read(sid.value());
        if (!recs.ok()) return R(recs.error());
        rrv = RunRecords{n.value(), sid.value(), recs.value()};
    } else {
        auto rr = runRecords(inv, sv.value());
        if (!rr.ok()) return R(rr.error());
        rrv = rr.value();
    }
    const RunRecords& run = rrv;
    const auto chain = orch::verifyDecisionChain(run.records);
    Json recs = Json::array();
    for (const auto& r : run.records) recs.push(r.toJson());
    Json j = Json::object();
    j["run"] = run.n;
    if (albumRun) j["album_run"] = true;
    j["records"] = recs;
    j["chain"] = Json(JsonObject{{"intact", Json(chain.intact)}, {"first_bad", chain.firstBad < 0 ? Json() : Json(chain.firstBad)},
                                 {"checked", Json(chain.checked)}});
    // MG-922: --trace adds the E29 trace (analysis/auto_trace.h); --census-runs the seed-sensitivity census over runs.
    const bool wantTrace = p["trace"].isBool() && p["trace"].asBool();
    if (!wantTrace && (p.contains("trace_budget") || p.contains("census_runs")))
        return R::fail("studio.usage.trace", "--trace-budget and --census-runs need --trace");
    if (wantTrace) {
        int budget = analysis::kAutoTraceBudget;
        if (p.contains("trace_budget")) {
            const Json& b = p["trace_budget"];
            std::int64_t v = 0;
            if (b.isInt()) v = b.asInt();
            else if (b.isString()) {
                auto bj = Json::parse(b.asString());
                if (bj.ok() && bj.value().isInt()) v = bj.value().asInt();
            }
            if (v < 1 || v > 64) return R::fail("studio.usage.trace_budget", "--trace-budget must be a whole number from 1 to 64");
            budget = static_cast<int>(v);
        }
        j["trace"] = analysis::autoTrace(recs, budget);
        if (p.contains("census_runs")) {
            const std::string text = p["census_runs"].isString() ? p["census_runs"].asString() : std::string();
            std::vector<std::pair<long long, Json>> traces;
            traces.emplace_back(run.n, j["trace"]);
            std::size_t start = 0;
            while (true) {
                const std::size_t comma = text.find(',', start);
                const std::string part = text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
                if (part.empty() || part.size() > 6 || !std::all_of(part.begin(), part.end(), [](char c) { return c >= '0' && c <= '9'; }) ||
                    std::stoi(part) < 1 || traces.size() > 64)
                    return R::fail("studio.usage.census_runs", "--census-runs must be 1 to 64 run numbers from 1, comma-separated without spaces");
                const int other = std::stoi(part);
                auto osid = sessionOfRun(inv, *sv.value().sessions, other);
                if (!osid.ok()) return R(osid.error());
                auto orecs = sv.value().log->read(osid.value());
                if (!orecs.ok()) return R(orecs.error());
                Json oj = Json::array();
                for (const auto& r : orecs.value()) oj.push(r.toJson());
                traces.emplace_back(other, analysis::autoTrace(oj, budget));
                if (comma == std::string::npos) break;
                start = comma + 1;
            }
            j["census"] = analysis::autoTraceCensus(traces);
        }
    }
    return j;
}

R cmdAutoCurve(Invocation& inv) {
    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    auto rr = runRecords(inv, sv.value());
    if (!rr.ok()) return R(rr.error());
    auto end = lastRunEnd(rr.value().records);
    if (!end) return R::fail("orch.auto.run_unknown", "run " + std::to_string(rr.value().n) + " has no finished loop run");
    Json j = Json::object();
    j["run"] = rr.value().n;
    j["points"] = end->step["evaluation"]["curve"];
    j["final_revision"] = end->step["evaluation"]["final_revision"];
    return j;
}

R cmdAutoFaults(Invocation& inv) {
    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    auto rr = runRecords(inv, sv.value());
    if (!rr.ok()) return R(rr.error());
    auto end = lastRunEnd(rr.value().records);
    if (!end) return R::fail("orch.auto.run_unknown", "run " + std::to_string(rr.value().n) + " has no finished loop run");
    const Json& f = end->step["evaluation"]["faults"];
    Json j = Json::object();
    j["run"] = rr.value().n;
    j["taxonomy_version"] = f["version"];
    j["counts"] = f["counts"];
    j["total"] = f["total"];
    return j;
}

// MG-1596: the album loop view of album run N (curve, decision lines, fault counts, outcome), the same view the studio's
// album loop panel shows.
R cmdAutoAlbumStatus(Invocation& inv) {
    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    Json q = Json::object();
    q["run"] = inv.params["album_run"];
    auto n = runParam(q);
    if (!n.ok()) return R::fail("studio.usage.run", "--album-run must be an album run number from 1");
    auto recs = composer::albumRunRecords(inv.service, *sv.value().sessions, *sv.value().log, n.value());
    if (!recs.ok()) return R(recs.error());
    Json j = composer::albumLoopView(recs.value());
    j["run"] = n.value();
    const auto album = ws::albumRecord(inv.service);  // MG-3038: only when the workspace has an album
    if (!album.ok()) return R(album.error());
    if (album.value()) j["album_id"] = Json(album.value()->albumId);
    return j;
}

R cmdAutoStop(Invocation& inv) {
    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    auto n = runParam(inv.params);
    if (!n.ok()) return R(n.error());
    auto sid = sessionOfRun(inv, *sv.value().sessions, n.value());
    if (!sid.ok()) return R(sid.error());
    auto v = sv.value().sessions->load(sid.value());
    if (!v.ok()) return R(v.error());
    if (v.value().record.status == ws::SessionStatus::Active || v.value().record.status == ws::SessionStatus::Paused) {
        if (auto c = sv.value().sessions->cancel(sid.value(), orch::TaskActor::user(), "studio auto stop"); !c.ok()) return R(c.error());
    }
    Json j = Json::object();
    j["run"] = n.value();
    j["stopped"] = true;
    j["outcome"] = "stopped";
    return j;
}

// ---------------- auto revise (MG-2720) ----------------
// The product entry point of the MG-682 bounded revision loop: one arm (located repair or resample) at a fixed number of
// evaluation rounds against one located constraint, offline, on a new draft branch auto/revise-N with one version.
// Every check runs before anything is written; nothing promotes and no provider is contacted. MG-4158: the loop starts
// from main's current version (its edits, numbers, locks, settings and constraints), which must hold the given plan; the
// draft branch starts at that version and keeps its plan state.
constexpr const char* kRevisePrefix = "auto/revise-";

Result<int> lastReviseNumber(Invocation& inv) {
    auto b = inv.service.branches();
    if (!b.ok()) return Result<int>(b.error());
    int last = 0;
    for (const auto& r : b.value())
        if (r.name.rfind(kRevisePrefix, 0) == 0) {
            const std::string tail = r.name.substr(std::string(kRevisePrefix).size());
            if (!tail.empty() && tail.size() < 7 && std::all_of(tail.begin(), tail.end(), [](char c) { return c >= '0' && c <= '9'; }))
                last = std::max(last, std::stoi(tail));
        }
    return last;
}

// revision.* codes of the core arm, passed through as validation refusals (exit 5).
Error reviseValidation(const Error& e) {
    std::string tail = e.code.rfind("revision.", 0) == 0 ? e.code.substr(9) : e.code;
    return Error{"studio.validation.revision_" + tail, e.message};
}

R cmdAutoRevise(Invocation& inv) {
    const Json& p = inv.params;
    // ---- flags (exit 2) ----
    const std::string armName = strParam(p, "arm");
    if (armName != "located-repair" && armName != "resample")
        return R::fail("studio.usage.arm", "--arm must be located-repair or resample");
    const orch::RevisionArm arm = armName == "resample" ? orch::RevisionArm::Resample : orch::RevisionArm::LocatedRepair;
    if (!p.contains("plan") || !p.contains("constraint"))
        return R::fail("studio.usage.constraint", "give the plan (--plan FILE) and the located constraint (--constraint FILE)");
    auto rounds = intParam(p, "rounds", 4, 1, orch::kMaxArmRounds, "--rounds must be a whole number from 1 to 8 (default 4)");
    if (!rounds.ok()) return R(rounds.error());
    auto seedBase = intParam(p, "seed_base", 1000, 0, 1000000000, "--seed-base must be a whole number from 0 to 1000000000 (default 1000)");
    if (!seedBase.ok()) return R(seedBase.error());
    auto keyRecheck = keyRecheckParam(p);  // MG-4237
    if (!keyRecheck.ok()) return R(keyRecheck.error());
    // ---- files (exit 3) ----
    auto planText = readInput(strParam(p, "plan"), "plan");
    if (!planText.ok()) return R(planText.error());
    auto constraintText = readInput(strParam(p, "constraint"), "constraint");
    if (!constraintText.ok()) return R(constraintText.error());
    std::optional<std::string> briefText;
    if (p.contains("brief")) {
        auto t = readInput(strParam(p, "brief"), "brief");
        if (!t.ok()) return R(t.error());
        briefText = t.value();
    }
    // ---- parse (exit 4) ----
    const mgl::ParseResult parsed = mgl::parseText(planText.value());
    if (!parsed.ok()) {
        std::string first = parsed.diagnostics.empty() ? std::string("unknown") : parsed.diagnostics.front().code;
        return R::fail("studio.parse.plan", "the plan is not valid MGL: " + first);
    }
    auto cj = Json::parse(constraintText.value());
    if (!cj.ok()) return R::fail("studio.parse.constraint", "the constraint is not valid JSON: " + cj.error().message);
    auto constraint = orch::locatedConstraintFromJson(cj.value());
    if (!constraint.ok()) return R::fail("studio.parse.constraint", constraint.error().message);
    orch::ArmOptions options;
    options.keyRecheck = keyRecheck.value();
    options.rounds = static_cast<int>(rounds.value());
    options.seedBase = static_cast<std::uint64_t>(seedBase.value());
    if (briefText) {
        auto b = analysis::adherenceTargetsFromText(*briefText);
        if (!b.ok()) return R::fail("studio.parse.brief", "the brief is not a brief targets file: " + b.error().code + " " + b.error().message);
        options.brief = b.value();
    }
    // ---- the host's store (exit 7) before the run ----
    if (!inv.store || !inv.ids) return R::fail("studio.host.no_persistent_store", "the auto commands need a persistent project");
    // ---- the arm (exit 5 for a constraint that does not fit, a plan that does not realise) ----
    // ---- MG-4158: the start is main's current version, which must hold this plan (exit 5, nothing written) ----
    auto onMain = inv.service.snapshot("main");
    if (!onMain.ok()) return R(onMain.error());
    const ws::RevisionEnvelope& current = onMain.value().envelope;
    if (current.planState == ws::PlanState::None || !current.plan)
        return R::fail("studio.validation.revision_no_plan",
                       "the song on main has no plan (a classic song or an imported MIDI file); auto revise revises a song made from a plan; nothing was written");
    if (mgl::dumpCanonical(*current.plan) != mgl::dumpCanonical(*parsed.document))
        return R::fail("studio.validation.revision_plan_mismatch",
                       "--plan is not the plan of the song on main (" + onMain.value().revision.id.str() +
                           "); give the plan the song was made from, or apply the plan first; nothing was written");
    const mgl::Project start{*current.plan, current.score};
    auto last = lastReviseNumber(inv);
    if (!last.ok()) return R(last.error());
    const int n = last.value() + 1;
    auto rec = orch::runArm(arm, "auto revise " + std::to_string(n), start, constraint.value(), options);
    if (!rec.ok()) return R(reviseValidation(rec.error()));
    if (!rec.value().best) return R::fail("studio.internal", "the arm returned no song");
    for (const auto& rd : rec.value().rounds)  // MG-4237: told to the person on standard error, never recorded or answered
        if (!rd.hint.empty()) keyHint(inv, "round " + std::to_string(rd.index) + ": " + rd.hint);
    const Json recordJson = rec.value().json();
    const std::string recordSha = sha256Hex(recordJson.dump());
    // The draft keeps the start's constraints and plan state: a plan that a hand edit detached stays detached, with its reason.
    auto env = ws::envelopeFromProject(*rec.value().best, current.constraints);
    if (!env.ok()) return R(env.error());
    if (current.planState == ws::PlanState::Detached) {
        env.value().planState = ws::PlanState::Detached;
        env.value().detachReason = current.detachReason;
        if (auto v = ws::validateEnvelope(env.value()); !v.ok()) return R(v.error());
    }
    // ---- writes: the draft branch (at the start's version, even if main moved meanwhile) and its one version ----
    const std::string branch = kRevisePrefix + std::to_string(n);
    const std::string startRevision = onMain.value().revision.id.str();
    auto b = inv.service.createBranch(branch, ws::BranchKind::Draft, startRevision, ws::Actor::user());
    if (!b.ok()) return R(b.error());
    auto head = inv.service.snapshot(branch);
    if (!head.ok()) return R(head.error());
    ws::ChangeRequest req;
    req.branch = branch;
    req.baseToken = head.value().token.str();
    req.proposed = std::move(env).take();
    req.kind = ws::ChangeKind::AgentPatch;
    req.reason = "auto revise " + std::to_string(n) + " " + rec.value().arm + " record sha256 " + recordSha;
    std::string revision;
    auto committed = inv.service.commit(req, ws::Actor::agent("auto_revise"));
    if (committed.ok()) revision = committed.value().revision.str();
    else if (committed.error().code == "ws.service.noop") revision = head.value().revision.id.str();
    else return R(committed.error());

    const orch::ArmRecord& r = rec.value();
    Json out = Json::object();
    out["run"] = Json(n);
    out["arm"] = Json(r.arm);
    out["branch"] = Json(branch);
    out["revision"] = Json(revision);
    out["start_revision"] = Json(startRevision);
    out["budget"] = Json(r.budget);
    out["evaluations"] = Json(r.evaluations);
    out["initial_distance"] = Json(r.initialDistance);
    out["final_distance"] = Json(r.finalDistance);
    out["satisfied"] = Json(r.satisfied);
    out["improved"] = Json(r.finalDistance < r.initialDistance);
    out["cost_micros"] = Json(0);
    out["record"] = recordJson;
    out["record_sha256"] = Json(recordSha);
    return out;
}

// ---------------- auto album (MG-768) ----------------

// MG-1235: `auto album --arm shared-bible|independent`, the two experiment arms beside the album loop. Every song is the
// brief's own plan, so nothing is sent; nothing is written to the project.
bool isBibleArm(const Json& p) { return p["arm"].asString() == "shared-bible" || p["arm"].asString() == "independent"; }

class BriefPlanProvider : public ai::ModelProvider {  // answers nothing, so the arm takes the brief's plan
public:
    std::string name() const override { return "offline-brief"; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override { return ai::offlineCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        return r;
    }
};

R runBibleArm(const Invocation& inv, const composer::AlbumRunOptions& brief) {
    album::BibleArmOptions o;
    for (std::size_t i = 0; i < brief.album.tracks.size(); ++i) o.songs.push_back({brief.album.tracks[i].id, brief.trackPlans[i]});
    if (inv.params["arm"].asString() == "shared-bible") o.bible = brief.album.bible;
    o.seed = inv.seed.value_or(1);
    o.model = "offline";
    BriefPlanProvider provider;
    auto run = album::realiseBibleArm(o, provider);
    if (!run.ok()) return R::fail("studio.validation." + run.error().code, run.error().message);
    Json j = run.value().toJson();
    j["provider"] = "offline";
    return j;
}

R cmdAutoAlbum(Invocation& inv) {
    const Json& p = inv.params;
    // flags (exit 2), files and JSON (3/4), provider (7), budget (9); nothing is written before the album loop starts.
    if (p.contains("arm")) {
        if (!isBibleArm(p) && p["arm"].asString() != "loop")
            return R::fail("studio.usage.arm", "--arm must be loop, shared-bible or independent");
        if (isBibleArm(p))
            for (const char* k : {"scripts", "budget", "stop", "passes", "album_patience", "guard"})
                if (p.contains(k)) return R::fail("studio.usage.arm", "only the album loop (--arm loop) takes --" + std::string(k == std::string("album_patience") ? "album-patience" : k));
    }
    auto passes = intParam(p, "passes", 3, 1, 10, "--passes must be a whole number from 1 to 10");
    if (!passes.ok()) return R(passes.error());
    auto patience = intParam(p, "album_patience", 1, 1, 10, "--album-patience must be a whole number from 1 to 10");
    if (!patience.ok()) return R(patience.error());
    // MG-1235: the bible arms send nothing, so they need no provider name; a given name is still checked below.
    const std::string provider = isBibleArm(p) && !p.contains("provider") ? "offline" : strParam(p, "provider");
    if (provider != "offline")
        if (auto no = refusedAsPrivate(inv)) return R(*no);  // MG-4338
    auto budgetJson = jsonText(p, "budget", "budget");
    if (!budgetJson.ok()) return R(budgetJson.error());
    auto stopJson = jsonText(p, "stop", "stop");
    if (!stopJson.ok()) return R(stopJson.error());
    auto briefText = readInput(strParam(p, "album_brief"), "album_brief");
    if (!briefText.ok()) return R(briefText.error());
    auto briefJson = Json::parse(briefText.value());
    if (!briefJson.ok()) return R::fail("studio.parse.album_brief", "the album brief is not valid JSON: " + briefJson.error().message);
    auto opts = composer::albumRunOptionsFromBrief(briefJson.value());
    if (!opts.ok()) return R::fail("studio.parse.album_brief", opts.error().message);
    composer::AlbumRunOptions o = opts.value();
    if (p.contains("scripts")) {
        auto t = readInput(strParam(p, "scripts"), "scripts");
        if (!t.ok()) return R(t.error());
        auto j = Json::parse(t.value());
        if (!j.ok()) return R::fail("studio.parse.scripts", "the album scripts file is not valid JSON: " + j.error().message);
        auto m = composer::albumScriptsFromJson(j.value());
        if (!m.ok()) return R::fail("studio.parse.scripts", m.error().message);
        o.mockScripts = m.value();
    }
    if (provider != "offline" && provider != "mock")
        return R::fail("orch.auto.provider_refused", "provider '" + provider + "' is refused: the auto group runs offline or on the mock only; nothing was sent or written");
    if ((provider == "mock") != p.contains("scripts"))
        return R::fail("studio.usage.provider", "--provider mock goes with --scripts, --provider offline without");
    if (isBibleArm(p)) return runBibleArm(inv, o);
    auto budget = budgetFrom(budgetJson.value());
    if (!budget.ok()) return R(budget.error());
    const Json& bj = budgetJson.value();
    if (bj.contains("evaluations")) o.budget.evaluations = budget.value().evaluations;
    if (bj.contains("requests")) o.budget.requests = budget.value().requests;
    if (bj.contains("seconds")) o.budget.seconds = budget.value().seconds;
    auto rules = stopFrom(stopJson.value());
    if (!rules.ok()) return R(rules.error());
    o.stop = rules.value();
    o.provider = provider;
    o.maxAlbumPasses = static_cast<int>(passes.value());
    o.albumPatience = static_cast<int>(patience.value());
    o.seed = inv.seed.value_or(1);
    if (p.contains("guard")) {  // chore C57 (E32): absent = the guard runs, as before the switch
        const std::string g = strParam(p, "guard");
        if (g != "on" && g != "off") return R::fail("studio.usage.guard", "--guard must be on or off");
        o.duplicateGuard = g == "on";
    }
    o.guardPadBass = p["guard_pad_bass"].asBool(true);  // MG-1544: every track is a new song
    auto keyRecheck = keyRecheckParam(p);  // MG-4237: before anything is written
    if (!keyRecheck.ok()) return R(keyRecheck.error());
    o.keyRecheck = keyRecheck.value();
    if (auto v = composer::validateAlbumRunOptions(o); !v.ok()) return R(v.error());
    if (auto v = composer::checkTrackPlans(o); !v.ok()) return R(v.error());  // MG-4262

    auto sv = services(inv);
    if (!sv.ok()) return R(sv.error());
    Services& S = sv.value();
    std::function<ws::UtcTime()> clock = inv.now;
    orch::DecisionLog trackLog(*inv.store, *inv.ids, clock ? orch::DecisionLog::Clock(clock) : orch::DecisionLog::Clock());
    const std::string mainBefore = inv.service.snapshot("main").ok() ? inv.service.snapshot("main").value().token.str() : std::string();
    composer::AutonomousAlbum album(inv.service, *S.sessions, *S.autonomy, *S.loop, S.log.get(), &trackLog);
    auto run = album.run(o);
    if (!run.ok()) return R(run.error());
    for (const auto& h : run.value().keyHints) keyHint(inv, h);  // MG-4237: standard error only, never recorded or answered
    for (auto& note : run.value().notes()) inv.warnings.push_back(std::move(note));  // MG-4262
    Json j = run.value().resultJson();  // MG-3016: each repair names its fault and the album score before and after
    j["provider"] = provider;
    if (run.value().album)  // MG-4154: song values the album cannot hold were not stored; said once per track, never silently
        for (const auto& n : run.value().album->notes) inv.warnings.push_back(n);
    const std::string mainAfter = inv.service.snapshot("main").ok() ? inv.service.snapshot("main").value().token.str() : std::string();
    j["main_unchanged"] = mainBefore == mainAfter;
    return j;
}

const char* kAlbumParams = R"js({"type": "object", "additionalProperties": false, "required": ["album_brief"], "properties": {
    "album_brief": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "mg.auto.album_brief/1 file: the mg.album/1 album with tracks, one MGL plan per track, locked tracks"},
    "scripts": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "mg.auto.album_scripts/1 file: mock scripts per track for repairs (provider mock)"},
    "provider": {"type": "string", "minLength": 1, "maxLength": 64, "description": "offline or mock; any other name is refused (exit 7)"},
    "budget": {"type": "string", "minLength": 2, "maxLength": 4096, "description": "inline JSON {evaluations, requests, seconds, cost_micros} for the whole album; cost_micros must be 0"},
    "stop": {"type": "string", "minLength": 2, "maxLength": 4096, "description": "inline JSON {patience, margin, max_iterations} of each track loop"},
    "passes": {"type": "integer", "description": "album repair passes 1..10 (default 3)"},
    "guard_pad_bass": {"type": "boolean", "description": "MG-1544: repair a stuck pad or bass line of each track; stored with it (default true, --guard-pad-bass false turns it off)"},
    "album_patience": {"type": "integer", "description": "passes without album improvement before stopping, 1..10 (default 1)"},
    "guard": {"type": "string", "enum": ["off", "on"], "description": "the MG-746 near-duplicate guard in the album loop: on checks and repairs duplicates, off skips it; absent = on (recorded only when given)"},
    "arm": {"type": "string", "enum": ["loop", "shared-bible", "independent"], "description": "MG-1235 experiment arm: loop (default) runs the album loop; shared-bible and independent realise each song of the brief alone, with or without the album bible, write nothing and take no loop option"},
    "key_recheck": {"type": "string", "description": "MG-4237: scale-share-v2 or estimate-v1 (the default when absent; any other value is exit 2 studio.usage.key_recheck): the key rule of every track loop re-check, as studio auto run --key-recheck"}}})js";

const char* kAlbumOutput = R"js({"type": "object", "required": ["schema"], "description": "the album loop returns outcome, passes, track_runs, track_branches, budget_split, checks, held, repairs, branch, final_revision, run, log_run, evaluations, provider_requests and cost_micros; --arm shared-bible or independent returns arm, bible_id (text, or null) and songs", "properties": {
    "schema": {"type": "string", "enum": ["mg.auto.album_run/1", "mg.album_bible_arm/1"]},
    "arm": {"type": "string", "enum": ["shared_bible", "no_bible"], "description": "MG-1235: only with --arm shared-bible or independent, with bible_id and songs instead of the loop's fields"},
    "songs": {"type": "array", "items": {"type": "object"}, "description": "per song: track, bible_id, request_hash, song_sha256, applied (key, tempo), key, tempos"},
    "outcome": {"type": "string"}, "passes": {"type": "integer", "minimum": 0},
    "track_runs": {"type": "array", "items": {"type": "integer"}}, "track_branches": {"type": "array", "items": {"type": "string"}},
    "missing_tracks": {"type": "array", "items": {"type": "object"}, "description": "when a track got no song: track, title and code (why); track_branches has an empty text there, and the saved album has the track without a song"},
    "track_warnings": {"type": "array", "items": {"type": "object"}, "description": "when the compiler warned about a song: track, warnings, and engine_swaps when another engine wrote a part or it is silent"},
    "budget_split": {"type": "array", "items": {"type": "object"}}, "checks": {"type": "array", "items": {"type": "object"}},
    "held": {"type": "array", "items": {"type": "string"}}, "repairs": {"type": "array", "items": {"type": "object"}, "description": "per repair: pass, track, code and name of the fault, accepted, reason, branch, score_before (satisfied album checks, faults left); when a new song was tried also score_after, score_difference (after minus before) and kept (before or after)"}, "branch": {"type": "string"}, "final_revision": {"type": "string"},
    "run": {"type": "integer", "minimum": 1, "description": "MG-1137: album run number, the N of auto-album/run-N (`auto log --album-run N`)"},
    "log_run": {"type": "integer", "minimum": 0, "description": "decision-log index inside the album session, not a run number"}, "evaluations": {"type": "integer", "minimum": 0},
    "provider_requests": {"type": "integer", "minimum": 0}, "cost_micros": {"type": "integer", "minimum": 0, "maximum": 0},
    "provider": {"type": "string"}, "main_unchanged": {"type": "boolean"}, "guard": {"type": "string", "enum": ["off", "on"]},
    "album": {"type": "object", "required": ["revision", "number"], "description": "MG-1111: the album revision the run stored (the brief's album, each track naming its track branch); album commands read it as the head", "properties": {
        "revision": {"type": "string"}, "number": {"type": "integer", "minimum": 1},
        "notes": {"type": "array", "items": {"type": "string"}, "description": "MG-4154: one line per track whose song values the album cannot hold (not stored; lists read them from the song); only when there is one"}}}}})js";

// ---------------- catalog ----------------

const char* kRunParams = R"js({"type": "object", "additionalProperties": false, "properties": {
    "provider": {"type": "string", "minLength": 1, "maxLength": 64, "description": "offline or mock; any other name is refused (exit 7)"},
    "plan": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "frozen MGL plan file (exactly one of plan and mock_script)"},
    "mock_script": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "mg.auto.mock_script/1 file (provider mock)"},
    "brief": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "brief targets file; default the plan's own declarations"},
    "budget": {"type": "string", "minLength": 2, "maxLength": 4096, "description": "inline JSON {evaluations, requests, seconds, cost_micros}; cost_micros must be 0"},
    "stop": {"type": "string", "minLength": 2, "maxLength": 4096, "description": "inline JSON {patience, margin, max_iterations, repeat_fail (MG-1958: 2..64, off unless set), fixed_point, revision_cap (1..max_iterations), fresh_samples (MG-2715: off unless set; fresh samples spend the rest of the --budget evaluations)}"},
    "arm": {"type": "string", "enum": ["loop", "best-of-n", "single", "resample", "greedy"]},
    "n": {"type": "integer", "description": "best-of-n size 1..64 (default 8)"},
    "guard_pad_bass": {"type": "boolean", "description": "MG-1544: repair a stuck pad or bass line of the song; stored with it (default true for a new run, --guard-pad-bass false turns it off; a continued run keeps the setting of its song)"},
    "continue_run": {"type": "integer", "description": "run again on the session of run N (refused after the person's stop)"},
    "novelty_guard": {"type": "string", "description": "MG-1256: on or off (else exit 2 studio.usage.novelty_guard); on breaks ties between equally satisfying candidates by development.novelty_ratio; when given the result adds novelty_guard, archive and selection_decided_by_novelty"},
    "key_recheck": {"type": "string", "description": "MG-4237: scale-share-v2 or estimate-v1 (the default when absent; any other value is exit 2 studio.usage.key_recheck). scale-share-v2 keeps a repair, with a warning and a key_check in its re-check step, when only the key estimate left the asked key: the declared key is unchanged (or the asked key) and the share of note time inside the asked scale did not fall. estimate-v1 is the old rule (any flipped estimate breaks brief.key)"}}})js";

const char* kRunOutput = R"js({"type": "object", "description": "final_revision (string, null when nothing was realised) and state_check (object, null when the run did not complete) are always present besides the typed fields", "required": ["run", "arm", "provider", "outcome", "branch", "iterations",
    "evaluations", "provider_requests", "cost_micros", "log_run"], "properties": {
    "run": {"type": "integer", "minimum": 1}, "arm": {"type": "string"}, "provider": {"type": "string", "enum": ["offline", "mock"]},
    "outcome": {"type": "string"}, "branch": {"type": "string"},
    "iterations": {"type": "integer", "minimum": 0}, "evaluations": {"type": "integer", "minimum": 0},
    "provider_requests": {"type": "integer", "minimum": 0}, "cost_micros": {"type": "integer", "minimum": 0, "maximum": 0},
    "log_run": {"type": "integer", "minimum": 0}, "main_unchanged": {"type": "boolean"},
    "counts": {"type": "object", "description": "MG-1958: brief (SHA-256 of the brief, plan or mock-script file), refused, limit_stop, repeat_fail_stop, repeat_fail (null when off)"},
    "candidates": {"type": "array", "items": {"type": "object"}}, "stopped_by_person": {"type": "boolean"},
    "engine_swaps": {"type": "array", "items": {"type": "object"}, "description": "when another engine wrote a part of the final song, or a part is silent: track, section, asked, played, silent, code, reason, message"},
    "novelty_guard": {"type": "string", "enum": ["off", "on"]}, "selection_decided_by_novelty": {"type": "boolean"},
    "archive": {"type": "array", "description": "MG-1256 rows: revision, satisfied, hard_total, chebyshev, novelty (development.novelty_ratio, null when unknown), novelty_decided", "items": {"type": "object"}}}})js";

const char* kReviseParams = R"js({"type": "object", "additionalProperties": false, "required": ["arm", "plan", "constraint"], "properties": {
    "arm": {"type": "string", "enum": ["located-repair", "resample"], "description": "MG-682 arm: located repair re-realises the located track in the located bars, resample the whole plan"},
    "plan": {"type": "string", "description": "MGL plan file"},
    "constraint": {"type": "string", "description": "located constraint JSON file: track, from_bar, to_bar, kind (max_pitch, min_pitch, note_count), bound or lo and hi"},
    "rounds": {"type": "integer", "minimum": 1, "maximum": 8, "description": "evaluation rounds, the matched budget (default 4)"},
    "seed_base": {"type": "integer", "minimum": 0, "description": "round r uses seed_base + r (default 1000; the initial realisation uses seed 1)"},
    "brief": {"type": "string", "description": "brief targets file; every round is re-checked against it and a round that breaks it is refused"},
    "key_recheck": {"type": "string", "description": "MG-4237: scale-share-v2 or estimate-v1 (the default when absent; any other value is exit 2 studio.usage.key_recheck): the key rule of the brief re-check of each round; scale-share-v2 adds key_check and warnings to a round whose estimate left the asked key"}}})js";
const char* kReviseOutput = R"js({"type": "object", "required": ["run", "arm", "branch", "revision", "budget", "evaluations", "initial_distance", "final_distance", "satisfied", "improved", "cost_micros", "record", "record_sha256", "start_revision"], "properties": {
    "run": {"type": "integer", "minimum": 1, "description": "the N of the draft branch auto/revise-N"},
    "arm": {"type": "string", "enum": ["located_repair", "resample"]},
    "branch": {"type": "string"}, "revision": {"type": "string", "description": "the one version on the branch: the best accepted song, or the start when no round was accepted"},
    "start_revision": {"type": "string", "description": "MG-4158: the version of main the run started from and the draft branch starts at"},
    "budget": {"type": "integer"}, "evaluations": {"type": "integer"},
    "initial_distance": {"type": "integer"}, "final_distance": {"type": "integer"}, "satisfied": {"type": "boolean"},
    "improved": {"type": "boolean"}, "cost_micros": {"type": "integer", "enum": [0]},
    "record": {"type": "object", "description": "the midigenesis.r6.revision_arm.v1 record (rounds, seeds, distances, refusals, span hashes, curve)"},
    "record_sha256": {"type": "string", "description": "sha256 of the record JSON, also named in the version's reason"}}})js";
const char* kRunOnlyParams = R"js({"type": "object", "additionalProperties": false, "required": ["run"], "properties": {
    "run": {"type": "integer", "description": "run number (branch auto/run-N)"}}})js";

const char* kAlbumStatusParams = R"js({"type": "object", "additionalProperties": false, "required": ["album_run"], "properties": {
    "album_run": {"type": "integer", "description": "album run number (branch auto-album/run-N)"}}})js";

const char* kLogParams = R"js({"type": "object", "additionalProperties": false, "description": "give exactly one of run and album_run (else exit 2 studio.usage.run)", "properties": {
    "run": {"type": "integer", "description": "run number (branch auto/run-N)"},
    "album_run": {"type": "integer", "description": "MG-1137: album run number (branch auto-album/run-N, the run of `auto album`); not with run or the trace options"},
    "trace": {"type": "boolean", "description": "add the E29 trace (mg.auto_trace/1) of the run"},
    "trace_budget": {"type": "integer", "minimum": 1, "maximum": 64, "description": "evaluations of the best-so-far trace (default 12); needs --trace"},
    "census_runs": {"type": "string", "minLength": 1, "maxLength": 512, "description": "comma-separated other runs of the same brief for the seed-sensitivity census; needs --trace"}}})js";

const std::vector<std::string>& runOutcomes() {
    static const std::vector<std::string> o = {"satisfied",       "patience",           "max_iterations",   "budget_requests", "budget_seconds",
                                               "budget_cost",     "budget_evaluations", "cancelled",        "plan_faults_only", "plan_refused",
                                               "plan_malformed",  "no_candidate",       "not_admitted",     "repeat_fail",
                                               // MG-2715: the opt-in rules, and "<repair rule>+<fresh end>" after a fresh-samples phase
                                               "fixed_point", "revision_cap", "fixed_point+budget_evaluations", "fixed_point+satisfied",
                                               "revision_cap+budget_evaluations", "revision_cap+satisfied", "patience+budget_evaluations",
                                               "patience+satisfied", "fixed_point+budget_seconds", "fixed_point+cancelled",
                                               "revision_cap+budget_seconds", "revision_cap+cancelled", "patience+budget_seconds",
                                               "patience+cancelled"};
    return o;
}

CommandRow row(std::string name, std::string summary, bool writes, std::vector<int> exits, Handler h, const char* params, const char* output,
               std::vector<std::string> outcomes, std::string effect, std::vector<CatalogExample> examples) {
    CommandRow r{std::move(name), std::move(summary), writes ? std::function<bool(const Json&)>([](const Json&) { return true; }) : nullptr, true,
                 std::move(exits), std::move(h)};
    r.catalog.params = schemaOf(params);
    r.catalog.output = schemaOf(output);
    r.catalog.outcomes = std::move(outcomes);
    r.catalog.sideEffect = std::move(effect);
    r.catalog.examples = std::move(examples);
    return r;
}

}  // namespace

void addAutoCommands(Registry& r) {
    r.add(row("auto run", "autonomous loop run on a new draft branch auto/run-N (offline or mock only; verdict in result.outcome)", true,
              {0, 1, 2, 3, 4, 5, 7, 9}, cmdAutoRun, kRunParams, kRunOutput, runOutcomes(), "write",
              {{{"studio", "auto", "run", "--project", "{project}", "--provider", "offline", "--plan", "{song}", "--arm", "loop", "--seed", "1", "--json"},
                0, "run the check-repair-select loop on the frozen plan offline"},
               {{"studio", "auto", "run", "--project", "{project}", "--provider", "claude", "--plan", "{song}", "--json"}, 7,
                "any provider but offline and mock is refused before anything is written"}}));
    CommandRow album = row("auto album", "autonomous album run on draft branches auto-album/run-N (offline or mock only; verdict in result.outcome)", true,
              {0, 1, 2, 3, 4, 5, 7, 9}, cmdAutoAlbum, kAlbumParams, kAlbumOutput,
              {"satisfied", "tracks_missing", "patience", "max_album_passes", "budget_requests", "budget_seconds", "budget_cost", "budget_evaluations", "cancelled",
               "no_tracks"},
              "write",
              {{{"studio", "auto", "album", "--project", "{project}", "--album-brief", "{song}", "--provider", "offline", "--seed", "1", "--json"},
                4, "the album brief must be an mg.auto.album_brief/1 JSON file (a song file is refused before anything is written)"},
               {{"studio", "auto", "album", "--project", "{project}", "--provider", "offline", "--json"}, 2,
                "without --album-brief the command is refused"},
               {{"studio", "auto", "album", "--project", "{project}", "--album-brief", "{song}", "--provider", "offline", "--seed", "1", "--guard", "off", "--json"},
                4, "--guard off skips the MG-746 duplicate guard in the album loop (the brief is still checked first)"},
               {{"studio", "auto", "album", "--project", "{project}", "--album-brief", "{song}", "--provider", "offline", "--guard", "maybe", "--json"},
                2, "--guard takes on or off only"},
               {{"studio", "auto", "album", "--project", "{project}", "--album-brief", "{song}", "--arm", "shared-bible", "--guard", "on", "--json"},
                2, "the two bible arms take no option of the album loop"}});
    album.writes = [](const Json& p) { return !isBibleArm(p); };
    r.add(std::move(album));
    r.add(row("auto status", "outcome, counters, branch and state check of autonomous run N", false, {0, 1, 2, 3, 4, 5, 7}, cmdAutoStatus,
              kRunOnlyParams, kRunOutput, runOutcomes(), "read",
              {{{"studio", "auto", "status", "--project", "{project}", "--run", "1", "--json"}, 5, "an unknown run number is refused"}}));
    r.add(row("auto log", "decision records of autonomous run N (--album-run N: album run N) with the hash-chain check (--trace: the E29 trace, anytime AUC and stop rule)", false,
              {0, 1, 2, 3, 4, 5, 7}, cmdAutoLog, kLogParams,
              R"js({"type": "object", "required": ["run", "records", "chain"], "properties": {"run": {"type": "integer"}, "album_run": {"type": "boolean", "description": "MG-1137: true when --album-run selected the run (absent for song runs)"},
                  "records": {"type": "array", "items": {"type": "object"}}, "chain": {"type": "object", "description": "first_bad (always present): the first bad position, null when intact", "required": ["intact", "checked"],
                  "properties": {"intact": {"type": "boolean"}, "checked": {"type": "integer"}}},
                  "trace": {"type": "object", "description": "with --trace (mg.auto_trace/1): evaluations, best-so-far trace with share and stop_rule_fired, anytime_auc, first_full, stop_at, by_construction"},
                  "census": {"type": "object", "description": "with --census-runs: runs with their by_construction or contrast label against this run, distinct_shares, seed_sensitive"}}})js",
              {}, "read",
              {{{"studio", "auto", "log", "--project", "{project}", "--run", "1", "--json"}, 5, "an unknown run number is refused"},
               {{"studio", "auto", "log", "--project", "{project}", "--run", "1", "--trace", "--json"}, 5,
                "the trace of an unknown run number is refused"},
               {{"studio", "auto", "log", "--project", "{project}", "--album-run", "1", "--json"}, 5,
                "an unknown album run number is refused (album runs are on auto-album/run-N)"},
               {{"studio", "auto", "log", "--project", "{project}", "--run", "1", "--album-run", "1", "--json"}, 2,
                "--run and --album-run together are refused"}}));
    r.add(row("auto curve", "anytime-quality points of autonomous run N", false, {0, 1, 2, 3, 4, 5, 7}, cmdAutoCurve, kRunOnlyParams,
              R"js({"type": "object", "required": ["run", "points"], "properties": {"run": {"type": "integer"}, "points": {"type": "array", "items": {"type": "object"}}}})js",
              {}, "read", {{{"studio", "auto", "curve", "--project", "{project}", "--run", "1", "--json"}, 5, "an unknown run number is refused"}}));
    r.add(row("auto faults", "fault counts per taxonomy code (mg-763) of autonomous run N", false, {0, 1, 2, 3, 4, 5, 7}, cmdAutoFaults, kRunOnlyParams,
              R"js({"type": "object", "required": ["run", "taxonomy_version", "counts", "total"], "properties": {"run": {"type": "integer"},
                  "taxonomy_version": {"type": "string"}, "counts": {"type": "object"}, "total": {"type": "integer", "minimum": 0}}})js",
              {}, "read", {{{"studio", "auto", "faults", "--project", "{project}", "--run", "1", "--json"}, 5, "an unknown run number is refused"}}));
    r.add(row("auto album-status", "MG-1596: anytime curve, decision log and fault counts of autonomous album run N (the studio album loop panel's view)", false,
              {0, 1, 2, 3, 4, 5, 7}, cmdAutoAlbumStatus, kAlbumStatusParams,
              R"js({"type": "object", "required": ["run", "curve", "decisions", "faults", "outcome"], "properties": {"run": {"type": "integer"},
                  "curve": {"type": "array", "items": {"type": "object"}}, "decisions": {"type": "array", "items": {"type": "object"}},
                  "faults": {"type": "object"}, "outcome": {"type": "string"},
                  "missing_tracks": {"type": "array", "items": {"type": "object"}, "description": "when a track got no song: track, title and code (why), as the run said it"},
                  "track_warnings": {"type": "array", "items": {"type": "object"}, "description": "when the compiler warned about a song: track, warnings, and engine_swaps when another engine wrote a part or it is silent, as the run said it"},
                  "album_id": {"type": "string", "description": "MG-3038: the id of the workspace's album, when it has one"}}})js",
              {}, "read", {{{"studio", "auto", "album-status", "--project", "{project}", "--album-run", "1", "--json"}, 5, "an unknown album run number is refused"}}));
    r.add(row("auto revise", "MG-2720: the MG-682 bounded revision loop (located repair or resample, matched rounds) against one located constraint on a new draft branch auto/revise-N (offline only; never promotes)", true,
              {0, 1, 2, 3, 4, 5, 7}, cmdAutoRevise, kReviseParams, kReviseOutput, {}, "write",
              {{{"studio", "auto", "revise", "--project", "{project}", "--plan", "{song}", "--constraint", "{song}", "--arm", "located-repair", "--json"}, 4,
                "the constraint must be a located constraint JSON file (a song file is refused before anything is written)"},
               {{"studio", "auto", "revise", "--project", "{project}", "--plan", "{song}", "--arm", "best", "--json"}, 2,
                "--arm takes located-repair or resample only"}}));
    r.add(row("auto stop", "record the person's stop on autonomous run N (later runs on it are refused)", true, {0, 1, 2, 3, 4, 5, 7}, cmdAutoStop,
              kRunOnlyParams,
              R"js({"type": "object", "required": ["run", "stopped", "outcome"], "properties": {"run": {"type": "integer"},
                  "stopped": {"type": "boolean"}, "outcome": {"type": "string", "enum": ["stopped"]}}})js",
              {"stopped"}, "write", {{{"studio", "auto", "stop", "--project", "{project}", "--run", "1", "--json"}, 5, "an unknown run number is refused"}}));
}

}  // namespace mg::studio
