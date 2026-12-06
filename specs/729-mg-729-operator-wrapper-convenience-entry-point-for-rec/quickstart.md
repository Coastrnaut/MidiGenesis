# Quickstart: MG-729

```text
python -I scripts/experiments/studio.py op studio info --session demo --bin build/windows-msvc-ninja/Release --input out/r6-operator/demo/scratch/song.json --clock 2026-12-06T00:00:00Z --seed 1
python -I scripts/experiments/studio.py op verify --session demo
python -I scripts/experiments/studio.py op report --session demo
```

Tests (through the build token):
`ctest --preset agent-ninja-release -R "^(governance\.r6_operator_wrapper_table|governance\.r6_operator_wrapper_schema|governance\.r6_operator_exit_codes|cli\.r6_operator_wrapper_smoke)"` -> 4/4.

## Evidence (2026-12-05, slot build, Ninja Release)

`ctest --preset agent-ninja-release -R "^(governance\.r6_operator|cli\.r6_operator_wrapper_smoke|docs\.r6_operator_guide_commands|governance\.r6_no_python_tooling|governance\.r6_runner)"`: 14/14 passed.

- `governance.r6_operator_wrapper_table`: 7 verbs, 5 templates documented; planted undocumented template rejected (1/1).
- `governance.r6_operator_exit_codes`: 6 codes, all R6-061 keys of the catalog; planted `"extra": 11` and `return 4` rejected (2/2).
- `governance.r6_operator_wrapper_schema`: 10 refused requests (exit 2 or 5 with `field <name>`), 0 processes started.
- `cli.r6_operator_wrapper_smoke`: E93 plan (2 steps, header plan_sha256 equal to the printed plan) and run (runner
  outcome support), `studio info` through midigenesis_ws, a failing step once (not retried) then `--expect`, status,
  verify, report, replay; tampered build 7 then `--cross-build` replayed; changed stdout hash replay_mismatch; deleted
  record chain_broken; unknown session 3.
- `docs.r6_operator_guide_commands`: 16 rows (8 exists, 8 planned) after the five verbs and studio.py were marked
  `exists`.
