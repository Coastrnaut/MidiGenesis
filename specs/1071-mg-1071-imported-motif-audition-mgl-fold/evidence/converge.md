# MG-1071 converge record (2026-12-12, speckit-converge, code read on main db4cb7b6b, no build)

Outcome: 2 tasks appended (T025, T026, both about the melody relation test and its empty-input case).
Everything else in FR-001..009, SC-001, SC-002, SC-003, SC-005 and the 24 earlier tasks is met.

- FR-001..004, FR-009: `tests/core_standalone/motif_import_check.cpp` (us1, us2) and `MotifImportOracle.cmake`.
- FR-005: us3 of the same check and `src/export/audition_pair.cpp`. R8F16-AC06 listening state: `manual`, not executed, no rating.
- FR-007: `tests/core_standalone/mgl_fold_check.cpp`, `src/mgl/diagnostic_registry.cpp`.
- Registration: `core.motif_import_standalone`, `core.motif_import_oracle`, `core.mgl_fold_standalone` in `tests/regen_scope.cmake`.
- `evidence/motif-import-ctest.log` (T023) is not in the repository because `*.log` is ignored. The gate record replaces
  it: run 20261212T070549Z at 5bb6d3c08, test-release.log: #1766, #1767, #1768 and `test_mcp_melody` #489 passed.
