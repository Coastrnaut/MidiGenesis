// Candidate annotations (MG-503). See include/midigenesis/orchestration/candidate_annotations.h.
#include "midigenesis/orchestration/candidate_annotations.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool hasKeyShape(std::string_view s) {
    for (std::size_t i = 0; i + 3 <= s.size(); ++i) {
        if (i > 0) {
            const unsigned char p = static_cast<unsigned char>(s[i - 1]);
            if (std::isalnum(p) || p == '-' || p == '_') continue;
        }
        if (std::tolower(static_cast<unsigned char>(s[i])) != 's' || std::tolower(static_cast<unsigned char>(s[i + 1])) != 'k' || s[i + 2] != '-')
            continue;
        std::size_t n = 0;
        for (std::size_t j = i + 3; j < s.size(); ++j) {
            const unsigned char c = static_cast<unsigned char>(s[j]);
            if (std::isalnum(c) || c == '-' || c == '_') ++n;
            else break;
        }
        if (n >= 8) return true;
    }
    return false;
}

Json contentJson(const AnnotationContent& c) {
    Json j = Json::object();
    j["schema"] = Json(kAnnotationSchema);
    j["note"] = Json(c.note);
    j["favorite"] = Json(c.favorite);
    Json tags = Json::array();
    for (const auto& t : c.tags) tags.push(Json(t));
    j["tags"] = std::move(tags);
    return j;
}

Result<AnnotationContent> contentFromJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != kAnnotationSchema || !j["note"].isString() || !j["favorite"].isBool() || !j["tags"].isArray())
        return fail("orch.annotation.record", "a stored annotation is not readable");
    AnnotationContent c;
    c.note = j["note"].asString();
    c.favorite = j["favorite"].asBool();
    for (const auto& t : j["tags"].asArray()) {
        if (!t.isString()) return fail("orch.annotation.record", "a stored annotation tag is not text");
        c.tags.push_back(t.asString());
    }
    return c;
}

// Every annotation event (oldest first), optionally only of one candidate; blobs verified.
Result<std::vector<CandidateAnnotation>> readAll(ws::StoreReader& rd, const std::optional<std::string>& candidate,
                                                 const std::optional<std::string>& taskSubject) {
    auto evs = rd.events(kMaxCandidateEventsScanned);
    if (!evs.ok()) return evs.error();
    std::vector<CandidateAnnotation> out;
    const auto& list = evs.value();
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (it->kind != kAnnotationEvent) continue;
        if (taskSubject && it->subject.value_or("") != *taskSubject) continue;
        auto p = Json::parse(it->payload);
        if (!p.ok() || !p->isObject()) return fail("orch.annotation.record", "an annotation record is unreadable");
        const std::string cand = p.value()["candidate"].asString();
        if (candidate && cand != *candidate) continue;
        const std::string hash = p.value()["annotation"].asString();
        auto bytes = rd.blobs().get(hash, ws::BlobKind::Brief);
        if (!bytes.ok()) return fail("orch.annotation.record", "an annotation's text is missing or damaged: " + bytes.error().message);
        if (ws::contentHash(ws::BlobKind::Brief, bytes.value()) != hash) return fail("orch.annotation.record", "an annotation's text does not match its hash");
        auto j = Json::parse(bytes.value());
        if (!j.ok()) return fail("orch.annotation.record", "an annotation's text is not JSON");
        auto content = contentFromJson(j.value());
        if (!content.ok()) return content.error();
        auto task = ws::TaskId::parse(it->subject.value_or(""));
        if (!task.ok()) return fail("orch.annotation.record", "an annotation names no task");
        CandidateAnnotation a;
        a.candidate = cand;
        a.task = task.value();
        a.content = std::move(content).take();
        a.version = static_cast<int>(p.value()["version"].asInt(0));
        a.at = it->createdAt;
        a.event = it->id.str();
        a.hash = hash;
        out.push_back(std::move(a));
    }
    return out;
}

Result<std::vector<CandidateAnnotation>> latestOfTask(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto cands = listCandidates(song, task);
    if (!cands.ok()) return cands.error();
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto all = readAll(*rd.value(), std::nullopt, task.str());
    if (!all.ok()) return all.error();
    std::vector<CandidateAnnotation> out;
    for (const auto& c : cands.value()) {
        const CandidateAnnotation* last = nullptr;
        for (const auto& a : all.value())
            if (a.candidate == c.recordHash) last = &a;
        if (last && !last->content.empty()) out.push_back(*last);
    }
    return out;
}

}  // namespace

Status validatePersonText(std::string_view text, std::size_t maxBytes, bool allowLines, const std::string& code) {
    if (text.size() > maxBytes) return Status::fail(code, "the text is longer than " + std::to_string(maxBytes) + " bytes");
    for (char ch : text) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c < 0x20 || c == 0x7f) {
            if (allowLines && (c == '\t' || c == '\n' || c == '\r')) continue;
            return Status::fail(code, "the text contains a control character");
        }
    }
    if (hasKeyShape(text)) return Status::fail(code, "the text contains something that looks like an access key; remove it");
    return okStatus();
}

