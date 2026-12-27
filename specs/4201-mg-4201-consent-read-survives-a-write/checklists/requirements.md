# Specification Quality Checklist: A consent read survives another program's write (MG-4201)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Boxes stay open for an independent reader (lead rule for new batch Q specs); the author's own notes are under Notes.

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (right, rechecks/round3-boxes-l.md: codes are product names; the file and line in the Input tell the finding, no requirement uses them) (open again 2026-12-26 for the outside reader's second look: spec.md line 7 no longer names a source file and a function, and User Story 3 has its "Why this priority", as the closeout read of 2026-12-26 asked) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:7-8 names no file or function)
- [x] Focused on user value and business needs (right, rechecks/round3-boxes-l.md: lines 26-27, US1)
- [x] Written for non-technical stakeholders (right, rechecks/round3-boxes-l.md: US1 to US3 in plain words)
- [x] All mandatory sections completed (right, rechecks/round3-boxes-l.md: scenarios, edge cases, FRs, entities, SCs, assumptions) (open again 2026-12-26 for the outside reader's second look: spec.md line 7 no longer names a source file and a function, and User Story 3 has its "Why this priority", as the closeout read of 2026-12-26 asked) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:75-76 is the missing "Why this priority")

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (right, rechecks/round3-boxes-l.md: none left)
- [x] Requirements are testable and unambiguous (right, rechecks/round3-boxes-l.md: FR-001 to FR-006 each name code, limit or order; for FR-004 see CHK003 of consent.md) -> second look, reader GG A10 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: "the many-writers run" named two runs; US1 Independent Test, FR-006 and SC-001 corrected as GG wrote; open for a further look -> right on reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md; I read spec US1 and FR-006 against tasks T009 myself
- [x] Success criteria are measurable (right, rechecks/round3-boxes-l.md: SC-001 to SC-004)
- [x] Success criteria are technology-agnostic (no implementation details) (right, rechecks/round3-boxes-l.md: SC-001 to SC-004)
- [x] All acceptance scenarios are defined (right, rechecks/round3-boxes-l.md: US1 2, US2 3, US3 1 scenarios)
- [x] Edge cases are identified (right, rechecks/round3-boxes-l.md: Edge Cases, lines 81-85)
- [x] Scope is clearly bounded (right, rechecks/round3-boxes-l.md: FR-005)
- [x] Dependencies and assumptions identified (right, rechecks/round3-boxes-l.md: lines 127-137)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (right, rechecks/round3-boxes-l.md: FR-001 US1-AC2, FR-002 and 003 US2, FR-004 US3, FR-005 and 006 carry their own check)
- [x] User scenarios cover primary flows (right, rechecks/round3-boxes-l.md: recording at once, and refusing)
- [X] Feature meets measurable outcomes defined in Success Criteria (wrong, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md (reader EE at bba6e5b68f): the 96 runs used a store of their own per program, not one shared store as spec.md:20 and :43 say; lead 2026-12-23: the promise stays; open until T009 (8 programs on one shared store) has run) (reader acc0, 2026-12-23: undecidable until the build and test log of the group-2 branch) (gate 4c review 2026-12-25: outside reader: T009 ran 8 programs on one shared store; backlog.mg4201.ac01..ac04 passed in gate 4c test-product.log (SC-001..SC-004); no-lock plant red in spec-handover/MG-4201-plants-run-2026-12-24/)
- [x] No implementation details leak into specification (right, rechecks/round3-boxes-l.md: as the first box) (open again 2026-12-26 for the outside reader's second look: spec.md line 7 no longer names a source file and a function, and User Story 3 has its "Why this priority", as the closeout read of 2026-12-26 asked) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:7-8)

## Notes

- Author's own pass (not a tick):
  - No clarification markers are left.
  - The diagnostic codes (`ws.consent.store_io`, `ws.consent.store_damaged`) are product-facing names, not implementation.
  - "Lock wait" and "lock step" are the store's existing settings, defined under Key Entities.
  - The Windows remark under Edge Cases says where the fault can happen. It is not a technology choice.
