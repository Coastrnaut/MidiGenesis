# Quickstart: MG-950 validation

Prerequisites: a Release build with mg_evidence, midigenesis_ws and midigenesis_studio_core; MG-951/952 and MG-910 on
main. Development inputs only. Never `--bin-root` without `--dry-run`, never out/r6-holdout.

1. Plan parity (row O1):
   `mg_evidence run-all --dry-run` and `python -I scripts/experiments/evidence.py run-all --dry-run` give identical
   stdout (42 entries).
2. Planted run (row O2): `ctest --preset windows-msvc-release -R "^evidence\.r7_run_all$"`. Expected: the plan, stage
   sequence, entry statuses and journal are identical apart from the declared fields; the planted failure, the missing
   predecessor and the missing required key give the expected records; the test prints `r7_run_all: OK`.
3. Resume and kill points:
   `ctest --preset windows-msvc-release -R "^(governance\.r6_journal_resume|governance\.r6_journal_kill_points)$"`.
   Both tools pass every kill point.
4. Read specs/950-mg-950-mg-evidence-run-all-journal/equivalence.md (inputs, classes, per-field verdicts) and the
   path-map rows.
