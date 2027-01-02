// MG-696 (R6-064): `studio song create` and `studio song status` (studio family mg.studio.cli/1). The studio's AI song
// flow (brief, plan, review, generate, approve; mg::composer::AiFlowStep) headless, through the same Qt-free calls the
// studio page makes (src/gui/ai_song_flow.cpp): composer::saveForDispatch, composer::planDraftFromBrief,
// orch::SongSessionPlanner::begin/receive/planOffline/adoptAndStart, composer::generationPlanText, and the studio's
// single compile path ws::compilePlan. Every write goes to the flow's draft branch `song-<brief sha12>`; main is never
// changed (promotion stays `studio branch promote`). Provider calls go only through MG-685 (resolveProvider,
// dispatchProvider: consent 8, budget 9, one call, failure 10; mock and replay only). Offline is the default; the
// offline plan after a provider failure is made only with --fallback offline and is announced in the result.
// Contract: specs/696-mg-696-headless-ai-song-flow-command/contracts/studio-song.md. Qt-free, network-free.
//
// Lead decision (reversible, recorded in plan.md Design 5/6): generate adopts the plan (durable Guided session, as the
// studio page) and commits the compiled generation plan with --seed on the draft branch; the role-proposal stage of the
// studio page stays a studio feature. Approve (--approve) records the person's decision in the flow record of the draft.
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "studio_core.h"
#include "studio_provider.h"
#include "studio_song_attempts.h"
#include "studio_song_launch.h"  // MG-2870

#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/song_layers.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/name_list.h"
#include "midigenesis/workspace/plan_bridge.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr std::size_t kMaxBriefFileBytes = 64 * 1024;
constexpr const char* kFlowKey = "studio.song";  // the flow record in the draft branch's checkpoint drafts
constexpr const char* kFlowSchema = "mg.studio.song/1";
constexpr const char* kSidecarSchema = "midigenesis.r6.brief_targets.v1";
constexpr const char* kOfflineDefault = "offline by default: no provider was selected (--provider)";
constexpr const char* kDefaultGenre = "synthwave";  // the lead composer's default profile

const std::vector<std::string>& stepNames() {
    static const std::vector<std::string> s = {"brief", "plan", "review", "generate", "approve"};
    return s;
}
int stepIndex(const std::string& name) {
    const auto& s = stepNames();
    const auto it = std::find(s.begin(), s.end(), name);
    return it == s.end() ? -1 : static_cast<int>(it - s.begin());
}

std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// An MGL section name for a sidecar section label ("Verse 1" -> VERSE_1), as the R6-004 songs name them.
std::string mglSectionName(const std::string& label) {
    std::string n;
    for (unsigned char c : label) {
        if (std::isalnum(c)) n += static_cast<char>(std::toupper(c));
        else if (!n.empty() && n.back() != '_') n += '_';
    }
    while (!n.empty() && n.back() == '_') n.pop_back();
    if (n.empty() || std::isdigit(static_cast<unsigned char>(n.front()))) n = "S_" + n;
    return n;
}

// ---------------- brief file ----------------
struct BriefInput {
    composer::SongBrief brief;
    std::optional<std::string> key;                     // sidecar key text, e.g. "C major"
    std::optional<std::vector<orch::PlanSection>> sections;  // sidecar sections
    std::string file, sha256, source;                   // file name only; source: brief_targets | brief
    std::string requestedGenre;  // the genre the file asks for (lower case), also a sidecar hint that is no profile
    // A sidecar genre hint that names a genre profile the planner knows (gen::genreProfiles) but the brief record does
    // not (composer briefs take the gen::genrePresets ids): planned with it, kept out of the saved brief.
    std::string planGenre;
};

