# Tasks: "Use variant" refuses a stale variant (MG-3576)

**Input**: spec.md, plan.md, data-model.md, contracts/use-variant.md
**Tests**: written and compiled, not run; running them is deferred to the gate after MG-3570..3584.

## Phase 1: Setup

- [X] T001 Declare `adoptVariant` in include/midigenesis/generators/scoped_write.h as in contracts/use-variant.md

## Phase 2: Foundational

- [X] T002 Implement `adoptVariant` in src/generators/scoped_write.cpp: `variant.other_song` when track id lists differ, `variant.unchanged` when no track's notes differ, result = base with the variant's notes on changed tracks (new notes get ids from the base), checked with `makeScopedProposal` (scope: changed tracks ascending, [0, last onset + 1))

## Phase 3: User Story 1 - Use a fresh variant (P1)

- [X] T003 [US1] In src/gui/panels.h and src/gui/panels.cpp: `VariationBrowser` stores the revision token in `setCandidates`, `useCandidate` returns Status and writes through `StudioDocument::approve(result, token, "Use variant <id>")`; status label `variationStatus`
- [X] T004 [P] [US1] Variant cases in tests/core_standalone/selection_scope_check.cpp: one changed track adopted, other tracks and song fields of the base kept, lineage not adopted, candidate unchanged (written, not run; run deferred to the final test run)

## Phase 4: User Story 2 - A stale variant is refused (P1)

- [X] T005 [US2] In `VariationBrowser::useCandidate` refuse `variant.stale` when the token differs or approve reports `ws.service.stale`; src/gui/panels.cpp
- [X] T006 [US2] tests/gui/test_studio.cpp makeVariationsAction: a hand edit before use gives `variant.stale` and keeps the edit; fresh use then undo restores exactly (written, not run; run deferred to the final test run)

## Phase 5: User Story 3 - Not a variant of the song (P2)

- [X] T007 [US3] tests/gui/test_studio.cpp variationsAndDashboard: candidates made outside the open song are refused with `variant.other_song`; the song is opened directly for the dashboard part; core case `variant.other_song` and a locked-note case `regen.lock_violation` in tests/core_standalone/selection_scope_check.cpp (written, not run; run deferred to the final test run)

## Phase 6: Polish

- [X] T008 Compile mg_core, selection_scope_core_check, mg_gui and test_studio through the build token (`--target` only) — compiled 2026-12-14: panels.cpp, selection_scope_check.cpp and test_studio.cpp in build/s6-p-b1.log (00:02-00:09 EST, sources edited before their compile step), scoped_write.cpp again in build/s6-p-b2.log (00:12 EST)
- [X] T009 Second read of the diff against FR-001..FR-007

## Dependencies

T001 -> T002 -> T003 -> T005. T004, T006, T007 written beside the code.
