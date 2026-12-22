# Research: MG-1419

## R1 Where the findings come from
- Decision: compose album::checkAlbumConstraints (palette violations: track, part, program), analysis::albumMotifMap
  (whole uses per song: track, voice, bar, form, type, semitones) and analysis::albumDuplicates (flagged pairs and spans,
  after bible-motif masking).
- Rationale: AC-2 asks for located findings of existing checks; reusing them keeps one rule each (no new detector).
- Alternatives: a new similarity rule for reprises (rejected: would duplicate MG-746 and risk flagging reprises).

## R2 Reprise rule
- Decision: for each bible motif, the first track (album order) with a whole use states it; every whole use in a later
  track is a reprise finding. Fragmented occurrences are not whole uses (MG-703 definition).
- Rationale: matches "a reprise is left to the author"; the guard already masks these notes, so they never form a
  near-duplicate.

## R3 Rank and ties
- Decision: rank = 1 + compared orders with a strictly lower score; ties = compared orders with an equal score minus one
  for the album order when exhaustive. Both from the existing distribution map, so they depend only on scores.
- Alternatives: a dense rank (rejected: hides how many orders beat the album order).

## R4 Test driver
- Decision: one in-process driver (memory workspace, studio::run) for the G146 ids, like
  tests/cli/studio/album_export/studio_album_export_check.cpp; songs written as MGL texts in the test (synthetic, no
  copied music).