Result<BriefInput> readBriefFile(const Json& params) {
    using RB = Result<BriefInput>;
    const Json& p = params["brief"];
    if (!p.isString() || p.asString().empty()) return RB::fail("studio.usage.brief", "name the brief file: --brief BRIEF.json");
    const std::string name = pathToUtf8(pathFromUtf8(p.asString()).filename());
    auto t = readText(p.asString(), kMaxBriefFileBytes + 1);
    if (!t.ok()) return RB::fail("studio.io.brief", "cannot read the brief file " + name + "; nothing was saved");
    if (t.value().size() > kMaxBriefFileBytes) return RB::fail("studio.validation.brief", "the brief file is larger than 64 KiB; nothing was saved");
    std::string text = t.value();
    if (text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
    auto j = Json::parse(text);
    if (!j.ok() || !j.value().isObject()) return RB::fail("studio.parse.brief", "the brief file is not a JSON object; nothing was saved");
    BriefInput in;
    in.file = name;
    in.sha256 = sha256Hex(t.value());
    const Json& d = j.value();
    if (d["schema"].isString() && d["schema"].asString() == composer::kBriefSchema) {
        auto b = composer::parseBrief(text);
        if (!b.ok()) return RB::fail("studio.parse.brief", "[" + b.error().code + "] " + b.error().message + "; nothing was saved");
        in.brief = b.value();
        in.source = "brief";
    } else if (d["schema"].isString() && d["schema"].asString() == kSidecarSchema) {
        // MG-3986: the key is read as the plan will read it, before anything is asked or saved. The reader of the targets knows
        // fewer ways to write a key ("F#m" is none), so it gets the plain form then; the brief keeps the person's text.
        Json plain = d;
        if (d["key"]["value"].isString()) {
            const std::string keyText = d["key"]["value"].asString();
            auto k = composer::planKeyFromText(keyText);
            if (!k.ok()) return RB::fail("studio.validation.brief", "key.value: " + k.error().message + "; nothing was saved");
            if (!analysis::adherenceTargetsFromJson(d).ok()) {
                Json key = d["key"];
                key["value"] = Json(k.value().tonic + " " + k.value().mode);
                plain["key"] = key;
            }
        }
        auto targets = analysis::adherenceTargetsFromJson(plain);
        if (!targets.ok()) return RB::fail("studio.parse.brief", "[" + targets.error().code + "] " + targets.error().message + "; nothing was saved");
        const auto& tg = targets.value();
        in.source = "brief_targets";
        in.brief.prompt = d["brief_id"].isString() ? "R6-004 brief " + d["brief_id"].asString() : std::string();
        if (tg.tempo) in.brief.tempo = *tg.tempo;
        if (tg.metre) in.brief.meter = composer::Meter{tg.metre->first, tg.metre->second};
        if (d["key"]["value"].isString()) in.key = d["key"]["value"].asString();
        const Json& hints = d["hints"];
        if (hints.isObject() && hints["genre"].isString() && !hints["genre"].asString().empty()) in.brief.genre = hints["genre"].asString();
        if (hints.isObject() && hints["mood"].isString() && !hints["mood"].asString().empty()) in.brief.mood = hints["mood"].asString();
        if (tg.sections) {
            std::vector<orch::PlanSection> ss;
            int sum = 0;
            for (const auto& s : *tg.sections) {
                if (s.bars < 1 || s.bars > 256)
                    return RB::fail("studio.validation.brief", "section '" + s.label + "' must have 1 to 256 bars; nothing was saved");
                ss.push_back(orch::PlanSection{mglSectionName(s.label), s.bars});
                sum += s.bars;
            }
            if (tg.lengthBars && *tg.lengthBars != sum)
                return RB::fail("studio.validation.brief", "the sections sum to " + std::to_string(sum) + " bars but length_bars is " +
                                                                std::to_string(*tg.lengthBars) + "; nothing was saved");
            if (!ss.empty()) in.sections = std::move(ss);
        }
    } else {
        return RB::fail("studio.parse.brief", std::string("the brief file needs schema ") + composer::kBriefSchema + " or " + kSidecarSchema +
                                                  "; nothing was saved");
    }
    if (params["layers"].isInt()) in.brief.layers = static_cast<int>(params["layers"].asInt());  // MG-3538: --layers wins over the file
    if (params["tuning"].isString()) in.brief.tuning = params["tuning"].asString();
    if (in.brief.genre) in.requestedGenre = lower(*in.brief.genre);
    // A sidecar genre is a hint: one that names no genre profile is not refused but announced (genre block, warning).
    if (in.source == "brief_targets" && in.brief.genre) {
        bool refused = false;
        for (const auto& issue : composer::briefIssues(in.brief)) refused = refused || issue.field == "genre";
        if (refused) {
            std::string wantId = in.requestedGenre;
            std::replace(wantId.begin(), wantId.end(), ' ', '_');
            for (const auto& g : gen::genreProfiles())  // the lead composer's own lookup (id or name)
                if (g.preset.id == wantId || lower(g.preset.name) == in.requestedGenre) in.planGenre = g.preset.id;
            in.brief.genre.reset();
        }
    }
    if (auto v = composer::validateBrief(in.brief); !v.ok())
        return RB::fail("studio.validation.brief", "[" + v.error().code + "] " + v.error().message + "; nothing was saved");
    if (composer::briefIsEmpty(in.brief) && !in.sections)
        return RB::fail("studio.validation.brief", "the brief is empty; nothing was saved");
    return in;
}

orch::PlanDraft baseDraft(const BriefInput& in) {
    orch::PlanDraft base = composer::planDraftFromBrief(in.brief);
    if (in.key) base.brief.key = *in.key;
    if (in.sections) {
        base.sections = *in.sections;
        base.defaults.sections = false;
        base.defaults.statedBars = 0;  // MG-4136: the given sections win over a length in bars in the text
    }
    if (!in.planGenre.empty()) base.brief.genre = in.planGenre;
    return base;
}

// The person's brief values on the reviewed plan (the studio's plan editor keeps the brief's key, tempo, metre and
// sections): returns the fields restored.
std::vector<std::string> restoreBrief(orch::PlanDraft& reviewed, const BriefInput& in) {
    std::vector<std::string> restored;
    if (in.brief.tempo && reviewed.brief.tempoBpm != static_cast<int>(*in.brief.tempo + 0.5)) {
        reviewed.brief.tempoBpm = static_cast<int>(*in.brief.tempo + 0.5);
        restored.push_back("tempo");
    }
    if (in.brief.meter && (reviewed.brief.meterNumerator != in.brief.meter->numerator || reviewed.brief.meterDenominator != in.brief.meter->denominator)) {
        reviewed.brief.meterNumerator = in.brief.meter->numerator;
        reviewed.brief.meterDenominator = in.brief.meter->denominator;
        restored.push_back("meter");
    }
    if (in.key && reviewed.brief.key != *in.key) {
        reviewed.brief.key = *in.key;
        restored.push_back("key");
    }
    if (in.sections && reviewed.sections != *in.sections) {
        reviewed.sections = *in.sections;
        restored.push_back("sections");
    }
    return restored;
}

// ---------------- genre block ----------------
// The genre the offline planner honours: the same two lead-composer calls SongSessionPlanner::planOffline makes (with
// the genre and mood, then without both when the lead composer refuses them), so a preset the planner drops is named.
std::string offlineGenreUsed(const orch::PlanDraft& base) {
    orch::CompositionBrief full;
    full.text = base.brief.prompt;
    full.tempo = static_cast<double>(base.brief.tempoBpm);
    full.meter = std::make_pair(base.brief.meterNumerator, base.brief.meterDenominator);
    if (base.brief.targetSeconds > 0) {
        full.durationSeconds = static_cast<double>(base.brief.targetSeconds);
    } else {
        int bars = 0;
        for (const auto& s : base.sections) bars += s.bars;
        if (bars > 0)
            full.durationSeconds = std::clamp(orch::estimatePlanSeconds(bars, base.brief.tempoBpm, base.brief.meterNumerator, base.brief.meterDenominator),
                                              2.0, 1200.0);
    }
    orch::CompositionBrief withNames = full;
    if (!base.brief.genre.empty()) withNames.genre = base.brief.genre;
    if (!base.brief.mood.empty()) withNames.mood = base.brief.mood;
    auto lead = orch::planComposition(withNames);
    if (!lead.ok()) lead = orch::planComposition(full);
    return lead.ok() ? lead.plan->genre : std::string();
}

Json genreBlock(const BriefInput& in, const std::string& used) {
    Json g = Json::object();
    const std::string& requested = in.requestedGenre;
    g["requested"] = requested;
    g["used"] = used;
    g["default"] = std::string(kDefaultGenre);
    g["fallback_announced"] = !requested.empty() && used != requested;
    Json avail = Json::array();
    for (const auto& id : gen::genreProfileIds()) avail.push(id);  // MG-4135: the one style list
    g["available"] = avail;
    return g;
}

// ---------------- flow record ----------------
std::string draftName(const std::string& briefHash) { return "song-" + briefHash.substr(0, 12); }

Result<std::optional<Json>> loadFlow(ws::WorkspaceService& svc, const std::string& draft) {
    auto bundle = ws::draftsToExtend(svc, draft);  // never an older record in place of a damaged one: it may not know of a paid answer
    if (!bundle.ok()) return bundle.error();
    auto text = bundle->get(kFlowKey);
    if (!text) return std::optional<Json>();
    auto j = Json::parse(*text);
    if (!j.ok() || !j.value().isObject()) return Error{"studio.song.record", "the flow record of " + draft + " is not readable"};
    return std::optional<Json>(j.value());
}

Status saveFlow(ws::WorkspaceService& svc, const std::string& draft, const Json& rec) {
    auto s = ws::saveDraft(svc, draft, kFlowKey, rec.dump());
    if (!s.ok()) return s.error();
    return Unit{};
}

std::optional<ws::BranchRecord> findBranch(ws::WorkspaceService& svc, const std::string& name) {
    auto bs = svc.branches();
    if (!bs.ok()) return std::nullopt;
    for (const auto& b : bs.value())
        if (b.name == name) return b;
    return std::nullopt;
}

R fail(const std::string& code, const std::string& message) { return R::fail(code, message); }

// An error of a library call mapped to the studio family: read-only and stale/lock refusals keep their workspace codes.
R mapped(const Error& e, const char* fallbackCode) {
    if (e.code.rfind("ws.", 0) == 0 || e.code.rfind("studio.", 0) == 0) return R(e);
    return fail(fallbackCode, "[" + e.code + "] " + e.message);
}

ai::StructuredResponse failedResponse(const Json& manifest, const Error& e) {
    ai::StructuredResponse r;
    r.ok = false;
    const std::string outcome = manifest["outcome"].asString();
    ai::FailureKind kind = ai::FailureKind::ServerError;
    if (outcome == "consent_required") kind = ai::FailureKind::ConsentRequired;
    else if (outcome == "budget_refused") kind = ai::FailureKind::SpendLimit;
    else if (e.code == "studio.provider.malformed_reply") kind = ai::FailureKind::MalformedResponse;
    else if (e.code == "studio.provider.timeout") kind = ai::FailureKind::Timeout;
    else if (e.code == "studio.provider.rate_limited") kind = ai::FailureKind::RateLimited;
    else if (e.code == "studio.provider.refusal") kind = ai::FailureKind::Refusal;
    else if (e.code == "studio.provider.reply_cut") kind = ai::FailureKind::LimitExceeded;  // MG-4205
    r.failure = ai::makeFailure(kind, e.code.substr(0, 64), "studio song create: " + e.code);
    return r;
}

// The reply text the planner reads: dispatchProvider passes only JSON object replies (MG-4205: one code fence already
// taken off), so a plan reply is the object {"mgl": "<MGL text>"}; any other object is handed over as its text (the
// planner refuses it with its reasons).
std::string planReplyText(const std::string& reply) {
    auto j = Json::parse(reply);
    if (j.ok() && j.value().isObject() && j.value()["mgl"].isString()) return j.value()["mgl"].asString();
    return reply;
}

// MG-4205: one entry of plan.replies, from the run manifest of a delivered reply.
Json replyTurnJson(const Json& manifest, int turn) {
    Json e = Json::object();
    e["turn"] = turn;
    e["stop_reason"] = manifest["stop_reason"].asString();
    e["fence_removed"] = manifest["fence_removed"].isBool() && manifest["fence_removed"].asBool();
    return e;
}

Json planJson(const orch::PlanAttemptView& v, const std::string& source) {
    Json p = Json::object();
    p["attempt"] = v.attempt;
    p["source"] = source;
    p["status"] = std::string(orch::llmPlanStatusName(v.status));
    p["text_sha256"] = v.mgl.empty() ? Json() : Json(sha256Hex(v.mgl));
    Json div = Json::array();
    for (const auto& d : v.divergences) div.push(orch::divergenceText(d, v.translation));
    p["divergences"] = div;
    if (v.lengthFit) p["length_fit"] = mgl::lengthFitText(*v.lengthFit);  // MG-1978: only when the plan does not fit
    if (!v.flags.empty()) p["flags"] = mgl::songFlagsJson(v.flags);  // MG-1982: these three only when there is something to say
    if (!v.translation.empty()) p["translation"] = orch::planTranslationJson(v.translation);
    if (const std::string used = orch::planValuesUsedText(v.translation); !used.empty()) p["from_plan"] = used;  // MG-1280 amendment 001
    if (const std::string added = orch::planAddedText(v.translation); !added.empty()) p["added"] = added;  // MG-3546 amendment 001
    if (!v.repair.empty()) p["repair"] = orch::planRepairJson(v.repair);
    if (!v.rejectedTurns.empty()) {  // MG-1980: the rejected model turns; the text itself is never printed
        Json turns = Json::array();
        for (const auto& t : v.rejectedTurns) {
            Json j = Json::object();
            j["turn"] = t.turn;
            Json codes = Json::array();
            for (const auto& c : t.codes) codes.push(Json(c));
            j["codes"] = codes;
            if (t.droppedCodes > 0) j["codes_dropped"] = t.droppedCodes;
            j["text_sha256"] = t.textHash.empty() ? Json() : Json(t.textHash);
            j["text"] = t.availability;
            turns.push(j);
        }
        p["rejected_turns"] = turns;
    }
    return p;
}

// ---------------- MG-4416: a plan that was paid for and stored, but not taken up ----------------
struct WaitingPlan {
    std::optional<orch::PlanAttemptView> plan;   // the newest stored plan of the flow that can be read
    std::string damaged;                         // no `plan`: the request whose stored plan can't be used
    std::string damagedWhy;                      // which check it failed
    std::optional<orch::PlanAttemptView> newer;  // a later request of the flow that brought no readable plan
};

// For a flow that has not reached the step "plan". The planner gives a stored plan without its text or its parts when they are
// missing here or don't match their fingerprint. A plan that was made for another brief than the flow's is not used either.
Result<WaitingPlan> waitingPlan(ws::WorkspaceService& svc, const std::string& draft, const Json& rec) {
    orch::SongSessionPlanner planner(svc);
    WaitingPlan out;
    for (const char* field : {"attempt", "set_aside"}) {
        if (!rec[field].isString()) continue;
        auto v = planner.attempt(rec[field].asString());
        if (!v.ok()) return v.error();
        if (!v.value()) continue;
        const bool stored = v.value()->status == orch::LlmPlanStatus::Proposed;
        const std::string why = v.value()->mgl.empty() ? "its text is missing in this copy of the song or doesn't match its fingerprint"
                                : !v.value()->draft    ? "its parts are missing in this copy of the song or don't match their fingerprint"
                                : draftName(v.value()->provenance.briefHash) != draft ? "it was made for another brief"
                                                                                      : "";
        if (stored && why.empty()) {
            out.plan = std::move(v).take();
            out.damaged.clear();
            out.damagedWhy.clear();
            return out;
        }
        if (stored && out.damaged.empty()) {
            out.damaged = v.value()->attempt;
            out.damagedWhy = why;
        }
        if (!out.newer) out.newer = std::move(v).take();
    }
    out.newer.reset();
    return out;
}

std::string withoutPlanText(const orch::PlanAttemptView& v) {
    switch (v.status) {
        case orch::LlmPlanStatus::ProviderFailed: return "failed";
        case orch::LlmPlanStatus::Refused: return "refused";
        case orch::LlmPlanStatus::Proposed: return "its plan can't be read";
        default: return "its outcome is unknown";
    }
}

void dropField(Json& rec, const char* field) {
    JsonObject kept = rec.asObject();
    kept.erase(field);
    rec = Json(std::move(kept));
}
void takeOffAbandoned(Json& rec, const std::string& attempt) {
    Json kept = Json::array();
    for (const auto& a : std::as_const(rec)["abandoned"].asArray())
        if (a.asString() != attempt) kept.push(a);
    rec["abandoned"] = kept;
}
void abandon(Json& rec, const std::string& attempt) {  // once each, the last one at the end
    takeOffAbandoned(rec, attempt);
    rec["abandoned"].push(attempt);
}

// ---------------- song create ----------------
// MG-4278: what the record of the flow says about engine swaps; nothing when it was made before that was recorded.
void copySwaps(const Json& record, Json& answer) {
    for (const char* key : {"engine_swap_count", "engine_swaps"})
        if (record.contains(key)) answer[key] = record[key];
}

// MG-4378: the refusal of a call that would write over notes an AI wrote, before anything is asked, booked or saved.
R refusedByAiNotes(Invocation& inv, const std::string& draft, const Json& rec, bool planWaits) {
    Json er = Json::object();
    er["draft"] = draft;
    er["step"] = rec["reached"].isString() ? rec["reached"].asString() : std::string();
    er["calls"] = 0;
    inv.errorResult = er;
    std::string message = "this song holds notes that an AI wrote, and this command would write over them; nothing was sent, booked or changed. "
                          "Start a new song folder, name a line without AI notes with --branch, or use the AI song flow in the studio, where each "
                          "change waits for your approval.";
    if (planWaits || (rec["source"].isString() && rec["source"].asString() == orch::kPlanSourceModel))
        message += " The plan of this flow is kept on " + draft + ": write it to a file with --until review --plan-out FILE --resume; nothing is sent.";
    return fail(ws::chartproj::kProtectedCode, message);
}

R cmdSongCreate(Invocation& inv) {
    if (inv.arrived) inv.arrived->on = true;  // MG-4363
    const Json& prm = inv.params;
    const std::string until = prm["until"].isString() ? prm["until"].asString() : std::string("approve");
    const int untilIdx = stepIndex(until);
    if (untilIdx < 0) return fail("studio.usage.until", "--until must be brief, plan, review, generate or approve; nothing was saved");
    const bool approve = prm["approve"].isBool() && prm["approve"].asBool();
    if (approve && until != "approve")
        return fail("studio.usage.approve", "--approve approves step 5 only; use it with --until approve (the default); nothing was saved");
    const bool resume = prm["resume"].isBool() && prm["resume"].asBool();
    const bool abandonUncertain = prm["abandon_uncertain"].isBool() && prm["abandon_uncertain"].asBool();
    const bool fallbackOffline = prm["fallback"].isString() && prm["fallback"].asString() == "offline";
    if (prm["fallback"].isString() && !fallbackOffline) return fail("studio.usage.fallback", "--fallback takes the value offline");
    const std::string givenUp = prm["abandon_stored_plan"].isString() ? prm["abandon_stored_plan"].asString() : std::string();  // MG-4416
    const std::string spec = prm["provider"].isString() ? prm["provider"].asString() : std::string("offline");
    // MG-1715: --lane offline runs the offline stages only; a provider is refused, never switched to. --out-dir DIR writes
    // DIR/song.mid and DIR/song.mgl at generate. Both checked before anything is saved or sent.
    const bool offlineLane = prm["lane"].isString();
    if (offlineLane && prm["lane"].asString() != "offline")
        return fail("studio.usage.lane", "--lane takes the value offline; nothing was saved");
    if (offlineLane && spec != "offline")
        return fail("studio.usage.lane", "--lane offline runs no provider stage; drop --provider " + spec + " or the lane; nothing was saved or sent");
    std::string outPath = prm["out"].isString() ? prm["out"].asString() : std::string();
    std::string planOutPath = prm["plan_out"].isString() ? prm["plan_out"].asString() : std::string();
    if (prm["out_dir"].isString()) {
        if (!outPath.empty() || !planOutPath.empty())
            return fail("studio.usage.out_dir", "--out-dir writes song.mid and song.mgl itself; drop --out and --plan-out; nothing was saved");
        if (untilIdx < stepIndex("generate"))
            return fail("studio.usage.out_dir", "--out-dir writes the song made at generate; use --until generate or approve; nothing was saved");
        const std::filesystem::path dir = pathFromUtf8(prm["out_dir"].asString());
        outPath = pathToUtf8(dir / "song.mid");
        planOutPath = pathToUtf8(dir / "song.mgl");
    }
    if (auto kept = inv.keepInputs({outPath, planOutPath}); !kept.ok())  // MG-4917: before anything is saved or sent
        return R(Error{kept.error().code, kept.error().message + "; nothing was saved or sent"});
    // MG-1406: --attempts N makes the reviewed plan at N seeds and keeps the best composite; checked before anything is saved.
    std::int64_t attemptCount = 1;
    if (!prm["attempts"].isNull()) {
        attemptCount = prm["attempts"].isNumber() ? prm["attempts"].asInt() : 0;
        if (attemptCount < 1 || attemptCount > 8) return fail("studio.usage.attempts", "--attempts must be a whole number from 1 to 8; nothing was saved");
        if (attemptCount > 1 && untilIdx < stepIndex("generate"))
            return fail("studio.usage.attempts", "--attempts makes the song several times at generate; use --until generate or approve; nothing was saved");
    }
    // MG-1544: a new song has the pad and bass guard (owner 2026-12-21); --guard-pad-bass false turns it off.
    const bool guard = prm["guard_pad_bass"].asBool(true);
    // MG-3793: --plan-prompt N picks the planner's prompt version; it shapes a request, so it needs a provider.
    orch::PlanPromptOptions promptOptions;
    const bool choosesPrompt = !prm["plan_prompt"].isNull();
    if (choosesPrompt) {
        if (!prm["plan_prompt"].isNumber() || !orch::isPlanPromptVersion(prm["plan_prompt"].asInt()))
            return fail("studio.usage.plan_prompt", "--plan-prompt must be a whole number from 1 to " + std::to_string(orch::kPlanPromptVersionLast) +
                                                        "; nothing was saved or sent");
        if (spec == "offline")
            return fail("studio.usage.plan_prompt", "--plan-prompt changes the request to a model; add --provider (the offline planner reads no prompt); nothing was saved");
        promptOptions.version = static_cast<int>(prm["plan_prompt"].asInt());
    }
    // MG-1279: --accept-plan-value FIELD (repeatable): take the plan's value for exactly the named conflict fields.
    // Checked before anything is saved or sent; an unknown name is refused, naming it.
    std::vector<std::string> accept;
    if (prm["accept_plan_value"].isArray()) {
        const auto& known = orch::acceptPlanValueFields();
        std::string knownText;
        for (const auto& k : known) knownText += (knownText.empty() ? "" : ", ") + k;
        for (const auto& v : prm["accept_plan_value"].asArray()) {
            const std::string f = v.isString() ? v.asString() : std::string();
            if (std::find(known.begin(), known.end(), f) == known.end())
                return fail("studio.usage.accept_plan_value", "--accept-plan-value '" + f + "' is not a plan field that can be accepted (accepted: " +
                                                                  knownText + "); nothing was saved or sent");
            if (std::find(accept.begin(), accept.end(), f) == accept.end()) accept.push_back(f);
        }
    }

    auto brief = readBriefFile(prm);
    if (!brief.ok()) return R(brief.error());
    const BriefInput& in = brief.value();
    auto provider = resolveProvider(spec);  // unknown or unavailable providers refuse before anything is saved
    if (!provider.ok()) return R(provider.error());
    ResolvedProvider& prov = provider.value();
    if (prov.provider)
        if (auto no = refusedAsPrivate(inv)) return R(*no);  // MG-4338: before anything is saved

    ws::WorkspaceService& svc = inv.service;
    const std::string briefHash = composer::briefHash(in.brief);
    const std::string draft = draftName(briefHash);
    const std::string target = inv.branch();
    std::optional<Json> record;
    const auto placesOk = [&]() -> Status {  // MG-4834: before a draft is stored or a provider is asked
        if (untilIdx < stepIndex("review")) return okStatus();
        const bool makesFiles = untilIdx >= stepIndex("generate");  // MG-4378: with --until review only the plan's file is written
        if (makesFiles && !outPath.empty() && !planOutPath.empty() && isSameFile(pathFromUtf8(outPath), pathFromUtf8(planOutPath)))
            return Status::fail("studio.usage.same_output", "--out and --plan-out name the same file; give each its own name; nothing was changed");
        for (const std::string& path : {makesFiles ? outPath : std::string(), planOutPath})
            if (!path.empty())
                if (auto place = inv.checkOutputPlace(path, true); !place.ok()) return place;
        return okStatus();
    };
    const auto existing = findBranch(svc, draft);
    if (existing) {
        auto rec = loadFlow(svc, draft);
        if (!rec.ok()) return R(rec.error());
        record = rec.value();
        if (record && !resume)
            return fail("studio.song.exists", "the flow of this brief already exists on draft branch " + draft +
                                                  "; add --resume to continue it (nothing was changed)");
    }
    const int reachedBefore = record && (*record)["reached"].isString() ? stepIndex((*record)["reached"].asString()) : -1;
    const auto refuse = [&](const char* code, const std::string& attempt, const std::string& message) {
        Json er = Json::object();
        er["draft"] = draft;
        er["attempt"] = attempt.empty() ? Json() : Json(attempt);
        inv.errorResult = er;
        return fail(code, message);
    };
    // MG-4416: a plan by a model that this flow has stored, but never taken up. --resume takes it up and sends nothing; only its own ID
    // (--abandon-stored-plan) lets a new request, which costs again, pass it by.
    WaitingPlan waiting;
    if (record && reachedBefore < stepIndex("plan")) {
        auto w = waitingPlan(svc, draft, *record);
        if (!w.ok()) return R(w.error());
        waiting = std::move(w).take();
    }
    if (!givenUp.empty() && (!waiting.plan || waiting.plan->attempt != givenUp))
        return refuse("studio.song.plan_stored", waiting.plan ? waiting.plan->attempt : std::string(),
                      (waiting.plan ? "no plan with this ID waits; the one that waits is " + waiting.plan->attempt : std::string("no stored plan waits in this song")) +
                          "; nothing was sent");
    if (waiting.plan && givenUp.empty() && abandonUncertain && untilIdx >= stepIndex("plan"))
        return refuse("studio.song.plan_stored", waiting.plan->attempt,
                      "a paid plan is stored in this song (request " + waiting.plan->attempt +
                          ") and not used yet; nothing was sent. Run the command with --resume alone to take it up free, or with --abandon-stored-plan " +
                          waiting.plan->attempt + " to give this paid plan up and ask for another one, which costs again");
    const bool takesUp = waiting.plan && givenUp.empty() && untilIdx >= stepIndex("plan");
    // MG-4378: the plan is asked for and booked before the song is made, so a song that can't be made is refused first.
    const bool asksForPlan = prov.provider && !takesUp && reachedBefore < stepIndex("plan") && untilIdx >= stepIndex("plan");
    if (const bool makesSong = reachedBefore < stepIndex("generate") && untilIdx >= stepIndex("generate"); asksForPlan || makesSong)
        if (auto start = svc.snapshot(existing ? draft : target); start.ok() && ws::chartproj::holdsAiNotes(start->envelope.score))
            return refusedByAiNotes(inv, draft, record.value_or(Json::object()), waiting.plan.has_value());
    if (auto place = placesOk(); !place.ok()) return R(place.error());
    if (!existing) {
        // MG-1379: a new flow that will ask a provider for its plan checks consent and budget first (read-only, the same
        // check and error as the send), so a refused launch leaves no draft branch, flow record or saved brief.
        if (asksForPlan) {
            orch::PlanPromptOptions firstAsk = promptOptions;
            firstAsk.markDefaults = true;  // MG-1965: a new flow's record is "marked" (set below)
            const std::string model = prm["model"].isString() ? prm["model"].asString() : std::string(kDefaultRequestModel);
            const std::string session = prm["session"].isString() ? prm["session"].asString() : std::string(kDefaultBudgetSession);
            const orch::PlanDraft first = baseDraft(in);
            const ai::StructuredRequest probe = orch::llmPlanRequest(first, model, orch::planTokensForLayers(first.brief.layers), {}, firstAsk);
            // A brief that is marked private keeps its own refusal at the send (MG-4338), whatever consent says.
            const bool toldPrivate = refusedAsPrivate(inv, probe.turns.empty() ? std::string_view() : std::string_view(probe.turns.front().text)).has_value();
            if (auto no = toldPrivate ? std::nullopt : launchRefusal(inv, prov, probe, session, 0)) {
                Json er = Json::object();
                er["draft"] = draft;
                er["step"] = "brief";
                er["calls"] = 0;
                er["replies"] = Json::array();
                er["fallback"] = Json::object();
                er["fallback"]["used"] = false;
                er["fallback"]["reason"] = no->error.message;
                er["prerequisites"] = launchPrerequisites(prov.name, no->outcome == "consent_required" ? "consent" : "budget", no->error.code, false);
                er["fallback"]["reason_code"] = no->error.code;
                inv.errorResult = er;
                return R(no->error);
            }
        }
        auto created = svc.createBranch(draft, ws::BranchKind::Draft, target, ws::Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));
        if (!created.ok()) return R(created.error());
    }
    Json rec = record.value_or(Json::object());
    if (!record) {
        rec["schema"] = std::string(kFlowSchema);
        rec["reached"] = Json();
        rec["abandoned"] = Json::array();
        rec["plan_defaults"] = "marked";  // MG-1965: new flows send unstated tempo and metre as marked defaults
    }
    // MG-1965 (new songs only): a flow record without the field was made before the marks and keeps its request text.
    promptOptions.markDefaults = rec["plan_defaults"].isString() && rec["plan_defaults"].asString() == "marked";
    if (!accept.empty() && reachedBefore >= 3)
        return fail("studio.usage.accept_plan_value", "the plan of " + draft + " was already adopted with its recorded decisions (see studio song status); "
                                                      "--accept-plan-value cannot change it; nothing was changed");
    if (choosesPrompt && (reachedBefore >= 1 || takesUp))
        return fail("studio.usage.plan_prompt", "the plan of " + draft + " was already made; --plan-prompt cannot change it; nothing was changed");

    const orch::PlanDraft base = baseDraft(in);
    Json out = Json::object();
    out["draft"] = draft;
    if (choosesPrompt) out["plan_prompt"] = promptOptions.version;  // MG-3793
    out["brief_sha256"] = briefHash;
    out["brief_file"] = Json::object();
    out["brief_file"]["file"] = in.file;
    out["brief_file"]["sha256"] = in.sha256;
    out["brief_file"]["source"] = in.source;
    out["seed"] = Json(inv.seed.value_or(1));
    if (base.brief.layers != 0) {  // MG-3538
        out["layers"] = Json::object();
        out["layers"]["chosen"] = base.brief.layers;
        out["layers"]["plan_max_tokens"] = orch::planTokensForLayers(base.brief.layers);
        out["layers"]["cost"] = "none: this command reaches no paid model";
    }
    out["resumed"] = reachedBefore >= 0;
    out["calls"] = 0;
    out["fallback"] = Json::object();
    out["fallback"]["used"] = false;
    out["fallback"]["reason"] = Json();
    if (prov.provider) {
        Json pj = Json::object();
        pj["class"] = prov.providerClass;
        pj["name"] = prov.name;
        pj["is_mock"] = true;  // mock and replay only (MG-685): never a real model
        out["provider"] = pj;
    }
    int calls = 0;
    auto finish = [&](const std::string& reached, const std::string& outcome) -> R {
        if (offlineLane) {  // MG-1715
            Json lane = Json::object();
            lane["name"] = "offline";
            Json run = Json::array();
            for (int i = 0; i <= stepIndex(reached); ++i) run.push(stepNames()[static_cast<std::size_t>(i)]);
            lane["stages_run"] = run;
            Json skipped = Json::array();
            auto skip = [&skipped](const char* stage, const char* reason) {
                Json e = Json::object();
                e["stage"] = stage;
                e["reason"] = reason;
                skipped.push(e);
            };
            skip("provider_plan_request", "the offline lane makes the plan with the built-in offline planner; no provider is asked");
            skip("provider_plan_repair", "no provider answer to repair; the offline plan is checked by the compiler");
            skip("role_proposals", "this command makes the song from the plan and runs no role");
            lane["stages_skipped"] = skipped;
            lane["outbound_connections"] = 0;
            out["lane"] = lane;
        }
        out["step"] = reached;
        out["outcome"] = outcome;
        out["calls"] = calls;
        out["abandoned"] = rec["abandoned"];
        return out;
    };
    auto saveRec = [&](const std::string& reached) -> Status {
        rec["reached"] = reached;
        return saveFlow(svc, draft, rec);
    };

    ws::IdGenerator& ids = inv.ids ? *inv.ids : ws::processIdGenerator();
    orch::SongSessionPlanner planner(svc, ids, inv.now ? orch::SongSessionPlanner::Clock(inv.now) : orch::SongSessionPlanner::Clock());
    planner.setPromptOptions(promptOptions);

    // ---- 1. brief: saved before anything is asked ----
    if (reachedBefore < 0) {
        auto ticket = composer::saveForDispatch(svc, draft, in.brief);
        if (!ticket.ok()) return mapped(ticket.error(), "studio.validation.brief");
        rec["brief_ticket"] = ticket->hash;
        if (auto s = saveRec("brief"); !s.ok()) return R(s.error());
    }
    if (untilIdx == 0) return finish("brief", "reached");

    // ---- 2. plan ----
    std::optional<orch::PlanAttemptView> view;
    std::string genreUsed;
    if (takesUp) {  // MG-4416 FR-001: nothing is asked, sent or booked
        std::string said = "the stored plan of request " + waiting.plan->attempt + (inv.dryRun ? " would be taken up; nothing is sent" : " was taken up; nothing was sent");
        if (waiting.newer) {
            said += "; the newer request " + waiting.newer->attempt + " brought no plan (" + withoutPlanText(*waiting.newer) + ") and was not resent";
            abandon(rec, waiting.newer->attempt);
            dropField(rec, "replies");  // the newer request's
        }
        rec["attempt"] = waiting.plan->attempt;
        rec["source"] = waiting.plan->provenance.source;
        rec["fallback"] = out["fallback"];
        dropField(rec, "set_aside");
        takeOffAbandoned(rec, waiting.plan->attempt);
        if (auto s = saveRec("plan"); !s.ok())
            return fail(s.error().code, s.error().message + "; the song could not note that the stored plan of request " + waiting.plan->attempt +
                                            " is used. Nothing was sent and the plan stays in the song: give the same command with --resume again");
        inv.warnings.push_back(said);
    } else if (reachedBefore < 1) {
        if (waiting.plan) {  // MG-4416: --abandon-stored-plan names it (checked above); it goes on waiting until a newer plan is there
            rec["set_aside"] = waiting.plan->attempt;
            abandon(rec, waiting.plan->attempt);
            if (waiting.newer) {
                abandon(rec, waiting.newer->attempt);
                inv.warnings.push_back("the newer request " + waiting.newer->attempt + " brought no plan (" + withoutPlanText(*waiting.newer) + ") and was not resent");
            }
        } else if (rec["attempt"].isString()) {
            // Resume rule: an attempt of this flow whose outcome is unknown is never resent or replaced silently.
            auto prev = planner.attempt(rec["attempt"].asString());
            if (!prev.ok()) return R(prev.error());
            std::string id, why;
            if (prev.value() && prev.value()->status == orch::LlmPlanStatus::Uncertain) {
                id = prev.value()->attempt;
                why = "plan request " + id + " was recorded but its outcome is unknown; nothing was resent. Add --abandon-uncertain to record it as abandoned and ask again";
            } else if (prev.value() && prev.value()->status == orch::LlmPlanStatus::Refused &&
                       std::as_const(rec)["refused_plan"]["attempt"].asString() != prev.value()->attempt) {
                // MG-4363 FR-010: the planner stored the refusal of a paid plan, but this flow could not record it (a full
                // disk). A refusal that the flow recorded (refused_plan) is asked again on a rerun, as before.
                id = prev.value()->attempt;
                why = "plan request " + id + " was answered with a plan that was refused, and this song flow could not record that; nothing was resent. Add "
                      "--abandon-uncertain to record it as abandoned and ask again (a new request, booked and paid again)";
            } else if (!waiting.damaged.empty()) {  // MG-4416 FR-003
                id = waiting.damaged;
                why = "the stored plan of request " + id + " can't be used: " + waiting.damagedWhy + "; nothing was sent. "
                      "Use a copy of the song that still holds it, or add --abandon-uncertain to ask again (a new request, booked and paid again)";
            }
            if (!id.empty() && !abandonUncertain) return refuse("studio.song.uncertain", id, why);
            if (!id.empty()) abandon(rec, id);
            dropField(rec, "set_aside");
        }
        std::optional<orch::LlmPlanOutcome> outcome;
        std::string fallbackReason;
        if (!prov.provider) {
            auto o = planner.planOffline(base, briefHash, orch::FallbackAnnouncement{kOfflineDefault, true});
            if (!o.ok()) return mapped(o.error(), "studio.song.plan");
            outcome = o.value();
            out["fallback"]["reason"] = std::string(kOfflineDefault);
        } else {
            // MG-4149: the person's private name list; one that cannot be read stops the request before it is recorded.
            auto list = ws::readNameList();
            if (!list.ok()) {
                Json er = Json::object();
                er["draft"] = draft;
                er["step"] = "brief";
                er["calls"] = 0;
                er["fallback"] = Json::object();
                er["fallback"]["used"] = false;
                er["fallback"]["reason"] = "the name list cannot be read";
                inv.errorResult = er;
                return fail("studio.validation.name_list", list.error().message);
            }
            if (list.value().present) out["names_checked"] = static_cast<std::int64_t>(list.value().names.size());
            planner.setArtistDenyList(std::move(list.value().names));
            const std::string model = prm["model"].isString() ? prm["model"].asString() : std::string(kDefaultRequestModel);
            const std::string session = prm["session"].isString() ? prm["session"].asString() : std::string(kDefaultBudgetSession);
            orch::PlanProviderLabel who = orch::labelOf(*prov.provider, model);
            // MG-4416: a second payment is said before anything is booked, also with --json.
            if (const std::string passed = waiting.plan ? waiting.plan->attempt : waiting.damaged; !passed.empty() && !inv.dryRun) {
                const std::string line = "the stored paid plan of request " + passed + " is not used: a new request follows, which is booked and paid again. "
                                         "The stored plan stays in the song";
                if (inv.err) *inv.err << line << std::endl;
                else inv.warnings.push_back(line);
            }
            auto ask = planner.begin(base, briefHash, who, orch::planTokensForLayers(base.brief.layers));  // the request is recorded before the send
            if (!ask.ok())
                return ask.error().code == ws::kPartReadCode ? fail(ask.error().code, ask.error().message + "; nothing was sent") : R(ask.error());  // MG-5313
            orch::PlanAsk a = std::move(ask).take();
            rec["attempt"] = a.attempt;
            if (auto s = saveFlow(svc, draft, rec); !s.ok()) return R(s.error());
            Error failure{"", ""};
            bool uncertain = false;
            std::string failureOutcome;  // provider_failure | cut | consent_required | budget_refused
            Json replies = Json::array();   // MG-4205: one {turn, stop_reason, fence_removed} per delivered reply
            Json received;                  // MG-4205: the text of a cut reply, kept and named
            for (int turn = 0; turn <= orch::kMaxLlmPlanRepairTurns && !outcome; ++turn) {
                Json manifestOnError;
                std::string receivedText;
                auto d = dispatchProvider(inv, prov, a.request, session, &manifestOnError,
                                          {"system", "user_text", "assistant_text"}, &receivedText);  // MG-1281: repair turns resend the reply
                if (!d.ok()) {
                    calls += manifestOnError["provider_calls"].isInt() ? static_cast<int>(manifestOnError["provider_calls"].asInt()) : 0;
                    failure = d.error();
                    failureOutcome = manifestOnError["outcome"].asString();
                    if (manifestOnError["stop_reason"].isString()) replies.push(replyTurnJson(manifestOnError, turn));
                    if (failureOutcome == "cut") {  // MG-4205, MG-4131 FR-014: the raw reply is never stored in the song
                        received = receivedReply(manifestOnError, receivedText, turn);
                        failure = Error{failure.code, failure.message + cutReplyNote(received)};  // the runner returns the text (MG-4363)
                    } else if (failure.code == "studio.provider.malformed_reply" && inv.arrived && !inv.arrived->replies.empty()) {
                        failure = Error{failure.code, failure.message + cutReplyNote(Json::object())};  // MG-4363: prose is returned too
                    }
                    uncertain = manifestOnError["delivery"].isString() && manifestOnError["delivery"].asString() == "uncertain";
                    if (!uncertain) {  // the attempt is closed as failed; an uncertain one stays open (outcome unknown)
                        auto st = planner.receive(a, failedResponse(manifestOnError, failure));
                        if (!st.ok()) inv.warnings.push_back("the failed plan request could not be closed: " + st.error().code);
                    }
                    break;
                }
                if (d->manifest["outcome"].asString() == "would_send") {  // dry run: nothing was sent
                    out["plan"] = Json::object();
                    out["plan"]["attempt"] = a.attempt;
                    out["plan"]["source"] = "model";
                    out["plan"]["status"] = "would_send";
                    out["prerequisites"] = launchPrerequisites(prov.name, "");  // MG-2870
                    return finish("brief", "would_send");
                }
                ++calls;
                replies.push(replyTurnJson(d->manifest, turn));
                ai::StructuredResponse reply;
                reply.ok = true;
                reply.text = planReplyText(d->reply);
                reply.providerName = prov.name;
                reply.isMock = true;
                // MG-4363: a plan the planner refused could not have served, however this ends: also when the refusal or the
                // repair request cannot be stored, or when the repair turn is never sent.
                const auto markRefused = [&] {
                    if (a.replyRefused && inv.arrived) inv.arrived->refuseLast();
                };
                auto st = [&] {
                    try {
                        return planner.receive(a, reply);
                    } catch (...) {
                        markRefused();
                        throw;
                    }
                }();
                markRefused();
                if (!st.ok()) return R(st.error());
                if (st->status == orch::LlmPlanStatus::NeedsRepair) continue;  // one repair turn, the planner's bound
                outcome = st->outcome;
                if (inv.arrived && outcome && outcome->status == orch::LlmPlanStatus::Proposed) inv.arrived->storedPlan = draft;  // MG-4416 FR-008
            }
            rec["replies"] = replies;  // MG-4205
            if (received.isObject()) {
                // MG-4131 FR-014: the song keeps only the facts of the cut reply, never its text (the studio CLI has no
                // transcript store; the result returns the text once).
                Json facts = Json::object();
                facts["cut"] = true;
                facts["stop_reason"] = received["stop_reason"];
                facts["bytes"] = received["bytes"];
                facts["sha256"] = received["sha256"];
                facts["turn"] = received["turn"];
                rec["cut_reply"] = facts;
                if (auto s = saveFlow(svc, draft, rec); !s.ok()) return R(s.error());
            }
            if (!outcome) {
                // Only a provider failure (a cut reply included, MG-4205) may continue offline; consent and budget
                // refusals (nothing sent) and an uncertain delivery (outcome unknown) never do.
                if (uncertain || !fallbackOffline || (failureOutcome != "provider_failure" && failureOutcome != "cut")) {
                    Json er = Json::object();
                    er["draft"] = draft;
                    er["step"] = "brief";
                    er["calls"] = calls;
                    er["attempt"] = a.attempt;
                    er["replies"] = replies;                       // MG-4205
                    if (received.isObject()) er["received"] = received;
                    er["fallback"] = Json::object();
                    er["fallback"]["used"] = false;
                    er["fallback"]["reason"] = failure.message;
                    if (failureOutcome == "consent_required" || failureOutcome == "budget_refused") {  // MG-2870
                        // MG-1379: the refused item and the fallback block name the error's own code beside the prose.
                        er["prerequisites"] = launchPrerequisites(prov.name, failureOutcome == "consent_required" ? "consent" : "budget", failure.code);
                        er["fallback"]["reason_code"] = failure.code;
                    }
                    inv.errorResult = er;
                    return R(failure);
                }
                fallbackReason = "the plan request failed (" + failure.code + ")";
                if (inv.arrived && !inv.arrived->unaccounted().empty()) {  // MG-4205, MG-4363: the reply stays named
                    // The runner puts it into whichever result the command ends with (this one, or a later error's), so
                    // it is not marked as in this result.
                    const bool wasCut = inv.arrived->unaccounted().back()->kind == "cut";
                    inv.warnings.push_back(wasCut ? "the plan reply was cut off and not used; its text is in this result as received.text and is not kept in the song"
                                                  : "the plan reply was not used; its text is in this result as received.text and is not kept in the song");
                } else if (received.isObject()) {  // MG-4205: called without a runner
                    out["received"] = received;
                    inv.warnings.push_back("the plan reply was cut off and not used; its text is in this result as received.text and is not kept in the song");
                }
            } else if (outcome->status == orch::LlmPlanStatus::Refused) {
                std::string codes;
                for (const auto& r : outcome->reasons) codes += (codes.empty() ? "" : ", ") + r.code;
                // MG-2870: the refused plan, re-opened by `studio song status` at its located error.
                rec["refused_plan"] = refusedPlanJson(*outcome, a.repairTurns);
                if (auto s = saveFlow(svc, draft, rec); !s.ok()) return R(s.error());
                if (!fallbackOffline) {
                    Json er = Json::object();
                    er["draft"] = draft;
                    er["step"] = "brief";
                    er["calls"] = calls;
                    er["attempt"] = outcome->attempt;
                    er["fallback"] = Json::object();
                    er["fallback"]["used"] = false;
                    er["fallback"]["reason"] = "the model's plan was refused: " + codes;
                    er["refused_plan"] = rec["refused_plan"];  // MG-2870
                    if (list.value().present) er["names_checked"] = out["names_checked"];  // MG-4149
                    auto head = svc.snapshot(draft);
                    er["retained"] = retainedJson(draft, rec["reached"].isString() ? rec["reached"].asString() : std::string(),
                                                  head.ok() ? head->revision.id.str() : std::string());
                    inv.errorResult = er;
                    return fail("studio.song.plan", "the model's plan was refused after one repair turn (" + codes +
                                                        "); add --fallback offline to continue with the built-in planner");
                }
                fallbackReason = "the model's plan was refused after one repair turn: " + codes;
                outcome.reset();
            }
            if (!outcome) {
                auto o = planner.planOffline(base, briefHash, orch::FallbackAnnouncement{fallbackReason, true});
                if (!o.ok()) return mapped(o.error(), "studio.song.plan");
                outcome = o.value();
                out["fallback"]["used"] = true;
                out["fallback"]["reason"] = fallbackReason;
                inv.warnings.push_back("offline fallback (announced): " + fallbackReason);
            }
        }
        rec["attempt"] = outcome->attempt;
        rec["source"] = outcome->provenance.source;
        rec["fallback"] = out["fallback"];
        dropField(rec, "set_aside");
        if (auto s = saveRec("plan"); !s.ok()) return R(s.error());
        // MG-4363: from here the song keeps the plan made from the replies; a later error names the draft instead.
        if (inv.arrived && outcome->provenance.source == orch::kPlanSourceModel) inv.arrived->keep(draft);
    } else {
        out["fallback"] = rec["fallback"].isObject() ? rec["fallback"] : out["fallback"];
    }
    {
        auto v = planner.attempt(rec["attempt"].asString());
        if (!v.ok()) return R(v.error());
        if (!v.value() || !v.value()->draft) return fail("studio.song.record", "the plan attempt of " + draft + " is not stored");
        view = v.value();
    }
    const std::string source = rec["source"].asString();
    out["plan"] = planJson(*view, source);
    if (takesUp) {
        out["plan"]["taken_up"] = true;
        out["plan"]["reply_count"] = rec["replies"].isArray() ? Json(static_cast<std::int64_t>(rec["replies"].size())) : Json("unknown");
    }
    if (rec["replies"].isArray()) out["plan"]["replies"] = rec["replies"];  // MG-4205
    if (mgl::countsApart(view->flags)) inv.warnings.push_back("the plan is valid, but it is not counted as a success: " + mgl::songFlagsText(view->flags));  // MG-1982
    genreUsed = source == orch::kPlanSourceOffline ? offlineGenreUsed(base) : (in.brief.genre ? lower(*in.brief.genre) : !in.planGenre.empty() ? in.planGenre : std::string(kDefaultGenre));
    if (!in.requestedGenre.empty() && !in.brief.genre && in.planGenre.empty())
        inv.warnings.push_back("the brief's genre hint '" + in.requestedGenre + "' names no genre profile of this build; the plan used '" + genreUsed + "'");
    out["genre"] = genreBlock(in, genreUsed);
    if (out["genre"]["fallback_announced"].asBool() && (in.brief.genre || !in.planGenre.empty()))
        inv.warnings.push_back("genre '" + out["genre"]["requested"].asString() + "' was not honoured by the offline planner; it used '" + genreUsed + "'");
    // MG-4136: a length the plan does not follow is announced: the stored brief's note, or bar counts not read as a length.
    for (std::string note : {composer::readingNote(in.brief), composer::lengthNote(in.brief)})
        if (!note.empty()) inv.warnings.push_back(note.rfind("note: ", 0) == 0 ? note.substr(6) : note);
    for (const std::string& note : composer::requestNotes(in.brief)) inv.warnings.push_back(note);  // MG-4134: refusals, corrections
    // MG-886: a tempo phrase of the prose that could not be used is announced, never defaulted silently.
    if (!in.brief.tempo)
        for (const composer::TempoPhrase& p : composer::tempoPhrasesNotUsed(in.brief.prompt))
            inv.warnings.push_back("tempo phrase '" + p.text + "' not used (outside " + std::to_string(static_cast<int>(composer::kMinBriefTempo)) + ".." +
                                   std::to_string(static_cast<int>(composer::kMaxBriefTempo)) + " BPM); the plan uses " +
                                   std::to_string(view->draft->brief.tempoBpm) + " BPM");
    // MG-4264: the words that the built-in planner could not use; what a model made of the text is not known here.
    if (source == orch::kPlanSourceOffline && in.source == "brief")
        if (const auto words = composer::unusedBriefWords(in.brief); !words.empty()) {
            Json list = Json::array();
            for (const auto& w : words) list.push(Json(w));
            out["unused_words"] = list;
            inv.warnings.push_back(composer::unusedWordsText(words));
        }
    if (untilIdx == 1) return finish("plan", "reached");

    // ---- 3. review: the person's brief values on the plan; the generation plan must validate ----
    orch::PlanDraft reviewed = *view->draft;
    auto restored = restoreBrief(reviewed, in);
    // MG-1279: one decision per plan-versus-brief conflict; the flags of this call decide, else the list recorded at an
    // earlier review of this flow (none: every conflict keeps the brief's value).
    if (accept.empty() && !prm["accept_plan_value"].isArray() && rec["accept_plan_value"].isArray())
        for (const auto& v : rec["accept_plan_value"].asArray()) accept.push_back(v.asString());
    auto decided = orch::planValueDecisions(view->divergences, accept);
    if (!decided.ok())  // MG-4834: the plan of this very command may be stored already
        return fail("studio.usage.accept_plan_value",
                    decided.error().message + (inv.dryRun || !inv.inputPath.empty() ? "; nothing was changed" : "; the plan stays on draft " + draft + " and no song was made"));
    std::vector<orch::PlanValueDecision> decisions = std::move(decided).take();
    reviewed = orch::applyPlanValueDecisions(reviewed, view->divergences, decisions);
    for (const auto& f : accept) {
        const bool conflict = std::any_of(view->divergences.begin(), view->divergences.end(), [&](const orch::PlanDivergence& d) { return d.field == f; });
        if (!conflict) inv.warnings.push_back("--accept-plan-value " + f + ": the plan has no " + f + " conflict with the brief; nothing changed");
    }
    Json acceptJson = Json::array();
    for (const auto& f : accept) acceptJson.push(f);
    out["plan"]["decisions"] = orch::planValueDecisionsJson(decisions);
    auto genText = composer::generationPlanText(view->mgl, reviewed);
    Json notRestored = Json::array();
    if (!genText.ok() && std::find(restored.begin(), restored.end(), "sections") != restored.end()) {
        // The brief's section list cannot be used in this plan (its tracks name another section, or two rows have the same
        // name; the studio's plan editor shows the same refusal): the plan's sections are kept and the result says why.
        const std::string why = genText.error().message;
        reviewed.sections = view->draft->sections;
        restored.erase(std::find(restored.begin(), restored.end(), "sections"));
        genText = composer::generationPlanText(view->mgl, reviewed);
        if (genText.ok()) {
            Json nr = Json::object();
            nr["field"] = "sections";
            nr["reason"] = why;
            notRestored.push(nr);
            inv.warnings.push_back("the brief's sections were not applied to the plan (" + why + "); the plan's sections were kept");
        }
    }
    // The person approved this plan already, perhaps in the studio with other values: the song is made from what was
    // approved, never from the values of this call (MG-3985's rule on this route).
    if (view->adoptedPlan && reachedBefore < 3) {
        auto approved = orch::PlanEditor(svc).load(*view->adoptedPlan);
        if (!approved.ok()) return mapped(approved.error(), "studio.song.plan");
        auto text = composer::generationPlanText(view->mgl, approved->draft);
        if (!text.ok() || !genText.ok() || text.value() != genText.value()) {
            if (prm["accept_plan_value"].isArray())
                return fail("studio.usage.accept_plan_value", "the plan of " + draft + " was already approved with other values; --accept-plan-value cannot "
                                                              "change it; nothing was changed");
            const orch::PlanDraft& kept = approved->draft;
            std::erase_if(restored, [&](const std::string& f) {
                return f == "tempo" ? kept.brief.tempoBpm != reviewed.brief.tempoBpm
                     : f == "key"   ? kept.brief.key != reviewed.brief.key
                     : f == "meter" ? kept.brief.meterNumerator != reviewed.brief.meterNumerator || kept.brief.meterDenominator != reviewed.brief.meterDenominator
                                    : kept.sections != reviewed.sections;
            });
            reviewed = kept;
            genText = std::move(text);
            out["plan"]["decisions"] = orch::planValueDecisionsJson(view->planValueDecisions);
            inv.warnings.push_back("this plan was already approved with other values than this command gives; the song is made from the approved plan");
        }
        if (view->approvedRun)  // MG-3985: the roles of the approval belong to the studio
            inv.warnings.push_back("this plan was approved in the studio with a choice of roles; this command makes the song from the plan alone and runs no role");
    }
    if (!genText.ok()) {
        Json er = Json::object();
        er["draft"] = draft;
        er["step"] = "plan";
        inv.errorResult = er;
        return fail("studio.song.plan", "the reviewed plan does not validate (" + genText.error().code + "): " + genText.error().message +
                                            "; nothing was generated");
    }
    Json rj = Json::array();
    for (const auto& f : restored) rj.push(f);
    out["review"] = Json::object();
    out["review"]["restored"] = rj;
    out["review"]["not_restored"] = notRestored;
    out["generation_plan_sha256"] = sha256Hex(genText.value());
    if (reachedBefore < 3 && (reachedBefore < 2 || prm["accept_plan_value"].isArray())) {
        rec["generation_plan_sha256"] = out["generation_plan_sha256"];
        rec["accept_plan_value"] = acceptJson;
        rec["plan_value_decisions"] = out["plan"]["decisions"];
        if (auto s = saveRec(reachedBefore < 2 ? std::string("review") : rec["reached"].asString()); !s.ok()) return R(s.error());
    }
    if (untilIdx == 2) {
        if (!planOutPath.empty()) {  // MG-4378: "after review", as the help says; before, only generate wrote it
            auto w = inv.writeOutput(planOutPath, genText.value(), "mgl");
            if (!w.ok()) return w;
            out["plan_output"] = w.value();
        }
        return finish("review", "reached");
    }

    // ---- 4. generate: adopt (durable Guided session on the draft) and compile with --seed on the draft ----
    std::uint64_t generateSeed = inv.seed.value_or(1);
    if (reachedBefore < 3 && attemptCount > 1) {
        // MG-1406: each attempt is the generation plan made at one seed over the draft's score (the path compilePlan
        // takes), scored with the composite `studio analyze --composite` reports. Only the kept seed is committed.
        auto probe = ws::DocumentBridge::attach(svc, draft);
        if (!probe.ok()) return R(probe.error());
        const Composition current = probe->score();
        std::vector<Attempt> attempts;
        std::string profileName, profileNote;
        for (std::int64_t i = 0; i < attemptCount; ++i) {
            Attempt a;
            a.seed = generateSeed + static_cast<std::uint64_t>(i);
            auto loaded = orch::wb::loadPlan(genText.value(), a.seed, &current, guard);
            a.engineSwaps = loaded.engineSwaps;
            std::size_t notes = 0;
            if (loaded.composition)
                for (const auto& t : loaded.composition->tracks) notes += t.notes.size();
            if (!loaded.ok()) {
                a.failed = true;
                a.reason = "compile refused";
                for (const auto& d : loaded.diagnostics)
                    if (d.severity == mgl::Severity::Error) {
                        a.reason += ": " + d.code + " " + d.message;
                        break;
                    }
            } else if (notes == 0) {
                a.failed = true;
                a.reason = "no notes";
            } else {
                const auto choice = analysis::chooseCompositeProfile(*loaded.composition, std::nullopt);
                auto profile = analysis::weightProfileFor(choice.profile);  // never an ungated range profile (MG-3706)
                if (profileName.empty()) {
                    profileName = choice.profile;
                    profileNote = choice.note;
                }
                if (!profile.ok()) {
                    a.failed = true;
                    a.reason = "profile unavailable: " + profile.error().message;
                } else {
                    const auto c = analysis::compositeScore(analysis::computeMetrics(*loaded.composition), profile.value());
                    a.score = c.score;
                    a.coverage = c.coverage;
                    if (c.coverage <= 0.0) {
                        a.failed = true;
                        a.reason = "no scorable metric";
                    }
                }
            }
            attempts.push_back(a);
        }
        const int kept = bestAttempt(attempts);
        const Json block = attemptsJson(attempts, kept, profileName, profileNote);
        if (kept < 0) {
            Json er = Json::object();
            er["draft"] = draft;
            er["attempts"] = block;
            inv.errorResult = er;
            return fail("studio.song.attempts_failed", "every one of the " + std::to_string(attemptCount) +
                                                           " attempts failed (see attempts.list); nothing was generated");
        }
        generateSeed = attempts[static_cast<std::size_t>(kept)].seed;
        rec["attempts"] = block;
    }
    if (rec["attempts"].isObject()) out["attempts"] = rec["attempts"];  // MG-1406: also on later calls of the flow
    // MG-4871 FR-009: with this note the studio doesn't offer to start this plan's generation, which could cost.
    const auto noteRun = [&] {
        if (view->runStarted) return;
        if (auto noted = planner.noteRunStarted(view->attempt); !noted.ok())  // owner wording (draft)
            out["plan_run_note"] = "the song is made; the note that its plan's generation has run could not be stored (" + noted.error().message +
                                   "); run the same command with --resume to store the note: it makes nothing again and asks no provider";
    };
    if (reachedBefore < 3) {
        const bool sessionSaved = rec["session"].isString();
        if (!view->adoptedPlan) {
            orch::SessionService sessions(svc.store(), ids, inv.now ? orch::SessionService::Clock(inv.now) : orch::SessionService::Clock());
            orch::DurableSessionConfig cfg;
            cfg.mode = ws::SessionMode::Guided;
            cfg.branch = draft;
            cfg.brief = in.brief.prompt.empty() ? std::string("studio song create ") + in.file : in.brief.prompt;
            cfg.seed = generateSeed;
            // MG-1279: with conflicts the adoption records the decisions (field, brief, plan, decision, source).
            auto adopted = view->divergences.empty() ? planner.adoptAndStart(view->attempt, reviewed, cfg, sessions, orch::TaskActor::user(), false)  // it generates offline
                                                     : planner.adoptAndStart(view->attempt, reviewed, accept, cfg, sessions, orch::TaskActor::user(), false);
            if (!adopted.ok()) return mapped(adopted.error(), "studio.song.plan");
            rec["session"] = adopted->start.session.record.id.str();
        } else if (!rec["session"].isString()) {
            // MG-4871: approved in one transaction, but this flow's own record never named its session (it stopped before
            // saving it). The approved session is taken up again, writing nothing new; a plan whose run has begun is not.
            orch::SessionService sessions(svc.store(), ids, inv.now ? orch::SessionService::Clock(inv.now) : orch::SessionService::Clock());
            auto again = planner.resumeApproved(view->attempt, sessions, false);
            if (!again.ok()) {
                if (again.error().code != "orch.llmplan.has_run") return mapped(again.error(), "studio.song.plan");
                return fail("studio.song.plan", "[" + again.error().code + "] " + again.error().message +
                                                    ", so it is not started a second time; nothing was changed. Open the song in the studio: Plan card shows "
                                                    "the plan, and Start from MGL plan in the Session tab generates from its text again");
            }
            rec["session"] = again->start.session.record.id.str();
            out["note"] = "the plan was already approved; starting its generation";  // owner wording (MG-4871, draft)
        }
        auto bridge = ws::DocumentBridge::attach(svc, draft);
        if (!bridge.ok()) return R(bridge.error());
        ws::CompileRequest req;
        req.source = genText.value();
        req.seed = generateSeed;
        req.baseToken = bridge->token();
        req.label = "song create --until generate (studio cli)";
        std::vector<gen::PadBassRepair> repairs;
        req.guardPadBass = guard;
        req.padBassRepairs = &repairs;
        std::vector<gen::EngineSwap> swaps;
        req.engineSwaps = &swaps;
        // Before the song is written, so that a stop in between never leaves a made song without word of its run. The flow's session is
        // saved first: with it --resume goes on after such a stop.
        if (!sessionSaved)
            if (auto s = saveRec(rec["reached"].asString()); !s.ok()) return R(s.error());
        noteRun();
        auto committed = ws::compilePlan(bridge.value(), req);
        // MG-4871: "nothing changed" says that a call before made this song and stopped before its record was saved.
        const bool madeBefore = !committed.ok() && committed.error().code == "ws.bridge.noop";
        if (!committed.ok() && !madeBefore) return mapped(committed.error(), "studio.song.plan");
        rec["revision"] = madeBefore ? bridge->head().revision.id.str() : committed->revision.str();
        gen::addEngineSwaps(rec, swaps);  // MG-4278: kept with the flow, so later calls say the same
        if (!repairs.empty() || prm["guard_pad_bass"].asBool(false)) out["pad_bass_repairs"] = gen::padBassRepairsJson(repairs);
        if (auto s = saveRec("generate"); !s.ok()) return R(s.error());
    } else {
        noteRun();  // a song made by a call that could not store the note
    }
    copySwaps(rec, out);
    auto head = svc.snapshot(draft);
    if (!head.ok()) return R(head.error());
    out["revision"] = Json::object();
    out["revision"]["branch"] = draft;
    out["revision"]["id"] = head->revision.id.str();
    out["revision"]["content_hash"] = head->revision.envelopeHash;
    if (const auto flags = mgl::songFlags(head->envelope.score); !flags.empty()) out["flags"] = mgl::songFlagsJson(flags);  // MG-1982: of the finished song
    if (const std::string mixed = exporter::channelConflictText(head->envelope.score); !mixed.empty()) out["shared_channels"] = mixed;  // MG-3546 amendment 001
    out["specialists"] = orch::songSpecialistsJson(orch::songSpecialistsWithoutRoles());  // MG-3517
    std::vector<OutputItem> files;
    if (!outPath.empty()) {
        const auto smf = midi::writeSmf(midi::compositionToSmf(head->envelope.score));
        files.push_back({outPath, std::string(smf.begin(), smf.end()), "mid"});
    }
    if (!planOutPath.empty()) files.push_back({planOutPath, genText.value(), "mgl"});
    auto wrote = inv.writeOutputs(files);
    if (!wrote.ok()) {  // MG-4834: the song is made; only its files are missing
        const std::string why = wrote.error().message;
        if (inv.dryRun || !inv.inputPath.empty()) return fail(wrote.error().code, "the song was made on a copy and was not kept; " + why);
        Json er = Json::object();
        er["draft"] = draft;
        er["revision"] = out["revision"];
        inv.errorResult = er;
        const bool some = why.find("; no file was written") == std::string::npos;
        const bool unapproved = untilIdx > 3 && approve && !(rec["approved"].isBool() && rec["approved"].asBool());
        return fail(wrote.error().code, "the song was made and is on draft " + draft + " (version " + head->revision.id.str() + "); " + why +
                                            (unapproved ? "; the approval was not recorded" : "") +
                                            ". Run the same command with --resume to write the files from it; no provider is asked again" +
                                            (some ? ", and with --overwrite for the files that are there" : ""));
    }
    if (!outPath.empty()) out["output"] = wrote.value().front();
    if (!planOutPath.empty()) out["plan_output"] = wrote.value().back();
    if (untilIdx == 3) return finish("generate", "reached");

    // ---- 5. approve: only with the person's --approve ----
    const bool approvedBefore = rec["approved"].isBool() && rec["approved"].asBool();
    if (!approve && !approvedBefore) return finish("generate", "awaiting_approval");
    if (!approvedBefore) {
        rec["approved"] = true;
        rec["approved_by"] = "user";
        rec["approved_note"] = "studio song create --approve";
        if (auto s = saveRec("approve"); !s.ok()) {
            if (inv.dryRun || !inv.inputPath.empty()) return R(s.error());
            inv.errorResult = Json(JsonObject{{"draft", Json(draft)}, {"revision", out["revision"]}});  // MG-4834: the song and its files stand
            return fail(s.error().code, s.error().message + "; the song was made and is on draft " + draft + " (version " + head->revision.id.str() + ")" +
                                            (files.empty() ? "" : " and its files were written") +
                                            "; only the approval was not recorded. Run the same command with --resume" +
                                            (files.empty() ? "" : " and --overwrite") + " to approve it; no provider is asked again");
        }
    }
    return finish("approve", "approved");
}

