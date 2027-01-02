# Implementation Plan: A corrected candidate never loses the link to its original (MG-4981)

**Branch**: `feat/small-3-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

MG-5278 repaired the fault. This feature adds the missing proof: a second program stores a correction in a song on disk and is
killed, then the song is opened again. No program code changes.

## Technical Context

Qt-free C++ core, offline. The stored form is that of MG-5278, so there is no research.md, data-model.md or contracts folder
here. **Risk area: lost work** (stored candidates).

## Constitution Check

V, VI (honest verification): only tests that ran are named. The kill test has not run yet, and no
planted-fault run was made; the first log is named when it exists. Pass.

## What proves each requirement

Code: `storeCorrectionCandidate` in `src/orchestration/inline_correction.cpp` hands the link to `storeIngestedCandidate`, which
writes it in the same transaction as the candidate's record (`alsoInTransaction` in
`src/orchestration/candidates/candidate_store.cpp`).

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-002 | `core.mg5278_correction_link` | `eachWriteFailsOnce` in `tests/core_standalone/mg5278_correction_link_check.cpp`: each of the three commits fails once; after it no candidate lacks a link, and a repeat gives one candidate, one link, one request |
| FR-001, FR-002, SC-003 | `test_workspace_crash` | `killBeforeTheLinkLeavesNoCorrectedCandidate` and `killAfterTheCorrectionKeepsCandidateAndLink` in `tests/workspace_qt/test_workspace_crash.cpp`; the killed program is `tests/tools/workspace_crash_child.cpp`, scenarios `correction-before-link` and `correction-stored` |
| FR-003 | `core.mg5278_correction_link` | `olderUnlinkedChildGetsItsLink`: the state that a stop left behind before the repair, then a repeat |
| Edge cases | the same | `storedAlthoughAFailureWasReported`, `twoWindowsStoreTheSameChild`, `twoWindowsLinkTheSameOlderChild` |

How the kill finds its moment: the last store step of a correction draws one identifier, that of the link, after the candidate
is written. There the program reports what the open step has written last, which must be the candidate, and waits to be killed.

## What a reader has to look at

- Is the link really written inside the candidate's transaction, before its commit?
- Does the kill come at the right moment? The test checks the reported last entry, and that a stored correction took three steps.
- Planted fault, not run: the link in a commit of its own. `killBeforeTheLinkLeavesNoCorrectedCandidate` must turn red (two
  candidates, no link), and so must `eachWriteFailsOnce`, which counts the commits.

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): `core.mg5278_correction_link`
passed, test 6418. The two kill cases are newer and need a later gate.

## Project Structure

`specs/4981-mg-4981-candidate-kill-keeps-parent/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/.
Changed: the two test files above, `tests/core_standalone/correction_song_fixture.h` (new), `tests/qt/CMakeLists.txt`.
