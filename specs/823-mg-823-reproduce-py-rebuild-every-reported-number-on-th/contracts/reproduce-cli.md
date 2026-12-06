# Contract: evidence.py reproduce

`python -I scripts/experiments/evidence.py reproduce --build-dir DIR [--root DIR] [--out DIR]`

- DIR holds one folder per configuration of docs/lab/engineering/rounds/round6/evidence-build.json.
- Writes only the run folder (default `<root>/out/reproduce/<commit>-<n>`): run-all's files under `pipeline/`, the
  shadow root under `shadow/`, `reproduce-report.json`.
- stdout: the report JSON.
- Exit: 0 `reproduced`; 5 `differs` or `wrong_build`; 2 usage; 3 io (no evidence-build record, build folder missing,
  run folder not empty, re-run tool failure).
