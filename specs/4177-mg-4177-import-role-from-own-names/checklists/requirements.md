# Specification Quality Checklist: A song exported by MidiGenesis is read back with its own track roles

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (right, rechecks/round3-boxes-m.md: versions, menu entries and options are product names)
- [x] Focused on user value and business needs (right, rechecks/round3-boxes-m.md: US1, US4 "lost work")
- [x] Written for non-technical stakeholders (right, rechecks/round3-boxes-m.md: plain)
- [x] All mandatory sections completed (right, rechecks/round3-boxes-m.md: all filled)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (right, rechecks/round3-boxes-m.md: none)
- [x] Requirements are testable and unambiguous (right, rechecks/round3-boxes-m.md: FR-003, FR-007 and FR-014 are exact; the contract's slip is CHK011's point)
- [x] Success criteria are measurable (right, rechecks/round3-boxes-m.md: 13 of 13, byte for byte, 1 of 1, 3 of 3)
- [x] Success criteria are technology-agnostic (no implementation details) (right, rechecks/round3-boxes-m.md: no code names)
- [x] All acceptance scenarios are defined (right, rechecks/round3-boxes-m.md: US1-US4; the preview is the point of the box on acceptance criteria)
- [x] Edge cases are identified (right, rechecks/round3-boxes-m.md: eleven bullets)
- [x] Scope is clearly bounded (right, rechecks/round3-boxes-m.md: Clarifications, not the command line, not MCP; FR-011)
- [x] Dependencies and assumptions identified (right, rechecks/round3-boxes-m.md: MG-3974, MG-3556, MG-1532, MG-3581)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (right in the second reading of rechecks/round3-boxes-m.md, 2026-12-23: FR-013 has US1 scenario 5; its test previewShowsTheNamedRole is not built or run yet; first reading wrong: FR-013 had no scenario and no test)
- [x] User scenarios cover primary flows (right, rechecks/round3-boxes-m.md: own export, foreign file, drum track, stored song)
- [x] Feature meets measurable outcomes defined in Success Criteria (right as a text, no test run judged, rechecks/round3-boxes-m.md: FR-003 to SC-001, FR-009 to SC-002, FR-005 to SC-003, FR-010 to SC-004, FR-007 to SC-005, FR-014/015 to SC-006)
- [x] No implementation details leak into specification (right, rechecks/round3-boxes-m.md: as the first box)

## Notes

- Boxes stay open by the lead's rule: a reader who did not write the spec ticks them. Product-facing names (the reading
  versions program_v1 and names_v2, the studio window's File > Import MIDI) are not implementation details.
