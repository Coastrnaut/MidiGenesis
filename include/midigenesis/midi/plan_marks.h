// MG-2723 (extends MG-830): plan marks, the plan fields a MIDI file cannot hold as "mg:" text events, so a later import gets
// them back. Opt-in on export; a file without them is read exactly as before. Qt-free.
//   "mg:section {...}"     first track, at the section's start: {"bars","energy","label","tension","type"}
//   "mg:motif {...}"       first track, tick 0: {"degrees","durations","id","provenance"}
//   "mg:motif_note {...}"  part track, at the note's start: {"motif","pitch"}
// A mark that cannot be used is left out with the warning import.plan_mark_ignored (one per mark).
#pragma once

#include "midigenesis/midi/smf.h"

namespace mg::midi {

// `f` is compositionToSmf(c): track 0 is the conductor track, track i + 1 is c.tracks[i].
void addPlanMarks(const Composition& c, SmfFile& f);

// True for an mg:section, mg:motif or mg:motif_note text event.
bool isPlanMark(const RawEvent& e);

// Reads every plan mark of `f` into c (sections by start bar, motifs, the motif ids of notes). Needs report.sourceTracks,
// so it runs after the parts are made.
void readPlanMarks(const SmfFile& f, Composition& c, ImportReport& report);

}  // namespace mg::midi
