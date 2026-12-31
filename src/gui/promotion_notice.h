#pragma once
// The places the accept prompt lists when a draft was written over chords that have changed since (MG-1240).
#include <QString>
#include <vector>

#include "midigenesis/workspace/changed_since_draft.h"
#include "midigenesis/workspace/merge_conflicts.h"

namespace mg::gui {

inline constexpr int kMaxNoticeTracks = 5;     // tracks (and changes of the plan) named in the prompt; the rest are counted
inline constexpr int kMaxNoticeBarRanges = 6;  // bar ranges named per track; the rest are counted

// "Bass (bars 3-4, 7); Keys (bar 5); and 2 more tracks". Translatable; empty for no findings.
QString interferencePlacesText(const std::vector<ws::HarmonicInterference>& findings);

// MG-4737: the sentences of ws::changedSinceDraftSentences for the window, one per line, with long lists shortened. Translatable; empty
// when there is nothing to say.
QString changedSinceDraftText(const ws::ChangedSinceDraft& changed);
// The same, set apart below other text ("\n\n" first); empty when there is nothing to say.
QString changedSinceDraftBelow(const ws::ChangedSinceDraft& changed);

}  // namespace mg::gui
