# Evidence: results_complete before and after on the stored offline runs (MG-3478)

Stored runs: the 48 `selfcheck.json` records under `MidiGenesis-out/rc1/offline/` (2026-12-18).
"Before" is the `results_complete` line of each stored `selfcheck.json`. "After" is the new `mg_evidence selfcheck
<copy> --phase post --root <slot-4>` (binary built at this branch, copied out of the slot build) on a temporary copy
holding each run's `summary.json` and its entry folders' `result.json`, `attempts.jsonl` and `deviations.md`, the
files the result check reads. Only the `results_complete` line is compared; the stored folders were only read.

Summary: 48 records; before 35 pass / 11 fail on "result without interval" / 2 fail on "no result.json" (E15-r3,
E15-r4: no result file, unchanged); after 46 pass / 2 fail. 11 records change verdict, all fail -> pass, all with
an exempt weight (check 7, census 1, by_construction 3). No record goes from pass to fail.

| Run | Result weight | Before | After |
|-----|---------------|--------|-------|
| E01-r2 | check | fail: E01: result without interval | pass: 1 entries complete |
| E02-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E03 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E03-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E04 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E04-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E05-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E06-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E07-r2 | check | fail: E07: result without interval | pass: 1 entries complete |
| E08 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E08-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E09-r2 | check | pass: 1 entries complete | pass: 1 entries complete |
| E10-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E11-r2 | census | fail: E11: result without interval | pass: 1 entries complete |
| E13-r2 | census | pass: 1 entries complete | pass: 1 entries complete |
| E14-r2 | check | pass: 1 entries complete | pass: 1 entries complete |
| E15 | check | pass: 1 entries complete | pass: 1 entries complete |
| E15-r2 | check | pass: 1 entries complete | pass: 1 entries complete |
| E15-r3 | - | fail: E15: no result.json | fail: E15: no result.json |
| E15-r4 | - | fail: E15: no result.json | fail: E15: no result.json |
| E17 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E17-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E29-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E31 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E31-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E32 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E32-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E34-r2 | by_construction | fail: E34: result without interval | pass: 1 entries complete |
| E35-r2 | by_construction | pass: 1 entries complete | pass: 1 entries complete |
| E36-r2 | by_construction | fail: E36: result without interval | pass: 1 entries complete |
| E41-r2 | check | fail: E41: result without interval | pass: 1 entries complete |
| E42-r2 | check | pass: 1 entries complete | pass: 1 entries complete |
| E44-r2 | census | pass: 1 entries complete | pass: 1 entries complete |
| E46-r2 | census | pass: 1 entries complete | pass: 1 entries complete |
| E47-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E48-r2 | check | fail: E48: result without interval | pass: 1 entries complete |
| E49-r2 | check | fail: E49: result without interval | pass: 1 entries complete |
| E50-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E51-r2 | check | pass: 1 entries complete | pass: 1 entries complete |
| E52 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E52-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E56-r2 | reanalysis | pass: 1 entries complete | pass: 1 entries complete |
| E57-r2 | reanalysis | pass: 1 entries complete | pass: 1 entries complete |
| E58-r2 | reanalysis | pass: 1 entries complete | pass: 1 entries complete |
| E59-r2 | contrast | pass: 1 entries complete | pass: 1 entries complete |
| E60-r2 | by_construction | fail: E60: result without interval | pass: 1 entries complete |
| E64-r2 | check | fail: E64: result without interval | pass: 1 entries complete |
| E65-r2 | check | fail: E65: result without interval | pass: 1 entries complete |

## Stored files unchanged

sha256 over every file path and its bytes, per run folder, taken before T002 and again after T006: all 48 equal (0 stored files changed, SC-003).