// ---------------- song status ----------------
R cmdSongStatus(Invocation& inv) {
    ws::WorkspaceService& svc = inv.service;
    std::string draft;
    if (inv.params["brief"].isString()) {
        auto in = readBriefFile(inv.params);
        if (!in.ok()) return R(in.error());
        draft = draftName(composer::briefHash(in->brief));
    } else if (inv.params["branch"].isString()) {
        draft = inv.params["branch"].asString();
    } else {  // the newest song flow
        auto bs = svc.branches();
        if (!bs.ok()) return R(bs.error());
        std::int64_t newest = 0;
        for (const auto& b : bs.value())
            if (b.name.rfind("song-", 0) == 0 && (draft.empty() || b.createdAt.ms >= newest)) {
                draft = b.name;
                newest = b.createdAt.ms;
            }
    }
    Json out = Json::object();
    out["draft"] = draft;
    if (draft.empty() || !findBranch(svc, draft)) {
        out["step"] = "";
        out["flow_step"] = "brief";
        out["brief_saved"] = false;
        out["note"] = draft.empty() ? "no song flow in this song" : "no draft branch " + draft;
        return out;
    }
    auto snap = composer::flowSnapshot(svc, draft);
    if (!snap.ok()) return R(snap.error());
    auto rec = loadFlow(svc, draft);
    if (!rec.ok()) return R(rec.error());
    const Json r = rec.value().value_or(Json::object());
    out["step"] = r["reached"].isString() ? r["reached"].asString() : std::string();
    out["flow_step"] = std::string(composer::aiFlowStepName(snap->step));
    out["brief_saved"] = snap->briefSaved;
    out["approved"] = r["approved"].isBool() && r["approved"].asBool();
    if (r["attempts"].isObject()) out["attempts"] = r["attempts"];  // MG-1406
    copySwaps(r, out);
    if (r["refused_plan"].isObject()) out["refused_plan"] = r["refused_plan"];  // MG-2870
    if (r["cut_reply"].isObject()) out["cut_reply"] = r["cut_reply"];           // MG-4205
    if (r["attempt"].isString()) {
        orch::SongSessionPlanner planner(svc);
        auto v = planner.attempt(r["attempt"].asString());
        if (!v.ok()) return R(v.error());
        if (v.value()) out["plan"] = planJson(*v.value(), r["source"].asString());
        if (v.value() && r["plan_value_decisions"].isArray()) out["plan"]["decisions"] = r["plan_value_decisions"];  // MG-1279
    }
    auto head = svc.snapshot(draft);
    if (!head.ok()) return R(head.error());
    out["revision"] = Json::object();
    out["revision"]["branch"] = draft;
    out["revision"]["id"] = head->revision.id.str();
    out["revision"]["content_hash"] = head->revision.envelopeHash;
    std::string waits;  // MG-4416 FR-009
    if (stepIndex(out["step"].asString()) < stepIndex("plan")) {
        auto w = waitingPlan(svc, draft, r);
        if (!w.ok()) return R(w.error());
        if (const std::string id = w->plan ? w->plan->attempt : w->damaged; !id.empty()) {
            out["waiting_plan"] = Json::object();
            out["waiting_plan"]["attempt"] = id;
            out["waiting_plan"]["readable"] = w->plan.has_value();
            waits = w->plan ? "A paid plan waits (request " + id + "): song create --resume takes it up; nothing is sent." : "The stored plan of request " + id + " can't be read.";
        }
    }
    out["note"] = waits.empty() ? snap->note : snap->note.empty() ? waits : waits + " " + snap->note;
    if (r["revision"].isString()) out["specialists"] = orch::songSpecialistsJson(orch::songSpecialistsWithoutRoles());  // MG-3517
    return out;
}

