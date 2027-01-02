# Tasks: A corrected candidate never loses the link to its original (MG-4981)

**Input**: [spec.md](spec.md), [plan.md](plan.md). T001 to T003 were on main before this list (MG-5278); T004 and T005 are new. Boxes are open for the
independent reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A correction survives a stop together with its origin (P1)

- [ ] T001 [US1] Candidate and link in one transaction: `storeCorrectionCandidate` in `src/orchestration/inline_correction.cpp`, `alsoInTransaction` in `src/orchestration/candidates/candidate_store.cpp`. Test `core.mg5278_correction_link`.
- [ ] T002 [US1] Each store step fails once, then a repeat: `eachWriteFailsOnce` in `tests/core_standalone/mg5278_correction_link_check.cpp`. Test `core.mg5278_correction_link`.
- [ ] T003 [US1] An older candidate without its link gets it on a repeat: `olderUnlinkedChildGetsItsLink` in the same file. Test `core.mg5278_correction_link`.
- [ ] T004 [US1] A second program is killed after the candidate is written and before its link, and after storing; the song on disk is opened again and the correction repeated: `tests/tools/workspace_crash_child.cpp`, `tests/core_standalone/correction_song_fixture.h`, `tests/workspace_qt/test_workspace_crash.cpp`, `tests/qt/CMakeLists.txt`. Test `test_workspace_crash`, first log of a gate after gate 43.
- [ ] T005 [US1] Planted fault, the link in a commit of its own (`src/orchestration/inline_correction.cpp`, changed only for the run): `test_workspace_crash` and `core.mg5278_correction_link` turn red.

## Dependencies

T002 to T004 rest on T001; T005 rests on T004.
