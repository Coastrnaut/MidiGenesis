#pragma once
// MG-5023: a checkpoint as an earlier version stored it: the draft bytes go into the song unchanged. WorkspaceService::checkpoint
// takes a key out of them, so a test of an old song can't use it.
#include <string>
#include <string_view>

#include "midigenesis/workspace/service.h"

namespace mgtest {

inline mg::Status storeRawDraft(mg::ws::WorkspaceService& song, std::string_view branch, std::string_view draft) {
    auto last = song.checkpoint(branch, mg::ws::CheckpointReason::Timer, std::nullopt, mg::ws::Actor::user());  // for its ids and time
    if (!last.ok()) return last.error();
    auto id = mg::ws::processIdGenerator().next<mg::ws::IdKind::Checkpoint>();
    if (!id.ok()) return id.error();
    auto tx = song.store().write();
    if (!tx.ok()) return tx.error();
    auto put = tx.value()->writeBlobs().put(mg::ws::BlobKind::Draft, draft);
    if (!put.ok()) return put.error();
    mg::ws::CheckpointRecord rec = last.value();
    rec.id = id.value();
    rec.draftHash = put->ref.hash;
    rec.createdAt.ms += 1;
    if (auto s = tx.value()->insertCheckpoint(rec); !s.ok()) return s;
    return tx.value()->commit();
}

}  // namespace mgtest
