// LLM planning in song sessions (MG-593). See the header and
// specs/593-mg-593-llm-planning-in-song-sessions/contracts/llm-song-plan.md.
#include "midigenesis/orchestration/llm_song_plan.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

constexpr const char* kLlmPlanPrefix = "plan.llm.";

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

Error mapTxError(const Error& e) {
    if (e.code == "ws.store.read_only") return fail("ws.service.read_only", e.message);
    return e;
}

// Clips at a UTF-8 boundary.
std::string clip(std::string_view s, std::size_t max) {
    if (s.size() <= max) return std::string(s);
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return std::string(s.substr(0, n));
}

void addReason(std::vector<PlanReason>& out, std::string code, std::string where, std::string_view message) {
    if (out.size() >= kMaxLlmPlanReasons) return;
    out.push_back(PlanReason{clip(code, 64), clip(where, 64), mgl::sanitizeText(message, kMaxLlmPlanReasonBytes - 8)});
}

std::string trimmed(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return std::string(s.substr(a, b - a));
}

Json reasonsToJson(const std::vector<PlanReason>& rs) {
    Json a = Json::array();
    for (const auto& r : rs) {
        Json o = Json::object();
        o["code"] = Json(r.code);
        o["where"] = Json(r.where);
        o["message"] = Json(r.message);
        a.push(o);
    }
    return a;
}

std::vector<PlanReason> reasonsFromJson(const Json& a) {
    std::vector<PlanReason> out;
    if (!a.isArray()) return out;
    for (const auto& r : a.asArray())
        if (r.isObject()) out.push_back(PlanReason{r["code"].asString(), r["where"].asString(), r["message"].asString()});
    return out;
}

PlanProvenance provenanceFromJson(const Json& j) {
    PlanProvenance p;
    if (!j.isObject()) return p;
    p.source = j["source"].asString();
    p.provider = j["provider"].asString();
    p.providerKind = j["providerKind"].asString();
    p.model = j["model"].asString();
    p.mock = j["mock"].asBool();
    p.attempts = static_cast<int>(j["attempts"].asInt());
    p.repairTurns = static_cast<int>(j["repairTurns"].asInt());
    p.inputTokens = j["inputTokens"].asInt();
    p.outputTokens = j["outputTokens"].asInt();
    p.usageReported = j["usageReported"].asBool();
    if (j["requestDigests"].isArray())
        for (const auto& d : j["requestDigests"].asArray()) p.requestDigests.push_back(d.asString());
    p.replyHash = j["replyHash"].asString();
    p.mglHash = j["mglHash"].asString();
    p.draftHash = j["draftHash"].asString();
    p.briefHash = j["briefHash"].asString();
    p.fallbackReason = j["fallbackReason"].asString();
    p.personRepaired = j["personRepaired"].asBool();
    return p;
}

std::string systemPrompt() {
    return "You are the lead composer planning a song session in MidiGenesis. Reply with exactly one plan in MGL (the text "
           "form that starts with the line 'MGL 1') and nothing else. Give the song a COMPOSITION title, a KEY, one TEMPO, "
           "one METER and between 1 and 64 SECTION statements (name and length in bars) that fit the brief; HARMONY and "
           "TRACK statements are optional. Use only the constructs of the reference below. Write original music: never "
           "imitate an artist or an existing song.\n\n" +
           mgl::modelReference();
}

}  // namespace

std::string_view llmPlanStatusName(LlmPlanStatus s) {
    switch (s) {
        case LlmPlanStatus::Proposed: return "proposed";
        case LlmPlanStatus::NeedsRepair: return "needs_repair";
        case LlmPlanStatus::Refused: return "refused";
        case LlmPlanStatus::ProviderFailed: return "provider_failed";
        case LlmPlanStatus::OfflineFallback: return "offline_fallback";
        case LlmPlanStatus::Uncertain: return "uncertain";
    }
    return "uncertain";
}

