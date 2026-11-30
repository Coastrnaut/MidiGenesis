# Data Model: MG-190

- **Passage context** (MG-187 module subset): `meter` {numerator 1..32, denominator 1|2|4|8|16|32}, `bpm` 20..400,
  `start_bar` 1..1000, `bars` 1..64; `seed` 0..2^53-1 where randomness is used. Groove feels also take `key`, `chords`, `low`,
  `high` (feel library needs a register of >= 24 semitones and >= 2 bars).
- **Rhythm result**: `notes` (<= 3000) {`start`, `duration`, `end`, `bar`, `tick_in_bar`, `pitch`, `velocity`}, `passage`
  {`meter` {numerator, denominator}, `start_tick`, `end_tick`, `bars`, `ticks_per_bar`}, `preservation` {`meter_unchanged`,
  `span_ticks`, `notes_in`, `notes_out`, `dropped`, `shortened`, `added`, `max_onset_shift`, `bar_changes`}, `provenance`
  {`tool`, `tool_version`, `seed`, `context`, `params`}.
- **rhythm.drums**: `style` enum (live drum styles), `energy` 0..1 (0.7), `ghost_notes` 0..1 (0.2), `fill_at_end` (true).
- **rhythm.groove**: `notes` 1..1024 {`start`, `duration`, `pitch`, `velocity`}, `template` enum | `feel` enum, `amount` 0..1 (1).
- **rhythm.accent**: `notes` 1..1024, `pattern` metric|backbeat|euclidean, `pulses` 1..32 (3), `steps` 1..32 (8), `rotation`
  0..31 (0), `strong`/`medium`/`weak` 1..127 (112/92/68), `amount` 0..1 (1).
- **rhythm.polyrhythm**: `ratios` 2..4 × 1..16, `cycle_bars` 1..4 (1), `pitches` (same length as ratios) 0..127, `gate` 0.05..1
  (0.5); result + `layers` [{`ratio`, `pitch`, `onsets_per_cycle`, `interval_ticks`}].
- **rhythm.fill**: `window_beats` 1..16 (4); result + `window` {`start_tick`, `end_tick`}.
- **rhythm.apply**: `session_id`, `project_id`, `candidate_id`?, `base_revision`, `track` 1..64, `strategy` enum (Drums/Percussion
  strategies), `seed`, `section` | `from_bar`+`to_bar`; result candidate ids, revisions, `notes_added|removed|modified`,
  `preservation` {`meters_unchanged`, `sections_unchanged`, `bars_before`, `bars_after`}, provenance.
