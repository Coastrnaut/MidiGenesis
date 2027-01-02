// Composer session record (MG-330). See include/midigenesis/workspace/session_record.h.
#include "midigenesis/workspace/session_record.h"

#include <algorithm>
#include <cstdint>
#include <string_view>
#include <vector>

namespace mg::ws {

namespace {

// At most `max` bytes of `s`, never cutting a UTF-8 character in two.
std::string clipUtf8(const std::string& s, std::size_t max) {
    if (s.size() <= max) return s;
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return s.substr(0, n);
}


template <class T>
Result<T> fail(const char* code, std::string m) {
    return Result<T>::fail(code, std::move(m));
}

bool text(const Json& o, const char* key, std::string& out, std::size_t max = kMaxSessionText) {
    if (!o.contains(key)) return true;
    if (!o[key].isString()) return false;
    out = o[key].asString();
    return out.size() <= max;
}

bool integer(const Json& o, const char* key, std::int64_t lo, std::int64_t hi, std::int64_t& out) {
    if (!o.contains(key)) return true;
    if (!o[key].isInt()) return false;
    out = o[key].asInt();
    return out >= lo && out <= hi;
}

Json proposalToJson(const SessionProposalRecord& p) {
    Json o = Json::object();
    o["id"] = Json(p.id);
    o["role"] = Json(p.role);
    o["summary"] = Json(p.summary);
    o["status"] = Json(p.status);
    o["base_token"] = Json(p.baseToken);
    o["candidate_revision"] = p.candidateRevision ? Json(p.candidateRevision->str()) : Json();
    o["candidate_hash"] = Json(p.candidateHash);
    o["candidate_branch"] = Json(p.candidateBranch);
    if (p.author) {  // MG-4704: only when known, so older readers and records are unchanged
        Json a = Json::object();
        // MG-4704 (judge): cut to the lengths the reader accepts (kind 64, provider and model 128 bytes, at a whole
        // character), so a long model name never makes the saved session unreadable.
        a["kind"] = Json(clipUtf8(p.author->kind, 64));
        a["provider"] = Json(clipUtf8(p.author->provider, 128));
        a["model"] = Json(clipUtf8(p.author->model, 128));
        a["mock"] = Json(p.author->mock);
        o["author"] = std::move(a);
    }
    if (p.offlineByLimit) o["offline_by_limit"] = Json(true);  // MG-4735
    return o;
}

Result<SessionProposalRecord> proposalFromJson(const Json& p) {
    using R = Result<SessionProposalRecord>;
    SessionProposalRecord pr;
    if (!p.isObject() || !text(p, "id", pr.id, 64) || !text(p, "role", pr.role, 64) || !text(p, "summary", pr.summary) ||
        !text(p, "status", pr.status, 32) || !text(p, "base_token", pr.baseToken, 256) ||
        !text(p, "candidate_hash", pr.candidateHash, 128) || !text(p, "candidate_branch", pr.candidateBranch, 256))
        return R::fail("ws.session.field", "a proposal is malformed");
    if (p.contains("candidate_revision") && !p["candidate_revision"].isNull()) {
        if (!p["candidate_revision"].isString()) return R::fail("ws.session.field", "candidate_revision must be text");
        auto id = RevisionId::parse(p["candidate_revision"].asString());
        if (!id.ok()) return R::fail("ws.session.field", "candidate_revision is not a revision id");
        pr.candidateRevision = id.value();
    }
    if (p.contains("author")) {  // MG-4704
        const Json& a = p["author"];
        SessionAuthor au;
        if (!a.isObject() || !text(a, "kind", au.kind, 64) || !text(a, "provider", au.provider, 128) || !text(a, "model", au.model, 128) ||
            (a.contains("mock") && !a["mock"].isBool()))
            return R::fail("ws.session.field", "a proposal author is malformed");
        if (au.kind != "offline_engine" && au.kind != "provider" && au.kind != "person")
            return R::fail("ws.session.field", "a proposal author kind must be offline_engine, provider or person");
        au.mock = a.contains("mock") && a["mock"].asBool();
        pr.author = std::move(au);
    }
    if (p.contains("offline_by_limit")) {  // MG-4735
        if (!p["offline_by_limit"].isBool()) return R::fail("ws.session.field", "offline_by_limit must be true or false");
        pr.offlineByLimit = p["offline_by_limit"].asBool();
    }
    return pr;
}

}  // namespace

Json sessionRecordToJson(const SessionRecord& r) {
    Json j = Json::object();
    j["schema"] = Json(kSessionRecordSchema);
    j["origin"] = Json(r.origin);
    j["genre"] = Json(r.genre);
    j["duration_seconds"] = Json(static_cast<std::int64_t>(r.durationSeconds));
    j["seed"] = Json(static_cast<std::int64_t>(r.seed));
    j["max_steps"] = Json(static_cast<std::int64_t>(r.maxSteps));
    j["provider_calls"] = Json(static_cast<std::int64_t>(r.providerCalls));
    j["provider_mode"] = Json(r.providerMode);
    j["status"] = Json(r.status);
    j["base_token"] = Json(r.baseToken);
    j["note"] = Json(r.note);
    JsonArray tasks;
    for (const auto& t : r.tasks) {
        Json o = Json::object();
        o["role"] = Json(t.role);
        o["status"] = Json(t.status);
        if (!t.reason.empty()) o["reason"] = Json(t.reason);  // MG-3013: only when present, so finished records keep their bytes
        tasks.push_back(std::move(o));
    }
    j["tasks"] = Json(std::move(tasks));
    std::vector<const SessionProposalRecord*> all;
    for (const auto& p : r.proposals) all.push_back(&p);
    if (all.size() > kMaxSessionProposals)
        std::stable_partition(all.begin(), all.end(), [](const auto* p) { return p->status == "staged" || p->status == "restaged"; });
    JsonArray first, more;
    for (const auto* p : all) (first.size() < kMaxSessionProposals ? first : more).push_back(proposalToJson(*p));
    j["proposals"] = Json(std::move(first));
    if (!more.empty()) j["more_proposals"] = Json(std::move(more));
    if (!r.modelChanges.empty()) {  // MG-4558
        JsonArray lines;
        for (const auto& l : r.modelChanges) lines.push_back(Json(l));
        j["model_changes"] = Json(std::move(lines));
    }
    if (!r.offlineRoles.empty()) {  // MG-4735
        JsonArray roles;
        for (const auto& x : r.offlineRoles) {
            Json o = Json::object();
            o["role"] = Json(x.role);
            o["reason"] = Json(x.reason);
            if (!x.reviews.empty()) {  // MG-1375
                JsonArray reviews;
                for (const auto& r2 : x.reviews) reviews.push_back(Json(r2));
                o["reviews"] = Json(std::move(reviews));
            }
            if (x.otherReasons) o["other_reasons"] = Json(true);
            roles.push_back(std::move(o));
        }
        j["offline_roles"] = Json(std::move(roles));
    }
    return j;
}

Result<SessionRecord> sessionRecordFromJson(const Json& j) {
    using R = Result<SessionRecord>;
    if (!j.isObject() || !j["schema"].isString() || j["schema"].asString() != kSessionRecordSchema)
        return fail<SessionRecord>("ws.session.schema", "not a composer session record (mg.composer.session/1)");
    SessionRecord r;
    std::int64_t dur = 0, seed = 1, steps = 0, calls = 0;
    if (!text(j, "origin", r.origin, 16) || !text(j, "genre", r.genre, 64) || !text(j, "provider_mode", r.providerMode, 256) ||
        !text(j, "status", r.status, 32) || !text(j, "base_token", r.baseToken, 256) || !text(j, "note", r.note) ||
        !integer(j, "duration_seconds", 0, 100000, dur) || !integer(j, "seed", 0, INT64_MAX, seed) ||
        !integer(j, "max_steps", 0, 10000, steps) || !integer(j, "provider_calls", 0, 10000, calls))
        return R::fail("ws.session.field", "a session record field has the wrong type or is out of range");
    if (r.origin != "brief" && r.origin != "plan") return R::fail("ws.session.field", "origin must be brief or plan");
    r.durationSeconds = static_cast<int>(dur);
    r.seed = static_cast<std::uint64_t>(seed);
    r.maxSteps = static_cast<int>(steps);
    r.providerCalls = static_cast<int>(calls);
    if (j.contains("tasks")) {
        if (!j["tasks"].isArray()) return R::fail("ws.session.field", "tasks must be an array");
        if (j["tasks"].asArray().size() > kMaxSessionTasks) return R::fail("ws.session.limit", "too many tasks");
        for (const auto& t : j["tasks"].asArray()) {
            SessionTask st;
            if (!t.isObject() || !text(t, "role", st.role, 64) || !text(t, "status", st.status, 32) || !text(t, "reason", st.reason, 32))
                return R::fail("ws.session.field", "a task is malformed");
            r.tasks.push_back(std::move(st));
        }
    }
    for (const char* list : {"proposals", "more_proposals"}) {
        if (!j.contains(list)) continue;
        if (!j[list].isArray()) return R::fail("ws.session.field", std::string(list) + " must be an array");
        if (list == std::string_view("proposals") && j[list].asArray().size() > kMaxSessionProposals)
            return R::fail("ws.session.limit", "too many proposals");
        for (const auto& p : j[list].asArray()) {
            auto pr = proposalFromJson(p);
            if (!pr.ok()) return pr.error();
            r.proposals.push_back(std::move(pr).take());
        }
    }
    if (j.contains("model_changes")) {  // MG-4558
        if (!j["model_changes"].isArray()) return R::fail("ws.session.field", "model_changes must be an array");
        for (const auto& l : j["model_changes"].asArray()) {
            if (!l.isString() || l.asString().size() > kMaxSessionText || r.modelChanges.size() >= kMaxSessionTasks)
                return R::fail("ws.session.field", "a model change line is malformed");
            r.modelChanges.push_back(l.asString());
        }
    }
    if (j.contains("offline_roles")) {  // MG-4735
        if (!j["offline_roles"].isArray()) return R::fail("ws.session.field", "offline_roles must be an array");
        for (const auto& x : j["offline_roles"].asArray()) {
            SessionOfflineRole o;
            if (!x.isObject() || !text(x, "role", o.role, 64) || !text(x, "reason", o.reason) || r.offlineRoles.size() >= kMaxSessionTasks)
                return R::fail("ws.session.field", "an offline role is malformed");
            if (x.contains("reviews")) {  // MG-1375
                if (!x["reviews"].isArray() || x["reviews"].asArray().size() > kMaxSessionTasks)
                    return R::fail("ws.session.field", "the reviews of an offline role are malformed");
                for (const auto& review : x["reviews"].asArray()) {
                    if (!review.isString() || review.asString().empty() || review.asString().size() > 64)
                        return R::fail("ws.session.field", "a review of an offline role is malformed");
                    o.reviews.push_back(review.asString());
                }
            }
            o.otherReasons = x["other_reasons"].asBool(false);
            r.offlineRoles.push_back(std::move(o));
        }
    }
    return r;
}

Result<SessionRecord> parseSessionRecord(std::string_view textIn) {
    auto j = Json::parse(textIn);
    if (!j.ok()) return Result<SessionRecord>::fail("ws.session.schema", "the session record is not JSON");
    return sessionRecordFromJson(j.value());
}

SessionRecord markInterrupted(SessionRecord r) {
    for (auto& t : r.tasks)
        if (t.status == "queued" || t.status == "running") t.status = "interrupted";
    if (r.status == "running" || r.status == "created" || r.status == "planning") r.status = "interrupted";
    return r;
}

}  // namespace mg::ws
