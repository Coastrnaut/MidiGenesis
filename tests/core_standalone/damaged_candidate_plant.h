#pragma once
// MG-4186 test helper: plants a kept-candidate event on a branch whose saved record holds `bytes` (a damaged record when
// the bytes are not a readable candidate or name another id). Writes only what the test plants; used by the core check,
// the studio window test and the command-line test.
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::test4186 {

inline bool plantEvent(ws::WorkspaceService& svc, const char* kind, const std::string& branchId, const std::string& id,
                       const std::string* recordBytes) {
    auto tx = svc.store().write();
    if (!tx.ok()) return false;
    Json payload = Json::object();
    payload["schema"] = Json(orch::kCandidateFlowEventSchema);
    payload["id"] = Json(id);
    if (recordBytes) {
        auto put = tx.value()->writeBlobs().put(ws::BlobKind::Candidate, *recordBytes);
        if (!put.ok()) return false;
        payload["record"] = Json(put.value().ref.hash);
    }
    auto eid = ws::processIdGenerator().next<ws::IdKind::Event>();
    if (!eid.ok()) return false;
    if (!tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, branchId, payload.dump(), ws::UtcTime{1}}).ok()) return false;
    return tx.value()->commit().ok();
}

// A kept-candidate event that names a record blob by `hash` without storing it (a record that cannot be fetched).
inline bool plantKeptHash(ws::WorkspaceService& svc, const std::string& branchId, const std::string& id, const std::string& hash) {
    auto tx = svc.store().write();
    if (!tx.ok()) return false;
    Json payload = Json::object();
    payload["schema"] = Json(orch::kCandidateFlowEventSchema);
    payload["id"] = Json(id);
    payload["record"] = Json(hash);
    auto eid = ws::processIdGenerator().next<ws::IdKind::Event>();
    if (!eid.ok()) return false;
    if (!tx.value()->appendEvent(ws::EventRecord{eid.value(), orch::kCandidateKeptEvent, branchId, payload.dump(), ws::UtcTime{1}}).ok())
        return false;
    return tx.value()->commit().ok();
}

inline bool plantKept(ws::WorkspaceService& svc, const std::string& branchId, const std::string& id, const std::string& bytes) {
    return plantEvent(svc, orch::kCandidateKeptEvent, branchId, id, &bytes);
}

// The saved record bytes of a kept candidate (to plant a copy under another id).
inline std::string recordBytes(ws::WorkspaceService& svc, const std::string& blobHash) {
    auto rd = svc.store().read();
    if (!rd.ok()) return {};
    auto b = rd.value()->blobs().get(blobHash, ws::BlobKind::Candidate);
    return b.ok() ? b.value() : std::string();
}

// Ids of every event of the workspace, newest first (to show that reading writes nothing).
inline std::vector<std::string> eventIds(ws::WorkspaceService& svc) {
    std::vector<std::string> out;
    auto rd = svc.store().read();
    if (!rd.ok()) return out;
    auto evs = rd.value()->events(100000);
    if (!evs.ok()) return out;
    for (const auto& e : evs.value()) out.push_back(e.id.str());
    return out;
}

// Id and kind of every event, newest first (the studio window may add events of its own, such as opening the song).
inline std::vector<std::pair<std::string, std::string>> eventsWithKind(ws::WorkspaceService& svc) {
    std::vector<std::pair<std::string, std::string>> out;
    auto rd = svc.store().read();
    if (!rd.ok()) return out;
    auto evs = rd.value()->events(100000);
    if (!evs.ok()) return out;
    for (const auto& e : evs.value()) out.emplace_back(e.id.str(), e.kind);
    return out;
}

}  // namespace mg::test4186
