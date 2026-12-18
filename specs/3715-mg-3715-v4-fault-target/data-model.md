# Data model: MG-3715

The CHART follows the frozen definition "CHART v2" (sha256
`83210b00df0e9850e4e87448294e5535be8675d756a22f6fb9a64b70a57bf515` with amendment 3; amendment 1 at `541ce0f6...`,
sections 1-6 unchanged from `eb471d31...`; outside the repository). The values below are
synthetic examples, not the definition's term table or any dataset number.

## CHART rules `mg.target.chart/1` (one file per genre)

```json
{"schema": "mg.target.chart/1", "id": "chart-synthetic-a", "version": "1", "genre": "synth-a",
 "aliases": {"funk": "synth-a"}, "provenance": "synthetic ...",
 "definition_sha256": "83210b00...",
 "threshold": 0.9,
 "terms": [
   {"metric": "melody.pitch_entropy", "side": "lower", "family": "hook_development", "role": "graded",
    "p5": 0.1, "p25": 0.2, "p75": 0.4, "p95": 0.5, "stands_for": ["melody.contour_variety"]},
   {"metric": "rhythm.syncopation", "side": "upper", "family": "groove_lock", "role": "gate", "p5": 0.0, "p95": 0.6}],
 "gate": {"register_semitones": 5, "note_count_share": 0.15, "note_count_slack": 1, "onset_tolerance_quarters": 0.125},
 "lanes": [{"name": "08 Electric bass, finger and slap", "class": "bass", "role": "bass", "program": 33}],
 "programs": [{"from": 56, "to": 71, "class": "horn"}],
 "fault_families": {
   "clash":       {"classes": ["comping", "horn"], "pc_distances": [1, 11], "max_semitones": 12,
                   "min_sixteenths": 1, "dominant_exempt": [1, 3, 9]},
   "wrong_chord": {"classes": ["bass", "sustained"], "beats": [0, 2], "min_sixteenths": 4,
                   "onset_tolerance_sixteenths": 0.5, "approach_eighths": 1, "modal_b3_exempt": true},
   "clutter":     {"classes": ["comping"], "min_lanes": 3, "min_beats": 2},
   "stab":        {"max_sixteenths": 2},
   "range":       {},
   "parse":       {}}}
```

Validation (`target.rules.invalid`): schema; non-empty id, version and genre; aliases map to the file's own genre;
`definition_sha256`, when present, names the frozen definition (83210b00..., 541ce0f6... or the base text eb471d31...); threshold in [0, 1]; 1..64 terms, at least one
graded; metric unique across terms and `stands_for` members; no metric naming velocity or loudness; family one of
`hook_development`, `form_contrast`, `arrangement_texture`, `voice_leading_harmony`, `groove_lock`, `energy_arc`; role
`graded` (p5 ≤ p25 ≤ p75 ≤ p95, p5 < p75 lower or p25 < p95 upper) or `gate` (p5 ≤ p95 only) or `removed` (percentiles optional, listed in `removed_terms`, never scored or gated); gate values ≥ 0,
shares ≤ 1; fault family names and keys from the list above; unknown keys refused. A fault family absent from
`fault_families` is not configured (count null, its reason not_measured).

Lane classes: drums, bass, comping, sustained, horn, lead, other. Track classification: exact `lanes[].name`, then
`programs[]` by the track's program (not on channel 10), then channel 10 → drums, else other. Range lookup uses the lane
entry's role and program; tracks without an entry use their own role and program when the role is not Other.

## Plan `mg.target.plan/1` (optional)

`{"schema": "mg.target.plan/1", "stab_lanes": ["17 Trumpet"], "modal_sections": [2, "Bridge"]}` (section numbers from
1 or section names).

## Fault

`{family, bar (from 1; 0 = song level), lanes [sorted track names], detail}`.

## Report `mg.target.check/1`

```text
{schema, verdict PASS|FAIL, threshold,
 rules {id, version, genre, genre_source option|chart|rules, sha256, provenance, definition_sha256},
 inputs {v1: {kind, sha256}, v4: {...}, plan, hook_check (sha256 or null)},
 v1: SONG, v4: SONG}
SONG = {chart, graded, gate_value 0|1, reasons [names], families_scored,
        families [{family, graded_terms, known_terms, status scored|unknown|dropped, score|null}],
        terms [{metric, family, side, role, value|null, unknown, raw_score, score, gap (graded) | outside, beyond (gate: distance past the band, 0 inside),
                stands_for?}],
        gate [{reason, code chart.gate.<reason>, status pass|fail|not_measured|reported, detail}],
        removed_terms [metric ids],
        faults {counts {family: n|null}, list [...]}}
```

v1's own CHART uses only the song-level reasons (range, parse); its gate terms outside their band are `reported`.
v4's `gate_term` is parent-relative (inside in v1 → must stay inside; outside → its `beyond` may not grow). `target score` prints `mg.target.score/1`:
{schema, rules, threshold, input, song: SONG, verdict}.
