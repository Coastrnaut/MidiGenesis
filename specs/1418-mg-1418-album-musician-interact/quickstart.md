# Quickstart: Intended seams and the transitions switch

Run:

```bash
ctest --preset windows-msvc-release -R "^(core\.(arrangement\.transitions_toggle|album_relation_plan_intended)|cli\.song_from_source|cli\.studio\.album_sequence_user_profile)$"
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

## Results (2026-12-21, slot 1, Release build)

- The four tests pass; `core.r7_seam_table`, `core.r7_seam_table_mg766_null` and `cli.r7_seam_table` pass unchanged.
- Fail check, all three old behaviours put back: without the label in the report `core.album_relation_plan_intended` fails;
  with the switch ignored `core.arrangement.transitions_toggle` and `cli.song_from_source` fail; with the profile file
  ignored `cli.studio.album_sequence_user_profile` fails ("the user profile is used, got none"). Restored, all pass.
