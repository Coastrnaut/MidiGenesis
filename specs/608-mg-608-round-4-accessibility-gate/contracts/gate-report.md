# Contract: Round 4 accessibility gate report and checker

`docs/round4/accessibility-gate.md` contains:

- `## Automated checks` with a table `| Surface | State | Result | Measured |` and exactly one row per surface id (18) listed
  in `tests/gui/test_round4_accessibility_gate.cpp` (`kSurfaces`), result `pass`.
- `## Findings fixed by this gate` listing each red-run finding and its fix.
- `## Owner-available checks` with rows `NR-R4`, `HC-R4`, `AX-R4`, each with result `pending`.
- `## Limitations`.

`python -I scripts/round4_accessibility_gate_check.py [--root DIR]` prints `round4 accessibility gate: OK surfaces=18`
or one `ERROR ...` line per defect: `surface missing`, `surface extra`, `result not pass`, `owner row missing`,
`owner row not pending`, `claim` (MG-540 claim patterns, negations allowed). `--self-test` seeds each defect on a temp
copy and prints `round4 accessibility gate selftest: all N defects detected`. Exit 0 ok, 1 defects, 2 usage.