namespace {
std::optional<LlmPlanStatus> statusFromName(std::string_view n) {
    for (auto s : {LlmPlanStatus::Proposed, LlmPlanStatus::Refused, LlmPlanStatus::ProviderFailed, LlmPlanStatus::OfflineFallback})
        if (llmPlanStatusName(s) == n) return s;
    return std::nullopt;
}
}  // namespace

PlanProviderLabel labelOf(const ai::ModelProvider& p, std::string model) {
    return PlanProviderLabel{clip(p.name(), 64), ai::providerKindName(p.capabilities().kind), clip(model, 64), p.isMock()};
}

Json PlanProvenance::toJson() const {
    Json j = Json::object();
    j["source"] = Json(source);
    j["provider"] = Json(provider);
    j["providerKind"] = Json(providerKind);
    j["model"] = Json(model);
    j["mock"] = Json(mock);
    j["attempts"] = Json(attempts);
    j["repairTurns"] = Json(repairTurns);
    j["inputTokens"] = Json(inputTokens);
    j["outputTokens"] = Json(outputTokens);
    j["usageReported"] = Json(usageReported);
    Json d = Json::array();
    for (const auto& x : requestDigests) d.push(Json(x));
    j["requestDigests"] = d;
    j["replyHash"] = Json(replyHash);
    j["mglHash"] = Json(mglHash);
    j["draftHash"] = Json(draftHash);
    j["briefHash"] = Json(briefHash);
    j["fallbackReason"] = Json(fallbackReason);
    if (personRepaired) j["personRepaired"] = Json(true);  // MG-624: only when set, so earlier records hash the same
    return j;
}

// ---------------- pure helpers ----------------

ai::StructuredRequest llmPlanRequest(const PlanDraft& base, const std::string& model, int maxTokens, const std::vector<PlanReason>& repairReasons) {
    ai::StructuredRequest r;
    r.model = model;
    r.system = systemPrompt();
    r.maxTokens = maxTokens > 0 ? maxTokens : kDefaultLlmPlanMaxTokens;
    std::string user = "Brief for the song session:\n" + planBriefText(base) + "\n\nReply with the MGL plan for this song only.";
    if (!repairReasons.empty()) {
        user += "\n\nYour previous reply was rejected:";
        for (const auto& x : repairReasons) user += "\n- " + x.code + (x.where.empty() ? std::string() : " at " + x.where);
        user += "\nReply with a corrected, complete MGL plan only.";
    }
    r.turns.push_back(ai::ChatTurn{"user", std::move(user), {}, {}});
    return r;
}

std::string llmPlanRequestDigest(const ai::StructuredRequest& req) {
    Json j = Json::object();
    j["model"] = Json(req.model);
    j["system"] = Json(req.system);
    j["maxTokens"] = Json(req.maxTokens);
    Json turns = Json::array();
    for (const auto& t : req.turns) {
        Json o = Json::object();
        o["role"] = Json(t.role);
        o["text"] = Json(t.text);
        turns.push(o);
    }
    j["turns"] = turns;
    return sha256Hex(j.dump());
}

