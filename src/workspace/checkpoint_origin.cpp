// Checkpoint origin (MG-2181 AC-2). See include/midigenesis/workspace/checkpoint_origin.h.
#include "midigenesis/workspace/checkpoint_origin.h"

namespace mg::ws {

std::string_view checkpointOriginKindName(CheckpointOriginKind k) {
    switch (k) {
        case CheckpointOriginKind::Verified: return "verified";
        case CheckpointOriginKind::OtherSession: return "other_session";
        case CheckpointOriginKind::MissingSession: return "missing_session";
        case CheckpointOriginKind::Unknown: return "unknown";
    }
    return "unknown";
}

Result<CheckpointOrigin> classifyCheckpointOrigin(StoreReader& reader, const CheckpointRecord& checkpoint,
                                                  const std::optional<SessionId>& resuming) {
    CheckpointOrigin o;
    o.session = checkpoint.session;
    if (!checkpoint.session) {
        o.kind = CheckpointOriginKind::Unknown;
        o.sentence = "These unsaved drafts do not say which session saved them; check them before using them.";
        return o;
    }
    auto rec = reader.session(*checkpoint.session);
    if (!rec.ok()) return rec.error();
    if (!rec.value()) {
        o.kind = CheckpointOriginKind::MissingSession;
        o.sentence = "These unsaved drafts name a session this song no longer has; check them before using them.";
        return o;
    }
    if (resuming && resuming->str() == checkpoint.session->str()) {
        o.kind = CheckpointOriginKind::Verified;
        o.sentence = "These unsaved drafts were saved by this session.";
        return o;
    }
    o.kind = CheckpointOriginKind::OtherSession;
    o.sentence = "These unsaved drafts were saved by another session; check them before using them.";
    return o;
}

}  // namespace mg::ws
