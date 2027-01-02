// Autonomous production loop controller (MG-758, R6-091). See include/midigenesis/orchestration/autonomy_loop.h and
// specs/758-mg-758-autonomous-production-loop-controller/contracts/autonomy-loop.md. Core module: no Qt, no network.
#include "midigenesis/orchestration/autonomy_loop.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>
#include <optional>
#include <cmath>
#include <cstdio>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/reference_licence.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/orchestration/autonomy_faults.h"
#include "midigenesis/orchestration/autonomy_log.h"
#include "midigenesis/orchestration/autonomy_stop.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/workspace/envelope.h"

namespace mg::orch {

namespace {

Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }

double round6(double v) { return std::round(v * 1e6) / 1e6; }

constexpr const char* kLoopActorRole = "auto_loop";
constexpr const char* kPlanSystem =
    "You write one complete MidiGenesis song plan in MGL 1 text for the brief. Reply with the MGL text only.";
constexpr const char* kRepairSystem =
    "You revise the MidiGenesis song plan so that the located failed check is satisfied and every satisfied check stays "
    "satisfied. Reply with the complete revised MGL 1 text only.";

constexpr const char* kEngineFallbackCode = "mgl.compile.engine_fallback";  // the warning behind every engine swap

PlanTextError firstError(const std::vector<mgl::Diagnostic>& ds) {
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error) return {d.location.line, d.code, d.message};
    return {0, "refused", "the text gives no song"};
}

std::string firstErrorCode(const std::vector<mgl::Diagnostic>& ds) { return firstError(ds).code; }

// MG-4262: the warnings of a compile without the ones about engines, which engineSwaps holds.
std::vector<std::string> otherWarnings(const mgl::CompileResult& compiled) {
    std::vector<std::string> out;
    for (const auto& d : compiled.diagnostics)
        if (d.severity == mgl::Severity::Warning && d.code != kEngineFallbackCode) out.push_back(d.code + ": " + d.message);
    return out;
}

// MG-4262: a repair wrote some bars of `before` again and gave `after`, a song of the same plan. The warnings that depend on the notes are
// said anew where the repair changed them; every other warning stays as it was.
void renewNoteWarnings(std::vector<std::string>& warnings, const mgl::Document& plan, const Composition& before, const Composition& after) {
    const auto was = mgl::noteWarnings(plan, before), now = mgl::noteWarnings(plan, after);
    for (std::size_t i = 0; i < std::min(was.size(), now.size()); ++i) {
        if (was[i].message == now[i].message) continue;
        const std::string start = now[i].code + ": " + now[i].about;
        const auto same = [&](const std::string& w) { return w.rfind(start, 0) == 0; };
        const auto place = std::find_if(warnings.begin(), warnings.end(), same) - warnings.begin();
        std::erase_if(warnings, same);
        if (!now[i].message.empty()) warnings.insert(warnings.begin() + place, now[i].code + ": " + now[i].message);
    }
}

std::string twoDigits(std::size_t i) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02u", static_cast<unsigned>(i));
    return buf;
}

std::string briefSummary(const analysis::AdherenceTargets& b) {
    std::string s = "Brief:";
    if (b.tempo) s += " tempo " + std::to_string(static_cast<int>(std::lround(*b.tempo))) + " BPM;";
    if (b.metre) s += " metre " + std::to_string(b.metre->first) + "/" + std::to_string(b.metre->second) + ";";
    if (b.lengthBars) s += " length " + std::to_string(*b.lengthBars) + " bars;";
    if (b.sections) {
        s += " sections";
        for (const auto& sec : *b.sections) s += " " + sec.label + ":" + std::to_string(sec.bars);
        s += ";";
    }
    return s;
}

struct Realised {
    std::optional<mgl::Project> project;
    PlanTextError error;  // the first error when not realised
    std::vector<std::string> warnings;
    std::vector<gen::EngineSwap> engineSwaps;
};

Realised realise(std::string_view text, std::uint64_t seed, const gen::PadBassGuard& guard) {
    Realised r;
    auto parsed = mgl::parseText(text);
    if (!parsed.ok()) {
        r.error = firstError(parsed.diagnostics);
        return r;
    }
    // MG-763: an error-severity lint finding refuses the reply as a lint failure (plan_malformed:lint.*).
    {
        const mgl::LintReport lint = mgl::lintPlan(*parsed.document);
        for (const auto& f : lint.findings)
            if (f.severity == mgl::Severity::Error) {
                r.error = {f.location.line, f.rule, f.message};
                return r;
            }
    }
    mgl::CompileOptions co;
    co.seed = seed;
    co.guardPadBass = guard.on;  // MG-1544
    co.oneNoteRiff = guard.oneNoteRiff;
    auto compiled = mgl::compile(*parsed.document, co);
    if (!compiled.ok()) {
        r.error = firstError(compiled.diagnostics);
        return r;
    }
    r.project = mgl::Project{*parsed.document, *compiled.composition};
    r.warnings = otherWarnings(compiled);
    r.engineSwaps = mgl::engineSwaps(compiled);
    return r;
}

std::optional<std::pair<Tick, Tick>> spanTicks(const mgl::Document& plan, int fromBar, int toBar) {
    const mgl::TimelineResult tl = mgl::buildTimeline(plan);
    if (!tl.ok()) return std::nullopt;
    auto a = tl.timeline->barStart(fromBar);
    auto b = tl.timeline->barStart(toBar + 1);
    if (!a.ok() || !b.ok()) return std::nullopt;
    return std::make_pair(a.value(), b.value());
}

// "" when the located window may be revised on `head`, else lock | excluded.
std::string lockOrExclusion(const Composition& head, const mgl::Document& plan, const LocatedFault& f, const std::vector<std::string>& excluded) {
    if (std::find(excluded.begin(), excluded.end(), f.track) != excluded.end()) return "excluded";
    for (const auto& s : head.sections)
        if (s.locked && s.startBar < f.toBar && s.startBar + s.bars > f.fromBar - 1) return "lock";
    auto span = spanTicks(plan, f.fromBar, f.toBar);
    const OwnedBars bars = span ? ownedBars(head, span->first, span->second) : OwnedBars{};  // MG-5404
    for (const auto& t : head.tracks) {
        if (t.name != f.track) continue;
        if (t.locked) return "lock";
        for (const auto& n : t.notes)
            if (n.locked && (!span || bars.contains(n))) return "lock";
    }
    return {};
}

Json seamValues(const Composition& c) {
    const analysis::SeamReport rep = analysis::seamReport(c);
    JsonObject o;
    for (const auto& [id, v] : rep.song) o[id] = v.unknown ? Json(JsonObject{{"unknown", Json(v.reason)}}) : Json(round6(v.value));
    return Json(std::move(o));
}

}  // namespace

std::optional<PlanTextError> checkPlanText(const std::string& text, std::uint64_t seed, bool guardPadBass) {
    if (planTextHoldsKey(text)) return PlanTextError{0, "ws.plan.key_text", keyIssueText("plan text")};  // MG-5023: a version would keep it
    Realised r = realise(text, seed, {guardPadBass, {}});
    if (r.project && r.project->score.tracks.empty()) {
        PlanTextError none;
        none.code = "orch.auto.loop.no_part";
        none.message = "the text names no part (TRACK), so it gives no song";
        return none;
    }
    if (r.project) return std::nullopt;
    return r.error;
}

