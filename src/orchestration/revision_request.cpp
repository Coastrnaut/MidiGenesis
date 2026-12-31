// Revision request (MG-505). See include/midigenesis/orchestration/revision_request.h.
#include "midigenesis/orchestration/revision_request.h"

#include <algorithm>
#include <utility>

#include "midigenesis/ai/record_text.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/preference_feedback.h"
#include "midigenesis/orchestration/refused_answer.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_assignment.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

RegionInstruction instructionOf(const RevisionRequestSpec& s, const std::string& role) {
    RegionInstruction in;
    in.text = s.text;
    in.fromBar = s.fromBar;
    in.toBar = s.toBar;
    in.tracks = s.tracks;
    in.notes = s.notes;
    in.role = role;
    return in;
}

Json nativeJson(const NativeCorrection& c) {
    Json j = Json::object();
    j["kind"] = Json(std::string(nativeCorrectionName(c.kind)));
    j["amount"] = Json(c.amount);
    return j;
}

Result<NativeCorrection> nativeFrom(const Json& j) {
    const std::string k = j["kind"].asString();
    NativeCorrection c;
    c.amount = static_cast<int>(j["amount"].asInt(0));
    if (k == "transpose") c.kind = NativeCorrectionKind::Transpose;
    else if (k == "velocity") c.kind = NativeCorrectionKind::Velocity;
    else if (k == "remove") c.kind = NativeCorrectionKind::Remove;
    else if (k == "lengthen") c.kind = NativeCorrectionKind::Lengthen;
    else return fail("orch.revision.record", "a stored typed edit is not readable");
    return c;
}

// Everything known about a request, rebuilt from its records.
struct Stored {
    RevisionRequestView view;
    std::optional<NativeCorrection> typedEdit;
    std::optional<NotePatch> exactEdit;
    std::string openDispatch;  // last dispatch without a result
    std::string lastResult;    // MG-1299: the latest result record (a retry links to it)
    bool includeAnnotation = false, includePreferenceReasons = false;
    RevisionRequestSpec spec;  // region and inclusion as saved
};

