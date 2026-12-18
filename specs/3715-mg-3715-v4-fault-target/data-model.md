# Data model: MG-3715

## G rules `mg.target.g-rules/1`

```json
{"schema": "mg.target.g-rules/1", "id": "g-synthetic", "version": "1", "provenance": "synthetic ...",
 "threshold": 0.9, "term_drop_tolerance": 0.05,
 "terms": [{"metric": "melody.pitch_entropy", "side": "lower", "p5": 0.1, "p25": 0.2, "p75": 0.4, "p95": 0.5}],
 "guards": {"unlocated_share": 0.05, "register_semitones": 5, "note_count_share": 0.15, "note_count_slack": 1,
            "onset_tolerance_quarters": 0.125, "require_chart_floor": false}}
```

Validation (`target.rules.invalid`): schema; non-empty id and version; 1..8 terms; unique metrics; side lower|upper;
p5 ≤ p25 ≤ p75 ≤ p95 with p5 < p75 (lower) or p25 < p95 (upper); threshold in [0, 1]; tolerance ≥ 0; guards optional
(defaults as shown), each value ≥ 0, shares ≤ 1. Unknown keys are refused (a typo must not silently fall back).

## F rules `mg.target.f-rules/1`

```json
{"schema": "mg.target.f-rules/1", "id": "f-synthetic", "version": "1", "provenance": "synthetic ...",
 "lanes": [{"name": "08 Electric bass, finger and slap", "class": "bass", "role": "bass", "program": 33}],
 "programs": [{"from": 56, "to": 71, "class": "horn"}],
 "detectors": {
   "clash":       {"enabled": true, "classes": ["comping", "horn"], "pc_distances": [1, 11], "max_semitones": 12,
                   "min_sixteenths": 1, "dominant_exempt": [1, 3, 9]},
   "wrong_chord": {"enabled": true, "classes": ["bass", "sustained"], "beats": [0, 2], "min_sixteenths": 4,
                   "onset_tolerance_sixteenths": 0.5, "approach_eighths": 1, "modal_b3_exempt": true},
   "clutter":     {"enabled": true, "classes": ["comping"], "min_lanes": 3, "min_beats": 2},
   "stab":        {"enabled": true, "classes": ["horn"], "max_sixteenths": 2},
   "range":       {"enabled": true},
   "parse":       {"enabled": true},
   "hook_return": {"enabled": true}}}
```

Lane classes: drums, bass, comping, sustained, horn, lead, other. Track classification: exact `lanes[].name`, then
`programs[]` by the track's program, then channel 10 → drums, else other.

## Plan `mg.target.plan/1` (optional)

`{"schema": "mg.target.plan/1", "stab_lanes": ["17 Trumpet"], "modal_sections": [2, "Bridge"]}` (section numbers from
1 or section names).

## Located cells `mg.target.located/1` (optional)

`{"schema": "mg.target.located/1", "cells": [{"lane": "10 Scratch guitar", "first_bar": 4, "last_bar": 5}]}` (bars
from 1, as the report prints them).

## Fault

`{kind, bar (from 1), lanes [sorted track names], detail}`; a fault's cells are (lane, bar) for each lane.

## Report `mg.target.check/1`

```text
{schema, verdict PASS|FAIL, codes [...], threshold, composite {v1, v4},
 rules {g: {id, version, sha256}, f: null | {...}}, inputs {v1: {kind, sha256}, v4: {...}, plan, located, hook_check},
 terms [{metric, side, p5, p25, p75, p95, v1: {value, unknown, score, gap}, v4: {...}, drop}],
 guards [{name, code, status pass|refused|not_measured, detail}],
 faults null | {v1: {counts {kind: n|null}, total, list [...]}, v4: {...}},
 located_cells n}
```

`target score` prints `mg.target.score/1`: {schema, rules, input, terms, composite, faults}.
