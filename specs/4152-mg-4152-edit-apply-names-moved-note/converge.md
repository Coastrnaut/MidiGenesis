# Converge: MG-4152 (speckit-converge, 2026-12-22, by reading at 337b148677)

Outcome: one task appended (T005, Phase 3). Checked 3 FR, 2 SC, the 3 acceptance scenarios of US1 (AC-1, AC-2 and the
transpose case), the plan's touch-point and constitution I-VII. Judged by reading; no script. Not yet built or run: the
build moved to a77's integration tree (integ/w1-batch-q-try).
E = src/cli/studio/studio_edit.cpp, Q = tests/cli/studio/edit/test_mg4152_moved_note.cpp.

| Item | Met by (code) | Assertion read | Gap |
|------|---------------|----------------|-----|
| FR-001 | E:257-265 (`move` and `transpose` ops; a note counts when its place or pitch changed, `was->second != place`); src/generators/motif_develop.cpp:168 (only a note in the key before and out of it after) | Q:95-100 F4 moved one bar (pitch unchanged) gives one warning naming F4, bar 2 and G major | not run (T005) |
| FR-002 | E:267-268 ("transposing moves" becomes "moving puts" for a `move` op only) | Q:100 and Q:106 start "op 1: moving puts"; tests/cli/studio/edit/test_mg2279_left_key.cpp:127 transpose still "transposing moves" | not run |
| FR-003 | E:260 (the op is applied first; the warning only adds text), E:270 returns ok | Q:96 exit 0; Q:101 one modified note | not run |
| SC-001 | as FR-001 | Q:98 exactly 1 warning; Q:113-116 E4 and F4 moved inside C major give 0; Q:110-111 F#4 in G major gives 0; Q:103-106 place and pitch together counted once | not run |
| SC-002 | MG-2279's transpose path unchanged (same `leftKeyWarning`, same text for transpose) | test_mg2279_left_key.cpp unchanged | not run (`^backlog\.r8_006\.ac01$` and the MG-2279 test) |
| US1 AC-1, AC-2 | as SC-001 | as SC-001 | not run |
| US1 AC-3 (transpose) | as FR-002 | test_mg2279_left_key.cpp:127 | not run |
| Constitution I-VII | studio CLI only; no core, provider, schema or MGL change | by reading | none |

Planted fault (T004/T005): the pitch-only condition `was->second.second != place.second` at E:264; Q:98 would then see 0
warnings.
