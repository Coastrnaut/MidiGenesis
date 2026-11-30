# Data model: MG-258

Uses `MetricSpec` / `MetricValue` from MG-257 (family `pitch`, version 1, baseline false, kind descriptor).

| id | raw units | normalized | unknown when | overlap |
|---|---|---|---|---|
| pitch.range_semitones | semitones | min(1, raw/60) | no pitched notes | shared-input: melody.range_usage, pitch.unique_count |
| pitch.class_entropy_weighted | bits | raw/log2 12 | no pitched notes | shared-input: melody.pitch_entropy |
| pitch.class_transition_entropy | bits | raw/log2 12 | no transitions | independent |
| pitch.unique_count | pitches | min(1, raw/48) | no pitched notes | shared-input: pitch.range_semitones |
| pitch.repeated_ratio | share of transitions | raw | no transitions | shared-input: pitch.class_transition_entropy |
| pitch.register_shift_jsd | JS divergence bits | raw | < 2 sections with pitched notes | independent |

Confidence: notes/64 (song scope), transitions/64 (line scope), section pairs/6 (register).

`registerHistogramDistance(a, b) -> optional<double>`: JSD of whole-composition octave-band histograms; nullopt if either has no pitched note with positive duration.

`metric_tool dump <fixture>` JSON: `{fixture, tracks:[{role, notes:[{start,duration,pitch,velocity}]}], sections:[{start_tick,end_tick}], chords:[...], key:{tonic,scale}, metrics:[{id, raw, value, confidence, unknown}]}` (extended metrics only).
