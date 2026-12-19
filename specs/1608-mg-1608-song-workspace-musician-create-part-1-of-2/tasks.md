# Tasks: Apply exactly what was previewed

**Input**: [spec.md](spec.md), [plan.md](plan.md), contracts/

**Tests**: the ledger acceptance test is required (FR traceability).

## Phase 1: Setup

- [X] T001 Register the test `backlog.cap_0223.ac01_apply_equals_preview` (mg_core_tests program `preview_apply_check`, pass text `preview_apply_check: OK`) in tests/workspace_alternatives.cmake

## Phase 2: Foundational

- [X] T002 Declare `PreviewApplyReport` and `applyPreviewExact(Composition&, const StrategyPreview&, StableId target = 0)` with error `preview.differs` in include/midigenesis/generators/preview_apply.h

## Phase 3: User Story 1 - What I heard is what I get (P1)

- [X] T003 [US1] Implement applyPreviewExact in src/generators/preview_apply.cpp: applyPipeline on a copy with the stored result, refuse `preview.differs` when any note is dropped or shortened or the added notes differ from preview.notes (start, duration, pitch, velocity); the song changes only on success
- [X] T004 [US1] Declare and implement `ws::PreviewSlot` (hold, dismiss, held, apply through DocumentBridge::approve with the held base token and branch; `ws.preview.none` when empty; a refused apply keeps the preview) in include/midigenesis/workspace/preview_slot.h and src/workspace/preview_slot.cpp
- [X] T005 [US1] Use gen::applyPreviewExact in GeneratorBrowserPanel::applyNow in src/gui/generator_browser.cpp (FR-006)
- [X] T006 [P] [US1] Write tests/core_standalone/preview_apply_check.cpp part 1: several strategies, seeds and regions applied through PreviewSlot equal the preview; one version per apply; a preview that would be cut at the region end refused with preview.differs and nothing stored; stale (head moved) and other-branch applies refused with nothing stored and the preview kept; an empty preview and a region with a locked note apply as previewed

## Phase 4: User Story 2 - Dismiss changes nothing (P1)

- [X] T007 [US2] Extend tests/core_standalone/preview_apply_check.cpp: dismiss writes no version, decision or event, content hash equal; apply after dismiss refused with ws.preview.none and nothing stored

## Phase 5: Polish

- [ ] T008 Build agent-ninja-release and run the feature test and the generator browser studio test (QT_QPA_PLATFORM=offscreen)

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish. Test tasks marked [P] can be written beside the implementation tasks of
the same story (different file).

## Implementation Strategy

MVP is User Story 1; User Story 2 adds the refusal and nothing-written checks to the same test.