// ---------------- catalog ----------------
Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

const char* kCreateParams = R"js({"type": "object", "additionalProperties": false, "required": ["brief"], "properties": {
    "brief": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "brief file: an R6-004 sidecar (midigenesis.r6.brief_targets.v1) or an mg.composer.brief/1 object"},
    "layers": {"type": "integer", "minimum": 2, "maximum": 32, "description": "--layers N: how many tracks the AI song has, drums included (2 to 32); without it the AI decides"},
    "tuning": {"type": "string", "minLength": 1, "maxLength": 32, "description": "--tuning NAME: one of drop_d, drop_c_sharp and drop_c; the bass may then go below E1"},
    "until": {"type": "string", "minLength": 1, "maxLength": 16, "description": "last step to run: brief, plan, review, generate or approve (default; another value exits 2, studio.usage.until)"},
    "approve": {"type": "boolean", "description": "--approve: the person's approval of step 5"},
    "resume": {"type": "boolean", "description": "--resume: continue the flow of this brief from its stored step"},
    "abandon_uncertain": {"type": "boolean", "description": "--abandon-uncertain: record an uncertain plan request as abandoned and ask again"},
    "abandon_stored_plan": {"type": "string", "minLength": 1, "maxLength": 128, "description": "--abandon-stored-plan ID: give up the paid plan ID that waits in this song and ask for a new one; the new one costs again"},
    "accept_plan_value": {"type": "array", "minItems": 1, "maxItems": 3, "items": {"type": "string", "minLength": 1, "maxLength": 32}, "description": "--accept-plan-value FIELD (repeatable): take the plan's value for that conflict field (tempo, meter, key); another name exits 2 (studio.usage.accept_plan_value)"},
    "fallback": {"type": "string", "minLength": 1, "maxLength": 16, "description": "--fallback offline: the announced built-in plan after a provider failure (another value exits 2)"},
    "provider": {"type": "string", "minLength": 1, "maxLength": 4100, "description": "offline (default), mock:<mock script file> or replay:<session audit file>"},
    "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label, default studio"},
    "model": {"type": "string", "minLength": 1, "maxLength": 128, "description": "model label of the plan request"},
    "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "write the draft head as SMF after generate"},
    "plan_out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "write the generation plan MGL after review"},
    "overwrite": {"type": "boolean", "description": "replace existing output files"},
    "attempts": {"type": "integer", "description": "--attempts N: make the reviewed plan at seeds seed..seed+N-1 and keep the best composite (ties: lowest seed); N above 1 needs --until generate or approve (studio.usage.attempts)"},
    "plan_prompt": {"type": "integer", "description": "--plan-prompt N: prompt version of the plan request to the provider, 1 to 10 (default 2; 4 adds the role ranges and engine minimums; 5, 6 and 7 are 2, 3 and 4 with VOICING described as heard; 8, 9 and 10 are 5, 6 and 7 with FOLLOW HARMONY, VARIATION, DEVELOPMENT and ENERGY a TO b described as heard); needs --provider and a flow without a plan (studio.usage.plan_prompt)"},
    "lane": {"type": "string", "minLength": 1, "maxLength": 16, "description": "--lane offline: run the offline stages only and list the skipped provider stages; a provider other than offline, or another value, exits 2 (studio.usage.lane)"},
    "out_dir": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "--out-dir DIR: write DIR/song.mid and DIR/song.mgl (the generation plan) at generate; not with --out, --plan-out or --until before generate (studio.usage.out_dir)"},
    "guard_pad_bass": {"type": "boolean", "description": "--guard-pad-bass true|false: repair a stuck pad or bass line of the finished song and list each repair; stored with the song (default true for a new song; give it with the call that reaches generate)"},
    "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch the draft starts from, default main"}}})js";