std::optional<std::string> extractMgl(std::string_view reply) {
    // First fenced block whose body starts with the MGL header.
    std::size_t pos = 0;
    while ((pos = reply.find("```", pos)) != std::string_view::npos) {
        std::size_t lineEnd = reply.find('\n', pos);
        if (lineEnd == std::string_view::npos) break;
        std::size_t close = reply.find("```", lineEnd + 1);
        if (close == std::string_view::npos) break;
        std::string body(reply.substr(lineEnd + 1, close - lineEnd - 1));
        if (trimmed(body).rfind("MGL", 0) == 0) return body;
        pos = close + 3;
    }
    // Otherwise from the first line that starts with the header.
    std::size_t start = 0;
    while (start <= reply.size()) {
        std::size_t end = reply.find('\n', start);
        std::string_view line = reply.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (trimmed(line).rfind("MGL ", 0) == 0) {
            std::string rest(reply.substr(start));
            std::size_t fence = rest.find("```");
            if (fence != std::string::npos) rest.resize(fence);
            return rest;
        }
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return std::nullopt;
}

LlmPlanCheck checkLlmPlanReply(std::string_view reply, const PlanDraft& base) {
    LlmPlanCheck out;
    if (reply.size() > kMaxLlmPlanReplyBytes) {
        addReason(out.reasons, "plan.llm.too_large", "", "The reply is larger than 64 KiB.");
        return out;
    }
    if (trimmed(reply).empty()) {
        addReason(out.reasons, "plan.llm.empty", "", "The reply is empty.");
        return out;
    }
    auto text = extractMgl(reply);
    if (!text) {
        addReason(out.reasons, "plan.llm.no_mgl", "", "The reply contains no MGL plan (no line starting with 'MGL 1').");
        return out;
    }
    out.mgl = *text;
    auto check = mgl::checkPlan(*text);
    for (const auto& d : check.diagnostics) {
        if (d.severity != mgl::Severity::Error) continue;
        std::string where = d.location.known() ? std::to_string(d.location.line) + ":" + std::to_string(d.location.column) : d.path;
        addReason(out.reasons, d.code, where, d.message);
    }
    if (!check.ok() || !check.document) {
        if (out.reasons.empty()) addReason(out.reasons, "mgl.invalid", "", "The MGL plan does not validate.");
        return out;
    }
    const mgl::Document& doc = *check.document;
    if (doc.sections.empty()) {
        addReason(out.reasons, "plan.llm.no_sections", "", "The plan has no SECTION statement.");
        return out;
    }
    PlanDraft d = base;  // the person's brief, kinds and constraints stay
    if (doc.title && !trimmed(*doc.title).empty()) d.name = clip(trimmed(*doc.title), kMaxPlanNameBytes);
    if (d.brief.key.empty() && doc.key) d.brief.key = clip(doc.key->tonic + " " + doc.key->mode, kMaxPlanFieldBytes);
    if (!doc.tempos.empty()) {
        const double bpm = doc.tempos.front().bpm;
        d.brief.tempoBpm = static_cast<int>(bpm + 0.5);
    }
    if (!doc.meters.empty()) {
        d.brief.meterNumerator = doc.meters.front().numerator;
        d.brief.meterDenominator = doc.meters.front().denominator;
    }
    d.sections.clear();
    for (const auto& s : doc.sections) d.sections.push_back(PlanSection{s.name, s.bars});
    for (const auto& p : validatePlanDraft(d))
        if (p.severity == PlanSeverity::Error) addReason(out.reasons, p.code, p.field, p.message);
    if (!out.reasons.empty()) return out;
    out.ok = true;
    out.draft = std::move(d);
    return out;
}

// ---------------- durable planner ----------------

SongSessionPlanner::SongSessionPlanner(ws::WorkspaceService& song, ws::IdGenerator& ids, Clock clock)
    : song_(&song), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime SongSessionPlanner::now() const {
    if (clock_) return clock_();
    return ws::UtcTime{std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
}

namespace {

// One request event in its own transaction; returns the event id text.
Result<std::string> recordRequest(ws::WorkspaceService& song, ws::IdGenerator& ids, ws::UtcTime at, const std::string& attempt, int turn,
                                  const std::string& digest, const std::string& briefHash, const PlanProviderLabel& who) {
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was sent");
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(attempt.empty() ? eid.value().str() : attempt);
    p["turn"] = Json(turn);
    p["requestDigest"] = Json(digest);
    p["briefHash"] = Json(clip(briefHash, 128));
    p["provider"] = Json(clip(who.provider, 64));
    p["providerKind"] = Json(clip(who.providerKind, 64));
    p["model"] = Json(clip(who.model, 64));
    p["mock"] = Json(who.mock);
    auto tx = song.store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanRequestEvent, song.info().id.str(), p.dump(), at}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return attempt.empty() ? eid.value().str() : attempt;
}

}  // namespace

Result<PlanAsk> SongSessionPlanner::begin(const PlanDraft& base, std::string briefHash, const PlanProviderLabel& who, int maxTokens) {
    PlanAsk ask;
    ask.base = base;
    ask.briefHash = std::move(briefHash);
    ask.who = who;
    ask.request = llmPlanRequest(base, who.model, maxTokens);
    ask.digest = llmPlanRequestDigest(ask.request);
    auto id = recordRequest(*song_, *ids_, now(), "", 1, ask.digest, ask.briefHash, who);
    if (!id.ok()) return id.error();
    ask.attempt = id.value();
    ask.digests.push_back(ask.digest);
    return ask;
}

Result<PlanStep> SongSessionPlanner::receive(PlanAsk& ask, const ai::StructuredResponse& reply) {
    if (ask.finished) return fail("orch.llmplan.state", "this plan attempt already has its result");
    if (reply.usage.reported) {
        ask.inputTokens += reply.usage.inputTokens;
        ask.outputTokens += reply.usage.outputTokens;
    } else {
        ask.usageReported = false;
    }
    LlmPlanOutcome out;
    out.attempt = ask.attempt;
    PlanProvenance& pv = out.provenance;
    pv.source = kPlanSourceModel;
    pv.provider = ask.who.provider;
    pv.providerKind = ask.who.providerKind;
    pv.model = !reply.model.empty() ? clip(reply.model, 64) : ask.who.model;
    pv.mock = ask.who.mock || reply.isMock;
    pv.attempts = static_cast<int>(ask.digests.size());
    pv.repairTurns = ask.turn - 1;
    pv.inputTokens = ask.usageReported ? ask.inputTokens : 0;
    pv.outputTokens = ask.usageReported ? ask.outputTokens : 0;
    pv.usageReported = ask.usageReported;
    pv.requestDigests = ask.digests;
    pv.briefHash = ask.briefHash;
    if (reply.ok) pv.replyHash = sha256Hex(reply.text);

    if (!reply.ok) {
        out.status = LlmPlanStatus::ProviderFailed;
        out.failureKind = ai::failureKindName(reply.failure.kind);
        out.failureCode = clip(reply.failure.code, 64);
    } else if (reply.stopReason == ai::StopReason::Refusal) {
        out.status = LlmPlanStatus::ProviderFailed;
        out.failureKind = "refusal";
        out.failureCode = "provider.refusal";
    } else if (reply.stopReason == ai::StopReason::MaxTokens || reply.stopReason == ai::StopReason::PauseTurn ||
               reply.stopReason == ai::StopReason::ContextWindowExceeded) {
        out.status = LlmPlanStatus::ProviderFailed;
        out.failureKind = "incomplete";
        out.failureCode = "provider." + ai::stopReasonName(reply.stopReason);
    } else {
        auto check = checkLlmPlanReply(reply.text, ask.base);
        if (check.ok) {
            out.status = LlmPlanStatus::Proposed;
            out.draft = std::move(check.draft);
            out.mgl = std::move(check.mgl);
        } else if (ask.turn <= kMaxLlmPlanRepairTurns) {
            // One repair turn: the new request is recorded before it is handed back for sending.
            ai::StructuredRequest next = llmPlanRequest(ask.base, ask.who.model, ask.request.maxTokens, check.reasons);
            const std::string digest = llmPlanRequestDigest(next);
            auto rec = recordRequest(*song_, *ids_, now(), ask.attempt, ask.turn + 1, digest, ask.briefHash, ask.who);
            if (!rec.ok()) return rec.error();
            ask.turn += 1;
            ask.request = std::move(next);
            ask.digest = digest;
            ask.digests.push_back(digest);
            PlanStep step;
            step.status = LlmPlanStatus::NeedsRepair;
            return step;
        } else {
            out.status = LlmPlanStatus::Refused;
            out.reasons = std::move(check.reasons);
            out.mgl.clear();
            out.refusedMgl = std::move(check.mgl);  // MG-624: the text the reasons point into (bounded by the reply limit)
        }
    }
    ask.finished = true;
    auto stored = storeResult(ask.attempt, std::move(out));
    if (!stored.ok()) return stored.error();
    PlanStep step;
    step.status = stored.value().status;
    step.outcome = std::move(stored).take();
    return step;
}

Result<LlmPlanOutcome> SongSessionPlanner::storeResult(const std::string& attempt, LlmPlanOutcome out) {
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was stored");
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    out.attempt = attempt.empty() ? eid.value().str() : attempt;
    const bool hasPlan = out.status == LlmPlanStatus::Proposed || out.status == LlmPlanStatus::OfflineFallback;
    const std::string draftBytes = hasPlan ? planDraftToJson(out.draft).dump() : std::string();
    if (hasPlan) {
        out.provenance.mglHash = ws::contentHash(ws::BlobKind::Brief, out.mgl);
        out.provenance.draftHash = ws::contentHash(ws::BlobKind::Brief, draftBytes);
    }
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(out.attempt);
    p["status"] = Json(llmPlanStatusName(out.status));
    p["reasons"] = reasonsToJson(out.reasons);
    p["provenance"] = out.provenance.toJson();
    const bool keepRefused = out.status == LlmPlanStatus::Refused && !out.refusedMgl.empty();
    if (keepRefused) p[kLocalOnlyDraftField] = Json(ws::contentHash(ws::BlobKind::Draft, out.refusedMgl));
    if (out.status == LlmPlanStatus::ProviderFailed) {
        Json f = Json::object();
        f["kind"] = Json(out.failureKind);
        f["code"] = Json(out.failureCode);
        p["failure"] = f;
    }
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (hasPlan) {
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, out.mgl); !put.ok()) return put.error();
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, draftBytes); !put.ok()) return put.error();
    }
    if (keepRefused)
        if (auto put = w.writeBlobs().put(ws::BlobKind::Draft, out.refusedMgl); !put.ok()) return put.error();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanResultEvent, song_->info().id.str(), p.dump(), now()}); !s.ok())
        return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return out;
}

