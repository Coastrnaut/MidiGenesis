# Data model: MG-1033

## Move map (`tests/governance/r8/test-moves.tsv`)
Columns: `old<TAB>new<TAB>capability`. Rows (first tranche):

| old | new | capability |
|---|---|---|
| tests/r7/analysis_outputs | tests/cli/studio/analyze_outputs | cli |
| tests/r7/corpus | tests/cli/studio/corpus | cli |
| tests/r7/lab | tests/cli/studio/lab/check | cli |
| tests/r7/plan | tests/cli/studio/plan/check | cli |
| tests/r7/smf | tests/cli/studio/smf | cli |
| tests/r7/theory_fixtures | tests/theory/fixtures | theory |
| tests/r6/album_checks | tests/album/checks | album |
| tests/r6/audit | tests/ai/audit | ai-provider |
| tests/r6/budget | tests/ai/budget | ai-provider |
| tests/r6/multikey | tests/ai/multikey | ai-provider |
| tests/r6/recheck | tests/orchestration/recheck | orchestration |
| tests/r6/revision | tests/orchestration/revision | orchestration |
| tests/r6/semantic_merge | tests/workspace/semantic_merge | song-workspace |

`lab` and `plan` go to a `check` subfolder because `tests/cli/studio/lab` and `plan` already hold files (no mixing,
no clash). Validation: `old` exists in no active reference after the move; `new` exists.

## Folder census (`evidence/census.tsv`)
Columns: `folder<TAB>disposition<TAB>reason`. Dispositions: `moved`, `blocked` (reason = naming record),
`entry` (eNN folder or entry runner, F31/MG-1035), `later` (reason, for example shared harness with many consumers).

## Stale reference
`file:line old` as printed by the check.