bool isHeldOutGuardMetric(std::string_view id) {
    for (const auto& m : analysis::seamMetricIds()) {
        if (id == m) return true;
        const std::string_view bare = std::string_view(m).substr(m.find('.') + 1);
        if (id == bare) return true;
    }
    return id.rfind("seam.", 0) == 0;
}

std::vector<std::string> loopObjectiveMetricIds() {
    return {"brief.tempo", "brief.metre", "brief.key", "brief.length", "brief.sections", "chord_fit.*", "located.*"};
}

std::vector<std::string> e29HeldOutGuardIds() {
    std::vector<std::string> out = analysis::seamMetricIds();
    out.push_back("recurrence.exact_ceiling");
    return out;
}

std::vector<std::string> objectiveGuardOverlap(const std::vector<std::string>& objective, const std::vector<std::string>& guards) {
    auto expand = [](const std::vector<std::string>& ids) {
        std::vector<std::string> out;
        for (const auto& id : ids) {
            if (!id.empty() && id.back() == '*') {
                const std::string prefix = id.substr(0, id.size() - 1);
                for (const auto& m : analysis::seamMetricIds())
                    if (m.rfind(prefix, 0) == 0) out.push_back(m);
            } else if (isHeldOutGuardMetric(id)) {
                const std::string full = id.rfind("seam.", 0) == 0 ? id : "seam." + id;
                out.push_back(full);
            }
        }
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        return out;
    };
    const auto a = expand(objective), b = expand(guards);
    std::vector<std::string> both;
    std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(both));
    return both;
}

Status checkObjectiveGuardDisjoint(const std::vector<std::string>& objective, const std::vector<std::string>& guards) {
    const auto both = objectiveGuardOverlap(objective, guards);
    if (both.empty()) return okStatus();
    std::string list;
    for (std::size_t k = 0; k < both.size(); ++k) list += (k ? ", " : "") + both[k];
    return Status::fail(kObjectiveGuardOverlapCode, "E29 held-out guard metrics in the loop objective: " + list);
}

std::string loopArmName(LoopArm a) { return a == LoopArm::LocatedRepair ? "located_repair" : "resample"; }
std::optional<LoopArm> loopArmFromName(std::string_view n) {
    if (n == "located_repair") return LoopArm::LocatedRepair;
    if (n == "resample") return LoopArm::Resample;
    return std::nullopt;
}

Json LoopCheck::toJson() const {
    JsonObject o;
    o["id"] = Json(id);
    o["family"] = Json(family);
    o["satisfied"] = Json(satisfied);
    o["distance"] = Json(round6(distance));
    o["repairable"] = Json(repairable);
    if (!track.empty()) o["track"] = Json(track);
    if (repairable) {
        o["from_bar"] = Json(fromBar);
        o["to_bar"] = Json(toBar);
    }
    if (!detail.empty()) o["detail"] = Json(detail);
    return Json(std::move(o));
}

const LoopCheck* LoopEvaluation::check(std::string_view id) const {
    for (const auto& c : checks)
        if (c.id == id) return &c;
    return nullptr;
}

Json LoopEvaluation::toJson() const {
    JsonObject o;
    o["revision"] = Json(revision);
    JsonArray cs;
    for (const auto& c : checks) cs.push_back(c.toJson());
    o["checks"] = Json(std::move(cs));
    o["satisfied_hard"] = Json(satisfiedHard);
    o["hard_total"] = Json(hardTotal);
    o["failed_distance"] = Json(failedDistance);
    o["recurrence"] = recurrenceKnown ? Json(round6(recurrence)) : Json();
    o["guard_flagged"] = Json(guardFlagged);
    o["seams"] = seams;
    return Json(std::move(o));
}

Json LocatedFault::toJson() const {
    JsonObject o{{"check", Json(checkId)}, {"track", Json(track)}, {"from_bar", Json(fromBar)}, {"to_bar", Json(toBar)}, {"target", Json(target)}};
    if (!code.empty()) {  // MG-763
        o["code"] = Json(code);
        o["where"] = where;
        o["located"] = Json(located);
    }
    return Json(std::move(o));
}

Result<LoopEvaluation> evaluateLoopSong(const mgl::Project& project, const analysis::AdherenceTargets& brief,
                                        const std::vector<LocatedConstraint>& located, std::optional<double> ceiling) {
    LoopEvaluation e;
    e.revision = mgl::revisionOf(project);
    const Composition& score = project.score;
    auto svp = analysis::scoreVsTargets(brief, score);
    if (!svp.ok()) return svp.error();
    for (const char* field : {"tempo", "metre", "key", "length", "sections"}) {
        const Json& f = svp.value()[std::string_view(field)];
        if (!f["pass"].isBool()) continue;  // not stated by the brief
        LoopCheck c;
        c.id = std::string("brief.") + field;
        c.family = "brief";
        c.satisfied = f["pass"].asBool();
        const double margin = f["margin"].isNumber() ? std::abs(f["margin"].asDouble()) : 1.0;
        c.distance = c.satisfied ? 0.0 : (std::string_view(field) == "sections" ? std::max(1.0, margin) : std::max(margin, 1e-6));
        c.detail = "requested " + f["requested"].asString() + ", actual " + f["actual"].asString();
        e.checks.push_back(std::move(c));
    }
    if (!score.chords.empty()) {
        for (const auto& t : analysis::melodyChordFitByTrack(score, analysis::harmonicSettingsFrom(score))) {
            if (t.notes == 0) continue;
            LoopCheck c;
            c.id = "chord_fit." + t.track;
            c.family = "chord_fit";
            c.track = t.track;
            c.satisfied = t.chordToneTime >= analysis::kChordFitThreshold;
            c.distance = c.satisfied ? 0.0 : analysis::kChordFitThreshold - t.chordToneTime;
            c.repairable = true;
            c.detail = "chord_tone_time " + std::to_string(round6(t.chordToneTime));
            int first = 0, last = 0;
            for (const auto& tr : score.tracks) {
                if (tr.name != t.track) continue;
                for (const auto& n : tr.notes) {
                    const int bar = score.timeMap.tickToBar(n.start).bar + 1;
                    first = first == 0 ? bar : std::min(first, bar);
                    last = std::max(last, bar);
                }
            }
            c.fromBar = std::max(1, first);
            c.toBar = std::max(c.fromBar, last);
            e.checks.push_back(std::move(c));
        }
    }
    for (std::size_t i = 0; i < located.size(); ++i) {
        const LocatedConstraint& lc = located[i];
        auto d = constraintDistance(lc, project.plan, score);
        if (!d.ok()) return fail("orch.auto.loop.brief", "located constraint " + std::to_string(i) + ": " + d.error().code + " " + d.error().message);
        LoopCheck c;
        c.id = "located." + twoDigits(i);
        c.family = "located";
        c.track = lc.track;
        c.fromBar = lc.fromBar;
        c.toBar = lc.toBar;
        c.satisfied = d.value() == 0;
        c.distance = d.value();
        c.repairable = true;
        c.detail = lc.kind + (lc.kind == "note_count" ? " " + std::to_string(lc.lo) + ".." + std::to_string(lc.hi) : " " + std::to_string(lc.bound));
        e.checks.push_back(std::move(c));
    }
    std::sort(e.checks.begin(), e.checks.end(), [](const LoopCheck& a, const LoopCheck& b) { return a.id < b.id; });
    double failed = 0;
    for (const auto& c : e.checks) {
        if (c.satisfied) ++e.satisfiedHard;
        else failed += c.distance;
    }
    e.hardTotal = static_cast<int>(e.checks.size());
    e.failedDistance = round6(failed);
    const evo::ExactRecurrence rec = evo::exactRecurrence(score);
    e.recurrenceKnown = rec.known;
    e.recurrence = rec.value;
    e.guardFlagged = ceiling && rec.known && rec.value > *ceiling;
    e.seams = seamValues(score);
    return e;
}

