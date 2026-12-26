# Data model: MG-3004 (in memory and JSON only)

- **Occurrence fields** (added to every motif place and to relatives):
  `first_bar`, `last_bar` (1-based; bar of the first note's start and bar of the last note's end tick - 1),
  `loop_bars` ("first_bar-last_bar"), `section` (label of the section holding the first note, null without sections),
  `pickup` (bool), `downbeat_bar` (1-based, only when `pickup`).
- **Relative**: occurrence fields plus `kind` ("transposed" | "rhythm_changed"), `semitones` (transposed only, non-zero),
  `changed_onsets`, `changed_lengths` (rhythm_changed only, counts out of the figure's notes), `start`, `position`, `end`, `note_ids`.
- **Motif** (added): `relatives` (at most 64, by start), `relatives_truncated` (bool), `static` (bool).
- **Ostinato** (added): `static`, `first_bar`, `last_bar`, `loop_bars`.
- **Chosen motif** (`chosen`, present only when `start` is given): `track`, `start` ("BAR:BEAT" as given), `notes`, `pitches`,
  `static`, `places` (literal occurrences, the chosen one first, may be 1), `relatives`, `relatives_truncated`.
- **Validation**: `start` needs `track` (else studio.usage.params); `start` must be "BAR:BEAT" with BAR >= 1 and BEAT >= 1 in halves
  (else studio.usage.params); no note of the part's melody line starts at that tick → studio.usage.start; `start_notes` outside 4..8
  → studio.usage.params; more than the notes left → studio.usage.start with the count available. Default `start_notes` when absent: 4.
