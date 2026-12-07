# Equivalence log: MG-920 `studio analyze form-score` (replaces e02 bar_vectors, segment, canon, form_score)

Run: 2026-12-07, slot build of `feat/mg-920-923-analysis-outputs` (Release, windows-msvc-ninja). Python 3.12 `-I`,
scripts/experiments unchanged in the branch. Scratch step (not committed): the unchanged e02 functions and smf.py on
every input; the command on the same SMF; per-field comparison.

## Inputs and classes

| input | class | cases |
|---|---|---|
| tests/fixtures/mgl/genres/{lofi_hiphop,pop,rnb,rock,trap}.mgl realised with `studio snapshot --seed 1` | D | 5 |
| the e02 `flat` rewrite of each (tests/fixtures/r7/form_score/*.flat.mgl), realised the same way | D | 5 |
| synthetic SMFs from a fixed non-registered seed (tests/fixtures/r7/form_score/synthetic-1..5.mid) | S | 5 |

No R6-004 song, registered input or out/r6-holdout was read.

## Result

| field | identical | within tolerance | different |
|---|---|---|---|
| bars, boundaries, labels (fixtures and synthetic) | 10/10 | 0 | 0 |
| count_ok, order_ok, score (all 15) | 15/15 | 0 | 0 |

Flat-arm floor: every flat rewrite scores 0.0 in both (5/5), as e02 reports. The oracle pins the Python values with each
realised SMF sha256 (tests/fixtures/r7/form_score/oracle.json); `cli.r7_form_score` fails on a stale SMF. score is the
Python float ((count_ok + order_ok) / 2), so JSON `0.0`/`1.0` in both.

## Proposed path-map row (docs/lab/round6/experiments-path-map.md, research commits)

| old path | new command | equivalence evidence |
|---|---|---|
| scripts/experiments/e02/analysis.py `bar_vectors`, `segment`, `canon`, `form_score` (the E02 segment_notes move: scripts/r6/e02/segment_notes.py -> scripts/experiments/e02/analysis.py) | `studio analyze form-score --input F.mid --target T` | this log; core.r7_form_score, cli.r7_form_score |