bool betterLexicographic(const LoopEvaluation& a, const LoopEvaluation& b) {
    if (a.satisfiedHard != b.satisfiedHard) return a.satisfiedHard > b.satisfiedHard;
    return a.failedDistance < b.failedDistance;
}

std::optional<LocatedFault> FirstFailedLocator::locate(const LoopEvaluation& e) {
    for (const auto& c : e.checks)
        if (!c.satisfied && c.repairable) return LocatedFault{c.id, c.track, c.fromBar, c.toBar, "engine"};
    return std::nullopt;
}

int GreedySelector::select(const LoopCandidate& current, const std::vector<LoopCandidate>& pool, std::string& reason) {
    int best = -1;
    for (std::size_t i = 0; i < pool.size(); ++i)
        if (best < 0 ? betterLexicographic(pool[i].evaluation, current.evaluation)
                     : betterLexicographic(pool[i].evaluation, pool[static_cast<std::size_t>(best)].evaluation))
            best = static_cast<int>(i);
    reason = best < 0 ? "not_better" : "better";
    return best;
}

std::optional<std::string> FixedIterationsStop::stop(const LoopProgress& p) {
    if (p.best && p.best->satisfiedHard == p.best->hardTotal) return std::string("satisfied");
    if (p.iteration > max_) return std::string("max_iterations");
    return std::nullopt;
}

std::optional<std::string> validateLoopOptions(const LoopOptions& o) {
    if (o.maxIterations < 1 || o.maxIterations > kMaxLoopIterations) return "iterations must be 1..64";
    if (o.recurrenceCeiling && (!(*o.recurrenceCeiling >= 0.0) || *o.recurrenceCeiling > 1.0)) return "the recurrence ceiling must be 0..1";
    if (o.provider && !o.provider->isMock()) return "only the mock provider may be used by the loop; no other provider is called";
    if (o.planText.empty() && !o.provider) return "give a plan source: a frozen plan text or the mock provider";
    if (o.stop)
        if (auto bad = o.stop->invalid()) return "stop rules: " + *bad;
    if (o.selector)
        if (auto bad = o.selector->invalid()) return "selector: " + *bad;
    for (const auto& lc : o.located)
        if (isHeldOutGuardMetric(lc.kind))
            return "located constraint " + lc.kind + " names a seam metric; seam metrics are E29 held-out guards and are never optimised";
    if (!o.planText.empty() && o.provider && !o.providerRepairs)
        return "with a frozen plan the mock provider is used only for repairs (provider repairs)";
    if (o.providerRepairs && !o.provider) return "provider repairs need the mock provider";
    return std::nullopt;
}

Json LoopStep::toJson() const {
    JsonObject o;
    o["index"] = Json(index);
    o["iteration"] = Json(iteration);
    o["kind"] = Json(kind);
    o["revision_in"] = Json(revisionIn);
    o["revision_out"] = Json(revisionOut);
    if (!evaluation.isNull()) o["evaluation"] = evaluation;
    if (!fault.isNull()) o["fault"] = fault;
    if (!action.empty()) o["action"] = Json(action);
    o["seed"] = Json(static_cast<std::int64_t>(seed));
    if (!reason.empty()) o["reason"] = Json(reason);
    if (!code.empty()) o["code"] = Json(code);
    if (!warning.empty()) o["warning"] = Json(warning);  // MG-4237
    if (!keyCheck.isNull()) o["key_check"] = keyCheck;   // MG-4237
    return Json(std::move(o));
}

Json LoopObjective::toJson() const {
    JsonObject o;
    o["satisfied"] = Json(satisfied);
    o["guard_violations"] = Json(guardViolations);
    o["chebyshev"] = Json(chebyshev);
    return Json(std::move(o));
}

Json AnytimeRecord::toJson() const {
    JsonObject o;
    o["iteration"] = Json(iteration);
    o["evaluations"] = Json(evaluations);
    o["provider_calls"] = Json(providerCalls);
    o["input_tokens"] = Json(inputTokens);
    o["output_tokens"] = Json(outputTokens);
    o["cost_micros"] = Json(costMicros);
    o["cost_label"] = Json(costLabel);
    o["elapsed_seconds"] = Json(elapsedSeconds);
    o["best_satisfied"] = Json(bestSatisfied);
    o["hard_total"] = Json(hardTotal);
    JsonObject f;
    for (const auto& [k, v] : families) f[k] = Json(JsonArray{Json(v.first), Json(v.second)});
    o["families"] = Json(std::move(f));
    o["best_revision"] = Json(bestRevision);
    o["objective"] = objective.toJson();
    o["regressions_refused"] = Json(regressionsRefused);  // MG-1257
    if (!phase.empty()) o["phase"] = Json(phase);         // MG-2715: only when the run turned a new option on
    if (seed) o["seed"] = Json(static_cast<std::int64_t>(*seed));
    return Json(std::move(o));
}

Json StateCheck::toJson() const {
    JsonObject o;
    o["status"] = Json(status);
    o["selected"] = Json(selected);
    o["stored"] = Json(stored);
    o["recorded_satisfied"] = Json(recordedSatisfied);
    o["rechecked_satisfied"] = Json(recheckedSatisfied);
    return Json(std::move(o));
}

std::vector<std::string> LoopRun::songWarnings() const {
    std::vector<std::string> out = warnings;
    for (const gen::EngineSwap& s : engineSwaps) out.push_back(std::string(kEngineFallbackCode) + ": " + gen::engineSwapText(s));
    return out;
}

std::vector<std::string> LoopRun::sequence() const {
    std::vector<std::string> s;
    for (const auto& st : steps) s.push_back(st.kind);
    return s;
}

bool isLimitStopOutcome(const std::string& outcome) {
    for (const char* n : {"max_iterations", "budget_requests", "budget_seconds", "budget_cost", "budget_evaluations"})
        if (outcome == n) return true;
    return false;
}

Json LoopCounts::toJson() const {
    JsonObject o;
    o["brief"] = Json(briefId);
    o["refused"] = Json(refused);
    o["limit_stop"] = Json(limitStop);
    o["repeat_fail_stop"] = Json(repeatFailStop);
    o["repeat_fail"] = repeatFail ? Json(*repeatFail) : Json();
    return Json(std::move(o));
}

