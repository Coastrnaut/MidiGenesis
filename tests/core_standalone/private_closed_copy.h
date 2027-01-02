#pragma once
// MG-4303 FR-012: a restored copy that nobody compared with its original yet. Its restore event says so (private_present.h), and nothing
// of it may reach an AI. This puts the song of a test into that state.
#include <optional>
#include <string>

#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"

namespace private_canary {

inline constexpr const char* kClosedCopyWords = "this song was restored from a copy";  // of the sentence the person reads

inline bool closeAsRestoredCopy(mg::ws::WorkspaceStore& store, const std::string& payload = R"({"actor":"system","privateMarksOpen":true})") {
    auto id = mg::ws::processIdGenerator().next<mg::ws::IdKind::Event>();
    auto tx = store.write();
    if (!id.ok() || !tx.ok()) return false;
    auto info = tx.value()->workspace();
    if (!info.ok() || !info.value()) return false;
    const mg::ws::EventRecord event{id.value(), mg::ws::kWorkspaceRestoredEvent, info.value()->id.str(), payload, mg::ws::utcNow()};
    return tx.value()->appendEvent(event).ok() && tx.value()->commit().ok();
}

}  // namespace private_canary
