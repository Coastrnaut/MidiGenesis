# Tasks: File names in an evidence manifest have forward slashes (MG-2008)

**Input**: [spec.md](spec.md), [plan.md](plan.md). Boxes are open for the independent reader; the log is that of the first
gate that holds this commit.

## User Story 1

- [x] T001 [US1] (gate 45, run 20270102T111934Z at 14781664e8: this feature's tests passed; reader: closeout/reads-g45-a.md 8e343eb187) Record and bundle manifest of a deep folder, and two planted lists (FR-001 to FR-003): `tests/evidence/manifest_keys/test_manifest_keys.cpp`. Test `evidence.manifest_forward_slashes`.
- [x] T002 [US1] The test runs in the gate although its prefix does not: `MG_GATE_JOINED_TESTS` in `tests/gate_scope.cmake`.

## Dependencies

T002 after T001.
