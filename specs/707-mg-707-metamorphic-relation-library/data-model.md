# Data model: Metamorphic relation library

- **ExpectationKind**: `invariant | equivariant | known-change | undeclared`.
- **ComponentClass** (15): `pitch_absolute, pitch_relative, key, spelling, onset_ticks, metre_position, bar_relative,
  duration_ticks, seconds, tempo, per_track, channel, section_local, song_recurrence, drums`.
- **Expectation**: `{ componentClass, kind, map }` (map: text such as "+k", "x 1/s", "permuted by p"; direction for
  known-change).
- **RelationInfo**: `{ name, form (composition | mgl | both), parameterRange (text), hasInverse, footprint
  (set of ScoreComponent), expectations (one per ComponentClass; time_shift carries a bars set and a ticks set) }`.
  Validation: names unique; every class present exactly once per set.
- **ScoreComponent** (footprint unit, 17): `pitched_note_pitch, drum_note_pitch, note_timing, note_attributes,
  controls, track_meta, track_channel, track_order, chord_pitch, chord_symbol, chord_timing, key, key_timing,
  tempo_map, meter_map, sections, song_meta`.
- **CaseOutcome**: `applied | identity | inapplicable`; **CaseResult<T>**: `{ outcome, reason (code, empty unless
  inapplicable), value (T, the input when inapplicable), changed (count of changed items) }`.
- **Violation**: `{ component (ScoreComponent or MGL area), message }`; `checkDeclared` returns a list (empty = pass).
- State: none. All functions are pure and deterministic.
