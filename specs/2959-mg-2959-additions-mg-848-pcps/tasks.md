# Tasks: The Qt-free core is guarded at configure time too (MG-2959)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was done before this list (aa41016bba). Boxes are open for the
independent reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A hidden Qt or network link stops the configure step (P1)

- [ ] T001 [US1] The guard that walks every link and names the chain, in `cmake/MidiGenesisQtFreeGuard.cmake`.
- [ ] T002 [US1] The separate fixture `tests/fixtures/qt_free_guard` and its nine cases in `tests/cmake/qt_free_guard_test.cmake`. Test `build.qt_free_core_guard`.

## User Story 2 - A Qt or network header in a core file is refused (P2)

- [ ] T003 [US2] The include check and its self-test, registered in `tests/repo_check/batches/r6-272.cmake` (MG-848). Tests `governance.qt_free_core`, `governance.qt_free_core_selftest`.

## Dependencies

T002 needs T001; story 2 is independent.