Result<std::vector<Stored>> readAll(ws::StoreReader& rd, const std::optional<std::string>& taskSubject) {
    auto evs = rd.events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    std::vector<Stored> out;
    const auto& list = evs.value();
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        const bool req = it->kind == kRevisionRequestEvent, dis = it->kind == kRevisionDispatchEvent, res = it->kind == kRevisionResultEvent;
        if (!req && !dis && !res) continue;
        if (taskSubject && it->subject.value_or("") != *taskSubject) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || !p->isObject()) return fail("orch.revision.record", "a revision record is unreadable");
        const Json& j = p.value();
        if (req) {
            Stored s;
            auto task = ws::TaskId::parse(it->subject.value_or(""));
            if (!task.ok()) return fail("orch.revision.record", "a revision request names no task");
            s.view.id = it->id.str();
            s.view.task = task.value();
            s.view.correction = j["correction"].asString();
            s.view.parent = j["parent"].asString();
            s.view.route = j["route"].asString() == "provider" ? RevisionRoute::Provider : RevisionRoute::Offline;
            s.view.text = j["text"].asString();
            s.view.providerProfile = j["providerProfile"].asString();
            s.view.model = j["model"].asString();
            s.view.mock = j["mock"].asBool();
            s.view.payloadHash = j["payloadHash"].asString();
            s.view.revises = j["revises"].asString();
            if (j["included"].isArray())
                for (const auto& v : j["included"].asArray()) s.view.included.push_back(v.asString());
            s.view.at = it->createdAt;
            if (j["typedEdit"].isObject()) {
                auto n = nativeFrom(j["typedEdit"]);
                if (!n.ok()) return n.error();
                s.typedEdit = n.value();
            }
            if (j["exactEdit"].isObject()) {
                auto e = notePatchFromJson(j["exactEdit"]);
                if (!e.ok()) return fail("orch.revision.record", "a stored exact edit is not readable");
                s.exactEdit = std::move(e).take();
            }
            s.spec.parent = s.view.parent;
            s.spec.text = s.view.text;
            s.spec.fromBar = static_cast<int>(j["fromBar"].asInt(1));
            s.spec.toBar = static_cast<int>(j["toBar"].asInt(1));
            if (j["tracks"].isArray())
                for (const auto& v : j["tracks"].asArray()) s.spec.tracks.push_back(v.asString());
            if (j["notes"].isArray())
                for (const auto& v : j["notes"].asArray()) s.spec.notes.push_back(static_cast<StableId>(v.asInt()));
            s.spec.route = s.view.route;
            s.spec.providerProfile = s.view.providerProfile;
            s.spec.model = s.view.model;
            s.spec.mock = s.view.mock;
            s.spec.revises = s.view.revises;
            s.spec.includeAnnotation = std::find(s.view.included.begin(), s.view.included.end(), "annotation") != s.view.included.end();
            s.spec.includePreferenceReasons =
                std::find(s.view.included.begin(), s.view.included.end(), "preference_reasons") != s.view.included.end();
            out.push_back(std::move(s));
            continue;
        }
        const std::string rid = j["request"].asString();
        auto st = std::find_if(out.begin(), out.end(), [&](const Stored& s) { return s.view.id == rid; });
        if (st == out.end()) return fail("orch.revision.record", "a revision record names an unknown request");
        if (dis) {
            ++st->view.dispatches;
            if (!j["retryOf"].asString().empty()) ++st->view.retries;  // MG-1299
            st->openDispatch = it->id.str();
            st->view.state = RevisionState::Uncertain;
        } else {
            const std::string outcome = j["outcome"].asString();
            st->view.state = outcome == "stored" ? RevisionState::Stored : outcome == "refused" ? RevisionState::Refused : RevisionState::Failed;
            st->view.child = j["child"].asString();
            st->view.code = j["code"].asString();
            st->view.reason = j["reason"].asString();  // MG-4131; "" and false in older records
            st->view.kept = j["kept"].asBool();
            st->view.keptNotes = j["keptNotes"].asBool();
            st->view.stopReason.clear();  // MG-1299: the stop facts of this result, absent in older records
            st->view.outputTokens.reset();
            st->view.reasoningTokens.reset();
            if (j["stop"].isObject()) {
                const Json& stop = j["stop"];
                st->view.stopReason = stop["stop_reason"].asString();
                if (stop["output_tokens"].isInt()) st->view.outputTokens = stop["output_tokens"].asInt();
                if (stop["reasoning_tokens"].isInt()) st->view.reasoningTokens = stop["reasoning_tokens"].asInt();
            }
            st->openDispatch.clear();
            st->lastResult = it->id.str();
        }
    }
    return out;
}

Result<Stored> findRequest(ws::WorkspaceService& song, std::string_view requestId) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto all = readAll(*rd.value(), std::nullopt);
    if (!all.ok()) return all.error();
    for (auto& s : all.value())
        if (s.view.id == requestId) return std::move(s);
    return fail("orch.revision.unknown", "no revision request " + std::string(requestId));
}

Status append(ws::WorkspaceService& song, ws::IdGenerator& ids, const char* kind, const ws::TaskId& task, const Json& payload, ws::UtcTime at,
              std::string* idOut = nullptr) {
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, task.str(), payload.dump(), at}); !s.ok()) return s;
    if (auto s = tx.value()->commit(); !s.ok()) return s;
    if (idOut) *idOut = eid.value().str();
    return okStatus();
}

struct Refusal {  // MG-4131: why, in words, and whether the received answer (with readable notes) is kept
    std::string reason;
    bool kept = false, keptNotes = false;
};

Result<RevisionRequestView> recordResult(ws::WorkspaceService& song, ws::IdGenerator& ids, const Stored& s, const std::string& outcome,
                                         const std::string& child, const std::string& code, ws::UtcTime at, const std::string& dispatch = {},
                                         const Refusal& refusal = {}, const Json& stop = Json()) {
    Json p = Json::object();
    p["schema"] = Json(kRevisionResultSchema);
    p["request"] = Json(s.view.id);
    p["outcome"] = Json(outcome);
    p["child"] = Json(child);
    p["code"] = Json(code);
    if (!dispatch.empty()) p["dispatch"] = Json(dispatch);
    if (!refusal.reason.empty()) p["reason"] = Json(refusal.reason);
    if (refusal.kept) {
        p["kept"] = Json(true);
        p["keptNotes"] = Json(refusal.keptNotes);
    }
    if (stop.isObject()) p["stop"] = stop;  // MG-1299: only failures recorded by finishRevisionDispatchFailed
    if (auto st = append(song, ids, kRevisionResultEvent, s.view.task, p, at); !st.ok()) return st.error();
    RevisionRequestView v = s.view;
    v.state = outcome == "stored" ? RevisionState::Stored : outcome == "refused" ? RevisionState::Refused : RevisionState::Failed;
    v.child = child;
    v.code = code;
    v.reason = refusal.reason;
    v.kept = refusal.kept;
    v.keptNotes = refusal.keptNotes;
    v.stopReason.clear();
    v.outputTokens.reset();
    v.reasoningTokens.reset();
    if (stop.isObject()) {
        v.stopReason = stop["stop_reason"].asString();
        if (stop["output_tokens"].isInt()) v.outputTokens = stop["output_tokens"].asInt();
        if (stop["reasoning_tokens"].isInt()) v.reasoningTokens = stop["reasoning_tokens"].asInt();
    }
    return v;
}

