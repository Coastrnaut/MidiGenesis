# Contract: fault labels, answer key and manifest (MG-681)

## Library (`include/midigenesis/analysis/fault_suite.h`, Qt-free)

- `faultClasses()`: the five names in frozen order: `wrong_chord_tone`, `register_collision`, `broken_section_count`,
  `tempo_drift`, `recurrence_over_ceiling`.
- `plantFault(input, FaultRequest{songId, faultClass, seed, accept})` -> `Result<FaultResult{output, label}>`; deterministic in
  (input, class, seed, accept). Refusals are errors with the `fault.*` codes of the data model. `accept` (optional)
  is used by recurrence_over_ceiling only: eligible bars in seeded order, first accepted copy.
- `verifyFault(input, output, label)` -> list of problems; empty means the label agrees with the songs.

## Label (`midigenesis.r6.fault_labels.v1`)

```json
{
  "schema": "midigenesis.r6.fault_labels.v1", "generator_version": 1,
  "song": "main-01", "class": "wrong_chord_tone", "seed": 6810100,
  "track": "KEYS", "track_id": 7, "section": "verse",
  "bar": 9, "bar_last": 9, "start_tick": 15360, "end_tick": 17280,
  "params": {"...": "class specific"},
  "changes": {
    "removed_notes": [{"track": "KEYS", "track_id": 7, "start": 0, "duration": 0, "pitch": 0, "velocity": 0}],
    "moved_notes": [{"track": "KEYS", "track_id": 7, "start": 0, "duration": 0, "velocity": 0, "pitch_from": 64, "pitch_to": 65}],
    "added_notes": [],
    "tempo_set": [{"tick": 0, "micros_from": 500000, "micros_to": 480000}],
    "section_changes": [{"label": "verse", "start_bar": 9, "bars_from": 8, "bars_to": 7}]
  },
  "input_sha256": "...", "output_sha256": "..."
}
```

- Bars are 1-based; `bar..bar_last` and `[start_tick, end_tick)` give the fault window.
- Song-level classes (`broken_section_count`, `tempo_drift`): `track` null, `track_id` -1.
- `micros_from` is the tempo in effect at that tick in the input; setting `micros_to` there reproduces the output.
- Params: `wrong_chord_tone` {direction}; `register_collision` {bass_track_id, bass_high, window_bars: 2};
  `broken_section_count` {removed_bar}; `tempo_drift` {direction, drift_percent: 12, base_micros};
  `recurrence_over_ceiling` {source_bar, copies: 3}.
- The test tool adds to recurrence entries `recurrence` {measure `mg.campaign_guards.v1`, before, after, ceiling}.

## Verifier problems

One message per problem, prefixed by its area: `hash`, `edit` (a labelled change not in the input), `unlabelled`
(output differs from the rebuilt song), `relation` (the class relation does not hold), `label` (schema, class).

## Files

- `tests/r6/faults/README.md`: frozen class definitions, seed rule, refusal codes, regeneration command.
- `tests/r6/faults/answer-key.json` (`midigenesis.r6.fault_set.v1`): `Json::dump(1)` plus a newline.
- `tests/r6/faults/manifest.json` (`midigenesis.r6.fault_manifest.v1`): sha256 of the LF text of the two files above
  and per planted fault the canonical composition hash and the sha256 of its Standard MIDI File bytes.