const char* kCreateOutput = R"js({"type": "object", "required": ["step", "outcome", "draft", "brief_sha256", "seed", "calls", "fallback", "abandoned"],
    "properties": {"step": {"type": "string", "enum": ["brief", "plan", "review", "generate", "approve"]},
    "outcome": {"type": "string", "enum": ["reached", "awaiting_approval", "approved", "would_send"]},
    "draft": {"type": "string"}, "brief_sha256": {"type": "string"}, "brief_file": {"type": "object"}, "seed": {"type": "integer"},
    "layers": {"type": "object", "description": "when a number was chosen: chosen, plan_max_tokens (the answer tokens the plan may take), cost"},
    "resumed": {"type": "boolean"}, "calls": {"type": "integer"},
    "plan": {"type": "object", "description": "attempt, source (model | offline_fallback), status, text_sha256, divergences, decisions (from review on: field, brief, plan, decision, source), translation (what became of each part of the brief); from_plan (the tempo or metre that nobody chose and that the plan decided), flags (no notes, silent section, ...; no flag is no proof of a good song) repair (failed checks, changed and dropped statements) length_fit (the plan's length against the brief's, only when it is outside the allowed range) and rejected_turns (each model reply the checks rejected: turn, codes, text_sha256 = the local draft content hash, text = present | not_in_copy | no_plan; never the text) when there are any; taken_up true: a stored plan that waited was used and nothing was sent, with reply_count (a number, or unknown when it was not stored)"},
    "review": {"type": "object", "description": "restored: the brief fields restored on the reviewed plan"},
    "generation_plan_sha256": {"type": "string"},
    "revision": {"type": "object", "description": "branch, id, content_hash of the draft head"},
    "plan_run_note": {"type": "string", "description": "only when the song is made and the note that its plan's generation has run could not be stored: why, and that --resume stores it"},
    "provider": {"type": "object", "description": "class, name, is_mock (absent offline)"},
    "fallback": {"type": "object", "required": ["used"], "properties": {"used": {"type": "boolean"}}},
    "names_checked": {"type": "integer", "description": "how many names of the person's private name list the plan was checked for (absent without a list; also in the error result of a refused plan)"},
    "genre": {"type": "object", "required": ["requested", "used", "fallback_announced", "default", "available"], "properties": {
        "requested": {"type": "string"}, "used": {"type": "string"}, "fallback_announced": {"type": "boolean"}, "default": {"type": "string"},
        "available": {"type": "array", "items": {"type": "string"}}}},
    "abandoned": {"type": "array", "items": {"type": "string"}},
    "unused_words": {"type": "array", "items": {"type": "string"}, "description": "from plan on, when the built-in planner made the plan: the words of the brief that had no effect on the song"},
    "flags": {"type": "array", "items": {"type": "object"}, "description": "from generate on, when the finished song has no notes, a silent section or the like; counts_apart true: not a success; no flag is no proof of a good song"},
    "shared_channels": {"type": "string", "description": "once the song is made, when tracks with different instruments share a MIDI channel: a sentence that names the first two"},
    "specialists": {"type": "array", "items": {"type": "object"}, "description": "once the song is made: role, run and reason of the harmony, percussion, counterpoint and expression specialists"},
    "attempts": {"type": "object", "description": "with --attempts N above 1: requested, kept_seed, profile, profile_note, list (seed, outcome kept | scored | failed, score, coverage, engine_swap_count, engine_swaps, reason)"},
    "engine_swap_count": {"type": "integer", "minimum": 0, "description": "once the song is made: in how many parts of a section another engine than the asked one played, or none; absent in a flow made before this was recorded"},
    "engine_swaps": {"type": "array", "items": {"type": "object"}, "description": "when there are any: track, section, bars, asked and played engine, reason"},
    "pad_bass_repairs": {"type": "array", "items": {"type": "object"}, "description": "with --guard-pad-bass, once the song is made: track, section, engine, start_bar, bars, reasons and what is left"},
    "plan_prompt": {"type": "integer", "description": "with --plan-prompt: the prompt version of the plan request"},
    "lane": {"type": "object", "description": "with --lane offline: name, stages_run, stages_skipped (stage, reason), outbound_connections 0"},
    "prerequisites": {"type": "array", "items": {"type": "object"}, "description": "with --dry-run when a plan request would be sent (also in the error result of a consent or budget refusal): brief, provider, consent and budget, each name, status (ok, refused, not_checked) and detail; a refused item also has reason_code, the error's code (MG-1379), and the error result's fallback carries the same reason_code"},
    "refused_plan": {"type": "object", "description": "after a plan refused after its one repair turn (error result; also with --fallback offline): attempt, text_sha256, lines, located (code, where, message), reasons, repair_turns_used, repair_limit"},
    "received": {"type": "object", "description": "MG-4205, MG-4363: a plan reply that arrived and was neither used nor kept (cut, not a JSON object, or any error after it; error result, also with --fallback offline): text, bytes, sha256, stop_reason, turn, usable; the text is returned here once and is not kept in the song"},
    "received_earlier": {"type": "array", "items": {"type": "object"}, "description": "MG-4363: the replies before `received`, in turn order, when two or more were neither used nor kept"},
    "replies": {"type": "array", "items": {"type": "object"}, "description": "MG-4205, error result of a failed plan request: turn, stop_reason, fence_removed of each delivered reply (also plan.replies)"},
    "output": {"type": "object"}, "plan_output": {"type": "object"}}})js";

