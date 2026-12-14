#pragma once
// The lock check before saving (MG-3558). Contract: specs/3558-mg-3558-locks-checked-before-saving/contracts/lock-refusal.md.
// Every command that changes a song calls this once, after its change and before it writes its first file or stores a
// candidate. The rule is orch::lockViolations (state.h); this function adds that a region lock itself must not be lost and
// that locked bars are heard as before: the same controller values, bend and program in force when they begin, and the same
// tempo, metre and key. It says in plain words which track, which bars and
// which lock. Part of mg_core: no Qt, no files, no network.
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::orch {

enum class ControllerSource { Song, PlanOnly };  // PlanOnly: compiling a plan, which keeps no controllers of the song

// Ok when `after` keeps everything that is locked in `before`; otherwise the code "locks.refused" and the text of the
// contract. Not compared: the settings of a track that is not locked itself, and tempo, metre and key outside locked bars,
// also when a track or a single note is locked there.
Status checkLocksBeforeSaving(const Composition& before, const Composition& after, ControllerSource controllers = ControllerSource::Song);

// The second half of the rule alone, for the song workspace (MG-3561, contracts/workspace-lock-refusal.md): ok when the bars of
// the locked sections and region locks of `before` are heard in `after` as before. Asked after orch::lockViolations, and
// not for undo, redo and restore, which go back to a state the person already had.
Status checkHeardAsBefore(const Composition& before, const Composition& after, ControllerSource controllers = ControllerSource::Song);
// The same answer as keys of lockViolations ("section:L", "region:ID"), each once, for places that collect keys.
std::vector<std::string> heardOtherwiseKeys(const Composition& before, const Composition& after);
// For a merge: would the settings and controllers of `incoming` (not its notes), put on the track with its id in `current`,
// change the controllers in locked bars or let these be heard differently?
bool trackHeardOtherwise(const Composition& current, const Track& incoming);

}  // namespace mg::orch