// MG-4131: keeps the received answer in the song, then records that it was refused. When the second write fails, the request
// stays "uncertain" and the answer is kept already.
Result<RevisionRequestView> recordRefusedAnswer(ws::WorkspaceService& song, ws::IdGenerator& ids, const Stored& s, RefusedAnswer answer,
                                                const std::string& code, const std::string& servedModel, ws::UtcTime at, const std::string& dispatch) {
    const auto& spec = s.spec;
    std::string where;
    for (const auto& t : spec.tracks) where += (where.empty() ? "" : ", ") + t;
    answer.of = s.view.id;
    answer.task = s.view.task;
    answer.title = "Revision: " + (where.empty() ? std::string("every track") : where) + ", " +
                   (spec.fromBar == spec.toBar ? "bar " + std::to_string(spec.fromBar) : "bars " + std::to_string(spec.fromBar) + "-" + std::to_string(spec.toBar));
    answer.code = code;
    answer.model = servedModel.empty() ? s.view.model : servedModel;
    answer.mock = s.view.mock;
    if (auto st = keepRefusedAnswer(song, ids, answer, at); !st.ok()) return st.error();
    return recordResult(song, ids, s, "refused", "", code, at, dispatch, Refusal{refusalText(answer.reasons), true, answer.notes.has_value()});
}

// Session gate for provider dispatch: the candidate's task, when it belongs to a durable session, needs an active or
// interrupted session (paused, cancelled and completed sessions refuse).
Status sessionAllows(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto row = rd.value()->task(task);
    if (!row.ok()) return row.error();
    if (!row.value()) return okStatus();
    auto view = loadSessionFrom(*rd.value(), row.value()->session);
    if (!view.ok()) return view.error();
    const auto st = view.value().record.status;
    if (st == ws::SessionStatus::Paused) return Status::fail("orch.revision.session", "the song session is paused; resume it first");
    if (st == ws::SessionStatus::Cancelled || st == ws::SessionStatus::Completed)
        return Status::fail("orch.revision.session", "the song session has ended; nothing is sent");
    return okStatus();
}

}  // namespace

std::string_view revisionRouteName(RevisionRoute r) { return r == RevisionRoute::Provider ? "provider" : "offline"; }

std::string_view revisionStateName(RevisionState s) {
    switch (s) {
        case RevisionState::Saved: return "saved";
        case RevisionState::Uncertain: return "uncertain";
        case RevisionState::Stored: return "stored";
        case RevisionState::Refused: return "refused";
        case RevisionState::Failed: return "failed";
    }
    return "saved";
}

std::string RevisionRequestView::stateText() const {
    switch (state) {
        case RevisionState::Saved:
            return route == RevisionRoute::Offline ? "Saved; the offline edit has not been applied yet." : "Saved; nothing has been sent.";
        case RevisionState::Uncertain:
            return "Sent " + std::to_string(dispatches) +
                   " time(s) without a recorded outcome. The request may have been received and charged; it is never resent automatically.";
        case RevisionState::Stored: return "Stored as a new candidate " + child.substr(0, 12) + "; the original is unchanged.";
        case RevisionState::Refused:
            return "The revision was refused (" + code + "); no candidate was stored." + (reason.empty() ? std::string() : " " + reason + ".") +
                   (kept ? " " + refusedAnswerPlace(1, keptNotes ? 1 : 0) : std::string());
        case RevisionState::Failed:
            if (!reason.empty())  // MG-1299
                return "The request failed (" + code + "): " + reason + ". Retry sends it again only when you choose.";
            return "The request failed (" + code + "); no candidate was stored.";
    }
    return {};
}