const char* kStatusParams = R"js({"type": "object", "additionalProperties": false, "properties": {
    "brief": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the brief file whose flow to show"},
    "layers": {"type": "integer", "minimum": 2, "maximum": 32, "description": "--layers N, when the song was made with it"},
    "tuning": {"type": "string", "minLength": 1, "maxLength": 32, "description": "--tuning NAME, when the song was made with it"},
    "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the flow's draft branch (song-<sha12>); default the newest flow"}}})js";

const char* kStatusOutput = R"js({"type": "object", "required": ["draft", "step", "flow_step", "brief_saved", "note"], "properties": {
    "draft": {"type": "string", "description": "empty when the song has no flow"}, "step": {"type": "string", "description": "the last step reached, empty when none"}, "flow_step": {"type": "string"}, "brief_saved": {"type": "boolean"},
    "approved": {"type": "boolean"}, "plan": {"type": "object"}, "revision": {"type": "object"}, "note": {"type": "string"},
    "waiting_plan": {"type": "object", "description": "when a plan by a model is stored and not used yet: attempt (the ID of its request), readable (false: its text or its parts are missing or changed)"},
    "engine_swap_count": {"type": "integer", "minimum": 0, "description": "of the made song, as song create says it"}, "engine_swaps": {"type": "array", "items": {"type": "object"}},
    "refused_plan": {"type": "object", "description": "when the flow's plan was refused after its repair turn: attempt, text_sha256, lines, located (code, where, message), reasons, repair_turns_used, repair_limit"},
    "cut_reply": {"type": "object", "description": "MG-4205: when the flow's plan reply was cut at the output limit: cut, stop_reason, bytes, sha256, turn (never the text)"},
    "specialists": {"type": "array", "items": {"type": "object"}, "description": "once the song is made: role, run and reason of the harmony, percussion, counterpoint and expression specialists"}}})js";

}  // namespace

