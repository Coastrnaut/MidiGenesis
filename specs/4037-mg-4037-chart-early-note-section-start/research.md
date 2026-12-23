# Research: MG-4037

- Decision: keep the push in ticks on each placed note (`early`), set only from the pattern's own `late` when the
  builder applies late (funk or CHART 3, not the grid view). Rationale: FR-004 needs to tell an own-late push from any
  other outside note; the sounding time alone cannot. Alternatives: re-deriving from the pattern at the bar lookup (the
  derived and mute copies lose the link), widening the bar lookup by 50% of a sixteenth for every note (would accept
  notes outside for other reasons, against FR-004).
- Decision: the bar is 1 only for a note before the section's first tick. A note pushed across a later bar line inside
  the section keeps today's bar (the previous bar of the same section). Rationale: FR-005 byte identity; that path never
  raised.
- Decision: derived lanes and mutes test an early note by its written time, but only when it lies before the section's
  first tick. Rationale: without it a LAYER would drop the copy (its window starts at the section) and a mute from bar 1
  would miss it; restricting to the new case keeps today's charts identical.
- Decision: derived copies inherit `early`, less a positive `later` shift; a negative `later` keeps the parent's
  `early`, so a copy moved further ahead is refused. Rationale: clarification 1.
- Decision: the first-section clamp reuses the note writer's `max(0, ...)`, and the remark is a song-level note
  `chart.note.early_start`, once per section and lane. Rationale: FR-003; notes never change exit codes.
- Decision: overlap with a same-pitch note of the previous section is left to the SMF writer's same-pitch trim (it ends
  the earlier note at the next start and leaves out notes under 5 ticks). Rationale: humanised (`loose`) notes already
  cross section starts this way; FR-006.
- Reproduction (read only): the replies of the two lost songs were not copied; the synthetic chart in the tests has the
  same shape (late=-20 on a section's first step) and gave the same refusal with the binary of main 9a930de72b.
- Byte identity: the before table was written by the binary of main 9a930de72b (chart code identical to b3181c9ca6's
  build in slot 6): 240 exports, 136 written, 104 refused for the other dialect; none of them refused with "outside its
  bars".

## Planted faults (T010)

- F1: the early note counted into the previous section (bar lookup by sounding time into the previous section's table).
- F2: every outside note accepted as bar 1 (the own-late test removed).
- F3: the first-section remark left out.

Results (2026-12-22, slot 6, build of 3082541495): F1 failed `later` (section rows 3/3 against 2/4, one-note rows) and
`first` (remark, section count); F2 failed `outside` (both layer cases accepted); F3 failed `first` (no remark). Each was
reverted with git checkout and the clean build passed chart.early_note again.

Lost songs (read only, outputs kept outside the repository): the three finished funk songs Music named (2066, 1012 and
508) were refused by the binary of 9a930de72b and build with this change; the two whose first section opens with a
pushed note give the `chart.note.early_start` remark.
