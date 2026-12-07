# Equivalence log: MG-921 `studio lab seam-table` (replaces e17 realise, boundary_rows, density, bar_of, seed_values)

Run: 2026-12-07, slot build of `feat/mg-920-923-analysis-outputs` (Release, windows-msvc-ninja). Python 3.12 `-I`,
scripts/experiments unchanged. The unchanged e17 `realise` (with its studio calls through the real midigenesis_ws) and
`seed_values` against the command on the same plan, seed and mode.

## Inputs and classes

| input | class | cases |
|---|---|---|
| tests/fixtures/mgl/genres/{pop,rock,trap}.mgl, seeds 11 and 12, modes default and boundary-aware | D | 12 records |

No R6-004 plan, registered input or out/r6-holdout was read.

## Result

| field group | identical | within tolerance | different |
|---|---|---|---|
| smf_sha256, assert_ok, notes_sha256, smf_notes_match, identity_same, identity_check, overlap_rewrites, scope, default_scope, boundaries (e17 row fields), metrics, transition_counts, track_notes, transition_fallback, density_problems, mg766_differs, mg766_reason, summary | 216/216 | 0 | 0 |
| sep1 | 12/12 (after chore C21) | 0 | 0 |

228 compared fields in all (216 record fields plus 12 sep1 checks that the command reports true).

**sep1 and chore C21:** before C21, e17 on main read `seams["voice_separation"]`, a key the seam report never emits, and
got False on every record (12 deliberate differences at first). The command reads `cadence_voice_separation` (or the
scope flags), which the real report emits as "sep/1". After the final merge of main (C21 landed: e17 reads
`cadence_voice_separation` and treats an empty transition_counts as null) the unchanged-by-us e17 gets True as well:
12/12 equal. The oracle does not pin sep1; `cli.r7_seam_table` checks it is true. Oracles were re-pinned after the
MG-894 merge (section ENERGY velocity moves the realised SMF and the velocity and audio metrics).

C14: every boundary-aware record has mg766_differs null with the reason "no transition-off mode and no
transition_counts on this build" and transition_counts null (pinned in core.r7_seam_table_mg766_null).

## Proposed path-map row

| old path | new command | equivalence evidence |
|---|---|---|
| scripts/experiments/e17/analysis.py `realise`, `boundary_rows`, `density`, `bar_of`, `seed_values` | `studio lab seam-table --input PLAN --seeds S,... --mode default\|boundary-aware` | this log; core.r7_seam_table, core.r7_seam_table_mg766_null, cli.r7_seam_table |
