#pragma once
// MG-871: the request-journal entry of a key rollover. One workspace event `provider.key_rollover` (no subject) per
// rollover record, in the same event log as the MG-340 request journal; payload = the record JSON (labels, reason,
// spent per key, UTC time). Never key text: the record holds labels only. Qt-free.
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

// One write transaction, one event, committed. Errors: the store's.
Status appendKeyRolloverEvent(WorkspaceStore& store, IdGenerator& ids, const ai::RolloverRecord& record, UtcTime at);

// Every provider.key_rollover event of the store, oldest first.
Result<std::vector<EventRecord>> keyRolloverEvents(WorkspaceStore& store);

}  // namespace mg::ws
