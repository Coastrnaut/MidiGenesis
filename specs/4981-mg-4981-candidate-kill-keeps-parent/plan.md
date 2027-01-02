# Implementation Plan: A corrected candidate never loses the link to its original (MG-4981)

**Branch**: `feat/done-main-2-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. MG-5278 repaired the fault; this plan names the lines and tests that prove it for MG-4981.

## Technical Context

Qt-free C++ core, offline. The stored form is that of MG-5278, so there is no research.md, data-model.md or contracts folder
here. **Risk area: lost work** (stored candidates).

## Constitution Check

V, VI (honest verification): only tests that ran are named. No planted-fault run was made for this feature. Pass.

## What proves each requirement

Code: `storeCorrectionCandidate` in `src/orchestration/inline_correction.cpp` hands the link to `storeIngestedCandidate`, which
writes it in the same transaction as the candidate's record (`alsoInTransaction` in
`src/orchestration/candidates/candidate_store.cpp`).

| Requirement | Test | Where |
|---|---|---|
| FR-001, FR-002 | `core.mg5278_correction_link` | `eachWriteFailsOnce` in `tests/core_standalone/mg5278_correction_link_check.cpp`: each of the three commits fails once; after it no candidate lacks a link, and a repeat gives one candidate, one link, one request |
| FR-003 | the same | `olderUnlinkedChildGetsItsLink`: the state that a stop left behind before the repair, then a repeat |
| Edge cases | the same | `storedAlthoughAFailureWasReported`, `twoWindowsStoreTheSameChild`, `twoWindowsLinkTheSameOlderChild` |

## What a reader has to look at

- Is the link really written inside the candidate's transaction, before its commit?
- Is a failed commit in the memory store a fair stand-in for a kill? The test uses the memory store, whose failed commit
  changes nothing. It uses neither the store on disk nor a second program that is killed.
- Is a planted fault wanted, for example the link written in a commit of its own? `eachWriteFailsOnce` should then turn red,
  because it counts the commits and checks the links. This was not run.

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): passed, test 6418.

## Project Structure

`specs/4981-mg-4981-candidate-kill-keeps-parent/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/. No source file changes.
