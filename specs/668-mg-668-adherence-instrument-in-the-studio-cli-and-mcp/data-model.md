# Data model: MG-668

## AdherenceTargets (normalised brief or plan declarations)
- source: `brief_targets` | `brief` | `plan`
- tempo (BPM, optional), metre (num/den, optional), key (tonic pc + scale, optional)
- lengthBars (optional) or lengthSeconds (optional, brief/1 only)
- sections: ordered list of {label, bars} (optional)
- statedInText: per field, sidecar only
Validation: tempo 20..400, metre denominators 1/2/4/8/16/32, key parsable, bars >= 1; otherwise `adherence.brief.value`.

## FieldVerdict
{field, given, requested, actual, pass (bool|null), margin (number|null), unit, tolerance, stated_in_text?, detail?}
- `given: false` -> pass null, margin null, not counted.
- sections: `detail` = per-section {index, requested_label, actual_label, requested_bars, actual_bars, pass}.
- chords: `detail` = first up to 16 mismatches {bar, requested, actual}.

## KeyEvidence
- realised_key: {evidence: notes_only, key, confidence, rule: tonic_and_mode | pitch_class_set}
- shipped: {evidence: notes_and_final_chord, key, confidence, label: shipped}
- declared: the score's declared key string, informational, no verdict.

## TrackChordFit
{track, role, notes, chord_tone_time, strong_beat_chord_tones|null, in_scale_time, pass|null, margin|null, reason?}

## Report (`midigenesis.adherence_instrument/1`)
{schema, interpretation, outcome, failed_fields[], plan_vs_brief?, score_vs_plan, realised_key, shipped, declared_key,
 chord_fit {threshold, threshold_status, tracks[]}, note}
