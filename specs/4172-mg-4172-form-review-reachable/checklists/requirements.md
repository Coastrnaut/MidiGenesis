# Specification Quality Checklist: The form review of a song can be asked for from the studio command line and over MCP (MG-4172)

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (right, rechecks/round3-boxes-l.md: command, tool and codes are product names)
- [x] Focused on user value and business needs (right, rechecks/round3-boxes-l.md: US1)
- [x] Written for non-technical stakeholders (right, rechecks/round3-boxes-l.md: US1)
- [x] All mandatory sections completed (right, rechecks/round3-boxes-l.md: all sections)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (right, rechecks/round3-boxes-l.md: no marker)
- [x] Requirements are testable and unambiguous (right in the second reading of rechecks/round3-boxes-l.md, 2026-12-23: FR-001 and FR-007, both repaired; first reading wrong: four members or five in FR-001, "usual codes" in FR-007) (gate 4c review 2026-12-25: the outside reader's second reading (rechecks/round3-boxes-l.md) found it right; nothing changed since)
- [x] Success criteria are measurable (right, rechecks/round3-boxes-l.md: SC-001 to SC-004)
- [x] Success criteria are technology-agnostic (no implementation details) (right, rechecks/round3-boxes-l.md: SC-001 to SC-004)
- [x] All acceptance scenarios are defined (right, rechecks/round3-boxes-l.md: US1 3, US2 3 scenarios)
- [x] Edge cases are identified (right, rechecks/round3-boxes-l.md: Edge Cases, lines 100-107)
- [x] Scope is clearly bounded (right, rechecks/round3-boxes-l.md: lines 44-53)
- [x] Dependencies and assumptions identified (right, rechecks/round3-boxes-l.md: Assumptions, lines 155-163)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (right, rechecks/round3-boxes-l.md: FR-001 to 004 US1 and US2, FR-005 and 006 SC-003, FR-007 US1-AC3 and US2-AC3, FR-008 to 010 their own check)
- [x] User scenarios cover primary flows (right, rechecks/round3-boxes-l.md: command line, MCP)
- [x] Feature meets measurable outcomes defined in Success Criteria (wrong, C:/GIT/MidiGenesis-tmp/rechecks/read-ee-gate1.md (reader EE at bba6e5b68f): SC-003's "changes 0 bytes of the song folder" has no check; lead 2026-12-23: SC-003 narrowed after the measurement (helper files of SQLite may appear; MG-4427 for the rest); open until T022 has run and a reader has seen the new SC-003) -> right, reader WW (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ww-verdicts.tsv): core.mg4172_form_review and cli.mg4172_form_review passed in gate 1's log (SC-001 mg4172_form_review_check.cpp:401-406, SC-002 the A B A song, SC-003 form_review_cli.cmake byte and call checks, SC-004 planted copies on both routes) (gate 4c review 2026-12-25: second look: met, T022 ran: cli.mg4172_form_review (form_review_cli.cmake hashes every file of the song folder before and after, allowing only the two SQLite helper files of the narrowed SC-003) and core.mg4172_form_review passed in gate 4c)
- [x] No implementation details leak into specification (right, rechecks/round3-boxes-l.md: as the first box)

## Notes

- Boxes are left open for a reader (lead ruling, spec-handover/00-RULINGS.md). Product-facing names (the command
  `studio analyze form-review`, the MCP tool `score.form`, the code `orch.form.no_sections`) are not implementation
  details (CLAUDE.md).