bool RevisionRequestView::retryAvailable() const {
    return state == RevisionState::Failed && route == RevisionRoute::Provider && retries < kMaxRevisionRetries;
}

Result<RevisionPayload> previewRevisionPayload(ws::WorkspaceService& song, const RevisionRequestSpec& spec) {
    if (spec.text.empty()) return fail("orch.revision.text", "write what to change");
    if (auto s = validatePersonText(spec.text, kMaxRevisionTextBytes, true, "orch.revision.text"); !s.ok()) return s.error();
    auto parent = loadCandidate(song, spec.parent);
    if (!parent.ok()) return parent.error();
    const RegionInstruction in = instructionOf(spec, parent.value().record.provenance.role);
    auto ip = instructionPayload(parent.value().envelope.score, in, parent.value().record.candidateRevision.str());
    if (!ip.ok()) return fail("orch.revision.region", ip.error().message);
    RevisionPayload out;
    Json j = Json::object();
    j["schema"] = Json(kRevisionPayloadSchema);
    j["request"] = Json(spec.text);
    j["region"] = ip.value().payload;
    if (spec.includeAnnotation) {
        auto a = candidateAnnotation(song, spec.parent);
        if (!a.ok()) return a.error();
        j["personNote"] = Json(a.value() ? a.value()->content.note : std::string());
        out.included.push_back("annotation");
    }
    if (spec.includePreferenceReasons) {
        auto prefs = activePreferences(song, parent.value().record.task);
        if (!prefs.ok()) return prefs.error();
        Json reasons = Json::array();
        for (const auto& r : prefs.value()) {
            if (r.reason.empty() || (r.first != spec.parent && r.second != spec.parent)) continue;
            Json e = Json::object();
            e["preferredThisCandidate"] = Json(r.preferred() == spec.parent);
            e["noPreference"] = Json(r.choice == PreferenceChoice::NoPreference);
            e["reason"] = Json(r.reason);
            reasons.push(std::move(e));
        }
        j["preferenceReasons"] = std::move(reasons);
        out.included.push_back("preference_reasons");
    }
    out.payload = j;
    out.bytes = j.dump();
    out.hash = sha256Hex(out.bytes);
    out.size = out.bytes.size();
    out.scopeText = ip.value().scopeText;
    return out;
}

Result<RevisionRequestView> saveRevisionRequest(ws::WorkspaceService& song, ws::IdGenerator& ids, const RevisionRequestSpec& spec,
                                                const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.revision.not_permitted", "only the person asks for a revision");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the request was not saved");
    if (spec.route == RevisionRoute::Offline) {
        if (spec.typedEdit.has_value() == spec.exactEdit.has_value())
            return fail("orch.revision.edit", "an offline revision needs exactly one typed edit");
        if (spec.providerProfile != kOfflineProfile) return fail("orch.revision.profile", "an offline revision uses no provider profile");
    } else {
        if (spec.typedEdit || spec.exactEdit) return fail("orch.revision.edit", "a provider revision is described in words only");
        if (spec.providerProfile == kOfflineProfile || !isValidProviderProfileId(spec.providerProfile))
            return fail("orch.revision.profile", "choose a provider profile for this request");
        if (spec.model.size() > kMaxCandidateModelBytes) return fail("orch.revision.profile", "the model label is limited to 128 bytes");
    }
    auto payload = previewRevisionPayload(song, spec);
    if (!payload.ok()) return payload.error();
    auto parent = loadCandidate(song, spec.parent);
    if (!parent.ok()) return parent.error();
    const std::string role = parent.value().record.provenance.role;
    if (spec.typedEdit) {
        auto check = nativeCorrectionPatch(parent.value().envelope.score, instructionOf(spec, role), *spec.typedEdit);
        if (!check.ok()) return fail("orch.revision.edit", check.error().message);
    }
    // 1. The words and region, stored as the MG-456 correction request (the prompt is saved before anything else).
    auto corr = requestCorrection(song, ids, spec.parent, instructionOf(spec, role), actor, at);
    if (!corr.ok()) return corr.error();
    // 2. The revision record.
    Json p = Json::object();
    p["schema"] = Json(kRevisionRequestSchema);
    p["correction"] = Json(corr.value().id);
    p["parent"] = Json(spec.parent);
    p["route"] = Json(std::string(revisionRouteName(spec.route)));
    p["text"] = Json(spec.text);
    p["fromBar"] = Json(spec.fromBar);
    p["toBar"] = Json(spec.toBar);
    Json tracks = Json::array();
    for (const auto& t : spec.tracks) tracks.push(Json(t));
    p["tracks"] = std::move(tracks);
    Json notes = Json::array();
    for (auto n : spec.notes) notes.push(Json(static_cast<std::int64_t>(n)));
    p["notes"] = std::move(notes);
    p["providerProfile"] = Json(spec.providerProfile);
    p["model"] = Json(spec.model);
    p["mock"] = Json(spec.mock);
    p["payloadHash"] = Json(payload.value().hash);
    Json inc = Json::array();
    for (const auto& i : payload.value().included) inc.push(Json(i));
    p["included"] = std::move(inc);
    if (spec.typedEdit) p["typedEdit"] = nativeJson(*spec.typedEdit);
    if (spec.exactEdit) p["exactEdit"] = notePatchToJson(*spec.exactEdit);
    if (!spec.revises.empty()) p["revises"] = Json(spec.revises);  // MG-1297: older records stay byte-identical
    p["actor"] = Json("user");
    std::string id;
    if (auto s = append(song, ids, kRevisionRequestEvent, corr.value().task, p, at, &id); !s.ok()) return s.error();
    return loadRevisionRequest(song, id);
}