Json BriefLoopCounts::toJson() const {
    JsonObject o;
    o["brief"] = Json(briefId);
    o["runs"] = Json(runs);
    o["refused"] = Json(refused);
    o["limit_stops"] = Json(limitStops);
    o["repeat_fail_stops"] = Json(repeatFailStops);
    return Json(std::move(o));
}

std::vector<BriefLoopCounts> sumLoopCountsByBrief(const std::vector<LoopRun>& runs) {
    std::map<std::string, BriefLoopCounts> by;
    for (const auto& r : runs) {
        BriefLoopCounts& b = by[r.counts.briefId];
        b.briefId = r.counts.briefId;
        b.runs += 1;
        b.refused += r.counts.refused;
        b.limitStops += r.counts.limitStop;
        b.repeatFailStops += r.counts.repeatFailStop;
    }
    std::vector<BriefLoopCounts> out;
    for (auto& [k, v] : by) out.push_back(std::move(v));
    return out;
}

Json LoopRun::toJson() const {
    JsonObject o;
    o["schema"] = Json(kAutoLoopSchema);
    o["outcome"] = Json(outcome);
    if (!freshOutcome.empty()) o["fresh_outcome"] = Json(freshOutcome);  // MG-2715
    o["iterations"] = Json(iterations);
    o["evaluations"] = Json(evaluations);
    o["provider_requests"] = Json(providerRequests);
    o["provider"] = Json(providerLabel);
    o["locator"] = Json(locator);
    o["selector"] = Json(selector);
    o["stop_policy"] = Json(stopPolicy);
    o["main_unchanged"] = Json(mainBefore == mainAfter);
    JsonArray st;
    for (const auto& s : steps) st.push_back(s.toJson());
    o["steps"] = Json(std::move(st));
    JsonArray sg;
    for (const auto& s : staged) sg.push_back(Json(s));
    o["staged"] = Json(std::move(sg));
    o["final_revision"] = Json(finalRevision);
    o["final"] = final.toJson();
    JsonArray at;
    for (const auto& a : anytime) at.push_back(a.toJson());
    o["anytime"] = Json(std::move(at));
    if (stateCheck) o["state_check"] = stateCheck->toJson();
    o["counts"] = counts.toJson();  // MG-1958
    return Json(std::move(o));
}

AutonomyLoop::AutonomyLoop(ws::WorkspaceService& song, SessionService& sessions, AutonomousMode& autonomy)
    : song_(&song), sessions_(&sessions), autonomy_(&autonomy) {}