Result<LlmPlanOutcome> SongSessionPlanner::run(ai::ModelProvider& provider, const PlanDraft& base, std::string briefHash, std::string model,
                                               int maxTokens) {
    auto ask = begin(base, std::move(briefHash), labelOf(provider, std::move(model)), maxTokens);
    if (!ask.ok()) return ask.error();
    PlanAsk a = std::move(ask).take();
    for (int sends = 0; sends <= kMaxLlmPlanRepairTurns; ++sends) {
        const ai::StructuredResponse reply = provider.send(a.request);
        auto step = receive(a, reply);
        if (!step.ok()) return step.error();
        if (step.value().outcome) return *step.value().outcome;
    }
    return fail("orch.llmplan.state", "the plan attempt did not finish within its repair budget");
}

Result<LlmPlanOutcome> SongSessionPlanner::planOffline(const PlanDraft& base, std::string briefHash, const FallbackAnnouncement& announcement) {
    if (!announcement.shown || trimmed(announcement.reason).empty())
        return fail("orch.llmplan.fallback_not_shown", "the offline plan is made only after the fallback was announced to the person");
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was stored");
    CompositionBrief full;
    full.text = base.brief.prompt;
    full.tempo = static_cast<double>(base.brief.tempoBpm);
    full.meter = std::make_pair(base.brief.meterNumerator, base.brief.meterDenominator);
    if (base.brief.targetSeconds > 0) {
        full.durationSeconds = static_cast<double>(base.brief.targetSeconds);
    } else {
        int bars = 0;
        for (const auto& s : base.sections) bars += s.bars;
        if (bars > 0) {
            const double secs = estimatePlanSeconds(bars, base.brief.tempoBpm, base.brief.meterNumerator, base.brief.meterDenominator);
            full.durationSeconds = std::clamp(secs, 2.0, 1200.0);
        }
    }
    CompositionBrief withNames = full;
    if (!base.brief.genre.empty()) withNames.genre = base.brief.genre;
    if (!base.brief.mood.empty()) withNames.mood = base.brief.mood;
    LeadResult lead = planComposition(withNames);
    if (!lead.ok()) lead = planComposition(full);  // a genre or mood the lead composer does not know
    if (!lead.ok()) return fail("orch.llmplan.offline", "the built-in planner could not plan this brief: " + lead.error.message);
    auto text = mgl::formatText(lead.plan->plan);
    if (!text.ok()) return fail("orch.llmplan.offline", "the built-in plan could not be written as MGL");
    auto check = checkLlmPlanReply(*text.text, base);
    if (!check.ok)
        return fail("orch.llmplan.offline", "the built-in plan did not validate: " + (check.reasons.empty() ? std::string("unknown") : check.reasons.front().code));
    LlmPlanOutcome out;
    out.status = LlmPlanStatus::OfflineFallback;
    out.draft = std::move(check.draft);
    out.mgl = std::move(check.mgl);
    out.provenance.source = kPlanSourceOffline;
    out.provenance.provider = "offline";
    out.provenance.providerKind = ai::providerKindName(ai::ProviderKind::Offline);
    out.provenance.model = kLeadComposerRole;
    out.provenance.usageReported = false;
    out.provenance.briefHash = clip(briefHash, 128);
    out.provenance.fallbackReason = clip(trimmed(announcement.reason), kMaxLlmPlanReasonBytes);
    return storeResult("", std::move(out));
}

