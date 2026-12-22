#pragma once
// MG-2534 (extends MG-489): the parts of a song that a refused model answer must leave exactly as they were, as
// canonical bytes for a before/after comparison: every branch (name, kind, head, archived), the main branch's head, and
// in that head's score every track (stable id, name, lock) with its notes sorted by stable id (pitch, start, duration,
// velocity, lock), the chord and section locks and the region locks. Computed on demand, never stored. Qt-free.
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

// The score part alone (tracks, notes, chord and section locks, region locks), canonical compact JSON.
std::string scoreFingerprint(const Composition& c);
// Branch list plus the main head's score fingerprint. Errors: those of WorkspaceService::branches() and snapshot().
Result<std::string> songFingerprint(WorkspaceService& service);

}  // namespace mg::ws
