#pragma once
// What the person is told when a prepared part no longer fits the song it was prepared on. Pure, Qt-free; no service
// access and nothing stored: the refusal itself stays with the workspace service (ws.service.stale).
// - MG-1623: which chords and keys changed in the bars of the part, as one warning sentence over the MG-1238 context rules.
//   Contract: specs/1623-mg-1623-song-workspace-musician-guard-part-5/contracts/stale-edit.md.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/workspace/stale_proposal.h"

namespace mg::ws {

// Ticks from the start of the first to the end of the last note that only one of the two songs has (compared per track id
// by start, duration, pitch, velocity and articulation); nullopt when no note differs.
std::optional<std::pair<Tick, Tick>> changedRange(const Composition& base, const Composition& prepared);

// The chords and key findings of contextFindings() in the bars of [begin, end); other kinds are not reported.
std::vector<ContextFinding> harmonyFindings(const Composition& base, const Composition& head, Tick begin, Tick end);

// "The harmony under this part changed after it was prepared: chords bars 5-6; key bars 5-8."; "" without a finding.
std::string harmonyWarning(const Composition& base, const Composition& head, Tick begin, Tick end);
// The same for the bars `prepared` changes; "" when it changes no note.
std::string harmonyWarning(const Composition& base, const Composition& head, const Composition& prepared);

}  // namespace mg::ws