Result<LlmPlanOutcome> SongSessionPlanner::repairRefused(std::string_view attemptId, std::string_view text, const PlanDraft& base,
                                                        const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.llmplan.not_permitted", "only the person repairs a refused plan");
    if (trimmed(text).empty() || text.size() > kMaxLlmPlanReplyBytes)
        return fail("orch.llmplan.repair_text", "the repaired plan must hold MGL text of at most 64 KiB");
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was stored");
    auto found = attempt(attemptId);
    if (!found.ok()) return found.error();
    if (!found.value()) return fail("orch.llmplan.unknown", "no plan attempt '" + clip(attemptId, 64) + "' in this workspace");
    const PlanAttemptView& view = *found.value();
    if (view.status != LlmPlanStatus::Refused)
        return fail("orch.llmplan.not_refused", "only a refused plan can be repaired (this one is " + std::string(llmPlanStatusName(view.status)) + ")");

    // Checked locally with the same checks as a model reply; nothing is sent.
    const std::string edit(text);
    auto check = checkLlmPlanReply(edit, base);
    LlmPlanOutcome out;
    out.attempt = view.attempt;
    out.provenance = view.provenance;
    out.refusedMgl = edit;
    std::string draftBytes;
    if (check.ok) {
        out.status = LlmPlanStatus::Proposed;
        out.draft = std::move(check.draft);
        out.mgl = std::move(check.mgl);
        draftBytes = planDraftToJson(out.draft).dump();
        out.provenance.personRepaired = true;
        out.provenance.mglHash = ws::contentHash(ws::BlobKind::Brief, out.mgl);
        out.provenance.draftHash = ws::contentHash(ws::BlobKind::Brief, draftBytes);
    } else {
        out.status = LlmPlanStatus::Refused;
        out.reasons = std::move(check.reasons);
    }
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kLlmPlanEventSchema);
    p["attempt"] = Json(out.attempt);
    p["actor"] = Json("user");
    p["ok"] = Json(check.ok);
    p["reasons"] = reasonsToJson(out.reasons);
    p[kLocalOnlyDraftField] = Json(ws::contentHash(ws::BlobKind::Draft, edit));
    if (check.ok) p["provenance"] = out.provenance.toJson();
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (auto put = w.writeBlobs().put(ws::BlobKind::Draft, edit); !put.ok()) return put.error();
    if (check.ok) {
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, out.mgl); !put.ok()) return put.error();
        if (auto put = w.writeBlobs().put(ws::BlobKind::Brief, draftBytes); !put.ok()) return put.error();
    }
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kLlmPlanRepairEvent, song_->info().id.str(), p.dump(), now()}); !s.ok())
        return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return out;
}

