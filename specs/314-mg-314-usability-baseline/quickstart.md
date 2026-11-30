# Quickstart: MG-314 Usability baseline

Prerequisites: configured `windows-msvc` preset with Qt; Release build of `ux_baseline`.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target ux_baseline -j 16
$env:QT_QPA_PLATFORM = "offscreen"   # plus Qt bin on PATH, as CTest sets it
python -I scripts/ux_baseline.py write --tool build/windows-msvc/tests/Release/ux_baseline.exe --plan tests/fixtures/mgl/workbench/plan.mgl --runs 10
ctest --preset windows-msvc-release -R "^ux\.usability_baseline" -j 16
```

Expected:

- `docs/round3/ux/usability-baseline.json` and `.md` regenerated, both labelled
  "automated measurement - not user research".
- `ux.usability_baseline` prints `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`.
- `ux.usability_baseline_negative` passes (each mutation is detected).
- Editing one count in a copy of the JSON and running `verify --json copy` reports a `DEFECT`.