Result<RevisionRequestView> applyOfflineRevision(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId,
                                                 const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.revision.not_permitted", "only the person applies a revision");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; nothing was stored");
    auto s = findRequest(song, requestId);
    if (!s.ok()) return s.error();
    const Stored& st = s.value();
    if (st.view.route != RevisionRoute::Offline) return fail("orch.revision.route", "this request is meant for a provider");
    if (st.view.state != RevisionState::Saved) return fail("orch.revision.done", "this request already has an outcome");
    auto parent = loadCandidate(song, st.view.parent);
    if (!parent.ok()) return parent.error();
    const std::string role = parent.value().record.provenance.role;
    NotePatch patch;
    std::string engine = "native-revision:exact";
    if (st.typedEdit) {
        auto n = nativeCorrectionPatch(parent.value().envelope.score, instructionOf(st.spec, role), *st.typedEdit);
        if (!n.ok()) return recordResult(song, ids, st, "refused", "", n.error().code, at, {}, Refusal{n.error().message});
        patch = n.value().patch;
        engine = std::string("native-revision:") + std::string(nativeCorrectionName(st.typedEdit->kind));
    } else if (st.exactEdit) {
        patch = *st.exactEdit;
    }
    auto child = storeCorrectionCandidate(song, ids, st.view.correction, patch, CandidateProvenance{role, kOfflineProfile, engine, false}, at);
    if (!child.ok()) {
        if (child.error().code.rfind("ws.", 0) == 0) return child.error();  // storage failure: nothing recorded, retry later
        return recordResult(song, ids, st, "refused", "", child.error().code, at, {}, Refusal{child.error().message});
    }
    return recordResult(song, ids, st, "stored", child.value().stored.recordHash, "", at);
}