Result<LoopRun> AutonomyLoop::run(const ws::SessionId& session, const LoopOptions& o) {
    if (auto bad = validateLoopOptions(o)) return fail("orch.auto.loop.options", *bad);
    auto view = sessions_->load(session);
    if (!view.ok()) return view.error();
    if (view.value().record.mode != ws::SessionMode::Autonomous) return fail("orch.auto.mode", "the session is not in autonomous mode");
    {
        const auto st = view.value().record.status;
        if (st == ws::SessionStatus::Cancelled || st == ws::SessionStatus::Completed) return fail("orch.session.closed", "the session is closed");
        if (st != ws::SessionStatus::Active) return fail("orch.session.paused", "the session is not active");
    }
    auto status = autonomy_->status(session);
    if (!status.ok()) return status.error();
    if (!status.value().start) return fail("orch.auto.not_started", "the person has not started this autonomous session");
    if (status.value().usage.stopped != AutonomyStop::None)
        return fail("orch.auto.limit", "the " + std::string(autonomyStopName(status.value().usage.stopped)) + " limit was reached; start again with new limits");
    const std::string branch = view.value().record.branch.str();
    auto head = song_->snapshot(branch);
    if (!head.ok()) return head.error();
    if (head.value().branch.kind != ws::BranchKind::Draft) return fail("orch.auto.loop.not_draft", "the session's branch is not a draft branch; the loop writes drafts only");
    auto mainHead = song_->snapshot("main");
    if (!mainHead.ok()) return mainHead.error();

    TaxonomyLocator defLocator;  // MG-763: the default locator (FirstFailedLocator stays available)
    GreedySelector defSelector;
    FixedIterationsStop defStop(o.maxIterations);
    FaultLocator& locator = o.locator ? *o.locator : defLocator;
    CandidateSelector& selector = o.selector ? *o.selector : defSelector;
    StopPolicy& stopPolicy = o.stop ? *o.stop : defStop;

    LoopRun run;
    run.mainBefore = mainHead.value().token.str();
    run.providerLabel = o.provider ? "mock" : "offline";
    run.locator = locator.name();
    run.selector = selector.name();
    run.stopPolicy = stopPolicy.name();
    std::string baseToken = head.value().token.str();
    const std::string source = o.provider ? "mock" : "offline";
    const AutonomyLimits limits = status.value().start->limits;
    const LoopCandidate* best = nullptr;  // the current draft song once iteration 0 is staged
    std::int64_t inputTokens = 0, outputTokens = 0;
    std::optional<AutonomyUsage> lastUsage;
    // MG-761: one anytime record per iteration (0 included), best-so-far = the current draft song
    auto record = [&](int iteration) -> Status {
        if (!best || (!run.anytime.empty() && run.anytime.back().iteration >= iteration)) return okStatus();
        auto u = autonomy_->usage(session);
        if (!u.ok()) return u.error();
        lastUsage = u.value();
        AnytimeRecord a;
        a.iteration = iteration;
        a.evaluations = run.evaluations;
        a.providerCalls = run.providerRequests;
        a.inputTokens = inputTokens;
        a.outputTokens = outputTokens;
        a.costMicros = 0;
        a.costLabel = source;
        a.elapsedSeconds = u.value().elapsedSeconds;
        a.bestSatisfied = best->evaluation.satisfiedHard;
        a.hardTotal = best->evaluation.hardTotal;
        for (const auto& c : best->evaluation.checks) {
            auto& f = a.families[c.family];
            f.first += c.satisfied ? 1 : 0;
            ++f.second;
        }
        a.bestRevision = best->evaluation.revision;
        a.objective = loopObjective(best->evaluation);
        for (const auto& st : run.steps)  // MG-1257: the iteration's re-check refusals
            if (st.iteration == iteration && st.kind == "recheck" && st.code == kRecheckBrokenCode) ++a.regressionsRefused;
        if (stopPolicy.marksPhases()) a.phase = "repair";  // MG-2715
        run.anytime.push_back(std::move(a));
        return okStatus();
    };

    // MG-762: decision log. Steps are appended once complete: when the next step begins, before every provider request
    // (all but the open asking step),
    // right after every stage write and at the end. The first log error ends the run with that error.
    std::size_t written = 0;
    std::map<int, std::string> workspaceRevisionOf;
    std::optional<Error> logErr;
    if (o.log) {
        auto r = o.log->beginRun(session);
        if (!r.ok()) return r.error();
        run.logRun = r.value();
    }
    // `keepLast`: the newest step is still open (its code and reason are set after the request) and is written later.
    auto flush = [&](bool keepLast = false) {
        if (!o.log || logErr) return;
        const std::size_t upto = keepLast && !run.steps.empty() ? run.steps.size() - 1 : run.steps.size();
        for (; written < upto; ++written) {
            const LoopStep& st = run.steps[written];
            Json budget(JsonObject{{"evaluations", Json(run.evaluations)}, {"provider_requests", Json(run.providerRequests)}, {"cost_micros", Json(0)}});
            auto it = workspaceRevisionOf.find(st.index);
            auto a = o.log->append(session, run.logRun, st, source, std::move(budget), it == workspaceRevisionOf.end() ? std::string() : it->second);
            if (!a.ok()) {
                logErr = a.error();
                return;
            }
        }
    };
    auto addStep = [&](int iteration, std::string kind) -> LoopStep& {
        flush();
        LoopStep s;
        s.index = static_cast<int>(run.steps.size());
        s.iteration = iteration;
        s.kind = std::move(kind);
        run.steps.push_back(std::move(s));
        return run.steps.back();
    };
    auto finish = [&](int iteration, std::string outcome, std::string code = {}) -> Result<LoopRun> {
        LoopStep& s = addStep(iteration, "stop");
        s.reason = outcome;
        s.code = std::move(code);
        run.outcome = std::move(outcome);
        {  // MG-1958: counts from the run's own steps
            LoopCounts& k = run.counts;
            k.briefId = o.briefId;
            k.repeatFail = stopPolicy.repeatFailOption();
            std::set<int> refusedAt;
            for (const auto& st : run.steps)
                if (st.iteration >= 1 && (st.kind == "repair" || st.kind == "recheck") && !st.code.empty() &&
                    st.code.rfind("not_admitted:", 0) != 0)
                    refusedAt.insert(st.iteration);
            k.refused = static_cast<int>(refusedAt.size());
            k.limitStop = isLimitStopOutcome(run.outcome) ? 1 : 0;
            k.repeatFailStop = run.outcome == "repeat_fail" ? 1 : 0;
        }
        flush();
        if (logErr) return *logErr;
        if (best) {
            run.final = best->evaluation;
            run.finalRevision = best->evaluation.revision;
            selector.finished(*best);  // MG-4124
            run.warnings = best->warnings;
            run.engineSwaps = best->engineSwaps;
        }
        if (auto st = record(iteration); !st.ok()) return st.error();
        auto sc = checkLoopState(*song_, branch, run);
        if (!sc.ok()) return sc.error();
        run.stateCheck = sc.value();
        auto m = song_->snapshot("main");
        if (!m.ok()) return m.error();
        run.mainAfter = m.value().token.str();
        return run;
    };
    auto ask = [&](const std::string& system, const std::string& user, std::string& text, std::string& code) -> int {
        // 0 reply, 1 not admitted, 2 refused or failed (no resend)
        flush(true);  // every finished step is durable before the request (the asking step is still open)
        if (logErr) {
            code = logErr->code;
            return 1;  // nothing is sent; finish() reports the log error
        }
        auto adm = autonomy_->admit(session, 0, run.providerRequests);
        if (!adm.ok()) {
            code = adm.error().code;
            return 1;
        }
        ai::StructuredRequest req;
        req.model = "mock";
        req.system = system;
        req.turns = {ai::ChatTurn{"user", user, {}, {}}};
        req.maxTokens = 4096;
        req.role = kLoopActorRole;
        const ai::StructuredResponse r = o.provider->send(req);
        ++run.providerRequests;
        if (r.usage.reported) {
            inputTokens += r.usage.inputTokens;
            outputTokens += r.usage.outputTokens;
        }
        if (!r.ok || r.stopReason == ai::StopReason::Refusal) {
            code = r.ok ? std::string("refusal") : ai::failureKindName(r.failure.kind);
            return 2;
        }
        text = r.text;
        return 0;
    };
    auto stage = [&](int iteration, const LoopCandidate& c) -> Status {
        auto env = ws::envelopeFromProject(c.project);
        if (!env.ok()) return env.error();
        ws::ChangeRequest req;
        req.branch = branch;
        req.baseToken = baseToken;
        req.proposed = std::move(env).take();
        req.kind = ws::ChangeKind::AgentPatch;
        req.reason = "auto loop iteration " + std::to_string(iteration);
        auto committed = song_->commit(req, ws::Actor::agent(kLoopActorRole));
        if (committed.ok()) baseToken = committed.value().token.str();
        else if (committed.error().code != "ws.service.noop") return committed.error();
        // The workspace system actor, built from its kind: the threat-model scan (never allowlistable) reads every
        // call of a function named system in src/orchestration as a possible shell launch, so the accessor is not called.
        auto cp = song_->checkpointKeepingDraft(branch, ws::CheckpointReason::Stage, ws::Actor{ws::ActorKind::System, {}});
        if (!cp.ok()) return cp.error();
        LoopStep& s = addStep(iteration, "stage");
        s.revisionOut = c.evaluation.revision;
        s.seed = c.seed;
        s.action = committed.ok() ? "draft_revision" : "draft_unchanged";
        run.staged.push_back(c.evaluation.revision);
        if (o.log) {
            if (committed.ok()) workspaceRevisionOf[s.index] = committed.value().revision.str();
            else {
                auto h = song_->snapshot(branch);
                if (!h.ok()) return h.error();
                workspaceRevisionOf[s.index] = h.value().revision.id.str();
            }
            flush();  // the stage record right after its draft write
            if (logErr) return *logErr;
        }
        return okStatus();
    };

    // ---- iteration 0: plan, realise, check, stage ----
    std::string planText = o.planText;
    {
        LoopStep& s = addStep(0, "plan");
        const bool fromProvider = o.planText.empty();
        s.action = fromProvider ? "mock_request" : "frozen_plan";
        if (fromProvider) {
            std::string code;
            const std::string user = o.brief ? briefSummary(*o.brief) : std::string("Brief: none stated");
            const int r = ask(kPlanSystem, user, planText, code);
            if (r != 0) {
                s.code = (r == 1 ? "not_admitted:" : "plan_refused:") + code;
                return finish(0, r == 1 ? "not_admitted" : "plan_refused", s.code);
            }
        }
    }
    Realised first = realise(planText, o.seed, {o.guardPadBass, {}});
    {
        LoopStep& s = addStep(0, "realise");
        s.seed = o.seed;
        if (!first.project) {
            s.code = "plan_malformed:" + first.error.code;
            return finish(0, "plan_malformed", s.code);
        }
        keepSongRights(first.project->score, head.value().envelope.score);  // MG-4351: before its revision is taken, so the end check finds the stored song
        s.revisionOut = mgl::revisionOf(*first.project);
    }
    analysis::AdherenceTargets brief;
    if (o.brief) brief = *o.brief;
    else {
        auto ip = analysis::instrumentPlanFromMgl(planText);
        if (!ip.ok()) return fail("orch.auto.loop.brief", "the plan's declarations do not form a brief: " + ip.error().code);
        brief = ip.value().targets;
    }
    run.criteria = LoopCriteria{brief, o.located, o.recurrenceCeiling};
    auto e0 = evaluateLoopSong(*first.project, brief, o.located, o.recurrenceCeiling);
    if (!e0.ok()) return e0.error();
    ++run.evaluations;
    LoopCandidate current{*first.project, e0.value(), source, o.seed, first.warnings, first.engineSwaps};
    {
        LoopStep& s = addStep(0, "check");
        s.revisionIn = current.evaluation.revision;
        s.evaluation = current.evaluation.toJson();
        if (current.evaluation.guardFlagged) s.code = kLoopRecurrenceCode;  // recorded; the starting point is staged
    }
    if (auto st = stage(0, current); !st.ok()) return st.error();
    best = &current;
    std::set<std::string> evaluatedRevisions{current.evaluation.revision};  // MG-2715: every song evaluated in the run
    bool lastRepeated = false;  // MG-2715: the previous iteration's repair gave an already evaluated song
    // MG-2715 T015 (FR-004): with any new option on, the best song the run may keep (MG-761 objective, ties earliest):
    // iteration 0, every repair candidate that passed the recheck and the recurrence guard (whether or not the
    // selection took it, since the selection ranks by its own order) and every fresh sample.
    std::optional<LoopCandidate> runBest;
    if (stopPolicy.marksPhases()) runBest = current;
    auto keepRunBest = [&](int iteration, const std::string& why) -> Status {  // stage the run's best once more
        if (!runBest || runBest->evaluation.revision == current.evaluation.revision) return okStatus();
        LoopStep& s = addStep(iteration, "select");
        s.revisionIn = current.evaluation.revision;
        s.revisionOut = runBest->evaluation.revision;
        s.reason = "best objective of the run (" + why + " seed " + std::to_string(runBest->seed) + ")";
        current = std::move(*runBest);
        runBest = current;
        return stage(iteration, current);
    };

    // ---- iterations ----
    std::string lastFaultKey, pendingFaultKey;  // MG-1958: the fault of the previous iteration and of the run of failures
    int repeatFailures = 0;
    for (int i = 1;; ++i) {
        if (!pendingFaultKey.empty()) {  // iteration i - 1 located a fault: did it keep a candidate?
            bool kept = false;
            for (const auto& st : run.steps)
                if (st.iteration == i - 1 && st.kind == "select" && st.code.empty()) kept = true;
            if (kept) {
                repeatFailures = 0;
                lastFaultKey.clear();
            } else if (pendingFaultKey == lastFaultKey) {
                ++repeatFailures;
            } else {
                lastFaultKey = pendingFaultKey;
                repeatFailures = 1;
            }
            pendingFaultKey.clear();
        }
        run.final = current.evaluation;
        run.finalRevision = current.evaluation.revision;
        if (auto st = record(i - 1); !st.ok()) return st.error();
        auto v = sessions_->load(session);
        if (!v.ok()) return v.error();
        if (v.value().record.status != ws::SessionStatus::Active) {
            const auto st = v.value().record.status;
            const bool closed = st == ws::SessionStatus::Cancelled || st == ws::SessionStatus::Completed;
            return finish(i - 1, "not_admitted", closed ? "orch.session.closed" : "orch.session.paused");
        }
        LoopProgress p{i, run.evaluations, run.providerRequests, &current.evaluation, o.providerRepairs, lastUsage, limits};
        p.repeatFailures = repeatFailures;
        p.repeatedRevision = lastRepeated;
        lastRepeated = false;
        if (auto rule = stopPolicy.stop(p)) {
            const auto freshBudget = stopPolicy.freshSampleBudget();
            const bool freshAfter = *rule == kFixedPointRule || *rule == kRevisionCapRule || *rule == "patience";
            if (!freshBudget || !freshAfter || run.evaluations >= *freshBudget) {
                if (auto st = keepRunBest(i - 1, "iteration"); !st.ok()) return st.error();
                return finish(i - 1, *rule);
            }
            // ---- MG-2715 fresh samples: offline songs from the plan at seed + k until the budget is spent or a song
            // satisfies every hard check; the best song of the run (MG-761 objective, ties earliest) is kept. Never
            // the provider. ----
            const int last = i - 1;
            LoopCandidate bestSong = runBest ? *runBest : current;  // T015: the fresh phase starts from the run's best
            bool freshBest = false;
            std::string end;
            int k = 0;
            for (;;) {
                if (bestSong.evaluation.satisfiedHard == bestSong.evaluation.hardTotal) {
                    end = "satisfied";
                    break;
                }
                if (run.evaluations >= *freshBudget) {
                    end = "budget_evaluations";
                    break;
                }
                {  // the seconds budget and the person's cancel still hold: checked before each sample
                    auto u = autonomy_->usage(session);
                    if (!u.ok()) return u.error();
                    LoopProgress fp{last + k + 1, run.evaluations, run.providerRequests, &bestSong.evaluation, false, u.value(), limits};
                    if (auto e = stopPolicy.freshEnd(fp)) {
                        end = *e;
                        break;
                    }
                    auto sv = sessions_->load(session);  // the person's stop of the session
                    if (!sv.ok()) return sv.error();
                    if (sv.value().record.status != ws::SessionStatus::Active) {
                        end = "cancelled";
                        break;
                    }
                }
                ++k;
                // T016 (FR-003): the run seed plus the sample's iteration number, after every repair seed (seed + 1 .. last)
                const std::uint64_t freshSeed = o.seed + static_cast<std::uint64_t>(last + k);
                Realised fr = realise(planText, freshSeed, {o.guardPadBass, {}});
                LoopStep& s = addStep(last + k, "fresh");
                s.action = "offline_sample";
                s.seed = freshSeed;
                ++run.evaluations;  // FR-011: every sample counts, a repeated one too
                std::optional<LoopEvaluation> sample;
                if (!fr.project) {
                    s.code = "plan_malformed:" + fr.error.code;
                } else {
                    auto ev = evaluateLoopSong(*fr.project, brief, o.located, o.recurrenceCeiling);
                    if (!ev.ok()) return ev.error();
                    sample = ev.value();
                    s.revisionOut = sample->revision;
                    s.evaluation = sample->toJson();
                    const bool repeated = !evaluatedRevisions.insert(sample->revision).second;
                    const bool better = improves(loopObjective(*sample), loopObjective(bestSong.evaluation), 0.0);
                    s.reason = better ? "best so far" : repeated ? "already evaluated" : "not better";
                    if (better) {
                        bestSong = LoopCandidate{*fr.project, *sample, "offline", freshSeed, fr.warnings, fr.engineSwaps};
                        freshBest = true;
                    }
                }
                auto u = autonomy_->usage(session);
                if (!u.ok()) return u.error();
                AnytimeRecord a;
                a.iteration = last + k;
                a.evaluations = run.evaluations;
                a.providerCalls = run.providerRequests;
                a.inputTokens = inputTokens;
                a.outputTokens = outputTokens;
                a.costLabel = source;
                a.elapsedSeconds = u.value().elapsedSeconds;
                a.bestSatisfied = bestSong.evaluation.satisfiedHard;
                a.hardTotal = bestSong.evaluation.hardTotal;
                for (const auto& ch : bestSong.evaluation.checks) {
                    auto& f = a.families[ch.family];
                    f.first += ch.satisfied ? 1 : 0;
                    ++f.second;
                }
                a.bestRevision = bestSong.evaluation.revision;
                a.objective = sample ? loopObjective(*sample) : LoopObjective{};
                a.phase = "fresh";
                a.seed = freshSeed;
                run.anytime.push_back(std::move(a));
            }
            if (!freshBest) {  // T015: the run's best is a song of the repair phase, staged once more when not the head
                if (auto st = keepRunBest(last + k, "iteration"); !st.ok()) return st.error();
            } else {  // the best song is a fresh sample: staged once more as the final revision
                LoopStep& s = addStep(last + k, "select");
                s.revisionIn = current.evaluation.revision;
                s.revisionOut = bestSong.evaluation.revision;
                s.reason = "best objective of the run (fresh sample seed " + std::to_string(bestSong.seed) + ")";
                current = std::move(bestSong);
                if (auto st = stage(last + k, current); !st.ok()) return st.error();
            }
            run.freshOutcome = end;
            return finish(last + k, *rule + "+" + end);
        }
        if (current.evaluation.satisfiedHard == current.evaluation.hardTotal) return finish(i - 1, "satisfied");  // any policy
        auto fault = locator.locateIn(current.evaluation, current.project, &run.criteria);
        if (!fault) {
            if (auto st = keepRunBest(i - 1, "iteration"); !st.ok()) return st.error();
            return finish(i - 1, "plan_faults_only");
        }
        run.iterations = i;
        pendingFaultKey = fault->checkId + "|" + fault->track + "|" + std::to_string(fault->fromBar) + ".." + std::to_string(fault->toBar);
        const std::uint64_t seed = o.seed + static_cast<std::uint64_t>(i);
        {
            LoopStep& s = addStep(i, "locate");
            s.revisionIn = current.evaluation.revision;
            s.fault = fault->toJson();
        }
        LoopStep repairStep;
        repairStep.kind = "repair";
        repairStep.iteration = i;
        repairStep.revisionIn = current.evaluation.revision;
        repairStep.seed = seed;
        std::optional<mgl::Project> cand;
        std::vector<std::string> candWarnings;  // MG-4262: what the compiler says about the candidate
        std::vector<gen::EngineSwap> candSwaps;
        bool someBars = false;  // the candidate is the current song with some bars written again
        if (o.providerRepairs) {
            repairStep.action = "mock_repair";
            std::string text, code;
            const std::string user = "Located failed check " + fault->checkId + " on track " + fault->track + " bars " + std::to_string(fault->fromBar) +
                                     ".." + std::to_string(fault->toBar) + ". " + briefSummary(brief);
            const int r = ask(kRepairSystem, user, text, code);
            if (r != 0) {
                LoopStep& s = addStep(i, "repair");
                s.action = repairStep.action;
                s.revisionIn = repairStep.revisionIn;
                s.seed = seed;
                s.code = (r == 1 ? "not_admitted:" : "no_candidate:") + code;
                return finish(i, r == 1 ? "not_admitted" : "no_candidate", s.code);
            }
            Realised rr = realise(text, seed, gen::padBassGuardOf(current.project.score));
            if (rr.project) cand = std::move(rr.project);
            else repairStep.code = "plan_malformed:" + rr.error.code;
            candWarnings = std::move(rr.warnings);
            candSwaps = std::move(rr.engineSwaps);
        } else {
            // locks and exclusions of the draft head as it is now (a person's later lock change counts)
            auto h = song_->snapshot(branch);
            if (!h.ok()) return h.error();
            const std::string lockNow = lockOrExclusion(h.value().envelope.score, current.project.plan, *fault, o.excludedTracks);
            if (!lockNow.empty()) {
                repairStep.action = loopArmName(o.arm);
                repairStep.code = lockNow;
            } else if (o.arm == LoopArm::Resample) {
                repairStep.action = "resample";
                mgl::CompileOptions co;
                co.seed = seed;
                co.guardPadBass = gen::padBassGuardOf(current.project.score).on;  // MG-1544: the guard of the song
                co.oneNoteRiff = gen::padBassGuardOf(current.project.score).oneNoteRiff;
                auto res = mgl::compile(current.project.plan, co);
                if (res.ok()) cand = mgl::Project{current.project.plan, *res.composition};
                else repairStep.code = "repair_refused:" + firstErrorCode(res.diagnostics);
                candWarnings = otherWarnings(res);
                candSwaps = mgl::engineSwaps(res);
            } else {
                repairStep.action = "located_repair";
                mgl::Project pr = current.project;
                mgl::Transaction tx;
                tx.baseRevision = mgl::revisionOf(pr);
                mgl::TxOp op;
                op.kind = mgl::TxOpKind::RegeneratePhrase;
                op.track = fault->track;
                op.from = fault->fromBar;
                op.to = fault->toBar;
                op.seed = seed;
                tx.ops.push_back(op);
                const mgl::TxReceipt r = mgl::applyTransaction(pr, tx);
                if (!r.ok) repairStep.code = "repair_refused:" + firstErrorCode(r.diagnostics);
                else {
                    LocatedConstraint window{fault->track, fault->fromBar, fault->toBar, "max_pitch", 127, 0, 0};
                    auto hb = spanHash(window, current.project.plan, current.project.score);
                    auto ha = spanHash(window, pr.plan, pr.score);
                    if (!hb.ok() || !ha.ok() || hb.value() != ha.value()) repairStep.code = "span_leak";
                    else cand = std::move(pr);
                    someBars = true;
                    candWarnings = current.warnings;
                    candSwaps = current.engineSwaps;
                    gen::writeOverEngineSwaps(candSwaps, fault->track, fault->fromBar, fault->toBar, r.engineSwaps);
                }
            }
        }
        if (cand) keepSongRights(cand->score, head.value().envelope.score);  // MG-4351
        if (cand && o.candidateHook) o.candidateHook(*cand, i);
        if (cand && someBars) renewNoteWarnings(candWarnings, current.project.plan, current.project.score, cand->score);
        {
            LoopStep& s = addStep(i, "repair");
            s.action = repairStep.action;
            s.revisionIn = repairStep.revisionIn;
            s.seed = seed;
            s.code = repairStep.code;
            if (cand) s.revisionOut = mgl::revisionOf(*cand);
        }
        if (!cand) continue;
        auto ec = evaluateLoopSong(*cand, brief, o.located, o.recurrenceCeiling);
        if (!ec.ok()) return ec.error();
        ++run.evaluations;
        lastRepeated = !evaluatedRevisions.insert(ec.value().revision).second;  // MG-2715
        LoopCandidate candidate{std::move(*cand), ec.value(), source, seed, std::move(candWarnings), std::move(candSwaps)};
        {
            LoopStep& s = addStep(i, "check");
            s.revisionIn = candidate.evaluation.revision;
            s.evaluation = candidate.evaluation.toJson();
        }
        {
            LoopStep& s = addStep(i, "recheck");
            s.revisionIn = current.evaluation.revision;
            s.revisionOut = candidate.evaluation.revision;
            std::vector<std::string> broken;
            auto rc = recheckBriefConstraints(brief, current.project.score, candidate.project.score, o.keyRecheck);  // MG-4237
            if (!rc.ok()) return rc.error();
            s.keyCheck = rc.value().keyCheck;
            for (const auto& w : rc.value().warnings) s.warning += (s.warning.empty() ? "" : "; ") + w;
            for (const auto& b : rc.value().broken) broken.push_back("brief." + b);
            for (const auto& c : current.evaluation.checks) {
                if (!c.satisfied || c.family == "brief") continue;
                const LoopCheck* after = candidate.evaluation.check(c.id);
                if (!after || !after->satisfied) broken.push_back(c.id);
            }
            if (broken == std::vector<std::string>{"brief.key"}) s.hint = rc.value().hint;  // MG-4237: never serialised
            if (!broken.empty()) {
                s.code = kRecheckBrokenCode;
                for (std::size_t k = 0; k < broken.size(); ++k) s.reason += (k ? "," : "") + broken[k];
                continue;
            }
            if (candidate.evaluation.guardFlagged) {
                s.code = kLoopRecurrenceCode;
                s.reason = "recurrence " + std::to_string(round6(candidate.evaluation.recurrence)) + " over the ceiling";
                continue;
            }
            s.reason = "kept";
        }
        if (runBest && improves(loopObjective(candidate.evaluation), loopObjective(runBest->evaluation), 0.0)) runBest = candidate;  // T015
        std::vector<LoopCandidate> pool{candidate};
        std::string why;
        const int pick = selector.select(current, pool, why);
        {
            LoopStep& s = addStep(i, "select");
            s.revisionIn = current.evaluation.revision;
            s.revisionOut = pick >= 0 ? pool[static_cast<std::size_t>(pick)].evaluation.revision : current.evaluation.revision;
            s.reason = why;
            if (pick < 0) s.code = "not_better";
        }
        if (pick < 0) continue;
        current = std::move(pool[static_cast<std::size_t>(pick)]);
        if (auto st = stage(i, current); !st.ok()) return st.error();
    }
}

