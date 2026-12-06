# Contract: R6-211 critique validation set (consumed by R6-158 / MG-723 and R6-210 / MG-741)

Location: `tests/r6/critique/validation_set/`.

Loading rule (checker features MUST follow it):
1. Read `manifest.json`; for each entry recompute sha256 of `path` (repository-relative, raw bytes).
2. Refuse (exit non-zero, name the file) on any mismatch or missing file.
3. Read `statements.jsonl` (one JSON object per line) and `facts.json`.
4. Never write into this folder; never regenerate the set from checker code.

Labels: `supported`, `contradicted`, `unsupported`, `not_checkable`; class to label is fixed (see README).
Counts: 600 = 200 supported + 150 contradicted + 50 unsupported + 200 not_checkable.
Regeneration (authoring only): `python -I scripts/experiments/validity.py critique write`.
Check: `python -I scripts/experiments/validity.py critique test` (CTest `governance.r6_critique_validation_set`).