Result<RevisionDispatch> beginRevisionDispatch(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId, bool consentConfirmed,
                                               bool acknowledgeCharged, const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.revision.not_permitted", "only the person sends a revision request");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; nothing is sent");
    auto s = findRequest(song, requestId);
    if (!s.ok()) return s.error();
    const Stored& st = s.value();
    if (st.view.route != RevisionRoute::Provider) return fail("orch.revision.route", "this request is an offline edit");
    if (st.view.state == RevisionState::Stored || st.view.state == RevisionState::Refused || st.view.state == RevisionState::Failed)
        return fail("orch.revision.done", "this request already has an outcome");
    const bool rerun = st.view.state == RevisionState::Uncertain;
    if (rerun && !acknowledgeCharged)
        return fail("orch.revision.uncertain", "an earlier send has no recorded outcome; it may have been received and charged");
    if (!consentConfirmed) return fail("orch.revision.consent", "sending needs your consent for this provider; nothing was sent");
    if (auto g = sessionAllows(song, st.view.task); !g.ok()) return g.error();
    auto payload = previewRevisionPayload(song, st.spec);
    if (!payload.ok()) return payload.error();
    if (payload.value().hash != st.view.payloadHash)
        return fail("orch.revision.payload", "what would be sent differs from the saved request; save the request again");
    auto parent = loadCandidate(song, st.view.parent);
    if (!parent.ok()) return parent.error();
    Json p = Json::object();
    p["schema"] = Json(kRevisionDispatchSchema);
    p["request"] = Json(st.view.id);
    p["payloadHash"] = Json(payload.value().hash);
    p["providerProfile"] = Json(st.view.providerProfile);
    p["rerun"] = Json(rerun);
    p["consent"] = Json(true);
    p["actor"] = Json("user");
    std::string dispatchId;
    if (auto a = append(song, ids, kRevisionDispatchEvent, st.view.task, p, at, &dispatchId); !a.ok()) return a.error();
    RevisionDispatch d;
    d.request = st.view.id;
    d.dispatch = dispatchId;
    d.payload = std::move(payload).take();
    d.role = parent.value().record.provenance.role;
    d.providerProfile = st.view.providerProfile;
    d.model = st.view.model;
    d.mock = st.view.mock;
    d.rerun = rerun;
    return d;
}

Result<RevisionRequestView> finishRevisionDispatch(ws::WorkspaceService& song, ws::IdGenerator& ids, const RevisionDispatch& dispatch,
                                                   const Result<RevisionReply>& reply, ws::UtcTime at) {
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the outcome is not stored");
    auto s = findRequest(song, dispatch.request);
    if (!s.ok()) return s.error();
    const Stored& st = s.value();
    if (st.openDispatch != dispatch.dispatch) return fail("orch.revision.dispatch", "this is not the open send of the request");
    if (!reply.ok()) return recordResult(song, ids, st, "failed", "", reply.error().code, at, dispatch.dispatch);
    auto parent = loadCandidate(song, st.view.parent);
    if (!parent.ok()) return parent.error();
    const Composition& music = parent.value().envelope.score;
    std::vector<std::string> tracks = st.spec.tracks;
    if (tracks.empty())
        for (const auto& t : music.tracks) tracks.push_back(t.name);
    auto ingested = ingestRoleResultJson(music, IngestScope::ownedBars(dispatch.role, st.spec.fromBar, st.spec.toBar, tracks), reply.value().roleResult);
    if (ingested.outcome != IngestOutcome::Accepted) {
        const std::string code = ingested.issues.empty() ? std::string("ingest.rejected") : ingested.issues.front().code;
        return recordRefusedAnswer(song, ids, st, describeRefusedAnswer(music, reply.value().roleResult, ingested.issues), code,
                                   reply.value().servedModel, at, dispatch.dispatch);
    }
    auto child = storeCorrectionCandidate(song, ids, st.view.correction, ingested.patch,
                                          withServedModel({dispatch.role, dispatch.providerProfile, dispatch.model, dispatch.mock}, reply.value().servedModel), at);
    if (!child.ok()) {
        if (child.error().code.rfind("ws.", 0) == 0) return child.error();
        return recordRefusedAnswer(song, ids, st,
                                   describeRefusedAnswer(music, reply.value().roleResult, {IngestIssue{child.error().code, "", child.error().message}}),
                                   child.error().code, reply.value().servedModel, at, dispatch.dispatch);
    }
    return recordResult(song, ids, st, "stored", child.value().stored.recordHash, "", at, dispatch.dispatch);
}

Result<RevisionRequestView> finishRevisionDispatchFailed(ws::WorkspaceService& song, ws::IdGenerator& ids, const RevisionDispatch& dispatch,
                                                         const ai::StructuredResponse& normalized, ws::UtcTime at) {
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the outcome is not stored");
    auto s = findRequest(song, dispatch.request);
    if (!s.ok()) return s.error();
    const Stored& st = s.value();
    if (st.openDispatch != dispatch.dispatch) return fail("orch.revision.dispatch", "this is not the open send of the request");
    if (normalized.ok) return fail("orch.revision.reply", "the reply holds an answer; store it with finishRevisionDispatch");
    // The failure message never holds a prompt, an answer or a key (ProviderFailure); it is redacted again and bounded.
    const std::string reason = ai::boundedRedacted(normalized.failure.message, kMaxRevisionReasonBytes);
    Json stop = Json::object();
    stop["stop_reason"] = Json(ai::stopReasonName(normalized.stopReason));
    if (normalized.usage.reported) stop["output_tokens"] = Json(normalized.usage.outputTokens);
    if (normalized.usage.reported && normalized.usage.reasoningReported) stop["reasoning_tokens"] = Json(normalized.usage.reasoningTokens);
    const std::string code = normalized.failure.code.empty() ? ai::failureKindName(normalized.failure.kind) : normalized.failure.code;
    return recordResult(song, ids, st, "failed", "", code, at, dispatch.dispatch, Refusal{reason}, stop);
}