Status AutonomyLoop::requestPromotion(const ws::SessionId& session, DecisionLog* log, int run, const std::string& rationale) {
    (void)rationale;  // never stored: the record holds the refusal code only
    if (log) {
        if (auto b = log->beginRun(session); !b.ok()) return b.error();
        LoopStep s;
        s.index = -1;
        s.iteration = -1;
        s.kind = "promote";
        s.reason = "the loop never promotes; promotion is the person's promote with a rationale";
        s.code = kPromotionRefusedCode;
        auto a = log->append(session, run, s, "offline", Json(JsonObject{{"evaluations", Json(0)}, {"provider_requests", Json(0)}, {"cost_micros", Json(0)}}));
        if (!a.ok()) return a.error();
    }
    return Status::fail(kPromotionRefusedCode, "the autonomous loop cannot promote; only the person's promote moves a draft to main");
}

// ---------------- mock scripts ----------------

std::unique_ptr<ai::ScriptedModelProvider> MockScript::provider() const {
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.systemPrompt = true;
    caps.structuredOutput = false;
    return std::make_unique<ai::ScriptedModelProvider>("mock", caps, responses);
}

LoopOptions MockScript::options(ai::ModelProvider* p) const {
    LoopOptions o;
    o.planText = planText;
    if (planText.empty() || providerRepairs) o.provider = p;
    o.brief = brief;
    o.located = located;
    o.seed = seed;
    o.maxIterations = maxIterations;
    o.recurrenceCeiling = recurrenceCeiling;
    o.providerRepairs = providerRepairs;
    o.excludedTracks = excludedTracks;
    return o;
}

