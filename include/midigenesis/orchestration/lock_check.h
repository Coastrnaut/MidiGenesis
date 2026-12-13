#pragma once
// The lock check before saving (MG-3558). Contract: specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md.
// Every command that changes a song calls this once, after its change and before it writes its first file or stores a
// candidate. The rule is orch::lockViolations (state.h); this function adds that a region lock itself must not be lost,
// and says in plain words which track, which bars and which lock. Part of mg_core: no Qt, no files, no network.
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

// Ok when `after` keeps everything that is locked in `before`; otherwise the code "locks.refused" and the text of the
// contract. Not compared: tempo, metre, key, and the settings of a track that is not locked itself.
Status checkLocksBeforeSaving(const Composition& before, const Composition& after);

}  // namespace mg::orch
