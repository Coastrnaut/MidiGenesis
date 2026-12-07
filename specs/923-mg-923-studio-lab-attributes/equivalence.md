# Equivalence log: MG-923 `studio lab attributes` (replaces corpus.key_met, corpus.brief_targets, e56/e57/e63 verdicts)

Run: 2026-12-07, slot build of `feat/mg-920-923-analysis-outputs` (Release, windows-msvc-ninja). Python 3.12 `-I`,
scripts/experiments unchanged. Real `studio adherence` documents captured on realised development songs; the
unchanged corpus/e56/e57/e63 functions on them against the command.

## Inputs and classes

| input | class | cases |
|---|---|---|
| tests/fixtures/mgl/genres/{pop,rock,lofi_hiphop}.mgl at seed 1, realised with `studio snapshot` | D | 3 songs |
| synthetic attribute rows S01..S14 (tests/fixtures/r7/lab_attributes/sidecar.json) and brief-targets documents bt1, bt2 | S | 14 rows, 2 documents |
| key_met pairs (realised key text x row) | S | 200 |

Pinned: 144 (song, row, rule) cases (48 per rule), 6 of them refused by the adherence instrument in e56's Python (no
verdict, exit 4 in both), and 200 key_met pairs. Compare mode also ran the development tuning-set sidecar rows (report
only, never pinned): 414 cases in all.

## Result

| field | identical | within tolerance | different |
|---|---|---|---|
| every verdict field (attributes rows, key_met, tempo_pass, metre_pass, share, all_met, realised, e56 declared) over 414 cases | 1770/1770 | 0 | 0 |
| key_met pairs (core.r7_lab_attributes) | 200/200 | 0 | 0 |

Real-shaped inputs (condition 9): the real adherence document holds every key the verdicts read (brief_source,
chord_fit, declared_key, failed_fields, plan_vs_brief, realised_key, score_vs_plan, ...); cli.r7_lab_attributes checks
each on real output.

## Proposed path-map row

| old path | new command | equivalence evidence |
|---|---|---|
| scripts/experiments/corpus.py `key_met`, `brief_targets`; e56 `verdicts`/`passes`, e57 `realised`/`judge`/`share`, e63 `brief_attrs`/`text_attrs`/`verdicts`/`score` | `studio lab attributes --score F.mid --brief SIDECAR --mode e56\|e57\|e63 [--plan P] [--prompt-id ID]` | this log; core.r7_lab_attributes, cli.r7_lab_attributes |
