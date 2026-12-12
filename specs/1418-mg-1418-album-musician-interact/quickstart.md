# Quickstart: Intended seams and the transitions switch

The tests are written and compiled; they run in the owner's final test run.

```bash
ctest --preset windows-msvc-release -R "^core\.(arrangement\.transitions_toggle|album_relation_plan_intended)$"
```

`core.arrangement.transitions_toggle` (expected `transitions_toggle_check: OK`) checks on the MG-1066 hand source with
one fill and one pickup planned:

1. switch off: the MIDI file bytes equal the plan with every join "none";
2. switch on against off: the same chords and, outside the two 4-beat windows, the same notes on every track; only the
   on-song has fill notes in Drums and a Transitions track;
3. the planted failure (another seed) changes notes outside the windows and is rejected;
4. the off-report names both joins as left out, and diagnosing the off-song against the plan raises no finding;
5. the switch at its default gives the same bytes as a request built without touching it.

`core.album_relation_plan_intended` (expected `relation_plan_intended_check: OK`) checks:

1. a plan with pair 1 marked round-trips with the mark, the other pairs unmarked;
2. a plan without the field is written with only the keys `key`, `seams`, `tempo` per pair, and parse-write twice gives the same bytes;
3. `"intended": "yes"` is refused with `ws.album.relations.schema`;
4. the mark changes no validation result.