Result<AnnotationContent> normalizeAnnotation(const AnnotationContent& content) {
    if (auto s = validatePersonText(content.note, kMaxAnnotationNoteBytes, true, "orch.annotation.note"); !s.ok()) return s.error();
    AnnotationContent out;
    out.note = content.note;
    out.favorite = content.favorite;
    std::set<std::string> tags;
    for (const auto& raw : content.tags) {
        std::size_t b = 0, e = raw.size();
        while (b < e && std::isspace(static_cast<unsigned char>(raw[b]))) ++b;
        while (e > b && std::isspace(static_cast<unsigned char>(raw[e - 1]))) --e;
        std::string t = raw.substr(b, e - b);
        if (t.empty() || t.size() > kMaxAnnotationTagChars)
            return fail("orch.annotation.tag", "a tag must have 1 to " + std::to_string(kMaxAnnotationTagChars) + " characters");
        for (auto& ch : t) {
            const unsigned char c = static_cast<unsigned char>(ch);
            if (!(std::isalnum(c) || c == ' ' || c == '-' || c == '_') || c >= 0x80)
                return fail("orch.annotation.tag", "tag '" + t + "' may contain only letters, digits, spaces, '-' and '_'");
            ch = static_cast<char>(std::tolower(c));
        }
        tags.insert(t);
    }
    if (tags.size() > kMaxAnnotationTags) return fail("orch.annotation.tags", "at most " + std::to_string(kMaxAnnotationTags) + " tags");
    out.tags.assign(tags.begin(), tags.end());
    return out;
}

Result<CandidateAnnotation> saveCandidateAnnotation(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view candidateRecordHash,
                                                    const AnnotationContent& content, const TaskActor& actor, ws::UtcTime at) {
    if (actor.kind != TaskActorKind::User) return fail("orch.annotation.not_permitted", "only the person annotates candidates");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; the annotation was not saved");
    auto norm = normalizeAnnotation(content);
    if (!norm.ok()) return norm.error();
    auto cand = loadCandidate(song, candidateRecordHash);
    if (!cand.ok()) return cand.error();
    auto history = annotationHistory(song, candidateRecordHash);
    if (!history.ok()) return history.error();
    if (!history.value().empty() && history.value().back().content == norm.value()) {
        auto same = history.value().back();
        same.created = false;
        return same;
    }
    if (history.value().empty() && norm.value().empty()) return fail("orch.annotation.noop", "there is no annotation to clear");
    const std::string bytes = contentJson(norm.value()).dump();
    const std::string hash = ws::contentHash(ws::BlobKind::Brief, bytes);
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    const int version = static_cast<int>(history.value().size()) + 1;
    Json p = Json::object();
    p["schema"] = Json(kAnnotationEventSchema);
    p["candidate"] = Json(std::string(candidateRecordHash));
    p["annotation"] = Json(hash);
    p["version"] = Json(version);
    p["actor"] = Json("user");
    const ws::TaskId task = cand.value().record.task;
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    if (auto put = tx.value()->writeBlobs().put(ws::BlobKind::Brief, bytes); !put.ok()) return put.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kAnnotationEvent, task.str(), p.dump(), at}); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    CandidateAnnotation a;
    a.candidate = std::string(candidateRecordHash);
    a.task = task;
    a.content = std::move(norm).take();
    a.version = version;
    a.at = at;
    a.event = eid.value().str();
    a.hash = hash;
    a.created = true;
    return a;
}

Result<CandidateAnnotation> clearCandidateAnnotation(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view candidateRecordHash,
                                                     const TaskActor& actor, ws::UtcTime at) {
    return saveCandidateAnnotation(song, ids, candidateRecordHash, AnnotationContent{}, actor, at);
}

Result<std::optional<CandidateAnnotation>> candidateAnnotation(ws::WorkspaceService& song, std::string_view candidateRecordHash) {
    auto h = annotationHistory(song, candidateRecordHash);
    if (!h.ok()) return h.error();
    if (h.value().empty()) return std::optional<CandidateAnnotation>{};
    return std::optional<CandidateAnnotation>{h.value().back()};
}

Result<std::vector<CandidateAnnotation>> annotationHistory(ws::WorkspaceService& song, std::string_view candidateRecordHash) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    return readAll(*rd.value(), std::string(candidateRecordHash), std::nullopt);
}

Result<std::vector<CandidateAnnotation>> taskAnnotations(ws::WorkspaceService& song, const ws::TaskId& task) { return latestOfTask(song, task); }

Result<std::vector<std::string>> candidatesWithTag(ws::WorkspaceService& song, const ws::TaskId& task, std::string_view tag) {
    AnnotationContent probe;
    probe.tags = {std::string(tag)};
    auto norm = normalizeAnnotation(probe);
    if (!norm.ok()) return norm.error();
    auto all = latestOfTask(song, task);
    if (!all.ok()) return all.error();
    std::vector<std::string> out;
    for (const auto& a : all.value())
        if (std::find(a.content.tags.begin(), a.content.tags.end(), norm.value().tags.front()) != a.content.tags.end()) out.push_back(a.candidate);
    return out;
}

Result<std::vector<std::string>> favoriteCandidates(ws::WorkspaceService& song, const ws::TaskId& task) {
    auto all = latestOfTask(song, task);
    if (!all.ok()) return all.error();
    std::vector<std::string> out;
    for (const auto& a : all.value())
        if (a.content.favorite) out.push_back(a.candidate);
    return out;
}

}  // namespace mg::orch