Result<RevisionDispatch> beginRevisionRetry(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId, bool consentConfirmed,
                                            const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.revision.not_permitted", "only the person retries a request");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; nothing is sent");
    auto s = findRequest(song, requestId);
    if (!s.ok()) return s.error();
    const Stored& st = s.value();
    if (st.view.route != RevisionRoute::Provider) return fail("orch.revision.route", "this request is an offline edit");
    if (st.view.state != RevisionState::Failed)
        return fail("orch.revision.not_failed", "only a failed request can be retried; this one is " + std::string(revisionStateName(st.view.state)));
    if (st.view.retries >= kMaxRevisionRetries)
        return fail("orch.revision.retry_limit", "this request was retried " + std::to_string(kMaxRevisionRetries) + " times; revise it instead");
    if (!consentConfirmed) return fail("orch.revision.consent", "sending needs your consent for this provider; nothing was sent");
    if (auto g = sessionAllows(song, st.view.task); !g.ok()) return g.error();
    auto payload = previewRevisionPayload(song, st.spec);
    if (!payload.ok()) return payload.error();
    if (payload.value().hash != st.view.payloadHash)
        return fail("orch.revision.payload", "what would be sent differs from the saved request; save the request again");
    auto parent = loadCandidate(song, st.view.parent);
    if (!parent.ok()) return parent.error();
    Json p = Json::object();
    p["schema"] = Json(kRevisionDispatchSchema);
    p["request"] = Json(st.view.id);
    p["payloadHash"] = Json(payload.value().hash);
    p["providerProfile"] = Json(st.view.providerProfile);
    p["rerun"] = Json(false);
    p["retryOf"] = Json(st.lastResult);
    p["consent"] = Json(true);
    p["actor"] = Json("user");
    std::string dispatchId;
    if (auto a = append(song, ids, kRevisionDispatchEvent, st.view.task, p, at, &dispatchId); !a.ok()) return a.error();
    RevisionDispatch d;
    d.request = st.view.id;
    d.dispatch = dispatchId;
    d.payload = std::move(payload).take();
    d.role = parent.value().record.provenance.role;
    d.providerProfile = st.view.providerProfile;
    d.model = st.view.model;
    d.mock = st.view.mock;
    d.rerun = false;
    return d;
}

Result<RevisionRequestView> reviseFailedRevision(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId,
                                                 std::string text, const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.revision.not_permitted", "only the person revises a request");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; nothing was saved");
    auto st = findRequest(song, requestId);
    if (!st.ok()) return st.error();
    const Stored& orig = st.value();
    if (orig.view.state != RevisionState::Failed && orig.view.state != RevisionState::Refused)
        return fail("orch.revision.not_failed", "only a failed or refused request can be revised; this one is " +
                                                    std::string(revisionStateName(orig.view.state)));
    RevisionRequestSpec spec = orig.spec;
    spec.text = std::move(text);
    spec.typedEdit = orig.typedEdit;
    spec.exactEdit = orig.exactEdit;
    spec.revises = orig.view.id;
    // Saved only: no dispatch, no apply, no provider (MG-1297 FR-004).
    return saveRevisionRequest(song, ids, spec, actor, at);
}

Result<std::vector<RevisionRequestView>> revisionRequests(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto all = readAll(*rd.value(), task.str());
    if (!all.ok()) return all.error();
    std::vector<RevisionRequestView> out;
    for (auto& s : all.value()) out.push_back(std::move(s.view));
    return out;
}

Result<RevisionRequestView> loadRevisionRequest(ws::WorkspaceService& song, std::string_view requestId) {
    auto s = findRequest(song, requestId);
    if (!s.ok()) return s.error();
    return std::move(s).take().view;
}

}  // namespace mg::orch
