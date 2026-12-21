# Contract: voice_locations in the all_voice screen report (MG-2633 AC-1)

Present only when mode is all_voice. Tolerance: pitch "exact consecutive intervals, transposition invariant"; rhythm
"ignored"; voices "MG-687 pitch-rank voice lines (top1..top8, bottom1..bottom8) of every pitched track"; min_notes 6;
mismatches 0. Entries ordered by source order, notes (longest first), song track, song voice, reference track,
reference voice; at most 64 (kScreenMaxVoiceLocations), `dropped` counts the rest. Representation entries gain
`located` and, when false, `located_reason` = "whole-piece containment only: no voice run of at least 6 notes was
found for this source". The outcome rule is unchanged.
