# Tasks: A corrected candidate never loses the link to its original (MG-4981)

**Input**: [spec.md](spec.md), [plan.md](plan.md). The work was on main before this list (MG-5278). Boxes are open for the
independent reader; the log is gate 43's `test-product.log` (see plan.md) or a later gate's.

## User Story 1 - A correction survives a stop together with its origin (P1)

- [ ] T001 [US1] Candidate and link in one transaction: `storeCorrectionCandidate` in `src/orchestration/inline_correction.cpp`, `alsoInTransaction` in `src/orchestration/candidates/candidate_store.cpp`. Test `core.mg5278_correction_link`.
- [ ] T002 [US1] Each store step fails once, then a repeat: `eachWriteFailsOnce` in `tests/core_standalone/mg5278_correction_link_check.cpp`. Test `core.mg5278_correction_link`.
- [ ] T003 [US1] An older candidate without its link gets it on a repeat: `olderUnlinkedChildGetsItsLink` in the same file. Test `core.mg5278_correction_link`.

## Dependencies

T002 and T003 rest on T001.
