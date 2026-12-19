# Data model: MG-3718

- **PositionNote**: lane (track name), onset, duration (ticks), pitch, midiId (MG-3676 note id).
- **PositionMatch**: pairs (before index, after index), beforeOnly, afterOnly.
- **Join (mg.occurrences.join/1, match "position")**: schema, match, tolerance_ticks, trace_sha256 = null, before_sha256,
  after_sha256 (sidecar files), before_midi_sha256, after_midi_sha256, counts {matched, changed, removed, added},
  occurrences [{occurrence_id "position:LANE@ONSET/PITCH", kind changed|removed|added, lane, section "bar N",
  logical_before, logical_after, before {onset, duration, pitch} | null, after {…} | null}]. Order: changed (by before
  index), removed, added.
- **Plan hook**: `"hook": {"lead": LANE, "ids": [logical id, ...]}`, non-empty, no other keys, ids unique, all in LANE.
- **Hook gate row**: status pass|fail; detail {source plan|lock|notes, notes N, changed [{lane, bar, onset, pitch, kind
  changed|missing, to_pitch?}]} or the string "hook not measured".
