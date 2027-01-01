# Specification Quality Checklist: MG-3335 Metadata-only changes kept apart from sounding changes

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] **text changed 12-31, to be read again** No implementation details (languages, frameworks, APIs) -- Spec names only product surfaces (studio smf diff --what layers, schema id, outcome words); no code structure.
- [x] Focused on user value and business needs -- User Stories 1-4 state what the musician sees and why.
- [x] **text changed 12-31, to be read again** Written for non-technical stakeholders -- Background and the source-ask table explain heard versus seen in plain words.
- [x] All mandatory sections completed -- User Scenarios, Requirements, Success Criteria, Assumptions present.

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain -- None in spec.md.
- [x] **text changed 12-31, to be read again** Requirements are testable and unambiguous (reader acac, 2026-12-23: wrong, FR-002 did not say which outcome wins when metadata and notation both change; FR-002 repaired, awaits a new reading) -- FR-001..007 each name a layer, outcome or byte rule that a fixture pair can check. (gate 4c review 2026-12-25: second look: met, FR-002 now orders the outcomes: any heard change is sounding, else notation gives structure_only, else metadata_only)
- [x] **text changed 12-31, to be read again** Success criteria are measurable -- SC-001..003 give counts (10 of 10, 2 of 2, 100%).
- [x] **text changed 12-31, to be read again** Success criteria are technology-agnostic (no implementation details) -- SC words are outcomes and counts, no code names.
- [x] **text changed 12-31, to be read again** All acceptance scenarios are defined -- US1-US4 have Given/When/Then; each source ask maps to a scenario in the AC table.
- [x] **text changed 12-31, to be read again** Edge cases are identified -- Edge Cases: PPQ, song marks, SysEx, unreadable file.
- [x] **text changed 12-31, to be read again** Scope is clearly bounded -- Assumptions: MusicXML out of scope, located events stay with MG-3334.
- [x] Dependencies and assumptions identified -- Assumptions and Input name MG-3334/917 and siblings.

## Feature Readiness

- [x] **text changed 12-31, to be read again** All functional requirements have clear acceptance criteria -- FR-001..006 map to US1-US4 scenarios; FR-007 to the constitution.
- [x] **text changed 12-31, to be read again** User scenarios cover primary flows -- US1 (metadata/structure only) and US2 (sounding) are the primary flows.
- [x] **text changed 12-31, to be read again** Feature meets measurable outcomes defined in Success Criteria -- SC-001 is one fixture pair per source ask.
- [x] **text changed 12-31, to be read again** No implementation details leak into specification -- Checked again: no function or class names in spec.md.

## Notes

- Product-facing names (CLI commands, file names, test names, planted fault names, exit codes) are the acceptance surface,
  not implementation details. Each item is judged against spec.md with a note naming the section that meets it.