void addSongCommands(Registry& r) {
    {
        CatalogInfo c;
        c.params = schemaOf(kCreateParams);
        c.output = schemaOf(kCreateOutput);
        c.outcomes = {"reached", "awaiting_approval", "approved", "would_send"};
        c.sideEffect = "write";
        c.needsConsent = true;
        c.needsBudget = true;
        c.baseRevision = "none";
        c.examples = {{{"studio", "song", "create", "--brief", "{song}", "--until", "generate", "--input", "{song}", "--seed", "20261203", "--json"}, 4,
                       "a brief file that is not a JSON brief (here the song itself) is refused before anything is saved (studio.parse.brief); "
                       "with an mg.composer.brief/1 or R6-004 sidecar brief the offline flow runs to generate on the draft song-<brief sha12>"},
                      {{"studio", "song", "create", "--brief", "{song}", "--until", "plan", "--approve", "--input", "{song}", "--json"}, 2,
                       "--approve with --until before approve is refused (studio.usage.approve)"}};
        CommandRow row{"song create",
                       "the studio's AI song flow headless (brief, plan, review, generate, approve) on the draft branch song-<brief sha12>; "
                       "offline by default, --provider mock:|replay: through consent and budget, --approve for step 5",
                       [](const Json&) { return true; }, false, {0, 1, 2, 3, 4, 5, 7, 8, 9, 10}, cmdSongCreate};
        row.catalog = std::move(c);
        r.add(std::move(row));
    }
    {
        CatalogInfo c;
        c.params = schemaOf(kStatusParams);
        c.output = schemaOf(kStatusOutput);
        c.sideEffect = "read";
        c.baseRevision = "none";
        c.examples = {{{"studio", "song", "status", "--input", "{song}", "--json"}, 0, "no flow in a fresh song"}};
        CommandRow row{"song status", "the step a headless song flow reached, its plan and draft head (read-only)", nullptr, false, {0, 1, 2, 3, 4, 5},
                       cmdSongStatus};
        row.catalog = std::move(c);
        r.add(std::move(row));
    }
}

}  // namespace mg::studio
