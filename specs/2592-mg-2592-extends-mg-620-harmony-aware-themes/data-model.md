# Data model: MG-2592

- Track row additions (chord_fit.tracks[*]): chord_beat_chord_tones (6 decimals | null), chord_beat_changes (int >= 0),
  chord_beat_reason (null | "no note at any chord change" | "no chord map").
- chord_fit.sections[*]: section (label), first_bar, last_bar (1-based), key ("E major"), key_source (declared | key_change
  | estimated | local_estimate | ""), tracks [{track, in_scale_time (6 decimals | null)}].
- FollowMode: snap | transpose | relative (JSON `mode` value "relative"; MGL word RELATIVE after an explicit harmony name).
- Role note (internal): role in {root, third, fifth, seventh} with octave, or step {scale_steps | semitones} after the
  preceding role.
