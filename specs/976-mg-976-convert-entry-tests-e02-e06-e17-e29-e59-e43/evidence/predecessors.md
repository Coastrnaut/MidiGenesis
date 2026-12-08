# MG-976 predecessors (sweep branch sweep/r7-entry-tests)

Main merged into the branch last at `630d83e43` (2026-12-08 10:35:17 -0500); every predecessor named in tasks.md (M1 MG-930..934, M2 MG-935, HA MG-966..969, HB MG-970..973, HC MG-974..975, chores C20, C21, C29 item 5) is an ancestor of that commit.

Artifacts used, with the last commit touching each on this branch:

- `tests/harness/entry_run.h`: b03c1eca1
- `tests/harness/mutation_driver.cmake`: ab37d4f9a
- `tests/r6/r7/entry_cases.cpp`: 2f249d555
- `tests/r6/he/he_entry.cpp`: 5c9e8d1b2
- `tests/r6/r7/residual_template.py`: a7913ffaf
- `tools/evidence/entries/entry.cpp`: 13c3b3362

Entry describe/step/analyze: every converted program below calls `mg_evidence entry describe|step|analyze --entry ENN`; each single-binary run on the Release build passed (see the commit messages of the sweep and the handback report).

Time spent (FR-019): the seven groups were converted together in one sweep session (owner rule of 2026-12-08: one big task, tested once at the end); per-entry time was not separately recorded, so no MG-NNNb split was made by time. Per-entry single-binary run times are in the handback report.