Result<std::vector<PlanAttemptView>> SongSessionPlanner::history() {
    auto rd = song_->store().read();
    if (!rd.ok()) return rd.error();
    auto& r = *rd.value();
    auto evs = r.eventsFor(song_->info().id.str());
    if (!evs.ok()) return evs.error();
    std::vector<PlanAttemptView> out;
    std::map<std::string, std::size_t> index;
    for (const auto& e : evs.value()) {
        if (e.kind.rfind(kLlmPlanPrefix, 0) != 0) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kLlmPlanEventSchema) continue;
        const Json& p = j.value();
        const std::string attempt = p["attempt"].asString();
        if (attempt.empty()) continue;
        auto it = index.find(attempt);
        if (it == index.end()) {
            index.emplace(attempt, out.size());
            out.push_back(PlanAttemptView{});
            out.back().attempt = attempt;
            it = index.find(attempt);
        }
        PlanAttemptView& v = out[it->second];
        v.at = e.createdAt;
        // MG-624: the kept text (refused reply or the person's latest edit), read back when this copy holds it.
        const auto readKept = [&]() {
            const std::string h = p[kLocalOnlyDraftField].asString();
            if (h.empty()) return;
            v.refusedMglHash = h;
            auto t = r.blobs().get(h, ws::BlobKind::Draft);
            v.refusedMgl = t.ok() ? t.value() : std::string();
            v.refusedMglMissing = !t.ok();
        };
        const auto readPlan = [&]() {
            if (!v.provenance.mglHash.empty()) {
                auto m = r.blobs().get(v.provenance.mglHash, ws::BlobKind::Brief);
                if (m.ok()) v.mgl = m.value();
            }
            if (!v.provenance.draftHash.empty()) {
                auto b = r.blobs().get(v.provenance.draftHash, ws::BlobKind::Brief);
                if (b.ok()) {
                    auto dj = Json::parse(b.value());
                    if (dj.ok()) {
                        auto d = planDraftFromJson(dj.value());
                        if (d.ok() && planDraftHash(d.value()) == v.provenance.draftHash) v.draft = std::move(d).take();
                    }
                }
            }
        };
        if (e.kind == kLlmPlanRequestEvent) {
            v.requests += 1;
            if (v.provenance.provider.empty()) {
                v.provenance.provider = p["provider"].asString();
                v.provenance.providerKind = p["providerKind"].asString();
                v.provenance.model = p["model"].asString();
                v.provenance.mock = p["mock"].asBool();
                v.provenance.briefHash = p["briefHash"].asString();
            }
            v.provenance.requestDigests.push_back(p["requestDigest"].asString());
        } else if (e.kind == kLlmPlanResultEvent) {
            auto st = statusFromName(p["status"].asString());
            v.status = st ? *st : LlmPlanStatus::Uncertain;
            v.reasons = reasonsFromJson(p["reasons"]);
            v.provenance = provenanceFromJson(p["provenance"]);
            v.failureKind = p["failure"]["kind"].asString();
            v.failureCode = p["failure"]["code"].asString();
            readPlan();
            readKept();
        } else if (e.kind == kLlmPlanRepairEvent) {
            // MG-624: the person's local repair of a refused attempt.
            if (v.status != LlmPlanStatus::Refused) continue;
            v.repairs += 1;
            readKept();
            v.reasons = reasonsFromJson(p["reasons"]);
            if (p["ok"].asBool()) {
                v.status = LlmPlanStatus::Proposed;
                v.provenance = provenanceFromJson(p["provenance"]);
                readPlan();
                if (!v.draft) v.status = LlmPlanStatus::Refused;  // the plan blobs are not in this copy
            }
        } else if (e.kind == kLlmPlanAdoptedEvent) {
            v.adoptedPlan = p["plan"].asString();
            v.provenance.attempt = attempt;
            v.provenance.plan = p["plan"].asString();
            v.provenance.revisionHash = p["revisionHash"].asString();
            v.provenance.edited = p["edited"].asBool();
            if (auto sid = ws::SessionId::parse(p["session"].asString()); sid.ok()) {
                v.session = sid.value();
                v.provenance.session = sid.value();
            }
        }
    }
    return out;
}

