# MG-405 convergence

Run 1 (after implement): checked FR-001..FR-005, SC-001..SC-004, plan decisions (Qt-free registry and placement in
mg_core, AuxWindow as a view of the presentation model, edits through the one document) and the constitution
(core Qt-free, offline, no fabricated evidence).

| ID | Gap type | Severity | Source | Evidence | Remaining work |
|----|----------|----------|--------|----------|----------------|
| F1 | partial | MEDIUM | FR-003 | test_aux_windows checked transport, revision, notes and undo on close, not a running job or the save state | T012 |

T012 appended (Phase 7) and implemented: a background job stays `running` and `dirty()` is unchanged across all 10
closes; the job completes `done` after release. Log: ctest-T012.log.

Run 2: no findings. Converged.

Full targeted run (ctest-release-targeted.log): 416/418; test_mgl_decompiler and test_session_view_restore failed
under -j 16 load and pass alone and in a full rerun of every `test_*` at -j 16 (ctest-release-gui-rerun.log, 332/332).
Core-only: core.shell 15/15 (ctest-core-debug.log).
