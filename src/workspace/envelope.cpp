// Canonical revision envelope (MG-320).
#include "midigenesis/workspace/envelope.h"

#include <algorithm>
#include <charconv>
#include <set>
#include <stdexcept>

#include "midigenesis/core/reference_licence.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/workspace/blob_store.h"
#include "midigenesis/workspace/document_bridge.h"  // MG-4053: envelopeWithScore

namespace mg::ws {
namespace {

Status fail(std::string code, std::string message) { return Status::fail(std::move(code), std::move(message)); }

template <class T>
Result<T> failR(std::string code, std::string message) {
    return Result<T>::fail(std::move(code), std::move(message));
}

void sortConstraints(std::vector<orch::IntentConstraint>& cs) {
    std::sort(cs.begin(), cs.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
}

ComponentBlob blob(BlobKind k, std::string bytes) {
    ComponentBlob b;
    b.kind = k;
    b.hash = contentHash(k, bytes);
    b.bytes = std::move(bytes);
    return b;
}

std::string constraintsBytes(const std::vector<orch::IntentConstraint>& cs) {
    Json a = Json::array();
    for (const auto& c : cs) a.push(orch::constraintToJson(c));
    return a.dump();
}

}  // namespace

std::string_view planStateName(PlanState s) {
    switch (s) {
        case PlanState::None: return "none";
        case PlanState::Attached: return "attached";
        case PlanState::Detached: return "detached";
    }
    return "none";
}

Status validateEnvelope(const RevisionEnvelope& e) {
    if ((e.planState == PlanState::None) != !e.plan.has_value())
        return fail("ws.envelope.plan_state", "a plan is present exactly when the plan state is attached or detached");
    if (e.planState == PlanState::Detached) {
        if (e.detachReason.empty() || e.detachReason.size() > kMaxDetachReasonBytes)
            return fail("ws.envelope.detach_reason", "a detached plan needs a reason of 1..2000 bytes");
    } else if (!e.detachReason.empty()) {
        return fail("ws.envelope.detach_reason", "only a detached plan carries a detach reason");
    }
    if (!std::is_sorted(e.constraints.begin(), e.constraints.end(), [](const auto& a, const auto& b) { return a.id < b.id; }))
        return fail("ws.envelope.constraints", "constraints must be sorted by id");
    if (auto ce = orch::validateConstraints(e.constraints); !ce.ok()) return fail("ws.envelope.constraints", ce.message);
    if (orch::lockSummaryToJson(e.locks).dump() != orch::lockSummaryToJson(orch::lockSummaryOf(e.score)).dump())
        return fail("ws.envelope.locks", "the lock summary does not match the locks of the score");
    // MG-551 follow-up (1M-note songs): a sorted copy proves the ids clean without a tree of a million nodes; only a
    // song with a bad id runs the in-order loop below, which names the same first offending id as before.
    bool idsClean = true;
    {
        std::vector<StableId> tracks, notes;
        tracks.reserve(e.score.tracks.size());
        std::size_t total = 0;
        for (const auto& t : e.score.tracks) total += t.notes.size();
        notes.reserve(total);
        for (const auto& t : e.score.tracks) {
            tracks.push_back(t.id);
            for (const auto& n : t.notes) {
                if (n.id == 0 || n.id >= e.score.nextId) idsClean = false;
                notes.push_back(n.id);
            }
        }
        std::sort(tracks.begin(), tracks.end());
        std::sort(notes.begin(), notes.end());
        idsClean = idsClean && std::adjacent_find(tracks.begin(), tracks.end()) == tracks.end() &&
                   std::adjacent_find(notes.begin(), notes.end()) == notes.end();
    }
    if (!idsClean) {
        std::set<StableId> noteIds, trackIds;
        for (const auto& t : e.score.tracks) {
            if (!trackIds.insert(t.id).second) return fail("ws.envelope.ids", "duplicate track id " + std::to_string(t.id));
            for (const auto& n : t.notes) {
                if (n.id == 0 || n.id >= e.score.nextId)
                    return fail("ws.envelope.ids", "note id " + std::to_string(n.id) + " is zero or not below nextId");
                if (!noteIds.insert(n.id).second) return fail("ws.envelope.ids", "duplicate note id " + std::to_string(n.id));
            }
        }
    }
    // MG-551 follow-up: the check needs only the errors; the message of a failing score still lists every diagnostic of
    // a full run, as before.
    ValidationOptions errorsOnly;
    errorsOnly.errorsOnly = true;
    if (!hasErrors(validateComposition(e.score, errorsOnly))) return okStatus();
    const auto diags = validateComposition(e.score);
    if (hasErrors(diags)) return fail("ws.envelope.score", "the score does not validate: " + formatDiagnostics(diags));
    return okStatus();
}

Result<RevisionEnvelope> envelopeFromScore(Composition score, std::vector<orch::IntentConstraint> constraints) {
    RevisionEnvelope e;
    e.locks = orch::lockSummaryOf(score);
    e.score = std::move(score);
    sortConstraints(constraints);
    e.constraints = std::move(constraints);
    if (auto v = validateEnvelope(e); !v.ok()) return v.error();
    return e;
}

Result<RevisionEnvelope> envelopeFromProject(const mgl::Project& project, std::vector<orch::IntentConstraint> constraints) {
    auto e = envelopeFromScore(project.score, std::move(constraints));
    if (!e.ok()) return e;
    RevisionEnvelope out = std::move(e).take();
    out.planState = PlanState::Attached;
    out.plan = project.plan;
    if (auto v = validateEnvelope(out); !v.ok()) return v.error();
    return out;
}

std::vector<ComponentBlob> EncodedEnvelope::all() const {
    std::vector<ComponentBlob> v{score};
    if (plan) v.push_back(*plan);
    v.push_back(constraints);
    v.push_back(locks);
    v.push_back(envelope);
    return v;
}

Result<EncodedEnvelope> encodeEnvelope(const RevisionEnvelope& e) {
    if (auto v = validateEnvelope(e); !v.ok()) return v.error();
    EncodedEnvelope out;
    out.score = blob(BlobKind::Score, toJson(e.score).dump());
    if (e.plan) out.plan = blob(BlobKind::Plan, mgl::toJson(*e.plan).dump());
    out.constraints = blob(BlobKind::Constraints, constraintsBytes(e.constraints));
    out.locks = blob(BlobKind::Locks, orch::lockSummaryToJson(e.locks).dump());
    Json env = Json::object();
    env["schema"] = std::string(kEnvelopeSchema);
    env["score"] = out.score.hash;
    env["plan_state"] = std::string(planStateName(e.planState));
    env["plan"] = out.plan ? Json(out.plan->hash) : Json();
    env["detach_reason"] = e.detachReason;
    env["constraints"] = out.constraints.hash;
    env["locks"] = out.locks.hash;
    out.envelope = blob(BlobKind::Envelope, env.dump());
    return out;
}

std::string envelopeHash(const RevisionEnvelope& e) {
    auto enc = encodeEnvelope(e);
    if (!enc.ok()) throw std::logic_error("envelopeHash on invalid envelope: " + enc.error().code);
    return enc->contentHash();
}

Result<RevisionEnvelope> decodeEnvelope(std::string_view envelopeBytes, const BlobLookup& lookup) {
    auto ej = Json::parse(envelopeBytes);
    if (!ej.ok() || !ej->isObject() || ej.value()["schema"].asString() != kEnvelopeSchema)
        return failR<RevisionEnvelope>("ws.envelope.format", "not a mg.revision.envelope/1 object");
    const Json& env = ej.value();
    auto fetch = [&](const char* field, BlobKind kind, std::string& bytes) -> Status {
        const std::string h = env[field].asString();
        if (!isContentHash(h)) return fail("ws.envelope.format", std::string("field '") + field + "' is not a content hash");
        auto b = lookup ? lookup(h) : std::nullopt;
        if (!b) return fail("ws.envelope.missing", std::string("component '") + field + "' is missing");
        if (contentHash(kind, *b) != h) return fail("ws.envelope.corrupt", std::string("component '") + field + "' does not match its hash");
        bytes = std::move(*b);
        return okStatus();
    };
    RevisionEnvelope e;
    const std::string state = env["plan_state"].asString();
    if (state == "none") e.planState = PlanState::None;
    else if (state == "attached") e.planState = PlanState::Attached;
    else if (state == "detached") e.planState = PlanState::Detached;
    else return failR<RevisionEnvelope>("ws.envelope.format", "unknown plan state");
    e.detachReason = env["detach_reason"].asString();

    std::string bytes;
    if (auto s = fetch("score", BlobKind::Score, bytes); !s.ok()) return s.error();
    const Json::Limits limits = Json::ownTextLimits(kMaxBlobBytes);  // MG-4922: what the store accepts can be read
    auto sj = Json::parse(bytes, limits);
    if (!sj.ok()) return failR<RevisionEnvelope>("ws.envelope.format", "score is not JSON");
    auto score = compositionFromJson(sj.value());
    if (!score.ok()) return score.error();
    e.score = std::move(score).take();

    if (e.planState != PlanState::None) {
        if (auto s = fetch("plan", BlobKind::Plan, bytes); !s.ok()) return s.error();
        auto pj = Json::parse(bytes, limits);
        if (!pj.ok()) return failR<RevisionEnvelope>("ws.envelope.format", "plan is not JSON");
        auto lr = mgl::fromJson(pj.value());
        if (!lr.ok()) return failR<RevisionEnvelope>("ws.envelope.plan", "stored plan does not load");
        e.plan = std::move(*lr.document);
    } else if (!env["plan"].isNull()) {
        return failR<RevisionEnvelope>("ws.envelope.plan_state", "plan hash present with plan state none");
    }

    if (auto s = fetch("constraints", BlobKind::Constraints, bytes); !s.ok()) return s.error();
    auto cj = Json::parse(bytes, limits);
    if (!cj.ok() || !cj->isArray()) return failR<RevisionEnvelope>("ws.envelope.format", "constraints are not a JSON array");
    for (std::size_t i = 0; i < cj->size(); ++i) {
        auto c = orch::constraintFromJson(cj->asArray()[i]);
        if (!c) return failR<RevisionEnvelope>("ws.envelope.constraints", "malformed constraint");
        e.constraints.push_back(std::move(*c));
    }

    if (auto s = fetch("locks", BlobKind::Locks, bytes); !s.ok()) return s.error();
    e.locks = orch::lockSummaryOf(e.score);
    if (orch::lockSummaryToJson(e.locks).dump() != bytes)
        return failR<RevisionEnvelope>("ws.envelope.locks", "stored lock summary does not match the score");

    auto again = encodeEnvelope(e);
    if (!again.ok()) return again.error();
    if (again->envelope.bytes != envelopeBytes)
        return failR<RevisionEnvelope>("ws.envelope.noncanonical", "re-encoding does not reproduce the stored envelope");
    return e;
}

// ---------------- token ----------------

std::string RevisionToken::str() const { return "w1-" + std::to_string(sequence) + "-" + contentHash; }

Result<RevisionToken> RevisionToken::parse(std::string_view t) {
    auto bad = [] { return Result<RevisionToken>::fail("ws.token.format", "expected w1-<sequence>-<64 hex>"); };
    if (t.substr(0, 3) != "w1-") return bad();
    const auto dash = t.find('-', 3);
    if (dash == std::string_view::npos || dash == 3) return bad();
    const auto seqText = t.substr(3, dash - 3);
    if (seqText.size() > 1 && seqText[0] == '0') return bad();
    std::uint64_t seq = 0;
    const auto [p, ec] = std::from_chars(seqText.data(), seqText.data() + seqText.size(), seq);
    if (ec != std::errc() || p != seqText.data() + seqText.size() || seq == 0) return bad();
    const auto hash = t.substr(dash + 1);
    if (!isContentHash(hash)) return bad();
    return RevisionToken{seq, std::string(hash)};
}

RevisionToken tokenFor(const RevisionEnvelope& e, std::uint64_t sequence) { return RevisionToken{sequence, envelopeHash(e)}; }

// ---------------- transitions ----------------

Result<RevisionEnvelope> applyManualEdit(const RevisionEnvelope& base, Composition edited, std::string reason) {
    if (auto v = orch::lockViolations(base.score, edited); !v.empty())
        return failR<RevisionEnvelope>("ws.envelope.locked", "the edit changes locked material: " + orch::lockKeyInWords(base.score, edited, v.front()));
    if (auto st = orch::checkHeardAsBefore(base.score, edited); !st.ok()) return failR<RevisionEnvelope>("ws.envelope.locked", st.error().message);  // MG-3561
    // MG-4053: the same plan rule as an edit in the studio (the same music stays attached; changed music detaches the plan
    // and removes the score's plan text; a detached version keeps its first reason and loses any text left).
    return envelopeWithScore(base, std::move(edited), std::move(reason));
}

Result<RevisionEnvelope> attachPlan(const RevisionEnvelope& base, const mgl::Project& compiled) {
    RevisionEnvelope e = base;
    e.score = compiled.score;
    keepSongRights(e.score, base.score);  // MG-4351: here, so that no way of applying a plan can forget it
    e.locks = orch::lockSummaryOf(e.score);
    e.plan = compiled.plan;
    e.planState = PlanState::Attached;
    e.detachReason.clear();
    if (auto v = validateEnvelope(e); !v.ok()) return v.error();
    return e;
}

Result<RevisionEnvelope> withConstraints(const RevisionEnvelope& base, std::vector<orch::IntentConstraint> constraints) {
    RevisionEnvelope e = base;
    sortConstraints(constraints);
    e.constraints = std::move(constraints);
    if (auto v = validateEnvelope(e); !v.ok()) return v.error();
    return e;
}

}  // namespace mg::ws
