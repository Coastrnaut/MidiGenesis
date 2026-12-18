# Data model: MG-3715

## CHART rules `mg.target.chart/1`

```json
{"schema": "mg.target.chart/1", "id": "chart-synthetic-funk", "version": "1", "genre": "funk", "provenance": "synthetic ...",
 "excluded": [{"metric": "rhythm.syncopation", "reason": "genre character"}],
 "threshold": 0.9,
 "terms": [{"metric": "melody.pitch_entropy", "side": "lower", "p5": 0.1, "p25": 0.2, "p75": 0.4, "p95": 0.5}],
 "range_terms": [{"metric": "harmony.dissonance_rate", "side": "upper", "p5": 0.0, "p95": 0.4}],
 "gate": {"unlocated_share": 0.05, "register_semitones": 5, "note_count_share": 0.15, "note_count_slack": 1,
          "onset_tolerance_quarters": 0.125},
 "lanes": [{"name": "08 Electric bass, finger and slap", "class": "bass", "role": "bass", "program": 33}],
 "programs": [{"from": 56, "to": 71, "class": "horn"}],
 "families": {
   "clash":       {"classes": ["comping", "horn"], "pc_distances": [1, 11], "max_semitones": 12,
                   "min_sixteenths": 1, "dominant_exempt": [1, 3, 9]},
   "wrong_chord": {"classes": ["bass", "sustained"], "beats": [0, 2], "min_sixteenths": 4,
                   "onset_tolerance_sixteenths": 0.5, "approach_eighths": 1, "modal_b3_exempt": true},
   "clutter":     {"classes": ["comping"], "min_lanes": 3, "min_beats": 2},
   "stab":        {"max_sixteenths": 2},
   "range":       {},
   "parse":       {}}}
```

Validation (`target.rules.invalid`): schema; non-empty id, version and genre; excluded metrics unique, each with a
reason, and never also a term or range term; threshold in [0, 1]; 1..16 terms; unique metrics
within terms and within range_terms; side lower|upper; p5 ≤ p25 ≤ p75 ≤ p95 with p5 < p75 (lower) or p25 < p95 (upper);
range terms p5 ≤ p95; gate values ≥ 0, shares ≤ 1; family names from the list above; unknown keys refused. A family
absent from `families` is not configured (its count is null, its gate reason not_measured).

Lane classes: drums, bass, comping, sustained, horn, lead, other. Track classification: exact `lanes[].name`, then
`programs[]` by the track's program (not on channel 10), then channel 10 → drums, else other. Range lookup uses the lane
entry's role and program; tracks without an entry use their own role and program when the role is not Other.

## Plan `mg.target.plan/1` (optional)

`{"schema": "mg.target.plan/1", "stab_lanes": ["17 Trumpet"], "modal_sections": [2, "Bridge"]}` (section numbers from
1 or section names).

## Located cells `mg.target.located/1` (optional)

`{"schema": "mg.target.located/1", "cells": [{"lane": "10 Scratch guitar", "first_bar": 4, "last_bar": 5}]}` (bars
from 1).

## Fault

`{family, bar (from 1; 0 = song level), lanes [sorted track names], detail}`.

## Report `mg.target.check/1`

```text
{schema, verdict PASS|FAIL, threshold, rules {id, version, sha256},
 inputs {v1: {kind, sha256}, v4: {...}, plan, located, hook_check (sha256 or null)},
 v1: SONG, v4: SONG, gate [{reason, status pass|fail|not_measured, detail}], located_cells n}
SONG = {chart, mean, gated (bool: a gate reason failed), reasons [names], terms [{metric, side, value|null, unknown,
        score, gap}], range_terms [{metric, side, value|null, outside}], faults {counts {family: n|null}, list [...]}}
```

v1's own CHART uses the gate reasons that need no v1 (range, parse, range_term). `target score` prints
`mg.target.score/1`: {schema, rules, input, song: SONG, gate}.
