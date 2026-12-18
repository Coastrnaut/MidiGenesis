# Data model: MG-3671

`post.json` `extras`: {midi_sha256, unisons {code factory.unisons, rows [{section, at, lane, offset_ms, matched}], matched,
expected, paired_by_nearest, summary}, answers {code factory.answers, rows [{lane, start_bar, end_bar, source}]},
bend_reset {code factory.bend_reset, verdict pass|hold, notes, bends, late_reset, left_bent, on_purpose, examples [{track,
tick, semitones, set_before, reset_after, kind}]}}. A bend hold adds reason `factory.bend_reset`.
