#pragma once
// Checkpoint origin (MG-2181 AC-2). Contract: specs/2181-mg-2181-song-workspace-system-guard-part-1-of-2/contracts/guards.md.
// A checkpoint may record the session that wrote it (WorkspaceService::checkpoint, CheckpointOptions::session). When a
// song is reopened, classifyCheckpointOrigin compares that origin with the session being resumed:
//   verified         the checkpoint was written by the resumed session
//   other_session    it was written by another session of this song (or no session is being resumed)
//   missing_session  it names a session this song does not hold
//   unknown          it records no session
// Only `verified` may be used without showing the sentence to the person; the classification reads only and never
// restores anything. Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

enum class CheckpointOriginKind { Verified, OtherSession, MissingSession, Unknown };
std::string_view checkpointOriginKindName(CheckpointOriginKind k);  // verified | other_session | missing_session | unknown

struct CheckpointOrigin {
    CheckpointOriginKind kind = CheckpointOriginKind::Unknown;
    std::optional<SessionId> session;  // the recorded origin, when any
    std::string sentence;              // one plain sentence, no ids or paths
    bool verified() const { return kind == CheckpointOriginKind::Verified; }
};

// Errors: store read errors (ws.store.*).
Result<CheckpointOrigin> classifyCheckpointOrigin(StoreReader& reader, const CheckpointRecord& checkpoint,
                                                  const std::optional<SessionId>& resuming);

}  // namespace mg::ws
