# Implementation Plan: MG-456 Inline correction

**Branch**: `456-mg-456-inline-correction` (worktree branch `worktree-agent-aa5f99a4c8f0de530`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free inline correction in `mg_core` (`include/midigenesis/orchestration/inline_correction.h`,
`src/orchestration/inline_correction.cpp`). `requestCorrection` (person only) resolves an MG-453 region instruction
against the parent candidate's music and stores the request (instruction as a brief blob + `candidate.correction`
event, subject = the candidate's task). `nativeCorrectionPatch` builds an offline correction (transpose, velocity,
remove, length) for chosen or in-scope notes, skipping locked ones. `storeCorrectionCandidate(requestId, patch,
provenance)` checks the correction with `checkInstructionPatch` on the parent's music, rebuilds the combined change
against the base with `patchBetween`, re-checks it with `checkNotePatch` under the task's own scope (MG-360 assignment
via the durable task row) and every lock, refuses empty corrections and results equal to an existing candidate (unless
it is the same child of the same parent), then stores the child through `storeIngestedCandidate` (same task, same
base, own draft branch) and appends one `candidate.lineage` event {parent, child, request}. The parent's records are
never written. `candidateLineage` / `lineageChain` read the links. The undocked Qt `InlineCorrectionPanel` drives it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-453 region instructions, MG-362 `checkNotePatch`/`patchBetween`/`ingestScopeOf`, MG-363
candidate store, MG-359 `loadSessionFrom`, MG-367 guided decisions (approving the child in the test).

**Storage**: blobs + events (no migration).

**Testing**: `core.inline_correction` (Qt-free) on the shared mode fixture with a locked bar-1 root: person-only
request, invalid instruction, native correction oracle (+2 on the chosen note), refusals storing nothing (unknown
request, empty, outside the instruction, locked, wrong role, outside the task's bars, equal to an existing candidate),
child stored with the same task/base and its own branch, parent byte-identical, one lineage link, idempotent repeat,
chain, approval of the child by the person with the parent still loadable, reopen, read-only refusals.
`test_inline_correction_panel` (offscreen).

**Constraints**: Qt-free, no network; corrections never write main or the parent.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| IV Locks fail closed | Pass: shared lock invariant on parent music and on the combined change. |
| V Test-first | Pass. |
| VII Provenance | Pass: S814 registered. |
| Studio 2.0 (candidates persisted, never overwritten; person approvals) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/inline_correction.h, src/orchestration/inline_correction.cpp
src/gui/inline_correction_panel.{h,cpp}
tests/core_standalone/inline_correction_check.cpp, tests/composer_review.cmake, tests/gui/test_inline_correction_panel.cpp
docs/round3/research/mg-456-inline-correction.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Request: one store transaction. Child: the MG-363 store transaction, then one lineage transaction; a crash between
them leaves a stored child without its link: it is still a valid, approvable candidate, but a repeat of the same
correction is refused as equal to an existing candidate and the link stays missing (documented limitation; the child's
record still names the same task and base). UI thread only.

## Complexity Tracking

None.
