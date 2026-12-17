# Quickstart: MG-3651

1. Build the Release tree (midigenesis, mg_evidence, midigenesis_studio_core) as usual.
2. `ctest --preset agent-ninja-release -R "^core\.experiment_arm$"`: runs `tests/arm_test.py` on the funk-002 dev
   fixture: a two-item arm (BASS, CLAV, lead CLAV) with cap 1 (stops after item 1, receipt INCOMPLETE, item 2 pending),
   a resume (item 1 untouched, item 2 runs, receipt COMPLETE), a planted started item that resumes, `--rerun`, an
   `arm.mixed` refusal on a changed declaration and on a merge, QUIET stopping before any item.
