---
description: "Tasks for MG-2480: shared-field preview, kept conflict reasons"
---

# Tasks: MG-2480

**Tests**: requested (backlog.r8_207.ac01, backlog.r8_207.ac02).

## Phase 1: Setup

- [ ] T001 Write specs/2480-mg-2480-extends-mg-388-candidate-promotion-privacy-provider-consent/RESUME.md

## Phase 2: Foundational

- [ ] T002 Declare SharedFieldRow {field, covers, count}, scopedContextFields, summaryContextFields, sharedFieldsText in include/midigenesis/ai/context_scope.h; "field in tempo | metre | key | title | note_events | chords | sections | locks | constraints | song_sections | track_summaries | withheld; count >= 0"

## Phase 3: User Story 1 - shared-field preview (P1)

- [ ] T003 [US1] Implement both readers and the text in src/ai/consent/context_scope.cpp (rows only when present and non-empty, fixed order)
- [ ] T004 [US1] Write tests/core_standalone/shared_fields_preview_check.cpp mode ac01: summary-only and scoped previews compared with an independent walk of each request; FR-005 difference by row name; private region with shared title; planted fixed list refused
- [ ] T005 [US1] Register backlog.r8_207.ac01 in tests/privacy_provider.cmake

## Phase 4: User Story 2 - kept conflict reasons (P2)

- [ ] T006 [US2] Add mode ac02 to tests/core_standalone/shared_fields_preview_check.cpp: refused promotion keeps conflicts [kind, identity, reason] beside incoming_revision, ancestor_revision, target and candidate, store unchanged; committed clean promotion keeps parents and the promote decision with the hash
- [ ] T007 [US2] Register backlog.r8_207.ac02 in tests/privacy_provider.cmake

## Phase 5: Polish

- [ ] T008 Dropped-list rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv; build mg_core_tests; run quickstart tests and governance checks; delete RESUME.md

## Dependencies

T002 -> T003 -> T004 -> T005; T006 after T004 (same file) -> T007; T008 last.
