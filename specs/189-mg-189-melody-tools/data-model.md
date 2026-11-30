# Data Model: MG-189

- **Context** (MG-187 module, no role argument): `key`, `meter`, `bpm`, `start_bar` 1..1000, `bars` 1..64, `chords`, `low`,
  `high` (default 60..91), `seed` 0..2^53-1 (required for random tools).
- **Melody result**: `notes` (<= 3000) {`start`, `duration`, `end`, `bar`, `tick_in_bar`, `pitch`, `velocity`}, `span`
  {`start_tick`, `end_tick`, `low`, `high`}, `adjustments` {`shortened`, `folded`, `dropped`}, `provenance` {`tool`, `seed`,
  `tonic_pitch`?, `context`, parameters}.
- **melody.motif**: `length` 2..16 (default 4); result + `motif` {`degrees`, `durations`, `pitch_names`, `rhythm`}.
- **melody.phrase**: `type` enum call_response|antecedent_consequent|question_answer, `length` 2..16, `bars_each` 1..8 (the span
  is 2 × `bars_each` bars); result + `first_generated`, `first_end_degree`, `second_end_degree`.
- **melody.constrained**: `notes_per_beat` 1..4 (default 1), `max_leap` 1..12 (default 7), `end_pitch_class` name (default the
  tonic), `chord_tones_on_strong_beats` (default true), `beam_width` 1..256 (default 32).
- **melody.vary**: `notes` 1..512 {`start` 0..10^9, `duration` 1..10^9, `pitch` 0..127, `velocity` 1..127}, amounts
  `ornament|passing|neighbor|syncopation|octave` 0..1.
- **melody.counterpoint**: `cantus` 2..64 integers 0..127 (counterpoint written above), `strict` boolean, `low`/`high`; result + `counter`
  (pitches), `cantus_notes`, `violations` [{`index`, `rule`}].
- **melody.apply_motif**: `session_id`, `project_id`, `candidate_id`?, `base_revision`, `theme` 1..64, `motif` 1..64 strings
  (pitch name or `r`), `rhythm` 1..64 duration strings; result candidate + `notes_added|removed|modified` + provenance.
