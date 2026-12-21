# Tasks: Region generation reads a chosen section

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0567.ac01_generate_with_chosen_section_context` (tests/core_standalone/section_context_check.cpp) in tests/regen_scope.cmake next to the region-context check

## Phase 2: Foundational

- [X] T002 Add `ContextWindows` and the four-argument `buildRegionContext` in include/midigenesis/generators/region_context.h and src/generators/region_context.cpp; the three-argument form calls it with no windows (FR-003, FR-005)

## Phase 3: User Story 1 (P1)

- [X] T003 [US1] Add `RegenSpec::contextSection` ("1..sections.size(); needs contextAware") and report fields `contextSection`, `contextWindowBegin`, `contextWindowEnd` in include/midigenesis/generators/edit.h; pass the window from `regenerateRegion` in src/generators/edit.cpp (FR-001, FR-002, FR-006)
- [X] T004 [US1] Write tests/core_standalone/section_context_check.cpp: empty bar before the region and a line in an earlier section; the window equals the section, the context is available, the motif hook holds the section's notes, the result differs from the one-bar result; a section after the region (SC-001)

## Phase 4: User Story 2 (P1)

- [X] T005 [US2] Refusals in src/generators/edit.cpp: `regen.context_required` without the context arm, `regen.context_section` for out of range, zero bars and overlap, the song unchanged; extend the check (FR-004)
- [X] T006 [US2] Extend the check: without a section the result equals the result before (same seed, request without the field) (FR-005)

## Phase 5: Proof

- [X] T007 Build and run the check, core.region_context_standalone, motif continuity, fair A/B, regen scope and edit tests (SC-002)
- [X] T008 Planted fault: buildRegionContext ignores the chosen window; record the failing line in evidence/results.md (SC-003)

## Dependencies and order

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 (one file set; nothing in parallel). MVP: T001-T004.