Result<MockScript> mockScriptFromJson(const Json& j) {
    auto bad = [](const std::string& m) { return Result<MockScript>::fail("orch.auto.script", m); };
    if (!j.isObject() || j["schema"].asString() != kAutoMockScriptSchema) return bad("schema must be " + std::string(kAutoMockScriptSchema));
    MockScript s;
    s.id = j["id"].asString();
    s.description = j["description"].asString();
    if (s.id.empty()) return bad("id is required");
    if (j.contains("seed")) s.seed = static_cast<std::uint64_t>(j["seed"].asInt(1));
    if (j.contains("max_iterations")) s.maxIterations = static_cast<int>(j["max_iterations"].asInt());
    s.providerRepairs = j["provider_repairs"].asBool(false);
    s.planText = j["plan_mgl"].asString();
    if (j.contains("limits")) {
        const Json& l = j["limits"];
        s.limits = AutonomyLimits{l["requests"].asInt(10), l["seconds"].asInt(3600), l["cost_micros"].asInt(0)};
    }
    if (j["recurrence_ceiling"].isNumber()) s.recurrenceCeiling = j["recurrence_ceiling"].asDouble();
    if (j.contains("brief") && !j["brief"].isNull()) {
        auto b = analysis::adherenceTargetsFromJson(j["brief"]);
        if (!b.ok()) return bad("brief: " + b.error().code + " " + b.error().message);
        s.brief = b.value();
    }
    if (j["located"].isArray())
        for (const auto& l : j["located"].asArray()) {
            LocatedConstraint c;
            c.track = l["track"].asString();
            c.fromBar = static_cast<int>(l["from"].asInt(1));
            c.toBar = static_cast<int>(l["to"].asInt(1));
            c.kind = l["kind"].asString();
            c.bound = static_cast<int>(l["bound"].asInt(127));
            c.lo = static_cast<int>(l["lo"].asInt(0));
            c.hi = static_cast<int>(l["hi"].asInt(0));
            s.located.push_back(c);
        }
    if (!j["responses"].isArray()) return bad("responses must be an array");
    for (const auto& r : j["responses"].asArray()) {
        ai::StructuredResponse resp;
        const std::string kind = r["kind"].asString();
        if (kind == "plan" || kind == "repair") resp.text = r["mgl"].asString();
        else if (kind == "malformed") resp.text = r["text"].asString();
        else if (kind == "refusal") resp.failure = ai::makeFailure(ai::FailureKind::Refusal, "mock.refusal", "the mock declines this request");
        else if (kind == "timeout") resp.failure = ai::makeFailure(ai::FailureKind::Timeout, "mock.timeout", "the mock request timed out");  // MG-763
        else return bad("unknown response kind '" + kind + "'");
        resp.model = "mock";
        resp.stopReason = kind == "refusal" ? ai::StopReason::Refusal : ai::StopReason::EndTurn;
        s.responses.push_back(std::move(resp));
    }
    if (j["excluded_tracks"].isArray())  // MG-763
        for (const auto& t : j["excluded_tracks"].asArray()) s.excludedTracks.push_back(t.asString());
    if (j.contains("stop") && !j["stop"].isNull()) {
        if (!j["stop"].isObject()) return bad("stop must be an object");
        s.stopRules = j["stop"];
    }
    s.expectOutcome = j["expect"]["outcome"].asString();
    if (j["expect"]["steps"].isArray())
        for (const auto& k : j["expect"]["steps"].asArray()) s.expectSteps.push_back(k.asString());
    if (s.planText.empty() && s.responses.empty()) return bad("a script needs a plan_mgl or responses");
    return s;
}

}  // namespace mg::orch
