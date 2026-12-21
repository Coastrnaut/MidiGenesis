# Quickstart: FS-C fullsong records and resume

Prerequisite: a branch containing MG-1127 and this feature, built with the agent Ninja Release preset.

1. Mock slots (always, offline, 0 sends), through the test token:
   `ctest --preset agent-ninja-release -R "^fullsong[.]fsc_" --timeout 900`
   and `ctest --preset agent-ninja-release -R "^core[.]fullsong_records$"`.
   Expected: every `fullsong.fsc_` test passes except `fsc_qualify_local`, which reports skipped.
2. Local Qwen qualification (by hand, only when LM Studio is free and serving a model on 127.0.0.1:1234):
   set `MG1134_LOCAL_QUALIFY=1` and run `ctest --preset agent-ninja-release -R "^fullsong[.]fsc_qualify_local$" -V`.
   Expected: pass, with every request to 127.0.0.1, one kept `.mid` per variant, and the resume sending no request
   twice. Keep the log as the feature's local evidence.
3. Spot check a record: `result.json` of a mock run has `generation.status` and `final.song_kept`; the checkpoint's first
   line is `{"event":"settings",...}` with no path in it.
4. Records: in a mock run folder, `records/manifest.json` lists every file with its sha256, `records/sidecar.jsonl` has one
   line per note of the song, and `usage.tsv` exists for a Claude mock run only.
5. Bound check on those rows (MG-1153): `mg_evidence token-bound --check --in <run>/usage.tsv --prices PRICES.json
   --ended-lanes LANES.tsv --out report.json`.
6. Summary: `mg_real_run fullsong-summary --cells cells.tsv --out summary.json` lists every planned cell.

## Results (slot-3, feat/g-unblock-1 at main 452e22879c, 2026-12-20)

T014, through the test token (`ctest --preset agent-ninja-release -j 8 --timeout 900`, normal priority, mock and replay
routes only, `MG_NO_LIVE_CALLS=1`):
- `^fullsong[.]`: every `fullsong.fsa_*`, `fullsong.fsb_*` and `fullsong.fsc_*` test passed; `fullsong.fsc_qualify_local`
  reported skipped as step 1 expects (T015, the local Qwen run, is an operator step and stays open).
- `core.fullsong_records`: passed. `^gen[.]`: 6 of 6 passed. `test_real_validation_*`: 7 of 7 passed.
- `^cli[.]`: 488 of 488 passed.
- `^(governance|docs)[.]`: not run by agents since owner decision 96 (cycle-time rule 2); the gate and CI run it.
  `governance.interface_index`, `governance.r6_test_honesty` and `governance.qt_free_core` were run and passed.