Result<std::optional<PlanAttemptView>> SongSessionPlanner::attempt(std::string_view id) {
    auto h = history();
    if (!h.ok()) return h.error();
    for (auto& v : h.value())
        if (v.attempt == id) return std::optional<PlanAttemptView>(std::move(v));
    return std::optional<PlanAttemptView>();
}

Result<std::optional<PlanProvenance>> SongSessionPlanner::provenanceOf(std::string_view plan) {
    auto h = history();
    if (!h.ok()) return h.error();
    for (auto& v : h.value())
        if (v.adoptedPlan && *v.adoptedPlan == plan) return std::optional<PlanProvenance>(std::move(v.provenance));
    return std::optional<PlanProvenance>();
}

Result<PlanAdoption> SongSessionPlanner::adoptAndStart(std::string_view attemptId, const PlanDraft& reviewed, DurableSessionConfig config,
                                                       SessionService& sessions, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.llmplan.not_permitted", "only the person approves a proposed plan");
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was saved");
    auto found = attempt(attemptId);
    if (!found.ok()) return found.error();
    if (!found.value()) return fail("orch.llmplan.unknown", "no plan attempt '" + clip(attemptId, 64) + "' in this workspace");
    PlanAttemptView view = std::move(*found.value());
    if ((view.status != LlmPlanStatus::Proposed && view.status != LlmPlanStatus::OfflineFallback) || !view.draft)
        return fail("orch.llmplan.not_proposed", "this plan attempt has no proposed plan (" + std::string(llmPlanStatusName(view.status)) + ")");
    if (view.adoptedPlan) return fail("orch.llmplan.adopted", "this proposal was already approved as plan " + *view.adoptedPlan);

    PlanEditor editor(*song_, *ids_, clock_);
    auto saved = editor.save("", reviewed, "", actor);
    if (!saved.ok()) return saved.error();
    const ws::SessionMode mode = config.mode;
    auto started = editor.start(saved.value().id, saved.value().headHash, std::move(config), sessions, actor);
    if (!started.ok()) return started.error();
    const PlanStart& start = started.value();
    const std::string revision = start.record.headHash;
    const bool edited = revision != view.provenance.draftHash;
    {
        auto eid = ids_->next<ws::IdKind::Event>();
        Status recorded = eid.ok() ? okStatus() : Status(eid.error());
        if (recorded.ok()) {
            Json p = Json::object();
            p["schema"] = Json(kLlmPlanEventSchema);
            p["attempt"] = Json(view.attempt);
            p["plan"] = Json(start.record.id);
            p["revisionHash"] = Json(revision);
            p["proposedHash"] = Json(view.provenance.draftHash);
            p["edited"] = Json(edited);
            p["session"] = Json(start.session.record.id.str());
            p["actor"] = Json("user");
            auto tx = song_->store().write();
            if (!tx.ok()) recorded = tx.error();
            else if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kLlmPlanAdoptedEvent, song_->info().id.str(), p.dump(), now()}); !s.ok())
                recorded = s;
            else recorded = tx.value()->commit();
        }
        if (!recorded.ok())
            return fail("orch.llmplan.adopt_record", "session " + start.session.record.id.str() + " was started from plan " + start.record.id +
                                                         " but its link to the proposal could not be stored (" + recorded.error().code + ")");
    }
    PlanAdoption out;
    out.start = start;
    out.provenance = view.provenance;
    out.provenance.attempt = view.attempt;
    out.provenance.plan = start.record.id;
    out.provenance.revisionHash = revision;
    out.provenance.edited = edited;
    out.provenance.session = start.session.record.id;
    if (mode == ws::SessionMode::Guided) {
        GuidedMode guided(*song_, sessions, *ids_, clock_);
        auto decided = guided.decidePlan(start.session.record.id, DecisionChoice::Approve, actor, "approved in the plan review (MG-593)");
        if (!decided.ok()) return decided.error();
        auto loaded = sessions.load(start.session.record.id);
        if (!loaded.ok()) return loaded.error();
        for (const auto& t : loaded.value().tasks) {
            if (!t.prerequisites.empty() || t.state != TaskState::Queued) continue;
            auto moved = guided.transition(t.record.id, TaskState::Queued, t.transitionCount(), TaskState::Ready, TaskActor::systemActor(),
                                           "prerequisites met: the person approved the plan");
            if (!moved.ok()) return moved.error();
            out.readied.push_back(t.record.id);
        }
    }
    return out;
}

}  // namespace mg::orch
