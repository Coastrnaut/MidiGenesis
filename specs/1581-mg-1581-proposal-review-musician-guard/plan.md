# Implementation Plan: Proposal review guard (MG-1581)

**Branch**: `feat/w1-g029-proposal-review` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

A new Qt-free module `orchestration/proposal_review` reuses the MG-365 conflict check and the MG-362 patch checks:

- `splitClashingProposal(base, head, proposal)`: each operation alone is applied to the proposal's version
  (`checkNotePatch`) and checked against the current version with `conflictsBetween`; operations with a reason, or
  refused, are clashing. Clash bars are the 1-based bars of the clashing operations' notes (old and new positions).
- `acceptNonClashingParts(service, ids, branch, base, proposal, caller, at)`: refuses `review.all_clash` when nothing is
  usable; revalidates the usable patch on the head (`checkNotePatch`, `review.revalidate` with the first issue), commits
  it as one manual edit by the caller, and appends one `proposal.partial` event (subject: the workspace id) in the same
  store transaction as the new version, so a failed commit leaves no record. The message wording is the spec's
  clarification.
- `roleEditConflicts(base, proposals, scope)`: one conflict per deferred proposal of `mergeWithReads` (first, second,
  reasons). `chooseRoleEdit(...)`: refuses unknown ids (`review.unknown_edit`), commits the chosen patch revalidated on the
  head and appends one `proposal.declined` event.
- AC-3: `contextActionRequest(context, action, target, seed)` and `toolbarTarget(availability)` in contextual_actions; the
  GUI's `openAction` and `runFromToolbar` call them.
- AC-4: test only (MG-593/MG-674).

## Technical Context

**Language/Version**: C++20, mg_core (orchestration, workspace). One GUI file changes (src/gui/context_ai_actions.cpp).
**Testing**: `proposal_review_check` with modes partial, scope, brief, cell; four ledger tests
`backlog.cap_0208.ac01_partial_accept_of_clashing_proposal`, `ac03_regenerate_scope_same_from_menu_and_toolbar`,
`ac04_brief_plan_conflict_choice_recorded`, `ac05_role_edit_conflict_one_cell`.

## Constitution Check

- Qt-free core; deterministic; the person's approval stays the compare-and-commit; append-only records. PASS
- Post-design re-check: records written in the version's own transaction (no orphan record); no automatic merge or
  resend; GUI change limited to calling the shared request builder. PASS

No `contracts/` folder: the module is an internal C++ API; the person-facing message and the record fields are fixed in
the spec's Clarifications and data-model.md.

## Project Structure

```text
include/midigenesis/orchestration/proposal_review.h
src/orchestration/proposal_review.cpp
include/midigenesis/orchestration/contextual_actions.h   # contextActionRequest, toolbarTarget
src/orchestration/contextual_actions.cpp
src/gui/context_ai_actions.cpp
tests/core_standalone/proposal_review_check.cpp
tests/core/CMakeLists.txt
```
